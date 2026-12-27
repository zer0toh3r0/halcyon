// ============================================================================
//  17. THINGS TO FIND, PLACES TO GO
//      Pick-ups, lost tapes, stunt jumps, the spray shops, the surplus stall
//      and the safehouse, and the light that marks a spot in the street.
// ============================================================================

struct Keys {
  bool act = false, retry = false, ok = false;
};  // E, T and Return, pressed since the last tick
static Keys gKeys;
static bool near2(vec3 a, vec3 b, float r, float h = 3) { return len2(flat(a - b)) < r * r && fabsf(a.y - b.y) < h; }
static vec3 onLand(vec3 p) {
  p.y = W.ground(p.x, p.z, p.y + .02f).y;
  return p;
}  // p.y comes in as the highest ground to stand on

// ---- a column of light over a ring on the ground, and an arrow that can be seen from far away ----
struct Beacon {
  vec3 p;
  float r;
  vec3 col;
  bool arrow;
};
struct Beacons {
  static constexpr float TAG = 777;
  std::vector<Beacon> list;
  void add(vec3 p, float r, unsigned col, bool arrow = true) { list.push_back({p, r, rgb(col), arrow}); }  // emptied before every tick
  // The light itself is additive, so it goes through the particles: put in for one frame, taken out at the start of the next.
  void clear() const {
    auto &ps = fx.ps;
    ps.erase(std::remove_if(ps.begin(), ps.end(), [](const Particle &p) { return p.rot == TAG; }), ps.end());
  }
  void draw(MB &b, const View &v, float t) const {
    for (auto &q : list) {
      float d = len(q.p - v.eye);
      if (d > 420) continue;
      float beat = .5f + .5f * sinf(t * 3.4f),
            k = sat((d - 1.5f) * .4f) * sat((len(flat(q.p - v.eye)) - q.r * 1.2f - 1) * .4f) *
                lerpM(.14f, 1.f, smooth(q.r * .6f, q.r + 3.5f, len(q.p - hero.p)));  // never in the lens, and only a hint of it around whoever stands in it

      if (d < 118) {
        float H = 5.5f + q.r;
        for (int i = 0; i < 9; i++) {
          float a = TAU * i / 9 + t * .5f;
          vec3 o{cosf(a) * q.r * .8f, 0, sinf(a) * q.r * .8f};
          Particle p{
              q.p + o + vec3{0, H * .5f - .15f, 0}, {0, H * 25, 0}, 1, 1, .10f + q.r * .30f, .1f, q.col * (.75f * k), .18f + .05f * beat, Fx::SPARK, 0, 0, TAG};
          p.s1 = p.s0;
          fx.ps.push_back(p);
        }
      }
      if (d < 160) {
        b.X = mTrans(q.p + vec3{0, .035f, 0});
        b.st = S(q.col, M_GLOW, .5f, .55f + .25f * beat);
        const int N = d < 50 ? 32 : 16;
        float r0 = q.r, r1 = q.r + .09f + .02f * q.r;
        for (int i = 0; i < N; i++) {
          float a = TAU * i / N, c = TAU * (i + 1) / N;
          b.quad({cosf(c) * r0, 0, sinf(c) * r0}, {cosf(c) * r1, 0, sinf(c) * r1}, {cosf(a) * r1, 0, sinf(a) * r1}, {cosf(a) * r0, 0, sinf(a) * r0});
        }
      }
      if (q.arrow) {
        float s = std::max(.34f, d * .011f);
        b.X = mTrans(q.p + vec3{0, 2.6f + s * 2 + .16f * sinf(t * 3), 0}) * mYaw(t * 1.6f);
        b.st = S(q.col, M_GLOW, .5f, .75f);
        for (int i = 0; i < 4; i++) {
          float a = TAU * i / 4, c = TAU * (i + 1) / 4;
          vec3 A{cosf(a) * s, s * .5f, sinf(a) * s}, C{cosf(c) * s, s * .5f, sinf(c) * s};
          uint32_t n = b.vert({0, -s, 0}, norm(A + C), {0, 0});
          b.vert(A, norm(A + C), {0, 0});
          b.vert(C, norm(A + C), {0, 0});
          b.tri(n, n + 1, n + 2);
          uint32_t m = b.vert({0, s * .5f, 0}, {0, 1, 0}, {0, 0});
          b.vert(C, {0, 1, 0}, {0, 0});
          b.vert(A, {0, 1, 0}, {0, 0});
          b.tri(m, m + 1, m + 2);
        }
      }
    }
    b.X = mat4();
  }
};
static Beacons beacons;

// ---- painted signs of our own ----
static vec4 tSpraySign, tSurplus, tTapeLabel, tWanted, tLottSign, tMotors, tWreckers, tCrate;
static void paintPlaces() {
  Kit::paintActivities();
  paintArms();
  under::gunsPaint();
  tSpraySign = gAtlas.add(512, 112, [](Paint &p) {
    p.all(0x14233a);
    for (int i = 0; i < 9; i++) p.disc(i % 3 == 0 ? 0xe8467c : i % 3 == 1 ? 0x2fb8a6 : 0xf5b52a, 24 + i * 58.f, i & 1 ? 26 : 88, 20 + i % 4 * 5.f, -1, .55f);
    p.text("NO QUESTIONS", F_FUTURA, 60, 256, 68, 0xfdf6e0, 480, 0, 0x14233a, 9);
    p.text("AUTO PAINT  *  IN & OUT  *  CASH", F_HELV, 21, 256, 24, 0xf5b52a, 480, 0, 0x14233a, 6);
  });
  tSurplus = gAtlas.add(384, 96, [](Paint &p) {
    p.all(0x3d4a2c);
    p.frame(0xe8dfb8, 5, 3);
    p.text("SAL'S SURPLUS", F_IMPACT, 46, 192, 60, 0xe8dfb8, 350);
    p.text("FELL OFF AN ARMY", F_HELV, 19, 192, 22, 0xe0b84a, 350);
  });
  tTapeLabel = gAtlas.add(128, 48, [](Paint &p) {
    p.all(0xf6f1df);
    p.fill(0xe8467c, 0, 36, 128, 12);
    p.text("SK8 '87", F_MARK, 28, 64, 18, 0x1c2a6a, 118);
  });
  tWanted = gAtlas.add(256, 320, [](Paint &p) {
    p.all(0x2f4a3a);
    p.frame(0x9a7a4a, 7, 14);
    p.text("LORRAINE'S", F_MARK, 34, 128, 282, 0xf6f1df, 220);
    p.text("ADOPTION LIST", F_MARK, 26, 128, 250, 0xf5b52a, 220);
    static const char *l[] = {"a sporty one",          "a long one",      "a loud one",         "something with a siren",
                              "two wheels, big heart", "a van. any van.", "a bus (long story)", "a truck. with a hat."};
    for (int i = 0; i < 8; i++) p.text(l[i], F_MARK, 20, 34, 214 - i * 25.f, 0xe8e6da, 200, -1);
  });
  tMotors = gAtlas.add(192, 256, [](Paint &p) {
    p.all(0xf5c22a);
    p.frame(0x141414, 6, 7);
    p.text("MURRAY'S", F_IMPACT, 40, 96, 206, 0x141414, 164);
    p.text("MOTORS", F_IMPACT, 40, 96, 162, 0x141414, 164);
    p.fill(0xb3141b, 18, 142, 156, 6);
    p.text("ONE OWNER.", F_HELV, 19, 96, 112, 0x141414, 160);
    p.text("SEVERAL NAMES.", F_HELV, 19, 96, 88, 0x141414, 160);
    p.text("no refunds, no returns,", F_MARK, 15, 96, 50, 0xb3141b, 166);
    p.text("no eye contact", F_MARK, 15, 96, 30, 0xb3141b, 166);
  });
  tLottSign = gAtlas.add(320, 128, [](Paint &p) {
    p.all(0xf5c518);
    p.frame(0x141414, 6, 6);
    p.text("LOTT PARKING", F_IMPACT, 52, 160, 84, 0x141414, 296);
    p.text("WE PUT THE LOT IN LOTT", F_HELV, 18, 160, 34, 0xb3141b, 296);
  });
  tWreckers = gAtlas.add(384, 128, [](Paint &p) {
    p.all(0xf5c518);
    for (int i = -1; i < 14; i++) p.poly(0x17181a, {{i * 30.f, 0}, {i * 30.f + 15, 0}, {i * 30.f + 31, 16}, {i * 30.f + 16, 16}});
    p.frame(0x17181a, 4, 4);
    p.text("LOTT DEMOLITION", F_IMPACT, 50, 192, 88, 0x17181a, 360);
    p.text("TODAY A HOUSE, TOMORROW A PARKING LOT", F_HELV, 15, 192, 52, 0xb3141b, 350);
    p.text("crew at lunch. do NOT touch the tools", F_MARK, 15, 192, 31, 0x17181a, 340);
  });
  tCrate = gAtlas.add(256, 64, [](Paint &p) {
    p.text("LOTT DEMO.", F_IMPACT, 30, 128, 42, 0x1b1712, 240);
    p.text("84 MM  *  QTY 4  *  OTHER SIDE UP", F_COND, 13, 128, 15, 0x1b1712, 240);
  });
}

