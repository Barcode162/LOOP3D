#include "engine/anim/hair.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "engine/anim/cage.h"

namespace loop::anim {
namespace {

// the same numbers on every machine
struct Dice {
  uint32_t s;
  explicit Dice(uint32_t seed) : s(seed * 2654435761u + 0x9e3779b9u) {}
  float next() {
    s ^= s << 13, s ^= s >> 17, s ^= s << 5;
    return static_cast<float>(s >> 8) / 16777216.0f;
  }
  float pm() { return next() * 2 - 1; }
};

Vec3 slopeOf(const FieldFn& f, Vec3 p) {
  const float h = 3e-4f;
  const Vec3 g(f(p + Vec3(h, 0, 0)) - f(p - Vec3(h, 0, 0)), f(p + Vec3(0, h, 0)) - f(p - Vec3(0, h, 0)),
               f(p + Vec3(0, 0, h)) - f(p - Vec3(0, 0, h)));
  return lengthSq(g) > 1e-20f ? normalize(g) : Vec3(0, 1, 0);
}

Vec3 along(Vec3 v, Vec3 n) {  // v laid on the surface facing n
  const Vec3 t = v - n * dot(v, n);
  return lengthSq(t) > 1e-10f ? normalize(t) : Vec3(0);
}

}  // namespace

Mesh growHair(const Groom& g, const FieldFn& field, const FieldFn& cover, Vec3 hc, const Pulls& pull) {
  Mesh m;
  if (!g.on || g.clumps <= 0) return m;
  // the way it is combed: back over the top, and so down at the sides and the back
  const Vec3 comb = normalize(Vec3(0, -0.45f, 1));
  // roots: directions spread evenly round the head's middle (a Fibonacci sphere), kept where the hair grows;
  // first counted on a coarse sphere, so about `clumps` are kept
  auto direction = [](int i, int n, Dice& d) {
    const float y = 1 - 2 * (static_cast<float>(i) + 0.5f) / static_cast<float>(n);
    const float r = std::sqrt(std::max(0.0f, 1 - y * y)), a = static_cast<float>(i) * 2.39996323f + 0.35f * d.pm() / std::sqrt(static_cast<float>(n) * 0.001f + 1);
    return normalize(Vec3(r * std::cos(a), y, r * std::sin(a)));
  };
  int kept = 0;
  {
    Dice d(g.seed);
    for (int i = 0; i < 1500; ++i)
      if (cover(castOut(field, hc, direction(i, 1500, d), 0.3f, kInf)) < 0) ++kept;
  }
  if (kept == 0) return m;
  const int candidates = static_cast<int>(static_cast<float>(g.clumps) * 1500.0f / static_cast<float>(kept));
  Dice d(g.seed + 1);
  const int segs = static_cast<int>(kHairPoints / 2) - 1;
  const float tilt = 40 * kPi / 180;
  std::vector<Vec3> pts(segs + 1);
  for (int i = 0; i < candidates; ++i) {
    const Vec3 dir = direction(i, candidates, d);
    const Vec3 root = castOut(field, hc, dir, 0.3f, kInf);
    const float cv = cover(root);
    const float r1 = d.next(), r2 = d.next(), r3 = d.next(), r4 = d.pm(), r5 = d.pm();
    if (cv >= 0) continue;
    const float edge = smoothstep(0.0f, 0.014f, -cv);  // 0 at the hairline, 1 well inside it
    const Vec3 n = slopeOf(field, root);
    // its length by where it grows
    float len = g.sides;
    len += (g.back - len) * smoothstep(-0.1f, 0.6f, dir.z);
    len += (g.front - len) * smoothstep(0.2f, 0.7f, -dir.z) * smoothstep(0.1f, 0.5f, dir.y);
    len += (g.top - len) * smoothstep(0.45f, 0.85f, dir.y);
    len *= (0.75f + 0.5f * r1) * (0.55f + 0.45f * edge);
    const float high = g.lift + g.volume * r2 * (0.35f + 0.65f * smoothstep(0.3f, 0.85f, dir.y));
    const float w0 = g.width * (0.7f + 0.6f * r3) * (0.6f + 0.4f * edge);
    Vec3 flow = along(comb, n);
    if (lengthSq(flow) == 0) flow = along(Vec3(0, -1, 0), n);
    const Vec3 side0 = along(cross(n, flow), n);
    Vec3 way = normalize(n * 0.22f + flow * g.sweep + side0 * (0.25f * r4));
    // grown in steps, each keeping to its own height over the scalp
    const float step = len / segs;
    Vec3 p = root - n * 0.0012f;
    pts[0] = p;
    for (int k = 1; k <= segs; ++k) {
      const float t = static_cast<float>(k) / segs;
      const Vec3 nn = slopeOf(field, p);
      Vec3 f = along(comb, nn);
      way = normalize(way + f * (0.45f * g.sweep) + Vec3(0, -1, 0) * (g.fall * t) + along(cross(nn, f), nn) * (g.wave * r5 * std::sin(t * 4.0f + r1 * 6.0f)));
      const Vec3 prev = p;
      p = p + way * step;
      const float want = 0.0015f + high * smoothstep(0.0f, 0.4f, t), at = field(p);
      const Vec3 out = slopeOf(field, p);
      if (at < want) p = p + out * (want - at);
      else if (at > want + 0.006f) p = p - out * ((at - want - 0.006f) * 0.6f);
      way = normalize(p - prev);
      pts[static_cast<size_t>(k)] = p;
    }
    // the clump: a ribbon along it, tapering to the tip, its facing turned across its width
    const uint32_t first = static_cast<uint32_t>(m.positions.size());
    float arc = 0;
    for (int k = 0; k <= segs; ++k) {
      const float t = static_cast<float>(k) / segs;
      const Vec3 a = pts[static_cast<size_t>(std::max(0, k - 1))], b = pts[static_cast<size_t>(std::min(segs, k + 1))];
      const Vec3 T = normalize(b - a), nn = slopeOf(field, pts[static_cast<size_t>(k)]);
      Vec3 side = cross(T, nn);
      side = lengthSq(side) > 1e-10f ? normalize(side) : side0;
      const Vec3 N = normalize(cross(side, T));
      const float w = w0 * (1 - 0.82f * std::pow(t, 1.3f)) * 0.5f;
      if (k > 0) arc += length(pts[static_cast<size_t>(k)] - pts[static_cast<size_t>(k - 1)]);
      const Vec3 nl = normalize(N * std::cos(tilt) - side * std::sin(tilt)), nr = normalize(N * std::cos(tilt) + side * std::sin(tilt));
      m.addVertex(pts[static_cast<size_t>(k)] - side * w, nl, Vec2(0, arc)), m.pulls.push_back(pull);
      m.addVertex(pts[static_cast<size_t>(k)] + side * w, nr, Vec2(w0, arc)), m.pulls.push_back(pull);
    }
    for (int k = 0; k < segs; ++k) {
      const uint32_t l0 = first + 2 * static_cast<uint32_t>(k), r0 = l0 + 1, l1 = l0 + 2, r1i = l0 + 3;
      m.addTriangle(l0, r0, r1i), m.addTriangle(l0, r1i, l1);
    }
  }
  m.computeTangents();
  return m;
}

}  // namespace loop::anim
