#pragma once
// Hair (docs/HUMAN.md, part 6): grown from a groom, the way a groomer works on a real head and a character
// artist lays hair cards. Roots are spread over the scalp (where the hair layer covers the head), thinning
// at the hairline. From each root a clump of strands grows in steps: it leaves the scalp at a slant, follows
// the groom's flow (combed back over the top, down at the sides and the nape), sags a little, and never goes
// into the head: each clump keeps to its own height over the scalp, so clumps lie in layers and the hair has
// volume. Each clump is a narrow ribbon that tapers to its tip, lying along the head; its facing is turned
// across its width as a strand's round surface turns, so a lamp makes the band of shine that runs across
// hair (the highlight real hair has), with no special shading. Under the clumps, the hair layer's thin cap
// keeps the scalp from showing between them.
#include <functional>

#include "engine/anim/anim.h"
#include "engine/geometry/mesh.h"

namespace loop::anim {

struct Groom {
  bool on = false;
  int clumps = 1800;             // how many
  float top = 0.06f;             // length over the crown and the top (metres)
  float sides = 0.028f;          // over the ears
  float back = 0.04f;            // at the back of the head, down to the nape
  float front = 0.05f;           // at the forehead
  float width = 0.0055f;         // a clump's width at its root
  float lift = 0.004f;           // how far over the scalp the lowest clumps lie
  float volume = 0.012f;         // how much higher the highest lie
  float sweep = 1.0f;            // how strongly it is combed back (0: straight out along the scalp's slope)
  float fall = 0.35f;            // how much it sags under its own weight
  float wave = 0.15f;            // how much each clump wanders (0 straight)
  uint32_t seed = 7;
};

using FieldFn = std::function<float(Vec3)>;

// Each clump's points, in a row from its root: two across at each of its 8 steps.
constexpr size_t kHairPoints = 16;

// The clumps of hair over the head of the standard human at rest: `field` is the scalp (the sculpt the skin
// lies on, below 0 inside), `cover` below 0 where the hair grows, `pull` the bones they go with (the head).
Mesh growHair(const Groom& g, const FieldFn& field, const FieldFn& cover, Vec3 headMiddle, const Pulls& pull);

}  // namespace loop::anim
