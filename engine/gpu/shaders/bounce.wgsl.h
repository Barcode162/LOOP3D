#pragma once
// Part of the live renderer's shaders (engine/gpu/shaders.h): bounced light,
// worked out on the graphics chip while the game runs (renderer_bounce.cpp).
//
// 1. The world's shape in blocks (kVoxelWgsl): every opaque thing drawn three
//    times, looking along x, y and z, into a grid of blocks a quarter of a
//    probe's spacing wide; each block keeps the average colour of what is in
//    it (each thing's own: its surface's tile or its picture, averaged) and
//    its glow.
// 2. The probes (kBounceWgsl): each frame a share of the probes sends 64 rays
//    through the blocks. A ray that leaves gathers the sky; one that hits a
//    block gathers what that block sends back: the sun and the lamps on it (a
//    ray to each, through the blocks, for its shadow), the probes' own light
//    from last time (so light bounces again and again), and its glow. The
//    rays add up into the light falling on each probe's six faces, blended
//    with what it had: a lamp that moves or changes has its bounce follow
//    within a few frames. Nothing is baked ahead: it is the light of now.

namespace loop::gpu {

// The world's shape in blocks. Group 0 is the scene's (its frame holds this
// pass's view); group 1 the blocks and their grid.
inline const char* kVoxelWgsl = R"(
struct VoxGrid {
  origin : vec4f,  // the blocks' low corner; w: a block's size (m)
  dims : vec4u,    // blocks x, y, z; w: the way this pass looks (0 x, 1 y, 2 z)
};
// three words a block: red and green added up (16 bits each), blue and how many
// added (16 bits each), the brightest glow
@group(1) @binding(0) var<storage, read_write> voxels : array<atomic<u32>>;
@group(1) @binding(1) var<uniform> vox : VoxGrid;
@group(1) @binding(2) var pictures : texture_2d_array<f32>;  // the scene's pictures and surface tiles

struct VoxIn { @location(0) pos : vec3f };
struct VoxOut {
  @builtin(position) clip : vec4f,
  @location(0) world : vec3f,
  @location(1) @interpolate(flat) mat : u32,
};
@vertex fn vsVoxel(v : VoxIn, @builtin(instance_index) ii : u32) -> VoxOut {
  let inst = instances[visibleIds[ii]];
  let w = (inst.model * vec4f(v.pos, 1.0)).xyz;
  let q = (w - vox.origin.xyz) / (vec3f(vox.dims.xyz) * vox.origin.w);  // 0 .. 1 over the grid
  var s = q.xyz;
  if (vox.dims.w == 0u) { s = q.yzx; } else if (vox.dims.w == 1u) { s = q.zxy; }
  var o : VoxOut;
  o.clip = vec4f(s.x * 2.0 - 1.0, 1.0 - s.y * 2.0, s.z, 1.0);
  o.world = w;
  o.mat = inst.material.x;
  return o;
}
// A picture's average colour: its smallest copy (one pixel), made linear.
fn meanOf(layer : f32) -> vec3f {
  let c = textureLoad(pictures, vec2i(0), i32(layer), i32(textureNumLevels(pictures)) - 1).rgb;
  return select(pow((c + 0.055) / 1.055, vec3f(2.4)), c / 12.92, c <= vec3f(0.04045));
}
// A thing's colour as it scatters light, averaged: what the scene shader works
// out at each point, as one colour (a surface's tile; a model's picture times
// its colour; a pattern's two colours half and half; the windows' and grid's
// own colour), less its metal: metal mirrors the light instead of scattering
// its colour about (a gold ball tints its own shine, not the room).
fn colourOf(m : Material) -> vec3f {
  if (m.surf0.x >= 0.0) {
    let metal = textureLoad(pictures, vec2i(0), i32(m.surf0.y), i32(textureNumLevels(pictures)) - 1).a;
    return meanOf(m.surf0.x) * (1.0 - metal);
  }
  var c = m.base.rgb;
  var metal = m.props.x;
  if (m.tex.x >= 0.0) { c *= meanOf(m.tex.x); }
  if (m.tex.y >= 0.0) { metal *= textureLoad(pictures, vec2i(0), i32(m.tex.y), i32(textureNumLevels(pictures)) - 1).b; }
  let kind = i32(m.pattern.x);
  if (kind > 0 && kind != 10 && kind != 11) { c = mix(m.base.rgb, m.colorB.rgb, 0.5); }
  return c * (1.0 - clamp(metal, 0.0, 1.0));
}
// A glow as one word: a shared power of two and three bytes.
fn packGlow(e : vec3f) -> u32 {
  let m = max(e.r, max(e.g, e.b));
  let k = clamp(i32(ceil(log2(max(m, 1e-6)))), -16, 15);
  let c = clamp(e / exp2(f32(k)), vec3f(0.0), vec3f(1.0));
  return (u32(k + 16) << 24u) | (u32(round(c.r * 255.0)) << 16u) | (u32(round(c.g * 255.0)) << 8u) | u32(round(c.b * 255.0));
}
@fragment fn fsVoxel(i : VoxOut) {
  let d = vec3i(vox.dims.xyz);
  let c = vec3i(floor((i.world - vox.origin.xyz) / vox.origin.w));
  if (any(c < vec3i(0)) || any(c >= d)) { return; }
  let m = materials[i.mat];
  if (m.props.y > 0.5) { return; }  // glass lets the light through
  let at = u32((c.z * d.y + c.y) * d.x + c.x) * 3u;
  // leaves and cut-out pictures (a fence, a grille) let light through their gaps: half their blocks are left open
  if ((m.extra.z > 0.5 || (m.tex.x >= 0.0 && m.tex2.x > 0.0)) && (hash32(at) & 1u) == 1u) { return; }
  if (max(m.emission.r, max(m.emission.g, m.emission.b)) > 0.0) { atomicMax(&voxels[at + 2u], packGlow(m.emission.rgb)); }
  // at most 400 colours a block (so the sums stay inside 16 bits)
  if ((atomicAdd(&voxels[at + 1u], 1u) & 0xffffu) >= 400u) { atomicSub(&voxels[at + 1u], 1u); return; }
  let q = vec3u(round(clamp(colourOf(m), vec3f(0.0), vec3f(0.95)) * 127.0));
  atomicAdd(&voxels[at], q.r | (q.g << 16u));
  atomicAdd(&voxels[at + 1u], q.b << 16u);
}
)";

