#include "engine/anim/reach.h"

#include <algorithm>
#include <cmath>

#include "engine/anim/clip.h"
#include "engine/anim/skeleton.h"

namespace loop::anim {

Vec3 turnOf(const Bone& b, const Quat& local) { return bendSideTwistFromTurn(b.rest.rotation.conjugate() * local); }
Quat localFrom(const Bone& b, Vec3 bst) { return (b.rest.rotation * turnFromBendSideTwist(bst)).normalized(); }

float pastLimits(const Bone& b, Vec3 t) {
  if (b.free) return 0;
  float past = 0;
  for (int k = 0; k < 3; ++k) past += std::max(0.0f, std::max(b.lo[k] - t[k], t[k] - b.hi[k]));
  return past + std::max(0.0f, std::sqrt(t.x * t.x + t.y * t.y) - kMostSwing);
}

bool makeLimb(const Skeleton& s, const std::vector<Transform>& restLocal, const char* upper, const char* lower, const char* end, Limb& out) {
  out.upper = s.find(upper), out.lower = s.find(lower), out.end = s.find(end);
  if (out.upper < 0 || out.lower < 0 || out.end < 0) return false;
  const Bone& lb = s.bones[static_cast<size_t>(out.lower)];
  out.l1 = length(restLocal[static_cast<size_t>(out.lower)].position);
  out.l2 = length(restLocal[static_cast<size_t>(out.end)].position);
  // how far the hinge is folded at rest: the lower's length against the upper's, round the lower's own hinge
  const Quat& lr = lb.rest.rotation;
  const Vec3 h = lr.rotate({1, 0, 0}), y0 = lr.rotate({0, 1, 0});
  Vec3 a = Vec3(0, 1, 0) - h * h.y;
  a = lengthSq(a) > 1e-8f ? normalize(a) : Vec3(0, 1, 0);
  out.restFold = std::atan2(dot(cross(a, y0), h), dot(a, y0));
  out.least = std::max(0.04f, out.restFold + lb.lo.x);
  out.most = std::min(kPi - 0.08f, out.restFold + lb.hi.x);
  return out.l1 > 1e-4f && out.l2 > 1e-4f;
}

namespace {
float segmentDistance(Vec3 p, Vec3 a, Vec3 b) {
  const Vec3 ab = b - a;
  const float t = lengthSq(ab) > 1e-10f ? std::clamp(dot(p - a, ab) / lengthSq(ab), 0.0f, 1.0f) : 0.0f;
  return length(p - (a + ab * t));
}
}  // namespace

LimbAnswer reachLimb(const Skeleton& s, const Limb& limb, const Quat& parent, Vec3 root, Vec3 target, Vec3 want, const std::vector<Keepout>& keepout,
                     float limbRadius) {
  LimbAnswer ans;
  const Bone& ub = s.bones[static_cast<size_t>(limb.upper)];
  const Bone& lb = s.bones[static_cast<size_t>(limb.lower)];
  const float l1 = limb.l1, l2 = limb.l2;
  // ---- how far: never further than the limb is long, easing in over its last few centimetres
  Vec3 d = target - root;
  float dist = length(d);
  const Vec3 n = dist > 1e-6f ? d / dist : Vec3(0, -1, 0);
  const float far = std::sqrt(l1 * l1 + l2 * l2 + 2 * l1 * l2 * std::cos(limb.least));
  const float near = std::sqrt(std::max(1e-8f, l1 * l1 + l2 * l2 + 2 * l1 * l2 * std::cos(limb.most)));
  const float soft = 0.04f * far, start = far - soft;
  ans.reached = dist <= far && dist >= near;
  if (dist > start) dist = start + soft * (1 - std::exp(-(dist - start) / soft));
  dist = std::max(dist, near);
  const float fold = std::acos(std::clamp((dist * dist - l1 * l1 - l2 * l2) / (2 * l1 * l2), -1.0f, 1.0f));
  const float atRoot = std::acos(std::clamp((l1 * l1 + dist * dist - l2 * l2) / (2 * l1 * dist), -1.0f, 1.0f));
  const Vec3 end = root + n * dist;
  // ---- the hinge as the upper bone sees it: the lower's length folded `fold` from the upper's
  const Quat bendLower = Quat::axisAngle({1, 0, 0}, fold - limb.restFold);
  const Quat lowerLocal = lb.rest.rotation * bendLower;
  const Vec3 a1(0, 1, 0);
  Vec3 yb = lowerLocal.rotate({0, 1, 0});
  Vec3 a2 = yb - a1 * dot(a1, yb);
  a2 = lengthSq(a2) > 1e-10f ? normalize(a2) : lowerLocal.rotate({0, 0, 1});
  const Quat localAxes = quatFromAxes(a1, a2, cross(a1, a2)).conjugate();
  // ---- round the line from root to end: the side the middle joint would like
  Vec3 u = want - root;
  u = u - n * dot(u, n);
  if (lengthSq(u) < 1e-8f) u = std::fabs(n.y) < 0.9f ? cross(n, Vec3(0, 1, 0)) : cross(n, Vec3(1, 0, 0));
  u = normalize(u);
  const Vec3 v = cross(n, u);
  const Quat parentInv = parent.conjugate();
  auto at = [&](float phi, LimbAnswer& out) {
    const Vec3 side = u * std::cos(phi) + v * std::sin(phi);
    const Vec3 mid = root + (n * std::cos(atRoot) + side * std::sin(atRoot)) * l1;
    const Vec3 w1 = normalize(mid - root);
    Vec3 w2 = normalize(end - mid);
    w2 = w2 - w1 * dot(w1, w2);
    w2 = lengthSq(w2) > 1e-10f ? normalize(w2) : side * -1.0f;
    const Quat upper = (quatFromAxes(w1, w2, cross(w1, w2)) * localAxes).normalized();
    out.upper = upper;
    out.lower = (upper * lowerLocal).normalized();
    out.mid = mid, out.end = end;
    out.pastLimits = pastLimits(ub, turnOf(ub, parentInv * upper));
    float inside = 0;
    for (const Keepout& k : keepout)
      for (Vec3 p : {mid, (mid + end) * 0.5f, (mid + root) * 0.5f}) inside += std::max(0.0f, k.r + limbRadius - segmentDistance(p, k.a, k.b));
    // past the joint's range counts most, then going into the body, then straying from where it was wanted
    return out.pastLimits + inside * 12.0f + 0.12f * (1 - std::cos(phi));
  };
  // look all round in steps, then close in on the best
  float best = 0, bestCost = kInf;
  LimbAnswer tryIt;
  for (int i = 0; i < 36; ++i) {
    const float phi = (i < 18 ? i : i - 36) * (kPi / 18);
    const float c = at(phi, tryIt);
    if (c < bestCost - 1e-6f) bestCost = c, best = phi;
  }
  float lo = best - kPi / 18, hi = best + kPi / 18;
  for (int it = 0; it < 12; ++it) {
    const float m1 = lo + (hi - lo) * 0.382f, m2 = lo + (hi - lo) * 0.618f;
    if (at(m1, tryIt) <= at(m2, tryIt)) hi = m2;
    else lo = m1;
  }
  const float mid = (lo + hi) * 0.5f;
  if (at(mid, tryIt) <= bestCost) best = mid;
  at(best, ans);
  if (ans.pastLimits > 0.005f) {
    // nowhere round the line is the shoulder inside its range: it stops at its limit, and the lower bone
    // folds toward the point as far as its hinge lets it (the hand falls short, nothing stretches)
    ans.upper = (parent * localFrom(ub, heldToLimits(ub, turnOf(ub, parentInv * ans.upper)))).normalized();
    ans.mid = root + ans.upper.rotate({0, l1, 0});
    const Vec3 h = lb.rest.rotation.rotate({1, 0, 0}), y0 = lb.rest.rotation.rotate({0, 1, 0});
    Vec3 want2 = ans.upper.conjugate().rotate(target - ans.mid);
    want2 = want2 - h * dot(want2, h);
    float bend = 0;
    if (lengthSq(want2) > 1e-10f) bend = std::atan2(dot(cross(y0, normalize(want2)), h), dot(y0, normalize(want2)));
    bend = std::clamp(bend, limb.least - limb.restFold, limb.most - limb.restFold);
    ans.lower = (ans.upper * lb.rest.rotation * Quat::axisAngle({1, 0, 0}, bend)).normalized();
    ans.end = ans.mid + ans.lower.rotate({0, l2, 0});
    ans.pastLimits = pastLimits(ub, turnOf(ub, parentInv * ans.upper));
    ans.reached = false;
    return ans;
  }
  return ans;
}

Vec3 shareTurn(const Skeleton& s, const std::vector<int>& chain, Vec3 turn, std::vector<Vec3>& share) {
  share.assign(chain.size(), Vec3(0));
  Vec3 left(0);
  for (int k = 0; k < 3; ++k) {
    float room = 0;
    for (int b : chain) room += turn[k] >= 0 ? std::max(0.0f, s.bones[static_cast<size_t>(b)].hi[k]) : std::min(0.0f, s.bones[static_cast<size_t>(b)].lo[k]);
    if (std::fabs(room) < 1e-6f) {
      left[k] = turn[k];
      continue;
    }
    const float part = std::clamp(turn[k] / room, 0.0f, 1.0f);
    for (size_t i = 0; i < chain.size(); ++i) {
      const Bone& b = s.bones[static_cast<size_t>(chain[i])];
      share[i][k] = part * (turn[k] >= 0 ? std::max(0.0f, b.hi[k]) : std::min(0.0f, b.lo[k]));
    }
    left[k] = turn[k] - part * room;
  }
  return left;
}

}  // namespace loop::anim
