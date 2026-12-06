# The human: what the best characters do, and the plan for ours

Study made 2026-12-04, when the owner said: "let's see what Skyrim modding does, the high poly heads and really
nice bodies, then our new AI ragdoll; the skin feels weird; a whole renewal, brand new code for the new character,
after a study of existing high-quality ones."

## 1. What the best do

| Part | How the best do it |
|---|---|
| **Shape** | A sculpted base mesh with clean four-sided topology: rings of edges (loops) round the eyes, the mouth and every joint, so they fold cleanly. Fine detail lives in textures, not in more triangles. Skyrim's *High Poly Head* is a denser head part (more loops round eyes, lips, nose), chosen in RaceMenu; the bodies (CBBE 3BA, BHUNP, HIMBO) are one base body each. |
| **Variety** | Every body or face shape is a slider (a morph) on the same mesh (BodySlide, RaceMenu sculpt), so the weights and the clothes carry over to every shape. |
| **Weights** | Painted by hand once on the base body; every outfit copies the body's weights (Outfit Studio). Extra bones: twist and helper bones, and physics bones for soft parts (3BA). |
| **Skin** | Colour, roughness and normal detail at pore level (micro and medium detail layered), two shine lobes, and light passing under the skin (subsurface scattering: Community Shaders' screen-space SSS, Unreal's subsurface profiles). |
| **Eyes, mouth** | Separate eyeballs: white, an iris with depth under a clear wet cornea, a darker ring at its edge, lashes as cards. Teeth, gums and tongue are their own meshes. |
| **Hair** | Cards (strips with see-through edges) laid along the scalp, hair shading with its two highlights; strands up close (MetaHuman); swaying physics (HDT-SMP). |
| **Motion** | PLANCK (Skyrim): the ragdoll is always in the world and pulled toward the animation's pose, so a hit pushes it for real. Euphoria (GTA, Red Dead): behaviours on top: balance, stagger with protective steps, arms that brace and catch, grabbing things or people for support, poses held by muscle strength. Roots: Virtual Stuntman (2001), SIMBICON balance (2007). |

