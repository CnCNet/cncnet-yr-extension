// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: Every miner next to its refinery goes back to work, not only Chrono Miners
// Source: https://github.com/Phobos-developers/Phobos/pull/2156
// Credits: TaranDahl
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.MinerOreDepleted.cpp (the jump) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

// Skip the check for Teleporter here; this is an unreasonable check.
// This check determines whether miners on a Guard mission near the refinery should return to the Harvest mission.
//
// Note: it also guards a second rule (0x74099E). A full miner that is on guard but still moving goes back to Harvest,
// wherever it is.
DEFINE_JUMP(LJMP, 0x740943, 0x740957);
