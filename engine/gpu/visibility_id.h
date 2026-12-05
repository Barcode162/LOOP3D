#pragma once
// The visibility picture's ID (WG3, docs/TERRAIN.md 6.1): what each pixel shows, written by the visibility pass and
// read by the lighting (resolve), frame blending and anything that picks. Two 32-bit numbers a pixel:
//   x: the kind (top 3 bits) and, below it, the thing's number + 1 (0: nothing here, the sky)
//   y: for a cluster, its cluster << 7 | its triangle (other kinds keep their own payload here)
// Kinds let pixels that are not clusters skip the triangle work: land needs no triangle (its position comes from
// depth, its normal from the ground cache), grass packs its shading into y. Pure numbers (no WebGPU), so the C++
// side, the shaders (kVisIdWgsl) and tests/visibility_id_test.cpp all read the same rules.
#include <cstdint>

namespace loop::gpu {

enum class VisKind : uint32_t { kCluster = 0, kLand = 1, kGrass = 2, kScatter = 3, kImpostor = 4 };  // 5..7 spare

constexpr uint32_t kVisKindShift = 29;
constexpr uint32_t kVisThingMask = (1u << kVisKindShift) - 1u;  // things numbered up to 536 870 910

constexpr uint32_t visX(VisKind kind, uint32_t thing) { return (static_cast<uint32_t>(kind) << kVisKindShift) | ((thing + 1u) & kVisThingMask); }
constexpr VisKind visKind(uint32_t x) { return static_cast<VisKind>(x >> kVisKindShift); }
constexpr bool visEmpty(uint32_t x) { return (x & kVisThingMask) == 0; }
constexpr uint32_t visThing(uint32_t x) { return (x & kVisThingMask) - 1u; }  // only when not empty

// The same rules for the shaders (prepended to every module that reads or writes the visibility picture).
inline const char* kVisIdWgsl = R"(
const VIS_CLUSTER : u32 = 0u;
const VIS_LAND : u32 = 1u;
const VIS_GRASS : u32 = 2u;
const VIS_SCATTER : u32 = 3u;
const VIS_IMPOSTOR : u32 = 4u;
const VIS_KIND_SHIFT : u32 = 29u;
const VIS_THING_MASK : u32 = 0x1FFFFFFFu;
fn visX(kind : u32, thing : u32) -> u32 { return (kind << VIS_KIND_SHIFT) | ((thing + 1u) & VIS_THING_MASK); }
fn visKind(x : u32) -> u32 { return x >> VIS_KIND_SHIFT; }
fn visEmpty(x : u32) -> bool { return (x & VIS_THING_MASK) == 0u; }
fn visThing(x : u32) -> u32 { return (x & VIS_THING_MASK) - 1u; }
)";

}  // namespace loop::gpu
