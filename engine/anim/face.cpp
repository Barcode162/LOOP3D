#include "engine/anim/face.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "engine/core/random.h"
#include "engine/geometry/field.h"
#include "engine/geometry/simplify.h"

namespace loop::anim {

const float kLidEdge[8][2] = {{-6.5f, -3.7f}, {0, -5.1f}, {6.5f, -4.0f}, {11.3f, 1.1f}, {6.5f, 3.9f}, {0, 4.6f}, {-6.5f, 3.7f}, {-10.5f, -0.4f}};
const float kLidFold[8][2] = {{-8.5f, -7}, {0, -8.5f}, {8.5f, -7}, {13.8f, 1}, {8.5f, 9.5f}, {0, 11}, {-8.5f, 9}, {-13.6f, 0.4f}};
const int kLidOf[8] = {-1, -1, -1, 0, 1, 1, 1, 0};

namespace {
constexpr float kTurn = 2 * kPi;
using Weights = std::vector<std::pair<std::string, float>>;

class Maker {
 public:
  explicit Maker(const Skeleton& s) : s_(s) { rest_ = Pose::rest(s).world(s, Transform()); }
  std::string why;
  const Skeleton& skeleton() const { return s_; }

  int bone(const std::string& n) {
    const int b = s_.find(n);
    if (b < 0 && why.empty()) why = "the skeleton has no bone " + n;
    return b;
  }
  Vec3 start(const std::string& n) {
    const int b = bone(n);
    return b < 0 ? Vec3(0) : rest_[static_cast<size_t>(b)].position;
  }
  Pulls pulls(const Weights& w) {
    std::map<int, float> acc;
    for (auto& [n, x] : w)
      if (int b = bone(n); b >= 0 && x > 1e-4f) acc[b] += x;
    std::vector<std::pair<float, int>> v;
    for (auto& [b, x] : acc) v.push_back({x, b});
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
    if (v.size() > 8) v.resize(8);
    float total = 0;
    for (auto& e : v) total += e.first;
    Pulls p;
    for (size_t i = 0; i < v.size() && total > 0; ++i) p.bone[i] = static_cast<uint16_t>(v[i].second), p.pull[i] = v[i].first / total;
    return p;
  }
  static uint32_t point(Mesh& m, Vec3 p, Vec3 n, Vec2 uv, const Pulls& pl) {
    const uint32_t i = m.addVertex(p, n, uv);
    m.pulls.push_back(pl);
    return i;
  }
  // the left side made whole: its mirror on the right (x the other way, each face turned round, each left
  // bone's pull on its right twin)
  void mirror(Mesh& m) const {
    const uint32_t n = static_cast<uint32_t>(m.positions.size());
    const size_t nt = m.indices.size();
    for (uint32_t i = 0; i < n; ++i) {
      Vec3 p = m.positions[i], q = m.normals[i];
      p.x = -p.x, q.x = -q.x;
      Pulls pl = m.pulls[i];
      for (int k = 0; k < 8; ++k)
        if (pl.pull[k] > 0 && s_.bones[pl.bone[k]].mirror >= 0) pl.bone[k] = static_cast<uint16_t>(s_.bones[pl.bone[k]].mirror);
      point(m, p, q, m.uvs[i], pl);
    }
    for (size_t t = 0; t + 2 < nt; t += 3) m.addTriangle(m.indices[t] + n, m.indices[t + 2] + n, m.indices[t + 1] + n);
  }

