// ============================================================================
//  14. THE PLAYER
//     On foot, in the water, climbing, fighting, getting into and out of
//     things, being knocked over. Owns every mode except skating itself, and
//     every change from one mode to another.
// ============================================================================

static Look crewOf(const Vehicle &c) {
  VehS o;
  o.gen = c.gen;
  o.kind = (int16_t)c.kind;
  o.driver = (int8_t)c.driver;
  o.col = c.col;
  auto l=c.s().cls==VC_CAR?CarArt::crewLook(c.gen,c.driver):driverLook(o);
  if(c.s().cls==VC_CAR&&roadCrew(o)>=0)l=crewColours(l,roadCrew(o));
  l.lcSeated=false;
  return l;
}  // the person seen at the controls, for when he is pulled out
namespace under {
struct GunSpec {
  const char *name;
  int mag, start, most;  // rounds in it, spare at the start of a descent, spare at most
  float gap, dmg;        // seconds between shots, damage of a bullet or pellet
  int shots, pierce;     // pellets at once, bodies a bullet goes through after the first
  float hip, aim;        // how far they stray, radians
  float full, none, low;  // damage falls from 1 at full metres to low at none
  bool hold;             // goes on while the button is down
  float up, side, roll, back, tilt;  // kick: of the view (radians), of the gun (metres, degrees)
  float zoom, load, power, knock;    // view when aiming; seconds to reload; what a hit does to a wall (1: a pistol) and to a body, newton seconds
};
static const GunSpec IRON[AR_N] = {
    {"SLUGGER", 0, 0, 0, .46f, 62, 1, 0, 0, 0, 9, 9, 1, true, .010f, .02f, .02f, 0, 0, 1, 0, 2.6f, 90},
    {"SERGEANT 9", 15, 1, 1, .125f, 27, 1, 1, .010f, .0016f, 16, 48, .55f, false, .021f, .006f, .012f, .030f, 9, .74f, 1.30f, 1, 26},
    {"MINUTEMAN", 34, 170, 306, .066f, 17, 1, 0, .024f, .010f, 10, 34, .40f, true, .0095f, .0065f, .010f, .017f, 3.2f, .80f, 1.55f, .8f, 16},
    {"NEIGHBOR 12", 7, 28, 56, .78f, 14, 9, 0, .058f, .038f, 5, 24, .22f, true, .066f, .016f, .030f, .070f, 10.5f, .82f, .46f, .8f, 26},
    {"TIMBERJACK", 100, 1, 2, .05f, 18, 1, 9, 0, 0, 9, 9, 1, true, 0, 0, 0, 0, 0, .94f, 1.5f, 1, 8},
    {"MULE 84", 1, 4, 9, .55f, 300, 1, 0, .006f, .001f, 99, 99, 1, true, .055f, .02f, .05f, .080f, 6, .72f, 1.75f, 6, 400},
    {"THIRD RAIL", 4, 12, 24, .55f, 210, 1, 40, .002f, .0005f, 99, 99, 1, true, .070f, .02f, .05f, .075f, 8, .56f, 1.70f, 5, 160}};
static void streetLong(int w, const mat4 &x, float pump, float charge, int rounds, bool flash);
}
// Optics are local to the camera. No extra save fields, inventory or underground simulation.
struct StreetEyes {
  bool requested = false, live = false;
  float low = 0, zoom = 0, walk = 0, stride = 0, dash = 0, swayX = 0, swayY = 0;
  float yaw = 0, pitch = 0, drawIn = 0, rear = 0;
  int weapon = -1;
  float height() const { return 1.59f - low * .43f; }
  vec3 eye() const { return hero.p + vec3{0,height(),0}; }
} static optics;
struct Player {
  // ---- state ----
  enum Act { A_MOVE, A_AIR, A_LAND, A_ROLL, A_CLIMB, A_VAULT, A_FENCE, A_HIT };
  enum Stage { S_WALK, S_SMASH, S_OPEN, S_PULL, S_IN, S_OUT };
  struct Ledge {
    vec3 edge, n, land;
    float h = 0;
    int car = -1;
    bool over = false;
  };
  Look look = skaterLook();
  Skel sk, loc, from;
  float mixT = 1, mixD = 0;
  Rng r{5150};  // sk: this tick's body; loc: the same in the frame of the player; from: what we are blending away from
  Act act = A_MOVE;
  const Clip *clip = nullptr;
  float clock = 0, actT = 0, actD = 0, sinceMode = 0, deckBuf = 0, shake = 0, phase = 0, vy = 0, visY = 0, lean = 0, acc = 0, idleT = 0, footL = 0, footR = 0,
        airT = 0, airTop = 0, windedT = 0, aimW = 0, kick = 0, fireT = 0, holdT = 0, flashT = 0, fadeT = 0, dip = 0, heldT = 0, poleT = 0, poleS = 0;
  vec3 hv, heldP;
  bool ground = true, queued = false, struck = false, board = true, sneaking = false;
  int combo = 0, idleClip = -1, plat = -1;
  uint32_t platGen = 0;
  vec3 platP, slope{0, 1, 0};
  Ledge lg;
  vec3 climb0;
  Ragdoll rag;
  int ignoreCar = -1;
  float ignoreT = 0;
  Stage stage = S_WALK;
  int target = -1;
  float stT = 0, side = 1, wire = 0, sitD = .48f;
  vec3 st0;
  bool jacked = false;
  VehMode oldMode = VM_PARKED;
  struct Alarm {
    int id = -1;
    uint32_t gen = 0;
    float t = 0;
  } alarm;
  int nearVeh = -1;  // nearVeh: something he could get into from here, for the HUD. sitD: how long climbing in takes
  int lockNpc = -1, lockCar = -1, lockUnit = -1;
  vec3 aimDir{1, 0, 0}, aimAt, camEye, camHub;
  bool aiming = false, byMouse = false, sighting = false, lookBack = false;  // byMouse: the last shot came from the mouse, or while it was aiming. sighting: he
                                                                              // looks along the gun, with the mouse or at whom he holds with Q
  // ---- sex: V grabs a woman by the collar and drags her somewhere dark; PM_SEX is the scene itself. Nothing here is saved.
  int sexNpc = -1, sexPose = 0, sexLoads = 0, sexCyc = -1;  // sexPose 0 doggy, 1 missionary
  float sexT = 0, sexPh = 0, sexDrag = 0, sexScream = 0, sexSayT = 0, grabT = 0;
  float camYaw = 0, camPitch = .2f;  // free orbit around the scene, steered with the mouse
  bool sexAnal = false;
  vec3 sexFrom;
  GpuMesh gun[WP_N];
  // the heavy tools
  bool loaded = true;                          // a round is in the tube
  float loadT = -1, wantT = 0, throwT = 0;     // loadT: seconds into putting in the next one, or -1; wantT: he has pulled the trigger and is still bringing it up
  float sawT = -1, rev = 0, bite = 0, chain = 0, fuel = 0, sawTick = 0, gnaw = 0;  // sawT: seconds since he reached for the cord. gnaw: how far through a tree, a post or a wing he is
  int gnawAt = -1;
  struct Kerf {
    bool on = false;
    Breach b;
    int sol = -1;
    float u = 0, idle = 0;
    vec3 at;
  } kerf;  // the doorway he is cutting: u 0..1 of the way round
  static constexpr float LOAD = 1.75f;
#include "weapons/Street.inc"
  float railCharge = 0, pumpAge = 1;
  float pump() const { return smooth(.26f, .46f, pumpAge) * (1 - smooth(.56f, .78f, pumpAge)); }
  bool longGun() const { return hero.weapon == WP_SHOTGUN || hero.weapon == WP_RAIL; }
  // Apply once on each street spawn. Ordinary travel, changing weapons and entering a car use the same supply.
  void equipStreet() {
    feel.reset(hero.weapon);
    for(auto &b:brass)b.life=0;
    static constexpr int supply[WP_N] = {0, 1, 120, 204, 5, 100, 35, 16};
    for (int i = 0; i < WP_N; ++i) {
      hero.has[i] = true;
      hero.ammo[i] = std::max(hero.ammo[i], supply[i]);
    }
    loaded = true;
    loadT = -1;
    wantT = railCharge = fireT = holdT = flashT = kick = fuel = 0;
    pumpAge = 1;
  }
  bool heavy() const { return hero.weapon == WP_RPG || hero.weapon == WP_SAW || longGun(); }
  float turn = 0,
        mouseT = 0;  // aimAt: the point being aimed at; camEye, camHub: written by the camera, where it is and the place in the
                    // middle of its picture that is abreast of him; turn: aiming with the keys alone, left and right turn the camera

  static float axis(const Input &in, Key a, Key b) { return in.axis(a,b); }
  vec3 base() const { return hero.p + vec3{0, visY, 0}; }
  Skel world(const Skel &l) const { return moved(l, {0, 0, 0}, 0, base() + slide, hero.yaw); }
  void blend(float d) {
    from = loc;
    mixT = 0;
    mixD = d;
  }
  vec3 slide;  // where the body is still seen, relative to where he is
  void shift(vec3 p) {
    slide += hero.p - p;
    hero.p = p;
  }  // elsewhere at once, but the body is seen to slide there
  void go(Act a, float d = 0, float b = .12f) {
    act = a;
    actT = 0;
    actD = d;
    blend(b);
  }
  void mode(PMode m) {
    railCharge = 0;
    Chrome::rig.fold();
    idleClip = -1;
    idleT = 0;
    hero.mode = m;
    sinceMode = 0;
    deckBuf = 0;
  }

  // ---- changing over from one way of getting about to another ----
  void place(vec3 p, float yaw) {
    // A mission can move him to a checkpoint between a collapse and the next player tick.
    havoc.bury = false;
    havoc.player_shake = 0;
    hero.p = p;
    hero.p.y = floorAt(p, p.y + .5f);
    hero.v = hv = {0, 0, 0};
    hero.yaw = yaw;
    vy = visY = 0;
    ground = true;
    plat = -1;
    phase = 0;
    footL = footR = 0;
    lean = acc = 0;
  }
  void toFoot(vec3 p, float yaw) {
    mode(PM_FOOT);
    slide = {0, 0, 0};
    hero.veh = -1;
    place(p, yaw);
    act = A_MOVE;
    actT = 0;
    clip = nullptr;
    aiming = false;
    aimW = 0;
    mixD = 0;
    loc = solveBody(moveBody({0, 0, 0}, 0, Move(), look, clock));
    sk = world(loc);
  }
  void toBoard() {
    float v = std::min(len(flat(hero.v)), 7.f);
    mode(PM_BOARD);
    board = true;
    aiming = false;
    aimW = 0;
    sk8.respawn(hero.p, hero.yaw);
    sk8.vel = yawDir(hero.yaw) * std::max(v, 1.2f);
    sk8.fade = 1;
    sk8.pushT = .10f;
    sk8.manDead = true;
    snd.play(SX_LAND, .4f);
  }  // SHIFT still held from the sprint is no manual
  void leaveBoard() {
    vec3 v = flat(sk8.vel);
    float y = sk8.yaw;
    Skel k = sk8.sk;
    hero.v = v;
    toFoot(sk8.pos, y);
    hv = v;
    board = true;
    loc = moved(k, hero.p, y, {0, 0, 0}, 0);
    blend(.28f);
    snd.play(SX_CATCH, .6f);
  }
  // Straight into the seat; the harness and missions use it.
  void enter(int i) {
    Vehicle &c = cars.v[i];
    if (c.driver > 0) gEvents.push(EV_JACK, c.p, 0, i, 0);
    target = i;
    takeWheel();
    wire = 0;
  }
  void takeWheel() {
    Vehicle &c = cars.v[target];
    c.stolen = true;
    c.driver = DR_PLAYER;
    c.mode = VM_SIM;
    c.lane = -1;
    c.locked = false;
    c.in = VehCtl();
    hero.veh = target;
    mode(c.s().cls == VC_CAR ? PM_CAR : PM_BIKE);
    wire = c.engine || c.s().cls == VC_BICYCLE ? 0 : .5f;
    c.engine = c.s().cls != VC_BICYCLE;
    if (wire > 0) snd.play(SX_START, .7f);
    act = A_MOVE;
    aiming = false;
    aimW = 0;
    gEvents.push(EV_ENTER, c.p, jacked, target, 0);
    jacked = false;
    target = -1;
  }
  void exit() {
    if (hero.veh >= 0) beginExit();
  }
  // Knocked off his feet, or off whatever he was riding. v: speed of the body in the world.
  void thrown(vec3 v, vec3 spin = {0, 0, 0}, int skip = -1) {
    if (hero.mode == PM_RAGDOLL && rag.upT < 0) {
      rag.hit(rag.p[J_CHEST], v - rag.vel());
      return;
    }
    if (hero.veh >= 0) {
      Vehicle &c = cars.v[hero.veh];
      c.driver = DR_NONE;
      c.in = VehCtl();
      skip = hero.veh;
      hero.veh = -1;
    }
    if (hero.mode == PM_ENTER) stopEnter();
    if (hero.mode == PM_BOARD) {
      sk = sk8.sk;
      sk8.cb = Combo();
      board = true;
    }
    rag.start(sk, v, spin, skip);
    mode(PM_RAGDOLL);
    aiming = false;
    aimW = 0;
    plat = -1;
    snd.play(SX_THUD, .6f);
    if (len(v) > 5) snd.play(SX_SHOUT, .5f);
  }

  // ---- the world around a standing man ----
  static float floorAt(vec3 p, float yMax) { return std::max(W.ground(p.x, p.z, yMax).y, carsGround(p, yMax, nullptr)); }
  // Room for a man here? Checks walls, vehicles and that the floor is where we think it is.
  static bool roomAt(vec3 p, int skip = -1) {
    vec3 q = p, n;
    if (W.collide(q, .27f, .42f, 1.6f, n) && len(q - p) > .04f) return false;
    for (auto &c : cars.v)
      if (c.id != skip && carNear(c, p, .5f))
        for (float h : {.55f, 1.1f})
          if (carBall(c, p + vec3{0, h, 0}, .24f, n) > 0) return false;
    return waterY(p.x, p.z) < p.y + .3f && terrainY(p.x, p.z) < p.y + .6f;
  }
  // Somewhere to stand near p, trying wider and wider rings.
  static vec3 freeNear(vec3 p, float yMax) {
    for (float R = 0; R < 9; R += .7f)
      for (int k = 0; k < (R > 0 ? 12 : 1); k++) {
        float a = TAU * k / 12;
        vec3 q = p + vec3{cosf(a) * R, 0, sinf(a) * R};
        q.y = floorAt(q, yMax);
        if (roomAt(q) && q.y > p.y - 2.5f) return q;
      }
    p.y = floorAt(p, yMax);
    return p;
  }
  float cast(vec3 o, vec3 d, float best, int *sol, int *car) const {
    *sol = *car = -1;
    best = W.ray(o, d, best, true, sol);
    int c = -1;
    float t = carsRay(o, d, best, &c);
    if (c >= 0) {
      *car = c;
      *sol = -1;
    }
    return t;
  }
  // Looks for the top edge of whatever stands in the way: reach metres ahead, no higher than hi above the feet. Fences have holes for the toes and may be
  // higher.
  static bool fence(int sol) {
    return sol >= 0 && W.sol[sol].thin && std::min(W.sol[sol].hx, W.sol[sol].hz) < .1f && std::max(W.sol[sol].hx, W.sol[sol].hz) > 1;
  }
  bool findLedge(vec3 d, float reach, float hi, Ledge &o) const {
    float t = 1e9f, top = -1e9f;
    int sol = -1, car = -1;
    const float hf = std::max(hi, 3.9f);
    for (float h = .30f; h <= hf + .15f; h += .15f) {
      int s, c;
      float q = cast(hero.p + vec3{0, h, 0}, d, reach, &s, &c);
      if (s < 0 && c < 0) {
        if (t < 1e8f) break;
        continue;
      }
      if (t < 1e8f && q > t + .42f) break;
      if (h > (fence(s) ? hf : hi) + .001f) return false;
      t = q;
      sol = s;
      car = c;
    }
    if (t > 1e8f) return false;
    vec3 e = hero.p + d * (t + .03f);
    if (car >= 0)
      top = carsGround(e, hero.p.y + hi + .05f, nullptr);
    else {
      const Solid &s = W.sol[sol];
      float u, v;
      s.local(e.x, e.z, u, v, .1f);
      top = s.top(clampf(u, -s.hx, s.hx));
    }
    o.h = top - hero.p.y;
    if (o.h < .42f || o.h > (fence(sol) ? hf : hi) + .05f) return false;
    o.car = car;
    o.edge = {e.x, top, e.z};
    o.n = -d;
    vec3 rt{-d.z, 0, d.x};
    float y = std::min(o.h - .06f, 1.f);
    int s0, c0;
    float a = cast(hero.p + vec3{0, y, 0} + rt * .12f, d, reach + .6f, &s0, &c0), b = cast(hero.p + vec3{0, y, 0} - rt * .12f, d, reach + .6f, &s0, &c0);
    if (fabsf(a - b) < .24f) o.n = norm(-d * 1.f - rt * ((a - b) / .24f) * -1.f);  // square on to the wall
    vec3 q = o.edge - o.n * .18f, z;
    q.y = top;
    vec3 q0 = q;
    if (W.collide(q, .2f, .12f, .9f, z) && len(q - q0) > .03f) return false;
    float thick = 1.6f, gy = top;
    for (float s = .08f; s < 1.6f; s += .08f) {
      vec3 p = o.edge - o.n * s;
      float g = floorAt(p, top + .15f);
      if (g < top - .35f) {
        thick = s;
        gy = g;
        break;
      }
    }
    o.over = thick < 1.1f && (thick < .55f || o.h < 1.35f);
    if (o.over) {
      o.land = o.edge - o.n * (thick + .40f);
      gy = floorAt(o.land, top + .1f);
      if (gy < hero.p.y - 5 && waterY(o.land.x, o.land.z) < gy) return false;
      o.land.y = gy;
      if (!roomAt({o.land.x, std::max(gy, top - .9f), o.land.z}) || (car >= 0 && !roomAt(o.land))) {
        if (thick < .5f) return false;
        o.over = false;
      }
    }
    if (!o.over) {
      o.land = o.edge - o.n * .42f;
      o.land.y = floorAt(o.land, top + .15f);
      if (!roomAt(o.land, car) || o.land.y < top - .3f) return false;
    }
    return true;
  }
  // Up to TALL he gets his hands on the edge straight away; higher things are scrambled up first. Returns how far the pull over the edge is, and in k the
  // scramble, 1 when that is done.
  static constexpr float TALL = 2.6f, SCR = .40f;
  float climbT(float &k) const {
    float u = std::min(1.f, actT / actD);
    k = 1;
    if (lg.h <= TALL || act == A_VAULT) return u;
    k = std::min(1.f, u / SCR);
    return k < 1 ? 0 : lerpM(act == A_CLIMB ? .22f : .18f, 1.f, (u - SCR) / (1 - SCR));
  }
  void startClimb(const Ledge &l) {
    lg = l;
    climb0 = hero.p;
    hero.yaw = atan2f(-l.n.z, -l.n.x);
    if (l.car >= 0) {
      const Vehicle &c = cars.v[l.car];
      lg.edge = c.local(l.edge);
      lg.land = c.local(l.land);
      climb0 = c.local(climb0);
    }
    float v = len(flat(hero.v));
    vy = 0;
    ground = false;
    plat = -1;
    if (l.over && l.h < 1.35f)
      go(A_VAULT, .46f + .10f * l.h - .02f * std::min(v, 4.f), .10f);
    else if (l.over)
      go(A_FENCE, .75f + .28f * l.h + (l.h > TALL ? .35f : 0), .12f);
    else
      go(A_CLIMB, .46f + .29f * l.h + (l.h > TALL ? .3f : 0), .12f);
    hv = yawDir(hero.yaw) * std::max(2.2f, std::min(v, 5.f));
    snd.play(SX_CURB, .3f);
  }
  void climbing(float dt) {
    float sc;
    const float u = climbT(sc);
    vec3 e = lg.edge, l = lg.land, o = climb0;
    if (lg.car >= 0) {
      const Vehicle &c = cars.v[lg.car];
      if (!c.on || c.up().y < .6f) {
        fall();
        return;
      }
      e = c.at(e);
      l = c.at(l);
      o = c.at(o);
    }
    const float top = e.y;
    vec3 h = e + lg.n * .31f, p;
    h.y = std::max(o.y, top - 1.98f);
    if (sc < 1) {
      p = lerpM(o, h, smooth(0, .3f, sc));
      p.y = lerpM(o.y, h.y, sc);
    } else if (act == A_VAULT) {
      p = lerpM(o, l, u);
      float peak = top - .42f, end = std::max(l.y, top - .95f);
      p.y = u < .5f ? lerpM(o.y, peak, smooth(0, .5f, u)) : lerpM(peak, end, smooth(.5f, 1, u));
    } else if (act == A_CLIMB) {
      p = u < .22f ? lerpM(o, h, smooth(0, .22f, u)) : h;
      if (u > .22f) {
        float a = smooth(.22f, .70f, u), b = smooth(.66f, 1, u);
        p.y = lerpM(h.y, top - .80f, a);
        p = lerpM(p, l, b);
        p.y = lerpM(lerpM(h.y, top - .80f, a), l.y, smooth(.66f, .92f, u));
      }
    } else {
      p = u < .18f ? lerpM(o, h, smooth(0, .18f, u)) : h;
      if (u > .18f) {
        float b = smooth(.55f, .92f, u);
        p = lerpM(h, l, b);
        p.y = lerpM(lerpM(h.y, top - .72f, smooth(.18f, .56f, u)), std::max(l.y, top - 1.05f), smooth(.72f, 1, u));
      }
    }
    hero.v = (p - hero.p) / dt;
    hero.p = p;
    actT += dt;
    if (u >= 1) {
      Act was = act;
      ground = false;
      vy = 0;
      airTop = hero.p.y;
      float g = floorAt(hero.p, hero.p.y + .3f);
      if (g > hero.p.y - .12f) {
        hero.p.y = g;
        ground = true;
        go(A_MOVE, 0, .14f);
        if (was != A_VAULT) hv *= .3f;
      } else {
        go(A_AIR, 0, .16f);
        airT = 0;
        if (was == A_FENCE) hv *= .5f;
      }
    }
  }

