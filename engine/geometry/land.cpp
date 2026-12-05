#include "engine/geometry/land.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <queue>
#include <thread>
#include <utility>

// The same bits on every machine (D2): no fused multiply-add here. Native compilers would otherwise join a * b + c
// into one instruction where the chip has one (ARM always; x86 with -march), and its rounding differs.
#if defined(__clang__)
#pragma clang fp contract(off)
#elif defined(__GNUC__)
#pragma GCC optimize("fp-contract=off")
#endif

namespace loop {

namespace {
const int kDx[8] = {1, -1, 0, 0, 1, 1, -1, -1};
const int kDz[8] = {0, 0, 1, -1, 1, -1, 1, -1};
const float kStep[8] = {1, 1, 1, 1, 1.41421356f, 1.41421356f, 1.41421356f, 1.41421356f};
constexpr float kQ = 1024.0f;  // heights in whole 1/1024 m while cooking

// ---- integer hashes and the noise made from them (the same bits everywhere)
inline uint32_t mix(uint32_t x) {
  x ^= x >> 16;
  x *= 0x7feb352dU;
  x ^= x >> 15;
  x *= 0x846ca68bU;
  x ^= x >> 16;
  return x;
}
inline uint32_t hash3(uint32_t a, uint32_t b, uint32_t c) { return mix(a * 0x9E3779B1u ^ mix(b * 0x85EBCA77u ^ mix(c + 0x27d4eb2fu))); }
inline float unit(uint32_t h) { return static_cast<float>(h >> 8) * (1.0f / 16777216.0f); }  // 0..1
inline float smooth01(float t) { return t * t * (3.0f - 2.0f * t); }
inline float clamp01(float t) { return t < 0 ? 0 : (t > 1 ? 1 : t); }
inline float smoothEdge(float a, float b, float x) { return smooth01(clamp01((x - a) / (b - a))); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }

// value noise, about -1..1, on whole-number lattice points
float valueNoise(float x, float z, uint32_t seed) {
  const float fx = std::floor(x), fz = std::floor(z);  // floor is exact everywhere
  const int ix = static_cast<int>(fx), iz = static_cast<int>(fz);
  const float tx = smooth01(x - fx), tz = smooth01(z - fz);
  auto v = [&](int a, int b) { return unit(hash3(static_cast<uint32_t>(a), static_cast<uint32_t>(b), seed)) * 2.0f - 1.0f; };
  return mixf(mixf(v(ix, iz), v(ix + 1, iz), tx), mixf(v(ix, iz + 1), v(ix + 1, iz + 1), tx), tz);
}
float fbm(float x, float z, uint32_t seed, int octaves = 4) {
  float sum = 0, amp = 0.5f, f = 1, norm = 0;
  for (int o = 0; o < octaves; ++o) {
    sum += amp * valueNoise(x * f + 17.3f * static_cast<float>(o), z * f - 9.1f * static_cast<float>(o), seed + static_cast<uint32_t>(o) * 1013u);
    norm += amp;
    amp *= 0.5f, f *= 2.0f;
  }
  return sum / norm * 1.4f;  // value noise sums sit well inside -1..1: spread them out
}

// Whole rows to each thread: every cell's answer depends only on its row's work, so the bytes are the same with
// any number of threads.
template <class F>
void rows(int n, int threads, F&& f) {
  const int T = std::min(threads, n / 16);
  if (T <= 1) {
    f(0, n);
    return;
  }
  std::vector<std::thread> ts;
  for (int t = 1; t < T; ++t) ts.emplace_back([&f, n, T, t] { f(n * t / T, n * (t + 1) / T); });
  f(0, n / T);
  for (std::thread& t : ts) t.join();
}

// ---- the carving (D3): one solver for the world's bones and for `terrain`
struct Solver {
  int n = 0;
  float cell = 0;
  std::vector<int32_t> q;       // heights, 1/1024 m
  std::vector<int32_t> cap;     // the most a cell may be (carving only lowers), or a huge number
  std::vector<float> U;         // how hard the land rises (the river's slope is U / (K sqrt(A)))
  std::vector<uint8_t> fixed;   // where water leaves (sea, the edge): heights held
  std::vector<int32_t> rcv;     // where each cell's water goes, -1 where it leaves
  std::vector<int32_t> order;   // every cell after the one its water goes to
  std::vector<uint32_t> area;   // cells draining through (itself included)
  std::vector<int32_t> next;    // this round's heights
  int32_t seaQ = 0;             // rivers end at the sea's surface, not its floor
  float invK = 1, talus = 0.65f;
  uint32_t seed = 1;
  int threads = 1;

