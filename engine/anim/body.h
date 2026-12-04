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
#include <string>
#include <vector>

#include "engine/anim/anim.h"
#include "engine/geometry/mesh.h"

namespace loop::anim {

// A rounded piece between two points of the rest pose: radius ra at a and rb at b, its cross-section
// stretched `wide` across (1: round) and `deep` front to back, melting into the pieces before it over
// `blend` metres. `carve` takes it away instead (an eye's socket).
struct Flesh {
  Vec3 a{0}, b{0};
  float ra = 0.05f, rb = 0.05f;
  float wide = 1, deep = 1;
  float blend = 0.02f;
  bool carve = false;
};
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
  std::vector<Cover> covers;
  std::vector<Flesh> flesh;
  int triangles = 3000;   // at most: fewer where that would move its surface more than a third of a cell
  float cell = 0;         // its grid (0: twice the skin's)
  bool hides = true;
};
struct BodySpec {
  std::vector<Flesh> flesh;
  std::vector<Layer> layers;
  float cell = 0.004f;   // the finest it tells apart is about two of these
  int triangles = 8000;  // the skin's, at most
};
// One mesh of a body: "skin", then each layer by its name.
struct BodyPart {
  std::string name;
  Mesh mesh;
};

// The field of some flesh (below 0 inside, about the distance to its surface outside).
float fleshField(const std::vector<Flesh>& flesh, Vec3 p);
// The skin and its layers in the skeleton's rest space, each with its pulls (skin.h).
std::vector<BodyPart> makeBody(const BodySpec& spec, const Skeleton& s);

class Rig {
 public:
  // False when either skeleton lacks a bone the rig needs (the walker: anim.h's humanSkeleton; the body: the
  // library's human). The body skeleton is its 1.75 m self; `scale` is the person's height over that.
  bool bind(const Skeleton& body, const Skeleton& walker, float scale);
  // Every bone of the body in the world, from where the walker's joints are now. `grip` (0..1) closes each
  // hand (0 right, 1 left) round what it holds.
  void pose(const std::vector<Transform>& walker, float facing, const float grip[2], std::vector<Transform>& out) const;
  // The walker's joint each of its parts goes with ("right wrist" goes with "right_hand"), for whatever rides on it.
  float scale() const { return scale_; }

 private:
  const Skeleton* body_ = nullptr;
  const Skeleton* walker_ = nullptr;
  float scale_ = 1;
  enum class Rule : uint8_t { kChain, kFollow, kUpperArm, kForearm, kHand, kThigh, kShin, kFoot, kFinger };
  struct Way {
    Rule rule = Rule::kChain;
    int joint = -1, joint2 = -1;  // the walker's joints it follows (two: half way between them)
    int side = 0;                 // 0 right, 1 left
    float curl = 0;               // a finger's bend in a fist (radians)
    float rest = 0;               // and at ease
  };
  std::vector<Way> ways_;
  std::vector<Transform> restWorld_, restLocal_, walkerRest_;
  int pelvis_ = -1, chest_ = -1;
  int arm_[2][3], leg_[2][3];  // the walker's: shoulder, elbow, wrist; hip, knee, ankle
};

}  // namespace loop::anim
