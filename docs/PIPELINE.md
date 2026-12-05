# The picture pipeline

The user's plan for how Loop3D draws a frame, made the plan on 2026-11-08 from their page
**Loop3D Pipeline Plan: The Strongest Combination** (https://claude.ai/artifact/VZd81mzPbKVqvXGud7Kmjm).
`PLAN.md` holds the order of work; this page holds the whole plan, and what we change in it as we go is written
here.

## The idea
The strongest pipeline is the one that gets closest to the cinema picture inside 16.7 ms on the iPhone, not the
one running the most techniques. Every choice is judged by two numbers: **milliseconds on the phone**, and
**distance from the cinema picture**.

"Use as much as possible" works by giving every technique a job instead of running them all at once. 41 of the
50 get one: live on every tier, an upgrade for stronger devices, a baking tool, a world-building piece, a
reference, a research experiment or a fallback. One is held in reserve, and 8 are out, each with its reason.

The clever part is shared foundations: six pieces of machinery built once, with most techniques riding on them,
so adding a technique costs one new step in the frame, not a new system.

## The six shared foundations
Three already exist; the frame graph, the score and the light cache are new.

| Foundation | What it is | What rides on it | Loop3D today |
| --- | --- | --- | --- |
| Frame graph | Each step of the frame says what it reads and writes; the graph orders the steps, reuses memory, checks the iPhone's 8-storage-buffer limit and times every step | Every step; Phone, High and Ultra become three recipes of the same steps | None: one 2,352-line renderer (`engine/gpu/renderer.cpp`) and one 1,699-line shader file (`engine/gpu/shaders.h`) |
| Reference and score | The cinema path tracer, plus an error score of each live picture against it, per scene | Every decision in this plan; cinema also bakes light | Cinema and Trailer exist (`engine/render/pathtracer.*`, `shots.h`); no score yet |
| One BVH | Boxes inside boxes on the GPU, so rays find triangles fast | Ray-traced shadows, Ultra, probe updates, ReSTIR, baking | Exists: two levels (`engine/geometry/bvh.*`), for lamp shadows on High and for Ultra |
| One frame history | Last frame's picture, depth and motion for every pixel | Frame blending, upscaling, denoising, ReSTIR reuse, occlusion culling, ambient occlusion | Frame blending keeps a history (`render.taa`) |
| One light cache | A sparse grid of probes, each holding the light around it as 9 numbers, the same maths as the sky | Bounced light, rough reflections when screen rays miss, the light inside fog | None (sky light only) |
| One change tracker | Version numbers on everything, so work happens only where something changed | Cluster uploads, sun shadows, probe relighting, sky reflections | Only for sending what moved (rebuild step 1) |

## One frame, step by step
A Phone frame runs eight steps in this order; High and Ultra add to steps 4 and 5, and Ultra's path tracing
replaces the lighting in step 5.

1. **Update the world.** Flat tables on the processor; the change tracker marks what changed, and only that is
   sent to the graphics chip. *Uses: change tracker.*
2. **Find what's seen.** Clusters culled by the view and by last frame's depth, then drawn once into the
   visibility buffer. *Uses: frame history.*
3. **Relight the light cache** (the big new one). A few probes a frame get fresh rays through the BVH, only where
   a lamp or object changed; cinema bakes the starting light. *Uses: BVH, change tracker, light cache.*
4. **Lamps and shadows.** The lamp grid: in the bar each pixel checks about 10 lamps, not 103. Sun shadows in
   steps. Phone: shadow maps for the main lamps. High: ray-traced shadows and ReSTIR DI. *Uses: change tracker;
   the BVH on High.*
5. **Light every pixel once.** PBR materials with grid lamps, sky reflections and bounce light from the cache,
   plus contact shadows and ambient occlusion. High: screen reflections. Ultra: path tracing. *Uses: light
   cache, frame history.*
6. **Fog.** Fog cells lit by the same lamp grid and light cache, instead of building their own. *Uses: lamp
   grid, light cache.*
7. **Blend and upscale.** Drawn at about two-thirds size; past frames rebuild full size and clean up noise. The
   resolution rises and falls with the frame graph's measured timings. *Uses: frame history.*
8. **Film.** Bloom, exposure and AgX tone mapping turn light into the final picture.

Steps 4, 5 and 6 all read the same lamp grid and light cache, which is what keeps a frame with this many
techniques lean.

## The phone's budget
The whole frame gets 16.7 ms on the iPhone for 60 frames a second, and it's a graphics-chip problem: the phone
runs of 2026-11-05 (12 scenes, before cluster drawing; `perf/`) show The Woods at 159 ms of graphics-chip time a
frame and 1 ms of processor time (6 fps), even at half resolution.

Per-step targets stay blank until phase 1 times each step on the phone; guessing them now would steer the work
toward the wrong step. Once measured, going over budget is handled in a fixed order: first the resolution drops
(step 7), then the step that buys the least accuracy per millisecond is turned down.

*From opening the page to the first frame, 2026-12-04* (the owner: "takes a million years to even load and
barely works"). Timed with `tools/load_check.js` (the page's own moments, every fetch, and the engine's load
steps, `loop_load_steps`: `LoadSteps` in `engine/core/meter.h`). What made it slow, and what changed:
- **Every pipeline made before the first frame:** about 30, 13 of them the giant scene shader in its variants
  (seconds of shader compiling on a phone). Now each is made the first time a frame needs it
  (`GpuRenderer::pipe`), so a Phone scene makes only the few it draws with.
- **A change of setting rebuilt everything:** each `render.` setting remade every pipeline, at once, as it
  changed (the page sets a dozen while it starts). Now a setting only marks the renderer; `settle()` takes the
  changes once, before the next frame, and drops only the pipelines a change touches.
- **The library came one file after another:** the Loft's 167 `use` files were fetched in a chain. Now
  `LoopUI.assemble` asks for every file it can see at once, and the order of the text is kept.
- **Surfaces baked on one core:** all of a scene's surface tiles are now baked side by side (`JobSystem`).
- **The bounced light baked on the main thread:** the film renderer's copy of the scene and 3 ms of rays a frame,
  started again whenever a lamp moved: in the Dark Room its bounce took about a minute to fill. It is now worked
  out on the graphics chip (step 6 below, *the bounced light on the graphics chip*).
The Dark Room in the test browser: the scene started 11.7 s after the page opened, now 1.1 s; its bounced light
was whole about a minute later, now on its first frame. The Loft's first frame: 16.0 s, now 2.8 s. Moving the Detail
slider: 10 to 11 s a step, now 1.3 to 4 s; a step already seen keeps its compiled programs (`pipe()`).

## Every technique's role
41 of the 50 get a job, 1 waits in reserve and 8 are out. **Have** = Loop3D already runs it; **New live** =
added on every tier; **Upgrade** = High or Ultra only.

| # | Technique | Role | Job, or why it's out |
| --- | --- | --- | --- |
| 1 | Procedural generation | Bake | Terrain and forests made while cooking a project |
| 2 | Scene graph | Out | Flat tables plus typed relationships (4, 6) do its job faster |
| 3 | Streaming | World | Big worlds loaded around the player (rebuild step 12) |
| 4 | Data-oriented design / ECS | Have | The world as flat lists (rebuild step 1) |
| 5 | Incremental updates | Have | Grows into the change tracker |
| 6 | Typed relationships | World | Knows which room a lamp or object is in, so a change relights only that room |
| 7 | Spatial index | Have | The one BVH |
| 8 | Frustum culling | Have | Per cluster, on the graphics chip |
| 9 | Draw per object + LOD | Fallback | Kept only for devices where cluster drawing fails |
| 10 | Occlusion culling | New live | Skipping what's off-screen already took the bar from 1,894 things drawn to the 443 in view; this skips the ones of those 443 hidden behind walls, tested against last frame's depth |
| 11 | Instancing and batching | Have | Folded into cluster drawing |
| 12 | Visibility buffer | Have | Lights each pixel once |
| 13 | Signed distance fields | Reserve | Only if contact shadows and ambient occlusion score poorly against cinema |
| 14 | Clusters / meshlets | Have | Rebuild step 4 |
| 15 | Gaussian splatting | Out | Captured blobs can't be relit by your lamps |
| 16 | Phong / Blinn-Phong | Out | Replaced by PBR (17) |
| 17 | PBR microfacet / GGX | Have | The same material maths as cinema |
| 18 | Layered materials | Have | Clear-coat, sheen, skin, see-through leaves |
| 19 | Image-based light | Have | Re-filtered only when the sun moves |
| 20 | Neural materials | Out | Needs training and research-grade graphics-chip support |
| 21 | Shadow maps | Have | The sun on every tier, plus the main lamps on Phone (phase 5) |
| 22 | Shadow-caster culling | Have | Cluster culling from the sun's view |
| 23 | Cascades and soft filtering | New live | Sun shadows in steps; a step is redrawn only when something in it moves |
| 24 | Tiled / clustered lights | New live | The bar: about 10 lamps a pixel instead of 103; the same grid lights the fog |
| 25 | Contact shadows | New live | Short rays for tiny shadows the maps miss |
| 26 | Ray-traced shadows | Upgrade | High: the two brightest lamps (runs today); Ultra: every lamp |
| 27 | ReSTIR DI | Upgrade | High: shadows from many lamps with one ray a pixel |
| 28 | Baked lightmaps | Not used | The owner, 2026-11-24: live light only (`CLAUDE.md`). No lightmaps; bounced light lives in the light cache, worked out while playing and redone when things change |
| 29 | Sky as 9 numbers | Have | Its maths is reused for every probe |
| 30 | Ambient occlusion | New live | Small creases the probes are too coarse for |
| 31 | Light propagation volumes | Out | Probes (35) do the same job better |
| 32 | Screen-space GI and reflections | Upgrade | High: glossy floors and counters; falls back to the light cache |
| 33 | Voxel cone tracing | Out | Too much memory for a phone; probes do the job |
| 34 | Live path tracing + denoising | Upgrade | Ultra |
| 35 | Probe grids / DDGI | New live | The light cache, relit by a few rays a frame through the BVH |
| 36 | Lumen | Out | Too much machinery; its best ideas live in the light cache |
| 37 | ReSTIR GI | Upgrade | Ultra: cleaner bounce light from fewer rays |
| 38 | Radiance cascades | Research | Tested against the light cache with the score |
| 39 | Split radiance cascades | Research | Its sparse storage is borrowed for the light cache; the full method is tested on High |
| 40 | Physical sky | Have | Recomputed only when the sun moves |
| 41 | Exposure and tone mapping | Have | AgX |
| 42 | Bloom and lens effects | Have | Unchanged |
| 43 | Dynamic resolution | Have | Steered by the frame graph's timings |
| 44 | Frame blending (TAA) | Have | Grows into upscaling (47) |
| 45 | Fog | Have | Height fog with the sun's glow today; grows into fog cells lit by the lamp grid (24) and the light cache (35) |
| 46 | Denoisers | Upgrade | Ray-traced shadows on High, and Ultra; shares the frame history |
| 47 | Temporal upscaling | New live | Draw at about two-thirds size, rebuild full size from history (phase 7) |
| 48 | Path tracing | Reference | The cinema renderer: truth and baker |
| 49 | Bidirectional path tracing | Reference | Later: candles behind glass and other hard light |
| 50 | Metropolis light transport | Out | Hard to build; 49 covers your scenes |

## Build order
Measure first, restructure second, add techniques third. Every phase passes the same gate: every scene keeps
playing, nothing gets slower on the phone, and the score against cinema doesn't get worse (or improves, when the
phase is meant to change the look).

