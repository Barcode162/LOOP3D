// One Land (WL1, engine/geometry/land.h): the carving's laws, and the same bytes every time.
#include <cmath>

#include "engine/geometry/land.h"
#include "tests/test.h"

using namespace loop;

namespace {
LandRecipe recipe(int cells, uint32_t seed, int threads = 1) {
  LandRecipe r;
  r.cells = cells, r.seed = seed, r.threads = threads;
  return r;
}
const Land& land129() {
  static Land m = cookLand(recipe(129, 1));
  return m;
}
}  // namespace

TEST(land_same_bytes_with_any_threads) {
  // whole rows to each thread: 1, 3 and 8 threads make the same land, to the byte
  const uint64_t one = cookLand(recipe(257, 2, 1)).fingerprint();
  CHECK(cookLand(recipe(257, 2, 3)).fingerprint() == one);
  CHECK(cookLand(recipe(257, 2, 8)).fingerprint() == one);
  CHECK(cookLand(recipe(257, 2, 1)).fingerprint() == one);  // and again: nothing left over from the last cook
}

TEST(land_fingerprint_is_the_same_on_every_machine) {
  // The island of seed 1 at 129 cells, as every machine cooks it (native here; WebAssembly in tools/land_bytes.sh,
  // WG2). A change to the cook changes this number: change it on purpose, and say so in the log.
  const uint64_t fp = land129().fingerprint();
  std::printf("    fingerprint %016llx\n", static_cast<unsigned long long>(fp));
  CHECK(fp == 0x456b6cd8e20c4730ull);
}

TEST(land_heights_are_whole_1024ths) {
  const Land& m = land129();
  int off = 0;
  for (float h : m.height) {
    const double q = static_cast<double>(h) * 1024.0;
    if (q != std::floor(q)) ++off;
  }
  CHECK(off == 0);
}

TEST(land_rivers_settle) {
  // the steady state: every cell of land stands above the one its water goes to (always downhill), and by no more
  // than loose rock's slope (33 degrees) allows
  const Land& m = land129();
  const float talus = landmath::tanDegrees(33.0f);
  int uphill = 0, steep = 0, land = 0;
  for (int z = 0; z < m.n; ++z)
    for (int x = 0; x < m.n; ++x) {
      const size_t i = m.at(x, z);
      const int d = m.down[i];
      if (d < 0 || m.height[i] <= 0) continue;
      ++land;
      const float below = m.height[static_cast<size_t>(d)] > 0 ? m.height[static_cast<size_t>(d)] : 0.0f;  // the sea's surface
      const bool diag = (d % m.n != x) && (d / m.n != z);
      const float run = m.cell * (diag ? 1.41421356f : 1.0f);
      if (m.height[i] <= below) ++uphill;
      if (m.height[i] - below > run * talus + 1.0f / 512) ++steep;
    }
  CHECK(land > 1000);
  CHECK(uphill == 0);
  CHECK(steep == 0);
}

TEST(land_more_water_gentler_slope) {
  // stream power: where more water passes, the river runs gentler (slope against drainage area falls)
  const Land& m = land129();
  double hillS = 0, riverS = 0;
  int hills = 0, rivers = 0;
  for (int z = 0; z < m.n; ++z)
    for (int x = 0; x < m.n; ++x) {
      const size_t i = m.at(x, z);
      const int d = m.down[i];
      if (d < 0 || m.height[i] <= 1) continue;
      const float cells = m.flow[i] / (m.cell * m.cell);
      const float s = (m.height[i] - std::max(m.height[static_cast<size_t>(d)], 0.0f)) / m.cell;
      if (cells <= 2) hillS += s, ++hills;
      if (cells >= 100) riverS += s, ++rivers;
    }
  CHECK(hills > 100 && rivers > 20);
  std::printf("    slope: hillsides %.3f, rivers %.3f\n", hillS / hills, riverS / rivers);
  CHECK(riverS / rivers < 0.5 * hillS / hills);
}

TEST(land_peaks_follow_the_mountains_setting) {
  LandRecipe low = recipe(129, 5), high = recipe(129, 5);
  low.mountains = 0.5f;
  const float a = cookLand(low).highest(), b = cookLand(high).highest();
  std::printf("    peaks: mountains 0.5 %.0f m, 1 %.0f m\n", a, b);
  CHECK(a < 0.8f * b);
}

TEST(land_own_maths_matches_the_c_library) {
  // the cook's sin, cos and tan are its own (the same bits everywhere); they agree with the C library's closely
  float worst = 0;
  for (int k = -400; k <= 400; ++k) {
    const float a = static_cast<float>(k) * 0.05f;
    worst = std::max(worst, std::fabs(landmath::sinTurn(a) - std::sin(a)));
    worst = std::max(worst, std::fabs(landmath::cosTurn(a) - std::cos(a)));
  }
  CHECK(worst < 2e-6f);
  CHECK_NEAR(landmath::tanDegrees(33.0f), std::tan(33.0 * 3.14159265358979 / 180), 1e-5);
}

TEST(land_carving_holds_water_in_hollows) {
  // a bowl: carving lowers nothing into it and raises nothing; the water stands in it to the rim's level
  Land m(65, 640);
  for (int z = 0; z < m.n; ++z)
    for (int x = 0; x < m.n; ++x) {
      const float dx = static_cast<float>(x - 32), dz = static_cast<float>(z - 32);
      const float r = std::sqrt(dx * dx + dz * dz);
      m.height[m.at(x, z)] = r < 12 ? 20 + r * 0.5f : 26 + (r - 12) * 0.2f;  // a bowl, rising outward
    }
  // a ring wall round the bowl, so it holds water
  for (int z = 0; z < m.n; ++z)
    for (int x = 0; x < m.n; ++x) {
      const float dx = static_cast<float>(x - 32), dz = static_cast<float>(z - 32);
      const float r = std::sqrt(dx * dx + dz * dz);
      if (r > 12 && r < 16) m.height[m.at(x, z)] += 8;
    }
  const Land before = m;
  carveLand(m, Carve{});
  int raised = 0;
  for (size_t i = 0; i < m.height.size(); ++i)
    if (m.height[i] > before.height[i] + 1e-3f) ++raised;
  CHECK(raised == 0);
  const size_t mid = m.at(32, 32);
  CHECK(m.water[mid] > m.height[mid] + 1);  // a lake in the bowl
}
