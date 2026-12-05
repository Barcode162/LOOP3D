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
      // rivers cut in until they settle; slopes rest at loose rock's angle (one Land: engine/geometry/land.h).
      // rain: how hard they cut (the old droplet count still reads: res x res x 2.5 is the usual)
      Carve c;
      c.rain = f32(a.num(-1, "rain", res * res * 2.5) / (res * res * 2.5));
      if (island) c.sea = h.minHeight() + 1;
      h.carve(c);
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
    // flat_around, at the land's height there, easing into the hills over `flat_edge`;
    // or a list of them, each {at, radius, edge} (a world's places)
    struct Pad {
      Vec3 at;
      float radius, edge;
    };
    std::vector<Pad> pads;
    if (const Value* fv = a.get(-1, "flat"); fv && fv->as<List>()) {
      List* fl = fv->as<List>();
      for (size_t i = 0; i < fl->items.size(); ++i) {
        Table* m = fl->items[i].as<Table>();
        const Value* at = m ? m->find("at") : nullptr;
        const Value* rv = m ? m->find("radius") : nullptr;
        if (!at || !at->isVec() || !rv || !rv->isNumber())
          a.vm.fail("flat place " + std::to_string(i + 1) + " needs an at and a radius", "flat: [{at: vec(0, 0, 0), radius: 20, edge: 16}]");
        const Value* ev = m->find("edge");
        const float r = static_cast<float>(rv->n);
        pads.push_back({at->asVec(), r, std::max(1.0f, ev && ev->isNumber() ? static_cast<float>(ev->n) : r * 0.8f)});
      }
    } else if (float flat = f32(a.num(-1, "flat", 0)); flat > 0) {
      pads.push_back({a.vec(-1, "flat_around", {}), flat, std::max(1.0f, f32(a.num(-1, "flat_edge", flat * 0.8)))});
    }
    for (const Pad& pad : pads) {
      const Vec3 fc = pad.at;
      const float flat = pad.radius, edge = pad.edge;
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
    s.terrainDrawn[static_cast<int>(s.terrains.size() - 1)] = static_cast<int>(s.scene.instances.size() - 1);
    ++s.version;
    return Value::object(a.vm.newThing(&kTerrainClass, static_cast<int>(s.terrains.size() - 1)));
  }, "terrain(size, height, ridges, seed, erosion, island, flat, flat_around, flat_edge, material): land carved by rain; island: yes sinks its "
     "edges into a sea at height 0; flat: 20 levels a place 20 m round flat_around (a yard, a square) and eases it into the hills; "
     "flat: [{at, radius, edge}, …] levels several (a world's places)");
  vm.native("road", [](Args& a) {
    Stage& s = stageOf(a.vm);
    const Value* pv = a.get(0, "through");
    List* list = pv ? pv->as<List>() : nullptr;
    if (!list || list->items.size() < 2)
      a.vm.fail("road needs two or more points to pass through, like road([vec(0, 0, 10), vec(-6, 0, 40), vec(4, 0, 80)])");
    std::vector<Vec3> pts;
    for (size_t i = 0; i < list->items.size(); ++i) {
      if (!list->items[i].isVec()) a.vm.fail("road point " + std::to_string(i + 1) + " is not a vec(x, y, z)");
      pts.push_back(list->items[i].asVec());
    }
    float width = std::clamp(f32(a.num(-1, "width", 3.5)), 0.5f, 30.0f);
    int land = s.terrains.empty() ? -1 : static_cast<int>(s.terrains.size() - 1);
    HeightMap* h = land >= 0 ? &s.terrains[static_cast<size_t>(land)] : nullptr;
    RoadLine r = roadLine(h, pts, width, 0.5f, f32(a.num(-1, "even", 6)), static_cast<uint32_t>(a.num(-1, "seed", 1)));
    // the land levelled under it and drawn again from its new heights: a new mesh (the graphics chip takes
    // meshes as they are added), the old one emptied; physics and height_at read the heights themselves
    if (h && a.flag(-1, "level", true)) {
      levelForRoad(*h, r, f32(a.num(-1, "edge", 3)), 0.02f);
      auto drawn = s.terrainDrawn.find(land);
      if (drawn != s.terrainDrawn.end()) {
        MeshInstance& inst = s.scene.instances[static_cast<size_t>(drawn->second)];
        const int old = inst.mesh;
        inst.mesh = s.scene.addMesh(h->toMesh(1));
        s.scene.meshes[static_cast<size_t>(old)] = Mesh();
      }
    }
    // its surface: the library's dirt road where there is a library, else plain soil
    int mat = -1;
    if (const Value* m = a.get(-1, "material")) mat = materialFrom(a.vm, *m);
    else if ((mat = surfaceFromLibrary(a.vm, "dirt road")) < 0) mat = materialFrom(a.vm, a.vm.text("soil"));
    std::vector<int> parts{placePart(s, s.scene.addMesh(roadMesh(r)), mat, Vec3(0), 0, Vec3(1))};
    s.roads.push_back(r);
    // the verge: grass growing over both edges, so the road's border is never a line
    float density = f32(a.num(-1, "verge", 4)) * config().world.foliageDensity;
    if (density > 0.001f) {
      int meshes[4];
      for (int v = 0; v < 4; ++v)
        meshes[v] = cachedMesh(s, keyOf("grass tuft", {static_cast<float>(v)}), [v] { return makeGrassTuft(14, 1.0f, 101 + v * 31); });
      int green = materialFrom(a.vm, a.vm.text("blades")), dry = materialFrom(a.vm, a.vm.text("dry blades"));
      Rng rng(static_cast<uint64_t>(a.num(-1, "seed", 1)) * 2654435761ull + 3);
      const float band = 1.2f, step = 0.5f;
      float carry = 0;
      for (size_t i = 0; i + 1 < r.points.size() && parts.size() < 6000; ++i) {
        Vec3 p = r.points[i], q = r.points[i + 1];
        Vec3 t(q.x - p.x, 0, q.z - p.z);
        if (length(t) <= 0) continue;
        t = normalize(t);
        Vec3 side(t.z, 0, -t.x);
        const float hw = r.halves[i];
        for (int sd = -1; sd <= 1; sd += 2) {
          carry += density * band * step;
          for (; carry >= 1; carry -= 1) {
            // from a little inside the edge to a metre out, thicker outside
            float out = -0.25f + band * std::sqrt(rng.uniform());
            Vec3 w = p + t * (rng.uniform() * step) + side * (sd * (hw + out));
            if (s.roadGap(w.x, w.z) < -0.3f) continue;  // well inside another road (a crossing)
            w.y = groundAt(s, w.x, w.z) - 0.02f;
            float tall = 0.25f + 0.25f * smoothstep(-0.2f, 0.8f, out) + 0.15f * rng.uniform();
            parts.push_back(placePart(s, meshes[rng.below(4)], rng.uniform() < 0.25f ? dry : green, w, rng.uniform() * kTwoPi, Vec3(1.1f, tall, 1.1f)));
          }
        }
      }
    }
    ++s.version;
    return newGroup(a.vm, s, parts, r.points.front());
  }, "road(through: [vec, ...], width: 3.5, material: \"dirt_road\", edge: 3, even: 6, level: yes, verge: 4, seed): a road through the "
     "points, a smooth curve that follows the land, evened out along it; the land levelled under it (a cutting into a hill, a bank "
     "below) and eased back over `edge` metres; grass over its edges (verge: tufts per m², 0 none). Trees, grass and flowers made "
     "after it keep off it (.visible)");
  vm.native("on_road", [](Args& a) {
    Stage& s = stageOf(a.vm);
    Vec3 p = a.vec(0, "at", {});
    return Value::boolean(s.roadGap(p.x, p.z) < f32(a.num(-1, "margin", 0)));
  }, "on_road(at, margin: 0): yes where a road is (or within `margin` metres of its edge): to keep a rock or a bush off one");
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
      if (s.roadGap(w.x, w.z) < 1.5f) continue;  // no trunk on a road or right at its edge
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
