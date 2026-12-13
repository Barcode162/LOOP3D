// The game kit on the stage (scene_api.h): the fight's step (the controls,
// the minds, the swings and their hits), four-legged bodies, and things that
// ride on bodies. What the fight decides, the bodies then show.
#include <cmath>

#include "engine/anim/rig.h"
#include "engine/script/words_internal.h"

namespace loop::script {
namespace {
Vec3 flat(Vec3 v) { return Vec3(v.x, 0, v.z); }
}  // namespace

float Stage::floorAt(Vec3 feet) const {
  float floor = world.floorUnder(feet, config().physics.charStep, 50);
  if (terrains.empty()) return floor;
  float land = terrains.back().height(feet.x, feet.z);
  return std::isnan(floor) ? land : std::max(land, floor);  // never below the land
}

Vec3 Stage::moveBody(Vec3 feet, Vec3 move, float radius, float height) const {
  const float r = std::clamp(radius, 0.1f, 0.6f);
  const float half = std::max(0.05f, height * 0.5f - r);
  const float lift = half + r + 0.02f;  // a hair above the floor, so it doesn't snag
  Vec3 centre = feet + Vec3(0, lift, 0);
  world.moveCharacter(centre, move, r, half, config().physics.charStep);
  return Vec3(centre.x, centre.y - lift, centre.z);
}

// ---------------------------------------------------------------- the fight
void Stage::updatePlay(float dt) {
  Play& P = play;
  game::Arena& arena = P.arena;
  // numbers rise and fade; the view's shake dies away
  for (Play::Floater& f : P.floaters) f.age += dt;
  P.floaters.erase(std::remove_if(P.floaters.begin(), P.floaters.end(), [](const Play::Floater& f) { return f.age > 1.1f; }), P.floaters.end());
  P.shake = std::max(0.0f, P.shake - dt * 4);
  // sparks bloom and die in a sixth of a second (through the hit-stop too)
  for (size_t k = 0; k < P.sparks.size(); ++k) {
    float& age = P.sparkAge[k];
    if (age > 0.17f) continue;
    age += dt;
    Placed& p = placed[P.sparks[k]];
    float u = std::min(age / 0.17f, 1.0f);
    float size = u < 0.25f ? 0.08f + 0.3f * (u / 0.25f) : 0.38f * (1 - (u - 0.25f) / 0.75f);
    p.scale = Vec3(std::max(size, 0.0f));
    p.visible = age <= 0.17f;
    updateTransform(P.sparks[k]);
  }
  // a blow landing holds the fight still for a moment (the bodies hold too)
  if (P.hitStop > 0) {
    P.hitStop = std::max(0.0f, P.hitStop - dt);
    return;
  }
  const int n = arena.count();
  // bodies the fight doesn't move (a dummy, someone the script walks): their fighters follow them
  for (int i = 0; i < n; ++i) {
    game::Fighter& f = arena.fighter(i);
    const Play::Body& b = P.bodies[i];
    if ((P.hasHero && i == P.hero.fighter) || P.mindOf[i] >= 0) continue;
    if (b.kind == 'p') f.position = people[b.index].animator->position, f.facing = people[b.index].animator->facing;
    else if (b.kind == 'b') f.position = beasts[b.index].body->position, f.facing = beasts[b.index].body->facing;
  }
  // the hero: the controls, then the world
  if (P.hasHero) {
    P.heroWas = P.hero.feet;
    const game::Mover heroMove = [this](Vec3 feet, Vec3 move, float radius) {
      Vec3 to = moveBody(feet, move, radius, 1.6f);
      return Vec3(to.x, feet.y, to.z);  // up and down are the hero's own (a jump, a fall)
    };
    P.hero.step(dt, P.input, arena, heroMove, [this](Vec3 p) { return floorAt(p); });
    P.input.attackPressed = P.input.roll = P.input.jump = P.input.skill = P.input.lock = P.input.stroked = false;  // presses are taken
    if (P.hero.specialsMade != P.specialsHeard) {
      P.specialsHeard = P.hero.specialsMade;
      if (gameEvent) gameEvent("special", nullptr, P.hero.fighter);
    }
  }
  // the minds: notice, chase, strike, go home
  const game::Mover mindMove = [this](Vec3 feet, Vec3 move, float radius) {
    Vec3 to = moveBody(feet, move, radius, 1.0f);
    float floor = floorAt(Vec3(to.x, std::max(to.y, feet.y), to.z));
    to.y = std::isnan(floor) ? feet.y : floor;
    return to;
  };
  game::updateMinds(P.minds, arena, mindMove, dt);
  // bodies don't stand in each other: the ones the fight moves are eased apart
  // (a rolling hero slips through)
  for (int i = 0; i < n; ++i)
    for (int j = i + 1; j < n; ++j) {
      game::Fighter &a = arena.fighter(i), &b = arena.fighter(j);
      if (!a.alive || !b.alive || !a.hittable || !b.hittable) continue;
      const bool heroA = P.hasHero && i == P.hero.fighter, heroB = P.hasHero && j == P.hero.fighter;
      const bool movesA = heroA || P.mindOf[i] >= 0, movesB = heroB || P.mindOf[j] >= 0;
      if (!movesA && !movesB) continue;
      if ((heroA && a.invulnerable > 0) || (heroB && b.invulnerable > 0)) continue;
      Vec3 d = flat(b.position - a.position);
      float dist = length(d), want = a.radius + b.radius;
      if (dist >= want || std::abs(a.position.y - b.position.y) > 1.5f) continue;
      Vec3 dir = dist > 1e-4f ? d / dist : Vec3(1, 0, 0);
      float gap = want - dist;
      // the hero gives way less than a beast does; a still thing gives none
      float shareA = !movesA ? 0.0f : !movesB ? 1.0f : heroA ? 0.3f : heroB ? 0.7f : 0.5f;
      if (shareA > 0) a.position = mindMove(a.position, dir * (-gap * shareA), a.radius);
      if (shareA < 1) b.position = mindMove(b.position, dir * (gap * (1 - shareA)), b.radius);
      if (heroA) P.hero.feet = Vec3(a.position.x, P.hero.feet.y, a.position.z), a.position.y = P.hero.feet.y;
      if (heroB) P.hero.feet = Vec3(b.position.x, P.hero.feet.y, b.position.z), b.position.y = P.hero.feet.y;
    }
  // the swings: windows open, blows land
  arena.update(dt, P.rng);
  const int hero = P.hasHero ? P.hero.fighter : -1;
  for (const game::Hit& h : arena.hits) {
    if (h.target < 0 || h.target >= n) continue;
    game::Fighter& t = arena.fighter(h.target);
    Play::Floater fl;
    uint32_t r = P.rng.next();
    fl.at = h.at + Vec3((toUnit(r) - 0.5f) * 0.5f, 0, (toUnit(r * 2654435761u) - 0.5f) * 0.5f);
    fl.amount = h.amount, fl.crit = h.crit, fl.blocked = h.blocked, fl.mine = h.target == hero;
    P.floaters.push_back(fl);
    if (P.floaters.size() > 24) P.floaters.erase(P.floaters.begin());
    // the hero's blows (and blows on the hero) land with weight
    if (hero >= 0 && (h.attacker == hero || h.target == hero) && h.amount > 0) {
      P.hitStop = std::max(P.hitStop, h.crit ? P.hitStopCrit : P.hitStopTime);
      if (h.crit) P.shake = std::max(P.shake, 1.0f);
      else if (h.target == hero && !h.blocked) P.shake = std::max(P.shake, 0.6f);
    }
    // a spark where it landed: on the target's skin, toward the blow
    if (!P.sparks.empty() && h.amount > 0) {
      Vec3 from = h.attacker >= 0 ? arena.fighter(h.attacker).position : t.position + t.forward();
      Vec3 toward = flat(from - t.position);
      toward = lengthSq(toward) > 1e-6f ? normalize(toward) : t.forward();
      int k = P.nextSpark++ % static_cast<int>(P.sparks.size());
      Placed& p = placed[P.sparks[k]];
      p.position = t.position + Vec3(0, t.height * 0.55f, 0) + toward * (t.radius * 0.9f);
      p.scale = Vec3(h.crit ? 0.14f : 0.08f);
      p.visible = true;
      P.sparkAge[k] = 0;
      updateTransform(P.sparks[k]);
    }
    Play::Body& b = P.bodies[h.target];
    b.flinch = h.blocked ? 0.4f : 1.0f;
    if (b.kind == 't' || b.kind == 'g') {
      // a thing rocks back from the blow
      Vec3 from = h.attacker >= 0 ? arena.fighter(h.attacker).position : t.position - t.forward();
      Vec3 away = flat(t.position - from);
      away = lengthSq(away) > 1e-6f ? normalize(away) : Vec3(0, 0, -1);
      b.rock.velocity += cross(Vec3(0, 1, 0), away) * (h.crit ? 3.2f : 2.0f);
    }
    if (gameEvent) gameEvent("hit", &h, h.target);
  }
  arena.hits.clear();
  for (int d : arena.deaths) {
    if (d >= 0 && d < n) P.bodies[d].downFor = 0;
    if (gameEvent) gameEvent("death", nullptr, d);
  }
  arena.deaths.clear();
  if (P.hasHero && P.hero.stoodUp && gameEvent) gameEvent("stand", nullptr, P.hero.fighter);

  // ---- the bodies follow their fighters
  for (int i = 0; i < n; ++i) {
    game::Fighter& f = arena.fighter(i);
    Play::Body& b = P.bodies[i];
    b.flinch = std::max(0.0f, b.flinch - dt * 4);
    if (!f.alive) b.downFor += dt;
    const bool driven = (P.hasHero && i == P.hero.fighter) || P.mindOf[i] >= 0;
    const game::Strike* s = arena.striking(i);
    if (b.kind == 'p') {
      Person& per = people[b.index];
      anim::Animator& a = *per.animator;
      if (driven) {
        a.moveItself = false, a.faceVelocity = false;
        Vec3 was = a.position;
        a.position = f.position;
        a.facing = f.facing;
        a.velocity = flat(f.position - was) / std::max(dt, 1e-4f);
        float ground = a.ground ? a.ground(f.position.x, f.position.z) : 0;
        a.lift = std::max(0.0f, f.position.y - ground);
      }
      anim::Act& act = per.act;
      act.block = f.blocking;
      act.flinch = b.flinch;
      act.hands = i == hero ? P.hands : 1;
      act.blade = i == hero ? P.blade : 1.0f;
      act.drawn = i == hero ? P.hero.drawn : true;
      act.free = i == hero && P.hero.freeArm && !(s && s->t < s->swing.length());  // a swing it plays wins over the steered hand
      if (act.free) act.aimYaw = P.hero.aim.x, act.aimPitch = P.hero.aim.y;
      if (!f.alive) act.kind = anim::Act::kDown, act.t = b.downFor;
      else if (i == hero && P.hero.act == game::Hero::Act::kRoll)
        act.kind = anim::Act::kRoll, act.t = P.hero.actT, act.rollTime = P.hero.spec.rollTime, act.rollDir = P.hero.rollDir;
      else if (s && s->t < s->swing.length()) {
        act.kind = anim::Act::kSwing, act.t = s->t;
        act.windup = s->swing.windup, act.active = s->swing.active, act.recovery = s->swing.recovery;
        act.from = s->swing.from, act.to = s->swing.to, act.tilt = s->swing.tilt;
        act.thrust = s->swing.thrust, act.all = s->swing.all, act.strikes = s->swing.strikes;
        act.fromHand = s->swing.fromHand, act.holding = i == hero && P.hero.freeArm;
      } else act.kind = anim::Act::kNone;
    } else if (b.kind == 'b') {
      Beast& be = beasts[b.index];
      anim::Creature& c = *be.body;
      if (driven) {
        c.position = f.position, c.facing = f.facing;
        int mi = P.mindOf[i];
        c.speed = mi >= 0 ? P.minds[mi].speedNow : length(flat(f.position - be.was)) / std::max(dt, 1e-4f);
      }
      c.flinch = std::max(c.flinch, b.flinch);
      anim::Creature::Act want = anim::Creature::Act::kNone;
      if (!f.alive) want = anim::Creature::Act::kDown;
      else if (s && s->t < s->swing.length()) {
        int ph = arena.phase(i);
        want = ph == 0 ? anim::Creature::Act::kWindup : ph == 1 ? anim::Creature::Act::kStrike : anim::Creature::Act::kRecover;
      }
      if (want != c.act) c.act = want, c.actT = 0;
    } else if (b.kind == 't' || b.kind == 'g') {
      // a thing rocks about its foot and settles (a sprung, damped sway)
      Vec3& ang = b.rock.value;
      Vec3& vel = b.rock.velocity;
      if (lengthSq(ang) + lengthSq(vel) < 1e-8f) continue;
      vel += (ang * -140.0f - vel * 7.0f) * dt;
      ang += vel * dt;
      float a = length(ang);
      Quat q = a > 1e-6f ? Quat::axisAngle(ang / a, std::min(a, 0.6f)) : Quat();
      if (lengthSq(ang) + lengthSq(vel) < 1e-8f) ang = vel = Vec3(0), q = Quat();
      auto rockPart = [&](int pi, Vec3 restAt, Quat restTurn) {
        Placed& p = placed[pi];
        p.position = f.position + q.rotate(restAt - f.position);
        p.quat = q * restTurn;
        p.useQuat = true;
        updateTransform(pi);
      };
      if (b.kind == 't') rockPart(b.index, b.restAt, b.restTurn);
      else
        for (const auto& [pi, rest] : b.restParts) rockPart(pi, rest.position, rest.rotation);
    }
  }
}

// ---------------------------------------------------------------- beasts
void Stage::updateBeasts(float dt) {
  for (Beast& be : beasts) {
    anim::Creature& c = *be.body;
    bool fought = be.fighter >= 0 && be.fighter < play.arena.count();
    bool held = fought && play.hitStop > 0;
    float bdt = held ? 0.0f : dt;
    if (be.walking && !(fought && play.mindOf[be.fighter] >= 0)) {
      Vec3 d = flat(be.walkTo - c.position);
      float dist = length(d);
      if (dist <= 0.05f) be.walking = false, c.speed = 0;
      else {
        float sp = be.speed * std::max(0.15f, smoothstep(0.0f, 1.5f, dist));
        float want = std::atan2(d.x, -d.z);
        c.facing += std::remainder(want - c.facing, kTwoPi) * (1 - std::exp(-6 * bdt));
        Vec3 step = Vec3(std::sin(c.facing), 0, -std::cos(c.facing)) * std::min(sp * bdt, dist);
        c.position = moveBody(c.position, step, c.shape.body.x * 0.5f, c.shape.legs + c.shape.body.y);
        float floor = floorAt(c.position);
        if (!std::isnan(floor)) c.position.y = floor;
        c.speed = sp;
      }
    } else if (!fought) {
      c.speed = 0;
    }
    be.was = c.position;
    c.update(bdt);
    if (!be.visible) continue;
    // lay the body's shapes on its parts
    auto lay = [&](int pi, Vec3 at, Quat q) {
      Placed& p = placed[pi];
      p.position = at, p.quat = q, p.useQuat = true;
      updateTransform(pi);
    };
    lay(be.parts[0], c.trunk.position, c.trunk.rotation);
    lay(be.parts[1], c.head.position, c.head.rotation);
    for (int k = 0; k < anim::Creature::kLimbs && 2 + k < static_cast<int>(be.parts.size()); ++k) {
      auto [from, to] = c.limbs[k];
      Vec3 d = to - from;
      float len = length(d);
      Placed& p = placed[be.parts[2 + k]];
      p.position = (from + to) * 0.5f;
      p.quat = len > 1e-5f ? Quat::fromTo({0, 1, 0}, d / len) : Quat();
      p.useQuat = true;
      // made at its length; stretched a little where it spans more or less
      float made = k < static_cast<int>(be.lengths.size()) ? be.lengths[k] : len;
      p.scale = Vec3(1, made > 1e-4f ? std::clamp(len / made, 0.5f, 2.0f) : 1.0f, 1);
      updateTransform(be.parts[2 + k]);
    }
  }
}

// ---------------------------------------------------------------- riders
bool Stage::partFrame(char on, int index, int part, Transform& out) const {
  if (on == 'p' || on == 'h') {
    if (index < 0 || index >= static_cast<int>(people.size())) return false;
    const Person& per = people[index];
    if (!per.visible) return false;
    if (on == 'h') {
      if (!per.moves || part < 0 || part > 1) return false;
      out = per.moves->weapon[part];
      return true;
    }
    if (part < 0 || part >= static_cast<int>(per.joints.size())) return false;
    out = per.joints[part];
    return true;
  }
  if (on == 'b') {
    if (index < 0 || index >= static_cast<int>(beasts.size()) || !beasts[index].visible) return false;
    out = part == 1 ? beasts[index].body->head : beasts[index].body->trunk;
    return true;
  }
  if (on == 'k') {  // a bone of a thing with a skin (a skinned model), where the thing stands now
    if (index < 0 || index >= static_cast<int>(skinned.size())) return false;
    const Skinned& k = skinned[static_cast<size_t>(index)];
    const Placed& p = placed[static_cast<size_t>(k.placed)];
    auto sk = skeletons.find(k.skeleton);
    if (!p.visible || sk == skeletons.end() || part < 0 || part >= static_cast<int>(sk->second.bones.size())) return false;
    const std::vector<Transform> w = k.pose.world(sk->second, k.root);
    out = anim::transformOf(scene.instances[static_cast<size_t>(p.instance)].transform * k.meshToWorld.inverse() * w[static_cast<size_t>(part)].matrix());
    out.scale = Vec3(1);
    return true;
  }
  return false;
}

void Stage::updateRiders() {
  for (Rider& r : riders) updateRider(r);
}

void Stage::updateRider(Rider& r) {
  Transform at;
  bool shown = partFrame(r.on, r.index, r.part, at);
  for (auto& [pi, off] : r.things) {
    Placed& p = placed[pi];
    if (!shown) {
      if (p.visible) p.visible = false, updateTransform(pi);
      continue;
    }
    p.visible = true;
    p.position = at.position + at.rotation.rotate(off.position);
    p.quat = at.rotation * off.rotation;
    p.useQuat = true;
    updateTransform(pi);
  }
  for (auto& [li, off] : r.lamps) {
    if (li < 0 || li >= static_cast<int>(scene.lights.size()) || !shown) continue;
    scene.lights[li].position = at.position + at.rotation.rotate(off);
    ++lightsVersion;
  }
}

}  // namespace loop::script
