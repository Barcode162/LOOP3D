#include "engine/anim/body.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <unordered_map>

#include "engine/anim/cage.h"
#include "engine/anim/clip.h"
#include "engine/anim/face.h"
#include "engine/anim/skeleton.h"
#include "engine/anim/skin.h"
#include "engine/geometry/field.h"
#include "engine/geometry/refine.h"
#include "engine/geometry/simplify.h"

namespace loop::anim {

namespace {

// ---------------------------------------------------------------- the flesh as a field
// One piece made ready: its frame (y along it, z toward the front, or up where it runs front to back),
// and the box it can matter in.
struct Piece {
  Vec3 a, x, y, z;
  float len, ra, rb, wide, deep, blend, shrink;
  bool carve;
  // a skull grown by its flesh's depth (Flesh::skull): its bone's field, and the skull for the depths
  std::function<float(Vec3)> bone;
  std::shared_ptr<const Skull> skull;
  AABB box;   // where it is exact
  AABB tight; // the piece itself
};

Piece ready(const Flesh& f);
std::function<float(Vec3)> fieldOf(const std::vector<Flesh>& flesh, float out = 0);
AABB tightOf(const std::vector<Flesh>& flesh);

Piece ready(const Flesh& f) {
  Piece p;
  if (f.skull) {
    // a skull: one piece the size of its bones and the thickest flesh over them, its field the bone's grown
    // out by the flesh's depth there
    float most = f.skull->scalp;
    for (const Depth& d : f.skull->depths) most = std::max(most, d.depth);
    p.skull = f.skull, p.bone = fieldOf(f.skull->parts, most + std::max(f.blend, 0.0f) + 0.005f);
    p.tight = tightOf(f.skull->parts);
    p.tight = AABB(p.tight.lo - Vec3(most), p.tight.hi + Vec3(most));
    p.a = p.tight.center(), p.x = Vec3(1, 0, 0), p.y = Vec3(0, 1, 0), p.z = Vec3(0, 0, -1);
    p.len = 0, p.ra = p.rb = 0.03f, p.wide = p.deep = p.shrink = 1;
    p.blend = std::max(f.blend, 0.0f), p.carve = false;
    p.box = AABB(p.tight.lo - Vec3(p.blend + 0.002f), p.tight.hi + Vec3(p.blend + 0.002f));
    return p;
  }
  p.a = f.a, p.ra = std::max(f.ra, 1e-4f), p.rb = std::max(f.rb, 1e-4f), p.wide = std::max(f.wide, 0.05f), p.deep = std::max(f.deep, 0.05f);
  p.blend = std::max(f.blend, 0.0f), p.carve = f.carve;
  Vec3 d = f.b - f.a;
  p.len = length(d);
  p.y = p.len > 1e-6f ? d / p.len : Vec3(0, 1, 0);
  Vec3 front(0, 0, -1);
  Vec3 z = front - p.y * dot(front, p.y);
  if (lengthSq(z) < 0.04f) z = Vec3(0, 1, 0) - p.y * p.y.y;
  p.z = normalize(z);
  p.x = cross(p.y, p.z);
  p.shrink = std::min({1.0f, p.wide, p.deep});
  const float r = std::max(p.ra, p.rb) * std::max({1.0f, p.wide, p.deep});
  p.tight = AABB(vmin(f.a, f.b) - Vec3(r), vmax(f.a, f.b) + Vec3(r));
  p.box = AABB(p.tight.lo - Vec3(p.blend + 0.002f), p.tight.hi + Vec3(p.blend + 0.002f));
  return p;
}

// How far out from a piece a blend of `blend` still changes the field (beyond it, leaving the piece out is
// exact): its distance is squashed (never more than the true one, by as much as its stretch over its least
// stretch), so a blend reaches that much further out than its size
float reachOf(const Piece& p, float blend) { return blend * std::max({1.0f, p.wide, p.deep}) / p.shrink + 0.002f; }

// Every piece looked at as far out as any blend near it moves the skin: its own blend's reach, and the widest
// blend of the pieces after it nearby (a later piece melts into the field made so far over its own blend `k`,
// so that field counts wherever it is within `k` of the later piece, this piece's share in it too); a box cut
// shorter leaves a seam in the skin along its side
void widenBoxes(std::vector<Piece>& pieces) {
  std::vector<float> need(pieces.size(), 0);
  for (size_t i = 0; i < pieces.size(); ++i)
    for (size_t j = i + 1; j < pieces.size(); ++j)
      if (pieces[j].blend > need[i] && pieces[i].box.overlaps(pieces[j].box)) need[i] = pieces[j].blend;
  // (a piece's own blend is still cut at its own size: counting its squash there too fattens the web of the
  // thumb, whose cage was laid for the cut one, until two of its points fold onto one place; so a squashed
  // piece with a wide blend can still leave a faint seam, and the face's pieces are kept round where they blend
  // wide. The thumb's blend went from 1.2 to 1 cm with this change, for the same reason; at 8 mm its cage folds)
  for (size_t i = 0; i < pieces.size(); ++i) {
    Piece& p = pieces[i];
    float r = std::max(p.blend + 0.002f, reachOf(p, need[i]));
    p.box = AABB(p.tight.lo - Vec3(r), p.tight.hi + Vec3(r));
  }
}

float boxDistance(const AABB& b, Vec3 p) {
  Vec3 q = vmax(b.lo - p, vmax(p - b.hi, Vec3(0)));
  return length(q);
}

// the piece's distance (in its own squashed space, times its least stretch: never more than the true one)
float pieceDistance(const Piece& p, Vec3 w) {
  if (p.skull) return p.bone(w) - p.skull->depthAt(w);
  Vec3 d = w - p.a;
  float qx = dot(d, p.x) / p.wide, qy = dot(d, p.y), qz = dot(d, p.z) / p.deep;
  float r = std::sqrt(qx * qx + qz * qz);
  float r1 = p.ra, r2 = p.rb, h = p.len;
  float out;
  if (h <= std::fabs(r1 - r2) + 1e-5f) {
    // too short to be a cone: the bigger end's ball
    out = r1 >= r2 ? std::sqrt(r * r + qy * qy) - r1 : std::sqrt(r * r + (qy - h) * (qy - h)) - r2;
  } else {
    // a round cone (Inigo Quilez): two balls and the cone that touches both
    float b = (r1 - r2) / h, a = std::sqrt(1 - b * b);
    float k = -b * r + a * qy;
    if (k < 0) out = std::sqrt(r * r + qy * qy) - r1;
    else if (k > a * h) out = std::sqrt(r * r + (qy - h) * (qy - h)) - r2;
    else out = r * a + qy * b - r1;
  }
  return out * p.shrink;
}

float smin(float a, float b, float k) {
  if (k <= 0) return std::min(a, b);
  float h = std::max(k - std::fabs(a - b), 0.0f) / k;
  return std::min(a, b) - h * h * k * 0.25f;
}

// The pieces in order, with a grid of buckets so a point only looks at the pieces near it.
class Field {
 public:
  // `out`: how far outside the pieces the field must stay true (a skull's, as far as the flesh over it is thick)
  explicit Field(const std::vector<Flesh>& flesh, float out = 0) {
    for (const Flesh& f : flesh) pieces_.push_back(ready(f));
    widenBoxes(pieces_);
    if (out > 0)
      for (Piece& p : pieces_) p.box = AABB(p.box.lo - Vec3(out / p.shrink), p.box.hi + Vec3(out / p.shrink));
    for (const Piece& p : pieces_) box_.grow(p.box);
    if (!box_.valid()) return;
    Vec3 e = box_.extent();
    n_[0] = std::max(1, static_cast<int>(std::ceil(e.x / kCell))), n_[1] = std::max(1, static_cast<int>(std::ceil(e.y / kCell))),
    n_[2] = std::max(1, static_cast<int>(std::ceil(e.z / kCell)));
    buckets_.resize(static_cast<size_t>(n_[0]) * n_[1] * n_[2]);
    for (size_t i = 0; i < pieces_.size(); ++i) {
      int lo[3], hi[3];
      for (int c = 0; c < 3; ++c) {
        lo[c] = std::clamp(static_cast<int>((pieces_[i].box.lo[c] - box_.lo[c]) / kCell), 0, n_[c] - 1);
        hi[c] = std::clamp(static_cast<int>((pieces_[i].box.hi[c] - box_.lo[c]) / kCell), 0, n_[c] - 1);
      }
      for (int k = lo[2]; k <= hi[2]; ++k)
        for (int j = lo[1]; j <= hi[1]; ++j)
          for (int ii = lo[0]; ii <= hi[0]; ++ii) buckets_[static_cast<size_t>((k * n_[1] + j) * n_[0] + ii)].push_back(static_cast<int>(i));
    }
  }
  const AABB& box() const { return box_; }
  float operator()(Vec3 p) const {
    if (pieces_.empty()) return kInf;
    int c[3];
    bool inside = box_.valid();
    for (int a = 0; a < 3 && inside; ++a) {
      c[a] = static_cast<int>((p[a] - box_.lo[a]) / kCell);
      inside = c[a] >= 0 && c[a] < n_[a];
    }
    if (!inside) {
      // far from everything: how far from the nearest piece's box (never more than the truth)
      float d = kInf;
      for (const Piece& q : pieces_)
        if (!q.carve) d = std::min(d, boxDistance(q.tight, p));
      return d;
    }
    const std::vector<int>& near = buckets_[static_cast<size_t>((c[2] * n_[1] + c[1]) * n_[0] + c[0])];
    float d = kInf;
    for (int i : near) {
      const Piece& q = pieces_[static_cast<size_t>(i)];
      if (p.x < q.box.lo.x || p.y < q.box.lo.y || p.z < q.box.lo.z || p.x > q.box.hi.x || p.y > q.box.hi.y || p.z > q.box.hi.z) continue;
      float di = pieceDistance(q, p);
      if (q.carve) d = -smin(-d, di, q.blend);
      else d = d == kInf ? di : smin(d, di, q.blend);
    }
    if (d == kInf) {
      // in a bucket, but outside every piece's reach there
      for (const Piece& q : pieces_)
        if (!q.carve) d = std::min(d, boxDistance(q.tight, p));
    }
    return d;
  }