 private:
  const Skeleton& s_;
  std::vector<Transform> rest_;
};

// a grid of rings (each `around` points, closed round) joined row to row; `flip` turns its faces round
void joinRings(Mesh& m, uint32_t first, int rings, int around, bool flip) {
  for (int r = 0; r + 1 < rings; ++r)
    for (int j = 0; j < around; ++j) {
      const uint32_t a = first + static_cast<uint32_t>(r * around + j), b = first + static_cast<uint32_t>(r * around + (j + 1) % around);
      const uint32_t c = b + static_cast<uint32_t>(around), d = a + static_cast<uint32_t>(around);
      if (flip) m.addQuad(a, d, c, b);
      else m.addQuad(a, b, c, d);
    }
}
// turns every triangle round if, together, they face away from `way`; then smooth normals from them
void facing(Mesh& m, Vec3 way) {
  Vec3 sum(0);
  for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
    const Vec3 a = m.positions[m.indices[t]], b = m.positions[m.indices[t + 1]], c = m.positions[m.indices[t + 2]];
    sum = sum + cross(b - a, c - a);
  }
  if (dot(sum, way) < 0)
    for (size_t t = 0; t + 2 < m.indices.size(); t += 3) std::swap(m.indices[t + 1], m.indices[t + 2]);
  m.computeNormals();
}

// a fan from one point to a ring
void fan(Mesh& m, uint32_t centre, uint32_t ring, int around, bool flip) {
  for (int j = 0; j < around; ++j) {
    const uint32_t a = ring + static_cast<uint32_t>(j), b = ring + static_cast<uint32_t>((j + 1) % around);
    if (flip) m.addTriangle(centre, b, a);
    else m.addTriangle(centre, a, b);
  }
}

// a curve through the eight places of an opening (millimetres), from place a to place b going the way
// `step` says, at t (0..1), smooth through the places between
Vec2 alongOpening(const float places[8][2], const int* order, int count, float t) {
  const float x = std::clamp(t, 0.0f, 1.0f) * static_cast<float>(count - 1);
  const int i = std::min(count - 2, static_cast<int>(x));
  const float u = x - static_cast<float>(i);
  auto at = [&](int k) {
    k = std::clamp(k, 0, count - 1);
    return Vec2(places[order[k]][0], places[order[k]][1]);
  };
  const Vec2 p0 = at(i - 1), p1 = at(i), p2 = at(i + 1), p3 = at(i + 2);
  // Catmull-Rom
  const float u2 = u * u, u3 = u2 * u;
  return (p1 * 2.0f + (p2 - p0) * u + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * u2 + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * u3) * 0.5f;
}

// ---------------------------------------------------------------- the eyes
void makeEyes(Maker& mk, const FaceSpec& f, std::vector<BodyPart>& parts) {
  const Vec3 c = mk.start("left_eye");
  if (!mk.why.empty()) return;
  const Pulls eye = mk.pulls({{"left_eye", 1}});
  const Vec3 front(0, 0, -1), side(-1, 0, 0), up(0, 1, 0);
  const float R = f.eyeRadius;
  const int around = 24;
  auto dir = [&](float theta, float phi) { return front * std::cos(theta) + (side * std::cos(phi) + up * std::sin(phi)) * std::sin(theta); };
  const float limbus = std::asin(std::clamp(f.iris / R, 0.05f, 0.9f));
  // the white: rings from the opening at its front to the back, folding a little in at the opening's edge
  {
    Mesh m;
    const int rings = 16;
    const uint32_t first = static_cast<uint32_t>(m.positions.size());
    for (int r = 0; r < rings; ++r) {
      const float theta = limbus + (kPi - limbus) * static_cast<float>(r) / rings;
      const float rad = r == 0 ? R - 0.00035f : R;
      for (int j = 0; j < around; ++j) {
        const float phi = kTurn * static_cast<float>(j) / around;
        const Vec3 d = dir(theta, phi);
        Maker::point(m, c + d * rad, d, Vec2(static_cast<float>(j) / around, theta / kPi), eye);
      }
    }
    joinRings(m, first, rings, around, false);
    const uint32_t back = Maker::point(m, c - front * R, -front, Vec2(0.5f, 1), eye);
    fan(m, back, first + static_cast<uint32_t>((rings - 1) * around), around, true);
    // out from the ball's middle: its back faces the way back
    {
      Vec3 sum(0);
      for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
        const Vec3 a = m.positions[m.indices[t]], b = m.positions[m.indices[t + 1]], d = m.positions[m.indices[t + 2]];
        sum = sum + cross(b - a, d - a) * dot(normalize(a + b + d - c * 3.0f), -front);
      }
      if (dot(sum, -front) < 0)
        for (size_t t = 0; t + 2 < m.indices.size(); t += 3) std::swap(m.indices[t + 1], m.indices[t + 2]);
    }
    m.computeNormals();
    m.computeTangents();
    mk.mirror(m);
    m.computeTangents();
    parts.push_back({"eye_whites", std::move(m)});
  }
  // the iris: a shallow cone from just inside the white's edge to the pupil, a little forward at the pupil;
  // its pictures run round it (u) and in toward the pupil (v)
  const float zl = std::sqrt(std::max(0.0f, R * R - f.iris * f.iris));
  {
    Mesh m;
    const int rings = 5;
    const uint32_t first = static_cast<uint32_t>(m.positions.size());
    for (int r = 0; r < rings; ++r) {
      const float s = static_cast<float>(r) / (rings - 1);
      const float rho = (f.iris - 0.00005f) + (f.pupil - f.iris) * s;
      const float z = zl - 0.0004f + 0.00028f * s * s + 0.00008f * std::sin(s * kPi);
      for (int j = 0; j < around; ++j) {
        const float phi = kTurn * static_cast<float>(j) / around;
        const Vec3 radial = side * std::cos(phi) + up * std::sin(phi);
        Maker::point(m, c + front * z + radial * rho, front, Vec2(static_cast<float>(j) / around, s), eye);
      }
    }
    joinRings(m, first, rings, around, true);
    facing(m, front);
    m.computeTangents();
    mk.mirror(m);
    m.computeTangents();
    parts.push_back({"irises", std::move(m)});
  }
  // the pupil: a disc in the iris's middle, a little behind its edge
  {
    Mesh m;
    const uint32_t ring = static_cast<uint32_t>(m.positions.size());
    const float z = zl - 0.0004f + 0.00028f;
    for (int j = 0; j < around; ++j) {
      const float phi = kTurn * static_cast<float>(j) / around;
      Maker::point(m, c + front * z + (side * std::cos(phi) + up * std::sin(phi)) * f.pupil, front, Vec2(0.5f + 0.5f * std::cos(phi), 0.5f + 0.5f * std::sin(phi)),
                   eye);
    }
    const uint32_t mid = Maker::point(m, c + front * (z - 0.0002f), front, Vec2(0.5f, 0.5f), eye);
    fan(m, mid, ring, around, false);
    facing(m, front);
    m.computeTangents();
    mk.mirror(m);
    m.computeTangents();
    parts.push_back({"pupils", std::move(m)});
  }
  // the cornea: a clear dome from just over the white's edge to a crown a little past the ball (inside the
  // lids' shell, so a closing lid passes over it)
  {
    Mesh m;
    const float rhoE = f.iris + 0.00015f, rE = R + 0.00005f;
    const float zE = std::sqrt(std::max(0.0f, rE * rE - rhoE * rhoE)), zA = R + 0.00055f;
    const float h = zA - zE, rc = (rhoE * rhoE + h * h) / (2 * h);
    const int rings = 7;
    const uint32_t first = static_cast<uint32_t>(m.positions.size());
    for (int r = 0; r < rings; ++r) {
      const float rho = rhoE * (1 - static_cast<float>(r) / rings);
      const float z = zA - (rc - std::sqrt(std::max(0.0f, rc * rc - rho * rho)));
      for (int j = 0; j < around; ++j) {
        const float phi = kTurn * static_cast<float>(j) / around;
        const Vec3 radial = side * std::cos(phi) + up * std::sin(phi);
        const Vec3 p = front * z + radial * rho;
        const Vec3 n = normalize(p - front * (zA - rc));
        Maker::point(m, c + p, n, Vec2(static_cast<float>(j) / around, static_cast<float>(r) / rings), eye);
      }
    }
    joinRings(m, first, rings, around, true);
    const uint32_t apex = Maker::point(m, c + front * zA, front, Vec2(0.5f, 1), eye);
    fan(m, apex, first + static_cast<uint32_t>((rings - 1) * around), around, false);
    facing(m, front);
    m.computeTangents();
    mk.mirror(m);
    m.computeTangents();
    parts.push_back({"corneas", std::move(m)});
  }
}

