// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: No crash when a sonic wave is drawn near the top of the screen
// Source: https://github.com/Phobos-developers/Phobos/pull/2474
// Credits: JerryDing07, NetsuNegi
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.WaveDrawing.cpp (the patches) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

// IsSonic wave drawing reads each pixel's source color up to 3 pixels ahead in the wave direction (ColorData indices
// 10-12 hold 3 times the direction step), so the drawing loops must stay 3 pixels inside the clip rectangle. The loops
// used when the ZBuffer does not wrap keep this margin, but the ones used when it wraps only keep 2 pixels, so a wave
// near the top edge of the screen can read above the surface buffer and crash. Magnetron drawing has the same 2 pixel
// margin, which is correct there as it clamps the color index to 9. Patch the wrapping loops to use 3 pixels as well.

// Wrapping ZBuffer, top-down loop: row top/bottom, column right/left.
DEFINE_PATCH(0x75FD24, 0x03); // lea edx, [eax+3]
DEFINE_PATCH(0x75FD33, 0xFD); // lea edx, [eax+ecx-3]
DEFINE_PATCH(0x75FD54, 0xFD); // lea edx, [ecx+edx-3]
DEFINE_PATCH(0x75FD78, 0x03); // lea edi, [ecx+3]
// Wrapping ZBuffer, bottom-up loop: row top/bottom, column right/left.
DEFINE_PATCH(0x760035, 0x03); // lea ebp, [edx+3]
DEFINE_PATCH(0x760044, 0xFD); // lea edx, [edx+ebp-3]
DEFINE_PATCH(0x760069, 0xFD); // lea edx, [ecx+edx-3]
DEFINE_PATCH(0x76007C, 0x03); // add ecx, 3
