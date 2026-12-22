// TODO(phobos-import): Remove when the CnCNet YR client package ships a Phobos with this feature.
// Feature: No crash when the firer of a wave is right above or below its target
// Source: https://github.com/Phobos-developers/Phobos/pull/2476
// Credits: JerryDing07
// Missing in: Phobos 0.4.0.2 (7b8c37e1)
// TODO(spawner-copy): Delete src/Misc/Bugfixes.WaveDrawing.cpp (the hook) in the spawner, see SPAWNER-TODO.md.

#include <Utilities/Macro.h>

#include <GeneralStructures.h>

// The wave polygon rasterizer only handles polygons that are monotone in Y: it allocates its span buffer for maxY - minY
// rows and then appends one row per downward edge pixel while walking each side from the top vertex to the bottom one.
// When a non-magnetron wave's firer is horizontally at the same position as its target, WaveClass::Draw_NonMagnetic
// divides by the zero distance and all four side points collapse to the map origin. The polygon then folds back on itself,
// the walk goes down the same edge twice and writes past the end of the span buffer, crashing or corrupting the heap.
// Skip rasterizing such polygons. The span buffer stays null, so the caller does not draw the wave for that frame.
DEFINE_HOOK(0x63F080, WaveClass_RasterizePolygon_NonMonotoneFix, 0x5)
{
	enum { ReturnFromFunction = 0x63F2D9 };

	GET(const int*, pPolygon, ECX); // { int Count; Point2D* Points; }

	const int count = pPolygon[0];
	const auto pPoints = reinterpret_cast<const Point2D*>(pPolygon[1]);

	if (count < 3)
		return 0;

	int minY = pPoints[0].Y;
	int maxY = pPoints[0].Y;
	long long totalDown = 0;

	for (int i = 0; i < count; ++i)
	{
		const int y = pPoints[i].Y;
		const int nextY = pPoints[(i + 1) % count].Y;

		minY = Math::min(minY, y);
		maxY = Math::max(maxY, y);

		if (nextY > y)
			totalDown += nextY - y;
	}

	// Each side covers maxY - minY rows exactly once only if the polygon is monotone in Y.
	if (totalDown == static_cast<long long>(maxY) - minY)
		return 0;

	return ReturnFromFunction;
}
