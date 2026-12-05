code:     HUMAN
title:    A real human: bones that bend right, skin that holds, a face, hair, moves and balance
hand:     builder
size:     S
branch:   claude/hopeful-goldberg-x913mb
status:   working
touch:    engine/anim/body.h, engine/anim/body.cpp, engine/anim/cage.h, engine/anim/cage.cpp, engine/anim/skeleton.h, engine/anim/skeleton.cpp, engine/anim/skin.h, engine/anim/skin.cpp, engine/anim/reach.h, engine/anim/reach.cpp, engine/anim/balance.h, engine/anim/balance.cpp, engine/gpu/shaders/skin.wgsl.h, engine/gpu/renderer_skin.cpp, library/bodies, library/skeletons/human.loop, projects/samples/the_person.loop, projects/showcase/showcase_human.loop, tests/body_test.cpp, tests/skin_test.cpp, tests/human_test.cpp, docs/HUMAN.md, tests/pictures/the_woods.png
pictures: no
expected: 600
started:  2026-12-04T14:26Z
updated:  2026-12-04T16:05Z
note:     2026-12-04 · HUMAN part 1: the owner asked for our own base body, nothing copied · the skin is a cage of rings (trunk, limbs, fingers, neck, head with loops round the eyes and mouth) cast onto the sculpt, smoothed and pressed; weights painted ring by ring; clothes and hair cut from the same cage with turned hems (engine/anim/cage.*) · 7f6aa76 on claude/cool-meitner-enn76a; pictures: the woods takes a new reference (Mira's new body), the rest pass; the glade already differed before this job (same 4.16 on 9f69a25) · next: part 2 (twist bones) or part 4 (the face)
