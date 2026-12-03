# The new foundation: Loop3D, rebuilt

The owner's word, 2026-12-03: *completely restart, because the lighting is wrong. A full revamp that fits the
vision, so Loop3D becomes far more than it is. Use what's here as a stepping stone, but replace it: new
foundations made of better material.*

**Status: agreed 2026-12-03, as an upgrade.** The owner's second word, the same day: *"I worked on a moving
light that looked good in motion, I liked it, so let's upgrade everything; and go ahead and make the game
fully."* So the engine is **upgraded in place**, not thrown away: every part is measured against the bar below,
the good parts are kept and raised, the weak ones are replaced. The first thing kept is the moving lamp light
(the Dark Room: soft lamp shadows that follow a moving lamp, bounced light that keeps up with it). Swordbound is
built on the engine at the same time, and its needs set the order. This page comes after `docs/NORTH.md`;
`docs/PIPELINE.md` and the order in `PLAN.md` are kept as history.

## 1. Why restart (the cause, not the symptom)

- **The light disagrees with itself.** Loop3D has a slow, exact film renderer and a fast live one. On the 14 test
  scenes the live picture is plainly different from the film picture of the same view: 17 on the difference
  score on average, 31 in the light showcase (2 is barely visible, 10 plainly different; `perf/score.md`).
- **It's slow where it matters.** On the iPhone, The Woods ran at 6 frames a second (`perf/runs.json`).
- **The cause underneath both:** the live picture grew one trick at a time (41 techniques given jobs,
  `docs/PIPELINE.md`) on a frame that was never designed around one model of light. Each trick lights things its
  own way; the errors pile up where nobody can see which piece made them; and the phone's time was measured after
  building instead of planned before. Patching one trick can't fix that. The frame itself has to change.

## 2. What's different this time (the better material)

1. **One model of light, everywhere.** The same materials, lamps, units and camera in play, in film and in the
   editor. A lamp is so many lumens, the sun so many lux, and the camera has an exposure like a real one. Nothing
   is tuned scene by scene to look right.
2. **The exact answer first.** The film renderer is rebuilt first, as the ruler. Each live layer is measured
   against film's picture of *that same layer* (direct light alone, then shadows, then one bounce...), so an
   error is caught in the layer that made it.
3. **Layer by layer, each proven before the next.** A layer is finished when it scores under 2 against film on its
   test scenes, fits its time on the phone, and passes the owner's eye. Only then does the next layer start.
4. **The phone's time is planned before the code.** Every step of a frame gets its share of the 16.7 ms (60
   frames a second) up front, and is timed on the real iPhone from the first day. A step over its share is
   redesigned, not patched.
5. **One shape of the world, shared by everything.** Beside the full models, the engine keeps one light copy of
   each world's shape: small blocks that each know how far away the nearest surface is (a *distance field*).
   Bounced light, soft light from big lamps, reflections, fog, sound echoes, grass and gravel that scatter, and
   enemies finding their way all ask the same copy. It's built once and used by every domain.
6. **Shaped for the destination** (NORTH 1 and 5). A world can run on a server as well as on the phone, land loads
   in pieces as you move, and many players share it. Swordbound's co-op and creators' land stand on this from the
   first line instead of being bolted on later.

## 3. The light: where it's going

Measured against the best that exists, reaching for what nobody has done (NORTH 2).

- **Units and camera:** real light units, exposure like a camera, and the film look (AgX) turning light into the
  picture. *Best that exists:* film and big-studio games.
- **Materials:** one formula for how every surface returns light (rough, shiny, metal, then skin, cloth and clear
  coat), the same live and in film. *Best:* film renderers.
- **Sun and sky:** one model of the air gives the sky's colour and the sunlight at every hour. *Best:* big-studio
  games.
- **Lamp shadows:** soft shadows whose edges widen with distance, for every lamp, moving or not, plus contact
  shadows for small detail. *Best:* big-studio games. *Reaching for:* every lamp soft and movable on a phone.
- **Bounced light:** light stored in the world's shape, kept up to date only where something changes, and
  gathered for every pixel. Colour bleeds from wall to floor, corners darken by the right amount, and light
  bounces many times. *Best:* Unreal's Lumen, on computers and consoles. *Reaching for:* **fully moving bounced
  light on a phone, in a browser, at 60 frames a second. As far as we know, nobody ships that.**
- **Reflections:** from the same stored light, sharpened on screen. *Best:* Lumen.
- **Fog:** lit by the same lamps and stored light. *Best:* big-studio games.
- **Sharpness:** drawn at about half to 60% size, rebuilt to full size from past frames. *Best:* FSR and DLSS.
- **Styles:** realistic, cel-shaded and stylised side by side, as a layer over the same light (NORTH 3).

## 4. The whole engine, in order (light first)

1. **Ground floor:** the core (maths, memory, threads), the graphics-chip layer (WebGPU), the frame plan (steps
   with budgets and timers), and the film renderer (the ruler).
2. **Light:** the layers of section 3, in that order.
3. **World:** one world format (text is the source), things kept in flat tables, a fixed-step clock that can run
   on a server, and land in pieces.
4. **Motion:** skeletons, blending, feet that find the ground, weight and impact (a hit makes a fighter stumble
   and recover).
5. **Physics:** bodies and characters, then grass and gravel that scatter and stay where they fall.
6. **Language:** Looped Script keeps its words; the machinery that reads them is rebuilt on the new core.
7. **Editor and assistant:** on the phone, the right tool at the right time; plain words become clean script.
8. **Swordbound, alongside all of it** (the owner: "make the game fully"). Its plan pack is in the private
   `Barcode162/SwordBound` repo; the game is `projects/swordbound/`. Each layer above is proven in its scenes:
   the training yard proves motion and combat, Lanternfall at night proves the moving lamp light.

