#pragma once
// Landscapes: a height map grown from noise and carved the way rivers settle (one Land underneath:
// engine/geometry/land.h, WL1; droplet and thermal erosion retired), then turned into a mesh. Also roads and
// Poisson-disk scattering for trees, rocks and grass.
#include <cstdint>
#include <functional>
#include <vector>

#include "engine/core/math.h"
#include "engine/geometry/land.h"
#include "engine/geometry/mesh.h"

namespace loop {

// The `terrain` word's land: a Land shaped by hand (noise, an island ring, flat pads, roads).
class HeightMap {
 public:
  HeightMap() = default;
  HeightMap(int res, float size) : land_(res, size) {}
  int resolution() const { return land_.n; }
  float size() const { return land_.size; }  // metres across, centred on 0
  float& at(int x, int z) { return land_.height[land_.at(x, z)]; }
  float at(int x, int z) const { return land_.height[land_.at(clamp(x, 0, land_.n - 1), clamp(z, 0, land_.n - 1))]; }
  // Height and normal at world x, z (bilinear).
  float height(float x, float z) const { return land_.heightAt(x, z); }
  Vec3 normal(float x, float z) const { return land_.normalAt(x, z); }
  float slope(float x, float z) const { return 1 - normal(x, z).y; }
  const Land& land() const { return land_; }
  Land& land() { return land_; }

  struct Shape {
    float height = 120;       // metres from lowest valley to highest peak
    float featureSize = 600;  // metres per base noise cell
    float ridges = 0.55f;     // 0 rolling hills .. 1 sharp mountain ridges
    float warp = 0.6f;        // domain warping
    uint32_t seed = 1;
  };
  void generate(const Shape& s);
  // Rivers cut in until they settle, and no slope stays steeper than loose rock (engine/geometry/land.h).
  void carve(const Carve& c = {}) { carveLand(land_, c); }
  // Mesh with `step` samples per vertex (1 = full resolution).
  Mesh toMesh(int step = 1) const { return land_.toMesh(step); }
  float minHeight() const { return land_.lowest(); }
  float maxHeight() const { return land_.highest(); }

 private:
  Land land_;
};

// A road over the land (the word `road`): its centre line through the points it was given (a smooth curve,
// a point every `step` metres), each point at the height the road runs at: the land's, evened out along the
// road over `even` metres so it climbs and falls gently. `half`: half its width.
struct RoadLine {
  std::vector<Vec3> points;
  std::vector<float> halves;  // its half width at each point: `half`, wandering a little (no road is ruled straight)
  float half = 1.75f;
  Vec2 lo{0}, hi{0};  // its bounds on the ground, edges included
};
RoadLine roadLine(const HeightMap* land, const std::vector<Vec3>& through, float width, float step = 0.5f, float even = 6, uint32_t seed = 1);
// How far (x, z) is outside the road's edge, in metres (negative: on the road).
float roadGap(const RoadLine& r, float x, float z);
// Levels the land under a road: flat across it (`below` under the road's top) to a little past its edges,
// then easing back into the land over `edge` metres (a cutting on the uphill side, a bank on the downhill).
void levelForRoad(HeightMap& land, const RoadLine& r, float edge, float below);
// The road's top: crowned, two faint wheel ruts, its edges tucked down under the verge. uv: across, along (m).
Mesh roadMesh(const RoadLine& r, int across = 16);

// Points at least `spacing` apart over a square of `size` (centred),
// kept where accept(x, z) says (Bridson).
std::vector<Vec2> poissonDisk(float size, float spacing, uint32_t seed,
                              const std::function<bool(float, float)>& accept = nullptr, int tries = 20);

}  // namespace loop
