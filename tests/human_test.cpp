// The standard human moves the way a person can (docs/HUMAN.md): every bone of every person stays inside the
// range a real joint has, whatever the walker, the look or the fighting moves ask of it; a limb never stretches
// past its length; a turn to look behind is shared from the eyes down to the feet.
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>

#include "engine/anim/body.h"
#include "engine/anim/clip.h"
#include "engine/anim/skin.h"
#include "engine/script/scene_api.h"
#include "engine/script/vm.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::anim;
using namespace loop::script;

namespace {
struct Worst {
  float by = 0;  // radians past a limit
  std::string bone, what;
};

// how far past its limits the body's worst bone is now (the person's bones are world transforms)
Worst worstBone(const Skeleton& s, const std::vector<Transform>& world) {
  Worst w;
  for (size_t i = 0; i < s.bones.size() && i < world.size(); ++i) {
    const Bone& b = s.bones[i];
    if (b.free || b.parent < 0) continue;
    const Quat local = world[static_cast<size_t>(b.parent)].rotation.conjugate() * world[i].rotation;
    const Vec3 t = bendSideTwistFromTurn(b.rest.rotation.conjugate() * local);
    const char* names[3] = {"bend", "side", "twist"};
    for (int k = 0; k < 3; ++k) {
      float over = std::max(b.lo[k] - t[k], t[k] - b.hi[k]);
      if (over > w.by) w = {over, b.name, std::string(names[k]) + " " + std::to_string(static_cast<int>(t[k] * 180 / kPi)) + " deg"};
    }
  }
  return w;
}

// how far each bone's tip has moved from where its child starts (a limb that stretches pulls them apart)
float worstStretch(const Skeleton& s, const std::vector<Transform>& world, float scale) {
  float most = 0;
  for (size_t i = 0; i < s.bones.size() && i < world.size(); ++i) {
    const Bone& b = s.bones[i];
    if (b.parent < 0 || s.bones[static_cast<size_t>(b.parent)].free) continue;
    const Transform& p = world[static_cast<size_t>(b.parent)];
    const Vec3 should = p.position + p.rotation.rotate(b.rest.position * scale);
    most = std::max(most, length(world[i].position - should));
  }
  return most;
}

struct Run {
  Worst worst;
  float stretch = 0;
};

Run play(const char* script, float seconds, const std::function<void(Stage&, float)>& each = nullptr,
         const std::function<void(const Stage&)>& last = nullptr) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  Run r;
  if (!vm.load(script, "t.loop") || st.people.empty()) {
    r.worst = {kInf, "the script", "did not load"};
    return r;
  }
  for (int i = 0; i < static_cast<int>(seconds * 60); ++i) {
    st.update(1.0f / 60);
    if (each) each(st, i / 60.0f);
    for (const Stage::Person& p : st.people) {
      const Skeleton& human = p.rig->skeleton();
      Worst w = worstBone(human, p.bones);
      if (w.by > r.worst.by) r.worst = w;
      r.stretch = std::max(r.stretch, worstStretch(human, p.bones, p.rig ? p.rig->scale() : 1));
    }
  }
  if (last) last(st);
  return r;
}

void report(const char* what, const Run& r) {
  std::printf("    %-28s worst %-22s %5.1f deg past (%s), stretch %.1f mm\n", what, r.worst.bone.c_str(), r.worst.by * 180 / kPi,
              r.worst.what.c_str(), r.stretch * 1000);
}
}  // namespace

TEST(every_bone_of_a_person_stays_inside_what_a_joint_can_do) {
  const float allowed = 1.0f * kPi / 180;  // one degree, for the rounding of a turn read back into three angles
  struct Case {
    const char* what;
    const char* script;
    std::function<void(Stage&, float)> each;
  };
  auto lookAt = [](Vec3 at) {
    return [at](Stage& st, float) { st.people[0].animator->lookAt = at, st.people[0].animator->looking = true; };
  };
  const Case cases[] = {
      {"standing", "person(at: vec(0, 0, 0), facing: 0)\n", nullptr},
      {"walking", "let p = person(at: vec(0, 0, 0), facing: 0)\np.walk_to = vec(0, 0, -30)\n", nullptr},
      {"running", "let p = person(at: vec(0, 0, 0), facing: 0)\np.speed = 4\np.walk_to = vec(0, 0, -40)\n", nullptr},
      {"looking behind", "person(at: vec(0, 0, 0), facing: 0)\n", lookAt(Vec3(1.5f, 1.6f, 3))},
      {"looking up", "person(at: vec(0, 0, 0), facing: 0)\n", lookAt(Vec3(0, 6, -1))},
      {"looking at the feet", "person(at: vec(0, 0, 0), facing: 0)\n", lookAt(Vec3(0, 0, -0.4f))},
      {"sitting down", "let p = person(at: vec(0, 0, 0), facing: 0)\np.sitting = yes\n", nullptr},
  };
  bool ok = true;
  for (const Case& c : cases) {
    Run r = play(c.script, 4, c.each);
    report(c.what, r);
    if (r.worst.by > allowed || r.stretch > 0.002f) ok = false;
  }
  CHECK(ok);
}

