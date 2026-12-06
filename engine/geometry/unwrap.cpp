#include "engine/geometry/unwrap.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <queue>
#include <set>

namespace loop {
namespace {

using Edge = std::pair<uint32_t, uint32_t>;
Edge key(uint32_t a, uint32_t b) { return {std::min(a, b), std::max(a, b)}; }

struct P2 {
  double x = 0, y = 0;
};

// ---------------------------------------------------------------- solving
// A symmetric matrix held as a Laplacian: each edge's weight, and the sum on the diagonal.
struct Laplacian {
  std::vector<std::vector<std::pair<int, double>>> next;
  std::vector<double> diag;
  explicit Laplacian(size_t n) : next(n), diag(n, 0) {}
  void edge(int i, int j, double w) {
    diag[static_cast<size_t>(i)] += w, diag[static_cast<size_t>(j)] += w;
    next[static_cast<size_t>(i)].push_back({j, w}), next[static_cast<size_t>(j)].push_back({i, w});
  }
  // each neighbour once (an edge is added by every triangle that has it)
  void merge() {
    for (auto& row : next) {
      std::sort(row.begin(), row.end());
      size_t k = 0;
      for (size_t i = 0; i < row.size(); ++i)
        if (k > 0 && row[k - 1].first == row[i].first) row[k - 1].second += row[i].second;
        else row[k++] = row[i];
      row.resize(k);
    }
  }
  double row(size_t i, const std::vector<double>& x, size_t at = 0) const {
    double s = diag[i] * x[at + i];
    for (const auto& [j, w] : next[i]) s -= w * x[at + static_cast<size_t>(j)];
    return s;
  }
};

using Apply = std::function<void(const std::vector<double>&, std::vector<double>&)>;

// Conjugate gradients with the diagonal as the guide: A x = b over the entries not `fixed` (those keep their
// values). Stops when what is left is `tol` of what it started at.
void solve(const Apply& A, const std::vector<double>& diag, const std::vector<char>& fixed, const std::vector<double>& b,
           std::vector<double>& x, int most, double tol) {
  const size_t n = x.size();
  std::vector<double> r(n), z(n), p(n), q(n);
  A(x, q);
  for (size_t i = 0; i < n; ++i) r[i] = fixed[i] ? 0 : b[i] - q[i];
  auto dotv = [&](const std::vector<double>& a, const std::vector<double>& c) {
    double s = 0;
    for (size_t i = 0; i < n; ++i) s += a[i] * c[i];
    return s;
  };
  for (size_t i = 0; i < n; ++i) z[i] = diag[i] > 0 ? r[i] / diag[i] : r[i];
  p = z;
  double rz = dotv(r, z);
  const double start = dotv(r, r);
  if (start <= 0) return;
  for (int it = 0; it < most; ++it) {
    A(p, q);
    for (size_t i = 0; i < n; ++i)
      if (fixed[i]) q[i] = 0;
    const double pq = dotv(p, q);
    if (!(pq > 0)) break;
    const double alpha = rz / pq;
    for (size_t i = 0; i < n; ++i) x[i] += alpha * p[i], r[i] -= alpha * q[i];
    if (dotv(r, r) < tol * tol * start) break;
    for (size_t i = 0; i < n; ++i) z[i] = diag[i] > 0 ? r[i] / diag[i] : r[i];
    const double rz2 = dotv(r, z);
    const double beta = rz2 / rz;
    rz = rz2;
    for (size_t i = 0; i < n; ++i) p[i] = fixed[i] ? 0 : z[i] + beta * p[i];
  }
}

// ---------------------------------------------------------------- laying one opened island flat
struct Tri {
  int v[3];
};

// The cotangent of the angle at corner a of the triangle (a, b, c), kept clear of the degenerate. Negative for an
// obtuse corner, and kept so: the weights are then exactly each triangle's own stretch energy (a sum over
// triangles of its area times how far its map is from a turn), which never goes below zero, so the systems stay
// solvable; dropping them lets thin triangles fold.
double cotAt(Vec3 a, Vec3 b, Vec3 c) {
  const Vec3 u = b - a, w = c - a;
  const double s = length(cross(u, w)), d = dot(u, w);
  const double scale = std::max(1e-12, static_cast<double>(lengthSq(u) + lengthSq(w)));
  return std::clamp(d / std::max(s, 1e-9 * scale), -1e4, 1e4);
}

// Lays a connected piece flat: angles first (least-squares conformal: the Dirichlet energy less the area, with
// two points held), then lengths (as rigid as possible, local fits and a global solve in turn). Places in metres.
std::vector<P2> layFlat(const std::vector<Vec3>& at, const std::vector<std::vector<int>>& faces, const std::vector<double>& care) {
  const size_t n = at.size();
  std::vector<P2> uv(n);
  // the triangles the fit sees: a four-sided face cut both ways, each half as firm, so it is fitted as a whole
  // (a face bent inward on the sheet would fold when smoothed: one of its four triangles is then turned over,
  // which the fit pays dearly for); a face of more sides as a fan
  std::vector<Tri> tris;
  std::vector<double> weight;
  for (size_t f = 0; f < faces.size(); ++f) {
    const std::vector<int>& F = faces[f];
    const double w = f < care.size() ? care[f] : 1;
    if (F.size() == 4)
      for (int k = 0; k < 4; ++k) tris.push_back({{F[static_cast<size_t>(k)], F[static_cast<size_t>((k + 1) % 4)], F[static_cast<size_t>((k + 2) % 4)]}}), weight.push_back(0.5 * w);
    else
      for (size_t k = 1; k + 1 < F.size(); ++k) tris.push_back({{F[0], F[k], F[k + 1]}}), weight.push_back(w);
  }
  if (n < 3 || tris.empty()) return uv;
  // the cotangent weights, and each triangle's own flat shape (its true lengths)
  Laplacian L(n);
  std::vector<std::array<double, 3>> cot(tris.size());
  std::vector<std::array<P2, 3>> own(tris.size());
  for (size_t t = 0; t < tris.size(); ++t) {
    const Tri& T = tris[t];
    const Vec3 a = at[static_cast<size_t>(T.v[0])], b = at[static_cast<size_t>(T.v[1])], c = at[static_cast<size_t>(T.v[2])];
    const double w = weight[t];
    cot[t] = {w * cotAt(a, b, c), w * cotAt(b, c, a), w * cotAt(c, a, b)};
    for (int k = 0; k < 3; ++k) L.edge(T.v[(k + 1) % 3], T.v[(k + 2) % 3], cot[t][static_cast<size_t>(k)]);
    const Vec3 e1 = b - a, e2 = c - a;
    const double l1 = length(e1);
    const Vec3 d1 = l1 > 0 ? e1 * static_cast<float>(1 / l1) : Vec3(1, 0, 0);
    own[t] = {P2{0, 0}, P2{l1, 0}, P2{dot(e2, d1), length(cross(d1, e2))}};
  }
  L.merge();
  // the edges round it, each the way its triangle runs (the inside on the left)
  std::set<std::pair<int, int>> half;
  for (const Tri& T : tris)
    for (int k = 0; k < 3; ++k) half.insert({T.v[k], T.v[(k + 1) % 3]});
  std::vector<std::pair<int, int>> rim;
  for (const auto& [i, j] : half)
    if (!half.count({j, i})) rim.push_back({i, j});
  if (rim.empty()) return uv;
  // held: the two points round it farthest apart
  int p0 = rim[0].first, p1 = rim[0].second;
  {
    std::vector<int> ends;
    for (const auto& e : rim) ends.push_back(e.first);
    float far = -1;
    for (size_t i = 0; i < ends.size(); ++i)
      for (size_t j = i + 1; j < ends.size(); ++j)
        if (float d = lengthSq(at[static_cast<size_t>(ends[i])] - at[static_cast<size_t>(ends[j])]); d > far) far = d, p0 = ends[i], p1 = ends[j];
  }
  // ---- angles: the least-squares conformal map, as one symmetric system on (x, y) (L halved: cot / 2 an edge)
  {
    std::vector<double> z(2 * n, 0), b(2 * n, 0), diag(2 * n);
    std::vector<char> fixed(2 * n, 0);
    const double D = length(at[static_cast<size_t>(p0)] - at[static_cast<size_t>(p1)]);
    z[static_cast<size_t>(p1)] = D;
    for (int p : {p0, p1}) fixed[static_cast<size_t>(p)] = fixed[n + static_cast<size_t>(p)] = 1;
    for (size_t i = 0; i < n; ++i) diag[i] = diag[n + i] = 0.5 * L.diag[i];
    const Apply A = [&](const std::vector<double>& v, std::vector<double>& out) {
      out.assign(2 * n, 0);
      for (size_t i = 0; i < n; ++i) out[i] = 0.5 * L.row(i, v), out[n + i] = 0.5 * L.row(i, v, n);
      // less the area: each edge round it i -> j adds (x_i y_j - x_j y_i) / 2
      for (const auto& [i, j] : rim) {
        const size_t I = static_cast<size_t>(i), J = static_cast<size_t>(j);
        out[I] -= 0.5 * v[n + J], out[J] += 0.5 * v[n + I];
        out[n + I] += 0.5 * v[J], out[n + J] -= 0.5 * v[I];
      }
    };
    solve(A, diag, fixed, b, z, static_cast<int>(8 * n) + 200, 1e-7);
    double area = 0;
    for (const Tri& T : tris) {
      const size_t a = static_cast<size_t>(T.v[0]), c1 = static_cast<size_t>(T.v[1]), c2 = static_cast<size_t>(T.v[2]);
      area += (z[c1] - z[a]) * (z[n + c2] - z[n + a]) - (z[c2] - z[a]) * (z[n + c1] - z[n + a]);
    }
    for (size_t i = 0; i < n; ++i) uv[i] = {area < 0 ? -z[i] : z[i], z[n + i]};
  }
  // ---- lengths: as rigid as possible, from there
  {
    std::vector<double> x(n), y(n), bx(n), by(n);
    std::vector<char> fixed(n, 0);
    fixed[static_cast<size_t>(p0)] = 1;
    for (size_t i = 0; i < n; ++i) x[i] = uv[i].x, y[i] = uv[i].y;
    const Apply A = [&](const std::vector<double>& v, std::vector<double>& out) {
      out.resize(n);
      for (size_t i = 0; i < n; ++i) out[i] = L.row(i, v);
    };
    for (int round = 0; round < 12; ++round) {
      std::fill(bx.begin(), bx.end(), 0), std::fill(by.begin(), by.end(), 0);
      for (size_t t = 0; t < tris.size(); ++t) {
        const Tri& T = tris[t];
        // the turn that best fits this triangle's own shape to where its points are now
        double s00 = 0, s01 = 0, s10 = 0, s11 = 0;
        for (int k = 0; k < 3; ++k) {
          const int a = (k + 1) % 3, c = (k + 2) % 3;
          const size_t A_ = static_cast<size_t>(T.v[a]), C_ = static_cast<size_t>(T.v[c]);
          const double w = cot[t][static_cast<size_t>(k)];
          const double ux = x[A_] - x[C_], uy = y[A_] - y[C_];
          const double ox = own[t][static_cast<size_t>(a)].x - own[t][static_cast<size_t>(c)].x, oy = own[t][static_cast<size_t>(a)].y - own[t][static_cast<size_t>(c)].y;
          s00 += w * ux * ox, s01 += w * ux * oy, s10 += w * uy * ox, s11 += w * uy * oy;
        }
        const double th = std::atan2(s10 - s01, s00 + s11), cs = std::cos(th), sn = std::sin(th);
        for (int k = 0; k < 3; ++k) {
          const int a = (k + 1) % 3, c = (k + 2) % 3;
          const size_t A_ = static_cast<size_t>(T.v[a]), C_ = static_cast<size_t>(T.v[c]);
          const double w = cot[t][static_cast<size_t>(k)];
          const double ox = own[t][static_cast<size_t>(a)].x - own[t][static_cast<size_t>(c)].x, oy = own[t][static_cast<size_t>(a)].y - own[t][static_cast<size_t>(c)].y;
          const double rx = cs * ox - sn * oy, ry = sn * ox + cs * oy;
          bx[A_] += w * rx, by[A_] += w * ry, bx[C_] -= w * rx, by[C_] -= w * ry;
        }
      }
      solve(A, L.diag, fixed, bx, x, static_cast<int>(2 * n) + 100, 1e-5);
      solve(A, L.diag, fixed, by, y, static_cast<int>(2 * n) + 100, 1e-5);
    }
    for (size_t i = 0; i < n; ++i) uv[i] = {x[i], y[i]};
  }
  return uv;
}

// The stretch of a triangle laid flat: its two lengths' scales (largest first), from its own shape to the sheet.
std::pair<double, double> stretchOf(Vec3 a, Vec3 b, Vec3 c, P2 ua, P2 ub, P2 uc) {
  const Vec3 e1 = b - a, e2 = c - a;
  const double l1 = length(e1);
  if (l1 <= 0) return {1, 1};
  const Vec3 d1 = e1 * static_cast<float>(1 / l1);
  const double ox2 = dot(e2, d1), oy2 = length(cross(d1, e2));
  if (oy2 <= 0) return {1, 1};
  // J maps (l1, 0) to ub - ua and (ox2, oy2) to uc - ua
  const double jx0 = (ub.x - ua.x) / l1, jy0 = (ub.y - ua.y) / l1;
  const double jx1 = ((uc.x - ua.x) - jx0 * ox2) / oy2, jy1 = ((uc.y - ua.y) - jy0 * ox2) / oy2;
  const double E = 0.5 * (jx0 + jy1), F = 0.5 * (jx0 - jy1), G = 0.5 * (jy0 + jx1), H = 0.5 * (jy0 - jx1);
  const double Q = std::sqrt(E * E + H * H), R = std::sqrt(F * F + G * G);
  return {Q + R, std::fabs(Q - R)};
}

struct Piece {
  std::vector<Vec3> at;
  std::vector<Tri> tris;
  std::vector<std::vector<int>> faces;
  std::vector<P2> uv;
  std::vector<size_t> corners;  // the corners laid (numbered through the faces)
  std::vector<int> vertexOf;    // each of those corners' place in `uv`
  int island = 0;
  double minX = 0, minY = 0, maxX = 0, maxY = 0;
};

}  // namespace

std::string unwrap(EditMesh& m, const std::vector<int>& islandOf, const std::map<int, UnwrapIsland>& how, float gap, UnwrapReport* report) {
  const size_t nf = m.faces.size();
  if (islandOf.size() != nf) return "an island is needed for every face";
  std::vector<size_t> base(nf + 1, 0);
  for (size_t f = 0; f < nf; ++f) base[f + 1] = base[f] + m.faces[f].corners.size();
  // every edge's faces, and the corner each runs it from
  std::map<Edge, std::vector<std::pair<int, int>>> edgeFaces;
  std::map<int, std::vector<int>> facesOf;
  for (size_t f = 0; f < nf; ++f) {
    const EditMesh::Face& F = m.faces[f];
    if (!F.alive || islandOf[f] < 0) continue;
    facesOf[islandOf[f]].push_back(static_cast<int>(f));
    for (size_t k = 0; k < F.corners.size(); ++k)
      edgeFaces[key(F.corners[k].point, F.corners[(k + 1) % F.corners.size()].point)].push_back({static_cast<int>(f), static_cast<int>(k)});
  }
  auto facing = [&](int f) {  // a face's facing (Newell's way), its length the face's area doubled
    const EditMesh::Face& F = m.faces[static_cast<size_t>(f)];
    Vec3 n(0);
    for (size_t k = 0; k < F.corners.size(); ++k) {
      const Vec3 a = m.points[F.corners[k].point].pos, b = m.points[F.corners[(k + 1) % F.corners.size()].point].pos;
      n += Vec3((a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y));
    }
    return n;
  };
  // the corners that stay together: those of one point on faces of one island joined by an edge not cut
  std::vector<size_t> parent(base[nf]);
  for (size_t i = 0; i < parent.size(); ++i) parent[i] = i;
  std::function<size_t(size_t)> root = [&](size_t i) {
    while (parent[i] != i) i = parent[i] = parent[parent[i]];
    return i;
  };
  auto cornerOf = [&](int f, uint32_t p) {
    const EditMesh::Face& F = m.faces[static_cast<size_t>(f)];
    for (size_t k = 0; k < F.corners.size(); ++k)
      if (F.corners[k].point == p) return base[static_cast<size_t>(f)] + k;
    return base[static_cast<size_t>(f)];
  };

  std::vector<Piece> pieces;
  std::vector<int> local(m.points.size(), -1);
  for (const auto& [label, faces] : facesOf) {
    const auto spec = how.find(label);
    const UnwrapIsland plan = spec == how.end() ? UnwrapIsland() : spec->second;
    std::set<int> inIsland(faces.begin(), faces.end());
    // ---- the island's points, its edges (inside: two of its faces; round it: one), and what each costs a seam
    std::vector<uint32_t> pts;
    for (int f : faces)
      for (const EditMesh::Corner& c : m.faces[static_cast<size_t>(f)].corners)
        if (local[c.point] < 0) local[c.point] = static_cast<int>(pts.size()), pts.push_back(c.point);
    std::vector<std::vector<std::pair<int, double>>> next(pts.size());
    std::set<Edge> inside, rim;
    const Vec3 hide = lengthSq(plan.hide) > 0 ? normalize(plan.hide) : Vec3(0);
    for (int f : faces) {
      const EditMesh::Face& F = m.faces[static_cast<size_t>(f)];
      for (size_t k = 0; k < F.corners.size(); ++k) {
        const uint32_t a = F.corners[k].point, b = F.corners[(k + 1) % F.corners.size()].point;
        const Edge e = key(a, b);
        if (inside.count(e) || rim.count(e)) continue;
        Vec3 n(0);
        int here = 0;
        for (const auto& [g, kk] : edgeFaces[e])
          if (inIsland.count(g)) ++here, n += normalize(facing(g));
        (here >= 2 ? inside : rim).insert(e);
        const double len = length(m.points[a].pos - m.points[b].pos);
        const double seen = lengthSq(hide) > 0 && lengthSq(n) > 0 ? 0.5 * (1 - dot(normalize(n), hide)) : 0;
        const double cost = len * (1 + 8 * seen);
        next[static_cast<size_t>(local[a])].push_back({local[b], cost});
        next[static_cast<size_t>(local[b])].push_back({local[a], cost});
      }
    }
    // ---- its openings: the rim's points joined into loops, each with its length
    std::vector<int> group(pts.size());
    for (size_t i = 0; i < group.size(); ++i) group[i] = static_cast<int>(i);
    std::function<int(int)> top = [&](int i) {
      while (group[static_cast<size_t>(i)] != i) i = group[static_cast<size_t>(i)] = group[static_cast<size_t>(group[static_cast<size_t>(i)])];
      return i;
    };
    for (const Edge& e : rim) group[static_cast<size_t>(top(local[e.first]))] = top(local[e.second]);
    std::map<int, double> openingLength;
    for (const Edge& e : rim) openingLength[top(local[e.first])] += length(m.points[e.first].pos - m.points[e.second].pos);
    if (openingLength.empty()) return "island " + std::to_string(label) + " has no opening to lay it flat from";
    int largest = openingLength.begin()->first;
    for (const auto& [g, len] : openingLength)
      if (len > openingLength[largest]) largest = g;
    std::vector<char> rimPoint(pts.size(), 0);
    for (const Edge& e : rim) rimPoint[static_cast<size_t>(local[e.first])] = rimPoint[static_cast<size_t>(local[e.second])] = 1;
    // ---- the seams
    std::set<Edge> cut;
    std::vector<char> reached(pts.size(), 0);
    for (size_t i = 0; i < pts.size(); ++i) reached[i] = rimPoint[i] && top(static_cast<int>(i)) == largest;
    for (const auto& [a, b] : plan.cuts) {
      if (a >= local.size() || b >= local.size() || local[a] < 0 || local[b] < 0 || !inside.count(key(a, b))) continue;
      cut.insert(key(a, b));
      reached[static_cast<size_t>(local[a])] = reached[static_cast<size_t>(local[b])] = 1;
    }
    // the cheapest way from what is reached to a point `wanted` says, its edges cut, all of it reached after
    auto seam = [&](const std::function<bool(int)>& wanted) {
      std::vector<double> dist(pts.size(), 1e30);
      std::vector<int> from(pts.size(), -1);
      std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<>> todo;
      for (size_t i = 0; i < pts.size(); ++i)
        if (reached[i]) dist[i] = 0, todo.push({0, static_cast<int>(i)});
      int end = -1;
      while (!todo.empty()) {
        const auto [d, i] = todo.top();
        todo.pop();
        if (d > dist[static_cast<size_t>(i)]) continue;
        if (!reached[static_cast<size_t>(i)] && wanted(i)) {
          end = i;
          break;
        }
        for (const auto& [j, c] : next[static_cast<size_t>(i)])
          if (d + c < dist[static_cast<size_t>(j)]) dist[static_cast<size_t>(j)] = d + c, from[static_cast<size_t>(j)] = i, todo.push({d + c, j});
      }
      if (end < 0) return -1;
      const int reachedFrom = end;
      for (int i = end; i >= 0 && from[static_cast<size_t>(i)] >= 0; i = from[static_cast<size_t>(i)]) {
        const Edge e = key(pts[static_cast<size_t>(i)], pts[static_cast<size_t>(from[static_cast<size_t>(i)])]);
        if (inside.count(e)) cut.insert(e);
        reached[static_cast<size_t>(i)] = 1;
      }
      return reachedFrom;
    };
    if (plan.joinOpenings)
      for (;;) {
        const int at = seam([&](int i) { return rimPoint[static_cast<size_t>(i)] != 0; });
        if (at < 0) break;
        const int g = top(at);
        for (size_t i = 0; i < pts.size(); ++i)
          if (rimPoint[i] && top(static_cast<int>(i)) == g) reached[i] = 1;
      }
    for (uint32_t t : plan.tips)
      if (t < local.size() && local[t] >= 0) {
        const int want = local[t];
        seam([&](int i) { return i == want; });
      }
    // ---- the corners that stay together
    for (const Edge& e : inside) {
      if (cut.count(e)) continue;
      std::vector<int> fs;
      for (const auto& [g, kk] : edgeFaces[e])
        if (inIsland.count(g)) fs.push_back(g);
      if (fs.size() != 2) continue;
      for (uint32_t p : {e.first, e.second}) {
        const size_t a = root(cornerOf(fs[0], p)), b = root(cornerOf(fs[1], p));
        if (a != b) parent[a] = b;
      }
    }
    // ---- the places to lay: one a group of corners; triangles (a four-sided face across its shorter way);
    // each connected piece laid by itself
    std::map<size_t, int> vertexOfRoot;
    std::vector<Vec3> at;
    std::vector<size_t> corners;
    std::vector<int> vertexOf;
    std::vector<Tri> tris;
    std::vector<std::vector<int>> polys;
    for (int f : faces) {
      const EditMesh::Face& F = m.faces[static_cast<size_t>(f)];
      std::vector<int> v;
      for (size_t k = 0; k < F.corners.size(); ++k) {
        const size_t c = base[static_cast<size_t>(f)] + k, r = root(c);
        auto it = vertexOfRoot.find(r);
        if (it == vertexOfRoot.end()) {
          it = vertexOfRoot.insert({r, static_cast<int>(at.size())}).first;
          at.push_back(m.points[F.corners[k].point].pos);
        }
        corners.push_back(c), vertexOf.push_back(it->second), v.push_back(it->second);
      }
      size_t first = 0;
      if (v.size() == 4 && length(at[static_cast<size_t>(v[1])] - at[static_cast<size_t>(v[3])]) < length(at[static_cast<size_t>(v[0])] - at[static_cast<size_t>(v[2])])) first = 1;
      for (size_t k = 1; k + 1 < v.size(); ++k) tris.push_back({{v[first], v[(first + k) % v.size()], v[(first + k + 1) % v.size()]}});
      polys.push_back(v);
    }
    for (uint32_t p : pts) local[p] = -1;
    // split into connected pieces
    std::vector<int> pieceOf(at.size(), -1);
    {
      std::vector<std::vector<int>> trisAt(at.size());
      for (size_t t = 0; t < tris.size(); ++t)
        for (int k = 0; k < 3; ++k) trisAt[static_cast<size_t>(tris[t].v[k])].push_back(static_cast<int>(t));
      int count = 0;
      for (size_t s = 0; s < at.size(); ++s) {
        if (pieceOf[s] >= 0) continue;
        std::vector<int> stack{static_cast<int>(s)};
        pieceOf[s] = count;
        while (!stack.empty()) {
          const int i = stack.back();
          stack.pop_back();
          for (int t : trisAt[static_cast<size_t>(i)])
            for (int k = 0; k < 3; ++k)
              if (int j = tris[static_cast<size_t>(t)].v[k]; pieceOf[static_cast<size_t>(j)] < 0) pieceOf[static_cast<size_t>(j)] = count, stack.push_back(j);
        }
        ++count;
      }
      for (int c = 0; c < count; ++c) {
        Piece pc;
        pc.island = label;
        std::vector<int> mine(at.size(), -1);
        for (size_t i = 0; i < at.size(); ++i)
          if (pieceOf[i] == c) mine[i] = static_cast<int>(pc.at.size()), pc.at.push_back(at[i]);
        for (const Tri& t : tris)
          if (pieceOf[static_cast<size_t>(t.v[0])] == c) pc.tris.push_back({{mine[static_cast<size_t>(t.v[0])], mine[static_cast<size_t>(t.v[1])], mine[static_cast<size_t>(t.v[2])]}});
        for (const std::vector<int>& F : polys)
          if (pieceOf[static_cast<size_t>(F[0])] == c) {
            std::vector<int> g;
            for (int v : F) g.push_back(mine[static_cast<size_t>(v)]);
            pc.faces.push_back(g);
          }
        for (size_t k = 0; k < corners.size(); ++k)
          if (pieceOf[static_cast<size_t>(vertexOf[k])] == c) pc.corners.push_back(corners[k]), pc.vertexOf.push_back(mine[static_cast<size_t>(vertexOf[k])]);
        std::vector<double> care;
        const Vec3 show = lengthSq(plan.show) > 0 ? normalize(plan.show) : Vec3(0);
        for (const std::vector<int>& F : pc.faces) {
          Vec3 n(0);
          for (size_t k = 0; k < F.size(); ++k) {
            const Vec3 a = pc.at[static_cast<size_t>(F[k])], b = pc.at[static_cast<size_t>(F[(k + 1) % F.size()])];
            n += Vec3((a.y - b.y) * (a.z + b.z), (a.z - b.z) * (a.x + b.x), (a.x - b.x) * (a.y + b.y));
          }
          const double seen = lengthSq(n) > 0 ? std::clamp(static_cast<double>(dot(normalize(n), show)), 0.0, 1.0) : 0;
          care.push_back(1 + (std::max(1.0f, plan.care) - 1) * seen);
        }
        pc.uv = layFlat(pc.at, pc.faces, care);
        pieces.push_back(std::move(pc));
      }
    }
  }

  // ---- each piece turned so its long way runs up the sheet, the way up the body where it can tell, then the
  // pieces laid in rows, tallest first
  double area = 0;
  for (Piece& pc : pieces) {
    double mx = 0, my = 0;
    for (const P2& p : pc.uv) mx += p.x, my += p.y;
    mx /= static_cast<double>(pc.uv.size()), my /= static_cast<double>(pc.uv.size());
    double xx = 0, xy = 0, yy = 0, up = 0, myAt = 0;
    for (const Vec3& p : pc.at) myAt += p.y;
    myAt /= static_cast<double>(pc.at.size());
    for (const P2& p : pc.uv) xx += (p.x - mx) * (p.x - mx), xy += (p.x - mx) * (p.y - my), yy += (p.y - my) * (p.y - my);
    // the long way's angle, turned to point up
    const double along = 0.5 * std::atan2(2 * xy, xx - yy), turn = kPi * 0.5 - along;
    const double cs = std::cos(turn), sn = std::sin(turn);
    for (P2& p : pc.uv) {
      const double x = p.x - mx, y = p.y - my;
      p = {cs * x - sn * y, sn * x + cs * y};
    }
    for (size_t i = 0; i < pc.uv.size(); ++i) up += pc.uv[i].y * (pc.at[i].y - myAt);
    if (up < 0)
      for (P2& p : pc.uv) p = {-p.x, -p.y};
    pc.minX = pc.minY = 1e30, pc.maxX = pc.maxY = -1e30;
    for (const P2& p : pc.uv) pc.minX = std::min(pc.minX, p.x), pc.minY = std::min(pc.minY, p.y), pc.maxX = std::max(pc.maxX, p.x), pc.maxY = std::max(pc.maxY, p.y);
    area += (pc.maxX - pc.minX + gap) * (pc.maxY - pc.minY + gap);
  }
  std::vector<size_t> order(pieces.size());
  for (size_t i = 0; i < order.size(); ++i) order[i] = i;
  std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return pieces[a].maxY - pieces[a].minY > pieces[b].maxY - pieces[b].minY; });
  double width = std::sqrt(area);
  for (const Piece& pc : pieces) width = std::max(width, pc.maxX - pc.minX);
  double x = 0, y = 0, rowHeight = 0;
  for (size_t i : order) {
    Piece& pc = pieces[i];
    const double w = pc.maxX - pc.minX, h = pc.maxY - pc.minY;
    if (x > 0 && x + w > width) x = 0, y += rowHeight + gap, rowHeight = 0;
    for (P2& p : pc.uv) p = {p.x - pc.minX + x, p.y - pc.minY + y};
    x += w + gap, rowHeight = std::max(rowHeight, h);
  }

  // ---- onto the corners, and how it came out
  UnwrapReport r;
  double total = 0, laid = 0, even = 0;
  for (const Piece& pc : pieces) {
    ++r.islands;
    for (size_t k = 0; k < pc.corners.size(); ++k) {
      size_t c = pc.corners[k];
      const size_t f = static_cast<size_t>(std::upper_bound(base.begin(), base.end(), c) - base.begin()) - 1;
      const P2 p = pc.uv[static_cast<size_t>(pc.vertexOf[k])];
      m.faces[f].corners[c - base[f]].uv = Vec2(static_cast<float>(p.x), static_cast<float>(p.y));
    }
    for (const Tri& t : pc.tris) {
      const Vec3 a = pc.at[static_cast<size_t>(t.v[0])], b = pc.at[static_cast<size_t>(t.v[1])], c = pc.at[static_cast<size_t>(t.v[2])];
      const P2 ua = pc.uv[static_cast<size_t>(t.v[0])], ub = pc.uv[static_cast<size_t>(t.v[1])], uc = pc.uv[static_cast<size_t>(t.v[2])];
      const double a3 = 0.5 * length(cross(b - a, c - a));
      const double a2 = 0.5 * ((ub.x - ua.x) * (uc.y - ua.y) - (uc.x - ua.x) * (ub.y - ua.y));
      ++r.triangles;
      if (a2 <= 0) ++r.turned;
      total += a3, laid += a2;
      const auto [big, small] = stretchOf(a, b, c, ua, ub, uc);
      if (big <= 1.2 && small >= 1 / 1.2 && a2 > 0) even += a3;
    }
  }
  r.even = total > 0 ? static_cast<float>(even / total) : 0;
  r.scale = total > 0 ? static_cast<float>(laid / total) : 0;
  if (report) *report = r;
  return "";
}

}  // namespace loop
