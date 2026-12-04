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

/// The height of the four squares' samples nearest the world's XY `at`, and how far `at` stands between them: the
/// pair of reads `openAt` and `groundAround` interpolate, plane `plane` of the map. A square past the map's edge reads
/// `ROOF_NONE`.
struct RoofCorners
{
    vec4 mHeights;
    vec2 mBetween;
};

RoofCorners roofCornersAt(vec2 at, int plane)
{
    const vec2 local = (at - roofCorner()) / ROOF_TEXEL - 0.5;
    const ivec2 base = ivec2(floor(local));
    const int side = int(ROOF_TEXELS);
    const int last = side - 1;
    RoofHeights map = RoofHeights(frame.mTables.mRoofHeights);

    vec4 heights;
    for (int corner = 0; corner < 4; ++corner)
    {
        const ivec2 square = base + ivec2(corner & 1, corner >> 1);
        const bool inside = all(greaterThanEqual(square, ivec2(0))) && all(lessThanEqual(square, ivec2(last)));
        const ivec2 held = clamp(square, ivec2(0), ivec2(last));
        const float height = map.at[plane * side * side + held.y * side + held.x];
        heights[corner] = inside ? height : ROOF_NONE;
    }
    return RoofCorners(heights, local - vec2(base));
}

/// How open to the sky a point at the world's XY `at` and height `height` is, from nought under cover to one in the
/// open: each of the four nearest squares answers whether its roof stands over `height`, and the answers are
/// blended between them, so cover's edge is a ramp a square wide and not the map's grid. One with no map.
float openAt(vec2 at, float height)
{
    if (frame.mTables.mRoofHeights == uint64_t(0))
        return 1.0;

    const RoofCorners corners = roofCornersAt(at, 0);
    const vec4 open = vec4(lessThanEqual(corners.mHeights, vec4(height)));
    return mix(mix(open.x, open.y, corners.mBetween.x), mix(open.z, open.w, corners.mBetween.x), corners.mBetween.y);
}

/// The height the ground round the world's XY `at` stands at, from the map's second half (`basinmap.rgen`): what water
/// on a surface at its own height would run down to or up against. A surface under it lies in a dip, whether out in
/// the open or under a wagon, and one over it on a slope, a roof or a deck. Read between the four nearest squares;
/// `ROOF_NONE` past the map and with no map.
float groundAround(vec2 at)
{
    if (frame.mTables.mRoofHeights == uint64_t(0))
        return ROOF_NONE;

    const RoofCorners corners = roofCornersAt(at, 1);
    const vec4 h = corners.mHeights;
    return mix(mix(h.x, h.y, corners.mBetween.x), mix(h.z, h.w, corners.mBetween.x), corners.mBetween.y);
}

#endif
