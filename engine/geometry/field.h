#pragma once
// A surface from a distance field: the place where f(p) is 0 (f below 0
// inside, above 0 outside), made into a mesh. This is how a shape written as
// rounded pieces melting into one another (a body, a rock, a sculpt) becomes
// one closed surface with no seams.
//
// Surface nets on a grid of `cell`: one point in each cell the surface passes
// through, at the middle of where it crosses the cell's edges, then slid onto
// the surface along the field's slope; across every edge the surface crosses,
// the four cells round it make a quad. Only the grid's blocks near the surface
// are visited (a block whose middle is farther from the surface than its own
// size can't hold any), so the work follows the surface's area, not the box's
// volume: a whole body at 4 mm is under half a second.
#include <functional>

#include "engine/core/math.h"
#include "engine/geometry/mesh.h"

namespace loop {

struct FieldOptions {
  float cell = 0.004f;  // the grid's spacing (metres): the smallest thing it can tell apart is about two cells
  // How much faster f may change than the distance it stands for (1 for a true distance; a little more where
  // pieces are squashed or melted together). Larger visits more blocks, never fewer than it needs.
  float steepest = 1.0f;
  int settle = 2;  // steps sliding each point onto the surface along the slope (0: where the edges say)
};

// The surface of f inside `box`, its normals along the field's slope. Closed wherever the surface stays inside the box.
Mesh meshField(const std::function<float(Vec3)>& f, const AABB& box, const FieldOptions& o = {});

}  // namespace loop
