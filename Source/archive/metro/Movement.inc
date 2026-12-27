// ---- the minds of the dead -----------------------------------------------------
// What they want, how they move and fight, what a hit does to them and how they die. 40_zed_body.inc poses and draws them.
namespace under {
struct Strain {
  float hp, walk, run, turn;           // m/s, rad/s
  float reach, dmg, wind, rest;        // a blow: how far, how hard, seconds from the first twitch until it lands, and before the next one
  float poise, r, h, mass;      // poise: how much he takes before he staggers
};
static const Strain STRAIN[Z_N] = {
    {60, 1.15f, 1.9f, 3.4f, 1.20f, 9, .62f, 1.3f, 20, .27f, 1.72f, 75},            // straphanger
    {42, 2.6f, 4.9f, 6.5f, .90f, 7, .54f, .9f, 14, .25f, 1.72f, 66},           // door catcher
    {430, 1.45f, 7.2f, 2.0f, 1.95f, 26, .85f, 1.7f, 120, .36f, 1.74f, 190},    // three-seater
    {55, 1.35f, 2.6f, 3.6f, 1.15f, 8, .55f, 2.6f, 16, .27f, 1.72f, 70},        // spitter
    {34, 1.15f, 2.1f, 3.8f, 1.05f, 8, .45f, 1.1f, 12, .24f, .52f, 45},          // crawler
    {50, 2.1f, 3.4f, 3.6f, 1.30f, 6, .5f, 1.2f, 22, .32f, 1.72f, 95},          // gasbag
    {115, 1.2f, 2.1f, 2.8f, 1.25f, 13, .66f, 1.3f, 55, .29f, 1.74f, 105},      // hardhat
    {5200, 1.75f, 6.6f, 2.6f, 2.30f, 28, .80f, 1.3f, 340, .38f, 1.75f, 210},   // the conductor
};
enum Plan : uint8_t { PL_HUNT, PL_SLEEP, PL_CRAWLOUT, PL_DROP, PL_CLIMB, PL_STRIKE, PL_GRAB, PL_CHARGE, PL_LEAP, PL_LIFT, PL_REEL, PL_DOWN, PL_GETUP, PL_FUSE, PL_YELL, PL_ZAP };
struct Mind {
  Plan plan = PL_HUNT;
  bool token = false, hit = false, ground = true, rides = false, crawl = false, sees = false, fresh = false, frozen = false, dumb = false, gibbed = false;
  float rest = 0, trick = 0, poise = 0, still = 0, worst = 0, aside = 0, asideT = 0, lost = 0, fury = 0, zap = 0, spray = 0, held = 0, walkOn = 0, tripT = 0, down = 0;
  float orbit = 1, seedPh = 0, vy = 0, face = 0, steel[ZP_N] = {};
  vec3 vel, carry, p0, p1, from, to, knows, way, mark, aim, push, at;  // p0, p1: a step of his is worked out every other tick and walked in two halves
  uint32_t prop = 0;
  int arm = -1, spark = 0, idle = 0, calls = 0, hole = -1;  // hole: the place in the wall he is still behind
  Part part = ZP_CHEST;
};
static Mind mind[ZMAX];
struct Spat {  // acid in the air, or one of the conductor's sparks
  bool on = false, spark = false;
  vec3 p, v;
  float t = 0;
  int by = -1;
};
struct Pool {
  vec3 p;
  float r = 0, t = 0;
};
struct Flung {  // furniture on its way
  uint32_t id = 0;
  int by = -1;
  float t = 0;
};
static Spat spat[24];
static Pool acid[16];
static Flung flung[8];
static struct {  // who may attack, and when
  float t = 0, len = 14, lastYaw = 0, lastPitch = 0, ms = 0, worst = 0;
  bool rush = true;
  int most = 3, used = 0, beat = 0, grabber = -1, lastMag = 0, freed = 0, lastArm = 0;
  int blows[Z_N] = {}, hits[Z_N] = {}, leaps = 0, caught = 0;  // struck and landed, for tuning
  uint32_t ids = 0;
} pack;

static float bodyR(const Zed &z) { return STRAIN[z.kind].r * z.scale; }
static float tall(const Zed &z) { return mind[&z - zed].crawl ? .52f : STRAIN[z.kind].h * z.scale; }
static void doing(Zed &z, Zed::Act a, float d) { z.act = a, z.actT = 0, z.actD = d; }
static void keep(Zed &z, Zed::Act a) {  // walking and standing go on without starting over
  if (z.act != a) doing(z, a, 1);
}
static bool clearLine(vec3 a, vec3 b, float spare = .3f) {
  const vec3 d = b - a;
  const float L = len(d);
  phys::Hit h;
  return L < spare + .05f || !space.ray(a, d / L, L - spare, phys::ON_STATIC | phys::ON_MOVER, h);
}
static bool okay(vec3 v) { return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z) && fabsf(v.x) < 500 && fabsf(v.y) < 100 && fabsf(v.z) < 500; }
static vec3 eyes(const Zed &z) { return z.p + vec3{0, tall(z) * .9f, 0}; }

static void letGo(int i) {
  Mind &m = mind[i];
  m.token = false;
  if (pack.grabber == i) pack.grabber = -1, me.grab = 0;
  if (m.prop) space.gravityOf(m.prop, 1), m.prop = 0;
}
static void goPlan(int i, Plan p) {
  if (p != PL_STRIKE && p != PL_GRAB && p != PL_CHARGE && p != PL_LEAP && p != PL_LIFT) letGo(i);
  mind[i].plan = p, mind[i].hit = false;
}
static void onBelly(int i) {  // no legs, or never got up: from now on he pulls himself along
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (m.crawl) return;
  m.crawl = true;
  space.stature(z.body, .52f);
}
static void reel(int i, vec3 d, float power, float secs) {
  Zed &z = zed[i];
  goPlan(i, PL_REEL);
  doing(z, Zed::STAGGER, secs);
  z.flinchD = d;
  z.knock += flat(d) * power;
}
static void floorHim(int i, vec3 v, float lie) {  // off his feet, but not done yet
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (m.crawl) return reel(i, norm(v), len(flat(v)) * .5f, .5f);
  goPlan(i, PL_DOWN);
  doing(z, Zed::FALL, 1.25f);
  z.flinchD = norm(v);
  z.knock = flat(v);
  if (v.y > .5f) m.vy = v.y, m.ground = false;
  m.down = lie;
}

// ---- going limp ----
static void ragDrop(Rag &g, bool freeze) {
  if (!g.on) return;
  Zed &z = zed[g.z];
  if (freeze && z.on && z.id == g.id) z.sk = z.was = ragSkel(g), z.rag = -1, mind[g.z].frozen = true;
  for (uint32_t id : g.part) space.remove(id);
  g = Rag();
}
void ragOpen(Zed &z, vec3 push, vec3 at) {
  const int i = (int)(&z - zed);
  if (z.rag >= 0) return;
  int k = -1;
  for (int n = 0; n < RAG_MAX && k < 0; n++)
    if (!rag[n].on) k = n;
  if (k < 0) {  // the oldest that lies still becomes a picture of itself
    float best = -1;
    for (int n = 0; n < RAG_MAX; n++) {
      const float s = rag[n].t + (rag[n].calm > 1 ? 100 : 0);
      if (s > best) best = s, k = n;
    }
    ragDrop(rag[k], true);
  }
  Rag &g = rag[k];
  g = Rag();
  g.on = true, g.z = i, g.id = z.id;
  z.rag = k, z.act = Zed::LIMP, z.actT = 0;
  space.remove(z.body);
  z.body = 0;
  const vec3 *j = z.sk.j, *w = z.was.j;
  vec3 v0 = z.v + z.knock * .6f, right = norm(flat(j[J_HIPR] - j[J_HIPL]));
  if (!okay(v0) || len(v0) > 14) v0 = {};
  float total = 0, m[RG_N];
  for (int n = 0; n < RG_N; n++) {
    if (z.gone >> RAG_OF[n] & 1) continue;
    vec3 p;
    quat q;
    float r, half;
    ragShape(z, n, p, q, r, half, m[n]);
    phys::Spec s;
    s.layer = phys::LIMB, s.mass = m[n], s.user = U_ZED, s.sub = i, s.friction = .85f, s.bounce = .05f, s.drag = .12f, s.spinDrag = .55f;
    const int J = n ? RAG_AT[n] : J_PELVIS;
    vec3 v = (j[J] - w[J]) * 120.f;  // the swing of each limb goes on
    if (!okay(v) || len(v) > 9) v = v0;
    s.v = lerpM(v0, v, .7f);
    g.part[n] = space.capsule(r, half, p, q, s);
    total += m[n];
  }
  for (int n = 1; n < RG_N; n++) {
    int up = RAG_UP[n];
    if (!g.part[n] || !g.part[up]) continue;
    vec3 axis = qrot(space.get(g.part[n]).q, {0, 1, 0});
    if (n == RG_FARML || n == RG_FARMR || n == RG_SHINL || n == RG_SHINR) {  // elbows bend forwards, knees backwards
      const bool knee = n >= RG_SHINL;
      const vec3 a = norm(j[RAG_AT[n]] - j[RAG_AT[up]]);
      vec3 ax = cross(a, axis);  // the way it is bent now is the way it bends
      const float bent = asinf(sat(len(ax)));
      ax = bent > .12f ? norm(ax) : knee ? -right : right;
      g.joint[n] = space.hinge(g.part[up], g.part[n], j[RAG_AT[n]], ax, -bent, 2.3f - bent, knee ? 3.f : 1.5f);
    } else {
      static const float CONE[RG_N] = {0, .55f, .75f, 1.35f, 0, 1.35f, 0, 1.0f, 0, 1.0f, 0}, TWIST[RG_N] = {0, .4f, .7f, .8f, 0, .8f, 0, .35f, 0, .35f, 0}, STIFF[RG_N] = {0, 9, 1.5f, 2, 0, 2, 0, 4, 0, 4, 0};
      g.joint[n] = space.limb(g.part[up], g.part[n], j[RAG_AT[n]], axis, CONE[n], TWIST[n], STIFF[n]);
    }
  }
  ragBind(g, z.sk);
  const float P = len(push);
  if (P > .01f && okay(push)) {  // the part that was hit takes what it can, the rest goes into the whole of him
    int hit = RG_CHEST;
    float best = 1e9f;
    for (int n = 0; n < RG_N; n++)
      if (g.part[n]) {
        const float d = len(space.get(g.part[n]).p - at) - (n == RG_CHEST || n == RG_PELVIS ? .1f : 0);
        if (d < best) best = d, hit = n;
      }
    const float own = std::min(P, m[hit] * 8);
    if (g.part[hit]) space.push(g.part[hit], push * (own / P), at);
    const vec3 rest = push * ((P - own) / P / std::max(total, 1.f));
    if (P > own)
      for (int n = 0; n < RG_N; n++)
        if (g.part[n]) space.push(g.part[n], rest * m[n] + rnd.dir() * (len(rest) * m[n] * .12f), space.get(g.part[n]).p);
  }
}
static void ragTick() {
  for (int k = 0; k < RAG_MAX; k++) {
    Rag &g = rag[k];
    if (!g.on) continue;
    if ((pack.beat + k) % 12) continue;
    const vec3 p = space.get(g.part[0]).p;
    if (!okay(p) || p.y < -8) {
      zed[g.z].on = false;
      ragDrop(g, false);
      continue;
    }
    if (g.t < 5 && p.y < RAIL3_Y + .25f && (fabsf(p.z - RAIL3_Z) < .32f || fabsf(p.z - RAIL3_FAR_Z) < .32f)) {  // the live rail makes the dead dance
      const int n = rnd.i(RG_N);
      fxSparks(p + vec3{rnd.r(-.4f, .4f), .05f, 0}, {0, 1, 0}, 1);
      if (g.part[n]) space.push(g.part[n], rnd.dir() * 14.f + vec3{0, 12, 0}, space.get(g.part[n]).p);
    }
  }
}

