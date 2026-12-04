#ifndef OPENMW_COMPONENTS_RTXVULKAN_SHADERS_LIB_ROOFS_GLSL
#define OPENMW_COMPONENTS_RTXVULKAN_SHADERS_LIB_ROOFS_GLSL

#include "look.h"
#include "scene.h"

#include "bindings.glsl"

/// The roof map, `GpuTables::mRoofHeights`: written by `roofmap.rgen` and read by `wetted`.
layout(buffer_reference, scalar, buffer_reference_align = TABLE_ALIGN_ROWS) buffer RoofHeights
{
    float at[];
};

/// Where the roof map's first square starts in the world's XY: the eye's square, snapped to the grid, less half the
/// map, so a square stays where it is in the world while the eye walks inside it, and the map and every reader agree
/// without a word passed between them.
vec2 roofCorner()
{
    return (floor(frame.mOrigin.xy / ROOF_TEXEL) - float(ROOF_TEXELS / 2u)) * ROOF_TEXEL;
}

/// The height of the topmost static over the world's XY `at`, or `ROOF_NONE` where nothing is, past the map's edge,
/// and in a frame whose block names no map.
///
/// A select and not a branch for the edge; the branch on the address is the whole frame's.
float roofAt(vec2 at)
{
    if (frame.mTables.mRoofHeights == uint64_t(0))
        return ROOF_NONE;

    const ivec2 square = ivec2(floor((at - roofCorner()) / ROOF_TEXEL));
    const int last = int(ROOF_TEXELS) - 1;
    const bool inside = all(greaterThanEqual(square, ivec2(0))) && all(lessThanEqual(square, ivec2(last)));
    const ivec2 held = clamp(square, ivec2(0), ivec2(last));
    const float height = RoofHeights(frame.mTables.mRoofHeights).at[held.y * int(ROOF_TEXELS) + held.x];
    return inside ? height : ROOF_NONE;
}

/// How far the world's XY `at` lies under the ground round it, in world units, from the basin map
/// (`basinmap.rgen`): nought on the flat and on a steady slope, more in a dip the water runs down into. Read between
/// the four nearest squares so a puddle's edge is not the map's grid; nought past the map and with no map.
float basinAt(vec2 at)
{
    if (frame.mTables.mRoofHeights == uint64_t(0))
        return 0.0;

    const vec2 local = (at - roofCorner()) / ROOF_TEXEL - 0.5;
    const ivec2 base = ivec2(floor(local));
    const vec2 f = local - vec2(base);
    const int side = int(ROOF_TEXELS);
    const int last = side - 1;
    const int plane = side * side;
    const bool inside = all(greaterThanEqual(base, ivec2(0))) && all(lessThan(base, ivec2(last)));
    const ivec2 low = clamp(base, ivec2(0), ivec2(last));
    const ivec2 high = clamp(base + ivec2(1), ivec2(0), ivec2(last));

    RoofHeights map = RoofHeights(frame.mTables.mRoofHeights);
    const float a = map.at[plane + low.y * side + low.x];
    const float b = map.at[plane + low.y * side + high.x];
    const float c = map.at[plane + high.y * side + low.x];
    const float d = map.at[plane + high.y * side + high.x];
    const float depth = mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
    return inside ? depth : 0.0;
}

#endif
