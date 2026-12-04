#pragma once
// A stroke the player draws, read as a sword move (the role-playing kit, docs/FOUNDATION.md section 7):
// a mouse drag with the sword in hand, a swipe from the Attack button. A straight stroke is a slash one of
// eight ways; a stroke that comes round is a circle (either way), a square, or a U; a touch with hardly any
// stroke is a thrust. How fast it went is how hard the blow lands. General: a game says what each shape does.
#include <cstdint>
#include <string>
#include <vector>

namespace loop::game {

struct StrokePoint {
  float x = 0, y = 0;  // screen pixels, y down
  float t = 0;         // seconds
};

struct Gesture {
  enum class Kind : uint8_t { kNone, kTap, kSlash, kCircleLeft, kCircleRight, kSquare, kU };
  Kind kind = Kind::kNone;
  int dir = 0;       // a slash: which way, in 45° steps counter-clockwise from right (0 right, 2 up, 4 left, 6 down)
  float power = 1;   // 0.5 a slow drag .. 2 a fast flick
  // "right", "up-right", "up", … "down-right"; "circle-left" (anticlockwise), "circle-right", "square", "u", "tap"
  std::string name() const;
};

// Reads a stroke (at least its first and last points).
Gesture readStroke(const std::vector<StrokePoint>& stroke);

// A slash's eight ways by name: "right" 0 … "down-right" 7; -1 if it isn't one.
int slashWay(const std::string& name);

}  // namespace loop::game
