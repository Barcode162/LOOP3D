// The Yardstick's measured cards (docs/YARDSTICK.md): the tests a machine can
// run the same way on any engine. Loop3D's side is here; Godot's is
// tests/yardstick/godot/ (the same scenes, the same counts). Each card prints
// one line of JSON: {"card", "value", "unit", "detail"}. tools/yardstick.py
// gathers both engines' lines into tests/yardstick/measured.json.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>

#include "engine/core/random.h"
#include "engine/physics/physics.h"
#include "engine/script/vm.h"

namespace loop::yardstick {
namespace {

using Clock = std::chrono::steady_clock;
double msSince(Clock::time_point t) { return std::chrono::duration<double, std::milli>(Clock::now() - t).count(); }

void line(const char* card, double value, const char* unit, const std::string& detail) {
  std::printf("{\"engine\": \"loop3d\", \"card\": \"%s\", \"value\": %.4g, \"unit\": \"%s\", \"detail\": \"%s\"}\n", card, value,
              unit, detail.c_str());
  std::fflush(stdout);
}

// K01: one million steps of a script loop.
void k01() {
  script::Vm vm;
  script::installStandardLibrary(vm);
  vm.budget = 100000000;  // the runaway guard, lifted for the test
  const auto t = Clock::now();
  const bool ok = vm.load("let s = 0\nfor i from 1 to 1000000\n  s += i\n", "k01.loop");
  const double ms = msSince(t);
  const double s = vm.global("s").isNumber() ? vm.global("s").n : -1;
  line("K01", ms, "ms", std::string(ok && s == 500000500000.0 ? "sum right" : "WRONG SUM"));
}

// K12: 10 000 lines of script (5 000 small functions) made ready to run.
void k12() {
  std::string src;
  for (int i = 0; i < 5000; ++i) src += "to f" + std::to_string(i) + "(x)\n  return x * " + std::to_string(i) + " + 1\n";
  src += "let check = f4999(2)\n";
  script::Vm vm;
  script::installStandardLibrary(vm);
  const auto t = Clock::now();
  const bool ok = vm.load(src, "k12.loop");
  const double ms = msSince(t);
  line("K12", ms, "ms", ok && vm.global("check").n == 9999 ? "10000 lines, ran" : "FAILED");
}

physics::BodyDesc box(Vec3 at, Vec3 half, float mass) {
  physics::BodyDesc d;
  d.shape = physics::ShapeKind::kBox, d.halfExtents = half, d.mass = mass, d.position = at;
  return d;
}

// I01: towers of 2 to 20 one-metre boxes side by side, 10 s: the tallest that stands.
void i01() {
  physics::World w;
  int tops[21] = {0};
  for (int h = 2; h <= 20; ++h)
    for (int i = 0; i < h; ++i) tops[h] = w.addBody(box(Vec3(h * 3.0f, 0.5f + i, 0), Vec3(0.5f), 1));
  for (int f = 0; f < 600; ++f) w.step(1.0f / 60);
  int tallest = 0;
  std::string fell;
  for (int h = 2; h <= 20; ++h) {
    const Vec3 p = w.body(tops[h]).x;
    if (std::fabs(p.x - h * 3.0f) < 0.1f && std::fabs(p.z) < 0.1f && std::fabs(p.y - (h - 0.5f)) < 0.1f) tallest = std::max(tallest, h);
    else fell += (fell.empty() ? "" : " ") + std::to_string(h);
  }
  line("I01", tallest, "boxes", "fell: " + (fell.empty() ? std::string("none") : fell));
}

// I02: 2 000 boxes falling into a pile: the cost of each 1/60 s of game time, at Loop3D's own 120 sub-steps a
// second and at 60 (Godot's default), so the two line up.
void i02() {
  double mean[2], worst[2];
  const float rates[2] = {120, 60};
  for (int r = 0; r < 2; ++r) {
    physics::World w;
    w.stepRate = rates[r];
    Rng rng(7);
    for (int i = 0; i < 2000; ++i) {
      const int x = i % 20, z = (i / 20) % 20, y = i / 400;
      w.addBody(box(Vec3(x * 0.6f - 6 + rng.uniform() * 0.05f, 2 + y * 0.6f, z * 0.6f - 6), Vec3(0.25f), 1));
    }
    double total = 0;
    worst[r] = 0;
    for (int f = 0; f < 300; ++f) {
      const auto t = Clock::now();
      w.step(1.0f / 60);
      const double ms = msSince(t);
      total += ms, worst[r] = std::max(worst[r], ms);
    }
    mean[r] = total / 300;
  }
  char d[128];
  std::snprintf(d, sizeof d, "at 60 steps/s: mean %.2f ms, worst %.2f ms; at its own 120: mean %.2f ms, worst %.2f ms", mean[1],
                worst[1], mean[0], worst[0]);
  line("I02", mean[1], "ms", d);
}

// I03: a 5 cm ball at 500 m/s at a 10 cm wall: does it pass through?
void i03() {
  physics::World w;
  w.gravity = Vec3(0), w.groundPlane = false;
  w.addBody(box(Vec3(10, 0, 0), Vec3(0.05f, 2, 2), 0));
  physics::BodyDesc b;
  b.shape = physics::ShapeKind::kSphere, b.radius = 0.05f, b.velocity = Vec3(500, 0, 0);
  const int ball = w.addBody(b);
  for (int f = 0; f < 30; ++f) w.step(1.0f / 60);
  const float x = w.body(ball).x.x;
  char d[64];
  std::snprintf(d, sizeof d, "ball ended at x = %.2f m (the wall is at 10 m)", x);
  line("I03", x < 10 ? 1 : 0, "stopped", d);
}

// I04: chains of 5 to 100 links (10 cm each), pinned at one end and let go level, 5 s: the longest that
// stays within 10 % of its length.
void i04() {
  physics::World w;
  w.groundPlane = false;
  const int lengths[] = {5, 10, 20, 50, 100};
  int ends[5];
  for (int c = 0; c < 5; ++c) {
    const float z = c * 2.0f;
    int prev = -1;
    for (int i = 0; i < lengths[c]; ++i) {
      physics::BodyDesc b;
      b.shape = physics::ShapeKind::kSphere, b.radius = 0.04f, b.mass = 0.1f, b.position = Vec3(0.1f * (i + 1), 0, z);
      const int link = w.addBody(b);
      physics::Joint j;
      j.kind = physics::Joint::Kind::kBall;
      j.a = link, j.b = prev, j.localA = Vec3(-0.05f, 0, 0);
      j.localB = prev < 0 ? Vec3(0.05f, 0, z) : Vec3(0.05f, 0, 0);  // the pin's world point, or the last link's end
      w.addJoint(j);
      prev = link;
    }
    ends[c] = prev;
  }
  for (int f = 0; f < 300; ++f) w.step(1.0f / 60);
  int longest = 0;
  std::string d;
  for (int c = 0; c < 5; ++c) {
    const Vec3 p = w.body(ends[c]).x - Vec3(0.05f, 0, c * 2.0f);
    const float stretch = (length(p) + 0.05f) / (lengths[c] * 0.1f) - 1;
    if (stretch < 0.1f) longest = std::max(longest, lengths[c]);
    char one[48];
    std::snprintf(one, sizeof one, "%s%d: %+.0f%%", d.empty() ? "" : ", ", lengths[c], stretch * 100);
    d += one;
  }
  line("I04", longest, "links", d);
}

// I13: 10 000 rays against 1 000 fixed boxes.
void i13() {
  physics::World w;
  w.groundPlane = false;
  Rng rng(3);
  for (int i = 0; i < 1000; ++i)
    w.addBody(box(Vec3(rng.uniform() * 100 - 50, rng.uniform() * 20, rng.uniform() * 100 - 50), Vec3(0.5f), 0));
  w.step(1.0f / 60);
  int hits = 0;
  const auto t = Clock::now();
  for (int i = 0; i < 10000; ++i) {
    Ray r;
    r.o = Vec3(rng.uniform() * 100 - 50, 10, rng.uniform() * 100 - 50);
    r.d = normalize(Vec3(rng.uniform() - 0.5f, rng.uniform() - 0.5f, rng.uniform() - 0.5f));
    hits += w.raycast(r, 100).hit();
  }
  const double ms = msSince(t);
  line("I13", ms, "ms", std::to_string(hits) + " of 10000 hit");
}

}  // namespace

int run(const std::string& card) {
  struct { const char* id; void (*fn)(); } cards[] = {{"K01", k01}, {"K12", k12}, {"I01", i01}, {"I02", i02},
                                                      {"I03", i03}, {"I04", i04}, {"I13", i13}};
  bool any = false;
  for (auto& c : cards)
    if (card == "all" || card == c.id) c.fn(), any = true;
  if (!any) std::fprintf(stderr, "no measured card %s (K01 K12 I01 I02 I03 I04 I13, or all)\n", card.c_str());
  return any ? 0 : 1;
}

}  // namespace loop::yardstick
