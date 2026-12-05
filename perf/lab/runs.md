# Phone lab runs

One line per run of the lab page (`web/lab`, WG1, `docs/LAB.md`). Whole runs are in `raw/`; add one with `python3 tools/lab_add.py result.json`. Runs on "SwiftShader" come from the test machine and only show the lab works.

| run | machine | ms/Mtri indexed 4px² | pulled | flush at | cut-out × | ASTC copy MB/s | RGBA8 copy MB/s | compact grouped ms | naive ms | leaves ms | outlines ms | load MB | cook 513² ms | four × | heat % |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 20261205T025220Z | iPhone (Claude app) | 1.97 | 2.28 | 2.01 |  | 0.998 |  | 4.88e+04 | 5e+04 | 0.125 | 0.125 | 0.889 | 0.0671 | 151 | 1614 | 1.87 | 6.38 |
