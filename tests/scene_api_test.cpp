#include "engine/render/frame_cost.h"
#include "engine/script/scene_api.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::script;

TEST(scene_api_builds_and_animates) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  bool ok = vm.load(R"(
let oak = material("oak", roughness: 0.3)
let b = box(size: vec(1, 2, 1), at: vec(0, 1, 0), material: oak)
box size: vec(1, 2, 1), at: vec(3, 1, 0), material: "brass"
let lamp = light(vec(0, 3, 0), lumens: 500, kelvin: 2700)
sun elevation: 30 deg, toward: 90 deg
camera at: vec(0, 2, 6), look_at: vec(0, 1, 0), lens: 50 mm
look "noir"
shot "a", 2 s, from: {at: vec(0, 2, 6)}, to: {at: vec(0, 2, 3)}
every 0.1 s
  b.position = b.position + vec(0, 0, 1)
)", "t.loop");
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  CHECK(st.scene.instances.size() == 2);
  CHECK(st.scene.meshes.size() == 1);  // the same box shape is shared
  CHECK(st.scene.lights.size() == 2);
  CHECK_NEAR(st.scene.camera.focalLength, 50, 1e-3);
  CHECK(st.scene.look.monochrome);
  CHECK(st.film.shots.size() == 1);
  Camera mid = st.film.at(1, st.scene.camera);
  CHECK_NEAR(mid.position.z, 4.5, 0.01);
  for (int i = 0; i < 10; ++i) vm.update(0.05);
  CHECK(st.placed[0].position.z > 3);
  CHECK(st.scene.instances[0].transform.translationPart().z > 3);
}

TEST(scene_api_helpful_errors) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  vm.load("box size: 1, material: \"oke\"\n", "t.loop");
  CHECK(!vm.problems().empty() && vm.problems()[0].text().find("did you mean \"oak\"") != std::string::npos);
  vm.clearProblems();
  vm.load("look \"nior\"\n", "t.loop");
  CHECK(!vm.problems().empty() && vm.problems()[0].text().find("did you mean \"noir\"") != std::string::npos);
  vm.clearProblems();
  vm.load("material(roughnes: 1)\n", "t.loop");
  CHECK(!vm.problems().empty() && vm.problems()[0].text().find("roughness") != std::string::npos);
}

TEST(scene_api_living_world) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  bool ok = vm.load(R"(
ground 20, material: "floorboards"
box size: vec(1, 1, 1), at: vec(3, 0.5, 0), material: "stone"
let ball = sphere(0.2, at: vec(0, 3, 0), material: "rubber")
solid ball, mass: 0.5, bounce: 0.6
let mira = person(at: vec(-2, 0, 0), height: 1.7)
mira.walk_to = vec(-2, 0, -4)
mira.look_at = vec(0, 1.6, 0)
room 0.4
let fire = sound("fire", at: vec(0, 0.5, -2), volume: 0.8)
)", "t.loop");
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  CHECK(st.groundSurface == "wood");
  float maxBounce = 0;
  bool landed = false;
  for (int i = 0; i < 6 * 60; ++i) {
    vm.update(1.0 / 60);
    st.update(1.0f / 60);
    float y = st.placed[st.placed.size() > 0 ? 1 : 0].position.y;
    (void)y;
    const auto& b = st.world.body(0);
    if (b.v.y > 0.5f) landed = true;
    if (landed) maxBounce = std::max(maxBounce, b.x.y);
  }
  CHECK(landed);
  CHECK_NEAR(st.world.body(0).x.y, 0.2, 0.03);  // resting on the floor
  // the ball's shape follows its body
  CHECK(st.scene.instances[2].transform.translationPart().y < 0.3f);
  // Mira walked there and stopped
  const anim::Animator& a = *st.people[0].animator;
  CHECK(length(a.position - Vec3(-2, 0, -4)) < 0.15f);
  CHECK(!st.people[0].walking);
  CHECK(st.mixer.voices() >= 1);  // the fire (and knocks, footsteps)
  std::vector<float> buf(1024 * 2);
  st.mixer.render(buf.data(), 1024);
  float e = 0;
  for (float x : buf) e += x * x;
  CHECK(e > 0);
}

