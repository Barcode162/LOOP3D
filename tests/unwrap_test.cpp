// The unwrap (geometry/unwrap.h; docs/HUMAN.md, part 5): a surface laid flat the way a modeller lays out a
// character, so a pattern drawn flat lies on it at its true size and goes where the surface goes. A tube opens
// along its hidden side into a true rectangle; the standard person's skin and clothes carry the cage's unwrap
// (anim/cage.h): nothing folded over, true size, the seams where a modeller puts them, and no seam shows in the
// shading or opens when the body is reshaped.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>

#include "engine/geometry/unwrap.h"
#include "engine/script/scene_api.h"
#include "engine/script/vm.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::script;

namespace {
// the share of a mesh's area whose lengths the unwrap keeps within `within` either way; its triangles laid face
// down; and the sheet's area over the surface's
struct Laid {
  float even = 0, scale = 0, folded = 0;  // folded: the share of the area laid face down
  int turned = 0;
};
Laid laidOf(const Mesh& m, float within) {
  Laid l;
  double total = 0, sheet = 0, even = 0, folded = 0;
  for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
    const uint32_t i = m.indices[t], j = m.indices[t + 1], k = m.indices[t + 2];
    const Vec3 a = m.positions[i], e1 = m.positions[j] - a, e2 = m.positions[k] - a;
    const Vec2 ua = m.uvs[i], d1 = m.uvs[j] - ua, d2 = m.uvs[k] - ua;
    const double area = 0.5 * length(cross(e1, e2)), flat = 0.5 * (d1.x * d2.y - d2.x * d1.y);
    total += area, sheet += flat;
    if (flat <= 0) {
      folded += area;
      ++l.turned;
      continue;
    }
    // the triangle's own flat shape, and the map from it to the sheet; its two scales
    const float l1 = length(e1);
    if (l1 <= 0) continue;
    const Vec3 x1 = e1 * (1 / l1);
    const float ox = dot(e2, x1), oy = length(cross(x1, e2));
    if (oy <= 0) continue;
    const float j0x = d1.x / l1, j0y = d1.y / l1, j1x = (d2.x - j0x * ox) / oy, j1y = (d2.y - j0y * ox) / oy;
    const float E = 0.5f * (j0x + j1y), F = 0.5f * (j0x - j1y), G = 0.5f * (j0y + j1x), H = 0.5f * (j0y - j1x);
    const float Q = std::sqrt(E * E + H * H), R = std::sqrt(F * F + G * G);
    if (Q + R <= 1 + within && std::fabs(Q - R) >= 1 / (1 + within)) even += area;
  }
  l.even = total > 0 ? static_cast<float>(even / total) : 0;
  l.scale = total > 0 ? static_cast<float>(sheet / total) : 0;
  l.folded = total > 0 ? static_cast<float>(folded / total) : 0;
  return l;
}

struct People {
  Vm vm;
  Stage st;
  bool ok = false;
  explicit People(const std::string& script) {
    installStandardLibrary(vm);
    installSceneApi(vm, st);
    ok = vm.load(script, "t.loop");
  }
  const Mesh& part(size_t who, const std::string& material) {
    static const Mesh none;
    for (auto& [pi, bend] : st.people[who].body) {
      const MeshInstance& in = st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(pi)].instance)];
      if (st.scene.materials[static_cast<size_t>(in.material)].name == material) return st.scene.meshes[static_cast<size_t>(in.mesh)];
    }
    return none;
  }
};
}  // namespace

