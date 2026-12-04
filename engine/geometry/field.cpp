#include "engine/geometry/field.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace loop {

namespace {
constexpr int kB = 8;  // a block is kB cells a side
}

Mesh meshField(const std::function<float(Vec3)>& f, const AABB& box, const FieldOptions& o) {
  Mesh out;
  if (!box.valid() || o.cell <= 0) return out;
  const float h = o.cell;
  const Vec3 lo = box.lo - Vec3(h * 2);
  const Vec3 ext = box.hi + Vec3(h * 2) - lo;
  // the grid: cells nx * ny * nz, in blocks of kB
  const int bx = std::max(1, static_cast<int>(std::ceil(ext.x / (h * kB)))), by = std::max(1, static_cast<int>(std::ceil(ext.y / (h * kB)))),
            bz = std::max(1, static_cast<int>(std::ceil(ext.z / (h * kB))));
  const int nx = bx * kB, ny = by * kB, nz = bz * kB;
  auto corner = [&](int i, int j, int k) { return lo + Vec3(static_cast<float>(i) * h, static_cast<float>(j) * h, static_cast<float>(k) * h); };

  // ---- which blocks the surface may pass through: its middle no farther from it than its corners are
  const float blockReach = std::sqrt(3.0f) * 0.5f * h * kB;
  std::vector<int> slot(static_cast<size_t>(bx) * by * bz, -1);
  std::vector<int> active;  // block numbers
  for (int k = 0; k < bz; ++k)
    for (int j = 0; j < by; ++j)
      for (int i = 0; i < bx; ++i) {
        Vec3 mid = corner(i * kB, j * kB, k * kB) + Vec3(h * kB * 0.5f);
        if (std::fabs(f(mid)) <= (blockReach + h * 2) * o.steepest) {
          int b = (k * by + j) * bx + i;
          slot[static_cast<size_t>(b)] = static_cast<int>(active.size());
          active.push_back(b);
        }
      }
  if (active.empty()) return out;

  // ---- the field at every corner of every active block (a block's far faces are its neighbour's near ones:
  // counted twice, kept simple). Each eighth of a block the surface can't reach takes its middle's value at its
  // corners: the right side of the surface, which is all a cell away from it needs.
  constexpr int kC = kB + 1, kH = kB / 2;
  const float halfReach = (std::sqrt(3.0f) * 0.5f * h * kH + h) * o.steepest;
  std::vector<float> value(active.size() * kC * kC * kC);
  std::vector<uint8_t> done(kC * kC * kC);
  for (size_t a = 0; a < active.size(); ++a) {
    const int b = active[a], i0 = (b % bx) * kB, j0 = ((b / bx) % by) * kB, k0 = (b / (bx * by)) * kB;
    float* v = &value[a * kC * kC * kC];
    std::fill(done.begin(), done.end(), 0);
    float middle[8];
    for (int pass = 0; pass < 2; ++pass)
      for (int e = 0; e < 8; ++e) {
        const int si = (e & 1) * kH, sj = ((e >> 1) & 1) * kH, sk = (e >> 2) * kH;
        if (pass == 0) middle[e] = f(corner(i0 + si, j0 + sj, k0 + sk) + Vec3(h * kH * 0.5f));
        const bool near = std::fabs(middle[e]) <= halfReach;
        if (near != (pass == 0)) continue;  // the near eighths first, exactly; then the far ones fill what's left
        for (int k = sk; k <= sk + kH; ++k)
          for (int j = sj; j <= sj + kH; ++j)
            for (int i = si; i <= si + kH; ++i) {
              const int c = (k * kC + j) * kC + i;
              if (done[static_cast<size_t>(c)]) continue;
              v[c] = near ? f(corner(i0 + i, j0 + j, k0 + k)) : middle[e];
              done[static_cast<size_t>(c)] = 1;
            }
      }
  }
  // the field at a corner of the whole grid (NaN where its block wasn't visited: no surface there)
  auto at = [&](int i, int j, int k, float& v) {
    if (i < 0 || j < 0 || k < 0 || i > nx || j > ny || k > nz) return false;
    int ib = std::min(i / kB, bx - 1), jb = std::min(j / kB, by - 1), kb = std::min(k / kB, bz - 1);
    int s = slot[static_cast<size_t>((kb * by + jb) * bx + ib)];
    if (s < 0) return false;
    v = value[static_cast<size_t>(s) * kC * kC * kC + static_cast<size_t>(((k - kb * kB) * kC + (j - jb * kB)) * kC + (i - ib * kB))];
    return true;
  };

  // ---- a point in every cell the surface crosses
  std::vector<int> point(active.size() * kB * kB * kB, -1);
  auto pointOf = [&](int i, int j, int k) -> int {
    if (i < 0 || j < 0 || k < 0 || i >= nx || j >= ny || k >= nz) return -1;
    int s = slot[static_cast<size_t>(((k / kB) * by + j / kB) * bx + i / kB)];
    if (s < 0) return -1;
    return point[static_cast<size_t>(s) * kB * kB * kB + static_cast<size_t>(((k % kB) * kB + j % kB) * kB + i % kB)];
  };
  static const int kEdges[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
  auto slope = [&](Vec3 p) {
    const float e = h * 0.5f;
    Vec3 g(f(p + Vec3(e, 0, 0)) - f(p - Vec3(e, 0, 0)), f(p + Vec3(0, e, 0)) - f(p - Vec3(0, e, 0)), f(p + Vec3(0, 0, e)) - f(p - Vec3(0, 0, e)));
    return g / (2 * e);
  };
  for (size_t a = 0; a < active.size(); ++a) {
    const int b = active[a], i0 = (b % bx) * kB, j0 = ((b / bx) % by) * kB, k0 = (b / (bx * by)) * kB;
    const float* v = &value[a * kC * kC * kC];
    for (int k = 0; k < kB; ++k)
      for (int j = 0; j < kB; ++j)
        for (int i = 0; i < kB; ++i) {
          float c[8];
          int inside = 0;
          for (int n = 0; n < 8; ++n) {
            c[n] = v[((k + (n >> 2)) * kC + (j + ((n >> 1) & 1))) * kC + (i + (n & 1))];
            inside += c[n] < 0;
          }
          if (inside == 0 || inside == 8) continue;
          Vec3 sum(0);
          int crossings = 0;
          for (const auto& e : kEdges) {
            float va = c[e[0]], vb = c[e[1]];
            if ((va < 0) == (vb < 0)) continue;
            float t = va / (va - vb);
            Vec3 pa(static_cast<float>(e[0] & 1), static_cast<float>((e[0] >> 1) & 1), static_cast<float>(e[0] >> 2));
            Vec3 pb(static_cast<float>(e[1] & 1), static_cast<float>((e[1] >> 1) & 1), static_cast<float>(e[1] >> 2));
            sum += pa + (pb - pa) * t;
            ++crossings;
          }
          Vec3 p = corner(i0 + i, j0 + j, k0 + k) + (sum / static_cast<float>(crossings)) * h;
          Vec3 g = slope(p);
          for (int s = 0; s < o.settle; ++s) {
            float g2 = lengthSq(g);
            if (g2 < 1e-12f) break;
            Vec3 q = p - g * (f(p) / g2);
            // stays in its cell (a thin wall's two sides keep their own points)
            Vec3 c0 = corner(i0 + i, j0 + j, k0 + k);
            q = vmax(c0, vmin(c0 + Vec3(h), q));
            p = q;
            g = slope(p);
          }
          point[a * kB * kB * kB + static_cast<size_t>((k * kB + j) * kB + i)] = static_cast<int>(out.positions.size());
          out.positions.push_back(p);
          out.normals.push_back(lengthSq(g) > 1e-12f ? normalize(g) : Vec3(0, 1, 0));
        }
  }

  // ---- a quad across every edge the surface crosses, from the four cells round it, facing outward
  auto quad = [&](int p0, int p1, int p2, int p3, bool flip) {
    if (p0 < 0 || p1 < 0 || p2 < 0 || p3 < 0) return;
    uint32_t q[4] = {static_cast<uint32_t>(p0), static_cast<uint32_t>(p1), static_cast<uint32_t>(p2), static_cast<uint32_t>(p3)};
    if (flip) std::swap(q[1], q[3]);
    // split along the shorter diagonal
    if (lengthSq(out.positions[q[0]] - out.positions[q[2]]) <= lengthSq(out.positions[q[1]] - out.positions[q[3]]))
      out.addTriangle(q[0], q[1], q[2]), out.addTriangle(q[0], q[2], q[3]);
    else
      out.addTriangle(q[0], q[1], q[3]), out.addTriangle(q[1], q[2], q[3]);
  };
  for (size_t a = 0; a < active.size(); ++a) {
    const int b = active[a], i0 = (b % bx) * kB, j0 = ((b / bx) % by) * kB, k0 = (b / (bx * by)) * kB;
    for (int k = 0; k < kB; ++k)
      for (int j = 0; j < kB; ++j)
        for (int i = 0; i < kB; ++i) {
          const int I = i0 + i, J = j0 + j, K = k0 + k;
          float v0;
          if (!at(I, J, K, v0)) continue;
          float v1;
          // the edge along x from this corner: the cells round it are (I, J-1..J, K-1..K)
          if (J > 0 && K > 0 && at(I + 1, J, K, v1) && (v0 < 0) != (v1 < 0))
            quad(pointOf(I, J - 1, K - 1), pointOf(I, J, K - 1), pointOf(I, J, K), pointOf(I, J - 1, K), v0 >= 0);
          if (I > 0 && K > 0 && at(I, J + 1, K, v1) && (v0 < 0) != (v1 < 0))
            quad(pointOf(I - 1, J, K - 1), pointOf(I - 1, J, K), pointOf(I, J, K), pointOf(I, J, K - 1), v0 >= 0);
          if (I > 0 && J > 0 && at(I, J, K + 1, v1) && (v0 < 0) != (v1 < 0))
            quad(pointOf(I - 1, J - 1, K), pointOf(I, J - 1, K), pointOf(I, J, K), pointOf(I - 1, J, K), v0 >= 0);
        }
  }
  return out;
}

}  // namespace loop
