#include "engine/anim/body.h"

#include <algorithm>
#include <cmath>

#include "engine/anim/skeleton.h"
#include "engine/anim/skin.h"
#include "engine/geometry/field.h"
#include "engine/geometry/simplify.h"

namespace loop::anim {

namespace {

// ---------------------------------------------------------------- the flesh as a field
// One piece made ready: its frame (y along it, z toward the front, or up where it runs front to back),
// and the box it can matter in.
struct Piece {
  Vec3 a, x, y, z;
  float len, ra, rb, wide, deep, blend, shrink;
  bool carve;
  AABB box;   // where it is exact
  AABB tight; // the piece itself
};

Piece ready(const Flesh& f) {
  Piece p;
  p.a = f.a, p.ra = std::max(f.ra, 1e-4f), p.rb = std::max(f.rb, 1e-4f), p.wide = std::max(f.wide, 0.05f), p.deep = std::max(f.deep, 0.05f);
  p.blend = std::max(f.blend, 0.0f), p.carve = f.carve;
  Vec3 d = f.b - f.a;
  p.len = length(d);
  p.y = p.len > 1e-6f ? d / p.len : Vec3(0, 1, 0);
  Vec3 front(0, 0, -1);
  Vec3 z = front - p.y * dot(front, p.y);
  if (lengthSq(z) < 0.04f) z = Vec3(0, 1, 0) - p.y * p.y.y;
  p.z = normalize(z);
  p.x = cross(p.y, p.z);
  p.shrink = std::min({1.0f, p.wide, p.deep});
  const float r = std::max(p.ra, p.rb) * std::max({1.0f, p.wide, p.deep});
  p.tight = AABB(vmin(f.a, f.b) - Vec3(r), vmax(f.a, f.b) + Vec3(r));
  p.box = AABB(p.tight.lo - Vec3(p.blend + 0.002f), p.tight.hi + Vec3(p.blend + 0.002f));
  return p;
}

float boxDistance(const AABB& b, Vec3 p) {
  Vec3 q = vmax(b.lo - p, vmax(p - b.hi, Vec3(0)));
  return length(q);
}

// the piece's distance (in its own squashed space, times its least stretch: never more than the true one)
float pieceDistance(const Piece& p, Vec3 w) {
  Vec3 d = w - p.a;
  float qx = dot(d, p.x) / p.wide, qy = dot(d, p.y), qz = dot(d, p.z) / p.deep;
  float r = std::sqrt(qx * qx + qz * qz);
  float r1 = p.ra, r2 = p.rb, h = p.len;
  float out;
  if (h <= std::fabs(r1 - r2) + 1e-5f) {
    // too short to be a cone: the bigger end's ball
    out = r1 >= r2 ? std::sqrt(r * r + qy * qy) - r1 : std::sqrt(r * r + (qy - h) * (qy - h)) - r2;
  } else {
    // a round cone (Inigo Quilez): two balls and the cone that touches both
    float b = (r1 - r2) / h, a = std::sqrt(1 - b * b);
    float k = -b * r + a * qy;
    if (k < 0) out = std::sqrt(r * r + qy * qy) - r1;
    else if (k > a * h) out = std::sqrt(r * r + (qy - h) * (qy - h)) - r2;
    else out = r * a + qy * b - r1;
  }
  return out * p.shrink;
}

float smin(float a, float b, float k) {
  if (k <= 0) return std::min(a, b);
  float h = std::max(k - std::fabs(a - b), 0.0f) / k;
  return std::min(a, b) - h * h * k * 0.25f;
}

// The pieces in order, with a grid of buckets so a point only looks at the pieces near it.
class Field {
 public:
  explicit Field(const std::vector<Flesh>& flesh) {
    for (const Flesh& f : flesh) pieces_.push_back(ready(f));
    for (const Piece& p : pieces_) box_.grow(p.box);
    if (!box_.valid()) return;
    Vec3 e = box_.extent();
    n_[0] = std::max(1, static_cast<int>(std::ceil(e.x / kCell))), n_[1] = std::max(1, static_cast<int>(std::ceil(e.y / kCell))),
    n_[2] = std::max(1, static_cast<int>(std::ceil(e.z / kCell)));
    buckets_.resize(static_cast<size_t>(n_[0]) * n_[1] * n_[2]);
    for (size_t i = 0; i < pieces_.size(); ++i) {
      int lo[3], hi[3];
      for (int c = 0; c < 3; ++c) {
        lo[c] = std::clamp(static_cast<int>((pieces_[i].box.lo[c] - box_.lo[c]) / kCell), 0, n_[c] - 1);
        hi[c] = std::clamp(static_cast<int>((pieces_[i].box.hi[c] - box_.lo[c]) / kCell), 0, n_[c] - 1);
      }
      for (int k = lo[2]; k <= hi[2]; ++k)
        for (int j = lo[1]; j <= hi[1]; ++j)
          for (int ii = lo[0]; ii <= hi[0]; ++ii) buckets_[static_cast<size_t>((k * n_[1] + j) * n_[0] + ii)].push_back(static_cast<int>(i));
    }
  }
  const AABB& box() const { return box_; }
  float operator()(Vec3 p) const {
    if (pieces_.empty()) return kInf;
    int c[3];
    bool inside = box_.valid();
    for (int a = 0; a < 3 && inside; ++a) {
      c[a] = static_cast<int>((p[a] - box_.lo[a]) / kCell);
      inside = c[a] >= 0 && c[a] < n_[a];
    }
    if (!inside) {
      // far from everything: how far from the nearest piece's box (never more than the truth)
      float d = kInf;
      for (const Piece& q : pieces_)
        if (!q.carve) d = std::min(d, boxDistance(q.tight, p));
      return d;
    }
    const std::vector<int>& near = buckets_[static_cast<size_t>((c[2] * n_[1] + c[1]) * n_[0] + c[0])];
    float d = kInf;
    for (int i : near) {
      const Piece& q = pieces_[static_cast<size_t>(i)];
      if (p.x < q.box.lo.x || p.y < q.box.lo.y || p.z < q.box.lo.z || p.x > q.box.hi.x || p.y > q.box.hi.y || p.z > q.box.hi.z) continue;
      float di = pieceDistance(q, p);
      if (q.carve) d = -smin(-d, di, q.blend);
      else d = d == kInf ? di : smin(d, di, q.blend);
    }
    if (d == kInf) {
      // in a bucket, but outside every piece's reach there
      for (const Piece& q : pieces_)
        if (!q.carve) d = std::min(d, boxDistance(q.tight, p));
    }
    return d;
  }

