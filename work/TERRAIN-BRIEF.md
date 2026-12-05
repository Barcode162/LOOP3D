# Terrain brief: what we have, what the best use (research for the masterplan)

Written 2026-12-05 for job TERRAIN. It feeds `docs/TERRAIN.md` (the masterplan). Facts only; no design decided
here. Sources at the end.

## 0. The owner's order (2026-12-05, short)
Our world-generation toolkit is weak. Study what the big tools and games use; draft a plan; study the maths and
reasoning; review the plan and say what we would do differently; then five of us (the lead and four agents)
make the best plan: **one MASTERPLAN for the whole terrain side.** Aim: land like Skyrim and The Witcher, with
clever ideas taken from real life. Check every "obvious" choice for a better or cheaper one, even by 1%.
**Extreme tool power, very low cost for the quality.** The land is permanent now, so its materials are redone
to a professional bar: real grass, plants and ground surfaces instead of almost nothing.

## 1. The rules that bind the plan (CLAUDE.md, NORTH, FOUNDATION)
- Phone first: iPhone 15 Pro Max, Safari, WebGPU only (no WebGL). 60 fps; the frame plan in FOUNDATION 7
  (16.7 ms: see-and-draw 2.0, shadows 2.5, shape+stored light 1.5, gather 2.5, light pixels 3.0, reflections
  1.0, fog+sky 1.0, rebuild 1.0, film look 0.7, spare 1.5). Terrain, grass, trees and water must live inside it.
- Live light only: no lightmaps, nothing lit ahead of time. Caches redone when something changes are allowed.
- From scratch (no outside runtime libraries); free; text is the source (recipes; the engine makes the rest);
  every asset licensed and credited; one way to do each thing.
- FOUNDATION already plans: visibility buffer + clusters + two-pass occlusion; a world distance field in clipmap
  bricks shared by light, fog, sound, AI and "grass and gravel that scatter"; a radiance cache; screen probes;
  a physical sky (one model of the air); froxel fog; temporal upscaling; land streamed in cells; a world core
  with a fixed tick that can run on a server.
- The owner's eye: light and movement first; stutter, flat, plastic and clutter break it; nothing rough.
- The rubrics `docs/rubrics/valley.md` and `docs/rubrics/hill.md` already say what good land looks like.
- ROADMAP track W (land, 11 steps) and track A (water and air, 12 steps) are the old plan for this area.

## 2. Where we are (read from the code, 2026-12-05)
| Part | Today | Honest level |
|---|---|---|
| Land shape | `HeightMap` (`engine/geometry/terrain.*`): fBm noise with ridges and domain warp, droplet hydraulic erosion (Beyer style, 120k droplets), thermal erosion; one square map, turned into one mesh. | working, small scale only |
| Big worlds | `generateWorld` (`engine/geometry/world_gen.*`): plates, stream-power carving (Braun-Willett implicit), talus, lake filling, climate (lapse rate, rain shadow), 7 ground classes, forest density; 257 grid points over 8 km (32 m a cell). Streamed as 256 m chunk meshes (`world_stream.*`). Tested against nature's rules. | right science, coarse; the picture is "smooth grey cones on a green sheet" (ROADMAP) |
| Drawing the land | Ordinary meshes per terrain or chunk; LOD by remaking chunks at a `step`. No clipmap, no continuous LOD, no height texture on the GPU. | framed |
| Ground surface | One material per terrain (`material:`), e.g. `meadow_ground`, a layered surface recipe (base, coat, coat2, vary, detail) projected from above in world space. No blending by slope, height, wetness or flow; no triplanar on cliffs; no painted layers. Ground surfaces in the library: `meadow_ground`, `trodden_earth`, `dirt_road`. | working for one field; nothing for a world |
| Roads | `road` word: smooth curve, levels the land (cut and bank), crowned mesh with ruts, grass verge. | working, good |
| Grass | `grass(...)`: CPU-made tuft meshes ("curved blades"), placed by Poisson disk. No GPU grass, no wind field, no LOD rings, no clumping. | framed |
| Plants | `plants.cpp`: branching trees with leaf cards (`TreeShape`, conifer option, detail levels), noisy rocks, tufts, ferns, four flowers, logs, columns. Forest placement by Poisson disk with a slope limit. No impostors, no ecology rules, no species beyond pine/broadleaf/olive. | working, below the bar |
| Water | A flat `ground` with `material: "water"`. `WorldMap` knows lakes and flow, but nothing draws rivers. | 0 of 10 (ROADMAP) |
| Editor tools for land | None. The PC version (`web/editor/desk.*`) offers a `terrain(...)` snippet and a terrain detail slider. No sculpt, paint, stamp, spline, biome, erode or water tools. | missing |
| Far view | Chunks shown to 1 km, hidden past 1.25 km. No horizon rings, no impostor mountains. | missing |

