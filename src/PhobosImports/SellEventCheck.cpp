// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Sell events for units that cannot be sold are ignored
// Source: https://github.com/Phobos-developers/Phobos/pull/2109
// Credits: RAZER, Starkku, Noble Fish
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.SellOnWall.cpp (hook 0x4C6F55) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <FootClass.h>

// The sell cursor on a wall sends a sell event for the vehicle that overlaps it, and the event does not ask whether
// that vehicle can be sold. Phobos 0.4.0.3 has only the fix of the cursor (SellWallCursor.cpp), so this one stays
// until the package ships Phobos 0.5.
static bool inline CanBeSold(TechnoClass* pTechno, AbstractType rtti)
{
	if (rtti == AbstractType::Building)
		return true;

	// Phobos reads UnitsUnsellable, Unsellable and UnitSell here. The game asks the unit, where Ares applies the same keys.
	if (rtti == AbstractType::Unit || rtti == AbstractType::Aircraft)
		return pTechno->CanBeSold();

	return false;
}

// Verify if object can be sold at event level.
DEFINE_HOOK(0x4C6F55, EventClass_Execute_Sell, 0x5)
{
	enum { SkipGameCode = 0x4C6FA8 };

	GET(TechnoClass*, pTechno, EDI);
	GET(const AbstractType, rtti, EAX);

	if (CanBeSold(pTechno, rtti))
		pTechno->Sell(-1);

	return SkipGameCode;
}
