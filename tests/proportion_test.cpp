// The measuring wall (docs/HUMAN.md, part 0): the standard person measured as an artist and an anthropometrist
// would, each length a share of height beside a real adult's. The measurer is checked on a body whose sizes
// are known; the standard person's whole table is printed once, and every measure already right is held, so
// it can't drift off again.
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
  anim::BodySpec spec;
  Bare() {
    installStandardLibrary(vm);
    installSceneApi(vm, st);
    if (!vm.load("title \"wall\"\n", "wall.loop")) return;
    const StandardHuman h = standardHuman(vm);
    skeleton = h.skeleton, spec = *h.spec;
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
  // every measure, held within a real adult's reach (the frame, 2026-12-06: all 19 brought in)
  for (const anim::Measure& m : p.items) {
    if (!m.within()) std::printf("  off: %s\n", m.name.c_str());
    CHECK(m.within());
  }
}

TEST(the_face_measured_over_its_own_skull) {
  // the skull (docs/HUMAN.md, part 4b) under the face, and the flesh between them at each forensic landmark
  Bare& b = bare();
  if (!b.skeleton) return;
  const anim::Skull skull = anim::wholeSkull(b.spec);
  CHECK(!skull.parts.empty());
  const std::vector<anim::Measure> d = anim::measureDepths(skull, anim::fleshFieldOf(b.spec.flesh));
  int in = 0, through = 0;
  for (const anim::Measure& m : d) in += m.within(), through += m.value < 0;
  std::printf("\n  the face over its skull: %d of %zu landmarks as thick as a real adult's, the bone through the skin at %d\n%s", in, d.size(), through,
              anim::depthReport(d).c_str());
  // every named landmark is found, on the middle and the near side, and measured within a few centimetres
  CHECK(d.size() >= 30);
  for (const anim::Measure& m : d) CHECK(std::fabs(m.value) < 0.04f);
}

TEST(figures_measured_against_real_children_and_women) {
  // the standard skin on each figure's bones (docs/HUMAN.md, part 2), measured on the wall: heads tall, the
  // crotch's height and the hips' breadth, each a share of stature, beside real people's
  Bare& b = bare();
  if (!b.skeleton) return;
  struct Want {
    const char* who;
    anim::Figure fig;
    float head, crotch, hips;
  };
  // heads tall 6.2, 4.8 and 7.25; legs (stature less sitting height) 0.465, 0.43 and 0.475 of stature; a
  // woman's hips about a tenth broader than a man's against her height
  const Want wants[] = {{"girl of 8", {8, 1}, 1 / 6.2f, 0.46f, 0}, {"child of 2", {2, 0}, 1 / 4.8f, 0.425f, 0}, {"woman", {30, 1}, 1 / 7.25f, 0.47f, 0.214f}};
  for (const Want& w : wants) {
    const anim::FigureScales sc = anim::figureScales(*b.skeleton, w.fig);
    const anim::Skeleton bones = anim::scaledSkeleton(*b.skeleton, sc.bones);
    std::vector<anim::BodyPart> parts = {{"skin", b.skin}};
    anim::scaleBody(parts, *b.skeleton, bones, sc.bones);
    const anim::Proportions p = anim::measureBody(parts[0].mesh, bones);
    const anim::Measure *head = p.find("head"), *crotch = p.find("crotch"), *hips = p.find("hip_breadth");
    CHECK(head && crotch && hips);
    if (!head || !crotch || !hips) continue;
    std::printf("\n  %-10s stature %.3f  head %.3f (real %.3f)  crotch %.3f (real %.3f, ours 0.464 to a real 0.475)  hips %.3f", w.who, p.stature, head->value, w.head, crotch->value, w.crotch,
                hips->value);
    CHECK(std::fabs(p.stature - 1.756f) < 0.02f);
    CHECK(std::fabs(head->value - w.head) < 0.01f);
    // the legs against the standard's (whose own crotch is held by the test above): as much shorter as a
    // real child's are than a real man's (0.475)
    const anim::Measure* crotch0 = anim::measureBody(b.skin, *b.skeleton).find("crotch");
    CHECK(crotch0 && std::fabs(crotch->value / crotch0->value - w.crotch / 0.475f) < 0.02f);
    if (w.hips > 0) CHECK(std::fabs(hips->value - w.hips) < 0.01f);
  }
  std::printf("\n");
}