// ---------------------------------------------------------------- the lashes
void makeLashes(Maker& mk, const FaceSpec& f, std::vector<BodyPart>& parts) {
  const Vec3 c = mk.start("left_eye");
  (void)mk.bone("left_upper_lid"), (void)mk.bone("left_lower_lid");
  if (!mk.why.empty()) return;
  const Vec3 front(0, 0, -1), side(-1, 0, 0), up(0, 1, 0);
  const float shell = f.eyeRadius + kLidGap + 0.0003f;
  auto onBall = [&](Vec2 mm) {
    const float x = mm.x * 1e-3f, y = mm.y * 1e-3f;
    return c + side * x + up * y + front * std::sqrt(std::max(0.0f, shell * shell - x * x - y * y));
  };
  Mesh m;
  // from the inner corner over (or under) the eye to the outer corner
  const int upper[5] = {7, 6, 5, 4, 3}, lower[5] = {7, 0, 1, 2, 3};
  for (int lid = 0; lid < 2; ++lid) {
    const bool top = lid == 0;
    const int* order = top ? upper : lower;
    // many fine lashes in little clumps (a lid has 100 to 150 above, about half as many below), each its own
    // length and lean a little, so the edge reads as a soft dark line rather than a comb
    const int count = top ? 72 : 34;
    const float most = top ? f.lash : f.lash * 0.45f;
    const char* lidBone = top ? "left_upper_lid" : "left_lower_lid";
    for (int k = 0; k < count; ++k) {
      const float t = 0.06f + 0.9f * (static_cast<float>(k) + 0.5f) / count;
      const Vec3 root = onBall(alongOpening(kLidEdge, order, 5, t));
      const Vec3 ahead = onBall(alongOpening(kLidEdge, order, 5, std::min(1.0f, t + 0.02f)));
      const Vec3 along = normalize(ahead - root);
      const Vec3 out = normalize(root - c);
      // up from the lid's edge, across the eye's face (down for the lower lid)
      Vec3 lift = up - out * dot(up, out);
      lift = normalize(lift - along * dot(lift, along)) * (top ? 1.0f : -1.0f);
      // longest a little outward of the middle; the outer ones lean out
      const float j1 = toUnit(hash32(static_cast<uint32_t>(k * 2 + lid * 977))), j2 = toUnit(hash32(static_cast<uint32_t>(k * 2 + 1 + lid * 977)));
      const float len = most * (0.45f + 0.55f * std::sin(kPi * std::pow(t, 0.85f))) * (0.7f + 0.45f * j1);
      const Vec3 lean = side * (0.35f * std::max(0.0f, t - 0.55f) + 0.12f * (j2 - 0.5f));
      // out from the lid's edge first, then curling away from the eye (up over the upper lid, down under the lower)
      const Vec3 p1 = root + normalize(out * 0.9f + lift * 0.25f + lean) * (len * 0.5f);
      const Vec3 p2 = p1 + normalize(out * 0.45f + lift * 0.75f + lean * 1.5f) * (len * 0.5f);
      // its pull is its lid's, fading at the corners as the lid's edge does
      const float x = t * 4;
      const int i = std::min(3, static_cast<int>(x));
      const float a = std::abs(static_cast<float>(kLidOf[order[i]])), b = std::abs(static_cast<float>(kLidOf[order[i + 1]]));
      const float w = a + (b - a) * (x - static_cast<float>(i));
      const Pulls pl = mk.pulls({{lidBone, w}, {"head", 1 - w}});
      const float wide[3] = {top ? 0.00034f : 0.00022f, top ? 0.00022f : 0.00014f, 0.00006f};
      const Vec3 spine[3] = {root, p1, p2};
      const Vec3 n = normalize(cross(along, p2 - root));
      for (int face = 0; face < 2; ++face) {
        const uint32_t first = static_cast<uint32_t>(m.positions.size());
        for (int r = 0; r < 3; ++r)
          for (int e = 0; e < 2; ++e)
            Maker::point(m, spine[r] + along * (wide[r] * (e == 0 ? -0.5f : 0.5f)), face == 0 ? n : -n, Vec2(static_cast<float>(e), r * 0.5f), pl);
        for (int r = 0; r < 2; ++r) {
          const uint32_t q = first + static_cast<uint32_t>(r * 2);
          if (face == 0) m.addQuad(q, q + 1, q + 3, q + 2);
          else m.addQuad(q, q + 2, q + 3, q + 1);
        }
      }
    }
  }
  m.computeTangents();
  mk.mirror(m);
  m.computeTangents();
  parts.push_back({"lashes", std::move(m)});
}

