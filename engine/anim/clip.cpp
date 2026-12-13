#include "engine/anim/clip.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace loop::anim {

// ------------------------------------------------------------- a channel

int Channel::find(double time, double snap) const {
  for (size_t i = 0; i < keys.size(); ++i)
    if (std::fabs(keys[i].time - time) <= snap) return static_cast<int>(i);
  return -1;
}

Key& Channel::set(double time, const float* v, double snap) {
  int i = find(time, snap);
  if (i < 0) {
    Key k;
    k.time = time;
    auto at = std::upper_bound(keys.begin(), keys.end(), time, [](double t, const Key& key) { return t < key.time; });
    i = static_cast<int>(at - keys.begin());  // its place, worked out before the list grows
    keys.insert(keys.begin() + i, k);
  }
  for (int c = 0; c < size; ++c) keys[i].v[c] = v[c];
  return keys[i];
}

bool Channel::remove(double time, double snap) {
  int i = find(time, snap);
  if (i < 0) return false;
  keys.erase(keys.begin() + i);
  return true;
}

namespace {

// A loop closed by hand: a key at the start and its twin at the very end.
bool closedLoop(const Channel& ch, double period) {
  const size_t n = ch.keys.size();
  return n >= 2 && period > 0 && ch.keys.front().time <= 1e-6 && ch.keys.back().time >= period - 1e-6;
}

}  // namespace

// The slope a smooth curve has at a key. Worked out from the keys on each
// side so the curve between two keys never leaves the range of their values
// (Fritsch and Carlson's monotone cubic): flat on a peak or a dip, flat at a
// clip's first and last key (so things start gently and land softly), and
// flat where the value was held or is about to be.
float Channel::slope(int i, int c, bool leaving, bool cyclic, double period) const {
  const int n = static_cast<int>(keys.size());
  const Key& k = keys[i];
  if (k.free) return leaving ? k.out[c] : k.in[c];
  if (n < 2) return 0;
  const bool closed = cyclic && closedLoop(*this, period);
  // the key before and the key after, round the loop's join when there is one
  const Key* prev = nullptr;
  const Key* next = nullptr;
  double prevShift = 0, nextShift = 0;
  Way arriving = k.way, departing = Way::kSmooth;
  if (i > 0) prev = &keys[i - 1];
  else if (cyclic) {
    prev = &keys[closed ? n - 2 : n - 1], prevShift = -period;
    if (closed) arriving = keys[n - 1].way;  // arriving at the start is arriving at its twin
  }
  if (i < n - 1) next = &keys[i + 1], departing = next->way;
  else if (cyclic) next = &keys[closed ? 1 : 0], nextShift = period, departing = next->way;
  if (arriving == Way::kHold) prev = nullptr;
  if (departing == Way::kHold) next = nullptr;
  if (!prev || !next) return 0;
  const double h0 = k.time - (prev->time + prevShift), h1 = (next->time + nextShift) - k.time;
  if (h0 <= 1e-9 || h1 <= 1e-9) return 0;
  const double d0 = (k.v[c] - prev->v[c]) / h0, d1 = (next->v[c] - k.v[c]) / h1;
  if (d0 * d1 <= 0) return 0;
  const double w1 = 2 * h1 + h0, w2 = h1 + 2 * h0;
  return static_cast<float>((w1 + w2) / (w1 / d0 + w2 / d1));
}