// The probes. Group 0 is the scene's (the frame, the lamps); group 1 the blocks,
// what each probe keeps, and the picture the lighting reads.
inline const char* kBounceWgsl = R"(
struct BounceU {
  probe0 : vec4f,   // the first probe; w: the spacing (m)
  probes : vec4u,   // probes x, y, z; w: how many
  vox0 : vec4f,     // the blocks' low corner; w: a block's size (m)
  voxN : vec4u,     // blocks x, y, z; w: the lamps to light with
  job : vec4u,      // the first probe this frame, how many, the update's number, -
  turn : mat4x4f,   // this frame's turn of the rays (a random rotation)
};
@group(1) @binding(0) var<uniform> bu : BounceU;
@group(1) @binding(1) var<storage, read> blocks : array<u32>;
// per probe: its six faces' light (rgb, lux) and the share of sky each sees (a); then its state:
// x updates so far, y inside something (1), z the offset it was moved by to get free (xyz packed), -
@group(1) @binding(2) var<storage, read_write> kept : array<vec4f>;
@group(1) @binding(3) var probesOut : texture_storage_3d<rgba16float, write>;

const RAYS = 64u;
var<workgroup> rayLight : array<vec4f, 64>;  // rgb, 1 when the ray left for the sky
var<workgroup> rayDir : array<vec4f, 64>;    // xyz, its luminance kept
var<workgroup> rayStart : vec4f;             // where the rays start; w: inside (1)
var<workgroup> stateWas : vec4f;             // the probe's state before this update
var<workgroup> meanLum : f32;

