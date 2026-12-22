// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: No sell cursor for a vehicle that overlaps a wall
// Source: https://github.com/Phobos-developers/Phobos/pull/2109
// Credits: RAZER, Starkku
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.SellOnWall.cpp (hook 0x692AD6) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <FootClass.h>

// Disallow sell action on wall overlays if mouse cursor is hovering on another object.
DEFINE_HOOK(0x692AD6, ScrollClass_ChooseAction_SellWall, 0x6)
{
	enum { NoSell = 0x692AFE };

	GET(ObjectClass*, pObject, ESI);

	return pObject ? NoSell : 0;
}
