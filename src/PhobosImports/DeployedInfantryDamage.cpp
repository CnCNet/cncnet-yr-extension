// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Deployed infantry on slopes takes damage with Ares
// Source: https://github.com/Phobos-developers/Phobos/pull/2529
// Credits: TTopoo, hook by RAZER for the CnCNet Spawner
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// Overlap: 0x517FF5 with Phobos, because the jump that the shipped Phobos puts there is the bug. The hook below takes it out.
// TODO(spawner-copy): Delete src/Misc/Bugfixes.DeployedInfantryDamage.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

// The game ignores damage with InfDeath=9 to infantry in the air. The shipped Phobos skips that check with a jump of
// 5 bytes at 0x517FF5. Ares continues at 0x517FF9 when a deployed infantry is hit, in the middle of that jump. The code
// it runs from there writes into the warhead type and then reaches the check, so a deployed GI on a slope takes no
// damage.

// Skip the InfDeath=9 height check without overwriting Ares' resume address at 0x517FF9.
DEFINE_PATCH(0x518000, 0xEB); // JNE -> JMP to 0x518016

// The jump of the shipped Phobos has to go as well. Phobos places it when the game starts, so this waits until WinMain
// loads the settings, and takes out only that jump.
// This hook is from yrpp-spawner (https://github.com/11EJDE11/yrpp-spawner), licensed under the GPL v3 or later,
// Copyright (C) 2026-present CnCNet
DEFINE_HOOK(0x6BC0D7, WinMain_RestoreDeployedInfantryDamage, 0x5)
{
	constexpr DWORD JumpFrom = 0x517FF5;
	constexpr DWORD JumpTo = 0x518016;

	const auto pCode = reinterpret_cast<const byte*>(JumpFrom);

	if (pCode[0] == LJMP_OPCODE && *reinterpret_cast<const DWORD*>(pCode + 1) == JumpTo - JumpFrom - 5)
		Patch::Apply_RAW(0x517FF5, { 0x85, 0xED, 0x74, 0x1D, 0x83 }); // test ebp, ebp; jz 0x518016; cmp ...

	return 0;
}
