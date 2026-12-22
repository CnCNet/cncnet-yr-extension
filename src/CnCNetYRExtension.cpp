#include "CnCNetYRExtension.h"
#include "CnCNetYRExtension.version.h"

#include <Utilities/Debug.h>
#include <Utilities/Macro.h>
#include <Utilities/Patch.h>

HMODULE CnCNetYRExtension::hInstance = nullptr;

void CnCNetYRExtension::ExeRun()
{
	Patch::ApplyStatic();
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved)
{
	if (dwReason == DLL_PROCESS_ATTACH)
		CnCNetYRExtension::hInstance = hModule;

	return TRUE;
}

// Other extension DLLs hook these addresses too. Syringe calls every DLL's hook in turn as long
// as each one returns 0, so these must always return 0.

DEFINE_HOOK(0x7CD810, ExeRun, 0x9)
{
	CnCNetYRExtension::ExeRun();

	return 0;
}

// This hook is adapted from yrpp-spawner (https://github.com/CnCNet/yrpp-spawner),
// Copyright (C) 2022-present CnCNet, licensed under the GNU General Public License v3 or later.
DEFINE_HOOK(0x52F639, LogStartupMessages, 0x5)
{
	Debug::Log("Initialized " PRODUCT_NAME " " PRODUCT_VERSION "\n");

	return 0;
}
