// ============================================================================
//  13. SKATING
//     120 Hz simulation. The skater is a point on the ground with a heading;
//     speed lives along the wheels, so ramps, carving and grinds all follow
//     from projecting gravity and velocity onto whatever is underneath.
// ============================================================================

static const float DT = 1.f / 120, GRAV = 11.2f, PUSH_MAX = 8.6f, SPIN_RATE = 7.6f, COMBO_T = 1.0f;
static const float STEP_UP = .16f, BUMP_UP = .26f, AIR_STEP = .24f,
                   SLAM = 6.0f;  // rolls over curbs, bumps up low pads, clips onto edges in the air, bails above this wall speed

struct Popup {
  std::string s;
  float t = 0, life = 1.6f;
  vec4 col;
  float size = 26;
};
struct FlipDef {
  Key k;
  const char *name;
  float roll, shove, pitch, dur;
  int pts;
};
static const FlipDef FLIPS[] = {{K_KICK, "Kickflip", 1, 0, 0, .44f, 100},       {K_HEEL, "Heelflip", -1, 0, 0, .44f, 100},
                                {K_SHOVE, "Pop Shove-It", 0, .5f, 0, .40f, 80}, {K_TRE, "360 Flip", 1, 1, 0, .56f, 300},
                                {K_HARD, "Hardflip", 1, -.5f, 0, .50f, 250},    {K_IMP, "Impossible", 0, 0, 1, .52f, 250}};
struct Gap {
  const char *name;
  vec3 a0, a1, b0, b1;
  int pts;
};  // take off inside a, land inside b
// Skate gaps use the same physical lips as the ramps and rails.
// Include one physics step beyond each edge for rolling takeoffs.
static Gap halGap(const char *name, vec3 lip, float d, float w, float back,
                  float nearX, float farX, int points) {
  float lo=lip.x+(d>0?-back:-.33f), hi=lip.x+(d>0?.33f:back);
  float from=lip.x+(d>0?nearX:-farX), to=lip.x+(d>0?farX:-nearX);
  float receive=std::min(w+.6f,lip.y>2?1.52f:2.55f);
  return {name,{lo,lip.y-.48f,lip.z-w},{hi,lip.y+.32f,lip.z+w},
          {from,-.10f,lip.z-receive},{to,.81f,lip.z+receive},points};
}
static const Gap GAPS[] = {
  halGap("Mina's Air", HX_BlueRail.p+vec3{10,.52f,0}, 1, 1, 2.8, 3.1, 10, 500),
  halGap("Curve Kicker", HX_Funbox0.p, 1, 1.65, 1.7, 2.4, 10, 400),
  halGap("Cinder Kicker", HX_Funbox1.p, 1, 1.65, 1.7, 2.4, 10, 400),
  halGap("Derrick Transfer", HX_Spot1.p+vec3{-8.65f,.81f,-11}, 1, 2.1, 2.25, 3.8, 10, 350),
  halGap("Derrick Drop", HX_Spot1.p+vec3{8.65f,.81f,-11}, -1, 2.1, 2.25, 2.9, 10, 300),
  halGap("Basin Transfer", HX_Spot2.p+vec3{-8.65f,.81f,-11}, 1, 2.1, 2.25, 3.6, 10, 350),
  halGap("Reverse Basin", HX_Spot2.p+vec3{8.65f,.81f,-11}, -1, 2.1, 2.25, 3.6, 10, 350),
  halGap("Blue Rail Drop", HX_BlueRail.p+vec3{-10,.52f,0}, -1, 1, 2.6, 1.2, 9, 200),
  halGap("Salt Spray", HX_Lip0.p, 1, 2.95, 2.2, 2.9, 13, 600),
  halGap("Drain the Bay", HX_Lip1.p, 1, 2.95, 2.2, 5.2, 13, 1500),
  halGap("Quay Flight", HX_Lip2.p, 1, 2.95, 2.2, 3.3, 13, 700),
  halGap("The Long Tide", HX_Lip3.p, 1, 2.95, 2.2, 5.8, 13, 2000),
  halGap("Sundown", HX_Lip4.p, 1, 2.95, 2.2, 3.9, 13, 900),
  halGap("The Weir Run", HX_Lip5.p, 1, 2.95, 2.2, 3.9, 13, 900),
  halGap("Glass Cutter", HX_Lip6.p, 1, 2.95, 2.2, 3.9, 13, 900),
  halGap("Arc Drop", HX_Lip7.p, 1, 2.95, 2.2, 2.9, 13, 600),
  halGap("Slate Air", HX_Lip8.p, 1, 2.95, 2.2, 2.9, 13, 600),
  halGap("Fuse Box", HX_Lip9.p, 1, 2.95, 2.2, 2.4, 13, 500),
  halGap("Above the Locks", HX_Lip10.p, 1, 2.95, 2.2, 2.4, 13, 500),
  halGap("Canopy Drop", HX_Lip11.p, 1, 2.95, 2.2, 2.4, 13, 500),
  halGap("High Wire", HX_Lip12.p, 1, 2.95, 2.2, 2.4, 13, 500),
  halGap("Crown Line", HX_Lip13.p, 1, 2.95, 2.2, 4.4, 13, 1000),
  halGap("Top Floor", HX_Lip14.p, 1, 2.95, 2.2, 2.4, 13, 500)
};
static_assert(sizeof(GAPS)/sizeof(GAPS[0])==23,"Skate gap count");

// Shared by the counter, replays, payouts and the save reader. Windows long is 32 bits.
static constexpr long long SCORE_LIMIT = 1000000000000LL;
static constexpr long CASH_LIMIT = 999999999L;
struct Combo {
  bool on = false;
  std::vector<std::string> names;
  float base = 0;
  int mult = 0;
  float timer = 0;
  int rail = -1;
  long long whole() const {
    // Consecutive perfect landings can keep compounding the same combo.
    return base > 0 ? (long long)std::min<double>(base, SCORE_LIMIT) : 0;
  }
  long long points() const {
    const long long ticks = whole(), factor = std::max(1, mult);
    return ticks > SCORE_LIMIT / factor ? SCORE_LIMIT : ticks * factor;
  }
};
struct TrickRec {
  bool valid = false, bail = false;
  long t0 = 0, t1 = 0;
  std::string title;
  long long pts = 0;
  struct Ev {
    long t;
    int type;
  };
  std::vector<Ev> ev;
};  // ev: 0 pop 1 flip 2 grind 3 land 4 bail 5 grind end

enum SkState { SK_GROUND, SK_AIR, SK_GRIND, SK_BAIL };
struct Skater {
  vec3 pos=hDoorstep, vel, up{0, 1, 0}, n{0, 1, 0};
  float yaw = 0;
  int stance = 1;
  SkState st = SK_GROUND;
  Rng r{99};
  float steer = 0, crouch = 0, pushT = -1, airT = 0, spin = 0, spinV = 0, visY = 0, landT = 9, landAmt = 0, tl = 1, bailT = 0, fade = 1, pitchV = 0, wet = 0,
        brakeT = 0, airTop = 0;
  bool charging = false, vert = false, boardRev = false, popped = false, align = false;
  vec3 takeoff;
  const FlipDef *flip = nullptr, *flipBuf = nullptr;
  float flipT = 0, flipDur = 0, flipBufT = 0, popBufT = 0;
  int flipN = 0, airTricks = 0, bare = 0;
  float grabT = 0;
  int grab = 0;
  bool grabScored = false;
  float grabW = 0;
  float catchT = 9;
  int rail = -1, lastRail = -1, gType = 0, wantMod = 0, vertQ = -1;
  float gs = 0, gv = 0, gdir = 1, bal = 0, balV = 0, gT = 0, gYaw = 0, noGrind = 0, vertU = 0, aimYaw = 0;
  vec3 snapO, press;
  bool manual = false, manDead = false, manNew = true, manW = false, manS = false;
  float mBal = 0, mBalV = 0, mT = 0, tired = 0;  // tired: balance seconds already spent in this combo
  int tow = -1, towCan = -1, towN = 0;
  uint32_t towGen = 0;
  float towT = 0, towU = 0, towV = 0, towA = 0, towD = 0, towYaw = 0, towBuf = 0, towOff = 9;
  vec3 towP;  // tow: the car held on to by its rear bumper, towCan: the one within reach. U, V: how far to the side and how fast, A: arm stretched out, D:
              // metres pulled, N: milestones passed, P: the hand
  int over = -1, hops = 0;  // the kind of vehicle this jump has passed above; how often it has bounced off bodywork
  struct Safe {
    vec3 p;
    float yaw;
  };
  std::vector<Safe> trail;
  float safeT = 0, resetT = 9;  // recent spots on open ground, newest last
  Combo cb;
  long long score = 0, best = 0, shown = 0;
  uint64_t sessionPoints = 0;  // A full lifetime score must not block a new challenge.
  std::vector<Popup> pops;
  std::string banner;
  float bannerT = 9;
  int bannerKind = 0;
  std::vector<std::string> recent, spots;
  TrickRec rec, last;
  long tick = 0;
  float lastBankT = 99, idle = 0;
  float shake = 0;
  Pose pose = restPose();
  quat qv, bq;
  vec3 bpos;
  Skel sk;
  vec3 body{0, 1, 0}, look{1, 0, 0};
  vec3 rp[J_N], rq[J_N];
  struct {
    vec3 p, v, w;
    quat q;
  } loose;

  // ---- scoring ----
  void popup(const std::string &s, vec4 c, float size = 26, float life = 1.5f) {
    pops.push_back({s, 0, life, c, size});
    if (pops.size() > 5) pops.erase(pops.begin());
  }
  void event(int type) {
    if (rec.valid) rec.ev.push_back({tick, type});
  }
  void beginRec() {
    if (!cb.on && !(rec.valid && st == SK_AIR)) {
      rec = TrickRec();
      rec.valid = true;
      rec.t0 = tick;
    }
  }
  std::string comboTitle() const {
    std::string t;
    for (size_t i = 0; i < cb.names.size() && i < 6; i++) t += (i ? " + " : "") + cb.names[i];
    if (cb.names.size() > 6) t += " ...";
    return t;
  }
  // The same trick again within the last few is worth less each time, and its third showing in a combo adds no multiplier.
  void trick(const std::string &name, float pts, bool fresh = true) {
    if (!cb.on) {
      cb = Combo();
      cb.on = true;
      tired = 0;
      bare = 0;
    }
    float k = std::max(.4f, powf(.82f, (float)std::count(recent.begin(), recent.end(), name)));
    recent.push_back(name);
    if (recent.size() > 14) recent.erase(recent.begin());
    int p = std::max(5, (int)lroundf(pts * k / 5) * 5);
    cb.base += p;
    if (fresh && std::count(cb.names.begin(), cb.names.end(), name) < 2) cb.mult++;
    cb.names.push_back(name);
    cb.timer = COMBO_T;
    popup(name + "  +" + std::to_string(p), {1, .95f, .82f, 1}, 26);
  }
  void bank() {
    if (!cb.on) return;
    const long long v = cb.points();
    sessionPoints += v;
    score = std::min(score + v, SCORE_LIMIT);
    best = std::max(best, v);
    int m = cb.mult;
    lastBankT = 0;
    last.title = rec.title = comboTitle();
    last.pts = rec.pts = v;
    if (v >= 100) {
      const char *w = v >= 20000 ? "LEGENDARY!  " : v >= 8000 ? "UNREAL!  " : v >= 2500 ? "SICK!  " : v >= 900 ? "SOLID!  " : v >= 300 ? "NICE!  " : "";
      banner = m > 1 ? fmt("%s%s x %d = %s", w, commas(cb.whole()).c_str(), m, commas(v).c_str()) : fmt("%s+%s", w, commas(v).c_str());
      bannerT = 0;
      bannerKind = v >= 2500 ? 2 : 1;
    }
    if (v >= 300) snd.play(SX_BANK, .5f, 0, v >= 2500 ? 1.19f : 1);
    if (v >= 1500)
      life.cheer(pos, sat(v / 6000.f + .3f));
    else if (v >= 100)
      life.admire(pos);
    cb = Combo();
    manNew = true;
  }
  void saveRec(bool bail, const char *why = "Ollie") {
    if (!rec.valid) return;
    rec.t1 = tick;
    rec.bail = bail;
    rec.title = comboTitle();
    if (rec.title.empty()) rec.title = why;
    rec.pts = cb.points();
    last = rec;
  }

  // ---- helpers ----
  float boardYaw() const { return yaw + (stance < 0 ? PI : 0); }
  vec3 fwd() const { return norm(projPlane(yawDir(yaw), n)); }
  static float yawOn(vec3 t, vec3 nn) {
    vec3 h = nn.y > .15f ? t - nn * (t.y / nn.y) : t;
    return atan2f(h.z, h.x);
  }  // the heading whose projection on the plane nn runs along t
  void fakie() {
    yaw = wrapPi(yaw + PI);
    stance = -stance;
  }
  void setY(float y) {
    visY += pos.y - y;
    pos.y = y;
  }  // move the physics point, let the picture catch up
  static int quarterAt(vec3 p) {
    int r = -1;
    W.near(p.x, p.z, .1f, [&](int i, const Solid &o) {
      float u, v;
      if (o.t == SOL_QUARTER && o.local(p.x, p.z, u, v)) {
        r = i;
        return true;
      }
      return false;
    });
    return r;
  }
  // Push p out of walls. Overlap that this tick's motion did not cause (a riser just dropped off) eases out instead of jumping.
  bool walls(vec3 &p, float rad, float step, float h, vec3 &wn, int ignore) const {
    vec3 q = p;
    if (!W.collide(q, rad, step, h, wn, ignore) && !debris.wall(q, rad, step, h, wn)) return false;
    vec3 d = q - p;
    float l = len(d), mx = .015f + 1.2f * DT * std::max(0.f, -dot(vel, wn));
    if (l > mx) d *= mx / l;
    p += d;
    return true;
  }
  static int deckOf(int q) {
    return q >= 0 && W.sol[q].t == SOL_QUARTER ? q + 1 : -1;
  }  // a quarter pipe's platform is the next solid; it must not act as a wall while riding up
  void toAir(bool pop) {
    st = SK_AIR;
    tow = over = -1;
    hops = 0;
    airT = 0;
    spin = 0;
    spinV = 0;
    popped = pop;
    airTricks = 0;
    grabT = 0;
    grab = 0;
    grabScored = false;
    takeoff = pos;
    airTop = pos.y;
    vert = false;
    align = false;
    manual = false;
    manNew = true;
    pushT = -1;
    catchT = 9;
    flipBuf = nullptr;
    popBufT = 0;
    charging = false;
    crouch = 0;
    tl = 1;
  }
  void pop(float c) {
    beginRec();
    bool slope = n.y > .75f;
    float vy = lerpM(3.55f, 5.35f, sat(c));
    vec3 nn = n;
    int si = W.ground(pos.x, pos.z, pos.y + .1f).id;
    if (si >= 0 && W.sol[si].t == SOL_QUARTER &&
        dot(vel, vec3{W.sol[si].cs, 0, W.sol[si].sn}) >
            .8f) {  // popping anywhere on the way up a transition keeps its speed, turned upwards, and adds height at the lip
      const Solid &q = W.sol[si];
      vec3 o{q.cs, 0, q.sn};
      float k = dot(vel, o), rise = 2 * GRAV * std::max(0.f, q.yb - pos.y), e = k * k + vel.y * vel.y - rise, b = vy * .45f;
      vel -= o * k;
      vel.y = e > 0 ? sqrtf((sqrtf(e) + b) * (sqrtf(e) + b) + rise) : sqrtf(std::max(0.f, e + rise)) + b * .5f;
    } else {
      vel += slope ? norm(n * .35f + vec3{0, .65f, 0}) * vy : vec3{0, vy * .5f, 0};
      if (slope) vel.y = std::max(vel.y, 1.5f);
    }
    toAir(true);
    launchVert(nn, si);
    event(0);
    pitchV = 1;
    snd.play(SX_POP, .55f + .35f * c, 0, r.r(.94f, 1.06f));
  }
  // Leaving a quarter pipe upwards: stay over the transition and come back down on it.
  bool launchVert(vec3 nn, int si) {
    if (si < 0 || W.sol[si].t != SOL_QUARTER) return false;
    const Solid &q = W.sol[si];
    float u, v;
    q.local(pos.x, pos.z, u, v, .3f);
    vec3 o{q.cs, 0, q.sn};
    if (vel.y < .8f || dot(vel, o) < -1.5f) return false;
    vec3 al = projPlane(vel, o);
    float ap = pos.y + vel.y * vel.y / (2 * GRAV);
    if (popped && len(flat(al)) > 3.2f && ap > q.yb - .45f && ap < q.yb + .15f)
      vel.y = sqrtf(2 * GRAV * std::max(.05f, q.yb + .16f - pos.y));  // a carve that nearly makes the coping gets there
    vert = true;
    vertQ = si;
    up = nn;
    vertU = pos.y + vel.y * vel.y / (2 * GRAV) > q.yb + .12f ? q.hx - .34f : std::max(-q.hx, u - .25f);
    return true;
  }
  void vertPath(bool toDeck) {  // steer the drift so the way down meets the ramp just under the lip (or the deck, holding S)
    const Solid &q = W.sol[vertQ];
    float u, v;
    q.local(pos.x, pos.z, u, v);
    if (fabsf(v) > q.hz) {
      vert = false;
      return;
    }
    float t1 = vertU;
    if (toDeck && vertU > 0 && airTop > q.yb + .1f) t1 = q.hx + .5f;
    vec3 o{q.cs, 0, q.sn};
    float dy = pos.y - q.top(t1), k = vel.y * vel.y + 2 * GRAV * dy, t = k > 0 ? (vel.y + sqrtf(k)) / GRAV : 0, now = dot(vel, o);
    vel += o * (damp(now, clampf((t1 - u) / std::max(t, .10f), -2.2f, 2.2f), 14, DT) - now);
  }
  void startFlip(const FlipDef &f) {
    flip = &f;
    flipT = 0;
    flipDur = f.dur;
    flipN = 1;
    event(1);
    snd.play(SX_WHOOSH, .5f);
  }
  void flipKey(const FlipDef &f) {  // airborne key press: start, extend to a double or triple, or keep it for the next pop
    if (!flip) {
      if (tl < f.dur * .40f) {
        flipBuf = &f;
        flipBufT = .3f;
      } else
        startFlip(f);
      return;
    }
    float ext = f.dur * .62f;
    if (flip == &f && flipN < 3 && flipT < flipDur * .75f && flipDur + ext - flipT < tl * 1.3f) {
      flipN++;
      flipDur += ext;
      event(1);
      snd.play(SX_WHOOSH, .5f, 0, 1.15f);
    }
  }
  void endFlip() {
    if (!flip) return;
    if (fmodf(fabsf(flip->shove) * flipN * 2, 2) > .5f) boardRev = !boardRev;
    const char *mul[] = {"", "", "Double ", "Triple "};
    trick(std::string(mul[flipN]) + flip->name, flip->pts * (flipN == 1 ? 1.f : flipN == 2 ? 2.4f : 4.2f));
    airTricks++;
    flip = nullptr;
    catchT = 0;
    snd.play(SX_CATCH, .5f);
  }

