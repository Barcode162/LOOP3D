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

## First phone run (2026-12-05)
`perf/lab/raw/20261205T025220Z.json`, a row in `perf/lab/runs.md`. An iPhone on iOS 18.7, **inside the Claude app (a
WebView), not Safari itself**; the whole run, with the 10-minute curve. Times below are the chip's own timers (Safari
rounds the page's clock to about 1 ms, so the outside times are coarse; the lab now shows the chip's by default).
- **What it offers:** `timestamp-query`, `shader-f16`, `float32-filterable`, ASTC (and BC, ETC2): yes. **Subgroups: no**
  (the plan already avoids them). 44 storage buffers a stage, also in the vertex stage; 1 GB buffers; 32 KB workgroup memory.
- **Triangles:** a straight line, **about 2.0 ms a million** (0.25 M 0.74 ms, 0.9 M 1.97 ms, 2 M 4.19 ms). **No jump near
  0.9 M**: the tile flush the plan feared did not show (at 4 px² quads in a 1280 x 720 pass). Size barely matters
  (500 k triangles: 1.0 ms at 1 px², 1.14 ms at 64 px²): the count is what costs. Pulling from a storage buffer (as
  clusters are) costs 3 to 20% more than indexed (900 k: 2.28 against 1.97 ms). So **0.9 M triangles alone take about
  2 ms, the whole "See and draw" step** (TERRAIN 11); the plan's 0.4 ms for 230 k tree triangles and 0.4 ms for 215 k
  grass triangles fit (about 0.45 each).
- **Discard:** the test was too light (7.5 screens deep): solid, sampled and cut-out all came out 0.655 ms, the pass's
  own fixed cost. That does **not** show discard is free. The lab now also runs a canopy eight times as thick; run
  "What cut-out leaves cost" again for the slope.
- **ASTC:** works. ASTC 4x4 samples about twice as fast as RGBA8 (about 20 against 10 Gsamples/s, outside times). The
  buffer-to-texture copy rates (40 to 50 GB/s) are above what the memory can do, so read them as "not a bottleneck",
  not as a number. `queue.writeTexture` from the page: 2 to 3 GB/s.
- **Compact:** counts right everywhere. At 100 k items both kernels are below the timers' resolution (about 0.1 ms);
  at 1 M items the plain one-atomic-an-item kernel took 0.125 ms against 0.4 ms for the workgroup-scan one. So the
  scan kernel was not faster here (the plan's 0.12 ms grass compute stands either way). The chip's timers gave nothing
  for the scan kernel's passes.
- **Leaves:** the same covered pixels: solid leaves (346 k triangles) 0.89 ms, clump outlines (17 k) 0.067 ms,
  cut-out cards 0.069 ms. Outlines are about 13 times cheaper: keep solid leaves to the near zone (TERRAIN 6.5).
- **150 MB:** survived (50, 101, 151 MB, data read back right). The ceiling was not tried, and this is not Safari.
- **World cook** (today's `generateWorld`, in WebAssembly): **257² 0.34 s, 513² 1.6 s, 1025² 7.1 s** in one worker.
  Four workers at once take about **1.9 times** one (so about 2.1 times the work of one core across four): real
  parallel workers, not four full cores. Every worker made the same bytes (checksums equal). One cook cannot use more
  than one core here: `SharedArrayBuffer` is not there (the page is not cross-origin isolated).
- **Heat:** a 3 ms frame for 10 minutes: 2.94 to 3.13 ms (+6%, all in the first minute, flat after), one 16 ms hitch
  at 205 s. No throttling seen, but a 3 ms frame is a light load for the chip, and whether the phone was on charge is
  not known.
- **Not measured yet:** Safari itself (this needs the public page: the deployer ships `site/lab/`); discard at a real
  load; the memory ceiling; threads with `SharedArrayBuffer` (the public player's isolated page).
