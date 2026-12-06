// One human for every project: surfaces from fields (geometry/field.h), the body made of flesh and what it
// wears (anim/body.h), and every person standing on the library's standard human (words_people.cpp).
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>

#include "engine/anim/body.h"
#include "engine/anim/cage.h"
#include "engine/geometry/field.h"
#include "engine/script/scene_api.h"
#include "engine/script/vm.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::anim;
using namespace loop::script;

namespace {
// every edge is used once each way: a closed surface, all its faces turned the same way
bool closed(const Mesh& m) {
  std::map<std::pair<uint32_t, uint32_t>, int> edges;
  for (size_t t = 0; t + 2 < m.indices.size(); t += 3)
    for (int e = 0; e < 3; ++e) ++edges[{m.indices[t + e], m.indices[t + (e + 1) % 3]}];
  for (auto& [e, n] : edges)
    if (n != 1 || edges.count({e.second, e.first}) == 0) return false;
  return true;
}
}  // namespace

TEST(field_makes_a_closed_surface_the_right_size) {
  const float r = 0.3f;
  FieldOptions o;
  o.cell = 0.02f;
  Mesh m = meshField([&](Vec3 p) { return length(p) - r; }, AABB(Vec3(-0.5f), Vec3(0.5f)), o);
  CHECK(closed(m));
  const float want = 4.0f / 3.0f * kPi * r * r * r;
  CHECK(m.volume() > 0);  // facing out
  CHECK(std::fabs(m.volume() - want) < want * 0.03f);
  // every point on the surface, its normal pointing out
  float worst = 0;
  for (size_t i = 0; i < m.positions.size(); ++i) {
    worst = std::max(worst, std::fabs(length(m.positions[i]) - r));
    CHECK(dot(m.normals[i], normalize(m.positions[i])) > 0.95f);
  }
  CHECK(worst < 0.002f);
}

// A squashed piece's blend reaches past its round size (its distance is squashed too): the field must not jump
// where the piece stops being looked at, or the skin shows a seam there (the face's sides did, 2026-12-06).
TEST(a_squashed_piece_blends_without_a_seam) {
  std::vector<Flesh> flesh(2);
  flesh[0].a = flesh[0].b = Vec3(0.12f, 0.16f, 0), flesh[0].ra = flesh[0].rb = 0.1f, flesh[0].blend = 0;
  flesh[1].a = flesh[1].b = Vec3(0.12f, 0, 0), flesh[1].ra = flesh[1].rb = 0.02f, flesh[1].wide = 0.4f, flesh[1].blend = 0.04f;
  // the skin is where the field crosses zero: it must cross there smoothly, not jump across it
  int crossings = 0;
  float worst = 0, last = fleshField(flesh, Vec3(0.12f, 0.03f, 0));
  for (float y = 0.0301f; y < 0.09f; y += 0.0001f) {
    float d = fleshField(flesh, Vec3(0.12f, y, 0));
    if ((d < 0) != (last < 0)) ++crossings, worst = std::max({worst, std::fabs(d), std::fabs(last)});
    last = d;
  }
  CHECK(crossings == 1);
  CHECK(worst < 0.0003f);
}

TEST(body_skin_is_one_surface_and_cloth_lies_over_it) {
  // a little body: a trunk and an arm melting into it, a shirt over the trunk
  Skeleton s;
  s.add("trunk", -1, {0, 0.5f, 0});
  s.add("arm", 0, {0.25f, 0.4f, 0});
  s.bones[0].length = 0.6f, s.bones[1].length = 0.4f;
  s.bones[1].rest.rotation = Quat::axisAngle({0, 0, 1}, -1.2f);
  BodySpec spec;
  spec.cell = 0.01f;
  spec.triangles = 3000;
  spec.flesh = {{Vec3(0, 0.5f, 0), Vec3(0, 1.1f, 0), 0.15f, 0.13f, 1, 0.7f, 0.03f, false, {}, {}, {}},
                {Vec3(0.2f, 0.9f, 0), Vec3(0.55f, 1.0f, 0), 0.05f, 0.04f, 1, 1, 0.04f, false, {}, {}, {}}};
  Layer shirt;
  shirt.name = "shirt", shirt.thickness = 0.01f, shirt.triangles = 1500;
  shirt.covers = {{Vec3(0, 0.6f, 0), Vec3(0, 1.05f, 0), 0.2f}};
  spec.layers = {shirt};
  std::vector<BodyPart> parts = makeBody(spec, s);
  CHECK(parts.size() == 2 && parts[0].name == "skin" && parts[1].name == "shirt");
  if (parts.size() != 2) return;
  const Mesh& skin = parts[0].mesh;
  const Mesh& cloth = parts[1].mesh;
  CHECK(skin.triangleCount() <= 3000 && cloth.triangleCount() <= 1500 && cloth.triangleCount() > 200);
  // weighed: every point's pulls sum to one
  bool summed = skin.pulls.size() == skin.positions.size() && cloth.pulls.size() == cloth.positions.size();
  for (const Pulls& p : skin.pulls) {
    float sum = 0;
    for (float w : p.pull) sum += w;
    summed = summed && std::fabs(sum - 1) < 1e-3f;
  }
  CHECK(summed);
  // the shirt stands off the skin, never inside it (away from its hems and the arm's hole: those are cut
  // flat across, through the body)
  float closest = kInf;
  for (Vec3 p : cloth.positions)
    if (p.y > 0.63f && p.y < 1.02f && std::sqrt(p.x * p.x + p.z * p.z) < 0.17f) closest = std::min(closest, fleshField(spec.flesh, p));
  CHECK(closest > 0.004f);
  // no skin left deep under the shirt (it would only cost and show through when bent)
  int under = 0;
  for (Vec3 p : skin.positions)
    if (p.y > 0.7f && p.y < 0.95f && std::fabs(p.x) < 0.12f) ++under;
  CHECK(under == 0);
}