  // ---- bail ----
  void bail(const char *why) {
    if (st == SK_BAIL) return;
    bool fresh = !cb.on && st != SK_AIR;
    beginRec();
    if (fresh) rec.t0 = std::max(0L, tick - 50);
    event(4);
    saveRec(true, why);
    st = SK_BAIL;
    tow = -1;
    bailT = 0;
    vec3 v = vel;
    if (len(v) > 10) v = norm(v) * 10;
    vec3 h = flat(v) + yawDir(yaw) * .01f, ax = norm(cross(vec3{0, 1, 0}, h));
    float tum = 1.0f + .32f * std::min(len(h), 7.f);
    for (int i = 0; i < J_N; i++) {
      rp[i] = sk.j[i];
      vec3 rel = sk.j[i] - sk.j[J_PELVIS], q = v * .85f + cross(ax, rel) * tum + vec3{0, .7f, 0} + r.dir() * .3f;
      rq[i] = rp[i] - q * DT;
    }
    loose.p = bpos;
    loose.q = bq;
    loose.v = v * .7f + vec3{r.r(-1.2f, 1.2f), 1.8f, r.r(-1.2f, 1.2f)};
    loose.w = r.dir() * 7;
    if (cb.on && cb.base >= 50) popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
    cb = Combo();
    banner = why;
    bannerT = 0;
    bannerKind = 3;
    flip = nullptr;
    grab = 0;
    manual = false;
    charging = false;
    rail = -1;
    snd.play(SX_BAIL, .9f);
    shake = .5f;
    vel = {0, 0, 0};
  }
  // Somebody in the way, `to` from here: a shoulder at an angle costs speed, only a head-on hit at speed puts him on the ground.
  void bump(vec3 to) {
    const float v = len(vel);
    const vec3 f = norm(flat(vel) + yawDir(yaw) * .01f), rt{-f.z, 0, f.x};
    const float side = dot(norm(to + f * .001f), rt), ah = dot(norm(to + f * .001f), f);
    if (st != SK_AIR && (fabsf(side) > .45f || v < 4.2f || ah < .3f)) {
      if (st == SK_GRIND) {
        gv *= .8f;
        bal += .25f * sgn(side);
        return;
      }
      vel *= .72f;
      yaw -= sgn(side) * .22f;
      if (tow < 0) vel = fwd() * len(vel);
      if (v > 2) popup("Excuse me!", {1, .9f, .6f, 1}, 20, 1);
      snd.play(SX_CURB, .4f, 0, .7f);
      shake = std::max(shake, .1f);
      return;
    }
    if (v > 3.2f)
      bail("Watch the people!");
    else
      vel *= .4f;
  }
  bool inWater(vec3 p) const { return (p.y < W.fountainY && len(flat(p - W.fountain)) < W.fountainR - .5f) || p.y < waterY(p.x, p.z); }
  void ragdoll() {
    static const int C[][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                               {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                               {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
    static const float RAD[J_N] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
    static float L[33];
    if (bailT < DT * 1.5f)
      for (int i = 0; i < 33; i++) L[i] = len(sk.j[C[i][0]] - sk.j[C[i][1]]);
    float g2 = GRAV * DT * DT, keep = bailT > 1.0f ? .982f : .9990f, vmax = 12 * DT;
    for (int i = 0; i < J_N; i++) {
      vec3 v = (rp[i] - rq[i]) * keep;
      float l = len(v);
      if (l > vmax) v *= vmax / l;
      bool wtr = inWater(rp[i]);
      if (wtr) v *= .95f;
      rq[i] = rp[i];
      rp[i] += v + vec3{0, wtr ? g2 * .5f : -g2, 0};
    }
    auto minD = [&](int a, int b, float m) {
      vec3 d = rp[b] - rp[a];
      float l = len(d);
      if (l < m && l > 1e-5f) {
        d *= .5f * (l - m) / l;
        rp[a] += d;
        rp[b] -= d;
      }
    };
    auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
      float e = lim - dot(rp[k] - (rp[a] + rp[c]) * .5f, f);
      if (e > 0) {
        rp[k] += f * (e * .4f);
        rp[a] -= f * (e * .2f);
        rp[c] -= f * (e * .2f);
      }
    };  // knees bend forward, elbows back
    for (int it = 0; it < 10; it++) {
      for (int i = 0; i < 33; i++) {
        vec3 &a = rp[C[i][0]], &b = rp[C[i][1]];
        vec3 d = b - a;
        float l = len(d);
        if (l < 1e-5f) continue;
        d *= .5f * (l - L[i]) / l;
        a += d;
        b -= d;
      }
      vec3 f = norm(cross(rp[J_CHEST] - rp[J_PELVIS], rp[J_HIPR] - rp[J_HIPL]));
      hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
      hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
      vec3 fc = norm(cross(rp[J_NECK] - rp[J_CHEST], rp[J_SHR] - rp[J_SHL]));
      hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
      hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
      minD(J_HIPL, J_ANL, .36f);
      minD(J_HIPR, J_ANR, .36f);
      minD(J_CHEST, J_KNL, .32f);
      minD(J_CHEST, J_KNR, .32f);
      minD(J_CHEST, J_ANL, .50f);
      minD(J_CHEST, J_ANR, .50f);
      minD(J_ANL, J_ANR, .16f);
      minD(J_KNL, J_KNR, .16f);
      minD(J_SHL, J_HAL, .22f);
      minD(J_SHR, J_HAR, .22f);
      minD(J_HEAD, J_HAL, .17f);
      minD(J_HEAD, J_HAR, .17f);
      minD(J_CHEST, J_HAL, .19f);
      minD(J_CHEST, J_HAR, .19f);
      minD(J_PELVIS, J_HAL, .2f);
      minD(J_PELVIS, J_HAR, .2f);
      minD(J_HEAD, J_KNL, .24f);
      minD(J_HEAD, J_KNR, .24f);
    }
    const Vehicle *body_[4];
    int nb = 0;
    for (auto &c : cars.v)
      if (nb < 4 && carNear(c, pos, 1.4f)) body_[nb++] = &c;
    for (int i = 0; i < J_N; i++) {  // contacts change the velocity only by the impact, never by the push out
      vec3 &p = rp[i], v = p - rq[i], pn;
      float rd = RAD[i];
      Ground g = W.ground(p.x, p.z, p.y + .35f);
      int ramp = g.n.y < .999f ? g.id : -1;
      if (ramp < 0 && g.y > p.y - rd + .13f) g = W.ground(p.x, p.z, p.y - rd + .13f);
      auto touch = [&](vec3 nn, float mu) {
        float vn = dot(v, nn);
        if (vn >= 0) return;
        vec3 vt = v - nn * vn;
        float l = len(vt), cut = mu * (g2 - vn);
        v = vt * (l > cut ? 1 - cut / l : 0) - nn * (vn * .18f);
      };
      if (g.y + rd > p.y) {
        p.y = g.y + rd;
        touch(g.n, .62f);
      }
      vec3 b = p;
      b.y -= rd;
      if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
        p.x = b.x;
        p.z = b.z;
        touch(pn, .3f);
      }
      for (int k = 0; k < nb; k++)
        if (float dp = carBall(*body_[k], p, rd, pn); dp > 0) {
          vec3 cv = carVel(*body_[k], p) * DT;
          p += pn * std::min(dp, .06f);
          v -= cv;
          touch(pn, .35f);
          v += cv;
        }
      rq[i] = p - v;
      sk.j[i] = p;
    }
    pos = rp[J_PELVIS];
    tumbleBoard();
  }
  // The dropped board is a small rigid body: wheels, nose, tail and deck corners are its contact points.
  void tumbleBoard() {
    static const vec3 K[] = {{.215f, 0, .09f},  {.215f, 0, -.09f},   {-.215f, 0, .09f},    {-.215f, 0, -.09f},   {.40f, .135f, 0},
                             {-.40f, .135f, 0}, {.24f, .115f, .10f}, {.24f, .115f, -.10f}, {-.24f, .115f, .10f}, {-.24f, .115f, -.10f}};
    const vec3 com{0, .085f, 0};
    vec3 &p = loose.p, &v = loose.v, &w = loose.w;
    quat &q = loose.q;
    v.y -= GRAV * DT;
    p += v * DT;
    float wl = len(w);
    if (wl > 14) {
      w *= 14 / wl;
      wl = 14;
    }
    if (wl > 1e-3f) {
      vec3 c = p + qrot(q, com);
      q = qnorm(qmul(qaxis(w / wl, wl * DT), q));
      p = c - qrot(q, com);
    }
    v *= .9993f;
    w *= .997f;
    int hits = 0;
    float lift = 0;
    auto invI = [&](vec3 t) {
      vec3 l = qrot(qconj(q), t);
      return qrot(q, l * vec3{70, 15, 16});
    };
    for (int i = 0; i < 10; i++) {
      vec3 a = qrot(q, K[i] - com), x = p + qrot(q, K[i]);
      Ground g = W.ground(x.x, x.z, x.y + .15f);
      float pen = g.y - x.y;
      if (pen <= 0) continue;
      hits++;
      lift = std::max(lift, pen);
      vec3 rel = v + cross(w, a);
      float vn = dot(rel, g.n);
      if (vn >= 0) continue;
      float j = -vn * (vn < -.8f ? 1.32f : 1) / (1 + dot(cross(invI(cross(a, g.n)), a), g.n));
      if (vn < -1.6f) snd.play(SX_CURB, .3f, 0, r.r(1.2f, 1.6f));
      v += g.n * j;
      w += invI(cross(a, g.n * j));
      rel = v + cross(w, a);
      vec3 vt = projPlane(rel, g.n), roll = qrot(q, {1, 0, 0});
      if (i < 4 && qrot(q, {0, 1, 0}).y > .7f) vt = vt - roll * (dot(vt, roll) * .985f);
      float l = len(vt);
      if (l < 1e-4f) continue;
      vec3 t = vt / l;
      float jt = std::min(.55f * j, l / (1 + dot(cross(invI(cross(a, t)), a), t)));
      v -= t * jt;
      w -= invI(cross(a, t * jt));
    }
    p.y += lift * .6f;
    vec3 bu = qrot(q, {0, 1, 0}), bx = qrot(q, {1, 0, 0});
    if (hits && fabsf(bu.y) < .6f && fabsf(bx.y) < .5f)
      w += bx * (dot(cross(bu, vec3{0, bu.y > .15f ? 1.f : -1.f, 0}), bx) * 48 * DT);  // balanced on its edge it topples
    if (bailT > .2f)
      for (int j : {J_PELVIS, J_CHEST, J_HEAD, J_KNL, J_KNR, J_ANL, J_ANR}) {
        vec3 c = p + bx * clampf(dot(rp[j] - p, bx), -.35f, .35f), d = flat(c - rp[j]);
        float l = len(d);
        if (l < .19f && l > 1e-3f && fabsf(c.y - rp[j].y) < .25f) {
          p += d * (std::min(.19f - l, .012f) / l);
          v += d * (4 * DT / l);
        }
      }  // and it slides out from under him
    if (hits && bu.y < -.5f) {
      v *= .965f;
      w *= .965f;
    }  // grip tape drags
    if (hits >= 2 && len(v) < .5f && len(w) < 1.6f) {
      v *= .93f;
      w *= .90f;
    }
    vec3 b = p, pn;
    if (inWater(p)) {
      v *= .96f;
      w *= .95f;
      v.y += GRAV * DT * 1.25f;
    }
    if (W.collide(b, .16f, .12f, .2f, pn)) {
      p.x = b.x;
      p.z = b.z;
      float vn = dot(v, pn);
      if (vn < 0) v -= pn * (vn * 1.35f);
    }
    bpos = p;
    bq = q;
  }
  void respawn(vec3 p, float y) {
    pos = p;
    pos.y = W.ground(p.x, p.z, p.y + .5f).y;
    vel = {0, 0, 0};
    yaw = y;
    st = SK_GROUND;
    up = n = body = {0, 1, 0};
    stance = 1;
    flip = flipBuf = nullptr;
    popBufT = 0;
    crouch = 0;
    charging = false;
    steer = 0;
    vert = false;
    manual = manDead = false;
    manNew = true;
    rail = lastRail = -1;
    pose = restPose();
    boardRev = false;
    visY = 0;
    landT = 9;
    pushT = -1;
    qv = qbasis(yawDir(boardYaw()), up);
    fade = 0;
    cb = Combo();
    rec = TrickRec();
    airT = 0;
    spin = spinV = 0;
    grab = 0;
    grabW = 0;
    look = yawDir(yaw);
    trail.assign(1, {pos, yaw});
    safeT = 0;
    tow = towCan = -1;
    towA = 0;
    animate();
  }
  // The sidewalk nearest to p: where R puts someone who is stuck. False if there is no street within 90 m.
  static bool sidewalk(vec3 &p, float &y) {
    float s0;
    int l = gMap.nearest(p, &s0, {0, 0, 0}, false, 90);
    if (l < 0) return false;
    for (float ds : {0.f, 6.f, -6.f, 14.f, -14.f, 26.f, -26.f}) {
      vec3 d, c = gMap.at(l, s0 + ds, &d), r{-d.z, 0, d.x};
      for (float side : {1.f, -1.f})
        for (float o = 2; o < 22; o += .5f) {
          vec3 q = c + r * (side * o), a, n;
          q.y = W.ground(q.x, q.z, c.y + 1.2f).y;
          float up = q.y - c.y;
          if (up > .5f || up < -.5f) break;
          if (up < .08f) continue;
          q += r * (side * 1.6f);
          q.y = W.ground(q.x, q.z, c.y + .8f).y;
          a = q;
          if (q.y - c.y < .08f || W.collide(a, .35f, .1f, 1.7f, n)) break;
          p = q;
          y = atan2f(d.z, d.x);
          return true;
        }
    }
    return false;
  }
  void respawnNear() {  // go back about a second along the way here, facing open ground
    Safe s{pos, yaw};
    for (int i = (int)trail.size() - 1; i >= 0; i--) {
      s = trail[i];
      if ((int)trail.size() - i >= 4 && len(flat(s.p - pos)) > 2.6f) break;
    }
    if (waterY(s.p.x, s.p.z) > s.p.y) sidewalk(s.p, s.yaw);
    float bd = -1, by = s.yaw;
    for (float a : {0.f, .5f, -.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, -2.4f, PI}) {
      float d = W.ray(s.p + vec3{0, .3f, 0}, yawDir(s.yaw + a), 9, true);
      if (d > bd + 1) {
        bd = d;
        by = s.yaw + a;
      }
      if (d > 7) break;
    }
    respawn(s.p, wrapPi(by));
  }

  // ---- grinding ----
  // An edge can take the board from further away on the outside than from its own top surface.
  static float reach(const Rail &q, vec3 off, vec3 d, float out) { return q.side && dot(off, cross(d, vec3{0, 1, 0})) * q.side > 0 ? q.in : out; }
  bool edgeOk(int i, float y) const {
    return !(i == lastRail && noGrind > 0) && (popped || align || vert || y < takeoff.y - .12f);
  }  // rolling off a ledge must not catch that ledge
  // If this jump is clearly aimed at an edge, bend the flight gently so the board comes down on it with some of it left to grind. Returns the time to contact.
  float seekRail() {
    float sp = len(flat(vel));
    if (sp < 1.6f) return 9;
    vec3 f = flat(vel) / sp, acc;
    float bc = 1.7f, bt = 9;
    for (int i : W.railList(pos, 9)) {
      const Rail &q = W.rails[i];
      for (size_t k = 1; k < q.p.size(); k++) {
        vec3 a = q.p[k - 1], e = q.p[k] - a;
        float L = q.d[k] - q.d[k - 1];
        if (L < .01f) continue;
        vec3 d = e / L, m = pos - a;
        if (dot(m, m) > (L + 9) * (L + 9) || fabsf(dot(f, d)) < .80f * len(flat(d)) || !edgeOk((int)i, a.y)) continue;
        float vd = dot(vel, d), lo = std::min(.2f, L * .5f), hi = std::max(L - .35f, L * .5f);
        for (float t = .07f; t < 1; t += .07f) {
          if (vel.y - GRAV * t - vd * d.y > .3f) continue;
          vec3 P = pos + vel * t + vec3{0, -.5f * GRAV * t * t, 0};
          float u = clampf(dot(P - a, d), lo, hi), left = vd > 0 ? q.total - q.d[k - 1] - u : q.d[k - 1] + u;
          vec3 c = a + d * u, er = c - P;
          if (er.y > .8f || er.y < -1.3f || len(flat(er)) > reach(q, P - c, d, .8f)) continue;
          float w = 2 / (t * t), ah = w * len(flat(er)), ay = w * er.y;
          if (ah > 9 || ay > 4.5f || ay < -13) continue;
          float cost = ah / 9 + fabsf(ay) / 13 + t * .3f + (q.closed ? 0 : .7f * (1 - std::min(1.f, left / std::min(3.f, q.total * .75f))));
          if (cost < bc) {
            bc = cost;
            bt = t;
            acc = er * w;
          }
        }
      }
    }
    if (bt < 9) vel += acc * DT;
    return bt;
  }
  bool tryGrind() {
    float bc = 1e9f, bs = 0;
    int bi = -1;
    vec3 bd;
    for (int i : W.railList(pos, 9)) {
      const Rail &q = W.rails[i];
      for (size_t k = 1; k < q.p.size(); k++) {
        vec3 a = q.p[k - 1], e = q.p[k] - a;
        float L = q.d[k] - q.d[k - 1];
        if (L < .01f) continue;
        vec3 d = e / L;
        float t = dot(pos - a, d);
        if (t < -.25f || t > L + .1f || !edgeOk((int)i, a.y)) continue;
        t = clampf(t, 0, L);
        vec3 c = a + d * t;
        float dy = pos.y - c.y, dx = len(flat(pos - c)), al = fabsf(dot(vel, d));
        if (dy < -AIR_STEP || dy > .10f || dx > reach(q, pos - c, d, q.surf == SF_METAL ? .50f : .42f)) continue;
        if (vel.y - dot(vel, d) * d.y > .5f || al < (vert ? 3.2f : 1.3f) || al < (vert ? .62f * len(vel) : .57f * len(flat(vel)))) continue;
        float cost = dx + fabsf(dy) * .5f;
        if (cost < bc) {
          bc = cost;
          bi = (int)i;
          bs = q.d[k - 1] + t;
          bd = d;
        }
      }
    }
    if (bi < 0) return false;
    if (flip) {
      if (flipT < flipDur * .72f) return false;
      endFlip();
    }
    scoreSpin();
    gdir = dot(vel, bd) >= 0 ? 1.f : -1.f;
    float ry = atan2f(bd.z * gdir, bd.x * gdir), a = wrapPi(yaw - ry);
    if (fabsf(a) > PI / 2) {
      fakie();
      a = wrapPi(yaw - ry);
    }
    startGrind(bi, bs, a);
    return true;
  }
  void startGrind(int bi, float bs, float a) {
    const Rail &q = W.rails[bi];
    vec3 d, c = q.at(bs, &d);
    beginRec();
    rail = bi;
    gs = bs;
    gv = std::max(2.6f, fabsf(dot(vel, d)));
    gT = tired * .6f;
    bare = 0;
    bal = r.r(-.06f, .06f);
    balV = 0;
    st = SK_GRIND;
    vert = false;
    grab = 0;
    flipBuf = nullptr;
    snapO = pos - c;
    charging = false;
    crouch = 0;
    bool slide = fabsf(a) > .72f;
    static const char *nm[] = {"50-50 Grind", "5-0 Grind", "Nosegrind", "Boardslide", "Lipslide", "Noseslide"};
    static const float pt[] = {100, 150, 150, 160, 220, 180};
    gType = slide ? (wantMod < 0 ? 4 : wantMod > 0 ? 5 : 3) : (wantMod < 0 ? 1 : wantMod > 0 ? 2 : 0);
    gYaw = slide ? sgn(a) * PI / 2 : 0;
    visY += seat(gType);
    const bool again = cb.on && cb.rail == bi;
    trick(nm[gType], pt[gType] * (again ? .5f : 1), !again || !cb.mult);
    cb.rail = bi;
    airTricks++;
    event(2);
    bool mt = q.surf == SF_METAL;
    snd.play(mt ? SX_CLANK : SX_SCRAPE, .7f, 0, r.r(.9f, 1.1f));
    landT = 0;
    landAmt = .4f;
    if (q.name && std::find(spots.begin(), spots.end(), q.name) == spots.end()) {
      spots.push_back(q.name);
      cb.base += 250;
      popup(std::string("New spot: ") + q.name + "  +250", {.45f, 1, .75f, 1}, 22, 2.2f);
    }
  }
  bool nextRail(vec3 end, vec3 d) {  // two barriers set end to end are ground as one
    for (int i : W.railList(pos, 9)) {
      const Rail &q = W.rails[i];
      if ((int)i == rail || q.closed) continue;
      for (int e = 0; e < 2; e++) {
        vec3 qd, p = q.at(e ? q.total : 0, &qd);
        if (e) qd = -qd;
        if (dot(qd, d) > .93f && len(p - end) < .5f && fabsf(p.y - end.y) < .12f) {
          snapO += end - p;
          rail = cb.rail = (int)i;
          gdir = e ? -1.f : 1.f;
          gs = e ? q.total : 0;
          snd.play(q.surf == SF_METAL ? SX_CLANK : SX_SCRAPE, .4f);
          return true;
        }
      }
    }
    return false;
  }
  void leaveRail(float hop, float side) {
    visY -= seat(gType);
    vec3 d, p = W.rails[rail].at(gs, &d);
    d = d * gdir;
    vel = d * gv + norm(cross(d, vec3{0, 1, 0})) * side;
    vel.y = std::max(vel.y, vel.y * .3f) + hop;
    pos = p + snapO + vec3{0, .02f, 0} + flat(d) * .03f;
    lastRail = rail;
    noGrind = hop > 2 ? .22f : .45f;
    rail = -1;
    n = up = {0, 1, 0};
    event(5);
    float c = crouch;
    toAir(hop > 2);
    crouch = c * .5f;
    align = true;
  }
  static float seat(int type) {
    return type == 0 ? .045f : type <= 2 ? -.010f : .083f;
  }  // how far animate() sinks the board onto the edge; absorbed so entry and exit do not jump
  void popOut(float hop) {
    leaveRail(hop, steer * 1.9f);
    event(0);
    pitchV = 1;
    snd.play(SX_POP, .7f);
  }
  int scoreSpin() {
    float deg = fabsf(spin) * 180 / PI;
    int k = (int)((deg + 60) / 180) * 180;
    if (k >= 180) {
      static const float pt[] = {0, 100, 350, 800, 1400, 2200, 3200};
      bool fs = (spin < 0) == (stance > 0);
      trick(fmt("%s %d", fs ? "Frontside" : "Backside", k), pt[std::min(6, k / 180)]);
      airTricks++;
    }
    spin = 0;
    return k;
  }
  void land(const Ground &g) {
    vec3 nn = g.n;
    float vn = dot(vel, nn);
    vec3 tv = vel - nn * vn;
    float imp = -vn, before = cb.base;
    const char *why = nullptr;
    if (flip) {
      if (flipT < flipDur * .78f)
        why = "Didn't catch it!";
      else
        endFlip();
    }
    float ts = len(tv), off = 0;
    bool fak = false;
    if (ts > 1.3f) {
      float c = clampf(dot(norm(projPlane(yawDir(yaw), nn)), tv) / ts, -1, 1);
      fak = c < 0;
      off = acosf(fabsf(c));
    }
    if (!why && off > 1.10f) why = "Sideways landing!";
    if (!why && imp > 11.8f) why = "Too much air!";
    setY(g.y);
    if (why) {
      bail(why);
      return;
    }
    grab = 0;
    int sp = scoreSpin();
    if (fak) fakie();
    if (ts > 1.3f) yaw += wrapPi(yawOn(tv, nn) - yaw);
    bool sketchy = off > .60f, named = false;
    auto in = [](vec3 p, vec3 a, vec3 b) { return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y && p.z >= a.z && p.z <= b.z; };
    for (auto &q : GAPS)
      if (in(takeoff, q.a0, q.a1) && in(pos, q.b0, q.b1)) {
        trick(q.name, (float)q.pts);
        airTricks++;
        named = true;
      }
    if (const float drop = takeoff.y - pos.y, far_ = len(flat(pos - takeoff)); !named && !vert && !hops && g.n.y > .9f) {
      if (drop > 1.8f) trick(drop > 3.4f ? "Leap of Faith" : "Big Drop", drop > 3.4f ? 600.f : 250.f), airTricks++;
      if (popped && far_ > 9) trick(far_ > 13 ? "Airmail" : "Long Haul", far_ > 13 ? 500.f : 200.f), airTricks++;
    }  // no name, still worth something
    if (over >= 0 && !hops) {
      trick(std::string("Over a ") + VEH[over].name, over == VK_BUS || over == VK_TRUCK ? 1000.f : over == VK_LIMO || over == VK_VAN ? 500.f : 300.f);
      airTricks++;
    }
    over = -1;
    if (airTricks == 0) {
      float over = vert ? airTop - W.sol[vertQ].yb : 0;
      if (over > .9f)
        trick("Big Air", 120);
      else if (over > .25f)
        trick("Lip Air", 50);
      else if (popped && airT > .3f)
        trick(airT > 1.25f ? "Big Ollie" : "Ollie", airT > 1.25f ? 120.f : 25.f);
    }
    if (cb.on) {
      cb.timer = std::max(.35f, COMBO_T - .18f * bare++);
      if (sketchy) /* hopping from trick to trick gets tighter; a grind or manual resets it */ {
        cb.base *= .8f;
        popup("Sketchy", {1, .7f, .3f, 1}, 20, 1);
      } else if (off < .16f && (sp >= 360 || cb.base - before >= 400)) {
        cb.base += 50;
        popup("Clean landing  +50", {.55f, 1, .7f, 1}, 20, 1);
      }
    }
    n = up = nn;
    st = SK_GROUND;
    vel = norm(projPlane(yawDir(yaw), nn)) * (ts * (sketchy ? .72f : .985f));
    landT = 0;
    landAmt = sat(imp / 7);
    snd.play(SX_LAND, .35f + .5f * landAmt, 0, r.r(.95f, 1.05f));
    shake = std::max(shake, landAmt * .12f);
    event(3);
    if (cb.on) saveRec(false);
    vert = false;
    lastRail = -1;
    noGrind = 0;
    fx.burst(pos + vec3{0, .03f, 0}, vel * .15f, (int)(8 * landAmt) + 2, .7f, {.7f, .66f, .6f}, .12f, .06f, 1, -.1f, .7f);
    if (g.surf == SF_WOOD) snd.play(SX_CURB, .4f, 0, .7f);
  }

  // ---- skitching: a hand on somebody's bumper ----
  // The car whose rear is within reach and not much faster or slower than the board.
  int bumper() const {
    int b = -1;
    float bd = 9;
    for (auto &c : cars.v) {
      if (!c.on || c.wrecked || c.driver == DR_NONE || c.driver == DR_PLAYER || c.s().cls != VC_CAR || fabsf(c.p.x - pos.x) > 9 || fabsf(c.p.z - pos.z) > 9 ||
          c.up().y < .85f || c.speed() < -.5f)
        continue;
      vec3 l = c.local(pos), h = c.s().half;
      float gap = -h.x - l.x, off = std::max(0.f, fabsf(l.z) - h.z);
      if (gap < -.4f || gap > 2.6f || off > .8f || fabsf(l.y) > .7f || len(flat(c.v - vel)) > 6.5f || dot(fwd(), c.fwd()) < .3f) continue;
      float d = gap + off * 2;
      if (d < bd) {
        bd = d;
        b = c.id;
      }
    }
    return b;
  }
  static const char *towName(int kind) {
    switch (kind) {
      case VK_CAB:
        return "Taxi Skitch";
      case VK_BUS:
        return "Bus Skitch";
      case VK_TRUCK:
      case VK_VAN:
        return "Truck Skitch";
      case VK_LIMO:
        return "Limo Skitch";
      case VK_POLICE:
        return "Cop Car Skitch";
      default:
        return "Skitch";
    }
  }
  void grabOn(int i) {
    const Vehicle &c = cars.v[i];
    beginRec();
    tow = i;
    towGen = c.gen;
    towT = towV = towA = towD = towBuf = 0;
    towN = 0;
    towU = clampf(c.local(pos).z, -c.s().half.z, c.s().half.z);
    towYaw = c.yaw();
    if (dot(yawDir(yaw), c.fwd()) < 0) fakie();
    pushT = -1;
    bare = 0;
    trick(towName(c.kind), c.kind == VK_POLICE ? 400.f : c.kind == VK_BUS || c.kind == VK_LIMO ? 200.f : 150.f);
    event(2);
    snd.play(SX_CLANK, .5f, 0, .8f);
  }
  // Coming down on a roof or a bonnet: the board takes off again.
  void hop(Vehicle &c, vec3 cv) {
    vel.y = std::max(vel.y, cv.y + clampf((cv.y - vel.y) * .5f, 2.7f, 3.8f));
    airTop = pos.y;
    if (!vert) vel += projPlane(flat(cv), yawDir(yaw)) * .3f;
    if (++hops <= 3) {
      trick(hops == 1 ? "Car Hop" : hops == 2 ? "Double Hop" : "Triple Hop", 120.f * hops);
      airTricks++;
    }
    event(0);
    snd.play(SX_CLANK, .5f, 0, .55f);
    shake = std::max(shake, .12f);
    if (hops == 1) cars.hurt(c.id, pos, {0, -1, 0}, .02f, DR_PLAYER);
  }
  void letGo(const char *why = nullptr) {
    if (tow < 0) return;
    tow = -1;
    towOff = 0;
    event(5);
    if (cb.on) {
      cb.timer = why ? .5f : COMBO_T;
      saveRec(false);
    }
    snd.play(SX_CATCH, .4f);
    if (why) popup(why, {1, .7f, .3f, 1}, 20, 1.2f);
  }
  // The car does the work. A and D swing across its tail, every bend throws outwards, and past the corner of the bumper the hand slips.
  void towed(const Input &in) {
    const Vehicle &c = cars.v[tow];
    const vec3 h = c.s().half;
    if (!c.on || c.gen != towGen || c.wrecked || c.up().y < .8f || c.speed() < -.8f) {
      letGo("Lost the bumper");
      return;
    }
    if (in.hit[K_ACT] || in.down[K_DOWN]) {
      letGo();
      return;
    }
    const float lim = h.z + .42f, v = len(flat(c.v)), rate = wrapPi(c.yaw() - towYaw) / DT;
    towYaw = c.yaw();
    towT += DT;
    towV += (steer * 4.8f + towU / lim * 1.5f * sat(v / 8) + sinf(towT * 1.9f + (float)(towGen & 7)) * .9f * sat(v / 10) - clampf(rate * v, -9, 9) * .62f -
             towV * 2.4f) *
            DT;
    towU += towV * DT;
    if (v < 1.5f) towU = clampf(towU, -h.z, h.z);
    bal = clampf(towU / lim, -1.05f, 1.05f);
    if (fabsf(bal) > 1) {
      vel += c.right() * towV;
      letGo("Lost the bumper");
      return;
    }
    vec3 goal = c.at({-h.x - .80f, 0, towU}), er = flat(goal - pos);
    float l = len(er);
    if (l > 3.2f || (towT > 1.2f && l > 1.7f)) {
      letGo("Lost the bumper");
      return;
    }
    towA = damp(towA, l < .7f ? 1.f : .25f, 10, DT);
    vec3 vw = flat(c.v) + er * (std::min(l * 7, 5.5f) / std::max(l, .01f));
    vel = damp(vel, vw, 16, DT);
    if (len(flat(vel)) > 1)
      yaw += wrapPi(atan2f(vel.z, vel.x) - yaw) * (1 - expf(-9 * DT));
    else
      yaw += wrapPi(c.yaw() - yaw) * (1 - expf(-3 * DT));
    float y = bodyTop(c.kind, -h.x * .98f);
    towP = c.at({-h.x + .05f, std::min(y - .17f, .95f), clampf(towU, -h.z + .16f, h.z - .16f)});
    towD += v * DT;
    if (v > 2) {
      if (!cb.on) {
        beginRec();
        trick(towName(c.kind), 100);
        event(2);
      }
      cb.base += (30 + 9 * std::min(v, 16.f)) / (1 + towT * .07f) * DT;
      cb.timer = COMBO_T;
      tired = 0;
    }
    if (towT >= 3 && towT - DT < 3 && (c.driver == DR_COP || c.kind == VK_POLICE)) {
      police.crime(1, 1, pos, true);
      gDash.talk("RADIO", "Unit nine, you have a skateboarder. No, ON you.");
    }
    if (const float nag = 9 + (towGen % 5); towT >= nag && towT - DT < nag && c.driver == DR_CIVIL && c.kind != VK_POLICE) {
      static const char *say[] = {"Hey! HEY! This look like a ski lift to you?!",
                                  "There's a kid on my bumper. There's a KID on my BUMPER!",
                                  "I'm chargin' you for the ride, pal!",
                                  "Get off! That's a lease!",
                                  "What am I, a tow truck?!",
                                  "My insurance does not cover you!"};
      gDash.talk(c.kind == VK_CAB ? "CABBIE" : c.kind == VK_BUS ? "BUS DRIVER" : "DRIVER", say[towGen % 6]);
      noiseAt(SX_HORN, c.p + vec3{0, 1, 0}, .6f, 1);
    }
    static const struct {
      float d;
      const char *n;
      float p;
    } MILE[] = {{120, "Free Ride", 200}, {300, "Crosstown Express", 500}, {700, "Rush Hour Royalty", 1200}};
    if (towN < 3 && towD > MILE[towN].d) {
      trick(MILE[towN].n, MILE[towN].p);
      towN++;
    }
  }

  // ---- per-state updates ----
  void ground_(const Input &in) {
    Ground g = W.ground(pos.x, pos.z, pos.y + STEP_UP);
    n = g.n;
    vec3 F = fwd();
    vel += projPlane(vec3{0, -GRAV, 0}, n) * DT;
    float s = dot(vel, F);
    if (s < -.25f) {
      fakie();
      F = -F;
      s = -s;
    }
    if (n.y < .985f && s < 2.2f) {
      vec3 dn = norm(flat(n));
      float d = wrapPi(atan2f(dn.z, dn.x) - yaw);
      if (fabsf(d) > PI / 2) d = wrapPi(d + PI);
      yaw += d * sat((1 - n.y) * 6) * 3.f * DT * (1 - std::max(0.f, s) / 2.2f);
    }
    towOff += DT;
    towBuf = in.hit[K_ACT] && tow < 0 ? .5f : towBuf - DT;
    towCan = tow < 0 && towOff > .5f ? bumper() : -1;
    if (towCan >= 0 && (towBuf > 0 || (in.down[K_ACT] && towOff > 1)))
      grabOn(towCan);
    else if (tow >= 0)
      towed(in);
    const bool held = tow >= 0;
    if (held) {
      F = fwd();
      s = len(vel);
    }
    bool brake = in.down[K_DOWN] && !manual;
    float rate = lerpM(3.0f, 1.65f, sat(s / 9)) * (manual ? .6f : brake ? 1.35f : 1.f);
    if (!held) yaw += steer * rate * DT;
    F = fwd();
    bool wantPush = in.down[K_UP] && !charging && !manual && !held;
    if (wantPush && s < PUSH_MAX && n.y > .8f) {
      if (pushT < 0 || pushT > .78f) pushT = pushT < 0 ? .10f : 0;
      float w = pushT > .18f && pushT < .48f ? 1.f : 0;
      if (pushT >= .18f && pushT - DT < .18f) snd.play(SX_PUSH, .35f, 0, r.r(.9f, 1.1f));
      s += (1.6f + 13.f * w) * (1 - s / PUSH_MAX) * DT;
    }
    if (pushT >= 0) {
      pushT += DT;
      if (pushT > .78f && !wantPush) pushT = -1;
    }
    float drag = .16f + .0055f * s * s + (manual ? .25f : 0) + (wet > .5f ? .6f : 0);
    if (brake) {
      drag += 8.5f;
      brakeT = .1f;
      pushT = -1;
    }
    brakeT -= DT;
    if (!held) {
      s = fabsf(s) > drag * DT ? s - sgn(s) * drag * DT : 0;
      vel = F * s;
    }
    // charge and pop
    if (in.down[K_OLLIE]) {
      charging = true;
      crouch = std::min(1.f, crouch + DT / .38f);
      pushT = -1;
    }
    flipBufT -= DT;
    const FlipDef *fl = flipBufT > 0 ? flipBuf : nullptr;
    flipBuf = nullptr;
    for (auto &f : FLIPS)
      if (in.hit[f.k]) fl = &f;
    if (fl) {
      pop(std::max(crouch, .62f));
      startFlip(*fl);
      return;
    }
    if (charging && !in.down[K_OLLIE]) {
      pop(crouch);
      return;
    }
    if (popBufT > 0) {
      pop(.4f);
      return;
    }
    // manual
    if (!in.down[K_MANUAL]) manDead = false;
    if (in.down[K_MANUAL] && !manDead && !held && s > 1.2f) {
      if (!manual) {
        manual = true;
        mBalV = 0;
        mT = tired * .6f;
        bare = 0;
        mBal = r.r(-.06f, .06f);
        manW = in.down[K_UP];
        manS = in.down[K_DOWN];
        if (manNew) {
          beginRec();
          trick("Manual", 80);
          event(2);
          manNew = false;
        }
      }
    } else if (manual) {
      manual = false;
      if (cb.on) {
        cb.timer = COMBO_T;
        saveRec(false);
      }
    }
    if (manual) {
      manW = manW && in.down[K_UP];
      manS = manS && in.down[K_DOWN];
      mT += DT;
      tired += DT;
      float in_ = (in.down[K_UP] && !manW ? 1.f : 0) - (in.down[K_DOWN] && !manS ? 1.f : 0);
      mBalV = damp(mBalV, wobble(mBal, mT, 3.1f), 6, DT);
      mBal += (mBalV + in_ * 2.1f) * DT;
      if (cb.on) {
        cb.base += 110 * stale() * DT;
        cb.timer = COMBO_T;
      }
      if (fabsf(mBal) > 1) {
        manual = false;
        manDead = true;
        vel *= .7f;
        popup("Lost the manual", {1, .7f, .3f, 1}, 20, 1);
        if (cb.on) {
          cb.timer = .4f;
          saveRec(false);
        }
      }
    }
    // move: roll over curbs, bump up single low steps, slide along or bounce off walls (pushing against one turns the board around), slam when too fast
    vec3 p = pos + vel * DT, dir = norm(flat(vel)), a = p + dir * .27f, wn;
    float step = STEP_UP;
    Ground hi = W.ground(a.x, a.z, pos.y + BUMP_UP);
    if (s > 1.4f && n.y > .985f && hi.y > pos.y + STEP_UP) {
      vec3 b = p + dir * .62f;
      if (W.ground(b.x, b.z, pos.y + .6f).y < hi.y + .05f) step = BUMP_UP;
    }
    vec3 away;
    for (int i = 0; i < 2 && walls(p, .22f, step, 1.5f, wn, deckOf(g.id)); i++) {
      away += wn;
      float vn = dot(vel, wn);
      if (vn < -SLAM) {
        pos = p;
        bail("Slammed!");
        return;
      }
      if (vn < 0) {
        vel -= wn * (vn * 1.22f);
        if (vn < -.8f) snd.play(SX_CURB, .4f);
        vec3 t = flat(vel);
        float d = wrapPi(atan2f(t.z, t.x) - yaw);
        if (len(t) > .4f && fabsf(d) < 1.4f)
          yaw += d * .25f;
        else if (wantPush && vn < -.4f)
          yaw += d < 0 ? -.2f : .2f;
      }
    }
    press = damp(press, away, 8, DT);
    if (wantPush && s < 1.8f && len(flat(vel)) < .4f && len(away) > .3f && len(press) > .02f) {  // out of a corner, or off along a single wall
      float d = wrapPi(atan2f(press.z, press.x) - yaw);
      if (dot(norm(press), norm(away)) > .95f) d -= sgn(d) * std::min(fabsf(d), .95f);
      yaw += clampf(d * 3, -3.2f, 3.2f) * DT;
    }
    Ground g2 = W.ground(p.x, p.z, pos.y + step);
    float yb = pos.y + vel.y * DT - .5f * GRAV * DT * DT, drop = pos.y - g2.y;
    bool flatish = n.y > .985f && g2.n.y > .985f, lip = deckOf(g.id) >= 0 && g2.id != g.id && vel.y > 2.0f;
    if (lip || (g2.y < yb - .045f && !(flatish && drop < .19f))) {
      vec3 nn = n;
      pos = lip ? vec3{pos.x, std::max(pos.y, yb), pos.z} : vec3{p.x, std::max(yb, g2.y), p.z};
      beginRec();
      toAir(false);
      if (launchVert(nn, g.id)) {
        event(0);
        snd.play(SX_CLANK, .3f);
      } else if (vel.y > 1)
        snd.play(SX_CURB, .4f, 0, .8f);
      return;
    }
    float pop_ = pos.y + vel.y * DT - g2.y;
    if (fabsf(pop_) > .03f) {
      visY += pop_;
      snd.play(SX_CURB, .25f + .3f * sat(s / 6));
      if (pop_ < 0) vel *= pop_ < -STEP_UP ? .84f : .95f;
    }
    pos = {p.x, g2.y, p.z};
    if (dot(g2.n, n) < .9999f) {
      float sp = dot(vel, fwd());
      vec3 h = flat(vel);
      if (deckOf(g.id) >= 0 && g2.id != g.id && n.y < .8f && g2.n.y > .985f && sp > .3f) {
        float l = len(h);
        yaw = l > .05f ? atan2f(h.z, h.x) : yaw;
        sp = std::max(l, std::min(sp, 1.6f));
      }  // tipping over the lip keeps the real direction of travel
      n = g2.n;
      vel = held ? projPlane(vel, n) : fwd() * sp;
    }
    up = norm(damp(up, n, 22, DT));
    safeT += DT;
    if (safeT > .25f && n.y > .99f && s > .5f && g2.surf != SF_WOOD) {
      safeT = 0;
      trail.push_back({pos, yaw});
      if (trail.size() > 16) trail.erase(trail.begin());
    }
  }
  float stale() const { return std::min(1.f, 5 / std::max(tired, 5.f)); }  // balancing on and on pays less and less
  // Balance drift: nearly calm for the first two seconds, a real fight after four.
  float wobble(float b, float t, float ph) const {
    float k = std::max(0.f, t - 1.2f);
    return b * (.45f + .34f * k) + (sinf(t * 2.7f + ph) * .55f + sinf(t * 5.9f + ph * 2) * .35f) * (.16f + .17f * k);
  }
  void air_(const Input &in) {
    airT += DT;
    vel.y -= GRAV * DT;
    airTop = std::max(airTop, pos.y);
    noGrind = std::max(0.f, noGrind - DT);
    if (vert) vertPath(in.down[K_DOWN]);
    wantMod = in.down[K_UP] ? 1 : in.down[K_DOWN] ? -1 : 0;
    float rt = vert ? 9 : seekRail();
    // spin with A / D; let go and the board lines itself up for the landing
    spinV = damp(spinV, steer * SPIN_RATE, 11, DT);
    yaw += spinV * DT;
    spin += spinV * DT;
    bool idle_ = fabsf(steer) < .3f;
    if (!idle_)
      align = false;
    else if ((align || tl < .45f) && len(vel) > .8f) {
      float d = wrapPi(aimYaw - yaw);
      if (fabsf(d) > PI * (align ? .55f : .5f)) d = wrapPi(d + PI);
      d *= 1 - expf(-6.5f * DT);
      yaw += d;
      if (!align) spin += d;
    }
    // flips and grabs
    flipBufT -= DT;
    popBufT -= DT;
    if (in.down[K_OLLIE])
      charging = true;
    else if (charging) {
      charging = false;
      popBufT = .16f;
    }
    if (!grab)
      for (auto &f : FLIPS)
        if (in.hit[f.k]) flipKey(f);
    if (flip) {
      flipT += DT * clampf((flipDur - flipT) / std::max(tl - .03f, .05f), 1, 1.35f);
      if (flipT >= flipDur) endFlip();
    }
    catchT += DT;
    int gk = in.down[K_INDY] ? 1 : in.down[K_METHOD] ? 2 : 0;
    if (gk && !flip && airT > .06f && (tl > .16f || grab)) {
      if (!grab) {
        grab = gk;
        grabT = 0;
      }
      grabT += DT;
      if (!grabScored && grabT > .12f) {
        grabScored = true;
        trick(grab == 1 ? "Indy Grab" : "Method", grab == 1 ? 120.f : 160.f);
        airTricks++;
      }
      if (grabScored) cb.base += 260 * DT;
      if (tl < .10f) grab = 0;
    } else
      grab = 0;
    // move
    vec3 p = pos + vel * DT, wn;
    int qi = vert ? vertQ : quarterAt(p);
    for (int i = 0; i < 2 && walls(p, .20f, AIR_STEP, 1.4f, wn, deckOf(qi)); i++) {
      float vn = dot(vel, wn);
      if (vn < -SLAM) {
        pos = p;
        bail("Slammed!");
        return;
      }
      if (vn < 0) vel -= wn * (vn * 1.15f);
    }
    pos = p;
    if (airT > .07f && tryGrind()) return;
    // time to touch down and the surface there
    tl = 1.2f;
    vec3 ln{0, 1, 0}, q = pos, v = vel;
    for (int i = 0; i < 24; i++) {
      v.y -= GRAV * .05f;
      q += v * .05f;
      Ground g = W.ground(q.x, q.z, q.y + .35f);
      if (q.y <= g.y) {
        tl = (i + .5f) * .05f;
        ln = g.n;
        break;
      }
    }
    if (rt < tl) {
      tl = rt;
      ln = {0, 1, 0};
    }
    aimYaw = yawOn(projPlane(v, ln), ln);
    up = norm(lerpM(up, ln, vert ? 1 - expf(-9 * DT) : sat(DT / std::max(tl, .05f) * 1.6f)));
    Ground g = W.ground(pos.x, pos.z, pos.y + AIR_STEP + .01f);
    if (pos.y <= g.y + .002f) {
      if (vel.y <= 0 || dot(vel, g.n) < 0)
        land(g);
      else
        setY(g.y);
    }
    if (pos.y < -12) bail("Lost");
  }
  void grind_(const Input &in) {
    const Rail &q = W.rails[rail];
    vec3 d;
    if (q.p.size() < 2 || len(q.at(gs) + snapO - pos) > 3) {
      rail = -1;
      event(5);
      toAir(false);
      return;
    }  // a car has knocked it over
    gT += DT;
    tired += DT;
    q.at(gs, &d);
    d = d * gdir;
    gv += -GRAV * d.y * DT - (q.surf == SF_METAL ? .45f : 1.0f) * DT;
    gs += gv * gdir * DT;
    snapO = damp(snapO, {0, 0, 0}, 16, DT);
    pos = q.at(gs, &d) + snapO;
    d = d * gdir;
    vel = d * gv;
    yaw += wrapPi(atan2f(d.z, d.x) + gYaw - yaw) * (1 - expf(-16 * DT));
    n = up = norm(cross(cross(d, vec3{0, 1, 0}), d));
    cb.base += (gType >= 3 ? 190 : 150) * stale() * DT;
    cb.timer = COMBO_T;
    balV = damp(balV, wobble(bal, gT, (float)rail), 6, DT);
    bal += (balV + steer * 2.4f) * DT;
    if (fabsf(bal) > 1) {
      vel += norm(cross(d, vec3{0, 1, 0})) * sgn(bal) * 2.f;
      bail("Lost balance!");
      return;
    }
    if (!q.closed && (gs <= 0 || gs >= q.total) && !nextRail(q.at(gs), d)) {
      if (W.ray(pos + vec3{0, .5f, 0}, norm(flat(d)), 1.6f, true) < 1.5f) gv = std::min(gv, SLAM * .85f);
      leaveRail(1.1f, 0);
      return;
    }
    if (gv < .6f) {
      leaveRail(.8f, 1.2f * sgn(bal));
      return;
    }
    for (auto &f : FLIPS)
      if (in.hit[f.k]) {
        popOut(4.5f);
        startFlip(f);
        return;
      }
    if (in.down[K_OLLIE]) {
      charging = true;
      crouch = std::min(1.f, crouch + DT / .3f);
    } else if (charging)
      popOut(lerpM(3.6f, 5.0f, crouch));
  }
  void step(const Input &in) {
    tick++;
    float want = in.axis(K_RIGHT,K_LEFT);
    steer = damp(steer, want, 13, DT);
    landT += DT;
    bannerT += DT;
    lastBankT += DT;
    visY = damp(visY, 0, 16, DT);
    shake = damp(shake, 0, 5, DT);
    fade = std::min(1.f, fade + DT * 3.2f);
    pitchV = damp(pitchV, 0, 7.5f, DT);
    for (auto &p : pops) p.t += DT;
    while (!pops.empty() && pops[0].t > pops[0].life) pops.erase(pops.begin());
    resetT += DT;
    if (in.hit[K_RESET]) {
      vec3 p = pos;
      float y = yaw;
      if (resetT < 2.5f && sidewalk(p, y))
        respawn(p, y);
      else
        respawnNear();
      resetT = 0;
      return;
    }                     // R: back a second; twice: to the street
    if (st == SK_BAIL) {  // the recording follows the tumble; any skate key gets up early
      bailT += DT;
      ragdoll();
      if (bailT < 1.3f && last.bail) last.t1 = tick;
      if (bailT > .9f && bailT < 1.9f)
        for (int k = K_UP; k <= K_MANUAL; k++)
          if (in.hit[k]) bailT = 1.9f;
      if (bailT > 1.9f) fade = std::max(0.f, fade - DT * 8);
      if (bailT > 2.2f) respawnNear();
      return;
    }
    if (st == SK_GROUND)
      ground_(in);
    else if (st == SK_AIR)
      air_(in);
    else if (st == SK_GRIND)
      grind_(in);
    if (st == SK_BAIL) return;
    if (st == SK_GROUND && cb.on && !manual) {
      cb.timer -= DT * (charging ? .45f : 1);
      if (cb.timer <= 0) bank();
    }
    // puddles, and the fountain
    wet = 0;
    for (auto &q : R.pud) {
      if (q.r < .1f) continue;
      float dx = pos.x - q.x, dz = (pos.z - q.z) / q.sq;
      if (dx * dx + dz * dz < q.r * q.r * .8f && pos.y < .2f && st == SK_GROUND) wet = 1;
    }
    vec3 fd = flat(pos - W.fountain);
    if (len(fd) < W.fountainR - .55f && pos.y < W.fountainY && len(fd) < 8 && st != SK_GRIND) {
      snd.play(SX_SPLASH, 1);
      fx.burst({pos.x, W.fountainY, pos.z}, {0, 2.6f, 0}, 160, 2.3f, {.86f, .93f, 1}, .6f, .04f, 0, 9.8f, 1.1f);
      bail("Went for a swim!");
      return;
    }
    if (const float wy = waterY(pos.x, pos.z); pos.y < wy - .25f) {
      snd.play(SX_SPLASH, 1);
      fx.splash({pos.x, wy, pos.z}, std::min(3.f, 1 + len(vel) * .12f));
      vel *= .5f;
      bail("Went for a swim!");
      return;
    }
    kickCones(pos, vel, DR_PLAYER);
    animate();
    look = norm(damp(look, norm(flat(vel) + yawDir(yaw) * .5f) + vec3{0, st == SK_AIR ? -.35f : -.10f, 0}, 9, DT));
  }

  void animate();  // poses board and body, defined below
  void write(Snap &s) const {
    s.sk = sk;
    s.boardP = bpos;
    s.boardQ = bq;
    s.pos = pos;
    s.vel = vel;
    s.up = up;
    s.heading = yaw;
    int f = 0;
    if (st == SK_GROUND) f |= SNF_GROUND;
    if (st == SK_GRIND) {
      f |= SNF_GRIND;
      if (W.rails[rail].surf == SF_METAL) f |= SNF_METAL;
    }
    if (wet > .5f) f |= SNF_WET;
    if (st == SK_BAIL) f |= SNF_BAIL;
    if (manual) f |= SNF_MANUAL;
    if (landT < .02f) f |= SNF_LAND;
    if (brakeT > 0) f |= SNF_BRAKE;
    s.flags = f;
  }
};
static Skater sk8;

// ============================================================================
//  13b. HEAVY TOOLS
//      A rocket launcher and a chain saw, what they look like, and what they
//      do to a town: rockets, blasts, flying masonry, falling houses.
// ============================================================================

// Both are built like the guns: x forward, z the thumb side of the fist, y to the left, the right fist at the origin. Metres.
static const float LAUNCH_Z = .118f, LAUNCH_X = .335f, NOZZLE_X = -.665f;                         // the axis of the tube, its mouth and its far end
static const float BAR_Y = -.030f, BAR_Z = .004f, BAR_R = .034f, BAR_0 = .345f, BAR_1 = .80f;      // the blade: its plane, middle line, half width and ends
static const vec3 SAW_BOW{.175f, .015f, .168f};                                                    // where the left hand holds the saw
static const vec3 SAW_GRIP{-.006f, 0, .058f};                                                       // and the right: the upper back corner of the rear loop
static vec4 tLaunch, tVent, tRound, tSawName, tSawDisc, tSawTag, tBar;
static void paintArms() {
  tLaunch = gAtlas.add(384, 72, [](Paint &p) {
    p.text("MULE  84", F_IMPACT, 40, 12, 46, 0xe9e2c4, 170, -1);
    p.text("LAUNCHER, SHOULDER, REGRETTABLE", F_HELV, 13, 12, 14, 0xe9e2c4, 250, -1);
    p.fill(0xe9e2c4, 196, 32, 2, 34);
    p.text("LOT 02-1107", F_HELV, 14, 208, 56, 0xe9e2c4, 120, -1);
    p.text("NOT FOR PARKING DISPUTES", F_HELV, 11, 208, 38, 0xe0b84a, 166, -1);
  });
  tVent = gAtlas.add(256, 72, [](Paint &p) {
    for (int i = 0; i < 10; i++) p.poly(i & 1 ? 0x17181a : 0xe8b41e, {{i * 26.f - 12, 0}, {i * 26.f + 14, 0}, {i * 26.f + 32, 18}, {i * 26.f + 6, 18}});
    p.text("BACK BLAST", F_IMPACT, 30, 128, 50, 0xf2ead0, 236);
    p.text("NOBODY STANDS HERE", F_HELV, 13, 128, 28, 0xf2ead0, 236);
  });
  tRound = gAtlas.add(256, 40, [](Paint &p) {
    p.text("HE  84 MM", F_IMPACT, 24, 10, 20, 0xf0d060, 120, -1);
    p.text("THIS END TOWARDS PROBLEM", F_HELV, 12, 132, 20, 0xf0ead6, 118, -1);
  });
  tSawName = gAtlas.add(256, 64, [](Paint &p) {
    p.text("TIMBERJACK", F_IMPACT, 42, 128, 38, 0xf7f0dc, 244, 0, 0x2a1408, 6);
    p.text("051  PROFESSIONAL", F_HELV, 13, 128, 10, 0x1d1410, 240);
  });
  tSawDisc = gAtlas.add(96, 96, [](Paint &p) {
    p.disc(0x1c1d20, 48, 48, 46);
    p.ring(0xf0ead6, 48, 48, 41, 3);
    p.poly(0xe8641c, {{48, 84}, {70, 44}, {56, 44}, {70, 22}, {26, 22}, {40, 44}, {26, 44}});
    p.fill(0xf0ead6, 44, 12, 8, 11);
  });
  tSawTag = gAtlas.add(128, 64, [](Paint &p) {
    p.all(0xf2c21c);
    p.frame(0x17181a, 3, 3);
    p.poly(0x17181a, {{10, 12}, {46, 12}, {28, 46}});
    p.poly(0xf2c21c, {{25, 36}, {31, 36}, {29.5f, 22}, {26.5f, 22}});
    p.disc(0xf2c21c, 28, 17.5f, 2);
    p.text("KEEP", F_IMPACT, 17, 86, 46, 0x17181a, 70);
    p.text("ALL FINGERS", F_HELV, 11, 86, 28, 0x17181a, 72);
    p.text("ear muffs. please.", F_MARK, 10, 86, 13, 0x17181a, 74);
  });
  tBar = gAtlas.add(384, 48, [](Paint &p) {
    p.text("TIMBERJACK", F_IMPACT, 34, 12, 24, 0x2b2320, 190, -1);
    p.text("18 in   .325 pitch   72 teeth", F_HELV, 13, 214, 32, 0x2b2320, 164, -1);
    p.text("MADE IN MAINE BY PEOPLE WITH OPINIONS", F_HELV, 8, 214, 14, 0x2b2320, 164, -1);
  });
}
struct Arms {
  // A label wrapped round a tube along x: from x0 to x1, side +1 on the left, a0 .. a1 the angle down from straight up.
  static void wrap(MB &b, vec3 c, float x0, float x1, float r, int side, float a0, float a1, vec4 uv) {
    b.st = S(0xffffff, M_SIGN, .5f);
    Kit::patch(
        b, 1, 6,
        [&](float u, float v) {
          const float a = lerpM(a1, a0, v);
          return c + vec3{side > 0 ? lerpM(x1, x0, u) : lerpM(x0, x1, u), side * sinf(a) * r, cosf(a) * r};
        },
        uv);
  }
  static void flat_(MB &b, vec3 m, float hx, float hz, int side, vec4 uv) {  // a label on a flank. m: its middle
    b.st = S(0xffffff, M_SIGN, .5f);
    const vec3 x{side > 0 ? -hx : hx, 0, 0}, z{0, 0, hz};
    b.quadUV(m - x - z, m + x - z, m + x + z, m - x + z, uv);
  }
  static void launcher(MB &b) {
    const vec3 A{0, 0, LAUNCH_Z}, X{1, 0, 0};
    const Finish olive = S(0x45473d, M_METAL, .52f, 0, .25f), worn = S(0x797366, M_METAL, .38f, 0, .7f), black = S(0x1d1f22, M_METAL, .42f, 0, .4f),
                 soot = S(0x16140f, M_PLAIN, .95f), rubber = S(0x141517, M_RUBBER, .85f), steel = S(0x9a9da0, M_METAL, .28f, 0, .9f);
    auto turn = [&](const Finish &f, const std::vector<vec2> &p, int seg = 36) {
      b.st = f;
      Kit::lathe(b, A, X, p, seg);
    };
    turn(olive, {{.0235f, -.52f}, {.0235f, .30f}});
    turn(worn, {{.0235f, .296f}, {.0275f, .299f}, {.0275f, .299f}, {.0275f, .328f}, {.0275f, .328f}, {.0262f, LAUNCH_X}, {.0205f, LAUNCH_X}});  // the mouth
    turn(soot, {{.0205f, LAUNCH_X}, {.0205f, .16f}});
    turn(soot, {{.0195f, .165f}, {0, .165f}});
    turn(olive, {{.0545f, NOZZLE_X + .004f},
                 {.0520f, NOZZLE_X + .014f},
                 {.0520f, NOZZLE_X + .014f},
                 {.0445f, -.622f},
                 {.0345f, -.580f},
                 {.0272f, -.545f},
                 {.0272f, -.545f},
                 {.0272f, -.505f},
                 {.0272f, -.505f},
                 {.0235f, -.502f}});  // the bell at the far end, inside and out
    turn(worn, {{.0500f, NOZZLE_X}, {.0545f, NOZZLE_X}, {.0545f, NOZZLE_X}, {.0545f, NOZZLE_X + .004f}});
    turn(soot, {{.0195f, -.52f}, {.0320f, -.590f}, {.0420f, -.630f}, {.0500f, NOZZLE_X}});
    turn(soot, {{.0200f, -.519f}, {0, -.519f}});
    for (float x : {-.488f, -.192f, .085f, .205f})
      turn(black, {{.0235f, x - .007f}, {.0262f, x - .006f}, {.0262f, x - .006f}, {.0262f, x + .006f}, {.0262f, x + .006f}, {.0235f, x + .007f}});
    std::vector<vec2> w = {{.0240f, -.472f}, {.0365f, -.468f}, {.0400f, -.455f}};  // the wooden sleeve that lies on the shoulder, turned with finger grooves
    for (int i = 0; i < 7; i++) {
      const float x = -.442f + i * .032f;
      w.push_back({.0400f, x});
      w.push_back({.0372f, x + .005f});
      w.push_back({.0372f, x + .009f});
      w.push_back({.0400f, x + .014f});
    }
    w.push_back({.0385f, -.215f});
    w.push_back({.0330f, -.206f});
    w.push_back({.0240f, -.203f});
    turn(S(0x8d5a2e, M_WOOD, .42f), w);
    b.st = steel;
    for (float x : {-.455f, -.222f})
      for (int s : {-1, 1}) b.cyl({x, s * .0385f, LAUNCH_Z}, {x, s * .0412f, LAUNCH_Z}, .0042f, .0042f, 6);
    // trigger, grips
    b.st = black;
    b.roundBox({.018f, 0, .072f}, {.062f, .0125f, .021f}, .004f);
    b.roundBox({-.170f, 0, .080f}, {.022f, .0115f, .014f}, .003f);
    b.st = worn;
    b.box({.018f, .0128f, .074f}, {.046f, .0006f, .012f});
    b.box({.018f, -.0128f, .074f}, {.046f, .0006f, .012f});
    b.st = steel;
    for (float x : {-.030f, .012f, .062f})
      for (int s : {-1, 1}) b.cyl({x, s * .0130f, .074f}, {x, s * .0150f, .074f}, .0030f, .0030f, 6);
    b.cyl({-.052f, 0, .086f}, {-.066f, 0, .098f}, .0045f, .0055f, 8);  // the hammer
    b.box({.034f, 0, .036f}, {.0022f, .0036f, .016f});
    b.st = black;
    b.tube({{-.004f, 0, .052f}, {.006f, 0, .018f}, {.030f, 0, .008f}, {.056f, 0, .016f}, {.066f, 0, .050f}}, .0026f, 6);
    for (int k = 0; k < 2; k++) {
      b.X = k ? mTrans({-.172f, 0, .030f}) * mQuat(qaxis({0, 1, 0}, .10f)) : mTrans({-.010f, 0, .002f}) * mQuat(qaxis({0, 1, 0}, .20f));
      b.st = S(0x6a4022, M_WOOD, .50f);
      b.roundBox({0, 0, 0}, {.0190f, .0140f, .050f}, .006f);
      b.st = S(0x3c2413, M_WOOD, .70f);
      for (int i = 0; i < 6; i++)
        for (int s : {-1, 1}) b.box({0, s * .0141f, -.030f + i * .012f}, {.0130f, .0005f, .0016f});
      b.st = steel;
      b.box({0, 0, -.0505f}, {.0165f, .0115f, .0018f});
      b.X = mat4();
    }
    // iron sights, and the glass on its rail to the left
    b.st = black;
    b.box({.262f, 0, LAUNCH_Z + .032f}, {.007f, .0045f, .010f});
    b.box({.262f, 0, LAUNCH_Z + .056f}, {.0014f, .0014f, .018f});
    for (int s : {-1, 1}) b.box({.262f, s * .009f, LAUNCH_Z + .056f}, {.0025f, .0016f, .017f});
    b.box({.046f, 0, LAUNCH_Z + .031f}, {.010f, .0065f, .008f});
    for (int s : {-1, 1}) b.box({.046f, s * .0125f, LAUNCH_Z + .066f}, {.0016f, .0014f, .028f});  // the rear one is a ladder: he looks through it, over its rungs
    b.box({.046f, 0, LAUNCH_Z + .0935f}, {.0016f, .0139f, .0013f});
    for (float z : {.040f, .049f, .058f}) b.box({.046f, 0, LAUNCH_Z + z}, {.0012f, .0125f, .0007f});
    b.st = worn;
    for (int s : {-1, 1}) b.box({.0452f, s * .0110f, LAUNCH_Z + .0745f}, {.0012f, .0012f, .0008f});
    b.st = black;
    b.box({.105f, .031f, LAUNCH_Z + .010f}, {.040f, .0060f, .009f});
    b.roundBox({.108f, .050f, LAUNCH_Z + .046f}, {.048f, .0185f, .026f}, .006f);
    b.st = S(0x2c3027, M_METAL, .55f, 0, .3f);
    b.roundBox({.108f, .050f, LAUNCH_Z + .075f}, {.030f, .0120f, .006f}, .003f);
    b.cyl({.116f, .068f, LAUNCH_Z + .050f}, {.116f, .078f, LAUNCH_Z + .050f}, .0095f, .0085f, 14);
    b.st = rubber;
    Kit::lathe(b, {0, .050f, LAUNCH_Z + .046f}, X, {{.0110f, .000f}, {.0190f, -.002f}, {.0205f, .006f}, {.0165f, .022f}, {.0140f, .030f}, {.0140f, .062f}}, 16);
    b.st = black;
    b.cyl({.155f, .050f, LAUNCH_Z + .046f}, {.182f, .050f, LAUNCH_Z + .046f}, .0180f, .0205f, 18);
    b.st = S(0x1c3a4c, M_METAL, .05f, .008f, .9f);
    b.cyl({.1822f, .050f, LAUNCH_Z + .046f}, {.1832f, .050f, LAUNCH_Z + .046f}, .0178f, .0172f, 18);
    b.cyl({-.0010f, .050f, LAUNCH_Z + .046f}, {.0005f, .050f, LAUNCH_Z + .046f}, .0105f, .0110f, 14);
    for(int j=0;j<6;j++){
      float x=.010f+.006f*j;
      b.st=j==4?worn:rubber;
      float r=.0215f-.0011f*j;
      Kit::lathe(b,{x,.050f,LAUNCH_Z+.046f},X,{{r-.002f,0},{r,.0015f},{r,.003f},{r-.002f,.0042f}},24);
    }
    b.st=S(0x68949b,M_METAL,.13f,.01f,.87f);
    b.ball({-.0013f,.050f,LAUNCH_Z+.046f},{.001f,.0104f,.0104f},24,12);
    // the sling
    b.st = steel;
    for (float x : {.205f, -.488f}) b.tube({{x, .010f, LAUNCH_Z - .025f}, {x, .018f, LAUNCH_Z - .036f}, {x, .008f, LAUNCH_Z - .044f}, {x, -.002f, LAUNCH_Z - .034f}, {x, .010f, LAUNCH_Z - .025f}}, .0019f, 5);
    b.st = S(0x5c5a3c, M_CLOTH, .95f);
    vec3 a{.205f, .008f, LAUNCH_Z - .042f};
    for (int i = 1; i <= 14; i++) {
      const float u = i / 14.f, s = u * 2 - 1;
      const vec3 q{lerpM(.205f, -.488f, u), .008f + .016f * (1 - s * s), LAUNCH_Z - .042f - .150f * (1 - s * s)}, m = (a + q) * .5f, d = q - a;
      b.X = mTrans(m) * mQuat(qaxis({0, 1, 0}, atan2f(d.z, -d.x)));
      b.box({0, 0, 0}, {len(d) * .52f, .0145f, .0012f});
      a = q;
    }
    b.X = mat4();
    for (int s : {-1, 1}) {
      wrap(b, A, .088f + .012f, .198f, .02372f, s, 1.05f, 2.05f, tLaunch);
      wrap(b, A, -.182f, -.075f, .02372f, s, .35f, 1.60f, tVent);
    }
  }
  // The round: seat 0 is the mouth of the tube. open: as it flies, on its motor, with the fins out.
  static void round(MB &b, bool open) {
    const vec3 O{0, 0, 0}, X{1, 0, 0};
    const Finish olive = S(0x595c42, M_METAL, .42f, 0, .25f), steel = S(0xa5a8aa, M_METAL, .28f, 0, .9f), brass = S(0xb98b3a, M_METAL, .26f, 0, .9f);
    auto turn = [&](const Finish &f, const std::vector<vec2> &p) {
      b.st = f;
      Kit::lathe(b, O, X, p, 24);
    };
    turn(steel, {{.0190f, -.030f}, {.0190f, .026f}, {.0190f, .026f}, {.0215f, .028f}, {.0215f, .028f}, {.0215f, .038f}});
    turn(olive, {{.0215f, .038f}, {.0265f, .050f}, {.0440f, .098f}, {.0520f, .128f}});
    turn(S(0xe2b422, M_PLAIN, .45f), {{.0520f, .128f}, {.0530f, .130f}, {.0530f, .130f}, {.0530f, .143f}, {.0530f, .143f}, {.0520f, .145f}});
    turn(olive, {{.0520f, .145f}, {.0512f, .190f}, {.0470f, .232f}, {.0390f, .272f}, {.0285f, .312f}, {.0205f, .338f}});
    turn(steel, {{.0205f, .338f}, {.0222f, .339f}, {.0222f, .339f}, {.0205f, .351f}, {.0205f, .351f}, {.0140f, .353f}});
    turn(brass, {{.0140f, .353f}, {.0138f, .374f}, {.0110f, .386f}, {.0050f, .392f}, {0, .393f}});
    for (int s : {-1, 1}) wrap(b, O, .150f, .232f, .0523f, s, .95f, 1.75f, tRound);
    if (!open) return;
    turn(S(0x6b6f72, M_METAL, .35f, 0, .8f), {{.0165f, -.300f}, {.0165f, -.030f}});
    turn(S(0x1a1512, M_PLAIN, .9f), {{0, -.300f}, {.0165f, -.300f}});
    turn(S({1, .72f, .36f}, M_GLOW, .5f, 1), {{0, -.3015f}, {.0120f, -.3015f}});
    b.st = steel;
    for (int i = 0; i < 4; i++) {
      b.X = mQuat(qaxis(X, PI / 4 + i * PI / 2));
      b.X = b.X * mTrans({-.245f, 0, .056f}) * mQuat(qaxis({0, 1, 0}, .55f)) * mQuat(qaxis({0, 0, 1}, .06f));
      b.box({0, 0, 0}, {.015f, .0010f, .048f});
    }
    b.X = mat4();
  }
  static void saw(MB &b) {
    const vec3 Y{0, 1, 0};
    const Finish orange = S(0xdb651e, M_PLAIN, .32f), cream = S(0x615e52, M_METAL, .42f), dark = S(0x26282c, M_PLAIN, .55f), black = S(0x131416, M_RUBBER, .8f),
                 alloy = S(0x8d9092, M_METAL, .42f, 0, .8f), steel = S(0xb4b7ba, M_METAL, .22f, 0, .95f), burnt = S(0x5b4a3c, M_METAL, .5f, 0, .7f);
    // crankcase, tank, hood
    b.st = alloy;
    b.roundBox({.225f, 0, .006f}, {.098f, .048f, .046f}, .010f);
    b.st = cream;
    b.roundBox({.108f, 0, .002f}, {.050f, .052f, .050f}, .014f);
    b.roundBox({.150f, 0, -.046f}, {.115f, .045f, .010f}, .006f);
    b.st = orange;
    b.roundBox({.182f, 0, .080f}, {.088f, .050f, .036f}, .015f);
    b.roundBox({.178f, 0, .119f}, {.062f, .037f, .008f}, .006f);
    b.st = dark;
    for (int i = 0; i < 6; i++) b.roundBox({.140f + i * .015f, 0, .1272f}, {.0034f, .029f, .0020f},.0014f);
    for (int s : {-1, 1})
      for (int i = 0; i < 5; i++) b.box({.206f + i * .011f, s * .0502f, .088f}, {.0026f, .0008f, .019f});
    b.box({.182f, 0, .0445f}, {.0885f, .0508f, .0014f});
    b.box({.158f, 0, -.0335f}, {.098f, .0525f, .0012f});
    b.st = steel;
    b.cyl({.108f, 0, .118f}, {.108f, 0, .130f}, .0125f, .0115f, 12);
    b.st = dark;
    b.box({.108f, 0, .1305f}, {.0100f, .0018f, .0012f});
    // the starter: a fan behind slots, and the cord
    b.st = orange;
    Kit::lathe(b, {.225f, .044f, .022f}, Y, {{.066f, 0}, {.066f, .012f}, {.062f, .020f}, {.050f, .0245f}, {.050f, .0245f}, {.0215f, .0245f}}, 26);
    b.st = dark;
    for (int i = 0; i < 16; i++) {
      const float a = TAU * i / 16;
      b.X = mTrans({.225f, .0688f, .022f}) * mQuat(qaxis(Y, a));
      b.box({.036f, 0, 0}, {.0105f, .0008f, .0028f});
      b.X = mat4();
    }
    b.cyl({.225f, .066f, .022f}, {.225f, .0712f, .022f}, .0225f, .0215f, 20);
    b.st = S(0xffffff, M_SIGN, .45f, 0, 0);
    b.quadUV({.245f, .0716f, .002f}, {.205f, .0716f, .002f}, {.205f, .0716f, .042f}, {.245f, .0716f, .042f}, tSawDisc);
    b.st = black;
    b.cyl({.262f, .056f, .092f}, {.262f, .070f, .092f}, .0075f, .0075f, 8);
    b.tube({{.244f, .074f, .095f}, {.262f, .077f, .092f}, {.280f, .074f, .089f}}, .0062f, 8);
    // caps for petrol and oil, choke, switch
    for (float x : {.090f, .300f}) {
      const float y = x < .2f ? .052f : .046f, z = x < .2f ? .010f : -.018f, r = x < .2f ? .0175f : .0130f;
      b.st = dark;
      Kit::lathe(b, {x, y, z}, Y, {{r, 0}, {r, .008f}, {r * .9f, .010f}, {r * .9f, .010f}, {0, .010f}}, 16);
      b.st = cream;
      b.box({x, y + .0112f, z}, {r * .72f, .0014f, .0020f});
    }
    b.st = S(0xc8231c, M_PLAIN, .4f);
    b.box({.066f, .030f, .062f}, {.006f, .006f, .005f});
    b.st = steel;
    b.cyl({.066f, -.030f, .058f}, {.054f, -.030f, .068f}, .0028f, .0028f, 6);
    // clutch cover with its two nuts, muffler, spikes
    b.st = orange;
    b.roundBox({.302f, -.057f, .006f}, {.074f, .012f, .043f}, .009f);
    b.st = dark;
    for (int i = 0; i < 4; i++) b.box({.252f + i * .013f, -.0694f, -.016f}, {.0030f, .0008f, .013f});
    b.st = steel;
    for (float x : {.312f, .342f}) {
      b.cyl({x, -.068f, .006f}, {x, -.071f, .006f}, .0105f, .0105f, 16);
      b.cyl({x, -.071f, .006f}, {x, -.0775f, .006f}, .0068f, .0068f, 6);
    }
    b.st = burnt;
    b.roundBox({.334f, .014f, .046f}, {.020f, .036f, .036f}, .006f);
    b.st = dark;
    for (int i = 0; i < 5; i++) b.box({.3545f, .014f, .026f + i * .010f}, {.0008f, .024f, .0024f});
    b.st = steel;
    b.cyl({.340f, .046f, .058f}, {.352f, .062f, .054f}, .0075f, .0065f, 10);
    for (float z : {-.036f, -.012f, .020f, .044f}) b.cyl({.340f, -.020f, z}, {.376f, -.020f, z}, .0060f, .0008f, 5);
    b.box({.338f, -.020f, .004f}, {.0030f, .0030f, .047f});
    // handles, guard
    b.st = black;
    b.tube({{.176f, .050f, -.030f}, {.176f, .076f, -.010f}, {.176f, .086f, .060f}, {.176f, .080f, .130f}, {.176f, .052f, .163f}, {.176f, .010f, SAW_BOW.z}, {.176f, -.044f, .164f},
            {.178f, -.078f, .138f}, {.182f, -.086f, .080f}, {.186f, -.076f, .024f}, {.188f, -.050f, .004f}},
           .0118f, 10);
    b.tube({{.074f, 0, .070f}, {.030f, 0, .076f}, {-.004f, 0, .062f}, {-.018f, 0, .030f}, {-.018f, 0, -.022f}, {-.004f, 0, -.050f}, {.030f, 0, -.058f}, {.076f, 0, -.054f}},
           .0138f, 10);
    b.st = dark;
    b.box({.004f, 0, .034f}, {.0065f, .0050f, .013f});
    b.box({.012f, 0, .0885f}, {.020f, .0045f, .0040f});
    b.X = mTrans({.246f, 0, .146f}) * mQuat(qaxis(Y, .28f));
    b.st = dark;
    b.roundBox({0, 0, .006f}, {.0045f, .072f, .036f}, .003f);
    b.st = orange;
    b.box({.0048f, 0, .034f}, {.0010f, .060f, .0040f});
    b.X = mat4();
    // the blade
    const int N = 12;
    std::vector<vec2> o = {{.30f, -BAR_R * .92f}};
    for (int i = 0; i <= N; i++) {
      const float a = -PI / 2 + PI * i / N;
      o.push_back({BAR_1 + cosf(a) * BAR_R, sinf(a) * BAR_R});
    }
    o.push_back({.30f, BAR_R * .92f});
    auto plate = [&](const Finish &f, float k, float hy) {
      b.st = f;
      for (int s : {-1, 1}) {
        const uint32_t i0 = b.vert({.55f, BAR_Y + s * hy, BAR_Z}, {0, (float)s, 0}, {.55f, 0});
        for (vec2 q : o) b.vert({q.x, BAR_Y + s * hy, BAR_Z + q.y * k}, {0, (float)s, 0}, {q.x, q.y});
        const int n = (int)o.size();
        for (int i = 0; i < n; i++) {
          const uint32_t a = i0 + 1 + i, c = i0 + 1 + (i + 1) % n;
          s > 0 ? b.tri(i0, c, a) : b.tri(i0, a, c);
        }
      }
      for (size_t i = 0; i + 1 < o.size(); i++) {
        const vec3 p{o[i].x, 0, BAR_Z + o[i].y * k}, q{o[i + 1].x, 0, BAR_Z + o[i + 1].y * k}, h{0, BAR_Y + hy, 0}, l{0, BAR_Y - hy, 0};
        b.quad(p + l, q + l, q + h, p + h);
      }
    };
    plate(steel, .90f, .0024f);
    plate(S(0x4c4e50, M_METAL, .4f, 0, .8f), 1.f, .0012f);
    b.st = S(0x35373a, M_METAL, .5f, 0, .6f);
    for (int s : {-1, 1}) {
      b.box({.740f, BAR_Y + s * .0025f, BAR_Z}, {.022f, .0003f, .0065f});
      b.cyl({BAR_1, BAR_Y, BAR_Z}, {BAR_1, BAR_Y + s * .0032f, BAR_Z}, .0085f, .0085f, 12);
      for (int i = 0; i < 6; i++) {
        const float a = TAU * i / 6;
        b.cyl({BAR_1 + cosf(a) * .017f, BAR_Y, BAR_Z + sinf(a) * .017f}, {BAR_1 + cosf(a) * .017f, BAR_Y + s * .0029f, BAR_Z + sinf(a) * .017f}, .0022f, .0022f, 6);
      }
      flat_(b, {.560f, BAR_Y + s * .0027f, BAR_Z}, .145f, .0185f, s, tBar);
    }
    flat_(b, {.182f, .0512f, .070f}, .046f, .0125f, 1, tSawName);
    flat_(b, {.166f, -.0512f, .070f}, .046f, .0125f, -1, tSawName);
    flat_(b, {.106f, -.0526f, .008f}, .034f, .0170f, -1, tSawTag);
  }
  // One link of the chain with its cutter, lying along x at the origin, the tooth towards +z.
  static void link(MB &b, bool tooth) {
    b.st = S(0x6f7274, M_METAL, .30f, 0, .9f);
    for (int s : {-1, 1}) b.box({0, s * .0030f, 0}, {.0118f, .0009f, .0042f});
    b.st = S(0x2f3133, M_METAL, .5f, 0, .7f);
    b.box({0, 0, -.001f}, {.0055f, .0021f, .0046f});
    if (!tooth) return;
    b.st = S(0xd2d6d8, M_METAL, .16f, 0, 1);
    b.X = mTrans({.001f, 0, .0072f}) * mQuat(qaxis({0, 1, 0}, .16f));
    b.box({0, .0012f, 0}, {.0066f, .0036f, .0014f});
    b.X = mTrans({-.0105f, 0, .0058f}) * mQuat(qaxis({0, 1, 0}, -.5f));
    b.box({0, 0, 0}, {.0030f, .0012f, .0030f});
    b.X = mat4();
  }
  static const int LINKS = 48;
  static float loop() { return 2 * (BAR_1 - BAR_0) + PI * BAR_R; }
  // The chain runs forward along the top edge of the blade, round its nose and back underneath. s: metres from where it comes out.
  static mat4 onBar(float s) {
    const float L = BAR_1 - BAR_0, r = BAR_R + .002f;
    if (s < L) return mTrans({BAR_0 + s, BAR_Y, BAR_Z + r});
    if (s < L + PI * BAR_R) {
      const float a = (s - L) / BAR_R;
      return mTrans({BAR_1 + sinf(a) * r, BAR_Y, BAR_Z + cosf(a) * r}) * mQuat(qaxis({0, 1, 0}, a));
    }
    return mTrans({BAR_1 - (s - L - PI * BAR_R), BAR_Y, BAR_Z - r}) * mQuat(qaxis({0, 1, 0}, PI));
  }
  // What houses break into: a lump of brickwork, a lump of concrete, a single brick, a split plank.
  enum { LUMP, STONE, BRICK, PLANK, SHARDS_N };
  static void piece(MB &b, int k) {
    Rng r(77 + k * 13);
    auto brick = [&](vec3 c, float yaw, float dim) {
      b.X = mTrans(c) * mQuat(qaxis({0, 1, 0}, yaw));
      b.st = S(vec3{1, 1, 1} * dim, M_STONE, .9f);
      b.roundBox({0, 0, 0}, {.105f, .032f, .050f}, .005f);
      b.X = mat4();
    };
    if (k == LUMP) {
      for (int j = 0; j < 4; j++)
        for (int i = 0; i < 3; i++)
          if (r.chance(j == 0 || j == 3 ? .62f : .95f)) brick({(i - 1) * .225f + (j & 1 ? .11f : 0) - .05f, (j - 1.5f) * .076f, r.r(-.012f, .012f)}, r.r(-.03f, .03f), r.r(.62f, 1.05f));
      b.st = S(vec3{1.15f, 1.18f, 1.2f} * .8f, M_STONE, .95f);
      b.roundBox({.02f, 0, 0}, {.27f, .118f, .040f}, .02f);
    } else if (k == BRICK)
      brick({0, 0, 0}, 0, 1);
    else if (k == STONE) {
      b.st = S(0xffffff, M_STONE, .95f);
      const int U = 8, V = 5;
      vec3 p[V + 1][U];
      for (int j = 0; j <= V; j++)
        for (int i = 0; i < U; i++) {
          const float a = TAU * i / U, e = PI * j / V - PI / 2, q = r.r(.74f, 1.15f);
          p[j][i] = vec3{cosf(a) * cosf(e) * .20f, sinf(e) * .13f, sinf(a) * cosf(e) * .15f} * (j == 0 || j == V ? .9f : q);
        }
      for (int j = 0; j < V; j++)
        for (int i = 0; i < U; i++) {
          const int n = (i + 1) % U;
          if (j) b.quad(p[j][n], p[j][i], p[j + 1][i], p[j + 1][n]);
          else {
            const vec3 A = p[0][0], B = p[1][i], C = p[1][n], m = norm(cross(B - A, C - A));
            const uint32_t q = b.vert(A, m, {0, 0});
            b.vert(B, m, {.2f, 0});
            b.vert(C, m, {0, .2f});
            b.tri(q, q + 1, q + 2);
          }
        }
    } else {
      b.st = S(0xffffff, M_WOOD, .8f);
      b.box({0, 0, 0}, {.52f, .016f, .055f});
      b.X = mTrans({.50f, 0, .02f}) * mQuat(qaxis({0, 1, 0}, .22f));
      b.box({0, 0, 0}, {.14f, .012f, .018f});
      b.X = mTrans({-.50f, .004f, -.018f}) * mQuat(qaxis({0, 1, 0}, -.18f));
      b.box({0, 0, 0}, {.17f, .010f, .014f});
      b.X = mat4();
    }
  }
  static void stump(MB &b) {
    b.st = S(0x4d3d2e, M_ROCK, .95f);
    Kit::lathe(b, {0, 0, 0}, {0, 1, 0}, {{.24f, -.05f}, {.19f, .06f}, {.165f, .25f}, {.160f, .74f}, {.160f, .74f}, {.150f, .752f}}, 14);
    b.st = S(0xc79a5c, M_WOOD, .8f);
    Kit::lathe(b, {0, 0, 0}, {0, 1, 0}, {{.150f, .752f}, {.110f, .757f}, {.110f, .757f}, {0, .757f}}, 14);
    b.st = S(0x7d5a30, M_WOOD, .9f);
    for (float q : {.045f, .085f, .120f}) Kit::lathe(b, {.01f, .0001f, 0}, {0, 1, 0}, {{q + .004f, .7585f}, {q, .7585f}}, 14);
  }
};

struct Havoc {
  struct Rocket {
    bool on = false;
    vec3 p, v, p0;
    float t = 0, sway = 0;
    int by = 0;
  } rk[ROCKET_N];
  Rng r{8402};

