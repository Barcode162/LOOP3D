# The phone lab (WG1)

One page the owner opens on the phone (`<site>/lab/`, source `web/lab/`). It asks the graphics chip what it offers,
then times the things `docs/TERRAIN.md` bets on. *The idea it teaches: every number in a plan is a guess until the
phone times it.* Built 2026-12-05. Runs go in `perf/lab/` (`runs.md`, whole runs in `raw/`).

## How to use it (the owner)
Plug the phone in, open the page, tap **Run the quick set** (about 2 minutes) or **Run everything** (about 15
minutes, with the 10-minute heat curve). Keep the page open and the screen on (the page asks for it). When it says
Done, tap **Copy results** and paste them in the chat. A run that closes the tab (the memory test) is itself an
answer: the page says so on the next visit.

## How to keep a run (Claude)
Save the pasted text to a file and run `python3 tools/lab_add.py file.json [--name iphone15pm]`. It stores the run
whole (`perf/lab/raw/<id>.json`) and adds a line to `perf/lab/runs.md` from the run's `summary`. Runs from SwiftShader
(the test machine) only show that the page works; their numbers are not a phone's.

## What it times (all at 1280 x 720, the Phone budget's size)
| Test | What it does | Answers (TERRAIN) |
|---|---|---|
| Triangles | indexed against pulled from a storage buffer (as clusters are), 250 k to 2 M triangles at 4 px² (where does the cost jump? about 0.9 M?) and 1 to 64 px² at 500 k | 11: the visibility pass budget, the tile flush |
| Discard | a thick canopy of 12 px cards in the visibility pass: solid, sampled but never cut, and cut with `discard` | 6.5, WG3: what discard costs |
| ASTC | 4x4, 6x6, 8x8 against RGBA8 on a 1008² 8-layer array: `copyBufferToTexture`, `queue.writeTexture`, sampling (8 taps a pixel) | the impostors, surface tiles |
| Compact | 100 k and 1 M items, 30% kept: one atomic a workgroup against one a item, counts checked | 6.4: grass lists without subgroups |
| Leaves | the same covered pixels as single solid leaves (5 triangles), clump outlines (10) and cut-out cards (2 + discard) | 6.5 |
| Load | 50, 100, 150 MB of buffers and textures, written and read back: does the tab survive, is the data right (a marker in the browser says where a killed tab died); a separate button goes on in 50 MB steps to find the ceiling | 11: Safari's per-tab limit |
| Cook | today's `generateWorld` (the engine's own code, in WebAssembly) at 257², 513², 1025² (the last only in a full run) in one worker, then in four at once; checksums must match | D2, WG2: does Safari give the cook threads |
| Heat | one fixed frame (a million triangles, then the canopy) drawn as fast as the chip goes for 10 minutes, its time kept every second | 11: sustained clocks |
| What it offers | features and limits: `timestamp-query`, `shader-f16`, `float32-filterable`, ASTC, subgroups, storage buffers a stage, workgroup memory, texture sizes | 16: which features Safari really exposes |

**How a time is made:** many frames go in one submit; the page times the batch from the outside
(`onSubmittedWorkDone` minus an empty submit), five runs, the median. Where the browser has `timestamp-query` it also
reads the chip's own timers (`gpuMs`). The scenes are made on the chip (hash-placed objects, a compute-filled mesh),
so nothing big crosses from the page.

**What the stand-ins are:** The Woods and the real leaves are not loaded; the canopy is synthetic cards with a
leaf-shaped hole in a 64² texture, placed at random, about 7.5 screens deep. Good for the cost of `discard` and of
many small triangles; not a picture of a forest.

**Honest limits:** ASTC blocks are random bytes (some decode to the error colour; the speed of copies does not
depend on it, the speed of sampling may a little). The timers' resolution is the browser's (Safari may round).
A page in the background gets no frames: a run that was backgrounded says so in `notes`.

## The files
`web/lab/lab.html` the page · `lab_core.js` plain numbers (medians, where a curve jumps, the table; tested by
`tests/lab_test.js`) · `lab_gpu.js` the graphics tests · `lab_ui.js` buttons, table, heat curve, the cook workers ·
`lab_worker.js` and `lab_cook.cpp` the cook (`tests/lab_cook_test.cpp`) · `tools/build_lab.sh` builds it (needs
Emscripten; `tools/build_site.sh` calls it) · `tools/lab_add.py` keeps a run.

Check on a test machine: `NODE_PATH=/opt/node-tools/node_modules xvfb-run -a node tools/lab_check.js <dir> "small&auto=quick" out.json shot.png` (`<dir>` from `tools/build_lab.sh <dir>`; `tools/lab_bundle.py <dir> out.html` makes one single-file page for a place that serves one page)
(`?small` shrinks every test to a twentieth, `?auto=quick|all|<ids>` starts at once, `?heat=<seconds>` sets the curve).
