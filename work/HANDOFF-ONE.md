# Handover: ONE, everything combined into one (the owner said "go just do it", 2026-12-04)

## The owner's word (2026-12-04)
> "i dont like the bodies lets do this, i want you to grab the entirety of all the looped projects and the
> skeletons and skins and animation stuff combined into one the rest of all the rooms are supposed to be
> something that is a feature of some sort, i want them all to now be intergrated into one because its nice to
> have a bunch of seperate pieces but the combined art is the finalk teller"

And on the sword in hand (published 1fa0ad4): "when i press right it doesnt start the animation from where im at
it just moves my arm to the position it wants to run a single anination when i was thinking something different".

## What was there before (checked 2026-12-04)
- **Two humans that don't know each other.** Every `person` (the hero, the trainer, Ardane's 15 scenes, the bar,
  the isle, the showcase) stands on `anim::humanSkeleton()` (about 15 joints) and is drawn as grey capsules between
  joints (`engine/script/words_people.cpp`, "limbs as capsules"). The Studio's human is `library/skeletons/human.loop`
  (67 bones: spine in four, fingers, toes) with `skin`, a continuous surface that bends with no cracks
  (`engine/script/words_anim.cpp`, `Stage::bendSkin`, live on the graphics chip), used only by samples
  (`skeleton.loop`, `arm.loop`). The walk, look, sit and sword moves (`engine/anim/anim.cpp`, `moves.cpp`) only
  know the first.
- **Nine projects, each showing a part:** bar, bar3d, echoes_of_ardane (25 scenes), lantern_isle (water, island),
  loft (night light), samples (16 feature scenes), showcase (14: physics, sky, light, sound, people, film...),
  swordbound (the yard: fighting, ground, roads), template.

## The proposal (one part at a time, each shown on the phone)
1. **One human.** Every person stands on the library's 67-bone skeleton inside one continuous skinned body (a
   head, hands with fingers, feet; clothes part of the skin, not tubes), and the same walk, look, sit and sword
   moves drive those bones. The capsules go. The body is a library recipe with its card. Every project's people
   change at once, because they all use `person`.
2. **The swing starts from where your hand is.** A drawn stroke carries on from the hand where it is held, the way
   it was drawn, instead of jumping to a set pose first.
3. **One world.** A new project where each feature is a place you can walk to: the yard and its roads, the Loft
   as a house, the isle's shore and water, the showcase's sky, physics and sound, Ardane's streets. Joined one
   place at a time. The separate projects stay as the test pieces (nothing deleted).

## What was built (2026-12-04, the owner handed over the reins)
1. **One human: working.** 82b505b. Every `person` in every project is the library's 67-bone human inside one
   closed skinned body with clothes: `library/bodies/human_body.loop` (rounded pieces of flesh melted into one skin
   by `geometry/field.h`, surface nets on a distance field; a shirt, trousers, shoes, hair and eyes as layers just
   over it), `anim/body.h` (`makeBody`, and the `Rig` that puts the 67 bones where the walk and the sword moves put
   the 15 joints: hands at the wrists, fingers round the grip, feet flat). Built once a page (about 1.2 s native).
   Rough still: white flecks along the shirt's hems and shoulders, helmet-like hair, a plain face.
2. **The swing from the hand: working.** 46937e6. Taking the sword in hand keeps the hand where it is (the body
   reports its hand as an aim, `Moves::handAim`); a drawn stroke's cut starts at the hand and carries on round
   the body the way it was drawn (`Act::fromHand`), staying where it ends while the sword is still held.
3. **One world: framed, the yard working.** `projects/world` (The World): one island, the Training Yard in the
   middle (Swordbound's own place, `training_yard(at)` in `swordbound_common`, the same in its own scene), roads to
   four framed places (the Loft, the Showcase Hall, Ardane, the Bar: a level pad, a signpost, a stone lantern,
   Interact goes in to the place's own scene) and the dock (sail to the Lantern Isle). New underneath: a `use` or a
   `data(...)` table not in the scene's project is found in another project (`findInProjects`, as the web already
   has it); `terrain(flat: [{at, radius, edge}, ...])` levels several places.
   Found and fixed on the way: the web player ran out of its 1 GB (std::bad_alloc after the first frame) because
   the cluster pool and the ray lists grew by doubling and were copied whole; now written once at their size
   (the yard went from 583 to 457 MB). A failing frame is now told in the console and the log, not fatal.

## Next (one place at a time onto the land)
- Bring each framed place onto the land itself, in this order: the Loft as a house on its pad (its rooms are
  `projects/loft`; the shell needs an outside), the dock's boat and the isle's lanterns, the Showcase's physics
  and sound pieces round a square, Ardane's street, the Bar. Each becomes a place function (like
  `training_yard(at)`) in its own project, used by both its own scene and the World.
- The world is one scene today; the engine already streams a generated world in chunks (`loop world`,
  `scene_api_world_streams_round_the_player`): when the places outgrow one scene, move the World onto it.
- Memory: the web player still keeps a CPU copy of every ray triangle (`rayTrisCpu_`, ~140 MB in the World) and
  of the cluster pool while sending it; dropping those would leave room for more places.
- The body's polish (hems, hair, face) when the owner asks; it is working, not finished.
