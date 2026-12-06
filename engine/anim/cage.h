#pragma once
// The body's cage (docs/HUMAN.md, part 1): the standard human's skin laid out
// the way a modeller lays out a character, in four-sided faces that run in
// rings. Rings go round the trunk, every limb and finger and the neck; on the
// head, rings of rows and columns, with loops round each eye and the mouth.
// A ring on a joint folds as a joint does; a loop round an eye or the mouth
// is where a lid or a lip will move.
//
// Every point of the cage is cast from inside the body (a bone, the spine, the
// middle of the head) out along its own ray to the sculpted shape's surface
// (the flesh, body.h): the cage takes the sculpt's shape and keeps its own
// order. Smoothed (Catmull-Clark) and pressed onto the sculpt again at each
// step, it becomes the skin: a retopology, made from the skeleton and the
// sculpt every time, nothing stored.
//
// Each point's pulls are set ring by ring, as a rigger paints them: a ring on
// a bone goes with that bone, a ring on a joint half with each side, and the
// smoothing carries them on. So no point is ever pulled by a bone it has
// nothing to do with. Built for the left side and the middle, then mirrored.
#include <functional>
#include <string>
#include <vector>

#include "engine/anim/anim.h"
#include "engine/geometry/edit_mesh.h"

namespace loop::anim {

using FieldFn = std::function<float(Vec3)>;  // below 0 inside the sculpt, about the distance to its surface outside

// The cage over the standard human (library/skeletons/human.loop) in its rest pose, cast onto `field`.
// The lids close round eyeballs `eyeRadius` round at the eye bones' starts (the field should hold the lids'
// shell, a little over each eyeball). Its points' mask is 1 where they lie on the sculpt, 0 where they are
// placed (a lid's edge on the eye, the line where the lips meet). Empty, with the reason, when the skeleton
// lacks a bone it needs or a face would not join.
EditMesh buildCage(const FieldFn& field, const Skeleton& s, float eyeRadius, std::string* why = nullptr);

// Where a ray from `o` first leaves the sculpt (from inside; from outside it first finds the inside), never
// past `most` metres, and never past x = xMost (a left limb stays on the left, wherever the flesh melts).
Vec3 castOut(const FieldFn& f, Vec3 o, Vec3 d, float most, float xMost);
// The place where the field's surface is, from `p` along its facing `n` (inward when p is outside), no more
// than `most` away (or as near as it gets).
Vec3 pressOnto(const FieldFn& f, Vec3 p, Vec3 n, float most);

// Where the lips meet at the front, in the middle (the mouth's opening in the cage, and the face's teeth
// behind it: anim/face.h), cast onto `field` from inside the head of the standard human at rest.
Vec3 mouthMiddle(const FieldFn& field, const Skeleton& s);

// Smooths `cage` `levels` times, pressing every point onto the surface after each (as far as its mask says),
// then pushes it `out` metres further out (cloth over the skin).
EditMesh smoothOnto(const EditMesh& cage, const FieldFn& field, int levels, float out = 0);

// The cage without the faces deep inside what `inside` covers (skin no one sees under clothes): a face goes
// when it and every face sharing a point with it are covered.
EditMesh withoutCovered(const EditMesh& cage, const std::function<bool(Vec3)>& inside);

// A piece of cloth over the skin: the cage's faces where `cover` is below 0 (and a face round them), smoothed
// `levels` times onto the skin grown `thickness` out, cut exactly along where `cover` is 0 (so its hems are
// smooth lines wherever the cage's faces run), and each hem turned in toward the skin.
// `ease`: how far it may stand off where it spans a hollow (drape).
Mesh clothOver(const EditMesh& cage, const FieldFn& field, const std::function<float(Vec3)>& cover, float thickness, int levels, float ease = 0);

// Cloth hung as fabric hangs rather than painted on: each point moved only along the skin's way out, toward the
// middle of the points beside it, so it spans the hollows between what it rests on (between the chest and the
// arm, over the small of the back, the crotch) instead of following the skin down into them; never nearer the
// skin than `thickness`, never further than `thickness + ease`. Its rim stays where it is.
void drape(EditMesh& m, const FieldFn& field, float thickness, float ease, int rounds = 40);

// Cuts a mesh along where g is 0, keeping where it is below; the cut's points share its neighbours' pulls.
void cutMesh(Mesh& m, const std::function<float(Vec3)>& g);

}  // namespace loop::anim
