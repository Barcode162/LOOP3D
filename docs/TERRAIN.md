# Terrain: the masterplan (land, water, ground, plants and the tools)

The owner's order, 2026-12-05: *our world-generation toolkit is weak. Study what the big tools and games use,
study the maths, then five of you make the best plan: one MASTERPLAN for the whole terrain side. Land like
Skyrim and The Witcher, inspired by real life. Extreme tool power at very low cost. Check every obvious choice
for a better one, even by 1%. The land is permanent now, so its materials are redone professionally: real grass,
plants and ground.*

Written by a panel of five: the lead, a geologist, a tools designer, a phone rendering engineer, and an art
director and ecologist. The research behind it, and the lead's first draft, are in `work/TERRAIN-BRIEF.md`.
**State: framed.** Nothing here is built yet. Reviewed twice by the panel (round two's corrections are in section 18). Numbers marked *est.* are estimates; *measured* means someone timed
it. This page replaces ROADMAP track W and track A steps 1 to 7 and 9; where it disagrees with an older page,
section 17 lists the change.

---

## 0. On one page (for the owner)

**What you will be able to do.** Open a new land and pick a picture, say "Alpine valley". Paint where mountains
rise and watch rain carve them in seconds, with rivers finding their own way down. Slide an ice age, and the
valleys turn into the U-shapes, cirques and fjords of Skyrim. Tap a hollow to fill a lake. Draw a road and the
land levels itself along it. Paint "pine forest" on the slopes and "meadow" on the valley floor: the trees, the
ground, the grass, the flowers and the stones all follow, each where it would really grow. Then walk it on your
phone at 60 frames a second. Grass moves in waves of wind you can watch cross the field. The forest runs to the
horizon. Mountains go blue in the haze, and at sunset their shadows sweep across the valleys.

**The ten ideas that make it powerful and cheap**
1. **Land made the way nature makes it.** Mountains are lifted and water cuts them. A few quick passes give a whole
   range, fast enough to run live while you paint.
2. **Rock in layers.** Hard bands make cliffs, ledges and waterfalls by themselves. The same bands colour the
   cliffs and decide what you can climb.
3. **Fine detail is worked out, not stored.** Gullies down to your feet come from a formula, so a generated
   world's shape downloads as a few kilobytes of text (heavily hand-edited ground fetches its edits instead, when
   that is quicker).
4. **The same land on every phone.** Every device builds the identical land from the text, to the byte, so many
   players can stand on it together.
5. **One set of facts chooses what grows and lies everywhere.** Warmth, wetness, light, soil and slope pick the
   ground, the grass, the plants and the stones together. Grass never grows on spruce needles.
6. **The ground is painted once and read once.** Each patch of ground is worked out once when it comes into view,
   then simply read every frame: about 80% cheaper than blending layers every frame (*est.*).
7. **Grass made fresh every frame on the graphics chip.** Real blades, nothing stored, and no cut-out tricks that
   slow the iPhone's chip.
8. **One forest at every distance.** The tree beside you, the far tree cards and the forest roof on the horizon
   all come from the same placement.
9. **One wind and one land shadow for everything.** Grass, trees, water ripples and fog all read the same wind
   and the same mountain shadow.
10. **Every edit is a line of text.** Undo, history and sharing come free, and the land keeps its own file.

**The order.** Six streams, several chats at once (section 15). Each step is one thing you can see on the phone.
The first one measures your phone, because every number in this plan is a guess until your phone times it.

**The first place, the owner's choice (2026-12-05):** the valley floor, finished to the bar before anything else
(end of this page).

---

## 1. Three levels for each part (NORTH 2)

| Part | Where we are | The best that exists | What's possible (our aim) |
|---|---|---|---|
| Shape | noise + droplet erosion on one map; an 8 km island at 32 m a cell; peaks 489 to 597 m where 1 to 2 km were promised (*measured*) | Gaea 2.2/3, World Machine, Houdini: GPU erosion, glaciers, offline, on a desktop | geology painted live on a phone: uplift, rock beds, an ice-age slider, falls that walk back into a plateau |
| Detail | none past the mesh | stored 1 m maps, hand sculpting | a gully function from continent to 10 cm, identical for feet and eye, nothing stored |
| Drawing | chunk meshes remade at a step; 4 km far clip | Witcher 3 clipmaps; Far Cry 5 GPU quadtree; Unreal Nanite landscape | one patch grid from your feet to the horizon, under 0.1 ms (*est.*) |
| Ground | one surface per terrain | Unreal runtime virtual texture; MicroSplat; the Witcher's slope rule | composed once into a cache, ASTC-compressed live, weather per pixel |
| Surfaces | 3 ground recipes, speckle-grade | Substance Designer graphs, Megascans | recipes with scatter and leaf, stone and needle shapes, measured against CC0 scans |
| Grass | CPU tufts | Ghost of Tsushima / Yotei GPU blades | six species, waves of wind with light on them, under 0.6 ms (*est.*) |
| Trees | recursive tubes with leaf blobs | SpeedTree; Nanite Foliage (Witcher 4 demo) | light-grown species, solid leaf shapes, one forest at every distance |
| Water | a flat sheet | Unreal Water, RDR2, Ghost of Yotei | rivers from discharge, six true water kinds, falls at hard lips, the sea boats ride |
| Tools | none | Unreal Landscape + PCG, Unity Terrain Tools, World Creator | the feature table of section 9.6, plus live geology, history and cost |

## 2. The rules this plan keeps

Phone first (iPhone 15 Pro Max, Safari, WebGPU only, 60 fps, FOUNDATION's 16.7 ms frame plan). Live light only:
nothing is lit ahead of time; caches of shape and material are allowed, and caches of light are redone when
something changes. From scratch: ideas are free, other people's code is not (no MPL, GPL or CC-BY code copied).
Free. Text is the source. One way to do each thing. Every asset licensed and credited. Framed, working, finished.

## 3. The big decisions

Each decision names who argued for it; section 18 records where the panel corrected the lead.

- **D1. One Land, three scales** (geologist). `HeightMap`, `WorldMap` and the streamed ground become one `Land`.
  **L0 bones:** 16 m cells (32 m past 16 km), made by geology on the CPU. **L1 ground:** 1 to 2 m cells in
  256 m tiles: the bones smoothed up, plus the gully function, rivers, roads and edits. **L2 detail:** 1 m to
  10 cm, worked out from the same gully function at draw time, on the GPU for the eye and on the CPU for feet.
- **D2. Cook anywhere, same bytes** (geologist, tools). WebAssembly arithmetic is exactly rounded and has no fused
  multiply-add, so the same `.wasm` gives the same bits on every phone, PC and server (the server runs it under
  Node). The cook uses no relaxed SIMD and calls no C-library maths (`pow`, `exp` and `log` differ in the last bit
  between libraries): it has its own polynomial functions, and the native build turns off fused multiply-add
  (`-ffp-contract=off`), so quick native checks prove determinism in seconds. Cooked heights are whole numbers of
  1/1024 m; sorts break ties by index; noise and placement use integer hashes; areas are counted in whole cells.
  **Each tile is cooked or fetched, whichever is cheaper:** generated ground is always cooked on the device; a
  tile with so many hand edits that replaying them would be slow (20,000 strokes could take 20 s of phone time,
  *est.*) is fetched as its whole-number delta by fingerprint (*est.* 20 to 60 KB compressed) and its hash checked.
  The bytes are the same either way. A test proves it (WG2).
- **D3. The bones: the steady state, damped** (geologist, measured). Rivers cut until uplift and cutting balance;
  that balance is one upstream pass per round, `h = h_receiver + Δx·S`, where S is the gentler of the river's
  slope `(U/(K·A^m))^(1/n)` and the hillslope's (Roering's creep at steady state, rounded tops and straight
  threshold slopes, no extra passes). Run undamped, it never settles; damped by half, coarse to fine
  (129² → 257² → 513² → 1025²), the stream-power stage settles in **369 ms native to 1025²** (*measured*; Hack's
  h 0.42 to 0.56). The whole bones (with lakes, ice, climate, masks and coasts) take *est.* 1.5 to 2.5 s native and
  2.5 to 6 s on the phone at first open; while painting, re-solves run at 257² (*est.* 15 to 25 ms). Drainage on the
  CPU, not the GPU: exact, one implementation, fast enough.
- **D4. The ice age without time steps** (geologist). Snow above the equilibrium line, routed as a balance flux;
  the ice surface from one sweep of perfect plasticity (`|∇s|·H = 11.1 m`); erosion `∝ speed²`; 10 to 20 sweeps
  (*est.* 12 ms each at 257²). The lead's shallow-ice time steps would need about 3×10⁸ steps: dropped.
