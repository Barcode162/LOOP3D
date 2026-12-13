code:     HRX
title:    A real human from real data: CC0 MakeHuman body with photo skin, live subsurface skin, its rig and real sword animations
hand:     lead
size:     L
branch:   claude/dreamy-keller-kdzrx1
status:   working
touch:    tools/human, library/bodies/real_human, projects/human, engine/geometry/gltf.h, engine/geometry/gltf.cpp, engine/anim/rig.h, engine/anim/rig.cpp, engine/script/words_shapes.cpp, tests/rig_test.cpp, docs/REAL_HUMAN.md, engine/gpu/shaders/scene.wgsl.h, engine/gpu/shaders/common.wgsl.h, engine/gpu/renderer_scene.cpp, engine/gpu/renderer_internal.h, engine/render/scene.h, engine/render/pathtracer.cpp, engine/render/bsdf.h, engine/render/bsdf.cpp, engine/anim/clip.h, engine/anim/clip.cpp, engine/script/words_anim.cpp, engine/render/materials.cpp, engine/render/pattern.cpp, engine/script/words_materials.cpp, engine/script/scene_api.h, engine/script/scene_api.cpp, engine/script/play.cpp, engine/script/words_game.cpp
pictures: no
expected: 600
started:  2026-12-13T01:43Z
updated:  2026-12-13T02:55Z
note:     engine reads glTF skins, bones and moves (act, moves, attach to a bone); the body built (MakeHuman CC0 + Mindfront skin, 14 moves incl. CMU mocap); now the skin: the model's normal picture was never drawn (live or film), adding it. Also touches SB's scene_api/play/words_game (SB's branch claude/keen-turing-1386ob has nothing ahead of main, no clash in flight) and has H5B's skin-light hunks applied identically.