// ---- what lies about ----
enum PickKind { PU_TAPE, PU_FOOD, PU_ARMOR, PU_BAT, PU_PISTOL, PU_SMG, PU_RPG, PU_SAW, PU_BRIBE, PU_CASH, PU_N };
static const unsigned PICK_COL[PU_N] = {0xff5fa2, 0x5fe07a, 0x4aa8ff, 0xffa24a, 0xffa24a, 0xff6a3a, 0xff4a2a, 0xff7a1a, 0xffd84a, 0x7af08a};
struct Pick {
  int kind;
  vec3 p;
  long price;
};  // price 0: free, comes back after a while. p.y: highest ground
// ---- where everything is ----
// y is always the highest ground a thing may stand on: it is put down on whatever lies below that. `placescheck` walks to every one of these.
static const vec3 YARD=HX_Wreckers.p;
static const Pick PICKS[] = {
    {PU_FOOD, HX_Pickup1.p, 0},
    {PU_ARMOR, HX_Pickup2.p, 0},
    {PU_BRIBE, HX_Pickup3.p, 0},
    {PU_BAT, HX_Pickup4.p, 0},
    {PU_BRIBE, HX_Pickup5.p, 0},
    {PU_PISTOL, HX_Pickup6.p, 0},
    {PU_BRIBE, HX_Pickup7.p, 0},
    {PU_ARMOR, HX_Pickup8.p, 0},
    {PU_SMG, HX_Pickup9.p, 0},
    {PU_FOOD, HX_Pickup10.p, 0},
    {PU_BRIBE, HX_Pickup11.p, 0},
    {PU_BRIBE, HX_Pickup12.p, 0},
    {PU_BAT, HX_Pickup13.p, 0},
    {PU_ARMOR, HX_Pickup14.p, 0},
    {PU_BRIBE, HX_Pickup15.p, 0},
    {PU_FOOD, HX_Pickup16.p, 0},
    {PU_PISTOL, HX_Pickup17.p, 0},
    {PU_BRIBE, HX_Pickup18.p, 0},
    {PU_ARMOR, HX_Pickup19.p, 0},
    {PU_BRIBE, HX_Pickup20.p, 0},
    {PU_BRIBE, HX_Pickup21.p, 0},
    {PU_BRIBE, HX_Pickup22.p, 0},
    {PU_BRIBE, HX_Pickup23.p, 0},
    {PU_FOOD, HX_Pickup24.p, 0},
    {PU_SMG, HX_Pickup25.p, 0},
    {PU_BRIBE, HX_Pickup26.p, 0},
    {PU_BRIBE, HX_Pickup27.p, 0},
    {PU_SMG, HX_Surplus.p + vec3{0,.9f,-1.24f}, 1500},
    {PU_BAT, HX_Surplus.p + vec3{0,.9f,-0.76f}, 40},
    {PU_PISTOL, HX_Surplus.p + vec3{0,.9f,-0.28f}, 220},
    {PU_ARMOR, HX_Surplus.p + vec3{0,.9f,0.24f}, 250},
    {PU_SAW, HX_Surplus.p + vec3{0,.9f,0.78f}, 260},
    {PU_RPG, HX_Surplus.p + vec3{0,.9f,1.26f}, 3500},
    {PU_RPG, YARD + vec3{-.72f,.55f,.1f}, 0},
    {PU_SAW, YARD + vec3{.78f,.55f,.1f}, 0},
    {PU_RPG, HX_Cache1.p, 0},
    {PU_SAW, HX_Cache2.p, 0}
};
static const int PICK_N = sizeof PICKS / sizeof *PICKS;

struct Booth {
  const char *name;
  vec3 p;
  float yaw;
};  // yaw: the way its front looks
static const Booth SPRAY[] = {
    {"NO QUESTIONS / RUSTLINE", HX_Paint1.p, HX_Paint1.yaw},
    {"NO QUESTIONS / GLASSWORKS", HX_Paint2.p, HX_Paint2.yaw},
    {"NO QUESTIONS / CINDERFIELDS", HX_Paint3.p, HX_Paint3.yaw}
};
static const int SPRAY_N=3;
static const Booth STALL[] = {
    {"SAL'S SURPLUS", HX_Surplus.p, HX_Surplus.yaw}
};
static const Booth SAFE{"HOME", HX_Safe.p, HX_Safe.yaw}, WANTED{"ADOPTION LIST", HX_Wanted.p, HX_Wanted.yaw}, MOTORS{"MURRAY'S MOTORS", HX_Motors.p, HX_Motors.yaw};

// Sixty tapes of the skate video Mina shot all summer.
static const vec3 TAPES[] = {
    HX_Tape1.p,
    HX_Tape2.p,
    HX_Tape3.p,
    HX_Tape4.p,
    HX_Tape5.p,
    HX_Tape6.p,
    HX_Tape7.p,
    HX_Tape8.p,
    HX_Tape9.p,
    HX_Tape10.p,
    HX_Tape11.p,
    HX_Tape12.p,
    HX_Tape13.p,
    HX_Tape14.p,
    HX_Tape15.p,
    HX_Tape16.p,
    HX_Tape17.p,
    HX_Tape18.p,
    HX_Tape19.p,
    HX_Tape20.p,
    HX_Tape21.p,
    HX_Tape22.p,
    HX_Tape23.p,
    HX_Tape24.p,
    HX_Tape25.p,
    HX_Tape26.p,
    HX_Tape27.p,
    HX_Tape28.p,
    HX_Tape29.p,
    HX_Tape30.p,
    HX_Tape31.p,
    HX_Tape32.p,
    HX_Tape33.p,
    HX_Tape34.p,
    HX_Tape35.p,
    HX_Tape36.p,
    HX_Tape37.p,
    HX_Tape38.p,
    HX_Tape39.p,
    HX_Tape40.p,
    HX_Tape41.p,
    HX_Tape42.p,
    HX_Tape43.p,
    HX_Tape44.p,
    HX_Tape45.p,
    HX_Tape46.p,
    HX_Tape47.p,
    HX_Tape48.p,
    HX_Tape49.p,
    HX_Tape50.p,
    HX_Tape51.p,
    HX_Tape52.p,
    HX_Tape53.p,
    HX_Tape54.p,
    HX_Tape55.p,
    HX_Tape56.p,
    HX_Tape57.p,
    HX_Tape58.p,
    HX_Tape59.p,
    HX_Tape60.p
};
static const int TAPE_N = sizeof TAPES / sizeof *TAPES;

// Plywood ramps somebody left where the ground ends, all of one size: p on the ground under the middle, yaw the way up.
static const vec3 RAMP_SIZE{5.5f, 2.3f, 3};  // half length, height at the lip, half width
static const struct Plywood {
  vec3 p;
  float yaw;
} RAMPS[] = {
    {HX_Launch0.p, 0},
    {HX_Launch1.p, 0},
    {HX_Launch2.p, 0},
    {HX_Launch3.p, 0},
    {HX_Launch4.p, 0},
    {HX_Launch5.p, 0},
    {HX_Launch6.p, 0},
    {HX_Launch7.p, 0}
};

