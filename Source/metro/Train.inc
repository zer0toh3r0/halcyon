// ---- the train ---------------------------------------------------------------
// Five stainless cars of the local, and the wreck of an older one on the far track. A car is drawn in three sections, each a mesh of its own: whole cars share theirs,
// a section that was hit gets one made from what the car remembers (holes, dents, glass, seats). To the physics a car is one body of many boxes, made again when a part
// of it is gone, and twelve door leaves. In a car x runs forward, y up from the floor, z across; the platform is on the -z side.
//
// The ride (see also the contract). ride 1: leaving, everything really moves in the world. Once he is well into the tunnel the train jumps back to x = 0 with all that is
// in it (trainLeap) and stands still, ride 2: the tunnel runs by, with things to see in it (segOf). ride 3: it jumps to a place in the tunnel before the station and really
// rolls in. The walls outside are ours in ride 2 and beyond TUNNEL_X, the station's otherwise; both have the same section, so nobody sees the change at speed.
namespace under {
static const float HX = CAR_L * .5f, HZ = CAR_W * .5f, PITCH = CAR_L + CAR_GAP;
static const float SILL = .90f, WTOP = 1.84f, DOOR_TOP = 2.0f, CEIL = 2.42f, EAVE = 2.5f, SKIN = .09f, LEAF = .64f, SLIDE = .56f;
static const float DOORS[3] = {-5.1f, 0, 5.1f};
static const float BAYX[6][2] = {{-7.8f, -5.74f}, {-4.46f, -2.55f}, {-2.55f, -.64f}, {.64f, 2.55f}, {2.55f, 4.46f}, {5.74f, 7.8f}};
static const float PANEX[6][2] = {{-7.35f, -6.28f}, {-3.92f, -2.66f}, {-2.44f, -1.18f}, {1.18f, 2.44f}, {2.66f, 3.92f}, {6.28f, 7.35f}};
static const float SEAT0[6] = {-6.36f, -2.79f, -2.31f, 2.31f, 2.79f, 6.36f}, SEATD[6] = {-.47f, -.47f, .47f, -.47f, .47f, .47f};
static const float RAILX[6] = {-6.10f, -4.03f, -1.07f, 1.07f, 4.03f, 6.10f};  // the pole at the end of each row of seats
static float seatX(int bay, int k) { return SEAT0[bay] + SEATD[bay] * k; }

struct Wound {  // r under .06: a bullet went through; above: torn open, with the metal bent along n
  vec3 p, n;
  float r;
};
struct Dent {
  vec3 p, d;
  float r;
};
struct Splat {
  vec3 p, n;
  float r, wet;
  uint32_t seed;
};
struct Hurt {
  std::vector<Wound> w;
  std::vector<Dent> d;
  int turn = 0;
  void clear() { w.clear(), d.clear(), turn = 0; }
  void hole(vec3 p, vec3 n, float r) {
    const Wound q{p, n, r};
    if (w.size() < 140) return w.push_back(q);
    for (int k = 0; k < 140; k++) {  // the oldest bullet hole makes room
      Wound &o = w[turn++ % 140];
      if (o.r < .06f || k == 139) return void(o = q);
    }
  }
  void dent(vec3 p, vec3 to, float r) {
    if (d.size() < 28)
      d.push_back({p, to, r});
    else
      d[turn++ % 28] = {p, to, r};
  }
};
struct Leaf {
  float open = 0;  // 0 shut, 1 in its pocket
  uint8_t win = 0;
  bool gone = false, mine = false, dirty = false;
  float hp = 1;
  uint32_t body = 0;
  Hurt hurt;
  GpuMesh mesh;
};
struct Rider {  // somebody who will not get off
  int bay = -1, k = 0, side = 1;
  float slump = 0, stare = 0;
  bool told = false;
  Skel sk;  // in the car
  Look look;
};
struct Car {
  bool on = false, dead = false;
  int style = 0;
  uint32_t seed = 1, shell = 0;
  vec3 p, was;
  quat q, wasQ;
  uint8_t win[18] = {}, tube[6] = {}, seat[12] = {}, sore[12] = {};  // win 0 whole, 1 crazed, 2 gone. tube 0 lit, 1 failing, 2 dead. seat: a bit for each that is gone; sore: hits
  vec2 star[18];                                                    // where the glass was hit, as shares of its size
  vec3 pole[14];
  Hurt hurt;
  std::vector<Splat> gore;
  float soot = 0, fire = 0, list = 0, listTo = 0, rockets = 0, flick = 0, power = 1;
  Leaf leaf[12];  // 0..5 the platform's side, two to a door; 6..11 the other
  Rider rider[2];
  bool reshape = false, dirty[3] = {}, mine[3] = {};
  GpuMesh mesh[3];
  mat4 at(float mix = 1) const { return mTrans(lerpM(was, p, mix)) * mQuat(qlerp(wasQ, q, mix)); }
  vec3 out(vec3 l) const { return p + qrot(q, l); }
  vec3 in(vec3 w) const { return qrot(qconj(q), w - p); }
};
static const int WRECKS = 3, ALLCARS = CARS + WRECKS;
static Car car[ALLCARS];
struct Train {
  TrainState st = TR_NONE;
  float t = 0, X = 0, V = 0, S = 0, rideT = 0, keptT = -1, limit = 20, doorT = 0, pass = 0, passX = 0, passV = 0;
  float roofX = 0, roofNext = 0, dark = 0;  // dark: seconds without current
  bool guest = false;                       // he on the roof has a ticket
  int ride = 0, bounce = 0, rung = 0, brakes = 0, roof = -1;
  bool kept = false, due = false;  // due: roll in as soon as it is slow enough
  vec3 leap;
  uint32_t seed = 1;
};
static Train tr;
static float pullT = -9;  // when he last reached for something
static bool pullShot = false;  // or shot it
void trainAct() { pullT = gTime; }
enum LooseKind { LO_LEAF, LO_SEAT, LO_CAN, LO_CUP, LO_PAPER, LO_CASE, LO_SHEET, LO_POLE, LO_TUBE, LO_SHOE, LO_N };
struct Loose {
  int kind = -1, car = -1, variant = 0;
  uint32_t body = 0;
  vec3 p;
  quat q;
};
static const int LOOSE = 72;
static Loose loose[LOOSE];
static int looseTurn = 0;
static Rng trRnd{62};

// ---- printed matter ----
static vec4 tvAd[12], tvMap, tvRoll, tvBullet, tvLean, tvBrake, tvRules, tvSeat, tvGraf[6], tvCrew, tvGhost, tvTv;
void trainPaint() {
  int n = 0;
  auto ad = [&](const std::function<void(Paint &)> &f) { tvAd[n++] = gAtlas.add(440, 176, f); };
  static const char *names[]={"GHOST CALL","VOLT ICE","ECHO CLUB","DREAM RENTAL","NIGHTLINE","SKIN LAB","RETINA X","HEADHUNT","AFTERLIFE","CLONE CO."};
  static const char *tag[]={"SHE STILL ANSWERS","NEVER SLEEP","DOORS OPEN AT 02","FORGET TODAY","HOLD THE RAIL","REPAIR WHILE YOU RIDE","SEE IN THE DARK","NIGHT SHIFT OPEN","ONE LAST DANCE","WAKE UP NEW"};
  for(int j=0;j<10;++j) ad([&](Paint &p){
    const unsigned em=j%3==0?0xff2378:j%3==1?0x17faff:0xb7ff53;
    const unsigned base=j%3==0?0x260d31:j%3==1?0x081e44:0x100c2e;
    p.all(base);
    p.fill(em,0,0,440,8);
    for(int k=0;k<6;k++){
      if(j%2)p.ring(em,371,96,12+9*k,3);
      else p.line(em,310+18*k,40,362+18*k,158,9);
    }
    p.text(names[j],F_IMPACT,55,18,119,0xf5ffff,280,-1);
    p.text(tag[j],F_HELV,22,18,66,em,272,-1);
    p.text("H C    /    2 0 8 7",F_HELV,13,18,29,0xaabbea,210,-1);
    for(int y=0;y<176;y+=4)p.fill(0x030318,0,y,440,1,.21f);
  });
















































































  tvMap = gAtlas.add(400, 480, [](Paint &p) {
    p.all(0x0b1230);
    p.poly(0x1e356f, {{0, 0}, {120, 0}, {92, 160}, {84, 330}, {110, 480}, {0, 480}});
    p.poly(0x1e356f, {{262, 0}, {316, 0}, {300, 150}, {318, 260}, {252, 480}, {196, 480}, {262, 260}, {238, 140}});
    p.fill(0x128174, 150, 300, 34, 90);
    static const unsigned c[] = {0xf50b63, 0x04ccff, 0x4afeb3, 0xf08a1a, 0x21faff, 0x9a3aa0, 0x8a6a3a};
    for (int i = 0; i < 7; i++) {
      const float x = 126 + i * 15.f;
      p.line(c[i], x, 20 + i * 7.f, x - 14 + i * 4.f, 220, 6);
      p.line(c[i], x - 14 + i * 4.f, 220, x + (i - 3) * 26.f, 420, 6);
      for (int k = 0; k < 6; k++) p.disc(0xffffff, x - 14 * k / 3.f + i * 4.f * k / 3.f, 40 + i * 5.f + k * 28.f, 3.2f);
    }
    for (int i = 0; i < 16; i++) p.fill(0x555555, 30 + i * 53 % 330, 30 + i * 97 % 400, 28, 3);
    p.fill(0x492299, 0, 440, 400, 40);
    p.text("NIGHTLINE   /   HC-09", F_HELV, 22, 200, 460, 0xffffff, 380);
    p.fill(0xffffff, 236, 26, 150, 84);
    p.text("YOU ARE HERE", F_HELV, 17, 311, 92, 0xf50b63, 140);
    p.text("(sorry)", F_HELV, 15, 311, 68, 0x222222, 140);
    p.text("fare $1.50", F_HELV, 14, 311, 44, 0x222222, 140);
    p.ring(0xf50b63, 148, 178, 13, 4);
    p.text("GET OUT", F_MARK, 34, 180, 320, 0x8a1010, 180, 0, 0, 0, .3f);
  });
  tvRoll = gAtlas.add(500, 96, [](Paint &p) {
    p.all(0x050506);
    p.disc(0xf50b63, 52, 48, 36);
    p.text("9", F_HELV, 60, 52, 48, 0xffffff);
    p.text("NIGHTLINE   09", F_HELV, 34, 104, 66, 0xf4f4e8, 380, -1);
    p.text("HALCYON   //   LOCAL", F_HELV, 24, 104, 28, 0x21faff, 380, -1);
  });
  tvBullet = gAtlas.add(160, 160, [](Paint &p) {
    p.disc(0xf50b63, 80, 80, 76);
    p.text("9", F_HELV, 128, 80, 80, 0xffffff);
  });
  tvLean = gAtlas.add(120, 180, [](Paint &p) {
    p.all(0xf4f4f0);
    p.fill(0xc81a1a, 0, 128, 120, 52);
    p.text("DO NOT", F_HELV, 22, 60, 164, 0xffffff, 110);
    p.text("LEAN ON DOOR", F_HELV, 14, 60, 142, 0xffffff, 110);
    p.disc(0x222222, 48, 104, 9);
    p.line(0x222222, 50, 92, 62, 58, 10);
    p.line(0x222222, 62, 58, 52, 26, 8);
    p.line(0x222222, 62, 58, 72, 26, 8);
    p.line(0xc81a1a, 14, 18, 106, 112, 7);
    p.text("they lean back", F_MARK, 12, 60, 10, 0x1a3a9a, 112);
  });
  tvBrake = gAtlas.add(140, 120, [](Paint &p) {
    p.all(0xc81a1a);
    p.frame(0xffffff, 5, 3);
    p.text("EMERGENCY", F_HELV, 19, 70, 92, 0xffffff, 122);
    p.text("BRAKE", F_IMPACT, 34, 70, 60, 0xffffff, 122);
    p.text("PULL ONCE. REGRET LATER.", F_HELV, 10, 70, 24, 0xffffff, 126);
  });
  tvRules = gAtlas.add(300, 90, [](Paint &p) {
    p.all(0x111418);
    p.text("NO SMOKING  NO SPITTING", F_HELV, 20, 150, 64, 0xffffff, 280);
    p.text("NO BITING", F_HELV, 26, 150, 28, 0xffd21a, 280);
  });
  tvSeat = gAtlas.add(300, 90, [](Paint &p) {
    p.all(0x1a4a9a);
    p.text("PRIORITY SEATING", F_HELV, 24, 150, 62, 0xffffff, 280);
    p.text("for the elderly, the disabled and the living", F_HELV, 13, 150, 28, 0xffffff, 286);
  });
  tvCrew = gAtlas.add(200, 90, [](Paint &p) {
    p.all(0x222222);
    p.text("CREW ONLY", F_HELV, 26, 100, 58, 0xffffff, 180);
    p.text("(crew is out)", F_MARK, 18, 100, 24, 0xffd21a, 180);
  });
  static const char *g[] = {"DON'T TAKE THE LOCAL", "MARCY OWES ME $80", "THEY EAT TOURISTS FIRST", "ZOMBIES DON'T TIP", "KOZE 02", "STILL FASTER THAN THE BUS"};
  static const unsigned gc[] = {0x1a1a22, 0xb01818, 0x1a2a8a, 0x0e0e12, 0x7a1a8a, 0x145a2a};
  for (int i = 0; i < 6; i++) tvGraf[i] = gAtlas.add(400, 90, [&](Paint &p) { p.text(g[i], F_MARK, i == 4 ? 86 : 48, 200, 45, gc[i], 390, 0, 0, 0, i % 2 ? .06f : -.05f); });
  tvGhost = gAtlas.add(500, 130, [](Paint &p) {
    p.all(0x1d4a3a);
    p.frame(0xc8a24a, 8, 9);
    p.text("WORTH-LESS ST", F_COPPER, 58, 250, 66, 0xe8e0c8, 450);
  });
}

// ---- sheet metal ----
struct Skin {
  MB &b;
  const Hurt &c;
  float soot = 0;
  static float rag(vec3 p, float k) { return .88f + .13f * sinf(p.x * 17 + 2.2f * sinf(p.y * 9 + k) + p.z * 11) + .10f * sinf(p.y * 27 + 2 * sinf(p.x * 11 + p.z * 13 + k * 3)); }
  // Where a point of the skin has gone to. s: distance from the nearest tear in units of its size, below 1 there is nothing left. burn: how black it is there
  vec3 at(vec3 p, float &s, float &burn) const {
    const vec3 o = p;
    s = 9, burn = 0;
    for (const Dent &d : c.d) {
      const float q = 1 - len2(o - d.p) / (d.r * d.r);
      if (q > 0) {  // the sheet folds rather than stretches: a few creases that run out from the blow
        const float a = atan2f(o.y - d.p.y, (o.x - d.p.x) + (o.z - d.p.z) * .7f), f = fabsf(sinf(a * 2.5f + d.p.x * 5 + 1.3f * q));
        p += d.d * (q * q * (.84f + .26f * f * (1 - q)));
      }
    }
    const Wound *w = nullptr;
    float even = 9;  // the same distance without the ragged edge, for the lip that curls out around a tear
    for (const Wound &q : c.w)
      if (q.r >= .06f) {
        const float L = len(o - q.p);
        if (L > q.r * 3) continue;
        const float k = L / (q.r * rag(o, q.p.x * 7));
        burn = std::max(burn, sat(1.6f - k * .55f));
        if (k < s) s = k, w = &q, even = L / (q.r * .88f);
      }
    if (w && even < 1.8f) {
      const float k = (1.8f - even) / .8f;
      p += w->n * (std::min(k, 1.2f) * k * w->r * .34f);
    }
    return p;
  }
  // A flat piece of skin from corner o along the unit vectors u and v; it faces along u x v. One quad when nothing touched it, else cut into cells.
  void sheet(vec3 o, vec3 u, float U, vec3 v, float V) {
    if (U < .01f || V < .01f) return;
    const vec3 n = cross(u, v);
    const Wound *shot[40];
    int ns = 0;
    bool bent = false;
    for (const Wound &w : c.w) {
      const vec3 e = w.p - o;
      const float a = dot(e, u), t = dot(e, v), d = fabsf(dot(e, n));
      if (w.r < .06f) {
        if (d < .13f && a > .012f && a < U - .012f && t > .012f && t < V - .012f && ns < 40 && fabsf(dot(w.n, n)) > .6f) shot[ns++] = &w;
      } else if (const float R = w.r * 2.2f; d < R && a > -R && a < U + R && t > -R && t < V + R)
        bent = true;
    }
    for (const Dent &d : c.d) {
      const vec3 e = d.p - o;
      if (fabsf(dot(e, n)) < d.r && dot(e, u) > -d.r && dot(e, u) < U + d.r && dot(e, v) > -d.r && dot(e, v) < V + d.r) bent = true;
    }
    const Finish keep = b.st;
    b.st.col = keep.col * (1 - .8f * soot);
    if (!ns && !bent) {
      b.quad(o, o + u * U, o + u * U + v * V, o + v * V);
      b.st = keep;
      return;
    }
    static const int M = 44;
    static vec3 P[(M + 1) * (M + 1)];
    static float s[(M + 1) * (M + 1)], k[(M + 1) * (M + 1)];
    const int nu = std::min(M, std::max(1, (int)ceilf(U / .10f))), nv = std::min(M, std::max(1, (int)ceilf(V / .10f)));
    const float du = U / nu, dv = V / nv;
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) P[j * (nu + 1) + i] = at(o + u * (i * du) + v * (j * dv), s[j * (nu + 1) + i], k[j * (nu + 1) + i]);
    static vec3 N[(M + 1) * (M + 1)];
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        const int e = j * (nu + 1) + i;
        N[e] = bent ? norm(cross(P[i < nu ? e + 1 : e] - P[i ? e - 1 : e], P[j < nv ? e + nu + 1 : e] - P[j ? e - nu - 1 : e])) : n;
      }
    auto cell = [&](const vec3 *p, const vec3 *nn, const int *at_) {
      uint32_t c0 = 0;
      for (int e = 0; e < 4; e++) {
        b.st.col = keep.col * ((1 - .8f * soot) * (1 - .82f * std::min(1.f, k[at_[e]])));
        const uint32_t o_ = b.vert(p[e], nn[e], {dot(p[e], u), dot(p[e], v)});
        if (!e) c0 = o_;
      }
      b.tri(c0, c0 + 1, c0 + 2);
      b.tri(c0, c0 + 2, c0 + 3);
    };
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        const int q[4] = {j * (nu + 1) + i, j * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i + 1, (j + 1) * (nu + 1) + i};
        int in = 0;
        float bk = 0;
        for (int e : q) in += s[e] < 1, bk += k[e] * .25f;
        if (in == 4) continue;
        b.st = keep;
        b.st.col = keep.col * ((1 - .8f * soot) * (1 - .82f * std::min(1.f, bk)));
        if (in) {  // the edge of a tear runs through this cell
          vec3 out[8];
          int no = 0;
          for (int e = 0; e < 4; e++) {
            const int A = q[e], B = q[(e + 1) % 4];
            if (s[A] >= 1) out[no++] = P[A];
            if ((s[A] < 1) != (s[B] < 1)) out[no++] = lerpM(P[A], P[B], clampf((1 - s[A]) / (s[B] - s[A]), .05f, .95f));
          }
          if (no < 3) continue;
          const vec3 nn = norm(cross(out[1] - out[0], out[2] - out[0]));
          const uint32_t base = b.vert(out[0], nn, {dot(out[0], u), dot(out[0], v)});
          for (int e = 1; e < no; e++) b.vert(out[e], nn, {dot(out[e], u), dot(out[e], v)});
          for (int e = 1; e + 1 < no; e++) b.tri(base, base + e, base + e + 1);
          continue;
        }
        const Wound *w = nullptr;
        float a = 0, t = 0;
        for (int e = 0; e < ns && !w; e++) {
          a = dot(shot[e]->p - o, u), t = dot(shot[e]->p - o, v);
          if (a >= i * du && a < (i + 1) * du && t >= j * dv && t < (j + 1) * dv) w = shot[e];
        }
        if (!w) {
          const vec3 pp[4] = {P[q[0]], P[q[1]], P[q[2]], P[q[3]]}, nn[4] = {N[q[0]], N[q[1]], N[q[2]], N[q[3]]};
          cell(pp, nn, q);
          continue;
        }
        const float r = std::min(w->r, .4f * std::min(du, dv)), ca = clampf(a, i * du + r * 1.15f, (i + 1) * du - r * 1.15f) / du - i,
                    ct = clampf(t, j * dv + r * 1.15f, (j + 1) * dv - r * 1.15f) / dv - j;
        auto on = [&](float x, float y) { return lerpM(lerpM(P[q[0]], P[q[1]], x), lerpM(P[q[3]], P[q[2]], x), y); };
        static const float ox[9] = {0, .5f, 1, 1, 1, .5f, 0, 0, 0}, oy[9] = {0, 0, 0, .5f, 1, 1, 1, .5f, 0};
        vec3 I[9], O[9], F[9];
        const float side = dot(w->n, n) > 0 ? 1.f : -1.f;
        for (int e = 0; e < 9; e++) {
          const vec2 d = norm(vec2{(ox[e] - ca) * du, (oy[e] - ct) * dv});
          const float rr = r * (.86f + .24f * sinf(e % 8 * 2.4f + a * 90));
          O[e] = on(ox[e], oy[e]);
          I[e] = on(ca + d.x * rr / du, ct + d.y * rr / dv);
          F[e] = on(ca + d.x * rr * 1.75f / du, ct + d.y * rr * 2.f / dv) + n * .0025f;
        }
        for (int e = 0; e < 8; e++) b.quad(I[e], O[e], O[e + 1], I[e + 1]);
        b.st = S(0xe4e6e8, M_METAL, .3f, 0, .55f);
        for (int e = 0; e < 8; e++) b.quad(I[e] + n * (side * r * .55f), F[e], F[e + 1], I[e + 1] + n * (side * r * .55f));
      }
    b.st = keep;
  }
  void side(float x0, float x1, float y0, float y1, float z, float nz) {
    nz > 0 ? sheet({x0, y0, z}, {1, 0, 0}, x1 - x0, {0, 1, 0}, y1 - y0) : sheet({x1, y0, z}, {-1, 0, 0}, x1 - x0, {0, 1, 0}, y1 - y0);
  }
  void end(float z0, float z1, float y0, float y1, float x, float nx) {
    nx > 0 ? sheet({x, y0, z1}, {0, 0, -1}, z1 - z0, {0, 1, 0}, y1 - y0) : sheet({x, y0, z0}, {0, 0, 1}, z1 - z0, {0, 1, 0}, y1 - y0);
  }
};
// A pane in its frame. state 1: held together by its film, 2: only teeth in the frame.
static void glazing(MB &b, vec3 o, vec3 u, float U, vec3 v, float V, int state, vec2 star, uint32_t seed) {
  Rng r(seed);
  const vec3 n = cross(u, v);
  auto P = [&](float a, float t) { return o + u * (a * U) + v * (t * V); };
  if (state < 2) {
    b.st = S(state ? 0xa8b8b4 : 0x7c8c8a, M_PANE, state ? .3f : .14f, 0, state ? .22f : .03f);
    b.quad(P(0, 0), P(1, 0), P(1, 1), P(0, 1));
    if (!state) return;
    b.st = S(0xdfe8e6, M_PLAIN, .35f);
    auto line = [&](vec2 a, vec2 c, float w) {
      const vec3 A = P(a.x, a.y), B = P(c.x, c.y), s = norm(cross(B - A, n)) * w;
      b.quad(A - s + n * .004f, A + s + n * .004f, B + s * .5f + n * .004f, B - s * .5f + n * .004f);
    };
    const int N = 13;
    vec2 last[N + 1];
    float ang[N];
    for (int i = 0; i < N; i++) ang[i] = TAU * (i + r.r(-.35f, .35f)) / N;
    for (int ring = 0; ring < 4; ring++) {
      vec2 now[N + 1];
      for (int i = 0; i < N; i++) {
        const float q = (ring == 0 ? .04f : ring == 1 ? .13f : ring == 2 ? .30f : 2.f) * r.r(.8f, 1.2f);
        now[i] = {clampf(star.x + cosf(ang[i]) * q / U, 0, 1), clampf(star.y + sinf(ang[i]) * q / V, 0, 1)};
      }
      now[N] = now[0];
      for (int i = 0; i < N; i++) {
        line(ring ? last[i] : star, now[i], ring < 2 ? .0045f : .0028f);
        if (ring < 3) line(now[i], now[i + 1], .003f);
      }
      memcpy(last, now, sizeof now);
    }
    b.quad(P(star.x - .02f, star.y - .03f) + n * .005f, P(star.x + .02f, star.y - .03f) + n * .005f, P(star.x + .02f, star.y + .03f) + n * .005f, P(star.x - .02f, star.y + .03f) + n * .005f);
    return;
  }
  b.st = S(0xa9b8b2, M_PANE, .12f, 0, .30f);
  for (int e = 0; e < 4; e++) {
    const int k = e % 2 ? 4 : 7;
    for (int i = 0; i < k; i++) {
      if (r.chance(.3f)) continue;
      const float a = (i + r.f() * .3f) / k, c = (i + .7f + r.f() * .5f) / k, d = r.r(.04f, .22f) * (e == 0 ? 1.3f : 1.f), m = r.r(a, std::min(c, 1.f)), l = d * (e % 2 ? V / U : 1.f), C = std::min(c, 1.f);
      const vec3 q[3] = {e == 0 ? P(a, 0) : e == 1 ? P(1, a) : e == 2 ? P(a, 1) : P(0, a), e == 0 ? P(C, 0) : e == 1 ? P(1, C) : e == 2 ? P(C, 1) : P(0, C),
                         e == 0 ? P(m, l) : e == 1 ? P(1 - l, m) : e == 2 ? P(m, 1 - l) : P(l, m)};
      const uint32_t t = b.vert(q[0], n, {0, 0});
      b.vert(q[1], n, {.1f, 0});
      b.vert(q[2], n, {0, .1f});
      b.tri(t, t + 1, t + 2);
    }
  }
}
static void print(MB &b, vec3 o, vec3 u, vec3 v, vec4 uv, bool solid = true, vec3 tint = {.9f, .9f, .9f}, float glow = 0) {
  b.st = S(tint, M_SIGN, solid ? .5f : .75f, glow, solid ? 1.f : 0.f);
  b.quadUV(o, o + u, o + u + v, o + v, uv);
}
static void blot(MB &b, const Splat &s) {
  Rng r(s.seed);
  const vec3 u = norm(fabsf(s.n.y) > .8f ? cross(s.n, vec3{0, 0, 1}) : cross(vec3{0, 1, 0}, s.n)), w = cross(s.n, u), o = s.p + s.n * r.r(.004f, .008f);
  b.st = S(s.wet > .5f ? 0x5a0806 : 0x34090a, M_GORE, s.wet > .5f ? .12f : .6f, 0, s.wet);
  auto on = [&](vec3 p) {  // it ends where the car does
    if (fabsf(s.n.x) > .5f) p.z = clampf(p.z, -HZ + .01f, HZ - .01f), p.y = std::min(p.y, EAVE);
    if (fabsf(s.n.z) > .5f) p.x = clampf(p.x, -HX + .01f, HX - .01f), p.y = std::min(p.y, EAVE);
    return p;
  };
  const int N = 26;
  const uint32_t c = b.vert(o, s.n, {0, 0});
  const bool wall = fabsf(s.n.y) < .5f;
  const float p1 = r.r(0, 6), p2 = r.r(0, 6), p3 = r.r(0, 6);
  for (int i = 0; i <= N; i++) {
    const float a = TAU * (i % N) / N, R = s.r * (.74f + .13f * sinf(a * 2 + p1) + .09f * sinf(a * 5 + p2) + .07f * sinf(a * 9 + p3));
    b.vert(on(o + u * (cosf(a) * R) + w * (sinf(a) * R)), s.n, {cosf(a) * R, sinf(a) * R});
  }
  for (int i = 0; i < N; i++) b.tri(c, c + 1 + i, c + 2 + i);
  if (wall)  // it ran down
    for (int i = 0; i < 6; i++) {
      const float x = s.r * r.r(-.62f, .62f), h = s.r * r.r(.7f, 2.3f), q = s.r * r.r(.018f, .045f) + .003f;
      const vec3 t = on(o + u * x) + s.n * .001f, f = t - vec3{0, h, 0};
      b.quad(f - u * (q * .6f), f + u * (q * .6f), t + u * q, t - u * q);
      b.cyl(f - s.n * .004f, f + s.n * .0015f, q * 1.1f, q * .9f, 7);
    }
  for (int i = 0; i < 7; i++) {
    const float a = r.r(0, TAU), q = s.r * r.r(1.05f, 2.1f), z = s.r * r.r(.03f, .11f);
    const vec3 p = o + u * (cosf(a) * q) + w * (sinf(a) * q);
    if (len(on(p) - p) > 0) continue;
    b.quad(p - u * z - w * z, p + u * z - w * z, p + u * z * .8f + w * z, p - u * z * .7f + w * z * 1.2f);
  }
}
// One moulded seat, its back at z = 0 and its front towards +z, on the floor at x = 0.
static void bucket(MB &b, unsigned col, float soot = 0) {
  static const float prof[9][2] = {{.03f, .92f}, {.02f, .80f}, {.05f, .64f}, {.09f, .52f}, {.15f, .455f}, {.26f, .435f}, {.38f, .45f}, {.45f, .455f}, {.47f, .41f}};
  b.st = S(rgb(col) * (1 - .8f * soot), M_PLAIN, .32f);
  const int nx = 6;
  uint32_t base = (uint32_t)b.out->v.size();
  for (int j = 0; j < 9; j++)
    for (int i = 0; i <= nx; i++) {
      const float x = (i / (float)nx - .5f), e = x * x * 4, top = j == 0 ? .055f * e : 0;
      const int a = std::max(0, j - 1), c = std::min(8, j + 1);
      const vec3 dv{0, prof[c][1] - prof[a][1], prof[c][0] - prof[a][0]}, du{1, j > 4 ? x * .5f : 0, j <= 4 ? x * .4f : 0};
      b.vert({x * .455f, prof[j][1] - top + (j > 3 && j < 8 ? .034f * e : 0), prof[j][0] + (j < 4 ? .045f * e : 0)}, cross(dv, du), {x * .45f, j * .1f});
    }
  b.grid(base, 8, nx);
  b.st = S(rgb(col) * (.45f * (1 - .8f * soot)), M_PLAIN, .6f);
  b.bbox({-.225f, .395f, .06f}, {.225f, .42f, .44f}, 8);
  b.st=S(0x70858d,M_METAL,.3f,.0f*(1-soot));
  b.box({0,.408f,.46f},{.187f,.008f,.009f});
  b.box({0,.835f,.054f},{.12f,.008f,.011f});
  b.st = S(0x586365, M_METAL, .4f, 0, .5f);
  b.bbox({-.2f, 0, .10f}, {-.17f, .40f, .36f});
  b.bbox({.17f, 0, .10f}, {.2f, .40f, .36f});
}
static void leafMesh(MB &b, const Hurt &h, int win, uint32_t seed, float soot = 0) {  // hangs over its middle, y 0 .. DOOR_TOP
  Skin k{b, h, soot};
  const float w = LEAF * .5f, a = .19f, y0 = .98f, y1 = 1.74f;
  for (int s = -1; s <= 1; s += 2) {
    const float z = s * .022f;
    b.st = S(0x5d656d, M_METAL, .32f, 0, .60f);
    k.side(-w, w, 0, y0, z, (float)s);
    k.side(-w, -a, y0, y1, z, (float)s);
    k.side(a, w, y0, y1, z, (float)s);
    k.side(-w, w, y1, DOOR_TOP, z, (float)s);
    // The light and service panel travel with the door, even if it leaves its runners.
    b.st=S(0x070b1f,M_METAL,.24f);
    b.box({0,.42f,s*.025f},{.26f,.23f,.005f});
    b.st=S(0xff7322,M_GLOW,.31f,win==2?.09f:.56f);
    for(float side:{-1.f,1.f}) b.box({side*.291f,1.f,s*.026f},{.009f,.978f,.005f});
    b.box({0,.78f,s*.027f},{.293f,.018f,.006f});
    b.st=S(0x45e9ff,M_GLOW,.35f,.48f);
    for(int k=0;k<3;++k) b.box({.15f-.054f*k,.55f,s*.033f},{.017f,.018f,.003f});
    if (h.d.empty() && win < 2) print(b, {-s * .09f, 1.12f, s * .012f}, {s * .16f, 0, 0}, {0, .24f, 0}, tvLean);
  }
  b.st = S(0x040919, M_PLAIN, .8f);
  b.bbox({-w - .012f, 0, -.026f}, {-w + .012f, DOOR_TOP, .026f});
  b.bbox({w - .012f, 0, -.026f}, {w + .012f, DOOR_TOP, .026f});
  b.bbox({-a - .02f, y0 - .02f, -.027f}, {-a, y1 + .02f, .027f});
  b.bbox({a, y0 - .02f, -.027f}, {a + .02f, y1 + .02f, .027f});
  b.bbox({-a, y0 - .02f, -.027f}, {a, y0, .027f});
  b.bbox({-a, y1, -.027f}, {a, y1 + .02f, .027f});
  glazing(b, {-a, y0, 0}, {1, 0, 0}, a * 2, {0, 1, 0}, y1 - y0, win, {.5f, .5f}, seed);
}
static const float ROOFP[6][2] = {{1.45f, 2.5f}, {1.41f, 2.64f}, {1.28f, 2.77f}, {1.0f, 2.88f}, {.6f, 2.96f}, {0, 3.0f}};
static bool cabAt(int style, int end) { return (style == 2 && end > 0) || (style == 3 && end < 0); }
// Which ad hangs where: the same in every car of a style.
static int adOf(uint32_t seed, int i) { return (int)((seed * 7 + (uint32_t)i * 13 + (uint32_t)i * i * 3) % 10); }