// The model library: grass, flowers, ferns, columns, logs, trees (with a
// handle now), and creatures the engine moves by itself.
TEST(scene_api_glade_library) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  bool ok = vm.load(R"(
ground 40
let g = grass(around: vec(0, 0, 0), radius: 4, density: 6)
let fl = flowers(around: vec(0, 0, 0), radius: 3, count: 24, kinds: ["daisy", "poppy"])
let f = fern(vec(1, 0, 1))
let c = column(at: vec(0, 0, -3), broken: yes)
let lg = log(at: vec(0, 0, 2))
let t = tree("birch", at: vec(4, 0, 0))
let b = butterfly(around: vec(0, 0, 0))
let ff = fireflies(around: vec(0, 0, 0), count: 10)
let start = b.position
)", "t.loop");
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  CHECK(vm.global("g").isObj());
  // grass: many tufts sharing four shapes
  size_t tufts = 0;
  for (const auto& p : st.groups[0].parts) tufts += st.placed[p].instance >= 0;
  CHECK(tufts > 100);
  CHECK(st.groups.size() == 6);  // grass, flowers, fern, log, tree, fireflies
  CHECK(st.critters.size() == 11);
  // creatures move on their own
  Vec3 b0 = st.critters[0].pos;
  for (int i = 0; i < 120; ++i) vm.update(1.0 / 60), st.update(1.0f / 60);
  CHECK(length(st.critters[0].pos - b0) > 0.05f);
  // hiding a model hides every part
  CHECK(vm.load("g.visible = no\nt.visible = no\n", "t2.loop"));
  CHECK(!st.placed[st.groups[0].parts[0]].visible);
  CHECK(st.scene.instances[st.placed[st.groups[4].parts[1]].instance].transform.m[0][0] == 0);
}

// Trees come with simpler versions for far away, and a frame far from them
// draws those (loop budget counts what the renderer draws).
TEST(scene_api_trees_have_far_versions) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("ground 400\nlet t = tree(\"pine\", at: vec(0, 0, 0))\ncamera at: vec(0, 7, 12), look_at: vec(0, 7, 0), lens: 35 mm\n", "t.loop"));
  int bark = st.scene.instances[1].mesh;
  CHECK(static_cast<size_t>(bark) < st.scene.lods.size());
  int simpler = st.scene.lodMesh(bark, 1), simplest = st.scene.lodMesh(bark, 2);
  CHECK(simpler != bark && simplest != simpler);
  CHECK(st.scene.meshes[simplest].triangleCount() * 10 < st.scene.meshes[bark].triangleCount());
  FrameView near;
  near.camera = st.scene.camera, near.width = 374, near.height = 811;
  FrameCost close = measureFrame(st.scene, near, 500);
  FrameView away = near;
  away.camera.position = {0, 7, 400}, away.camera.target = {0, 7, 0};
  FrameCost distant = measureFrame(st.scene, away, 500);
  CHECK(close.lodCopies[0] >= 1);
  CHECK(distant.lodCopies[2] >= 1);
  CHECK(distant.sceneTriangles * 5 < close.sceneTriangles);
}

