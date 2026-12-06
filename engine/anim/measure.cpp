// The measuring wall (anim/measure.h). Targets are an average adult man's, as shares of height: the joint
// heights and segment lengths of Drillis and Contini (1966, as given in Winter's Biomechanics), and the
// breadths and depths of the US Army's ANSUR II survey (2012, public domain), rounded. They are averages, not
// rules: each has a reach about one spread of real people wide.
#include "engine/anim/measure.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace loop::anim {

const Measure* Proportions::find(const std::string& name) const {
  for (const Measure& m : items)
    if (m.name == name) return &m;
  return nullptr;
}

namespace {
constexpr float kNone = 1e9f;

// Where the skin crosses a plane: each triangle edge that passes through it gives a point. Read off slices
// instead of the skin's own points, a measure doesn't depend on how fine the skin is cut.
std::vector<Vec3> slice(const Mesh& m, int axis, float at) {
  std::vector<Vec3> out;
  for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
    const Vec3 v[3] = {m.positions[m.indices[t]], m.positions[m.indices[t + 1]], m.positions[m.indices[t + 2]]};
    for (int e = 0; e < 3; ++e) {
      const Vec3 a = v[e], b = v[(e + 1) % 3];
      const float da = a[axis] - at, db = b[axis] - at;
      if (std::fabs(da) < 1e-6f && std::fabs(db) < 1e-6f) {
        // an edge lying in the plane (the body's middle line): the skin there is the edge itself
        const int n = 1 + static_cast<int>(length(b - a) / 0.004f);
        for (int i = 0; i < n; ++i) out.push_back(a + (b - a) * (static_cast<float>(i) / static_cast<float>(n)));
      } else if ((da < 0) != (db < 0)) {
        out.push_back(a + (b - a) * (da / (da - db)));
      }
    }
  }
  return out;
}
// the skin's side view down the middle (where it crosses x = 0), and its cross-section at a height
std::vector<Vec3> profile(const Mesh& m) { return slice(m, 0, 0.0f); }
std::vector<Vec3> across(const Mesh& m, float y) { return slice(m, 1, y); }
// the front (least z) and back (most z) of the side view in a band of height
float frontIn(const std::vector<Vec3>& side, float lo, float hi) {
  float z = kNone;
  for (Vec3 p : side)
    if (p.y >= lo && p.y <= hi) z = std::min(z, p.z);
  return z;
}
float backIn(const std::vector<Vec3>& side, float lo, float hi) {
  float z = -kNone;
  for (Vec3 p : side)
    if (p.y >= lo && p.y <= hi) z = std::max(z, p.z);
  return z;
}
}  // namespace