- **D5. The gully function, one formula written twice** (geologist, rendering). Stripes along the steepest way
  down, each octave steering the next, so small gullies branch off big ones (the idea behind clayjohn's 2018 noise
  and Rune Skovbo Johansen's 2025-26 erosion filter; our own code). It cuts up to 1 to 3 m, so the feet must use
  it too: the GPU runs it for the picture, the CPU for feet, physics and the server, and a test holds them within
  1 cm. A named exception, like the BSDF. Its depth fades to nothing near the local water level (by the height
  above the nearest channel) and under a "built" mask written by roads, pins and flatten lines, so lake rims, roads
  and town pads are never notched.
- **D6. The rock beds are one truth** (geologist, art). A text column of beds (thickness, hardness, resting
  slope, soluble, joint spacing, colour), folded. The same beds carve the land, band the cliffs, recess soft rock
  under hard (overhangs), set waterfall lips and caves, shape boulders, colour the stones that fall from them, and
  decide what a player can climb (soft rock rests near 33°, hard beds stand above 55°).
- **D7. One set of fields chooses everything that grows and lies** (art). Warmth, wetness, light, soil depth,
  slope, wind exposure, snow, canopy shade and disturbance (fire, storm, avalanche, village use) choose the ground
  surface, the grass, the ground cover and the debris together; the canopy's species is an input too, so needles
  lie under spruce and beech leaves under beech. Brushes paint fields or biomes: painting "mud" is a preset that
  writes wetness, trampling and soil, so the rules pick mud and its edges blend. A true override, only for surfaces
  no field reaches (cobbles, a farm plot), multiplies each placement layer's suitability by numbers on the surface's
  card (mud: grass ×0, debris ×1); hand paint wins for ground and cover, and only "keep clear" removes trees. The
  override has its own channel in the clipmap and in the scatter's density.
- **D8. Drawing** (rendering). The land's data in a camera-centred clipmap (8 levels × 512², a 16-bit height in
  steps of 1 cm × 2^level above each level's base, plus water height, canopy top and flags; a level's step widens
  when its window holds more than 655 m × 2^level of relief, as a fjord wall can). Normals are worked out from the
  heights *before* rounding and kept octahedral in 2 × 8 bits beside them (4 MB): 16-bit steps would band a low sun
  into contour stripes. A fine patch's edge vertices blend toward the coarser level's height as they morph (one more
  read), and coarser levels are made by picking samples, never averaging, so level borders never crack. The
  triangles: one indexed 16×16 patch grid, chosen on the CPU (about 600 nodes, *est.* 0.05 ms), CDLOD morphing with the distance
  scaled by a smooth roughness field (fewer triangles on flat land, no cracks). Engine-wide groundwork first:
  **reversed-Z with an infinite far plane** (the depth step at 4 km goes from 19 m to 0.5 mm, and the 4 km clip
  goes away) and **a solid visibility pass before a cut-out one** (today one pipeline can discard, which switches
  off the iPhone's hidden-pixel removal for everything).
- **D9. The ground, painted once and read once** (lead, rendering, art). A texture clipmap (10 levels × 1024²,
  1 cm × 2^level a texel) composes the three strongest surfaces per texel by the rules: height-blended,
  hex-tiled, with strata, banks and flow colour. It keeps colour, roughness, surface gradient, cavity and
  porosity, and is **ASTC-encoded live** in compute (*est.* 105 → 26 MB) by the engine's one ASTC encoder, which has
  a quality setting: fast for the cache, a fuller search for cooked surface tiles (made once, seen at your feet).
  Rain, snow and season are applied per pixel on top (a weather change costs nothing to recompose). Within about 8 m
  the two strongest surfaces add their own detail (normal and height, 2 to 4 reads, colour still from the cache),
  fading out over 6 to 10 m, so no surface vanishes at a ring (*est.* +0.15 ms); cliffs over 45° are shaded
  biplanar. About 3 to 6 texture reads a pixel against about 24 for direct blending (*est.*).
- **D10. Recipes are the source; scans are the ruler** (art). Each surface is a recipe (about 2 KB) and is cooked
  and cached by fingerprint. A CC0 scan's *statistics* (about 4 KB: colour histograms, the spectra of brightness
  and height, feature sizes), with its link on the card, are the bar it must meet. Scans are never shipped as the
  surface: their colours hold left-over shadow that fights a moving sun. Fallback, only if organic litter fails the
  ruler after honest tries: a CC0 leaf atlas (about 0.3 MB) as the shapes a recipe scatters.
- **D11. One scatter pipeline** (lead, rendering, art). Ranked blue-noise tiles: a point is kept when its 16-bit
  rank is below the 8-bit density there, by integer hash, so placement is the same on every machine. The GPU makes
  grass, flowers, pebbles, twigs and far trees from it each frame (nothing stored); the CPU places the nearby trees
  and boulders you can bump into with the same formula. Species by an integer lottery weighted by suitability^k,
  times each species' clump field (sized by how its seed travels), over 8-bit suitabilities cooked on the CPU, so the
  CPU and GPU pick the same species where near trees hand over to far ones.
- **D12. One wind, one land shadow** (rendering). A 128² wind field over 256 m: an analytic base the CPU and server
  share, plus gusts you can watch travel, plus a trample map. And a sun sweep over every land level:
  `S(x) = max(h(x), S(x−d) − |d|·tan(elevation))`, one O(N) pass redone as the sun moves (live); each level starts
  from the coarser level's shadow at its sun-facing edge, so mountains outside a level still shade it. A point is in the
  land's shadow if it is below S: one read for any pixel, blade or fog cell. The land is never drawn into the
  shadow cascades; they hold objects only.
- **D13. One forest at every distance** (rendering, art). Near (within about 20 m): broadleaf leaves as single
  solid leaves (4 to 6 triangles) in twig assemblies, so sky shows through and light comes through them; 20 to 70 m:
  solid clump outlines; never discarded. Middle, on crests and forest edges: hemi-octahedral impostors. Inside forests from
  about 300 m and everywhere past about 600 m: the land's canopy channel raises the ground to the treetops, with a
  crown splatted into the far ground cache for each tree. All of it from the same placement points, so the far
  forest is the forest you walk into, and it shades the valleys through the sweep.
- **D14. Water comes from the land** (geologist, rendering, art). Discharge from rain over each river's catchment;
  width, depth and speed from discharge; meanders only on flat valley floors; lakes at their spill level, or lower
  where evaporation wins (salt flats); falls where a river steps over a hard bed; coasts by wave exposure. Hand edits
  win: water routes on the *edited* ground, by a local Priority-Flood over the touched tiles fed by the bones' inflow,
  so a hand-built dam holds its lake. Drawn in one forward pass on the same patch tree; six water kinds by what is in
  the water.
- **D15. The land file** (tools). A land lives in `projects/<p>/land/<name>.loop`, in layers of edit lines.
  The exact CPU brush runs *while* you drag (one dab *measured* 0.010 ms) and the GPU only draws. History is a log
  of line operations: unlimited, kept across reloads, a few kilobytes. Today's undo copies the whole script 120
  times and the save fails silently past about 5 MB, so lands must not live in the scene text.

## 4. The land's shape (stream L)

