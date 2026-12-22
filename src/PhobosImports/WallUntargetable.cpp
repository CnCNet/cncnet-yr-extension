// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Units stop firing at a wall that was destroyed indirectly
// Source: https://github.com/Phobos-developers/Phobos/pull/1861
// Credits: NetsuNegi, Noble Fish
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.WallUntargetable.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <CellClass.h>
#include <FootClass.h>

// Of the ways to destroy a wall, only MapClass::DamageArea makes its cell untargetable. The hooks below do it for all
// of them, so its own check is skipped. That check also covered ore: a unit that is forced to fire at ore no longer
// stops when the ore is gone.
DEFINE_JUMP(LJMP, 0x4896B2, 0x4896BF)

DEFINE_HOOK(0x480EF6, CellClass_DamageWall_BecomUntargetable, 0x6)
{
	GET(CellClass*, pThis, EDI);

	pThis->BecomeUntargetable();

	return 0;
}

DEFINE_HOOK_AGAIN(0x480952, Sub_480630_BecomUntargetable, 0xA)
DEFINE_HOOK_AGAIN(0x48092B, Sub_480630_BecomUntargetable, 0xA)
DEFINE_HOOK_AGAIN(0x4808FF, Sub_480630_BecomUntargetable, 0xA)
DEFINE_HOOK_AGAIN(0x4808D8, Sub_480630_BecomUntargetable, 0xA)
DEFINE_HOOK(0x4808A9, Sub_480630_BecomUntargetable, 0xA)
{
	GET(CellClass*, pCell, ESI);

	pCell->BecomeUntargetable();

	if (R->Origin() == 0x4808A9)
		pCell->WallOwnerIndex = -1;

	return 0;
}
