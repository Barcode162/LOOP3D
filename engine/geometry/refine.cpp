#include "engine/geometry/refine.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace loop {
namespace {

using Field = std::function<float(Vec3)>;

Vec3 leftOf(Vec3 p) { return Vec3(-std::fabs(p.x), p.y, p.z); }

// The sculpt's facing at p (outward).
Vec3 facing(const Field& f, Vec3 p) {
  const float h = 2e-4f;
  const Vec3 g(f(p + Vec3(h, 0, 0)) - f(p - Vec3(h, 0, 0)), f(p + Vec3(0, h, 0)) - f(p - Vec3(0, h, 0)),
               f(p + Vec3(0, 0, h)) - f(p - Vec3(0, 0, h)));
  return lengthSq(g) > 1e-20f ? normalize(g) : Vec3(0, 1, 0);
}

// Where the sculpt's surface is from p, along its facing (in or out), within `most`; p itself when none is found.
Vec3 press(const Field& f, Vec3 p, float most) {
  Vec3 q = p;
  for (int i = 0; i < 24; ++i) {
    const float v = f(q);
    if (std::fabs(v) < 1e-6f) break;
    q = q - facing(f, q) * std::clamp(v, -0.5f * most, 0.5f * most);
    if (length(q - p) > most) return p;
  }
  return q;
}

// Both ends' pulls, half each, the strongest eight kept.
Pulls blend(const Pulls& a, const Pulls& b) {
  std::map<uint16_t, float> sum;
  for (int i = 0; i < 8; ++i) {
    if (a.pull[i] > 0) sum[a.bone[i]] += 0.5f * a.pull[i];
    if (b.pull[i] > 0) sum[b.bone[i]] += 0.5f * b.pull[i];
  }
  std::vector<std::pair<uint16_t, float>> v(sum.begin(), sum.end());
  std::stable_sort(v.begin(), v.end(), [](const auto& x, const auto& y) { return x.second > y.second; });
  Pulls out;
  float total = 0;
  for (size_t i = 0; i < v.size() && i < 8; ++i) total += v[i].second;
  for (size_t i = 0; i < v.size() && i < 8; ++i) out.bone[i] = v[i].first, out.pull[i] = v[i].second / std::max(total, 1e-9f);
  return out;
}

uint64_t edgeKey(uint32_t a, uint32_t b) { return a < b ? (uint64_t(a) << 32) | b : (uint64_t(b) << 32) | a; }

// A number that orders two edges of equal length the same way on both sides (their middles, seen from the left).
float tieOf(Vec3 a, Vec3 b) {
  const Vec3 m = leftOf((a + b) * 0.5f);
  return m.y * 7.31f + m.z * 3.17f + m.x * 1.13f;
}

}  // namespace