static void truck(MB &b, float x) {  // the wheels and what carries them
  b.st = S(0x24211e, M_STEEL, .7f, 0, .5f);
  for (int s = -1; s <= 1; s += 2) {
    b.bbox({x - 1.25f, -.66f, s * 1.0f - .07f}, {x + 1.25f, -.48f, s * 1.0f + .07f});
    b.bbox({x - .35f, -.80f, s * 1.0f - .10f}, {x + .35f, -.40f, s * 1.0f + .10f});
    for (int w = -1; w <= 1; w += 2) {
      const vec3 c{x + w * .95f, -.56f, s * .72f};
      b.st = S(0x5a5550, M_METAL, .35f, 0, .6f);
      b.cyl(c - vec3{0, 0, .065f}, c + vec3{0, 0, .065f}, .385f, .385f, 18);
      b.cyl(c - vec3{0, 0, s * .085f}, c - vec3{0, 0, s * .05f}, .42f, .42f, 18);
      b.st = S(0x24211e, M_STEEL, .7f, 0, .5f);
      b.cyl(c, c + vec3{0, 0, s * .36f}, .13f, .11f, 10);
      b.cyl({c.x, -.42f, s * 1.0f}, {c.x, -.28f, s * 1.0f}, .09f, .09f, 8);
    }
    b.bbox({x - .3f, -.90f, s * 1.36f - .05f}, {x + .3f, -.84f, s * 1.36f + .05f});  // third rail shoe
    b.bbox({x - .1f, -.84f, s * 1.1f - .05f}, {x + .1f, -.60f, s * 1.36f + .05f});
  }
  for (int w = -1; w <= 1; w += 2) b.cyl({x + w * .95f, -.56f, -.7f}, {x + w * .95f, -.56f, .7f}, .07f, .07f, 8, false);
  b.bbox({x - .25f, -.62f, -.95f}, {x + .25f, -.34f, .95f});
}
// Section sec of car c: everything but the door leaves, the lit tubes and the straps.
static void carMesh(Mesh &m, const Car &c, int sec) {
  MB b(&m);
  Skin k{b, c.hurt, c.soot};
  Rng r(c.seed * 31 + (uint32_t)sec);
  const float X0 = -HX + sec * 5.25f, X1 = sec == 2 ? HX : X0 + 5.25f, xa = sec == 0 ? -HX : BAYX[sec * 2][0], xb = sec == 2 ? HX : BAYX[sec * 2 + 1][1], zi = HZ - SKIN, d = DOORS[sec];
  (void)X0, (void)X1;
  const vec3 sootK = vec3{1, 1, 1} * (1 - .8f * c.soot);
  const float bare = c.dead ? .45f : .70f;  // the wreck has stood in the wet for years
  const Finish rib = S(c.dead ? 0x554f69 : 0x374349, M_CORRUGATE, c.dead ? .4f : .32f, 0, c.dead ? 0 : .72f), steel = S(c.dead ? 0x485166 : 0x374349, M_METAL, c.dead ? .34f : .31f, 0, bare), cream = S(0x5b5753, M_PLAIN, .42f), rubber = S(0x040919, M_PLAIN, .8f), trim = S(0x6373ae, M_METAL, .3f, 0, c.dead ? .5f : .9f);
  for (int s = -1; s <= 1; s += 2) {
    const float z = HZ * s, fz = (float)s;
    for (int q = 0; q < 2; q++) {
      const int bay = sec * 2 + q, w = (s < 0 ? 0 : 6) + bay;
      const float x0 = BAYX[bay][0], x1 = BAYX[bay][1], g0 = PANEX[bay][0], g1 = PANEX[bay][1];
      b.st = rib;
      k.side(x0, x1, -.16f, SILL - .06f, z, fz);
      b.st = steel;
      k.side(x0, x1, SILL - .06f, SILL, z, fz);
      k.side(x0, g0, SILL, WTOP, z, fz);
      k.side(g1, x1, SILL, WTOP, z, fz);
      k.side(x0, x1, WTOP, 2.06f, z, fz);
      b.st = rib;
      k.side(x0, x1, 2.06f, EAVE, z, fz);
      b.st = cream;
      k.side(x0, x1, 0, SILL, zi * s, -fz);
      k.side(x0, g0, SILL, WTOP, zi * s, -fz);
      k.side(g1, x1, SILL, WTOP, zi * s, -fz);
      k.side(x0, x1, WTOP, 1.96f, zi * s, -fz);
      b.st = rubber;
      const float za = std::min(z, zi * s) - .008f, zb = std::max(z, zi * s) + .008f;
      // Flush window surround, split fairing and diagonal route badge.
      const float mid=(x0+x1)*.5f, span=(x1-x0)*.5f;
      const float on=c.dead?.04f:(1-.85f*c.soot);
      b.st=S(0x0a0c21,M_METAL,.23f);
      b.box({mid,.66f,z+s*.014f},{span-.024f,.113f,.018f});
      b.box({mid,2.25f,z+s*.014f},{span-.022f,.163f,.016f});
      b.st=S(0x7cfbff,M_GLOW,.28f,.32f*on);
      b.box({mid,.744f,z+s*.038f},{span-.044f,.017f,.006f});
      b.box({mid,2.43f,z+s*.022f},{span-.013f,.02f,.011f});
      b.box({(g0+g1)*.5f,WTOP+.038f,z+s*.012f},{(g1-g0)*.5f,.007f,.01f});
      b.st=S(0xff5019,M_GLOW,.35f,.24f*on);
      for(int j=0;j<4;++j){
        const float u=mid+(j-1.5f)*.139f;
        b.cyl({u-.063f,2.15f,z+s*.033f},{u+.063f,2.35f,z+s*.033f},.029f,.029f,5,false);
      }
      b.box({mid,.585f,z+s*.038f},{span-.044f,.008f,.006f});
      // Strip faces inwards, above each undamaged pane.
      if(c.win[w]!=2){
        b.st=S(s<0?0x86fff9:0xffb257,M_GLOW,.28f,on*.35f);
        b.box({mid,1.929f,s*(zi-.009f)},{span-.044f,.009f,.008f});
      }
      b.st=rubber;
      b.bbox({g0 - .03f, SILL - .03f, za}, {g0, WTOP + .03f, zb});
      b.bbox({g1, SILL - .03f, za}, {g1 + .03f, WTOP + .03f, zb});
      b.bbox({g0, SILL - .03f, za}, {g1, SILL, zb});
      b.bbox({g0, WTOP, za}, {g1, WTOP + .03f, zb});
      b.st = trim;
      if (c.win[w] < 2) b.bbox({g0, WTOP - .26f, z - s * .06f - .012f}, {g1, WTOP - .235f, z - s * .06f + .012f});  // the vent at the top
      glazing(b, {g0, SILL, z - s * .045f}, {1, 0, 0}, g1 - g0, {0, 1, 0}, WTOP - SILL, c.win[w], c.star[w], c.seed * 97 + (uint32_t)w);
      for (int i = 0; i < 3; i++)
        if (!(c.seat[w] >> i & 1)) {
          b.X = mTrans({seatX(bay, i), 0, zi * s}) * (s > 0 ? mQuat(qaxis({0, 1, 0}, PI)) : mat4());
          bucket(b, (bay * 3 + i + (s > 0)) % 2 ? 0x275360 : 0x7d3825, c.soot);
          b.X = mat4();
        }
      // the cove above the windows with its cards
      b.st = S(0x0c0f27, M_PLAIN, .4f);
      const vec3 lo{0, 1.96f, zi * s}, hi{0, CEIL, 1.0f * s}, up = norm(hi - lo);
      const float H = len(hi - lo);
      s > 0 ? k.sheet({x1, lo.y, lo.z}, {-1, 0, 0}, x1 - x0, up, H) : k.sheet({x0, lo.y, lo.z}, {1, 0, 0}, x1 - x0, up, H);
      const vec3 nn = s > 0 ? cross(vec3{-1, 0, 0}, up) : cross(vec3{1, 0, 0}, up);
      const int cards = 2;
      for (int i = 0; i < cards; i++) {
        const float cw = .92f, cx = x0 + (x1 - x0) * (i + .5f) / cards;
        bool torn = r.chance(.12f);
        for (const Wound &h : c.hurt.w)
          if (h.r > .06f && fabsf(h.p.x - cx) < cw * .5f + h.r && h.p.z * s > .6f && h.p.y > 1.6f - h.r) torn = true;
        if (torn) continue;
        const vec3 o = vec3{cx + s * cw * .5f, lo.y, lo.z} + up * .05f + nn * .008f;
        print(b, o, {-s * cw, 0, 0}, up * (cw * .4f), tvAd[adOf(c.seed, w * 2 + i)], true, vec3{.86f, .86f, .84f} * (1 - .8f * c.soot), c.dead ? 0.f : .42f);
      }
      if (r.chance(.55f)) print(b, {bay % 2 ? x1 - .1f : x0 + 1.2f, r.r(.25f, .5f), z + s * .006f}, {s > 0 ? 1.2f : -1.2f, 0, 0}, {0, .27f, 0}, tvGraf[(c.seed + w * 5 + w / 6) % 6], false);
      if (bay == 1 || bay == 4) print(b, {s < 0 ? x0 + .06f : x1 - .06f, 1.18f, (zi - .008f) * s}, {-s * .30f, 0, 0}, {0, .09f, 0}, bay == 1 ? tvSeat : tvRules);
    }
    // over the door, its frame and the step
    b.st = steel;
    k.side(d - LEAF, d + LEAF, DOOR_TOP, EAVE, z, fz);
    k.side(d - LEAF, d + LEAF, -.16f, -.02f, z, fz);
    b.st = cream;
    k.side(d - LEAF, d + LEAF, DOOR_TOP, 1.96f + .08f, zi * s, -fz);
    b.st = S(0x0c0f27, M_PLAIN, .4f);
    b.quad({d - s * -LEAF, 2.04f, zi * s}, {d - s * LEAF, 2.04f, zi * s}, {d - s * LEAF, CEIL, 1.0f * s}, {d - s * -LEAF, CEIL, 1.0f * s});
    b.st = trim;
    for (int e = -1; e <= 1; e += 2) b.bbox({d + e * LEAF - .02f, 0, std::min(z, zi * s) - .012f}, {d + e * LEAF + .02f, DOOR_TOP, std::max(z, zi * s) + .012f});
    b.bbox({d - LEAF, DOOR_TOP - .02f, std::min(z, zi * s) - .012f}, {d + LEAF, DOOR_TOP + .02f, std::max(z, zi * s) + .012f});
    b.st = S(0x126b99, M_STEEL, .6f, 0, .2f);
    b.bbox({d - LEAF, -.02f, std::min(z, zi * s)}, {d + LEAF, .006f, std::max(z, zi * s)});
    if (!c.dead) print(b, {d + (s > 0 ? -.45f : .45f), 2.13f, z + s * .008f}, {s > 0 ? .9f : -.9f, 0, 0}, {0, .173f, 0}, tvRoll, true, {.95f, .95f, .95f}, .66f);
    b.st=S(0x0b102b,M_METAL,.22f);
    b.box({d,2.22f,z+s*.002f},{.588f,.147f,.004f});
    b.st=S(0x16faff,M_GLOW,.3f,c.dead?.06f:.56f);
    b.box({d,2.43f,z+s*.022f},{LEAF-.016f,.020f,.011f});
    b.box({d,2.01f,(zi-.028f)*s},{LEAF,.013f,.012f});
    for(float e:{-1.f,1.f})
      b.box({d+e*(LEAF+.033f),1.f,z+s*.023f},{.011f,.996f,.012f});
    // roof
    b.st = S(0x171d36, M_CORRUGATE, .55f);
    for (int e = 0; e < 5; e++) {
      const vec3 a{0, ROOFP[e][1], ROOFP[e][0] * s}, t{0, ROOFP[e + 1][1], ROOFP[e + 1][0] * s};
      s > 0 ? k.sheet({xa, a.y, a.z}, {1, 0, 0}, xb - xa, norm(t - a), len(t - a)) : k.sheet({xb, a.y, a.z}, {-1, 0, 0}, xb - xa, norm(t - a), len(t - a));
    }
  }
  b.st = S(0x313655, M_PLAIN, .38f);
  k.sheet({xa, CEIL, -1.0f}, {1, 0, 0}, xb - xa, {0, 0, 1}, 2.0f);
  b.st = S(0x6a6e70, M_METAL, .5f, 0, .3f);
  for (int e = -1; e <= 1; e += 2) b.bbox({d + e * 1.35f - .28f, CEIL - .015f, -.20f}, {d + e * 1.35f + .28f, CEIL + .01f, .20f});  // fans behind their grilles
  b.st = S(0x55595b, M_METAL, .6f, 0, .3f);
  b.bbox({d - 1.7f, 2.98f, -.7f}, {d + 1.7f, 3.12f, .7f});
  b.st = S(0x0f1631 , M_TERRAZZO, .42f, 0, .55f);
  b.st.col = b.st.col * sootK;
  k.sheet({xa, 0, -zi}, {0, 0, 1}, zi * 2, {1, 0, 0}, xb - xa);
  b.st = S(0x24211e, M_STEEL, .75f, 0, .5f);
  b.bbox({xa, -.20f, -HZ + .02f}, {xb, -.03f, HZ - .02f}, 8);
  // the two holders of the tubes; the tubes themselves are drawn when they are lit
  for (int e = -1; e <= 1; e += 2) {
    b.st = S(0x101731, M_PLAIN, .5f);
    b.bbox({d - 1.95f, CEIL - .035f, e * .66f - .11f}, {d + 1.95f, CEIL, e * .66f + .11f}, 8);
  }
  // poles and bars; what bent them is remembered as the way their middle has gone
  auto bar = [&](vec3 a, vec3 e, vec3 off, float rr) {
    b.st = S(0xc4cacc, M_METAL, .16f, 0, .6f);
    if (len(off) < .01f) return b.cyl(a, e, rr, rr, 9, false);
    vec3 last = a;
    for (int i = 1; i <= 7; i++) {
      const float t = i / 7.f;
      const vec3 p = lerpM(a, e, t) + off * (4 * t * (1 - t));
      b.cyl(last, p, rr, rr, 8, false);
      last = p;
    }
  };
  for (int s = 0; s < 2; s++)
    for (int q = 0; q < 2; q++) {
      const int i = sec * 2 + q;
      const float x = RAILX[i], z = (s ? .87f : -.87f), z2 = s ? zi : -zi;
      const vec3 off = c.pole[s * 6 + i];
      bar({x, 0, z}, {x, CEIL, z}, off, .017f);
      bar({x, .72f, z} , {x, .72f, z2}, off * .5f, .013f);
      b.st = S(0x263164, M_PLAIN, .5f);
      b.bbox({x - .012f, .12f, std::min(z, z2) + .03f}, {x + .012f, .70f, std::max(z, z2) - .01f});
    }
  for (int s = -1; s <= 1; s += 2) {
    const float a = sec == 0 ? -7.7f : RAILX[sec * 2] , e = sec == 2 ? 7.7f : RAILX[sec * 2 + 1];
    if (sec == 0) bar({a, 2.02f, s * .87f}, {RAILX[0], 2.02f, s * .87f}, {}, .016f);
    if (sec == 2) bar({RAILX[5], 2.02f, s * .87f}, {e, 2.02f, s * .87f}, {}, .016f);
    if (sec == 1) bar({-4.03f, 2.02f, s * .87f}, {-1.07f, 2.02f, s * .87f}, c.pole[s < 0 ? 2 : 8] * .4f, .016f), bar({1.07f, 2.02f, s * .87f}, {4.03f, 2.02f, s * .87f}, c.pole[s < 0 ? 3 : 9] * .4f, .016f);
  }
  if (sec != 1) bar({sec ? 2.55f : -2.55f, 0, 0}, {sec ? 2.55f : -2.55f, CEIL, 0}, c.pole[12 + (sec > 0)], .02f);
  // the ends of the car
  if (sec != 1) {
    const int e = sec ? 1 : -1;
    const float x = HX * e, xi = (HX - SKIN) * e, fe = (float)e;
    const bool cab = cabAt(c.style, e);
    for (int s = -1; s <= 1; s += 2) {
      const float a = s < 0 ? -HZ : .38f, z = s < 0 ? -.38f : HZ, w0 = s < 0 ? -1.22f : .52f, w1 = s < 0 ? -.52f : 1.22f, ai = s < 0 ? -zi : .38f, bi = s < 0 ? -.38f : zi;
      const int w = 12 + (e > 0 ? 2 : 0) + (s > 0);
      b.st = cab ? S(0x1c2024, M_PLAIN, .3f) : steel;
      k.end(a, w0, SILL + .1f, WTOP, x, fe);
      k.end(w1, z, SILL + .1f, WTOP, x, fe);
      b.st = steel;
      k.end(a, z, WTOP, EAVE, x, fe);
      b.st = rib;
      k.end(a, z, -.16f, SILL + .1f, x, fe);
      b.st = cream;
      k.end(ai, bi, 0, SILL + .1f, xi, -fe);
      k.end(ai, w0, SILL + .1f, WTOP, xi, -fe);
      k.end(w1, bi, SILL + .1f, WTOP, xi, -fe);
      k.end(ai, bi, WTOP, CEIL, xi, -fe);
      b.st = rubber;
      b.bbox({std::min(x, xi) - .008f, SILL + .07f, w0 - .03f}, {std::max(x, xi) + .008f, SILL + .1f, w1 + .03f});
      b.bbox({std::min(x, xi) - .008f, WTOP, w0 - .03f}, {std::max(x, xi) + .008f, WTOP + .03f, w1 + .03f});
      b.bbox({std::min(x, xi) - .008f, SILL + .1f, w0 - .03f}, {std::max(x, xi) + .008f, WTOP, w0});
      b.bbox({std::min(x, xi) - .008f, SILL + .1f, w1}, {std::max(x, xi) + .008f, WTOP, w1 + .03f});
      glazing(b, {x - e * .045f, SILL + .1f, w0}, {0, 0, 1}, w1 - w0, {0, 1, 0}, WTOP - SILL - .1f, c.win[w], c.star[w], c.seed * 97 + (uint32_t)w);
      if (s * e > 0) print(b, {xi - e * .01f, 1.02f, 1.18f * s}, {0, 0, -.62f * s}, {0, .74f, 0}, tvMap, true, vec3{.86f, .86f, .84f} * (1 - .8f * c.soot));
    }
    b.st = steel;
    k.end(-.38f, .38f, 1.98f, EAVE, x, fe);
    b.st = cream;
    k.end(-.38f, .38f, 1.98f, CEIL, xi, -fe);
    b.st = trim;
    for (int s = -1; s <= 1; s += 2) b.bbox({std::min(x, xi) - .01f, 0, s * .38f - .02f}, {std::max(x, xi) + .01f, 1.98f, s * .38f + .02f});
    b.bbox({std::min(x, xi) - .01f, 1.96f, -.38f}, {std::max(x, xi) + .01f, 2.0f, .38f});
    // the roof ends in a flat gable
    b.st = S(0x171d36, M_METAL, .5f, 0, .4f);
    for (int s = -1; s <= 1; s += 2)
      for (int i = 0; i < 5; i++) {
        const uint32_t v = b.vert({x, EAVE, 0}, {fe, 0, 0}, {0, 0});
        b.vert({x, ROOFP[i][1], ROOFP[i][0] * s}, {fe, 0, 0}, {0, 0});
        b.vert({x, ROOFP[i + 1][1], ROOFP[i + 1][0] * s}, {fe, 0, 0}, {0, 0});
        b.tri(v, v + 1, v + 2);
      }
    if (cab) {  // the front: a shut door to look out of, lamps, the line and where it says it goes
      b.st = S(0x1c2024, M_PLAIN, .3f);
      k.end(-.36f, .36f, 0, 1.02f, x - e * .02f, fe);
      k.end(-.36f, -.22f, 1.02f, 1.98f, x - e * .02f, fe);
      k.end(.22f, .36f, 1.02f, 1.98f, x - e * .02f, fe);
      k.end(-.22f, .22f, 1.76f, 1.98f, x - e * .02f, fe);
      b.st = cream;
      k.end(-.36f, .36f, 0, 1.02f, xi + e * .02f, -fe);
      k.end(-.36f, -.22f, 1.02f, 1.98f, xi + e * .02f, -fe);
      k.end(.22f, .36f, 1.02f, 1.98f, xi + e * .02f, -fe);
      k.end(-.22f, .22f, 1.76f, 1.98f, xi + e * .02f, -fe);
      glazing(b, {x - e * .045f, 1.02f, -.22f}, {0, 0, 1}, .44f, {0, 1, 0}, .74f, c.win[16 + (e > 0)], c.star[16 + (e > 0)], c.seed);
      print(b, {xi - e * .005f, .62f, .2f * e}, {0, 0, -.4f * e}, {0, .18f, 0}, tvCrew);
      print(b, {x + e * .012f, 2.10f, e * 1.18f}, {0, 0, -e * .98f}, {0, .188f, 0}, tvRoll, true, {1, 1, 1}, .25f);
      print(b, {x + e * .012f, 2.03f, -e * .62f}, {0, 0, -e * .36f}, {0, .36f, 0}, tvBullet, false, {1, 1, 1}, .10f);
      b.st=S(0x10172b,M_METAL,.23f);
      b.box({x+e*.046f,.76f,0},{.057f,.104f,1.32f});
      b.st=S(e>0?0x36faff:0xff1656,M_GLOW,.3f,c.dead?.04f:.86f);
      b.box({x+e*.108f,.79f,0},{.008f,.018f,1.30f});
      for(float side:{-1.f,1.f}){
        b.box({x+e*.108f,.74f,side*1.03f},{.009f,.013f,.25f});
        b.box({x+e*.025f,1.41f,side*1.33f},{.017f,.49f,.011f});
      }
      for (int s = -1; s <= 1; s += 2) {
        b.st = trim;
        b.cyl({x, .42f, s * .98f}, {x + e * .05f, .42f, s * .98f}, .19f, .17f, 16);
        b.cyl({x, .42f, s * .62f}, {x + e * .05f, .42f, s * .62f}, .13f, .12f, 14);
        b.st = e > 0 ? S(0xfff0cc, M_GLOW, .2f, 1.f) : S(0x301010, M_PLAIN, .2f);
        b.cyl({x + e * .045f, .42f, s * .98f}, {x + e * .06f, .42f, s * .98f}, .145f, .13f, 16);
        b.st = e > 0 ? S(0x401008, M_PLAIN, .2f) : S(0xff2010, M_GLOW, .3f, .8f);
        b.cyl({x + e * .045f, .42f, s * .62f}, {x + e * .06f, .42f, s * .62f}, .095f, .09f, 14);
        b.st = S(0xffb257, M_GLOW, .3f, .5f);
        b.bbox({x - .02f, 2.36f, s * 1.22f - .05f}, {x + .02f, 2.42f, s * 1.22f + .05f});
        b.st = S(0x6373ae, M_METAL, .3f, 0, .5f);  // rails to hold on to, and the wiper
        b.cyl({x + e * .05f, .95f, s * .42f}, {x + e * .05f, 1.75f, s * .42f}, .012f, .012f, 6, false);
        b.st = rubber;
        b.cyl({x + e * .03f, 1.05f, s * .87f}, {x + e * .03f, 1.62f, s * 1.08f}, .01f, .01f, 5, false);
      }
      b.st = S(0x24315a, M_STEEL, .6f, 0, .3f);  // the pilot that clears the rails
      b.bbox({x - e * .1f - .06f, -.86f, -1.2f}, {x - e * .1f + .06f, -.22f, 1.2f});
      b.st = S(0x14120f, M_PLAIN, .8f);
      for (int i = -4; i <= 4; i++) {
        const float zz = i * .27f;
        b.quad({x - e * .1f + e * .063f, -.86f, zz - e * -.06f}, {x - e * .1f + e * .063f, -.86f, zz - e * .06f}, {x - e * .1f + e * .063f, -.22f, zz + .16f - e * .06f}, {x - e * .1f + e * .063f, -.22f, zz + .16f - e * -.06f});
      }
    } else {  // an open way through, a plate over the coupler, chains at both sides
      b.st = S(0x6a6e70, M_METAL, .5f, 0, .5f);
      b.bbox({std::min(x, x + e * .27f), -.05f, -.45f}, {std::max(x, x + e * .27f), .004f, .45f});
      b.st = S(0x9ea4a8, M_METAL, .36f, 0, .45f);
      b.bbox({std::min(xi, xi - e * .05f), 0, .40f}, {std::max(xi, xi - e * .05f), 1.96f, 1.05f});  // the storm door, tied back
      b.st = S(0x8a8f92, M_METAL, .4f, 0, .6f);
      for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 3; i++) b.cyl({x, .45f + i * .35f, s * .62f}, {x + e * .25f, .38f + i * .35f, s * .62f}, .011f, .011f, 5, false);
    }
    b.st = S(0x3a3632, M_STEEL, .6f, 0, .5f);  // coupler
    b.bbox({std::min(x - e * .5f, x + e * .16f), -.62f, -.10f}, {std::max(x - e * .5f, x + e * .16f), -.42f, .10f});
    b.bbox({std::min(x + e * .06f, x + e * .24f), -.66f, -.17f}, {std::max(x + e * .06f, x + e * .24f), -.38f, .17f});
    truck(b, e * 5.35f);
    // the emergency brake hangs by the platform's side of each end
    b.st = S(0xc81a1a, M_PLAIN, .4f);
    b.bbox({xi - e * .10f - .05f, 1.62f, -.52f}, {xi - e * .10f + .05f, 1.86f, -.42f});
    b.cyl({xi - e * .10f, 1.62f, -.47f}, {xi - e * .10f, 1.42f, -.47f}, .006f, .006f, 5, false);
    b.st = S(0xe8e4d8, M_PLAIN, .4f);
    b.ball({xi - e * .10f, 1.40f, -.47f}, {.028f, .028f, .028f}, 8, 6);
    print(b, {xi - e * .152f, 1.655f, -.47f - e * .045f}, {0, 0, e * .09f}, {0, .077f, 0}, tvBrake);
  } else {  // tanks, resistors and boxes between the trucks
    b.st = S(0x2a2724, M_STEEL, .75f, 0, .5f);
    b.bbox({-2.4f, -.78f, -1.2f}, {-.7f, -.2f, -.55f});
    b.bbox({.1f, -.70f, -1.25f}, {2.3f, -.2f, -.7f});
    b.bbox({-1.6f, -.74f, .5f}, {1.9f, -.2f, 1.22f});
    b.cyl({-2.2f, -.5f, .1f}, {-.2f, -.5f, .1f}, .22f, .22f, 12);
    b.st = S(0x171513, M_PLAIN, .9f);
    for (int i = 0; i < 14; i++) b.bbox({.2f + i * .15f, -.66f, -1.262f}, {.27f + i * .15f, -.26f, -1.25f});
  }
  b.st = S(0x24211e, M_STEEL, .75f, 0, .5f);
  b.bbox({xa, -.36f, -.16f}, {xb, -.18f, .16f});
  for (const Splat &s : c.gore)
    if (s.p.x >= xa - .03f && s.p.x < xb + (sec == 2 ? .03f : .0f)) blot(b, s);
}

