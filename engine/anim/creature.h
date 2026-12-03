#pragma once
// A four-legged body (a boar, a wolf, a bear, a big cat): its shape in a few
// numbers, a gait worked out from how fast it goes (a walk, then a trot),
// feet set down on the ground, a head that bobs, a tail that sways, and the
// moments of a fight: a wind-up (it sinks back and lowers its head), the
// strike (it stretches into a lunge or a charge), a flinch, and a fall onto
// its side. The game kit says what it does (engine/game); this only shows it.
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

#include "engine/anim/anim.h"

namespace loop::anim {

struct CreatureShape {
  Vec3 body{0.55f, 0.5f, 1.1f};    // the trunk: width, height, length (metres)
  float legs = 0.4f;               // from the ground to the trunk's underside
  float legRadius = 0.07f;
  Vec3 head{0.36f, 0.34f, 0.42f};  // width, height, length
  float neck = 0.1f;               // from the trunk's front to the back of the head
  float headDrop = 0.05f;          // how far the head sits below the trunk's middle
  float tail = 0.3f;               // its length (0: none)
};

class Creature {
 public:
  explicit Creature(CreatureShape s = {});
  CreatureShape shape;
  Vec3 position{0};  // the ground under its middle
  float facing = 0;  // yaw, toward -z at 0
  float speed = 0;   // m/s over the ground, set by whatever moves it
  enum class Act : uint8_t { kNone, kWindup, kStrike, kRecover, kDown };
  Act act = Act::kNone;
  float actT = 0;    // seconds into the act
  float actLength = 0.5f;  // how long the act lasts (for the wind-up's sink and the strike's stretch)
  float flinch = 0;  // 0..1: it was just hit
  std::function<float(float x, float z)> ground;  // the floor's height (null: 0)
  std::function<void(int foot, Vec3 at, float strength)> onFootstep;

  void update(float dt);
  // Its parts, after update: the trunk and the head (centre and turn; drawn as
  // round shapes of the sizes above), and the limbs as lines from one point to
  // another (drawn as capsules): the neck, the tail, then each leg's upper and
  // lower part (front left, front right, back left, back right).
  Transform trunk, head;
  std::vector<std::pair<Vec3, Vec3>> limbs;  // neck, tail, 8 leg parts
  static constexpr int kLimbs = 10;

 private:
  float phase_ = 0, time_ = 0, walk_ = 0, down_ = 0, sink_ = 0, stretch_ = 0;
  Spring lean_;
};

}  // namespace loop::anim
