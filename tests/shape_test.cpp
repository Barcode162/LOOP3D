// The body's shapes (docs/HUMAN.md, part 3): sliders that morph the one standard body (the same points and
// triangles, moved), heavier or thinner, stronger or softer, a bigger or smaller nose; the clothes stay over
// the skin in every shape, and the eyes and teeth, which the bones place, stay where they are.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "engine/anim/body.h"
#include "engine/script/scene_api.h"
#include "engine/script/vm.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::script;

namespace {
struct People {
  Vm vm;
  Stage st;
  bool ok = false;
  explicit People(const std::string& script) {
    installStandardLibrary(vm);
    installSceneApi(vm, st);
    ok = vm.load(script, "t.loop");
  }
  // a part of a person, as made (in the body's own space, standing at rest)
  const Mesh& part(size_t who, const std::string& material) {
    static const Mesh none;
    for (auto& [pi, bend] : st.people[who].body) {
      const MeshInstance& in = st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(pi)].instance)];
      if (st.scene.materials[static_cast<size_t>(in.material)].name == material) return st.scene.meshes[static_cast<size_t>(in.mesh)];
    }
    return none;
  }
};

// how far the skin reaches in a slice of the body: out to the side and out in front (from the middle)
struct Reach {
  float side = 0, front = 0;
};
Reach reachIn(const Mesh& m, float lo, float hi, float within) {
  Reach r;
  for (Vec3 p : m.positions)
    if (p.y >= lo && p.y <= hi && std::fabs(p.x) < within) r.side = std::max(r.side, std::fabs(p.x)), r.front = std::max(r.front, -p.z);
  return r;
}

float hit(const Mesh& m, Vec3 o, Vec3 d) {
  float best = kInf;
  for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
    const Vec3 a = m.positions[m.indices[t]], b = m.positions[m.indices[t + 1]], c = m.positions[m.indices[t + 2]];
    const Vec3 e1 = b - a, e2 = c - a, p = cross(d, e2);
    const float det = dot(e1, p);
    if (std::fabs(det) < 1e-12f) continue;
    const Vec3 s = o - a;
    const float u = dot(s, p) / det;
    if (u < 0 || u > 1) continue;
    const Vec3 q = cross(s, e1);
    const float v = dot(d, q) / det;
    if (v < 0 || u + v > 1) continue;
    const float tt = dot(e2, q) / det;
    if (tt > 1e-6f && tt < best) best = tt;
  }
  return best;
}
}  // namespace

TEST(shape_sliders_morph_the_one_body_heavier_thinner_stronger) {
  People p(
      "person(at: vec(0, 0, 0), facing: 0)\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {weight: 1})\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {weight: -1})\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {muscle: 1})\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {nose: 1, weight: 0.5})\n");
  CHECK(p.ok);
  if (!p.ok) return;
  // the same points and triangles in every shape, part for part
  bool same = true;
  for (size_t who = 1; who < 5; ++who)
    for (size_t k = 0; k < p.st.people[0].body.size(); ++k) {
      const auto mesh = [&](size_t w) -> const Mesh& {
        return p.st.scene.meshes[static_cast<size_t>(p.st.scene.instances[static_cast<size_t>(p.st.placed[static_cast<size_t>(p.st.people[w].body[k].first)].instance)].mesh)];
      };
      same = same && mesh(who).positions.size() == mesh(0).positions.size() && mesh(who).indices == mesh(0).indices;
    }
  CHECK(same);
  // the belly (under the shirt, where the skin is left out): wider and further out on the heavy one, less on
  // the thin one
  const Reach mid = reachIn(p.part(0, "fabric"), 1.04f, 1.1f, 0.2f), heavy = reachIn(p.part(1, "fabric"), 1.04f, 1.1f, 0.2f),
              thin = reachIn(p.part(2, "fabric"), 1.04f, 1.1f, 0.2f);
  std::printf("    the waist, out to the side and in front: thin %.0f %.0f mm, standard %.0f %.0f, heavy %.0f %.0f\n", thin.side * 1000, thin.front * 1000,
              mid.side * 1000, mid.front * 1000, heavy.side * 1000, heavy.front * 1000);
  CHECK(heavy.side > mid.side + 0.01f && heavy.front > mid.front + 0.01f);
  CHECK(thin.side < mid.side - 0.005f && thin.front < mid.front - 0.005f);
  // the forearm: thicker on the strong one (round the left one, a third of the way down)
  auto arm = [&](size_t who) {
    float most = 0;
    const Vec3 a(-0.411f, 1.204f, 0), b(-0.5946f, 1.0205f, -0.0156f), mid = a + (b - a) * 0.33f, way = normalize(b - a);
    for (Vec3 q : p.part(who, "skin").positions)
      if (std::fabs(dot(q - mid, way)) < 0.01f && length(q - mid) < 0.09f) most = std::max(most, length((q - mid) - way * dot(q - mid, way)));
    return most;
  };
  std::printf("    the forearm's thickness: standard %.1f mm, strong %.1f\n", arm(0) * 2000, arm(3) * 2000);
  CHECK(arm(3) > arm(0) * 1.05f);
  // the nose: further out on the one with a bigger nose
  auto nose = [&](size_t who) {
    float most = 0;
    for (Vec3 q : p.part(who, "skin").positions)
      if (std::fabs(q.x) < 0.004f && q.y > 1.6f && q.y < 1.63f) most = std::max(most, -q.z);
    return most;
  };
  std::printf("    the nose's tip: standard %.1f mm out, bigger %.1f\n", nose(0) * 1000, nose(4) * 1000);
  CHECK(nose(4) > nose(0) + 0.0015f);
  // the eyes and the teeth stay where the bones put them
  float moved = 0;
  for (const char* m : {"eye white", "tooth", "cornea"})
    for (size_t i = 0; i < p.part(0, m).positions.size(); ++i) moved = std::max(moved, length(p.part(1, m).positions[i] - p.part(0, m).positions[i]));
  CHECK(moved < 1e-6f);
}

TEST(shape_clothes_stay_over_the_skin_in_every_shape) {
  People p(
      "person(at: vec(0, 0, 0), facing: 0)\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {weight: 1, muscle: 1})\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {weight: -1, muscle: -1})\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {female: 1})\n");
  CHECK(p.ok);
  if (!p.ok) return;
  // no skin through the clothes: from each point of skin with a shirt or trousers just under it (inward along
  // its facing, within 2 cm), the cloth is over it too (outward)
  for (size_t who = 0; who < 4; ++who) {
    const Mesh& skin = p.part(who, "skin");
    int bare = 0;
    for (const char* cloth : {"fabric", "trousers"}) {
      const Mesh& c = p.part(who, cloth);
      for (size_t i = 0; i < skin.positions.size(); i += 3) {
        const Vec3 q = skin.positions[i], n = normalize(skin.normals[i]);
        if (hit(c, q, -n) > 0.02f) continue;
        if (hit(c, q + n * 1e-4f, n) > 0.03f) ++bare;
      }
    }
    std::printf("    shape %zu: %d points of skin through the clothes\n", who, bare);
    CHECK(bare == 0);
  }
}

TEST(shape_a_shape_the_body_has_not_is_refused_by_name) {
  People p("person(at: vec(0, 0, 0), facing: 0, shape: {wieght: 1})\n");
  CHECK(!p.ok);
  const std::string said = p.vm.problems().empty() ? "" : p.vm.problems()[0].text();
  std::printf("    %s\n", said.c_str());
  CHECK(said.find("wieght") != std::string::npos && said.find("weight") != std::string::npos);
}