fn blockAt(c : vec3i) -> u32 {
  let d = vec3i(bu.voxN.xyz);
  if (any(c < vec3i(0)) || any(c >= d)) { return 0u; }
  return u32((c.z * d.y + c.y) * d.x + c.x);
}
fn solid(c : vec3i) -> bool {
  let d = vec3i(bu.voxN.xyz);
  if (any(c < vec3i(0)) || any(c >= d)) { return false; }
  return (blocks[blockAt(c) * 3u + 1u] & 0xffffu) != 0u;
}

struct Hit { t : f32, cell : vec3i, axis : i32, hit : bool };
// Through the blocks from o along d (a unit) for at most tmax metres: the first
// solid block (Amanatides and Woo). A start outside the grid steps in first.
fn march(o : vec3f, d : vec3f, tmax : f32) -> Hit {
  var h : Hit;
  h.hit = false;
  let s = bu.vox0.w;
  let lo = bu.vox0.xyz;
  let hi = lo + vec3f(bu.voxN.xyz) * s;
  let inv = 1.0 / select(d, vec3f(1e-9), abs(d) < vec3f(1e-9));
  let t0 = (lo - o) * inv;
  let t1 = (hi - o) * inv;
  let tin = max(max(min(t0.x, t1.x), min(t0.y, t1.y)), max(min(t0.z, t1.z), 0.0));
  let tout = min(min(max(t0.x, t1.x), max(t0.y, t1.y)), min(max(t0.z, t1.z), tmax));
  if (tin >= tout) { return h; }
  let p = (o + d * (tin + 1e-4) - lo) / s;
  var c = clamp(vec3i(floor(p)), vec3i(0), vec3i(bu.voxN.xyz) - 1);
  let stepv = vec3i(sign(d));
  let delta = abs(inv) * s;
  var next = (vec3f(c) + select(vec3f(0.0), vec3f(1.0), d > vec3f(0.0)) - p) * s * inv + vec3f(tin);
  next = select(next, vec3f(1e30), abs(d) < vec3f(1e-9));
  var t = tin;
  var axis = 0;
  let steps = i32(bu.voxN.x + bu.voxN.y + bu.voxN.z);
  for (var k = 0; k < steps; k++) {
    if (t > tout) { break; }
    if (solid(c)) {
      h.hit = true;
      h.t = t;
      h.cell = c;
      h.axis = axis;
      return h;
    }
    if (next.x < next.y && next.x < next.z) {
      t = next.x; next.x += delta.x; c.x += stepv.x; axis = 0;
    } else if (next.y < next.z) {
      t = next.y; next.y += delta.y; c.y += stepv.y; axis = 1;
    } else {
      t = next.z; next.z += delta.z; c.z += stepv.z; axis = 2;
    }
    if (any(c < vec3i(0)) || any(c >= vec3i(bu.voxN.xyz))) { break; }
  }
  return h;
}
fn blocked(o : vec3f, d : vec3f, tmax : f32) -> bool { return march(o, d, tmax).hit; }

// The sky's light from one way (its harmonics: the same the lighting reads; sky.cpp's basis).
fn skyFrom(d : vec3f) -> vec3f {
  let L = frame.sh;
  let x = d.x; let y = d.y; let z = d.z;
  let r = 0.282095 * L[0].rgb + 0.488603 * (L[1].rgb * y + L[2].rgb * z + L[3].rgb * x)
        + 1.092548 * (L[4].rgb * x * y + L[5].rgb * y * z + L[7].rgb * x * z)
        + 0.315392 * L[6].rgb * (3.0 * z * z - 1.0) + 0.546274 * L[8].rgb * (x * x - y * y);
  return max(r, vec3f(0.0)) * frame.sunColor.w;
}

fn faceNormal(f : u32) -> vec3f {
  let a = f / 2u;
  let s = select(1.0, -1.0, (f & 1u) == 1u);
  return vec3f(f32(a == 0u), f32(a == 1u), f32(a == 2u)) * s;
}

