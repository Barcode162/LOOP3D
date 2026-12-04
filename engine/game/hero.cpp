// The role-playing kit's hero and its camera (hero.h).
#include "engine/game/hero.h"

#include <algorithm>
#include <cmath>

namespace loop::game {
namespace {

float yawOf(Vec3 d) { return std::atan2(d.x, -d.z); }
Vec3 flat(Vec3 v) { return {v.x, 0, v.z}; }
float ease(float facing, float want, float rate, float dt) {
  float d = std::remainder(want - facing, kTwoPi);
  return facing + d * (1 - std::exp(-rate * dt));
}

}  // namespace

Hero::Hero() {
  stamina.value = stamina.max = 100;
  stamina.regen = 0.12f;
  stamina.delay = 0.8f;
}

Vec3 Hero::aimAt(const Arena& arena, Vec3 want, int* target) const {
  if (target) *target = -1;
  if (lockTarget >= 0 && lockTarget < arena.count() && arena.fighter(lockTarget).alive) {
    Vec3 d = flat(arena.fighter(lockTarget).position - feet);
    if (lengthSq(d) > 1e-6f) {
      if (target) *target = lockTarget;
      return normalize(d);
    }
  }
  // a gentle hand: the nearest foe within reach and in front of where you're turned
  const Fighter& me = arena.fighter(fighter);
  float reach = combo.empty() ? 2.2f : combo[0].reach;
  int best = -1;
  float bestScore = -1e9f;
  for (int i = 0; i < arena.count(); ++i) {
    const Fighter& t = arena.fighter(i);
    if (i == fighter || !t.alive || !t.hittable || t.team == me.team) continue;
    Vec3 d = flat(t.position - feet);
    float dist = length(d);
    if (dist - t.radius > reach + 1.5f || dist < 1e-3f) continue;
    float c = dot(d / dist, want);
    if (c < std::cos(radians(70))) continue;
    float score = c - dist * 0.15f;
    if (score > bestScore) bestScore = score, best = i;
  }
  if (best < 0) return want;
  if (target) *target = best;
  return normalize(flat(arena.fighter(best).position - feet));
}

void Hero::startSwing(Arena& arena, const HeroInput& in, int index) {
  comboAt = index;
  beginSwing(arena, in, combo[static_cast<size_t>(index)]);
}

Swing Hero::strokeSwing(const Gesture& g) const {
  const Swing base = combo.empty() ? Swing() : combo[0];
  Swing s = base;
  s.strikes = 1, s.all = false, s.thrust = false, s.lunge = 0, s.stagger = 0, s.push = 0;
  s.windup = 0.07f;  // the stroke was its wind-up
  if (g.kind == Gesture::Kind::kTap) {
    s.thrust = true, s.width = 0.35f, s.reach = base.reach + 0.2f, s.factor = base.factor * 1.1f;
    s.active = 0.1f, s.recovery = 0.25f;
    return s;
  }
  // a shape with no special of its own: the slash its turn suggests
  int way = g.dir;
  if (g.kind == Gesture::Kind::kCircleLeft) way = 4;
  else if (g.kind == Gesture::Kind::kCircleRight) way = 0;
  else if (g.kind == Gesture::Kind::kSquare) way = 6;
  else if (g.kind == Gesture::Kind::kU) way = 2;
  // across the body the way it went: the swing's plane turned to the stroke (0 a flat cut to the right,
  // 90 up, 180 to the left, -90 down from overhead), the blade from that way's far side to its near side
  float tilt = static_cast<float>(((way % 8) + 8) % 8) * 45;
  if (tilt > 180) tilt -= 360;
  s.tilt = tilt, s.from = -70, s.to = 60, s.fromHand = true;  // from the hand where it is (anim::Act::fromHand)
  s.arc = 40 + 80 * std::abs(std::cos(radians(tilt)));  // a chop is narrow, a flat cut sweeps wide
  s.factor = base.factor * g.power;
  s.active = 0.11f, s.recovery = 0.2f + 0.12f * g.power;
  if (g.power > 1.4f) s.stagger = 0.4f * (g.power - 1);  // a full-blooded blow staggers...
  if (g.power > 1.2f) s.push = 0.5f * (g.power - 1);     // ...and knocks back
  return s;
}

void Hero::playStroke(Arena& arena, const HeroInput& in, const Gesture& g) {
  // the strokes so far: a run is broken by a pause longer than `succession`
  if (!strokes.empty() && strokes.back().second > spec.succession) strokes.clear();
  strokes.push_back({g.name(), 0.0f});
  if (strokes.size() > 8) strokes.erase(strokes.begin());
  // the longest special this stroke finishes
  const Special* best = nullptr;
  for (const Special& sp : specials) {
    const size_t n = sp.after.size();
    if (n == 0 || n > strokes.size() || (best && n <= best->after.size())) continue;
    bool match = true;
    for (size_t k = 0; k < n && match; ++k) {
      const size_t at = strokes.size() - n + k;
      match = strokes[at].first == sp.after[k] && (k == 0 || strokes[at - 1].second - strokes[at].second <= spec.succession);
    }
    if (match) best = &sp;
  }
  float power = g.power;
  const float cost = spec.strokeCost * power * (best ? 2 : 1);
  if (winded || stamina.value < cost) power = std::min(power, 0.6f), best = nullptr;  // tired: a weak swing, no special
  stamina.drain(cost);
  if (stamina.value <= 0) winded = true;
  Swing sw;
  if (best) {
    sw = best->swing;
    sw.factor *= std::max(1.0f, power);
    special = best->name, ++specialsMade;
    strokes.clear();
  } else {
    Gesture weak = g;
    weak.power = power;
    sw = strokeSwing(weak);
  }
  comboAt = -1;  // a stroke starts the combo afresh
  beginSwing(arena, in, sw);
}

void Hero::beginSwing(Arena& arena, const HeroInput& in, Swing sw) {
  Fighter& f = arena.fighter(fighter);
  Vec3 camFwd{std::sin(in.yaw), 0, -std::cos(in.yaw)}, camRight{std::cos(in.yaw), 0, std::sin(in.yaw)};
  Vec3 moveDir = camFwd * in.move.y + camRight * in.move.x;
  Vec3 want = length(moveDir) > 0.3f && !drawn ? normalize(moveDir) : drawn ? camFwd : f.forward();
  int target = -1;
  Vec3 dir = aimAt(arena, want, &target);
  facing = yawOf(dir);
  f.facing = facing;
  // a foe just out of reach: the swing carries the hero in to meet it (over its window), stopping short of its skin
  if (target >= 0) {
    const Fighter& t = arena.fighter(target);
    float gap = length(flat(t.position - feet)) - t.radius - std::max(0.3f, sw.reach - 0.5f);
    if (gap > sw.lunge) sw.lunge = std::min(gap, spec.stepIn);
  }
  arena.strike(fighter, sw);  // it commits when its window opens
  act = Act::kSwing, actT = 0;
  sinceSwing = 0, sinceCombat = 0;
  queued = false;
  drawn = true;
}

void Hero::step(float dt, const HeroInput& in, Arena& arena, const Mover& move, const std::function<float(Vec3)>& ground) {
  if (fighter < 0 || fighter >= arena.count()) return;
  Fighter& f = arena.fighter(fighter);
  stoodUp = false;
  actT += dt;
  sinceSwing += dt, sinceCombat += dt;
  if (act == Act::kFree) sinceDone += dt;
  skillWait = std::max(0.0f, skillWait - dt);
  blockLock = std::max(0.0f, blockLock - dt);
  stamina.update(dt);
  if (winded && stamina.share() >= spec.windedUntil) winded = false;
  if (f.lastHurt > arena.time() - dt * 1.5f) sinceCombat = 0;

  Vec3 camFwd{std::sin(in.yaw), 0, -std::cos(in.yaw)}, camRight{std::cos(in.yaw), 0, std::sin(in.yaw)};
  Vec3 moveDir = camFwd * in.move.y + camRight * in.move.x;
  float stick = std::min(1.0f, length(in.move));
  if (length(moveDir) > 1) moveDir = normalize(moveDir);

  // ---- down: lie still, then stand again where it began
  if (!f.alive) {
    if (act != Act::kDown) act = Act::kDown, actT = 0, f.blocking = false, lockTarget = -1, queued = false;
    freeArm = false, pendingAge_ = -1;
    vel = Vec3(0), speedNow = 0;
    if (spec.respawnAfter > 0 && actT >= spec.respawnAfter) {
      arena.revive(fighter, home);
      feet = home, vy = 0, grounded = true;
      stamina.value = stamina.max, winded = false;
      act = Act::kFree, actT = 0, comboAt = -1, drawn = false;
      f.facing = facing;
      stoodUp = true;
    }
    return;
  }

  // ---- lock on: the foe nearest where the camera looks, or let go
  if (lockTarget >= 0 && (lockTarget >= arena.count() || !arena.fighter(lockTarget).alive || length(flat(arena.fighter(lockTarget).position - feet)) > 25))
    lockTarget = -1;
  if (in.lock) {
    if (lockTarget >= 0) lockTarget = -1;
    else {
      float best = -1e9f;
      for (int i = 0; i < arena.count(); ++i) {
        const Fighter& t = arena.fighter(i);
        if (i == fighter || !t.alive || !t.hittable || t.team == f.team) continue;
        Vec3 d = flat(t.position - feet);
        float dist = length(d);
        if (dist > 20 || dist < 1e-3f) continue;
        float c = dot(d / dist, camFwd);
        if (c < 0.3f) continue;
        float score = c * 2 - dist * 0.05f;
        if (score > best) best = score, lockTarget = i;
      }
      if (lockTarget >= 0) drawn = true;
    }
  }

  // ---- roll: through attacks, untouchable at first; it ends a swing's recovery
  int phase = arena.phase(fighter);
  bool canRoll = grounded && !winded && act != Act::kRoll && (act == Act::kFree || ((act == Act::kSwing || act == Act::kSkill) && phase == 2));
  if (in.roll && canRoll && stamina.spend(spec.rollCost)) {
    arena.cancel(fighter);
    act = Act::kRoll, actT = 0;
    rollDir = length(moveDir) > 0.2f ? normalize(moveDir) : f.forward();
    facing = yawOf(rollDir);
    f.invulnerable = spec.rollGuard;
    f.blocking = false;
    queued = false;
    if (stamina.value <= 0) winded = true;
  }
  if (act == Act::kRoll && actT >= spec.rollTime) act = Act::kFree, actT = 0;

  // ---- the free sword: the player steers the sword hand (a swing in progress gives way to it)
  const bool wantArm = in.arm && act != Act::kRoll && act != Act::kSkill && f.stagger <= 0;
  if (wantArm && !freeArm && act == Act::kSwing) arena.cancel(fighter), act = Act::kFree, actT = 0;
  freeArm = wantArm;
  if (freeArm) {
    aim = in.aim;
    drawn = true, queued = false, sinceCombat = 0;
    f.blocking = false;
  }

  // ---- block: held; raising it costs a little; lowering it rests it a moment
  bool wantBlock = in.block && act != Act::kRoll && !winded && grounded && !freeArm;
  if (wantBlock && !f.blocking && blockLock <= 0 && stamina.spend(spec.blockCost)) {
    f.blocking = true, drawn = true, sinceCombat = 0;
    if (act == Act::kSwing) arena.cancel(fighter), act = Act::kFree;
    queued = false;
  }
  if (f.blocking && (!in.block || act == Act::kRoll || winded)) f.blocking = false, blockLock = spec.blockCooldown;

  // ---- the combo: a press waits for the recovery (or comes just before it)
  if ((in.attackPressed || in.attack) && !freeArm) {
    const Strike* s = arena.striking(fighter);
    float toRecovery = s ? s->swing.windup + s->swing.active - s->t : 0;
    if (act != Act::kSwing || !s || toRecovery <= spec.buffer) queued = true;
  }
  if ((act == Act::kSwing || act == Act::kSkill) && phase < 0) act = Act::kFree, actT = 0, sinceDone = 0;
  // the next hit when this one's recovery is over (and the weapon's pace allows)
  if (!combo.empty() && queued && act == Act::kFree && !f.blocking && !freeArm && f.stagger <= 0 && sinceSwing >= spec.cadence) {
    int next = (comboAt < 0 || sinceDone > spec.comboReset) ? 0 : (comboAt + 1) % static_cast<int>(combo.size());
    startSwing(arena, in, next);
    phase = arena.phase(fighter);
  }
  // a press is kept until it can swing (the weapon's pace, a stagger); a raised guard drops it
  if (f.blocking) queued = false;

  // ---- strokes: a stroke drawn plays its swing (or a special) as soon as the body is free to
  for (auto& st : strokes) st.second += dt;
  if (in.stroked) pending_ = in.stroke, pendingAge_ = 0, queued = false;
  if (pendingAge_ >= 0) {
    pendingAge_ += dt;
    if (pendingAge_ > 0.5f) pendingAge_ = -1;  // the body was busy too long: let it go
    else if ((act == Act::kFree || (act == Act::kSwing && arena.phase(fighter) == 2)) && !f.blocking && f.stagger <= 0) {
      pendingAge_ = -1;
      playStroke(arena, in, pending_);
      phase = arena.phase(fighter);
    }
  }

  // ---- the class skill
  if (in.skill && hasSkill && !winded && skillWait <= 0 && !f.blocking && !freeArm && f.stagger <= 0 &&
      (act == Act::kFree || (act == Act::kSwing && phase == 2)) && stamina.spend(spec.skillCost)) {
    Vec3 dir = aimAt(arena, drawn ? camFwd : f.forward());
    facing = yawOf(dir), f.facing = facing;
    arena.strike(fighter, skill, dir);
    act = Act::kSkill, actT = 0;
    skillWait = spec.skillCooldown;
    sinceSwing = 0, sinceCombat = 0, drawn = true, queued = false;
    if (stamina.value <= 0) winded = true;
  }

  // ---- moving
  bool swinging = act == Act::kSwing || act == Act::kSkill;
  Vec3 want(0);
  if (act == Act::kRoll) {
    // fast at first, slowing as it comes up
    float k = std::clamp(actT / spec.rollTime, 0.0f, 1.0f);
    want = rollDir * (spec.rollDistance / spec.rollTime * 1.45f * (1 - k * 0.9f));
    vel = want;
  } else if (f.stagger <= 0) {
    // a little push creeps up to a walk, more runs (keys push all the way)
    float speed = stick < 0.25f ? spec.walk * stick / 0.25f : stick < 0.6f ? spec.walk + (spec.run - spec.walk) * (stick - 0.25f) / 0.35f : spec.run;
    bool sprinting = (in.sprint || stick > 0.97f) && stick > 0.5f && !winded && !swinging && !f.blocking && !freeArm && grounded;
    if (sprinting) {
      speed = spec.sprint;
      stamina.drain(spec.sprintCost * dt);
      if (stamina.value <= 0) winded = true;
    }
    if (swinging) speed *= spec.swingMove;
    if (f.blocking) speed *= spec.blockMove;
    if (freeArm) speed *= spec.armMove;
    want = length(moveDir) > 0.05f ? normalize(moveDir) * speed : Vec3(0);
    float k = 1 - std::exp(-spec.accel * dt);
    vel += (want - vel) * k;
  } else {
    vel *= std::exp(-10 * dt);
  }
  Vec3 step = vel * dt + arena.lunge(fighter, dt);
  Vec3 before = feet;
  if (lengthSq(step) > 1e-12f) feet = move(feet, Vec3(step.x, 0, step.z), f.radius);
  speedNow = length(flat(feet - before)) / std::max(dt, 1e-4f);

  // ---- up and down: a jump, falling, standing on what's under the feet
  if (in.jump && grounded && act == Act::kFree && !f.blocking) vy = std::sqrt(2 * spec.gravity * spec.jump), grounded = false;
  vy -= spec.gravity * dt;
  feet.y += vy * dt;
  float g = ground(feet + Vec3(0, 0.45f, 0));
  if (!std::isnan(g)) {
    if (feet.y <= g) feet.y = g, vy = 0, grounded = true;
    else if (grounded && vy <= 0 && feet.y - g < 0.4f) feet.y = g, vy = 0;  // down a slope or a step: stay on it
    else grounded = false;
  }

  // ---- which way it faces
  bool moving = length(want) > 0.3f;
  if (sinceCombat > 6 && lockTarget < 0 && !f.blocking && !swinging) drawn = false;
  if (act == Act::kRoll) facing = yawOf(rollDir);
  else if (lockTarget >= 0 && (!swinging || arena.phase(fighter) == 0)) {
    Vec3 d = flat(arena.fighter(lockTarget).position - feet);
    if (lengthSq(d) > 1e-4f) facing = ease(facing, yawOf(d), 14, dt);
  } else if (swinging) {
    // held through a swing (it turned at the start)
  } else if (drawn) facing = ease(facing, in.yaw, 14, dt);  // shift-lock: where the camera looks
  else if (moving) facing = ease(facing, yawOf(want), 10, dt);
  f.position = feet;
  f.facing = facing;
}

void FollowCamera::place(Vec3 feet, float dt, const std::function<float(Vec3, Vec3)>& clear) {
  pitch = std::clamp(pitch, minPitch, maxPitch);
  Vec3 dir{std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
  Vec3 right{std::cos(yaw), 0, std::sin(yaw)};
  // looking up from low, the camera comes closer (it would go into the ground)
  float want = distance * (pitch > 0.1f ? 1 - std::min(0.45f, (pitch - 0.1f) * 0.8f) : 1.0f);
  Vec3 pivot = feet + Vec3(0, height, 0) + right * shoulder;
  Vec3 head = feet + Vec3(0, height, 0);
  // a wall between the hero and where the camera wants to be: come in front of it
  float free = clear ? std::min(clear(head, pivot), shoulder) : shoulder;
  pivot = head + right * std::max(0.0f, free - 0.1f);
  float room = clear ? clear(pivot, pivot - dir * want) : want;
  float target = std::max(0.6f, std::min(want, room - 0.25f));
  // in fast (never through a wall), out slowly
  if (target < pulled) pulled = target;
  else pulled += (target - pulled) * (1 - std::exp(-2.5f * dt));
  eye = pivot - dir * pulled;
  look = pivot + dir * 4.0f;
}

}  // namespace loop::game
