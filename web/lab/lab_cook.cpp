// The phone lab's world cook (WG1, docs/LAB.md): today's `generateWorld`, alone in a small WebAssembly module so
// the lab can time it on the phone at 257, 513 and 1025 cells, in one worker and in four at once. It returns a
// checksum of the land, so the lab (and tests/lab_cook_test.cpp) can see every machine made the same bytes.
#include <cstdint>
#include <cstring>

#include "engine/geometry/world_gen.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define LAB_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define LAB_EXPORT
#endif

namespace {
uint32_t fnv(uint32_t h, const void* p, size_t n) {
  const auto* b = static_cast<const uint8_t*>(p);
  for (size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 16777619u;
  return h;
}
}  // namespace

extern "C" LAB_EXPORT uint32_t lab_cook(int cells, uint32_t seed) {
  loop::WorldSettings s;
  s.cells = cells;
  s.seed = seed;
  const loop::WorldMap m = loop::generateWorld(s);
  uint32_t h = 2166136261u;
  h = fnv(h, m.height.data(), m.height.size() * sizeof(float));
  h = fnv(h, m.ground.data(), m.ground.size());
  return h;
}