// The light the probes kept falling at p on a surface facing n (last time's: the bounce before this one).
fn keptLight(p0 : vec3f, n : vec3f) -> vec3f {
  let s = bu.probe0.w;
  let dims = vec3i(bu.probes.xyz);
  let p = p0 + n * (0.3 * s);
  let q = clamp((p - bu.probe0.xyz) / s, vec3f(0.0), vec3f(dims - 1));
  let base = min(vec3i(floor(q)), max(dims - 2, vec3i(0)));
  let t = q - vec3f(base);
  let nn = n * n;
  var sum = vec3f(0.0);
  var total = 0.0;
  for (var c = 0; c < 8; c++) {
    let o = vec3i(c & 1, (c >> 1) & 1, c >> 2);
    let at = min(base + o, dims - 1);
    let i = u32((at.z * dims.y + at.y) * dims.x + at.x);
    let state = kept[i * 7u + 6u];
    if (state.y > 0.5 || state.x < 0.5) { continue; }  // inside something, or not lit yet
    let tri = select(1.0 - t, t, vec3<bool>(o == vec3i(1)));
    let to = bu.probe0.xyz + vec3f(at) * s - p0;
    let len = length(to);
    let side = select(1.0, (dot(to, n) / max(len, 1e-4) + 1.0) * 0.5, len > 1e-4);
    let w = max(tri.x, 0.0) * max(tri.y, 0.0) * max(tri.z, 0.0) * (side * side + 1e-3);
    let fx = kept[i * 7u + select(1u, 0u, n.x > 0.0)].rgb;
    let fy = kept[i * 7u + select(3u, 2u, n.y > 0.0)].rgb;
    let fz = kept[i * 7u + select(5u, 4u, n.z > 0.0)].rgb;
    sum += (fx * nn.x + fy * nn.y + fz * nn.z) * w;
    total += w;
  }
  return select(vec3f(0.0), sum / total, total > 1e-6);
}

// The sun and the lamps on a block's face at p (just off it), facing n, each
// through the blocks for its shadow: the six brightest a ray each, the rest
// as much in shadow as those were on average.
fn directLight(p : vec3f, n : vec3f) -> vec3f {
  var e = vec3f(0.0);
  if (frame.sunDir.w > 0.5) {
    let nl = dot(n, frame.sunDir.xyz);
    if (nl > 0.0 && !blocked(p, frame.sunDir.xyz, 1e6)) { e += frame.sunColor.rgb * nl; }
  }
  var bestE : array<f32, 6>;
  var bestK : array<u32, 6>;
  for (var j = 0; j < 6; j++) { bestE[j] = 0.0; bestK[j] = 0xffffffffu; }
  var rest = vec3f(0.0);
  let count = min(bu.voxN.w, arrayLength(&lights));
  for (var k = 0u; k < count; k++) {
    let L = lights[k];
    let tl = L.pos.xyz - p;
    let d2 = max(dot(tl, tl), max(L.pos.w * L.pos.w, 1e-4));
    let l = tl * inverseSqrt(max(dot(tl, tl), 1e-8));
    let nl = dot(n, l);
    if (nl <= 0.0) { continue; }
    var I = L.color.rgb / d2;
    if (L.dir.w > 0.5 && L.dir.w < 1.5) {
      I *= smoothstep(L.cone.y, L.cone.x, dot(-l, L.dir.xyz));
    } else if (L.dir.w > 1.5) {
      I = L.color.rgb * L.cone.z * L.cone.w * max(dot(-l, L.dir.xyz), 0.0) / d2;
    }
    let c = I * nl;
    let w = dot(c, vec3f(0.2126, 0.7152, 0.0722));
    if (w < 1e-3) { continue; }
    // kept among the six brightest (the dimmest of them given back to the rest)
    var low = 0;
    for (var j = 1; j < 6; j++) { if (bestE[j] < bestE[low]) { low = j; } }
    if (w > bestE[low]) {
      if (bestK[low] != 0xffffffffu) { rest += lampOn(bestK[low], p, n); }
      bestE[low] = w;
      bestK[low] = k;
    } else {
      rest += c;
    }
  }
  var seenW = 0.0;
  var allW = 0.0;
  for (var j = 0; j < 6; j++) {
    if (bestK[j] == 0xffffffffu) { continue; }
    let L = lights[bestK[j]];
    let tl = L.pos.xyz - p;
    let dist = length(tl);
    let c = lampOn(bestK[j], p, n);
    allW += bestE[j];
    if (!blocked(p, tl / max(dist, 1e-5), max(dist - max(L.pos.w, bu.vox0.w), 0.0))) {
      e += c;
      seenW += bestE[j];
    }
  }
  e += rest * select(1.0, seenW / allW, allW > 0.0);
  return e;
}
fn lampOn(k : u32, p : vec3f, n : vec3f) -> vec3f {
  let L = lights[k];
  let tl = L.pos.xyz - p;
  let d2 = max(dot(tl, tl), max(L.pos.w * L.pos.w, 1e-4));
  let l = tl * inverseSqrt(max(dot(tl, tl), 1e-8));
  var I = L.color.rgb / d2;
  if (L.dir.w > 0.5 && L.dir.w < 1.5) {
    I *= smoothstep(L.cone.y, L.cone.x, dot(-l, L.dir.xyz));
  } else if (L.dir.w > 1.5) {
    I = L.color.rgb * L.cone.z * L.cone.w * max(dot(-l, L.dir.xyz), 0.0) / d2;
  }
  return I * max(dot(n, l), 0.0);
}

