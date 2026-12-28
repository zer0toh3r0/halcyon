#include "missions/Race.hpp"
#include "ui/Dash.hpp"
#include "audio/Signal.hpp"
namespace HAL {
static bool near2(vec3 a, vec3 b, float r, float h = 3) { return len2(flat(a - b)) < r * r && fabsf(a.y - b.y) < h; }

// In-place service only when the player actually earns a race gate.
// Leave the car's identity, motion, inputs, fuel, paint and heat intact.
void RaceSession::serviceGate() {
  Vehicle *c = mine();
  if (!c || !c->on || c->wrecked) return;
  bool worn = c->health < 1.f || c->broken || c->loose || c->soft || c->dent >= 0 ||
              c->burn > 0 || c->fireT > 0 || c->boil != 0 || c->stuck > 0 || (c->lights & VL_FIRE);
  for (float v : c->toe) worn |= v != 0;
  const int horn = c->stuck <= 0 ? c->lights & VL_HORN : 0;
  mend(*c);
  c->lights |= horn;
  c->hitV = 0;
  c->fatalBy = DR_NONE;
  memset(c->pin, 0, sizeof c->pin);
  if (worn) repaired(*c);
}

// 0 on the way, 1 finished; race.place tells how. Rivals wait for a player who falls behind and hurry after one who leads.
int RaceSession::step(float dt, const char *what) {
  Race &q = race;
  if (q.count > 0) {
    float c = q.count;
    q.count -= dt;
    own = true;
    if (Vehicle *m = mine()) {
      m->v = vec3{0, std::min(0.f, m->v.y), 0};
      m->in = VehCtl();
      m->in.hand = true;
    }
    for (int i = 3; i >= 1; i--)
      if (c > i && q.count <= i) {
        dash.say(std::to_string(i), "", 0xffc020, .8f);
        play(SX_BELL, .5f, 0, .8f);
      }
    if (q.count <= 0) {
      own = false;
      dash.say("GO!", "", 0x7af08a, .9f);
      play(SX_BELL, .8f, 0, 1.4f);
    }
    for (auto &f : q.foe)
      if (Vehicle *c = veh(f.slot)) {
        c->mode = VM_SIM;
        c->driver = DR_RACER;
        c->engine = true;
        c->in = VehCtl();
        c->in.hand = true;
      }
    dash.task = what;
    return 0;
  }
  q.t += dt;
  vec3 G = q.g(q.at);
  float me = q.along(q.at, player);
  q.liftT -= dt;
  if (const Vehicle *m = mine())
    if (m->up().y > .9f && (q.trail.empty() || len(flat(m->p - q.trail.back().p)) > 8)) {
      q.trail.push_back({m->p, norm(flat(q.trail.empty() ? m->fwd() : m->p - q.trail.back().p)), q.at});
      if (q.trail.size() > 24) q.trail.erase(q.trail.begin());
    }
  if (!q.over && (!q.registeredGrid || mine()) && near2(G, player, q.R, 6)) {
    q.at++;
    serviceGate();
    play(SX_CHECKPOINT, .6f);
    if (q.at > q.last()) q.over = true;
  }
  // Publish the current target after the transition. A checkpoint that
  // has just paid out must not stay on the map for an extra frame.
  if (!q.over) goal(q.g(q.at), what, q.R * .55f);
  q.place = 1 + q.home;
  for (auto &f : q.foe) {
    Vehicle *c = veh(f.slot);
    if (!c || c->wrecked || f.in) continue;
    if (c->driver < 0) c->driver = DR_RACER;
    vec3 g = q.g(f.at), nx = q.g(std::min(f.at + 1, q.last()));
    float s = q.along(f.at, c->p);
    if (s > me && !q.over) q.place++;
    // one who got stuck far behind and out of sight turns up again in the mirror: on the player's own trail, 140 meters back
    if (s < me && q.liftT <= 0 && q.trail.size() > 18 && len2(flat(c->p - player)) > 260 * 260) {
      const Race::Mark &w = q.trail[q.trail.size() - 18];
      if (dot(flat(w.p - player), yawDir(cameraYaw)) < -40 && roadClear(w.p)) {
        c->p = w.p + vec3{0, .1f, 0};
        c->q = qaxis({0, 1, 0}, -atan2f(w.d.z, w.d.x));
        c->v = w.d * 18;
        c->w = {0, 0, 0};
        f.at = w.at;
        f.d = Driver();
        g = q.g(f.at);
        nx = q.g(std::min(f.at + 1, q.last()));
        q.liftT = 9;
      }
    }
    float lead = (f.at - q.at) * 250.f + len(flat(G - player)) - len(flat(g - c->p));
    if (q.registeredGrid && !q.over) {
      // Consecutive Underline gates may be 78 or 204 metres apart.
      // Compare both cars to the same physical station. Crossing a
      // checkpoint must not add 250 fictional metres to a six metre gap.
      const int front=std::max(q.at,f.at);
      auto remaining=[&](int at,vec3 p){
        float metres=len(flat(q.g(at)-p));
        for(int j=at;j<front;++j)metres+=len(flat(q.g(j+1)-q.g(j)));
        return metres;
      };
      lead=remaining(q.at,player)-remaining(f.at,c->p);
    }
    const float top=f.top * clampf(1 - lead / 400, .5f, 1.1f);
    f.d.drive(*c, g, norm(flat(nx - g)) * 6, top, true, dt);
    if (near2(g, c->p, std::max(9.f, q.R), 7)) {
      if (++f.at > q.last()) {
        f.in = true;
        f.place = ++q.home;
      }
    }
    dash.blip(c->p, 0xff6a3a, BI_ENEMY, true);
  }
  if (!q.foe.empty()) {
    dash.countName = "PLACE";
    dash.count = q.place;
    dash.countMax = (int)q.foe.size() + 1;
  }
  return q.over ? 1 : 0;
}

} // namespace HAL