TEST(an_unwrap_opens_a_tube_along_its_hidden_side_into_its_true_size) {
  // a tube 40 cm long, 5 cm round, open at both ends; its hidden side faces +x
  EditMesh m;
  const int around = 16, along = 10;
  for (int j = 0; j <= along; ++j)
    for (int i = 0; i < around; ++i) {
      const float a = kTwoPi * static_cast<float>(i) / around;
      m.addPoint({0.05f * std::cos(a), 0.04f * static_cast<float>(j), 0.05f * std::sin(a)});
    }
  for (int j = 0; j < along; ++j)
    for (int i = 0; i < around; ++i) {
      const uint32_t a = static_cast<uint32_t>(j * around + i), b = static_cast<uint32_t>(j * around + (i + 1) % around);
      m.addFace({a, a + around, b + around, b});
    }
  UnwrapIsland tube;
  tube.hide = {1, 0, 0};
  tube.joinOpenings = true;
  UnwrapReport r;
  CHECK(unwrap(m, std::vector<int>(m.faces.size(), 0), {{0, tube}}, 0.02f, &r) == "");
  std::printf("    the tube: %d island, %d folded, %.3f of it true to 20%%, the sheet %.3f of its size\n", r.islands, r.turned, r.even, r.scale);
  CHECK(r.islands == 1 && r.turned == 0);
  CHECK(r.even > 0.999f);
  CHECK(std::fabs(r.scale - 1) < 0.01f);
  // the seam: the points with two places on the sheet are the ones on the hidden side
  std::map<uint32_t, std::vector<Vec2>> placesOf;
  for (const EditMesh::Face& f : m.faces)
    for (const EditMesh::Corner& c : f.corners) placesOf[c.point].push_back(c.uv);
  int seam = 0;
  bool hidden = true;
  for (auto& [p, uvs] : placesOf) {
    bool two = false;
    for (const Vec2& u : uvs) two = two || length(u - uvs[0]) > 1e-4f;
    if (two) ++seam, hidden = hidden && m.points[p].pos.x > 0.049f;
  }
  CHECK(seam == along + 1 && hidden);
  // a square on the sheet is a square on the tube: round it is 2 pi r (as its sixteen sides), along it 40 cm
  float lo = 1e9f, hi = -1e9f, left = 1e9f, right = -1e9f;
  for (const EditMesh::Face& f : m.faces)
    for (const EditMesh::Corner& c : f.corners) lo = std::min(lo, c.uv.y), hi = std::max(hi, c.uv.y), left = std::min(left, c.uv.x), right = std::max(right, c.uv.x);
  const float round = 16 * 2 * 0.05f * std::sin(kPi / 16);
  CHECK(std::fabs((hi - lo) - 0.4f) < 0.004f || std::fabs((right - left) - 0.4f) < 0.004f);
  CHECK(std::fabs(std::min(hi - lo, right - left) - round) < 0.004f);
}

