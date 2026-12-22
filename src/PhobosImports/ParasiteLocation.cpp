// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: A parasite that is on the map no longer moves with its victim
// Source: https://github.com/Phobos-developers/Phobos/pull/2140
// Credits: NetsuNegi, Noble Fish
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.ParasiteLocation.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <FootClass.h>
#include <TechnoTypeClass.h>

DEFINE_HOOK(0x4DB874, FootClass_SetLocation_Extra, 0xA)
{
	enum { SkipGameCode = 0x4DB88F };

	GET(FootClass*, pThis, ESI);
	const auto pParasite = pThis->ParasiteEatingMe;

	// Fix Ares's bug that parasite always on victim's location
	if (pParasite && pParasite->InLimbo)
		pParasite->SetLocation(pThis->Location);

	// Restore overriden instructions
	if (pThis->GetTechnoType()->OpenTopped)
		pThis->UpdatePassengerCoords();

	// Skip Ares's hook
	return SkipGameCode;
}