  size_t N() const { return static_cast<size_t>(n) * static_cast<size_t>(n); }

  // Priority-Flood (Barnes 2014): from where water leaves, always the lowest way in first; ties by index
  void flood() {
    const size_t NN = N();
    rcv.assign(NN, -1);
    std::vector<uint8_t> seen(NN, 0);
    using Item = std::pair<int64_t, int32_t>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;
    for (size_t i = 0; i < NN; ++i)
      if (fixed[i]) heap.push({std::max(q[i], seaQ), static_cast<int32_t>(i)}), seen[i] = 1;
    while (!heap.empty()) {
      const auto [lv, i] = heap.top();
      heap.pop();
      const int x = i % n, z = i / n;
      for (int k = 0; k < 8; ++k) {
        const int qx = x + kDx[k], qz = z + kDz[k];
        if (qx < 0 || qz < 0 || qx >= n || qz >= n) continue;
        const size_t j = static_cast<size_t>(qz) * n + qx;
        if (seen[j]) continue;
        seen[j] = 1;
        rcv[j] = i;
        heap.push({std::max<int64_t>(q[j], lv), static_cast<int32_t>(j)});
      }
    }
  }
  // the steepest way down, with a small hashed lean (the same every round) so near-equal ways don't all go
  // diagonal; false if some cell has no way down (then the round floods instead)
  bool steepest() {
    rcv.assign(N(), -1);
    std::vector<uint8_t> pit(static_cast<size_t>(n), 0);
    rows(n, threads, [&](int z0, int z1) {
      for (int z = z0; z < z1; ++z)
        for (int x = 0; x < n; ++x) {
          const size_t i = static_cast<size_t>(z) * n + x;
          if (fixed[i]) continue;
          int best = -1;
          float bestS = 0;
          for (int k = 0; k < 8; ++k) {
            const int qx = x + kDx[k], qz = z + kDz[k];
            if (qx < 0 || qz < 0 || qx >= n || qz >= n) continue;
            const size_t j = static_cast<size_t>(qz) * n + qx;
            const int32_t hj = fixed[j] ? std::max(q[j], seaQ) : q[j];  // water leaving: its surface, not the sea's floor
            if (hj >= q[i]) continue;
            const float lean = 1.0f + 0.06f * (unit(hash3(static_cast<uint32_t>(i), static_cast<uint32_t>(k), seed)) - 0.5f);
            const float s = static_cast<float>(q[i] - hj) / kStep[k] * lean;
            if (s > bestS) bestS = s, best = static_cast<int>(j);
          }
          if (best < 0) pit[static_cast<size_t>(z)] = 1;
          rcv[i] = best;
        }
    });
    for (uint8_t p : pit)
      if (p) return false;
    return true;
  }
  // every cell after its receiver: out from where water leaves along the donors, in index order (no sort)
  void sortOut() {
    const size_t NN = N();
    std::vector<uint32_t> start(NN + 1, 0);
    for (size_t i = 0; i < NN; ++i)
      if (rcv[i] >= 0) ++start[static_cast<size_t>(rcv[i]) + 1];
    for (size_t i = 0; i < NN; ++i) start[i + 1] += start[i];
    std::vector<int32_t> donors(start[NN]);
    std::vector<uint32_t> fill(start.begin(), start.end() - 1);
    for (size_t i = 0; i < NN; ++i)
      if (rcv[i] >= 0) donors[fill[static_cast<size_t>(rcv[i])]++] = static_cast<int32_t>(i);
    order.clear();
    order.reserve(NN);
    for (size_t i = 0; i < NN; ++i)
      if (rcv[i] < 0) order.push_back(static_cast<int32_t>(i));
    for (size_t k = 0; k < order.size(); ++k) {
      const size_t i = static_cast<size_t>(order[k]);
      for (uint32_t d = start[i]; d < start[i + 1]; ++d) order.push_back(donors[d]);
    }
  }
  void gather() {
    area.assign(N(), 1);
    for (size_t k = order.size(); k-- > 0;) {
      const size_t i = static_cast<size_t>(order[k]);
      if (rcv[i] >= 0) area[static_cast<size_t>(rcv[i])] += area[i];
    }
  }
  // one pass up every river: each cell above its receiver by the gentler of the river's slope and loose rock's
  void climb() {
    next = q;
    const float cellArea = cell * cell;
    for (int32_t ii : order) {
      const size_t i = static_cast<size_t>(ii);
      if (fixed[i] || rcv[i] < 0) continue;
      const size_t r = static_cast<size_t>(rcv[i]);
      const int32_t hr = std::max(next[r], fixed[r] ? seaQ : next[r]);
      const int ri = static_cast<int>(r);
      const bool diag = (ri % n != ii % n) && (ri / n != ii / n);
      const float run = cell * (diag ? 1.41421356f : 1.0f);
      const float river = U[i] * invK / std::sqrt(static_cast<float>(area[i]) * cellArea);
      const float S = std::min(talus, river);
      const int32_t dq = std::max<int32_t>(1, static_cast<int32_t>(run * S * kQ + 0.5f));
      int32_t h = hr + dq;
      if (cap[i] < h) h = std::max(cap[i], hr + 1);
      next[i] = h;
    }
  }
  // The hillslope's half of the steady state, over every neighbour and not only the way down: no cell stands more
  // than loose rock's slope above any neighbour (from the lowest up, each lowered to its lowest neighbour plus the
  // talus rise; nothing is raised, so every cell keeps a way down). Then the ways down and areas are worked out again.
  void rest() {
    const size_t NN = N();
    using Item = std::pair<int32_t, int32_t>;
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> heap;
    for (size_t i = 0; i < NN; ++i) heap.push({q[i], static_cast<int32_t>(i)});
    std::vector<uint8_t> done(NN, 0);
    int32_t rise[8];
    for (int k = 0; k < 8; ++k) rise[k] = std::max<int32_t>(1, static_cast<int32_t>(cell * kStep[k] * talus * kQ));
    while (!heap.empty()) {
      const auto [v, ii] = heap.top();
      heap.pop();
      const size_t i = static_cast<size_t>(ii);
      if (done[i] || v != q[i]) continue;
      done[i] = 1;
      const int x = ii % n, z = ii / n;
      for (int k = 0; k < 8; ++k) {
        const int qx = x + kDx[k], qz = z + kDz[k];
        if (qx < 0 || qz < 0 || qx >= n || qz >= n) continue;
        const size_t j = static_cast<size_t>(qz) * n + qx;
        if (done[j] || fixed[j]) continue;
        const int32_t most = q[i] + rise[k];
        if (q[j] > most) q[j] = most, heap.push({most, static_cast<int32_t>(j)});
      }
    }
    if (!steepest()) flood();
    sortOut();
    gather();
  }
  void round(bool byFlood, bool damped) {
    if (byFlood || !steepest()) flood(), damped = false;  // a flooded round sets every height afresh
    sortOut();
    gather();
    climb();
    if (!damped) {
      q.swap(next);
      return;
    }
    for (size_t i = 0; i < q.size(); ++i) q[i] = static_cast<int32_t>((static_cast<int64_t>(q[i]) + next[i]) >> 1);
  }
};

int32_t toQ(float metres) { return static_cast<int32_t>(std::floor(metres * kQ + 0.5f)); }

// ---- plates and the shape they give (the uplift and where the sea is)
struct Plate {
  float cx, cz, vx, vz;
  bool land;
};
std::vector<Plate> makePlates(const LandRecipe& r) {
  std::vector<Plate> ps;
  const int P = std::max(r.plates, 2);
  const int landPlates = std::max(1, static_cast<int>(r.landShare * static_cast<float>(P) + 0.5f));
  const uint32_t s = r.seed * 7919u + 13u;
  for (int k = 0; k < P; ++k) {
    Plate p;
    p.cx = (unit(hash3(s, static_cast<uint32_t>(k), 1)) - 0.5f) * 0.9f * r.size;
    p.cz = (unit(hash3(s, static_cast<uint32_t>(k), 2)) - 0.5f) * 0.9f * r.size;
    const float a = unit(hash3(s, static_cast<uint32_t>(k), 3)) * 6.28318531f;
    p.vx = landmath::cosTurn(a), p.vz = landmath::sinTurn(a);
    p.land = k < landPlates;
    ps.push_back(p);
  }
  return ps;
}
// at world (px, pz): how hard the land rises, where it starts (below 0: the sea), and which plate
void shapeAt(const LandRecipe& r, const std::vector<Plate>& plates, float px, float pz, float& uplift, float& start, uint8_t& plate) {
  const float S = r.size;
  const uint32_t sd = r.seed * 31u + 5u;
  // plate edges wander (the distance warped by noise)
  const float wx = px + fbm(px / (S * 0.3f), pz / (S * 0.3f), sd) * (S * 0.25f);
  const float wz = pz + fbm(px / (S * 0.3f) + 5.2f, pz / (S * 0.3f) + 1.3f, sd) * (S * 0.25f);
  int a = 0, b = 1;
  float da = 1e30f, db = 1e30f;
  for (size_t k = 0; k < plates.size(); ++k) {
    const float dx = wx - plates[k].cx, dz = wz - plates[k].cz;
    const float d = std::sqrt(dx * dx + dz * dz);
    if (d < da) db = da, b = a, da = d, a = static_cast<int>(k);
    else if (d < db) db = d, b = static_cast<int>(k);
  }
  plate = static_cast<uint8_t>(a);
  const Plate& A = plates[static_cast<size_t>(a)];
  const Plate& B = plates[static_cast<size_t>(b)];
  // how hard they meet: their drifts along the line between them (> 0 pushing together)
  float ax = B.cx - A.cx, az = B.cz - A.cz;
  const float al = std::sqrt(ax * ax + az * az);
  if (al > 1e-6f) ax /= al, az /= al;
  const float meet = (A.vx - B.vx) * ax + (A.vz - B.vz) * az;
  const float t = (db - da) / (0.24f * S);
  const float near = t < 1 ? (1 - t * t) * (1 - t * t) : 0.0f;
  // the land's own slow rise, uneven (hills; rivers wander round them)
  const float base = A.land ? 3.0f * (1.0f + 0.9f * fbm(px / (S * 0.08f) + 9.1f, pz / (S * 0.08f) + 2.7f, sd)) : 0.0f;
  // ranges rise unevenly along their length: peaks and passes
  const float ridges = 0.45f + 1.1f * std::max(0.0f, 0.5f + fbm(px / (S * 0.06f) + 2.2f, pz / (S * 0.06f) + 6.6f, sd));
  float u = base + near * meet * 90.0f * r.mountains * ridges * (A.land || B.land ? 1.0f : 0.3f);
  if (meet < 0) u = base + near * meet * 10.0f;  // pulling apart: a rift
  // the land sinks into the open sea well inside the map's edge, along a wandering line
  const float edge = S * 0.47f - std::sqrt(px * px + pz * pz) + fbm(px / (S * 0.2f) + 1.7f, pz / (S * 0.2f) + 4.4f, sd) * S * 0.12f;
  const float square = std::min(std::min(px + S * 0.5f, S * 0.5f - px), std::min(pz + S * 0.5f, S * 0.5f - pz));
  const float edgeWidth = 0.08f * S;
  const float inland = clamp01(std::min(edge, square - edgeWidth * 0.5f) / edgeWidth);
  uplift = std::max(u, 0.0f) * inland;
  // the coast wanders: land plates stand high, sea plates low, with broad swells and bays in both
  const float swell = fbm(px / (S * 0.15f) + 3.7f, pz / (S * 0.15f) + 8.2f, sd) * 160.0f + fbm(px / (S * 0.04f), pz / (S * 0.04f), sd) * 30.0f;
  start = (A.land ? 60.0f : -120.0f) * inland + (1 - inland) * -300.0f + swell * inland;
}

void neighboursSlope(const Land& m, std::vector<float>& out, int threads) {
  out.assign(m.height.size(), 0);
  rows(m.n, threads, [&](int z0, int z1) {
    for (int z = z0; z < z1; ++z)
      for (int x = 0; x < m.n; ++x) out[m.at(x, z)] = m.slopeAt(x, z);
  });
}
}  // namespace

// ---- the cook's own maths
namespace landmath {
float sinTurn(float a) {
  const float tau = 6.28318531f, pi = 3.14159265f;
  float x = a - tau * std::floor(a / tau + 0.5f);  // -pi..pi
  if (x > pi * 0.5f) x = pi - x;
  if (x < -pi * 0.5f) x = -pi - x;
  const float x2 = x * x;  // Taylor to x^11 on -pi/2..pi/2: under 1e-7 off
  return x * (1 + x2 * (-1.0f / 6 + x2 * (1.0f / 120 + x2 * (-1.0f / 5040 + x2 * (1.0f / 362880 + x2 * (-1.0f / 39916800))))));
}
float cosTurn(float a) { return sinTurn(a + 1.57079633f); }
float tanDegrees(float d) {
  const float a = d * (3.14159265f / 180.0f);
  return sinTurn(a) / cosTurn(a);
}
}  // namespace landmath

// ---- the Land itself
Land::Land(int cells, float metres) : n(std::max(cells, 2)), size(metres), cell(metres / static_cast<float>(std::max(cells, 2) - 1)) {
  const size_t N = static_cast<size_t>(n) * n;
  height.assign(N, 0), water.assign(N, 0), flow.assign(N, cell * cell), down.assign(N, -1);
}
float Land::sample(const std::vector<float>& f, float x, float z) const {
  if (n < 2 || f.size() < static_cast<size_t>(n) * n) return 0;
  const float gx = std::clamp((x / size + 0.5f) * (n - 1), 0.0f, static_cast<float>(n - 1)),
              gz = std::clamp((z / size + 0.5f) * (n - 1), 0.0f, static_cast<float>(n - 1));
  const int x0 = std::min(static_cast<int>(gx), n - 2), z0 = std::min(static_cast<int>(gz), n - 2);
  const float tx = gx - x0, tz = gz - z0;
  return lerp(lerp(f[at(x0, z0)], f[at(x0 + 1, z0)], tx), lerp(f[at(x0, z0 + 1)], f[at(x0 + 1, z0 + 1)], tx), tz);
}
float Land::heightAt(float x, float z) const { return sample(height, x, z); }
Vec3 Land::normalAt(float x, float z) const {
  const float e = cell;
  const float hx = heightAt(x + e, z) - heightAt(x - e, z), hz = heightAt(x, z + e) - heightAt(x, z - e);
  return normalize(Vec3{-hx, 2 * e, -hz});
}
uint8_t Land::groundAt(float x, float z) const {
  if (ground.empty()) return kGrass;
  const int gx = std::clamp(static_cast<int>(std::lround((x / size + 0.5f) * (n - 1))), 0, n - 1),
            gz = std::clamp(static_cast<int>(std::lround((z / size + 0.5f) * (n - 1))), 0, n - 1);
  return ground[at(gx, gz)];
}
float Land::slopeAt(int x, int z) const {
  float s = 0;
  const float h0 = height[at(x, z)];
  for (int k = 0; k < 8; ++k) {
    const int qx = x + kDx[k], qz = z + kDz[k];
    if (qx < 0 || qz < 0 || qx >= n || qz >= n) continue;
    s = std::max(s, std::fabs(h0 - height[at(qx, qz)]) / (kStep[k] * cell));
  }
  return s;
}
float Land::lowest() const { return height.empty() ? 0 : *std::min_element(height.begin(), height.end()); }
float Land::highest() const { return height.empty() ? 0 : *std::max_element(height.begin(), height.end()); }
Mesh Land::toMesh(int step) const {
  step = std::max(1, step);
  const int cells = (n - 1) / step;
  Mesh m = shapes::heightfield({size, size}, cells, cells, [&](float x, float z) { return heightAt(x, z); });
  for (size_t i = 0; i < m.positions.size(); ++i) m.normals[i] = normalAt(m.positions[i].x, m.positions[i].z);
  return m;
}
uint64_t Land::fingerprint() const {
  uint64_t h = 1469598103934665603ull;
  auto eat = [&](const void* p, size_t bytes) {
    const unsigned char* c = static_cast<const unsigned char*>(p);
    for (size_t i = 0; i < bytes; ++i) h = (h ^ c[i]) * 1099511628211ull;
  };
  eat(&n, sizeof n);
  for (const std::vector<float>* f : {&height, &water, &flow, &rain, &warmth, &forest}) eat(f->data(), f->size() * sizeof(float));
  eat(ground.data(), ground.size());
  eat(plate.data(), plate.size());
  eat(down.data(), down.size() * sizeof(int));
  return h;
}

// ---- carving a land that has its shape already (`terrain`)
void carveLand(Land& land, const Carve& c) {
  const int n = land.n;
  if (n < 4) return;
  const size_t N = static_cast<size_t>(n) * n;
  Solver s;
  s.n = n, s.cell = land.cell, s.threads = std::max(1, c.threads), s.seed = 977;
  s.talus = landmath::tanDegrees(c.talusDegrees);
  s.q.resize(N), s.cap.resize(N), s.fixed.assign(N, 0);
  for (size_t i = 0; i < N; ++i) s.q[i] = s.cap[i] = toQ(land.height[i]);
  s.seaQ = c.sea > -1e29f ? toQ(c.sea) : INT32_MIN / 2;
  bool any = false;
  for (int z = 0; z < n; ++z)
    for (int x = 0; x < n; ++x) {
      const size_t i = land.at(x, z);
      const bool edge = x == 0 || z == 0 || x == n - 1 || z == n - 1;
      if ((c.edges && edge) || land.height[i] <= c.sea) s.fixed[i] = 1, any = true;
    }
  if (!any)
    for (int z = 0; z < n; ++z)
      for (int x = 0; x < n; ++x)
        if (x == 0 || z == 0 || x == n - 1 || z == n - 1) s.fixed[land.at(x, z)] = 1;
  // the river's slope: 12 / sqrt(A) at the usual rain (valley floors of a few in a hundred over a kilometre)
  s.U.assign(N, 12.0f);
  s.invK = 1.0f / std::max(c.rain, 0.05f);
  const int R = std::max(c.rounds, 1);
  for (int k = 0; k < R; ++k) s.round(k == 0, k + 1 < R);
  s.rest();
  // the land is the carved surface, except in hollows: there the water stands (a lake at the routing surface) and
  // the land under it keeps its own shape, so carving never raises anything
  land.water.resize(N);
  for (size_t i = 0; i < N; ++i) {
    land.height[i] = static_cast<float>(std::min(s.q[i], s.cap[i])) / kQ;
    land.water[i] = static_cast<float>(s.q[i]) / kQ;
  }
  land.down = s.rcv;
  land.flow.resize(N);
  for (size_t i = 0; i < N; ++i) land.flow[i] = static_cast<float>(s.area[i]) * land.cell * land.cell;
}

// ---- cooking a world
Land cookLand(const LandRecipe& r) {
  Land m;
  m.n = std::max(r.cells, 9);
  m.size = r.size;
  m.cell = r.size / static_cast<float>(m.n - 1);
  const int n = m.n, T = std::max(1, r.threads);
  const size_t N = static_cast<size_t>(n) * n;
  const std::vector<Plate> plates = makePlates(r);

  // the sizes, coarse to fine: halve while the grid allows and stays at 129 or more
  std::vector<int> sizes{n};
  while ((sizes.back() - 1) % 2 == 0 && (sizes.back() - 1) / 2 + 1 >= 129) sizes.push_back((sizes.back() - 1) / 2 + 1);
  std::reverse(sizes.begin(), sizes.end());

  Solver s;
  s.threads = T, s.seed = r.seed * 2654435761u + 7u, s.seaQ = 0;
  s.talus = landmath::tanDegrees(33.0f);
  s.invK = 1.0f / 0.6f;  // K: rivers' power to cut (the old cook's 0.6, now in metres)
  std::vector<float> start;
  float uScale = 1;
  for (size_t level = 0; level < sizes.size(); ++level) {
    const int nl = sizes[level];
    const size_t NL = static_cast<size_t>(nl) * nl;
    const float cellL = r.size / static_cast<float>(nl - 1);
    // this size's uplift and sea, worked out afresh (not blurred up from the coarser)
    std::vector<float> U(NL);
    start.assign(NL, 0);
    std::vector<uint8_t> plate(NL);
    rows(nl, T, [&](int z0, int z1) {
      for (int z = z0; z < z1; ++z)
        for (int x = 0; x < nl; ++x) {
          const size_t i = static_cast<size_t>(z) * nl + x;
          const float px = (static_cast<float>(x) / static_cast<float>(nl - 1) - 0.5f) * r.size;
          const float pz = (static_cast<float>(z) / static_cast<float>(nl - 1) - 0.5f) * r.size;
          shapeAt(r, plates, px, pz, U[i], start[i], plate[i]);
        }
    });
    // heights: the coarser answer brought up (exact whole-number averages), or where the land starts
    std::vector<int32_t> q(NL);
    if (level == 0) {
      for (size_t i = 0; i < NL; ++i) q[i] = toQ(start[i]);
    } else {
      const int nc = sizes[level - 1];
      const std::vector<int32_t>& c = s.q;
      rows(nl, T, [&](int z0, int z1) {
        for (int z = z0; z < z1; ++z)
          for (int x = 0; x < nl; ++x) {
            const int cx = x >> 1, cz = z >> 1, ox = x & 1, oz = z & 1;
            auto C = [&](int a, int b) { return static_cast<int64_t>(c[static_cast<size_t>(std::min(cz + b, nc - 1)) * nc + std::min(cx + a, nc - 1)]); };
            int64_t v;
            if (!ox && !oz) v = C(0, 0);
            else if (ox && !oz) v = (C(0, 0) + C(1, 0)) >> 1;
            else if (!ox && oz) v = (C(0, 0) + C(0, 1)) >> 1;
            else v = (C(0, 0) + C(1, 0) + C(0, 1) + C(1, 1)) >> 2;
            q[static_cast<size_t>(z) * nl + x] = static_cast<int32_t>(v);
          }
      });
    }
    s.n = nl, s.cell = cellL;
    s.U = std::move(U);
    s.fixed.assign(NL, 0);
    s.cap.assign(NL, INT32_MAX / 2);
    for (int z = 0; z < nl; ++z)
      for (int x = 0; x < nl; ++x) {
        const size_t i = static_cast<size_t>(z) * nl + x;
        // the sea: where the crust, lifted for as long as the old cook's 40 ages, still stands below sea level
        const float lifted = start[i] + 40.0f * s.U[i];
        if (lifted <= 0 || x == 0 || z == 0 || x == nl - 1 || z == nl - 1) s.fixed[i] = 1, q[i] = toQ(std::min(lifted, -1.0f));
      }
    s.q = std::move(q);
    const std::vector<float> rawU = s.U;
    for (float& u : s.U) u *= uScale;
    // rounds: many at the first size (it settles from nothing), a few at each finer one (it starts nearly settled)
    const int R = level == 0 ? 40 : 6;
    for (int k = 0; k < R; ++k) s.round(k == 0, k + 1 < R || level + 1 < sizes.size());
    if (level == 0) {
      // the peak height (TERRAIN 4.2): heights grow with the uplift (n = 1), so rescaling it hits a chosen peak;
      // loose rock's slope caps them, so it is tried three times (the same three every time)
      const float target = (500.0f + 400.0f * unit(hash3(r.seed, 77, 5))) * r.mountains;
      for (int it = 0; it < 3 && target > 0; ++it) {
        int32_t peak = 1;
        for (int32_t v : s.q) peak = std::max(peak, v);
        const float f = std::clamp(target * kQ / static_cast<float>(peak), 0.5f, 4.0f);
        uScale = std::clamp(uScale * f, 0.05f, 30.0f);
        for (size_t i = 0; i < NL; ++i) s.U[i] = rawU[i] * uScale;
        for (int k = 0; k < 16; ++k) s.round(false, k + 1 < 16 || level + 1 < sizes.size());
      }
    }
    if (level + 1 == sizes.size()) m.plate = std::move(plate);
  }
  // the sea's floor rises gently to the shore (a shelf at about 14 degrees at most), not a wall under the beach:
  // from the highest down, each sea cell lifted to no deeper than a shelf below every neighbour (ties by index)
  {
    using Item = std::pair<int32_t, int32_t>;
    std::priority_queue<Item> heap;
    for (size_t i = 0; i < N; ++i) heap.push({s.q[i], -static_cast<int32_t>(i)});
    std::vector<uint8_t> done(N, 0);
    while (!heap.empty()) {
      const auto [v, mi] = heap.top();
      heap.pop();
      const size_t i = static_cast<size_t>(-mi);
      if (done[i] || v != s.q[i]) continue;
      done[i] = 1;
      const int x = static_cast<int>(i) % n, z = static_cast<int>(i) / n;
      for (int d = 0; d < 8; ++d) {
        const int qx = x + kDx[d], qz = z + kDz[d];
        if (qx < 0 || qz < 0 || qx >= n || qz >= n) continue;
        const size_t j = static_cast<size_t>(qz) * n + qx;
        if (done[j] || !s.fixed[j]) continue;
        const float run = m.cell * kStep[d] * kQ;
        const int32_t shelf = std::min(std::max(s.q[i] - static_cast<int32_t>(run * 0.7f), std::min(s.q[i], 0) - static_cast<int32_t>(run * 0.25f)), static_cast<int32_t>(-kQ));
        if (shelf > s.q[j]) s.q[j] = shelf, heap.push({shelf, -static_cast<int32_t>(j)});
      }
    }
  }

  s.rest();  // after the shelf: the shore rests on the sea's floor, not on its surface

  // the bones are done: heights, where water goes, how much passes
  m.height.resize(N);
  for (size_t i = 0; i < N; ++i) m.height[i] = static_cast<float>(s.q[i]) / kQ;
  m.down.assign(s.rcv.begin(), s.rcv.end());
  m.flow.resize(N);
  for (size_t i = 0; i < N; ++i) m.flow[i] = static_cast<float>(s.area[i]) * m.cell * m.cell;
  // water: the sea's surface over the sea (every hollow drains: lakes come with WL4)
  m.water = m.height;
  for (size_t i = 0; i < N; ++i)
    if (m.height[i] <= 0) m.water[i] = 0;

  // climate: warmth by height and by north; rain from wet air, wrung out on the climb
  m.warmth.assign(N, 0), m.rain.assign(N, 0);
  const float windX = landmath::cosTurn(r.wind), windZ = landmath::sinTurn(r.wind);  // the way the air moves
  std::vector<float> key(N);
  for (int z = 0; z < n; ++z)
    for (int x = 0; x < n; ++x) {
      const Vec2 p = m.place(x, z);
      key[m.at(x, z)] = p.x * windX + p.y * windZ;
    }
  std::vector<int> byWind(N);
  for (size_t i = 0; i < N; ++i) byWind[i] = static_cast<int>(i);
  std::sort(byWind.begin(), byWind.end(), [&](int a, int b) { return key[static_cast<size_t>(a)] < key[static_cast<size_t>(b)] || (key[static_cast<size_t>(a)] == key[static_cast<size_t>(b)] && a < b); });
  std::vector<float> wet(N, 1);
  const std::vector<float>& h = m.height;
  for (int i : byWind) {
    const size_t si = static_cast<size_t>(i);
    const int x = i % n, z = i / n;
    const int ux = static_cast<int>(std::floor(static_cast<float>(x) - windX + 0.5f)), uz = static_cast<int>(std::floor(static_cast<float>(z) - windZ + 0.5f));
    const bool edge = ux < 0 || uz < 0 || ux >= n || uz >= n;
    const float up = edge ? 1.0f : wet[m.at(ux, uz)];
    const float hUp = edge ? 0.0f : std::max(m.water[m.at(ux, uz)], 0.0f);
    const float here = std::max(m.water[si], 0.0f);
    if (h[si] <= 0) {  // over water: the air takes up more
      wet[si] = std::min(1.0f, up + 0.08f);
      m.rain[si] = 0.04f * wet[si];
    } else {
      const float climb = std::max(0.0f, here - hUp);
      const float rr = std::min(up, up * (0.012f + climb / 250.0f));
      m.rain[si] = rr;
      wet[si] = std::min(1.0f, up - rr * 0.6f + 0.006f);  // the land breathes a little back (plants, lakes)
    }
    m.warmth[si] = r.warmth - 6.5f * here / 1000.0f - 8.0f * (m.place(x, z).y / r.size);
  }
  // the air mixes sideways as it goes: no stripes from one line of air to the next
  for (int pass = 0; pass < 4; ++pass) {
    std::vector<float> r2 = m.rain;
    rows(n, T, [&](int z0, int z1) {
      for (int z = std::max(z0, 1); z < std::min(z1, n - 1); ++z)
        for (int x = 1; x < n - 1; ++x) {
          float sum = 0;
          for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) sum += m.rain[m.at(x + dx, z + dz)];
          r2[m.at(x, z)] = sum / 9;
        }
    });
    m.rain.swap(r2);
  }
  // in 0..1 against the wettest tenth of the land
  float most = 1e-6f;
  std::vector<float> landRain;
  for (size_t i = 0; i < N; ++i)
    if (h[i] > 0) landRain.push_back(m.rain[i]);
  if (!landRain.empty()) {
    std::nth_element(landRain.begin(), landRain.begin() + static_cast<long>(landRain.size() * 9 / 10), landRain.end());
    most = std::max(landRain[landRain.size() * 9 / 10], 1e-6f);
  }
  for (float& v : m.rain) v = std::clamp(v / most, 0.0f, 1.0f);