// The editor's two needs: which script line placed each thing (so moving it
// rewrites that line), and what a tap on the screen points at.
TEST(things_know_their_line_and_can_be_picked) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("# a note\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)\nsphere 0.5, at: vec(3, 0.5, 0)\n"
                "for i from 0 to 1\n  cylinder 0.2, 1, at: vec(-3 - i, 0.5, 0)\n", "pick.loop"));
  CHECK(st.placed.size() == 4);
  if (st.placed.size() != 4) return;
  CHECK(st.placed[0].line == 2 && st.placed[1].line == 3);
  CHECK(st.placed[2].line == 5 && st.placed[3].line == 5);  // a repeat: one line, many things
  float t = 0;
  CHECK(st.pick(Ray{Vec3(0, 0.5f, 5), Vec3(0, 0, -1)}, &t) == 0);
  CHECK_NEAR(t, 4.5f, 1e-3f);                                       // the box's front face
  CHECK(st.pick(Ray{Vec3(3, 0.5f, 5), Vec3(0, 0, -1)}) == 1);       // the ball
  CHECK(st.pick(Ray{Vec3(0.6f, 0.5f, 5), Vec3(0, 0, -1)}) == -1);   // between them: nothing
  CHECK(st.pick(Ray{Vec3(-4, 0.5f, 5), Vec3(0, 0, -1)}) == 3);
  // the corner of the ball's box but not the ball itself: the triangles decide
  CHECK(st.pick(Ray{Vec3(3.45f, 0.95f, 5), Vec3(0, 0, -1)}) == -1);
  // moved things are picked where they are now; hidden ones are passed through
  st.placed[1].position = Vec3(0, 0.5f, 2);
  st.updateTransform(1);
  CHECK(st.pick(Ray{Vec3(0, 0.5f, 5), Vec3(0, 0, -1)}) == 1);
  st.placed[1].visible = false;
  st.updateTransform(1);
  CHECK(st.pick(Ray{Vec3(0, 0.5f, 5), Vec3(0, 0, -1)}) == 0);
}

// A tap on the view: the script hears "tap" with what was under it.
TEST(a_tap_reaches_the_script) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("box size: vec(1, 1, 1), at: vec(0, 0.5, 0), name: \"lamp\"\n"
                "let heard = \"nothing\"\nlet far = 0\nlet was_hit = no\n"
                "when \"tap\"\n  heard = event.name\n  far = event.distance\n  was_hit = event.hit\n", "tap.loop"));
  CHECK(st.placed.size() == 1);
  Ray ray{Vec3(0, 0.5f, 5), normalize(Vec3(0.1f, 0, -1))};
  Value e = st.tap(vm, ray);
  CHECK(e.isTable());
  Table* t = e.as<Table>();
  CHECK(t && t->find("hit") && t->find("hit")->b);
  CHECK(t && t->find("name") && vm.show(*t->find("name")) == "lamp");
  float truth = 4.5f / ray.d.z * -1;  // the front face is 4.5 m along z
  CHECK(t && t->find("distance") && std::fabs(t->find("distance")->n - truth) < 0.01);
  Vec3 want = ray.at(truth);
  CHECK(t && t->find("at") && length(t->find("at")->asVec() - want) < 0.01f);
  vm.emit("tap", e);
  vm.update(0.01);
  CHECK(vm.show(vm.global("heard")) == "lamp");
  CHECK(vm.global("was_hit").b);
  // a miss: no name, no hit, the point 100 m out, the distance infinite
  Value miss = st.tap(vm, Ray{Vec3(0, 0.5f, 5), Vec3(0, 0, 1)});
  Table* m = miss.as<Table>();
  CHECK(m && m->find("hit") && !m->find("hit")->b);
  CHECK(m && m->find("name") && vm.show(*m->find("name")).empty());
  CHECK(m && m->find("distance") && std::isinf(m->find("distance")->n));
  CHECK(m && m->find("at") && length(m->find("at")->asVec() - Vec3(0, 0.5f, 105)) < 0.01f);
}

// usable(): a place the player can use; the nearest one in reach names the
// Interact button, and Use says which it was for. A scene that listens for Use
// is known to (so a plain Use button can show).
TEST(usable_places_name_the_interact_button) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("let gate = usable(vec(0, 0, 0), label: \"Open\")\n"
                "let man = usable(vec(3, 0, 0), label: \"Talk\", within: 1.5)\n"
                "let used = -1\nwhen \"use\"\n  used = event\n", "use.loop"));
  CHECK(vm.listens("use") && !vm.listens("tap"));
  CHECK(st.usables.size() == 2 && st.usables[1].label == "Talk");
  st.playerPos = Vec3(10, 0, 0);
  CHECK(st.nearestUsable() == -1);           // nothing in reach
  st.playerPos = Vec3(1.2f, 0, 0);
  CHECK(st.nearestUsable() == 0);            // the gate (the man's reach is 1.5)
  st.playerPos = Vec3(2.2f, 5, 0.3f);
  CHECK(st.nearestUsable() == 1);            // the man; height doesn't count
  vm.emit("use", Value::number(st.nearestUsable()));
  vm.update(0.01);
  CHECK_NEAR(vm.global("man").n, 1, 1e-9);
  CHECK_NEAR(vm.global("used").n, 1, 1e-9);
}