 private:
  static constexpr float kCell = 0.05f;
  std::vector<Piece> pieces_;
  AABB box_;
  int n_[3] = {1, 1, 1};
  std::vector<std::vector<int>> buckets_;
};

// How far outside a layer's covers a point is (below 0 inside).
float coverField(const std::vector<Cover>& covers, Vec3 p) {
  float d = kInf;
  for (const Cover& c : covers) {
    Vec3 ab = c.b - c.a;
    float len = length(ab);
    if (len < 1e-6f) continue;
    Vec3 y = ab / len;
    float s = dot(p - c.a, y);
    float r = length((p - c.a) - y * s);
    float side = r - c.reach, ends = std::max(-s, s - len);
    float di = side > 0 && ends > 0 ? std::sqrt(side * side + ends * ends) : std::max(side, ends);
    d = std::min(d, di);
  }
  return d;
}

// Drops the points no triangle uses.
void compact(Mesh& m) {
  std::vector<int> map(m.positions.size(), -1);
  Mesh out;
  for (uint32_t& i : m.indices) {
    if (map[i] < 0) {
      map[i] = static_cast<int>(out.positions.size());
      out.positions.push_back(m.positions[i]);
      out.normals.push_back(m.normals[i]);
    }
    i = static_cast<uint32_t>(map[i]);
  }
  m.positions = std::move(out.positions), m.normals = std::move(out.normals);
}

void simplifyTo(Mesh& m, int triangles, float most) {
  if (triangles <= 0 || m.triangleCount() <= static_cast<size_t>(triangles)) return;
  SimplifyResult r = simplify(m.positions, m.indices, static_cast<size_t>(triangles), {}, most);
  m.indices = std::move(r.indices);
  compact(m);
}

// Pictures laid round the body (metres round a fifteen-centimetre limb, metres up), and tangents for them.
void finish(Mesh& m) {
  m.uvs.resize(m.positions.size());
  for (size_t i = 0; i < m.positions.size(); ++i) {
    Vec3 p = m.positions[i];
    m.uvs[i] = Vec2(std::atan2(p.x, p.z) * 0.15f, p.y);
  }
  m.computeTangents();
}

}  // namespace

float fleshField(const std::vector<Flesh>& flesh, Vec3 p) { return Field(flesh)(p); }

std::vector<BodyPart> makeBody(const BodySpec& spec, const Skeleton& s) {
  std::vector<BodyPart> parts;
  const Field body(spec.flesh);
  if (!body.box().valid()) return parts;
  FieldOptions fo;
  fo.cell = spec.cell;
  // the bones as they rest, and only the ones that are part of the body pulling (not the root, not the prop)
  Skeleton weighing = s;
  for (Bone& b : weighing.bones)
    if (b.name == "root" || b.name == "prop") b.length = 0;
  const std::vector<Transform> rest = Pose::rest(s).world(s, Transform());
  auto weighed = [&](Mesh& m) {
    anim::weigh(m, Mat4(), weighing, rest);
    finish(m);
  };

  // ---- the skin, without what a hiding layer keeps out of sight: a little way in under each hem it stops
  {
    std::vector<const Layer*> hiding;
    for (const Layer& l : spec.layers)
      if (l.hides && l.flesh.empty() && !l.covers.empty()) hiding.push_back(&l);
    auto under = [&](Vec3 p) {
      float d = kInf;
      for (const Layer* l : hiding) d = std::min(d, coverField(l->covers, p));
      return d;
    };
    Mesh m = meshField([&](Vec3 p) { return std::max(body(p), -(under(p) + 0.006f)); }, body.box(), fo);
    simplifyTo(m, spec.triangles, spec.cell * 0.3f);
    weighed(m);
    parts.push_back({"skin", std::move(m)});
  }
  // ---- what it wears (a coarser grid than the skin's: cloth has no fingers)
  for (const Layer& l : spec.layers) {
    Mesh m;
    FieldOptions lo = fo;
    if (!l.flesh.empty()) {
      const Field own(l.flesh);
      m = meshField([&](Vec3 p) { return own(p); }, own.box(), lo);
    } else {
      const float t = l.thickness;
      lo.cell = l.cell > 0 ? l.cell : spec.cell * 2;
      AABB box(body.box().lo - Vec3(t), body.box().hi + Vec3(t));
      m = meshField([&](Vec3 p) { return std::max(body(p) - t, coverField(l.covers, p)); }, box, lo);
    }
    simplifyTo(m, l.triangles, std::min(lo.cell * 0.3f, l.thickness * 0.4f));
    // cloth turns sharply at its hems, where the field's slope says little: its shading from its own faces
    if (l.flesh.empty()) m.computeNormals();
    weighed(m);
    parts.push_back({l.name, std::move(m)});
  }
  return parts;
}

// ---------------------------------------------------------------- the rig

namespace {
Quat delta(const Transform& now, const Transform& rest) { return now.rotation * rest.rotation.conjugate(); }
// turns `q` about `axis` (unit, along q's own y now) so its z leans toward `want`, by `amount` (0..1)
Quat twistToward(const Quat& q, Vec3 axis, Vec3 want, float amount) {
  if (amount <= 0) return q;
  Vec3 w = want - axis * dot(want, axis);
  if (lengthSq(w) < 1e-8f) return q;
  w = normalize(w);
  Vec3 z = q.rotate({0, 0, 1});
  z = z - axis * dot(z, axis);
  if (lengthSq(z) < 1e-8f) return q;
  z = normalize(z);
  float angle = std::atan2(dot(cross(z, w), axis), dot(z, w));
  return Quat::axisAngle(axis, angle * amount) * q;
}
}  // namespace

bool Rig::bind(const Skeleton& body, const Skeleton& walker, float scale) {
  body_ = &body, walker_ = &walker, scale_ = scale;
  pelvis_ = walker.find("pelvis"), chest_ = walker.find("chest");
  const int spine = walker.find("spine"), neck = walker.find("neck"), head = walker.find("head");
  if (pelvis_ < 0 || chest_ < 0 || spine < 0 || neck < 0 || head < 0) return false;
  for (int side = 0; side < 2; ++side) {
    const std::string w = side == 0 ? "right " : "left ";
    const char* a[3] = {"shoulder", "elbow", "wrist"};
    const char* l[3] = {"hip", "knee", "ankle"};
    for (int i = 0; i < 3; ++i) {
      arm_[side][i] = walker.find(w + a[i]), leg_[side][i] = walker.find(w + l[i]);
      if (arm_[side][i] < 0 || leg_[side][i] < 0) return false;
    }
  }
  Pose rest = Pose::rest(body);
  restWorld_ = rest.world(body, Transform());
  restLocal_ = rest.local;
  for (Transform& t : restWorld_) t.position = t.position * scale;
  for (Transform& t : restLocal_) t.position = t.position * scale;
  walkerRest_ = Pose::rest(walker).world(walker, Transform());

  ways_.assign(body.bones.size(), Way());
  auto follow = [&](const char* name, int j, int j2 = -1) {
    int b = body.find(name);
    if (b >= 0) ways_[static_cast<size_t>(b)] = {Rule::kFollow, j, j2};
    return b >= 0;
  };
  if (!follow("hips", pelvis_) || !follow("spine", spine) || !follow("chest", chest_) || !follow("neck", neck) || !follow("head", head))
    return false;
  follow("root", pelvis_);
  follow("spine_2", spine, chest_);
  follow("upper_chest", chest_);
  follow("neck_2", neck, head);
  for (int side = 0; side < 2; ++side) {
    const std::string n = side == 0 ? "right_" : "left_";
    follow((n + "collar").c_str(), chest_);
    auto set = [&](const std::string& name, Rule r) {
      int b = body.find(n + name);
      if (b < 0) return false;
      ways_[static_cast<size_t>(b)].rule = r, ways_[static_cast<size_t>(b)].side = side;
      return true;
    };
    if (!set("upper_arm", Rule::kUpperArm) || !set("forearm", Rule::kForearm) || !set("hand", Rule::kHand) || !set("thigh", Rule::kThigh) ||
        !set("shin", Rule::kShin) || !set("foot", Rule::kFoot))
      return false;
    // the fingers: how far each joint closes in a fist, and at ease
    for (const char* f : {"index", "middle", "ring", "little"}) {
      const float curl[4] = {0.12f, 1.35f, 1.65f, 1.05f}, ease[4] = {0.02f, 0.18f, 0.3f, 0.2f};
      for (int k = 0; k < 4; ++k) {
        int b = body.find(n + f + "_" + std::to_string(k));
        if (b >= 0) ways_[static_cast<size_t>(b)] = {Rule::kFinger, -1, -1, side, curl[k], ease[k]};
      }
    }
    const float thumb[3] = {0.35f, 0.6f, 0.7f}, thumbEase[3] = {0.05f, 0.12f, 0.15f};
    for (int k = 1; k <= 3; ++k) {
      int b = body.find(n + "thumb_" + std::to_string(k));
      if (b >= 0) ways_[static_cast<size_t>(b)] = {Rule::kFinger, -1, -1, side, thumb[k - 1], thumbEase[k - 1]};
    }
  }
  return true;
}

void Rig::pose(const std::vector<Transform>& w, float facing, const float grip[2], std::vector<Transform>& out) const {
  const Skeleton& s = *body_;
  out.resize(s.bones.size());
  const Vec3 up(0, 1, 0);
  const Quat yaw = Quat::axisAngle(up, -facing);
  const Vec3 front = yaw.rotate({0, 0, -1});
  auto d = [&](int j) { return delta(w[static_cast<size_t>(j)], walkerRest_[static_cast<size_t>(j)]); };
  // the elbow and knee each limb bends to, worked out once for both of its bones
  Vec3 limbMid[2][2], limbEnd[2][2];  // [arm, leg][side]
  bool limbDone[2][2] = {{false, false}, {false, false}};
  const float upright = d(pelvis_).rotate(up).y;
  for (size_t i = 0; i < s.bones.size(); ++i) {
    const Bone& bone = s.bones[i];
    const Way& way = ways_[i];
    const int p = bone.parent;
    Transform t;
    // where it starts: carried by its parent from where it rests
    if (p >= 0) t.position = out[static_cast<size_t>(p)].position + out[static_cast<size_t>(p)].rotation.rotate(restLocal_[i].position);
    Quat fk = p >= 0 ? out[static_cast<size_t>(p)].rotation * restLocal_[i].rotation : restWorld_[i].rotation;
    switch (way.rule) {
      case Rule::kChain:
        t.rotation = fk;
        break;
      case Rule::kFinger: {
        float g = std::clamp(grip[way.side], 0.0f, 1.0f);
        t.rotation = fk * Quat::axisAngle({1, 0, 0}, way.rest + (way.curl - way.rest) * g);
        break;
      }
      case Rule::kFollow: {
        Quat q = way.joint2 >= 0 ? slerp(d(way.joint), d(way.joint2), 0.5f) : d(way.joint);
        t.rotation = q * restWorld_[i].rotation;
        if (bone.name == "root") {
          const Vec3 pel = w[static_cast<size_t>(pelvis_)].position;
          t.position = Vec3(pel.x, pel.y - walkerRest_[static_cast<size_t>(pelvis_)].position.y, pel.z);
          t.rotation = yaw * restWorld_[i].rotation;
        } else if (p < 0 || bone.name == "hips") {
          t.position = w[static_cast<size_t>(pelvis_)].position +
                       d(pelvis_).rotate(restWorld_[i].position - walkerRest_[static_cast<size_t>(pelvis_)].position);
        }
        break;
      }
      case Rule::kUpperArm:
      case Rule::kThigh: {
        const bool arm = way.rule == Rule::kUpperArm;
        const int* j = arm ? arm_[way.side] : leg_[way.side];
        const int child = s.find(bone.name.substr(0, bone.name.find('_') + 1) + (arm ? "forearm" : "shin"));
        const int grand = s.find(bone.name.substr(0, bone.name.find('_') + 1) + (arm ? "hand" : "foot"));
        const float l1 = length(restLocal_[static_cast<size_t>(child)].position), l2 = length(restLocal_[static_cast<size_t>(grand)].position);
        const Vec3 S = t.position, T = w[static_cast<size_t>(j[2])].position;
        // the walker's elbow (or knee), pushed a little further the way it bends, so a straight limb still knows its way
        Vec3 mid = w[static_cast<size_t>(j[1])].position;
        Vec3 line = T - S;
        Vec3 off = mid - S - (lengthSq(line) > 1e-8f ? normalize(line) * dot(mid - S, normalize(line)) : Vec3(0));
        Vec3 lean = arm ? (front * -0.3f + yaw.rotate({way.side == 0 ? 1.0f : -1.0f, 0, 0}) * 0.25f - up * 0.2f) : front;
        Vec3 pole = mid + off * 2.0f + lean * 0.08f;
        Vec3 m0 = S + (lengthSq(mid - S) > 1e-8f ? normalize(mid - S) : -up) * l1;
        Vec3 e0 = m0 + (lengthSq(T - m0) > 1e-8f ? normalize(T - m0) : -up) * l2;
        Vec3 end;
        Vec3 knee = solveTwoBone(S, m0, e0, T, pole, end);
        limbMid[arm ? 0 : 1][way.side] = knee, limbEnd[arm ? 0 : 1][way.side] = end;
        limbDone[arm ? 0 : 1][way.side] = true;
        const Vec3 dir1 = normalize(knee - S), dir2 = normalize(end - knee);
        // from the trunk's turn (the chest for an arm, the hips for a leg), swung to point along the limb
        Quat base = (p >= 0 ? out[static_cast<size_t>(p)].rotation * restLocal_[i].rotation : restWorld_[i].rotation);
        Quat q = Quat::fromTo(base.rotate({0, 1, 0}), dir1) * base;
        // its hinge across the bend: an elbow folds the forearm toward the arm's front, a knee the shin toward its back
        Vec3 n = cross(dir1, dir2);
        float bent = smoothstep(0.06f, 0.3f, length(n));
        Vec3 fold = dir2 - dir1 * dot(dir2, dir1);
        t.rotation = twistToward(q, dir1, arm ? fold : -fold, bent);
        break;
      }
      case Rule::kForearm:
      case Rule::kShin: {
        const bool arm = way.rule == Rule::kForearm;
        Vec3 dir = limbDone[arm ? 0 : 1][way.side] ? limbEnd[arm ? 0 : 1][way.side] - t.position : fk.rotate({0, 1, 0});
        dir = lengthSq(dir) > 1e-8f ? normalize(dir) : fk.rotate({0, 1, 0});
        t.rotation = Quat::fromTo(fk.rotate({0, 1, 0}), dir) * fk;
        break;
      }
      case Rule::kHand:
        t.rotation = fk;
        break;
      case Rule::kFoot: {
        // flat on the ground, turned the way the body faces; carried round with the body when it rolls or falls
        Quat flat = yaw * restWorld_[i].rotation;
        float stand = smoothstep(0.55f, 0.85f, upright);
        t.rotation = slerp(fk, flat, stand);
        break;
      }
    }
    (void)limbMid;
    out[i] = t;
  }
}

}  // namespace loop::anim