  // ---- keep an approach to objectives even after surrounding walls fail ----
  struct Spot {
    vec3 p;
    float r;
  };
  std::vector<Spot> keep;  // keep a door at the objective, the rest of the facade can still break
  bool kept(vec3 p, float more = 0) const {
    for (const Spot &q : keep)
      if (len2(flat(q.p - p)) < (std::min(q.r,1.05f)+more)*(std::min(q.r,1.05f)+more) &&
          fabsf(q.p.y-p.y)<2.65f)return true;
    return false;
  }
  bool keptIn(const Poly &q, float more) const {  // does the ground a house stands on, or the rubble around it, belong to such a place
    for (const Spot &k : keep) {
      const vec2 p{k.p.x, k.p.z};
      if (World::within(q, p)) return true;
      for (size_t i = 0; i < q.size(); i++) {
        const vec2 a = q[i], d = q[(i + 1) % q.size()] - a;
        if (len(a + d * sat(dot(p - a, d) / std::max(.01f, dot(d, d))) - p) < more) return true;
      }
    }
    return false;
  }

  // ---- pieces that fly ----
  // Each knows its whole way from the start: two leaps and a place to lie. So they cost nothing on the way, and a replay finds them where they were.
  struct Chunk {
    float t0 = -99, t[3] = {0, 0, 0}, life = 0, s = 1, w = 0, yaw = 0;
    vec3 p[3], v[2], ax, col;
    int kind = 0, legs = 0;
  };
  static const int CHUNKS = 260;
  std::vector<Chunk> chunk;
  std::deque<Chunk> wait;
  long flown = 0;
  void toss(vec3 p, vec3 v, int kind, float s, vec3 col, float life = 55) {
    if (len2(p - hero.p) < 80 * 80 && (s > .5f || kind != Arms::BRICK) && debris.brick(kind, p, v, s, col, life * r.r(.8f, 1.2f))) return;  // near enough to be felt
    if (wait.size() > 90) return;
    Chunk c;
    c.t0 = gTime;
    c.p[0] = p;
    c.v[0] = v;
    c.kind = kind;
    c.s = s;
    c.col = col;
    c.life = life * r.r(.8f, 1.2f);
    c.w = r.r(4, 15);
    c.ax = r.dir();
    c.yaw = r.r(0, TAU);
    wait.push_back(c);
  }
  void trace(Chunk &c) const {
    for (int k = 0; k < 2; k++) {
      const float h = .06f;
      vec3 p = c.p[k], v = c.v[k];
      float t = 0;
      bool rest = false;
      for (int i = 0; i < 46; i++) {
        const vec3 q = p + v * h - vec3{0, 4.9f * h * h, 0}, d = q - p;
        const float L = std::max(.001f, len(d)), s = W.ray(p, d / L, L, true);
        if (s < L) {  // a wall, or a roof on the way down
          t += h * s / L;
          p = p + d * (std::max(0.f, s - .06f) / L);
          v = vec3{-v.x * .22f, std::min(0.f, v.y) * .3f, -v.z * .22f};
          break;
        }
        const Ground g = W.ground(q.x, q.z, p.y + .1f);
        if (g.y > q.y - .03f) {
          const float u = clampf((p.y - g.y) / std::max(.001f, p.y - q.y), 0, 1);
          t += h * u;
          p = p + d * u;
          p.y = g.y;
          rest = k > 0 || v.y > -3.f;
          v = vec3{v.x * .42f, -v.y * .24f, v.z * .42f};
          break;
        }
        p = q;
        v.y -= 9.8f * h;
        t += h;
      }
      c.t[k] = t;
      c.p[k + 1] = p;
      c.legs = k + 1;
      if (rest) return;
      if (k == 0) c.v[1] = v;
    }
  }
  static bool where(const Chunk &c, float t, mat4 &X) {
    if (t < 0 || t > c.life + 2) return false;
    float u = t;
    int k = 0;
    if (k < c.legs - 1 && u > c.t[0]) u -= c.t[0], k = 1;
    const bool lie = u >= c.t[k];
    vec3 p = c.p[k] + c.v[k] * u - vec3{0, 4.9f * u * u, 0};
    if (lie) p = c.p[c.legs];
    const float all = c.t[0] + (c.legs > 1 ? c.t[1] : 0), low = c.kind == Arms::PLANK ? .015f : c.kind == Arms::BRICK ? .03f : .07f;
    const quat spin = qaxis(c.ax, c.w * std::min(t, all)), flat_ = qmul(qaxis({0, 1, 0}, c.yaw), qaxis({0, 0, 1}, c.kind == Arms::LUMP ? .12f : .03f));
    const quat q = qlerp(spin, flat_, smooth(all - .10f, all + .10f, t));
    p.y += low * c.s * (.4f + .6f * smooth(all - .2f, all, t)) - .5f * smooth(c.life, c.life + 2, t);
    X = mTrans(p) * mQuat(q) * mScale(c.s);
    return true;
  }

