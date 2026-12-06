// The world words: people (registered by installSceneApi, scene_api.cpp).
#include <algorithm>
#include <filesystem>
#include <map>

#include "engine/anim/body.h"
#include "engine/geometry/field.h"
#include "engine/core/file.h"
#include "engine/core/image.h"
#include "engine/project/library.h"
#include "engine/render/materials.h"
#include "engine/script/human_kit.h"
#include "engine/script/words_internal.h"

namespace loop::script::words {

namespace {

// The standard human, read from the library once and kept while its two recipes stay the same: the
// skeleton every person stands on, the meshes of its body (in the skeleton's rest space, weighed to its
// bones), and where each bone rests, undone.
struct HumanKit {
  std::string key;
  anim::Skeleton skeleton;
  std::vector<anim::BodyPart> parts;
  std::vector<Mat4> restInverse;
  // the sculpt it was made from, and each of its shapes' morphs at either end ("weight+", "nose-"), made the
  // first time a person takes that shape
  anim::BodySpec spec;
  std::map<std::string, anim::Morph> morphs;
  // each figure asked for (age and sex, docs/HUMAN.md part 2): its skeleton and how each bone was scaled,
  // made the first time a person of that figure is made
  struct Figured {
    anim::Skeleton skeleton;
    anim::FigureScales scales;
    std::vector<Mat4> restInverse;
  };
  std::map<std::string, Figured> figures;
};

float numberIn(Vm& vm, Table* t, const char* k, float otherwise, const std::string& what) {
  Value* v = t->find(k);
  if (!v) return otherwise;
  if (!v->isNumber()) vm.fail(what + ": `" + k + "` should be a number");
  return static_cast<float>(v->n);
}
Vec3 vecIn(Vm& vm, Table* t, const char* k, const std::string& what) {
  Value* v = t->find(k);
  if (!v || !v->isVec()) vm.fail(what + " needs `" + k + "`, a point like vec(0, 1, 0)");
  return v->asVec();
}
bool yesIn(Table* t, const char* k, bool otherwise) {
  Value* v = t->find(k);
  return v ? v->truthy() : otherwise;
}
Vec3 twinOf(Vec3 p) { return Vec3(-p.x, p.y, p.z); }

std::vector<anim::Flesh> fleshFrom(Vm& vm, Value* v, const std::string& what) {
  std::vector<anim::Flesh> out;
  List* l = v ? v->as<List>() : nullptr;
  if (!l) vm.fail(what + " should be a list of pieces, like [{a: vec(0, 1, 0), b: vec(0, 1.2, 0), r: [0.1, 0.08]}]");
  for (size_t i = 0; i < l->items.size(); ++i) {
    Table* t = l->items[i].as<Table>();
    const std::string w = what + ", piece " + std::to_string(i + 1);
    if (!t) vm.fail(w + " should be a table");
    anim::Flesh f;
    if (Value* sv = t->find("skull")) {
      // a skull and the flesh over it: {skull: {parts: [pieces], depths: [{at, depth, both}], scalp, reach}}
      Table* st = sv->as<Table>();
      if (!st) vm.fail(w + ": `skull` should be a table, like skull: {parts: [...], depths: [{at: vec(0, 1.66, -0.1), depth: 5.5 mm}]}");
      anim::Skull skull;
      skull.parts = fleshFrom(vm, st->find("parts"), w + ", its skull's parts");
      if (Value* dv = st->find("depths")) {
        List* dl = dv->as<List>();
        if (!dl) vm.fail(w + ": the skull's `depths` should be a list of {at: vec(..), depth: 6 mm}");
        for (size_t k = 0; k < dl->items.size(); ++k) {
          Table* dt = dl->items[k].as<Table>();
          const std::string dw = w + ", its skull's depth " + std::to_string(k + 1);
          if (!dt) vm.fail(dw + " should be a table, like {at: vec(0, 1.66, -0.1), depth: 5.5 mm}");
          anim::Depth d;
          if (Value* nv = dt->find("name"); nv && nv->isString()) d.name = nv->str();
          d.at = vecIn(vm, dt, "at", dw), d.depth = numberIn(vm, dt, "depth", 0.005f, dw);
          d.reach = numberIn(vm, dt, "reach", 0, dw), d.strength = numberIn(vm, dt, "strength", 1, dw);
          skull.depths.push_back(d);
          if (yesIn(dt, "both", false)) d.at = twinOf(d.at), skull.depths.push_back(d);
        }
      }
      f.lay = yesIn(t, "lay", true);
      skull.scalp = numberIn(vm, st, "scalp", 0.0055f, w), skull.reach = numberIn(vm, st, "reach", 0.02f, w);
      f.skull = std::make_shared<const anim::Skull>(std::move(skull));
    } else {
      f.a = vecIn(vm, t, "a", w), f.b = vecIn(vm, t, "b", w);
      List* r = t->find("r") ? t->find("r")->as<List>() : nullptr;
      if (r && r->items.size() == 2 && r->items[0].isNumber() && r->items[1].isNumber())
        f.ra = static_cast<float>(r->items[0].n), f.rb = static_cast<float>(r->items[1].n);
      else if (t->find("r") && t->find("r")->isNumber()) f.ra = f.rb = static_cast<float>(t->find("r")->n);
      else vm.fail(w + " needs `r`: its radius at each end, like r: [0.1, 0.08]");
    }
    f.wide = numberIn(vm, t, "wide", 1, w), f.deep = numberIn(vm, t, "deep", 1, w), f.blend = numberIn(vm, t, "blend", 0.02f, w);
    f.carve = yesIn(t, "carve", false);
    // how it follows the body's shapes: its size times the first number at -1, times the second at 1
    if (Value* sv = t->find("shape")) {
      Table* st = sv->as<Table>();
      if (!st) vm.fail(w + ": `shape` should be a table, like shape: {weight: [0.9, 1.25]}");
      for (const auto& [name, value] : st->entries) {
        List* two = value.as<List>();
        if (!two || two->items.size() != 2 || !two->items[0].isNumber() || !two->items[1].isNumber() || two->items[0].n <= 0 || two->items[1].n <= 0)
          vm.fail(w + ": its shape `" + name + "` should be two sizes, at -1 and at 1, like [0.9, 1.25]");
        f.shapes.push_back({name, Vec2(static_cast<float>(two->items[0].n), static_cast<float>(two->items[1].n))});
      }
    }
    // the bones it goes with, by name (a twin goes with the twin bones: left_ for right_)
    if (Value* bv = t->find("bones")) {
      List* bl = bv->as<List>();
      if (bl) {
        for (const Value& b : bl->items) f.bones.push_back(vm.show(b));
      } else f.bones.push_back(vm.show(*bv));
    }
    out.push_back(f);
    if (!f.skull && yesIn(t, "both", false)) {
      f.a = twinOf(f.a), f.b = twinOf(f.b);
      for (std::string& b : f.bones)
        if (b.rfind("left_", 0) == 0) b = "right_" + b.substr(5);
        else if (b.rfind("right_", 0) == 0) b = "left_" + b.substr(6);
      out.push_back(f);
    }
  }
  return out;
}

anim::BodySpec bodySpecFrom(Vm& vm, const Value& v) {
  Table* t = v.as<Table>();
  if (!t) vm.fail("human_body() should give a table: {flesh: [...], layers: [...]}");
  anim::BodySpec spec;
  spec.cell = std::clamp(numberIn(vm, t, "cell", 0.004f, "the body"), 0.002f, 0.02f);
  spec.triangles = static_cast<int>(numberIn(vm, t, "triangles", 8000, "the body"));
  // a skull kept with no flesh laid over it (lay: no) is set aside: shown and measured against, never grown
  for (anim::Flesh& f : fleshFrom(vm, t->find("flesh"), "the body's flesh"))
    if (f.skull && !f.lay) spec.skulls.push_back(f.skull);
    else spec.flesh.push_back(std::move(f));
  if (Value* lv = t->find("layers")) {
    List* l = lv->as<List>();
    if (!l) vm.fail("the body's layers should be a list");
    for (size_t i = 0; i < l->items.size(); ++i) {
      Table* lt = l->items[i].as<Table>();
      const std::string w = "the body's layer " + std::to_string(i + 1);
      if (!lt || !lt->find("name")) vm.fail(w + " should be a table with a `name` (shirt, trousers, shoes, hair...)");
      anim::Layer layer;
      layer.name = vm.show(*lt->find("name"));
      layer.thickness = numberIn(vm, lt, "thickness", 0.008f, w);
      layer.ease = numberIn(vm, lt, "ease", 0, w);
      layer.triangles = static_cast<int>(numberIn(vm, lt, "triangles", 3000, w));
      layer.hides = yesIn(lt, "hides", true);
      if (lt->find("flesh")) layer.flesh = fleshFrom(vm, lt->find("flesh"), w + "'s flesh");
      if (Value* cv = lt->find("covers")) {
        List* cl = cv->as<List>();
        if (!cl) vm.fail(w + "'s covers should be a list");
        for (size_t k = 0; k < cl->items.size(); ++k) {
          Table* ct = cl->items[k].as<Table>();
          const std::string cw = w + ", cover " + std::to_string(k + 1);
          if (!ct) vm.fail(cw + " should be a table");
          anim::Cover c;
          c.a = vecIn(vm, ct, "a", cw), c.b = vecIn(vm, ct, "b", cw), c.reach = numberIn(vm, ct, "reach", 0.2f, cw);
          layer.covers.push_back(c);
          if (yesIn(ct, "both", false)) layer.covers.push_back({twinOf(c.a), twinOf(c.b), c.reach});
        }
      }
      if (Value* gv = lt->find("groom")) {
        Table* gt = gv->as<Table>();
        if (!gt) vm.fail(w + "'s groom should be a table: {clumps, top, sides, back, front, width, lift, volume, sweep, fall, wave, seed}");
        anim::Groom& g = layer.groom;
        const std::string gw = w + "'s groom";
        g.on = true;
        g.clumps = std::clamp(static_cast<int>(numberIn(vm, gt, "clumps", static_cast<float>(g.clumps), gw)), 0, 20000);
        g.top = numberIn(vm, gt, "top", g.top, gw), g.sides = numberIn(vm, gt, "sides", g.sides, gw);
        g.back = numberIn(vm, gt, "back", g.back, gw), g.front = numberIn(vm, gt, "front", g.front, gw);
        g.width = numberIn(vm, gt, "width", g.width, gw), g.lift = numberIn(vm, gt, "lift", g.lift, gw);
        g.volume = numberIn(vm, gt, "volume", g.volume, gw), g.sweep = numberIn(vm, gt, "sweep", g.sweep, gw);
        g.fall = numberIn(vm, gt, "fall", g.fall, gw), g.wave = numberIn(vm, gt, "wave", g.wave, gw);
        g.seed = static_cast<uint32_t>(numberIn(vm, gt, "seed", static_cast<float>(g.seed), gw));
      }
      if (layer.flesh.empty() && layer.covers.empty()) vm.fail(w + " needs `covers` (or `flesh` of its own)");
      spec.layers.push_back(std::move(layer));
    }
  }
  return spec;
}

HumanKit& humanKit(Vm& vm) {
  static HumanKit kit;
  Stage& s = stageOf(vm);
  const std::string lib = findLibrary(s.folder);
  const std::string skeletonFile = libraryEntryPath(lib, "human"), bodyFile = libraryEntryPath(lib, "human_body");
  std::string skeletonText, bodyText;
  if (skeletonFile.empty() || bodyFile.empty() || !readText(skeletonFile, skeletonText) || !readText(bodyFile, bodyText))
    vm.fail("a person needs the library's standard human (library/skeletons/human.loop and library/bodies/human_body.loop), and they aren't here");
  const std::string key = skeletonText + '\n' + bodyText;
  if (key == kit.key && !kit.parts.empty()) return kit;
  // each recipe in a little script of its own, on this stage (as `use` would bring it in)
  auto run = [&](const std::string& text, const std::string& file, const std::function<void(Vm&)>& after) {
    Vm sub;
    installStandardLibrary(sub);
    stages()[&sub] = &s;
    registerAnim(sub);
    struct Leave {
      Vm* v;
      ~Leave() { stages().erase(v); }
    } leave{&sub};
    if (!sub.load(text, file)) vm.fail("the library's " + file + " won't load: " + (sub.problems().empty() ? std::string("?") : sub.problems()[0].text()));
    after(sub);
    if (!sub.problems().empty()) vm.fail("the library's " + file + ": " + sub.problems()[0].text());
  };
  run(skeletonText, skeletonFile, [&](Vm&) {});
  auto it = s.skeletons.find("human");
  if (it == s.skeletons.end()) vm.fail("the library's human.loop wrote no skeleton called \"human\"");
  anim::BodySpec spec;
  run(bodyText, bodyFile, [&](Vm& sub) {
    if (!sub.hasGlobal("human_body")) vm.fail("the library's human_body.loop has no function `human_body()`");
    Value v = sub.call(sub.global("human_body"), {});
    if (sub.problems().empty()) spec = bodySpecFrom(sub, v);
  });
  kit.skeleton = it->second;
  kit.parts = anim::makeBody(spec, kit.skeleton);
  kit.spec = spec;
  kit.morphs.clear();
  kit.figures.clear();
  const std::vector<Transform> rest = anim::Pose::rest(kit.skeleton).world(kit.skeleton, Transform());
  kit.restInverse.clear();
  for (const Transform& r : rest) kit.restInverse.push_back(r.matrix().inverse());
  kit.key = key;
  return kit;
}

// One figure's skeleton (docs/HUMAN.md, part 2), made once.
const HumanKit::Figured& figureOf(HumanKit& kit, const anim::Figure& fig) {
  char key[48];
  std::snprintf(key, sizeof key, "%.1f/%.2f", fig.age, fig.female);
  auto it = kit.figures.find(key);
  if (it != kit.figures.end()) return it->second;
  HumanKit::Figured f;
  f.scales = anim::figureScales(kit.skeleton, fig);
  f.skeleton = anim::scaledSkeleton(kit.skeleton, f.scales.bones);
  for (const Transform& r : anim::Pose::rest(f.skeleton).world(f.skeleton, Transform())) f.restInverse.push_back(r.matrix().inverse());
  return kit.figures.emplace(key, std::move(f)).first->second;
}

// One of the standard human's shapes at one end (`up`: at 1, else at -1), made once.
const anim::Morph& morphOf(HumanKit& kit, const std::string& name, bool up) {
  const std::string key = name + (up ? "+" : "-");
  auto it = kit.morphs.find(key);
  if (it == kit.morphs.end())
    it = kit.morphs.emplace(key, anim::morphTo(kit.parts, kit.spec, anim::shaped(kit.spec, {{name, up ? 1.0f : -1.0f}}), kit.skeleton)).first;
  return it->second;
}

// The eyes: dark, wet and bright where the light catches them.
// A material of the person's own, found by its name or made once: `like` a named one, in its own colour
// (sRGB). The eyes, and the clothes a person wears when none are given.
int ownMaterial(Stage& s, const char* name, const char* like, Vec3 colour, float roughness = -1) {
  for (size_t i = 0; i < s.scene.materials.size(); ++i)
    if (s.scene.materials[i].name == name) return static_cast<int>(i);
  Material m;
  if (*like) materialByName(like, m);
  m.name = name;
  m.baseColor = Vec3(srgbToLinear(colour.x), srgbToLinear(colour.y), srgbToLinear(colour.z));
  if (roughness >= 0) m.roughness = roughness;
  s.scene.materials.push_back(m);
  return static_cast<int>(s.scene.materials.size() - 1);
}

// The face's materials (engine/anim/face.h), made once a scene: the eye's white (moist, light passing into
// it), the iris (brown) and pupil, the cornea (clear, a little denser than water), the lashes, the teeth (a
// little light under their enamel), the gums and the tongue (wet, light under them).
int faceMaterial(Stage& s, const char* name) {
  for (size_t i = 0; i < s.scene.materials.size(); ++i)
    if (s.scene.materials[i].name == name) return static_cast<int>(i);
  Material m;
  m.name = name;
  auto colour = [](float r, float g, float b) { return Vec3(srgbToLinear(r), srgbToLinear(g), srgbToLinear(b)); };
  const std::string n = name;
  if (n == "eye white") m.baseColor = colour(0.9f, 0.87f, 0.83f), m.roughness = 0.3f, m.subsurface = 0.4f, m.subsurfaceColor = {1, 0.55f, 0.5f};
  else if (n == "iris") m.baseColor = colour(0.46f, 0.3f, 0.16f), m.roughness = 0.5f;
  else if (n == "pupil") m.baseColor = colour(0.015f, 0.012f, 0.01f), m.roughness = 0.5f;
  else if (n == "cornea") m.baseColor = Vec3(1), m.transmission = 1, m.roughness = 0, m.ior = 1.376f;
  else if (n == "lash") m.baseColor = colour(0.035f, 0.028f, 0.024f), m.roughness = 0.85f, m.specular = 0.1f;
  else if (n == "tooth") m.baseColor = colour(0.9f, 0.87f, 0.78f), m.roughness = 0.22f, m.subsurface = 0.3f, m.subsurfaceColor = {1, 0.85f, 0.7f}, m.clearcoat = 0.4f;
  else if (n == "gum") m.baseColor = colour(0.78f, 0.42f, 0.42f), m.roughness = 0.3f, m.subsurface = 0.5f;
  else if (n == "tongue") m.baseColor = colour(0.76f, 0.4f, 0.4f), m.roughness = 0.38f, m.subsurface = 0.6f;
  s.scene.materials.push_back(m);
  return static_cast<int>(s.scene.materials.size() - 1);
}

}  // namespace

void registerPeople(Vm& vm) {
  // ---- the standard human's skull alone, where a person standing at `at` has it (docs/HUMAN.md, part 4b)
  vm.native("skull", [](Args& a) {
    Stage& s = stageOf(a.vm);
    HumanKit& kit = humanKit(a.vm);
    const int mesh = cachedMesh(s, keyOf("skull", {static_cast<float>(kit.key.size())}), [&] {
      const anim::Skull all = anim::wholeSkull(kit.spec);
      if (all.parts.empty()) a.vm.fail("the library's standard human has no skull");
      // fine enough for the teeth to stand apart, then as light as a prop should be
      Mesh m = anim::skullMesh(all, 0.0009f, 60000);
      return m;
    });
    return place(a, mesh);
  }, "skull(at, material): the standard person's skull, where a person standing at `at` has it");
  // ---- people
  vm.native("person", [](Args& a) {
    Stage& s = stageOf(a.vm);
    if (static_cast<int>(s.people.size()) >= config().anim.maxPeople)
      a.vm.fail("this scene already has " + std::to_string(s.people.size()) + " people, the most allowed", "raise the setting anim.maxPeople");
    Stage::Person per;
    // their figure: how old, a man or a woman (the standard person is a grown man), and how they are built
    anim::Figure fig;
    bool figured = false;
    if (a.get(-1, "age")) fig.age = std::clamp(f32(a.num(-1, "age", 30)), 2.0f, 90.0f), figured = true;
    if (const Value* sx = a.get(-1, "sex")) {
      const std::string w = a.vm.show(*sx);
      if (w == "female" || w == "woman" || w == "girl") fig.female = 1;
      else if (w != "male" && w != "man" && w != "boy") a.vm.fail("a person's `sex` is \"female\" or \"male\", not \"" + w + "\"");
      if ((w == "girl" || w == "boy") && !a.get(-1, "age")) fig.age = 8;
      figured = true;
    }
    figured = figured && (fig.age < 18 || fig.female > 0);
    float h = f32(a.num(-1, "height", figured ? anim::typicalHeight(fig) : 1.75f));
    // the walker, its legs as long as the figure's (a child's hips stand lower)
    const float legs = figured ? figureOf(humanKit(a.vm), fig).scales.legs : 1.0f;
    per.skeleton = std::make_unique<anim::Skeleton>(figured ? anim::figureWalker(h, legs) : anim::humanSkeleton(h));
    per.animator = std::make_unique<anim::Animator>(*per.skeleton);
    per.animator->position = a.vec(0, "at", {});
    per.animator->facing = f32(a.num(-1, "facing", 0));
    per.animator->lift = f32(a.num(-1, "lift", 0));
    Stage* sp = &s;
    per.animator->ground = [sp](float x, float z) { return sp->terrains.empty() ? sp->world.groundHeight : sp->terrains.back().height(x, z); };
    // a person starts settled: standing, their head already the way they face (a walker's head starts facing
    // north and would otherwise be seen turning round to where they face, on the first frames and in a film)
    for (int i = 0; i < 20; ++i) per.animator->update(0.1f);
    int index = static_cast<int>(s.people.size());
    per.animator->onFootstep = [sp, index](int foot, Vec3 at, float strength) {
      std::string surface = sp->people[index].footSurface.empty() ? (sp->terrains.empty() ? sp->groundSurface : std::string("grass")) : sp->people[index].footSurface;
      sp->mixer.play(audio::makeSound("footstep", surface, strength, static_cast<uint32_t>(foot * 131 + at.x * 1000 + at.z * 977)), at, 0.7f, true, false,
                     audio::Category::kFootsteps);
    };
    // the body: the standard human (library/skeletons/human.loop) in its skin and clothes (library/bodies/human_body.loop)
    HumanKit& kit = humanKit(a.vm);
    // their shape: the standard body, morphed as far as each of its sliders is asked (-1 to 1): first what the
    // figure brings (a woman's shape grown; a child's small jaw, nose and brow, round cheeks and little
    // muscle), then the build, then the sliders asked for by name, which have the last word
    std::map<std::string, float> want;
    if (figured) {
      const float young = 1 - anim::grownUp(fig), woman = anim::womanly(fig), w = fig.female;
      want["female"] = woman;
      want["jaw"] = -0.8f * young - 0.45f * w, want["chin"] = -0.5f * young - 0.3f * w, want["nose"] = -0.8f * young - 0.35f * w;
      want["brow"] = -0.9f * young - 0.6f * w, want["cheeks"] = 0.4f * young, want["lips"] = 0.25f * w;
      want["muscle"] = -0.6f * young - 0.35f * w;
      // a small child's baby fat, gone by about six
      const float baby = 1 - smoothstep(2.0f, 6.0f, fig.age);
      want["weight"] = 0.6f * baby, want["cheeks"] += 0.4f * baby;
    }
    if (const Value* bv = a.get(-1, "build")) {
      const std::string b = a.vm.show(*bv);
      float weight = 0, muscle = 0;
      if (b == "slim") weight = -0.7f, muscle = -0.2f;
      else if (b == "heavy") weight = 0.85f;
      else if (b == "muscular") weight = -0.1f, muscle = 0.9f;
      else if (b == "stocky") weight = 0.5f, muscle = 0.5f;
      else if (b != "average") a.vm.fail("a person's `build` is \"slim\", \"average\", \"heavy\", \"muscular\" or \"stocky\", not \"" + b + "\"");
      want["weight"] += weight, want["muscle"] += muscle;
    }
    if (const Value* sv = a.get(-1, "shape")) {
      Table* st = sv->as<Table>();
      if (!st) a.vm.fail("a person's `shape` should be a table of sliders, like shape: {weight: 0.5, nose: -0.3}");
      const std::vector<std::string> names = anim::shapeNames(kit.spec);
      std::string all;
      for (const std::string& n : names) all += (all.empty() ? "" : ", ") + n;
      for (const auto& [name, value] : st->entries) {
        if (std::find(names.begin(), names.end(), name) == names.end())
          a.vm.fail("the standard human has no shape called `" + name + "`", "its shapes are: " + all);
        if (!value.isNumber()) a.vm.fail("the shape `" + name + "` should be a number from -1 to 1");
        want[name] = static_cast<float>(value.n);
      }
    }
    std::vector<anim::BodyPart> parts;
    {
      const std::vector<std::string> names = anim::shapeNames(kit.spec);
      std::vector<std::pair<std::string, float>> amounts;
      std::vector<std::pair<const anim::Morph*, float>> morphs;
      for (const auto& [name, value] : want) {
        const float t = std::clamp(value, -1.0f, 1.0f);
        if (std::fabs(t) < 0.01f || std::find(names.begin(), names.end(), name) == names.end()) continue;
        amounts.push_back({name, t}), morphs.push_back({&morphOf(kit, name, t > 0), std::fabs(t)});
      }
      if (!morphs.empty()) parts = anim::morphed(kit.parts, kit.spec, anim::shaped(kit.spec, amounts), kit.skeleton, morphs);
    }
    if (parts.empty()) parts = kit.parts;
    // their proportions: the standard skin bent onto the figure's skeleton (made once for each figure)
    const anim::Skeleton* bodySkeleton = &kit.skeleton;
    const std::vector<Mat4>* restInverse = &kit.restInverse;
    if (figured) {
      const HumanKit::Figured& f = figureOf(kit, fig);
      anim::scaleBody(parts, kit.skeleton, f.skeleton, f.scales.bones);
      bodySkeleton = &f.skeleton, restInverse = &f.restInverse;
    }
    per.rig = std::make_unique<anim::Rig>();
    if (!per.rig->bind(*bodySkeleton, *per.skeleton, h / 1.75f)) a.vm.fail("the standard human's skeleton is missing a bone the walk needs");
    per.rig->lookWith(per.animator.get());
    per.rig->seed(static_cast<uint32_t>(s.people.size()) + 1);  // each blinks in their own time
    per.rig->face.mouth = std::clamp(f32(a.num(-1, "mouth", 0)), 0.0f, 1.0f);
    per.rig->face.blinks = a.flag(-1, "blinks", true);
    per.rig->settle();
    auto material = [&](const char* field, const char* otherwise) { return materialFrom(a.vm, a.get(-1, field) ? *a.get(-1, field) : a.vm.text(otherwise)); };
    auto wears = [&](const char* field, const char* own, const char* like, Vec3 colour) { return a.get(-1, field) ? material(field, like) : ownMaterial(s, own, like, colour); };
    for (anim::BodyPart& part : parts) {
      int mat;
      if (part.name == "skin" || part.name == "ears") mat = material("skin", "skin");
      else if (part.name == "shirt") mat = material("shirt", "fabric");
      else if (part.name == "trousers") mat = wears("trousers", "trousers", "wool", Vec3(0.2f, 0.19f, 0.18f));
      else if (part.name == "shoes") mat = wears("shoes", "shoes", "leather", Vec3(0.14f, 0.09f, 0.06f));
      else if (part.name == "hair" || part.name == "brows" || part.name == "strands") mat = material("hair", "hair");
      else if (part.name == "eyes") mat = ownMaterial(s, "eye", "", Vec3(0.2f, 0.16f, 0.13f), 0.06f);
      // the face's own parts (engine/anim/face.h)
      else if (part.name == "eye_whites") mat = faceMaterial(s, "eye white");
      else if (part.name == "irises") mat = a.get(-1, "eyes") ? material("eyes", "") : faceMaterial(s, "iris");
      else if (part.name == "pupils") mat = faceMaterial(s, "pupil");
      else if (part.name == "corneas") mat = faceMaterial(s, "cornea");
      else if (part.name == "lashes") mat = faceMaterial(s, "lash");
      else if (part.name == "teeth") mat = faceMaterial(s, "tooth");
      else if (part.name == "gums") mat = faceMaterial(s, "gum");
      else if (part.name == "tongue") mat = faceMaterial(s, "tongue");
      else mat = material(part.name.c_str(), "fabric");
      // each person bends a copy of their own (the live renderer bends a skin once for all its copies)
      s.scene.add(s.scene.addMesh(std::move(part.mesh)), mat);
      s.scene.instances.back().bend = static_cast<int>(s.scene.bends.size());
      s.scene.bends.emplace_back(bodySkeleton->bones.size(), Mat4());
      Stage::Placed pl;
      pl.instance = static_cast<int>(s.scene.instances.size() - 1);
      pl.useQuat = true;
      s.placed.push_back(pl);
      per.body.push_back({static_cast<int>(s.placed.size() - 1), s.scene.instances.back().bend});
    }
    per.restInverse = restInverse;
    s.people.push_back(std::move(per));
    s.update(1e-4f);
    ++s.version;
    return Value::object(a.vm.newThing(&kPersonClass, index));
  }, "person(at, height, age, sex, build, shape, skin, shirt, trousers, shoes, hair, eyes, mouth, blinks, facing): the standard human (one smooth skin and its clothes over the library's standard skeleton, with eyes, lashes, teeth and a tongue), of any age (2 to 90) and sex (\"female\" or \"male\"; \"girl\" and \"boy\" are eight unless `age` says), proportioned as real people are and as tall as most are unless `height` says; `build` is \"slim\", \"average\", \"heavy\", \"muscular\" or \"stocky\", who breathes, walks, looks, blinks and sits; `shape` sets its sliders from -1 to 1 (weight, muscle, jaw, chin, cheeks, nose, lips, brow, ears), `eyes` colours the irises, `mouth` opens it (0 shut, 1 wide), `blinks: no` keeps the eyes open");
}

}  // namespace loop::script::words

namespace loop::script {
StandardHuman standardHuman(Vm& vm) {
  const words::HumanKit& kit = words::humanKit(vm);
  return {&kit.skeleton, &kit.spec};
}
}  // namespace loop::script
