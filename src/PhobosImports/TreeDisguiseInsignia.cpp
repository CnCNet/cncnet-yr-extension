// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: No veterancy insignia on enemy units that are disguised as trees
// Source: https://github.com/Phobos-developers/Phobos/commit/693339c6cd28656005e9280efc01ccfa06233f11
// Credits: Starkku, hook by RAZER for the CnCNet Spawner
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.MirageInsignia.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <HouseClass.h>
#include <TechnoClass.h>

// The shipped Phobos draws the insignia of the disguise only when a unit is disguised as another unit. Behind a tree it
// shows the real rank, which gives Mirage Tanks away. Phobos fixed that inside TechnoExt::DrawInsignia, which its hook
// at 0x6F534E calls. This hook runs one instruction earlier and skips the drawing for the same units.
//
// Phobos also shows the insignia to houses in DisguiseBlinkingVisibility. By default that is only the owner, and the
// CnCNet rules do not change it, so it is not read here.
//
// Phobos 0.4.0.3 has its fix, but not as a hook, so check_imports.py only says CHECK then. Remove this when the package
// ships it.
//
// The hook is adapted from yrpp-spawner (https://github.com/11EJDE11/yrpp-spawner), licensed under the GPL v3 or later,
// Copyright (C) 2026-present CnCNet
DEFINE_HOOK(0x6F5347, TechnoClass_DrawExtras_TreeDisguiseInsignia, 0x7)
{
	enum { SkipInsignia = 0x6F5388 };

	GET(TechnoClass*, pThis, EBP);

	if (!pThis->IsDisguised() || !pThis->Disguise || pThis->Disguise->WhatAmI() != AbstractType::TerrainType)
		return 0;

	const auto pCurrent = HouseClass::CurrentPlayer;

	if (HouseClass::IsCurrentPlayerObserver() || pThis->IsClearlyVisibleTo(pCurrent) || pThis->Owner->IsAlliedWith(pCurrent))
		return 0;

	// The overwritten instruction loads the bounds, and the code after the insignia draws with them.
	GET_STACK(RectangleStruct*, pBounds, STACK_OFFSET(0x98, 0x8));
	R->ESI(pBounds);

	return SkipInsignia;
}
