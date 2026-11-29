# The Yardstick: one set of tests for any game engine

Asked by the owner, 2026-11-29: "a fuck ton of tests that you could use on any game engine, so all engines are
tested equally, a checklist with criteria, so we know what to upgrade to match Godot."

**What it is:** a catalogue of test cards. Each card says what to build, what to measure and what counts as a
pass, in words that fit *any* engine (Loop3D, Godot, Unity, Unreal). Run the same cards on each engine, on the
same phone, and the scores line up side by side. Where Loop3D scores below Godot is the upgrade list.

State: **working** (2026-11-29). Every card has Loop3D's mark (`tests/yardstick/loop3d.json`, each with how it is
known: measured, read from the code, or believed but never tried); seven cards are measured on both engines on
one machine (Loop3D and Godot 4.5.1, with its own physics and with Jolt). **The scores and the upgrade list:
`docs/YARDSTICK_SCORES.md`.** Not yet: the phone runs, the blind picture cards, and Godot's column checked by
hand card by card (section 6).

## 1. The rules that make it fair

1. **Same device, same content.** Judged on the iPhone 15 Pro Max in Safari (NORTH: phone first), plus one
   desktop run for engines that can't reach the phone at full strength. Every engine builds the same scene from
   the card's description (sizes, counts, lights, materials), using the same shared models and textures.
2. **Measured, not believed.** A number comes from a run (frame time, milliseconds, megabytes, seconds), the
   median of 3 runs, after 10 s of warm-up. A yes/no comes from someone doing it, not from a feature list.
3. **Phone budget.** A frame is 16.7 ms at 60 fps (33.3 ms where a card says 30). "Smooth" means the slowest
   1 % of frames stay under 1.5× the budget.
4. **Picture cards are judged blind** against a reference picture with the rubrics in `docs/rubrics/`, marked by
   the judge without knowing which engine made it.
5. **No credit for baking** (CLAUDE.md, live light only): a lighting card is run with every light moving. An
   engine that only passes with baked light scores what it does live.
6. **Fair to each engine's best.** Each engine runs at its best settings that still fit the budget (Godot on the
   web uses its Compatibility renderer, WebGL 2, because that is what Godot 4 ships for browsers; its desktop
   Forward+ run is scored too and marked "desktop").

## 2. The six levels (NORTH 2 and 4, made into marks)

| Mark | Level | Means |
|---|---|---|
| 0 | Missing | Can't be done at all. |
| 1 | Framed | Its place exists; the card can be started but not finished. |
| 2 | Working | The card passes its basic test, roughly. |
| 3 | **Godot** | As good as Godot 4 on the same card (the bar this page exists for). |
| 4 | **Best** | As good as the best that exists anywhere (Unreal 5, film tools, the best papers that ship). |
| 5 | Beyond | Better than anything shipping, inside the phone budget (NORTH: "what's possible"). |

A domain's score is the average of its cards. The total weighs domains by the owner's eye (section 5).

**Columns in the cards:** `G` is what Godot 4 offers out of the box (✓ has it, ~ partly or through a plugin,
✗ not built in). It is written from what Godot is known to ship and must be checked by running Godot (section
6, step 3). `Bar 3` is what passes at mark 3; `Bar 4` at mark 4. Loop3D's marks are in `tests/yardstick/loop3d.json`.

## 3. The cards (23 domains, 253 cards)

### A · Start and size (the first three seconds)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| A01 | Cold start: tap the link → first moving picture | ✓ | < 5 s on 4G | < 1.5 s |
| A02 | Warm start (cached) → first picture | ✓ | < 2 s | < 0.5 s |
| A03 | Download size of the empty player | ✓ | < 10 MB | < 3 MB |
| A04 | Download size of a full small game (one level) | ✓ | < 40 MB | < 15 MB |
| A05 | Something to look at while loading (no blank screen) | ✓ | a progress screen | the first scene fades in while the rest streams |
| A06 | Works offline after the first visit | ~ | yes | yes, with saves |
| A07 | Memory after start, empty scene | ✓ | < 300 MB | < 150 MB |
| A08 | Survives the phone going to sleep and back | ✓ | resumes | resumes in < 0.5 s, same frame |
| A09 | Survives the GPU being lost (tab in background) | ~ | reloads | rebuilds without a reload |
| A10 | Rotation between upright and sideways | ✓ | no stretch | no hitch over 1 frame |
| A11 | Runs on a 4-year-old phone (iPhone 12) | ✓ | 30 fps on the bench scene | 60 fps |
| A12 | Shares as a plain link (no install) | ✓ | yes | link opens at the right scene and spot |

