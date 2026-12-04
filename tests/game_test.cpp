// The game kit (engine/game) and its words (words_game.cpp).
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>

#include "engine/game/fight.h"
#include "engine/game/hero.h"
#include "engine/game/mind.h"
#include "engine/project/project.h"
#include "engine/script/scene_api.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::game;

namespace {
// moves over a flat floor at y 0, nothing in the way
Vec3 flatMove(Vec3 feet, Vec3 move, float) { return Vec3(feet.x + move.x, 0, feet.z + move.z); }
float flatGround(Vec3) { return 0; }
// steps an arena until a fighter's swing is over (or a second passes)
void runSwing(Arena& arena, int f, Rng& rng) {
  for (int i = 0; i < 240 && arena.striking(f); ++i) arena.update(1.0f / 120, rng);
}
}  // namespace

TEST(game_reach_arc_thrust_and_spin) {
  Swing arc;  // 2.2 m, 110 degrees
  CHECK(inReach({0, 0, 0}, {0, 0, -1}, arc, {0, 0, -2}, 0.4f));
  CHECK(inReach({0, 0, 0}, {0, 0, -1}, arc, {1.2f, 0, -1.2f}, 0.4f));  // 45 degrees off: inside 55
  CHECK(!inReach({0, 0, 0}, {0, 0, -1}, arc, {0, 0, 2}, 0.4f));        // behind
  CHECK(!inReach({0, 0, 0}, {0, 0, -1}, arc, {0, 0, -3}, 0.4f));       // too far (2.6 to its skin)
  CHECK(!inReach({0, 0, 0}, {0, 0, -1}, arc, {0, 3, -1}, 0.4f));       // far above
  Swing thrust;
  thrust.thrust = true, thrust.reach = 2.6f, thrust.width = 0.45f;
  CHECK(inReach({0, 0, 0}, {0, 0, -1}, thrust, {0.3f, 0, -2.4f}, 0.3f));
  CHECK(!inReach({0, 0, 0}, {0, 0, -1}, thrust, {1.5f, 0, -1.5f}, 0.3f));  // to the side of the line
  Swing spin;
  spin.all = true;
  CHECK(inReach({0, 0, 0}, {0, 0, -1}, spin, {0, 0, 2}, 0.4f));  // all round
}

TEST(game_hits_crits_and_blocks) {
  Arena arena;
  Rng rng(7);
  Fighter a, b;
  a.power = 6, a.crit = 0, a.team = 1;
  b.position = {0, 0, -1.5f}, b.health = b.maxHealth = 100, b.team = 2;
  int ia = arena.add(a), ib = arena.add(b);
  Swing s;
  arena.strike(ia, s);
  runSwing(arena, ia, rng);
  CHECK_NEAR(arena.fighter(ib).health, 94, 1e-4);  // floor(6 x 1)
  CHECK(arena.hits.size() == 1);
  CHECK(!arena.hits[0].crit);
  arena.hits.clear();
  // a sure crit doubles it; a skill's factor multiplies first
  arena.fighter(ia).crit = 1;
  s.factor = 3.3f;
  arena.strike(ia, s);
  runSwing(arena, ia, rng);
  CHECK_NEAR(arena.fighter(ib).health, 94 - 38, 1e-4);  // floor(6 x 3.3) x 2
  CHECK(arena.hits.back().crit);
  // blocking takes 75% away
  arena.fighter(ia).crit = 0;
  s.factor = 10;
  arena.fighter(ib).blocking = true;
  arena.strike(ia, s);
  runSwing(arena, ia, rng);
  CHECK_NEAR(arena.fighter(ib).health, 56 - 15, 1e-4);  // floor(60 x 0.25)
  CHECK(arena.hits.back().blocked);
  // a team never hurts itself; each target is struck once a swing
  arena.fighter(ib).blocking = false;
  arena.fighter(ib).team = 1;
  arena.strike(ia, s);
  runSwing(arena, ia, rng);
  CHECK_NEAR(arena.fighter(ib).health, 41, 1e-4);
  // a killing blow puts it down
  arena.fighter(ib).team = 2;
  arena.hurt(ib, 500, ia);
  CHECK(!arena.fighter(ib).alive);
  CHECK(arena.deaths.size() == 1);
  arena.revive(ib, {0, 0, -1.5f});
  CHECK(arena.fighter(ib).alive);
  CHECK_NEAR(arena.fighter(ib).health, 100, 1e-4);
}

