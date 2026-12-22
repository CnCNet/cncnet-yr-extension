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

// TODO(spawner-copy): Delete src/Misc/Bugfixes.PlanningMode.cpp (hook 0x636CCC) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <FootClass.h>
#include <PlanningTokenClass.h>
#include <TechnoClass.h>

namespace
{
	// Both are missing in YRpp: the units that have a planned route, and the game's own clean-up for a
	// route that became empty, which nothing else calls.
	DEFINE_REFERENCE(DynamicVectorClass<TechnoClass*>, ActiveRouteOwners, 0xAC4C40u)
	auto const ClearOwnerRoute = reinterpret_cast<void(__fastcall*)(TechnoClass*)>(0x6377B0);
}

// PlanningTokenClass::Remove_Node (0x636B50) removes a unit's last planned order without
// removing it from ActiveRouteOwners or lowering the number of routes of its house (0xAC4B84), as
// other route clears do.
// The unit is left in the list and becomes a dangling pointer when it dies. Nothing in the
// simulation reads either, so this cannot desync.
DEFINE_HOOK(0x636CCC, PlanningTokenClass_RemoveNode_ClearActiveOwner, 0x6)
{
	GET(PlanningTokenClass* const, pToken, EDI);

	auto* const pOwner = pToken->OwnerUnit;
	if (pToken->PlanningNodes.Count == 0 && pOwner
		&& ActiveRouteOwners.FindItemIndex(pOwner) != -1)
	{
		// Decrements the count for the same house the other clear paths use and removes the owner
		// from the list.
		ClearOwnerRoute(pOwner);
	}

	return 0;
}