bool Channel::sample(double t, float* out, bool cyclic, double period) const {
  const int n = static_cast<int>(keys.size());
  if (n == 0) return false;
  auto copy = [&](const Key& k) {
    for (int c = 0; c < size; ++c) out[c] = k.v[c];
    return true;
  };
  if (n == 1) return copy(keys[0]);
  if (!cyclic || period <= 0) cyclic = false;
  // the two keys the moment lies between, and their moments (the loop's join
  // runs from the last key round to the first)
  int ia, ib;
  double ta, tb;
  if (t < keys.front().time) {
    if (!cyclic) return copy(keys.front());
    ia = n - 1, ib = 0, ta = keys[ia].time - period, tb = keys[ib].time;
  } else if (t >= keys.back().time) {
    if (!cyclic || closedLoop(*this, period)) return copy(keys.back());
    ia = n - 1, ib = 0, ta = keys[ia].time, tb = keys[ib].time + period;
  } else {
    auto after = std::upper_bound(keys.begin(), keys.end(), t, [](double x, const Key& key) { return x < key.time; });
    ib = static_cast<int>(after - keys.begin()), ia = ib - 1;
    ta = keys[ia].time, tb = keys[ib].time;
  }
  const Key& a = keys[ia];
  const Key& b = keys[ib];
  const double span = tb - ta;
  if (span <= 1e-9 || b.way == Way::kHold) return copy(a);
  const double u = std::clamp((t - ta) / span, 0.0, 1.0);
  if (b.way == Way::kLine || b.way == Way::kEase) {
    const double e = b.way == Way::kLine ? u : ease(b.ease, u);
    for (int c = 0; c < size; ++c) out[c] = static_cast<float>(a.v[c] + (b.v[c] - a.v[c]) * e);
    return true;
  }
  // smooth: a cubic through both keys with each key's slope
  const double u2 = u * u, u3 = u2 * u;
  const double h00 = 2 * u3 - 3 * u2 + 1, h10 = u3 - 2 * u2 + u, h01 = -2 * u3 + 3 * u2, h11 = u3 - u2;
  for (int c = 0; c < size; ++c) {
    const double ma = slope(ia, c, true, cyclic, period), mb = slope(ib, c, false, cyclic, period);
    out[c] = static_cast<float>(h00 * a.v[c] + h10 * span * ma + h01 * b.v[c] + h11 * span * mb);
  }
  return true;
}

// ---------------------------------------------------------------- a clip

Channel* Clip::find(const std::string& n) {
  for (Channel& c : channels)
    if (c.name == n) return &c;
  return nullptr;
}
const Channel* Clip::find(const std::string& n) const {
  for (const Channel& c : channels)
    if (c.name == n) return &c;
  return nullptr;
}

Channel& Clip::channel(const std::string& n, int size, bool angle) {
  if (Channel* c = find(n)) return *c;
  Channel c;
  c.name = n, c.size = size, c.angle = angle;
  channels.push_back(std::move(c));
  return channels.back();
}

double Clip::duration() const {
  if (length > 0) return length;
  double last = 0;
  for (const Channel& c : channels)
    if (!c.keys.empty()) last = std::max(last, c.keys.back().time);
  return last;
}

double Clip::snapped(double time, double within) const {
  if (rate <= 0) return time;
  const double frame = std::round(time * rate) / rate;
  return std::fabs(frame - time) <= within ? frame : time;
}

double Clip::wrap(double t) const {
  const double d = duration();
  if (d <= 0) return 0;
  if (repeat == Repeat::kOnce) return std::clamp(t, 0.0, d);
  if (repeat == Repeat::kLoop) return t - std::floor(t / d) * d;
  const double two = t - std::floor(t / (2 * d)) * 2 * d;  // there and back
  return two <= d ? two : 2 * d - two;
}

bool Clip::sample(const Channel& c, double t, float* out) const {
  return c.sample(wrap(t), out, repeat == Repeat::kLoop, duration());
}