TEST(the_persons_skin_has_its_own_map_laid_flat_like_a_modellers) {
  const auto t0 = std::chrono::steady_clock::now();
  People p(
      "person(at: vec(0, 0, 0), facing: 0)\n"
      "person(at: vec(0, 0, 0), facing: 0, shape: {weight: 1, muscle: 1, nose: -1})\n");
  const double made = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
  CHECK(p.ok);
  if (!p.ok) return;
  const Mesh& skin = p.part(0, "skin");
  CHECK(!skin.positions.empty() && skin.uvs.size() == skin.positions.size());
  if (skin.uvs.size() != skin.positions.size() || skin.positions.empty()) return;
  // nothing folded over, true size, and nearly all of it true to a fifth
  const Laid l = laidOf(skin, 0.2f), tight = laidOf(skin, 0.1f);
  // its islands: pieces joined point to point on the sheet, each in its own place
  std::vector<int> pieceOf(skin.positions.size(), -1);
  int pieces = 0;
  {
    std::vector<std::vector<uint32_t>> next(skin.positions.size());
    for (size_t t = 0; t + 2 < skin.indices.size(); t += 3)
      for (int e = 0; e < 3; ++e) next[skin.indices[t + e]].push_back(skin.indices[t + (e + 1) % 3]);
    for (size_t s = 0; s < skin.positions.size(); ++s) {
      if (pieceOf[s] >= 0 || next[s].empty()) continue;
      std::vector<uint32_t> todo{static_cast<uint32_t>(s)};
      pieceOf[s] = pieces;
      while (!todo.empty()) {
        const uint32_t i = todo.back();
        todo.pop_back();
        for (uint32_t j : next[i])
          if (pieceOf[j] < 0) pieceOf[j] = pieces, todo.push_back(j);
      }
      ++pieces;
    }
  }
  std::vector<Vec2> lo(static_cast<size_t>(pieces), Vec2(1e9f, 1e9f)), hi(static_cast<size_t>(pieces), Vec2(-1e9f, -1e9f));
  for (size_t i = 0; i < skin.positions.size(); ++i)
    if (pieceOf[i] >= 0) {
      const size_t k = static_cast<size_t>(pieceOf[i]);
      lo[k] = Vec2(std::min(lo[k].x, skin.uvs[i].x), std::min(lo[k].y, skin.uvs[i].y));
      hi[k] = Vec2(std::max(hi[k].x, skin.uvs[i].x), std::max(hi[k].y, skin.uvs[i].y));
    }
  bool apart = true;
  for (size_t a = 0; a < lo.size(); ++a)
    for (size_t b = a + 1; b < lo.size(); ++b)
      apart = apart && (hi[a].x < lo[b].x || hi[b].x < lo[a].x || hi[a].y < lo[b].y || hi[b].y < lo[a].y);
  // the seams: the points with two places on the sheet
  const std::vector<uint32_t> place = skin.places();
  std::map<uint32_t, std::vector<uint32_t>> at;
  for (size_t i = 0; i < place.size(); ++i) at[place[i]].push_back(static_cast<uint32_t>(i));
  int seamPoints = 0, onTheFace = 0, armOut = 0, armSeam = 0;
  bool oneShade = true;
  for (auto& [first, vs] : at) {
    if (vs.size() < 2) continue;
    ++seamPoints;
    const Vec3 q = skin.positions[first], n = skin.normals[first];
    for (uint32_t v : vs) oneShade = oneShade && skin.normals[v].x == n.x && skin.normals[v].y == n.y && skin.normals[v].z == n.z;
    // the face, from the chin to the brow, in front: none but where the lips meet (the mouth's lining begins)
    if (q.y > 1.5f && q.z < -0.05f && n.z < -0.6f && std::fabs(q.x) < 0.07f && !(std::fabs(q.x) < 0.03f && q.y > 1.57f && q.y < 1.595f)) {
      ++onTheFace;
    }
    // the upper arms (between shoulder and elbow): the seam runs on the side toward the body
    if (std::fabs(q.x) > 0.24f && std::fabs(q.x) < 0.38f && q.y > 1.1f && q.y < 1.4f) ++armSeam, armOut += n.x * q.x > 0.3f * std::fabs(q.x);
  }
  // the reshaped body keeps every seam shut: as many places as the standard one
  const Mesh& heavy = p.part(1, "skin");
  std::map<uint32_t, int> heavyPlaces, restPlaces;
  for (uint32_t x : heavy.places()) heavyPlaces[x] = 1;
  for (uint32_t x : place) restPlaces[x] = 1;
  // the shirt is cut from the same cage, and carries its unwrap
  const Mesh& shirt = p.part(0, "fabric");
  const Laid cloth = shirt.uvs.size() == shirt.positions.size() ? laidOf(shirt, 0.2f) : Laid();
  std::printf("    the skin: %d pieces, %d triangles folded (%.3f%% of it), %.3f true to 20%% (%.3f to 10%%), the sheet %.3f of its size; "
              "%d seam points, %d on the face, %d of %d on the upper arms facing out; the shirt %.3f true to 20%%; two people made in %.2f s\n",
              pieces, l.turned, l.folded * 100, l.even, tight.even, l.scale, seamPoints, onTheFace, armOut, armSeam, cloth.even, made);
  // (left: a few specks of about a square millimetre on the sheet, at the thumbs' roots, the hands' edges and
  // under the chin, where smoothing folds the sheet a little: docs/HUMAN.md, part 5)
  CHECK(l.folded < 0.001f);
  CHECK(std::fabs(l.scale - 1) < 0.08f);
  CHECK(l.even > 0.75f && tight.even > 0.5f);
  CHECK(pieces >= 9 && apart);
  CHECK(oneShade);
  CHECK(onTheFace == 0);
  CHECK(armSeam > 0 && armOut == 0);
  CHECK(heavyPlaces.size() == restPlaces.size());
  CHECK(cloth.even > 0.6f);
}