### B · Frame budget (smoothness)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| B01 | Empty scene frame time | ✓ | < 2 ms | < 1 ms |
| B02 | 10 000 different boxes, all moving | ✓ | 60 fps | 60 fps at 50 000 |
| B03 | 100 000 copies of one tree (instancing) | ✓ | 60 fps | 60 fps at 1 000 000 |
| B04 | 10 million triangles in view | ~ | 30 fps | 60 fps (Nanite-class) |
| B05 | 1 % slowest frames over 5 min walk | ✓ | < 25 ms | < 18 ms |
| B06 | 10-minute heat test: fps at minute 10 ÷ minute 1 | ✓ | > 0.8 | > 0.95 |
| B07 | Battery used in 10 min of play | ✓ | < 8 % | < 4 % |
| B08 | Hitch when a new material first shows (shader stalls) | ~ | < 50 ms | none (all ready before first use) |
| B09 | Hitch when 100 objects are added in one frame | ✓ | < 1 frame over | none |
| B10 | Frame pacing (spread of frame times) | ✓ | ±2 ms | ±0.5 ms |
| B11 | Resolution scales itself to hold the budget | ✓ | yes | yes, unseen (with a good upscaler) |
| B12 | The engine shows where each millisecond goes | ✓ | a profiler | per-pass GPU timings on the phone |
| B13 | Memory stays flat over 30 min (no leak) | ✓ | < 5 % growth | 0 % |
| B14 | Input to picture delay (tap → seen) | ✓ | < 80 ms | < 40 ms |

### C · Geometry, scale and drawing many things
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| C01 | Far things drawn simpler on their own (LOD) | ✓ | automatic | no visible pop |
| C02 | Things out of view cost nothing (frustum culling) | ✓ | yes | yes, on the GPU |
| C03 | Things behind walls cost nothing (occlusion) | ✓ | yes (prepared ahead) | yes, live, for moving walls |
| C04 | Clusters of triangles picked per frame (virtual geometry) | ✗ | — | film-detail models at 60 fps |
| C05 | A 4 km world with no loading screens | ~ | streams | streams at running speed with no hitch |
| C06 | Precision far from the origin (10 km out, no shake) | ~ | no shake at 10 km | no shake at 1 000 km |
| C07 | Mesh made from a recipe at run time (procedural) | ✓ | yes | yes, a city block in < 100 ms |
| C08 | Mesh changed every frame (a flag, a wave) | ✓ | yes | 100 000 points per frame |
| C09 | Fur, hair or grass as strands | ~ | cards | strands at 60 fps |
| C10 | Smooth curved surfaces (subdivision) | ~ | at import | live, by distance |
| C11 | Booleans (cut a hole in a wall) | ✓ | in the editor | live in play |
| C12 | Decals (stickers on any surface) | ✓ | yes | 1 000 at once |