1. **Measure.** The phone benchmark on the current cluster build, at least the bar and The Woods. The error
   score against cinema. `loop budget` counting the cluster way. Nothing after this is decided blind.
   *Tools (2026-11-08):* the recording page times whatever is played on the phone (`docs/TUNING.md`, section 5);
   `loop budget` counts the cluster way; `loop score tests/pictures` renders the cinema picture of each picture
   test's view and scores the live one against it (`engine/render/score.h`: ΔE in CIELAB after matching
   brightness, film bars left out; 0 the same, about 2 barely visible, 10 plainly different); the scores are
   kept in `perf/score.md`.
2. **Frame graph.** The renderer split into steps that each say what they read and write, every step timed on
   the phone (if Safari gives no graphics-chip timers, a step is timed by switching it off for a few frames).
   Same picture, same speed: a pure restructure.
   *Done 2026-11-08:* `engine/render/frame_graph.h` (tested natively); the frame is shadow, ultra, visibility,
   light, blend, forward, exposure, bloom, film, its order checked; each step timed by the chip's own timers
   (`timestamp-query`) where it has them, in the meter and in every recorded part (`steps`); every pipeline's
   storage buffers checked against the iPhone's 8 (the visibility and light passes use exactly 8). Pictures 12
   of 12; the same speed measured before and after. Still to learn from the phone: whether Safari has the
   timers (each recording lists the chip's features); without them, the fallback above.
3. **Change tracker and frame history.** Version numbers on graphics-chip work, and each pixel's motion recorded
   from the visibility buffer: the two foundations most later phases plug into.
   *Done 2026-11-08:* `engine/render/change_tracker.h` (tested); its first user, the sun's shadow, drawn again
   only when the placements, shapes, settings or the sun's view (sun, box, eye) change. Each copy's move since
   the last frame drawn (written only for copies that moved); frame blending reads the copy each pixel shows
   from the visibility picture and follows it. Measured: the Glade standing still about a quarter less
   graphics work on the test machine; a board moving at 6 m/s 598 sharp edges with motion, 346 without.
4. **Occlusion culling.** Clusters tested against last frame's depth, then what was hidden tested again. How
   many of the bar's 443 things in view are really seen is counted first, and is the target.
   *Done 2026-11-08:* two passes in the visibility step (Nanite's way). A depth pyramid (each level the farthest
   depth of 2×2 below, half the picture's size at the bottom) is made after the first pass; the cull tests each
   piece's box against last frame's pyramid first, and the second pass draws what that skipped but this frame's
   own pyramid shows. `render.occlude` (on); the meter and every recorded part count the pieces drawn
   (`pieces`: first pass, second). Counted on the test machine: the Woods 53,728 → 33,255 pieces, the cabin
   47 → 28, the Glade 14,042 → 12,661, the bar 2,427 → 2,369 (an open room: the bar's cost is its lamps, phase 5),
   the hall 64 → 64. Pictures 12 of 12. The phone's milliseconds come from its next recording.
5. **Direct light** (the first half of the old "smart light"). The lamp grid (about 10 lamps a pixel in the bar),
   shared with the fog; the unfinished one on `parked/light-grid` (builder, tests and budget counting done) is
   the start. Sun shadows in steps, each redrawn only on change. Shadow maps for the main lamps on Phone. Contact
   shadows.
   *Started 2026-11-08, with the sun's shadow (the phone's recording: 16 to 27 ms a redraw in the Glade and the
   Woods):* no sun, no redraw; the box moves in steps of an eighth of its size and is an eighth bigger, and the
   shadow's detail is judged from the eye rounded to those steps, so walking redraws it every few metres; copies
   that moved in the last two seconds are drawn every frame on a copy of the kept shadow of the rest (a 32-bit
   depth map, copyable; skip bit 2048 draws it all every time, for comparing: `tools/shadow_check.js`). The
   timers: a frame that doesn't follow the last timed one only sets the finish line (the untimed frame's tail
   was charged to the first step, the shadow: 17 ms in the hall, which has no sun).
   *The lamp grid, 2026-11-08* (`engine/render/light_grid.h`, 5 tests): the lamps in a tree (halved along their
   longest side; points with points, panels facing alike together, spots alone); a group is sent as one more lamp
   (its members' light added up at their light-weighted middle, as big as the ball holding them, which softens
   its shine). A grid over the lamps (at most 4,096 cells): each cell lists a cut through the tree, each group
   used only from `render.lampGrouping` (7) of its sizes away from all of the cell, else its halves. Every lamp
   reaches every pixel, alone or in its group. The bar: 75 entries per surface for 103 lamps (`loop budget`),
   pictures 12 of 12 (the bar 1.79). Tried first and dropped: lamps listed only within a reach, the rest as a
   soft per-cell light (the parked design): on average 63% of a bar pixel's lamp light came from the soft part,
   and its missing shine on the glossy floor showed (the bar 10 to 18 of 2.0 allowed).
   *Lamp shadow maps, 2026-11-08* (Phone, where no rays are traced): the first `render.lampMaps` (2) lamps in the
   list (the brightest near the eye; panels go last and never get one) each get six 90-degree views
   (`render.lampMapSize` 256 square), tiles of one depth picture; each view is a cluster list (the still copies
   within 15 m, culled per view), all twelve drawn in one pass with a viewport per tile. Kept by the change tracker
   ("lamp maps": which lamps, the placements, shapes, settings, movers); moving things are left out of them. The
   shader picks the view facing the point and compares (2x2 blended). Checked against High's rays: the cabin 0.75
   apart (8.5 without); the cabin's and the bar's reference pictures renewed.
   *Soft lamp shadows, panels and moving lamps, 2026-11-24:* the two rows go to the lamps giving the most light
   where the eye is, panels as well as bulbs (a panel's map is taken 3 cm in front of it; before, a softbox or a
   window never cast a shadow on Phone, so a room it lit looked lit everywhere). Each mapped lamp's edge is as soft
   as the lamp is wide (a bulb's diameter, a panel's side), found the film's way: the things in the way round the
   point and their distance from the lamp first, then the map read over the width of soft edge that gives
   (percentage-closer soft shadows: 8 reads and 8 blended compares on Phone, 16 on High). A lamp that keeps moving
   kept its row marked "not drawn" every frame and so never cast a shadow; a row redrawn for its own lamp now stays
   on. The rows are handed out again once the shapes are cooked. Surface Box against film: 3.1 to 2.5 (worst tenth
   7.5 to 5.6).
   *2026-11-09:* each lamp keeps its row (only a newcomer's is drawn, one lamp a frame); a map reaches only where
   its lamp gives a quarter of a lux (2-15 m), fixed when the lamp takes the row (a flickering flame keeps its
   map); a layer per lamp. *Sun shadows in steps:* the shadow map has two layers, the near box as before and a far
   one `kFarShadow` (5) times its size, in steps of its own eighth, drawn with the lamp-view pipeline (its matrix
   in a uniform), moving things left out, kept by the change tracker ("sun far view"). The shader uses the near
   map inside 80% of its box, the far one beyond 96%, blended between, with the same softness in metres. Skip
   bit 4096 turns the far map off; ?shadowdistance= sets the near box (tests).
   *Contact shadows, tried and dropped 2026-11-09:* 8 steps over 0.25 m across the depth picture (read only in the
   light pass) towards the sun and the mapped lamps: 0.03% of the bar's pixels changed, nearly none of the people
   scene's, and only as outlines round thin things; the maps already catch it at Phone's resolution. In reserve.
6. **Bounced light** (the second half). Cinema bakes the light cache; live, a few probes a frame are relit, only
   where something changed. Ambient occlusion fills the small creases.
   *The light cache, 2026-11-09* (`engine/render/light_cache.h`, 6 tests): at most `render.lightCacheProbes`
   (2048) probes over every copy's box, at least 1 m apart. Each is baked by the path tracer's probe mode
   (`PathTracer::probeLight`: lamps and the sun seen straight on left out, the live renderer draws those; with
   more than 8 lamps, 4 picked at each bounce by lumens over distance squared, the bsdf's rays not counting
   lamps), 64 rays, 2 bounces, no ray brighter than 8 times the others' average (fireflies); stored as the light
   on six faces (the first two orders of its spread were tried first: they overstate light from the side, the
   courtyard's shaded walls turned red); a probe whose rays mostly hit backs is inside something and takes its
   neighbours' light; each probe blended 2/5 with its neighbours' 1/10 when sent. The renderer bakes
   `render.lightCacheMs` (3) a frame on the main thread (the phone's page has no threads), nearest the eye first;
   unbaked probes hold the sky's light (as before); the path tracer (37 MB for the bar) lives only while baking,
   stops at once when the scene changes (it points into it) and starts again at most every 2 s. The shader reads
   it for the soft light (6 textures, blended between probes and faces) and dims sky reflections by how much of
   the sky the probes see that way. `loop score --reuse` scores against saved cinema pictures. Scores (cinema at
   32 samples):

```
scene                    score  worst tenth  brightness
showcase_hall             11.2         15.9        1.44
showcase_materials        24.6         36.0        1.39
showcase_light            28.6         76.7        0.52
showcase_sky               5.0         10.1        1.14
showcase_fog              36.7         50.8        1.07
showcase_physics          30.0         87.3        1.26
showcase_people           24.8         47.9        1.28
showcase_glade            33.3         53.6        1.24
courtyard                  9.0         17.3        2.23
cabin                     13.5         25.7        1.38
the_woods                 21.0         30.0        1.96
bar                       11.9         29.6        1.15
average 20.8 over 12 scenes (ΔE: 0 the same picture, about 2 barely visible, 10 plainly different)
```
   *Relit near a change, 2026-11-09:* each lamp's light is smoothed over ~0.7 s; when the average moves more than
   35% from what was baked, the probes within its half-a-lux reach (2-30 m) are marked to bake again
   (`markNear`, `waitingOrder`), as are those round a thing that moved over 25 cm and came to rest (where it was
   and where it is); a fresh path tracer bakes only them, nearest the eye first, at most every 2 s. The cabin's
   candle put out: 320 of 980 probes (`tools/cache_check.js`); its fire, all of them (its light fills the room).
   *Each side reads its own probes, and a carried lamp's bounce keeps up, 2026-11-24:* a surface blends the eight
   probes round a point a third of the spacing in front of it, each by nearness times how much it is on the
   surface's side (`probeFacing`: ((cos + 1) / 2)^2, DDGI's weight, Majercik 2019, without its floor of 0.2). Before,
   probes behind a wall or under a floor were blended in as much as the room's: the Dark Room's shadowed wall got
   0.6% of its lit part's light (film 24%); now 6%. A lamp moving no longer counts as a new scene (the path tracer
   keeps its own copy of the lamps): it once cancelled the bake every frame, so a lamp that kept moving got no
   bounce at all; now the probes near where it went, and where it was, are relit each half metre it moves (or a
   tenth of its reach; `lampMovedFar`).
   Against film (cinema at 64 samples, the 16 picture tests): average 16.7 to 14.6; the people 26.2 to 21.2, the
   courtyard 12.1 to 9.0, the cabin 15.9 to 13.8, the hall 11.7 to 9.9; the fog 11.1 to 11.6 and the windows 1.0
   to 1.2 a little worse. The Dark Room (now with a pale corner and a film camera at the player's eye): 2.4.
   *The bounced light on the graphics chip, 2026-12-04* (`engine/gpu/renderer_bounce.cpp`,
   `engine/gpu/shaders/bounce.wgsl.h`), in place of the main-thread bake above (its setting
   `render.lightCacheMs` is gone). The same probes (`layOutLightCache`) and the same lighting (`cacheLight4`,
   six faces, DDGI's weights), now one 3D picture written by the graphics chip:
   1. *The world in blocks:* every opaque thing drawn three times, looking along x, y and z, into blocks a
      quarter of the probes' spacing wide (at most 2^20, 12 MB); each block adds up the colours that land in it
      (each thing's own average: its surface tile's or its picture's smallest copy, less its metal) and keeps
      the brightest glow. Glass, a lamp's own glowing shape and a glowing thing smaller than a block (a bulb's
      glass, a flame: as a whole block it would shine many times its size) are left out; leaves and cut-out
      pictures fill only half their blocks (light comes through a canopy's gaps). Made again when the shapes or
      places change, at most four times a second.
   2. *The probes:* each frame an eighth of them (all of them on the first frame, so a scene shows its bounce at
      once) send 64 rays through the blocks (Amanatides-Woo), turned by a random rotation each time. A ray that
      leaves gathers the sky (its harmonics); one that hits a block gathers its colour times the sun and lamps on
      it (a shadow ray through the blocks for the six brightest, the rest as much in shadow as those) plus the
      probes' own light there from last time (so light bounces again and again), plus its glow. No ray brighter
      than 8 times the average. Each face is blended with what it had (slowly while the light holds, by half when
      it changes a lot) and the lighting's copy is blended 2/5 with each neighbour it can see 1/10. A probe inside
      a block sends no rays: it takes its neighbours' light. Tried instead: moving it out (a probe in a ceiling
      went up onto the roof, in the sun, and showed as yellow blotches), and the lighting leaving it out (where
      all but one of the probes round a place were inside, that one lit it: a probe under the ground left a
      dark wedge on the Fog's grass).
   A lamp that moves or goes out has its bounce follow within a few frames (`tools/cache_check.js`: the Dark
   Room's bulb put out, the picture 24 frames later within a tenth of where it ends). Its cost in the test
   browser (processor-drawn, not the phone): the probes 42 ms, the blocks 10 ms when made; the phone's own
   times wait for the recording page. The 16 picture tests against the bake: 7 the same, 7 a little different (bounce
   from blocks, not from the exact shapes), and 2 plainly, taken as the new references: the Materials room is lit
   mostly by its glowing sample balls (the "flame" one alone gives about 13 times the ceiling panel's light), which
   only the bounce can carry and which neither the bake nor the blocks catch exactly (against film: 32 for the
   blocks, 30 for the bake; its ceiling closer, its floor further); the Glade is greener under its trees (against
   film the same, 37). The Woods' reference is left to the human-body job, which holds it (the new bounce
   differs from it by 2.3).
   *The fog's soft light* is the light cache's halfway along each view. Phase 6's scores (cinema at 32 samples):

```
scene                    score  worst tenth  brightness
showcase_hall             11.3         16.7        1.44
showcase_materials        24.4         36.4        1.41
showcase_light            28.6         76.6        0.52
showcase_sky               5.0         10.3        1.14
showcase_fog              12.5         23.9        1.28
showcase_physics          30.0         87.2        1.26
showcase_people           24.8         48.0        1.27
showcase_glade            24.9         45.5        1.12
courtyard                  9.0         17.3        2.23
cabin                     13.5         25.8        1.39
the_woods                 21.7         30.1        1.87
bar                       12.0         30.0        1.16
average 18.2 over 12 scenes (ΔE: 0 the same picture, about 2 barely visible, 10 plainly different)
```
7. **Final image.** Frame blending grows into upscaling; dynamic resolution steered by the frame graph's timings.
   *Upscaling, 2026-11-09:* the picture after frame blending is the full size (outW_ x outH_ at render.ratioPhone
   2 / render.ratioHigh 2 pixels a point); what's drawn is the automatic resolution's share of it. The blend pass
   runs at full size: each pixel takes the drawn sample nearest it (pixel k's sample lies at k + 0.5 + this frame's
   shift; 16 Halton spots), weighted exp(-2.8 d^2) times 0.2, clamps its past (read with a 5-sample Catmull-Rom)
   to the 3x3 colours round that sample in YCoCg, and starts afresh from the drawing blended up. Exposure, bloom
   and film then work at full size (postW_); render.sharpen (0.25) adds to the look's own sharpening. On a 3x
   screen at 430 x 932 points, drawn at 1x: 0.91 from a full 2x drawing (the old stretched 1x: 2.13), edge strength
   1.20 (full 1.22, old 1.08).
   *Resolution steered by the step timings, 2026-11-09* (`engine/render/resolution.h`, 3 tests): the frame's
   steady work split into what goes with the drawn pixels (visibility, light, forward, ultra; and blend, bloom,
   film when not upscaled) and what doesn't (shadow maps; post on the full picture); steps that missed the
   latest timed frame left out. Dropping: to the scale where that split fits 85% of the budget, or holding when
   the part that doesn't scale fills it alone (a frame over twice the budget still steps down). Climbing: when the
   split says the next size up fits. Without timers: the old way (all the time scales). The far sun shadow's
   pieces: the near's detail divided by `kFarShadow`.
8. **Upgrades.** ReSTIR DI and screen-space reflections on High; ReSTIR GI on Ultra.
   *Screen reflections, 2026-11-09 (High, render.ssr):* in the light pass, for a surface rougher than 0.5 nothing;
   else the reflected ray stepped 24 times (0.04 m, then 1.28 times longer each) across the depth picture; a step
   just behind what the eye sees (within 0.1 m + 5% of the way) is the hit, read from last frame's blended picture
   where that point was (the frame's new `prevViewProj`), divided by the exposure; its weight falls near the
   picture's edges and with roughness 0.25-0.5; the light cache's or sky's reflection fills the rest. The light
   pass's group holds both pasts (which is newest flips). Score neutral (thin detail; the score halves pictures).
   *The pane that mirrors the room, 2026-11-18 (every quality but Ultra, render.mirrorPane, order M60):* a pane is
   flat glass under 5 cm thick and over 1 m^2; of those in view, gathered by plane, the largest mirrors
   (`flatPane`, `largestPane` in engine/render/frame_cost.h, shared with `loop budget`). The step "mirror", before
   the scene's own: the opaque things on the eye's side of the pane drawn the old way (no clusters) from the eye
   mirrored in its plane (`mirrorIn`), with the frame's own lamps, shadow maps and light cache, into a picture half
   the size each way, only inside the pane's rectangle on screen (a scissor), cut at the plane in the shader
   (`fsMirror`; a mirrored surface's front shows as its back). Its own frame constants (no creases, no screen
   reflections: both read the eye's pictures). `fsGlass` reads it at the pixel's own place (the mirror's picture
   lands where the pane is) times the glass's own reflection, both faces (a sheet reflects about 8%); where it
   drew nothing, the old light cache and sky. The picture is in a group of its own for the glass (the light pass
   already reads 16 pictures, the most a step may). Loft: score 19.1 against 19.3 off; `loop budget` counts it
   (the Loft's lamp work 23 to 25, budget 24: the lamp grid's extra lamps are the cause to fix).
   *Every lamp's shadow, ReSTIR's first step (High, render.allLampShadows, off):* lamps past the ones traced one by
   one add up, two are picked by their unshadowed light (streaming, a seed a pixel and frame) and traced; the sum
   times their mean visibility. Grain 7.0 (off 3.7, one pick 8.6) on the bar's floor; the bar's score 11.9 off,
   12.0 on. *Kept over frames (on):* the light pass keeps each pixel's shared shadow answer in two RGBA16F
   pictures (answer, eye distance, frames kept) swapped every frame, read where the point was last frame (the
   frame's `prevCam`, `prevScreen`) if the eye distance agrees within 3%, blended by 1 over the frames kept (to
   32), written with a storage texture; one pick a pixel; one lamp fewer traced on its own (the same rays).
   The bar on High after 80 frames: grain 4.9 (off 3.9; one pick unkept 8.6), score 12.0 (off 11.9).
   ?view=6 shows the kept answer (red: started afresh).
   *The shader, whole, 2026-11-11 (the user's order; SH1):* the live shader lights every material with the film
   renderer's model (`engine/render/bsdf.cpp`), from every light: the diffuse less by what the mirror lobe takes at
   the view, the light a rough surface sends back between its own bumps (1 + f0 (1/E - 1), E from the split-sum
   fit), a clear coat lobe with its own roughness, sheen, light through thin things from behind (translucency,
   and half the subsurface in its colour), the mirror colour from `specular`, glass by its own bending strength.
   Before: the coat and the sheen came only from the sky, light from behind only from the sun, `specular` and the
   coat's roughness were never sent. Creases darken pale surfaces less (Jimenez 2016) and mirrors only where their
   own view is hidden (Lagarde 2014).
   *Panels as rectangles:* a panel within six of its diagonals is lit as what it is: its diffuse by Lambert's edge
   formula, the part below the surface's horizon cut by a ball's fit (Heitz and Hill 2017; against a brute-force
   answer over 300 cases 8% off on average, where one point was up to 46% too bright under a big panel); its shine
   as its own mirror image (the point of the panel nearest the mirrored view), never brighter than the panel. Its
   sides come from the way it faces by the film's rule, so a strip may be one long panel (N6's shader half).
   *Reflections know the sky:* each light-cache probe keeps, per face, the share of the sky it looks at that is
   open (the picture's alpha). A glossy surface mirrors the sky's picture by that share and the room's own light
   (what arrives beyond the sky's part) for the rest. Before: a closed room's floor mirrored the open sky whenever
   its lamps were bright, and nothing at all at night.
   *The glow as film's:* bloom's six levels were summed and never divided: six times film's glow, a veil over
   every picture (live metered 1.1 to 2.2 times brighter than cinema; now 0.8 to 1.2). Now each wider level counts
   three quarters of the one before and the sum is an average; halation glows round the brights only. The fog's
   sunlit share reads the far sun shadow past the near one.
   *The ladder, `render.shading`* (compiled into the lighting passes: a level's extra work isn't in the levels
   below): 0 Lowest (colour, shine, glow; 4 shadow taps; panels as points), 1 Standard (all of the above; 12 taps
   turned per pixel; Phone's own), 2 High (the sun's shadow sharp where things touch and soft far from what casts
   it, from the depths round the point and the sun's true size; 4 taps for lamp-map shadows; 12 crease points;
   reflections refine their hit; High's own), 3 Highest (16 taps, 16 crease points, 40 reflection steps). The
   fog's shafts take 8, 12, 16, 24 steps by level (their grain showed once the veil was gone). `?shading=` on the page.
   *Tried and dropped:* spreading a curved glossy thing's highlight over what a pixel covers (Tokuyoshi and
   Kaplanyan 2019): a 36-pixel chrome ball lost its sharp sky and the sun's glint became a halo.
   *The score* (cinema at 32 samples; before, then after):

```
windows 3.4 s, 3.0 M rays/s
showcase_hall             10.3         15.7        1.43
showcase_materials        27.0         37.2        1.36
showcase_light            28.1         76.4        0.52
showcase_sky               5.0         10.4        1.14
showcase_fog              13.4         24.7        1.25
showcase_physics          30.0         87.2        1.26
showcase_people           25.0         48.2        1.27
showcase_glade            25.3         46.2        1.10
courtyard                  9.0         17.3        2.23
cabin                     12.9         24.6        1.41
the_woods                 21.7         30.1        1.87
bar                       11.9         29.8        1.16
two_rooms                  0.4          1.2        1.11
windows                    2.4          6.5        1.23
average 15.9 over 14 scenes (ΔE: 0 the same picture, about 2 barely visible, 10 plainly different)
```
```
showcase_hall             12.6         20.6        1.11
showcase_materials        28.3         42.2        1.05
showcase_light            30.7         77.3        0.43
showcase_sky               5.6         10.1        1.00
showcase_fog              10.9         23.9        0.92
showcase_physics          31.1         88.6        1.15
showcase_people           26.3         50.4        1.16
showcase_glade            27.8         52.7        0.81
courtyard                 14.1         31.0        1.04
cabin                     14.7         26.4        0.95
the_woods                 24.0         33.6        1.17
bar                       13.0         29.9        0.90
two_rooms                  0.5          1.1        0.93
windows                    1.4          3.7        1.08
average 17.2 over 14 scenes (ΔE: 0 the same picture, about 2 barely visible, 10 plainly different)
```
   The average is worse by 1.3 though every picture is plainly nearer cinema's contrast and brightness: the
   veil greyed the live pictures, and a greyer picture scores nearer to anything with this measure. What it
   uncovers is next: a panel light is a visible glowing thing in film and unseen live (hall, light, physics,
   materials), and the light cache's bounce is too red on shaded walls (courtyard).
   *Found, not done:* a model's normal and glow pictures are read by neither renderer.
9. **Research.** Radiance cascades against the light cache; bidirectional paths in cinema.
10. **World.** Typed relationships and streaming (with rebuild step 12, world generation).

## Where the new research is
Four experiments come almost free once the foundations exist, because each is just a different recipe measured
with the same two numbers.
- **Change-driven light cache.** Relight only the probes a change reaches, instead of a fixed number a frame in
  rotation as DDGI does. Measure milliseconds, the score, and how many frames the picture takes to settle after a
  lamp switches on.
- **Radiance cascades in a browser.** Run them, and the 2026 split version, on our own BVH in small rooms,
  against the light cache. No one was found publishing this on WebGPU.
- **One grid, three jobs.** The lamp grid already lights surfaces; measure what fog costs when it reuses that
  grid and the light cache instead of building its own.
- **Self-tuning tiers.** Rate every step by how much it lowers the error per millisecond it costs; over budget,
  drop the lowest-rated step first, so the tiers are tuned by measurement, not guesswork.

## What the research found (2026-11-10)
- **Radiance cascades in a browser** (`loop research cascades`, CPU, our own BVH): three rooms (a window; a red
  wall; two rooms and a door), every method using the film renderer's rays, scored against 2,048 rays at each of 48
  points. Plain cascades leak through walls (a coarse level's interval starts beyond a wall the probe never saw:
  two rooms 41,000% off); with the merge checking that a probe can see where each parent ray starts, they match a
  0.5 m light cache (one room 13.3% against 13.5%; red wall 17.2% against 17.6%; two rooms 14.5% against 9.7%) for
  about five times the rays (80,000-360,000 against 36,000-69,000). Not worth it for us: closer light-cache probes
  win first.
- **ReSTIR GI on Ultra** (`ultra.reuse`): on the cabin no better than without (see PLAN.md, phase 8).
- **Bidirectional paths**: light tracing from the bulbs through glass and mirrors (`RenderSettings::lightPaths`):
  caustics where there were none, energy kept within 3%.
- **Rooms** (typed relationships): the light cache's probes' links; a lamp's change spreads only along them.

## Checked against the code (2026-11-08)
Three lines differ from the page, because the code says otherwise: the live fog is height fog (fog cells would be
new, technique 45); the bar's 1,894 → 443 was already won by skipping what's off-screen, so occlusion culling's
target is counted first (technique 10, phase 4); and the phone was measured on 12 scenes on 2026-11-05, not one.
The rules the page carries over (from scratch, phone first, eight storage buffers, nothing breaks) are
`CLAUDE.md`'s and the rebuild's.
