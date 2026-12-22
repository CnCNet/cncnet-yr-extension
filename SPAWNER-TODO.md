# To remove from the spawner

The features below moved here from the spawner that players get, the branch [`yr-build`](https://github.com/11EJDE11/yrpp-spawner/tree/yr-build) of 11EJDE11/yrpp-spawner. The spawner still has them too. This list says what it can drop.

**When:** together with the first update of the client package that ships `CnCNet-YR-Extension.dll`, or later. Not earlier, and not without that DLL: many of these features change the game's logic, so a player who lacks them goes out of sync with the others.

**Until then** both DLLs have the code, which is safe. Where both hook the same address, the spawner's hook runs first.

**How:**

1. Compare the spawner's file with the one here. A change made there after the move has to be copied here first.
2. Delete what the entry names, and the helpers that only this code used. Files are in `src/Misc/` unless the entry says otherwise. When nothing is left in a file, delete it and its line in `Spawner.vcxproj`.
3. Build the hardened configuration `Release-CnCNetYR-Hardened`, because the other ones leave out code that players get.
4. When the client package ships that spawner, delete the entry here and the `TODO(spawner-copy)` line of its file.

Code that builds on a feature of the spawner does not move, see [AGENTS.md](AGENTS.md#code-from-the-spawner).

## Imports from Phobos

- [ ] `Bugfixes.MouseInterval.cpp`: the mouse cursor moves more than 60 times a second. Now in `src/PhobosImports/MouseInterval.cpp`. Then delete the `Overlap` line here as well.
- [ ] `Bugfixes.OffMapCrash.cpp`: aircraft that are shot down outside the map finish crashing. Now in `src/PhobosImports/OffMapCrash.cpp`.
- [ ] `Bugfixes.ParasiteLocation.cpp`: a parasite that is on the map no longer moves with its victim. Now in `src/PhobosImports/ParasiteLocation.cpp`.
- [ ] `Bugfixes.TunnelOwnerChange.cpp`: units that change their owner inside a tunnel no longer get stuck. Now in `src/PhobosImports/TunnelOwnerChange.cpp`.
- [ ] `Bugfixes.WallUntargetable.cpp`: units stop firing at a wall that was destroyed indirectly. Now in `src/PhobosImports/WallUntargetable.cpp`.
- [ ] `Bugfixes.WaveDrawing.cpp`, the eight patches: no crash when a sonic wave is drawn near the top of the screen. Now in `src/PhobosImports/SonicWaveMargin.cpp`.
- [ ] `Bugfixes.WaveDrawing.cpp`, the hook 0x63F080: no crash when the firer of a wave is right above or below its target. Now in `src/PhobosImports/WavePolygonOverflow.cpp`.
- [ ] `Bugfixes.MinerOreDepleted.cpp`, the jump: every miner next to its refinery goes back to work, not only Chrono Miners. Now in `src/PhobosImports/MinersReturnFromGuard.cpp`.
- [ ] `Bugfixes.MinerOreDepleted.cpp`, the hook 0x73EEA6: miners keep looking for ore when their field runs out. Now in `src/PhobosImports/MinersKeepHarvesting.cpp`.
- [ ] `Bugfixes.SellOnWall.cpp`, the hook 0x692AD6: no sell cursor for a vehicle that overlaps a wall. Now in `src/PhobosImports/SellWallCursor.cpp`.
- [ ] `src/Perf/Perf.VoxelShadowCache.cpp`, the patch 0x40F271 at the end: the voxel cache holds 128 MB instead of 4 MB. Now in `src/PhobosImports/VoxelCacheSize.cpp`.
- [ ] `Bugfixes.AIEnemySelection.cpp`, the hook 0x4FD616: AI players without an enemy no longer pick an ally. Now in `src/PhobosImports/AIAngerOnAllies.cpp`.
- [ ] `Bugfixes.SpawnedCommands.cpp`: spawned, enslaved and berserk units ignore the orders of their player. Now in `src/PhobosImports/EventControllability.cpp`.
- [ ] `Observers.Visibility.cpp`, the last hook (0x438D44) with its comment: observers see the Crazy Ivan bombs of all players. Now in `src/PhobosImports/ObserverBombVisibility.cpp`.
- [ ] `Bugfixes.SellOnWall.cpp`, the hook 0x4C6F55: sell events for units that cannot be sold are ignored. Now in `src/PhobosImports/SellEventCheck.cpp`.
- [ ] `Bugfixes.TreeCellInfantryOwner.cpp`: infantry walking through a cell with a tree no longer blocks it for other players. Now in `src/PhobosImports/TreeCellInfantryOwner.cpp`.
- [ ] `Bugfixes.ChronoNoRoom.cpp`: chronoshifted units stay where they are when there is no free cell. Now in `src/PhobosImports/ChronoshiftNoFreeCell.cpp`.
- [ ] `Bugfixes.MirageInsignia.cpp`: no veterancy insignia on enemy units that are disguised as trees. Now in `src/PhobosImports/TreeDisguiseInsignia.cpp`.
- [ ] `Bugfixes.DeployedInfantryDamage.cpp`: deployed infantry on slopes takes damage with Ares. Now in `src/PhobosImports/DeployedInfantryDamage.cpp`.

## Bug fixes

- [ ] `Bugfixes.AIEnemySelection.cpp`, the hooks 0x4FD538 and 0x4FD635: AI players pick the closest enemy. Now in `src/Ext/House/Hooks.AIEnemySelection.cpp`.
- [ ] `Bugfixes.AIDifficultyRules.cpp`: no reading past the end of short AI rules lists. Now in `src/Ext/Rules/Hooks.AIDifficultyLists.cpp`.
- [ ] `Bugfixes.StuckCheckHeadOn.cpp`: vehicles no longer blow up when a friendly unit walks at them. Now in `src/Ext/Unit/Hooks.StuckCheckHeadOn.cpp`.
- [ ] `Bugfixes.WarFactoryTether.cpp`: war factories are no longer blocked by a unit that got an order while leaving. Now in `src/Ext/Unit/Hooks.WarFactoryTether.cpp`. The spawner in the client package still lacks commit 27291530. Its hook runs first, so that part has no effect yet.
- [ ] `Bugfixes.ApproachTargetBridge.cpp`: units keep their target when they drive onto a bridge. Now in `src/Ext/Foot/Hooks.ApproachTargetBridge.cpp`.
- [ ] `Bugfixes.ClickDestination.cpp`: clicks on unreachable ground go to the nearest reachable cell. Now in `src/Ext/Foot/Hooks.ClickDestination.cpp`.
- [ ] `Bugfixes.FreeUnitPlacement.cpp`: a refinery's free miner is placed nearby when its cell is taken. Now in `src/Ext/Building/Hooks.FreeUnitPlacement.cpp`.
- [ ] `Bugfixes.PlanningMode.cpp`, the hook 0x4C7225: units continue their planned route when one of its orders is refused. Now in `src/Ext/Event/Hooks.RefusedPlannedOrder.cpp`.
- [ ] `Bugfixes.PlanningMode.cpp`, the hook 0x636CCC: units without planned orders leave the list of route owners. Now in `src/Misc/PlanningRouteOwners.cpp`.
- [ ] `Bugfixes.GroupCellAction.cpp`: a group acts on a click when the unit chosen to speak for it cannot. Now in `src/Misc/GroupCellAction.cpp`.
- [ ] `Bugfixes.FreedSlavesOwner.cpp`: freed slaves go to whoever destroyed their Slave Miner. Now in `src/Misc/FreedSlavesOwner.cpp`.

## Speed-ups

These files have the same path here. `Perf.cpp` starts `EmptyCells`, `Weapons`, `Detach`, `AStar` and `ThreatAllies`: delete their lines in `Perf.cpp` and `Perf.h` together with the file. When the public spawner gets one of the speed-ups, delete the file here instead.

- [ ] `src/Perf/Perf.cpp` and `src/Perf/Perf.h`, except what starts `Perf.MapRevealer.cpp` and `ShroudTracker`: checks for the hooks of other DLLs. Do this last. `Perf.MapRevealer.cpp` stays in the spawner, because the spectator and replay views need it, and so does `Perf.CellShadow.cpp`, which the public spawner has too.
- [ ] `src/Perf/Perf.EmptyCells.cpp`: target search skips empty cells.
- [ ] `src/Perf/Perf.Weapons.cpp`: weapon slots are read directly.
- [ ] `src/Perf/Perf.Detach.cpp`: only the objects that care are told when an object goes away.
- [ ] `src/Perf/Perf.AStar.cpp`: faster route search.
- [ ] `src/Perf/Perf.ThreatAllies.cpp`: allies are judged once per target search.
- [ ] `src/Perf/Perf.Blitters.cpp`: faster blitters.
- [ ] `src/Perf/Perf.FillRectTrans.cpp`: faster translucent rectangles.
- [ ] `src/Perf/Perf.HealthPips.cpp`: faster health pips.
- [ ] `src/Perf/Perf.LightRedraw.cpp`: only the lit area is redrawn when a light changes.
- [ ] `src/Perf/Perf.LightRetint.cpp`: tile drawers are kept when a trigger changes the lighting.
- [ ] `src/Perf/Perf.Spotlight.cpp`: faster spotlights.
- [ ] `src/Perf/Perf.TileBlit.cpp`: faster terrain tiles.
- [ ] `src/Perf/Perf.VoxelShadowMask.cpp`: faster masked shadows. The public spawner has an open pull request with the same code, number 127. If it is merged, delete the file here instead.
- [ ] `src/Perf/Perf.VoxelShadowCache.cpp`, the hook 0x73C459: shadows of airborne vehicles stay cached.
- [ ] `src/Perf/Perf.ZAdjust.cpp`: the depth of a unit is worked out once per frame.

## Features

- [ ] `ChronoHarvDetour.cpp`: `ChronoHarvDetourDistance`, the limit for how far a Chrono Miner goes to a free refinery. Now in `src/Ext/Unit/Hooks.ChronoHarvDetour.cpp`.
- [ ] `src/Spawner/PlacementCheck.cpp`: blocked building placements are refused on the click. Now in `src/Misc/PlacementCheck.cpp`.