fn unpackGlow(w : u32) -> vec3f {
  if (w == 0u) { return vec3f(0.0); }
  let k = f32(i32(w >> 24u) - 16);
  return vec3f(f32((w >> 16u) & 255u), f32((w >> 8u) & 255u), f32(w & 255u)) / 255.0 * exp2(k);
}

// What comes back along a ray from o going d: the sky, or the block it hits.
fn rayLightFrom(o : vec3f, d : vec3f) -> vec4f {
  let h = march(o, d, 1e6);
  if (!h.hit) { return vec4f(skyFrom(d), 1.0); }
  // the face the ray came in by, and a point just off it
  var n = vec3f(0.0);
  n[h.axis] = -sign(d[h.axis]);
  let s = bu.vox0.w;
  let centre = bu.vox0.xyz + (vec3f(h.cell) + vec3f(0.5)) * s;
  let x = o + d * h.t;
  let p = x + n * (0.55 * s) + (centre - x) * (1.0 - abs(n)) * 0.2;
  let i = blockAt(h.cell);
  let w0 = blocks[i * 3u];
  let w1 = blocks[i * 3u + 1u];
  let albedo = vec3f(f32(w0 & 0xffffu), f32(w0 >> 16u), f32(w1 >> 16u)) / (127.0 * f32(max(w1 & 0xffffu, 1u)));
  let glow = unpackGlow(blocks[i * 3u + 2u]);
  let e = directLight(p, n) + keptLight(p, n);
  return vec4f(albedo / 3.14159265 * e + glow, 0.0);
}

