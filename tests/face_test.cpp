// The face (docs/HUMAN.md, part 4): the eyes as a modeller makes them, the lashes, brows, teeth, gums and
// tongue, each pulled only by the bones it belongs to; a blink shuts the eye with no gap; the mouth opens onto
// the teeth and the tongue and shuts over them, none of them ever through the skin; blinks come every few
// seconds, each person in their own time.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <vector>
#include <string>

#include "engine/anim/body.h"
#include "engine/anim/clip.h"
#include "engine/anim/face.h"
#include "engine/anim/skin.h"
#include "engine/script/scene_api.h"
#include "engine/script/vm.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::anim;
using namespace loop::script;

namespace {
struct Face {
  Vm vm;
  Stage st;
  bool ok = false;
  explicit Face(const char* script) {
    installStandardLibrary(vm);
    installSceneApi(vm, st);
    ok = vm.load(script, "t.loop") && !st.people.empty() && st.people[0].rig;
  }
  Stage::Person& person() { return st.people[0]; }
  // a part of the body, bent as the person stands now (in the body's own space)
  Mesh part(const std::string& material) {
    for (auto& [pi, bend] : person().body) {
      const MeshInstance& in = st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(pi)].instance)];
      if (st.scene.materials[static_cast<size_t>(in.material)].name != material) continue;
      Mesh out;
      anim::bend(st.scene.meshes[static_cast<size_t>(in.mesh)], st.scene.bends[static_cast<size_t>(bend)], out);
      return out;
    }
    return Mesh();
  }
  const Mesh& rest(const std::string& material) {
    static const Mesh none;
    for (auto& [pi, bend] : person().body) {
      const MeshInstance& in = st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(pi)].instance)];
      if (st.scene.materials[static_cast<size_t>(in.material)].name == material) return st.scene.meshes[static_cast<size_t>(in.mesh)];
    }
    return none;
  }
  void run(float seconds) {
    for (int i = 0; i < static_cast<int>(seconds * 60); ++i) st.update(1.0f / 60);
  }
  const Skeleton& skeleton() { return person().rig->skeleton(); }
  Transform restOf(const char* bone) { return Pose::rest(skeleton()).world(skeleton(), Transform())[static_cast<size_t>(skeleton().find(bone))]; }
  // a place given at rest, carried along by a bone to where the body stands now (the body breathes and sways)
  Vec3 now(const char* bone, Vec3 atRest) {
    const Transform r = restOf(bone), n = person().bones[static_cast<size_t>(skeleton().find(bone))];
    return n.position + n.rotation.rotate(r.rotation.conjugate().rotate(atRest - r.position));
  }
  Vec3 nowWay(const char* bone, Vec3 atRest) {
    const Transform r = restOf(bone), n = person().bones[static_cast<size_t>(skeleton().find(bone))];
    return n.rotation.rotate(r.rotation.conjugate().rotate(atRest));
  }
};

// how far along a ray it first meets a mesh (infinity: never)
float hit(const Mesh& m, Vec3 o, Vec3 d) {
  float best = kInf;
  for (size_t t = 0; t + 2 < m.indices.size(); t += 3) {
    const Vec3 a = m.positions[m.indices[t]], b = m.positions[m.indices[t + 1]], c = m.positions[m.indices[t + 2]];
    const Vec3 e1 = b - a, e2 = c - a, p = cross(d, e2);
    const float det = dot(e1, p);
    if (std::fabs(det) < 1e-12f) continue;
    const float inv = 1 / det;
    const Vec3 s = o - a;
    const float u = dot(s, p) * inv;
    if (u < 0 || u > 1) continue;
    const Vec3 q = cross(s, e1);
    const float v = dot(d, q) * inv;
    if (v < 0 || u + v > 1) continue;
    const float tt = dot(e2, q) * inv;
    if (tt > 1e-6f && tt < best) best = tt;
  }
  return best;
}
int crossings(const Mesh& m, Vec3 o, Vec3 d) {
  int n = 0;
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
    if (dot(e2, q) / det > 1e-6f) ++n;
  }
  return n;
}
// the share of rays from in front of the left eye, through its opening, that meet the lid before the eye
float shutShare(Face& f) {
  const Mesh skin = f.part("skin"), cornea = f.part("cornea"), white = f.part("eye white");
  const Vec3 c = f.restOf("left_eye").position;
  int shut = 0, all = 0;
  for (int i = -3; i <= 3; ++i)
    for (int j = -1; j <= 1; ++j) {
      const Vec3 o = f.now("head", c + Vec3(i * 0.0015f, j * 0.0015f, -0.05f)), d = f.nowWay("head", Vec3(0, 0, 1));
      const float eye = std::min(hit(cornea, o, d), hit(white, o, d));
      if (eye >= kInf) continue;
      ++all;
      if (hit(skin, o, d) < eye) ++shut;
    }
  return all ? static_cast<float>(shut) / all : -1.0f;
}
// the front teeth at rest: their face, and where the upper ones end
void frontTeeth(Face& f, float& front, float& tip) {
  const Mesh& teeth = f.rest("tooth");
  const Skeleton& h = f.skeleton();
  front = kInf, tip = kInf;
  for (size_t i = 0; i < teeth.positions.size(); ++i) {
    const Vec3 p = teeth.positions[i];
    if (std::fabs(p.x) > 0.004f || h.bones[teeth.pulls[i].bone[0]].name != "head") continue;
    front = std::min(front, p.z), tip = std::min(tip, p.y);
  }
}
// rays a tenth of a millimetre apart, straight in across where the shut lips meet, that find no lips
int slitBetweenTheLips(Face& f) {
  float front, tip;
  frontTeeth(f, front, tip);
  const Mesh skin = f.part("skin");
  int slit = 0;
  for (int i = -4; i <= 4; ++i)
    for (int j = 0; j <= 100; ++j) {
      const Vec3 o = f.now("head", Vec3(i * 0.004f, tip - 0.002f + j * 0.0001f, front - 0.1f)), d = f.nowWay("head", Vec3(0, 0, 1));
      if (hit(skin, o, d) > 0.115f) ++slit;
    }
  return slit;
}
}  // namespace