## 5. What carries over (the stepping stone) and what's replaced

- **Kept:** NORTH and the working rules; the test scenes (the measuring set); the Looped Script language and every
  library and project recipe (text is the source, so they come back to life on the new engine); the lessons in
  `LOG.md`; the recording page and the phone timings; the checks and publishing tools, updated.
- **Kept and raised first:** the moving lamp light the owner liked (soft lamp shadows that follow a moving lamp,
  bounced light that keeps up), the walking body, the sound synth and music, people, skeletons and clips.
- **Upgraded in place:** each part of the engine is measured (its score against film, its time on the phone);
  what falls short is rebuilt to the bar of sections 2 and 3, one part at a time, and the old code it replaces
  is removed in the same goal (the history keeps it forever). There is never a second engine beside the first.

## 6. The light upgrade, layer by layer

The ruler (the film renderer and `loop score`) and the phone's step timings (the Budget page) already exist, so
the upgrade starts at the layers. Each is scored against film with only that layer's light switched on.

1. **Every material:** five balls from rough to mirror, in plastic and in metal, each within 2 of film, in real
   light units through the film look. *Idea: one formula for how every surface returns light.*
2. **Lamp shadows,** starting from the moving lamp the owner liked: soft edges that widen with distance, for
   every lamp. *Idea: a shadow's edge softens with distance from what casts it.*
3. **Sun and sky** from one model of the air, at any hour. *Idea: the sky's colour and the sunlight are the same
   air.*
4. **The world's shape** (the distance field). *Idea: light needs the shape, not every leaf.*
5. **Bounced light** from the shape, many bounces, keeping up with moving lamps. *Idea: bounced light is most of
   what makes a room look real.*
6. **Reflections, fog, then sharpness and 60 fps** in the test room, the Glade and Swordbound's fields.

## 7. For builders: the technical shape

**Where things go.** Upgrades happen where the parts already live (`engine/`, `web/`, `tools/`, `tests/`); a
part rebuilt to the bar replaces the old one in the same goal. New engine pieces for games (the role-playing kit
Swordbound needs: health, hits, meters, minds, loot, saving) go in `engine/game/` and never name a project.

**Frame plan, iPhone 15 Pro Max, 16.7 ms of graphics-chip time.** These are design targets, timed on the phone
from goal 1; the frame plan sets the drawing size from measured times.

- See and draw once (visibility buffer, clusters, two-pass occlusion): 2.0 ms
- Shadows (sun cascades and a lamp atlas, cached where nothing moved): 2.5 ms
- The world's shape and stored light, only where something changed: 1.5 ms
- Gather bounced light for the screen (screen probes, filtered): 2.5 ms
- Light every pixel once (materials, lamps, bounce, contact shadows): 3.0 ms
- Reflections: 1.0 ms
- Fog and sky: 1.0 ms
- Rebuild full size from past frames: 1.0 ms
- Film look (bloom, exposure, AgX) and the interface: 0.7 ms
- Spare: 1.5 ms

**Light, in builder's words**
- Photometric units (lux, lumens, candela), EV100 exposure, histogram auto-exposure with physical limits, AgX.
  Linear float16 throughout; sRGB out, Display P3 where the canvas allows it.
- One BSDF: GGX with height-correlated Smith and multiple-scattering energy compensation, plus a diffuse lobe;
  then clear coat, sheen and subsurface. The live side is WGSL and the native film is C++. That's one formula
  written twice, a named exception, with a test proving the two agree to 1e-4.
- The ruler: a progressive path tracer in WebGPU compute (watchable on the phone) and a small native C++ build for
  tests in seconds. Each layer is scored against film with the same light paths switched on (`score` as today:
  ΔE in CIELAB, brightness-matched).
- Shadows: sun cascades (three on Phone) with cached static casters and a dynamic overlay, blocker-search
  penumbrae, a lamp shadow atlas with cached static depth, and screen-space contact shadows.
- The world's shape: sparse distance-field bricks in clipmap levels around the camera, built on the graphics
  chip from meshes, plus a small field per moving object. Surface colour and emission are kept beside the
  distance for the light.
- Stored light: a world-space radiance cache (probes on the clipmap, or a hash grid) given a fixed number of rays
  a frame through the distance field. Hits read the cache, so bounces add up over frames; the change tracker
  sends rays first where a lamp or object changed (live light, per `CLAUDE.md`).
- Screen gather: screen probes every 16 px with a short screen trace, then the distance field, then the cache.
  Filtered across space and time, integrated per pixel with its material. Ambient occlusion comes from the same
  gather.
- Reflections: rough ones from the screen probes; smooth ones from a screen trace with a distance-field fallback.
- Fog: a froxel volume lit by the shadowed lamps and the cache, reprojected over time.
- Sharpness: temporal upscaling with reactive masks, from about 0.5 to 0.6 scale.

**Phone facts to check at goal 1, written down when found:** `shader-f16` (use half precision wherever it holds);
timestamp queries (if Safari has none, time steps with submitted-work callbacks); storage buffers per stage (the
old notes say 8); workgroup memory (32 KB); threads (WebAssembly threads need cross-origin isolation, which GitHub
Pages can't set by header, so a service worker sets it or the core runs on one thread).

**World core (when its turn comes):** components in flat tables (structure of arrays), a fixed 60 Hz tick,
snapshots and deltas from day one (save, rewind, network), and streaming cells. The server is the same core built
natively without a screen.

**Every goal:** framed, working, finished (NORTH 4), never called finished while only working; quick checks in
seconds as you go; picture checks on a schedule; one line in `LOG.md`.