// ---------------------------------------------------------------- the brows
// Fine hairs lying on the skin along the brow's ridge, in six staggered rows across it (about 1 cm deep at the
// inner end, a third of that at the tail): at its inner end they rise, further out they lie toward the temple,
// the tail thinning out; each its own length and angle a little. Each a thin card on the skin, facing out.
void makeBrows(Maker& mk, const FieldFn& field, std::vector<BodyPart>& parts) {
  const Vec3 c = mk.start("left_eye"), head = mk.start("head");
  if (!mk.why.empty()) return;
  const Pulls pl = mk.pulls({{"head", 1}});
  // the skin where a line from inside the head meets it, and the way out of it there
  const Vec3 inside(0, c.y + 0.01f, head.z - 0.01f);
  auto onSkin = [&](Vec3 toward, Vec3& n) {
    const Vec3 p = castOut(field, inside, toward - inside, 0.4f, kInf);
    const float e = 0.0005f;
    n = normalize(Vec3(field(p + Vec3(e, 0, 0)) - field(p - Vec3(e, 0, 0)), field(p + Vec3(0, e, 0)) - field(p - Vec3(0, e, 0)),
                       field(p + Vec3(0, 0, e)) - field(p - Vec3(0, 0, e))));
    return p + n * 0.0003f;
  };
  Mesh m;
  const int count = 300;
  for (int k = 0; k < count; ++k) {
    // along the brow from its inner end (0) to its tail (1), and across it (three rows, staggered)
    const float t = (static_cast<float>(k) + 0.5f) / count;
    const int row = k % 6;
    const float r1 = toUnit(hash32(static_cast<uint32_t>(k * 3 + 11))), r2 = toUnit(hash32(static_cast<uint32_t>(k * 3 + 12))),
                r3 = toUnit(hash32(static_cast<uint32_t>(k * 3 + 13)));
    const float across = ((static_cast<float>(row) + r1 * 0.8f - 2.9f) / 2.9f) * (1 - 0.62f * t) * 2.6f;
    // the brow's line over the eye: from above the inner corner, up a little over the middle, down to the tail
    const float x = 0.012f + 0.041f * t, y = 0.0185f + 0.005f * std::sin(kPi * std::min(1.0f, t * 1.3f)) - 0.004f * t * t + across * 0.0019f;
    Vec3 n;
    const Vec3 at = onSkin(Vec3(-x, c.y + y, c.z - 0.02f), n);
    // its way along the skin: up at the inner end, out toward the temple further on
    const Vec3 outward(-1, 0, 0), up(0, 1, 0);
    Vec3 way = normalize(up * (1 - smoothstep(0.0f, 0.35f, t)) * 1.2f + outward * (0.3f + smoothstep(0.0f, 0.4f, t)) + up * (0.15f + 0.35f * (r2 - 0.5f)));
    way = normalize(way - n * dot(way, n));
    const float len = (0.0072f - 0.0028f * t) * (0.75f + 0.5f * r3);
    const Vec3 side = normalize(cross(n, way));
    const Vec3 tip = at + way * len + n * 0.0008f;
    const float w0 = 0.0005f * (1 - 0.35f * t), w1 = 0.0001f;
    const uint32_t q = static_cast<uint32_t>(m.positions.size());
    Maker::point(m, at - side * (w0 * 0.5f), n, Vec2(0, 0), pl);
    Maker::point(m, at + side * (w0 * 0.5f), n, Vec2(1, 0), pl);
    Maker::point(m, tip + side * (w1 * 0.5f), n, Vec2(1, 1), pl);
    Maker::point(m, tip - side * (w1 * 0.5f), n, Vec2(0, 1), pl);
    m.addQuad(q, q + 1, q + 2, q + 3);
    if (dot(cross(m.positions[q + 1] - m.positions[q], m.positions[q + 2] - m.positions[q]), n) < 0) std::swap(m.indices[m.indices.size() - 1], m.indices[m.indices.size() - 2]),
                                                                                                        std::swap(m.indices[m.indices.size() - 4], m.indices[m.indices.size() - 5]);
  }
  m.computeTangents();
  mk.mirror(m);
  m.computeTangents();
  parts.push_back({"brows", std::move(m)});
}

