// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Chronoshifted units stay where they are when there is no free cell
// Source: https://github.com/Phobos-developers/Phobos/pull/2080
// Credits: NetsuNegi, offset corrected by RAZER for the CnCNet Spawner
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.ChronoNoRoom.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <FootClass.h>
#include <LocomotionClass.h>
#include <MapClass.h>

// A unit that is chronoshifted onto an occupied cell is moved to a free one nearby. When the game found none, it sent
// the unit to cell 0,0. The second hook has a change from b91e54f3, made on the same day as the pull request.

// The search has to start from the zone of the destination, not from that of the cell the unit leaves.
// Phobos reads the destination at STACK_OFFSET(0x5C, 0x4). That is the caller's stack: the frame is 0x38 bytes deep
// here (sub esp, 28h and four pushes), and the game reads the same argument at [esp+3Ch], for example at 0x71843A.
// A Phobos with this hook runs it after this one and writes the wrong cell again, so it has to be fixed there first.
DEFINE_HOOK(0x7184CE, TeleportLocomotionClass_MakeRoom_GetMovement_CellFix, 0x7)
{
	REF_STACK(CoordStruct, coords, STACK_OFFSET(0x38, 0x4));

	R->Stack(STACK_OFFSET(0x38, -0x18), MapClass::Instance.GetCellAt(coords));
	return 0;
}

DEFINE_HOOK(0x7185DA, TeleportLocomotionClass_MakeRoom_DestFix, 0x6)
{
	enum { ReturnTrue = 0x71878F };

	GET(CellStruct*, pCellAt, EAX);

	if (*pCellAt == CellStruct::Empty)
	{
		GET(const LocomotionClass* const, pLoco, EBP);
		// cannot find location ? dont move
		pLoco->LinkedTo->ChronoDestCoords = pLoco->LinkedTo->Location;
		return ReturnTrue;
	}

	return 0;
}
