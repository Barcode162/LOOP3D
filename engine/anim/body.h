#pragma once
// A body: one closed skin over a standard skeleton, and what it wears.
//
// The shape is written as flesh: rounded pieces in the skeleton's rest pose
// (a thigh, a calf, the ribcage, a nose), each melting into the ones before
// it, made into one surface with no seams (geometry/field.h). What it wears
// are layers: a shirt is the skin grown a few millimetres over the stretches
// it covers and cut flat at its hems, so it fits whatever body it is on. Each
// part is weighed to the bones (skin.h) and bent live by them.
//
// The Rig puts the standard human's bones where a walking, fighting body's
// joints are (anim.h's person and moves.h): the trunk and head turn as the
// walker's do, each arm and leg reaches the walker's wrist and ankle with the
// elbow and knee the same way, the hands close round a grip or rest, the feet
// stay flat on the ground. So every person, whatever moves them, is the one
// standard human underneath.
#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "engine/anim/anim.h"
#include "engine/anim/hair.h"
#include "engine/anim/reach.h"
#include "engine/geometry/mesh.h"

namespace loop::anim {

struct Skull;
// A rounded piece between two points of the rest pose: radius ra at a and rb at b, its cross-section
// stretched `wide` across (1: round) and `deep` front to back, melting into the pieces before it over
// `blend` metres. `carve` takes it away instead (an eye's socket).
struct Flesh {
  Vec3 a{0}, b{0};
  float ra = 0.05f, rb = 0.05f;
  float wide = 1, deep = 1;
  float blend = 0.02f;
  bool carve = false;
  // the bones it belongs to (by name); none: the bones that run inside it, or else those of the pieces its
  // middle lies in (a nose goes with the head, never with the eyes beside it)
  std::vector<std::string> bones;
  // how it changes with each of the body's shapes (its sliders, from -1 to 1): its size times `x` at -1 and
  // times `y` at 1, by name ("weight", "nose"...)
  std::vector<std::pair<std::string, Vec2>> shapes;
  // A skull instead (docs/HUMAN.md, part 4b): its bones as pieces (carves too: the eye sockets), the skin
  // over them as far out as the flesh is thick there. a, b, ra, rb are left as they are; its shapes scale
  // the flesh's depth (weight: thinner or fuller), its parts' shapes their bones (jaw, chin, cheeks).
  std::shared_ptr<const Skull> skull;
  // false: the skull is kept (to show, and to measure the face against) but no flesh is laid over it
  bool lay = true;
};
// How thick the flesh is over one place on the skull (a landmark of the forensic artist's), in metres.
struct Depth {
  std::string name;  // the landmark's ("glabella"); unnamed ones only shape the flesh, they aren't measured
  Vec3 at{0};
  float depth = 0.005f;
  float reach = 0;     // how far it spreads (0: the skull's reach)
  float strength = 1;  // how much it outweighs its neighbours (an eyelid's thin skin over the socket)
};
// A skull and the flesh over it: the skin lies `depth` out from the bone, each landmark's depth spread over
// about `reach` round it, the scalp's where no landmark is near.
struct Skull {
  std::vector<Flesh> parts;
  std::vector<Depth> depths;
  float scalp = 0.0055f, reach = 0.02f;
  // how thick the flesh is at a place
  float depthAt(Vec3 p) const;
};
// The skull's bone alone as a field (below 0 inside), made once: to show it, or to measure the flesh over it.
std::function<float(Vec3)> boneField(const Skull& skull);
// The skull's bone as a mesh: made on a grid `cell` apart (fine enough for its teeth), then simplified to at
// most `triangles`.
Mesh skullMesh(const Skull& skull, float cell, int triangles);
// Some flesh's field, made once (fleshField makes it at every call).
std::function<float(Vec3)> fleshFieldOf(const std::vector<Flesh>& flesh);
// A stretch a layer covers: round the line from a to b, within `reach` of it, cut flat across at a and b.
struct Cover {
  Vec3 a{0}, b{0};
  float reach = 0.2f;
};
// What the body wears: the skin grown `thickness` over its covers (a shirt, trousers, shoes, hair), or, given
// flesh of its own, its own shape (the eyes). The skin under a layer that `hides` it is left out.
struct Layer {
  std::string name;
  float thickness = 0.008f;
  // how far cloth may stand off the skin (beyond `thickness`) where it spans a hollow, as fabric does, instead
  // of following the skin into it; 0: it follows the skin everywhere (anim/cage.h, drape)
  float ease = 0;
  std::vector<Cover> covers;
  std::vector<Flesh> flesh;
  int triangles = 3000;   // at most: fewer where that would move its surface more than a third of a cell
  float cell = 0;         // its grid (0: twice the skin's)
  bool hides = true;
  Groom groom;            // the hair's clumps grown over it (anim/hair.h), as the part "strands"
};
struct BodySpec {
  std::vector<Flesh> flesh;
  std::vector<Layer> layers;
  float cell = 0.004f;   // the finest it tells apart is about two of these
  int triangles = 8000;  // the skin's, at most
  // the skulls kept under the face with no flesh laid over them (lay: no)
  std::vector<std::shared_ptr<const Skull>> skulls;
};
// All of a body's skull as one: every skull's bones, the first one's depths.
Skull wholeSkull(const BodySpec& spec);
// One mesh of a body: "skin", then each layer by its name.
struct BodyPart {
  std::string name;
  Mesh mesh;
};

// The field of some flesh (below 0 inside, about the distance to its surface outside).
float fleshField(const std::vector<Flesh>& flesh, Vec3 p);
// The pulls (skin.h) of a body's points from its flesh: each piece of flesh belongs to its bones, a point
// is pulled by the pieces it lies on (the nearest most, fading over each piece's blend) and, within a
// piece, by its bones (the nearest most). Clothes over the skin are pulled as the skin under them is.
void weighByFlesh(Mesh& mesh, const std::vector<Flesh>& flesh, const Skeleton& s);
// The skin and its layers in the skeleton's rest space, each with its pulls. Over the standard human skeleton
// the skin is a cage of rings smoothed onto the flesh (anim/cage.h); over any other, the flesh made into one
// surface on a grid.
std::vector<BodyPart> makeBody(const BodySpec& spec, const Skeleton& s);
// Why makeBody could not use the cage for this body ("" when it could).
std::string cageProblem(const BodySpec& spec, const Skeleton& s);

// The body's shapes (docs/HUMAN.md, part 3): sliders from -1 to 1 that its flesh says how to follow (a heavier
// belly, a stronger arm, a bigger nose), each a morph of the one body: the same points and triangles, moved.
// Their names, as the flesh gives them, in order.
std::vector<std::string> shapeNames(const BodySpec& spec);
// The body with its shapes at the amounts given (each -1 to 1): each piece of flesh that follows one, grown or
// shrunk that much.
BodySpec shaped(const BodySpec& spec, const std::vector<std::pair<std::string, float>>& amounts);
// A morph: how far each point of each part moves (one list a part, one move a point).
using Morph = std::vector<std::vector<Vec3>>;
// The morph of the body made from `from` (makeBody's parts, over `s`) into the shape of `to`: the skin moved
// onto the new flesh (to the nearest place on it), each piece of clothing onto the new skin grown by its
// thickness (its turned hem with it), both eased so nothing pinches, the brows with the skin they grow from;
// the eyes, lashes, teeth, gums and tongue, which the bones place, stay.
Morph morphTo(const std::vector<BodyPart>& parts, const BodySpec& from, const BodySpec& to, const Skeleton& s);
// The parts in another shape: moved by the morphs given, each times its amount, facing anew, and each piece of
// clothing kept well over the skin of `to`, the shape the morphs add up to.
std::vector<BodyPart> morphed(const std::vector<BodyPart>& parts, const BodySpec& from, const BodySpec& to, const Skeleton& s,
                              const std::vector<std::pair<const Morph*, float>>& morphs);

class Rig {
 public:
  // False when either skeleton lacks a bone the rig needs (the walker: anim.h's humanSkeleton; the body: the
  // library's human). The body skeleton is its 1.75 m self; `scale` is the person's height over that.
  bool bind(const Skeleton& body, const Skeleton& walker, float scale);
  // Where the person looks comes from their walker (its lookAt, while `looking`): the eyes, the head, the
  // chest and the hips share the turn (reach.h). Without it the head goes where the walker's head goes.
  void lookWith(const Animator* walker) { look_ = walker; }
  // Every bone of the body in the world, from where the walker's joints are now, each held inside what a
  // person's joint can do (skeleton.h's limits): the limbs reach the walker's wrists and ankles without
  // stretching, the elbows and knees fold their own way only. `grip` (0..1) closes each hand (0 right,
  // 1 left) round what it holds.
  void pose(const std::vector<Transform>& walker, float facing, const float grip[2], std::vector<Transform>& out) const;
  float scale() const { return scale_; }
  const Skeleton& skeleton() const { return *body_; }

