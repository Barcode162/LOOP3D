# Handover: ONE, everything combined into one (proposed 2026-12-04, waiting for the owner's "go")

## The owner's word (2026-12-04)
> "i dont like the bodies lets do this, i want you to grab the entirety of all the looped projects and the
> skeletons and skins and animation stuff combined into one the rest of all the rooms are supposed to be
> something that is a feature of some sort, i want them all to now be intergrated into one because its nice to
> have a bunch of seperate pieces but the combined art is the finalk teller"

And on the sword in hand (published 1fa0ad4): "when i press right it doesnt start the animation from where im at
it just moves my arm to the position it wants to run a single anination when i was thinking something different".

## What is there now (checked 2026-12-04)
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

## Next
The owner says "go" (or corrects the reading). Then claim `ONE` on the board and start part 1.
