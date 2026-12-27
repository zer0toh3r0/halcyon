// ---- police and gangsters: how they act (what they are is in 53_police.inc) ----
static float pilotRisk(int slot, vec3 &p, vec3 &v) {
  if (slot > NPC_ALL) return -1;
  if (slot == NPC_ALL) {
    if (hero.mode != PM_FOOT && hero.mode != PM_BOARD && hero.mode != PM_RAGDOLL) return 0;
    p = hero.p;
    v = hero.v;
    return .45f;
  }
  const auto &n = life.npc[slot];
  if (!n.on) return 0;
  p = n.p;
  v = n.rag >= 0 ? vec3{0, 0, 0} : n.v;
  return n.rag >= 0 ? .7f : .32f;
}
static vec3 slower(vec3 v, float most) {
  float l = len(v);
  return l > most ? v * (most / l) : v;
}
static vec3 turned(vec3 d, float a) {
  float c = cosf(a), s = sinf(a);
  return {d.x * c - d.z * s, d.y, d.x * s + d.z * c};
}  // about the vertical, positive to the right

// ---- people ----
int Police::person(int role, vec3 p, float yaw, int weapon, int un) {
  for (int k = 0; k < LAW_N; k++)
    if (!a[k].on) {
      Actor n;
      n.on = true;
      n.role = role;
      n.id = 20000 + (++ids % 9000);
      n.p = p;
      n.p.y = W.ground(p.x, p.z, p.y + .8f).y;
      n.yaw = yaw;
      n.dir = yawDir(yaw);
      n.weapon = weapon;
      n.unit = un;
      n.hp = role == AR_SWAT ? 1.1f : .6f;
      n.fire = r.r(.4f, 1.3f);
      n.phase = r.r(0, 6);
      n.job = Actor::HUNT;
      n.hostile = true;
      n.look = roleLook(RL_COP, r);
      if (role == AR_SWAT) {
        n.look.hatT = 7;
        n.look.hat = n.look.top = rgb(0x14161a);
        n.look.pants = rgb(0x181a1f);
        n.look.topT = 5;
        n.look.top = rgb(0x1d2025);
        n.look.top2 = rgb(0x0c0d10);
        n.look.wear = WR_BELT;
        n.look.baggy = 1.3f;
        n.look.shoeT = 2;
        n.look.shoe = rgb(0x0e0e10);
        n.look.glasses = true;
        n.look.belly = 0;
      }
      a[k] = n;
      auto &o = life.npc[NPC_N + k];
      o = {};
      o.on = true;
      o.id = n.id;
      o.p = n.p;
      o.yaw = yaw;
      dress(k, n.look);
      return k;
    }
  return -1;
}
void Police::dress(int k, const Look &l) { a[k].look = life.npc[NPC_N + k].look = faces[a[k].id & 63] = l; }
int Police::thug(vec3 p, float yaw, int weapon, const Look &k, bool hostile, float hp) {
  int i = person(AR_THUG, p, yaw, weapon);
  if (i < 0) return -1;
  dress(i, k);
  a[i].hostile = hostile;
  a[i].job = hostile ? Actor::HUNT : Actor::BEAT;
  a[i].hp = hp;
  return NPC_N + i;
}
void Police::drop(int k) {
  Actor &n = a[k];
  if (n.rag >= 0) ragOf[n.rag] = -1;
  n.on = false;
  n.rag = -1;
  life.npc[NPC_N + k].on = false;
}
void Police::say(Actor &n, const char *s, float t) {
  if (n.sayT > 0) return;
  n.say = s;
  n.sayT = t;
  if (len(n.p - hero.p) < 30) noiseAt(SX_SHOUT, n.p + vec3{0, 1.6f, 0}, .5f, n.look.fem ? 1.5f : r.r(.86f, 1.05f));
}

// Somebody strikes or shoots one of them. dmg 0..1 of an ordinary man's health.
void Police::hit(int k, vec3 at, vec3 dv, float dmg) {
  Actor &n = a[k];
  if (!n.on) return;
  n.struck = gTime;
  n.hp -= dmg;
  if (n.gang >= 0 && dmg > .02f) {
    ::HAL::fx.blood(at, norm(dv + vec3{0, .5f, 0}), clampf(1.0f + dmg * 5.f, 1.0f, 7.f));
    n.fightT = 2.6f;
  }
  n.react = 1;
  n.hold = 0;
  n.duck = 0;
  if (n.role == AR_THUG && !n.hostile) {
    n.hostile = true;
    n.job = Actor::HUNT;
  }
  if (n.hp <= 0 && !n.out) {
    n.out = true;
    if (n.gang >= 0) ::HAL::fx.bloodMark(n.p, {0, 1, 0}, .34f, .8f);
    if (n.unit >= 0) u[n.unit].t = 0;
    n.unit = -1;
  }
  if (n.rag < 0 && (n.out || len(dv) > (n.role == AR_SWAT ? 6.f : 3.4f))) {
    for (int i = 0; i < RAG_ALL - RAG_N; i++)
      if (ragOf[i] < 0) {
        n.rag = i;
        ragOf[i] = k;
        rag[i].start(walkSkel(n.p, n.yaw, n.phase, n.sp, 0, 0, false, n.look, n.id), n.v);
        break;
      }
    if (n.rag < 0) {
      n.stun = 1.2f;
      if (n.out) n.downT = .01f;
    }
  }
  if (n.rag >= 0) {
    Ragdoll &g = rag[n.rag];
    if (g.upT >= 0) g.start(g.skel(n.look), {0, 0, 0});
    g.hit(at, dv);
  } else {
    n.v += flat(dv) * .5f;
    n.stun = std::max(n.stun, .28f + .1f * len(dv));
    n.swing = -1;
  }
}

vec3 Police::outOfCars(vec3 p, float r) {
  for (auto &c : cars.v) {
    if (!c.on || fabsf(c.p.x - p.x) > 7 || fabsf(c.p.z - p.z) > 7 || !carNear(c, p, r)) continue;
    vec3 l = c.local(p), h = c.s().half;
    if (l.y > c.s().cy + h.y || l.y < -1.6f || fabsf(l.x) > h.x + r || fabsf(l.z) > h.z + r) continue;
    float x = h.x + r - fabsf(l.x), z = h.z + r - fabsf(l.z);
    if (x < z)
      l.x += sgn(l.x) * x;
    else
      l.z += sgn(l.z) * z;
    vec3 q = c.at(l);
    p.x = q.x;
    p.z = q.z;
  }
  return p;
}
// Which way to walk to get on in direction d: straight on, or along whatever stands in the way.
vec3 Police::course(Actor &n, vec3 d, float L) {
  vec3 o = n.p + vec3{0, .75f, 0};
  auto open = [&](vec3 w, float l) { return W.ray(o, w, l, true) >= l && carsRay(o, w, l) >= l; };
  if (open(d, L)) {
    n.turn = 0;
    return d;
  }
  const int s0 = n.turn ? n.turn : open(turned(d, .9f), 2.6f) ? 1 : -1;
  for (float g : {.5f, .95f, 1.4f, 1.9f, 2.5f})
    for (int s : {s0, -s0}) {
      if (s != s0 && n.turn) continue;
      vec3 w = turned(d, g * s);
      if (open(w, 1.5f)) {
        n.turn = s;
        return w;
      }
    }
  n.turn = -s0;
  return -d;
}
void Police::go(Actor &n, vec3 to, float sp, float dt, bool face) {
  if(n.look.lcRole==C_HOUR)sp=std::min(sp,2.1f);
  vec3 e = flat(to - n.p), w{0, 0, 0};
  float l = len(e);
  if (l > .12f && sp > 0 && n.stun <= 0) {
    if ((n.probe -= dt) <= 0) {
      n.probe = .12f;
      n.dir = course(n, e / l, std::min(l, 3.2f));
    }
    w = n.dir * std::min(sp, l * 4);
  }
  n.v = lerpM(flat(n.v), w, 1 - expf(-7 * dt));
  vec3 q = n.p + n.v * dt, nn;
  for (int i = 0; i < LAW_N; i++)
    if (a[i].on && !a[i].out && &a[i] != &n) {
      vec3 s = flat(q - a[i].p);
      float m = len(s);
      if (m < .62f && m > .01f) q += s * ((.62f - m) * .12f / m);
    }
  W.collide(q, .3f, .45f, 1.6f, nn);
  q = outOfCars(q, .3f);
  n.v = slower(flat(q - n.p) / dt, 9);
  q.y = n.p.y;
  float g = W.ground(q.x, q.z, n.p.y + .5f).y;
  q.y = g > n.p.y ? g : std::max(g, n.p.y - 7 * dt);
  n.p = q;
  n.sp = len(n.v);
  n.phase += n.sp * dt * TAU / strideOf(n.sp);
  if (face && n.sp > .3f) n.yaw = lerpAng(n.yaw, atan2f(n.v.z, n.v.x), 1 - expf(-9 * dt));
}

// ---- fighting ----
// Where to aim: at his chest, or at the car he sits in, or at one of its tyres.
vec3 Police::mark(bool tyre) {
  if (hero.veh < 0 || hero.mode != PM_CAR) return hero.p + vec3{0, hero.mode == PM_RAGDOLL ? .3f : hero.mode == PM_BIKE ? 1.0f : 1.15f, 0};
  const Vehicle &c = cars.v[hero.veh];
  return tyre ? c.at(wheelHub(c.kind, 2 + r.i(2), c.susp[2], nullptr)) : c.at({r.r(-.6f, .5f), c.s().cy + .25f, 0});
}
bool Police::lineFree(vec3 o, vec3 to, int self) {
  vec3 d = to - o;
  float L = len(d);
  d = d / std::max(L, .1f);
  if (!W.clear(o, to)) return false;
  for (int i = 0; i < NPC_ALL; i++) {
    const auto &n = life.npc[i];
    if (!n.on || i == self) continue;
    vec3 e = n.p + vec3{0, 1, 0} - o;
    float t = dot(e, d);
    if (t < .3f || t > L - .4f) continue;
    e -= d * t;
    if (e.x * e.x + e.z * e.z < .2f && fabsf(e.y) < 1.1f) return false;
  }
  int c = -1;
  float t = carsRay(o, d, L, &c);
  return t > L - 1.5f || c == hero.veh;
}
void Police::shoot(int k) {
  Actor &n = a[k];
  const bool smg = n.weapon == WP_SMG, tyre = hero.stars() >= 4 && n.role != AR_THUG && r.chance(.35f);
  vec3 to = mark(tyre), f = yawDir(n.yaw), o = eye(n) + f * .62f + vec3{-f.z, 0, f.x} * .14f - vec3{0, .14f, 0};
  float d = len(to - o), hv = len(hero.riding() ? hero.v * .5f : hero.v),
        ok = lerpM(.42f, .10f, sat((d - 4) / 26)) *
             (hv > 5      ? .5f
              : hv > 2.5f ? .75f
                          : 1) *
             (smg ? .62f : 1) * (n.shots == 0 ? .25f : 1) *
             (dot(norm(flat(n.p - hero.p)), norm(flat(hero.look) + vec3{1e-3f, 0, 0})) < .3f ? .5f : 1);  // from behind his back they seldom hit
  n.shots++;
  n.flash = .05f;
  n.kick = 1;
  vec3 e = norm(to - o), sd{-e.z, 0, e.x};
  if (!r.chance(ok)) to += sd * (r.r(.5f, 1.3f) * (r.chance(.5f) ? 1 : -1)) + vec3{0, r.r(-.1f, .7f), 0};
  e = norm(to - o);
  noiseAt(smg ? SX_SMG : SX_SHOT, o, .75f, r.r(.9f, 1.02f));
  fx.flash(o + e * .2f, e);
  gEvents.push(EV_SHOT, o, 1, NPC_N + k, n.role == AR_THUG ? DR_GANG : DR_COP);
  float t = player.bullet(o, e, 70, (smg ? .13f : .22f) * (hero.mode == PM_CAR ? .5f : 1.f), n.role == AR_THUG ? DR_GANG : DR_COP, NPC_N + k);
  if (tyre && hero.veh >= 0)
    for (int w = 0; w < 4; w++)
      if (len(o + e * t - cars.v[hero.veh].at(wheelHub(cars.v[hero.veh].kind, w, .4f, nullptr))) < .5f && r.chance(.3f)) puncture(hero.veh, w);
}
// Fists, a bat or a nightstick: two at a time come close, the others wait around him.
void Police::brawl(int k, vec3 h, float d, float dt) {
  Actor &n = a[k];
  const bool bat = n.weapon != WP_FISTS;
  const float reach = bat ? 1.35f : 1.0f;
  n.aim = damp(n.aim, 0, 10, dt);
  vec3 e = norm(flat(h - n.p) + vec3{1e-3f, 0, 0});
  if (n.swing >= 0) {
    float at = n.blow == 0 ? .09f : n.blow == 1 ? .13f : n.blow == 2 ? .19f : .26f, t0 = n.swing;
    n.swing += dt;
    go(n, n.p + e * std::max(0.f, d - .8f), 2.4f, dt, false);
    if (t0 < at && n.swing >= at && d < reach + .45f && fabsf(hero.p.y - n.p.y) < 1.1f && !hero.dead && hero.mode != PM_CAR) {
      float hurt = bat ? .085f : n.blow == 2 ? .06f : .035f;
      hero.hurt(hurt * (n.role == AR_THUG ? 1.f : .8f));
      hurtT = 0;
      player.shake = std::max(player.shake, .16f);
      snd.play(SX_PUNCH, .8f, 0, bat ? .8f : r.r(.95f, 1.1f));
      gEvents.push(EV_PUNCH, h + vec3{0, 1.3f, 0}, 1, PED_HERO, n.role == AR_THUG ? DR_GANG : DR_COP);
      if (bat && r.chance(.22f) && hero.mode == PM_FOOT) player.thrown(e * 3.4f + vec3{0, .8f, 0});
    }
    if (n.swing > (bat ? .62f : n.blow == 2 ? .48f : .34f)) {
      n.swing = -1;
      n.fire = !bat && n.blow < 2 && r.chance(.6f) ? .05f : r.r(.55f, 1.5f);
      n.blow = bat ? 4 : n.fire < .1f ? n.blow + 1 : 0;
    }
    return;
  }
  const bool mine = melee < 2;
  if (d < 6) melee += mine;
  vec3 ring = h - turned(e, sinf(gTime * .35f + k * 2.4f) * 1.0f) * (mine ? reach * .85f : 2.7f);
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-(d < 4 ? 9 : 0) * dt));
  go(n, d > 4 ? h : ring, d > 4 ? (n.role == AR_THUG ? 5.4f : 5.7f) : mine ? 3 : 1.8f, dt, d > 4);
  if (d < 3) n.fire -= dt;
  if (mine && d < reach + .3f && n.fire <= 0 && n.stun <= 0) {
    n.swing = 0;
    n.blow = bat ? 4 : n.blow > 2 ? 0 : n.blow;
    snd.play(SX_SWING, .4f, 0, bat ? .8f : 1.1f);
  }
}
void Police::shootout(int k, vec3 h, float d, float dt) {
  Actor &n = a[k];
  const int most[] = {1, 1, 2, 3, 3, 4};
  const float R = n.weapon == WP_SMG ? 20.f : 16.f;
  vec3 e = norm(flat(h - n.p) + vec3{1e-3f, 0, 0});
  const bool ready = n.sees && d < R * 1.7f && n.stun <= 0;
  n.aim = damp(n.aim, ready && n.duck <= 0 ? 1.f : 0.f, 9, dt);
  n.duck -= dt;
  if ((n.think -= dt) <= 0) {  // a new place to stand: behind a car, a step aside, or closer
    n.think = r.r(1.1f, 2.3f);
    n.block = -1;
    const vec3 m = mark(), tall{0, 1.38f, 0};
    n.post = n.p + e * (d > R * .8f ? 4.f : d < 5 ? -3.f : 0.f);
    auto clearAt = [&](vec3 q) { return lineFree(q + tall + norm(m - q - tall) * .5f, m, NPC_N + k); };
    if (!clearAt(n.post) || r.chance(.6f))
      for (int i = 0; i < 6; i++) {
        vec3 q = n.p + turned(e, ((i + n.id) & 1 ? 1.4f : -1.4f)) * (1.2f + i * .9f) + e * r.r(-1.5f, 1.5f);
        if (len(q - h) > 4 && clearAt(q)) {
          n.post = q;
          break;
        }
      }
    float best = 9;
    if (n.job != Actor::POST)
      for (auto &c : cars.v)
        if (c.on && c.id != hero.veh && c.s().cls == VC_CAR && len(c.v) < .5f && !c.wrecked && len(c.p - n.p) < 14) {
          vec3 w = norm(flat(c.p - h)), q = c.p + w * (fabsf(dot(w, c.fwd())) * c.s().half.x + fabsf(dot(w, c.right())) * c.s().half.z + .55f) +
                                            turned(w, PI / 2) * ((k % 4 - 1.5f) * .95f);
          float g = len(flat(q - n.p)), x = len(flat(q - h));
          if (g < best && x > 5 && x < R * 1.2f && clearAt(q)) {
            best = g;
            n.post = q;
            n.block = c.id;
          }
        }
  }
  const bool shelter = n.block >= 0 && len(flat(n.post - n.p)) < .7f;
  n.crouch = damp(n.crouch, shelter && n.duck > 0 ? 1.f : ready && n.sp < .5f ? .28f : 0.f, 6, dt);
  if (!n.sees || d > R * 1.4f) {
    if (n.job == Actor::POST)
      go(n, n.p, 0, dt);
    else
      go(n, h, n.role == AR_SWAT ? 5.0f : 5.6f, dt);
    return;
  }
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-10 * dt));
  go(n, n.job == Actor::POST ? n.p : n.post, len(flat(n.post - n.p)) > 3 ? 4.6f : 1.7f, dt, false);
  vec3 m = mark();
  n.pitch = damp(n.pitch, atan2f(m.y - eye(n).y + .1f, std::max(1.f, d)), 9, dt);
  n.at = m;
  n.fire -= dt;
  if (n.aim > .85f && n.fire <= 0 && shooters < most[std::min(5, hero.stars())] + (n.role == AR_THUG) && !hero.dead && !hero.busted &&
      hero.mode != PM_RAGDOLL) {
    n.open = lineFree(eye(n) - vec3{0, .24f, 0}, m, NPC_N + k);
    if (!n.open) {
      n.fire = .4f;
      n.think = std::min(n.think, .15f);
      return;
    }
    shoot(k);
    if (n.weapon == WP_SMG && ++n.blow % 4)
      n.fire = .11f;
    else {
      n.fire = r.r(.95f, 1.7f);
      if (n.block >= 0 && r.chance(.5f)) n.duck = r.r(.9f, 1.7f);
    }
  }
  if (n.fire < 1.0f && n.aim > .5f && n.open) shooters++;
}