// ---- dying ----
static void burstOpen(int i, float delay) {  // a gasbag goes off after so many seconds
  Mind &m = mind[i];
  if (zed[i].fuse < 0 || zed[i].fuse > delay) zed[i].fuse = delay;
  m.hit = false;
}
static void die(int i, int arm, Part part, vec3 p, vec3 push, bool gib) {
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (z.dead) return;
  letGo(i);
  z.dead = true, z.hp = 0, z.deadT = 0;
  m.fresh = true, m.gibbed = gib, m.push = push, m.at = p, m.arm = arm, m.part = part;
  if (z.kind == Z_BURSTER && !(part == ZP_HEAD && z.swell < .1f)) burstOpen(i, .09f);  // a clean head shot lets the air out; anything else does not
  scored(z.kind, arm, part, p, gib);
  if (z.kind == Z_BOSS && run.phase != OFF) say("END OF THE LINE", "The Conductor has left the service.", 4);
  for (int k = 0; k < ZMAX; k++) {  // the others take note
    Zed &o = zed[k];
    Mind &n = mind[k];
    if (k == i || !o.on || o.dead || n.plan != PL_HUNT || len(o.p - z.p) > 5.5f) continue;
    if (o.kind == Z_RUNNER || rnd.chance(.12f)) n.fury = rnd.r(3, 7);
    else if ((gib || part == ZP_HEAD) && o.kind <= Z_RUNNER && rnd.chance(.3f)) goPlan(k, PL_REEL), doing(o, Zed::FLINCH, .45f), o.flinchD = norm(flat(o.p - z.p));
    n.knows = me.p, n.lost = 0;
  }
}
static void corpse(int i, const ZHit &h, float dmg, vec3 push, int arm) {  // more of the same into somebody who has had enough
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (m.fresh) m.push += push, m.at = h.p;
  fxBlood(h.p, push, .7f);
  const float k = arm == AR_SAW ? 4.f : arm == AR_SHOTGUN ? 2.f : arm == AR_RPG ? 3.f : 1.f;
  z.cut[h.part] += dmg * k / (h.part == ZP_CHEST || h.part == ZP_BELLY ? 190.f : h.part == ZP_HEAD ? 70.f : 60.f);
  if (z.rag >= 0 && rag[z.rag].on) {
    int best = 0;
    float bd = 1e9f;
    for (int n = 0; n < RG_N; n++)
      if (rag[z.rag].part[n]) {
        const float d = len(space.get(rag[z.rag].part[n]).p - h.p);
        if (d < bd) bd = d, best = n;
      }
    space.wake(rag[z.rag].part[best]);
    space.push(rag[z.rag].part[best], push * .7f + vec3{0, len(push) * .12f, 0}, h.p);
    rag[z.rag].calm = 0, rag[z.rag].still = false;
  }
  if (z.cut[h.part] < 1 || z.gone >> h.part & 1) return;
  if (h.part == ZP_CHEST || h.part == ZP_BELLY) {
    const int r = z.rag;
    zedBurst(z, push, 1.2f);
    if (r >= 0) ragDrop(rag[r], false);
    z.on = false;
  } else {
    zedGib(z, h.part, push, 1);
    z.gone |= (uint8_t)(1 << h.part);
    if (z.rag >= 0)
      for (int n = 1; n < RG_N; n++)
        if (RAG_OF[n] == h.part) space.remove(rag[z.rag].part[n]), rag[z.rag].part[n] = 0, rag[z.rag].joint[n] = 0;
  }
}

static void dropPlate(Zed &z, int part) {
  z.plate &= (uint8_t)~(1 << part);
  static const float SHOWS[ZP_N] = {.32f, .52f, 0, .37f, 0, 0, 0};  // from this much damage the body lets go of it
  z.cut[part] = std::max(z.cut[part], SHOWS[part]);
}
void hordeHurt(const ZHit &h, float dmg, vec3 push, int arm) {
  if (h.z < 0 || h.z >= ZMAX || !(dmg > 0) || !okay(push * .001f)) return;
  Zed &z = zed[h.z];
  Mind &m = mind[h.z];
  if (!z.on) return;
  const float P = len(push);
  const vec3 d = P > .01f ? push / P : norm(h.p - me.eye());
  if (z.dead) return corpse(h.z, h, dmg, push, arm);
  const Strain &b = STRAIN[z.kind];
  const int bit = 1 << h.part;
  z.awake = true, m.knows = me.p, m.lost = 0;
  if (z.plate & bit) {  // steel: he feels it, but it is the plate that takes it
    static const float THROUGH[AR_N] = {.35f, .08f, .10f, .16f, .30f, .7f, .8f};
    const float k = arm >= 0 && arm < AR_N ? THROUGH[arm] : .5f;
    m.steel[h.part] -= dmg * (arm == AR_SHOTGUN || arm == AR_SAW ? 1.3f : 1);
    fxSparks(h.p, h.n, arm == AR_SAW ? .6f : 1.2f);
    z.flinch = std::min(1.f, z.flinch + .25f), z.flinchD = d;
    if (m.steel[h.part] <= 0) {
      dropPlate(z, h.part);
      zedWound(z, h.p, d, 1, arm);
      fxSparks(h.p, h.n, 4);
      callout("CLANK", h.p, 0xd8dde2);
      reel(h.z, d, 1.4f, .7f);
    }
    dmg *= k;
  } else {
    fxBlood(h.p, d, clampf(dmg / 22, .4f, 2.5f));
    zedWound(z, h.p, d, dmg, arm);
  }
  float k = 1;
  switch (h.part) {
    case ZP_HEAD: k = z.kind == Z_BOSS ? 1.7f : z.kind == Z_BRUTE ? 2.f : 3.f; break;
    case ZP_BELLY: k = z.kind == Z_BURSTER ? 1.3f : .95f; break;
    case ZP_ARML: case ZP_ARMR: k = .55f; break;
    case ZP_LEGL: case ZP_LEGR: k = .65f; break;
    default: break;
  }
  const float did = dmg * k;
  z.hp -= did;
  // limbs come off long before a chest gives in
  static const float SEVER[AR_N] = {.8f, 1, .9f, 1.7f, 3.2f, 2.5f, 1.4f};
  const float hard = z.kind == Z_BOSS ? 14.f : z.kind == Z_BRUTE ? 4.5f : z.kind == Z_ARMOR ? 1.6f : 1.f;
  static const float LIMB[ZP_N] = {75, 210, 190, 42, 42, 54, 54};
  if (!(z.plate & bit)) z.cut[h.part] += dmg * (arm >= 0 && arm < AR_N ? SEVER[arm] : 1) / (LIMB[h.part] * hard);
  const bool dies = z.hp <= 0 || (z.cut[ZP_HEAD] >= 1 && !(z.gone & 1));
  bool off = false;
  if (h.part >= ZP_ARML && z.cut[h.part] >= 1 && !(z.gone & bit) && z.kind != Z_BOSS) {
    off = true;
    zedGib(z, h.part, push, std::max(1.f, P * .02f));
    z.gone |= (uint8_t)bit;
    fxBlood(h.p, d, 3.5f);
    if (h.part >= ZP_LEGL && !dies) {
      onBelly(h.z);
      reel(h.z, d, 1.f, .7f);
      z.hp = std::max(z.hp, 12.f);
    }
  }
  if (dies) {
    const bool blown = arm == AR_SHOTGUN && len(z.p - me.p) < 4.5f, over = z.hp < -1.1f * z.maxHp;
    if (h.part == ZP_HEAD && !(z.gone & 1) && (z.cut[ZP_HEAD] >= 1 || blown || arm == AR_RAIL || did > z.maxHp * .8f || (arm == AR_BAT && rnd.chance(.5f)))) {
      zedGib(z, ZP_HEAD, push, std::max(1.f, P * .025f));
      z.gone |= 1;
      fxBlood(h.p, {d.x * .4f, 1, d.z * .4f}, 4);
      if (!m.crawl && P < 200 && rnd.chance(.34f)) m.walkOn = rnd.r(.5f, 1.3f);  // the news has not reached the legs
    }
    die(h.z, arm, h.part, h.p, push, over && z.kind != Z_BOSS);
    return;
  }
  if (pack.grabber == h.z) me.grab -= .3f + dmg * .01f;
  z.flinch = std::min(1.f, z.flinch + did / (b.poise * 1.4f)), z.flinchD = d;
  m.poise -= did * .7f + P * .06f;
  if (m.poise <= 0 && !off && m.plan != PL_CLIMB && m.plan != PL_DOWN && m.plan != PL_GETUP && m.plan != PL_CRAWLOUT && m.plan != PL_DROP) {
    const float power = P / b.mass, deep = -m.poise / b.poise;
    m.poise = b.poise;
    if ((h.part >= ZP_LEGL && rnd.chance(.5f)) || deep > 1.4f || (z.act == Zed::RUN_ && rnd.chance(.5f))) floorHim(h.z, d * std::min(6.f, 1.5f + power) + vec3{0, 1.2f, 0}, rnd.r(.3f, 1.1f));
    else reel(h.z, d, std::min(4.f, .8f + power), z.kind == Z_BRUTE || z.kind == Z_BOSS ? 1.f : .6f);
  }
}

// ---- where a ray meets them ----
struct Bone {
  vec3 a, b;
  float r;
  Part part;
};
static int bonesOf(const Zed &z, Bone *o) {
  const vec3 *j = z.sk.j;
  const float s = z.scale, fat = z.kind == Z_BRUTE || z.kind == Z_BURSTER ? 1.45f : 1.f;
  int n = 0;
  auto add = [&](vec3 a, vec3 b, float r, Part p) {
    if (!(z.gone >> p & 1)) o[n++] = {a, b, r * s, p};
  };
  const vec3 up = norm(j[J_HEAD] - j[J_NECK]);
  if (z.kind == Z_ARMOR && z.plate >> ZP_ARML & 1) add(j[J_ELL] - vec3{0, .16f, 0}, j[J_ELL] + vec3{0, .16f, 0}, .2f, ZP_ARML);  // the shield
  add(j[J_HEAD] - up * (.01f * s), j[J_HEAD] + up * (.07f * s), .118f, ZP_HEAD);
  add(j[J_NECK], j[J_HEAD], .07f, ZP_HEAD);
  add(lerpM(j[J_SHL], j[J_SHR], .12f), lerpM(j[J_SHL], j[J_SHR], .88f), .10f, ZP_CHEST);
  add(lerpM(j[J_PELVIS], j[J_CHEST], .62f), lerpM(j[J_CHEST], j[J_NECK], .5f), .165f * fat, ZP_CHEST);
  add(j[J_PELVIS], lerpM(j[J_PELVIS], j[J_CHEST], .6f), .155f * fat, ZP_BELLY);
  add(j[J_HIPL], j[J_HIPR], .115f, ZP_BELLY);
  for (int q = 0; q < 2; q++) {
    const int S = q ? J_SHR : J_SHL, H = q ? J_HIPR : J_HIPL;
    const Part A = q ? ZP_ARMR : ZP_ARML, G = q ? ZP_LEGR : ZP_LEGL;
    add(j[S], j[S + 1], .062f, A);
    add(j[S + 1], j[S + 2] + norm(j[S + 2] - j[S + 1]) * (.09f * s), .052f, A);
    add(j[H], j[H + 1], .09f, G);
    add(j[H + 1], j[H + 2], .065f, G);
    add(j[H + 2], j[q ? J_TOER : J_TOEL], .055f, G);
  }
  return n;
}
static float rayBone(vec3 o, vec3 d, const Bone &c) {  // distance along d, or -1
  const vec3 ba = c.b - c.a, oa = o - c.a;
  const float bb = dot(ba, ba), bd = dot(ba, d), bo = dot(ba, oa), od = dot(d, oa), oo = dot(oa, oa), a = bb - bd * bd;
  float b = bb * od - bo * bd, q = bb * oo - bo * bo - c.r * c.r * bb, h = b * b - a * q;
  if (oo < c.r * c.r) return 0;
  if (a > 1e-7f) {
    if (h < 0) return -1;
    const float t = (-b - sqrtf(h)) / a, y = bo + t * bd;
    if (y > 0 && y < bb) return t > 0 ? t : -1;
    const vec3 oc = y <= 0 ? oa : o - c.b;
    b = dot(d, oc), h = b * b - dot(oc, oc) + c.r * c.r;
    return h > 0 && -b - sqrtf(h) > 0 ? -b - sqrtf(h) : -1;
  }
  const vec3 oc = bd > 0 ? oa : o - c.b;
  b = dot(d, oc), h = b * b - dot(oc, oc) + c.r * c.r;
  return h > 0 && -b - sqrtf(h) > 0 ? -b - sqrtf(h) : -1;
}
static bool rayHim(int i, vec3 o, vec3 d, ZHit &h) {
  const Zed &z = zed[i];
  const vec3 c = (z.sk.j[J_PELVIS] + z.sk.j[J_CHEST]) * .5f - o;
  const float t = dot(c, d), R = 1.25f * z.scale;
  if (t < -R || t - R > h.t || dot(c, c) - t * t > R * R) return false;
  Bone b[20];
  bool any = false;
  for (int k = 0, n = bonesOf(z, b); k < n; k++) {
    const float at = rayBone(o, d, b[k]);
    if (at < 0 || at >= h.t) continue;
    const vec3 p = o + d * at, ba = b[k].b - b[k].a;
    const vec3 on = b[k].a + ba * sat(dot(p - b[k].a, ba) / std::max(1e-6f, dot(ba, ba)));
    h.z = i, h.part = b[k].part, h.t = at, h.p = p, h.n = norm(p - on), any = true;
  }
  return any;
}
bool hordeRay(vec3 o, vec3 d, float far_, ZHit &h) {
  h = ZHit();
  h.t = far_;
  for (int i = 0; i < ZMAX; i++)
    if (zed[i].on && !zed[i].dead) rayHim(i, o, d, h);
  if (h.z >= 0) return true;
  for (int i = 0; i < ZMAX; i++)
    if (zed[i].on && zed[i].dead) rayHim(i, o, d, h);  // nobody better in the way
  return h.z >= 0;
}

