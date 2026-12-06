#include "engine/anim/cage.h"

#include "engine/anim/face.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <tuple>
#include <utility>

#include "engine/anim/skeleton.h"
#include "engine/geometry/unwrap.h"

namespace loop::anim {

namespace {
constexpr float kDeg = kPi / 180;
constexpr float kTurn = 2 * kPi;
// The islands the skin is unwrapped in (geometry/unwrap.h), as a modeller cuts a character: the trunk opened down
// the back; the neck, opened down the back; the head, from under the jaw and the nape up, opened from the crown
// down the back of the head; the mouth's lining, its roof and its floor; and each leg with its foot, arm, and
// hand, the back of the hand apart from the palm. The middle's, and the left side's; the right's are 10 more.
enum Part : int { kTrunk = 0, kHead = 1, kMouth = 2, kNeck = 3, kLeg = 4, kArm = 5, kHand = 6, kHandBack = 7 };
constexpr int kRightSide = 10;
}  // namespace

// ---------------------------------------------------------------- onto the sculpt
Vec3 castOut(const FieldFn& f, Vec3 o, Vec3 d, float most, float xMost) {
  d = normalize(d);
  if (d.x > 1e-6f) most = std::min(most, std::max(0.0f, (xMost - o.x) / d.x));
  float t = 0, v = f(o);
  for (int i = 0; i < 800 && v >= 0 && t < most; ++i) t += std::max(v, 5e-4f), v = f(o + d * t);
  if (v >= 0) return o + d * std::min(t, most);
  float last = t;
  for (int i = 0; i < 800 && t < most; ++i) {
    last = t;
    t = std::min(most, t + std::max(-v, 4e-4f));
    v = f(o + d * t);
    if (v >= 0) {
      float lo = last, hi = t;
      for (int k = 0; k < 24; ++k) {
        const float m = 0.5f * (lo + hi);
        (f(o + d * m) < 0 ? lo : hi) = m;
      }
      return o + d * hi;
    }
  }
  return o + d * t;
}

namespace {
Vec3 slope(const FieldFn& f, Vec3 p) {
  const float h = 4e-4f;
  const Vec3 g(f(p + Vec3(h, 0, 0)) - f(p - Vec3(h, 0, 0)), f(p + Vec3(0, h, 0)) - f(p - Vec3(0, h, 0)),
               f(p + Vec3(0, 0, h)) - f(p - Vec3(0, 0, h)));
  return lengthSq(g) > 1e-20f ? normalize(g) : Vec3(0, 1, 0);
}
}  // namespace

Vec3 pressOnto(const FieldFn& f, Vec3 p, Vec3 n, float most) {
  float v = f(p);
  if (std::fabs(v) < 2e-5f) return p;
  const bool inside = v < 0;
  const Vec3 d = inside ? n : -n;
  float t = 0;
  for (int i = 0; i < 160; ++i) {
    const float step = std::max(std::fabs(v), 2.5e-4f);
    if (t + step > most) break;
    const float w = f(p + d * (t + step));
    if ((w < 0) != inside) {
      float lo = t, hi = t + step;
      for (int k = 0; k < 20; ++k) {
        const float m = 0.5f * (lo + hi);
        ((f(p + d * m) < 0) == inside ? lo : hi) = m;
      }
      return p + d * (0.5f * (lo + hi));
    }
    t += step, v = w;
  }
  Vec3 q = p;
  for (int i = 0; i < 12; ++i) {
    const float w = f(q);
    if (std::fabs(w) < 2e-5f) break;
    q = q - slope(f, q) * std::clamp(w, -0.25f * most, 0.25f * most);
  }
  return length(q - p) > most ? p + normalize(q - p) * most : q;
}

namespace {


// The surface on the line through p along n, whichever way it lies within `most`; else down the field's slope.

// Each point's normal: the faces round it, each as much as its area.
std::vector<Vec3> pointNormals(const EditMesh& m) {
  std::vector<Vec3> n(m.points.size(), Vec3(0));
  for (const EditMesh::Face& f : m.faces) {
    if (!f.alive) continue;
    Vec3 s(0);
    const size_t c = f.corners.size();
    for (size_t k = 0; k < c; ++k) s += cross(m.points[f.corners[k].point].pos, m.points[f.corners[(k + 1) % c].point].pos);
    for (const EditMesh::Corner& co : f.corners) n[co.point] += s;
  }
  for (Vec3& v : n) v = lengthSq(v) > 1e-24f ? normalize(v) : Vec3(0, 1, 0);
  return n;
}

// Presses every point of `m` onto the field along its normal, as far as its mask says.
void press(EditMesh& m, const FieldFn& f, float most) {
  const std::vector<Vec3> n = pointNormals(m);
  for (size_t i = 0; i < m.points.size(); ++i) {
    EditMesh::Point& p = m.points[i];
    if (!p.alive || p.mask <= 0) continue;
    p.pos = p.pos + (pressOnto(f, p.pos, n[i], most) - p.pos) * std::min(1.0f, p.mask);
  }
}

// Evens out the spacing: each point that is not on an edge of the mesh moves halfway to the middle of its
// neighbours, along the surface only, then is pressed back on.
void relax(EditMesh& m, const FieldFn& f, float most) {
  const EditMesh::HalfEdges h = m.halfEdges();
  std::vector<Vec3> sum(m.points.size(), Vec3(0));
  std::vector<int> count(m.points.size(), 0);
  std::vector<char> edge(m.points.size(), 0);
  for (const EditMesh::HalfEdge& e : h.he) {
    sum[e.from] += m.points[e.to].pos, ++count[e.from];
    if (e.twin < 0) edge[e.from] = edge[e.to] = 1;
  }
  const std::vector<Vec3> n = pointNormals(m);
  for (size_t i = 0; i < m.points.size(); ++i) {
    EditMesh::Point& p = m.points[i];
    if (!p.alive || edge[i] || count[i] == 0 || p.mask < 0.99f) continue;
    Vec3 move = sum[i] / static_cast<float>(count[i]) - p.pos;
    move = move - n[i] * dot(move, n[i]);
    p.pos = p.pos + move * 0.5f;
  }
  press(m, f, most);
}

// ---------------------------------------------------------------- the cage, built
constexpr float kMouthRow = -35;  // the lips' crease: degrees down from the head's middle at the eyes' height
using Ring = std::vector<int>;
using Weights = std::vector<std::pair<std::string, float>>;

Weights blend(const Weights& a, float ta, const Weights& b, float tb) {
  Weights w;
  for (auto& [n, x] : a) w.push_back({n, x * ta});
  for (auto& [n, x] : b) w.push_back({n, x * tb});
  return w;
}

struct Station {  // where a ring of a limb goes: its middle, the way the limb runs there, its pulls
  Vec3 at, way;
  Weights pulls;
};

class Builder {
 public:
  Builder(const FieldFn& f, const Skeleton& s, float eyeRadius) : f_(f), s_(s), eye_(eyeRadius) {
    rest_ = Pose::rest(s).world(s, Transform());
  }

  struct Pt {
    Vec3 pos;
    Pulls pulls;
    float mask = 1;
    bool centre = false;
  };
  std::vector<Pt> pts;
  std::vector<std::vector<int>> faces;
  std::vector<int> partOf;               // each face's island (Part)
  std::map<int, UnwrapIsland> unwraps;   // how each island of the left side and the middle is opened
  std::string why;

  void build();
  EditMesh finish();

 private:
  const FieldFn& f_;
  const Skeleton& s_;
  float eye_;
  std::vector<Transform> rest_;

  int bone(const std::string& n) {
    const int b = s_.find(n);
    if (b < 0 && why.empty()) why = "the skeleton has no bone " + n;
    return b;
  }
  Vec3 start(const std::string& n) {
    const int b = bone(n);
    return b < 0 ? Vec3(0) : rest_[static_cast<size_t>(b)].position;
  }
  Vec3 tip(const std::string& n) {
    const int b = bone(n);
    return b < 0 ? Vec3(0) : rest_[static_cast<size_t>(b)].apply({0, s_.bones[static_cast<size_t>(b)].length, 0});
  }
  Pulls pulls(const Weights& w) {
    std::map<int, float> acc;
    for (auto& [n, x] : w)
      if (int b = bone(n); b >= 0 && x > 0) acc[b] += x;
    std::vector<std::pair<float, int>> v;
    for (auto& [b, x] : acc) v.push_back({x, b});
    std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
    if (v.size() > 8) v.resize(8);
    float total = 0;
    for (auto& e : v) total += e.first;
    Pulls p;
    for (size_t i = 0; i < v.size() && total > 0; ++i) p.bone[i] = static_cast<uint16_t>(v[i].second), p.pull[i] = v[i].first / total;
    return p;
  }
  int add(Vec3 p, const Weights& w, bool centre = false, float mask = 1) {
    if (centre) p.x = 0;
    pts.push_back({p, pulls(w), mask, centre});
    return static_cast<int>(pts.size()) - 1;
  }
  int cast(Vec3 o, Vec3 d, const Weights& w, bool centre = false, float xMost = kInf) {
    return add(castOut(f_, o, d, 0.4f, xMost), w, centre);
  }
  void quad(int a, int b, int c, int d) { faces.push_back({a, b, c, d}), partOf.push_back(part_); }
  void tri(int a, int b, int c) { faces.push_back({a, b, c}), partOf.push_back(part_); }
  int part_ = kTrunk;  // the island the faces being made are in
  // of a ring, the point farthest along `way`: where a seam ends at a limb's tip
  int farthest(const Ring& r, Vec3 way) const {
    int best = r[0];
    for (int p : r)
      if (dot(pts[static_cast<size_t>(p)].pos, way) > dot(pts[static_cast<size_t>(best)].pos, way)) best = p;
    return best;
  }