// A crewman's pistol round at another crewman. The same bullet machinery the
// player and the police use resolves the hit; only the crew lists differ.
void Police::gangShoot(int k, int target, int by) {
  Actor &n = a[k];
  if (target < 0 || target >= LAW_N) return;
  const Actor &t = a[target];
  if (!t.on || t.out) return;
  const bool smg = n.weapon == WP_SMG;
  const vec3 f = yawDir(n.yaw), o = eye(n) + f * .58f + vec3{-f.z, 0, f.x} * .14f - vec3{0, .14f, 0};
  vec3 to = t.p + vec3{0, t.rag >= 0 ? .45f : 1.1f, 0};
  vec3 e = norm(to - o);
  const float d = len(to - o), sd = r.r(.5f, 1.3f) * (r.chance(.5f) ? 1.f : -1.f);
  const float ok = lerpM(.58f, .17f, sat((d - 4) / 28)) * (smg ? .66f : 1.f) * (n.shots == 0 ? .28f : 1.f);
  n.shots++;
  n.flash = .05f;
  n.kick = 1;
  if (!r.chance(ok)) to += vec3{-e.z, 0, e.x} * sd + vec3{0, r.r(-.12f, .55f), 0};
  e = norm(to - o);
  noiseAt(smg ? SX_SMG : SX_SHOT, o, .75f, r.r(.9f, 1.02f));
  fx.flash(o + e * .2f, e);
  gEvents.push(EV_SHOT, o, 1, NPC_N + k, by);
  player.bullet(o, e, 70, smg ? .075f : .14f, by, NPC_N + k);
}
void Police::gangBrawl(int k, int target, vec3 h, float d, float dt) {
  Actor &n = a[k];
  if (target < 0 || target >= LAW_N) return;
  const bool bat = n.weapon != WP_FISTS;
  const float reach = bat ? 1.35f : 1.0f;
  n.aim = damp(n.aim, 0, 10, dt);
  vec3 e = norm(flat(h - n.p) + vec3{1e-3f, 0, 0});
  if (n.swing >= 0) {
    const float at = n.blow == 0 ? .09f : n.blow == 1 ? .13f : n.blow == 2 ? .19f : .26f, t0 = n.swing;
    n.swing += dt;
    go(n, n.p + e * std::max(0.f, d - .8f), 2.4f, dt, false);
    if (t0 < at && n.swing >= at && d < reach + .45f && fabsf(h.y - n.p.y) < 1.1f) {
      Actor &t = a[target];
      if (t.on && !t.out && t.rag < 0 && t.gang != n.gang) {
        hit(target, t.p + vec3{0, 1.15f, 0}, e * (bat ? 2.6f : 2.0f) + vec3{0, .6f, 0}, bat ? .20f : .10f);
        noiseAt(SX_PUNCH, t.p + vec3{0, 1.2f, 0}, .45f, bat ? .8f : r.r(.95f, 1.1f));
      }
    }
    if (n.swing > (bat ? .62f : n.blow == 2 ? .48f : .34f)) {
      n.swing = -1;
      n.fire = r.r(.28f, .7f);
      n.blow = bat ? 4 : n.blow > 2 ? 0 : n.blow;
    }
    return;
  }
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-(d < 4 ? 9 : 0) * dt));
  go(n, d > 4 ? h : h - e * reach * .85f, d > 4 ? 5.4f : 2.8f, dt, d > 4);
  n.fire -= dt;
  if (d < reach + .3f && n.fire <= 0 && n.stun <= 0) {
    n.swing = 0;
    n.blow = bat ? 4 : n.blow > 2 ? 0 : n.blow;
    snd.play(SX_SWING, .4f, 0, bat ? .8f : 1.1f);
  }
}
bool Police::pickGangFoe(int k) {
  Actor &n = a[k];
  if(n.look.lcRole==C_HOUR) {
    n.gangFoe=-1;
    float d=std::min(32.f,len(flat(hero.p-n.p))*.90f);
    for(int j=0;j<LAW_N;j++) {
      const auto &o=a[j];
      if(!o.on||o.out||o.rag>=0||o.gang<0||o.gangRole!=0)continue;
      float reach=len(o.p-n.p);
      if(reach<d && W.clear(eye(n),o.p+vec3{0,1.1f,0}))n.gangFoe=j,d=reach;
    }
    return n.gangFoe>=0;
  }
  if (n.gangFoe >= 0) {
    const Actor &f = a[n.gangFoe];
    if (f.on && !f.out && f.gang >= 0 && f.fightT > 0 && len(flat(f.p - n.p)) < 58.f) return true;
    n.gangFoe = -1;
  }
  if (((k + (int)tick) % 12) != 0) return false;
  int best = -1;
  const bool responding=n.unit>=0 && u[n.unit].on && u[n.unit].zone==-2;
  float bd = responding?52.f:32.f;
  for (int j = 0; j < LAW_N; j++) {
    const Actor &o = a[j];
    if (j == k || !o.on || o.out || o.rag >= 0 || o.gang < 0 || o.gangRole != 0 || o.fightT <= 0) continue;
    const float d = len(flat(o.p - n.p));
    if(d<bd && (responding || W.clear(eye(n),o.p+vec3{0,1.1f,0})))bd=d,best=j;
  }
  if (best < 0) return false;
  const float hd = len(flat(hero.p - n.p));
  if (!hero.heat || hd > 14.f || bd < hd) n.gangFoe = best;
  return n.gangFoe >= 0;
}
void Police::copGangAct(int k, float dt) {
  Actor &n = a[k];
  if (n.gangFoe < 0 || n.gangFoe >= LAW_N) { n.gangFoe = -1; return; }
  Actor &t = a[n.gangFoe];
  const float d = len(flat(t.p - n.p));
  if (!t.on || t.out || t.gang < 0 || (t.fightT <= 0 && n.look.lcRole!=C_HOUR) || d > 58.f) { n.gangFoe = -1; return; }
  const vec3 to = t.p + vec3{0, t.rag >= 0 ? .45f : 1.1f, 0};
  const vec3 e = norm(flat(t.p - n.p) + vec3{1e-3f, 0, 0});
  n.sees = d < 40.f && W.clear(eye(n), to);
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-9 * dt));
  n.pitch = damp(n.pitch, atan2f(to.y - eye(n).y + .1f, std::max(1.f, d)), 9, dt);
  n.at = to;
  n.crouch = damp(n.crouch, 0, 6, dt);
  n.aim = damp(n.aim, n.gun() && n.sees ? 1.f : 0.f, 9, dt);
  n.lost = n.sees ? 0 : n.lost + dt;
  if (n.gun()) {
    if (d > 16.f || !n.sees)
      go(n, t.p - e * 6.5f, 5.2f, dt, true);
    else
      go(n, n.p, 0, dt);
    n.fire -= dt;
    if (n.sees && n.aim > .82f && d < 28.f && n.fire <= 0 && n.stun <= 0) {
      if (n.look.lcRole!=C_HOUR && n.sayT < -4) say(n, r.chance(.5f) ? "Police! Drop the weapon!" : "Break it up! Now!");
      gangShoot(k, n.gangFoe, n.look.lcRole==C_HOUR?DR_GANG:DR_COP);
      n.fire = n.weapon == WP_SMG ? .14f : r.r(.75f, 1.25f);
    }
  } else
    gangBrawl(k, n.gangFoe, t.p, d, dt);
}
void Police::gangAct(int k, float dt) {
  if(LCCrew::returning(k,dt))return;
  Actor &n = a[k];
  const float hd = len(flat(hero.p - n.p));
  n.fightT = std::max(0.f, n.fightT - dt);
  if (n.gangRole != 0) {  // dealers and street girls stand their corner and talk
    n.aim = damp(n.aim, 0, 8, dt);
    n.crouch = damp(n.crouch, 0, 8, dt);
    n.swing = -1;
    go(n, n.p, 0, dt);
    if (hd < 9 && hd > .1f) {
      vec3 e = flat(hero.p - n.p);
      n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-1.5f * dt));
    }
    if (hd < 14 && r.chance(dt * .035f)) say(n, n.gangRole == 1 ? "Best prices on the block." : "Looking for company?", 2.4f);
    return;
  }
  // A rival in the street, or the player if he has taken a side.
  int best = -1;
  float bestD = 60.f;
  for (int j = 0; j < LAW_N; j++) {
    if (j == k) continue;
    const Actor &o = a[j];
    if (!o.on || o.out || o.rag>=0)continue;
    const bool rival = LCCrew::rivals(n,o);
    const bool house = o.look.lcRole==C_HOUR && o.hostile;
    const bool threat = house || (LCCrew::isAlly(n) && o.gang<0 && o.role==AR_THUG && o.hostile && o.job!=Actor::FLEE);
    const bool lawFoe = n.fightT > 0 && o.gang < 0 && o.role != AR_THUG;
    if (!(rival || lawFoe || threat)) continue;
    const float d = len(o.p - n.p);
    if (lawFoe && d > 34.f) continue;
    if (d < bestD) bestD = d, best = j;
  }
  bool heroFoe = false;
  if (gangs.member >= 0 && !LCCrew::friendly(n) && !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL && hd < 34.f &&
      (best < 0 || hd * .8f < bestD))
    heroFoe = true;
  if (heroFoe) {
    n.fightT = 2.2f;
    const float d = len(hero.p - n.p);
    n.sees = d < 62 && W.clear(eye(n), hero.p + vec3{0, 1.1f, 0});
    n.lost = n.sees ? 0 : n.lost + dt;
    if (n.gun()) {
      shootout(k, hero.p, d, dt);
    } else {
      n.sees = true;
      brawl(k, hero.p, d, dt);
    }
    return;
  }
  if (best < 0) {  // nothing to fight: follow, hold the corner, or walk the block
    n.aim = damp(n.aim, 0, 7, dt);
    n.crouch = damp(n.crouch, 0, 7, dt);
    n.swing = -1;
    if (LCCrew::isAlly(n)) {
      vec3 f=norm(flat(hero.look));
      if(len(f)<.5f)f=yawDir(hero.yaw);
      const vec3 side{-f.z,0,f.x};
      const int slot=std::max(0,std::min(2,(int)(-n.beat)-1));
      vec3 goal=hero.p-f*(slot?2.f:3.1f)+side*(slot==1?-1.8f:slot==2?1.8f:0);
      go(n,goal,len(flat(goal-n.p))>1.3f?6.2f:0,dt);
    } else if (n.gangGroup == -2) {
      vec3 f = norm(flat(hero.look));
      if (len(f) < .5f) f = yawDir(hero.yaw);
      vec3 sd{-f.z, 0, f.x};
      go(n, hero.p - f * 1.8f + sd * ((n.id & 1) ? 1.4f : -1.4f), 6.2f, dt, false);
    } else if (n.gangGroup >= 0) {
      if (len(flat(n.post - n.p)) > 1.5f) go(n, n.post, 2.4f, dt);
      else go(n, n.p, 0, dt);
    } else
      stroll(n, hd, dt);
    return;
  }
  // A rival crewman, or an officer wading into the fight.
  n.fightT = 2.2f;
  const Actor &t = a[best];
  const vec3 e = norm(flat(t.p - n.p) + vec3{1e-3f, 0, 0});
  const float d = bestD;
  if (n.gun()) {
    const vec3 th = t.p + vec3{0, 1.1f, 0};
    n.sees = W.clear(eye(n), th);
    n.aim = damp(n.aim, n.sees ? 1.f : 0.f, 9, dt);
    n.crouch = damp(n.crouch, 0, 7, dt);
    n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-10 * dt));
    n.pitch = damp(n.pitch, atan2f(th.y - eye(n).y + .1f, std::max(1.f, d)), 9, dt);
    n.at = th;
    n.fire -= dt;
    if (d > 13 || !n.sees)
      go(n, t.p - e * 6.5f, 5.2f, dt, true);
    else
      go(n, n.p, 0, dt);
    if (n.aim > .85f && n.fire <= 0 && n.sees && n.stun <= 0) {
      n.open = lineFree(eye(n) - vec3{0, .24f, 0}, th, NPC_N + k);
      if (n.open) {
        gangShoot(k, best);
        if (n.weapon == WP_SMG && ++n.blow % 4)
          n.fire = .11f;
        else
          n.fire = r.r(.75f, 1.3f);
      } else
        n.fire = .35f;
    }
  } else
    gangBrawl(k, best, t.p, d, dt);
}

// His round: along the pavement, now and then a stop to look about. Never over the road, and never standing in it.
void Police::stroll(Actor &n, float d, float dt) {
  const auto &net = life.net;
  auto off = [&](int i) {
    const auto &q = net.link[i];
    return len(flat(n.p - q.p - q.d * clampf(dot(n.p - q.p, q.d), 0, q.len)));
  };
  if (n.block < 0 || n.block >= (int)net.link.size() || off(n.block) > 9) {
    n.block = net.find(n.p, 40);
    if (n.block < 0) {
      go(n, n.p, 0, dt);
      return;
    }
  }
  const auto *q = &net.link[n.block];
  float s = dot(n.p - q->p, q->d);
  if (s > q->len - 1.2f) {
    int b = q->rev, c = 0;
    for (int o : net.node[q->b].out)
      if (o != q->rev && net.link[o].kind != WalkNet::CROSS && r.i(++c) == 0) b = o;
    n.block = b;
    q = &net.link[b];
    s = std::max(0.f, dot(n.p - q->p, q->d));
  }
  n.beat -= dt;
  if (n.beat < -9) n.beat = off(n.block) < 2.5f && q->kind != WalkNet::CROSS ? r.r(4, 14) : -5;
  go(n, n.beat > 0 ? n.p : q->p + q->d * std::min(q->len, s + 2.5f) + WalkNet::side(q->d) * lerpM(q->lo, q->hi, .3f + .4f * ((n.id & 7) / 7.f)), 1.25f, dt);
  if (n.beat > 0 && d < 12) {
    vec3 e = flat(hero.p - n.p);
    n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-3 * dt));
  }
}
void Police::act(int k, float dt) {
  Actor &n = a[k];
  auto &o = life.npc[NPC_N + k];
  n.t += dt;
  n.react = std::max(0.f, n.react - dt * 1.5f);
  n.stun = std::max(0.f, n.stun - dt);
  n.kick = damp(n.kick, 0, 14, dt);
  n.flash -= dt;
  if ((n.sayT -= dt) <= 0) n.say = nullptr;
  vec3 h = hero.p;
  float d = len(h - n.p);
  if (n.rag >= 0) {
    Ragdoll &g = rag[n.rag];
    g.step(dt);
    n.p = g.p[0];
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .2f).y;
    n.v = {0, 0, 0};
    n.sp = 0;
    if (n.out) {
      n.downT += dt;
      if (n.downT > 6 && (n.downT > 45 || ::HAL::unseen(n.p, 18))) {
        drop(k);
        return;
      }
    } else {
      if (g.upT < 0 && g.settled()) g.rise();
      if (g.standing()) {
        n.p = g.foot;
        n.yaw = g.yaw;
        ragOf[n.rag] = -1;
        n.rag = -1;
        n.stun = .2f;
      }
    }
  } else if (n.out) {
    n.downT += dt;
    n.sp = 0;
    if (n.downT > 45 || (n.downT > 6 && ::HAL::unseen(n.p, 18))) {
      drop(k);
      return;
    }
  } else {
    const bool law = n.role != AR_THUG, wantd = law ? hero.heat > 0 : n.hostile;
    const float hv = len(flat(hero.v));
    n.lost += dt;
    if ((k + tick) % 22 == 0) {
      n.sees = d < (law ? 32.f + 4 * hero.stars() : 60.f) && W.clear(eye(n), h + vec3{0, 1.1f, 0});
      if (n.sees) {
        n.lost = 0;
        bool odd = hero.riding() && hero.veh >= 0 && known != cars.v[hero.veh].gen + 1;
        if (law && wantd && (!odd || d < 14 || unseen < 1)) spotted();
      }
    }
    if (n.gang < 0 && d > 115 && ::HAL::unseen(n.p, 30)) {
      drop(k);
      return;
    }
    // a car bearing down on him: out of the way
    bool dodge = false;
    if (hero.riding() && hero.veh >= 0 && hv > 6 && d < 22 && (n.id & 3)) {
      vec3 f = norm(flat(hero.v)), e = flat(n.p - h);
      float al = dot(e, f), sd = dot(e, vec3{-f.z, 0, f.x});
      if (al > 0 && al < hv * .85f && fabsf(sd) < 1.9f) {
        dodge = true;
        n.probe = 0;
        go(n, n.p + vec3{-f.z, 0, f.x} * (sd < 0 ? -3.f : 3.f), 6.2f, dt);
        n.aim = damp(n.aim, 0, 8, dt);
      }
    }
    const bool hour=n.hostile && n.look.lcRole==C_HOUR;
    if (law || hour) pickGangFoe(k);
    if (dodge) {
    } else if (n.gang >= 0) {
      gangAct(k, dt);
    } else if ((law || hour) && n.gangFoe >= 0) {
      copGangAct(k, dt);
    } else if (n.job == Actor::FLEE) {
      const vec3 bad = n.hostile ? h : n.post;
      go(n, n.p + norm(flat(n.p - bad) + vec3{.01f, 0, 0}) * 8.f, 5.9f, dt);
      if (len(n.p - bad) > 50 && ::HAL::unseen(n.p, 30)) {
        drop(k);
        return;
      }
    } else if (n.job == Actor::BOARD || (law && !wantd && n.unit >= 0 && (n.beat -= dt) <= 0)) {
      Squad &m = u[std::max(0, n.unit)];
      const Vehicle *c = n.unit >= 0 && m.on && cars.v[m.car].on && cars.v[m.car].gen == m.gen ? &cars.v[m.car] : nullptr;
      n.aim = damp(n.aim, 0, 8, dt);
      n.crouch = damp(n.crouch, 0, 8, dt);
      if (!c || c->wrecked || c->driver == DR_PLAYER) {
        n.unit = -1;
        n.job = law ? Actor::HUNT : Actor::BEAT;
      } else {
        vec3 q = c->s().door;
        if (k & 1) q.z = -q.z;
        q = c->at(q);
        float l = len(flat(q - n.p));
        go(n, q, wantd ? 5.8f : 1.9f, dt);
        if (l < .7f) {
          m.crew++;
          m.still = 0;
          snd.play(SX_DOOR, .3f);
          drop(k);
          return;
        }
        if (n.t > 14 && (l > 60 || ::HAL::unseen(n.p, 30))) {
          drop(k);
          return;
        }
      }
    } else if (!wantd || hero.dead || hero.busted) {  // nothing to do: walk the round, or stand and watch
      n.aim = damp(n.aim, 0, 5, dt);
      n.crouch = damp(n.crouch, 0, 5, dt);
      n.hold = 0;
      if (law && n.job == Actor::HUNT) n.job = Actor::BEAT;
      if (law && n.unit >= 0 && len(flat(n.post - n.p)) > 1.2f && !hero.busted)
        go(n, n.post, 1.7f, dt);
      else if (!law || n.unit >= 0 || hero.busted) {
        go(n, n.p, 0, dt);
        if (d < 9) {
          vec3 e = flat(h - n.p);
          n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-2 * dt));
        }
      } else
        stroll(n, d, dt);
    } else {
      const int st = law ? hero.stars() : 0;
      const bool deadly = n.gun() && (law ? st >= 3 || (armed > 0 && st >= 2) : true), moving = hero.riding() && hv > 5.5f;
      vec3 to = n.sees || !law || unseen < 1.5f ? h : last;
      Squad *m = n.unit >= 0 ? &u[n.unit] : nullptr;
      if (m && m->on && n.job == Actor::HUNT && ((moving && d > 14) || d > 60)) {
        n.job = Actor::BOARD;
        n.t = 0;
      }
      if (law && n.job == Actor::POST && d < 9 && !moving) n.job = Actor::HUNT;
      if (!law && n.hp < .22f && n.hp > 0 && n.job != Actor::FLEE && (n.id & 1)) {
        n.job = Actor::FLEE;
        say(n, "I'm outta here!");
      }
      const bool down = hero.mode == PM_RAGDOLL || hero.hp < .22f, grab = law && (!deadly || (down && d < 7)) && !(fought > 0 && !down && hero.mode != PM_CAR);
      if (law && !deadly && !grab) {
        int w = n.weapon;
        n.weapon = WP_BAT;
        brawl(k, h, d, dt);
        n.weapon = w;
      } else if (!grab && (deadly || !law)) {
        if (n.gun()) {
          if (n.sees && n.sayT < -4 && r.chance(.004f)) say(n, law ? (r.chance(.5f) ? "Drop the weapon!" : "Police! Get down!") : "Smoke him!");
          shootout(k, to, d, dt);
        } else
          brawl(k, h, d, dt);
      } else {  // the arrest: catch up with him, take hold, keep hold
        vec3 q = to + flat(hero.v) * std::min(d / 8, .8f);
        const bool car = hero.riding() && hero.veh >= 0;
        if (car) {
          const Vehicle &c = cars.v[hero.veh];
          vec3 dr = c.s().door;
          dr.z = (c.local(n.p).z < 0 ? -1.f : 1.f) * (fabsf(dr.z) - .25f);
          q = c.at(dr);
        }
        float l = len(flat(q - n.p));
        n.aim = damp(n.aim, n.sees && d < 12 && l > .9f ? .9f : 0.f, 6, dt);
        n.crouch = 0;
        n.pitch = 0;
        n.at = mark();
        if (moving && d > 9)
          go(n, n.p, 0, dt);
        else
          go(n, q,
             (l < 2 ? 4.5f : 5.9f) * (car      ? 1.f
                                      : st < 2 ? lerpM(.92f, .70f, smooth(5, 14, fmodf(n.t, 22)))
                                      : st < 3 ? lerpM(1.f, .76f, smooth(8, 14, fmodf(n.t, 24)))
                                               : 1.f),
             dt, l > 1.4f);  // nobody runs flat out for ever
        if (l < 5) {
          vec3 e = flat(h - n.p);
          n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-9 * dt));
        }
        if (d < 16 && n.sees && n.sayT < -5) say(n, car ? "Out of the car! Now!" : r.chance(.5f) ? "Freeze! Police!" : "Stop right there!");
        const float lim = car ? 1.1f : 1.25f;
        if (l < lim && fabsf(h.y - n.p.y) < 1.3f && n.stun <= 0) {
          const float h0 = n.hold;
          n.hold += dt * (hv < 1.5f ? 1.f : hv < 4.3f ? st < 2 ? .2f : hv > 3.2f ? .3f : .6f : -.8f);
          if (static int told = 0; h0 < .15f && n.hold >= .15f && told < 4) {
            told++;
            gDash.hint("Keep moving or you get cuffed", 1.6f);
          }
          if (n.hold > (car ? st < 2 ? 2.6f : st < 3 ? 2.f : 1.5f : st < 2 ? 1.4f : 1.15f) * grip) bust();
        } else
          n.hold = std::max(0.f, n.hold - dt * 2);
      }
    }
  }
  o.p = n.p;
  o.v = n.v;
  o.yaw = n.yaw;
  o.sp = n.sp;
  o.rag = n.rag >= 0 ? RAG_N + n.rag : n.out ? RAG_N : -1;
  o.say = n.say;
  o.sayT = std::max(0.f, n.sayT);
  o.react = n.react;
}
void Police::bust() {
  if (hero.busted || hero.dead) return;
  hero.busted = true;
  hero.deadT = 0;
  gEvents.push(EV_BUSTED, hero.p);
  snd.play(SX_DOOR, .8f, 0, 1.6f);
}

