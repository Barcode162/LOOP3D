// The world words: story (registered by installSceneApi, scene_api.cpp).
#include "engine/script/words_internal.h"

namespace loop::script::words {

void registerStory(Vm& vm) {
  // ---- story: lines on screen, questions, the next scene
  vm.native("line", [](Args& a) {
    Stage& s = stageOf(a.vm);
    Stage::UiMessage m;
    m.kind = "line";
    s.story = true;
    if (a.count >= 2) m.speaker = a.vm.show(a.pos[0]), m.text = a.vm.show(a.pos[1]);
    else m.text = a.text(0, "text", "");
    m.speaker = a.text(-1, "speaker", m.speaker);
    // long enough to read: story.textSpeed characters a second (15), at least story.lineMin (2 s)
    const Config::Story& st = config().story;
    size_t chars = 0;
    for (unsigned char ch : m.text) chars += (ch & 0xC0) != 0x80;  // letters, not bytes
    m.seconds = f32(a.num(-1, "seconds", std::max<double>(st.lineMin, chars / std::max(st.textSpeed, 1.0f) + 1)));
    s.ui.push_back(m);
    return Value::number(m.seconds);
  }, "line(\"Mira\", \"The ember has gone out.\"): a line of dialogue on screen; gives back how long it shows");
  vm.native("ask", [](Args& a) {
    Stage& s = stageOf(a.vm);
    Stage::UiMessage m;
    m.kind = "ask";
    s.story = true;
    m.text = a.text(0, "question", "");
    const Value* o = a.get(1, "options");
    List* l = o ? o->as<List>() : nullptr;
    if (!l || l->items.empty()) a.vm.fail("ask() needs a list of options, like ask(\"Which way?\", [\"The woods\", \"The river\"])");
    for (auto& v : l->items) m.options.push_back(a.vm.show(v));
    s.ui.push_back(m);
    return Value();
  }, "ask(question, [options]): buttons appear; `when \"choice\"` gets the number picked (0 = the first)");
  // what the story remembers from scene to scene (survives go_to)
  vm.native("remember", [](Args& a) {
    StoryValue v;
    const Value* x = a.get(1, "value");
    if (!x || x->isNothing()) v.kind = 0;
    else if (x->isNumber()) v.kind = 1, v.n = x->n;
    else if (x->isBool()) v.kind = 2, v.n = x->b ? 1 : 0;
    else v.kind = 3, v.s = a.vm.show(*x);
    storyMemory()[a.text(0, "key", "")] = v;
    return Value();
  }, "remember(\"helped nia\", yes): kept for the rest of the story");
  vm.native("recall", [](Args& a) {
    auto& m = storyMemory();
    auto it = m.find(a.text(0, "key", ""));
    if (it == m.end()) return a.get(1, "otherwise") ? *a.get(1, "otherwise") : Value();
    const StoryValue& v = it->second;
    if (v.kind == 1) return Value::number(v.n);
    if (v.kind == 2) return Value::boolean(v.n != 0);
    if (v.kind == 3) return a.vm.text(v.s);
    return Value();
  }, "recall(\"helped nia\", otherwise: no): what the story remembered");
  vm.native("forget_story", [](Args&) {
    storyMemory().clear();
    return Value();
  }, "forget_story(): start the story's memory afresh");
  vm.native("player", [](Args& a) { return Value::vec(stageOf(a.vm).playerPos); }, "player(): where the player is");
  vm.native("near", [](Args& a) {
    if (stageOf(a.vm).autoplay) return Value::boolean(true);
    Vec3 p = stageOf(a.vm).playerPos, q = a.vec(0, "place", {});
    float r = f32(a.num(1, "within", 2));
    return Value::boolean(sqr(p.x - q.x) + sqr(p.z - q.z) < r * r);
  }, "near(vec(…), within: 2 m): is the player that close (on the ground)?");
  vm.native("usable", [](Args& a) {
    Stage& s = stageOf(a.vm);
    Stage::Usable u;
    u.at = a.vec(0, "place", {});
    u.label = a.text(1, "label", "Use");
    u.within = std::max(0.3f, f32(a.num(2, "within", 2.5)));
    s.usables.push_back(u);
    return Value::number(static_cast<double>(s.usables.size() - 1));
  }, "usable(vec(…), label: \"Talk\", within: 2.5 m): while the player is that close, the screen shows an Interact button "
     "with the label (and E works); pressing it is `when \"use\"`, as ever");
  vm.native("move_player", [](Args& a) {
    Stage& s = stageOf(a.vm);
    bool sit = a.flag(2, "sitting", false);
    if (!s.sitting) s.standAt = s.playerPos;  // where to stand up again
    s.teleportTo = a.vec(0, "at", s.playerPos);
    s.teleportLook = a.vec(1, "look_at", s.teleportTo + Vec3(0, sit ? kSitEyeHeight : 1.6f, -1));
    s.teleport = true;
    s.walkingTo = false;  // carried, not walking
    s.sitting = sit;
    if (sit) s.sitAt = s.teleportTo;
    s.playerPos = s.teleportTo;
    return Value();
  }, "move_player(at: vec(…), look_at: vec(…), sitting: no): carry the player somewhere new (feet at `at`); with sitting: yes, `at` is the top of a seat, the eye 0.75 m above it (kSitEyeHeight), and the player stays there until they push to walk (or move_player again)");
  vm.native("walk_player", [](Args& a) {
    Stage& s = stageOf(a.vm);
    const Value* to = a.get(0, "to");
    if (!to || to->isNothing()) {  // walk_player(nothing): stop where they are
      s.walkingTo = false;
      return Value();
    }
    if (s.sitting) return Value();  // a seated player stays seated
    s.walkTarget = to->asVec();
    s.walkSpeed = f32(a.num(1, "speed", 0));
    float d = std::hypot(s.walkTarget.x - s.playerPos.x, s.walkTarget.z - s.playerPos.z);
    s.walkTime = d / (s.walkSpeed > 0 ? s.walkSpeed : 1.0f) * 2 + 1.5f;  // time enough, twice over
    s.walkingTo = true;
    return Value();
  }, "walk_player(to: vec(…), speed): the player walks there by themselves, the look left free; pushing the stick takes over; walk_player(nothing) stops");
  vm.native("player_walking", [](Args& a) { return Value::boolean(stageOf(a.vm).walkingTo); },
            "player_walking(): is the player still on their way (see walk_player)?");
  vm.native("player_sitting", [](Args& a) { return Value::boolean(stageOf(a.vm).sitting); },
            "player_sitting(): is the player sitting (see move_player)?");
  vm.native("go_to", [](Args& a) {
    stageOf(a.vm).nextScene = a.text(0, "scene", "");
    return Value();
  }, "go_to(\"the woods\"): load the scene file scenes/the woods.loop next");
  vm.native("clear_lines", [](Args& a) {
    Stage::UiMessage m;
    m.kind = "clear";
    stageOf(a.vm).ui.push_back(m);
    return Value();
  }, "clear_lines(): takes every line of dialogue off the screen");
}

}  // namespace loop::script::words