// ---- the tunnel between stations ----
static const float SEG = 12;
enum SegKind { SG_LAMP, SG_PLAIN, SG_WALL, SG_GHOST, SG_WORK, SG_N };
static GpuMesh segMesh[SG_N];
static void segment(Mesh &m, int kind) {  // x 0 .. SEG
  MB b(&m);
  Rng r(900 + (uint32_t)kind);
  const float W0 = 3.02f, top = 3.95f;
  auto rails = [&](float z) {
    for (int s = -1; s <= 1; s += 2) {
      b.st = S(0x6a5a4c, M_STEEL, .5f, 0, .5f);
      b.bbox({0, -1.08f, z + s * .72f - .07f}, {SEG, -1.06f, z + s * .72f + .07f}, 3);
      b.bbox({0, -1.06f, z + s * .72f - .018f}, {SEG, -.98f, z + s * .72f + .018f}, 3);
      b.st = S(0xb0b4b4, M_METAL, .25f, 0, .7f);
      b.bbox({0, -.98f, z + s * .72f - .035f}, {SEG, -.945f, z + s * .72f + .035f}, 3);
    }
    b.st = S(0x2a221a, M_WOOD, .95f);
    for (float x = .3f; x < SEG; x += .6f) b.bbox({x - .11f, -1.14f, z - 1.2f}, {x + .11f, -1.07f, z + 1.2f});
  };
  b.st = S(0x2c2824, M_CONCRETE, .95f, 0, .8f);
  b.quad({0, BED_Y, 11}, {SEG, BED_Y, 11}, {SEG, BED_Y, 2}, {0, BED_Y, 2});
  b.st = S(0x3a3632, M_CONCRETE, .9f, 0, .7f);
  b.quad({0, top, 2}, {SEG, top, 2}, {SEG, top, 11}, {0, top, 11});
  if (kind == SG_GHOST) {  // a platform nobody has swept since 1945
    b.st = S(0x5a564c, M_TERRAZZO, .8f, 0, .9f);
    b.quad({0, 0, 3.4f}, {SEG, 0, 3.4f}, {SEG, 0, -2}, {0, 0, -2});
    b.st = S(0x8a8674, M_CONCRETE, .9f, 0, .9f);
    b.quad({0, BED_Y, 3.4f}, {SEG, BED_Y, 3.4f}, {SEG, 0, 3.4f}, {0, 0, 3.4f});
    b.st = S(0xa8a28c, M_TILE, .5f, 0, 0);
    b.quad({0, 0, -2}, {SEG, 0, -2}, {SEG, 3.95f, -2}, {0, 3.95f, -2});
    b.st = S(0x2a5a48, M_TILE, .5f, 0, .5f);
    b.quad({0, 2.5f, -1.99f}, {SEG, 2.5f, -1.99f}, {SEG, 2.9f, -1.99f}, {0, 2.9f, -1.99f});
    b.quad({0, top, -2}, {SEG, top, -2}, {SEG, top, 2}, {0, top, 2});
    print(b, {4, 1.5f, -1.97f}, {4, 0, 0}, {0, 1.0f, 0}, tvGhost);
    print(b, {8.6f, .8f, -1.97f}, {3, 0, 0}, {0, .7f, 0}, tvGraf[1], false);
    b.st = S(0x5a5648, M_STEEL, .7f, 0, .4f);
    for (float x = 2; x < SEG; x += 4) {
      b.bbox({x - .13f, 0, 2.5f}, {x + .13f, top, 2.54f});
      b.bbox({x - .13f, 0, 2.76f}, {x + .13f, top, 2.80f});
      b.bbox({x - .02f, 0, 2.5f}, {x + .02f, top, 2.80f});
    }
    b.st = S(0x4a3a2a, M_WOOD, .9f);
    b.bbox({5, .4f, -1.6f}, {7, .45f, -1.2f});
    b.bbox({5.1f, 0, -1.6f}, {5.2f, .4f, -1.2f});
    b.bbox({6.8f, 0, -1.6f}, {6.9f, .4f, -1.2f});
  } else {
    b.st = S(0x242b50, M_CONCRETE, .9f, 0, .75f);
    b.quad({0, BED_Y, W0}, {SEG, BED_Y, W0}, {SEG, top, W0}, {0, top, W0});
    for (float x = 0; x < SEG; x += 3) b.bbox({x, BED_Y, W0}, {x + .22f, top, W0 + .12f}, 16);
    static const unsigned pc[4] = {0x2c2a28, 0x5a2a1c, 0x30383c, 0x1e1e20};
    for (int i = 0; i < 4; i++) {
      const float y = .7f + i * .27f + r.r(-.03f, .03f), q = i == 1 ? .06f : .03f;
      b.st = S(pc[i], M_STEEL, .6f, 0, i == 1 ? .5f : .2f);
      b.cyl({0, y, W0 + .16f}, {SEG, y, W0 + .16f}, q, q, 7, false);
    }
    // Segments move past the carriage windows during the high speed part of the ride.
    for(float side:{W0+.19f,FAR_Z-.20f}){
      b.st=S(kind==SG_LAMP?0xff206c:0x3c90ff,M_GLOW,.35f,.46f);
      b.box({SEG*.5f,1.94f,side},{SEG*.5f-.06f,.022f,.024f});
      for(int j=0;j<3;j++)
        b.cyl({.4f+j*.52f,1.61f,side},{.71f+j*.52f,.68f,side},.036f,.036f,5,false);
    }
    if (kind == SG_LAMP) {
      b.st = S(0x2a2c2c, M_STEEL, .6f);
      b.bbox({5.85f, 2.25f, W0}, {6.15f, 2.5f, W0 + .16f});
      b.st = S(0x54faff, M_GLOW, .3f, 1.f);
      b.ball({6, 2.2f, W0 + .15f}, {.08f, .11f, .08f}, 8, 6);
      b.st = S(0x9ab8ff, M_GLOW, .3f, .8f);
      b.bbox({.9f, 1.95f, W0 + .02f}, {1.05f, 2.1f, W0 + .14f});  // blue: a telephone and a switch for the current
      print(b, {8, 1.95f, W0 + .02f}, {2.4f, 0, 0}, {0, .54f, 0}, tvGraf[4], false, {1, 1, 1});
    }
    if (kind == SG_WORK) {  // a niche where a gang has left its things
      b.st = S(0xffb040, M_GLOW, .3f, 1.f);
      for (int i = 0; i < 6; i++) b.ball({1.f + i * 2, 2.9f + .15f * (i % 2), W0 + .2f}, {.05f, .07f, .05f}, 6, 5);
      b.st = S(0xe07818, M_PLAIN, .6f);
      b.bbox({3, -1.1f, W0 + .05f}, {3.5f, -.4f, W0 + .3f});
      print(b, {6.5f, .1f, W0 + .02f}, {2.8f, 0, 0}, {0, .63f, 0}, tvGraf[0], false, {1.6f, 1.6f, 1.6f});
    }
  }
  rails(TRACK_Z);
  if (kind == SG_WALL) {  // a wall between the tracks, close by
    b.st = S(0x545048, M_BRICK, .9f);
    b.quad({SEG, BED_Y, MID_Z - .15f}, {0, BED_Y, MID_Z - .15f}, {0, top, MID_Z - .15f}, {SEG, top, MID_Z - .15f});
    b.st = S(0x3a3a38, M_STEEL, .7f, 0, .3f);
    for (float x = 1; x < SEG; x += 2) b.bbox({x, BED_Y, MID_Z - .3f}, {x + .14f, top, MID_Z - .15f}, 32);
    b.st = S(0xff3018, M_GLOW, .3f, .8f);
    b.ball({3, 1.5f, MID_Z - .32f}, {.07f, .07f, .07f}, 8, 6);
    return;
  }
  rails(FAR_TRACK_Z);
  b.st = S(0x46423c, M_CONCRETE, .9f, 0, .75f);
  b.quad({SEG, BED_Y, FAR_Z}, {0, BED_Y, FAR_Z}, {0, top, FAR_Z}, {SEG, top, FAR_Z});
  for (float x = 0; x < SEG; x += 3) b.bbox({x, BED_Y, FAR_Z - .14f}, {x + .22f, top, FAR_Z}, 32);
  b.st = S(0x4a4640, M_STEEL, .65f, 0, .35f);
  for (float x = 1; x < SEG; x += 2.4f) {
    b.bbox({x - .15f, BED_Y, MID_Z - .13f}, {x + .15f, top, MID_Z - .10f});
    b.bbox({x - .15f, BED_Y, MID_Z + .10f}, {x + .15f, top, MID_Z + .13f});
    b.bbox({x - .02f, BED_Y, MID_Z - .1f}, {x + .02f, top, MID_Z + .1f});
  }
  b.bbox({0, top - .35f, MID_Z - .16f}, {SEG, top - .05f, MID_Z + .16f}, 3);
  if (kind == SG_LAMP) {
    b.st = S(0x54faff, M_GLOW, .3f, 1.f);
    b.ball({9, 2.3f, FAR_Z - .16f}, {.08f, .11f, .08f}, 8, 6);
  }
}
// What lies outside at segment n of the way: stretches of one kind, so that each has time to be seen.
static SegKind segOf(int n) {
  const int k = ((n % 46) + 46) % 46;
  if (k >= 13 && k < 18) return SG_GHOST;  // over before the train slows down: then the next station's own tunnel is outside
  if (k >= 8 && k < 11) return SG_WALL;
  if (k == 11 || k == 12) return SG_WORK;
  if (k >= 30 && k < 34) return SG_WALL;
  if (k >= 40) return SG_PLAIN;
  return k % 2 ? SG_LAMP : SG_PLAIN;
}