TEST(game_hero_rolls_sprints_and_combos) {
  Arena arena;
  Rng rng(3);
  Hero h;
  Fighter f;
  f.team = 1;
  h.fighter = arena.add(f);
  Swing s;
  h.combo = {s, s, s, s};
  HeroInput in;
  // a roll costs 15 and makes it untouchable at first
  in.roll = true;
  h.step(1.0f / 120, in, arena, flatMove, flatGround);
  CHECK(h.act == Hero::Act::kRoll);
  CHECK_NEAR(h.stamina.value, 85, 0.01);
  CHECK(arena.fighter(h.fighter).invulnerable > 0.2f);
  in.roll = false;
  for (int i = 0; i < 90; ++i) h.step(1.0f / 120, in, arena, flatMove, flatGround), arena.update(1.0f / 120, rng);
  CHECK(h.act == Hero::Act::kFree);
  CHECK(length(h.feet) > 3.0f);  // about 4 m
  // sprinting drains stamina; stopping lets it refill after a moment
  in.move = {0, 1}, in.sprint = true;
  float before = h.stamina.value;
  for (int i = 0; i < 120; ++i) h.step(1.0f / 120, in, arena, flatMove, flatGround), arena.update(1.0f / 120, rng);
  CHECK(h.stamina.value < before - 5);
  CHECK(h.speedNow > 8);
  // holding attack carries the combo on through its hits
  in = HeroInput();
  in.attack = true;
  int highest = -1;
  for (int i = 0; i < 360; ++i) {
    h.step(1.0f / 120, in, arena, flatMove, flatGround);
    arena.update(1.0f / 120, rng);
    highest = std::max(highest, h.comboAt);
  }
  CHECK(highest == 3);
  // a pause starts it again
  in.attack = false;
  for (int i = 0; i < 240; ++i) h.step(1.0f / 120, in, arena, flatMove, flatGround), arena.update(1.0f / 120, rng);
  in.attackPressed = true;
  h.step(1.0f / 120, in, arena, flatMove, flatGround);
  CHECK(h.comboAt == 0);
}

TEST(game_mind_chases_where_you_were_and_goes_home) {
  Arena arena;
  Rng rng(11);
  Fighter player, boar;
  player.team = 1, player.position = {0, 0, -6};
  boar.team = 2, boar.position = {0, 0, 0}, boar.power = 10;
  int ip = arena.add(player), ib = arena.add(boar);
  Mind m;
  m.fighter = ib, m.home = {0, 0, 0};
  m.spec.notice = 10, m.spec.speed = 5, m.spec.wander = 0;
  Swing charge;
  charge.windup = 0.6f, charge.active = 0.3f, charge.recovery = 0.8f, charge.reach = 3, charge.arc = 40, charge.lunge = 3;
  m.spec.attacks = {charge};
  std::vector<Mind> minds = {m};
  bool chased = false, struck = false;
  for (int i = 0; i < 600; ++i) {
    updateMinds(minds, arena, flatMove, 1.0f / 120);
    arena.update(1.0f / 120, rng);
    chased |= minds[0].state == MindState::kChase;
    struck |= minds[0].state == MindState::kStrike;
  }
  CHECK(chased);
  CHECK(struck);
  CHECK(arena.fighter(ip).health < 100);  // standing still, the charge lands
  // far past its leash it gives up and goes home, healing
  arena.fighter(ip).position = {0, 0, -200};
  arena.fighter(ib).health = 20;
  for (int i = 0; i < 2400; ++i) updateMinds(minds, arena, flatMove, 1.0f / 120), arena.update(1.0f / 120, rng);
  CHECK(length(arena.fighter(ib).position - Vec3(0, 0, 0)) < 1.0f);
  CHECK_NEAR(arena.fighter(ib).health, 100, 1e-3);
}

