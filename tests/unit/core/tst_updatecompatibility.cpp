//------------------------------------------------------------------------------
// tst_updatecompatibility.cpp
//------------------------------------------------------------------------------
//
// This library is free software; you can redistribute it and/or
// modify it under the terms of the GNU Lesser General Public
// License as published by the Free Software Foundation; either
// version 2.1 of the License, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
// Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public
// License along with this library; if not, write to the Free Software
// Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA
// 02110-1301  USA
//
//------------------------------------------------------------------------------
// Copyright (C) 2026 "Zalewa" <zalewapl@gmail.com>
//------------------------------------------------------------------------------
#include "configuration/doomseekerconfig.h"
#include "ini/ini.h"
#include "ini/settingsproviderqt.h"
#include "plugins/pluginloader.h"
#include "updater/autoupdater.h"
#include "updater/updatechannel.h"
#include "updater/updatepackagefilter.h"
#include "updater/updaterinfoparser.h"
#include "updater/updaterscriptparser.h"
#include "version.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>

class TestUpdateCompatibility : public QObject
{
	Q_OBJECT

private slots:
	void windowsFeedNames();
	void parsesWin32StableFeed();
	void rewritesInstallScriptForLocalArchive();
	void packageSelection_data();
	void packageSelection();
	void loadsSavedUpdateSettings();
};

void TestUpdateCompatibility::windowsFeedNames()
{
#ifdef Q_OS_WIN32
	QCOMPARE(UpdateChannel::fromName("stable").versionDataFileName(),
		QString("update-info_win32_stable.js"));
	QCOMPARE(UpdateChannel::fromName("beta").versionDataFileName(),
		QString("update-info_win32_beta.js"));
#else
	QSKIP("Only Windows uses the win32 update feeds.");
#endif
}

void TestUpdateCompatibility::parsesWin32StableFeed()
{
	// Given: the core and historical entries from the 1.5.3 stable feed.
	QFile fixture(":/updatecompatibility/update-info_win32_stable.js");
	QVERIFY(fixture.open(QIODevice::ReadOnly));
	UpdaterInfoParser parser;

	// When: parsing metadata without any network access.
	const int result = parser.parse(fixture.readAll());

	// Then: both entries are accepted and the core script URL follows the ZIP.
	QCOMPARE(result, int(AutoUpdater::EC_Ok));
	QMap<QString, UpdatePackage> packages;
	for (const UpdatePackage &package : parser.packages())
		packages.insert(package.name, package);
	QCOMPARE(packages.size(), 2);
	QCOMPARE(packages.value("doomseeker").revision, QString("1496802976"));
	const UpdatePackage core = packages.value("doomseeker-core");
	QCOMPARE(core.revision, QString("1764614237"));
	const QString url = "https://doomseeker.drdteam.org/updates/win32/stable/"
		"doomseeker-core_1.5.3-251201-1837_1764614237-stable_win32.zip";
	QCOMPARE(core.downloadUrl, QUrl(url));
	QCOMPARE(core.downloadScriptUrl, QUrl(url + ".xml"));
}

void TestUpdateCompatibility::rewritesInstallScriptForLocalArchive()
{
	// Given: an install script from Doomseeker 1.5.3 and a local name for the downloaded ZIP.
	QFile fixture(":/updatecompatibility/doomseeker-core.zip.xml");
	QVERIFY(fixture.open(QIODevice::ReadOnly));
	QDomDocument script;
	QVERIFY(script.setContent(&fixture));
	UpdaterScriptParser parser(script);
	const QString localName = "test-doomseeker-core-123456";

	// When: adapting the script to the local archive name and seeding a merge.
	QVERIFY(parser.setPackageName(localName).isNull());
	QDomDocument merged;
	UpdaterScriptParser merger(merged);
	merger.merge(script);

	// Then: the archive and install-file references agree, and restart is kept.
	const QDomElement root = merged.documentElement();
	const QDomElement package = root.firstChildElement("packages").firstChildElement("package");
	const QDomElement file = root.firstChildElement("install").firstChildElement("file");
	QCOMPARE(package.firstChildElement("name").text(), localName);
	QCOMPARE(file.firstChildElement("package").text(), localName);
	QCOMPARE(root.firstChildElement("run-after-install").text(), QString("doomseeker.exe"));
}

void TestUpdateCompatibility::packageSelection_data()
{
	QTest::addColumn<int>("revisionOffset");
	QTest::addColumn<bool>("selected");
	QTest::newRow("same-revision") << 0 << false;
	QTest::newRow("upgrade") << 1 << true;
	QTest::newRow("intentional-downgrade") << -1 << true;
}

void TestUpdateCompatibility::packageSelection()
{
	// Given: a core package relative to this build and no installed plugins.
	QFETCH(int, revisionOffset);
	QFETCH(bool, selected);
	const auto installedRevision = Version::revisionNumber();
	if (installedRevision == 0 && revisionOffset < 0)
		QSKIP("This build has no nonzero revision to downgrade from.");
	UpdatePackage core;
	core.name = "doomseeker-core";
	core.revision = QString::number(revisionOffset < 0
		? installedRevision - 1 : installedRevision + revisionOffset);

	// When: deciding whether to install the offered revision.
	PluginLoader::init({}, {});
	UpdatePackageFilter filter;
	const auto packages = filter.filter({core});
	PluginLoader::deinit();

	// Then: revisions may go in either direction; equal revisions are skipped.
	QCOMPARE(packages.size(), selected ? 1 : 0);
	if (selected)
		QCOMPARE(packages.constFirst().revision, core.revision);
}

void TestUpdateCompatibility::loadsSavedUpdateSettings()
{
	// Given: beta and full-auto are enabled, and an update is pending.
	QTemporaryDir storage;
	QVERIFY(storage.isValid());
	const QString path = QDir(storage.path()).filePath("doomseeker.ini");
	{
		QFile file(path);
		QVERIFY(file.open(QIODevice::WriteOnly));
		const QByteArray saved = "[Doomseeker_AutoUpdates]\n"
			"UpdateChannelName=beta\n"
			"UpdateMode=2\n"
			"bPerformUpdateOnNextRun=true\n";
		QCOMPARE(file.write(saved), qint64(saved.size()));
	}
	QSettings settings(path, QSettings::IniFormat);
	SettingsProviderQt provider(&settings);
	Ini ini(&provider);
	IniSection section = ini.section("Doomseeker_AutoUpdates");
	DoomseekerConfig::AutoUpdates preferences;

	// When: initializing defaults and loading the existing settings.
	preferences.init(section);
	preferences.load(section);

	// Then: neither channel, mode nor the pending state is overwritten.
	QCOMPARE(preferences.updateChannelName, QString("beta"));
	QCOMPARE(preferences.updateMode, DoomseekerConfig::AutoUpdates::UM_FullAuto);
	QVERIFY(preferences.bPerformUpdateOnNextRun);
}

QTEST_GUILESS_MAIN(TestUpdateCompatibility)

#include "tst_updatecompatibility.moc"
