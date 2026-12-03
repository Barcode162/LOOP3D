// The role-playing kit's enemy minds (mind.h).
#include "engine/game/mind.h"

#include <algorithm>
#include <cmath>

namespace loop::game {
namespace {

float yawOf(Vec3 d) { return std::atan2(d.x, -d.z); }
Vec3 flat(Vec3 v) { return {v.x, 0, v.z}; }
float flatDistance(Vec3 a, Vec3 b) { return length(flat(b - a)); }
float turnToward(float facing, float want, float rate, float dt) {
  float d = std::remainder(want - facing, kTwoPi);
  float most = rate * dt;
  return facing + std::clamp(d, -most, most);
}
// each mind's own random numbers (xorshift), so a scene plays the same each time
float next(uint32_t& s) {
  s ^= s << 13, s ^= s >> 17, s ^= s << 5;
  return static_cast<float>(s & 0xffffff) / static_cast<float>(0x1000000);
}
float shortestReach(const MindSpec& m) {
  float r = 1e9f;
  for (const Swing& a : m.attacks) r = std::min(r, a.reach);
  return r < 1e8f ? r : 1.5f;
}
// a foe it can see: alive, struck by swings, of another team, inside `within`
int nearestFoe(const Arena& arena, const Fighter& me, float within) {
  int best = -1;
  float bestD = within;
  for (int i = 0; i < arena.count(); ++i) {
    const Fighter& t = arena.fighter(i);
    if (!t.alive || !t.hittable || t.team == me.team) continue;
    float d = flatDistance(me.position, t.position);
    if (d < bestD) bestD = d, best = i;
  }
  return best;
}

}  // namespace

void updateMinds(std::vector<Mind>& minds, Arena& arena, const Mover& move, float dt) {
  std::vector<std::pair<int, int>> called;  // (pack, foe): a mind noticed this step
  for (Mind& m : minds) {
    if (m.fighter < 0 || m.fighter >= arena.count()) continue;
    Fighter& f = arena.fighter(m.fighter);
    m.speedNow = 0;
    if (!f.alive) {
      m.state = MindState::kDown, m.foe = -1, m.attack = -1;
      continue;
    }
    if (m.state == MindState::kDown) m.state = MindState::kIdle, m.timer = 1.0f, m.home = f.position;  // revived where it stands
    if (m.seed == 0) m.seed = 1;
    if (f.stagger > 0) {
      if (m.state == MindState::kStrike) m.state = MindState::kChase, m.attack = -1;
      continue;  // stunned: no thinking, no moving
    }
    // whoever just hurt it is its foe now (unless it's going home)
    if (m.state != MindState::kHome && f.lastAttacker >= 0 && f.lastAttacker < arena.count() && arena.time() - f.lastHurt <= dt * 1.5f &&
        arena.fighter(f.lastAttacker).alive) {
      if (m.foe != f.lastAttacker) m.foe = f.lastAttacker, m.sinceReach = 0;
      if (m.state == MindState::kIdle || m.state == MindState::kWander) {
        m.state = MindState::kChase, m.timer = 0.2f;
        if (m.spec.pack >= 0) called.push_back({m.spec.pack, m.foe});
      }
    }
    if (m.foe >= 0 && (!arena.fighter(m.foe).alive || !arena.fighter(m.foe).hittable)) {
      m.foe = -1;
      if (m.state == MindState::kChase) m.state = MindState::kIdle, m.timer = 1.0f;
    }
    switch (m.state) {
      case MindState::kIdle:
      case MindState::kWander: {
        int seen = nearestFoe(arena, f, m.spec.notice);
        if (seen >= 0) {
          m.foe = seen, m.state = MindState::kChase, m.sinceReach = 0;
          m.timer = 0.25f;  // a beat: it notices, then comes
          if (m.spec.pack >= 0) called.push_back({m.spec.pack, seen});
          break;
        }
        if (m.spec.wander <= 0) break;
        if (m.state == MindState::kIdle) {
          m.timer -= dt;
          if (m.timer <= 0) {
            float a = next(m.seed) * kTwoPi, r = m.spec.wander * std::sqrt(next(m.seed));
            m.goal = m.home + Vec3(std::cos(a) * r, 0, std::sin(a) * r);
            m.state = MindState::kWander;
          }
        } else {
          Vec3 d = flat(m.goal - f.position);
          float dist = length(d);
          if (dist < 0.3f) {
            m.state = MindState::kIdle, m.timer = 2 + 3 * next(m.seed);
            break;
          }
          f.facing = turnToward(f.facing, yawOf(d), m.spec.turn * 0.5f, dt);
          float sp = m.spec.walk * std::clamp(dot(f.forward(), d / dist), 0.0f, 1.0f);
          f.position = move(f.position, f.forward() * (sp * dt), f.radius);
          m.speedNow = sp;
        }
        break;
      }
      case MindState::kChase: {
        if (m.foe < 0) {
          m.state = MindState::kIdle, m.timer = 1.0f;
          break;
        }
        const Fighter& foe = arena.fighter(m.foe);
        Vec3 aim = foe.at(m.spec.chaseDelay, arena.time());
        float toAim = flatDistance(f.position, aim), toFoe = flatDistance(f.position, foe.position);
        float shortest = shortestReach(m.spec);
        if (toFoe - foe.radius <= shortest + 0.3f) m.sinceReach = 0;
        else m.sinceReach += dt;
        if (flatDistance(f.position, m.home) > m.spec.leash || m.sinceReach > m.spec.giveUp) {
          m.state = MindState::kHome, m.foe = -1;
          break;
        }
        m.timer -= dt;
        Vec3 toward = flat(aim - f.position);
        if (m.timer <= 0 && !m.spec.attacks.empty()) {
          // one of the swings that reach the place it chases, at random
          int options[16], n = 0;
          for (size_t i = 0; i < m.spec.attacks.size() && n < 16; ++i)
            if (toAim - foe.radius <= m.spec.attacks[i].reach * 0.9f) options[n++] = static_cast<int>(i);
          if (n > 0) {
            m.attack = options[std::min(n - 1, static_cast<int>(next(m.seed) * n))];
            Vec3 dir = lengthSq(toward) > 1e-6f ? normalize(toward) : f.forward();
            f.facing = yawOf(dir);  // it commits: where it strikes is decided now
            arena.strike(m.fighter, m.spec.attacks[static_cast<size_t>(m.attack)], dir);
            m.state = MindState::kStrike;
            break;
          }
        }
        float stopAt = std::max(0.6f, shortest * 0.7f);
        if (toAim > stopAt && lengthSq(toward) > 1e-6f) {
          Vec3 dir = normalize(toward);
          f.facing = turnToward(f.facing, yawOf(dir), m.spec.turn, dt);
          float sp = m.spec.speed * std::clamp(dot(f.forward(), dir) * 1.3f, 0.25f, 1.0f);
          f.position = move(f.position, f.forward() * (sp * dt), f.radius);
          m.speedNow = sp;
        } else if (lengthSq(toward) > 1e-6f) {
          f.facing = turnToward(f.facing, yawOf(toward), m.spec.turn, dt);
        }
        break;
      }
      case MindState::kStrike: {
        if (arena.phase(m.fighter) < 0) {
          m.state = MindState::kChase, m.timer = m.spec.pause, m.attack = -1;
          break;
        }
        Vec3 l = arena.lunge(m.fighter, dt);
        if (lengthSq(l) > 1e-10f) {
          f.position = move(f.position, l, f.radius);
          m.speedNow = length(l) / std::max(dt, 1e-4f);
        }
        break;
      }
      case MindState::kHome: {
        Vec3 d = flat(m.home - f.position);
        float dist = length(d);
        arena.heal(m.fighter, f.maxHealth * 0.2f * dt);
        if (dist < 0.4f) {
          arena.heal(m.fighter, f.maxHealth);
          m.state = MindState::kIdle, m.timer = 1.5f;
          break;
        }
        f.facing = turnToward(f.facing, yawOf(d), m.spec.turn, dt);
        float sp = std::min(m.spec.walk * 2.5f, m.spec.speed) * std::clamp(dot(f.forward(), d / dist) * 1.3f, 0.2f, 1.0f);
        f.position = move(f.position, f.forward() * std::min(sp * dt, dist), f.radius);
        m.speedNow = sp;
        break;
      }
      case MindState::kDown:
        break;
    }
  }
  // a pack hears its own: those still idle or wandering come too
  for (auto [pack, foe] : called)
    for (Mind& m : minds)
      if (m.spec.pack == pack && m.foe < 0 && (m.state == MindState::kIdle || m.state == MindState::kWander) && arena.fighter(m.fighter).alive)
        m.foe = foe, m.state = MindState::kChase, m.sinceReach = 0, m.timer = 0.3f;
}

}  // namespace loop::game
