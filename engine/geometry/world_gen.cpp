#include "engine/geometry/world_gen.h"

namespace loop {

WorldMap generateWorld(const WorldSettings& s) {
  LandRecipe r;
  r.size = s.size, r.cells = s.cells, r.seed = s.seed, r.plates = s.plates, r.landShare = s.landShare;
  r.mountains = s.mountains, r.wind = s.wind, r.warmth = s.warmth, r.threads = s.threads;
  return cookLand(r);
}

}  // namespace loop
