# Handover: H5B, a real human (new face, skin, hair, clothes), paused to move to another account (2026-12-06)

For the next chat that takes H5B. Read `docs/NORTH.md`, then this file, then `python3 tools/claims.py --remote`.
The work so far is on the branch **`claude/friendly-rubin-hj0ev8`** (it also holds H5A, the skin's map, which is
done but not yet deployed). Nothing of H5B is on `main` or published yet. Delete this file when H5B ships.

## To pick this up in a new chat
1. Don't make a new claim: H5B is this job. Start your branch from `claude/friendly-rubin-hj0ev8` (fetch it by
   name), write your branch on the `branch:` line of `work/claims/H5B.md`, check in with
   `python3 tools/claims.py beat H5B working "picked up in a new chat: <what you are on>"`, and push that claim
   to `main` at once.
2. Run the quick checks from CLAUDE.md before each push. A face render to judge the head:
   three views of a person under three lamps (front, three-quarter, profile) with `loop render` from a scene in
   a folder inside the repo (so the library is found), `quality: "draft"`, 360x400, camera about 0.62 m from
   the face at height 1.645, 55 mm lens.

## The user's word (2026-12-06)
"Part 2 skin go ahead and also make sure we aren't keeping the character with that face let's get a really
good quality shape bone structure and everything with proper hair and clothes." So: part 5 step 2 (the skin)
plus a new face with real bone structure, proper hair and proper clothes. Then: "save and make it ready for
another full Claude account so that it can take over and keep working from there."

## Where it stands
- **Face: working.** The head's sculpt rebuilt as anatomy (`library/bodies/human_body.loop`, head and neck
  section); the skin refined onto it where it has detail (`engine/geometry/refine.h`, new; used in
  `engine/anim/body.cpp` after the cage is smoothed, above the neck); ears as their own mesh made from a field
  (`makeEars`, `engine/anim/face.cpp`); upper lid over the iris (`kLidEdge`); the cage's mouth row moved to the
  lips' crease (`kMouthRow = -35`, `engine/anim/cage.cpp`). Not finished; from the last three-view render
  (2026-12-06): the sides of the face are too puffy (the soft cheek and masseter masses stand out past the jaw
  line), the lips are small and simple, the eyes sit a little wide and shallow, the brows are heavy cards, the
  ears read flat. A sculpt pass on those pieces of `human_body.loop` is the first thing to do.
- **Skin (part 5 steps 2 to 4): first version done.** `library/surfaces/skin.loop` (blotches, speckle, pores on
  the unwrap) is every person's skin. `skin_light: 1` on a surface lights it as skin: two GGX lobes (0.75x and
  1.3x roughness, the broad one 15%) and per-colour wrapped diffuse (light under the skin) in the live shader
  (`engine/gpu/shaders/scene.wgsl.h`, `surfLight`; the flag rides in `coat.z`) and the film (`bsdf.cpp`,
  `pathtracer.cpp`). Not yet looked at on the phone's live renderer up close.
- **Hair (part 6): working.** `engine/anim/hair.h`: the hair layer's `groom: {...}` grows ~2000 ribbon clumps
  over the scalp, combed back, layered, facing turned 40 degrees each way across the width for a band of shine.
  They go with the head bone and follow the shape sliders (per clump, `morphTo` in `body.cpp`). Left: sway, a
  hair shine of its own, maybe a parting and more styles as recipes.
- **Clothes (part 7): not started.** Seen: the tee pinches into a tear at the front of each armpit as the arms
  come down; the shoes are blobs; the clothes are boxy. This is the next big piece the user asked for.

## Checks (2026-12-06, on this branch)
- Quick checks green: 363 tests, 0 failed; 70 editor source checks; 38 recorder checks.
- New tests `tests/hair_test.cpp`: refinement on a sphere (points on the surface, mirror twins, no thin
  triangles; a triangle touching a kept point stays whole), hair over the scalp, skin light never gains energy.
- Web player builds. Live picture check: showcase_materials differs 1.2% (its skin ball is now lit as skin:
  expected, a new reference is needed); showcase_glade 3.6% (differed the same way before this job, light-shaft
  noise: H5A saw it too); the people showcase only 0.3%. Look at the remaining scenes' lines when you rerun it.
  `tests/pictures/` is held by H5A's claim (done): refresh the references when this ships.

## Known, not fixed
- The `ears` shape slider does nothing now (the old ear flaps it moved are gone; the ears are their own mesh).
- A person costs ~104,000 triangles (skin ~35,700, hair clumps ~28,000): heavy for a crowd on the phone. A
  lighter level for far people is owed (docs/HUMAN.md, part 1 already says a crowd needs one).
- About 530 skin triangles with a corner under 15 degrees (the test's limit is ~717).
- `engine/script/scene_api.cpp` gets two lines (`skin_light`) though SB's claim holds that file; tell the
  deployer.

## Files this job touches
See `touch:` in `work/claims/H5B.md`, plus H5A's (done) `engine/anim/body.cpp`, `engine/anim/cage.cpp`,
`tests/unwrap_test.cpp`, `docs/HUMAN.md` (parts 4, 5, 6, 7 notes updated), and the two lines in
`engine/script/scene_api.cpp`.

## Next, in order
1. Show the user the face, hair and skin on the phone (publish to the recording page or gh-pages only once the
   deployer has shipped it; until then, pictures from `loop render`).
2. Part 7, the clothes: a fitted tee without the armpit pinch, trousers with a waistband and folds, real shoes.
3. The `ears` slider back on the new ears; a lighter level of the person for crowds.