// ---- meshes everybody shares ----
static GpuMesh styleMesh[4][3], leafWin[3], looseMesh[LO_N], strapMesh;
static void looseShape(MB &b, int kind) {  // round its middle
  switch (kind) {
    case LO_LEAF:
      b.X = mTrans({0, -DOOR_TOP * .5f, 0});
      leafMesh(b, Hurt(), 2, 5);
      break;
    case LO_SEAT:
      b.X = mTrans({0, -.45f, -.24f});
      bucket(b, 0x275360);
      break;
    case LO_CAN:
      b.st = S(0xc81a2a, M_METAL, .25f, 0, .4f);
      b.cyl({0, -.06f, 0}, {0, .06f, 0}, .033f, .033f, 12);
      b.st = S(0xf4f4f4, M_METAL, .25f, 0, .4f);
      b.cyl({0, -.02f, 0}, {0, .015f, 0}, .0336f, .0336f, 12, false);
      break;
    case LO_CUP:
      b.st = S(0x2a5aa8, M_PLAIN, .6f);
      b.cyl({0, -.05f, 0}, {0, .05f, 0}, .028f, .04f, 12);
      b.st = S(0xe8dcc0, M_PLAIN, .6f);
      b.cyl({0, .047f, 0}, {0, .056f, 0}, .042f, .042f, 12);
      break;
    case LO_PAPER:
      b.st = S(0xcfc9b8, M_PLAIN, .9f);
      b.bbox({-.19f, -.012f, -.14f}, {.19f, .012f, .14f});
      b.st = S(0x2a2a2a, M_PLAIN, .9f);
      b.bbox({-.16f, .012f, -.12f}, {.16f, .0135f, -.08f});
      for (int i = 0; i < 6; i++) b.bbox({-.16f, .012f, -.05f + i * .028f}, {.0f, .0133f, -.036f + i * .028f});
      b.st = S(0x7a7a7a, M_PLAIN, .9f);
      b.bbox({.03f, .012f, -.05f}, {.16f, .0133f, .10f});
      break;
    case LO_CASE:
      b.st = S(0x3a2416, M_PLAIN, .45f);
      b.roundBox({0, 0, 0}, {.22f, .16f, .055f}, .02f);
      b.st = S(0xb8a050, M_METAL, .3f, 0, .6f);
      b.bbox({-.13f, .13f, -.06f}, {-.09f, .155f, .06f});
      b.bbox({.09f, .13f, -.06f}, {.13f, .155f, .06f});
      b.st = S(0x24160c, M_PLAIN, .5f);
      b.tube({{-.06f, .16f, 0}, {-.05f, .20f, 0}, {.05f, .20f, 0}, {.06f, .16f, 0}}, .01f, 6);
      break;
    case LO_SHEET: {
      Hurt h;
      h.dent({.1f, .1f, 0}, {0, 0, .14f}, .5f);
      h.dent({-.3f, -.2f, 0}, {0, 0, -.10f}, .4f);
      h.hole({.45f, .32f, 0}, {0, 0, 1}, .22f);
      h.hole({-.42f, .30f, 0}, {0, 0, 1}, .16f);
      b.st = S(0xa8aeb0, M_CORRUGATE, .4f);
      Skin{b, h, .2f}.side(-.45f, .45f, -.35f, .35f, .012f, 1);
      b.st = S(0xbdb49e, M_PLAIN, .5f);
      Skin{b, h, .3f}.side(-.45f, .45f, -.35f, .35f, -.012f, -1);
      break;
    }
    case LO_POLE:
      b.st = S(0xc4cacc, M_METAL, .16f, 0, .6f);
      b.cyl({0, -.7f, 0}, {.05f, 0, 0}, .017f, .017f, 9);
      b.cyl({.05f, 0, 0}, {0, .7f, .03f}, .017f, .017f, 9);
      break;
    case LO_TUBE:
      b.st = S(0xe8ece8, M_PLAIN, .2f);
      b.cyl({-.5f, 0, 0}, {.5f, 0, 0}, .016f, .016f, 8);
      break;
    default:
      b.st = S(0x1a1a1c, M_PLAIN, .5f);
      b.roundBox({0, -.02f, 0}, {.13f, .035f, .045f}, .02f);
      b.roundBox({-.06f, .03f, 0}, {.06f, .035f, .04f}, .02f);
  }
}
static const vec3 LOOSEH[LO_N] = {{.32f, 1.f, .03f}, {.22f, .24f, .22f}, {.033f, .06f, .033f}, {.038f, .052f, .038f}, {.19f, .014f, .14f}, {.22f, .16f, .055f}, {.45f, .35f, .035f}, {.03f, .7f, .03f}, {.5f, .016f, .016f}, {.13f, .05f, .045f}};
static const float LOOSEM[LO_N] = {48, 6, .03f, .03f, .15f, 3, 9, 5, .3f, .5f};
static void trainMeshes() {
  static bool done = false;
  if (done) return;
  done = true;
  Mesh m;
  for (int s = 0; s < 4; s++) {
    static Car c;
    c = Car();
    c.style = s;
    c.seed = 11 + (uint32_t)s * 5;
    for (int k = 0; k < 3; k++) {
      m.clear();
      carMesh(m, c, k);
      styleMesh[s][k].upload(m);
    }
  }
  for (int w = 0; w < 3; w++) {
    m.clear();
    MB b(&m);
    leafMesh(b, Hurt(), w, 77);
    leafWin[w].upload(m);
  }
  for (int k = 0; k < LO_N; k++) {
    m.clear();
    MB b(&m);
    looseShape(b, k);
    looseMesh[k].upload(m);
  }
  m.clear();
  {
    MB b(&m);
    b.st = S(0xb8bcbe, M_METAL, .25f, 0, .5f);  // hangs from the bar at its origin
    b.bbox({-.016f, -.10f, -.02f}, {.016f, .02f, .02f});
    b.st = S(0x24282a, M_PLAIN, .45f);
    b.cyl({0, -.10f, 0}, {-.075f, -.25f, 0}, .011f, .011f, 7);
    b.cyl({0, -.10f, 0}, {.075f, -.25f, 0}, .011f, .011f, 7);
    b.cyl({-.08f, -.25f, 0}, {.08f, -.25f, 0}, .014f, .014f, 8);
  }
  strapMesh.upload(m);
  for (int k = 0; k < SG_N; k++) {
    m.clear();
    segment(m, k);
    segMesh[k].upload(m);
  }
}

void trainReady() { trainMeshes(); }

