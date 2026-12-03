# Proposal: wet weather in the trace (fork: geogheganmilo-cpu/openmw-rtx-weather)

Rain that soaks what it falls on: open ground and the tops of things darken and turn glossy while it
rains, water stands in patches on flat ground, the drops ring on it, and all of it dries afterwards.
Ground mist at dawn and off drying ground is a later step, in the fog volume.

## What is already in the tree

- `Rtx::FrameWorld` carries the weather to the frame block: `mRainOnWater` (rain falling now,
  `Precipitation::getRainOnWater`), `mOutdoors`, `mShelterHeight`, `mWaterTime`, and which weather is
  over the eye and which is arriving (`CloudCrossing`).
- `lib/sea.glsl` `rainSlope` draws the drops' rings procedurally on a lattice of impacts, keyed on the
  cell and the water clock: it can ring any horizontal surface, not only the sea.
- `spriteshelter.rgen` decides "under a roof" with one ray straight up, masked by `shelterMask`.
- `lib/surface.glsl` `resolve` builds every `Surface` every stage lights: albedo, `mSpecular` (F0),
  `mRoughness`, normals. Vanilla surfaces have no specular half (`gloss.glsl` returns early on
  `!HAS_MAPS || mSpecular == 0`).

## Design

1. **Wetness on the host** (`apps/openmw/mwrender/rtx`, beside `skyreader.cpp`): a value 0..1 that rises
   while rain falls on an outdoor eye and falls afterwards, on the game clock, so waiting through a storm
   soaks the ground. Two more frame-block floats beside `mRainOnWater`: `mWetness` and `mPuddles`.
2. **Where the rain reaches: a shelter map.** One launch a frame over an N×N grid around the eye, snapped
   to its texels so it does not swim, one ray down from `origin.z + shelter height` per texel, storing the
   height of the first thing met (`shelterMask`). A surface is open to the rain where it stands at or
   above the map's height at a point stepped a little out along its normal — which also wets the walls
   rain can blow onto. Deterministic per position, so every stage and the denoisers agree; one lookup per
   resolve instead of a ray per resolve per stage. Outside the grid, everything counts as open.
3. **The wet surface** (a `wetted(inout Surface)` after `resolve`, outdoors and `mWetness > 0`):
   - albedo darkened toward ~55%, less on what is already dark or metal;
   - a specular half where there was none: `mSpecular` at least water's F0 (0.02) times wetness, and
     roughness pulled down (floors further than walls) — `HAS_MAPS` must not compile the half out when
     the scene can be wet;
   - **standing water** on near-horizontal open surfaces: a world-space noise mask grown by `mPuddles`;
     inside it albedo under water (~35%), roughness ~0.02, the normal flattened to the geometric one;
   - **rings**: `rainSlope` tilting the normal on standing water at full strength and on soaked ground
     faintly, by `mRainOnWater`, so rings stop when the rain does even while the water stays.
4. **Settings** in `[RTX]`: `wet weather = true`, `puddles = 1.0` (0..2), `wet soak hours = 1.0`,
   `wet dry hours = 4.0`.

## Grown since: the whole weather (the user's ask)

As close as the trace can come to the Reddit rain-shader video: soaked ground with the drops ringing on it
everywhere, rain that thickens the air, plus snow that settles and fog that builds up.

- **Rings on soaked ground**: `groundRings` in `surface.glsl`, the sea's lattice turned a key apart, tilting the
  shading normal and shading crest and trough on the tops of things once the ground is soaked, while
  `mRainFalling` (the weather's own rain, not the ini's water ripples) is above nought.
- **Snow cover**: `GroundWeather::getSnow`, settling under snow and blizzard, melting after, faster in rain;
  the tops whiten through a world-space noise so a cover partway there lies in patches.
- **Fog that builds up**: `GroundWeather::getMist` banks the open air toward fog, half of rain, the mist off
  drying ground and a dawn's, over three quarters of an hour; `bankUp` thickens the extinction and lowers the
  layer by `fog build up`.
- **Still to come**: the shelter map (roofs keep it dry and snow-free), standing water, wind on the rain's
  slant, and whatever the user means by weather patterns.

## Order of work

1. Host wetness + frame-block fields + `wetted` with exposure = 1 everywhere outdoors (no map yet):
   proves the look in one build.
2. The shelter map launch, and `wetted` reading it.
3. Standing water and rings.
4. Settings, then the mist in `fogvolume`.

## Costs

One extra launch a frame (N×N rays, a few thousand, terminate-on-first-hit) and some ALU per resolve.
Upstream merges: touches `surface.glsl`, `visibility.h`, `frameworld.*`, the sky reader and the trace
chain; keep the additions in new files where the folder order allows.
