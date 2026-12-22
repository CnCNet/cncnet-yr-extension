/**
*  yrpp-spawner
*
*  Copyright(C) 2026-present CnCNet
*
*  This program is free software: you can redistribute it and/or modify
*  it under the terms of the GNU General Public License as published by
*  the Free Software Foundation, either version 3 of the License, or
*  (at your option) any later version.
*
*  This program is distributed in the hope that it will be useful,
*  but WITHOUT ANY WARRANTY; without even the implied warranty of
*  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.See the
*  GNU General Public License for more details.
*
*  You should have received a copy of the GNU General Public License
*  along with this program.If not, see <http://www.gnu.org/licenses/>.
*/

// TODO(spawner-copy): Delete src/Perf/Perf.h (all but the start of MapRevealer and ShroudTracker) in the spawner, see SPAWNER-TODO.md.

#pragma once

#include <Windows.h>

#include <cstddef>

// Engine speed-ups that change nothing the game computes, only how fast it computes it. Each one is a
// drop-in replacement with the original's exact results and side effects, so a game stays in sync
// with players who do not have them. The blitters and Fill_Rect_Trans are static jumps; the tile
// drawer's row loop, the removal announcements and the ally test of the whole-map target scan are
// hooks; the EmptyCells, Weapons and route search takeovers and the jump at the start of the delete
// sweep wait for Syringe's hooks and check the code they replace. Two exceptions: LightRedraw redraws
// less of the screen when a light changes, so its picture can differ slightly; LightRetint is a fix as
// well as a speed-up (a retint no longer leaves relit cells making new tile drawers for the rest of the
// game), and it only touches drawing.
//
// Measured together in the spawner, before AStar and ThreatAllies were added, and with two more that stay
// there, Perf.CellShadow and Perf.MapRevealer (most files have figures of their own in the head comment).
// The Invasion replay, 8 players and 109,527 frames, every frame drawn: played back in 634.6 s without
// any of the drawing and shroud speed-ups and 443.3 s with them, drawing 3.06 -> 1.75 ms a frame and
// logic 2.21 -> 1.80 ms. Ten ladder games with drawing on and the recorded camera, all these speed-ups
// together switched in and out every 250 frames: 1.45x to 2.00x.

namespace Perf
{
	namespace EmptyCells { void Apply(); }
	namespace Weapons { void Apply(); }
	namespace Detach { void Apply(); }
	namespace AStar { void Apply(); }
	namespace ThreatAllies { void Check(); }

	// A Syringe hook as a DLL lists it in its hook table: where, how many bytes, whose and which.
	struct KnownHook { DWORD Address; DWORD Length; const wchar_t* Module; const char* Name; };

	// Whether every hook any loaded DLL lists in [start, end) is one of the known ones. Hooks with a
	// length of 0 are left out. Logs the first that is not known, naming what it was checked for.
	bool OnlyKnownHooks(DWORD start, DWORD end, const KnownHook* known, size_t count, const char* what);

	template <size_t N>
	bool OnlyKnownHooks(DWORD start, DWORD end, const KnownHook(&known)[N], const char* what)
	{
		return OnlyKnownHooks(start, end, known, N, what);
	}

	// Whether that DLL lists a hook of that name at that address.
	bool HookListed(const wchar_t* module, DWORD address, DWORD length, const char* name);

	// Whether one of the known hooks covers that byte of the game's code.
	template <size_t N>
	bool InKnownHook(DWORD address, const KnownHook(&known)[N])
	{
		for (auto const& hook : known)
		{
			if (address >= hook.Address && address < hook.Address + hook.Length)
				return true;
		}

		return false;
	}
}
