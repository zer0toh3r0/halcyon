// ============================================================================
//  6. CHARACTERS
//     A person is 23 joint positions. The same representation is posed by the
//     animator, simulated by the bail ragdoll, recorded for replays and skinned
//     every frame, so all of those blend freely.
// ============================================================================

enum Joint {
  J_PELVIS,
  J_CHEST,
  J_NECK,
  J_HEAD,
  J_LOOK,
  J_SHL,
  J_ELL,
  J_HAL,
  J_SHR,
  J_ELR,
  J_HAR,
  J_HIPL,
  J_KNL,
  J_ANL,
  J_HIPR,
  J_KNR,
  J_ANR,
  J_TOEL,
  J_TOER,
  J_SOL,
  J_SOR,
  J_PML,
  J_PMR,
  J_N
};  // SO: sole under the ankle. PM: a point off the palm; the further out, the tighter the grip
struct Skel {
  vec3 j[J_N];
};
static const float THIGH = .43f, SHIN = .42f, UARM = .28f, FARM = .27f, ANKLE = .082f;

static constexpr unsigned GANG_COL[6]={0xff305f,0x468aff,0x11f6ed,0xcf78ff,0xa3ff31,0xff8826};
enum CastId { C_DEX, C_MINA, C_MURRAY, C_LORRAINE, C_MO, C_VIC, C_CHIP, C_LOTT, C_BEA, C_DOT, C_FAY, C_FARE, C_SLEDGE, C_VALE, C_KILO, C_SABLE, C_MOTH, C_WRENCH, C_BROKER, C_HOUR, C_WICK, C_MOLE, C_STATIC, C_HALO, C_IDLE, C_TORQUE, C_SPIN, C_WREN, C_MARLOW, C_OSEI, C_NAND, C_TRASK, C_RENN, C_SOREL, C_ROLES };
static_assert(C_SPIN==26 && C_WREN==27 && C_ROLES==34);
struct Look {
  vec3 skin, top, pants, shoe, hair, hat;
  int hatT = 0, topT = 0, hairT = 0, bag = 0;
  float baggy = 1, scale = 1, bulk = 1;
  vec3 bagC{.2f, .2f, .22f};
  vec3 top2{.80f, .78f, .72f}, sole{.86f, .84f, .78f}, trim{.8f, .8f, .8f};
  float belly = 0;
  int shoeT = 0, beard = 0, hold = 0;
  int wear = 0;
  bool longS = false, fem = false, skirt = false, stripes = false, open = false, glasses = false, phones = false, capBack = false, hero = false;
  uint32_t face = 0, eyes = 0;  // whose face it is (0: worked out from the rest) and the colour of his eyes, if they are to be of a certain kind
  float age = -9;               // -.4 a youngster, 0 about thirty, 1 past seventy; -9 leaves it to chance
  int cut = -1, mane = -1;      // a certain haircut (Cut) and beard (Beard)
  int lcRole = -1;
  float lcClock = 0, lcMotion = 0;
  bool lcSeated = false;
  uint8_t streetRole = 0;  // StreetCast::Job, in the padding before ndCrew. Ambient wardrobes only.
  // Visual routing only, in the two remaining alignment bytes. Nothing new is serialized.
  uint8_t skinID = 0, style = 0;
  int ndCrew = -1;  // visual identifier only
};  // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun   shoeT 0 skate shoe 1 leather 2 boot   beard 1 goatee 2 full 3 stubble   hold 1 phone 2 coffee
// IDs 1..8 match Role. An actor keeps the same clothes through the wardrobe,
// replay, ragdoll and dismemberment paths. Never advance the simulation RNG for art.
enum : uint8_t { SK_LOCAL=0, SK_RIOT=9, SK_ROAD, SK_JUNIOR, SK_HIRED, SK_LOTT,
                 SK_UNIT, SK_SUPPLIER, SK_CORNER, SK_DISTRICT, SK_CAST=255 };
static_assert(offsetof(Look,ndCrew)==offsetof(Look,lcSeated)+4, "Keep Look layout");
static uint32_t npcKey(const Look &l) {
  // Do not seed from changing properties such as lifted cameras or cut masks.
  uint32_t h = (l.style | (l.skinID<<8) | (l.streetRole<<16) | (unsigned(l.ndCrew+1)<<24)) ^ l.face;
  h ^= uint32_t(l.scale*31753.f)*0x9e3779b9u;
  h ^= uint32_t(l.bulk*61507.f)*0x85ebca6bu;
  h ^= h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}
static bool paddockLook(const Look &l){return l.skinID==SK_CAST&&l.style>=128&&l.style<=145;}
static int npcAug(const Look &l) {
  if(paddockLook(l))return l.style==132||l.style==143?2:1;
  if(l.skinID==SK_CAST || l.lcRole>=0 || l.hero) return 0;
  unsigned heavy=l.skinID==SK_JUNIOR?0u:l.ndCrew>=0?22u:l.skinID==SK_RIOT?26u:12u;
  if(l.streetRole){
    // Door, foundry, elder, dock, pumps, bridge, rigs, salvage and water supply.
    constexpr uint64_t rig=(1ull<<7)|(15ull<<13)|(1ull<<20)|(1ull<<29)|(1ull<<32)|
      (1ull<<33)|(1ull<<38)|(1ull<<41)|(1ull<<45)|(1ull<<47)|(1ull<<55)|(1ull<<57);
    heavy=(rig>>(l.streetRole&63))&1 ? 40u:9u;
  }
  unsigned k=(npcKey(l)>>12)%100;
  return k<heavy ? 2 : k<(l.ndCrew>=0?90u:l.skinID==SK_JUNIOR?35u:72u) ? 1 : 0;
}
static bool npcHeavy(const Look &l){return npcAug(l)==2;}
static bool npcBenchmark(const Look &l){return l.skinID==SK_CAST||l.hero||l.lcRole>=0;}
enum Wear {
  WR_BELT = 1,
  WR_BADGE = 2,
  WR_VEST = 4,
  WR_APRON = 8,
  WR_CAMERA = 16,
  WR_SCARF = 32,
  WR_SHORTS = 64,
  WR_BRASS = 128,
  WR_POUCH = 256,
  WR_PATCH = 512,
  WR_TIE = 1024,
  WR_NUDITY = 2048,
  WR_TORN = 4096
};  // Look::wear, extras worn on top: duty belt with holster, badge, reflective vest, apron, camera round the neck, scarf, short trousers, two rows of brass. NUDITY: nothing on below the waist, genitals drawn. TORN: what is left of it
    // buttons, waist pouch, shoulder patches, collar and tie

static vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole) {  // middle joint of a two-bone limb; clamps the target to reach
  vec3 d = c - a;
  float L = len(d), mx = (l1 + l2) * .999f;
  if (L > mx) {
    c = a + d * (mx / L);
    d = c - a;
    L = mx;
  }
  if (L < 1e-3f) return a + norm(pole) * l1;
  vec3 u = d / L;
  float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = sqrtf(std::max(0.f, l1 * l1 - x * x));
  vec3 p = projPlane(pole, u);
  return a + u * x + norm(p) * h;
}
// Palm direction of a relaxed hand: the thumb side turns to the front of the body.
static vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q) {
  vec3 t = norm(projPlane(front + spine * .45f, fd));
  return q ? cross(t, fd) : cross(fd, t);
}
struct BodyIn {
  vec3 pelvis, up, hipR, spine, shR, anL, anR, toeL, toeR, haL, haR, look, kneeL, kneeR, elbL, elbR, upL{0, 1, 0}, upR{0, 1, 0}, pmL{0, 0, 0}, pmR{0, 0, 0};
  float shW = .185f, girth = 1;
};
static Skel solveBody(BodyIn b) {
  Skel s;
  vec3 *j = s.j;
  j[J_PELVIS] = b.pelvis;
  j[J_HIPL] = b.pelvis - b.hipR * .095f - b.up * .03f;
  j[J_HIPR] = b.pelvis + b.hipR * .095f - b.up * .03f;
  j[J_CHEST] = b.pelvis + b.spine * .36f;
  vec3 nk = norm(b.spine + b.up * .5f);
  j[J_NECK] = j[J_CHEST] + nk * .145f;
  vec3 hd = norm(nk + b.up * .8f + b.look * .25f);
  j[J_HEAD] = j[J_NECK] + hd * .140f;
  j[J_LOOK] = j[J_HEAD] + b.look * .2f;
  for (int q = 0; q < 2; q++) {  // the shoulder rises with a raised arm
    vec3 sh = j[J_CHEST] + nk * .085f + b.shR * (q ? b.shW : -b.shW), &ha = q ? b.haR : b.haL;
    {
      vec3 f = norm(cross(b.spine, b.hipR)), d = ha - b.pelvis;
      float x = dot(d, b.hipR) / (.235f * b.girth), z = dot(d, f) / (.190f * b.girth), y = dot(d, b.spine), r = sqrtf(x * x + z * z);
      if (r < 1 && r > .01f)
        ha += (b.hipR * (x * .235f) + f * (z * .190f)) * (b.girth * (1 / r - 1) * smooth(0, .5f, r) * smooth(-.38f, -.24f, y) * smooth(.45f, .30f, y));
    }  // hands stay outside the clothes
    sh += nk * (.045f * sat(dot(ha - sh, nk) * 2.4f));
    int S0 = q ? J_SHR : J_SHL;
    j[S0] = sh;
    j[S0 + 2] = ha;
    j[S0 + 1] = ik2(sh, j[S0 + 2], UARM, FARM, q ? b.elbR : b.elbL);
    vec3 pm = q ? b.pmR : b.pmL, fd = norm(j[S0 + 2] - j[S0 + 1]);
    if (len(pm) < .01f) pm = restPalm(fd, cross(b.spine, b.shR), b.spine, q) * .07f;
    j[q ? J_PMR : J_PML] = j[S0 + 2] + pm;
    int H = q ? J_HIPR : J_HIPL, T = q ? J_TOER : J_TOEL;
    vec3 an = q ? b.anR : b.anL;
    j[H + 2] = an;
    j[H + 1] = ik2(j[H], j[H + 2], THIGH, SHIN, q ? b.kneeR : b.kneeL);
    j[T] = j[H + 2] + ((q ? b.toeR : b.toeL) - an);
    j[q ? J_SOR : J_SOL] = j[H + 2] - (q ? b.upR : b.upL) * ANKLE;
  }
  return s;
}