  // ---- what stays ----
  struct Ember {
    vec3 p, n;
    float t0, last;
  };
  std::vector<Ember> ember;  // holes that smoke for a while
  struct Stump {
    vec3 p;
    float yaw, t0;
    int kind;
  };
  std::vector<Stump> stump;
  struct Groan {
    int tile, src;
    float t0, next;
    vec3 c;
  };
  std::vector<Groan> groan;  // houses that are thinking about it
  float stumpT = 0;
  struct Down : World::Collapse {
    float dust = 0;
    bool hit = false;
  };
  std::vector<Down> down;

  // The colour and stuff of the wall round about p, which may be a pane of glass itself. d: the way one looks at it.
  static Touch masonry(vec3 p, vec3 d) {
    Touch q, best;
    const vec3 u = norm(cross(fabsf(d.y) > .8f ? vec3{1, 0, 0} : vec3{0, 1, 0}, d)), w = cross(d, u);
    best.p = p;
    best.n = -d;
    bool any = false;
    static const vec2 o[] = {{0, 0}, {.9f, 0}, {-.9f, 0}, {0, 1.1f}, {0, -1.1f}, {1.6f, .3f}, {-1.6f, .3f}, {.8f, 1.5f}, {-.8f, -1.5f}};
    for (vec2 k : o) {
      if (!W.touch(p + u * k.x + w * k.y - d * .7f, d, 1.7f, q)) continue;
      if (!any) best.n = q.n, any = true;
      const int s = stuffOf(q.mat);
      if (s != HIT_STONE || q.mat == M_SIGN || q.mat == M_GLOW) continue;
      best.col = q.col;
      best.mat = q.mat;
      return best;
    }
    best.mat=M_CONCRETE;
    best.col={.29f,.33f,.40f};
    return best;
  }
  // Opens a wall. d: the way the blow went. Returns whether anything gave.
  bool open(vec3 p, vec3 n, vec3 d, int sol, float size, int kind, int by) {
    const int src = W.srcOf(sol);
    if(src<0)return false;
    const Solid *shell=W.house(sol);
    if(!shell)return false;
    const int tile=W.sol[sol].tile;
    if(!W.tile[tile]->doom.empty() && World::partOf(*W.tile[tile],src)==World::partOf(*W.tile[tile],W.tile[tile]->doom.front().b.src))return false;
    vec3 surface,face;float sep;
    if(envelope(*shell,p,1.18f,surface,face,sep)&&sep<.48f &&
       (fabsf(n.y)<.8f || (p.y<shell->yb-.55f && p.y>shell->y0+.02f))){
      p=surface;n=face;
      float foot=std::max(shell->y0,terrainY(shell->cx,shell->cz)+CURB);
      p.y=clampf(p.y,foot+std::min(.82f,.46f*size),shell->yb-.70f);
      // A low hit inside the trigger itself can break the adjacent panel.
      if(kept(p)){
        if(kind==HK_SAWN)return false;
        vec3 dx=cross(vec3{0,1,0},n)*(1.23f+size);
        if(!kept(p+dx))p+=dx;
        else if(!kept(p-dx))p-=dx;
      }
    }
    if(kept(p))return false;
    for(const Breach &o:W.hurt)
      if(o.tile==tile&&o.src==src&&len2(o.c-p)<.49f*o.r*o.r&&dot(o.n,n)>.78f)return false;
    const Touch m = masonry(p, d);
    Breach b;
    uint32_t seed=uint32_t(r.f()*4e9f)|1u;
    if(!W.breach(p,n,sol,size,kind,m.col,m.mat,seed,&b)){
      // Impacts exactly on a slab edge are still on the same panel.
      if(kind!=HK_BLAST||fabsf(n.y)>.68f||
         !W.breach(p-vec3{0,.57f,0},n,sol,size,kind,m.col,m.mat,seed,&b))return false;
    }
    const float k = kind == HK_SAWN ? .45f : clampf(b.r / 2.3f, .5f, 1.15f);
    fx.wipe(b.c, b.r * 1.5f);
    fx.wreck(b.c, b.n, m.col, k);
    if (kind == HK_BLAST) fx.wreck(b.c - b.n * .5f, -b.n, m.col, k * .5f);
    const bool plaster = b.in, wood = m.mat == M_WOOD || m.mat == M_PLY;
    const vec3 U = b.U(), V = b.V(), tone = m.col * 1.05f + vec3{.03f, .03f, .03f};
    for (int i = 0, m_ = (int)((kind == HK_SAWN ? 7 : 27) * k); i < m_; i++) {
      const float a = r.r(0, TAU), o = sqrtf(r.f()) * b.half();
      const vec3 e = U * cosf(a) + V * sinf(a);
      const float out = r.chance(.68f) ? 1.f : -.7f;
      const int kd = wood || r.chance(plaster ? .35f : .10f) ? Arms::PLANK : r.chance(.34f) ? Arms::LUMP : r.chance(.5f) ? Arms::BRICK : Arms::STONE;
      const vec3 col = kd == Arms::PLANK ? vec3{.52f, .38f, .23f} * r.r(.5f, 1.1f) : kd == Arms::STONE ? lerpM(tone, vec3{.36f, .34f, .31f}, .75f) * r.r(.65f, 1.1f) : tone * r.r(.6f, 1.15f);
      toss(b.c + e * o + b.n * (out * .25f), b.n * (out * r.r(2.f, kind == HK_SAWN ? 3.f : 12.f)) + e * r.r(.3f, 4.2f) + vec3{0, r.r(-.3f, 4.8f), 0}, kd,
           r.r(.55f, 1.2f) * (kd == Arms::BRICK ? 1.f : .9f), col);
    }
    noiseAt(SX_RUBBLE, b.c, kind == HK_SAWN ? .7f : 1.1f, r.r(.92f, 1.08f));
    if (kind == HK_BLAST && size>1.3f) {
      ember.push_back({b.c - b.n * .3f, b.n, gTime, gTime});
      if (ember.size() > 8) ember.erase(ember.begin());
    }
    gEvents.push(EV_PROP, b.c, 8 * k, -1, by);
    weigh(tile, src, b.c, by);
    return true;
  }
  struct Jolt {
    int tile, s0;
    float k;
  };
  std::vector<Jolt> jolt;  // blows that made no hole of their own, such as a rocket through the hole of the last one
  // Does the house still stand after that?
  void weigh(int tile, int src, vec3 from, int by) {
    const Tile &t = *W.tile[tile];
    const Kit::Part *of = World::partOf(t, src);
    float s = W.strain(t, src);
    if (of && s > 0)
      for (const Jolt &j : jolt)
        if (j.tile == tile && j.s0 == of->s0) s += j.k;
    if (s < .55f || !t.doom.empty()) return;
    const Kit::Part *q = of;
    if (!q || keptIn(q->p, 3.25f)) return;
    vec3 c{0, q->y1 * .5f, 0};
    for (vec2 v : q->p) c += vec3{v.x, 0, v.y} * (1.f / q->p.size());
    const bool goes = s >= 1;
    if (goes) W.fell(tile, src, from, gTime + 1.9f, (uint32_t)(r.f() * 4e9f), by);
    noiseAt(SX_GROAN, c, goes ? 1.2f : .8f, goes ? .85f : 1.1f);
    groan.push_back({tile, src, gTime, gTime, from});
    if (groan.size() > 6) groan.erase(groan.begin());
    if (by == 0 && len(flat(c - hero.p)) < 60) gDash.hint(goes ? "It is coming down. RUN" : "This house will not take much more", goes ? 2.5f : 3.f);
  }