  // a frame round a way: u from `up`, v so that u, v, way turn right-handed
  static void frame(Vec3 way, Vec3 up, Vec3& u, Vec3& v) {
    way = normalize(way);
    u = up - way * dot(up, way);
    if (lengthSq(u) < 1e-8f) u = std::fabs(way.x) < 0.9f ? Vec3(1, 0, 0) - way * way.x : Vec3(0, 1, 0) - way * way.y;
    u = normalize(u);
    v = cross(way, u);
  }
  // a ring's points in order of their angle round `way` through `at`, and the angles
  Ring sorted(const Ring& r, Vec3 at, Vec3 way, Vec3 up, std::vector<float>* angles = nullptr) const {
    Vec3 u, v;
    frame(way, up, u, v);
    std::vector<std::pair<float, int>> a;
    for (int p : r) a.push_back({std::atan2(dot(pts[static_cast<size_t>(p)].pos - at, v), dot(pts[static_cast<size_t>(p)].pos - at, u)), p});
    std::sort(a.begin(), a.end());
    Ring out;
    if (angles) angles->clear();
    for (auto& [t, p] : a) {
      out.push_back(p);
      if (angles) angles->push_back(t);
    }
    return out;
  }
  // joins two rings of as many points with four-sided faces, each point of b to the one of a nearest it in angle
  void join(const Ring& ra, Vec3 ca, const Ring& rb, Vec3 cb, Vec3 way, Vec3 up) {
    std::vector<float> ta, tb;
    const Ring a = sorted(ra, ca, way, up, &ta), b = sorted(rb, cb, way, up, &tb);
    const size_t n = a.size();
    if (b.size() != n) {
      if (why.empty()) why = "two rings of different sizes";
      return;
    }
    size_t best = 0;
    float least = kInf;
    for (size_t s = 0; s < n; ++s) {
      float cost = 0;
      for (size_t j = 0; j < n; ++j) {
        float d = std::fabs(ta[j] - tb[(j + s) % n]);
        cost += std::min(d, kTurn - d);
      }
      if (cost < least) least = cost, best = s;
    }
    for (size_t j = 0; j < n; ++j) quad(a[j], a[(j + 1) % n], b[(j + 1 + best) % n], b[(j + best) % n]);
  }
  // Rings along a limb from `root`: each cast from its station at the root's angles, easing toward even
  // ones by `ease` a ring, joined each to the one before. Returns the root (in order) and the rings.
  std::vector<Ring> limb(const Ring& root, Vec3 from, const std::vector<Station>& st, Vec3 up, float ease, float xMost) {
    std::vector<float> th;
    const Ring r0 = sorted(root, from, st[0].way, up, &th);
    const size_t n = r0.size();
    float cs = 0, sn = 0;
    for (size_t j = 0; j < n; ++j) cs += std::cos(th[j] - j * kTurn / n), sn += std::sin(th[j] - j * kTurn / n);
    const float off = std::atan2(sn, cs);
    Vec3 u, v;
    frame(st[0].way, up, u, v);
    std::vector<Ring> out{r0};
    for (size_t k = 0; k < st.size(); ++k) {
      const Vec3 a = normalize(st[k].way);
      u = normalize(u - a * dot(u, a)), v = cross(a, u);
      const float e = std::min(1.0f, (k + 1) * ease);
      Ring ring;
      for (size_t j = 0; j < n; ++j) {
        const float even = off + j * kTurn / n;
        float t = th[j];
        while (t - even > kPi) t -= kTurn;
        while (t - even < -kPi) t += kTurn;
        const float ang = t + (even - t) * e;
        ring.push_back(cast(st[k].at, u * std::cos(ang) + v * std::sin(ang), st[k].pulls, false, xMost));
      }
      const Ring& prev = out.back();
      for (size_t j = 0; j < n; ++j) quad(prev[j], prev[(j + 1) % n], ring[(j + 1) % n], ring[j]);
      out.push_back(ring);
    }
    return out;
  }
  // closes a ring (an even number of points, in order round it) with a ladder of four-sided faces
  void cap(const Ring& r) {
    const size_t n = r.size();
    for (size_t i = 0; i + 1 < n / 2; ++i) quad(r[i], r[i + 1], r[n - 2 - i], r[n - 1 - i]);
  }
};

void Builder::build() {
  // ---- the bones the cage follows (the standard human, at rest)
  const Vec3 S = start("left_upper_arm"), E = start("left_forearm"), Wr = start("left_hand"), Ht = tip("left_hand");
  const Vec3 Hp = start("left_thigh"), K = start("left_shin"), An = start("left_foot"), Ball = start("left_toes"), Toe = tip("left_toes");
  const Vec3 eyeAt = start("left_eye"), headAt = start("head"), neckAt = start("neck"), neck2At = start("neck_2");
  const float hipsY = start("hips").y;
  const char* back[5] = {"hips", "spine", "spine_2", "chest", "upper_chest"};
  float mid[5];
  for (int k = 0; k < 5; ++k) mid[k] = 0.5f * (start(back[k]).y + tip(back[k]).y);
  (void)bone("jaw"), (void)bone("left_collar");
  if (!why.empty()) return;
  const Vec3 up(0, 1, 0), front(0, 0, -1), left(-1, 0, 0);
  const float lx = -0.002f;  // the left side's limbs stay left of this

  // the trunk's pull at a height: each bone of the back most at its middle, shared with its neighbours between
  auto backW = [&](float y) -> Weights {
    if (y <= mid[0]) return {{"hips", 1}};
    for (int k = 0; k < 4; ++k)
      if (y <= mid[k + 1]) {
        const float t = (y - mid[k]) / (mid[k + 1] - mid[k]);
        return {{back[k], 1 - t}, {back[k + 1], t}};
      }
    return {{"upper_chest", 1}};
  };

  // ---- the trunk: rings of 20 (11 from the front's middle round the left to the back's), from the hips to the
  // shoulders; rows 6 to 9, columns 4 to 6 are where the arm comes out
  struct Row {
    float y, w, d;
  };
  const Row rows[9] = {{Hp.y - 0.05f, 0.17f, 0.12f}, {hipsY, 0.16f, 0.11f},        {hipsY + 0.08f, 0.14f, 0.1f},
                       {hipsY + 0.16f, 0.14f, 0.1f}, {hipsY + 0.24f, 0.145f, 0.1f}, {hipsY + 0.31f, 0.15f, 0.105f},
                       {S.y - 0.11f, 0.15f, 0.11f},  {S.y - 0.06f, 0.15f, 0.1f},    {S.y - 0.01f, 0.14f, 0.09f}};
  int T[10][11];
  for (int k = 0; k < 9; ++k)
    for (int j = 0; j <= 10; ++j) {
      T[k][j] = -1;
      if (k >= 7 && j >= 4 && j <= 6) continue;
      const float a = j * 18 * kDeg;
      const Vec3 d = normalize(Vec3(-rows[k].w * std::sin(a), 0, -rows[k].d * std::cos(a)));
      Weights w = backW(rows[k].y);
      const bool centre = j == 0 || j == 10;
      if (k == 0) w = centre ? Weights{{"hips", 0.9f}, {"left_thigh_twist", 0.05f}, {"right_thigh_twist", 0.05f}} : Weights{{"hips", 0.85f}, {"left_thigh_twist", 0.15f}};
      if (k == 6 && j >= 4 && j <= 6) w = blend(w, 0.6f, {{"left_upper_arm_twist", 1}}, 0.4f);
      if (k == 8 && (j == 3 || j == 7)) w = blend(w, 0.8f, {{"left_collar", 1}}, 0.2f);
      T[k][j] = cast({0, rows[k].y, 0.005f}, d, w, centre);
    }
  {
    // the folds in front of and behind the armpit, and the shoulder's front and back
    const Vec3 fold(S.x + 0.01f, S.y - 0.06f, 0);
    const Weights half = blend(backW(S.y - 0.06f), 0.5f, {{"left_upper_arm_twist", 1}}, 0.5f);
    T[7][4] = cast(fold, {0.1f, 0, -1}, half);
    T[7][6] = cast(fold, {0.1f, 0, 1}, half);
    const Weights shoulder{{"left_upper_arm_twist", 0.6f}, {"left_collar", 0.2f}, {"upper_chest", 0.2f}};
    T[8][4] = cast(S, {0.15f, 0.1f, -1}, shoulder);
    T[8][6] = cast(S, {0.15f, 0.1f, 1}, shoulder);
    // the top: from the notch between the collarbones along them, over the shoulder, and back to the neck
    const Vec3 o(0, S.y, 0.01f);
    T[9][0] = cast({0, S.y + 0.01f, 0}, front, {{"upper_chest", 0.9f}, {"neck", 0.1f}}, true);
    T[9][1] = cast(o, Vec3(-0.045f, 0.02f, -0.06f), {{"upper_chest", 0.7f}, {"left_collar", 0.3f}});
    T[9][2] = cast(o, Vec3(-0.09f, 0.025f, -0.055f), {{"upper_chest", 0.5f}, {"left_collar", 0.5f}});
    T[9][3] = cast(o, Vec3(-0.14f, 0.03f, -0.05f), {{"upper_chest", 0.3f}, {"left_collar", 0.7f}});
    T[9][4] = cast(S, {0.25f, 0.8f, -0.55f}, {{"left_collar", 0.5f}, {"left_upper_arm_twist", 0.3f}, {"upper_chest", 0.2f}});
    T[9][5] = cast(S, {0.1f, 1, 0}, {{"left_collar", 0.6f}, {"left_upper_arm_twist", 0.4f}});
    T[9][6] = cast(S, {0.25f, 0.8f, 0.55f}, {{"left_collar", 0.5f}, {"left_upper_arm_twist", 0.3f}, {"upper_chest", 0.2f}});
    T[9][7] = cast(o, Vec3(-0.14f, 0.04f, 0.05f), {{"upper_chest", 0.3f}, {"left_collar", 0.7f}});
    T[9][8] = cast(o, Vec3(-0.09f, 0.045f, 0.06f), {{"upper_chest", 0.5f}, {"left_collar", 0.5f}});
    T[9][9] = cast(o, Vec3(-0.045f, 0.05f, 0.065f), {{"upper_chest", 0.7f}, {"left_collar", 0.3f}});
    T[9][10] = cast({0, S.y + 0.02f, 0}, {0, 0.2f, 1}, {{"upper_chest", 0.9f}, {"neck", 0.1f}}, true);
  }
  for (int k = 0; k < 9; ++k)
    for (int j = 0; j < 10; ++j)
      if (!(k >= 6 && j >= 4 && j <= 5)) quad(T[k][j], T[k][j + 1], T[k + 1][j + 1], T[k + 1][j]);

  // ---- the left leg: from the bottom of the trunk and the crotch, rings of 12 down to the ankle, then the foot
  {
    part_ = kLeg;
    const int crotch = cast({0, Hp.y - 0.03f, 0.005f}, {0, -1, 0}, {{"hips", 0.5f}, {"left_thigh_twist", 0.25f}, {"right_thigh_twist", 0.25f}}, true);
    Ring root{crotch};
    for (int j = 0; j <= 10; ++j) root.push_back(T[0][j]);
    const Vec3 ta = normalize(K - Hp), sa = normalize(An - K), fa = normalize(Ball - An);
    const float lt = length(K - Hp), ls = length(An - K);
    const Weights shin{{"left_shin", 1}}, foot{{"left_foot", 1}}, toes{{"left_toes", 1}};
    const std::vector<Station> leg = {
        {Hp + ta * (lt * 0.3f), ta, {{"left_thigh_twist", 0.65f}, {"hips", 0.35f}}},
        {Hp + ta * (lt * 0.53f), ta, {{"left_thigh_twist", 0.65f}, {"left_thigh", 0.35f}}},
        {Hp + ta * (lt * 0.74f), ta, {{"left_thigh_twist", 0.3f}, {"left_thigh", 0.7f}}},
        {Hp + ta * (lt * 0.91f), ta, {{"left_thigh", 0.8f}, {"left_shin", 0.2f}}},
        {K, normalize(ta + sa), {{"left_thigh", 0.5f}, {"left_shin", 0.5f}}},
        {K + sa * (ls * 0.09f), sa, {{"left_thigh", 0.2f}, {"left_shin", 0.8f}}},
        {K + sa * (ls * 0.28f), sa, shin},
        {K + sa * (ls * 0.54f), sa, shin},
        {K + sa * (ls * 0.78f), sa, shin},
        {K + sa * (ls * 0.93f), sa, {{"left_shin", 0.85f}, {"left_foot", 0.15f}}},
        // the foot: rings turning from down to forward, over the heel and the instep to the toes
        {An + Vec3(0, -0.015f, -0.006f), normalize(Vec3(0, -1, 0) * 0.6f + fa * 0.4f), {{"left_foot", 0.7f}, {"left_shin", 0.3f}}},
        {lerp(An, Ball, 0.3f) + Vec3(0, -0.012f, 0), normalize(Vec3(0, -0.35f, 0) + fa), foot},
        {lerp(An, Ball, 0.65f) + Vec3(0, 0.0f, 0), normalize(Vec3(0, -0.1f, 0) + fa), foot},
        {Ball + Vec3(0, 0.012f, 0), normalize(Toe - Ball), {{"left_foot", 0.5f}, {"left_toes", 0.5f}}},
        {lerp(Ball, Toe, 0.5f) + Vec3(0, 0.01f, 0), normalize(Toe - Ball), toes},
        {lerp(Ball, Toe, 0.85f) + Vec3(0, 0.009f, 0), normalize(Toe - Ball), toes},
    };
    const std::vector<Ring> rings = limb(root, Vec3(Hp.x, rows[0].y, 0), leg, front, 0.34f, lx);
    cap(rings.back());
    // opened from the hip down the inside of the leg and the foot to the big toe
    UnwrapIsland& u = unwraps[kLeg];
    u.hide = normalize(cross(ta, front));
    u.tips = {static_cast<uint32_t>(farthest(rings.back(), u.hide))};
  }

  // ---- the left arm: rings of 10 from the shoulder's opening to the wrist
  const Vec3 ua = normalize(E - S), fa = normalize(Wr - E), ha = normalize(Ht - Wr);
  const float lu = length(E - S), lf = length(Wr - E);
  Ring wrist;
  {
    // opened from the armpit down the inside of the arm to the wrist
    part_ = kArm;
    unwraps[kArm].hide = normalize(cross(ua, front));
    unwraps[kArm].joinOpenings = true;
    const Ring root{T[6][4], T[6][5], T[6][6], T[7][6], T[8][6], T[9][6], T[9][5], T[9][4], T[8][4], T[7][4]};
    const std::vector<Station> arm = {
        {S + ua * (lu * 0.22f), ua, {{"left_upper_arm_twist", 0.85f}, {"left_collar", 0.15f}}},
        {S + ua * (lu * 0.42f), ua, {{"left_upper_arm_twist", 0.6f}, {"left_upper_arm", 0.4f}}},
        {S + ua * (lu * 0.62f), ua, {{"left_upper_arm_twist", 0.3f}, {"left_upper_arm", 0.7f}}},
        {S + ua * (lu * 0.8f), ua, {{"left_upper_arm", 0.9f}, {"left_forearm_twist", 0.1f}}},
        {S + ua * (lu * 0.92f), ua, {{"left_upper_arm", 0.75f}, {"left_forearm_twist", 0.25f}}},
        {E, normalize(ua + fa), {{"left_upper_arm", 0.5f}, {"left_forearm_twist", 0.5f}}},
        {E + fa * (lf * 0.1f), fa, {{"left_upper_arm", 0.25f}, {"left_forearm_twist", 0.75f}}},
        {E + fa * (lf * 0.3f), fa, {{"left_forearm_twist", 0.75f}, {"left_forearm", 0.25f}}},
        {E + fa * (lf * 0.53f), fa, {{"left_forearm_twist", 0.45f}, {"left_forearm", 0.55f}}},
        {E + fa * (lf * 0.78f), fa, {{"left_forearm_twist", 0.15f}, {"left_forearm", 0.85f}}},
        {Wr, normalize(fa + ha), {{"left_forearm", 0.5f}, {"left_hand", 0.5f}}},
    };
    wrist = limb(root, S, arm, up, 0.25f, lx).back();
  }

  // ---- the left hand: a flat ring of 10 (five across its back, five across its palm), the four fingers out of
  // its end and the thumb out of its side
  {
    const int hb = bone("left_hand");
    const Vec3 palm = rest_[static_cast<size_t>(hb)].rotation.rotate({0, 0, 1});
    const Vec3 backOf = normalize(-(palm - ha * dot(palm, ha)));
    const Vec3 thumbward = cross(ha, backOf);
    const char* finger[4] = {"left_index", "left_middle", "left_ring", "left_little"};
    float across[5], along[5];
    float q[4], at[4];
    for (int f = 0; f < 4; ++f) {
      const Vec3 k = start(std::string(finger[f]) + "_1");
      q[f] = dot(k - Wr, thumbward), at[f] = dot(k - Wr, ha);
    }
    across[0] = q[0] + 0.0105f, across[4] = q[3] - 0.0095f, along[0] = at[0] - 0.004f, along[4] = at[3] - 0.004f;
    for (int i = 1; i < 4; ++i) across[i] = 0.5f * (q[i - 1] + q[i]), along[i] = 0.5f * (at[i - 1] + at[i]);
    auto metacarpal = [&](int i) -> Weights {
      if (i == 0) return {{"left_index_0", 1}};
      if (i == 4) return {{"left_little_0", 1}};
      return {{std::string(finger[i - 1]) + "_0", 0.5f}, {std::string(finger[i]) + "_0", 0.5f}};
    };
    auto knuckle = [&](int i) -> Weights {
      auto one = [&](int f) -> Weights { return {{std::string(finger[f]) + "_0", 0.5f}, {std::string(finger[f]) + "_1", 0.5f}}; };
      if (i == 0) return one(0);
      if (i == 4) return one(3);
      return blend(one(i - 1), 0.5f, one(i), 0.5f);
    };
    // a ring across the hand, `reach` of the way from the wrist to the knuckles
    int b1[5], p1[5], b2[5], p2[5];
    auto across_ring = [&](float reach, int* b, int* p, bool knuckles) {
      for (int i = 0; i < 5; ++i) {
        const float a = reach * along[i];
        const float w = across[i] * (knuckles ? 1.0f : 0.95f);
        const float edge = i == 0 ? 1.0f : i == 4 ? -1.0f : 0.0f;
        const Vec3 o = Wr + ha * a + thumbward * (w * 0.6f);
        const Weights wt = knuckles ? knuckle(i) : blend({{"left_hand", 1}}, 0.5f, metacarpal(i), 0.5f);
        b[i] = cast(o, normalize(backOf * 0.011f + thumbward * (w * 0.4f + edge * 0.006f)), wt, false, lx);
        p[i] = cast(o, normalize(-backOf * 0.011f + thumbward * (w * 0.4f + edge * 0.006f)), wt, false, lx);
      }
    };
    across_ring(0.45f, b1, p1, false);
    across_ring(1.0f, b2, p2, true);
    const Ring h1{b1[0], b1[1], b1[2], b1[3], b1[4], p1[4], p1[3], p1[2], p1[1], p1[0]};
    const Ring h2{b2[0], b2[1], b2[2], b2[3], b2[4], p2[4], p2[3], p2[2], p2[1], p2[0]};
    const Vec3 c1 = Wr + ha * (0.45f * along[2]), c2 = Wr + ha * along[2];
    part_ = kHand;
    const size_t thumbFrom = faces.size();
    join(wrist, Wr, h1, c1, ha, backOf);
    const size_t thumbTo = faces.size();
    join(h1, c1, h2, c2, ha, backOf);
    // the fingers: each from its four points of the knuckle ring
    for (int f = 0; f < 4; ++f) {
      const std::string n = finger[f];
      const Vec3 f1 = start(n + "_1"), f2 = start(n + "_2"), f3 = start(n + "_3"), ft = tip(n + "_3");
      const Vec3 d1 = normalize(f2 - f1), d2 = normalize(f3 - f2), d3 = normalize(ft - f3);
      const std::vector<Station> st = {
          {lerp(f1, f2, 0.5f), d1, {{n + "_1", 1}}},
          {f2, normalize(d1 + d2), {{n + "_1", 0.5f}, {n + "_2", 0.5f}}},
          {lerp(f2, f3, 0.5f), d2, {{n + "_2", 1}}},
          {f3, normalize(d2 + d3), {{n + "_2", 0.5f}, {n + "_3", 0.5f}}},
          {lerp(f3, ft, 0.45f), d3, {{n + "_3", 1}}},
          {lerp(f3, ft, 0.82f), d3, {{n + "_3", 1}}},
      };
      const Ring root{b2[f], p2[f], p2[f + 1], b2[f + 1]};
      Vec3 c(0);
      for (int p : root) c += pts[static_cast<size_t>(p)].pos * 0.25f;
      cap(limb(root, c, st, backOf, 1.0f, lx).back());
    }
    // the thumb: out of the face on the hand's side nearest its first bone
    {
      const Vec3 t1 = start("left_thumb_1"), t2 = start("left_thumb_2"), t3 = start("left_thumb_3"), tt = tip("left_thumb_3");
      const Vec3 near = lerp(t1, t2, 0.5f);
      size_t best = thumbFrom;
      float least = kInf;
      for (size_t i = thumbFrom; i < thumbTo; ++i) {
        Vec3 c(0);
        for (int p : faces[i]) c += pts[static_cast<size_t>(p)].pos * 0.25f;
        if (length(c - near) < least) least = length(c - near), best = i;
      }
      const Ring root = faces[best];
      faces.erase(faces.begin() + static_cast<long>(best));
      partOf.erase(partOf.begin() + static_cast<long>(best));
      Vec3 c(0);
      for (int p : root) c += pts[static_cast<size_t>(p)].pos * 0.25f;
      const Vec3 d1 = normalize(t2 - t1), d2 = normalize(t3 - t2), d3 = normalize(tt - t3);
      const std::vector<Station> st = {
          {lerp(t1, t2, 0.6f), d1, {{"left_thumb_1", 1}}},
          {t2, normalize(d1 + d2), {{"left_thumb_1", 0.5f}, {"left_thumb_2", 0.5f}}},
          {lerp(t2, t3, 0.5f), d2, {{"left_thumb_2", 1}}},
          {t3, normalize(d2 + d3), {{"left_thumb_2", 0.5f}, {"left_thumb_3", 0.5f}}},
          {lerp(t3, tt, 0.45f), d3, {{"left_thumb_3", 1}}},
          {lerp(t3, tt, 0.82f), d3, {{"left_thumb_3", 1}}},
      };
      cap(limb(root, c, st, backOf, 0.5f, lx).back());
    }
    // unwrapped in two halves, as a modeller cuts a hand: the back of the hand and the fingers' backs apart from
    // the palm and the fingers' undersides, so each half lies flat with its fingers side by side
    {
      // which way each face lies from the nearest bone of the hand
      std::vector<std::pair<Vec3, Vec3>> bones{{Wr, Ht}};
      for (const char* n : {"left_index", "left_middle", "left_ring", "left_little"})
        for (const char* k : {"_0", "_1", "_2", "_3"}) bones.push_back({start(std::string(n) + k), tip(std::string(n) + k)});
      for (const char* k : {"left_thumb_1", "left_thumb_2", "left_thumb_3"}) bones.push_back({start(k), tip(k)});
      for (size_t f = thumbFrom; f < faces.size(); ++f) {
        Vec3 c(0);
        for (int p : faces[f]) c += pts[static_cast<size_t>(p)].pos * (1.0f / static_cast<float>(faces[f].size()));
        Vec3 out(0);
        float least = kInf;
        for (const auto& [a, b] : bones) {
          const Vec3 ab = b - a;
          const float t = std::clamp(dot(c - a, ab) / std::max(1e-10f, lengthSq(ab)), 0.0f, 1.0f);
          if (const float d = length(c - (a + ab * t)); d < least) least = d, out = c - (a + ab * t);
        }
        if (dot(normalize(out), backOf) > 0.3f) partOf[f] = kHandBack;
      }
    }
  }

  // ---- the neck: rings of 10 (6 from the front's middle round the left to the back's)
  const Vec3 na = normalize(neck2At - neckAt), n2a = normalize(headAt - neck2At);
  auto neckRing = [&](Vec3 at, Vec3 way, float tilt, const Weights& w, int* out) {
    Vec3 u, v;
    frame(way, front, u, v);
    if (dot(v, left) < 0) v = -v;
    for (int i = 0; i <= 5; ++i) {
      const float a = i * 36 * kDeg;
      const Vec3 d = u * std::cos(a) + v * std::sin(a) - way * (tilt * std::cos(a));
      out[i] = cast(at, d, w, i == 0 || i == 5);
    }
  };
  int N0[6], N1[6], N2[6];
  neckRing(neckAt + na * 0.012f, na, 0.0f, {{"upper_chest", 0.5f}, {"neck", 0.5f}}, N0);
  neckRing(neck2At, normalize(na + n2a), 0.0f, {{"neck", 0.5f}, {"neck_2", 0.5f}}, N1);
  neckRing(neck2At + n2a * 0.035f, n2a, 0.35f, {{"neck_2", 0.6f}, {"head", 0.4f}}, N2);
  // over the top of the shoulders, a ring halfway from the trunk's top to the neck; then from it (11) to the
  // neck (6), a triangle and a four-sided face for each two of its points
  int Tm[11];
  for (int j = 0; j <= 10; ++j) {
    const float at = j * 0.5f;
    const int lo = static_cast<int>(at), hi = std::min(5, lo + 1);
    const Vec3 n = lerp(pts[static_cast<size_t>(N0[lo])].pos, pts[static_cast<size_t>(N0[hi])].pos, at - lo);
    const Vec3 guess = lerp(pts[static_cast<size_t>(T[9][j])].pos, n, 0.5f);
    const Vec3 o(0, S.y - 0.02f, 0.01f);
    const float c = 0.4f * (1 - std::fabs(j - 5) / 5.0f);
    const bool centre = j == 0 || j == 10;
    Tm[j] = cast(o, guess - o, centre ? Weights{{"upper_chest", 0.7f}, {"neck", 0.3f}} : Weights{{"left_collar", c}, {"upper_chest", (1 - c) * 0.75f}, {"neck", (1 - c) * 0.25f}}, centre);
  }
  part_ = kTrunk;
  for (int j = 0; j < 10; ++j) quad(T[9][j], T[9][j + 1], Tm[j + 1], Tm[j]);
  for (int i = 0; i < 5; ++i) tri(Tm[2 * i], Tm[2 * i + 1], N0[i]), quad(Tm[2 * i + 1], Tm[2 * i + 2], N0[i + 1], N0[i]);
  {
    // the trunk opened down the middle of the back, from the hips to the neck; the arms' openings stay holes
    UnwrapIsland& u = unwraps[kTrunk];
    u.hide = -front;
    for (int k = 0; k < 9; ++k) u.cuts.push_back({static_cast<uint32_t>(T[k][10]), static_cast<uint32_t>(T[k + 1][10])});
    u.cuts.push_back({static_cast<uint32_t>(T[9][10]), static_cast<uint32_t>(Tm[10])});
    u.cuts.push_back({static_cast<uint32_t>(Tm[10]), static_cast<uint32_t>(N0[5])});
  }
  // the neck, a tube opened down the back from the trunk's seam
  part_ = kNeck;
  unwraps[kNeck].hide = -front;
  unwraps[kNeck].joinOpenings = true;
  for (int i = 0; i < 5; ++i) quad(N0[i], N0[i + 1], N1[i + 1], N1[i]), quad(N1[i], N1[i + 1], N2[i + 1], N2[i]);

  // ---- the head: rows round it (11 columns from the face's middle round the left to the back's), from the jaw
  // line to the crown; loops round the eye and the mouth
  const Vec3 hc(0, eyeAt.y, headAt.z - 0.006f);
  const float colA[11] = {0, 10, 20, 32, 46, 62, 80, 100, 125, 152, 180};
  const float colM[11] = {0, 16, 26, 36, 48, 62, 80, 100, 125, 152, 180};
  // rows down the face, by their angle from the head's middle at the eyes' height: under the chin, the chin,
  // the fold under the lower lip, the lips' crease (the mouth's row), under the nose, the cheeks, round the eye
  const float rowF[12] = {-58, -50.5f, -44, kMouthRow, -28, -16, -7.6f, 0, 8.8f, 20, 38, 58};
  const float rowB[12] = {-22, -14, -7, 0, 7, 14, 21, 28, 35, 43, 53, 66};
  const float jawRows[4][11] = {{1, 1, 1, 0.85f, 0.6f, 0.3f},
                                {1, 1, 1, 0.8f, 0.5f, 0.2f},
                                {1, 1, 0.7f, 0.4f, 0.15f},
                                {1, 0.5f, 0.3f, 0.1f}};
  auto headDir = [&](int r, int c) {
    float a = colA[c];
    if (r >= 2 && r <= 4) a = colM[c];
    if (r == 1 || r == 5) a = 0.5f * (colA[c] + colM[c]);
    a *= kDeg;
    const float p = (rowF[r] + (rowB[r] - rowF[r]) * 0.5f * (1 - std::cos(a))) * kDeg;
    return Vec3(-std::sin(a) * std::cos(p), std::sin(p), -std::cos(a) * std::cos(p));
  };
  auto headW = [&](int r, int c) -> Weights {
    if (r <= 1 && c >= 6) return {{"head", r == 0 ? 0.75f : 0.9f}, {"neck_2", r == 0 ? 0.25f : 0.1f}};
    const float j = r <= 3 ? jawRows[r][c] : 0.0f;
    if (j <= 0) return {{"head", 1}};
    return {{"jaw", j}, {"head", 1 - j}};
  };
  int G[12][11];
  for (int r = 0; r < 12; ++r)
    for (int c = 0; c <= 10; ++c) {
      G[r][c] = -1;
      if ((r == 7 && c == 2) || (r == 3 && c == 0)) continue;  // inside the eye's and the mouth's openings
      G[r][c] = cast(hc, headDir(r, c), headW(r, c), c == 0 || c == 10);
    }
  for (int i = 0; i < 5; ++i) tri(N2[i], G[0][2 * i + 1], G[0][2 * i]), quad(N2[i], N2[i + 1], G[0][2 * i + 2], G[0][2 * i + 1]);
  part_ = kHead;
  for (int r = 0; r < 11; ++r)
    for (int c = 0; c < 10; ++c) {
      if ((r == 6 || r == 7) && (c == 1 || c == 2)) continue;
      if ((r == 2 || r == 3) && c == 0) continue;
      quad(G[r][c], G[r][c + 1], G[r + 1][c + 1], G[r + 1][c]);
    }
  // the crown: a grid two wide (on this side) and six long over the top
  {
    int C[3][7];
    for (int z = 0; z <= 6; ++z) C[2][z] = G[11][2 + z];
    C[0][0] = G[11][0], C[1][0] = G[11][1], C[0][6] = G[11][10], C[1][6] = G[11][9];
    for (int z = 1; z <= 5; ++z) {
      const float psi = (rowF[11] + (180 - rowB[11] - rowF[11]) * z / 6.0f) * kDeg;
      const Vec3 mid(0, std::sin(psi), -std::cos(psi));
      C[0][z] = cast(hc, mid, {{"head", 1}}, true);
      C[1][z] = cast(hc, normalize(mid + normalize(pts[static_cast<size_t>(C[2][z])].pos - hc)), {{"head", 1}});
    }
    for (int x = 0; x < 2; ++x)
      for (int z = 0; z < 6; ++z) quad(C[x][z], C[x + 1][z], C[x + 1][z + 1], C[x][z + 1]);
    // the head opened from the front of the scalp over the crown and down the middle of the back of the head,
    // where the hair covers it; what a ball cannot keep flat goes there too, the face kept true
    UnwrapIsland& u = unwraps[kHead];
    u.hide = -front;
    auto seam = [&](int a, int b) { u.cuts.push_back({static_cast<uint32_t>(a), static_cast<uint32_t>(b)}); };
    u.show = front;
    u.care = 30;
    for (int z = 1; z < 6; ++z) seam(C[0][z], C[0][z + 1]);
    for (int r = 11; r > 0; --r) seam(G[r][10], G[r - 1][10]);
  }
  // the eye: from the opening in the face, a ring halfway down the lid, and the lid's edge on the eyeball
  {
    const float lid = eye_ > 0 ? eye_ : 0.0125f;
    // the eight places round the eye, as the opening's points run (face.h); the lid's edge goes with its lid
    // (which turns about the eye's middle, so the edge slides over the eyeball), the fold above and the ring
    // below a little; the corners stay with the head
    const int hole[8] = {G[6][1], G[6][2], G[6][3], G[7][3], G[8][3], G[8][2], G[8][1], G[7][1]};
    auto onBall = [&](float x, float y, float r) {
      const float zz = r * r - x * x - y * y;
      return eyeAt + left * x + up * y + front * std::sqrt(std::max(0.0f, zz));
    };
    auto lidW = [&](int i, float share) -> Weights {
      if (kLidOf[i] == 0) return {{"head", 1}};
      return {{kLidOf[i] > 0 ? "left_upper_lid" : "left_lower_lid", share}, {"head", 1 - share}};
    };
    int e1[8], e2[8];
    for (int i = 0; i < 8; ++i) {
      e1[i] = add(onBall(kLidFold[i][0] * 1e-3f, kLidFold[i][1] * 1e-3f, lid + kFoldGap), lidW(i, kLidOf[i] > 0 ? 0.3f : 0.35f));
      e2[i] = add(onBall(kLidEdge[i][0] * 1e-3f, kLidEdge[i][1] * 1e-3f, lid + kLidGap), lidW(i, 1), false, 0);
    }
    for (int i = 0; i < 8; ++i) {
      const int j = (i + 1) % 8;
      quad(hole[i], hole[j], e1[j], e1[i]), quad(e1[i], e1[j], e2[j], e2[i]);
    }
  }
  // the mouth: from the opening, the lips' outer edge, then each lip's inner edge (they meet, shut, at rest), and
  // from there the mouth's lining rolls in and back into the head, round the teeth and the tongue (face.h)
  {
    const int hole[5] = {G[2][0], G[2][1], G[3][1], G[4][1], G[4][0]};
    const Vec3 mc = mouthMiddle(f_, s_);
    const Weights lw[5] = {{{"jaw", 0.9f}, {"head", 0.1f}}, {{"jaw", 0.85f}, {"head", 0.15f}}, {{"jaw", 0.5f}, {"head", 0.5f}},
                           {{"head", 0.85f}, {"jaw", 0.15f}}, {{"head", 0.9f}, {"jaw", 0.1f}}};
    int m1[5];
    Vec3 meet[5];
    for (int i = 0; i < 5; ++i) {
      // where the lips meet: a line across the mouth, a little in
      const Vec3 h = pts[static_cast<size_t>(hole[i])].pos;
      Vec3 g = lerp(h, mc, 0.85f);
      g.y = mc.y;
      g.x = i == 0 || i == 4 ? 0 : (i == 2 ? h.x * 0.9f : h.x * 0.5f);
      meet[i] = castOut(f_, hc, g - hc, 0.4f, kInf) - front * 0.0015f;
    }
    for (int i = 0; i < 5; ++i) m1[i] = cast(hc, lerp(pts[static_cast<size_t>(hole[i])].pos, meet[i], 0.5f) - hc, lw[i], i == 0 || i == 4);
    // each lip's inner edge: its middle, and a point halfway to the corner (the corner itself is the lips' outer
    // edge's), the upper a hair over the line where they meet, the lower a hair under
    const Weights upperW{{"head", 0.9f}, {"jaw", 0.1f}}, lowerW{{"jaw", 0.9f}, {"head", 0.1f}};
    const int u0 = add(meet[0] + up * 0.00025f, upperW, true, 0), u1 = add(meet[1] + up * 0.0006f, upperW, false, 0);
    const int l0 = add(meet[0] - up * 0.00025f, lowerW, true, 0), l1 = add(meet[1] - up * 0.0006f, lowerW, false, 0);
    for (int i = 0; i < 4; ++i) quad(hole[i], hole[i + 1], m1[i + 1], m1[i]);
    quad(m1[0], m1[1], l1, l0);  // the lower lip
    quad(m1[3], m1[4], u0, u1);  // the upper lip
    tri(m1[1], m1[2], l1), tri(m1[2], m1[3], u1);  // the corner
    // the lining: rings of five on this side (the middle over, over, the side, under, the middle under), from
    // the lips' inner edges rolling up and down in front of the gums, out round the teeth (the cheeks lie a few
    // millimetres outside the back teeth), and back past the tongue's root to the throat, closed there. The
    // teeth's arches are the same size on every body (face.h), so these are too; a ring point that would come
    // within 4 mm of the face's outside is drawn back in.
    const float cornerX = std::fabs(pts[static_cast<size_t>(m1[2])].pos.x);
    struct Lining {
      float deep;
      float at[5][2];  // (out from the middle, up), millimetres
    };
    // (the first ring crosses the line, the upper lip's under it and the lower's over it, so the shut lips
    // press together with no slit between them once smoothed; the rings are far enough apart, there and on,
    // that the smoothed skin has no thin triangles)
    const float sideX = std::fabs(pts[static_cast<size_t>(u1)].pos.x - mc.x) * 1000;
    const Lining rings[] = {{5, {{0, -1.1f}, {sideX, -0.9f}, {cornerX * 930, 0}, {sideX, 0.9f}, {0, 1.1f}}},
                            {7.5f, {{0, 4.5f}, {sideX + 1.5f, 4.2f}, {cornerX * 890, 0}, {sideX + 1.5f, -4.2f}, {0, -4.7f}}},
                            {9.5f, {{0, 12.5f}, {14.5f, 11.5f}, {cornerX * 900, 0}, {14.5f, -12}, {0, -13.5f}}},
                            {12.5f, {{0, 19}, {19, 18}, {27, 0}, {19, -18.5f}, {0, -20}}},
                            {22, {{0, 20.5f}, {26, 19.5f}, {34, 0}, {26, -19.5f}, {0, -21.5f}}},
                            {34, {{0, 20.5f}, {29, 19.5f}, {36.5f, 0}, {29, -19.5f}, {0, -21.5f}}},
                            {46, {{0, 20}, {30, 19}, {37, 0}, {30, -19.5f}, {0, -21.5f}}},
                            {58, {{0, 19}, {28, 18}, {34, 0}, {28, -18.5f}, {0, -20.5f}}},
                            {68, {{0, 15}, {21, 14}, {26, 0}, {21, -15}, {0, -16.5f}}}};
    const int nRings = static_cast<int>(sizeof rings / sizeof rings[0]);
    // over with the head, under with the jaw, the sides with both; the deepest ring and the throat less with the jaw
    auto liningW = [&](int k, int j) -> Weights {
      const float jaw = j <= 1 ? 0.0f : (j == 2 ? 0.5f : (k == nRings - 1 ? 0.6f : 1.0f));
      return {{"jaw", jaw}, {"head", 1 - jaw}};
    };
    auto keepIn = [&](Vec3 p) {
      const Vec3 out = castOut(f_, hc, p - hc, 0.4f, kInf);
      const float most = length(out - hc) - 0.004f, now = length(p - hc);
      return now > most ? hc + (p - hc) * (most / now) : p;
    };
    part_ = kMouth;
    int prev[5] = {u0, u1, m1[2], l1, l0};
    const Vec3 back = -front;
    for (int k = 0; k < nRings; ++k) {
      int ring[5];
      for (int j = 0; j < 5; ++j) {
        const Vec3 p = mc + (back * rings[k].deep + left * rings[k].at[j][0] + up * rings[k].at[j][1]) * 0.001f;
        ring[j] = add(k < 3 ? p : keepIn(p), liningW(k, j), j == 0 || j == 4, 0);
      }
      for (int j = 0; j < 4; ++j) quad(prev[j], prev[j + 1], ring[j + 1], ring[j]);
      unwraps[kMouth].cuts.push_back({static_cast<uint32_t>(prev[2]), static_cast<uint32_t>(ring[2])});
      for (int j = 0; j < 5; ++j) prev[j] = ring[j];
    }
    const int throat = add(keepIn(mc + back * kMouthDeep), {{"head", 0.6f}, {"jaw", 0.4f}}, true, 0);
    quad(prev[0], prev[1], prev[2], throat), quad(throat, prev[2], prev[3], prev[4]);
    // opened along each corner, from the lips' to the throat: the roof and the floor lie flat apart
    unwraps[kMouth].cuts.push_back({static_cast<uint32_t>(prev[2]), static_cast<uint32_t>(throat)});
  }
}

// The right side as the left's mirror, every face turned the same way round, and the cage made.
EditMesh Builder::finish() {
  EditMesh m;
  if (!why.empty()) return m;
  const size_t half = pts.size();
  std::vector<int> twin(half);
  for (size_t i = 0; i < half; ++i) {
    if (pts[i].centre) {
      twin[i] = static_cast<int>(i);
      continue;
    }
    Pt p = pts[i];
    p.pos.x = -p.pos.x;
    for (int k = 0; k < 8; ++k)
      if (p.pulls.pull[k] > 0) {
        const int mb = s_.bones[p.pulls.bone[k]].mirror;
        if (mb >= 0) p.pulls.bone[k] = static_cast<uint16_t>(mb);
      }
    pts.push_back(p);
    twin[i] = static_cast<int>(pts.size()) - 1;
  }
  const size_t nf = faces.size();
  for (size_t f = 0; f < nf; ++f) {
    std::vector<int> g;
    for (auto it = faces[f].rbegin(); it != faces[f].rend(); ++it) g.push_back(twin[static_cast<size_t>(*it)]);
    faces.push_back(g);
    partOf.push_back(partOf[f] >= kLeg ? partOf[f] + kRightSide : partOf[f]);
  }
  // the right side's islands opened as the left's, mirrored; the middle's seams on both sides
  for (auto& [part, u] : std::map<int, UnwrapIsland>(unwraps)) {
    UnwrapIsland& v = unwraps[part >= kLeg ? part + kRightSide : part];
    if (part >= kLeg) v = u, v.hide.x = -u.hide.x, v.tips.clear(), v.cuts.clear();
    for (uint32_t t : u.tips) v.tips.push_back(static_cast<uint32_t>(twin[t]));
    for (const auto& [a, b] : u.cuts) v.cuts.push_back({static_cast<uint32_t>(twin[a]), static_cast<uint32_t>(twin[b])});
  }
  // every face the same way round as its neighbours
  std::map<std::pair<int, int>, std::vector<int>> edges;
  for (size_t f = 0; f < faces.size(); ++f)
    for (size_t k = 0; k < faces[f].size(); ++k) {
      const int a = faces[f][k], b = faces[f][(k + 1) % faces[f].size()];
      if (a == b) {
        why = "a face uses a point twice";
        return m;
      }
      edges[{std::min(a, b), std::max(a, b)}].push_back(static_cast<int>(f));
    }
  for (auto& [e, l] : edges)
    if (l.size() > 2) {
      why = "an edge with more than two faces (points " + std::to_string(e.first) + ", " + std::to_string(e.second) + ")";
      return m;
    }
  auto runs = [&](const std::vector<int>& f, int a, int b) {
    for (size_t k = 0; k < f.size(); ++k)
      if (f[k] == a && f[(k + 1) % f.size()] == b) return true;
    return false;
  };
  std::vector<char> seen(faces.size(), 0);
  for (size_t s = 0; s < faces.size(); ++s) {
    if (seen[s]) continue;
    seen[s] = 1;
    std::deque<int> todo{static_cast<int>(s)};
    while (!todo.empty()) {
      const int f = todo.front();
      todo.pop_front();
      for (size_t k = 0; k < faces[static_cast<size_t>(f)].size(); ++k) {
        const std::vector<int>& F = faces[static_cast<size_t>(f)];
        const int a = F[k], b = F[(k + 1) % F.size()];
        for (int g : edges[{std::min(a, b), std::max(a, b)}]) {
          if (g == f) continue;
          if (seen[static_cast<size_t>(g)]) {
            if (runs(faces[static_cast<size_t>(g)], a, b)) {
              why = "the skin would not have one outside";
              return m;
            }
            continue;
          }
          if (runs(faces[static_cast<size_t>(g)], a, b)) std::reverse(faces[static_cast<size_t>(g)].begin(), faces[static_cast<size_t>(g)].end());
          seen[static_cast<size_t>(g)] = 1;
          todo.push_back(g);
        }
      }
    }
  }
  double volume = 0;
  for (const std::vector<int>& f : faces)
    for (size_t k = 1; k + 1 < f.size(); ++k)
      volume += dot(pts[static_cast<size_t>(f[0])].pos, cross(pts[static_cast<size_t>(f[k])].pos, pts[static_cast<size_t>(f[k + 1])].pos));
  if (volume < 0)
    for (std::vector<int>& f : faces) std::reverse(f.begin(), f.end());
  for (const Pt& p : pts) {
    const uint32_t i = m.addPoint(p.pos);
    m.points[i].pulls = p.pulls, m.points[i].mask = p.mask;
  }
  for (size_t f = 0; f < faces.size(); ++f) {
    std::vector<uint32_t> c;
    for (int p : faces[f]) c.push_back(static_cast<uint32_t>(p));
    if (m.addFace(c) < 0) {
      why = "face " + std::to_string(f) + " would not join";
      return EditMesh();
    }
  }
  m.tidy();
  if (std::string w = m.check(); !w.empty()) {
    why = w;
    return EditMesh();
  }
  // every corner's place on the flat sheet, carried by every smoothing and every piece cut from the cage
  if (std::string w = unwrap(m, partOf, unwraps); !w.empty()) {
    why = "the unwrap: " + w;
    return EditMesh();
  }
  return m;
}

}  // namespace

Vec3 mouthMiddle(const FieldFn& field, const Skeleton& s) {
  const std::vector<Transform> rest = Pose::rest(s).world(s, Transform());
  const int eye = s.find("left_eye"), head = s.find("head");
  if (eye < 0 || head < 0) return Vec3(0);
  // from the head's middle at the eyes' height, down and forward to the lips (round the head's row 3): the
  // crease where they meet is the deepest place between their two rounds
  const Vec3 hc(0, rest[static_cast<size_t>(eye)].position.y, rest[static_cast<size_t>(head)].position.z - 0.006f);
  Vec3 best(0, 0, -kInf);
  for (float a = kMouthRow - 5; a <= kMouthRow + 5; a += 0.1f) {
    const float p = a * kDeg;
    const Vec3 hit = castOut(field, hc, Vec3(0, std::sin(p), -std::cos(p)), 0.4f, kInf);
    if (hit.z > best.z) best = hit;
  }
  return best;
}

EditMesh buildCage(const FieldFn& field, const Skeleton& s, float eyeRadius, std::string* why) {
  Builder b(field, s, eyeRadius);
  b.build();
  EditMesh m = b.finish();
  if (why) *why = b.why;
  return m;
}

EditMesh smoothOnto(const EditMesh& cage, const FieldFn& field, int levels, float out) {
  const FieldFn on = out == 0 ? field : FieldFn([&](Vec3 p) { return field(p) - out; });
  EditMesh m = cage;
  if (out != 0) press(m, on, 0.04f);
  for (int l = 0; l < levels; ++l) {
    m = m.smoothed(1);
    const float most = 0.03f / static_cast<float>(1 << l);
    press(m, on, most);
    relax(m, on, most);
  }
  return m;
}

EditMesh withoutCovered(const EditMesh& cage, const std::function<bool(Vec3)>& inside) {
  EditMesh m = cage;
  std::vector<char> covered(m.faces.size(), 0);
  for (size_t i = 0; i < m.faces.size(); ++i) {
    const EditMesh::Face& f = m.faces[i];
    if (!f.alive) continue;
    Vec3 c(0);
    for (const EditMesh::Corner& co : f.corners) c += m.points[co.point].pos;
    covered[i] = inside(c / static_cast<float>(f.corners.size()));
  }
  // a face goes when every face sharing a point with it is covered too
  std::vector<char> open(m.points.size(), 0);
  for (size_t i = 0; i < m.faces.size(); ++i)
    if (m.faces[i].alive && !covered[i])
      for (const EditMesh::Corner& co : m.faces[i].corners) open[co.point] = 1;
  for (size_t i = 0; i < m.faces.size(); ++i) {
    if (!m.faces[i].alive || !covered[i]) continue;
    bool deep = true;
    for (const EditMesh::Corner& co : m.faces[i].corners) deep = deep && !open[co.point];
    if (deep) m.faces[i].alive = false;
  }
  m.tidy();
  m.compact();
  return m;
}

namespace {
Pulls mixTwo(const Pulls& a, const Pulls& b, float t) {
  std::map<uint16_t, float> acc;
  for (int i = 0; i < 8; ++i) {
    if (a.pull[i] > 0) acc[a.bone[i]] += a.pull[i] * (1 - t);
    if (b.pull[i] > 0) acc[b.bone[i]] += b.pull[i] * t;
  }
  std::vector<std::pair<float, uint16_t>> v;
  for (auto& [bone, w] : acc) v.push_back({w, bone});
  std::sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.first != y.first ? x.first > y.first : x.second < y.second; });
  if (v.size() > 8) v.resize(8);
  float total = 0;
  for (auto& e : v) total += e.first;
  Pulls p;
  for (size_t i = 0; i < v.size() && total > 0; ++i) p.bone[i] = v[i].second, p.pull[i] = v[i].first / total;
  return p;
}
}  // namespace