  // ---- moving about on foot ----
  void fall() {
    ground = false;
    airT = 0;
    airTop = hero.p.y;
    plat = -1;
    go(A_AIR, 0, .18f);
  }
  void landed(float imp) {
    ground = true;
    vy = 0;
    shake = std::max(shake, sat((imp - 5) / 10) * .4f);
    float sp = len(hv);
    if (imp > 3) snd.play(SX_LAND, .25f + .05f * imp, 0, .8f);
    if (imp > 10.2f) {
      hero.hurt((imp - 9.2f) * .085f);
      snd.play(SX_BAIL, .8f);
      thrown(hv * .6f + vec3{0, -1.5f, 0});
      return;
    }
    if (imp > 6.4f && sp > 2.2f) {
      go(A_ROLL, CL_ROLL.len(), .10f);
      return;
    }
    if (imp > 7.6f) hero.hurt(.04f);
    if (imp > 6) {
      go(A_LAND, CL_LAND.len() + .1f, .06f);
      return;
    }
    dip = std::max(dip, sat((imp - 1.5f) / 5));
    go(A_MOVE, 0, .09f);  // dip: his knees give after a small hop, and he keeps his speed
  }
  // Vehicles push him about, and knock him down when they come fast enough. Returns true when he went flying.
  bool meetCars() {
    for (auto &c : cars.v) {
      if (!carNear(c, hero.p, .6f) || (c.id == ignoreCar && ignoreT > 0) || c.id == plat || c.id == target) continue;
      for (float h : {.32f, .85f, 1.4f}) {
        vec3 at = hero.p + vec3{0, h, 0}, n;
        float d = carBall(c, at, .28f, n);
        if (d <= 0) continue;
        vec3 l = c.local(at);
        if (c.up().y > .8f && c.at({l.x, bodyTop(c.kind, clampf(l.x, -c.s().half.x, c.s().half.x)), l.z}).y < hero.p.y + .42f) continue;
        vec3 f = flat(n);
        if (len(f) < .2f) f = flat(hero.p - c.p);
        f = norm(f);
        vec3 cv = carVel(c, at);
        float close = dot(cv - hero.v, f), own = dot(cv, f);
        if (close > 3.4f && own > 2.4f) {
          bool two = c.s().cls != VC_CAR;
          hero.hurt(std::max(0.f, close - 4) * (two ? .018f : .030f));
          gEvents.push(EV_PED_HIT, at, close, -2, c.driver);
          if (c.s().cls == VC_CAR) c.bleed(at, close);
          shake = std::max(shake, sat(close / 12));
          vec3 v = f * (own * 1.05f) + flat(cv) * .25f + vec3{0, 1.2f + own * .16f, 0};
          vec3 sp = cross(f, vec3{0, 1, 0}) * -(.8f + own * .22f);
          thrown(v, sp);
          snd.play(SX_CRASH, .4f, 0, 1.2f);
          return true;
        }
        {
          vec3 q = hero.p + f * std::min(d, .07f), z;
          W.collide(q, .29f, .43f, 1.62f, z);
          hero.p = q;
        }
        float in = dot(hv, f);
        if (in < 0) hv -= f * in;
      }
    }
    return false;
  }
  void walkOn(float dt) {  // one step of the body through the world: walls, floors, kerbs, drops
    kickCones(hero.p, hv, DR_PLAYER);
    vec3 p0 = hero.p, p = p0 + hv * dt, n;
    if (plat >= 0) {
      Vehicle &c = cars.v[plat];
      if (!c.on || c.gen != platGen || c.up().y < .75f)
        plat = -1;
      else {
        vec3 q = c.at(platP), d = q - hero.p;
        p += flat(d);
        p0.y = hero.p.y = q.y;
      }
    }
    const float step = ground ? .43f : .22f;
    const vec3 want = hv;
    for (int i = 0; i < 2; i++)
      if (W.collide(p, .29f, step, 1.62f, n)) {
        float vn = dot(hv, n);
        if (vn < 0) hv -= n * vn;
      }
    if (!ground || len(want) < .4f || len(flat(p0 - heldP)) > .06f) {
      heldP = p0;
      heldT = 0;
    } else
      heldT += dt;
    if ((poleT -= dt) <= 0) {
      poleS = 0;
      if (heldT > .2f) poleT = .9f;
    }  // a parked car may push him back against the pole: then he keeps to the side he picked
    if (ground && len(want) > .08f && (poleT > 0 || len(flat(p - p0)) < .3f * len(want) * dt))
      for (int i : W.list(p, .6f)) {  // held up by a pole: round it on the side with room
        const Solid &o = W.sol[i];
        if (std::max(o.hx, o.hz) > .3f || o.top(0) < p.y + step) continue;
        vec3 c{o.cx, p.y, o.cz}, w = norm(want), t{-w.z, 0, w.x}, z;
        if (poleT > 0 && dot(c - p, w) < 0) continue;
        if (poleS)
          t = t * poleS;
        else {
          if (dot(p - c, t) < 0) t = -t;
          if (!roomAt(c + t * (.34f + std::max(o.hx, o.hz)))) t = -t;
          if (poleT > 0) poleS = t.x * -w.z + t.z * w.x;
        }
        vec3 a = norm(p - c), b{-a.z, 0, a.x};
        if (dot(b, t) < 0) b = -b;
        p = p0 + b * (1.9f * dt);
        W.collide(p, .29f, step, 1.62f, z);
        hv = want;
        break;
      }
    if (!ground) {
      vec3 q = p, z;
      if (W.collide(q, .2f, step, 1.62f, z) && len(q - p) > .06f)
        for (int k = 0; k < 9; k++) {  // squeezed between a ledge and a wall on the way down: onto the ledge
          q = k < 8 ? hero.p + vec3{cosf(k * PI / 4), 0, sinf(k * PI / 4)} * .34f : hero.p;
          q.y = floorAt(q, hero.p.y + .45f);
          if (k < 8 && (q.y < hero.p.y - .05f || !roomAt(q))) continue;
          p.x = q.x;
          p.z = q.z;
          hv = {0, 0, 0};
          if (k < 8) {
            hero.p.y = q.y;
            vy = 0;
          }
          break;
        }
    }
    if (terrainY(p.x, p.z) > hero.p.y + .7f && terrainFlat(p.x, p.z)) {
      p.x = p0.x;
      p.z = p0.z;
      hv = {0, 0, 0};
    }
    p.x = clampf(p.x, MAP_X0 - 5.4f, MAP_X1 - 3);
    p.z = clampf(p.z, MAP_Z0 - 3.4f, MAP_Z1 + 3.4f);
    for (auto &q : life.npc)
      if (q.on && q.mode != Life::M_GRABBED) {
        vec3 d = flat(p - q.p);
        float l = len(d);
        if (l < .46f && l > .01f && fabsf(p.y - q.p.y) < 1.2f) p += d * ((.46f - l) * .5f / l);
      }
    int who = -1;
    float cg = carsGround(p, hero.p.y + step + .02f, &who);
    Ground g = W.ground(p.x, p.z, hero.p.y + step + .02f);
    slope = g.n;
    bool onCar = cg > g.y;
    float gy = onCar ? cg : g.y;
    if (onCar) slope = {0, 1, 0};
    if (!onCar) who = -1;
    if (ground) {
      if (gy < hero.p.y - (slope.y < .95f ? .5f : .30f)) {
        p.y = hero.p.y;
        hero.v = (p - p0) / dt;
        hero.p = p;
        vy = 0;
        fall();
        return;
      }
      visY = clampf(visY + hero.p.y - gy, -.5f, .5f);
      p.y = gy;
      if (slope.y < .72f) {
        vec3 dn = norm(flat(slope));
        hv += dn * (11 * (1 - slope.y) * 2.2f * dt);
      }
    } else {
      if (vy > 0 && W.ray(hero.p + vec3{0, 1.4f, 0}, {0, 1, 0}, .25f) < .25f) vy = 0;
      vy -= 11.6f * dt;
      p.y = hero.p.y + vy * dt;
      airTop = std::max(airTop, p.y);
      if (p.y <= gy) {
        p.y = gy;
        float imp = -vy;
        hero.v = (p - p0) / dt;
        hero.p = p;
        if (who >= 0) {
          platP = cars.v[who].local(p);
          plat = who;
          platGen = cars.v[who].gen;
          hv -= flat(cars.v[who].v);
          imp = std::max(0.f, imp + cars.v[who].v.y);
        }
        landed(imp);
        return;
      }
    }
    hero.v = (p - p0) / dt;
    hero.p = p;
    if (who >= 0) {
      platP = cars.v[who].local(p);
      if (plat != who) {
        plat = who;
        platGen = cars.v[who].gen;
        hv -= flat(cars.v[who].v);
      }
    } else {
      if (plat >= 0) hv += flat(cars.v[plat].v);
      plat = -1;
    }
  }
  // Speed and heading from what is asked for. want: direction on the ground, length 0..1; top: speed to reach.
  void steerBody(vec3 want, float top, float dt, bool strafe) {
    float w = len(want), y0 = hero.yaw, s0 = len(hv);
    vec3 to;
    if (strafe || optics.live) {
      to = want * top;
      float ay = optics.live && !strafe ? atan2f(hero.look.z, hero.look.x) : atan2f(aimDir.z, aimDir.x);
      hero.yaw = lerpAng(hero.yaw, ay, 1 - expf(-14 * dt));
    } else if (w > .1f) {
      float d = wrapPi(atan2f(want.z, want.x) - hero.yaw), rate = lerpM(13.f, 8.f, sat(s0 / 7));
      hero.yaw += clampf(d * (1 - expf(-rate * dt)), -11 * dt, 11 * dt);
      to = yawDir(hero.yaw) * (top * lerpM(.25f, 1, smooth(-.3f, .6f, cosf(d))));
    }
    float k = !ground ? 3.5f : w > .1f ? 22 : 17;
    if (slope.y < .72f) k = 5;
    vec3 dv = to - hv;
    float l = len(dv);
    hv += l > k * dt ? dv * (k * dt / l) : dv;
    hero.yaw = wrapPi(hero.yaw);
    float s1 = len(hv);
    lean = damp(lean, strafe ? 0 : clampf(wrapPi(hero.yaw - y0) / dt * s1 * .018f, -.28f, .28f), 9, dt);
    acc = damp(acc, clampf((s1 - s0) / dt / 22, -1, 1) * (strafe ? 0 : 1), 9, dt);
  }
  vec3 wish(const Input &in) const {
    vec3 c = norm(flat(hero.look)), w = c * axis(in, K_UP, K_DOWN) + vec3{-c.z, 0, c.x} * axis(in, K_RIGHT, K_LEFT);
    float l = len(w);
    return l > 1 ? w / l : w;
  }
  void onFoot(const Input &in, float dt) {
    if (in.hit[K_RESET] && ground && act == A_MOVE && len(hv) < .6f && sinceMode > 1) {
      vec3 p = hero.p;
      float y = hero.yaw;
      if (Skater::sidewalk(p, y)) {
        toFoot(p, y);
        return;
      }
    }  // R: out of a corner he cannot climb out of
    nearVeh = canEnter();
    if (in.hit[K_ENTER] && sinceMode > .2f && act != A_CLIMB && act != A_FENCE && nearVeh >= 0) {
      beginEnter(nearVeh);
      return;
    }
    deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - dt;
    if (deckBuf > 0 && sinceMode > .2f && ground && act == A_MOVE && plat < 0) {
      toBoard();
      return;
    }  // asked for in the air: under his feet when he comes down
    if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
      climbing(dt);
      return;
    }
    vec3 w = wish(in);
    arms(in, dt);
    if (hero.mode != PM_FOOT) return;
    mouseT = in.mx != 0 || in.my != 0 ? 3 : mouseT - dt;
    turn = aiming && in.down[K_Q] && lockNpc < 0 && lockCar < 0 && lockUnit < 0 && mouseT < 0 ? axis(in, K_RIGHT, K_LEFT) : 0;
    if (turn != 0) {
      vec3 c = norm(flat(hero.look));
      w = c * dot(w, c);
    }
    float wl = len(w);
    sneaking = in.down[K_X] && ground;
    bool sprint = in.down[K_MANUAL] && wl > .1f && !aiming && windedT <= 0;
    if (sprint) {
      hero.stamina -= dt / (Chrome::rig.active(Chrome::TENDON)?24:14);
      if (hero.stamina <= 0) {
        hero.stamina = 0;
        windedT = 2.5f;
      }
    } else
      hero.stamina = std::min(1.f, hero.stamina + dt / 9);
    windedT -= dt;
    const bool boost=Chrome::rig.active(Chrome::TENDON);
    float top = sneaking ? 1.6f : aiming ? 2.3f : sprint ? (boost?9.25f:7.1f) : 4.0f;
    if(Chrome::rig.slow>0)top*=1.46f;
    if (slope.y < .9f) top *= lerpM(.55f, 1.f, sat((slope.y - .6f) / .3f));
    if(act!=A_HIT || hero.weapon==WP_SAW || feel.stop<=0)actT+=dt;
    if (act == A_ROLL) {
      hv = yawDir(hero.yaw) * lerpM(4.6f, 3.4f, sat(actT / actD));
      if (actT > actD) go(A_MOVE, 0, .15f);
    } else if (act == A_LAND) {
      steerBody(w, top * lerpM(.25f, .9f, sat(actT / actD)), dt, false);
      if (actT > actD || (wl > .1f && actT > actD * .45f)) go(A_MOVE, 0, .16f);
    } else if (act == A_HIT) {
      hv = damp(hv, yawDir(hero.yaw) * (actT < actD * .45f ? lungeV : 0), 12, dt);
    } else
      steerBody(w, top, dt, aiming);
    if (in.hit[K_OLLIE] && ground && act != A_ROLL && act != A_HIT) {
      Ledge l;
      vec3 d = wl > .1f ? norm(w) : yawDir(hero.yaw);
      float sp = len(hv);
      if (findLedge(d, .75f + sp * .16f, 2.35f, l)) {
        startClimb(l);
        return;
      }
      vy = (sprint ? 4.9f : 4.55f)*(boost?1.26f:1.f);
      if(boost){Chrome::rig.spring=.34f;snd.play(SX_SPRING,.36f,0,sprint?1.07f:.93f);}
      ground = false;
      airT = 0;
      airTop = hero.p.y;
      if (plat >= 0) hv += flat(cars.v[plat].v);
      plat = -1;
      go(A_AIR, 0, .10f);
      snd.play(SX_PUSH, .3f, 0, 1.3f);
    }
    if (act == A_AIR) {
      airT += dt;
      if (!in.down[K_OLLIE] && vy > 2.4f) vy = damp(vy, 2.4f, 10, dt);
      if (airT > .14f && vy < 3 && (in.down[K_OLLIE] || wl > .1f)) {
        Ledge l;
        vec3 d = wl > .1f ? norm(w) : yawDir(hero.yaw);
        if (dot(d, yawDir(hero.yaw)) > .5f && findLedge(d, .62f, 1.95f, l) && l.h > .55f) {
          startClimb(l);
          return;
        }
      }
    }
    float gait = len(hv);
    walkOn(dt);
    if (hero.mode != PM_FOOT || meetCars()) return;
    phase += gait * dt * TAU / strideOf(gait);
    step_(gait);
    float wy = waterY(hero.p.x, hero.p.z);
    if (wy > hero.p.y + 1.15f) {
      swim0();
      return;
    }
    idleT = gait > .1f || aiming || act != A_MOVE || holdT > 0 || sneaking || heavy() ? 0 : idleT + dt;  // nobody stretches with a running saw in his hand
    if (hero.weapon != WP_FISTS && idleT > 9 && idleClip < 0) {
      idleClip = r.i(3);
      actT = 0;
      blend(.25f);
    }
    if (idleClip >= 0 && (hero.weapon == WP_FISTS || idleT == 0 || actT > idler().len())) {
      idleClip = -1;
      idleT = 0;
      if (act == A_MOVE) blend(.25f);
    }
  }
  const Clip &idler() const {
    static const Clip *c[] = {&CL_STRETCH, &CL_WATCH, &CL_SHAKE};
    return *c[idleClip];
  }
  void step_(float v) {
    float a = phase / PI;
    if (act == A_MOVE && v > .8f && floorf(a) != floorf(a - v * DT * 2 / strideOf(v))) {
      Ground g = W.ground(hero.p.x, hero.p.z, hero.p.y + .1f);
      float wet = waterY(hero.p.x, hero.p.z) > hero.p.y ? 1.f : 0;
      snd.step(g.surf, wet > 0 || gEnv.wet > .6f, v);
      if (wet > 0) fx.splash({hero.p.x, waterY(hero.p.x, hero.p.z), hero.p.z}, .4f);
    }
  }  // a footfall every half cycle

  // ---- in the water ----
  void swim0() {
    float v = -vy;
    mode(PM_SWIM);
    act = A_MOVE;
    actT = 0;
    float wy = waterY(hero.p.x, hero.p.z);
    if (v > 3) {
      fx.splash({hero.p.x, wy, hero.p.z}, std::min(3.5f, 1 + v * .12f));
      snd.play(SX_SPLASH, std::min(1.f, .3f + v * .05f));
      gEvents.push(EV_SPLASH, hero.p, v, -1, 0);
    }
    vy = -std::min(v, 9.f) * .5f;
    ground = false;
    plat = -1;
    aiming = false;
    aimW = 0;
    blend(.3f);
  }
  void swimming(const Input &in, float dt) {
    if (act == A_CLIMB || act == A_FENCE) {
      climbing(dt);
      if (act != A_CLIMB && act != A_FENCE) mode(PM_FOOT);
      return;
    }
    vec3 w = wish(in);
    float wl = len(w);
    bool fast = in.down[K_MANUAL] && windedT <= 0 && wl > .1f;
    if (fast) {
      hero.stamina -= dt / 10;
      if (hero.stamina <= 0) windedT = 3;
    } else
      hero.stamina = std::min(1.f, hero.stamina + dt / 14);
    windedT -= dt;
    const float top = fast ? 3.3f : 2.1f;
    if (wl > .1f) hero.yaw = lerpAng(hero.yaw, atan2f(w.z, w.x), 1 - expf(-4 * dt));
    vec3 to = yawDir(hero.yaw) * (wl > .1f ? top : 0);
    hv = damp(hv, to, 2.4f, dt);
    float wy = waterY(hero.p.x, hero.p.z), rest = wy - (wl > .1f ? 1.27f : 1.36f) + .03f * sinf(clock * 1.7f);
    vec3 p = hero.p + hv * dt, n;
    W.collide(p, .30f, .35f, 1.5f, n);
    if (dot(hv, n) < 0) hv -= n * dot(hv, n);
    float ny = waterY(p.x, p.z);
    if (ny < -100 || terrainY(p.x, p.z) > wy + .1f) {
      p = hero.p;
      hv *= .5f;
    }
    vy = damp(vy + clampf(rest - hero.p.y, -1, .8f) * 14 * dt, 0, 2.6f, dt);
    p.y = std::max(hero.p.y + vy * dt, W.ground(p.x, p.z, hero.p.y + .4f).y);
    hero.v = (p - hero.p) / dt;
    hero.p = p;
    phase += dt * (wl > .1f ? (fast ? 7.2f : 5.0f) : 3);
    actT += dt;
    if (meetCars()) return;
    float g = W.ground(p.x, p.z, p.y + .5f).y;
    if (g > wy - 1.05f && p.y < g + .1f) {
      mode(PM_FOOT);
      act = A_MOVE;
      ground = true;
      vy = 0;
      hero.p.y = g;
      blend(.35f);
      return;
    }
    if (fmodf(clock, .5f) < dt && wl > .1f)
      fx.burst({p.x + cosf(hero.yaw) * .6f, wy, p.z + sinf(hero.yaw) * .6f}, hv * .4f + vec3{0, .8f, 0}, 7, .9f, {.86f, .93f, 1}, .5f, .02f, Fx::DROP, 9.8f,
               .5f);
    if ((in.hit[K_OLLIE] || (wl > .1f && fmodf(clock, .2f) < dt)) && climbOut(wl > .1f ? norm(w) : yawDir(hero.yaw))) return;
    if (in.hit[K_ENTER]) {
      nearVeh = canEnter();
    }
  }
  // Up a bank, a pier or the river wall. The land's own edge has no solid, so it is found by its height.
  bool climbOut(vec3 d) {
    Ledge l;
    if (findLedge(d, .8f, 2.7f, l) && !l.over) {
      startClimb(l);
      hero.mode = PM_SWIM;
      return true;
    }
    for (float a : {0.f, .6f, -.6f, 1.2f, -1.2f}) {
      vec3 e{d.x * cosf(a) - d.z * sinf(a), 0, d.x * sinf(a) + d.z * cosf(a)};
      for (float s = .2f; s < .95f; s += .15f) {
        vec3 q = hero.p + e * s;
        float y = W.ground(q.x, q.z, hero.p.y + 6.6f).y;
        if (y < hero.p.y + 1.3f) continue;
        vec3 z = q + e * .45f;
        z.y = floorAt(z, y + .3f);
        l = Ledge();
        l.edge = {q.x, y, q.z};
        if (fabsf(z.y - y) > .4f || !roomAt(z)) {  // a railing on top of the wall: over that as well
          int s1, c1;
          const vec3 f = q - e * .2f;
          float t = cast({f.x, y + .5f, f.z}, e, 1.5f, &s1, &c1);
          if (s1 < 0) break;
          const Solid &g = W.sol[s1];
          float u, v;
          vec3 h = f + e * (t + .03f);
          g.local(h.x, h.z, u, v, .1f);
          float top = g.top(clampf(u, -g.hx, g.hx));
          if (top > y + 1.4f) break;
          for (float b = .45f; b < 1.3f && !l.over; b += .2f) {
            z = f + e * (t + b);
            z.y = floorAt(z, y + .3f);
            l.over = fabsf(z.y - y) < .4f && roomAt(z);
          }
          if (!l.over) break;
          l.edge = {h.x, top, h.z};
        }
        l.n = -e;
        l.land = z;
        l.h = l.edge.y - hero.p.y;
        startClimb(l);
        hero.mode = PM_SWIM;
        return true;
      }
    }
    return false;
  }

  // ---- fists, bat and guns ----
  float lungeV = 0, stow = 0, stowT = 0;  // stow: the board is under his arm at 0 and on his back at 1
  vec3 chestOf(int i) const {
    const auto &n = life.npc[i];
    if (i < NPC_N && n.rag >= 0) return life.rag[n.rag].p[J_CHEST];
    if (i >= NPC_N && police.a[i - NPC_N].rag >= 0) return police.rag[police.a[i - NPC_N].rag].p[J_CHEST];
    return n.p + vec3{0, n.rag >= 0 ? .25f : 1.15f, 0};
  }
  bool gunOut() const { return isGun(hero.weapon); }
  // Match Police::trace without ever mixing a tactical ID into the
  // pedestrian pool. Manual aim and optic rays retain their exact hit point.
  bool enforcementAim(int id,vec3 &at)const {
    if(NW::active())return NW::fieldAim(id,at);
    if(id<0||id>=20||police.suppressed())return false;
    if(id<8){
      const MachineS &m=id<5?(const MachineS&)police.warden[id]:
         id<7?(const MachineS&)police.watcher[id-5]:(const MachineS&)police.heli;
      if(!m.on||m.dead||(id<5&&!m.angry)||(id==7&&police.heli.down))return false;
      at=m.p+vec3{0,id<5?2.1f:0.f,0};
    }else{
      const auto &n=police.team[id-8];
      if(!n.on||n.out)return false;
      at=n.p+vec3{0,1.15f-n.crouch*.48f,0};
    }
    return true;
  }
  // The person or vehicle nearest to a direction, preferring people.
  bool pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car, int *unit=nullptr) const {
    float best = 1e9f;
    npc = car = -1;
    for (int i = 0; i < NPC_ALL; i++) {
      if (!life.npc[i].on || life.npc[i].rag >= 0) continue;
      if(i>=NPC_N && LCCrew::isAlly(police.a[i-NPC_N]))continue;
      vec3 e = chestOf(i) - o;
      float l = len(e);
      if (l > range || l < .1f) continue;
      float c = dot(e / l, d);
      if (c < cone || !W.clear(o, chestOf(i))) continue;
      float s = l * .04f + (1 - c) * 4;
      if (s < best) {
        best = s;
        npc = i;
      }
    }
    if(unit){
      *unit=-1;
      if(gunOut()&&(police.tier>=2||NW::active()))for(int i=NW::active()?20:0;i<(NW::active()?24:20);++i){
        vec3 p;
        if(!enforcementAim(i,p))continue;
        float l=len(p-o);
        if(l<.1f||l>range)continue;
        float c=dot((p-o)/l,d);
        float score=l*.04f+(1-c)*4-(NW::active()?1.5f:0.f);
        if(c<cone||score>=best||!W.clear(o,p))continue;
        best=score;npc=-1;*unit=i;
      }
      if(*unit>=0)return true;
    }
    if (npc < 0)
      for (auto &c : cars.v) {
        if (!c.on || c.id == hero.veh) continue;
        vec3 e = c.at({0, c.s().cy, 0}) - o;
        float l = len(e);
        if (l > range) continue;
        float q = dot(e / l, d);
        if (q < cone) continue;
        float s = l * .04f + (1 - q) * 4;
        if (s < best) {
          best = s;
          car = c.id;
        }
      }
    return npc >= 0 || car >= 0;
  }
  // How far a ray goes until it meets somebody who stands at p and is h tall. 0: it begins inside him. 1e9: it goes past him.
  static float body(vec3 o, vec3 d, vec3 p, float h) {
    const float a = std::max(1e-6f, d.x * d.x + d.z * d.z), x = o.x - p.x, z = o.z - p.z, b = x * d.x + z * d.z, q = b * b - a * (x * x + z * z - .27f * .27f);
    if (q < 0) return 1e9f;
    const float y = fabsf(d.y) < 1e-6f ? 1e-6f : d.y, feet = (p.y - o.y) / y, crown = (p.y + h - o.y) / y;
    const float in = std::max((-b - sqrtf(q)) / a, std::min(feet, crown)), out = std::min((sqrtf(q) - b) / a, std::max(feet, crown));
    return out < std::max(in, 0.f) ? 1e9f : std::max(in, 0.f);
  }
  float bodyOf(int i, vec3 o, vec3 d) const { return body(o, d, life.npc[i].p, life.npc[i].rag >= 0 ? .45f : 1.8f); }
  // What is in the middle of the picture, for a gun: the first thing its bullet would stop at. A rocket goes through wire.
  vec3 sighted(vec3 eye) const {
    const vec3 f = hero.look, o = optics.live ? eye + f * .01f : camHub + f * (dot(eye - camHub, f) + .3f), e = o - eye;  // from just in front of him
    float wall = 120, wire;
    // Thin things count, unless one stands between him and the line of the camera, which then looks along the other side of a fence.
    if (W.ray(eye, norm(e), len(e), true, nullptr, &wire) >= len(e)) wall = W.ray(o, f, wall, true, nullptr, hero.weapon == WP_RPG || wire < len(e) ? &wire : nullptr);
    const float land = W.sight(o, f, wall);
    int in = -1;
    wall = carsRay(o, f, land, &in);
    if (wall <= 0 && hero.weapon != WP_RPG) wall = carsRay(o, f, land, nullptr, in);  // it begins inside the van beside him. A rocket would graze the van
    float t = wall;
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on) t = std::min(t, bodyOf(i, o, f));
    police.trace(o,f,t);
    const vec3 at = o + f * t;
    return t == wall && dot(at - eye, f) < 1 ? eye + f * 20 : at;
  }
  vec3 muzzle() const {
    if (longGun()) {
      mat4 x;
      if (fist(sk, hero.weapon, toolDir(), x)) return xform(x, hero.weapon == WP_RAIL ? vec3{.706f, 0, .108f} : vec3{.730f, 0, .0755f});
    }
    vec3 h = sk.j[J_HAR];
    return h + aimDir * (hero.weapon == WP_SMG ? .36f : .24f) + vec3{0, .08f, 0};
  }
  void arms(const Input &in, float dt) {
    for (int i = 0; i < WP_N; i++) {
      const int k = i == WP_BAT && hero.has[WP_SAW] && (hero.weapon == WP_BAT || !hero.has[WP_BAT]) ? WP_SAW : i;  // [2] again: from the bat to the saw
      if (in.hit[K_1 + i] && hero.has[k] && hero.weapon != k) {
        railCharge = 0;
        pumpAge = 1;
        hero.weapon = k;
        snd.play(isGun(k) ? SX_RELOAD : SX_CATCH, .5f, 0, k == WP_RPG ? .7f : 1);
      }
    }
    feel.step(dt,hero.weapon);
    braced=in.down[K_AIM] || in.down[K_Q];
    loading(dt);
    fireT -= dt*(Chrome::rig.slow>0?1.62f:1.f);
    holdT = std::max(0.f, holdT - dt);
    flashT = std::max(0.f, flashT - dt);
    kick = damp(kick, 0, 14, dt);
    const bool free = act == A_MOVE || act == A_AIR;
    vec3 eye = optics.live ? optics.eye() : hero.p + vec3{0, 1.45f, 0};
    if (in.hit[K_Q]) {
      int n0 = lockNpc;
      if (!pick(eye, norm(flat(hero.look)), 42, .55f, lockNpc, lockCar,&lockUnit)) pick(eye, yawDir(hero.yaw), 42, .2f, lockNpc, lockCar,&lockUnit);
      if (lockNpc >= 0 && lockNpc == n0) pick(eye, yawDir(hero.yaw), 42, .55f, lockNpc, lockCar,&lockUnit);
    }
    const bool tube = hero.weapon == WP_RPG, saw = hero.weapon == WP_SAW, bore = saw && sawT > .8f && (in.down[K_KICK] || in.down[K_FIRE]);
    // A gun that was fired with the mouse goes on pointing where he looks for as long as it is up. The keys leave it on what they had picked.
    const bool click = in.down[K_AIM] || in.down[K_FIRE] || in.hit[K_FIRE];
    bool fire = gunOut() && (((hero.weapon == WP_SMG || hero.weapon == WP_SHOTGUN) ? in.down[K_KICK] || in.down[K_FIRE] : in.hit[K_KICK] || in.hit[K_FIRE]));
    if (pumpAge < 1) {
      const float prev = pumpAge;
      pumpAge = std::min(1.f, pumpAge + dt / under::IRON[under::AR_SHOTGUN].gap);
      if (prev < .27f && pumpAge >= .27f) {
        snd.play(SX_RACK,.75f);
        if(hero.weapon==WP_SHOTGUN)ejectCase(muzzle(),aimDir,true);
      }
    }
    if (hero.weapon == WP_RAIL && hero.ammo[WP_RAIL] > 0) {
      const bool down = in.down[K_KICK] || in.down[K_FIRE];
      fire = false;
      if (free && fireT <= 0 && down) {
        if (railCharge <= 0) snd.play(SX_RAILCHARGE, .75f);
        railCharge = std::min(1.f, railCharge + dt / .72f);
        fire = railCharge >= 1;
        byMouse = click;
      } else if (free && fireT <= 0 && railCharge > .35f && !down)
        fire = true;
      else
        railCharge = 0;
    } else railCharge = 0;
    if (fire) byMouse = click;
    bool q = in.down[K_Q], mouse = (optics.live && !q && gunOut() && (fire || wantT > 0)) || in.down[K_AIM] || (click && (gunOut() || saw)) || (byMouse && gunOut() && (holdT > 0 || wantT > 0));
    vec3 lockedAt{};
    if(!q||!gunOut()||!enforcementAim(lockUnit,lockedAt)||len(lockedAt-eye)>55)lockUnit=-1;
    if (!q || (lockNpc >= 0 && (!life.npc[lockNpc].on || len(chestOf(lockNpc) - eye) > 55)) || (lockCar >= 0 && !cars.v[lockCar].on)) lockNpc = lockCar = -1;
    if (int a, b; lockNpc >= NPC_N && life.npc[lockNpc].rag >= 0 && pick(eye, aimDir, 42, .55f, a, b) && a >= NPC_N)
      lockNpc = a;  // one policeman down: on to the next
    if (tube && fire && loaded && free) wantT = .6f;
    wantT = tube ? wantT - dt : 0;
    if (tube) fire = wantT > 0 ? aimW > .86f : fire && !loaded;  // it has to be on the shoulder first
    aiming = free && (q || mouse || wantT > 0 || bore || (gunOut() && (holdT > 0 || railCharge > 0 || fire)));
    sighting = q || in.down[K_AIM] || (mouse && gunOut());
    if (aiming) {
      vec3 at;
      if (lockUnit >= 0)at=lockedAt;
      else if (lockNpc >= 0)
        at = chestOf(lockNpc);
      else if (lockCar >= 0)
        at = cars.v[lockCar].at({0, cars.v[lockCar].s().cy, 0});
      else if (mouse && gunOut())
        at = sighted(eye);
      else if (mouse) {
        float t = W.ray(camEye + hero.look * 2.2f, hero.look, 120);
        int c = -1;
        t = carsRay(camEye + hero.look * 2.2f, hero.look, t, &c);
        at = camEye + hero.look * (t + 2.2f);
        if (dot(at - eye, hero.look) < 2) at = eye + hero.look * 20;
      } else {
        int n, c, unit;
        vec3 f = q ? norm(flat(hero.look)) : yawDir(hero.yaw);
        at = eye + f * 30 - vec3{0, .1f, 0};
        if (fire && pick(eye, f, 30, .91f, n, c,&unit)) {
          if(unit>=0)enforcementAim(unit,at);
          else at = n >= 0 ? chestOf(n) : cars.v[c].at({0, cars.v[c].s().cy, 0});
        }
        else if (tube && !q)
          at = eye + norm(flat(hero.look)) * 40;
        else if (holdT > 0 && !q)
          at = aimAt;
      }
      // Offset the lock target and free-aim ray once, before muzzle parallax.
      if(gunOut() && (lockNpc>=0 || lockCar>=0 || mouse || fire || q)) {
        const vec3 line=at-eye;
        if(len2(line)>.0001f)at=eye+feel.direction(norm(line))*len(line);
      }
      aimAt = at;
      aimDir = norm(damp(aimDir, norm(at - eye), aimW < .1f || fire ? 1000 : 22, dt));  // at once for a shot, or one after a quick turn goes the old way
    }
    aimW = damp(aimW, aiming ? 1 : 0, aiming ? 16 : 9, dt);
    hero.aim = aimW;
    if (!gunOut() && aiming && lockNpc < 0 && !mouse && !q) aiming = false;
    sawing(bore && free, dt);
    if (fire && free && fireT <= 0) {
      if (tube && !loaded && hero.ammo[WP_RPG] > 0)
        fireT = .2f;
      else if (hero.ammo[hero.weapon] <= 0 || (tube && !loaded)) {
        snd.play(SX_CLICK, .5f);
        fireT = .35f;
      } else
        shoot();
    }
    bool hitK = !gunOut() && !saw && (in.hit[K_KICK] || in.hit[K_FIRE]), hitL = in.hit[K_HEEL];
    if (act == A_HIT) {
      if (hitK) queued = true;
      if (!struck && actT > clipHit) {
        struck = true;
        blow();
      }
      if (actT > actD * ((hero.weapon==WP_FISTS&&Chrome::blades())?.84f:.72f) && queued && clip != &CL_KICK) {
        queued = false;
        swing(false);
      } else if (actT > actD) {
        go(A_MOVE, 0, .18f);
        combo = 0;
      }
    } else if ((hitK || hitL) && (act == A_MOVE || (act == A_LAND && actT > .1f)) && ground) {
      queued = false;
      swing(hitL);
    }
  }
  float clipHit = 0;
  void swing(bool leg) {
    static const Clip *seq[] = {&CL_JAB, &CL_CROSS, &CL_HOOK};
    static const float at[] = {.08f, .125f, .19f};
    if (act != A_HIT) combo = 0;
    int n, c;
    if (lockNpc >= 0)
      n = lockNpc;
    else
      pick(hero.p + vec3{0, 1.3f, 0}, yawDir(hero.yaw), 2.6f, .1f, n, c);
    lungeV = 1.0f;
    if (n >= 0) {
      vec3 d = flat(life.npc[n].p - hero.p);
      float l = len(d);
      if (l < 3 && l > .05f) {
        hero.yaw = atan2f(d.z, d.x);
        lungeV = clampf((l - (leg ? 1.0f : .75f)) * 7, 0, 5);
      }
    }
    if (leg) {
      clip = &CL_KICK;
      clipHit = .20f;
    } else if (hero.weapon == WP_BAT) {
      clip = &CL_BAT;
      clipHit = .24f;
    } else {
      clip = seq[combo % 3];
      clipHit = at[combo % 3];
      combo++;
    }
    if(!leg && hero.weapon==WP_FISTS && Chrome::blades()){
      const bool finisher=clip==&CL_HOOK;
      clipHit=finisher?.22f:.16f;
      go(A_HIT,finisher?.62f:.48f,Chrome::rig.sleeve<.15f?.096f:.058f);
      struck=false;
      snd.play(finisher?SX_EDGE_RISE:SX_EDGE_CUT,finisher?.84f:.76f,clip==&CL_JAB?-.24f:.24f);
      return;
    }
    go(A_HIT, clip->len(), .07f);
    struck = false;
    snd.play(SX_SWING, .4f, 0, leg ? .8f : hero.weapon == WP_BAT ? .7f : 1.1f);
  }
  void blow() {  // the moment a fist, boot or bat arrives
    bool bat = clip == &CL_BAT, leg = clip == &CL_KICK;
    vec3 f = yawDir(hero.yaw), o = hero.p + vec3{0, leg ? .95f : 1.3f, 0};
    const bool edge=!bat&&!leg&&hero.weapon==WP_FISTS&&Chrome::blades();
    float reach = edge ? 1.84f : bat ? 1.55f : leg ? 1.25f : 1.05f;
    if(edge)Chrome::rig.stress(10);
    int bi = -1;
    float bd = reach + .2f;
    for (int i = 0; i < NPC_ALL; i++) {
      auto &n = life.npc[i];
      if (!n.on) continue;
      vec3 d = n.p - hero.p;
      float l = len(flat(d));
      if (l < bd && fabsf(d.y) < 1.2f && dot(norm(flat(d)), f) > .3f) {
        if(edge && W.ray(o,norm(flat(d)),l,true)<l-.16f)continue;
        bd = l;
        bi = i;
      }
    }
    float reachTo=W.ray(o,f,bd,true);
    int hcpd=police.trace(o,f,reachTo);
    if(hcpd>=0){
      police.strike(hcpd,o+f*reachTo,f,edge?1.2f:bat?.48f:leg?.3f:.16f,DR_PLAYER);
      feel.contact(.94f);shake=std::max(shake,.1f);
      snd.play(edge?SX_EDGE_BODY:SX_PUNCH,.72f);
      return;
    }
    if (bi >= 0) {
      bool down = life.npc[bi].rag >= 0;
      vec3 at = down ? chestOf(bi) : life.npc[bi].p + vec3{0, leg ? 1.0f : 1.4f, 0};
      float k = bat ? 5.5f : leg ? 4.4f : clip == &CL_HOOK ? 4.2f : 1.6f;
      if(edge){k=6.7f;feel.contact(1.13f);snd.play(SX_EDGE_BODY,.87f,clip==&CL_JAB?.16f:-.16f,clip==&CL_HOOK?.89f:1.f);shake=std::max(shake,.088f);}
      life.hit(bi, at, f * k + vec3{0, k * .22f, 0}, edge?1.16f:bat ? .5f : leg ? .3f : .15f);
      gEvents.push(EV_PUNCH, at, k, bi, 0);
      gEvents.push(EV_PED_HIT, at, k, bi, 0);
      if(edge)return;
      if(hero.weapon==WP_SAW) {
        snd.play(SX_PUNCH,.8f,0,bat?.8f:1);
        shake=std::max(shake,.10f);
      } else {
        const float strength=bat?1.12f:leg?1.f:clip==&CL_HOOK?.89f:.64f;
        feel.contact(strength);
        snd.play(SX_BATFLESH,.48f+.35f*strength,0,bat?.83f:leg?.98f:clip==&CL_HOOK?1.10f:1.28f);
        if(!bat)snd.play(SX_PUNCH,.31f,0,leg?.83f:1.12f);
      }
      return;
    }
    int c = -1;
    float t = carsRay(o, f, reach, &c);
    if (c >= 0) {
      cars.hurt(c, o + f * t, f, edge?.067f:bat ? .03f : .008f, 0);
      if(edge){feel.contact(.95f);snd.play(SX_EDGE_SOLID,.8f,0,.91f);}
      else snd.play(SX_THUD, .7f, 0, bat ? 1.2f : 1);
      if(!edge&&hero.weapon!=WP_SAW){feel.contact(bat?1:.6f);snd.play(SX_BATSTONE,bat?.62f:.29f,0,.85f);}
      gEvents.push(EV_PUNCH, o + f * t, 1, -1, 0);
      shake = std::max(shake, .08f);
      return;
    }
    if (W.ray(o, f, reach, true) < reach) {
      if(edge){feel.contact(.82f);snd.play(SX_EDGE_SOLID,.69f,0,1.08f);}
      else snd.play(SX_THUD, .4f, 0, 1.4f);
      if(!edge&&hero.weapon!=WP_SAW){feel.contact(bat?.92f:.53f);snd.play(SX_BATSTONE,bat?.59f:.24f);}
      gEvents.push(EV_PUNCH, o, .5f, -1, 0);
    }
  }
  // ---- the launcher ----
  // Where the thing in the right fist is: x along it, z up. aim: which way it points, or zero to follow the forearm.
  static bool fist(const Skel &k, int w, vec3 aim, mat4 &X) {
    vec3 h = k.j[J_HAR], fd = norm(h - k.j[J_ELR]), pm = k.j[J_PMR] - h;
    if (len(pm) < .05f) pm = restPalm(fd, cross(norm(k.j[J_CHEST] - k.j[J_PELVIS]), norm(k.j[J_SHR] - k.j[J_SHL])), {0, 1, 0}, 1);
    pm = norm(pm);
    vec3 x = projPlane(fd, pm);
    if (len(x) < .1f) return false;
    x = norm(x);
    vec3 z = cross(-pm, x), o = h + x * .075f + pm * .028f;
    if (w >= WP_PISTOL && len(aim) > .1f) {
      o = w >= WP_RPG ? h + x * .070f + pm * .030f : h + fd * .06f + pm * .028f;  // the big ones sit where the fingers close, however the wrist is bent
      x = norm(lerpM(x, norm(aim), sat(len(aim))));
      z = norm(projPlane({0, 1, 0}, x));
    }
    X = frame(x, cross(z, x), z, o);
    if (w == WP_SAW) X = X * mTrans(-SAW_GRIP);
    return true;
  }
  float loadW() const { return loadT < 0 ? 0 : smooth(0, .30f, loadT) * smooth(LOAD, LOAD - .35f, loadT); }  // how far the tube is off the shoulder for a new round
  vec3 toolDir() const {
    const vec3 U{0, 1, 0}, F = yawDir(hero.yaw), rt = cross(F, U);
    if (longGun()) return norm(lerpM(norm(F - rt * .47f - U * .32f), norm(aimDir+U*(.155f*feel.lift())), smooth(.05f, .95f, aimW)));
    if (hero.weapon == WP_RPG) {
      const float l = loadW();
      const vec3 d = lerpM(norm(F * .90f + U * .34f - rt * .36f), aimDir, smooth(.05f, .95f, aimW * (1 - l)));
      return norm(lerpM(d, F * .74f + U * .62f - rt * .22f, l));
    }
    vec3 d = norm(F * .94f - rt * .20f - U * .16f);
    if (kerf.on && kerf.idle < .2f)
      d = lerpM(d, norm(kerf.at - (hero.p + U * (1.0f + (kerf.at.y - hero.p.y - 1.1f) * .35f) + F * .22f + rt * .10f)), aimW);
    else
      d = lerpM(d, norm(aimDir - rt * .03f), aimW);
    return norm(d);
  }
  void loading(float dt) {
    if (hero.weapon != WP_RPG) {
      loadT = -1;
      return;
    }
    if (loaded || hero.ammo[WP_RPG] <= 0) return;
    if (loadT < 0) {
      if (fireT > 0 || kick > .2f) return;
      loadT = 0;
    }
    const float a = loadT;
    loadT += dt;
    auto at = [&](float t) { return a < t && loadT >= t; };
    if (at(.12f)) snd.play(SX_CATCH, .5f, 0, .75f);
    if (at(1.12f)) snd.play(SX_SLIDE,.72f,0,.65f);
    if (at(1.30f)) snd.play(SX_CLANK, .35f, 0, 1.5f);
    if (loadT >= LOAD) {
      loadT = -1;
      loaded = true;
    }
  }
  void rocket() {
    mat4 X;
    if (!fist(sk, WP_RPG, toolDir(), X)) return;
    hero.ammo[WP_RPG]--;
    loaded = false;
    wantT = 0;
    fireT = .75f;
    holdT = .7f;
    kick = 1;
    flashT = .07f;
    vec3 m = xform(X, {LAUNCH_X + .20f, 0, LAUNCH_Z}), tail = xform(X, {NOZZLE_X, 0, LAUNCH_Z}), eye = optics.live ? optics.eye() : hero.p + vec3{0, 1.5f, 0}, d = norm(aimAt - m);
    if (dot(d, aimDir) < .93f) d = aimDir;
    d=feel.deviate(d,feel.cone(stance()));
    const vec3 e = m - eye;
    const float l = len(e), free_ = W.ray(eye, e / l, l, true);
    if (free_ < l) m = eye + e * (std::max(0.f, free_ - .06f) / l);  // the mouth is through a wall already
    havoc.launch(m, d, DR_PLAYER);
    snd.play(SX_ROCKET, 1, 0, r.r(.96f, 1.04f));
    discharge(m,d);
    fx.backblast(tail, -d);
    gEvents.push(EV_SHOT, m, 1, -1, DR_PLAYER);
    shake = std::max(shake, .34f);
    for (int i = 0; i < NPC_ALL; i++) {  // and whoever stood behind him
      if (!life.npc[i].on) continue;
      const vec3 q = chestOf(i) - tail;
      const float L = len(q);
      if (L > 3.4f || dot(q, -d) < L * .80f) continue;
      life.hit(i, chestOf(i), -d * (7 - L) + vec3{0, 1.6f, 0}, .30f);
      gEvents.push(EV_PED_HIT, chestOf(i), 5, i, DR_PLAYER);
    }
  }

  // ---- the saw ----
  // The way round a doorway: up one side, across, and down the other. u: 0..1.
  static vec3 round(const Breach &b, float u) {
    const float w = .58f, lo = -1.08f, hi = 1.08f, up = hi - lo, all = 2 * up + 2 * w, s = sat(u) * all;
    vec2 q = s < up ? vec2{-w, lo + s} : s < up + 2 * w ? vec2{-w + s - up, hi} : vec2{w, hi - (s - up - 2 * w)};
    return b.c + b.U() * q.x + vec3{0, 1, 0} * q.y;
  }
  void sawing(bool bore, float dt) {
    if (hero.weapon != WP_SAW || hero.mode != PM_FOOT) {
      sawT = -1;
      rev = bite = 0;
      kerf.on = false;
      return;
    }
    if (sawT < 0) {
      sawT = 0;
      snd.play(SX_PULL, .8f);
    }
    sawT += dt;
    const bool go_ = bore && hero.ammo[WP_SAW] > 0;
    if (bore && !go_ && fireT <= 0) snd.play(SX_CLICK, .5f), fireT = .5f;
    rev = damp(rev, go_ ? 1.f : 0.f, go_ ? 9.f : 5.f, dt);
    chain += dt * (rev * 15 + .02f);
    if (chain > 1e4f) chain -= 1e4f;
    if ((fuel += dt * rev) > 1) fuel = 0, hero.ammo[WP_SAW] = std::max(0, hero.ammo[WP_SAW] - 1);
    bite = damp(bite, 0, 9, dt);
    kerf.idle += dt;
    if (kerf.idle > 9 || len(flat(kerf.b.c - hero.p)) > 3) kerf.on = false;
    if (!go_ || rev < .7f) {
      gnaw = std::max(0.f, gnaw - dt * .5f);
      return;
    }
    shake = std::max(shake, .018f + .03f * bite);
    sawTick += dt;
    const bool beat = sawTick > .11f;
    if (beat) sawTick = 0;
    const vec3 f = norm(flat(aimDir) + yawDir(hero.yaw) * .01f), o = hero.p + vec3{0, 1.05f, 0};
    float reachTo=W.ray(o,f,1.35f,true);
    int unit=police.trace(o,f,reachTo);
    if(unit>=0){
      bite=1;
      if(beat)police.strike(unit,o+f*reachTo,f,.29f,DR_PLAYER);
      return;
    }
    // people. Whatever it is made of, the filling comes out in fluff
    for (int i = 0; i < NPC_ALL; i++) {
      const auto &n = life.npc[i];
      if (!n.on || n.rag >= 0) continue;
      const vec3 d = n.p - hero.p;
      const float l = len(flat(d));
      if (l > 1.25f || fabsf(d.y) > 1.2f || dot(flat(d), f) < l * .72f) continue;
      bite = std::max(bite, .8f);
      if (beat) {
        const vec3 at = n.p + vec3{0, 1.15f, 0} - f * .2f;
        life.hit(i, at, f * 2.0f, .20f);
        fx.burst(at, f * -1.6f + vec3{0, 1.2f, 0}, 9, 1.7f, r.chance(.5f) ? vec3{.86f, .84f, .80f} : vec3{.30f, .34f, .44f}, .95f, .035f, Fx::LEAF, 1.2f, 1.7f);
        snd.play(SX_PUNCH, .3f, 0, 1.4f);
        gEvents.push(EV_PED_HIT, at, 4, i, DR_PLAYER);
      }
      return;
    }
    // cars and what else has wheels
    int c = -1;
    float t = carsRay(o - vec3{0, .25f, 0}, f, 1.35f, &c);
    int sol = -1;
    const float s = W.ray(o, f, 1.35f, true, &sol);
    if (c >= 0 && t < s) {
      Vehicle &k = cars.v[c];
      const vec3 at = o - vec3{0, .25f, 0} + f * t;
      bite = 1;
      if (r.chance(dt * 60)) fx.stream(at, f * -2.4f + vec3{0, 1.4f, 0} + r.dir() * .8f, {.5f, .5f, .5f}, HIT_METAL, 1);
      if (gnawAt != 100000 + c) gnawAt = 100000 + c, gnaw = 0;
      gnaw += dt;
      if (beat) {
        cars.hurt(c, at, f, .009f, DR_PLAYER);
        gEvents.push(EV_PUNCH, at, 1, -1, DR_PLAYER);
        if (k.health <= 0 && !k.wrecked) k.fireT = std::max(k.fireT, 4.6f);
      }
      if (gnaw > .75f) {  // the nearest piece comes off
        gnaw = 0;
        const vec3 l = k.local(at);
        int best = -1;
        float bd = 1.3f;
        for (int p = 0; p < VP_N; p++) {
          if ((p >= VP_WHEEL_FL && p <= VP_WHEEL_RR) || k.broken >> p & 1 || !hasPart(k.kind, p)) continue;
          vec3 m, h;
          partBox(k.kind, p, m, h);
          const vec3 q = l - m, e{std::max(0.f, fabsf(q.x) - h.x), std::max(0.f, fabsf(q.y) - h.y), std::max(0.f, fabsf(q.z) - h.z)};
          if (len(e) < bd) bd = len(e), best = p;
        }
        if (best >= 0 && k.s().cls == VC_CAR) {
          tearOff(k, best, f * -1.6f + vec3{0, 2.2f, 0});
          snd.play(SX_CLANK, .7f, 0, .8f);
          police.crime(.2f, 1, hero.p);
        }
      }
      return;
    }
    if (sol < 0 || s > 1.34f) {
      gnaw = std::max(0.f, gnaw - dt * .5f);
      return;
    }
    const vec3 at = o + f * s;
    if (const int pi = W.sol[sol].prop; pi >= 0) {  // trees and street furniture
      const int kind = W.props[pi].kind;
      const bool tree = Havoc::tree(kind), wood = tree || kind == PR_BENCH || kind == PR_SAWHORSE || kind == PR_AFRAME || kind == PR_SHED;
      bite = 1;
      if (r.chance(dt * 60)) fx.stream(at, f * -2.0f + cross(f, vec3{0, 1, 0}) * 1.2f + vec3{0, .5f, 0}, {.72f, .56f, .34f}, wood ? HIT_WOOD : HIT_METAL, 1);
      if (gnawAt != pi) gnawAt = pi, gnaw = 0;
      if (!tree && PROPS[kind].mass <= 0) return;
      gnaw += dt;
      if (gnaw < (tree ? 1.5f : .35f + PROPS[kind].mass / (wood ? 160 : 75))) return;
      gnaw = 0;
      if (tree)
        havoc.timber(pi, f);
      else
        topple(pi, at, -f, 3.5f, f * 2.5f, DR_PLAYER);
      police.crime(.15f, 1, hero.p);
      return;
    }
    // walls
    if (!kerf.on || dot(kerf.b.n, f) > -.45f) {
      Kerf k;
      Touch q;
      k.b.kind = HK_SAWN;
      k.b.r = 1;
      k.sol = sol;
      const bool seen = W.touch(at - f * .6f, f, 1.2f, q);
      if (!havoc.kept(at) && W.measure(k.b, at, seen ? q.n : -f, sol)) {
        k.on = true;
        k.at = round(k.b, 0);
        kerf = k;
      } else {
        bite = .8f;
        if (r.chance(dt * 40)) fx.stream(at, f * -2.2f + vec3{0, .6f, 0}, {.5f, .5f, .5f}, HIT_METAL, 1);
        if (gDash.tipT <= 0) gDash.hint("Too hard for the saw. Try a plain wall, away from the corners", 2);
        return;
      }
    }
    kerf.idle = 0;
    bite = 1;
    Touch q;
    const vec3 n = kerf.b.n, now = round(kerf.b, kerf.u);
    const int stuff = W.touch(now + n * .4f, -n, .8f, q) ? stuffOf(q.mat) : HIT_STONE;
    kerf.u += dt / (stuff == HIT_WOOD || stuff == HIT_LEAF ? 1.9f : stuff == HIT_METAL ? 4.2f : 3.1f);
    const vec3 to = round(kerf.b, kerf.u);
    if (len(to - kerf.at) > .045f) {
      fx.score(kerf.at, to, n, cross(n, norm(to - kerf.at)) * .011f, .95f, 6);
      kerf.at = to;
    }
    if (r.chance(dt * 60)) fx.stream(to + n * .03f, n * 2.4f + vec3{0, -.6f, 0} + r.dir() * .5f, q.col, stuff == HIT_GLASS ? (int)HIT_STONE : stuff, 1);
    if (stuff == HIT_GLASS && beat) fx.shards(to, n * 1.5f, 8);
    if (kerf.u < 1) return;
    kerf.on = false;
    const vec3 from = kerf.b.c + n * .3f;
    int now_ = -1;
    if (W.ray(from, -n, 1, true, &now_) < 1 && havoc.open(kerf.b.c, n, -n, now_, 1, HK_SAWN, DR_PLAYER)) {
      snd.play(SX_CRASH, .5f, 0, .7f);
      shake = std::max(shake, .22f);
      police.crime(.3f, 1, hero.p);
    }
  }
  struct PelletHit {
    int id;
    vec3 at, dir;
    float damage;
  };
  // Only rounds fired by the player into people get the street damage multiplier.
  // Keep the original impulse and effect strength independent of the health change.
  void bulletHit(int npc, vec3 at, vec3 d, float dmg, int by) {
    const bool civilian = npc < NPC_N;
    const bool tuned = by == DR_PLAYER && (hero.weapon == WP_PISTOL || hero.weapon == WP_SMG || hero.weapon == WP_SHOTGUN);
    const float damage = tuned ? dmg * (civilian ? 3.f : 2.f) : dmg;
    const float impact = tuned && hero.weapon == WP_SHOTGUN ? std::min(.58f, dmg) : dmg;
    vec3 dv = d * (2.5f + impact * 8) + vec3{0, .6f, 0};
    if (tuned) {
      // A living target flinches instead of dropping out of the next round's path.
      const float hp = civilian ? life.npc[npc].hp : police.a[npc - NPC_N].hp;
      if (hp > damage) dv = d * (civilian ? .55f : 1.8f)*(hero.weapon==WP_SHOTGUN?1.23f:hero.weapon==WP_SMG?.91f:1.f);
    }
    life.hit(npc, at, dv, damage, by, 0, impact);
    gEvents.push(EV_PED_HIT, at, 6, npc, by);
    noiseAt(SX_PUNCH, at, .5f, .8f);
  }
  void shoot() {
    if (hero.weapon == WP_RPG) return rocket();
    bool smg = hero.weapon == WP_SMG;
    hero.ammo[hero.weapon]--;
    fireT = smg ? .085f : .20f;
    holdT = 1.1f;
    kick = 1;
    flashT = .045f;
    const vec3 m = muzzle(), eye = optics.live ? optics.eye() : hero.p + vec3{0, 1.45f, 0};
    vec3 from = m, d = norm(aimAt - m);
    // Aimed nearer than the end of the barrel, or before the gun is up and out in front of him: the shot goes the way he looks.
    const bool up = !optics.live && aimW > .5f && dot(norm(flat(m - eye)), norm(flat(aimDir))) > .96f;
    if (!up || dot(d, aimDir) < .5f) from = eye, d = aimDir;
    float l = up ? len(m - eye) : 0;
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on)
        if (const float s = bodyOf(i, eye, norm(m - eye)); s < l) {  // somebody stands between him and the end of the barrel
          l = s;
          from = eye;
          d = norm(vec3{life.npc[i].p.x, eye.y + (m.y - eye.y) * s / len(m - eye), life.npc[i].p.z} - eye);
        }
    const float cone=feel.cone(stance());
    if (longGun()) {
      const bool rail = hero.weapon == WP_RAIL;
      const auto &g = under::IRON[rail ? under::AR_RAIL : under::AR_SHOTGUN];
      fireT = g.gap;
      flashT = rail ? .09f : .045f;
      gEvents.push(EV_SHOT, m, 1, -1, 0);
      shake = std::max(shake, rail ? .23f * railCharge : .16f);
      const float spread=cone;
      if (rail) {
        snd.play(SX_RAILSHOT, 1, 0, lerpM(1.25f, 1, railCharge));
        d=feel.deviate(d,spread);
        discharge(m,d);
        // Keep the street collision and damage rules. Only bodies can be pierced.
        int last = -1;
        float dist = 0;
        for (int i = 0; i <= g.pierce && dist < 100; ++i) {
          int hit = -1;
          const float t = bullet(from + d * dist, d, 100 - dist, g.dmg * .01f * railCharge, 0, last, &hit);
          if (hit < 0) break;
          dist += std::max(0.f, t) + .05f;
          last = hit;
        }
        railCharge = 0;
      } else {
        snd.play(SX_PUMP, .84f);
        discharge(m,d);
        pumpAge = 0;
        const vec3 side = norm(cross(d, vec3{0, 1, 0}) + vec3{0, 0, .0001f}), vertical = cross(side, d);
        // Trace the entire shell against one pose before changing anyone's hitbox.
        std::vector<PelletHit> hits;
        hits.reserve(g.shots);
        for (int i = 0; i < g.shots; ++i) {
          const float a = TAU * (i + r.r(-.35f, .35f)) / (g.shots - 1), radius = i ? spread * r.r(.45f, 1) : 0;
          vec3 ray = norm(d + r.dir() * (spread * .18f) + (side * cosf(a) + vertical * sinf(a)) * radius);
          bullet(from, ray, 90, g.dmg * .01f, DR_PLAYER, -1, nullptr, &g, &hits);
        }
        for (const auto &hit : hits) bulletHit(hit.id, hit.at, hit.dir, hit.damage, DR_PLAYER);
      }
      return;
    }
    d=feel.deviate(d,cone);
    snd.play(smg ? SX_SMG : SX_SHOT, .8f, 0, r.r(.96f, 1.04f));
    discharge(m,d);
    gEvents.push(EV_SHOT, m, 1, -1, 0);
    bullet(from, d, 90, smg ? .22f : .35f, 0, -1);
  }

  // What a bullet of his finds on a car besides sheet metal: a tyre, or the tank behind the back wheels, which does not take many.
  void softSpot(int i, vec3 at, vec3 d) {
    Vehicle &c = cars.v[i];
    const VehSpec &s = c.s();
    if (s.cls != VC_CAR || c.wrecked) return;
    for (int w = 0; w < 4; w++) {
      const vec3 h = c.at(wheelHub(c.kind, w, .4f, nullptr)) - at;
      if (len(h - d * clampf(dot(h, d), 0, .5f)) < s.wheelR * .95f) {
        police.puncture(i, w);
        return;
      }
    }
    const vec3 l = c.local(at);
    if (l.x > s.axR - s.wheelR * .8f || l.y > s.cy + .12f) return;
    c.damage(.28f, DR_PLAYER);
    fx.sparks(at, d * -5.f, 14);
    fx.fire(at, d * -1.f + vec3{0, 1.2f, 0}, .5f, .5f);
    if (c.health <= 0) c.fireT = std::max(c.fireT, 4.6f);
  }

  // A bullet in a wall, a lamp post or the lawn: every stuff answers in its own way, and keeps the mark.
  void struck_(vec3 at, vec3 d, int sol, float k, float punch, int by) {
    Touch q;
    q.p = at;
    q.n = -d;
    bool wall = false;
    if (sol >= 0 && W.sol[sol].prop < 0) {
      wall = W.touch(at - d * .6f, d, 1.3f, q);
      if (!wall) q.mat = W.sol[sol].surf == SF_METAL ? M_METAL : W.sol[sol].surf == SF_WOOD ? M_WOOD : M_STONE;
    } else if (sol >= 0) {
      const int p = W.props[W.sol[sol].prop].kind;
      q.mat = Havoc::tree(p) || p == PR_BENCH || p == PR_SAWHORSE || p == PR_AFRAME ? M_WOOD : p == PR_JERSEY || p == PR_PLANTER ? M_STONE : M_METAL;
    } else {
      if (at.y < waterY(at.x, at.z) + .1f) {
        fx.splash(at, .12f);
        return;
      }
      const Ground g = W.ground(at.x, at.z, at.y + .3f);
      q.n = g.n;
      q.mat = g.surf == SF_GRASS || g.surf == SF_DIRT ? M_GRASS : M_STONE;
      q.col = g.surf == SF_ASPHALT ? vec3{.24f, .24f, .25f} : vec3{.52f, .50f, .47f};
    }
    const int s = stuffOf(q.mat);
    fx.chips(q.p, q.n, q.col, s, k);
    if (wall && s != HIT_LEAF && q.mat != M_FENCE) {  // in a wire fence it would hang between the wires
      if (s == HIT_STONE) fx.pock(q.p, q.n, r.r(.035f, .065f) * k, .75f, 5);
      fx.pock(q.p, q.n, (s == HIT_GLASS ? .030f : r.r(.014f, .022f)) * k, .95f, 6);
    }
    if (s == HIT_METAL)
      noiseAt(SX_RICO, at, .30f, r.r(.9f, 1.3f));
    else if (s == HIT_GLASS)
      noiseAt(SX_GLASS, at, .30f, r.r(1.2f, 1.6f));
    else if (s == HIT_WOOD)
      noiseAt(SX_SPLINTER, at, .30f, r.r(1.3f, 1.7f));
    else
      noiseAt(r.chance(.16f) ? SX_RICO : SX_CHIP, at, .32f, r.r(.85f, 1.25f));
    if(sol>=0&&W.house(sol)){
      havoc.wallShot(at,q.n,d,sol,punch,by,s);
    }else{
      const Ground below=W.ground(at.x,at.z,at.y+.42f);
      if(sol<0 || (below.id==sol&&d.y<-.01f&&W.sol[sol].prop<0&&!W.sol[sol].streetKind&&fabsf(at.y-below.y)<.41f&&
                   std::max(W.sol[sol].hx,W.sol[sol].hz)>1.f && std::min(W.sol[sol].hx,W.sol[sol].hz)>.42f)){
        fractureGround({at.x,below.y,at.z});
      }else if(sol>=0)havoc.streetShot(at,q.n,d,sol,punch,by);
    }
  }

  // One bullet from anybody's gun. by is a DriverKind (0 the player), self the pedestrian who fired it, or -1. Returns how far it went.
  // Goes past people on the shooter's own side, who know to keep out of the line of fire.
  float bullet(vec3 o, vec3 d, float range, float dmg, int by, int self, int *pierced = nullptr, const under::GunSpec *falloff = nullptr, std::vector<PelletHit> *hits = nullptr) {
    int sol = -1, car = -1, npc = -1;
    float t = W.ray(o, d, range, true, &sol);
    if (const float land = W.sight(o, d, t, true); land < t) t = land, sol = -1;
    // A follow-up round can travel below the pre-blast street plane.
    if(d.y<-.015f&&t<range&&(sol<0||(!W.house(sol)&&W.sol[sol].prop<0))){
      const vec3 p=o+d*t;
      auto g=W.ground(p.x,p.z,p.y+.12f);
      if(g.id==sol&&p.y-g.y>.012f&&p.y-g.y<.46f){
        float lo=t,hi=t;
        for(int it=0;it<32&&hi<range;it++){
          hi=std::min(hi+.095f,range);
          vec3 q=o+d*hi;auto floor=W.ground(q.x,q.z,p.y+.12f);
          if(floor.id!=sol)break;
          if(q.y<=floor.y){
            for(int j=0;j<6;j++){
              float m=(lo+hi)*.5f;vec3 z=o+d*m;
              (z.y<W.ground(z.x,z.z,p.y+.12f).y?hi:lo)=m;
            }
            t=hi;break;
          }
          lo=hi;
        }
      }
    }
    int c = -1;
    float u = carsRay(o, d, t, &c);
    if (c >= 0) {
      t = u;
      car = c;
    }
    for (int i = 0; i < NPC_ALL; i++) {
      if (!life.npc[i].on || i == self) continue;
      if (i >= NPC_N) {
        const Actor &ai = police.a[i - NPC_N];
        if (by == DR_COP && ai.role != AR_THUG) continue;  // police fire passes over other officers
        if (by == DR_GANG && ai.role == AR_THUG) {         // a crewman's round passes over his own crew,
          const int sg = self >= NPC_N && self < NPC_ALL ? police.a[self - NPC_N].gang : -1;
          if(ai.gang == sg)continue;
          if(sg<0 && (self<NPC_N || self>=NPC_ALL || police.a[self-NPC_N].look.lcRole!=C_HOUR))continue;
          if(sg>=0 && ai.gang>=0){
            const Actor &shooter=police.a[self-NPC_N];
            if((LCCrew::isAlly(shooter)||LCCrew::isAlly(ai)) &&
                LCCrew::friendly(shooter) && LCCrew::friendly(ai))continue;
          }
        }
      }
      float s = bodyOf(i, o, d);
      if (s < t && (s > 0 || by == 0)) {
        t = s;
        npc = i;
        car = -1;
      }
    }
    int extra=by==DR_COP?-1:police.trace(o,d,t);
    if(extra>=0){npc=car=sol=-1;}
    if (pierced) *pierced = npc;
    if (falloff) dmg *= lerpM(1.f, falloff->low, smooth(falloff->full, falloff->none, t));
    const bool sameCrew = by == DR_GANG && self >= NPC_N && self < NPC_ALL && LCCrew::friendly(police.a[self - NPC_N]);
    const float s = by != 0 && hero.mode != PM_CAR && !sameCrew ? body(o, d, hero.p, hero.mode == PM_RAGDOLL ? .5f : 1.8f) : 0;
    const bool me = s > 0 && s < t;  // at arm's length they fight with their hands
    if (me) {
      t = s;
      hero.hurt(dmg * .3f);
      shake = std::max(shake, .25f);
    }
    vec3 at = o + d * t;
    float L = std::max(1.f, t);
    if (pierced) {
      fx.add(o, d * 310, L / 310, .027f, .009f, {2, 14, 23}, 1, Fx::SPARK, 0);
      if (t + .1f < range) fx.sparks(at, d * -2, 8);
    } else fx.add(o + d * .6f, d * 260, std::min(L / 260, .3f), .0045f, .003f, {8, 6, 3}, .9f, Fx::SPARK, 0);
    if (me) return t;
    if(extra>=0){
      police.strike(extra,at,d,dmg,by);
      return t;
    }
    if (npc >= 0) {
      if(by==DR_PLAYER && (hero.weapon==WP_PISTOL||hero.weapon==WP_SMG)) {
        const auto &p=gunplay::tune(hero.weapon);
        dmg*=lerpM(1.f,p.floor,smooth(p.full,p.farAt,t));
      }
      if (hits) {
        // Keep the per-pellet mark even though the pose receives one combined impulse.
        fx.add(at, -d*.83f+vec3{0,.24f,0},.095f,.012f,.026f,{.4f,.018f,.012f},.84f,Fx::VAPOUR,2);
        for (auto &hit : *hits) {
          if (hit.id != npc) continue;
          hit.damage += dmg;
          return t;
        }
        hits->push_back({npc, at, d, dmg});
      } else bulletHit(npc, at, d, dmg, by);


    } else if (car >= 0) {
      cars.hurt(car, at, d, dmg * .09f, by);
      if (by == 0) softSpot(car, at, d);
      fx.sparks(at, d * -3, 7);
      noiseAt(SX_RICO, at, .35f, r.r(.9f, 1.2f));
    } else if (t < range - .1f) {
      const float punch=pierced?clampf(dmg*2.42f,2.3f,5.1f):
          falloff?falloff->power*clampf(dmg/(falloff->dmg*.01f),.34f,1.f):clampf(dmg*2.86f,.42f,2.2f);
      struck_(at,d,sol,clampf(dmg*3,.6f,1.2f),punch,by);
    }
    return t;
  }

  // ---- getting in and out ----
  vec3 stallP;
  float stallT = 0;
  bool swapped = false;  // where he last made headway on his way to a door
  static bool twoWheels(const Vehicle &c) { return c.s().cls != VC_CAR; }
  float homeSide(const Vehicle &c) const { return c.s().door.z < 0 ? -1.f : 1.f; }
  vec3 doorLocal(const Vehicle &c, float sd) const {
    const VehSpec &s = c.s();
    return twoWheels(c) ? vec3{s.seat.x + .05f, 0, sd * (s.half.z * .5f + .42f)} : vec3{s.door.x - .42f, 0, sd * (s.half.z + .34f)};
  }
  vec3 doorSpot(const Vehicle &c, float sd) const {
    vec3 p = c.at(doorLocal(c, sd));
    p.y = floorAt(p, c.p.y + .75f);
    return p;
  }
  int canEnter() const {  // the vehicle F would take: close, right way up, not racing past
    int best = -1;
    float bd = 1e9f;
    for (auto &c : cars.v) {
      if (!carNear(c, hero.p, 4) || police.secureTransport(c)) continue;
      if ((c.up().y < .35f && !twoWheels(c)) || c.wrecked || len(c.v) > 7.5f || (c.driver > 0 && coachBus(c.kind) && len(c.v) > 5.5f)) continue;
      vec3 l = c.local(hero.p + vec3{0, .5f, 0}), h = c.s().half;
      float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
      if (d > (c.driver > 0 ? 3.2f : 3.6f)) continue;
      vec3 to = c.at({clampf(l.x, -h.x, h.x), 0, clampf(l.z, -h.z, h.z)}) - hero.p;
      d -= 1.6f * dot(norm(flat(to) + norm(flat(c.p - hero.p)) * .3f),
                      norm(yawDir(hero.yaw) + flat(hero.look) * .5f));  // what he faces wins over what he brushes against
      if (d < bd) {
        bd = d;
        best = c.id;
      }
    }
    return best;
  }
  void beginEnter(int i) {
    Vehicle &c = cars.v[i];
    float h = homeSide(c);
    vec3 a = doorSpot(c, h), b = doorSpot(c, -h);
    bool fa = roomAt(a, i), fb = roomAt(b, i);
    side = h;
    swapped = false;
    if (!fa && fb)
      side = -h;
    else if (fb && len(b - hero.p) + (twoWheels(c) ? 0 : 1) < len(a - hero.p))
      side = -h;
    target = i;
    stage = S_WALK;
    stT = 0;
    sitD = twoWheels(c) ? .40f : side == h ? .48f : .74f;  // from the other side he has to slide across
    mode(PM_ENTER);
    act = A_MOVE;
    aiming = false;
    aimW = 0;
    blend(.12f);
    if (!fa && !fb) {
      stage = S_IN;
      st0 = hero.p;
      sitD += .16f * len(flat(doorSpot(c, side) - hero.p));
      snd.play(SX_DOOR, .6f);
    }  // boxed in on both sides: climb in from where he is
    oldMode = c.mode;
    if (c.driver > 0) {
      c.mode = VM_SIM;
      c.in = VehCtl();
      c.in.brk = 1;
      c.in.hand = true;
    } else if (c.mode == VM_SIM) {
      c.in = VehCtl();
      c.in.hand = true;
    }
  }
  void stopEnter() {
    if (target >= 0) {
      Vehicle &c = cars.v[target];
      c.door = 0;
      if (c.driver > 0 && oldMode == VM_RAIL && c.lane >= 0)
        c.mode = VM_RAIL;
      else if (c.driver < 0 && stage != S_OUT)
        c.mode = oldMode;
    }
    target = -1;
  }
  void giveUp() {
    ignoreCar = target;
    ignoreT = .3f;
    stopEnter();
    mode(PM_FOOT);
    act = A_MOVE;
    ground = true;
    vy = 0;
    blend(.18f);
    float g = floorAt(hero.p, hero.p.y + .5f);
    if (g < hero.p.y - .3f)
      fall();
    else
      hero.p.y = g;
  }
  // Out of the seat over the wheel, the legs trailing. Launched sitting, his feet would swing down to the road and stand him up.
  static Skel headFirst(Skel k, vec3 right) {
    const quat up = qaxis(right, -1.05f), back = qaxis(right, -2.5f);
    const Skel o = k;
    for (int i = 0; i < J_N; i++) {
      const int hip = i == J_KNL || i == J_ANL || i == J_TOEL || i == J_SOL ? J_HIPL : i == J_KNR || i == J_ANR || i == J_TOER || i == J_SOR ? J_HIPR : -1;
      k.j[i] = hip < 0 ? o.j[0] + qrot(up, o.j[i] - o.j[0]) : o.j[0] + qrot(up, o.j[hip] - o.j[0]) + qrot(back, o.j[i] - o.j[hip]);
    }
    return k;
  }
  Skel seated(const Vehicle &c, const Look &look) const {
    VehS o;
    o.p = c.p;
    o.q = c.q;
    o.kind = (int16_t)c.kind;
    o.steer = c.steer;
    o.lean = c.lean;
    o.driver = 0;
    o.spinF = c.spin[0];
    o.spinR = c.spin[2];
    if(NW::active() && NW::fieldDriving(c.id))return carSkel(o,look,0,1);
    return riderSkel(o, look, 0);
  }
  static PoseKey mirrored(PoseKey k) {
    for (int i = 0; i < 4; i++) std::swap(k.v[KP_LX + i], k.v[KP_RX + i]);
    for (int i = 0; i < 3; i++) std::swap(k.v[KP_AX + i], k.v[KP_BX + i]);
    for (int i : {(int)KP_SIDE, (int)KP_HTW, (int)KP_STW}) k.v[i] = -k.v[i];
    return k;
  }
  vec3 handle(const Vehicle &c, float open) const {
    const VehSpec &s = c.s();
    float a = open * 1.12f * side;
    vec3 hinge{s.door.x + .52f, s.cy + .10f, side * s.half.z}, h{-.92f, 0, .02f * side};
    return c.at(hinge + vec3{h.x * cosf(a) - h.z * sinf(a) * side, 0, h.z * cosf(a) - h.x * sinf(a)});
  }
  // Halfway in: bent under the roof with the inner leg already inside, or a leg over the saddle.
  Skel ducking(const Vehicle &c, float yaw) const {
    const VehSpec &s = c.s();
    bool two = twoWheels(c);
    float seat = s.seat.y;
    PoseKey k =
        two ? PoseKey{{0, 0, seat + .16f, .15f, .25f, .25f, 0, 0, 0, 0, .08f, 0, -.35f, seat * .55f, .30f, -.8f, .30f, -.18f, .05f, .30f, -.18f, .05f, -.3f}}
            : PoseKey{{0,   0,    std::max(.60f, seat + .10f), .25f, .62f, .30f, 0,    .2f,  -.02f, 0,     .10f,
                       0,   .42f, std::max(.05f, seat - .42f), .18f, .2f,  .20f, .05f, .10f, .34f,  -.10f, .16f,
                       -.2f}};
    if (side > 0) k = mirrored(k);
    vec3 l = doorLocal(c, side);
    l.z -= side * (two ? .16f : .26f);
    l.x += two ? 0 : .22f;
    vec3 p = c.at(l);
    p.y = floorAt(doorSpot(c, side), c.p.y + .75f);
    if (p.y < c.p.y - .5f) p.y = c.p.y;
    return sized(solveBody(poseBody(p, yaw, k, look)), p, look.scale);
  }
  void entering(const Input &in, float dt) {
    if (target < 0 || !cars.v[target].on || len(cars.v[target].p - hero.p) > 14) {
      target = -1;
      giveUp();
      return;
    }
    Vehicle &c = cars.v[target];
    stT += dt;
    const bool two = twoWheels(c), occ = c.driver > 0;
    vec3 dl = doorLocal(c, side), sp = c.at(dl);
    sp.y = floorAt(sp, c.p.y + .75f);
    float face = atan2f(c.p.z - sp.z, c.p.x - sp.x);
    {
      vec3 in_ = c.right() * -side;
      face = atan2f(in_.z, in_.x);
    }
    bool cancel = in.hit[K_ENTER] || in.hit[K_UP] || in.hit[K_DOWN] || in.hit[K_LEFT] || in.hit[K_RIGHT] || in.hit[K_OLLIE];
    hero.v = c.v;
    if (stage != S_OUT && stage != S_IN && stage != S_WALK && len(c.v) > 4.5f) {
      giveUp();
      return;
    }
    if (stage == S_WALK) {
      if ((cancel && stT > .12f) || stT > 4.5f || len(flat(c.p - hero.p)) > 9) {
        giveUp();
        return;
      }
      if (occ) {
        c.in.brk = 1;
        c.in.hand = true;
      }
      // he does not fit through on that side: the other door, and if that is no better he climbs in from where he stands
      vec3 here = c.local(hero.p);
      if (stT <= dt * 1.5f || len(here - stallP) > .22f) {
        stallP = here;
        stallT = stT;
      } else if (stT - stallT > .45f) {
        if (!swapped && roomAt(doorSpot(c, -side), target)) {
          swapped = true;
          side = -side;
          stT = 0;
          return;
        }
        stage = S_IN;
        stT = 0;
        st0 = hero.p;
        hv = {0, 0, 0};
        sitD += .16f * len(flat(sp - hero.p));
        snd.play(SX_DOOR, .6f);
        return;
      }
      const vec3 h = c.s().half;
      vec3 l = c.local(hero.p + vec3{0, .2f, 0}), to = dl;
      float end = l.x + dl.x > (two ? 0 : -.2f) ? 1.f : -1.f;
      if (l.z * side < h.z * .7f && !two)
        to = fabsf(l.x) < h.x + .32f ? vec3{end * (h.x + .62f), 0, sgn(l.z) * std::max(fabsf(l.z), h.z + .3f)}
                                     : vec3{end * (h.x + .62f), 0, side * (h.z + .45f)};
      vec3 w = flat(c.at(to) - hero.p);
      float left = len(w), all = len(flat(sp - hero.p));
      if (left > .01f) w = w / left;
      hv = hv - flat(c.v);
      steerBody(w, std::min(4.6f, 1.2f + all * 5) + std::min(2.f, len(c.v)), dt, false);
      float gait = len(hv);
      hv += flat(c.v);
      ground = true;
      int t0 = target;
      target = -1;
      int keep = ignoreCar;
      ignoreCar = t0;
      ignoreT = all < 1.3f ? .1f : 0;
      walkOn(dt);
      if (hero.mode != PM_ENTER) {
        target = -1;
        return;
      }
      bool hit = meetCars();
      ignoreCar = keep;
      ignoreT = 0;
      if (hit) {
        stopEnterOf(t0);
        return;
      }
      target = t0;
      if (act == A_AIR) {
        act = A_MOVE;
        ground = true;
      }
      phase += gait * dt * TAU / strideOf(gait);
      if (all < .34f || (all < .8f && stT > 2.8f)) {
        st0 = hero.p;
        hv = {0, 0, 0};
        stT = 0;
        stage = two ? (occ ? S_PULL : S_IN) : c.locked && !occ ? S_SMASH : S_OPEN;
        if (stage == S_OPEN) snd.play(SX_DOOR, .8f);
        blend(.14f);
      }
      return;
    }
    if (stage == S_OUT) {
      leaving();
      return;
    }
    // from here on he is tied to the vehicle, whatever it does
    st0 += c.v * dt;
    vec3 at = st0;
    at.y = hero.p.y;
    float k = sat(stT / .16f + (stage == S_SMASH || stage == S_OPEN || (two && stage == S_PULL) ? 0 : 1));
    if (stage != S_IN) {
      hero.p = lerpM(at, sp, k);
      hero.p.y = at.y + clampf(hero.p.y - at.y, -6 * dt, 6 * dt);
      hero.yaw = lerpAng(hero.yaw, face, 1 - expf(-16 * dt));
    }
    if (stage == S_SMASH) {
      if (stT > .2f && stT - dt <= .2f) {
        snd.play(SX_GLASS, .9f);
        int g = side < 0 ? VP_GLASS_L : VP_GLASS_RT;
        c.broken |= 1u << g;
        vec3 w = c.at({c.s().door.x, c.s().cy + c.s().half.y * .6f, side * c.s().half.z * .9f});
        fx.shards(w, {0, 1, 0}, 26);
        alarm = {target, c.gen, 14};
        gEvents.push(EV_CRASH, w, 2, target, 0);
      }
      if (stT > .42f) {
        stage = S_OPEN;
        stT = 0;
        st0 = hero.p;
        c.locked = false;
        snd.play(SX_DOOR, .8f);
        blend(.12f);
      }
    } else if (stage == S_OPEN) {
      if (cancel && stT < .2f) {
        giveUp();
        return;
      }
      c.door = -side * homeSide(c) * -smooth(.10f, .34f, stT);
      if (stT > .36f) {
        stT = 0;
        st0 = hero.p;
        stage = occ ? S_PULL : S_IN;
        blend(.10f);
      }
    } else if (stage == S_PULL) {
      float tj = two ? .16f : .30f;
      if (stT > tj && stT - dt <= tj) {
        jacked = true;
        Look who = crewOf(c);
        c.driver = DR_NONE;
        float sd = side;
        auto by = [&](float x) {
          vec3 q = c.at({dl.x - .75f, 0, x * (fabsf(dl.z) + .55f)});
          q.y = floorAt(q, c.p.y + .7f);
          return q;
        };
        if (!two && side != homeSide(c) && roomAt(by(-side), target)) sd = -side;
        vec3 q = by(sd);
        if (!roomAt(q, target)) q = sp;
        vec3 o = c.right() * sd - c.fwd() * .45f;  // pushed out of his own door when somebody climbs in at the other
        gEvents.push(EV_JACK, q, 0, target, 0);
        Skel seat = seated(c, who);
        life.eject(q, atan2f(o.z, o.x), who, &seat, c.v + o * (two ? 2.6f : 4.f) + vec3{0, .5f, 0}, target);
        emptyOut(c, -side);
        snd.play(SX_SHOUT, .7f, 0, who.fem ? 1.6f : 1);
      }
      if (stT > (two ? .36f : .62f)) {
        stage = S_IN;
        stT = 0;
        st0 = hero.p;
        blend(.10f);
      }
    } else if (stage == S_IN) {
      const float D = sitD;
      if (stT <= dt * 1.5f && c.mode == VM_PARKED) c.mode = VM_SIM;
      if (two && c.up().y < .9f) {
        vec3 f = norm(flat(c.fwd()));
        c.q = qlerp(c.q, qbasis(f, {0, 1, 0}), 1 - expf(-14 * dt));
        c.w = {0, 0, 0};
      }
      c.in = VehCtl();
      c.in.hand = true;
      hero.p = lerpM(st0, c.p, smooth(0, D, stT));
      hero.yaw = lerpAng(hero.yaw, c.yaw(), 1 - expf(-12 * dt));
      if (stT > D) {
        takeWheel();
        if (!two) snd.play(SX_DOOR, .6f, 0, .9f);
      }
    }
  }
  // Whoever else was on board does not stay for the ride: the fare of a cab, some of the people on a bus.
  void emptyOut(const Vehicle &c, float sd) {
    static const float X[] = {3.6f, 2.7f, -1.6f, -2.6f};
    const bool bus = coachBus(c.kind);
    for (int n = bus ? 4 : c.kind == VK_CAB && !(c.lights & VL_TAXI) ? 1 : 0; n-- > 0;) {
      vec3 q = c.at({bus ? X[n] : -.9f, 0, sd * (c.s().half.z + .55f + .3f * (n & 1))});
      q.y = floorAt(q, c.p.y + .7f);
      if (roomAt(q, c.id)) life.stepOut(q, c.yaw() + sd * PI / 2, randomLook(r), 1);
    }
  }
  void stopEnterOf(int i) {
    target = i;
    stopEnter();
  }
  // Which side is clear to step out on: 0 when neither.
  float exitSide(const Vehicle &c) const {
    float h = homeSide(c);
    for (float s : {h, -h}) {
      vec3 p = doorSpot(c, s);
      if (roomAt(p, c.id) && fabsf(p.y - c.p.y) < 1.4f && W.clear(c.at({c.s().seat.x, c.s().cy, 0}), p + vec3{0, .8f, 0})) return s;
    }
    return 0;
  }
  void beginExit() {
    Vehicle &c = cars.v[hero.veh];
    const float v = len(c.v);
    if (v > (twoWheels(c) ? 4.5f : 6.5f)) {
      bailOut();
      return;
    }
    bool up = c.up().y > .5f;
    float s = up ? exitSide(c) : 0;
    int i = hero.veh;
    c.in = VehCtl();
    c.in.hand = true;
    c.in.brk = v > .5f ? 1 : 0;
    if (s == 0) {  // walls on both sides, or the car is on its roof: out through a window to the nearest free spot
      vec3 best;
      bool ok = false;
      const vec3 h = c.s().half;
      for (vec3 l : {vec3{-h.x - .55f, 0, 0}, vec3{h.x + .55f, 0, 0}, vec3{h.x * .5f, 0, h.z + .5f}, vec3{h.x * .5f, 0, -h.z - .5f},
                     vec3{-h.x * .7f, 0, h.z + .5f}, vec3{-h.x * .7f, 0, -h.z - .5f}}) {
        vec3 p = c.at(l);
        p.y = floorAt(p, c.p.y + 1);
        if (roomAt(p) && fabsf(p.y - c.p.y) < 2) {
          best = p;
          ok = true;
          break;
        }
      }
      if (!ok) {
        best = c.p;
        float t = carsGround(c.p, c.p.y + 5, nullptr);
        if (t > -1e8f && up) {
          best.y = t;
          ok = roomAt(best, i);
        }
        if (!ok) best = freeNear(c.p, c.p.y + 1.2f);
      }
      Skel k = sk;
      float y = c.yaw();
      c.driver = DR_NONE;
      toFoot(best, y);
      slide = flat(k.j[J_PELVIS] - hero.p);
      loc = moved(k, hero.p + slide, y, {0, 0, 0}, 0);
      blend(.45f);
      ignoreCar = i;
      ignoreT = .6f;
      gEvents.push(EV_EXIT, best, 0, i, 0);
      return;
    }
    side = s;
    target = i;
    stage = S_OUT;
    stT = 0;
    mode(PM_ENTER);
    hero.veh = -1;
    c.driver = DR_NONE;
    hero.yaw = c.yaw();
    if (!twoWheels(c)) snd.play(SX_DOOR, .7f);
    gEvents.push(EV_EXIT, c.p, 0, i, 0);
  }
  void leaving() {
    Vehicle &c = cars.v[target];
    const bool two = twoWheels(c);
    const float D = two ? .36f : .60f;
    vec3 sp = doorSpot(c, side);
    if (!two) c.door = side * homeSide(c) * smooth(0, .16f, stT);
    hero.p = lerpM(c.p, sp, smooth(.12f, D, stT));
    hero.p.y = lerpM(c.p.y, sp.y, smooth(.1f, D, stT));
    vec3 o = c.right() * side;
    hero.yaw = lerpAng(c.yaw(), atan2f(o.z, o.x), .35f * smooth(.2f, D, stT));
    hero.v = c.v;
    c.in.brk = len(c.v) > .5f ? 1 : 0;
    if (stT < D) return;
    int i = target;
    target = -1;
    closeT = two ? 0 : .3f;
    closing = i;
    float y = hero.yaw;
    Skel k = loc;
    toFoot(sp, y);
    loc = k;
    blend(.22f);
    ignoreCar = i;
    ignoreT = .35f;
    hv = flat(c.v);
    if (!roomAt(hero.p, i)) {
      vec3 q = hero.p, n;
      if (!W.collide(q, .29f, .42f, 1.6f, n) || len(q - hero.p) > .3f || !roomAt(q, i)) q = freeNear(hero.p, hero.p.y + .8f);
      shift(q);
    }
  }
  float closeT = 0;
  int closing = -1;
  void bailOut() {  // out of a moving car: hits the road at the speed it was doing
    int i = hero.veh;
    Vehicle &c = cars.v[i];
    float s = exitSide(c), v = len(c.v);
    sk = seated(c, look);
    vec3 out = s != 0 ? c.right() * s : c.up();
    const bool two = twoWheels(c);
    if (s == 0) {
      vec3 d = c.at({c.s().seat.x, c.s().cy + c.s().half.y + .45f, 0}) - sk.j[J_PELVIS];
      for (auto &q : sk.j) q += d;
    }
    if (!two) {
      c.door = s * homeSide(c);
      snd.play(SX_DOOR, .8f);
      closing = i;
      closeT = .4f;
    }
    hero.hurt(std::max(0.f, v - 9) * .007f);
    gEvents.push(EV_EXIT, c.p, v, i, 0);
    thrown(c.v * .94f + out * (two ? 1.8f : 3.1f) + vec3{0, .8f, 0}, cross(vec3{0, 1, 0}, norm(flat(c.v))) * std::min(7.f, v * .45f) + vec3{0, r.r(-2, 2), 0},
           i);
  }

  // ---- at the wheel ----
  void driving(const Input &in, float dt) {
    Vehicle &c = cars.v[hero.veh];
    if (!c.on) {
      toFoot(freeNear(hero.p, hero.p.y + 1), hero.yaw);
      return;
    }
    if (in.hit[K_ENTER] && sinceMode > .3f) {
      exit();
      return;
    }
    wire = std::max(0.f, wire - dt);
    if (c.door != 0) c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 3.6f);
    const bool two = c.s().cls != VC_CAR, air = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]);
    VehCtl k;
    float v = c.speed(), go_ = axis(in, K_UP, K_DOWN);
    if (wire <= 0 && !hero.dead) {
      if (go_ > 0) {
        if (v < -1.5f)
          k.brk = fabsf(go_);
        else
          k.thr = go_;
      } else if (go_ < 0) {
        if (v > 1.2f)
          k.brk = fabsf(go_);
        else
          k.thr = go_;
      }
    } else
      k.hand = true;
    k.steer = axis(in, K_RIGHT, K_LEFT);
    k.hand |= in.down[K_OLLIE];
    k.jump = in.down[K_OLLIE];
    k.horn = in.down[K_HORN] && c.kind != VK_POLICE;
    if (in.hit[K_HORN] && c.kind == VK_POLICE) c.siren = !c.siren;
    if (k.horn && in.hit[K_HORN]) gEvents.push(EV_HORN, c.p, 1, c.id, 0);
    k.lean = two ? (in.down[K_MANUAL] || in.down[K_X] ? 1.f : air ? -go_ : 0) : 0;
    if (in.hit[K_RESET] && len(c.v) < 3 && c.up().y < .7f) {
      vec3 f = flat(c.fwd());
      if (len(f) < .1f) f = {1, 0, 0};
      c.q = qbasis(norm(f), {0, 1, 0});
      c.p.y = floorAt(c.p, c.p.y + 1.5f) + .35f;
      c.v = c.w = {0, 0, 0};
    }
    c.in = two ? bikeCtl(in, c) : k;
    hero.p = two ? bikePos(c) : c.p;
    hero.v = c.v;
    hero.yaw = two ? bikeHeading(c) : c.yaw();
    if (two && waterY(c.p.x, c.p.z) > c.p.y + .4f)
      thrown(c.v * .6f);
    else if (waterY(c.p.x, c.p.z) > c.p.y + c.s().cy + c.s().half.y * .9f) {
      vec3 p = c.p;
      p.y = waterY(p.x, p.z) - 1.3f;
      c.driver = DR_NONE;
      c.in = VehCtl();
      int i = hero.veh;
      hero.veh = -1;
      hero.p = p;
      vy = 0;
      swim0();
      ignoreCar = i;
      ignoreT = 3;
    }
  }

  // ---- knocked about ----
  void limp(const Input &in, float dt) {
    rag.slam = 0;
    rag.step(dt);
    rag.slam = std::min(rag.slam, 2 + 1.25f * fabsf(hero.v.y) + .4f * len(flat(hero.v)));
    if (rag.upT < 0) {
      hero.p = rag.p[J_PELVIS] - vec3{0, .13f, 0};
      hero.v = rag.vel();
      if (rag.slam > 9 && shake < .3f && !hero.dead) {
        hero.hurt((rag.slam - 9) * .035f);
        rag.slam = 0;
        shake = std::max(shake, .5f);
        snd.play(SX_BAIL, .7f);
      }
      vec3 up = rag.p[J_CHEST] - rag.p[J_PELVIS];
      if (len(flat(up)) > .1f) hero.yaw = lerpAng(hero.yaw, atan2f(up.z, up.x), 1 - expf(-3 * dt));
      if (hero.dead) return;
      bool hurry = false;
      for (int k = K_UP; k <= K_MANUAL; k++) hurry |= in.hit[k];
      float wy = waterY(hero.p.x, hero.p.z);
      if (rag.wet && rag.t > 1 && wy - W.ground(hero.p.x, hero.p.z, hero.p.y + .5f).y > 1.1f) {
        hero.p.y = wy - 1.3f;
        loc = moved(rag.raw(), hero.p, hero.yaw, {0, 0, 0}, 0);
        vy = 0;
        swim0();
        return;
      }
      if (rag.settled() || (hurry && rag.t > .9f && len(hero.v) < 1.2f)) {
        rag.rise();
        hero.yaw = rag.yaw;
        if (!roomAt(rag.foot)) rag.foot = freeNear(rag.foot, rag.foot.y + .8f);
      }
      return;
    }
    hero.v = {0, 0, 0};
    hero.p = damp(hero.p, rag.foot, 6, dt);
    hero.yaw = rag.yaw;
    bool go_ = len(wish(in)) > .1f;
    if (rag.standing() || (go_ && rag.upT > 1.02f)) {
      vec3 f = rag.foot;
      float y = rag.yaw;
      Skel k = moved(rag.skel(look), f, y, {0, 0, 0}, 0);
      toFoot(f, y);
      loc = k;
      blend(.2f);
      if (!roomAt(hero.p)) shift(freeNear(hero.p, hero.p.y + 1));
    }
  }
  // The end of the road: hospital or police station.
  struct Refuge {
    vec3 p;
    float yaw;
    const char *name;
  };
  static const Refuge &refuge(vec3 p, bool law) {
    static const Refuge H[] = {
    {HX_Hospital1.p, HX_Hospital1.yaw, "CANOPY CLINIC"},
    {HX_Hospital2.p, HX_Hospital2.yaw, "SLATE MEDICAL"},
    {HX_Hospital3.p, HX_Hospital3.yaw, "DOCKSIDE GENERAL"},
    {HX_Hospital4.p, HX_Hospital4.yaw, "CINDERFIELDS CLINIC"}
};
    // Release into the public forecourt of the nearest actual precinct.
    // Keep hospitals and all historic mission coordinates unchanged.
    static const auto P = []{
      std::array<Refuge,DS_COUNT> a{};
      for(int i=0;i<DS_COUNT;i++){
        auto site=HCPD::station(i);
        a[i]={site.p,atan2f(site.dir.z,site.dir.x),site.name};
      }
      return a;
    }();
    const Refuge *t = law ? P.data() : H;
    int b = 0;
    for (int i = 1; i < (law?DS_COUNT:4); i++)
      if (len(t[i].p - p) < len(t[b].p - p)) b = i;
    return t[b];
  }
  float black() const { return fadeT; }  // 0 clear .. 1 black, for the camera
  void ending(float dt) {
    hero.deadT += dt;
    if (hero.dead && hero.mode != PM_RAGDOLL && hero.mode != PM_CAR) thrown(hero.v * .6f);
    if (hero.mode == PM_CAR) {
      cars.v[hero.veh].in = VehCtl();
      cars.v[hero.veh].in.brk = .6f;
    }
    fadeT = smooth(2.9f, 3.7f, hero.deadT);
    if (hero.deadT < 3.9f) return;
    bool law = hero.busted;
    const Refuge &q = refuge(hero.p, law);
    if (hero.veh >= 0) {
      Vehicle &c = cars.v[hero.veh];
      c.driver = DR_NONE;
      c.in = VehCtl();
      c.in.hand = true;
    }
    if (hero.mode == PM_ENTER) stopEnter();
    hero.dead = hero.busted = false;
    hero.deadT = 0;
    hero.hp = 1;
    hero.armor = 0;
    hero.heat = 0;
    hero.stamina = 1;
    if(!LC::mission) hero.cash -= std::min(hero.cash / 2, std::max(100L, std::min(500L, hero.cash / 10)));
    hero.weapon = WP_FISTS;
    equipStreet();





    W.stream(q.p, {0, 0, 0}, true);
    vec3 p = freeNear(q.p, q.p.y + 1.2f);
    toFoot(p, q.yaw);
    board = true;
  }
  void events() {
    shake = std::max(shake, havoc.player_shake);
    havoc.player_shake = 0;
    if (havoc.bury) {  // out from under it, on top of the heap
      havoc.bury = false;
      const vec3 e = norm(flat(hero.p - havoc.buried) + vec3{.01f, 0, 0});
      hero.p.y = std::max(hero.p.y, W.ground(hero.p.x, hero.p.z, hero.p.y + 6).y + .1f);
      thrown(e * 5.f + vec3{0, 3.f, 0}, r.dir() * 3.f);
    }
    for (auto &e : gEvents.last) {
      if (e.type == EV_BAIL && hero.veh >= 0 && e.who == hero.veh) {
        vec3 u = gBikes[hero.veh].fling * .95f;
        const int car = gBikes[hero.veh].over;
        thrown(u + vec3{0, (car < 0 ? 1.5f : 3.4f) + std::min(3.f, e.mag * .08f), 0},
               cross(vec3{0, 1, 0}, norm(flat(u) + yawDir(hero.yaw) * .01f)) * std::min(6.f, e.mag * .35f));
        rag.over = car;
      } else if (e.type == EV_CRASH && hero.veh >= 0 && e.who == hero.veh) {
        Vehicle &c = cars.v[hero.veh];
        const float jolt = e.mag * (c.s().mass > 4000 ? .55f : 1);
        shake = std::max(shake, sat(jolt / 16));
        // The racing harness holds the driver through a front impact.
        // Leave the camera kick, lost speed and ordinary street behaviour.
        const bool harness=hero.mode==PM_CAR&&raceChassis(c);
        if (jolt > 8) hero.hurt(harness?std::min(.025f,(jolt-8)*.001f):(jolt-8)*.008f);
        if (!harness && hero.mode == PM_CAR && jolt > 27 && dot(c.local(e.p), vec3{1, 0, 0}) > 0) {
          c.broken |= 1u << VP_GLASS_F;
          sk = headFirst(seated(c, look), c.right());
          fx.shards(c.at({c.s().half.x * .3f, c.s().cy + c.s().half.y * .6f, 0}), c.fwd() * 6, 40);
          thrown(c.fwd() * (e.mag * .62f) + vec3{0, 3.6f, 0}, c.right() * -2.5f);
        }
      } else if (e.type == EV_PUNCH && e.who == PED_HERO && !hero.dead) {
        hero.hurt(e.mag * .02f);
        shake = std::max(shake, sat(e.mag * .12f));
        if (e.mag > 4 && hero.veh < 0) thrown(norm(flat(hero.p - e.p)) * (e.mag * .9f) + vec3{0, .8f, 0});
      } else if (e.type == EV_JACK && e.by > 0 && e.who == hero.veh && hero.mode == PM_CAR) {
        Vehicle &c = cars.v[hero.veh];
        float s = sgn(dot(e.p - c.p, c.right()));
        thrown(c.v + c.right() * (3.2f * s) + vec3{0, .9f, 0});
      } else if (e.type == EV_EXPLODE) {
        vec3 d = hero.p + vec3{0, .8f, 0} - e.p;
        float l = len(d);
        bool in_ = hero.veh >= 0 && e.who == hero.veh;
        if (in_) {
          hero.hurt(3);
          thrown(vec3{r.r(-2, 2), 6, r.r(-2, 2)}, r.dir() * 4);
        } else if (l < 9 && hero.mode != PM_CAR) {
          float k = 1 - l / 9;
          hero.hurt(e.by == DR_PLAYER && e.who < 0 ? std::min(k * 1.1f, .72f) : k * 1.1f);  // his own rocket teaches him a lesson, but only the second one is final
          shake = std::max(shake, k);
          if (k > .2f) thrown(norm(d) * (4 + 9 * k) + vec3{0, 3 * k, 0}, r.dir() * 5);
        }
      }
    }
  }
  void aboard(const Input &in) {  // while skating: watch for the keys that end it, and for traffic
    if (in.hit[K_ENTER] && sinceMode > .25f && (sk8.st == SK_GROUND || sk8.st == SK_BAIL)) {
      hero.p = sk8.pos;
      int i = canEnter();
      if (i >= 0) {
        if (sk8.st == SK_BAIL) {
          offBail();
          return;
        }
        leaveBoard();
        beginEnter(i);
        return;
      }
    }
    deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - DT;
    if (deckBuf > 0 && sinceMode > .25f) {
      if (sk8.st == SK_GROUND) {
        leaveBoard();
        return;
      }
      if (sk8.st == SK_BAIL) {
        offBail();
        return;
      }
    }
    if (sk8.st == SK_BAIL || sk8.fade < .5f) return;
    for (auto &c : cars.v) {
      if (c.id == sk8.tow || !carNear(c, sk8.pos, .5f)) continue;
      for (float h : {.35f, 1.f}) {
        vec3 at = sk8.pos + vec3{0, h, 0}, n;
        float d = carBall(c, at, .26f, n);
        if (d <= 0) continue;
        vec3 f = flat(n);
        if (len(f) < .3f) f = flat(sk8.pos - c.p);
        f = norm(f);
        vec3 cv = carVel(c, at);
        if (sk8.st == SK_AIR) {
          vec3 l = c.local(sk8.pos);
          const float top = c.at({clampf(l.x, -c.s().half.x, c.s().half.x), bodyTop(c.kind, clampf(l.x + .3f, -c.s().half.x, c.s().half.x)), l.z}).y;
          if (c.up().y > .7f && ((n.y > .55f && sk8.vel.y < cv.y + .5f) || top - sk8.pos.y < .34f)) {
            sk8.pos.y = std::max(sk8.pos.y, std::min(top, sk8.pos.y + .34f));
            sk8.hop(c, cv);
            break;
          }
        }
        float close = dot(cv - sk8.vel, f), own = dot(cv, f);
        if (close > 4 && own > 2.6f) {
          hero.hurt(std::max(0.f, close - 5) * .03f);
          gEvents.push(EV_PED_HIT, at, close, -2, c.driver);
          if (c.s().cls == VC_CAR) c.bleed(at, close);
          snd.play(SX_CRASH, .4f, 0, 1.2f);
          thrown(f * (own * 1.05f) + vec3{0, 1.4f + own * .15f, 0}, cross(f, vec3{0, 1, 0}) * -(1 + own * .2f));
          return;
        }
        sk8.pos += f * std::min(d, .15f);
        float vn = dot(sk8.vel - cv, f);
        if (vn < -SLAM) {
          sk8.bail(c.s().cls == VC_CAR ? "Hit a car!" : "Hit a bike!");
          return;
        }
        if (vn < 0) sk8.vel -= f * (vn * 1.15f);
        if (sk8.st != SK_GROUND) continue;
        const float d1 = wrapPi(atan2f(sk8.vel.z, sk8.vel.x) - sk8.yaw), v1 = len(flat(sk8.vel));
        if (vn < -.3f && v1 > .5f && fabsf(d1) < 1.4f)
          sk8.yaw += d1 * .25f;
        else if (in.down[K_UP] && v1 < .8f) {
          float a = wrapPi(atan2f(f.z, f.x) - sk8.yaw);
          a -= sgn(a) * std::min(fabsf(a), .95f);
          sk8.yaw += clampf(a * 3, -3.2f, 3.2f) * DT;
        }
      }  // the body turns the board along its side, as a wall does
      if (sk8.st == SK_AIR) {
        vec3 l = c.local(sk8.pos);
        if (fabsf(l.x) < c.s().half.x && fabsf(l.z) < c.s().half.z && l.y > bodyTop(c.kind, l.x)) sk8.over = c.kind;
      }
    }
  }
  void offBail() {
    Skel k = sk8.sk;
    vec3 v = (sk8.rp[0] - sk8.rq[0]) / DT;
    sk = k;
    for (int i = J_SOL; i < J_N; i++) sk.j[i] = sk.j[PARENT[i]];
    sk8.cb = Combo();
    rag.start(sk, v);
    rag.t = 1;
    mode(PM_RAGDOLL);
    board = true;
  }

  void step(const Input &in, float dt) {
    clock += dt;
    updateCases(dt);
    if(hero.mode!=PM_FOOT || act==A_CLIMB || act==A_VAULT || act==A_FENCE)feel.reset(hero.weapon);
    sinceMode += dt;
    shake = damp(shake, 0, 5, dt);
    ignoreT = std::max(0.f, ignoreT - dt);
    visY = damp(visY, 0, 15, dt);
    dip = damp(dip, 0, 7, dt);
    slide = damp(slide, {0, 0, 0}, 9, dt);
    fadeT = std::max(0.f, fadeT - dt * 1.4f);
    lookBack = in.down[K_V] && sexNpc < 0 && grabT <= 0;
    grabT = std::max(0.f, grabT - dt);
    if (closing >= 0 && (closeT -= dt) < 0) {
      Vehicle &c = cars.v[closing];
      if (hero.veh == closing || target == closing || !c.on || fabsf(c.door) < .01f)
        closing = -1;
      else {
        c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 4);
        if (fabsf(c.door) < .02f) {
          c.door = 0;
          snd.play(SX_DOOR, .35f);
        }
      }
    }
    if (alarm.t > 0 && alarm.id >= 0) {
      Vehicle &c = cars.v[alarm.id];
      alarm.t -= dt;
      bool on = fmodf(alarm.t, .8f) < .4f && alarm.t > 0 && c.driver < 0;
      if (c.gen == alarm.gen && c.driver < 0)
        c.lights = on ? VL_LEFT | VL_RIGHT | VL_HORN : 0;
      else
        alarm.id = -1;
    }
    events();
    static const Input none;
    const bool over = hero.dead || hero.busted;
    const Input &k = over ? none : in;
    if (over) {
      ending(dt);
    }
    if (hero.mode == PM_BOARD) {
      nearVeh = -1;
      aboard(k);
      if (hero.mode == PM_BOARD) return;
    }
    if (hero.mode == PM_FOOT)
      onFoot(k, dt);
    else if (hero.mode == PM_SWIM)
      swimming(k, dt);
    else if (hero.mode == PM_ENTER)
      entering(k, dt);
    else if (hero.riding())
      driving(k, dt);
    else if (hero.mode == PM_RAGDOLL)
      limp(k, dt);
    updateRazors(dt);
    if (hero.mode != PM_BOARD) pose(dt);
  }

  // Advance in combat time, after interpreting input and before solving the arms.
  // Power makes a slash available. Only a slash or deliberate guard draws steel.
  void updateRazors(float dt) {
    auto &rig = Chrome::rig;
    if (hero.mode != PM_FOOT || hero.weapon != WP_FISTS || hero.dead || hero.busted || !Chrome::blades()) {
      rig.fold();
      return;
    }
    const bool cut = act == A_HIT && clip && clip != &CL_KICK && clip != &CL_BAT;
    const bool guard = act == A_MOVE && aiming && sighting;
    if (!cut && act != A_MOVE) {
      rig.fold();
      return;
    }
    // Leave room for another input after the follow-through, never cycle
    // the motors between queued cuts. Moving off ends the grace period.
    rig.bladeHold = cut ? .26f : len(hv) > .6f ? 0.f : std::max(0.f,rig.bladeHold-dt);
    const bool draw = guard || rig.bladeHold > 0;
    const float before = rig.sleeve;
    if (draw != rig.armed) {
      if (draw && before < .34f) snd.play(SX_EDGE_OUT,cut?.34f:.53f,-.28f);
      if (!draw && before >= .34f) snd.play(SX_EDGE_IN,.32f,.12f);
      rig.armed = draw;
    }
    // A cold draw is fully extended at 100 ms, before first contact at 160 ms.
    rig.sleeve = sat(before + dt*(draw ? (cut ? 10.5f : 5.6f) : -3.55f));
    if (before < .34f && rig.sleeve >= .34f) snd.play(SX_EDGE_OUT,cut?.21f:.33f,.39f,1.13f);
  }

  // Quiet, asymmetric street stance. Work in body space before solving the
  // limbs, leaving the planted foot targets and stair corrections to moveBody.
  void streetIdle(BodyIn &o, float w) const {
    if (w <= 0) return;
    const vec3 f = yawDir(hero.yaw), u{0,1,0}, r = cross(f,u);
    float t = clock;
    float breath = sinf(1.54f*t + .29f*sinf(.72f*t));
    float load = sinf(.82f*t + .56f*sinf(.39f*t) - .85f);
    load *= 1.33f-.33f*load*load;  // linger over the loaded leg
    // The eyes lead each glance, the collar follows a little later.
    auto glance = [](float sec) {
      float a = fmodf(sec,17.6f);
      return .45f*smooth(1.8f,2.44f,a)*smooth(4.33f,3.37f,a)
            -.54f*smooth(8.5f,9.25f,a)*smooth(11.9f,10.76f,a)
            -.16f*smooth(12.04f,12.42f,a)*smooth(13.45f,12.76f,a);
    };
    float watch = glance(t), turn = glance(t-.22f);
    float settle = .5f-.5f*load*load;
    o.pelvis += (r*(.035f*load) - u*(.013f+.018f*settle-.0045f*breath) - f*(.012f+.008f*load))*w;
    o.hipR = norm(o.hipR + (u*(.043f*load) - f*(.104f+.038f*load))*w);
    o.spine = norm(o.spine + (r*(-.044f*load) + f*(.021f-.028f*breath))*w);
    o.shR = norm(o.shR + (f*(.078f-.26f*turn+.034f*load) - u*(.026f+.046f*load))*w);
    o.look = norm(o.look + (r*(watch+.036f*load) + u*(.021f*breath+.083f*turn-.018f-.048f*settle))*w);
    for (int q=0; q<2; ++q) {
      float side = q ? 1.f : -1.f;
      vec3 &hand = q ? o.haR : o.haL, &elbow = q ? o.elbR : o.elbL;
      float lag = sinf(1.54f*t-.58f+.16f*side);
      vec3 offset = r*(side*(.078f+.006f*breath)+.011f*load)
                  + f*(.050f-.017f*side+.015f*lag-.019f*side*load)
                  - u*(.517f+.006f*side-.006f*lag+.004f*side*load);
      hand = lerpM(hand,shoulderAt(o,q)+offset,w);
      elbow = lerpM(elbow,-f+r*(side*(.46f+.10f*load))-u*.31f,w);
    }
  }

  // ---- the picture of him ----
  BodyIn standing(float dt) {  // everything he does on his own two feet, in the world
    const vec3 b = base(), F = yawDir(hero.yaw), U{0, 1, 0};
    Move m;
    m.phase = phase;
    m.speed = len(hv);
    m.lean = lean;
    m.acc = acc;
    m.crouch = std::max(sneaking ? .8f : 0, dip);
    if (aiming && m.speed > .1f) m.dir = wrapPi(atan2f(hv.z, hv.x) - hero.yaw);
    const float grip = hero.weapon ? 1.f : 0;
    if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
      float sc;
      const float u = climbT(sc);
      PoseKey k = act == A_VAULT ? mirrored(keyAt(CL_VAULT, u)) : keyAt(CL_CLIMB, u);
      if (act == A_FENCE) {
        PoseKey a = keyAt(CL_CLIMB, u * 1.25f), v = keyAt(CL_VAULT, lerpM(.25f, 1, smooth(.5f, 1, u)));
        k = mixKey(a, v, smooth(.50f, .62f, u));
      }
      const float beat = hero.p.y * 5.5f;
      if (sc < 1) {
        k = keyAt(CL_CLIMB, .2f);
        k.v[KP_LY] = .16f + .20f * sinf(beat);
        k.v[KP_RY] = .16f - .20f * sinf(beat);
        k.v[KP_LX] = k.v[KP_RX] = .22f;
      }
      BodyIn o = poseBody(b, hero.yaw, k, look);
      vec3 e = lg.car >= 0 ? cars.v[lg.car].at(lg.edge) : lg.edge, rt = cross(F, U);
      float w = act == A_VAULT ? smooth(.05f, .2f, u) * smooth(.75f, .55f, u)
                               : smooth(.02f, .14f, u) * smooth(act == A_FENCE ? .72f : .84f, act == A_FENCE ? .6f : .7f, u);
      if (sc < 1) {
        w = 1;
        for (int q = 0; q < 2; q++)
          reachTo(o, q, vec3{e.x, b.y + 1.66f + (q ? .20f : -.20f) * sinf(beat), e.z} + rt * (q ? .20f : -.20f) - F * .02f,
                  -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, 1);
      } else
        for (int q = 0; q < 2; q++)
          if (act != A_VAULT || q == 1)
            reachTo(o, q, e + rt * (q ? .20f : -.20f) + F * .05f + U * .035f, -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, w, F * .02f - U * .07f);
      return o;
    }
    if (act == A_ROLL) return poseBody(b, hero.yaw, keyAt(CL_ROLL, actT), look);
    if (act == A_LAND) {
      PoseKey k = keyAt(CL_LAND, actT / actD * CL_LAND.len());
      BodyIn o = poseBody(b, hero.yaw, k, look, grip);
      if (heavy()) carry(o);
      return o;
    }
    if (act == A_HIT && clip) {
      if(hero.weapon==WP_FISTS && clip!=&CL_KICK && clip!=&CL_BAT && (Chrome::blades()||Chrome::rig.sleeve>.03f))
        return Razor::Arc(clip,actT,clipHit,actD).body(b,hero.yaw,look);
      BodyIn o = poseBody(b, hero.yaw, keyAt(*clip, actT), look, 1);
      if (clip == &CL_BAT) {
        vec3 rt = cross(F, U);
        float a = lerpM(-2.6f, 2.2f, smooth(.10f, .34f, actT));
        a = lerpM(a, 1.2f, smooth(.36f, .6f, actT));
        vec3 t = norm(F * (sinf(a + 1.2f) * .9f) - rt * cosf(a + 1.2f) + U * lerpM(.75f, .15f, smooth(.1f, .22f, actT)));
        reachTo(o, 0, o.haR + (o.haL - o.haR) * .12f, -U - rt, 1);
        gripAlong(o, 1, t);
        gripAlong(o, 0, t);
      }
      return o;
    }
    if (act == A_AIR) {
      static const PoseKey rise = {{0,     0,    .93f, .08f, .10f, 0,     .1f,  -.1f, .20f,  .20f, .09f, -.5f,
                                    -.12f, .05f, .10f, -.9f, .24f, -.16f, .14f, .10f, -.26f, .18f, .05f}},
                           drop = {
                               {0, 0, .94f, -.02f, .14f, 0, 0, 0, .16f, .10f, .13f, .1f, -.06f, .16f, .14f, -.3f, .16f, .08f, .34f, .14f, .06f, .36f, -.35f}};
      PoseKey k = mixKey(rise, drop, smooth(2.5f, -2.5f, vy));
      float fl = smooth(-6, -11, vy);
      for (int q = 0; q < 2; q++) {
        float a = clock * 9 + q * PI;
        k.v[(q ? KP_BX : KP_AX)] += .22f * fl * cosf(a);
        k.v[(q ? KP_BY : KP_AY)] += .22f * fl * sinf(a);
        k.v[q ? KP_RX : KP_LX] += .14f * fl * sinf(a);
      }
      BodyIn o = poseBody(b, hero.yaw, k, look, grip);
      if (heavy())
        carry(o);
      else if (aimW > .02f)
        aimPose(o, aimDir, hero.weapon == WP_SMG, aimW, bodyKick());
      return o;
    }
    if (idleClip >= 0 && act == A_MOVE && hero.weapon != WP_FISTS) return poseBody(b, hero.yaw, keyAt(idler(), actT), look, grip);
    BodyIn o = moveBody(b, hero.yaw, m, look, clock);
    if (hero.mode==PM_FOOT && ground && act==A_MOVE && hero.weapon==WP_FISTS && !hero.dead && !hero.busted)
      streetIdle(o,smooth(.83f,.045f,m.speed)*smooth(.45f,0,m.crouch)*(1-std::max(aimW,Chrome::rig.sleeve)));
    float gl = 0, gr = 0;
    if (ground && plat < 0) {
      auto at = [&](vec3 q) { return clampf(W.ground(q.x, q.z, hero.p.y + .36f).y - hero.p.y, -.30f, .36f); };
      gl = at(o.anL);
      gr = at(o.anR);
    }
    footL = damp(footL, gl, 20, dt);
    footR = damp(footR, gr, 20, dt);
    o.anL.y += footL;
    o.toeL.y += footL;
    o.anR.y += footR;
    o.toeR.y += footR;
    o.pelvis.y += std::min(0.f, std::min(footL, footR)) * .85f;
    o.haL.y += std::min(0.f, std::min(footL, footR)) * .85f;
    o.haR.y += std::min(0.f, std::min(footL, footR)) * .85f;  // each foot finds its own stair or slope
    if (slope.y < .72f && ground) {
      o.pelvis += U * -.16f;
      o.spine = norm(o.spine - flat(slope) * .35f);
      for (int q = 0; q < 2; q++) (q ? o.haR : o.haL) += U * .28f + cross(F, U) * (q ? .24f : -.24f);
    }
    if (heavy() && !hero.busted) {
      carry(o);
      return o;
    }
    if (grip > 0 && aimW < .5f)
      for (int q = 0; q < 2; q++)
        if (q || hero.weapon == WP_SMG) {
          if (hero.weapon == WP_SMG) {
            vec3 rt = cross(F, U), g = o.pelvis + F * .24f + U * .16f + rt * .08f;
            reachTo(o, q, q ? g : g + F * .16f - rt * .16f + U * .05f, -U + (q ? rt : -rt), 1, q ? rt * -.112f : U * .11f);
          } else if (len(o.pmR) < .1f)
            gripAlong(o, 1, norm(F + U * (hero.weapon == WP_BAT ? -.35f : -.9f)));
        }
    if (aimW > .02f) {
      if (gunOut())
        aimPose(o, aimDir, hero.weapon == WP_SMG, aimW, bodyKick());
      else {
        PoseKey g = keyAt(CL_JAB, 0);
        BodyIn e = poseBody(b, hero.yaw, g, look, 1);
        o.haL = lerpM(o.haL, e.haL, aimW);
        o.haR = lerpM(o.haR, e.haR, aimW);
        o.pmL = e.pmL;
        o.pmR = e.pmR;
        o.look = norm(aimDir);
      }
    }
    if(hero.weapon==WP_FISTS && Chrome::rig.sleeve>0 && Chrome::blades() && !hero.busted){
      const float w=smooth(.04f,.93f,Chrome::rig.sleeve);
      for(int q=0;q<2;++q){
        float side=q?1.f:-1.f;
        vec3 &hand=q?o.haR:o.haL,away=cross(F,U)*side,sh=shoulderAt(o,q);
        float swing=.24f*dot(hand-sh,F);
        hand=lerpM(hand,sh+F*(.295f+swing)+away*.124f-U*(.249f-.115f*aimW-swing*.6f),w);
        vec3 &elbow=q?o.elbR:o.elbL, &palm=q?o.pmR:o.pmL;
        elbow=lerpM(elbow,away*.8f-F*.6f-U,w);
        // Roll the wrist through a neutral angle as the fingers close.
        if (len(palm)<.01f) palm=restPalm(norm(hand-sh+F*.07f),cross(o.spine,o.shR),o.spine,q)*.07f;
        palm=norm(lerpM(norm(palm),norm(away+U*.36f),w)+F*(2*w*(1-w)))*lerpM(len(palm),.104f,w);
      }
    }
    if (hero.busted) {
      BodyIn e = poseBody(b, hero.yaw, keyAt(CL_HANDSUP, .5f), look);
      float w = smooth(0, .4f, hero.deadT);
      o.haL = lerpM(o.haL, e.haL, w);
      o.haR = lerpM(o.haR, e.haR, w);
      o.elbL = e.elbL;
      o.elbR = e.elbR;
    }
    return o;
  }
  // The left hand closes on the tool wherever the right one has really put it: at `at` in its own frame, round a bar that runs along `bar`, the palm more or
  // less towards `face`. The forearm turns the hand, and the hand moves the forearm, so it goes round three times.
  void clasp(BodyIn &o, vec3 at, vec3 bar, vec3 face) const {
    for (int i = 0; i < 3; i++) {
      const Skel k = solveBody(o);
      mat4 X;
      if (!fist(k, hero.weapon, toolDir(), X)) return;
      const vec3 h = k.j[J_HAL], fd = norm(h - k.j[J_ELL]), a = xdir(X, bar);
      vec3 pm = cross(a, fd);
      if (len(pm) < .15f) return;
      pm = norm(pm);
      if (dot(pm, xdir(X, face)) < 0) pm = -pm;
      o.pmL = pm * .112f;
      o.haL = h + xform(X, at) - (h + norm(projPlane(fd, pm)) * .070f + pm * .030f);
    }
  }
  // The right hand closes round the grip, which stands along `up`: the palm lies square to the forearm, so that the wrist stays straight.
  void grasp(BodyIn &o, vec3 up, vec3 face, float k) const {
    for (int i = 0; i < 2; i++) {
      const Skel sk_ = solveBody(o);
      vec3 pm = cross(up, norm(sk_.j[J_HAR] - sk_.j[J_ELR]));
      if (len(pm) < .15f) return;
      pm = norm(pm);
      if (dot(pm, face) < 0) pm = -pm;
      o.pmR = norm(lerpM(face, pm, k)) * .112f;
    }
  }
  // Both hands on the launcher, long guns or saw.
  void carry(BodyIn &o) const {
    const vec3 U{0, 1, 0}, F = yawDir(hero.yaw), rt = cross(F, U), d = toolDir(), up = norm(projPlane(U, d)), s = cross(d, up);
    const vec3 f0 = norm(flat(d) + F * .01f), sr = cross(f0, U);
    if (longGun()) {
      const float w = smooth(.05f, .95f, aimW);
      o.shR = norm(lerpM(o.shR, projPlane(sr - f0 * .32f, o.spine), .55f + .45f * w));
      o.spine = norm(o.spine - f0 * (.06f * w + .09f * bodyKick()));
      const vec3 g = lerpM(o.pelvis + F * .16f + U * .20f + rt * .17f,
                           shoulderAt(o, 1) + d * .275f - s * .06f - up * .085f, w) - d * (.05f * bodyKick());
      reachTo(o, 1, g, -up * .9f + s * .55f, 1, -s * .112f);
      grasp(o, up, -s, 1 - w);
      const float x = hero.weapon == WP_RAIL ? .385f : .44f - .092f * pump(), z = hero.weapon == WP_RAIL ? .022f : .047f;
      reachTo(o, 0, g + d * (x - .05f) + up * z - s * .05f, -up * .9f - s * .45f + d * .25f, 1, s * .112f);
      clasp(o, {x, 0, z}, {1, 0, 0}, {0, 0, -1});
      return;
    }
    if (hero.weapon == WP_RPG) {
      const float w = smooth(.05f, .95f, aimW * (1 - loadW())), l = loadW();
      o.shR = norm(lerpM(o.shR, projPlane(sr - f0 * .34f, o.spine), .55f + .45f * w));
      o.hipR = norm(lerpM(o.hipR, projPlane(sr - f0 * .22f, o.up), w * .6f));
      o.spine = norm(o.spine - f0 * (.05f * w) + f0 * (.05f * l) - f0 * (.10f * kick));
      const vec3 sh = shoulderAt(o, 1);
      const vec3 g = lerpM(o.pelvis + F * .15f + U * .24f + rt * .22f, sh + d * .235f - s * .055f + up * .010f, w) - d * (.05f * kick) + up * (.035f * kick);
      o.look = norm(lerpM(o.look, lerpM(d, norm(F + U * -.25f), l), std::max(w, l * .8f)));
      reachTo(o, 1, g, -up * .9f + s * .55f, 1, -s * .112f);
      grasp(o, up, -s, 1 - w);
      reachTo(o, 0, g + d * .17f + up * .06f - s * .04f, -up * .9f - s * .45f + d * .25f, 1, s * .112f);
      clasp(o, {.170f, 0, LAUNCH_Z}, {1, 0, 0}, {0, -1, 0});  // round the bare tube ahead of the trigger
      if (vec3 h = o.haL, palm = o.pmL; l > .01f) {  // down to the belt for a round, up to the mouth with it, and home
        const float a = loadT;
        const vec3 belt = o.pelvis - rt * .22f - F * .10f + U * .04f, mouth = g + d * (LAUNCH_X + .20f) + up * .035f, seat = mouth - d * .13f;
        vec3 q = lerpM(belt, mouth, smooth(.42f, .95f, a));
        q = lerpM(q, seat, smooth(1.02f, 1.16f, a));
        q = lerpM(h, q, smooth(.05f, .38f, a));
        h = lerpM(q, h, smooth(1.28f, LOAD, a));
        palm = lerpM(palm, up * .10f + s * .05f, l);
        reachTo(o, 0, h, -up * .9f - s * .5f, 1, palm);
      }
      return;
    }
    const float w = aimW, k = clock * TAU, buzz = sawT > .7f ? .0022f + .0028f * rev + .003f * bite : 0;
    const vec3 v = U * (sinf(k * 31) * buzz) + rt * (sinf(k * 23 + 1) * buzz);
    float y = 0;
    if (kerf.on && kerf.idle < .2f) y = (kerf.at.y - hero.p.y - 1.1f) * .35f;
    o.shR = norm(lerpM(o.shR, projPlane(sr - f0 * .30f, o.spine), .35f + .55f * w));
    o.spine = norm(o.spine + f0 * (.10f * w + .05f * bite));
    vec3 g = lerpM(o.pelvis + F * .06f + U * .16f + rt * .24f, vec3{o.pelvis.x, hero.p.y + 1.0f + y, o.pelvis.z} + F * (.20f + .05f * bite) + rt * .10f, w) + v;
    vec3 h = g + d * (SAW_BOW.x + .05f) + up * (SAW_BOW.z - .01f) - s * (.03f + SAW_BOW.y);
    if (sawT >= 0 && sawT < .72f) {  // two pulls on the cord
      const float a = fmodf(sawT, .36f) / .36f, p = smooth(0, .45f, a) * smooth(1, .55f, a);
      g = lerpM(g, o.pelvis + F * .20f + U * .10f + rt * .18f, .6f);
      h = g + d * .26f + up * .10f - s * .10f + (U * .30f - rt * .16f + d * .04f) * p;
      o.spine = norm(o.spine + f0 * (.10f - .10f * p));
    }
    o.look = norm(lerpM(o.look, d + U * .05f, w * .8f));
    reachTo(o, 1, g + up * SAW_GRIP.z, -up * .7f + s * .8f, 1, -s * .112f);
    grasp(o, norm(d + up), -s, 1);
    reachTo(o, 0, h, -up * .5f - s * .8f, 1, -up * .11f);
    if (sawT >= .72f) clasp(o, SAW_BOW, {0, 1, 0}, {0, 0, -1});
  }
  BodyIn swimmer() const {  // crawl when he is going somewhere, treading water when he is not
    const vec3 b = base();
    float v = sat(len(flat(hv)) / 1.2f), a = phase;
    if (act == A_CLIMB || act == A_FENCE) return BodyIn();
    PoseKey k = {};
    float s = sinf(a), c = cosf(a), tread = clock * 4;
    float *q = k.v;
    q[KP_X] = -.10f * v;
    q[KP_Y] = lerpM(.88f, 1.26f, v);
    q[KP_TILT] = lerpM(.12f, 1.38f, v);
    q[KP_BEND] = lerpM(.05f, -.14f, v);
    q[KP_HTW] = .16f * s * v;
    q[KP_STW] = -.42f * c * v;
    q[KP_SIDE] = 0;
    float kl = sinf(a * 3) * .13f, wl = .5f + .5f * sinf(tread);
    q[KP_LX] = lerpM(.08f - .16f * wl, -.86f, v);
    q[KP_LY] = lerpM(.10f + .16f * wl, 1.10f + kl, v);
    q[KP_LZ] = lerpM(.16f + .12f * wl, .09f, v);
    q[KP_LP] = lerpM(-.4f, -2.7f, v);
    q[KP_RX] = lerpM(.08f - .16f * (1 - wl), -.86f, v);
    q[KP_RY] = lerpM(.26f - .16f * wl, 1.10f - kl, v);
    q[KP_RZ] = lerpM(.28f - .12f * wl, .10f, v);
    q[KP_RP] = q[KP_LP];
    q[KP_LOOK] = lerpM(.05f, -.25f, v);
    auto arm = [&](int o, float t) {
      float up = sinf(t), fw = cosf(t);
      q[o] = lerpM(.26f + .06f * sinf(tread * 1.3f + o), up > 0 ? -.10f - .22f * up : .16f - .30f * up, v);
      q[o + 1] = lerpM(-.16f, .12f + .42f * fw, v);
      q[o + 2] = lerpM(.30f + .10f * cosf(tread * 1.3f), .10f + .12f * std::max(0.f, up), v);
    };
    arm(KP_AX, a);
    arm(KP_BX, a + PI);
    return poseBody(b, hero.yaw, k, look);
  }
  // ---- sex: the whole scene, from collar-grab to coming on her. Nothing here is ever saved.
  void pose(float dt) {
    const bool busy =
        hero.mode != PM_FOOT || act == A_CLIMB || act == A_FENCE || act == A_ROLL || act == A_HIT || (hero.weapon==WP_FISTS&&Chrome::blades()) || hero.weapon == WP_SMG || heavy() || hero.busted || aimW > .2f;
    stowT = busy && !(hero.mode == PM_ENTER && stage == S_WALK) ? .8f : stowT - dt;
    stow = damp(stow, stowT > 0 ? 1 : 0, 11, dt);
    if (hero.mode == PM_RAGDOLL) {
      sk = rag.skel(look);
      slide = {0, 0, 0};
      loc = moved(sk, base(), hero.yaw, {0, 0, 0}, 0);
      return;
    }
    if (hero.riding()) {
      sk = seated(cars.v[hero.veh], look);
      slide = {0, 0, 0};
      loc = moved(sk, base(), hero.yaw, {0, 0, 0}, 0);
      stow = 1;
      return;
    }
    Skel t;
    if (hero.mode == PM_ENTER && target >= 0 && stage != S_WALK)
      t = doorway(cars.v[target]);
    else if (hero.mode == PM_SWIM && act != A_CLIMB && act != A_FENCE)
      t = sized(solveBody(swimmer()), base(), look.scale);
    else {
      BodyIn b = standing(dt);
      if (board && stow < .99f) hold(b);
      t = sized(solveBody(b), base(), look.scale);
    }
    Skel l = moved(t, base(), hero.yaw, {0, 0, 0}, 0);
    if (mixT < mixD) {
      mixT += dt;
      l = blendSkel(from, l, smooth(0, 1, mixT / mixD));
    }
    loc = l;
    sk = world(l);
  }
  Skel doorway(const Vehicle &c) const {  // reaching for the handle, pulling the driver out, sliding in, climbing out
    const bool two = twoWheels(c);
    Move m;
    BodyIn b = moveBody(hero.p, hero.yaw, m, look, clock);
    vec3 U{0, 1, 0}, F = yawDir(hero.yaw), rt = cross(F, U);
    const int h = side < 0 ? 0 : 1;
    if (stage == S_SMASH) {
      PoseKey k = keyAt(CL_HOOK, stT * .75f);
      if (side > 0) k = mirrored(k);
      return sized(solveBody(poseBody(hero.p, hero.yaw, k, look, 1)), hero.p, look.scale);
    }
    if (stage == S_OPEN) {
      b.spine = norm(b.spine + F * .12f);
      reachTo(b, h, handle(c, fabsf(c.door)), -U + rt * (h ? .6f : -.6f), smooth(0, .10f, stT));
      return sized(solveBody(b), hero.p, look.scale);
    }
    if (stage == S_PULL) {
      float w = smooth(0, .22f, stT), out = smooth(.26f, .5f, stT);
      b.spine = norm(b.spine + F * (.55f * w * (1 - out)) - F * (.25f * out));
      b.pelvis -= U * (.10f * w) + F * (.10f * out);
      b.shR = norm(b.shR + F * (.5f * out));
      vec3 s = c.at(c.s().seat + vec3{.05f, .35f, side * .12f}), e = c.at(doorLocal(c, side) + vec3{-.7f, 1.0f, side * .4f});
      for (int q = 0; q < 2; q++) reachTo(b, q, lerpM(s, e, out) + rt * (q ? .1f : -.1f), -U + rt * (q ? .5f : -.5f), w * smooth(.62f, .5f, stT));
      return sized(solveBody(b), hero.p, look.scale);
    }
    Skel a = sized(solveBody(b), hero.p, look.scale), d = ducking(c, c.yaw()), s = seated(c, look);
    if (stage == S_OUT) {
      float D = two ? .36f : .60f, u = sat((stT - (two ? 0 : .10f)) / (D - (two ? 0 : .10f)));
      return u < .5f ? blendSkel(s, d, smooth(0, .5f, u)) : blendSkel(d, a, smooth(.5f, 1, u));
    }
    vec3 q = st0;
    a = moved(a, hero.p, hero.yaw, q, hero.yaw);
    float u = sat(stT / sitD);
    return u < .42f ? blendSkel(a, d, smooth(0, .42f, u)) : blendSkel(d, s, smooth(.42f, 1, u));
  }
  void hold(BodyIn &b) const {
    float w = 1 - stow;
    vec3 F = yawDir(hero.yaw), rt = cross(F, vec3{0, 1, 0}), sh = shoulderAt(b, 0);
    reachTo(b, 0, sh - vec3{0, .50f, 0} - rt * .055f + F * .03f, -F - rt * .3f, w, rt * .085f);
  }  // the board rides under the left arm
  // Where the carried skateboard is: under the arm, or across the back when both hands are busy.
  mutable bool put = false;  // the board is with the car or strapped to the bike, and stays there when he is thrown off
  bool carried(vec3 &p, quat &q) const {
    if (hero.riding())
      put = true;
    else if (hero.mode != PM_RAGDOLL)
      put = false;
    if (!board || put || hero.mode == PM_BOARD || (hero.mode == PM_ENTER && (stage == S_IN || (stage == S_OUT && stT < .35f)))) return false;
    const vec3 *j = sk.j;
    vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), rt = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, rt));
    vec3 a = norm(f + up * .12f), lie = cross(norm(j[J_ELL] - j[J_HAL]), a), n = norm(projPlane((dot(lie, rt) < 0 ? lie : -lie) - rt * .30f - up * .03f, a)),
         p0 = j[J_HAL] + vec3{0, .105f, 0} + n * .058f + f * .02f - n * DECK_Y;  // flat against the outside of the forearm
    quat q0 = qbasis(a, n);
    a = norm(up + rt * .35f);
    n = norm(projPlane(-f, a));
    vec3 p1 = j[J_CHEST] - f * .155f - up * (hero.mode == PM_SWIM ? .20f : .05f);
    float w = smooth(0, 1, stow);
    if (Chrome::rig.owned & (1 << Chrome::SINK)) {
      // Cold Loop moves the mount to the left scapula. Build a square frame
      // even when one shoulder lifts, so the deck cannot lean into the spine.
      // The 105 mm half truck sits clear of the 65 mm cooler and its bezel.
      vec3 right = norm(cross(f, up));
      a = norm(up - right * .045f);
      n = -f;
      p1 = j[J_CHEST] - right * .204f - f * .161f - up * (hero.mode == PM_SWIM ? .20f : .119f);
      // Keep the original hand socket. Swing around the elbow and settle
      // parallel to the back, including in the swimming and climbing poses.
      p = lerpM(p0, p1, w) - (right * .157f + f * .124f) * sinf(PI * w);
    } else {
      p = lerpM(p0, p1, w) - (rt + f * .5f) * (.20f * sinf(PI * w));
    }
    q = qlerp(q0, qbasis(a, n), w);
    return true;
  }

  // ---- drawing, from the snapshot only ----
  void makeGuns() {
    Mesh m;
    MB b(&m);
    b.st = S(0xb98a4e, M_WOOD, .45f);
    Ring w[] = {{{0, 0, -.13f}, {.017f, 0, 0}, {0, .017f, 0}, rgb(0x3a2a1c)}, {{0, 0, -.115f}, {.014f, 0, 0}, {0, .014f, 0}, rgb(0x2a2422)},
                {{0, 0, .12f}, {.014f, 0, 0}, {0, .014f, 0}, rgb(0x2a2422)},  {{0, 0, .13f}, {.0145f, 0, 0}, {0, .0145f, 0}, rgb(0xc09a5e)},
                {{0, 0, .40f}, {.024f, 0, 0}, {0, .024f, 0}, rgb(0xc8a468)},  {{0, 0, .62f}, {.032f, 0, 0}, {0, .032f, 0}, rgb(0xcfae72)},
                {{0, 0, .70f}, {.030f, 0, 0}, {0, .030f, 0}, rgb(0xcfae72)},  {{0, 0, .715f}, {.012f, 0, 0}, {0, .012f, 0}, rgb(0xcfae72)}};
    for (auto &r_ : w) {
      r_.mat = M_PLAIN;
      r_.rough = .45f;
    }
    b.loft(w, 8, 12);
    gun[WP_BAT].upload(m);
    m.clear();  // built along z, the thumb side of the fist
    b.st = S(0x23252a, M_METAL, .38f, 0, .5f);
    b.roundBox({.055f, 0, .062f}, {.095f, .012f, .017f}, .004f);
    b.st = S(0x3a3d44, M_METAL, .30f, 0, .7f);
    b.roundBox({.052f, 0, .078f}, {.100f, .0115f, .011f}, .003f);
    b.cyl({.14f, 0, .070f}, {.158f, 0, .070f}, .006f, .006f, 8);
    b.st = S(0x17181b, M_PLAIN, .7f);
    b.X = mTrans({-.012f, 0, .0f}) * mQuat(qaxis({0, 1, 0}, .22f));
    b.roundBox({0, 0, -.008f}, {.021f, .0135f, .058f}, .005f);
    b.X = mat4();
    b.st = S(0x23252a, M_METAL, .4f, 0, .5f);
    b.box({.045f, 0, .025f}, {.022f, .003f, .003f});
    b.box({.066f, 0, .036f}, {.003f, .003f, .013f});
    b.box({.142f, 0, .092f}, {.004f, .002f, .004f});
    gun[WP_PISTOL].upload(m);
    m.clear();
    b.st = S(0x1f2125, M_METAL, .45f, 0, .5f);
    b.roundBox({.09f, 0, .075f}, {.155f, .018f, .030f}, .006f);
    b.st = S(0x2c2f35, M_METAL, .35f, 0, .6f);
    b.cyl({.24f, 0, .080f}, {.36f, 0, .080f}, .010f, .010f, 10);
    b.cyl({.31f, 0, .080f}, {.365f, 0, .080f}, .014f, .014f, 10);
    b.st = S(0x141518, M_PLAIN, .7f);
    b.roundBox({0, 0, -.005f}, {.021f, .014f, .058f}, .005f);
    b.roundBox({.165f, 0, .030f}, {.034f, .017f, .022f}, .006f);
    b.st = S(0x2a2c31, M_METAL, .4f, 0, .5f);
    b.X = mTrans({.085f, 0, .0f}) * mQuat(qaxis({0, 1, 0}, -.14f));
    b.roundBox({0, 0, -.045f}, {.017f, .011f, .095f}, .003f);
    b.X = mat4();
    b.st = S(0x1b1d21, M_METAL, .5f, 0, .4f);
    b.box({-.13f, 0, .088f}, {.070f, .006f, .006f});
    b.box({-.13f, 0, .050f}, {.070f, .005f, .005f});
    b.roundBox({-.205f, 0, .055f}, {.008f, .014f, .050f}, .004f);
    b.box({.20f, 0, .112f}, {.004f, .003f, .008f});
    b.box({-.02f, 0, .112f}, {.008f, .008f, .007f});
    gun[WP_SMG].upload(m);
    m.clear();
    Arms::launcher(b);
    gun[WP_RPG].upload(m);
    m.clear();
    Arms::saw(b);
    gun[WP_SAW].upload(m);
  }
  void drawItem(const Skel &k, int item, vec3 aim = {0, 0, 0}) {  // whatever anyone holds in the right fist: Weapon in the low bits, 16 for the muzzle flash.
                                                                  // aim: where a gun points, else along the forearm. Police use it too
    int w = item & 15;
    if (w <= 0 || w >= WP_N) return;
    if (w == WP_SHOTGUN || w == WP_RAIL) {
      mat4 x;
      if (fist(k, w, aim, x)) under::streetLong(w, x, pump(), railCharge, hero.ammo[w], (item & 16) != 0);
      return;
    }
    if (!gun[w].n) makeGuns();
    mat4 X;
    if (!fist(k, w, aim, X)) return;
    R.inst(&gun[w], X);
    if (w == WP_RPG) {
      if (!(item & 32)) R.inst(&havoc.round_, X * mTrans({LAUNCH_X, 0, LAUNCH_Z}));
      if (item & 64) {  // the next round, in the left hand, nose along the tube
        const vec3 l = k.j[J_HAL], x = norm(vec3{X.m[0], X.m[1], X.m[2]}), z = norm(vec3{X.m[8], X.m[9], X.m[10]});
        R.inst(&havoc.round_, frame(x, cross(z, x), z, l + z * .055f - x * .09f));
      }
      if (item & 16) R.light(xform(X, {NOZZLE_X - .5f, 0, LAUNCH_Z}), vec3{1, .72f, .35f} * 9.f, 9);
      return;
    }
    if (item & 16) {
      vec3 m = xform(X, {w == WP_SMG ? .40f : .20f, 0, .075f});
      R.light(m, vec3{1, .72f, .35f} * 4.f, 3.6f);
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (s.flags & SNF_HIDE) return;
    bool hide = false;
    if (hide || len(v.eye - s.sk.j[J_HEAD]) < .42f) return;
    if (!havoc.round_.n) havoc.make();
    Look dressed = look;
    dressed.lcMotion = sat(len(flat(s.vel))*.155f);
    dressed.lcClock = s.t;
    dressed.lcSeated = s.mode == PM_CAR || s.mode == PM_BIKE || s.mode == PM_SWIM;
    drawPerson(b, s.sk, dressed, 0, speechBus::expression("DEX",s.t));
    if ((Chrome::rig.owned & (1 << Chrome::SINK)) && (s.flags & SNF_BOARD) &&
        s.mode != PM_BOARD && !LC::scene && !v.streetEyes && len(s.boardP - v.eye) > .62f) {
      // Use the interpolated board axes, not the current simulation's stow
      // timer. The two retaining bands then follow the deck in replays too.
      vec3 spine = norm(s.sk.j[J_CHEST] - s.sk.j[J_PELVIS]);
      float lock = smooth(.963f, .997f, dot(spine, qrot(s.boardQ, {1, 0, 0})));
      if (lock > .01f) {
        MB mount = b;
        mount.X = mTrans(s.boardP) * mQuat(s.boardQ);
        for (float x : {-.104f, .116f}) {
          // Pull the webbing tight over the concave grip and hook it
          // around the inner rail. The buckle sits clear of the cooler.
          float y = DECK_Y + .010f - .026f * (1 - lock);
          mount.st = S(0x32383e, M_CLOTH, .71f);
          mount.box({x,y,0}, {.015f,.004f,.108f});
          for (float z : {-.105f,.105f})
            mount.box({x,.068f,z}, {.015f,.047f * lock,.004f});
          // Close the loop against the underside of the deck, then bridge
          // from its inner edge to the inset leather panel on the coat.
          mount.box({x,.024f,0}, {.015f,.004f,.108f * lock});
          mount.st = S(0x202633, M_METAL, .34f, 0, .66f);
          mount.roundBox({x,.013f,.096f}, {.024f,.027f * lock,.014f}, .004f * lock);
          mount.st = S(0x343d49, M_METAL, .35f, 0, .59f);
          mount.box({x,.006f-.040f*lock,.100f}, {.016f,.040f*lock,.009f});
          mount.st = S(0x171d24, M_RUBBER, .56f);
          mount.box({x,.006f-.066f*lock,.101f}, {.023f,.015f*lock,.017f});
          mount.st = S(0x819199, M_METAL, .26f, 0, .79f);
          mount.box({x,y+.004f,.061f}, {.020f,.003f,.023f});
          mount.st = S(0x151b20, M_RUBBER, .58f);
          mount.box({x,y+.008f,.061f}, {.012f,.002f,.015f});
        }
      }
    }
    if(!NW::active()||!NW::fieldTool(b,s))drawItem(s.sk, s.item, s.aim);
    if (mat4 X; (s.item & 15) == WP_SAW && len2(s.pos - v.eye) < 26 * 26 && fist(s.sk, WP_SAW, s.aim, X)) {  // the chain
      const float gap = Arms::loop() / Arms::LINKS, off = fmodf(s.chain, gap * 2);
      for (int i = 0; i < Arms::LINKS; i++) R.inst(&havoc.link[i & 1], X * Arms::onBar(fmodf(i * gap + off, Arms::loop())));
    }
    if (s.mode != PM_CAR && s.mode != PM_BIKE && s.mode != PM_SWIM) fx.feet(s.sk, len(s.pos - v.eye));
  }
  // Cross hairs, or brackets round whoever is locked on. Drawn over the finished picture.
  void sight(const View &v, float a = 1) const {
    if (v.streetEyes && gunOut() && lockNpc < 0 && lockCar < 0 && lockUnit < 0 && (hero.weapon != WP_RPG || aimW < .3f)) {
      float x = ui.W * .5f, y = ui.H * .5f;
      ui.rect(x-2.2f,y-2.2f,4.4f,4.4f,{0,0,0,.68f*a});
      ui.rect(x-1.2f,y-1.2f,2.4f,2.4f,{.52f,1,1,a});
      return;
    }
    if (aimW < .3f || hero.mode != PM_FOOT) return;
    if (hero.weapon == WP_SAW) {  // how far round the doorway he is
      if (!kerf.on || kerf.idle > .4f) return;
      const float w = 150, x = ui.W * .5f - w * .5f, y = ui.H * .66f;
      ui.rect(x - 2, y - 2, w + 4, 10, {0, 0, 0, .55f * a});
      ui.rect(x, y, w * sat(kerf.u), 6, {1, .72f, .12f, .95f * a});
      return;
    }
    vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f), d = aimAt - v.eye;
    float z = dot(d, f), k = ui.H * .5f / tanf(v.fov * .5f);
    if (z < .3f) return;
    float x = ui.W * .5f + dot(d, rt) / z * k, y = ui.H * .5f - dot(d, up) / z * k;
    a *= smooth(.3f, .9f, aimW);
    bool lock = lockNpc >= 0 || lockCar >= 0 || lockUnit >= 0;
    vec4 c = lock ? vec4{1, .30f, .22f, .95f * a} : vec4{1, 1, 1, .9f * a}, sh{0, 0, 0, .45f * a};
    float g = lock ? clampf(k * (lockCar >= 0 ? 1.1f : .42f) / z, 11, 70) : 6 + 9 * kick, L = lock ? 9 : 8;
    if (hero.weapon == WP_RPG && !lock) {  // the marks in the glass: a chevron, and steps for the drop
      if (!loaded) c.w *= .35f;
      for (int p = 0; p < 2; p++) {
        const vec4 q = p ? c : sh;
        const float o = p ? 0.f : 1.f;
        for (int i = 0; i < 9; i++)
          for (float s : {-1.f, 1.f}) ui.rect(x + s * i * 1.5f - 1 - o, y + i * 1.5f - 1 - o, 2 + 2 * o, 2.5f + 2 * o, q);
        for (int i = 1; i < 4; i++) ui.rect(x - (11 - i * 2.5f) - o, y + 12 + i * 11.f - .75f - o, 2 * (11 - i * 2.5f) + 2 * o, 1.5f + 2 * o, q);
        for (float s : {-1.f, 1.f}) ui.rect(x + s * 34 - 11 - o, y - .75f - o, 22 + 2 * o, 1.5f + 2 * o, q);
      }
      return;
    }
    for (int i = 0; i < 4; i++) {
      float sx = i & 1 ? 1.f : -1.f, sy = i & 2 ? 1.f : -1.f;
      for (int p = 0; p < 2; p++) {
        vec4 q = p ? c : sh;
        float o = p ? 0 : 1;
        if (lock) {
          ui.rect(x + sx * g - (sx > 0 ? L : 0) - o, y + sy * g - 1 - o, L + 2 * o, 2 + 2 * o, q);
          ui.rect(x + sx * g - 1 - o, y + sy * g - (sy > 0 ? L : 0) - o, 2 + 2 * o, L + 2 * o, q);
        } else if (i & 1)
          ui.rect(x + (sy * (g + L * .5f)) - L * .5f - o, y - 1 - o, L + 2 * o, 2 + 2 * o, q);
        else
          ui.rect(x - 1 - o, y + (sy * (g + L * .5f)) - L * .5f - o, 2 + 2 * o, L + 2 * o, q);
      }
    }
  }
  void write(Snap &s) const {
    s.mode = hero.mode;
    s.veh = hero.veh;
    s.shake = shake;
    if (hero.mode == PM_BOARD) {
      s.flags |= SNF_BOARD;
      return;
    }
    s.sk = sk;
    s.pos = hero.mode == PM_FOOT ? base() : hero.p;
    s.vel = hero.v;
    s.up = {0, 1, 0};
    s.heading = hero.yaw;
    s.flags = hero.mode == PM_FOOT && ground ? SNF_GROUND : 0;
    if (hero.mode == PM_RAGDOLL && rag.upT < 0) s.flags |= SNF_BAIL;
    s.item = hero.mode == PM_FOOT && act != A_CLIMB && act != A_VAULT && act != A_FENCE ? hero.weapon | (flashT > 0 ? 16 : 0) : 0;
    if ((s.item & 15) == WP_RPG) s.item |= (loaded || (loadT > 1.16f) ? 0 : 32) | (loadT > .40f && loadT <= 1.16f ? 64 : 0);
    s.aim = hero.mode != PM_FOOT ? vec3{0, 0, 0} : heavy() ? toolDir() : gunOut() ? aimDir * aimW : vec3{0, 0, 0};
    s.saw = sawT > .62f ? 1.f : 0.f;
    s.railCharge = hero.mode == PM_FOOT ? railCharge : 0;
    s.rev = rev;
    s.load = bite;
    s.chain = chain;
    s.boardP = hero.p;
    if (carried(s.boardP, s.boardQ)) s.flags |= SNF_BOARD;
    if(NW::active()&&hero.mode==PM_FOOT){NW::fieldPose(s);NW::Stop::pose(s);}
    if (hero.mode == PM_CAR && hero.veh >= 0) s.sk = seated(cars.v[hero.veh], look);
    if (hero.mode == PM_BIKE) {
      const Vehicle &c = cars.v[hero.veh];
      s.sk = riderSkel(bikeSnap(c), look, 0);
      s.flags |= bikeFlags(c);
    }
  }
};
static Player player;