  // the ground, and the forest
  std::vector<float> slope;
  neighboursSlope(m, slope, T);
  m.ground.assign(N, Land::kGrass), m.forest.assign(N, 0);
  rows(n, T, [&](int z0, int z1) {
    for (int z = z0; z < z1; ++z)
      for (int x = 0; x < n; ++x) {
        const size_t i = m.at(x, z);
        const float sl = slope[i], Tm = m.warmth[i];
        uint8_t g;
        if (h[i] <= 0) g = Land::kSea;
        else if (m.water[i] > h[i] + 0.5f) g = Land::kLake;
        else {
          bool shore = false;
          for (int k = 0; k < 8 && h[i] < 6; ++k) {
            const int qx = x + kDx[k] * 2, qz = z + kDz[k] * 2;
            if (qx >= 0 && qz >= 0 && qx < n && qz < n && h[m.at(qx, qz)] <= 0) shore = true;
          }
          const float grow = smoothEdge(0.12f, 0.35f, m.rain[i]) * smoothEdge(1.0f, 6.0f, Tm) * (1 - smoothEdge(0.5f, 0.68f, sl));
          m.forest[i] = grow;
          if (shore) g = Land::kSand;
          else if (Tm < -1) g = Land::kSnow;
          else if ((sl > 0.62f && h[i] > 250) || sl > 0.69f || Tm < 1) g = Land::kRock;  // bare where high and steep
          else if (grow > 0.35f) g = Land::kForest;
          else g = Land::kGrass;
        }
        if (g != Land::kForest && g != Land::kGrass) m.forest[i] = 0;
        m.ground[i] = g;
      }
  });
  return m;
}

}  // namespace loop
