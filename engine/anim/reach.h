#pragma once
// Reaching the way a body can (docs/HUMAN.md, part 1). Two answers every
// posed human needs, for every bone of the standard skeleton (skeleton.h):
//
// - A limb (upper arm and forearm, thigh and shin) reaches a point without
//   ever stretching: short of its full length it eases in, so a knee never
//   snaps straight. Its middle joint is a hinge that folds one way only, as
//   far as it can and no further, and of every place round the line from
//   shoulder to hand the elbow could be, the one kept is the nearest to
//   where it is wanted that holds the shoulder inside its own range and
//   keeps the elbow out of the body. So an elbow never bends backwards and a
//   knee never folds forward, whatever asks them to.
// - A turn shared along a chain (the four bones of the back, the three of
//   the neck): each bone takes the share its own range allows, and what the
//   whole chain cannot take is handed on, so a look behind turns the eyes,
//   then the head, then the chest, then the hips over the planted feet.
#include <vector>

#include "engine/anim/anim.h"

namespace loop::anim {

// A limb as the skeleton has it: its two bones and the bone it hangs from.
struct Limb {
  int upper = -1, lower = -1, end = -1;  // the bones (end: the hand or foot, which starts at the lower's tip)
  float l1 = 0, l2 = 0;                  // the upper's and the lower's lengths (to the next one's start)
  float least = 0, most = 0;             // how far the hinge can fold, as the angle between the two bones
  float restFold = 0;                    // and how far it is folded at rest
};
// Reads a limb from the skeleton (positions scaled by `scale`). False when a bone is missing.
bool makeLimb(const Skeleton& s, const std::vector<Transform>& restLocal, const char* upper, const char* lower, const char* end, Limb& out);

// What keeps an elbow or knee out of the body: capsules in the world (a trunk, the hips), and how wide the limb is.
struct Keepout {
  Vec3 a{0}, b{0};
  float r = 0;
};

struct LimbAnswer {
  Quat upper, lower;      // the two bones' world rotations
  Vec3 mid{0}, end{0};    // where the elbow (knee) and the wrist (ankle) are
  float pastLimits = 0;   // how far past the upper's range the best answer still is (radians; 0: inside)
  bool reached = true;    // false when the point was further than the limb is long (or nearer than it folds)
};

// Reaches `target` from `root` (where the upper bone starts), the upper hanging from a parent turned
// `parent` (world). `want` is where the middle joint would like to be (only its side of the line from
// root to target matters).
LimbAnswer reachLimb(const Skeleton& s, const Limb& limb, const Quat& parent, Vec3 root, Vec3 target, Vec3 want,
                     const std::vector<Keepout>& keepout = {}, float limbRadius = 0.04f);

// How a bone's local rotation turns from its rest, as bend, side, twist, and back again.
Vec3 turnOf(const Bone& b, const Quat& local);
Quat localFrom(const Bone& b, Vec3 bendSideTwist);
// How far past a bone's limits a turn is (radians, summed over bend, side and twist).
float pastLimits(const Bone& b, Vec3 bendSideTwist);

// Shares a turn (bend, side, twist) along a chain of bones, each its part by its own range in that way.
// `share[i]` gets each bone's turn; what the whole chain could not take comes back.
Vec3 shareTurn(const Skeleton& s, const std::vector<int>& chain, Vec3 turn, std::vector<Vec3>& share);

}  // namespace loop::anim