void cutMesh(Mesh& m, const std::function<float(Vec3)>& g) {
  const size_t n = m.positions.size();
  std::vector<float> v(n);
  for (size_t i = 0; i < n; ++i) {
    v[i] = g(m.positions[i]);
    if (std::fabs(v[i]) < 1e-6f) v[i] = 1e-6f;
  }
  const bool skin = m.pulls.size() == n, unwrap = m.uvs.size() == n;
  std::map<std::pair<uint32_t, uint32_t>, uint32_t> made;
  auto cut = [&](uint32_t a, uint32_t b) {
    const auto key = std::make_pair(std::min(a, b), std::max(a, b));
    if (auto it = made.find(key); it != made.end()) return it->second;
    // from the end that comes first by place, so the copies of an edge across an unwrap's seam cut at one place
    const Vec3 pa = m.positions[a], pb = m.positions[b];
    if (std::make_tuple(pb.x, pb.y, pb.z) < std::make_tuple(pa.x, pa.y, pa.z)) std::swap(a, b);
    const float t = v[a] / (v[a] - v[b]);
    const uint32_t i = static_cast<uint32_t>(m.positions.size());
    m.positions.push_back(lerp(m.positions[a], m.positions[b], t));
    m.normals.push_back(normalize(lerp(m.normals[a], m.normals[b], t)));
    if (unwrap) m.uvs.push_back(lerp(m.uvs[a], m.uvs[b], t));
    if (skin) m.pulls.push_back(mixTwo(m.pulls[a], m.pulls[b], t));
    v.push_back(-1e-6f);
    made[key] = i;
    return i;
  };
  std::vector<uint32_t> kept;
  for (size_t k = 0; k + 2 < m.indices.size(); k += 3) {
    uint32_t t[3] = {m.indices[k], m.indices[k + 1], m.indices[k + 2]};
    const int in = (v[t[0]] < 0) + (v[t[1]] < 0) + (v[t[2]] < 0);
    if (in == 0) continue;
    if (in == 3) {
      kept.insert(kept.end(), t, t + 3);
      continue;
    }
    // turn the corners round (keeping their order) so the odd one is first
    const bool oddIn = in == 1;
    while ((v[t[0]] < 0) != oddIn) std::rotate(t, t + 1, t + 3);
    const uint32_t a = t[0], b = t[1], c = t[2];
    if (oddIn) {
      const uint32_t ab = cut(a, b), ac = cut(a, c);
      kept.insert(kept.end(), {a, ab, ac});
    } else {
      const uint32_t ab = cut(a, b), ac = cut(a, c);
      kept.insert(kept.end(), {ab, b, c, ab, c, ac});
    }
  }
  m.indices = std::move(kept);
  // drop the points no triangle uses
  std::vector<int> map(m.positions.size(), -1);
  Mesh out;
  for (uint32_t& i : m.indices) {
    if (map[i] < 0) {
      map[i] = static_cast<int>(out.positions.size());
      out.positions.push_back(m.positions[i]), out.normals.push_back(m.normals[i]);
      if (unwrap) out.uvs.push_back(m.uvs[i]);
      if (skin) out.pulls.push_back(m.pulls[i]);
    }
    i = static_cast<uint32_t>(map[i]);
  }
  m.positions = std::move(out.positions), m.normals = std::move(out.normals), m.uvs = std::move(out.uvs), m.pulls = std::move(out.pulls);
  m.tangents.clear();
}

