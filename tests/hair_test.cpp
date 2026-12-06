// The head's finish (docs/HUMAN.md, parts 5 and 6): the skin refined onto its sculpt where it has detail, the
// hair grown from a groom, and the skin's two shines with light wrapping under it, which never adds light.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "engine/anim/hair.h"
#include "engine/geometry/refine.h"
#include "engine/render/bsdf.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::anim;

namespace {

float smallestAngle(const Mesh& m) {
  float least = kPi;
  for (size_t t = 0; t + 2 < m.indices.size(); t += 3)
    for (int k = 0; k < 3; ++k) {
      const Vec3 a = m.positions[m.indices[t + k]], b = m.positions[m.indices[t + (k + 1) % 3]], c = m.positions[m.indices[t + (k + 2) % 3]];
      const Vec3 u = b - a, v = c - a;
      const float lu = length(u), lv = length(v);
      if (lu > 0 && lv > 0) least = std::min(least, std::acos(std::clamp(dot(u, v) / (lu * lv), -1.0f, 1.0f)));
    }
  return least;
}

// A coarse ball refined onto a true sphere: new points lie on it, the two sides stay mirror images, triangles
// stay well shaped, and a point the caller keeps is never moved or split round.
TEST(refine_presses_new_points_onto_the_sculpt_alike_on_both_sides) {
  const float r = 0.1f;
  Mesh m = shapes::icosphere(r, 1);
  auto field = [&](Vec3 p) { return length(p) - r; };
  const size_t before = m.triangleCount();
  const float before_angle = smallestAngle(m);
  const Vec3 kept = m.positions[0], twin = Vec3(-kept.x, kept.y, kept.z);
  size_t added = refineOnto(m, field, [](Vec3) { return true; }, [&](Vec3 p) { return length(p - kept) < 1e-6f || length(p - twin) < 1e-6f; }, {});
  CHECK(added > 0 && m.triangleCount() == before + added);
  float off = 0;
  for (Vec3 p : m.positions) off = std::max(off, std::fabs(field(p)));
  CHECK(off < 2e-4f);
  // every point has its twin across x = 0
  int lonely = 0;
  for (Vec3 p : m.positions) {
    bool has = false;
    for (Vec3 q : m.positions) has = has || length(q - Vec3(-p.x, p.y, p.z)) < 1e-5f;
    lonely += has ? 0 : 1;
  }
  if (lonely) std::printf("    %d of %zu points without a twin\n", lonely, m.positions.size());
  CHECK(lonely == 0);
  // no thin triangles: longest-edge splitting keeps them near the shape they started with
  const float after_angle = smallestAngle(m);
  if (after_angle < before_angle * 0.5f) std::printf("    smallest angle %.1f -> %.1f degrees\n", before_angle * 180 / kPi, after_angle * 180 / kPi);
  CHECK(after_angle > before_angle * 0.5f);
  // the kept point: still there, and no edge from it was split (its triangles keep their far corners)
  int at = 0;
  for (Vec3 p : m.positions) at += length(p - kept) < 1e-6f ? 1 : 0;
  CHECK(at == 1);
  // a limit stops it
  Mesh small = shapes::icosphere(r, 1);
  refineOnto(small, field, [](Vec3) { return true; }, [](Vec3) { return false; }, RefineOptions{1e-5f, 1e-4f, 0, 2e-4f, 6, before * 3});
  CHECK(small.triangleCount() <= before * 3 + before);
}

// Hair on a round head: about as many clumps as the groom asks, each a ribbon that leaves the scalp and stays
// over it, only where the hair grows, its facing turned across its width.
TEST(hair_grows_from_the_groom_over_the_scalp) {
  const Vec3 c(0, 1.7f, 0);
  const float r = 0.09f;
  auto field = [&](Vec3 p) { return length(p - c) - r; };
  auto cover = [&](Vec3 p) { return c.y + 0.01f - p.y; };  // grows above the middle
  Groom g;
  g.on = true, g.clumps = 600;
  Pulls pull;
  pull.bone[0] = 3, pull.pull[0] = 1;
  const Mesh h = growHair(g, field, cover, c, pull);
  const size_t clumps = h.positions.size() / kHairPoints;
  CHECK(h.positions.size() % kHairPoints == 0);
  CHECK(clumps > 480 && clumps < 720);
  CHECK(h.triangleCount() == clumps * (kHairPoints - 2));
  CHECK(h.pulls.size() == h.positions.size() && h.normals.size() == h.positions.size());
  int inside = 0, below = 0, wrongBone = 0;
  float longest = 0;
  for (size_t i = 0; i < h.positions.size(); ++i) {
    const Vec3 p = h.positions[i];
    const size_t step = (i % kHairPoints) / 2;
    if (step >= 1 && field(p) < 0.0005f) ++inside;  // the root dips in to hold; the rest lies over the scalp
    if (step == 0 && cover(p) >= 0.002f) ++below;
    if (h.pulls[i].bone[0] != 3 || h.pulls[i].pull[0] != 1) ++wrongBone;
    if (step == 0) longest = std::max(longest, length(h.positions[i + kHairPoints - 2] - p));
  }
  CHECK(inside == 0);
  CHECK(below == 0);
  CHECK(wrongBone == 0);
  CHECK(longest > 0.03f && longest < 0.12f);
  // the two sides of a ribbon face apart (turned 40 degrees each way), so a lamp makes a band across it
  float spread = 0;
  for (size_t i = 0; i + 1 < h.normals.size(); i += 2) spread += std::acos(std::clamp(dot(h.normals[i], h.normals[i + 1]), -1.0f, 1.0f));
  spread /= static_cast<float>(h.normals.size() / 2);
  CHECK(spread > 1.2f && spread < 1.6f);
  // the same groom grows the same hair; none when it is off
  const Mesh again = growHair(g, field, cover, c, pull);
  CHECK(again.positions.size() == h.positions.size() && length(again.positions.back() - h.positions.back()) < 1e-6f);
  g.on = false;
  CHECK(growHair(g, field, cover, c, pull).positions.empty());
}

// Skin's light: two shines and light wrapping past the shadow's edge, red furthest. Never more out than in,
// and still about as bright as plain diffuse.
TEST(skin_light_never_gains_energy) {
  Rng rng(3);
  for (float rough : {0.3f, 0.6f, 0.9f}) {
    Bsdf b;
    b.n = {0, 0, 1}, b.t = {1, 0, 0}, b.b = {0, 1, 0};
    b.alpha = (rough * 0.75f) * (rough * 0.75f), b.alpha2 = std::min(rough * 1.3f, 1.0f) * std::min(rough * 1.3f, 1.0f);
    b.lobe2 = 0.15f;
    b.wrap = Vec3(1, 0.4f, 0.3f) * 0.35f;
    b.diffuse = Vec3(1);
    b.f0 = Vec3(0.028f);
    for (float lean : {0.2f, 0.6f, 0.95f}) {
      const Vec3 wo = normalize(Vec3{std::sqrt(1 - lean * lean), 0, lean});
      b.finalize(wo);
      Vec3 sum{0};
      const int n = 40000;
      for (int i = 0; i < n; ++i) {
        Bsdf::Sample s;
        if (b.sample(wo, {rng.uniform(), rng.uniform(), rng.uniform()}, s)) sum += s.weight;
      }
      sum = sum / static_cast<float>(n);
      const float most = std::max(sum.x, std::max(sum.y, sum.z)), least = std::min(sum.x, std::min(sum.y, sum.z));
      if (most > 1.02f || least < 0.6f) std::printf("    rough %.1f lean %.2f: %.3f %.3f %.3f\n", rough, lean, sum.x, sum.y, sum.z);
      CHECK(most <= 1.02f);
      CHECK(least > 0.6f);
    }
    // near the shadow's edge the light under the skin keeps it lit (red most), where plain diffuse fades out
    const Vec3 wo = normalize(Vec3{0.3f, 0, 0.95f});
    b.finalize(wo);
    float pdf = 0;
    const Vec3 edge = b.eval(wo, normalize(Vec3{-1, 0, 0.05f}), pdf);
    const float plain = 0.05f / std::sqrt(1.0025f) * kInvPi;
    CHECK(edge.x > 2 * plain && edge.x > edge.y && edge.y > edge.z);
  }
}

}  // namespace
