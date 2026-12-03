// The role-playing kit's fighting (fight.h).
#include "engine/game/fight.h"

#include <algorithm>
#include <cmath>

namespace loop::game {

bool Gauge::spend(float amount) {
  if (amount > value + 1e-4f) return false;
  value = std::max(0.0f, value - amount);
  idle = 0;
  return true;
}

void Gauge::drain(float amount) {
  if (amount <= 0) return;
  value = std::max(0.0f, value - amount);
  idle = 0;
}

void Gauge::update(float dt) {
  idle += dt;
  if (idle >= delay && regen > 0) value = std::min(max, value + regen * max * dt);
}

Vec3 Fighter::at(float ago, float now) const {
  if (trail.empty() || ago <= 0) return position;
  const float when = now - ago;
  // the trail is oldest first; find the two places either side of `when`
  if (when <= trail.front().first) return trail.front().second;
  for (size_t i = trail.size(); i-- > 0;) {
    if (trail[i].first <= when) {
      if (i + 1 >= trail.size()) return trail[i].second;
      const auto& a = trail[i];
      const auto& b = trail[i + 1];
      float k = (when - a.first) / std::max(b.first - a.first, 1e-5f);
      return vlerp(a.second, b.second, std::clamp(k, 0.0f, 1.0f));
    }
  }
  return position;
}

bool inReach(Vec3 from, Vec3 dir, const Swing& s, Vec3 target, float radius) {
  Vec3 d = target - from;
  if (std::fabs(d.y) > 2.5f) return false;  // well above or below: a different floor
  d.y = 0;
  float dist = length(d);
  if (dist - radius > s.reach) return false;
  if (s.all || dist < 0.05f) return true;
  Vec3 f = normalize(Vec3(dir.x, 0, dir.z));
  if (s.thrust) {
    float along = dot(d, f);
    if (along < -radius) return false;
    float side = length(d - f * along);
    return side <= s.width + radius;
  }
  // the arc, widened by the target's size seen from here
  float half = radians(std::clamp(s.arc, 1.0f, 360.0f)) * 0.5f + std::atan2(radius, std::max(dist, 0.05f));
  float cosAng = dot(d, f) / dist;
  return cosAng >= std::cos(std::min(half, kPi));
}

int Arena::add(Fighter f) {
  f.shown = f.health;
  fighters_.push_back(std::move(f));
  return count() - 1;
}

void Arena::strike(int f, const Swing& s, Vec3 dir) {
  if (f < 0 || f >= count()) return;
  cancel(f);
  Strike st;
  st.fighter = f;
  st.swing = s;
  st.swing.strikes = std::max(1, s.strikes);
  if (lengthSq(Vec3(dir.x, 0, dir.z)) > 1e-6f) st.dir = normalize(Vec3(dir.x, 0, dir.z)), st.committed = true;
  strikes_.push_back(std::move(st));
}

void Arena::cancel(int f) {
  strikes_.erase(std::remove_if(strikes_.begin(), strikes_.end(), [f](const Strike& s) { return s.fighter == f; }), strikes_.end());
}

const Strike* Arena::striking(int f) const {
  for (const Strike& s : strikes_)
    if (s.fighter == f) return &s;
  return nullptr;
}

int Arena::phase(int f) const {
  const Strike* s = striking(f);
  if (!s) return -1;
  if (s->t < s->swing.windup) return 0;
  if (s->t < s->swing.windup + s->swing.active) return 1;
  return 2;
}

Vec3 Arena::lunge(int f, float dt) const {
  const Strike* s = striking(f);
  if (!s || s->swing.lunge <= 0 || s->swing.active <= 0) return Vec3(0);
  // the lunge runs over the window, starting a little before it (the step in)
  float start = s->swing.windup * 0.8f, len = s->swing.active + s->swing.windup * 0.2f;
  float a = std::clamp((s->t - start) / len, 0.0f, 1.0f), b = std::clamp((s->t + dt - start) / len, 0.0f, 1.0f);
  if (b <= a) return Vec3(0);
  Vec3 dir = s->committed ? s->dir : fighter(f).forward();
  return dir * (s->swing.lunge * (b - a));
}

Hit Arena::hurt(int target, float amount, int attacker, bool crit, float stagger) {
  Hit h;
  h.attacker = attacker, h.target = target, h.crit = crit;
  if (target < 0 || target >= count()) return h;
  Fighter& t = fighter(target);
  if (!t.alive) return h;
  float a = std::floor(amount);
  if (t.blocking) a = std::floor(a * (1 - t.block)), h.blocked = true;
  h.amount = std::max(a, amount > 0 ? 1.0f : 0.0f);
  h.at = t.position + Vec3(0, t.height * 0.75f, 0);
  if (onHit) onHit(h);
  t.health = std::max(0.0f, t.health - h.amount);
  t.flash = 0.12f;
  t.lastHurt = time_;
  t.lastAttacker = attacker;
  if (stagger > 0 && !h.blocked) t.stagger = std::max(t.stagger, stagger);
  if (t.health <= 0) {
    t.alive = false;
    h.killed = true;
    // its own swing ends (marked, not erased: hits land while swings are walked)
    for (Strike& s : strikes_)
      if (s.fighter == target) s.t = 1e9f;
    deaths.push_back(target);
  }
  hits.push_back(h);
  return h;
}

void Arena::heal(int f, float amount) {
  if (f < 0 || f >= count()) return;
  Fighter& t = fighter(f);
  if (!t.alive) return;
  t.health = std::min(t.maxHealth, t.health + amount);
  t.shown = std::max(t.shown, t.health);
}

void Arena::revive(int f, Vec3 at) {
  if (f < 0 || f >= count()) return;
  Fighter& t = fighter(f);
  t.alive = true;
  t.health = t.shown = t.maxHealth;
  t.position = at;
  t.stagger = t.flash = 0;
  t.trail.clear();
  cancel(f);
}

void Arena::tryHit(Strike& s, int target, Rng& rng) {
  Fighter& a = fighter(s.fighter);
  Fighter& t = fighter(target);
  if (target == s.fighter || !t.alive || !t.hittable || t.team == a.team) return;
  if (std::find(s.struck.begin(), s.struck.end(), target) != s.struck.end()) return;
  if (!inReach(a.position, s.dir, s.swing, t.position, t.radius)) return;
  s.struck.push_back(target);  // once a strike, rolled or not
  if (t.invulnerable > 0) return;
  bool crit = a.crit > 0 && rng.uniform() < a.crit;
  float amount = std::floor(a.power * s.swing.factor) * (crit ? a.critFactor : 1.0f);
  Hit h = hurt(target, amount, s.fighter, crit, s.swing.stagger);
  if (s.swing.push > 0 && !h.blocked) {
    Vec3 away = t.position - a.position;
    away.y = 0;
    if (lengthSq(away) > 1e-6f) t.position += normalize(away) * s.swing.push;
  }
}

void Arena::update(float dt, Rng& rng) {
  time_ += dt;
  for (Fighter& f : fighters_) {
    f.invulnerable = std::max(0.0f, f.invulnerable - dt);
    f.flash = std::max(0.0f, f.flash - dt);
    f.stagger = std::max(0.0f, f.stagger - dt);
    // the bar's white chunk waits a moment, then follows health down
    if (f.shown < f.health) f.shown = f.health;
    else if (time_ - f.lastHurt > 0.5f) f.shown = std::max(f.health, f.shown - f.maxHealth * 0.8f * dt);
    // the trail: a place every 1/20 s, the last 1.5 s
    if (f.trail.empty() || time_ - f.trail.back().first >= 0.05f) f.trail.push_back({time_, f.position});
    while (f.trail.size() > 2 && time_ - f.trail.front().first > 1.5f) f.trail.pop_front();
  }
  for (size_t i = 0; i < strikes_.size(); ++i) {
    Strike& s = strikes_[i];
    Fighter& a = fighter(s.fighter);
    if (!a.alive) {
      s.t = 1e9f;
      continue;
    }
    if (a.stagger > 0) {  // a staggered body loses its swing
      s.t = 1e9f;
      continue;
    }
    float before = s.t;
    s.t += dt;
    const Swing& w = s.swing;
    float open = w.windup, close = w.windup + w.active;
    if (s.t >= open && before < close) {
      if (!s.committed) s.dir = a.forward(), s.committed = true;
      // the window holds `strikes` strikes; each may hit a target again
      int which = w.active > 0 ? std::min(w.strikes - 1, static_cast<int>((std::min(s.t, close - 1e-5f) - open) / (w.active / w.strikes))) : 0;
      if (which != s.strike) s.strike = which, s.struck.clear();
      for (int t = 0; t < count(); ++t) tryHit(s, t, rng);
    }
  }
  strikes_.erase(std::remove_if(strikes_.begin(), strikes_.end(), [](const Strike& s) { return s.t >= s.swing.length(); }), strikes_.end());
}

}  // namespace loop::game