// terrain(flat: r): a level yard in the hills, at the land's height in its
// middle, easing back into the hills past its edge.
TEST(terrain_can_hold_a_flat_yard) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("terrain size: 200, height: 20, seed: 4, erosion: no, detail: 129, flat: 15, flat_edge: 10\n", "flat.loop"));
  CHECK(st.terrains.size() == 1);
  const auto& t = st.terrains.back();
  for (float x : {-12.0f, 0.0f, 9.0f})
    for (float z : {-10.0f, 0.0f, 11.0f})
      if (x * x + z * z < 14 * 14) CHECK(std::fabs(t.height(x, z)) < 0.05f);  // level, at 0 (the middle)
  float rough = 0;
  for (int k = 0; k < 16; k++) rough = std::max(rough, std::fabs(t.height(std::cos(k * 0.39f) * 60, std::sin(k * 0.39f) * 60)));
  CHECK(rough > 0.5f);  // the hills are still there further out
}

// forest: a ragged clearing edge, but never a tree inside the clearing asked for;
// and trees of their own sizes (not one shape copied)
TEST(forest_keeps_its_clearing_and_varies_its_trees) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  size_t before = st.scene.instances.size();
  CHECK(vm.load("let n = forest(kind: \"oak\", radius: 40, spacing: 6, clearing: 15, seed: 3, detail: 0.3)\n", "forest.loop"));
  CHECK(vm.global("n").n > 10);
  float nearest = 1e9f, lo = 1e9f, hi = 0;
  for (size_t i = before; i < st.scene.instances.size(); ++i) {
    const Mat4& m = st.scene.instances[i].transform;
    Vec3 at(m.m[3][0], m.m[3][1], m.m[3][2]);
    nearest = std::min(nearest, std::sqrt(at.x * at.x + at.z * at.z));
    float tall = length(Vec3(m.m[1][0], m.m[1][1], m.m[1][2]));
    lo = std::min(lo, tall), hi = std::max(hi, tall);
  }
  CHECK(nearest >= 15);
  CHECK(hi - lo > 0.2f);
}

// road: a smooth road through its points, the land levelled across it (and drawn again), its top facing
// up, and the trees and grass made after it keeping off it (the grass a little ragged at its edge)
TEST(road_levels_the_land_and_keeps_plants_off) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("terrain size: 200, height: 30, seed: 4, erosion: no, detail: 129\n", "road.loop"));
  const int landMesh = st.scene.instances[static_cast<size_t>(st.terrainDrawn.at(0))].mesh;
  CHECK(vm.load("let r = road([vec(-60, 0, -20), vec(0, 0, 5), vec(60, 0, -10)], width: 4, material: \"soil\", verge: 0)\n"
                "let on = on_road(vec(0, 0, 5))\nlet off = on_road(vec(0, 0, 40))\n", "road.loop"));
  CHECK(st.roads.size() == 1);
  CHECK(vm.global("on").b && !vm.global("off").b);
  // the land drawn again from its new heights, the old drawing emptied
  const int nowMesh = st.scene.instances[static_cast<size_t>(st.terrainDrawn.at(0))].mesh;
  CHECK(nowMesh != landMesh && st.scene.meshes[static_cast<size_t>(landMesh)].positions.empty());
  // level across the road, just under its top
  const RoadLine& road = st.roads[0];
  const HeightMap& land = st.terrains.back();
  for (size_t i = 10; i + 10 < road.points.size(); i += 25) {
    Vec3 c = road.points[i], t = normalize(Vec3(road.points[i + 1].x - c.x, 0, road.points[i + 1].z - c.z)), side(t.z, 0, -t.x);
    for (float u : {-1.5f, 0.0f, 1.5f}) CHECK(std::fabs(land.height(c.x + side.x * u, c.z + side.z * u) - (c.y - 0.02f)) < 0.08f);
  }
  // its top faces up
  const Mesh& top = st.scene.meshes[static_cast<size_t>(st.scene.instances.back().mesh)];
  float up = 0;
  for (const Vec3& n : top.normals) up += n.y;
  CHECK(up / static_cast<float>(top.normals.size()) > 0.9f);
  size_t before = st.scene.instances.size();
  CHECK(vm.load("forest(kind: \"oak\", radius: 80, spacing: 5, seed: 3, detail: 0.3)\n", "road.loop"));
  size_t trees = st.scene.instances.size();
  CHECK(trees - before > 20);
  CHECK(vm.load("grass(radius: 70, density: 2, seed: 5)\n", "road.loop"));
  auto gapOf = [&](size_t i) { const Mat4& m = st.scene.instances[i].transform; return st.roadGap(m.m[3][0], m.m[3][2]); };
  for (size_t i = before; i < trees; ++i) CHECK(gapOf(i) >= 1.5f);
  float deepest = 1e9f;
  for (size_t i = trees; i < st.scene.instances.size(); ++i) deepest = std::min(deepest, gapOf(i));
  CHECK(deepest > -0.31f && deepest < 0.3f);  // ragged: tufts creep just over the edge, never into the middle
}