void hordeBlast(vec3 p, float r, float dmg, float push, int arm) {
  for (int i = 0; i < ZMAX; i++) {
    Zed &z = zed[i];
    Mind &m = mind[i];
    if (!z.on || (z.dead && !m.fresh && z.rag < 0)) continue;
    const vec3 c = z.dead ? z.sk.j[J_CHEST] : z.p + vec3{0, tall(z) * .55f, 0};
    const float L = std::max(0.f, len(c - p) - .25f * z.scale);
    if (L > r) continue;
    float f = 1 - powf(L / r, 1.4f);
    if (!clearLine(p + vec3{0, .15f, 0}, c, .2f)) f *= .3f;
    const vec3 d = norm(c - p + vec3{0, .45f, 0});
    if (z.dead) {  // bodies that lie about: space.blast throws them, but close ones come apart
      if (f > .72f && dmg > 60 && z.rag >= 0) {
        const int g = z.rag;
        zedBurst(z, d, 1 + push * .1f);
        ragDrop(rag[g], false);
        z.on = false;
      }
      continue;
    }
    ZHit h;
    h.z = i, h.p = c, h.n = -d, h.part = ZP_CHEST;
    const float did = dmg * f;
    z.awake = true, m.knows = me.p, m.lost = 0;
    if (z.plate) m.steel[ZP_CHEST] -= did * .6f, m.steel[ZP_HEAD] -= did * .3f, m.steel[ZP_ARML] -= did, fxSparks(c, -d, 3);
    for (int k = ZP_HEAD; k < ZP_LEGL; k++)
      if ((z.plate >> k & 1) && m.steel[k] <= 0) dropPlate(z, k), zedWound(z, c, d, 1, arm);
    z.hp -= did * (z.kind == Z_BOSS ? .55f : z.plate ? .6f : 1);
    const bool dies = z.hp <= 0;
    if (z.kind != Z_BOSS && z.kind != Z_BRUTE && f > .4f && (dies || f > .6f))  // what hangs loose goes first
      for (int k = ZP_ARML; k <= ZP_LEGR; k++)
        if (!(z.gone >> k & 1) && rnd.chance((f - .3f) * (dies ? .75f : .3f))) {
          zedGib(z, (Part)k, d, 1 + push * .12f * f);
          z.gone |= (uint8_t)(1 << k);
          if (k >= ZP_LEGL && !dies) onBelly(i);
        }
    fxBlood(c, d, 1 + 2 * f);
    if (dies) {
      const bool bits = f > .62f && dmg > 90 && z.kind != Z_BOSS && z.hp < -.35f * z.maxHp;
      die(i, arm, ZP_CHEST, c, d * (push * (.4f + .6f * f) * STRAIN[z.kind].mass * std::min(1.f, .5f + f)), bits);
      if (arm == AR_RPG && rnd.chance(.4f)) z.burn = rnd.r(2, 6);
      continue;
    }
    if (arm == AR_RPG && f > .25f && z.kind != Z_BOSS && rnd.chance(.45f)) z.burn = rnd.r(3, 6);
    const float v = push * f * 75 / STRAIN[z.kind].mass;
    if (m.plan == PL_CLIMB || m.plan == PL_CRAWLOUT) continue;
    if (v > 2.2f && z.kind != Z_BOSS) floorHim(i, d * std::min(v, 9.f), rnd.r(.4f, 1.3f));
    else if (v > .8f) reel(i, d, std::min(v, 2.f), .8f);
  }
  const float L = len(me.p + vec3{0, .9f, 0} - p);
  if (pack.grabber >= 0 && L < r) me.grab = 0;
}

int hordeSaw(vec3 o, vec3 d, float reach, float dmg) {
  int n = 0;
  for (int i = 0; i < ZMAX; i++) {
    Zed &z = zed[i];
    Mind &m = mind[i];
    if (!z.on || (z.dead && (m.fresh || z.rag < 0))) continue;
    const vec3 c = (z.sk.j[J_PELVIS] + z.sk.j[J_CHEST]) * .5f;
    if (len(c - o) > reach + 1.3f * z.scale) continue;
    Bone b[20];
    ZHit h;
    float best = .13f;  // how thick the bar is
    static const float SIDE[] = {0, .25f, .52f, .80f, -.30f};
    const vec3 left = norm(cross(vec3{0, 1, 0}, d));
    for (int k = 0, e = bonesOf(z, b) * 5; k < e; k++) {  // the closest the chain gets to each bone while he swings it from side to side, more to the left, where the bar sticks out
      const Bone &B = b[k / 5];
      const vec3 u = norm(d + left * SIDE[k % 5]) * reach, v = B.b - B.a, w = o - B.a;
      const float a = dot(u, u), bb = dot(u, v), cc = std::max(1e-6f, dot(v, v)), dd = dot(u, w), ee = dot(v, w), D = a * cc - bb * bb;
      float s = D > 1e-7f ? sat((bb * ee - cc * dd) / D) : .5f;
      const float t = sat((bb * s + ee) / cc);
      s = sat((bb * t - dd) / std::max(1e-6f, a));
      const vec3 p = o + u * s, q = B.a + v * t;
      const float L = len(p - q) - B.r + (B.part == ZP_ARML || B.part == ZP_ARMR ? .07f : 0);  // through the arms he holds out, not at them
      if (L < best) best = L, h.z = i, h.part = B.part, h.p = q + norm(p - q) * (B.r * .7f), h.n = norm(p - q), h.t = s * reach;
    }
    if (h.z < 0) continue;
    n++;
    m.spray -= 1 / 120.f;
    const vec3 side = norm(cross(d, vec3{0, 1, 0}));
    if (m.spray <= 0) m.spray = .045f, fxBlood(h.p, norm(side * rnd.r(-.6f, .6f) + vec3{0, rnd.r(.3f, 1.2f), 0} - d * .5f), rnd.r(.8f, 1.8f));
    if (z.dead) {
      z.cut[h.part] += dmg * .02f;
      if (z.cut[h.part] >= 1) corpse(i, h, dmg, d * 30.f, AR_SAW);
      continue;
    }
    m.held = .12f;  // stuck on the bar: he goes nowhere while it runs
    z.flinch = .8f, z.flinchD = norm(side * sinf(run.t * 60) + d * .4f);
    if (z.kind != Z_BOSS && z.kind != Z_BRUTE && m.plan != PL_REEL && m.plan != PL_CLIMB && m.plan != PL_DOWN) reel(i, d, .3f, .5f);
    hordeHurt(h, dmg, d * 12.f, AR_SAW);
  }
  return n;
}

int hordeArc(vec3 o, vec3 d, float reach, float dmg, vec3 *chain, int most) {
  if (most < 2) return 0;
  int n = 0, at = -1;
  chain[n++] = o;
  ZHit h;
  bool struck[ZMAX] = {};
  phys::Hit w;
  const float wall = space.ray(o, d, reach, phys::ON_STATIC | phys::ON_MOVER, w, me.body) ? w.t : reach;
  if (hordeRay(o, d, wall, h) && !zed[h.z].dead) at = h.z;
  else {  // it finds its own way to whoever is nearly in line
    float best = 1e9f;
    for (int i = 0; i < ZMAX; i++) {
      if (!zed[i].on || zed[i].dead) continue;
      const vec3 e = zed[i].sk.j[J_CHEST] - o;
      const float L = len(e), off = acosf(clampf(dot(e, d) / std::max(.01f, L), -1, 1));
      if (L < reach && off < .22f && off * 12 + L * .2f < best && clearLine(o, zed[i].sk.j[J_CHEST])) best = off * 12 + L * .2f, at = i;
    }
  }
  if (at < 0) {
    chain[n++] = o + d * wall;
    return n;
  }
  for (int hop = 0; at >= 0 && hop < 7 && n < most; hop++) {
    const vec3 p = !hop && h.z == at ? h.p : zed[at].sk.j[J_CHEST];
    const vec3 to = norm(p - chain[n - 1]);
    struck[at] = true;
    chain[n++] = p;
    ZHit q;
    q.z = at, q.p = h.z == at ? h.p : p, q.part = h.z == at ? h.part : ZP_CHEST, q.n = -to;
    const uint32_t id = zed[at].id;
    hordeHurt(q, dmg, to * 70.f, AR_RAIL);
    if (zed[at].on && zed[at].id == id && !zed[at].dead) {
      if (mind[at].plan != PL_CLIMB && mind[at].plan != PL_DOWN && zed[at].kind != Z_BOSS) goPlan(at, PL_ZAP), doing(zed[at], Zed::STAGGER, .8f), mind[at].zap = .8f;
    } else if (zed[at].on) mind[at].push += rnd.dir() * 60.f + vec3{0, 120, 0};
    dmg *= .82f;
    int next = -1;
    float best = 5.2f;
    for (int i = 0; i < ZMAX; i++) {
      if (!zed[i].on || zed[i].dead || struck[i]) continue;
      const float L = len(zed[i].sk.j[J_CHEST] - p);
      if (L < best && clearLine(p, zed[i].sk.j[J_CHEST])) best = L, next = i;
    }
    at = next;
  }
  return n;
}

