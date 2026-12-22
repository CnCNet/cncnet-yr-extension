# Credits

This page names the people whose work is part of CnCNet-YR-Extension. Everything that comes from another project is credited here.

## Features imported from Phobos

Features of a newer [Phobos](https://github.com/Phobos-developers/Phobos), used here until the CnCNet YR client package ships them. The names come from the Phobos changelog, its [credits page](https://github.com/Phobos-developers/Phobos/blob/develop/CREDITS.md), its commits and its source comments.

<!-- imports -->

- **A parasite that is on the map no longer moves with its victim** ([source](https://github.com/Phobos-developers/Phobos/pull/2140)) - NetsuNegi, Noble Fish
- **AI players without an enemy no longer pick an ally** ([source](https://github.com/Phobos-developers/Phobos/pull/1510)) - TaranDahl
- **Aircraft that are shot down outside the map finish crashing** ([source](https://github.com/Phobos-developers/Phobos/pull/2149)) - RAZER, TaranDahl
- **Chronoshifted units stay where they are when there is no free cell** ([source](https://github.com/Phobos-developers/Phobos/pull/2080)) - NetsuNegi, offset corrected by RAZER for the CnCNet Spawner
- **Deployed infantry on slopes takes damage with Ares** ([source](https://github.com/Phobos-developers/Phobos/pull/2529)) - TTopoo, hook by RAZER for the CnCNet Spawner
- **Every miner next to its refinery goes back to work, not only Chrono Miners** ([source](https://github.com/Phobos-developers/Phobos/pull/2156)) - TaranDahl
- **Infantry walking through a cell with a tree no longer blocks it for other players** ([source](https://github.com/Phobos-developers/Phobos/pull/1885)) - TaranDahl, adapted by RAZER for the CnCNet Spawner
- **Miners keep looking for ore when their field runs out** ([source](https://github.com/Phobos-developers/Phobos/pull/2157)) - TaranDahl
- **No crash when a sonic wave is drawn near the top of the screen** ([source](https://github.com/Phobos-developers/Phobos/pull/2474)) - JerryDing07, NetsuNegi
- **No crash when the firer of a wave is right above or below its target** ([source](https://github.com/Phobos-developers/Phobos/pull/2476)) - JerryDing07
- **No sell cursor for a vehicle that overlaps a wall** ([source](https://github.com/Phobos-developers/Phobos/pull/2109)) - RAZER, Starkku
- **No veterancy insignia on enemy units that are disguised as trees** ([source](https://github.com/Phobos-developers/Phobos/commit/693339c6cd28656005e9280efc01ccfa06233f11)) - Starkku, hook by RAZER for the CnCNet Spawner
- **Observers see the Crazy Ivan bombs of all players** ([source](https://github.com/Phobos-developers/Phobos/commit/83adabfb48ae426b2aa906386b608abcadea8144)) - NetsuNegi, Noble Fish, Ollerus (Coronia)
- **Sell events for units that cannot be sold are ignored** ([source](https://github.com/Phobos-developers/Phobos/pull/2109)) - RAZER, Starkku, Noble Fish
- **Spawned, enslaved and berserk units ignore the orders of their player** ([source](https://github.com/Phobos-developers/Phobos/pull/2311)) - TaranDahl, Noble Fish
- **The mouse cursor moves more than 60 times a second** ([source](https://github.com/Phobos-developers/Phobos/pull/1758)) - Fridge
- **The voxel cache holds 128 MB instead of 4 MB** ([source](https://github.com/Phobos-developers/Phobos/commit/4038de41c9518c97da25ac73abab91be2a20a9fe)) - Ollerus (Coronia), CrimRecya
- **Units stop firing at a wall that was destroyed indirectly** ([source](https://github.com/Phobos-developers/Phobos/pull/1861)) - NetsuNegi, Noble Fish
- **Units that change their owner inside a tunnel no longer get stuck** ([source](https://github.com/Phobos-developers/Phobos/pull/2238)) - NetsuNegi

<!-- end of imports -->

This list is filled by `check_imports.py --credits` from the comments in `src/PhobosImports/`. Change the credits there.

## Code from the CnCNet Spawner

Fixes and speed-ups from CnCNet's own build of the Spawner, the branch [`yr-build`](https://github.com/11EJDE11/yrpp-spawner/tree/yr-build) of 11EJDE11/yrpp-spawner, licensed under the GPL v3 or later, Copyright (C) 2026-present CnCNet:

- **RAZER**:
  - The check for the spots that trees take (`src/PhobosImports/TreeCellInfantryOwner.cpp`)
  - The hook (`src/PhobosImports/TreeDisguiseInsignia.cpp`)
  - The hook that takes out the jump of Phobos (`src/PhobosImports/DeployedInfantryDamage.cpp`)
  - AI players pick the closest enemy (`src/Ext/House/Hooks.AIEnemySelection.cpp`), based on a fix by TaranDahl in Phobos
- **EJ (11EJDE11)**:
  - No reading past the end of short AI rules lists (`src/Ext/Rules/Hooks.AIDifficultyLists.cpp`)
  - Vehicles no longer blow up when a friendly unit walks at them (`src/Ext/Unit/Hooks.StuckCheckHeadOn.cpp`)
  - War factories are no longer blocked by a unit that got an order while leaving (`src/Ext/Unit/Hooks.WarFactoryTether.cpp`)
  - Units keep their target when they drive onto a bridge (`src/Ext/Foot/Hooks.ApproachTargetBridge.cpp`)
  - Clicks on unreachable ground go to the nearest reachable cell (`src/Ext/Foot/Hooks.ClickDestination.cpp`)
  - A refinery's free miner is placed nearby when its cell is taken (`src/Ext/Building/Hooks.FreeUnitPlacement.cpp`)
  - Units continue their planned route when one of its orders is refused (`src/Ext/Event/Hooks.RefusedPlannedOrder.cpp`)
  - Units without planned orders leave the list of route owners (`src/Misc/PlanningRouteOwners.cpp`)
  - A group acts on a click when the unit chosen to speak for it cannot (`src/Misc/GroupCellAction.cpp`)
  - Freed slaves go to whoever destroyed their Slave Miner (`src/Misc/FreedSlavesOwner.cpp`)
  - Checks for the hooks of other DLLs (`src/Perf/Perf.cpp`)
  - Target search skips empty cells (`src/Perf/Perf.EmptyCells.cpp`)
  - Weapon slots are read directly (`src/Perf/Perf.Weapons.cpp`)
  - Only the objects that care are told when an object goes away (`src/Perf/Perf.Detach.cpp`)
  - Faster route search (`src/Perf/Perf.AStar.cpp`)
  - Allies are judged once per target search (`src/Perf/Perf.ThreatAllies.cpp`)
  - Faster blitters (`src/Perf/Perf.Blitters.cpp`), which also reproduce the translucency fix by Apollo in Phobos
  - Faster translucent rectangles (`src/Perf/Perf.FillRectTrans.cpp`)
  - Faster health pips (`src/Perf/Perf.HealthPips.cpp`)
  - Only the lit area is redrawn when a light changes (`src/Perf/Perf.LightRedraw.cpp`)
  - Tile drawers are kept when a trigger changes the lighting (`src/Perf/Perf.LightRetint.cpp`)
  - Faster spotlights (`src/Perf/Perf.Spotlight.cpp`)
  - Faster terrain tiles (`src/Perf/Perf.TileBlit.cpp`)
  - Faster masked shadows (`src/Perf/Perf.VoxelShadowMask.cpp`)
  - Shadows of airborne vehicles stay cached (`src/Perf/Perf.VoxelShadowCache.cpp`)
  - The depth of a unit is worked out once per frame (`src/Perf/Perf.ZAdjust.cpp`)
  - `ChronoHarvDetourDistance` (`src/Ext/Unit/Hooks.ChronoHarvDetour.cpp`)
  - Blocked building placements are refused on the click (`src/Misc/PlacementCheck.cpp`)

## Code and files the project started with

From [Phobos](https://github.com/Phobos-developers/Phobos), licensed under the GPL v3:

- **Belonit (Gluk-v48)**:
  - Memory patches and patch macros (`src/Utilities/Patch.*`, `src/Utilities/Macro.h`)
  - Project files, version resource and editor settings
- **Kerbiter (Metadorius)**:
  - Build scripts, editor settings and code style
  - The layout of the README
- **ZivDero** - patch macros for jumps to functions
- **Otamaa (Fahroni, BoredEXE)** - macros for values at fixed addresses (`Make_Global`, `Make_Pointer`)
- **Noble Fish** - parts of the project files
- **TaranDahl (航味麻酱)** - the list of Ares hooks, with Noble Fish

From the [CnCNet Spawner](https://github.com/CnCNet/yrpp-spawner), licensed under the GPL v3, Copyright (C) 2022-present CnCNet:

- **Belonit (Gluk-v48)** - build and release workflows, project files, the version resource and the hook that logs the version at startup
- **Kerbiter (Metadorius)** - parts of the workflows and the project files
- **shmocz** - a fix for applying memory patches (`Patch::Apply`)

From other projects:

- **[Ares developers](https://github.com/Ares-Developers)** - the original YRpp and Syringe, and the hooks that our list describes
- **[YRpp](https://github.com/Phobos-developers/YRpp) contributors** - the description of the game's classes and functions, used as a submodule
- **Microsoft** - [vswhere](https://github.com/microsoft/vswhere) (`scripts/vswhere.exe`), licensed under the [MIT License](scripts/vswhere.LICENSE.txt)
