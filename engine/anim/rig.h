#pragma once
// Rigs from files: the skeleton a glTF model's skin follows, and its recorded
// moves as clips the engine plays (engine/geometry/gltf.h reads them, the word
// `act` plays them; docs/REAL_HUMAN.md). A recorded bone's turn is kept as a
// quaternion: a recording may swing a bone further than bend, side and twist
// can say without a jump (a sword arm raised overhead from the rest pose
// swings 177 degrees).
#include <string>

#include "engine/anim/anim.h"
#include "engine/anim/clip.h"
#include "engine/geometry/gltf.h"

namespace loop::anim {

// A matrix as a place, a turn and a size (it has no shear); a size within a
// hair of 1 is 1, so a bone that only turns stays rigid (skin.h).
Transform transformOf(const Mat4& m);

// The model's skeleton: its bones by their names (a name used twice gets its
// number after it), each resting as the skin was made. Every bone is free (no
// limits) and as long as the way to its first child.
Skeleton skeletonOf(const GltfModel& m);

// A recorded move as a clip for that skeleton, `rate` keys a second (0: the
// recording's own, at most 60; 30 if it can't tell). Each bone that turns gets a channel
// named as the bone holding its turn from rest as four numbers (x, y, z, w);
// each bone that moves gets "<bone>_at", how far from its rest place. A bone
// the move leaves alone gets no channel. A bone's size is not recorded.
Clip clipOf(const GltfModel& m, const GltfAnimation& a, double rate = 0);

}  // namespace loop::anim
