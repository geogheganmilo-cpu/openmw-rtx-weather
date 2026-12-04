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

#endif
