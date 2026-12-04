// The world words: land (registered by installSceneApi, scene_api.cpp).
#include "engine/script/words_internal.h"

namespace loop::script::words {

void registerLand(Vm& vm) {
  // ---- land
  vm.native("terrain", [](Args& a) {
    Stage& s = stageOf(a.vm);
    float size = f32(a.num(-1, "size", 1000));
    int res = static_cast<int>(a.num(-1, "detail", 257) * config().world.terrainRes);
    HeightMap h(std::clamp(res, 17, 1025), size);
    HeightMap::Shape sh;
    sh.height = f32(a.num(-1, "height", 120));
    sh.featureSize = f32(a.num(-1, "feature", size * 0.4));
    sh.ridges = f32(a.num(-1, "ridges", 0.5));
    sh.seed = static_cast<uint32_t>(a.num(-1, "seed", 1));
    h.generate(sh);
    // island: yes: the land sinks into the sea towards the edges (a smooth
    // ring from 40% to 90% of the way out), so the middle is an island
    bool island = a.flag(-1, "island", false);
    if (island) {
      float lo = h.minHeight(), hi = h.maxHeight(), floor = lo - (hi - lo) * 0.3f;
      int n = h.resolution();
      for (int z = 0; z < n; ++z)
        for (int x = 0; x < n; ++x) {
          float wx = (static_cast<float>(x) / (n - 1) - 0.5f) * size, wz = (static_cast<float>(z) / (n - 1) - 0.5f) * size;
          float r = std::sqrt(wx * wx + wz * wz) / (size * 0.5f);
          float f = smoothstep(0.4f, 0.9f, r);
          h.at(x, z) = h.at(x, z) * (1 - f) + floor * f;
        }
    }
    if (a.flag(-1, "erosion", true)) {
      HeightMap::Erosion e;
      e.droplets = static_cast<int>(a.num(-1, "rain", res * res * 2.5));
      h.erodeHydraulic(e);
      h.erodeThermal(6);
    }
    // keep the middle near zero so things placed at y 0 sit on the land; an
    // island's sea is at 0 instead: the land is raised so its shore (where the
    // sinking ring is half way, 65% of the way out) is at 0 on average
    float mid = h.height(0, 0);
    if (island) {
      float sum = 0;
      for (int k = 0; k < 64; ++k) {
        float ang = k * kTwoPi / 64, rr = size * 0.5f * 0.65f;
        sum += h.height(std::cos(ang) * rr, std::sin(ang) * rr);
      }
      mid = sum / 64;
    }
    for (int z = 0; z < h.resolution(); ++z)
      for (int x = 0; x < h.resolution(); ++x) h.at(x, z) -= mid;
    // flat: a level place (a yard, a town's square) of that radius round
    // flat_around, at the land's height there, easing into the hills over `flat_edge`
    float flat = f32(a.num(-1, "flat", 0));
    if (flat > 0) {
      Vec3 fc = a.vec(-1, "flat_around", {});
      float edge = std::max(1.0f, f32(a.num(-1, "flat_edge", flat * 0.8)));
      float level = h.height(fc.x, fc.z);
      int n = h.resolution();
      for (int z = 0; z < n; ++z)
        for (int x = 0; x < n; ++x) {
          float wx = (static_cast<float>(x) / (n - 1) - 0.5f) * size, wz = (static_cast<float>(z) / (n - 1) - 0.5f) * size;
          float r = std::sqrt((wx - fc.x) * (wx - fc.x) + (wz - fc.z) * (wz - fc.z));
          float f = 1 - smoothstep(flat, flat + edge, r);
          h.at(x, z) = h.at(x, z) * (1 - f) + level * f;
        }
    }
    s.terrains.push_back(h);
    s.world.setTerrain(&s.terrains.back());
    s.world.groundPlane = false;
    int mesh = s.scene.addMesh(h.toMesh(1));
    int mat = materialFrom(a.vm, a.get(-1, "material") ? *a.get(-1, "material") : a.vm.text("grass"));
    s.scene.add(mesh, mat);
    ++s.version;
    return Value::object(a.vm.newThing(&kTerrainClass, static_cast<int>(s.terrains.size() - 1)));
  }, "terrain(size, height, ridges, seed, erosion, island, flat, flat_around, flat_edge, material): land carved by rain; island: yes sinks its "
     "edges into a sea at height 0; flat: 20 levels a place 20 m round flat_around (a yard, a square) and eases it into the hills");
  vm.native("height_at", [](Args& a) {
    Stage& s = stageOf(a.vm);
    Thing* t = a.get(-1, "on") ? a.get(-1, "on")->as<Thing>() : nullptr;
    const HeightMap* h = t && t->cls == &kTerrainClass ? &s.terrains[t->id] : (s.terrains.empty() ? nullptr : &s.terrains.back());
    if (!h) return Value::number(0);
    Vec3 p = a.vec(0, "at", {});
    return Value::number(h->height(p.x, p.z));
  }, "height_at(vec(x, 0, z), on: land): the ground's height there");
  vm.native("forest", [](Args& a) {
    Stage& s = stageOf(a.vm);
    std::string kind = a.text(-1, "kind", "pine");
    Vec3 c = a.vec(-1, "around", {});
    float radius = f32(a.num(-1, "radius", 60)), spacing = f32(a.num(-1, "spacing", 7));
    // world.foliageDensity: trees per area (spacing shrinks as density grows)
    float density = config().world.foliageDensity;
    if (density <= 0.001f) return Value::number(0);
    spacing /= std::sqrt(density);
    float maxSlope = f32(a.num(-1, "steepest", 0.3));
    float clearing = f32(a.num(-1, "clearing", 0));
    Vec3 clearAt = a.vec(-1, "clear_around", c);
    const HeightMap* h = s.terrains.empty() ? nullptr : &s.terrains.back();
    Rng rng(static_cast<uint64_t>(a.num(-1, "seed", 3)));
    Rng own(static_cast<uint64_t>(a.num(-1, "seed", 3)) * 7919 + 17);
    auto pts = poissonDisk(radius * 2, spacing, static_cast<uint32_t>(a.num(-1, "seed", 3)));
    bool conifer = kind == "pine" || kind == "fir" || kind == "spruce";
    int bark = materialFrom(a.vm, a.vm.text("bark"));
    int leaf = materialFrom(a.vm, a.vm.text(a.text(-1, "leaves", conifer ? "needles" : "leaves")));
    // no two trees alike: each takes one of three shades of its leaves (as
    // the material is, a warmer one, a deeper one) and its own width and height
    int shades[3] = {leaf, leaf, leaf};
    {
      Material warm = s.scene.materials[leaf], deep = s.scene.materials[leaf];
      warm.baseColor = warm.baseColor * Vec3(1.12f, 1.06f, 0.78f);
      deep.baseColor = deep.baseColor * Vec3(0.8f, 0.88f, 0.86f);
      shades[1] = s.scene.addMaterial(warm), shades[2] = s.scene.addMaterial(deep);
    }
    int count = 0;
    for (Vec2 p : pts) {
      Vec3 w{c.x + p.x, 0, c.z + p.y};
      if (length(Vec2(p.x, p.y)) > radius) continue;
      if (clearing > 0 && length(Vec2(w.x - clearAt.x, w.z - clearAt.z)) < clearing) continue;
      if (h && h->slope(w.x, w.z) > maxSlope) continue;
      w.y = h ? h->height(w.x, w.z) - 0.2f : c.y;
      auto [b, l] = treeMeshes(s, kind, rng.below(4), f32(a.num(-1, "leaf_size", 1)), f32(a.num(-1, "detail", 1)));
      // the same trees in the same places as ever (rng); each one's own width and
      // shade come from a second stream (own), so a scene's woods keep their layout
      Quat turn = Quat::axisAngle({0, 1, 0}, rng.uniform() * kTwoPi);
      float tall = 0.7f + 0.6f * rng.uniform(), wide = tall * (0.86f + 0.28f * own.uniform());
      Mat4 xf = Mat4::trs(w, turn, Vec3(wide, tall, wide * (0.92f + 0.16f * own.uniform())));
      s.scene.add(b, bark, xf);
      s.scene.add(l, shades[own.below(3)], xf);
      ++count;
    }
    ++s.version;
    return Value::number(count);
  }, "forest(kind, around, radius, spacing, clearing, clear_around, steepest, seed, leaves, leaf_size, detail: 1): plants trees on the land; trees far from the camera are drawn as simpler versions of themselves on their own (world.lodBias), and detail below 1 lightens even the nearest");
}

}  // namespace loop::script::words
