#pragma once
// The face's own parts (docs/HUMAN.md, part 4): what a character modeller makes beside the skin, each its own
// mesh with its own material, all bent by the same bones as the skin.
//
// The eyes: a white ball (the sclera) with a round opening at its front, the iris in it (a shallow cone round a
// dark pupil), and over them the cornea, a clear dome that bulges a little past the ball, where the light
// catches. The eyeball turns with its eye bone; the lids slide over it on their own bones (ring 3), which turn
// about the ball's middle, so a lid stays on the ball as it closes.
//
// The lashes: little curved cards along each lid's edge, longest in the middle of the upper lid, pulled as the
// lid's edge is. The teeth: two arches of rounded teeth (incisors, canines, premolars, molars), the upper with
// the head and the lower with the jaw, behind the lips and inside the mouth's lining (anim/cage.h); the gums
// over their roots; the tongue lying in the lower arch, on two bones of its own.
//
// Everything is placed from the skeleton (the eye bones' starts are the balls' middles, the jaw's hinge) and
// the sculpt (the lips' front), so a body of another shape gets its face fitted to it. The left side is made
// and mirrored, its pulls mirrored with it.
#include <string>
#include <vector>

#include "engine/anim/body.h"
#include "engine/anim/cage.h"

namespace loop::anim {

// The opening round the left eye, in millimetres outward from the nose and up from the eye's middle: eight
// places in the order the opening runs (below its inner side, below it, below its outer side, the outer
// corner, over its outer side, over it, over its inner side, the inner corner). `kLidEdge` is the lid's edge
// (on the eyeball), `kLidFold` the crease above the eye and the ring below it.
extern const float kLidEdge[8][2], kLidFold[8][2];
// Which lid each place goes with: 1 the upper, -1 the lower, 0 neither (the corners stay with the head).
extern const int kLidOf[8];
// How far the lids' edges are from the eyeball (the lids' shell), and how far the fold is.
constexpr float kLidGap = 0.0008f, kFoldGap = 0.0025f;

struct FaceSpec {
  float eyeRadius = 0.0125f;  // the eyeball's
  float iris = 0.0059f;       // the iris's radius (where the white ends)
  float pupil = 0.0019f;      // the pupil's
  float lash = 0.0085f;       // the longest upper lash (the lower ones are about half)
};

// The eyes (eye_whites, irises, pupils, corneas), the lashes, the teeth, the gums and the tongue of the
// standard human in its rest pose, each with its pulls. `field` is the sculpt the skin is pressed onto (its
// lips' front places the teeth). Empty, with the reason, when the skeleton lacks a bone the face needs.
std::vector<BodyPart> makeFace(const Skeleton& s, const FieldFn& field, const FaceSpec& f, std::string* why = nullptr);

// The mouth's places, from the lips' meeting point at the front (`mouthMiddle`, cage.h) back into the head,
// as the mouth's lining and the teeth share them (millimetres back from the lips' front, and up from where
// they meet): the front teeth's face, and how far back the lining reaches.
constexpr float kTeethBack = 0.0105f, kMouthDeep = 0.076f;

}  // namespace loop::anim