### D · Light and shadow (the owner's first eye)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| D01 | One sun with sharp-to-soft shadows | ✓ | soft by distance | contact-hardening, no shimmer |
| D02 | 32 moving lamps in one room | ✓ | 60 fps | 256 lamps |
| D03 | Lamps that cast shadows, at once | ✓ | 8 | 32+ |
| D04 | Light bounced off walls, live (GI) | ✓ desktop | moves with the lamp in < 1 s | instantly, no blotches |
| D05 | Colour bleed (red wall tints the floor) | ✓ desktop | visible | matches the film render |
| D06 | Dark corners (ambient occlusion) | ✓ | screen-space | traced, no halos |
| D07 | Area lights (a glowing panel, a window) | ~ | yes | soft shadows from the panel's shape |
| D08 | Light shining out of a surface (emissive) lights the room | ✓ desktop | yes | yes, with shadows |
| D09 | Contact shadows (thin shadow under a cup) | ✓ | yes | yes, stable while moving |
| D10 | A lamp turned off: the room goes dark at once | ✓ | < 0.5 s | same frame |
| D11 | Sunrise to night in 60 s, all live | ✓ | no pops | film-like at every minute |
| D12 | Light through a window into a dark room (god rays) | ✓ desktop | volumetric fog | matches the film render |
| D13 | Shadows of see-through things (leaves, glass tint) | ~ | cut-out shadows | coloured shadows |
| D14 | Light cookies (a lamp's patterned shade) | ✓ | yes | yes, animated |
| D15 | Blind test against the film picture (rubric "light") | ~ | 6/10 | 9/10 |

### E · Surfaces and materials
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| E01 | Standard metal/rough materials (PBR) | ✓ | matches a reference ball | matches a measured material |
| E02 | Clear coat (car paint) | ✓ | yes | two layers, flakes |
| E03 | Light under the skin (subsurface) | ✓ | screen-space | burley/traced, ears glow |
| E04 | Glass and water bending light (refraction) | ✓ | screen-space | traced, with dispersion |
| E05 | Brushed metal (anisotropy) | ✓ | yes | yes |
| E06 | Cloth sheen (velvet) | ~ | rim light | sheen layer |
| E07 | Surfaces made from recipes (no image files) | ✓ visual shaders | yes | infinite detail, no tiling seen |
| E08 | No visible repeating of a tiled texture | ~ | blend tricks | none seen on a 100 m floor |
| E09 | Parallax / depth on flat surfaces | ✓ | yes | yes, with self-shadow |
| E10 | Cel shading with ink lines | ~ | via shader | built-in, lines stable while moving |
| E11 | Several styles side by side (real, cel, pixel) | ~ | via shaders | one word per object |
| E12 | Wet, dusty, snowy layers on any material | ~ | via shader | painted live, weather-driven |
| E13 | Texture memory compressed on the phone (ASTC) | ✓ | yes | yes, with streaming |
| E14 | Mirror-like reflections | ✓ | screen-space + probes | traced, live |

### F · Camera and the finished picture
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| F01 | Clean edges (anti-aliasing) | ✓ | TAA/FXAA | no shimmer on fences, no smear |
| F02 | Upscaling (draw small, show sharp) | ✓ | FSR 2 | as sharp as native |
| F03 | Motion blur | ✗ | — | per-object, film-like |
| F04 | Depth of field (blurred background) | ✓ | yes | lens-true bokeh |
| F05 | Glow around bright lights (bloom) | ✓ | yes | physically based, no rings |
| F06 | Eye adjusting to dark and bright (exposure) | ✓ | yes | film-like timing |
| F07 | Tone mapping and colour grading | ✓ | ACES/AgX + LUT | the grade of a chosen film |
| F08 | Lens: vignette, chromatic shift, grain | ~ | via shader | built-in, subtle |
| F09 | Camera shake and smooth follow | ~ | scripted | built-in with weight |
| F10 | Phone held upright frames the scene well | ~ | by hand | automatic |
| F11 | Screenshots and video from the game | ✓ | screenshot | 60 fps video clip |
| F12 | Blind test against a film still (rubric "cinema") | ~ | 6/10 | 9/10 |

### G · Sky, air, water, weather, particles
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| G01 | Physical sky with sun and night | ✓ | yes | multi-scatter, stars sharp |
| G02 | Volumetric clouds that move | ✗ | — | fly-through, lit by the sun |
| G03 | Fog with depth and colour | ✓ | volumetric | lit by every lamp |
| G04 | Ocean with waves you can sail on | ✗ | — | FFT waves, foam, buoyancy |
| G05 | River and lake (flowing, reflecting) | ~ | by shader | flows around rocks |
| G06 | Rain and snow (falling, gathering) | ~ | particles | wet and white on the ground |
| G07 | 1 000 000 particles on the GPU | ✓ | 100 000 | 1 000 000 |
| G08 | Particles hitting the ground and walls | ✓ | yes | yes, with light |
| G09 | Fire and smoke that look real | ~ | flipbooks | simulated, lit |
| G10 | Wind moving grass and trees | ~ | by shader | one wind for everything |
| G11 | Underwater look | ~ | by shader | built-in |
| G12 | Lightning flash lights the world | ✓ | yes | with shadows |

### H · Movement and animation (the owner's second eye)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| H01 | Play a clip on a skinned character | ✓ | yes | 100 characters |
| H02 | Blend walk → run by speed | ✓ | blend space | no foot slide |
| H03 | State machine (idle, walk, jump, fall) | ✓ | yes | yes, edited visually |
| H04 | Feet stay on stairs and slopes (IK) | ~ | yes | full-body, live |
| H05 | Hand reaches a door handle (IK) | ~ | yes | with balance |
| H06 | Clip moves the body (root motion) | ✓ | yes | yes |
| H07 | Clip from one skeleton on another (retarget) | ✓ | at import | live |
| H08 | Faces (blend shapes, 52 shapes) | ✓ | yes | speech drives the mouth |
| H09 | Hit reaction: stumble and recover (physical blend) | ~ | ragdoll on/off | partial ragdoll, stays standing |
| H10 | Motion matching (pick the next move from a library) | ✗ | — | yes |
| H11 | Time slows and speeds (the owner's story) | ✓ | yes | per-object, film timing |
| H12 | Bones, keys and curves edited in the engine | ✓ | yes | on the phone |
| H13 | Tweens and easing on any value | ✓ | yes | yes |
| H14 | Secondary motion (hair, tails, cloth jiggle) | ~ | spring bones | automatic |
| H15 | Blind test: "does it move like a person" (rubric "motion") | ~ | 6/10 | 9/10 |

### I · Physics
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| I01 | A tower of 20 boxes stands still | ✓ | stands | 100 boxes |
| I02 | 2 000 bodies falling into a pile | ✓ | 60 fps | 10 000 |
| I03 | A fast bullet never passes through a wall (CCD) | ✓ | yes | yes |
| I04 | Joints: hinge door, chain, rope | ✓ | yes | 100-link chain, no stretch |
| I05 | A car with springs and wheels | ✓ | yes | drives well |
| I06 | Character walks, jumps, climbs stairs, slides | ✓ | yes | feels good (owner's mark) |
| I07 | Ragdoll | ✓ | yes | blends with animation (H09) |
| I08 | Cloth (a flag, a cape on a character) | ~ | soft body | collides with the body, 60 fps |
| I09 | Breaking things (a wall into pieces) | ✗ | — | live fracture |
| I10 | Grass and gravel that scatter and stay (the owner's story) | ✗ | — | 100 000 pieces, persistent |
| I11 | Same input → same result every run (determinism) | ✗ | — | across devices |
| I12 | Things float in water (buoyancy) | ~ | scripted | built-in |
| I13 | Ray and shape queries (what did I hit) | ✓ | yes | 10 000 per frame |
| I14 | Triggers and contacts as events | ✓ | yes | yes |
| I15 | Fluids (pour water) | ✗ | — | live |

### J · Sound
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| J01 | 3D sound: louder near, panned left/right | ✓ | yes | head-related (HRTF) |
| J02 | 64 sounds at once | ✓ | yes | 256 |
| J03 | Delay from tap to sound | ✓ | < 50 ms | < 20 ms |
| J04 | Echo of the room (reverb zones) | ✓ | by zone | from the room's shape |
| J05 | Sound muffled behind walls (occlusion) | ✗ | — | traced |
| J06 | Doppler (passing car) | ✓ | yes | yes |
| J07 | Mixer with groups and effects | ✓ | yes | yes, live in the editor |
| J08 | Music that changes with the action | ~ | scripted | layered, on the beat |
| J09 | Streaming long music without stutter | ✓ | yes | yes |
| J10 | Sound made from recipes (no files) | ~ | generator node | full synth |
| J11 | Voice chat (Bar3D needs it) | ~ | via WebRTC | built-in, 3D |
| J12 | Safari's "tap to start sound" handled | ✓ | yes | unseen |

### K · The language (scripting)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| K01 | Speed: 1 million loop steps | ✓ | < 50 ms | < 5 ms |
| K02 | Change a script while playing, keep the state (hot reload) | ~ | reload | keeps state |
| K03 | Errors in plain words with the line | ✓ | yes | says how to fix it |
| K04 | Step through with breakpoints | ✓ | yes | on the phone |
| K05 | Types caught before running | ✓ | optional | always, no slowdown |
| K06 | Events / signals between objects | ✓ | yes | yes |
| K07 | Timers and waiting (coroutines) | ✓ | yes | yes |
| K08 | A beginner writes "a tree beside the river" | ✗ | — | plain words → working script |
| K09 | One bad script can't crash the game | ~ | logs | sandboxed, game keeps running |
| K10 | Fast native code when needed | ✓ (C#, C++) | yes | same language, compiled |
| K11 | Autocomplete and docs while typing | ✓ | yes | on the phone |
| K12 | 10 000 lines of script start in < 1 s | ✓ | yes | < 0.1 s |

### L · The editor
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| L01 | Place, move, turn, scale with handles | ✓ | yes | by touch, one finger |
| L02 | Undo and redo everything | ✓ | yes | unlimited, across sessions |
| L03 | Property panel for any object | ✓ | yes | yes |
| L04 | Play inside the editor, and edit while playing | ✓ | play | edit live (owner wants it) |
| L05 | Scene tree (what's in the scene) | ✓ | yes | yes |
| L06 | Make a model in the editor (points, faces, extrude) | ~ | basic shapes | modelling kit |
| L07 | Paint land and scatter plants | ~ | plugin | built-in, on the phone |
| L08 | Timeline for keys and cut scenes | ✓ | yes | film sequencer |
| L09 | Works on a phone, fully | ~ (Android) | runs | made for touch |
| L10 | Prefabs (reuse one thing, change all copies) | ✓ | yes | with overrides |
| L11 | Search everything | ✓ | yes | by meaning |
| L12 | Snap, grid, align | ✓ | yes | smart snapping |
| L13 | Many people editing one world at once | ✗ | — | live, like a shared doc |
| L14 | Built-in help: the right tool at the right time | ~ | docs | the assistant (NORTH) |

### M · Bringing things in (assets)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| M01 | glTF model with materials and bones | ✓ | yes | yes, perfect |
| M02 | FBX and Blender files | ✓ | yes | yes |
| M03 | Textures squeezed for the phone on import | ✓ | yes | automatic per device |
| M04 | Re-import keeps your changes | ✓ | yes | yes |
| M05 | Fonts, including emoji | ✓ | yes | yes |
| M06 | A shared library with credits and licences | ~ (asset library) | yes | checked automatically |
| M07 | Scanned models (photogrammetry, splats) | ~ | meshes | Gaussian splats live |
| M08 | Assets stay text (diff, merge in git) | ✓ (.tscn) | yes | everything, even models |
| M09 | Missing-file errors are clear | ✓ | yes | offers a fix |
| M10 | AI helps make an asset, the creator decides (NORTH) | ✗ | — | yes |

### N · Screens and menus (UI)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| N01 | Layout that fits every screen (anchors, boxes) | ✓ | yes | yes |
| N02 | Sharp text at any size | ✓ | yes | yes |
| N03 | Right-to-left and Asian text | ✓ | yes | yes |
| N04 | Rich text (bold, colour, icons in text) | ✓ | yes | yes |
| N05 | Themes and styles | ✓ | yes | yes |
| N06 | Panels that glide and rearrange (NORTH) | ~ | tweens | built-in, 60 fps |
| N07 | A UI in the 3D world (a screen on a wall) | ✓ | yes | yes, touchable |
| N08 | Safe area on a phone (the notch) | ✓ | yes | yes |
| N09 | Screen reader works | ✓ (4.5) | yes | yes |
| N10 | Text size and contrast settings | ~ | by hand | built-in |
| N11 | 1 000 list items scroll smoothly | ✓ | yes | yes |
| N12 | Health bars, inventories, dialogue boxes ready-made | ✗ | — | kits |

### O · Input
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| O01 | Touch: tap, drag, pinch, two thumbs | ✓ | yes | yes |
| O02 | On-screen joystick | ~ | plugin | built-in, feels good |
| O03 | Game controller on the phone | ✓ | yes | yes |
| O04 | Keyboard and mouse | ✓ | yes | yes |
| O05 | Tilt and gyro aiming | ~ | yes | smoothed |
| O06 | Actions you can rebind | ✓ | yes | in game, saved |
| O07 | Vibration | ✓ | yes | patterned |
| O08 | Same game, any input, no extra code | ✓ | yes | yes |

### P · Worlds, land and life
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| P01 | Land from a recipe (hills, valleys) | ~ | plugin | erosion, rivers |
| P02 | Land you can dig (holes, caves) | ✗ | — | live |
| P03 | 1 000 000 plants placed by rules | ~ | multimesh | by ecology |
| P04 | Characters find their way (navmesh) | ✓ | yes | rebuilt live |
| P05 | 200 characters walking without bumping | ✓ | avoidance | crowds |
| P06 | Behaviour (patrol, chase, flee) | ~ | scripted | behaviour trees built in |
| P07 | Day, night and seasons | ~ | scripted | one word |
| P08 | A whole city made from rules | ✗ | — | blocks, roads, lights |
| P09 | World split into lands owned by creators (NORTH) | ✗ | — | yes |
| P10 | Doors to other worlds (portals, links) | ~ | scene change | seamless |

### Q · Game machinery
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| Q01 | Save and load the whole game | ~ | by hand | one word, versioned |
| Q02 | Change scene with a fade | ✓ | yes | streamed, no wait |
| Q03 | Settings menu (sound, picture, controls) | ~ | by hand | ready-made |
| Q04 | Pause | ✓ | yes | yes |
| Q05 | Dialogue and story trees | ✗ | plugin | built-in |
| Q06 | Quests and objectives | ✗ | — | kit |
| Q07 | Inventory and items | ✗ | — | kit |
| Q08 | Achievements and stats | ✗ | — | kit |
| Q09 | Many languages (translation) | ✓ | yes | yes |
| Q10 | Accounts and earned credits (Bar3D) | ✗ | — | built-in, safe |

### R · Many players
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| R01 | Two phones see each other move | ✓ | yes | < 100 ms |
| R02 | 50 players in one place | ~ | yes | 200 |
| R03 | Objects kept in step (replication) | ✓ | yes | only what changed |
| R04 | Smooth on a bad connection (prediction) | ~ | by hand | built-in |
| R05 | Fights fair over the network (rollback) | ✗ | — | yes |
| R06 | WebSocket and WebRTC from the browser | ✓ | yes | yes |
| R07 | A world that lives on a server (NORTH 5) | ~ | headless server | many worlds, one universe |
| R08 | Join by link, no install | ~ | yes | at the friend's spot |
| R09 | Safety: block, report, ages apart (CLAUDE.md) | ✗ | — | built-in |
| R10 | 10 000 online across worlds (the story) | ✗ | — | yes |

### S · Film and video
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| S01 | Cut scenes with cameras and keys | ✓ | yes | sequencer with shots |
| S02 | Render a film to a video file | ✓ (Movie Maker) | yes | yes |
| S03 | Film-quality offline render (rays) | ✗ | — | path traced |
| S04 | Same scene for game and film | ✓ | yes | yes |
| S05 | Edit video (cuts, music, titles) | ✗ | — | built-in |
| S06 | A story script → an animated scene (NORTH) | ✗ | — | yes |
| S07 | Record gameplay as a film (replay with new cameras) | ✗ | — | yes |
| S08 | Hide the UI for a clean clip | ✓ | yes | one tap |

### T · Reliability
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| T01 | 1 hour of play without a crash | ✓ | yes | 24 h |
| T02 | The engine's own tests run on every change | ✓ | yes | with pictures |
| T03 | Pictures compared to known-good ones (no surprise changes) | ✓ | yes | yes |
| T04 | Bad files and bad scripts never crash it (fuzzing) | ~ | yes | always |
| T05 | Clear crash report | ✓ | yes | sent with the scene |
| T06 | Old projects still open after an upgrade | ~ | migration | always |
| T07 | Builds the same twice (reproducible) | ~ | yes | yes |
| T08 | Open source licence the owner can ship under | ✓ (MIT) | yes | the owner owns it |

### U · Shipping
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| U01 | Web | ✓ (WebGL 2) | yes | WebGPU |
| U02 | iPhone app | ✓ | yes | yes |
| U03 | Android | ✓ | yes | yes |
| U04 | Windows, Mac, Linux | ✓ | yes | yes |
| U05 | Consoles | ~ (third party) | — | yes |
| U06 | VR / headset (the story: "step inside") | ✓ (OpenXR) | yes | yes |
| U07 | One click from editor to a public link | ~ | export | one tap |
| U08 | Updates without the player reinstalling | ✓ web | yes | yes |

### V · Accessibility and safety
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| V01 | Colour-blind modes | ~ | by hand | built-in |
| V02 | Subtitles | ~ | by hand | built-in, styled |
| V03 | Reduce motion, no flashing | ~ | by hand | built-in |
| V04 | One-handed play | ~ | by hand | built-in |
| V05 | Age gates and content rules (13+, 18+ apart) | ✗ | — | built-in |

### W · Learning (time to a first game)
| ID | Test | G | Bar 3 | Bar 4 |
|---|---|---|---|---|
| W01 | A beginner makes a room with a lamp | ✓ | < 30 min | < 5 min |
| W02 | A beginner makes a jump-and-run level | ✓ | < 1 day | < 1 hour |
| W03 | Every word documented with an example | ✓ | yes | yes, live in the doc |
| W04 | Ready-made sample projects | ✓ | yes | one per genre |
| W05 | Help in plain words when stuck | ~ (community) | yes | the assistant answers in the engine |

*(The count: A 12, B 14, C 12, D 15, E 14, F 12, G 12, H 15, I 15, J 12, K 12, L 14, M 10, N 12, O 8, P 10,
Q 10, R 10, S 8, T 8, U 8, V 5, W 5 = 253 cards. Section 6 step 7 grows it as games show new needs.)*

## 4. How a card is run on any engine

Every card has the same five parts once it is written out in full (step 4): **set** (the scene, from a shared
description and shared models), **do** (the actions, as a script or a person's steps), **measure** (the
number or the yes/no, and the tool that reads it), **bars** (marks 2 to 5), and **proof** (a saved number, a
picture or a short video).

**Measured today** (K01, K12, I01, I02, I03, I04, I13): Loop3D's side is `tools/yardstick.cpp`
(`loop yardstick <id | all>`), Godot's is `tests/yardstick/godot/bench.gd` (the same scenes and counts, run
headless). `python3 tools/yardstick.py measure <godot binary>` runs both, three times each, Godot with its own
physics and with Jolt, and keeps the middle run in `tests/yardstick/measured.json`. `python3 tools/yardstick.py
score` writes `docs/YARDSTICK_SCORES.md`; `check` (in GitHub's Check) refuses a card without a mark or a measured
card marked level with Godot when Godot measured better. Godot itself is downloaded for the run (free, a test tool;
its checksum checked against the release's SHA512-SUMS.txt) and is not kept in the repo.

Two cards were changed by running them, because both engines failed the first version: I01 is now towers of 2 to
20 side by side (the tallest that stands), I04 chains of 5 to 100 links (the longest within 10 % of its length).

## 5. Weights (the owner's eye, NORTH 3)

Light (D, F, G) ×3 · movement (H, I) ×3 · the first three seconds and smoothness (A, B) ×3 · the editor and
learning (L, W) ×2 · the rest ×1. A domain with a mark of 0 anywhere is flagged, however good the rest is
("missing features are not forgiven").

## 6. The order to fill it in (one tiny goal at a time)

1. **Frame it** *(this page, done 2026-11-29).*
2. **Score Loop3D** *(done 2026-11-29: every card, `tests/yardstick/loop3d.json`; 7 measured on both engines).*
3. **Check the Godot column** by running Godot 4 (free; a test tool, allowed) on the same cards, web and
   desktop, and correct every ✓ ~ ✗ that was wrong.
4. **Write the cards out in full** (set, do, measure, bars, proof) for the cards that can be run by a machine
   (most of A, B, C, I, K, T), and make `loop yardstick` run them and write the table.
5. **Show it on the phone** *(done 2026-11-29: a page in claude.ai with the scores, made from
   `tests/yardstick/scores.json`).* Next: on the Loop3D Workshop dashboard when it is built.
6. **The upgrade list** *(done 2026-11-29: `docs/YARDSTICK_SCORES.md`, sorted by weight × gap; cards never tried
   are listed apart, to measure first).* Next: each becomes a work order in `docs/WORK_ORDERS.md` with its cost,
   and the owner picks the order.
7. **Grow it:** every game built on Loop3D adds the cards it found missing (like `engine/gaps.json`).
