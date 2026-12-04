// The live renderer: its light part (see renderer_internal.h).
#include "engine/gpu/renderer_internal.h"

namespace loop::gpu::impl {

wgpu::Texture GpuRenderer::gridTexture(wgpu::TextureDimension dim, uint32_t x, uint32_t y, uint32_t z) {
  wgpu::TextureDescriptor td;
  td.size = {std::max(1u, x), std::max(1u, y), std::max(1u, z)};
  td.format = wgpu::TextureFormat::R32Uint, td.dimension = dim;
  td.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
  return device_.CreateTexture(&td);
}

void GpuRenderer::writeGridTexture(const wgpu::Texture& t, const void* data, uint32_t x, uint32_t y, uint32_t z) {
  wgpu::TexelCopyTextureInfo dst;
  dst.texture = t;
  wgpu::TexelCopyBufferLayout lay;
  lay.bytesPerRow = x * 4, lay.rowsPerImage = y;
  wgpu::Extent3D ext{x, y, z};
  queue_.WriteTexture(&dst, data, static_cast<size_t>(x) * y * z * 4, &lay, &ext);
}

float GpuRenderer::gridSetting() {
  const auto& r = config().render;
  return r.lightGrid ? std::clamp(r.lampGrouping, 1.0f, 64.0f) : 0.0f;
}

void GpuRenderer::layOutGrid() {
  gridKey_ = gridSetting();
  gridError_ = config().render.lampError;
  grid_ = gridKey_ > 0 ? buildLightGrid(gridLampsCpu_, gridKey_, 8, kGridCells, gridError_) : LightGrid();
  if (grid_.on && (gridLampsCpu_.size() != lights_.size() || grid_.entries.size() >= (1u << 20) || grid_.mostEntries >= 4096 ||
                   lights_.size() + grid_.groups.size() > 2 * static_cast<size_t>(kMaxLights)))
    grid_ = LightGrid();
  const uint32_t nx = grid_.on ? grid_.nx : 1, ny = grid_.on ? grid_.ny : 1, nz = grid_.on ? grid_.nz : 1;
  std::vector<uint32_t> cells(static_cast<size_t>(nx) * ny * nz, 0);
  if (grid_.on)
    for (int c = 0; c < grid_.cells(); ++c)
      cells[static_cast<size_t>(c)] = grid_.start[static_cast<size_t>(c)] | ((grid_.start[static_cast<size_t>(c) + 1] - grid_.start[static_cast<size_t>(c)]) << 20);
  gridCellsTex_ = gridTexture(wgpu::TextureDimension::e3D, nx, ny, nz);
  writeGridTexture(gridCellsTex_, cells.data(), nx, ny, nz);
  const uint32_t rows = std::max<uint32_t>(1, static_cast<uint32_t>((grid_.entries.size() + 1023) / 1024));
  gridListTex_ = gridTexture(wgpu::TextureDimension::e2D, 1024, rows, 1);
  gridCellsView_ = gridCellsTex_.CreateView(), gridListView_ = gridListTex_.CreateView();
  lightsDirty_ = true;
  bindGroupsDirty_ = true;
}

LightU GpuRenderer::groupLamp(const LightGrid::Group& grp) const {
  LightU u{};
  const LightU& f = lights_[grp.members[0]];
  Vec3 col(0), dir(0);
  float r = grp.radius;
  for (uint32_t k : grp.members) {
    const LightU& m = lights_[k];
    r = std::max(r, length(m.pos.xyz() - grp.center) + m.pos.w);
    if (f.dir.w > 1.5f) col = col + m.color.xyz() * (m.cone.z * m.cone.w), dir = dir + m.dir.xyz();
    else col = col + m.color.xyz();
  }
  u.pos = {grp.center, std::max(r, 0.01f)};
  u.color = {col, 0};
  if (f.dir.w > 1.5f) u.dir = {normalize(dir), 2}, u.cone = {0, 0, 1, 1};
  else u.dir = {0, -1, 0, 0};
  return u;
}

void GpuRenderer::keepGrid() {
  if (!gridCellsTex_ || gridSetting() != gridKey_ || config().render.lampError != gridError_) layOutGrid();
}

void GpuRenderer::uploadLights(const Vec3& eye) {
  if (lights_.empty()) return;
  if (!lightsDirty_ && length(eye - lightsEye_) < 0.5f) return;
  lightsDirty_ = false;
  lightsEye_ = eye;
  std::vector<std::pair<float, uint32_t>> rank(lights_.size());
  for (size_t i = 0; i < lights_.size(); ++i) {
    const LightU& L = lights_[i];
    Vec3 d = L.pos.xyz() - eye;
    // panels go last: they cast no ray shadows, so the shader's few shadow
    // rays go to the bulbs, lanterns and fires
    if (L.dir.w > 1.5f) {
      rank[i] = {-1.0f / (1.0f + dot(d, d)), static_cast<uint32_t>(i)};
      continue;
    }
    rank[i] = {luminance(L.color.xyz()) / std::max(dot(d, d), 0.25f), static_cast<uint32_t>(i)};
  }
  std::stable_sort(rank.begin(), rank.end(), [](auto& a, auto& b) { return a.first > b.first; });
  keepLampRows(rank);
  sortedLights_.resize(lights_.size());
  for (size_t i = 0; i < rank.size(); ++i) sortedLights_[i] = lights_[rank[i].second];
  queue_.WriteBuffer(lightsBuf_, 0, sortedLights_.data(), sortedLights_.size() * sizeof(LightU));
  // the groups after the lamps; the grid's lists name lamps by where they
  // now sit in that order, groups by their place after them
  if (grid_.on && gridListTex_) {
    std::vector<LightU> groups;
    for (const LightGrid::Group& grp : grid_.groups) groups.push_back(groupLamp(grp));
    queue_.WriteBuffer(lightsBuf_, sortedLights_.size() * sizeof(LightU), groups.data(), groups.size() * sizeof(LightU));
    std::vector<uint32_t> at(lights_.size());
    for (size_t i = 0; i < rank.size(); ++i) at[rank[i].second] = static_cast<uint32_t>(i);
    const uint32_t rows = std::max<uint32_t>(1, static_cast<uint32_t>((grid_.entries.size() + 1023) / 1024));
    std::vector<uint32_t> list(static_cast<size_t>(rows) * 1024, 0);
    const uint32_t n = static_cast<uint32_t>(lights_.size());
    for (size_t j = 0; j < grid_.entries.size(); ++j) list[j] = grid_.entries[j] < n ? at[grid_.entries[j]] : grid_.entries[j];
    writeGridTexture(gridListTex_, list.data(), 1024, rows, 1);
  }
}

Vec3 GpuRenderer::whiteBalanceGains(float temperature, float tint) {
  Vec3 g = kelvin(6500 - temperature * 3000) / kelvin(6500);
  if (temperature < 0) g = kelvin(6500 / (1 + temperature * 0.6f)) / kelvin(6500);
  g = g * Vec3(1 + tint * 0.08f, 1 - tint * 0.12f, 1 + tint * 0.08f);
  return g / luminance(g);
}

wgpu::Buffer GpuRenderer::buffer(size_t size, wgpu::BufferUsage usage) {
  wgpu::BufferDescriptor bd;
  bd.size = (size + 15) & ~size_t(15);
  bd.usage = usage;
  return device_.CreateBuffer(&bd);
}

bool GpuRenderer::ensureStorage(wgpu::Buffer& b, size_t& cap, size_t stride, size_t count) {
  if (b && count <= cap) return false;
  cap = std::max<size_t>(count, cap * 2);
  if (b) b.Destroy();
  b = buffer(stride * cap, wgpu::BufferUsage::Storage | wgpu::BufferUsage::CopyDst);
  bindGroupsDirty_ = true;
  return true;
}

}  // namespace loop::gpu::impl