// ---- what the law knows ----
int Police::witness(vec3 p) {  // 0: nobody saw it, 1: passers-by, 2: the police
  if (heli.on && !heli.down && len(heli.p - p) < 90) return 2;
  for (auto &n : a)
    if (n.on && !n.out && n.role != AR_THUG && len(n.p - p) < 55 && W.clear(eye(n), p + vec3{0, 1.2f, 0})) return 2;
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_POLICE && c.driver > 0 && len(c.p - p) < 70 && W.clear(c.p + vec3{0, 1.3f, 0}, p + vec3{0, 1.2f, 0})) return 2;
  return life.witness(p, 34) > 0;
}
void Police::crime(float stars, int least, vec3 p, bool certain) {
  if (cap <= 0) return;
  const int w = certain ? 2 : witness(p);
  if (w == 0 || hero.dead || hero.busted) return;
  if (w == 1) {
    for (auto &q : calls) {
      q.stars = std::min(1.5f, q.stars + stars * .5f);
      q.least = std::max(q.least, std::min(least, 2) - 1);
      return;
    }
    calls.push_back({r.r(2.5f, 5.f), stars * .75f, std::max(1, least - 1), p});
    return;
  }  // somebody runs to a phone
  raise(stars, least);
  last = p;
  spotted();
}
void Police::spotted() {
  unseen = 0;
  evade = std::max(0.f, evade - .35f);
  last = hero.p;
  known = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].gen + 1 : 0;
}
void Police::clear() {
  hero.heat = shown = 0;
  evade = unseen = 0;
  calls.clear();
  for (float &t : crimeT) t = 0;
  armed = fought = 0;
  gDash.search = false;
  for (int i = 0; i < UNITS; i++)
    if (u[i].on && u[i].law && u[i].task != Squad::PATROL) {
      u[i].task = Squad::LEAVE;
      u[i].t = 0;
      u[i].pilot.reset();
      if (cars.v[u[i].car].on) cars.v[u[i].car].siren = false;
    }
  for (auto &n : a)
    if (n.on && n.role != AR_THUG) {
      n.hold = 0;
      if (n.job == Actor::POST) n.job = Actor::HUNT;
    }
}
void Police::hear() {
  for (auto &e : gEvents.last) {
    const bool me = e.by == DR_PLAYER;
    const Vehicle *c = e.who >= 0 && e.who < VEH_MAX ? &cars.v[e.who] : nullptr;
    auto once = [&](int k, float t) {
      if (crimeT[k] > 0) return false;
      crimeT[k] = t;
      return true;
    };
    if (e.type == EV_PED_HIT && e.who >= NPC_N && e.who < NPC_ALL) {
      Actor &n = a[e.who - NPC_N];
      const bool gun = me && armed > 9.5f, car = gTime - n.struck > .03f;
      if (!n.on) continue;
      if (car) {
        vec3 v = e.by == 0 && hero.riding() ? hero.v : norm(flat(n.p - e.p) + vec3{.01f, 0, 0}) * e.mag;
        hit(e.who - NPC_N, n.p + vec3{0, .7f, 0}, norm(flat(v) + vec3{.001f, 0, 0}) * e.mag + vec3{0, .15f * e.mag, 0},
            std::max(0.f, e.mag - 2.5f) * (e.by == DR_COP && n.role != AR_THUG ? .015f : .07f));
      }
      if (me && n.role != AR_THUG) {
        fought = 7;
        crime(car ? .55f : gun ? .6f : .4f, gun ? 3 : 2, e.p, true);
      }
    } else if (e.type == EV_PED_HIT && me && e.who >= 0 && e.who < NPC_N) {
      const bool car = hero.riding();
      // Do not wait for a bystander call after shooting or running down
      // a pedestrian. The victim may already be down when we read the event.
      if (car) {
        if (e.mag > 2.5f && once(0, .5f)) crime(.6f, e.mag > 8 ? 2 : 1, e.p, true);
      } else if (once(0, .4f)) {
        const bool shot = armed > 9.5f;
        crime(shot ? .8f : .35f, shot ? 2 : 1, e.p, shot);
      }
    } else if (e.type == EV_SHOT && me) {
      armed = 10;
      // Street gunfire triggers dispatch immediately. A police witness
      // upgrades the report. One burst counts once, independently of hits.
      if (once(1, 1.5f)) crime(.45f, witness(e.p) == 2 ? 2 : 1, e.p, true);
      if (heli.on && !heli.down) {
        vec3 d = heli.p - e.p;
        float t = dot(d, player.aimDir);
        if (t > 0 && len(d - player.aimDir * t) < 2.6f) {
          heli.hp -= hero.weapon == WP_SMG ? .035f : .07f;
          fx.sparks(heli.p, player.aimDir * -2.f, 4);
          snd.play(SX_RICO, .3f);
          crime(.2f, 4, e.p, true);
        }
      }
    } else if (e.type == EV_JACK && me) {
      crime(.9f, 1, e.p);
      if (c && c->kind == VK_POLICE) crime(.5f, 2, e.p, true);
    } else if (e.type == EV_ENTER && me && c && c->kind == VK_POLICE && !c->stolen)
      crime(.5f, 2, e.p);
    else if (e.type == EV_CRASH && me && c && e.causedCrash) {
      // A wall reports the player's own vehicle. Do not require a second
      // driver or a patrol with a clear view of the exact point of impact.
      if (c->driver == DR_COP && c->id != hero.veh) {
        if (e.mag > 3 && once(2, 1.6f)) crime(e.mag > 9 ? .6f : .3f, e.mag > 9 ? 2 : 1, e.p, true);
      } else if (e.mag > 7 && once(3, 1.6f)) {
        crime(e.mag > 14 ? .75f : .45f, 1, e.p, true);
      }
    } else if (e.type == EV_PROP && me && hero.riding() && e.mag >= 5 && once(3, 1.6f)) {
      // A breakaway fixture can give way without a car-body collision.
      crime(.45f, 1, e.p, true);
    } else if (e.type == EV_WRECKED && me && c) {
      const bool cruiser = c->driver == DR_COP || c->siren;
      crime(cruiser ? 1.f : .8f, cruiser ? 3 : 2, e.p, true);
    }
    // A car explosion already emitted EV_WRECKED. Only charge it once.
    if (e.type == EV_EXPLODE && me && e.who < 0) crime(.9f, witness(e.p) == 2 ? 4 : 3, e.p, true);
    if (e.type == EV_COLLAPSE && me) crime(1.3f, 5, e.p, true);
    if (e.type == EV_EXPLODE)
      for (int k = 0; k < LAW_N; k++)
        if (a[k].on) {
          vec3 d = a[k].p + vec3{0, .9f, 0} - e.p;
          float l = len(d);
          if (l < 8) hit(k, a[k].p + vec3{0, .8f, 0}, norm(d) * (12 - l) + vec3{0, 4, 0}, 1.3f - l * .13f);
        }
  }
}
// The first unit on a dense block can be an officer on the beat. A patrol
// car on another arterial may spend the entire search waiting at a junction.
// Only respond to a fresh position, once per pursuit. Sight, combat and
// escape still use the ordinary officer AI.
void Police::footResponse() {
  if (cap < 5 || unseen >= 1.2f || len(flat(hero.v)) > 8 || fabsf(hero.p.y) > 2.f) return;
  const vec3 target = hero.p + vec3{0, 1.1f, 0};
  for (const Actor &n : a)
    if (n.on && !n.out && n.role != AR_THUG && n.job != Actor::BOARD &&
        len(n.p - hero.p) < 35 && W.clear(eye(n), target)) return;
  // Look along pavements outside the camera, favouring the other end of
  // the block. Reject traffic lanes, shop interiors and occupied ground.
  const float back = atan2f(hero.look.z, hero.look.x) + PI;
  for (float distance : {34.f, 30.f, 26.f}) {
    for (int i = 0; i < 29; ++i) {
      float yaw = back + (i & 1 ? 1.f : -1.f) * ((i + 1) / 2) * (TAU / 48);
      vec3 p = hero.p + yawDir(yaw) * distance;
      if (!halLand(p.x, p.z) || !tileReady(p) || !::HAL::unseen(p, 21.f)) continue;
      const Ground g = W.ground(p.x, p.z, hero.p.y + .8f);
      if (g.surf != SF_CONCRETE || fabsf(g.y - hero.p.y) > .6f) continue;
      p.y = g.y;
      if (!Player::roomAt(p) || !W.clear(p + vec3{0, 1.6f, 0}, target)) continue;
      bool occupied = false;
      for (const auto &n : life.npc)
        if (n.on && len2(n.p - p) < 1.f) { occupied = true; break; }
      if (occupied) continue;
      person(AR_COP, p, wrapPi(yaw + PI), WP_PISTOL);
      return;
    }
  }
}
void Police::watch(float dt) {
  for (float &t : crimeT) t = std::max(0.f, t - dt);
  armed = hero.weapon >= WP_PISTOL && (player.aiming || player.rev > .4f) ? std::max(armed, 4.f) : std::max(0.f, armed - dt);
  fought = std::max(0.f, fought - dt);
  talkT -= dt;
  for (size_t i = 0; i < calls.size();)
    if ((calls[i].t -= dt) <= 0) {
      Report q = calls[i];
      calls.erase(calls.begin() + (long)i);
      float h0 = hero.heat;
      if (!hero.dead && !hero.busted) raise(q.stars, q.least);
      if (h0 <= 0) {
        last = q.p;
        unseen = len(q.p - hero.p) < 40 ? 0 : 1.3f;
        evade = 0;
      }
    } else
      i++;
  if (hero.dead || hero.busted) return;
  const int st = hero.stars(), was = (int)ceilf(shown - .01f);
  if (hero.heat <= 0) {
    if (shown > 0) clear();
    return;
  }
  if (shown <= 0) {
    last = hero.p;
    if (calls.empty() && unseen > 1.3f) unseen = 0;
    evade = 0;
    footResponse();
  }
  if (st > was) {
    evade = 0;
    quick = 2 * st - 1;
    spawnT = std::min(spawnT, 1.f);
    snd.play(SX_STAR, .7f);
    static const char *up[] = {"",
                               "All units, disturbance reported. Officers on foot respond.",
                               "Suspect is running. Send patrol cars.",
                               "Officers need assistance! Set up roadblocks.",
                               "Air support is on the way. Armored units, move in.",
                               "Every available unit. Stop him at any cost."};
    if (talkT <= 0) {
      gDash.talk("DISPATCH", up[st]);
      talkT = 4;
    }
    if (static int told = 0; was == 0 && told < 3) {
      told++;
      gDash.hint("Lose the police: get out of sight, then out of the circle on the map");
    }
    if (st >= 3) blockT = std::min(blockT, 5.f);
    if (st == 4)
      heliT = std::max(heliT, 28.f);
    else if (st > 4)
      heliT = std::min(heliT, 5.f);
  }
  shown = hero.heat;
  // out of sight he is looked for in a circle that grows; when he has been gone long enough, or has another car, they give up
  unseen += dt;
  const bool odd = hero.riding() && hero.veh >= 0 && known != cars.v[hero.veh].gen + 1;
  if (unseen < 2.2f) known = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].gen + 1 : 0;
  const float R = std::min(230.f, 48 + 24.f * st + 1.5f * unseen);
  gDash.search = unseen > 1.2f;
  gDash.searchAt = last;
  gDash.searchR = R;
  gDash.searchT = evade;
  if (gDash.search) {
    evade += dt / (6 + 1.5f * st) * (len(flat(hero.p - last)) > R ? 1.7f : .8f) * (odd ? 1.8f : 1.f);
    if (evade >= 1) {
      if (talkT <= 0) gDash.talk("DISPATCH", "We lost him. All units, resume patrol.");
      talkT = 6;
      clear();
    }
  }
}

// ---- cars ----
int Police::unit(int kind, vec3 p, float yaw, int crew, int task) {
  int i = 0;
  while (i < UNITS && u[i].on) i++;
  if (i == UNITS) return -1;
  if (kind == VK_VAN)
    while (((cars.gens + 1) * 2654435761u) >> 17 & 3) cars.gens++;  // a plain van without a plumber's name on it
  int c = cars.spawn(kind, p, yaw, task == Squad::BLOCK ? VM_PARKED : VM_SIM, kind == VK_POLICE ? vec3{-1, 0, 0} : vec3{.016f, .018f, .024f});
  if (c < 0) return -1;
  Vehicle &v = cars.v[c];
  v.driver = DR_COP;
  v.mission = true;
  v.engine = true;
  v.siren = task != Squad::PATROL;
  if (task != Squad::BLOCK) v.v = v.fwd() * 11;
  for (float &w : v.wv) w = 11 / v.s().wheelR;
  Squad n;
  n.on = true;
  n.car = c;
  n.gen = v.gen;
  n.crew = crew;
  n.task = task;
  n.fire = r.r(1, 3);
  n.weapon = kind == VK_POLICE ? WP_PISTOL : WP_SMG;
  u[i] = n;
  return i;
}
int Police::gang(int kind, vec3 p, float yaw, int crew, int weapon) {
  int i = unit(kind, p, yaw, crew, Squad::CHASE);
  if (i < 0) return -1;
  u[i].law = false;
  u[i].weapon = weapon;
  Vehicle &c = cars.v[u[i].car];
  c.driver = DR_GANG;
  c.siren = false;
  c.col = cars.paintFor(kind);
  return u[i].car;
}
int Police::gangCruise(int kind, vec3 p, float yaw, int gang, int crew, unsigned col) {
  int i = unit(kind, p, yaw, crew, Squad::PATROL);
  if (i < 0) return -1;
  Squad &m = u[i];
  m.law = false;
  m.gang = gang;
  m.crew = crew;
  m.weapon = WP_PISTOL;
  Vehicle &c = cars.v[m.car];
  c.driver = DR_GANG;
  c.siren = false;
  c.col = rgb(col);
  c.mission = true;
  c.crew = std::max(0, crew - 1);
  return m.car;
}
int Police::gangBackup(int kind, vec3 p, float yaw, int gang, int crew, int zone, int side, unsigned col, vec3 target) {
  int i = unit(kind, p, yaw, crew, Squad::DEPLOY);
  if (i < 0) return -1;
  Squad &m = u[i];
  m.law = false;
  m.gang = gang;
  m.zone = zone;
  m.side = side;
  m.crew = crew;
  m.weapon = WP_SMG;
  m.to = target;
  m.fire = r.r(1, 3);
  Vehicle &c = cars.v[m.car];
  c.driver = DR_GANG;
  c.siren = false;
  c.col = rgb(col);
  c.mission = true;
  c.crew = std::max(0, crew - 1);
  return m.car;
}
void Police::enlist(int car, int crew) {
  for (auto &q : u)
    if (!q.on) {
      Squad n;
      n.on = true;
      n.law = false;
      n.boots = true;
      n.car = car;
      n.gen = cars.v[car].gen;
      n.crew = crew;
      n.weapon = WP_FISTS;
      n.fire = 9;
      q = n;
      cars.v[car].driver = DR_GANG;
      return;
    }
}
void Police::callOff() {
  for (auto &q : u)
    if (q.on && !q.law) {
      q.on = false;
      Vehicle &c = cars.v[q.car];
      if (c.on && c.gen == q.gen && c.driver == DR_GANG) {
        c.driver = DR_NONE;
        c.in = VehCtl();
        c.in.brk = 1;
      }
    }
  for (auto &n : a)
    if (n.on && n.role == AR_THUG) {
      n.job = Actor::FLEE;
      n.unit = -1;
    }
}
// Makes room in the pool of vehicles: the farthest one nobody would miss goes.
int Police::room() {
  int n = 0, b = -1;
  float bd = 60;
  for (auto &c : cars.v) {
    if (!c.on) {
      n++;
      continue;
    }
    if (c.mission || c.driver == DR_PLAYER || c.id == hero.veh || c.stolen) continue;
    float d = len(c.p - hero.p);
    if (d > bd && ::HAL::unseen(c.p, 60)) {
      bd = d;
      b = c.id;
    }
  }
  if (n < 4 && b >= 0) {
    cars.remove(b);
    n++;
  }
  return n;
}
// A place on the road between r0 and r1 metres from the player that he cannot see. side: 1 on the way he is going, -1 behind him and heading the same way, 0
// anywhere.
bool Police::spot(float r0, float r1, int side, vec3 &p, float &yaw) {
  const vec3 o = hero.heat > 0 && unseen > 1.2f ? hero.p + slower(last - hero.p, std::max(20.f, 100 - 14.f * hero.stars()))
                                                : hero.p;  // reinforcements are sent more or less to where he was seen, the fewer stars the more
  static std::vector<int> ln;
  gMap.around(o, r1, ln);
  if (ln.empty()) return false;
  vec3 f = norm(flat(hero.v) + vec3{1e-3f, 0, 0});
  for (int k = 0; k < 24; k++) {
    int l = ln[(size_t)r.i((int)ln.size())];
    const Lane &q = gMap.lane[l];
    if (q.link || q.len < 12) continue;
    vec3 d;
    p = gMap.at(l, r.r(4, q.len - 4), &d);
    vec3 e = p - o;
    float m = len(flat(e));
    if (m < r0 || m > r1 || fabsf(e.y) > 14 || (side > 0 && dot(e, f) < m * .35f) || (side < 0 && (dot(e, f) > m * -.8f || dot(d, f) < .5f)) ||
        cars.nearest(p, 6) >= 0 || !tileReady(p) || !::HAL::unseen(p, side < 0 ? 42 : 60))
      continue;
    if (side >= 0 && dot(d, e) > 0 && r.chance(.7f)) {
      const Road &w = gMap.road[q.road];
      if (!w.fwd.empty() && !w.back.empty()) continue;
    }
    yaw = atan2f(d.z, d.x);
    return true;
  }
  return false;
}
bool Police::adopt() {  // a cruiser on its rounds joins in
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_POLICE && c.mode == VM_RAIL && !c.mission && !c.wrecked && c.health >= .10f &&
        len(c.p - (unseen < 1.2f ? hero.p : last)) < 130) {
      bool mine = false;
      for (auto &q : u) mine |= q.on && q.car == c.id;
      if (mine) continue;
      for (auto &q : u)
        if (!q.on) {
          Squad n;
          n.on = true;
          n.car = c.id;
          n.gen = c.gen;
          n.task = Squad::CHASE;
          n.fire = 2;
          q = n;
          c.mode = VM_SIM;
          c.driver = DR_COP;
          c.mission = true;
          c.siren = true;
          return true;
        }
    }
  return false;
}
static Look castLook(int, uint32_t);
static Look gangLook(int,int,Rng&);
void Police::getOut(int i) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  const bool deploy = !m.law && m.gang >= 0 && m.task == Squad::DEPLOY;
  int left = 0;
  for (int k = 0; k < m.crew; k++) {
    vec3 q = c.s().door;
    if (k & 1) q.z = -q.z;
    if (k > 1) q.x = -c.s().half.x - .7f, q.z = k == 2 ? -.4f : .4f;
    const float out = q.z > 0 ? PI / 2 : -PI / 2;
    q = c.at(q);
    int n = -1;
    if (deploy && LCCrew::signal(m)) {
      n=LCCrew::soldier(m.gang,q,c.yaw()+out,m.zone,k);
    } else if (deploy) {
      if (!gangs.war.on || m.side < 0 || m.side > 1 || m.zone < 0 || gangs.war.n[m.side] >= 8) {
        left++;
        continue;
      }
      int who = gangs.spawnSoldier(m.gang, m.zone, q, c.yaw() + out, 1, false, m.weapon, .75f);
      n = who >= 0 ? who - NPC_N : -1;
    } else
      n = person(m.law ? c.kind == VK_POLICE ? AR_COP : AR_SWAT : AR_THUG, q, c.yaw() + out, m.weapon, i);
    if (n < 0) {
      left++;
      continue;
    }
    a[n].probe = 0;
    if (m.task == Squad::BLOCK) a[n].job = Actor::POST;
    if (!m.law && m.gang < 0) {
      if(LC::mission&&m.task==Squad::CHASE&&!m.boots)
        dress(n,c.kind==VK_SEDAN?castLook(C_HOUR,a[n].id):gangLook(c.kind==VK_SPORT?1:c.kind==VK_CHOPPER?3:0,0,r));
      else dress(n, m.boots ? bootLook(r) : thugLook(r, i));
    }
    if (deploy && !LCCrew::signal(m) && n >= 0) gangs.war.side[m.side][gangs.war.n[m.side]++] = {NPC_N + n, a[n].id};
    if (m.task == Squad::CROOK) a[n].hostile = false, a[n].job = Actor::FLEE, a[n].post = c.p, a[n].unit = -1;
    if (m.task == Squad::ANSWER) {
      a[n].hostile = false;
      a[n].job = Actor::BEAT;
      a[n].beat = r.r(16, 27);
      a[n].post = m.to + turned({1.6f, 0, 0}, r.r(-PI, PI));
    }
  }
  m.crew = left;
  m.still = 0;
  if (!m.law && m.gang >= 0) c.crew = 0;
  if (!left) {
    c.driver = DR_NONE;
    c.in = VehCtl();
    c.in.hand = true;
    c.door = .8f;
    noiseAt(SX_DOOR, c.p, .6f);
  }
}
void Police::drive(int i, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  if (!c.on || c.gen != m.gen || c.driver == DR_PLAYER) {
    m.on = false;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.on && c.gen == m.gen) c.siren = false;
    return;
  }
  m.t += dt;
  const float d = len(c.p - hero.p), v = len(c.v), hv = len(hero.v);
  const bool car = hero.riding() && hero.veh >= 0;
  m.over = c.up().y < .35f ? m.over + dt : 0;
  int wheels = 0;
  for (int w = VP_WHEEL_FL; w <= VP_WHEEL_RR; w++) wheels += c.broken >> w & 1;
  const bool dead = c.wrecked || c.health < .10f || m.over > 2 || wheels > 1 || (wheels && c.s().cls != VC_CAR);
  if ((i + tick) % 30 == 0 &&
      (d > (m.task == Squad::BLOCK ? 420
            : hv > 10 && m.law     ? 145
                                   : 215) ||
       !tileReady(c.p) ||
       ((m.task == Squad::BLOCK ? m.t > 60 : m.crew == 0 || dead || m.task == Squad::LEAVE || (m.law && m.foe < 0 && !hero.stars() && m.task!=Squad::ANSWER)) && d > 70)) &&
      ::HAL::unseen(c.p, 60)) {
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    cars.remove(m.car);
    m.on = false;
    return;
  }
  if (dead) {
    if (m.gang >= 0) {  // a crew car that dies does not spill faceless thugs: it is simply gone
      m.on = false;
      if (c.on) cars.remove(m.car);
      return;
    }
    if (m.crew > 0 && !c.wrecked) getOut(i);
    m.crew = c.wrecked ? 0 : m.crew;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.driver == DR_COP || c.driver == DR_GANG) c.driver = DR_NONE;
    return;
  }
  if (m.crew <= 0) {
    c.in = VehCtl();
    c.in.hand = true;
    m.still = 0;
    return;
  }
  if (c.driver == DR_NONE) {
    const int out = insiders(i);
    if (out && m.still < 5 && d > 12) {
      m.still += dt;
      return;
    }
    c.driver = m.law ? DR_COP : DR_GANG;
    c.mode = VM_SIM;
    c.engine = true;
    c.door = 0;
    m.still = 0;
    m.pilot.reset();
    if (m.task == Squad::BLOCK) m.task = Squad::CHASE;
  }
  if (m.task == Squad::BLOCK) return;
  if (c.mode == VM_PARKED) c.mode = VM_SIM;
  const int st = m.law ? hero.stars() : 3;
  vec3 goal = hero.p, gv = hero.v;
  float top = 26;
  m.pilot.way = Pilot::GO;
  m.pilot.prey = -1;
  if (m.law && st == 0 && m.task == Squad::CHASE && m.foe < 0) {
    m.task = Squad::LEAVE;
    c.siren = false;
    m.t = 0;
  }
  if (m.task == Squad::DEPLOY) {  // a full car of crew rolling up to a turf war
    if (!gangs.war.on && !LCCrew::signal(m)) {
      m.task = Squad::LEAVE;
      m.t = 0;
      return;
    }
    const float D = len(flat(c.p - m.to));
    m.still = v < 1.2f ? m.still + dt : 0;
    if (D<15 || (D<44 && (m.still>.89f||m.t>4.5f)) || m.still>5 || m.t>10) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.in.hand=v<3;
      if (v < 1.15f) {
        getOut(i);
        if(LCCrew::signal(m) && m.crew>0 && m.t<12.f)return;
        m.task = Squad::LEAVE;
        m.t = 0;
        m.pilot.reset();
      }
      return;
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, std::min(24.f, 8 + D * .35f), true, dt);
    return;
  }
  if (m.task == Squad::PATROL || m.task == Squad::LEAVE) {
    if (st > 0 && m.law && (len(c.p - hero.p) < 60 || unseen < 1)) {
      m.task = Squad::CHASE;
      c.siren = true;
      m.pilot.reset();
      return;
    }
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 25) {
      m.toT = 40;
      vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * r.r(m.task == Squad::LEAVE ? 260 : 90, 320);
      static std::vector<int> ln;
      gMap.around(hero.p + e, 60, ln);
      if (!ln.empty()) {
        int l = ln[(size_t)r.i((int)ln.size())];
        m.to = gMap.at(l, gMap.lane[l].len * .5f);
      }
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 14, false, dt);
    if (c.kind == VK_POLICE && m.t > 2 && c.health > .8f && !insiders(i) && fmodf(m.t, 7) > 4.5f) {  // pulls into a lane and becomes one of many again
      c.in = VehCtl();
      c.in.brk = .6f;
      c.siren = c.mission = false;
      if (v < 1 && traffic.adopt(m.car)) {
        m.on = false;
        return;
      }
      c.mission = true;
    }
    return;
  }
  if (m.task == Squad::ANSWER) {  // somebody has rung up: there with the siren, out for a look round, and off again
    if (st > 0) {
      m.task = Squad::CHASE;
      m.pilot.reset();
      return;
    }
    const float D = len(flat(c.p - m.to));
    m.still = v < 1 ? m.still + dt : 0;
    if (D < 15 || (D < 45 && m.still > 2) || m.still > 9 || m.t > 50 ||
        (m.zone==-2 && D<40 && (m.still>.78f||m.t>3.5f))) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.siren = false;
      if(m.zone==-2)c.in.hand=v<3;
      if (v < (m.zone==-2?1.1f:.7f)) {
        if (D < 45) getOut(i);
        m.task = Squad::LEAVE;
        m.t = 0;
        m.pilot.reset();
      }
      return;
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, std::min(21.f, 5 + D * .35f), true, dt);
    return;
  }
  if (m.task == Squad::CROOK) {
    m.still = v < 1.5f ? m.still + dt : 0;
    if (m.still > 4 || (m.t > 40 && m.still > .5f)) {
      getOut(i);
      m.on = false;
      c.mission = false;
      traffic.stray.push_back({m.car, m.gen, gTime});
      return;
    }
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 40) {
      m.toT = 60;
      vec3 e = norm(flat(m.to - c.p) + vec3{.01f, 0, 0}) * 420.f;
      static std::vector<int> ln;
      gMap.around(c.p + e, 90, ln);
      if (!ln.empty()) {
        int l = ln[(size_t)r.i((int)ln.size())];
        m.to = gMap.at(l, gMap.lane[l].len * .5f);
      }
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 25, true, dt);
    return;
  }
  if (m.foe >= 0) {
    const Vehicle &f = cars.v[m.foe];
    if (!f.on || (m.law && st > 0)) {
      m.foe = -1;
      return;
    }
    if (f.driver != DR_GANG) {
      m.over = 0;
      if (d > 40 || (m.toT -= dt) < -5) {
        m.foe = -1;
        m.toT = 0;
        return;
      }
      c.in = VehCtl();
      c.in.brk = 1;
      return;
    }
    m.pilot.way = Pilot::BEHIND;
    m.pilot.prey = m.foe;
    c.in = m.pilot.drive(c, f.p, f.v, 27, true, dt);
    return;
  }

  // after the player
  static const float cap[] = {20, 21, 25, 29, 33, 42};
  top = clampf(hv * (st > 4 ? 1.12f : 1.f) + 3 + std::min(d, 110.f) * (st > 4 ? .18f : .07f), 16, cap[st]);
  if (!m.law) top = clampf(hv + 5, 18, 34);
  const bool hot = !m.law || unseen < 1.2f;
  const float vis = m.law ? 40.f + 4 * st : 200;
  if ((i + tick) % 26 == 0 && d < vis) {
    const bool odd = car && known != cars.v[hero.veh].gen + 1;
    if (m.law && (!odd || d < 16) && W.clear(c.p + vec3{0, 1.3f, 0}, hero.p + vec3{0, 1.1f, 0})) spotted();
  }
  if (!hot) {  // searching: from one road inside the circle to the next
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 14) {
      m.toT = 11;
      static std::vector<int> ln;
      gMap.around(last, gDash.searchR * .8f, ln);
      m.to = last;
      if (!ln.empty() && (m.rank > 0 || m.t > 6))
        for (int q = 0; q < 6; q++) {
          int l = ln[(size_t)r.i((int)ln.size())];
          if (gMap.lane[l].link) continue;
          m.to = gMap.at(l, gMap.lane[l].len * r.f());
          break;
        }
    }
    goal = m.to;
    gv = {0, 0, 0};
    top = 17;
  } else
    m.toT = 0;
  const bool slow = !car || hv < 2.6f;
  if (hot && !slow) {  // on wheels: the closest stays on him, the others come alongside or get in front
    m.pilot.prey = hero.veh;
    m.pilot.side = i & 1 ? 1.f : -1.f;
    const float g = fmodf(m.t, 9);
    m.pilot.way = m.law && st <= 2        ? (m.rank == 0 && g > 6.5f ? Pilot::RAM
                                             : m.rank == 1           ? Pilot::BESIDE
                                                                     : Pilot::BEHIND)
                  : m.rank == 0           ? (g > 3 ? Pilot::RAM : Pilot::BEHIND)
                  : m.rank == 1           ? (g < 6 ? Pilot::BESIDE : Pilot::RAM)
                  : m.rank == 2 && st > 4 ? Pilot::AHEAD
                  : g < 4.5f              ? Pilot::RAM
                                          : Pilot::BEHIND;
    m.still = 0;
    // whoever sits beside the driver shoots from the window
    if (m.crew > 1 && m.weapon >= WP_PISTOL && st >= 3 && d < 24 && (m.fire -= dt) <= 0 && shooters < st - 1 && !hero.dead && hero.mode != PM_RAGDOLL) {
      shooters++;
      const bool tyre = st >= 4 && m.law;
      float s = c.local(hero.p).z > 0 ? 1.f : -1.f;
      vec3 o = c.at({.25f, c.s().cy + c.s().half.y * .55f, s * (c.s().half.z + .32f)}), to = mark(tyre);
      m.fire = m.weapon == WP_SMG ? r.r(.12f, .5f) : r.r(1.0f, 2.2f);
      if (r.chance(m.weapon == WP_SMG ? .22f : .12f)) m.fire += 1.8f;
      if (lineFree(o, to, -1)) {
        vec3 e = norm(to - o + r.dir() * .85f);
        fx.flash(o + e * .3f, e);
        noiseAt(m.weapon == WP_SMG ? SX_SMG : SX_SHOT, o, .7f, r.r(.9f, 1));
        gEvents.push(EV_SHOT, o, 1, m.car, m.law ? DR_COP : DR_GANG);
        float t = player.bullet(o, e, 60, m.weapon == WP_SMG ? .055f : .10f, m.law ? DR_COP : DR_GANG, -1);
        if (tyre && car)
          for (int w = 0; w < 4; w++)
            if (len(o + e * t - cars.v[hero.veh].at(wheelHub(cars.v[hero.veh].kind, w, .4f, nullptr))) < .5f && r.chance(.25f)) puncture(hero.veh, w);
      }
    }
  } else if (hot) {
    const float gap = car ? 7.5f : 9;
    top = std::min(top, 5 + sqrtf(2 * 5.f * std::max(0.f, d - gap)));
    m.still = v < 2.2f && (d < 24 || m.pilot.jams > 1) && d < 60 ? m.still + dt : 0;
    if (d < gap + v * .25f && W.clear(c.p + vec3{0, 1, 0}, hero.p + vec3{0, 1, 0})) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.in.hand = v < 4;
      if (v < 1.6f) {
        getOut(i);
        return;
      }
      return;
    }
    if (m.still > 1.3f) {
      getOut(i);
      return;
    }
  } else if (len(flat(c.p - goal)) < 60 && v < 1.5f && m.pilot.jams > 2)
    m.toT = 0;
  c.in = m.pilot.drive(c, goal, gv, top, true, dt);
}