// ---------------------------------------------------------------- the ears
// Each ear as a modeller makes one, its own piece set into the side of the head: a shell about 6 cm tall and
// 3 cm wide, cupped forward, leaning back 15 degrees and standing 25 degrees out from the head. On its front:
// the rim (the helix) rolled forward round the top and the back, the groove inside it, the Y-shaped ridge
// inside that (the antihelix), the deep bowl in front of the canal (the concha), the little flap over the
// canal (the tragus) and its twin below (the antitragus), and the soft, thicker lobe. Made as a shape of
// distances (the shell between a back and a relieved front, rounded at its edge) and cut into triangles.
float smin(float a, float b, float k) {
  const float h = std::max(k - std::fabs(a - b), 0.0f) / k;
  return std::min(a, b) - h * h * k * 0.25f;
}
float smax(float a, float b, float k) { return -smin(-a, -b, k); }
float bump(float d, float centre, float half) {
  const float t = std::clamp(1 - std::fabs(d - centre) / half, 0.0f, 1.0f);
  return t * t * (3 - 2 * t);
}
float toSegment(float u, float v, float au, float av, float bu, float bv) {
  const float du = bu - au, dv = bv - av, l2 = du * du + dv * dv;
  const float t = l2 > 0 ? std::clamp(((u - au) * du + (v - av) * dv) / l2, 0.0f, 1.0f) : 0.0f;
  return std::hypot(u - au - du * t, v - av - dv * t);
}
// how far inside the ear's outline (u back, v up, millimetres from the root in front of the canal): the
// helix's oval and the lobe below it, melted; negative outside
float earOutline(float u, float v) {
  const float e = (1 - std::sqrt((u - 14) * (u - 14) / (15.0f * 15.0f) + (v - 8) * (v - 8) / (25.5f * 25.5f))) * 13.0f;
  const float lobe = 8.5f - std::hypot((u - 11) * 1.05f, v + 16.5f);
  return -smin(-e, -lobe, 4.0f);
}
// the ear's shape of distances at (u, v, w) millimetres (w out of its front); below 0 inside
float earShape(float u, float v, float w) {
  const float in = earOutline(u, v);
  const float lobe = smoothstep(-9.0f, -17.0f, v);
  // cupped forward: the rim stands further out than the bowl
  const float cup = 2.6f * std::clamp((std::hypot((u - 9) / 14.0f, (v - 3) / 22.0f)), 0.0f, 1.3f) - 0.6f;
  float back = cup - 1.25f - 1.1f * lobe, front = cup + 1.25f + 0.9f * lobe;
  // the rim and the groove inside it (round the top and the back, not over the lobe)
  const float rimOn = (1 - lobe) * smoothstep(1.0f, 6.0f, u + 0.25f * v);
  front += rimOn * (2.5f * bump(in, 2.0f, 2.4f) - 1.1f * bump(in, 5.8f, 2.0f));
  back -= rimOn * 0.6f * bump(in, 2.0f, 2.4f);
  // the antihelix: a ridge up the middle that forks under the rim
  float ridge = std::min({toSegment(u, v, 11, -9, 17, 2), toSegment(u, v, 17, 2, 18.5f, 13), toSegment(u, v, 18.5f, 13, 12, 21),
                          toSegment(u, v, 18.5f, 13, 22, 20)});
  front += 1.9f * bump(ridge, 0, 2.6f) * (1 - lobe);
  // the bowl in front of the canal, deep, its floor near the head
  const float bowl = std::hypot((u - 8.5f) / 6.5f, (v - 0.5f) / 8.5f);
  const float deep = bump(bowl, 0, 1.0f);
  front -= 2.6f * deep, back -= 1.4f * deep;
  // the tragus over the canal, the antitragus below the bowl
  front += 2.8f * bump(std::hypot(u - 1.0f, v + 1.5f), 0, 4.0f) + 1.6f * bump(std::hypot(u - 9.5f, v + 9.5f), 0, 3.0f);
  const float thick = smax(back - w, w - front, 0.8f);
  return smax(-in, thick, 1.4f);
}

