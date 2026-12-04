#pragma once
// The role-playing kit's hero (docs/FOUNDATION.md, section 7): a body the
// player drives from behind. It walks, runs and sprints (sprinting drains
// stamina), jumps, swings its weapon's combo (the next press during a
// recovery, or just before one, carries the combo on; a pause resets it),
// raises a block, rolls through attacks (untouchable for the first moments),
// locks onto a foe, and lets the player take its sword in hand (the camera holds
// still, the hand goes where it's steered, and a drawn stroke plays a power swing
// the way it went; shapes and quick runs of strokes make specials). The camera
// sits over its shoulder and keeps out of walls. General: a game gives its numbers; nothing here names a game.
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "engine/game/fight.h"
#include "engine/game/gesture.h"
#include "engine/game/mind.h"

namespace loop::game {

struct HeroSpec {
  float walk = 2, run = 6, sprint = 9;  // m/s
  float accel = 12;                     // how quickly speed follows the stick (1/s)
  float jump = 1.2f;                    // metres
  float gravity = 24;                   // m/s² (a little more than Earth: a snappy jump)
  float rollTime = 0.6f, rollDistance = 4, rollGuard = 0.25f;  // untouchable for the first rollGuard s
  float rollCost = 15, sprintCost = 8, blockCost = 5, skillCost = 35;  // stamina (sprint: a second)
  float blockCooldown = 1;   // seconds after lowering before it can rise again
  float windedUntil = 0.2f;  // emptied: nothing costly until stamina is back to this share
  float comboReset = 0.8f;   // seconds after a swing ends without another: the combo starts again
  float cadence = 0;         // the least time from one swing's start to the next (a weapon's swings a second; 0: none)
  float buffer = 0.15f;      // a press this long before a recovery still carries the combo
  float skillCooldown = 2;
  float swingMove = 0.35f;   // share of speed while swinging
  float stepIn = 1.2f;       // a swing at a foe this far out of reach steps the hero in to meet it
  float blockMove = 0.45f;   // share of speed while blocking
  float armMove = 0.5f;      // share of speed while steering the sword by hand
  float strokeCost = 6;      // stamina a drawn stroke costs, times its power (a special: twice)
  float succession = 0.9f;   // seconds from one stroke to the next that still make a run (a special)
  float respawnAfter = 3;    // seconds down before it stands again (0: the game decides)
};

// What the controls ask for this step: held buttons, and presses since the last step.
struct HeroInput {
  Vec2 move{0};      // the stick or keys, -1..1 (y forward)
  float yaw = 0;     // where the camera looks (rad, toward -z at 0)
  bool attack = false, block = false, sprint = false;  // held
  bool attackPressed = false, roll = false, jump = false, skill = false, lock = false;  // pressed
  // the free sword: held `arm`, the sword hand goes where `aim` says round the body (degrees: + to the
  // right of where it faces, + up) and the camera holds still
  bool arm = false;
  Vec2 aim{25, 5};
  // a stroke drawn (pressed): a power swing the way it went, as hard as it was fast, or a special
  bool stroked = false;
  Gesture stroke;
};

// A special: a run of strokes (one shape, or slashes in quick succession) that makes its own swing.
struct Special {
  std::string name;
  std::vector<std::string> after;  // the strokes, oldest first, by Gesture::name ("circle-right"; "down-right", "down-left")
  Swing swing;
};

class Hero {
 public:
  enum class Act : uint8_t { kFree, kSwing, kSkill, kRoll, kDown };
  HeroSpec spec;
  std::vector<Swing> combo;  // the weapon's hits, in order
  Swing skill;
  bool hasSkill = false;
  Gauge stamina;
  int fighter = -1;
  Vec3 feet{0}, vel{0};
  float facing = 0, vy = 0;
  bool grounded = true;
  bool drawn = false;   // weapon out: it faces where the camera looks
  int lockTarget = -1;  // the foe it's locked onto, or -1
  Act act = Act::kFree;
  float actT = 0;       // seconds into what it's doing
  int comboAt = -1;     // the combo's hit swinging now (or last)
  float sinceSwing = 99, sinceDone = 99, sinceCombat = 99, skillWait = 0;  // since a swing began; since one ended
  bool queued = false;
  Vec3 rollDir{0, 0, -1};
  bool winded = false;
  float blockLock = 0;
  float speedNow = 0;   // m/s over the ground this step, for its body
  Vec3 home{0};         // where it stands again after going down
  bool stoodUp = false; // it stood again this step (the game hears it)
  bool freeArm = false; // the player steers its sword hand (HeroInput::arm)
  Vec2 aim{25, 5};      // where the sword hand is steered (HeroInput::aim)
  std::vector<Special> specials;
  std::vector<std::pair<std::string, float>> strokes;  // the last strokes played and how long ago (s), newest last
  std::string special;  // the last special made,
  int specialsMade = 0; // ...and how many so far (the game shows each one's name)

  Hero();
  // One step: the controls, then moving through the world (`move` slides along
  // walls; `ground` is the height of the floor under a point, or NaN).
  void step(float dt, const HeroInput& in, Arena& arena, const Mover& move, const std::function<float(Vec3)>& ground);
  // a foe close to `want` within reach (or the one locked on), else `want`; `target` gets which (-1: none)
  Vec3 aimAt(const Arena& arena, Vec3 want, int* target = nullptr) const;
  // The swing a stroke plays (no special): a slash across the body the way it went (its plane tilted to
  // match: a stroke down chops from overhead), quicker and harder the faster it went; a tap thrusts.
  Swing strokeSwing(const Gesture& g) const;

 private:
  void startSwing(Arena& arena, const HeroInput& in, int index);
  void beginSwing(Arena& arena, const HeroInput& in, Swing sw);
  void playStroke(Arena& arena, const HeroInput& in, const Gesture& g);
  Gesture pending_;
  float pendingAge_ = -1;  // a stroke waiting for the body to be free (dropped after half a second)
};

// The camera over the hero's shoulder: it turns with the look controls, eases
// toward a locked foe, and comes in when a wall is between it and the hero.
struct FollowCamera {
  float distance = 4.2f;  // metres behind the pivot
  float height = 1.55f;   // the pivot above the feet
  float shoulder = 0.4f;  // the pivot to the right
  float minPitch = -1.2f, maxPitch = 0.7f;
  float yaw = 0, pitch = -0.2f;
  float pulled = 4.2f;    // the distance kept now (walls bring it in)
  Vec3 eye{0}, look{0};
  // Places the camera behind `feet`; `clear` is how far a ray from `from` to `to` goes before it hits something.
  void place(Vec3 feet, float dt, const std::function<float(Vec3 from, Vec3 to)>& clear);
};

}  // namespace loop::game
