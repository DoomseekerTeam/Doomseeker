//------------------------------------------------------------------------------
// windowshostcapabilities.cpp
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
#include "windowshostcapabilities.h"

#ifdef _WIN32
#include <windows.h>
#include <tuple>

namespace
{
using Support = WindowsHostCapabilities::Support;

Support windowsVersionAtLeast(DWORD major, DWORD minor, DWORD build)
{
	// GetVersionExW is available on XP. On Windows 8.1 and later its answer
	// depends on the supportedOS declarations in the executable's manifest.
	OSVERSIONINFOW host = {};
	host.dwOSVersionInfoSize = sizeof(host);
	if (!GetVersionExW(&host))
		return Support::Unknown;

	return std::tie(host.dwMajorVersion, host.dwMinorVersion, host.dwBuildNumber)
		>= std::tie(major, minor, build) ? Support::Supported : Support::Unsupported;
}

Support detectX64Support(Support windows10Version1809OrLater)
{
	// Use the native machine type even when this process is x86.
	// Resolve this API at runtime so the executable can still load on XP.
	using IsWow64Process2Function = BOOL (WINAPI *)(HANDLE, USHORT *, USHORT *);
	const HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
	if (!kernel32)
		return Support::Unknown;
	const auto query = reinterpret_cast<IsWow64Process2Function>(
		GetProcAddress(kernel32, "IsWow64Process2"));
	if (query)
	{
		USHORT processMachine = IMAGE_FILE_MACHINE_UNKNOWN;
		USHORT nativeMachine = IMAGE_FILE_MACHINE_UNKNOWN;
		if (!query(GetCurrentProcess(), &processMachine, &nativeMachine))
			return Support::Unknown;

		switch (nativeMachine)
		{
		case IMAGE_FILE_MACHINE_AMD64:
			return Support::Supported;
		case IMAGE_FILE_MACHINE_I386:
		case IMAGE_FILE_MACHINE_IA64:
			return Support::Unsupported;
		default:
			// In particular, ARM64 does not by itself imply x64 execution support.
			return Support::Unknown;
		}
	}

	// IsWow64Process2 is expected on supported modern Windows. Only use the
	// XP-compatible fallback on known downlevel systems: on ARM64 it can
	// report an emulated architecture rather than the native one.
	if (windows10Version1809OrLater != Support::Unsupported)
		return Support::Unknown;

	SYSTEM_INFO systemInfo = {};
	GetNativeSystemInfo(&systemInfo);
	switch (systemInfo.wProcessorArchitecture)
	{
	case PROCESSOR_ARCHITECTURE_AMD64:
		return Support::Supported;
	case PROCESSOR_ARCHITECTURE_INTEL:
	case PROCESSOR_ARCHITECTURE_IA64:
		return Support::Unsupported;
	default:
		return Support::Unknown;
	}
}
}
#endif

WindowsHostCapabilities WindowsHostCapabilities::detect()
{
#ifdef _WIN32
	const Support windows10Version1809OrLater = windowsVersionAtLeast(10, 0, WINDOWS_10_1809_BUILD);
	return {windows10Version1809OrLater, detectX64Support(windows10Version1809OrLater)};
#else
	return {Support::Unknown, Support::Unknown};
#endif
}