 private:
  static constexpr float kCell = 0.05f;
  std::vector<Piece> pieces_;
  AABB box_;
  int n_[3] = {1, 1, 1};
  std::vector<std::vector<int>> buckets_;
};

std::function<float(Vec3)> fieldOf(const std::vector<Flesh>& flesh, float out) {
  auto f = std::make_shared<Field>(flesh, out);
  return [f](Vec3 p) { return (*f)(p); };
}
AABB tightOf(const std::vector<Flesh>& flesh) {
  AABB box;
  for (const Flesh& f : flesh)
    if (!f.carve) box.grow(ready(f).tight);
  return box;
}

// How far outside a layer's covers a point is (below 0 inside).
float coverField(const std::vector<Cover>& covers, Vec3 p) {
  float d = kInf;
  for (const Cover& c : covers) {
    Vec3 ab = c.b - c.a;
    float len = length(ab);
    if (len < 1e-6f) continue;
    Vec3 y = ab / len;
    float s = dot(p - c.a, y);
    float r = length((p - c.a) - y * s);
    float side = r - c.reach, ends = std::max(-s, s - len);
    float di = side > 0 && ends > 0 ? std::sqrt(side * side + ends * ends) : std::max(side, ends);
    d = std::min(d, di);
  }
  return d;
}

// Drops the points no triangle uses.
void compact(Mesh& m) {
  std::vector<int> map(m.positions.size(), -1);
  Mesh out;
  for (uint32_t& i : m.indices) {
    if (map[i] < 0) {
      map[i] = static_cast<int>(out.positions.size());
      out.positions.push_back(m.positions[i]);
      out.normals.push_back(m.normals[i]);
    }
    i = static_cast<uint32_t>(map[i]);
  }
  m.positions = std::move(out.positions), m.normals = std::move(out.normals);
}

void simplifyTo(Mesh& m, int triangles, float most) {
  if (triangles <= 0 || m.triangleCount() <= static_cast<size_t>(triangles)) return;
  SimplifyResult r = simplify(m.positions, m.indices, static_cast<size_t>(triangles), {}, most);
  m.indices = std::move(r.indices);
  compact(m);
}

// Pictures laid round the body (metres round a fifteen-centimetre limb, metres up), and tangents for them.
void finish(Mesh& m) {
  m.uvs.resize(m.positions.size());
  for (size_t i = 0; i < m.positions.size(); ++i) {
    Vec3 p = m.positions[i];
    m.uvs[i] = Vec2(std::atan2(p.x, p.z) * 0.15f, p.y);
  }
  m.computeTangents();
}

// ---------------------------------------------------------------- the pulls, from the flesh
float segmentDistance(Vec3 p, Vec3 a, Vec3 b) {
  const Vec3 ab = b - a;
  const float t = lengthSq(ab) > 1e-10f ? std::clamp(dot(p - a, ab) / lengthSq(ab), 0.0f, 1.0f) : 0.0f;
  return length(p - (a + ab * t));
}

class FleshPulls {
 public:
  FleshPulls(const std::vector<Flesh>& flesh, const Skeleton& s) {
    const std::vector<Transform> rest = Pose::rest(s).world(s, Transform());
    seg_.resize(s.bones.size());
    std::vector<char> candidate(s.bones.size(), 0);
    for (size_t i = 0; i < s.bones.size(); ++i) {
      const Bone& b = s.bones[i];
      seg_[i] = {rest[i].position, rest[i].apply({0, b.length, 0})};
      // the bones a piece can take as its own without naming them: not the root or the prop, and not an
      // eye (only the eyeball goes with an eye)
      candidate[i] = b.length > 1e-4f && b.ring != 2 && b.name != "root" && b.name != "prop" && b.name.find("eye") == std::string::npos;
    }
    for (const Flesh& f : flesh) {
      if (f.carve) continue;
      pieces_.push_back(ready(f));
      bones_.emplace_back();
      for (const std::string& n : f.bones)
        if (int b = s.find(n); b >= 0) bones_.back().push_back(b);
      if (!f.bones.empty()) continue;
      // the bones that run inside it: three of five points along the bone well within it
      const Piece& p = pieces_.back();
      const float deep = -0.25f * std::min(p.ra, p.rb) * p.shrink;
      for (size_t i = 0; i < s.bones.size(); ++i) {
        if (!candidate[i]) continue;
        int in = 0;
        for (int k = 0; k < 5; ++k) in += pieceDistance(p, seg_[i].first + (seg_[i].second - seg_[i].first) * (k / 4.0f)) < deep;
        if (in >= 3) bones_.back().push_back(static_cast<int>(i));
      }
    }
    // a piece no bone runs in takes the bones of the pieces its middle lies in (twice: an ear on a cheek on the head)
    for (int pass = 0; pass < 2; ++pass)
      for (size_t i = 0; i < pieces_.size(); ++i) {
        if (!bones_[i].empty()) continue;
        const Vec3 mid = pieces_[i].a + pieces_[i].y * (pieces_[i].len * 0.5f);
        for (size_t j = 0; j < pieces_.size(); ++j)
          if (j != i && !bones_[j].empty() && pieceDistance(pieces_[j], mid) < 0)
            for (int b : bones_[j])
              if (std::find(bones_[i].begin(), bones_[i].end(), b) == bones_[i].end()) bones_[i].push_back(b);
      }
    for (size_t i = 0; i < pieces_.size(); ++i) {
      if (!bones_[i].empty()) continue;
      // still none: the nearest bone to its middle
      const Vec3 mid = pieces_[i].a + pieces_[i].y * (pieces_[i].len * 0.5f);
      int best = -1;
      float near = kInf;
      for (size_t b = 0; b < s.bones.size(); ++b)
        if (candidate[b] && segmentDistance(mid, seg_[b].first, seg_[b].second) < near) near = segmentDistance(mid, seg_[b].first, seg_[b].second), best = static_cast<int>(b);
      if (best >= 0) bones_[i].push_back(best);
    }
    for (const std::vector<int>& b : bones_) {
      shortest_.push_back(kInf);
      for (int k : b) shortest_.back() = std::min(shortest_.back(), s.bones[static_cast<size_t>(k)].length);
    }
  }

  void weigh(Mesh& m) const {
    m.pulls.assign(m.positions.size(), Pulls());
    std::vector<float> d(pieces_.size());
    std::vector<std::pair<int, float>> got;
    for (size_t v = 0; v < m.positions.size(); ++v) {
      const Vec3 x = m.positions[v];
      float least = kInf;
      for (size_t i = 0; i < pieces_.size(); ++i) {
        const Piece& p = pieces_[i];
        d[i] = boxDistance(p.box, x) > 0.03f ? kInf : pieceDistance(p, x);
        least = std::min(least, d[i]);
      }
      if (least == kInf)
        for (size_t i = 0; i < pieces_.size(); ++i) least = std::min(least, d[i] = pieceDistance(pieces_[i], x));
      got.clear();
      for (size_t i = 0; i < pieces_.size(); ++i) {
        const Piece& p = pieces_[i];
        if (d[i] == kInf || bones_[i].empty()) continue;
        // on the piece it is nearest, and fading out over the piece's own blend
        const float on = 1 - smoothstep(0.0f, std::max(0.6f * p.blend, 0.005f), d[i] - least);
        if (on <= 1e-3f) continue;
        // within the piece, its bones: the nearest most, the others fading over a third of its thickness, or
        // of its shortest bone's length where its bones are short (the back's four in a wide trunk)
        const float soft = std::max(0.004f, std::min(0.35f * (p.ra + p.rb) * 0.5f, 0.3f * shortest_[i]));
        float nearest = kInf;
        for (int b : bones_[i]) nearest = std::min(nearest, segmentDistance(x, seg_[static_cast<size_t>(b)].first, seg_[static_cast<size_t>(b)].second));
        float sum = 0;
        const size_t from = got.size();
        for (int b : bones_[i]) {
          const float w = std::exp(-(segmentDistance(x, seg_[static_cast<size_t>(b)].first, seg_[static_cast<size_t>(b)].second) - nearest) / soft);
          got.push_back({b, w}), sum += w;
        }
        for (size_t k = from; k < got.size(); ++k) got[k].second *= on / sum;
      }
      // the same bone from several pieces is one pull; then the four strongest, summing to one
      std::sort(got.begin(), got.end());
      std::vector<std::pair<int, float>> merged;
      for (auto& g : got)
        if (!merged.empty() && merged.back().first == g.first) merged.back().second += g.second;
        else merged.push_back(g);
      std::sort(merged.begin(), merged.end(), [](auto& a, auto& b) { return a.second > b.second; });
      if (merged.size() > 4) merged.resize(4);
      float total = 0;
      for (auto& g : merged) total += g.second;
      Pulls& pl = m.pulls[v];
      int k = 0;
      for (auto& g : merged)
        if (total > 0 && g.second / total >= 0.02f) pl.bone[k] = static_cast<uint16_t>(g.first), pl.pull[k++] = g.second;
      float kept = 0;
      for (int j = 0; j < k; ++j) kept += pl.pull[j];
      for (int j = 0; j < k; ++j) pl.pull[j] /= kept;
    }
  }

