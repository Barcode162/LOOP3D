# Handover: H5B, a real human (new face, skin, hair, clothes), paused to move to another account (2026-12-06)

For the next chat that takes H5B. Read `docs/NORTH.md`, then this file, then `python3 tools/claims.py --remote`.
The work so far is on the branch **`claude/friendly-rubin-hj0ev8`** (it also holds H5A, the skin's map, which is
done but not yet deployed). Nothing of H5B is on `main` or published yet. Delete this file when H5B ships.

## To pick this up in a new chat
1. Don't make a new claim: H5B is this job. The work is now on **`claude/eloquent-noether-h36v3o`** (second chat,
   2026-12-06; it holds everything from `claude/friendly-rubin-hj0ev8` and H5A). Start your branch from it (fetch
   it by name), write your branch on the `branch:` line of `work/claims/H5B.md`, check in with
   `python3 tools/claims.py beat H5B working "picked up in a new chat: <what you are on>"`, push that claim to
   `main` at once.
2. Run the quick checks from CLAUDE.md before each push. Views to judge (both made by `loop render` from a scene
   in a folder inside the repo, so the library is found; `out/` is ignored by git, a good place):
   - the face: three scenes, a person at the origin with `facing: 0` (front), `-0.6` (three-quarter), `-1.5708`
     (profile), `blinks: no`; camera at `vec(0, 1.645, -0.62)` looking at `vec(0, 1.64, 0)`, `lens: 55 mm,
     f_stop: 16` (without f_stop a close-up is blurred), 360x400, `quality: "draft"`; three lamps. Don't use
     `facing: 3.14` (see Known).
   - the body: camera at `vec(0, 0.95, -4.1)` looking at `vec(0, 0.9, 0)`, 50 mm, 300x560, facing 0 / -0.7 / 3.0.
   - a quick clay preview of the head's sculpt alone (3 s, no build): the second chat's script reproduced the
     flesh field of `body.cpp` in numpy (round cones, squash, smooth-min in order, mirrored, the boxes) and
     sphere-traced it; rewrite it if needed, it paid for itself many times.
3. No Emscripten in that container: `git clone https://github.com/emscripten-core/emsdk` into the scratchpad,
   `./emsdk install 6.0.13 && ./emsdk activate 6.0.13`, source its `emsdk_env.sh`, then `tools/build_site.sh`
   (works through the proxy). The Check workflow runs on `main` only and can't be started from here.

## The user's word (2026-12-06)
"Part 2 skin go ahead and also make sure we aren't keeping the character with that face let's get a really
good quality shape bone structure and everything with proper hair and clothes." So: part 5 step 2 (the skin)
plus a new face with real bone structure, proper hair and proper clothes. Then: "save and make it ready for
another full Claude account so that it can take over and keep working from there."

## Where it stands (end of the second chat, 2026-12-06)
- **Face: working, second pass done.** The sides are one mass (no more sausages), the lower face tapers
  (half-widths measured within 3 mm of an adult's from the mouth to the brow: 1.58 m 6.2 cm, 1.60 6.7,
  1.62 7.0, 1.64 7.3, 1.66 7.5), temple, socket rim and the side before the ear filled, brow 2 mm forward, lips a
  little wider (their corners at x 2.4 cm: at 2.5 or 2.6 the cage casts the two corners 0.4 mm apart and the
  twin test fails; bigger lip pieces part the lips and show the teeth). Brows: 300 fine hairs in six rows;
  lashes 72 over, 34 under, thin, jittered (`face.cpp`). Left: lips the skin's colour (a face map of tints:
  lips, cheeks, under the eyes, is owed, the skin recipe has no regions), the eyes still a little proud of the
  face, the `ears` slider, the head-on look still a little long and wide at the cheekbones.
- **The field's seams: fixed at the cause** (`body.cpp`, `widenBoxes`, test `a_squashed_piece_blends_without_a_seam`):
  a piece is looked at as far as the widest blend after it reaches. A piece's own blend is still cut at its
  size (counting its squash fattened the thumb's web until its cage folded); the thumb's blend is 1 cm for
  that reason (at 8 mm it folds again: fragile, a better hand cage would end it).
- **Skin:** as the first chat left it.
- **Hair:** as the first chat left it. Seen: a hard line where the cap ends at the forehead, the clumps spiky on
  top; the hairline needs to fade.
- **Clothes (part 7): first steps done.** `drape` (`cage.h`) with a layer's `ease`: cloth spans hollows instead
  of following the skin (test `cloth_drapes_over_a_hollow_within_its_ease`); shirt 6 mm, ease 1.4 cm; trousers
  5 mm, ease 1.6 cm, cover from 0.7 m (a hole at the seat closed), legs to 5.5 cm. Shoes are a layer with its
  own `flesh` (upper, sole with an edge, heel block, toe box) and `covers` (what it hides); a layer with flesh
  now hides its covers' skin (it didn't, and the skin halved). Left: folds, a collar and a waistband, the
  sole's own colour (one material a layer), the shoulders' skin bending square as the arms come down (it shows
  through the shirt: a skinning fix, corrective shapes or better weights at the shoulder).

## Checks (end of the second chat, on `claude/eloquent-noether-h36v3o`)
- Quick checks green: 365 tests, 0 failed; 70 editor source checks; 38 recorder checks.
- Web player builds. Live picture check: 15 of 16 match (people 0.3%, materials 1.6 mean, bar 0.4%); the glade
  3.6%, as before this job (light-shaft noise). References not refreshed (held by H5A's claim, done).

## Known, not fixed
- **A person placed with `facing` exactly pi (toward +z) keeps their head turned 75 degrees aside** until they
  walk: `Animator::update` (`engine/anim/anim.cpp`, held by SB's claim) lerps `headDir_` from -z toward the
  facing, and from exactly opposite the lerp never turns. Fix: turn it by angle round the up axis. Tell SB or
  the deployer.
- A person costs ~104,000 triangles; a lighter level for crowds is owed (docs/HUMAN.md part 1).
- About 526 skin triangles with a corner under 15 degrees (the limit is ~717).
- `engine/script/scene_api.cpp` gets two lines (`skin_light`) though SB's claim holds that file.

## Files this job touches
See `touch:` in `work/claims/H5B.md`, plus H5A's (done) `engine/anim/body.cpp`, `engine/anim/cage.cpp`, `engine/anim/cage.h` (drape),
`tests/unwrap_test.cpp`, `docs/HUMAN.md` (parts 4, 5, 6, 7 notes updated), and the two lines in
`engine/script/scene_api.cpp`.

## Next, in order
1. Show the user the face, hair, skin and clothes on the phone once the deployer has shipped it.
2. Clothes: folds (where cloth bunches: elbows, waist, knees; from the drape's own compression, or a fold
   recipe), a collar and waistband, the sole's colour; the shoulder's bend.
3. The hairline fading into the skin; a face map of tints (lips, cheeks); the `ears` slider; a lighter person.
