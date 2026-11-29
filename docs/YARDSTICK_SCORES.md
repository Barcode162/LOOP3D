# The Yardstick's scores: Loop3D beside Godot

Made by `python3 tools/yardstick.py score` on 2026-11-29 from the cards (`docs/YARDSTICK.md`), Loop3D's marks (`tests/yardstick/loop3d.json`) and the measured cards (`tests/yardstick/measured.json`). Do not edit by hand: change the marks and run it again.

Marks: 0 missing · 1 framed · 2 working · **3 as good as Godot** · 4 as good as the best anywhere · 5 beyond. Godot's marks come from what it ships (3 where it has it, by definition); *web* is Godot in a browser, where its desktop-only light (SDFGI, VoxelGI, volumetric fog) is not there.

**Weighted total: Loop3D 1.76 · Godot 2.42 (desktop) · Godot 2.37 (web).**  
Loop3D is at or above Godot on **124 of 253** cards, behind on 129, ahead on 33. How the marks are known: 10 measured here, 207 read from the code and docs, 36 believed but never tried (most need the phone).

## By domain

| Domain | Weight | Loop3D | Godot | Godot web | Ahead | Behind | Missing (0) |
|---|---|---|---|---|---|---|---|
| A · Start and size (the first three seconds) | ×3 | 2.08 | 2.83 | 2.83 | 1 | 9 | 0 |
| B · Frame budget (smoothness) | ×3 | 2.07 | 2.86 | 2.86 | 2 | 10 | 0 |
| C · Geometry, scale and drawing many things | ×1 | 2.17 | 2.42 | 2.42 | 3 | 4 | 2 |
| D · Light and shadow (the owner's first eye) | ×3 | 2.33 | 2.80 | 2.27 | 1 | 6 | 1 |
| E · Surfaces and materials | ×1 | 2.07 | 2.64 | 2.64 | 1 | 6 | 2 |
| F · Camera and the finished picture | ×3 | 2.50 | 2.42 | 2.42 | 4 | 3 | 0 |
| G · Sky, air, water, weather, particles | ×3 | 0.92 | 2.08 | 2.08 | 0 | 8 | 6 |
| H · Movement and animation (the owner's second eye) | ×3 | 1.40 | 2.47 | 2.47 | 0 | 9 | 3 |
| I · Physics | ×3 | 1.27 | 2.07 | 2.07 | 1 | 8 | 7 |
| J · Sound | ×1 | 2.00 | 2.50 | 2.50 | 1 | 6 | 2 |
| K · The language (scripting) | ×1 | 2.17 | 2.58 | 2.58 | 4 | 5 | 1 |
| L · The editor | ×2 | 2.00 | 2.50 | 2.50 | 1 | 7 | 1 |
| M · Bringing things in (assets) | ×1 | 1.80 | 2.50 | 2.50 | 2 | 5 | 3 |
| N · Screens and menus (UI) | ×1 | 1.17 | 2.58 | 2.58 | 1 | 10 | 1 |
| O · Input | ×1 | 1.88 | 2.75 | 2.75 | 1 | 4 | 2 |
| P · Worlds, land and life | ×1 | 1.10 | 1.60 | 1.60 | 3 | 3 | 5 |
| Q · Game machinery | ×1 | 1.20 | 1.30 | 1.30 | 2 | 3 | 5 |
| R · Many players | ×1 | 0.20 | 1.70 | 1.70 | 0 | 7 | 8 |
| S · Film and video | ×1 | 1.88 | 1.50 | 1.50 | 2 | 2 | 3 |
| T · Reliability | ×1 | 2.38 | 2.62 | 2.62 | 2 | 4 | 0 |
| U · Shipping | ×1 | 1.75 | 2.75 | 2.75 | 1 | 5 | 2 |
| V · Accessibility and safety | ×1 | 0.60 | 1.60 | 1.60 | 0 | 3 | 3 |
| W · Learning (time to a first game) | ×2 | 2.20 | 2.80 | 2.80 | 0 | 2 | 0 |

## The measured cards (both engines, one machine)

2026-11-29, Intel(R) Xeon(R) Processor @ 2.10GHz; Godot 4.5.1.stable.official.f62fdbde1. Native, not the phone: these compare the engines' own code (script and physics), which the phone runs the same way, only slower. The same scene and counts on both sides (`tools/yardstick.cpp`, `tests/yardstick/godot/bench.gd`).

| Card | Test | Loop3D | Godot (its own physics) | Godot (Jolt) | Better |
|---|---|---|---|---|---|
| K01 | Speed: 1 million loop steps | 47.95 ms (sum right) | 16.335 ms (sum right) | (same) | Godot |
| K12 | 10 000 lines of script start in < 1 s | 84.9 ms (10000 lines, ran) | 147.598 ms (10000 lines, ran) | (same) | **Loop3D** |
| I01 | A tower of 20 boxes stands still | 5 boxes (fell: 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20) | 10 boxes (fell: 11 12 13 14 15 16 17 18 19 20) | 14 boxes (fell: 13 15 16 17 18 19 20) | Godot |
| I02 | 2 000 bodies falling into a pile | 28.44 ms (at 60 steps/s: mean 28.44 ms, worst 63.51 ms; at its own 120: mean 46.65 ms, worst 121.22 ms) | 34.9631 ms (mean 34.96 ms, worst 68.18 ms per frame (60 ticks/s)) | 1.723 ms (mean 1.72 ms, worst 7.18 ms per frame (60 ticks/s)) | Godot |
| I03 | A fast bullet never passes through a wall (CCD) | 0 stopped (ball ended at x = 249.37 m (the wall is at 10 m)) | 1 stopped (ball ended at x = 9.90 m (the wall is at 10 m)) | 1 stopped (ball ended at x = 9.91 m (the wall is at 10 m)) | Godot |
| I04 | Joints: hinge door, chain, rope | 20 links (5: +1%, 10: +1%, 20: +4%, 50: +57%, 100: +385%) | 10 links (5: +8%, 10: +3%, 20: +102%, 50: +711%, 100: +864%) | 10 links (5: +8%, 10: +6%, 20: +27%, 50: +1037%, 100: +802%) | **Loop3D** |
| I13 | Ray and shape queries (what did I hit) | 121.8 ms (1983 of 10000 hit) | 32.63 ms (1441 of 10000 hit) | 10.39 ms (1441 of 10000 hit) | Godot |

## The upgrade list: where Loop3D is behind Godot

Most important first (the domain's weight × how far behind). Cost is weighed when each is written as a work order (`docs/WORK_ORDERS.md`); the owner picks the order.

### To build (known from the code or measured)

| # | Card | Test | Loop3D → Godot | Today | To reach Godot |
|---|---|---|---|---|---|
| 1 | D14 | Light cookies (a lamp's patterned shade) | 0 → 3 | No light cookies. | yes |
| 2 | G07 | 1 000 000 particles on the GPU | 0 → 3 | No particle system (fireflies and butterflies are things). | 100 000 |
| 3 | G08 | Particles hitting the ground and walls | 0 → 3 | No particles to collide. | yes |
| 4 | H08 | Faces (blend shapes, 52 shapes) | 0 → 3 | No blend shapes, no faces. | yes |
| 5 | I03 | A fast bullet never passes through a wall (CCD) | 0 → 3 | No continuous collision: the ball went through the wall (Godot stopped it). | yes |
| 6 | I05 | A car with springs and wheels | 0 → 3 | No wheels or vehicle. | yes |
| 7 | I07 | Ragdoll | 0 → 3 | No ragdoll. | yes |
| 8 | G06 | Rain and snow (falling, gathering) | 0 → 2 | Rain and snow only as sounds and erosion; nothing falls. | particles |
| 9 | G11 | Underwater look | 0 → 2 | No underwater look. | by shader |
| 10 | H02 | Blend walk → run by speed | 1 → 3 | One procedural walk; no blend by speed. | blend space |
| 11 | H03 | State machine (idle, walk, jump, fall) | 1 → 3 | walk, sit and look are built in; no state machine. | yes |
| 12 | H06 | Clip moves the body (root motion) | 1 → 3 | Clips move things by keys; no root motion from a clip. | yes |
| 13 | H07 | Clip from one skeleton on another (retarget) | 1 → 3 | One standard skeleton (66 bones) for every person; no retargeting. | at import |
| 14 | H09 | Hit reaction: stumble and recover (physical blend) | 0 → 2 | No ragdoll to blend. | ragdoll on/off |
| 15 | I12 | Things float in water (buoyancy) | 0 → 2 | No buoyancy. | scripted |
| 16 | L05 | Scene tree (what's in the scene) | 1 → 3 | The script is the list of what's in a scene; no tree panel. | yes |
| 17 | W02 | A beginner makes a jump-and-run level | 1 → 3 | No jump, no enemies, no goal pieces: a jump-and-run can't be made in a day. | < 1 day |
| 18 | A04 | Download size of a full small game (one level) | 2 → 3 | The bar's models alone are over 40 MB of .glb files; the recipe scenes are tiny text. | < 40 MB |
| 19 | A06 | Works offline after the first visit | 1 → 2 | A service worker exists only to make the page isolated for threads (web/isolate.js); nothing is kept for offline. | yes |
| 20 | A09 | Survives the GPU being lost (tab in background) | 1 → 2 | No rebuild after a lost graphics device: the page must be reloaded. | reloads |
| 21 | B03 | 100 000 copies of one tree (instancing) | 2 → 3 | The forests draw many trees, but their 'visibility' still costs 6 to 8 ms on the phone (DONE, phase 8). | 60 fps |
| 22 | B05 | 1 % slowest frames over 5 min walk | 2 → 3 | The recording page measures it: the courtyard steady at 60, the Woods 32 fps on High at 2x. | < 25 ms |
| 23 | C11 | Booleans (cut a hole in a wall) | 0 → 3 | No boolean cuts. | in the editor |
| 24 | C12 | Decals (stickers on any surface) | 0 → 3 | No decals. | yes |
| 25 | D03 | Lamps that cast shadows, at once | 2 → 3 | Two shadowed lamps at a time on Phone (START.md); High traces every lamp's shadow. | 8 |
| 26 | D04 | Light bounced off walls, live (GI) | 2 → 3 | The light cache: probes relit near a change, live, but over seconds, not under one. | moves with the lamp in < 1 s |
| 27 | D08 | Light shining out of a surface (emissive) lights the room | 2 → 3 | Glowing surfaces light the room in film and through the light cache; live direct light only from the lamps that stand for them. | yes |
| 28 | D09 | Contact shadows (thin shadow under a cup) | 2 → 3 | Screen-space contact shadows tried and dropped (changed 0.03% of pixels); shadow maps catch most contact. | yes |
| 29 | E09 | Parallax / depth on flat surfaces | 0 → 3 | No parallax depth. | yes |
| 30 | F04 | Depth of field (blurred background) | 2 → 3 | Depth of field in film and a live switch; not lens-true bokeh. | yes |
| 31 | F09 | Camera shake and smooth follow | 1 → 2 | orbit and shot words; no follow camera yet (next on the Scripts shelf), no shake. | scripted |
| 32 | F11 | Screenshots and video from the game | 2 → 3 | Stills from the live player (loop_capture) and film frames; no live video clip. | screenshot |
| 33 | G01 | Physical sky with sun and night | 2 → 3 | A physical sky with sun and night; the stars are blurry blobs (open gap). | yes |
| 34 | G05 | River and lake (flowing, reflecting) | 1 → 2 | World generation carves rivers; no water flows in them. | by shader |
| 35 | G09 | Fire and smoke that look real | 1 → 2 | flicker for flame light; no fire or smoke to see. | flipbooks |
| 36 | H01 | Play a clip on a skinned character | 2 → 3 | Skins bend live on the chip (the arm); clips play on skeletons; not 100 characters. | yes |
| 37 | H15 | Blind test: "does it move like a person" (rubric "motion") | 1 → 2 | Jointed mannequins with no hands or faces (ROADMAP review). | 6/10 |
| 38 | I01 | A tower of 20 boxes stands still | 2 → 3 | The tallest tower standing after 10 s: Loop3D 5 boxes, Godot 10, Godot with Jolt 14. | stands |
| 39 | I02 | 2 000 bodies falling into a pile | 2 → 3 | 2 000 boxes falling: 28 ms a frame at 60 steps a second (49 at its own 120); Godot Physics 35 ms, Jolt 1.7 ms. | 60 fps |
| 40 | I13 | Ray and shape queries (what did I hit) | 2 → 3 | 10 000 rays against 1 000 boxes: 122 ms (Godot 33 ms, Jolt 10 ms). | yes |
| 41 | I14 | Triggers and contacts as events | 2 → 3 | Scripts get events (when) and blockers; contacts are not sent to scripts as events. | yes |
| 42 | K04 | Step through with breakpoints | 0 → 3 | No breakpoints or stepping. | yes |
| 43 | M02 | FBX and Blender files | 0 → 3 | No FBX or Blender import. | yes |
| 44 | N07 | A UI in the 3D world (a screen on a wall) | 0 → 3 | No screens inside the world. | yes |
| 45 | O06 | Actions you can rebind | 0 → 3 | No rebinding. | yes |
| 46 | P04 | Characters find their way (navmesh) | 0 → 3 | No pathfinding: walk_player walks straight. | yes |
| 47 | P05 | 200 characters walking without bumping | 0 → 3 | No crowds or avoidance. | avoidance |
| 48 | Q09 | Many languages (translation) | 0 → 3 | No translation. | yes |
| 49 | R01 | Two phones see each other move | 0 → 3 | No networking. | yes |
| 50 | R03 | Objects kept in step (replication) | 0 → 3 | No networking. | yes |
| 51 | R06 | WebSocket and WebRTC from the browser | 0 → 3 | No WebSocket or WebRTC in the player. | yes |
| 52 | U06 | VR / headset (the story: "step inside") | 0 → 3 | No headsets. | yes |
| 53 | E10 | Cel shading with ink lines | 0 → 2 | No cel shading or ink lines. | via shader |
| 54 | J09 | Streaming long music without stutter | 1 → 3 | Every sound is made by the synth: there is no way to play a recorded song. | yes |
| 55 | J11 | Voice chat (Bar3D needs it) | 0 → 2 | No voice chat in Loop3D (the old bar had it). | via WebRTC |
| 56 | K05 | Types caught before running | 1 → 3 | loop check finds unknown words and wrong settings before running; no types. | optional |
| 57 | K10 | Fast native code when needed | 1 → 3 | Only the engine is native; a project cannot add native code. | yes |
| 58 | L03 | Property panel for any object | 2 → 3 | A picked thing's name, size and settings; not every setting of every kind. | yes |
| 59 | L07 | Paint land and scatter plants | 1 → 2 | Land and plants come from recipes; no brushes to paint them. | plugin |
| 60 | L10 | Prefabs (reuse one thing, change all copies) | 2 → 3 | Library entries placed with use: change the entry and every copy changes; no per-copy overrides. | yes |
| 61 | L12 | Snap, grid, align | 2 → 3 | Handles snap; no alignment tools. | yes |
| 62 | L14 | Built-in help: the right tool at the right time | 1 → 2 | Help is in the docs and the chat; no assistant inside the engine. | docs |
| 63 | M03 | Textures squeezed for the phone on import | 1 → 3 | Pictures shrunk and decoded on every core; no phone compression formats. | yes |
| 64 | M04 | Re-import keeps your changes | 1 → 3 | Models are referenced by file; there is no import step that keeps edits. | yes |
| 65 | M07 | Scanned models (photogrammetry, splats) | 0 → 2 | No scanned models or splats. | meshes |
| 66 | N01 | Layout that fits every screen (anchors, boxes) | 1 → 3 | The page's own lines and choices fit every screen; a game cannot build its own screens yet. | yes |
| 67 | N04 | Rich text (bold, colour, icons in text) | 1 → 3 | No rich text in game screens. | yes |
| 68 | N05 | Themes and styles | 1 → 3 | One look for every game's lines; no themes. | yes |
| 69 | N11 | 1 000 list items scroll smoothly | 1 → 3 | No list widget for games. | yes |
| 70 | O05 | Tilt and gyro aiming | 0 → 2 | No tilt or gyro. | yes |
| 71 | P06 | Behaviour (patrol, chase, flee) | 0 → 2 | No behaviours (ROADMAP: no enemies or helpers that think). | scripted |
| 72 | R02 | 50 players in one place | 0 → 2 | No networking. | yes |
| 73 | R04 | Smooth on a bad connection (prediction) | 0 → 2 | No networking. | by hand |
| 74 | U02 | iPhone app | 1 → 3 | Plays in Safari; no app. | yes |
| 75 | U05 | Consoles | 0 → 2 | No consoles. | — |
| 76 | V01 | Colour-blind modes | 0 → 2 | No colour-blind modes. | by hand |
| 77 | V03 | Reduce motion, no flashing | 0 → 2 | No reduce-motion setting. | by hand |
| 78 | W05 | Help in plain words when stuck | 1 → 2 | Help comes from the chat outside the engine. | yes |
| 79 | C08 | Mesh changed every frame (a flag, a wave) | 2 → 3 | Skins bend on the chip every frame and cloth remakes its mesh; no general per-frame mesh word for scripts. | yes |
| 80 | C10 | Smooth curved surfaces (subdivision) | 1 → 2 | Rounded box edges by steps; no subdivision surfaces. | at import |
| 81 | E03 | Light under the skin (subsurface) | 2 → 3 | subsurface and subsurface_color; a simple live version, full in film. | screen-space |
| 82 | E04 | Glass and water bending light (refraction) | 2 → 3 | Glass bends light with dispersion in film (bidirectional); live glass is simpler. | screen-space |
| 83 | E11 | Several styles side by side (real, cel, pixel) | 1 → 2 | Twelve film looks (colour grades) per scene; no per-object styles. | via shaders |
| 84 | J04 | Echo of the room (reverb zones) | 2 → 3 | One reverb by room size per scene; no zones. | by zone |
| 85 | J07 | Mixer with groups and effects | 2 → 3 | A mixer with a limiter; no groups of effects to edit. | yes |
| 86 | K01 | Speed: 1 million loop steps | 2 → 3 | One million loop steps: Loop3D 48 ms, GDScript 16 ms (the middle of 3 runs). | < 50 ms |
| 87 | K11 | Autocomplete and docs while typing | 2 → 3 | Word suggestions while typing in the editor (code.autocomplete), with each word's help. | yes |
| 88 | M01 | glTF model with materials and bones | 2 → 3 | glTF models with materials and pictures (our own decoders); no skins or animations yet. | yes |
| 89 | N02 | Sharp text at any size | 2 → 3 | Sharp text (the browser's), but only for lines, titles and choices. | yes |
| 90 | N10 | Text size and contrast settings | 1 → 2 | No text size or contrast setting for players. | by hand |
| 91 | Q02 | Change scene with a fade | 2 → 3 | go_to changes scene; streamed with no wait is not there. | yes |
| 92 | R07 | A world that lives on a server (NORTH 5) | 1 → 2 | loop run plays a scene with no screen: a world could live on a server; nothing serves it. | headless server |
| 93 | R08 | Join by link, no install | 1 → 2 | A link opens a scene, alone. | yes |
| 94 | S02 | Render a film to a video file | 2 → 3 | film() renders every frame to pictures; no video file. | yes |
| 95 | T04 | Bad files and bad scripts never crash it (fuzzing) | 1 → 2 | Bad scripts are caught with their line; never fuzzed. | yes |
| 96 | T06 | Old projects still open after an upgrade | 1 → 2 | Words change and old scenes are mended by hand. | migration |
| 97 | U04 | Windows, Mac, Linux | 2 → 3 | Plays in a desktop browser; the native loop command has no window. | yes |
| 98 | V04 | One-handed play | 1 → 2 | The move stick and look share the screen; no one-handed mode. | by hand |

### To measure first (never tried; most need the phone, and may already be fine)

| Card | Test | Mark today | Why | The bar |
|---|---|---|---|---|
| A11 | Runs on a 4-year-old phone (iPhone 12) | 1 | Never run on an older phone. | 30 fps on the bench scene |
| B06 | 10-minute heat test: fps at minute 10 ÷ minute 1 | 1 | No 10-minute heat run has been recorded. | > 0.8 |
| B07 | Battery used in 10 min of play | 1 | Battery never measured. | < 8 % |
| B13 | Memory stays flat over 30 min (no leak) | 1 | No 30-minute memory run. | < 5 % growth |
| L11 | Search everything | 1 | No search across the editor. | yes |
| A01 | Cold start: tap the link → first moving picture | 2 | Starts and shows a scene; never timed cold on 4G (the recording page times scenes, not the first load). | < 5 s on 4G |
| A02 | Warm start (cached) → first picture | 2 | Cached player and cooked trees kept between visits make warm starts faster; not timed. | < 2 s |
| A05 | Something to look at while loading (no blank screen) | 2 | A loading message while a scene is made; the scene does not fade in as it streams. | a progress screen |
| A07 | Memory after start, empty scene | 2 | The meter reports memory on the phone; no number recorded for an empty scene. | < 300 MB |
| A08 | Survives the phone going to sleep and back | 2 | Safari pauses the page and the one clock resumes; not checked how quickly. | resumes |
| B01 | Empty scene frame time | 2 | The frame graph times every step on the phone; no empty-scene number kept. | < 2 ms |
| B02 | 10 000 different boxes, all moving | 2 | Moving things are drawn by the cluster path; 10 000 at once never tried. | 60 fps |
| B09 | Hitch when 100 objects are added in one frame | 2 | The change tracker updates only what changed; a hundred additions at once never timed. | < 1 frame over |
| B10 | Frame pacing (spread of frame times) | 2 | The recording page keeps every frame's time; the spread is not scored yet. | ±2 ms |
| B14 | Input to picture delay (tap → seen) | 2 | Not measured. | < 80 ms |
| D11 | Sunrise to night in 60 s, all live | 2 | The day runs on the one clock; a full minute from sunrise to night never judged. | no pops |
| G12 | Lightning flash lights the world | 2 | A script can flash a lamp with shadows; no lightning word. | yes |
| H11 | Time slows and speeds (the owner's story) | 2 | One clock; clips play forwards, backwards and held; a time scale for slow motion not checked. | yes |
| N03 | Right-to-left and Asian text | 1 | The browser could show any script, but games cannot make text screens. | yes |
| N09 | Screen reader works | 1 | Not checked with VoiceOver. | yes |
| O07 | Vibration | 1 | One vibrate call in the page; Safari ignores it. | yes |
| E13 | Texture memory compressed on the phone (ASTC) | 2 | Model and surface pictures go up as images; compressed formats on the phone not confirmed. | yes |
| J02 | 64 sounds at once | 2 | A mixer of many voices; 64 at once not measured. | yes |
| J03 | Delay from tap to sound | 2 | Not measured. | < 50 ms |
| N08 | Safe area on a phone (the notch) | 2 | The player keeps clear of the notch; not checked in every scene. | yes |
| O03 | Game controller on the phone | 2 | The player reads game controllers (web/loop_ui.js); not tried on the phone. | yes |
| Q04 | Pause | 2 | The page can pause; not a script word. | yes |
| S08 | Hide the UI for a clean clip | 2 | Modes and the menu hide; not one tap for a clean clip. | yes |
| T01 | 1 hour of play without a crash | 2 | No hour-long run recorded. | yes |
| T07 | Builds the same twice (reproducible) | 1 | Not checked. | yes |
| U03 | Android | 2 | Should play in Chrome on Android (WebGPU); never tried, no app. | yes |

## Where Loop3D is already ahead of Godot

| Card | Test | Loop3D | Godot | Why |
|---|---|---|---|---|
| S03 | Film-quality offline render (rays) | 4 | 0 | A bidirectional path tracer for film. |
| C04 | Clusters of triangles picked per frame (virtual geometry) | 3 | 0 | Clusters picked per frame on the chip (beyond Godot); film-detail models at 60 fps on the phone not yet shown. |
| I11 | Same input → same result every run (determinism) | 3 | 0 | One clock, deterministic steps; the sameness test plays a scene twice and gets the same world. Across devices not tested. |
| Q05 | Dialogue and story trees | 3 | 0 | Story scenes with lines, choices (ask) and what they remember (loop play). |
| J10 | Sound made from recipes (no files) | 4 | 2 | Every sound from recipes: footsteps on eight grounds, impacts, fire, wind, rain, birds, music. |
| L09 | Works on a phone, fully | 4 | 2 | Made for the phone first: the sheet, thumb-sized handles, one-finger moves. |
| M06 | A shared library with credits and licences | 4 | 2 | library/ with a card, credit and licence for every entry; loop library check refuses one without a licence. |
| A03 | Download size of the empty player | 4 | 3 | player.wasm 2.5 MB on gh-pages (player_mt.wasm the same), under the 3 MB of mark 4. |
| B04 | 10 million triangles in view | 3 | 2 | Clusters (Nanite's idea) in WebGPU: the Woods draws 3.7 M triangles a frame at 60 on the test machine; beyond Godot, which has no virtual geometry. |
| B12 | The engine shows where each millisecond goes | 4 | 3 | The frame graph's steps are timed by the graphics chip's own timers and shown on the phone (the meter, the Budget page). |
| C02 | Things out of view cost nothing (frustum culling) | 4 | 3 | The graphics chip culls every piece itself, one draw. |
| C03 | Things behind walls cost nothing (occlusion) | 4 | 3 | Occlusion tested live against last frame's depth and retried against this frame's: works for moving walls, nothing prepared ahead. |
| D07 | Area lights (a glowing panel, a window) | 3 | 2 | panel_light and strip; panels cast soft shadows on the phone (2026-11-24). |
| E06 | Cloth sheen (velvet) | 3 | 2 | sheen layer (velvet, fabric surfaces). |
| F03 | Motion blur | 1 | 0 | Motion blur only in film (cinema.motionBlur); none live. |
| F07 | Tone mapping and colour grading | 4 | 3 | ACES and AgX, LUT grading, and twelve named film looks (noir, golden, seventies...). |
| F08 | Lens: vignette, chromatic shift, grain | 3 | 2 | Vignette, chromatic shift and grain built in (grain off live by choice). |
| F10 | Phone held upright frames the scene well | 3 | 2 | cam.portraitWide frames an upright phone on its own. |
| K02 | Change a script while playing, keep the state (hot reload) | 3 | 2 | The editor's Live rebuilds the scene a moment after typing; the running state is not kept. |
| K03 | Errors in plain words with the line | 4 | 3 | Problems in plain words on their line with the fix ('did you mean', the hint). |
| K08 | A beginner writes "a tree beside the river" | 1 | 0 | The language reads like words, but nothing turns rough phrasing into code yet (the assistant). |
| K09 | One bad script can't crash the game | 3 | 2 | A runaway loop is stopped with its line; script errors are caught and the scene keeps running. |
| M08 | Assets stay text (diff, merge in git) | 4 | 3 | Text is the source: scripts, worlds, models and surfaces are all recipes in git. |
| N12 | Health bars, inventories, dialogue boxes ready-made | 1 | 0 | A dialogue box (say, ask with choices); no bars, bags or maps. |
| O02 | On-screen joystick | 3 | 2 | A move stick on screen (push past half stands a sitting player up). |
| P01 | Land from a recipe (hills, valleys) | 3 | 2 | terrain with ridges and rain erosion; world() with plates, rivers and rain shadows. |
| P03 | 1 000 000 plants placed by rules | 3 | 2 | forest, grass and flowers by rules; the grown world places forest by climate. |
| P08 | A whole city made from rules | 1 | 0 | Building windows as a material; no city generator. |
| Q03 | Settings menu (sound, picture, controls) | 3 | 2 | The player's menu: Detail, Budget and settings, ready-made for every game. |
| S04 | Same scene for game and film | 4 | 3 | The same scene feeds film and live. |
| T02 | The engine's own tests run on every change | 4 | 3 | GitHub's Check builds and runs about 300 tests and the editor checks on every push; picture tests by hand. |
| T08 | Open source licence the owner can ship under | 4 | 3 | Made from scratch: the owner owns all of it. |
| U01 | Web | 4 | 3 | The web, on WebGPU. |
