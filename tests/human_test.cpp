// The standard human moves the way a person can (docs/HUMAN.md): every bone of every person stays inside the
// range a real joint has, whatever the walker, the look or the fighting moves ask of it; a limb never stretches
// past its length; a turn to look behind is shared from the eyes down to the feet.
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <functional>
#include <map>
#include <string>
#include <tuple>

#include "engine/anim/body.h"
#include "engine/anim/clip.h"
#include "engine/anim/skeleton.h"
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
    if (b.free || b.parent < 0 || b.ring == 2) continue;  // a twist bone is no joint: it follows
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
    auto trunk = [&](int b) {
      const std::string& n = h.bones[static_cast<size_t>(b)].name;
      return n == "hips" || n == "spine" || n == "spine_2" || n == "chest" || n == "upper_chest";
    };
    int strays = 0;
    std::string worst;
    for (auto [placed, bend] : p.body) {
      (void)bend;
      const Mesh& m = st.scene.meshes[static_cast<size_t>(st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(placed)].instance)].mesh)];
      for (size_t v = 0; v < m.positions.size(); ++v)
        for (int k = 0; k < 8 && m.pulls[v].pull[k] > 0; ++k)
          // the trunk's bones run up its middle, and the trunk is wide: they may reach out to the armpits and hips
          if (m.pulls[v].pull[k] > 0.1f && far(m.pulls[v].bone[k], m.positions[v]) > (trunk(m.pulls[v].bone[k]) ? 0.3f : 0.22f))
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

TEST(the_skin_is_a_cage_of_rings_smoothed_onto_the_flesh) {
  // the standard human's skin is made the way a modeller makes one (anim/cage.h): so its two sides are mirror
  // images, bone for bone; its triangles are well shaped (no slivers, which shade and bend badly); and each
  // eye has the opening its lids close round
  bool ran = false;
  play("person(at: vec(0, 0, 0), facing: 0)\n", 0.05f, nullptr, [&](const Stage& st) {
    ran = true;
    const Stage::Person& p = st.people[0];
    const Skeleton& h = p.rig->skeleton();
    const Mesh& skin = st.scene.meshes[static_cast<size_t>(st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(p.body[0].first)].instance)].mesh)];
    // mirror images: every point has its twin across the middle (within half a millimetre: pressing onto the
    // flesh rounds each side a little differently), pulled by the twin bones as much
    std::map<std::tuple<int, int, int>, std::vector<size_t>> at;
    auto cell = [](Vec3 x) { return std::make_tuple(static_cast<int>(std::floor(x.x * 1e3f)), static_cast<int>(std::floor(x.y * 1e3f)), static_cast<int>(std::floor(x.z * 1e3f))); };
    for (size_t v = 0; v < skin.positions.size(); ++v) at[cell(skin.positions[v])].push_back(v);
    auto unlikeness = [&](size_t v, size_t t) {
      float most = 0;
      for (int k = 0; k < 8 && skin.pulls[v].pull[k] > 0; ++k) {
        const int b = skin.pulls[v].bone[k], twin = h.bones[static_cast<size_t>(b)].mirror >= 0 ? h.bones[static_cast<size_t>(b)].mirror : b;
        float w = 0;
        for (int j = 0; j < 8; ++j)
          if (skin.pulls[t].pull[j] > 0 && skin.pulls[t].bone[j] == twin) w += skin.pulls[t].pull[j];
        most = std::max(most, std::fabs(w - skin.pulls[v].pull[k]));
      }
      return most;
    };
    // the twin: of the points at the mirror place, the one pulled most alike
    auto twinOf = [&](size_t v) -> long {
      const Vec3 x(-skin.positions[v].x, skin.positions[v].y, skin.positions[v].z);
      const auto [i, j, k] = cell(x);
      long best = -1;
      for (int a = -1; a <= 1; ++a)
        for (int b = -1; b <= 1; ++b)
          for (int c = -1; c <= 1; ++c)
            if (auto it = at.find({i + a, j + b, k + c}); it != at.end())
              for (size_t u : it->second)
                if (length(skin.positions[u] - x) < 5e-4f && (best < 0 || unlikeness(v, u) < unlikeness(v, static_cast<size_t>(best)))) best = static_cast<long>(u);
      return best;
    };
    int lonely = 0, unlike = 0;
    for (size_t v = 0; v < skin.positions.size(); ++v) {
      const long t = twinOf(v);
      if (t < 0) ++lonely;
      else if (unlikeness(v, static_cast<size_t>(t)) > 0.02f) ++unlike;
    }
    // and no two points pressed onto one place (where they are, the skin is folded), but for the shut lips
    // touching: the upper more with the head and the lower more with the jaw (a fifth of the jaw's pull or more
    // apart), they part as the mouth opens
    auto jawOf = [&](size_t v) {
      float w = 0;
      for (int k = 0; k < 8; ++k)
        if (skin.pulls[v].pull[k] > 0 && h.bones[static_cast<size_t>(skin.pulls[v].bone[k])].name == "jaw") w += skin.pulls[v].pull[k];
      return w;
    };
    // (a point on a seam of the skin's map is one point in two copies, one for each side: docs/HUMAN.md part 5)
    const std::vector<uint32_t> place = skin.places();
    int piled = 0;
    for (size_t v = 0; v < skin.positions.size(); ++v) {
      const auto [i, j, k] = cell(skin.positions[v]);
      for (int a = -1; a <= 1; ++a)
        for (int b = -1; b <= 1; ++b)
          for (int c = -1; c <= 1; ++c)
            if (auto it = at.find({i + a, j + b, k + c}); it != at.end())
              for (size_t u : it->second)
                if (u > v && place[u] != place[v] && length(skin.positions[u] - skin.positions[v]) < 3e-4f &&
                    std::fabs(jawOf(u) - jawOf(v)) < 0.15f)
                  ++piled;
    }
    std::printf("    %zu points, %d without a twin, %d pulled unlike their twin, %d on top of another\n", skin.positions.size(), lonely, unlike, piled);
    CHECK(lonely == 0);
    CHECK(unlike == 0);
    CHECK(piled == 0);  // no two points pressed onto one place (a fold)
    // well shaped: all but 2 in 100 triangles have every corner wider than 15 degrees (most of those are round
    // the ears, which the face's own step gives a shape of their own)
    int sliver = 0;
    const size_t tris = skin.indices.size() / 3;
    for (size_t t = 0; t < tris; ++t) {
      const Vec3 a = skin.positions[skin.indices[3 * t]], b = skin.positions[skin.indices[3 * t + 1]], c = skin.positions[skin.indices[3 * t + 2]];
      auto corner = [](Vec3 o, Vec3 p, Vec3 q) { return std::acos(std::clamp(dot(normalize(p - o), normalize(q - o)), -1.0f, 1.0f)); };
      if (std::min({corner(a, b, c), corner(b, c, a), corner(c, a, b)}) < 15 * kPi / 180) ++sliver;
    }
    std::printf("    %zu triangles, %d with a corner under 15 degrees\n", tris, sliver);
    CHECK(sliver < static_cast<int>(tris / 50));
    // the eyes' openings: edges with a face on one side only, close round each eye
    std::map<std::pair<uint32_t, uint32_t>, int> uses;
    for (size_t t = 0; t < tris; ++t)
      for (int e = 0; e < 3; ++e) {
        const uint32_t a = skin.indices[3 * t + e], b = skin.indices[3 * t + (e + 1) % 3];
        uses[{std::min(a, b), std::max(a, b)}] += 1;
      }
    const std::vector<Transform> rest = Pose::rest(h).world(h, Transform());
    for (const char* eye : {"left_eye", "right_eye"}) {
      const Vec3 e = rest[static_cast<size_t>(h.find(eye))].position;
      int rim = 0;
      for (auto& [edge, n] : uses)
        if (n == 1 && length(skin.positions[edge.first] - e) < 0.02f) ++rim;
      CHECK(rim > 16);
    }
  });
  CHECK(ran);
}

