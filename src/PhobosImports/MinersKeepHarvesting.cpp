// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Miners keep looking for ore when their field runs out
// Source: https://github.com/Phobos-developers/Phobos/pull/2157
// Credits: TaranDahl
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.MinerOreDepleted.cpp (the hook) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <BuildingClass.h>
#include <MapClass.h>
#include <UnitClass.h>

// Phobos 0.4.0.3 has this in its source and its changelog, but does not compile the file. It stays until the package
// ships Phobos 0.5.

// Now, miners will no longer actively withdraw from the Harvest mission due to mineral depletion.
DEFINE_HOOK(0x73EEA6, UnitClass_MissionHarvest_AllOreGathered, 0x6)
{
	enum { SkipGameCode = 0x73EFA4 };

	GET(UnitClass*, pThis, EBP);

	const auto pBuilding = MapClass::Instance.GetCellAt(pThis->GetCoords())->GetBuilding();
	if (pBuilding && (pBuilding->Type->Refinery || pBuilding->Type->Weeder))
	{
		CellStruct buffer = CellStruct::Empty;
		pThis->NearbyLocation(&buffer, pBuilding);
		const auto pDest = MapClass::Instance.GetCellAt(buffer);
		pThis->SetDestination(pDest, false);
		R->EAX(15);
	}
	else
	{
		pThis->MissionStatus = 0;
		R->EAX(100);
	}

	return SkipGameCode;
}
