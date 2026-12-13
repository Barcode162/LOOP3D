// The game kit's words (registered by installSceneApi, scene_api.cpp): fighters
// and their minds, the hero the player steers, four-legged beasts, things that
// ride on bodies, and a game's data tables. The fight itself is engine/game;
// its step on the stage is play.cpp. Nothing here names a game.
#include <cmath>

#include "engine/project/project.h"
#include "engine/script/words_internal.h"

namespace loop::script::words {
namespace {

constexpr float kDegrees = 180.0f / kPi;

Value getFighter(Vm& vm, Thing& t, const std::string& f, bool& found);
bool setFighter(Vm& vm, Thing& t, const std::string& f, const Value& v);
const ThingClass kFighterClass{"fighter", getFighter, setFighter,
                               {"name", "team", "health", "max_health", "power", "crit", "crit_factor", "block", "blocking", "alive", "position",
                                "at", "facing", "radius", "height", "hittable", "level", "mind", "foe", "home", "stamina", "max_stamina", "combo",
                                "skill", "hands", "blade", "cadence", "drawn", "doing", "winded", "speed", "special", "specials"}};
Value getBeast(Vm& vm, Thing& t, const std::string& f, bool& found);
bool setBeast(Vm& vm, Thing& t, const std::string& f, const Value& v);
const ThingClass kBeastClass{"beast", getBeast, setBeast, {"position", "at", "facing", "walk_to", "walking", "speed", "visible"}};

Value fighterValue(Vm& vm, int i) { return i < 0 ? Value() : Value::object(vm.newThing(&kFighterClass, i)); }

int fighterOf(Vm& vm, Thing& t) {
  if (t.id < 0 || t.id >= stageOf(vm).play.arena.count()) vm.fail("that fighter is gone");
  return t.id;
}
int fighterArg(Args& a, int i, const char* name) {
  const Value* v = a.get(i, name);
  Thing* t = v ? v->as<Thing>() : nullptr;
  if (!t || t->cls != &kFighterClass) a.vm.fail(std::string(name) + " should be a fighter (made with fighter(...) or hero(...))");
  return fighterOf(a.vm, *t);
}
Stage::Beast& beastOf(Vm& vm, Thing& t) {
  Stage& s = stageOf(vm);
  if (t.id < 0 || t.id >= static_cast<int>(s.beasts.size())) vm.fail("that beast is gone");
  return s.beasts[t.id];
}

// ---- tables: a swing, a mind
float field(Table* t, const char* k, float fallback) {
  if (!t) return fallback;
  Value* v = t->find(k);
  return v && v->isNumber() ? f32(v->n) : fallback;
}
bool flagField(Table* t, const char* k, bool fallback) {
  if (!t) return fallback;
  Value* v = t->find(k);
  return v ? v->truthy() : fallback;
}
game::Swing swingFrom(Vm& vm, const Value& v, const std::string& what) {
  Table* t = v.as<Table>();
  if (!t) vm.fail(what + " should be a table, like {windup: 0.17 s, active: 0.1 s, recovery: 0.27 s, reach: 2.2 m, arc: 110 deg}");
  game::Swing s;
  s.windup = std::max(0.0f, field(t, "windup", s.windup));
  s.active = std::max(0.01f, field(t, "active", s.active));
  s.recovery = std::max(0.0f, field(t, "recovery", s.recovery));
  s.reach = field(t, "reach", s.reach);
  s.arc = field(t, "arc", s.arc / kDegrees) * kDegrees;
  s.thrust = flagField(t, "thrust", false);
  s.width = field(t, "width", s.width);
  s.factor = field(t, "damage", s.factor);
  s.lunge = field(t, "lunge", 0);
  s.stagger = field(t, "stagger", 0);
  s.push = field(t, "push", 0);
  s.all = flagField(t, "spin", false);
  s.from = field(t, "from", s.from / kDegrees) * kDegrees;
  s.to = field(t, "to", s.to / kDegrees) * kDegrees;
  s.tilt = field(t, "tilt", s.tilt / kDegrees) * kDegrees;
  s.strikes = std::max(1, static_cast<int>(field(t, "strikes", 1)));
  return s;
}
// specials: [{name: "Whirlwind", after: ["circle-right"], swing: {spin: yes, damage: 1.6}}, ...]
std::vector<game::Special> specialsFrom(Vm& vm, const Value& v) {
  std::vector<game::Special> out;
  if (v.isNothing()) return out;
  List* l = v.as<List>();
  const std::string like = "like [{name: \"Cross Cut\", after: [\"down-right\", \"down-left\"], swing: {damage: 1.4, strikes: 2}}]";
  if (!l) vm.fail("specials should be a list, " + like);
  for (size_t i = 0; i < l->items.size(); ++i) {
    Table* t = l->items[i].as<Table>();
    const std::string what = "special " + std::to_string(i + 1);
    if (!t) vm.fail(what + " should be a table, " + like);
    game::Special sp;
    if (Value* n = t->find("name")) sp.name = vm.show(*n);
    List* after = t->find("after") ? t->find("after")->as<List>() : nullptr;
    if (!after || after->items.empty()) vm.fail(what + " needs `after`: the strokes that make it, " + like);
    for (auto& x : after->items) {
      std::string k = vm.show(x);
      if (game::slashWay(k) < 0 && k != "circle-left" && k != "circle-right" && k != "square" && k != "u" && k != "tap")
        vm.fail(what + ": there's no stroke called \"" + k + "\"",
                "strokes: right, up-right, up, up-left, left, down-left, down, down-right, circle-left, circle-right, square, u, tap");
      sp.after.push_back(k);
    }
    if (Value* sw = t->find("swing")) sp.swing = swingFrom(vm, *sw, what + "'s swing");
    out.push_back(sp);
  }
  return out;
}
std::vector<game::Swing> swingsFrom(Vm& vm, const Value& v, const std::string& what) {
  std::vector<game::Swing> out;
  if (v.isNothing()) return out;
  List* l = v.as<List>();
  if (!l) vm.fail(what + " should be a list of swings, like [{windup: 0.17 s, reach: 2.2 m}, ...]");
  for (size_t i = 0; i < l->items.size(); ++i) out.push_back(swingFrom(vm, l->items[i], what + " " + std::to_string(i + 1)));
  return out;
}
game::MindSpec mindFrom(Vm& vm, const Value& v) {
  Table* t = v.as<Table>();
  if (!t) vm.fail("a mind should be a table, like {notice: 12 m, speed: 4.5, attacks: [{windup: 0.6 s, reach: 2 m}]}");
  game::MindSpec m;
  m.notice = field(t, "notice", m.notice);
  m.chaseDelay = field(t, "chase_delay", m.chaseDelay);
  m.speed = field(t, "speed", m.speed);
  m.walk = field(t, "walk", m.walk);
  m.turn = field(t, "turn", m.turn);
  m.leash = field(t, "leash", m.leash);
  m.giveUp = field(t, "give_up", m.giveUp);
  m.wander = field(t, "wander", m.wander);
  m.pause = field(t, "pause", m.pause);
  m.pack = static_cast<int>(field(t, "pack", -1));
  if (Value* at = t->find("attacks")) m.attacks = swingsFrom(vm, *at, "the mind's attack");
  return m;
}

// The hit spark: a few glowing beads, made once, flashed where blows land.
void ensureSparks(Stage& s) {
  Stage::Play& P = s.play;
  if (!P.sparks.empty()) return;
  Material m;
  m.name = "spark";
  m.baseColor = Vec3(1, 0.9f, 0.7f);
  m.emission = Vec3(1, 0.86f, 0.62f) * 9000.0f;
  int mat = s.scene.addMaterial(m);
  int mesh = cachedMesh(s, "spark", [] { return shapes::sphere(0.5f, 12, 6); });
  for (int k = 0; k < 6; ++k) {
    s.scene.add(mesh, mat);
    Stage::Placed pl;
    pl.instance = static_cast<int>(s.scene.instances.size() - 1);
    pl.visible = false;
    s.placed.push_back(pl);
    s.updateTransform(static_cast<int>(s.placed.size() - 1));
    P.sparks.push_back(static_cast<int>(s.placed.size() - 1));
    P.sparkAge.push_back(1);
  }
}

// Every part of a model (and the models made inside it).
void groupParts(Stage& s, int g, std::vector<int>& parts, std::vector<int>* lamps) {
  const Stage::Group& gr = s.groups[g];
  parts.insert(parts.end(), gr.parts.begin(), gr.parts.end());
  if (lamps) lamps->insert(lamps->end(), gr.lights.begin(), gr.lights.end());
  for (int c : gr.children) groupParts(s, c, parts, lamps);
}
Quat placedTurn(const Stage::Placed& p) { return p.useQuat ? p.quat : Quat::euler(p.rotation.x, p.rotation.y, p.rotation.z); }

// A fighter from the word's settings (fighter and hero share them).
int makeFighter(Args& a, int team) {
  Stage& s = stageOf(a.vm);
  Stage::Play& P = s.play;
  if (P.arena.count() >= 512) a.vm.fail("this scene already has 512 fighters, the most allowed");
  game::Fighter f;
  Stage::Play::Body b;
  const int index = P.arena.count();
  const Value* body = a.get(0, "body");
  if (body && !body->isNothing()) {
    Thing* t = body->as<Thing>();
    if (!t) a.vm.fail("a fighter's body is a person, a beast, a shape or a model");
    if (t->cls == &kPersonClass) {
      Stage::Person& per = personOf(a.vm, *t);
      if (per.fighter >= 0) a.vm.fail("that person is already a fighter");
      b.kind = 'p', b.index = t->id;
      f.position = per.animator->position, f.facing = per.animator->facing;
      f.radius = 0.4f, f.height = 1.8f;
    } else if (t->cls == &kBeastClass) {
      Stage::Beast& be = beastOf(a.vm, *t);
      if (be.fighter >= 0) a.vm.fail("that beast is already a fighter");
      b.kind = 'b', b.index = t->id;
      const anim::CreatureShape& sh = be.body->shape;
      f.position = be.body->position, f.facing = be.body->facing;
      f.radius = std::max(sh.body.x, sh.body.z * 0.6f) * 0.55f;
      f.height = sh.legs + sh.body.y + sh.head.y * 0.3f;
    } else if (t->cls == &kShapeClass) {
      Stage::Placed& p = placedOf(a.vm, *t);
      b.kind = 't', b.index = t->id;
      b.restAt = p.position, b.restTurn = placedTurn(p);
      f.position = Vec3(p.position.x, groundAt(s, p.position.x, p.position.z), p.position.z);
      f.radius = std::max(0.2f, std::max(p.size.x * p.scale.x, p.size.z * p.scale.z) * 0.5f);
      f.height = std::max(0.5f, p.position.y - f.position.y + p.size.y * p.scale.y * 0.5f);
    } else if (t->cls == &kGroupClass) {
      Stage::Group& g = groupOf(a.vm, *t);
      b.kind = 'g', b.index = t->id;
      std::vector<int> parts;
      groupParts(s, t->id, parts, nullptr);
      for (int pi : parts) {
        Transform r;
        r.position = s.placed[pi].position, r.rotation = placedTurn(s.placed[pi]);
        b.restParts.push_back({pi, r});
      }
      f.position = g.position;
      f.radius = 0.45f, f.height = 1.8f;
    } else {
      a.vm.fail("a fighter's body is a person, a beast, a shape or a model, not a " + t->cls->name);
    }
  }
  f.position = a.vec(-1, "at", f.position);
  f.facing = f32(a.num(-1, "facing", f.facing));
  f.name = a.text(-1, "name", "");
  f.team = static_cast<int>(a.num(-1, "team", team));
  f.maxHealth = std::max(1.0f, f32(a.num(-1, "health", 100)));
  f.health = f.shown = f.maxHealth;
  f.power = f32(a.num(-1, "power", 10));
  f.crit = f32(a.num(-1, "crit", 0));
  f.critFactor = f32(a.num(-1, "crit_factor", 2));
  f.block = f32(a.num(-1, "block", 0.75));
  f.radius = f32(a.num(-1, "radius", f.radius));
  f.height = f32(a.num(-1, "height", f.height));
  f.hittable = a.flag(-1, "hittable", true);
  b.level = f32(a.num(-1, "level", 0));
  P.arena.add(f);
  P.bodies.push_back(std::move(b));
  P.mindOf.push_back(-1);
  const Stage::Play::Body& made = P.bodies.back();
  if (made.kind == 'p') {
    Stage::Person& per = s.people[made.index];
    per.fighter = index;
    per.moves = std::make_unique<anim::Moves>();
    per.walking = false;
  } else if (made.kind == 'b') {
    s.beasts[made.index].fighter = index;
    s.beasts[made.index].walking = false;
  }
  if (const Value* mind = a.get(-1, "mind"); mind && !mind->isNothing()) {
    game::Mind m;
    m.spec = mindFrom(a.vm, *mind);
    m.fighter = index;
    m.home = f.position;
    m.seed = static_cast<uint32_t>(index) * 7919u + 17u;
    P.minds.push_back(std::move(m));
    P.mindOf[index] = static_cast<int>(P.minds.size() - 1);
  }
  ensureSparks(s);
  ++s.version;
  return index;
}

// ---- the fighter's fields
const char* mindName(game::MindState m) {
  switch (m) {
    case game::MindState::kIdle: return "idle";
    case game::MindState::kWander: return "wander";
    case game::MindState::kChase: return "chase";
    case game::MindState::kStrike: return "strike";
    case game::MindState::kHome: return "home";
    case game::MindState::kDown: return "down";
  }
  return "idle";
}
const char* heroDoing(game::Hero::Act a) {
  switch (a) {
    case game::Hero::Act::kFree: return "free";
    case game::Hero::Act::kSwing: return "swing";
    case game::Hero::Act::kSkill: return "skill";
    case game::Hero::Act::kRoll: return "roll";
    case game::Hero::Act::kDown: return "down";
  }
  return "free";
}
Value swingValue(Vm& vm, const game::Swing& s) {
  Table* t = vm.newTable();
  t->set("windup", Value::number(s.windup));
  t->set("active", Value::number(s.active));
  t->set("recovery", Value::number(s.recovery));
  t->set("reach", Value::number(s.reach));
  t->set("arc", Value::number(s.arc / kDegrees));
  t->set("damage", Value::number(s.factor));
  if (s.thrust) t->set("thrust", Value::boolean(true));
  if (s.all) t->set("spin", Value::boolean(true));
  return Value::object(t);
}

Value getFighter(Vm& vm, Thing& t, const std::string& f, bool& found) {
  Stage& s = stageOf(vm);
  Stage::Play& P = s.play;
  int i = fighterOf(vm, t);
  game::Fighter& fi = P.arena.fighter(i);
  const bool hero = P.hasHero && P.hero.fighter == i;
  const int mi = P.mindOf[i];
  found = true;
  if (f == "name") return vm.text(fi.name);
  if (f == "team") return Value::number(fi.team);
  if (f == "health") return Value::number(fi.health);
  if (f == "max_health") return Value::number(fi.maxHealth);
  if (f == "power") return Value::number(fi.power);
  if (f == "crit") return Value::number(fi.crit);
  if (f == "crit_factor") return Value::number(fi.critFactor);
  if (f == "block") return Value::number(fi.block);
  if (f == "blocking") return Value::boolean(fi.blocking);
  if (f == "alive") return Value::boolean(fi.alive);
  if (f == "position" || f == "at") return Value::vec(fi.position);
  if (f == "facing") return Value::number(fi.facing);
  if (f == "radius") return Value::number(fi.radius);
  if (f == "height") return Value::number(fi.height);
  if (f == "hittable") return Value::boolean(fi.hittable);
  if (f == "level") return Value::number(P.bodies[i].level);
  if (f == "mind") return mi >= 0 ? vm.text(mindName(P.minds[mi].state)) : Value();
  if (f == "foe") return fighterValue(vm, hero ? P.hero.lockTarget : mi >= 0 ? P.minds[mi].foe : -1);
  if (f == "home") return Value::vec(hero ? P.hero.home : mi >= 0 ? P.minds[mi].home : fi.position);
  if (f == "speed") return Value::number(hero ? P.hero.speedNow : mi >= 0 ? P.minds[mi].speedNow : 0.0f);
  if (hero) {
    if (f == "stamina") return Value::number(P.hero.stamina.value);
    if (f == "max_stamina") return Value::number(P.hero.stamina.max);
    if (f == "winded") return Value::boolean(P.hero.winded);
    if (f == "drawn") return Value::boolean(P.hero.drawn);
    if (f == "doing") return vm.text(heroDoing(P.hero.act));
    if (f == "special") return vm.text(P.hero.special);
    if (f == "specials") {
      List* l = vm.newList();
      for (const game::Special& sp : P.hero.specials) l->items.push_back(vm.text(sp.name));
      return Value::object(l);
    }
    if (f == "hands") return Value::number(P.hands);
    if (f == "blade") return Value::number(P.blade);
    if (f == "cadence") return Value::number(P.hero.spec.cadence);
    if (f == "skill") return P.hero.hasSkill ? swingValue(vm, P.hero.skill) : Value();
    if (f == "combo") {
      List* l = vm.newList();
      for (const game::Swing& sw : P.hero.combo) l->items.push_back(swingValue(vm, sw));
      return Value::object(l);
    }
  }
  found = false;
  return {};
}

bool setFighter(Vm& vm, Thing& t, const std::string& f, const Value& v) {
  Stage& s = stageOf(vm);
  Stage::Play& P = s.play;
  int i = fighterOf(vm, t);
  game::Fighter& fi = P.arena.fighter(i);
  const bool hero = P.hasHero && P.hero.fighter == i;
  const int mi = P.mindOf[i];
  auto num = [&] {
    if (!v.isNumber()) vm.fail("a fighter's " + f + " is a number");
    return f32(v.n);
  };
  if (f == "name") fi.name = vm.show(v);
  else if (f == "team") fi.team = static_cast<int>(num());
  else if (f == "health") {
    if (!fi.alive) vm.fail("it is down: revive(fighter) stands it up again");
    fi.health = std::clamp(num(), 0.0f, fi.maxHealth);
    if (fi.health <= 0) P.arena.hurt(i, 1e9f);  // set to nothing: it goes down, as from a blow
  } else if (f == "max_health") {
    fi.maxHealth = std::max(1.0f, num());
    fi.health = std::min(fi.health, fi.maxHealth), fi.shown = std::min(fi.shown, fi.maxHealth);
  } else if (f == "power") fi.power = num();
  else if (f == "crit") fi.crit = std::clamp(num(), 0.0f, 1.0f);
  else if (f == "crit_factor") fi.critFactor = num();
  else if (f == "block") fi.block = std::clamp(num(), 0.0f, 1.0f);
  else if (f == "position" || f == "at") {
    Vec3 to = asVec(vm, v, f);
    fi.position = to;
    fi.trail.clear();
    if (hero) P.hero.feet = P.heroWas = to, P.hero.vel = Vec3(0), P.hero.vy = 0;
    const Stage::Play::Body& b = P.bodies[i];
    if (b.kind == 'p') s.people[b.index].animator->position = to;
    else if (b.kind == 'b') s.beasts[b.index].body->position = to;
  } else if (f == "facing") {
    fi.facing = num();
    if (hero) P.hero.facing = fi.facing;
  } else if (f == "radius") fi.radius = num();
  else if (f == "height") fi.height = num();
  else if (f == "hittable") fi.hittable = v.truthy();
  else if (f == "level") P.bodies[i].level = num();
  else if (f == "home") {
    Vec3 to = asVec(vm, v, f);
    if (hero) P.hero.home = to;
    else if (mi >= 0) P.minds[mi].home = to;
    else vm.fail("only the hero and fighters with a mind have a home");
  } else if (f == "speed" && mi >= 0) P.minds[mi].spec.speed = num();
  else if (hero && f == "stamina") P.hero.stamina.value = std::clamp(num(), 0.0f, P.hero.stamina.max);
  else if (hero && f == "max_stamina") P.hero.stamina.max = std::max(1.0f, num()), P.hero.stamina.value = std::min(P.hero.stamina.value, P.hero.stamina.max);
  else if (hero && f == "combo") P.hero.combo = swingsFrom(vm, v, "the combo's swing"), P.hero.comboAt = -1;
  else if (hero && f == "skill") {
    P.hero.hasSkill = !v.isNothing();
    if (P.hero.hasSkill) P.hero.skill = swingFrom(vm, v, "the skill");
  } else if (hero && f == "hands") P.hands = std::clamp(static_cast<int>(num()), 1, 3);
  else if (hero && f == "blade") P.blade = std::clamp(num(), 0.2f, 3.0f);
  else if (hero && f == "cadence") P.hero.spec.cadence = std::max(0.0f, num());
  else if (hero && f == "drawn") P.hero.drawn = v.truthy();
  else return false;
  return true;
}

// ---- beasts' fields
Value getBeast(Vm& vm, Thing& t, const std::string& f, bool& found) {
  Stage::Beast& be = beastOf(vm, t);
  found = true;
  if (f == "position" || f == "at") return Value::vec(be.body->position);
  if (f == "facing") return Value::number(be.body->facing);
  if (f == "walk_to") return Value::vec(be.walkTo);
  if (f == "walking") return Value::boolean(be.walking);
  if (f == "speed") return Value::number(be.speed);
  if (f == "visible") return Value::boolean(be.visible);
  found = false;
  return {};
}
bool setBeast(Vm& vm, Thing& t, const std::string& f, const Value& v) {
  Stage& s = stageOf(vm);
  Stage::Beast& be = beastOf(vm, t);
  if (f == "position" || f == "at") {
    be.body->position = be.was = asVec(vm, v, f), be.walking = false;
    if (be.fighter >= 0) s.play.arena.fighter(be.fighter).position = be.body->position;
  } else if (f == "facing") be.body->facing = static_cast<float>(v.n);
  else if (f == "walk_to") be.walkTo = asVec(vm, v, f), be.walking = true;
  else if (f == "speed") be.speed = static_cast<float>(v.n);
  else if (f == "visible") {
    be.visible = v.truthy();
    for (int pi : be.parts) s.placed[pi].visible = be.visible, s.updateTransform(pi);
  } else return false;
  return true;
}

// ---- data tables
Value fromJson(Vm& vm, const Json& j) {
  switch (j.type()) {
    case Json::Type::kNull: return Value();
    case Json::Type::kBool: return Value::boolean(j.boolean());
    case Json::Type::kNumber: return Value::number(j.number());
    case Json::Type::kString: return vm.text(j.string());
    case Json::Type::kArray: {
      List* l = vm.newList();
      for (const Json& x : j.items()) l->items.push_back(fromJson(vm, x));
      return Value::object(l);
    }
    case Json::Type::kObject: {
      Table* t = vm.newTable();
      for (const auto& [k, x] : j.members()) t->set(k, fromJson(vm, x));
      return Value::object(t);
    }
  }
  return Value();
}

}  // namespace

void registerGame(Vm& vm) {
  Stage& stage = stageOf(vm);
  {
    Vm* vp = &vm;
    Stage* sp = &stage;
    // the fight's news, as events the script hears: `when "hit"`, `when "death"`, `when "stand"`, `when "special"` (its name)
    stage.gameEvent = [vp, sp](const char* event, const game::Hit* h, int fighter) {
      Vm& v = *vp;
      Table* t = v.newTable();
      if (h) {
        t->set("target", fighterValue(v, h->target));
        t->set("by", fighterValue(v, h->attacker));
        t->set("amount", Value::number(h->amount));
        t->set("crit", Value::boolean(h->crit));
        t->set("blocked", Value::boolean(h->blocked));
        t->set("killed", Value::boolean(h->killed));
        t->set("at", Value::vec(h->at));
      } else {
        t->set("fighter", fighterValue(v, fighter));
        if (fighter >= 0 && fighter < sp->play.arena.count()) t->set("by", fighterValue(v, sp->play.arena.fighter(fighter).lastAttacker));
        if (std::string(event) == "special") t->set("name", v.text(sp->play.hero.special));
      }
      v.emit(event, Value::object(t));
    };
  }

  vm.native("fighter", [](Args& a) {
    return fighterValue(a.vm, makeFighter(a, 2));
  }, "fighter(body, name, health, power, crit, team, level, mind: {notice, speed, chase_delay, leash, give_up, wander, pack, attacks: [swing...]}): "
     "makes a person, a beast, a shape or a model something that strikes and can be struck");

  vm.native("hero", [](Args& a) {
    Stage& s = stageOf(a.vm);
    Stage::Play& P = s.play;
    if (P.hasHero) a.vm.fail("this scene already has a hero", "a scene has one hero: the one the player steers");
    const Value* body = a.get(0, "body");
    Thing* t = body ? body->as<Thing>() : nullptr;
    if (!t || t->cls != &kPersonClass) a.vm.fail("a hero's body is a person", "let me = person(at: vec(0, 0, 0)), then hero(me, ...)");
    int i = makeFighter(a, 1);
    game::Fighter& f = P.arena.fighter(i);
    game::Hero& h = P.hero;
    h = game::Hero();
    P.hasHero = true;
    h.fighter = i;
    h.feet = P.heroWas = f.position;
    h.facing = f.facing;
    h.home = a.vec(-1, "home", f.position);
    game::HeroSpec& sp = h.spec;
    sp.walk = f32(a.num(-1, "walk", sp.walk));
    sp.run = f32(a.num(-1, "run", sp.run));
    sp.sprint = f32(a.num(-1, "sprint", sp.sprint));
    sp.jump = f32(a.num(-1, "jump", sp.jump));
    sp.respawnAfter = f32(a.num(-1, "respawn", sp.respawnAfter));
    sp.cadence = std::max(0.0f, f32(a.num(-1, "cadence", 0)));
    h.stamina.max = h.stamina.value = std::max(1.0f, f32(a.num(-1, "stamina", 100)));
    if (const Value* c = a.get(-1, "combo")) h.combo = swingsFrom(a.vm, *c, "the combo's swing");
    if (h.combo.empty()) h.combo.push_back(game::Swing());
    if (const Value* k = a.get(-1, "skill"); k && !k->isNothing()) h.skill = swingFrom(a.vm, *k, "the skill"), h.hasSkill = true;
    if (const Value* sp = a.get(-1, "specials")) h.specials = specialsFrom(a.vm, *sp);
    P.hands = std::clamp(static_cast<int>(a.num(-1, "hands", 1)), 1, 3);
    P.blade = std::clamp(f32(a.num(-1, "blade", 1.0)), 0.2f, 3.0f);
    P.camera.yaw = f.facing;
    return fighterValue(a.vm, i);
  }, "hero(person, combo: [swing...], skill: swing, specials: [{name, after: [stroke...], swing}], health, power, crit, stamina, hands, blade, "
     "cadence, home, walk, run, sprint, jump): the body the player steers from behind: it runs, rolls, blocks and swings its combo; "
     "with the sword in hand (the right mouse button) a drawn stroke swings the way it went, as hard as it was fast, and a run of "
     "strokes (a shape, or slashes in quick succession) makes a special");

  vm.native("beast", [](Args& a) {
    Stage& s = stageOf(a.vm);
    if (s.beasts.size() >= 256) a.vm.fail("this scene already has 256 beasts, the most allowed");
    anim::CreatureShape sh;
    sh.body = a.vec(-1, "body", sh.body);
    sh.legs = f32(a.num(-1, "legs", sh.legs));
    sh.legRadius = f32(a.num(-1, "leg_radius", sh.legRadius));
    sh.head = a.vec(-1, "head", sh.head);
    sh.neck = f32(a.num(-1, "neck", sh.neck));
    sh.headDrop = f32(a.num(-1, "head_drop", sh.headDrop));
    sh.tail = f32(a.num(-1, "tail", sh.tail));
    Stage::Beast be;
    be.body = std::make_unique<anim::Creature>(sh);
    be.body->position = be.was = be.walkTo = a.vec(0, "at", {});
    be.body->facing = f32(a.num(-1, "facing", 0));
    be.speed = f32(a.num(-1, "speed", 1.2));
    const int index = static_cast<int>(s.beasts.size());
    Stage* sp = &s;
    // feet on the land, kept the height above it the beast stands (the body
    // itself stays put in memory as the list of beasts grows)
    const anim::Creature* cp = be.body.get();
    be.body->ground = [sp, cp](float x, float z) {
      return groundAt(*sp, x, z) + (cp->position.y - groundAt(*sp, cp->position.x, cp->position.z));
    };
    be.body->update(1e-4f);
    const Value* hideV = a.get(-1, "hide");
    int hide = materialFrom(a.vm, hideV ? *hideV : a.vm.text("hair"));
    const Value* legV = a.get(-1, "legs_material");
    int legMat = legV ? materialFrom(a.vm, *legV) : hide;
    const Value* headV = a.get(-1, "head_material");
    int headMat = headV ? materialFrom(a.vm, *headV) : hide;
    auto addPart = [&](int mesh, int mat, Vec3 scale) {
      s.scene.add(mesh, mat);
      Stage::Placed pl;
      pl.instance = static_cast<int>(s.scene.instances.size() - 1);
      pl.useQuat = true;
      pl.scale = scale;
      s.placed.push_back(pl);
      be.parts.push_back(static_cast<int>(s.placed.size() - 1));
    };
    int ball = cachedMesh(s, "beast ball", [] { return shapes::sphere(0.5f, 24, 12); });
    addPart(ball, hide, sh.body);
    addPart(ball, headMat, sh.head);
    const anim::Creature& c = *be.body;
    for (int k = 0; k < anim::Creature::kLimbs; ++k) {
      float len = length(c.limbs[k].second - c.limbs[k].first);
      float radius = k == 0 ? std::min(sh.head.x, sh.head.y) * 0.32f
                     : k == 1 ? std::max(0.015f, sh.legRadius * 0.4f)
                     : (k % 2 == 0) ? sh.legRadius * 1.3f : sh.legRadius;
      if (k == 1 && sh.tail <= 0) radius = 0.001f, len = 0.001f;
      int mesh = cachedMesh(s, keyOf("beast limb", {radius, len}), [&] { return shapes::capsule(radius, len + radius * 2, 12, 4); });
      addPart(mesh, k >= 2 ? legMat : hide, Vec3(1));
      be.lengths.push_back(len);
    }
    s.beasts.push_back(std::move(be));
    s.updateBeasts(0);
    ++s.version;
    return Value::object(a.vm.newThing(&kBeastClass, index));
  }, "beast(at, facing, body: vec(width, height, length), legs, leg_radius, head: vec(w, h, l), neck, head_drop, tail, hide, head_material, "
     "legs_material, speed): a four-legged animal that walks, trots, and (as a fighter) winds up, charges and falls");

  vm.native("attach", [](Args& a) {
    Stage& s = stageOf(a.vm);
    const Value* what = a.get(0, "thing");
    Thing* th = what ? what->as<Thing>() : nullptr;
    if (!th || (th->cls != &kShapeClass && th->cls != &kGroupClass)) a.vm.fail("attach needs a shape or a model to attach", "attach(sword, to: hero, part: \"right hand\")");
    const Value* to = a.get(1, "to");
    Thing* body = to ? to->as<Thing>() : nullptr;
    if (!body) a.vm.fail("attach needs `to:` a person, a beast or a fighter");
    Stage::Rider r;
    std::string part = a.text(2, "part", "");
    // a fighter rides on its body
    if (body->cls == &kFighterClass) {
      const Stage::Play::Body& b = s.play.bodies[fighterOf(a.vm, *body)];
      if (b.kind == 'p') r.on = 'p', r.index = b.index;
      else if (b.kind == 'b') r.on = 'b', r.index = b.index;
      else a.vm.fail("that fighter's body is a thing: attach to the thing's model instead");
    } else if (body->cls == &kPersonClass) r.on = 'p', r.index = body->id;
    else if (body->cls == &kBeastClass) r.on = 'b', r.index = body->id;
    else if (body->cls == &kShapeClass) {
      for (size_t i = 0; i < s.skinned.size(); ++i)
        if (s.skinned[i].placed == body->id) r.on = 'k', r.index = static_cast<int>(i);
      if (r.on != 'k') a.vm.fail("attach rides on a person, a beast, a fighter or a thing with a skin, and this thing has no skin");
    } else a.vm.fail("attach rides on a person, a beast, a fighter or a thing with a skin, not a " + body->cls->name);
    if (r.on == 'k') {
      const anim::Skeleton& sk = s.skeletons[s.skinned[static_cast<size_t>(r.index)].skeleton];
      r.part = sk.find(part);
      if (r.part < 0) {
        std::vector<std::string> names;
        for (const anim::Bone& b : sk.bones) names.push_back(b.name);
        std::string c = closest(part, names);
        a.vm.fail("this thing's skeleton has no bone called \"" + part + "\"", c.empty() ? "" : "did you mean \"" + c + "\"?");
      }
    } else if (r.on == 'p') {
      Stage::Person& per = s.people[r.index];
      if (part.empty()) part = "chest";
      if (part == "right hand" || part == "left hand") {
        if (!per.moves) per.moves = std::make_unique<anim::Moves>();
        r.on = 'h', r.part = part == "right hand" ? 0 : 1;
      } else {
        r.part = per.skeleton->find(part);
        if (r.part < 0) a.vm.fail("a person has no part called \"" + part + "\"", "\"head\", \"chest\", \"pelvis\", \"right wrist\", \"left hip\", or \"right hand\" (the blade's grip)");
      }
    } else {
      if (part.empty() || part == "trunk" || part == "body") r.part = 0;
      else if (part == "head") r.part = 1;
      else a.vm.fail("a beast's parts are \"body\" and \"head\"");
    }
    // where it sits on the part: its own turn and shape as made (for a model,
    // its parts as they stand round its place), moved by `at` and turned by `turn`
    Transform off;
    off.position = a.vec(-1, "at", Vec3(0));
    Vec3 turn = a.vec(-1, "turn", Vec3(0));
    off.rotation = Quat::euler(turn.x, turn.y, turn.z);
    if (th->cls == &kShapeClass) {
      Stage::Placed& p = placedOf(a.vm, *th);
      Transform own;
      own.rotation = off.rotation * placedTurn(p);
      own.position = off.position;
      r.things.push_back({th->id, own});
    } else {
      Stage::Group& g = groupOf(a.vm, *th);
      std::vector<int> parts, lamps;
      groupParts(s, th->id, parts, &lamps);
      const Quat unturn = Quat::axisAngle({0, 1, 0}, g.turn).conjugate();  // the model's own frame, from the world's
      for (int pi : parts) {
        const Stage::Placed& p = s.placed[pi];
        Transform own;
        own.position = off.position + off.rotation.rotate(unturn.rotate(p.position - g.position));
        own.rotation = off.rotation * unturn * placedTurn(p);
        r.things.push_back({pi, own});
      }
      for (int li : lamps)
        if (li >= 0 && li < static_cast<int>(s.scene.lights.size()))
          r.lamps.push_back({li, off.position + off.rotation.rotate(unturn.rotate(s.scene.lights[li].position - g.position))});
    }
    s.riders.push_back(std::move(r));
    // it sits on its part at once (a hand's grip is only known once the body has moved)
    if (s.riders.back().on != 'h') s.updateRider(s.riders.back());
    return Value();
  }, "attach(thing, to: body, part, at, turn): a shape or a model rides on a body's part: a sword in \"right hand\", a lantern at the \"pelvis\", "
     "tusks on a beast's \"head\", a sword on a skinned model's bone by its name (made round the place it is attached at)");

  vm.native("strike", [](Args& a) {
    int i = fighterArg(a, 0, "fighter");
    const Value* sw = a.get(1, "swing");
    if (!sw) a.vm.fail("strike needs a swing", "strike(boss, {windup: 0.8 s, reach: 4 m, arc: 180 deg})");
    Vec3 dir(0);
    if (a.has(-1, "toward")) {
      Stage& s = stageOf(a.vm);
      Vec3 d = a.vec(-1, "toward", {}) - s.play.arena.fighter(i).position;
      d.y = 0;
      if (lengthSq(d) > 1e-6f) dir = normalize(d);
    }
    stageOf(a.vm).play.arena.strike(i, swingFrom(a.vm, *sw, "the swing"), dir);
    return Value();
  }, "strike(fighter, swing, toward): the fighter swings now (toward a place, or where it faces)");

  vm.native("hurt", [](Args& a) {
    int i = fighterArg(a, 0, "fighter");
    int by = a.has(-1, "by") ? fighterArg(a, -1, "by") : -1;
    game::Hit h = stageOf(a.vm).play.arena.hurt(i, f32(a.needNum(1, "amount")), by, a.flag(-1, "crit", false), f32(a.num(-1, "stagger", 0)));
    return Value::number(h.amount);
  }, "hurt(fighter, amount, by, crit, stagger): takes health away, as a blow does (a block softens it); gives what it took");

  vm.native("heal", [](Args& a) {
    int i = fighterArg(a, 0, "fighter");
    stageOf(a.vm).play.arena.heal(i, f32(a.needNum(1, "amount")));
    return Value();
  }, "heal(fighter, amount): gives health back (up to its most)");

  vm.native("revive", [](Args& a) {
    int i = fighterArg(a, 0, "fighter");
    Stage& s = stageOf(a.vm);
    Stage::Play& P = s.play;
    Vec3 at = a.vec(1, "at", P.mindOf[i] >= 0 ? P.minds[P.mindOf[i]].home : P.arena.fighter(i).position);
    P.arena.revive(i, at);
    P.bodies[i].downFor = 0;
    if (P.hasHero && P.hero.fighter == i) P.hero.feet = P.heroWas = at, P.hero.act = game::Hero::Act::kFree, P.hero.vel = Vec3(0);
    const Stage::Play::Body& b = P.bodies[i];
    if (b.kind == 'p') s.people[b.index].animator->position = at;
    else if (b.kind == 'b') s.beasts[b.index].body->position = s.beasts[b.index].was = at;
    return Value();
  }, "revive(fighter, at): stands a fighter up again with all its health (where it began, or at a place)");

  vm.native("data", [](Args& a) {
    std::string file = a.text(0, "file", "");
    if (file.empty()) a.vm.fail("data needs a file", "data(\"weapons.json\")");
    Stage& s = stageOf(a.vm);
    // the scene's folder, its data/ folder, then the project's data/ folder beside its places/
    std::string above = s.folder;
    while (!above.empty() && above.back() == '/') above.pop_back();
    above = directoryOf(above);
    // (then another project's data/: a project built on another's places reads its tables)
    std::vector<std::string> tries = {joinPath(s.folder, file), joinPath(joinPath(s.folder, "data"), file), joinPath(joinPath(above, "data"), file),
                                      findInProjects(s.folder, file, {"data"})};
    for (const std::string& path : tries) {
      std::string text;
      if (!readText(path, text)) continue;
      Json j;
      std::string err;
      if (!Json::parse(text, j, &err)) a.vm.fail("the data \"" + file + "\" can't be read: " + err);
      return fromJson(a.vm, j);
    }
    a.vm.fail("there's no data called \"" + file + "\"", "put the .json next to the scene, or in the project's data/ folder");
    return Value();
  }, "data(file): a .json table from the project's data/ folder, as lists and tables");
}

}  // namespace loop::script::words
