// The world words: shapes (registered by installSceneApi, scene_api.cpp).
#include <cstring>
#include "engine/geometry/shape_edit.h"
#include "engine/script/words_internal.h"

namespace loop::script::words {

namespace {
// The shape whose lines are being run (the lines under a box); none outside them.
shapeedit::Shape* gPulling = nullptr;
struct PullScope {
  shapeedit::Shape* before;
  explicit PullScope(shapeedit::Shape* s) : before(gPulling) { gPulling = s; }
  ~PullScope() { gPulling = before; }
};
}  // namespace

void registerShapes(Vm& vm) {
  // ---- shapes
  vm.native("box", [](Args& a) {
    Vec3 sz = a.vec(0, "size", Vec3(1));
    float r = f32(a.num(-1, "round", 0));
    // Steps across a rounded edge follow its size: 1 under 5 mm, 2 under 20 mm, 4 above.
    int steps = static_cast<int>(a.num(-1, "steps", r < 0.005f ? 1 : r < 0.02f ? 2 : 4));
    Stage& st = stageOf(a.vm);
    const std::string key = keyOf("box", {sz.x, sz.y, sz.z, r, static_cast<float>(steps)});
    auto recipe = [&] { return r > 0 ? shapes::roundedBox(sz, r, steps) : shapes::box(sz); };
    int m;
    if (const Value* block = a.get(-1, "of")) {
      // the lines indented under the box are its hand edits (`pull`, `extrude`), done in order on the recipe's points
      shapeedit::Shape shape = shapeedit::open(recipe());
      PullScope scope(&shape);
      a.vm.call(*block, {});
      if (shape.steps.empty()) {
        m = cachedMesh(st, key, recipe);
      } else {
        std::string edited = key;
        for (const auto& step : shape.steps) edited += " | " + shapeedit::stepLine(step);
        m = cachedMesh(st, edited, [&] { return shapeedit::drawn(shape.now); });
        shapeedit::remember(&st, m, shape);
      }
    } else {
      m = cachedMesh(st, key, recipe);
    }
    return place(a, m, 'b', sz);
  }, "box(size: vec(w, h, d), at, turn, material, round, steps) with lines under it: its hand edits, done in order (pull, extrude)");
  vm.native("pull", [](Args& a) {
    if (!gPulling) a.vm.fail("a pull goes under the shape it pulls: write it indented under the box line");
    uint32_t point = static_cast<uint32_t>(a.num(0, "point", 0));
    Vec3 by = shapeedit::tidy(a.vec(1, "by", Vec3(0)));
    std::string why = shapeedit::apply(*gPulling, {point, by});
    if (!why.empty()) a.vm.fail("pull: " + why, "a box has 8 points; the Studio's Shape bench shows which is which");
    return Value();
  }, "pull(point: 3, by: vec(x, y, z)): under a box, moves one of its points by that much (the Studio writes these lines when you drag a point)");
  vm.native("extrude", [](Args& a) {
    if (!gPulling) a.vm.fail("an extrude goes under the shape it changes: write it indented under the box line");
    shapeedit::Step step;
    step.kind = shapeedit::Step::Extrude;
    step.face = static_cast<uint32_t>(a.num(0, "face", 0));
    step.out = shapeedit::tidy(f32(a.num(1, "by", 0)));
    std::string why = shapeedit::apply(*gPulling, step);
    if (!why.empty()) a.vm.fail("extrude: " + why, "a box has 6 faces; the Studio's Shape bench shows which is which (Faces)");
    return Value();
  }, "extrude(face: 2, by: 0.3): under a box, pushes one of its faces out that far along the way it faces, with walls joining it to where it was (below 0 it goes in)");
  vm.native("sphere", [](Args& a) {
    float r = f32(a.num(0, "radius", a.num(-1, "size", 1) * 0.5));
    // `sides` round the middle (96 by default); small things (fruit, knobs) need far fewer
    int sides = std::clamp(static_cast<int>(a.num(-1, "sides", 96)), 6, 256);
    return place(a, cachedMesh(stageOf(a.vm), keyOf("sphere", {r, static_cast<float>(sides)}), [&] { return shapes::sphere(r, sides, std::max(3, sides / 2)); }), 's', Vec3(r));
  }, "sphere(radius, at, material, sides: 96)");
  vm.native("cylinder", [](Args& a) {
    float r = f32(a.num(0, "radius", 0.5)), h = f32(a.num(1, "height", 1));
    // Thin tubes (under 3 cm across) need fewer sides: 16 by default, 64 otherwise.
    int sides = static_cast<int>(a.num(-1, "sides", r * 2 < 0.03f ? 16 : 64));
    return place(a, cachedMesh(stageOf(a.vm), keyOf("cyl", {r, h, static_cast<float>(sides)}), [&] { return shapes::cylinder(r, h, sides); }), 'y', Vec3(r, h, r));
  }, "cylinder(radius, height, at, material, sides)");
  vm.native("cone", [](Args& a) {
    float r = f32(a.num(0, "radius", 0.5)), h = f32(a.num(1, "height", 1));
    int sides = std::clamp(static_cast<int>(a.num(-1, "sides", 64)), 3, 256);
    return place(a, cachedMesh(stageOf(a.vm), keyOf("cone", {r, h, static_cast<float>(sides)}), [&] { return shapes::cone(r, h, sides); }));
  }, "cone(radius, height, at, material, sides: 64)");
  vm.native("capsule", [](Args& a) {
    float r = f32(a.num(0, "radius", 0.3)), h = f32(a.num(1, "height", 1.8));
    int sides = std::clamp(static_cast<int>(a.num(-1, "sides", 24)), 4, 256);
    return place(a, cachedMesh(stageOf(a.vm), keyOf("capsule", {r, h, static_cast<float>(sides)}), [&] { return shapes::capsule(r, h, sides, std::max(2, sides / 3)); }), 'c', Vec3(r, h, r));
  }, "capsule(radius, height, at, material, sides: 24)");
  vm.native("lathe", [](Args& a) {
    // a list of vec(radius, height) points, spun round the up axis
    const Value* pv = a.get(0, "profile");
    List* list = pv ? pv->as<List>() : nullptr;
    if (!list) a.vm.fail("lathe needs a profile: a list of vec(radius, height) points, like lathe [vec(0.1, 0), vec(0.3, 0.4), vec(0.1, 0.8)]");
    if (list->items.size() < 2) a.vm.fail("a lathe profile needs at least two points, and this one has " + std::to_string(list->items.size()));
    std::vector<Vec2> prof;
    int segments = std::clamp(static_cast<int>(a.num(1, "segments", 32)), 3, 256);
    std::string key = "lathe " + std::to_string(segments);
    float maxR = 0, lo = 1e30f, hi = -1e30f;
    for (size_t i = 0; i < list->items.size(); ++i) {
      const Value& v = list->items[i];
      if (!v.isVec()) a.vm.fail("lathe point " + std::to_string(i + 1) + " is not a vec(radius, height)");
      Vec3 p = v.asVec();
      if (p.x < 0) a.vm.fail("lathe point " + std::to_string(i + 1) + " has a negative radius (" + std::to_string(p.x) + "); a radius is a distance from the middle, so 0 or more");
      prof.push_back({p.x, p.y});
      key += " " + std::to_string(p.x) + " " + std::to_string(p.y);
      maxR = std::max(maxR, p.x), lo = std::min(lo, p.y), hi = std::max(hi, p.y);
    }
    int m = cachedMesh(stageOf(a.vm), key, [&] { return shapes::lathe(prof, segments); });
    return place(a, m, 'b', Vec3(maxR * 2, hi - lo, maxR * 2));
  }, "lathe(profile: [vec(radius, height), ...], segments: 32, at, turn, material, name, collide): a vase, bowl or column spun round the up axis from its outline; a point at radius 0 closes that end");
  vm.native("loft", [](Args& a) {
    // a list of sections, each a list of points (the same number in each)
    const Value* sv = a.get(0, "sections");
    List* list = sv ? sv->as<List>() : nullptr;
    if (!list || list->items.size() < 2)
      a.vm.fail("loft needs sections: a list of two or more sections, each a list of points, like loft [[vec(-1, 0, 0), vec(1, 0, 0)], [vec(-1, 0, 2), vec(1, 0, 2)]]");
    std::vector<std::vector<Vec3>> sec;
    uint64_t hash = 1469598103934665603ull;
    Vec3 lo{1e30f}, hi{-1e30f};
    for (size_t k = 0; k < list->items.size(); ++k) {
      List* pts = list->items[k].as<List>();
      if (!pts) a.vm.fail("loft section " + std::to_string(k + 1) + " is not a list of points");
      if (k > 0 && pts->items.size() != sec[0].size())
        a.vm.fail("loft section " + std::to_string(k + 1) + " has " + std::to_string(pts->items.size()) + " points, and the first has " +
                  std::to_string(sec[0].size()) + ": every section needs as many");
      if (pts->items.size() < 2) a.vm.fail("a loft section needs two or more points");
      sec.emplace_back();
      for (size_t i = 0; i < pts->items.size(); ++i) {
        if (!pts->items[i].isVec()) a.vm.fail("loft section " + std::to_string(k + 1) + ", point " + std::to_string(i + 1) + " is not a vec(x, y, z)");
        Vec3 p = pts->items[i].asVec();
        sec.back().push_back(p);
        lo = Vec3(std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)), hi = Vec3(std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z));
        for (float f : {p.x, p.y, p.z}) {
          uint32_t bits;
          std::memcpy(&bits, &f, 4);
          hash = (hash ^ bits) * 1099511628211ull;
        }
      }
    }
    bool loop = a.flag(-1, "loop", false), caps = a.flag(-1, "caps", false);
    std::string key = "loft " + std::to_string(hash) + " " + std::to_string(sec.size()) + (loop ? " loop" : "") + (caps ? " caps" : "");
    int m = cachedMesh(stageOf(a.vm), key, [&] { return shapes::loft(sec, loop, caps); });
    return place(a, m, 'b', hi - lo);
  }, "loft(sections: [[vec, ...], ...], loop: no, caps: no, at, turn, rotation, material, collide): a surface skinned through cross-sections "
     "(point i of each joins point i of the next): a hull, a canoe, a sail, a blade; loop: yes closes each section into a ring and faces it "
     "out; caps: yes closes a loop's two ends");
  vm.native("model", [](Args& a) {
    std::string file = a.text(0, "file", "");
    if (file.empty()) a.vm.fail("model needs a file, like model \"stool.glb\", at: vec(0, 0, 0)");
    const auto& parts = modelParts(a, file, f32(a.num(-1, "glow", kGltfNitsPerUnit)));
    if (parts.empty()) a.vm.fail("the model \"" + file + "\" has no triangles in it");
    Stage& s = stageOf(a.vm);
    const Value* override = a.get(-1, "material") ? a.get(-1, "material") : a.get(-1, "made_of");
    int forced = override ? materialFrom(a.vm, *override) : -1;
    Value thing = place(a, parts[0].first, 'm', Vec3(1));
    Stage::Placed& pl = s.placed.back();
    if (forced < 0) s.scene.instances[pl.instance].material = parts[0].second;
    for (size_t i = 1; i < parts.size(); ++i) {
      s.scene.add(parts[i].first, forced >= 0 ? forced : parts[i].second);
      pl.moreInstances.push_back(static_cast<int>(s.scene.instances.size() - 1));
    }
    pl.collide = a.flag(-1, "collide", false);
    const int placedIndex = static_cast<int>(s.placed.size() - 1);
    s.updateTransform(placedIndex);
    // a model with a skin: every part that bends follows one set of its skeleton's bones
    // (engine/anim/rig.h), and `act` plays its recorded moves
    auto rigged = s.skeletons.find(file);
    if (rigged != s.skeletons.end()) {
      Stage::Skinned k;
      k.placed = placedIndex, k.skeleton = file;
      k.pose = anim::Pose::rest(rigged->second);
      k.bend = static_cast<int>(s.scene.bends.size());
      std::vector<int> shown = {pl.instance};
      shown.insert(shown.end(), pl.moreInstances.begin(), pl.moreInstances.end());
      bool any = false;
      for (int ii : shown) {
        MeshInstance& in = s.scene.instances[static_cast<size_t>(ii)];
        if (s.scene.meshes[static_cast<size_t>(in.mesh)].pulls.empty()) continue;
        // a shape another copy of the model already bends gets a copy of its own, to bend its own way
        for (const MeshInstance& other : s.scene.instances)
          if (&other != &in && other.mesh == in.mesh && other.bend >= 0) {
            Mesh own = s.scene.meshes[static_cast<size_t>(in.mesh)];
            in.mesh = s.scene.addMesh(std::move(own));
            break;
          }
        in.bend = k.bend, any = true;
      }
      if (any) {
        s.scene.bends.emplace_back();
        s.skinned.push_back(std::move(k));
        s.bendSkin(static_cast<int>(s.skinned.size() - 1));
      }
    }
    return thing;
  }, "model(file, at, turn, scale, name, glow, collide): a .glb model from the scene's folder or its models/ folder; one with a skin "
     "brings its skeleton (named as its file) and its recorded moves, which `act` plays");
  vm.native("blocker", [](Args& a) {
    Stage& s = stageOf(a.vm);
    Vec3 sz = a.vec(0, "size", Vec3(1));
    int m = cachedMesh(s, keyOf("box", {sz.x, sz.y, sz.z, 0}), [&] { return shapes::box(sz); });
    float turn = f32(a.num(-1, "turn", 0));
    s.blockers.push_back({m, Mat4::trs(a.vec(-1, "at", {}), Quat::axisAngle({0, 1, 0}, turn), Vec3(1))});
    s.collidersDirty = true;
    return Value();
  }, "blocker(size: vec(w, h, d), at, turn): an invisible box you can't walk through (walls of a room made of one model)");
  vm.native("ring", [](Args& a) {
    float r = f32(a.num(0, "radius", 0.5)), t = f32(a.num(1, "thickness", 0.1));
    // `sides` round the big circle (96); the tube gets half as many
    int sides = std::clamp(static_cast<int>(a.num(-1, "sides", 96)), 6, 256);
    return place(a, cachedMesh(stageOf(a.vm), keyOf("torus", {r, t, static_cast<float>(sides)}), [&] { return shapes::torus(r, t, sides, std::max(3, sides / 2)); }));
  }, "ring(radius, thickness, at, material, sides: 96): a torus");
  vm.native("ground", [](Args& a) {
    float sz = f32(a.num(0, "size", 100));
    Stage& st = stageOf(a.vm);
    // collide: no (water, a painted floor) is seen but never stood on
    if (a.flag(-1, "collide", true)) {
      st.world.groundPlane = true;
      st.world.groundHeight = a.vec(-1, "at", {}).y;
    }
    Value v = place(a, cachedMesh(st, keyOf("plane", {sz}), [&] { return shapes::plane({sz, sz}); }));
    const Material& gm = st.scene.materials[st.scene.instances.back().material];
    st.groundSurface = audio::surfaceOf(gm.name);
    return v;
  }, "ground(size, material): a flat floor");
  // ---- group: what its block places is measured from its place and turn
  vm.native("group", [](Args& a) {
    Stage& s = stageOf(a.vm);
    const Value* block = a.get(-1, "of");
    if (!block) a.vm.fail("a group needs the lines that belong to it, indented under it");
    const size_t things = s.placed.size(), lamps = s.scene.lights.size(), groups = s.groups.size();
    a.vm.call(*block, {});
    Stage::Group g;
    for (size_t i = things; i < s.placed.size(); ++i) g.parts.push_back(static_cast<int>(i));
    for (size_t i = lamps; i < s.scene.lights.size(); ++i)
      if (s.scene.lights[i].kind != Light::Kind::kSun) g.lights.push_back(static_cast<int>(i));
    for (size_t i = groups; i < s.groups.size(); ++i) g.children.push_back(static_cast<int>(i));
    g.name = a.text(-1, "name", "");
    s.groups.push_back(std::move(g));
    const int gi = static_cast<int>(s.groups.size() - 1);
    // the block placed everything as if the group stood at the middle of the
    // world, unturned; now the group takes its place
    s.placeGroup(gi, a.vec(-1, "at", {}), f32(a.num(-1, "turn", 0)));
    if (!a.flag(-1, "visible", true)) s.showGroup(gi, false);
    return Value::object(a.vm.newThing(&kGroupClass, gi));
  }, "group(at, turn, name) with indented lines under it: everything they place moves, turns and hides as one (.position, .turn, .visible)");
  vm.native("rock", [](Args& a) {
    float sz = f32(a.num(0, "size", 1));
    int seed = static_cast<int>(a.num(-1, "seed", 1));
    return place(a, cachedMesh(stageOf(a.vm), keyOf("rock", {sz, static_cast<float>(seed)}), [&] {
                   RockShape r;
                   r.size = sz, r.seed = static_cast<uint32_t>(seed);
                   return makeRock(r);
                 }));
  }, "rock(size, at, seed, material)");
  vm.native("tree", [](Args& a) {
    Stage& s = stageOf(a.vm);
    std::string kind = a.text(0, "kind", "oak");
    auto [b, l] = treeMeshes(s, kind, static_cast<int>(a.num(-1, "variant", 0)) % 4, f32(a.num(-1, "leaf_size", 1)), f32(a.num(-1, "detail", 1)));
    bool conifer = kind == "pine" || kind == "fir" || kind == "spruce";
    Vec3 at = a.vec(-1, "at", {});
    float scale = f32(a.num(-1, "height", conifer ? 14 : 10) / (conifer ? 14 : 10));
    int bark = materialFrom(a.vm, a.vm.text("bark"));
    int leaf = materialFrom(a.vm, a.vm.text(a.text(-1, "leaves", conifer ? "needles" : "leaves")));
    float turn = f32(a.num(-1, "turn", 0));
    std::vector<int> parts = {placePart(s, b, bark, at, turn, Vec3(scale)), placePart(s, l, leaf, at, turn, Vec3(scale))};
    ++s.version;
    return newGroup(a.vm, s, parts, at);
  }, "tree(kind: \"oak\" | \"pine\" | \"birch\" | \"bush\", at, height, turn, variant, leaves, leaf_size: 1, detail: 1): gives back the tree (.position, .visible); far away it is drawn as a simpler version of itself on its own");
}

}  // namespace loop::script::words