@compute @workgroup_size(64)
fn update(@builtin(workgroup_id) wg : vec3u, @builtin(local_invocation_index) li : u32) {
  let total = bu.probes.w;
  let pi = (bu.job.x + wg.x) % max(total, 1u);
  let dims = bu.probes.xyz;
  let pc = vec3u(pi % dims.x, (pi / dims.x) % dims.y, pi / (dims.x * dims.y));
  let s = bu.probe0.w;
  let home = bu.probe0.xyz + vec3f(pc) * s;
  // a probe inside something (a wall, a floor, a ceiling) sends no rays: it
  // takes its free neighbours' light. (Tried, 2026-12-04: moving it out, and a
  // probe in a ceiling went up onto the roof, in the sun, and its light came
  // through as yellow blotches; and the lighting leaving it out, and where every
  // probe round a place but one was inside, that one lit it: a probe under the
  // ground left a dark wedge on the Fog's grass.)
  if (li == 0u) {
    let inside = solid(vec3i(floor((home - bu.vox0.xyz) / bu.vox0.w)));
    rayStart = vec4f(home, select(0.0, 1.0, inside));
    stateWas = kept[pi * 7u + 6u];
  }
  workgroupBarrier();
  let o = rayStart;
  let st = stateWas;
  // this ray: evenly spread over the sphere (a Fibonacci spiral), turned this frame
  let z = 1.0 - (2.0 * f32(li) + 1.0) / f32(RAYS);
  let r = sqrt(max(0.0, 1.0 - z * z));
  let phi = f32(li) * 2.39996323;
  let d = normalize((bu.turn * vec4f(r * cos(phi), z, r * sin(phi), 0.0)).xyz);
  var got = vec4f(0.0);
  if (o.w < 0.5) { got = rayLightFrom(o.xyz, d); }
  rayLight[li] = got;
  rayDir[li] = vec4f(d, dot(got.rgb, vec3f(0.2126, 0.7152, 0.0722)));
  workgroupBarrier();
  if (li == 0u) {
    var m = 0.0;
    for (var k = 0u; k < RAYS; k++) { m += rayDir[k].w; }
    meanLum = m / f32(RAYS);
  }
  workgroupBarrier();
  if (li < 7u) {
    let base = pi * 7u;
    if (li == 6u) {
      kept[base + 6u] = vec4f(min(st.x + 1.0, 1000.0), o.w, 0.0, 0.0);
    } else {
      let fnorm = faceNormal(li);
      let w = 4.0 * 3.14159265 / f32(RAYS);
      // a rare ray that found something very bright by chance may not light the whole probe
      let cap = 8.0 * max(meanLum, 1e-6);
      var e = vec3f(0.0);
      var skyW = 0.0;
      var allW = 0.0;
      for (var k = 0u; k < RAYS; k++) {
        let c = max(dot(rayDir[k].xyz, fnorm), 0.0);
        if (c <= 0.0) { continue; }
        var L = rayLight[k].rgb;
        if (rayDir[k].w > cap) { L *= cap / rayDir[k].w; }
        e += L * (c * w);
        // the sky's own ways only (above the horizon), all of them for the face looking down
        if (rayDir[k].y > 0.0 || li == 3u) {
          allW += c;
          skyW += c * rayLight[k].a;
        }
      }
      let share = select(1.0, skyW / allW, allW > 0.0);
      var now = vec4f(min(e, vec3f(60000.0)), share);
      let was = kept[base + li];
      if (o.w > 0.5) {
        // inside something: its free neighbours' light
        var sum = vec4f(0.0);
        var n = 0.0;
        for (var k = 0u; k < 6u; k++) {
          let off = vec3i(faceNormal(k));
          let c = vec3i(pc) + off;
          if (any(c < vec3i(0)) || any(c >= vec3i(dims))) { continue; }
          let j = u32((c.z * i32(dims.y) + c.y) * i32(dims.x) + c.x);
          if (kept[j * 7u + 6u].y > 0.5 || kept[j * 7u + 6u].x < 0.5) { continue; }
          sum += kept[j * 7u + li];
          n += 1.0;
        }
        now = select(was, sum / n, n > 0.0);
      }
      // blended with what it had: slowly while the light holds, quickly when it changes
      var a = select(max(1.0 / (st.x + 1.0), 0.15), 1.0, st.x < 0.5);
      let lw = dot(was.rgb, vec3f(0.2126, 0.7152, 0.0722));
      let ln = dot(now.rgb, vec3f(0.2126, 0.7152, 0.0722));
      if (ln > lw * 1.6 + 0.01 || ln < lw * 0.6 - 0.01) { a = max(a, 0.5); }
      let next = mix(was, now, a);
      kept[base + li] = next;
      // the lighting's copy: blended 2/5 with each free neighbour it can see 1/10
      // (as the film's cache is), so a small bright thing that only a few rays
      // found leaves no blotch
      var out = next * 0.4;
      var outW = 0.4;
      if (o.w < 0.5) {
        for (var k = 0u; k < 6u; k++) {
          let way = faceNormal(k);
          let c = vec3i(pc) + vec3i(way);
          if (any(c < vec3i(0)) || any(c >= vec3i(dims))) { continue; }
          let j = u32((c.z * i32(dims.y) + c.y) * i32(dims.x) + c.x);
          let sj = kept[j * 7u + 6u];
          if (sj.y > 0.5 || sj.x < 0.5 || blocked(home, way, s)) { continue; }
          out += kept[j * 7u + li] * 0.1;
          outW += 0.1;
        }
      }
      textureStore(probesOut, vec3i(pc) + vec3i(0, 0, i32(li * dims.z)), out / outW);
    }
  }
}
)";

}  // namespace loop::gpu