// ---- blows ----
static void hitMe(int i, float dmg, float shove, float up = 0) {
  const Zed &z = zed[i];
  const vec3 d = norm(flat(me.p - z.p));
  pack.hits[z.kind]++;
  hurtMe(dmg, z.p + vec3{0, 1.2f, 0}, z.kind);
  me.v += d * shove + vec3{0, up, 0};
}
static bool inReach(const Zed &z, float reach, float half = .9f) {
  const vec3 e = me.p - z.p;
  const float L = len(flat(e));
  return L < reach + .22f && e.y < 1.5f && e.y > -1.9f && (L < .5f || fabsf(wrapPi(atan2f(e.z, e.x) - z.yaw)) < half);
}
static void hordeShove(vec3 p, vec3 d, float r, float dmg, float v, int but) {  // a big one does not look where he is going
  for (int k = 0; k < ZMAX; k++) {
    Zed &o = zed[k];
    if (k == but || !o.on || o.dead || o.kind == Z_BOSS || len(flat(o.p - p)) > r || fabsf(o.p.y - p.y) > 1.4f || mind[k].plan == PL_DOWN) continue;
    const vec3 a = norm(norm(flat(o.p - p)) + d * .8f);
    floorHim(k, a * (v * 75 / STRAIN[o.kind].mass) + vec3{0, 2.2f, 0}, rnd.r(.4f, 1));
    ZHit h;
    h.z = k, h.p = o.sk.j[J_CHEST], h.n = -a;
    hordeHurt(h, dmg, a * 120.f, -1);
  }
}
static void slam(int i, float r, float dmg, float tiles) {  // both fists into the floor
  Zed &z = zed[i];
  const vec3 f = z.p + yawDir(z.yaw) * (1.1f * z.scale);
  const float L = len(flat(me.p - f));
  stationBlast(f + vec3{0, .1f, 0}, r * .55f, tiles);
  fxTile(f, {0, 1, 0}, {.62f, .6f, .56f}, 3);
  for (int k = 0; k < 6; k++) fxDust(f + vec3{0, .15f, 0}, yawDir(k * TAU / 6) * 2.6f + vec3{0, .5f, 0}, {.5f, .48f, .44f}, .5f, 1.1f);
  me.shake = std::max(me.shake, sat(1.1f - L * .08f));
  if (L < r && fabsf(me.p.y - z.p.y) < 1.2f && me.ground) hitMe(i, dmg * (1 - .5f * L / r), 4.5f, 2.6f);
  hordeShove(f, yawDir(z.yaw), r * .7f, 18, 4, i);
}
static void goOff(int i) {  // the gasbag, or what he was
  Zed &z = zed[i];
  const vec3 p = z.p + vec3{0, .95f, 0};
  const bool was = z.dead;
  const int r = z.rag;
  if (!was) {
    z.fuse = -1;
    die(i, -1, ZP_BELLY, p, {}, true);
  }
  z.fuse = -1, mind[i].fresh = false;
  zedBurst(z, {0, 1, 0}, 2.2f);
  if (r >= 0) ragDrop(rag[r], false);
  if (z.body) space.remove(z.body), z.body = 0;
  z.on = false;
  fxBlood(p, {0, 1, 0}, 5);
  fxAcid(p, {0, 1, 0}, 3);
  for (int k = 0; k < 4; k++) fxDecal(k ? DC_BLOOD : DC_ACID, {p.x + rnd.r(-1.4f, 1.4f), floorAt(p) + .01f, p.z + rnd.r(-1.4f, 1.4f)}, {0, 1, 0}, rnd.r(.5f, 1.2f));
  me.shake = std::max(me.shake, sat(1.2f - len(me.p - p) * .11f));
  const float L = len(me.p + vec3{0, .9f, 0} - p);
  if (L < 3.6f && clearLine(p, me.p + vec3{0, 1, 0})) hurtMe(46 * (1 - L / 3.6f) + 4, p, Z_BURSTER), me.v += norm(flat(me.p - p)) * (6 * (1 - L / 3.6f));
  space.blast(p, 3.6f, 160);
  stationBlast(p, 2.3f, .45f);
  trainBlast(p, 2.3f, .45f);
  hordeBlast(p, 3.6f, 150, 8.5f, -1);
}
static void throwGlob(int i, bool spark, float wide) {
  const Zed &z = zed[i];
  Spat *g = &spat[0];
  for (auto &q : spat)
    if (!q.on) {
      g = &q;
      break;
    }
  const vec3 from = z.sk.j[J_HEAD] + yawDir(z.yaw) * .28f;
  vec3 to = me.p + vec3{0, spark ? 1.f : 1.15f, 0};
  const float L = len(to - from), v = spark ? 8.5f + z.stage : 10.5f, t = L / v;
  to += flat(me.v) * (t * rnd.r(.2f, .75f)) + rnd.dir() * (.03f * L);
  vec3 d = (to - from) / std::max(t, .05f);
  if (wide != 0) d = qrot(qaxis({0, 1, 0}, wide), d);
  *g = Spat();
  g->on = true, g->spark = spark, g->p = from, g->v = d + vec3{0, spark ? 0 : 4.6f * t, 0}, g->by = i;
  if (!spark) fxAcid(from, norm(d), 1);
}
static void globTick(float dt) {
  for (auto &g : spat) {
    if (!g.on) continue;
    g.t += dt;
    if (!g.spark) g.v.y -= 9.2f * dt;
    else {  // the spark bends after him, not very well
      const vec3 to = norm(me.p + vec3{0, 1, 0} - g.p) * len(g.v);
      if (g.t < 1.6f) g.v = damp(g.v, to, .55f, dt);
      if (pack.beat % 9 == 0) {
        const vec3 arc[3] = {g.p, g.p + rnd.dir() * .35f, g.p + rnd.dir() * .8f};
        fxArc(arc, 3), fxSparks(g.p, rnd.dir(), .5f);
      }
    }
    const vec3 st = g.v * dt;
    const float L = len(st);
    phys::Hit h;
    const vec3 a = me.p + vec3{0, .25f, 0}, b = me.p + vec3{0, me.eyeH, 0}, c = a + (b - a) * sat(dot(g.p - a, b - a) / dot(b - a, b - a));
    const bool him = len(c - g.p) < (g.spark ? .7f : .38f), wall = !him && space.ray(g.p, st / std::max(L, 1e-4f), L + .03f, phys::ON_SOLID, h);
    if (!g.spark && pack.beat % 4 == 0) fxAcid(g.p, g.v * .1f, .25f);
    if (!him && !wall && g.t < 5) {
      g.p += st;
      continue;
    }
    g.on = false;
    if (g.spark) {
      fxSparks(g.p, wall ? h.n : vec3{0, 1, 0}, 4);
      if (him) hurtMe(16, g.p, Z_BOSS), pack.hits[Z_BOSS]++, me.shake = std::max(me.shake, .5f);
      continue;
    }
    if (him) hurtMe(13, g.p, Z_SPITTER), pack.hits[Z_SPITTER]++;
    const vec3 n = wall ? h.n : vec3{0, 1, 0};
    fxAcid(g.p, n, 2);
    if (wall) fxDecal(DC_ACID, h.p + n * .01f, n, rnd.r(.6f, .9f));
    Pool *q = &acid[0];
    for (auto &o : acid)
      if (o.t < q->t) q = &o;
    *q = Pool();
    q->p = {g.p.x, floorAt(g.p), g.p.z}, q->r = .95f, q->t = 5;
  }
  for (auto &q : acid) {
    if (q.t <= 0) continue;
    q.t -= dt;
    if (pack.beat % 24 == 0) fxAcid(q.p + vec3{rnd.r(-.5f, .5f), .03f, rnd.r(-.5f, .5f)}, {0, 1, 0}, .2f);
    if (pack.beat % 48 == 0 && me.ground && len(me.p - q.p) < q.r) hurtMe(4, q.p, Z_SPITTER);
  }
  for (auto &f : flung) {
    if (!f.id) continue;
    f.t += dt;
    const phys::Body b = space.get(f.id);
    const float v = len(b.v);
    if (!b.on || f.t > 2.5f || (f.t > .3f && v < 2.5f)) {
      f = Flung();
      continue;
    }
    if (f.t > .08f && len(me.p + vec3{0, .9f, 0} - b.p) < 1.05f && v > 4) {
      hurtMe(22, b.p, Z_BRUTE), me.shake = 1, me.v += flat(norm(b.v)) * 5.f;
      f = Flung();
      continue;
    }
    if (f.t > .12f) hordeShove(b.p - vec3{0, .8f, 0}, norm(flat(b.v)), .75f, 25, 4, f.by);
  }
}

// ---- getting about ----
static void drive(int i, vec3 want, float dt, float grip = 7) {
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (!okay(want)) want = {};
  if (m.ground) m.vel = damp(m.vel, flat(want), grip, dt);
  z.knock = damp(z.knock, {}, m.ground ? 4.5f : .5f, dt);
  if (len(z.knock) < .02f) z.knock = {};
  m.vy = m.ground && m.vy <= 0 ? -1.6f : std::max(-16.f, m.vy - 14 * dt);
  const phys::Walk w = space.walk(z.body, {m.vel.x + z.knock.x + m.carry.x, m.vy, m.vel.z + z.knock.z + m.carry.z}, dt);
  m.carry = {};
  if (!okay(w.p)) {
    space.place(z.body, z.p);
    m.vel = z.knock = {}, m.p0 = m.p1 = z.p;
    return;
  }
  m.p0 = z.p, m.p1 = w.p;
  if (len(m.p1 - m.p0) > 1.5f) m.p0 = m.p1;
  z.v = damp(z.v, (m.p1 - m.p0) / dt, 18, dt);
  if (w.ground && !m.ground && m.vy < -4.6f && m.plan != PL_DROP && m.plan != PL_LEAP && m.plan != PL_DOWN) {  // off the edge and flat on his face
    const float v = -m.vy;
    m.ground = true, m.vy = 0;
    floorHim(i, m.vel + vec3{0, .1f, 0}, rnd.r(.2f, .9f));
    if (v > 6) z.hp -= 5;
  }
  if (w.ground && m.vy <= 0) m.vy = 0;
  m.ground = w.ground;
  m.rides = w.ground && w.onUser == U_TRAIN;
  if (w.ground && w.on && w.onUser == U_PROP && w.p.y > floorAt(w.p) + .25f) {  // furniture is not for standing on: it goes out from under him, and he goes on
    const vec3 d = len(m.vel) > .2f ? norm(m.vel) : yawDir(z.yaw);
    if (len(z.knock) < 2) z.knock += d * (16.f * dt);
    space.push(w.on, d * (-30.f * dt * STRAIN[z.kind].mass / 75), w.p);
  }
}
static vec3 dodge(const Zed &z, vec3 way, float r) {  // feel ahead: when something stands there, try either side
  phys::Hit h;
  const vec3 o = z.p + vec3{0, .55f, 0};
  if (!space.ray(o, way, r, phys::ON_STATIC | phys::ON_MOVER, h)) return way;
  const float s = mind[&z - zed].orbit;
  for (float a : {.7f, -.7f, 1.35f, -1.35f, 2.1f, -2.1f}) {
    const vec3 q = qrot(qaxis({0, 1, 0}, a * s), way);
    if (!space.ray(o, q, r, phys::ON_STATIC | phys::ON_MOVER, h)) return q;
  }
  return -way;
}
static vec3 crowd(int i) {  // elbow room
  const Zed &z = zed[i];
  vec3 s;
  for (int k = 0; k < ZMAX; k++) {
    if (k == i || !zed[k].on || zed[k].dead) continue;
    const vec3 e = flat(z.p - zed[k].p);
    const float need = (bodyR(z) + bodyR(zed[k])) * 1.55f + (mind[k].plan == PL_STRIKE ? .25f : 0), L = len(e);
    if (L >= need || fabsf(z.p.y - zed[k].p.y) > 1.2f) continue;
    s += (L > .02f ? e / L : yawDir((float)i)) * ((need - L) / need * (zed[k].kind == Z_BRUTE || zed[k].kind == Z_BOSS ? 2.2f : 1.3f));
  }
  return s;
}
static void climb(int i) {
  Zed &z = zed[i];
  Mind &m = mind[i];
  goPlan(i, PL_CLIMB);
  m.from = {z.p.x, z.p.y, EDGE_Z + bodyR(z) + .10f}, m.to = {z.p.x, 0, EDGE_Z - .85f};
  m.face = -PI / 2, z.yaw = m.face;
  z.knock = m.vel = {};
  doing(z, Zed::CLIMB, (z.kind == Z_RUNNER ? .85f : z.kind == Z_BRUTE || z.kind == Z_BOSS ? 1.5f : 1.75f) * rnd.r(.9f, 1.2f));
}
static bool inWreck(vec3 p) { return deadDoors() > 0 && p.y > -.7f && p.z > FAR_TRACK_Z - CAR_W * .5f + .12f && p.z < FAR_TRACK_Z + CAR_W * .5f; }
static vec3 steer(int i, vec3 goal, float r) {  // which way to walk, between the levels too
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (inWreck(z.p)) {  // still in the dead train: along the aisle to a door that is open, and out
    vec3 door = deadDoor(0);
    for (int k = 1; k < deadDoors(); k++)
      if (fabsf(deadDoor(k).x - z.p.x) < fabsf(door.x - z.p.x)) door = deadDoor(k);
    const float dx = door.x - z.p.x;
    if (fabsf(dx) < .35f) {
      if (z.p.z > door.z + .35f) return norm(vec3{dx * 2.5f, 0, -1});
      goPlan(i, PL_CRAWLOUT);  // the leaves are jammed half open: he squeezes through and falls out on the track
      m.from = z.p, m.to = {door.x, BED_Y + .25f, FAR_TRACK_Z - CAR_W * .5f - .37f};
      m.face = z.yaw = -PI / 2;
      doing(z, m.crawl ? Zed::CRAWL : Zed::WALK, .85f);
      return {};
    }
    const float aisle = FAR_TRACK_Z - .35f - z.p.z;
    return norm(vec3{sgn(dx), 0, clampf(aisle * 3, -1.5f, 1.5f)});
  }
  if (deadDoors() > 0 && m.ground && z.p.y > -.95f && z.p.z > MID_Z - .1f && z.p.z < FAR_TRACK_Z - CAR_W * .5f + .13f) {  // on the wreck's running board: hop off
    m.vy = 2.4f, m.ground = false, m.vel = {m.orbit * .8f, 0, -1.6f};
    return {m.orbit * .5f, 0, -.8f};
  }
  if (z.p.z < BACK_Z + .22f && z.p.z > BACK_Z - 2 && fabsf(z.p.y) < 1 && goal.z > BACK_Z) {  // still in the wall: out by the middle of the hole, the rubble at its edges holds him up
    const float dx = stationHole(z.p) - z.p.x;
    return norm(vec3{clampf(dx * 4, -1.5f, 1.5f), 0, fabsf(dx) > .3f && z.p.z < BACK_Z - .45f ? .25f : 1});
  }
  const bool low = z.p.y < -.55f, goalLow = goal.y < -.55f;
  if (low && !goalLow) {
    if (z.p.z < EDGE_Z + .75f && z.p.z > EDGE_Z - .1f && m.ground && fabsf(z.p.x) < PLAT_X - .4f) {
      phys::Hit h;
      const vec3 top{z.p.x, .7f, EDGE_Z + .3f};
      if (!space.ray(top, {0, 0, -1}, .95f, phys::ON_SOLID, h)) {
        climb(i);
        return {};
      }
      return {m.orbit, 0, 0};
    }
    const float x = clampf(lerpM(z.p.x, goal.x, sat((8 - fabsf(z.p.z - EDGE_Z)) * .1f)), -PLAT_X + 1, PLAT_X - 1);
    return dodge(z, norm(vec3{x - z.p.x, 0, EDGE_Z + .3f - z.p.z}), .8f);
  }
  if (!low && goalLow) {
    if (z.p.z > EDGE_Z - 1.3f) return dodge(z, norm(vec3{clampf(goal.x - z.p.x, -1, 1), 0, 1.2f}), .7f);
    return flow(z.p, {goal.x, 0, EDGE_Z - .7f}, r);
  }
  if (low) {
    vec3 w = flat(goal - z.p);
    if (!m.dumb && fabsf(z.p.z - RAIL3_Z) < .55f && fabsf(w.z) < .6f) w.z += z.p.z < RAIL3_Z ? -1.f : 1.f;
    return dodge(z, norm(w), .8f);
  }
  const vec3 e = flat(goal - z.p);
  if (len(e) < 5 && m.sees) return dodge(z, norm(e), .7f);
  return flow(z.p, goal, r);
}
static bool inWall(vec3 p) { return p.y > -.6f && p.y < 1 && p.z < BACK_Z - .05f && fabsf(p.x) < PLAT_X && !(p.x > stn::HALL_X0 && p.x < stn::HALL_X1); }  // in one of the rooms behind the wall
static bool shut(vec3 p) {  // can he be put here
  phys::Hit h;
  if (inWall(p)) return true;
  if (deadDoors() > 0 && p.z > FAR_TRACK_Z - CAR_W * .5f - .3f) return true;
  return !walkable(p, .3f) || space.ray(p + vec3{0, .3f, 0}, {0, 1, 0}, 1.2f, phys::ON_STATIC | phys::ON_MOVER, h);
}
static void setDown(int i, vec3 p) {
  Zed &z = zed[i];
  Mind &m = mind[i];
  space.place(z.body, p);
  z.p = m.p0 = m.p1 = m.mark = p;
  m.vel = z.knock = z.v = {}, m.vy = 0;
}