// ---- rigid parts ----
// Heads, hair, hats, hands and shoes are modelled once in their own frame (x forward, y up, z right) and stamped with a palette;
// a template vertex stores (palette slot, shade) in its colour.
enum Slot { C_SKIN, C_LIP, C_GOAT, C_BEARD, C_WHITE, C_IRIS, C_HAIR, C_HAT, C_HAT2, C_SHOE, C_SOLE, C_TRIM, C_LACE, C_TIP, C_N };
static vec3 slot(int c, float shade = 1) { return {c / 255.f, shade * (180 / 255.f), 0}; }
static void stamp(MB &m, const Mesh &t, const mat4 &X, const Finish *pal) {
  auto &o = *m.out;
  uint32_t b = (uint32_t)o.v.size();
  o.v.resize(b + t.v.size());
  Vtx *d = &o.v[b];
  for (const Vtx &q : t.v) {
    const Finish &f = pal[q.c[0]];
    float s = q.c[1] / 180.f;
    *d++ = {xform(X, q.p), xdir(X, q.n), q.uv, {MB::b8(f.col.x * s), MB::b8(f.col.y * s), MB::b8(f.col.z * s), f.mat == M_GARB ? (uint8_t)36 : (uint8_t)255}, {f.mat, MB::b8(f.rough), 0, f.mat == M_GARB ? MB::b8(f.param) : (uint8_t)0}};
  }
  size_t k = o.i.size();
  o.i.resize(k + t.i.size());
  for (uint32_t i : t.i) o.i[k++] = b + i;
}
static void sheet(Mesh &o, int nu, int nv, const std::function<vec3(float, float)> &P,
                  const std::function<vec3(float, float, vec3)> &C) {  // parametric surface over the unit square
  uint32_t b = (uint32_t)o.v.size();
  const float e = .012f;
  for (int j = 0; j <= nv; j++)
    for (int i = 0; i <= nu; i++) {
      float u = (float)i / nu, v = (float)j / nv;
      vec3 p = P(u, v), du = P(u + e, v) - P(u - e, v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)), n = cross(dv, du);
      if (len(n) < 1e-9f) n = p;
      vec3 c = C(u, v, p);
      Vtx x;
      x.p = p;
      x.n = norm(n);
      x.uv = {u * .8f, v * .5f};
      x.c[0] = MB::b8(c.x);
      x.c[1] = MB::b8(c.y);
      o.v.push_back(x);
    }
  for (int j = 0; j < nv; j++)
    for (int i = 0; i < nu; i++) {
      uint32_t k = b + j * (nu + 1) + i;
      for (uint32_t q : {k, k + nu + 1, k + nu + 2, k, k + nu + 2, k + 1}) o.i.push_back(q);
    }
}
static float curve(const float (*t)[2], int n, float x) {  // smooth lookup in a table of (x, y)
  if (x <= t[0][0]) return t[0][1];
  for (int i = 1; i < n; i++)
    if (x <= t[i][0]) {
      float h = t[i][0] - t[i - 1][0], u = (x - t[i - 1][0]) / h;
      auto sl = [&](int k) { return k <= 0 || k >= n - 1 ? 0.f : (t[k + 1][1] - t[k - 1][1]) / (t[k + 1][0] - t[k - 1][0]); };
      float a = t[i - 1][1], b = t[i][1], ma = i == 1 ? (b - a) / h : sl(i - 1), mb = i == n - 1 ? (b - a) / h : sl(i), u2 = u * u, u3 = u2 * u;
      return a * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
    }
  return t[n - 1][1];
}
// Skull and face: front, back and side profiles with the features pushed out of them. th = 0 is the nose, y runs chin to crown.
static vec3 headP(float th, float y, bool face) {
  static const float F[][2] = {{-.122f, .030f}, {-.116f, .060f}, {-.104f, .080f}, {-.085f, .082f}, {-.055f, .086f}, {-.02f, .087f},
                               {.015f, .085f},  {.04f, .092f},   {.07f, .091f},   {.10f, .076f},   {.122f, .045f},  {.134f, 0}},
                     B[][2] = {{-.122f, .005f}, {-.10f, .025f}, {-.07f, .054f}, {-.03f, .087f}, {.02f, .104f},
                               {.06f, .107f},   {.09f, .093f},  {.115f, .060f}, {.134f, 0}},
                     Wd[][2] = {{-.122f, .018f}, {-.112f, .036f}, {-.09f, .052f}, {-.06f, .061f}, {-.03f, .068f}, {0, .073f},
                                {.03f, .076f},   {.065f, .076f},  {.095f, .062f}, {.118f, .040f}, {.134f, 0}};
  float c = cosf(th), s = sinf(th), p = c > 0 ? .88f : 1.f;
  float x = powf(fabsf(c), p) * (c > 0 ? curve(F, 12, y) : -curve(B, 9, y)), z = sgn(s) * powf(fabsf(s), p) * curve(Wd, 11, y);
  if (!face || c < 0) return {x, y, z};
  auto g = [](float d, float w) { return expf(-d * d / (w * w)); };
  float az = fabsf(z);
  x -= .009f * g(y - .016f, .013f) * g(az - .031f, .016f);
  x += .004f * g(y - .038f, .010f) * g(az - .028f, .022f);
  z += sgn(z) * .004f * g(y + .012f, .018f) * g(az - .058f, .02f);
  x += .003f * g(y + .012f, .02f) * g(az - .04f, .016f);
  x += (.023f * smooth(.030f, -.022f, y) * smooth(-.043f, -.031f, y)) * g(z, y < -.012f ? .0135f : .0095f);
  x += .0055f * (g(y + .053f, .0055f) + g(y + .066f, .0065f)) * g(z, .021f);
  x -= .003f * g(y + .0592f, .0030f) * g(z, .024f);
  x += .006f * g(y + .102f, .014f) * g(z, .022f);
  return {x, y, z};
}
static float faceTh(float u) {
  float t = u * 2 - 1;
  return PI * t * (.52f + .48f * t * t);
}                                               // denser columns on the face
static const Mesh &headMesh(int q, bool fem) {  // women: finer nose and jaw, thinner higher brows, lashes
  static Mesh M[2][3];
  Mesh &o = M[fem][q];
  if (!o.v.empty()) return o;
  int nu = q == 2 ? 44 : q ? 26 : 10, nv = q == 2 ? 34 : q ? 19 : 7;
  MB b(&o);
  auto Y = [](float v) { return lerpM(-.122f, .134f, v < .75f ? v * .92f : .69f + (v - .75f) * 1.24f); };
  sheet(
      o, nu, nv,
      [&](float u, float v) {
        vec3 p = headP(faceTh(u), Y(v), q > 0);
        if (fem) {
          float y = p.y;
          if (p.x > 0) p.x -= .009f * expf(-p.z * p.z * 5500) * smooth(.025f, -.018f, y) * smooth(-.043f, -.031f, y);
          p.z *= 1 - .13f * smooth(-.015f, -.105f, y);
          p.x *= 1 - .06f * smooth(-.05f, -.11f, y);
          p.y = y < -.03f ? -.03f + (y + .03f) * .93f : y;
        }
        return p;
      },
      [&](float u, float, vec3 p) {
        float th = fabsf(faceTh(u)), az = fabsf(p.z), y = p.y;
        if (q && y > -.071f && y < -.0465f && az < .025f && p.x > .06f) return slot(C_LIP);
        if (th < 1.0f && y < -.042f && az < .034f) return slot(C_GOAT);
        if (th < 1.75f && y < lerpM(-.036f, .012f, smooth(.5f, 1.5f, th))) return slot(C_BEARD);
        return slot(C_SKIN, 1 - .22f * expf(-(y - .02f) * (y - .02f) * 5000) * expf(-(az - .031f) * (az - .031f) * 4000) * (p.x > 0));
      });
  for (float s : {-1.f, 1.f}) {
    b.st = S(slot(C_SKIN, .96f));
    b.ball({-.008f, .002f, s * .077f}, {.018f, .030f, .009f}, q ? 10 : 6, q ? 7 : 4);
    if (!q) continue;
    b.st = S(slot(C_SKIN, .70f));
    b.ball({-.006f, .003f, s * .0835f}, {.010f, .018f, .004f}, 7, 5);
    b.st = S(slot(C_WHITE));
    b.ball({.0635f, .015f, s * .031f}, {.0135f, .0088f, .0150f}, 10, 8);
    b.st = S(slot(C_IRIS));
    b.ball({.0720f, .0145f, s * .0305f}, {.0062f, .0066f, .0062f}, 8, 6);
    b.st = S(slot(fem ? C_IRIS : C_SKIN, fem ? 1 : .80f));
    b.ball({.0638f, .0212f, s * .0312f}, {.0148f, fem ? .0048f : .0058f, .0162f}, 10, 6);
    b.st = S(slot(C_SKIN, .80f));
    b.ball({.0632f, .0075f, s * .0312f}, {.0138f, .0042f, .0155f}, 10, 6);
    Ring br[5];
    const float bx[] = {.0905f, .0915f, .0885f, .0810f, .0700f}, by[] = {.0355f, .0385f, .0405f, .0390f, .0340f}, bz[] = {.011f, .020f, .031f, .043f, .054f},
                br_[] = {.0030f, .0044f, .0042f, .0034f, .0012f};
    for (int i = 0; i < 5; i++) br[i] = {{bx[i], by[i] + .003f * fem, s * bz[i]}, {.0042f, 0, 0}, {0, br_[i] * (fem ? .55f : 1), 0}, slot(C_HAIR)};
    b.loft(br, 5, 6);
  }
  return o;
}
static vec3 headOff(vec3 p, float t) { return p + norm(p - vec3{-.008f, std::min(p.y, .02f), 0}) * t; }
static const Mesh &hairMesh(int type, bool hat, bool lo) {
  static Mesh M[10][2][2];
  Mesh &o = M[type][hat][lo];
  if (!o.v.empty()) return o;
  MB b(&o);
  static const float HL[][2] = {{0, .084f},      {.45f, .081f},  {.75f, .064f},  {.98f, .040f},   {1.18f, .012f},  {1.33f, -.014f},
                                {1.50f, -.012f}, {1.64f, .032f}, {1.90f, .030f}, {2.12f, -.012f}, {2.45f, -.056f}, {3.15f, -.072f}};
  int nu = lo ? 12 : 40, nv = lo ? 5 : 11;
  static const float TH[] = {.011f, .017f, .055f, .003f, .009f, .018f, .012f, .007f, .008f, .010f};
  float T = TH[type];
  float top = type == 8 ? .070f : .1335f;
  auto wave = [](float a, float k) { return sinf(a * k) * .6f + sinf(a * k * 1.73f + 2) * .4f; };
  sheet(
      o, nu, nv,
      [=](float u, float v) {
        float th = u * TAU - PI, a = fabsf(wrapPi(th));
        float y0 = curve(HL, 12, a);
        if (type == 8) y0 = std::min(y0, .062f);
        float y = lerpM(y0, std::max(top, y0), 1 - powf(1 - v, 1.5f));
        float t = T * smooth(-.02f, .22f, v);
        if (hat)
          t = type == 2 ? .034f * smooth(.05f, -.01f, y) * smooth(-.02f, .22f, v) : std::min(t, .007f);
        else if (type == 2)
          t += .005f * wave(th * 3 + v * 9, 2.3f) * smooth(0, .3f, v);
        else if (type == 6)
          t += .022f * smooth(.25f, .7f, v) * powf(fabsf(sinf(th * 5.5f + v * 2)), 2);
        else if (type == 7)
          t += .004f * cosf(headP(th, y, false).z * 330);
        else if (type != 3)
          t += T * .22f * wave(th + v * .8f, 7) * smooth(.1f, .4f, v);
        if (type == 8) t = t * smooth(1, .75f, v) - .022f * smooth(1.30f, 1.02f, a);
        return headOff(headP(th, y, false), t - (v < .001f ? .006f : 0));
      },
      [=](float u, float v, vec3) {
        float s = type == 7 ? 1 : .88f + .16f * wave(u * TAU, 11) + .10f * v;
        return slot(type == 6 && v > .45f && fabsf(sinf((u * TAU - PI) * 5.5f + v * 2)) > .55f ? C_TIP : C_HAIR, s);
      });
  if (type == 1 || type == 5) {
    float bot = type == 1 ? -.245f : -.085f;
    sheet(
        o, lo ? 10 : 30, lo ? 4 : 10,
        [=](float u, float v) {
          float a = lerpM(1.12f, TAU - 1.12f, u), y = lerpM(hat ? .04f : .075f, bot, v), k = smooth(-.03f, -.10f, y), back = fabsf(wrapPi(a - PI));
          vec3 p = headOff(headP(a, std::max(y, -.045f), false), .013f + .004f * wave(a, 9));
          vec3 q{-.045f + cosf(a) * (type == 1 ? .080f + .03f * smooth(-.12f, -.24f, y) : .066f), y, sinf(a) * (type == 1 ? .092f : .086f)};
          p = lerpM({p.x, y, p.z}, q, k);
          p.y += .03f * smooth(1.f, 1.9f, back) * v;
          p.x += .006f * wave(a + v, 6) * v;
          return p;
        },
        [=](float u, float v, vec3) { return slot(C_HAIR, .86f + .2f * wave(u * 5, 9) - .1f * v); });
  }
  if (type == 4) {
    Ring g[] = {
        {{-.098f, .050f, 0}, {0, .014f, 0}, {0, 0, .014f}, slot(C_TRIM)},           {{-.118f, .052f, 0}, {.006f, .020f, 0}, {0, 0, .022f}, slot(C_HAIR)},
        {{-.145f, .020f, 0}, {.020f, .010f, 0}, {0, 0, .026f}, slot(C_HAIR, 1.1f)}, {{-.150f, -.045f, 0}, {.021f, 0, 0}, {0, 0, .025f}, slot(C_HAIR)},
        {{-.140f, -.11f, 0}, {.014f, 0, 0}, {0, 0, .017f}, slot(C_HAIR, .9f)},      {{-.133f, -.15f, 0}, {.003f, 0, 0}, {0, 0, .004f}, slot(C_HAIR, .8f)}};
    b.loft(g, 6, lo ? 6 : 12);
  }
  if (type == 9) {
    b.st = S(slot(C_HAIR, 1.05f));
    b.ball({-.118f, .062f, 0}, {.034f, .036f, .038f}, lo ? 7 : 14, lo ? 5 : 9);
  }
  return o;
}
static float skullAt(float th, float y);  // how far the head reaches in a direction, at a height
static const Mesh &hatMesh(int type, int q) {
  static Mesh M[9][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  int nu = q == 2 ? 56 : q ? 28 : 12;
  auto rim = [](float th, float y, float t) {
    const float r = skullAt(th, std::min(y, .060f)) + t;
    return vec3{-.013f + r * cosf(th), y, r * sinf(th)};
  };
  // crown profile: rows of (height, offset from the skull, scale toward the crown, slot, shade)
  struct Row {
    float y, t, k;
    int c;
    float s;
  };
  auto crown = [&](const Row *r, int n, float tilt, float back, float rib) {
    sheet(
        o, nu, n - 1,
        [=](float u, float v) {
          float x = v * (n - 1);
          int i = std::min(n - 2, (int)x);
          float f = x - i;
          float th = u * TAU, y = lerpM(r[i].y, r[i + 1].y, f), t = lerpM(r[i].t, r[i + 1].t, f), k = lerpM(r[i].k, r[i + 1].k, f);
          vec3 p = rim(th, y, t + rib * cosf(th * 28) * (k > .3f));
          return vec3{p.x * k - back * (1 - k), y + p.x * tilt * k, p.z * k};
        },
        [=](float, float v, vec3) {
          const Row &w = r[std::min(n - 1, (int)(v * (n - 1) + .5f))];
          return slot(w.c, w.s);
        });
  };
  if (type == 1) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT, .5f},      {.030f, .011f, 1, C_HAT, .84f},     {.044f, .0155f, 1, C_HAT, .96f},
                            {.064f, .0155f, 1, C_HAT, 1},       {.076f, .011f, 1, C_HAT, .60f},     {.081f, .009f, 1, C_HAT, .9f},
                            {.098f, .012f, .97f, C_HAT, 1},     {.121f, .012f, .87f, C_HAT, 1.02f}, {.140f, .012f, .67f, C_HAT, 1.05f},
                            {.154f, .012f, .37f, C_HAT, 1.05f}, {.158f, .012f, 0, C_HAT, .95f}};
    crown(r, 11, .20f, .034f, q ? .0016f : 0);
  }
  if (type == 2) {
    static const Row r[] = {{.034f, .004f, 1, C_HAT, .5f},      {.034f, .009f, 1, C_HAT, .9f},      {.075f, .012f, 1, C_HAT, 1},
                            {.104f, .012f, .92f, C_HAT, 1.02f}, {.128f, .012f, .74f, C_HAT, 1.04f}, {.143f, .012f, .44f, C_HAT, 1.04f},
                            {.149f, .012f, 0, C_HAT, 1.04f}};
    crown(r, 7, .10f, 0, 0);
    b.st = S(slot(C_HAT2));
    b.ball({0, .149f, 0}, {.007f, .005f, .007f}, 6, 4);
    for (float d : {0.f, -.004f})
      sheet(
          o, q == 2 ? 28 : q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            const float x = sinf((u - .5f) * PI), a = x * 1.04f;
            vec3 p = rim(a, .040f, .010f);
            float s = sinf(a);
            float out = .076f * v * powf(std::max(0.f, 1 - powf(fabsf(x), 2.8f)), .52f);
            return vec3{p.x + out, .052f + d - .030f * s * s * (.35f + v) - .012f * v * v, p.z * (1 + .04f * v)};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .55f : 1); });
  }
  if (type == 3) {
    static const Row r[] = {{.028f, .056f, 1, C_HAT, .80f},     {.030f, .058f, 1, C_HAT, .95f}, {.046f, .034f, 1, C_HAT, .92f},
                            {.058f, .013f, 1, C_HAT, .75f},     {.090f, .013f, .98f, C_HAT, 1}, {.132f, .012f, .88f, C_HAT, 1.02f},
                            {.146f, .012f, .70f, C_HAT, 1.05f}, {.148f, .012f, 0, C_HAT, 1.05f}};
    crown(r, 8, .04f, 0, 0);
  }
  if (type == 4) {
    static const Row r[] = {{.050f, .062f, 1, C_HAT, .7f},  {.053f, .066f, 1, C_HAT, 1},        {.046f, .036f, 1, C_HAT, .95f},
                            {.044f, .012f, 1, C_HAT2, .7f}, {.068f, .012f, 1, C_HAT2, 1},       {.072f, .013f, 1, C_HAT, .95f},
                            {.125f, .010f, .92f, C_HAT, 1}, {.160f, .006f, .76f, C_HAT, 1.03f}, {.150f, .002f, .30f, C_HAT, .85f},
                            {.146f, 0, 0, C_HAT, .8f}};
    crown(r, 10, .05f, 0, 0);
  }
  if (type == 6) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT2, .7f},     {.032f, .011f, 1, C_HAT2, 1},      {.066f, .013f, 1, C_HAT2, 1.2f},
                            {.068f, .013f, 1, C_HAT, .9f},      {.094f, .027f, 1, C_HAT, 1},       {.112f, .040f, 1, C_HAT, 1.05f},
                            {.122f, .038f, .96f, C_HAT, 1.05f}, {.128f, .020f, .70f, C_HAT, 1.0f}, {.126f, .010f, 0, C_HAT, 1}};
    crown(r, 9, .16f, 0, 0);
    for (float d : {0.f, -.004f})
      sheet(
          o, q == 2 ? 28 : q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            const float x = sinf((u - .5f) * PI), a = x * 1.0f;
            vec3 p = rim(a, .036f, .010f);
            float e = sinf(a), out = .057f * v * powf(std::max(0.f, 1 - powf(fabsf(x), 2.6f)), .52f);
            return vec3{p.x + out, .046f + d - .018f * e * e - .026f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .6f : 1.6f); });
    if (q) {
      b.st = S(slot(C_TRIM));
      b.ball({.118f, .092f, 0}, {.006f, .017f, .014f}, 8, 6);
    }
  }
  if (type == 7) {
    static const Row r[] = {{.030f, .030f, 1, C_HAT, .7f},      {.032f, .038f, 1, C_HAT, .95f}, {.044f, .024f, 1, C_HAT, .92f},
                            {.070f, .024f, 1, C_HAT, 1},        {.105f, .024f, .95f, C_HAT, 1}, {.140f, .022f, .78f, C_HAT, 1.02f},
                            {.163f, .020f, .48f, C_HAT, 1.05f}, {.172f, .020f, 0, C_HAT, 1.05f}};
    crown(r, 8, .06f, 0, 0);
    if (q) {
      b.st = S(slot(C_HAT, 1.06f));
      for (float z : {-.022f, 0.f, .022f}) {
        Ring g[7];
        for (int i = 0; i < 7; i++) {
          float a = lerpM(.55f, 2.6f, i / 6.f);
          g[i] = {{.122f * cosf(a), .064f + .112f * sinf(a), z}, {0, 0, .005f}, vec3{cosf(a), sinf(a), 0} * .005f, slot(C_HAT, 1.06f)};
        }
        b.loft(g, 7, 5);
      }
      sheet(
          o, 12, 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.7f;
            vec3 p = rim(a, .034f, .034f);
            return vec3{p.x + .030f * v * cosf(a), .036f - .008f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT, .97f); });
    }
  }
  if (type == 8) {
    static const Row r[] = {{.030f, .004f, 1, C_HAT, .7f}, {.030f, .012f, 1, C_HAT, .95f}, {.085f, .014f, 1, C_HAT, .98f}, {.094f, .020f, 1, C_HAT, .85f},
                            {.135f, .040f, 1, C_HAT, 1},   {.175f, .042f, .98f, C_HAT, 1}, {.198f, .030f, .80f, C_HAT, 1}, {.205f, .010f, 0, C_HAT, .95f}};
    crown(r, 8, .05f, .006f, q ? .004f : 0);
  }
  if (type == 5)
    sheet(
        o, q ? 22 : 10, q ? 9 : 5,
        [=](float u, float v) {
          float f = (u - .5f) * (4.7f + 1.75f * smooth(.10f, .62f, v)), x = lerpM(.082f, -.150f, v),
                k = v < .3f ? lerpM(.94f, 1.06f, sinf(v / .3f * PI / 2)) : 1.06f * sqrtf(std::max(0.f, 1 - powf((v - .3f) / .7f, 2.4f)));
          float low = smooth(.30f, .5f, fabsf(u - .5f));
          return vec3{x + .02f * cosf(f) - low * .035f * (1 - v), .005f + cosf(f) * .148f * lerpM(k, std::max(k, .80f), low * smooth(.98f, .85f, v)) - low * .040f, sinf(f) * .108f * k * (1 - .1f * low)};
        },
        [=](float, float v, vec3) { return slot(C_HAT, v < .08f ? .8f : 1); });
  if (type == 5)
    for (Vtx &x : o.v)
      if (const float k = smooth(-.085f, -.125f, x.p.x); k > 0) x.n = norm(lerpM(x.n, norm(x.p - vec3{-.03f, .005f, 0}), k));
  return o;
}
// Left hand, wrist at the origin: x along the fingers, y off the back of the hand, z on the thumb side. Mirrored for the right.
static const Mesh &handMesh(int grip, int q) {
  static Mesh M[2][3];
  Mesh &o = M[grip][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  auto R = [](vec3 c, vec3 d, float w, float t, float s = 1) {
    vec3 n = norm(vec3{-d.y, d.x, 0});
    return Ring{c, {0, 0, w}, n * t, slot(C_SKIN, s)};
  };
  if (!q) {
    float a = grip ? 1.5f : .4f;
    Ring g[] = {R({-.015f, 0, 0}, {1, 0, 0}, .024f, .017f), R({.05f, 0, 0}, {1, 0, 0}, .040f, .016f), R({.09f, -.004f, 0}, {1, -a * .5f, 0}, .039f, .013f),
                R(vec3{.09f, -.004f, 0} + vec3{cosf(a), -sinf(a), 0} * .06f, {cosf(a), -sinf(a), 0}, .030f, .010f)};
    b.loft(g, 4, 7);
    return o;
  }
  Ring p[] = {R({-.018f, 0, 0}, {1, 0, 0}, .023f, .018f), R({.008f, 0, 0}, {1, 0, 0}, .026f, .017f), R({.038f, 0, .001f}, {1, 0, 0}, .037f, .0165f),
              R({.068f, .001f, 0}, {1, 0, 0}, .041f, .015f), R({.088f, 0, 0}, {1, 0, 0}, .0395f, .0115f, .94f)};
  b.loft(p, 5, 12, true, .8f);
  for (int i = 0; i < 4; i++) {
    static const float Ln[] = {.069f, .077f, .072f, .057f};
    float z = .0295f - .0197f * i, r = i == 3 ? .0083f : .0095f, A = 0;
    vec3 c{.079f, 0, z};
    Ring g[6];
    for (int k = 0; k < 6; k++) {
      float s0 = grip ? (k == 1 ? 1.0f : k == 3 ? 1.25f : k == 4 ? .5f : 0) : (k == 1 ? .22f + .06f * i : k == 3 ? .36f : k == 4 ? .2f : 0);
      A += s0;
      vec3 d{cosf(A), -sinf(A), (1.5f - i) * (grip ? -.02f : .05f)};
      g[k] = R(c, d, r * (k == 5 ? .5f : k == 4 ? .9f : 1), r * (k == 5 ? .5f : k == 4 ? .88f : 1.02f), k == 2 ? .94f : 1);
      c += d * (Ln[i] * (k == 0 ? .10f : k == 4 ? .14f : .25f));
    }
    b.loft(g, 6, 7);
  }
  {
    vec3 c{.012f, -.004f, .020f}, d = grip ? norm(vec3{.62f, -.62f, .48f}) : norm(vec3{.72f, -.30f, .62f});
    Ring g[5];
    for (int k = 0; k < 5; k++) {
      if (k == 2) d = grip ? norm(vec3{.72f, -.66f, -.25f}) : norm(vec3{.93f, -.25f, .26f});
      float r = k == 4 ? .005f : k == 0 ? .0135f : .0112f;
      vec3 n = norm(cross(d, vec3{0, 1, 0}));
      g[k] = {c, n * r, cross(n, d) * r * .95f, slot(C_SKIN)};
      c += d * (k == 3 ? .010f : .022f);
    }
    b.loft(g, 5, 7);
  }
  return o;
}
// Glasses: 0 thick frames with dark panes, 1 a pilot's, 2 thin wire with clear glass. They rest on the bridge of the nose and on the ears.
static const Mesh &glassesMesh(int type, int q) {
  static Mesh M[3][2];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  const int n = q ? 28 : 12;
  const Finish frame_ = type == 0 ? S(0x14110f, M_PLAIN, .22f) : type == 1 ? S(0xb08c40, M_METAL, .25f, 0, .9f) : S(0x9a9ca0, M_METAL, .25f, 0, .9f), pane = type == 1 ? S({.030f, .020f, .012f}, M_PLAIN, .07f) : S({.012f, .012f, .014f}, M_PLAIN, .07f);
  const float w = type == 2 ? .0222f : .0265f, h = type == 0 ? .0185f : type == 1 ? .0230f : .0190f, t = type == 0 ? .0022f : .0009f;
  for (float sd : {-1.f, 1.f}) {
    auto P = [&](float a, float k) {
      const float c = cosf(a), s = sinf(a), e = type == 0 ? .62f : .84f;
      float z = sgn(c) * powf(fabsf(c), e) * w * k, y = sgn(s) * powf(fabsf(s), e) * h * k;
      if (type == 1) y -= .0035f * k - .006f * k * (s < 0) * (c < 0 ? -c : 0) * 0, z -= .004f * k * (s < 0) * -s;
      if (type == 0) y += .0022f * k * (c + .3f) * (s > 0);
      const float zz = .0335f + z;
      return vec3{.0945f - 2.6f * zz * zz - .06f * zz - .10f * (y < 0 ? -y : 0), .0135f + y, sd * zz};
    };
    const uint32_t k0 = (uint32_t)o.v.size();
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 6; j++) {
        const float a = TAU * i / n, e = TAU * j / 6;
        const vec3 p = P(a, 1), r = norm(p - P(a, .5f)), f = norm(cross(r, P(a + .05f, 1) - p));
        const vec3 d = r * cosf(e) + f * sinf(e);
        b.st = frame_;
        b.vert(p + d * (t * (type == 0 ? .8f : 1)), d, {i * .1f, j * .1f});
      }
    for (int i = 0; i < n; i++)
      for (int j = 0; j < 6; j++) {
        const uint32_t a = k0 + i * 6 + j, c = k0 + i * 6 + (j + 1) % 6, e = k0 + (i + 1) % n * 6 + j, g = k0 + (i + 1) % n * 6 + (j + 1) % 6;
        b.tri(a, c, g);
        b.tri(a, g, e);
      }
    if (type < 2) {
      b.st = pane;
      const vec3 mid = P(0, 0);
      const uint32_t c0 = b.vert(mid, {1, 0, 0}, {0, 0});
      for (int i = 0; i < n; i++) {
        const vec3 p = P(TAU * i / n, 1);
        b.vert(p, norm(vec3{1, (p.y - mid.y) * 6, (p.z - mid.z) * 9 + sd * .15f}), {p.y * 9, p.z * 9});
      }
      for (int i = 0; i < n; i++) b.tri(c0, c0 + 1 + i, c0 + 1 + (i + 1) % n);
    }
    b.st = frame_;
    const vec3 hinge = P(.45f, 1), ear{-.004f, .020f, sd * .0800f}, tip{-.026f, .002f, sd * .0780f};
    const float r = type == 0 ? .0024f : .0010f;
    b.cyl(hinge, hinge + vec3{-.010f, 0, sd * .0085f}, r * 1.3f, r * 1.2f, 6);
    b.cyl(hinge + vec3{-.010f, 0, sd * .0085f}, ear, r * 1.2f, r, 6);
    b.cyl(ear, tip, r, r * 1.2f, 6);
  }
  b.st = frame_;
  const float y = type == 0 ? .0185f : .0175f;
  b.cyl({.0945f, y, -.0095f}, {.0965f, y + .002f, 0}, t * 1.1f, t * 1.1f, 6);
  b.cyl({.0965f, y + .002f, 0}, {.0945f, y, .0095f}, t * 1.1f, t * 1.1f, 6);
  if (type == 1) b.cyl({.0925f, .0305f, -.016f}, {.0925f, .0305f, .016f}, .0009f, .0009f, 5);
  for (Vtx &x : o.v) x.c[3] = 255;
  return o;
}
// Shoes: ankle at the origin, toe along +x, sole at y = -ANKLE. A last, a sole round it, and on it the pieces a shoe is sewn from.
static const Mesh &shoeMesh(int type, int q) {
  static Mesh M[3][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  const bool dr = type == 1, boot = type == 2;
  const int nu = q == 2 ? 28 : q ? 18 : 8, nv = q == 2 ? 24 : q ? 14 : 6;
  static const float TP[][2] = {{-.080f, -.020f}, {-.074f, .014f}, {-.055f, .026f}, {-.02f, .028f}, {.014f, .022f}, {.05f, -.002f}, {.09f, -.021f}, {.125f, -.028f}, {.155f, -.031f}, {.178f, -.039f}, {.193f, -.053f}, {.200f, -.070f}},
                     WD[][2] = {{-.080f, .037f}, {-.03f, .0375f}, {.02f, .038f}, {.06f, .043f}, {.11f, .0500f}, {.15f, .0490f}, {.200f, .0400f}};
  const float stretch = dr ? 1.05f : 1;
  auto half = [=](float x, float grow) {  // of the outline, seen from below
    const float e = clampf((x - .060f) / (.140f + grow), -1, 1);
    return (curve(WD, 7, x) * (dr ? .84f : 1.f) + grow) * powf(std::max(0.f, 1 - e * e), .36f);
  };
  auto spring = [](float x) { return .009f * smooth(.11f, .21f, x); };  // the toe is off the ground
  auto P = [=](float u, float v) {
    const float vv = .5f - .5f * cosf(PI * clampf(v, 0, 1)), x = lerpM(-.080f, .200f, lerpM(v, vv, .6f)), a = u * TAU, c = cosf(a), s = sinf(a);
    float tp = curve(TP, 12, x), w = std::max(.0015f, half(x, -.0025f));
    if (dr) tp -= .012f * smooth(.02f, .1f, x);
    if (boot) tp += .034f * smooth(.05f, .0f, x);
    tp = std::max(tp, -.069f);
    const float y = lerpM(-.070f, tp, .5f + .5f * sgn(s) * powf(fabsf(s), s > 0 ? .80f : .5f));
    float X = x;
    if (X < 0) X *= 1 - (type ? .40f : .10f) * smooth(-.05f, .015f, y);
    return vec3{X * stretch, y + spring(x) * (1 - .4f * sat((y + .07f) * 20)), sgn(c) * powf(fabsf(c), .74f) * w * lerpM(1, .80f, smooth(-.045f, .02f, y))};
  };
  sheet(o, nu, nv, P, [=](float, float, vec3 p) { return slot(C_SHOE, p.x < -.04f ? .92f : 1); });
  // a piece sewn on: from u0 to u1 round the shoe and v0 to v1 along it, slanting by k, standing off by h with its edges turned down
  auto piece = [&](float u0, float u1, float v0, float v1, float k, float h, int a, int b, vec3 col) {
    sheet(
        o, a, b,
        [=](float s, float t) {
          const float u = lerpM(u0, u1, s), v = lerpM(v0, v1, t) + k * (s - .5f), e = .004f;
          const vec3 p = P(u, v);
          vec3 n = cross(P(u + e, v) - P(u - e, v), P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)));
          n = dot(n, n) > 1e-16f ? norm(n) : vec3{v > .5f ? 1.f : -1.f, 0, 0};
          if (dot(n, p - vec3{p.x * .8f + .012f, -.055f, 0}) < 0) n = -n;
          const float rim = std::min({s, 1 - s, v0 <= 0 ? 1.f : t, v1 >= 1 ? 1.f : 1 - t});
          return p + n * (lerpM(-.0006f, h, smooth(0, .15f, rim)));
        },
        [=](float, float, vec3) { return col; });
  };
  // the sole
  const float g = dr ? .0010f : boot ? .0050f : .0035f, h0 = -ANKLE, h1 = dr ? -.068f : boot ? -.050f : -.053f;
  sheet(
      o, nu, dr ? 4 : 6,
      [=](float u, float v) {
        static const float IN[] = {.0f, .90f, .985f, 1.0f, .985f, .97f, .80f}, UP[] = {0, 0, .10f, .42f, .60f, .96f, 1};
        const float t = clampf(v, 0, 1) * (dr ? 4 : 6), kf = dr ? (t < 2 ? t : t < 3 ? 2 + (t - 2) * 3 : t + 2) : t;
        const int k = std::min(5, (int)kf);
        const float in = lerpM(IN[k], IN[k + 1], kf - k), up = lerpM(UP[k], UP[k + 1], kf - k), a = u * TAU, c = cosf(a), s = sinf(a), x = .060f + c * (.140f + g), w = half(x, g);
        float y = lerpM(h0, h1, up) + spring(x);
        if (dr && up < .3f) y += .010f * smooth(-.030f, -.022f, x) * smooth(.075f, .04f, x);  // it stands on heel and ball
        return vec3{lerpM(.06f, x, in) * stretch, y, sgn(s) * w * in};
      },
      [=](float, float v, vec3) { return slot(C_SOLE, v < .2f ? .45f : !dr && v > .58f && v < .75f ? .74f : 1); });
  if (!q) return o;
  const int f = q == 2 ? 2 : 1;
  if (dr) {
    piece(-.04f, .54f, .70f, 1, 0, .0009f, 8 * f, 3 * f, slot(C_SHOE, 1.05f));
    piece(.16f, .34f, .36f, .52f, 0, .0010f, 4 * f, 2 * f, slot(C_SHOE, .95f));
  } else {
    piece(-.05f, .55f, boot ? .78f : .74f, 1, 0, .0013f, 8 * f, 4 * f, slot(C_SHOE, boot ? .82f : .90f));                                     // toe
    for (int m = 0; m < 2; m++) piece(m ? .37f : -.05f, m ? .55f : .13f, 0, .26f, 0, .0014f, 3 * f, 3 * f, slot(C_SHOE, .82f));            // heel
    for (int m = 0; m < 2; m++) piece(m ? .285f : .165f, m ? .335f : .215f, .36f, .66f, 0, .0016f, 2 * f, 4 * f, slot(C_SHOE, .84f));  // eyelets
    if (!boot)
      for (int m = 0; m < 2; m++)
        for (int i = 0; i < 2; i++) piece(m ? .36f : -.01f, m ? .51f : .14f, .40f + .105f * i, .455f + .105f * i, m ? .10f : -.10f, .0013f, 3 * f, 1 * f + 1, slot(C_TRIM));
  }
  MB b(&o);
  const int laces = dr ? 3 : 5;
  b.st = S(slot(dr ? C_SHOE : C_LACE, dr ? .7f : 1));
  for (int i = 0; i < laces; i++) {
    const float v = (dr ? .39f : .39f) + (dr ? .045f : .054f) * i;
    vec3 last{};
    for (int k = 0; k <= 4; k++) {
      const float u = lerpM(.195f, .305f, k / 4.f);
      const vec3 p = P(u, v + (i & 1 ? .010f : -.010f) * (k / 2.f - 1)) + vec3{.0008f, dr ? .0014f : .0026f, 0};
      if (k) b.cyl(last, p, dr ? .0011f : .0021f, dr ? .0011f : .0021f, q == 2 ? 6 : 4);
      last = p;
    }
  }
  if (type == 0) {
    b.st = S(slot(C_SHOE, 1.1f));
    b.X = mTrans({.026f, .026f, 0}) * mQuat(qaxis({0, 0, 1}, -.62f));
    b.roundBox({0, 0, 0}, {.020f, .0042f, .023f}, .004f);
    b.X = mat4();
    b.st = S(slot(C_LACE));
    for (int m = -1; m <= 1; m += 2) b.ball(P(.25f, .39f) + vec3{.004f, .0055f, .009f * m}, {.004f, .0028f, .010f}, 7, 5);
  }
  return o;
}