TEST(face_every_part_is_there_and_pulled_by_its_own_bones) {
  Face f("person(at: vec(0, 0, 0), facing: 0)\n");
  CHECK(f.ok);
  if (!f.ok) return;
  const Skeleton& h = f.skeleton();
  // each part, and the bones it may be pulled by
  const std::map<std::string, std::vector<std::string>> may = {
      {"eye white", {"left_eye", "right_eye"}}, {"iris", {"left_eye", "right_eye"}}, {"pupil", {"left_eye", "right_eye"}},
      {"cornea", {"left_eye", "right_eye"}},    {"lash", {"left_upper_lid", "left_lower_lid", "right_upper_lid", "right_lower_lid", "head"}},
      {"hair", {"head", "neck_2"}},             {"tooth", {"head", "jaw"}},
      {"gum", {"head", "jaw"}},                 {"tongue", {"tongue", "tongue_2"}}};
  for (auto& [part, bones] : may) {
    const Mesh& m = f.rest(part);
    bool own = !m.positions.empty() && m.pulls.size() == m.positions.size();
    for (const Pulls& p : m.pulls)
      for (int k = 0; k < 8; ++k)
        if (p.pull[k] > 0.001f && std::find(bones.begin(), bones.end(), h.bones[p.bone[k]].name) == bones.end()) own = false;
    std::printf("    %-10s %6zu triangles%s\n", part.c_str(), m.indices.size() / 3, own ? "" : "  << pulled by a bone not its own");
    CHECK(own);
  }
  // the upper teeth go with the head and the lower with the jaw: a mouth that opens takes the lower ones with it
  const Mesh& teeth = f.rest("tooth");
  int upper = 0, lower = 0;
  for (size_t i = 0; i < teeth.positions.size(); ++i) {
    const bool jaw = h.bones[teeth.pulls[i].bone[0]].name == "jaw";
    (jaw ? lower : upper) += 1;
  }
  CHECK(upper > 0 && lower > 0);
}

TEST(face_a_blink_shuts_the_eye_with_no_gap_and_opens_it_again) {
  Face f("person(at: vec(0, 0, 0), facing: 0)\n");
  CHECK(f.ok);
  if (!f.ok) return;
  const float open = shutShare(f);
  // wait for a blink to be fully shut (one comes within six seconds)
  int steps = 0;
  while (f.person().rig->blink() < 0.999f && steps < 60 * 8) f.run(1.0f / 60), ++steps;
  const float shut = shutShare(f);
  f.run(0.5f);
  const float after = shutShare(f);
  std::printf("    lid in front of the eye: open %.0f%%, mid-blink %.0f%%, after %.0f%% (blink came after %.1f s)\n", open * 100, shut * 100,
              after * 100, steps / 60.0f);
  CHECK(open >= 0 && open < 0.1f);
  CHECK(shut > 0.999f);
  CHECK(after < 0.1f);
}