// ---- making them ----
void hordeOpen() {
  for (auto &g : rag) g = Rag();
  for (auto &z : zed) z = Zed();
  for (auto &m : mind) m = Mind();
  for (auto &g : spat) g = Spat();
  for (auto &q : acid) q = Pool();
  for (auto &f : flung) f = Flung();
  const uint32_t ids = pack.ids;
  pack = {};
  pack.ids = ids, pack.grabber = -1, pack.rush = true, pack.len = 14, pack.most = 3;
  me.grab = 0;
}
void hordeShift(int i, vec3 d) {
  Zed &z = zed[i];
  Mind &m = mind[i];
  z.p += d;
  for (vec3 *q : {&m.p0, &m.p1, &m.mark, &m.knows, &m.from, &m.to}) *q += d;
  for (vec3 &j : z.sk.j) j += d;
  for (vec3 &j : z.was.j) j += d;
  if (!z.dead) space.place(z.body, z.p);
}
void hordeKeep() {
  static Zed z0[ZMAX];
  static Mind m0[ZMAX];
  std::copy(zed, zed + ZMAX, z0), std::copy(mind, mind + ZMAX, m0);
  hordeOpen();
  for (int i = 0; i < ZMAX; i++) {
    const bool in = aboard(z0[i].p), through = m0[i].plan == PL_CRAWLOUT && aboard(m0[i].to);
    if (!z0[i].on || z0[i].dead || (!in && !through)) continue;
    zed[i] = z0[i], mind[i] = m0[i];
    Zed &z = zed[i];
    Mind &m = mind[i];
    z.body = space.walker(z.p, STRAIN[z.kind].r * z.scale, STRAIN[z.kind].h * z.scale, U_ZED, i);
    if (m.crawl) space.stature(z.body, .52f);
    m.token = m.hit = false;
    m.p0 = m.p1 = m.mark = z.p;
    if (!through) m.plan = PL_HUNT, z.act = m.crawl ? Zed::CRAWL : Zed::WALK, z.actT = 0, z.actD = 1;
  }
}
static int freeSlot() {
  int best = -1;
  float old = -1;
  for (int i = 0; i < ZMAX; i++) {
    if (!zed[i].on) return i;
    if (!zed[i].dead || mind[i].fresh || zed[i].fuse >= 0) continue;
    const vec3 e = zed[i].sk.j[J_PELVIS] - me.eye();
    const float s = zed[i].deadT + (dot(norm(e), me.look()) < .4f ? 60 : 0) + len(e);
    if (s > old) old = s, best = i;
  }
  if (best >= 0) {
    if (zed[best].rag >= 0) ragDrop(rag[zed[best].rag], false);
    zed[best].on = false;
  }
  return best;
}
static int hordeMake(int kind, float hp, float speed, vec3 p, float yaw) {
  const int i = freeSlot();
  if (i < 0) return -1;
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (z.body) space.remove(z.body);
  z = Zed();
  m = Mind();
  const Strain &b = STRAIN[kind];
  z.on = true, z.kind = kind, z.id = ++pack.ids, z.seed = rnd.next();
  Rng own(z.seed);
  z.hp = z.maxHp = b.hp * hp;
  z.speed = b.walk * speed * own.r(.82f, 1.22f);
  z.p = p, z.yaw = m.face = yaw;
  m.p0 = m.p1 = m.mark = p, m.knows = me.p, m.poise = b.poise, m.orbit = own.chance(.5f) ? 1.f : -1.f, m.seedPh = own.r(0, TAU), m.dumb = own.chance(.07f);
  m.rest = own.r(0, .8f), m.trick = own.r(1.5f, 4);
  z.phase = own.r(0, TAU);
  if (kind == Z_ARMOR) {
    z.plate = 1 << ZP_HEAD | 1 << ZP_CHEST | 1 << ZP_ARML;
    m.steel[ZP_HEAD] = 70, m.steel[ZP_CHEST] = 130, m.steel[ZP_ARML] = 110;
  }
  zedLook(z);  // first how big he is, then the body that walks about
  z.body = space.walker(p, b.r * z.scale, b.h * z.scale, U_ZED, i);
  if (kind == Z_CRAWLER) onBelly(i);
  doing(z, m.crawl ? Zed::CRAWL : Zed::WALK, 1);
  return i;
}
static bool comeIn(int i, vec3 p, float yaw) {  // from a place that spawnAt() has chosen: down out of the vent, through the hole, or simply on foot
  Zed &z = zed[i];
  Mind &m = mind[i];
  const float f = floorAt(p);
  if (p.y > f + 1.2f) {  // out of a vent
    m.plan = PL_DROP;
    doing(z, Zed::FALL, 1.1f);
  } else if (inWall(p) || (p.y > -.5f && !walkable(p, .25f))) {  // out of a hole in the wall, all the way: nobody has to find the way through it by himself
    vec3 q = p;
    if (inWall(p)) q.z = BACK_Z + .65f;
    for (int k = 0; k < 12 && !walkable(q, .3f); k++) q += yawDir(yaw) * .2f;
    m.plan = PL_CRAWLOUT, m.from = p, m.to = {q.x, floorAt(q), q.z};
    doing(z, Zed::RISE, rnd.r(1.3f, 1.9f) * (z.kind == Z_RUNNER ? .6f : 1));
  } else
    return false;
  return true;
}
int hordeSpawn(int kind, float hp, float speed) {
  if (kind < 0 || kind >= Z_N) return -1;
  float yaw = 0;
  vec3 out;
  if (const int b = kind == Z_BOSS ? stationWeak(out) : -1; b >= 0) {  // the conductor does not slip in: he knocks, three times, and then there is no wall
    const int i = hordeMake(kind, hp, speed, {out.x, 0, BACK_Z - 1.0f}, PI / 2);
    if (i < 0) return -1;
    Mind &m = mind[i];
    m.plan = PL_CRAWLOUT, m.hole = b, m.from = zed[i].p, m.to = out;
    doing(zed[i], Zed::RISE, 1.6f);
    zed[i].actT = -2.7f;
    zedPose(zed[i], 0), zedPose(zed[i], 0);
    return i;
  }
  const vec3 p = spawnAt(kind, me.p, yaw);
  const int i = hordeMake(kind, hp, speed, p, yaw);
  if (i < 0) return -1;
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (!comeIn(i, p, yaw) && p.y > -.5f && kind != Z_RUNNER && kind != Z_BOSS && kind != Z_BRUTE && rnd.chance(.3f)) {  // one of the bodies on the floor is not dead, or not only
    m.plan = PL_SLEEP, z.awake = false;
    doing(z, Zed::FALL, 1);
    z.actT = 60;
    m.trick = rnd.r(1.5f, 7);
  }
  zedPose(z, 0);
  zedPose(z, 0);
  return i;
}
int hordeGuest(int kind, vec3 from, vec3 to) {
  const vec3 d = to - from;
  const int i = hordeMake(kind, 1, 1, from, atan2f(d.z, d.x));
  if (i < 0) return -1;
  mind[i].plan = PL_CRAWLOUT, mind[i].from = from, mind[i].to = to;
  doing(zed[i], Zed::RISE, 1.25f);
  zedPose(zed[i], 0);
  zedPose(zed[i], 0);
  return i;
}
static void hordeFetch(int i) {  // nobody can get at him where he is: he comes in again by another way
  Zed &z = zed[i];
  float yaw = 0;
  const vec3 p = spawnAt(z.kind, me.p, yaw);
  goPlan(i, PL_HUNT);
  setDown(i, p);
  z.yaw = mind[i].face = yaw, z.awake = true;
  mind[i].still = mind[i].lost = 0, mind[i].knows = me.p;
  doing(z, mind[i].crawl ? Zed::CRAWL : Zed::WALK, 1);
  comeIn(i, p, yaw);
}
static bool hordeSeen(int i) { return clearLine(me.eye(), zed[i].sk.j[J_CHEST], .35f); }
int hordeAlive() {
  int n = 0;
  for (auto &z : zed) n += z.on && !z.dead;
  return n;
}