 private:
  std::vector<Piece> pieces_;
  std::vector<std::vector<int>> bones_;  // each piece's
  std::vector<float> shortest_;          // and the shortest of them
  std::vector<std::pair<Vec3, Vec3>> seg_;  // each bone, from its start to its tip, as it rests
};

}  // namespace

void weighByFlesh(Mesh& mesh, const std::vector<Flesh>& flesh, const Skeleton& s) { FleshPulls(flesh, s).weigh(mesh); }

float fleshField(const std::vector<Flesh>& flesh, Vec3 p) { return Field(flesh)(p); }

std::function<float(Vec3)> boneField(const Skull& skull) { return fieldOf(skull.parts, 0.03f); }
std::function<float(Vec3)> fleshFieldOf(const std::vector<Flesh>& flesh) { return fieldOf(flesh); }

Mesh skullMesh(const Skull& skull, float cell, int triangles) {
  AABB box;
  for (const Flesh& g : skull.parts)
    if (!g.carve) box.grow(ready(g).tight);
  if (!box.valid()) return {};
  box = AABB(box.lo - Vec3(0.004f), box.hi + Vec3(0.004f));
  FieldOptions o;
  o.cell = cell;
  Mesh m = meshField(boneField(skull), box, o);
  simplifyTo(m, triangles, kInf);
  return m;
}

Skull wholeSkull(const BodySpec& spec) {
  Skull all;
  bool first = true;
  auto take = [&](const Skull& s) {
    if (first) all.depths = s.depths, all.scalp = s.scalp, all.reach = s.reach, first = false;
    all.parts.insert(all.parts.end(), s.parts.begin(), s.parts.end());
  };
  for (const Flesh& f : spec.flesh)
    if (f.skull) take(*f.skull);
  for (const auto& s : spec.skulls) take(*s);
  return all;
}

float Skull::depthAt(Vec3 p) const {
  // each landmark's depth, weighed by nearness (a bell `reach` wide), over the scalp's at a little weight
  float sum = scalp * 0.02f, weight = 0.02f;
  for (const Depth& d : depths) {
    const float r = d.reach > 0 ? d.reach : reach;
    const float q = lengthSq(p - d.at) / (r * r);
    if (q > 9) continue;
    const float w = d.strength * std::exp(-q);
    sum += w * d.depth, weight += w;
  }
  return sum / weight;
}

namespace {
// The standard human's body the way a modeller makes one (anim/cage.h): the cage cast onto the sculpt, smoothed
// and pressed onto it; clothes from the cage's faces under each layer's covers, pressed onto the skin grown by
// their thickness, with a hem; the skin left out deep under them. Nothing when the skeleton is not the human's.
// The flesh as the cage reads it: the carved pieces left out, read on the left side only, so the two sides come
// out mirror images to the last digit (melting the pieces in order is not quite the same from the right), with
// a ball round each eyeball (the layer named "eyes") for the lids' shell just over it.
struct BodyField {
  Field sculpt;
  std::vector<Vec3> eyes;
  float eyeR = 0;
  BodyField(const BodySpec& spec, const Skeleton& s) : sculpt(solid(spec)) {
    for (const Layer& l : spec.layers)
      if (l.name == "eyes" && !l.flesh.empty()) eyeR = l.flesh[0].ra;
    const std::vector<Transform> rest = Pose::rest(s).world(s, Transform());
    for (const char* n : {"left_eye", "right_eye"})
      if (int b = s.find(n); b >= 0) eyes.push_back(rest[static_cast<size_t>(b)].position);
  }
  float operator()(Vec3 p) const {
    p.x = -std::fabs(p.x);
    float d = sculpt(p);
    if (eyeR > 0)
      for (Vec3 e : eyes) d = smin(d, length(p - e) - (eyeR + 0.0025f), 0.002f);
    return d;
  }
  static std::vector<Flesh> solid(const BodySpec& spec) {
    std::vector<Flesh> out;
    for (const Flesh& f : spec.flesh)
      if (!f.carve) out.push_back(f);
    return out;
  }
};

std::vector<BodyPart> cageBody(const BodySpec& spec, const Skeleton& s, std::string* why) {
  const BodyField body(spec, s);
  const float eyeR = body.eyeR;
  const FieldFn field = [&](Vec3 p) { return body(p); };
  const EditMesh cage = buildCage(field, s, eyeR, why);
  if (cage.faceCount() == 0) return {};
  // as many smoothings as the skin's triangles allow (each makes four faces of one)
  auto levelsFor = [&](size_t faces, int triangles) {
    int l = 1;
    while (l < 3 && faces * 2 * (size_t(1) << (2 * (l + 1))) <= static_cast<size_t>(triangles)) ++l;
    return l;
  };
  std::vector<const Layer*> hiding;
  for (const Layer& l : spec.layers)
    if (l.hides && !l.covers.empty()) hiding.push_back(&l);  // a layer of its own shape hides what its covers say
  auto under = [&](Vec3 p) {
    for (const Layer* l : hiding)
      if (coverField(l->covers, p) < 0) return true;
    return false;
  };
  std::vector<BodyPart> parts;
  {
    const EditMesh seen = withoutCovered(cage, under);
    Mesh m = smoothOnto(seen, field, levelsFor(seen.faceCount(), spec.triangles)).toMesh();
    // the face as a high-poly head: more triangles only where its shape has detail (the nose, the lips, the
    // lids, the ears), each new point on the sculpt (geometry/refine.h)
    if (int n2 = s.find("neck_2"); n2 >= 0) {
      const float from = Pose::rest(s).world(s, Transform())[static_cast<size_t>(n2)].position.y - 0.02f;
      RefineOptions ro;
      ro.tolerance = 1e-4f, ro.rounds = 3, ro.mostTriangles = static_cast<size_t>(spec.triangles) * 2;
      // where the lids and the lips meet it stays as the cage made it: round the line where the lips touch,
      // and each eye's corners (kLidEdge, face.h)
      const std::vector<Transform> rest = Pose::rest(s).world(s, Transform());
      const Vec3 mouth = mouthMiddle(field, s);
      std::vector<Vec3> corners;
      for (const char* e : {"left_eye", "right_eye"})
        if (const int b = s.find(e); b >= 0) {
          const Vec3 c = rest[static_cast<size_t>(b)].position;
          const float out = c.x < 0 ? -1.0f : 1.0f, r = 0.0133f;
          for (int k : {3, 7}) {
            const float x = kLidEdge[k][0] * 1e-3f, y = kLidEdge[k][1] * 1e-3f;
            corners.push_back(c + Vec3(out * x, y, -std::sqrt(std::max(0.0f, r * r - x * x - y * y))));
          }
        }
      auto toSegment = [](Vec3 p, Vec3 a, Vec3 b) {
        const Vec3 ab = b - a;
        const float t = std::clamp(dot(p - a, ab) / std::max(lengthSq(ab), 1e-12f), 0.0f, 1.0f);
        return length(p - (a + ab * t));
      };
      const Vec3 lipL = mouth + Vec3(-0.026f, 0, 0.014f), lipR = mouth + Vec3(0.026f, 0, 0.014f);
      // (not under the hair or a collar: no one sees it)
      refineOnto(m, field, [&](Vec3 p) {
        if (p.y <= from) return false;
        for (const Layer* l : hiding)
          if (coverField(l->covers, p) < 0.004f) return false;
        return true;
      }, [&](Vec3 p) {
        if (std::min(toSegment(p, lipL, mouth), toSegment(p, mouth, lipR)) < 0.004f) return true;
        // the lips' lining, rolling in behind them
        if (std::fabs(p.x) < 0.03f && std::fabs(p.y - mouth.y) < 0.012f && p.z > mouth.z + 0.003f && p.z < mouth.z + 0.04f) return true;
        for (Vec3 c : corners)
          if (length(p - c) < 0.004f) return true;
        return false;
      }, ro);
    }
    m.computeTangents();  // on the cage's own unwrap (anim/cage.h)
    parts.push_back({"skin", std::move(m)});
  }
  for (const Layer& l : spec.layers) {
    Mesh m;
    if (l.name == "eyes" && eyeR > 0) {
      // the face's own parts (anim/face.h): the eyes as a modeller makes them, and with them the lashes, the
      // teeth, the gums and the tongue
      FaceSpec fs;
      fs.eyeRadius = eyeR;
      std::vector<BodyPart> face = makeFace(s, field, fs);
      if (!face.empty()) {
        for (BodyPart& p : face) parts.push_back(std::move(p));
        continue;
      }
    }
    if (!l.flesh.empty()) {
      // its own shape (the eyes): as before, from its own flesh
      const Field own(l.flesh);
      FieldOptions fo;
      fo.cell = spec.cell;
      m = meshField([&](Vec3 p) { return own(p); }, own.box(), fo);
      simplifyTo(m, l.triangles, spec.cell * 0.3f);
      FleshPulls(l.flesh, s).weigh(m);
      finish(m);
    } else {
      size_t under = 0;
      for (const EditMesh::Face& f : cage.faces)
        if (f.alive && coverField(l.covers, cage.points[f.corners[0].point].pos) < 0) ++under;
      if (under == 0) continue;
      m = clothOver(cage, field, [&](Vec3 p) { return coverField(l.covers, p); }, l.thickness, levelsFor(under, l.triangles), l.ease);
      m.computeTangents();  // on the cage's own unwrap, as the skin
    }
    parts.push_back({l.name, std::move(m)});
    if (l.groom.on)
      if (const int hb = s.find("head"); hb >= 0) {
        Pulls pl;
        pl.bone[0] = static_cast<uint16_t>(hb), pl.pull[0] = 1;
        const Vec3 hc = Pose::rest(s).world(s, Transform())[static_cast<size_t>(hb)].position + Vec3(0, 0.075f, 0);
        Mesh st = growHair(l.groom, field, [&](Vec3 p) { return coverField(l.covers, p); }, hc, pl);
        if (st.triangleCount() > 0) parts.push_back({"strands", std::move(st)});
      }
  }
  return parts;
}
}  // namespace

std::string cageProblem(const BodySpec& spec, const Skeleton& s) {
  std::string why;
  if (cageBody(spec, s, &why).empty() && why.empty()) why = "no cage";
  return why;
}

std::vector<BodyPart> makeBody(const BodySpec& spec, const Skeleton& s) {
  std::vector<BodyPart> parts;
  const Field body(spec.flesh);
  if (!body.box().valid()) return parts;
  if (std::vector<BodyPart> caged = cageBody(spec, s, nullptr); !caged.empty()) return caged;
  FieldOptions fo;
  fo.cell = spec.cell;
  // every point pulled by the bones of the flesh it lies on; clothes as the skin under them
  const FleshPulls pulls(spec.flesh, s);
  auto weighed = [&](Mesh& m, const FleshPulls& by) {
    by.weigh(m);
    finish(m);
  };

  // ---- the skin, without what a hiding layer keeps out of sight: a little way in under each hem it stops
  {
    std::vector<const Layer*> hiding;
    for (const Layer& l : spec.layers)
      if (l.hides && !l.covers.empty()) hiding.push_back(&l);  // a layer of its own shape hides what its covers say
    auto under = [&](Vec3 p) {
      float d = kInf;
      for (const Layer* l : hiding) d = std::min(d, coverField(l->covers, p));
      return d;
    };
    Mesh m = meshField([&](Vec3 p) { return std::max(body(p), -(under(p) + 0.006f)); }, body.box(), fo);
    simplifyTo(m, spec.triangles, spec.cell * 0.3f);
    weighed(m, pulls);
    parts.push_back({"skin", std::move(m)});
  }
  // ---- what it wears (a coarser grid than the skin's: cloth has no fingers)
  for (const Layer& l : spec.layers) {
    Mesh m;
    FieldOptions lo = fo;
    if (!l.flesh.empty()) {
      const Field own(l.flesh);
      m = meshField([&](Vec3 p) { return own(p); }, own.box(), lo);
    } else {
      const float t = l.thickness;
      lo.cell = l.cell > 0 ? l.cell : spec.cell * 2;
      AABB box(body.box().lo - Vec3(t), body.box().hi + Vec3(t));
      m = meshField([&](Vec3 p) { return std::max(body(p) - t, coverField(l.covers, p)); }, box, lo);
    }
    simplifyTo(m, l.triangles, std::min(lo.cell * 0.3f, l.thickness * 0.4f));
    // cloth turns sharply at its hems, where the field's slope says little: its shading from its own faces
    if (l.flesh.empty()) m.computeNormals();
    if (l.flesh.empty()) weighed(m, pulls);
    else weighed(m, FleshPulls(l.flesh, s));
    parts.push_back({l.name, std::move(m)});
  }
  return parts;
}

// ---------------------------------------------------------------- the rig

namespace {
Quat delta(const Transform& now, const Transform& rest) { return now.rotation * rest.rotation.conjugate(); }

// Shares `amount` between parts, each by its weight times its room (the most it can take that way), none
// past its room; what one cannot take goes to the others.
void shareOut(float amount, const float* weight, const float* room, float* got, int n) {
  for (int i = 0; i < n; ++i) got[i] = 0;
  float left = amount;
  for (int pass = 0; pass < 3 && std::fabs(left) > 1e-5f; ++pass) {
    float total = 0;
    for (int i = 0; i < n; ++i)
      if (std::fabs(room[i] - got[i]) > 1e-5f) total += weight[i] * std::fabs(room[i]);
    if (total < 1e-6f) break;
    const float now = left;
    for (int i = 0; i < n; ++i) {
      if (std::fabs(room[i] - got[i]) <= 1e-5f) continue;
      float give = now * weight[i] * std::fabs(room[i]) / total;
      const float most = room[i] - got[i];
      give = most >= 0 ? std::clamp(give, 0.0f, most) : std::clamp(give, most, 0.0f);
      got[i] += give, left -= give;
    }
  }
}
// The most a chain can turn one way (k: bend, side, twist; `sign` which way).
float roomOf(const Skeleton& s, const std::vector<int>& chain, int k, float sign) {
  float r = 0;
  for (int b : chain) r += sign >= 0 ? std::max(0.0f, s.bones[static_cast<size_t>(b)].hi[k]) : std::min(0.0f, s.bones[static_cast<size_t>(b)].lo[k]);
  return r;
}
}  // namespace

bool Rig::bind(const Skeleton& body, const Skeleton& walker, float scale) {
  body_ = &body, walker_ = &walker, scale_ = scale;
  pelvis_ = walker.find("pelvis"), chest_ = walker.find("chest"), walkerHead_ = walker.find("head");
  if (pelvis_ < 0 || chest_ < 0 || walkerHead_ < 0) return false;
  for (int side = 0; side < 2; ++side) {
    const std::string w = side == 0 ? "right " : "left ";
    const char* a[3] = {"shoulder", "elbow", "wrist"};
    const char* l[3] = {"hip", "knee", "ankle"};
    for (int i = 0; i < 3; ++i) {
      arm_[side][i] = walker.find(w + a[i]), leg_[side][i] = walker.find(w + l[i]);
      if (arm_[side][i] < 0 || leg_[side][i] < 0) return false;
    }
  }
  Pose rest = Pose::rest(body);
  restWorld_ = rest.world(body, Transform());
  restLocal_ = rest.local;
  for (Transform& t : restWorld_) t.position = t.position * scale;
  for (Transform& t : restLocal_) t.position = t.position * scale;
  walkerRest_ = Pose::rest(walker).world(walker, Transform());

  ways_.assign(body.bones.size(), Way());
  hips_ = body.find("hips"), upperChest_ = body.find("upper_chest"), head_ = body.find("head");
  const int root = body.find("root");
  if (hips_ < 0 || upperChest_ < 0 || head_ < 0 || root < 0) return false;
  ways_[static_cast<size_t>(root)] = {Rule::kFollow, pelvis_};
  if (int jaw = body.find("jaw"); jaw >= 0) ways_[static_cast<size_t>(jaw)].rule = Rule::kJaw;
  {
    // how far the upper lid turns to shut: from over the eye's middle to the lower lid's edge (which rises a
    // little to meet it), and a hair further, so they close without a gap
    const float r = FaceSpec().eyeRadius + kLidGap;
    auto above = [&](int i) { return std::atan2(kLidEdge[i][1] * 1e-3f, std::sqrt(std::max(0.0f, r * r - kLidEdge[i][1] * kLidEdge[i][1] * 1e-6f))); };
    shut_ = above(5) - above(1) - kLowerRise + 1.5f * kPi / 180;
  }
  ways_[static_cast<size_t>(hips_)] = {Rule::kFollow, pelvis_};
  back_.clear(), neck_.clear();
  for (const char* n : {"spine", "spine_2", "chest", "upper_chest"}) back_.push_back(body.find(n));
  for (const char* n : {"neck", "neck_2", "head"}) neck_.push_back(body.find(n));
  for (size_t i = 0; i < back_.size(); ++i) {
    if (back_[i] < 0) return false;
    ways_[static_cast<size_t>(back_[i])] = {Rule::kSpine, -1, 0, static_cast<int>(i)};
  }
  for (size_t i = 0; i < neck_.size(); ++i) {
    if (neck_[i] < 0) return false;
    ways_[static_cast<size_t>(neck_[i])] = {Rule::kNeck, -1, 0, static_cast<int>(i)};
  }
  for (int side = 0; side < 2; ++side) {
    const std::string n = side == 0 ? "right_" : "left_";
    auto set = [&](const std::string& name, Rule r) {
      int b = body.find(n + name);
      if (b < 0) return false;
      ways_[static_cast<size_t>(b)].rule = r, ways_[static_cast<size_t>(b)].side = side;
      return true;
    };
    set("eye", Rule::kEye);
    if (!set("collar", Rule::kCollar) || !set("upper_arm", Rule::kUpperArm) || !set("forearm", Rule::kForearm) || !set("hand", Rule::kHand) ||
        !set("thigh", Rule::kThigh) || !set("shin", Rule::kShin) || !set("foot", Rule::kFoot))
      return false;
    if (!makeLimb(body, restLocal_, (n + "upper_arm").c_str(), (n + "forearm").c_str(), (n + "hand").c_str(), arms_[side]) ||
        !makeLimb(body, restLocal_, (n + "thigh").c_str(), (n + "shin").c_str(), (n + "foot").c_str(), legs_[side]))
      return false;
    // the fingers: how far each joint closes in a fist, and at ease
    for (const char* f : {"index", "middle", "ring", "little"}) {
      const float curl[4] = {0.12f, 1.35f, 1.65f, 1.05f}, ease[4] = {0.02f, 0.18f, 0.3f, 0.2f};
      for (int k = 0; k < 4; ++k) {
        int b = body.find(n + f + "_" + std::to_string(k));
        if (b >= 0) ways_[static_cast<size_t>(b)] = {Rule::kFinger, -1, side, 0, curl[k], ease[k]};
      }
    }
    // the lids (face.h): the upper and the lower, each following its eye
    for (int k = 0; k < 2; ++k)
      if (int b = body.find(n + (k == 0 ? "upper_lid" : "lower_lid")); b >= 0) ways_[static_cast<size_t>(b)] = {Rule::kLid, -1, side, k};
    const float thumb[3] = {0.35f, 0.6f, 0.7f}, thumbEase[3] = {0.05f, 0.12f, 0.15f};
    for (int k = 1; k <= 3; ++k) {
      int b = body.find(n + "thumb_" + std::to_string(k));
      if (b >= 0) ways_[static_cast<size_t>(b)] = {Rule::kFinger, -1, side, 0, thumb[k - 1], thumbEase[k - 1]};
    }
  }
  return true;
}

void Rig::pose(const std::vector<Transform>& w, float facing, const float grip[2], std::vector<Transform>& out) const {
  const Skeleton& s = *body_;
  out.resize(s.bones.size());
  const Vec3 up(0, 1, 0);
  const Quat yaw = Quat::axisAngle(up, -facing);
  const Vec3 front = yaw.rotate({0, 0, -1});
  const float k = scale_;
  auto d = [&](int j) { return delta(w[static_cast<size_t>(j)], walkerRest_[static_cast<size_t>(j)]); };
  auto at = [&](int j) { return w[static_cast<size_t>(j)].position; };
  const Quat pel = d(pelvis_);
  const float upright = pel.rotate(up).y;
  const Quat hipsRest = restWorld_[static_cast<size_t>(hips_)].rotation;
  Quat hipsW = pel * hipsRest;

  // ---- the trunk: the walker's back as the hips see it (x forward, y to the left, z round to the left)
  const Vec3 back = bendSideTwistFromTurn(hipsRest.conjugate() * pel.conjugate() * d(chest_) * hipsRest);
  // ---- where the eyes go, as the hips see it: the walker's head, or what the person looks at
  const bool looking = look_ && look_->looking;
  const Vec3 eyesAt = at(walkerHead_) + pel.rotate(up) * (0.07f * k);
  Vec3 gaze = looking ? look_->lookAt - eyesAt : d(walkerHead_).rotate({0, 0, -1});
  gaze = lengthSq(gaze) > 1e-8f ? normalize(gaze) : front;
  const Vec3 g = hipsW.conjugate().rotate(gaze);
  const float gazeTurn = std::atan2(g.x, g.z), gazeDown = std::atan2(-g.y, std::sqrt(g.x * g.x + g.z * g.z));
  // the eyes keep a little of a look; the rest is shared by the neck, the back and the hips (the hips only
  // while standing: they turn over the planted feet)
  const float eyesTurn = looking ? std::clamp(gazeTurn * 0.2f, -0.3f, 0.3f) : 0.0f;
  const float eyesDown = looking ? std::clamp(gazeDown * 0.25f, -0.25f, 0.3f) : 0.0f;
  const float still = looking ? smoothstep(0.6f, 0.2f, length(look_->velocity)) * smoothstep(0.55f, 0.85f, upright) : 0.0f;
  float turnGot[3], downGot[3];
  {
    const float want = gazeTurn - eyesTurn - back.z, sign = want >= 0 ? 1.0f : -1.0f;
    const float weight[3] = {1.0f, 0.45f, 0.25f};
    const float room[3] = {roomOf(s, neck_, 2, sign), sign * std::max(0.0f, sign * (roomOf(s, back_, 2, sign) - back.z)), sign * 0.5f * still};
    shareOut(want, weight, room, turnGot, 3);
    const float wantDown = gazeDown - eyesDown - back.x, signDown = wantDown >= 0 ? 1.0f : -1.0f;
    const float weightDown[3] = {1.0f, 0.3f, 0};
    const float roomDown[3] = {roomOf(s, neck_, 0, signDown), signDown * std::max(0.0f, signDown * (roomOf(s, back_, 0, signDown) - back.x)), 0};
    shareOut(wantDown, weightDown, roomDown, downGot, 3);
  }
  hipsW = (hipsW * Quat::axisAngle({0, 1, 0}, turnGot[2])).normalized();
  std::vector<Vec3> backShare, neckShare;
  shareTurn(s, back_, Vec3(back.x + downGot[1], back.y, back.z + turnGot[1]), backShare);
  shareTurn(s, neck_, Vec3(downGot[0], -back.y * 0.5f, turnGot[0]), neckShare);
  const Vec3 lookPoint = looking ? look_->lookAt : eyesAt + gaze * 10.0f;

  // what keeps an elbow out of the body: the trunk, as two capsules side by side, from the hips to the chest
  std::vector<Keepout> trunk;
  float eyeDown[2] = {0, 0};  // how far each eye looks down (radians), for its lids
  LimbAnswer limbs[2][2];  // [arm, leg][side]
  bool limbDone[2][2] = {{false, false}, {false, false}};
  for (size_t i = 0; i < s.bones.size(); ++i) {
    const Bone& bone = s.bones[i];
    const Way& way = ways_[i];
    const int p = bone.parent;
    const Quat parentRot = p >= 0 ? out[static_cast<size_t>(p)].rotation : Quat();
    Transform t;
    // where it starts: carried by its parent from where it rests
    if (p >= 0) t.position = out[static_cast<size_t>(p)].position + parentRot.rotate(restLocal_[i].position);
    const Quat fk = p >= 0 ? parentRot * restLocal_[i].rotation : restWorld_[i].rotation;
    auto held = [&](const Quat& world) { return parentRot * localFrom(bone, heldToLimits(bone, turnOf(bone, parentRot.conjugate() * world))); };
    switch (way.rule) {
      case Rule::kChain:
        t.rotation = fk;
        break;
      case Rule::kFinger: {
        const float g = std::clamp(grip[way.side], 0.0f, 1.0f);
        t.rotation = held(fk * Quat::axisAngle({1, 0, 0}, way.rest + (way.curl - way.rest) * g));
        break;
      }
      case Rule::kFollow:
        if (bone.name == "root") {
          const Vec3 pp = at(pelvis_);
          t.position = Vec3(pp.x, pp.y - walkerRest_[static_cast<size_t>(pelvis_)].position.y, pp.z);
          t.rotation = yaw * restWorld_[i].rotation;
        } else {
          t.position = at(pelvis_) + pel.rotate(restWorld_[i].position - walkerRest_[static_cast<size_t>(pelvis_)].position);
          t.rotation = static_cast<int>(i) == hips_ ? hipsW : pel * restWorld_[i].rotation;
        }
        break;
      case Rule::kSpine:
        t.rotation = parentRot * localFrom(bone, backShare[static_cast<size_t>(way.link)]);
        break;
      case Rule::kNeck:
        t.rotation = parentRot * localFrom(bone, neckShare[static_cast<size_t>(way.link)]);
        break;
      case Rule::kEye: {
        // each eye turns to the point looked at, as far as an eye turns
        const Quat restHere = parentRot * bone.rest.rotation;
        Vec3 dir = lookPoint - t.position;
        dir = lengthSq(dir) > 1e-8f ? restHere.conjugate().rotate(normalize(dir)) : Vec3(0, 1, 0);
        Vec3 bst = bendSideTwistFromTurn(Quat::fromTo({0, 1, 0}, dir));
        bst.z = 0;
        bst = heldToLimits(bone, bst);
        eyeDown[way.side] = bst.x;
        t.rotation = parentRot * localFrom(bone, bst);
        break;
      }
      case Rule::kLid: {
        // the upper lid comes down with an eye that looks down and goes up a little with one that looks up;
        // the lower drops a little as the eye looks down; a blink shuts both from there
        const float down = eyeDown[way.side];
        float bend;
        if (way.link == 0) {
          const float follow = down * (down > 0 ? 0.75f : 0.5f);
          bend = follow + blink_ * (shut_ - follow);
        } else bend = -0.3f * down + blink_ * kLowerRise;
        t.rotation = parentRot * localFrom(bone, heldToLimits(bone, Vec3(bend, 0, 0)));
        break;
      }
      case Rule::kJaw:
        t.rotation = parentRot * localFrom(bone, heldToLimits(bone, Vec3(mouthNow_ * bone.hi.x, 0, 0)));
        break;
      case Rule::kCollar: {
        // the collar bone lifts as the arm goes up past the shoulder (the shoulder blade turning with it)
        const Vec3 reach = at(arm_[way.side][2]) - at(arm_[way.side][0]);
        const Vec3 chestUp = parentRot.rotate({0, 1, 0});
        const float raised = lengthSq(reach) > 1e-8f ? std::acos(std::clamp(dot(normalize(reach), chestUp * -1.0f), -1.0f, 1.0f)) : 0.0f;
        const float lift = std::clamp(0.4f * (raised - 1.4f), 0.0f, bone.hi.x);
        t.rotation = parentRot * localFrom(bone, Vec3(lift, 0, 0));
        break;
      }
      case Rule::kUpperArm:
      case Rule::kThigh: {
        const bool arm = way.rule == Rule::kUpperArm;
        const int* j = arm ? arm_[way.side] : leg_[way.side];
        const Limb& limb = arm ? arms_[way.side] : legs_[way.side];
        const Vec3 S = t.position;
        // a resting arm reaches as far as the walker's does for its length (the walker's arm is shorter than
        // the body's: taken as it is, the elbows would bend just to bring the hands up to it); a hand that
        // grips something goes where the grip is; a foot goes where the walker's foot is planted
        const Vec3 from = at(j[0]);
        const float ratio = arm ? (limb.l1 + limb.l2) / std::max(1e-4f, length(at(j[1]) - from) + length(at(j[2]) - at(j[1]))) : 1.0f;
        const float held = arm ? std::clamp(grip[way.side], 0.0f, 1.0f) : 1.0f;
        const Vec3 T = (S + (at(j[2]) - from) * ratio) * (1 - held) + at(j[2]) * held;
        // where the walker's elbow (knee) is, leaning the way the joint naturally points: an elbow back and a
        // little out, a knee forward over the toes
        const Vec3 out1 = yaw.rotate({way.side == 0 ? 1.0f : -1.0f, 0, 0});
        const Vec3 lean = arm ? normalize(front * -0.8f + out1 * 0.3f - up * 0.3f) : front;
        const Vec3 want = S + (at(j[1]) - from) * ratio + lean * (0.12f * k);
        if (arm && trunk.empty()) {
          const Transform& h = out[static_cast<size_t>(hips_)];
          const Transform& c = out[static_cast<size_t>(upperChest_)];
          const Vec3 top = c.position + c.rotation.rotate({0, s.bones[static_cast<size_t>(upperChest_)].length * k * 0.6f, 0});
          for (float x : {-0.055f, 0.055f})
            trunk.push_back({h.position + h.rotation.rotate({x * k, 0.02f * k, 0}), top + c.rotation.rotate({x * k, 0, 0}), 0.095f * k});
        }
        LimbAnswer& ans = limbs[arm ? 0 : 1][way.side];
        ans = reachLimb(s, limb, parentRot, S, T, want, arm ? trunk : std::vector<Keepout>{}, (arm ? 0.04f : 0.06f) * k);
        limbDone[arm ? 0 : 1][way.side] = true;
        t.rotation = ans.upper;
        break;
      }
      case Rule::kForearm:
      case Rule::kShin: {
        const int limb = way.rule == Rule::kForearm ? 0 : 1;
        t.rotation = limbDone[limb][way.side] ? limbs[limb][way.side].lower : fk;
        break;
      }
      case Rule::kHand:
        t.rotation = held(fk);
        break;
      case Rule::kFoot: {
        // flat on the ground, turned the way the body faces, as far as an ankle goes; carried round with the
        // body when it rolls or falls
        const Quat flat = yaw * restWorld_[i].rotation;
        const float stand = smoothstep(0.55f, 0.85f, upright);
        t.rotation = held(slerp(fk, flat, stand));
        break;
      }
    }
    out[i] = t;
  }
  followTwists(s, out);
}

void Rig::seed(uint32_t s) {
  // stirred well (a hash's last mix), so neighbouring seeds start unrelated
  s ^= s >> 16, s *= 0x7feb352du, s ^= s >> 15, s *= 0x846ca68bu, s ^= s >> 16;
  random_ = s | 1u;
  untilBlink_ = 0.4f + 3.0f * nextRandom();
}

float Rig::nextRandom() {
  random_ = random_ * 1664525u + 1013904223u;
  return static_cast<float>(random_ >> 8) * (1.0f / 16777216.0f);
}

void Rig::live(float dt) {
  if (dt <= 0) return;
  // a blink shuts in 0.07 s, stays shut 0.03 and opens in 0.17 (an eye opens slower than it shuts); one comes
  // every two to six seconds, and about one in seven is followed by a second
  const float shutIn = 0.07f, held = 0.03f, openIn = 0.17f;
  if (inBlink_ >= 0) {
    inBlink_ += dt;
    const float t = inBlink_;
    if (t < shutIn) blink_ = smoothstep(0.0f, shutIn, t);
    else if (t < shutIn + held) blink_ = 1;
    else if (t < shutIn + held + openIn) blink_ = 1 - smoothstep(0.0f, openIn, t - shutIn - held);
    else {
      blink_ = 0, inBlink_ = -1;
      untilBlink_ = again_ ? 0.12f : 2.0f + 4.0f * nextRandom();
      again_ = false;
    }
  } else if (face.blinks) {
    untilBlink_ -= dt;
    if (untilBlink_ <= 0) inBlink_ = 0, again_ = nextRandom() < 0.15f;
  } else blink_ = 0;
  // a runner breathes through the mouth: it opens a little as the effort grows (eased over a second)
  const float speed = look_ ? length(look_->velocity) : 0.0f;
  effort_ += (smoothstep(2.2f, 4.0f, speed) - effort_) * (1 - std::exp(-dt / 0.6f));
  const float want = std::clamp(std::clamp(face.mouth, 0.0f, 1.0f) + effort_ * 0.15f, 0.0f, 1.0f);
  mouthNow_ += (want - mouthNow_) * (1 - std::exp(-dt / 0.06f));
}

// ---------------------------------------------------------------- shapes (docs/HUMAN.md, part 3)
std::vector<std::string> shapeNames(const BodySpec& spec) {
  std::vector<std::string> out;
  auto take = [&](const Flesh& f) {
    for (const auto& sh : f.shapes)
      if (std::find(out.begin(), out.end(), sh.first) == out.end()) out.push_back(sh.first);
  };
  for (const Flesh& f : spec.flesh) {
    take(f);
    if (f.skull)
      for (const Flesh& g : f.skull->parts) take(g);
  }
  return out;
}

BodySpec shaped(const BodySpec& spec, const std::vector<std::pair<std::string, float>>& amounts) {
  BodySpec out = spec;
  for (const auto& [name, amount] : amounts) {
    const float t = std::clamp(amount, -1.0f, 1.0f);
    auto by = [&](const Flesh& f) {
      float k = 1;
      for (const auto& sh : f.shapes)
        if (sh.first == name) k *= t < 0 ? 1 + (sh.second.x - 1) * -t : 1 + (sh.second.y - 1) * t;
      return k;
    };
    for (Flesh& f : out.flesh) {
      if (f.skull) {
        // a skull: its own shapes thicken or thin the flesh over it, its parts' shapes size its bones
        Skull sk = *f.skull;
        const float k = by(f);
        for (Depth& d : sk.depths) d.depth *= k;
        sk.scalp *= k;
        for (Flesh& g : sk.parts) {
          const float kg = by(g);
          g.ra *= kg, g.rb *= kg;
        }
        f.skull = std::make_shared<const Skull>(std::move(sk));
        continue;
      }
      const float k = by(f);
      f.ra *= k, f.rb *= k;
    }
  }
  return out;
}

namespace {
// The nearest of some points to a place, on a grid of 5 mm cells, no further than `most`.
class Nearest {
 public:
  explicit Nearest(const std::vector<Vec3>& points) : points_(points) {
    for (size_t i = 0; i < points.size(); ++i) cells_[key(cell(points[i]))].push_back(i);
  }
  long find(Vec3 p, float most) const {
    const std::array<int, 3> c = cell(p);
    const int reach = static_cast<int>(std::ceil(most / kCell));
    long best = -1;
    float bestD = most * most;
    for (int a = -reach; a <= reach; ++a)
      for (int b = -reach; b <= reach; ++b)
        for (int d = -reach; d <= reach; ++d)
          if (auto it = cells_.find(key({c[0] + a, c[1] + b, c[2] + d})); it != cells_.end())
            for (size_t i : it->second)
              if (const float dd = lengthSq(points_[i] - p); dd < bestD) bestD = dd, best = static_cast<long>(i);
    return best;
  }