## 3. What the best use (by tool and game)
**Offline generators (where game land is usually made)**
- **World Machine:** node graph; generators, layout shapes and splines; hydraulic erosion with *flow, wear and
  deposition masks* as outputs; thermal weathering, coastal erosion, snow; selectors (height, slope, curvature);
  tiled builds. The Witcher 3's land was shaped here, then imported. *Idea worth taking: erosion's masks drive
  texturing and placement.*
- **Gaea (QuadSpinner):** node graph; GPU Erosion 2 with selective precipitation and orographic (rain-shadow)
  control (2.2, July 2025); 10 snow and ice nodes (Glacier, Snowfield, IceFloe); data maps (flow, wear,
  deposits, soil, angle, curvature, occlusion); colour from satellite palettes. **Gaea 3** (announced Dec 2025,
  early access mid-2026): vector tools for rivers, lakes and roads; sand and snow simulation; a "2.7D
  displacement" system. *Ideas: real-scale erosion, rain shadow inside erosion, glaciers, drawn rivers and roads.*
- **Houdini heightfields:** erode (hydro, thermal, debris, bedload), masks by feature, scatter, layers; Far Cry 5
  built its world tools on it (rivers, cliffs, roads, fences, biome painter).
- **World Creator:** GPU, real-time sculpt and erosion, biomes, rivers by spline, rule-based texturing (height,
  slope, cavity, flow); 2025.2 adds "fluvial advection": rain washing colour down the land.

