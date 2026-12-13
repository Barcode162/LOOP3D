#include "engine/anim/rig.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <map>

#include "engine/anim/skeleton.h"

namespace loop::anim {
namespace {

bool nearlyIdentity(const Mat4& m) {
  for (int c = 0; c < 4; ++c)
    for (int r = 0; r < 4; ++r)
      if (std::fabs(m.m[c][r] - (c == r ? 1.0f : 0.0f)) > 1e-5f) return false;
  return true;
}

// A track's value at `time`: the first key before it starts, the last after
// it ends, and between keys as the track says (a turn slerped when straight).
void sampleTrack(const GltfTrack& t, float time, float* out) {
  const int n = t.path == 'r' ? 4 : 3;
  const size_t keys = t.times.size();
  const int per = t.way == 'c' ? 3 : 1;  // a cubic key holds its in-slope, value and out-slope
  auto value = [&](size_t k, int part) { return &t.values[(k * per + part) * n]; };
  const int mid = t.way == 'c' ? 1 : 0;
  if (keys == 0) return;
  if (keys == 1 || time <= t.times.front()) return std::copy(value(0, mid), value(0, mid) + n, out), void();
  if (time >= t.times.back()) return std::copy(value(keys - 1, mid), value(keys - 1, mid) + n, out), void();
  const size_t k = static_cast<size_t>(std::upper_bound(t.times.begin(), t.times.end(), time) - t.times.begin()) - 1;
  const float t0 = t.times[k], t1 = t.times[k + 1], span = t1 - t0;
  const float u = span > 0 ? (time - t0) / span : 0;
  if (t.way == 's') return std::copy(value(k, 0), value(k, 0) + n, out), void();
  if (t.way == 'c') {
    const float u2 = u * u, u3 = u2 * u;
    const float h00 = 2 * u3 - 3 * u2 + 1, h10 = u3 - 2 * u2 + u, h01 = -2 * u3 + 3 * u2, h11 = u3 - u2;
    const float *v0 = value(k, 1), *b0 = value(k, 2), *a1 = value(k + 1, 0), *v1 = value(k + 1, 1);
    for (int c = 0; c < n; ++c) out[c] = h00 * v0[c] + h10 * span * b0[c] + h01 * v1[c] + h11 * span * a1[c];
  } else if (n == 4) {
    const float *a = value(k, 0), *b = value(k + 1, 0);
    const Quat q = slerp(Quat(a[0], a[1], a[2], a[3]).normalized(), Quat(b[0], b[1], b[2], b[3]).normalized(), u);
    out[0] = q.x, out[1] = q.y, out[2] = q.z, out[3] = q.w;
    return;
  } else {
    const float *a = value(k, 0), *b = value(k + 1, 0);
    for (int c = 0; c < n; ++c) out[c] = a[c] + (b[c] - a[c]) * u;
  }
  if (n == 4) {
    const Quat q = Quat(out[0], out[1], out[2], out[3]).normalized();
    out[0] = q.x, out[1] = q.y, out[2] = q.z, out[3] = q.w;
  }
}

}  // namespace

Transform transformOf(const Mat4& m) {
  Transform t;
  t.position = {m.m[3][0], m.m[3][1], m.m[3][2]};
  Vec3 x{m.m[0][0], m.m[0][1], m.m[0][2]}, y{m.m[1][0], m.m[1][1], m.m[1][2]}, z{m.m[2][0], m.m[2][1], m.m[2][2]};
  Vec3 s{length(x), length(y), length(z)};
  if (dot(cross(x, y), z) < 0) s.x = -s.x;  // mirrored
  auto one = [](float v) { return std::fabs(v - 1) < 1e-4f ? 1.0f : v; };
  t.scale = {one(s.x), one(s.y), one(s.z)};
  if (std::fabs(s.x) < 1e-12f || std::fabs(s.y) < 1e-12f || std::fabs(s.z) < 1e-12f) return t;
  t.rotation = quatFromAxes(x / s.x, y / s.y, z / s.z);
  return t;
}

Skeleton skeletonOf(const GltfModel& m) {
  Skeleton s;
  std::map<std::string, int> used;
  for (size_t i = 0; i < m.bones.size(); ++i) {
    const GltfBone& g = m.bones[i];
    Bone b;
    b.name = g.name;
    if (used[g.name]++ > 0) b.name += " " + std::to_string(i);
    b.parent = g.parent;
    const Mat4 above = g.parent >= 0 ? m.bones[static_cast<size_t>(g.parent)].rest : Mat4();
    b.rest = transformOf(above.inverse() * g.rest);
    b.ring = 1, b.free = true;
    s.bones.push_back(std::move(b));
  }
  // how long each is: the way to its first child (one with none: half its parent's)
  for (size_t i = 0; i < s.bones.size(); ++i)
    for (size_t c = i + 1; c < s.bones.size(); ++c)
      if (s.bones[c].parent == static_cast<int>(i)) {
        s.bones[i].length = length(s.bones[c].rest.position * s.bones[i].rest.scale);
        break;
      }
  for (Bone& b : s.bones)
    if (b.length <= 0 && b.parent >= 0) b.length = s.bones[static_cast<size_t>(b.parent)].length * 0.5f;
  return s;
}

Clip clipOf(const GltfModel& m, const GltfAnimation& a, double rate) {
  Clip clip;
  clip.name = a.name;
  // the recording's own rate: the shortest time between two of its keys (so no key is lost), at most 60 a second
  if (rate <= 0) {
    double step = 0;
    for (const GltfTrack& t : a.tracks)
      for (size_t k = 1; k < t.times.size(); ++k) {
        const double each = t.times[k] - t.times[k - 1];
        if (each > 1e-4 && (step == 0 || each < step)) step = each;
      }
    rate = step > 0 ? std::clamp(std::round(1 / step), 1.0, 60.0) : 30;
  }
  clip.rate = rate;
  clip.length = a.length;
  const size_t frames = a.length > 0 ? static_cast<size_t>(std::max(1.0, std::round(a.length * rate))) + 1 : 1;
  auto moment = [&](size_t f) { return f + 1 == frames ? static_cast<double>(a.length) : static_cast<double>(f) / rate; };
  std::vector<std::array<const GltfTrack*, 3>> tracks(m.bones.size(), {nullptr, nullptr, nullptr});
  for (const GltfTrack& t : a.tracks)
    if (t.bone >= 0 && t.bone < static_cast<int>(m.bones.size())) tracks[static_cast<size_t>(t.bone)][t.path == 't' ? 0 : t.path == 'r' ? 1 : 2] = &t;
  const Skeleton s = skeletonOf(m);
  std::vector<Quat> turns(frames);
  std::vector<Vec3> moves(frames);
  for (size_t b = 0; b < m.bones.size(); ++b) {
    const GltfBone& g = m.bones[b];
    const Transform rest = s.bones[b].rest, still = transformOf(g.still);
    const bool plain = nearlyIdentity(g.pre);
    float turned = 0, moved = 0;  // how far from rest it ever is
    for (size_t f = 0; f < frames; ++f) {
      const float time = static_cast<float>(moment(f));
      Vec3 at = still.position, size = still.scale;
      Quat turn = still.rotation;
      float v[4];
      if (tracks[b][0]) sampleTrack(*tracks[b][0], time, v), at = Vec3(v[0], v[1], v[2]);
      if (tracks[b][1]) sampleTrack(*tracks[b][1], time, v), turn = Quat(v[0], v[1], v[2], v[3]);
      if (tracks[b][2]) sampleTrack(*tracks[b][2], time, v), size = Vec3(v[0], v[1], v[2]);
      const Transform local = plain ? Transform{at, turn, size} : transformOf(g.pre * Mat4::trs(at, turn, size));
      Quat q = (rest.rotation.conjugate() * local.rotation).normalized();
      if (f > 0 && dot(q, turns[f - 1]) < 0) q = Quat(-q.x, -q.y, -q.z, -q.w);  // the same turn, kept on one side
      turns[f] = q, moves[f] = local.position - rest.position;
      turned = std::max(turned, 2 * std::acos(std::min(1.0f, std::fabs(q.w))));
      moved = std::max(moved, length(moves[f]));
    }
    auto keyed = [&](const std::string& name, int size, auto value) {
      Channel& c = clip.channel(name, size);
      c.keys.reserve(frames);
      for (size_t f = 0; f < frames; ++f) {
        Key k;
        k.time = moment(f);
        value(f, k.v);
        k.way = Way::kLine;  // straight between recorded frames, as recorded
        c.keys.push_back(k);
      }
    };
    if (turned > 3e-4f)
      keyed(s.bones[b].name, 4, [&](size_t f, float* v) { v[0] = turns[f].x, v[1] = turns[f].y, v[2] = turns[f].z, v[3] = turns[f].w; });
    if (moved > 5e-5f) keyed(s.bones[b].name + "_at", 3, [&](size_t f, float* v) { v[0] = moves[f].x, v[1] = moves[f].y, v[2] = moves[f].z; });
  }
  return clip;
}

}  // namespace loop::anim
