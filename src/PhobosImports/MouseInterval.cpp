// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: The mouse cursor moves more than 60 times a second
// Source: https://github.com/Phobos-developers/Phobos/pull/1758
// Credits: Fridge
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.MouseInterval.cpp in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <Unsorted.h>

// Overlap: 0x7B8536 with the spawner, because its patch changes the 16 in the instruction that this hook skips.
//Jul 7, 2025 - Fridge: Cursor Refresh rate fix(from 60 to game render rate)
DEFINE_HOOK(0x7B8536, StartMouseThread_AdjustMouseInterval, 0xA)
{

	// Original - Thread_Mouse_Args.Interval = 16ms
	Game::MouseThread.Interval = 1;

	return 0x7B8540;
}
