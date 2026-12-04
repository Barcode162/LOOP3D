# Handover: SB, Swordbound in full (paused to move to a new chat, 2026-12-03)

For the next chat that takes SB. Read `docs/NORTH.md`, then this file, then `python3 tools/claims.py --remote`.
The work so far is on **`main`**: the user asked for everything to be pushed there (2026-12-03). It is checked but
not finished, and none of it is published yet. The branch `claude/new-session-07j0uz` holds the same.
Delete this file when SB ships.

## To pick this up in a new chat
1. Don't make a new claim: SB is this job. Write your chat's branch on the `branch:` line of `work/claims/SB.md`,
   check in with `python3 tools/claims.py beat SB working "picked up in a new chat: <what you are on>"`, and push
   that to `main` at once (the board shows the newest copy).
2. Everything so far is on `main`, so start your branch from it. Run the quick checks from CLAUDE.md before each push.
3. If yours is the only chat working, tell the user so; then you may push each checked step to `main` yourself.

## The user's word (2026-12-03)
- **"Upgrade everything."** Upgrade Loop3D in place (`docs/FOUNDATION.md`); never a second engine. Keep the
  moving lamp light and raise it (the Dark Room's soft lamp shadows that follow a moving lamp; LOG 2026-11-24).
- **"Make the game fully."** Build Swordbound in full. The user has handed over the reins: build all of it in solid,
  checked steps, and report at the end. Publish each gate's playtest so the user can play it on the phone.
- **The plan pack** is in the private repo `Barcode162/SwordBound`, on `main`: the plan is
  `Swordbound_Complete_Plan.md` and the data is in `data/*.json` (20 tables). P1's goals are in plan section 26.2.
  The controls and formulas are in sections 4 and 5.

## Rules for this game (agreed with the user)
- **Original only.** The plan rebuilds another game's floors (a column of its floor table names the old floor
  each one copies, with "same routes and beats").
  Never copy that game's levels or names, even renamed. Keep the kind of play and the numbers, and design every
  floor fresh.
- **Keep the other game's name out of anything public.** When data goes into `projects/swordbound/data/`, strip
  every field and every note that names the other game. Check each table before it is copied.
- **Secrets.** The pack's secret table and the plan's secret appendix (game secrets) never go into this public repo
  or onto the site.
  They need the server, which comes in P5 or later.
- **No paid services.** The Cloudflare token (plan section 27) is the owner's step, added as a GitHub secret.
  Never ask for it in chat.

## Done so far (on `main`)
Checked: 316 engine tests, the editor and recorder checks, and the web build. Not yet seen in a browser.

**The fight, in `engine/game/`** (general: it names no game)
- `fight.*` holds:
  - fighters, and swings with a wind-up, a window and a recovery;
  - reach, arc, thrust and spin;
  - crits and blocking;
  - hits and deaths, kept until the game takes them.
- `mind.*` holds the foes' minds:
  - a foe notices you and chases where you were 0.4 s ago;
  - it strikes;
  - past its leash it goes home and heals;
  - a pack notices together.
- `hero.*` holds the hero:
  - walking, running and sprinting, and jumping;
  - a roll that can't be hit at its start, and a block;
  - the combo, with its buffer and reset;
  - the skill, lock-on and respawn;
  - `FollowCamera`, which looks over the shoulder and comes in at walls.
- **The combo's pace.** The next hit starts when the recovery ends, and no sooner than `cadence` after the last one
  began. `cadence` is 1 ÷ the class's swings a second. The class table's frames and its swings-a-second disagree,
  so the frames set the motion and the swings-a-second set the pace.

**The bodies, in `engine/anim/`**
- `moves.*` lays fighting moves over a person: the swing arcs, thrust, spin, block, flinch, roll and fall, and where
  each weapon is gripped.
- `creature.*` is a four-legged body:
  - it walks, then trots;
  - its legs use IK;
  - it sinks during a wind-up and stretches into a strike;
  - it flinches when hit and falls onto its side.
