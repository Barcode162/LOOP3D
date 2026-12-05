// The phone lab's graphics tests (WG1, docs/LAB.md). Every test builds its own small scene with the graphics chip
// itself (nothing is loaded), draws it many times in one submit, and times the batch from the outside:
// `onSubmittedWorkDone` minus the cost of an empty submit, over several runs, the median. Where the browser has
// `timestamp-query`, the chip's own timers are read too (`gpuMs`). The numbers are plain milliseconds per frame of
// the test's scene at 1280 x 720, the size the Phone budget measures.
(function (root) {
  'use strict';
  const C = root.LabCore || require('./lab_core.js');

  const W = 1280, H = 720;
  const MIB = 1024 * 1024;

  // ---------------------------------------------------------------- the device
  async function init(log) {
    if (!navigator.gpu) throw new Error('This browser has no WebGPU. On the iPhone: iOS 26 or later, Safari.');
    const adapter = await navigator.gpu.requestAdapter({ powerPreference: 'high-performance' });
    if (!adapter) throw new Error('WebGPU found no graphics adapter.');
    let info = {};
    try { info = adapter.info || (adapter.requestAdapterInfo ? await adapter.requestAdapterInfo() : {}); } catch (e) { /* none */ }
    const features = [...adapter.features].sort();
    const limits = {};
    for (const k in adapter.limits) if (typeof adapter.limits[k] === 'number') limits[k] = adapter.limits[k];
    const want = ['timestamp-query', 'texture-compression-astc', 'shader-f16', 'float32-filterable', 'subgroups'];
    const requiredFeatures = want.filter((f) => adapter.features.has(f));
    const requiredLimits = {};
    for (const k of ['maxBufferSize', 'maxStorageBufferBindingSize', 'maxStorageBuffersPerShaderStage', 'maxComputeWorkgroupStorageSize',
      'maxComputeInvocationsPerWorkgroup', 'maxComputeWorkgroupSizeX', 'maxTextureDimension2D', 'maxTextureArrayLayers']) if (limits[k]) requiredLimits[k] = limits[k];
    let device;
    try { device = await adapter.requestDevice({ requiredFeatures, requiredLimits }); } catch (e) {
      log('The device refused the asked limits (' + e.message + '); using the plain ones.');
      device = await adapter.requestDevice({ requiredFeatures });
    }
    const ctx = { adapter, device, info, features, limits, lost: null, errors: [], baseline: 0, ts: null, has: (f) => device.features.has(f) };
    device.lost.then((l) => { ctx.lost = (l && (l.message || l.reason)) || 'lost'; log('The graphics device was lost: ' + ctx.lost); });
    device.addEventListener('uncapturederror', (e) => { ctx.errors.push(e.error.message); log('GPU error: ' + e.error.message); });
    if (device.features.has('timestamp-query')) {
      try {
        ctx.ts = {
          qs: device.createQuerySet({ type: 'timestamp', count: 256 }),
          resolve: device.createBuffer({ size: 256 * 8, usage: GPUBufferUsage.QUERY_RESOLVE | GPUBufferUsage.COPY_SRC }),
          read: device.createBuffer({ size: 256 * 8, usage: GPUBufferUsage.MAP_READ | GPUBufferUsage.COPY_DST }),
        };
      } catch (e) { ctx.ts = null; }
    }
    const b = [];
    for (let i = 0; i < 9; i++) {
      const t0 = performance.now();
      device.queue.submit([device.createCommandEncoder().finish()]);
      await device.queue.onSubmittedWorkDone();
      b.push(performance.now() - t0);
    }
    ctx.baseline = C.median(b.slice(2));
    return ctx;
  }

  function deviceReport(ctx) {
    return {
      vendor: ctx.info.vendor || '', architecture: ctx.info.architecture || '', device: ctx.info.device || '', description: ctx.info.description || '',
      features: ctx.features, limits: ctx.limits,
      grantedFeatures: [...ctx.device.features].sort(),
      wgslFeatures: navigator.gpu.wgslLanguageFeatures ? [...navigator.gpu.wgslLanguageFeatures].sort() : [],
      preferredCanvasFormat: navigator.gpu.getPreferredCanvasFormat ? navigator.gpu.getPreferredCanvasFormat() : '',
      timestampQuery: !!ctx.ts,
      baselineMs: ctx.baseline,
    };
  }

  // ---------------------------------------------------------------- helpers
  // Run something that makes GPU objects, and throw if the browser says it was invalid or out of memory.
  async function scoped(ctx, fn) {
    ctx.device.pushErrorScope('validation');
    ctx.device.pushErrorScope('out-of-memory');
    let r, err = null;
    try { r = await fn(); } catch (e) { err = e; }
    const oom = await ctx.device.popErrorScope();
    const val = await ctx.device.popErrorScope();
    if (err) throw err;
    if (oom) throw new Error('out of memory: ' + oom.message);
    if (val) throw new Error('invalid: ' + val.message);
    return r;
  }

  function checkAlive(ctx) { if (ctx.lost) throw new Error('the graphics device was lost: ' + ctx.lost); }

  // Time `work` (one unit: encodes passes onto an encoder). Many units go in one submit so the batch takes about
  // `targetMs`. Returns { ms, gpuMs, reps, runs }: milliseconds a unit, from the outside (wall) and from the
  // chip's timers when it has them.
  async function timeIt(ctx, work, opt = {}) {
    const dev = ctx.device;
    const target = opt.targetMs || 40, runs = opt.runs || 5, maxReps = opt.maxReps || 24;
    const batch = (reps, useTs) => {
      const enc = dev.createCommandEncoder();
      let n = 0, over = false;
      const wrap = (desc, begin) => {
        if (useTs && ctx.ts) {
          if (n >= 127) over = true;
          else { desc.timestampWrites = { querySet: ctx.ts.qs, beginningOfPassWriteIndex: 2 * n, endOfPassWriteIndex: 2 * n + 1 }; n++; }
        }
        return begin(desc);
      };
      const p = { render: (d) => wrap(d, (x) => enc.beginRenderPass(x)), compute: (d) => wrap(d || {}, (x) => enc.beginComputePass(x)) };
      for (let i = 0; i < reps; i++) work(enc, p, i);
      const useful = useTs && ctx.ts && n > 0 && !over;
      if (useful) { enc.resolveQuerySet(ctx.ts.qs, 0, 2 * n, ctx.ts.resolve, 0); enc.copyBufferToBuffer(ctx.ts.resolve, 0, ctx.ts.read, 0, 2 * n * 8); }
      return { enc, n, useful };
    };
    const once = async (reps, useTs) => {
      checkAlive(ctx);
      const { enc, n, useful } = batch(reps, useTs);
      const t0 = performance.now();
      dev.queue.submit([enc.finish()]);
      await dev.queue.onSubmittedWorkDone();
      const wall = Math.max(0, performance.now() - t0 - ctx.baseline);
      let gpu = null;
      if (useful) {
        try {
          await ctx.ts.read.mapAsync(GPUMapMode.READ);
          const a = new BigInt64Array(ctx.ts.read.getMappedRange().slice(0, 2 * n * 8));
          ctx.ts.read.unmap();
          const d = Number(a[2 * n - 1] - a[0]) / 1e6;
          if (d > 0 && Number.isFinite(d)) gpu = d;
        } catch (e) { try { ctx.ts.read.unmap(); } catch (e2) { /* fine */ } }
      }
      return { wall, gpu };
    };
    await once(1, false);                       // the first draw compiles and warms: not counted
    const first = await once(1, false);
    const reps = Math.max(1, Math.min(maxReps, Math.round(target / Math.max(first.wall, 0.05))));
    await once(reps, false);                    // warm at the real batch size
    const walls = [], gpus = [];
    for (let i = 0; i < runs; i++) {
      const r = await once(reps, i % 2 === 1);  // every other run also reads the chip's timers
      walls.push(r.wall / reps);
      if (r.gpu !== null) gpus.push(r.gpu / reps);
    }
    return { ms: C.median(walls), gpuMs: gpus.length ? C.median(gpus) : null, reps, runs: walls };
  }

  const HASH = `
fn hash(n: u32) -> u32 { var x = n * 747796405u + 2891336453u; x = ((x >> ((x >> 28u) + 4u)) ^ x) * 277803737u; return (x >> 22u) ^ x; }
fn rnd(n: u32) -> f32 { return f32(hash(n) & 0xFFFFFFu) / 16777216.0; }
`;

  function makeTargets(ctx) {
    const color = ctx.device.createTexture({ size: [W, H], format: 'r32uint', usage: GPUTextureUsage.RENDER_ATTACHMENT });
    const depth = ctx.device.createTexture({ size: [W, H], format: 'depth32float', usage: GPUTextureUsage.RENDER_ATTACHMENT });
    return { color, depth, colorView: color.createView(), depthView: depth.createView(), destroy() { color.destroy(); depth.destroy(); } };
  }

  // the visibility pass: an id into a 32-bit target, depth tested and written, as the engine's does
  function visPass(p, t) {
    return p.render({
      colorAttachments: [{ view: t.colorView, clearValue: { r: 0, g: 0, b: 0, a: 0 }, loadOp: 'clear', storeOp: 'store' }],
      depthStencilAttachment: { view: t.depthView, depthClearValue: 1, depthLoadOp: 'clear', depthStoreOp: 'store' },
    });
  }

  const DEPTH_STATE = { format: 'depth32float', depthWriteEnabled: true, depthCompare: 'less' };

  async function renderPipeline(ctx, desc) {
    return scoped(ctx, () => ctx.device.createRenderPipelineAsync(desc));
  }

  // ---------------------------------------------------------------- 1. triangles per millisecond
  // A mesh of quads (two triangles each) laid on the screen in layers, each quad `cell` px wide, so a triangle is
  // `area` px². Made by a compute pass, so no big arrays cross from the page.
  const FILL_WGSL = HASH + `
struct Params { quads: u32, cols: u32, rows: u32, cell: f32, pad0: u32, pad1: u32, pad2: u32, pad3: u32 };
@group(0) @binding(0) var<uniform> P: Params;
@group(0) @binding(1) var<storage, read_write> pos: array<vec4<f32>>;
@group(0) @binding(2) var<storage, read_write> idx: array<u32>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) g: vec3<u32>) {
  let q = g.x;
  if (q >= P.quads) { return; }
  let per = P.cols * P.rows;
  let layer = q / per;
  let c = q % per;
  let ox = rnd(layer * 2u + 1u) * P.cell;
  let oy = rnd(layer * 2u + 2u) * P.cell;
  let x = f32(c % P.cols) * P.cell + ox;
  let y = f32(c / P.cols) * P.cell + oy;
  let z = rnd(q + 7u) * 0.9 + 0.05;
  let id = f32(q);
  pos[4u * q + 0u] = vec4<f32>(x, y, z, id);
  pos[4u * q + 1u] = vec4<f32>(x + P.cell, y, z, id);
  pos[4u * q + 2u] = vec4<f32>(x + P.cell, y + P.cell, z, id);
  pos[4u * q + 3u] = vec4<f32>(x, y + P.cell, z, id);
  let b = 4u * q;
  idx[6u * q + 0u] = b; idx[6u * q + 1u] = b + 1u; idx[6u * q + 2u] = b + 2u;
  idx[6u * q + 3u] = b; idx[6u * q + 4u] = b + 2u; idx[6u * q + 5u] = b + 3u;
}`;

  const VS_COMMON = `
const W: f32 = ${W}.0;
const H: f32 = ${H}.0;
struct VOut { @builtin(position) p: vec4<f32>, @location(0) @interpolate(flat) id: u32 };
fn place(v: vec4<f32>) -> VOut {
  var o: VOut;
  o.p = vec4<f32>(v.x / W * 2.0 - 1.0, 1.0 - v.y / H * 2.0, v.z, 1.0);
  o.id = u32(v.w) + 1u;
  return o;
}
@fragment fn fs(in: VOut) -> @location(0) u32 { return in.id; }`;
  const VS_INDEXED = VS_COMMON + `@vertex fn vs(@location(0) v: vec4<f32>) -> VOut { return place(v); }`;
  const VS_PULLED = VS_COMMON + `
@group(0) @binding(0) var<storage, read> pos: array<vec4<f32>>;
@group(0) @binding(1) var<storage, read> idx: array<u32>;
@vertex fn vs(@builtin(vertex_index) vi: u32) -> VOut { return place(pos[idx[vi]]); }`;

  async function makeMeshPipelines(ctx) {
    const dev = ctx.device;
    const fill = await scoped(ctx, () => dev.createComputePipelineAsync({ layout: 'auto', compute: { module: dev.createShaderModule({ code: FILL_WGSL }), entryPoint: 'main' } }));
    const mk = (code, buffers) => renderPipeline(ctx, {
      layout: 'auto',
      vertex: { module: dev.createShaderModule({ code }), entryPoint: 'vs', buffers },
      fragment: { module: dev.createShaderModule({ code }), entryPoint: 'fs', targets: [{ format: 'r32uint' }] },
      primitive: { topology: 'triangle-list', cullMode: 'none' },
      depthStencil: DEPTH_STATE,
    });
    const indexed = await mk(VS_INDEXED, [{ arrayStride: 16, attributes: [{ shaderLocation: 0, offset: 0, format: 'float32x4' }] }]);
    let pulled = null, pulledError = null;
    try { pulled = await mk(VS_PULLED, []); } catch (e) { pulledError = e.message; }
    return { fill, indexed, pulled, pulledError };
  }

  async function makeMesh(ctx, pipes, tris, area) {
    const dev = ctx.device;
    const quads = Math.ceil(tris / 2);
    const cell = Math.sqrt(2 * area);
    const cols = Math.max(1, Math.floor(W / cell)), rows = Math.max(1, Math.floor(H / cell));
    const mesh = await scoped(ctx, async () => {
      const pos = dev.createBuffer({ size: quads * 4 * 16, usage: GPUBufferUsage.VERTEX | GPUBufferUsage.STORAGE });
      const idx = dev.createBuffer({ size: quads * 6 * 4, usage: GPUBufferUsage.INDEX | GPUBufferUsage.STORAGE });
      const ub = dev.createBuffer({ size: 32, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
      const u = new ArrayBuffer(32);
      new Uint32Array(u, 0, 3).set([quads, cols, rows]);
      new Float32Array(u, 12, 1)[0] = cell;
      dev.queue.writeBuffer(ub, 0, u);
      const bg = dev.createBindGroup({ layout: pipes.fill.getBindGroupLayout(0), entries: [{ binding: 0, resource: { buffer: ub } }, { binding: 1, resource: { buffer: pos } }, { binding: 2, resource: { buffer: idx } }] });
      const enc = dev.createCommandEncoder();
      const pass = enc.beginComputePass();
      pass.setPipeline(pipes.fill); pass.setBindGroup(0, bg);
      pass.dispatchWorkgroups(Math.ceil(quads / 64));
      pass.end();
      dev.queue.submit([enc.finish()]);
      await dev.queue.onSubmittedWorkDone();
      ub.destroy();
      return { pos, idx, quads, tris: quads * 2, area, cell };
    });
    if (pipes.pulled) mesh.pullBG = dev.createBindGroup({ layout: pipes.pulled.getBindGroupLayout(0), entries: [{ binding: 0, resource: { buffer: mesh.pos } }, { binding: 1, resource: { buffer: mesh.idx } }] });
    mesh.destroy = () => { mesh.pos.destroy(); mesh.idx.destroy(); };
    return mesh;
  }

  function drawMesh(p, t, pipes, mesh, kind, tris) {
    const pass = visPass(p, t);
    if (kind === 'indexed') {
      pass.setPipeline(pipes.indexed);
      pass.setVertexBuffer(0, mesh.pos);
      pass.setIndexBuffer(mesh.idx, 'uint32');
      pass.drawIndexed(tris * 3);
    } else {
      pass.setPipeline(pipes.pulled);
      pass.setBindGroup(0, mesh.pullBG);
      pass.draw(tris * 3);
    }
    pass.end();
  }

  async function trianglesTest(ctx, log, o) {
    const sc = o.scale || 1;
    const t = makeTargets(ctx);
    const pipes = await makeMeshPipelines(ctx);
    const kinds = pipes.pulled ? ['indexed', 'pulled'] : ['indexed'];
    if (!pipes.pulled) log('Pulling vertices from a storage buffer is not allowed here: ' + pipes.pulledError);
    const out = { width: W, height: H, countSweep: {}, sizeSweep: {}, pulledError: pipes.pulledError };
    // (a) the count sweep at 4 px² a triangle: where does the time jump?
    const counts = [250e3, 500e3, 750e3, 900e3, 1.0e6, 1.25e6, 1.5e6, 2e6].map((c) => Math.round(c * sc));
    let mesh = null;
    try {
      mesh = await makeMesh(ctx, pipes, counts[counts.length - 1], 4);
    } catch (e) { log('Could not make the 2 M triangle mesh (' + e.message + '); the sweep stops lower.'); }
    if (mesh) {
      for (const k of kinds) {
        const ms = [], gpu = [];
        for (const c of counts) {
          const r = await timeIt(ctx, (enc, p) => drawMesh(p, t, pipes, mesh, k, c));
          ms.push(r.ms); gpu.push(r.gpuMs);
          log(`${k} ${(c / 1e6).toFixed(2)} M triangles: ${C.fmt(r.ms)} ms`);
        }
        out.countSweep[k] = { counts, ms, gpuMs: gpu, msPerMtri: ms.map((m, i) => m / (counts[i] / 1e6)), jump: C.findJump(counts, gpu.every((g) => g !== null) ? gpu : ms) };
      }
      mesh.destroy();
    }
    // (b) the size sweep at 500 k triangles: from 1 px² (a pixel's worth) up to 64 px²
    const areas = [1, 4, 16, 64], n = Math.round(500e3 * sc);
    for (const k of kinds) out.sizeSweep[k] = { count: n, areas, ms: [], gpuMs: [] };
    for (const a of areas) {
      const m = await makeMesh(ctx, pipes, n, a);
      for (const k of kinds) {
        const r = await timeIt(ctx, (enc, p) => drawMesh(p, t, pipes, m, k, n));
        out.sizeSweep[k].ms.push(r.ms); out.sizeSweep[k].gpuMs.push(r.gpuMs);
        log(`${k} ${a} px² a triangle, ${n / 1000} k: ${C.fmt(r.ms)} ms`);
      }
      m.destroy();
    }
    t.destroy();
    return out;
  }

  // ---------------------------------------------------------------- 2 and 5. foliage: discard, and leaf forms
  // Objects placed by a hash in the vertex shader (no buffers): `fan` is a polygon of K triangles (a leaf, a clump
  // outline), `card` is two triangles with a leaf-shaped hole in a texture (cut-out).
  function foliageWGSL(o) {
    const frag = {
      opaque: 'return in.id;',
      sampled: 'let a = textureSample(tex, samp, in.uv).r; return in.id + u32(a * 0.001);',
      cutout: 'let a = textureSample(tex, samp, in.uv).r; if (a < 0.5) { discard; } return in.id;',
    }[o.frag];
    const shape = o.shape === 'card'
      ? `var corners = array<vec2<f32>, 4>(vec2<f32>(-1.0, -1.0), vec2<f32>(1.0, -1.0), vec2<f32>(1.0, 1.0), vec2<f32>(-1.0, 1.0));
         var order = array<u32, 6>(0u, 1u, 2u, 0u, 2u, 3u);
         q = corners[order[t * 3u + c]];`
      : `if (c == 0u) { q = vec2<f32>(0.0, 0.0); } else { let a = 6.2831853 * f32(t + c - 1u) / f32(K); q = vec2<f32>(cos(a), sin(a)); }`;
    return HASH + `
const W: f32 = ${W}.0;
const H: f32 = ${H}.0;
const K: u32 = ${o.shape === 'card' ? 2 : o.k}u;
const R: f32 = ${o.radius};
struct VOut { @builtin(position) p: vec4<f32>, @location(0) uv: vec2<f32>, @location(1) @interpolate(flat) id: u32 };
@vertex fn vs(@builtin(vertex_index) vi: u32) -> VOut {
  let obj = vi / (3u * K);
  let t = (vi % (3u * K)) / 3u;
  let c = vi % 3u;
  let cx = rnd(obj * 4u + 0u) * W;
  let cy = rnd(obj * 4u + 1u) * H;
  let z = rnd(obj * 4u + 2u) * 0.9 + 0.05;
  let ang = rnd(obj * 4u + 3u) * 6.2831853;
  var q = vec2<f32>(0.0, 0.0);
  ${shape}
  let uv = q * 0.5 + vec2<f32>(0.5, 0.5);
  let r = vec2<f32>(q.x * cos(ang) - q.y * sin(ang), q.x * sin(ang) + q.y * cos(ang)) * R;
  var o: VOut;
  o.p = vec4<f32>((cx + r.x) / W * 2.0 - 1.0, 1.0 - (cy + r.y) / H * 2.0, z, 1.0);
  o.uv = uv;
  o.id = obj + 1u;
  return o;
}
@group(0) @binding(0) var tex: texture_2d<f32>;
@group(0) @binding(1) var samp: sampler;
@fragment fn fs(in: VOut) -> @location(0) u32 { ${frag} }`;
  }

  function leafAlphaTexture(ctx) {
    const N = 64, data = new Uint8Array(N * N);
    let s = 12345;
    const noise = () => { s = (Math.imul(s, 1103515245) + 12345) >>> 0; return (s >>> 8) / 16777216; };
    for (let y = 0; y < N; y++) for (let x = 0; x < N; x++) {
      const u = (x + 0.5) / N * 2 - 1, v = (y + 0.5) / N * 2 - 1;
      const shape = 1.25 - Math.sqrt(u * u * 0.9 + v * v * 0.6) * 1.2 + (noise() - 0.5) * 0.7;
      data[y * N + x] = Math.max(0, Math.min(255, Math.round(shape * 255)));
    }
    const tex = ctx.device.createTexture({ size: [N, N], format: 'r8unorm', usage: GPUTextureUsage.TEXTURE_BINDING | GPUTextureUsage.COPY_DST });
    ctx.device.queue.writeTexture({ texture: tex }, data, { bytesPerRow: N }, [N, N]);
    const samp = ctx.device.createSampler({ magFilter: 'linear', minFilter: 'linear' });
    return { tex, samp };
  }

  async function foliageSet(ctx, tgt) {
    const alpha = leafAlphaTexture(ctx);
    const cache = new Map();
    const get = async (o) => {
      const key = JSON.stringify(o);
      if (cache.has(key)) return cache.get(key);
      const code = foliageWGSL(o);
      const m = ctx.device.createShaderModule({ code });
      const pipe = await renderPipeline(ctx, {
        layout: 'auto',
        vertex: { module: m, entryPoint: 'vs' },
        fragment: { module: m, entryPoint: 'fs', targets: [{ format: 'r32uint' }] },
        primitive: { topology: 'triangle-list', cullMode: 'none' },
        depthStencil: DEPTH_STATE,
      });
      const bg = o.frag === 'opaque' ? null : ctx.device.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: [{ binding: 0, resource: alpha.tex.createView() }, { binding: 1, resource: alpha.samp }] });
      const k = o.shape === 'card' ? 2 : o.k;
      const e = { pipe, bg, trisPer: k, draw(p, objs) {
        const pass = visPass(p, tgt);
        pass.setPipeline(pipe);
        if (bg) pass.setBindGroup(0, bg);
        pass.draw(3 * k * objs);
        pass.end();
      } };
      cache.set(key, e);
      return e;
    };
    return { get, destroy() { alpha.tex.destroy(); } };
  }

  async function discardTest(ctx, log, o) {
    const sc = o.scale || 1;
    const t = makeTargets(ctx);
    const set = await foliageSet(ctx, t);
    const layers = 7.5, side = 12;                       // 12 px cards, about 7.5 screens deep: a thick canopy
    const cards = Math.round(layers * W * H / (side * side) * sc);
    const out = { cards, cardPx: side, layers };
    // the second level is eight times as thick (60 screens deep): the first phone run (2026-12-05) found 7.5 too light
    // to tell the three apart, so the slope between the two levels says what each layer costs
    for (const [suffix, mult] of [['', 1], ['X8', 8]]) {
      for (const [name, frag] of [['opaque', 'opaque'], ['sampled', 'sampled'], ['cutout', 'cutout']]) {
        if (mult > 1 && name === 'sampled') continue;
        const f = await set.get({ shape: 'card', frag, radius: side / 2 });
        const n = cards * mult;
        const r = await timeIt(ctx, (enc, p) => f.draw(p, n));
        out[name + suffix] = { ms: r.ms, gpuMs: r.gpuMs, tris: n * 2 };
        log(`cards ${name}${suffix ? ' x8' : ''}: ${C.fmt(r.gpuMs !== null ? r.gpuMs : r.ms, 3)} ms`);
      }
    }
    out.layersX8 = layers * 8;
    t.destroy(); set.destroy();
    return out;
  }

  async function leavesTest(ctx, log, o) {
    const sc = o.scale || 1;
    const t = makeTargets(ctx);
    const set = await foliageSet(ctx, t);
    const L = 3, area = L * W * H * sc;                  // the same covered pixels, three ways
    const forms = {
      solid: { shape: 'fan', k: 5, radius: 4.1, frag: 'opaque', each: 40 },      // a solid leaf: 5 triangles, about 40 px²
      outline: { shape: 'fan', k: 10, radius: 23.3, frag: 'opaque', each: 1600 }, // a clump outline: 10 triangles, about 1600 px²
      card: { shape: 'card', radius: 20, frag: 'cutout', each: 1600 },           // a cut-out card for the same clump
    };
    const out = { coveredPx: area };
    for (const [name, f] of Object.entries(forms)) {
      const objs = Math.round(area / f.each);
      const e = await set.get({ shape: f.shape, k: f.k, radius: f.radius, frag: f.frag });
      const r = await timeIt(ctx, (enc, p) => e.draw(p, objs));
      out[name] = { ms: r.ms, gpuMs: r.gpuMs, objects: objs, tris: objs * e.trisPer };
      log(`leaves ${name}: ${objs} objects, ${objs * e.trisPer} triangles, ${C.fmt(r.ms)} ms`);
    }
    t.destroy(); set.destroy();
    return out;
  }

  // ---------------------------------------------------------------- 3. ASTC against RGBA8
  const FORMATS = [
    { name: 'rgba8unorm', bw: 1, bh: 1, bytes: 4 },
    { name: 'astc-4x4-unorm', bw: 4, bh: 4, bytes: 16 },
    { name: 'astc-6x6-unorm', bw: 6, bh: 6, bytes: 16 },
    { name: 'astc-8x8-unorm', bw: 8, bh: 8, bytes: 16 },
  ];

  async function astcTest(ctx, log, o) {
    const dev = ctx.device;
    const S = 1008, LAYERS = o.scale && o.scale < 1 ? 2 : 8;   // 1008 is a whole number of 4, 6 and 8 blocks
    const supported = ctx.has('texture-compression-astc');
    const out = { supported, size: S, layers: LAYERS, formats: {} };
    if (!supported) log('ASTC is not offered by this browser.');
    const target = dev.createTexture({ size: [W, H], format: 'rgba8unorm', usage: GPUTextureUsage.RENDER_ATTACHMENT });
    const code = `
@group(0) @binding(0) var tex: texture_2d_array<f32>;
@group(0) @binding(1) var samp: sampler;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4<f32> {
  let p = vec2<f32>(f32((i << 1u) & 2u), f32(i & 2u));
  return vec4<f32>(p * 2.0 - 1.0, 0.0, 1.0);
}
@fragment fn fs(@builtin(position) pos: vec4<f32>) -> @location(0) vec4<f32> {
  var acc = vec4<f32>(0.0);
  for (var i = 0u; i < ${LAYERS}u; i++) {
    let uv = fract(pos.xy / ${S}.0 + vec2<f32>(f32(i) * 0.173, f32(i) * 0.311));
    acc += textureSampleLevel(tex, samp, uv, i, 0.0);
  }
  return acc / ${LAYERS}.0;
}`;
    const m = dev.createShaderModule({ code });
    const pipe = await renderPipeline(ctx, { layout: 'auto', vertex: { module: m, entryPoint: 'vs' }, fragment: { module: m, entryPoint: 'fs', targets: [{ format: 'rgba8unorm' }] }, primitive: { topology: 'triangle-list' } });
    const samp = dev.createSampler({ magFilter: 'linear', minFilter: 'linear', addressModeU: 'repeat', addressModeV: 'repeat' });
    for (const f of FORMATS) {
      if (f.name.startsWith('astc') && !supported) continue;
      try {
        const bx = S / f.bw, by = S / f.bh;
        const useful = bx * by * f.bytes;
        const bpr = Math.ceil(bx * f.bytes / 256) * 256;
        const staging = dev.createBuffer({ size: bpr * by, usage: GPUBufferUsage.COPY_SRC | GPUBufferUsage.COPY_DST });
        const rand = new Uint8Array(bpr * by);
        let s = 2463534242;
        for (let i = 0; i < rand.length; i++) { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; rand[i] = s & 255; }
        dev.queue.writeBuffer(staging, 0, rand);
        const tex = await scoped(ctx, async () => dev.createTexture({ size: [S, S, LAYERS], format: f.name, usage: GPUTextureUsage.TEXTURE_BINDING | GPUTextureUsage.COPY_DST }));
        // (a) copyBufferToTexture, a layer at a time, from a buffer already on the chip
        const up = await timeIt(ctx, (enc) => {
          for (let l = 0; l < LAYERS; l++) enc.copyBufferToTexture({ buffer: staging, bytesPerRow: bpr, rowsPerImage: by }, { texture: tex, origin: [0, 0, l] }, [S, S, 1]);
        });
        // (b) queue.writeTexture from the page's own memory (what a download would use)
        const wr = [];
        for (let i = 0; i < 4; i++) {
          const t0 = performance.now();
          for (let l = 0; l < LAYERS; l++) dev.queue.writeTexture({ texture: tex, origin: [0, 0, l] }, rand, { bytesPerRow: bpr, rowsPerImage: by }, [S, S, 1]);
          await dev.queue.onSubmittedWorkDone();
          wr.push(Math.max(0.01, performance.now() - t0 - ctx.baseline));
        }
        // (c) sampling: eight bilinear taps a pixel from eight layers
        const bg = dev.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: [{ binding: 0, resource: tex.createView({ dimension: '2d-array' }) }, { binding: 1, resource: samp }] });
        const view = target.createView();
        const sm = await timeIt(ctx, (enc, p) => {
          const pass = p.render({ colorAttachments: [{ view, clearValue: { r: 0, g: 0, b: 0, a: 1 }, loadOp: 'clear', storeOp: 'store' }] });
          pass.setPipeline(pipe); pass.setBindGroup(0, bg); pass.draw(3); pass.end();
        });
        const mb = (LAYERS * useful) / 1e6;
        out.formats[f.name] = {
          bitsPerTexel: (f.bytes * 8) / (f.bw * f.bh), layerMB: useful / 1e6,
          uploadMs: up.ms, uploadMBps: mb / (up.ms / 1000),
          writeMs: C.median(wr), writeMBps: mb / (C.median(wr) / 1000),
          sampleMs: sm.ms, sampleGpuMs: sm.gpuMs, gtexelsPerS: (W * H * LAYERS) / (sm.ms / 1000) / 1e9,
        };
        log(`${f.name}: copy ${C.fmt(mb / (up.ms / 1000), 0)} MB/s, write ${C.fmt(mb / (C.median(wr) / 1000), 0)} MB/s, sample ${C.fmt(sm.ms)} ms`);
        tex.destroy(); staging.destroy();
      } catch (e) {
        out.formats[f.name] = { error: e.message };
        log(`${f.name}: failed (${e.message})`);
      }
    }
    target.destroy();
    return out;
  }

  // ---------------------------------------------------------------- 4. compacting with one atomic a workgroup
  const COMPACT_WGSL = `
struct Params { n: u32 };
@group(0) @binding(0) var<uniform> P: Params;
@group(0) @binding(1) var<storage, read> flags: array<u32>;
@group(0) @binding(2) var<storage, read_write> outIdx: array<u32>;
@group(0) @binding(3) var<storage, read_write> counter: atomic<u32>;
var<workgroup> scan: array<u32, 256>;
var<workgroup> base: u32;
@compute @workgroup_size(256) fn grouped(@builtin(global_invocation_id) g: vec3<u32>, @builtin(local_invocation_index) li: u32) {
  let i = g.x;
  let keep = select(0u, 1u, i < P.n && flags[i] != 0u);
  scan[li] = keep;
  workgroupBarrier();
  for (var off = 1u; off < 256u; off = off * 2u) {
    var v = scan[li];
    if (li >= off) { v = v + scan[li - off]; }
    workgroupBarrier();
    scan[li] = v;
    workgroupBarrier();
  }
  if (li == 0u) { base = atomicAdd(&counter, scan[255]); }
  workgroupBarrier();
  if (keep == 1u) { outIdx[base + scan[li] - 1u] = i; }
}
@compute @workgroup_size(256) fn perItem(@builtin(global_invocation_id) g: vec3<u32>) {
  let i = g.x;
  if (i < P.n && flags[i] != 0u) { let p = atomicAdd(&counter, 1u); outIdx[p] = i; }
}`;

  async function compactTest(ctx, log, o) {
    const dev = ctx.device;
    const mod = dev.createShaderModule({ code: COMPACT_WGSL });
    const mkp = (entry) => scoped(ctx, () => dev.createComputePipelineAsync({ layout: 'auto', compute: { module: mod, entryPoint: entry } }));
    const pipes = { perGroup: await mkp('grouped'), perItem: await mkp('perItem') };
    const out = { ok: true };
    const sizes = o.scale && o.scale < 1 ? [['n100k', 10000]] : [['n100k', 100000], ['n1m', 1000000]];
    for (const [key, n] of sizes) {
      const flags = new Uint32Array(Math.ceil(n / 256) * 256);
      let s = 88172645, want = 0;
      for (let i = 0; i < n; i++) { s ^= s << 13; s >>>= 0; s ^= s >>> 17; s ^= s << 5; s >>>= 0; flags[i] = (s % 100) < 30 ? 1 : 0; want += flags[i]; }
      const mk = (size, usage) => dev.createBuffer({ size, usage });
      const ub = mk(16, GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST);
      dev.queue.writeBuffer(ub, 0, new Uint32Array([n, 0, 0, 0]));
      const fb = mk(flags.byteLength, GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST);
      dev.queue.writeBuffer(fb, 0, flags);
      const ob = mk(flags.byteLength, GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_SRC);
      const cb = mk(4, GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_SRC | GPUBufferUsage.COPY_DST);
      const rb = dev.createBuffer({ size: 4, usage: GPUBufferUsage.MAP_READ | GPUBufferUsage.COPY_DST });
      out[key] = { n, kept: want };
      for (const name of ['perGroup', 'perItem']) {
        const pipe = pipes[name];
        const bg = dev.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: [{ binding: 0, resource: { buffer: ub } }, { binding: 1, resource: { buffer: fb } }, { binding: 2, resource: { buffer: ob } }, { binding: 3, resource: { buffer: cb } }] });
        const groups = Math.ceil(n / 256);
        const work = (enc, p) => {
          enc.clearBuffer(cb);
          const pass = p.compute();
          pass.setPipeline(pipe); pass.setBindGroup(0, bg); pass.dispatchWorkgroups(groups); pass.end();
        };
        const r = await timeIt(ctx, work, { targetMs: 30 });
        // one checked run: the count that comes back must be the count the page made
        const enc = dev.createCommandEncoder();
        work(enc, { compute: () => enc.beginComputePass() });
        enc.copyBufferToBuffer(cb, 0, rb, 0, 4);
        dev.queue.submit([enc.finish()]);
        await rb.mapAsync(GPUMapMode.READ);
        const got = new Uint32Array(rb.getMappedRange().slice(0))[0];
        rb.unmap();
        const ok = got === want;
        if (!ok) out.ok = false;
        out[key][name] = { ms: r.ms, gpuMs: r.gpuMs, got, ok };
        log(`compact ${n} ${name}: ${C.fmt(r.ms, 3)} ms (${ok ? 'count right' : 'COUNT WRONG: ' + got + ' not ' + want})`);
      }
      for (const b of [ub, fb, ob, cb, rb]) b.destroy();
    }
    return out;
  }

  // ---------------------------------------------------------------- 6. the 150 MB load
  const STAGE_MIB = 48;   // two 16 MiB buffers and one 2048 x 2048 RGBA8 texture, about 50 MB a stage
  async function loadTest(ctx, log, o) {
    const dev = ctx.device;
    const maxStages = o.ceiling ? 16 : 3;
    const out = { ok: false, survivedMB: 0, stages: [], ceiling: !!o.ceiling };
    const fillCode = `
@group(0) @binding(0) var<storage, read_write> d: array<u32>;
@group(0) @binding(1) var<uniform> seed: vec4<u32>;
@compute @workgroup_size(256) fn main(@builtin(global_invocation_id) g: vec3<u32>, @builtin(num_workgroups) nw: vec3<u32>) {
  let i = g.x + g.y * nw.x * 256u;
  if (i < arrayLength(&d)) { d[i] = (i * 2654435761u) ^ seed.x; }
}`;
    const pipe = await scoped(ctx, () => dev.createComputePipelineAsync({ layout: 'auto', compute: { module: dev.createShaderModule({ code: fillCode }), entryPoint: 'main' } }));
    const keep = [];
    const rb = dev.createBuffer({ size: 256 * 4, usage: GPUBufferUsage.MAP_READ | GPUBufferUsage.COPY_DST });
    const bytes = 16 * MIB * (o.scale && o.scale < 1 ? 1 / 16 : 1);
    const mark = (mb) => { try { localStorage.setItem('labLoadMarker', JSON.stringify({ mb, t: Date.now() })); } catch (e) { /* private mode */ } };
    try {
      for (let st = 1; st <= maxStages; st++) {
        const mb = Math.round(st * STAGE_MIB * 1.048576);
        mark(mb);
        const t0 = performance.now();
        let ok = true, note = '';
        try {
          await scoped(ctx, async () => {
            const stageBufs = [];
            for (let b = 0; b < 2; b++) {
              const buf = dev.createBuffer({ size: bytes, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_SRC });
              const ub = dev.createBuffer({ size: 16, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
              const seed = st * 16 + b;
              dev.queue.writeBuffer(ub, 0, new Uint32Array([seed, 0, 0, 0]));
              const bg = dev.createBindGroup({ layout: pipe.getBindGroupLayout(0), entries: [{ binding: 0, resource: { buffer: buf } }, { binding: 1, resource: { buffer: ub } }] });
              const words = bytes / 4, groups = Math.ceil(words / 256), gx = Math.min(groups, 32768), gy = Math.ceil(groups / gx);
              const enc = dev.createCommandEncoder();
              const pass = enc.beginComputePass();
              pass.setPipeline(pipe); pass.setBindGroup(0, bg); pass.dispatchWorkgroups(gx, gy); pass.end();
              dev.queue.submit([enc.finish()]);
              stageBufs.push({ buf, seed, words, ub });
            }
            const tex = dev.createTexture({ size: [2048, 2048], format: 'rgba8unorm', usage: GPUTextureUsage.RENDER_ATTACHMENT | GPUTextureUsage.COPY_SRC });
            const enc = dev.createCommandEncoder();
            enc.beginRenderPass({ colorAttachments: [{ view: tex.createView(), clearValue: { r: st / 16, g: 0.5, b: 0.25, a: 1 }, loadOp: 'clear', storeOp: 'store' }] }).end();
            dev.queue.submit([enc.finish()]);
            await dev.queue.onSubmittedWorkDone();
            checkAlive(ctx);
            // read three words of every buffer back and the first texel of the texture: is the data right?
            for (const sb of stageBufs) {
              for (const at of [0, Math.floor(sb.words / 2), sb.words - 1]) {
                const e = dev.createCommandEncoder();
                e.copyBufferToBuffer(sb.buf, at * 4, rb, 0, 4);
                dev.queue.submit([e.finish()]);
                await rb.mapAsync(GPUMapMode.READ);
                const got = new Uint32Array(rb.getMappedRange().slice(0))[0];
                rb.unmap();
                const want = (Math.imul(at, 2654435761) ^ sb.seed) >>> 0;
                if (got !== want) throw new Error(`data changed at word ${at}: ${got} not ${want}`);
              }
              sb.ub.destroy();
            }
            const e = dev.createCommandEncoder();
            e.copyTextureToBuffer({ texture: tex }, { buffer: rb, bytesPerRow: 256 }, [1, 1]);
            dev.queue.submit([e.finish()]);
            await rb.mapAsync(GPUMapMode.READ);
            const px = new Uint8Array(rb.getMappedRange().slice(0, 4));
            rb.unmap();
            if (Math.abs(px[0] - Math.round(st / 16 * 255)) > 2) throw new Error('the texture lost its colour');
            keep.push(...stageBufs.map((s) => s.buf), tex);
          });
        } catch (e) { ok = false; note = e.message; }
        out.stages.push({ mb, ok, ms: performance.now() - t0, note });
        log(`GPU load ${mb} MB: ${ok ? 'ok' : 'FAILED ' + note} (${C.fmt(performance.now() - t0, 0)} ms)`);
        if (!ok || ctx.lost) { out.note = note || ctx.lost; break; }
        out.survivedMB = mb;
      }
    } finally {
      for (const k of keep) { try { k.destroy(); } catch (e) { /* gone */ } }
      rb.destroy();
      try { localStorage.removeItem('labLoadMarker'); } catch (e) { /* none */ }
    }
    out.ok = out.stages.length === maxStages && out.stages.every((s) => s.ok);
    return out;
  }

  // ---------------------------------------------------------------- 8. the heat curve
  // One fixed frame (a million triangles in the visibility pass, then a thick canopy of cut-out cards), drawn
  // as fast as the chip will go, for `seconds`. Once a second the page keeps the frame time. A phone that heats
  // up slows its chip down: the curve bends up.
  async function heatTest(ctx, log, o) {
    const sc = o.scale || 1;
    const t = makeTargets(ctx);
    const pipes = await makeMeshPipelines(ctx);
    const mesh = await makeMesh(ctx, pipes, Math.round(900e3 * sc), 4);
    const set = await foliageSet(ctx, t);
    const cards = Math.round(7.5 * W * H / 144 * sc);
    const f = await set.get({ shape: 'card', frag: 'cutout', radius: 6 });
    const frame = (enc, p) => { drawMesh(p, t, pipes, mesh, 'indexed', mesh.tris); f.draw(p, cards); };
    const one = await timeIt(ctx, frame, { runs: 2, targetMs: 30 });
    const K = Math.max(1, Math.min(16, Math.round(80 / Math.max(one.ms, 0.1))));
    const series = [];
    const seconds = o.seconds || 600;
    const start = performance.now();
    let acc = [], secStart = start;
    log(`Heat: one frame is ${C.fmt(one.ms)} ms; running it as fast as the chip goes for ${seconds} s.`);
    while (performance.now() - start < seconds * 1000 && !(o.signal && o.signal.stop)) {
      checkAlive(ctx);
      const enc = ctx.device.createCommandEncoder();
      const p = { render: (d) => enc.beginRenderPass(d), compute: (d) => enc.beginComputePass(d) };
      for (let i = 0; i < K; i++) frame(enc, p);
      const t0 = performance.now();
      ctx.device.queue.submit([enc.finish()]);
      await ctx.device.queue.onSubmittedWorkDone();
      acc.push(Math.max(0, performance.now() - t0 - ctx.baseline) / K);
      const now = performance.now();
      if (now - secStart >= 1000) {
        series.push(C.median(acc));
        acc = []; secStart = now;
        if (o.onTick) o.onTick(series);
      }
    }
    mesh.destroy(); set.destroy(); t.destroy();
    return { frameMs: one.ms, batch: K, series, summary: C.heatSummary(series), stopped: !!(o.signal && o.signal.stop) };
  }

  const api = { init, deviceReport, timeIt, W, H, tests: { triangles: trianglesTest, discard: discardTest, astc: astcTest, compact: compactTest, leaves: leavesTest, load: loadTest, heat: heatTest } };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.LabGPU = api;
})(typeof window !== 'undefined' ? window : globalThis);
