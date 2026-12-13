// Rigs from files: a skinned .glb's skeleton, pulls and recorded moves
// (engine/geometry/gltf.h, engine/anim/rig.h), and the words that play them
// (act, moves) and hang things on their bones (attach).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "engine/anim/rig.h"
#include "engine/anim/skin.h"
#include "engine/core/file.h"
#include "engine/geometry/gltf.h"
#include "engine/script/scene_api.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::script;

namespace {

void put32(std::vector<uint8_t>& b, uint32_t v) {
  for (int i = 0; i < 4; ++i) b.push_back(static_cast<uint8_t>(v >> (8 * i)));
}

// An arm: a strip 2 m tall on two bones ("root" at the foot, "arm" from 1 m
// up), its top pulled by the arm, a small triangle hanging from the arm with
// no skin of its own, and one move, "bend": the arm turns 90 degrees about z
// in 1 s.
std::vector<uint8_t> armGlb() {
  std::vector<uint8_t> bin;
  auto f32 = [&](float v) { uint8_t t[4]; std::memcpy(t, &v, 4); bin.insert(bin.end(), t, t + 4); };
  auto u16 = [&](uint16_t v) { bin.push_back(static_cast<uint8_t>(v)), bin.push_back(static_cast<uint8_t>(v >> 8)); };
  for (float v : {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 1.f, 2.f, 0.f, 0.f, 2.f, 0.f}) f32(v);  // 0: points
  for (uint8_t j : {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0}) bin.push_back(j);  // 48: joints
  for (float v : {1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 0.25f, 0.75f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f}) f32(v);  // 64: weights
  for (uint16_t i : {0, 1, 2, 0, 2, 3}) u16(i);  // 128: corners
  for (float v : {0.f, 0.f, 0.f, 0.1f, 0.f, 0.f, 0.f, 0.1f, 0.f}) f32(v);  // 140: the hanging triangle
  for (uint16_t i : {0, 1, 2}) u16(i);  // 176
  u16(0);  // to 184
  for (int b = 0; b < 2; ++b)  // 184: inverse binds (the arm rests 1 m up)
    for (int k = 0; k < 16; ++k) f32(k % 5 == 0 ? 1.f : (b == 1 && k == 13 ? -1.f : 0.f));
  f32(0), f32(1);  // 312: moments
  const float h = std::sqrt(0.5f);
  for (float v : {0.f, 0.f, 0.f, 1.f, 0.f, 0.f, h, h}) f32(v);  // 320: turns
  const std::string json =
      R"({"asset":{"version":"2.0"},"scene":0,"scenes":[{"nodes":[0,1]}],)"
      R"("nodes":[{"mesh":0,"skin":0},{"name":"root","children":[2]},{"name":"arm","translation":[0,1,0],"children":[3]},{"mesh":1,"translation":[0,0.5,0]}],)"
      R"("meshes":[{"primitives":[{"attributes":{"POSITION":0,"JOINTS_0":1,"WEIGHTS_0":2},"indices":3}]},{"primitives":[{"attributes":{"POSITION":4},"indices":5}]}],)"
      R"("skins":[{"joints":[1,2],"inverseBindMatrices":6}],)"
      R"("animations":[{"name":"bend","samplers":[{"input":7,"output":8,"interpolation":"LINEAR"}],"channels":[{"sampler":0,"target":{"node":2,"path":"rotation"}}]}],)"
      R"("accessors":[{"bufferView":0,"componentType":5126,"count":4,"type":"VEC3"},{"bufferView":1,"componentType":5121,"count":4,"type":"VEC4"},)"
      R"({"bufferView":2,"componentType":5126,"count":4,"type":"VEC4"},{"bufferView":3,"componentType":5123,"count":6,"type":"SCALAR"},)"
      R"({"bufferView":4,"componentType":5126,"count":3,"type":"VEC3"},{"bufferView":5,"componentType":5123,"count":3,"type":"SCALAR"},)"
      R"({"bufferView":6,"componentType":5126,"count":2,"type":"MAT4"},{"bufferView":7,"componentType":5126,"count":2,"type":"SCALAR"},)"
      R"({"bufferView":8,"componentType":5126,"count":2,"type":"VEC4"}],)"
      R"("bufferViews":[{"buffer":0,"byteOffset":0,"byteLength":48},{"buffer":0,"byteOffset":48,"byteLength":16},{"buffer":0,"byteOffset":64,"byteLength":64},)"
      R"({"buffer":0,"byteOffset":128,"byteLength":12},{"buffer":0,"byteOffset":140,"byteLength":36},{"buffer":0,"byteOffset":176,"byteLength":6},)"
      R"({"buffer":0,"byteOffset":184,"byteLength":128},{"buffer":0,"byteOffset":312,"byteLength":8},{"buffer":0,"byteOffset":320,"byteLength":32}],)"
      R"("buffers":[{"byteLength":352}]})";
  std::string j = json;
  while (j.size() % 4) j += ' ';
  std::vector<uint8_t> glb = {'g', 'l', 'T', 'F'};
  put32(glb, 2);
  put32(glb, static_cast<uint32_t>(12 + 8 + j.size() + 8 + bin.size()));
  put32(glb, static_cast<uint32_t>(j.size()));
  put32(glb, 0x4E4F534A);
  glb.insert(glb.end(), j.begin(), j.end());
  put32(glb, static_cast<uint32_t>(bin.size()));
  put32(glb, 0x004E4942);
  glb.insert(glb.end(), bin.begin(), bin.end());
  return glb;
}

// Where a skin's point goes under its bones' matrices.
Vec3 bentPoint(const Mesh& m, const std::vector<Mat4>& bones, size_t i) {
  Mesh out;
  anim::bend(m, bones, out);
  return out.positions[i];
}

}  // namespace

