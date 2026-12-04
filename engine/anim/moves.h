#pragma once
// A person's fighting moves, laid over their walk (anim.h): a blade drawn to
// a guard, swung along an arc that winds up, cuts and recovers, the body
// turning into it; a thrust; a spin; a raised block; a flinch; a roll; a fall.
// Hands follow their paths on springs, so moments never snap into each other.
// Everything is worked out on the joints' world places, which is what a
// person's body is laid along (scene_api.cpp). The game kit says what the body
// is doing (engine/game); this only shows it.
#include <cstdint>
#include <vector>

#include "engine/anim/anim.h"

namespace loop::anim {

// What a fighting body is doing at this moment.
struct Act {
  enum Kind : uint8_t { kNone, kSwing, kRoll, kDown } kind = kNone;
  float t = 0;  // seconds into it
  // a swing: its timing and path (degrees round the body, + to the right;
  // tilt 0 is flat, 90 overhead)
  float windup = 0.17f, active = 0.1f, recovery = 0.27f;
  float from = 70, to = -45, tilt = 0;
  bool thrust = false, all = false;
  int strikes = 1;
  float rollTime = 0.6f;
  Vec3 rollDir{0, 0, -1};
  bool block = false;   // the guard is up
  float flinch = 0;     // 0..1: it was just hit
  int hands = 1;        // 1 a blade in one hand, 2 a blade in both, 3 a blade in each
  bool drawn = true;    // false: the blade rests in its sheath on the back
  float blade = 1.0f;   // the blade's length (metres): how far out the arc swings
  // the free sword: the player steers the sword hand round the body (degrees: aimYaw + to the right of
  // where it faces, aimPitch + up); the blade points on out from the body through the hand, its edge
  // leading wherever it moves
  bool free = false;
  float aimYaw = 25, aimPitch = 5;
};

class Moves {
 public:
  // Bends a person's joints (world places) for the act; `facing` is the body's
  // yaw. Afterwards `weapon[0]` (right hand) and `weapon[1]` (left) hold where
  // each blade's grip is, its blade along +Y and its edge along +Z.
  void apply(std::vector<Transform>& joints, const Skeleton& s, const Act& a, float facing, float dt);
  Transform weapon[2];

 private:
  bool ready_ = false;
  int pelvis_ = -1, spine_ = -1, chest_ = -1, neck_ = -1, head_ = -1;
  int arm_[2][3] = {{-1, -1, -1}, {-1, -1, -1}};  // right, left: shoulder, elbow, wrist
  int leg_[2][3] = {{-1, -1, -1}, {-1, -1, -1}};
  Spring hand_[2], dir_[2];
  float twist_ = 0, lean_ = 0;
  Vec3 freeEdge_{0, 1, 0};  // the free sword's edge plane: across the way it last moved
  bool first_ = true;
};

}  // namespace loop::anim
