#pragma once
// The library's standard human as the people words read it (words_people.cpp): its skeleton and its sculpt,
// read once per stage's library and kept. For tools and tests that measure or remake the body.
#include "engine/anim/body.h"
#include "engine/script/vm.h"

namespace loop::script {

struct StandardHuman {
  const anim::Skeleton* skeleton = nullptr;
  const anim::BodySpec* spec = nullptr;
};
// The vm must have the scene words (installSceneApi); fails the vm when the library has no standard human.
StandardHuman standardHuman(Vm& vm);

}  // namespace loop::script