  // The face's life (anim/face.h): the eyes blink every few seconds (now and then twice), and the lids follow
  // where the eyes look (looking down, the upper lid comes down with the eye). `mouth` opens the jaw: 0 shut,
  // 1 as far as it goes; a runner's mouth opens a little with each breath. Moved on by `live`, with the
  // world's clock; `seed` makes each person's blinks their own.
  struct Face {
    float mouth = 0;
    bool blinks = true;
  };
  Face face;
  void seed(uint32_t s);
  void live(float dt);
  // starts the face as it is asked to be (the mouth already where `face.mouth` says), as a person is made
  void settle() { mouthNow_ = std::clamp(face.mouth, 0.0f, 1.0f); }
  float blink() const { return blink_; }  // how shut the eyes are now (0 open, 1 shut)

 private:
  const Skeleton* body_ = nullptr;
  const Skeleton* walker_ = nullptr;
  const Animator* look_ = nullptr;
  float scale_ = 1;
  enum class Rule : uint8_t { kChain, kFollow, kSpine, kNeck, kEye, kCollar, kUpperArm, kForearm, kHand, kThigh, kShin, kFoot, kFinger, kLid, kJaw };
  struct Way {
    Rule rule = Rule::kChain;
    int joint = -1;   // the walker's joint it follows
    int side = 0;     // 0 right, 1 left
    int link = 0;     // its place in its chain (the back, the neck)
    float curl = 0;   // a finger's bend in a fist (radians)
    float rest = 0;   // and at ease
  };
  std::vector<Way> ways_;
  std::vector<Transform> restWorld_, restLocal_, walkerRest_;
  std::vector<int> back_, neck_;  // the body's chains: spine to upper chest, neck to head
  Limb arms_[2], legs_[2];        // [right, left]
  int pelvis_ = -1, chest_ = -1, walkerHead_ = -1;
  int hips_ = -1, upperChest_ = -1, head_ = -1;
  int arm_[2][3], leg_[2][3];  // the walker's: shoulder, elbow, wrist; hip, knee, ankle
  static constexpr float kLowerRise = 5 * kPi / 180;  // how far the lower lid rises in a blink
  float shut_ = 0.7f;          // how far the upper lid turns to meet the lower (radians)
  // the face's clock: the time to the next blink, how far into one, whether a second follows; the mouth eased
  float blink_ = 0, untilBlink_ = 1.5f, inBlink_ = -1, effort_ = 0, mouthNow_ = 0;
  bool again_ = false;
  uint32_t random_ = 12345;
  float nextRandom();
};

// ---------------------------------------------------------------- figures (docs/HUMAN.md, part 2)
// A person's figure: how old (years) and how far a woman's (0 a man's, 1 a woman's). From it each bone's
// length and thickness follow what real people measure as they grow (heads tall, sitting height against
// stature, shoulder and hip breadth, arm span, how slender the limbs are), so a girl of eight, a woman and a
// tall man are the one standard body on differently proportioned bones.
struct Figure {
  float age = 30;
  float female = 0;
};
// What a figure does to the standard skeleton, at the standard's own stature (a person's height then scales
// the whole uniformly): each bone's scale in its own frame (x and z its thickness, y its length), and how high
// the hip joints stand against the standard's (the walker's legs are made as long).
struct FigureScales {
  std::vector<Vec3> bones;
  float legs = 1;
};
FigureScales figureScales(const Skeleton& standard, const Figure& f);
// The skeleton with each bone scaled (children's offsets scaled by their parent's scale), its feet kept on
// the ground.
Skeleton scaledSkeleton(const Skeleton& s, const std::vector<Vec3>& scales);
// A body made on `from`, bent onto `to` (from scaledSkeleton): each point carried by its bones' scalings.
void scaleBody(std::vector<BodyPart>& parts, const Skeleton& from, const Skeleton& to, const std::vector<Vec3>& scales);
// The walker (anim.h's humanSkeleton) for a person `height` tall whose hips stand `legs` times as high as a
// grown man's share of his height says (FigureScales::legs): the legs as long, the back making up the rest.
Skeleton figureWalker(float height, float legs);
// How tall a person of this figure usually stands (metres: the middle of real children's and adults' heights).
float typicalHeight(const Figure& f);
// How much of a figure's look is a grown-up's (0 a small child, 1 from about sixteen), and a woman's shape
// grown (0 a man or a child, 1 a grown woman)
float grownUp(const Figure& f);
float womanly(const Figure& f);

}  // namespace loop::anim
