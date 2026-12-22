// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Aircraft that are shot down outside the map finish crashing
// Source: https://github.com/Phobos-developers/Phobos/pull/2149
// Credits: RAZER, TaranDahl
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.OffMapCrash.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <FlyLocomotionClass.h>
#include <FootClass.h>
#include <JumpjetLocomotionClass.h>
#include <MapClass.h>

// Fix crash descent for aircraft/units off-map.
// In both locomotors below, MapClass::In_Radar blocks position/coordinate updates
// when outside the map. This means crashing units off-map never descend to ground level,
// so the cleanup code (fire death weapon, UnInit) never runs.
// The fix: at each locomotor's height check, treat off-map as ground-touch.
// FlyLocomotionClass::Process - height check after crash descent calculation.
// If off-map and crashing, skip the height > 0 check and go straight to ground-touch cleanup.
// The IsCrashing guard is needed because healthy airborne aircraft without power also reach this
// code path (Is_Powered()==false && Height>0) and must not be sent to cleanup.
DEFINE_HOOK(0x4CD797, FlyLocomotionClass_CrashDescent_OffMap, 0x5)
{
	enum { GroundTouchCleanup = 0x4CD7AA };

	GET(FlyLocomotionClass*, pThis, ESI);

	const auto pLinkedTo = pThis->LinkedTo;

	if (pLinkedTo->IsCrashing && !MapClass::Instance.IsWithinUsableArea(pLinkedTo->GetCoords()))
		return GroundTouchCleanup;

	return 0;
}

// JumpjetLocomotionClass::Process - height check before IsCrashing gate.
// If off-map, skip height check and go to the IsCrashing check directly.
//
// Note: this has no effect on a jumpjet that was shot down. The code it goes to does not test IsCrashing (+425h) but
// IsBeingManipulated (+427h), and then asks for the height again at 0x54D01E.
DEFINE_HOOK(0x54CC16, JumpjetLocomotionClass_CrashDescent_OffMap, 0x8)
{
	enum { IsCrashingCheck = 0x54CC36 };

	GET(JumpjetLocomotionClass*, pThis, EDI);

	if (!MapClass::Instance.IsWithinUsableArea(pThis->LinkedTo->GetCoords()))
	{
		// Replicate the stack init from the stolen bytes (mov byte ptr [esp+11h], 0)
		// so the "fell on something" flag is properly zeroed for the crash path.
		REF_STACK(BYTE, fellOnSomething, STACK_OFFSET(0x34, -0x23));
		fellOnSomething = 0;
		return IsCrashingCheck;
	}

	return 0;
}
