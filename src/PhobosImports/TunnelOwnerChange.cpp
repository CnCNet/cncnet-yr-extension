// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Units that change their owner inside a tunnel no longer get stuck
// Source: https://github.com/Phobos-developers/Phobos/pull/2238
// Credits: NetsuNegi
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.TunnelOwnerChange.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <FootClass.h>

// TechnoClass::SetOwningHouse takes the unit off the map and puts it back, unless it is in limbo. A unit in a
// tunnel is not in limbo, but not on the map either.
DEFINE_HOOK_AGAIN(0x701681, TechnoClass_SetOwningHouse_TunnelFix, 0x6)
DEFINE_HOOK(0x701664, TechnoClass_SetOwningHouse_TunnelFix, 0x6)
{
	GET(TechnoClass*, pThis, ESI);
	R->AL(pThis->InLimbo || (abstract_cast<FootClass*>(pThis) && static_cast<FootClass*>(pThis)->TubeIndex != -1));
	return R->Origin() + 0x6;
}
