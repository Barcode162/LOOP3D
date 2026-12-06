code:     H5A
title:    A real human, part 5 step 1: the skin's map (an unwrap made by the cage)
hand:     lead
size:     S
branch:   work/H5A
status:   done
touch:    engine/anim/cage.cpp, engine/anim/cage.h, engine/anim/body.cpp, engine/geometry/unwrap.h, engine/geometry/unwrap.cpp, engine/geometry/edit_mesh.cpp, engine/geometry/mesh.h, engine/geometry/mesh.cpp, tests/unwrap_test.cpp, projects/samples/skin_map.loop, docs/HUMAN.md, tests/pictures, engine/geometry/edit_mesh.h, tests/human_test.cpp, projects/samples/project.json
pictures: no
expected: 240
started:  2026-12-05T23:44Z
updated:  2026-12-06T00:28Z
finished: 2026-12-06T00:28Z
note:     2026-12-06 "Part 5 skin", then "Go" (the owner): part 5 step 1, the skin's map. The cage lays the skin flat as a modeller would (engine/geometry/unwrap.h): 11 islands cut along hidden seams (down the back, inside the limbs, over the crown, under the jaw, the lips' corners), least-squares conformal then as-rigid-as-possible, the face held 30x firmer; the map smoothed with the skin (face-varying Catmull-Clark); the clothes take it; a seam's two copies share facing, pulls and shape. True size 0.97, 79% within 20% (face 84%), 0.08% folded, 39 ms. New sample The skin's map (5 cm checker skin and shirt). 2 new tests; the fold test counts a seam's copies as one point. Live pictures: 14 of 16 match; fog and glade differ the same way on the engine before this change (light-shaft noise, not this job). Branch claude/focused-gates-j54ilb.
