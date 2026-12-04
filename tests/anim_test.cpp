#include "engine/anim/anim.h"
#include "engine/anim/moves.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::anim;

TEST(anim_two_bone_ik_reaches) {
  Vec3 root{0, 1, 0}, mid{0, 0.5f, 0}, end{0, 0, 0};
  Vec3 target{0.3f, 0.3f, 0.2f}, newEnd;
  Vec3 knee = solveTwoBone(root, mid, end, target, {0, 0.5f, 1}, newEnd);
  CHECK_NEAR(length(newEnd - target), 0, 1e-4);
  CHECK_NEAR(length(knee - root), 0.5, 1e-4);
  CHECK_NEAR(length(newEnd - knee), 0.5, 1e-4);
  CHECK(knee.z > 0);  // bends toward the pole
  // out of reach: stretches toward it
  solveTwoBone(root, mid, end, {0, -5, 0}, {0, 0.5f, 1}, newEnd);
  CHECK_NEAR(newEnd.y, 0, 1e-3);
}

TEST(anim_fabrik_keeps_lengths) {
  std::vector<Vec3> p = {{0, 0, 0}, {0, 1, 0}, {0, 2, 0}, {0, 3, 0}};
  solveFabrik(p, {1.5f, 1.5f, 0.5f});
  CHECK_NEAR(length(p.back() - Vec3(1.5f, 1.5f, 0.5f)), 0, 1e-3);
  for (size_t i = 0; i + 1 < p.size(); ++i) CHECK_NEAR(length(p[i + 1] - p[i]), 1, 1e-3);
  CHECK(p[0] == Vec3(0, 0, 0));
}

TEST(anim_spring_settles_without_overshoot) {
  Spring s;
  float maxV = 0;
  for (int i = 0; i < 240; ++i) {
    s.update({1, 0, 0}, 0.1f, 1.0f / 60);
    maxV = std::max(maxV, s.value.x);
  }
  CHECK_NEAR(s.value.x, 1, 1e-3);
  CHECK(maxV <= 1.0001f);
}

TEST(anim_person_walks_with_planted_feet) {
  Skeleton s = humanSkeleton(1.8f);
  CHECK(s.bones.size() == 17);
  Animator a(s);
  int steps = 0;
  a.onFootstep = [&](int, Vec3, float) { ++steps; };
  a.velocity = {0, 0, -1.4f};  // a normal walk
  float lowestAnkle = 10, highestAnkle = -10;
  for (int i = 0; i < 600; ++i) {
    a.update(1.0f / 60);
    if (i > 120) {
      auto w = a.world();
      for (const char* n : {"left ankle", "right ankle"}) {
        float y = w[s.find(n)].position.y;
        lowestAnkle = std::min(lowestAnkle, y), highestAnkle = std::max(highestAnkle, y);
      }
      for (auto& t : w) CHECK(isFinite(t.position));
    }
  }
  CHECK_NEAR(a.position.z, -1.4 * 10, 0.5);
  CHECK(lowestAnkle > 0.0f && lowestAnkle < 0.15f);  // feet reach the ground
  CHECK(highestAnkle - lowestAnkle > 0.04f);        // and lift when stepping
  // about two steps per stride length; 14 m at ~0.7 m a step
  CHECK(steps > 12 && steps < 30);
  // standing still: breathing only, feet stay down
  a.velocity = Vec3(0);
  for (int i = 0; i < 240; ++i) a.update(1.0f / 60);
  auto w = a.world();
  CHECK(w[s.find("left ankle")].position.y < 0.15f);
}

TEST(anim_person_looks_at_things) {
  Skeleton s = humanSkeleton();
  Animator a(s);
  a.looking = true;
  a.lookAt = {3, 1.6f, 0};  // off to the right
  for (int i = 0; i < 180; ++i) a.update(1.0f / 60);
  auto w = a.world();
  Vec3 faceDir = w[s.find("head")].rotation.rotate({0, 0, -1});
  CHECK(faceDir.x > 0.5f);
}

TEST(anim_a_drawn_cut_starts_where_the_hand_is_and_goes_the_way_drawn) {
  // the owner's word: the swing starts from where the hand is, not from a set pose
  Skeleton s = humanSkeleton();
  Animator body(s);
  body.update(1.0f / 60);
  for (float tilt : {180.0f, -90.0f}) {  // drawn to the left; drawn down
    Moves m;
    Act act;
    act.free = true, act.aimYaw = 70, act.aimPitch = 40;  // held out up to the right
    for (int i = 0; i < 60; ++i) {
      auto w = body.world();
      m.apply(w, s, act, 0, 1.0f / 60);
    }
    CHECK(std::fabs(m.handAim.x - 70) < 4 && std::fabs(m.handAim.y - 40) < 4);  // the hand reports where it is
    const Vec3 held = m.weapon[0].position;
    act = Act();
    act.kind = Act::kSwing, act.fromHand = true, act.holding = true, act.tilt = tilt, act.from = -70, act.to = 60;
    act.windup = 0.07f, act.active = 0.11f, act.recovery = 0.25f;
    Vec3 end(0);
    float strayed = 0;  // the farthest the hand goes from where it was held while the cut gets going
    for (int i = 0; i * (1.0f / 60) < act.windup + act.active + act.recovery; ++i) {
      act.t = static_cast<float>(i) / 60;
      auto w = body.world();
      m.apply(w, s, act, 0, 1.0f / 60);
      if (act.t < act.windup * 0.8f) strayed = std::max(strayed, length(m.weapon[0].position - held));
      if (act.t <= act.windup + act.active) end = m.weapon[0].position;
    }
    CHECK(strayed < 0.1f);  // no jump to a wind-up
    if (tilt > 0) CHECK(end.x < held.x - 0.3f);  // on round to the left
    else CHECK(end.y < held.y - 0.3f);           // down
  }
}

TEST(anim_free_sword_goes_where_it_is_steered) {
  Skeleton s = humanSkeleton();
  Animator body(s);
  body.update(1.0f / 60);
  float x[2] = {0, 0};
  int at = 0;
  for (float yaw : {100.0f, -90.0f}) {
    Moves m;
    Act act;
    act.free = true, act.aimYaw = yaw, act.aimPitch = 10;
    for (int i = 0; i < 60; ++i) {
      auto w = body.world();
      m.apply(w, s, act, 0, 1.0f / 60);
    }
    x[at++] = m.weapon[0].position.x;
  }
  CHECK(x[0] > 0.35f);         // out to the right
  CHECK(x[1] < x[0] - 0.4f);   // swung round across the body
}
