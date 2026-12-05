#pragma once
// A generated world (`world`): land made the way nature makes it, on one Land (engine/geometry/land.h, WL1).
//   1. Plates: the crust in a few plates, each drifting its own way; where two push together the land is lifted
//      into mountains, where they pull apart it sinks into a rift; land plates stand high, sea plates low.
//   2. Rivers settle: every cell sits above the one its water runs to by the gentler of the river's slope and loose
//      rock's (the steady state of stream power, damped, coarse to fine: docs/TERRAIN.md D3). Valleys, ridges and
//      resting slopes come from this one pass (the old time steps and the talus pass retired).
//   3. Climate: colder higher up (6.5 C a kilometre) and towards one side; wind carries wet air from the sea, which
//      rains out as it climbs the mountains, so their far side is dry (the rain shadow).
//   4. The ground: sea, sand on the shore, grass, forest where it is wet and warm enough, bare rock where steep,
//      snow where cold; and how dense the forest grows.
// The same bytes on every machine (D2, WG2). Tested against nature's own rules (tests/world_gen_test.cpp): water
// always finds a way down, rivers gather into bigger ones, slopes rest, mountains cast rain shadows. The script's
// `world` word streams it (engine/geometry/world_stream.h).
#include <cstdint>

#include "engine/geometry/land.h"

namespace loop {

using WorldMap = Land;  // one Land: the world is one

struct WorldSettings {
  float size = 8192;      // metres across, centred on 0
  int cells = 257;        // grid points each way
  uint32_t seed = 1;
  int plates = 7;
  float landShare = 0.6f; // of the plates, how many are land
  float mountains = 1;    // how hard the plates push (1: peaks of 1-2 km)
  int ages = 40;          // (kept for old scripts: the rivers now settle fully, however many)
  float wind = 0;         // where the wind comes from (radians: 0 from -x, the west)
  float warmth = 14;      // C at sea level in the middle
  int threads = 1;        // the same bytes with any number
};

WorldMap generateWorld(const WorldSettings& s);

}  // namespace loop