// ---- making up their minds ----
static void strike(int i, Zed::Act a, float wind, int side) {
  pack.blows[zed[i].kind]++;
  goPlan(i, PL_STRIKE);
  mind[i].token = true;
  doing(zed[i], a, wind * 2);
  zed[i].side = (uint8_t)side;
}
static void done(int i, float more = 0) {
  const float r = STRAIN[zed[i].kind].rest;
  goPlan(i, PL_HUNT);
  mind[i].rest = r * rnd.r(.8f, 1.4f) * (pack.rush ? .85f : 1.3f) + more;
  keep(zed[i], mind[i].crawl ? Zed::CRAWL : Zed::WALK);
}
static void attack(int i, float L) {  // he has a turn: which blow
  Zed &z = zed[i];
  Mind &m = mind[i];
  const Strain &b = STRAIN[z.kind];
  const bool noL = z.gone >> ZP_ARML & 1, noR = z.gone >> ZP_ARMR & 1;
  int side = rnd.i(2);
  if (noL) side = 1;
  if (noR) side = 0;
  const float slow = m.fury > 0 || z.stage ? .8f : 1.f;
  if (m.crawl || (noL && noR)) return strike(i, Zed::BITE, b.wind * slow, side);
  switch (z.kind) {
    case Z_BRUTE: return strike(i, rnd.chance(.45f) ? Zed::SLAM : Zed::SWIPE, b.wind * (z.act == Zed::RUN_ ? .8f : 1), 2);
    case Z_BOSS: return strike(i, rnd.chance(.3f + .2f * z.stage) ? Zed::SLAM : Zed::SWIPE, b.wind * (1 - .17f * z.stage), 1);
    default: break;
  }
  if (z.kind != Z_RUNNER && pack.grabber < 0 && L < 1.25f && !noL && !noR && me.hp > 20 && rnd.chance(.3f)) {
    goPlan(i, PL_GRAB);
    m.token = true, m.idle = 0;
    doing(z, Zed::BITE, b.wind * 2.2f);
    z.side = 2;
    return;
  }
  strike(i, rnd.chance(.25f) ? Zed::BITE : Zed::SWIPE, b.wind * slow * rnd.r(.9f, 1.15f), side);
}
static bool takeTurn(int i) {
  if (pack.used >= pack.most) return false;
  mind[i].token = true;
  pack.used++;
  return true;
}
static uint32_t findProp(const Zed &z, vec3 &at) {
  uint32_t id[12];
  const int n = space.touch(z.p + vec3{0, .6f, 0}, 3.6f, phys::ON_PROP, id, 12);
  uint32_t got = 0;
  float best = 1e9f;
  for (int k = 0; k < n; k++) {
    const phys::Body b = space.get(id[k]);
    bool taken = !b.on || fabsf(b.p.y - z.p.y) > 1.6f;
    for (auto &f : flung) taken |= f.id == id[k];
    for (auto &m : mind) taken |= m.prop == id[k];
    if (!taken && len(b.p - z.p) < best) best = len(b.p - z.p), got = id[k], at = b.p;
  }
  return got;
}
static void think(int i, float dt) {
  Zed &z = zed[i];
  Mind &m = mind[i];
  const Strain &b = STRAIN[z.kind];
  const vec3 e = me.p - z.p;
  const float L = len(flat(e)), bear = L > .05f ? atan2f(e.z, e.x) : z.yaw;
  const bool level = fabsf(e.y) < 1.35f;
  m.rest -= dt, m.trick -= dt, m.fury -= dt, m.asideT -= dt, m.held -= dt, m.tripT -= dt;
  m.poise = std::min(b.poise, m.poise + b.poise * .35f * dt);
  if ((pack.beat / 2 + i) % 10 == 0) {  // twelve times a second: can he see him, or has he heard something
    const bool ahead = fabsf(wrapPi(bear - z.yaw)) < 1.5f || L < 7;
    m.sees = L < 42 && ahead && clearLine(eyes(z), me.eye(), .2f);
    if (m.sees) m.knows = me.p, m.lost = 0;
    else m.lost += 10 * dt * 2;
  }
  if (m.lost > 14 || (m.lost > 5 && L < 9)) m.knows = me.p, m.lost = 2;  // they smell him in the end
  vec3 want;
  float turn = b.turn, pace = z.speed, grip = 7;
  if (m.fury > 0) pace *= 1.35f, z.stage = std::max(z.stage, (uint8_t)(z.kind == Z_BOSS ? z.stage : 1));
  else if (z.kind != Z_BOSS) z.stage = 0;
  if (z.kind == Z_BOSS) pace *= 1 + .28f * z.stage;
  const float slowT = m.held > 0 ? 0.f : 1.f;
  switch (m.plan) {
    case PL_SLEEP:
      z.actT = 60;
      drive(i, {}, dt);
      if ((m.trick -= dt) < 0 || (L < 3.2f && rnd.chance(.02f)) || z.awake) z.awake = true, goPlan(i, PL_GETUP), doing(z, Zed::GETUP, 1.7f), m.face = z.yaw;
      return;
    case PL_CRAWLOUT: return;  // hordeTick moves him
    case PL_CLIMB: return;
    case PL_DROP:
      drive(i, {}, dt);
      z.actT = std::min(z.actT, .3f);
      if (m.ground) {
        fxDust(z.p + vec3{0, .2f, 0}, {0, .5f, 0}, {.5f, .48f, .44f}, .8f, 1.4f);
        me.shake = std::max(me.shake, sat(.35f - L * .04f));
        m.plan = PL_DOWN;
        m.down = rnd.r(0, .3f);
      }
      return;
    case PL_DOWN:
      m.carry = zedCarry(z);
      drive(i, {}, dt, 3);
      if (z.actT >= z.actD) {
        if ((m.down -= dt) < 0 && m.ground) goPlan(i, PL_GETUP), doing(z, Zed::GETUP, z.kind == Z_RUNNER ? 1.1f : 1.5f), m.face = z.yaw;
      }
      return;
    case PL_GETUP:
      m.carry = zedCarry(z);
      m.face = z.actT < z.actD * .7f ? z.yaw : bear;  // nobody turns round on his back
      drive(i, {}, dt);
      if (z.actT >= z.actD) done(i, -.5f), m.rest = std::min(m.rest, .4f);
      return;
    case PL_REEL:
      drive(i, {}, dt, 5);
      if (z.actT >= z.actD) done(i, -.3f), m.rest = std::max(.25f, m.rest);
      return;
    case PL_ZAP:
      drive(i, {}, dt);
      z.flinch = .9f, z.flinchD = rnd.dir();
      if (z.actT >= z.actD) done(i);
      return;
    case PL_YELL:
      m.face = bear;
      drive(i, {}, dt);
      if (z.actT < z.actD) break;
      if (z.kind == Z_BRUTE || (z.kind == Z_BOSS && m.calls == 0)) {
        if (m.sees && level && L > 3.5f) {
          goPlan(i, PL_CHARGE);
          m.token = true;
          doing(z, Zed::RUN_, 2.6f);
          m.aim = norm(flat(me.p + me.v * .25f - z.p));
        } else done(i);
      } else {
        m.calls = 0;
        done(i);
      }
      return;
    case PL_CHARGE: {  // straight on; he can be sidestepped
      const vec3 to = norm(flat(e));
      if (dot(to, m.aim) > .2f) m.aim = norm(m.aim + (to - m.aim * dot(to, m.aim)) * (.85f * dt));
      m.face = atan2f(m.aim.z, m.aim.x);
      const float v = b.run * (.35f + .65f * smooth(0, .5f, z.actT));
      drive(i, m.aim * v, dt, 9);
      hordeShove(z.p + m.aim * .5f, m.aim, .95f * z.scale, 16, 5.5f, i);
      if (!m.hit && inReach(z, 1.25f, 1.1f) && level) {
        m.hit = true;
        hitMe(i, b.dmg * 1.15f, 9, 3.2f);
        me.shake = 1;
        done(i, 1);
        reel(i, m.aim, .5f, .5f);
        return;
      }
      phys::Hit h;
      if (space.ray(z.p + vec3{0, .9f, 0}, m.aim, .5f + z.scale * .45f + v * dt * 2, phys::ON_SOLID, h)) {
        const bool wall = h.layer == phys::STATIC;
        if (h.user == U_TRAIN) trainBlast(h.p, 1.2f, .5f);
        else stationBlast(h.p, 1.3f, .75f);
        fxTile(h.p, h.n, {.66f, .64f, .6f}, 3);
        me.shake = std::max(me.shake, sat(1 - L * .06f));
        phys::Hit again;
        if (wall && space.ray(z.p + vec3{0, .9f, 0}, m.aim, 1.3f, phys::ON_STATIC, again)) {  // it was the stronger one
          reel(i, -m.aim, 1.5f, 1.5f);
          m.rest = 1.5f, m.trick = rnd.r(5, 8);
          return;
        }
      }
      if (z.actT > z.actD || L > 24 || dot(to, m.aim) < -.35f || !m.ground) m.trick = rnd.r(4, 7), done(i);
      return;
    }
    case PL_LEAP: {
      drive(i, m.aim, dt, 1);
      if (!m.ground && !m.hit && len(me.p + vec3{0, .9f, 0} - (z.p + vec3{0, .9f, 0})) < .92f) m.hit = true, pack.caught++, hitMe(i, b.dmg * 1.5f, 4), me.shake = std::max(me.shake, .5f);
      if (z.actT > .15f && m.ground) {
        if (m.hit || rnd.chance(.6f)) done(i, .3f);
        else floorHim(i, m.aim * .5f, .3f);  // a face full of platform
        m.trick = rnd.r(3, 6);
      }
      return;
    }
    case PL_LIFT: {  // furniture
      const phys::Body p = space.get(m.prop);
      if (!m.prop || !p.on) return done(i);
      m.face = bear;
      drive(i, {}, dt);
      const float k = sat(z.actT / (z.actD * .42f));
      const vec3 hold = z.p + yawDir(z.yaw) * (.75f - .45f * k) + vec3{0, .4f + 1.95f * k * z.scale, 0};
      if (z.actT < z.actD * .5f) {
        space.gravityOf(m.prop, 0);
        space.speed(m.prop, (hold - p.p) * 9.f, {0, 0, 1.2f * k});
      } else {
        const vec3 to = me.p + vec3{0, 1, 0} + flat(me.v) * .35f - p.p;
        const float t = std::max(.25f, len(to) / 13);
        space.gravityOf(m.prop, 1);
        space.speed(m.prop, to / t + vec3{0, 4.9f * t, 0}, rnd.dir() * 4.f);
        for (auto &f : flung)
          if (!f.id) {
            f.id = m.prop, f.by = i, f.t = 0;
            break;
          }
        m.prop = 0;
        goPlan(i, PL_REEL);
        doing(z, Zed::SLAM, z.actD);
        z.actT = z.actD * .5f;
        m.trick = rnd.r(4, 8);
      }
      return;
    }
    case PL_FUSE:
      m.face = bear;
      z.swell = std::max(z.swell, sat(1 - z.fuse / 1.05f));
      drive(i, L > 1.1f ? norm(flat(e)) * pace * .7f : vec3(), dt);
      return;
    case PL_GRAB: {
      m.face = bear;
      if (!m.hit) {
        drive(i, L > .75f ? norm(flat(e)) * 2.4f : vec3(), dt, 10);
        if (z.actT >= z.actD * .5f) {
          if (!inReach(z, .95f, .8f) || !level || pack.grabber >= 0) return done(i);
          m.hit = true, pack.grabber = i, me.grab = 1;
          m.idle = 0;
        }
        return;
      }
      const vec3 at = me.p - norm(flat(e)) * .90f;  // an arm's length, or all he sees of him is hair
      drive(i, flat(at - z.p) * 8.f, dt, 20);
      if (z.actT >= z.actD) z.actT = z.actD * .35f, m.idle = 0;
      if (z.actT >= z.actD * .62f && !m.idle) m.idle = 1, hurtMe(b.dmg * .75f, z.p + vec3{0, 1.4f, 0}, z.kind), fxBlood(me.eye() + me.look() * .35f - vec3{0, .25f, 0}, -me.look(), .5f);
      if (me.grab <= 0 || L > 1.6f) {
        const vec3 away = -norm(flat(e));
        letGo(i);
        reel(i, away, 3.2f, .75f);
        m.rest = 2;
      }
      return;
    }
    case PL_STRIKE: {
      const float half = z.actD * .5f;
      const bool before = z.actT < half;
      const float sure = half * (z.kind == Z_RUNNER ? .45f : .72f);  // from then on he cannot change his mind
      if (z.actT < sure) m.face = bear;
      else m.face = z.yaw;
      vec3 step;
      const float in_ = b.reach * .62f;
      if (before && L > in_ && z.act != Zed::SPIT) step = yawDir(z.yaw) * (z.actT > half * .45f ? std::min(3.4f, 1.2f + pace) : pace * .5f);
      if (z.kind == Z_RUNNER && z.actT > sure) step = step * .25f;  // whoever steps aside now is not there any more
      drive(i, step * slowT, dt, 9);
      if (!before && !m.hit) {
        m.hit = true;
        if (z.act == Zed::SPIT) {
          if (z.kind == Z_BOSS) {
            for (int k = 0; k < 1 + z.stage; k++) throwGlob(i, true, (k - z.stage * .5f) * .3f);
          } else throwGlob(i, false, 0);
        } else if (z.act == Zed::SLAM) slam(i, z.kind == Z_BOSS ? 3.4f : 2.7f, b.dmg, z.kind == Z_BOSS ? .5f : .35f);
        else if (inReach(z, b.reach * (z.act == Zed::BITE ? .85f : 1), m.crawl ? 1.1f : z.kind == Z_RUNNER ? .55f : .85f)) {
          const float two = z.gone & (1 << ZP_ARML | 1 << ZP_ARMR) ? .8f : 1.f;
          if (m.crawl) me.v = flat(me.v) * .15f;  // got him by the ankle
          hitMe(i, b.dmg * two * rnd.r(.85f, 1.15f), z.kind == Z_BRUTE || z.kind == Z_BOSS ? 7.f : 1.2f, z.kind == Z_BRUTE ? 2.5f : 0);
          if (z.kind == Z_BRUTE || z.kind == Z_BOSS) hordeShove(z.p + yawDir(z.yaw) * 1.2f, yawDir(z.yaw + (z.side ? -.8f : .8f)), 1.1f, 22, 5, i);
        } else if (z.kind == Z_BRUTE || z.kind == Z_BOSS) {  // whatever stood there instead
          phys::Hit h;
          if (space.ray(z.p + vec3{0, 1.1f, 0}, yawDir(z.yaw), b.reach, phys::ON_SOLID, h)) stationBlast(h.p, 1, .5f), fxTile(h.p, h.n, {.7f, .68f, .62f}, 2);
          hordeShove(z.p + yawDir(z.yaw) * 1.2f, yawDir(z.yaw), 1.1f, 22, 5, i);
        }
      }
      if (z.actT >= z.actD) {
        if (z.kind == Z_BOSS && z.stage && z.act != Zed::SPIT && m.spark < z.stage && L < 4.5f) {  // and another one
          m.spark++;
          strike(i, z.act == Zed::SWIPE ? Zed::SLAM : Zed::SWIPE, b.wind * .7f, 1 - z.side);
        } else m.spark = 0, done(i);
      }
      return;
    }
    default: break;
  }
  if (m.plan == PL_YELL) return;

  // on the hunt
  const float feel = L + fabsf(e.y);
  if (z.burn > 0) pace *= 1.5f;
  const bool runs = z.kind == Z_RUNNER || m.fury > 0 || (z.kind == Z_BURSTER && L < 9);
  if (runs && !m.crawl) pace = z.kind == Z_RUNNER ? b.run * z.speed / b.walk : std::min(b.run, pace * 1.5f);
  if (!pack.rush && z.kind != Z_RUNNER) pace *= .85f;
  if (m.crawl && z.kind != Z_CRAWLER) pace = std::min(pace, .85f);
  if (z.kind != Z_RUNNER && z.kind != Z_BOSS) pace = lerpM(pace, std::max(pace, m.crawl ? 1.7f : 2.7f + .4f * sinf(m.seedPh)), smooth(12, 22, L));  // nobody shambles the whole length of a platform: far off he jogs
  if (run.phase == DEAD) pace *= .4f;
  vec3 goal = m.knows;
  const bool hot = m.sees || feel < 3;
  // tricks first
  if (hot && m.trick < 0 && level && !m.crawl && run.phase != DEAD) {
    if (z.kind == Z_RUNNER && L > 2.7f && L < 5.2f && me.ground && takeTurn(i)) {
      const float t = .52f;
      goPlan(i, PL_LEAP), pack.leaps++;
      m.token = true;
      m.aim = flat(me.p + me.v * .3f - z.p) / t, m.vel = m.aim, m.vy = 14 * t * .5f + .4f, m.ground = false;
      m.face = atan2f(m.aim.z, m.aim.x);
      doing(z, Zed::SWIPE, t * 2);
      z.side = 2;
      drive(i, m.aim, dt, 1);
      return;
    }
    if (z.kind == Z_BRUTE) {
      vec3 at;
      if (L > 4.5f && L < 20 && rnd.chance(.5f) && (m.prop = findProp(z, at))) {
        const uint32_t p = m.prop;
        if (len(flat(at - z.p)) < 2.6f) {
          goPlan(i, PL_LIFT);
          m.token = true, m.prop = p;
          doing(z, Zed::SLAM, 1.9f);
          z.side = 2;
          return;
        }
        m.prop = 0;
      }
      if (L > 5 && L < 17) {
        goPlan(i, PL_YELL);
        doing(z, Zed::YELL, .95f);
        return;
      }
      m.trick = 1;
    }
    if (z.kind == Z_SPITTER && L > 3.2f && L < 17) {
      strike(i, Zed::SPIT, b.wind, 2);
      m.token = false;
      m.trick = rnd.r(2.4f, 4.2f);
      return;
    }
    if (z.kind == Z_BOSS) {
      const int what = rnd.i(3);
      if (what == 0 && hordeAlive() < 16 && z.scale > 0) {  // over the speaker: all available staff
        goPlan(i, PL_YELL);
        m.calls = 1;
        doing(z, Zed::YELL, 1.6f);
        static const char *CALL[4] = {"Attention: unauthorized passenger on the platform.", "All staff to the platform, please.", "Stand clear. Stand very clear.", "This is the last stop."};
        caption(0, CALL[rnd.i(4)], 3);
        for (int k = 0; k < 3 + z.stage; k++) hordeSpawn(z.stage && k % 2 ? Z_RUNNER : Z_SHAMBLER, 1, 1);
        m.trick = rnd.r(6, 9) - z.stage;
        return;
      }
      if (what == 1 && z.stage && L > 4) {
        goPlan(i, PL_YELL);
        m.calls = 0;
        doing(z, Zed::YELL, .8f - .15f * z.stage);
        m.trick = rnd.r(4, 6);
        return;
      }
      if (L > 3.5f) strike(i, Zed::SPIT, .7f - .1f * z.stage, 2);
      m.trick = rnd.r(3.2f, 5) - .7f * z.stage;
      return;
    }
  }
  if (z.kind == Z_BURSTER && hot && L < 2.5f && level && z.fuse < 0) {
    goPlan(i, PL_FUSE);
    doing(z, Zed::YELL, 1.05f);
    z.fuse = 1.05f;
    return;
  }
  if (hot && level && L < b.reach + .55f && m.rest <= 0 && z.kind != Z_BURSTER && run.phase != DEAD && (m.token || takeTurn(i))) return attack(i, L);

  // where to stand: those without a turn spread out round him, the others come straight on
  const bool turnSoon = m.token || pack.used < pack.most || z.kind == Z_BURSTER || z.kind == Z_BRUTE || z.kind == Z_BOSS;
  bool idle = false;
  const bool under_ = z.p.y < -.55f && me.p.y > -.55f;  // he is down on the track and has to come up first
  if (z.kind == Z_SPITTER && m.sees && level && !m.crawl && !under_ && m.fury <= 0) {
    if (L < 5.5f) goal = z.p - norm(flat(e)) * 3.f + yawDir(bear + PI / 2) * m.orbit, pace *= 1.35f;
    else if (L < 12) goal = z.p + yawDir(bear + PI / 2) * (m.orbit * 2), pace *= .6f;
    phys::Hit h;
    const vec3 way = norm(flat(goal - z.p));
    if (L < 12 && (pack.beat / 2 + i) % 8 == 0 && (!walkable(z.p + way * .9f, .3f) || space.ray(z.p + vec3{0, .4f, 0}, way, .7f, phys::ON_STATIC | phys::ON_MOVER, h))) m.orbit = -m.orbit;
  } else if (hot && L < 6 && level && !turnSoon) {
    const float ring = 1.9f + .55f * (z.id % 3), a = bear + PI + m.orbit * .55f;
    goal = me.p + yawDir(a) * ring;
    if (len(flat(goal - z.p)) < .35f) idle = true;
    if (!walkable(goal, .25f)) m.orbit = -m.orbit;
  } else if (hot && L < 14 && L > 3 && level)
    goal = me.p + yawDir(bear + PI + m.orbit * (.25f + .12f * (z.id % 4)) * smooth(2.5f, 7, L)) * (L * .25f);  // from several sides rather than in a queue
  if (!hot && len(flat(goal - z.p)) < 1.4f) {  // the last place he knew; now what
    m.knows = z.p + yawDir(rnd.r(0, TAU)) * rnd.r(3, 7);
    if (!walkable(m.knows, .3f)) m.knows = me.p;
    goal = m.knows;
  }
  if (!hot) pace *= z.kind == Z_RUNNER ? .5f : .8f;
  if (aboard(me.p) && !aboard(z.p) && trainState() == TR_OPEN) {  // through the doors like everybody else
    const vec3 door = trainDoor();
    goal = fabsf(z.p.x - door.x) > .45f || z.p.z < EDGE_Z - 1.2f ? vec3{door.x, 0, EDGE_Z - .6f} : vec3{door.x, 0, TRACK_Z};
    if (fabsf(z.p.x - door.x) < .5f && z.p.z > EDGE_Z - 1.3f) m.way = norm(flat(goal - z.p));
    else if ((pack.beat / 2 + i) % 8 == 0) m.way = steer(i, goal, .3f);
  } else if (trainState() == TR_OPEN && !aboard(me.p) && z.p.y > -.3f && z.p.z > EDGE_Z + .15f && z.p.z < TRACK_Z + 1.5f && (m.rides || aboard(z.p))) {  // he is in the car and the meal is not: along the aisle to a door and out
    const vec3 door = trainWayOut(z.p);
    const float dx = door.x - z.p.x;
    m.way = fabsf(dx) < .38f ? norm(vec3{dx * 2, 0, -1}) : norm(vec3{sgn(dx), 0, clampf((TRACK_Z - z.p.z) * 2.5f, -1.5f, 1.5f)});
  } else if ((pack.beat / 2 + i) % 8 == 0 || len(m.way) < .1f) m.way = steer(i, goal, bodyR(z) + .06f);
  if (m.plan != PL_HUNT) return;
  want = m.way;
  if (z.kind == Z_RUNNER && L > 3.5f && !m.crawl) want = norm(want + cross(want, vec3{0, 1, 0}) * (.75f * sinf(run.t * 3.1f + m.seedPh)));
  if (m.asideT > 0) want = norm(cross(m.way, vec3{0, 1, 0}) * m.aside + m.way * .15f);
  const vec3 sep = crowd(i);
  if (idle) want = sep;
  else want = want + sep;
  // each with a gait of his own: some drag a leg, none walks a ruled line
  const float lurch = z.kind == Z_RUNNER || m.crawl ? 1 : .78f + .34f * fabsf(sinf(z.phase + m.seedPh));
  want += cross(want, vec3{0, 1, 0}) * (z.kind == Z_RUNNER ? 0 : .22f * sinf(run.t * .9f + m.seedPh * 3));
  const float wl = len(want);
  want = wl > 1 ? want / wl : want;
  drive(i, want * (pace * lurch * slowT), dt, z.kind == Z_BRUTE ? 4.f : z.kind == Z_RUNNER ? 6.f : grip);
  if (m.plan != PL_HUNT) return;  // he fell
  const float v = len(flat(z.v));
  if (m.crawl) keep(z, Zed::CRAWL);
  else if (v < .12f && z.act != Zed::IDLE && wl < .2f) keep(z, Zed::IDLE);
  else if (v > 2.6f * z.scale || (z.act == Zed::RUN_ && v > 2.1f * z.scale)) keep(z, Zed::RUN_);
  else if (v > .2f || wl > .3f) keep(z, Zed::WALK);
  m.face = hot && L < 7 ? bear : v > .25f ? atan2f(want.z, want.x) : m.face;
  if (z.kind == Z_SPITTER && m.sees) m.face = bear;
  (void)turn;
  // over somebody's legs
  if (m.tripT < 0 && v > 1.7f && !m.crawl && z.kind != Z_BRUTE && z.kind != Z_BOSS)
    for (auto &g : rag)
      if (g.on && len(flat(zed[g.z].sk.j[J_PELVIS] - z.p)) < .42f && fabsf(zed[g.z].sk.j[J_PELVIS].y - z.p.y) < .5f) {
        m.tripT = 2.5f;
        if (rnd.chance(z.kind == Z_RUNNER ? .3f : .12f)) floorHim(i, m.vel + vec3{0, .8f, 0}, rnd.r(.2f, .6f));
        break;
      }
  // stuck? A step to the side, then a hop, then somewhere else when nobody looks
  if (len(flat(z.p - m.mark)) > .3f || idle || pace * slowT < .2f || (hot && L < 3.6f)) m.mark = z.p, m.still = 0;
  else m.still += dt;
  if (z.kind == Z_SPITTER && m.still > 1.6f && m.sees && L < 9) m.fury = 2.5f, m.still = 0;  // cornered: then he comes himself
  m.worst = std::max(m.worst, m.still), pack.worst = std::max(pack.worst, m.still);
  if (m.still > .7f && m.asideT < -.6f) m.asideT = rnd.r(.35f, .8f), m.aside = rnd.chance(.5f) ? 1.f : -1.f;
  if (m.still > 1.3f && m.ground && rnd.chance(.05f)) {  // what stands in his way and is loose gets a shove, over the rest he hops
    phys::Hit h;
    if (space.ray(z.p + vec3{0, .45f, 0}, m.way, bodyR(z) + .7f, phys::ON_PROP, h) && h.user == U_PROP) {
      space.push(h.id, (m.way * 1.6f + cross(m.way, vec3{0, 1, 0}) * m.orbit + vec3{0, .7f, 0}) * (55 * z.scale), h.p);
      strike(i, Zed::SWIPE, STRAIN[z.kind].wind * .5f, rnd.i(2)), m.token = false, pack.blows[z.kind]--;
      m.rest = std::max(m.rest, .3f), m.still = .6f;
      return;
    }
    if (bodyR(z) > .32f && space.ray(z.p + vec3{0, .6f, 0}, m.way, bodyR(z) + .7f, phys::ON_STATIC, h) && h.user == U_PROP) {  // too wide for a turnstile: then it is the turnstile that gives way
      stationBlast(h.p, .8f, .55f);
      fxSparks(h.p, h.n, 3);
      m.still = .6f;
      return;
    }
    if (m.still > 2.2f && m.p1.y < floorAt(m.p1) + .1f) m.vy = 4.4f, m.ground = false;
  }
  auto shown = [&](vec3 p) {  // before his eyes nobody is moved
    const vec3 d = p + vec3{0, 1, 0} - me.eye();
    return dot(norm(d), me.look()) > .45f && clearLine(me.eye(), p + vec3{0, 1.3f, 0}, .3f);
  };
  if (m.still > 3.6f && shown(z.p)) m.still = 1.5f, m.orbit = -m.orbit, m.knows = me.p, m.asideT = rnd.r(.6f, 1.1f), m.aside = m.orbit;
  if (m.still > 3.6f) {
    pack.freed++;
    if (inWall(z.p)) return hordeFetch(i);
    vec3 q = z.p;
    for (int n = 0; n < 12; n++) {
      const vec3 c = z.p + yawDir(rnd.r(0, TAU)) * rnd.r(.8f, 2.4f), at{c.x, floorAt(c), c.z};
      if (!shut(at) && !shown(at)) {
        q = at;
        break;
      }
    }
    if (len(q - z.p) < .1f) return hordeFetch(i);
    setDown(i, q);
    m.still = 0;
  }
}