Pose Clip::pose(const Skeleton& s, double t) const {
  Pose p = Pose::rest(s);
  float v[4];
  for (const Channel& c : channels) {
    if ((c.size != 3 && c.size != 4) || !sample(c, t, v)) continue;
    int b = s.find(c.name);
    if (b >= 0) {
      // its turn from rest: bend, side and twist, or four numbers (a quaternion: a recorded move, rig.h)
      const Quat turn = c.size == 4 ? Quat(v[0], v[1], v[2], v[3]).normalized() : turnFromBendSideTwist({v[0], v[1], v[2]});
      p.local[b].rotation = s.bones[b].rest.rotation * turn;
      continue;
    }
    if (c.size == 3 && c.name.size() > 3 && c.name.compare(c.name.size() - 3, 3, "_at") == 0) {
      b = s.find(c.name.substr(0, c.name.size() - 3));
      if (b >= 0) p.local[b].position = s.bones[b].rest.position + Vec3(v[0], v[1], v[2]);
    }
  }
  return p;
}

// ------------------------------------------------------------ as script

std::string plainNumber(double n, int decimals) {
  if (!std::isfinite(n)) return "0";
  char buf[64];
  std::snprintf(buf, sizeof buf, "%.*f", decimals, n);
  std::string s = buf;
  if (s.find('.') != std::string::npos) {
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
  }
  if (s == "-0") s = "0";
  return s;
}

namespace {

const char* easeName(Ease e) {
  switch (e) {
    case Ease::kLinear: return "linear";
    case Ease::kIn: return "in";
    case Ease::kOut: return "out";
    case Ease::kInOut: return "in_out";
    case Ease::kSmoother: return "smoother";
    case Ease::kSine: return "sine";
    case Ease::kBack: return "back";
    case Ease::kElastic: return "elastic";
    case Ease::kBounce: return "bounce";
    case Ease::kSpring: return "spring";
  }
  return "in_out";
}

// One number of a channel as written: an angle in degrees, else plain.
std::string written(const Channel& c, double n) {
  if (!c.angle) return plainNumber(n);
  std::string d = plainNumber(n * 180.0 / 3.14159265358979323846);
  return d == "0" ? d : d + " deg";
}

std::string written(const Channel& c, const float* v) {
  if (c.size == 1) return written(c, v[0]);
  std::string s = c.size == 3 ? "vec(" : "[";  // three numbers are a vec; any other count is a list
  for (int i = 0; i < c.size; ++i) s += (i ? ", " : "") + written(c, v[i]);
  return s + (c.size == 3 ? ")" : "]");
}

std::string wayText(const Key& k) {
  return k.way == Way::kSmooth ? "" : ", ease: \"" + wayName(k.way, k.ease) + "\"";
}

}  // namespace

bool wayByName(const std::string& w, Way& way, Ease& ease) {
  if (w == "smooth") way = Way::kSmooth;
  else if (w == "line" || w == "straight" || w == "linear") way = Way::kLine;
  else if (w == "hold" || w == "held" || w == "step") way = Way::kHold;
  else if (easeByName(w, ease)) way = Way::kEase;
  else return false;
  return true;
}

std::string wayName(Way way, Ease ease) {
  return way == Way::kSmooth ? "smooth" : way == Way::kLine ? "line" : way == Way::kHold ? "hold" : easeName(ease);
}

Json clipJson(const Clip& clip) {
  Json o = Json::object();
  o.set("name", Json(clip.name)), o.set("for", Json(clip.skeleton));
  o.set("rate", Json(clip.rate)), o.set("length", Json(clip.length)), o.set("duration", Json(clip.duration()));
  o.set("loop", Json(std::string(clip.repeat == Repeat::kLoop ? "loop" : clip.repeat == Repeat::kBackAndForth ? "back and forth" : "once")));
  Json channels = Json::array();
  for (const Channel& c : clip.channels) {
    Json ch = Json::object();
    ch.set("name", Json(c.name)), ch.set("size", Json(c.size)), ch.set("angle", Json(c.angle));
    Json keys = Json::array();
    auto numbers = [&](const float* v) {
      Json a = Json::array();
      for (int i = 0; i < c.size; ++i) a.push(Json(static_cast<double>(v[i])));
      return a;
    };
    const bool cyclic = clip.repeat == Repeat::kLoop;
    const double period = clip.duration();
    for (size_t i = 0; i < c.keys.size(); ++i) {
      const Key& k = c.keys[i];
      Json key = Json::object();
      key.set("t", Json(k.time)), key.set("v", numbers(k.v)), key.set("way", Json(wayName(k.way, k.ease)));
      if (k.free) key.set("in", numbers(k.in)), key.set("out", numbers(k.out));
      // the slopes the curve has at this key now (worked out, or its own): for the editor's handles; not read back
      float in[4], out[4];
      for (int n = 0; n < c.size; ++n) in[n] = c.slope(static_cast<int>(i), n, false, cyclic, period), out[n] = c.slope(static_cast<int>(i), n, true, cyclic, period);
      key.set("slopeIn", numbers(in)), key.set("slopeOut", numbers(out));
      keys.push(key);
    }
    ch.set("keys", keys);
    channels.push(ch);
  }
  o.set("channels", channels);
  return o;
}

