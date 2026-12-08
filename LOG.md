- 2026-12-08 "Push it" (the owner, after a tiny task-room sample built to compare the two vaults): new project **Task Room** at `projects/task_room/`: a small candlelit room with three tasks (light the candle on the table, find the key on the bookshelf, open the chest) in one 151-line `.loop` file — warm live light with no baking, a 30 Hz flicker that drives both the fireplace and the candle, physical sky under a dusk sun in lux, a `when "use"` step machine with `walk_controls`, chest-lid clip and a cinema still as a target. A Roblox twin lives outside the repo at `G:/TaskRoomRBX`. Sample claim: TRA (10 min). Deployed.
- 2026-12-05 WL1: one Land underneath (engine/geometry/land.h): WorldMap is a Land, HeightMap holds one. The land's shape now comes from the steady state of stream power, damped, coarse to fine (129 to 1025), Priority-Flood then steepest descent, peak height by one rescale of the uplift; droplet erosion, thermal erosion and the old time-stepped carving retire. The same bytes with 1, 3 and 8 threads (tests/land_test.cpp pins seed 1 at 129 cells). Cook native: 257 0.2 s, 513 0.6 s, 1025 2.9 s (2.0 s on 8 threads). The glade and the woods pictures were re-taken: the land where rivers don't cut is now the hill noise itself. In the woods, Mira's head now touches the top of the frame (the hill under the camera is 0.6 m below hers). deployed
- 2026-12-05 The owner handed over the reins for WG3, WL1 and WG2. WG3: reversed-Z with an infinite far plane (hills 0.5 m apart at 4 km now get 100+ depth steps, none before: far hills stop flickering); the visibility pass split into a solid draw with no discard (the iPhone's tiler can skip hidden pixels) and a cut-out draw for leaves and cut-out pictures; kinds (cluster, land, grass, scatter, impostor) in the top 3 bits of the visibility ID (engine/gpu/visibility_id.h). All 16 pictures match. NOT yet timed on the phone: the split's gain on The Woods shows only in the published player (recording page). Also touches engine/core/math.cpp (the frustum keeps no far plane), outside the claim's list. deployed
- 2026-12-05 WG2: tools/land_bytes.sh cooks five lands (129 to 1025 cells) natively and in WebAssembly, each with 1 and 8 threads: all 20 the same to the byte. 1025: native 2.5 s (1.8 s on 8 threads), WebAssembly 3.5 s (2.4 s). deployed
- 2026-12-05 The owner: go on WG1, the phone lab, then pasted the first run (iPhone, in the Claude app, full run with the 10-minute curve). Lab built (site/lab/, web/lab/, docs/LAB.md); run kept in perf/lab/. It says: triangles cost a straight 2.0 ms a million with no tile jump near 0.9 M (0.9 M alone is about the whole See-and-draw 2 ms); pulling from a storage buffer costs 3-20% more; solid leaves cost about 13x clump outlines for the same area; ASTC works and samples about 2x faster than RGBA8; 150 MB survived; today's cook is 0.34 / 1.6 / 7.1 s at 257 / 513 / 1025 and four workers run about 2x not 4x; the heat curve rose 6% and stayed flat; no subgroups. Discard was too light to show (lab now has a thicker level). NOT yet measured in Safari itself. deployed
- 2026-12-05 The terrain masterplan (TERRAIN), the owner: "study world generation and the maths; five of you make one MASTERPLAN for the whole terrain side" (Skyrim and Witcher land, extreme tools, pro materials, every choice checked for 1%). A research brief (work/TERRAIN-BRIEF.md), the lead's draft and maths review, four agents (geologist, tools, phone rendering, art and ecology) each beat it, then reviewed the merge (53 fixes): docs/TERRAIN.md, 15 decisions, six streams WG/WL/WD/WM/WA/WT, about 3.2 ms and 136 MB on the phone (est.). The owner chose the valley floor first. Next: WG1, the phone lab, in a new chat. Deployed.
- 2026-12-05 "Resume part 2 and 4 and the rest", then "Ship it" (the owner): HUMAN, A real human, parts 1 to 4 deployed: our own base body (a cage of rings smoothed onto the sculpt), twist bones, the face (eyes, lids that blink each person in their own time, lashes, brows, teeth, gums, tongue, lips that seal), nine shape sliders as morphs (`shape: {weight: 0.8, nose: -0.6}` on a person; the sample "The person" shows three bodies). The Woods' reference remade on the merged tree (the lighting upgrade's new bounce, left to this job). Parts 5-9 (skin, hair, clothes, moves, balance) left for new jobs. 344 tests, 16 pictures.
- 2026-12-04 "Upgrade the system in charge of details and lighting; study how it's broken from start to frame on screen; it takes a million years to load; get a scene testable; don't commit or push" (the owner): studied with a new timer (`tools/load_check.js`, the engine's own load steps) and fixed at the causes: pipelines made when first needed instead of ~30 up front; a change of setting no longer rebuilds every pipeline; the library's files fetched all at once (the Loft: 167 in a chain); surfaces baked on every core; and the bounced light moved off the main thread onto the graphics chip (the world in blocks, probes relit by rays each frame, `renderer_bounce.cpp`), lit on the first frame and following a lamp that moves or goes out within a few frames. The Dark Room: scene started 11.7 s after opening, now 1.1 s; its bounce whole after about a minute, now at once; it gains a light switch (Use, E) to test the live light. The Loft's first frame 16.0 s, now 2.8 s. The Detail slider: 10 to 11 s a step, now 1.3 to 4 s (pipelines kept by what they were made with). `render.lightCacheMs` retired. Eight picture references renewed; the Woods' left to the HUMAN job, which holds it. Then "you can commit, let me try it": the player replaced. Deployed.
- 2026-12-04 "Add a links area on the GitHub so I can access them all from there" (the owner): a Links table at the top of the README (the GitHub front page): Loop3D for PC and how to install it, the player, the phone editor, the recording page, the live bar, Publish the player, the checks, and the plans. The repo's About website can't be set from Claude (settings writes refused): the owner can add it. Deployed.
- 2026-12-04 The owner, with pictures of the first editor: "I want this to be what we have again; find it or make it better", then "forget the phone editor for now; the PC version only". Found: the first editor (2026-11-05), replaced by the phone-first rebuild on 2026-11-06. **The PC version** is back as `desk.html` on today's engine (every engine call it made still exists): menus, toolbar, Project and Outliner, Viewport and Script, Inspector and Look, Console, Timeline, Profiler and Content, the status bar, Project Settings (220 of 250 settings working; it said 60). A computer opening the editor gets it; `?layout=` chooses. Its own preferences (`desk_prefs.js`) are kept apart. The editor check gains it (19 checks). APP2, step 2 of 8 in `docs/DESKTOP.md`. Deployed.
- 2026-12-04 "I want to open Looped on my desktop as a real full engine like Unity" (the owner; Electron was fine): Loop3D opens in its own window from an icon on the desktop (APP1, step 1 of 5 in `docs/DESKTOP.md`). Chosen over Electron: the same engine installed as an app (free, no "unknown developer" warning, updates itself when published). The editor's web app card (`web/app/app.webmanifest`, opens the editor in its own window, black like it), icons from the loop mark (`tools/app_icons.py`), an Install button in the top bar when Chrome or Edge can install it, a test of the card and icons; Chromium reports no installability errors. Deployed (d7856ca).
- 2026-12-03 "I worked on a moving light that looked good in motion, so let's upgrade everything; go ahead and make the game fully" (the owner, the reins): the foundation plan turned into an upgrade in place (keep and raise the moving lamp light; never a second engine), and Swordbound is being built in full on it.
- 2026-12-03 "completely restart, the lighting is wrong; a full revamp with new foundations" (the owner): the plan for the new foundation, `docs/FOUNDATION.md`: why (the live picture 17 from film on average, The Woods 6 fps; the cause: tricks stacked on a frame never built around one model of light), what is different (one light model, film as the ruler, layer by layer, the phone's time planned first, one shared shape of the world, server-ready), the light against the best that exists, the order, what carries over; goal 1 proposed. START and PLAN point to it. Also: the Swordbound plan pack saved in the private SwordBound repo (branch claude/new-session-07j0uz).
- 2026-11-27 "keep going" (step 3 of the Budget plan): Detail recipes. The slider now has a table for each kind of scene: interior (a night room like the Loft: far lamps grouped and lamp shadows given up first, shapes kept whole), open (daylight like the Glade: far shapes simpler and the sun's shadow shorter first, reaching 150 m at step 10) and balanced. `render.style` names a scene's kind (editor: Detail recipe); empty works it out from its lamps and sun. Checked in the browser: the Loft takes the room recipe, the Glade the outdoor one, and changing scene switches it. Commit dfd8962.
- 2026-11-27 "resume detail slider" (step 2 of the Budget plan): one Detail slider, 1 to 10, in the menu (MENU → Detail): each step a row of `engine/render/detail_steps.cpp` setting sharpness, lowest resolution, shader detail, lamp shadows, sun shadow map and reach, mirror, screen reflections, creases, bounced light and shape detail together; 1-6 draw at Phone, 7-10 at High (5 and 7 are Phone and High as they were); low steps keep the picture sharp and give up costly light. A new lowest settings layer (`detail`) holds them, so a project or scene setting still wins. Shipped with the Budget page. Commit 83ff43f.
- 2026-11-26 "a full budget that's super easy: what's available, what's being used, what's free" (the reins): the Budget page (MENU → Budget): what the device has, then every line of a frame as used of what's there with its free part (graphics chip and processor time, sharpness, triangles, lamp work, surfaces shaded, draw calls, graphics and engine memory), each marked measured, counted or estimated, over in red; "Find what costs the most" switches each part off for a moment at a held sharpness and times the graphics chip without it. One sheet for the page and `loop budget` (engine/render/budget_sheet.*, 3 tests). Found on the way: Skyrest (the island game) is Three.js and WebGL in the Sandbox repo, not Loop3D; the Loft is over on light (34 of 24), the Glade on triangles (3.86 M of 0.6 M).
- 2026-11-24 publishing: the last publish left the old loader on gh-pages beside the new engine (files copied with their old times, git took two changed files of the same size for unchanged); the live page stopped at "ASM_CONSTS[code] is not a function" until fixed by a second publish. tools/publish_pages.sh now does it, with fresh times, and checks every file on the branch against the build.
- 2026-11-24 "light bounces so darks get lit by the original light", with a pale corner in the Dark Room: a moving lamp no longer cancels the bounced-light bake (only probes near it relit, each half metre); a surface reads the probes on its own side (DDGI's weight, from a step in front), not the dark ones behind a wall. The Dark Room's shadowed wall 0.6% to 6% of its lit part (film 24%); the 16 picture tests against film 16.7 to 14.6. Commit 48b5975.
- 2026-11-24 "live lights first, no baking for now, for the entire engine": the rule written into CLAUDE.md (the engine's rules) and PIPELINE.md (lightmaps: not used); the light cache stays (worked out while playing, redone on change); LAB1's round 3 (a bake) answered no. Commit 68d9d3a.
- 2026-11-24 "the Dark Room's light a bit more true to sun colour" (5500 K): the bulb and its glowing ball from 2700 K (a household bulb, orange) to 5500 K (the midday sun); the picture test's reference renewed. Commit f7bcb62.
- 2026-11-24 "why can't I see this film quality in my engine" + "a black scene where I drag in lights and see the shadows follow" (do everything): the picture was the film renderer; on the phone soft panels never cast shadows and a lamp that kept moving never did either (its map was marked not ready every frame). Now the phone's two shadow maps go to the lamps giving the most light, panels too; each edge is as soft as the lamp is wide (percentage-closer soft shadows); a moving lamp keeps its shadow; the editor moves a lamp's light while its marker is dragged. New: `dark_stage` (library script), the Dark Room (samples, and a picture test). Surface Box against film 3.1 to 2.5. Released N8 (claimed 2026-11-18, no work). Commit 5c86c08.
- 2026-11-23 "scripts available for any project, drag and drop from the library: camera, controls, everything a scene needs" (full authority): a new library kind, `script` (library/scripts/): `orbit_camera`, `walk_controls`, `tap_to_move`, `scene_starter`; a new word `walk_player(to)` with `player_walking()` (the player walks there, the stick takes over); the editor's library is shelves, Scripts first, and an entry can be held and dragged onto the view to land where it is let go (tools/editor_check.js checks it on phone and computer); the card check now refuses an unknown kind (the moon said "skie"). 300 tests. Commit 074a628.
- 2026-11-19 "where the lights are the pixels flicker on and off" (the Loft's stair and shelf strips, phone screenshots): a strip's glow was a flat sheet, seen edge-on or through the 3 mm gap under a tread it was thinner than a pixel and came and went in dashes. `strip` now glows from a bar 8 mm deep tucked into its channel, its brightness shared over width + depth so its downward light still matches its lamps (film test within 4%). Seen at the phone's stair view: the dashes are gone, the shelf strips are one steady line. Tried and dropped: stronger brightness taming in the frame blend (no gain, a little darker). Pictures: 12 of 15 the same; fog, glade and bar differ by run-to-run timing (no strips in them). Commit 9772eea. Published: the public player from Check run 220 (gh-pages 0b801d9, Tidehollow kept), checked live; the recording page version 34 (on the light-bake branch).
- 2026-11-19 "the lights flicker, the mirror crackles on the stairs and cabinets, the brick is vertical" (the Loft): specular anti-aliasing in shade() (a glint widens where the facing turns within a pixel, so bumped brick no longer sparkles frame to frame); the mirror drawn without frame blending's shift (it is never blended, so it crackled; the glass's change between still frames halved); `brick` laid along x, flat on every wall (bar too). Pictures: bar and surface_box updated. Commit c578163. Published: the public player from Check run 217 (gh-pages b0d0c02, Tidehollow kept), checked live; the recording page version 33, built on the light-bake branch (31f2eb9, LAB1) with these fixes so its bake stays.
- 2026-11-18 "push everything for me to try it": GitHub's Check had been red since wave 1 (the editor didn't list the two new settings, `render.mirrorSmallest` and `render.lampError`; `tools/check_settings.js` is in Check but not in the quick checks I ran): both added to web/editor/settings_schema.js, docs/SETTINGS.md made again from it. Then published: the public player from Check's own build (gh-pages 0a6e5ec, Tidehollow's page kept), checked live (the Loft, 2,041 things, the moon); the recording page made again for 48c6166 (version 31; its check passed 25 of 25 on a quiet machine, where twice before the cabin's timing had been split by this machine's slow graphics).
- 2026-11-18 "check out my assets" (the restoration bundle): looked at all 400: 167 .glb are the bar's own models, 48 recipes are today's library entries copied, 57 are simpler versions of them, 128 are new drafts made by Codex (CC0; all pass `loop library check`; pictured, they are rough: the walking cat is still, the duvet a slab, surfaces flat colours, the skyline already exists as city_night). The Motion Atlas player is three.js and cannon.js, outside engines, so it stays off main. The bundle is kept whole on branch `restore/assets`. From its gaps, built here to the library's bar: neighbor_building (brick, lit windows, a fire escape), water_tower, moon (library 170), placed beyond the glass: the building across the street to the right, two water towers on its roof, the moon over the far towers. Still open: rain on the glass, the ten surfaces, the cat walking.
- 2026-11-18 (after wave 3): the live picture tests showed `render.lampError` at 0.02 leaving sharp dark rectangles on the bar's ceiling and floor and in showcase_hall (a group standing in near its lamps changes the light suddenly at a cell's edge): its default is now 0, the old rule exactly; the Loft's lamp work goes back to about 34 of 24. The ReSTIR-style lamp picking stays the next engine job.
- 2026-11-18 (wave 3 of 3, the bedroom, the work corner, the bathroom, the entry and the building, LOFT_ASSETS sections 1, 4 to 7, 13): 37 new library entries (duvet, pillow, bedside_table, chest_of_drawers, wardrobe (a wardrobe wall when wide), laundry_basket, alarm_clock, book_glasses, slippers, desk, office_chair, monitor, keyboard (with its mouse), desk_lamp, pen_pot, headphones, bathroom_pod, sliding_door, shower_screen, toilet, basin, mirror_cabinet, shower_head, towel_rail (with towels), bath_mat, toiletries, coat_stand, shoe_rack, entry_bench, umbrella_stand, key_dish, chimney_breast, roof_light, curtain_track, splashback, extractor_hood, cat (sitting or lying); library 167), placed: the bathroom in the back corner under the deck, the entry by the door, the bed made up with a table each side, drawers and a wardrobe wall, a desk at the deck's edge, curtains drawn back from the glass, the chimney breast over the fire (the cove now in two runs round it), the cat on the window seat. The opening view moved out of the new bathroom to just in front of it. Budget: 1,981 things, draw calls 247 of 400, lamp work 32 of 24. Not yet: section 11 (the skyline in layers, the building next door, water towers, the moon, rain), section 12 (eleven surfaces), the cat walking (needs its skeleton and clips). 298 tests.
- 2026-11-18 (wave 2 of 3, the living room, the shelves, plants and lights, LOFT_ASSETS sections 2, 8, 9, 10): 40 new library entries (lounge_chair, footstool, pouffe, side_table, tv_unit, tv, rug_flat, sheepskin, floor_cushion, throw_blanket, record_player, records, speaker, ladder_shelf, round_mirror, wall_art (our own paintings, a new one each seed), candle_tray, book_stack, magazines, picture_frame, vase (six shapes), sculpture (three), candles, storage_box, basket, wall_clock, plant_pot, guitar_stand, fiddle_leaf_fig, monstera, olive_tree, snake_plant, pothos, hanging_basket; lights table_lamp, wall_light, globe_pendants, string_lights, neon_sign ("stay a while"), picture_light; library 130), placed: a reading corner by the shelves, the media wall on the brick by the fire, every shelf filled, art up the stair, globes in the stairwell, the bed wall upstairs. Engine: the light grid takes `render.lampError` (0.02, lightcuts' rule: a nearer group stands in when what it could get wrong is a sliver of the light there), shared by the renderer and `loop budget`, with its test. Budget: 1,706 things, draw calls 203 of 400, lamp work 30 of 24 (25 before today): in one room every lamp reaches nearly every pixel, so grouping can't cure it; the cure is picking a few lamps per pixel by importance (ReSTIR-style), the next engine job. 298 tests.
- 2026-11-18 "get the rest of the hundreds of things on the Loft" (wave 1 of 3, the kitchen and dining, LOFT_ASSETS section 3): 28 new library entries (fridge, oven, hob, sink_tap, kettle, coffee_machine, toaster, knife_block, chopping_board, utensil_pot, pan, pot, plates, bowl, mug, wine_glass, tumbler, cutlery, jar, bottle, fruit_bowl, bread, herb_pots, wine_rack, vase_flowers, tea_towel, dish_rack, bin; library 90), placed: the run cooked on (pan on the hob, a towel on the oven, jars, the kettle, coffee), the island set out (bread, flowers, fruit, wine), the table laid for two, a wine rack by it. Causes mended: (1) `sphere`, `ring`, `cone` and `capsule` take `sides` (an apple was 9,000 triangles); (2) the glass's mirror drew one call per shape (434 of the frame's 444, over the 400): it now leaves out what it would show under `render.mirrorSmallest` pixels (6) seen from the mirrored eye, shared by the renderer and `loop budget` (`mirrorSkips`), with its test: 149 draw calls. Lamp work still 25 of 24 (the lamp grid, known). 297 tests.
- 2026-11-18 "go" (LOFT8 with M60, goal 8: the room in the glass): the glass wall now mirrors the room on the phone. The live renderer picks the largest flat pane in view (under 5 cm thick, over 1 m^2, panes on one plane counted as one), draws the room again from the eye mirrored in it at a quarter of the pixels, only inside the pane's rectangle on screen, with the frame's own lamps, shadows and light cache, and the glass adds that picture times its own reflection (a new step "mirror"; setting `render.mirrorPane`, on; `?mirror=0` in the player). `loop budget` counts the mirror's drawing (the rules are shared: `flatPane`, `largestPane`, `mirrorIn`, `screenRect` in engine/render/frame_cost.h), with its test. Loft score 19.1 with it against 19.3 without (closer to film). Budget: lamp work 23 to 25 (Phone budget 24; the mirror's own share is 2): over by 1, the cause is the lamp grid's extra lamps (23 where 10 matter), the next engine job. Found: a step may read at most 16 pictures, and the light step already read 16, so the mirror's picture sits in a group of its own that only the glass reads. 297 tests; picture tests 14 of 15 the same, showcase_glade flips between two pictures from run to run with the same code (its known flakiness; checked twice each way).
- 2026-11-18 "optimize how I start a session; save tokens; keep the meaning": `docs/START.md`, one 5 KB page in place of reading PLAN and LOG (about 90 KB): the start in four steps, the work template, where we are (the deployer keeps it fresh), the words and what they mean here, and where to look for each kind of goal; `/start` (a skill) runs it; CLAUDE.md step 1 and the deployer point at it.
- 2026-11-18 "the assets are in; build the whole thing" (the reins): the Loft built and furnished in one go. Goals 5 to 7: the bones (joists, a beam on two columns, four brick bays, skirting, a duct, a radiator, the door), pools of warm light (a cove on the brick, three pendants over the island, a track of spots on the sofa), the city beyond the glass. Furnished from the library: kitchen run and island with stools under the deck, dining for six, the sofa facing the glass on a wool rug with cushions, a coffee table with a laptop left on, the armchair, the arc lamp, the fireplace in the brick, shelves with books and a fern lit by a strip under each board, a window seat, the bed upstairs with a low pendant, a bookshelf, ferns. From the asset pack (fluff/asset-pack-v1): bookshelf, fireplace, copper, linen, pine, slate (its bar stool and the island game's plans left on that branch). New library entries: rug_wool, cushion, book_row, potted_fern, laptop_open (library 62). Causes found and mended: (1) film: light reaching the eye straight through glass was clamped as a bounce, and past dispersive glass the clamp cut green paths hardest, so the city turned purple (clamp only after a rough bounce; test); (2) film: glows picked by power alone sent nearly every pick to the city's windows, starving the room's strips (the shelves stayed dark, the room grainy): picked by power over squared distance from the camera (test); (3) web: library surfaces never loaded in the player (it looked for a library folder the site doesn't have): the page now fetches the surfaces a scene names into /scene/library/surfaces (slate stopped the Loft; oak and plaster had been falling back to the built-ins); (4) `cove` and `step_strips` take `piece`; `city_night` takes `visibility` and its panel light is off in the Loft (a panel can't be unseen yet; a far lamp gives the cool light instead). Fits the Phone budget (39 lamps, lamp work 23 of 24; 10 would do if each pixel added only the lamps that matter). 296 tests; the 12 live picture tests: 4 changed, each because the phone now draws the library's real surface (showcase_hall's marble, materials, light, physics), their references renewed. Open: the live renderer's lamp grid adds about twice the lamps a pixel needs; the pillows on the bed don't show; cushions read as stepped layers; a bare number in `turn` is radians.
- 2026-11-18 "go" (LOFT4, goal 4: the stair lights itself): the bare bulb gone; a strip under each of the 16 treads (`step_strips`, 250 lm a metre) and one under the handrail (150 lm a metre); the first try was over the phone's lamp budget (81 lamps, lamp work 28 of 24), so `step_strips` takes `piece` (0.5 m: two lamps a tread, not four): 39 lamps, lamp work 19, fits the Phone budget. Film and live pictures looked at: the steps glow one by one, the wall by the stair is washed warm, the room stays dark. Open: looking up under the treads from the floor you see the strips themselves (film soft, live sharp white points at this size); the glass balustrade mirrors the rail's light.
- 2026-11-18 "get the Loft ready to work on": the ten Loft furniture drafts brought onto main from their work/L-* branches (all pass `loop library check`; pictures not yet looked at; the library holds 51); `loop check <folder>` crashed (a folder read as a file reported a huge size): files are now read in chunks (`engine/core/file.cpp`), with its test; PLAN's Loft section says what is ready and what is next (LOFT4). 294 tests.
- 2026-11-18 "merge the last jobs": shipped the bar's Job 2 from claude/peaceful-ptolemy-igl57r: J2A (the importer carries blockers through each thing's place and turn, names every model, writes the rig's music and fire states), J2N (the word `note`, one note played now), J2T and J2U (a tap reaches the script; the player sits; the bar answers taps on seats, lamps, the switch, the fire, tables). One overlap mended (the player's exported list keeps both `_loop_tap` and the Shape bench). 293 tests, editor source green, web player builds. Board cleared.
- 2026-11-18 "go; when you clear the stale jobs, know what they were": goal 19a (T-E3), extrude one face: `extrude face: 11, by: 0.3` under a box grows a block from that face (four-sided walls, the face keeps its name, new points and faces take the next names so a later pull can take them); the Shape bench has two tools, Points and Faces, and Faces shows an arrow on each face that looks towards you (drag it, the line is written, one undo); film and the phone draw it; the scene "Extrude a face" (an L from two extrudes). 290 tests; editor check green on phone and computer. The board cleared: ten furniture recipes for the Loft (L-armchair_leather to L-sofa_modular) were stopped half way by the usage limit on 2026-11-11, their drafts kept unchecked on their work/L-* branches; N6 (a strip as a line light) and J2D (the bar's dark floor oval) never got past claiming. J2A, J2N and J2T (the bar importer, the word note, a tap reaching the script) were finished on 2026-11-14 on the lead's branch claude/peaceful-ptolemy-igl57r but never merged: marked done for the deployer.
- 2026-11-18 "continue working": shipped the last four surfaces the usage limit had stopped (M16 marble, M35 fabric, M36 velvet, M38 leather; the library holds 41). Their pictures showed a stair-step along the shadow's edge on the test ball, mended at the cause in film: shadow rays now leave from the smooth shape the vertex normals describe, not the flat facet (Hanika's terminator lift, `terminatorPoint` in engine/render/scene_bvh.h, with its test). The vein pattern was redrawn (veins wander, swell and thin, with a faint cloud) after marble read like a map's height lines; marble tuned to match. 282 tests.
- 2026-11-18 "go, deploy agents": goal 18 (T-E2), open a box and pull a corner: a box takes hand edits as lines under it (`pull point: 3, by: vec(...)`), its 8 points named by T-E1's editable mesh; the Studio's Shape bench shows them as thumb-sized dots, a drag reshapes live, letting go writes the line (one undo step), a reload keeps it; film and the phone draw the pulled shape; the scene "Pull a corner". Built by a builder agent; 287 tests, editor check green. Open: only boxes open (past 96 points refused), dots can overlap seen face-on, undo rebuilds from the text.
- 2026-11-18 "work as you see fit, use agents": shipped the 8 finished surfaces and `library picture --before` (M9 M10 M13 M19 M20 M21 M28 M31 MREV); they had broken 25 checks (a surface's example needs the test ball; a test assumed no library oak), mended at the cause: one way to place an entry (`libraryPlaceSource`) for the check, the count and the test. T-E1, the editable mesh: faces of any sides, split edge, split face, join points, remove face (10,000 random moves stay whole), Catmull-Clark with creases (a cube once: 26 points, 24 faces), a text form read back the same. 281 tests.
- 2026-11-18: Before and after of every material: library picture --before: MREV: loop library picture --before draws the flat built-in material of the same name on the same test rig (deployed)
- 2026-11-18: Surface: steel: steel surface: satin stainless, brushed detail, check passes, 4 pictures (deployed)
- 2026-11-18: Surface: brass: brass: satin brass with fingerprints, tarnish in hollows, 22-line surface (deployed)
- 2026-11-18: Surface: plaster: plaster surface made: matt off-white, faint trowel marks, wear and dirt sparing; pictures in /tmp/M21 (deployed)
- 2026-11-18: Surface: concrete: library/surfaces/concrete.loop: grey cast concrete, soft mottle, pores coat, pour lifts; check passes, 4 pictures (deployed)
- 2026-11-18: Surface: brick: brick surface: running bond, 215x65 mm, joint grime coat (deployed)
- 2026-11-18: Surface: floorboards: floorboards surface made, 4 pictures in /tmp/M13; library check's triangle count can't load the surface's test_ball place (deployed)
- 2026-11-18: Surface: walnut: walnut surface made; 2 gaps: noise/pores ignore stretch; library check can't load surface entries (deployed)
- 2026-11-18: Surface: oak: oak surface: muted warm brown, arched grain, pores, rays coat, wear, dirt (deployed)
# Log

One line per request, newest first: the date, what the user asked, what was done.

- 2026-11-18 "resume; you can do it all": goal 8 (T-S3), the arm bends live on the phone: a compute pass on the graphics chip bends a skin's points into its vertex buffer and its stretch of the cluster pool whenever its bones move (the same sum as film's); its clusters drawn at full detail, their spheres and its box refit round the bones; bending counts as moving (shadows drawn fresh); frame blending leans on the fresh picture where a skin bends, so the swinging hand does not smear; `pose` while running moves only the bones (a new bendsVersion, nothing else read again). The arm scene's middle arm now swings by itself. 1 new test, 271 in all; checked in a browser.
- 2026-11-15 "don't stop, use the subscription as you see fit": goal 7 (T-S1), an arm of three bones bends with no gap in film: pulls on a mesh (up to 8 bones a point), weights worked out from the bones (seen bones pull by distance, the rest only along the surface, never across a gap), bending on every core, film bends a skin before building its tree; the words skin and pose; projects/samples/arm.loop; 8 tests (a tube bent 90 degrees keeps 0.929 of its volume, the figure helper bones must beat).
- 2026-11-15 "work with the least tokens; merge and keep going; don't stop": the Least tokens rules written into CLAUDE.md; the missing 67th bone settled as the prop (a handle on the root for what a character holds), in library/skeletons/human.loop with its tests and docs.
- 2026-11-12 "I will teach you; remember it for good": the user taught the destination, the measure, their eye and the way of working in one conversation; written as docs/NORTH.md (with their story word for word) and put at the top of CLAUDE.md as the first thing every chat reads, winning over older rules. Open: the one work template, and each domain's three levels.
- 2026-11-12 "wrap up, we take a break": the Studio's standing written into PLAN.md for the next chat (who did what; open: a 67th bone, T-S1 skin and T-E1 editable shapes not started). Also this day: the player published from fa75974 to the public page and the recording page.
- 2026-11-12 T-B1, the standard skeleton, ring 1: the words skeleton, bone and bones; library/skeletons/human.loop, 66 bones (the plan said 67; its own list adds to 66), 1.75 m at rest, every left bone with its right twin, each joint's limits as bend, side, twist from the published ranges of motion; a pose pushed past a limit is held at the nearest allowed turn; a wrong skeleton is refused by name and line. New scene projects/samples/skeleton.loop. 9 new tests, 262 in all. No picture tests run: the renderer did not change. Deployed.
- 2026-11-12 T-K5, the curve under your thumb (goal 2: the slide starts gently and lands softly): a picked key shows how it arrives as four big buttons (held, straight, smooth, free) and seven eases by name, and its value's curve drawn large from the engine's own numbers (loop_clip_curve), so what is drawn is what plays and what film renders; a free key has round handles sized for a thumb (together or each its own), starting exactly as the smooth curve it was (each key now reports its slopes); one finger slides the white line along the curve, two fingers slide and pinch the view. Checked in a browser on phone and computer sizes (7 new checks each); the check now takes a third word, phone or computer. 253 tests. Deployed.
- 2026-11-12 T-K4, the Move bench (goal 1: a box slides between two keys): Open on a picked thing shows the Studio (Shape and Bones say what is coming; Move works); a strip of time with a row for each keyed value and a diamond for each key; slide the white line, move the thing, and that is a key (the thing gets a name, its clip and key lines go in after it, written by the engine itself); pick, drag and remove keys; Play, Start, Key here, More time; stops, starts again, goes back; undo and redo without a rebuild; Done builds the world again. Checked in a browser on phone and computer sizes (tools/editor_check.js: 11 new checks each). For now a thing inside a group or made by a repeat is not opened. 253 tests, 45 editor source checks. Deployed.
- 2026-11-12 T-K3, the engine's hands for keys: loop_clips (every clip, what it is on, its moment, its keys), loop_clip_set (keys, settings, moment, playing at once, no rebuild; -1 makes a new clip), loop_clip_moment, loop_clip_curve (a value as the engine fills it in, for drawing); a clip's JSON form in engine/anim/clip.* (tested natively); checked in a real browser: scrub to half way, a changed key shows at once, a wrong change refused; the editor's browser check passes on phone and computer. 253 tests. Deployed.
- 2026-11-11 T-K2, keys in a scene: the words clip and key (engine/script/words_anim.cpp; the parser lets clip take indented lines as group does); the stage plays every clip on the one clock, first in its step (once, loop, back and forth; forwards, backwards, held); a thing's at, turn, tilt, roll, scale, visible, a lamp's at, lumens, color, kelvin, a group's at, turn, visible; a clip is a value (play, reverse, stop, .time); seekClip scrubs without the world's time moving; keys inside a group move and turn with it; a keyed thing is a wall where it comes to rest; a clip written out reads back the same. Not done, cut as its own order: a thing's colour by keys (it needs a cheap path for material numbers in the live renderer). New sample scene Keys. 252 tests. Deployed.
- 2026-11-11 T-K1, the clip: one format for everything that moves by keys (engine/anim/clip.*): channels of keys; a key arrives smooth (no overshoot, gentle at a clip's ends), straight, held, by a named ease, or with its own slopes; once, loop (the join has no jolt) and back and forth; a bone's turn as bend, side, twist (there and back to 0.01 degree over swing to 175 and twist to 179 degrees); a clip writes itself as script. The old anim::Clip is gone (nothing used it). 244 tests. Deployed.
- 2026-11-11 T0, "the 3d blender like editor: keyframes, shapes, real skeletons, brushes": the Studio's plan (docs/STUDIO.md, track T): where we stand against Blender (about a twentieth for bodies and animation), the bar in numbers (about 330 bones in three rings, right joints, the phone's budget), twelve decisions, eight stages of about 195 orders with 37 goals to see, the eight foundation cards (T-K1 to T-K5, T-B1, T-S1, T-E1), who does what. No engine code changed. Deployed.
- 2026-11-11 M7, the detail layer under two metres: a surface's fine detail (weave, pores, grit, brushing) is a small tile of its own read within 2 m, in film and on the phone alike; it tilts the facing and shifts the shine and fades out by distance; recipes with the same detail share one picture; `loop budget` counts its layers. Macro linen test scene (`surface_linen`, a thread six pixels wide: film and phone show the same weave). 235 tests, 15 of 15 pictures; deployed.
- 2026-11-11 M6, a surface's tile laid on by one rule in film and on the phone: `box` (from the two strongest of three sides, weights to the eighth power, no side reading mirrored), `top` (from above, for land), `uv` (the mesh's own unwrap); the pattern's stretched way along the thing's longest side or the named axis; the seams on round things are gone; surface_box's score 2.9 still; 15 of 15 pictures; 228 tests; deployed.
- 2026-11-11 M3d, found by the first surfaces: every pattern now takes `stretch` (plaster's trowel marks, walnut's streaks and oak's pores were coming out round; under 1 it runs across, for oak's rays); wood `grain` is now a sawn board's rings (nested arches where the board passes the rings' tops, straight close lines towards its edges) where it was a regular wave; `loop library check` places a surface's example on the test ball (every surface entry failed it) and counts no triangles for a surface. Deployed.
- 2026-11-11 MCARDS, "rework every material, with the layers": 38 cards (M11 to M48), every built-in material name that should be a surface, in three waves (the Loft's 14 first, then the house and the metals, then the outdoors); glass, water, skin, hair, plants and glowing ones stay as they are; deployed.
- 2026-11-11 M5b, a surface's name with settings: a surface by name keeps its layers when a scene gives it its own colour (its own colours tinted), roughness (its shine shifted by as much) or metal; an old `pattern:` by name gives the flat built-in, as before; a name of several words finds its library entry with underscores (`old wood`: `old_wood.loop`); deployed.
- 2026-11-11 M5, the phone reads baked pictures for surfaces: every corner carries its edge and hollow marks; each surface's colour and shape tiles go up with the model pictures; the shader works out the stack (slow change, the coat that faces, wear, dirt) as film does. Found on the phone and mended: the cluster drawing's simpler levels dropped the flat points beside a rounding, so wear spread across whole faces as bare steel; a mesh drawn in a surface now keeps where its marks change (`markBorders`). `loop budget` prints the pictures' memory. New picture test surface_box (15 of 15); `loop score` of it 2.9 (showcase_materials 28.3). 219 tests. Not yet accepted: the phone run on the recording page (the card asks for it, after M6 and M7). Deployed.
- **2026-11-11** · M8, the test ball (`library/models/test_ball.loop`: a ball on a grooved round plinth, a slab, a 10 cm cube, all in one surface) and `loop library picture <surface> [--seed n] [--far]`. Deployed. No picture tests run: the renderer did not change.
- **2026-11-11** · M4, the cook bakes a surface recipe to its pictures (engine/render/surface_bake.*): a colour tile and a shape tile with their smaller copies, roughness raised where bumps disagree far away (Toksvig); a 256 bake in about 50 ms on 4 cores. Deployed (also listed in the Surfaces part of engine/modules.json). No picture tests run: the renderer did not change.
- **2026-11-11** · MAT1, "go, 7 materials and show me the before and after": seven balls of one red from mirror to chalk (`projects/samples/roughness.loop`, its `dialled: no` the before: one shine for all), the before and after shown to the user in film. Deployed. No picture tests run: the renderer did not change.
- **2026-11-11** · M3c, the whole surface stack in the film renderer: a surface's layers now show in film. Wear goes to its own colour only on rounded edges (the cook's edge mark), dirt gathers only in creases and grooves (the hollow mark) and lies over the wear, coats cover their share, and slow change across metres comes from one shared wander picture. A new test scene, `projects/samples/surface_box.loop`: red paint worn to bare steel only on the roundings, near-black dirt only in the plinth's groove. 207 tests. The 12 live picture tests were not run: M3c changes only the film renderer's handling of materials made by `surface(...)`, gated so a scene with no surfaces takes none of the new code, and no picture-test scene uses a surface. Deployed.
- **2026-11-11** · M3b: the fifteen patterns of docs/SURFACES.md section 5 in one place (engine/render/surface_patterns.*), every one wrapping at its tile, sizes fitted to whole features (bricks 215 mm, 9 to a 2 m tile); not used yet. Weak spot to revisit when oak is judged: wood grain is a regular wave, not long arches. Deployed.