- `anim.*`: the Animator gets two switches, `faceVelocity` and `moveItself`, and its feet step the way the body goes,
  so a side-step looks like one.

**The stage**
- `engine/script/play.cpp` and `scene_api.h`:
  - `Stage::Play` holds the arena, the minds, the hero, its input, the camera, the rising numbers, the sparks, the
    hit-stop and the shake;
  - `Beast` and `Rider` are new;
  - `Stage::update` runs the fight before the bodies;
  - hits, deaths and the hero standing up become script events.

**The words, in `engine/script/words_game.cpp`**
- New words: `fighter`, `hero`, `beast`, `attach`, `strike`, `hurt`, `heal`, `revive` and `data`, plus the fields of
  fighters and beasts.
- New events:
  - `when "hit"`: `event.target`, `by`, `amount`, `crit`, `blocked`, `killed` and `at`;
  - `"death"`: `fighter` and `by`;
  - `"stand"`.
- In `engine/script/vm.cpp`, two handles to the same engine thing now count as equal, so `event.target == boar`
  works.
- `tests/game_test.cpp` has 6 tests.

**The phone player**
- `web/player.cpp`:
  - in a scene with a hero, the player steers that body from behind;
  - `loop_action(code, down)` takes the buttons: 0 attack, 1 block and 2 sprint are held; 3 roll, 4 jump,
    5 skill and 6 lock are pressed;
  - the camera swings round to a locked foe and shakes when blows land;
  - each frame it sends the bars and numbers to `window.loopHud` as JSON.
- `CMakeLists.txt` exports `_loop_action`.
- `web/index.html`:
  - the fight screen: health and stamina bars, bars over foes, rising numbers, and a "You fell" note;
  - touch buttons for Attack, Roll, Block, Skill, Jump and Lock, and the right half of the screen turns the view;
  - keys: Space jumps, F rolls, 1 is the skill, Tab locks on, Shift sprints;
  - mouse: a click takes the pointer, then the left button swings, the right blocks and the middle locks on.