Proportions measureBody(const Mesh& skin, const Skeleton& s) {
  Proportions out;
  if (skin.positions.empty()) return out;
  float H = 0;
  for (Vec3 p : skin.positions) H = std::max(H, p.y);
  out.stature = H;
  const std::vector<Transform> rest = Pose::rest(s).world(s, Transform());
  auto joint = [&](const char* n) {
    const int b = s.find(n);
    return b >= 0 ? rest[static_cast<size_t>(b)].position : Vec3(kNone);
  };
  auto add = [&](const char* name, const char* what, float metres, float target, float reach) {
    out.items.push_back({name, what, metres / H, target, reach});
  };
  const std::vector<Vec3> side = profile(skin);

  // the head: crown to the chin's underside (menton). The neck's front is where the side view's front is
  // furthest back between the chest and the chin; the chin is the lowest point above it that stands well
  // ahead of it. Where to look goes by the eyes (about halfway down the head, at any age): a child's chin
  // is far lower against its height than a grown man's.
  const Vec3 eye = joint("left_eye");
  const float above = H - eye.y, neckTop = eye.y - 0.9f * above;
  float neckFront = -kNone, neckY = neckTop - 0.045f * H;
  for (float y = neckTop - 0.09f * H; y < neckTop; y += 0.004f)
    if (const float f = frontIn(side, y, y + 0.004f); f < kNone && f > neckFront) neckFront = f, neckY = y;
  float menton = kNone;
  for (Vec3 p : side)
    if (p.y > neckY && p.y < eye.y - 0.3f * above && p.z < neckFront - 0.025f) menton = std::min(menton, p.y);
  add("head", "crown to chin (7.7 heads tall)", H - menton, 0.130f, 0.006f);
  add("eyes", "floor to the eyes", eye.y, 0.936f, 0.006f);
  add("eyes_in_head", "crown to eyes, a share of the head (eyes halfway)", (H - eye.y) / std::max(H - menton, 1e-3f) * H, 0.48f, 0.04f);
  float headLen = 0;
  for (float y = eye.y; y <= eye.y + 0.06f; y += 0.004f) headLen = std::max(headLen, backIn(side, y, y + 0.004f) - frontIn(side, y, y + 0.004f));
  add("head_length", "brow to the back of the head", headLen, 0.112f, 0.006f);
  float headBreadth = 0;
  for (float y = eye.y + 0.02f; y < H - 0.03f; y += 0.005f)
    for (Vec3 p : across(skin, y))
      if (std::fabs(p.x) < 0.13f) headBreadth = std::max(headBreadth, 2 * std::fabs(p.x));
  add("head_breadth", "the head's width above the ears", headBreadth, 0.087f, 0.005f);

  // the trunk: shoulder tops, then breadths and depths at the chest, the waist and the hips
  float acromion = 0;
  for (Vec3 p : slice(skin, 0, -H * 0.115f))
    if (p.y > H * 0.7f && p.y < H * 0.9f) acromion = std::max(acromion, p.y);
  add("shoulders", "floor to the top of the shoulder (acromion)", acromion, 0.818f, 0.010f);
  auto breadth = [&](float at) {
    float w = 0;
    for (Vec3 p : across(skin, H * at))
      if (std::fabs(p.x) < 0.22f) w = std::max(w, 2 * std::fabs(p.x));
    return w;
  };
  auto depth = [&](float at) { return backIn(side, H * at - 0.008f, H * at + 0.008f) - frontIn(side, H * at - 0.008f, H * at + 0.008f); };
  add("chest_breadth", "across the chest (nipple height)", breadth(0.72f), 0.184f, 0.012f);
  add("chest_depth", "front to back at the chest", depth(0.72f), 0.142f, 0.012f);
  add("waist_breadth", "across the waist (navel height)", breadth(0.60f), 0.177f, 0.015f);
  add("waist_depth", "front to back at the waist", depth(0.60f), 0.133f, 0.015f);
  float hips = 0;
  for (float at = 0.48f; at <= 0.56f; at += 0.005f) hips = std::max(hips, breadth(at));
  add("hip_breadth", "across the hips (the widest below the waist)", hips, 0.196f, 0.010f);
  float crotch = kNone;
  for (Vec3 p : side)
    if (p.y > H * 0.3f && p.y < H * 0.6f) crotch = std::min(crotch, p.y);
  add("crotch", "floor to the crotch", crotch, 0.475f, 0.012f);

  // the spine's bend, seen from the side: stand the back against a wall (shoulder blades and buttocks touch
  // it) and the small of the back stands off it by about a hand's thickness
  auto backMost = [&](float lo, float hi) {
    Vec2 best(0, -kNone);
    for (Vec3 p : side)
      if (p.y >= H * lo && p.y <= H * hi && p.z > best.y) best = Vec2(p.y, p.z);
    return best;
  };
  const Vec2 blades = backMost(0.70f, 0.80f), seat = backMost(0.44f, 0.56f);
  float gap = 0;
  for (float y = seat.x + 0.01f; y < blades.x - 0.01f; y += 0.005f) {
    const float z = backIn(side, y, y + 0.005f);
    if (z <= -kNone) continue;
    const float wall = seat.y + (blades.y - seat.y) * (y - seat.x) / std::max(blades.x - seat.x, 1e-3f);
    gap = std::max(gap, wall - z);
  }
  add("small_of_back", "the small of the back off a wall the blades and seat touch", gap, 0.025f, 0.008f);

  // the limbs: joint to joint, and the hand and foot to their tips
  add("upper_arm", "shoulder joint to elbow", length(joint("left_forearm") - joint("left_upper_arm")), 0.186f, 0.008f);
  add("forearm", "elbow to wrist", length(joint("left_hand") - joint("left_forearm")), 0.146f, 0.008f);
  const Vec3 wrist = joint("left_hand"), along = normalize(joint("left_hand") - joint("left_forearm"));
  float hand = 0;
  for (Vec3 p : skin.positions)
    if (length(p - wrist) < 0.3f) hand = std::max(hand, dot(p - wrist, along));
  add("hand", "wrist to the middle fingertip", hand, 0.108f, 0.006f);
  add("thigh", "hip joint to knee", length(joint("left_shin") - joint("left_thigh")), 0.245f, 0.010f);
  add("shin", "knee to ankle", length(joint("left_foot") - joint("left_shin")), 0.246f, 0.010f);
  float heel = -kNone, toe = -kNone;
  for (Vec3 p : skin.positions)
    if (p.y < 0.1f && p.x < -0.03f && p.x > -0.2f) heel = std::max(heel, p.z), toe = std::max(toe, -p.z);
  add("foot", "heel to the longest toe", heel + toe, 0.152f, 0.006f);
  return out;
}