void drape(EditMesh& m, const FieldFn& field, float thickness, float ease, int rounds) {
  if (ease <= 0) return;
  const size_t n = m.points.size();
  std::vector<std::vector<uint32_t>> beside(n);
  std::map<std::pair<uint32_t, uint32_t>, int> uses;
  for (const EditMesh::Face& f : m.faces) {
    if (!f.alive) continue;
    for (size_t k = 0; k < f.corners.size(); ++k) {
      const uint32_t a = f.corners[k].point, b = f.corners[(k + 1) % f.corners.size()].point;
      beside[a].push_back(b), beside[b].push_back(a);
      uses[{std::min(a, b), std::max(a, b)}] += 1;
    }
  }
  std::vector<char> rim(n, 0);
  for (const auto& [e, u] : uses)
    if (u == 1) rim[e.first] = rim[e.second] = 1;
  for (auto& b : beside) {
    std::sort(b.begin(), b.end());
    b.erase(std::unique(b.begin(), b.end()), b.end());
  }
  auto outward = [&](Vec3 p) {
    const float e = 0.0005f;
    const Vec3 g(field(p + Vec3(e, 0, 0)) - field(p - Vec3(e, 0, 0)), field(p + Vec3(0, e, 0)) - field(p - Vec3(0, e, 0)),
                 field(p + Vec3(0, 0, e)) - field(p - Vec3(0, 0, e)));
    const float l = length(g);
    return l > 1e-9f ? g / l : Vec3(0);
  };
  std::vector<Vec3> next(n);
  for (int r = 0; r < rounds; ++r) {
    for (size_t i = 0; i < n; ++i) {
      Vec3 p = m.points[i].pos;
      next[i] = p;
      if (rim[i] || beside[i].empty() || !m.points[i].alive) continue;
      Vec3 mid(0);
      for (uint32_t j : beside[i]) mid += m.points[j].pos;
      mid = mid / static_cast<float>(beside[i].size());
      const Vec3 out = outward(p);
      p += out * (dot(mid - p, out) * 0.5f);
      // back between the skin grown `thickness` and `ease` more (the field is near a true distance there)
      const float d = field(p) - thickness;
      if (d < 0 || d > ease) p -= outward(p) * (d - std::clamp(d, 0.0f, ease));
      next[i] = p;
    }
    for (size_t i = 0; i < n; ++i) m.points[i].pos = next[i];
  }
}