void makeEars(Maker& mk, std::vector<BodyPart>& parts) {
  const Vec3 eye = mk.start("left_eye"), head = mk.start("head");
  if (!mk.why.empty()) return;
  // the root of the ear, in front of the canal, a little into the side of the head
  const Vec3 o(-0.056f, eye.y - 0.022f, head.z + 0.01f);
  const float lean = 15 * kPi / 180, stand = 25 * kPi / 180;
  const Vec3 back(0, 0, 1), out(-1, 0, 0), up(0, 1, 0);
  const Vec3 v = normalize(up * std::cos(lean) + back * std::sin(lean));
  const Vec3 u0 = normalize(back * std::cos(lean) - up * std::sin(lean));
  const Vec3 u = normalize(u0 * std::cos(stand) + out * std::sin(stand));
  Vec3 w = normalize(cross(u, v));
  if (w.x > 0) w = -w;
  auto field = [&](Vec3 p) {
    const Vec3 d = (p - o) * 1000.0f;
    return earShape(dot(d, u), dot(d, v), dot(d, w)) * 0.001f;
  };
  AABB box;
  for (float a : {-6.0f, 34.0f})
    for (float b : {-30.0f, 37.0f})
      for (float c : {-8.0f, 9.0f}) box.grow(o + (u * a + v * b + w * c) * 0.001f);
  FieldOptions fo;
  fo.cell = 0.00055f, fo.steepest = 1.6f;
  Mesh m = meshField(field, box, fo);
  if (m.triangleCount() == 0) return;
  // fewer triangles where the shell is plain (never more than a tenth of a millimetre off)
  SimplifyResult r = simplify(m.positions, m.indices, 2200, {}, 0.0001f);
  std::vector<int> map(m.positions.size(), -1);
  Mesh e;
  const Pulls pl = mk.pulls({{"head", 1}});
  for (uint32_t& i : r.indices) {
    if (map[i] < 0) {
      const Vec3 p = m.positions[i];
      // the skin's map: the ear's own plane, a metre a unit, set apart from the body's islands
      map[i] = static_cast<int>(Maker::point(e, p, m.normals[i], Vec2(dot(p - o, u) + 6.0f, dot(p - o, v) + 6.0f), pl));
    }
    i = static_cast<uint32_t>(map[i]);
  }
  e.indices = std::move(r.indices);
  e.computeTangents();
  mk.mirror(e);
  e.computeTangents();
  parts.push_back({"ears", std::move(e)});
}

// ---------------------------------------------------------------- the teeth, the gums, the tongue
struct Tooth {
  float wide, tall, thick;  // along the arch, from its biting edge to its neck, from its face to its back (mm)
  float edge;               // how thin its biting edge is (share of its thickness)
  float over;               // how far its edge passes the bite's plane (mm)
};
// from the middle back: two incisors, the canine, two premolars, two molars
const Tooth kUpper[7] = {{8.6f, 10.4f, 7.0f, 0.28f, 1.4f}, {6.6f, 9.0f, 6.2f, 0.3f, 1.0f}, {7.6f, 10.0f, 8.0f, 0.45f, 0.8f},
                         {7.0f, 8.2f, 9.0f, 0.75f, 0.2f}, {6.6f, 7.8f, 9.0f, 0.75f, 0.1f}, {10.2f, 7.2f, 11.0f, 0.82f, 0},
                         {9.0f, 6.8f, 10.5f, 0.82f, 0}};
const Tooth kLower[7] = {{5.4f, 9.0f, 6.0f, 0.3f, 0}, {5.9f, 9.2f, 6.4f, 0.3f, 0}, {6.9f, 10.5f, 7.5f, 0.45f, 0},
                         {7.0f, 8.0f, 7.8f, 0.75f, 0}, {7.1f, 8.0f, 8.3f, 0.75f, 0}, {11.2f, 7.5f, 10.5f, 0.82f, 0},
                         {10.5f, 7.0f, 10.2f, 0.82f, 0}};

// An arch: half an ellipse round the front, then straight back. Its place (x left of the middle is negative)
// and the way out of the mouth there, at a distance along it from the middle.
class Arch {
 public:
  Arch(Vec3 front, float a, float b) : front_(front) {
    const int n = 200;
    Vec3 last = at(0, a, b);
    pts_.push_back(last), dist_.push_back(0);
    for (int i = 1; i <= n; ++i) {
      const Vec3 p = at(kEnd * static_cast<float>(i) / n, a, b);
      dist_.push_back(dist_.back() + length(p - last));
      pts_.push_back(p), last = p;
    }
    way_ = normalize(pts_.back() - pts_[pts_.size() - 4]);
  }
  Vec3 place(float d) const {
    const float s = std::fabs(d);
    Vec3 p;
    if (s >= dist_.back()) p = pts_.back() + way_ * (s - dist_.back());
    else {
      const size_t i = static_cast<size_t>(std::upper_bound(dist_.begin(), dist_.end(), s) - dist_.begin());
      const float t = (s - dist_[i - 1]) / std::max(1e-9f, dist_[i] - dist_[i - 1]);
      p = lerp(pts_[i - 1], pts_[i], t);
    }
    if (d < 0) p.x = -p.x;
    return front_ + p;
  }
  // along the arch (away from the middle on its side) and out of the mouth
  void frame(float d, Vec3& along, Vec3& out) const {
    const float e = 0.0005f;
    const float s = d >= 0 ? 1.0f : -1.0f;
    along = normalize(place(d + s * e) - place(d - s * e));
    out = normalize(cross(along, Vec3(0, 1, 0)) * s);
  }

 private:
  static constexpr float kEnd = 78 * kPi / 180;
  static Vec3 at(float th, float a, float b) { return Vec3(-a * std::sin(th), 0, b * (1 - std::cos(th))); }
  Vec3 front_, way_{0, 0, 1};
  std::vector<Vec3> pts_;
  std::vector<float> dist_;
};

// turns the triangles from `first` on round if they enclose their space the wrong way
void outward(Mesh& m, size_t first) {
  if (first + 2 >= m.indices.size()) return;
  const Vec3 o = m.positions[m.indices[first]];  // near the shape, so the sum keeps its digits
  double v = 0;
  for (size_t t = first; t + 2 < m.indices.size(); t += 3)
    v += dot(m.positions[m.indices[t]] - o, cross(m.positions[m.indices[t + 1]] - o, m.positions[m.indices[t + 2]] - o));
  if (v < 0)
    for (size_t t = first; t + 2 < m.indices.size(); t += 3) std::swap(m.indices[t + 1], m.indices[t + 2]);
}