TEST(game_words_fight_in_a_scene) {
  script::Vm vm;
  script::Stage st;
  script::installStandardLibrary(vm);
  script::installSceneApi(vm, st);
  bool ok = vm.load(R"(
let me = person(at: vec(0, 0, 0))
let h = hero(me, health: 110, power: 6, crit: 0, combo: [{windup: 0.17 s, active: 0.1 s, recovery: 0.27 s, reach: 2.2 m, arc: 110 deg}])
let sword = box(size: vec(0.05, 0.9, 0.02), at: vec(0, 0.5, 0))
attach sword, to: h, part: "right hand"
let post = box(size: vec(0.4, 1.6, 0.4), at: vec(0, 0.8, -1.6))
let dummy = fighter(post, name: "Training Dummy", health: 1000)
let boar = beast(at: vec(12, 0, 0), body: vec(0.55, 0.5, 1.0), legs: 0.35)
let pig = fighter(boar, name: "Boar", health: 50, power: 10, mind: {notice: 14 m, speed: 7, attacks: [{windup: 0.6 s, active: 0.3 s, recovery: 0.8 s, reach: 3 m, arc: 40 deg, lunge: 3 m}]})
let hits = 0
let dummy_hits = 0
let deaths = 0
when "hit"
  hits += 1
  if event.target == dummy
    dummy_hits += 1
when "death"
  deaths += 1
)", "fight.loop");
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  CHECK(st.play.arena.count() == 3);
  CHECK(st.play.hasHero);
  CHECK(st.beasts.size() == 1);
  CHECK(st.riders.size() == 1);
  // one press: one swing at the dummy in front
  st.play.input.attackPressed = true;
  for (int i = 0; i < 90; ++i) vm.update(1.0 / 120), st.update(1.0f / 120);
  CHECK_NEAR(st.play.arena.fighter(1).health, 994, 1e-3);
  CHECK(!st.play.floaters.empty());
  vm.update(1.0 / 120);
  CHECK(vm.global("dummy_hits").n == 1);
  // the sword rides in the hand: near the body, moved since it was made
  Vec3 swordAt = st.placed[st.riders[0].things[0].first].position;
  CHECK(length(swordAt - Vec3(0, 1, 0)) < 1.2f);
  // the boar notices, charges, and the hero takes a blow
  for (int i = 0; i < 600; ++i) vm.update(1.0 / 120), st.update(1.0f / 120);
  CHECK(st.play.arena.fighter(0).health < 110);
  CHECK(vm.global("hits").n >= 2);
  // the script's own blow puts the boar down; the script hears it
  CHECK(vm.load("hurt pig, 1000, by: h", "more.loop"));
  for (int i = 0; i < 4; ++i) vm.update(1.0 / 120), st.update(1.0f / 120);
  CHECK(!st.play.arena.fighter(2).alive);
  CHECK(vm.global("deaths").n == 1);
}

TEST(game_data_reads_a_table) {
  namespace fs = std::filesystem;
  fs::path dir = fs::temp_directory_path() / "loop_game_data_test";
  fs::create_directories(dir / "data");
  std::ofstream(dir / "data" / "weapons.json") << R"({"longsword": {"reach": 2.2, "combo": [5, 3, 8]}, "names": ["iron", "steel"]})";
  script::Vm vm;
  script::Stage st;
  script::installStandardLibrary(vm);
  script::installSceneApi(vm, st);
  st.folder = dir.string() + "/";
  bool ok = vm.load(R"(
let w = data("weapons.json")
let reach = w.longsword.reach
let frames = w.longsword.combo.length
let second = w.names[1]
)", "data.loop");
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  CHECK_NEAR(vm.global("reach").n, 2.2, 1e-9);
  CHECK(vm.global("frames").n == 3);
  CHECK(vm.show(vm.global("second")) == "steel");
  fs::remove_all(dir);
}

// a bug fixed (2026-12-03): what is attached to a beast sat where it was made
// until the first frame; it sits on its part from the moment it is attached
TEST(game_attach_sits_on_its_part_at_once) {
  script::Vm vm;
  script::Stage st;
  script::installStandardLibrary(vm);
  script::installSceneApi(vm, st);
  bool ok = vm.load(R"(
let b = beast(at: vec(5, 0, 3), head: vec(0.3, 0.3, 0.4))
let tusk = sphere(radius: 0.02, collide: no)
attach tusk, to: b, part: "head", at: vec(0, 0, -0.25)
)", "attach.loop");
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  CHECK(st.riders.size() == 1);
  const script::Stage::Placed& p = st.placed[st.riders[0].things[0].first];
  const Transform& head = st.beasts[0].body->head;
  CHECK(length(p.position - (head.position + head.rotation.rotate(Vec3(0, 0, -0.25)))) < 1e-4f);
  CHECK(length(p.position - Vec3(0, 0, -0.25)) > 3);  // not left where it was made
}