// Cruisers across the road where he is heading, barriers in the gaps, a spike strip on the open lane.
// left: metres of road between him and the roadblock. It is built where he cannot see it: round a corner or far down the avenue. The radio tells him, so he can
// turn off, look for the gap or put his foot down.
void Police::barricade(float left) {
  if (room() < 3) return;
  float s;
  int w = streets.nearest(hero.p, s);
  if (w < 0) return;
  vec3 d, f = norm(flat(hero.v));
  streets.at(2 * w, s, &d);
  if (fabsf(dot(d, f)) < .8f) {
    blockT = .3f;
    return;
  }
  int leg = 2 * w + (dot(d, f) < 0);
  if (leg & 1) s = streets.way[w].len - s;
  for (int k = 0; k < 8; k++) {
    const Streets::Way &q = streets.way[leg >> 1];
    float to = s + left;
    if (to < q.len - q.hw - 9 && to > 16) {
      s = to;
      left = 0;
      break;
    }
    if (to < q.len && q.len > 45) {
      s = std::max(17.f, q.len - q.hw - 14);
      left = 0;
      break;
    }
    left = std::max(6.f, left - (q.len - s));
    vec3 e, u0;
    streets.at(leg, q.len, &e);
    int b = -1;
    float bd = .6f;
    for (int n : streets.out[streets.end(leg)]) {
      streets.at(n, 0, &u0);
      float x = dot(flat(e), flat(u0));
      if (x > bd) {
        bd = x;
        b = n;
      }
    }
    if (b < 0) return;
    leg = b;
    s = 0;
  }
  if (left > 0) return;
  vec3 p = streets.at(leg, s, &d);
  d = norm(flat(d));
  const Streets::Way &q = streets.way[leg >> 1];
  if (!tileReady(p) || !::HAL::unseen(p, 75) || len(p - hero.p) < 70 || q.hw < 4) return;
  vec3 rt{-d.z, 0, d.x};
  const bool split = q.split;
  const float lo = split ? 1.5f : -q.hw, W_ = q.hw - lo;
  for (float o = lo + 1; o < q.hw; o += 1.5f)
    if (!::HAL::unseen(p + rt * o, 75)) return;  // all of it out of his sight, not only the middle
  for (auto &c : cars.v)
    if (c.on && len(c.p - p) < 11 + W_ * .3f) {
      if (c.mission || c.driver == DR_PLAYER || !::HAL::unseen(c.p, 60)) return;
      cars.remove(c.id);
    }
  traffic.sweep(p, 11 + W_ * .3f);
  const float gap = W_ > 13 ? 4.6f : 3.4f, at = lo + (r.chance(.5f) ? .22f : .78f) * W_;
  std::vector<float> x;
  for (float o = at - gap * .5f - 2.5f; o > lo + .9f; o -= 5.5f) x.push_back(o);
  for (float o = at + gap * .5f + 2.5f; o < q.hw - .9f; o += 5.5f) x.push_back(o);
  if (x.empty()) x.push_back(at > lo + W_ * .5f ? lo + 2.2f : q.hw - 2.2f);
  int n = 0;
  for (float o : x) {
    if (n >= 4) break;
    int i = unit(hero.stars() >= 5 && n == 0 ? VK_VAN : VK_POLICE, p + rt * o + d * (n & 1 ? .8f : -.5f),
                 atan2f(rt.z, rt.x) + r.r(.10f, .26f) * (n & 1 ? 1 : -1) + (r.chance(.5f) ? PI : 0), n < 2 ? 2 : 1, Squad::BLOCK);
    if (i >= 0) {
      n++;
      getOut(i);
    }
  }
  if (!n) return;
  {
    const size_t w = (size_t)(leg >> 1);
    const int far = std::max(1, (int)(len(p - hero.p) / ST_P + .5f));
    static const char *N[] = {"", "one block", "two blocks", "three blocks", "four blocks", "five blocks"};
    gDash.talk("DISPATCH", fmt("Roadblock is up%s%s, %s ahead of him.", w < gMap.road.size() ? " on " : "", w < gMap.road.size() ? gMap.road[w].name : "",
                               N[std::min(far, 5)]));
  }
  for (auto &m : a)
    if (m.on && m.job == Actor::POST && m.t < DT && len(m.p - p) < 14) {
      m.p += d * 2.2f;
      m.p = outOfCars(m.p, .35f);
      m.yaw = atan2f(-d.z, -d.x);
    }
  for (float o = lo + .9f; o < q.hw; o += 2.7f) {
    bool car = false;
    for (float y : x) car |= fabsf(o - y) < 3.2f;
    if (car || fabsf(o - at) > gap * .5f + 1.4f) continue;
    vec3 b = p + rt * o - d * 4.4f;
    debris.add(PR_SAWHORSE, b, qaxis({0, 1, 0}, -atan2f(rt.z, rt.x)), {0, .47f, 0}, {1.3f, .47f, .16f}, 24, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  }
  for (float o : {lo + .5f, q.hw - .5f, at - 1.5f, at + 1.5f})
    debris.add(PR_CONE, p + rt * o - d * 9.f, quat(), {0, .33f, 0}, {.17f, .33f, .17f}, 3, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  int k = 0;
  for (int i = 1; i < STRIPS; i++)
    if (stripT[i] < stripT[k]) k = i;
  const bool all = hero.stars() > 3;
  strip[k].p = p + rt * (all ? at : at + gap * (r.chance(.5f) ? .3f : -.3f)) - d * 7.f;
  strip[k].yaw = atan2f(rt.z, rt.x);
  strip[k].half = all ? gap * .5f + .9f : gap * .3f;  // at three stars a steady hand can pass beside it
  stripT[k] = 40;
  blockT = hero.stars() >= 5 ? 19 : hero.stars() == 4 ? 34 : 42;
}
// Somebody else is having a bad day: a getaway car with a cruiser behind it goes past.
void Police::crooks() {
  vec3 p;
  float yaw;
  if (room() < 6 || !spot(80, 135, 0, p, yaw)) return;
  vec3 f = yawDir(yaw), b = p - f * 17.f;
  if (cars.nearest(b, 5) >= 0 || !tileReady(b) || !::HAL::unseen(b, 60)) return;
  static const int K[] = {VK_MUSCLE, VK_SEDAN, VK_SPORT, VK_VAN};
  int i = unit(K[r.i(4)], p, yaw, 2, Squad::CROOK);
  if (i < 0) return;
  Squad &m = u[i];
  m.law = false;
  Vehicle &c = cars.v[m.car];
  c.siren = false;
  c.driver = DR_GANG;
  c.col = cars.paintFor(c.kind);
  c.v = f * 17.f;
  m.to = hero.p + norm(flat(hero.p - p)) * 260.f;
  m.toT = 40;
  int k = unit(VK_POLICE, b, yaw, 2, Squad::CHASE);
  if (k >= 0) {
    u[k].foe = m.car;
    cars.v[u[k].car].v = f * 17.f;
  }
}
// Somebody has rung up about something that happened at p: a car comes to have a look, the one on patrol nearby or a new one.
// An occupied carriageway, an outbound lane or a blocked approach isn't
// a valid dispatch point. Choose the most direct clear approach first.
static bool responseLane(vec3 site,int side,vec3 &at,float &yaw,vec3 &goal,bool pursuit=false){
  std::vector<int> lanes;
  gMap.around(site,89,lanes);
  float best=1e6f;
  for(int id:lanes){
    const auto &l=gMap.lane[id];
    if(l.link||l.len<10)continue;
    for(float s=4;s<l.len-3;s+=1.75f){
      vec3 f,p=gMap.at(id,s,&f);
      vec3 delta=flat(site-p);
      float d=len(delta);
      if(d<20||d>58||fabsf(p.y-site.y)>2.f||len(flat(p-hero.p))<11.f)continue;
      float ahead=dot(f,delta);
      if(ahead<.44f*d)continue;
      float miss=len(delta-f*ahead);
      if(miss>22.f)continue;
      float rank=miss*1.6f+fabsf(d-(side==2?28.f:31.f))*1.6f+std::max(0.f,ahead-(l.len-s)-10)*.38f;
      if (pursuit && (d < 40 || !::HAL::unseen(p, 36) || cars.nearest(p, 5.f) >= 0)) continue;
      if(side!=2&&((f.x+f.z>0)!=(side==0)))rank+=7;
      if(!::HAL::unseen(p,25))rank+=5;
      if(rank>=best||!tileReady(p)||cars.nearest(p,2.88f)>=0)continue;
      bool blocked=false;
      for(auto &a:traffic.ag)if(a.on && len2(a.p-p)<26.f){blocked=true;break;}
      if(blocked)continue;
      rank+=cars.nearest(p+f*8,3.f)>=0?13:0;
      if(rank>=best)continue;
      at=p;yaw=atan2f(f.z,f.x);
      float end=std::min(l.len-1.6f,s+ahead);
      goal=gMap.at(id,end);
      if(len(flat(goal-site))>13.f){
        float dist;
        int near=gMap.nearest(site,&dist,f,false,20);
        goal=near>=0?gMap.at(near,dist):site;
      }
      best=rank;
    }
  }
  return best<1e6f;
}

void Police::answer(const Life::Call &call) {
  const vec3 p = call.p;
  // A squad can outlive its cruiser. Dispatch must not switch a wreck's siren back on.
  auto available = [](const Squad &s) {
    if (!s.on || s.car < 0 || s.car >= VEH_MAX) return false;
    const Vehicle &c = cars.v[s.car];
    return c.on && c.gen == s.gen && c.driver != DR_PLAYER && !c.wrecked && c.health >= .10f;
  };
  for (auto &q : u)
    if (q.task == Squad::ANSWER && available(q) && (call.by!=DR_GANG||len2(flat(q.to-p))<65.f*65.f)) return;
  if(call.by==DR_GANG && room()>2){
    vec3 at,goal;float yaw;
    if(responseLane(p,2,at,yaw,goal)){
      int car=unit(VK_POLICE,at,yaw,2,Squad::ANSWER);
      if(car>=0){
        u[car].to=goal;u[car].zone=-2;answerT=12;
        gDash.talk("DISPATCH","Rival crews fighting. Units respond to the corner.");
        return;
      }
    }
  }
  answerT = 40;
  int n = -1;
  for (int i = 0; i < UNITS; i++)
    if (u[i].law && u[i].task == Squad::PATROL && available(u[i])) n = i;
  vec3 q;
  float yaw;
  if (n < 0 && adopt())
    for (int i = 0; i < UNITS; i++)
      if (u[i].task == Squad::CHASE && u[i].foe < 0 && available(u[i])) n = i;
  if (n < 0 && room() > 3 && spot(80, 150, 0, q, yaw)) n = unit(VK_POLICE, q, yaw, 2, Squad::ANSWER);
  if (n < 0) {
    answerT = 3;
    life.calls.push_back({p, gTime - 5, call.by});
    return;
  }
  Squad &m = u[n];
  m.task = Squad::ANSWER;
  m.to = p;
  m.t = m.still = 0;
  m.pilot.reset();
  cars.v[m.car].siren = true;
  float s;
  if (int l = gMap.nearest(p, &s, {0, 0, 0}, false, 40); l >= 0) m.to = gMap.at(l, s);
  gDash.talk("DISPATCH", r.chance(.5f) ? "We have a caller. Nearest car, please respond." : "Caller reports a disturbance. One unit, check it out.");
}
void Police::dispatch(float dt) {
  const int st = hero.stars();
  spawnT -= dt;
  heliT -= dt;
  if ((beatT -= dt) <= 0) {
    beatT = 1.2f;
    int n = 0;
    for (auto &q : a) n += q.on && !q.out && q.role != AR_THUG && q.unit < 0 && len(q.p - hero.p) < 110;
    if (n < (st < 2 ? 2 : 0) && !hero.busted) {
      vec3 c = hero.p + turned({1, 0, 0}, r.r(-PI, PI)) * r.r(45, 85);
      if (const Block *b = gMap.blockAt(c.x, c.z)) {
        vec3 q{r.chance(.5f) ? b->x0 + 2.4f : b->x1 - 2.4f, CURB, clampf(c.z, b->z0 + 4, b->z1 - 4)};
        if (r.chance(.6f)) q = {clampf(c.x, b->x0 + 4, b->x1 - 4), CURB, r.chance(.5f) ? b->z0 + 2.4f : b->z1 - 2.4f};
        vec3 nn, w = q;
        if (len(q - hero.p) > 28 && halLand(q.x,q.z) && tileReady(q) && ::HAL::unseen(q, 28) && !W.collide(w, .4f, .4f, 1.6f, nn)) {
          int k = person(AR_COP, q, r.r(-PI, PI), WP_PISTOL);
          if (k >= 0) a[k].job = Actor::BEAT;
        }
      }
    }
  }
  if ((crookT -= dt) <= 0) {
    crookT = r.r(260, 480);
    if (st == 0 && !hero.busted) {
      crooks();
      bool ok = false;
      for (auto &q : u) ok |= q.on && q.task == Squad::CROOK;
      if (!ok) crookT = 12;
    }
  }
  if ((answerT -= dt) <= 0 && !life.calls.empty()) {
    // An unrelated disturbance can draw a patrol, but cannot reveal his position or bury a valid tip.
    if (st > 0 && unseen > 1.2f) {
      for (auto it = life.calls.rbegin(); it != life.calls.rend(); ++it)
        if (it->by == DR_PLAYER && len(it->p - hero.p) < 40) {
          last = it->p;
          evade = std::max(0.f, evade - .25f);
          break;
        }
    }
    const Life::Call q = life.calls.back();
    life.calls.clear();
    if (st == 0 && !hero.busted && gTime - q.t < 30) answer(q);
  }
  if (hero.busted || hero.dead) return;
  if ((rankT -= dt) <= 0) {
    rankT = .3f;
    std::vector<std::pair<float, int>> q;
    for (int i = 0; i < UNITS; i++)
      if (u[i].on && u[i].law && u[i].task == Squad::CHASE && u[i].crew > 0 && u[i].foe < 0) q.push_back({len(cars.v[u[i].car].p - hero.p), i});
    std::sort(q.begin(), q.end());
    for (size_t i = 0; i < q.size(); i++) u[q[i].second].rank = (int)i;
  }
  if (st == 0) return;
  blockT -= dt * (unseen < 1.5f);
  static const int cars_[] = {0, 1, 2, 3, 4, 7}, suvs[] = {0, 0, 0, 0, 1, 2}, vans[] = {0, 0, 0, 0, 0, 2};
  int n = unseen > 5 ? std::max(0, cars_[st] - 3) : 0, big = 0, van = 0;
  for (auto &q : u)
    if (q.on && q.law && q.task == Squad::CHASE) {
      n += q.crew > 0 || insiders((int)(&q - u)) > 0;
      big += cars.v[q.car].kind == VK_SUV;
      van += cars.v[q.car].kind == VK_VAN;
    }
  if (spawnT <= 0) {
    spawnT = .5f;
    if (n < cars_[st]) {
      vec3 p;
      float yaw;
      if (adopt())
        spawnT = 1.5f;
      else if (room() > (n == 0 ? 0 : 1)) {
        const float hv = hero.riding() ? len(hero.v) : 0;
        const int side = hv < 8 || unseen > 1.2f ? 0 : quick > 0 && r.chance(.5f) ? -1 : 1;
        // A first unit on a crowded block should approach on an open,
        // inbound lane before the pedestrian can disappear into a search.
        // Never place it in view, or use a hidden player's current location.
        vec3 goal;
        const bool inbound = n == 0 && hv < 8 && unseen < 1.2f && responseLane(last, 2, p, yaw, goal, true);
        if (!inbound && !spot(side < 0 ? 44 : 75, side < 0 ? 95 : 145, side, p, yaw)) return;
        int k = van < vans[st] ? VK_VAN : big < suvs[st] ? VK_SUV : VK_POLICE;
        int i = unit(k, p, yaw, k == VK_VAN ? 4 : 2, Squad::CHASE);
        if (i >= 0 && side < 0) {
          Vehicle &c = cars.v[u[i].car];
          c.v = c.fwd() * std::min(hv + 3, 32.f);
          for (float &w : c.wv) w = len(c.v) / c.s().wheelR;
        }
        quick--;
        spawnT = (quick > 0 ? 1.f : st > 4 ? 3.f : (float)(12 - st)) * r.r(.7f, 1.5f);
      }
    }
  }
  if (st >= 3 && blockT <= 0 && hero.riding() && len(hero.v) > 9) {
    blockT = .8f;
    for (float left : {std::min(170.f, 95 + len(hero.v) * 2.2f), 268.f, 330.f})
      if (blockT < 1) barricade(left);
  }
  if (st >= 4 && !heli.on && heliT <= 0) {
    heli = Chopper();
    heli.on = true;
    vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * 190.f;
    heli.p = hero.p + e;
    float s;
    int w = streets.nearest(heli.p, s);
    if (w >= 0) heli.p = streets.at(2 * w, s);
    heli.p.y = hero.p.y + 60;
    heli.beam = heli.via = hero.p;
    gDash.talk("AIR 4", "Air Four on station. We have eyes on him.");
  }
}

// ---- the helicopter ----
// It keeps above the streets, because the houses are taller than it dares to climb, and hangs back about twenty metres with its light on him.
void Police::fly(float dt) {
  Chopper &c = heli;
  c.t += dt;
  c.rotor = fmodf(c.rotor + dt * 31, TAU);
  const float D = len(c.p - hero.p);
  if (c.down) {
    c.v.y -= 7 * dt;
    c.v = damp(c.v, vec3{0, c.v.y, 0}, .5f, dt);
    c.yaw += 5.5f * dt;
    c.p += c.v * dt;
    c.q = qmul(qaxis({0, 1, 0}, -c.yaw), qmul(qaxis({0, 0, 1}, -.35f), qaxis({1, 0, 0}, .3f)));
    if (fmodf(c.t, .05f) < dt) fx.smoke(c.p + vec3{0, 1.6f, 0}, {0, 2, 0}, 1.4f, .9f, 2.2f);
    if (c.p.y < W.ground(c.p.x, c.p.z, c.p.y + 1).y + .8f || W.ray(c.p + vec3{0, 1, 0}, norm(c.v), 2.5f) < 2.5f) {
      fx.explode(c.p, 1.7f);
      noiseAt(SX_BOOM, c.p, 1.1f);
      gEvents.push(EV_EXPLODE, c.p, 1, -1, 0);
      c.on = false;
      heliT = 70;
    }
    return;
  }
  if (c.hp <= 0) {
    c.down = true;
    c.t = 0;
    fx.explode(c.p + vec3{0, 1.5f, 0}, .6f);
    gDash.talk("AIR 4", "We're hit! Going down, going down!");
    gDash.say("HELICOPTER DOWN", "The city would like a word about the bill.", 0xffb52e, 3);
    return;
  }
  const bool dry = hero.stars() == 4 && c.t > 40, away = hero.stars() < 4 || hero.dead || hero.busted || dry;
  if (dry && c.t - dt <= 40) gDash.talk("AIR 4", "Air Four, low on fuel. Heading back to the pad.");
  if (away && c.t > 3 && (c.p.y > hero.p.y + 150 || (D > 160 && !W.clear(hero.p + vec3{0, 2, 0}, c.p)))) {
    c.on = false;
    heliT = dry ? 70 : 8;
    return;
  }
  const vec3 who = unseen < 1.2f ? hero.p : last;
  if ((c.think -= dt) <= 0) {
    c.think = .4f;
    float s = 0;
    int w = streets.nearest(who, s);
    vec3 d{1, 0, 0}, t = w >= 0 ? streets.at(2 * w, s, &d) : who;
    const bool open = w < 0 || len(flat(t - who)) > 45 || !halLand(who.x,who.z) || (w < (int)gMap.road.size() && gMap.road[w].kind == RK_BRIDGE);
    vec3 back = norm(flat(c.p - who) + vec3{.01f, 0, 0});
    if (open)
      c.via = who + back * 24.f + vec3{-d.z, 0, d.x} * 20.f;
    else {
      if (dot(d, back) < 0) d = -d;
      float go = std::min(22.f, streets.way[w].len * .4f);
      t = t + d * go;
      static std::vector<int> leg;
      float s0, s1;
      vec3 at{c.p.x, who.y, c.p.z};
      c.via = t;
      if (len(flat(at - t)) > 40 && streets.find(at, len(c.v) > 2 ? norm(flat(c.v)) : t - at, t, leg, s0, s1)) {
        float ahead = 16 + len(c.v) * .8f, q = s0;
        for (int l : leg) {
          float L = l == leg.back() ? s1 : streets.way[l >> 1].len;
          if (q + ahead < L || l == leg.back()) {
            c.via = streets.at(l, std::min(q + ahead, L));
            break;
          }
          ahead -= L - q;
          q = 0;
        }
      }
    }
    if (!away && D < 130 && len(c.beam - hero.p) < 11 && W.clear(c.p, hero.p + vec3{0, 1.3f, 0})) spotted();
  }
  vec3 to = c.via;
  to.y = away ? c.p.y + 30 : std::max(who.y, to.y) + 27 + 2 * sinf(c.t * .5f);
  vec3 v0 = c.v;
  c.v = damp(c.v, slower((to - c.p) * .95f, 47), 1.7f, dt);
  c.v.y = clampf(c.v.y, -9, 9);
  c.p += c.v * dt;
  vec3 e = flat(who - c.p), ac = (c.v - v0) / dt;
  c.yaw = lerpAng(c.yaw, len(c.v) > 16 ? atan2f(c.v.z, c.v.x) : atan2f(e.z, e.x), 1 - expf(-1.8f * dt));
  vec3 f = yawDir(c.yaw), rt{-f.z, 0, f.x};
  static float pt = 0, rl = 0;
  pt = damp(pt, clampf(dot(c.v, f) * .008f + dot(ac, f) * .025f, -.35f, .4f), 4, dt);
  rl = damp(rl, clampf(dot(c.v, rt) * .010f + dot(ac, rt) * .03f, -.35f, .35f), 4, dt);
  c.q = qmul(qaxis({0, 1, 0}, -c.yaw), qmul(qaxis({0, 0, 1}, -pt), qaxis({1, 0, 0}, rl)));
  vec3 aim = unseen < 1.2f ? hero.p + hero.v * .25f : last + vec3{cosf(c.t * .9f), 0, sinf(c.t * 1.3f)} * std::min(30.f, gDash.searchR * .4f);
  aim.y = hero.p.y;
  vec3 m = aim - c.beam;
  c.beam += slower(m * (3.5f * dt), (hero.stars() > 4 ? 26 : 21) * dt);
  if (hero.stars() >= 5 && D < 75 && unseen < 1 && !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL && (c.fire -= dt) <= 0) {
    c.fire = fmodf(c.t, 6) < 1.6f ? .16f : 1.1f;
    vec3 o = c.p + rt * (dot(e, rt) > 0 ? 1.3f : -1.3f) + vec3{0, 1, 0}, to2 = mark(r.chance(.3f)) + r.dir() * r.r(.3f, 1.9f);
    if (W.clear(o, to2)) {
      vec3 k = norm(to2 - o);
      fx.flash(o + k * .4f, k);
      noiseAt(SX_SHOT, c.p, 1, .8f);
      player.bullet(o, k, 100, .2f, DR_COP, -1);
    }
  }
}

// ---- tyres ----
void Police::puncture(int car, int w) {
  Vehicle &c = cars.v[car];
  if (holesGen[car] != c.gen) {
    holesGen[car] = c.gen;
    holes[car] = 0;
  }
  if (holes[car] >> w & 1) return;
  holes[car] |= 1 << w;
  c.health = std::min(c.health, .97f);
  vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
  noiseAt(SX_BLOWOUT, p, .8f, r.r(.92f, 1.08f));
  fx.burst(p, {0, 1, 0}, 8, 2, {.3f, .3f, .3f}, .5f, .09f, Fx::VAPOUR, .2f, .7f);
  if (car == hero.veh) {
    player.shake = std::max(player.shake, .2f);
    gDash.hint("You have a flat tire");
  }
}
void Police::tyres(float dt) {
  for (int i = 0; i < STRIPS; i++)
    if (strip[i].half > 0) {
      LawS::Strip &s = strip[i];
      if ((stripT[i] -= dt) < 0 && ::HAL::unseen(s.p, 40)) {
        s.half = 0;
        continue;
      }
      vec3 u = yawDir(s.yaw), n{-u.z, 0, u.x};
      for (auto &c : cars.v)
        if (c.on && c.mode == VM_SIM && c.driver != DR_COP && fabsf(c.p.x - s.p.x) < 9 && fabsf(c.p.z - s.p.z) < 9 && fabsf(c.p.y - s.p.y) < 1.5f)
          for (int w = 0; w < 4; w++) {
            vec3 d = c.at(wheelHub(c.kind, w, .4f, nullptr)) - s.p;
            if (fabsf(dot(d, u)) < s.half && fabsf(dot(d, n)) < .25f + len(c.v) * dt) puncture(c.id, w);
          }
    }
  for (auto &c : cars.v)
    if (c.on && holes[c.id]) {
      if (holesGen[c.id] != c.gen || c.health > .999f) {
        holes[c.id] = 0;
        continue;
      }
      if (c.mode != VM_SIM) continue;
      int n = 0;
      float pull = 0;
      for (int w = 0; w < 4; w++)
        if (holes[c.id] >> w & 1) {
          n++;
          pull += w & 1 ? 1.f : -1.f;
        }
      const float v = len(c.v);
      if (v < .5f) continue;
      c.in.steer = clampf(c.in.steer + pull * .07f + .05f * n * sinf(gTime * 11 + c.id), -1, 1);
      if (v > 28 - 3.f * n) {
        c.in.thr = std::min(c.in.thr, 0.f);
        c.v -= c.v * (dt * 1.1f * n / v);
      } else
        c.in.thr *= 1 - .08f * n;
      if (v > 4 && fmodf(gTime + c.id * .01f, .07f) < dt)
        for (int w = 0; w < 4; w++)
          if (holes[c.id] >> w & 1) {
            vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
            p.y = c.p.y + .05f;
            fx.sparks(p, c.v * -.25f + vec3{0, 1, 0}, 2);
          }
      if (fmodf(gTime + c.id * .03f, .33f) < dt) noiseAt(SX_SCRAPE_CAR, c.p, .25f, .7f);
    }
}

// ---- every tick ----
void Police::step(float dt) {
  streets.init();
  tick++;
  shooters = melee = 0;
  hear();
  watch(dt);
  dispatch(dt);
  for (int i = 0; i < UNITS; i++)
    if (u[i].on) drive(i, dt);
  for (int k = 0; k < LAW_N; k++)
    if (a[k].on) act(k, dt);
  tyres(dt);
  if (heli.on) fly(dt);
  if (hero.hp < hp0 - 1e-4f) hurtT = 0;
  hurtT += dt;
  hp0 = hero.hp;
  if (hurtT > 9 && hero.hp > 0 && hero.hp < .5f && !hero.dead) hp0 = hero.hp = std::min(.5f, hero.hp + .035f * dt);  // he gets his breath back, up to half
  const bool red = fmodf(gTime, .7f) < .35f;
  if (hero.heat > 0) {
    for (auto &m : u)
      if (m.on && m.law && (m.crew > 0 || m.task == Squad::BLOCK) && m.task != Squad::PATROL && len(cars.v[m.car].p - hero.p) < 340)
        gDash.blip(cars.v[m.car].p, red ? 0xff4038 : 0x4a8cff, BI_COP);
    if (heli.on) gDash.blip(heli.p, red ? 0xffffff : 0x4a8cff, BI_COP);
  }
  for (auto &n : a) {
    if (!n.on || n.out) continue;
    const float dd = len(n.p - hero.p);
    if (n.gang >= 0) {
      if (n.gangRole == 0 && dd < 100)
        gDash.blip(n.p, GANG_COL[n.gang], LCCrew::isAlly(n) || gangs.member==n.gang ? BI_FRIEND : gangs.member>=0 && !LCCrew::friendly(n) ? BI_ENEMY : BI_DOT);
    } else if ((n.role == AR_THUG ? n.hostile : hero.heat > 0 && n.job != Actor::BOARD) && dd < 160)
      gDash.blip(n.p, n.role == AR_THUG ? 0xe03028 : 0x4a8cff, n.role == AR_THUG ? BI_ENEMY : BI_DOT);
  }
}

// ---- pictures ----
void Police::write(Snap &s) const {
  for (int k = 0; k < LAW_N; k++) {
    const Actor &n = a[k];
    NpcS o;
    if (n.on) {
      o.id = (int16_t)n.id;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.react = n.react;
      o.gaze = 0;
      const bool drawn = n.role == AR_THUG ? n.hostile || !n.gun() : n.aim > .05f || (n.role == AR_SWAT) || (hero.stars() >= 3 && n.job != Actor::BEAT);
      o.item = drawn || n.swing >= 0 ? (int16_t)((n.swing >= 0 && n.blow == 4 ? WP_BAT : n.weapon) | (n.flash > 0 ? 16 : 0)) : (int16_t)0;
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)(RAG_N + n.rag);
        s.rag[RAG_N + n.rag].npc = (int16_t)(NPC_N + k);
        s.rag[RAG_N + n.rag].k = rag[n.rag].skel(n.look);
        o.item = 0;
      } else if (n.out) {
        o.pose = PK_FALLEN;
        o.a = n.downT;
        o.item = 0;
      } else if (n.swing >= 0) {
        o.pose = PK_PUNCH;
        o.a = n.swing;
        o.b = (float)n.blow;
      } else if (n.aim > .25f) {
        o.pose = PK_AIM;
        o.a = n.pitch - (1 - smooth(.25f, .85f, n.aim)) * .9f;
        o.b = n.kick;
        o.cheer = n.crouch;
      } else if (n.job == Actor::FLEE) {
        o.pose = PK_RUN;
        o.b = .5f;
      }
    }
    s.npc[NPC_N + k] = o;
  }
  for (auto &c : cars.v)
    if (c.on && holes[c.id] && holesGen[c.id] == c.gen && !c.wrecked && c.up().y > .8f) {
      VehS &o = s.veh_[c.id];
      float roll = 0, nose = 0;
      for (int w = 0; w < 4; w++)
        if (holes[c.id] >> w & 1) o.p.y -= .018f, roll += w & 1 ? 1 : -1, nose += w < 2 ? -1 : 1;
      const VehSpec &q = c.s();
      o.q = qmul(o.q, qmul(qaxis({1, 0, 0}, roll * .018f / q.track), qaxis({0, 0, 1}, nose * .036f / (q.axF - q.axR))));
    }  // a corner that sits on its rim
  LawS &l = s.law;
  l.heli = heli.on;
  l.p = heli.p;
  l.q = heli.q;
  l.rotor = heli.t * 31;
  l.beam = heli.beam;
  for (int i = 0; i < STRIPS; i++) l.strip[i] = strip[i];
  int n = 0;
  for (auto &m : u)
    if (m.on && m.law && n < 6 && cars.v[m.car].on && cars.v[m.car].gen == m.gen && cars.v[m.car].kind != VK_POLICE) l.armour[n++] = (int16_t)m.car;
}
static void chopperMesh(Mesh &o, Mesh &blades, Mesh &strip) {
  MB m(&o);
  const vec3 navy = rgb(0x16233f), white = rgb(0xdadde2);
  auto ring = [&](float x, float y, float h, float w, vec3 c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CARPAINT, .28f}; };
  const Ring body[] = {ring(2.75f, 1.02f, .10f, .12f, navy), ring(2.5f, 1.06f, .36f, .42f, navy),   ring(1.9f, 1.18f, .62f, .74f, navy),
                       ring(1.0f, 1.32f, .84f, .94f, navy),  ring(.1f, 1.42f, .95f, 1.0f, navy),    ring(-.9f, 1.5f, .90f, .96f, navy),
                       ring(-1.7f, 1.68f, .62f, .66f, navy), ring(-2.4f, 1.92f, .34f, .32f, white), ring(-3.1f, 1.98f, .29f, .27f, white),
                       ring(-3.3f, 2.0f, .28f, .26f, navy),  ring(-4.6f, 2.1f, .22f, .20f, navy),   ring(-6.4f, 2.28f, .15f, .13f, navy)};
  m.loft(body, 12, 18, true, .82f);
  m.st = S(0x0a0f16, M_CARPAINT, .06f);
  m.ball({1.45f, 1.52f, 0}, {1.12f, .66f, .82f}, 18, 10);
  for (float z : {-1.f, 1.f}) {
    m.quad({.75f, 1.35f, z * 1.012f}, {-.75f, 1.42f, z * 1.02f}, {-.75f, 1.98f, z * .86f}, {.75f, 1.95f, z * .84f});
    m.quad({.75f, 1.95f, z * .84f}, {-.75f, 1.98f, z * .86f}, {-.75f, 1.42f, z * 1.02f}, {.75f, 1.35f, z * 1.012f});
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-.35f, 2.42f, 0}, {.85f, .24f, .36f});
  m.st = S(0x24272c, M_METAL, .4f, 0, .6f);
  m.cyl({0, 2.5f, 0}, {0, 3.02f, 0}, .10f, .08f, 10);
  m.ball({0, 3.02f, 0}, {.2f, .1f, .2f}, 10, 6);
  m.cyl({-1.0f, 2.45f, .28f}, {-1.6f, 2.5f, .34f}, .12f, .14f, 10);
  m.st = S(0x2a2d33, M_METAL, .45f, 0, .5f);
  for (float z : {-1.08f, 1.08f}) {
    m.tube({{-1.75f, .06f, z}, {1.55f, .06f, z}, {2.0f, .14f, z}, {2.25f, .34f, z}}, .045f, 8);
    for (float x : {-.95f, .85f}) m.cyl({x, .06f, z}, {x, .72f, z * .55f}, .04f, .05f, 8, false);
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-6.25f, 2.9f, 0}, {.32f, .72f, .035f});
  m.box({-6.05f, 1.86f, 0}, {.22f, .34f, .03f});
  m.box({-5.2f, 2.2f, 0}, {.22f, .025f, 1.05f});
  m.st = S(0x1a1c20, M_METAL, .4f, 0, .5f);
  for (int i = 0; i < 6; i++) {
    float t = i * PI / 3;
    m.box({-6.3f + cosf(t) * .45f, 2.75f + sinf(t) * .45f, .2f}, {.06f + .38f * fabsf(cosf(t)), .06f + .38f * fabsf(sinf(t)), .01f});
  }
  m.st = S(0x15171b, M_METAL, .4f, 0, .5f);
  m.cyl({1.9f, .48f, 0}, {2.15f, .36f, 0}, .17f, .2f, 14);
  m.st = S(0xfff4d8, M_GLOW, .5f, 5);
  m.cyl({2.15f, .36f, 0}, {2.16f, .355f, 0}, .17f, .17f, 14);
  for (float z : {-1.f, 1.f}) {
    m.st = S(0xffffff, M_SIGN, .45f);
    vec3 a{-.35f - .8f * z, 1.02f, z * 1.03f}, b{-.35f + .8f * z, 1.02f, z * 1.03f}, up{0, .36f, -z * .012f};
    m.quadUV(a, b, b + up, a + up, LawSigns::side);
    vec3 c{-4.0f - .5f * z, 2.0f, z * .235f}, d{-4.0f + .5f * z, 2.0f, z * .235f};
    m.quadUV(c, d, d + vec3{0, .24f, 0}, c + vec3{0, .24f, 0}, LawSigns::tail);
  }
  MB r(&blades);
  r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  for (int i = 0; i < 4; i++) {
    r.X = mQuat(qaxis({0, 1, 0}, i * PI / 2));
    r.box({2.7f, 0, 0}, {2.35f, .018f, .13f});
    r.st = S(i & 1 ? 0xd8b020 : 0x17191d, M_METAL, .5f, 0, .4f);
    r.box({4.95f, 0, 0}, {.12f, .019f, .132f});
    r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  }
  MB s(&strip);
  s.st = S(0x202226, M_RUBBER, .8f);
  s.box({0, .012f, 0}, {.5f, .012f, .16f});
  s.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
  for (int i = 0; i < 16; i++)
    for (float z : {-.09f, .09f}) s.cyl({-.47f + i * .0627f, .02f, z}, {-.47f + i * .0627f, .085f, z}, .004f, .0005f, 5, false);
}
void Police::draw(MB &b, const Snap &s, const View &v) {
  static GpuMesh body, blades, spikes, side[2];
  if (!body.n) {
    Mesh o, r, k;
    chopperMesh(o, r, k);
    body.upload(o);
    blades.upload(r);
    spikes.upload(k);
    for (int van = 0; van < 2; van++) {  // lettering for the armoured trucks, in body axes and fine enough to buckle with the door it is on
      Mesh t;
      MB m(&t);
      m.st = S(0xffffff, M_SIGN, .45f);
      const VehSpec &sp = VEH[van ? VK_VAN : VK_SUV];
      const vec3 c{van ? -1.0f : -.15f, sp.cy + (van ? .22f : -.07f), sp.half.z + (van ? .05f : .02f)}, h{van ? 1.42f : .95f, van ? .345f : .23f, 0};
      const vec4 u = LawSigns::side;
      const int NX = 14, NY = 4;
      for (float z : {-1.f, 1.f})
        for (int i = 0; i < NX; i++)
          for (int j = 0; j < NY; j++) {
            const float a = (float)i / NX, b_ = (float)(i + 1) / NX, d = (float)j / NY, e = (float)(j + 1) / NY;
            auto P = [&](float s_, float t_) { return vec3{c.x + (s_ * 2 - 1) * h.x * z, c.y + (t_ * 2 - .87f) * h.y, c.z * z}; };
            m.quadUV(P(a, d), P(b_, d), P(b_, e), P(a, e), {lerpM(u.x, u.z, a), lerpM(u.y, u.w, d), lerpM(u.x, u.z, b_), lerpM(u.y, u.w, e)});
          }
      side[van].upload(t);
    }
  }
  const vec3 f = norm(v.at - v.eye);
  const float night = gEnv.night();
  int crowd = 0;
  for (int i = NPC_N; i < NPC_ALL; i++) crowd += s.npc[i].id >= 0 && len(s.npc[i].p - v.eye) < 22;
  const float coarse = R.coarse() + .12f * std::max(0, crowd - 5);  // a dozen men around him need not all be drawn in full detail
  for (int i = NPC_N; i < NPC_ALL; i++) {
    const NpcS &n = s.npc[i];
    if (n.id < 0) continue;
    vec3 d = n.p + vec3{0, 1, 0} - v.eye;
    float L = len(d);
    if (L > 130 || (dot(d, f) < -3 && L > 14)) continue;
    const Look &k = faces[n.id & 63];
    Skel q = npcSkel(n, k, s);
    drawPerson(b, q, k, lodFor(L * coarse), moodOf(n));
    fx.feet(q, L);
    if (L < 60) player.drawItem(q, n.item, n.pose == PK_AIM ? yawDir(n.yaw) * cosf(n.a) + vec3{0, sinf(n.a), 0} : vec3{0, 0, 0});
  }
  for (auto &t : s.law.strip)
    if (t.half > 0 && len(t.p - v.eye) < 90)
      for (int i = 0, n = std::max(1, (int)(t.half * 2)); i < n; i++)
        R.inst(&spikes, mTrans(t.p + yawDir(t.yaw) * ((i + .5f) - n * .5f)) * mQuat(qaxis({0, 1, 0}, -t.yaw)));
  for (int i : s.law.armour)
    if (i >= 0 && s.veh_[i].kind >= 0 && s.veh_[i].burn < .5f) {  // the armoured trucks: lettering and a light bar bolted on
      const VehS &o = s.veh_[i];
      const VehSpec &sp = VEH[o.kind];
      float D = len(o.p - v.eye);
      if (D > 220) continue;
      mat4 X = mTrans(o.p) * mQuat(o.q);
      const bool van = o.kind == VK_VAN;
      const vec3 *dn = o.dent >= 0 ? gDents.d[o.dent].d : nullptr;
      R.inst(&side[van], X, {1, 1, 1, 0}, dn && D < 90 ? R.defRow(sp.half, sp.cy, dn) : -1);
      const float x = van ? .35f : .0f, top = sp.cy + sp.half.y - (van ? .07f : .05f);
      const vec3 sunk = dn ? latticeAt(sp, dn, {x, sp.cy + sp.half.y, 0}) : vec3{0, 0, 0};
      const float fl = fmodf(s.t * 2.3f + i * .37f, 1.f);
      const bool on = o.lights & VL_SIREN && fmodf(fl * 6, 1.f) < .55f;
      mat4 k = b.X;
      b.X = X * mTrans(sunk) *
            (dn ? mQuat(qbasis(norm(vec3{1, latticeAt(sp, dn, {x + .4f, sp.cy + sp.half.y, 0}).y - sunk.y, 0}),
                               norm(vec3{0, 1, latticeAt(sp, dn, {x, sp.cy + sp.half.y, -.5f}).y - latticeAt(sp, dn, {x, sp.cy + sp.half.y, .5f}).y})))
                : mat4());
      b.st = S(0x16181c, M_METAL, .5f, 0, .3f);
      b.box({x, top + .05f, 0}, {.13f, .045f, .62f});
      for (float z : {-1.f, 1.f}) {
        const bool lit = on && (fl < .5f) == (z < 0);
        b.st = S(z < 0 ? 0xff2418 : 0x2a60ff, lit ? M_GLOW : M_PLAIN, .3f, lit ? 6 : 0);
        b.box({x, top + .12f, z * .36f}, {.11f, .05f, .22f});
      }
      b.X = k;
      if (on && D < 90)
        R.light(o.p + qrot(o.q, vec3{x, top + .4f, fl < .5f ? -.4f : .4f}), (fl < .5f ? vec3{1, .08f, .06f} : vec3{.10f, .22f, 1}) * lerpM(1.2f, 5.f, night),
                17);
    }
  if (s.law.heli) {
    const LawS &l = s.law;
    mat4 X = mTrans(l.p) * mQuat(l.q);
    R.inst(&body, X);
    R.inst(&blades, X * mTrans({0, 3.04f, 0}) * mQuat(qaxis({0, 1, 0}, l.rotor)));
    vec3 o = l.p + qrot(l.q, {2.1f, .4f, 0}), d = norm(l.beam - o);
    float day = 1 - night, bl = fmodf(s.t, 1.1f);
    R.light(o, vec3{1, .96f, .86f} * (night * 21 + day * 4), len(l.beam - o) * 1.5f + 12, d, .9925f);
    if (bl < .09f) R.light(l.p + vec3{0, -.2f, 0}, {5, .3f, .2f}, 14);
  }
}
// ---- street crews: what they wear and how they are numbered ----
static Look gangLook(int g, int role, Rng &r) {
  if (role == 1) {  // the man with the little bags
    Look l = thugLook(r, g);
    l.topT = 2;
    l.top = rgb(0x15161a);
    l.top2 = rgb(GANG_COL[g]) * .55f;
    l.hatT = 5;
    l.hat = l.top;
    l.bag = 2;
    l.bagC = rgb(0x1c1d21);
    l.glasses = true;
    l.wear = 0;
    l.ndCrew=g;
    l.top=lerpM(rgb(0x101125),rgb(GANG_COL[g]),role==0?.58f:.19f);
    l.top2=rgb(GANG_COL[g])*.85f; l.trim=rgb(GANG_COL[g]); l.hat=lerpM(l.top,rgb(0x141329),.6f);
    l.sole=rgb(GANG_COL[g]); l.pants=rgb(g==3?0x25183d:0x15192c);
    return l;
  }
  if (role == 2) {  // a girl working the red-light corner
    Look l = citizenLook(r);
    l.fem = true;
    l.skirt = true;
    l.bag = l.hold = 0;
    l.phones = l.open = l.stripes = l.capBack = false;
    l.hatT = 0;
    l.wear = 0;
    l.beard = 0;
    l.belly = 0;
    l.topT = r.chance(.5f) ? 0 : 2;
    l.top = rgb(0x19191e);
    l.top2 = rgb(GANG_COL[g]) * .55f;
    l.pants = rgb(GANG_COL[g]) * (r.chance(.5f) ? .55f : .40f);
    l.trim = rgb(GANG_COL[g]) * .75f;
    l.shoeT = 2;
    l.shoe = rgb(0x131315);
    l.hairT = r.chance(.45f) ? 1 : r.chance(.5f) ? 4 : 5;
    l.age = -.2f;
    l.ndCrew=g;
    l.top=lerpM(rgb(0x101125),rgb(GANG_COL[g]),role==0?.58f:.19f);
    l.top2=rgb(GANG_COL[g])*.85f; l.trim=rgb(GANG_COL[g]); l.hat=lerpM(l.top,rgb(0x141329),.6f);
    l.sole=rgb(GANG_COL[g]); l.pants=rgb(g==3?0x25183d:0x15192c);
    return l;
  }
  Look l = thugLook(r, g);
  l.bag = l.hold = 0;
  l.phones = l.open = l.stripes = l.capBack = false;
  l.skirt = false;
  l.fem = false;
  l.wear = 0;
  l.belly = 0;
  switch (g) {
    case 0:  // Redline
      l.topT = r.chance(.4f) ? 0 : r.chance(.5f) ? 2 : 1;
      l.top = rgb(r.chance(.5f) ? 0xc41c1c : 0xa11616);
      l.top2 = rgb(0x6b0e10);
      l.hatT = r.chance(.5f) ? 5 : 1;
      l.hat = rgb(r.chance(.6f) ? 0xb32121 : 0x141416);
      l.pants = rgb(r.chance(.5f) ? 0x18191e : 0x2a2d3a);
      l.shoe = rgb(r.chance(.5f) ? 0xd8d4ca : 0x161416);
      break;
    case 1:  // Blue Shift
      l.topT = r.chance(.4f) ? 0 : r.chance(.5f) ? 2 : 1;
      l.top = rgb(r.chance(.5f) ? 0x2350e0 : 0x1a36b4);
      l.top2 = rgb(0x0d1a55);
      l.hatT = r.chance(.5f) ? 5 : 1;
      l.hat = rgb(r.chance(.6f) ? 0x1e3cbc : 0x141416);
      l.pants = rgb(r.chance(.5f) ? 0x18191e : 0x252a36);
      l.shoe = rgb(r.chance(.5f) ? 0xd8d4ca : 0x161416);
      break;
    case 2:  // Arc Riders, the speedbike crew
      l.topT = 2;
      l.top = rgb(0x15a7a2);
      l.top2 = rgb(0x141518);
      l.hatT = 1;
      l.hat = rgb(r.chance(.5f) ? 0x15a7a2 : 0x15161a);
      l.pants = rgb(0x1d222d);
      l.trim = rgb(0x18c3bd);
      l.shoeT = 2;
      l.shoe = rgb(0x111114);
      break;
    case 3:  // Spectres, the chopper club
      l.topT = 2;
      l.top = rgb(0x25262a);
      l.top2 = rgb(0x9aa4b2);
      l.hatT = r.chance(.35f) ? 5 : 1;
      l.hat = rgb(r.chance(.5f) ? 0x9aa4b2 : 0x141314);
      l.pants = rgb(0x23262e);
      l.shoeT = 2;
      l.shoe = rgb(0x111114);
      l.beard = r.chance(.5f) ? 2 : l.beard;
      break;
    case 4:  // Acid Kids
      l.topT = 1;
      l.top = rgb(r.chance(.5f) ? 0x35c25a : 0x228c40);
      l.top2 = rgb(0xe0801c);
      l.hatT = 2;
      l.hat = rgb(r.chance(.5f) ? 0x35c25a : 0xe0801c);
      l.pants = rgb(0x252a34);
      l.wear = WR_SHORTS;
      l.shoeT = 0;
      l.shoe = rgb(0xe2ded4);
      break;
    default:  // Scrappers
      l.topT = r.chance(.6f) ? 1 : 2;
      l.top = rgb(r.chance(.5f) ? 0x8a4a22 : 0x6a3a1e);
      l.top2 = rgb(0xd08024);
      l.hatT = 5;
      l.hat = l.top;
      l.pants = rgb(0x1c1d22);
      l.shoeT = 1;
      l.shoe = rgb(0x222224);
      break;
  }
  l.ndCrew=g;
  l.top=lerpM(rgb(0x101125),rgb(GANG_COL[g]),role==0?.58f:.19f);
  l.top2=rgb(GANG_COL[g])*.85f; l.trim=rgb(GANG_COL[g]); l.hat=lerpM(l.top,rgb(0x141329),.6f);
  l.sole=rgb(GANG_COL[g]); l.pants=rgb(g==3?0x25183d:0x15192c);
  return l;
}
static int gangActorCount() {
  int n = 0;
  for (const auto &q : police.a) n += q.on && q.gang >= 0 && !LCCrew::isAlly(q);
  return n;
}
Gangs::Gangs() {
  for (int i = 0; i < GANG_TURF; i++) {
    Turf &t = turf[i];
    t.at = GANG_TURF_POS[i];
    t.dir = {1, 0, 0};
    t.side = {0, 0, 1};
    t.name = GANG_TURF_NAME[i];
    t.kind = GANG_TURF_KIND[i];
    t.kindId = GANG_TURF_KINDID[i];
    t.owner = GANG_TURF_INIT[i];
    t.income = GANG_TURF_INCOME[i];
  }
}
// The corners are named by places that exist in the city. Their lane direction
// and the right-hand side of that lane tell the crews where to stand and fight.
void Gangs::ensure() {
  if (ready || gMap.lane.empty()) return;
  for (int i = 0; i < GANG_TURF; i++) {
    float s = 0;
    int l = gMap.nearest(turf[i].at, &s, {0, 0, 0}, false, 70);
    if (l < 0) continue;
    vec3 d{1, 0, 0};
    gMap.at(l, clampf(s, 0, gMap.lane[l].len), &d);
    d = norm(flat(d));
    if (len(d) > .1f) {
      turf[i].dir = d;
      turf[i].side = {-d.z, 0, d.x};
    }
  }
  ready = true;
}
int Gangs::alive(const Ref &r) const {
  if (r.who < NPC_N || r.who >= NPC_ALL) return 0;
  const Actor &n = police.a[r.who - NPC_N];
  return n.on && n.id == r.id && !n.out;
}
void Gangs::drop(const Ref &r) {
  if (r.who < NPC_N || r.who >= NPC_ALL) return;
  Actor &n = police.a[r.who - NPC_N];
  if (n.on && n.id == r.id) police.drop(r.who - NPC_N);
}
void Gangs::dropAll() {
  for (int i = 0; i < GANG_TURF; i++)
    for (int j = 0; j < 2; j++) {
      VehRef &r = turf[i].veh[j];
      if (r.id >= 0 && r.id < VEH_MAX && cars.v[r.id].on && cars.v[r.id].gen == r.gen && hero.veh != r.id) cars.remove(r.id);
      r = VehRef();
    }
  for (int k = 0; k < LAW_N; k++)
    if (police.a[k].on && police.a[k].gang >= 0) police.drop(k);
  escort.clear();
  war = War();
  warT = 12;
  incomeT = 30;
  escortT = 0;
  lastTurf = -1;
  lastVisitT = 0;
}
void Gangs::reset(int who, const int *owners) {
  dropAll();
  member = who >= -1 && who < GANG_N ? who : -1;
  for (int i = 0; i < GANG_TURF; i++) {
    int o = owners ? owners[i] : GANG_TURF_INIT[i];
    if (o < 0 || o >= GANG_N) o = GANG_TURF_INIT[i];
    turf[i].owner = o;
    turf[i].guardT = turf[i].streetT = 0;
    turf[i].vehT[0] = turf[i].vehT[1] = -9;
  }
  warT = 12;
  incomeT = 30;
  escortT = 0;
  lastTurf = -1;
  lastVisitT = 0;
}
int Gangs::countOwned(int g) const {
  int n = 0;
  for (const Turf &t : turf) n += t.owner == g;
  return n;
}
long Gangs::incomeOf(int g) const {
  long n = 0;
  for (const Turf &t : turf)
    if (t.owner == g) n += t.income;
  return n;
}
int Gangs::spawnSoldier(int g, int zone, vec3 p, float yaw, int group, bool follow, int weapon, float hp) {
  if (g < 0 || g >= GANG_N || gangActorCount() >= (group==1 && war.on?21:16)) return -1;
  if (weapon < 0) {
    const int q = rng.i(100);
    if (g == 0 || g == 1)
      weapon = q < 48 ? WP_BAT : q < 88 ? WP_PISTOL : WP_SMG;
    else if (g == 2)
      weapon = q < 45 ? WP_BAT : q < 82 ? WP_PISTOL : WP_SMG;
    else if (g == 3)
      weapon = q < 55 ? WP_BAT : q < 80 ? WP_FISTS : q < 95 ? WP_PISTOL : WP_SMG;
    else if (g == 4)
      weapon = q < 50 ? WP_BAT : q < 80 ? WP_FISTS : WP_PISTOL;
    else
      weapon = q < 45 ? WP_BAT : q < 75 ? WP_FISTS : WP_PISTOL;
  }
  if (hp < 0) hp = g == 2 || g == 3 ? .78f : .68f;
  Look look = gangLook(g, 0, rng);
  int who = police.thug(p, yaw, weapon, look, true, hp);
  if (who < 0) return -1;
  Actor &n = police.a[who - NPC_N];
  n.gang = g;
  n.gangRole = 0;
  n.gangZone = zone;
  n.gangGroup = group;
  n.gangFollow = follow;
  n.post = p;
  n.job = Actor::HUNT;
  n.hostile = true;
  n.beat = rng.r(-4, 0);
  n.aim = 0;
  return who;
}
int Gangs::spawnRole(int g, int role, int zone, vec3 p, float yaw) {
  if (g < 0 || g >= GANG_N || gangActorCount() >= 16) return -1;
  Look look = gangLook(g, role, rng);
  int who = police.thug(p, yaw, WP_FISTS, look, false, .55f);
  if (who < 0) return -1;
  Actor &n = police.a[who - NPC_N];
  n.gang = g;
  n.gangRole = role;
  n.gangZone = zone;
  n.gangGroup = -1;
  n.gangFollow = false;
  n.post = p;
  n.job = Actor::BEAT;
  n.hostile = false;
  return who;
}
void Gangs::join(int g) {
  if (g < 0 || g >= GANG_N || g == member) return;
  clearEscort();
  member = g;
  escortT = 0;
  if (!war.on) warT = std::min(warT, 7.f);  // a fresh crew does not wait long for its first corner
  gDash.say(GANG_NAME[g], "You ride with the " + std::string(GANG_NAME[g]) + ". Rivals know your face.", GANG_COL[g], 4.2f);
}
void Gangs::leave() {
  clearEscort();
  if (member >= 0) gDash.say("NO CREW", "You answer to nobody now.", 0xcfcac0, 3.5f);
  member = -1;
  escortT = 0;
}
void Gangs::joinEscort() {
  if (member < 0) return;
  escortT = 1.6f;
  if (hero.mode != PM_FOOT && hero.mode != PM_BOARD) return;
  escort.erase(std::remove_if(escort.begin(), escort.end(), [this](const Ref &r) { return !alive(r); }), escort.end());
  int n = (int)escort.size();
  if (n >= 2 || gangActorCount() >= 16) return;
  vec3 f = norm(flat(hero.look));
  if (len(f) < .5f) f = yawDir(hero.yaw);
  vec3 sd{-f.z, 0, f.x};
  while (n < 2) {
    vec3 p = hero.p - f * 1.8f + sd * (n == 0 ? -1.4f : 1.4f);
    int who = spawnSoldier(member, -1, p, atan2f(f.z, f.x), -2, true, n == 0 ? WP_BAT : WP_PISTOL, .75f);
    if (who < 0) break;
    const Actor &a = police.a[who - NPC_N];
    escort.push_back({who, a.id});
    n++;
  }
  escortT = 1.6f;
}
void Gangs::clearEscort() {
  for (const Ref &r : escort) drop(r);
  for (int k = 0; k < LAW_N; k++)
    if (police.a[k].on && police.a[k].gangGroup == -2) police.drop(k);
  escort.clear();
}
void Gangs::cull() {
  for (int k = 0; k < LAW_N; k++) {
    Actor &n = police.a[k];
    if (!n.on || n.gang < 0 || n.out) continue;
    const float d = len(n.p - hero.p);
    if (n.gangGroup == -2 && d > 80) police.drop(k);
    else if (n.gangGroup == -1 && d > 170) police.drop(k);
  }
  escort.erase(std::remove_if(escort.begin(), escort.end(), [this](const Ref &r) { return !alive(r); }), escort.end());
}
static bool gangParking(const Gangs::Turf &t, int slot, vec3 &out, float &yaw) {
  float s = 0;
  int l = gMap.nearest(t.at, &s, {0, 0, 0}, false, 90);
  if (l < 0 || gMap.lane[l].len < 8) return false;
  const Lane &ln = gMap.lane[l];
  const float base = clampf(s + (slot ? 4.0f : -2.0f), 3.5f, ln.len - 3.5f);
  for (float shift : {0.f, -7.f, 7.f, -14.f, 14.f}) {
    for (float off : {2.3f, -2.3f, 3.3f, 0.f}) {
      vec3 d;
      vec3 c = gMap.at(l, clampf(base + shift, 3.5f, ln.len - 3.5f), &d);
      d = norm(flat(d));
      if (len(d) < .1f) continue;
      vec3 q = c + vec3{-d.z, 0, d.x} * off;
      q.y = W.ground(q.x, q.z, c.y + 2.f).y;
      if (cars.nearest(q, 2.35f) >= 0) continue;
      out = q;
      yaw = atan2f(d.z, d.x);
      return true;
    }
  }
  return false;
}
void Gangs::updateVeh(int i) {
  Turf &t = turf[i];
  const float d = len(flat(t.at - hero.p));
  for (int j = 0; j < 2; j++) {
    const int kind = GANG_VEH[t.owner][j];
    VehRef &r = t.veh[j];
    if (r.id >= 0) {
      if (r.id >= VEH_MAX || !cars.v[r.id].on || cars.v[r.id].gen != r.gen) r = VehRef();
      else if (d > 220 && hero.veh != r.id) {
        cars.remove(r.id);
        r = VehRef();
      } else
        continue;
    }
    if (kind < 0 || d > 150 || gTime < t.vehT[j]) continue;
    t.vehT[j] = gTime + 2.5f;
    vec3 p;
    float yaw = 0;
    if (!gangParking(t, j, p, yaw)) continue;
    int id = cars.spawn(kind, p, yaw, VM_PARKED);
    if (id < 0) continue;
    Vehicle &c = cars.v[id];
    c.col = rgb(GANG_VEH_COL[t.owner][j]);
    c.driver = DR_NONE;
    c.mission = true;
    r = {id, c.gen};
  }
}
void Gangs::updateTurf(int i, bool focus, float dt) {
  Turf &t = turf[i];
  const float d = len(flat(t.at - hero.p));
  if (!focus || d > 150) return;
  bool guard = false, worker = false;
  const int need = t.kindId == 0 || t.kindId == 3 ? 1 : t.kindId == 2 ? 2 : -1;
  for (const auto &n : police.a)
    if (n.on && !n.out && n.gang == t.owner && n.gangZone == i && n.gangGroup == -1) {
      if (n.gangRole == 0) guard = true;
      else if (need >= 0 && n.gangRole == need) worker = true;
    }
  if (guard) t.guardT = 4.0f;
  else if ((t.guardT -= dt) <= 0) {
    if (war.on && war.turf == i) t.guardT = 2.0f;
    else {
      vec3 p = t.at + t.dir * rng.r(-1.6f, 1.6f);
      int who = spawnSoldier(t.owner, i, p, atan2f(-t.side.z, -t.side.x), -1, false);
      t.guardT = who >= 0 ? 6.0f : 2.5f;
    }
  }
  if (need < 0) return;
  if (worker) t.streetT = 6.0f;
  else if ((t.streetT -= dt) <= 0) {
    vec3 p = t.at + t.dir * rng.r(-.6f, .6f) - t.side * .8f;
    int who = spawnRole(t.owner, need, i, p, atan2f(-t.side.z, -t.side.x));
    t.streetT = who >= 0 ? 7.0f : 2.5f;
  }
}
void Gangs::planWar() {
  if (war.on) return;
  int best = -1;
  float bd = 1e9f;
  for (int i = 0; i < GANG_TURF; i++) {
    float d = len(flat(turf[i].at - hero.p));
    if (d < bd) bd = d, best = i;
  }
  if (best < 0) {
    warT = 8;
    return;
  }
  const int owner = turf[best].owner;
  int atk;
  if (member < 0 || owner == member) {
    atk = rng.i(GANG_N - 1);
    if (atk >= owner) atk++;
  } else
    atk = member;
  if (atk < 0 || atk >= GANG_N || atk == owner) {
    warT = 8;
    return;
  }
  // Make room for a full crew by sending the farthest loiterers home.
  for (int tries = 0; tries < 12 && gangActorCount() > 10; tries++) {
    int far = -1;
    float fd = -1;
    for (int k = 0; k < LAW_N; k++) {
      const Actor &n = police.a[k];
      if (!n.on || n.gang < 0 || n.gangGroup != -1) continue;
      float d = len(n.p - hero.p);
      if (d > fd) fd = d, far = k;
    }
    if (far < 0) break;
    police.drop(far);
  }
  startWar(atk, owner, best);
  if (!war.on) warT = 8;
}
void Gangs::startWar(int atk, int def, int ti, const Roster *roster) {
  if (war.on || atk < 0 || def < 0 || atk == def || ti < 0 || ti >= GANG_TURF) return;
  Turf &t = turf[ti];
  War w;
  w.turf = ti;
  w.atk = atk;
  w.def = def;
  const float spread[3] = {-1.2f, 0, 1.2f};
  const float ayaw = atan2f(-t.dir.z, -t.dir.x), dyaw = atan2f(t.dir.z, t.dir.x);
  if (roster) {
    // At inspection points, restore only the original survivors. Squad references
    // are recreated here and passengers in transit are re-dispatched separately.
    for (int j = 0; j < 8; ++j) for (int s = 0; s < 2; ++s) {
      const int i = s*8+j;
      if (roster->hp[i] <= 0) continue;
      const vec3 p = t.at + t.dir * ((s ? -1.f : 1.f)*(4.8f + 1.15f*(j/3))) + t.side*spread[j%3];
      const int who = spawnSoldier(s ? def : atk, ti, p, s ? dyaw : ayaw, 1, false,
                                   roster->arm[i], roster->hp[i]);
      if (who >= 0) w.side[s][w.n[s]++] = {who, police.a[who-NPC_N].id};
    }
  } else
  for (int j = 0; j < 3; j++) {
    vec3 pa = t.at + t.dir * 4.8f + t.side * spread[j];
    vec3 pd = t.at - t.dir * 4.8f + t.side * spread[j];
    int wp = j == 0 ? WP_PISTOL : WP_BAT;
    int wa = spawnSoldier(atk, ti, pa, ayaw, 1, false, wp, .75f);
    if (wa >= 0) w.side[0][w.n[0]++] = {wa, police.a[wa - NPC_N].id};
    int wd = spawnSoldier(def, ti, pd, dyaw, 1, false, wp, .75f);
    if (wd >= 0) w.side[1][w.n[1]++] = {wd, police.a[wd - NPC_N].id};
  }
  if (!roster && (w.n[0] < 2 || w.n[1] < 2)) {
    for (int s = 0; s < 2; s++)
      for (int j = 0; j < w.n[s]; j++) drop(w.side[s][j]);
    return;
  }
  w.on = true;
  w.limit = 60;
  war = w;
  // Both sides call for wheels: a full signature car rolls up and unloads into the fight.
  auto sendBackup = [&](int side, int gang) {
    const int count = roster ? roster->backup[side] : 4;
    if (!count) return;
    const int kind=reinforcementCar[gang];
    vec3 origin,goal;float yaw;
    if(responseLane(t.at,side,origin,yaw,goal)){
      police.gangBackup(kind,origin,yaw,gang,count,ti,side,GANG_VEH_COL[gang][0],goal);
      return;
    }
    std::vector<int> ln;
    gMap.around(t.at, 85, ln);
    int pick = -1;
    for (int tries = 0; tries < 14 && !ln.empty(); tries++) {
      const int l = ln[(size_t)rng.i((int)ln.size())];
      if (gMap.lane[l].len < 7) continue;
      const vec3 mid = gMap.at(l, gMap.lane[l].len * .5f);
      const float dd = len(flat(mid - t.at));
      if (dd > 26 && dd < 95) {
        pick = l;
        break;
      }
    }
    if (pick < 0 && !ln.empty()) pick = ln[(size_t)rng.i((int)ln.size())];
    if (pick < 0) return;
    vec3 dir;
    const vec3 p = gMap.at(pick, gMap.lane[pick].len * .5f, &dir);
    if (len(dir) < .1f) return;
    const vec3 y = norm(flat(dir));
    police.gangBackup(kind, p, atan2f(y.z, y.x), gang, count, ti, side, GANG_VEH_COL[gang][0], t.at);
  };
  sendBackup(0, atk);
  sendBackup(1, def);
  if (war.side[0][0].who >= 0) police.say(police.a[war.side[0][0].who - NPC_N], "This corner's ours now.", 2.2f);
  if (war.side[1][0].who >= 0) police.say(police.a[war.side[1][0].who - NPC_N], "Not on my block.", 2.2f);
  const unsigned col = member == atk || member == def ? GANG_COL[member] : 0xff5a4a;
  gDash.say("TURF WAR", std::string(GANG_NAME[atk]) + " vs " + GANG_NAME[def] + " - " + t.name, col, 4.0f);
}
void Gangs::finishWar(bool attackers) {
  if (!war.on) return;
  const int ti = war.turf, old = turf[ti].owner;
  const int winner = attackers ? war.atk : war.def;
  Turf &t = turf[ti];
  if (attackers) {
    t.owner = winner;
    for (VehRef &r : t.veh) {
      if (r.id >= 0 && r.id < VEH_MAX && cars.v[r.id].on && cars.v[r.id].gen == r.gen && hero.veh != r.id) cars.remove(r.id);
      r = VehRef();
    }
  }
  for (int s = 0; s < 2; s++)
    for (int j = 0; j < war.n[s]; j++) {
      Ref &r = war.side[s][j];
      if (!alive(r)) continue;
      Actor &n = police.a[r.who - NPC_N];
      if ((s == 0) == attackers) {  // the winning crew stays and takes the corner
        n.gangGroup = -1;
        n.gangZone = ti;
        n.gangFollow = false;
        n.post = t.at;
        n.job = Actor::HUNT;
        n.aim = 0;
        n.crouch = 0;
        n.swing = -1;
      } else
        drop(r);
    }
  if (old == member && member >= 0) {
    std::string msg = winner == member ? " is yours." : " - " + std::string(GANG_NAME[winner]) + " took it.";
    gDash.say(winner == member ? "TURF HELD" : "TURF LOST", std::string(t.name) + msg, GANG_COL[winner], 4.0f);
  } else if (winner == member && member >= 0)
    gDash.say("TURF TAKEN", std::string(t.name) + " is yours.", GANG_COL[winner], 4.0f);
  else if (len(t.at - hero.p) < 520)
    gDash.say("TURF WAR OVER", std::string(GANG_NAME[winner]) + " holds " + t.name, GANG_COL[winner], 3.5f);
  war = War();
  warT = 28 + rng.r(0, 15);
}
void Gangs::step(float dt) {
  ensure();
  if (!ready) return;
  rideAlong();
  patrols(dt);
  if (war.on) {
    war.t += dt;
    int a0 = 0, a1 = 0;
    for (int j = 0; j < war.n[0]; j++) a0 += alive(war.side[0][j]);
    for (int j = 0; j < war.n[1]; j++) a1 += alive(war.side[1][j]);
    // A side has not lost its last member while a live unit is still on the way.
    if(war.t<16)for(auto &u:police.u)
      if(u.on&&u.task==Squad::DEPLOY&&u.zone==war.turf&&u.crew>0&&u.car>=0 &&
          cars.v[u.car].on&&cars.v[u.car].gen==u.gen&&!cars.v[u.car].wrecked){
        if(u.side==0)++a0;else if(u.side==1)++a1;
      }
    if (war.t > 2.0f && a0 == 0 && a1 == 0) finishWar(false);
    else if (war.t > 2.0f && a1 == 0) finishWar(true);
    else if (war.t > 2.0f && a0 == 0) finishWar(false);
    else if (war.t > war.limit) finishWar(a0 > a1);
  }
  if (!war.on) {
    warT -= dt;
    if (warT <= 0) planWar();
  }
  if (member >= 0) {
    if ((incomeT -= dt) <= 0) {
      incomeT = 45;
      long pay = incomeOf(member);
      if (pay > 0) {
        pay = std::min(pay, std::max(0L, CASH_LIMIT - hero.cash));
        if (pay > 0) {
          hero.cash += pay;
          gDash.say("TURF PAY", "$" + commas(pay) + " from your corners", GANG_COL[member], 3.0f);
        }
      }
    }
    if ((escortT -= dt) <= 0) joinEscort();
  } else if (!escort.empty())
    clearEscort();
  int f0 = -1, f1 = -1;
  float d0 = 1e9f, d1 = 1e9f;
  for (int i = 0; i < GANG_TURF; i++) {
    float d = len(flat(turf[i].at - hero.p));
    if (d < d0) d1 = d0, f1 = f0, d0 = d, f0 = i;
    else if (d < d1) d1 = d, f1 = i;
  }
  for (int i = 0; i < GANG_TURF; i++) {
    updateVeh(i);
    updateTurf(i, i == f0 || i == f1, dt);
  }
  cull();
  reportFights(dt);
  for (int i = 0; i < GANG_TURF; i++) {
    const Turf &t = turf[i];
    const bool hot = war.on && war.turf == i;
    snprintf(turf[i].label, sizeof turf[i].label, "%s - %s", GANG_NAME[t.owner], t.name);
    gDash.blip(t.at, GANG_COL[t.owner], hot ? BI_ENEMY : t.owner == member ? BI_FRIEND : BI_DOT, hot, t.label);
    const vec3 k = rgb(GANG_COL[t.owner]);
    R.fr.turf[i] = {t.at.x, t.at.z, 38.f, 1.f};  // the block reads as this crew's colour in the world
    R.fr.turfC[i] = {powf(k.x, 2.2f), powf(k.y, 2.2f), powf(k.z, 2.2f), 1.f};
  }
}
// The two on your shoulder get in the back when you take a car, and get out
// with you when you stop. On a bike they keep their feet.
void Gangs::rideAlong() {
  if (hero.riding() && hero.veh >= 0 && hero.veh < VEH_MAX) {
    Vehicle &c = cars.v[hero.veh];
    if (c.on && c.driver == DR_PLAYER && c.s().cls == VC_CAR) {
      lastRide = hero.veh;
      lastRideGen = c.gen;
      if (member >= 0) {
        if (c.crew != 2) {
          clearEscort();
          c.crew = 2;
          gDash.talk(GANG_NAME[member], "Two in the back. Roll.", 1.7f);
        }
      } else if (c.crew)
        c.crew = 0;
      return;
    }
  }
  if (lastRide >= 0) {
    if (lastRide < VEH_MAX) {
      Vehicle &c = cars.v[lastRide];
      if (c.on && c.gen == lastRideGen) c.crew = 0;
    }
    lastRide = -1;
    if (member >= 0 && (hero.mode == PM_FOOT || hero.mode == PM_BOARD)) {
      escort.clear();
      joinEscort();
    }
  }
}
// A signature ride goes out on its rounds now and then: a full car of the crew
// whose corner is nearest, cruising the block in their own paint.
void Gangs::patrols(float dt) {
  if (patrolId >= 0) {
    if (patrolId >= VEH_MAX || !cars.v[patrolId].on || cars.v[patrolId].gen != patrolGen || cars.v[patrolId].driver != DR_GANG) {
      patrolId = -1;
      patrolT = 5;
    } else
      return;
  }
  if ((patrolT -= dt) > 0) return;
  patrolT = 3;
  if (war.on || !ready) return;
  int ti = -1;
  float bd = 1e9f;
  for (int i = 0; i < GANG_TURF; i++) {
    const int g = turf[i].owner;
    if (g < 0 || g >= GANG_N || VEH[GANG_VEH[g][0]].cls != VC_CAR) continue;
    const float d = len(flat(turf[i].at - hero.p));
    if (d < bd) bd = d, ti = i;
  }
  if (ti < 0 || bd > 200.f) {
    patrolT = 6;
    return;
  }
  const int g = turf[ti].owner;
  vec3 p;
  float yaw = 0;
  if (!gangParking(turf[ti], 0, p, yaw)) {
    patrolT = 2;
    return;
  }
  int car = police.gangCruise(GANG_VEH[g][0], p, yaw, g, 4, GANG_VEH_COL[g][0]);
  if (car >= 0) {
    patrolId = car;
    patrolGen = cars.v[car].gen;
    patrolT = 16;
  }
}
// A brawl or a gunfight on a corner is a call the city cannot ignore: witnesses
// ring it in, patrols come to break it up, and if the player is in the middle
// of it the stars climb and the whole block turns into a circus.