// one tooth: rings from its biting edge to its root, a rounded outline across, thin at the edge of a front tooth
void addTooth(Mesh& m, const Arch& arch, float d, const Tooth& t, bool top, float bite, const Pulls& pl) {
  Vec3 along, out;
  arch.frame(d, along, out);
  const float th = t.thick * 1e-3f, w = t.wide * 1e-3f, h = t.tall * 1e-3f;
  const float sgn = top ? 1.0f : -1.0f;  // from the biting edge toward the root
  const Vec3 centre = arch.place(d) - out * (th * 0.5f);
  const float edgeY = bite - sgn * t.over * 1e-3f;
  const float rs[7] = {0, 0.05f, 0.18f, 0.4f, 0.65f, 0.9f, 1.18f};
  const int around = 12;
  const size_t firstTri = m.indices.size();
  const uint32_t first = static_cast<uint32_t>(m.positions.size());
  for (int r = 0; r < 7; ++r) {
    const float s = rs[r];
    float halfW = w * 0.5f * (0.86f + 0.14f * smoothstep(0.0f, 0.25f, s)) * (1 - 0.2f * smoothstep(0.5f, 1.18f, s));
    float halfT = th * 0.5f * (t.edge + (1 - t.edge) * std::sqrt(std::min(1.0f, s / 0.6f))) * (1 - 0.1f * smoothstep(0.7f, 1.18f, s));
    if (r == 0) halfW *= 0.85f, halfT *= 0.75f;
    const float y = edgeY + sgn * h * s;
    for (int j = 0; j < around; ++j) {
      const float a = kTurn * static_cast<float>(j) / around;
      const float ca = std::cos(a), sa = std::sin(a);
      const float cx = (ca < 0 ? -1.0f : 1.0f) * std::pow(std::fabs(ca), 0.62f), cy = (sa < 0 ? -1.0f : 1.0f) * std::pow(std::fabs(sa), 0.62f);
      Vec3 p = centre + along * (halfW * cx) + out * (halfT * cy);
      p.y = y;
      Maker::point(m, p, out, Vec2(static_cast<float>(j) / around, s), pl);
    }
  }
  joinRings(m, first, 7, around, false);
  Vec3 tipC = centre, rootC = centre;
  tipC.y = edgeY - sgn * 0.0003f, rootC.y = edgeY + sgn * h * 1.2f;
  fan(m, Maker::point(m, tipC, Vec3(0, -sgn, 0), Vec2(0.5f, 0), pl), first, around, true);
  fan(m, Maker::point(m, rootC, Vec3(0, sgn, 0), Vec2(0.5f, 1), pl), first + static_cast<uint32_t>(6 * around), around, false);
  outward(m, firstTri);
}

// where a tooth of the arch is at a distance along it (its index and the share of the way through it)
const Tooth& toothAt(const Tooth* set, float d) {
  float run = 0;
  for (int k = 0; k < 7; ++k) {
    run += set[k].wide * 1e-3f + 0.00012f;
    if (d < run) return set[k];
  }
  return set[6];
}
float archLength(const Tooth* set) {
  float run = 0;
  for (int k = 0; k < 7; ++k) run += set[k].wide * 1e-3f + 0.00012f;
  return run;
}

