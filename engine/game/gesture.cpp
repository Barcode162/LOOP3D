// Reading a stroke as a sword move (gesture.h).
#include "engine/game/gesture.h"

#include <algorithm>
#include <cmath>

#include "engine/core/math.h"

namespace loop::game {
namespace {

const char* kWays[8] = {"right", "up-right", "up", "up-left", "left", "down-left", "down", "down-right"};

// which of the eight ways a screen direction points (y down on the screen, up is up)
int wayOf(float dx, float dy) {
  float a = std::atan2(-dy, dx);
  int w = static_cast<int>(std::lround(a / (kPi / 4)));
  return ((w % 8) + 8) % 8;
}

// the stroke at `n` points evenly spaced along it
std::vector<Vec2> resample(const std::vector<StrokePoint>& s, int n, float span) {
  std::vector<Vec2> out;
  out.push_back({s[0].x, s[0].y});
  const float step = span / (n - 1);
  float carried = 0;
  Vec2 prev{s[0].x, s[0].y};
  for (size_t i = 1; i < s.size() && static_cast<int>(out.size()) < n; ++i) {
    Vec2 cur{s[i].x, s[i].y};
    float seg = length(cur - prev);
    while (seg > 0 && carried + seg >= step && static_cast<int>(out.size()) < n) {
      float u = (step - carried) / seg;
      prev = prev + (cur - prev) * u;
      out.push_back(prev);
      seg = length(cur - prev);
      carried = 0;
    }
    carried += seg;
    prev = cur;
  }
  while (static_cast<int>(out.size()) < n) out.push_back({s.back().x, s.back().y});
  return out;
}

}  // namespace

std::string Gesture::name() const {
  switch (kind) {
    case Kind::kSlash: return kWays[((dir % 8) + 8) % 8];
    case Kind::kCircleLeft: return "circle-left";
    case Kind::kCircleRight: return "circle-right";
    case Kind::kSquare: return "square";
    case Kind::kU: return "u";
    case Kind::kTap: return "tap";
    default: return "";
  }
}

int slashWay(const std::string& name) {
  for (int i = 0; i < 8; ++i)
    if (name == kWays[i]) return i;
  return -1;
}

Gesture readStroke(const std::vector<StrokePoint>& s) {
  Gesture g;
  if (s.empty()) return g;
  float span = 0;
  for (size_t i = 1; i < s.size(); ++i) span += std::hypot(s[i].x - s[i - 1].x, s[i].y - s[i - 1].y);
  const float took = std::max(1e-3f, s.back().t - s.front().t);
  // how hard: its quickest stretch of a sixteenth of a second or more (a flick at the end counts in full)
  float fastest = span / took;
  for (size_t i = 0; i < s.size(); ++i) {
    float run = 0;
    for (size_t j = i + 1; j < s.size(); ++j) {
      run += std::hypot(s[j].x - s[j - 1].x, s[j].y - s[j - 1].y);
      if (s[j].t - s[i].t >= 0.06f) {
        fastest = std::max(fastest, run / (s[j].t - s[i].t));
        break;
      }
    }
  }
  g.power = std::clamp(0.5f + 1.5f * (fastest - 300) / 2200, 0.5f, 2.0f);
  if (s.size() < 2 || span < 18) {
    g.kind = Gesture::Kind::kTap, g.power = 1;
    return g;
  }
  const int n = 48;
  std::vector<Vec2> p = resample(s, n, span);
  const Vec2 a = p.front(), b = p.back();
  const float chord = std::hypot(b.x - a.x, b.y - a.y);
  float minX = 1e30f, maxX = -1e30f, minY = 1e30f, maxY = -1e30f;
  int lowest = 0;
  for (int i = 0; i < n; ++i) {
    minX = std::min(minX, p[i].x), maxX = std::max(maxX, p[i].x), minY = std::min(minY, p[i].y);
    if (p[i].y > maxY) maxY = p[i].y, lowest = i;
  }
  const float w = maxX - minX, h = maxY - minY, size = std::max(w, h);
  // how far it turns: + clockwise on the screen (y down); the sharpest turn over a few points
  std::vector<float> turn(n, 0);
  float total = 0;
  for (int i = 1; i + 1 < n; ++i) {
    Vec2 d1 = p[i] - p[i - 1], d2 = p[i + 1] - p[i];
    if (length(d1) < 1e-3f || length(d2) < 1e-3f) continue;
    turn[i] = std::atan2(d1.x * d2.y - d1.y * d2.x, d1.x * d2.x + d1.y * d2.y);
    total += turn[i];
  }
  float sharpest = 0;
  int corners = 0;
  for (int i = 1; i + 4 < n; ++i) {
    float t = std::abs(turn[i] + turn[i + 1] + turn[i + 2] + turn[i + 3]);
    sharpest = std::max(sharpest, t);
  }
  for (int i = 1; i + 4 < n;) {
    float t = std::abs(turn[i] + turn[i + 1] + turn[i + 2] + turn[i + 3]);
    if (t > radians(55)) ++corners, i += 4;
    else ++i;
  }
  const float turned = std::abs(total);
  const bool closed = chord < 0.4f * size;
  if (chord >= 0.8f * span) {
    g.kind = Gesture::Kind::kSlash, g.dir = wayOf(b.x - a.x, b.y - a.y);
  } else if (closed && turned > radians(260)) {
    // round: a circle turns evenly, a square at three or four corners
    if (sharpest > radians(65) && corners >= 3) g.kind = Gesture::Kind::kSquare;
    else g.kind = total > 0 ? Gesture::Kind::kCircleRight : Gesture::Kind::kCircleLeft;
  } else if (turned > radians(110) && turned < radians(270) && h > 0.3f * size && a.y < minY + 0.5f * h && b.y < minY + 0.5f * h &&
             lowest > n / 5 && lowest < n * 4 / 5 && std::abs(b.x - a.x) > 0.3f * w) {
    g.kind = Gesture::Kind::kU;  // down, round the bottom, and up again
  } else {
    // not a shape: a slash the way it mostly went (start to end, else start to its farthest point)
    Vec2 to = b;
    if (chord < 0.3f * span) {
      float far = 0;
      for (const Vec2& q : p)
        if (float d = length(q - a); d > far) far = d, to = q;
    }
    g.kind = Gesture::Kind::kSlash, g.dir = wayOf(to.x - a.x, to.y - a.y);
  }
  return g;
}

}  // namespace loop::game