TEST(face_the_mouth_opens_onto_the_teeth_and_shuts_over_them) {
  for (float mouth : {0.0f, 0.5f}) {
    Face f(mouth > 0 ? "person(at: vec(0, 0, 0), facing: 0, mouth: 0.5, blinks: no)\n" : "person(at: vec(0, 0, 0), facing: 0, blinks: no)\n");
    CHECK(f.ok);
    if (!f.ok) return;
    f.run(0.2f);
    const Mesh skin = f.part("skin"), teeth = f.part("tooth"), tongue = f.part("tongue"), gums = f.part("gum");
    float front, tip;
    frontTeeth(f, front, tip);
    // rays straight into the mouth's middle, from in front, from under the upper teeth's edge to over it: shut,
    // every one meets the lips; open, many get past them, to the teeth and the tongue or into the dark beyond
    int seen = 0, past = 0, all = 0;
    for (int i = -2; i <= 2; ++i)
      for (int j = -4; j <= 3; ++j) {
        const Vec3 o = f.now("head", Vec3(i * 0.004f, tip + j * 0.0025f, front - 0.1f)), d = f.nowWay("head", Vec3(0, 0, 1));
        const float in = std::min({hit(teeth, o, d), hit(tongue, o, d), hit(gums, o, d)}), sk = hit(skin, o, d);
        ++all;
        if (in < sk) ++seen;
        if (in < sk || sk > 0.115f) ++past;
      }
    std::printf("    mouth %.1f: %d of %d rays get past the lips, %d to a tooth, a gum or the tongue\n", mouth, past, all, seen);
    if (mouth > 0) CHECK(past >= all / 3 && seen >= 4);
    else CHECK(past == 0);
    if (mouth == 0) {
      // and no slit between the shut lips
      const int slit = slitBetweenTheLips(f);
      std::printf("    rays through a slit between the shut lips: %d of 909\n", slit);
      CHECK(slit == 0);
    }
    // nothing inside the mouth pokes through the skin: from any point of them, a ray forward crosses the skin an
    // even number of times (out of the mouth through the lips, or not at all)
    int through = 0;
    for (const Mesh* m : {&teeth, &gums, &tongue})
      for (size_t i = 0; i < m->positions.size(); i += 7)
        if (crossings(skin, m->positions[i], normalize(Vec3(0.013f, 0.021f, -1))) % 2 == 1) ++through;
    std::printf("    points of the teeth, gums and tongue through the skin: %d\n", through);
    CHECK(through == 0);
  }
}

TEST(face_blinks_come_every_few_seconds_each_person_in_their_own_time) {
  Face f("person(at: vec(0, 0, 0), facing: 0)\nperson(at: vec(2, 0, 0), facing: 0)\nperson(at: vec(4, 0, 0), facing: 0, blinks: no)\n");
  CHECK(f.ok);
  if (!f.ok) return;
  int blinks[3] = {0, 0, 0};
  bool was[3] = {false, false, false};
  std::vector<float> starts[2];
  for (int i = 0; i < 60 * 40; ++i) {
    f.run(1.0f / 60);
    for (int k = 0; k < 3; ++k) {
      const bool now = f.st.people[static_cast<size_t>(k)].rig->blink() > 0.5f;
      if (now && !was[k]) {
        ++blinks[k];
        if (k < 2) starts[k].push_back(static_cast<float>(i) / 60);
      }
      was[k] = now;
    }
  }
  // two people's blinks that start within a fifth of a second of each other
  int together = 0;
  for (float a : starts[0])
    for (float b : starts[1])
      if (std::fabs(a - b) < 0.2f) ++together;
  std::printf("    in 40 s: %d and %d blinks, %d of them together; the one asked not to: %d\n", blinks[0], blinks[1], together, blinks[2]);
  CHECK(blinks[0] >= 7 && blinks[0] <= 22);
  CHECK(blinks[1] >= 7 && blinks[1] <= 22);
  CHECK(together <= 3);
  CHECK(blinks[2] == 0);
}

TEST(face_the_lids_follow_where_the_eyes_look) {
  Face f("let p = person(at: vec(0, 0, 0), facing: 0, blinks: no)\np.look_at = vec(0, 0.2, -1.5)\n");
  CHECK(f.ok);
  if (!f.ok) return;
  f.run(1.5f);
  const Skeleton& h = f.skeleton();
  auto bend = [&](const char* n) {
    const int b = h.find(n);
    const Quat parent = f.person().bones[static_cast<size_t>(h.bones[static_cast<size_t>(b)].parent)].rotation;
    const Quat local = parent.conjugate() * f.person().bones[static_cast<size_t>(b)].rotation;
    return bendSideTwistFromTurn(h.bones[static_cast<size_t>(b)].rest.rotation.conjugate() * local).x * 180 / kPi;
  };
  std::printf("    looking down: eye %.0f deg, upper lid %.0f, lower lid %.0f\n", bend("left_eye"), bend("left_upper_lid"), bend("left_lower_lid"));
  CHECK(bend("left_eye") > 5);
  CHECK(bend("left_upper_lid") > bend("left_eye") * 0.5f);
  CHECK(bend("left_lower_lid") < 0);
}

TEST(face_the_lips_shut_and_the_lids_close_whatever_the_shape) {
  for (const char* shape : {"{lips: 1, jaw: 1, chin: 1}", "{lips: -1, jaw: -1, chin: -1}", "{brow: 1, cheeks: 1, weight: 1}", "{brow: -1, cheeks: -1, weight: -1}"}) {
    const std::string script = std::string("person(at: vec(0, 0, 0), facing: 0, shape: ") + shape + ")\n";
    Face f(script.c_str());
    CHECK(f.ok);
    if (!f.ok) return;
    const int slit = slitBetweenTheLips(f);
    int steps = 0;
    while (f.person().rig->blink() < 0.999f && steps < 60 * 8) f.run(1.0f / 60), ++steps;
    const float shut = shutShare(f);
    std::printf("    shape %s: %d rays through the shut lips, the lid over %.0f%% of the eye mid-blink\n", shape, slit, shut * 100);
    CHECK(slit == 0);
    CHECK(shut > 0.999f);
  }
}