## P1 published (2026-12-03, second chat)
Steps 1 to 5 of the old list are done and live (https://barcode162.github.io/LOOP3D/#yard, and the recording page):
- the library has `boar`, `training_dummy` and `longsword`; `attach` now puts a part on its body at once;
- `projects/swordbound/`: the cover page, `places/swordbound_common.loop` (data, `class_combo`, `make_hero`,
  `spawn_mob`, `respawn_later`), `places/yard.loop` (our own yard, Captain Rusk's lines through `line`), and
  `data/` made by `import_data.py <pack>/data` (a keep-list of fields, floor-1 mobs only; it refuses a note that
  names a source). Each gate adds the fields it needs there, after reading them;
- the site copies `data/` to `scenes/data/` and the page fetches each table a script names;
- a swing at a foe up to 1.2 m out of reach steps the hero in; keys run and Shift sprints (keys used to sprint);
- tests: the yard fights from its tables; attach; the step-in (319 in all).

## The quality pass (2026-12-04, third chat): the owner's list, all of it
The owner said the engine looked and felt cheap: blurry, bad controls, no Interact, ugly UI with numbers everywhere,
the round MENU disc, a flat plane with a bad grass texture, few copy-pasted trees with huge leaves, two-piece fence,
stone and boat. All fixed and live:
- **Sharp:** the automatic resolution's floor is 65% (1.3 pixels a point on the phone), sharpening 0.4.
- **Screen:** a 40 px menu icon (lines / cross) top right, a panel under it (Game/Movie, scene, quality, detail,
  sound; "For makers": trailer, budget, Performance numbers, benchmark, editor), no numbers unless Performance
  numbers is on (saved), the title shows 3.5 s then goes, the recorder is a red dot, thin bars with no figures,
  stamina only while spent.
- **Controls:** icon buttons in an arc round a big Attack (Roll, Block, Skill, Jump; Lock under the menu icon),
  a floating stick (left 45% of the screen), dragging the right side looks in walking too; quick taps reach the world.
- **Interact:** `usable(place, label, within)`; the nearest in reach shows its label on the Interact pill (E on
  keys); `when "use"` gets which place in `event`. Captain Rusk stands by the gate: Talk repeats the lessons.
- **Land:** `terrain(flat: …)` levels the yard into rolling hills; oak, birch and pine woods with a ragged edge,
  each tree its own size and leaf shade; meadow grass, flowers, ferns, boulders; `split_rail_fence` (library);
  the gate is two fluted stone columns and a lintel; `sailing_boat` rebuilt with the new `loft` word (Lantern Isle).
- **Learned:** the many-core player has 1 GB in all: each new tree shape (another kind, leaf size or detail) is
  heavy, so near trees use the forest's own leaf size and detail (they share its shapes). A shape's `rotation` is
  vec(turn, tip forward about x, roll about z). The yard costs 2.6 M triangles on Phone (the glade 3.9 M).

## Ground and roads (2026-12-04, third chat): "the ground looks mushy, no real road"
- **Ground:** three library surfaces laid from above in the world: `meadow_ground` (the land: blades in three greens,
  straw drifts, soil low down), `trodden_earth` (the yard and footpaths: grit, pebbles, damp patches), `dirt_road`.
  The old built-in `grass` pattern has nothing under 25 cm: that was the mush. Judge surfaces at `render.res` 1:
  the test browser drops to half resolution and blurs everything.
- **Roads:** `road(points, width, material, edge, even, level, verge, seed)` (engine/geometry/terrain.cpp: the line,
  levelling, the crowned top with faint ruts; words_land.cpp: the word, the verge tufts, the land drawn again as a
  new mesh with the old one emptied). Plants made after a road keep off it; `on_road(at, margin)` for single ones.
  The yard: a dirt road from the Spire Gate south over the hills, a footpath from the field gap north into the woods.

## Sword in hand (2026-12-04, third chat): "right click: freeze the camera and swing the arm; drag for power"
- **The owner's design:** hold right mouse = sword in hand (camera still, mouse steers the hand round the body);
  hold left, draw a stroke, let go = the swing that stroke chose (8 ways), power from how fast it was drawn; shapes
  (circle left/right, square, U) and slashes in quick succession (X = down-right then down-left; up, down, left,
  right) are specials. Block moved to Q. Phone: a swipe that starts on the Attack button is a stroke.
- **Where:** engine/game/gesture (the stroke reader), hero.cpp (`strokeSwing`, `playStroke`, specials matched on the
  tail of the run, each gap within `succession` 0.9 s, twice the stamina), anim/moves.cpp (`Act::free` pose: hand
  on a sphere round the shoulders, edge leading), play.cpp (`when "special"`), web/player.cpp (`loop_arm`,
  `loop_stroke`), web/index.html (mouse, Attack-button swipe, the hint and the special's name flare).
  Swordbound's specials: projects/swordbound/data/specials.json (Whirlwind, Reaping Moon, Four Corners, Rising
  Fang, Cross Cut both ways, Four Winds). Tests: game_strokes_read..., game_hero_strokes..., anim_free_sword....
- **Not yet:** a trail that shows the stroke being drawn on screen; the owner to feel it on a computer (the
  phone swipe is the smaller version).

## Next
1. **The owner plays P1 on the phone** and says whether fighting the boar feels good (the gate). Their words
   decide what to tune first (the boar's look is "working", not finished: a ball body with parts attached).
2. **Then P2:** the five classes (the tables already hold their frames, reach, arc and our combo paths), the
   level-21 skills and the touch layout. Then P3, P4 as in the plan; P5 to P9 need owner steps.

## Notes from this chat
- `tools/recorder_check.js` fails 2 of 25 here: under software graphics (2 to 3 frames a second) the cabin's visit
  is cut into one more part than it expects. Timing, not the recorder; worth a look on a faster machine.
- A thin ring made with `like: "fabric"` showed white in the training dummy's library picture (a plain material
  is fine). Not found why; the dummy's rope uses a plain material.

