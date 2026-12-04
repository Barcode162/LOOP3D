#include "engine/core/meter.h"

#include <cstdio>

namespace loop {

Meter& Meter::get() {
  static Meter m;
  return m;
}

double Meter::nowMs() {
  using namespace std::chrono;
  return duration<double, std::milli>(steady_clock::now().time_since_epoch()).count();
}

const char* Meter::name(Part p) {
  switch (p) {
    case Part::kScript: return "scripts";
    case Part::kPhysics: return "physics";
    case Part::kPeople: return "people";
    case Part::kSend: return "sending";
    case Part::kDraw: return "drawing";
    default: return "?";
  }
}

void Meter::endFrame(double frameMs) {
  // about half a second at 60 frames a second (a 1/30 step a frame)
  const double k = first_ ? 1.0 : 1.0 / 30;
  if (frameMs >= 0) frameSmooth_ += (frameMs - frameSmooth_) * k;
  for (int i = 0; i < kParts; ++i) {
    last_[i] = frame_[i];
    smooth_[i] += (frame_[i] - smooth_[i]) * k;
    frame_[i] = 0;
  }
  first_ = false;
}

double Meter::totalMs() const {
  double t = 0;
  for (double v : smooth_) t += v;
  return t;
}

void Meter::reset() {
  for (int i = 0; i < kParts; ++i) frame_[i] = last_[i] = smooth_[i] = 0;
  frameSmooth_ = 0;
  first_ = true;
}

LoadSteps& LoadSteps::get() {
  static LoadSteps l;
  return l;
}

void LoadSteps::begin() {
  start_ = Meter::nowMs();
  steps_.clear(), moments_.clear();
}

void LoadSteps::add(const std::string& step, double ms) {
  for (auto& [name, total] : steps_)
    if (name == step) { total += ms; return; }
  steps_.push_back({step, ms});
}

void LoadSteps::mark(const std::string& moment) {
  for (const auto& m : moments_)
    if (m.first == moment) return;  // the first time counts
  moments_.push_back({moment, sinceBegin()});
}

double LoadSteps::sinceBegin() const { return Meter::nowMs() - start_; }

std::string LoadSteps::json() const {
  auto list = [](const std::vector<std::pair<std::string, double>>& v) {
    std::string o = "{";
    char buf[64];
    for (size_t i = 0; i < v.size(); ++i) {
      std::snprintf(buf, sizeof buf, "%.1f", v[i].second);
      o += (i ? ",\"" : "\"") + v[i].first + "\":" + buf;
    }
    return o + "}";
  };
  return "{\"steps\":" + list(steps_) + ",\"moments\":" + list(moments_) + "}";
}

}  // namespace loop