### 4.1 The data
**L0 bones, 13 bytes a cell:** height (f32); drainage area as log₂ of whole cells (u16); flow direction (Rho8, 3
bits) with flags for lake, sink, coast, river and fall (u8); rock bed (u8); rain (u8); height above the nearest
channel, HAND, in 0.25 m (u8); wetness index (u8); deposit kind and depth (u8); ice-age ice in 4 m (u8); lake id
(u16, sparse). 1025² = 13.6 MB, kept in the browser's private file store by fingerprint (today's `WorldMap`:
about 30 bytes a cell).
**L1 tiles (256 m):** height (whole 1/1024 m in the cook; uploaded as 16-bit over a tile base); normal (rg8); geo
(rgba8: flow, wetness, deposit, bed, plus a hole bit for cave mouths and a built bit for roads and pads). About 132 KB a tile (*est.*), made by CPU
workers in about 17 ms a tile native (*est.*).
**Lines** (rivers and roads share one "line carves land" function, today's `levelForRoad` grown up): the river graph
(a node every ~16 m: position, discharge, width, depth, bed), lakes (level, spill, open, closed or playa), falls
(top, bottom, width, discharge), coast pieces and their kind.
**Fingerprints:** bones = hash(land recipe); tile = hash(bones, tile, the lines and strokes touching it); rock skin =
hash(tile).

### 4.2 The bones (D3, D6)
- Pass 1 uses Priority-Flood (Barnes 2014) for a valid drainage tree; later passes use steepest descent, already
  pit-free (3× faster a pass, *measured*). Receivers by Rho8 with a hashed choice, so channels don't lock to 45°.
- Rock beds are climbed exactly within a pass: in bed b the slope is constant, so the run to its top is
  `(top − z)/S_b`; usually 0 or 1 bed boundary is crossed a step.
- Controls a designer understands: **peak height** (one rescale of uplift hits a target exactly, since heights scale
  with U when n = 1); **ridge spacing** (first valleys are `(D/K)^(1/(2m+1))` apart: halving it means dividing D/K by
  about 3.7); **pins** (a town, a pass or a lake level held at a height); **age** (the χ transform: after a drop in
  base level, the knickpoint sits at `χ_k = K·A₀^m·t`; cells below take the new profile, the rest keep the old
  plateau, so an age slider walks waterfalls and gorges back into a tableland in one pass).
- Flat valley floors where HAND is under 2 to 3 bankfull depths and the slope under 1%: 6 to 10 river widths wide
  (*est.*), the flats a game needs for roads and towns.
- A warm re-solve after a brush stroke (3 passes at 257²) costs about 10 ms native, *est.* 15 to 25 ms on the phone.

### 4.3 The ice age (D4)
Snow minus melt `M = β(z − ELA)`, with the equilibrium line lowered 100 to 250 m on shaded and wind-lee slopes
(*est.*), which is why real cirques face poleward. Ice flux peaks at the equilibrium line, so cirques and the
"glacial buzzsaw" appear by themselves; then U-shaped troughs, overdeepenings (which become lakes), hanging valleys
with falls, horns where three cirques meet, moraines at the ice's edge, and fjords when the sea is raised after.
Guarded by tests (U-shape index, the height spread peaking near the equilibrium line), because the shortcut trades
some accuracy for speed (Liebl 2023).

### 4.4 Water's shape (data for stream A)
Discharge `Q = Σ rain·dA` (so a rain shadow shrinks the dry side's rivers), with the catchment scaled by the square
of the map's squeeze (4.6), or a 16 km world's biggest river would be a 4 to 7 m creek (*est.*). Width `∝ Q^0.5`,
depth `∝ Q^0.4`, speed `∝ Q^0.1` (Leopold and Maddock 1953). Meanders by the sine-generated curve
`θ(s) = ω·sin(2πs/M)`, M ≈ 11 widths, only on alluvial floors under about 0.5% slope, capped by the floor's width;
braids above the Leopold-Wolman threshold (outwash below moraines); steep cut banks outside bends, point bars inside.
Lakes at their spill level; closed basins balance evaporation against inflow along their height curve, and below
the spill line become playas and salt flats. Karst sinks are the one hollow allowed no outlet. Falls where a river
drops over 3 m at a slope over 0.5: hard-bed lips, hanging valleys, knickpoints; a plunge pool below each. Coasts:
wave exposure from a fetch sweep; exposed hard rock becomes cliff with a notch and a shore platform; soft sheltered
rock becomes beach on Dean's profile `h = A·y^(2/3)`; bays between headlands take the headland-bay curve. Masks for
the other streams: wetness (TWI), HAND (riverside belts, valley mist, mud), deposits (thin on convex ground, deep in
hollows; scree from cliffs piled until under 35°; fans where gullies meet flats; moraines).

### 4.5 Caves, overhangs and arches: both, as one system
The land is a height field: rays find it by marching a max-height mip pyramid, and distances (for occlusion, soft
shadows and sound) come from the safe bound `(y−h)/√(1+L²)`, with L the steepest slope nearby read from a max-slope
mip (one 8-bit channel); the local slope alone overshoots in valleys. Steep hard rock
gets **rock skins** made automatically from the land's own signed distance minus each bed's recess (soft beds recess
0.5 to 2 m under hard ones: real overhangs and ledges; joint-spaced corestones become boulders and tors). They are
meshed by the existing `meshField`, clustered by `Cook`, and enter FOUNDATION's distance field like any mesh. No
hand-made cliff kit, unlike Skyrim. Caves are tubes along karst conduits from sinks to springs, along the bed's dip;
a cave mouth sets the tile's hole bit. Arches are hard fins thinner than a threshold, pierced.

### 4.6 Game scale (to be walked by the owner)
Skyrim's playable land is about 37 km² and its highest peak stands about 767 m above its sea; real alpine relief is
2 to 3 km. The rule: **real size at body scale** (below about 20 m: steps, boulders, gullies, trees and paths, with
real 30 to 35° slopes), **squeezed above that** by about `(λ/20 m)^0.4` (*est.*: about 4× at 1 km), heights
squeezed 2 to 3×. Targets, *est.*, checked by the owner's walk at a run (about 6 m/s): something to find every 200
to 400 m; first valleys 120 to 250 m apart; main valley floors 150 to 600 m wide; peaks 0.6 to 1.5 km above the
floors; at least a quarter of the land under 10°. **The hardness map is the gameplay map:** walls where the beds are
hard.

### 4.7 Presets (one recipe each)
| Preset | What makes it |
|---|---|
| Glacial valley | ice on, equilibrium line at about 60% of peak height |
| Fjord coast | the glacial valley, then the sea raised 150 to 300 m |
| River plain | low uplift, strong creep; meanders, oxbows, terraces from two uplift pulses |
| Rolling hills (Bohemian) | relief 40 to 120 m, ridges 150 to 300 m apart, rounded tops |
| Tundra plateau, plateau falls | an old flat surface with knickpoints; tors, block fields |
| Karst | soluble beds, sinks, conduits, towers on a flat plain |
| Desert basin (the owner's hill) | tilted fault blocks, fans, pediment, playa, flat-bedded arroyos, granite corestones |
| Volcanic | cinder cones (height/width 0.18, crater 0.4 of the width, 30 to 33° flanks), lava as a deposit layer, black sand |

## 5. Water (stream A)

**The look, by what is in the water** (art; absorption and scattering per metre, *est.* where marked):
| Kind | Why its colour | Optics | Surface |
|---|---|---|---|
| Clear stream | water absorbs red | absorption ≈ (0.35, 0.06, 0.01) (Pope and Fry 1997) | bed seen; riffles; white at steps |
| Glacial | rock flour scatters light back before red is lost | scattering 1 to 3, grey-blue (*est.*); bed hidden past 1 to 3 m | calm, milky; pale banks |
| Bog, tea | dissolved humic matter absorbs blue | extra absorption ≈ (0.5, 1.2, 3) (*est.*) | black in depth, amber at edges, a mirror; beige foam |
| Deep lake | depth | stones seen to 3 to 6 m | ruffled and glassy patches with the wind |
| Lowland river | silt scatters yellow-brown | scattering 0.5 to 2 (*est.*) | slow, reflective, eddies |
| Northern sea | plankton, green-grey | | whitecaps from about 4 m/s of wind |

**The drawing** (rendering): one forward pass after lighting, on the land's patch tree; refraction from the lit
picture and depth; Beer-Lambert absorption by kind; Fresnel with F0 0.02, screen reflections falling back to the
radiance cache and sky; sun glints by GGX with roughness from the waves' slope spread. Rivers are ribbons along the
river graph: flow from the ribbon's own coordinates (fastest mid-channel, `v·(1−(2s/w−1)²)`), small cooked flow tiles
only round stones, two-phase scrolling normals, white water where the Froude number `v/√(g·d)` passes 0.8. The sea:
4 to 8 Gerstner waves that boats and swimmers read too, plus a 64² FFT for small detail (about 0.02 ms). Shore foam
from water depth (one read: water height minus ground) and the waves' folding. Caustics in the ground's lighting
branch. Waterfalls are ribbons along `y = −g·t²/2`; mist and spray are density put into the froxel fog, lit by its own
light, not blended particles. About 0.35 ms at 40% of the screen (*est.*), taken from FOUNDATION's spare.

## 6. Drawing it on the phone (stream D)

### 6.1 Groundwork for the whole engine (do first; it also speeds up today's scenes)
Reversed-Z with an infinite far plane (Depth32Float). Two visibility pipelines: solid first, cut-out after; the
cluster cull writes two lists. The visibility ID's top 3 bits name the kind (cluster, land, grass, scatter,
impostor): land pixels need no triangle (position from depth, normal from the cache's gradient, composed in float);
grass packs its shading into
the 64-bit payload (normal, height along the blade, colour variation, motion vector), easing the limit of 8 storage
buffers a stage. Positions relative to the camera, patch origins in double precision on the CPU (f32 jitters at
32 km under temporal upscaling). Half precision (`shader-f16`) for colour, normals and blades, never for positions.
Integer hashes only.

### 6.2 The land
The clipmap (D8): 8 × 512² rgba16uint, 0.25 m × 2^level a texel (L0 ±64 m, L7 ±8 km), 16 MB (low setting 4.7 MB).
New strips are made in compute from the L1 tiles plus the gully octaves: *est.* 0.03 ms a frame walking. The vertex
shader reads texels exactly (`textureLoad`, 1 to 3 a vertex); objects and grass filter by hand with one
`textureGather`. The patch grid: level l uses 0.25·2^l m quads out to about 31·2^l m (about 8-pixel edges); about
50 to 100k triangles in view, *est.* 0.08 ms; indexed, so about 0.56 vertex runs a triangle instead of 3. Holes for
cave mouths collapse triangles in the vertex shader (no discard). Far patches bend with the Earth (8 m at 10 km).

### 6.3 The ground cache (D9)
Two textures per level: (a) albedo (sRGB) + roughness; (b) surface gradient, cavity/AO, porosity. Plus one whole-world
level (8 km at 8 m) composed at load. Each level has a "valid rectangle"; outside it the lighting reads the coarser
level, so fast travel sharpens over about 10 frames and never spikes a frame. Walking updates about 34k texels a
frame (*est.* 0.1 ms), riding about 0.3 ms, with a cap. Horizon occlusion from the land clipmap is composed in (shape,
not light: redone when the land changes). The cache's gradient is composed in float from the land's unrounded
normal plus surface detail. The ASTC encoder in its fast setting (bounding-box endpoints, 3-bit weights) is the same
encoder that compresses cooked surface tiles in its fuller setting. Per pixel: the cache (2 reads, 4 where two levels
blend); within about 8 m the two strongest surfaces' detail (2 to 4 reads, fading over 6 to 10 m); cliffs biplanar
over 45°; weather
as a few ALU on porosity and cavity; caustics under water. 1024² levels are about 2× softer than a phone pixel at
their outer edge on average; the near detail hides it to about 30 m. **Your eye decides 1024² or 2048² (104 MB)**
on the phone.

### 6.4 Grass and the scatter pipeline (D11)
A compute pass per 4×4 m tile: ranked placement, frustum and depth-pyramid culling, lists compacted per level of
detail with one atomic per workgroup (no subgroups needed: Safari may not have them), 16-byte records (base, facing,
height, width, bend now and last frame, rank). *Est.* 0.12 ms. Blades: quadratic Bezier with rounded normals; 7
vertices within 8 m, 5 within 25 m, 3 within 60 m; about 85k blades and 215k triangles in a landscape view, *est.*
0.4 ms. Thinning: count `n(d) = n₀·min(1, (8/d)²)`, width `w = w₀·min(3, n₀/n)` so the covered area holds; never
thinner than 0.7 of an internal pixel (or the upscaler shimmers); leaving blades shrink by rank instead of fading.
Past 50 to 60 m the ground cache holds the grass's own average colour (cooked as seen at grazing angles) and a soft
sheen, so the field sinks into a ground of its own colour with no line. Self-shadow inside the grass:
`T = exp(−σ·ρ·(1−v)·H / sin(sun elevation))`, plus root darkening, the land sweep and contact shadows. Grass
*receives* the object cascades (the trees' dappled shade on the forest floor) but never *casts* into them. Motion vectors for everything that sways, or upscaling smears it.

### 6.5 Trees and rocks
Near (within about 70 m): trunks and branches through the cluster path; broadleaf leaves as single solid leaves
(4 to 6 triangles) in twig assemblies within about 20 m, then solid clump outlines (about 10 triangles covering 85%
of the clump) to 70 m, since clumps look like paper cut-outs up close; needle sprays in the cut-out pass. WG1 times
both leaf forms. About 6k triangles a near tree,
1.4k mid; 100 trees in view about 230k triangles, *est.* 0.4 ms. Middle: hemi-octahedral impostors (8×8 views × 128²,
ASTC, about 2.7 MB a species), lit live from their normals, drawn in the sun's cascade from the view the sun sees.
Far: the canopy (D13). Rocks, boulders and rock skins through the cluster path.

### 6.6 Shadows, far view and air
The sweep (D12) on every land level, each starting from the coarser level's shadow at its sun-facing edge, with an
occluder-distance channel for a soft edge; one level a frame (*est.*
0.07 ms), the whole set refreshed about every 0.13 s while the sun moves. Cascades (3 × 1024²) for objects only,
staggered (every 1, 2 and 4 frames). Aerial perspective from the physical sky's 32³ volume past the fog's range, and
an analytic height-fog integral for haze layers. Bounced-light rays hit the land by the max-mip height march (10 to
20 steps), distances come from the max-slope bound (4.5), and colour from the cache's coarse levels: the land needs no
distance-field bricks.

## 7. The ground surfaces (stream M)

**Texel density:** 4 m tiles at 1024² (256 texels a metre), ASTC 6×6 for colour and height and 4×4 or 5×5 for
shape: about 1.5 to 1.9 MiB a surface on the GPU (from 10.7 uncompressed), 8 to 10 resident a region. Cavity rides in
the shape picture's alpha (metal is unused on ground). Each surface also carries `porosity` (how dark it goes wet)
and `translucency`. Surfaces cook at 256² first and sharpen to 1024² behind, so a first open is never blank.

**The set** (each a real thing at real size; albedo in brackets):
- *Wave 1, the first valley:* `needle_litter` (spruce needles 15 to 25 mm, pine pairs 40 to 70, cones, twigs;
  0.10 to 0.16) · `broadleaf_litter` (beech, oak and birch leaves 30 to 120 mm, curled, 3 to 5 deep; 0.15 to 0.25) ·
  `moss_carpet` (cushions 10 to 40 cm, 3 to 8 cm high; 0.08 to 0.15) · `meadow_thatch` (the ground *under* grass,
  replacing `meadow_ground`; 0.15 to 0.22) · `forest_soil_path` (humus, roots, grit, a trodden sheen) ·
  `river_gravel` (4 to 64 mm stones, log-normal, tilted with the flow; 0.20 to 0.35) · `granite` (grains 1 to 5 mm,
  map lichen rosettes on tops; 0.25 to 0.35) · `snow` (fresh 0.85 to 0.90 with sparse glints, wind ripples, old and
  dirty 0.60 to 0.75) · `dirt_road`, redone (a cart track: ruts 1.2 to 1.5 m apart, a grass strip down the middle) ·
  `mud` (0.06 to 0.10, hoof prints, puddles). The last two are the Witcher half of the first valley.
- *Wave 2:* scree (stones 5 to 50 cm, biggest at the bottom), schist and slate, sandstone, limestone (karren grooves),
  setts and cobbles, sand.
- *Wave 3:* peat and sphagnum, tundra lichen heath, heather heath, ice, ploughed field and stubble, shingle.

**What the recipe system needs** (cook time only, so free on the phone):
1. `scatter` (the essential one): shapes `pebble`, `shard`, `leaf` (ovate, lobed, serrate, pinnate; midrib and
   veins; curl; spots; holes), `needle`, `twig`, `cone`, `blade`, `clod`, `flake`, `frond`; density per m², log-normal
   size, turn (random or along a direction), tilt, bury, stacking, colour and roughness by piece; outputs mix, height,
   piece id, a position inside each piece, and an edge distance. It wraps at the tile's sides. Because it emits ids,
   no flood-fill operator is needed.
2. `ramp` (3 to 6 colours read by any mask) · 3. height blend with contrast · 4. `cavity` and `convex` (height minus
   its blur) · 5. `warp` (by noise or along a direction) · 6. slope blur · 7. `levels` · 8. new patterns: `ripples`,
   `plates` (pine bark), `furrows` (oak bark), `scales` (spruce bark), `lenticels` (birch bark) · 9. later, a small
   tile erosion pass.
**`SURFACES.md` changes:** decision 1's fixed stack stays for the parts the phone works out (vary, facing coat, wear,
dirt, detail), but the baked part becomes a bounded list of up to 8 layers, each a generator, a mask and a blend.
Decision 6 (land marks) gives way to the ecology composition of D7.

## 8. Grass, plants, trees, rocks and where they grow (stream M)

**Grass, six species** (each a parameter block: height, width, cross-section flat, V or round, stiffness and natural
frequency, droop, density, clumpiness, a colour ramp base to tip for each season, share of dry tips, seed heads,
translucency): meadow mix (15 to 50 cm), tall dry grass (60 to 100 cm, golden), sedge and rush, reed (2 to 3 m,
plumes), wavy hair-grass for the forest floor, tundra tussock. A V-fold gives two normals for roundness; normals lean
to the clump's dome so the field shades softly; a gust bends blades so their paler backs and sheen show: **the wind
becomes a wave of light across the field.** Flower heads ride on a share of blades: daisy, buttercup, clover,
harebell, campion, cornflower, poppy, yarrow, cow parsley, thrift, cotton-grass, lavender.
**Ground cover** (instanced solid meshes from the same placement): bracken, lady fern, bilberry, heather, juniper,
fly agaric, cones, twigs, bark bits. Moss is a surface, with a few cushions near the camera.

**Trees: one grower.** A bud-and-segment model grown by light (Palubicki 2009: shadow passed down a coarse grid),
with space colonisation as an option for art-directed crowns: leaf arrangement, the leader's control, self-pruning,
hanging twigs, bark mapping, wind pivots, age. Grown at load or cook (about 0.1 to 0.3 s a variant, threaded), 4 to 6
variants a species (age × open or crowded), per-tree hue, scale and lean, and **edge trees turned so their heavy side
faces open sky**. Leaves come as instanced twig assemblies; the same leaf-outline function makes the tree's leaves,
the falling leaves and the litter beneath, so the ground matches the canopy. Wind in three tiers: trunk 0.2 to
0.5 Hz, branches, leaves 2 to 8 Hz.
**Species:** Scots pine (fox-red flaky bark high up), Norway spruce (hanging comb branchlets, dead low branches when
crowded), silver fir, silver birch, aspen (it trembles in the slightest wind; clonal stands turn one colour),
beech (copper leaves kept through winter when young; a bare floor beneath), oak (twisted horizontal limbs), alder,
willow (and pollards along ditches), larch (gold, then bare), rowan, mugo pine (krummholz), juniper; dead forms:
silver snags, mossy logs with bracket fungi, stumps, windthrow root plates with their pits.

**Rocks by lithology**, as distance fields cooked to meshes: granite (three joint sets 0.5 to 3 m apart, rounded,
shells peeling), schist (one foliation at a dip, plates 2 to 10 cm), sandstone (beds, cross-bedding, honeycomb
weathering), limestone (rounded by dissolving, karren). Colour from the same beds (D6). Every loose stone came from
upslope; boulders sit 15 to 40% buried; plants thicken in a skirt round rock bases.

**Ecology rules (D7, D11).** Fields at 4 m, cooked with the land: warmth (6.5 °C a km, 1 to 3 °C colder on poleward
slopes, *est.*), wetness, sunlight (aspect and horizon), soil depth (the deposit mask), distance to water, wind
exposure, snow persistence, canopy cover (density blurred by crown radius), disturbance. Each species has trapezoid
tolerances (Shelford): the product says where it *can* live; a lottery weighted by suitability^k says who *wins*;
layers are placed canopy first, then the understory reads the canopy's shade. Clump sizes from seed travel (birch and
aspen 50 to 100 m by wind; oak 10 to 20 m by jays). Sizes follow a reverse-J spread (many young, few old); pioneers
come in even-aged groups after a disturbance.
**The real details that sell it:** moss on poleward and wet faces and log tops; orange lichen on boulder tops where
birds perch; the tree line higher on sunny ribs and lower in gullies, then krummholz with flag trees streaming
downwind; avalanche swathes of birch, alder and willow scrub; riparian strips as wide as the river's flow, gravel bars
bare, reed in slow water; windthrow all pointing downwind; fly agaric only under birch, pine or spruce; game trails
between water and cover; sunken lanes in old lowland forest; frost-sorted stone circles on tundra.

## 9. The tools (stream T)

### 9.1 The toolset, as the PC version shows it
A **Land** toolbar with nine groups (4 or 5 tools shown, "More" for the rest) and a Layers panel:
| Group | Tools |
|---|---|
| Shape | raise/lower, smooth, flatten (to a picked height, the stroke's start or a plane), ramp, terrace, noise, sharpen, pinch, smudge, cliff, clone, erode, weather, age, relax |
| Geology | uplift, hardness (bands with fold), rain, snow line and glacier |
| Stamp | landforms (mesa, crater, volcano, cirque, dune field, fjord), real places, scatter-stamp |
| Lines | road, path, river, stream, wall, fence, ridge, valley, cliff, shore: nine words on one line machine that shapes, paints, clears, plants and places pieces |
| Water | sea level, lake (tap a hollow), dam, river from a source, the stream threshold, waterfall, spring, marsh, water kind |
| Ground | paint a surface (it brings its own cover rules), wetness, wear |
| Life | biome painter (a soft bias), grow and thin by species, keep clear, place one hero tree, rock, fern or flower |
| Select | box, lasso, by a mask; copy, paste, move and turn a region; lock (a creator's parcel is a lock owned by someone else, and "keep rivers where they are" is the same lock on water); hide a layer |
| Views | contours, slope, flow, wetness, biome, hardness, walkable, the phone's cost, the sun's shadow, a person for scale |

**Every brush shares its settings:** radius in metres; strength in real units (`by: 3 m` is how far one full pass
raises the centre, the same at any spacing or frame rate); falloff (smooth, linear, sphere, needle, flat-top, a curve
or a picture); spacing (12% of the radius); pen pressure to strength or size; jitter; mirror or radial symmetry.
**Masks (`only:`)** in every tool, from the same named fields the ground and ecology read: height, slope, curvature,
flow, wetness, noise, biome, near a line, the selection, invert. One vocabulary, so a ground rule and a brush mask are
the same text, and the assistant can say "only the flat parts".
**One brush engine:** a dab is falloff × path × pressure × masks, applied to a kind of data (height, uplift,
hardness, rain, ice, ground, wetness, biome, density by species, age) by an operation (add, subtract, set, smooth,
flatten, terrace, sharpen, pinch, smudge, clone, noise, erode): about 120 tools from one code path, one text format and
one undo. Erosion has its own deterministic kernel with a 4 ms-a-frame budget, finishing after release with a ring.

### 9.2 How an edit is written (text is the source)
```
land "vale", size: 6 km, cell: 1 m, sea: 0 m
  shape "alpine valley", seed: 7
  layer "geology"
    uplift at: vec(-800, 0, 400), path: [0,0, 6,2, 13,3], radius: 900 m, by: 1.4
    hardness band: [820 m, 880 m], fold: 0.4
    ice snowline: 1500 m
  layer "hand"
    raise at: vec(312.4, 0, -88), path: [0,0, 2,1, 5,1, 9,0], press: [5,7,9,8], radius: 24 m, by: 3 m
    smooth at: vec(330, 0, -90), path: [0,0, 4,4], radius: 10 m, by: 0.6, only: {slope: [0 deg, 35 deg]}
    flatten at: vec(140, 0, 220), radius: 18 m, to: 212 m, edge: 12 m
    stamp "mesa", at: vec(900, 0, 300), turn: 20 deg, size: 600 m, height: 140 m, blend: "max"
    lock area: [100, 180, 260, 300]
  layer "water"
    lake at: vec(410, 0, -60)
    river from: vec(-900, 0, 1200), kind: "glacial"
    streams drain: 0.5 km2
  layer "ways"
    road through: [vec(140, 0, 220), vec(400, 0, -40)], width: 3.5 m, kind: "dirt"
  layer "life"
    grow "pine forest", at: vec(…), path: [ … ], radius: 120 m
    tree kind: "oak", at: vec(…), turn: 40 deg
    clear at: vec(…), radius: 15 m
```
Paths are small whole numbers in steps of radius/16 from `at`, simplified at radius/32: 40 to 250 characters a stroke
(*est.*), replayed exactly. Scenes say `land "vale"`, found the way `material("oak")` is.
**Today's words fold in** (6 or fewer scenes use each): `terrain(…)` becomes `shape "hills", …` with its `flat:` pads
as `flatten` lines; `world(…)` becomes `shape "world", …`; `road` becomes a line in `ways` (`on_road` stays as a
question); `forest`, `grass` and `flowers` become `grow "<species or biome>"`; `tree`, `rock`, `fern` and `flower` stay
the one way to place one thing. Old forms fail by name and point to the new one.

### 9.3 Drag, release, cache, undo
1. Pointer down: a ray finds the ground; the tiles under the brush are checkpointed.
2. Drag: a worker runs exact dabs into the active layer's tiles at up to 4 ms a frame, catching up without dropping
   dabs; changed rectangles go up to the GPU's height texture (no mesh is rebuilt: today rebuilding one chunk costs
   6.7 ms, the whole 1025² land 136 ms, *measured*); a raise that passes a tile's 16-bit range moves its base and
   uploads it again. Water and rivers show their last state, faded over the edit.
3. Release: the stroke is simplified into a line; the touched tiles are cooked again from that line, so the screen
   shows exactly what the text says.
4. The big solves refine: 129² while dragging (*est.* 2 to 4 ms), 257² on release (about 15 ms), 513² behind.
5. Cache: a tile's fingerprint per layer is hash(the tile below, the lines touching it). Lines that only add (raise,
   lower, noise, additive stamps) are whole-number deltas, re-added in any order; lines that read the land (smooth,
   flatten, terrace, erode, clone) are cooked again when what's below changes. Untouched tiles are never stored.
6. Undo hides a line and restores the checkpoint (instant). The history slider scrubs every edit, with checkpoints
   every 32 lines.
7. Hovering shows a tinted ghost of what one click would do (one dab on a scratch copy, under 1 ms).

### 9.4 What a stroke costs (PC version)
A 20 m dab about 0.01 ms (*measured* 2.4 ns a cell native; WebAssembly *est.* 4 to 5 ns); a 200 m dab with masks about
0.05 ms with deltas stored at radius/8; upload 0.1 to 0.3 ms; release 2 to 20 ms; an uplift drag 2 to 4 ms a solve,
settling in about 2 s; first open from text: the bones (D3, *est.* 2.5 to 6 s on the phone for a 16 km world, much
less for a small land) plus replaying hand edits, or fetching heavily edited tiles (D2); then about 0.3 s from the
cache (*est.*). Today's noise generator takes 1.5 s at 1025² (*measured*): generators must
work on the coarse grid.

### 9.5 Real places as stamps
Elevation from public sources, each with its licence card: USGS 3DEP (US public domain, down to 1 m lidar), swisstopo's
swissALTI3D (free with credit to swisstopo), Copernicus GLO-30 (free with "© DLR e.V." credit; commercial terms to
confirm), SRTM for big shapes only. 30 m data only for big shapes; national lidar at 0.5 to 2 m for detail.

### 9.6 Against the best tools
| | UE 5.7 | Unity TT | Gaea 3 | World Creator | Houdini | Far Cry 5 | **Loop3D** |
|---|---|---|---|---|---|---|---|
| ≥ 10 sculpt brushes | ✓ | ✓ | ~ | ✓ | ~ | ✓ | ✓ 16 |
| Non-destructive layers | ✓ | – | ✓ graph | ✓ | ✓ graph | ~ | ✓ text |
| Masks by height, slope, curvature | ~ | ✓ | ✓ | ✓ | ✓ | ? | ✓ + flow, wetness, biome, near a line |
| Paint uplift, ranges form live | – | – | ~ | – | – | – | **✓** |
| Glaciers | – | – | ✓ | ? | ~ | – | ✓ |
| Lines that shape and paint | ✓ | ~ | ✓ | ✓ | ✓ | ✓ | ✓ + clear, plant, pieces |
| Rivers from the flow and by hand | – | – | ✓ | ~ | ~ | ~ | **✓ both** |
| Lake by tapping a hollow | – | – | ? | ? | – | – | **✓** |
| Real elevation stamps with credit | ~ | ~ | ~ | ✓ | ~ | – | ✓ with cards |
| Biome painter | ~ | – | – | ✓ | ~ | ✓ | ✓ as a soft bias |
| Rule scatter and ecology | ✓ PCG | ~ | – | ~ | ✓ | ✓ | ✓ tolerance + competition |
| Copy, move and lock a region | ✓ | ~ | – | ? | ✓ | ? | ✓ |
| Unlimited undo that survives a reload | – | – | – | – | – | – | **✓** |
| Edits as text you can compare | – | – | ~ | – | ~ | – | **✓** |
| The phone's cost per area | – | – | – | – | – | – | **✓** |
| Plain-word edits | ~ | – | – | – | – | – | ✓ |

✓ has it · ~ partly · – no · ? unknown (other tools as far as known). **We must match** brushes, layers, lines, region
tools and scatter. **We beat them** on live geology, water that knows the land, history, text, cost and words.

### 9.7 The first hour (a beginner making a valley)
0 to 2 min: a new land from eight picture presets. 2 to 10: Shape, four tools; paint uplift, watch a ridge and its
rivers settle. 10 to 20: Water; a sea slider; hover a hollow, "Fill a lake here?" shows what would flood; one tap.
20 to 35: Life; paint "pine forest" on the slopes and "meadow" on the floor. 35 to 45: draw a road from the lake;
flatten a village pad. 45 to 55: Play; the walkable view shows a path too steep; smooth it. 55 to 60: film a shot;
"More" now shows terrace, sharpen, erode and stamps. Each tool explains itself in one line; the assistant notices
patterns ("30 tiny raises: try the mesa stamp").

## 10. Art direction by region

Every region is set with physical dials (haze, humidity, season, hour), with at most one grade in the styles layer.
| Region | Palette and accent | Light and air | What sells it |
|---|---|---|---|
| **Northern pine and spruce valley** | blue-green spruce, fox-red pine bark, grey granite, olive meadow; white birch | low sun, cool fill; morning valley fog with a flat top | moss carpets, bilberry, lichened boulders, gravel bars |
| Autumn birch and aspen | gold and orange over white trunks; red bilberry floor; dark spruce | golden, warm haze, falling leaves | aspen clones each turning one colour |
| Tundra | straw and lichen grey; orange lichen | long shadows, little haze | tussocks, erratic boulders, stone circles |
| Alpine | white, grey, ice-blue; krummholz green | crisp, deep blue zenith | avalanche swathes, moraines, cornices |
| Bog | olive, rust, tea-black; cotton-grass white | overcast, ground mist | hummock mosaic, drowned snags |
| River and fields | green-gold, silver willow; poppy and cornflower | golden hour, pollen in the light | pollards, hedgerows, a lone oak |
| Beech and oak | grey columns, copper floor | green-gold light through leaves, shafts | bare floor, root buttresses |
| Northern coast | grey-green sea, pale shingle | bright overcast, salt haze | lichen bands on rock (black, orange, grey), pines leaning inland, driftwood |

## 11. The budget

**Frame time** (Valley scene, Phone quality, about 0.3 Mpx drawn; all *est.*, inside FOUNDATION 7):
| FOUNDATION step (its ms) | The land's share | What |
|---|---|---|
| See and draw (2.0) | 1.35 | land 0.08 · grass compute 0.12 + draw 0.40 · scatter 0.10 · trees 0.40 · impostors 0.15 |
| Shadows (2.5) | 1.05 | sweep 0.07 · tree and rock cascades 0.85 (staggered) · impostors 0.15 · land 0 · grass 0 |
| Shape and stored light (1.5) | 0.25 | land clipmap 0.03 · ground cache 0.15 average (capped 0.3) · wind and trampling 0.02 |
| Gather / light every pixel (2.5 / 3.0) | 0.15 | near ground detail within 8 m; the rest of the ground, at 3 to 6 reads, is cheaper than a recipe surface today |
| Fog and sky (1.0) | 0.05 | aerial perspective; the sweep read per fog cell |
| Water (new, from spare 1.5) | 0.35 | |
| **Total** | **about 3.2** | only 0.35 ms (water) is new; the rest fits inside steps that exist |

About 10 draws for the whole land. About 0.9 M triangles in the visibility pass with everything on: near the point
where Apple's tiler may have to flush mid-pass (measure, WG1).

**GPU memory** (*est.*): land clipmap 16 · sweep 4 · ground cache, material ids and staging 31 · surface tiles 16 ·
grass, scatter, wind, trample 6 · trees (8 species, meshes and impostors) 41 · rocks and skins 15 · water and far land
7 · **about 136 MB** (a low setting about 70). Safari's per-tab limit is unknown: test a 150 MB load (WG1).
**Download:** the land, its edits and every recipe are text (kilobytes). Cooks are made on the device and cached by
fingerprint (first open 1 to 6 s by size, *est.*); a host may serve the same cooked bytes as a shortcut.
**Cook time (not per frame):** the stream-power stage at 1025² 369 ms native (*measured*); the whole bones *est.* 1.5
to 2.5 s native, 2.5 to 6 s on the phone; a surface about 1 s on one thread (*est.*), threaded and cached.

## 12. Tests and rulers (each in seconds)

**Nature's laws** (on 257², with drainage worked out again from the *final* heights, after rock beds, ice and
gullies, because on the bones alone Flint's θ is m/n by construction and cannot fail): drainage reaches an outlet ·
Flint's θ 0.35 to 0.6 · Hack's h 0.45 to 0.65 · the
slope-area curve peaks inside its range · Horton's branching ratio 3 to 5 · Hovius range half-width over outlet spacing
1.5 to 2.6 · the height spread (hypsometric integral) inside each preset's band · slopes over 36° only on hard beds ·
rain shadow · valley cross-section exponent ≥ 1.5 glaciated, ≤ 1.3 by rivers · glaciated heights peaking within 150 m
of the equilibrium line · at least one hanging valley · no lake above its spill, checked on the final rims (bones,
ground and gullies) · the gully function makes no pits ·
no spike of channels at 45° · river width ∝ Q^0.5 within 10%.
**Same bits everywhere:** the bones' fingerprint equal native vs WebAssembly and at 1, 4 and 8 threads; GPU and CPU
gully function within 1 cm; placement identical on CPU and GPU; the wind's and Gerstner's bases equal on CPU and GPU.
**Looks:** each surface against its scan's statistics (the ruler); botanical proportions per species (height to
crown, crown base, branch angles); a blind species test (the judge names the tree from its silhouette at 50 m); a new
rubric `docs/rubrics/forest.md`, six fixed shots (at your feet, at 30 m, the skyline; golden hour and overcast), beside
CC0 reference photos (links only); the Valley rubric; the owner's eye last, on wind and light.
**Time:** every layer on the Budget page, timed on the phone at minute 10 (heat), not minute 1.

## 13. The 1% ledger (the panel's best rows)

| Obvious choice | Better | Gain | Who |
|---|---|---|---|
| Ranges made in an outside tool | Uplift painted, the damped steady state solved live | geology you steer; 0.4 s for 1025² (*measured*) | lead, geologist |
| Undamped "few passes" (the lead's first claim) | Damped by half, coarse to fine | settles, instead of peaks 2.35 to 3.5× too high (*measured*) | geologist |
| Priority-Flood every pass | Only on the first | 3× faster a pass (*measured*) | geologist |
| Drainage on the GPU | On the CPU in WebAssembly | exact on every machine; one implementation | geologist |
| Hillslope diffusion or talus steps | Roering's slope inside the same pass | 0 extra passes (today's talus loop: up to 400 sweeps) | geologist |
| Shallow-ice time steps | Balance flux and a plasticity sweep | 3×10⁸ steps become 10 to 20 sweeps | geologist |
| 1 m heights stored (134 MB for 8 km) | 16 m bones and a gully function | 256× fewer stored cells | lead, geologist |
| Gully detail for looks only | The same formula for the feet | feet error from up to 3 m to under 1 cm | geologist, rendering |
| Download cooked heights | Cook on every device, same bytes; fetch only heavily edited tiles | kilobytes for generated land | geologist, tools |
| Plain D8 | Rho8 with hashed choice | no 45° channels, same cost | geologist |
| Plate constants | Uplift with a height target | the heights the designer asked for, exactly | geologist |
| Standard depth, 4 km far | Reversed-Z, infinite far | depth step at 4 km 19 m → 0.5 mm; no horizon clip | rendering |
| One visibility pipeline that can discard | Solid first, cut-out after | hidden-pixel removal back for about 90% of pixels; The Woods' visibility *est.* 30 to 60% faster | rendering |
| Land as cluster-pool triangles | Indexed patch grid reading the clipmap | about 5× fewer vertex runs; no vertex memory | rendering |
| GPU quadtree with indirect draws | CPU selection of about 600 nodes | 7 to 8 chained dispatches gone; the budget counts exactly | rendering |
| r16float or unfilterable r32float heights | 16-bit steps of 1 cm × 2^level over each level's base | 32× finer far away, same 2 bytes | rendering, geologist |
| N layers blended per pixel | Composed once into the cache | about 80% fewer ground reads (*est.*) | lead |
| Cache in RGBA8 | ASTC encoded live | 105 → 26 MB; 4× less read traffic | rendering |
| Weather composed into the cache | Per pixel on cached porosity and cavity | a weather change costs 0 instead of about 10 M texels | rendering, art |
| Land drawn into the cascades | The sweep on every level; cascades for objects | 80k fewer triangles a cascade redraw; mountain shadows in fog | rendering |
| Land distance from the local slope (the lead's) | Max-mip march for hits, max-slope bound for distances | no rays through valley walls; 10 to 20 steps | geologist, rendering |
| Float rank against density | Integer rank, integer hash, integer species lottery | the same forest on every machine; no tree changes kind as you approach | rendering |
| Normals from the stored heights | Worked out before rounding, kept octahedral | no contour stripes under a low sun; 4 MB | geologist, rendering |
| One ASTC speed for everything | One encoder, fast for the cache, fuller for cooked tiles | cleaner ground at your feet, once per surface | art, rendering |
| Every cascade every frame | Staggered 1, 2, 4 | *est.* 40 to 60% less shadow time | rendering |
| Alpha-faded far blades | Shrink by rank, width floor | no discard, no shimmer | rendering |
| Spray as blended particles | Density in the froxel fog | no blended overdraw | rendering |
| Flow maps painted | Flow from the river's own coordinates | 0 MB, nothing to paint | rendering |
| Full-sphere impostors | Hemi-octahedral | twice the views or half the memory | rendering |
| Impostors to 600 m everywhere | Canopy from 300 m inside forests; impostors on crests and edges | 3 to 5× fewer impostors (*est.*) | art |
| Alpha leaf cards | Single solid leaves near, solid clump outlines from 20 m | keeps hidden-pixel removal; sky and light through the leaves | lead, rendering, art |
| Land at 60 texels a metre | 256 a metre plus near detail | sharp from 2 to 8 m | art |
| Cavity as a new texture | In the shape picture's alpha | 0 extra reads | art |
| Scans as the source | Recipe + scan statistics as the ruler | no shadow stuck in the colour; seeds, seasons, wetness | art |
| Green ground under green grass | Thatch under grass; far colour = the grass's cooked average | no grass ring | art |
| Painted layer weights | Ecology fields choose surface, grass, cover and debris | never a mismatch | art |
| Suitability product as the density | Product + lottery + layers by light | ragged ecotones, right shade | art |
| More tree meshes for variety | 4 to 6 variants + tint, scale, lean, edge trees turned to light | about 6× less mesh memory | art |
| Separate season assets | A season ramp per species + a per-tree offset | four seasons for 0 MB | art |
| Water colour set by hand | Absorption and scattering by what is in it | every lake right through one model | art |
| GPU preview, CPU cook after | Exact CPU dabs while dragging | no preview/final mismatch; half the brush code | tools |
| Float heights | Whole 1/1024 m | bit-exact; additive lines in any order | tools |
| Strokes inline in the scene | The land's own file, line-op history | for a 1 MB land, 120 MB of undo becomes about 60 KB | tools |
| Rebuild the mesh after an edit | Upload changed texels | 6.7 ms (*measured*) → 0.1 to 0.3 ms | tools |
| Lakes drawn as bodies | Tap a hollow; level = exact spill; the gully detail fades at its rim | one tap; a lake can never leak | tools, geologist |
| Hard biome regions | Biome as a soft bias | natural borders, 3 to 5× fewer strokes (*est.*) | tools |
| One brush per job | One engine: data × operation | about 120 tools, one code path | tools |

## 14. Level 3: what nobody ships (and fits the budget)

1. **Geology painted live, on a phone.** Uplift, rock beds, rain, an ice-age slider (U-valleys, cirques, fjords,
   hanging-valley falls appear) and an age slider (falls walk back into a plateau). A stroke re-solves 257² in *est.*
   15 to 25 ms. Gaea and World Machine are desktop and offline.
2. **One land from continent to 10 cm, the same for every player, with no height bytes downloaded.**
3. **The rock beds as one truth:** they carve, colour, overhang, set falls and caves, and decide what you can climb.
4. **One land shadow for everything:** blades, people and fog cells read the sweep; light shafts between mountains in
   valley fog and valleys filling with shadow at sunset, live, for about 0.1 ms.
5. **One forest at every distance:** near trees, impostors, far crowns, the canopy in the sweep and the colour bounced
   light sees, from one placement; forest to the horizon, lit live, for about 0 ms past 600 m.
6. **One wind you can see:** a gust crosses the meadow as a wave of light, then ruffles the lake as cat's paws a second
   later, drifts the fog and dapples the light under the trees.
7. **The texture stands up:** each surface's scatter keeps its pieces (64 to 256 a tile); within about 6 m the same
   pebbles, cones and leaves are drawn as 3D meshes exactly where the texture shows them. No seam, no doubled stones;
   kick one and it becomes a physics body, leaving a mark where it lay (NORTH: "scoop up a handful of gravel").
8. **Forests with a history:** events as text ("fire, 1952, here", "storm from the west, 2019") turn into age groups,
   pioneer birch, aligned windthrow, snags and stumps; a time slider shows it; 0 ms at run time.
9. **The time brush and "make it read like here":** paint the land's *age*; or pick a real place and the tool fits our
   erosion settings to its statistics (slopes, drainage density, Hack's exponent), copying no heights.
10. **Walk it to make it:** in Play, record your walk as a path, evened to walkable grades; worn paths thin the grass.
11. **A recipe fitted to its scan:** a coordinate search over 40 or fewer recipe numbers, minimising the ruler.
12. **Seasons and weather as one dial** over the same fields: snow line, leaf colour, wetness, river flow.

## 15. The order: six streams

Several chats can work at once (`docs/PARALLEL.md`). Each line is one goal the owner sees, with what it needs.
Code letters: WG groundwork, WL land, WD drawing, WM materials and life, WA water, WT tools.

**Stream G, groundwork (first; it unblocks all the others)**
- WG1 **The phone lab:** one page on your phone shows what its graphics chip can do and times six things (triangles
  per ms, the cost of discard, ASTC copies, compaction, a 150 MB load, a 10-minute heat curve). *Needs nothing.*
  **WG1 in full** (everything the building chat needs): one page the owner opens on the phone. It reads
  `adapter.features` and `adapter.limits` (`shader-f16`, `float32-filterable`, `timestamp-query`, subgroups, texture
  tiers, ASTC, storage buffers a stage, workgroup memory) and times: (1) triangles per ms, indexed against pulled
  from a storage buffer (as clusters are today), at triangle sizes 1 to 64 px², and where the time jumps with the
  count (the tiler flushing, about 0.9 M triangles); (2) The Woods with and without `discard` in the visibility pass;
  (3) ASTC against RGBA8: `copyBufferToTexture` into an ASTC array layer, and sampling speed; (4) compacting 100k
  items with one atomic per workgroup; (5) single solid leaves against clump outlines (6.5); (6) a 150 MB GPU load
  (does the tab survive?); (7) today's world cook (`generateWorld`) in WebAssembly at 257², 513² and 1025², with 1
  thread and with 4 (does Safari give it threads?); (8) a 10-minute heat curve (one fixed frame timed every second).
  Timestamp queries where Safari has them, otherwise submitted-work callbacks. The results are shown as a plain
  table and saved with the run (`perf/`). *The idea it teaches: every number in a plan is a guess until the phone
  times it.*
- WG2 Two machines cook the same island to the byte (native against WebAssembly, 1 and 8 threads), on the new cook.
  *Needs WL1.*
- WG3 Reversed-Z, the solid/cut-out split and the kinds in the visibility ID: far hills stop flickering, The Woods gets
  faster. *Needs WG1.*

**Stream L, the land's shape**
- WL1 The same island, now one Land underneath (droplet and thermal erosion retire). *Needs nothing.*
- WL2 Mountains rise from an uplift map in seconds, and Flint's, Hack's and the slope-area tests pass on the final
  heights. (Painting it with a brush is WT4.)
- WL3 Hard rock bands make cliffs, ledges and waterfall lips by themselves.
- WL4 Lakes sit at their true level, a desert gets a salt flat, and a wet-ground view shows where water gathers.
- WL5 Slide the ice age: U-valleys, cirques, horns, a fjord.
- WL6 Gullies branch down to your feet, and your feet stand exactly on them. *Needs WD1.*
- WL7 Rivers at the right width, with waterfalls where the rock steps (the data).
- WL8 Cliffs on headlands with platforms; beaches in the bays.
- WL9 Cliffs become real rock with overhangs (rock skins). *Needs WL3, WM4 and today's `meshField` and `Cook`.*
- WL10 A karst hill with a cave you can walk into, and an arch.
- WL11 Eight presets, each a one-line recipe.
- WL12 A creator's parcel reshaped without touching its neighbours. *Needs WT1, WT16 (a parcel is a lock).*

**Stream D, drawing**
- WD1 An 8 km island drawn to the horizon, no seams or popping, even flying fast. *Needs WG3, WL1.*
- WD2 Mountain shadows sweep across the valleys as the sun moves. *Needs WD1, FOUNDATION's sun and sky.*
- WD3 The ground cache: meadow, rock, earth and riverbank where nature puts them, sharp from your feet to the horizon.
  *Needs WD1, WL4's masks, and four of WM5's surfaces (meadow thatch, granite, forest soil, river gravel).*
- WD4 The same picture while ground memory falls from about 105 to 26 MB (live ASTC). *Needs WD3.*
- WD5 Cliffs no longer stretched; grit at your feet. *Needs WD3.*
- WD6 One wind and the first meadow: blades around you sway in gusts you can watch. *Needs WG3 (it runs on today's
  land too, so the grass you asked for comes early).*
- WD7 The meadow to 60 m: it melts into the hillside's colour with no line; walking leaves a trail.
- WD8 Flowers, pebbles and twigs through the same pipeline.
- WD9 The near forest: 100 trees around you at 60 fps. *Needs WG3, WM8.*
- WD10 The far forest: forest to the horizon, shading the valleys. *Needs WD9, WD2, WD3.*
- WD11 The far air: mountains blue with distance, haze in layers, mist lying in valleys. *Needs FOUNDATION's
  aerial-perspective volume.*

**Stream M, materials and life** (it can start now, on today's `terrain(material:)`, beside stream G)
- WM1 A test plot: a 30 m square, three fixed views, a reference photo beside each. *Needs nothing.*
- WM2 The ruler: a page of numbers comparing a surface with its scan. *Needs WM1.*
- WM3 Leaf litter under the lone oak you'd believe at your feet (scatter and leaf shapes). *Needs WM2.*
- WM4 Granite with lichen, and scree beneath it (ramp, height blend, cavity, warp, slope blur).
- WM5 Eight surfaces for the first valley, each passing the ruler and a judge's 7 or more.
- WM6 A meadow moving in waves of wind, glowing when backlit; then five more grasses and the flowers in them.
  *Needs WD6.*
- WM7 Bracken, ferns, bilberry, heather and juniper under the trees.
- WM8 The lone oak, its furrowed bark lit by a low sun, swaying (the grower, twigs, bark).
- WM9 Birch, willow (and its pollards) and alder first, for the valley floor; then pine, spruce, aspen, beech and
  the rest; dead wood.
- WM10 Boulders that match their cliff; pebbles that stand up as you come close. *Needs WD8, WD3.*
- WM11 A slope grows its own forest and thins to the tree line. *Needs WL4, WM9.*
- WM12 The first valley finished, with its cart track, mud, field strip and pollarded willows; then autumn on the same
  valley.

**Stream A, water**
- WA1 Lakes: the shallows show their stones, deep water turns blue-green, foam at the shore. *Needs WD1, WL4,
  FOUNDATION's reflections.*
- WA2 Six kinds of water, each its true colour.
- WA3 Rivers: faster mid-stream, white where steep, light dancing on the bed. *Needs WL7.*
- WA4 Waterfalls with mist in the fog. *Needs WA3, FOUNDATION's fog.*
- WA5 A sea whose waves boats ride, with foam on the shore.

**Stream T, tools** (in the PC version)
- WT1 Your land has its own file, and the editor lists its layers. *Needs WL1.*
- WT2 A brush circle follows the ground and reads out height and slope (with its own ray-against-ground pick).
  *Needs WL1.*
- WT3 Drag to raise and lower the land at full speed. *Needs WL1 (a height texture, not the whole horizon).*
- WT4 Paint uplift and watch ranges and rivers form live: the headline, early. *Needs WT3, WL2.*
- WT5 Undo and redo any stroke after a reload; scrub the history slider.
- WT6 Smooth, flatten, ramp, terrace, noise, sharpen, pinch and smudge.
- WT7 Brush settings (size, metres, falloff, pressure, mirror) and the hover ghost.
- WT8 "Only where" masks; contour, slope and walkable views.
- WT9 Stamps, including real places with their credit cards.
- WT10 Paint hardness and rain; erode and age brushes. *Needs WL3.*
- WT11 A sea slider; tap a hollow to fill a lake. *Needs WL4 (today's flat water sheet shows it until WA1).*
- WT12 Rivers find the valleys themselves; draw one by hand where you want it. *Needs WL7.*
- WT13 Draw a road, path, wall or fence; the land levels and paints itself along it.
- WT14 Paint biomes; forest, grass and ground follow. *Needs WM8, WD6 (the first pine and meadow are enough).*
- WT15 Grow, thin, keep clear; place a hero tree.
- WT16 Select a region; copy, move, turn and lock it (the same lock makes creators' parcels and holds rivers).
- WT17 The cost view: what each area costs the phone.
- WT18 Ask in plain words: "put a lake in that hollow".
- WT19 The first hour, guided: from a preset to a walkable valley.

**The finish line:** the first valley, judged by the Valley and Forest rubrics and timed on the phone at minute 10,
then the next region. Swordbound's fields and Lanternfall stand on the same land.

## 16. Risks, and what to measure first

- **Unmeasured phone facts:** triangles per ms by size, the cost of discard, whether ASTC copies work in Safari, the
  tile flush near 0.9 M triangles, sustained clocks after 10 minutes, the per-tab memory ceiling, which features Safari
  really exposes (`shader-f16`, `float32-filterable`, subgroups). WG1 measures all of them before anything is built
  on them.
- **Determinism:** C-library maths, fused multiply-add, relaxed SIMD and unstable sorts (today's `std::sort(byWind)`)
  can break "same bytes"; the cook avoids all four and WG2 proves it.
- **Replaying hand edits on a phone:** a world with tens of thousands of strokes may cook too slowly; D2's "cook or
  fetch, whichever is cheaper" covers it, and WG1 measures whether Safari gives the cook its threads.
- **Can recipes reach photo quality for leaves and moss?** Judge needle and beech litter beside their scans on the
  phone at 1.7 m in low sun (WM3). That decides recipes alone or the CC0 leaf atlas fallback.
- **Steady states are not unique:** an upstream edit can capture a river 3 km away. Offer "keep rivers where they
  are" (a lock on the water layer), and keep creators' edits inside their parcels.
- **The glacier shortcut's accuracy**, the scale squeeze (an estimate until the owner walks it), tile seams, and the
  GPU and CPU copies of the gully function, wind and waves agreeing.
- **Scope:** 22 surfaces, 20 tree forms, 8 regions. One valley is finished before the next is framed.
- **Memory:** an 8 km world edited everywhere at 1 m is about 270 MB a saved state; hand layers must stay sparse and
  the editor warns when they don't.

## 17. Changes to other pages (for the deployer)

- `docs/ROADMAP.md`: track W and track A steps 1 to 7 and 9 now point here.
- `docs/SURFACES.md`: decision 1 (a bounded baked list of up to 8 layers), decision 6 (ecology composition), section 8
  (land at 256 texels a metre), the new operators (section 7 here).
- `docs/LANGUAGE.md`: the `land` block and the folding of `terrain`, `world`, `road`, `forest`, `grass` and `flowers`
  (section 9.2), when WT1 ships.
- `docs/rubrics/forest.md`: new (section 12).
- `docs/MODELS.md`: the owner has no access to Fable; Opus is their top model (2026-12-05).

## 18. The panel's record

**Where the panel corrected the lead's draft** (kept so these claims are not repeated as facts, NORTH 4.6):
- "The steady state converges in a few passes" was false: undamped it oscillates (*measured* by the geologist).
- "Shallow-ice glaciers on the GPU" is far too stiff to step; replaced by D4.
- "The gully filter is for looks only, millimetres off" was wrong: it cuts up to 3 m, so the feet must use it (D5).
- "`(y−h)/√(1+|∇h|²)` is a safe distance" is wrong in valleys; replaced by the max-slope bound (distances) and the
  max-mip march (ray hits).
- "GPU drainage (Schott 2023, FastFlow)" was dropped for exact CPU drainage.
- "A few thousand texels a frame" for the cache was low: about 34k walking, still about 0.1 ms.
- "Weather composed into the cache" would cost about 10 M texels a change; moved to per pixel.
- "Brushes bias nothing; plants only from rules" became rules first, brushes bias them, hero overrides kept.
- "Strokes in the scene text" would break today's undo and save; lands get their own file.
- "Impostors to 600 m" became the canopy from 300 m inside forests.

**Round two: the panel's review of this page corrected the lead's merge:**
- "Nothing cooked needs downloading" is true only for generated land: heavily hand-edited tiles are fetched (D2).
- "Normal from the clipmaps" would band a low sun: normals come from heights before rounding (D8).
- Mixed steps at clipmap borders would crack; edge vertices blend toward the coarser level (D8).
- Near ground detail was unbudgeted and would leave a ring at 8 m: detail only, colour from the cache, +0.15 ms (D9).
- Grass would have been sunlit under trees: it receives the object cascades (6.4).
- Clump outlines near the camera look like paper: single leaves within 20 m (D13).
- The gully detail would notch lake rims and roads: it fades near water and under the built mask (D5).
- A float species lottery could swap a tree's kind at the handoff: integer lottery (D11).
- "Flint's θ 0.45" was quoted as a result; it is m/n by construction, so the laws are tested on the final heights (12).
- "369 ms" was the stream-power stage, not the whole cook (D3, 11).
- Dependencies fixed in section 15: tools no longer wait for the horizon, grass no longer waits for the whole land
  chain, uplift painting moved to WT4.

**Disagreements, settled:**
- *Download cooked tiles (tools) or cook on every device (geologist)?* Per tile, whichever is cheaper; the bytes
  are the same either way (D2).
- *Height precision:* the cook keeps whole 1/1024 m (tools); the GPU clipmap keeps 16 bits in steps of 1 cm × 2^level
  over each level's base (geologist's per-tile base, rendering's clipmap): 1 cm near, 1.3 m at the 8 km level, the step
  widening where a window's relief overflows; normals from the unrounded heights; crack-free borders (D8).
- *Near ground detail:* the two strongest surfaces add detail within about 8 m (art), colour stays from the cache
  (rendering), so there is no ring (D9).
- *Painting a surface by hand (tools) versus fields choose everything (art):* painting writes fields; a true override
  only for what no field reaches, multiplying suitability by its card; hand paint wins for ground and cover (D7).
- *Canopy distance:* 300 m inside forests, impostors on crests and edges to about 600 m; the phone's numbers decide.

## Sources

Research and all links: `work/TERRAIN-BRIEF.md`. Added by the panel:
- [Hergarten 2021, glacial stream power](https://esurf.copernicus.org/articles/9/937/2021/) ·
  [Liebl et al. 2023](https://gmd.copernicus.org/articles/16/1315/2023/gmd-16-1315-2023.pdf) ·
  [Skyrim's highest peak (UESP)](https://en.m.uesp.net/wiki/Skyrim_talk:Throat_of_the_World) ·
  [Skyrim map size (Nexus)](https://forums.nexusmods.com/topic/944893-skyrims-creation-engine-map-size-limit)
- [WebKit WebGPU capabilities](https://github.com/WebKit/WebKit/blob/main/Source/WebGPU/WebGPU/HardwareCapabilities.mm) ·
  [WebGPU subgroups support](https://caniuse.com/wf-webgpu-subgroups) ·
  [Apple: tile-based deferred rendering](https://developer.apple.com/documentation/metal/tailor-your-apps-for-apple-gpus-and-tile-based-deferred-rendering) ·
  [WWDC20 10632](https://developer.apple.com/videos/play/wwdc2020/10632) ·
  [WebKit bug 311598](https://bugs.webkit.org/show_bug.cgi?id=311598)
- [MATch](https://cdfg.csail.mit.edu/publications/match) ·
  [Real-time GPU tree generation, HPG 2025](https://diglib.eg.org/handle/10.2312/hpg20251168) ·
  [Peytavie and Gain 2024](https://people.cs.uct.ac.za/~jgain/wp-content/papercite-data/pdf/peytavie2024.pdf)
- [UE landscape edit layers](https://dev.epicgames.com/documentation/unreal-engine/landscape-edit-layers-in-unreal-engine) ·
  [UE sculpt mode](https://dev.epicgames.com/documentation/unreal-engine/landscape-sculpt-mode-in-unreal-engine) ·
  [Gaea 3](https://quadspinner.com/Gaea3) ·
  [swissALTI3D terms](https://opendata.swiss/en/dataset/swissalti3d/resource/c2d9dbe8-18ea-4ac5-972e-ba69d0b37706) ·
  [Copernicus DEM licence](https://documentation.dataspace.copernicus.eu/APIs/SentinelHub/Data/DEM/resources/license/License-COPDEM-30.pdf) ·
  [Yang 2025, Arenite](https://cs.purdue.edu/homes/bbenes/papers/Yang25ToG.pdf) ·
  [runevision's erosion filter](https://blog.runevision.com/2026/03/)
- Cited from memory, to check before quoting further: Perron 2008/2009, Roering 1999/2007, Herman 2015, Hovius 1996,
  Fairfield and Leymarie 1991, Dean 1977, Porter 1972, Leopold and Maddock 1953, Leopold and Wolman 1957, Beven and
  Kirkby 1979, Barnes 2014, Pope and Fry 1997, Palubicki 2009, Runions 2007.

---

**The owner's answer (2026-12-05): the valley floor first.** The first place made to the finished bar is the valley
floor of the northern valley: a river meadow with birch at its edges, a muddy cart track, pollarded willows, a lone
oak and a field strip (the Witcher's White Orchard). The slopes above it (pine and spruce, granite cliffs, snow on the
peaks: Skyrim's Falkreath) come after. So stream M starts with the floor's surfaces (meadow thatch, mud, the cart
track, river gravel, broadleaf litter, forest soil) and its trees (oak, birch, willow, alder).