void makeMouth(Maker& mk, const FieldFn& field, std::vector<BodyPart>& parts) {
  (void)mk.bone("head"), (void)mk.bone("jaw"), (void)mk.bone("tongue"), (void)mk.bone("tongue_2");
  if (!mk.why.empty()) return;
  const Vec3 M = mouthMiddle(field, mk.skeleton());
  const float bite = M.y - 0.0003f;  // the plane where the teeth meet
  const float upperZ = M.z + kTeethBack, lowerZ = upperZ + 0.0024f;
  const Arch upperArch(Vec3(0, bite, upperZ), 0.0235f, 0.026f), lowerArch(Vec3(0, bite, lowerZ), 0.0213f, 0.0242f);
  const Pulls head = mk.pulls({{"head", 1}}), jaw = mk.pulls({{"jaw", 1}});
  // ---- the teeth: fourteen in each arch, the upper with the head and the lower with the jaw
  {
    Mesh m;
    for (int row = 0; row < 2; ++row) {
      const bool top = row == 0;
      const Tooth* set = top ? kUpper : kLower;
      for (float sgn : {1.0f, -1.0f}) {
        float d = 0;
        for (int k = 0; k < 7; ++k) {
          const float mid = d + set[k].wide * 0.5e-3f;
          d += set[k].wide * 1e-3f + 0.00012f;
          addTooth(m, top ? upperArch : lowerArch, mid * sgn, set[k], top, bite, top ? head : jaw);
        }
      }
    }
    m.computeNormals();
    m.computeTangents();
    parts.push_back({"teeth", std::move(m)});
  }
  // ---- the gums: a soft ridge along each arch over the teeth's necks, closed at each end
  {
    Mesh m;
    for (int row = 0; row < 2; ++row) {
      const bool top = row == 0;
      const Tooth* set = top ? kUpper : kLower;
      const Arch& arch = top ? upperArch : lowerArch;
      const float sgn = top ? 1.0f : -1.0f;
      const float D = archLength(set) + 0.0006f;
      const int rings = 48, around = 10;
      const size_t firstTri = m.indices.size();
      const uint32_t first = static_cast<uint32_t>(m.positions.size());
      for (int r = 0; r < rings; ++r) {
        const float d = -D + 2 * D * static_cast<float>(r) / (rings - 1);
        const Tooth& t = toothAt(set, std::fabs(d));
        Vec3 along, out;
        arch.frame(d, along, out);
        const float th = t.thick * 1e-3f;
        Vec3 c = arch.place(d) - out * (th * 0.5f);
        c.y = bite - sgn * t.over * 1e-3f + sgn * (t.tall * 1e-3f + 0.0012f);
        // thinner toward the ends, where it rounds off
        const float end = std::min(1.0f, (D - std::fabs(d)) / 0.003f);
        const float halfOut = (th * 0.5f + 0.0013f) * (0.4f + 0.6f * std::sqrt(end)), halfUp = 0.0032f * (0.4f + 0.6f * std::sqrt(end));
        for (int j = 0; j < around; ++j) {
          const float a = kTurn * static_cast<float>(j) / around;
          Vec3 p = c + out * (halfOut * std::cos(a));
          p.y += halfUp * std::sin(a);
          Maker::point(m, p, out, Vec2(static_cast<float>(j) / around, static_cast<float>(r) / rings), top ? head : jaw);
        }
      }
      joinRings(m, first, rings, around, false);
      for (int e = 0; e < 2; ++e) {
        const float d = e == 0 ? -D - 0.001f : D + 0.001f;
        const Tooth& t = toothAt(set, D);
        Vec3 c = arch.place(d);
        Vec3 along, out;
        arch.frame(d, along, out);
        c = c - out * (t.thick * 0.5e-3f);
        c.y = bite - sgn * t.over * 1e-3f + sgn * (t.tall * 1e-3f + 0.0012f);
        const uint32_t tip = Maker::point(m, c, along, Vec2(0.5f, static_cast<float>(e)), top ? head : jaw);
        fan(m, tip, first + static_cast<uint32_t>(e == 0 ? 0 : (rings - 1) * around), around, e == 0);
      }
      outward(m, firstTri);
    }
    m.computeNormals();
    m.computeTangents();
    parts.push_back({"gums", std::move(m)});
  }
  // ---- the tongue: a flattened round lying in the lower arch, its tip behind the lower front teeth, a groove
  // along its top; its front half on the tongue's tip bone
  {
    Mesh m;
    const float rx = 0.016f, ry = 0.0065f, rz = 0.019f;
    const Vec3 tc(0, bite - 0.0085f, lowerZ + 0.0085f + rz);
    const int rings = 14, around = 20;
    const uint32_t first = static_cast<uint32_t>(m.positions.size());
    for (int r = 1; r < rings; ++r) {
      const float th = kPi * static_cast<float>(r) / rings;  // from its tip (front) to its root (back)
      for (int j = 0; j < around; ++j) {
        const float a = kTurn * static_cast<float>(j) / around;
        const float dz = -std::cos(th), dx = std::sin(th) * std::cos(a), dy = std::sin(th) * std::sin(a);
        const float narrow = 0.78f + 0.22f * (dz + 1) * 0.5f;
        Vec3 p = tc + Vec3(dx * rx * narrow, dy * ry * (dy < 0 ? 1.2f : 1.0f), dz * rz);
        if (dy > 0) p.y -= 0.0007f * std::exp(-(p.x * p.x) / (0.003f * 0.003f)) * dy;
        const float tip = smoothstep(tc.z, tc.z - rz, p.z);
        Maker::point(m, p, normalize(Vec3(dx, dy, dz)), Vec2(static_cast<float>(j) / around, static_cast<float>(r) / rings),
                     mk.pulls({{"tongue", 1 - tip}, {"tongue_2", tip}}));
      }
    }
    joinRings(m, first, rings - 1, around, false);
    const uint32_t front = Maker::point(m, tc - Vec3(0, 0, rz), Vec3(0, 0, -1), Vec2(0.5f, 0), mk.pulls({{"tongue_2", 1}}));
    const uint32_t back = Maker::point(m, tc + Vec3(0, 0, rz), Vec3(0, 0, 1), Vec2(0.5f, 1), mk.pulls({{"tongue", 1}}));
    fan(m, front, first, around, true);
    fan(m, back, first + static_cast<uint32_t>((rings - 2) * around), around, false);
    outward(m, 0);
    m.computeNormals();
    m.computeTangents();
    parts.push_back({"tongue", std::move(m)});
  }
}

}  // namespace

std::vector<BodyPart> makeFace(const Skeleton& s, const FieldFn& field, const FaceSpec& f, std::string* why) {
  Maker mk(s);
  std::vector<BodyPart> parts;
  makeEyes(mk, f, parts);
  makeLashes(mk, f, parts);
  makeBrows(mk, field, parts);
  makeEars(mk, parts);
  makeMouth(mk, field, parts);
  if (why) *why = mk.why;
  if (!mk.why.empty()) return {};
  return parts;
}

}  // namespace loop::anim
