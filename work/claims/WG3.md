code:     WG3
title:    Reversed-Z, the solid/cut-out split and the kinds in the visibility ID
hand:     builder
size:     S
branch:   claude/cool-ptolemy-r0ub6o
status:   done
touch:    engine/gpu, engine/core/math.h, tests/reversed_z_test.cpp, tests/visibility_id_test.cpp, tests/pictures
pictures: yes
expected: 240
started:  2026-12-05T03:26Z
updated:  2026-12-05T04:39Z
finished: 2026-12-05T04:39Z
note:     Branch claude/cool-ptolemy-r0ub6o (08b729a, 47aa4ca, 05df0bf). LOG: 2026-12-05 The owner handed over the reins for WG3, WL1 and WG2. WG3: reversed-Z with an infinite far plane (hills 0.5 m apart at 4 km now get 100+ depth steps, none before: far hills stop flickering); the visibility pass split into a solid draw with no discard (the iPhone's tiler can skip hidden pixels) and a cut-out draw for leaves and cut-out pictures; kinds (cluster, land, grass, scatter, impostor) in the top 3 bits of the visibility ID (engine/gpu/visibility_id.h). All 16 pictures match. NOT yet timed on the phone: the split's gain on The Woods shows only in the published player (recording page). Also touches engine/core/math.cpp (the frustum keeps no far plane), outside the claim's list.