// ---- bodies ----
static bool tornAt(const Hurt &h, vec3 p, float grow = .9f) {
  for (const Wound &w : h.w)
    if (w.r >= .06f && len2(w.p - p) < w.r * w.r * grow * grow) return true;
  return false;
}
static void dropBody(uint32_t &id, vec3 at) {  // the space may have been emptied and filled again behind our back: only what is where ours was is ours
  if (id && space.has(id) && len(space.get(id).p - at) < 2.5f) space.remove(id);
  id = 0;
}
static void shellBody(Car &c) {
  static phys::Space::Piece q[160];
  int n = 0;
  auto add = [&](vec3 lo, vec3 hi) {
    if (n < 160) q[n++] = {(hi - lo) * .5f, (lo + hi) * .5f, quat()};
  };
  auto panel = [&](vec3 lo, vec3 hi) {
    if (!tornAt(c.hurt, (lo + hi) * .5f)) add(lo, hi);
  };
  const float zi = HZ - SKIN;
  add({-HX - .26f, -.16f, -zi}, {0, 0, zi});
  add({0, -.16f, -zi}, {HX + .26f, 0, zi});
  add({-HX, -.16f, -HZ}, {HX, 0, -zi});
  add({-HX, -.16f, zi}, {HX, 0, HZ});
  add({-HX + .3f, -.92f, -1.15f}, {HX - .3f, -.18f, 1.15f});
  for (int k = 0; k < 6; k++)
    for (int s = -1; s <= 1; s += 2) panel({-HX + k * 2.6f, CEIL, s < 0 ? -HZ : 0}, {-HX + k * 2.6f + 2.6f, 2.95f, s < 0 ? 0 : HZ});
  for (int s = -1; s <= 1; s += 2) {
    const float a = s < 0 ? -HZ : zi, z = s < 0 ? -zi : HZ;
    for (int i = 0; i < 6; i++) {
      const float x0 = BAYX[i][0], x1 = BAYX[i][1], g0 = PANEX[i][0], g1 = PANEX[i][1], w = (x1 - x0) / 3;
      const int wi = (s < 0 ? 0 : 6) + i;
      for (int k = 0; k < 3; k++) panel({x0 + k * w, 0, a}, {x0 + k * w + w, SILL, z});
      panel({x0, SILL, a}, {g0, WTOP, z});
      panel({g1, SILL, a}, {x1, WTOP, z});
      panel({x0, WTOP, a}, {x1, CEIL, z});
      if (c.win[wi] < 2) add({g0, SILL, (s < 0 ? -HZ : HZ) - s * .06f - .01f}, {g1, WTOP, (s < 0 ? -HZ : HZ) - s * .06f + .03f});
      for (int k = 0; k < 3; k++)
        if (!(c.seat[wi] >> k & 1)) add({seatX(i, k) - .23f, 0, s < 0 ? -zi : .93f}, {seatX(i, k) + .23f, .44f, s < 0 ? -.93f : zi});
    }
    for (float d : DOORS) panel({d - LEAF, DOOR_TOP, a}, {d + LEAF, CEIL, z});
  }
  for (int e = -1; e <= 1; e += 2) {
    const float a = e < 0 ? -HX : HX - SKIN, x = e < 0 ? -HX + SKIN : HX;
    for (int s = -1; s <= 1; s += 2) {
      const float z0 = s < 0 ? -HZ : .38f, z1 = s < 0 ? -.38f : HZ;
      panel({a, 0, z0}, {x, SILL + .1f, z1});
      panel({a, WTOP, z0}, {x, CEIL, z1});
      if (c.win[12 + (e > 0 ? 2 : 0) + (s > 0)] < 2) add({a, SILL + .1f, z0}, {x, WTOP, z1});
    }
    add({a, 1.98f, -.38f}, {x, CEIL, .38f});
    if (cabAt(c.style, e)) panel({a, 0, -.38f}, {x, 1.98f, .38f});
  }
  phys::Spec sp;
  sp.layer = phys::MOVER;
  sp.user = U_TRAIN;
  sp.sub = (int)(&c - car);
  sp.friction = .7f;
  const uint32_t old = c.shell;
  c.shell = space.boxes(q, n, c.p, c.q, sp);
  if (old) space.remove(old);
  c.reshape = false;
}
static vec3 leafAt(const Car &c, int i) {  // the middle of a leaf's foot, in the car
  const int door = i % 6 / 2;
  const float s = i % 2 ? 1.f : -1.f;
  return {DOORS[door] + s * (LEAF * .5f + SLIDE * c.leaf[i].open), 0, (i < 6 ? -1.f : 1.f) * (HZ - .045f)};
}
static void leafBody(Car &c, int i) {
  Leaf &l = c.leaf[i];
  if (l.gone) return;
  phys::Spec sp;
  sp.layer = phys::MOVER;
  sp.user = U_TRAIN;
  sp.sub = 100 + (int)(&c - car) * 16 + i;
  l.body = space.box({LEAF * .5f, DOOR_TOP * .5f, .03f}, c.out(leafAt(c, i) + vec3{0, DOOR_TOP * .5f, 0}), c.q, sp);
}
static void carBodies(Car &c) {
  c.shell = 0;
  shellBody(c);
  for (int i = 0; i < 12; i++) c.leaf[i].body = 0, leafBody(c, i);
}
static void carGone(Car &c) {
  if (c.on) {
    dropBody(c.shell, c.p);
    for (int i = 0; i < 12; i++) dropBody(c.leaf[i].body, c.out(leafAt(c, i) + vec3{0, 1, 0}));
  }
  c.on = false;
  c.shell = 0;
  for (Leaf &l : c.leaf) l.body = 0;
}
static int looseNew(int kind, vec3 p, quat q, vec3 v, vec3 w, int carI, int variant = 0) {
  Loose &o = loose[looseTurn];
  const int id = looseTurn;
  looseTurn = (looseTurn + 1) % LOOSE;
  if (o.kind >= 0) dropBody(o.body, o.p);
  phys::Spec sp;
  sp.layer = kind == LO_LEAF || kind == LO_SEAT || kind == LO_CASE || kind == LO_SHEET || kind == LO_POLE ? phys::PROP : phys::DEBRIS;
  sp.mass = LOOSEM[kind];
  sp.user = U_TRAIN;
  sp.sub = 1000 + id;
  sp.v = v;
  sp.w = w;
  sp.friction = kind == LO_CAN || kind == LO_CUP ? .35f : .6f;
  sp.bounce = kind == LO_CAN ? .35f : .15f;
  sp.spinDrag = kind == LO_CAN || kind == LO_CUP ? .12f : .2f;
  o.kind = kind, o.car = carI, o.variant = variant, o.p = p, o.q = q;
  const vec3 h = LOOSEH[kind];
  o.body = kind == LO_CAN || kind == LO_CUP ? space.cylinder(h.x, h.y, p, q, sp) : space.box(h, p, q, sp);
  return id;
}
static void looseClear(bool wreck) {
  for (Loose &o : loose)
    if (o.kind >= 0 && (wreck || o.car < CARS)) {
      dropBody(o.body, o.p);
      o.kind = -1;
    }
}
static void soundAt(int sfx, vec3 p, float vol, float pitch = 1) { snd.at(sfx, p, vol, pitch); }

// ---- a car as it comes from the yard ----
static void carFresh(int i, uint32_t seed) {
  Car &c = car[i];
  Rng r(seed * 13 + (uint32_t)i * 101);
  c.on = true;
  c.dead = i >= CARS;
  c.style = i == CARS - 1 ? 2 : i == 0 ? 3 : i % 2;
  c.seed = 11 + (uint32_t)c.style * 5;
  memset(c.win, 0, sizeof c.win), memset(c.tube, 0, sizeof c.tube), memset(c.seat, 0, sizeof c.seat), memset(c.sore, 0, sizeof c.sore);
  for (vec3 &p : c.pole) p = {};
  for (vec2 &s : c.star) s = {.5f, .5f};
  c.hurt.clear();
  c.gore.clear();
  c.soot = c.fire = c.list = c.listTo = c.rockets = c.flick = 0;
  c.power = 1;
  for (Leaf &l : c.leaf) l.open = 0, l.win = 0, l.gone = l.mine = l.dirty = false, l.hp = 1, l.body = 0, l.hurt.clear();
  for (Rider &p : c.rider) p.bay = -1;
  for (int k = 0; k < 3; k++) c.dirty[k] = c.mine[k] = false;
  for (int k = 0; k < 2; k++)
    if (r.chance(.55f)) c.tube[r.i(6)] = (uint8_t)(1 + r.i(2));
}
static void seatRider(Car &c, int slot, int bay, int k, int side, uint32_t seed) {
  Rider &p = c.rider[slot];
  Rng r(seed);
  p.bay = bay, p.k = k, p.side = side, p.stare = 0, p.told = r.chance(.4f);
  p.slump = r.chance(.5f) ? 1.f : -1.f;
  p.look = Look();
  p.look.skin = lerpM(vec3{.52f, .50f, .42f}, vec3{.40f, .36f, .30f}, r.f());
  p.look.top = vec3{r.r(.1f, .5f), r.r(.1f, .45f), r.r(.1f, .5f)};
  p.look.pants = {.10f, .11f, .15f};
  p.look.shoe = {.05f, .04f, .04f};
  p.look.hair = vec3{.10f, .07f, .05f} * r.r(.4f, 2.f);
  p.look.topT = r.chance(.5f) ? 4 : 2;
  p.look.longS = true;
  const vec3 hip{seatX(bay, k), .45f, side * (HZ - SKIN - .24f)};
  p.sk = walkSkel(hip, side < 0 ? PI / 2 : -PI / 2, 0, 0, 0, 0, true, p.look, (int)seed % 50);
  const vec3 o = p.sk.j[J_PELVIS], fwd{0, 0, (float)-side};
  const quat lean = qmul(qaxis({0, 0, 1}, -p.slump * .42f), qaxis(cross(vec3{0, 1, 0}, fwd), .18f));
  for (int j : {J_CHEST, J_NECK, J_HEAD, J_LOOK, J_SHL, J_ELL, J_HAL, J_SHR, J_ELR, J_HAR, J_PML, J_PMR}) p.sk.j[j] = o + qrot(lean, p.sk.j[j] - o);
  const quat nod = qmul(qaxis({0, 0, 1}, -p.slump * .5f), qaxis(cross(vec3{0, 1, 0}, fwd), .7f));
  for (int j : {J_HEAD, J_LOOK}) p.sk.j[j] = p.sk.j[J_NECK] + qrot(nod, p.sk.j[j] - p.sk.j[J_NECK]);
  // what he left on the wall and the floor
  c.gore.push_back({{hip.x + p.slump * .1f, 1.12f, side * (HZ - SKIN)}, {0, 0, (float)-side}, .24f, .3f, seed});
  c.gore.push_back({{hip.x + p.slump * .3f, 0, side * .62f}, {0, 1, 0}, .42f, .8f, seed + 1});
  c.gore.push_back({{hip.x + p.slump * .9f, 0, side * .3f}, {0, 1, 0}, .16f, .8f, seed + 2});
}
static void allDirty(Car &c) {
  for (int k = 0; k < 3; k++) c.dirty[k] = true;
}
static void placeCar(int i, vec3 p, quat q) { car[i].p = car[i].was = p, car[i].q = car[i].wasQ = q; }
static void trainPose() {
  for (int i = 0; i < CARS; i++) {
    Car &c = car[i];
    c.was = c.p, c.wasQ = c.q;
    c.p = {tr.X + (i - (CARS - 1) * .5f) * PITCH, -fabsf(c.list) * .9f, TRACK_Z};
    c.q = qaxis({1, 0, 0}, c.list);
  }
}
static void trainMake(uint32_t seed) {  // a new one, at tr.X
  looseClear(false);
  Rng r(seed);
  for (int i = 0; i < CARS; i++) {
    carGone(car[i]);
    carFresh(i, seed);
  }
  trainPose();
  trainPose();
  const int a = 1 + r.i(2);
  seatRider(car[a], 0, 1 + r.i(4), r.i(3), 1, seed * 3 + 5);
  seatRider(car[3], 0, 1 + r.i(4), r.i(3), r.chance(.5f) ? 1 : -1, seed * 5 + 9);
  allDirty(car[a]), allDirty(car[3]);
  car[a].tube[r.i(6)] = 1;
  car[3].tube[r.i(6)] = 2;
  car[3].tube[r.i(6)] = 1;
  car[4].gore.push_back({{3.1f, 0, .2f}, {0, 1, 0}, .5f, .5f, seed + 40});  // somebody was dragged through here
  car[4].gore.push_back({{3.9f, 0, .1f}, {0, 1, 0}, .3f, .5f, seed + 41});
  car[4].gore.push_back({{4.6f, 0, -.1f}, {0, 1, 0}, .22f, .5f, seed + 42});
  allDirty(car[4]);
  for (int i = 0; i < CARS; i++) carBodies(car[i]);
  for (int i = 0; i < CARS; i++) {
    static const int what[] = {LO_CAN, LO_PAPER, LO_CUP, LO_CASE, LO_CAN, LO_SHOE};
    for (int k = 0; k < 4; k++) {
      const int w = what[(i * 2 + k + r.i(2)) % 6];
      const bool rolls = w == LO_CAN || (w == LO_CUP && k & 1);  // lying across the car: it runs to and fro as the train brakes and pulls away
      looseNew(w, car[i].out({r.r(-6.5f, 6.5f), (rolls ? LOOSEH[w].x : LOOSEH[w].y) + .02f, r.r(-.6f, .6f)}), rolls ? qmul(qaxis({0, 1, 0}, r.r(-.3f, .3f)), qaxis({1, 0, 0}, PI / 2)) : qaxis({0, 1, 0}, r.r(0, TAU)), {tr.V, 0, 0}, {}, i);
    }
  }
}

