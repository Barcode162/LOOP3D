code:     H5B
title:    A real human: a new face with real bone structure, the skin (part 5 step 2), hair and clothes
hand:     lead
size:     S
branch:   claude/dazzling-albattani-bm1s3p
status:   working
touch:    library/bodies/human_body.loop, library/surfaces/skin.loop, library/surfaces/hair.loop, engine/anim/face.cpp, engine/anim/face.h, engine/anim/hair.h, engine/anim/hair.cpp, engine/script/words_people.cpp, engine/gpu/shaders/scene.wgsl.h, engine/render/pathtracer.cpp, engine/render/bsdf.cpp, engine/render/bsdf.h, engine/render/materials.cpp, projects/samples/the_person.loop, tests/face_test.cpp, tests/shape_test.cpp, tests/hair_test.cpp, engine/anim/body.h, engine/geometry/refine.h, engine/geometry/refine.cpp, engine/render/scene.h, engine/script/words_materials.cpp, engine/gpu/renderer_scene.cpp, engine/gpu/renderer_internal.h, engine/gpu/shaders/common.wgsl.h, tests/body_test.cpp, work/HANDOFF-H5B.md, engine/anim/measure.h, engine/anim/measure.cpp, engine/script/human_kit.h, tests/proportion_test.cpp, projects/samples/measuring_wall.loop, docs/HUMAN.md, library/skeletons/human.loop, engine/anim/body.cpp (after H5A, done and inside this branch), projects/samples/the_skull.loop
depends:  H5A
pictures: yes
expected: 540
started:  2026-12-06T00:44Z
updated:  2026-12-06T06:11Z
note:     goal 3 the skull done on claude/dazzling-albattani-bm1s3p (2febfab): our own skull (skull(at:), sample the_skull.loop, teeth), measureDepths: the face's flesh at 33 forensic landmarks, 10 of 33 right (head flesh 9-12 mm thick, nose ridge and lips 5-8 mm thick, jaw angle and back cheeks too thin); laying the face over the skull built but waits (lay: no): its face was lumpier; 368 tests green; live pictures not re-run (the deployer's). Next: the body from measurements. LOG: 2026-12-06 Go (goal 3): our own skull and the face measured over it at forensic flesh depths (2febfab)