TEST(a_forearm_turned_palm_up_twists_along_its_length_not_at_the_elbow) {
  // the left forearm turned 150 degrees (palm down to palm up): the skin at the elbow stays nearly still, the
  // middle of the forearm turns about half, the wrist all of it, and the forearm keeps its thickness
  bool ran = false;
  play("person(at: vec(0, 0, 0), facing: 0)\n", 0.1f, nullptr, [&](const Stage& st) {
    const Stage::Person& per = st.people[0];
    if (!per.rig || per.body.empty()) return;
    const Skeleton& h = per.rig->skeleton();
    const Mesh& skin = st.scene.meshes[static_cast<size_t>(st.scene.instances[static_cast<size_t>(st.placed[static_cast<size_t>(per.body[0].first)].instance)].mesh)];
    if (skin.pulls.size() != skin.positions.size() || skin.positions.empty()) return;
    ran = true;
    Pose pose = Pose::rest(h);
    const int fore = h.find("left_forearm");
    pose.local[static_cast<size_t>(fore)].rotation = h.bones[static_cast<size_t>(fore)].rest.rotation * turnFromBendSideTwist({0, 0, -150 * kPi / 180});
    const std::vector<Transform> rest = Pose::rest(h).world(h, Transform());
    std::vector<Transform> now = pose.world(h, Transform());
    followTwists(h, now);
    Mesh bent;
    bend(skin, bendMatrices(Mat4(), rest, now), bent);
    const Vec3 E = rest[static_cast<size_t>(fore)].position, W = rest[static_cast<size_t>(h.find("left_hand"))].position;
    const Vec3 axis = normalize(W - E);
    const float len = length(W - E);
    // the mean turn about the forearm (degrees) and the mean distance from it, of the skin round a point along it
    auto at = [&](float t, float& radius, float& radiusNow) {
      float turn = 0, r0 = 0, r1 = 0;
      int n = 0;
      for (size_t i = 0; i < skin.positions.size(); ++i) {
        const Vec3 d = skin.positions[i] - E;
        const float along = dot(d, axis) / len;
        const Vec3 off = d - axis * dot(d, axis);
        if (std::fabs(along - t) > 0.04f || length(off) > 0.06f || length(off) < 0.01f) continue;
        const Vec3 dn = bent.positions[i] - E;
        const Vec3 offNow = dn - axis * dot(dn, axis);
        turn += std::atan2(dot(cross(off, offNow), axis), dot(off, offNow)), r0 += length(off), r1 += length(offNow), ++n;
      }
      radius = n ? r0 / n : 0, radiusNow = n ? r1 / n : 0;
      return n ? std::fabs(turn / n) * 180 / kPi : -1.0f;
    };
    float r0, r1, mr0, mr1;
    const float elbow = at(0.06f, r0, r1), middle = at(0.5f, mr0, mr1), wrist = at(0.94f, r0, r1);
    std::printf("    forearm turned 150 deg: elbow %.0f, middle %.0f, wrist %.0f deg; middle %.1f mm thick of %.1f\n", elbow, middle, wrist,
                mr1 * 2000, mr0 * 2000);
    CHECK(elbow >= 0 && elbow < 35);
    CHECK(middle > 45 && middle < 110);
    CHECK(wrist > 115);
    CHECK(mr1 > mr0 * 0.93f);
  });
  CHECK(ran);
}