  // A blast at p. n: the surface it went off on (or zero, in the air), d: which way it came, sol: the solid it struck, or -1.
  std::vector<vec3> mine;
  void blast(vec3 p, vec3 n, vec3 d, int sol, int by, float power = 1) {
    mine.push_back(p);
    gEvents.push(EV_EXPLODE, p, power, -1, by);
    fx.explode(p + n * .3f, 1.15f * power);
    noiseAt(SX_BOOM, p, 1.2f, r.r(.84f, .93f));
    cars.blast(p, 11 * power, power, by, -1);
    const int src=W.srcOf(sol),tile=src<0?-1:W.sol[sol].tile;
    const bool direct=src>=0&&open(p,n,d,sol,2.50f*power*r.r(.94f,1.06f),HK_BLAST,by);
    if(!direct&&len(n)>.5f)fx.pock(p,n,1.57f*power,.88f,3);
    const bool other=nearby(p,7.f*power,2.13f*power,by,direct?tile:-1,direct?src:-1);
    if(!direct&&!other)below(p,d,2.1f*power,by);
    pavement(p,power);
    uproot(p,7.3f*power,by);
  }
  // A collision ray hits the structural envelope. Window mullions and
  // light boxes have their own normals, which may face along that wall.
  // Project to the load-bearing face before asking Ruin for a doorway.
  static bool envelope(const Solid &s,vec3 p,float margin,vec3 &at,vec3 &n,float &dist) {
    Poly loop=Ruin::plan(s);
    float best=1e9f;
    const vec2 x{p.x,p.z};
    for(size_t i=0;i<loop.size();++i){
      vec2 a=loop[i],e=loop[(i+1)%loop.size()]-a;
      const float len_=len(e);
      if(len_<1.85f)continue;
      e=e*(1.f/len_);
      float along=dot(x-a,e);
      vec2 q=a+e*clampf(along,0,len_);
      const float delta=len(x-q);
      if(delta>=best)continue;
      best=delta;
      float end=std::min(margin,len_*.48f);
      q=a+e*clampf(along,end,len_-end);
      at={q.x,p.y,q.y};
      n={e.y,0,-e.x};
    }
    dist=best;
    return best<1e8f;
  }

