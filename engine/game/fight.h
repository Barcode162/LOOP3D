#pragma once
// The role-playing kit (docs/FOUNDATION.md, section 7): bodies that fight.
//
// A fighter has health and takes hits. A swing is a wind-up, a short window
// where the blade (or the tusk, or the claw) counts, then a recovery: the
// melee test runs only inside that window, and each target is struck at most
// once a swing (its reach and arc, measured from where the body faced when it
// committed). Gauges drain and refill (stamina). Every hit and death is
// written down for the game to hear. General: it never knows which game uses it.
#include <deque>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "engine/core/math.h"
#include "engine/core/random.h"

namespace loop::game {

// A meter that drains and refills: stamina, a charge.
struct Gauge {
  float value = 100, max = 100;
  float regen = 0;  // share of max regained a second (0.12 = 12%)
  float delay = 0;  // seconds after the last spend before it refills
  float idle = 0;   // seconds since the last spend
  bool spend(float amount);  // false, and nothing spent, if there isn't enough
  void drain(float amount);  // takes what's there, down to nothing
  void update(float dt);
  float share() const { return max > 0 ? value / max : 0; }
};

// One swing: a hit of a combo, a creature's bite, a boss's slam.
struct Swing {
  float windup = 0.17f, active = 0.1f, recovery = 0.27f;  // seconds
  float reach = 2.2f;   // metres from the body's middle to the target's skin
  float arc = 110;      // degrees, centred on where the body faces
  bool thrust = false;  // a straight line `width` either side, instead of an arc
  float width = 0.45f;  // a thrust's half-width (metres)
  float factor = 1;     // times the fighter's power
  float lunge = 0;      // metres the body travels forward over its window (a charge, a step in)
  float stagger = 0;    // seconds the target can't act (heavy hits)
  float push = 0;       // metres the target is knocked back
  bool all = false;     // strikes all round (a spin): arc 360, from the body's middle
  // How it looks (the body reads these): where the blade starts and ends round
  // the body (degrees, + to the right), how far the arc tilts from flat
  // (degrees, 90 is overhead), and how many strikes the window holds (two
  // blades: 2; each strike can hit a target again).
  float from = 70, to = -45, tilt = 0;
  int strikes = 1;
  bool fromHand = false;  // a drawn stroke: the blade starts where the hand is and goes the way of `tilt`
  float length() const { return windup + active + recovery; }
};

struct Fighter {
  std::string name;
  int team = 0;            // a team never hurts itself (a party, a pack)
  float health = 100, maxHealth = 100;
  float power = 10;        // what its swings do, before their factor
  float crit = 0;          // the chance a hit is critical (0..1)
  float critFactor = 2;
  float block = 0.75f;     // the share taken away while blocking
  bool blocking = false;
  float invulnerable = 0;  // seconds nothing can hurt it (a roll)
  float flash = 0;         // seconds left of the hit flash
  float stagger = 0;       // seconds it can't act
  Vec3 position{0};        // feet
  float facing = 0;        // yaw (rad), toward -z at 0
  float radius = 0.4f;     // its body, for reach
  float height = 1.8f;
  bool alive = true;
  bool hittable = true;    // false: nothing strikes it
  float shown = 100;       // the bar's value, easing down behind health
  float lastHurt = -1e9f;  // the arena's time of its last hit taken
  int lastAttacker = -1;
  // where it was lately (minds chase where you were): the arena's time and place
  std::deque<std::pair<float, Vec3>> trail;
  Vec3 at(float ago, float now) const;  // where it was `ago` seconds before `now`
  Vec3 forward() const { return {std::sin(facing), 0, -std::cos(facing)}; }
};

// A hit, as the game hears it.
struct Hit {
  int attacker = -1, target = -1;
  float amount = 0;
  bool crit = false, blocked = false, killed = false;
  Vec3 at{0};  // where on the target (for a number)
};

// A swing in progress.
struct Strike {
  int fighter = -1;
  Swing swing;
  float t = 0;          // seconds since it started
  Vec3 dir{0, 0, -1};   // where it strikes, kept from when it committed
  bool committed = false;
  int strike = 0;       // which strike of the window
  std::vector<int> struck;
};

// The melee test on its own: is a target (feet, radius) inside a swing from
// `from` facing `dir`?
bool inReach(Vec3 from, Vec3 dir, const Swing& s, Vec3 target, float radius);

class Arena {
 public:
  int add(Fighter f);
  Fighter& fighter(int i) { return fighters_[static_cast<size_t>(i)]; }
  const Fighter& fighter(int i) const { return fighters_[static_cast<size_t>(i)]; }
  int count() const { return static_cast<int>(fighters_.size()); }
  // Starts a swing now; a fighter has one at a time (a new one replaces the
  // old). `dir` commits where it strikes now; zero: where it faces when its
  // window opens.
  void strike(int f, const Swing& s, Vec3 dir = Vec3(0));
  void cancel(int f);
  const Strike* striking(int f) const;  // its swing in progress, or null
  // The part of its swing: 0 the wind-up, 1 the window, 2 the recovery, -1 none.
  int phase(int f) const;
  // How far its swing's lunge carries it this step, for whoever moves the body.
  Vec3 lunge(int f, float dt) const;
  // Hurts a fighter outright (a trap, a fall, a skill), as a hit.
  Hit hurt(int target, float amount, int attacker = -1, bool crit = false, float stagger = 0);
  void heal(int f, float amount);
  void revive(int f, Vec3 at);
  // Moves time on: swings' windows and their hits, timers, trails.
  void update(float dt, Rng& rng);
  float time() const { return time_; }
  // Hits and deaths since the game last took them, in order (the game clears
  // them once it has shown them: a hit from a script lands between steps)
  std::vector<Hit> hits;
  std::vector<int> deaths;
  // A hit that lands (the game may change it: armour, a shield's perk). Set by the game.
  std::function<void(Hit&)> onHit;

 private:
  void tryHit(Strike& s, int target, Rng& rng);
  std::vector<Fighter> fighters_;
  std::vector<Strike> strikes_;
  float time_ = 0;
};

}  // namespace loop::game
