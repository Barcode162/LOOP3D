#pragma once
// The role-playing kit's enemy minds (docs/FOUNDATION.md, section 7). A mind
// idles and wanders near its home, notices a foe inside its notice radius (or
// whoever hits it), and chases the place that foe was a moment ago: so a foe
// who keeps circling it is never quite where it strikes. It winds up with a
// readable pause, commits to a direction, strikes, recovers, and chases again.
// Past its leash, or too long without reaching anyone, it walks home and heals.
// General: every number is the game's (data), none is a game's own.
#include <cstdint>
#include <functional>
#include <vector>

#include "engine/game/fight.h"

namespace loop::game {

struct MindSpec {
  float notice = 12;        // metres
  float chaseDelay = 0.4f;  // seconds behind its foe
  float speed = 4.5f;       // chasing (m/s)
  float walk = 1.2f;        // wandering (m/s); home at twice this
  float turn = 8;           // how fast it turns (rad/s)
  float leash = 35;         // metres from home
  float giveUp = 8;         // seconds without reaching its foe
  float wander = 4;         // metres round home (0: it stands)
  float pause = 0.35f;      // seconds between swings, after the recovery
  int pack = -1;            // a pack notices together (-1: alone)
  std::vector<Swing> attacks;
};

enum class MindState : uint8_t { kIdle, kWander, kChase, kStrike, kHome, kDown };

struct Mind {
  MindSpec spec;
  int fighter = -1;
  MindState state = MindState::kIdle;
  Vec3 home{0}, goal{0};
  float timer = 0;       // seconds left of a rest, or until the next swing
  float sinceReach = 0;  // seconds chasing without reaching its foe
  int foe = -1;
  int attack = -1;       // the swing it's making
  float speedNow = 0;    // how fast it moved this step (m/s), for its body
  uint32_t seed = 1;
};

// Moves a body's feet by `move` (sideways only), sliding along walls and
// standing on the ground or on whatever is underfoot; returns the new feet.
using Mover = std::function<Vec3(Vec3 feet, Vec3 move, float radius)>;

// Moves every mind on by one step: choosing, chasing, swinging (through the
// arena), going home. Call before Arena::update in the same step.
void updateMinds(std::vector<Mind>& minds, Arena& arena, const Mover& move, float dt);

}  // namespace loop::game