TEST(glb_reads_a_skeleton_its_pulls_and_moves) {
  GltfModel m;
  std::string err;
  CHECK(loadGlb(armGlb(), m, &err));
  if (!err.empty()) std::printf("  %s\n", err.c_str());
  CHECK(m.bones.size() == 2);
  if (m.bones.size() != 2) return;
  CHECK(m.bones[0].name == "root" && m.bones[0].parent == -1);
  CHECK(m.bones[1].name == "arm" && m.bones[1].parent == 0);
  CHECK_NEAR(m.bones[1].rest.m[3][1], 1.0f, 1e-6f);  // its bind matrix undone
  // the strip bends; the hanging triangle follows the arm whole, where the arm holds it
  CHECK(m.parts.size() == 1);
  const Mesh& skin = m.parts[0].mesh;
  CHECK(skin.pulls.size() == skin.positions.size() && skin.positions.size() == 7);
  CHECK(skin.pulls[0].bone[0] == 0 && skin.pulls[0].pull[0] == 1);
  CHECK(skin.pulls[2].bone[0] == 1 && std::fabs(skin.pulls[2].pull[0] - 0.75f) < 1e-6f);  // strongest first
  CHECK(skin.pulls[2].bone[1] == 0 && std::fabs(skin.pulls[2].pull[1] - 0.25f) < 1e-6f);
  CHECK(skin.pulls[4].bone[0] == 1 && skin.pulls[4].pull[0] == 1);
  CHECK_NEAR(skin.positions[4].y, 1.5f, 1e-6f);
  CHECK(m.animations.size() == 1 && m.animations[0].name == "bend");
  CHECK(m.animations[0].tracks.size() == 1 && m.animations[0].tracks[0].bone == 1 && m.animations[0].tracks[0].path == 'r');
  CHECK_NEAR(m.animations[0].length, 1.0f, 1e-6f);
}

TEST(rig_makes_the_skeleton_and_its_move_as_a_clip) {
  GltfModel m;
  CHECK(loadGlb(armGlb(), m));
  const anim::Skeleton s = anim::skeletonOf(m);
  CHECK(s.bones.size() == 2 && s.find("arm") == 1);
  if (s.bones.size() != 2 || m.animations.empty()) return;
  CHECK_NEAR(s.bones[1].rest.position.y, 1.0f, 1e-6f);
  CHECK_NEAR(s.bones[0].length, 1.0f, 1e-6f);
  const anim::Clip c = anim::clipOf(m, m.animations[0]);
  CHECK(c.name == "bend" && std::fabs(c.rate - 1) < 1e-9);  // its own rate: one key a second
  const anim::Channel* arm = c.find("arm");
  CHECK(arm && arm->size == 4);
  CHECK(!c.find("root") && !c.find("arm_at"));  // what the move leaves alone gets no channel
  // half way: the arm has turned 45 degrees; at the end, 90, and the strip's top lies over to the left
  const std::vector<Transform> rest = anim::Pose::rest(s).world(s, Transform());
  const anim::Pose half = c.pose(s, 0.5);
  const Vec3 tip = half.world(s, Transform())[1].rotation.rotate(Vec3(0, 1, 0));
  CHECK_NEAR(tip.x, -std::sqrt(0.5f), 1e-4f);
  const std::vector<Mat4> bones = anim::bendMatrices(Mat4(), rest, c.pose(s, 1.0).world(s, Transform()));
  const Vec3 top = bentPoint(m.parts[0].mesh, bones, 3);
  CHECK_NEAR(top.x, -1.0f, 1e-4f);
  CHECK_NEAR(top.y, 1.0f, 1e-4f);
  const Vec3 hung = bentPoint(m.parts[0].mesh, bones, 4);  // the hanging triangle went with it
  CHECK_NEAR(hung.x, -0.5f, 1e-4f);
  CHECK_NEAR(hung.y, 1.0f, 1e-4f);
}