Sources: [High Poly Head use](https://forums.nexusmods.com/topic/11497688-how-to-use-high-poly-head-14-in-skyrim-le),
[CBBE 3BA](https://forums.nexusmods.com/topic/13077324-cbbe-and-cbbe-3ba-questions),
[PLANCK](https://www.nexusmods.com/skyrimspecialedition/mods/66025),
[Community Shaders](https://www.pcgamer.com/games/rpg/skyrim-special-editions-community-shaders-mod-just-hit-1-0-and-became-an-essential-graphical-overhaul),
[Unreal digital humans](https://docs.unrealengine.com/4.26/Resources/Showcases/DigitalHumans),
[MetaHuman materials](https://dev.epicgames.com/documentation/metahuman/metahuman-materials-and-textures),
[Euphoria](https://gta.wiki/w/Euphoria), [Virtual Stuntman](https://web.cs.ucla.edu/~dt/papers/cag01/cag01.pdf),
[MakeHuman licence](https://static.makehumancommunity.org/oldsite/faq/what_changed_regarding_the_license_in_2020.html).

## 2. What that says about ours (where we are, 2026-12-04)

- **The body today** is rounded pieces melted into one surface, then cut into triangles on a grid
  (`anim/body.h`). A grid gives triangles in no order: no loops, so a face or a joint cannot fold cleanly, and
  detail can only come from more triangles. That is why the skin feels weird. It is renewed, not patched.
- **Kept from the first pass** (checkpoint on the HUMAN branch): every bone held inside a real joint's range, so
  elbows and knees never bend backwards; limbs that reach without stretching; a look shared down the body (eyes,
  head, chest, hips); people who start settled instead of turning their head round on the first frame. The
  ragdoll needs the same ranges.

## 3. The new human, in parts (each shown on the phone)

0. **The measuring wall** *(2026-12-06; the owner: "a regular human skull... a real spinal bend... ten different
   people... real checks")*: before sculpting, measure. `anim/measure.h` reads the bare skin standing at rest the
   way an anthropometrist would, by slicing it (a side view down the middle, cross-sections at set heights), each
   length a share of height beside an average adult's (joint heights and segments after Drillis and Contini,
   breadths and depths after ANSUR II, public domain; each with a reach about one spread of real people).
   `proportion_test` prints the table and holds every measure already right; a goal that brings one in adds it to
   the held list. The sample `measuring_wall.loop` shows it: lines a real head apart, orange lines at a real
   adult's eyes, shoulder tops, crotch and knees. First reading, 11 of 19 right: the segments, head size across
   and the trunk's breadths. **Off:** the head 1.3 cm too tall (7.3 heads, not 7.7), the shoulders 3 cm high
   (so the neck looks short), the chest 3.7 cm too shallow, the hips 2 cm wide, the crotch 11 cm low (the thighs
   melt together), the small of the back 1 cm off the wall instead of a hand's 4.4 (no S in the spine), the foot
   1.5 cm short. The plan from here (the owner's order): our own skull with the face laid over it at measured
   flesh depths; the body from measurements (age, sex, height, build) with a real spine's curve; ten people of
   different bodies and ancestries on the one base, measured on the wall.
   **The frame** *(2026-12-06, the same day)*: all 19 brought within reach and held. The pelvis made a rounder
   mass that ends where a real crotch is (it hung 11 cm low, and the inner thighs no longer melt together), the
   seat moved back and down and the waist forward (the small of the back now stands 3.4 cm off the wall: the S
   of the spine shows from the side), the chest 2 cm deeper, the shoulder joint 2 cm lower in the skeleton
   (`human_shoulder` 1.41; the arm, hand and sleeve moved with it), the skull a little shorter (crown 1.756,
   7.4 heads), the foot 1.3 cm longer. The chin finder now takes the neck's front where it is furthest back.
   **The skull** *(2026-12-06, part 4b begun)*: our own adult skull, made from scratch from measured landmarks
   (`human_skull_head` and `human_skull_jaw` in `human_body.loop`: brain case 191 mm long and 141 wide, sockets
   40 by 35, cheekbones 129 apart across their arches, the jaw 98 across its angles), then remade the same day
   by eye after a photo of a real skull the owner sent (looked at only, never copied into the repo): sockets
   cut out of one mass of the face's bones with their rims, the nose's pear-shaped opening, cheekbones whose
   arches stand off the skull's side back to the ear, the plates behind the upper jaw, a U-shaped lower jaw with
   its angle, hinge and the point before it, and 32 teeth (two cutting teeth, the eye tooth, two premolars and
   three molars each side, above and below) laid round a dental arch by their real widths and bitten together.
   Shown by the word `skull(at:)` (meshed fine enough for the teeth, then simplified to 60,000 triangles; it
   takes a few seconds to make) and the sample `the_skull.loop`. With it, the flesh depths a forensic artist
   lays a face by, at 33 named landmarks (after the pooled adult tables of Stephan and Simpson, 2008,
   remembered and rounded: to be checked against the published tables). `measureDepths` measures our face's
   flesh at each, straight out of the bone, and `proportion_test` prints the table. Reading over the remade
   skull, 9 of 33 right. **Over the top:** the brain case's flesh 9 to 12 mm too thick (the head bigger than
   its skull), the nose's ridge and the lips 10 to 14 mm too thick (the mouth stands too far forward of the
   teeth). **Too thin:** the jaw (its angle and under it the bone comes through the skin: the face's jaw is
   smaller than the skull's), the cheeks over the back teeth 7 to 13 mm short, the bone under the eye and the
   back of the head 4 to 5 mm. Laying the face over the skull (`skull:` in a flesh piece, the skin as far out as
   the depth there) is built and works, but its first face was lumpier than the sculpted one, so it waits
   (`lay: no`) while the sculpted face is brought to the table's depths, one area at a time.
   **The body from measurements** *(2026-12-06)*: one recipe for every person: `person(age:, sex:, height:,
   build:)`. A figure (age and sex, `anim/body.h`) sets each bone's length and thickness from what real people
   measure as they grow (heads tall 4.8 at two, 6.2 at eight, 7.4 for a man and 7.25 for a woman; legs against
   stature from sitting height; shoulder and hip breadth, arm span and how slender the limbs are, each a share
   of stature; the CDC's middle heights; all rounded). The standard skin is bent onto those bones point by
   point through its own bone weights (`scaleBody`), the feet kept on the floor, at the standard's stature;
   the person's height then scales it whole, and the walker's legs are made as long. The figure also brings
   shapes: a grown woman's (`female`: hips and seat fuller, waist, chest, neck and shoulders slighter, and
   breasts, which lie well inside a man's chest and change nothing of his), a child's small jaw, nose and brow
   and round cheeks, a small child's baby fat; `build` sets weight and muscle. Measured on the wall
   (`proportion_test`): a girl of eight, a child of two and a woman each within a hundredth of a real one's
   heads tall, legs and (the woman) hip breadth. The clothes now ease round any point they are lifted at
   (a breast under a loose shirt folded it). Sample: `the_family.loop`. **Still off:** women and girls wear the
   man's short haircut (one hair for all, until hair styles), the small child is a little slim, and the
   shirt still shows two light folds by the armpits on everyone (from before).

1. **The base** *(done 2026-12-04; the owner chose our own, nothing copied, no credit owed)*: the skin is a
   cage of four-sided faces in rings (`anim/cage.h`), written from scratch: rings round the trunk (20 points),
   each leg (12), arm (10), finger (4) and the neck, a hand with a palm, four fingers and a thumb, and on the
   head rows and columns with a loop round each eye (lids that close on the eyeball) and round the mouth (the
   lips meet on one line). Each point is cast from inside the body onto the sculpt (`human_body.loop`), then the
   cage is smoothed (Catmull-Clark) and pressed onto the sculpt at each step: a retopology made every time from
   the skeleton and the sculpt. Weights are painted ring by ring (a joint's ring half with each bone), so no
   point is pulled by a bone it has nothing to do with. Clothes and hair are the same cage over the skin, cut
   on a smooth line with turned hems; the skin hidden under them is left out. Left for later parts: the ears
   are still flaps and the face still a mannequin's (part 4, by moving cage points), the eyes have no white
   yet (part 4), and a crowd needs a lighter level (about 46,000 triangles a person now).
2. **The bones** *(done 2026-12-05)*: the standard skeleton gains a second ring, six twist bones (each upper
   arm, forearm and thigh). A twist bone lies along its bone and goes where it goes but does not twist with it
   (`followTwists`, `anim/skeleton.h`); it is never posed. The skin's rings near the shoulder, the elbow and the
   hip pull on it, fading to the limb's own bone further down, so a twist spreads along the limb: the forearm
   turned palm up (150 degrees) turns the skin 0 at the elbow, about 77 halfway and 146 at the wrist, and the
   forearm keeps its thickness (`human_test`). The weights are painted on the cage and carried by every piece
   of clothing cut from it (part 1); the automatic weighing of other skins leaves twist bones out.
3. **Shape sliders** *(done 2026-12-05)*: besides `height`, nine sliders from -1 to 1: `weight` (thin to heavy),
   `muscle` (soft to strong), and the face's `jaw`, `chin`, `cheeks`, `nose`, `lips`, `brow` and `ears`, as
   `person(shape: {weight: 0.5, nose: -0.3})`. Each piece of the sculpt says how it follows them (its size at
   either end, `human_body.loop`). A slider's end is a morph of the one body, made the first time it is asked
   for: the skin moved as its nearest place on the sculpt moves onto the reshaped sculpt, the clothes onto the
   new skin grown by their thickness, both eased so nothing pinches; the eyes, teeth and lashes stay where the
   bones put them. So every shape has the same points and triangles, its weights and its bending, and a person
   is the standard body plus each morph times its amount (cheap: a crowd can all differ). Summed, the clothes
   are checked against the shape they add up to and lifted where they come near the skin (`shape_test`: the
   heavy waist 31 mm wider, the strong forearm 13% thicker, no skin through the clothes in any shape, shut lips
   and blinks whatever the face; `face_test`).
4. **The face** *(done 2026-12-05)*: what a character modeller makes beside the skin, each its own mesh and
   material, made from the skeleton and the sculpt (`anim/face.h`), so a body of another shape gets its face
   fitted. Each eye is a white ball with a round opening, the iris (a shallow cone round the pupil) in it, and a
   clear dome over them, the cornea, where the light catches. The lids ride on bones of their own (a third
   ring: two lids an eye, and the tongue's two) that turn about the ball's middle: a blink shuts in 0.07 s and
   opens in 0.17, every two to six seconds, now and then twice, each person in their own time; the upper lid
   follows the eye as it looks down. Lashes are little curved cards along each lid (22 over, 10 under); brows
   are 84 short cards in four rows on the skin, the hair's colour. The mouth: the lips press together when shut
   (no slit, checked a tenth of a millimetre at a time), and behind them the lining rolls in round fourteen
   teeth an arch (incisors to molars, the upper with the head, the lower with the jaw), the gums, and the
   tongue on its two bones, back to the throat; nothing inside ever shows through the skin. `person` takes
   `eyes:` (the irises' colour), `mouth:` (0 shut, 1 wide) and `blinks: no`; a runner's mouth opens a little
   with the effort (`face_test`).
   *The face rebuilt (2026-12-06, "make sure we aren't keeping the character with that face"):* the head's
   sculpt is now its anatomy, piece by piece (`human_body.loop`): the cranium, the brow ridges and the bridge
   between them, cheekbones and the arches back to the ears, the upper jaw's arch, soft cheeks, a lower jaw with
   its corner (gonion) and ramus, a chin, the neck's two long muscles to the collarbones; a nose of a bridge,
   walls, a tip, wings and the column under it; a philtrum and lips meeting on a real crease. Where the sculpt
   has detail the skin is refined onto it (`geometry/refine.h`: an edge whose middle lies off the sculpt is
   split and pressed on, a triangle split on its longest edge so none gets thin; the two sides mirror images;
   the lips' line and the eyes' corners kept as the cage placed them). The ears are their own mesh, made from a
   field of their parts (rim, the groove inside it, the Y-shaped ridge, the bowl, the flap in front, the lobe)
   and mirrored. The upper lid now rests over the top of the iris. Left: the `ears` slider does nothing yet.
   *Second pass (2026-12-06):* from a clay preview of the sculpt alone, the sides of the face were separate
   sausages (the arch, the chewing muscle, the jaw's edges) that read as puffy. They now melt into one mass
   (wider blends, round pieces), with the temple, the socket's outer rim and the side before the ear filled,
   and the lower face measured against an adult's widths, height by height (within 3 mm from the mouth to the
   brow), so it tapers to the chin. Brows are 300 fine hairs in six rows (1 cm deep at the inner end, a third
   at the tail), lashes 72 over and 34 under, thin, each its own length and lean. A cause found on the way:
   the flesh field left a piece out beyond its box, but a later piece's blend still moves the skin there, so
   seams ran along the boxes' sides; each piece is now looked at as far as the widest blend after it reaches
   (`body.cpp`, `widenBoxes`; `body_test`). Left: lips the skin's colour (a face map of tints is owed), the
   eyes still a little proud, the ears.
5. **The skin:** colour variation, pores and fine wrinkles made from a recipe (no image files), two shine lobes,
   light under the skin; live from every lamp. *Found while starting it (2026-12-05):* a surface recipe needs
   a place on the skin that bends with it. The skin's uv (`finish`, `anim/body.cpp`) is one cylinder round
   the whole body, its seam down the middle of the face and chest, and three to four times stretched round
   the arms and legs; box projection reads the bent places, so a pattern would slide as a limb swings. First
   an unwrap made by the cage, as a modeller makes one (each ring's points round its bone, in metres, the
   seams where a modeller puts them: inside the arms and legs, the back of the head); then the `skin` surface
   in the library on it (`noise` for blotches, `pores`, fine lines); two shine lobes need the live shader
   (`gpu/shaders/common.wgsl.h`) and the film's together.
   In four steps: (1) the skin's map, (2) the skin recipe, (3) two shines, (4) light under the skin.
   *Step 1 done (2026-12-06), the skin's map:* the cage is laid flat by `geometry/unwrap.h` in eleven islands
   (trunk, neck, head, mouth roof and floor, each leg, each arm, each hand's back and palm), opened along
   seams a modeller would choose (down the back, inside the arms and legs toward the body, over the crown and
   down the back of the head under the hair, under the jaw, the lips' corners), laid flat keeping angles
   (least-squares conformal) and then lengths (as rigid as possible), the face held 30 times more firmly so
   what a ball cannot keep goes behind the ears. The sheet's corners are smoothed with the skin (face-varying
   Catmull-Clark), so the map stays right at every level; the clothes take the skin's map. A seam's point is
   one point in two copies: its facing, its pulls and its shape (`shape`) are shared, so no seam ever shows.
   Numbers (`tests/unwrap_test.cpp`): true size (0.97), 79% of the skin within 20% of its lengths (the face
   84%), the islands apart, no seam on the front of the face, 0.08% of the sheet folded (tiny folds at the
   thumbs' roots and under the chin; a later step can rid them). 39 ms when a person is made. To see:
   `projects/samples/skin_map.loop`, a person in a 5 cm checkerboard skin and shirt.
   *Steps 2 to 4, first version (2026-12-06):* the `skin` surface in the library (`library/surfaces/skin.loop`)
   on the map: large blotches of warmer and cooler, fine freckle speckle, and pores (a 0.35 mm bump on a 4 cm
   tile); it is every person's skin unless a scene says otherwise. A surface with `skin_light: 1` is lit as skin
   in the live renderer and the film alike: two shines (a sharper one, and a broader one at 15%, as oil over
   skin) and the light under the skin wrapping past the shadow's edge, red furthest (each colour's light
   spread so its total stays the same: `hair_test` checks no light is gained). The film keeps its true light
   under the skin as well.
6. **Hair:** cards grown along the scalp from a groom recipe, hair shading, sway.
   *First version (2026-12-06):* the hair layer takes a `groom` (`anim/hair.h`): about 2,000 clumps rooted
   over the scalp where the layer covers it, thinning at the hairline, each grown in seven steps combed back
   over the top and down at the sides and nape, sagging a little, each at its own height over the scalp so they
   lie in layers with volume; each a ribbon tapering to its tip, its facing turned 40 degrees each way across
   its width so a lamp lights a band across the hair. The layer's thin cap stays under them. They go with the
   head and follow the shape sliders. Left: sway, and a hair shine of its own.
7. **Clothes:** shirt, trousers and shoes made for the base body, with folds. Seen while making part 6: the
   tee pinches into a tear at the front of each armpit as the arms come down, and the shoes are blobs.
   *First steps (2026-12-06):* cloth hangs as fabric rather than painted on: a layer's `ease` lets it stand off
   the skin where it spans a hollow (`anim/cage.h`, `drape`: each point moved only along the skin's way out,
   toward the middle of its neighbours, held between the skin grown its thickness and that plus its ease). The
   shirt (6 mm, ease 1.4 cm) lost its shoulder pads and the crease at each armpit; the trousers (5 mm, ease
   1.6 cm) hang over the crotch; their cover now reaches the seat (a hole was there). The shoes are a layer of
   their own shape: an upper over a last a little bigger than the foot, a sole 1.5 cm thick standing out 4 mm
   all round, a heel block; the trouser legs reach them. Left: folds (the cloth is still smooth), a collar and
   a waistband, the shoulders' skin bending square when the arms come down (it shows through the shirt), the
   sole its own colour.
8. **Moves to show it:** a scene of the person doing a few things.
9. **The balance body:** the ragdoll always present, muscles pulling to the pose, and a balance brain: step to
   catch itself, brace, grab what is near, protect the head, get up; feet that land with weight.