// Unique jumps: take-off within r of p while heading along yaw; d: metres to fly. wet: coming down in the river counts.
struct Jump {
  const char *name;
  vec3 p;
  float r, yaw, d;
  bool wet;
};
static const Jump JUMPS[] = {
    {"HARP GAP", HX_BikeLip.p, 14, HX_BikeLip.yaw, 40, false},
    {"ROOF SIGNAL", HX_Lip8.p, 12, HX_Lip8.yaw, 20, false},
    {"THE MAIL RUN", HX_Lip9.p, 14, HX_Lip9.yaw, 14, false},
    {"UNFINISHED BUSINESS", HX_Lip10.p, 10, HX_Lip10.yaw, 14, false},
    {"TERRACE LEAP", HX_Lip11.p, 13, HX_Lip11.yaw, 15, false},
    {"WHALE ROCK", HX_Lip12.p, 9, HX_Lip12.yaw, 12, false},
    {"CATAPULT", HX_DeckLip.p, 16, HX_DeckLip.yaw, 40, true},
    {"TERMINAL SPEED", HX_Lip13.p, 10, HX_Lip13.yaw, 22, true},
    {"DEAD END FLYOVER", HX_Lip14.p, 10, HX_Lip14.yaw, 30, false},
    {"DENTIST'S RUN", HX_Cliff.p, 14, HX_Cliff.yaw, 45, true},
    {"EXPORT QUALITY", HX_Lip0.p, 8, HX_Lip0.yaw, 14, true},
    {"END OF THE ROAD", HX_Lip1.p, 8, HX_Lip1.yaw, 14, true},
    {"LOOKOUT BELOW", HX_Lip2.p, 8, HX_Lip2.yaw, 40, true},
    {"TIDAL SHIFT", HX_Lip3.p, 9, HX_Lip3.yaw, 14, true},
    {"SHORT PIER, LONG DRIVE", HX_Lip4.p, 8, HX_Lip4.yaw, 14, true},
    {"SLAG LEAP", HX_Lip5.p, 8, HX_Lip5.yaw, 40, false},
    {"DUCK, DUCK, DEX", HX_Lip6.p, 8, HX_Lip6.yaw, 14, true},
    {"PICNIC TABLE", HX_Funbox0.p, 3, HX_Funbox0.yaw, 4.5f, false},
    {"CINDER FUNBOX", HX_Funbox1.p, 3, HX_Funbox1.yaw, 5, false},
    {"EIGHT CARS, ONE DEX", HX_Lip7.p, 8, HX_Lip7.yaw, 19, false}
};
static const int JUMP_N = sizeof JUMPS / sizeof *JUMPS;

struct Places {
  GpuMesh mesh[PU_N], booth, door, stall, board, easel, ramp, crew;
  float back[PICK_N] = {};
  bool tape[TAPE_N] = {};
  int tapes = 0;
  bool jump[JUMP_N] = {};
  int jumps = 0;
  float clock = 0;
  struct Coin {
    vec3 p, v;
    long amt;
    float t;
  };
  std::vector<Coin> coins;
  Rng r{1977};
  // the spray shop at work, and the dip to black that hides what must not be seen
  int spray = -1;
  float sprayT = 0;
  uint32_t sprayed = 0;
  bool freebie = false;
  float dipT = -1;
  std::function<void()> dipDo;
  long spent = 0, earned = 0;
  int hues = 0, paintOrder = 0;
  // the jump he is in the middle of
  int fly = -1;
  float airT = 0, landT = -1;
  vec3 from, camAt;
  bool camOn = false;
  float flyD = 0, flyTop = 0;
  long fly0 = 0;
  bool wasUp = false;
  int flyVeh = -1;
  // breaking things for money
  float rageT = 0;
  int rage = 0;
  long rageSum = 0;

  static void solid(vec3 c, vec3 h, float yaw, bool ramp = false) {
    Kit k;
    if (ramp)
      k.solid(SOL_WEDGE, c, h, yaw, c.y - 1.5f, c.y, c.y + h.y, SF_WOOD);
    else
      k.solid(SOL_BOX, c, h, yaw, c.y - h.y, c.y + h.y, c.y + h.y, SF_CONCRETE);
    int i = W.sSol.take(1);
    if (W.sSol.top > (int)W.sol.size()) W.sol.resize(W.sSol.top);
    W.mark.resize(W.sol.size(), 0);
    W.sol[i] = k.sol[0];
    vec2 q = k.sol[0].reach();
    for (int b = World::cz(c.z - q.y - 1.3f); b <= World::cz(c.z + q.y + 1.3f); b++)
      for (int a = World::cx(c.x - q.x - 1.3f); a <= World::cx(c.x + q.x + 1.3f); a++) W.cell[b * World::GX + a].push_back(i);
  }