TEST(act_plays_a_models_move_and_attach_rides_its_bone) {
  const std::string dir = "build/rig_test";
  const std::string mk = "mkdir -p " + dir + "/models";
  CHECK(std::system(mk.c_str()) == 0);
  const std::vector<uint8_t> glb = armGlb();
  CHECK(writeFile(dir + "/models/arm.glb", glb.data(), glb.size()));
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  st.folder = dir;
  const bool ok = vm.load(
      "let a = model(\"arm.glb\", at: vec(2, 0, 0))\n"
      "let b = model(\"arm.glb\", at: vec(-2, 0, 0))\n"
      "let names = moves(a)\n"
      "let ball = sphere(radius: 0.05)\n"
      "attach ball, to: a, part: \"arm\", at: vec(0, 1, 0)\n"
      "let took = act(a, \"bend\", ease: 0.25 s)\n",
      "arm.loop");
  for (auto& p : vm.problems()) std::printf("  %s\n", p.text().c_str());
  CHECK(ok);
  if (!ok) return;
  CHECK(st.skeletons.count("arm.glb") == 1 && st.moves["arm.glb"].size() == 1);
  CHECK(st.skinned.size() == 2);
  if (st.skinned.size() != 2) return;
  const Value names = vm.global("names");
  CHECK(names.as<List>() && names.as<List>()->items.size() == 1);
  const Value took = vm.global("took");
  CHECK(took.isNumber() && std::fabs(took.n - 1.0) < 1e-9);
  // two copies of one model bend apart: each its own shape and bones
  const MeshInstance& ia = st.scene.instances[static_cast<size_t>(st.placed[0].instance)];
  const MeshInstance& ib = st.scene.instances[static_cast<size_t>(st.placed[1].instance)];
  CHECK(ia.bend >= 0 && ib.bend >= 0 && ia.bend != ib.bend && ia.mesh != ib.mesh);
  // eased in, then played to its end: the top lies over, and it holds there
  for (int i = 0; i < 90; ++i) st.update(1.0f / 60);
  const Mesh& shape = st.scene.meshes[static_cast<size_t>(ia.mesh)];
  Vec3 top = bentPoint(shape, st.scene.bends[static_cast<size_t>(ia.bend)], 3);
  CHECK_NEAR(top.x, -1.0f, 1e-3f);
  CHECK_NEAR(top.y, 1.0f, 1e-3f);
  CHECK(st.skinned[0].act == -1);  // done
  top = bentPoint(st.scene.meshes[static_cast<size_t>(ib.mesh)], st.scene.bends[static_cast<size_t>(ib.bend)], 3);
  CHECK_NEAR(top.x, 0.0f, 1e-5f);  // the other copy never moved
  // the ball rides 1 m along the arm, which now points left from 1 m up, 2 m to the right
  const Stage::Placed& ball = st.placed[2];
  CHECK_NEAR(ball.position.x, 1.0f, 1e-3f);
  CHECK_NEAR(ball.position.y, 1.0f, 1e-3f);
  // a move it doesn't have is a plain problem
  Vm vm2;
  Stage st2;
  installStandardLibrary(vm2);
  installSceneApi(vm2, st2);
  st2.folder = dir;
  CHECK(!vm2.load("let a = model(\"arm.glb\")\nact a, \"bnd\"\n", "nomove.loop"));
  CHECK(!vm2.problems().empty() && vm2.problems()[0].text().find("did you mean \"bend\"") != std::string::npos);
}
