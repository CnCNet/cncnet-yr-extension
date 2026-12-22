// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Observers see the Crazy Ivan bombs of all players
// Source: https://github.com/Phobos-developers/Phobos/commit/83adabfb48ae426b2aa906386b608abcadea8144
// Credits: NetsuNegi, Noble Fish, Ollerus (Coronia)
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Observers.Visibility.cpp (the last hook) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <HouseClass.h>

// The game shows a bomb to its owner and to players with a bomb detector near it. This is only the part of the
// Phobos hook for observers. The rest of it, from pull request #2350, reads the INI keys IvanIconVisibility and
// IvanBomb.Visibility, whose defaults are what the game does for everyone else.
DEFINE_HOOK(0x438D44, BombListClass_AI_Visibility, 0x5)
{
	enum { SkipGameCode = 0x438E2B };

	const auto pCurrent = HouseClass::CurrentPlayer;

	if (pCurrent->IsObserver())
	{
		R->AL(true);
		return SkipGameCode;
	}

	return 0;
}