bool clipFromJson(const Json& j, Clip& clip, std::string* why) {
  auto fail = [&](const std::string& what) {
    if (why) *why = what;
    return false;
  };
  if (!j.isObject()) return fail("a clip is an object");
  Clip next = clip;  // nothing changes unless all of it reads
  if (j.has("name")) next.name = j["name"].string();
  if (j.has("for")) next.skeleton = j["for"].string();
  if (j.has("rate")) {
    next.rate = j["rate"].number(30);
    if (next.rate <= 0) return fail("a clip's rate is frames a second, above 0");
  }
  if (j.has("length")) next.length = std::max(0.0, j["length"].number());
  if (j.has("loop")) {
    const Json& l = j["loop"];
    const std::string w = l.isString() ? l.string() : l.boolean() ? "loop" : "once";
    if (w == "loop" || w == "yes") next.repeat = Repeat::kLoop;
    else if (w == "back and forth") next.repeat = Repeat::kBackAndForth;
    else if (w == "once" || w == "no") next.repeat = Repeat::kOnce;
    else return fail("a clip's loop is \"once\", \"loop\" or \"back and forth\"");
  }
  if (j.has("channels")) {
    if (!j["channels"].isArray()) return fail("a clip's channels are a list");
    next.channels.clear();
    for (const Json& ch : j["channels"].items()) {
      Channel c;
      c.name = ch["name"].string();
      c.size = static_cast<int>(ch["size"].number(1));
      c.angle = ch["angle"].boolean();
      if (c.name.empty() || c.size < 1 || c.size > 4) return fail("a channel needs a name and 1 to 4 numbers");
      for (const Json& kj : ch["keys"].items()) {
        Key k;
        k.time = kj["t"].number(-1);
        if (k.time < 0) return fail("a key's moment can't be before the clip starts");
        auto numbers = [&](const Json& a, float* into) {
          if (a.isNumber() && c.size == 1) return into[0] = static_cast<float>(a.number()), true;
          if (!a.isArray() || static_cast<int>(a.size()) != c.size) return false;
          for (int i = 0; i < c.size; ++i) into[i] = static_cast<float>(a[static_cast<size_t>(i)].number());
          return true;
        };
        if (!numbers(kj["v"], k.v)) return fail("a key of `" + c.name + "` needs " + std::to_string(c.size) + " number(s)");
        if (kj.has("way") && !wayByName(kj["way"].string(), k.way, k.ease)) return fail("there's no way to arrive called \"" + kj["way"].string() + "\"");
        if (kj.has("in") || kj.has("out")) {
          k.free = true;
          if ((kj.has("in") && !numbers(kj["in"], k.in)) || (kj.has("out") && !numbers(kj["out"], k.out))) return fail("a key's slopes are shaped like its value");
          if (!kj.has("in")) std::copy(k.out, k.out + 4, k.in);
          if (!kj.has("out")) std::copy(k.in, k.in + 4, k.out);
        }
        // kept in order of time; a second key at the same moment replaces the first
        Key& placed = c.set(k.time, k.v);
        const double t = placed.time;
        placed = k, placed.time = t;
      }
      next.channels.push_back(std::move(c));
    }
  }
  clip = std::move(next);
  return true;
}

