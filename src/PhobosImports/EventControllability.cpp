// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Spawned, enslaved and berserk units ignore the orders of their player
// Source: https://github.com/Phobos-developers/Phobos/pull/2311
// Credits: TaranDahl, Noble Fish
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.SpawnedCommands.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <EventClass.h>
#include <FootClass.h>
#include <HouseClass.h>
#include <TechnoTypeClass.h>

// The cursor refuses most orders for these units, but hotkeys and sidebar buttons still reach them.
static bool CanReceiveEvent(TechnoClass* pThis, HouseClass* pHouse)
{
	if (pThis->Berzerk)
		return false;

	if (pThis->GetTechnoType()->Spawned)
		return false;

	if (pThis->SlaveOwner)
		return false;

	auto const pOwner = pThis->GetOwningHouse();

	if (pOwner != pHouse && !(pHouse->IsCurrentPlayer() && pOwner->IsControlledByCurrentPlayer()))
		return false;

	return true;
}

DEFINE_HOOK_AGAIN(0x4C6D4D, EventClass_RespondToEvent_CheckControllability, 0x8)  // PowerOff
DEFINE_HOOK_AGAIN(0x4C71CA, EventClass_RespondToEvent_CheckControllability, 0x8)  // MegaMission
DEFINE_HOOK_AGAIN(0x4C74CB, EventClass_RespondToEvent_CheckControllability, 0x8)  // Idle
DEFINE_HOOK_AGAIN(0x4C7859, EventClass_RespondToEvent_CheckControllability, 0x8)  // Scatter
DEFINE_HOOK_AGAIN(0x4C76BC, EventClass_RespondToEvent_CheckControllability, 0x8)  // Deploy
DEFINE_HOOK_AGAIN(0x4C6F12, EventClass_RespondToEvent_CheckControllability, 0x8)  // Sell
DEFINE_HOOK(0x4C6CF0, EventClass_RespondToEvent_CheckControllability, 0x8)  // PowerOn
{
	enum { SkipGameCode = 0x4C6D42 };

	GET(EventClass* const, pThis, ESI);

	auto const pTechno = pThis->MegaMission.Whom.As_Techno();

	if (!pTechno)
		return SkipGameCode;

	auto const pHouse = pTechno->GetOwningHouse();

	if (!CanReceiveEvent(pTechno, pHouse))
		return SkipGameCode;

	return 0;
}
