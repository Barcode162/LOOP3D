#pragma once
// Looped Script's words for making a world: shapes with real materials,
// land, forests, rocks, lamps, the sun, sky and fog, a physical camera,
// a film look, cinematic shots and renders. A script fills a Stage; the
// live player draws it every frame (things scripts move, move), and the
// `loop` command renders its stills and films with the cinema renderer.
//
//   let oak = material("oak")
//   box size: vec(2, 0.05, 1), at: vec(0, 0.75, 0), material: oak
//   sun elevation: 12 deg, toward: 200 deg
//   camera at: vec(0, 1.6, 4), look_at: vec(0, 0.8, 0), lens: 35 mm
//   look "golden"
//   render file: "table.png", quality: "cinema"
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "engine/anim/anim.h"
#include "engine/anim/body.h"
#include "engine/anim/clip.h"
#include "engine/anim/creature.h"
#include "engine/anim/moves.h"
#include "engine/anim/skeleton.h"
#include "engine/anim/skin.h"
#include "engine/core/json.h"
#include "engine/audio/audio.h"
#include "engine/game/fight.h"
#include "engine/game/hero.h"
#include "engine/game/mind.h"
#include "engine/audio/music.h"
#include "engine/geometry/terrain.h"
#include "engine/physics/physics.h"
#include "engine/render/scene.h"
#include "engine/render/shots.h"
#include "engine/script/vm.h"