- **2026-11-11** · M3a, "rework every material in layers" (track M begins): the word `surface` (a material as a stack of layers in real sizes: base, vary, coats, wear, dirt, detail), refused by name when wrong; `material("oak")` now finds a surface made in the scene, then `library/surfaces/oak.loop`, then the built-in list. The film shows a surface's base colour flat for now. Deployed.

- **2026-11-11** · SH1, "turn my shader into something splendid, from the lowest to the highest": the live shader lights every material the film renderer's way from every light (lacquer's coat, cloth's sheen, light through leaves and shades, metal, glass); panels (windows, softboxes, strips) lit as the rectangles they are; glossy floors mirror the room, and the sky only where it is seen; the glow made film's (it was six times too strong: a veil over every picture); the sun's shadow sharp where things touch and soft far away (level 2); a new setting, Shader detail (`render.shading`: Lowest, Standard, High, Highest; Phone runs Standard, High runs High); 14 reference pictures renewed, scores in `perf/score.md`; deployed. (GitHub's Check on that push stopped before the code: its machine could not fetch Ninja from Ubuntu's mirror; run again by this line.)
- **2026-11-11** · LOFT3, "The Loft, goal 3: the upper floor and the stair": deck, stair, rail and balustrade placed in the Loft; fits the Phone budget; deployed.
- **2026-11-11** · L-window_seat, "Library: window_seat": 1620 triangles, drawers, plinth and cushion; deployed.
- **2026-11-11** · L-bed_platform, "Library: bed_platform": 1488 triangles; deployed.
- **2026-11-11** · HUB1, The hub: joshuavelasco.com as the front door, and its update card: a new front page around the user's three concept pictures (web/hub/), its update card (docs/HUB.md), a key check that only looks (hub-keys.yml: IONOS and Cloudflare both let us in), and the hidden-link upload now carries the page and checks the live pages itself (joshuavelasco.com/bar/loop3d/hub/); nothing public changed; deployed.
- **2026-11-11** · L-city_night, "Library sky: city_night": a DRAFT entry (below the rubric bar), 1920 triangles; deployed.
- **2026-11-11** · Library check fix: a sky lives in skies/ (it said skys); the site build had the same plural fault, mended; deployed.
- **2026-11-11** · A11b, "Windows live": the lit-window pattern drawn live (common, ultra, renderer_scene); new picture scene windows (14 pictures); deployed.
- **2026-11-11** · A11a, "Pattern windows in film": the film renderer draws the lit-window pattern; deployed.
- **2026-11-11** · L-step_strips, "Library light: step_strips": strips along stair steps as lamps; deployed.
- **2026-11-11** · L-cove, "Library light: cove": a hidden-edge cove light; deployed.
- **2026-11-11** · S5, "Rounded edges cost what they show": `steps:` and `sides:` on rounded shapes and cylinders; fewer triangles; deployed.
- **2026-11-11** · N3 + N3b, "Lamp shadows by asking": `shadows: no` on light and panel_light; lamps that cast none get no map and no ray; deployed.
- **2026-11-11** · N7, "What a strip costs": perf/budget.md and projects/samples/many_strips.loop; deployed.
- **2026-11-11** · E11, "The library's picture: which side, which sizes, a floor": `--case`, `view:`, pale wall; deployed.
- **2026-11-11** · N5, "Dark stays dark: a lit room beside an unlit one": Dark stays dark: unlit room is 0.0% of the lit one in film and 0.8% live (under 2%); two_rooms scene and picture added; deployed.
- **2026-11-11** · N2, "The word strip": The word strip: a glowing rectangle on a dark channel plus panel lamps that stand for it (film matches lamps within 0.2%); deployed.
- **2026-11-11** · S7, "The word group": The word group: indented lines under it are placed, turned and hidden as one (things, lamps, groups inside groups); a recipe called inside lands in it; 179 tests; deployed.
- **2026-11-11** · L-pendant_dome, "Library light: pendant_dome": pendant_dome: dome, cord, rose, dim bulb and one spot whose angle is the dome's opening; 2240 triangles; deployed.
- **2026-11-11** · L-track_spots, "Library light: track_spots": track_spots: 3248 tris, separate pools with beam<=10; library picture crops the floor; deployed.
- **2026-11-10** · F1, "Film: the view through the Loft's glass is black": light through glass that splits colours was thrown away in film (a single wavelength has one colour below zero, and light below zero is dropped), so every such pane was black; kept at zero, all wavelengths still make white (a dispersive glass ball in a white furnace: 980 957 991 of 1000). 177 tests, pictures 12 of 12. Deployed, with S1 (the word `lathe`: a list of radius and height points spun round) and E10 (`loop library picture <name> --night`: a dark room, the exposure held; lights and skies are pictured so by themselves).
- **2026-11-10** · "Go" (the Loft's first wave, loft1): **goal 2, night falls** (no sun, a near-black sky, one bare 800 lumen bulb on a cord, the exposure held at f/2, 1/50 s, ISO 1600; checked in film and live; fits the Phone budget). Deployed LOFT2.
- **2026-11-10** · N1, "A lamp that stands for a glowing thing": a lamp can stand for a glowing thing, so the phone lights with the lamp and film with the glow, never both; found by its test and mended: a glowing face lit from its back too, so a closed glowing shape gave double light in film. 174 tests; pictures 11 of 12 the same, showcase_materials renewed. Deployed.
- **2026-11-10** · The Loft's first twelve building pieces, one asset-smith each (mezzanine deck, straight stair, steel rail, glass balustrade, steel beam, column, timber joists, brick wall bay, skirting, door and frame, radiator, duct run): the library holds 20. Learnt: 15 agents building at once is too many for the machine (three were lost and restarted; `docs/CONDUCTOR.md`); rounded boxes cost 1,200 triangles each (order S5); the library's picture needs sides and sizes (order E11). Deployed.
- **2026-11-10** · "Get as many cards written up; dark outside, only real lights": the Loft is now at night by ten written decisions, and milestone 3 is cut into 38 order cards (`docs/WORK_ORDERS.md`, section 13): 13 for the engine's night light, 12 building pieces, 5 lights and the night city, 8 goals in order. A first wave of 16 can start at once. No engine code changed.
- **2026-11-10** · "Go build the foundation" (the Loft, goal 1): a bare room two floors high with one wall of glass, as a new project (`projects/loft/`), from two new library entries (`loft_shell`, `glazing_wall`; the library now holds 8). Checked in the live renderer: the room, the glass and its bars, the evening sun across the floor. Found: the film renderer shows the view through this glass black (the live picture is right); to look at.
- **2026-11-10** · "The Loft is the top priority; health-check everything; one updated plan, the normal structure": main checked (GitHub's Check green, the board empty, the quick checks and 12 of 12 pictures pass); `PLAN.md` now opens with the Loft, a map of where every plan lives, and the sandbox speed ideas' state; finished steps moved in full to `docs/DONE.md` (369 lines to 239). No engine code changed on main.
- **2026-11-10** · W9, "Haze by distance and height": distant things now fade into haze by distance and height; the film renderer and the phone use one formula; five-walls score 1.4 (2.0 without haze); 12 of 12 pictures match. Deployed.
- **2026-11-10** · M2, "The marks: edge and hollow per vertex": every vertex now carries an edge mark and a hollow mark (kept with the cooked mesh); about 200 ms for 99k triangles; a coarse rounded box cannot mark high by design, so that proof uses a finely rounded mesh. Deployed.
- **2026-11-10** · E9, "library check prints triangle counts": loop library check/list print each entry's triangles and size class; over-budget entries fail. Deployed.
- **2026-11-10** · G1, "Why the Glade's picture differs": Glade reference picture refreshed: it was stale (leaf, shadow and sharpening fixes of 2026-11-10); steady 2.70 over 3 runs, 12 of 12 pictures pass. Deployed.
- **2026-11-10** · CARDS, "Full cards for M2 to M10 and W1 to W11": docs/WORK_ORDERS.md has full cards for M2 to M10 (M3 cut into a, b, c; a surface's card form; oak and walnut) and W1 to W11 (W1 and W3 cut in two; four land decisions). Ready with nothing needed: M2, W1a, W9. Deployed (cf1a5d0).
- **2026-11-10** · M1, "The design of a surface recipe": docs/SURFACES.md fixes the word surface, the fixed stack (base, vary, coat, wear, dirt, detail), fifteen patterns in true sizes, the two marks a vertex, the nine steps of a point, the three baked pictures, the phone's cost, projection and the code seam. Deployed (7405824).
- **2026-11-10** · E7, "The rubric files and the judge's sheet": docs/rubrics/ (base, hill, loft, valley, person, move, shot, screen, each ten questions with its reference in words, and a README with the marking scale) and perf/judge.md (the sheet, empty until the first marking). Deployed (6251ce2).
- **2026-11-10** · E6, "The card's new lines": card lines tags/size/sockets/seeds are read and checked, triangle counts and size budgets live in library.cpp; NOTE: loop library check does not yet print the triangle counts, it needs a hook in tools/loop.cpp (now free, E5 is on main). Deployed.
- **2026-11-10** · E5, "A picture of one library entry": loop library picture <name> [-o out.png] [--seed n]: one entry on a neutral floor, three-quarter 35 mm, 512 square. Deployed.
- **2026-11-10** · E4, "A word's test in one line": runScene(script) test helper in tests/test.h gives back the stage, with two example tests in tests/words_test.cpp. Deployed.
- **2026-11-10** · "A lot of agents on different parts at once, and a deploy agent that ships what's done": every job
  gets its own branch and a claim on `main` (`work/claims/`, `tools/claims.py` refuses two claims on one file); the
  deployer agent merges only finished jobs, checked on the latest main, and leaves the rest working;
  `docs/PARALLEL.md` with six lanes ready to run at once. (commit 2 of 2)
- **2026-11-10** · E3 done: the world words, one file per family (`engine/script/words_*.cpp`, 14 files; shared helpers
  in `words_internal.h`); `scene_api.cpp` 1,936 to 1,027 lines. `loop words` byte-for-byte the same; tests, every
  project's scenes and the web build pass; pictures 11 of 12, the Glade's older difference the same. (commit 1 of 2)
- **2026-11-10** · "Go ahead, resume" (on Opus): E2 done. The renderer's one 3,639-line file is now a shared header
  (`renderer_internal.h`) and seven parts by job (setup, scene, draw, light, clusters, shadows, rays), the longest
  881 lines; every line of every method moved unchanged (checked line by line). Tests and the web build pass;
  pictures 11 of 12, the Glade's older difference the same (2.71). (this commit)
- **2026-11-10** · "Start this plan" and "tell me when to switch models": milestone 0 begun. E1 done: the shaders are
  11 files in `engine/gpu/shaders/` (text byte-for-byte the same; tests and web build pass; 12 picture tests: 11 match; the Glade
  differs 2.70 but does the same, exactly, on the code before this change, so it is older: its reference needs a look). `docs/MODELS.md` and a rule in `CLAUDE.md`: Claude says when to switch model tier. (this commit)
- **2026-11-10** · "Be critical … a full roadmap to that level … for smaller subagents" (with 16 reference pictures:
  lofts, landscapes, your desert hill): reviewed the engine against them (foundation 6 of 10, picture 1 to 2: the
  library has 6 things, surfaces are flat, people are mannequins, no water, no game screens). Written: the roadmap
  (five stars, ten decisions, twelve tracks, eleven milestones), work orders for small agents, the craft
  reference, mechanics that draw their own screens, the library plan (the first 400 entries), four agents. No
  engine code changed. Proposed next: Many hands, then Your Hill. (this commit)
- **2026-11-10** · "Check we're at a good stopping point": the picture pipeline's phases 1-10 are all done, but GitHub's
  Check had failed on the last four pushes: Ultra's ReSTIR GI switch (`ultra.reuse`) was missing from the editor's
  settings. Added (off, as measured); all checks and the web player build pass. (this commit)
- **2026-11-10** · Your screenshots under a tree in A Grown World (black stair-steps in the leaves, white rims on the
  branches) and "shadow in ground moving constantly": the light pass no longer cuts holes (a leaf seen edge-on could
  be cut where the visibility picture had kept it, leaving black); sharpening no longer overshoots past its
  neighbours (the white rims); the sun's shadow box follows where you look only once you turn 30 degrees, so
  looking round no longer redraws it and sweeps its edges over the ground (small turns: 0 redraws, was every
  few). The Glade and bar references a hair softer (the sharpening). (this commit)
- **2026-11-10** · Your recording of A Grown World: it runs (High walking 50-53 fps, Ultra 57), but stalled 0.6-0.8 s
  while walking, and the resolution then shrank to its floor for stalls it couldn't help: each new piece of land
  restarted the light cache's bake of the whole 8 km world. Now world() leaves the light cache off (the sky lights
  it outdoors), and showing or hiding land and trees is a move the drawing takes cheaply, not a new world to read.
  (this commit)
- **2026-11-10** · "Go on, finish until the 10 step is over": phases 8 to 10 done. ReSTIR GI on Ultra built and
  measured (no better on the cabin: left off). Phase 9: radiance cascades measured against the light cache
  (`loop research cascades`: as good as 0.5 m probes, five times the rays: the light cache stays); the film
  renderer follows light from the bulbs through glass (a glass ball focuses a bulb). Phase 10: rooms in the light
  cache (a lamp relights its own room); `world(seed)` grows an island the way nature does and streams it round you
  ("A Grown World" in the Showcase, `grown_island` in the library, `loop world`). (this commit)
- **2026-11-10** · "Make it better then go on as planned": High's shared lamp ray now a quarter of the pixels a
  frame (the bar's picture the same); the resolution learns how much each step really shrinks (sharper forests);
  "finding" the pieces timed on its own. (this commit)
- **2026-11-10** · Your recording of build 5e083b7: High is lighter. The bar on High: lighting 17-21 ms down to
  7-12, 45-52 fps (was 22-44); the Glade's far shadow 16-22 ms a redraw down to 2-3 a frame, 56 fps walking. Still
  heavy: the bar holds at the smallest drawing size (0.25), the Glade's visibility 6-8 ms. No code change.
- **2026-11-10** · "Check the new results and go": your recording ran the new build (f214f87). It showed High's
  two heaviest costs: the bar's lighting 17-21 ms and the far sun shadow 16-22 ms (the Glade) at each redraw. Now
  High's main lamps use shadow maps and the shared lamp ray is traced by half the pixels a frame (a quarter of the
  rays, the same score against cinema), and the far shadow is drawn a part a frame while the old one is shown
  (the same picture). (this commit)
- **2026-11-09** · "I haven't had 2 updates worth of work": the build label was one step behind (the site is built
  before its commit, so it named the commit before), and the engine's files kept the same names, so the app could
  keep an old copy. Now the recording page is stamped when published, its engine files are named by their contents
  (a new version is always a new file), and the meter shows the build. (this commit)
- **2026-11-09** · "Finish next" (ReSTIR): **every lamp casts shadows on High, on**: each pixel keeps its shared
  shadow answer over the frames (where its point was, averaged over up to 32), so the grain settles in about a
  second (4.9 after 80 frames; without it 3.9; one ray unkept 8.6), for the same rays a pixel as before (one lamp
  fewer traced on its own). Debug view 6 shows it. Phase 9 needs nothing new to start (the score, light cache and
  path tracer are there); phase 8's last item, ReSTIR GI on Ultra, is still open.

- **2026-11-09** · "Go phase 8" (+ your recording: the forests' visibility 10–18 ms even at the lowest resolution):
  phase 8 started. **Screen reflections** on High: glossy floors reflect the room itself (the hall's door frames on
  its marble), else the light cache's and sky's reflection. **Every lamp casts shadows** on High (ReSTIR's first
  step, two picked lamps traced a pixel): right shadows but grainy, so built and off until its picks are reused over
  frames (next). Pictures 12 of 12; all checks pass.

- **2026-11-09** · "Go ahead phase 7" (+ your recording, mostly High: the far sun shadow 11–23 ms a redraw, the Glade
  at the resolution floor 0.25): **phase 7 done**. The automatic resolution now reads the step timers: it counts only
  the work that shrinks with the drawing, ignores occasional redraws, and holds its size when shrinking can't help
  (`engine/render/resolution.h`, 3 tests). The far sun shadow's pieces 5 times coarser, like its texels. Fixed: panel
  lamps were noted without their size when first seen, so a needless re-bake of the light cache followed.

- **2026-11-09** · "I want to finish part 6 fully": **phase 6 done**. The light cache now re-bakes only the probes
  near a change: a lamp whose light really changes (a flickering flame doesn't count) or a thing that moved and
  came to rest (putting out the cabin's candle: 320 of 980 probes; `tools/cache_check.js`). The fog's soft light
  comes from the light cache (the fog scene 16.2 → 12.5). Over phase 6, from cinema 23.5 → 18.2 on average.

- **2026-11-09** · "Keep going": **ambient occlusion** (phase 6): the soft light darkens in corners, under tables
  and round feet (8 depth-picture points a pixel, smoothed by frame blending), and dims in part the lamps with no
  shadow of their own. Subtle here (the scenes are mostly lit by lamps and the sun); the cabin a little closer to
  cinema (14.2 → 13.5). Debug view 5 shows it alone. Pictures 12 of 12; all checks pass. Then finer probes outdoors, tried and not kept: probes 5 m apart (not
  13-17) took the Woods and the Glade further from cinema; correct probes under trees are darker and expose the
  real outdoor gap, the sun through the leaves (next). Kept: probes gather no fog (the live fog does that). Then **sunlit fog**: the fog glows only where the sun reaches it (8 points
  a view tested against the sun's shadow): shade and light shafts under trees, much closer to cinema (the fog
  scene 36.8 → 16.2, the Glade 33.5 → 24.9, average 20.9 → 18.5). Pictures renewed, 12 of 12.

- **2026-11-09** · "Keep going" (+ your 2x recording: courtyard 60 fps steady; the Woods 32 fps, its far sun
  shadow 54 ms a redraw): the resolution floor now counts from 1 a point; the far sun shadow is High only; sun
  shadows' detail by their own sharpness; bloom from a quarter at 2x. **The bricks**: patterns no longer fade by the
  drawn pixel or by their thinnest line; with frame blending fine detail stays (bricks, wood grain, stone now show,
  close to a full 2x drawing). Pictures renewed, 12 of 12.

- **2026-11-09** · "everything so far didn't make much a difference ... making high end graphics just to blur it":
  found it: Phone drew 1 pixel per screen point on your 3-per-point iPhone (a ninth of its pixels, stretched).
  **Phase 7's upscaling brought forward**: the picture is now 2 pixels a point, filled in by frame blending from a
  smaller drawing (16 shifted spots, sharp history, light sharpening): at the same drawing cost, clean edges and
  close to a full 2x drawing (0.91 from it; the old way 2.13). Pictures 12 of 12 (the bar renewed).

- **2026-11-09** · "Go next phase" (+ your recording: lamp shadows now 2–5 ms a redraw in the bar, which holds
  59.6 fps): phase 6 started, **the light cache**: probes of bounced light baked by the film renderer on the
  phone's CPU a few ms a frame (the bar ~30 s, the cabin a few s; the meter counts down). Closed rooms are lit by
  their walls instead of the open sky: closer to cinema 23.5 → 20.9 on average (materials 35→25, people 35→25,
  cabin 18→14); open-air scenes a little further (Glade +2): next, finer probes near you. Fixed on the way: the
  path tracer's every-lamp shadow rays (28 ms a probe in the bar → 2 ms), fireflies, and a crash when the
  editor changed the scene mid-bake. Pictures renewed (12 of 12).

- **2026-11-09** · "Ahead do phase 5" (+ your recording: lamp shadows 10–13 ms a redraw in the bar, 2 ms every
  frame in the cabin): **lamp shadows made cheap**: each lamp keeps its row (only a newcomer's is drawn), one
  lamp a frame, its map reaching only as far as its light matters (the bar's bulbs: a few metres, not 15); the
  cabin's flickering fire no longer redraws its map every frame; drawing one lamp no longer wipes the other's
  (a layer each). Walking the bar: 2 one-lamp redraws where there were 5 two-lamp ones. Pictures 12 of 12;
  `tools/shadow_check.js` checks the flicker case. **Sun shadows in steps**: a second, coarse sun shadow
  map 5 times as far beyond the near one (kept until its box moves); with the near map shrunk to 5 m it keeps the
  Woods' canopy shadow (0.89 from the reference, 1.97 without). Tried a sharper, smaller near map too: the leaves'
  shadow leaked light at 15–25 m in the coarse map, so the near map stays 25 m. **Contact shadows** built, measured (0.03% of the bar's pixels, only faint
  outlines round thin things) and dropped: not worth their cost on every pixel. Phase 5 done; next phase 6.

- **2026-11-08** · "Continue next": **lamp shadows on Phone**: the two main lamps near you cast shadows from
  shadow maps (six views round each bulb, one depth picture), drawn again only when those lamps change (walking
  the bar: 5 times). The cabin on Phone now matches High's ray-traced shadows (0.75 apart, was 8.5); the cabin's
  and bar's reference pictures renewed. Settings render.lampMaps, render.lampMapSize; picture_check takes QUALITY=.

- **2026-11-08** · "Go" (+ your recording: the whole bar loads, 59 fps, its lamps 6–10 ms): **the lamp grid**.
  The lamps in a tree of groups; each part of the room works out near lamps one by one and far groups as one lamp
  each (every lamp still lights everything). The bar: 75 lamps per surface instead of 103, same picture (1.79 of
  2.0); the test machine's light step about 15% less. The parked "near lamps + soft far light" design was tried
  and dropped (the bar's floor lost its shine). `loop budget` counts it; settings render.lightGrid, render.lampGrouping.

- **2026-11-08** · "I tested check and then go" (phase 5): your recording showed occlusion working (the Woods'
  visibility 9 → 5 ms) and the sun's shadow as the big cost (16–27 ms a redraw). **The shadow kept**: no sun, no
  redraw; its box moves in steps, so walking redraws it every few metres; moving things drawn each frame on a copy
  of the kept rest (courtyard walking: 10 redraws in 134 frames, was every frame). The step timers no longer charge
  the untimed frame before (the hall's false 17 ms). Pictures 12 of 12; new `tools/shadow_check.js`.

- **2026-11-08** · "Go ahead do occlusions": **occlusion culling** (phase 4): two passes, last frame's depth
  pyramid then this frame's, so hidden pieces aren't drawn and nothing coming into view goes missing
  (`render.occlude`, on). Pieces drawn: the Woods 38% fewer, the cabin 40%, the Glade 10%, the bar 2% (open
  room). The meter and recordings now count pieces drawn. Pictures 12 of 12; editor and recorder checks pass.

- **2026-11-08** · "Straight to phase 3": **the change tracker** (`engine/render/change_tracker.h`, 2 tests): the
  sun's shadow kept until something it is made from changes (the Glade standing still about a quarter less
  graphics work on the test machine; on the phone its shadow was 17 ms) (859a26e). **Each pixel's motion**:
  each copy's move since the last frame, read by frame blending through the visibility picture (a board moving
  at 6 m/s: 598 sharp edges with, 346 without, 244 reversed) (aa855af). Pictures 12 of 12; the editor check's
  fixed 2.5 s wait (failed one run in two) now waits for the box; the recording page updated (version 9).

- **2026-11-08** · "I did a new recording" / "Go put live for the fix": the phone (the Claude app) **has the graphics
  chip's timers**, so every step was timed on the iPhone. It also showed a fault: its chip starts a pass early and lets
  it wait, so adding each pass's own time counted bloom up to ten frames. Steps are now timed by how far each pass
  moves the frame's finish line (they add up to the frame; tests for overlap and frames in flight, b90cdb3); the
  recording page updated (version 8). The blur on your screen is the engine's own resolution (Phone 1 pixel a point,
  High dropping to 50% to keep up; Ultra is the live path tracer's look): phase 7's upscaling is its answer.

- **2026-11-08** · "Go ahead phase 2": **the frame graph.** `engine/render/frame_graph.h` (steps that say what
  they read and write, the order checked, times added up per step; tested natively, 5 tests); the renderer's
  frame rebuilt as its steps, the code moved as it was (cdcd3e1, 9fc90ff); **each step timed** by the graphics
  chip's own timers where it has them, in the meter and every recorded part, and **the iPhone's 8-buffer limit
  checked** for every pipeline (8cf3f11). Pictures 12 of 12 (the bar's test had failed one run in two since
  frame blending: photographs now from the unshifted view, references renewed); the same speed measured before
  and after; editor and recorder checks pass; the recording page updated (version 7).

- **2026-11-08** · GitHub's **Check** failed six times today on one thing outside our code: GitHub's release
  server timing out (504) on Emscripten's WebGPU port. The web build now brings its own copy
  (`tools/ports/`, the exact file, BSD-3 and MIT; checked with an empty cache and no network), Emscripten's
  cache is kept between runs, and the web build is tried up to three times. Check green again (b8d97dc).

- **2026-11-08** · "The whole bar doesn't work … skip my side, you know what to do, you have the plan" (the
  reins for phase 1): the bar's visit saved the Courtyard, then nothing, so the recording page now **says what
  went wrong** (problems, the graphics card lost, no WebGPU, page errors, a scene with no picture after 20 s
  with how far its loading got, leaving mid-load; saved at once) and loads the bar's models four at a time
  (memory peak 144-163 → 76 MB in the test browser); recordings list the graphics chip's features (its own
  timers, for phase 2). **`loop budget` counts the cluster way** (the bar 568 → 47 draw calls; 6 of 41 over
  the Phone budget). **`loop score`**: each picture test against cinema, ΔE (`perf/score.md`: average 23.4;
  closed rooms lit by the sky, rooms too bright, patterns missing on Phone, a haze outdoors). Tests: frame_cost
  (cluster way, the engine's own choice), score_test 6, recorder_test 36, recorder_check 19 and 23.

- **2026-11-08** · The first live recording from your phone (pasted, and saved by the page itself: both
  arrived; the page runs in the Claude app): 7 scenes, 3 minutes, kept in `perf/` (`live-20261108-094026-w7cs`).
  The Woods on High: 48 ms of graphics-chip time a frame, 18 fps at half resolution (Nov 5, on Phone, before
  clusters: 159 ms, 6 fps); the Glade on Phone 27 ms, 37 fps; the Courtyard and the Lantern Isle fit 60.
  Freezes at a scene's start (the Glade 7 s on Ultra, the Isle 2 s, the Woods 1.9 s). The bar played was the
  empty new room: on the recording page the whole bar now sits first in the bar's group as "The whole bar".

- **2026-11-08** · "A more direct way for you to record it while I'm playing live … as a feature for the future
  as well": **the live recorder**. The player times every scene played, in parts of 30 s, saved as each ends;
  **the recording page** (https://claude.ai/artifact/EPvB3EZadvnepQiTiTUXpT, private) is the player inside
  claude.ai, saving each visit in its database for Claude to read (`ArtifactData`, then `tools/perf_add.py`); the
  public player keeps it for **Copy my recording**. The page has the whole bar (models as text: claude.ai serves
  no .glb) and one core. Tests: `tests/recorder_test.js` (31, in the quick checks and Check),
  `tools/recorder_check.js` (the real player framed and not, and the published page itself: 20); editor 38 of
  38. Not yet known: whether Safari draws WebGPU inside a claude.ai page (09e03eb, 6e9431c).

- **2026-11-08** · "This, make it my plan and then we go over it" (your page, Loop3D Pipeline Plan: The
  Strongest Combination): it is now the plan. `PLAN.md` gets **the picture pipeline** (six foundations, ten
  phases, measure first) in the place of rebuild step 5; the whole plan, checked against the code, in
  `docs/PIPELINE.md`. Three lines corrected from the code: the live fog is height fog (fog cells are new), the
  bar's 1,894 → 443 was already won by skipping what's off-screen, and the phone was measured on 12 scenes on
  2026-11-05 (the plan had said never). Going over it with you next, one piece at a time.

- **2026-11-07** · Step 4 continued: **grass, leaves and flowers get simpler far away** (separate cards can't
  collapse edges: half of a group's cards are kept, each bigger by √2 so the same area stays covered, tested);
  at their coarsest the Glade keeps 15% of its triangles (was 68%), the Woods 18% (was 29%). Pictures (a new
  bar reference: thin outlines and bottle shelves past a pixel), editor 38 of 38.

- **2026-11-06** · "You know what you're doing go": step 4 continued. **The sun's shadow from clusters**
  (its own cull from the sun's view, detail chosen from the eye; ee3a944). **Scenes open at once**: the cook had
  made first loads slow in the browser (the Glade 4.6 → 19.5 s); now a scene is drawn the old way at once while
  one core cooks its clusters in the background, then switches over (the Glade's first frame 4.7 s, clusters 9 s
  later in the test browser); the meter says which; the cook itself faster (the Glade 5.8 → 3.5 s on one core).
  Pictures (2 new references: grass and leaf edges), editor 38 of 38 (676d727).

- **2026-11-06** · "Here's the problems I found" (your iPhone: a black screen, "storageBufferCount(9) >
  maxStorageBuffers(8)"): the new lighting pass read 9 data buffers and the iPhone allows 8 (Safari reported
  more than it honours). The eyes' exposure now rides in the frame's constants (copied on the GPU each frame),
  so every scene pass reads at most 8; the renderer no longer asks for more than the defaults, so the test
  browser has the iPhone's limit and the picture tests would catch it. Pictures 12 of 12, editor 38 of 38.

- **2026-11-06** · The rebuild, **step 4 continued**: **frame blending** (`render.taa`): the view shifts a fraction
  of a pixel each frame and every pixel is blended with its past (measured without the shifts, so a still view
  stays sharp; kept within its neighbours, so nothing smears), smoothing edges in multisampling's place; the
  **cluster drawing is on by default** (the old drawing stays where a GPU can't give it 9 storage buffers, and
  as `render.clusters` off). New picture references (smoother edges); editor 38 of 38 (7114486). Still to come
  in step 4: the sun's shadow through clusters, cooked trees kept between visits (the cook adds load time:
  about 1.6 s for the Glade on this machine), leaf cards and hard edges simplifying, `loop budget` counting the
  new way. Published (gh-pages a9e7bca) and checked live: the bar draws through clusters with no errors, on
  4 cores.

- **2026-11-06** · The rebuild, **step 4 (drawing rebuilt), first half**: drawing in clusters, Nanite's way,
  behind `render.clusters` (`?clusters=1`; off until step 4 is done): the cook's trees in one pool on the GPU,
  a GPU cull that picks each cluster's level (`render.clusterError`, pixels) in a fixed order (no flicker), one
  draw for everything into a visibility picture, each pixel lit once from its exactly rebuilt triangle. Against
  the old drawing 11 of 12 pictures within 1.4/255 (the bar 4.2: a light strip flush with a beam shows). On
  this machine's software GPU: the bar 5.1 → 1.4 s a frame, the Glade 4.6 → 1.7, the Woods 4.6 → 2.7. Next:
  frame blending (edges), shadows through clusters, then on by default (c20ce35).

- **2026-11-06** · The rebuild, **step 3 (the library and the cook)**: **the library** (`library/`, every
  project's): each entry a text recipe with its card (what, how to place it, credit, licence, from where);
  `use "lantern"` finds it; the first five come out of the projects (the isle's lantern and sailing boat, the
  Showcase's room shell, plinth and stone beam), which now use them (same pictures, the isle plays through);
  `loop library`; a test refuses an entry without a licence; the editor's Build space places them with a tap
  (editor 38 of 38); the rulebook's new rule: every goal grows the library (6745537). **The cook**: a simplifier
  that never moves a vertex, cluster trees the Nanite way (groups simplified with their edges kept: any view
  meets without cracks, tested; a sphere draws 19,064 triangles at 2 m, 80 at 200 m), each mesh cooked once by
  its fingerprint on every core; `loop cook`: the bar in 0.46 s, the Glade in 1.6 s (1f3cf84). Left for step
  4: leaf cards and hard-edged models don't simplify yet (two thirds stay at the coarsest). Published (gh-pages
  d43f5af): GitHub's Pages service timed out deploying it, so it went out again from the next commit.

- **2026-11-06** · The rebuild, **step 2 (more than one core)**: a scene's model pictures wait packed while its
  script runs, then are decoded together on every core (the bar's load was nearly all JPEG decoding: 4.2 →
  1.05 s natively); the web gets a many-core player beside the one-core one, chosen by the page (our own small
  service worker, `web/isolate.js`, makes the page isolated so cores can share memory; one reload on a first
  visit; `?cores=1` asks for one core), both with SIMD; test browser: the bar's first frame 7.1 → 4.7 s; the
  meter says how many cores work; pictures and the editor unchanged (2a2688e). Steps 0 and 1 are on the live
  player (gh-pages 4f42392, built here with the Check's own toolchain: this session can't start the publish
  workflow or fetch the Check's artifact).

- **2026-11-06** · The rebuild, **step 1 (the one clock)**: the day, the film's time and the world all step on
  the fixed clock (not the frame rate); each thing keeps where it was and where it is, and the drawing blends
  between the two steps (smooth at any screen rate) and is sent only what moved: the Glade's sending 1.71 →
  0.26 ms a frame, its CPU frame 4.1 → 2.6 ms (this machine); the walking body moves in fixed steps, the eye
  drawn between them. The things stay one list (`Stage::placed`) the drawing is made from; handles that
  survive removal wait until things can be removed. Pictures, sameness and the editor unchanged (f7b4852).

- **2026-11-06** · The rebuild, **step 0 (the safety net)**, done: **the meter** (tap the stats: each frame's
  CPU time by part (scripts, physics, people, sending, drawing), the GPU, memory, against the 16.7 ms line;
  5dafe42); **the sameness test** (a scene run twice gives the same world, bit for bit; it found that every
  script shared one stream of random numbers, so a scene changed with whatever ran before it: fixed, 79a74b0);
  **picture tests** (`tools/picture_check.js`: 12 scenes held still and compared with `tests/pictures/`; two runs
  match exactly; 71f9616). First reading on this machine's software GPU: the bar's CPU needs 4.4 ms a frame, the
  graphics chip is the slow side.

- **2026-11-06** · "Lighting, a full skeleton, physics, universal animations, performance, a library that grows
  … Nanite, water, world generation … play chess … a ragdoll as real as possible that tries to stand up and
  grabs hold … new ways to calculate": **the rebuild**, planned with you and written into `PLAN.md`: ten moves
  ahead decided first (one clock, a flat world, clusters, recipes cooked once, smart light, one skeleton, water
  in two layers, people always physical with human data, worlds calculated like nature, what things offer),
  then 14 steps from the safety net to memory; Phase A folded in.

- **2026-11-06** · "Try making a full game of your choosing to try the capabilities of our engine": **The Lantern
  Isle** (`projects/lantern_isle/`, made with `loop new`): an opening film, the island you play (light five
  lanterns before the sun goes down; each one lit wakes another voice of the music; the keeper guides you), and
  an ending film (the boat home, your time and best time). It found and fixed five engine gaps: island land
  (`terrain … island: yes`), standing on docks, bridges and stairs (`World::floorUnder`, tested), an upright
  phone keeping the lens's width (`cam.portraitWide`, tested), shared scripts in a project (`*_common`), and water
  that isn't a floor; two left open (blurry stars, overlapping lines). Every scene fits the Phone budget.
  Published (ad5db47 → gh-pages 2fc7633); played on the live site from the opening to the island.
- **2026-11-06** · "Okay yes publish so I can test": the green Check's site (447b6ce) put on `gh-pages` as one
  commit (5e13602); the live editor checked in a browser on a phone and a computer screen (34 of 34). The
  template room is public now too.
- **2026-11-06** · "I don't like that theme … black and grey … black and white with sort of glow and round,
  diagonal and sharp edges": the editor and the player restyled: black, greys and white light; round for what a
  thumb presses, diagonal cuts for tools, panels and shots, sharp for the frame, fields and grids; what's on or
  picked glows white (the 3D selection and handles too). The editor check passes on phone and computer.
- **2026-11-06** · "Better than Blender … game dev, music and movie development together … I give you the reins":
  creators' long-running complaints researched (Blender, Unity, Unreal, Godot, music and video apps, Roblox
  Studio, Dreams, Nomad Sculpt) and answered rule by rule (`docs/EDITOR.md`); the editor rebuilt phone-first:
  the world with its own camera, tap to pick, drag to move, handles to lift, turn and size, every change written
  into the scene's script line; Build, Logic, Film (shots from the view, a timeline) and Sound; undo, redo and
  200 versions kept through reloads; Play keeps changes; a work light for dark worlds. The engine learnt each
  thing's script line and picking (tested); `tests/editor_source_test.js` joins the quick checks;
  `tools/editor_check.js` passes on a phone and a computer screen. Then music: the engine's own instruments
  (6 drums, 6 with notes: oscillators, noise, filters, a plucked string, FM bells; tested for pitch), `tempo`
  and `track` in the language, a step sequencer in time with the world, and the Sound space's drum and melody
  grids that change the song live; one-off sounds no longer pile up while sound is off.
- **2026-11-06** · "1 yup" (the menu, step 1 of 5): the player's row of buttons waits behind one round menu
  button in the bottom-right corner (after 3D's J106.4); a tap shows the buttons beside it and the thumb sticks
  step aside, ✕ hides them; `story.hud` and `?ui=0` hide it too. Your next steps (own icons, hold on the phone
  and another way on a computer, the crosshair, recycling 3D's UI editor) are in `PLAN.md`.
- **2026-11-06** · "I want the floor to be transparent and darker": the template's first room is a dark space with
  a see-through grid floor: a grid whose material has opacity 0 keeps only its lines (live and film), which glow
  softly and fade at their edges and into the distance; the camera's exposure is fixed so the dark stays dark.
- **2026-11-06** · `loop new "My Game"` makes a new project from the template (`projects/my_game/`: its cover page
  named, its first room renamed `my_game_room` and titled; checked; nothing left behind on a problem). 85 tests.
- **2026-11-06** · Perfecting the template (the user's 1, 2, 3, 4): a Sound group and plainer notes (16 settings);
  the first room opens on a grid floor (1-metre squares, soft even light) through a new `grid` pattern whose lines
  stay sharp at any distance (live and film renderers).
- **2026-11-06** · Step 2 of 3, the template (kept to the minimum, the user's word): `projects/template/` is the
  folder every new project is copied from: `template.looped` (a name, its first room, 13 starting settings for the
  camera, things and you, each with its range) and `places/first_room.loop` (empty). Rooms are found in `places/`,
  else beside the cover page. A test keeps the template reading cleanly. 84 tests.
- **2026-11-06** · "Let's get a base template with the settings first", step 1 of 3: cover pages take
  `setting "name", value` lines, each checked as it's read (name, kind, safe range; the problem names its line);
  settings anywhere now refuse a number outside their safe range instead of quietly capping it (the old test of
  the capping changed to the refusal); a project's settings take effect when it opens. 83 tests.
- **2026-11-06** · Tiny goal 1 (the bar, piece 1): the bar's cover page. `projects/bar/bar.looped` names it
  ("The Bar") and its first scene (`bar_room.loop`, empty and dark); the engine reads cover pages
  (`engine/project/`, 2 tests, 82 in all); `loop check|run|play|render|budget` take a cover page; `loop project`
  prints one as JSON for the site; the site picks up projects with a cover page. Found: scene names must differ
  across projects; the other projects still use project.json.
- **2026-11-06** · "For work I want to go super slow … start with a super simple tiny goal … progress myself at the
  same time … it's about growth and progressiveness": the pace is in `CLAUDE.md` (one tiny goal at a time, its idea
  explained first, the user's go, then only that goal).
- **2026-11-06** · A fresh approach (the user guides; the skeleton before the visuals): the bar built from empty,
  one piece at a time; the engine kept whole but split in two sides, core (behind the scenes: fast, small) and
  visual (what you see: extras that cost nothing unless used); `.looped` names a project, scripts stay `.loop`;
  one constant dashboard, **Loop3D Workshop** (https://claude.ai/artifact/AQiT7gWc7teeNhNLt71T5s), fed by
  `tools/dashboard.py` from `engine/modules.json` (the map of sides), `projects/bar/pieces.json`,
  `engine/gaps.json`, git, `perf/`. The light-grid work parked on `parked/light-grid`. The 12 phone runs of
  2026-11-05 kept in `perf/`.
- **2026-11-06** · "Restructure a plan": `PLAN.md` in phases (A smooth and clean, in progress; B projects: the
  project file, the pack, the AI; C Bar3D on Loop3D; D free hosting), each with what you'll see and when it's
  done; a "Needs you" list; the open problems brought up to date.
- **2026-11-06** · Published `cb88328` (GitHub's build, pictured first): simpler distant trees.
- **2026-11-06** · "Resume go": plan step 4, third part: simpler distant trees (levels of detail; the same
  trees, thinned; the shadow pass one version simpler): The Woods 10.7 M → 3.7 M triangles, 9 of 41 scenes over
  budget. `loop budget --set name=value`, a "heaviest shapes" list and copies per level; the picture tool waits
  for the scene's first frame before `AT` (it had paused one at its black fade-in); `?lod=` on links. 80 tests.
- **2026-11-06** · Published `935db67` (GitHub's build, pictured first): skipping what can't be seen, each pixel
  lit once from 6 lamps. To compare on the phone: `?cull=0`, `?prepass=0`.
- **2026-11-06** · Plan step 4, second part: the depth pre-pass is safe (`@invariant`, holes cut in both passes)
  and automatic from 6 lamps: each pixel lit once (the bar 213 → 103 lamp work); 10 of 41 scenes over budget.
- **2026-11-06** · Plan step 4, first part: each pass draws only what its view can see (`render.cull`, on;
  `?cull=0` to compare); the same picture (0.00% of pixels differ, held at the same moment with the picture
  tool's new `AT="filmtime:10,pause:1"`), The Woods 28% less work on the test GPU; 17 of 41 scenes over the
  Phone budget (`perf/budget.md`).
- **2026-11-05** · "Didn't you have more stuff to do before optimization? And go": yes, step 2 first. Built the
  work budget (`loop budget`, `engine/render/frame_cost.*`, 4 tests, 77 in all) and measured every scene:
  `perf/budget.md` (18 of 41 over the Phone budget: forests by triangles, the bar by lamps).
- **2026-11-05** · "I have perms": Emscripten now installs here (the web player builds in 27 s); a cloud setup,
  **J Production (Loop3D)**, does it at every session start. Starting workflows from Claude is still refused by
  GitHub (the app's own permission), so publishing stays on the `gh-pages` route.
- **2026-11-05** · Published `4096756` to https://barcode162.github.io/LOOP3D/ (GitHub's own build, pictured here
  first): no live grain; the bar at its hidden link `#bar` (draws at Phone quality; High is too heavy for the
  software GPU: the next steps). GitHub refuses workflow starts from Claude, so the build went on `gh-pages` directly.
- **2026-11-05** · One of everything: the Showcase (`project/showcase`) and the bar's transfer to Loop3D (stages 1–4,
  `claude/legends-skill-creation-duhg2k`: glTF and JPEG readers, textures live, `projects/bar3d`) joined `main`;
  the hand-off notes and the engine-gaps list folded into `PLAN.md`; the bar's plan is
  `projects/bar3d/TRANSFER.md`; the knowledge base stays on its branch; "Publish the player" now works from
  GitHub. 73 tests, 43 scripts clean.
- **2026-11-05** · Plan step 1, a clean picture: no film grain in the live picture unless `render.filmGrain` is
  on (stills keep a scene's grain); the anti-banding dither no longer changes every frame; a test for it.
  GitHub's **Check** now builds the web player on every push (nothing published).
- **2026-11-05** · "Forget everything I had before, fix this nightmare of rules … FIX HELP"; yes to all four
  (one page of rules, quick checks always, the live-picture checker, WebGPU only; hosting free); Loop3D is the
  engine and the bar and everything else are projects on it. Done: this rulebook (`CLAUDE.md`), `PLAN.md`, this
  log; the old repo's rules, plan tools and session hooks switched off (`Barcode162/3D`).
- **2026-11-05** · "Rate this … /10": 4 / 10; why it's grainy and why it lags (`PLAN.md` → Known problems).
- **2026-11-03 to 05** · Loop3D built: core, geometry, path tracer, Looped Script 2, live WebGPU player,
  physics, animation, sound, editor, settings, Echoes of Ardane (see the git history).
