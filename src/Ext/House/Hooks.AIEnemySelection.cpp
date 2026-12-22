/**
*  yrpp-spawner
*
*  Copyright(C) 2026-present CnCNet
*
*  This program is free software: you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation, either version 3 of the License, or
*  (at your option) any later version.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
*  GNU General Public License for more details.
*
*  You should have received a copy of the GNU General Public License
*  along with this program.If not, see <http://www.gnu.org/licenses/>.
*/

// TODO(spawner-copy): Delete src/Misc/Bugfixes.AIEnemySelection.cpp (hooks 0x4FD538 and 0x4FD635) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>
#include <BuildingClass.h>
#include <HouseClass.h>
#include <SessionClass.h>
#include <UnitClass.h>
#include <Unsorted.h>

// An AI picking its enemy by house order instead of distance, and keeping an enemy picked for being
// close after that enemy has moved away.
//
// While EnemyHouseIndex is -1, HouseClass::Expert_AI (0x4FD500) looks for the closest house and adds
// one point of anger at it with UpdateAngerNodes (0x504790), which then picks the enemy. The loop at
// 0x4FD601 measures the distance from the AI's base to the AI's base. It is always zero, so the first
// house in the array is taken, wherever it is.
//
// Defeated and passive houses are already skipped by the game, and allies by the import from Phobos in
// src/PhobosImports/AIAngerOnAllies.cpp. The loop also never runs again once there is an enemy, so a
// player who relocates early on would stay the enemy of an AI that is no longer near.
//
// The distance fix is based on the one by TaranDahl in the same Phobos pull request, #1510, at the same
// address and size. EBX is the AI house, ESI the house looked at, EBP the closest one so far.
//
// This changes which enemy an AI picks, so all players in a game need it to stay in sync.

namespace
{
	// How often an AI looks for the closest house again, in frames.
	constexpr int RecheckInterval = 900;

	// Expert_AI runs every 106 to 112 frames, so a window this long always holds a run of it. Going by
	// the frame number leaves nothing to keep in saved games.
	constexpr int RecheckWindow = 120;

	// The anger the loop gives the closest house, and what anger from damage fades to in the end.
	constexpr int ClosestHouseAnger = 1;

	// Where a house is, as seen from another cell: its closest Construction Yard, or else its closest
	// MCV, which is what moves when a player relocates.
	//
	// The game's own base cell comes last. Recalc_Center runs when a building is placed (0x440D07) but
	// before that building joins the house's list (0x441594), so a lone Construction Yard gives no base
	// cell, and buildings a map hands out at the start, such as oil derricks, pull it away from the base.
	CellStruct GetHomeCell(HouseClass* pHouse, const CellStruct& from)
	{
		CellStruct closest = CellStruct::Empty;
		int closestDistance = INT_MAX;

		const auto consider = [&](const TechnoClass* pTechno)
		{
			if (!pTechno->IsAlive || pTechno->InLimbo)
				return;

			const CellStruct cell = pTechno->GetMapCoords();
			const int x = cell.X - from.X;
			const int y = cell.Y - from.Y;
			const int distance = x * x + y * y;
			if (distance < closestDistance)
			{
				closestDistance = distance;
				closest = cell;
			}
		};

		for (const auto pConYard : pHouse->ConYards)
			consider(pConYard);

		if (closest != CellStruct::Empty)
			return closest;

		for (const auto pUnit : UnitClass::Array)
		{
			if (pUnit->Owner == pHouse && pUnit->Type->DeploysInto && pUnit->Type->DeploysInto->ConstructionYard)
				consider(pUnit);
		}

		return closest != CellStruct::Empty ? closest : pHouse->GetBaseCenter();
	}

	// Whether the AI has taken damage from a house it could fight, whoever started it, that has not faded
	// yet. Anger goes by the cost of the damage and fades by one point every 100 frames, so after a real
	// battle this holds for a long time.
	bool HasGrievance(const HouseClass* pHouse)
	{
		for (const auto& node : pHouse->AngerNodes)
		{
			if (node.AngerLevel > ClosestHouseAnger && !node.House->Defeated && !pHouse->IsAlliedWith(node.House))
				return true;
		}

		return false;
	}
}

// Before the check for an enemy. Dropping an enemy that was only picked for being close makes the loop
// below pick again in this same run. An AI that has taken damage keeps its enemy, as in the original game.
DEFINE_HOOK(0x4FD538, HouseClass_ExpertAI_RecheckClosest, 0x7)
{
	GET(HouseClass* const, pThis, EBX);

	if (pThis->EnemyHouseIndex != -1 && Unsorted::CurrentFrame % RecheckInterval >= RecheckWindow)
		return 0;

	// The loop does not run in these cases, which would leave the AI without an enemy.
	if (SessionClass::IsCampaign() || pThis->Type->MultiplayPassive || pThis->GetBaseCenter() == CellStruct::Empty)
		return 0;

	if (HasGrievance(pThis))
		return 0;

	// Clear earlier picks and faded anger, which would tie with the new pick, and negative anger, left by
	// healing, which would hide it.
	for (auto& node : pThis->AngerNodes)
	{
		if (node.AngerLevel <= ClosestHouseAnger)
			node.AngerLevel = 0;
	}

	pThis->EnemyHouseIndex = -1;
	return 0;
}

// Phobos 0.5 has a hook here too (HouseClass_UpdateAI_DistCalcFix), which measures only to the base cell. Both
// always return an address, so this DLL has to come before Phobos in the Syringe command line then.
DEFINE_HOOK(0x4FD635, HouseClass_ExpertAI_MeasureToTarget, 0x5)
{
	enum { SkipHouse = 0x4FD6FE, UseCell = 0x4FD657 };
	GET(HouseClass* const, pThis, EBX);
	GET(HouseClass* const, pTarget, ESI);

	const CellStruct cell = GetHomeCell(pTarget, pThis->GetBaseCenter());

	// With no position at all, take the house only when there is no other: the best distance stays
	// untouched, so any house with a position replaces it.
	if (cell == CellStruct::Empty)
	{
		GET(HouseClass* const, pClosest, EBP);
		if (!pClosest)
			R->EBP(pTarget);

		return SkipHouse;
	}

	R->EAX(*reinterpret_cast<const int*>(&cell));
	return UseCell;
}
