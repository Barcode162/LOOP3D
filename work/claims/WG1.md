code:     WG1
title:    The phone lab: one page that times the phone's graphics chip
hand:     builder
size:     S
branch:   work/WG1
status:   done
touch:    web/lab, tools/build_site.sh, tools/lab_add.py, perf/lab, tests/lab_test.js, tests/lab_cook_test.cpp, docs/LAB.md, tools/build_lab.sh, tools/lab_bundle.py, tools/lab_check.js
pictures: no
expected: 120
started:  2026-12-05T02:25Z
updated:  2026-12-05T03:22Z
finished: 2026-12-05T02:44Z
note:     LOG: 2026-12-05 The owner: go on WG1, the phone lab, then pasted the first run (iPhone, in the Claude app, full run with the 10-minute curve). Lab built (site/lab/, web/lab/, docs/LAB.md); run kept in perf/lab/. It says: triangles cost a straight 2.0 ms a million with no tile jump near 0.9 M (0.9 M alone is about the whole See-and-draw 2 ms); pulling from a storage buffer costs 3-20% more; solid leaves cost about 13x clump outlines for the same area; ASTC works and samples about 2x faster than RGBA8; 150 MB survived; today's cook is 0.34 / 1.6 / 7.1 s at 257 / 513 / 1025 and four workers run about 2x not 4x; the heat curve rose 6% and stayed flat; no subgroups. Discard was too light to show (lab now has a thicker level). NOT yet measured in Safari itself. FOR THE DEPLOYER: TERRAIN 11 and 16 can replace the guesses for triangles, 150 MB, cook time and heat with perf/lab numbers (docs/LAB.md, First phone run); publish site/lab/ so the lab can run in Safari.
