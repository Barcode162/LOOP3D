// The World (projects/world): one land holding every project's places, joined by roads. A project builds on
// another's places (project.h findInProjects), the land levels a place for each (terrain's flat list), and
// every place not yet on the land has a real way in to its own scene.
#include <cmath>
#include <regex>

#include "engine/core/file.h"
#include "engine/project/project.h"
#include "engine/script/scene_api.h"
#include "engine/script/vm.h"
#include "tests/test.h"

using namespace loop;
using namespace loop::script;

TEST(world_land_levels_each_of_its_places) {
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  CHECK(vm.load("terrain(size: 240, height: 40, ridges: 0.5, seed: 3, flat: [{at: vec(50, 0, 40), radius: 12, edge: 10}, "
                "{at: vec(-60, 0, -30), radius: 9}])\n", "t.loop"));
  CHECK(vm.problems().empty());
  if (st.terrains.empty()) {
    CHECK(false);
    return;
  }
  const HeightMap& h = st.terrains.back();
  for (auto [x, z, r] : {std::tuple{50.0f, 40.0f, 12.0f}, std::tuple{-60.0f, -30.0f, 9.0f}}) {
    const float mid = h.height(x, z);
    float worst = 0;
    for (int k = 0; k < 16; ++k) {
      const float a = static_cast<float>(k) * kTwoPi / 16;
      worst = std::max(worst, std::fabs(h.height(x + std::cos(a) * r * 0.8f, z + std::sin(a) * r * 0.8f) - mid));
    }
    CHECK(worst < 0.05f);  // level all across
  }
}

TEST(world_holds_swordbounds_yard_and_a_way_into_every_place) {
  const std::string path = "projects/world/places/world.loop";
  std::string src;
  CHECK(readSceneSource(path, src));  // swordbound_common found in the other project
  Vm vm;
  Stage st;
  installStandardLibrary(vm);
  installSceneApi(vm, st);
  st.folder = "projects/world/places/";
  const bool ok = vm.load(src, path);
  for (auto& p : vm.problems()) std::printf("    %s\n", p.text().c_str());
  CHECK(ok);
  if (!ok) return;
  // the yard's fight, from Swordbound's own tables (read from that project's data/)
  CHECK(st.play.hasHero);
  CHECK(st.play.arena.count() == 5);  // the hero, three dummies, the boar
  if (st.play.hero.fighter >= 0) CHECK_NEAR(st.play.arena.fighter(st.play.hero.fighter).power, 6, 1e-6);  // weapons.iron_longsword
  // every place's way in is a scene some project has
  std::string text;
  CHECK(readText(path, text));
  std::regex way("(scene: |go_to\\()\"([a-z0-9_]+)\"");
  int ways = 0;
  for (auto it = std::sregex_iterator(text.begin(), text.end(), way); it != std::sregex_iterator(); ++it, ++ways) {
    const std::string scene = (*it)[2];
    const bool there = !findInProjects("projects/world/places", scene + ".loop", {"places", ""}).empty();
    if (!there) std::printf("    no scene \"%s\" in any project\n", scene.c_str());
    CHECK(there);
  }
  CHECK(ways >= 5);  // the Loft, the Showcase Hall, Ardane, the Bar, the Lantern Isle
}