static void rails(int i, float dt) {  // on the tracks: the live rail and the train
  Zed &z = zed[i];
  Mind &m = mind[i];
  if (z.p.y < RAIL3_Y + .1f && m.zap <= 0 && (m.dumb || len(z.knock) > 1 || m.plan == PL_DOWN) && (fabsf(z.p.z - RAIL3_Z) < .24f || fabsf(z.p.z - RAIL3_FAR_Z) < .24f)) {
    goPlan(i, PL_ZAP);
    doing(z, Zed::STAGGER, 1.1f);
    m.zap = 1;
  }
  if (m.zap > 0 && z.p.y < RAIL3_Y + .3f && m.plan == PL_ZAP) {
    m.zap -= dt;
    if (rnd.chance(.25f)) {
      const vec3 foot{z.p.x, RAIL3_Y, z.p.z}, arc[4] = {foot, z.sk.j[J_KNL + 3 * rnd.i(2)], z.sk.j[J_CHEST], z.sk.j[rnd.chance(.5f) ? J_HAL : J_HAR]};
      fxArc(arc, 4), fxSparks(foot, {0, 1, 0}, 2);
    }
    if (m.zap <= 0) {
      z.burn = rnd.r(3, 7);
      fxSteam(z.sk.j[J_CHEST], {0, 1, 0}, 1);
      die(i, -1, ZP_CHEST, z.sk.j[J_CHEST], vec3{rnd.r(-40, 40), 190, -160}, false);
      return;
    }
  }
  if ((pack.beat / 2 + i) % 2 || m.rides || aboard(z.p)) return;  // who stands in the car goes along with it
  uint32_t id[6];
  const int n = space.touch(z.p + vec3{0, 1, 0}, .55f, phys::ON_MOVER, id, 6);
  for (int k = 0; k < n; k++) {
    const vec3 v = space.get(id[k]).v;
    if (len(v) < 3) continue;
    const bool bits = len(v) > 9 && rnd.chance(.45f);
    fxBlood(z.sk.j[J_CHEST], norm(v), 5);
    for (int q = ZP_ARML; q <= ZP_LEGR; q++)
      if (!(z.gone >> q & 1) && rnd.chance(.35f)) zedGib(z, (Part)q, norm(v), 2.5f), z.gone |= (uint8_t)(1 << q);
    die(i, -1, ZP_CHEST, z.sk.j[J_CHEST], (v * 1.15f + vec3{0, 2.5f, rnd.r(-3, 3)}) * STRAIN[z.kind].mass, bits);
    return;
  }
}