std::string proportionReport(const Proportions& p) {
  std::string s;
  char line[200];
  std::snprintf(line, sizeof line, "%-14s %7s %7s %8s  %s\n", "measure", "ours", "real", "off cm", "");
  s += line;
  for (const Measure& m : p.items) {
    std::snprintf(line, sizeof line, "%-14s %7.3f %7.3f %+8.1f  %s%s\n", m.name.c_str(), m.value, m.target, (m.value - m.target) * p.stature * 100,
                  m.within() ? "ok   " : "OFF  ", m.what.c_str());
    s += line;
  }
  return s;
}

std::vector<Measure> measureDepths(const Skull& skull, const std::function<float(Vec3)>& skin) {
  const auto bone = boneField(skull);
  auto slope = [](const std::function<float(Vec3)>& f, Vec3 p, float h = 0.0005f) {
    return Vec3(f(p + Vec3(h, 0, 0)) - f(p - Vec3(h, 0, 0)), f(p + Vec3(0, h, 0)) - f(p - Vec3(0, h, 0)),
                f(p + Vec3(0, 0, h)) - f(p - Vec3(0, 0, h))) / (2 * h);
  };
  std::vector<Measure> out;
  for (const Depth& d : skull.depths) {
    if (d.name.empty() || d.at.x > 1e-4f) continue;
    // the way straight out of the bone there (its slope over a few millimetres round it: in a hollow, such as
    // between the brows or along the bite, the slope at a point turns every way), and the landmark brought
    // along it onto the bone's surface
    const Vec3 n = normalize(slope(bone, d.at, 0.006f));
    Vec3 p = d.at;
    for (int k = 0; k < 4; ++k) p = p - n * bone(p);
    const float way = skin(p) < 0 ? 1.0f : -1.0f;
    float lo = 0, hi = -1;
    for (float t = 0.0005f; t <= 0.05f; t += 0.0005f) {
      if ((skin(p + n * (way * t)) < 0) != (way > 0)) {
        hi = t;
        break;
      }
      lo = t;
    }
    Measure m;
    m.name = d.name, m.what = "flesh over the bone";
    m.target = d.depth, m.reach = std::max(0.002f, 0.25f * d.depth);
    if (hi < 0) {
      m.value = way * 0.05f;
    } else {
      for (int k = 0; k < 6; ++k) {
        const float mid = (lo + hi) / 2;
        ((skin(p + n * (way * mid)) < 0) == (way > 0) ? lo : hi) = mid;
      }
      m.value = way * (lo + hi) / 2;
    }
    out.push_back(m);
  }
  return out;
}

std::string depthReport(const std::vector<Measure>& depths) {
  std::string s;
  char line[200];
  std::snprintf(line, sizeof line, "%-20s %6s %6s %6s\n", "landmark", "ours", "real", "off mm");
  s += line;
  for (const Measure& m : depths) {
    const char* mark = m.within() ? "ok" : m.value < m.target ? "THIN" : "THICK";
    std::snprintf(line, sizeof line, "%-20s %6.1f %6.1f %+6.1f  %s\n", m.name.c_str(), m.value * 1000, m.target * 1000, (m.value - m.target) * 1000, mark);
    s += line;
  }
  return s;
}

}  // namespace loop::anim
