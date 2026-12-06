#pragma once
// The unwrap (docs/HUMAN.md, part 5): a surface laid flat, the way a modeller
// lays out a character before painting it. Every corner of every face gets a
// place on a flat sheet, in metres, so a pattern drawn on the sheet lies on the
// surface at its true size and goes wherever the surface goes when it bends.
//
// How: the faces are split into islands (a sleeve, a trouser leg, a glove, the
// head). Each island is opened along seams placed where they are least seen (a
// modeller's: inside the arms and legs, down the back, the back of the head):
// its openings joined to each other, and a seam run from the opening to each
// tip (a fingertip, the toes), so a tube or a sock lies flat. The opened island
// is laid flat keeping its angles (least-squares conformal), then relaxed to
// keep its lengths too (as rigid as possible), so a square on the sheet is a
// square on the skin, the same size on an arm as on the chest. The islands are
// laid side by side, never on each other, so one painted picture could cover
// the whole body later.
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "engine/geometry/edit_mesh.h"

namespace loop {

// How one island is opened.
struct UnwrapIsland {
  // Seams prefer edges whose surface faces this way (inside an arm: toward the body); none: the shortest way.
  Vec3 hide{0};
  // A tube with two or more openings (a sleeve): seams join every opening to the largest.
  bool joinOpenings = false;
  // Points a seam runs to, each from the largest opening (or the seams so far) along the hidden side.
  std::vector<uint32_t> tips;
  // Seams laid by hand, as edges (point, point); an edge that is not inside the island is left alone.
  std::vector<std::pair<uint32_t, uint32_t>> cuts;
  // Where it is seen most (the face, on a head): there its lengths are kept `care` times more firmly, so what an
  // island cannot keep (a ball cannot lie flat) goes where it is seen least.
  Vec3 show{0};
  float care = 1;
};

// How flat it came out, for tests and the editor.
struct UnwrapReport {
  int islands = 0;
  int triangles = 0;
  int turned = 0;     // triangles laid face down (folded over): 0 is right
  float even = 0;     // the share of the surface (by area) whose lengths are kept within 20% either way
  float scale = 0;    // the sheet's area over the surface's: 1 is true size
};

// Lays `m`'s faces flat: face f is in island `islandOf[f]` (a face with a number below 0 is left as it is), each
// island opened as `how` says (an island it does not name: no seams but its own edges). Every corner of an
// island's faces gets its place in metres; islands are laid side by side `gap` apart. "" when done, else why.
std::string unwrap(EditMesh& m, const std::vector<int>& islandOf, const std::map<int, UnwrapIsland>& how, float gap = 0.02f,
                   UnwrapReport* report = nullptr);

}  // namespace loop
