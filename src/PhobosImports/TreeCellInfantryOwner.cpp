// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Infantry walking through a cell with a tree no longer blocks it for other players
// Source: https://github.com/Phobos-developers/Phobos/pull/1885
// Credits: TaranDahl, adapted by RAZER for the CnCNet Spawner
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.TreeCellInfantryOwner.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <CellClass.h>
#include <FootClass.h>
#include <ScenarioClass.h>
#include <TerrainClass.h>
#include <TerrainTypeClass.h>

// Phobos counts the infantry in each cell and saves the count with the game. That needs its cell extension, so this
// asks instead whether every infantry spot that is still taken belongs to a tree. The hook at 0x52182A, which counts
// up, is not needed for that.
//
// That part is from yrpp-spawner (https://github.com/11EJDE11/yrpp-spawner), licensed under the GPL v3 or later,
// Copyright (C) 2026-present CnCNet

// The infantry spots that TerrainClass::Set_Occupy_Bit (0x71C110) takes for the trees in a cell.
static DWORD GetTerrainSpots(const CellClass* pCell)
{
	const bool isSnow = ScenarioClass::Instance->Theater == TheaterType::Snow;
	DWORD spots = 0;

	for (auto pObject = pCell->FirstObject; pObject; pObject = pObject->NextObject)
	{
		if (pObject->WhatAmI() != AbstractType::Terrain)
			continue;

		const auto pType = static_cast<TerrainClass*>(pObject)->Type;
		const int bits = isSnow ? pType->SnowOccupationBits : pType->TemperateOccupationBits;
		spots |= static_cast<DWORD>(bits & 7) << 2;
	}

	return spots;
}

DEFINE_HOOK(0x5218C2, InfantryClass_UnmarkAllOccupationBits_ResetOwnerIdx, 0x6)
{
	enum { Reset = 0x5218CC, NoReset = 0x5218D3 };

	GET(CellClass*, pCell, ESI);
	GET(const DWORD, newFlag, ECX);

	// The game writes only the low byte.
	pCell->OccupationFlags = (pCell->OccupationFlags & ~0xFFu) | (newFlag & 0xFFu);

	// Vanilla check only the flag to decide if the InfantryOwnerIndex should be reset.
	// But the tree take one of the flag bit. So if a infantry walk through a cell with a tree, the InfantryOwnerIndex won't be reset.
	return (newFlag & 0x1C & ~GetTerrainSpots(pCell)) == 0 ? Reset : NoReset;
}
