// The live renderer: bounced light, worked out on the graphics chip while the
// game runs (see renderer_internal.h and shaders/bounce.wgsl.h).
//
// It replaced a bake on the main thread: the film renderer's path tracer was
// handed a copy of the whole scene (tens of MB, a fifth of a second for the
// Loft) and baked a few probes a frame, a minute or more for a room, and a
// moving lamp started it again near where the lamp went. Now the world's
// shape is kept in blocks on the chip, and every frame a share of the probes
// sends its rays through them: a full sweep about every eight frames, so a lamp
// that moves, dims or goes out has its bounce follow at once.
#include "engine/gpu/renderer_internal.h"

#include "engine/core/random.h"

namespace loop::gpu::impl {

namespace {

struct VoxGridU {
  Vec4 origin;        // the blocks' low corner; w: a block's size (m)
  uint32_t dims[4];   // blocks x, y, z; the way the pass looks (0 x, 1 y, 2 z)
};
struct BounceU {
  Vec4 probe0;         // the first probe; w: the spacing
  uint32_t probes[4];  // probes x, y, z, how many
  Vec4 vox0;           // the blocks' low corner; w: a block's size
  uint32_t voxN[4];    // blocks x, y, z; the lamps to light with
  uint32_t job[4];     // the first probe this frame, how many, the update's number, -
  Mat4 turn;           // this frame's turn of the rays
};
static_assert(sizeof(VoxGridU) == 32, "block grid layout");
static_assert(sizeof(BounceU) == 144, "bounce layout");

// At most this many blocks (three words each: 12 MB), and this many a side.
constexpr uint64_t kMostBlocks = uint64_t(1) << 20;
constexpr uint32_t kMostSide = 384;

}  // namespace

// The probes' picture: the six faces one above another (the scene shader's
// cacheLight4 reads it so), written by the probes' update.
void GpuRenderer::makeCacheTextures() {
  const uint32_t x = cache_.on ? static_cast<uint32_t>(cache_.nx) : 1, y = cache_.on ? static_cast<uint32_t>(cache_.ny) : 1;
  const uint32_t z = (cache_.on ? static_cast<uint32_t>(cache_.nz) : 1) * 6;
  wgpu::TextureDescriptor td;
  td.size = {x, y, z};
  td.dimension = wgpu::TextureDimension::e3D;
  td.format = wgpu::TextureFormat::RGBA16Float;
  td.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::StorageBinding | wgpu::TextureUsage::CopyDst;
  if (cacheTex_) cacheTex_.Destroy();
  cacheTex_ = device_.CreateTexture(&td);
  cacheView_ = cacheTex_.CreateView();
  bindGroupsDirty_ = true;
  bounceGroupsDirty_ = true;
}

void GpuRenderer::makeBounce() {
  if (bouncePipe_ && voxPipe_) return;
  LoadStep t("pipelines");
  const auto C = wgpu::ShaderStage::Compute, F = wgpu::ShaderStage::Fragment, V = wgpu::ShaderStage::Vertex;
  wgpu::BindGroupLayoutEntry pics = tex(2, F);
  pics.texture.viewDimension = wgpu::TextureViewDimension::e2DArray;
  voxLayout_ = layout({ssbo(0, F, true), ubo(1, V | F), pics});
  wgpu::BindGroupLayoutEntry out;
  out.binding = 3, out.visibility = C;
  out.storageTexture.access = wgpu::StorageTextureAccess::WriteOnly;
  out.storageTexture.format = wgpu::TextureFormat::RGBA16Float;
  out.storageTexture.viewDimension = wgpu::TextureViewDimension::e3D;
  bounceLayout_ = layout({ubo(0, C), ssbo(1, C), ssbo(2, C, true), out});
  auto pipeLayout = [&](std::vector<wgpu::BindGroupLayout> ls) {
    wgpu::PipelineLayoutDescriptor d;
    d.bindGroupLayoutCount = ls.size();
    d.bindGroupLayouts = ls.data();
    return device_.CreatePipelineLayout(&d);
  };
  {
    // the world's shape in blocks: each thing drawn looking along x, y and z
    wgpu::ShaderModule vm = module(std::string(kCommonWgsl) + kVoxelWgsl, "blocks");
    wgpu::VertexAttribute pos;
    pos.format = wgpu::VertexFormat::Float32x3, pos.offset = 0, pos.shaderLocation = 0;
    wgpu::VertexBufferLayout vbl;
    vbl.arrayStride = 36;  // the meshes' vertices (renderer_scene.cpp upload)
    vbl.attributeCount = 1;
    vbl.attributes = &pos;
    wgpu::RenderPipelineDescriptor d;
    d.layout = pipeLayout({scene0Layout_, voxLayout_});
    d.vertex.module = vm;
    d.vertex.entryPoint = "vsVoxel";
    d.vertex.bufferCount = 1, d.vertex.buffers = &vbl;
    wgpu::ColorTargetState ct;  // never written: the blocks are written as the pixels are found
    ct.format = wgpu::TextureFormat::R8Unorm;
    ct.writeMask = wgpu::ColorWriteMask::None;
    wgpu::FragmentState fst;
    fst.module = vm;
    fst.entryPoint = "fsVoxel";
    fst.targetCount = 1;
    fst.targets = &ct;
    d.fragment = &fst;
    d.primitive.cullMode = wgpu::CullMode::None;
    voxPipe_ = device_.CreateRenderPipeline(&d);
  }
  {
    wgpu::ComputePipelineDescriptor d;
    d.layout = pipeLayout({scene0Layout_, bounceLayout_});
    d.compute.module = module(std::string(kCommonWgsl) + kBounceWgsl, "bounce");
    d.compute.entryPoint = "update";
    bouncePipe_ = device_.CreateComputePipeline(&d);
  }
  for (auto& u : voxGridUbo_) u = buffer(sizeof(VoxGridU), wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst);
  bounceUbo_ = buffer(sizeof(BounceU), wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst);
}

// The probes' layout over everything in the scene, and the blocks over the
// same box; laid out again when the shapes, the places or the settings change
// (and the probes' light kept when the layout comes out the same).
void GpuRenderer::keepLightCache(Vec3 eye) {
  (void)eye;
  const auto& r = config().render;
  if (!r.lightCache || !lastScene_ || quality_ == Quality::kUltra) {
    if (cache_.on) cache_ = LightCache(), makeCacheTextures();
    return;
  }
  makeBounce();
  static const std::vector<std::string> kFrom = {"shapes", "placements", "settings"};
  if (!changes_.stale(cacheMade_, kFrom)) return;
  changes_.made(cacheMade_, kFrom);
  voxStale_ = true;
  AABB box;
  for (size_t i = 0; i < instBox_.size(); ++i)
    if (i >= instHidden_.size() || !instHidden_[i]) box.grow(instBox_[i]);
  LightCache next = layOutLightCache(box, std::clamp(r.lightCacheProbes, 64, 8192), 1.0f);
  const bool same = next.on && cache_.on && next.nx == cache_.nx && next.ny == cache_.ny && next.nz == cache_.nz &&
                    length(next.origin - cache_.origin) < 1e-3f && std::fabs(next.spacing - cache_.spacing) < 1e-4f;
  if (!same) {
    cache_ = std::move(next);
    makeCacheTextures();
    if (keptBuf_) keptBuf_.Destroy();
    // seven numbers of four a probe: its six faces and its state, all nothing until it is first lit
    keptBuf_ = buffer(std::max<size_t>(static_cast<size_t>(cache_.probes()) * 7 * 16, 16), wgpu::BufferUsage::Storage | wgpu::BufferUsage::CopyDst);
    bounceLit_ = 0, bounceNext_ = 0;
  }
  if (!cache_.on) return;
  // the blocks: over the probes' box, a quarter of their spacing wide (wider
  // for a big world, so they stay within kMostBlocks)
  const Vec3 lo = cache_.origin - Vec3(cache_.spacing * 0.5f);
  const Vec3 size = Vec3(static_cast<float>(cache_.nx), static_cast<float>(cache_.ny), static_cast<float>(cache_.nz)) * cache_.spacing;
  float cell = cache_.spacing * 0.25f;
  auto side = [&](float s) { return std::max<uint32_t>(1, static_cast<uint32_t>(std::ceil(s / cell))); };
  while (static_cast<uint64_t>(side(size.x)) * side(size.y) * side(size.z) > kMostBlocks || std::max({side(size.x), side(size.y), side(size.z)}) > kMostSide) cell *= 1.1f;
  Blocks b;
  b.origin = lo, b.cell = cell, b.nx = side(size.x), b.ny = side(size.y), b.nz = side(size.z);
  if (b.nx != vox_.nx || b.ny != vox_.ny || b.nz != vox_.nz || !voxBuf_) {
    if (voxBuf_) voxBuf_.Destroy();
    voxBuf_ = buffer(static_cast<size_t>(b.nx) * b.ny * b.nz * 12, wgpu::BufferUsage::Storage | wgpu::BufferUsage::CopyDst);
    const uint32_t t = std::max({b.nx, b.ny, b.nz});
    if (t > voxTargetSize_) {
      wgpu::TextureDescriptor td;
      td.size = {t, t, 1};
      td.format = wgpu::TextureFormat::R8Unorm;
      td.usage = wgpu::TextureUsage::RenderAttachment;
      voxTarget_ = device_.CreateTexture(&td);
      voxTargetView_ = voxTarget_.CreateView();
      voxTargetSize_ = t;
    }
    bounceGroupsDirty_ = true;
  }
  vox_ = b;
}

// The world's shape in blocks, made again when it went stale (at most four
// times a second): every opaque thing, but not a lamp's own glowing shape nor a
// glowing thing smaller than a block (the lamp lights instead), nor glass
// (light goes through it).
void GpuRenderer::bounceShape(wgpu::CommandEncoder& enc) {
  if (!voxStale_ || !bounceOn() || !lastScene_) return;
  const double now = emscripten_get_now();
  if (now - voxAt_ < 250) return;
  voxStale_ = false, voxAt_ = now;
  std::vector<char> glowOnly(instData_.size(), 0);
  for (const Light& L : lastScene_->lights)
    if (L.standsFor >= 0 && L.standsFor < static_cast<int>(slotOf_.size()) && slotOf_[L.standsFor] >= 0 && slotOf_[L.standsFor] < static_cast<int>(glowOnly.size()))
      glowOnly[static_cast<size_t>(slotOf_[L.standsFor])] = 1;
  // a glowing thing smaller than a block (a bulb's glass, a flame) is left out
  // too: as a whole block it would shine many times its size (the Dark Room's
  // 3 cm bulb as a 25 cm cube of light), and its lamp lights the room already
  const std::vector<Material>& mats = lastScene_->materials;
  for (size_t i = 0; i < glowOnly.size() && i < instBox_.size(); ++i) {
    const uint32_t m = instData_[i].material[0];
    if (m >= mats.size() || std::max({mats[m].emission.x, mats[m].emission.y, mats[m].emission.z}) <= 0) continue;
    const Vec3 e = instBox_[i].hi - instBox_[i].lo;
    if (std::max({e.x, e.y, e.z}) < vox_.cell) glowOnly[i] = 1;
  }
  // a big world is made from its simpler shapes (the blocks are coarse anyway)
  uint64_t tris = 0;
  for (const Batch& bt : batches_)
    if (!bt.glass && bt.mesh >= 0 && bt.mesh < static_cast<int>(meshes_.size())) tris += static_cast<uint64_t>(meshes_[bt.mesh].indexCount / 3) * bt.count;
  const int level = tris > 3000000 ? 2 : tris > 1000000 ? 1 : 0;
  std::vector<uint32_t> ids;
  voxDraws_.clear();
  for (const Batch& bt : batches_) {
    if (bt.glass) continue;
    const int mesh = lodOf(bt.mesh, level);
    if (mesh < 0 || mesh >= static_cast<int>(meshes_.size()) || !meshes_[mesh].indexCount) continue;
    const uint32_t start = static_cast<uint32_t>(ids.size());
    for (uint32_t i = bt.first; i < bt.first + bt.count; ++i)
      if (!(i < instHidden_.size() && instHidden_[i]) && !(i < glowOnly.size() && glowOnly[i])) ids.push_back(i);
    if (ids.size() > start) voxDraws_.push_back({mesh, start, static_cast<uint32_t>(ids.size()) - start, false});
  }
  if (ids.empty()) ids.push_back(0);
  ensureStorage(voxIdsBuf_, voxIdsCap_, sizeof(uint32_t), ids.size());
  queue_.WriteBuffer(voxIdsBuf_, 0, ids.data(), ids.size() * sizeof(uint32_t));
  voxGroup0_ = group(scene0Layout_, {bufE(0, frameUbo_), bufE(1, lightsBuf_), bufE(2, materialsBuf_), bufE(3, instancesBuf_), bufE(5, voxIdsBuf_)});
  // the pictures (made again when the scene's are): each thing's colour, averaged
  for (int k = 0; k < 3; ++k) voxGroup1_[k] = group(voxLayout_, {bufE(0, voxBuf_), bufE(1, voxGridUbo_[k]), texE(2, modelView_)});
  enc.ClearBuffer(voxBuf_, 0, static_cast<uint64_t>(vox_.nx) * vox_.ny * vox_.nz * 12);
  const uint32_t view[3][2] = {{vox_.ny, vox_.nz}, {vox_.nz, vox_.nx}, {vox_.nx, vox_.ny}};
  for (uint32_t k = 0; k < 3; ++k) {
    VoxGridU g{Vec4(vox_.origin, vox_.cell), {vox_.nx, vox_.ny, vox_.nz, k}};
    queue_.WriteBuffer(voxGridUbo_[k], 0, &g, sizeof g);
    wgpu::RenderPassColorAttachment ca;
    ca.view = voxTargetView_;
    ca.loadOp = wgpu::LoadOp::Clear;
    ca.storeOp = wgpu::StoreOp::Discard;
    wgpu::RenderPassDescriptor rp;
    rp.colorAttachmentCount = 1;
    rp.colorAttachments = &ca;
    wgpu::PassTimestampWrites tw;
    rp.timestampWrites = stamp(tw);
    wgpu::RenderPassEncoder pass = enc.BeginRenderPass(&rp);
    pass.SetViewport(0, 0, static_cast<float>(view[k][0]), static_cast<float>(view[k][1]), 0, 1);
    pass.SetPipeline(voxPipe_);
    pass.SetBindGroup(0, voxGroup0_);
    pass.SetBindGroup(1, voxGroup1_[k]);
    for (const Batch& bt : voxDraws_) {
      const GpuMesh& m = meshes_[bt.mesh];
      pass.SetVertexBuffer(0, m.vb);
      pass.SetIndexBuffer(m.ib, wgpu::IndexFormat::Uint32);
      pass.DrawIndexed(m.indexCount, bt.count, 0, 0, bt.first);
      ++drawCalls_;
    }
    pass.End();
  }
}

// This frame's share of the probes lit: all of them the first time (a scene
// shows its bounce from its first frame), then an eighth a frame.
void GpuRenderer::bounceLight(wgpu::CommandEncoder& enc) {
  if (!bounceOn()) return;
  if (bounceGroupsDirty_) {
    bounceGroup_ = group(bounceLayout_, {bufE(0, bounceUbo_), bufE(1, voxBuf_), bufE(2, keptBuf_), texE(3, cacheView_)});
    bounceGroupsDirty_ = false;
  }
  const uint32_t total = static_cast<uint32_t>(cache_.probes());
  if (!total) return;
  const uint32_t share = bounceLit_ < total ? total : std::clamp<uint32_t>(total / 8, std::min<uint32_t>(64, total), 512);
  // the rays turned anew each frame, so the probes see every way over time
  const uint32_t h = hashCombine(bounceFrame_ * 2654435761u, 0x6b6f756eu);
  const Vec3 axis(toUnit(hash32(h)) * 2 - 1, toUnit(hash32(h + 1)) * 2 - 1, toUnit(hash32(h + 2)) * 2 - 1);
  const Quat q = Quat::axisAngle(length(axis) > 1e-3f ? axis : Vec3(0, 1, 0), toUnit(hash32(h + 3)) * kTwoPi);
  BounceU u;
  u.probe0 = Vec4(cache_.origin, cache_.spacing);
  u.probes[0] = static_cast<uint32_t>(cache_.nx), u.probes[1] = static_cast<uint32_t>(cache_.ny), u.probes[2] = static_cast<uint32_t>(cache_.nz), u.probes[3] = total;
  u.vox0 = Vec4(vox_.origin, vox_.cell);
  u.voxN[0] = vox_.nx, u.voxN[1] = vox_.ny, u.voxN[2] = vox_.nz, u.voxN[3] = static_cast<uint32_t>(lightCount());
  u.job[0] = bounceNext_, u.job[1] = share, u.job[2] = bounceFrame_, u.job[3] = 0;
  u.turn = Mat4::rotation(q);
  queue_.WriteBuffer(bounceUbo_, 0, &u, sizeof u);
  wgpu::PassTimestampWrites tw;
  wgpu::ComputePassDescriptor cd;
  cd.timestampWrites = stamp(tw);
  wgpu::ComputePassEncoder cp = enc.BeginComputePass(&cd);
  cp.SetPipeline(bouncePipe_);
  cp.SetBindGroup(0, sceneGroup0_);
  cp.SetBindGroup(1, bounceGroup_);
  cp.DispatchWorkgroups(share);
  cp.End();
  bounceNext_ = (bounceNext_ + share) % total;
  if (bounceLit_ < total && bounceLit_ + share >= total) LoadSteps::get().mark("bounced light lit");
  bounceLit_ += share;
  ++bounceFrame_;
}

}  // namespace loop::gpu::impl