// Sitting: move_player(sitting: yes) keeps the player on a seat; a plain move_player ends it.
TEST(the_player_can_sit) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  st.playerPos = Vec3(2, 0, 3);
  CHECK(vm.load("let before = player_sitting()\n"
                "move_player at: vec(0, 0.45, 0), look_at: vec(0, 1, -3), sitting: yes\n"
                "let during = player_sitting()\nlet seat = player()\n", "sit.loop"));
  CHECK(!vm.global("before").b);
  CHECK(vm.global("during").b);
  CHECK(st.sitting && st.teleport);
  CHECK_NEAR(st.sitAt.y, 0.45f, 1e-5f);
  CHECK_NEAR(st.standAt.x, 2, 1e-5f);  // where they stood before
  CHECK_NEAR(vm.global("seat").asVec().y, 0.45f, 1e-5f);
  Vm vm2;
  Stage st2;
  installStandardLibrary(vm2);
  installSceneApi(vm2, st2);
  st2.sitting = true;
  CHECK(vm2.load("move_player at: vec(5, 0, 5)\nlet now = player_sitting()\n", "stand.loop"));
  CHECK(!st2.sitting && !vm2.global("now").b);
}

// walk_player(to): the player walks there by themselves, easing in over the
// last half metre, and stops when they arrive or when move_player carries them.
TEST(the_player_can_walk_to_a_point) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("walk_player(vec(0, 0, -4))\nlet going = player_walking()\n", "walk.loop"));
  CHECK(vm.global("going").b && st.walkingTo);
  Vec3 feet(0, 0, 0);
  Vec3 v = st.walkStep(feet, 1.4f, 0.01f);
  CHECK_NEAR(v.z, -1.4f, 1e-4f);  // full speed while far
  CHECK_NEAR(v.y, 0, 1e-6f);
  for (int i = 0; i < 2000 && st.walkingTo; ++i) feet += st.walkStep(feet, 1.4f, 0.01f) * 0.01f;
  CHECK(!st.walkingTo);
  CHECK(length(feet - Vec3(0, 0, -4)) < 0.13f);  // arrived, and stopped
  CHECK(vm.load("walk_player(vec(9, 0, 9), speed: 3)\nmove_player(vec(1, 0, 1))\n", "carried.loop"));
  CHECK(!st.walkingTo);  // carried, so no longer walking
  // in the way: walkTime runs out and it gives up rather than pushing forever
  CHECK(vm.load("walk_player(vec(0, 0, -2))\n", "stuck.loop"));
  for (int i = 0; i < 1000 && st.walkingTo; ++i) st.walkStep(Vec3(1, 0, 1), 1.4f, 0.01f);
  CHECK(!st.walkingTo);
}

