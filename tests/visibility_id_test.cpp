// WG3: the visibility picture's ID names the kind in its top 3 bits; the C++ and shader rules agree.
#include <string>

#include "engine/gpu/visibility_id.h"
#include "tests/test.h"

using namespace loop::gpu;

TEST(visibility_id_kind_and_thing_round_trip) {
  for (VisKind k : {VisKind::kCluster, VisKind::kLand, VisKind::kGrass, VisKind::kScatter, VisKind::kImpostor}) {
    for (uint32_t thing : {0u, 1u, 12345u, kVisThingMask - 1u}) {
      const uint32_t x = visX(k, thing);
      CHECK(visKind(x) == k);
      CHECK(!visEmpty(x));
      CHECK(visThing(x) == thing);
    }
  }
  CHECK(visEmpty(0));  // the cleared picture: nothing, the sky
  // a cluster's ID is the number it was before kinds existed (copy + 1): old readers stay right
  CHECK(visX(VisKind::kCluster, 41) == 42);
}

TEST(visibility_id_shader_rules_match) {
  const std::string w = kVisIdWgsl;
  auto has = [&](const std::string& s) { return w.find(s) != std::string::npos; };
  CHECK(has("VIS_KIND_SHIFT : u32 = " + std::to_string(kVisKindShift) + "u"));
  CHECK(has("VIS_LAND : u32 = " + std::to_string(static_cast<uint32_t>(VisKind::kLand)) + "u"));
  CHECK(has("VIS_GRASS : u32 = " + std::to_string(static_cast<uint32_t>(VisKind::kGrass)) + "u"));
  CHECK(has("VIS_SCATTER : u32 = " + std::to_string(static_cast<uint32_t>(VisKind::kScatter)) + "u"));
  CHECK(has("VIS_IMPOSTOR : u32 = " + std::to_string(static_cast<uint32_t>(VisKind::kImpostor)) + "u"));
  CHECK(has("VIS_THING_MASK : u32 = 0x1FFFFFFFu") && kVisThingMask == 0x1FFFFFFFu);
}
