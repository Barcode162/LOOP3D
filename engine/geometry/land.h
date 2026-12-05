#pragma once
// One Land (WL1, docs/TERRAIN.md D1 to D3): the one grid every piece of ground in the engine is made of. The
// generated world (`world`, engine/geometry/world_gen.h: WorldMap is a Land), the hand-shaped land (`terrain`,
// HeightMap holds a Land) and the streamed ground read the same cells.
//
// Its shape comes from one way of carving, the way rivers settle (D3): rain gathers downhill, and every cell sits
// above the one its water runs to by the gentler of the river's slope (less, the more water passes: stream power
// with n = 1, m = 1/2, S = U / (K sqrt(A))) and the steepest loose rock can stand (talus, 33 degrees). One pass
// up every river sets it; half a step each round (damped) it settles, coarse to fine (129 cells, then 257, 513,
// 1025). The first round of each size finds the ways down with Priority-Flood (Barnes 2014), the rest with the
// steepest way down (a hashed choice between near-equal ones, so channels don't lock to 45 degrees).
// Droplet and thermal erosion retire: this one pass gives valleys, ridges and resting slopes.
//
// The same bytes on every machine (D2): no C-library maths (its own polynomials), fused multiply-add off, heights
// whole numbers of 1/1024 m (exact in a float), sorts tie-broken by index, noise from integer hashes, and the
// threads each do whole rows (the bytes do not depend on how many). tests/land_test.cpp checks the fingerprint;
// WG2 (tools/land_bytes.sh) checks native against WebAssembly, 1 and 8 threads.
#include <cstdint>
#include <vector>

#include "engine/core/math.h"
#include "engine/geometry/mesh.h"

namespace loop {

struct Land {
  enum Ground : uint8_t { kSea, kLake, kSand, kGrass, kForest, kRock, kSnow };
  int n = 0;                  // grid points each way
  float size = 0, cell = 0;   // metres across (centred on 0), metres between grid points
  std::vector<float> height;  // metres (sea level 0); cooked heights are whole numbers of 1/1024 m
  std::vector<float> water;   // the water's level where there is water (lakes, sea), else the height
  std::vector<float> flow;    // water passing through: the area draining here (m2)
  std::vector<float> rain;    // 0..1
  std::vector<float> warmth;  // C
  std::vector<float> forest;  // 0..1 how dense trees grow
  std::vector<uint8_t> ground;
  std::vector<uint8_t> plate;
  std::vector<int> down;      // where its water goes (a neighbour's index), or -1 (sea, the edge)

  Land() = default;
  Land(int cells, float metres);  // flat, at 0
  size_t at(int x, int z) const { return static_cast<size_t>(z) * static_cast<size_t>(n) + static_cast<size_t>(x); }
  Vec2 place(int x, int z) const { return {(static_cast<float>(x) / (n - 1) - 0.5f) * size, (static_cast<float>(z) / (n - 1) - 0.5f) * size}; }
  // blended between the grid points, at world x, z
  float heightAt(float x, float z) const;
  float sample(const std::vector<float>& f, float x, float z) const;
  Vec3 normalAt(float x, float z) const;
  uint8_t groundAt(float x, float z) const;
  float slopeAt(int x, int z) const;  // rise over run, steepest neighbour
  float lowest() const;
  float highest() const;
  Mesh toMesh(int step = 1) const;  // `step` grid points a vertex
  uint64_t fingerprint() const;     // of every field: the same land, the same number
};

// What a generated world is made from (`world`): plates push up mountains, rain carves them.
struct LandRecipe {
  float size = 8192;       // metres across, centred on 0
  int cells = 257;         // grid points each way
  uint32_t seed = 1;
  int plates = 7;
  float landShare = 0.6f;  // of the plates, how many are land
  float mountains = 1;     // how hard the plates push (1: peaks of 1 to 2 km)
  float wind = 0;          // where the wind comes from (radians: 0 from -x, the west)
  float warmth = 14;       // C at sea level in the middle
  int threads = 1;         // the same bytes with any number
};
Land cookLand(const LandRecipe& r);

// The same carving on a land that already has its shape (`terrain`): rivers cut into it until they settle, and no
// slope stays steeper than loose rock; the land's own shape is the most any cell can be (carving only lowers).
// `rain`: how hard the rivers cut (1 the usual). Cells at or below `sea` (or the edge, when `edges`) are where water leaves.
struct Carve {
  float rain = 1;
  float talusDegrees = 33;
  float sea = -1e30f;
  bool edges = true;
  int rounds = 6;
  int threads = 1;
};
void carveLand(Land& land, const Carve& c);

namespace landmath {  // the cook's own maths, the same bits everywhere (tested against the C library's)
float sinTurn(float a);  // sin and cos of radians, from polynomials
float cosTurn(float a);
float tanDegrees(float d);
}  // namespace landmath

}  // namespace loop