  // Local fatigue accumulates on the same piece of wall. Keep just the
  // most recent groups. Indices of streamed collision fragments can change.
  struct ChipSet {int tile,src;vec3 p;float load,time;};
  std::vector<ChipSet> chips;
  void wallShot(vec3 p,vec3 n,vec3 d,int sol,float punch,int by,int stuff) {
    int src=W.srcOf(sol);
    if(src<0||!W.house(sol))return;
    const int tile=W.sol[sol].tile;
    float load=punch;
    for(size_t i=chips.size();i-->0;){
      ChipSet &c=chips[i];
      if(gTime-c.time>35.f || gTime<c.time){chips[i]=chips.back();chips.pop_back();continue;}
      if(c.tile!=tile || c.src!=src || len2(p-c.p)>1.05f)continue;
      load+=c.load;
      chips[i]=chips.back();chips.pop_back();
      break;
    }
    const float limit=stuff==HIT_GLASS?1.95f:stuff==HIT_WOOD?2.45f:3.85f;
    if(load<limit) {
      if(chips.size()>=96)chips.erase(chips.begin());
      chips.push_back({tile,src,p,load,gTime});
      return;
    }
    float radius=punch>=3.8f?1.24f:stuff==HIT_GLASS?1.02f:.82f;
    if(open(p,n,d,sol,radius,HK_BLAST,by)){
      if(stuff==HIT_GLASS)fx.shards(p,n*2.7f,21);
      else fx.dust(p,n*1.6f,.35f);
    }
  }

