// A person's fighting moves (moves.h).
#include "engine/anim/moves.h"
#include "engine/anim/skeleton.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace loop::anim {
namespace {

float clamp01(float x) { return std::clamp(x, 0.0f, 1.0f); }
float smooth(float x) {
  x = clamp01(x);
  return x * x * (3 - 2 * x);
}
float easeOut(float x) {
  x = clamp01(x);
  float i = 1 - x;
  return 1 - i * i * i;
}
Vec3 nlerp(Vec3 a, Vec3 b, float t) {
  Vec3 v = vlerp(a, b, t);
  return lengthSq(v) > 1e-8f ? normalize(v) : b;
}
Vec3 about(Vec3 p, Vec3 centre, const Quat& q) { return centre + q.rotate(p - centre); }

}  // namespace

void Moves::apply(std::vector<Transform>& joints, const Skeleton& s, const Act& a, float facing, float dt) {
  if (!ready_) {
    pelvis_ = s.find("pelvis"), spine_ = s.find("spine"), chest_ = s.find("chest"), neck_ = s.find("neck"), head_ = s.find("head");
    const char* armNames[3] = {"shoulder", "elbow", "wrist"};
    const char* legNames[3] = {"hip", "knee", "ankle"};
    for (int side = 0; side < 2; ++side)
      for (int i = 0; i < 3; ++i) {
        std::string pre = side == 0 ? "right " : "left ";
        arm_[side][i] = s.find(pre + armNames[i]);
        leg_[side][i] = s.find(pre + legNames[i]);
      }
    ready_ = true;
  }
  if (pelvis_ < 0 || chest_ < 0 || spine_ < 0 || arm_[0][2] < 0 || arm_[1][2] < 0) return;  // not a person's skeleton
  const Vec3 up{0, 1, 0}, f{std::sin(facing), 0, -std::cos(facing)}, r{std::cos(facing), 0, std::sin(facing)};
  const Vec3 pel = joints[static_cast<size_t>(pelvis_)].position;
  const Vec3 P = (joints[static_cast<size_t>(chest_)].position + joints[static_cast<size_t>(spine_)].position) * 0.5f;
  const float k = std::max(0.3f, length(joints[static_cast<size_t>(chest_)].position - pel) / 0.32f);  // the body's size against 1.75 m
  const float reachOut = 0.5f * k;

  // ---- where each hand wants to be, and which way its blade points
  const Vec3 guardHand[2] = {P + r * (0.2f * k) + f * (0.3f * k) - up * (0.05f * k), P - r * (0.2f * k) + f * (0.3f * k) - up * (0.05f * k)};
  const Vec3 guardDir[2] = {normalize(f * 0.7f + up * 0.65f - r * 0.15f), normalize(f * 0.7f + up * 0.65f + r * 0.15f)};
  Vec3 want[2] = {guardHand[0], guardHand[1]}, wantDir[2] = {guardDir[0], guardDir[1]};
  Vec3 planeNormal[2] = {up, up};
  float twist = 0, lean = 0, spin = 0;
  bool cutting = false;
  const float len = a.windup + a.active + a.recovery;
  const float s0 = a.windup * 0.8f, s1 = a.windup + a.active + a.recovery * 0.25f;
  if (a.block) {
    want[0] = P + f * (0.38f * k) + up * (0.12f * k) + r * (0.02f * k);
    wantDir[0] = normalize(-r * 0.85f + up * 0.5f + f * 0.1f);
    want[1] = a.hands == 3 ? P + f * (0.36f * k) + up * (0.08f * k) - r * (0.04f * k) : P + f * (0.3f * k) - r * (0.12f * k) + up * (0.15f * k);
    wantDir[1] = normalize(r * 0.85f + up * 0.5f + f * 0.1f);
    planeNormal[0] = planeNormal[1] = f;
    lean = 0.04f;
  } else if (a.free) {
    // the free sword: the hand round a sphere about the shoulders, where the aim says; the blade points on out
    const float yaw = radians(std::clamp(a.aimYaw, -110.0f, 130.0f)), pitch = radians(std::clamp(a.aimPitch, -60.0f, 85.0f));
    const Vec3 out = normalize(f * (std::cos(pitch) * std::cos(yaw)) + r * (std::cos(pitch) * std::sin(yaw)) + up * std::sin(pitch));
    want[0] = P + up * (0.14f * k) + out * (reachOut * 1.05f);
    wantDir[0] = normalize(out + up * 0.06f);
    twist = std::clamp(yaw * 0.35f, -0.6f, 0.6f);
    lean = 0.06f * std::sin(pitch);
    cutting = true;
  } else if (a.kind == Act::kSwing && len > 0) {
    const float t = a.t;
    for (int side = 0; side < (a.hands == 3 ? 2 : 1); ++side) {
      // the second blade of a pair cuts the mirrored arc, half a strike later
      const float mirror = side == 0 ? 1.0f : -1.0f;
      const float delay = side == 0 ? 0.0f : (s1 - s0) / std::max(2, a.strikes * 2);
      const float ts = t - delay;
      Vec3 sideAxis = r * std::cos(radians(a.tilt)) + up * std::sin(radians(a.tilt));
      if (side == 1) sideAxis = -r * std::cos(radians(a.tilt)) + up * std::sin(radians(a.tilt));
      auto along = [&](float deg) {
        float th = radians(deg);
        return normalize(f * std::cos(th) + sideAxis * std::sin(th));
      };
      planeNormal[side] = normalize(cross(f, sideAxis));
      if (a.thrust) {
        Vec3 back = P + r * (0.22f * k * mirror) + f * (0.02f * k) + up * (0.02f * k);
        Vec3 out = P + r * (0.1f * k * mirror) + f * (0.62f * k) + up * (0.05f * k);
        if (ts < s0) want[side] = vlerp(guardHand[side], back, smooth(ts / s0)), twist = 0.3f * smooth(ts / s0) * mirror;
        else if (ts < s1) {
          float e = easeOut((ts - s0) / (s1 - s0));
          want[side] = vlerp(back, out, e), twist = (0.3f - 0.5f * e) * mirror, lean = 0.1f * std::sin(kPi * e);
          cutting = true;
        } else {
          float e = smooth((ts - s1) / std::max(len - s1, 1e-3f));
          want[side] = vlerp(out, guardHand[side], e), twist = -0.2f * mirror * (1 - e);
        }
        wantDir[side] = normalize(f - up * 0.04f);
        planeNormal[side] = up;
        continue;
      }
      if (a.all) {
        // a spin: both arms out, the whole body turns once through the window
        want[side] = P + r * (reachOut * 1.1f * mirror) + f * (0.1f * k);
        wantDir[side] = normalize(r * mirror + f * 0.2f);
        spin = kTwoPi * smooth((t - s0) / std::max(s1 - s0, 1e-3f));
        cutting = t >= s0 && t < s1;
        continue;
      }
      if (a.fromHand && side == 0) {
        // a drawn stroke: from the hand where it is, on round the body the way the stroke went
        auto world = [&](Vec3 l) { return r * l.x + up * l.y + f * l.z; };
        const Vec3 C = P + up * (0.14f * k);
        const float radius = reachOut * 1.05f;
        if (!wasSwing_ || t < lastT_) {
          Vec3 h = hand_[0].value - C;
          h = lengthSq(h) > 1e-8f ? normalize(h) : f;
          const Vec3 hl{dot(h, r), dot(h, up), dot(h, f)};
          Vec3 m{std::cos(radians(a.tilt)), std::sin(radians(a.tilt)), 0};
          m = m - hl * dot(m, hl);
          if (lengthSq(m) < 1e-4f) m = Vec3(0, 0, 1) - hl * hl.z;  // the hand already points the way: cut forward
          if (lengthSq(m) < 1e-4f) m = Vec3(1, 0, 0);
          m = normalize(m);
          // as far as it goes before it heads behind the body or down into the legs
          float sweep = 0, z = hl.z, y = hl.y;
          while (sweep < std::max(40.0f, a.to - a.from)) {
            const float th = radians(sweep + 5);
            const Vec3 d = hl * std::cos(th) + m * std::sin(th);
            if ((d.z < -0.25f && d.z < z) || (d.y < -0.8f && d.y < y)) break;
            z = d.z, y = d.y, sweep += 5;
          }
          cutFrom_ = hl, cutWay_ = m, cutSweep_ = std::max(sweep, 35.0f);
        }
        auto along = [&](float deg) {
          const float th = radians(deg);
          return world(cutFrom_ * std::cos(th) + cutWay_ * std::sin(th));
        };
        float th = cutSweep_, back = 0;  // back: how far it has gone back to the guard
        if (ts < s0) {
          const float u = clamp01(ts / std::max(s0, 1e-3f));
          th = cutSweep_ * 0.08f * u * u;  // getting going
        } else if (ts < s1) {
          const float e = easeOut((ts - s0) / (s1 - s0));
          th = cutSweep_ * (0.08f + 0.92f * e);
          lean = 0.12f * std::sin(kPi * e);
          cutting = true;
        } else {
          const float e = smooth((ts - s1) / std::max(len - s1, 1e-3f));
          if (a.holding) th = cutSweep_ - 8 * e;  // it settles where the cut ended
          else back = e;
          lean = 0.06f * (1 - e);
        }
        const Vec3 d = along(th);
        want[0] = vlerp(C + d * radius, guardHand[0], back);
        wantDir[0] = nlerp(normalize(d + up * 0.06f), guardDir[0], back);
        twist = std::clamp(std::atan2(dot(d, r), dot(d, f)) * 0.35f, -0.6f, 0.6f) * (1 - back);
        planeNormal[0] = normalize(cross(world(cutFrom_), world(cutWay_)));
        continue;
      }
      const float from = a.from, to = a.to;
      const float twistK = std::cos(radians(a.tilt));  // the body turns into a flat cut, not into a chop
      Vec3 start = P + along(from) * reachOut + up * (0.05f * k);
      if (ts < s0) {
        float e = smooth(ts / std::max(s0, 1e-3f));
        want[side] = vlerp(guardHand[side], start, e);
        wantDir[side] = nlerp(guardDir[side], along(from), e);
        if (side == 0) twist = radians(from) * 0.3f * e * twistK, lean = -0.04f * e;
      } else if (ts < s1) {
        // two strikes in one window go there and back
        int n = std::max(1, a.strikes);
        float seg = clamp01((ts - s0) / (s1 - s0)) * n;
        int j = std::min(n - 1, static_cast<int>(seg));
        float e = easeOut(seg - j);
        float ang = j % 2 == 0 ? from + (to - from) * e : to + (from - to) * e;
        want[side] = P + along(ang) * reachOut;
        wantDir[side] = along(ang);
        if (side == 0) twist = radians(ang) * 0.3f * twistK, lean = 0.12f * std::sin(kPi * e);
        cutting = true;
      } else {
        float e = smooth((ts - s1) / std::max(len - s1, 1e-3f));
        float last = std::max(1, a.strikes) % 2 == 1 ? to : from;
        want[side] = vlerp(P + along(last) * reachOut, guardHand[side], e);
        wantDir[side] = nlerp(along(last), guardDir[side], e);
        if (side == 0) twist = radians(last) * 0.3f * (1 - e) * twistK, lean = 0.06f * (1 - e);
      }
    }
  }

  // ---- the hands follow on springs: quick through a cut, softer otherwise (the free sword: quick, never jumping)
  const float halfLife = a.free ? 0.02f : cutting ? 0.012f : 0.05f;
  for (int side = 0; side < 2; ++side) {
    if (first_) hand_[side].value = want[side], dir_[side].value = wantDir[side], hand_[side].velocity = dir_[side].velocity = Vec3(0);
    hand_[side].update(want[side], halfLife, dt);
    dir_[side].update(wantDir[side], halfLife, dt);
  }
  first_ = false;
  wasSwing_ = a.kind == Act::kSwing && !a.free && !a.block, lastT_ = a.t;
  {
    // the sword hand as an aim round the shoulders (the free sword's sphere)
    const Vec3 d = hand_[0].value - (P + up * (0.14f * k));
    const float fz = dot(d, f), rx = dot(d, r), uy = dot(d, up);
    handAim = Vec2(std::clamp(degrees(std::atan2(rx, fz)), -110.0f, 130.0f),
                   std::clamp(degrees(std::atan2(uy, std::sqrt(fz * fz + rx * rx))), -60.0f, 85.0f));
  }
  if (a.free) {
    // the edge leads: the blade's flat lies across the way it moves (kept while it is still)
    const Vec3 y = lengthSq(dir_[0].value) > 1e-6f ? normalize(dir_[0].value) : wantDir[0];
    const Vec3 across = cross(y, dir_[0].velocity);
    if (length(dir_[0].velocity) > 1.0f && lengthSq(across) > 1e-6f) freeEdge_ = normalize(across);
    planeNormal[0] = freeEdge_;
  }

  // ---- the body turns into the swing, leans into the cut, rocks back from a hit
  twist_ += (twist - twist_) * (1 - std::exp(-30 * dt));
  lean_ += (lean - lean_) * (1 - std::exp(-20 * dt));
  if (a.drawn || a.block) {
    Quat q = Quat::axisAngle(up, -twist_) * Quat::axisAngle(r, -lean_ + 0.3f * a.flinch);
    for (int j : {spine_, chest_, neck_, head_, arm_[0][0], arm_[0][1], arm_[0][2], arm_[1][0], arm_[1][1], arm_[1][2]}) {
      if (j < 0) continue;
      Transform& t = joints[static_cast<size_t>(j)];
      t.position = about(t.position, pel, q);
      t.rotation = q * t.rotation;
    }
  } else if (a.flinch > 0) {
    Quat q = Quat::axisAngle(r, 0.3f * a.flinch);
    for (int j : {spine_, chest_, neck_, head_, arm_[0][0], arm_[0][1], arm_[0][2], arm_[1][0], arm_[1][1], arm_[1][2]}) {
      if (j < 0) continue;
      Transform& t = joints[static_cast<size_t>(j)];
      t.position = about(t.position, pel, q);
      t.rotation = q * t.rotation;
    }
  }

  // ---- the arms reach their hands (two-bone IK); elbows down and out
  Vec3 handAt[2] = {hand_[0].value, hand_[1].value};
  Vec3 bladeDir[2] = {lengthSq(dir_[0].value) > 1e-6f ? normalize(dir_[0].value) : guardDir[0],
                      lengthSq(dir_[1].value) > 1e-6f ? normalize(dir_[1].value) : guardDir[1]};
  if (a.hands == 2) handAt[1] = handAt[0] - bladeDir[0] * (0.13f * k);  // both hands on one grip
  bool reach[2] = {a.drawn || a.block, (a.drawn && a.hands >= 2) || a.block};
  for (int side = 0; side < 2; ++side) {
    if (!reach[side]) continue;
    Transform& sh = joints[static_cast<size_t>(arm_[side][0])];
    Transform& el = joints[static_cast<size_t>(arm_[side][1])];
    Transform& wr = joints[static_cast<size_t>(arm_[side][2])];
    Vec3 out = side == 0 ? r : -r;
    Vec3 pole = sh.position + (out * 0.6f - up * 0.7f - f * 0.25f);
    Vec3 end;
    Vec3 elbow = solveTwoBone(sh.position, el.position, wr.position, handAt[side], pole, end);
    el.position = elbow, wr.position = end;
    el.rotation = Quat::fromTo({0, 1, 0}, normalize(end - elbow));
    wr.rotation = el.rotation;
  }

  // ---- the blades: in the hand (the grip just past the wrist), or on the back
  for (int side = 0; side < 2; ++side) {
    Vec3 y = bladeDir[side];
    Vec3 z = cross(planeNormal[side], y);
    if (lengthSq(z) < 1e-6f) z = cross(up, y);
    if (lengthSq(z) < 1e-6f) z = f;
    z = normalize(z);
    Vec3 x = normalize(cross(y, z));
    z = cross(x, y);
    Transform w;
    if (reach[side] || (side == 0 && a.drawn)) {
      Vec3 wrist = joints[static_cast<size_t>(arm_[side][2])].position;
      w.position = wrist + y * (0.05f * k);
      w.rotation = quatFromAxes(x, y, z);
    } else {
      // sheathed across the back, the grip over the shoulder on its side
      const Vec3 chest = joints[static_cast<size_t>(chest_)].position;
      Vec3 sideOut = side == 0 ? r : -r;
      Vec3 by = normalize(-up * 0.8f - sideOut * 0.45f);
      Vec3 bz = f;
      Vec3 bx = normalize(cross(by, bz));
      bz = cross(bx, by);
      w.position = chest - f * (0.17f * k) + sideOut * (0.16f * k) + up * (0.16f * k);
      w.rotation = quatFromAxes(bx, by, bz);
    }
    weapon[side] = w;
  }

  // ---- whole-body moves: a spin, a roll, a fall
  auto turnAll = [&](const Quat& q, Vec3 centre, float curl) {
    for (Transform& t : joints) {
      Vec3 p = centre + (t.position - centre) * curl;
      t.position = about(p, centre, q);
      t.rotation = q * t.rotation;
    }
    for (Transform& w : weapon) {
      Vec3 p = centre + (w.position - centre) * curl;
      w.position = about(p, centre, q);
      w.rotation = q * w.rotation;
    }
  };
  float groundY = pel.y;
  for (int side = 0; side < 2; ++side)
    if (leg_[side][2] >= 0) groundY = std::min(groundY, joints[static_cast<size_t>(leg_[side][2])].position.y);
  if (spin != 0) turnAll(Quat::axisAngle(up, -spin), Vec3(pel.x, 0, pel.z), 1);
  if (a.kind == Act::kRoll && a.rollTime > 0) {
    float e = clamp01(a.t / a.rollTime);
    Vec3 dir = lengthSq(a.rollDir) > 1e-6f ? normalize(Vec3(a.rollDir.x, 0, a.rollDir.z)) : f;
    Vec3 axis = normalize(cross(up, dir));
    float curl = 1 - 0.38f * std::sin(kPi * e);
    Vec3 centre(pel.x, groundY + 0.5f * k * curl + 0.05f, pel.z);
    turnAll(Quat::axisAngle(axis, kTwoPi * smooth(e)), centre, curl);
  } else if (a.kind == Act::kDown) {
    // falls back like a weight, a small bounce, then still
    float fall = a.t < 0.5f ? (a.t / 0.5f) * (a.t / 0.5f) : 1 + 0.05f * std::exp(-(a.t - 0.5f) * 9) * std::sin((a.t - 0.5f) * 30);
    Vec3 feet(pel.x, groundY, pel.z);
    turnAll(Quat::axisAngle(r, 1.42f * fall), feet + f * (0.05f * k), 1);
  }
}

}  // namespace loop::anim
