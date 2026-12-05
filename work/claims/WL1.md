code:     WL1
title:    The same island, now one Land underneath (droplet and thermal erosion retire)
hand:     builder
size:     S
branch:   claude/cool-ptolemy-r0ub6o
status:   done
touch:    engine/geometry/land.h, engine/geometry/land.cpp, engine/geometry/world_gen.h, engine/geometry/world_gen.cpp, engine/geometry/terrain.h, engine/geometry/terrain.cpp, engine/script/words_land.cpp, engine/render/demo_scenes.cpp, tests/land_test.cpp, tests/world_gen_test.cpp, tests/geometry_test.cpp, tools/loop.cpp
pictures: no
expected: 300
started:  2026-12-05T03:38Z
updated:  2026-12-05T04:39Z
finished: 2026-12-05T04:39Z
note:     Branch claude/cool-ptolemy-r0ub6o (788a9d9). LOG: 2026-12-05 WL1: one Land underneath (engine/geometry/land.h): WorldMap is a Land, HeightMap holds one. The land's shape now comes from the steady state of stream power, damped, coarse to fine (129 to 1025), Priority-Flood then steepest descent, peak height by one rescale of the uplift; droplet erosion, thermal erosion and the old time-stepped carving retire. The same bytes with 1, 3 and 8 threads (tests/land_test.cpp pins seed 1 at 129 cells). Cook native: 257 0.2 s, 513 0.6 s, 1025 2.9 s (2.0 s on 8 threads). The glade and the woods pictures were re-taken: the land where rivers don't cut is now the hill noise itself. In the woods, Mira's head now touches the top of the frame (the hill under the camera is 0.6 m below hers). FOR THE DEPLOYER: projects/samples/the_woods.loop could raise its camera about 0.3 m; WorldSettings.ages no longer does anything; lakes come with WL4 (the world has none for now); TERRAIN D3 can cite these times. Also touches tools/build_lab.sh (the lab's cook is now the Land) and tests/pictures (2 files).