std::string Clip::script(const std::string& target, const std::string& indent, const std::string& more) const {
  std::string out = indent + "clip " + target;
  if (!skeleton.empty()) out += ", for: \"" + skeleton + "\"";
  if (length > 0) out += ", length: " + plainNumber(length) + " s";
  if (rate != 30) out += ", rate: " + plainNumber(rate);
  if (repeat == Repeat::kLoop) out += ", loop: yes";
  if (repeat == Repeat::kBackAndForth) out += ", loop: \"back and forth\"";
  out += more + "\n";
  // every moment that has a key, in order
  std::vector<double> moments;
  for (const Channel& c : channels)
    for (const Key& k : c.keys) moments.push_back(k.time);
  std::sort(moments.begin(), moments.end());
  moments.erase(std::unique(moments.begin(), moments.end(), [](double a, double b) { return std::fabs(a - b) <= 1e-4; }), moments.end());
  for (double m : moments) {
    // values that arrive the same way share a line; a key with its own slopes has its own
    struct Line { std::string way, text; };
    std::vector<Line> lines;
    const std::string head = indent + "  key " + plainNumber(m) + " s";
    for (const Channel& c : channels) {
      int i = c.find(m);
      if (i < 0) continue;
      const Key& k = c.keys[i];
      const bool shown = c.name == "visible";  // seen or not: yes or no, and always held
      const std::string value = ", " + c.name + ": " + (shown ? (k.v[0] > 0.5f ? "yes" : "no") : written(c, k.v));
      if (k.free) {
        lines.push_back({"", head + value + ", in: " + written(c, k.in) + ", out: " + written(c, k.out) + wayText(k)});
        lines.back().way = "\x01";  // never shared
        continue;
      }
      const std::string way = shown ? "" : wayText(k);
      auto same = std::find_if(lines.begin(), lines.end(), [&](const Line& l) { return l.way == way; });
      if (same == lines.end()) lines.push_back({way, head + value});
      else same->text += value;
    }
    for (const Line& l : lines) out += l.text + (l.way == "\x01" ? "" : l.way) + "\n";
  }
  return out;
}

// ------------------------------------------------- bend, side and twist

Quat turnFromBendSideTwist(Vec3 bst) {
  const float swing = std::sqrt(bst.x * bst.x + bst.y * bst.y);
  Quat s;
  if (swing > 1e-8f) s = Quat::axisAngle({bst.x / swing, 0, bst.y / swing}, swing);
  return (s * Quat::axisAngle({0, 1, 0}, bst.z)).normalized();
}

Vec3 bendSideTwistFromTurn(Quat q, float nearTwist) {
  q = q.normalized();
  // the twist is the part of the turn about the bone's length; what is left is the swing
  const float tl = std::sqrt(q.y * q.y + q.w * q.w);
  Quat twist;
  float twistAngle = 0;
  if (tl > 1e-7f) {
    twist = Quat{0, q.y / tl, 0, q.w / tl};
    twistAngle = 2 * std::atan2(twist.y, twist.w);
  }
  const Quat swing = q * twist.conjugate();
  const float sl = std::sqrt(swing.x * swing.x + swing.z * swing.z);
  float bend = 0, side = 0;
  if (sl > 1e-8f) {
    const float angle = 2 * std::atan2(sl, std::fabs(swing.w));
    const float sign = swing.w < 0 ? -1.0f : 1.0f;
    bend = sign * swing.x / sl * angle, side = sign * swing.z / sl * angle;
  }
  // the twist nearest the one asked for (a full turn more or less is the same turn)
  const float turn = 2 * kPi;
  twistAngle += turn * std::round((nearTwist - twistAngle) / turn);
  return {bend, side, twistAngle};
}

}  // namespace loop::anim
