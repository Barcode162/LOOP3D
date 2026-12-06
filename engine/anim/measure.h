#pragma once
// The measuring wall (docs/HUMAN.md, part 0): a body measured the way an artist and an anthropometrist measure
// one, each length as a share of the body's height, beside what real people measure. A body is judged by
// these numbers before anyone judges it by eye: a head too small, legs too long, a back with no curve.
#include <functional>
#include <string>
#include <vector>

#include "engine/anim/anim.h"
#include "engine/anim/body.h"
#include "engine/geometry/mesh.h"

namespace loop::anim {

// One measurement: its name, what it is, the body's own (a share of its height), what a real adult's is, and
// how far off still reads as right (both shares of height too).
struct Measure {
  std::string name, what;
  float value = 0, target = 0, reach = 0;
  bool within() const { return value >= target - reach && value <= target + reach; }
};
struct Proportions {
  float stature = 0;  // metres, floor to the crown
  std::vector<Measure> items;
  const Measure* find(const std::string& name) const;
};

// A whole skin standing at rest (facing -z, up +y, feet on y = 0, arms out and down), measured. The skeleton
// gives the joints (segment lengths, the eyes); the skin gives everything you could touch with a tape.
Proportions measureBody(const Mesh& skin, const Skeleton& s);
// The measurements as a table: name, the body's, a real adult's, how far off, in heads and centimetres.
std::string proportionReport(const Proportions& p);

// The face measured over its skull (docs/HUMAN.md, part 4b): at each of the forensic artist's named landmarks
// (the middle and the near side), how thick the flesh is from the bone out to the skin (below 0: the bone
// comes through), beside the table's. Metres. `skin` is the face's field (below 0 inside).
std::vector<Measure> measureDepths(const Skull& skull, const std::function<float(Vec3)>& skin);
// The depths as a table in millimetres, each marked ok, THIN or THICK.
std::string depthReport(const std::vector<Measure>& depths);

}  // namespace loop::anim