// Swordbound's Training Yard, as it is in its folder: the hero's sword, health
// and combo come from the project's tables, and swinging at a dummy takes its
// health in the sword's own blows (6, or 12 on a crit)
TEST(game_swordbound_yard_fights_from_its_tables) {
  const std::string path = "projects/swordbound/places/yard.loop";
  std::string src;
  CHECK(readSceneSource(path, src));
  script::Vm vm;
  script::Stage st;
  script::installStandardLibrary(vm);
  script::installSceneApi(vm, st);
  st.folder = "projects/swordbound/places/";
  bool ok = vm.load(src, path);
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  if (!ok) return;
  CHECK(st.play.hasHero);
  CHECK(st.play.arena.count() == 5);  // the hero, three dummies, the boar
  // each by who it is, whatever order the yard made them in
  int boar = -1, middle = -1;
  for (int i = 0; i < st.play.arena.count(); ++i) {
    const game::Fighter& f = st.play.arena.fighter(i);
    if (f.name == "Thicket Boar") boar = i;
    if (f.name == "Training Dummy" && std::fabs(f.position.x) < 0.5f) middle = i;
  }
  CHECK(boar >= 0 && middle >= 0 && st.play.hero.fighter >= 0);
  if (boar < 0 || middle < 0 || st.play.hero.fighter < 0) return;
  const game::Fighter& me = st.play.arena.fighter(st.play.hero.fighter);
  CHECK_NEAR(me.power, 6, 1e-6);      // weapons.iron_longsword.damage
  CHECK_NEAR(me.crit, 0.12, 1e-6);
  CHECK_NEAR(me.maxHealth, 110, 1e-6);  // 100 + 10 a level, at level 1
  CHECK(st.play.hero.combo.size() == 4);
  CHECK_NEAR(st.play.hero.combo[0].windup, 5.0 / 30, 1e-5);
  CHECK_NEAR(st.play.arena.fighter(boar).maxHealth, 50, 1e-6);
  // run up to the middle dummy, then hold Attack for two seconds
  const double tick = 1.0 / 120;
  for (int i = 0; i < 600 && st.play.hero.feet.z > 2.7f; ++i) {
    st.play.input.move = Vec2(0, 1);
    vm.update(tick), st.update(static_cast<float>(tick));
  }
  st.play.input.move = Vec2(0);
  for (int i = 0; i < 240; ++i) {
    st.play.input.attack = true;
    st.play.input.attackPressed = i % 20 == 0;
    vm.update(tick), st.update(static_cast<float>(tick));
  }
  float lost = 100000 - st.play.arena.fighter(middle).health;
  CHECK(lost >= 4 * 6);
  CHECK(std::fmod(lost, 6.0f) < 1e-3f);
}

// a swing at a foe just out of reach steps the hero in and lands; one far off doesn't chase it
TEST(game_hero_steps_in_to_a_foe_just_out_of_reach) {
  for (float away : {3.2f, 6.0f}) {
    Arena arena;
    Rng rng(5);
    Hero h;
    Fighter me;
    me.team = 1;
    h.fighter = arena.add(me);
    Fighter post;
    post.team = 2, post.health = post.maxHealth = 1000, post.radius = 0.3f, post.position = Vec3(0, 0, -away);
    int target = arena.add(post);
    Swing s;  // reach 2.2 m
    h.combo = {s};
    HeroInput in;
    in.attackPressed = true;
    for (int i = 0; i < 120; ++i) {
      h.step(1.0f / 120, in, arena, flatMove, flatGround), arena.update(1.0f / 120, rng);
      in.attackPressed = false;
    }
    bool near = away < 4;
    CHECK((arena.fighter(target).health < 1000) == near);
    if (near) CHECK(h.feet.z < -0.5f && h.feet.z > -away + 0.3f);  // stepped in, stopped short
    else CHECK(std::fabs(h.feet.z) < 0.05f);
  }
}

namespace {
// a stroke along points (screen pixels, y down), drawn evenly over `seconds`
std::vector<StrokePoint> drawn(std::vector<Vec2> corners, float seconds) {
  std::vector<StrokePoint> s;
  float total = 0;
  for (size_t i = 1; i < corners.size(); ++i) total += length(corners[i] - corners[i - 1]);
  float along = 0;
  for (size_t i = 1; i < corners.size(); ++i) {
    Vec2 a = corners[i - 1], b = corners[i];
    float seg = length(b - a);
    for (int j = 0; j < 20; ++j) {
      float u = j / 20.0f;
      Vec2 p = a + (b - a) * u;
      s.push_back({p.x, p.y, seconds * (along + seg * u) / total});
    }
    along += seg;
  }
  s.push_back({corners.back().x, corners.back().y, seconds});
  return s;
}
std::vector<Vec2> ring(bool clockwise) {  // clockwise as seen on the screen (y down)
  std::vector<Vec2> p;
  for (int i = 0; i <= 36; ++i) {
    float a = (clockwise ? 1 : -1) * i * 10 * 3.14159265f / 180;
    p.push_back({100 * std::cos(a), 100 * std::sin(a)});
  }
  return p;
}
}  // namespace