TEST(every_person_is_the_standard_human_with_hands_and_feet_where_they_go) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("let p = person(at: vec(1, 0, 2), facing: 0.7)\np.walk_to = vec(4, 0, 2)\n", "t.loop"));
  CHECK(vm.problems().empty());
  if (st.people.size() != 1) {
    CHECK(false);
    return;
  }
  for (int i = 0; i < 60; ++i) st.update(1.0f / 60);
  const Stage::Person& per = st.people[0];
  // its skin and clothes: skin, shirt, trousers, shoes, hair and its clumps, brows; and its face's own parts: the ears, the eyes' whites,
  // irises, pupils and corneas, the lashes, teeth, gums and tongue; each bent by its own copy of the bones
  CHECK(per.body.size() == 16);
  const anim::Skeleton& human = st.skeletons.at("human");
  CHECK(human.bones.size() >= 67);
  CHECK(per.bones.size() == human.bones.size());
  // the hands at the walker's wrists, the feet at its ankles
  auto bone = [&](const char* n) { return per.bones[static_cast<size_t>(human.find(n))].position; };
  auto joint = [&](const char* n) { return per.joints.empty() ? Vec3(kInf) : per.joints[static_cast<size_t>(per.skeleton->find(n))].position; };
  std::vector<Transform> w = per.animator->world();
  auto walker = [&](const char* n) { return w[static_cast<size_t>(per.skeleton->find(n))].position; };
  (void)joint;
  // a resting hand reaches the way the walker's does, as far as its own (longer) arm goes; the feet stand
  // where the walker's do
  for (const char* side : {"right", "left"}) {
    const Vec3 walkerArm = walker((std::string(side) + " wrist").c_str()) - walker((std::string(side) + " shoulder").c_str());
    const Vec3 bodyArm = bone((std::string(side) + "_hand").c_str()) - bone((std::string(side) + "_upper_arm").c_str());
    CHECK(dot(normalize(walkerArm), normalize(bodyArm)) > std::cos(0.1f));
  }
  CHECK(length(bone("right_foot") - walker("right ankle")) < 0.03f);
  CHECK(length(bone("left_foot") - walker("left ankle")) < 0.03f);
  // the bones' matrices are numbers, and the skin stands where the person does
  bool finite = true;
  for (const Mat4& m : st.scene.bends[static_cast<size_t>(per.body[0].second)])
    for (int c = 0; c < 4; ++c)
      for (int r = 0; r < 4; ++r) finite = finite && std::isfinite(m.m[c][r]);
  CHECK(finite);
  const Stage::Placed& skin = st.placed[static_cast<size_t>(per.body[0].first)];
  CHECK(length(skin.position - per.animator->position) < 1e-4f);
}

// Cloth hangs over a hollow as fabric does: it spans it (never further off the skin than its thickness and
// ease, never nearer than its thickness), its rim stays put, and with no ease it follows the skin as before.
TEST(cloth_drapes_over_a_hollow_within_its_ease) {
  // a floor with a round hollow 3 cm deep in it
  const FieldFn floorWithHollow = [](Vec3 p) { return std::max(p.y, 0.03f - length(p)); };
  const float t = 0.004f, ease = 0.012f;
  auto cloth = [&]() {
    EditMesh m;
    const int n = 21;
    for (int j = 0; j < n; ++j)
      for (int i = 0; i < n; ++i) {
        const float x = -0.1f + 0.2f * i / (n - 1), z = -0.1f + 0.2f * j / (n - 1), r = std::sqrt(x * x + z * z);
        m.addPoint(Vec3(x, (r < 0.03f ? -std::sqrt(0.03f * 0.03f - r * r) : 0.0f) + t, z));
      }
    for (int j = 0; j + 1 < n; ++j)
      for (int i = 0; i + 1 < n; ++i) {
        const uint32_t a = static_cast<uint32_t>(j * n + i);
        m.addFace({a, a + 1, a + 1 + n, a + n});
      }
    return m;
  };
  EditMesh still = cloth(), hung = cloth();
  drape(still, floorWithHollow, t, 0);
  drape(hung, floorWithHollow, t, ease);
  const size_t mid = 10 * 21 + 10;
  CHECK(length(still.points[mid].pos - cloth().points[mid].pos) < 1e-6f);
  CHECK(hung.points[mid].pos.y > still.points[mid].pos.y + 0.008f);  // it spans the hollow
  float nearest = 1, furthest = 0;
  for (const EditMesh::Point& p : hung.points) {
    const float d = floorWithHollow(p.pos);
    nearest = std::min(nearest, d), furthest = std::max(furthest, d);
  }
  CHECK(nearest > t - 0.0005f && furthest < t + ease + 0.0005f);
  CHECK(length(hung.points[0].pos - cloth().points[0].pos) < 1e-6f);  // the rim stays
}
