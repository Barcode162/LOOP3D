// The live renderer: its clusters part (see renderer_internal.h).
#include "engine/gpu/renderer_internal.h"

namespace loop::gpu::impl {

void GpuRenderer::uploadClusters(const Scene& scene) {
  std::vector<const Mesh*> meshes;
  for (const Mesh& m : scene.meshes) meshes.push_back(&m);
  Cook::shared().cookAll(meshes);
  const std::vector<char> marked = meshesInSurfaces(scene);
  // every mesh's tree first, so the pool's room is known: it is written once, in place. (Built up in pieces
  // that grow by doubling and then copied into one, a forest's pool wanted several times its own size at once:
  // more than the web player's 1 GB holds.)
  std::vector<std::shared_ptr<const ClusterTree>> trees(scene.meshes.size());
  size_t vertCount = 0, idxCount = 0, clusterCount = 0;
  for (size_t mi = 0; mi < scene.meshes.size(); ++mi) {
    const Mesh& m = scene.meshes[mi];
    trees[mi] = marked[mi] ? Cook::shared().clustersKeepingMarks(m) : Cook::shared().clusters(m);
    vertCount += m.positions.size() + trees[mi]->extraPositions.size();
    clusterCount += trees[mi]->clusters.size();
    for (const Cluster& cl : trees[mi]->clusters) idxCount += cl.count * 3;
  }
  // one pool (WebGPU promises only 8 buffers a stage): where the corners and the clusters start, the
  // vertices (9 words each), the corners, the clusters
  std::vector<uint32_t> all(2 + vertCount * 9 + idxCount + clusterCount * 16);
  uint32_t* vOut = all.data() + 2;
  uint32_t* iOut = vOut + vertCount * 9;
  all[0] = static_cast<uint32_t>(2 + vertCount * 9);
  all[1] = static_cast<uint32_t>(all[0] + idxCount);
  auto vertex = [&](Vec3 p, Vec3 n, Vec2 uv, float mark) {
    const float f[9] = {p.x, p.y, p.z, n.x, n.y, n.z, uv.x, uv.y, mark};
    std::memcpy(vOut, f, sizeof f);
    vOut += 9;
  };
  std::vector<ClusterU> clusters;
  clusters.reserve(clusterCount);
  std::vector<MeshInfoU> info;
  info.reserve(scene.meshes.size());
  uint32_t base = 0, corner = 0;
  for (size_t mi = 0; mi < scene.meshes.size(); ++mi) {
    const Mesh& m = scene.meshes[mi];
    // drawn in a surface: the tree whose simpler levels keep where its marks change
    const ClusterTree& tree = *trees[mi];
    std::shared_ptr<const Marks> mk = marked[mi] ? Cook::shared().marks(m) : nullptr;
    info.push_back({static_cast<uint32_t>(clusters.size()), static_cast<uint32_t>(tree.clusters.size()), base, 0});
    for (size_t i = 0; i < m.positions.size(); ++i)
      vertex(m.positions[i], i < m.normals.size() ? m.normals[i] : Vec3{0, 1, 0}, i < m.uvs.size() ? m.uvs[i] : Vec2{}, packedMarks(mk.get(), i));
    // the thinned pieces' bigger corners, after the mesh's own (each with its source's marks)
    for (size_t k = 0; k < tree.extraPositions.size(); ++k) {
      uint32_t i = tree.extraSource[k];
      vertex(tree.extraPositions[k], i < m.normals.size() ? m.normals[i] : Vec3{0, 1, 0}, i < m.uvs.size() ? m.uvs[i] : Vec2{}, packedMarks(mk.get(), i));
    }
    for (const Cluster& cl : tree.clusters) {
      ClusterU u;
      u.bounds = cl.bounds, u.lod = cl.lodSphere, u.parent = cl.parentSphere;
      u.error = cl.error, u.parentError = cl.parentError >= kInf ? 3.0e38f : cl.parentError;
      u.first = corner, u.count = cl.count;
      for (uint32_t k = 0; k < cl.count * 3; ++k) *iOut++ = base + tree.indices[cl.first + k];
      corner += cl.count * 3;
      clusters.push_back(u);
    }
    if (!m.pulls.empty()) poolSkin(m, mi, base, tree, clusters, info.back().clusterFirst);
    base += static_cast<uint32_t>(m.positions.size() + tree.extraPositions.size());
  }
  trees.clear();
  auto send = [&](wgpu::Buffer& b, const void* data, size_t bytes) {
    if (b) b.Destroy();
    b = buffer(std::max<size_t>(bytes, 16), wgpu::BufferUsage::Storage | wgpu::BufferUsage::CopyDst);
    if (bytes) queue_.WriteBuffer(b, 0, data, (bytes + 3) & ~size_t(3));
  };
  poolClusterWord_ = all[1];
  std::memcpy(all.data() + all[1], clusters.data(), clusters.size() * sizeof(ClusterU));
  send(poolVerts_, all.data(), all.size() * 4);
  send(poolMeshes_, info.data(), info.size() * sizeof(MeshInfoU));
  poolClusters_ = poolVerts_;
  pooledMeshes_ = scene.meshes.size(), poolClusterCount_ = clusters.size();
  meshClusterCount_.clear();
  for (const MeshInfoU& m : info) meshClusterCount_.push_back(m.clusterCount);
  bindGroupsDirty_ = true;
  bendSkins(scene);  // the pool came with the skins at rest: bend them again
}

void GpuRenderer::wantClusters(const Scene& scene) {
  if (!config().render.clusters || pooledMeshes_ == scene.meshes.size()) return;
#if defined(__EMSCRIPTEN_PTHREADS__)
  if (cookJob_ && !cookJob_->done) return;  // still cooking
  if (cookJob_ && cookJob_->meshes.size() == scene.meshes.size()) {
    cookJob_.reset();
    uploadClusters(scene);
    return;
  }
  auto job = std::make_shared<CookJob>();
  for (const Mesh& m : scene.meshes) {
    Mesh c;
    c.positions = m.positions, c.indices = m.indices;
    job->meshes.push_back(std::move(c));
  }
  cookJob_ = job;
  std::thread([job] {
    Cook::shared().cookAll(job->meshes);
    job->done = true;
  }).detach();
#else
  uploadClusters(scene);
#endif
}

bool GpuRenderer::clustersReady() const {
  return config().render.clusters && quality_ != Quality::kUltra && poolClusters_ && visView_ && pooledMeshes_ == meshes_.size() && pooledMeshes_ > 0;
}

void GpuRenderer::prepareList(ClusterList& L, const std::vector<Batch>& draws, const Mat4& viewProj, Vec3 eye, float perPixel, float occlusion, int movers, const Mat4* cull, bool split) {
  L.cpu.clear();
  L.solid = UINT32_MAX;
  size_t room = 0;
  auto cuts = [&](uint32_t slot) {
    const uint32_t mat = slot < instData_.size() ? instData_[slot].material[0] : 0;
    return mat < matCuts_.size() && matCuts_[mat] != 0;
  };
  for (int pass = 0; pass < (split ? 2 : 1); ++pass) {
    for (const Batch& b : draws) {
      if (b.glass) continue;
      for (uint32_t i = b.first; i < b.first + b.count; ++i) {
        uint32_t slot = visible_[i];
        if (movers && ((slot < isMover_.size() && isMover_[slot]) ? 2 : 1) != movers) continue;
        if (split && cuts(slot) != (pass == 1)) continue;  // solid ones first, then the ones that cut holes
        uint32_t mesh = slot < instData_.size() ? instData_[slot].material[1] : 0;
        L.cpu.push_back(slot);
        L.cpu.push_back(static_cast<uint32_t>(room));  // its stretch: room for every cluster it has
        room += mesh < meshClusterCount_.size() ? meshClusterCount_[mesh] : 0;
      }
    }
    if (split && pass == 0) L.solid = static_cast<uint32_t>(L.cpu.size() / 2);
  }
  finishList(L, room, viewProj, eye, perPixel, occlusion, cull);
}

void GpuRenderer::prepareSlots(ClusterList& L, const std::vector<uint32_t>& slots, const Mat4& viewProj, Vec3 eye, float perPixel) {
  L.cpu.clear();
  L.solid = UINT32_MAX;
  size_t room = 0;
  for (uint32_t slot : slots) {
    uint32_t mesh = slot < instData_.size() ? instData_[slot].material[1] : 0;
    L.cpu.push_back(slot);
    L.cpu.push_back(static_cast<uint32_t>(room));
    room += mesh < meshClusterCount_.size() ? meshClusterCount_[mesh] : 0;
  }
  finishList(L, room, viewProj, eye, perPixel, 0);
}

void GpuRenderer::finishList(ClusterList& L, size_t room, const Mat4& viewProj, Vec3 eye, float perPixel, float occlusion, const Mat4* cull) {
  L.count = static_cast<uint32_t>(L.cpu.size() / 2);
  L.solid = std::min(L.solid, L.count);
  if (L.cpu.empty()) L.cpu = {0, 0};
  if (!L.ubo) L.ubo = buffer(288, wgpu::BufferUsage::Uniform | wgpu::BufferUsage::CopyDst);
  if (!L.args) L.args = buffer(48, wgpu::BufferUsage::Storage | wgpu::BufferUsage::Indirect | wgpu::BufferUsage::CopyDst | wgpu::BufferUsage::CopySrc);
  if (ensureStorage(L.cullList, L.cullListCap, 8, L.cpu.size() / 2)) bindGroupsDirty_ = true;
  if (ensureStorage(L.drawn, L.drawnCap, 8, std::max<size_t>(room, 1))) bindGroupsDirty_ = true;
  if (ensureStorage(L.stretch, L.stretchCap, 8, std::max<size_t>(room, 1))) bindGroupsDirty_ = true;
  if (ensureStorage(L.counts, L.countsCap, 8, std::max<size_t>(L.count, 1))) bindGroupsDirty_ = true;
  if (!L.cullGroup) bindGroupsDirty_ = true;
  queue_.WriteBuffer(L.cullList, 0, L.cpu.data(), L.cpu.size() * sizeof(uint32_t));
  struct {
    Vec4 planes[6];
    Vec4 eye, params;
    Vec4 occl, occl2;
    Mat4 oldView, newView;
  } u;
  // what's hidden (phase 4): the old pyramid (last frame's) and the new (this frame's first pass)
  const int was = hzbIndex_ ^ 1, now = hzbIndex_;
  u.occl = Vec4(occlusion, static_cast<float>(hzbSize_[was].z), hzbSize_[was].w0, hzbSize_[was].h0);
  u.occl2 = Vec4(static_cast<float>(hzbSizeNow().z), hzbSizeNow().w0, hzbSizeNow().h0, 0.0f);
  u.oldView = hzbView_[was], u.newView = viewProj;
  (void)now;
  Frustum fr = Frustum::fromViewProj(cull ? *cull : viewProj);
  for (int i = 0; i < 6; ++i) u.planes[i] = Vec4(fr.p[i].n, fr.p[i].d);
  u.eye = Vec4(eye, perPixel);
  u.params = Vec4(config().render.clusterError, static_cast<float>(L.count), static_cast<float>(room), static_cast<float>(L.solid));  // render.clusterError: pixels
  queue_.WriteBuffer(L.ubo, 0, &u, sizeof u);
}

const wgpu::PassTimestampWrites* GpuRenderer::stamp(wgpu::PassTimestampWrites& w) {
  if (stampSlot_ < 0 || graph_.current() < 0 || stampSteps_.size() >= kStampPairs) return nullptr;
  uint32_t i = static_cast<uint32_t>(stampSteps_.size());
  w.querySet = stampSet_, w.beginningOfPassWriteIndex = 2 * i, w.endOfPassWriteIndex = 2 * i + 1;
  stampSteps_.push_back(stampAs_ ? std::string(stampAs_) : graph_.steps()[static_cast<size_t>(graph_.current())].name);
  return &w;
}

void GpuRenderer::runCull(wgpu::CommandEncoder& enc, const ClusterList& L) {
  wgpu::PassTimestampWrites tw;
  wgpu::ComputePassDescriptor cd;
  cd.timestampWrites = stamp(tw);
  wgpu::ComputePassEncoder cp = enc.BeginComputePass(&cd);
  cp.SetBindGroup(0, hzbIndex_ && L.cullGroupB ? L.cullGroupB : L.cullGroup);
  uint32_t n = std::max(L.count, 1u), x = std::min(n, 65535u);
  cp.SetPipeline(cullPipe_);
  cp.DispatchWorkgroups(x, (n + x - 1) / x);
  cp.SetPipeline(countPipe_);
  cp.DispatchWorkgroups(1);
  cp.SetPipeline(packPipe_);
  cp.DispatchWorkgroups(x, (n + x - 1) / x);
  cp.End();
}

void GpuRenderer::drawBatches(wgpu::RenderPassEncoder& pass, bool glass, bool shadow) {
  for (const Batch& b : shadow ? shadowDraws_ : sceneDraws_) {
    if (b.glass != glass && !shadow) continue;
    const GpuMesh& m = meshes_[b.mesh];
    if (!m.indexCount) continue;
    pass.SetVertexBuffer(0, m.vb);
    pass.SetIndexBuffer(m.ib, wgpu::IndexFormat::Uint32);
    pass.DrawIndexed(m.indexCount, b.count, 0, 0, b.first);
    ++drawCalls_;
  }
}

void GpuRenderer::drawList(wgpu::RenderPassEncoder& pass, const std::vector<Batch>& list) {
  for (const Batch& b : list) {
    const GpuMesh& m = meshes_[b.mesh];
    if (!m.indexCount) continue;
    pass.SetVertexBuffer(0, m.vb);
    pass.SetIndexBuffer(m.ib, wgpu::IndexFormat::Uint32);
    pass.DrawIndexed(m.indexCount, b.count, 0, 0, b.first);
    ++drawCalls_;
  }
}

void GpuRenderer::postPass(wgpu::CommandEncoder& enc, wgpu::TextureView target, wgpu::RenderPipeline& pipe, wgpu::BindGroup& group, bool load, uint32_t vw, uint32_t vh) {
  wgpu::RenderPassColorAttachment ca;
  ca.view = target;
  ca.loadOp = load ? wgpu::LoadOp::Load : wgpu::LoadOp::Clear;
  ca.storeOp = wgpu::StoreOp::Store;
  ca.clearValue = {0, 0, 0, 1};
  wgpu::RenderPassDescriptor rp;
  rp.colorAttachmentCount = 1;
  rp.colorAttachments = &ca;
  wgpu::PassTimestampWrites tw;
  rp.timestampWrites = stamp(tw);
  wgpu::RenderPassEncoder pass = enc.BeginRenderPass(&rp);
  if (vw && vh) pass.SetViewport(0, 0, static_cast<float>(vw), static_cast<float>(vh), 0, 1);
  pass.SetPipeline(pipe);
  pass.SetBindGroup(0, group);
  pass.Draw(3);
  pass.End();
}

}  // namespace loop::gpu::impl