static void director(float dt) {
  pack.t += dt;
  if (pack.t > pack.len) pack.t = 0, pack.rush = !pack.rush, pack.len = pack.rush ? rnd.r(11, 19) : rnd.r(3.5f, 5.5f);
  const int alive = hordeAlive();
  int most = 2 + run.wave / 2 + (run.wave > 3);
  most = std::max(2, std::min(most, run.wave > 9 ? 8 : 6));
  if (!pack.rush) most = std::max(1, most - 2);
  if (me.hp < 25) most = std::max(1, most - 1);
  pack.most = most;
  pack.used = 0;
  for (int i = 0; i < ZMAX; i++) pack.used += zed[i].on && !zed[i].dead && mind[i].token;
  (void)alive;
  // a shot can be heard from one end of the station to the other
  if (held.arm == pack.lastArm && held.mag < pack.lastMag && held.arm != AR_SAW) {
    const float far_ = held.arm == AR_PISTOL ? 26.f : 50.f;
    for (int i = 0; i < ZMAX; i++)
      if (zed[i].on && !zed[i].dead && len(zed[i].p - me.p) < far_) {
        mind[i].knows = me.p + vec3{rnd.r(-1.5f, 1.5f), 0, rnd.r(-1, 1)}, mind[i].lost = 0;
        if (!zed[i].awake && len(zed[i].p - me.p) < 9) zed[i].awake = true;
      }
    if (pack.grabber >= 0) me.grab -= .3f;
  }
  pack.lastArm = held.arm, pack.lastMag = held.mag;
  if (pack.grabber >= 0) {  // shake him off: a matter of the hand, so it asks for less of a turn where the usual mouse is slower
    me.grab -= (fabsf(wrapPi(me.yaw - pack.lastYaw)) + fabsf(me.pitch - pack.lastPitch)) * (1.08f / MouseSpeed::USUAL) + .1f * dt;
    me.grab = clampf(me.grab, 0, 1);
    me.v.x *= expf(-22 * dt), me.v.z *= expf(-22 * dt);
    if (me.v.y > 0) me.v.y = 0;
    const Zed &z = zed[pack.grabber];
    if (!z.on || z.dead || mind[pack.grabber].plan != PL_GRAB) pack.grabber = -1, me.grab = 0;
  } else me.grab = 0;
  pack.lastYaw = me.yaw, pack.lastPitch = me.pitch;
}

void hordeTick(float dt) {
  const auto t0 = std::chrono::steady_clock::now();
  pack.beat++;
  director(dt);
  for (int i = 0; i < ZMAX; i++) {
    Zed &z = zed[i];
    Mind &m = mind[i];
    if (!z.on) continue;
    z.actT += dt;
    z.flinch = std::max(0.f, z.flinch - dt * 2.6f);
    if (z.burn > 0) {
      z.burn -= dt;
      fxFire(z.sk.j[(pack.beat + i) % 3 ? J_CHEST : J_PELVIS], .7f * z.scale);
      if (!z.dead) {
        z.hp -= (z.kind == Z_BOSS ? 4 : 13) * dt;
        if (z.hp <= 0) die(i, -1, ZP_CHEST, z.sk.j[J_CHEST], {}, false);
      }
    }
    if (z.fuse >= 0) {
      z.fuse -= dt;
      z.swell = std::max(z.swell, sat(1 - z.fuse / 1.05f));
      if (z.fuse <= 0) {
        goOff(i);
        continue;
      }
    }
    if (z.dead) {
      z.deadT += dt;
      if (m.walkOn > 0) {  // on he goes, without the part that would know better
        m.walkOn -= dt;
        m.fresh = false;
        keep(z, Zed::STAGGER);
        z.actD = 1.4f;
        if ((pack.beat + i) & 1) drive(i, yawDir(z.yaw + sinf(z.deadT * 7) * .6f) * 1.3f, dt * 2);
        else z.p = m.p1;
        z.phase += len(flat(z.v)) * dt * 4.2f / z.scale;
        if (((pack.beat + i) % 10) == 0) fxBlood(z.sk.j[J_NECK], {rnd.r(-.2f, .2f), 1, rnd.r(-.2f, .2f)}, .9f);
        if (m.walkOn <= 0) m.push = yawDir(z.yaw) * 30.f, m.at = z.sk.j[J_CHEST], m.fresh = true;
        else {
          zedPose(z, dt);
          continue;
        }
      }
      if (m.fresh) {
        m.fresh = false;
        if (m.gibbed) {
          zedBurst(z, norm(m.push), 1 + len(m.push) * .003f);
          if (z.body) space.remove(z.body), z.body = 0;
          z.on = false;
          continue;
        }
        ragOpen(z, m.push, m.at);
      }
      if (!m.frozen) zedPose(z, dt);
      if (z.on && !m.frozen && z.rag >= 0) z.p = z.sk.j[J_PELVIS] - vec3{0, .15f, 0};
      continue;
    }
    if ((m.plan == PL_CLIMB || m.plan == PL_CRAWLOUT || m.plan == PL_SLEEP) && len(z.p - m.p0) > .5f) done(i), m.p0 = m.p1 = m.mark = z.p, z.awake = true;  // somebody has put him elsewhere
    if (m.plan == PL_CLIMB || m.plan == PL_CRAWLOUT) {
      if (m.hole >= 0) {
        for (float t : {-2.6f, -1.75f, -.9f})
          if (z.actT >= t && z.actT - dt < t) stationKnock(m.hole, .4f + .2f * (t + 2.6f)), me.shake = std::max(me.shake, sat(.75f - len(me.p - z.p) * .02f));
        if (z.actT >= 0) {
          static const char *HERE[3] = {"Attention: unauthorized passenger on the platform.", "Stand clear. Stand very clear.", "This is the last stop."};
          stationKnock(m.hole, 1), m.hole = -1, me.shake = 1;
          caption(0, HERE[rnd.i(3)], 3.5f);
          hordeShove(m.to, {0, 0, 1}, 1.6f, 25, 6, i);
          if (const float L = len(flat(me.p - m.to)); L < 2.6f) hurtMe(12, m.from, Z_BOSS), me.v += vec3{0, 1.5f, 6.f};
        }
      }
      const float k = sat(z.actT / z.actD);
      z.p = lerpM(m.from, m.to, k);  // evenly: the body's clip has the rest
      const bool fell = m.plan == PL_CRAWLOUT && m.to.y < m.from.y - .5f;
      if (fell) z.p.z = lerpM(m.from.z, m.to.z, sat(k * 1.5f)), z.p.y = lerpM(m.from.y, m.to.y, smooth(.55f, 1.05f, k) / smooth(.55f, 1.05f, 1));
      space.place(z.body, z.p);
      m.p0 = m.p1 = m.mark = z.p, m.ground = true, m.vy = 0, z.v = m.plan == PL_CLIMB ? vec3() : (m.to - m.from) / z.actD;
      if (k >= 1) {
        done(i), m.rest = .2f;
        if (fell && rnd.chance(.5f)) floorHim(i, {rnd.r(-.4f, .4f), .1f, -.8f}, rnd.r(0, .5f));
      }
    } else if ((pack.beat + i) & 1) {
      think(i, dt * 2);
      if (!z.on || z.dead) continue;
      if (m.plan != PL_CLIMB && m.plan != PL_CRAWLOUT) z.p = (m.p0 + m.p1) * .5f;
      if (z.p.y < -.5f || z.p.z > EDGE_Z - .2f) rails(i, dt * 2);
      if (!z.on) continue;
    } else if (m.plan != PL_CLIMB && len(m.p1 - z.p) < 1.5f) z.p = m.p1;  // further than that: a train has taken him along
    if (z.p.y < -6) die(i, -1, ZP_CHEST, z.p, {}, true);
    const float turn = wrapPi(m.face - z.yaw), most = STRAIN[z.kind].turn * dt * (m.plan == PL_CHARGE ? .6f : m.fury > 0 ? 1.4f : 1);
    if (m.plan != PL_DOWN && m.plan != PL_REEL && m.plan != PL_ZAP) z.yaw = wrapPi(z.yaw + clampf(turn, -most, most));
    const vec3 e = me.p - z.p;
    z.look = damp(z.look, clampf(wrapPi(atan2f(e.z, e.x) - z.yaw), -1.2f, 1.2f), 5, dt);
    z.phase += len(flat(z.v)) * dt * 4.2f / z.scale;
    if (z.kind == Z_BOSS) {
      const uint8_t s = z.hp < z.maxHp * .33f ? 2 : z.hp < z.maxHp * .66f ? 1 : 0;
      if (s > z.stage) {
        z.stage = s;
        goPlan(i, PL_YELL), m.calls = 1;
        doing(z, Zed::YELL, 1.5f);
        say(s == 1 ? "NEXT STOP: YOU" : "THIS TRAIN IS OUT OF SERVICE", s == 1 ? "The Conductor has found the third rail." : "The Conductor has stopped being polite.", 3);
        stationBlast(z.p + vec3{0, .2f, 0}, 3, .6f);
        hordeShove(z.p, {0, 0, 0}, 3, 5, 5, i);
        if (len(me.p - z.p) < 4) me.v += norm(flat(me.p - z.p)) * 7.f;
        me.shake = 1;
      }
    }
    zedPose(z, dt);
  }
  ragTick();
  zedTick(dt);
  globTick(dt);
  pack.ms = lerpM(pack.ms, std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count(), .02f);
}
}  // namespace under
