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

## Next, in order: finish P1, then publish
1. **Library entries.** Give each a card like `library/models/cat.loop`. `size: chair` allows 10,000 triangles.
   - `library/models/boar.loop`: a beast with a snout, tusks, ears and a bristly back, each attached as a group.
   - `library/pieces/training_dummy.loop`: a post, a straw body, a sack head and arms, as a group.
   - `library/models/longsword.loop`: built round its grip, with the blade along +Y and its edge along +Z, ready to
     `attach` to "right hand".
2. **The project, `projects/swordbound/`.**
   - `swordbound.looped`: `project "Swordbound"`, `start "yard"`.
   - `places/swordbound_common.loop`: reads the data and holds `make_hero`, `class_combo`, `spawn_mob` and mob
     respawn.
   - `places/yard.loop`: the Training Yard, in our own layout and daylight, with the dummy, a boar, and the grey
     stand-in hero carrying the iron longsword.
   - `data/`: made by a small import script from the private pack, stripped as above. It holds the rules; the
     classes, with each hit's path in degrees; the weapons; and the mobs.
3. **Data on the web.**
   - `tools/build_projects.py` copies `projects/*/data/*.json` into `site/scenes/data/`.
   - In `web/loop_ui.js`, `loadModels` also fetches each `data("x.json")` the script names into `/scene/data/`.
4. **Docs.**
   - Add the new words to `docs/LANGUAGE.md`.
   - Add a "Game kit" part to `engine/modules.json`.
   - Put the LOG line in the claim's note.
5. **Check it, then publish.**
   - Run the browser check, `xvfb-run -a node tools/web_check.js <url> out.png`. Never run it headless.
   - Publish with `tools/publish_pages.sh "..."`, and open the live page to look.
   - Update the recording page too (`docs/TUNING.md`, section 5).
   - Send the owner the playtest link.
6. **Then the later gates.**
   - P2: the five classes, the level-21 skills and the touch layout.
   - P3: items, loot, the bag, shops, the forge and saving.
   - P4: Floor 1 in our own layout, and Lanternfall at night with the moving-lamp light, music and the opening tale.
   - P5 to P9 need owner steps (Cloudflare and the server). List what is blocked.

## Notes
- In the old container, `build/` was made with Makefiles, so the quick checks ran without `-G Ninja`. A fresh clone
  can use the command in CLAUDE.md as it stands.
- The web build is stricter (clang with `-Werror`): an unused variable stops it.
- The word for a four-legged body is `beast`, because `creature` already names the butterflies' and fireflies'
  class.
- Fighters default to team 2 and the hero to team 1.
