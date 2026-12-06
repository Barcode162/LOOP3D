#pragma once
// Refining a surface onto its sculpt (docs/HUMAN.md, part 5): more triangles only where the shape has detail,
// the way a modeller adds loops round a nose and a mouth and leaves a cheek alone. Each edge whose middle sits
// further from the sculpt than `tolerance` is split, the new point pressed onto the sculpt; a triangle split
// on an edge that is not its longest has its longest split too (longest-edge bisection), so no triangle ever
// gets thin. A point keeps what both ends of its edge had: the place on the unwrap, the bones' pulls, and the
// sculpt's own facing. Rounds repeat until nothing is left to split or `rounds` is reached.
//
// The two sides come out mirror images: every choice is made on the left (x below 0) from places alone, so
// an edge and its twin, and a seam's two copies, are always split alike.
#include <functional>

#include "engine/geometry/mesh.h"

namespace loop {

struct RefineOptions {
  float tolerance = 1e-4f;   // metres: an edge's middle this far from the sculpt is split
  float shortest = 1.2e-3f;  // metres: an edge this short is never split
  float longest = 0;         // metres: in the region, an edge this long is split anyway (0: never)
  float onSurface = 2e-4f;   // metres: a point further than this from the sculpt was placed, not pressed (a
                             // lid's edge on the eye, the line where the lips meet), and its edges stay whole
  int rounds = 3;
  size_t mostTriangles = 0;  // stop before the mesh has more than this (0: no limit)
};

// Refines `m` (a triangle mesh, its points on `field`'s surface where it is below 0 inside) where `where` says,
// in place; the splitting that keeps triangles well shaped may reach a little past it, never to a point `keep`
// says stays as it is. Returns the triangles added. `field` must be a mirror image across x = 0.
size_t refineOnto(Mesh& m, const std::function<float(Vec3)>& field, const std::function<bool(Vec3)>& where,
                  const std::function<bool(Vec3)>& keep, const RefineOptions& o = {});

}  // namespace loop