  void init() {
    for (auto &s : SPRAY) {
      quat q = qaxis({0, 1, 0}, -s.yaw);
      auto wall = [&](vec3 c, vec3 h) { solid(s.p + qrot(q, c), h, s.yaw); };
      wall({0, 1.7f, -2.75f}, {4.4f, 1.7f, .12f});
      wall({0, 1.7f, 2.75f}, {4.4f, 1.7f, .12f});
      wall({-4.4f, 1.7f, 0}, {.12f, 1.7f, 2.87f});
      wall({0, 3.5f, 0}, {4.6f, .10f, 3});
    }
    for (auto &s : STALL) solid(s.p + vec3{0, .45f, 0}, {1.5f, .45f, .4f}, s.yaw - PI / 2);
    solid(YARD + vec3{0, .27f, 0}, {1.42f, .27f, .42f}, 0);
    solid(WANTED.p + vec3{0, 1.1f, 0}, {.08f, 1.1f, .9f}, WANTED.yaw);
    for (auto &q : RAMPS) solid(q.p, RAMP_SIZE, q.yaw, true);
    makePicks();
    makeBooth();
    makeStall();
    makeRamp();
  }
  void makePicks() {
    Mesh m;
    MB b(&m);
    auto done = [&](int k) {
      mesh[k].upload(m);
      m.clear();
      b.X = mat4();
    };
    b.st = S(0x17181c, M_PLAIN, .45f);
    b.roundBox({0, 0, 0}, {.19f, .105f, .026f}, .008f);
    b.st = S(0xffffff, M_SIGN, .6f, .1f, 1);
    b.quadUV({-.15f, .03f, .0275f}, {.15f, .03f, .0275f}, {.15f, .09f, .0275f}, {-.15f, .09f, .0275f}, tTapeLabel);
    b.quadUV({.15f, .03f, -.0275f}, {-.15f, .03f, -.0275f}, {-.15f, .09f, -.0275f}, {.15f, .09f, -.0275f}, tTapeLabel);
    for (float x : {-.075f, .075f})
      for (float z : {-1.f, 1.f}) {
        b.st = S(0xe9e6dd, M_PLAIN, .5f);
        b.cyl({x, -.03f, z * .022f}, {x, -.03f, z * .0285f}, .036f, .036f, 14);
        b.st = S(0x2a2c32, M_PLAIN, .5f);
        b.cyl({x, -.03f, z * .024f}, {x, -.03f, z * .030f}, .016f, .016f, 6);
      }
    done(PU_TAPE);
    b.st = S(0xd99a4e, M_PLAIN, .6f);
    for (float z : {-.04f, .04f}) {
      b.cyl({-.15f, 0, z}, {.15f, 0, z}, .05f, .05f, 12);
      b.ball({-.15f, 0, z}, {.05f, .05f, .05f}, 10, 6);
      b.ball({.15f, 0, z}, {.05f, .05f, .05f}, 10, 6);
    }
    b.st = S(0xa8402a, M_PLAIN, .35f);
    b.cyl({-.2f, .045f, 0}, {.2f, .045f, 0}, .036f, .036f, 12);
    b.ball({-.2f, .045f, 0}, {.036f, .036f, .036f}, 10, 6);
    b.ball({.2f, .045f, 0}, {.036f, .036f, .036f}, 10, 6);
    b.st = S(0xf5c21a, M_PLAIN, .4f);
    for (int i = 0; i < 9; i++) {
      float x = -.17f + i * .038f, z = i & 1 ? .018f : -.018f;
      b.cyl({x, .083f, z}, {x + .038f, .083f, -z}, .009f, .009f, 6);
    }
    done(PU_FOOD);
    b.st = S(0x1f3558, M_CLOTH, .9f);
    b.roundBox({0, 0, 0}, {.20f, .19f, .10f}, .05f);
    for (float x : {-.13f, .13f}) b.roundBox({x, .22f, 0}, {.05f, .07f, .09f}, .03f);
    b.st = S(0x2b4a78, M_CLOTH, .9f);
    for (float y : {-.10f, .02f})
      for (float z : {-1.f, 1.f}) b.roundBox({0, y, z * .10f}, {.16f, .045f, .015f}, .012f);
    b.st = S(0xe8e4d4, M_PLAIN, .5f);
    b.box({0, .12f, .104f}, {.07f, .022f, .004f});
    b.box({0, .12f, -.104f}, {.07f, .022f, .004f});
    done(PU_ARMOR);
    b.st = S(0xf5c22a, M_METAL, .28f, .12f, .8f);
    {
      vec3 c[10];
      for (int i = 0; i < 10; i++) {
        float a = PI / 2 + TAU * i / 10, q = i & 1 ? .10f : .23f;
        c[i] = {cosf(a) * q, sinf(a) * q, 0};
      }
      for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 10; i++) {
          vec3 A = c[i], B = c[(i + 1) % 10], O{0, 0, s * .06f};
          if (s < 0) std::swap(A, B);
          vec3 n = norm(cross(A - O, B - O));
          uint32_t k = b.vert(O, n, {0, 0});
          b.vert(A, n, {0, 0});
          b.vert(B, n, {0, 0});
          b.tri(k, k + 1, k + 2);
        }
    }
    done(PU_BRIBE);
    b.st = S(0x4f8a56, M_PLAIN, .7f);
    b.roundBox({0, 0, 0}, {.12f, .035f, .055f}, .006f);
    b.st = S(0x9cc79a, M_PLAIN, .7f);
    b.box({0, .0355f, 0}, {.10f, .002f, .040f});
    b.st = S(0xe8dcb0, M_PLAIN, .7f);
    b.box({0, 0, 0}, {.022f, .038f, .058f});
    done(PU_CASH);
  }
  // Sheets of plywood on scaffold tubes; the skirt goes on into the ground, which is not level everywhere.
  void makeRamp() {
    Mesh m;
    MB b(&m);
    const float L = RAMP_SIZE.x, H = RAMP_SIZE.y, w = RAMP_SIZE.z;
    auto P = [&](float x, float z, float d = 0) { return vec3{x, H * (x + L) / (2 * L) + d, z}; };
    Rng q(47);
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 2; j++) {
        float x0 = -L + i * L * .5f, x1 = x0 + L * .5f - .02f, z0 = j ? .01f : -w, z1 = j ? w : -.01f;
        float k = q.r(.86f, 1.08f);
        b.st = S(rgb(0xc49a62) * k, M_PLY, .55f);
        b.quad(P(x0, z1, .012f), P(x1, z1, .012f), P(x1, z0, .012f), P(x0, z0, .012f));
      }
    b.st = S(0xf2ead6, M_PAINT, .6f);
    for (float x : {-2.2f, .1f, 2.4f})
      for (float s : {-1.f, 1.f}) {
        vec3 a = P(x + .9f, 0, .02f), c = P(x + 1.5f, 0, .02f), e = P(x, s * 1.5f, .02f), f = P(x + .6f, s * 1.5f, .02f);
        if (s > 0)
          b.quad(e, f, c, a);
        else
          b.quad(a, c, f, e);
      }
    b.st = S(0xe8501a, M_PAINT, .5f);
    b.quad(P(L - .35f, w, .022f), P(L, w, .022f), P(L, -w, .022f), P(L - .35f, -w, .022f));
    b.quad({L, 0, w}, {L, 0, -w}, {L, H, -w}, {L, H, w});
    b.st = S(0x7c5c38, M_WOOD, .8f);
    b.quad({L, -1.5f, w}, {L, -1.5f, -w}, {L, 0, -w}, {L, 0, w});
    for (float s : {-1.f, 1.f}) {
      vec3 a{-L, -1.5f, w * s}, c{L, -1.5f, w * s}, d = P(L, w * s), e = P(-L, w * s);
      if (s > 0)
        b.quad(a, c, d, e);
      else
        b.quad(c, a, e, d);
      for (float x : {-1.5f, 1.8f, 4.9f}) {
        b.st = S(0xb8bcc0, M_METAL, .35f, 0, .9f);
        b.cyl({x, -1.5f, (w + .08f) * s}, P(x, (w + .08f) * s, -.03f), .045f, .045f, 7, false);
      }
      b.cyl({-L + .4f, .06f, (w + .08f) * s}, {L, .3f, (w + .08f) * s}, .035f, .035f, 6, false);
      b.st = S(0x7c5c38, M_WOOD, .8f);
    }
    ramp.upload(m);
  }
  void makeBooth() {
    Mesh m;
    MB b(&m);
    Finish tin = S(0x8f9aa0, M_CORRUGATE, .6f, 0, .4f), teal = S(0x2f8f86, M_CORRUGATE, .55f), post = S(0xd8d2c0, M_PAINT, .6f),
           dark = S(0x2a2d32, M_METAL, .5f);
    for (float z : {-1.f, 1.f}) {
      b.st = teal;
      b.box({0, 1.75f, z * 2.75f}, {4.4f, 1.75f, .10f});
      b.st = post;
      b.box({4.42f, 1.75f, z * 2.75f}, {.14f, 1.78f, .20f});
      b.st = S(0xf5b52a, M_PAINT, .6f);
      b.box({4.60f, .45f, z * 2.72f}, {.10f, .45f, .10f});
    }
    b.st = teal;
    b.box({-4.4f, 1.75f, 0}, {.10f, 1.75f, 2.85f});
    b.st = tin;
    b.box({0, 3.52f, 0}, {4.65f, .08f, 3.05f});
    b.st = post;
    b.box({4.42f, 3.15f, 0}, {.14f, .30f, 2.9f});
    b.st = S(0x55585c, M_SIDEWALK, .95f);
    b.box({0, .01f, 0}, {4.4f, .012f, 2.7f}, 4);
    b.st = dark;
    b.box({4.36f, 4.10f, 0}, {.07f, .62f, 2.84f});
    b.st = S(0xffffff, M_SIGN, .55f, .30f, 1);
    b.quadUV({4.44f, 3.52f, 2.8f}, {4.44f, 3.52f, -2.8f}, {4.44f, 4.70f, -2.8f}, {4.44f, 4.70f, 2.8f}, tSpraySign);
    static const unsigned drip[] = {0xe8467c, 0xf5b52a, 0x2fb8a6, 0x4a68d8, 0xf0641a, 0x9ad84a};
    Rng q(5);
    for (int i = 0; i < 26; i++) {
      b.st = S(drip[i % 6], M_PAINT, .7f);
      float x = q.r(-4, 3.9f), y = q.r(.4f, 2.8f), s = q.r(.10f, .5f);
      int side = i % 3;
      if (side == 2) {
        float z = q.r(-2.4f, 2.4f);
        b.quad({-4.29f, y, z + s}, {-4.29f, y, z - s}, {-4.29f, y + s, z - s * .7f}, {-4.29f, y + s, z + s * .7f});
      } else {
        float z = side ? -2.64f : 2.64f, e = side ? 1.f : -1.f;
        b.quad({x - s * e, y, z}, {x + s * e, y, z}, {x + s * .7f * e, y + s * .8f, z}, {x - s * .7f * e, y + s * .8f, z});
      }
    }
    b.st = S(0xfff4d8, M_GLOW, .5f, .8f);
    for (float x : {-2.4f, 1.6f})
      for (float z : {-1.8f, 1.8f}) b.box({x, 3.40f, z}, {.7f, .03f, .07f});
    for (int i = 0; i < 8; i++) {
      b.st = S(drip[i % 6], M_METAL, .4f, 0, .3f);
      float x = -4.0f + i * .28f, z = i & 1 ? 2.45f : 2.28f;
      b.cyl({x, .02f, z}, {x, .32f, z}, .11f, .11f, 10);
    }
    booth.upload(m);
    m.clear();
    b.st = S(0xb8bcc0, M_CORRUGATE, .5f, 0, .3f);
    b.box({4.30f, 1.45f, 0}, {.03f, 1.45f, 2.62f});
    door.upload(m);
  }
  void makeStall() {
    Mesh m;
    MB b(&m);
    b.st = S(0x4a5a34, M_CLOTH, .95f);
    b.box({0, .86f, 0}, {1.5f, .03f, .42f});
    b.box({0, .5f, .43f}, {1.5f, .36f, .01f});
    b.st = S(0x6a6e74, M_METAL, .5f);
    for (float x : {-1.4f, 1.4f})
      for (float z : {-.36f, .36f}) b.cyl({x, 0, z}, {x, 2.5f, z}, .025f, .025f, 8);
    b.st = S(0x3d4a2c, M_CLOTH, .9f);
    b.quad({-1.7f, 2.42f, .8f}, {1.7f, 2.42f, .8f}, {1.7f, 2.72f, -.5f}, {-1.7f, 2.72f, -.5f});
    b.quad({-1.7f, 2.70f, -.5f}, {1.7f, 2.70f, -.5f}, {1.7f, 2.40f, .8f}, {-1.7f, 2.40f, .8f});
    b.st = S(0xffffff, M_SIGN, .6f, .12f, 1);
    b.quadUV({-1.3f, 1.98f, .42f}, {1.3f, 1.98f, .42f}, {1.3f, 2.44f, .42f}, {-1.3f, 2.44f, .42f}, tSurplus);
    b.quadUV({1.3f, 1.98f, .40f}, {-1.3f, 1.98f, .40f}, {-1.3f, 2.44f, .40f}, {1.3f, 2.44f, .40f}, tSurplus);
    b.st = S(0x5a4a2c, M_WOOD, .9f);
    for (int i = 0; i < 3; i++) b.box({-1.0f + i * .9f, .25f, -.75f}, {.36f, .25f, .24f});
    stall.upload(m);
    m.clear();
    b.st = S(0x6a4a2c, M_WOOD, .85f);
    for (float z : {-.92f, .92f}) b.box({0, 1.15f, z}, {.05f, 1.15f, .05f});
    b.box({-.03f, 1.55f, 0}, {.03f, .82f, .88f});
    b.st = S(0xffffff, M_SIGN, .8f, .10f, 1);
    b.quadUV({.005f, .76f, .82f}, {.005f, .76f, -.82f}, {.005f, 2.34f, -.82f}, {.005f, 2.34f, .82f}, tWanted);
    board.upload(m);
    m.clear();
    for (float s : {-1.f, 1.f}) {
      b.X = mYaw(s < 0 ? PI : 0) * mTrans({.26f, 0, 0}) * mQuat(qaxis({0, 0, 1}, .22f));
      b.st = S(0x5a4632, M_WOOD, .85f);
      b.box({-.012f, .58f, 0}, {.012f, .60f, .43f});
      b.st = S(0xffffff, M_SIGN, .7f, .06f, 1);
      b.quadUV({.003f, .10f, .40f}, {.003f, .10f, -.40f}, {.003f, 1.15f, -.40f}, {.003f, 1.15f, .40f}, tMotors);
    }
    b.X = mat4();
    easel.upload(m);  // a sandwich board on the sidewalk
    m.clear();
    makeCrew(b);
    crew.upload(m);
  }
  // The wreckers' pallet: two crates to lay the tools on, fuel, a hard hat, and a sign that explains the neighbourhood.
  static void makeCrew(MB &b) {
    Rng q(61);
    auto plank = [&](vec3 c, vec3 h, unsigned col = 0xa8824e) {
      b.st = S(rgb(col) * q.r(.78f, 1.10f), M_WOOD, .85f);
      b.box(c, h);
    };
    for (float z : {-.38f, 0.f, .38f}) plank({0, .06f, z}, {1.42f, .045f, .045f}, 0x8a6a40);
    for (int i = 0; i < 15; i++) plank({-1.35f + i * .193f, .118f, 0}, {.075f, .012f, .43f}, 0x9a7848);
    for (float s : {-1.f, 1.f}) {
      const float x = s * .70f, w = .64f, d = .37f;
      for (int k = 0; k < 3; k++)
        for (float z : {-1.f, 1.f}) plank({x, .20f + k * .118f, z * d}, {w, .054f, .012f});
      for (int k = 0; k < 3; k++)
        for (float e : {-1.f, 1.f}) plank({x + e * w, .20f + k * .118f, 0}, {.012f, .054f, d - .012f});
      for (float e : {-1.f, 1.f})
        for (float z : {-1.f, 1.f}) plank({x + e * (w - .06f), .32f, z * (d + .021f)}, {.035f, .18f, .010f}, 0x7c5c36);
      for (int k = 0; k < 6; k++) plank({x, .515f, -.325f + k * .13f}, {w + .02f, .012f, .062f});
      b.st = S(0x2a2c30, M_METAL, .5f, 0, .6f);
      for (float e : {-.34f, .34f}) {  // steel strapping
        b.box({x + e, .5285f, 0}, {.012f, .0015f, d + .035f});
        for (float z : {-1.f, 1.f}) b.box({x + e, .33f, z * (d + .0135f)}, {.012f, .20f, .0015f});
      }
      b.st = S(0xffffff, M_SIGN, .8f);
      b.quadUV({x - .27f, .22f, d + .0150f}, {x + .27f, .22f, d + .0150f}, {x + .27f, .42f, d + .0150f}, {x - .27f, .42f, d + .0150f}, tCrate);
    }
    // a jerry can and a hard hat between them
    b.st = S(0xb8281c, M_PLAIN, .38f);
    b.roundBox({1.62f, .19f, .16f}, {.085f, .19f, .15f}, .03f);
    b.st = S(0x8f1d14, M_PLAIN, .45f);
    for (float a : {-1.f, 1.f}) b.cyl(vec3{1.708f, .19f, .16f} - vec3{0, .12f, a * .09f}, vec3{1.708f, .19f, .16f} + vec3{0, .12f, a * .09f}, .009f, .009f, 6);
    for (float z : {.10f, .16f, .22f}) b.cyl({1.55f, .42f, z}, {1.69f, .42f, z}, .011f, .011f, 6);
    b.st = S(0x1c1d20, M_PLAIN, .4f);
    b.cyl({1.62f, .37f, .27f}, {1.62f, .435f, .30f}, .026f, .022f, 10);
    b.st = S(0xf2b21a, M_PLAIN, .30f);
    b.X = mTrans({.02f, .532f, -.16f}) * mYaw(.5f);
    b.ball({0, .02f, 0}, {.135f, .115f, .110f}, 18, 10);
    b.cyl({.02f, .0f, 0}, {.02f, .014f, 0}, .165f, .150f, 22);
    b.box({0, .132f, 0}, {.10f, .008f, .012f});
    b.X = mat4();
    // the sign
    for (float x : {-1.22f, 1.22f}) {
      b.st = S(rgb(0x8a6a40), M_WOOD, .85f);
      b.box({x, 1.15f, -.50f}, {.04f, 1.15f, .04f});
    }
    b.st = S(0x6a5030, M_WOOD, .85f);
    b.box({0, 1.86f, -.445f}, {1.32f, .44f, .014f});
    b.st = S(0xffffff, M_SIGN, .6f, .10f, 1);
    b.quadUV({-1.29f, 1.43f, -.4285f}, {1.29f, 1.43f, -.4285f}, {1.29f, 2.29f, -.4285f}, {-1.29f, 2.29f, -.4285f}, tWreckers);
    // traffic cones at the corners: it is a building site, legally speaking
    for (vec3 c : {vec3{-1.75f, 0, .42f}, vec3{1.95f, 0, .50f}}) {
      b.st = S(0xf06a14, M_PLAIN, .5f);
      b.box(c + vec3{0, .015f, 0}, {.17f, .015f, .17f});
      b.cyl(c + vec3{0, .03f, 0}, c + vec3{0, .3f, 0}, .12f, .068f, 14, false);
      b.cyl(c + vec3{0, .44f, 0}, c + vec3{0, .66f, 0}, .042f, .02f, 14);
      b.st = S(0xf2f0ea, M_PLAIN, .4f);
      b.cyl(c + vec3{0, .3f, 0}, c + vec3{0, .44f, 0}, .068f, .042f, 14, false);
    }
  }

  // ---- money, and what it says about it ----
  void pay(long d, const char *why = nullptr) {
    hero.cash += d;
    earned += d;
    gEvents.push(EV_CASH, hero.p, (float)d, -1, 0);
    snd.play(SX_CASH, .7f);
    if (why) gDash.say("$" + commas(d), why, 0x7af08a, 2.4f);
  }
  bool spend(long d) {
    if (hero.cash < d) {
      gDash.hint(fmt("That is $%s. You have $%s.", commas(d).c_str(), commas(hero.cash).c_str()), 2.5f);
      snd.play(SX_CLICK, .6f, 0, .7f);
      return false;
    }
    hero.cash -= d;
    spent += d;
    snd.play(SX_CASH, .6f);
    return true;
  }
  void dip(std::function<void()> f) {
    if (dipT < 0) {
      dipT = 0;
      dipDo = std::move(f);
    }
  }
  float dark() const { return dipT < 0 ? 0 : dipT < .5f ? smooth(0, .4f, dipT) : 1 - smooth(.55f, 1.05f, dipT); }
  bool busy() const { return spray >= 0 || (dipT >= 0 && dipT < .6f); }  // nobody drives just now

  static void mend(Vehicle &c) {
    c.health = 1;
    c.burn = c.fireT = c.crushT = 0;
    c.broken = c.loose = 0;
    c.dent = -1;
    c.soft = false;
    c.hitT = 9;
    c.boil = c.stuck = 0;
    c.lights &= ~(VL_FIRE | VL_HORN);
    memset(c.d, 0, sizeof c.d);
    memset(c.dv, 0, sizeof c.dv);
    memset(c.set, 0, sizeof c.set);
    memset(c.toe, 0, sizeof c.toe);
  }
  void sprayStep(float dt) {
    static const struct {
      const char *n;
      unsigned c;
    } hue[] = {{"LILAC REGRET", 0xbb9ee8}, {"MUSTARD ALIBI", 0xd8a21a},    {"MINT CONDITION", 0x7ad8b0}, {"PLAUSIBLE BLUE", 0x3a6ad0},
               {"GETAWAY GRAY", 0x8a9096},  {"PURPLE TESTIMONY", 0x7a4ab8}, {"HEARING ORANGE", 0xe8641a}, {"BACHELOR BEIGE", 0xc8b48a},
               {"ROOT BEER", 0x5a2e1c},     {"LAWYER GREEN", 0x1f6a48},    {"REACTOR RED", HONDA_RED}};
    constexpr int ordinary = (int)(sizeof hue / sizeof hue[0]) - 1;
    if (spray < 0) {
      for (int i = 0; i < SPRAY_N; i++) {
        const Booth &s = SPRAY[i];
        if (len2(flat(s.p - hero.p)) > 900) continue;
        vec3 l = qrot(qaxis({0, 1, 0}, s.yaw), hero.p - s.p);
        if (len(flat(s.p - hero.p)) > 9) sprayed = 0;
        if (hero.veh < 0) {
          if (fabsf(l.x) < 5.5f && fabsf(l.z) < 3) gDash.hint("Bring a car in. New color, new plates, no questions: $150", .2f);
          continue;
        }
        Vehicle &c = cars.v[hero.veh];
        bool in = l.x < 2.6f && l.x > -4.2f && fabsf(l.z) < 2.3f && fabsf(l.y) < 2;
        if (!in || sprayed == c.gen || c.s().cls == VC_BICYCLE || c.wrecked) {
          if (in && c.s().cls == VC_BICYCLE) gDash.hint("\"We don't do bicycles. Buy it some stickers.\"", .2f);
          continue;
        }
        if (len(c.v) > 1.2f) {
          c.v *= .985f;
          continue;
        }
        if (c.s().half.x > 3) {
          gDash.hint("\"That does not fit in here, pal. Something smaller.\"", .2f);
          continue;
        }
        if (!freebie) {
          const long price = std::min(150L, hero.cash);
          if (price < 150)
            gDash.talk("NO QUESTIONS", price > 0 ? "A hundred and fifty. You have that much? Fine. I'll take that much." : "No money? No questions.");
          spend(price);
        }
        // Choose once so the mist, the car and the receipt agree.
        paintOrder = freebie ? 0 : honda(c.kind) && r.chance(.5f) ? ordinary : (hues + 1) % ordinary;
        spray = i;
        sprayT = 0;
        snd.play(SX_SHUTTER, .6f);
      }
      return;
    }
    Vehicle &c = cars.v[std::max(0, hero.veh)];
    const Booth &s = SPRAY[spray];
    vec3 f = yawDir(s.yaw);
    float t0 = sprayT;
    sprayT += dt;
    if (hero.veh >= 0) c.v *= .9f;
    if (t0 < .8f && sprayT >= .8f) {
      snd.play(SX_SPRAY, .55f);
      snd.play(SX_BLOWER, .30f);
    }
    if (t0 < 2.55f && sprayT >= 2.55f) snd.play(SX_SHUTTER, .55f, 0, 1.12f);
    if (sprayT > .8f && sprayT < 2.6f && fmodf(sprayT, .24f) < dt) {
      fx.burst(s.p + f * 4.7f + vec3{0, r.r(.1f, .5f), r.r(-1.8f, 1.8f)}, f * .8f, 2, .6f, rgb(hue[paintOrder].c) * .8f, .30f, .5f, Fx::VAPOUR, -.2f,
               1.6f);
    }
    if (t0 < 1.5f && sprayT >= 1.5f && hero.veh >= 0) {
      if (paintOrder == ordinary && !honda(c.kind)) paintOrder = (hues + 1) % ordinary;
      if (paintOrder != ordinary) hues = paintOrder;
      mend(c);
      c.col = rgb(hue[paintOrder].c);
      c.p = s.p + f * -.2f;
      c.p.y = W.ground(c.p.x, c.p.z, c.p.y + .5f).y;
      c.q = qaxis({0, 1, 0}, -s.yaw);
      c.v = c.w = {0, 0, 0};
      c.stolen = false;
      hero.heat = 0;
      mcam.yaw = s.yaw;
    }
    if (sprayT > 3.1f) {
      gDash.say(hue[paintOrder].n, "New paint. New plates. Nobody saw anything.", hue[paintOrder].c, 3);
      snd.play(SX_BELL, .5f);
      sprayed = c.gen;
      spray = -1;
      freebie = false;
    }
  }
  float shutter() const { return spray < 0 ? 0 : smooth(0, .7f, sprayT) - smooth(2.6f, 3.1f, sprayT); }

  // ---- everything that is walked into ----
  void take(int kind) {
    switch (kind) {
      case PU_FOOD:
        hero.hp = std::min(1.f, hero.hp + .4f);
        snd.play(SX_CATCH, .6f, 0, 1.3f);
        break;
      case PU_ARMOR:
        hero.armor = 1;
        snd.play(SX_RELOAD, .6f, 0, .8f);
        break;
      case PU_BRIBE:
        hero.heat = std::max(0.f, ceilf(hero.heat - .01f) - 1);
        snd.play(SX_STAR, .7f, 0, .8f);
        gDash.say("LOOK, SQUIRREL!", "One star forgets you", 0xffd84a, 2);
        break;
      default:
        break;
    }
    const int w = kind >= PU_BAT && kind <= PU_SAW ? kind - PU_BAT + WP_BAT : 0;
    static const int load[WP_N] = {0, 1, 34, 90, 4, 90, 14, 4}, most[WP_N] = {0, 400, 400, 400, 24, 400, 63, 28};  // the saw counts seconds of petrol
    if (w) {
      if (!hero.has[w]) hero.weapon = w;
      hero.has[w] = true;
      hero.ammo[w] = std::min(most[w], hero.ammo[w] + load[w]);
      snd.play(SX_RELOAD, .7f);
    }
  }
  static const char *label(int kind) {
    static const char *n[] = {"Tape", "Hot dog", "Vest", "Bat", "Pistol", "Submachine gun", "Rocket launcher", "Chain saw", "Bribe", "Cash"};
    return n[kind];
  }
  bool full(int kind) const { return kind == PU_FOOD ? hero.hp > .99f : kind == PU_ARMOR ? hero.armor > .99f : kind == PU_BRIBE ? hero.heat <= 0 : false; }
  void step(float dt) {
    clock += dt;
    if (dipT >= 0) {
      float a = dipT;
      dipT += dt;
      if (a < .45f && dipT >= .45f && dipDo) {
        auto f = std::move(dipDo);
        dipDo = nullptr;
        f();
      }
      if (dipT > 1.1f) dipT = -1;
    }
    sprayStep(dt);
    const bool up = !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL;
    const float reach = hero.riding() ? 2.6f : 1.5f;
    int buy = -1;
    for (int i = 0; i < PICK_N; i++)
      if (PICKS[i].price && near2(onLand(PICKS[i].p), hero.p, reach, 2.4f) && (buy < 0 || len2(PICKS[i].p - hero.p) < len2(PICKS[buy].p - hero.p)))
        buy = i;  // of the goods on a table only the nearest is offered
    for (int i = 0; i < PICK_N; i++) {
      back[i] = std::max(0.f, back[i] - dt);
      const Pick &q = PICKS[i];
      if (back[i] > 0 || len2(flat(q.p - hero.p)) > 60 * 60) continue;
      if (q.kind != PU_BRIBE || hero.heat > 0) gDash.blip(q.p, PICK_COL[q.kind], q.kind >= PU_BAT && q.kind <= PU_SAW ? BI_GUN : BI_DOT);
      if (!up || !near2(onLand(q.p), hero.p, reach, 2.4f)) continue;
      if (q.price) {
        if (i == buy && (gDash.tipT <= 0 || gDash.tip.compare(0, 7, "That is")))
          gDash.hint(full(q.kind) ? std::string(label(q.kind)) + (q.kind == PU_FOOD ? ": you are not hungry" : ": you are wearing one")
                                  : fmt("E: %s, $%ld", label(q.kind), q.price),
                     .2f);
        if (i == buy && gKeys.act && !full(q.kind) && spend(q.price)) {
          gKeys.act = false;
          take(q.kind);
          back[i] = 4;
        }
      } else if (!full(q.kind)) {
        take(q.kind);
        back[i] = q.kind == PU_BRIBE ? 180 : 120;
      }
    }
    for (int i = 0; i < TAPE_N; i++)
      if (!tape[i] && len2(flat(TAPES[i] - hero.p)) < 45 * 45) {
        vec3 p = onLand(TAPES[i]);
        if (fabsf(p.y - hero.p.y) < 25) gDash.blip(p, PICK_COL[PU_TAPE], BI_DOT);
        if (up && near2(p, hero.p, reach + .2f, 2.6f)) {
          tape[i] = true;
          tapes++;
          pay(50 + 5 * tapes);
          snd.play(SX_TAPE, .7f, 0, 1.3f);
          gDash.say(fmt("TAPE %d OF %d", tapes, TAPE_N),
                    tapes == TAPE_N ? "That is the whole video. Mina is crying. In a good way."
                    : tapes == 1    ? "Somebody lost the summer's skate video. All sixty reels of it."
                                    : "",
                    0xff5fa2, 3);
          if (tapes % 10 == 0) {
            pay(1000 * (tapes / 10), "Ten more tapes back");
            if (tapes == TAPE_N) pay(20000, "The world premiere");
          }
        }
      }
    for (size_t i = 0; i < coins.size();) {
      Coin &c = coins[i];
      c.t += dt;
      c.v.y -= 9.8f * dt;
      c.p += c.v * dt;
      float g = W.ground(c.p.x, c.p.z, c.p.y + .4f).y + .12f;
      if (c.p.y < g) {
        c.p.y = g;
        c.v = {c.v.x * .4f, c.v.y < -1.5f ? -c.v.y * .35f : 0, c.v.z * .4f};
      }
      bool got = up && c.t > .35f && near2(c.p, hero.p, reach + .3f, 2);
      if (got) {
        hero.cash += c.amt;
        earned += c.amt;
        snd.play(SX_CASH, .35f, 0, 1.4f);
      }
      if (got || c.t > 45) {
        coins[i] = coins.back();
        coins.pop_back();
      } else
        i++;
    }
    for (int i = 0; i < SPRAY_N; i++) gDash.blip(SPRAY[i].p, 0x4aa8ff, BI_SPRAY, false, SPRAY[i].name);
    for (auto &s : STALL) gDash.blip(s.p, 0xffa24a, BI_GUN, false, s.name);
    gDash.blip(SAFE.p, 0x5fe07a, BI_FRIEND, false, SAFE.name);
    if (len2(flat(SAFE.p - hero.p)) < 90 * 90) {
      vec3 p = onLand(SAFE.p);
      beacons.add(p, .7f, 0x5fe07a, false);
      if (up && hero.veh < 0 && near2(p, hero.p, 1.5f)) {
        if (hero.heat > 0)
          gDash.hint("Not with the police behind you. Your landlady has rules.", .2f);
        else {
          gDash.hint("E: go upstairs, sleep six hours", .2f);
          if (gKeys.act) {
            gKeys.act = false;
            dip([] {
              gEnv.hour = Env::later(gEnv.hour,6.f);
              hero.hp = 1;
              gDash.say(fmt("%d:%02d", (int)gEnv.hour % 12 ? (int)gEnv.hour % 12 : 12, (int)(fmodf(gEnv.hour, 1) * 60)) + (gEnv.hour < 12 ? " AM" : " PM"),
                        "You slept. The city did not.", 0x5fe07a, 3);
            });
          }
        }
      }
    }
    if (up && hero.veh < 0 && (hero.hp < .99f || len(flat(hero.v)) < 1)) {
      int near_ = -1;
      for (auto &tl : W.tile)
        if (tl->state == Tile::LIVE && tl->dist(hero.p) < 3)
          for (int i = 0; i < tl->nprop; i++) {
            const Prop &q = W.props[tl->prop0 + i];
            if ((q.kind == PR_HOTDOG || q.kind == PR_CART) && !q.broken && near2(q.p, hero.p, 2.3f, 1.5f)) near_ = i;
          }
      if (near_ >= 0) {
        gDash.hint(full(PU_FOOD) ? "Hot dog: you are not hungry" : "E: hot dog, $3. Breakfast, lunch, first aid.", .2f);
        if (gKeys.act && !full(PU_FOOD) && spend(3)) {
          gKeys.act = false;
          take(PU_FOOD);
        }
      }
    }
    breakage(dt);
    flying(dt);
  }
  // Parking meters and pay phones are full of quarters. Breaking a lot in a short time is an art form.
  void breakage(float dt) {
    rageT = std::max(0.f, rageT - dt);
    if (rageT <= 0 && rage) {
      if (rageSum >= 400) {
        long d = rageSum / 2;
        pay(d, fmt("Property damage, %d pieces", rage).c_str());
      }
      rage = 0;
      rageSum = 0;
    }
    for (auto &e : gEvents.last) {
      if (e.type == EV_PROP && e.who >= 0 && e.who < (int)W.props.size()) {
        const Prop &q = W.props[e.who];
        int k = q.kind;
        bool his = e.by == 0 || len2(flat(e.p - hero.p)) < 100;
        if (!his) continue;
        int n = k == PR_METER                                                        ? 3
                : k == PR_PHONE                                                      ? 4
                : k == PR_NEWSBOX || k == PR_NEWS2 || k == PR_NEWS3 || k == PR_NEWS4 ? 1
                : k == PR_TOLLARM                                                    ? 2
                : k == PR_HOTDOG || k == PR_CART                                     ? 3
                                                                                     : 0;
        for (int i = 0; i < n && coins.size() < 60; i++)
          coins.push_back({q.p + vec3{0, .9f, 0}, vec3{r.r(-1.6f, 1.6f), r.r(2, 4), r.r(-1.6f, 1.6f)}, (long)r.i(6) + (k == PR_PHONE ? 4 : 2), 0});
        rage++;
        rageSum += 15 + 5 * std::min(rage, 20);
        rageT = 6;
      } else if (e.type == EV_WRECKED && e.by == 0) {
        rage++;
        rageSum += 200;
        rageT = 8;
      }
    }
  }
  // ---- the unique jumps ----
  static bool airborne() {
    if (hero.mode == PM_BOARD) return sk8.st == SK_AIR;
    if (!hero.riding() || hero.veh < 0) return false;
    const Vehicle &c = cars.v[hero.veh];
    for (int w = 0; w < 4; w++)
      if (c.contact[w]) return false;
    return hero.p.y > W.ground(hero.p.x, hero.p.z, hero.p.y + .5f).y + .25f;
  }
  void flying(float dt) {
    bool a = airborne();
    if (a && !wasUp && landT < 0) {
      from = hero.p;
      airT = flyTop = 0;
      fly = -1;
      flyVeh = hero.veh;
      fly0 = recd.count;
      vec3 h = flat(hero.v);
      if (len(h) > 4.5f)
        for (int i = 0; i < JUMP_N; i++)
          if (near2(JUMPS[i].p, hero.p, JUMPS[i].r, 6) && dot(norm(h), yawDir(JUMPS[i].yaw)) > .72f) fly = i;
    }
    wasUp = a;
    if (a) {
      airT += dt;
      float g = W.ground(hero.p.x, hero.p.z, hero.p.y).y;
      flyTop = std::max(flyTop, hero.p.y - g);
    }
    if (landT >= 0) {
      landT += dt;
      bool ok = !hero.dead && (JUMPS[fly].wet          ? true
                               : hero.mode == PM_BOARD ? sk8.st != SK_BAIL
                                                       : hero.riding() && !cars.v[hero.veh].wrecked && cars.v[hero.veh].up().y > .3f);
      if (!ok) {
        landT = -1;
        camOn = false;
        gDash.say("SO CLOSE", std::string(JUMPS[fly].name) + ": land it on your wheels", 0xff8a4a, 2.5f);
        fly = -1;
        return;
      }
      if (landT > .7f) {
        landT = -1;
        camOn = false;
        land();
        fly = -1;
      }
      return;
    }
    if (fly < 0) return;
    const Jump &j = JUMPS[fly];
    if (a) {
      if (airT > .28f && !camOn) {
        camOn = true;
        vec3 d = yawDir(j.yaw), sd{-d.z, 0, d.x};
        float best = -1;
        for (float q : {1.f, -1.f})
          for (float up_ : {2.5f, 7.f}) {
            vec3 e = from + d * (j.d * .7f + 6) + sd * (q * 13) + vec3{0, up_, 0}, o = from + d * (j.d * .4f) + vec3{0, 2, 0}, w = e - o;
            float L = len(w), t = W.ray(o, w / L, L);
            if (t > best) {
              best = t;
              camAt = o + w * ((std::max(1.f, t - .5f)) / L);
            }
          }
        float g = W.ground(camAt.x, camAt.z, camAt.y + 2).y;
        camAt.y = std::max(camAt.y, g + 1);
      }
      return;
    }
    flyD = len(flat(hero.p - from));
    if (flyD > j.d * .9f || (j.wet && hero.mode != PM_BOARD && waterY(hero.p.x, hero.p.z) > hero.p.y - 3))
      landT = 0;
    else {
      if (airT > .5f && flyD > j.d * .4f) gDash.say(fmt("%.0f FT", flyD * 3.28f), fmt("%s wants %.0f", j.name, j.d * 3.28f), 0xff8a4a, 2);
      fly = -1;
      camOn = false;
    }
  }
  void land() {
    const Jump &j = JUMPS[fly];
    sk8.last = TrickRec();
    sk8.last.valid = true;
    sk8.last.t0 = std::max(recd.oldest(), fly0 - 90);
    sk8.last.t1 = recd.count - 40;
    sk8.last.title = j.name;
    sk8.last.pts = (long)(flyD * 40);
    sk8.last.ev = {{fly0, 0}, {recd.count - 84, 3}};
    if (!jump[fly]) {
      jump[fly] = true;
      jumps++;
      long d = 500 + 100 * jumps;
      hero.cash += d;
      earned += d;
      snd.play(SX_CASH, .7f);
      snd.play(SX_CHEER, .8f);
      gDash.say(fmt("%s  %d/%d", j.name, jumps, JUMP_N), fmt("%.0f ft, %.1f s in the air. $%s", flyD * 3.28f, airT, commas(d).c_str()),
                0xffd84a, 4.5f);
      if (jumps == JUMP_N) pay(15000, "Every jump on both shores");
    } else
      gDash.say(j.name, fmt("%.0f ft, %.1f s", flyD * 3.28f, airT), 0xffd84a, 2);
  }

  // ---- the picture ----
  void draw(MB &b, const Snap &s, const View &v) {
    auto near_ = [&](vec3 p, float d) { return len2(p - v.eye) < d * d; };
    for (int i = 0; i < SPRAY_N; i++)
      if (near_(SPRAY[i].p, 260)) {
        mat4 X = mAt(SPRAY[i].p, SPRAY[i].yaw);
        R.inst(&booth, X);
        vec3 f = yawDir(SPRAY[i].yaw);
        if (near_(SPRAY[i].p, 90)) R.light(SPRAY[i].p + f * 1.f + vec3{0, 3.1f, 0}, {1.1f, 1.0f, .8f}, 8);
        float h = spray == i && !replay.on ? shutter() : 0;
        if (h > .01f) R.inst(&door, X * mTrans({0, 2.9f * (1 - h), 0}));
      }
    for (auto &q : STALL)
      if (near_(q.p, 160)) {
        R.inst(&stall, mAt(q.p, q.yaw - PI / 2));
      }
    if (near_(YARD, 160)) R.inst(&crew, mAt(YARD));
    if (near_(WANTED.p, 160)) R.inst(&board, mAt(WANTED.p, WANTED.yaw));
    if (near_(MOTORS.p, 90)) R.inst(&easel, mAt(MOTORS.p + vec3{0, 0, -1.3f}, MOTORS.yaw));
    for (auto &q : RAMPS)
      if (near_(q.p, 420)) R.inst(&ramp, mAt(q.p, q.yaw));
    beacons.clear();
    if (replay.on) return;
    if (!player.gun[WP_BAT].n) player.makeGuns();
    if (!havoc.round_.n) havoc.make();
    auto item = [&](int kind, vec3 p, float t, bool lying) {
      float h = lying ? 1.02f : .85f + .07f * sinf(t * 2.2f);
      mat4 X = mTrans(p + vec3{0, h, 0}) * mYaw(lying ? 0 : t * 1.9f);
      vec3 c = rgb(PICK_COL[kind]);
      if (kind >= PU_BAT && kind <= PU_SAW) {
        int w = kind - PU_BAT + WP_BAT;
        const float big = w >= WP_RPG ? lying ? 1.f : 1.25f : 1.5f;
        mat4 G = w == WP_RPG   ? lying ? mTrans({.16f, .03f, -LAUNCH_Z}) * mQuat(qaxis({1, 0, 0}, PI / 2)) : mTrans({.16f, 0, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2)) * mTrans({0, 0, -.05f})
                 : w == WP_SAW ? mTrans({-.36f, lying ? .04f : -.05f, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2))
                 : w == WP_BAT ? mTrans({-.28f, 0, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2)) : mTrans({-.09f, -.08f, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2));
        R.inst(&player.gun[w], X * mScale(big) * G);
        if (w == WP_RPG) R.inst(&havoc.round_, X * mScale(big) * G * mTrans({LAUNCH_X, 0, LAUNCH_Z}));
        if (w == WP_SAW)
          for (int i = 0; i < Arms::LINKS; i++) R.inst(&havoc.link[i & 1], X * mScale(big) * G * Arms::onBar(i * Arms::loop() / Arms::LINKS));
      } else
        R.inst(&mesh[kind], X * mScale(kind == PU_TAPE ? 1.25f : 1.35f));
      if (lying) return;
      b.X = mTrans(p + vec3{0, .03f, 0});
      b.st = S(c, M_GLOW, .5f, .5f);
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16, e = TAU * (i + 1) / 16;
        b.quad({cosf(e) * .42f, 0, sinf(e) * .42f}, {cosf(e) * .48f, 0, sinf(e) * .48f}, {cosf(a) * .48f, 0, sinf(a) * .48f},
               {cosf(a) * .42f, 0, sinf(a) * .42f});
      }
      b.X = mat4();
      if (near_(p, 40)) {
        Particle g{p + vec3{0, h, 0}, {0, .1f, 0}, 1, 1, .55f, .55f, c * 1.6f, .30f + .08f * sinf(t * 3), Fx::SPARK, 0, 0, Beacons::TAG};
        fx.ps.push_back(g);
      }
    };
    for (int i = 0; i < PICK_N; i++)
      if (back[i] <= 0 && near_(PICKS[i].p, 110) && (PICKS[i].kind != PU_BRIBE || hero.heat > 0 || near_(PICKS[i].p, 40)))
        item(PICKS[i].kind, onLand(PICKS[i].p), s.t + i, PICKS[i].price > 0);
    for (int i = 0; i < TAPE_N; i++)
      if (!tape[i] && near_(TAPES[i], 110)) item(PU_TAPE, onLand(TAPES[i]), s.t + i, false);
    for (auto &c : coins)
      if (near_(c.p, 60)) R.inst(&mesh[PU_CASH], mTrans(c.p) * mYaw(c.t * 2));
    beacons.draw(b, v, s.t);
  }
  // The television camera beside a unique jump.
  void film(View &v) const {
    if (dipT >= 0) v.fade *= 1 - dark();
    if (!camOn || fly < 0) return;
    vec3 at = game_at();
    float d = len(at - camAt);
    v = View();
    v.eye = camAt;
    v.at = at;
    v.fov = clampf(9.f / std::max(4.f, d) * 1.6f, .35f, .95f);
    v.shot = 1900;
  }
  static vec3 game_at() { return hero.p + vec3{0, .8f, 0}; }
};
static Places places;
inline void keepPlaces() {
  auto &k = havoc.keep;
  k.clear();
  for (const Booth &q : SPRAY) k.push_back({q.p, 9});
  for (const Booth &q : STALL) k.push_back({q.p, 5});
  for(auto &d:venues)k.push_back({d.wall(),1.05f});
  for(int j=0;j<H_STOP_N;j++)k.push_back({hStopPoint(j),1});
  k.push_back({transitPoint(),1});
  k.push_back({SAFE.p, 7});
  k.push_back({WANTED.p, 5});
  k.push_back({MOTORS.p, 6});
}