void Gangs::reportFights(float dt) {
  crimeT -= dt;
  if (crimeT > 0) return;
  vec3 fp;
  float bd = 1e9f;
  int fighters = 0;
  for (const Actor &q : police.a) {
    if (!q.on || q.out || q.gang < 0 || q.gangRole != 0 || q.fightT <= 0) continue;
    const float d = len(flat(q.p - hero.p));
    if (d < bd) bd = d, fp = q.p;
    fighters++;
  }
  if (!fighters || hero.dead || hero.busted) return;
  crimeT = 1.8f;
  // Seeing a fight never identifies an unaffiliated passer-by as its perpetrator.
  // Player crimes remain the responsibility of Police::hear and Police::crime.
  bool involved=war.on && member>=0 && (member==war.atk||member==war.def);
  if(involved && bd<95.f && (bd<34.f||player.aiming||police.fought>0||hero.heat>0))
    police.crime(.55f,2,fp,true);
  else if(bd<155 && hero.heat<=0 && police.answerT<=0)
    police.answer({fp,gTime,DR_GANG});
  else if(bd>=155 && life.calls.size()<6)
    life.calls.push_back({fp,gTime,DR_GANG});

}
// ---- pose the board and the body from the simulation state ----
// Extra state that only the picture depends on; the physics never reads it.
static struct Rig {
  float vel[P_N] = {};
  vec3 plant, bodyV;
  bool down = false, cycled = false;
  float lastPush = -1, indy = 0, method = 0, twirl = 0;
} rig;
void Skater::animate() {
  const float s = len(vel), sg = (float)stance;
  const bool reg = stance > 0, air = st == SK_AIR;
  const int fr = reg ? P_LX : P_RX, bk = reg ? P_RX : P_LX, fa = reg ? P_ALX : P_ARX, ba = reg ? P_ARX : P_ALX;  // front and back foot and arm in the pose
  const vec3 u = up, F = norm(projPlane(yawDir(boardYaw()), u));
  if (fade < DT * 3.5f) rig = Rig();  // fresh start after a respawn

  // ---- board
  float pit = 0, roll = 0;
  if (air && popped) pit = (flip ? .92f : 1.30f) * pitchV * smooth(-.012f, .05f, airT) - .13f * smooth(.22f, .42f, airT) * smooth(.10f, .30f, tl);
  if (manual) pit = .27f + mBal * .10f;
  if (st == SK_GRIND) pit = gType == 1 ? .26f : gType == 2 ? -.26f : gType == 5 ? .10f : 0;
  pit *= sg;
  roll = st == SK_GROUND ? steer * .13f * sat(s / 3) * sg : st == SK_GRIND ? bal * .20f : 0;
  qv = qlerp(qv, qmul(qmul(qbasis(F, u), qaxis({0, 0, 1}, pit)), qaxis({1, 0, 0}, roll)), 1 - expf(-30 * DT));
  vec3 base = pos + vec3{0, visY, 0};
  if (manual) base += u * sinf(fabsf(pit)) * .215f;
  if (st == SK_GRIND) {
    base -= u * (gType == 0 ? .045f : gType <= 2 ? .045f - sinf(.26f) * .215f : DECK_Y - .020f);
    if (gType == 5) base -= F * (sg * .27f);
  }
  if (air && popped && airT < .3f) {  // the tail snaps off the ground instead of sinking into it
    float low = 0;
    for (float x : {-1.f, 1.f})
      for (vec3 q : {vec3{x * .39f, DECK_Y + .035f, 0}, vec3{x * .215f, 0, 0}}) low = std::min(low, dot(qrot(qv, q), u));
    base += u * std::max(0.f, -low - std::max(0.f, pos.y - W.ground(pos.x, pos.z, pos.y + .22f).y));
  }
  auto ramp = [&](float &x, bool on) {
    x = clampf(x + (on && tl > .19f ? DT : -DT) / .20f, 0, 1);
    return smooth(0, 1, x);
  };
  const float gi = ramp(rig.indy, air && grab == 1), gm = ramp(rig.method, air && grab == 2);
  quat dq = qv;
  vec3 side = qrot(qv, {0, 0, 1});
  if (gi + gm > .001f) {
    dq = qmul(qmul(qv, qaxis({0, 1, 0}, sg * (.30f * gm - .12f * gi))), qmul(qaxis({0, 0, 1}, sg * .16f * gi), qaxis({1, 0, 0}, 1.10f * gm - .24f * gi)));
    base += side * (-.20f * gm) + u * (.10f * gm);
  }
  bpos = base;
  bq = dq;
  float fp = 0, fe = 0;
  if (flip) {  // the board turns under the feet, then waits for them
    fp = sat(flipT / flipDur);
    float a = sat(fp / .86f);
    fe = lerpM(a, smooth(0, 1, a), .5f) * flipN;
    rig.twirl = fe = std::max(fe, rig.twirl);
    quat f =
        qmul(qaxis({0, 1, 0}, -TAU * flip->shove * fe * sg), qmul(qaxis({0, 0, 1}, TAU * flip->pitch * fe * sg), qaxis({1, 0, 0}, -TAU * flip->roll * fe)));
    vec3 ctr{0, DECK_Y, 0}, off{0, -.07f * sinf(PI * a), 0};
    if (flip->pitch != 0) {
      ctr = {-.20f * sg, DECK_Y + .02f, 0};
      off = {0, .03f * sinf(PI * a), .17f * smooth(0, .22f, a) * smooth(1, .78f, a)};
    }
    bq = qmul(qv, f);
    bpos = base + qrot(qv, ctr + off) - qrot(bq, ctr);
  } else
    rig.twirl = 0;
  if (boardRev) bq = qmul(bq, qaxis({0, 1, 0}, PI));

  // ---- body targets
  Pose t = restPose();
  float k = 13;
  auto set = [&](int foot, float x, float y, float z, float yaw, float pitch = 0, float rl = 0) {
    t[foot] = x * sg;
    t[foot + 1] = y;
    t[foot + 2] = z;
    t[foot + 3] = yaw * sg;
    t[foot + 4] = pitch;
    t[foot + 5] = rl * sg;
  };
  auto arm = [&](int a, float fwd, float upw, float out) {
    t[a] = fwd * sg;
    t[a + 1] = upw;
    t[a + 2] = out;
  };
  set(fr, .20f, 0, 0, .50f);
  set(bk, -.25f, 0, 0, .06f);
  t[P_TWIST] = .55f * sg;
  t[P_HIPTW] = .12f * sg;
  if (st == SK_GROUND) {
    float v = sat(s / 8), ln = sat(s / 5), c = fabsf(steer) * ln, toe = steer * sg;
    t[P_CROUCH] = .15f + .08f * v + .15f * c + .16f * (1 - n.y);
    t[P_BEND] = .20f + .12f * v + .08f * c + (toe > 0 ? .10f : -.06f) * c;
    t[P_TWIST] += steer * .30f;
    t[P_SHZ] = toe * ln * .035f;
    arm(fa, .17f + .10f * c, -.43f + .24f * c, .12f);
    arm(ba, -.15f - .10f * c, -.44f + .24f * c, .09f);
    if (s < .3f && !charging) {
      float b = sinf(tick * .016f);
      t[P_CROUCH] = .075f + .008f * b;
      t[P_BEND] = .13f;
      t[P_TWIST] = .42f * sg;
      arm(fa, .07f, -.505f + .004f * b, .09f);
      arm(ba, -.06f, -.505f + .004f * b, .08f);
    }
    if (crouch > .02f) {
      float w = smooth(0, .35f, crouch);
      set(fr, lerpM(.20f, .09f, w), 0, -.01f, .40f);
      set(bk, lerpM(-.25f, -.315f, w), 0, .0f, .02f, -.10f * w);
      t[P_CROUCH] = std::max(t[P_CROUCH], .24f + .50f * crouch);
      t[P_BEND] = .24f + .56f * crouch;
      t[P_TWIST] = lerpM(.55f, .32f, w) * sg;
      arm(fa, .20f, lerpM(-.43f, -.40f, w), .16f);
      arm(ba, -.26f, lerpM(-.44f, -.34f, w), -.02f);
    }
    if (landT < .45f) {
      float a = landAmt * powf(1 - landT / .45f, 1.4f);
      t[P_CROUCH] = std::max(t[P_CROUCH], .22f + .56f * a);
      t[P_BEND] += .42f * a;
      t[fa] += .16f * a * sg;
      t[ba] -= .16f * a * sg;
      t[fa + 1] += .32f * a;
      t[ba + 1] += .30f * a;
      k = 24;
    }
    if (towA > .01f) {
      float w = towA;
      t[P_CROUCH] = lerpM(t[P_CROUCH], .46f, w);
      t[P_BEND] = lerpM(t[P_BEND], .34f, w);
      t[P_TWIST] = lerpM(t[P_TWIST], .95f * sg, w);
      t[P_SHX] = -.10f * w * sg;
      arm(ba, -.34f, lerpM(-.40f, -.16f, w), .16f);
    }
    if (manual) {
      set(fr, .18f, 0, 0, .42f);
      set(bk, -.315f, 0, 0, .05f);
      t[P_CROUCH] = .30f;
      t[P_BEND] = .30f;
      t[P_SHX] = -.12f * sg;
      arm(fa, .43f, -.10f + mBal * .22f, .10f);
      arm(ba, -.40f, -.10f - mBal * .22f, .06f);
    }
  }
  if (air) {
    float tuck = popped || vert ? smooth(.03f, .20f, airT) * smooth(.03f, .22f, tl) : .30f * smooth(0, .15f, airT), big = sat((airT + tl - .75f) / .5f);
    t[P_CROUCH] = lerpM(.17f, .66f - .06f * big, tuck);
    t[P_BEND] = .20f + .42f * tuck;
    t[P_TWIST] = .42f * sg + clampf(spinV * .09f, -.6f, .6f);
    float in = .10f * sat(fabsf(spinV) / 6);
    arm(fa, .31f - in, lerpM(-.30f, -.19f, tuck), .20f);
    arm(ba, -.36f + in, lerpM(-.26f, .02f, tuck), .0f);
    k = 19;
    set(fr, .215f, 0, 0, .46f);
    set(bk, -.265f, 0, 0, .05f);
    if (popped && airT < .26f && !flip) {  // pop, drag the side of the front shoe up the grip, level out
      float d = smooth(.02f, .17f, airT);
      set(fr, lerpM(.09f, .255f, d), .012f * sinf(PI * d), 0, .34f, -.10f, .62f * sinf(PI * sat(d * .9f + .1f)));
      set(bk, -.315f, 0, 0, .03f, -.50f * smooth(.13f, .03f, airT));
      if (airT < .06f) {
        t[P_CROUCH] = .06f;
        t[P_BEND] = .22f;
        arm(fa, .30f, -.10f, .20f);
        arm(ba, -.32f, -.02f, .10f);
        k = 30;
      } else
        k = 22;
    }
    if (flip) {
      float l = powf(std::max(0.f, sinf(PI * sat(fp / .93f))), .65f), kick = smooth(.02f, .20f, fp) * smooth(.62f, .34f, fp);
      t[P_CROUCH] = .60f;
      t[P_BEND] = .52f;
      float fy = .20f * l, by = .165f * l, fx = .215f, fz = 0, bx = -.265f, bz = 0, fpt = -.12f * l, bpt = -.16f * l, frl = 0;
      if (flip->roll > 0) {
        fz = -.17f * kick;
        fx += .13f * kick;
        fpt -= .45f * kick;
        frl = .35f * kick;
      }
      if (flip->roll < 0) {
        fz = .20f * kick;
        fx += .12f * kick;
        fpt += .38f * kick;
      }
      if (flip->shove > 0) {
        bz = -.17f * kick;
        by += .03f * kick;
        bpt -= .3f * kick;
      }
      if (flip->shove < 0) {
        bz = .12f * kick;
        fx += .05f * kick;
        fy += .05f * l;
      }
      if (flip->pitch != 0) {
        by = .055f * l;
        fy = .30f * l;
        fx = .30f;
        bpt = -.35f * l;
        t[P_CROUCH] = .52f;
      }
      set(fr, fx, fy, fz, .40f, fpt, frl);
      set(bk, bx, by, bz, .05f, bpt);
      float sway = sinf(PI * fp);
      arm(fa, .30f + .06f * sway, -.20f + .05f * sway, .20f);
      arm(ba, -.33f - .05f * sway, -.02f + .10f * sway, -.03f);
      k = 30;
    } else if (catchT < .16f) {
      t[P_CROUCH] = std::min(t[P_CROUCH], .50f);
      k = 30;
    }
    if (gi > .01f) {
      t[P_CROUCH] = lerpM(t[P_CROUCH], .88f, gi);
      t[P_BEND] = lerpM(t[P_BEND], .95f, gi);
      t[P_TWIST] = lerpM(t[P_TWIST], .12f * sg, gi);
      arm(fa, .44f, .22f, .02f);
      k = 18;
    }
    if (gm > .01f) {
      t[P_CROUCH] = lerpM(t[P_CROUCH], .70f, gm);
      t[P_BEND] = lerpM(t[P_BEND], -.10f, gm);
      t[P_SHZ] = .30f * gm;
      t[P_TWIST] = lerpM(t[P_TWIST], .30f * sg, gm);
      arm(ba, -.36f, .32f, .12f);
      k = 18;
    }
    if (tl < .15f && airT > .15f) {
      t[P_CROUCH] = .20f;
      t[P_BEND] = .26f;
      k = 22;
    }
  }
  if (st == SK_GRIND) {
    float w = bal * .34f;
    t[P_CROUCH] = .40f + .26f * crouch;
    t[P_BEND] = .36f + .20f * crouch;
    arm(fa, .40f, -.18f - w * sg, .14f);
    arm(ba, -.42f, -.10f + w * sg, .02f);
    if (gType == 1) {
      t[P_SHX] = -.13f * sg;
      set(bk, -.30f, 0, 0, .05f);
    }
    if (gType == 2) {
      t[P_SHX] = .13f * sg;
      set(fr, .27f, 0, 0, .45f);
    }
    if (gType >= 3) {
      bool ahead = dot(side, vel) > 0;
      t[P_TWIST] = (ahead ? .10f : .85f) * sg;
      t[P_HIPTW] = (ahead ? 0 : .3f) * sg;
      t[P_CROUCH] = .46f + .2f * crouch;
      t[P_BEND] = ahead ? .22f : .40f;
      if (gType == 5) {
        t[P_SHX] = .20f * sg;
        set(fr, .29f, 0, 0, .35f);
        set(bk, -.16f, 0, 0, .05f);
      }
    }
    if (landT < .3f) t[P_CROUCH] = std::max(t[P_CROUCH], .64f * (1 - landT));
  }

  // ---- the pushing or braking foot leaves the board; while it is planted it is pinned to the ground, not to the skater
  bool braking = st == SK_GROUND && brakeT > 0 && s > .2f, pushing = st == SK_GROUND && pushT >= 0;
  auto local = [&](vec3 w) { return qrot(qconj(qv), w - base) - vec3{0, DECK_Y, 0}; };
  float pin = 0;
  vec3 pinP;
  if (pushing) {
    if (rig.lastPush < 0) {
      rig.cycled = false;
      rig.down = false;
    }
    if (pushT < rig.lastPush) {
      rig.cycled = true;
      rig.down = false;
    }
    const float c0 = rig.cycled ? .18f : .25f, c1 = c0 + std::min(.28f, .76f / std::max(s, .5f)), a = pushT;
    float fwd;  // fwd: how far the pushing leg is in front, -1..1
    if (a < c0) {
      float q = smooth(rig.cycled ? 0 : .10f, c0, a);
      fwd = lerpM(rig.cycled ? 0.f : -.6f, 1, q);
      set(bk, lerpM(-.12f, .36f, q), lerpM(-.01f, -DECK_Y, powf(q, 2.5f)), .20f, 1.36f, .16f * q);
      k = 26;
    } else if (a < c1) {
      float q = (a - c0) / (c1 - c0);
      fwd = 1 - 2 * q;
      if (!rig.down) {
        rig.down = true;
        rig.plant = base + qrot(qv, {pose[bk], 0, pose[bk + 2]});
        rig.plant.y = W.ground(rig.plant.x, rig.plant.z, pos.y + .25f).y;
      }
      pin = 1;
      pinP = local(rig.plant);
      set(bk, .3f, 0, .2f, 1.36f, lerpM(.10f, 0, sat(q * 4)) - .75f * powf(sat((q - .35f) / .65f), 1.5f));
      k = 26;
    } else {
      if (rig.down) {
        rig.down = false;
        rig.vel[bk] *= .3f;
      }
      float q = smooth(c1, c1 + .14f, a), b = smooth(.56f, .78f, a);
      fwd = lerpM(-1, 0, b);
      set(bk, lerpM(lerpM(-.42f, -.52f, q), -.12f, b), lerpM(lerpM(-DECK_Y, .05f, q), .0f, b), .20f, 1.30f, lerpM(-1.05f, -.25f, b));
      k = 20;
    }
    float dn = smooth(c0 - .08f, c0, a) * smooth(c1 + .12f, c1, a);
    set(fr, .17f, 0, -.01f, 1.12f);
    t[P_CROUCH] = .20f + .10f * dn;
    t[P_BEND] = .44f + .08f * dn;
    t[P_TWIST] = (1.20f + .18f * fwd) * sg;
    t[P_HIPTW] = (1.15f - .14f * fwd) * sg;
    t[P_SHX] = .20f * sg;
    t[P_SHZ] = .065f;
    arm(fa, .10f + .30f * fwd, -.42f + .05f * fabsf(fwd), -.15f);
    arm(ba, .10f - .30f * fwd, -.42f + .05f * fabsf(fwd), .17f);
    rig.lastPush = a;
  } else {
    rig.lastPush = -1;
    rig.down = false;
  }
  if (braking) {
    set(bk, -.10f, -DECK_Y, .215f, 1.25f, .14f);
    set(fr, .17f, 0, -.01f, .95f);
    t[P_CROUCH] = .34f;
    t[P_SHX] = .06f * sg;
    t[P_SHZ] = .07f;
    t[P_BEND] = .24f;
    t[P_TWIST] = 1.0f * sg;
    t[P_HIPTW] = .95f * sg;
    arm(fa, .24f, -.30f, .02f);
    arm(ba, -.22f, -.24f, .26f);
    k = 15;
  }

  // critically damped springs: every joint eases in as well as out
  for (int i = 0; i < P_GRAB; i++) {
    float w = k * (i >= P_ALX ? (pushing ? .80f : 1.25f) : i >= P_LX && (pushing || flip) ? 2.3f : 1.9f);
    if (pin > 0 && (i == bk || i == bk + 1 || i == bk + 2)) {
      float to = i == bk ? pinP.x : i == bk + 1 ? damp(pose[i], pinP.y, 45, DT) : pinP.z;
      rig.vel[i] = (to - pose[i]) / DT;
      pose[i] = to;
      continue;
    }
    rig.vel[i] = (rig.vel[i] + w * w * (t[i] - pose[i]) * DT) / (1 + 2 * w * DT);
    pose[i] += rig.vel[i] * DT;
  }
  pose[P_GRAB] = (gi > gm ? gi : gm > 0 ? -gm : -smooth(.3f, 1, towA)) * sg;
  if (tow < 0) towA = damp(towA, 0, 12, DT);
  for (int q : {(int)P_LX, (int)P_RX}) {
    float z = fabsf(pose[q + 2]), in = smooth(.18f, .12f, z) * smooth(.52f, .44f, fabsf(pose[q]));
    pose[q + 1] = std::max(pose[q + 1], lerpM(-DECK_Y, 0, in));
    if (st != SK_GROUND) pose[q + 1] = std::max(pose[q + 1], 0.f);
  }  // a foot steps over the edge of the deck, never through it

  // ---- balance axis: square to the ground along the roll, upright and leaning into the turn across it
  vec3 rt = norm(cross(yawDir(yaw), vec3{0, 1, 0})), fw = fwd(), want;
  if (st == SK_GROUND) {
    vec3 v{0, 1, 0};
    want = norm(v - fw * (dot(v, fw) * .94f * sat(s / 3)) + rt * (steer * .40f * sat(s / 6)));
  } else
    want = st == SK_GRIND ? norm(up + rt * bal * .50f) : vert ? up : norm(up + vec3{0, .8f, 0});
  rig.bodyV = (rig.bodyV + (want - body) * (22.f * 22 * DT)) / (1 + 44 * DT);
  body = norm(body + rig.bodyV * DT);
  vec3 gp = bpos + qrot(dq, {(gi > gm ? -.03f : .05f) * sg, DECK_Y, gi > gm ? .103f : -.103f});
  if (gi + gm < .01f && towA > .01f) gp = towP;
  sk = skaterSkel(pose, base, dq, body, look, gp);
}
// ---- the harbour in motion ---------------------------------------------------
// River traffic, buoys, gulls and the lights of the crossing. Everything here is a function of gTime and gEnv alone, so a replay shows it as it was.
struct Harbor {
  enum { RING, FERRY, TUG, BARGE, SAIL_A, SAIL_B, BUOY_R, BUOY_G, N };
  GpuMesh mesh[N];
  bool built = false;
  struct Run {
    int mesh;
    float x, z0, v, L, B;
  };  // v: metres a second along +z
  void build() {
    built = true;
    for (int i = 0; i < N; i++) {
      Kit k;
      MB m = k.mb();
      if (i == RING) k.tourBoat({0, 0, 0}, 0, 44, 9.5f, 2, 0xf4f4f0, 0x2a7a4a, 16, true);
      if (i == FERRY) k.tourBoat({0, 0, 0}, 0, 32, 9, 2, 0x1f3f8a, 0xf2c21a, 19, true);
      if (i == SAIL_A) k.sailBoat({0, 0, 0}, 0, 11, 3, true);
      if (i == SAIL_B) k.sailBoat({0, 0, 0}, 0, 9, 8, true);
      if (i == TUG) {
        Kit::hull(m, 22, 7.4f, .2f, 1.6f, S(0x7a1f1c, M_METAL, .6f), 0x15161a, 12, .55f, .7f, .85f);
        m.st = S(0x6a4a3a, M_PLAIN, .8f);
        Kit::deckTop(m, 22, 7.4f, -.2f, .55f, .85f, 0, 10);
        m.st = S(0xe8dcc0, M_PLAIN, .5f);
        m.bbox({6, -.2f, -2.2f}, {14, 2.4f, 2.2f}, 4);
        m.bbox({9, 2.4f, -1.8f}, {13.4f, 5.6f, 1.8f}, 4);
        m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
        m.bbox({8.96f, 4.0f, -1.84f}, {13.44f, 5.0f, 1.84f}, 12);
        m.st = S(0x15161a, M_METAL, .6f);
        m.cyl({6.8f, 2.4f, 0}, {6.6f, 6.0f, 0}, .7f, .6f, 14);
        m.st = S(0xf2b01a, M_PLAIN, .5f);
        m.cyl({6.72f, 4.2f, 0}, {6.68f, 4.9f, 0}, .7f, .69f, 14, false);
        m.st = S(0xb8bcbc, M_METAL, .4f);
        m.cyl({11, 5.6f, 0}, {11, 9.4f, 0}, .08f, .04f, 8);
        m.st = S(0x161718, M_RUBBER, .9f);
        for (float z = -2.8f; z < 3; z += 1.4f) m.cyl({21.4f - fabsf(z) * .9f, -.6f, z}, {21.8f - fabsf(z) * .9f, -.6f, z}, .55f, .55f, 12);
      }
      if (i == BARGE) {
        m.st = S(0x5a4038, M_METAL, .85f);
        m.bbox({0, -3, -6}, {52, -.2f, 6});
        m.st = S(0x7a6a4a, M_ROOF, .95f);
        for (float x : {9.f, 21.f, 33.f, 44.f}) m.cyl({x, -.2f, 0}, {x, 3.6f, 0}, 5.6f, .5f, 20);
        m.st = S(0x6a4a40, M_METAL, .85f);
        for (float z : {-5.8f, 5.8f}) m.bbox({0, -.2f, z - .15f}, {52, .7f, z + .15f});
      }
      if (i == BUOY_R || i == BUOY_G) {
        Finish c = S(i == BUOY_R ? 0xb8241c : 0x1f7a44, M_METAL, .5f);
        m.st = c;
        m.cyl({0, -.5f, 0}, {0, .55f, 0}, 1.1f, 1.1f, 18);
        for (int q = 0; q < 4; q++) {
          vec3 d = yawDir(q * PI / 2 + .4f);
          m.cyl(d * .8f + vec3{0, .5f, 0}, d * .22f + vec3{0, 3.1f, 0}, .05f, .05f, 6, false);
          m.quad(d * .5f + vec3{0, 1.7f, 0}, d * .5f + vec3{0, 1.7f, 0}, d * .28f + vec3{0, 2.7f, 0}, d * .28f + vec3{0, 2.7f, 0});
        }
        if (i == BUOY_R)
          m.cyl({0, 1.7f, 0}, {0, 2.7f, 0}, .42f, .06f, 12);
        else
          m.cyl({0, 1.7f, 0}, {0, 2.6f, 0}, .36f, .36f, 12);
        m.cyl({0, 3.0f, 0}, {0, 3.15f, 0}, .3f, .3f, 12);
        m.st = S(0xe8e4d8, M_PLAIN, .4f);
        m.cyl({0, 3.15f, 0}, {0, 3.45f, 0}, .12f, .12f, 10);
      }
      k.edges();
      mesh[i].upload(k.mesh);
    }
  }
  // A lamp seen from anywhere: a small glowing diamond that never shrinks below about a pixel.
  static void bulb(MB &b, vec3 p, vec3 eye, vec3 c, float r, float e) {
    vec3 d = p - eye;
    float l = len(d);
    if (l > 2600) return;
    r = std::max(r, l * .0011f);
    vec3 s = norm(cross(d, vec3{0, 1, 0})) * r, u = norm(cross(s, d)) * r;
    b.st = S(c, M_GLOW, .5f, e);
    b.quad(p - u, p + s, p + u, p - s);
  }
  void wake(MB &b, vec3 p, float dir, float B, float v) {
    b.st = S(0xa8bcc0, M_PLAIN, .5f);
    float y = WATER_Y + .04f;
    for (float s : {-1.f, 1.f}) {
      vec3 a{p.x + s * B * .42f, y, p.z}, c{p.x + s * (B * .42f + v * 2.2f), y, p.z - dir * v * 6};
      b.quad(a, a + vec3{0, 0, dir * .1f}, c, c + vec3{-s * .5f, 0, 0});
    }
    b.st = S(0x93aab0, M_PLAIN, .5f);
    b.quad({p.x - B * .3f, y, p.z}, {p.x + B * .3f, y, p.z}, {p.x + B * .16f, y, p.z - dir * v * 4}, {p.x - B * .16f, y, p.z - dir * v * 4});
  }
  void gulls(MB &b, vec3 eye) {
    float x = eye.x < -300 ? clampf(eye.x, NJ_SHORE + 30, SHORE_W - 30) : eye.x > 1750 ? SHORE_E + 12.f : 1e9f;
    if (x > 1e8f || eye.y > 90) return;
    int k0 = (int)floorf(eye.z / 80);
    for (int k = k0 - 1; k <= k0 + 2; k++)
      for (int i = 0; i < 4; i++) {
        Rng r(k * 97 + i * 13 + 5);
        r.f();
        float R = r.r(9, 26), w = r.r(.28f, .45f) * (r.chance(.5f) ? 1 : -1), h = r.r(7, 24), a = r.r(0, TAU) + gTime * w;
        vec3 c{x + r.r(-24, 24), h + sinf(gTime * .3f + i) * 1.6f, k * 80 + r.r(0, 80)}, p = c + vec3{cosf(a) * R, 0, sinf(a) * R};
        if (len(p - eye) > 170) continue;
        vec3 f = vec3{-sinf(a), 0, cosf(a)} * sgn(w), s{-f.z, 0, f.x};
        float gl = sinf(gTime * .5f + i * 2 + k), fl = gl > .1f ? sinf(gTime * 9 + i) * .5f : .16f;
        vec3 up{0, 1, 0}, in = s * (.3f * sgn(w)) + up;
        b.st = S(0xf0efe8, M_PLAIN, .7f);
        b.ball(p, {.09f, .08f, .09f}, 7, 5);
        b.quad(p + f * .32f + in * .01f, p - s * .07f, p - f * .34f, p + s * .07f);
        for (float q : {-1.f, 1.f}) {
          vec3 o = norm(s * q + up * fl), t = norm(s * q - up * (.18f + fl * .5f) - f * .35f), e = p + o * .42f;
          b.st = S(0xc4c8ca, M_PLAIN, .7f);
          b.quad(p + f * .13f, p - f * .12f, e - f * .08f, e + f * .15f);
          b.st = S(0xb4b8bc, M_PLAIN, .7f);
          b.quad(e + f * .15f, e - f * .08f, e + t * .5f - f * .02f, e + t * .5f + f * .02f);
        }
      }
  }
  void draw(MB &b, const View &v) {
    if (!built) build();
    static const Run run[] = {{RING, -880, 300, 5.2f, 44, 9.5f},     {FERRY, -960, -500, -7.5f, 32, 9},    {TUG, -1020, 700, 2.6f, 22, 7.4f},
                              {RING, -1000, -1300, -5.0f, 44, 9.5f}, {SAIL_A, -920, -200, 1.8f, 11, 3.3f}, {SAIL_B, -1060, 120, -1.5f, 9, 2.7f},
                              {SAIL_A, -850, 560, -1.7f, 11, 3.3f},  {SAIL_B, -1080, -620, 1.6f, 9, 2.7f}, {FERRY, 1985, 200, 6.4f, 32, 9}};
    float n = gEnv.night();
    for (auto &r : run) {
      float z = fmodf(r.z0 + r.v * gTime + 1900 + 38000, 3800.f) - 1900, dir = sgn(r.v), t = gTime + r.x;
      vec3 p{r.x, .12f * sinf(t * .8f), z};
      if (len(p - v.eye) > 1700) continue;
      float yaw = dir > 0 ? PI / 2 : -PI / 2;
      bool sail = r.mesh == SAIL_A || r.mesh == SAIL_B;
      mat4 X = mAt(p - vec3{0, 0, dir * r.L * .5f}, yaw) * mQuat(qaxis({1, 0, 0}, sinf(t * .6f) * (sail ? .05f : .012f) + (sail ? .09f : 0.f)));
      R.inst(&mesh[r.mesh], X);
      wake(b, p - vec3{0, 0, dir * r.L * .5f}, dir, r.B, fabsf(r.v));
      if (r.mesh == TUG) R.inst(&mesh[BARGE], mAt(p + vec3{0, 0, dir * (r.L * .5f + .5f)}, yaw));
      if (n > .05f) {
        vec3 f{0, 0, dir}, s{-dir, 0, 0}, m = p + vec3{0, sail ? 10.f : 9.4f, 0};
        bulb(b, m, v.eye, rgb(0xfff2d8), .1f, n);
        bulb(b, p + f * (r.L * .3f) + s * (r.B * .5f) + vec3{0, 2, 0}, v.eye, rgb(0x20ff70), .08f, n);
        bulb(b, p + f * (r.L * .3f) - s * (r.B * .5f) + vec3{0, 2, 0}, v.eye, rgb(0xff3020), .08f, n);
      }
    }
    for (int i = 0; i < 14; i++) {
      bool red = i & 1;
      vec3 p{red ? -1090.f : -835.f, WATER_Y + .1f * sinf(gTime * .9f + i), -1180 + (i / 2) * 370.f};
      if (len(p - v.eye) > 900) continue;
      R.inst(&mesh[red ? BUOY_R : BUOY_G], mTrans(p) * mQuat(qaxis({sinf((float)i), 0, cosf((float)i)}, .09f * sinf(gTime * 1.1f + i * 2))));
      if (fmodf(gTime + i * .7f, 4.f) < .5f) bulb(b, p + vec3{0, 3.35f, 0}, v.eye, rgb(red ? 0xff3020 : 0x20ff70), .13f, .3f + .7f * n);
    }
    gulls(b, v.eye);
    float blink = .35f + .65f * (.5f + .5f * sinf(gTime * 2.2f));
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f})
        for (float q : {-4.f, 4.f}) bulb(b, {x + q, Kit::TOWER_TOP + 3, BR_Z + s * 16.1f}, v.eye, rgb(0xff2818), .28f, blink * (.35f + .65f * n));
    if (n < .02f) return;
    for (float s : {-1.f, 1.f})
      for (float x = Kit::CAB_E - 6; x > Kit::CAB_W + 6; x -= 9.6f)
        bulb(b, {x, Kit::cableY(x) + .75f, BR_Z + s * Kit::cableZ(x)}, v.eye, rgb(0xffe6b8), .17f, n);  // the necklace
    static const struct {
      vec3 p;
      unsigned c;
      float r;
    } lit[] = {{{TOLL_X, NJ_Y + 5.6f, BR_Z - 10}, 0xe8f4ff, 20}, {{TOLL_X, NJ_Y + 5.6f, BR_Z}, 0xe8f4ff, 20}, {{TOLL_X, NJ_Y + 5.6f, BR_Z + 10}, 0xe8f4ff, 20},
               {{NJ_YARD.x, 9, NJ_YARD.z}, 0xffd8a0, 34},        {{-1588, NJ_Y + 9, -346}, 0xfff0d8, 30},     {{-1392, NJ_Y + 5, -560}, 0xffe0b0, 18},
               {{-1696, PIT_Y + 14, 600}, 0xfff4e0, 60}};
    for (auto &l : lit)
      if (len(l.p - v.eye) < 190) R.light(l.p, rgb(l.c) * (3 * n), l.r);
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f})
        if (len(vec3{x, 60, BR_Z} - v.eye) < 420)
          R.light({x + 12, bridgeY(x) - 2, BR_Z + s * 20}, rgb(0xd8e8ff) * (5 * n), 90, norm(vec3{-.14f, 1, -s * .05f}), .92f);  // floodlit steel
  }
};
static Harbor harbor;