Mesh clothOver(const EditMesh& cage, const FieldFn& field, const std::function<float(Vec3)>& cover, float thickness, int levels, float ease) {
  // the faces with a point under the cover: one face more than it needs all round, for the cut
  EditMesh shell;
  std::vector<int> made(cage.points.size(), -1);
  for (const EditMesh::Face& f : cage.faces) {
    if (!f.alive) continue;
    bool touches = false;
    for (const EditMesh::Corner& co : f.corners) touches = touches || cover(cage.points[co.point].pos) < 0;
    if (!touches) continue;
    std::vector<uint32_t> ids;
    for (const EditMesh::Corner& co : f.corners) {
      if (made[co.point] < 0) {
        made[co.point] = static_cast<int>(shell.addPoint(cage.points[co.point].pos));
        shell.points[static_cast<size_t>(made[co.point])].pulls = cage.points[co.point].pulls;
        shell.points[static_cast<size_t>(made[co.point])].mask = 1;
      }
      ids.push_back(static_cast<uint32_t>(made[co.point]));
    }
    // each corner keeps its place on the cage's unwrap
    if (const int g = shell.addFace(ids); g >= 0)
      for (size_t k = 0; k < f.corners.size(); ++k) shell.faces[static_cast<size_t>(g)].corners[k].uv = f.corners[k].uv;
  }
  Mesh m;
  if (shell.faceCount() == 0) return m;
  EditMesh hung = smoothOnto(shell, field, levels, thickness);
  drape(hung, field, thickness, ease);
  m = hung.toMesh();
  cutMesh(m, cover);
  // the hems: each edge round an opening turned in toward the skin, as a face of its own (so it shades apart).
  // Openings are found point to point (an unwrap's seam keeps two vertices at a point, and is no opening).
  const std::vector<uint32_t> place = m.places();
  std::map<std::pair<uint32_t, uint32_t>, int> uses;
  for (size_t k = 0; k + 2 < m.indices.size(); k += 3)
    for (int e = 0; e < 3; ++e) {
      const uint32_t a = place[m.indices[k + e]], b = place[m.indices[k + (e + 1) % 3]];
      uses[{std::min(a, b), std::max(a, b)}] += 1;
    }
  std::map<uint32_t, std::pair<uint32_t, uint32_t>> turned;  // a point on the rim -> its copy, and the point in under it
  auto rim = [&](uint32_t p) {
    if (auto it = turned.find(p); it != turned.end()) return it->second;
    const Vec3 at = m.positions[p], n = m.normals[p];
    const uint32_t c = m.addVertex(at, n, m.uvs.empty() ? Vec2() : m.uvs[p]);
    const uint32_t d = m.addVertex(at - n * (thickness * 0.9f), -n, m.uvs.empty() ? Vec2() : m.uvs[p]);
    if (!m.pulls.empty()) m.pulls.push_back(m.pulls[p]), m.pulls.push_back(m.pulls[p]);
    turned[p] = {c, d};
    return turned[p];
  };
  const size_t triangles = m.indices.size();
  for (size_t k = 0; k + 2 < triangles; k += 3)
    for (int e = 0; e < 3; ++e) {
      const uint32_t a = m.indices[k + e], b = m.indices[k + (e + 1) % 3];
      if (uses[{std::min(place[a], place[b]), std::max(place[a], place[b])}] != 1) continue;
      const auto [a1, a2] = rim(a);
      const auto [b1, b2] = rim(b);
      m.addQuad(b1, a1, a2, b2);
    }
  // the cloth's own points shade as one across its seams; each hem's points among themselves
  std::vector<uint32_t> together = m.places();
  std::map<uint32_t, uint32_t> hemAt;  // a place's first hem point
  for (size_t i = place.size(); i < together.size(); ++i)
    if (together[i] < place.size()) together[i] = hemAt.emplace(together[i], static_cast<uint32_t>(i)).first->second;
  m.computeNormals(together);
  return m;
}

}  // namespace loop::anim