// ---- what breaks ----
static void glassOut(Car &c, int i, vec3 at, vec3 d, bool all, bool his = true) {  // his: it goes on his bill
  if (c.win[i] > 1) return;
  const int sec = i < 12 ? i % 6 / 2 : i < 14 || i == 16 ? 0 : 2;
  vec3 mid, n;
  if (i < 12) {
    const int bay = i % 6;
    mid = {(PANEX[bay][0] + PANEX[bay][1]) * .5f, (SILL + WTOP) * .5f, i < 6 ? -HZ : HZ};
    n = {0, 0, i < 6 ? -1.f : 1.f};
    c.star[i] = {clampf((at.x - PANEX[bay][0]) / (PANEX[bay][1] - PANEX[bay][0]), .06f, .94f), clampf((at.y - SILL) / (WTOP - SILL), .06f, .94f)};
  } else {
    const float e = sec ? 1.f : -1.f;
    mid = {e * HX, 1.4f, i >= 16 ? 0 : i % 2 ? .87f : -.87f};
    n = {e, 0, 0};
    c.star[i] = i >= 16 ? vec2{.5f, .5f} : vec2{clampf((at.z - mid.z) / .7f + .5f, .06f, .94f), clampf((at.y - 1) / .84f, .06f, .94f)};
  }
  c.win[i] = all ? 2 : (uint8_t)(c.win[i] + 1);
  c.dirty[sec] = true;
  const vec3 wn = qrot(c.q, n) * (dot(d, qrot(c.q, n)) > 0 ? 1.f : -1.f);
  if (c.win[i] == 2) {
    c.reshape = true;
    for (int k = 0; k < 5; k++) {
      const vec3 o = i < 12 ? vec3{(k - 2) * .24f, ((k * 7) % 5 - 2) * .16f, 0} : vec3{0, ((k * 7) % 5 - 2) * .16f, (k - 2) * .12f};
      fxGlass(c.out(mid + o), wn, 1.4f);
    }
    soundAt(SX_GLASSPANE, c.out(mid), .9f, .9f + .2f * trRnd.f());
    if (his) broke(180, c.out(mid));
  } else {
    fxGlass(c.out(at), -wn, .35f);
    soundAt(SX_GLASS, c.out(at), .35f, 1.5f);
  }
}
static void seatOff(Car &c, int w, int k, vec3 push) {
  if (c.seat[w] >> k & 1) return;
  c.seat[w] |= (uint8_t)(1 << k);
  c.dirty[w % 6 / 2] = true;
  c.reshape = true;
  const float s = w < 6 ? -1.f : 1.f;
  const vec3 l{seatX(w % 6, k), .5f, s * (HZ - SKIN - .3f)};
  looseNew(LO_SEAT, c.out(l), qmul(c.q, s > 0 ? qaxis({0, 1, 0}, PI) : quat()), vec3{tr.ride == 2 ? 0 : tr.V, 0, 0} * (c.dead ? 0.f : 1.f) + push + vec3{0, 1.5f, -s * 1.2f}, trRnd.dir() * 6, (int)(&c - car), (w + k) % 2);
  broke(60, c.out(l));
}
static void tubeOut(Car &c, int i) {
  if (c.tube[i] == 2) return;
  c.tube[i] = 2;
  const vec3 l{DOORS[i % 3], CEIL - .06f, i < 3 ? -.66f : .66f};
  fxSparks(c.out(l), {0, -1, 0}, 1.2f);
  fxGlass(c.out(l), {0, -1, 0}, .5f);
  soundAt(SX_LAMPPOP, c.out(l), .7f);
  broke(35, c.out(l));
}
static void leafOff(Car &c, int i, vec3 v) {
  Leaf &l = c.leaf[i];
  if (l.gone) return;
  const vec3 p = c.out(leafAt(c, i) + vec3{0, DOOR_TOP * .5f, 0});
  dropBody(l.body, p);
  l.gone = true;
  looseNew(LO_LEAF, p + norm(v) * .12f, c.q, v, trRnd.dir() * 5, (int)(&c - car));
  fxSparks(p, norm(v), 2);
  soundAt(SX_CRASH, p, .9f, 1.1f);
  broke(900, p);
}
static void splatter(vec3 w, vec3 n, float r) {  // blood on a car, which takes it along
  for (Car &c : car) {
    if (!c.on) continue;
    const vec3 l = c.in(w);
    if (fabsf(l.x) > HX + .3f || fabsf(l.z) > HZ + .3f || l.y < -1 || l.y > 3.2f) continue;
    if (c.gore.size() > 40) c.gore.erase(c.gore.begin());
    c.gore.push_back({l, qrot(qconj(c.q), n), r, .9f, trRnd.next()});
    c.dirty[l.x < -2.55f ? 0 : l.x < 2.55f ? 1 : 2] = true;
    return;
  }
}
static int secOf(float x) { return x < -2.55f ? 0 : x < 2.55f ? 1 : 2; }
void trainShot(const phys::Hit &h, vec3 d, int arm, float power) {
  if (h.sub >= 1000) {
    Loose &o = loose[std::min(h.sub - 1000, LOOSE - 1)];
    if (o.kind < 0) return;
    space.push(o.body, d * (LOOSEM[o.kind] * std::min(6.f, 1.5f + 8 * power / std::max(.2f, LOOSEM[o.kind]))), h.p);
    fxSparks(h.p, h.n, .4f);
    return;
  }
  const bool blunt = arm == AR_BAT;
  if (h.sub >= 100) {
    const int ci = (h.sub - 100) / 16, li = (h.sub - 100) % 16;
    if (ci >= ALLCARS || li >= 12) return;
    Car &c = car[ci];
    Leaf &l = c.leaf[li];
    if (l.gone) return;
    const vec3 q = c.in(h.p) - leafAt(c, li), n = qrot(qconj(c.q), d);
    l.dirty = true;
    if (l.win < 2 && fabsf(q.x) < .19f && q.y > .98f && q.y < 1.74f) {
      l.win = blunt || l.win ? 2 : 1;
      fxGlass(h.p, h.n, l.win == 2 ? 1.6f : .5f);
      soundAt(SX_GLASS, h.p, l.win == 2 ? .7f : .3f, 1.2f);
      if (l.win == 2) broke(90, h.p);
      return;
    }
    if (blunt)
      l.hurt.dent({q.x, q.y, 0}, {0, 0, n.z * .07f}, .34f);
    else
      l.hurt.hole({q.x, q.y, 0}, {0, 0, n.z > 0 ? 1.f : -1.f}, .015f + .011f * std::min(power, 2.f));
    fxSparks(h.p, h.n, .8f);
    soundAt(blunt ? SX_CLANK : SX_METALHIT1 + trRnd.i(3), h.p, .5f, .9f + .2f * trRnd.f());
    l.hp -= (blunt ? .22f : .035f) * power;
    if (l.hp <= 0) leafOff(c, li, d * 5 + vec3{0, 1, 0});
    return;
  }
  if (h.sub < 0 || h.sub >= ALLCARS || !car[h.sub].on || (tr.ride == 2 && h.sub >= CARS)) return;
  Car &c = car[h.sub];
  const vec3 l = c.in(h.p), n = qrot(qconj(c.q), d), hn = qrot(qconj(c.q), h.n);
  const float r = .015f + .011f * std::min(power, 2.4f);
  const int sec = secOf(l.x);
  for (const Rider &p : c.rider)  // he has no body of his own, so ask before the seat behind him
    if (p.bay >= 0 && !blunt)
      for (int j : {J_HEAD, J_CHEST, J_PELVIS})
        if (const vec3 e = p.sk.j[j] - l; len(e - n * dot(e, n)) < (j == J_HEAD ? .13f : .22f) && dot(e, n) < .05f && dot(e, n) > -.8f) {
          fxBlood(c.out(p.sk.j[j]), d, 1.6f);
          splatter(h.p, h.n, trRnd.r(.10f, .22f));
          soundAt(SX_FLESH1 + trRnd.i(3), h.p, .7f);
          return;
        }
  if (fabsf(l.x) > HX - .3f && fabsf(l.z + .47f) < .14f && l.y > 1.3f && l.y < 1.9f) pullT = gTime, pullShot = true;
  if (fabsf(l.z) > HZ - .16f && l.y > -.2f && l.y < EAVE) {
    for (int i = 0; i < 6; i++)
      if (l.y > SILL && l.y < WTOP && l.x > PANEX[i][0] && l.x < PANEX[i][1]) {
        const int w = (l.z < 0 ? 0 : 6) + i;
        if (c.win[w] < 2) return glassOut(c, w, l, d, blunt);
      }
    const vec3 p{l.x, l.y, (HZ - SKIN * .5f) * sgn(l.z)};
    if (blunt)
      c.hurt.dent(p, {0, 0, n.z * .06f}, .38f);
    else
      c.hurt.hole(p, {0, 0, n.z > 0 ? 1.f : -1.f}, r);
    c.dirty[sec] = true;
  } else if (fabsf(l.x) > HX - .16f && l.y > -.2f && l.y < EAVE) {
    const int e = l.x > 0;
    if (l.y > SILL + .1f && l.y < WTOP && fabsf(l.z) > .5f && fabsf(l.z) < 1.24f) {
      const int w = 12 + e * 2 + (l.z > 0);
      if (c.win[w] < 2) return glassOut(c, w, l, d, blunt);
    }
    if (cabAt(c.style, e ? 1 : -1) && fabsf(l.z) < .22f && l.y > 1.02f && l.y < 1.76f && c.win[16 + e] < 2) return glassOut(c, 16 + e, l, d, blunt);
    if (!blunt) c.hurt.hole({(HX - SKIN * .5f) * sgn(l.x), l.y, l.z}, {n.x > 0 ? 1.f : -1.f, 0, 0}, r);
    c.dirty[sec] = true;
  } else if (l.y > CEIL - .1f) {
    if (fabsf(fabsf(l.z) - .66f) < .2f && fabsf(l.x - DOORS[sec]) < 1.95f) tubeOut(c, sec + (l.z > 0 ? 3 : 0));
    if (hn.y < 0 || l.y > 2.8f) c.hurt.hole({l.x, l.y > 2.7f ? l.y : CEIL, l.z}, {0, n.y > 0 ? 1.f : -1.f, 0}, r);
    c.dirty[sec] = true;
  } else if (l.y > .06f && fabsf(l.z) > .8f) {
    int bay = 0;
    float best = 9;
    int seat = 0;
    for (int i = 0; i < 6; i++)
      for (int k = 0; k < 3; k++)
        if (fabsf(l.x - seatX(i, k)) < best) best = fabsf(l.x - seatX(i, k)), bay = i, seat = k;
    const int w = (l.z < 0 ? 0 : 6) + bay;
    fxTile(h.p, h.n, {.85f, .42f, .10f}, .6f);
    if (++c.sore[w] >= (blunt || power > 1.5f ? 2 : 4)) c.sore[w] = 0, seatOff(c, w, seat, d * 3);
    return;
  } else
    fxDecal(DC_HOLE, h.p, h.n, .03f, {1, 1, 1});
  fxSparks(h.p, h.n, blunt ? 1.4f : .9f);
  if (trRnd.chance(blunt ? 1.f : .5f)) soundAt(blunt ? SX_CLANK : trRnd.chance(.3f) ? SX_RICO1 + trRnd.i(3) : SX_METALHIT1 + trRnd.i(3), h.p, .5f, .9f + .2f * trRnd.f());
  broke(blunt ? 15 : 4, h.p);
}
void trainBlast(vec3 p, float r, float power) {
  for (int ci = 0; ci < ALLCARS; ci++) {
    Car &c = car[ci];
    if (!c.on) continue;
    const vec3 l = c.in(p), near_{clampf(l.x, -HX, HX), clampf(l.y, -.2f, 3.f), clampf(l.z, -HZ, HZ)};
    const float D = len(l - near_);
    if (D > r) continue;
    const float k = power * (1 - D / r), R = (.45f + .30f * sqrtf(std::max(power, .1f))) * std::min(1.35f, r / 3.5f);
    const bool inside = D < .05f && fabsf(l.z) < HZ - .1f && l.y > 0 && l.y < CEIL;
    auto tear = [&](vec3 at, vec3 n) {  // open the skin there and crumple what is round it
      const float gap = len(l - at), q = std::min(1.2f, power) * (1 - gap / (R * 3.2f));
      if (q <= 0) return;
      if (gap < R * 1.9f && !tornAt(c.hurt, at, .5f)) {
        c.hurt.hole(at, n, R * (1.15f - .35f * gap / (R * 1.9f)) * trRnd.r(.85f, 1.1f));
        for (int e = 0; e < 2; e++) looseNew(LO_SHEET, c.out(at + n * .25f + trRnd.dir() * .2f), qmul(c.q, qaxis(trRnd.dir(), trRnd.r(0, 3))), qrot(c.q, n * trRnd.r(3, 7) + trRnd.dir() * 2.5f) + vec3{0, 2, 0}, trRnd.dir() * 9, ci);
        fxSparks(c.out(at), qrot(c.q, n), 3);
        broke(650, c.out(at));
      }
      c.hurt.dent(at, n * (.34f * q), R * 2.6f);
    };
    const float sx = inside ? 1.f : -1.f;  // from within the skin goes out, from without it goes in
    if (fabsf(l.x) < HX + r * .4f) {
      const float x = clampf(l.x, -HX + .3f, HX - .3f), y = clampf(l.y, .3f, 2.2f);
      if (inside || l.z < 0) tear({x, y, -HZ + SKIN * .5f}, {0, 0, -1.f * sx});
      if (inside || l.z > 0) tear({x, y, HZ - SKIN * .5f}, {0, 0, 1.f * sx});
      if (inside || l.y > 2.3f) tear({x, 2.7f, clampf(l.z, -1, 1)}, {0, 1.f * sx, 0});
    }
    if (fabsf(l.x) > HX - R * 2) tear({sgn(l.x) * (HX - SKIN * .5f), clampf(l.y, .4f, 2.0f), clampf(l.z, -1, 1)}, {sgn(l.x) * (inside ? 1.f : fabsf(l.x) > HX ? -1.f : 1.f), 0, 0});
    for (int i = 0; i < 18; i++) {
      if (i >= 16 && !cabAt(c.style, i == 16 ? -1 : 1)) continue;
      const vec3 w = i < 12 ? vec3{(PANEX[i % 6][0] + PANEX[i % 6][1]) * .5f, 1.4f, i < 6 ? -HZ : HZ} : vec3{(i < 14 || i == 16) ? -HX : HX, 1.4f, i >= 16 ? 0.f : i % 2 ? .87f : -.87f};
      const float q = len(w - l);
      if (q < r * 1.05f)
        glassOut(c, i, w, qrot(c.q, w - l), true);
      else if (q < r * 1.8f && c.win[i] == 0)
        glassOut(c, i, w + vec3{trRnd.r(-.4f, .4f), trRnd.r(-.3f, .3f), 0}, qrot(c.q, w - l), false);
    }
    for (int i = 0; i < 12; i++) {
      Leaf &f = c.leaf[i];
      if (f.gone) continue;
      const vec3 a = leafAt(c, i) + vec3{0, 1, 0};
      const float q = len(a - l);
      if (q > r * 1.2f) continue;
      const vec3 to = qrot(c.q, norm(a - l + vec3{0, .15f, 0}));
      f.hp -= 1.7f * k * (1.2f - q / r);
      if (f.hp <= 0)
        leafOff(c, i, to * (5 + 9 * power * (1.2f - q / r)));
      else {
        f.hurt.dent({trRnd.r(-.15f, .15f), trRnd.r(.5f, 1.5f), 0}, {0, 0, sgn(a.z - l.z) * .16f}, .7f);
        f.win = 2, f.dirty = true;
      }
    }
    for (int w = 0; w < 12; w++)
      for (int s = 0; s < 3; s++) {
        const vec3 a{seatX(w % 6, s), .5f, w < 6 ? -1.1f : 1.1f};
        const float q = len(a - l);
        if (q < r * .75f && (inside || q < r * .4f)) seatOff(c, w, s, qrot(c.q, norm(a - l + vec3{0, .6f, 0})) * (4 * power + 2));
      }
    for (int i = 0; i < 14; i++) {
      const vec3 a = i < 12 ? vec3{RAILX[i % 6], 1.2f, i < 6 ? -.87f : .87f} : vec3{i == 12 ? -2.55f : 2.55f, 1.2f, 0};
      const float q = len(a - l);
      if (q < r && (inside || q < r * .5f)) {
        c.pole[i] += flat(norm(a - l)) * (.5f * k * (1 - q / r) + .05f);
        if (len(c.pole[i]) > .5f) c.pole[i] = norm(c.pole[i]) * .5f;
      }
    }
    for (int i = 0; i < 6; i++)
      if (const float q = len(vec3{DOORS[i % 3], CEIL, i < 3 ? -.66f : .66f} - l); q < r * .9f)
        tubeOut(c, i);
      else if (q < r * 2 && !c.tube[i])
        c.tube[i] = 1;
    c.rockets += D < 1.6f ? power * (inside ? 1.2f : 1.f) : 0;
    c.soot = std::min(.75f, c.soot + .16f * k);
    c.flick = 1.5f;
    if (c.rockets > 2.4f && c.fire <= 0) {
      c.fire = 45;
      c.listTo = (l.z < 0 ? 1.f : -1.f) * .075f;
      for (uint8_t &t : c.tube) t = 2;
      broke(12000, c.out({0, 1, 0}));
      callout("CAR WRITTEN OFF", c.out({0, 2, -HZ}), 0xff7030);
      soundAt(SX_BOOM, c.out({0, 1, 0}), 1, .6f);
    }
    c.reshape = true;
    allDirty(c);
  }
}
bool trainSaw(const phys::Hit &h, vec3 d, float dt) {
  static float bite = 0;
  bite += dt;
  if (h.sub >= 1000) {
    if (h.sub - 1000 < LOOSE && loose[h.sub - 1000].kind >= 0) space.push(loose[h.sub - 1000].body, d * (40 * dt), h.p);
    return true;
  }
  if (trRnd.chance(dt * 40)) fxSparks(h.p, h.n - d * .5f, 1.1f);
  if (bite < .10f) return true;
  bite = 0;
  phys::Hit q = h;
  q.p += vec3{trRnd.r(-.03f, .03f), trRnd.r(-.03f, .03f), trRnd.r(-.03f, .03f)};
  trainShot(q, d, AR_SAW, 1.6f);
  return true;
}