// Real, stealable vehicles left standing in the lots, yards and stunt spots across the river and along the piers; the traffic system only parks at kerbs.
struct Lots {
  struct Spot {
    int kind;
    float x, z, y, yaw, step;
  };  // y: highest ground to stand on. step: spacing of the stalls tried along x when the first is taken
  struct Held {
    int car = -1;
    uint32_t gen = 0;
    bool gone = false;
  };
  std::vector<Spot> spot;
  std::vector<Held> held;
  int tick = 0;
  void init() {
    // Loaners at service bays, salvage sheds and municipal waterfront stalls.
    // These are actual driveable vehicles and return after the player leaves.
    const float h=2.f,q=PI*.5f;
    spot = {
      {VK_SEDAN,   -1720,-118,h,0,0},
      {VK_CHOPPER, -1720,-112,h,0,0},
      {VK_VAN,     -1720,-106,h,0,0},
      {VK_MUSCLE,  -1492,-359,h,q,3.8f},
      {VK_COMPACT, -1488,-359,h,q,3.8f},
      {VK_SEDAN,   -1499,-359,h,q,3.8f},
      {VK_SUV,     -1349, 155,h,PI,0},
      {VK_COMPACT, -1349, 160,h,PI,0},
      {VK_SPORT,     475, 157,h,q,0},
      {VK_MUSCLE,    479, 157,h,q,0},
      {VK_SPORTBIKE, 495, 157,h,q,0},
      {VK_TRUCK,    -436, 883,h,-q,4},
      {VK_TRUCK,    -432, 883,h,-q,4},
      {VK_BMX,      -577, 683,h,0,1.3f},
      {VK_BMX,       922,-601,h,PI,1.3f},
      {VK_SCOOTER,  -294,-316,h,q,1.5f},
      {VK_MUSCLE,    724, 883,h,-q,3.8f},
      {VK_SPORT,    1311, 883,h,-q,3.8f},
      {VK_LIMO,      364,-1125,h,q,4},
      {VK_VAN,      1639,-666,h,PI,0},
      {VK_COMPACT,  1639,-661,h,PI,0},
      {VK_SPORTBIKE,1639,-654,h,PI,0},
      {VK_BMX,      -139,-1122,h,q,1.4f},
      {VK_BMX,       903, 507,h,q,1.4f},
      {VK_SPORTBIKE,-812, 182,h,0,0},
      {VK_COMPACT,   732,-1124,h,q,3.8f},
      {VK_SPORT,     736,-1124,h,q,3.8f},
      {VK_LIMO,     1184, 506,h,q,4},
      {VK_SEDAN,    -300, 238,h,q,0},
      {VK_POLICE,   -296, 238,h,q,0},
      {VK_SPORTBIKE,81.4f,304.f,h,.40f,0},
      {VK_BMX,      73.5f,303,h,.1f,0}
    };
    vec3 g=HX_Pit0.p, f=norm(flat(HX_Pit1.p-g)), r{-f.z,0,f.x};
    for(int i=0;i<4;i++){
      vec3 p=g-f*7+r*((i-1.5f)*1.7f);
      spot.push_back({i==3?VK_BMX:i==2?VK_SCOOTER:VK_SPORTBIKE,p.x,p.z,h,atan2f(f.z,f.x),0});
    }
    held.resize(spot.size());
  }
  // A clear stall for this vehicle near the spot, once its tile is there to stand on.
  bool place(const Spot &s, vec3 &p) const {
    if(!tileReady({s.x,0,s.z}))return false;
    vec3 f = yawDir(s.yaw);
    float h = VEH[s.kind].half.x;
    for (int k = 0; k < (s.step > 0 ? 7 : 1); k++) {
      p = {s.x + k * s.step, 0, s.z};
      p.y = W.ground(p.x, p.z, s.y).y;
      bool ok=p.y>waterY(p.x,p.z)&&cars.nearest(p+vec3{0,.7f,0},.5f)<0;
      for (float o : {-h, 0.f, h})
        W.near(p.x + f.x * o, p.z + f.z * o, 2, [&](int, const Solid &q) {
          float u, v;
          ok &= !(q.yb > p.y + .35f && q.y0 < p.y + 1.3f && q.local(p.x + f.x * o, p.z + f.z * o, u, v, VEH[s.kind].half.z));
          return !ok;
        });
      if (ok) return true;
    }
    return false;
  }
  void step(vec3 c) {
    if (spot.empty()) init();
    if (tick++ % 30) return;
    int n = 0;
    for (auto &v : cars.v) n += v.on;
    for (size_t i = 0; i < spot.size(); i++) {
      const Spot &s = spot[i];
      Held &h = held[i];
      float d = len(flat(vec3{s.x, 0, s.z} - c));
      if (h.car >= 0) {
        Vehicle &v = cars.v[h.car];
        if (!v.on || v.gen != h.gen)
          h = {-1, 0, true};
        else if (v.stolen || v.mode != VM_PARKED || v.driver >= 0)
          h = {-1, 0, true};
        else if (d > 190) {
          cars.remove(h.car);
          h.car = -1;
        }
      } else if (h.gone) {
        if (d > 320) h.gone = false;
      } else if (vec3 p; d < 125 && n < VEH_MAX - 12 && place(s, p)) {
        h.car = cars.spawn(s.kind, p, s.yaw);
        if (h.car >= 0) {
          h.gen = cars.v[h.car].gen;
          n++;
        }
      }
    }
  }
};
static Lots lots;
