code:     H5B
title:    A real human: a new face with real bone structure, the skin (part 5 step 2), hair and clothes
hand:     lead
size:     S
branch:   claude/dazzling-albattani-bm1s3p
status:   working
touch:    library/bodies/human_body.loop, library/surfaces/skin.loop, library/surfaces/hair.loop, engine/anim/face.cpp, engine/anim/face.h, engine/anim/hair.h, engine/anim/hair.cpp, engine/script/words_people.cpp, engine/gpu/shaders/scene.wgsl.h, engine/render/pathtracer.cpp, engine/render/bsdf.cpp, engine/render/bsdf.h, engine/render/materials.cpp, projects/samples/the_person.loop, tests/face_test.cpp, tests/shape_test.cpp, tests/hair_test.cpp, engine/anim/body.h, engine/geometry/refine.h, engine/geometry/refine.cpp, engine/render/scene.h, engine/script/words_materials.cpp, engine/gpu/renderer_scene.cpp, engine/gpu/renderer_internal.h, engine/gpu/shaders/common.wgsl.h, tests/body_test.cpp, work/HANDOFF-H5B.md, engine/anim/measure.h, engine/anim/measure.cpp, engine/script/human_kit.h, tests/proportion_test.cpp, projects/samples/measuring_wall.loop, docs/HUMAN.md, library/skeletons/human.loop, engine/anim/body.cpp (after H5A, done and inside this branch), projects/samples/the_skull.loop, projects/samples/the_family.loop
depends:  H5A
pictures: yes
expected: 540
started:  2026-12-06T00:44Z
updated:  2026-12-06T08:14Z
note:     goal 4 the body from measurements done on claude/dazzling-albattani-bm1s3p (ca7d992): person(age, sex, height, build), figure scales each bone from growth tables, skin bent onto them, walker legs match, female shape and child faces, the_family.loop; girl 8, child 2, woman measured within 0.01 of real; 369 tests green; live pictures not re-run. For the deployer: docs/LANGUAGE.md (held by SB) wants a line for person's age, sex, build (the word's own help says it). Next: ten people. LOG: 2026-12-06 Go (goal 4): the body from measurements, person(age, sex, height, build) proportioned as real people (ca7d992)