// ---- running ----
TrainState trainState() { return tr.st; }
bool trainTunnel() { return tr.ride == 2; }
vec3 trainLeap() { return tr.leap; }
float trainSpeed() { return tr.V; }
vec3 trainNoise() { return {clampf(me.p.x, tr.X - 40, tr.X + 40), 0, TRACK_Z}; }
bool aboard(vec3 p) {
  if (tr.st == TR_NONE) return false;
  for (int i = 0; i < CARS; i++) {
    const vec3 l = car[i].in(p);
    if (car[i].on && fabsf(l.x) < HX + .3f && l.y > -.3f && l.y < CEIL && fabsf(l.z) < HZ - .28f) return true;
  }
  return false;
}
vec3 trainDoor() {
  vec3 best{0, 0, TRACK_Z - HZ};
  float d = 1e9f;
  for (int i = 0; i < CARS; i++)
    for (float x : DOORS) {
      const vec3 p = car[i].p + vec3{x, 0, -HZ};
      if (const float q = len(p - me.p); q < d && fabsf(p.x) < PLAT_X) d = q, best = p;
    }
  return best;
}
vec3 trainWayOut(vec3 from) {
  vec3 best = from;
  float d = 1e9f;
  for (int i = 0; i < CARS; i++)
    if (const vec3 l = car[i].in(from); car[i].on && fabsf(l.x) < HX + .3f)
      for (float x : DOORS)
        if (const float q = fabsf(x - l.x); q < d) d = q, best = car[i].p + vec3{x, 0, -HZ};
  return best;
}
static const float DARK_AT = 4.42f;  // of the ride
void stationEnd(int side, bool open);
int hordeGuest(int kind, vec3 from, vec3 to);
static vec3 trainEnd() {  // of the car he rides in: the end he is not at, a step inside the door
  for (int i = 0; i < CARS; i++)
    if (const vec3 l = car[i].in(me.p); car[i].on && fabsf(l.x) < HX + .3f) return car[i].out({l.x > 0 ? -HX + .8f : HX - .8f, .02f, 0});
  return me.p;
}
static void trainState(TrainState s) { tr.st = s, tr.t = 0, tr.rung = tr.brakes = 0; }
static void rollIn() {
  {  // he is in it: roll in from the tunnel, he and his car start 84 m before the middle of the platform
    float off = 0;
    for (int i = 0; i < CARS; i++)
      if (fabsf(car[i].in(me.p).x) < PITCH * .5f) off = (i - (CARS - 1) * .5f) * PITCH;
    tr.limit = sqrtf(2 * 2.6f * (84 + off));
    if (tr.V > tr.limit + .3f) return;  // first brake down to what the way that is left allows
    tr.due = false;
    const float to = -(84 + off), by = to - tr.X;
    tr.leap = {by, 0, 0};
    tr.X = to;
    tr.S -= by;
    tr.ride = 3;
    trainState(TR_COMING);
  }
}
void trainCall() {
  if (tr.ride == 2) tr.due = true;
  if (tr.st != TR_NONE) return;
  tr.X = -145;
  tr.V = 21;
  tr.ride = 0;
  trainMake(tr.seed = tr.seed * 7 + 3);
  trainState(TR_COMING);
}
void trainClose() {
  if (tr.st != TR_OPEN) return;
  tr.bounce = 0;
  trainState(TR_CLOSING);
}
bool trainHold() {
  if (tr.st != TR_CLOSING) return false;
  soundAt(SX_AIRBRAKE, trainNoise(), .5f, 1.4f);
  trainState(TR_OPEN);
  return true;
}
static void leapAll(float dv) {  // take him and everything loose in the train along. dv: by how much the train is faster afterwards, standing or rolling, and so is all in it
  const vec3 d = tr.leap;
  auto inside = [&](vec3 p) {
    for (int i = 0; i < CARS; i++)
      if (const vec3 l = car[i].in(p); car[i].on && fabsf(l.x) < HX + .4f && l.y > -.3f && l.y < 3.3f && fabsf(l.z) < HZ + .1f) return true;
    return false;
  };
  if (inside(me.p)) me.p += d, space.place(me.body, me.p);
  for (Zed &z : zed)
    if (z.on && inside(z.p)) {
      hordeShift((int)(&z - zed), d);
    }
  for (Loose &o : loose)
    if (o.kind >= 0 && o.car < CARS && inside(o.p)) o.p += d;
  static uint32_t id[2048];  // cans, seats, bodies and what is left of them
  int n = 0;
  for (int i = 0; i < CARS && n < 2048; i++)
    if (car[i].on) n += space.touch(car[i].out({0, 1.2f, 0}), HX + 1, phys::ON_PROP | phys::ON_DEBRIS | phys::ON_LIMB, id + n, 2048 - n);
  std::sort(id, id + n);
  n = (int)(std::unique(id, id + n) - id);
  for (int i = 0; i < n; i++)
    if (const phys::Body q = space.get(id[i]); q.on && inside(q.p)) {
      space.put(id[i], q.p + d, q.q);
      if (q.awake || fabsf(dv) > .1f) space.speed(id[i], q.v + vec3{dv, 0, 0}, q.w);
    }
  for (int i = 0; i < CARS; i++) {
    car[i].p += d, car[i].was += d;
    space.put(car[i].shell, car[i].p, car[i].q);
    for (int k = 0; k < 12; k++)
      if (car[i].leaf[k].body) space.put(car[i].leaf[k].body, car[i].out(leafAt(car[i], k) + vec3{0, DOOR_TOP * .5f, 0}), car[i].q);
  }
}
void trainKeep() {
  // A new station stands round us, and most likely an empty space with it: make our bodies again where we remember them. The wreck is another one.
  const uint32_t seed = run.seed + (uint32_t)run.stop * 17 + 3;
  for (int i = 0; i < CARS; i++) {
    Car &c = car[i];
    if (!c.on) continue;
    dropBody(c.shell, c.p);
    for (int k = 0; k < 12; k++) dropBody(c.leaf[k].body, c.out(leafAt(c, k) + vec3{0, 1, 0}));
    carBodies(c);
  }
  for (Loose &o : loose) {
    if (o.kind < 0) continue;
    dropBody(o.body, o.p);
    const Loose q = o;
    o.kind = -1;
    if (q.car >= CARS || !aboard(q.p)) continue;
    looseTurn = (int)(&o - loose);
    looseNew(q.kind, q.p, q.q, {}, {}, q.car, q.variant);
  }
  void wreckOpen(uint32_t);
  wreckOpen(seed);
  tr.kept = true;
  tr.keptT = 0;
}
// The dead train on the far track: the middle one of three has left the rails and leans on the columns.
void wreckOpen(uint32_t seed) {
  Rng r(seed * 71 + 5);
  const float x = r.r(-6, 10);
  for (int i = 0; i < WRECKS; i++) {
    const int ci = CARS + i;
    Car &c = car[ci];
    carGone(c);
    carFresh(ci, seed + 900);
    c.style = i == 2 ? 2 : i % 2;
    c.seed = 11 + (uint32_t)c.style * 5;
    if (i == 0)
      placeCar(ci, {x - 17.6f, 0, FAR_TRACK_Z}, quat());
    else if (i == 1)
      placeCar(ci, {x - 1.0f, -.12f, FAR_TRACK_Z - .12f}, qmul(qaxis({0, 1, 0}, .055f), qaxis({1, 0, 0}, -.155f)));
    else
      placeCar(ci, {x + 15.6f, -.02f, FAR_TRACK_Z + .05f}, qmul(qaxis({0, 1, 0}, -.02f), qaxis({1, 0, 0}, .03f)));
    c.soot = i == 1 ? .42f : .22f;
    for (uint8_t &t : c.tube) t = r.chance(.6f) ? 2 : 1;
    c.tube[1] = 1;
    for (uint8_t &w : c.win) w = r.chance(.42f) ? 2 : r.chance(.5f) ? 1 : 0;
    for (vec2 &s : c.star) s = {r.r(.2f, .8f), r.r(.2f, .8f)};
    for (int k = 0; k < 5; k++) {
      const bool torn = k < (i == 1 ? 3 : 1);
      const vec3 p{r.r(-7, 7), r.r(.3f, 2.2f), -HZ + SKIN * .5f};
      if (torn) c.hurt.hole(p, {0, 0, r.chance(.5f) ? 1.f : -1.f}, r.r(.22f, .5f));
      c.hurt.dent(p + vec3{r.r(-.5f, .5f), r.r(-.3f, .3f), 0}, {0, 0, r.r(.10f, .3f)}, r.r(.7f, 1.4f));
    }
    for (int k = 0; k < 16; k++) c.hurt.hole({r.r(-7.5f, 7.5f), r.r(.1f, 2.3f), -HZ + SKIN * .5f}, {0, 0, 1}, .02f);
    for (int k = 0; k < 7; k++) c.gore.push_back({{r.r(-7, 7), r.r(.5f, 1.9f), -HZ - .002f}, {0, 0, -1}, r.r(.12f, .4f), .3f, r.next()});
    for (int k = 0; k < 4; k++) c.gore.push_back({{r.r(-7, 7), 0, r.r(-.6f, .6f)}, {0, 1, 0}, r.r(.2f, .6f), .5f, r.next()});
    for (int w = 0; w < 12; w++)
      if (r.chance(.3f)) c.seat[w] |= (uint8_t)(1 << r.i(3));
    for (vec3 &p : c.pole)
      if (r.chance(.3f)) p = flat(r.dir()) * r.r(.05f, .35f);
    for (int k = 0; k < 6; k++) {
      Leaf &l = c.leaf[k];
      const int door = k / 2;
      l.open = (door + i) % 2 ? .42f + .1f * (k & 1) : r.chance(.3f) ? .12f : 0;
      l.win = (uint8_t)r.i(3);
      l.dirty = true;
      l.hurt.dent({0, r.r(.5f, 1.5f), 0}, {0, 0, r.r(-.12f, .12f)}, .7f);
      if (r.chance(.15f)) l.gone = true;
    }
    if (i != 1) seatRider(c, 0, 1 + r.i(4), r.i(3), 1, seed + 7 + (uint32_t)i);
    allDirty(c);
    carBodies(c);
  }
}
int deadDoors() {
  int n = 0;
  for (int i = CARS; i < ALLCARS; i++)
    if (car[i].on)
      for (int d = 0; d < 3; d++) n += car[i].leaf[d * 2].open > .3f || car[i].leaf[d * 2].gone;
  return n;
}
vec3 deadDoor(int k) {
  const int n = deadDoors();
  if (!n) return {0, BED_Y, FAR_TRACK_Z - HZ - .4f};
  k = ((k % n) + n) % n;
  for (int i = CARS; i < ALLCARS; i++)
    for (int d = 0; d < 3 && car[i].on; d++)
      if ((car[i].leaf[d * 2].open > .3f || car[i].leaf[d * 2].gone) && k-- == 0) return car[i].out({DOORS[d], .04f, -HZ + .32f});
  return {0, BED_Y, FAR_TRACK_Z - HZ - .4f};
}
void trainOpen(uint32_t seed) {
  trainMeshes();
  for (Car &c : car) {
    carGone(c);
    c.hurt.w.reserve(140), c.hurt.d.reserve(28), c.gore.reserve(48);
  }
  for (Loose &o : loose) {
    if (o.kind >= 0) dropBody(o.body, o.p);
    o = Loose();
  }
  tr = Train();
  tr.seed = seed * 3 + 1;
  trRnd = Rng(seed + 62);
  wreckOpen(seed);
}
// Somebody comes in through window w of the car: 0..5 the platform's side, 6..11 the other.
static int breakIn(Car &c, int w, int kind) {
  const float x = (PANEX[w % 6][0] + PANEX[w % 6][1]) * .5f, s = w < 6 ? -1.f : 1.f;
  glassOut(c, w, {x, 1.4f, s * HZ}, {0, 0, -s}, true, false);
  soundAt(SX_CRASH, c.out({x, 1.4f, s * HZ}), .8f, 1.2f);
  me.shake = std::max(me.shake, .3f);
  c.flick = .8f;
  return hordeGuest(kind, c.out({x, SILL - .05f, s * (HZ + .12f)}), c.out({x, 0, s * .35f}));
}
static void keepIn(const bool rolls) {  // no way out while the wall goes by: it throws him back
  if (!rolls || me.hp <= 0) return;
  for (Car &c : car)
    if (const vec3 l = c.in(me.p); c.on && !c.dead && fabsf(l.x) < HX + .3f && l.y > -.6f && l.y < CEIL - .3f && fabsf(l.z) > HZ - .29f && fabsf(l.z) < HZ + 1.2f) {
      const float s = l.z < 0 ? -1.f : 1.f;
      const vec3 at = c.out({l.x, 1.1f, s * (HZ + .1f)});
      me.p = c.out({l.x, 0, s * (HZ - .5f)});
      me.v = {0, 1.2f, -s * 4.5f};
      space.place(me.body, me.p);
      fxSparks(at, norm(vec3{-1, .3f, -s * .6f}), 2);
      fxBlood(at, norm(vec3{-1, .2f, -s}), 1.5f);
      soundAt(SX_THUD, at, 1, .8f);
      me.shake = std::max(me.shake, .5f);
      hurtMe(15, at, -1);
      return;
    }
  if (const float x = me.p.x - tr.X, e = 2 * PITCH + HX; tr.ride == 2 && fabsf(x) > e + .1f && fabsf(x) < e + 6) {  // or through a hole at either end
    const float s = x < 0 ? -1.f : 1.f;
    me.p = {tr.X + s * (e - .7f), 0, TRACK_Z};
    me.v = {-s * 5, 1.2f, 0};
    space.place(me.body, me.p);
    soundAt(SX_THUD, me.p, 1, .8f);
    me.shake = std::max(me.shake, .5f);
    hurtMe(25, me.p + vec3{s, 0, 0}, -1);
  }
}
static bool inGap(vec3 p, const Car &c, int door) {
  const vec3 l = c.in(p);
  return fabsf(l.x - DOORS[door]) < .5f && l.y > -.3f && l.y < 1.8f && fabsf(l.z + HZ - .05f) < .36f;
}
static void doors(float to, float rate, float dt) {
  for (int i = 0; i < CARS; i++)
    for (int k = 0; k < 6; k++) {
      Leaf &l = car[i].leaf[k];
      l.open += clampf(to - l.open, -rate * dt, rate * dt);
    }
}
static void runOver(float dt) {
  if (fabsf(tr.V) < 2 || tr.ride == 2) return;
  const float nose = tr.X + 2 * PITCH + HX, tail = nose - CARS * PITCH;
  auto hit = [&](vec3 p) {
    if (fabsf(p.z - TRACK_Z) > HZ + .12f || p.x < tail || p.x > nose + .5f) return false;
    return p.y < -.35f || (p.x > nose - 1.2f && p.y < 2.6f);
  };
  for (int i = 0; i < ZMAX; i++) {
    Zed &z = zed[i];
    if (!z.on || z.dead || !hit(z.p)) continue;
    ZHit h;
    h.z = i, h.part = ZP_CHEST, h.t = 0, h.p = z.p + vec3{0, 1, 0}, h.n = {1, 0, 0};
    const vec3 at = h.p;
    hordeHurt(h, 9999, {tr.V * 40, 160, trRnd.r(-120, 60)}, -1);
    if (z.on && z.rag < 0) zedBurst(z, norm(vec3{1, .5f, -.2f}), 2.5f);
    for (int k = 0; k < 4; k++) fxBlood(at + trRnd.dir() * .3f, norm(vec3{.8f, trRnd.r(.1f, .9f), trRnd.r(-.9f, .5f)}), 4);
    for (int k = 0; k < 2; k++) {  // on its face
      const float r = trRnd.r(.26f, .5f) * (k ? .6f : 1);
      splatter({nose + .014f, trRnd.r(.35f, 1.7f), TRACK_Z + clampf(at.z - TRACK_Z + trRnd.r(-.5f, .5f), -HZ + r * .8f, HZ - r * .8f)}, {1, 0, 0}, r);
    }
    splatter({nose - trRnd.r(1, 6), trRnd.r(.3f, 1.4f), TRACK_Z - HZ + .001f}, {0, 0, -1}, trRnd.r(.2f, .45f));
    soundAt(SX_TRAINHIT, at, 1, .9f + .2f * trRnd.f());
    soundAt(SX_GIB, at, .7f);
    me.shake = std::max(me.shake, .25f);
  }
  if (hit(me.p)) hurtMe(tr.V > 6 ? 400.f : 400 * dt, me.p - vec3{1, 0, 0}, -3);
}
static void chime(vec3 p) { soundAt(SX_CHIME, p, .7f); }
void trainTick(float dt) {
  tr.leap = {};
  tr.t += dt;
  keepIn(tr.V > 4 && (tr.ride == 2 || ((tr.ride == 1 || tr.ride == 3) && fabsf(me.p.x) > PLAT_X - .5f)));
  const bool in = aboard(me.p);
  const vec3 ear = trainNoise();
  switch (tr.st) {
    case TR_NONE: break;
    case TR_COMING: {
      if (tr.ride >= 4) {  // it stands; the doors take a moment
        if (tr.t > .45f && tr.rung == 0) tr.rung = 1, chime(ear);
        if (tr.t > .75f && tr.rung == 1) tr.rung = 2, soundAt(SX_DOORS, ear, .9f);
        if (tr.t > .85f) doors(1, 1.25f, dt);
        if (tr.t > 1.5f) tr.ride = 0, tr.kept = false, tr.keptT = -1, trainState(TR_OPEN);
        break;
      }
      const float left = -tr.X, a = 2.6f, was = tr.V;
      tr.V = std::min(tr.V + (tr.ride == 3 ? 0 : 1.f) * dt, std::max(.12f, std::min(21.f, sqrtf(2 * a * std::max(0.f, left)))));
      tr.X += tr.V * dt;
      const bool braking = tr.V < was;
      const float near_ = smooth(95, 0, fabsf(clampf(me.p.x, tr.X - 40, tr.X + 40) - me.p.x));
      if (!in) me.shake = std::max(me.shake, .05f * near_ * sat(tr.V / 8));
      if (braking && tr.V > 1.2f) {
        if (trRnd.chance(dt * 26)) {  // brake shoes throw sparks
          const Car &c = car[trRnd.i(CARS)];
          fxSparks(c.out({trRnd.chance(.5f) ? 5.35f : -5.35f, -.92f, -.8f}) + vec3{trRnd.r(-1.2f, 1.2f), 0, 0}, norm(vec3{-1.2f, .5f, trRnd.r(-1, .2f)}), 1.8f);
        }
        if (tr.brakes < 1 && left < 34) tr.brakes = 1, soundAt(SX_BRAKES, ear, in ? .36f : .52f, clampf(BRAKE_T * a / tr.V, .8f, 1.25f));  // it ends when the train stands
      }
      if (tr.ride == 0 && tr.X + 40 > -60 && tr.rung == 0) tr.rung = 1, soundAt(SX_TRAINHORN, {tr.X + 40, 1, TRACK_Z}, 1);
      if (tr.ride == 0 && tr.V > 5 && trRnd.chance(dt * 20))  // the wind it pushes along
        space.blast({tr.X + 42, -.2f, TRACK_Z - 1.2f}, 6, .5f, .25f, phys::ON_DEBRIS);
      if (left < .02f) {
        tr.X = 0, tr.V = 0;
        trainState(TR_OPEN);
        tr.st = TR_COMING;  // stopped, the doors are still shut
        tr.ride = tr.ride == 3 ? 4 : 5;
        soundAt(SX_AIRBRAKE, ear, .8f);
        if (in) me.shake = std::max(me.shake, .12f);
      }
      break;
    }
    case TR_OPEN: doors(1, 1.25f, dt); break;
    case TR_CLOSING: {
      if (tr.rung == 0) tr.rung = 1, chime(ear);  // hearStory starts the matching speaker and subtitle
      if (tr.t > .32f && tr.rung == 1) tr.rung = 2;
      if (tr.t < 1.1f) break;
      if (tr.rung == 2) tr.rung = 3, soundAt(SX_DOORS, ear, .9f, .95f);
      bool shut = true;
      for (int i = 0; i < CARS; i++)
        for (int d = 0; d < 3; d++) {
          Leaf &a = car[i].leaf[d * 2], &b = car[i].leaf[d * 2 + 1];
          if (a.open < .4f && a.open > .2f && tr.doorT <= 0 && tr.bounce < 2 && !(a.gone && b.gone)) {
            bool some = inGap(me.p, car[i], d);
            for (Zed &z : zed)
              if (z.on && !z.dead && inGap(z.p, car[i], d)) {
                some = true;
                ZHit h;
                h.z = (int)(&z - zed), h.p = z.p + vec3{0, 1.1f, 0}, h.n = {0, 0, -1};
                hordeHurt(h, 25, {0, 0, -60}, -1);
                fxBlood(h.p, {0, 0, -1}, 1.5f);
              }
            if (some) tr.doorT = 1.0f, tr.bounce = 2, soundAt(SX_THUD, car[i].out({DOORS[d], 1, -HZ}), .8f), chime(ear);
          }
          if (tr.bounce == 0 && !a.gone && a.open < .07f) {  // they never shut at the first go
            tr.doorT = .26f, tr.bounce = 1;
            soundAt(SX_THUD, ear, .5f, 1.2f);
            soundAt(SX_AIRBRAKE, ear, .35f, 1.6f);
          }
          shut &= (a.gone || a.open < .02f) && (b.gone || b.open < .02f);
        }
      if (tr.doorT > 0)
        tr.doorT -= dt, doors(.85f, 1.6f, dt);
      else
        doors(0, tr.bounce ? 1.5f : 1.0f, dt);
      if (shut && tr.t > 1.4f) {
        trainState(TR_GOING);
        tr.ride = in ? 1 : 0;
        tr.S = 0;
        soundAt(SX_AIRBRAKE, ear, .7f, 1.2f);
      }
      break;
    }
    case TR_GOING: {
      if (tr.t < .5f) break;
      const float top = tr.ride == 2 ? (tr.due ? tr.limit : 17.f) : 19.f, up = tr.ride == 2 && tr.V > top ? 2.2f : tr.ride == 1 ? 2.9f : tr.ride == 0 ? 2.6f : 1.7f;
      tr.V += clampf(top - tr.V, -up * dt, up * dt);
      if (tr.ride != 2) tr.X += tr.V * dt;
      if (tr.ride < 2) tr.ride = in;  // he may still get out, or in, as long as it is at the platform
      if (tr.ride == 1 && me.p.x > 70) {
        tr.leap = {-tr.X, 0, 0};
        tr.S = tr.X;
        tr.X = 0;
        tr.ride = 2;
        tr.rideT = 0;
        tr.passV = 0;
        tr.pass = run.stop == 0 || trRnd.chance(.6f) ? 2.4f + .5f * trRnd.f() : 99;  // an express draws level while the lamps are out
        leapAll(-tr.V);
        break;
      }
      if (tr.ride == 2) {
        tr.S += tr.V * dt;
        tr.rideT += dt;
        if (tr.kept) tr.keptT += dt;
        tr.pass -= dt;
        if (tr.pass < 0 && tr.passV == 0) tr.passV = 24, tr.passX = -64, soundAt(SX_TRAINHORN, {-30, 1, FAR_TRACK_Z}, .6f, 1.06f);
        if (tr.passV != 0) {
          tr.passX += tr.passV * dt;
          if (tr.passX > 150) tr.passV = 0, tr.pass = 22;
        }
        if (tr.kept && tr.keptT > 30) tr.due = true;
        if (tr.due) {
          rollIn();
          if (tr.ride == 3) leapAll(tr.V);
        }
      }
      if (tr.ride == 0 && tr.X > 130) {  // its tail lights are well past the end of the walls
        for (int i = 0; i < CARS; i++) carGone(car[i]);
        looseClear(false);
        tr.V = 0;
        trainState(TR_NONE);
      }
      break;
    }
  }
  if (tr.st == TR_NONE && tr.X != 0) tr.X = 0;
  tr.dark = std::max(0.f, tr.dark - dt);
  // The solid world ends at two walls. They let the train through with everything that lies about in it.
  const float tail = tr.X - 2 * PITCH - HX;
  stationEnd(0, tr.st == TR_COMING && tail < -TUNNEL_X + 1);
  stationEnd(1, tr.st == TR_GOING && tr.ride < 2 && tr.X + 2 * PITCH + HX > TUNNEL_X - 4 && tail < TUNNEL_X + 1);
  if (tr.ride == 2 && in) {  // on some rides somebody walks along the roof, and does not duck in time
    if (tr.rideT < dt * 2) tr.guest = run.stop >= 2 && run.stop % 2 == 0 && trRnd.chance(.8f), tr.roof = tr.guest || run.stop == 0 || trRnd.chance(.75f) ? 0 : -1, tr.roofNext = 1.0f, tr.roofX = me.p.x - 4.8f;
    if (tr.rideT > DARK_AT && tr.rideT - dt <= DARK_AT) tr.dark = 1.0f, soundAt(SX_LAMPPOP, me.p, .5f, .7f);
    if (tr.roof >= 0 && tr.rideT > tr.roofNext) {
      for (Car &c : car)
        if (const vec3 l = c.in({tr.roofX, 2, TRACK_Z}); c.on && fabsf(l.x) < HX - .2f) {
          const vec3 at{l.x, CEIL, trRnd.r(-.4f, .4f)};
          if (tr.roof < 6) {
            c.hurt.dent(at, {0, -.075f, 0}, .42f);
            c.dirty[secOf(l.x)] = true;
            fxDust(c.out(at - vec3{0, .1f, 0}), {0, -.4f, 0}, {.5f, .48f, .42f}, .5f, 1.2f);
            soundAt(SX_THUD, c.out(at), .9f, .8f + .1f * trRnd.f());
            me.shake = std::max(me.shake, .06f);
            for (int k = 0; k < 6; k++)
              if (!c.tube[k] && fabsf(DOORS[k % 3] - l.x) < 2) c.flick = .25f;
          } else if (tr.roof == 6) {
            int w = 0;
            for (int k = 0; k < 6; k++)
              if (fabsf((PANEX[k][0] + PANEX[k][1]) * .5f - l.x) < fabsf((PANEX[w][0] + PANEX[w][1]) * .5f - l.x)) w = k;
            const float x = (PANEX[w][0] + PANEX[w][1]) * .5f;
            soundAt(SX_SNARL1, c.out(at), .8f);
            if (tr.guest && !me.frozen) {  // this one ducked
              breakIn(c, 6 + w, run.wave > 4 && trRnd.chance(.4f) ? Z_RUNNER : Z_SHAMBLER);
              break;
            }
            soundAt(SX_TRAINHIT, c.out(at), .9f, 1.1f);
            for (int k = 0; k < 3; k++) splatter(c.out({x + (k - 1) * .3f, 1.62f - k * .1f, HZ + .002f}), {0, 0, 1}, .34f - k * .07f);
            if (c.win[6 + w] == 0) glassOut(c, 6 + w, {x, 1.45f, HZ}, {0, 0, -1}, false);
            fxBlood(c.out({x, 1.5f, HZ + .2f}), {-1, .2f, .3f}, 5);
            me.shake = std::max(me.shake, .2f);
          }
          break;
        }
      tr.roof = tr.roof > 5 ? -1 : tr.roof + 1;
      tr.roofX += .95f;
      tr.roofNext += tr.roof == 6 ? (tr.guest ? 1.95f : .8f) : .52f;  // he with a ticket waits until the lamps come on again
    }
  }
  if (tr.ride == 2 && !in && (fabsf(me.p.z - TRACK_Z) > HZ - .28f || me.p.y < -.3f)) {  // out through a door that is no longer there: the tunnel wall is a hand's breadth away and sends him back
    const Car *c = nullptr;
    for (int i = 0; i < CARS; i++)
      if (car[i].on && (!c || fabsf(car[i].in(me.p).x) < fabsf(c->in(me.p).x))) c = &car[i];
    if (c) {
      const float x = c->in(me.p).x, side = me.p.z < TRACK_Z ? -1.f : 1.f;
      fxSparks(me.p + vec3{0, 1.1f, 0}, {0, .3f, -side}, 2);
      soundAt(SX_THUD, me.p, .9f, .8f);
      me.p = c->out({clampf(x, .6f - HX, HX - .6f), .04f, side * (HZ - .62f)});
      me.v = {-2, 1.5f, -side * 3.2f};
      me.shake = std::max(me.shake, .6f);
      space.place(me.body, me.p);
    }
  }
  // everything in the car feels the train: straps swing in the drawing, cans roll here
  if (in && tr.ride == 2) {
    if (trRnd.chance(dt * 3)) {
      Loose &o = loose[trRnd.i(LOOSE)];
      if (o.kind == LO_CAN || o.kind == LO_CUP || o.kind == LO_PAPER) space.push(o.body, vec3{trRnd.r(-1, 1), .15f, trRnd.r(-1, 1)} * (LOOSEM[o.kind] * 1.4f), o.p);
    }
    me.shake = std::max(me.shake, .012f);
  }
  for (Car &c : car) {
    if (!c.on) continue;
    for (Rider &p : c.rider)
      if (p.bay >= 0) {
        const bool close_ = len(c.out(p.sk.j[J_HEAD]) - me.eye()) < 2.1f;
        if (close_ && !p.told) p.told = true, p.stare = .01f, soundAt(SX_GROAN2, c.out(p.sk.j[J_HEAD]), .6f, .8f);
        if (p.stare > 0) p.stare = clampf(p.stare + (close_ ? dt * 2.2f : -dt * .8f), 0, 1);
      }
    c.flick = std::max(0.f, c.flick - dt);
    c.list = damp(c.list, c.listTo, 1.1f, dt);
    if (c.fire > 0) {
      c.fire -= dt;
      c.soot = std::min(.9f, c.soot + dt * .01f);
      {  // out of the windows and off the seats
        Rng f(c.seed + 5);
        const float k = sat(c.fire / 6);
        for (int i = 0; i < 9; i++) {
          const int w = f.i(12);
          const vec3 l = i % 3 ? vec3{lerpM(PANEX[w % 6][0], PANEX[w % 6][1], f.f()), SILL, (w < 6 ? -1.f : 1.f) * (HZ - .06f)} : vec3{f.r(-6.5f, 6.5f), .3f, f.r(-1.f, 1.f)};
          fxFire(c.out(l), f.r(.6f, 1.3f) * k);
        }
      }
      if (const vec3 l = c.in(me.p); fabsf(l.x) < HX && fabsf(l.z) < HZ && l.y > -.3f && l.y < 2.5f) hurtMe(7 * dt, c.p, -1);
      for (Zed &z : zed)
        if (z.on && !z.dead && z.burn <= 0)
          if (const vec3 l = c.in(z.p); fabsf(l.x) < HX && fabsf(l.z) < HZ && l.y > -.3f && l.y < 2.5f) z.burn = 3;
    }
    const float g = c.power + (c.flick > 0 ? trRnd.r(-1, 1) * .8f : 0);
    (void)g;
  }
  if (tr.leap.x == 0) trainPose();
  runOver(dt);
  for (int i = 0; i < ALLCARS; i++) {
    Car &c = car[i];
    if (!c.on) continue;
    if (i < CARS) {
      space.carry(c.shell, c.p, c.q, 1 / 60.f);
      for (int k = 0; k < 12; k++)
        if (Leaf &l = c.leaf[k]; l.body) space.carry(l.body, c.out(leafAt(c, k) + vec3{0, DOOR_TOP * .5f, 0}), c.q, 1 / 60.f);
    }
    if (c.reshape) shellBody(c);
  }
  for (Loose &o : loose)
    if (o.kind >= 0) {
      const phys::Body q = space.get(o.body);
      if (!q.on || q.p.y < -6 || !(fabsf(q.p.x) < 400)) {
        dropBody(o.body, o.p);
        o.kind = -1;
      } else
        o.p = q.p, o.q = q.q;
    }
  // the brake handle: it is connected to nobody but Marcy
  static float pulled = 1;
  static bool busy = false;
  if (busy) busy = me.frozen = false;
  pulled += dt;
  if (in && gTime - pullT < .05f)
    for (int i = 0; i < CARS; i++)
      if (const vec3 l = car[i].in(me.p); pulled > 0 && (pullShot || (fabsf(l.x) > HX - 1.1f && fabsf(l.x) < HX + .1f && l.z < .5f && l.y > -.2f && l.y < 2))) {
        if (!pullShot && !me.frozen) busy = me.frozen = true;  // his hand is on the handle for this one tick, so the same key does not open the supplies
        pullShot = false;
        static int turn = 0;
        static const char *said[] = {"That is the emergency brake. It has not been connected since 1987.", "I felt that. The cord is decorative. So is your raise.", "Pull it again and I bill you for the cord.",
                                     "You are not in a hurry. The train is not in a hurry. Sit down."};
        say("Marcy (Dispatch)", said[turn++ % 4], 3.5f);
        soundAt(SX_AIRBRAKE, me.p, .9f, 1.4f);
        me.shake = std::max(me.shake, .18f);
        car[i].flick = 1.2f;
        for (Loose &o : loose)
          if (o.kind >= 0 && o.car < CARS) space.push(o.body, vec3{1.6f, .3f, 0} * LOOSEM[o.kind], o.p);
        broke(75, me.p);
        pulled = -4;
        break;
      }
}