namespace loop::script {

struct RenderRequest {
  std::string file;
  int width = 1920, height = 1080, samples = 256;
  int bounces = 8;
  bool denoise = true, dispersion = true, motionBlur = true;
  bool film = false;  // render every frame of the shots
  float at = 0;       // script time to render at (stills)
};

// How far above a seat's top the eye sits when the player sits.
constexpr float kSitEyeHeight = 0.75f;

struct StreamedWorld;  // a generated world, its land and trees streamed round the player (scene_api.cpp)

struct Stage {
  Scene scene;
  std::shared_ptr<StreamedWorld> streamed;  // world(): made a chunk at a time where the player goes
  void streamWorld();
  Film film;
  std::vector<RenderRequest> renders;
  std::deque<HeightMap> terrains;  // a deque: physics keeps pointers into it
  std::map<int, int> terrainDrawn;  // a terrain's number: the instance that draws it (one mesh; `road` redraws it)
  std::vector<RoadLine> roads;      // the word `road`: plants made after one keep off it
  // How far (x, z) is outside the nearest road's edge (negative: on one); very far with no roads.
  float roadGap(float x, float z) const;
  struct Placed {
    int instance;
    Vec3 position{0}, scale{1};
    Vec3 rotation{0};  // yaw, pitch, roll (rad)
    bool visible = true;
    std::string name;
    // what it is, for physics: 'b' box (size), 's' sphere (radius), 'c' capsule, 'm' other
    char kind = 'm';
    Vec3 size{1};
    int body = -1;     // physics body when solid
    bool useQuat = false;
    Quat quat;
    Vec3 lastVelocity{0};
    bool collide = false;
    std::vector<int> moreInstances;  // a model's other parts, moved with it
    int line = 0;  // the script line that placed it (0: the engine made it, like a person's limbs)
    // The one clock: where it is drawn now (its last placement) and where it
    // was at the end of the step before it last moved, so the drawing can
    // blend between the two; the step it last moved in.
    Vec3 drawnPos{0}, drawnScale{1}, prevPos{0}, prevScale{1};
    Quat drawnQuat, prevQuat;
    uint64_t movedAt = ~0ull;
    bool queued = false;  // in `moved`, waiting for the drawing to take it
  };
  // People: a skeleton, its animator and the shapes that make the body.
  struct Person {
    std::unique_ptr<anim::Skeleton> skeleton;
    std::unique_ptr<anim::Animator> animator;
    // the body: the standard human's bones put where the walker's joints are, and its skin and clothes
    // (placed index, its bones' matrices in Scene::bends)
    std::unique_ptr<anim::Rig> rig;
    std::vector<std::pair<int, int>> body;
    const std::vector<Mat4>* restInverse = nullptr;
    std::vector<Transform> bones;
    Vec3 walkTo{0};
    bool walking = false;
    float speed = 1.4f;
    std::string footSurface;  // "" = from the ground's material
    bool visible = true;
    // a fighter's body (the game kit): its fighting moves over its walk
    int fighter = -1;
    std::unique_ptr<anim::Moves> moves;
    anim::Act act;
    std::vector<Transform> joints;  // its joints' world places this step (riders follow them)
  };
  std::vector<Person> people;
  // Four-legged animals (the word `beast`; engine/anim/creature.h): a trunk
  // and a head (round shapes), and a neck, a tail and four legs (capsules).
  struct Beast {
    std::unique_ptr<anim::Creature> body;
    std::vector<int> parts;  // placed: trunk, head, then the limbs (neck, tail, each leg's two parts)
    std::vector<float> lengths;  // each limb's length as made (its capsule stretches to what it spans)
    Vec3 walkTo{0}, was{0};
    bool walking = false;
    float speed = 1.2f;
    bool visible = true;
    int fighter = -1;
  };
  std::vector<Beast> beasts;
  void updateBeasts(float dt);
  // Things that ride on a body (the word `attach`): a sword in a hand, a
  // lantern at a belt, tusks on a boar's head. Each step they go where their
  // part goes, turned with it; lamps too.
  struct Rider {
    std::vector<std::pair<int, Transform>> things;  // placed things, and where each sits in the part's frame
    std::vector<std::pair<int, Vec3>> lamps;        // lights, and where
    char on = 'p';  // 'p' a person's bone, 'h' a person's hand (its blade's grip), 'b' a beast's trunk (0) or head (1)
    int index = -1, part = -1;
  };
  std::vector<Rider> riders;
  bool partFrame(char on, int index, int part, Transform& out) const;
  void updateRiders();
  void updateRider(Rider& r);  // one rider onto its part, now
  // ---- The game kit (engine/game; its words: words_game.cpp): fighters,
  // their minds, the hero the player steers, and what shows each of them.
  struct Play {
    game::Arena arena;
    std::vector<game::Mind> minds;
    std::vector<int> mindOf;  // each fighter's mind, or -1
    // what shows each fighter: 'p' a person, 'b' a beast, 't' a thing, 'g' a
    // model, 'n' nothing; a thing rocks back when struck
    struct Body {
      char kind = 'n';
      int index = -1;
      float flinch = 0, downFor = 0, level = 0;
      Vec3 restAt{0};
      Quat restTurn;
      std::vector<std::pair<int, Transform>> restParts;  // a model's parts where they stand
      anim::Spring rock;
    };
    std::vector<Body> bodies;
    bool hasHero = false;
    game::Hero hero;
    game::HeroInput input;  // the controls, set by the player each frame (presses wait for a step to take them)
    game::FollowCamera camera;
    Vec3 heroWas{0};        // the hero's feet one step ago (the camera blends between)
    int hands = 1;          // the hero's blades: 1 in one hand, 2 in both, 3 one in each
    float blade = 1.0f;     // their length (metres)
    // numbers that rise from a hit and fade
    struct Floater {
      Vec3 at{0};
      float age = 0, amount = 0;
      bool crit = false, blocked = false, heal = false, mine = false;  // mine: the hero was hit
    };
    std::vector<Floater> floaters;
    std::vector<int> sparks;  // placed: glowing beads flashed where blows land
    std::vector<float> sparkAge;
    int nextSpark = 0;
    float hitStop = 0;  // seconds the fight holds still (a blow landing)
    int specialsHeard = 0;  // the hero's specials the script has heard of
    float shake = 0;    // how hard the view shakes (it fades)
    float hitStopTime = 0.06f, hitStopCrit = 0.1f;
    Rng rng{0x2545f4914f6cdd1dULL};
  };
  Play play;
  // The fight's step, before the bodies are laid out: the controls, the
  // minds, the swings and what they hit (hits and deaths go to the script).
  void updatePlay(float dt);
  // Events for the script (set by the words): "hit", "death", "stand".
  std::function<void(const char* event, const game::Hit* hit, int fighter)> gameEvent;
  // Moves a walking body through the world (sliding along walls, stepping up
  // ledges); `feet` on the floor. The floor under a point (NaN: none).
  Vec3 moveBody(Vec3 feet, Vec3 move, float radius, float height) const;
  float floorAt(Vec3 feet) const;
  // A model of several parts (a tree's bark and leaves, a flower, a log, a
  // whole meadow of grass): one handle moves or hides them all.
  // The word `group` makes one too: everything placed in its block (things,
  // lamps, the groups inside it), measured from its place and turn.
  struct Group {
    std::vector<int> parts;  // placed indices
    Vec3 position{0};
    bool visible = true;
    float turn = 0;               // about the upright axis (rad)
    std::vector<int> lights;      // lamps that move, turn and go dark with it
    std::vector<int> children;    // groups made inside it
    std::vector<float> litLumens; // the lamps' lumens while it is hidden
    std::string name;
  };
  std::vector<Group> groups;
  // Clips of keys playing on things, lamps and groups (the words `clip` and
  // `key`; engine/anim/clip.h). Each step a playing clip moves on and puts
  // its target where its keys say; the same in film and live.
  struct Playing {
    anim::Clip clip;
    char kind = 't';    // 't' a thing, 'l' a lamp, 'g' a group, 'n' a clip by name, on nothing yet
    int target = -1;    // which one (placed, light or group index)
    int line = 0;       // the script line of its `clip`
    double moment = 0;  // the clip's own time, in seconds
    double speed = 1;   // 1 forwards, -1 backwards
    bool playing = true;
    bool moving = false;  // it changed its target in the last step
    bool starts = true;      // what its line says: it plays from the start (`play: no` waits to be started)
    double startSpeed = 1;   // and at this speed
  };
  std::deque<Playing> clips;
  // Standard skeletons by name (the words `skeleton` and `bone`; engine/anim/skeleton.h).
  std::map<std::string, anim::Skeleton> skeletons;
  // Skins (the words `skin` and `pose`): a thing whose shape follows a skeleton that stands with it.
  struct Skinned {
    int placed = -1;         // the thing
    int bend = -1;           // its bones' matrices in Scene::bends
    std::string skeleton;    // by name, in `skeletons`
    Transform root;          // where the skeleton stood when the skin was made
    Mat4 meshToWorld;        // and where the thing was
    anim::Pose pose;         // its bones now
    // the move it acts (the word `act`): one of its skeleton's recorded moves, eased in from the pose it had
    int act = -1;            // in moves[skeleton], -1: none
    double actTime = 0;      // the move's own moment
    double actSpeed = 1;
    bool actLoop = false;
    anim::Pose from;         // the pose it eases from
    float eased = 1, easeFor = 0;  // how far it has eased in (0 to 1), over how long (seconds)
  };
  std::vector<Skinned> skinned;
  // Moves recorded in model files, by the skeleton they are for: a skinned
  // model brings its skeleton named as its file (engine/anim/rig.h).
  std::map<std::string, std::vector<anim::Clip>> moves;
  void updateActs(float dt);     // each acting skin's move, a step on
  void bendSkin(int i);          // its pose into the scene's matrices
  std::vector<anim::BoneSpec> bonesBeingRead;  // the bones of the skeleton whose lines are being read
  bool readingBones = false;
  std::vector<int> clipsBeingRead;  // clips whose lines are being read: `key` adds to the last
  // Puts a clip's target where the clip is at its moment. True when something changed.
  bool showClip(int clip);
  // Sets a clip's moment and shows it, without the world's time moving (scrubbing).
  void seekClip(int clip, double moment);
  void updateClips(float dt);
  // Moves and turns a group about its own place: its things, lamps and inner groups.
  void placeGroup(int group, Vec3 position, float turn);
  void showGroup(int group, bool visible);
  // Small creatures the engine moves itself each step (no script needed):
  // butterflies (a body and two flapping wings) and fireflies (glowing motes).
  struct Critter {
    char kind = 'b';            // 'b' butterfly, 'f' firefly
    std::vector<int> parts;     // placed: body, left wing, right wing (butterfly) or the mote
    Vec3 home{0}, pos{0}, vel{0}, target{0};
    float radius = 2, height = 1, phase = 0, speed = 1, size = 1, wait = 0;
    uint32_t seed = 1;
    bool visible = true;
  };
  std::vector<Critter> critters;
  void updateCritters(float dt);
  struct SoundRef {
    int mixerId;
    Vec3 at{0};
    float volume = 1;
  };
  std::vector<SoundRef> sounds;
  physics::World world;
  audio::Mixer mixer;
  audio::Sequencer music;   // tempo and tracks (engine/audio/music.h), in time with the world
  uint32_t musicSeed = 1;
  std::string groundSurface = "stone";
  bool collidersDirty = false;
  std::map<std::string, int> meshCache;  // shapes already made (shared between copies)
  // Models already read (file → its parts as mesh and material), so 276
  // bottles cost one read and share their meshes.
  std::map<std::string, std::vector<std::pair<int, int>>> modelCache;
  std::map<uint64_t, int> textureByContent;
  std::map<std::string, Json> materialTables;  // models' materials.json, by path
  // Invisible things to bump into (blocker): a box mesh and where it stands.
  std::vector<std::pair<int, Mat4>> blockers;  // the same picture in two models is kept once
  std::string folder;  // where the scene's own files are (models): set by the host, "" = here
  // Moves the living world on by one step of the fixed clock: physics,
  // people, critters, sounds. Call after the script's update for the same
  // step; `steps` counts them.
  void update(float dt);
  uint64_t steps = 0;
  // What moved since the drawing last asked, and where to draw it: every
  // instance of those things with its transform, blended `alpha` (0..1) of
  // the way from where it was at the step before the last to where it is
  // (alpha = how far the clock is into the next step). Things still blending
  // come back next time with their final place. Clears the list.
  void takeMoves(float alpha, std::vector<int>& instances, std::vector<Mat4>& transforms);
  void setListener(const Camera& cam);
  // Decodes the models' pictures still waiting, all at once on every core
  // (a scene's script places its models first). Call before the scene is
  // drawn or rendered; cheap when none wait. Returns how many couldn't be read.
  int decodePictures(std::string* error = nullptr) { return decodeTextures(scene.textures, error); }
  std::vector<Placed> placed;   // shape things → instances
  std::vector<int> moved;       // placed things moved since the drawing took them (see takeMoves)
  std::vector<int> blending_;   // placed things drawn part-way last time
  uint64_t version = 0;         // bumps on any change (the live renderer re-reads)
  uint64_t transformsVersion = 0;  // only placements moved
  uint64_t lightsVersion = 0;      // only lamps changed
  uint64_t bendsVersion = 0;       // only skins' bones moved (Scene::bends)
  std::string title = "Untitled";
  std::string mode = "game";    // "game" or "movie"
  // For the page: lines to show, questions to ask, the next scene to load.
  struct UiMessage {
    std::string kind;     // "line", "ask", "clear"
    std::string speaker, text;
    std::vector<std::string> options;
    float seconds = 0;
  };
  std::vector<UiMessage> ui;     // taken by the player each frame
  std::string nextScene;         // set by go_to
  Vec3 playerPos{0};             // where the player is (the player sets it each frame)
  // usable(): places the player can use (talk, open, pick up); the screen shows
  // an Interact button, with the label, while one is within reach
  struct Usable {
    Vec3 at{0};
    float within = 2.5f;
    std::string label;
  };
  std::vector<Usable> usables;
  // The usable place nearest the player and within its reach, or -1.
  int nearestUsable() const {
    int best = -1;
    float bestD = 1e30f;
    for (size_t i = 0; i < usables.size(); i++) {
      float dx = usables[i].at.x - playerPos.x, dz = usables[i].at.z - playerPos.z;
      float d = std::sqrt(dx * dx + dz * dz);
      if (d <= usables[i].within && d < bestD) bestD = d, best = static_cast<int>(i);
    }
    return best;
  }
  bool autoplay = false;         // `loop play` and script.autoplay: the player is always near enough
  // move_player(): the player is carried somewhere new (the player takes it)
  bool teleport = false;
  Vec3 teleportTo{0}, teleportLook{0, 0, -1};
  // Sitting (move_player(..., sitting: yes)): the player is on a seat, `sitAt`
  // its top, and does not walk. `standAt` is where they stood just before, and
  // where they are put back when they stand up.
  bool sitting = false;
  Vec3 sitAt{0}, standAt{0};
  // walk_player(to): the player walks there by themselves (feet on the ground,
  // the look left free) until they arrive, push the stick, or give up when
  // something is in the way (walkTime runs out). walkSpeed 0: the walk speed.
  bool walkingTo = false;
  Vec3 walkTarget{0};
  float walkSpeed = 0, walkTime = 0;
  // One step of that walk: the velocity wanted on the ground (y 0) for feet at
  // `feet`, easing in over the last half metre; it stops (walkingTo = false)
  // within 12 cm or when walkTime runs out. `speed` is the walk speed in use.
  Vec3 walkStep(Vec3 feet, float speed, float dt) {
    if (!walkingTo) return Vec3(0);
    Vec3 d(walkTarget.x - feet.x, 0, walkTarget.z - feet.z);
    float dist = length(d);
    walkTime -= dt;
    if (dist < 0.12f || walkTime <= 0) {
      walkingTo = false;
      return Vec3(0);
    }
    float v = walkSpeed > 0 ? walkSpeed : speed;
    return d * (v * std::min(1.0f, dist / 0.5f) / dist);
  }
  bool story = false;            // the script has spoken a line or asked (a story scene)
  void updateTransform(int placedIndex);
  // What a ray meets first: the placed thing (its index) whose triangles it
  // hits nearest, or -1. Hidden things are passed through. For the editor's
  // tap-to-select; `distance` gets how far along the ray.
  int pick(const Ray& ray, float* distance = nullptr) const;
  // A tap on the view, as the event `when "tap"` hears: a table with `name`
  // (the thing's name, "" if it has none or nothing was hit), `at` (the point
  // hit; the ray's point 100 m out when nothing was hit), `distance` (metres
  // from the eye; infinity when nothing was hit) and `hit` (yes or no). It
  // follows pick: hidden things are passed through, but a thing with
  // `collide: no` can still be tapped.
  Value tap(Vm& vm, const Ray& ray) const;
};

// Adds every world-making word to `vm`, filling `stage`.
void installSceneApi(Vm& vm, Stage& stage);

}  // namespace loop::script
