//------------------------------------------------------------------------------
// windowshostcapabilities.h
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
#ifndef DOOMSEEKER_WINDOWSHOSTCAPABILITIES_H
#define DOOMSEEKER_WINDOWSHOSTCAPABILITIES_H

/// Capabilities of the Windows host, regardless of the current process architecture.
struct WindowsHostCapabilities
{
	enum class Support
	{
		Unknown,
		Unsupported,
		Supported
	};

	/**
	 * The build component of NT 10.0.17763, the OS version shared by Windows 10
	 * version 1809 (October 2018 Update) and Windows Server 2019. It does not
	 * include the revision installed by cumulative updates. Compare this number
	 * only within NT 10.0: a higher major or minor version meets the baseline
	 * even if its build numbering starts over.
	 */
	static constexpr unsigned int WINDOWS_10_1809_BUILD = 17763;

	/// Whether the reported Windows version is at least NT 10.0.17763.
	Support windows10Version1809OrLater;
	/// Whether the host can run x64 binaries, regardless of process architecture.
	Support x64Execution;

	/// Query the host using the current executable's compatibility manifest.
	static WindowsHostCapabilities detect();
};

#endif