// ---- drawing ----
static void arms(MB &b, const Car &c, int door, uint32_t seed) {  // hands groping through a jammed door
  Rng r(seed);
  for (int k = 0; k < 3; k++) {
    const float ph = r.r(0, 9), sp = r.r(1.4f, 2.8f), t = gTime * sp + ph, reach = .5f + .22f * sinf(t * .7f);
    const vec3 a = c.out({DOORS[door] + r.r(-.2f, .2f), .75f + k * .35f, -HZ + .25f}), n = qrot(c.q, {0, 0, -1}),
               h = a + n * reach + vec3{.16f * sinf(t), .12f * sinf(t * 1.3f + 1) - .05f, 0}, e = lerpM(a, h, .5f) + vec3{.03f, -.07f, 0};
    b.st = S(k % 2 ? 0x3a3f36 : 0x4a2f2a, M_CLOTH, .9f);
    b.cyl(a, e, .055f, .048f, 8);
    b.st = S(0x6a7458, M_FLESH, .6f, 0, .25f);
    b.cyl(e, h, .040f, .028f, 8);
    b.ball(h, {.042f, .036f, .045f}, 8, 6);
    const vec3 d = norm(h - e), u = norm(cross(d, vec3{0, 1, 0})), w = cross(u, d);
    for (int f = 0; f < 4; f++) {
      const float curl = .5f + .5f * sinf(t * 2 + f);
      const vec3 o = h + u * ((f - 1.5f) * .021f) + d * .03f, m = o + norm(d - w * curl * .5f) * .045f, q = m + norm(d - w * curl * 1.6f) * .04f;
      b.cyl(o, m, .0095f, .009f, 5, false);
      b.cyl(m, q, .009f, .006f, 5);
    }
  }
}
static float tubeGlow(const Car &c, int ci, int i) {  // how bright a tube is just now
  if (c.tube[i] > 1) return 0;
  float g = 1;
  const float t = gTime + ci * 3.1f + i * 1.7f;
  if (!front.flicker) return c.tube[i] == 1 || c.flick > 0 ? .45f : 1;
  if (c.tube[i] == 1) g = sinf(t * 31) * sinf(t * 7.3f) * sinf(t * 2.1f) > .06f ? .15f : 1;
  if (c.flick > 0) g *= sinf(gTime * 19 + i * .5f) > 0 ? 1.f : .1f;  // three times a second at most: the whole car does it
  if (ci < CARS && tr.ride == 2) {  // over a gap in the live rail the whole train goes dark for a blink
    const float q = fmodf(tr.S, 173.f);
    if (q < 5 || (q > 7 && q < 8.5f)) g *= .04f;
    if (tr.dark > 0) g *= tr.dark < .3f && sinf(t * 67) > .2f ? .7f : .02f;  // and for as long as it takes to build a station
  }
  return g;
}
void trainDraw(MB &b, const View &v, float mix) {
  static Mesh scratch;
  int built = 0;
  for (int round = 0; round < 2; round++)  // near cars get their new skins first
    for (Car &c : car) {
      if (!c.on || (round == 0) != (fabsf(c.in(v.eye).x) < HX + 6)) continue;
      for (int s = 0; s < 3; s++)
        if (c.dirty[s] && built < 1) {  // three milliseconds each: one a picture
          scratch.clear();
          carMesh(scratch, c, s);
          c.mesh[s].upload(scratch, true);
          c.dirty[s] = false, c.mine[s] = true, built += 4;
        }
      for (Leaf &l : c.leaf)
        if (l.dirty && built < 6) {
          scratch.clear();
          MB q(&scratch);
          leafMesh(q, l.hurt, l.win, c.seed * 7 + (uint32_t)(&l - c.leaf), c.soot);
          l.mesh.upload(scratch, true);
          l.dirty = false, l.mine = true, built++;
        }
    }
  const float bob = tr.ride == 2 || tr.ride == 1 || tr.ride == 3 ? sat(tr.V / 14) : 0;
  int home = -1;
  float hd = 1e9f;
  for (int i = 0; i < ALLCARS; i++)
    if (car[i].on)
      if (const vec3 l = car[i].in(v.eye); fabsf(l.z) < HZ + .2f && l.y > -.2f && l.y < 2.6f && fabsf(l.x) < hd) hd = fabsf(l.x), home = i;
  if (hd > HX + .4f) home = -1;
  for (int i = 0; i < ALLCARS; i++) {
    Car &c = car[i];
    if (!c.on) continue;
    mat4 X = c.at(mix);
    if (i < CARS && home >= 0 && i != home && bob > 0) {  // from inside one sees the other cars rock
      const float t = gTime * 1.7f + i * 2.2f;
      X = X * mTrans({0, .012f * bob * sinf(t * 2.3f), .02f * bob * sinf(t)}) * mQuat(qaxis({1, 0, 0}, .010f * bob * sinf(t * 1.31f)));
    }
    const vec3 at = xform(X, {0, 1, 0});
    if (fabsf(at.x - v.eye.x) > 110 || (c.dead && tr.ride == 2)) continue;
    for (int s = 0; s < 3; s++) R.inst(c.mine[s] ? &c.mesh[s] : &styleMesh[c.style][s], X);
    for (int k = 0; k < 12; k++) {
      const Leaf &l = c.leaf[k];
      if (!l.gone) R.inst(l.mine ? &l.mesh : &leafWin[l.win], X * mTrans(leafAt(c, k)));
    }
    const bool lit = home >= 0 ? abs(i - home) <= 1 && (i < CARS) == (home < CARS) : fabsf(at.x - v.eye.x) < 26, near_ = home == i || len(at - v.eye) < 13;
    b.X = X;
    for (int k = 0; k < 6; k++) {
      const float g = tubeGlow(c, i, k);
      const float x = DOORS[k % 3], z = k < 3 ? -.66f : .66f;
      b.st = g > .5f ? S(k<3 ? 0x3af5ff : 0xff478f, M_GLOW, .4f, .9f * g) : S(0x8a9088, M_GLOW, .4f, .02f + .2f * g);
      if (c.tube[k] == 2) b.st = S(0x3a3c3a, M_PLAIN, .4f);
      for (int e = -1; e <= 1; e += 2) b.bbox({x + e * .95f - .9f, CEIL - .068f, z - .055f}, {x + e * .95f + .9f, CEIL - .036f, z + .055f});
      if(g>.02f && near_){
        float side=k<3?-1.f:1.f;
        b.st=S(k<3?0x13edff:0xff217e,M_GLOW,.32f,.49f*g);
        b.box({x,.008f,side*.705f},{2.518f,.003f,.009f});
        b.box({x,CEIL-.027f,side*.275f},{2.485f,.012f,.02f});
        for(int p=0;p<4;++p) b.box({x, .008f,side*(.42f+.061f*p)},{.101f-.019f*p,.003f,.014f});
      }
      const float away = fabsf(at.x - v.eye.x);
      if (lit && g > .1f && (home == i || (k < 3 && (away < 12 || k == 1)))) R.light(c.out({x, CEIL - .35f, home == i ? z * .8f : 0}), (k<3 ? vec3{.19f,1.40f,2.64f} : vec3{2.16f,.24f,1.13f}) * (g * (home == i ? .72f : away < 12 ? .8f : 1.f)), home == i ? 5.5f : 6);
    }
    if (near_ || (home >= 0 && abs(i - home) == 1)) {
      const float acc = tr.st == TR_GOING && tr.V < 16 ? -.16f : tr.st == TR_COMING && tr.V > .5f ? .20f : 0;
      for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 6; k++)
          for (int e = 0; e < 3; e++) {
            const float x = seatX(k, e) + .1f, ph = x * 1.7f + s, t = gTime;
            if (tornAt(c.hurt, {x, 2.0f, s * .87f}, 1.3f)) continue;
            const float a = (i < CARS ? acc : 0) + bob * (.10f * sinf(t * 3.1f + ph) + .05f * sinf(t * 7.7f + ph * 3)), q = bob * .12f * sinf(t * 2.6f + ph * .5f);
            R.inst(&strapMesh, X * mTrans({x, 2.02f, s * .87f}) * mQuat(qmul(qaxis({0, 0, 1}, a), qaxis({1, 0, 0}, q))));
          }
    }
    b.X = mat4();
    if (len(at - v.eye) < 26)
      for (const Rider &p : c.rider)
        if (p.bay >= 0) {
          Skel k;
          for (int j = 0; j < J_N; j++) k.j[j] = xform(X, p.sk.j[j]);
          if (p.stare > 0) {  // he was not quite done
            const vec3 n = k.j[J_NECK], h = k.j[J_HEAD] - n, f = k.j[J_LOOK] - k.j[J_HEAD], to = norm(v.eye - n), up = norm(vec3{0, 1, 0} + to * .1f);
            const float q = smooth(0, 1, p.stare) + .03f * sinf(gTime * 21) * p.stare;
            k.j[J_HEAD] = n + norm(lerpM(norm(h), up, q)) * len(h);
            k.j[J_LOOK] = k.j[J_HEAD] + norm(lerpM(norm(f), to, q)) * len(f);
          }
          drawPerson(b, k, p.look, len(at - v.eye) < 9 ? 0 : 1);
        }
    if (c.dead && fabsf(at.x - v.eye.x) < 40)
      for (int d = 0; d < 3; d++)
        if (c.leaf[d * 2].open > .3f && !c.leaf[d * 2].gone) arms(b, c, d, c.seed * 9 + (uint32_t)(i * 3 + d));
  }
  for (const Loose &o : loose)
    if (o.kind >= 0) {
      const phys::Body q = space.get(o.body, mix);
      R.inst(&looseMesh[o.kind], mTrans(q.p) * mQuat(q.q));
    }
  // what the front of it lights up
  if (tr.st != TR_NONE && tr.ride != 2 && tr.ride < 4) {
    const Car &f = car[CARS - 1];
    const vec3 n = f.out({HX + .1f, .5f, 0});
    if (n.x < 120) {
      const float k = .16f + .84f * sat(tr.V / 5);  // dipped while it stands: the platform would drown in them
      R.light(n + vec3{.1f, 0, 0}, vec3{3.8f,9.3f,12.f} * k, 75, norm(vec3{1, -.015f, 0}), .88f);
      R.light(n + vec3{.7f, -.2f, 0}, vec3{.7f, .6f, .42f} * (.3f + .7f * k), 4);
    }
  } else if (tr.ride == 2 && home == CARS - 1)
    for (int s = -1; s <= 1; s += 2) R.light(car[CARS - 1].out({HX + .1f, .5f, s * .95f}), {2.8f,6.6f,9.f}, 60, {1, -.03f, 0}, .88f);
  // the tunnel: all of it between stations, else only what lies beyond the station's own
  const bool ours = tr.ride == 2, ends = tr.ride == 1 || tr.ride == 3;
  if (ours || ends) {
    const float S = ours ? lerpM(tr.S - tr.V / 120, tr.S, mix) : 0, at = v.eye.x;
    // In ride 1 the walls stand; tr.S takes over where they stood, so that nothing jumps. In ride 3 they stand where they were when it began.
    const float shift = ours ? S : tr.ride == 3 ? tr.S : 0;
    const int a = (int)floorf((at - 54 + shift) / SEG), z = (int)floorf((at + 60 + shift) / SEG);
    for (int n = a; n <= z; n++) {
      const float x = n * SEG - shift;
      if (!ours && x + SEG > -TUNNEL_X && x < TUNNEL_X) continue;
      const SegKind k = segOf(n);
      R.inst(&segMesh[k], mTrans({x, 0, 0}));
      if (fabsf(x + 6 - at) > 34) continue;
      if (k == SG_LAMP) {
        R.light({x + 6, 2.2f, 3.5f}, {.2f,1.7f,3.8f}, 9);
        R.light({x + 9, 2.2f, FAR_Z - .6f}, {3.f,.12f,1.2f}, 9);
      } else if (k == SG_WORK)
        R.light({x + 6, 2.6f, 3.6f}, {3.4f,.3f,.86f}, 10);
      else if (k == SG_GHOST && ours && (n * 7 % 3 || n % 2 == 0)) {
        Rng r((uint32_t)n * 77 + 5);
        for (int e = 0; e < 2 + n % 2; e++) {
          Look l;
          l.skin = vec3{.40f, .46f, .36f} * r.r(.8f, 1.1f);
          l.top = vec3{r.r(.08f, .3f), r.r(.08f, .25f), r.r(.08f, .3f)};
          l.pants = {.09f, .09f, .12f}, l.shoe = {.04f, .04f, .04f}, l.hair = vec3{.10f, .08f, .06f} * r.f();
          l.topT = r.i(5);
          const vec3 at{x + (e + r.r(.15f, .85f)) * SEG / (2 + n % 2), 0, e ? r.r(1.6f, 3.0f) : r.r(-.4f, 1.6f)};
          drawPerson(b, walkSkel(at, atan2f(v.eye.z - at.z, v.eye.x - at.x), 0, 0, 0, 0, false, l, n * 3 + e), l, 1);
        }
      }
      if (k == SG_GHOST && n % 2)
        R.light({x + 6, 3.3f, .8f}, vec3{.2f,1.72f,2.8f} * (sinf(gTime * 17 + n) * sinf(gTime * 5.1f) > -.3f ? 1.f : .1f), 11);
      else if (k == SG_WALL)
        R.light({x + 3, 1.5f, MID_Z - .6f}, {1.6f, .22f, .12f}, 5);
    }
    if (ours && tr.passV != 0)
      for (int i = 0; i < CARS; i++) {
        const mat4 X = mTrans({tr.passX + (i - 2) * PITCH - 40, 0, FAR_TRACK_Z});
        for (int s = 0; s < 3; s++) R.inst(&styleMesh[i == CARS - 1 ? 2 : i == 0 ? 3 : i % 2][s], X);
        for (int k = 0; k < 12; k++) R.inst(&leafWin[0], X * mTrans({DOORS[k % 6 / 2] + (k % 2 ? 1 : -1) * LEAF * .5f, 0, (k < 6 ? -1 : 1) * (HZ - .045f)}));
        for (int s = 0; s < 3; s++) {
          const vec3 q = xform(X, {DOORS[s], 1.9f, -.3f});
          if (fabsf(q.x - at) < 30) R.light(q, {.31f,1.55f,2.2f}, 6);
        }
      }
  }
}
}  // namespace under
