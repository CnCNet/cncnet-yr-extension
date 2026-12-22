// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: AI players without an enemy no longer pick an ally
// Source: https://github.com/Phobos-developers/Phobos/pull/1510
// Credits: TaranDahl
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.AIEnemySelection.cpp (hook 0x4FD616) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <HouseClass.h>

// WW's code set anger on every houses, even on the allies.
DEFINE_HOOK(0x4FD616, HouseClass_UpdateAI_DontAngerOnAlly, 0x9)
{
	enum { SkipCurrentHouse = 0x4FD6FE };

	GET(HouseClass*, pThis, EBX);
	GET(HouseClass*, pTargetHouse, ESI);

	return pThis->IsAlliedWith(pTargetHouse) ? SkipCurrentHouse : 0;
}