size_t refineOnto(Mesh& m, const Field& field, const std::function<bool(Vec3)>& where, const std::function<bool(Vec3)>& keep,
                  const RefineOptions& o) {
  const size_t before = m.triangleCount();
  const bool hasPulls = !m.pulls.empty(), hasUv = m.uvs.size() == m.positions.size(),
             hasNormals = m.normals.size() == m.positions.size();
  // the sculpt read on the left only, so both sides make the same choices to the last digit
  const Field left = [&](Vec3 p) { return field(leftOf(p)); };
  // the two sides made exact mirror images first (smoothing leaves them apart in the last digits, and a choice
  // made right at the tolerance could then go one way on the left and the other on the right)
  {
    const float cell = 1e-4f;
    auto key = [&](Vec3 p) {
      return (static_cast<int64_t>(std::floor(p.x / cell)) * 73856093) ^ (static_cast<int64_t>(std::floor(p.y / cell)) * 19349663) ^
             (static_cast<int64_t>(std::floor(p.z / cell)) * 83492791);
    };
    std::unordered_map<int64_t, std::vector<uint32_t>> lefts;
    for (uint32_t i = 0; i < m.positions.size(); ++i)
      if (m.positions[i].x < -1e-6f) lefts[key(m.positions[i])].push_back(i);
    for (uint32_t i = 0; i < m.positions.size(); ++i) {
      Vec3& p = m.positions[i];
      if (std::fabs(p.x) <= 1e-6f) {
        p.x = 0;
        continue;
      }
      if (p.x < 0) continue;
      const Vec3 q(-p.x, p.y, p.z);
      long best = -1;
      float bd = 1e-5f;
      for (int a = -1; a <= 1; ++a)
        for (int b = -1; b <= 1; ++b)
          for (int c = -1; c <= 1; ++c)
            if (auto it = lefts.find(key(q + Vec3(a * cell, b * cell, c * cell))); it != lefts.end())
              for (uint32_t j : it->second)
                if (const float dd = length(m.positions[j] - q); dd < bd) bd = dd, best = j;
      if (best >= 0) p = Vec3(-m.positions[static_cast<size_t>(best)].x, m.positions[static_cast<size_t>(best)].y, m.positions[static_cast<size_t>(best)].z);
    }
  }
  std::vector<uint8_t> pressed;  // per point: on the sculpt and in the region (so its edges may be pressed)
  for (int round = 0; round < o.rounds; ++round) {
    const size_t n = m.positions.size();
    std::vector<char> inside(n);
    for (size_t i = 0; i < n; ++i) inside[i] = !keep(m.positions[i]);
    pressed.resize(n, 2);
    for (size_t i = 0; i < n; ++i)
      if (pressed[i] == 2) pressed[i] = (where(m.positions[i]) && !keep(m.positions[i]) && std::fabs(left(m.positions[i])) <= o.onSurface) ? 1 : 0;
    // ---- which edges to split, by place: a seam's two copies of an edge are split together
    const std::vector<uint32_t> pl = m.places();
    auto keyOf = [&](uint32_t a, uint32_t b) { return edgeKey(pl[a], pl[b]); };
    std::unordered_map<uint64_t, int> mark;  // 1 split, 0 whole
    const size_t tris = m.indices.size() / 3;
    auto lengthOf = [&](uint32_t a, uint32_t b) { return length(m.positions[a] - m.positions[b]); };
    for (size_t t = 0; t < tris; ++t)
      for (int k = 0; k < 3; ++k) {
        const uint32_t a = m.indices[3 * t + k], b = m.indices[3 * t + (k + 1) % 3];
        const uint64_t key = keyOf(a, b);
        if (mark.count(key)) continue;
        int s = 0;
        if (pressed[a] == 1 && pressed[b] == 1) {
          const float len = lengthOf(a, b);
          if (len > o.shortest) {
            if (o.longest > 0 && len > o.longest) s = 1;
            else {
              const Vec3 mid = leftOf((m.positions[a] + m.positions[b]) * 0.5f);
              const float v = std::fabs(left(mid));
              if (v > o.tolerance) {
                const float moved = length(press(left, mid, 0.15f * len) - mid);
                if (moved > o.tolerance && moved < 0.15f * len) s = 1;
              }
            }
          }
        }
        mark[key] = s;
      }
    // ---- longest-edge closure: a triangle split anywhere is split on its longest edge too
    auto longestOf = [&](size_t t) {
      int best = 0;
      float bl = -1, bt = 0;
      for (int k = 0; k < 3; ++k) {
        const uint32_t a = m.indices[3 * t + k], b = m.indices[3 * t + (k + 1) % 3];
        const float l = lengthOf(a, b), tie = tieOf(m.positions[a], m.positions[b]);
        if (l > bl * (1 + 1e-6f) || (std::fabs(l - bl) <= bl * 1e-6f && tie > bt)) best = k, bl = l, bt = tie;
      }
      return best;
    };
    bool any = false;
    for (auto& kv : mark) any |= kv.second == 1;
    if (!any) break;
    // A triangle with a kept corner stays whole: split on its far edge it would become a fan of ever thinner
    // slices round the kept point, round after round. Its edges are frozen; and a triangle whose longest edge
    // is frozen cannot be split well at all, so it stays whole too, its edges frozen in turn. Each pass closes
    // the first marks afresh, so the answer never hangs on the order the triangles are visited in (and the two
    // sides stay alike); the frozen edges only grow, so it settles.
    std::unordered_set<uint64_t> frozen;
    auto freeze = [&](size_t t) {
      for (int k = 0; k < 3; ++k) frozen.insert(keyOf(m.indices[3 * t + k], m.indices[3 * t + (k + 1) % 3]));
    };
    for (size_t t = 0; t < tris; ++t)
      if (!inside[m.indices[3 * t]] || !inside[m.indices[3 * t + 1]] || !inside[m.indices[3 * t + 2]]) freeze(t);
    const std::unordered_map<uint64_t, int> first = mark;
    for (std::vector<size_t> blocked = {0};;) {
      mark = first;
      for (auto& kv : mark)
        if (frozen.count(kv.first)) kv.second = 0;
      blocked.clear();
      for (bool changed = true; changed;) {
        changed = false;
        for (size_t t = 0; t < tris; ++t) {
          int count = 0;
          for (int k = 0; k < 3; ++k) count += mark[keyOf(m.indices[3 * t + k], m.indices[3 * t + (k + 1) % 3])];
          if (count == 0) continue;
          const int L = longestOf(t);
          const uint64_t lk = keyOf(m.indices[3 * t + L], m.indices[3 * t + (L + 1) % 3]);
          if (frozen.count(lk)) continue;
          int& lm = mark[lk];
          if (!lm) lm = 1, changed = true;
        }
      }
      for (size_t t = 0; t < tris; ++t) {
        int count = 0;
        for (int k = 0; k < 3; ++k) count += mark[keyOf(m.indices[3 * t + k], m.indices[3 * t + (k + 1) % 3])];
        const int L = longestOf(t);
        if (count > 0 && frozen.count(keyOf(m.indices[3 * t + L], m.indices[3 * t + (L + 1) % 3]))) blocked.push_back(t);
      }
      if (blocked.empty()) break;
      for (size_t t : blocked) freeze(t);
    }
    // ---- the new points, one per split edge (a seam's two copies each get their own, in the same place)
    size_t splits = 0;
    for (auto& kv : mark) splits += kv.second;
    splits *= 2;  // a seam's copies each make a point
    if (o.mostTriangles && m.triangleCount() + 2 * splits > o.mostTriangles) break;
    std::unordered_map<uint64_t, uint32_t> made;
    const size_t firstNew = m.positions.size();
    std::vector<Vec3> straight;  // each new point's place on its edge, before it was pressed
    auto midOf = [&](uint32_t a, uint32_t b) -> uint32_t {
      const uint64_t key = edgeKey(a, b);
      if (auto it = made.find(key); it != made.end()) return it->second;
      const Vec3 pa = m.positions[a], pb = m.positions[b];
      Vec3 p = (pa + pb) * 0.5f, nrm = hasNormals ? normalize(m.normals[a] + m.normals[b]) : Vec3(0, 1, 0);
      if (pressed[a] == 1 && pressed[b] == 1) {
        // pressed onto the sculpt, worked out on the left and mirrored back
        const bool right = p.x > 0;
        Vec3 q = press(left, leftOf(p), 0.15f * length(pa - pb)), f = facing(left, q);
        if (right) q.x = -q.x, f.x = -f.x;
        if (p.x == 0) q.x = 0, f.x = 0, f = normalize(f);
        p = q, nrm = f;
      }
      const uint32_t i = static_cast<uint32_t>(m.positions.size());
      straight.push_back((pa + pb) * 0.5f);
      m.positions.push_back(p);
      if (hasNormals) m.normals.push_back(nrm);
      if (hasUv) m.uvs.push_back((m.uvs[a] + m.uvs[b]) * 0.5f);
      if (hasPulls) m.pulls.push_back(blend(m.pulls[a], m.pulls[b]));
      pressed.push_back(pressed[a] == 1 && pressed[b] == 1 ? 1 : 0);
      made[key] = i;
      return i;
    };
    std::vector<uint32_t> out;
    out.reserve(m.indices.size() + 6 * splits);
    for (size_t t = 0; t < tris; ++t) {
      const uint32_t v[3] = {m.indices[3 * t], m.indices[3 * t + 1], m.indices[3 * t + 2]};
      int s[3], count = 0;
      for (int k = 0; k < 3; ++k) count += s[k] = mark[keyOf(v[k], v[(k + 1) % 3])];
      if (count == 0) {
        out.insert(out.end(), {v[0], v[1], v[2]});
        continue;
      }
      if (count == 3) {
        const uint32_t a = midOf(v[0], v[1]), b = midOf(v[1], v[2]), c = midOf(v[2], v[0]);
        out.insert(out.end(), {v[0], a, c, a, v[1], b, c, b, v[2], a, b, c});
        continue;
      }
      // turn the triangle so its first edge is split (and, with two, its second too)
      int r = 0;
      if (count == 1) r = s[0] ? 0 : s[1] ? 1 : 2;
      else r = !s[2] ? 0 : !s[0] ? 1 : 2;
      const uint32_t a = v[r], b = v[(r + 1) % 3], c = v[(r + 2) % 3];
      const uint32_t mab = midOf(a, b);
      if (count == 1) {
        out.insert(out.end(), {a, mab, c, mab, b, c});
        continue;
      }
      const uint32_t mbc = midOf(b, c);
      out.insert(out.end(), {mab, b, mbc});
      // the quad a, mab, mbc, c across its shorter diagonal
      const float d1 = length(m.positions[a] - m.positions[mbc]), d2 = length(m.positions[mab] - m.positions[c]);
      const bool first = std::fabs(d1 - d2) > 1e-7f ? d1 < d2
                                                     : tieOf(m.positions[a], m.positions[mbc]) > tieOf(m.positions[mab], m.positions[c]);
      if (first) out.insert(out.end(), {a, mab, mbc, a, mbc, c});
      else out.insert(out.end(), {a, mab, c, mab, mbc, c});
    }
    m.indices.swap(out);
    // a pressed point that came to lie on another (where two creases meet: the lips' corners, the inner corner
    // of an eye) goes back onto its edge, so the skin never folds onto itself
    {
      const float near = 3.5e-4f, cell = 1e-3f;
      auto key = [&](Vec3 p) {
        return (static_cast<int64_t>(std::floor(p.x / cell)) * 73856093) ^ (static_cast<int64_t>(std::floor(p.y / cell)) * 19349663) ^
               (static_cast<int64_t>(std::floor(p.z / cell)) * 83492791);
      };
      std::unordered_map<int64_t, std::vector<uint32_t>> grid;
      for (uint32_t i = 0; i < m.positions.size(); ++i) grid[key(m.positions[i])].push_back(i);
      std::vector<Vec3> back;
      std::vector<uint32_t> which;
      for (uint32_t i = static_cast<uint32_t>(firstNew); i < m.positions.size(); ++i) {
        const Vec3 p = m.positions[i];
        bool crowded = false;
        for (int a = -1; a <= 1 && !crowded; ++a)
          for (int b = -1; b <= 1 && !crowded; ++b)
            for (int c = -1; c <= 1 && !crowded; ++c)
              if (auto it = grid.find(key(p + Vec3(a * cell, b * cell, c * cell))); it != grid.end())
                for (uint32_t j : it->second) {
                  const float d = length(m.positions[j] - p);
                  if (j != i && d > 1e-7f && d < near) crowded = true;
                }
        if (crowded) which.push_back(i), back.push_back(straight[i - firstNew]);
      }
      for (size_t k = 0; k < which.size(); ++k) m.positions[which[k]] = back[k];
    }
  }
  // facing worked out again from the finer surface, a seam's two copies shading as one
  if (hasNormals && m.triangleCount() != before) m.computeNormals(m.places());
  return m.triangleCount() - before;
}

}  // namespace loop