 private:
  static constexpr float kCell = 0.005f;
  static std::array<int, 3> cell(Vec3 p) {
    return {static_cast<int>(std::floor(p.x / kCell)), static_cast<int>(std::floor(p.y / kCell)), static_cast<int>(std::floor(p.z / kCell))};
  }
  static uint64_t key(std::array<int, 3> c) {
    return (static_cast<uint64_t>(static_cast<uint32_t>(c[0] + 100000)) << 42) ^ (static_cast<uint64_t>(static_cast<uint32_t>(c[1] + 100000)) << 21) ^
           static_cast<uint64_t>(static_cast<uint32_t>(c[2] + 100000));
  }
  const std::vector<Vec3>& points_;
  std::unordered_map<uint64_t, std::vector<size_t>> cells_;
};

// The nearest place on the surface of a field (about a distance from it) to `p`, down its slope: false when
// it is not found within `most`.
bool settleOnto(const FieldFn& f, Vec3 p, float most, Vec3& out) {
  Vec3 q = p;
  const float h = 3e-4f;
  for (int i = 0; i < 16; ++i) {
    const float v = f(q);
    if (std::fabs(v) < 1e-5f) break;
    Vec3 g(f(q + Vec3(h, 0, 0)) - f(q - Vec3(h, 0, 0)), f(q + Vec3(0, h, 0)) - f(q - Vec3(0, h, 0)), f(q + Vec3(0, 0, h)) - f(q - Vec3(0, 0, h)));
    if (lengthSq(g) < 1e-20f) return false;
    q = q - normalize(g) * v;
  }
  if (std::fabs(f(q)) > 3e-4f || length(q - p) > most) return false;
  out = q;
  return true;
}
}  // namespace

Morph morphTo(const std::vector<BodyPart>& parts, const BodySpec& from, const BodySpec& to, const Skeleton& s) {
  const BodyField was(from, s), now(to, s);
  std::vector<std::vector<Vec3>> moves(parts.size());
  // how far out from the skin each part lies: 0 the skin, a layer its thickness; below 0 a part the bones place
  auto outOf = [&](const std::string& name) {
    if (name == "skin") return 0.0f;
    for (const Layer& l : from.layers)
      if (l.name == name && l.flesh.empty() && !l.covers.empty()) return l.thickness;
    return -1.0f;
  };
  std::vector<Vec3> skinOn, skinMoves;  // the skin's pressed points and how they move: the brows go with them
  for (size_t k = 0; k < parts.size(); ++k) {
    const Mesh& m = parts[k].mesh;
    std::vector<Vec3>& mv = moves[k];
    mv.assign(m.positions.size(), Vec3(0));
    const float out = outOf(parts[k].name);
    if (out < 0) continue;
    const FieldFn after = [&](Vec3 p) { return now(p) - out; };
    // the points on the surface, or near it, move as the nearest place on it does to the new one (a point
    // that starts on one side of the middle stays there); the rest were placed deeper in (the mouth's lining,
    // a hem turned in) and stay, or, on clothes, go as the nearest point on the surface does; a point near the
    // surface whose place on it could not be found goes as its nearest neighbour that could
    const FieldFn before = [&](Vec3 p) { return was(p) - out; };
    std::vector<Vec3> on, onMoves;
    std::vector<size_t> off, lost;
    for (size_t i = 0; i < m.positions.size(); ++i) {
      const Vec3 p = m.positions[i];
      Vec3 from0, q;
      if (std::fabs(before(p)) > 0.0025f) {
        off.push_back(i);
        continue;
      }
      if (!settleOnto(before, p, 0.01f, from0) || !settleOnto(after, from0, 0.06f, q)) {
        lost.push_back(i);
        continue;
      }
      q = p + (q - from0);
      if (std::fabs(p.x) < 1e-3f) q.x = p.x;
      else if (p.x < 0) q.x = std::min(q.x, -5e-4f);
      else q.x = std::max(q.x, 5e-4f);
      mv[i] = q - p;
      on.push_back(p), onMoves.push_back(mv[i]);
    }
    if (!on.empty()) {
      const Nearest near(on);
      for (size_t i : lost)
        if (const long j = near.find(m.positions[i], 0.02f); j >= 0) mv[i] = onMoves[static_cast<size_t>(j)];
      if (out > 0)
        for (size_t i : off)
          if (const long j = near.find(m.positions[i], out * 3 + 0.01f); j >= 0) mv[i] = onMoves[static_cast<size_t>(j)];
    }
    // eased toward their neighbours' moves, so where the flesh shrinks into a crease the points on either side
    // go together rather than meeting in a pinch (clothes more, the skin less, keeping its small features;
    // the skin's placed points stay where they are)
    {
      std::vector<char> pinned(m.positions.size(), 0);
      if (out == 0)
        for (size_t i : off) pinned[i] = 1;
      // point to point: the vertices at one place (an unwrap's seam keeps two) are one point and move as one
      const std::vector<uint32_t> place = m.places();
      std::vector<std::vector<uint32_t>> next(m.positions.size());
      for (size_t t = 0; t + 2 < m.indices.size(); t += 3)
        for (int e = 0; e < 3; ++e) {
          const uint32_t a = place[m.indices[t + e]], b = place[m.indices[t + (e + 1) % 3]];
          next[a].push_back(b), next[b].push_back(a);
        }
      std::vector<char> held(pinned);
      for (size_t i = 0; i < place.size(); ++i) held[place[i]] = held[place[i]] || pinned[i];
      std::vector<Vec3> eased(mv.size());
      for (int round = 0, rounds = out == 0 ? 2 : 6; round < rounds; ++round) {
        for (size_t i = 0; i < mv.size(); ++i) {
          if (place[i] != i) continue;
          if (next[i].empty() || held[i]) {
            eased[i] = mv[i];
            continue;
          }
          Vec3 sum(0);
          for (uint32_t j : next[i]) sum += mv[j];
          eased[i] = mv[i] * 0.5f + sum * (0.5f / static_cast<float>(next[i].size()));
        }
        for (size_t i = 0; i < mv.size(); ++i) eased[i] = eased[place[i]];
        mv.swap(eased);
      }
      if (out == 0)
        for (size_t i = 0, k = 0; i < mv.size() && k < onMoves.size(); ++i)
          if (!pinned[i]) onMoves[k++] = mv[i];
    }
    if (out == 0) skinOn = std::move(on), skinMoves = std::move(onMoves);
  }
  // the hair's clumps go as the nearest point of the cap under them does
  for (size_t c = 0; c < parts.size(); ++c) {
    if (parts[c].name != "hair" || parts[c].mesh.positions.empty()) continue;
    const Nearest near(parts[c].mesh.positions);
    // (a clump is 16 points in a row, its root first: the whole clump goes as its root does)
    for (size_t k = 0; k < parts.size(); ++k)
      if (parts[k].name == "strands")
        for (size_t i = 0; i < parts[k].mesh.positions.size(); i += kHairPoints)
          if (const long j = near.find(parts[k].mesh.positions[i], 0.02f); j >= 0)
            for (size_t q = i; q < std::min(i + kHairPoints, parts[k].mesh.positions.size()); ++q) moves[k][q] = moves[c][static_cast<size_t>(j)];
  }
  if (!skinOn.empty()) {
    const Nearest near(skinOn);
    for (size_t k = 0; k < parts.size(); ++k)
      if (parts[k].name == "brows")
        for (size_t i = 0; i < parts[k].mesh.positions.size(); ++i)
          if (const long j = near.find(parts[k].mesh.positions[i], 0.012f); j >= 0) moves[k][i] = skinMoves[static_cast<size_t>(j)];
  }
  return moves;
}

std::vector<BodyPart> morphed(const std::vector<BodyPart>& parts, const BodySpec& from, const BodySpec& to, const Skeleton& s,
                              const std::vector<std::pair<const Morph*, float>>& morphs) {
  std::vector<BodyPart> out = parts;
  bool any = false;
  for (size_t k = 0; k < out.size(); ++k) {
    Mesh& m = out[k].mesh;
    bool moved = false;
    for (const auto& [mv, t] : morphs) {
      if (!mv || k >= mv->size() || t == 0 || (*mv)[k].size() != m.positions.size()) continue;
      const std::vector<Vec3>& d = (*mv)[k];
      for (size_t i = 0; i < d.size(); ++i)
        if (d[i].x != 0 || d[i].y != 0 || d[i].z != 0) m.positions[i] += d[i] * t, moved = true;
    }
    any = any || moved;
  }
  if (!any) return out;
  // the morphs added up are not quite the shape they add up to: each piece of clothing is kept well over the
  // skin of that shape (a point of cloth on its surface or hanging loose outside it, now nearer the skin than
  // most of its thickness, is lifted back out: a breast grown under a loose shirt; its hem turned in goes as
  // it was moved)
  const BodyField was(from, s), now(to, s);
  for (size_t k = 0; k < out.size(); ++k) {
    float thick = -1;
    for (const Layer& l : from.layers)
      if (l.name == out[k].name && l.flesh.empty() && !l.covers.empty()) thick = l.thickness;
    if (thick <= 0) continue;
    const FieldFn least = [&](Vec3 p) { return now(p) - thick * 0.6f; };
    Mesh& m = out[k].mesh;
    std::vector<uint8_t> lifted(m.positions.size(), 0), outer(m.positions.size(), 0);
    bool anyLifted = false;
    for (size_t i = 0; i < m.positions.size(); ++i) {
      outer[i] = was(parts[k].mesh.positions[i]) > thick - 6e-4f;
      Vec3 up;
      if (outer[i] && least(m.positions[i]) < 0 && settleOnto(least, m.positions[i], 0.03f, up)) m.positions[i] = up, lifted[i] = 1, anyLifted = true;
    }
    if (!anyLifted) continue;
    // the cloth round each lifted point eased along with it (two rings out, a few relaxing steps, lifted again
    // where that sank it), so no point stands alone and folds the cloth over itself
    const std::vector<uint32_t> place = m.places();
    std::vector<std::vector<uint32_t>> next(m.positions.size());
    for (size_t t = 0; t + 2 < m.indices.size(); t += 3)
      for (int e = 0; e < 3; ++e) {
        const uint32_t u = place[m.indices[t + e]], v = place[m.indices[t + (e + 1) % 3]];
        next[u].push_back(v), next[v].push_back(u);
      }
    std::vector<uint8_t> region(m.positions.size(), 0);
    for (size_t i = 0; i < m.positions.size(); ++i)
      if (lifted[i]) region[place[i]] = 1;
    for (int ring = 0; ring < 2; ++ring) {
      std::vector<uint8_t> grown = region;
      for (size_t i = 0; i < region.size(); ++i)
        if (region[i])
          for (uint32_t j : next[i]) grown[j] = 1;
      region = grown;
    }
    for (int step = 0; step < 4; ++step) {
      std::vector<Vec3> moved = m.positions;
      for (size_t i = 0; i < m.positions.size(); ++i) {
        if (place[i] != i || !region[i] || !outer[i] || next[i].empty()) continue;
        Vec3 mid(0);
        for (uint32_t j : next[i]) mid = mid + m.positions[j];
        moved[i] = m.positions[i] + (mid / static_cast<float>(next[i].size()) - m.positions[i]) * 0.5f;
        Vec3 up;
        if (least(moved[i]) < 0 && settleOnto(least, moved[i], 0.03f, up)) moved[i] = up;
      }
      for (size_t i = 0; i < m.positions.size(); ++i) m.positions[i] = moved[place[i]];
    }
  }
  // each part pressed onto the body faces anew; the brows' cards only moved with the skin, the rest stayed
  for (size_t k = 0; k < out.size(); ++k) {
    if (out[k].name == "brows" || out[k].name == "strands") continue;
    bool moved = false;
    for (size_t i = 0; i < out[k].mesh.positions.size() && !moved; ++i) moved = out[k].mesh.positions[i] != parts[k].mesh.positions[i];
    if (!moved) continue;
    out[k].mesh.computeNormals();
    if (!out[k].mesh.tangents.empty()) out[k].mesh.computeTangents();
  }
  return out;
}

// ---------------------------------------------------------------- figures (docs/HUMAN.md, part 2)
namespace {
// real people at ages 2, 4, 6, 8, 10, 12, 15 and grown (18 on): boys and men, then girls and women. Heads tall
// and sitting height over stature after the growth surveys (Ross and Wilson's figure scale; Fredriks 2005);
// breadths, arm span and girths as shares of stature, against a grown man's, after ANSUR II and the CDC's
// children's measurements; heights the CDC's middle (50th centile). Rounded.
const float kAges[8] = {2, 4, 6, 8, 10, 12, 15, 18};
const float kHeads[2][8] = {{4.8f, 5.4f, 5.8f, 6.2f, 6.5f, 6.8f, 7.2f, 7.4f}, {4.8f, 5.4f, 5.8f, 6.2f, 6.5f, 6.85f, 7.2f, 7.25f}};
const float kSitting[2][8] = {{0.57f, 0.555f, 0.545f, 0.535f, 0.525f, 0.52f, 0.515f, 0.52f}, {0.57f, 0.555f, 0.545f, 0.535f, 0.525f, 0.52f, 0.52f, 0.525f}};
const float kShoulders[2][8] = {{0.97f, 0.95f, 0.93f, 0.925f, 0.93f, 0.94f, 0.97f, 1}, {0.97f, 0.95f, 0.93f, 0.925f, 0.93f, 0.95f, 0.97f, 0.975f}};
const float kHips[2][8] = {{1.05f, 1.02f, 1, 1, 1, 1, 1, 1}, {1.05f, 1.02f, 1, 1, 1.02f, 1.05f, 1.08f, 1.09f}};
const float kArms[2][8] = {{0.92f, 0.94f, 0.96f, 0.97f, 0.98f, 0.99f, 1, 1}, {0.92f, 0.94f, 0.96f, 0.97f, 0.98f, 0.99f, 0.99f, 0.985f}};
const float kArmGirth[2][8] = {{1, 0.9f, 0.86f, 0.85f, 0.85f, 0.86f, 0.92f, 1}, {1, 0.9f, 0.86f, 0.85f, 0.85f, 0.85f, 0.87f, 0.88f}};
const float kLegGirth[2][8] = {{1.05f, 0.92f, 0.87f, 0.86f, 0.86f, 0.87f, 0.93f, 1}, {1.05f, 0.92f, 0.87f, 0.86f, 0.87f, 0.9f, 0.98f, 1.02f}};
const float kTrunkGirth[2][8] = {{1.05f, 0.95f, 0.9f, 0.88f, 0.88f, 0.89f, 0.94f, 1}, {1.05f, 0.95f, 0.9f, 0.88f, 0.88f, 0.89f, 0.92f, 0.93f}};
const float kNeckGirth[2][8] = {{0.95f, 0.85f, 0.82f, 0.82f, 0.83f, 0.85f, 0.92f, 1}, {0.95f, 0.85f, 0.82f, 0.82f, 0.83f, 0.84f, 0.86f, 0.87f}};
const float kHeight[2][8] = {{0.87f, 1.03f, 1.16f, 1.28f, 1.39f, 1.49f, 1.7f, 1.76f}, {0.86f, 1.02f, 1.15f, 1.27f, 1.38f, 1.51f, 1.62f, 1.63f}};

float byAge(const float (&t)[2][8], const Figure& f) {
  const float a = std::clamp(f.age, kAges[0], kAges[7]);
  int i = 0;
  while (i < 6 && a > kAges[i + 1]) ++i;
  const float u = (a - kAges[i]) / (kAges[i + 1] - kAges[i]);
  const float man = t[0][i] + (t[0][i + 1] - t[0][i]) * u, woman = t[1][i] + (t[1][i + 1] - t[1][i]) * u;
  const float w = std::clamp(f.female, 0.0f, 1.0f);
  return man + (woman - man) * w;
}

std::vector<Transform> restWorld(const Skeleton& s) { return Pose::rest(s).world(s, Transform()); }

// the bone each scale is read from: itself, or the nearest of its forebears the figure names
bool under(const Skeleton& s, int b, const char* name) {
  for (; b >= 0; b = s.bones[static_cast<size_t>(b)].parent)
    if (s.bones[static_cast<size_t>(b)].name == name) return true;
  return false;
}
bool sided(const std::string& n, const char* part) { return n == std::string("left_") + part || n == std::string("right_") + part; }
}  // namespace

float typicalHeight(const Figure& f) { return byAge(kHeight, f); }

Skeleton figureWalker(float height, float legs) {
  Skeleton s = humanSkeleton(height);
  const float k = height / 1.75f;
  // the walker's pelvis 0.95 up, its hips 0.05 under it and its legs 0.85 long; its back 0.52 to the neck
  // and 0.1 more to the head
  const float back = (1.57f - 0.95f * legs) / 0.62f;
  for (Bone& b : s.bones) {
    const std::string& n = b.name;
    if (n == "pelvis") b.rest.position.y = 0.95f * k * legs;
    else if (n == "spine" || n == "chest" || n == "neck") b.rest.position.y *= back;
    else if (n.find(" hip") != std::string::npos || n.find(" knee") != std::string::npos || n.find(" ankle") != std::string::npos) b.rest.position.y *= legs;
  }
  return s;
}
float grownUp(const Figure& f) { return smoothstep(2.0f, 16.0f, f.age); }
float womanly(const Figure& f) { return std::clamp(f.female, 0.0f, 1.0f) * smoothstep(10.0f, 16.0f, f.age); }

Skeleton scaledSkeleton(const Skeleton& s, const std::vector<Vec3>& scales) {
  Skeleton out = s;
  for (size_t i = 0; i < out.bones.size(); ++i) {
    Bone& b = out.bones[i];
    b.length *= scales[i].y;
    if (b.parent >= 0) b.rest.position = b.rest.position * scales[static_cast<size_t>(b.parent)];
  }
  // the feet kept on the ground: the hips raised or lowered by as much as the ankles moved, less what the
  // foot's own scale takes off the ankle's height
  const int hips = s.find("hips"), foot = s.find("left_foot");
  if (hips >= 0 && foot >= 0) {
    const float was = restWorld(s)[static_cast<size_t>(foot)].position.y;
    const float now = restWorld(out)[static_cast<size_t>(foot)].position.y;
    out.bones[static_cast<size_t>(hips)].rest.position.y += was * scales[static_cast<size_t>(foot)].y - now;
  }
  return out;
}

FigureScales figureScales(const Skeleton& s, const Figure& f) {
  const size_t n = s.bones.size();
  const float head = kHeads[0][7] / byAge(kHeads, f);  // the head's size against the standard's, at one stature
  const float legRel = (1 - byAge(kSitting, f)) / (1 - kSitting[0][7]);
  const float shoulders = byAge(kShoulders, f), hips = byAge(kHips, f), arms = byAge(kArms, f);
  const float armG = byAge(kArmGirth, f), legG = byAge(kLegGirth, f), trunkG = byAge(kTrunkGirth, f), neckG = byAge(kNeckGirth, f);
  const float hand = arms * (1 - 0.06f * std::clamp(f.female, 0.0f, 1.0f)), foot = 1 - 0.03f * std::clamp(f.female, 0.0f, 1.0f);
  const std::vector<Transform> w0 = restWorld(s);
  const int headB = s.find("head"), footB = s.find("left_foot"), thighB = s.find("left_thigh");
  auto make = [&](float legs, float trunk) {
    std::vector<Vec3> sc(n, Vec3(1));
    for (size_t i = 0; i < n; ++i) {
      const std::string& nm = s.bones[i].name;
      const int b = static_cast<int>(i);
      if (under(s, b, "head")) sc[i] = Vec3(head);
      else if (nm == "neck" || nm == "neck_2") sc[i] = Vec3(neckG, trunk, neckG);
      else if (nm == "hips") sc[i] = Vec3(hips, trunk, trunkG);  // the pelvis: as broad as the hips are
      else if (nm == "spine" || nm == "spine_2" || nm == "chest" || nm == "upper_chest") sc[i] = Vec3(trunkG, trunk, trunkG);
      else if (sided(nm, "collar")) sc[i] = Vec3(trunkG, shoulders, trunkG);
      else if (under(s, b, "left_hand") || under(s, b, "right_hand")) sc[i] = Vec3(hand);
      else if (under(s, b, "left_upper_arm") || under(s, b, "right_upper_arm")) sc[i] = Vec3(armG, arms, armG);
      else if (under(s, b, "left_foot") || under(s, b, "right_foot")) sc[i] = Vec3(foot);
      else if (under(s, b, "left_thigh") || under(s, b, "right_thigh")) sc[i] = Vec3(legG, legs, legG);
    }
    return sc;
  };
  FigureScales out;
  out.legs = legRel;
  if (headB < 0 || footB < 0 || thighB < 0) return out.bones = std::vector<Vec3>(n, Vec3(1)), out;
  // the legs: the hip joints as high as a real person's share of stature says, over the ankles
  const float hip0 = w0[static_cast<size_t>(thighB)].position.y, ankle0 = w0[static_cast<size_t>(footB)].position.y;
  const float legs = (hip0 * legRel - ankle0 * foot) / (hip0 - ankle0);
  // the trunk: as long as brings the crown to the standard's stature (a few steps of the secant)
  const float top = 1.756f - w0[static_cast<size_t>(headB)].position.y;  // the crown over the head's root
  auto crown = [&](float trunk) { return restWorld(scaledSkeleton(s, make(legs, trunk)))[static_cast<size_t>(headB)].position.y + top * head; };
  float t0 = 1, t1 = 1.05f, c0 = crown(t0), c1 = crown(t1);
  for (int k = 0; k < 4 && std::fabs(c1 - c0) > 1e-7f; ++k) {
    const float t2 = t1 + (1.756f - c1) * (t1 - t0) / (c1 - c0);
    t0 = t1, c0 = c1, t1 = t2, c1 = crown(t1);
  }
  out.bones = make(legs, t1);
  return out;
}

void scaleBody(std::vector<BodyPart>& parts, const Skeleton& from, const Skeleton& to, const std::vector<Vec3>& scales) {
  const std::vector<Transform> w0 = restWorld(from), w1 = restWorld(to);
  std::vector<Mat4> m(w0.size()), nm(w0.size());
  for (size_t i = 0; i < w0.size(); ++i) {
    m[i] = w1[i].matrix() * Mat4::scale(scales[i]) * w0[i].matrix().inverse();
    nm[i] = m[i].inverse().transposed();
  }
  for (BodyPart& part : parts) {
    Mesh& mesh = part.mesh;
    if (mesh.pulls.size() != mesh.positions.size()) continue;
    for (size_t v = 0; v < mesh.positions.size(); ++v) {
      const Pulls& pl = mesh.pulls[v];
      Vec3 p(0), nn(0), t(0);
      const bool tangents = v < mesh.tangents.size();
      for (int k = 0; k < 8; ++k) {
        if (pl.pull[k] <= 0) continue;
        const size_t b = pl.bone[k];
        p = p + m[b].point(mesh.positions[v]) * pl.pull[k];
        if (v < mesh.normals.size()) nn = nn + nm[b].vector(mesh.normals[v]) * pl.pull[k];
        if (tangents) t = t + m[b].vector(mesh.tangents[v].xyz()) * pl.pull[k];
      }
      mesh.positions[v] = p;
      if (v < mesh.normals.size() && lengthSq(nn) > 1e-12f) mesh.normals[v] = normalize(nn);
      if (tangents && lengthSq(t) > 1e-12f) mesh.tangents[v] = Vec4(normalize(t), mesh.tangents[v].w);
    }
  }
}

}  // namespace loop::anim