TEST(a_look_behind_turns_the_eyes_head_chest_and_hips_together) {
  // a point behind the person's left shoulder: more than the neck alone can turn to
  const Vec3 target(-2.0f, 1.6f, 1.2f);
  bool ran = false;
  play("person(at: vec(0, 0, 0), facing: 0)\n", 3,
       [&](Stage& st, float) { st.people[0].animator->lookAt = target, st.people[0].animator->looking = true; },
       [&](const Stage& st) {
         ran = true;
         const Stage::Person& p = st.people[0];
         const Skeleton& h = p.rig->skeleton();
         auto ahead = [&](const char* n) {
           Vec3 f = p.bones[static_cast<size_t>(h.find(n))].rotation.rotate({0, 0, 1});
           return std::atan2(-f.x, -f.z);  // its turn to the left, from facing -z
         };
         const float want = std::atan2(-target.x, -target.z);
         const float hips = ahead("hips"), chest = ahead("upper_chest"), head = ahead("head");
         std::printf("    want %.0f: hips %.0f, chest %.0f, head %.0f deg\n", want * 180 / kPi, hips * 180 / kPi, chest * 180 / kPi, head * 180 / kPi);
         // each turns further than the one below it, and every one turns some
         CHECK(hips > 0.05f);
         CHECK(chest > hips + 0.05f);
         CHECK(head > chest + 0.2f);
         CHECK(head < want + 0.05f);
         // the eyes take the rest: each looks straight at the point (within a few degrees)
         for (const char* eye : {"left_eye", "right_eye"}) {
           const Transform& e = p.bones[static_cast<size_t>(h.find(eye))];
           CHECK(dot(e.rotation.rotate({0, 1, 0}), normalize(target - e.position)) > std::cos(0.08f));
         }
       });
  CHECK(ran);
}

TEST(the_skin_is_pulled_only_by_the_bones_under_it) {
  // every pull of every part of the body comes from a bone near the point it pulls (no eye pulling a nose,
  // no arm pulling the ribs beside it); the nose goes with the head and each fingertip with its own finger
  bool ran = false;
  play("person(at: vec(0, 0, 0), facing: 0)\n", 0.1f, nullptr, [&](const Stage& st) {
    ran = true;
    const Stage::Person& p = st.people[0];
    const Skeleton& h = p.rig->skeleton();
    const std::vector<Transform> rest = Pose::rest(h).world(h, Transform());
    auto far = [&](int b, Vec3 x) {
      const Vec3 a = rest[static_cast<size_t>(b)].position, e = rest[static_cast<size_t>(b)].apply({0, h.bones[static_cast<size_t>(b)].length, 0});
      const Vec3 ab = e - a;
      const float t = std::clamp(dot(x - a, ab) / std::max(1e-10f, lengthSq(ab)), 0.0f, 1.0f);
      return length(x - (a + ab * t));
    };
    int strays = 0;
    std::string worst;
    for (auto [placed, bend] : p.body) {
      (void)bend;
      const Mesh& m = st.scene.meshes[static_cast<size_t>(st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(placed)].instance)].mesh)];
      for (size_t v = 0; v < m.positions.size(); ++v)
        for (int k = 0; k < 8 && m.pulls[v].pull[k] > 0; ++k)
          // the hips' bone is short, and the pelvis round it wide: it may reach further
          if (m.pulls[v].pull[k] > 0.1f && far(m.pulls[v].bone[k], m.positions[v]) > (h.bones[m.pulls[v].bone[k]].name == "hips" ? 0.3f : 0.22f))
            ++strays, worst = h.bones[m.pulls[v].bone[k]].name;
    }
    if (strays) std::printf("    %d pulls from far bones (one: %s)\n", strays, worst.c_str());
    CHECK(strays == 0);
    // the nose's tip, and the tip of the left index finger
    const Mesh& skin = st.scene.meshes[static_cast<size_t>(st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(p.body[0].first)].instance)].mesh)];
    size_t nose = 0, tip = 0;
    float front = kInf;
    const Transform& f3 = rest[static_cast<size_t>(h.find("left_index_3"))];
    const Vec3 fingertip = f3.apply({0, h.bones[static_cast<size_t>(h.find("left_index_3"))].length, 0});
    float near = kInf;
    for (size_t v = 0; v < skin.positions.size(); ++v) {
      const Vec3 x = skin.positions[v];
      if (x.y > 1.6f && x.y < 1.7f && std::fabs(x.x) < 0.01f && x.z < front) front = x.z, nose = v;
      if (length(x - fingertip) < near) near = length(x - fingertip), tip = v;
    }
    auto pullOf = [&](size_t v, const char* bone) {
      float w = 0;
      for (int k = 0; k < 8; ++k)
        if (skin.pulls[v].pull[k] > 0 && skin.pulls[v].bone[k] == h.find(bone)) w += skin.pulls[v].pull[k];
      return w;
    };
    CHECK(pullOf(nose, "head") > 0.95f);
    CHECK(pullOf(tip, "left_index_3") > 0.8f);
  });
  CHECK(ran);
}