  void shock(int tile,int src,vec3 p,float power,int by) {
    if(tile<0||src<0)return;
    const auto *q=World::partOf(*W.tile[tile],src);
    if(!q||!W.tile[tile]->doom.empty()||W.strain(*W.tile[tile],src)<=0)return;
    jolt.push_back({tile,q->s0,.42f*power});
    if(jolt.size()>48)jolt.erase(jolt.begin());
    weigh(tile,src,p,by);
  }

  // Resolve the pressure wave against each exposed shell, not a few
  // compass rays. A lamp or the car that exploded mustn't shield the wall.
  // Store original indices only. Opening a wall replaces the fragment list.
  bool nearby(vec3 p,float reach,float size,int by,int skipTile=-1,int skipSrc=-1) {
    struct Side {int tile,src; vec3 at,n;float dist;};
    std::vector<Side> sides;
    for(int id:W.list(p,reach)){
      const Solid *s=W.house(id);
      if(!s||p.y<s->y0-1.6f||p.y>s->yb+1.6f)continue;
      int tile=W.sol[id].tile,src=W.srcOf(id);
      if(tile==skipTile&&src==skipSrc)continue;
      bool had=false;
      for(auto &q:sides)if(tile==q.tile&&src==q.src){had=true;break;}
      if(had)continue;
      vec3 at,n;float dist;
      if(!envelope(*s,p,1.35f,at,n,dist)||dist>reach)continue;
      at.y=clampf(p.y+.55f,std::max(s->y0,terrainY(s->cx,s->cz)+CURB)+1.15f,s->yb-.65f);
      if(len2(at-p)>(reach+.3f)*(reach+.3f))continue;
      sides.push_back({tile,src,at,n,dist});
    }
    std::sort(sides.begin(),sides.end(),[](const Side &a,const Side &b){return a.dist<b.dist;});
    int count=0;
    for(auto &q:sides){
      if(count>=3)break;
      int sol=W.tile[q.tile]->sol0+q.src;
      const float k=1.f-.57f*smooth(1.f,reach,q.dist);
      if(open(q.at,q.n,-q.n,sol,size*k,HK_BLAST,by))count++;
      else shock(q.tile,q.src,q.at,k,by);
    }
    return count>0;
  }
  void pavement(vec3 p,float power) {
    Ground g=W.ground(p.x,p.z,p.y+.5f);
    if(g.y<waterY(p.x,p.z)||p.y-g.y>2.65f*power)return;
    if(g.id>=0&&(W.house(g.id)||W.sol[g.id].prop>=0))return;
    fractureGround(p,2.45f*power);
    if(p.y-g.y>1.9f*power)return;
    const bool soft=g.surf==SF_GRASS||g.surf==SF_DIRT;
    vec3 out{p.x,g.y+.10f,p.z};
    vec3 col=soft?vec3{.17f,.12f,.08f}:g.surf==SF_ASPHALT?vec3{.105f,.11f,.125f}:vec3{.32f,.31f,.29f};
    fx.wreck(out,g.n,col,.48f*power);
    for(int i=0;i<11;++i){
      vec3 e=yawDir(r.r(0,TAU));
      toss(out+e*r.r(.12f,.67f),e*r.r(1.8f,5.1f)+vec3{0,r.r(3,9),0},Arms::STONE,r.r(.31f,.93f),col*r.r(.75f,1.3f),40);
    }
  }

  // A blast on a roof or an upper floor that struck something which will not give, the parapet or a chimney: what it stands on opens instead, a step or two back
  // along the way it came.
  bool below(vec3 p, vec3 d, float size, int by) {
    const vec3 back = -norm(flat(d) + vec3{1e-4f, 0, 0}), down{0, -1, 0};
    for (float o : {.4f, 1.3f, 2.2f, 3.1f}) {
      int s = -1;
      const vec3 e = p + back * o + vec3{0, .4f, 0};
      const float t = W.ray(e, down, 2.4f, false, &s);
      if (t < 2.39f && s >= 0 && W.house(s) && open(e + down * t, {0, 1, 0}, down, s, size, HK_BLAST, by)) return true;
    }
    return false;
  }
  // Furniture is instanced, while signals, parapets and stalls are baked
  // into a tile. Treat both as one target per object rather than per face.
  static bool streetTarget(const Solid &s) {
    return s.y0<1.e5f && s.tile>=0 && (s.streetKind || (s.prop>=0 && !W.props[s.prop].broken));
  }
  static vec3 streetClosest(const Solid &s,vec3 p) {
    float x=(p.x-s.cx)*s.cs+(p.z-s.cz)*s.sn;
    float z=(p.z-s.cz)*s.cs-(p.x-s.cx)*s.sn;
    if(s.t==SOL_CYL){
      const float k=std::min(1.f,s.hx/std::max(.0001f,sqrtf(x*x+z*z)));
      x*=k;z*=k;
    }else{
      x=clampf(x,-s.hx,s.hx);
      z=clampf(z,-s.hz,s.hz);
    }
    return {s.cx+x*s.cs-z*s.sn,clampf(p.y,s.y0,std::max(s.yb,s.ya)),s.cz+x*s.sn+z*s.cs};
  }
  void fragments(vec3 at,vec3 d,bool stone,bool live,float kick,int by){
    const vec3 col=stone?vec3{.31f,.32f,.34f}:vec3{.145f,.152f,.171f};
    const int count=stone?11:7;
    fx.wreck(at,-d,col,stone?.61f:.34f);
    if(!stone){
      fx.sparks(at,d*kick*.35f,live?22:14);
      if(live)fx.shards(at,d*3.1f,12);
    }
    for(int i=0;i<count;i++){
      const int kind=stone?(i%4?Arms::STONE:Arms::LUMP):(i%3?Arms::PLANK:Arms::STONE);
      vec3 v=d*r.r(.8f,kick)+r.dir()*2.9f+vec3{0,r.r(1.7f,4.9f),0};
      toss(at+r.dir()*.19f,v,kind,r.r(.4f,stone?1.13f:.81f),col*r.r(.64f,1.42f),32);
    }
    noiseAt(stone?SX_RUBBLE:SX_CRASH,at,.78f,r.r(.91f,1.18f));
    gEvents.push(EV_PROP,at,6,-1,by);
  }
  bool streetBreak(int index,vec3 p,vec3 d,float speed,int by) {
    const Solid &s=W.sol[index];
    if(!streetTarget(s))return false;
    d=norm(flat(d)+vec3{.001f,.14f,0});
    if(s.prop>=0){
      const int i=s.prop,kind=W.props[i].kind;
      if(tree(kind))timber(i,d,by);
      else if(PROPS[kind].mass>0){
        // Heavy pieces turn over rather than shooting into orbit.
        float v=speed*clampf(sqrtf(100.f/PROPS[kind].mass),.46f,1.25f);
        topple(i,p,-d,v,d*v,by);
      }else{
        W.breakProp(i);
        fragments(p,d,kind==PR_JERSEY,kind==PR_NEWSSTAND||kind==PR_SHELTER,speed*.62f,by);
      }
      return true;
    }
    if(!W.breakStreet(index))return false;
    const bool stone=s.streetKind==ST_QUAY||s.streetKind==ST_COLUMN||s.streetKind==ST_PLANTER;
    const bool live=s.streetKind==ST_SIGNAL||s.streetKind==ST_POST||s.streetKind==ST_MARKET;
    fragments(p,d,stone,live,speed*.7f,by);
    if(s.streetKind==ST_DOME)fx.shards(s.streetKey+vec3{0,8.9f,0},d*1.6f,27);
    if(live){
      debris.shorted(s.streetKey);
      if(s.streetKind==ST_SIGNAL){
        gOutages.push_back({s.streetKey,37.f,gTime+0.12f,gTime+8.5f});
        if(gOutages.size()>16)gOutages.erase(gOutages.begin());
      }
    }
    return true;
  }
  bool streetShot(vec3 p,vec3 n,vec3 d,int index,float punch,int by) {
    if(index<0||index>=int(W.sol.size())||punch<=0)return false;
    const Solid &s=W.sol[index];
    if(!streetTarget(s))return false;
    const bool prop=s.prop>=0;
    const int kind=prop?W.props[s.prop].kind:s.streetKind;
    const FixtureScar target{prop?W.props[s.prop].p:s.streetKey,prop?(-1-kind):kind};
    // A light housing, glass case or bin is much more vulnerable than a
    // concrete wall. Sustained small-arms fire can still punch through it.
    float limit=prop?
      (tree(kind)?6.f:kind==PR_JERSEY?7.f:kind==PR_HYDRANT?2.f:
       kind==PR_LAMP||kind==PR_SIGNAL?3.f:PROPS[kind].mass==0?4.f:
       clampf(1+PROPS[kind].mass*.016f,1.f,4.5f)):
      (kind==ST_SIGNAL?(p.y>4.f?1.f:3.f):kind==ST_POST?3.f:kind==ST_MARKET?3.f:
       kind==ST_CARGO?10.f:kind==ST_COLUMN?12.f:6.f);
    auto &hits=W.tile[s.tile]->streetWear;
    auto it=std::find_if(hits.begin(),hits.end(),[&](const FixtureScar &q){return q.match(target.p,target.kind);});
    if(it==hits.end()){
      hits.push_back(target);it=hits.end()-1;
    }
    it->wear+=punch;
    if(it->wear+.001f>=limit){
      hits.erase(it);
      return streetBreak(index,p,d,clampf(4.f+punch*1.65f,4,10),by);
    }
    if(s.surf==SF_METAL)fx.sparks(p,n*2.7f,4);
    else if(s.surf==SF_CONCRETE)fx.wreck(p,n,vec3{.28f,.29f,.30f},.12f);
    return true;
  }
  void uproot(vec3 p,float R_,int by) {
    if(R_<=.01f)return;
    std::vector<std::pair<float,int>> hit;
    W.near(p.x,p.z,R_,[&](int i,const Solid &s){
      if(!streetTarget(s))return false;
      const float dist=len(streetClosest(s,p)-p);
      const float reach=s.streetKind==ST_CARGO||s.streetKind==ST_COLUMN?.57f:
        s.streetKind==ST_QUAY||s.streetKind==ST_PLANTER?.69f:1.f;
      if(dist<=R_*reach)hit.push_back({dist,i});
      return false;
    });
    std::sort(hit.begin(),hit.end());
    int n=0;
    for(const auto &q:hit){
      const Solid &s=W.sol[q.second];
      if(!streetTarget(s))continue;
      vec3 at=streetClosest(s,p),v=at-p;
      if(len2(flat(v))<.001f)v=vec3{s.cx-p.x+.02f,0,s.cz-p.z};
      if(streetBreak(q.second,at,v,15.f*(1.f-q.first/R_)+3.f,by)&&++n>=32)break;
    }
  }
  static bool tree(int kind) { return kind >= PR_TREE_A && kind <= PR_TREE_C; }
  void timber(int i, vec3 to,int by=0) {  // a tree goes over
    const Prop q = W.props[i];
    W.breakProp(i);
    const quat face = qaxis({0, 1, 0}, -q.yaw);
    to = norm(flat(to));
    const float h = PROPS[q.kind].h;
    debris.add(q.kind, q.p + vec3{0, .20f, 0}, face, {0, h * .5f, 0}, {.42f, h * .5f, .42f}, 260, to * 1.1f, cross(vec3{0, 1, 0}, to) * .85f, {1, 1, 1}, -1);
    stump.push_back({q.p, q.yaw, gTime, q.kind - PR_TREE_A});
    if (stump.size() > 24) stump.erase(stump.begin());
    noiseAt(SX_SPLINTER, q.p + vec3{0, 1, 0}, 1, .8f);
    fx.burst(q.p + vec3{0, h * .75f, 0}, to * 1.5f, 40, 2.2f, {.42f, .30f, .08f}, 1, .05f, Fx::LEAF, 1.1f, 4);
    gEvents.push(EV_PROP, q.p, 6, i, by);
  }

