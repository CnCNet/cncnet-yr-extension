// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: The voxel cache holds 128 MB instead of 4 MB
// Source: https://github.com/Phobos-developers/Phobos/commit/4038de41c9518c97da25ac73abab91be2a20a9fe
// Credits: Ollerus (Coronia), CrimRecya
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Perf/Perf.VoxelShadowCache.cpp (the patch at the end) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

// The cache is one block of memory. When it is full, the game throws away every voxel image in it.
DEFINE_PATCH(0x40F271, 0x00, 0x00, 0x00, 0x08); // 128M voxel cache