**Engines**
- **Unreal 5.7 (Nov 2025):** Landscape with non-destructive *edit layers*; sculpt tools (sculpt, smooth,
  flatten, ramp, erosion, hydro erosion, noise, retopologize, mirror, region copy/paste, blueprint brushes);
  landscape splines (roads that deform and paint); weight-painted layers with height blending; *Runtime Virtual
  Texturing* (the blended ground cached in pages, also used to blend meshes into the land); World Partition
  streaming; Water plugin (ocean, lake and river bodies that carve the land; Gerstner waves); **PCG is
  production-ready** (rule graphs that scatter by attributes, along splines, with exclusions; GPU PCG at run
  time); **Nanite Foliage** (experimental: assemblies for variety, skinning for wind, voxels for distant
  leaves; Epic says assemblies are what made the Witcher 4 demo's forest fit in memory); a Procedural
  Vegetation Editor (experimental).
- **Unity:** heightmap terrain with splat maps; Terrain Tools brushes (bridge, clone, noise, terrace, contrast,
  sharpen peaks, slope flatten, hydraulic, thermal and wind erosion, twist, pinch, smudge, stamp) with a stack of
  brush-mask filters (noise, height, slope, concavity). Third-party leaders: MicroSplat (triplanar, stochastic
  tiling, distance resampling, rule texturing), Gaia (stamps, spawners), MapMagic (infinite node worlds).

**Games (the look the owner named)**
- **Skyrim (Creation Engine):** land in cells (33x33 heights a cell), textures painted per quadrant with a few
  layers; **mountains and cliffs are mostly big rock meshes laid over the land**, with a *directional* material
  that puts snow on whatever faces up; distant land and objects as generated LOD meshes, trees as billboards.
  Design: landmarks seen from far (the Throat of the World), mountains as walls between regions, roads in the
  valleys, something to find every short walk.
- **The Witcher 3 (REDengine 3, GDC 2014, Gollent):** shape from World Machine; a **clipmap** in memory (Novigrad:
  46x46 tiles of 512x512, a 1024x1024 window, five levels) as a texture array; texturing **per pixel by slope**:
  each texel names a background and an overlay material, with a slope threshold stored in 3 bits (7 values);
  terrain shadows; hi-Z culling; picking only the nearest clipmap level. Cliffs again as rock meshes; dense
  SpeedTree vegetation with wind; painted grass.
- **The Witcher 4 demo (UE 5.6/5.7, 2025):** a large forest made feasible by Nanite assemblies; foliage that
  bends in wind through skinning; distant foliage as voxels.
- **Horizon Zero Dawn (Decima, GDC 2017, van Muijden):** **GPU placement at run time**: density maps worked out
  from rules (height, slope, curvature, water, roads...), turned into points by dithering, around the player
  every frame; nothing stored. 500+ asset types, 100,000+ objects in view, about **0.25 ms** of GPU on average.
  Horizon Forbidden West adds tiled deferred texturing for foliage and alpha-tested things (GDC, McLaren).
- **Ghost of Tsushima (GDC 2021, Wohllaib):** every blade made on the GPU: a cubic Bezier from height, width,
  tilt and bend; tiles carrying height, material and grass type; 15 vertices near, 7 far, blended at the switch
  (secondary sources; about 83,000 blades and 2.5 ms on PS4 are unconfirmed). One wind for everything.
  **Ghost of Yotei (2025):** about twice the grass and objects through GPU-driven drawing (a million trees and
  stones in about 60,000 draws); distant mountains baked into textures; deep snow deformed by tessellation and
  displacement; particles that read the ground's material, its dents and the water's flow.
- **Far Cry 5 (Dunia, GDC 2018):** GPU terrain quadtree and a terrain virtual texture; a cliff shader; Houdini
  world tools; a **biome painter**: paint a biome and its trees, ground cover and ground surface follow rules.
- **Frostbite (Battlefield):** procedural shader splatting with slope per pixel (2007); later a terrain virtual
  texture and GPU "decorators" (grass and stones placed from the ground's layers).
- **Kingdom Come: Deliverance 2 (CryEngine, 2025):** the forests are its strongest picture; the land is built
  after real Bohemian places (an example of "inspired by real life").
- **Serious Sam 4 (GDC 2019):** the usual layers for big outdoor scenes: bare land, forest impostors, near trees,
  grass blades as geometry.

**Research (the newest maths)**
- Stream power with uplift: Braun and Willett 2013 (O(n) implicit, what we use); Cordonnier et al. 2016 (mountain
  ranges from a painted uplift map); **Schott et al. 2023, "Large-scale terrain authoring through interactive
  erosion simulation"** (fast drainage-area approximation on the GPU: paint uplift, watch ranges form);
  **Tzathas et al. 2024 (Eurographics)**, analytical stream-power solutions, very fast; **Schott et al. 2024
  (SIGGRAPH), terrain amplification using multi-scale erosion**: a low-resolution map turned into a
  high-resolution one that still drains correctly; Jain et al. 2024 (FastFlow), flow routing and depression
  filling on the GPU.
- Glaciers: Cordonnier et al. 2023 (SIGGRAPH), "Forming terrains by glacial erosion": U-valleys, cirques, horns,
  fjords (Skyrim and Skellige are glacial landscapes).
- Ecosystems: Cordonnier et al. 2017 (vegetation and erosion together); Makowski et al. 2019 (synthetic
  silviculture); Ecoclimates (Palubicki et al. 2022); 2026: "Interactive control of large-scale ecosystem
  simulation" (SIGGRAPH Asia, listed on Galin's page). A SIGGRAPH 2026 erosion paper by McDonald and Cordonnier
  ("stochastic geomorphological transport", DOI 10.1145/3811336) is listed in an accepted-papers set but could
  not be confirmed further.
- Also: Galin et al. 2019, "A review of digital terrain modeling" (the survey); Génevaux et al. 2013 (rivers
  first, land around them); Guérin et al. 2022 (gradient terrain authoring); Paris et al. 2019 (3D features:
  overhangs, arches, caves); Priority-Flood (Barnes 2014) for lakes; Mei et al. 2007 and Šťava et al. 2008 (pipe-
  model water erosion on the GPU, used for interactive brushes).
- Noise: Perlin and simplex gradient noise, fBm, ridged and hybrid multifractals (Musgrave), domain warping and
  derivative-damped fBm that looks eroded (Quilez); Minecraft 1.18 shapes height from several noises
  (continentalness, erosion, peaks and valleys) through splines.
- Textures: height-based blending; triplanar, and Quilez's *biplanar* (two samples instead of three); hex tiling
  against visible repeats (Heitz and Neyret 2018; **Mikkelsen 2022, three samples a pixel**; a 2025 paper on
  Laplacian blending suggests caching the blended ground in a virtual texture instead); virtual texturing
  (Far Cry 4's adaptive virtual texture; Unreal's runtime virtual texture).
- Geometry: geometry clipmaps (Losasso and Hoppe 2004; GPU Gems 2, 2005); chunked LOD (Ulrich 2002); CDLOD
  (Strugar 2009, continuous morphing in the vertex shader); GPU quadtrees with compute culling and indirect draw;
  concurrent binary trees (Dupuy 2020) for adaptive triangulation on the GPU. WebGPU demos exist for CDLOD with
  virtual texturing; none found that are measured on a phone.
- Vegetation: space colonisation (Runions 2007), Weber-Penn parametric trees (1995), self-organising trees
  (Palubicki 2009); Crysis vegetation wind (GPU Gems 3, ch. 16); octahedral impostors for far trees.
- Water: Tessendorf FFT ocean; Gerstner waves; flow maps (Valve 2010); depth colour by absorption
  (Beer-Lambert); Fresnel for water (F0 0.02); hydraulic geometry (Leopold and Maddock 1953: a river's width,
  depth and speed from its flow).

## 4. Phone facts that shape the plan (to measure, not assume)
- Safari on iOS 26 has WebGPU on by default. ASTC texture compression is reported on 100% of Apple GPUs;
  BC is reported but broken on some. `shader-f16` and `float32-filterable` on Safari are unconfirmed: check
  `adapter.features` on the owner's phone.
- Apple GPUs draw in tiles and hide unseen pixels before shading; **`discard` (alpha-tested leaves and grass
  cards) defeats that**, which is why opaque blade geometry or a depth pre-pass matters on this phone.
- `r32float` is not filterable without `float32-filterable`; `r16float` has 11 bits of precision (about 1 m at
  2 km of height); height textures need a plan (16-bit integers with manual filtering, or local offsets).
- No tessellation shaders and no geometry shaders in WebGPU: fine detail near the camera comes from a denser
  vertex grid, compute-made meshes, or parallax in the pixel shader.

## 5. Open questions for the panel
1. One land model: a height map with rock meshes for cliffs (Skyrim, Witcher), or height map plus the distance
   field for overhangs and caves (FOUNDATION already builds the field)?
2. Drawing the land: geometry clipmap, CDLOD quadtree, or clusters in the visibility buffer?
3. Ground materials: weights for N layers, the Witcher's "two materials and a slope rule per texel", or the
   blended ground cached in a virtual texture or clipmap?
4. Surfaces from recipes (text is the source, kilobytes to download) or CC0 photo scans (instant quality,
   megabytes each)? Scans as the ruler only?
5. Placement: stored points (Poisson today) or Horizon-style GPU rules every frame?
6. Edits as text (stroke lists) or as stored height layers?
7. Which erosion at which scale: stream power for ranges, particles or pipe model for gullies, glaciers?
8. Water: one river system from the flow network, or water bodies by hand (Unreal style), or both?

## Sources
- Unreal 5.7: [release](https://www.unrealengine.com/news/unreal-engine-5-7-is-now-available) ·
  [Nanite Foliage](https://dev.epicgames.com/documentation/en-us/unreal-engine/nanite-foliage) ·
  [Digital Production](https://digitalproduction.com/2025/11/12/unreal-engine-5-7-foliage-pcg-and-in-editor-ai/)
- Gaea: [2.2](https://www.cgchannel.com/2025/07/quadspinner-releases-gaea-2-2/) ·
  [2.2 erosion](https://digitalproduction.com/2025/07/18/gaea-2-2-unveils-frosty-nodes-and-selective-erosion/) ·
  [3.0](https://www.cgchannel.com/2025/12/quadspinner-unveils-gaea-3-0/) ·
  [World Creator 2025.2](https://docs.world-creator.com/release-notes/version-2025.x/world-creator-2025.2)
- The Witcher 3: [GDC Vault](https://www.gdcvault.com/play/1020394/Landscape-Creation-and-Rendering-in) ·
  [slides copy](https://es.scribd.com/document/369764097/Gollent-Marcin-Landscape-Creation-And) ·
  Frostbite: [Andersson 2007](https://www.advances.realtimerendering.com/s2007/Andersson-TerrainRendering(Siggraph07)-CourseNotes.pdf)
- Horizon: [GDC 2017 slides](https://www.guerrilla-games.com/media/News/Files/GDC2017_VanMuijden_GPUBasedProceduralPlacementInHorizonZeroDawn.pdf) ·
  [Forbidden West deferred texturing](https://gdcvault.com/play/1028035/Adventures-with-Deferred-Texturing-in)
- Ghost of Tsushima: [GDC Vault](https://gdcvault.com/play/1027214/contactUs) ·
  [GDL 2025 slides](https://projet.liris.cnrs.fr/origami/topics/gdl/gdl_talk_49/GDL26.03_2025.pdf) ·
  Ghost of Yotei: [PlayStation blog](https://blog.playstation.com/?p=411201) ·
  [GamingBolt](https://gamingbolt.com/ghost-of-yotei-devs-explain-how-they-made-its-vast-reactive-world-run-fast-on-ps5)
- Research: [Schott 2023](https://history.siggraph.org/?p=132308) ·
  [Tzathas 2024](https://diglib.eg.org/handle/10.1111/cgf15033) ·
  [Schott 2024 amplification](https://research.adobe.com/publication/terrain-amplification-using-multi-scale-erosion) ·
  [Galin's 2025 list](https://perso.liris.cnrs.fr/eric.galin/2029-2025.html) ·
  [SIGGRAPH 2026 papers set](https://huggingface.co/datasets/ai-conferences/SIGGRAPH2026) ·
  [Mikkelsen 2022 hex tiling](https://jcgt.org/published/0011/03/05/paper.pdf) ·
  [Laplacian blending 2025](https://arxiv.org/pdf/2502.13945) ·
  [Hoppe clipmaps](https://hhoppe.com/proj/gpugcm/)
- Phone: [WebGPU status](https://github.com/gpuweb/gpuweb/wiki/Implementation-Status) ·
  [ASTC on iOS](https://web3dsurvey.com/webgpu/features/texture-compression-astc/platform/iOS) ·
  [WebKit BC bug](https://bugs.webkit.org/show_bug.cgi?id=299237)
- KCD2: [Xbox Wire](https://news.xbox.com/en-us/2025/02/04/building-an-authentic-bohemia-in-kingdom-come-deliverance-2/)