TEST(game_strokes_read_their_way_power_and_shape) {
  Gesture g = readStroke(drawn({{0, 0}, {300, 0}}, 0.1f));  // a fast flick to the right
  CHECK(g.kind == Gesture::Kind::kSlash && g.name() == "right");
  CHECK_NEAR(g.power, 2.0, 0.01);
  g = readStroke(drawn({{0, 0}, {0, 200}}, 1.0f));  // a slow drag down
  CHECK(g.name() == "down" && g.dir == 6);
  CHECK_NEAR(g.power, 0.5, 0.01);
  CHECK(readStroke(drawn({{0, 0}, {-150, -150}}, 0.2f)).name() == "up-left");
  CHECK(readStroke(drawn({{0, 0}, {150, 140}}, 0.2f)).name() == "down-right");
  CHECK(readStroke(drawn(ring(true), 0.5f)).name() == "circle-right");
  CHECK(readStroke(drawn(ring(false), 0.5f)).name() == "circle-left");
  CHECK(readStroke(drawn({{0, 0}, {120, 0}, {120, 120}, {0, 120}, {0, 0}}, 0.6f)).name() == "square");
  CHECK(readStroke(drawn({{0, 0}, {0, 90}, {20, 115}, {50, 125}, {80, 115}, {100, 90}, {100, 0}}, 0.5f)).name() == "u");
  CHECK(readStroke(drawn({{0, 0}, {4, 3}}, 0.1f)).name() == "tap");
  CHECK(slashWay("up") == 2 && slashWay("down-left") == 5 && slashWay("square") < 0);
}

TEST(game_hero_strokes_swing_their_way_and_runs_make_specials) {
  Arena arena;
  Rng rng(9);
  Hero h;
  Fighter f;
  f.team = 1;
  h.fighter = arena.add(f);
  Swing base;
  h.combo = {base};
  Special cross;
  cross.name = "Cross Cut";
  cross.after = {"down-right", "down-left"};
  cross.swing.strikes = 2;
  h.specials = {cross};
  auto run = [&](HeroInput& in, int steps) {
    for (int i = 0; i < steps; ++i) {
      h.step(1.0f / 120, in, arena, flatMove, flatGround), arena.update(1.0f / 120, rng);
      in.attackPressed = in.stroked = false;
    }
  };
  // sword in hand: the hand goes where it's steered, and a plain press swings nothing
  HeroInput in;
  in.arm = true, in.aim = {90, 20}, in.attackPressed = true;
  run(in, 10);
  CHECK(h.freeArm && h.act == Hero::Act::kFree && h.aim.x == 90);
  // a slash down and to the right: a swing whose plane leans that way, harder for the power
  Gesture g;
  g.kind = Gesture::Kind::kSlash, g.dir = 7, g.power = 1.6f;
  in.stroke = g, in.stroked = true;
  run(in, 1);
  const Strike* s = arena.striking(h.fighter);
  CHECK(h.act == Hero::Act::kSwing && s);
  if (s) {
    CHECK_NEAR(s->swing.tilt, -45, 0.01);
    CHECK_NEAR(s->swing.factor, base.factor * 1.6f, 0.01);
  }
  CHECK(h.stamina.value < 100);
  run(in, 60);
  // then down and to the left soon after: the run makes the special
  g.dir = 5, in.stroke = g, in.stroked = true;
  run(in, 1);
  CHECK(h.specialsMade == 1 && h.special == "Cross Cut");
  s = arena.striking(h.fighter);
  CHECK(s && s->swing.strikes == 2);
  // the same two strokes with a long pause between them are just two slashes
  run(in, 300);
  g.dir = 7, in.stroke = g, in.stroked = true;
  run(in, 200);
  g.dir = 5, in.stroke = g, in.stroked = true;
  run(in, 1);
  CHECK(h.specialsMade == 1 && h.act == Hero::Act::kSwing);
  // letting go of the sword gives the combo back
  run(in, 200);
  in.arm = false, in.attackPressed = true;
  run(in, 1);
  CHECK(!h.freeArm && h.act == Hero::Act::kSwing && h.comboAt == 0);
}