// The one clock: a thing moved in a step is drawn part-way between where it
// was and where it is, by how far the clock is into the next step; next time
// it comes back once more, exactly where it is; things that didn't move
// aren't sent at all.
TEST(scene_api_moves_blend_between_steps) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("let b = box(size: 1, at: vec(0, 0, 0))\nlet still = box(size: 1, at: vec(5, 0, 0))\n", "t.loop"));
  std::vector<int> ids;
  std::vector<Mat4> xfs;
  st.takeMoves(1, ids, xfs);  // what loading placed
  // a step that moves the box 1 m
  vm.load("b.position = vec(1, 0, 0)\n", "t2.loop");
  st.update(1.0f / 120);
  st.takeMoves(0.25f, ids, xfs);
  CHECK(ids.size() == 1);
  CHECK(ids.size() == 1 && ids[0] == st.placed[0].instance);
  if (!xfs.empty()) CHECK_NEAR(xfs[0].translationPart().x, 0.25, 1e-5);
  CHECK_NEAR(st.scene.instances[0].transform.translationPart().x, 1, 1e-6);  // the world itself is where it is
  // nothing moved since: the box comes back once, at its place
  st.takeMoves(0.6f, ids, xfs);
  CHECK(ids.size() == 1);
  if (!xfs.empty()) CHECK_NEAR(xfs[0].translationPart().x, 0.6, 1e-5);  // still the latest step's move
  st.update(1.0f / 120);  // a step where nothing moves
  st.takeMoves(0.3f, ids, xfs);
  CHECK(ids.size() == 1);
  if (!xfs.empty()) CHECK_NEAR(xfs[0].translationPart().x, 1, 1e-6);
  st.takeMoves(0.5f, ids, xfs);
  CHECK(ids.empty());
}

TEST(scene_api_world_streams_round_the_player) {
  // world(): the land and trees near the player made, the far ones hidden, as they walk
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  bool ok = vm.load(R"(
let start = world(seed: 3, size: 4096, cells: 129)
)", "w.loop");
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  CHECK(st.streamed != nullptr);
  // the start is on land, with the ground under the player
  CHECK(st.playerPos.y > 0);
  CHECK(!st.terrains.empty() && std::fabs(st.terrains.back().height(st.playerPos.x, st.playerPos.z) - st.playerPos.y) < 0.01f);
  const size_t first = st.scene.instances.size();
  auto shown = [&] {
    int n = 0;
    for (const MeshInstance& in : st.scene.instances) n += std::fabs(in.transform.linear().determinant()) > 1e-9f;
    return n;
  };
  const int shownFirst = shown();
  // walk 1.5 km across the land, a step at a time
  const Vec3 from = st.playerPos;
  const Vec3 dir = normalize(Vec3(-from.x, 0, -from.z) + Vec3(1e-3f, 0, 0));
  for (int i = 0; i < 600; ++i) {
    st.playerPos = from + dir * (i * 2.5f);
    for (int k = 0; k < 4; ++k) st.update(1.0f / 60);  // (a test walks fast: steps enough to keep up)
  }
  CHECK(st.scene.instances.size() > first);  // new land made ahead
  // and what was left behind hidden: about as much shown as at the start
  const int shownNow = shown();
  std::printf("    shown at the start %d, after 1.5 km %d, made in all %zu\n", shownFirst, shownNow, st.scene.instances.size());
  CHECK(shownNow < static_cast<int>(st.scene.instances.size()));
  CHECK(shownNow < shownFirst * 2);
  // walking back over land already made: shown again by moving it (cheap for the
  // drawing), never a whole new world to read (your phone: 0.6-0.8 s stalls)
  const uint64_t v = st.version, moves = st.transformsVersion;
  for (int i = 600; i-- > 0;) {
    st.playerPos = from + dir * (i * 2.5f);
    st.update(1.0f / 60);
  }
  CHECK(st.version == v);
  CHECK(st.transformsVersion > moves);
}
