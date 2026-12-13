#pragma once
// Models from files: glTF 2.0 binary (.glb), read by our own code. Meshes
// (triangles, any node tree, its transforms baked in), metal/roughness
// materials (colour, metal, roughness, emission with
// KHR_materials_emissive_strength, KHR_materials_specular's strength, alpha), and their pictures (JPEG and PNG,
// our own decoders). A skinned model brings its skeleton (every skin's
// joints, resting where the skin was made), each point's pulls (up to 8
// bones), and its animations as recorded tracks of those bones; a shape
// that hangs from a bone without a skin of its own follows that bone.
// engine/anim/rig.h makes the skeleton and the moves the engine plays.
#include <cstdint>
#include <string>
#include <vector>

#include "engine/core/image.h"
#include "engine/core/math.h"
#include "engine/geometry/mesh.h"

namespace loop {

struct GltfMaterial {
  std::string name;
  Vec4 baseColor{1, 1, 1, 1};     // linear, alpha in w
  float metallic = 1, roughness = 1;
  Vec3 emissive{0};                // times emissiveStrength already
  int baseTexture = -1, metalRoughTexture = -1, normalTexture = -1, emissiveTexture = -1;  // GltfModel::textures
  enum class Alpha { kOpaque, kMask, kBlend } alpha = Alpha::kOpaque;
  float alphaCutoff = 0.5f;
  bool doubleSided = false;
  float specular = 1;              // KHR_materials_specular: the mirror's strength (1: glTF's 4%; skin about 0.7)
  float roughnessMin = 0;          // not glTF's: a correction the scene may give
  std::string like;                // not glTF's: which of our materials it behaves like ("skin"), from extras.loop.like
};

// A bone of the skeleton a model's skin follows (the joints of its skins).
struct GltfBone {
  std::string name;
  int parent = -1;  // the bone it hangs from (always earlier in the list), -1 for a root
  Mat4 rest;        // where it rests in the model's space: the pose its skin was made in (its bind matrix undone)
  Mat4 pre;         // the model's other nodes between its parent bone (or the model's root) and its own node
  Mat4 still;       // its own node as the file leaves it, before any animation moves it
};

// One recorded value of one bone over time (a glTF animation channel).
struct GltfTrack {
  int bone = -1;
  char path = 'r';  // 't' its place, 'r' its turn (x, y, z, w), 's' its size
  char way = 'l';   // 'l' straight between keys, 's' held to the next, 'c' a cubic spline (in-slope, value, out-slope)
  std::vector<float> times, values;
};

struct GltfAnimation {
  std::string name;
  std::vector<GltfTrack> tracks;
  float length = 0;  // its last key's moment (seconds)
};

struct GltfModel {
  // One mesh per material (every primitive using it, merged), so a model is
  // a few draws however many nodes it had.
  struct Part {
    Mesh mesh;
    int material = -1;  // index into materials, -1 = glTF's default
  };
  std::vector<Part> parts;
  std::vector<GltfMaterial> materials;
  std::vector<Texture> textures;  // one per glTF texture (decoded, or packed: see loadGlb)
  // A skinned model: its parts that bend carry pulls (bone numbers into `bones`),
  // their points where the skin rests. Empty for a model that never bends.
  std::vector<GltfBone> bones;
  std::vector<GltfAnimation> animations;
  AABB bounds() const;
};

// Reads a .glb from bytes. False with a plain reason. `decodePictures` false
// leaves each picture packed (Texture::packed) for decodeTextures to decode
// with a scene's others, on every core.
bool loadGlb(const std::vector<uint8_t>& bytes, GltfModel& out, std::string* error = nullptr, bool decodePictures = true);
bool loadGlbFile(const std::string& path, GltfModel& out, std::string* error = nullptr);

}  // namespace loop
