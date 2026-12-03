// A four-legged body (creature.h).
#include "engine/anim/creature.h"

#include <algorithm>
#include <cmath>

namespace loop::anim {
namespace {
float smooth01(float x) {
  x = std::clamp(x, 0.0f, 1.0f);
  return x * x * (3 - 2 * x);
}
}  // namespace

Creature::Creature(CreatureShape s) : shape(s) { limbs.resize(kLimbs); }

void Creature::update(float dt) {
  time_ += dt;
  const Vec3 up{0, 1, 0}, f{std::sin(facing), 0, -std::cos(facing)};
  const CreatureShape& sh = shape;
  const float size = sh.legs / 0.4f;
  // ---- the gait: a walk, then a trot as it speeds up; strides lengthen with speed
  walk_ += (smoothstep(0.05f, 0.5f, speed) - walk_) * (1 - std::exp(-8 * dt));
  float run = smoothstep(1.5f, 4.0f, speed);
  float stride = sh.legs * (2.0f + 1.6f * run) + sh.body.z * 0.25f;
  float before = phase_;
  phase_ += speed / std::max(stride, 0.3f) * dt;
  float ph = phase_ * kTwoPi;
  // ---- the fight's moments
  float sinkTo = act == Act::kWindup ? 1.0f : 0.0f, stretchTo = act == Act::kStrike ? 1.0f : 0.0f;
  sink_ += (sinkTo - sink_) * (1 - std::exp(-9 * dt));
  stretch_ += (stretchTo - stretch_) * (1 - std::exp(-16 * dt));
  if (act == Act::kDown) down_ = std::min(1.0f, down_ + dt / 0.45f);
  else down_ = std::max(0.0f, down_ - dt * 2);
  float fall = smooth01(down_);
  // ---- the trunk: bobs with the gait, leans into speed, sinks before a charge
  lean_.update(Vec3(-0.05f * run - 0.1f * sink_ - 0.06f * stretch_ + 0.22f * flinch, 0, 0), 0.06f, dt);
  float bob = walk_ * (0.015f + 0.025f * run) * std::cos(ph * 2) * size;
  float stand = sh.legs + sh.body.y * 0.5f + bob - sink_ * sh.legs * 0.16f;
  float lying = sh.body.x * 0.5f;
  float lift = stand + (lying - stand) * fall;
  Quat yaw = Quat::axisAngle(up, -facing);
  Quat body = yaw * Quat::axisAngle({1, 0, 0}, lean_.value.x * (1 - fall)) * Quat::axisAngle({0, 0, 1}, 1.5f * fall);
  trunk.position = position + up * lift + f * (stretch_ * 0.08f * size);
  trunk.rotation = body;
  // ---- the head: low before a charge, jerked up by a hit, nodding as it goes
  Vec3 headAt{0, sh.body.y * 0.25f - sh.headDrop - sink_ * 0.07f * size + 0.015f * std::sin(ph * 2) * walk_ * size,
              -(sh.body.z * 0.5f + sh.neck + sh.head.z * 0.42f)};
  head.position = trunk.position + body.rotate(headAt);
  head.rotation = body * Quat::axisAngle({1, 0, 0}, -0.35f * sink_ - 0.2f * stretch_ + 0.35f * flinch + 0.05f * std::sin(ph * 2) * walk_);
  limbs[0] = {trunk.position + body.rotate(Vec3(0, sh.body.y * 0.12f, -sh.body.z * 0.4f)), head.position + head.rotation.rotate(Vec3(0, 0, sh.head.z * 0.3f))};
  // ---- the tail sways (faster when it's angry)
  Vec3 tailFrom = trunk.position + body.rotate(Vec3(0, sh.body.y * 0.2f, sh.body.z * 0.48f));
  float sway = std::sin(time_ * (act == Act::kNone ? 2.5f : 7.0f)) * 0.5f;
  Vec3 tailDir = normalize(Vec3(std::sin(sway) * 0.6f, 0.25f - 0.5f * walk_ * (1 - run), 1));
  limbs[1] = {tailFrom, sh.tail > 0 ? tailFrom + body.rotate(tailDir) * sh.tail : tailFrom};
  // ---- the legs: two in step at a time, feet set down on the ground, knees the way an animal's go
  float upper = sh.legs * 0.6f, lower = sh.legs * 0.6f;
  for (int i = 0; i < 4; ++i) {
    bool front = i < 2, left = i % 2 == 0;
    Vec3 hipLocal{(left ? -1.0f : 1.0f) * sh.body.x * 0.3f, -sh.body.y * 0.3f, (front ? -1.0f : 1.0f) * sh.body.z * 0.3f};
    Vec3 hip = trunk.position + body.rotate(hipLocal);
    float legPh = ph + ((i == 0 || i == 3) ? 0.0f : kPi);
    float along = std::cos(legPh) * stride * 0.2f * walk_;
    if (i == 0) along += std::sin(time_ * 13) * 0.07f * size * sink_;  // pawing the ground before a charge
    float liftAmt = std::max(0.0f, std::sin(legPh)) * sh.legs * (0.22f + 0.15f * run) * walk_;
    Vec3 under = trunk.position + yaw.rotate(Vec3(hipLocal.x, 0, hipLocal.z));
    Vec3 foot{under.x + f.x * along, 0, under.z + f.z * along};
    foot.y = (ground ? ground(foot.x, foot.z) : position.y) + sh.legRadius + liftAmt;
    // lying down, the legs stick out stiffly
    Vec3 outDir = body.rotate(Vec3(0, -1, (front ? -0.25f : 0.25f)));
    foot = vlerp(foot, hip + normalize(outDir) * (sh.legs * 1.1f), fall);
    Vec3 down = normalize(foot - hip);
    if (lengthSq(down) < 1e-6f) down = Vec3(0, -1, 0);
    Vec3 mid = hip + down * upper, end = mid + down * lower;
    Vec3 pole = hip + f * (front ? -1.0f : 1.0f) * sh.legs;
    Vec3 tip;
    Vec3 knee = solveTwoBone(hip, mid, end, foot, pole, tip);
    limbs[2 + i * 2] = {hip, knee};
    limbs[3 + i * 2] = {knee, tip};
    // a hoof lands as its phase passes the bottom of its step
    if (onFootstep && walk_ > 0.3f && fall < 0.1f) {
      float a = std::fmod(before + ((i == 0 || i == 3) ? 0.0f : 0.5f), 1.0f), b = std::fmod(phase_ + ((i == 0 || i == 3) ? 0.0f : 0.5f), 1.0f);
      if (a < 0.5f && b >= 0.5f) onFootstep(i, Vec3(foot.x, foot.y - sh.legRadius, foot.z), std::clamp(speed / 4, 0.2f, 1.0f));
    }
  }
  actT += dt;
  flinch = std::max(0.0f, flinch - dt * 4);
}

}  // namespace loop::anim
