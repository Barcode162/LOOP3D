// The measuring wall (docs/HUMAN.md, part 0): the standard person measured as an artist and an anthropometrist
// would, each length a share of height beside a real adult's. The measurer is checked on a body whose sizes
// are known; the standard person's whole table is printed once, and every measure already right is held, so
// it can't drift off again. A goal that brings a measure in adds it to `held`.
#include <cmath>
#include <cstdio>
#include <string>

#include "engine/anim/body.h"
#include "engine/anim/measure.h"
#include "engine/script/human_kit.h"
#include "engine/script/scene_api.h"
#include "engine/script/vm.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::script;

namespace {
// the standard person's whole skin, bare (no clothes to hide any of it), standing at rest
struct Bare {
  Vm vm;
  Stage st;
  Mesh skin;
  const anim::Skeleton* skeleton = nullptr;
  Bare() {
    installStandardLibrary(vm);
    installSceneApi(vm, st);
    if (!vm.load("title \"wall\"\n", "wall.loop")) return;
    const StandardHuman h = standardHuman(vm);
    skeleton = h.skeleton;
    anim::BodySpec bare = *h.spec;
    std::vector<anim::Layer> keep;
    for (const anim::Layer& l : bare.layers)
      if (l.name == "eyes") keep.push_back(l);
    bare.layers = keep;
    for (const anim::BodyPart& p : anim::makeBody(bare, *skeleton))
      if (p.name == "skin") skin = p.mesh;
  }
};
Bare& bare() {
  static Bare b;
  return b;
}
}  // namespace

TEST(the_measurer_reads_a_body_of_known_sizes) {
  Bare& b = bare();
  CHECK(b.skeleton != nullptr);
  CHECK(!b.skin.positions.empty());
  const anim::Proportions p = anim::measureBody(b.skin, *b.skeleton);
  // the person stands about 1.75 m, and every measure finds what it looks for
  CHECK(p.stature > 1.6f && p.stature < 1.9f);
  CHECK(p.items.size() >= 18);
  for (const anim::Measure& m : p.items) CHECK(m.value > 0.01f && m.value < 1.0f);
  // a head is a few times taller than wide, never more than a sixth of the body: the chin was found
  const anim::Measure* head = p.find("head");
  CHECK(head && head->value > 0.09f && head->value < 0.17f);
}

TEST(the_standard_person_measured_against_real_adults) {
  Bare& b = bare();
  if (!b.skeleton) return;
  const anim::Proportions p = anim::measureBody(b.skin, *b.skeleton);
  int in = 0;
  for (const anim::Measure& m : p.items) in += m.within();
  std::printf("\n  the measuring wall: %d of %zu measures within reach of a real adult's (stature %.3f m)\n%s", in, p.items.size(), p.stature,
              anim::proportionReport(p).c_str());
  // the measures already right, held there
  for (const char* name : {"eyes_in_head", "head_length", "head_breadth", "chest_breadth", "waist_breadth", "waist_depth", "upper_arm", "forearm",
                           "hand", "thigh", "shin"}) {
    const anim::Measure* m = p.find(name);
    CHECK(m && m->within());
  }
}