  // ---- rockets ----
  void launch(vec3 p, vec3 d, int by) {
    Rocket *q = &rk[0];
    for (Rocket &o : rk)
      if (!o.on || o.t > q->t) {
        q = &o;
        if (!o.on) break;
      }
    *q = Rocket();
    q->on = true;
    q->p = q->p0 = p;
    q->v = d * 34.f;
    q->sway = r.r(0, TAU);
    q->by = by;
  }
  void fly(Rocket &q, float dt) {
    q.t += dt;
    const bool lit = q.t > .07f && q.t < 1.7f;
    vec3 f = norm(q.v);
    if (lit) {
      const vec3 u = norm(cross(f, vec3{0, 1, 0})), w = cross(u, f);
      const float a = q.sway + q.t * 13;
      q.v += f * (260 * dt * smooth(112, 70, len(q.v))) + (u * cosf(a) + w * sinf(a)) * (3.4f * dt);
    }
    q.v.y -= (lit ? 1.6f : 7.5f) * dt;
    f = norm(q.v);
    const float L = len(q.v) * dt;
    int sol = -1, car = -1, who = -1;
    float wire;
    float t = W.ray(q.p, f, L, true, &sol, &wire);
    if (const float g = W.sight(q.p, f, t); g < t) t = g, sol = -1;  // the land is in the way
    const float u = carsRay(q.p, f, t, &car, q.t < .12f ? hero.veh : -1);
    if (car >= 0) t = u, sol = -1;
    for (int i = 0; i < NPC_ALL; i++) {
      const auto &n = life.npc[i];
      if (!n.on) continue;
      const vec3 e = n.p + vec3{0, .9f, 0} - q.p;
      const float s = clampf(dot(e, f), 0, t);
      const vec3 o = e - f * s;
      if (len(flat(o)) > .42f || fabsf(o.y) > .95f || s >= t) continue;
      if (q.t < .10f && q.by == DR_PLAYER) {  // too close for the fuse: he is bowled over, and it flies on
        if (n.rag < 0) life.hit(i, n.p + vec3{0, 1.2f, 0}, f * 7.f + vec3{0, 2, 0}, .45f), gEvents.push(EV_PED_HIT, n.p, 6, i, q.by);
        continue;
      }
      t = s, who = i, sol = car = -1;
    }
    if(q.by!=DR_COP && police.trace(q.p,f,t)>=0){who=-2;sol=car=-1;}
    if (wire < L && wire <= t) {
      fx.sparks(q.p + f * wire, f * 6, 14);
      noiseAt(SX_CHIP, q.p + f * wire, .8f, 1.5f);
    }
    fx.contrail(q.p + f * (L * .5f), f, lit);
    q.p += f * t;
    const float floor_ = W.ground(q.p.x, q.p.z, q.p.y + .4f).y, wet = waterY(q.p.x, q.p.z);
    const bool land = q.p.y < floor_ + .04f, drown = q.p.y < wet;
    if (t < L || land || drown || q.t > 4.5f || who == -2) {
      q.on = false;
      if (drown && !land) {
        fx.splash({q.p.x, wet, q.p.z}, 3);
        noiseAt(SX_SPLASH, q.p, 1.1f, .7f);
        cars.blast(q.p, 8, .6f, q.by, -1);
        return;
      }
      vec3 n{0, 0, 0};
      if (sol >= 0) {
        Touch h;
        n = W.touch(q.p - f * .8f, f, 1.6f, h) ? h.n : -f;
      } else if (land)
        n = {0, 1, 0};
      if (car >= 0) cars.explode(car, q.by);
      // Police::shock resolves the explosion once alongside the other EV_EXPLODE effects.
      blast(q.p, n, f, sol, q.by);
    }
  }

  // ---- one tick ----
  static bool in(const Poly &q, vec3 p, float grow) {
    if (World::within(q, {p.x, p.z})) return true;
    for (size_t i = 0; i < q.size() && grow > 0; i++) {
      const vec2 a = q[i], d = q[(i + 1) % q.size()] - a, o = vec2{p.x, p.z};
      if (len(a + d * sat(dot(o - a, d) / std::max(.01f, dot(d, d))) - o) < grow) return true;
    }
    return false;
  }
  void step(float dt) {
    for (const Event &e : gEvents.last)
      if (e.type == EV_EXPLODE) {  // cars and helicopters take a bite out of the nearest wall
        bool own = false;
        for (vec3 &m : mine) own |= len2(m - e.p) < .01f;
        if (own && e.who<0) continue;
        float power=clampf(e.mag,.65f,1.4f);
        if(e.who>=0&&e.who<VEH_MAX&&cars.v[e.who].on&&cars.v[e.who].s().mass>4000)power*=1.22f;
        nearby(e.p,7.7f*power,2.28f*power,e.by);
        pavement(e.p,power);
        uproot(e.p,7.3f*power,e.by);
      }
    mine.clear();
    if (stumpT -= dt; stumpT < 0) {  // the parks department plants a new one when nobody is looking
      stumpT = 1;
      for (size_t i = 0; i < stump.size(); i++) {
        bool grown = false;
        W.near(stump[i].p.x, stump[i].p.z, .4f, [&](int, const Solid &s) { return grown |= s.prop >= 0 && tree(W.props[s.prop].kind) && !W.props[s.prop].broken; });
        if (grown) stump.erase(stump.begin() + (long)i--);
      }
    }
    for (Rocket &q : rk)
      if (q.on) fly(q, dt);
    if (chunk.empty()) chunk.resize(CHUNKS);
    for (int i = 0; i < 4 && !wait.empty(); i++) {
      trace(wait.front());
      chunk[flown++ % CHUNKS] = wait.front();
      wait.pop_front();
    }
    for (Ember &q : ember) {
      const float a = gTime - q.t0;
      if (a < 0 || gTime - q.last < .16f + a * .012f) continue;
      q.last = gTime;
      if (a > 34 || len2(q.p - hero.p) > 140 * 140) continue;
      fx.smoke(q.p + r.dir() * .7f, q.n * r.r(.3f, .9f) + vec3{0, r.r(.7f, 1.5f), 0}, r.r(1.0f, 2.0f), lerpM(.78f, .35f, a / 34), r.r(2.4f, 4.5f));
      if (a < 9 && r.chance(.35f)) fx.fire(q.p + r.dir() * .8f - vec3{0, .5f, 0}, {0, .5f, 0}, r.r(.2f, .5f), .4f);
    }
    for (size_t i = 0; i < groan.size(); i++) {  // mortar trickles down the front
      Groan &g = groan[i];
      if (gTime - g.t0 > 2.4f || gTime < g.t0) {
        groan.erase(groan.begin() + i--);
        continue;
      }
      if (gTime < g.next) continue;
      g.next = gTime + .05f;
      const Kit::Part *q = World::partOf(*W.tile[g.tile], g.src);
      if (!q) continue;
      const size_t e = (size_t)r.i((int)q->p.size());
      const vec2 A = q->p[e], m = A + (q->p[(e + 1) % q->p.size()] - A) * r.f();
      fx.dust({m.x, r.r(CURB + 1, q->y1), m.y}, {0, -1.5f, 0}, .15f);
      if (const float l = len(flat(hero.p - g.c)); l < 40) player_shake = std::max(player_shake, .10f * (1 - l / 40));
    }
    down.erase(std::remove_if(down.begin(), down.end(), [](const Down &q) { return gTime - q.t0 > 5; }), down.end());
    for (auto &f : W.pendingCollapses) {
      gEvents.push(EV_COLLAPSE, f.c, f.r, -1, f.by);
      noiseAt(SX_BOOM, f.c, 1.2f, .55f);
      noiseAt(SX_RUBBLE, f.c + vec3{3, 0, 0}, 1.2f, .62f);
      noiseAt(SX_RUBBLE, f.c - vec3{3, 0, 0}, 1.2f, .8f);
      fx.wipe(f.c + vec3{0, f.h * .5f, 0}, f.r + f.h * .5f);
      down.push_back({std::move(f)});
    }
    W.pendingCollapses.clear();
    for (Down &q : down) crumble(q, dt);
    player_shake = std::max(player_shake, debris.shake);
    debris.shake = 0;
  }
  float player_shake = 0;  // read and emptied by the player
  void crumble(Down &q, float dt) {
    const float a = gTime - q.t0;
    if (a < 0 || a > 5 || q.p.size() < 3) return;
    const vec3 g = q.col * .30f + vec3{.43f, .41f, .38f};
    const float l = len(flat(hero.p - q.c));
    player_shake = std::max(player_shake, .55f * smooth(75, 12, l) * smooth(3.2f, .8f, a));
    // dust: first out of every wall, then rolling out along the street
    for (q.dust += dt * (a < 1.6f ? 105 : 30 * smooth(4.6f, 2, a)); q.dust > 1; q.dust--) {
      const size_t e = (size_t)r.i((int)q.p.size());
      const vec2 A = q.p[e], B = q.p[(e + 1) % q.p.size()], m = A + (B - A) * r.f(), d = norm(B - A);
      const vec3 o{d.y, 0, -d.x};
      const float top = q.h * smooth(1.9f, 0, a);
      if (r.chance(.62f))
        fx.plume(vec3{m.x, CURB + r.r(.3f, 1.8f), m.y} + o * r.r(-1.5f, .5f), o * r.r(4, 13) + vec3{0, r.r(.1f, 1.6f), 0}, g, r.r(2.4f, 4.6f), r.r(3.2f, 8));
      else
        fx.plume(lerpM(vec3{m.x, 0, m.y}, vec3{q.c.x, 0, q.c.z}, r.r(0, .9f)) + vec3{0, CURB + r.r(0, 1) * top + 1, 0}, o * r.r(.5f, 3) + vec3{0, r.r(.5f, 3.5f), 0}, g, r.r(2.8f, 5.2f), r.r(3, 7));
    }
    if (a < 1.2f && r.chance(dt * 16)) {
      const size_t e = (size_t)r.i((int)q.p.size());
      const vec2 A = q.p[e], B = q.p[(e + 1) % q.p.size()], m = A + (B - A) * r.f(), d = norm(B - A);
      const vec3 o{d.y, 0, -d.x};
      toss(vec3{m.x, r.r(3, std::max(4.f, q.h * .6f)), m.y} + o, o * r.r(2, 9) + vec3{0, r.r(-1, 3), 0}, r.chance(.6f) ? Arms::LUMP : Arms::STONE, r.r(.9f, 1.9f), q.col * r.r(.7f, 1.1f));
    }
    if (q.hit || a < .55f) return;
    q.hit = true;  // whoever is under it
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on && in(q.p, life.npc[i].p, 2.5f)) {
        const vec3 e = norm(flat(life.npc[i].p - q.c) + vec3{.01f, 0, 0});
        life.hit(i, life.npc[i].p + vec3{0, 1.4f, 0}, e * 5.f + vec3{0, 2.5f, 0}, .9f, q.by);
      }
    for (auto &c : cars.v)
      if (c.on && in(q.p, c.p, c.s().half.x * .7f)) {
        const bool under = World::within(q.p, {c.p.x, c.p.z});
        cars.hurt(c.id, c.at({0, c.s().cy + c.s().half.y, 0}), {0, -1, 0}, under ? 1.f : .35f, q.by);
        c.v += norm(flat(c.p - q.c) + vec3{.01f, 0, 0}) * 4.f;
        if (under) cars.lift(c.id);
      }
    if (hero.mode != PM_CAR && in(q.p, hero.p, 2)) {
      hero.hurt(World::within(q.p, {hero.p.x, hero.p.z}) ? .75f : .35f);
      buried = q.c;
      bury = true;
    }
  }
  bool bury = false;  // a house has come down on him: read and answered by the player
  vec3 buried;
  void clear() {
    for (Rocket &q : rk) q = Rocket();
    debris.clear();
    ember.clear();
    groan.clear();
    down.clear();
    wait.clear();
    stump.clear();
    chips.clear();
    jolt.clear();
    for (Chunk &c : chunk) c = Chunk();
    mine.clear();
    bury = false;
    player_shake = 0;
    stumpT = 0;
  }

  // ---- the picture ----
  GpuMesh bit[Arms::SHARDS_N], round_, shot, link[2], stub;
  void make() {
    Mesh m;
    MB b(&m);
    auto done = [&](GpuMesh &g) {
      g.upload(m);
      m.clear();
      b.X = mat4();
    };
    for (int k = 0; k < Arms::SHARDS_N; k++) {
      Arms::piece(b, k);
      done(bit[k]);
    }
    Arms::round(b, false);
    done(round_);
    Arms::round(b, true);
    done(shot);
    for (int k = 0; k < 2; k++) {
      Arms::link(b, k);
      done(link[k]);
    }
    Arms::stump(b);
    done(stub);
  }
  void write(Snap &s) const {
    for (int i = 0; i < ROCKET_N; i++)
      if (rk[i].on) s.rocket[i] = {rk[i].p, norm(rk[i].v), rk[i].t};
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (!round_.n) make();
    const vec3 f = norm(v.at - v.eye);
    for (const Chunk &c : chunk) {
      const vec3 d = c.p[c.legs] - v.eye;
      mat4 X;
      if (dot(d, d) > 95 * 95 || (dot(d, f) < -14 && gTime - c.t0 > 4) || !where(c, gTime - c.t0, X)) continue;
      R.inst(&bit[c.kind], X, {c.col.x, c.col.y, c.col.z, -1});  // below zero: dye it whatever it is made of
    }
    for (const Stump &q : stump)
      if (gTime >= q.t0 && len2(q.p - v.eye) < 110 * 110) {
        R.inst(&stub, mAt(q.p, q.yaw));
        if (W.pit[q.kind].n) R.inst(&W.pit[q.kind], mAt(q.p, q.yaw));
      }
    for (const auto &q : s.rocket) {
      if (q.t < 0) continue;
      const vec3 z = norm(projPlane({0, 1, 0}, q.d)), y = cross(z, q.d);
      R.inst(&shot, frame(q.d, y, z, q.p) * mQuat(qaxis({1, 0, 0}, q.t * 11)) * mScale(1.15f));
      if (q.t > .07f && q.t < 1.7f) {
        R.light(q.p - q.d * .9f, vec3{1.f, .62f, .28f} * (9.f + 2 * sinf(q.t * 170)), 15);
        b.X = frame(q.d, y, z, q.p);
        b.st = S({1, .80f, .50f}, M_GLOW, .5f, 1);
        b.cyl({-.36f, 0, 0}, {-.36f - .30f - .08f * sinf(q.t * 131), 0, 0}, .024f, .004f, 8, false);
        b.X = mat4();
      }
    }
  }
};
static Havoc havoc;
static const GpuMesh *rubble(int kind) { return &havoc.bit[std::max(0, std::min(kind, (int)Arms::SHARDS_N - 1))]; }
