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
};  // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun   shoeT 0 skate shoe 1 leather 2 boot   beard 1 goatee 2 full 3 stubble   hold 1 phone 2 coffee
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

// ---- heads ----
// One sculpture, many people. A head is a distance field put together from the bones and the soft parts that lie on them. A grid whose lines follow the lids,
// the lips and the jaw is shrunk onto it once, then once more for every direction in which faces differ. A person is the plain head plus a share of each of
// those differences, so everybody in the street has a face of his own for the price of a few thousand additions. Units are metres; x forward, y up, z right.
enum FaceDim {
  FD_FEM, FD_WIDE, FD_JAW, FD_CHIN, FD_CHINX, FD_ZYGO, FD_FAT, FD_BROW, FD_NLEN, FD_NWID, FD_NOUT, FD_HUMP, FD_NTIP, FD_LIPS, FD_MWID, FD_LID, FD_EYE, FD_TILT, FD_GAP, FD_AGE, FD_FORE, FD_MUZ, FD_N
};  // woman; width; angle of the jaw; length and reach of the chin; cheekbones; flesh; brow ridge; nose: length, width, reach, hump, tip up; lips; mouth width;
    // heavy or single lids; eye opening; outer corner up; distance of the eyes; age; height of the forehead; reach of the mouth
struct Sculpt {
  float k[FD_N] = {};
  static float ell(vec3 p, vec3 c, vec3 r) {
    p -= c;
    vec3 a{p.x / r.x, p.y / r.y, p.z / r.z}, b{a.x / r.x, a.y / r.y, a.z / r.z};
    float k0 = sqrtf(dot(a, a)), k1 = sqrtf(dot(b, b));
    return k1 < 1e-6f ? -std::min(r.x, std::min(r.y, r.z)) : k0 * (k0 - 1) / k1;
  }
  static float cone(vec3 p, vec3 a, vec3 b, float ra, float rb) {
    vec3 d = b - a;
    float t = clampf(dot(p - a, d) / dot(d, d), 0, 1);
    return len(p - a - d * t) - lerpM(ra, rb, t);
  }
  static float join(float a, float b, float k) {
    float h = std::max(k - fabsf(a - b), 0.f) / k;
    return std::min(a, b) - h * h * k * .25f;
  }
  static float cut(float a, float b, float k) { return -join(-a, b, k); }  // a without b
  // Eyes: ball, and the edges of the lids as heights over the opening; t runs from the inner corner to the outer.
  static constexpr float BALL = .0128f;
  vec3 eye() const { return {.0628f + .001f * k[FD_FEM], .0150f, .0315f + .0022f * k[FD_GAP]}; }
  vec3 lid(float t, bool upper, float open = 1) const {
    const vec3 e = eye();
    const float half = .0149f + .0005f * k[FD_EYE] + .0018f * k[FD_FEM], z = lerpM(-half, half, t), tilt = .0011f + .0016f * k[FD_TILT] + .0006f * k[FD_FEM] - .0008f * k[FD_AGE],
                up = (.0048f + .0006f * k[FD_EYE] + .0005f * k[FD_FEM] - .0014f * k[FD_LID] - .0007f * k[FD_AGE]) * open, lo = .0040f + .0004f * k[FD_EYE] - .0004f * k[FD_LID];
    float a = powf(std::max(0.f, sinf(PI * powf(t, .86f))), .74f), b = powf(std::max(0.f, sinf(PI * powf(t, 1.16f))), .80f);
    float y = -.0008f + tilt * (t * 2 - 1) + (upper ? up * a : -lo * b);
    const float R = BALL + .0012f, q = R * R - z * z * .86f - y * y;
    return {e.x + sqrtf(std::max(q, 1e-6f)) - .0022f * powf(fabsf(t * 2 - 1), 6) * (t > .5f ? 1.f : -.6f), e.y + y, e.z + z};
  }
  float mouthY(float z) const { float t = z / corner(); return -.0591f - .0004f * k[FD_AGE] + .0007f * t * t; }
  // Height of the red of the lips above and below that line, from the middle (0) to the corner (1).
  static float lipUp(float t) { return .0076f * (1 - powf(t, 2.1f)) + .0011f * expf(-(t - .25f) * (t - .25f) * 50) - .0007f * expf(-t * t * 110); }
  static float lipLow(float t) { return .0094f * (1 - powf(t, 2.9f)); }
  float corner() const { return .0264f + .0030f * k[FD_MWID] - .0028f * k[FD_FEM]; }
  float operator()(vec3 p, bool fine = true) const {
    const float side = p.z;
    (void)side;
    p.z = fabsf(p.z);
    const float fem = k[FD_FEM], wide = k[FD_WIDE] * .0030f, jaw = k[FD_JAW] * .0050f - fem * .0088f, cl = -.0045f * k[FD_CHIN] + .0080f * fem, cx = .0040f * k[FD_CHINX] - .0010f * fem,
                fat = k[FD_FAT], age = k[FD_AGE], muz = .0040f * k[FD_MUZ], brow = k[FD_BROW] - fem * 1.1f, fore = k[FD_FORE];
    // skull
    float d = ell(p, {-.0130f, .0400f, 0}, {.0950f, .0920f, .0755f + wide * .5f});
    d = join(d, ell(p, {-.0440f, .0200f, 0}, {.0640f, .0640f, .0660f}), .030f);
    d = join(d, ell(p, {.0290f + .001f * fem - .003f * fore, .0600f + .003f * fore, 0}, {.0590f, .0500f, .0590f}), .034f);
    d = cut(d, ell(p, {.0480f, .0440f, .0890f + wide + .0030f * fem}, {.0340f, .0360f, .0160f}), .030f);
    // midface and cheekbones
    d = join(d, ell(p, {.0170f, -.0150f, 0}, {.0600f, .0740f, .0635f + wide - .0040f * fem}), .022f);
    const float zy = .0018f * k[FD_ZYGO] + .0006f * fem;
    d = join(d, ell(p, {.0420f + zy, -.0130f + .0020f * fem, .0370f + wide * .6f}, {.0268f, .0210f, .0225f}), .030f);
    d = join(d, cone(p, {.0420f, -.0100f, .0432f + wide * .8f + zy * .7f}, {.0040f, -.0010f, .0565f + wide + zy * .6f}, .0132f, .0092f), .028f);
    const vec3 chin{.0705f + cx, -.0935f + cl, .0095f - .0035f * fem + .0016f * k[FD_JAW]}, gon{.0050f, -.0620f + .004f * fem + .3f * cl, .0462f + jaw + wide};
    const vec3 midj = (chin + gon) * .5f + vec3{.004f, -.0015f, .0065f};
    float j = join(cone(p, chin, midj, .0128f - .0012f * fem, .0135f - .0014f * fem), cone(p, midj, gon, .0135f - .0014f * fem, .0118f - .0014f * fem), .012f);
    j = join(j, cone(p, gon, {-.0040f, -.0080f, .0580f + wide}, .0118f - .0014f * fem, .0100f), .014f);
    d = join(d, j, .024f);
    d = join(d, ell(p, {.0715f + cx, -.0938f + cl, 0}, {.0150f, .0142f - .001f * fem, .0175f - .0035f * fem}), .018f);
    d = join(d, ell(p, {.0300f, -.0930f + .6f * cl, 0}, {.0450f, .0200f + .004f * std::max(0.f, fat), .0380f + .5f * jaw}), .020f);
    // flesh of the cheeks, hollow or full
    d = join(d, ell(p, {.0405f, -.0450f, .0290f + wide * .7f - .0035f * fem}, {.0270f + .0020f * fat, .0350f, .0240f + .0045f * fat - .0010f * fem}), .026f);
    const float full_ = .0012f + .0030f * std::max(-.4f, fat) + .0034f * fem - .0016f * std::max(0.f, age) - .0036f * fem;
    d = join(d, ell(p, {.0270f, -.0360f, .0390f + wide * .8f - .0030f * fem}, {.0310f, .0370f - .0030f * fem, .0155f + full_ - .0014f * fem}), .026f);
    d = join(d, ell(p, {.0572f + muz, -.0520f, 0}, {.0292f, .0320f, .0300f + .001f * k[FD_MWID] - .0040f * fem}), .024f);
    if (age > 0 || fat > .5f) d = join(d, ell(p, {.0400f, -.0800f, .0370f + jaw * .6f}, vec3{.0150f, .0110f, .0095f} * (1 + .22f * age)), .018f);
    // brows and sockets
    d = join(d, cone(p, {.0790f + .0014f * brow, .0310f, .0090f}, {.0660f + .0010f * brow, .0365f + .0010f * fem, .0450f}, .0080f + .0008f * brow, .0070f), .018f);
    d = join(d, ell(p, {.0745f + .0014f * brow, .0290f, 0}, {.0115f, .0130f, .0120f}), .014f);
    const vec3 e = eye();
    d = cut(d, ell(p, {.0880f, .0170f, e.z + .0004f}, {.0165f, .0105f + .0012f * fem, .0180f}), .012f);
    d = cut(d, ell(p, {.0880f, .0090f, .0165f}, {.0090f, .0100f, .0055f}), .010f);
    // nose
    const float nl = -.0035f * k[FD_NLEN] + .0036f * fem, nw = .0017f * k[FD_NWID] - .0018f * fem, no = .0034f * k[FD_NOUT] - .0016f * fem, up = .0026f * k[FD_NTIP] + .0012f * fem, hump = .0024f * k[FD_HUMP] - .0008f * fem;
    const vec3 nas{.0765f + no * .45f + hump * .3f, .0170f, 0}, mid{.0880f + no * .7f + hump, -.0010f + nl * .4f, 0}, tip{.0990f + no, -.0225f + nl + up, 0};
    d = join(d, cone(p, nas, mid, .0054f + nw * .25f - .0010f * fem, .0062f + nw * .4f - .0015f * fem), .012f);
    d = join(d, cone(p, mid, tip, .0066f + nw * .4f - .0015f * fem, .0088f + nw * .55f - .0016f * fem), .009f);
    d = join(d, ell(p, {.0785f, -.0150f + nl * .7f, 0}, {.0155f, .0205f, .0142f + nw - .0024f * fem}), .013f);
    if (fine) d = join(d, ell(p, tip + vec3{.0002f, -.0006f, .0032f + nw * .3f}, vec3{.0074f, .0068f, .0062f} * (1 + nw * 14)), .0045f);
    const vec3 ala{.0872f + no * .55f, -.0262f + nl + up * .3f, .0116f + nw * 1.15f};
    d = join(d, ell(p, ala, {.0094f, .0074f, .0062f + nw * .3f}), .0046f);
    if (fine) d = cut(d, cone(p, ala + vec3{.0020f, .0082f, .0016f}, ala + vec3{-.0040f, .0000f, .0074f}, .0009f, .0009f), .0050f);  // round the wing of the nose
    d = join(d, cone(p, {tip.x - .0010f, tip.y - .0052f, 0}, {.0862f + muz * .6f, -.0365f + nl, 0}, .0042f, .0044f), .0080f);
    // lips over the teeth
    const float full = k[FD_LIPS] + .35f + .75f * fem, c = corner(), lx = .0868f + muz, my = mouthY(p.z);
    (void)my;
    const vec3 cor{.0730f + muz * .7f, -.0587f - .0006f * age, c - .0012f};
    float lu = cone(p, {lx - .0002f, -.0540f + .0007f * full, .0042f}, {lx - .0050f, -.0551f + .0005f * full, .0145f}, .0051f + .0008f * full, .0045f + .0007f * full);
    lu = join(lu, cone(p, {lx - .0050f, -.0551f + .0005f * full, .0145f}, cor, .0045f + .0007f * full, .0026f), .006f);
    lu = join(lu, ell(p, {lx + .0004f, -.0558f, 0}, {.0050f, .0042f + .0007f * full, .0044f}), .005f);
    float ll = cone(p, {lx - .0014f, -.0634f - .0007f * full, .0040f}, {lx - .0062f, -.0622f - .0005f * full, .0140f}, .0058f + .0011f * full, .0050f + .0009f * full);
    ll = join(ll, cone(p, {lx - .0062f, -.0622f - .0005f * full, .0140f}, cor, .0050f + .0009f * full, .0026f), .006f);
    d = join(d, lu, .0050f + .0045f * smooth(-.0545f, -.0500f, p.y));
    d = join(d, ll, .0050f + .0030f * smooth(-.0650f, -.0700f, p.y));
    if (fine) {
      d = cut(d, cone(p, {lx + .0056f, -.0400f, 0}, {lx + .0056f, -.0490f, 0}, .0024f, .0032f), .0065f);                                        // philtrum
      d = cut(d, cone(p, {lx + .0052f, -.0772f, 0}, {lx + .0014f, -.0762f, .0110f}, .0018f, .0012f), .0130f);                                       // under the lower lip
      d = cut(d, cone(p, cor + vec3{.0042f, .0002f, .0020f}, cor + vec3{.0036f, -.0026f - .003f * std::max(0.f, age), .0034f}, .0001f, .0001f), .0044f);        // the corners
      const float fold = .0004f + .0024f * std::max(0.f, age) + .0004f * std::max(0.f, fat) - .0004f * fem;
      d = cut(d, cone(p, {.0890f + no * .3f, -.0275f, .0185f + nw}, {.0790f + muz, -.0560f, .0345f}, fold * .6f, fold), .0100f);                       // from the nose to the mouth
      d = cut(d, ell(p, {ala.x + .0058f, ala.y - .0062f, .0058f + nw * .75f}, {.0052f, .0040f, .0027f + nw * .35f}), .0022f);                           // nostrils
    }
    // lids: a shell over the ball, and the fold above it
    float ls = len(p - e) - (BALL + .0024f);
    ls = std::max(ls, p.z - e.z - .0170f);
    d = join(d, ls, .0050f);
    if (fine) {
      const float hv = k[FD_LID], sag = .0009f * std::max(0.f, age), fy = .0243f + .0014f * fem - .0024f * hv - sag, fr = .0030f + .0007f * hv + .0005f * age;
      const vec3 f0{e.x + .0098f, fy - .0040f - .0010f * hv, e.z - .0140f}, f1{e.x + .0126f, fy + .0002f, e.z - .0020f}, f2{e.x + .0078f, fy - .0022f - sag, e.z + .0140f};
      d = join(d, join(cone(p, f0, f1, fr * .8f, fr), cone(p, f1, f2, fr, fr), .004f), .0042f);
      const float bag = .0016f + .0014f * std::max(0.f, age);
      const vec3 b0{e.x + .0090f, .0035f, e.z - .0110f}, b1{e.x + .0098f, .0012f - .001f * age, e.z + .0020f}, b2{e.x + .0050f, .0042f, e.z + .0130f};
      d = join(d, join(cone(p, b0, b1, bag, bag), cone(p, b1, b2, bag, bag), .004f), .0060f);
    }
    // neck
    const float nr = .0560f - .0080f * fem + .0025f * std::max(0.f, fat);
    float n = ell({p.x, 0, p.z}, {-.0260f - .10f * (-.12f - p.y), 0, 0}, {nr * 1.02f, 1, nr});
    n = std::max(n, p.y + .030f);
    d = join(d, n, .020f);
    d = join(d, cone(p, {-.0150f, -.0350f, .0530f}, {.0120f, -.1900f, .0160f}, .0105f - .003f * fem, .0105f - .003f * fem), .018f);
    d = join(d, cone(p, {-.0560f, -.0900f, .0140f}, {-.0600f, -.2400f, .0480f}, .0180f, .0260f - .006f * fem), .030f);
    if (fine) d = join(d, ell(p, {.0160f - .0055f * fem, -.1400f, 0}, vec3{.0125f, .0160f, .0100f}), .018f);
    return d;
  }
  vec3 grad(vec3 p, float e = .0004f) const {
    const Sculpt &f = *this;
    const float a = f(p + vec3{e, -e, -e}), b = f(p + vec3{-e, -e, e}), c = f(p + vec3{-e, e, -e}), g = f(p + vec3{e, e, e});
    return norm(vec3{a - b - c + g, -a - b + c + g, -a + b - c + g});
  }
};
// Lines of the grid. Rows run round the head from the neck to the crown, columns from the middle of the face to the middle of the back of the head. The lids and
// the lips are open: between rows R_LLI and R_ULI (columns C_IN .. C_OUT) and between R_MLI and R_MUI (columns up to C_PUP) there is a gap.
enum {
  R_NECK = 0, R_JAW = 15, R_CHIN = 20, R_DENT = 24, R_LIPB = 26, R_ML = 30, R_MLI = 31, R_MUI = 32, R_MU = 33, R_LIPT = 37, R_NOSE = 40, R_TIP = 45, R_BAG = 50, R_LL = 54, R_LLI = 55, R_ULI = 56,
  R_UL = 57, R_FOLD = 60, R_BROW = 64, R_FORE = 69, R_HAIR = 73, R_CROWN = 85, HR = 86,
  C_MID = 0, C_IN = 8, C_PUP = 14, C_OUT = 20, C_CHEEK = 28, C_EAR = 34, C_BACK = 42, HC = 43
};
struct HeadGrid {
  vec3 p[HR][HC];
};
static bool lidGap(int r, int c) { return r == R_LLI && c >= C_IN && c < C_OUT; }
static bool lipGap(int r, int c) { return r == R_MLI && c < C_PUP; }
static void shapeHead(const Sculpt &f, HeadGrid &g, int warm = 0) {  // warm: g holds a head already, only follow the change with that many steps
  static const int KR[] = {R_NECK, R_JAW, R_CHIN, R_DENT, R_LIPB, R_ML, R_MU, R_LIPT, R_NOSE, R_TIP, R_BAG, R_LL, R_UL, R_FOLD, R_BROW, R_FORE, R_HAIR, R_CROWN}, KC[] = {C_MID, C_IN, C_PUP, C_OUT, C_CHEEK, C_EAR, C_BACK};
  const int NK = 18, NC = 7;
  // heights of the lines at the key columns, in millimetres
  static const float Y[18][7] = {{-222, -222, -222, -222, -222, -222, -222}, {-132, -131, -126, -112, -96, -92, -110}, {-108, -106, -98, -88, -72, -60, -78}, {-76, -77, -80, -76, -62, -50, -64},
                                 {-68, -69, -72, -70, -56, -44, -56}, {-60, -60, -60, -62, -51, -40, -50}, {-57, -57, -57, -58, -47, -36, -45}, {-49, -50, -54, -53, -42, -31, -38},
                                 {-37, -37, -44, -44, -36, -24, -30}, {-21, -20, -28, -29, -25, -14, -18}, {-4, -3, -5, -6, -9, -3, -4}, {8, 11, 9, 13, 6, 6, 8},
                                 {15, 14, 21, 17, 14, 12, 14}, {20, 20, 25, 21, 20, 18, 22}, {31, 32, 36, 35, 32, 32, 36}, {58, 59, 61, 58, 54, 58, 62}, {84, 84, 85, 80, 76, 82, 88}, {131, 131, 131, 131, 131, 131, 131}};
  static const float Zu[] = {0, 16.5f, 31, 46, 61, 0, 0}, Zm[] = {0, 13, 25.5f, 42, 57, 0, 0}, Zc[] = {0, 12, 25, 39, 53, 0, 0};  // where the columns stand at the eyes, the mouth and the chin
  auto hermite = [](const float *t, const int *k, int n, float x) {
    int i = 1;
    while (i < n - 1 && x > k[i]) i++;
    float h = (float)(k[i] - k[i - 1]), u = (x - k[i - 1]) / h;
    auto sl = [&](int q) {
      if (q <= 0) return (t[1] - t[0]) / (k[1] - k[0]);
      if (q >= n - 1) return (t[n - 1] - t[n - 2]) / (k[n - 1] - k[n - 2]);
      float a = (t[q] - t[q - 1]) / (k[q] - k[q - 1]), b = (t[q + 1] - t[q]) / (k[q + 1] - k[q]);
      return a * b <= 0 ? 0 : 2 * a * b / (a + b);
    };
    float u2 = u * u, u3 = u2 * u;
    return t[i - 1] * (2 * u3 - 3 * u2 + 1) + sl(i - 1) * h * (u3 - 2 * u2 + u) + t[i] * (3 * u2 - 2 * u3) + sl(i) * h * (u3 - u2);
  };
  float keyY[18][HC];
  for (int r = 0; r < NK; r++)
    for (int c = 0; c < HC; c++) keyY[r][c] = hermite(Y[r], KC, NC, (float)c);
  const vec3 eye = f.eye();
  // The lids and the lips are placed outright.
  auto pinned = [&](int r, int c, vec3 &p) {
    if (r >= R_LL && r <= R_UL && c >= C_IN && c <= C_OUT) {
      const bool upper = r >= R_ULI, in = r == R_LLI || r == R_ULI;
      p = f.lid((float)(c - C_IN) / (C_OUT - C_IN), upper);
      if (in) p = eye + (p - eye) * ((Sculpt::BALL + .0001f) / std::max(len(p - eye), Sculpt::BALL)) + vec3{-.0002f, upper ? .0005f : -.0004f, 0};
      else p = eye + (p - eye) * ((len(p - eye) + .0011f) / len(p - eye)) + vec3{0, upper ? .0004f : -.0003f, 0};
      return true;
    }
    return false;
  };
  if (warm)
    for (int r = R_LL; r <= R_UL; r++)
      for (int c = C_IN; c <= C_OUT; c++) pinned(r, c, g.p[r][c]);
  for (int r = 0; r < HR && !warm; r++)
    for (int c = 0; c < HC; c++) {
      float col[18];
      for (int q = 0; q < NK; q++) col[q] = keyY[q][c];
      float y = hermite(col, KR, NK, (float)r) * .001f, th;
      if (c <= C_CHEEK) {
        float z = lerpM(hermite(Zm, KC, 5, (float)c), hermite(Zu, KC, 5, (float)c), smooth(-.05f, .005f, y));
        z = lerpM(hermite(Zc, KC, 5, (float)c), z, smooth(-.10f, -.055f, y));
        th = atan2f(z * .001f, c < C_OUT ? .074f : lerpM(.074f, .030f, smooth(0, 1, (float)(c - C_OUT) / (C_CHEEK - C_OUT))));
      } else
        th = lerpM(atan2f(.061f, .030f), PI, (float)(c - C_CHEEK) / (C_BACK - C_CHEEK));
      vec3 d{cosf(th), 0, sinf(th)}, o{-.005f, y, 0};
      if (r > R_HAIR) {  // the crown closes like the ribs of an umbrella
        float t = (float)(r - R_HAIR) / (R_CROWN - R_HAIR), el = lerpM(atan2f(y - .03f, .09f), PI / 2, t);
        el = lerpM(.60f, PI / 2, t);
        o = {-.012f, .030f, 0};
        d = vec3{cosf(th) * cosf(el), sinf(el), sinf(th) * cosf(el)};
      } else if (r < R_CHIN) {
        o.x = lerpM(-.005f, -.028f, smooth(-.09f, -.13f, y));
      }
      float t = .16f;
      for (int k = 0; k < 40; k++) {
        float s = f(o + d * t, false);
        t -= s * .9f;
        if (fabsf(s) < 2e-4f || t < .001f) break;
      }
      vec3 p = o + d * std::max(t, .001f);
      pinned(r, c, p);
      g.p[r][c] = p;
    }
  // Even out the grid along the surface and settle it onto the finished form.
  auto at = [&](int r, int c) {
    vec3 q = g.p[r][c < 0 ? -c : c > C_BACK ? 2 * C_BACK - c : c];
    if (c < 0 || c > C_BACK) q.z = -q.z;
    return q;
  };
  auto at2 = [](const HeadGrid &h, int r, int c) {
    vec3 q = h.p[r][c < 0 ? -c : c > C_BACK ? 2 * C_BACK - c : c];
    if (c < 0 || c > C_BACK) q.z = -q.z;
    return q;
  };
  static thread_local HeadGrid old;
  const int N = warm ? warm : 16;
  for (int it = 0; it < N; it++) {
    old = g;
    for (int r = 0; r < HR; r++)
      for (int c = 0; c < HC; c++) {
        if (r >= R_LL && r <= R_UL && c >= C_IN && c <= C_OUT) continue;
        vec3 p = old.p[r][c];
        if (r > 0 && r < R_CROWN) {
          vec3 s{0, 0, 0};
          float w = 0;
          for (int q = 0; q < 4; q++) {
            int R2 = r + (q == 0) - (q == 1), C2 = c + (q == 2) - (q == 3);
            vec3 v = at(R2, C2) - p;
            float k = q < 2 ? 1.f : .8f;
            s += v * k;
            w += k;
          }
          vec3 n = f.grad(p);
          const bool lips = r >= R_LIPB && r <= R_LIPT && c <= C_PUP;
          s = s * (1 / w);
          s -= n * dot(s, n);
          p += s * (lips ? .06f : warm ? .2f : it < N - 4 ? .45f : .2f);
        }
        if (c == 0 || c == C_BACK) p.z = 0;
        const vec3 n = f.grad(p);
        p -= n * f(p);
        p -= n * f(p);
        if (c == 0 || c == C_BACK) p.z = 0;
        g.p[r][c] = p;
      }
    // the line between the lips stays where the lips meet
    const float cor = f.corner();
    for (int r = R_ML; r <= R_MU; r++)
      for (int c = 0; c <= C_PUP; c++) {
        vec3 &p = g.p[r][c];
        const float t = (float)c / C_PUP;
        p.z = cor * (t * (1.12f - .12f * t));
        p.y = f.mouthY(p.z) + (r - (R_ML + 1.5f)) * .0003f;
        p.x = .089f;
        for (int k = 0; k < 24; k++) p.x -= f(p) * .5f;
        if (r == R_MLI || r == R_MUI) p.x -= .0026f * smooth(1.f, .86f, t), p.y = f.mouthY(p.z) + (r == R_MUI ? -.0006f : .0006f) * smooth(1.f, .8f, t);
      }
    // and two rows on either side of the edge of each lip follow it, so that the red ends in a clean curve
    for (int r = R_LIPB; r <= R_LIPT; r++)
      for (int c = 0; c <= C_PUP && (r < R_ML || r > R_MU); c++) {
        vec3 &p = g.p[r][c];
        const float t = (float)c / C_PUP, h = std::max(.0012f, r < R_ML ? Sculpt::lipLow(t) : Sculpt::lipUp(t)) * (1 + .07f * f.k[FD_LIPS]);
        const int q = r < R_ML ? R_ML - r : r - R_MU;  // 1 next to the line between the lips .. 4 outside the edge
        const float y = q == 4 ? h + .0008f : q == 3 ? h - .0007f * smooth(.0010f, .0035f, h) : (h - .0007f) * (q == 2 ? .70f : .34f);
        p.z = cor * (t * (1.12f - .12f * t));
        p.y = f.mouthY(p.z) + (r < R_ML ? -y : y);
        p.x = .100f;
        for (int k = 0; k < 24; k++) p.x -= f(p) * .5f;
      }
  }
  // Last, the kinks where the parts of the sculpture meet are ironed out of cheeks, neck and the corners of the mouth, in and out in turn so that nothing shrinks.
  static thread_local float iron[HR][HC];
  const vec3 mc{.073f, -.0585f, f.corner()};
  auto lip = [](int r, int c) { return r >= R_LIPB && r <= R_LIPT && c < C_PUP; };
  for (int r = 1; r < R_CROWN - 1; r++)
    for (int c = 0; c < HC; c++) {
      const vec3 p = g.p[r][c], q = p - mc;
      const float cheek = std::max(smooth(.017f, .030f, p.z), .8f * smooth(-.0535f, -.0500f, p.y) * smooth(-.0375f, -.0405f, p.y)) * smooth(.001f, -.012f, p.y) * smooth(.0f, .006f, len(p - mc) - .012f), neck = smooth(-.096f, -.108f, p.y), nook = c >= C_PUP ? expf(-dot(q, q) / (.0105f * .0105f)) : 0;
      iron[r][c] = r >= R_LL && r <= R_UL && c >= C_IN && c <= C_OUT ? 0 : lip(r, c) ? 0 : std::max(std::max(cheek, neck), nook);
    }
  for (int it = 0; it < 12; it++) {
    old = g;
    const float by = it & 1 ? -.52f : .50f;
    for (int r = 1; r < R_CROWN - 1; r++)
      for (int c = 0; c < HC; c++)
        if (iron[r][c] > .01f) {
          const vec3 p = old.p[r][c];
          g.p[r][c] = p + ((at2(old, r + 1, c) + at2(old, r - 1, c) + at2(old, r, c + 1) + at2(old, r, c - 1)) * .25f - p) * (by * iron[r][c]);
          if (c == 0 || c == C_BACK) g.p[r][c].z = 0;
        }
  }
}
// What all heads share: the plain head, how each dimension moves it, where daylight does not reach, and how much every point follows the jaw, a smile and the brows.
struct FaceBasis {
  HeadGrid base, d[FD_N], smile, brow;
  float ao[HR][HC], jaw[HR][HC], ring[25][9];
  float skull(float th, float y) const {  // how far the plain head reaches from its axis, for hats
    const float a = fabsf(atan2f(sinf(th), cosf(th))) / PI * 24, b = clampf((y - .020f) / .005f, 0, 7.99f);
    const int i = std::min((int)a, 23), j = (int)b;
    return lerpM(lerpM(ring[i][j], ring[i + 1][j], a - i), lerpM(ring[i][j + 1], ring[i + 1][j + 1], a - i), b - j);
  }
  void build() {
    const Sculpt plain;
    HeadGrid first;
    shapeHead(plain, first);
    base = first;
    shapeHead(plain, base, 4);
    std::atomic<int> next{0};
    auto work = [&] {
      for (int k; (k = next++) < FD_N;) {
        Sculpt s;
        s.k[k] = 1;
        HeadGrid &g = d[k];
        g = first;
        shapeHead(s, g, 4);
        for (int r = 0; r < HR; r++)
          for (int c = 0; c < HC; c++) g.p[r][c] = g.p[r][c] - base.p[r][c];
      }
    };
    std::vector<std::thread> crew;
    for (int i = 0, n = std::min(8, std::max(1, (int)std::thread::hardware_concurrency() - 1)); i < n; i++) crew.emplace_back(work);
    work();
    for (auto &t : crew) t.join();
    for (int i = 0; i < 25; i++)
      for (int j = 0; j < 9; j++) {
        const float a = PI * i / 24;
        float t = .16f;
        for (int k = 0; k < 12; k++) t -= plain(vec3{-.013f + t * cosf(a), .020f + .005f * j, t * sinf(a)}, false) * .95f;
        ring[i][j] = t;
      }
    auto blob = [](vec3 p, vec3 c, float w) { return expf(-dot(p - c, p - c) / (w * w)); };
    for (int r = 0; r < HR; r++)
      for (int c = 0; c < HC; c++) {
        const vec3 p = base.p[r][c], n = plain.grad(p);
        float a = 0;
        for (float h : {.0025f, .006f, .012f}) a += sat(plain(p + n * h) / h) * (h < .003f ? .40f : .30f);
        ao[r][c] = sat(a);
        const vec3 hinge{-.004f, -.012f, 0}, cor{.073f, -.0585f, 0};
        vec3 l = norm(cor - hinge), q = p - hinge;
        float below = l.y * q.x - l.x * q.y, w = smooth(-.004f, .020f, below) * smooth(-.150f, -.112f, p.y) * smooth(-.02f, .02f, p.x);
        if (c <= C_PUP && r >= R_LIPB && r <= R_LIPT) {
          const float t = (float)c / C_PUP, e = .10f * powf(t, 2.4f);  // the corners hardly move
          w = r <= R_MLI ? 1 - 9 * e : e * (r <= R_MU ? 1.f : 1 - (float)(r - R_MU) / (R_LIPT - R_MU));
        } else if (r > R_LIPT)
          w *= .45f * smooth((float)R_TIP, (float)R_LIPT, (float)r);
        jaw[r][c] = w;
        smile.p[r][c] = vec3{-.0032f, .0050f, .0044f} * blob(p, {.073f, -.0585f, .026f}, .018f) + vec3{.0016f, .0030f, .0012f} * blob(p, {.066f, -.026f, .038f}, .024f) +
                        vec3{0, .0006f, 0} * blob(p, {.078f, .005f, .032f}, .011f);
        if (r >= R_LIPB && r <= R_LIPT && c <= C_PUP) {
          const float t = p.z / plain.corner();
          smile.p[r][c].y -= .8f * (plain.mouthY(p.z) + .0585f) * (1 - fabsf(r - (R_ML + 1.5f)) / 6.5f) * smooth(1.f, .7f, t);
        }
        brow.p[r][c] = vec3{0, .0050f, 0} * (blob(p, {.080f, .036f, .030f}, .017f) + .5f * blob(p, {.086f, .055f, .018f}, .022f));
        if (r >= R_LL && r <= R_UL && c >= C_IN && c <= C_OUT) brow.p[r][c] = {0, 0, 0};
      }
  }
};
static Mesh gHands[3];  // open, closed and holding the receiver
static void netHand(Mesh &o, int grip, float h);
static FaceBasis gFaceStore;
static std::future<void> gFaceJob;
static void startFaces() {
  if (!gFaceJob.valid()) gFaceJob = std::async(std::launch::async, [] {
      std::thread hand([] {
        netHand(gHands[0], 0, .0031f);
        netHand(gHands[2], 2, .0031f);
      }), fist([] { netHand(gHands[1], 1, .0031f); });
      gFaceStore.build();
      hand.join();
      fist.join();
    });
}  // some tenths of a second of work, done beside the rest of the loading
static const FaceBasis &faces() {
  static const bool ready = [] {
    startFaces();
    gFaceJob.wait();
    return true;
  }();
  (void)ready;
  return gFaceStore;
}

// Who somebody is, worked out from his clothes' card: nothing here draws on the dice of the simulation, so a replay and an old save meet the same people.
enum Cut { CT_PART, CT_CREW, CT_CROP, CT_SLICK, CT_QUIFF, CT_CURLS, CT_SPIKES, CT_BUZZ, CT_BALDING, CT_AFRO, CT_ROWS, CT_TWISTS, CT_DREADS, CT_LONG, CT_WAVY, CT_BOB, CT_PONY, CT_BUN, CT_PIXIE, CT_MOHAWK, CT_SHAG, CT_BALD, CT_N };
enum Beard { BD_NONE, BD_STUBBLE, BD_GOATEE, BD_SHORT, BD_FULL, BD_LONG, BD_TACHE, BD_CIRCLE };
enum People { PP_EUROPE, PP_EASIA, PP_SASIA, PP_LATIN, PP_AFRICA };
static float skullAt(float th, float y) { return faces().skull(th, y); }
static uint32_t faceMix(uint32_t h, uint32_t v) {
  h = (h ^ v) * 0x9E3779B1u;
  h ^= h >> 15;
  return h;
}
static uint32_t faceHash(const Look &L) {  // everything about a look that shows above the collar
  uint32_t h = 0x51ed270bu;
  for (float f : {L.skin.x, L.skin.y, L.skin.z, L.hair.x, L.hair.y, L.hair.z, L.scale, L.bulk, L.age}) {
    uint32_t u;
    memcpy(&u, &f, 4);
    h = faceMix(h, u);
  }
  for (uint32_t v : {(uint32_t)L.hairT, (uint32_t)L.beard, (uint32_t)L.fem, (uint32_t)L.face, (uint32_t)L.topT, (uint32_t)(L.belly * 50)}) h = faceMix(h, v);
  return h;
}
// What sets one face apart from the next beyond its bones: flesh, age and habit, laid over the finished grid as smooth swellings.
struct Mould {
  float round = 0, heavy = 0, tall = 0, corner = 0, chinw = 0, hollow = 0, bulb = 0, lipU = 0, lipL = 0, mouth = 0, jowl = 0, bags = 0, tilt = 0;
  // full cheeks; double chin and thick neck; length of the lower face; angle of the jaw; width of the chin; sunken cheeks and temples; ball of the nose; upper and
  // lower lip; width of the mouth; hanging cheeks and folds; bags under the eyes; outer ends of the brows up
  vec3 operator()(vec3 p) const {
    auto b = [&](vec3 c, vec3 r) {
      const vec3 q{(p.x - c.x) / r.x, (p.y - c.y) / r.y, (p.z - c.z) / r.z};
      const float d = dot(q, q);
      return d > 9 ? 0.f : expf(-d);
    };
    vec3 e = vec3{.0024f, -.0010f, .0074f} * (round * b({.044f, -.035f, .050f}, {.032f, .031f, .028f})) + vec3{0, 0, .0020f} * (round * b({0, -.066f, .052f}, {.030f, .030f, .024f}));
    e.z -= hollow * (.0058f * b({.044f, -.048f, .050f}, {.024f, .024f, .026f}) + .0036f * b({.040f, .040f, .062f}, {.030f, .028f, .026f}));
    e += vec3{0, -.0034f, .0082f} * (corner * b({.004f, -.066f, .052f}, {.030f, .024f, .028f}));
    e += vec3{.0010f, 0, .0062f} * (chinw * b({.064f, -.094f, .017f}, {.022f, .016f, .013f}));
    if (heavy != 0) {
      e += vec3{.0040f, -.0135f, 0} * (heavy * b({.030f, -.108f, 0}, {.042f, .022f, .036f})) + vec3{.0010f, 0, .0062f} * (heavy * b({.032f, -.044f, .052f}, {.045f, .045f, .032f}));
      const float n = heavy * smooth(-.085f, -.110f, p.y) * smooth(-.155f, -.125f, p.y);
      e.z += p.z * .05f * n;
      e.x += .0070f * smooth(-.04f, 0, p.x) * n;
    }
    const float hang = heavy * .42f + jowl;
    if (hang != 0)
      e += vec3{.0010f, -.0066f, .0058f} * (hang * b({.040f, -.084f, .036f}, {.022f, .017f, .018f})) + vec3{.0020f, -.0012f, .0008f} * (hang * b({.066f, -.031f, .034f}, {.012f, .011f, .010f})) -
           vec3{.0018f, 0, .0004f} * (hang * b({.071f, -.045f, .0330f}, {.014f, .016f, .0050f})) - vec3{.0014f, 0, .0006f} * (hang * b({.066f, -.072f, .0290f}, {.014f, .011f, .0045f}));
    const vec3 tip{.0935f, -.0245f, 0};
    e += (p - tip) * (.34f * bulb * b(tip, {.016f, .013f, .017f}));
    const float my = -.0585f, li = b({.083f, my, 0}, {.013f, .0105f, .023f});
    e += vec3{.0014f, (p.y - my) * .60f, 0} * ((p.y > my ? lipU : lipL) * li);
    e.z += p.z * .17f * mouth * b({.078f, my, .016f}, {.022f, .017f, .034f});
    e += vec3{.0018f, -.0006f, 0} * (bags * b({.074f, .0000f, .029f}, {.012f, .0046f, .013f}));
    e.y += tilt * (.0030f * b({.070f, .036f, .046f}, {.02f, .014f, .013f}) - .0030f * b({.082f, .034f, .013f}, {.02f, .014f, .012f}));
    e = e * (1 - b({.066f, .0155f, .0315f}, {.020f, .0105f, .018f}));
    e.y -= tall * .0110f * smooth(-.004f, -.092f, p.y) * smooth(-.190f, -.125f, p.y);
    return e;
  }
};
struct FaceSpec {
  Sculpt s;
  Mould m;
  float rest[2] = {0, 0}, lift[2] = {0, 0}, open[2] = {1, 1}, part = 0, crook = 0;  // at rest: corners of the mouth, brows and lids, left and right; lips apart; a nose that was broken once
  vec3 skin, hair, lip, iris;
  int cut = 0, beard = 0, people = 0;
  float age = 0, blush = 0, freckle = 0, paint = 0, grey = 0, ear = 1, lopsided = 0, mood = 0, brow = 1, browSet = 0;
  bool fem = false;
};
static FaceSpec whoIs(const Look &L) {
  FaceSpec f;
  uint32_t h = L.face ? faceMix(0x2545F491u, L.face) : faceHash(L);
  auto u = [&] {
    h = faceMix(h, 0x7F4A7C15u);
    return (h >> 8) * (1.f / 16777216);
  };
  auto g = [&](float s) { return (u() + u() + u() - 1.5f) * 1.45f * s; };  // a bell, never further out than about two of s
  float *k = f.s.k;
  const float tone0 = dot(L.skin, vec3{.30f, .55f, .15f}), tone = std::min(tone0, .57f), hl = dot(L.hair, vec3{.30f, .55f, .15f}), hs = std::max(L.hair.x, std::max(L.hair.y, L.hair.z)) - std::min(L.hair.x, std::min(L.hair.y, L.hair.z));
  const bool black = hl < .15f, ashen = hl > .24f && hs < .09f && (L.age < -1 || L.age > .4f);
  const float a = u();
  f.fem = L.fem;
  f.people = tone < .27f ? PP_AFRICA : tone < .37f ? (a < .55f ? PP_AFRICA : a < .85f ? PP_SASIA : PP_LATIN) : tone < .50f ? (a < .38f ? PP_LATIN : a < .68f ? PP_SASIA : black && a < .86f ? PP_EASIA : PP_LATIN) : black ? (a < .48f ? PP_EASIA : a < .75f ? PP_LATIN : PP_EUROPE) : PP_EUROPE;
  const int pp = f.people;
  const float yr = u();
  f.age = L.age >= -1 ? L.age : ashen ? .62f + .38f * yr : yr < .30f ? -.30f : yr < .72f ? .25f * u() : yr < .92f ? .30f + .30f * u() : .65f + .3f * u();
  f.grey = ashen ? 1.f : f.age > .5f ? sat((f.age - .40f) * 1.5f) * u() : f.age > .3f ? .25f * u() : 0;
  k[FD_FEM] = L.fem ? .90f + g(.12f) : g(.10f);
  k[FD_WIDE] = g(.62f) + (pp == PP_EASIA) * .45f;
  k[FD_JAW] = g(.70f) + (L.fem ? 0 : .15f);
  k[FD_CHIN] = g(.62f);
  k[FD_CHINX] = g(.70f) - (pp == PP_EASIA) * .3f;
  k[FD_ZYGO] = g(.60f) + (pp == PP_EASIA) * .5f + (pp == PP_AFRICA) * .2f;
  k[FD_FAT] = g(.55f) + L.belly * .85f + (L.bulk - 1.02f) * 2.2f - .15f * (f.age > .7f);
  k[FD_BROW] = g(.60f) - (pp == PP_EASIA) * .55f;
  k[FD_NLEN] = g(.70f) - (pp == PP_AFRICA) * .30f + .35f * sat(f.age);
  k[FD_NWID] = g(.50f) + (pp == PP_AFRICA) * 1.25f + (pp == PP_EASIA) * .35f + (pp == PP_LATIN) * .30f - (pp == PP_EUROPE) * .30f;
  k[FD_NOUT] = g(.60f) - (pp == PP_AFRICA) * .55f - (pp == PP_EASIA) * .75f + (pp == PP_EUROPE) * .30f + (pp == PP_SASIA) * .30f;
  k[FD_HUMP] = g(.70f) + (pp == PP_SASIA) * .45f - (pp == PP_AFRICA || pp == PP_EASIA) * .5f;
  k[FD_NTIP] = g(.75f) - (pp == PP_SASIA) * .3f - .3f * sat(f.age);
  k[FD_LIPS] = g(.55f) + (pp == PP_AFRICA) * 1.15f + (pp == PP_LATIN) * .35f - (pp == PP_EUROPE) * .15f - .45f * sat(f.age);
  k[FD_MWID] = g(.60f) + (pp == PP_AFRICA) * .35f;
  k[FD_LID] = std::max(-.5f, g(.45f)) + (pp == PP_EASIA) * 1.0f + .35f * sat(f.age);
  k[FD_EYE] = g(.55f) - (pp == PP_EASIA) * .15f;
  k[FD_TILT] = g(.60f) + (pp == PP_EASIA) * .70f;
  k[FD_GAP] = g(.55f);
  k[FD_AGE] = f.age;
  k[FD_FORE] = g(.70f);
  k[FD_MUZ] = g(.45f) + (pp == PP_AFRICA) * .55f;
  if (L.fem) k[FD_FEM] = std::max(.8f, k[FD_FEM]), k[FD_LIPS] += .20f, k[FD_WIDE] *= .6f, k[FD_NOUT] *= .8f, k[FD_HUMP] *= .6f, k[FD_JAW] *= .6f, k[FD_BROW] *= .5f, k[FD_NWID] *= .85f, k[FD_AGE] *= .85f;
  k[FD_LIPS] = std::min(k[FD_LIPS], L.fem ? .70f : 1.10f);
  f.lopsided = g(1.0f);
  f.ear = (L.fem ? .90f : .97f) + g(.08f) + .12f * sat(f.age);
  if (L.hero) f.lopsided = .4f;
  {  // the kind of head, and what is worn on it out of habit
    enum { OVAL, ROUND, SQUARE, TALL, HEART, GAUNT, BROAD, PEAR, SHY, HEAVY };
    static const float W0[2][10] = {{.13f, .16f, .15f, .15f, .08f, .12f, .09f, .07f, .05f, 0}, {.25f, .23f, .07f, .11f, .21f, .04f, .09f, 0, 0, 0}};
    const bool big = L.belly > .22f || L.bulk > 1.14f;
    float x = u(), w = 0;
    int t = OVAL;
    if (big) t = x < .52f ? HEAVY : x < .80f ? ROUND : x < .90f ? PEAR : SQUARE;
    else {
      for (int i = 0; i < 10; i++) w += W0[L.fem][i];
      x *= w;
      for (t = 0; t < 9 && x > W0[L.fem][t]; t++) x -= W0[L.fem][t];
    }
    if (f.age > .62f && !big && u() < .45f) t = u() < .5f ? GAUNT : PEAR;
    Mould &m = f.m;
    auto add = [&](float round, float tall, float corner, float chinw, float hollow, float wide, float jaw, float zygo) {
      m.round = round, m.tall = tall, m.corner = corner, m.chinw = chinw, m.hollow = hollow, k[FD_WIDE] += wide, k[FD_JAW] += jaw, k[FD_ZYGO] += zygo;
    };
    switch (t) {
      case ROUND: add(.95f, -.75f, -.5f, -.1f, -.4f, .9f, -.7f, -.6f), k[FD_FAT] += .8f; break;
      case SQUARE: add(.15f, -.25f, 1.15f, 1.0f, .1f, .5f, .7f, -.1f), k[FD_CHINX] += .5f; break;
      case TALL: add(-.35f, 1.25f, -.25f, .1f, .35f, -1.3f, -.5f, -.2f), k[FD_NLEN] += .8f; break;
      case HEART: add(.15f, -.15f, -1.05f, -.8f, 0, .4f, -1.1f, .7f), k[FD_FORE] += .5f; break;
      case GAUNT: add(-.8f, .55f, .1f, .1f, 1.15f, -.4f, -.1f, .9f), k[FD_FAT] -= 1.0f; break;
      case BROAD: add(.45f, -.35f, -.3f, -.4f, .1f, 1.1f, -.6f, 1.5f); break;
      case PEAR: add(.7f, .05f, .6f, .4f, -.1f, -.5f, .8f, -.9f), m.jowl += .45f, k[FD_FORE] -= .5f; break;
      case SHY: add(.1f, .2f, -.6f, -.4f, .1f, -.4f, -.6f, 0), k[FD_CHINX] -= 1.9f, k[FD_NOUT] += .8f, k[FD_MUZ] += .4f; break;
      case HEAVY: add(.80f, .05f, .2f, .5f, -.4f, 1.0f, .3f, -.3f), m.heavy = 1.0f + .3f * u(), k[FD_FAT] += .6f; break;
      default: add(.1f, -.1f, -.1f, 0, .1f, 0, 0, 0);
    }
    m.heavy = std::max(m.heavy, .9f * sat(L.belly * 1.6f)) + .12f * u();
    m.round += g(.28f), m.tall += g(.35f), m.corner += g(.30f), m.chinw += g(.35f), m.hollow += g(.25f) + .30f * sat(f.age);
    if (L.fem) k[FD_WIDE] = std::min(k[FD_WIDE], .55f), k[FD_ZYGO] = std::min(k[FD_ZYGO], 1.1f), k[FD_FAT] = std::min(k[FD_FAT], .8f + L.belly), m.round = std::min(m.round, .7f), m.corner = std::min(m.corner, .25f) - .25f, m.hollow = std::min(m.hollow, .55f) - .10f, m.round = m.round * .72f + .12f, m.tall -= .20f, m.chinw = std::min(m.chinw, .3f) - .25f, m.heavy *= .7f;
    // noses come in kinds as well
    const float ny = u();
    const bool flat_ = pp == PP_AFRICA || pp == PP_EASIA;
    if (ny < .20f) k[FD_NTIP] += 1.4f, k[FD_NLEN] -= .9f, k[FD_HUMP] -= .8f, m.bulb += .25f;                                          // turned up
    else if (ny < (flat_ ? .26f : .40f)) k[FD_HUMP] += 1.7f, k[FD_NOUT] += .9f, k[FD_NTIP] -= .6f;                                    // a beak
    else if (ny < .56f) m.bulb += 1.1f, k[FD_NWID] += .8f, k[FD_NTIP] += .2f;                                                         // a potato
    else if (ny < .70f) k[FD_NLEN] += 1.2f, k[FD_NWID] -= .5f, k[FD_NTIP] -= .5f;                                                     // long and narrow
    else m.bulb += g(.35f);
    if (L.fem) m.bulb *= .55f;
    m.bulb += .25f * sat(f.age);
    f.crook = !L.fem && u() < .14f ? (u() < .5f ? 1.f : -1.f) : g(.25f);
    m.lipU = g(.40f) + (pp == PP_AFRICA) * .45f + L.fem * .22f - .55f * sat(f.age), m.lipL = g(.42f) + (pp == PP_AFRICA) * .35f + L.fem * .34f - .35f * sat(f.age), m.mouth = g(.55f) - L.fem * .15f;
    m.lipU = std::min(m.lipU, .50f), m.lipL = std::min(m.lipL, .70f);
    m.jowl += 1.05f * smooth(.42f, 1.f, f.age) * (L.fem ? .75f : 1.f), m.bags = .35f * u() + 1.15f * smooth(.35f, .95f, f.age), m.tilt = g(.55f) + (pp == PP_EASIA) * .3f - .35f * sat(f.age);
    // the face he makes when nobody asks him anything
    const float mx = u(), j0 = u(), j1 = u();
    float a = .12f + .25f * j0, b = a, bl = g(.25f), br = bl, op = 1 + g(.05f);
    if (mx < .26f) {
    } else if (mx < .46f) a = b = .65f + .30f * j0, bl = br = .15f, op -= .05f;                                                        // friendly
    else if (mx < .58f) a = b = 1.05f + .25f * j0, f.part = .20f + .10f * j1, bl = br = .30f, op -= .08f;                             // shows his teeth
    else if (mx < .69f) (j1 < .5f ? a : b) = .85f, (j1 < .5f ? b : a) = .02f, (j1 < .5f ? bl : br) = .65f;                            // a crooked smile
    else if (mx < .80f) a = b = -.28f - .2f * j0, bl = br = -.60f - .3f * j1, op -= .10f, m.tilt += .75f;                             // stern
    else if (mx < .88f) a = b = -.10f, bl = br = .15f, op = .74f;                                                                      // has not slept
    else if (mx < .94f) a = b = .05f, bl = br = .85f, op = 1.07f, f.part = .13f, m.tilt -= .5f;                                       // astonished
    else a = b = -.75f, bl = br = -.15f, m.tilt -= .8f;                                                                               // sour
    if (L.hero) a = .48f, b = .30f, bl = .06f, br = -.02f, op = .97f, f.part = 0, m = Mould(), m.corner = .35f, m.chinw = .25f, m.round = .05f, m.lipL = .3f, m.lipU = .15f, m.tilt = .2f, m.bulb = .1f, f.crook = .3f;  // ours
    f.rest[0] = a + g(.10f), f.rest[1] = b + g(.10f), f.lift[0] = bl + g(.14f), f.lift[1] = br + g(.14f), f.open[0] = op + g(.03f), f.open[1] = op + g(.03f);
    f.mood = .5f * (a + b);
  }
  // colour
  const vec3 grey0 = vec3{1.04f, 1, .97f} * tone, t = lerpM(grey0, L.skin * (tone / tone0), lerpM(.46f, .54f, sat((tone - .15f) * 3))) * (1.04f + g(.05f)), warm{1.03f, .985f, .93f}, rosy{1.03f, .97f, .985f};
  f.skin = t * (1 + .30f * std::max(0.f, .36f - tone) / std::max(tone, .06f)) * lerpM(warm, rosy, pp == PP_EUROPE ? u() : pp == PP_EASIA ? .15f : u() * .5f);
  f.blush = pp == PP_AFRICA ? .25f : .45f + .55f * u();
  f.freckle = pp == PP_EUROPE && (L.hair.x > .42f || u() < .15f) ? .4f + .6f * u() : 0;
  f.paint = L.fem ? (u() < .35f ? .15f : .45f + .5f * u()) : 0;
  const float e = u();
  const vec3 brown = e < .45f ? rgb(0x4a2812) : e < .8f ? rgb(0x6a3c1a) : rgb(0x32190c);
  f.iris = pp == PP_EUROPE ? (e < .30f ? rgb(0x6f93b4) : e < .46f ? rgb(0x7d9a72) : e < .58f ? rgb(0x8d97a0) : e < .74f ? rgb(0x9a7436) : brown) : pp == PP_LATIN && e > .86f ? rgb(0x9a7436) : brown;
  {  // lips are the skin without its veil; some of the women paint them
    const vec3 bare = f.skin * lerpM(vec3{1.02f, .78f, .76f}, vec3{.95f, .74f, .70f}, sat((tone - .15f) * 4)) * (L.fem ? vec3{.98f, .86f, .87f} : vec3{1, 1, 1});
    static const vec3 INK[] = {{.50f, .24f, .22f}, {.46f, .13f, .14f}, {.34f, .10f, .15f}, {.58f, .30f, .27f}, {.40f, .20f, .15f}};
    const float which = u(), thick = u();  // drawn one by one: compilers differ in the order of arguments
    f.lip = !L.fem ? lerpM(f.skin, bare, .62f) : f.paint > .5f ? lerpM(bare, INK[(int)(which * 4.99f)] * lerpM(.55f, 1.f, sat(tone * 2.2f)), .22f + .38f * f.paint * thick) : bare;
  }
  f.hair = lerpM(lerpM(vec3{hl, hl, hl} * vec3{1.1f, 1, .88f}, L.hair, .72f) * (1 + g(.10f)), vec3{.60f, .585f, .56f}, f.grey * (ashen ? .45f : .75f));
  f.browSet = g(.30f);
  f.brow = L.fem ? .78f + .27f * u() : .85f + .45f * u();
  // hair: the wardrobe names the kind, the person has it his own way
  const float v = u();
  const bool kinky = pp == PP_AFRICA, m = !L.fem;
  switch (L.hairT) {
    case 0:
      f.cut = kinky ? (v < .30f ? CT_BUZZ : v < .62f ? CT_TWISTS : v < .80f ? CT_AFRO : CT_CREW) : v < .18f ? CT_PART : v < .33f ? CT_CREW : v < .50f ? CT_CROP : v < .64f ? CT_QUIFF : v < .77f ? CT_CURLS : v < .88f ? CT_SLICK : v < .95f ? CT_SHAG : CT_MOHAWK;
      if (!kinky && f.age > .5f && (f.cut == CT_MOHAWK || f.cut == CT_SHAG || f.cut == CT_CROP)) f.cut = v < .5f ? CT_PART : CT_SLICK;
      break;
    case 1: f.cut = m ? (v < .5f ? CT_SHAG : CT_LONG) : v < .45f ? CT_LONG : CT_WAVY; break;
    case 2: f.cut = CT_AFRO; break;
    case 3: f.cut = v < .45f ? CT_BUZZ : CT_BALD; break;
    case 4: f.cut = CT_PONY; break;
    case 5: f.cut = v < .7f ? CT_BOB : CT_PIXIE; break;
    case 6: f.cut = CT_SPIKES; break;
    case 7: f.cut = v < .6f ? CT_ROWS : CT_DREADS; break;
    case 8: f.cut = CT_BALDING; break;
    default: f.cut = CT_BUN;
  }
  if (L.cut >= 0) f.cut = L.cut;
  switch (L.beard) {
    case 1: f.beard = v < .4f ? BD_CIRCLE : v < .7f ? BD_GOATEE : BD_TACHE; break;
    case 2: f.beard = v < .45f ? BD_SHORT : v < .8f ? BD_FULL : BD_LONG; break;
    case 3: f.beard = BD_STUBBLE; break;
    default: f.beard = BD_NONE;
  }
  if (L.mane >= 0) f.beard = L.mane;
  if (L.eyes) f.iris = rgb(L.eyes);
  f.iris = lerpM(vec3{1, .98f, .94f} * dot(f.iris, vec3{.3f, .55f, .15f}), f.iris, .66f) * .84f;
  if (L.age >= -1 && L.age < .4f && hl > .24f && hs < .09f) f.hair = vec3{.055f, .045f, .040f};
  return f;
}
// How far down the hair of the head comes at an angle from the nose.
static float hairline(float th, bool fem, float back) {
  static const float HL[][2] = {{0, .083f}, {.30f, .082f}, {.52f, .075f}, {.66f, .064f}, {.80f, .058f}, {.95f, .046f}, {1.10f, .014f}, {1.24f, -.010f}, {1.40f, -.012f}, {1.52f, .014f}, {1.75f, .026f}, {1.98f, .012f}, {2.20f, -.030f}, {2.55f, -.062f}, {3.15f, -.070f}};
  const float a = fabsf(th);
  return curve(HL, 15, a) + (fem ? -.003f * smooth(1.f, .5f, a) - .004f * expf(-(a - .62f) * (a - .62f) * 30) : .006f * back * expf(-(a - .55f) * (a - .55f) * 14)) + back * .008f * smooth(.6f, .1f, a);
}
static float lipArea(vec3 p) {  // 1 on the red of the lips of the plain head
  static const Sculpt plain;
  if (p.x < .05f || p.y > -.045f || p.y < -.075f) return 0;
  auto g2 = [](float a, float w) { return expf(-a * a / (w * w)); };
  const float x = fabsf(p.z) / plain.corner(), m = plain.mouthY(fabsf(p.z)), dy = fabsf(p.y - m);
  if (x > 1) return 0;
  const float hh = p.y < m ? .0098f * (1 - powf(x, 3.0f)) : .0080f * (1 - powf(x, 2.2f)) + .0010f * g2(x - .24f, .16f) - .0006f * g2(x, .08f);
  return smooth(hh + .0013f, hh - .0010f, dy) * smooth(1.f, .90f, x);
}
static float beardArea(int r, float c, const Look &L, int bd, vec3 p, bool soft = false) {  // 0..1 over the lower face, by the shape of the beard
  (void)L;
  if (r > R_TIP || p.x < -.030f) return 0;
  const float th = atan2f(p.z, p.x + .005f), top = lerpM(-.040f, .010f, smooth(.62f, 1.30f, th)) - .006f * expf(-(th - .75f) * (th - .75f) * 18), jawl = lerpM(-.128f, -.082f, smooth(.5f, 1.35f, th));
  float cheek = smooth(top + (soft ? .008f : .004f), top - (soft ? .034f : .006f), p.y) * smooth(jawl - .008f, jawl + .004f, p.y) * smooth(1.52f, 1.36f, th);
  const bool up = p.y > -.0575f;
  if (r > R_LIPB && r < R_LIPT && lipArea({p.x, p.y + (up ? -.0012f : .0012f), p.z}) > .3f) return 0;
  const float tache = !up ? 0 : soft ? smooth(-.0340f, -.0480f, p.y) * smooth(.042f, .016f, p.z) : smooth(-.0355f, -.0405f, p.y) * smooth(.036f, .029f, p.z), side = smooth(.036f, .030f, p.z), chin = smooth(.030f, .024f, p.z) * smooth(-.0680f, -.074f, p.y) * smooth(jawl - .008f, jawl + .004f, p.y);
  if (up && p.y > -.0375f && p.z < .030f && !soft) cheek = 0;
  if (soft) return std::max(cheek * lerpM(1.f, .55f, smooth(.030f, .016f, p.z) * smooth(-.036f, -.046f, p.y)), tache * .8f);
  if (bd == BD_TACHE) return tache;
  if (bd == BD_GOATEE) return std::max(chin, tache * .55f);
  if (bd == BD_CIRCLE) return std::max(std::max(chin, tache), side * smooth(.0235f, .0265f, p.z) * smooth(-.038f, -.046f, p.y) * smooth(-.112f, -.104f, p.y));
  return std::max(cheek, tache);
}

// A head ready to be put on a neck: vertices in its own frame, each tied to a point of the grid so that it follows when the face moves.
struct Bust {
  uint32_t key = 0;
  int q = -1, used = 0;
  FaceSpec f;
  std::vector<Vtx> v;
  std::vector<uint16_t> at;
  std::vector<uint32_t> i;
  std::vector<vec3> grid;                       // HR x HW, left to right
  std::vector<float> neck;
  vec3 eye[2];

  // At street distance the eyes and neck move, but most triangles stay fixed to the skull.
  // Partition once when a head is made. Never put a triangle that crosses a joint into the rigid part.
  std::vector<uint32_t> bend, bendI;
  mutable GpuMesh fixed;
  mutable Cooked still;
  bool cached = false;
  void split() {
    bend.clear();
    bendI.clear();
    still = {};
    if (q || !cached) return;
    std::vector<uint32_t> live(v.size(), ~0u), rigid(v.size(), ~0u);
    Mesh shell;
    shell.i.reserve(i.size());
    shell.v.reserve(v.size());
    for (size_t t = 0; t < i.size(); t += 3) {
      bool moves = false;
      for (int j = 0; j < 3; j++) moves |= neck[at[i[t + j]]] > 0;
      for (int j = 0; j < 3; j++) {
        const uint32_t k = i[t + j];
        if (moves) {
          if (live[k] == ~0u) live[k] = (uint32_t)bend.size(), bend.push_back(k);
          bendI.push_back(live[k]);
        } else {
          if (rigid[k] == ~0u) rigid[k] = (uint32_t)shell.v.size(), shell.v.push_back(v[k]);
          shell.i.push_back(rigid[k]);
        }
      }
    }
    cached = !shell.i.empty();
    if (cached) still = cook(shell, 0, false);
  }
};
static const int HW = 2 * C_BACK + 1;
static int gid(int r, int c) { return r * HW + c + C_BACK; }  // c: negative on his left
static vec3 torso(float v, bool fem);
static float neckBack(float v);
static float neckTilt(float v);
struct BustMaker {
  // The lower neck widens into the slope of the shoulders and fits the neckline of the clothes all the way round. Given and returned in the frame of the head.
  vec3 neckForm(vec3 p) const {
    const float sc = L.fem ? .95f : 1.f, H = .651f + p.y * sc, X_ = p.x * sc + .004f, b = lerpM(1.f, L.bulk, .4f);
    float v = H;
    for (int k = 0; k < 3; k++) v = H + neckTilt(v) * (X_ + neckBack(v));
    const float k = smooth(.566f, .535f, v), line = L.topT || (L.wear & WR_TIE) ? .514f : L.fem ? .497f : .508f, under_ = .0052f + .50f * std::max(0.f, line - v);  // below the neckline it withdraws from the cloth
    if (k <= 0) return p;
    const vec3 w = torso(v, L.fem) * b - vec3{under_, under_, under_};
    const float dx = X_ + neckBack(v), B_ = dx > 0 ? w.y : w.z, z = p.z * sc, l = sqrtf(z * z / (w.x * w.x) + dx * dx / (B_ * B_)) + 1e-6f, az = fabsf(z);
    vec3 q{(dx / l - neckBack(v) - .004f) / sc, p.y, z / l / sc};
    // the pit between the collar bones, the bones themselves, and the two cords that run down to them
    auto g = [](float d, float r) { return expf(-d * d / (r * r)); };
    const float fr = smooth(.2f, .8f, dx / B_), lean = L.fem ? 1.f : 1.15f;
    float up = -.0070f * g(z, .0095f) * g(v - .512f, .012f) + .0026f * lean * g(az - (.012f + .55f * std::max(0.f, v - .509f)), .0065f) * smooth(.500f, .517f, v);
    up += .0034f * g(v - (.501f + .10f * std::max(0.f, az - .02f)), .0060f) * smooth(.008f, .022f, az) - .0030f * g(v - (.515f + .06f * az), .0085f) * smooth(.022f, .040f, az);
    q.x += up * fr * smooth(line - .010f, line + .004f, v) / sc;
    return lerpM(p, q, k);
  }
  Bust &o;
  const FaceBasis &B = faces();
  const Look &L;
  const FaceSpec &f;
  std::vector<vec3> N;
  int q;
  Rng rn;
  BustMaker(Bust &b, const Look &l, int q_) : o(b), L(l), f(b.f), q(q_), rn(1234567u ^ b.key) {}
  uint32_t put(vec3 p, vec3 n, vec2 uv, vec3 c, float a, int mat, float rough, int at, float em = 0, float par = 0) {
    Vtx x;
    x.p = p;
    x.n = n;
    x.uv = uv;
    x.c[0] = MB::b8(c.x);
    x.c[1] = MB::b8(c.y);
    x.c[2] = MB::b8(c.z);
    x.c[3] = MB::b8(a);
    x.m[0] = (uint8_t)mat;
    x.m[1] = MB::b8(rough);
    x.m[2] = MB::b8(em);
    x.m[3] = MB::b8(par);
    o.v.push_back(x);
    o.at.push_back((uint16_t)at);
    return (uint32_t)o.v.size() - 1;
  }
  void tri(uint32_t a, uint32_t b, uint32_t c) {
    o.i.push_back(a);
    o.i.push_back(b);
    o.i.push_back(c);
  }
  vec3 P(int r, int c) const { return o.grid[gid(r, c < -C_BACK ? c + 2 * C_BACK : c > C_BACK ? c - 2 * C_BACK : c)]; }
  void shape() {
    o.grid.resize(HR * HW);
    o.neck.resize(HR * HW);
    N.resize(HR * HW);
    HeadGrid g = B.base;
    for (int k = 0; k < FD_N; k++)
      if (const float w = f.s.k[k]; w != 0) {
        const vec3 *d = &B.d[k].p[0][0];
        vec3 *p = &g.p[0][0];
        for (int i = 0; i < HR * HC; i++) p[i] += d[i] * w;
      }
    const vec3 e = f.s.eye();
    for (int r = 0; r < R_HAIR; r++)
      for (int c = 0; c < HC; c++)
        if (r < R_LL || r > R_UL || c < C_IN || c > C_OUT) g.p[r][c] += f.m(g.p[r][c]);
    for (int r = 0; r < HR; r++)
      for (int c = -C_BACK; c <= C_BACK; c++) {
        const int ac = abs(c);
        vec3 p = r >= R_LL && r <= R_UL && ac >= C_IN && ac <= C_OUT ? lidPoint(f.s, r, ac, f.open[c > 0]) : g.p[r][ac];
        const float rs = c ? f.rest[c > 0] : (f.rest[0] + f.rest[1]) * .5f, li = c ? f.lift[c > 0] : (f.lift[0] + f.lift[1]) * .5f;
        p += B.smile.p[r][ac] * rs + B.brow.p[r][ac] * li;
        if (!c) p.z = 0;
        if (p.y < -.085f) p = neckForm(p);
        if (c < 0) p.z = -p.z;
        // nobody is quite the same on both sides
        const float s = f.lopsided * (c < 0 ? -1.f : 1.f);
        if (c) p.y += s * (.00035f * expf(-(p.y - .036f) * (p.y - .036f) * 9000) + .00030f * expf(-(p.y + .0585f) * (p.y + .0585f) * 9000)) * (p.x > 0) * smooth(0, .02f, fabsf(p.z));
        p.z += f.crook * .0024f * expf(-(p.y + .012f) * (p.y + .012f) * 5200) * smooth(.078f, .098f, p.x);
        p.z += f.lopsided * .0010f * expf(-(p.y + .02f) * (p.y + .02f) * 2500) * smooth(.06f, .095f, p.x);
        o.grid[gid(r, c)] = p;
        o.neck[gid(r, c)] = smooth(-.092f, -.146f, p.y);
      }
    for (int sd = 0; sd < 2; sd++) o.eye[sd] = {e.x, e.y, sd ? e.z : -e.z};
    for (int r = 0; r < HR; r++)
      for (int c = -C_BACK; c <= C_BACK; c++) {
        const int a = abs(c);
        const bool lg = a >= C_IN && a <= C_OUT, mg = a <= C_PUP;
        const int up = (r == R_LLI && lg) || (r == R_MLI && mg) ? r : std::min(r + 1, HR - 1), dn = (r == R_ULI && lg) || (r == R_MUI && mg) ? r : std::max(0, r - 1);
        vec3 n = cross(P(up, c) - P(dn, c), P(r, c + 1) - P(r, c - 1));
        if (a >= C_PUP && a <= C_PUP + 5 && r >= R_ML - 3 && r <= R_MU + 3) n = cross(P(r + 4, c) - P(r - 4, c), P(r, c + 2) - P(r, c - 2));
        N[gid(r, c)] = r >= R_CROWN ? vec3{0, 1, 0} : norm(n);
      }
    for (int c = -C_PUP; c <= C_PUP; c++) N[gid(R_MLI, c)] = N[gid(R_ML - 1, c)], N[gid(R_MUI, c)] = N[gid(R_MU + 1, c)];
  }
  static vec3 lidPoint(const Sculpt &s, int r, int c, float open) {
    const vec3 eye = s.eye(), p = s.lid((float)(c - C_IN) / (C_OUT - C_IN), r >= R_ULI, open);
    const float l = len(p - eye);
    if (r == R_LLI || r == R_ULI) return eye + (p - eye) * ((Sculpt::BALL + .0001f) / l) + vec3{-.0002f, r == R_ULI ? .0005f : -.0004f, 0};
    return eye + (p - eye) * ((l + .0011f) / l) + vec3{0, r == R_UL ? .0004f : -.0003f, 0};
  }
  // A place on the skin between the lines of the grid.
  vec3 on(float r, float c, vec3 *n = nullptr, int *at = nullptr) const {
    int R0 = std::min((int)r, HR - 2), C0 = (int)floorf(c);
    C0 = std::max(-C_BACK, std::min(C0, C_BACK - 1));
    const float y = r - R0, x = c - C0;
    const int k = gid(R0, C0);
    if (n) *n = norm(lerpM(lerpM(N[k], N[k + 1], x), lerpM(N[k + HW], N[k + HW + 1], x), y));
    if (at) *at = gid(R0 + (y > .5f), C0 + (x > .5f));
    return lerpM(lerpM(o.grid[k], o.grid[k + 1], x), lerpM(o.grid[k + HW], o.grid[k + HW + 1], x), y);
  }
  static float azimuth(vec3 p) { return atan2f(p.z, p.x + .012f); }
  void skin() {
    static const int R1[] = {0, 5, 9, 12, 15, 18, 20, 22, 24, 26, 27, 29, 30, 31, 32, 33, 34, 36, 37, 40, 42, 45, 47, 50, 52, 54, 55, 56, 57, 59, 61, 64, 67, 70, 73, 77, 81, 85}, C1[] = {0, 2, 4, 6, 8, 10, 12, 14, 16, 18, 20, 23, 26, 29, 32, 36, 39, 42};
    std::vector<int> rs, cs;
    if (q) {
      for (int r = 0; r < HR; r++) rs.push_back(r);
      for (int c = -C_BACK; c <= C_BACK; c++) cs.push_back(c);
    } else {
      for (int r : R1) rs.push_back(r);
      for (int k = 17; k > 0; k--) cs.push_back(-C1[k]);
      for (int c : C1) cs.push_back(c);
    }
    const uint32_t b = (uint32_t)o.v.size();
    const float hl = sat(dot(f.hair, vec3{.33f, .5f, .17f})), age = sat(f.age);
    const bool scalpHair = f.cut != CT_BALD && f.cut != CT_BUZZ;
    auto g2 = [](float a, float w) { return expf(-a * a / (w * w)); };
    for (int r : rs)
      for (int c : cs) {
        const int k = gid(r, c), ac = abs(c);
        const vec3 p = o.grid[k], bp = B.base.p[r][ac];
        const float ao = B.ao[r][ac], az = fabsf(bp.z), y = bp.y, th = azimuth(bp);
        const float open_ = std::max(sat(ao * 1.15f + .28f * smooth(.030f, .050f, az)), .80f * smooth(-.088f, -.104f, y));
        const float near_ = .92f * g2(az, .020f) * std::max(g2(y + .0770f, .0085f), g2(y + .0470f, .0065f)) * smooth(.05f, .06f, bp.x);
        vec3 col = f.skin * lerpM(vec3{.66f, .50f, .44f}, vec3{1, 1, 1}, std::max(open_, near_));
        if (bp.x > .07f) col = col * lerpM(vec3{1, 1, 1}, vec3{.52f, .36f, .32f}, g2(y + .0326f, .0024f) * g2(az - .0074f, .0027f));
        const float front = smooth(.02f, .06f, bp.x);
        // blood under the skin: cheeks, nose, chin; the forehead is paler, the jaw of a man darker
        const float red = (g2(y + .018f, .020f) * g2(az - .042f, .018f) * .9f + g2(y + .024f, .013f) * g2(az, .016f) * .9f + g2(y + .098f, .014f) * g2(az, .018f) * .35f) * front * f.blush;
        col = lerpM(col, col * vec3{1.08f, .74f, .70f}, sat(red) * .26f);
        col = lerpM(col, col * vec3{1.03f, 1.02f, .93f}, front * smooth(.040f, .065f, y) * .6f);
        const float under = g2(y - .0015f, .0060f) * g2(az - .029f, .015f) * front * (.35f + .5f * age);
        col = lerpM(col, col * vec3{.80f, .68f, .74f}, under);
        const float lid = r >= R_UL && r < R_FOLD + 2 && ac >= C_IN - 1 && ac <= C_OUT + 2 ? smooth((float)R_FOLD + 2, (float)R_UL + 1, (float)r) : 0;
        col = lerpM(col, col * (L.fem ? vec3{.70f, .58f, .58f} : vec3{.86f, .76f, .74f}), lid * (L.fem ? f.paint * .85f : .35f));
        float rough = lerpM(.50f, .44f, front * g2(y - .06f, .03f) + front * g2(az, .012f) * smooth(-.04f, .02f, y)), mask = 0;
        rough += f.fem ? .03f : 0;
        if (r >= R_LIPB && r <= R_LIPT && ac <= C_PUP) {
          const int q_ = r < R_ML ? R_ML - r : r > R_MU ? r - R_MU : 0;
          const float t = (q_ == 4 ? (L.fem ? .12f : .35f) : q_ == 3 && !L.fem ? .8f : 1.f) * smooth(1.02f, .90f, (float)ac / C_PUP);
          col = lerpM(col, f.lip * lerpM(.86f, 1.04f, sat(ao)) * (r >= R_MU ? .90f : 1.f), t);
          rough = lerpM(rough, r >= R_ML && r <= R_MU ? .7f : .36f, t);
          if (r >= R_ML && r <= R_MU) col = col * lerpM(r == R_MUI ? .44f : r == R_MU ? .80f : r == R_MLI ? .74f : .90f, .92f, smooth(.80f, 1.f, (float)ac / C_PUP));
        }
        if (r >= R_LL && r <= R_UL && ac >= C_IN && ac <= C_OUT) {
          const bool in = r == R_LLI || r == R_ULI;
          col = f.skin * (r >= R_ULI ? vec3{.34f, .23f, .20f} : in ? vec3{.98f, .79f, .74f} : vec3{.88f, .74f, .69f}) * (L.fem && r >= R_ULI ? lerpM(.80f, .45f, f.paint) : 1.f);
          rough = in ? .20f : .45f;
        }
        // hair that is too short to have a shape of its own is a shade on the skin
        if (y > -.09f && f.cut != CT_BALD) {
          const float hy = hairline(th, L.fem, f.cut == CT_BALDING ? 1.6f : .35f * age);
          float s = smooth(hy - .013f, hy + .010f, y);
          if (L.fem) s *= lerpM(.35f, 1.f, smooth(.010f, .042f, y));
          if (f.cut == CT_BALDING) s *= smooth(.066f, .050f, y) * smooth(1.05f, 1.35f, fabsf(th));
          if (f.cut == CT_MOHAWK) s *= lerpM(.55f, 1.f, smooth(.030f, .020f, az));
          if (scalpHair) col = lerpM(col, f.hair * .50f, s * (f.cut == CT_ROWS ? .35f : .90f)), rough = lerpM(rough, .7f, s);
          mask = std::max(mask, s * (f.cut == CT_BUZZ ? .86f : .4f));
        }
        if (f.beard) {
          const float s = beardArea(r, (float)ac, L, f.beard == BD_STUBBLE ? BD_SHORT : f.beard, bp, f.beard == BD_STUBBLE);
          mask = std::max(mask, s * (f.beard == BD_STUBBLE ? .62f : .95f));
          if (f.beard >= BD_GOATEE) col = lerpM(col, f.hair * .5f, s * .55f);
        } else if (!L.fem) {
          const float s = beardArea(r, (float)ac, L, BD_SHORT, bp, true);
          col = lerpM(col, col * vec3{.86f, .88f, .90f}, s * .45f * smooth(.45f, .2f, hl));
          mask = std::max(mask, s * .16f * smooth(.7f, .3f, hl));
        }
        put(p, N[k], {th * .080f, p.y}, col, mask, M_FACE, rough, k, (floorf(age * 15) + .5f + 16 * floorf(f.freckle * 15)) / 255.f, hl);
      }
    const int w = (int)cs.size();
    for (size_t r = 0; r + 1 < rs.size(); r++)
      for (int c = 0; c + 1 < w; c++) {
        const int c0 = std::min(abs(cs[c]), abs(cs[c + 1])), c1 = std::max(abs(cs[c]), abs(cs[c + 1]));
        if ((rs[r] == R_LLI && c0 >= C_IN && c1 <= C_OUT) || (rs[r] == R_MLI && c1 <= C_PUP)) continue;
        const uint32_t k = b + (uint32_t)(r * w + c);
        tri(k, k + w, k + w + 1);
        tri(k, k + w + 1, k + 1);
      }
  }
  // The ear: a shallow bowl with a rolled rim, an inner ridge that forks at the top, the small flap in front and the lobe.
  void ears() {
    const int na = q ? 30 : 14, nr = q ? 13 : 6;
    for (int sd = -1; sd <= 1; sd += 2) {
      vec3 n;
      int at;
      on((float)R_LL - 1, (float)(sd * (C_EAR - 1)), &n, &at);
      const vec3 c = o.grid[gid(R_LL - 2, sd * C_EAR)] + vec3{-.004f, -.004f, 0};
      const bool under_ = L.fem && !L.hatT && (f.cut == CT_LONG || f.cut == CT_WAVY || f.cut == CT_BOB);  // the hair presses it to the head
      const vec3 fw = norm(vec3{.86f, .06f, (under_ ? -.10f : -.36f) * sd}), up = norm(vec3{-.16f, 1, .10f * sd}), out = norm(cross(fw, up)) * (dot(cross(fw, up), vec3{0, 0, (float)sd}) > 0 ? 1.f : -1.f);
      const uint32_t b = (uint32_t)o.v.size();
      auto shape = [&](float a, float t) {  // t: 0 the canal, 1 the rim, 1..1.6 round to the back
        const float ca = cosf(a), sa = sinf(a), top = smooth(-.2f, .9f, sa), low = smooth(-.45f, -1.f, sa), rim = std::min(t, 1.f);
        float rx = lerpM(.0158f, .0175f, top) * lerpM(1, .62f, low), ry = sa > 0 ? .0315f : .0305f, x = ca * rx * rim, y = sa * ry * rim;
        x += .0030f * sa * rim * -1.f;
        const float back = smooth(.75f, -.35f, ca);
        auto g = [](float d, float w) { return expf(-d * d / (w * w)); };
        float h = .0028f + .0105f * sat(.5f - x / .034f) * rim;
        h += (.0044f * g(rim - .93f, .085f) - .0016f * g(rim - .76f, .08f)) * lerpM(back, 1, top) * (1 - low * .85f);
        h += .0036f * g(rim - .58f, .11f) * back * (1 - low * .7f) * (1 - .35f * top);
        h -= .0052f * g(rim - .16f, .26f);
        h += .0052f * g(ca - .92f, .30f) * g(rim - .45f, .16f) * g(sa + .10f, .34f);
        h += .0030f * low * g(rim - .75f, .3f);
        if (t > 1) {
          const float s = t - 1;
          x *= 1 - .42f * s;
          y *= 1 - .30f * s;
          h = lerpM(h, h * .15f - .004f, smooth(0, .6f, s)) - .0008f;
        }
        return c + (fw * x + up * y + out * (h * (under_ ? .45f : 1.f))) * f.ear;
      };
      for (int j = 0; j <= nr; j++)
        for (int i = 0; i <= na; i++) {
          const float t = j * 1.6f / nr * (j * 1.6f / nr > 1 ? 1 : 1), a = TAU * i / na, e = .04f;
          const vec3 p = shape(a, t);
          vec3 nn = cross(shape(a + e, t) - shape(a - e, t), shape(a, t + e) - shape(a, std::max(0.f, t - e)));
          nn = len(nn) < 1e-9f ? out : norm(nn) * (float)sd;
          const float pit = t < 1 ? smooth(.50f, .06f, t) * .75f + .22f * expf(-(t - .76f) * (t - .76f) * 200) : .35f * (t - 1);
          const vec3 col = f.skin * lerpM(vec3{1.03f, .84f, .79f}, vec3{.42f, .22f, .18f}, sat(pit));
          put(p, nn, {t * .03f + sd * .2f, a * .01f}, col, 0, M_FACE, .50f, at);
        }
      for (int j = 0; j < nr; j++)
        for (int i = 0; i < na; i++) {
          const uint32_t k = b + j * (na + 1) + i;
          tri(k, k + na + 1, k + na + 2);
          tri(k, k + na + 2, k + 1);
        }
    }
  }
  // One hair or a lock of them: a ribbon along p[0..n), pointing its flat side at the light n. seed picks its pattern; solid ones have no gaps.
  void ribbon(const vec3 *p, const vec3 *nn, int n, float w0, float w1, vec3 col, vec3 tip, float seed, int at, bool solid, float shade0 = .6f, vec3 flat_ = {0, 0, 0}) {
    uint32_t b = 0;
    for (int k = 0; k < n; k++) {
      const float v = (float)k / (n - 1);
      const vec3 d = p[std::min(n - 1, k + 1)] - p[std::max(0, k - 1)];
      vec3 s = cross(d, dot(flat_, flat_) > 0 ? flat_ : nn[k]);
      const float l = len(s);
      s = l > 1e-9f ? s / l : vec3{0, 0, 1};
      const float w = lerpM(w0, w1, v * v) * (solid ? .5f : lerpM(.24f, .5f, smooth(0, .30f, v)));
      const vec3 c = lerpM(col, tip, v * v) * lerpM(shade0, 1, smooth(0, .45f, v));
      const uint32_t a = put(p[k] - s * w, norm(nn[k] - s * .35f), {seed + .02f, v}, c, 1, solid ? M_LOCK : M_HAIR, .5f, at, 0, solid ? 1.f : 0.f);
      put(p[k] + s * w, norm(nn[k] + s * .35f), {seed + .98f, v}, c, 1, solid ? M_LOCK : M_HAIR, .5f, at, 0, solid ? 1.f : 0.f);
      if (!k) b = a;
    }
    for (int k = 0; k + 1 < n; k++) {
      const uint32_t a = b + k * 2;
      tri(a, a + 1, a + 3);
      tri(a, a + 3, a + 2);
    }
  }
  void brows() {
    const vec3 col = lerpM(f.hair, f.hair * .60f, smooth(.20f, .50f, dot(f.hair, vec3{.33f, .5f, .17f}))) * (f.grey > .5f ? 1.1f : 1.f) + f.skin * .05f;
    const int n = q ? (int)(230 * f.brow) : 0;
    const float thick = (L.fem ? .0060f : .0084f) * f.brow;
    auto line = [&](float t, float &r, float &c, int sd) {
      c = sd * lerpM((float)C_IN - 1.8f, (float)C_OUT + 1.2f, t);
      r = (float)R_FOLD + 3.0f + f.browSet + (L.fem ? -.30f : -.45f) + (L.fem ? .62f : .55f) * sinf(PI * powf(t, 1.35f) * .92f) - .85f * smooth(.60f, 1, t) + (L.fem ? .10f : .20f) * smooth(.38f, 0, t);
    };
    for (int sd = -1; sd <= 1; sd += 2) {
      for (int i = 0; i < n; i++) {
        const float t = (i + rn.f()) / n, body = smooth(-.12f, .13f, t) * lerpM(1, .38f, smooth(.45f, 1, t)), off = rn.r(-.5f, .5f) * thick * body;
        float r, c;
        line(t, r, c, sd);
        vec3 nn, n2;
        int at;
        vec3 p = on(r, c, &nn, &at), e = on(r, c + sd * .5f, &n2);
        p.y += off;
        const vec3 out = norm(e - p);
        const float up = lerpM(.75f, -.22f, smooth(0, .45f, t)) - off / thick * .9f;
        const vec3 d = norm(projPlane(out + vec3{0, up, 0}, nn));
        const float l = lerpM(.0058f, .0080f, sinf(PI * t)) * rn.r(.75f, 1.15f) * (L.fem ? .72f : .92f);
        const vec3 a[3] = {p + nn * .0002f, p + d * (l * .5f) + nn * .0011f, p + d * l + nn * .0005f + vec3{0, -.0006f, 0}}, m[3] = {nn, nn, nn};
        ribbon(a, m, 3, .00066f, .0001f, col * rn.r(.7f, 1.15f), col, 0, at, true, .8f, nn);
      }
      // from farther off, and under the hairs, a brow is a strip of colour
      vec3 a[8], m[8];
      int at = 0;
      for (int k = 0; k < 8; k++) {
        float r, c;
        line(k / 7.f, r, c, sd);
        a[k] = on(r, c, &m[k], &at) + m[k] * (q ? .0004f : .0009f);
      }
      const uint32_t b = (uint32_t)o.v.size();
      for (int k = 0; k < 8; k++) {
        const float t = k / 7.f, w = thick * .5f * smooth(-.05f, .20f, t) * lerpM(1.05f, .30f, smooth(.45f, 1, t));
        float r, c;
        line(t, r, c, sd);
        on(r, c, nullptr, &at);
        put(a[k] - vec3{0, w, 0}, m[k], {t * 3 + .02f, .2f}, col, 1, q ? M_HAIR : M_LOCK, .6f, at, 0, q ? .5f : 1.f);
        put(a[k] + vec3{0, w, 0}, m[k], {t * 3 + .02f, .8f}, col, 1, q ? M_HAIR : M_LOCK, .6f, at, 0, q ? .5f : 1.f);
      }
      for (int k = 0; k < 7; k++) {
        const uint32_t e = b + k * 2;
        tri(e, e + 1, e + 3);
        tri(e, e + 3, e + 2);
      }
    }
  }
  void lashes() {
    if (!q) return;
    const vec3 ink = f.fem ? lerpM(lerpM(f.hair * .45f, vec3{.06f, .040f, .032f}, .6f), vec3{.03f, .025f, .025f}, f.paint) : lerpM(f.hair * .5f, vec3{.05f, .035f, .03f}, .6f);
    for (int sd = -1; sd <= 1; sd += 2)
      for (int low = 0; low < 2; low++) {
        const int n = low ? 20 : f.fem ? 52 : 34;
        for (int i = 0; i < n; i++) {
          const float t = lerpM(.07f, .97f, (i + rn.r(.2f, .8f)) / n), c = lerpM((float)C_IN, (float)C_OUT, t);
          int at;
          vec3 nn;
          const vec3 p = on(low ? (float)R_LL : (float)R_UL, sd * c, &nn, &at), e = o.eye[sd > 0];
          vec3 r = norm(p - e), side{0, 0, (float)sd};
          const float l = (low ? .0019f : f.fem ? .0062f + .0022f * f.paint : .0052f) * lerpM(.60f, 1, smooth(0, .7f, t)) * rn.r(.8f, 1.1f);
          const vec3 d0 = norm(r + side * ((t - .42f) * .9f) + vec3{0, low ? -.55f : -.10f, 0}), d1 = norm(d0 + vec3{0, low ? -.5f : 1.15f, 0});
          const vec3 a[4] = {p, p + d0 * (l * .40f), p + d0 * (l * .62f) + d1 * (l * .16f), p + d0 * (l * .66f) + d1 * (l * .46f)}, m[4] = {r, r, r, r};
          ribbon(a, m, 4, low ? .00022f : f.fem ? .00034f : .00030f, .00004f, ink, ink, 0, at, true, 1.f, r);
        }
      }
  }
  enum { DU = 48, DV = 25 };
  static constexpr vec3 DOME{-.013f, .038f, 0};
  float dome[DV][DU];
  void skullMap();
  float gapAt(vec3 p, vec3 *n) const;
  void hair();
  void beard();
  void make() {
    shape();
    skin();
    ears();
    brows();
    lashes();
    hair();
    beard();
  }
};
// ---- hair ----
// Hair grows from the scalp in locks: each starts at a point of the head's grid, follows the way it was combed, falls, and is kept off the skull and the shoulders.
struct CutDef {
  int n;                                              // locks, seen from close by
  float top, side, w0, w1, lift, stiff, fall, clear;  // length on top and at the sides, width at the root and the tip, how upright, how much it keeps its course, weight, distance from the skull
  float curl, turns, messy, cap;                      // radius of its curls and how many, disorder, thickness of the closed layer below
  int seg;
};
static const CutDef CUTS[CT_N] = {
    /* part    */ {420, .088f, .034f, .0100f, .0046f, .34f, .74f, .06f, .0068f, .0012f, .8f, .13f, .0030f, 7},
    /* crew    */ {900, .017f, .008f, .0072f, .0036f, .50f, .9f, .00f, .0030f, 0, 0, .22f, .0020f, 3},
    /* crop    */ {420, .046f, .012f, .0095f, .0038f, .44f, .8f, .08f, .0060f, .0016f, 1, .32f, .0028f, 5},
    /* slick   */ {400, .125f, .062f, .0095f, .0054f, .16f, .60f, .03f, .0048f, .0006f, .6f, .05f, .0018f, 8},
    /* quiff   */ {440, .078f, .013f, .0095f, .0040f, .80f, .84f, .02f, .0080f, .0014f, .7f, .13f, .0030f, 7},
    /* curls   */ {760, .085f, .042f, .0052f, .0036f, .85f, .55f, .16f, .0080f, .0062f, 2.0f, .50f, .0060f, 15},
    /* spikes  */ {300, .040f, .016f, .0125f, .0012f, .95f, .95f, .00f, .0040f, 0, 0, .28f, .0025f, 4},
    /* buzz    */ {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    /* balding */ {330, .022f, .020f, .0095f, .0040f, .24f, .8f, .05f, .0030f, .0008f, 1, .16f, .0016f, 4},
    /* afro    */ {1000, .030f, .024f, .0070f, .0052f, 1.0f, .35f, .02f, .0400f, .0050f, 1.7f, 1.0f, .0380f, 8},
    /* rows    */ {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, .0010f, 0},
    /* twists  */ {230, .036f, .012f, .0062f, .0048f, .95f, .72f, .06f, .0040f, .0026f, 1.6f, .42f, .0044f, 8},
    /* dreads  */ {92, .235f, .19f, .0100f, .0075f, .50f, .55f, .34f, .0085f, .0020f, 1.4f, .20f, .0060f, 12},
    /* long    */ {470, .390f, .340f, .0112f, .0044f, .15f, .52f, .46f, .0080f, .0016f, 1.1f, .03f, .0032f, 16},
    /* wavy    */ {470, .350f, .300f, .0112f, .0050f, .24f, .52f, .44f, .0120f, .0062f, 2.0f, .08f, .0042f, 19},
    /* bob     */ {520, .235f, .190f, .0112f, .0060f, .13f, .60f, .36f, .0095f, .0010f, .6f, .025f, .0040f, 12},
    /* pony    */ {270, .200f, .200f, .0120f, .0100f, .10f, .40f, .00f, .0040f, .0004f, .5f, .03f, .0012f, 9},
    /* bun     */ {270, .200f, .200f, .0120f, .0100f, .10f, .40f, .00f, .0040f, .0004f, .5f, .03f, .0012f, 9},
    /* pixie   */ {390, .078f, .046f, .0115f, .0038f, .38f, .74f, .10f, .0070f, .0016f, .8f, .16f, .0030f, 7},
    /* mohawk  */ {150, .074f, .060f, .0125f, .0030f, 1.0f, .96f, .00f, .0040f, .0008f, .6f, .12f, .0030f, 6},
    /* shag    */ {420, .185f, .130f, .0110f, .0042f, .42f, .66f, .24f, .0100f, .0050f, 1.6f, .17f, .0040f, 11},
    /* bald    */ {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
static float skullGap(vec3 p, vec3 *n) {  // rough distance to the head and the shoulders, for hair
  static const vec3 C[] = {{-.0130f, .0400f, 0}, {-.0440f, .0200f, 0}, {.0260f, -.0100f, 0}, {-.0320f, -.1200f, 0}, {-.0300f, -.3200f, 0}}, S_[] = {{.0950f, .0920f, .0765f}, {.0640f, .0640f, .0670f}, {.0580f, .1020f, .0640f}, {.0540f, .0900f, .0540f}, {.1450f, .1300f, .2250f}};
  float best = 1e9f;
  int b = 0;
  for (int i = 0; i < 5; i++)
    if (float d = Sculpt::ell(p, C[i], S_[i]); d < best) best = d, b = i;
  if (n) {
    const vec3 q = p - C[b], r = S_[b];
    *n = norm(vec3{q.x / (r.x * r.x), q.y / (r.y * r.y), q.z / (r.z * r.z)});
  }
  return best;
}
// The same for this very head, from its own shape: how far the skin is from the middle of the skull in every direction.
void BustMaker::skullMap() {
  for (auto &r : dome)
    for (float &x : r) x = 0;
  for (int r = R_LL; r < HR; r++)
    for (int c = -C_BACK; c <= C_BACK; c++) {
      const vec3 q = o.grid[gid(r, c)] - DOME;
      const float l = len(q), u = (atan2f(q.z, q.x) / TAU + .5f) * DU, v = (asinf(clampf(q.y / l, -1, 1)) / PI + .5f) * (DV - 1);
      for (int j = (int)v; j <= (int)v + 1; j++)
        for (int i = (int)u; i <= (int)u + 1; i++) {
          float &x = dome[std::min(j, DV - 1)][i % DU];
          x = std::max(x, l);
        }
    }
  for (int j = 0; j < DV; j++)
    for (int i = 0; i < DU; i++)
      if (dome[j][i] == 0) {
        float s = 0, w = 0;
        for (int e = 1; e < 12 && w < 1; e++)
          for (int k : {i - e, i + e})
            if (float x = dome[j][(k + DU) % DU]; x > 0) s += x, w++;
        dome[j][i] = w > 0 ? s / w : 0;
      }
}
float BustMaker::gapAt(vec3 p, vec3 *n) const {
  const float rough = skullGap(p, n);
  const vec3 q = p - DOME;
  const float l = len(q);
  if (l < .02f || l > .2f || q.y < -.045f) return rough;
  const float u = (atan2f(q.z, q.x) / TAU + .5f) * DU, v = (asinf(clampf(q.y / l, -1, 1)) / PI + .5f) * (DV - 1);
  const int i = (int)u, j = std::min((int)v, DV - 2);
  const float a = lerpM(dome[j][i % DU], dome[j][(i + 1) % DU], u - i), b = lerpM(dome[j + 1][i % DU], dome[j + 1][(i + 1) % DU], u - i), R_ = lerpM(a, b, v - j);
  return R_ < .03f ? rough : lerpM(rough, l - R_, smooth(-.045f, -.020f, q.y));
}
void BustMaker::hair() {
  skullMap();
  const int cut = f.cut;
  const CutDef &D = CUTS[cut];
  const bool hat = L.hatT > 0 && L.hatT != 5, hood = L.hatT == 5;
  if (cut == CT_BALD || cut == CT_BUZZ || hood) return;
  const float back = cut == CT_BALDING ? 1.6f : .35f * sat(f.age), brimY = L.hatT == 1 ? .036f : L.hatT == 4 ? .046f : .040f;
  const vec3 whorl{-.058f, .112f, .004f}, tie{-.112f, .046f, 0};
  const bool pulled = cut == CT_PONY || cut == CT_BUN, longish = cut == CT_LONG || cut == CT_WAVY || cut == CT_BOB || cut == CT_SHAG || cut == CT_DREADS;
  const float part = (f.lopsided > 0 ? 1.f : -1.f) * (cut == CT_LONG || cut == CT_WAVY ? (f.mood > .1f ? .003f : .020f) : .027f);
  auto inScalp = [&](vec3 p) {
    const float th = azimuth(p), hy = hairline(th, L.fem, back);
    if (cut == CT_BALDING && (p.y > .066f + .016f * smooth(1.2f, 2.6f, fabsf(th)) || fabsf(th) < 1.12f)) return false;
    if (cut == CT_MOHAWK && (fabsf(p.z) > .020f || p.y < -.03f)) return false;
    return p.y > hy;
  };
  auto shade = [&](float k) {
    vec3 c = f.hair * k;
    if (f.grey > .05f && f.grey < .95f && rn.f() < f.grey * .55f) c = lerpM(c, vec3{.62f, .61f, .60f}, .20f);
    return c;
  };
  // a closed layer hides the scalp
  if (D.cap > 0 && cut != CT_ROWS) {
    const int rows = q ? 12 : 7, step = q ? 2 : 4, cols = 2 * C_BACK / step;
    const uint32_t b = (uint32_t)o.v.size();
    std::vector<vec3> pt((rows + 1) * (cols + 1));
    std::vector<int> tie_(pt.size());
    for (int c = 0; c <= cols; c++) {
      const float cc = (float)(c * step - C_BACK);
      float r0 = R_NECK, r1 = R_CROWN;
      for (int k = 0; k < 14; k++) {
        const float m = (r0 + r1) * .5f;
        const vec3 p = on(m, cc);
        (p.y > hairline(azimuth(p), L.fem, back) ? r1 : r0) = m;
      }
      for (int j = 0; j <= rows; j++) {
        const float t = (float)j / rows, r = lerpM(r1, (float)R_CROWN - .01f, powf(t, .85f));
        vec3 n;
        vec3 p = on(r, cc, &n, &tie_[j * (cols + 1) + c]);
        float h = D.cap * smooth(0, .22f, t);
        if (cut == CT_MOHAWK) h = fabsf(p.z) < .02f ? h : -.004f;
        if (cut == CT_BALDING) h = inScalp(p) ? h : -.004f;
        if (cut == CT_AFRO) h = D.cap * smooth(0, .30f, t) * lerpM(.72f, 1.08f, smooth(-.02f, .10f, p.y));
        if (hat && p.y > brimY - .012f) h = std::min(h, .0025f);
        pt[j * (cols + 1) + c] = p + n * h - n * (j ? 0 : .0012f);
      }
    }
    for (int j = 0; j <= rows; j++)
      for (int c = 0; c <= cols; c++) {
        auto A = [&](int jj, int cq) { return pt[std::max(0, std::min(rows, jj)) * (cols + 1) + (cq < 0 ? cols - 1 : cq > cols ? 1 : cq)]; };
        vec3 n = cross(A(j + 1, c) - A(j - 1, c), A(j, c + 1) - A(j, c - 1));
        n = j == rows ? vec3{0, 1, 0} : norm(n);
        put(A(j, c), n, {c * step * .22f, 1 - (float)j / rows}, f.hair * (cut == CT_AFRO ? .42f : .52f), pulled ? .7f : .22f, M_LOCK, .6f, tie_[j * (cols + 1) + c]);
      }
    for (int j = 0; j < rows; j++)
      for (int c = 0; c < cols; c++) {
        const uint32_t k = b + j * (cols + 1) + c;
        tri(k, k + cols + 1, k + cols + 2);
        tri(k, k + cols + 2, k + 1);
      }
  }
  auto tube = [&](const vec3 *p, const float *r, int n, int sides, vec3 col, int at, float knots) {
    const uint32_t b = (uint32_t)o.v.size();
    vec3 ref{.3f, .2f, 1};
    for (int k = 0; k < n; k++) {
      const vec3 d = norm(p[std::min(n - 1, k + 1)] - p[std::max(0, k - 1)]), x = norm(projPlane(ref, d)), y = cross(d, x);
      ref = x;
      for (int i = 0; i <= sides; i++) {
        const float a = TAU * i / sides;
        const vec3 nn = x * cosf(a) + y * sinf(a);
        put(p[k] + nn * r[k], nn, {(float)i / sides * 1.7f, k * knots}, col * (k & 1 ? 1.f : .72f), 1, M_LOCK, .6f, at, 0, knots > 0 ? .25f : 0);
      }
    }
    for (int k = 0; k + 1 < n; k++)
      for (int i = 0; i < sides; i++) {
        const uint32_t e = b + k * (sides + 1) + i;
        tri(e, e + 1, e + sides + 2);
        tri(e, e + sides + 2, e + sides + 1);
      }
  };
  if (cut == CT_ROWS) {  // plaited close to the scalp from the forehead to the neck
    const int m = 11;
    for (int i = 0; i < m; i++) {
      const float z = lerpM(-1.f, 1.f, (i + .5f) / m);
      vec3 p[34];
      float r[34];
      int n = 0, at = 0;
      const int S_ = q ? 34 : 14;
      for (int k = 0; k < S_; k++) {
        const float a = lerpM(.40f, PI * 1.13f, (float)k / (S_ - 1)), w = .0735f * sinf(z * 1.50f), cz = sqrtf(std::max(.0f, 1 - z * z * .86f));
        const vec3 d = norm(vec3{cosf(a) * .098f, sinf(a) * .092f * lerpM(.55f, 1.f, cz), 0} + vec3{0, 0, w * 1.12f}), c{-.013f, .038f, 0};
        float t = .16f;
        for (int e = 0; e < 14; e++) t -= gapAt(c + d * t, nullptr) * .9f;
        const vec3 e = c + d * t;
        if (e.y < hairline(azimuth(e), L.fem, back) + .001f) {
          if (n) break;
          continue;
        }
        if (hat && e.y > brimY) continue;
        p[n] = e + d * .0012f;
        r[n++] = .0052f * (k & 1 ? 1.08f : .84f);
      }
      if (n < 3) continue;
      r[0] *= .5f;
      float br = 1e9f;
      for (int e = 0; e < HR * HW; e += 7)
        if (float l = dot(o.grid[e] - p[n / 2], o.grid[e] - p[n / 2]); l < br) br = l, at = e;
      const vec3 end = p[n - 1];
      if (n < 30 && L.fem)
        for (int k = 0; k < 4 && n < 34; k++) p[n] = end + vec3{-.004f * k, -.022f * (k + 1), 0}, r[n++] = .0045f;
      tube(p, r, n, q ? 7 : 4, f.hair * 1.15f, at, .5f);
    }
    return;
  }
  // the roots: evenly over the scalp
  const int want = q ? D.n : D.n / 4;
  const float wide = q ? 1 : 2.1f;
  const int seg = q ? D.seg : std::max(3, D.seg / 2);
  double area = 0;
  auto cell = [&](int r, int c) {
    const vec3 a = P(r, c), b = P(r + 1, c), d = P(r, c + 1), e = P(r + 1, c + 1);
    return .5f * len(cross(e - a, d - b));
  };
  static thread_local std::vector<std::pair<int, float>> pool;
  pool.clear();
  for (int r = R_NECK; r < R_CROWN; r++)
    for (int c = -C_BACK; c < C_BACK; c++) {
      const vec3 p = P(r, c);
      if (p.y < -.075f || !inScalp(p)) continue;
      if (hat && p.y > brimY) continue;
      float a = cell(r, c);
      const float edge = fabsf(p.y - hairline(azimuth(p), L.fem, back));
      a *= 1 + 1.3f * expf(-edge * 90) * (p.x > 0);
      area += a;
      pool.push_back({gid(r, c), a});
    }
  if (pool.empty()) return;
  double carry = 0;
  const double each = area / std::max(1, hat ? want * 2 / 5 : want);
  for (auto &w : pool)
    for (carry += w.second; carry > each; carry -= each) {
      const int r0 = w.first / HW, c0 = w.first % HW - C_BACK;
      const float dr = rn.f() * .98f, dc = rn.f() * .98f;
      vec3 n, p = on(r0 + dr, c0 + dc, &n);
      const int at = w.first;
      const float th = azimuth(p), tp = smooth(.040f, .092f, p.y), sd = p.z < 0 ? -1.f : 1.f, frontal = smooth(1.0f, .35f, fabsf(th)) * tp;
      float length = lerpM(D.side, D.top, tp) * rn.r(.82f, 1.12f), lift = D.lift, fall = D.fall, stiff = D.stiff;
      const vec3 away = norm(projPlane(p - whorl, n) + vec3{0, -.01f, 0});
      vec3 flow = away;
      switch (cut) {
        case CT_PART: {
          const float s = p.z > part ? 1.f : -1.f;
          flow = lerpM(norm(vec3{-.45f, -.75f, 0} + away * .25f), norm(vec3{.10f - .35f * (1 - frontal), .10f, s}), tp);
          lift = lerpM(.12f, .34f + .25f * smooth(.03f, 0, fabsf(p.z - part)) + .22f * frontal, tp);
          if (sgn(part) == s) length *= lerpM(1, .62f, tp);
          break;
        }
        case CT_CROP: flow = lerpM(norm(vec3{.10f, -1, 0}), norm(vec3{1, -.10f, rn.r(-.5f, .5f)}), tp), lift = lerpM(.2f, D.lift, tp); break;
        case CT_SLICK: flow = norm(vec3{-1, lerpM(-.55f, .05f, tp), 0}), lift = .10f + .28f * frontal; break;
        case CT_QUIFF: flow = lerpM(norm(vec3{-.5f, -1, 0}), norm(vec3{lerpM(-1.f, .15f, frontal), .25f, .15f * f.lopsided}), tp), lift = lerpM(.12f, lerpM(.42f, .92f, frontal), tp), length *= lerpM(1.f, .72f + .55f * frontal, tp), fall = lerpM(.05f, -.02f, tp); break;
        case CT_BALDING: flow = norm(vec3{-.45f, -1, 0}); break;
        case CT_PIXIE: flow = lerpM(norm(vec3{.12f, -1, 0}), norm(vec3{.62f, 0, (p.z > part ? 1.f : -1.f) * .7f}), tp), lift = lerpM(.16f, .42f, tp); break;
        case CT_MOHAWK: flow = norm(vec3{-.55f + .5f * frontal, .8f, 0}); break;
        case CT_LONG: case CT_WAVY: case CT_BOB: case CT_SHAG: case CT_DREADS: {
          const float s = p.z > part + rn.r(-.005f, .005f) ? 1.f : -1.f;
          flow = lerpM(norm(vec3{-.42f, -1, .1f * sd}), norm(vec3{-.22f - .35f * frontal, .05f, s}), tp);
          if (cut == CT_BOB && L.fem && frontal > .5f && f.age < .4f && f.freckle == 0 && f.paint > .6f) flow = norm(vec3{1, -.1f, .15f * s}), length = .072f;  // a fringe
          lift = lerpM(.10f, D.lift, tp);
          break;
        }
        default: break;
      }
      if (pulled) flow = norm(projPlane(tie - p, n)), lift = .06f, length = len(tie - p) * 1.12f;
      vec3 d = norm(lerpM(norm(projPlane(flow, n)), n, lift) + vec3{rn.r(-1, 1), rn.r(-1, 1), rn.r(-1, 1)} * D.messy);
      const bool fuzz = cut == CT_AFRO;
      if (fuzz) p += n * (D.cap * lerpM(.72f, 1.08f, smooth(-.02f, .10f, p.y)) * smooth(-.002f, .022f, p.y - hairline(th, L.fem, back)) - .003f);
      if (hat) length *= .8f;
      vec3 pt[20], nn[20];
      const float h = length / (seg - 1), ph = rn.r(0, TAU), hand = rn.f() < .5f ? -1.f : 1.f, jitter = rn.r(.65f, 1.35f);
      vec3 q0 = p + n * .0004f, u{0, 0, 1};
      const float clear0 = D.clear * rn.r(.55f, longish ? 1.f : 1.25f) * (longish ? lerpM(1.f, .66f, tp) : 1);
      int m = 0;
      const float edge_ = (L.fem ? .062f : .074f) + rn.r(-.003f, .007f);
      for (int k = 0; k < seg; k++) {
        const float v = (float)k / (seg - 1);
        vec3 out;
        const float gap = gapAt(q0, &out), need = fuzz ? .0006f : clear0 * smooth(0, .16f, v) + .0012f;
        if (k && gap < need) q0 += out * (need - gap), d = norm(d - out * std::min(0.f, dot(d, out)));
        if (longish && k && q0.x > .020f && q0.y < .062f && fabsf(q0.z) < edge_ && length > .1f) q0.z += sgn(q0.z) * std::min(.010f, edge_ - fabsf(q0.z)), q0.x -= .004f;  // out of the eyes
        if (hat && q0.y > brimY + .004f) q0.y = brimY + .004f;
        vec3 e = q0;
        if (D.curl > 0) {
          const float a = ph + hand * v * D.turns * TAU * jitter, R_ = D.curl * smooth(0, .25f, v) * jitter;
          u = norm(projPlane(u, d));
          e += (u * cosf(a) + cross(d, u) * sinf(a)) * R_;
        }
        if (k == 0) e = p - n * .0012f;
        pt[m] = e;
        nn[m++] = norm(lerpM(out, d, fuzz ? .1f : .05f));
        d = norm(d * stiff + norm(projPlane(flow, out)) * ((1 - stiff) * (longish ? .35f : 1.f)) + vec3{0, -1, 0} * (fall * (longish ? .5f + v : 1)) + (pulled ? norm(tie - q0) * .5f : vec3{0, 0, 0}) + (cut == CT_BOB && q0.y < -.035f ? vec3{0, 0, -.32f * sgn(q0.z)} : vec3{0, 0, 0}));
        q0 += d * h;
      }
      const float tone = (.94f + .10f * sinf(p.z * 210 + p.x * 90 + f.lopsided * 5) * sinf(p.x * 170 - p.y * 60)) * rn.r(.88f, 1.10f);  // neighbours share a shade
      if (cut == CT_DREADS || cut == CT_TWISTS) {
        float r[20];
        for (int k = 0; k < m; k++) r[k] = D.w0 * .5f * (k == 0 ? .7f : k == m - 1 ? .45f : k & 1 ? 1.12f : .9f);
        tube(pt, r, m, q ? cut == CT_TWISTS ? 5 : 6 : 3, shade(tone * 1.1f), at, .5f);
        continue;
      }
      const vec3 c = shade(tone), tips = cut == CT_SPIKES && tp > .5f ? lerpM(f.hair, vec3{.88f, .74f, .42f}, .75f) : c * (longish ? 1.12f : 1.10f);
      const float thick = rn.r(.8f, 1.2f), kind = floorf(rn.f() * 60);
      ribbon(pt, nn, m, D.w0 * wide * thick, D.w1 * wide, c, tips, kind, at, false, .58f);
    }
  if (q && !hat && (longish || cut == CT_PART || cut == CT_SLICK || cut == CT_QUIFF || cut == CT_PIXIE) && cut != CT_DREADS) {  // the first fine hairs, so that the hair does not begin at a line
    const int n = 400;
    for (int i = 0; i < n; i++) {
      const float cc = lerpM(-(float)C_CHEEK - 1, (float)C_CHEEK + 1, (i + rn.f()) / n);
      float r0 = R_BROW, r1 = R_CROWN;
      for (int k = 0; k < 12; k++) {
        const float m = (r0 + r1) * .5f;
        const vec3 p = on(m, cc);
        (p.y > hairline(azimuth(p), L.fem, back) ? r1 : r0) = m;
      }
      vec3 nn;
      int at;
      const vec3 p = on(r1 + rn.r(pulled ? -.70f : -.45f, pulled ? .35f : .55f), cc, &nn, &at);
      const float s = pulled || cut == CT_SLICK || cut == CT_QUIFF ? 0 : p.z > part ? 1.f : -1.f;
      const vec3 d = norm(projPlane(pulled ? tie - p : vec3{-.70f, .95f - 1.5f * smooth(.072f, .045f, p.y), s * .32f}, nn) + vec3{rn.r(-.22f, .22f), rn.r(-.12f, .12f), rn.r(-.3f, .3f)});
      const float l = lerpM(.005f, .024f, rn.f() * rn.f()) + .004f;
      const vec3 a[4] = {p, p + d * (l * .35f) + nn * (pulled ? .0016f : .0006f), p + d * (l * .7f) + nn * (pulled ? .0027f : .0011f), p + d * l + nn * (pulled ? .0032f : .0010f)}, m[4] = {nn, nn, nn, nn};
      const vec3 col = shade(rn.r(.62f, .86f));
      ribbon(a, m, 4, pulled ? .0019f : .0010f, pulled ? .0008f : .0003f, col, col, floorf(rn.f() * 60), at, false, .9f);
    }
  }
  if (pulled) {
    const int crownAt = gid(R_HAIR + 2, C_BACK);
    vec3 a[7];
    float r[7];
    for (int k = 0; k < 7; k++) {  // the band
      const float t = TAU * k / 6;
      a[k] = tie + vec3{.002f, 0, 0} + vec3{0, cosf(t), sinf(t)} * .0125f;
      r[k] = .0034f;
    }
    tube(a, r, 7, 5, L.topT == 6 ? L.trim : L.top * .8f + vec3{.05f, .05f, .05f}, crownAt, 0);
    if (cut == CT_BUN) {
      const vec3 c = tie + vec3{-.026f, .014f, 0};
      const int n = q ? 90 : 26;
      for (int i = 0; i < n; i++) {  // wound round and round
        const float y = lerpM(-1.f, 1.f, (i + .5f) / n), ro = sqrtf(1 - y * y), a0 = rn.r(0, TAU);
        vec3 pt[6], nn[6];
        for (int k = 0; k < 6; k++) {
          const float t = a0 + k * .42f;
          nn[k] = norm(vec3{y * .8f, cosf(t) * ro, sinf(t) * ro} + vec3{0, .1f, 0});
          pt[k] = c + vec3{nn[k].x * .026f, nn[k].y * .031f, nn[k].z * .033f} * rn.r(.96f, 1.04f);
        }
        const vec3 tint = shade(rn.r(.78f, 1.15f));
        ribbon(pt, nn, 6, .013f * wide, .010f * wide, tint, f.hair, floorf(rn.f() * 60), crownAt, false, .9f);
      }
      const uint32_t b = (uint32_t)o.v.size();
      for (int j = 0; j <= 8; j++)
        for (int i = 0; i <= 12; i++) {
          const float e = PI * j / 8, t = TAU * i / 12;
          const vec3 n{cosf(e), sinf(e) * cosf(t), sinf(e) * sinf(t)};
          put(c + vec3{n.x * .023f, n.y * .028f, n.z * .030f}, n, {i * .3f, j * .1f}, f.hair * .6f, 1, M_LOCK, .6f, crownAt);
        }
      for (int j = 0; j < 8; j++)
        for (int i = 0; i < 12; i++) {
          const uint32_t e = b + j * 13 + i;
          tri(e, e + 1, e + 14);
          tri(e, e + 14, e + 13);
        }
    } else {
      const int n = q ? 70 : 18, S_ = q ? 11 : 6;
      for (int i = 0; i < n; i++) {
        const float a0 = rn.r(0, TAU), ro = sqrtf(rn.f());
        const vec3 o0{0, cosf(a0) * ro, sinf(a0) * ro};
        vec3 pt[12], nn[12];
        for (int k = 0; k < S_; k++) {
          const float v = (float)k / (S_ - 1), w = .009f + .020f * sinf(PI * powf(v, .7f) * .9f), l = .185f * rn.r(.98f, 1.02f);
          vec3 c = tie + vec3{-.030f * sinf(std::min(1.f, v * 2.6f) * PI / 2) - .006f * v, .010f * sinf(v * 5) * (v < .4f) - l * v * v * .6f - l * .4f * v, .004f * sinf(v * 4)};
          pt[k] = c + vec3{o0.y * w * (1 - .4f * v), o0.y * w * .5f * (1 - v), o0.z * w} + vec3{.0f, 0, .003f * sinf(v * 9 + a0)};
          nn[k] = norm(vec3{-.5f + o0.y * .8f, o0.y * .3f, o0.z * 1.2f});
        }
        const vec3 tint = shade(rn.r(.76f, 1.12f));
        ribbon(pt, nn, S_, .012f * wide, .005f * wide, tint, f.hair * 1.15f, floorf(rn.f() * 60), crownAt, false, .8f);
      }
    }
  }
}
void BustMaker::beard() {
  if (f.beard < BD_GOATEE) return;
  const int bd = f.beard;
  const bool full = bd == BD_SHORT || bd == BD_FULL || bd == BD_LONG;
  int want = bd == BD_LONG ? 1450 : bd == BD_FULL ? 1700 : bd == BD_SHORT ? 1750 : bd == BD_CIRCLE ? 850 : bd == BD_TACHE ? 420 : 600;
  if (!q) want /= 4;
  static thread_local std::vector<std::pair<int, float>> pool;
  pool.clear();
  double area = 0;
  for (int r = R_NECK; r < R_TIP; r++)
    for (int c = -C_EAR; c < C_EAR; c++) {
      const int ac = c < 0 ? -c - 1 : c;
      const vec3 bp = B.base.p[r][ac];
      float a = beardArea(r, ac + .5f, L, bd, bp);
      if (a < .15f || (r >= R_ML && r <= R_MU && ac < C_PUP)) continue;
      a *= .5f * len(cross(P(r + 1, c + 1) - P(r, c), P(r, c + 1) - P(r + 1, c))) * (bp.y > -.05f && bp.z < .03f ? 1.7f : 1.f);
      area += a;
      pool.push_back({gid(r, c), a});
    }
  if (pool.empty()) return;
  const double each = area / want;
  double carry = 0;
  const float wide = q ? 1 : 2.0f;
  for (auto &w : pool)
    for (carry += w.second; carry > each; carry -= each) {
      const int r0 = w.first / HW, c0 = w.first % HW - C_BACK;
      vec3 n;
      const float dr = rn.f() * .98f, dc = rn.f() * .98f;
      const vec3 p = on(r0 + dr, c0 + dc, &n);
      const float az = fabsf(p.z), sd = p.z < 0 ? -1.f : 1.f, low = smooth(-.060f, -.095f, p.y) * smooth(.050f, .012f, az);
      const bool lip = r0 >= R_LIPT - 1 && az < .034f && p.x > .05f;
      float l = bd == BD_SHORT ? lerpM(.0100f, .0165f, low) : bd == BD_FULL ? lerpM(.012f, .034f, low) : bd == BD_LONG ? lerpM(.016f, .092f, low) : bd == BD_GOATEE ? lerpM(.009f, .030f, low) : lerpM(.009f, .015f, low);
      if (full) l *= lerpM(.45f, 1, smooth(.075f, .055f, az + .02f * smooth(-.04f, .01f, p.y)));
      if (lip) l = (bd == BD_TACHE ? .0165f : bd >= BD_FULL && bd <= BD_LONG ? .0150f : .0115f);
      l *= rn.r(.78f, 1.15f);
      if (lip) l = std::min(l, .0045f + 1.05f * std::max(0.f, p.y + .0560f) + .004f * smooth(.016f, .030f, az));
      vec3 flow = lip ? norm(vec3{.10f, -.62f - .9f * smooth(.020f, .032f, az), sd * lerpM(.35f, 1.15f, smooth(0, .016f, az))}) : norm(vec3{lerpM(.15f, .42f, low), -1, -.10f * sd * low});
      vec3 d = norm(lerpM(norm(projPlane(flow, n)), n, lip ? .22f : .34f) + vec3{rn.r(-1, 1), rn.r(-1, 1), rn.r(-1, 1)} * .20f);
      const int S_ = q ? (l > .04f ? 7 : 4) : 3;
      vec3 pt[7], nn[7], q0 = p - n * .0006f;
      const float ph = rn.r(0, TAU), tw = rn.r(-1, 1) * 4;
      for (int k = 0; k < S_; k++) {
        const float v = (float)k / (S_ - 1);
        pt[k] = q0 + vec3{sinf(ph + tw * v), 0, cosf(ph + tw * v)} * (l * .055f * v);
        nn[k] = norm(n + vec3{.25f, 0, 0} * low);
        d = norm(d + flow * .22f + vec3{0, -.16f, 0} + (low > .5f ? vec3{0, 0, -p.z * 4.f * v} : vec3{0, 0, 0}));
        q0 += d * (l / (S_ - 1));
      }
      vec3 c = lerpM(f.hair, f.hair * vec3{1.10f, .92f, .80f}, .5f) * rn.r(lerpM(.62f, .82f, f.grey), 1.05f);
      if (rn.f() < std::max(0.f, f.grey) * .7f + .06f * sat(f.age)) c = lerpM(c, vec3{.60f, .59f, .58f}, .32f);
      ribbon(pt, nn, S_, (lip ? .0020f : .0025f) * wide, .0008f * wide, c, c * 1.15f, floorf(rn.f() * 60), w.first, false, .55f);
    }
}

// ---- faces in motion ----
struct Mood {  // expression and gestures
  float talk = 0, smile = 0, brow = 0, shut = 0;  // speaking; mouth corners up (or down); brows up (or down); eyes closed
  bool still = false;                              // no blinking, for the unconscious
  int callHand = -1;
};
static vec3 gWatch{0, -1e6f, 0}, gLens{0, -1e6f, 0};  // whom people look at when he is near, and where the picture is taken from
static thread_local bool gUnseen = false;  // set while the dead are built ahead of time: nobody is there to be looked at
static float gLensZoom = 1;
// Keep full detail for anything the camera, puddles or a shadow in either view can show.
struct ActorView {
  Cull view{mat4(), true}, mirror{mat4(), true};
  bool active = false, reflect = false;
  vec3 light;
  void begin(const View &v) {
    const auto cam = R.camera(v);
    view = Cull(cam.VP, true);
    int rc[4];
    const float plane = R.mirrorPlane(v.eye, cam.fwd);
    reflect = !R.lite && R.mirrorRect(cam.VP, v.eye, plane, rc);
    if (reflect) {
      mat4 M;
      M.m[5] = -1;
      M.m[13] = 2 * plane;
      mirror = Cull(R.within(cam.VP * M, rc), true);
    }
    R.environment();  // use this picture's light even on a replay cut or a jump in time
    light = norm(vec3{R.sun.x, std::max(R.sun.y, .055f), R.sun.z});
    if (len(light - R.shSun) <= .0005f) light = R.shSun;
    if (R.sunCol.y <= .002f) light = {};
    active = true;
  }
  // Clip the box swept away from the sun, leaving room for the shadow filter and receiver bias.
  static bool misses(const Cull &cu, vec3 c, vec3 h, vec3 sun) {
    float a = 0, b = 1e9f;
    for (int i = 0; i < cu.n; i++) {
      const vec4 &q = cu.p[i];
      const vec3 n{q.x, q.y, q.z};
      const float d = dot(c, n) + q.w + fabsf(q.x) * h.x + fabsf(q.y) * h.y + fabsf(q.z) * h.z, s = dot(n, sun);
      if (s > 0) b = std::min(b, d / s);
      else if (s < 0) a = std::max(a, d / s);
      else if (d < 0) return true;
      if (b < a) return true;
    }
    return false;
  }
  bool off(const Skel &s, bool head) const {
    vec3 lo = s.j[J_HEAD], hi = lo;
    for (int i = head ? J_NECK : 0; i < (head ? J_HEAD : J_N); ++i) {
      const vec3 p = s.j[i];
      lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
      hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
    // .62 m beyond every joint covers clothes, hair and bags. The far moving map spans 350 m.
    const float pad = .62f + (light.y > 0 ? .25f + 700.f / R.SM : 0);
    const vec3 c = (lo + hi) * .5f, h = (hi - lo) * .5f + vec3{pad, pad, pad};
    auto gone = [&](vec3 d) { return misses(view, c, h, d) && (!reflect || misses(mirror, c, h, d)); };
    return gone(light) && (!light.y || len(R.cs[2].sun - light) < 1e-6f || gone(R.cs[2].sun));
  }
};
static ActorView gActorView;
static bool gFacesNow = false;  // wait for every face at once, for single pictures
struct Shelf {                  // heads that were in use lately, close ones and those for the middle distance
  struct Slot {
    Bust b;
    int used = 0;
    Look look;
    std::atomic<int> state{0};  // 0 finished, 1 waits for a helper, 2 a helper is at it
    bool ready() const { return !state.load(std::memory_order_acquire); }
    void make() {
      b.f = whoIs(look);
      BustMaker(b, look, b.q).make();
      b.split();
    }
  };
  std::vector<std::unique_ptr<Slot>> s[2];
  Slot scratch;  // A full shelf must not evict an instance still queued for this frame.
  const Mesh *world = nullptr;
  int clock = 0;
  static uint32_t keyOf(const Look &L, int q) {
    uint32_t key = faceMix(faceMix(faceMix(faceHash(L), (uint32_t)L.hatT), (uint32_t)(q * 7 + L.cut * 31 + L.mane * 131)), L.eyes);
    for (float x : {L.top.x, L.top.y, L.trim.x}) key = faceMix(key, (uint32_t)(x * 255));
    return key;
  }
  // Two helpers that stay: starting a thread for every head would cost the picture as much as a small head does.
  std::mutex guard;
  std::condition_variable news;
  std::vector<Slot *> order;  // asked for and not begun
  std::vector<std::thread> crew;
  bool quit = false;
  void open() {
    while (crew.size() < 2) crew.emplace_back([this] {
        std::unique_lock<std::mutex> l(guard);
        for (;;) {
          news.wait(l, [&] { return quit || !order.empty(); });
          if (quit) return;
          Slot *p = order.front();
          order.erase(order.begin());
          p->state = 2;
          l.unlock();
          p->make();
          l.lock();
          p->state.store(0, std::memory_order_release);
          news.notify_all();
        }
      });
  }
  void ask(Slot *p) {
    open();
    {
      std::lock_guard<std::mutex> l(guard);
      p->state = 1;
      order.push_back(p);
    }
    news.notify_all();
  }
  void wait(Slot *p) {  // whoever cannot do without it makes it himself, unless a helper has begun
    std::unique_lock<std::mutex> l(guard);
    if (p->state == 1) {
      order.erase(std::find(order.begin(), order.end(), p));
      l.unlock();
      p->make();
      p->state = 0;
    } else
      news.wait(l, [&] { return p->ready(); });
  }
  ~Shelf() {
    {
      std::lock_guard<std::mutex> l(guard);
      quit = true;
    }
    news.notify_all();
    for (auto &t : crew) t.join();
  }
  // The head if it is there. Otherwise a helper starts on it, unless all places are taken by people still in view or so many already wait for the helpers.
  const Bust *find(const Look &L, int q, bool now, int most = 2) {
    const uint32_t key = keyOf(L, q);
    Slot *old = nullptr;
    int busy = 0;
    for (auto &p : s[q]) {
      if (p->b.key == key && p->b.q == q) {
        p->used = clock;
        if (now && !p->ready()) wait(p.get());
        return p->ready() ? &p->b : nullptr;
      }
      if (!p->ready()) busy++;
      else if (!old || p->used < old->used) old = p.get();
    }
    if (!now && busy >= most) return nullptr;
    if (s[q].size() < (q ? 16u : 128u)) {
      s[q].push_back(std::make_unique<Slot>());
      old = s[q].back().get();
    } else if (!old || old->used == clock || (!now && old->used > clock - 3)) {
      if (!now) return nullptr;
      old = &scratch;
    }
    Bust &b = old->b;
    b.cached = !q && old != &scratch;
    b.v.clear();
    b.i.clear();
    b.at.clear();
    b.key = key;
    b.q = q;
    old->used = clock;
    old->look = L;
    if (now) old->make();
    else ask(old);
    return now ? &b : nullptr;
  }
};
static Shelf gShelf;
static const Bust &bustOf(const Look &L, int q) {
  if (q)
    if (const Bust *b = gShelf.find(L, 1, gFacesNow)) return *b;
  return *gShelf.find(L, 0, true);
}
static void expectFace(const Look &L, int q, int most = 2) {  // somebody is coming nearer
  if (!gFacesNow) gShelf.find(L, q, false, most);
}
static float hash1(float x) { return fabsf(fmodf(sinf(x * 12.9898f) * 43758.547f, 1.f)); }
// Only the render thread touches a rigid head's GL data, in the same order as the bodies.
static void placeHead(const Bust &b, const mat4 &X) {
  if (!b.still.i.empty()) {
    b.fixed.commit(b.still);
    b.still = {};
  }
  R.inst(&b.fixed, X);
}
static void drawBust(MB &m, const Bust &b, const mat4 &X, const mat4 &XN, const Mood &md, int seed, mat4 *later) {
  static thread_local std::vector<vec3> D;
  static thread_local std::vector<uint8_t> hot;
  const FaceBasis &B = faces();
  const float t = (md.still ? 0 : gTime) + seed * 1.37f;  // a face that keeps still may be made by a helper, and looks the same whenever it is made
  // blinks come every few seconds, sometimes in pairs
  float shut = md.shut;
  if (!md.still) {
    const float per = 3.1f + 1.9f * hash1((float)seed), n = floorf(t / per), at = hash1(n + seed) * (per - 1), x = t - n * per - at;
    auto lidAt = [](float x) { return x < 0 || x > .26f ? 0.f : smooth(0, .07f, x) * smooth(.26f, .10f, x); };
    shut = std::max(shut, std::max(lidAt(x), hash1(n * 3.1f + seed) > .8f ? lidAt(x - .34f) : 0.f));
  }
  const float w = md.talk * (.55f + .45f * sinf(t * 2.3f));
  float jaw = b.q ? sat(w * (.45f + .30f * sinf(t * 11.3f) + .25f * sinf(t * 17.9f + 1)) * 1.3f) : 0;
  const float smile = md.smile * (md.smile > 0 ? sat(1.25f - .6f * b.f.mood) : 1.f) + md.talk * .15f * sinf(t * 1.7f), brow = md.brow + md.talk * .45f * sat(sinf(t * 1.9f + 2)) + .12f * sinf(t * .31f);
  if (b.q) jaw = std::max(jaw, b.f.part * (md.brow < -.3f ? .3f : 1.f));
  auto &o = *m.out;
  const uint32_t base = (uint32_t)o.v.size();
  const bool use = b.cached && (later || gShelf.world == &o);
  if (use) {
    if (later) *later = X;
    else placeHead(b, X);
  }
  const size_t count = use ? b.bend.size() : b.v.size();
  o.v.resize(base + count);
  Vtx *d = o.v.data() + base;
  if (b.q) {
    D.assign(HR * HW, vec3{0, 0, 0});
    const float a = jaw * .17f, ca = cosf(a) - 1, sa = sinf(a);
    for (int r = 0; r < R_HAIR; r++)
      for (int c = -C_BACK; c <= C_BACK; c++) {
        const int k = gid(r, c), ac = abs(c);
        const vec3 p = b.grid[k];
        vec3 e = B.smile.p[r][ac] * smile + B.brow.p[r][ac] * brow;
        if (c < 0) e.z = -e.z;
        if (jaw > 0 && B.jaw[r][ac] > 0) {
          const float x = p.x + .004f, y = p.y + .012f;
          e += vec3{x * ca + y * sa, y * ca - x * sa, 0} * B.jaw[r][ac];
        }
        D[k] = e;
      }
    if (shut > 0)
      for (int c = -C_OUT - 2; c <= C_OUT + 2; c++) {
        const int ac = abs(c);
        if (ac < C_IN) continue;
        const int cc = c < 0 ? -std::min(ac, (int)C_OUT) : std::min(ac, (int)C_OUT);
        const vec3 e = b.eye[c > 0], lo = b.grid[gid(R_LL, cc)], up = b.grid[gid(R_UL, cc)];
        for (int r = R_ULI; r <= R_FOLD; r++) {
          const float g = shut * (r <= R_UL ? 1.f : 1 - (float)(r - R_UL) / (R_FOLD + 1 - R_UL)) * (ac > C_OUT ? .35f : 1.f);
          const vec3 p = b.grid[gid(r, c)];
          vec3 q = p + (lo + vec3{0, .0006f, 0} - up) * g;
          const float l = len(q - e), want = std::max(len(p - e), Sculpt::BALL + .0012f);
          if (ac <= C_OUT) q = e + (q - e) * (lerpM(l, std::max(l, want), 1.f) / l);
          D[gid(r, c)] += q - p;
        }
        D[gid(R_LL, cc)].y += .0006f * shut;
      }
  }
  for (size_t i = 0; i < count; i++) {
    const size_t j = use ? b.bend[i] : i;
    d[i] = b.v[j];
    const int k = b.at[j];
    const vec3 p = b.q ? b.v[j].p + D[k] : b.v[j].p;
    // hair on the head hangs from the head, skin and beard bend with the neck
    const float w = b.neck[k];
    d[i].p = w > 0 ? lerpM(xform(X, p), xform(XN, p), w) : xform(X, p);
    d[i].n = w > .5f ? xdir(XN, b.v[j].n) : xdir(X, b.v[j].n);
  }
  const auto &index = use ? b.bendI : b.i;
  const size_t k0 = o.i.size();
  o.i.resize(k0 + index.size());
  for (size_t i = 0; i < index.size(); i++) o.i[k0 + i] = base + index[i];
  // eyes: the part of each ball that shows between the lids. They wander, and settle on whoever comes near.
  const vec3 ex{X.m[0], X.m[1], X.m[2]}, ey{X.m[4], X.m[5], X.m[6]}, ez{X.m[8], X.m[9], X.m[10]};
  const float sc = std::max(1e-3f, len(ex));
  vec3 look{1, 0, 0};
  {
    const float n = floorf(t / 1.7f), k = smooth(0, .06f, t / 1.7f - n), h0 = hash1(n + seed * 3.7f), h1 = hash1(n + 1 + seed * 3.7f);
    auto dart = [](float h) { return h < .45f ? vec3{1, -.03f, 0} : vec3{1, -.10f + .16f * hash1(h * 91), .55f * (hash1(h * 37) - .5f)}; };
    look = norm(lerpM(dart(h0), dart(h1), k));
    const vec3 w0 = (gUnseen ? vec3{0, -1e6f, 0} : gWatch) - xform(X, {.07f, .015f, 0});
    if (float l = len(w0); l < 3.6f && l > .3f) {
      const vec3 q{dot(w0, ex), dot(w0, ey), dot(w0, ez)}, a = norm(q);
      const float on = smooth(3.6f, 2.8f, l) * smooth(.70f, .82f, a.x) * (hash1(floorf(t / 4.3f) + seed) < .8f);
      look = norm(lerpM(look, a, on));
    }
    if (md.still) look = {1, 0, 0};
  }
  const vec3 look0 = look;
  for (int sd = 0; sd < 2; sd++) {
    const float out_ = .055f * (sd ? 1.f : -1.f);
    const vec3 look = norm(look0 + vec3{-look0.z, 0, look0.x} * out_), gu = norm(projPlane({0, 1, 0}, look)), gr = cross(look, gu);
    const int nu = b.q ? 14 : 5, nv = b.q ? 10 : 3;
    const uint32_t e0 = (uint32_t)o.v.size();
    const vec3 e = b.eye[sd];
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        const float s = lerpM(-.30f, 1.26f, (float)j / nv), tq = (float)i / nu, c = lerpM((float)C_IN - .9f, (float)C_OUT + .4f, tq) * (sd ? 1.f : -1.f);
        auto edge = [&](int r) {
          const int c0 = std::max(-C_OUT, std::min(C_OUT - 1, (int)floorf(c))), k = gid(r, c0);
          const float x = c - c0;
          vec3 p = lerpM(b.grid[k], b.grid[k + 1], x);
          if (b.q) p += lerpM(D[k], D[k + 1], x);
          return p;
        };
        vec3 lo = edge(R_LL), hi = edge(R_UL), p = lo + (hi - lo) * s - e, dq = norm(vec3{std::max(p.x, .0020f), p.y, p.z});
        Vtx x;
        x.p = xform(X, e + dq * Sculpt::BALL);
        x.n = xdir(X, dq);
        x.uv = {dot(dq, gr), dot(dq, gu)};
        x.c[0] = MB::b8(b.f.iris.x);
        x.c[1] = MB::b8(b.f.iris.y);
        x.c[2] = MB::b8(b.f.iris.z);
        const float ao = smooth(1.02f, .50f, s) * .70f + .30f;
        x.c[3] = MB::b8(ao * smooth(-.15f, .15f, s) * smooth(.02f, .20f, tq) * smooth(1.0f, .86f, tq));
        x.m[0] = M_EYE;
        x.m[1] = 40;
        x.m[2] = 0;
        x.m[3] = (uint8_t)(255 * sat(.35f + .4f * b.f.age));
        o.v.push_back(x);
      }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        const uint32_t k = e0 + j * (nu + 1) + i;
        m.tri(k, k + 1, k + nu + 2);
        m.tri(k, k + nu + 2, k + nu + 1);
      }
  }
  if (b.q) {  // the inside of the mouth, and the upper teeth behind parted lips
    const uint32_t e0 = (uint32_t)o.v.size();
    auto add = [&](vec3 p, vec3 c, float rough, Mat mt = M_SKIN, vec3 nn = {1, 0, 0}) {
      Vtx x{};
      x.p = xform(X, p);
      x.n = norm(xdir(X, nn));
      x.uv = {p.y * 8 + p.x * 5, p.z * 8};
      x.c[0] = MB::b8(c.x);
      x.c[1] = MB::b8(c.y);
      x.c[2] = MB::b8(c.z);
      x.c[3] = 0;
      x.m[0] = mt;
      x.m[1] = MB::b8(rough);
      o.v.push_back(x);
    };
    const int n = 2 * C_PUP;
    for (int c = -C_PUP; c <= C_PUP; c++) {
      const vec3 lo = b.grid[gid(R_MLI, c)] + D[gid(R_MLI, c)], hi = b.grid[gid(R_MUI, c)] + D[gid(R_MUI, c)];
      const float mid = 1 - powf(fabsf((float)c / C_PUP), 3), in = .016f * mid + .0016f, tuck = .0009f;
      const vec3 wet = b.f.lip * .60f;
      add(lo + vec3{-tuck, 0, 0}, wet, .4f);
      add(lerpM(lo, hi, .4f) - vec3{in, 0, 0}, lerpM(wet * .8f, vec3{.17f, .052f, .046f}, mid), .5f);
      add(hi - vec3{in, -.002f, 0}, lerpM(wet * .7f, vec3{.11f, .032f, .028f}, mid), .6f);
      add(hi - vec3{tuck, 0, 0}, wet * .7f, .5f);
    }
    for (int c = 0; c < n; c++) {
      const uint32_t k = e0 + c * 4;
      for (int j = 0; j < 3; j++) {
        m.tri(k + j, k + j + 4, k + j + 5);
        m.tri(k + j, k + j + 5, k + j + 1);
      }
    }
    if (jaw > .04f) {
      const vec3 mid = b.grid[gid(R_MUI, 0)] + D[gid(R_MUI, 0)], cl = b.grid[gid(R_MUI, -C_PUP)] + D[gid(R_MUI, -C_PUP)], cr = b.grid[gid(R_MUI, C_PUP)] + D[gid(R_MUI, C_PUP)];
      static const float Wd[] = {.0086f, .0067f, .0077f, .0070f}, Dn[] = {0, .0007f, .0002f, .0009f};  // incisors, canine, the first behind it
      for (int sd = -1; sd <= 1; sd += 2) {
        float z0 = 0;
        const float yc = (sd < 0 ? cl : cr).y - mid.y;
        for (int t_ = 0; t_ < 4; t_++) {
          const float zc = z0 + Wd[t_] * .5f;
          z0 += Wd[t_];
          const uint32_t k0_ = (uint32_t)o.v.size();
          for (int i = 0; i < 4; i++)
            for (int k = 0; k < 5; k++) {
              const float u = k * .5f - 1, v = i / 3.f, z = zc + u * Wd[t_] * .497f, side = smooth(.004f, .024f, z), up_ = yc * sat(z / .027f) * sat(z / .027f);
              const float y1 = mid.y + up_ - .0050f + Dn[t_] + .0009f * u * u * u * u + (t_ == 2 ? .0007f * fabsf(u) : 0.f), y0 = mid.y + up_ + .0030f;
              const vec3 p{mid.x - .0040f - 21 * z * z + .0008f * (1 - u * u) - .0006f * v * v, lerpM(y0, y1, v), sd * z};
              add(p, vec3{.60f, .565f, .505f} * (lerpM(.62f, 1.f, v) * lerpM(1.f, .34f, side) * (1 - .22f * u * u * u * u)), .22f, M_PLAIN, vec3{1, -.10f + .15f * (1 - v), sd * (z * 30 + u * .42f)});
            }
          for (int i = 0; i < 3; i++)
            for (int k = 0; k < 4; k++) {
              const uint32_t e = k0_ + i * 5 + k;
              m.tri(e, e + 1, e + 6);
              m.tri(e, e + 6, e + 5);
            }
        }
      }
    }
  }
}

// ---- hands ----
// Modelled like the heads, as a distance field: the bones of the palm, three joints to a finger, the ball of the thumb, tendons and knuckles, melted together
// where skin joins them. The surface is taken off once on a fine lattice. Left hand, wrist at the origin: x along the fingers, y off the back, z on the thumb side.
struct HandSculpt {
  struct Bone {
    vec3 a, b;
    float ra, rb;
    int part;
  };  // part: 0 the palm, 1..5 a finger or the thumb
  std::vector<Bone> bone;
  vec3 nail[5], nailD[5], nailN[5];
  float nailR[5];
  explicit HandSculpt(int grip) {
    for (int i = 0; i < 4; i++) {
      static const float Ln[] = {.070f, .078f, .072f, .057f}, R0[] = {.0094f, .0097f, .0092f, .0080f};
      const float z = .0300f - .0198f * i, r = R0[i];
      const vec3 knuckle{.082f - .0022f * fabsf(i - 1.f) * (i > 1 ? 2.2f : 1), .0010f - .0012f * fabsf(i - 1.2f), z};
      bone.push_back({{.004f, .0005f, z * .42f}, knuckle, .0128f, .0112f, 0});
      bone.push_back({knuckle + vec3{-.002f, .0030f, 0}, knuckle + vec3{.003f, .0026f, 0}, .0088f, .0086f, 0});
      bone.push_back({{.010f, .0066f, z * .42f}, knuckle + vec3{-.006f, .0066f, 0}, .0050f, .0046f, 0});
      // On a call the last two fingers lie across the back of the case.
      // Let the fingertips hook around it, leaving the earpiece exposed.
      const bool call = grip == 2;
      float A = call ? .16f - .05f * i : grip ? 1.0f : .22f + .06f * i;
      const float turn[] = {call ? .42f - .075f * i : grip ? 1.25f : .36f, call ? .55f : grip ? .5f : .20f}, part[] = {.46f, .29f, .25f};
      vec3 c = knuckle;
      for (int k = 0; k < 3; k++) {
        const vec3 d = norm(vec3{cosf(A), -sinf(A), (1.5f - i) * (grip ? -.02f : .055f)}), e = c + d * (Ln[i] * part[k] * (k == 0 ? 1.10f : 1));
        const float ra = r * (k == 0 ? 1.06f : k == 1 ? .98f : .92f), rb = r * (k == 0 ? .96f : k == 1 ? .91f : .80f);
        bone.push_back({c, e, ra, rb, i + 1});
        if (k == 2) {
          const vec3 n = norm(vec3{sinf(A), cosf(A), 0});
          nail[i] = lerpM(c, e, .80f) + n * (rb * 1.02f), nailD[i] = d, nailN[i] = n, nailR[i] = r * .80f;
        }
        c = e;
        if (k < 2) A += turn[k];
      }
    }
    // the ball of the thumb, the thumb, the heel of the hand
    const vec3 t0{.014f, -.007f, .017f}, d0 = grip == 2 ? norm(vec3{.70f, -.14f, .70f}) : grip ? norm(vec3{.62f, -.62f, .48f}) : norm(vec3{.74f, -.36f, .60f}), t1 = t0 + d0 * .038f, d1 = grip == 2 ? norm(vec3{.91f, -.43f, -.02f}) : grip ? norm(vec3{.74f, -.62f, -.12f}) : norm(vec3{.90f, -.28f, .34f}),
               t2 = t1 + d1 * .031f, d2 = grip == 2 ? norm(vec3{.90f, -.41f, -.24f}) : grip ? norm(vec3{.72f, -.50f, -.42f}) : norm(vec3{.97f, -.20f, .16f}), t3 = t2 + d2 * .021f;
    bone.push_back({t0, t1, .0150f, .0118f, 0});
    bone.push_back({t1, t2, .0108f, .0098f, 5});
    bone.push_back({t2, t3, .0104f, .0084f, 5});
    {
      const vec3 side = norm(cross(d2, vec3{0, 1, 0})), n = norm(cross(side, d2) + side * .55f);
      nail[4] = lerpM(t2, t3, .72f) + n * .0090f, nailD[4] = d2, nailN[4] = n, nailR[4] = .0084f;
    }
    bone.push_back({{.010f, -.0050f, -.0140f}, {.060f, -.0050f, -.0270f}, .0135f, .0108f, 0});
    bone.push_back({{.030f, -.0020f, .0060f}, {.066f, -.0010f, .0120f}, .0120f, .0120f, 0});
    bone.push_back({{.030f, -.0020f, -.0100f}, {.066f, -.0010f, -.0120f}, .0120f, .0120f, 0});
  }
  float operator()(vec3 p) const {
    // the wrist is flat
    float palm = Sculpt::ell({0, p.y, p.z}, {0, 0, 0}, {1, .0180f + .02f * std::max(0.f, -p.x - .02f), .0262f + .05f * std::max(0.f, -p.x - .02f)});
    palm = std::max(palm, p.x - .012f);
    float f[6] = {1, 1, 1, 1, 1, 1};
    for (const Bone &b : bone) {
      const float d = Sculpt::cone(p, b.a, b.b, b.ra, b.rb);
      if (b.part == 0) palm = Sculpt::join(palm, d, .012f);
      else f[b.part] = f[b.part] > .9f ? d : Sculpt::join(f[b.part], d, .0040f);
    }
    float d = 1;
    for (int k = 1; k < 5; k++) d = Sculpt::join(d, f[k], .0022f);
    d = Sculpt::join(d, palm, .0100f);
    d = Sculpt::join(d, f[5], d < .02f ? .0080f : .001f);
    return d;
  }
};
static void netHand(Mesh &o, const HandSculpt &f, vec3 lo, vec3 hi, float h) {
  const int nx = (int)((hi.x - lo.x) / h) + 2, ny = (int)((hi.y - lo.y) / h) + 2, nz = (int)((hi.z - lo.z) / h) + 2;
  std::vector<float> d(nx * ny * nz);
  std::vector<int> id(nx * ny * nz, -1);
  auto K = [&](int x, int y, int z) { return (x * ny + y) * nz + z; };
  auto at = [&](float x, float y, float z) { return lo + vec3{x, y, z} * h; };
  for (int x = 0; x < nx; x++)
    for (int y = 0; y < ny; y++)
      for (int z = 0; z < nz;) {
        const float v = f(at((float)x, (float)y, (float)z));
        const int skip = std::max(1, (int)(fabsf(v) / h * .7f) - 1);  // far from the skin one value does for a whole stretch
        for (int k = 0; k < skip && z < nz; k++) d[K(x, y, z++)] = v;
      }
  for (int x = 0; x + 1 < nx; x++)
    for (int y = 0; y + 1 < ny; y++)
      for (int z = 0; z + 1 < nz; z++) {
        vec3 s{0, 0, 0};
        int n = 0;
        for (int e = 0; e < 12; e++) {
          static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
          const int a = E[e][0], b = E[e][1];
          const float va = d[K(x + (a & 1), y + (a >> 1 & 1), z + (a >> 2))], vb = d[K(x + (b & 1), y + (b >> 1 & 1), z + (b >> 2))];
          if ((va < 0) == (vb < 0)) continue;
          const float t = va / (va - vb);
          s += lerpM(vec3{(float)(a & 1), (float)(a >> 1 & 1), (float)(a >> 2)}, vec3{(float)(b & 1), (float)(b >> 1 & 1), (float)(b >> 2)}, t);
          n++;
        }
        if (!n) continue;
        vec3 p = at((float)x, (float)y, (float)z) + s * (h / n), g;
        for (int k = 0; k < 2; k++) {
          const float e = .0005f, v = f(p);
          g = norm(vec3{f(p + vec3{e, 0, 0}) - v, f(p + vec3{0, e, 0}) - v, f(p + vec3{0, 0, e}) - v});
          p -= g * v;
        }
        // creases are darker, and the nails are nails
        float shade = lerpM(.66f, 1.f, sat((f(p + g * .006f)) / .006f)) * (g.y < -.5f ? 1.05f : 1);
        for (const HandSculpt::Bone &bn : f.bone)  // folds over the joints, and the pads between them
          if (bn.part) {
            const vec3 d = norm(bn.b - bn.a), q = p - bn.a;
            const float x = dot(q, d);
            if (len(q) < bn.ra * 1.7f) shade *= 1 - (g.y > 0 ? .20f : .30f) * (expf(-x * x / (.0011f * .0011f)) + (g.y > 0 ? .55f * (expf(-(x - .0032f) * (x - .0032f) / 8e-7f) + expf(-(x + .0032f) * (x + .0032f) / 8e-7f)) : 0.f));
          }
        int sl = C_SKIN;
        for (int k = 0; k < 5; k++) {
          const vec3 q = p - f.nail[k];
          const float u = dot(q, f.nailD[k]) / (f.nailR[k] * 1.05f), w = dot(q, cross(f.nailD[k], f.nailN[k])) / (f.nailR[k] * .86f), r = u * u * u * u + w * w * w * w;
          if (dot(g, f.nailN[k]) > .25f && len(q) < .012f) {
            if (r < 1) sl = C_TIP, p += f.nailN[k] * .0002f, g = norm(g + f.nailD[k] * .15f);
            else if (r < 2.4f) shade *= .82f;
          }
        }
        id[K(x, y, z)] = (int)o.v.size();
        MB b(&o);
        b.st = S(slot(sl, shade));
        b.vert(p, g, {p.x * 8, p.z * 8});
      }
  for (int x = 1; x + 1 < nx; x++)
    for (int y = 1; y + 1 < ny; y++)
      for (int z = 1; z + 1 < nz; z++) {
        const bool in = d[K(x, y, z)] < 0;
        auto quad = [&](int a, int b, int c, int e) {
          if (a < 0 || b < 0 || c < 0 || e < 0) return;
          for (int k : {a, b, c, a, c, e}) o.i.push_back((uint32_t)k);
        };
        if (in != (d[K(x + 1, y, z)] < 0)) quad(id[K(x, y - 1, z - 1)], id[K(x, y, z - 1)], id[K(x, y, z)], id[K(x, y - 1, z)]);
        if (in != (d[K(x, y + 1, z)] < 0)) quad(id[K(x - 1, y, z - 1)], id[K(x, y, z - 1)], id[K(x, y, z)], id[K(x - 1, y, z)]);
        if (in != (d[K(x, y, z + 1)] < 0)) quad(id[K(x - 1, y - 1, z)], id[K(x, y - 1, z)], id[K(x, y, z)], id[K(x - 1, y, z)]);
      }
}

static void netHand(Mesh &o, int grip, float h) {
  netHand(o, HandSculpt(grip), {-.012f, grip ? -.082f : -.092f, -.052f}, {grip == 1 ? .118f : .168f, .024f, .080f}, h);
}

// Four numbers at a time.
#if defined(__SSE2__)
#define ALWAYS inline __attribute__((always_inline))
struct Four {
  __m128 v;
  ALWAYS Four(float f) : v(_mm_set1_ps(f)) {}
  ALWAYS Four(__m128 q) : v(q) {}
  ALWAYS explicit Four(const float *p) : v(_mm_loadu_ps(p)) {}
  ALWAYS void to(float *p) const { _mm_storeu_ps(p, v); }
};
#undef ALWAYS
static inline Four operator+(Four a, Four b) { return _mm_add_ps(a.v, b.v); }
static inline Four operator-(Four a, Four b) { return _mm_sub_ps(a.v, b.v); }
static inline Four operator*(Four a, Four b) { return _mm_mul_ps(a.v, b.v); }
static inline Four operator/(Four a, Four b) { return _mm_div_ps(a.v, b.v); }
static inline Four least(Four a, Four b) { return _mm_min_ps(a.v, b.v); }
static inline Four most(Four a, Four b) { return _mm_max_ps(a.v, b.v); }
static inline Four rootOf(Four a) { return _mm_sqrt_ps(a.v); }
static inline bool anyBelow(Four a, Four b) { return _mm_movemask_ps(_mm_cmplt_ps(a.v, b.v)); }
static inline Four below(Four a, Four b, Four yes, Four no) {  // a < b ? yes : no
  const __m128 m = _mm_cmplt_ps(a.v, b.v);
  return _mm_or_ps(_mm_and_ps(m, yes.v), _mm_andnot_ps(m, no.v));
}
#else
struct Four {
  float v[4];
  Four() {}
  Four(float f) : v{f, f, f, f} {}
  explicit Four(const float *p) : v{p[0], p[1], p[2], p[3]} {}
  void to(float *p) const { memcpy(p, v, sizeof v); }
};
template <class F>
static inline Four eachOf(F &&f) {
  Four r;
  for (int i = 0; i < 4; i++) r.v[i] = f(i);
  return r;
}
static inline Four operator+(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] + b.v[i]; }); }
static inline Four operator-(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] - b.v[i]; }); }
static inline Four operator*(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] * b.v[i]; }); }
static inline Four operator/(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] / b.v[i]; }); }
static inline Four least(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] < b.v[i] ? a.v[i] : b.v[i]; }); }
static inline Four most(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] > b.v[i] ? a.v[i] : b.v[i]; }); }
static inline Four rootOf(const Four &a) { return eachOf([&](int i) { return sqrtf(a.v[i]); }); }
static inline bool anyBelow(const Four &a, const Four &b) { return a.v[0] < b.v[0] || a.v[1] < b.v[1] || a.v[2] < b.v[2] || a.v[3] < b.v[3]; }
static inline Four below(const Four &a, const Four &b, const Four &yes, const Four &no) { return eachOf([&](int i) { return a.v[i] < b.v[i] ? yes.v[i] : no.v[i]; }); }
#endif

// ---- skinning ----
struct Sec {
  vec3 c, a, b;
  float f = 1, k = 1;
  vec3 col;
  Mat mat = M_CLOTH;
  float sq = 0, fold = .22f, two = 0, rear = 0;
};             // cross-section: a = half width, b = half depth, f and k scale the front and back halves, sq squares off the front, fold: how the cloth gathers;
               // two and rear: a pair of swellings in front and behind
struct Skin {  // lofted cloth and limbs, plus trim laid on the last tube
  MB *mb = nullptr;
  int n = 0, sg = 0, lap = 0;
  int fine = 1, fab = -1;  // rows laid between two sections, and the kind of cloth (-1: the plain one, for figures farther off)
  float seed = 0;
  struct Arm {
    vec3 p[4];
    float r[4];
    float at[3][4]{}, axis[3][4]{}, per2[4]{}, r0[4]{}, dr[4]{};  // the three pieces side by side: start, way, one over its square, radius and how that grows
  } arm[2];          // the sleeves as the trunk sees them: from inside the chest over the shoulder to the elbow
  struct Disc {
    vec3 c, n, a, b;        // middle and axis; a and b: half the width and the depth, over their squares
    float a2, b2[2], fk[2];  // one over the squares of both, and over f and k: in front, behind
  } trunk[40];      // and the trunk as the sleeves see it
  mutable int disc = 0;  // where the last question about it was
  vec3 box0[2], box1[2];         // room around each sleeve
  int trunks = 0, joins = 0, side = 0;  // joins: 1 this tube is the trunk, 2 it is the sleeve of that side
  float gather = 1;  // how much the cloth of a limb is gathered
  float elbow = 0;   // how far it narrows into a sharp bend
  int upper = 0;     // how many sections belong to the upper arm
  float level0 = .10f, level1 = .45f, sink = .0030f;  // where folds level out towards the join, and how far the covered one lies below
  float dive0 = -1.02f, dive1 = -.46f;  // how deep under the other each of the two still follows the common surface
  float weld = .05f;                    // how generously the cloth runs from one into the other
  bool rooted = false, keep = false, stitch = false, bent = false;  // bent: a limb with a sharp bend
  vec3 root{0, 0, 0};
  enum { ROWS = 72, SEGS = 49 };
  vec3 P[ROWS * SEGS], N[ROWS * SEGS], TP[ROWS * SEGS], TN[ROWS * SEGS], la[2], ld[2];  // TP, TN: the trunk as it was before the sleeves joined it, to lay things on
  int tn = 0, tw = 0;
  float run[72];
  int sub_ = 1;
  float lr = 0, ll = 0;  // the first lap rows of a tube are kept off the thighs: start, direction, radius and length of each
  // Every section with the same segment count shares the outline and the front and back shaping weights.
  struct RingShape {
    vec2 round[SEGS];
    float x[SEGS + 3], y[SEGS + 3], sx[SEGS + 3], sy[SEGS + 3], front[SEGS + 3], back[SEGS + 3];  // round, and squared off in front
    float sin_[3][SEGS + 3], cos_[3][SEGS + 3];  // of one, two and three times the angle
  };
  static const RingShape &shape(int seg) {
    struct Shapes {
      RingShape ring[SEGS];
      Shapes() {
        auto g = [](float d, float w) { return expf(-d * d / (w * w)); };
        for (int n = 1; n < SEGS; n++) {
          RingShape &r = ring[n];
          for (int i = 0; i <= n; i++) {
            const float a = TAU * (i % n) / n, c = cosf(a), t = sinf(a);
            r.round[i] = {sgn(c) * fabsf(c) + 1e-6f, sgn(t) * fabsf(t)};
            r.x[i] = r.sx[i] = r.round[i].x, r.y[i] = r.sy[i] = r.round[i].y;
            if (r.y[i] > 0) r.sx[i] = sgn(c) * powf(fabsf(c), .58f) + 1e-6f, r.sy[i] = sgn(t) * powf(fabsf(t), .58f);
            for (int k = 0; k < 3; k++) r.sin_[k][i] = sinf(a * (k + 1)), r.cos_[k][i] = cosf(a * (k + 1));
            r.front[i] = g(a - PI / 2 - .47f, .34f) + g(a - PI / 2 + .47f, .34f);
            r.back[i] = g(a - PI * 1.5f - .50f, .42f) + g(a - PI * 1.5f + .50f, .42f);
          }
        }
      }
    };
    static const Shapes shapes;
    return shapes.ring[seg];
  }
  static Vtx skinVertex(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt) {
    return {p, nn, uv, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), 255}, {mt, mt == M_SKIN ? (uint8_t)140 : (uint8_t)235, 0, 0}};
  }
  Vtx clothVertex(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt, float fold) const {
    if (mt != M_CLOTH || fab < 0) return skinVertex(p, nn, uv, c, mt);
    return {p, nn, uv, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), MB::b8(fold)}, {M_GARB, 235, 0, (uint8_t)(fab * 16 + 8)}};
  }
  uint32_t put(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt) {
    mb->out->v.push_back(clothVertex(p, nn, uv, c, mt, .15f));
    return (uint32_t)mb->out->v.size() - 1;
  }
  // Sections filled in between the given ones along smooth curves that never overshoot.
  static void between(const Sec *s, int n, int sub, Sec *o) {
    static_assert(offsetof(Sec, k) == 10 * sizeof(float), "c, a, b, f, k lie in a row");
    enum { F = 11 };
    float h[ROWS], m[ROWS][F];
    auto val = [&](int j) { return &s[j].c.x; };
    for (int j = 0; j + 1 < n; j++) h[j] = len(s[j + 1].c - s[j].c) + .7f * len(s[j + 1].a - s[j].a) + 1e-4f;
    for (int q = 0; q < F; q++)
      for (int j = 0; j < n; j++) {
        const float a = j ? (val(j)[q] - val(j - 1)[q]) / h[j - 1] : 0, b = j + 1 < n ? (val(j + 1)[q] - val(j)[q]) / h[j] : 0;
        m[j][q] = !j ? b : j + 1 == n ? a : a * b <= 0 ? 0 : 3 * (h[j - 1] + h[j]) / ((2 * h[j] + h[j - 1]) / a + (h[j] + 2 * h[j - 1]) / b);
      }
    for (int j = 0; j < (n - 1) * sub + 1; j++) {
      const int a = std::min(j / sub, n - 2);
      const float x = (float)j / sub - a, x2 = x * x, x3 = x2 * x, w0 = 2 * x3 - 3 * x2 + 1, w1 = (x3 - 2 * x2 + x) * h[a], w2 = 3 * x2 - 2 * x3, w3 = (x3 - x2) * h[a];
      const Sec &A = s[a], &B = s[a + 1];
      o[j] = A;
      float *d = &o[j].c.x;
      for (int q = 0; q < F; q++) d[q] = val(a)[q] * w0 + m[a][q] * w1 + val(a + 1)[q] * w2 + m[a + 1][q] * w3;
      o[j].col = lerpM(A.col, B.col, x), o[j].sq = lerpM(A.sq, B.sq, x), o[j].fold = lerpM(A.fold, B.fold, x), o[j].two = lerpM(A.two, B.two, x), o[j].rear = lerpM(A.rear, B.rear, x);
    }
  }
  void setArms() {  // call when both sleeves and weld are known
    for (int q = 0; q < 2; q++) {
      Arm &A = arm[q];
      for (int k = 0; k < 4; k++) {
        const int i = std::min(k, 2);
        const vec3 e = A.p[i + 1] - A.p[i];
        A.at[0][k] = A.p[i].x, A.at[1][k] = A.p[i].y, A.at[2][k] = A.p[i].z;
        A.axis[0][k] = e.x, A.axis[1][k] = e.y, A.axis[2][k] = e.z;
        A.per2[k] = 1 / std::max(dot(e, e), 1e-12f), A.r0[k] = A.r[i], A.dr[k] = A.r[i + 1] - A.r[i];
      }
      box0[q] = box1[q] = A.p[0];
      for (int i = 0; i < 4; i++) {
        const float r = A.r[i] + weld + .014f;
        box0[q] = {std::min(box0[q].x, A.p[i].x - r), std::min(box0[q].y, A.p[i].y - r), std::min(box0[q].z, A.p[i].z - r)};
        box1[q] = {std::max(box1[q].x, A.p[i].x + r), std::max(box1[q].y, A.p[i].y + r), std::max(box1[q].z, A.p[i].z + r)};
      }
    }
  }
  bool clear(int q, vec3 p, float f = 0) const {  // too far from that sleeve for it to matter to a surface f away
    f = std::max(f, 0.f);
    return p.x < box0[q].x - f || p.y < box0[q].y - f || p.z < box0[q].z - f || p.x > box1[q].x + f || p.y > box1[q].y + f || p.z > box1[q].z + f;
  }
  void setTrunk(const Sec *s, int n_) {
    Sec g[40];
    between(s, n_, 3, g);
    trunks = (n_ - 1) * 3 + 1;
    disc = 0;
    const bool over = dot(cross(g[0].b, g[0].a), g[trunks - 1].c - g[0].c) < 0;
    for (int j = 0; j < trunks; j++) {
      const Sec &q = g[j];
      const vec3 up = norm(cross(q.b, q.a));
      const float a2 = 1 / dot(q.a, q.a), b2 = 1 / dot(q.b, q.b), f = 1 / q.f, k = 1 / q.k;
      trunk[j] = {q.c, over ? -up : up, q.a * a2, q.b * b2, a2, {b2 * f * f, b2 * k * k}, {f, k}};
    }
  }
  // How far a place is outside a sleeve, the way out, and how freely the cloth runs into the trunk there: on the shoulder, but not down by the elbow.
  static float armAt(const Arm &A, vec3 p, vec3 &g, float &k) {
    const Four x = Four(p.x) - Four(A.at[0]), y = Four(p.y) - Four(A.at[1]), z = Four(p.z) - Four(A.at[2]), ex(A.axis[0]), ey(A.axis[1]), ez(A.axis[2]);
    const Four t = least(most((x * ex + y * ey + z * ez) * Four(A.per2), 0.f), 1.f), qx = x - ex * t, qy = y - ey * t, qz = z - ez * t, l = rootOf(qx * qx + qy * qy + qz * qz);
    float T[4], L[4], X[4], Y[4], Z[4], out[4];
    t.to(T), l.to(L), qx.to(X), qy.to(Y), qz.to(Z), (l - Four(A.r0) - Four(A.dr) * t).to(out);
    auto way = [&](int i) { return L[i] > 1e-6f ? vec3{X[i], Y[i], Z[i]} / L[i] : vec3{0, 1, 0}; };
    float d = out[0];
    g = way(0), k = 1;
    for (int i = 1; i < 3; i++) {
      const float h = clampf(.5f + .5f * (d - out[i]) / .02f, 0, 1);
      if (h <= 0) continue;
      d = lerpM(d, out[i], h) - .02f * h * (1 - h), g = lerpM(g, way(i), h), k = lerpM(k, i < 2 ? 1.f : 1 - smooth(.0f, .55f, T[i]), h);
    }
    g = norm(g);
    return d;
  }
  float trunkAt(vec3 p, vec3 &g) const {
    auto over = [&](int j) { return dot(p - trunk[j].c, trunk[j].n); };
    float h0 = over(disc), h1 = over(disc + 1);
    if (!(h0 > 0 && h1 <= 0)) {
      int lo = 0, hi = trunks - 1;
      while (hi - lo > 1) {
        const int m = (lo + hi) / 2;
        (over(m) > 0 ? lo : hi) = m;
      }
      disc = lo, h0 = over(lo), h1 = over(hi);
    }
    vec3 g0, g1;
    auto flat_ = [&](const Disc &s, vec3 &n) {
      const vec3 q = p - s.c;
      const float u = dot(q, s.a), y = dot(q, s.b);
      const int e = y > 0 ? 0 : 1;
      const float v = y * s.fk[e], k0 = sqrtf(u * u + v * v), k1 = 1 / (sqrtf(u * u * s.a2 + v * v * s.b2[e]) + 1e-6f);
      n = s.a * (u * k1) + s.b * (v * s.fk[e] * k1);
      return k0 * (k0 - 1) * k1;
    };
    const float d0 = flat_(trunk[disc], g0), d1 = flat_(trunk[disc + 1], g1), x = clampf(h0 / std::max(h0 - h1, 1e-5f), 0, 1);
    g = lerpM(g0, g1, x) + trunk[disc].n * clampf((d1 - d0) / std::max(h0 - h1, 1e-3f), -3.f, 3.f);
    const float m = len(g) + 1e-6f;
    g = g / m;
    return lerpM(d0, d1, x) / m;
  }
  // Moves a place p with normal n from the surface it lies on to where that runs into the other one. Trunk and sleeve both end up on the same rounded surface with the
  // same normals, so there is neither a seam nor a gap between them however the arm is held. What is deep inside stays there.
  void meet(vec3 &p, vec3 &n) const {
    const vec3 p0 = p, n0 = n;
    const int o0 = joins == 1 ? 0 : side, o1 = joins == 1 ? 2 : side + 1;
    vec3 q = p, G = n;
    float deep = 9, other = 0, own0 = 0;
    // The overlap test and the first projection sample the same point.
    // Reuse both distances and their normals until the point moves.
    struct Sample { vec3 g; float d, k; } own{}, contact[2]{};
    for (int it = 0; it < 8; it++) {
      float F = 0;
      if (it) {
        if (it > 1) own.d = joins == 1 ? trunkAt(q, own.g) : armAt(arm[side], q, own.g, own.k);
        F = own.d - own0 * (1 - smooth(level0, level1, other));  // folds and bulges level out towards the join
        G = own.g;
      }
      other = 0;
      for (int o = o0; o < o1; o++) {
        Sample &touch = contact[o];
        float k;
        if (joins == 1) {
          if (clear(o, q)) continue;
          if (it != 1) touch.d = armAt(arm[o], q, touch.g, touch.k);
          k = touch.k;
        } else {
          if (it != 1) touch.d = trunkAt(q, touch.g);
          if (touch.d >= weld + .003f + F) continue;
          if (!it) own.d = armAt(arm[side], q, own.g, own.k);
          k = own.k;
        }
        const float K = weld * k + .003f, h = clampf(.5f + .5f * (F - touch.d) / K, 0, 1);
        if (!it) deep = std::min(deep, (touch.d + .004f) / (K + .010f));
        F = lerpM(F, touch.d, h) - K * h * (1 - h);
        G = lerpM(G, touch.g, h);
        other = std::max(other, h);
      }
      if (!it) {
        if (F > -1e-5f) return;
        if (deep < dive0) break;
        if (joins == 1) own.d = trunkAt(p0, own.g);
        own0 = own.d;
        continue;
      }
      if (fabsf(F) < 3e-4f) break;
      const float l = std::max(len(G), .12f);  // in the armpit the two face each other and the way out is long
      q -= G * (clampf(F / l, -.016f, .016f) / l);
    }
    const float f = smooth(dive0, dive1, deep);  // each goes on a little below the other before it dives
    p = lerpM(p0, q, f);
    n = norm(lerpM(n0, G, f));
    p -= n * (sink * smooth(.47f, .85f, other));  // whose place it is lies on top, or the two would flicker
  }
  // The same surface seen from a thing that lies on the trunk: straight out along n until nothing covers it any more.
  void emerge(vec3 &p, vec3 &n) const {
    if (clear(0, p) && clear(1, p)) return;
    const vec3 n0 = n;
    vec3 g;
    const float own0 = trunkAt(p, g);
    float t = 0, other = 0;
    for (int it = 0; it < 9; it++) {
      const vec3 q = p + n0 * t;
      vec3 G = n0;
      float F = it ? trunkAt(q, G) - own0 * (1 - smooth(level0, level1, other)) : 0;
      other = 0;
      for (int o = 0; o < 2; o++) {
        if (clear(o, q)) continue;
        float k;
        const float d = armAt(arm[o], q, g, k), K = weld * k + .003f, h = clampf(.5f + .5f * (F - d) / K, 0, 1);
        F = lerpM(F, d, h) - K * h * (1 - h);
        G = lerpM(G, g, h);
        other = std::max(other, h);
      }
      if (!it && F > -1e-5f) return;
      n = norm(G);
      if (it && fabsf(F) < 2e-4f) break;
      t = std::max(0.f, t - F * 1.1f);
    }
    p += n0 * t;
  }
  // Brings p to the height lift over trunk and sleeves together, by the shortest way; own0 is how far the cloth bulges out of the plain trunk there.
  void ride(vec3 &p, vec3 &n, float own0, float lift) const {
    float other = 0;
    for (int it = 0; it < 10; it++) {
      vec3 G, g;
      float F = trunkAt(p, G);
      other = 0;
      for (int o = 0; o < 2; o++) {
        if (clear(o, p, lift)) continue;
        float k;
        const float d = armAt(arm[o], p, g, k), K = weld * k + .003f, h = clampf(.5f + .5f * (F - d) / K, 0, 1);
        F = lerpM(F, d, h) - K * h * (1 - h);
        G = lerpM(G, g, h);
        other = std::max(other, h);
      }
      const float l = std::max(len(G), .2f), e = own0 * (1 - smooth(level0, level1, other)) + lift - F;
      n = norm(G);
      if (fabsf(e) < 2e-4f) break;
      p += G * (clampf(e / l, -.02f, .02f) / l);
    }
  }
  void tube(const Sec *s, int n_, int seg, int c0 = 1, int c1 = 1) {  // caps: 0 open, 1 flat, 2 hollow and dark like a sleeve end
    sg = seg;
    const RingShape &ring = shape(seg);
    const vec2 *t = ring.round;
    int w = seg + 1;
    Sec dense[72];
    const int sub = std::min(fine, 71 / std::max(1, n_ - 1));
    sub_ = std::max(1, sub);
    if (sub_ > 1) {
      between(s, n_, sub_, dense);
      n_ = (n_ - 1) * sub_ + 1;
      s = dense;
    }
    n = n_;
    run[0] = 0;
    for (int j = 1; j < n; j++) run[j] = run[j - 1] + len(s[j].c - s[j - 1].c);
    for (int j = 0; j < n; j++) {
      const Sec &c = s[j];
      const float y = run[j], sm = fab >= 0 && c.mat == M_CLOTH ? c.fold * .0085f * smooth(0, .02f, std::min(y, run[n - 1] - y)) * smooth(.012f, .055f, len(c.a)) : 0;
      const bool folds = sm > 0, bulges = fab >= 0 && (c.two != 0 || c.rear != 0);
      float si[3] = {}, co[3] = {};  // how far each of the three waves of the cloth has turned in this row
      if (folds)
        for (int k = 0; k < 3; k++) {
          const float a = k == 0 ? y * 97 + seed * 2.3f : k == 1 ? y * 47 + seed : seed * 1.7f - y * 61;
          si[k] = sinf(a), co[k] = cosf(a);
        }
      auto wave = [&](int k, int i) { return Four(ring.sin_[k] + i) * co[k] + Four(ring.cos_[k] + i) * si[k]; };
      float px[SEGS + 3], py[SEGS + 3], pz[SEGS + 3];
      for (int i = 0; i <= seg; i += 4) {
        Four x(ring.x + i), v(ring.y + i);
        if (c.sq != 0) x = x + (Four(ring.sx + i) - x) * c.sq, v = v + (Four(ring.sy + i) - v) * c.sq;
        v = most(v, 0.f) * c.f + least(v, 0.f) * c.k;
        const Four dx = x * c.a.x + v * c.b.x, dy = x * c.a.y + v * c.b.y, dz = x * c.a.z + v * c.b.z;
        Four out = 1.f;
        if (folds || bulges) {
          Four h = 0.f;
          if (folds) {
            const Four f1 = wave(1, i);
            h = (f1 * most(f1, Four(0.f) - f1) * .62f + wave(2, i) * .45f + wave(0, i) * .40f + (keep ? .75f : 0.f)) * sm;
          }
          if (bulges) h = h + Four(ring.front + i) * c.two + Four(ring.back + i) * c.rear;
          out = out + h / most(rootOf(dx * dx + dy * dy + dz * dz), 1e-8f);
        }
        (dx * out + c.c.x).to(px + i), (dy * out + c.c.y).to(py + i), (dz * out + c.c.z).to(pz + i);
      }
      for (int i = 0; i <= seg; i++) P[j * w + i] = {px[i], py[i], pz[i]};
    }
    if (const int laps = std::min(lap * sub_, n)) {  // the thighs push the cloth out, every thread straight away from the middle, so that it never folds over itself
      static thread_local float need[ROWS * SEGS], push[ROWS * SEGS];
      static thread_local vec3 way[ROWS * SEGS];
      bool any = false;
      for (int k = 0; k < laps * w; k++) {
        const Sec &c = s[k / w];
        const vec3 o = norm(P[k] - c.c);
        need[k] = 0;
        way[k] = o;
        for (int q = 0; q < 2; q++) {
          const float along = dot(o, ld[q]);
          const vec3 d = along > .2f ? norm(o - ld[q] * (along * smooth(.2f, .75f, along))) : o;  // over a thigh that points this way the cloth rides up
          float t = 0;
          for (int it = 0; it < 7; it++) {
            const vec3 e = P[k] + d * t - la[q];
            const float x = clampf(dot(e, ld[q]), 0, ll), gap = lr * (.84f + .16f * smooth(0, .11f, x)) - len(e - ld[q] * x);
            if (gap < 2e-4f) break;
            t += gap * 1.15f;
          }
          if (t > need[k]) need[k] = std::min(t, .20f), way[k] = d, any = true;
        }
        push[k] = need[k];
      }
      if (any) {
        for (int it = 0; it < 5; it++) {
          float r[SEGS], last[SEGS];
          for (int j = 0; j < laps; j++) {
            float *p = push + j * w;
            const float *hi = push + std::min(j + 1, laps - 1) * w;
            for (int i = 0; i < seg; i++) {
              const float a = (p[i ? i - 1 : seg - 1] + p[(i + 1 == seg ? 0 : i + 1)]) * .5f, b = j ? (last[i] + hi[i]) * .5f : hi[i];
              r[i] = std::max(need[j * w + i], p[i] * .34f + a * .40f + b * .26f);
            }
            std::copy(p, p + seg, last);
            std::copy(r, r + seg, p);
          }
        }
        for (int it = 0; it < 2; it++)
          for (int j = 0; j < laps; j++) {
            vec3 r[SEGS];
            for (int i = 0; i < seg; i++) r[i] = norm(way[j * w + i] * 2 + way[j * w + (i ? i - 1 : seg - 1)] + way[j * w + (i + 1 == seg ? 0 : i + 1)]);
            std::copy(r, r + seg, way + j * w);
          }
        for (int j = 0; j < laps; j++) {
          const float f = laps < n ? smooth((float)laps, laps - 2.f * sub_, (float)j) : 1.f;
          for (int i = 0; i < seg; i++) P[j * w + i] += way[j * w + i] * (push[j * w + i] * f);
          P[j * w + seg] = P[j * w];
        }
      }
    }
    static thread_local float soft[ROWS * SEGS], loose[ROWS * SEGS * 3];
    static thread_local vec3 eased[ROWS * SEGS];
    bool creased = false;
    int soft0 = n, soft1 = -1;  // the rows in which anything is soft
    if (bent) std::fill(soft, soft + n * w, 0.f);
    auto even = [&](auto *q, int j, int i) { return (q[j * w + (i ? i - 1 : seg - 1)] + q[j * w + (i + 1 == seg ? 0 : i + 1)] + q[std::max(0, j - 1) * w + i] + q[std::min(n - 1, j + 1) * w + i]) * .25f; };
    // Rows j0 to j1 of q moved towards the middle of their neighbours, as far as loose says, into eased.
    auto ease = [&](const vec3 *q, int j0, int j1) {
      for (int j = j0; j <= j1; j++) {
        float row[(SEGS + 2) * 3];
        memcpy(row, q + j * w + seg - 1, sizeof(vec3));
        memcpy(row + 3, q + j * w, sizeof(vec3) * seg);
        memcpy(row + 3 + seg * 3, q + j * w, sizeof(vec3));
        const float *lo = &q[std::max(0, j - 1) * w].x, *hi = &q[std::min(n - 1, j + 1) * w].x, *k = loose + j * w * 3;
        float *to = &eased[j * w].x;
        for (int x = 0; x < seg * 3; x++) to[x] = row[x + 3] + ((row[x] + row[x + 6] + lo[x] + hi[x]) * .25f - row[x + 3]) * k[x];
      }
    };
    auto loosen = [&](int j0, int j1, float most) {
      for (int j = j0; j <= j1; j++)
        for (int i = 0; i < seg; i++)
          for (int x = 0; x < 3; x++) loose[(j * w + i) * 3 + x] = most * soft[j * w + i];
    };
    auto apart = [&](int most) {
      // A spacing correction can only change its two neighbouring gaps.
      // Keep the order of the forward sweep, and skip rows already settled.
      vec3 dir[ROWS];
      float least_[ROWS];
      static thread_local float at[ROWS][3][SEGS + 3], moved[ROWS][SEGS + 3];  // the corners of each row by coordinate, and whether they had to give way
      for (int j = 0; j < n; j++) {
        for (int i = 0; i < seg + 3; i++) {
          const vec3 q = P[j * w + std::min(i, seg)];
          at[j][0][i] = q.x, at[j][1][i] = q.y, at[j][2][i] = q.z, moved[j][i] = 0;
        }
      }
      bool active[ROWS]{}, moves = false;
      for (int j = 0; j + 1 < n; ++j) {
        const vec3 way = s[j + 1].c - s[j].c;
        const float l = len(way);
        dir[j] = l < 1e-5f ? vec3{} : way / l;
        least_[j] = l < 1e-5f ? 0.f : std::min(.0012f, l * .3f);
        active[j] = l >= 1e-5f;
      }
      for (int it = 0; it < most; ++it) {
        bool any = false;
        for (int j = 0; j + 1 < n; ++j) {
          if (!active[j]) continue;
          active[j] = false;
          auto &a = at[j], &b = at[j + 1];
          for (int i = 0; i < seg; i += 4) {
            const Four ax(a[0] + i), ay(a[1] + i), az(a[2] + i), bx(b[0] + i), by(b[1] + i), bz(b[2] + i);
            const Four gap = (bx - ax) * dir[j].x + (by - ay) * dir[j].y + (bz - az) * dir[j].z, edge = least_[j] - 1e-5f;
            if (!anyBelow(gap, edge)) continue;
            const Four m = below(gap, edge, (Four(least_[j]) - gap) * .5f, 0.f), mx = m * dir[j].x, my = m * dir[j].y, mz = m * dir[j].z;
            (ax - mx).to(a[0] + i), (ay - my).to(a[1] + i), (az - mz).to(a[2] + i), (bx + mx).to(b[0] + i), (by + my).to(b[1] + i), (bz + mz).to(b[2] + i);
            below(gap, edge, 1.f, Four(moved[j] + i)).to(moved[j] + i), below(gap, edge, 1.f, Four(moved[j + 1] + i)).to(moved[j + 1] + i);
            active[j] = true;
          }
          if (active[j]) {
            soft0 = std::min(soft0, j), soft1 = std::max(soft1, j + 1);
            if (j) active[j - 1] = true;
            active[j + 1] = true;
            any = true;
          }
        }
        if (!any) break;
        creased = moves = true;
      }
      if (moves)
        for (int j = 0; j < n; j++)
          for (int i = 0; i < seg; i++)
            if (moved[j][i] > 0) P[j * w + i] = {at[j][0][i], at[j][1][i], at[j][2][i]}, soft[j * w + i] = 1;
    };
    if (bent) {
      apart(40);
      if (creased) {
        static thread_local float f[ROWS * SEGS];
        for (int it = 0; it < 4; it++) {  // the surroundings take part, less and less
          soft0 = std::max(0, soft0 - 1), soft1 = std::min(n - 1, soft1 + 1);
          for (int j = soft0; j <= soft1; j++)
            for (int i = 0; i < seg; i++) f[j * w + i] = std::max(soft[j * w + i], even(soft, j, i) * 1.25f);
          for (int j = soft0; j <= soft1; j++)
            for (int i = 0; i < seg; i++) soft[j * w + i] = std::min(1.f, f[j * w + i]);
        }
        const int j0 = std::max(1, soft0), j1 = std::min(n - 2, soft1);
        loosen(j0, j1, .6f);
        for (int it = 0; it < 10; it++) {
          ease(P, j0, j1);
          for (int j = j0; j <= j1; j++) std::copy(eased + j * w, eased + j * w + seg, P + j * w);
        }
        apart(20);
      }
    }
    if (bent)
      for (int j = 0; j < n; j++) P[j * w + seg] = P[j * w];
    {
      float at[3][3][SEGS + 5] = {};  // the row before, this one and the next, and in each the last corner once more in front of the first
      auto take = [&](int j, float (*o)[SEGS + 5]) {
        const vec3 *q = P + j * w;
        o[0][0] = q[seg - 1].x, o[1][0] = q[seg - 1].y, o[2][0] = q[seg - 1].z;
        for (int i = 0; i <= seg; i++) o[0][i + 1] = q[i].x, o[1][i + 1] = q[i].y, o[2][i + 1] = q[i].z;
      };
      take(0, at[1]);
      memcpy(at[0], at[1], sizeof at[0]);
      for (int j = 0; j < n; j++) {
        const auto &lo = at[j % 3], &row = at[(j + 1) % 3];
        auto &hi = at[(j + 2) % 3];
        take(std::min(j + 1, n - 1), hi);
        const vec3 c = s[j].c;
        float nx[SEGS + 3], ny[SEGS + 3], nz[SEGS + 3];
        for (int i = 0; i < seg; i += 4) {
          const Four ux = Four(row[0] + i + 2) - Four(row[0] + i), uy = Four(row[1] + i + 2) - Four(row[1] + i), uz = Four(row[2] + i + 2) - Four(row[2] + i);
          const Four vx = Four(hi[0] + i + 1) - Four(lo[0] + i + 1), vy = Four(hi[1] + i + 1) - Four(lo[1] + i + 1), vz = Four(hi[2] + i + 1) - Four(lo[2] + i + 1);
          const Four rx = Four(row[0] + i + 1) - c.x, ry = Four(row[1] + i + 1) - c.y, rz = Four(row[2] + i + 1) - c.z;
          Four x = uy * vz - uz * vy, y = uz * vx - ux * vz, z = ux * vy - uy * vx, d = x * x + y * y + z * z;
          x = below(d, 1e-16f, rx, x), y = below(d, 1e-16f, ry, y), z = below(d, 1e-16f, rz, z);
          const Four l = rootOf(x * x + y * y + z * z), k = below(x * rx + y * ry + z * rz, 0.f, -1.f, 1.f) / most(l, 1e-8f);
          (x * k).to(nx + i), below(l, 1e-8f, 1.f, y * k).to(ny + i), (z * k).to(nz + i);
        }
        for (int i = 0; i < seg; i++) N[j * w + i] = {nx[i], ny[i], nz[i]};
        N[j * w + seg] = N[j * w];
      }
    }
    if (creased) {
      loosen(soft0, soft1, .7f);
      for (int it = 0; it < 6; it++) {
        ease(N, soft0, soft1);
        for (int j = soft0; j <= soft1; j++) {
          for (int i = 0; i < seg; i++)
            if (const vec3 m = eased[j * w + i]; dot(m, m) > .01f) N[j * w + i] = m / len(m);
          N[j * w + seg] = N[j * w];
        }
      }
    }
    if (keep) std::copy(P, P + n * w, TP), std::copy(N, N + n * w, TN), tn = n, tw = w;
    vec3 hole[SEGS], holeN[SEGS];
    int holes = 0;
    if (joins == 2 && stitch)  // where the sleeve comes out of the trunk there is a seam
      for (int i = 0; i < seg; i++) {
        float a = -1;
        for (int j = 0; j < n && run[j] < .30f; j++) {
          vec3 g;
          const float b = trunkAt(P[j * w + i], g);
          if (j && a < 0 && b >= 0) {
            const float x = a / (a - b);
            vec3 p = lerpM(P[(j - 1) * w + i], P[j * w + i], x), nn = norm(lerpM(N[(j - 1) * w + i], N[j * w + i], x));
            meet(p, nn);
            hole[i] = p, holeN[i] = nn, holes++;
            break;
          }
          a = b;
        }
        if (holes <= i) break;
      }
    if (joins)
      for (int j = 0, m = joins == 2 ? std::min(n, (upper - 1) * sub_ + 1) : n; j < m; j++) {
        for (int i = 0; i < seg; i++) meet(P[j * w + i], N[j * w + i]);
        P[j * w + seg] = P[j * w], N[j * w + seg] = N[j * w];
      }
    uint32_t base = (uint32_t)mb->out->v.size();
    const float round_ = fab >= 0 ? PI * (len(s[n / 2].a) + len(s[n / 2].b)) : .9f;
    for (int j = 0; j < n; j++) {
      const Vtx v = clothVertex({}, {}, {0, fab >= 0 ? run[j] + seed : .35f * j}, s[j].col, s[j].mat, s[j].fold);
      Vtx line[SEGS];
      for (int i = 0; i <= seg; i++) {  // the seam at i == seg is a duplicate of the first point
        line[i] = v;
        line[i].p = P[j * w + i];
        line[i].n = N[j * w + i];
        line[i].uv.x = round_ * i / seg;
      }
      mb->out->v.insert(mb->out->v.end(), line, line + w);
    }
    if (holes == seg) {
      const uint32_t b0 = (uint32_t)mb->out->v.size();
      vec3 e[SEGS];
      for (int i = 0; i < seg; i++) e[i] = hole[i] * .5f + (hole[(i + 1 == seg ? 0 : i + 1)] + hole[(i + seg - 1) % seg]) * .25f;
      for (int i = 0; i <= seg; i++) {
        const int c = i % seg;
        const vec3 d = norm(cross(holeN[c], e[(c + 1) % seg] - e[(c + seg - 1) % seg]));
        for (int k = 0; k < 4; k++) {
          const float x = k / 1.5f - 1;
          put(e[c] + d * (x * .0036f) + holeN[c] * (k == 0 || k == 3 ? .0002f : k == 1 ? .0019f : .0012f), norm(holeN[c] + d * (x * .7f)), {k * .01f, i * .02f}, s[n / 2].col * (k == 2 ? .70f : k == 3 ? .84f : .95f), s[n / 2].mat);
        }
      }
      for (int i = 0; i < seg; i++)
        for (int k = 0; k < 3; k++) {
          const uint32_t q = b0 + i * 4 + k;
          mb->tri(q, q + 1, q + 5);
          mb->tri(q, q + 5, q + 4);
        }
    }
    mb->grid(base, n - 1, seg);
    for (int e = 0; e < 2; e++)
      if (int c = e ? c1 : c0) {
        int j = e ? n - 1 : 0;
        vec3 nn = norm(s[j].c - s[e ? n - 2 : 1].c), col = c == 2 ? s[j].col * .76f : s[j].col;
        uint32_t k = put(s[j].c - nn * (c == 2 ? .03f : -.004f), nn, {0, 0}, col, s[j].mat);
        // Match the tube's .9-wide circumference on its end caps, including the cuffs.
        for (int i = 0; i <= seg; i++) put(P[j * w + i], nn, t[i] * (.9f / TAU), col, s[j].mat);
        for (int i = 0; i < seg; i++) mb->tri(k, k + 1 + i, k + 2 + i);
      }
  }
  vec3 at(int j, float u, vec3 &nn) const { return row(j * sub_, u, nn); }
  vec3 row(int j, float u, vec3 &nn) const {
    float x = (u - floorf(u)) * sg;
    int i = std::min(sg - 1, (int)x), k = j * (sg + 1) + i;
    x -= i;
    nn = norm(lerpM(N[k], N[k + 1], x));
    return lerpM(P[k], P[k + 1], x);
  }
  void ribbon(int j0, int j1, float u0, float u1, float w0, float w1, vec3 col, float lift = .004f,
              Mat mt = M_CLOTH) {  // strip along the tube; u 0 right, .25 front, .5 left, .75 back
    uint32_t b = 0;
    j0 *= sub_;
    j1 *= sub_;
    for (int j = j0; j <= j1; j++) {
      float t = (float)(j - j0) / std::max(1, j1 - j0), u = lerpM(u0, u1, t);
      vec3 nn, x, p = row(j, u, nn), q = row(std::min(j + 1, n - 1), u, x) - row(std::max(j - 1, 0), u, x);
      for (int k = 2; k < 6 && dot(q, q) < .0004f; k++) q = row(std::min(j + k, n - 1), u, x) - row(std::max(j - k, 0), u, x);
      const vec3 sd = norm(cross(nn, q)) * lerpM(w0, w1, t);
      uint32_t k = put(p + sd + nn * lift, nn, {.1f, t}, col, mt);
      put(p - sd + nn * lift, nn, {.2f, t}, col, mt);
      if (j == j0) b = k;
    }
    for (int j = 0; j < j1 - j0; j++) {
      uint32_t k = b + j * 2;
      mb->tri(k, k + 1, k + 3);
      mb->tri(k, k + 3, k + 2);
    }
  }
  void apron(int top, const Sec *low, int nl, vec3 col) {  // bib laid on rows top..0 of the shirt, then down over the lap along the sections low
    const int K = 8, m = top + 1 + nl;
    vec3 q[12][K + 1];
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++) {
        float x = 2.f * i / K - 1;
        if (j <= top) {
          vec3 nn;
          q[j][i] = at(top - j, .25f - x * lerpM(.075f, .20f, smooth(0, .55f, (float)j / top)), nn);
          q[j][i] += nn * (.012f + (j == top) * .016f);
        } else {
          const Sec &c = low[j - top - 1];
          float a = x * 1.2f;
          q[j][i] = c.c + c.a * sinf(a) + c.b * (c.f * cosf(a));
        }
      }
    uint32_t b = (uint32_t)mb->out->v.size();
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++)
        put(q[j][i], norm(cross(q[j][std::min(i + 1, K)] - q[j][std::max(i - 1, 0)], q[std::max(j - 1, 0)][i] - q[std::min(j + 1, m - 1)][i])),
            {.5f * i / K, .12f * j}, col, M_CLOTH);
    for (int j = 0; j + 1 < m; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + K + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + 1);
      }
  }
  void print(int j0, int j1, float u0, float u1, vec4 uv) {  // picture from the sign atlas wrapped onto the cloth
    const int K = 8;
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++)
      for (int i = 0; i <= K; i++) {
        vec3 nn, p = at(j, lerpM(u0, u1, (float)i / K), nn);
        uint32_t k = put(p + nn * .004f, nn, {lerpM(uv.x, uv.z, (float)i / K), lerpM(uv.y, uv.w, (float)(j - j0) / (j1 - j0))}, {.92f, .92f, .92f}, M_SIGN);
        if (j == j0 && !i) b = k;
      }
    for (int j = 0; j < j1 - j0; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + K + 1);
      }
  }
};
static vec3 limbAt(vec3 a, vec3 k, vec3 c, float t, vec3 &d, float w = .30f) {  // t 0..1 along the first bone, 1..2 along the second, rounded at the joint
  if (t < 1 - w) {
    d = norm(k - a);
    return lerpM(a, k, t);
  }
  if (t > 1 + w) {
    d = norm(c - k);
    return lerpM(k, c, t - 1);
  }
  vec3 k0 = lerpM(a, k, 1 - w), k1 = lerpM(k, c, w);
  float q = (t - 1 + w) / (2 * w);
  d = norm(lerpM(k - k0, k1 - k, q));
  return lerpM(lerpM(k0, k, q), lerpM(k, k1, q), q);
}
struct LSec {
  float t, r, f, k;
  vec3 col;
  Mat mat;
  float fold = -1;
};  // limb section: position along the limb, radius, front and back bulge
static vec3 armBend(vec3 root, vec3 sh, vec3 e) { return sh + (sh - (root + e) * .5f) * .40f; }  // pulls the curve from the chest to the upper arm out over the shoulder
static void limb(Skin &sk, vec3 a, vec3 k, vec3 c, vec3 s0, vec3 s1, const LSec *q, int n, int seg, int c0, int c1) {
  Sec g[34];
  vec3 prev = s0;
  const float bend = 1 - dot(norm(k - a), norm(c - k));  // cloth gathers inside a bent joint and just above and below it
  const float sharp = sk.elbow > 0 ? smooth(.35f, 1.45f, bend) : 0.f;
  for (int i = 0; i < n; i++) {
    vec3 d, p;
    if (q[i].t < .25f && sk.rooted) {  // out of the collar bone, over the shoulder and down
      const float x = (q[i].t + 1) / 1.25f;
      const vec3 e = lerpM(a, k, .25f), b = armBend(sk.root, a, e);
      p = lerpM(lerpM(sk.root, b, x), lerpM(b, e, x), x);
      d = norm(lerpM(b - sk.root, e - b, x));
    } else
      p = limbAt(a, k, c, q[i].t, d, .30f - .15f * sharp);
    const float off = q[i].t - 1, r = q[i].r * (1 - sharp * sk.elbow * (.68f * expf(-off * off * 16) + .32f * expf(-off * off * 3.2f)));
    vec3 s = norm(projPlane(q[i].t > 1.2f ? lerpM(prev, s1, .35f) : prev, d));
    prev = s;
    g[i] = {p, s * r, cross(s, d) * r, q[i].f, q[i].k, q[i].col, q[i].mat};
    g[i].fold = q[i].fold >= 0 ? q[i].fold : sk.gather * (.24f + (.42f + (sk.elbow > 0 ? .35f : .8f) * std::min(1.f, bend)) * expf(-(q[i].t - 1) * (q[i].t - 1) * 14) + .22f * smooth(.35f, .05f, q[i].t));
  }
  sk.bent = bend > .35f;
  sk.upper = 0;
  while (sk.upper < n && q[sk.upper].t < .95f) sk.upper++;
  sk.tube(g, n, seg, c0, c1);
  sk.bent = false;
}
static mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s = 1) {
  mat4 r;
  r.m[0] = x.x * s;
  r.m[1] = x.y * s;
  r.m[2] = x.z * s;
  r.m[4] = y.x * s;
  r.m[5] = y.y * s;
  r.m[6] = y.z * s;
  r.m[8] = z.x * s;
  r.m[9] = z.y * s;
  r.m[10] = z.z * s;
  r.m[12] = p.x;
  r.m[13] = p.y;
  r.m[14] = p.z;
  return r;
}

// Body silhouette by height above the pelvis: half width, front depth, back depth.
static vec3 torso(float v, bool fem) {
  enum { K = 14 };
  static const float M_[][4] = {{-.17f, .080f, .050f, .055f}, {-.10f, .150f, .092f, .118f}, {0, .156f, .098f, .118f},    {.09f, .143f, .097f, .092f},   {.18f, .143f, .102f, .088f},
                                {.28f, .157f, .115f, .102f},  {.36f, .166f, .116f, .112f},  {.41f, .164f, .102f, .108f}, {.447f, .158f, .083f, .095f},  {.470f, .143f, .069f, .083f},
                                {.489f, .114f, .061f, .075f}, {.504f, .0860f, .0575f, .068f}, {.519f, .0690f, .0560f, .0640f}, {.545f, .0615f, .0550f, .0620f}},
                     F_[][4] = {{-.17f, .080f, .050f, .058f}, {-.10f, .160f, .090f, .124f}, {0, .156f, .089f, .118f},    {.09f, .128f, .083f, .086f},   {.18f, .117f, .084f, .077f},
                                {.28f, .130f, .098f, .086f},  {.36f, .141f, .096f, .096f},  {.41f, .142f, .086f, .094f}, {.447f, .138f, .070f, .082f},  {.470f, .123f, .058f, .071f},
                                {.489f, .0960f, .0510f, .064f}, {.504f, .0725f, .0480f, .0580f}, {.519f, .0580f, .0465f, .0540f}, {.545f, .0510f, .0455f, .0520f}};
  const float(*t)[4] = fem ? F_ : M_;
  if (v <= t[0][0]) return {t[0][1], t[0][2], t[0][3]};
  for (int i = 1; i < K; i++)
    if (v <= t[i][0]) {
      float k = (v - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
      return {lerpM(t[i - 1][1], t[i][1], k), lerpM(t[i - 1][2], t[i][2], k), lerpM(t[i - 1][3], t[i][3], k)};
    }
  return {t[K - 1][1], t[K - 1][2], t[K - 1][3]};
}
// Garments give heights as they were cut for a flat shoulder; over the slope up to the neck they ride a little higher. The neck itself rises from behind the breastbone.
static float slopeUp(float v) { return v + .014f * smooth(.44f, .475f, v); }
static float neckBack(float v) { return .022f * smooth(.42f, .505f, v); }
static float neckTilt(float v) { return .42f * smooth(.425f, .505f, v - .014f); }
static constexpr float HEAD_UP = .006f;
static int lodFor(float dist) { return dist < 12 ? 0 : dist < 34 ? 1 : 2; }  // which level of detail suits a person this far from the camera
// The groups a city pedestrian can lose when the gore system takes a limb: one bit each, and the cards a body is drawn in.
static const uint8_t GB_HEAD = 1, GB_ARML = 2, GB_ARMR = 4, GB_LEGL = 8, GB_LEGR = 16;
// Resolve the face and the lazy accessory caches on the render thread. A job keeps
// only read-only references to them, all valid through the end of this frame.
struct Outfit {
  int lod, detail;
  bool nearHead;
  const Bust *face;
  const Mesh *shoes = nullptr, *hand[2] = {}, *hat = nullptr, *glasses = nullptr;
  int only = 0;  // 1 legs, 2 trunk and what is worn on it, 3 and 4 an arm each, 5 head: so that several helpers can work on one person. 0: all of him
  uint8_t cut = 0;  // GB_ bits of the groups that have been torn off and must not be built into this body
  bool loose = false;  // a severed arm is drawn at its own shoulder, not welded back through the empty chest
};
static Outfit outfitFor(const Skel &s, const Look &L, int lod) {
  const vec3 head = s.j[J_HEAD] + norm(s.j[J_NECK] - s.j[J_CHEST]) * HEAD_UP;
  const bool close_ = lod < 2 && len(head - gLens) * gLensZoom < 3.4f;
  const int Q = L.hero || close_ ? 2 : lod ? 0 : 1;
  const Bust *face = nullptr;
  if (lod == 1 && !gFacesNow && len(head - gLens) * gLensZoom > 10) {  // in the middle distance he goes without a face for the few pictures until a helper has made it
    face = gShelf.find(L, 0, false, 99);
    if (!face) lod = 2;
  }
  if (lod < 2 && !face) face = &bustOf(L, close_);
  if (lod == 0 && !close_ && len(head - gLens) * gLensZoom < 6.5f) expectFace(L, 1);
  if (lod == 2 && len(head - gLens) * gLensZoom < 46) expectFace(L, 0);  // on foot, at a wheel or on a saddle: soon his head will be wanted
  // Keep the normal face requests above. A sudden camera turn must find the same heads ready.
  if (lod < 2 && gActorView.active) {
    if (gActorView.off(s, false))
      lod = 2;  // still pose a caster for the cached far shadow and the static city reflected in car paint
    else if (face->q && gActorView.off(s, true)) {
      if (const Bust *mid = gShelf.find(L, 0, gFacesNow)) face = mid;
    }
  }
  Outfit kit{lod, Q, close_, face};
  if (lod < 2) {
    kit.shoes = &shoeMesh(L.shoeT, Q);
    if (!close_) for (int i = 0; i < 2; i++) kit.hand[i] = &handMesh(i, std::min(Q, 1));
    if (L.hatT) kit.hat = &hatMesh(L.hatT, Q);
    if (Q && L.glasses) kit.glasses = &glassesMesh(L.age > .5f || (L.age < -1 && face->f.age > .6f) ? 2 : (int)(faceHash(L) >> 5) % 3, close_);
  }
  return kit;
}
// While the city's people are gathered, whoever goes into the mesh of the picture is left to helpers: see Cast.
static bool (*gLend)(const MB &m, const Skel &s, const Look &L, int lod, const Mood &mood) = nullptr;
static void drawPerson(MB &m, const Skel &s, const Look &L, int lod, const Mood &mood = Mood(),
                       const Outfit *prepared = nullptr, mat4 *later = nullptr) {  // lod 0 near, 1 middle, 2 far
  if (!prepared && gLend && gLend(m, s, L, lod, mood)) return;
  vec3 j[J_N];
  memcpy(j, s.j, sizeof j);
  {  // the joints are those of the simulation; the head is carried a little higher than they say
    const vec3 rise = norm(j[J_NECK] - j[J_CHEST]) * HEAD_UP;
    j[J_HEAD] += rise, j[J_LOOK] += rise;
  }
  static thread_local auto scratch = std::make_unique<Skin>();
  Skin &sk = *scratch;
  sk.mb = &m;
  const Outfit kit = prepared ? *prepared : outfitFor(s, L, lod);
  // The last job of this helper may have been a part of somebody else, and that leaves things half way.
  sk.gather = 1, sk.elbow = 0, sk.lap = sk.upper = sk.side = sk.trunks = sk.disc = 0;
  sk.level0 = .10f, sk.level1 = .45f, sk.sink = .0030f, sk.dive0 = -1.02f, sk.dive1 = -.46f, sk.weld = .05f;
  sk.rooted = sk.keep = sk.stitch = sk.bent = false;
  lod = kit.lod;
  const bool close_ = kit.nearHead;
  const int Q = kit.detail, sg = Q == 2 ? 40 : Q ? 18 : 8, tt = L.topT;
  const Bust *face = kit.face;
  const uint8_t cut = kit.cut;
  const bool legs = kit.only < 2, body = !kit.only || kit.only == 2, arms = !kit.only || kit.only == 3 || kit.only == 4,
             crown = (!kit.only || kit.only == 5) && !(cut & GB_HEAD);
  const bool legL = legs && !(cut & GB_LEGL), legR = legs && !(cut & GB_LEGR),
             armL = arms && kit.only != 4 && !(cut & GB_ARML), armR = arms && kit.only != 3 && !(cut & GB_ARMR);
  const vec3 flesh = face ? face->f.skin : L.skin;
  auto bluish = [](vec3 c) { return c.z > c.x * 1.45f && c.y > c.x * 1.05f; };
  const float lt = L.top.x + L.top.y + L.top.z;
  const int fabTop = tt == 0 ? 0 : tt == 1 ? 2 : tt == 3 ? 5 : tt == 4 ? 6 : tt == 5 ? 3 : tt == 6 ? 3 : bluish(L.top) && !L.wear ? 1 : L.wear & (WR_BADGE | WR_APRON) ? 7 : lt < .05f || (L.top.x > L.top.z * 2.2f && lt < .5f) ? 4 : 7,
            fabLeg = L.skirt ? 5 : tt == 4 ? 6 : tt == 6 ? 3 : bluish(L.pants) ? 1 : 7;
  sk.fab = lod < 2 ? fabLeg : -1;
  sk.fine = 1;
  sk.joins = 0;
  sk.seed = lod < 2 ? (float)(faceHash(L) & 63) * .37f : 0;
  const float bk = L.bulk;
  vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]),
       hf = norm(cross(up, hr)), sf = norm(cross(nu, sr)), pv = j[J_PELVIS], ch = j[J_CHEST], hd = j[J_HEAD];
  auto ring = [&](float v, float lo, float ex, vec3 col, Mat mt = M_CLOTH) {  // body cross-section at height v, loosened by a factor plus a margin
    float t = smooth(0, .34f, v);
    const float v2 = slopeUp(v);
    vec3 r = norm(lerpM(hr, sr, t)), f = norm(lerpM(hf, sf, t)), w = torso(v2, L.fem);
    w.y += L.belly * .085f * expf(-(v - .13f) * (v - .13f) * 60);
    vec3 c = v < .36f ? pv + up * v : ch + nu * (v2 - .36f) - f * neckBack(v2);
    float b = v > .44f ? lerpM(1.f, bk, .4f) : bk;
    Sec o{c, r * (w.x * lo * b + ex), f, w.y * lo * b + ex, w.z * lo * b + ex, col, mt};
    if (lod < 2) {
      if (v < .30f && tt != 5) {  // a shirt hangs from the chest and does not follow the waist
        const float hang = L.skirt ? .3f : L.fem ? .34f : .95f, wx = L.fem ? .139f : .160f, wz = L.fem ? .092f : .103f, q = smooth(-.15f, -.05f, v) * hang;
        o.a = r * lerpM(len(o.a), std::max(len(o.a), wx * lo * b + ex), q);
        o.f = lerpM(o.f, std::max(o.f, wz * lo * b + ex), q), o.k = lerpM(o.k, std::max(o.k, wz * lo * b + ex), q);
      }
      o.b = o.b - nu * neckTilt(v2);  // a neckline is lower in front
      const float th = tt == 0 ? 1.f : tt == 5 ? .1f : .6f;
      auto g_ = [](float d, float w_) { return expf(-d * d / (w_ * w_)); };
      o.two = (L.fem ? .027f * g_(v - .315f, .062f) : .009f * g_(v - .345f, .050f) * bk) * th;
      o.rear = (L.fem ? .014f : .010f) * g_(v + .055f, .055f) * std::max(th, .5f) + .006f * g_(v - .36f, .06f) * th;
      o.fold = .20f + .55f * g_(v - .03f, .075f) + .25f * g_(v - .20f, .07f) * (L.belly < .3f) + .20f * g_(v - .42f, .05f);
      if (tt == 4) o.fold *= .5f;
      o.fold *= 1 - .62f * smooth(.24f, .38f, v);
    }
    return o;
  };
  float lift = .50f * sat(1 + dot(up, norm(j[J_KNL] + j[J_KNR] - j[J_HIPL] - j[J_HIPR])) - .15f);  // the front of a top rides up as the hips fold
  auto over = [&](Sec c, float v) {  // a hem below the hips hangs over the thighs instead of cutting into them
    if (tt == 3) return c;
    for (int q = 0; q < 2 && v < .03f; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], d = norm(j[q ? J_KNR : J_KNL] - hp),
           o = hp + d * std::min(.22f, std::max(0.f, -v + .01f) / std::max(.35f, -dot(d, up))) - c.c;
      float r = lerpM(.090f, .103f, sat((L.baggy - 1) / .55f)) * lerpM(1.f, bk, .7f) + .016f, fe = dot(o, hf) + r, w = len(c.a),
            we = std::min(fabsf(dot(o, hr)) + r, w + .05f);
      c.f = std::max(c.f, std::min(fe, c.f + .10f));
      if (we > w) c.a = c.a * (we / w);
    }
    c.sq = smooth(.06f, -.08f, v) * .9f;
    float up_ = lift * smooth(.10f, -.10f, v);
    c.b = c.b + up * up_;
    c.k *= 1 - .22f * up_;
    return c;
  };
  // a point on the pair of thighs and shins, for coats and skirts that hang around both
  auto drape = [&](float t, float r, vec3 col) {
    vec3 dl, dr, a = limbAt(j[J_HIPL], j[J_KNL], j[J_ANL], t, dl), b = limbAt(j[J_HIPR], j[J_KNR], j[J_ANR], t, dr), d = norm(dl + dr),
                 x = norm(projPlane(hr, d)), y = cross(x, d), q = b - a;
    float h = fabsf(dot(q, x)) * .5f + r, g = fabsf(dot(q, y)) * .5f + r * .92f;
    return Sec{(a + b) * .5f, x * h, y, g, g, col, M_CLOTH};
  };
  Sec g[34];
  LSec l[34];
  int n = 0;
  vec3 T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z))), dk = T * .82f;  // white cloth is kept below burning out in the sun
  sk.lr = lerpM(.088f, .100f, sat((L.baggy - 1) / .55f)) * lerpM(1.f, bk, .7f) + .019f;
  for (int q = 0; q < 2; q++) {
    sk.la[q] = j[q ? J_HIPR : J_HIPL];
    sk.ld[q] = norm(j[q ? J_KNR : J_KNL] - sk.la[q]);
  }

  if (lod > 1) {  // a small figure: six tubes, a head and whatever has a strong outline
    const bool bare_ = L.skirt || (L.wear & WR_SHORTS);
    vec3 torsoCol = L.wear & WR_VEST ? vec3{.80f, .30f, .04f} : T;
    const float lo = tt == 0 ? 1.06f : tt == 5 ? 1.24f : 1.13f, hem = tt == 3 ? -.10f : tt == 4 ? -.16f : L.skirt ? -.02f : -.09f;
    if (legs) {
      g[n++] = ring(-.16f, .8f, 0, L.pants);
      g[n++] = ring(-.07f, 1.05f, .004f, L.pants);
      g[n++] = ring(.05f, 1, 0, L.pants);
      if (L.skirt) {
        g[0] = ring(.05f, 1.02f, .004f, L.pants);
        g[1] = drape(.45f, .10f, L.pants);
        g[2] = drape(1.05f, .11f, L.pants * .9f);
      }
      if (tt != 3) sk.tube(g, n, 6, 1, 0);
    }
    n = 0;
    if (body) {
      if (tt == 3) {
        g[n++] = drape(.95f, .115f, T * .85f);
        g[n++] = drape(.45f, .115f, T);
      }
      g[n++] = ring(hem, lo, .010f, torsoCol * .92f);
      g[n++] = ring(.14f, lo, .010f, torsoCol);
      g[n++] = ring(.33f, lo, .010f, torsoCol);
      g[n++] = ring(.44f, lo, .006f, T);
      g[n++] = ring(.515f, 1, .002f, T * .9f);
      sk.tube(g, n, 6, 0, 1);
    }
    for (int q = 0; q < 2; q++) {
      if (!(q ? legR : legL)) continue;
      vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], f = norm(j[q ? J_TOER : J_TOEL] - an),
           u = norm(projPlane(kn - an, f)), sd = cross(f, u);
      float w = sat((L.baggy - 1) / .55f), r = lerpM(1.f, bk, .7f);
      vec3 c = L.skirt ? L.trim : L.pants, c2 = bare_ ? (L.skirt ? L.trim : L.skin) : L.pants;
      const LSec e[] = {{0, .080f * r, 1, 1.2f, c, M_CLOTH},
                        {.5f, lerpM(.080f, .098f, w) * r, 1, 1, c, M_CLOTH},
                        {1, lerpM(.064f, .087f, w) * r * (bare_ ? .85f : 1), 1, 1, c2, M_CLOTH},
                        {1.95f, (bare_ ? .040f : lerpM(.057f, .100f, w)) * r, 1.1f, 1, c2, M_CLOTH}};
      limb(sk, hp, kn, an - u * .02f, hr, sd, e, 4, 5, 0, 0);
      vec3 so = an - u * .045f;
      Sec b[] = {{so - f * .07f, sd * .042f, u * .038f, 1, 1, L.shoe, M_CLOTH}, {so + f * .17f - u * .012f, sd * .044f, u * .022f, 1, 1, L.shoe, M_CLOTH}};
      sk.tube(b, 2, 4);
    }
    for (int q = 0; q < 2; q++) {
      if (!(q ? armR : armL)) continue;
      vec3 sh = j[q ? J_SHR : J_SHL] - nu * .02f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f);
      float r = (tt == 0 ? 1.05f : tt == 5 ? 1.4f : 1.2f) * (L.fem ? .88f : 1.f);
      vec3 c = tt == 0 ? (L.longS ? L.top2 : L.skin) : T;
      const LSec e[] = {{0, .050f * r, 1, 1, T, M_CLOTH},
                        {.6f, .054f * r, 1, 1, T, M_CLOTH},
                        {1, .044f * r, 1, 1, c, M_CLOTH},
                        {1.7f, .036f * r, 1, 1, c, M_CLOTH},
                        {1.76f, .034f, 1, 1, L.skin, M_SKIN}};
      limb(sk, sh + in * .03f, el, ha, nu, nu, e, 5, 4, 1, 0);
      vec3 d = norm(ha - el);
      Sec h[] = {{ha - d * .05f, nu * .030f, sf * .028f, 1, 1, L.skin, M_SKIN}, {ha + d * .11f, nu * .030f, sf * .022f, 1, 1, L.skin * .95f, M_SKIN}};
      for (Sec &x : h) {
        x.a = norm(projPlane(sf, d)) * .036f;
        x.b = norm(cross(d, x.a)) * .026f;
      }
      sk.tube(h, 2, 4, 0, 1);
    }
    if (crown) {
      vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw));
      m.X = frame(fw, hu, cross(fw, hu), hd, L.fem ? .95f : 1);
      m.st = S(L.skin, M_SKIN, .55f);
      m.ball({.004f, -.010f, 0}, {.090f, .125f, .074f}, 7, 4);
      m.cyl({-.02f, -.17f, 0}, {-.01f, -.07f, 0}, .055f, .050f, 5, false);
      const float th = L.hairT == 2 ? 1.35f : L.hairT == 3 ? .97f : 1.05f;
      if (L.hatT) {
        m.st = S(L.hat, M_CLOTH, .9f);
        m.ball({-.012f, .062f, 0}, {.110f, L.hatT == 8 ? .16f : .105f, .096f}, 6, 4);
        if (L.hatT > 1 && L.hatT != 5 && L.hatT != 8)
          m.box({L.capBack                    ? -.10f
                 : L.hatT == 4 || L.hatT == 3 ? 0
                                              : .10f,
                 .040f, 0},
                {L.hatT == 3 || L.hatT == 4 ? .15f : .07f, .006f, L.hatT == 3 || L.hatT == 4 ? .14f : .07f});
      }
      if (!L.hatT || L.fem) {
        m.st = S(L.hair, M_CLOTH, .9f);
        m.ball({-.026f, .030f, 0}, {.088f * th, .108f * th, .082f * th}, 6, 4);
        if (L.hairT == 1 || L.hairT == 5) m.ball({-.050f, -.09f, 0}, {.050f, .13f, .078f}, 5, 3);
      }
    }
    m.X = mat4();
    if (body && L.bag == 1) {
      m.X = frame(sf, nu, sr, ch);
      m.st = S(L.bagC, M_CLOTH, .9f);
      m.box({-.175f * bk, -.07f, 0}, {.065f, .185f, .135f});
      m.X = mat4();
    } else if (armR && L.bag > 1 && L.bag < 4) {
      m.X = mTrans(j[J_HAR]) * mQuat(qbasis(norm(flat(hf)), {0, 1, 0}));
      m.st = S(L.bagC, M_PLAIN, .6f);
      m.box({0, -.22f, 0}, {.17f, .14f, .045f});
      m.X = mat4();
    }
    return;
  }

  // ---- hips, legs and shoes
  sk.gather = .5f;
  bool bare = L.skirt;
  vec3 pc = tt == 3 ? T : L.pants;
  if (legs) {  // what a long coat hides has the coat's colour, so nothing dark shows through it in mid stride
    const float V[] = {-.182f, -.165f, -.135f, -.09f, -.03f, .04f, .10f};
    for (float v : V)
      g[n++] = ring(v, (1.02f + lift * (bare || tt == 3 ? 0 : 1.6f) * smooth(-.105f, -.16f, v)) * (v < -.17f ? .72f : 1) * (1 - .10f * smooth(-.03f, .05f, v)), .002f - .004f * smooth(-.03f, .05f, v), pc * (v < -.17f ? .7f : 1));
    for (int i = 0; i < n; i++) g[i].fold = .06f;
    sk.fine = 1;
    sk.tube(g, n, sg);
    if (!bare && L.topT != 3 && Q) {
      sk.ribbon(5, 6, 0, 0, .012f, .012f, pc * .7f);
    }
  }
  if (!legs && !bare && !(L.wear & WR_SHORTS)) sk.seed += 1.9f;  // the cloth falls as if they had been there
  for (int q = 0; q < 2 && legs; q++) {
    if (!(q ? legR : legL)) continue;
    vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], to = j[q ? J_TOER : J_TOEL], leg = norm(an - kn), f = norm(to - an),
         uf = an - j[q ? J_SOR : J_SOL];
    float ul = len(uf);
    uf = ul > .06f && ul < .105f ? uf / ul : -leg;
    uf = norm(projPlane(uf, f));
    vec3 sd = cross(f, uf);
    float b = L.baggy, w = sat((b - 1) / .55f), th = lerpM(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f);
    const bool own = L.trim.x == L.skin.x || (L.trim.x > L.trim.z * 1.25f && dot(L.trim, vec3{.3f, .55f, .15f}) > .8f * dot(flesh, vec3{.3f, .55f, .15f}));  // bare, or tights in the colour of skin: then of this skin
    vec3 c = bare ? (own ? flesh : L.trim) : L.pants;
    Mat mt = bare && own ? M_SKIN : M_CLOTH;
    float bend_ = 1 - dot(norm(kn - hp), leg);
    n = 0;
    auto sec = [&](float t, float r, float fr, float kr, float sh) { l[n++] = {t, r, fr, kr, (tt == 3 && t < .7f ? T : c) * sh, mt}; };
    vec3 a0 = hp - norm(kn - hp) * .05f + hf * -.004f, end = an - uf * (bare ? -.01f : lerpM(.030f, .046f, w)) + f * (bare ? 0 : .012f * w);
    auto lr = [&](float x, float y) { return lerpM(x, y, w) * th; };
    const bool sh_ = L.wear & WR_SHORTS;
    if (bare || sh_) {
      if (sh_) {
        c = flesh;
        mt = M_SKIN;
        end = an + uf * .01f;
      }
      const float mus = (L.fem ? .94f : 1.f) * lerpM(1.f, bk, .6f);
      sec(0, .078f * mus, 1, 1.05f, 1);
      sec(.35f, .076f * mus, 1.06f, 1.03f, 1);
      sec(.65f, .064f * mus, 1.10f, 1, 1);
      sec(.86f, .053f * mus, 1.10f, 1, 1);
      sec(.95f, .0500f * mus, 1.14f, .92f, 1);
      sec(1.02f, .0490f * mus, 1.20f, .86f, 1);
      sec(1.09f, .0465f * mus, 1.10f, .95f, 1);
      sec(1.20f, .0480f * mus, .98f, 1.22f, 1);
      sec(1.36f, .0510f * mus, .88f, 1.40f, 1);
      sec(1.52f, .0460f * mus, .88f, 1.32f, 1);
      sec(1.70f, .0360f * mus, .94f, 1.12f, 1);
      sec(1.86f, .0300f * mus, 1, 1.12f, 1);
      sec(1.94f, .0325f * mus, 1, 1.10f, 1);
      sec(2, .0315f * mus, 1.05f, 1.10f, 1);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, 1);
    }
    if (sh_) {
      n = 0;
      c = L.pants;
      mt = M_CLOTH;
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .084f * th, .95f, 1.38f, 1);
      sec(.3f, lr(.090f, .098f), 1, 1.17f, 1);
      sec(.65f, lr(.086f, .104f), 1.05f, 1, 1);
      sec(.95f, lr(.082f, .110f), 1.08f, 1, .98f);
      sec(1.02f, lr(.083f, .112f), 1.08f, 1, .88f);
      limb(sk, a0, kn, end, hr, sd, l, n, Q ? 14 : 8, 1, 2);
    } else if (!bare) {
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .083f * th, .95f, 1.38f, 1);
      sec(.26f, lr(.088f, .096f), 1.0f, 1.17f, 1);
      sec(.55f, lr(.080f, .098f), 1.05f, 1, 1);
      if (Q) sec(.80f, lr(.070f, .092f), 1.04f, 1, 1);
      sec(.92f, lr(.0635f, .086f), 1.08f + .06f * bend_, .98f - .1f * bend_, 1.02f);
      sec(1.0f, lr(.0610f, .084f), 1.13f + .12f * bend_, .93f - .2f * bend_, 1.05f);
      sec(1.08f, lr(.0600f, .084f), 1.08f + .06f * bend_, .97f - .12f * bend_, 1.0f);
      if (Q) sec(1.2f, lr(.062f, .088f), 1, 1.04f, .98f);
      sec(1.45f, lr(.059f, .092f), .96f, 1.1f, .98f);
      if (Q) {
        float z = w * .0035f + .0006f;
        sec(1.60f, lr(.057f, .095f), 1, 1.03f, 1);
        sec(1.70f, lr(.056f, .095f) + z * .6f, 1.02f, 1.05f, 1.02f);
        sec(1.745f, lr(.0555f, .094f) - z * .4f, 1.04f, 1.0f, .95f);
        sec(1.80f, lr(.055f, .097f) + z * .3f, 1.0f, 1.08f, 1.02f);
        sec(1.85f, lr(.055f, .098f) + z * .3f, 1.10f, 1.02f, 1);
        sec(1.89f, lr(.0555f, .098f) - z * .3f, 1.12f, 1.0f, .95f);
      }
      sec(1.95f, lr(.057f, .101f), 1.14f, 1.03f, 1);
      sec(2.0f, lr(.057f, .102f), 1.17f, 1.02f, .92f);
      sk.fine = Q == 2 ? 3 : Q ? 2 : 1;
      sk.seed += q * 1.9f;
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 24 : Q ? 14 : 8, 1, 2);
      if (Q == 2 && fabLeg == 1)
        for (float o : {.012f, -.012f}) sk.ribbon(1, n - 1, (q ? 0 : .5f) + o * .35f, (q ? 0 : .5f) + o * .35f, .0007f, .0007f, vec3{.42f, .30f, .15f}, .0012f);  // topstitching
      sk.fine = 1;
      if (L.stripes && Q)
        for (float o : {-.022f, .022f}) sk.ribbon(2, n - 1, (q ? 0 : .5f) + o, (q ? 0 : .5f) + o, .008f, .008f, L.trim);
    }
    Finish pal[C_N];
    pal[C_SHOE] = S(L.shoe, L.shoeT == 1 ? M_PLAIN : M_CLOTH, L.shoeT == 1 ? .35f : .8f);
    pal[C_SOLE] = S(L.sole, M_PLAIN, .7f);
    pal[C_TRIM] = S(L.trim, M_CLOTH, .8f);
    pal[C_LACE] = S(dot(L.shoe, vec3{.3f, .55f, .15f}) < .22f ? L.sole * .92f : L.shoe * .72f, M_CLOTH, .9f);
    pal[C_WHITE] = S(0xeee9dc, M_CLOTH, .9f);
    sk.fab = fabLeg;
    stamp(m, *kit.shoes, frame(f, uf, sd, an, L.fem ? .90f : 1), pal);
  }
  if (L.skirt && legs) {
    n = 0;
    const float in = tt == 0 ? 0 : .012f;  // under a jacket it lies close
    const float v0 = (tt == 0 ? -.02f : tt == 1 ? -.075f : tt == 2 || tt == 3 ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : -.055f) + .022f;
    g[n++] = ring(v0 + .05f, .86f, -.006f, L.pants * .8f);
    g[n++] = ring(v0, .97f, .002f - in, L.pants);
    if (v0 > -.03f) g[n++] = ring(-.06f, 1.0f, .006f - in, L.pants);
    for (int i = 0; i < n; i++) g[i].fold = .02f;
    for (float t : {.18f, .35f, .50f, .65f, .80f, .92f, 1.12f}) g[n] = drape(t, .085f + .022f * t, L.pants * (t > 1.1f ? .9f : 1)), g[n++].fold = .35f + .35f * t;
    sk.fine = Q == 2 ? 2 : 1;
    sk.lap = Q ? n : 0;
    sk.ll = .42f;
    sk.tube(g, n, sg + 2, 1, 2);
    sk.lap = 0;
    sk.fine = 1;
  }

  // ---- torso
  const bool tied = L.wear & WR_TIE, shirt = tied || (tt == 2 && (L.wear & WR_BADGE)), brass = L.wear & WR_BRASS, lapels = tt == 4 || (tt == 3 && !brass), tee = tt == 0 && !tied, standup = !shirt && !lapels && (tt == 2 || tt == 3 || tt == 6);
  const float sleeve = tee ? 1.04f : tt == 0 ? 1.10f : tt == 5 ? 1.36f : tt == 1 ? 1.18f : tt == 6 ? 1.14f : tt == 4 ? 1.08f : 1.14f;
  float lo = 1, ex = .008f;
  const float *V;
  int nv;
  static const float VT[] = {-.125f, -.09f, -.04f, .03f, .10f, .18f, .26f, .33f, .39f, .425f, .443f, .458f, .474f, .490f},
                     VS[] = {-.13f, -.06f, .03f, .12f, .22f, .32f, .40f, .445f, .475f, .500f};
  V = Q ? VT : VS;
  nv = Q ? 14 : 10;
  const float vTee = L.fem ? .486f : .497f;  // the neckline of a tee
  n = 0;
  float sv[34];  // the height of every section, where something may be laid on it
  int jt = 0;
  float hem = tt == 0 ? (L.skirt ? -.02f : -.090f) : tt == 1 ? -.075f : tt == 2 || tt == 3 ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : tt == 6 ? -.055f : 0;
  lo = tt == 0 ? 1.03f : tt == 1 ? 1.07f : tt == 2 ? 1.07f : tt == 3 ? 1.07f : tt == 4 ? 1.05f : tt == 5 ? 1.12f : 1.06f;
  ex = tt == 5 ? .022f : tt == 0 ? .005f + .007f * (L.baggy > 1.3f) : .010f;
  const vec3 linen{.56f, .555f, .54f}, under = tt == 4 ? linen : L.top2 * std::min(1.f, .55f / std::max(L.top2.x, std::max(L.top2.y, L.top2.z)));  // what shows between the lapels
  sk.fab = lod < 2 ? fabTop : -1;
  if (tt == 3) {
    for (float t : {.98f, .72f, .46f}) sv[n] = -9, g[n++] = drape(t, .108f * lerpM(1.f, bk, .8f) + .014f * t, T * (t > .9f ? .85f : 1));
  }
  if (tt == 5 && Q) {
    const int K = 8;
    for (int i = 0; i <= K; i++) {
      float v = lerpM(-.045f, .455f, (float)i / K);
      Sec c = ring(v, lo, i && i < K ? .012f : .004f, T * .74f);
      g[n++] = c;
      if (i < K) {
        for (float o : {.3f, .7f}) g[n++] = ring(v + .0625f * o, lo, ex, T * 1.03f);
      }
    }
    g[n++] = ring(.472f, 1.18f, .020f, T);
    g[n++] = ring(.500f, 1.22f, .026f, T);
    g[n++] = ring(.528f, 1.24f, .024f, T);
    jt = n - 1;
    g[n++] = ring(.533f, 1.05f, .012f, T * .7f);
    g[n++] = ring(.505f, 1.00f, .004f, T * .40f);
  } else {
    if ((tt == 1 || tt == 6) && Q) {
      sv[n] = hem - .012f, g[n++] = over(ring(hem - .012f, 1.03f, .004f, dk), hem);
      sv[n] = hem + .028f, g[n++] = over(ring(hem + .028f, 1.03f, .005f, dk), hem + .03f);
    }  // ribbed waistband
    for (int i = 0; i < nv; i++) {
      float v = std::max(V[i], hem + .012f * i * (V[i] < hem));
      if (i && V[i] < hem) continue;
      float r = ex;
      if (tt == 0) r += (.012f - .012f * lift) * (L.fem ? .30f : .65f) * smooth(.10f, -.06f, v) + (L.fem ? .021f : .014f) * expf(-(v - .12f) * (v - .12f) * 110);
      if (tt == 1 || tt == 6) r += .016f * expf(-(v - .02f) * (v - .02f) * 180);
      if (tt == 4) r += .014f * smooth(.02f, -.17f, v);
      if (L.skirt) r += .008f * smooth(.02f, -.05f, v);
      if (v > .47f) r *= .45f;
      if (tee && i == nv - 1) v = vTee;
      sv[n] = v;
      g[n++] = over(ring(v, v > .47f ? lerpM(lo, 1.f, .7f) : lo, r, (lapels && v > .485f ? under : T) * (v < hem + .01f && tt != 3 ? .88f : 1)), v);
    }
    if (!tee && V[nv - 1] < .5f) sv[n] = .505f, g[n++] = ring(.505f, 1.02f, .002f, lapels ? under : T);
    jt = n - 1;
    if (!tee && !standup && tt != 1) sv[n] = 9, g[n++] = ring(.500f, .985f, 0, (lapels ? under : T) * .60f);  // the neck comes out of something dark
    if (standup) {  // stand-up collar, and its lining
      g[n++] = ring(.516f, 1.08f, .007f, T);
      g[n++] = ring(.531f, 1.10f, .008f, T * .97f);
      jt = n - 1;
      g[n++] = ring(.534f, 1.06f, .006f, T * .9f);
      g[n++] = ring(.529f, 1.03f, .003f, T * .7f);
      g[n++] = ring(.506f, .98f, .000f, T * .5f);
    }
  }
  const int tops = tt == 5 ? 0 : jt - (standup ? 2 : 0);  // the last section things are laid on
  sk.lap = Q ? 6 : 0;
  sk.ll = tt == 3 ? .42f : .24f;
  if (L.skirt || tt == 3) sk.lr += .011f;  // over the skirt, not into it
  const float am = lerpM(1.f, bk, .6f) * (L.fem ? .90f : 1.f);
  const float tuck = L.fem ? .013f : .008f, drop = L.fem ? .030f : .027f;  // cloth sits a little inside the joint
  if (lod < 2) {  // shoulders and sleeves are one piece of cloth
    sk.fine = tt == 5 ? (Q == 2 ? 2 : 1) : Q == 2 ? 3 : Q ? 2 : 1;
    sk.weld = tt == 5 ? .036f : .046f;
    sk.level0 = tt == 5 ? .0f : .10f, sk.level1 = tt == 5 ? .30f : .45f, sk.sink = tt == 5 ? .0060f : .0030f;
    sk.dive0 = tt == 5 && Q < 2 ? -.62f : -1.02f, sk.dive1 = tt == 5 && Q < 2 ? -.14f : -.46f;
    static const float VK[] = {.08f, .20f, .30f, .36f, .40f, .425f, .443f, .458f, .474f, .490f, .505f};
    Sec c[11];
    for (int i = 0; i < 11; i++) c[i] = ring(VK[i], VK[i] > .47f ? lerpM(lo, 1.f, .7f) : lo, VK[i] > .47f ? ex * .45f : ex, T);
    sk.setTrunk(c, 11);
    for (int q = 0; q < 2; q++) {
      const vec3 sh = j[q ? J_SHR : J_SHL] - nu * drop + sr * ((q ? -1.f : 1.f) * tuck), el = j[q ? J_ELR : J_ELL], r0 = ch + nu * .040f + sr * (q ? .080f : -.080f), e = lerpM(sh, el, .25f), b = armBend(r0, sh, e);
      const float r = am * (tee ? 1.f : sleeve);
      sk.arm[q] = tee ? Skin::Arm{{r0, (r0 + b * 2 + e) * .25f, e, el}, {.034f * r, .0545f * r, .0585f * r, .066f * r}} : Skin::Arm{{r0, (r0 + b * 2 + e) * .25f, e, el}, {.032f * r, .0508f * r, .0525f * r, .0455f * r}};
    }
    sk.setArms();
    sk.joins = 1;
  }
  if (legs && !arms) return;
  sk.keep = true;
  if (body) sk.tube(g, n, sg + 2, tt == 1 || tt == 6 ? 1 : 2, tt == 1 ? 2 : 1);
  sk.joins = 0;
  sk.keep = false;
  sk.lap = 0;
  const int ts = sk.sub_;
  if ((L.wear & WR_APRON) && Q && body) {
    Sec c[] = {drape(.30f, .152f, L.trim), drape(.74f, .134f, L.trim)};
    sk.apron(7, c, 2, L.trim);
  }
  int bot = tt == 3 ? 2 : 0;
  auto lay = [&](float u, float v, float lift, bool bare_ = false, vec3 *out = nullptr) {  // a place on the coat as it hangs, u as for ribbons
    vec3 p, nn;
    const bool bare = tops <= bot || lod > 1;
    Sec c;
    vec3 rad;
    if (bare || v > .485f) {
      c = ring(v, v > .47f ? lerpM(lo, 1.f, .7f) : lo, v > .47f ? ex * .45f : ex, T);
      const float a = u * TAU, y = sinf(a);
      rad = c.a * cosf(a) + c.b * (y * (y > 0 ? c.f : c.k));
    }
    if (bare) {
      p = c.c + rad;
      nn = norm(rad);
    } else {
      int i = bot;
      while (i < tops - 1 && sv[i + 1] < v) i++;
      const float x = clampf((v - sv[i]) / std::max(1e-4f, sv[i + 1] - sv[i]), 0, 1) * ts, uu = (u - floorf(u)) * (sk.tw - 1);
      const int r = std::min((int)x, ts - 1), k = std::min((int)uu, sk.tw - 2);
      const float y2 = x - r, x2 = uu - k;
      const vec3 *A = sk.TP + (i * ts + r) * sk.tw + k, *B = sk.TN + (i * ts + r) * sk.tw + k;
      p = lerpM(lerpM(A[0], A[1], x2), lerpM(A[sk.tw], A[sk.tw + 1], x2), y2);
      nn = lerpM(lerpM(B[0], B[1], x2), lerpM(B[sk.tw], B[sk.tw + 1], x2), y2);
      if (v > sv[tops]) p += nu * (v - sv[tops]);
      nn = norm(nn);
      if (v > .485f) nn = norm(lerpM(nn, norm(rad), .8f * smooth(.485f, .505f, v)));
    }
    if (v > .25f && v < .51f && !bare_) sk.emerge(p, nn);
    if (out) *out = nn;
    return p + nn * lift;
  };
  float wideV = -99, wideW = 0;
  auto across = [&](float x, float v) {  // u of a place so many metres to the right of the buttons
    if (v != wideV) wideV = v, wideW = len(ring(v, lo, ex, T).a);
    const float w = wideW;
    return .25f - asinf(clampf(x / w, -.97f, .97f)) / TAU;
  };
  auto on_ = [&](float x, float v, float lift) { return lay(across(x, v), v, lift); };
  auto patch = [&](int len_, int K, auto &&P, vec3 col, float edge = .80f, float side_ = 1) {  // a piece of cloth over the unit square; the last column is its turned edge
    vec3 q[33 * 9];
    const int w = K + 1;
    for (int i = 0; i <= len_; i++)
      for (int k = 0; k <= K; k++) q[i * w + k] = P((float)i / len_, (float)k / K);
    const uint32_t b0 = (uint32_t)m.out->v.size();
    for (int i = 0; i <= len_; i++)
      for (int k = 0; k <= K; k++) {
        const vec3 p = q[i * w + k], o = p - ch;
        vec3 nn = cross(q[std::min(i + 1, len_) * w + k] - q[std::max(i - 1, 0) * w + k], q[i * w + std::min(K, k + 1)] - q[i * w + std::max(0, k - 1)]);
        nn = dot(nn, nn) < 1e-18f ? sf : norm(nn);
        if (dot(nn, o - nu * (dot(o, nu) - .02f)) * side_ < 0) nn = -nn;
        sk.put(p, nn, {.06f * k / K, .3f * i / len_}, col * (k == K ? edge : 1), M_CLOTH);
      }
    for (int i = 0; i < len_; i++)
      for (int k = 0; k < K; k++) {
        const uint32_t e = b0 + i * w + k;
        m.tri(e, e + 1, e + w + 1);
        m.tri(e, e + w + 1, e + w);
      }
  };
  auto piece = [&](int len_, auto &&P, vec3 col) {  // a strip four points wide
    patch(len_, 3, [&](float s, float f) { return P(s, (int)(f * 3 + .5f)); }, col);
  };
  auto seam = [&](float x0, float v0, float x1, float v1, float w, vec3 col, float lift = .003f, int len_ = 6) {  // a narrow band from one place on the front to another
    const float dx = v1 - v0, dv = x0 - x1, l = w / (sqrtf(dx * dx + dv * dv) + 1e-6f);
    patch(len_, 2, [&](float s, float f) { return on_(lerpM(x0, x1, s) + dx * l * (f * 2 - 1), lerpM(v0, v1, s) + dv * l * (f * 2 - 1), f > .3f && f < .7f ? lift : lift * .55f); }, col, 1.f);
  };
  auto button = [&](float x, float v, float r, vec3 col) {
    const vec3 p = on_(x, v, .0045f), o = norm(on_(x, v, .02f) - p), a = norm(projPlane(nu, o));
    m.X = frame(o, a, cross(o, a), p);
    m.st = S(col, M_PLAIN, .4f);
    m.ball({0, 0, 0}, {r * .45f, r, r}, 8, 4);
    m.X = mat4();
  };
  auto webbing = [&](std::initializer_list<vec3> p, float w, vec3 col) {  // a strap lying on the clothes: places as u, v and lift
    const int k0 = (int)p.size(), N_ = Q == 2 ? 30 : 14;
    const vec3 *q = p.begin();
    vec3 c[33], cn[33];
    float own[33], up_[33];
    for (int i = 0; i <= N_; i++) {
      const float x = (float)i / N_ * (k0 - 1);
      const int i1 = std::min((int)x, k0 - 2);
      const float t = x - i1;
      const vec3 a = q[std::max(0, i1 - 1)], b = q[i1], c_ = q[i1 + 1], d = q[std::min(k0 - 1, i1 + 2)], e = b + (c_ - a + (a * 2 - b * 5 + c_ * 4 - d + (b * 3 - c_ * 3 + d - a) * t) * t) * (.5f * t);
      c[i] = lay(e.x, e.y, 0, true, &cn[i]);
      up_[i] = e.z * (w > .015f ? .66f : .52f) + .9f * std::max(0.f, e.z - .014f) + (lapels ? .007f : 0.f) + (w < .008f && L.bag == 1 ? .0075f : 0.f);
      own[i] = sk.trunkAt(c[i], cn[i]);
      sk.ride(c[i], cn[i], own[i], up_[i]);
    }
    for (int it = 0; it < 8; it++) {  // it is stretched, so it takes no corners
      vec3 r[33];
      for (int i = 0; i <= N_; i++) r[i] = i && i < N_ ? c[i] * .5f + (c[i - 1] + c[i + 1]) * .25f : c[i];
      for (int i = 1; i < N_; i++) c[i] = r[i], sk.ride(c[i], cn[i], own[i], up_[i]);
    }
    patch(N_, 3, [&](float s, float f) {
      const int i = (int)(s * N_ + .5f), k = (int)(f * 3 + .5f);
      const vec3 d = norm(c[std::min(N_, i + 1)] - c[std::max(0, i - 1)]), o = norm(projPlane(cn[i], d));
      vec3 p = c[i] + cross(d, o) * (w * (k / 1.5f - 1)), pn;
      sk.ride(p, pn, own[i], up_[i] + (k == 1 || k == 2 ? .0016f : 0.f));
      return p;
    }, col);
  };
  const float fx = L.fem ? .88f : 1.f, gorge = .446f, deep = tt == 3 ? .30f : .15f;
  auto roll = [&](float v) { return (.004f + .054f * powf(sat((v - deep) / (.495f - deep)), .85f)) * fx; };  // where the lapel turns over
  auto shirtCollar = [&](vec3 col) {  // a band round the neck, and the two leaves folded over it
    auto top = [](float s) { return lerpM(.529f, .514f, smooth(.30f, 1.f, s)); };
    for (float o : {-1.f, 1.f}) {
      patch(12, 2, [&](float s, float f) { return lay(.25f - o * lerpM(.50f, .008f, s), lerpM(.492f, top(s), f), .0012f - .0036f * f); }, col * .92f, 1.f, -1.f);
      patch(18, 4, [&](float s, float f) {
        const float tip = powf(sat((s - .45f) / .55f), 1.7f), t0 = top(s), f1 = std::min(1.f, f * 1.334f), of = .25f - o * (lerpM(.50f, .010f, s) + .052f * tip * f1), a = .25f - o * lerpM(.50f, .010f, s);
        const vec3 hi = lay(a, t0, -.0020f), low = lay(of, t0 - lerpM(lerpM(.025f, .032f, smooth(.25f, .6f, s)), lapels ? .038f : .046f, tip), f == 1 ? .0032f : .0062f);
        return lerpM(hi, low, f1) + norm(low - ch - nu * dot(low - ch, nu)) * (.0045f * sinf(f1 * 2.7f));
      }, col, .74f);
    }
  };
  auto necktie = [&](float end, vec3 col) {
    const bool point = end < .10f;
    auto wide = [&](float s) {  // a tie under a jacket narrows with the opening, so its end stays beneath the lapels
      const float w = lerpM(.0110f, point ? .0370f : .0290f, powf(s, .75f)) * fx;
      return point ? w * (smooth(1.0f, .93f, s) * .96f + .04f) : std::min(w, roll(lerpM(.486f, end, s)) + .003f * fx);
    };
    auto blade = [&](float s, float f, float up_) {
      const float x = f * 2 - 1, v = lerpM(.486f, end, s);
      return on_(x * wide(s), v, .0045f + .0035f * (1 - x * x) - .0030f * expf(-x * x * 9) * smooth(.22f, 0, s) + up_);
    };
    patch(20, 6, [&](float s, float f) { return blade(s, f, 0); }, col, 1.f);
    if (Q == 2 && (faceHash(L) >> 7) % 3)  // stripes
      for (int i = 0; i < (point ? 9 : 8); i++) {
        const float s0 = .06f + .105f * i;
        patch(1, 6, [&](float s, float f) { return blade(clampf(s0 + s * .022f + (f - .5f) * (.05f + .12f * s0), 0, 1), f, .0019f); }, lerpM(col, vec3{.55f, .52f, .45f}, .55f), 1.f);
      }
    patch(6, 6, [&](float s, float f) {
      const float x = f * 2 - 1;
      return on_(x * lerpM(.0190f, .0115f, s) * fx, lerpM(.519f, .481f, s), .003f + (.0125f - .002f * s) * sqrtf(std::max(0.f, 1 - x * x)) * smooth(-.25f, .15f, s) * smooth(1.25f, .85f, s));
    }, col * 1.04f, 1.f);
  };
  if (!Q && lod < 2 && lapels && body) {  // from farther off: a wedge of shirt, and a tie on it
    patch(4, 2, [&](float s, float f) { const float v = lerpM(.495f, deep, s); return on_((f * 2 - 1) * roll(v), v, .005f); }, under, 1.f);
    if (tt == 4) patch(4, 2, [&](float s, float f) { return on_((f * 2 - 1) * lerpM(.012f, .020f, s) * smooth(1.04f, .9f, s), lerpM(.485f, deep, s), .010f); }, L.trim, 1.f);
  }
  if (!Q && lod < 2 && tied && body) patch(6, 2, [&](float s, float f) { return on_((f * 2 - 1) * lerpM(.012f, .034f, s), lerpM(.490f, .05f, s), .009f); }, L.trim, 1.f);
  if (tee && L.hero && body) sk.print(6, 8, .75f - .115f, .75f + .115f, Kit::tBoard);
  if (Q && body) {
    if (!lapels && !shirt && tt != 0 && tt != 1 && !L.open) {  // a zip in its placket
      sk.ribbon(bot, jt, .25f, .25f, .0105f, .0105f, T * .84f, .0024f);
      sk.ribbon(bot, jt, .25f, .25f, .0030f, .0030f, tt == 3 ? T * .5f : vec3{.40f, .40f, .41f}, .0040f);
    }
    if (tt == 1) {
      sk.ribbon(2, 5, .165f, .20f, .004f, .004f, T * .68f);
      sk.ribbon(2, 5, .335f, .30f, .004f, .004f, T * .68f);
    }
    if (tt == 3)
      for (float o : {.13f, .37f}) sk.ribbon(4, 5, o, o, .055f, .055f, T * .8f, .006f);
    if (tt == 0 && !tied) {
      sk.fine = 1;
      Sec c[] = {ring(vTee - .011f, 1.03f, .0066f, dk), ring(vTee - .008f, 1.03f, .0088f, dk), ring(vTee + .004f, 1.01f, .0070f, dk), ring(vTee + .007f, 1.00f, .0036f, dk), ring(vTee + .001f, .97f, .0000f, dk * .8f)};
      for (Sec &x : c) x.fold = .02f;
      sk.tube(c, 5, sg, 0, 0);
    } else if (lapels) {
      const float o0 = tt == 3 ? .0025f : .0f;
      sk.fab = tt == 4 ? 0 : 5;
      patch(28, 8, [&](float s, float f) { const float v = lerpM(.500f, deep, s); return on_((f * 2 - 1) * (roll(v) + .012f), v, .0024f); }, under, 1.f);
      if (tt == 4) {
        shirtCollar(linen);
        sk.fab = 6;
        necktie(deep, L.trim);
      }
      sk.fab = fabTop;
      const vec3 lc = T * (tt == 4 ? 1.06f : .96f);
      for (float o : {-1.f, 1.f}) {
        patch(20, 5, [&](float s, float f) {  // lapel
          const float v0 = lerpM(gorge, deep, s), w = (.070f + .008f * (tt == 3)) * fx * powf(1 - s, .58f) + .001f, f1 = std::min(1.f, f * 1.25f), v = v0 + .016f * f1 * smooth(.32f, 0, s);
          return on_(o * (roll(v0) - .002f + w * f1), v, f == 1 ? .0030f : o0 + .0092f + .0030f * sinf(f1 * 3.1f));
        }, lc, .62f);
        const float ag = asinf(roll(gorge) / len(ring(gorge, lo, ex, T).a)) / TAU;
        patch(20, 5, [&](float s, float f) {  // and collar
          const float f1 = std::min(1.f, f * 1.25f), W = lerpM(.024f, .038f, smooth(.74f, .98f, s)) * f1, turn = smooth(.50f, .98f, s), vi = lerpM(.519f, gorge + .003f, smooth(.28f, 1, s)), of = lerpM(.50f, ag, s) + W * .92f * turn / .72f;
          return lay(.25f - o * of, vi + W * lerpM(-1.f, .52f, turn), f == 1 ? .0030f : o0 + lerpM(.0030f, .0080f, smooth(0, .4f, f1)) + .0032f * turn);
        }, lc * (tt == 3 ? .92f : 1.f), .62f);
      }
      // the front edge below them, buttons and pockets
      seam(.003f, deep + .012f, .006f, hem + .012f, .0022f, T * .45f, .0030f, 10);
      const vec3 horn = tt == 4 ? T * .45f + vec3{.012f, .010f, .008f} : vec3{.10f, .065f, .040f};
      if (tt == 4)
        for (float v : {.118f, .040f}) button(-.008f, v, .0078f, horn);
      else
        for (float v : {.255f, .150f, .045f})
          for (float o : {-1.f, 1.f}) button(o * .045f, v, .0105f, horn);
      for (float o : {-1.f, 1.f})
        patch(9, 4, [&](float s, float f) { return on_(o * lerpM(.050f, .128f, s) * fx, .012f + .006f * s - .040f * std::min(1.f, f * 1.334f), f == 1 ? .0012f : tt == 3 ? .0080f : .0052f); }, T * .97f, .58f);
      if (tt == 4) {
        seam(-.076f * fx, .318f, -.126f * fx, .328f, .0065f, T * 1.08f, .0044f, 4);
        if (!L.fem && (faceHash(L) >> 11) % 3 == 0) patch(4, 3, [&](float s, float f) { return on_(-lerpM(.083f, .119f, s) * fx, .325f + .007f * s + (f * .024f) * (.55f + .45f * fabsf(sinf(s * 6.3f))), .0052f); }, linen, .9f);
      }
    } else if (L.open && tt != 1) {
      sk.fab = 0;
      patch(32, 6, [&](float s, float f) { return lay(.25f + (f * 2 - 1) * lerpM(.075f, .046f, s), lerpM(.500f, hem + .01f, s), .0032f); }, L.top2, 1.f);
      sk.fab = fabTop;
      for (float o : {-1.f, 1.f})
        patch(32, 4, [&](float s, float f) { return lay(.25f + o * (lerpM(.066f, .040f, s) + std::min(1.f, f * 1.334f) * .024f), lerpM(.500f, hem, s), f == 1 ? .0015f : f == 0 ? .0035f : .0085f); }, T * .92f, .75f);
    }
    if (shirt) {  // collar, buttons, pockets and what goes with them
      const bool cop = !tied;
      const vec3 c = T * 1.05f;
      patch(20, 2, [&](float s, float f) {
        const float v = lerpM(hem + .006f, .488f, s), x = (f * 2 - 1) * .0125f;
        const Sec r = ring(v, lo, ex, T);
        const float want = fabsf(x) / len(r.a);
        float lo_ = 0, hi_ = want;
        for (int i = 0; i < 12; i++) {
          const float m_ = (lo_ + hi_) * .5f;
          (lerpM(m_, powf(m_, .58f), r.sq) < want ? lo_ : hi_) = m_;
        }
        return lay(.25f - sgn(x) * asinf(hi_) / TAU, v, f > .3f && f < .7f ? .0026f : .0014f);
      }, T, 1.f);
      for (int i = 0; i < 7; i++) button(0, .455f - .083f * i, .0052f, cop ? vec3{.30f, .24f, .10f} : vec3{.50f, .49f, .46f});
      for (float o : {-1.f, 1.f}) {
        if (o > 0 && !cop) break;
        patch(5, 4, [&](float s, float f) { return on_(o * lerpM(.048f, .108f, s) * fx, .372f - (cop ? .026f + .010f * (1 - fabsf(s * 2 - 1)) : .070f) * std::min(1.f, f * 1.334f), f == 1 ? .0010f : .0032f); }, c * .97f, .62f);
        if (cop) button(o * .078f * fx, .345f, .0050f, {.30f, .24f, .10f});
      }
      if (tied) necktie(.035f, L.trim);
      shirtCollar(T * 1.08f);
    } else if (standup && tt != 3) {
      for (float o : {-1.f, 1.f}) seam(o * .070f * fx, .085f, o * .102f * fx, -.015f, .0045f, T * .66f, .0030f, 5);
    }
    sk.fab = fabTop;
  }
  if (tt == 1 && L.hatT != 5 && body) {  // hood lying on the shoulders
    static const float H[][4] = {{.022f, .452f, .100f, .010f}, {.058f, .476f, .084f, .020f}, {.090f, .500f, .036f, .029f}, {.092f, .508f, -.028f, .036f}, {.056f, .502f, -.082f, .044f}, {0, .490f, -.106f, .050f}};
    const int NH = Q == 2 ? 25 : 13;
    auto key = [&](int k) {
      const int a = std::max(0, std::min(10, k)), e = a <= 5 ? a : 10 - a;
      return vec4{H[e][0] * (a <= 5 ? 1.f : -1.f), H[e][1], H[e][2], H[e][3]};
    };
    for (int i = 0; i < NH; i++) {
      const float x = 10.f * i / (NH - 1), t = x - floorf(x);
      const vec4 a = key((int)x - 1), b = key((int)x), c = key((int)x + 1), d = key((int)x + 2);
      auto cr = [&](float p, float q, float r, float s_) { return q + .5f * t * (r - p + t * (2 * p - 5 * q + 4 * r - s_ + t * (3 * (q - r) + s_ - p))); };
      g[i] = Sec{};
      g[i].c = ch + sr * (cr(a.x, b.x, c.x, d.x) * lerpM(1.f, bk, .5f)) + nu * (cr(a.y, b.y, c.y, d.y) - .36f) + sf * cr(a.z, b.z, c.z, d.z);
      g[i].col = T * .97f;
      g[i].a = {cr(a.w, b.w, c.w, d.w), 0, 0};
      g[i].fold = .55f;
    }
    for (int i = 0; i < NH; i++) {
      vec3 d = norm(g[std::min(NH - 1, i + 1)].c - g[std::max(0, i - 1)].c), o = norm(projPlane(nu + norm(g[i].c - ch - nu * .14f) * .5f, d));
      const float r = g[i].a.x;
      g[i].a = norm(cross(d, o)) * r;
      g[i].b = o * r * .80f;
    }
    sk.fine = 1;
    sk.tube(g, NH, Q == 2 ? 14 : 8);
    if (Q)
      for (float o : {-1.f, 1.f}) {
        vec3 nn = sf;
        m.st = S(0xdedace, M_CLOTH);
        m.cyl(ch + sr * (o * .034f) + nu * .10f + nn * .118f * bk, ch + sr * (o * .040f) - nu * .06f + nn * .150f * bk, .0035f, .0035f, 5);
      }
  }

  // ---- what is underneath, when there is nothing between
  if ((L.wear & WR_NUDITY) && lod < 2) {
    const vec3 gf = pv + hf * .085f - up * .045f;
    m.X = frame(hf, up, hr, gf);
    m.st = S(flesh, M_SKIN, .55f);
    if (L.fem) {
      m.roundBox({.010f, -.005f, 0}, {.018f, .014f, .026f}, .012f);
      m.st = S(flesh * .70f, M_SKIN, .6f);
      m.roundBox({.024f, -.006f, 0}, {.003f, .010f, .002f}, .002f);
    } else {
      m.roundBox({.010f, -.015f, 0}, {.020f, .017f, .024f}, .014f);
      m.cyl({.055f, -.020f, 0}, {.185f, .020f, 0}, .021f, .016f, 8);
      m.cyl({.185f, .020f, 0}, {.210f, .026f, 0}, .016f, .012f, 8);
      m.roundBox({.018f, -.060f, 0}, {.020f, .018f, .022f}, .016f);
    }
    m.X = mat4();
  }

  // ---- arms and hands
  sk.gather = 1;
  sk.fine = 1;
  vec3 slv = tee ? (L.longS ? L.top2 : flesh) : T;
  Mat sm = tee && !L.longS ? M_SKIN : M_CLOTH;
  float wide = tee && !L.longS ? .97f : tee ? 1.03f : sleeve;
  Finish pal[C_N];
  pal[C_SKIN] = S(flesh, M_SKIN, .55f);
  if (!arms) sk.seed += 2.6f;
  if (kit.only == 4) sk.seed += 1.3f;
  pal[C_TIP] = S(lerpM(flesh * vec3{1.10f, 1.02f, 1.0f}, vec3{.62f, .42f, .37f}, .30f * sat(dot(flesh, vec3{.8f, 1.2f, .8f}) - .10f)) * 1.10f, M_SKIN, .3f);
  for (int q = kit.only == 4; q < (kit.only == 3 ? 1 : 2) && arms; q++) {
    if (!(q ? armR : armL)) continue;
    const vec3 el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f), a0 = j[q ? J_SHR : J_SHL] - nu * drop + in * tuck;
    sk.rooted = !kit.loose;
    sk.root = ch + nu * .040f - in * .080f;
    sk.side = q;
    vec3 fd = norm(ha - el);
    n = 0;
    bool cuff = sm == M_CLOTH;
    auto sec = [&](float t, float r, float shd = 1, float x = 1) { l[n++] = {t, r * am * wide * x, 1, 1, slv * shd, sm}; };
    const bool nude = sm == M_SKIN;
    sec(-1, .032f);
    sec(-.72f, .0440f);
    sec(-.44f, .0502f);
    sec(-.18f, .0520f);
    sec(.10f, .0525f);
    if (Q) sec(.34f, nude ? .0505f : .0525f);
    sec(.55f, nude ? .0455f : .0495f);
    if (tt == 5 && Q) {
      for (float t : {.66f, .80f, .94f, 1.08f, 1.24f, 1.40f, 1.56f, 1.72f, 1.86f}) {
        sec(t - .05f, .044f, .76f, .93f);
        sec(t + .02f, .046f, 1.03f, 1.05f);
      }
      sec(1.95f, .034f, .8f);
    } else {
      if (Q) sec(.80f, nude ? .0420f : .0472f), sec(.91f, nude ? .0402f : .0460f);
      sec(1.0f, nude ? .0392f : .0452f, 1, 1.02f);
      if (Q) sec(1.09f, nude ? .0408f : .0450f), sec(1.2f, nude ? .0430f : .0444f);
      sec(1.45f, nude ? .0375f : .0415f);
      sec(1.75f, nude ? .0280f : .036f, 1, cuff ? 1.10f : 1);
      if (cuff && Q) {
        sec(1.88f, .0302f, 1, 1.14f);
        sec(1.90f, .0284f, .8f, 1.0f);
      }
      sec(1.985f, nude ? .0262f : cuff ? .0272f : .0290f, cuff ? .8f : 1, cuff ? 1.02f : .95f);
    }
    // the sleeve grows out of the body of the coat
    if (lod < 2) {
      sk.fine = tt == 5 ? (Q == 2 ? 2 : 1) : Q == 2 ? 3 : Q ? 2 : 1;
      sk.seed += 1.3f;
      sk.joins = tee ? 0 : 2;
    }
    sk.elbow = nude ? .10f : tt == 5 ? .12f : .24f;
    limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 22 : Q ? 12 : 7, 1, cuff ? 2 : 1);
    sk.elbow = 0;
    sk.joins = 0;
    if (L.stripes && Q && !tee)
      for (float o : {-.03f, .03f}) sk.ribbon(3, n - 2, o, o, .006f, .006f, L.trim, .0048f);
    if (tee) {
      n = 0;
      float z = L.baggy > 1.3f ? 1.f : .6f;
      for (vec2 v : {vec2{-1, .034f}, vec2{-.72f, .0480f}, vec2{-.44f, .0540f}, vec2{-.18f, .0568f}, vec2{.10f, .0575f}, vec2{.38f, .0585f + .005f * z}, vec2{.56f, .0590f + .008f * z},
                     vec2{.68f + .1f * z, .0595f + .009f * z}})
        l[n++] = {v.x, v.y * am, 1, 1, T * (v.x > .7f ? .88f : 1), M_CLOTH};
      sk.joins = lod < 2 ? 2 : 0;
      limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 22 : Q ? 12 : 8, 1, 2);
      sk.joins = 0;
    }
    sk.rooted = false;
    vec3 pm = j[q ? J_PMR : J_PML] - ha;
    float pl = len(pm), grip = sat((pl - .075f) / .04f);
    if (pl < .05f || pl > .135f) {
      pm = restPalm(fd, sf, nu, q);
      grip = 0;
    } else
      pm = pm / pl;
    {  // a loose wrist gives some thirty degrees, one that holds on to something twice as much; past that the palm turns instead
      const float lim = grip > .5f ? .90f : .50f, bent = dot(fd, pm);
      if (fabsf(bent) > lim) {
        vec3 o = projPlane(pm, fd);
        const vec3 r = restPalm(fd, sf, nu, q);
        const float w = smooth(.10f, .30f, len(o));
        o = norm(projPlane(o * w + r * ((1 - w) * .2f), fd));
        pm = norm(o * sqrtf(1 - lim * lim) + fd * (lim * sgn(bent)));
      }
    }
    if (L.bag > 1 && L.bag < 4 && q) grip = 1;
    if (L.hold && !q) grip = 1;
    vec3 hx = projPlane(fd, pm);
    if (len(hx) < .15f) hx = projPlane(-nu, pm);
    hx = norm(hx);
    faces();
    const float hs = L.fem ? .92f : 1.03f;
    if (lod < 2) {  // the wrist, from the round forearm into the flat root of the hand
      const vec3 across_ = cross(hx, pm), u0 = ha - fd * .060f, u2 = ha + hx * (.024f * hs);
      Sec w[6];
      for (int i = 0; i < 6; i++) {
        const float t = i / 5.f, r0 = .0262f * am * (cuff ? .96f : .97f), k = smooth(.15f, .85f, t), slim = (1 - .10f * sinf(PI * std::min(1.f, t * 1.25f))) * (L.fem ? lerpM(1.f, .90f, k) : 1.f);
        const vec3 d = norm(lerpM(fd, hx, smooth(.2f, .8f, t))), a = norm(projPlane(across_, d)), c = lerpM(lerpM(u0, ha, t), lerpM(ha, u2, t), t);
        w[i] = {c, a * (lerpM(r0, .0262f * hs, k) * slim), cross(d, a) * (lerpM(r0, .0186f * hs, k) * slim), 1, 1, flesh, M_SKIN};
      }
      const int fab0 = sk.fab;
      sk.fab = -1, sk.fine = Q == 2 ? 2 : 1;
      sk.tube(w, 6, Q == 2 ? 20 : Q ? 12 : 7, 0, 0);
      sk.fab = fab0;
    }
    stamp(m, close_ ? gHands[mood.callHand == q ? 2 : grip > .5f] : *kit.hand[grip > .5f], frame(hx, pm * (L.fem ? -.90f : -1.f), (q ? cross(-pm, hx) : cross(hx, -pm)) * (L.fem ? .88f : 1.f), ha, hs), pal);
    sk.fine = 1;
    if (L.hold == 1 && !q) {
      m.X = frame(hx, -pm, cross(hx, -pm), ha);
      m.st = S(0x2a2c34, M_PLAIN, .4f);
      m.roundBox({.075f, -.034f, .01f}, {.055f, .011f, .022f}, .006f);
      m.st = S(0x9fb8a0, M_PLAIN, .3f, .1f);
      m.box({.095f, -.046f, .01f}, {.018f, .002f, .015f});
      m.X = mat4();
    }
    if (L.hold == 2 && !q) {
      vec3 c = ha + hx * .06f + pm * .045f;
      m.st = S(0x2f5fa8, M_PLAIN, .6f);
      m.cyl(c - vec3{0, .05f, 0}, c + vec3{0, .055f, 0}, .028f, .037f, 12);
      m.st = S(0xf2efe6, M_PLAIN, .5f);
      m.cyl(c + vec3{0, .055f, 0}, c + vec3{0, .064f, 0}, .040f, .038f, 12);
    }
    if (q && (L.bag == 2 || L.bag == 3)) {
      vec3 h = ha + hx * .085f + pm * .02f, f = norm(flat(hf)), e = L.fem ? vec3{0, .05f, 0} : vec3{};
      m.X = mTrans(h) * mQuat(qbasis(f, {0, 1, 0}));
      if (L.bag == 2) {
        m.st = S(L.bagC, M_PLAIN, .7f);
        Ring b[] = {{{0, -.40f, 0}, {.125f, 0, 0}, {0, 0, .055f}, L.bagC * .85f, M_PLAIN},
                    {{0, -.30f, 0}, {.135f, 0, 0}, {0, 0, .062f}, L.bagC, M_PLAIN},
                    {{0, -.10f, 0}, {.150f, 0, 0}, {0, 0, .050f}, L.bagC, M_PLAIN}};
        for (auto &r : b) r.c += e;
        m.st = {};  // Keep the glow and metal finish off this bag.
        m.loft(b, 3, 16, true, .35f);
        m.st = S(0xe8e2d2, M_PLAIN);
        for (float o : {-1.f, 1.f}) {
          m.cyl({-.055f, -.10f, o * .03f}, {-.015f, 0, 0}, .003f, .003f, 4, false);
          m.cyl({.055f, -.10f, o * .03f}, {.015f, 0, 0}, .003f, .003f, 4, false);
          m.box(vec3{0, -.24f, o * .062f} + e, {.055f, .035f, .002f});
        }
      } else {
        m.st = S(L.bagC, M_PLAIN, .45f);
        m.roundBox({0, -.185f, 0}, {.205f, .140f, .042f}, .014f);
        m.st = S(0xc9a24a, M_METAL, .3f, 0, .9f);
        for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.012f, .012f, .044f});
        m.st = S(0x1a1a1c, M_PLAIN, .5f);
        m.box({0, -.012f, 0}, {.055f, .010f, .012f});
        for (float o : {-.048f, .048f}) m.box({o, -.03f, 0}, {.007f, .022f, .010f});
      }
      m.X = mat4();
    }
  }

  // ---- neck and head
  vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), rt = cross(fw, hu);
  mat4 X = frame(fw, hu, rt, hd, L.fem ? .95f : 1);
  pal[C_HAT] = S(L.hat, M_CLOTH, .92f);
  pal[C_HAT2] = L.hatT == 6 ? S({.022f, .022f, .026f}, M_PLAIN, .28f) : S(L.hat * (L.hatT == 4 ? .4f : .75f), M_CLOTH, .9f);
  pal[C_TRIM] = L.hatT == 6 ? S(0xc9a24a, M_METAL, .3f, 0, .9f) : S(L.hat, M_CLOTH, .9f);
  if (L.hatT == 7) pal[C_HAT] = S(L.hat, M_PLAIN, .35f);
  else {
    const float fab_ = ((L.hatT == 1 ? 8 : L.hatT == 4 || L.hatT == 6 ? 5 : L.hatT == 5 ? 2 : 7) + .5f) / 16;
    pal[C_HAT] = S(L.hat, M_GARB, .92f, 0, fab_);
    if (L.hatT == 2) pal[C_HAT2] = S(L.hat * .8f, M_GARB, .9f, 0, fab_);
  }
  if (crown) {
    const vec3 cf = norm(projPlane(sf, nu));
    const bool decap = len(hd - j[J_NECK]) > .40f;
    drawBust(m, *face, X, decap ? X : frame(cf, nu, sr, j[J_NECK] + nu * (.140f + HEAD_UP) + cf * .004f, L.fem ? .95f : 1), mood, (int)(faceHash(L) & 1023), later);
  }
  if (!crown) {
  } else if (L.hatT == 2 && L.capBack)
    stamp(m, *kit.hat, X * frame({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {.004f, .008f, 0}), pal);
  else if (L.hatT)
    stamp(m, *kit.hat, L.hatT == 6 ? X * frame(norm(vec3{1, .10f, 0}), norm(vec3{-.10f, 1, 0}), {0, 0, 1}, {-.004f, .009f, 0}) : X, pal);
  if (Q && crown) {
    m.X = X;
    if (L.glasses) {
      const Mesh &g_ = *kit.glasses;
      m.X = mat4();
      const uint32_t b0 = (uint32_t)m.out->v.size();
      for (Vtx x : g_.v) x.p = xform(X, x.p), x.n = xdir(X, x.n), m.out->v.push_back(x);
      for (uint32_t i : g_.i) m.out->i.push_back(b0 + i);
      m.X = X;
    }
    if (L.phones) {
      m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
      vec3 a{-.01f, .0f, .088f};
      for (int i = 0; i < 10; i++) {
        float t = PI * (i + 1) / 10;
        float r = L.hatT == 1 || L.hairT == 2 ? 1.12f : 1;
        vec3 b{-.01f, .152f * sinf(t) * r, .088f * cosf(t) + 0.f};
        m.cyl(a, b, .005f, .005f, 5, false);
        a = b;
      }
      for (float o : {-1.f, 1.f}) {
        m.st = S(0x17171a, M_PLAIN, .6f);
        m.cyl({-.008f, .002f, o * .076f}, {-.008f, .002f, o * .098f}, .034f, .030f, 12);
        m.st = S(L.trim, M_PLAIN, .4f);
        m.cyl({-.008f, .002f, o * .098f}, {-.008f, .002f, o * .101f}, .018f, .016f, 10);
      }
    }
    m.X = mat4();
  }

  if (!body) return;

  // ---- extras
  if (L.wear) {
    const int w = L.wear;
    auto front = [&](float v) {
      vec3 t = torso(v, L.fem);
      return t.y * lo * bk + ex + L.belly * .092f * lo * bk * expf(-(v - .13f) * (v - .13f) * 60);
    };
    auto on = [&](float x, float v, float z) { return pv + up * std::min(v, .36f) + nu * std::max(0.f, v - .36f) + sr * x + sf * (z * front(v)); };
    auto shell = [&](int q, vec3 p, vec3 d, vec3 &g_) {  // from inside a sleeve straight out to its surface
      float t = 0, k;
      for (int i = 0; i < 6; i++) t -= Skin::armAt(sk.arm[q], p + d * t, g_, k);
      return p + d * t;
    };
    auto around = [&](const float *v, const float *up_, int k, vec3 col) {  // rows of cloth right round the body at the heights v
      const uint32_t b0 = (uint32_t)m.out->v.size();
      const int W_ = sg + 2;
      for (int e = 0; e < k; e++)
        for (int i = 0; i <= W_; i++) {
          vec3 nn;
          const vec3 p = lay((float)(i % W_) / W_, v[e], up_[e], true, &nn);
          sk.put(p, nn, {.03f * i, v[e]}, col * (up_[e] < .003f ? .7f : 1), M_CLOTH);
        }
      for (int e = 0; e + 1 < k; e++)
        for (int i = 0; i < W_; i++) {
          const uint32_t q = b0 + e * (W_ + 1) + i;
          m.tri(q, q + 1, q + W_ + 2);
          m.tri(q, q + W_ + 2, q + W_ + 1);
        }
    };
    if (w & WR_VEST) {
      static const float VV[] = {-.070f, -.069f, -.055f, -.035f, -.015f, .005f, .03f, .06f, .10f, .14f, .18f, .22f, .26f, .30f, .34f, .38f, .41f, .44f, .4495f, .4505f};
      float up_[20];
      for (int i = 0; i < 20; i++) up_[i] = i == 0 || i == 19 ? .001f : .0065f;
      if (Q) around(VV, up_, 20, {.80f, .27f, .03f});
      else {
        const float v[] = {-.07f, .03f, .18f, .32f, .45f}, u_[] = {.008f, .008f, .008f, .008f, .008f};
        around(v, u_, 5, {.80f, .27f, .03f});
      }
      const float bv[] = {.0245f, .025f, .042f, .059f, .0595f}, bu[] = {.0060f, .0112f, .0112f, .0112f, .0060f};
      around(bv, bu, 5, {.62f, .64f, .62f});
      if (Q) {
        for (float o : {-1.f, 1.f}) patch(24, 2, [&](float s, float f) { return lay(.25f + o * lerpM(.095f, .085f, s) + (f - .5f) * .05f * (1 - .3f * s), lerpM(-.066f, .447f, s), .0112f, true); }, {.62f, .64f, .62f}, 1.f);
        patch(24, 1, [&](float s, float f) { return lay(.25f + (f - .5f) * .012f, lerpM(-.066f, .447f, s), .0118f, true); }, {.12f, .12f, .10f}, 1.f);
      }
    }
    if ((w & (WR_BELT | WR_POUCH)) && Q) {
      {
        const float a = w & WR_BELT ? -.008f : .012f, b = w & WR_BELT ? .040f : .036f, v[] = {a, a + .001f, (a + b) * .5f, b - .001f, b}, u_[] = {.001f, .0065f, .0075f, .0065f, .001f};
        around(v, u_, 5, {.030f, .029f, .032f});
      }
      mat4 B = frame(hf, up, hr, pv);
      vec3 t = torso(.02f, L.fem) * bk;
      m.X = B;
      if (w & WR_BELT) {
        m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
        m.box({t.y * 1.1f + .022f, .016f, 0}, {.004f, .017f, .024f});
        m.st = S(0x17171a, M_PLAIN, .45f);
        m.roundBox({.010f, -.055f, t.x * 1.1f + .036f}, {.038f, .078f, .017f}, .008f);
        m.st = S(0x0f0f11, M_PLAIN, .5f);
        m.roundBox({-.018f, .034f, t.x * 1.1f + .038f}, {.018f, .034f, .013f}, .004f);
        m.st = S(0x1c1c20, M_PLAIN, .5f);
        m.roundBox({-.035f, .018f, -t.x * 1.1f - .030f}, {.022f, .056f, .015f}, .004f);
        m.cyl({-.045f, .07f, -t.x * 1.1f - .030f}, {-.045f, .14f, -t.x * 1.1f - .030f}, .005f, .004f, 6);
        for (float o : {-1.f, 1.f}) m.roundBox({t.y * .9f + .016f, .008f, o * t.x * .62f}, {.012f, .026f, .024f}, .005f);
        m.roundBox({-t.z * 1.1f - .020f, .010f, .05f}, {.014f, .028f, .030f}, .005f);
      } else {
        m.st = S(L.bagC, M_CLOTH, .85f);
        m.roundBox({t.y * 1.1f + .052f + L.belly * .05f, .005f, .02f}, {.036f, .052f, .092f}, .022f);
        m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
        m.box({t.y * 1.1f + .088f + L.belly * .05f, .030f, .02f}, {.002f, .002f, .070f});
      }
      m.X = mat4();
    }
    if ((w & WR_BADGE) && Q) {
      vec3 c = on_(tt == 2 ? -.078f : -.072f, tt == 2 ? .392f : .365f, .003f);
      m.X = frame(sf, nu, sr, c);
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      m.ball({0, 0, 0}, {.007f, .024f, .019f}, 8, 6);
      m.box({-.002f, -.002f, .144f}, {.004f, .006f, .026f});
      m.X = mat4();
    }
    if ((w & WR_PATCH) && Q)
      for (int q = 0; q < 2; q++) {
        vec3 a = j[q ? J_SHR : J_SHL], b = j[q ? J_ELR : J_ELL], d = norm(b - a), o = norm(projPlane(sr * (q ? 1.f : -1.f) + sf * .15f, d));
        vec3 e_;
        m.X = frame(o, -d, cross(o, -d), shell(q, lerpM(a, b, .36f) + o * .01f, o, e_) - o * .0015f);
        m.st = S(0x24427e, M_CLOTH, .8f);
        m.ball({0, 0, 0}, {.006f, .036f, .029f}, 8, 6);
        m.st = S(0xd2aa48, M_CLOTH, .7f);
        m.ball({.003f, .004f, 0}, {.005f, .018f, .014f}, 7, 5);
        m.X = mat4();
      }
    if ((w & WR_BRASS) && Q) {
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      for (float v : {.02f, .11f, .20f, .29f})
        for (float o : {-1.f, 1.f}) button(o * (.040f + .06f * v), v, .0095f, {.42f, .30f, .10f});
      for (float o : {-1.f, 1.f}) {
        vec3 a = j[o > 0 ? J_SHR : J_SHL];
        const vec3 e0 = a - nu * .024f - sr * (o * .040f);
        vec3 e1 = nu;
        const vec3 e2 = shell(o > 0, e0, nu, e1), e3 = norm(projPlane(sf, e1));
        m.X = frame(e3, e1, cross(e3, e1), e2 + e1 * .002f);
        m.roundBox({0, 0, 0}, {.035f, .006f, .052f}, .005f);
        m.X = mat4();
      }
    }
    if ((w & WR_SCARF) && Q) {
      vec3 sc = L.top2;
      sk.fab = 5;
      sk.fine = Q == 2 ? 3 : 1;
      Sec c[] = {ring(.476f, 1.12f, .010f, sc * .7f), ring(.492f, 1.36f, .017f, sc), ring(.510f, 1.44f, .020f, sc), ring(.524f, 1.34f, .016f, sc * .8f), ring(.536f, 1.40f, .019f, sc), ring(.550f, 1.20f, .012f, sc * .9f),
                 ring(.553f, 1.04f, .003f, sc * .5f)};
      for (Sec &x : c) x.fold = .85f;
      sk.tube(c, 7, sg, 0, 0);
      sk.fine = 1;
      for (int e = 0; e < 2; e++)
        piece(16, [&](float s, int k) {
          const float x = k / 1.5f - 1, w_ = lerpM(.034f, .052f, smooth(0, .5f, s));
          return lay(.25f - .030f + e * .050f + x * w_ + .006f * sinf(s * 5 + e), lerpM(.512f, e ? .20f : .11f, s), .013f + .009f * (1 - e) + .010f * smooth(.25f, 0, s) + .005f * cosf(x * 4.5f + e * 2 + s * 3));
        }, sc * (e ? .84f : .98f));
    }
    if ((w & WR_CAMERA) && Q) {
      vec3 c = on(0, .20f, 1) + sf * .040f, a = on(-.075f, .47f, .55f), b = on(.075f, .47f, .55f);
      for (float o : {-1.f, 1.f}) {
        (void)a, (void)b;
        webbing({{.25f - o * .070f, .208f, .032f}, {.25f - o * .080f, .30f, .014f}, {.25f - o * .098f, .40f, .010f}, {.25f - o * .135f, .465f, .011f}, {.25f - o * .20f, .492f, .012f}, {.25f - o * .33f, .505f, .010f}, {.25f - o * .52f, .502f, .009f}}, .0065f, {.03f, .03f, .035f});
      }
      m.X = frame(sf, nu, sr, c);
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.roundBox({0, 0, 0}, {.024f, .036f, .064f}, .007f);
      m.st = S(0xa8acb2, M_METAL, .35f, 0, .8f);
      m.box({0, .038f, 0}, {.020f, .006f, .050f});
      m.st = S(0x101014, M_PLAIN, .3f);
      m.cyl({.02f, -.004f, .008f}, {.062f, -.004f, .008f}, .028f, .026f, 14);
      m.st = S(0x3a4a68, M_PLAIN, .1f);
      m.cyl({.0615f, -.004f, .008f}, {.063f, -.004f, .008f}, .020f, .020f, 12);
      m.X = mat4();
    }
  }

  // ---- bags worn on the body
  auto P3 = [&](float x, float y, float z) { return ch + sr * x + nu * y + sf * z; };
  float dp = bk * (tt == 5 ? 1.22f : tt == 0 ? 1.02f : 1.10f);
  sk.fab = 7;
  sk.fine = 1;
  auto strap = [&](std::initializer_list<vec3> p, vec3 col, float w) {
    n = 0;
    for (auto &q : p) g[n++].c = q;
    for (int i = 0; i < n; i++) {
      vec3 d = norm(p.begin()[std::min(n - 1, i + 1)] - p.begin()[std::max(0, i - 1)]), o = norm(projPlane(p.begin()[i] - (ch - nu * .02f), d));
      g[i].a = cross(d, o) * w;
      g[i].b = o * .007f;
      g[i].f = g[i].k = 1;
      g[i].col = col;
      g[i].mat = M_CLOTH;
    }
    sk.tube(g, n, 6);
  };
  if (L.bag == 1) {
    m.X = frame(sf, nu, sr, ch);
    float b = -.110f * dp;
    Ring r[] = {{{b - .06f, -.275f, 0}, {.050f, 0, 0}, {0, 0, .115f}, L.bagC * .8f}, {{b - .068f, -.24f, 0}, {.078f, 0, 0}, {0, 0, .140f}, L.bagC},
                {{b - .070f, -.08f, 0}, {.082f, 0, 0}, {0, 0, .146f}, L.bagC},       {{b - .060f, .06f, 0}, {.072f, 0, 0}, {0, 0, .138f}, L.bagC},
                {{b - .045f, .115f, 0}, {.045f, 0, 0}, {0, 0, .110f}, L.bagC},       {{b - .035f, .13f, 0}, {.012f, 0, 0}, {0, 0, .06f}, L.bagC * .9f}};
    m.st = {};  // Keep the glow and metal finish off this bag.
    m.loft(r, 6, Q ? 18 : 10, true, .62f);
    if (Q) {
      Ring k[] = {{{b - .120f, -.235f, 0}, {.030f, 0, 0}, {0, 0, .100f}, L.bagC * .85f},
                  {{b - .128f, -.20f, 0}, {.044f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .128f, -.10f, 0}, {.042f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .120f, -.065f, 0}, {.020f, 0, 0}, {0, 0, .100f}, L.bagC * .7f}};
      m.loft(k, 4, 14, true, .6f);
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
      m.box({b - .170f, -.10f, .05f}, {.004f, .016f, .004f});
    }
    m.X = mat4();
    for (float o : {-1.f, 1.f})
      webbing({{.25f - o * .400f, .40f, .012f}, {.25f - o * .385f, .455f, .012f}, {.25f - o * .335f, .479f, .012f}, {.25f - o * .235f, .4860f, .012f}, {.25f - o * .150f, .470f, .011f}, {.25f - o * .108f, .42f, .010f}, {.25f - o * .098f, .35f, .011f}, {.25f - o * .115f, .28f, .010f}, {.25f - o * .175f, .215f, .009f}, {.25f - o * .270f, .19f, .008f}}, .0205f, L.bagC * .88f);
  }
  if (L.bag == 4) {
    vec3 b = pv - hr * (.215f * bk) - up * .02f - hf * .02f;
    for (float o : {-1.f, 1.f}) {
      if (Q) webbing({{.5f - o * .05f, .485f, .010f}, {.5f + o * .035f, .479f, .011f}, {.5f + o * .095f, .452f, .010f}, {.5f + o * .125f, .37f, .011f}, {.5f + o * .115f, .25f, .012f}, {.5f + o * .070f, .13f, .014f}, {.5f + o * .030f, .065f, .018f}}, .0115f, L.bagC * .7f);
      const vec3 e = Q ? lay(.5f + o * .030f, .067f, .018f) : P3(-.135f, -.05f, .115f * dp * o);
      strap({e, lerpM(e, b + hf * (o * .09f) + up * .08f, .5f), b + hf * (o * .09f) + up * .08f}, L.bagC * .7f, .011f);
    }
    m.X = frame(hf, up, hr, b);
    m.st = S(L.bagC, M_PLAIN, .5f);
    m.roundBox({0, 0, 0}, {.130f, .095f, .042f}, .022f);
    m.st = S(L.bagC * .75f, M_PLAIN, .5f);
    m.roundBox({0, .035f, -.036f}, {.120f, .050f, .012f}, .008f);
    m.X = mat4();
  }
}

// ---- the board: deck with kicks and concave, grip, graphic, trucks, wheels ----
static const float DECK_Y = .105f, BOARD_HALF = .405f;
static void buildBoard(MB &m, vec4 graphic) {
  const int N = 26, K = 8;
  auto prof = [](float x) {
    float a = fabsf(x);
    return a > .245f ? powf((a - .245f) / .16f, 1.5f) * .062f : 0.f;
  };
  auto wid = [](float x) {
    float a = fabsf(x), e = .30f;
    return a > e ? .103f * sqrtf(std::max(0.f, 1 - powf((a - e) / (BOARD_HALF - e), 2.3f))) : .103f;
  };
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < N; i++)
      for (int k = 0; k < K; k++) {
        float x0 = lerpM(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerpM(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
        float v0 = -1 + 2.f * k / K, v1 = v0 + 2.f / K;
        auto P = [&](float x, float v) { return vec3{x, DECK_Y + prof(x) + .007f * v * v - (side ? .012f : 0), v * wid(x)}; };
        vec3 a = P(x0, v0), b = P(x1, v0), c = P(x1, v1), d = P(x0, v1);
        if (side) {
          m.st = S({1, 1, 1}, M_SIGN, .3f, 0, 1);
          auto U = [&](vec3 p) { return vec2{lerpM(graphic.x, graphic.z, p.x / (2 * BOARD_HALF) + .5f), lerpM(graphic.y, graphic.w, p.z / .206f + .5f)}; };
          vec3 n{0, -1, 0};
          uint32_t q = m.vert(a, n, U(a));
          m.vert(b, n, U(b));
          m.vert(c, n, U(c));
          m.vert(d, n, U(d));
          m.tri(q, q + 1, q + 2);
          m.tri(q, q + 2, q + 3);
        } else {
          m.st = S(0x1a1a1c, M_GRIP, .95f);
          m.quad(d, c, b, a);
        }
      }
  m.st = S(0xd8a860, M_PLAIN, .6f);
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < N; i++) {
      float x0 = lerpM(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerpM(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
      vec3 a{x0, DECK_Y + prof(x0) + .007f, s * wid(x0)}, b{x1, DECK_Y + prof(x1) + .007f, s * wid(x1)}, dn{0, -.012f, 0};
      m.quad(a + dn, b + dn, b, a);
    }
  for (float s : {-.215f, .215f}) {
    m.st = S(0xb8bcc2, M_METAL, .3f, 0, .95f);
    m.box({s, DECK_Y - .018f, 0}, {.042f, .006f, .028f});
    m.box({s - sgn(s) * .008f, DECK_Y - .038f, 0}, {.018f, .02f, .016f});
    m.cyl({s, .030f, -.07f}, {s, .030f, .07f}, .012f, .012f, 8);
    m.st = S(0xf2efe6, M_PLAIN, .35f);
    for (float w : {-.086f, .086f}) {
      m.cyl({s, .0275f, w - .017f}, {s, .0275f, w + .017f}, .0275f, .0275f, 16);
      m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
      m.cyl({s, .0275f, w - .019f}, {s, .0275f, w + .019f}, .011f, .011f, 8);
      m.st = S(0xf2efe6, M_PLAIN, .35f);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (float a : {-.03f, .03f})
      for (float b : {-.018f, .018f}) m.box({s + a, DECK_Y + .002f, b}, {.004f, .0015f, .004f});
  }
}

// ---- skater pose: a vector of parameters, every one eased toward a target ----
// Feet are given on the deck: along the board, height over the grip, across toward the toes, then yaw toward the nose, pitch (toe up) and roll.
enum PoseP {
  P_CROUCH,
  P_BEND,
  P_TILT,
  P_TWIST,
  P_HIPTW,
  P_SHX,
  P_SHZ,
  P_LX,
  P_LY,
  P_LZ,
  P_LYAW,
  P_LPIT,
  P_LROL,
  P_RX,
  P_RY,
  P_RZ,
  P_RYAW,
  P_RPIT,
  P_RROL,
  P_ALX,
  P_ALY,
  P_ALZ,
  P_ARX,
  P_ARY,
  P_ARZ,
  P_GRAB,
  P_N
};
struct Pose {
  float v[P_N] = {};
  float &operator[](int i) { return v[i]; }
  float operator[](int i) const { return v[i]; }
};
static Pose restPose() {
  Pose p;
  p[P_CROUCH] = .15f;
  p[P_BEND] = .20f;
  p[P_TWIST] = .55f;
  p[P_HIPTW] = .12f;
  p[P_LX] = .20f;
  p[P_RX] = -.25f;
  p[P_LYAW] = .50f;
  p[P_RYAW] = .06f;
  p[P_ALX] = .14f;
  p[P_ALY] = -.46f;
  p[P_ALZ] = .12f;
  p[P_ARX] = -.12f;
  p[P_ARY] = -.47f;
  p[P_ARZ] = .10f;
  return p;
}
static float deckRise(float x) {
  float a = fabsf(x);
  return a > .245f ? powf((std::min(a, BOARD_HALF) - .245f) / .16f, 1.5f) * .062f : 0.f;
}
// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
static Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt) {
  vec3 F = qrot(bq, {1, 0, 0}), U = qrot(bq, {0, 1, 0}), T = qrot(bq, {0, 0, 1});
  BodyIn b;
  vec3 top = board + U * DECK_Y;
  vec3 Bt = norm(projPlane(T, body)), Bf = norm(cross(body, Bt));
  if (dot(Bf, F) < 0) Bf = -Bf;
  auto foot = [&](const float *q, vec3 &an, vec3 &toe, vec3 &up) {  // pitching pivots on the ball or the heel; a standing foot follows the kick of the deck
    float on = smooth(.09f, .01f, fabsf(q[1])), r0 = deckRise(q[0] - .035f), r1 = deckRise(q[0] + .035f), rl = q[5] - on * atanf((r1 - r0) / .07f),
          sp = sinf(q[4]), cp = cosf(q[4]);
    vec3 d0 = norm(T * cosf(q[3]) + F * sinf(q[3])), n = norm(U * cosf(rl) + F * sinf(rl));
    d0 = norm(projPlane(d0, n));
    vec3 c = top + F * q[0] + U * (q[1] + on * (.006f + std::max(r0, r1) * .8f)) + T * q[2], d = d0 * cp + n * sp;
    up = n * cp - d0 * sp;
    float pv = q[4] < 0 ? .065f : -.105f;
    vec3 at = c + d0 * pv;
    an = at - d * (pv + .055f) + up * ANKLE;
    toe = an + d * .15f;
  };
  foot(&p.v[P_LX], b.anL, b.toeL, b.upL);
  foot(&p.v[P_RX], b.anR, b.toeR, b.upR);
  float cr = p[P_CROUCH], h = lerpM(.845f, .36f, cr);
  vec3 mid = top + U * ANKLE;
  float ht = p[P_HIPTW], tw = p[P_TWIST], bd = p[P_BEND];
  b.up = norm(body - Bf * p[P_TILT] * .6f);
  b.hipR = norm(-Bf * cosf(ht) + Bt * sinf(ht));
  b.pelvis = mid + body * h - (Bt * cosf(ht) + Bf * sinf(ht)) * (.04f + .19f * cr) + Bf * p[P_SHX] + Bt * p[P_SHZ];
  for (int it = 0; it < 4; it++)
    for (int q = 0; q < 2; q++) {
      vec3 hp = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f, d = (q ? b.anR : b.anL) - hp;
      float l = len(d);
      if (l > .842f) b.pelvis += d * (1 - .842f / l);
    }  // never leave a foot out of reach
  vec3 fd = norm(Bt * cosf(tw * .8f) + Bf * sinf(tw * .8f));
  b.spine = norm(body * cosf(bd) + fd * sinf(bd) - Bf * p[P_TILT]);
  b.shR = norm(projPlane(-Bf * cosf(tw) + Bt * sinf(tw), b.spine));
  float g = sat(fabsf(p[P_GRAB])), go = sgn(dot(grabPt - board, T));
  bool rt = p[P_GRAB] > 0;
  vec3 gw = grabPt + T * (go * .024f) + U * .060f;  // wrist just outside the edge, fingers under the deck
  for (int it = 0; it < 6 && g > .01f; it++) {
    vec3 sh = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (rt ? .185f : -.185f), d = gw - sh;
    float e = std::max(0.f, len(d) - .535f) * g;
    d = norm(d);
    b.pelvis += d * (e * .55f);
    b.spine = norm(b.spine + projPlane(d, b.spine) * (e * 1.5f));
    b.shR = norm(projPlane(b.shR + d * (rt ? e : -e), b.spine));
  }  // the body folds until the arm is long enough
  {
    vec3 f = norm(cross(body, b.shR)), v = norm(projPlane(look, body));
    float a = atan2f(dot(cross(v, f), body), dot(f, v)), m = clampf(a, -1.25f, 1.25f);
    b.look = norm((f * cosf(m) + cross(f, body) * sinf(m)) * len(projPlane(look, body)) + body * dot(look, body));
  }  // the neck only turns so far
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f, sl = ch - b.shR * .185f, sr = ch + b.shR * .185f;
  b.haL = sl + Bf * p[P_ALX] + body * p[P_ALY] + Bt * p[P_ALZ];
  b.haR = sr + Bf * p[P_ARX] + body * p[P_ARY] + Bt * p[P_ARZ];
  if (g > .01f) {
    vec3 &ha = rt ? b.haR : b.haL;
    ha = lerpM(ha, gw, g);
    if (g > .5f) (rt ? b.pmR : b.pmL) = T * (-go * .118f);
  }
  vec3 tl = norm(b.toeL - b.anL), trr = norm(b.toeR - b.anR);
  b.kneeL = projPlane(tl, U) - Bf * .12f + body * .1f;
  b.kneeR = projPlane(trr, U) + Bf * .02f + body * .1f;
  b.elbL = -Bt * .7f - body * .7f + Bf * .35f;
  b.elbR = -Bt * .7f - body * .7f - Bf * .35f;
  return solveBody(b);
}

// ---- walking, jogging, sprinting ----
struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off
// Metres covered by one cycle of two steps. Advance phase by speed * dt * TAU / strideOf(speed) and planted feet stay where they are.
static float strideOf(float v) {
  static const float T[][2] = {{0, 1.32f}, {1.6f, 1.32f}, {2.4f, 1.72f}, {3.9f, 2.45f}, {5.5f, 3.2f}, {7.2f, 3.9f}, {9, 4.5f}};
  return v < 1.6f ? 1.32f : curve(T, 7, v);
}
static vec3 shoulderAt(const BodyIn &b, int q) { return b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (q ? b.shW : -b.shW); }
static BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm) {
  BodyIn b;
  const bool back = fabsf(m.dir) > 1.95f;
  const float dir = back ? wrapPi(m.dir + PI) : m.dir;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U), D = yawDir(yaw + dir), H = yawDir(yaw + dir * .55f), HR = cross(H, U);
  b.shW = L.fem ? .158f : .185f;
  const float v = m.speed, st = smooth(.05f, .8f, v), rn = smooth(2.1f, 3.6f, v), sp = smooth(4.4f, 7.f, v), per = strideOf(v),
              cl = std::min(.62f * per, lerpM(.84f, .92f, sp)), duty = cl / per, lat = lerpM(L.fem ? .062f : .082f, .055f, rn), cr = m.crouch;
  float c0 = m.phase / TAU, cyc = c0 - floorf(c0);
  if (back) cyc = 1 - cyc;
  const float sw = cosf(TAU * cyc), roll = cosf(TAU * (cyc - .30f)), br = sinf(tm * 1.6f);
  float hh = lerpM(lerpM(.950f, .914f, st), .900f - .008f * sp, rn) -
             st * lerpM(.027f * cosf(2 * TAU * (cyc - .06f)), (.034f + .008f * sp) * cosf(2 * TAU * (cyc - duty * .5f)), rn) - .26f * cr -
             .05f * std::max(0.f, -m.acc);
  b.up = norm(U + F * (.05f * rn + .05f * sp + .12f * m.acc + .10f * cr) + R_ * (m.lean * .7f));
  b.pelvis = p + U * hh + HR * (.020f * st * (1 - .5f * rn) * roll) + F * (.02f * rn + .05f * m.acc - .06f * cr) + R_ * (m.lean * .22f);
  b.hipR = norm(HR + H * (lerpM(.13f, .24f, rn) * st * sw) + U * (.035f * st * roll));
  b.spine = norm(U + F * (.045f + .045f * st + .11f * rn + .10f * sp + .22f * m.acc + .42f * cr - .03f * L.belly) + R_ * (m.lean * .9f) +
                 F * (.004f * br * (1 - st)));
  b.shR = norm(R_ - F * (lerpM(.16f, .34f, rn) * st * sw));
  b.look = norm(F + U * (-.06f - .05f * sp + .05f * cr) + R_ * (m.lean * .3f));
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, x1 = lerpM(cl * .5f - .055f, cl * .42f, rn), x0 = x1 - cl;
    float c = cyc + (q ? 0 : .5f), x, pt, y = 0;
    c -= floorf(c);
    if (c < duty) {
      float k = c / duty;
      x = x1 - c * per;
      pt = lerpM(.30f, .12f, rn) * smooth(.16f, 0, k) - .95f * powf(sat((k - .55f) / .45f), 1.4f);
    } else {
      float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = lerpM(-.28f, -.85f, rn);
      x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
      pt = lerpM(-.95f, .30f, smooth(.05f, .80f, u));
      pt = lerpM(pt, lerpM(-1.35f, .12f, smooth(.25f, .85f, u)), rn);
      y = lerpM(.045f * sinf(PI * u), lerpM(.21f, .34f, sp) * sinf(PI * powf(u, .72f)), rn);
    }
    float side = lerpM(.105f, lat, st);
    x = lerpM(q ? -.05f : .06f, x, st);
    pt *= st;
    y *= st;
    vec3 d0 = norm(H + HR * (o * lerpM(.26f, .08f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt), at;
    float pv = pt < 0 ? .13f : -.06f;
    at = p + D * x + d0 * pv + HR * (o * side) + U * y;
    vec3 an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = H + HR * (o * .10f);
  }
  for (int q = 0; q < 2; q++) {  // arms swing against the legs; elbows fold as the pace rises
    const float o = q ? 1.f : -1.f, a = q ? -sw : sw, fs = a * st, t = .5f + .5f * a;
    vec3 sh = shoulderAt(b, q), out = R_ * o;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    vec3 w = F * (.055f + (fs > 0 ? .21f : .18f) * fs + .06f * cr) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs) - .004f * br * (1 - st)) +
             out * (.045f + fat - .03f * std::max(0.f, fs)),
         bk = lerpM(F * -.17f - U * .31f + out * .07f, F * -.27f - U * .25f + out * .06f, sp),
         fw = lerpM(F * .31f - U * .13f - out * .07f, F * .36f + U * .02f - out * .09f, sp), r = lerpM(bk, fw, t) - U * (.07f * sinf(PI * t));
    vec3 fd = lerpM(w, r, rn);
    (q ? b.haR : b.haL) = sh + fd;
    (q ? b.elbR : b.elbL) = F * lerpM(-1.f, -.7f, rn) - U * lerpM(.35f, .55f, rn) + out * .35f;
    if (rn > .5f) (q ? b.pmR : b.pmL) = restPalm(norm(fd + F * .3f), F, b.spine, q) * .105f;
  }
  return b;
}
static Skel sized(Skel k, vec3 p, float s) {
  if (s != 1)
    for (auto &q : k.j) q = p + (q - p) * s;
  return k;
}  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
static Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed) {
  if (speed > 2.1f && !sit) {
    Move m;
    m.phase = phase;
    m.speed = speed;
    return sized(solveBody(moveBody(p, yaw, m, L, gTime + seed)), p, L.scale);
  }  // running people: see strideOf for the phase
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float st = sit ? 0 : smooth(.05f, .7f, speed), idle = 1 - st, sc = L.scale, tm = gTime + seed * 1.7f;
  const int kind = seed % 5;
  b.shW = L.fem ? .158f : .185f;
  // the phase runs 4.75 rad per metre, so a planted foot travels back exactly as fast as the body moves on
  const float per = TAU / 4.75f / sc, duty = .62f, c0 = phase / TAU;
  float cyc = c0 - floorf(c0), sw = cosf(TAU * cyc);
  float lat = L.fem ? .062f : .082f;
  float hh = lerpM(.950f, .913f - .027f * cosf(2 * TAU * (cyc - .06f)), st) - .085f * react, wt = idle * (kind & 1 ? 1.f : -1.f),
        sway = .006f * sinf(tm * .9f) * idle;
  cheer = sat(cheer * 1.8f);
  float beat = sinf(tm * 8.5f);
  hh -= cheer * (.045f + .035f * beat);
  b.up = U;
  b.pelvis = p + U * hh + R_ * (.020f * st * cosf(TAU * (cyc - .30f)) + .045f * wt * (1 - cheer) + sway) - F * (react * .10f - .01f * st);
  b.hipR = norm(R_ + F * (.13f * st * sw + .10f * wt) + U * (.035f * st * cosf(TAU * (cyc - .30f)) + .05f * wt));
  b.spine = norm(U + F * (.045f + .045f * st - .03f * L.belly - react * .22f + cheer * .02f) - R_ * (.045f * wt * (1 - cheer)));
  b.shR = norm(R_ - F * (.16f * st * sw + .06f * wt));
  float lk = .32f * sinf(tm * .37f) + .12f * sinf(tm * 1.1f);
  b.look = norm(F + U * (-.06f + react * .05f) + R_ * (lk * (1 - st * .75f) * (1 - react)));
  if (sit) {
    Ground g = W.ground(p.x + F.x * .5f, p.z + F.z * .5f, p.y - .05f);
    float gy = std::max(g.y, p.y - .52f) - p.y;
    b.pelvis = p + U * .115f - F * .02f;
    b.spine = norm(U + F * .22f);
    b.hipR = b.shR = R_;
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 a = p + F * (.44f - .06f * q) + R_ * (o * .13f) + U * (gy + ANKLE);
      (q ? b.anR : b.anL) = a;
      (q ? b.toeR : b.toeL) = a + norm(F + R_ * (o * .25f)) * .15f;
      (q ? b.kneeR : b.kneeL) = U + F * .4f + R_ * (o * .15f);
    }
  } else
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f, c = cyc + (q ? 0 : .5f);
      c -= floorf(c);
      const float x1 = duty * per * .5f - .055f, x0 = x1 - duty * per;
      float x, pt, y = 0;
      if (c < duty) {
        x = x1 - c * per;
        pt = .30f * smooth(.10f, 0, c) - .95f * powf(sat((c - .36f) / (duty - .36f)), 1.4f);
      } else {
        float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = -.28f;
        x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
        pt = lerpM(-.95f, .30f, smooth(.05f, .80f, u));
        y = .045f * sinf(PI * u);
      }
      float side = lerpM(L.fem ? .085f : .105f, lat, st), rx = -.10f * react * q + .03f * react * !q;
      x = lerpM((q == (kind & 1) ? -.005f : .035f) + rx * 2, x, st);
      pt *= st;
      y *= st;
      vec3 d0 = norm(F + R_ * (o * lerpM(.26f, .10f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt);
      float pv = pt < 0 ? .13f : -.06f;
      vec3 at = p + F * x + d0 * pv + R_ * (o * side) + U * y, an = at - d * pv + up * ANKLE;
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + d * .15f;
      (q ? b.upR : b.upL) = up;
      (q ? b.kneeR : b.kneeL) = F + R_ * (o * .10f);
    }
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + U * .5f) * .085f, hd = b.pelvis + b.spine * .36f + U * .305f + F * .03f;
  bool pock = !L.bag && !L.hold && (L.topT == 1 || L.topT == 5) && kind < 3;
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f, a = q ? -sw : sw;
    const bool load = q && (L.bag == 2 || L.bag == 3);
    vec3 sh = ch + b.shR * (o * b.shW), out = R_ * o, h, pm{}, el = -F - U * .35f + out * .35f;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    float fs = a * st;
    h = sh + F * (.055f + (fs > 0 ? .21f : .18f) * fs) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs)) +
        out * (.045f + fat - .03f * std::max(0.f, fs));
    if (sit) {
      h = b.pelvis + F * .33f + out * .11f + U * .10f;
      el = -F * .3f - U + out * .5f;
      pm = -U * .07f;
    }
    if (pock) {
      h = b.pelvis + out * .165f + F * .10f - U * .015f;
      el = -F + out * .8f;
      pm = -out * .07f;
    } else if (idle > .5f && !sit && !L.hold && L.bag < 2) {
      if (kind == 2) {
        h = q ? ch - R_ * .115f + F * .185f - U * .145f : ch + R_ * .085f + F * .165f - U * .205f;
        el = -U + out * .7f + F * .1f;
        pm = -F * .07f;
      }  // arms folded
      else if (kind == 4) {
        h = b.pelvis + out * .19f + U * .07f + F * .04f;
        el = out - F * .5f;
        pm = -out * .07f;
      }  // hands on hips
    }
    if (L.hold == 1 && !q) {
      h = hd - R_ * .150f + F * .015f - U * .060f;
      pm = R_ * .075f - U * .01f;
      el = -U - R_ * .55f + F * .2f;
    }
    if (L.hold == 2 && !q) {
      h = ch - R_ * .13f + F * (.20f + .01f * sw * st) - U * .16f;
      pm = R_ * .07f;
      el = -U - R_ * .3f - F * .3f;
    }
    if (load) {
      h = sh + out * (.075f + fat) - U * .535f + F * (.03f + .06f * fs);
    }
    if (react > .02f) {
      float k = smooth(0, .8f, react) * (load ? .25f : 1);
      h = lerpM(h, sh + F * .33f + U * (.06f + .05f * o) + out * .06f, k);
      if (k > .5f) pm = norm(F + U * .25f) * .07f;
      el = lerpM(el, -U + out * .8f, k);
    }
    // personSkel layers claps, cheers and speech onto these resting arm positions.
    (q ? b.haR : b.haL) = h;
    (q ? b.elbR : b.elbL) = el;
    (q ? b.pmR : b.pmL) = pm;
  }
  Skel k = solveBody(b);
  if (sc != 1)
    for (auto &q : k.j) q = p + (q - p) * sc;
  return k;
}
// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };
static Look citizenLook(Rng &r);
// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
static Look roleLook(int role, Rng &r) {
  Look l = citizenLook(r);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const bool man = !l.fem;
  if (role == RL_ANY) return l;
  l.bag = l.hold = l.hatT = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = false;
  l.longS = true;
  l.sole = rgb(0x141210);
  if (man && l.hairT == 2) l.hairT = 0;
  const int hair = man ? (l.hairT == 6 ? 0 : l.hairT) : 9;
  switch (role) {
    case RL_COP:
      l.topT = 2;
      l.top = rgb(0x18213a);
      l.pants = rgb(0x141a2c);
      l.baggy = 1.14f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = rgb(0x18213a);
      l.wear = WR_BELT | WR_BADGE | WR_PATCH;
      l.beard = l.beard == 2 ? 0 : l.beard;
      l.hairT = hair;
      l.glasses = r.chance(.25f);
      l.belly = man && r.chance(.3f) ? r.r(.3f, .8f) : 0;
      break;
    case RL_WORKER:
      l.topT = r.chance(.5f) ? 0 : 1;
      l.top = pk({0x6a6f78, 0x4a5d80, 0x7a6a4a, 0x35533a});
      l.top2 = l.top * .8f;
      l.pants = pk({0x3b4d6e, 0x7a5f3a, 0x4a4434});
      l.baggy = 1.35f;
      l.shoeT = 2;
      l.shoe = rgb(0xa8743a);
      l.hatT = 7;
      l.hat = pk({0xd8a818, 0xd8d8d2, 0xc8641c, 0x2f62a8});
      l.wear = WR_VEST;
      l.hairT = hair;
      break;
    case RL_TOURIST:
      l.topT = r.chance(.3f) ? 6 : 0;
      l.longS = false;
      l.top = pk({0xc2703a, 0x3f8aa8, 0xb84a52, 0x5a9a5e, 0xc2a83a, 0x8a5aa0, 0xb8b4a8});
      l.pants = pk({0xa8946a, 0x8a8468, 0x5a6d8e});
      l.baggy = 1.25f;
      l.wear = WR_CAMERA | (r.chance(.6f) ? WR_POUCH : 0) | (r.chance(.6f) && l.topT == 0 ? WR_SHORTS : 0);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.sole = rgb(0xd0ccc0);
      l.hatT = r.chance(.4f) ? 3 : r.chance(.5f) ? 2 : 0;
      l.hat = pk({0xb8ac8a, 0xb84a52, 0x3f6a9a});
      l.bag = r.chance(.4f) ? 1 : 0;
      l.glasses = r.chance(.4f);
      if (man) {
        l.belly = r.r(.2f, .9f);
        l.bulk = r.r(1, 1.15f);
      }
      break;
    case RL_COOK:
      l.topT = 2;
      l.top = rgb(0xb8b4aa);
      l.pants = pk({0x3a3d46, 0x26282e});
      l.trim = pk({0xd2cec4, 0x2a2d35, 0x5a1c20});
      l.baggy = 1.25f;
      l.shoeT = 1;
      l.shoe = rgb(0x17171a);
      l.hatT = r.chance(.6f) ? 8 : 0;
      l.hat = rgb(0xc0bcb2);
      l.wear = WR_APRON;
      l.hairT = hair;
      break;
    case RL_NURSE:
      l.topT = 0;
      l.longS = r.chance(.4f);
      l.top = pk({0x3a7f86, 0x4a78a8, 0x8a5a86, 0x4a8a6a});
      l.top2 = rgb(0xb0aca2);
      l.pants = l.top;
      l.baggy = 1.22f;
      l.shoe = rgb(0xc8c4ba);
      l.sole = rgb(0xc0bcb2);
      l.wear = WR_BADGE;
      l.hairT = hair;
      break;
    case RL_DOORMAN:
      l.topT = 3;
      l.top = pk({0x5a1a20, 0x1c2a4a, 0x23402f});
      l.pants = rgb(0x17181c);
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = l.top;
      l.wear = WR_BRASS;
      l.hairT = hair;
      break;
    case RL_COURIER:
      l.topT = r.chance(.5f) ? 2 : 0;
      l.top = pk({0x2f6a4a, 0x8a3a1c, 0x3a4a7a});
      l.top2 = l.top;
      l.pants = l.topT ? l.top * .7f : rgb(0x26282e);
      l.baggy = 1.2f;
      l.shoe = rgb(0x26262a);
      l.hatT = 2;
      l.hat = l.top;
      l.bag = 4;
      l.bagC = pk({0xc07a1c, 0x24262c, 0x8a2a26});
      l.wear = l.topT ? 0 : WR_SHORTS;
      break;
    default:
      l.topT = 0;
      l.longS = true;
      l.top = pk({0xb0aca2, 0x8aa0b8, 0xb09a9a, 0x9a9ab0});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x343841, 0x4a4434});
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0x2f5a44, 0x6a4a1c});
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x1a1614);
      l.wear = WR_TIE;
      l.hold = r.chance(.3f) ? 1 + r.i(2) : 0;
      l.bag = r.chance(.3f) ? 3 : 0;
      l.bagC = rgb(0x2a1a12);
      l.hairT = hair;
      break;
  }
  return l;
}
// Anybody in the street: mostly private people, now and then somebody at work.
static vec3 worn(vec3 c) {
  const float L = dot(c, vec3{.21f, .72f, .07f});
  return lerpM(vec3{1.02f, 1, .95f} * L, c, .62f) * (L > .30f ? .30f / L + (1 - .30f / L) * .6f : 1.f);
}  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
static Look randomLook(Rng &r) {
  float k = r.f();
  Look l = k > .30f ? citizenLook(r)
                    : roleLook(k < .11f    ? RL_TOURIST
                               : k < .17f  ? RL_CLERK
                               : k < .21f  ? RL_WORKER
                               : k < .24f  ? RL_COURIER
                               : k < .27f  ? RL_NURSE
                               : k < .285f ? RL_COOK
                                           : RL_DOORMAN,
                               r);
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC}) *c = worn(*c);
  return l;
}
static Look citizenLook(Rng &r) {
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  Look l;
  int sk = r.i(9);
  static const unsigned skin[] = {0xb58666, 0xa2714f, 0x8a5c3d, 0x6a4128, 0x503020, 0xaa7a56, 0x432a1c, 0xbd8f70, 0xb08062};
  l.skin = rgb(skin[sk]);
  bool dark = sk == 3 || sk == 4 || sk == 6;
  l.hair = dark ? pk({0x14100e, 0x1c1411}) : pk({0x1a1210, 0x2c1c12, 0x4a2f1a, 0x8a5f2c, 0x5c2a18});
  l.hat = pk({0x1f3f7d, 0xa82626, 0x202024, 0xc09a34, 0x35533a, 0x5a5e66});
  l.trim = rgb(0xd8d4c8);
  l.shoe = pk({0xd8d4ca, 0x26262a, 0x8a8c90});
  l.bagC = pk({0x24262c, 0x1f3a5c, 0x7a2420, 0x4a4a34});
  l.scale = r.r(.95f, 1.05f);
  l.bulk = r.r(.94f, 1.10f);
  l.hairT = dark ? (r.chance(.25f) ? 2 : r.chance(.3f) ? 7 : r.chance(.4f) ? 3 : 0) : (r.chance(.25f) ? 6 : 0);
  l.beard = r.chance(.2f) ? 1 : r.chance(.15f) ? 2 : r.chance(.35f) ? 3 : 0;
  const vec3 denim = pk({0x3b4d6e, 0x2a3650, 0x47597a, 0x5a6d8e});
  switch (r.i(10)) {
    case 0:
      l.topT = 5;
      l.top = pk({0xb0281f, 0x1b1c22, 0xc07a1c, 0x24407a, 0x8d9096, 0x2f5a44});
      l.pants = denim;
      l.baggy = r.r(1.45f, 1.6f);
      l.shoeT = 2;
      l.shoe = rgb(0xb07a3c);
      l.sole = rgb(0x6a4a2c);
      l.hatT = r.chance(.6f) ? 1 : r.chance(.5f) ? 2 : 0;
      l.bulk += .04f;
      break;  // puffer, denim, boots
    case 1:
      l.topT = 6;
      l.top = pk({0x16376e, 0x7c1a24, 0x1a1a1e, 0x1f5c3c, 0x6a6f78});
      l.pants = r.chance(.7f) ? l.top : rgb(0x1a1a1e);
      l.stripes = true;
      l.baggy = 1.3f;
      l.shoe = rgb(0xe2ded4);
      l.phones = r.chance(.4f);
      l.hatT = l.phones ? 0 : r.chance(.5f) ? 2 : 3;
      break;  // tracksuit
    case 2:
    case 3:
      l.topT = r.chance(.65f) ? 4 : 3;
      l.top = l.topT == 4 ? pk({0x23262f, 0x343841, 0x3b332c, 0x1f2a40}) : pk({0x8a6f4c, 0x26282e, 0x4a4f5a});
      l.pants = l.topT == 4 ? l.top : rgb(0x24262c);
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0xb08a2c, 0x2f5a44});
      l.baggy = 1.12f;
      l.shoeT = 1;
      l.shoe = pk({0x1a1614, 0x3a2416});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 3 : 0;
      l.bagC = pk({0x2a1a12, 0x15151a, 0x5a3a20});
      l.hatT = r.chance(.25f) ? 4 : 0;
      l.hat = l.top * .9f;
      l.hairT = r.chance(.4f) ? 8 : dark ? 3 : 0;
      if (r.chance(.5f)) {
        l.hair = pk({0x77736c, 0x9a968e, 0x4a4643});
        l.belly = r.r(.3f, .9f);
      }
      l.glasses = r.chance(.35f);
      l.hold = l.bag == 3 || r.chance(.4f) ? 0 : 1;
      if (l.bag == 3 && r.chance(.35f)) l.hold = 1;
      break;  // business
    case 4:
      l.topT = 1;
      l.top = pk({0x6a6f78, 0x22242a, 0x7a2424, 0x27405e, 0x3d5a3f, 0xa8752c});
      l.pants = r.chance(.5f) ? denim : pk({0x7a6a4a, 0x3a3d33, 0x26282e});
      l.baggy = 1.5f;
      l.bag = r.chance(.6f) ? 1 : 0;
      l.phones = r.chance(.35f);
      l.hatT = l.phones ? 0 : r.chance(.35f) ? 5 : r.chance(.4f) ? 2 : 0;
      if (l.hatT == 5) l.hat = l.top;
      l.capBack = r.chance(.4f);
      break;  // hoodie
    case 5:
      l.topT = 2;
      l.open = true;
      l.top = pk({0x4a5d80, 0x6a4526, 0x1c1c20, 0x6b2a22, 0x4d5636});
      l.top2 = pk({0xb8b2a4, 0x9c9a94, 0x8a2a26, 0x30333c});
      l.pants = r.chance(.6f) ? pk({0x2a3650, 0x26282e}) : pk({0x7a6a4a, 0x3a3d33});
      l.baggy = r.r(1.15f, 1.45f);
      l.hatT = r.chance(.3f) ? 2 : 0;
      l.hold = r.chance(.35f) ? 2 : 0;
      break;  // open jacket
    case 6:
      l.longS = r.chance(.4f);
      l.top = pk({0x8c2a2a, 0x2c4a78, 0x3a6a4c, 0xb07a24, 0x6a6f78, 0x5a3a6a});
      l.top2 = pk({0xa8a496, 0x26282e});
      l.pants = r.chance(.6f) ? denim : rgb(0x7a6a4a);
      l.baggy = r.r(1.35f, 1.6f);
      l.hatT = r.chance(.5f) ? 2 + r.i(2) : 0;
      l.capBack = r.chance(.5f);
      l.phones = !l.hatT && r.chance(.3f);
      break;  // tee and baggy jeans
    case 7:
      l.topT = 3;
      l.fem = true;
      l.top = pk({0x7c2028, 0x2a2c34, 0x9a7c54, 0x51604a, 0x5b3a55});
      l.pants = pk({0x26282e, 0x2a3650});
      l.baggy = 1.1f;
      l.shoeT = 2;
      l.shoe = pk({0x2a1a12, 0x17171a});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.5f) ? 2 : 4;
      l.bagC = l.bag == 2 ? pk({0xb08a5a, 0xc8c2b2, 0xa83a4c}) : pk({0x5a2a1a, 0x17171a, 0x8a5a2c});
      break;  // woman in a long coat
    case 8:
      l.fem = true;
      l.skirt = true;
      l.topT = r.chance(.5f) ? 2 : 0;
      l.longS = true;
      l.top = pk({0x9c3040, 0x2f5a78, 0xa8926a, 0x3a3d46, 0x6b4a72});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x5a2a30, 0x34507a, 0x6b5a3a});
      l.trim = r.chance(.5f) ? l.skin : pk({0x1c1a1e, 0x3a2c2c});
      l.shoeT = 1;
      l.shoe = pk({0x17171a, 0x5a2420});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 4 : 2;
      l.bagC = pk({0x6a2a20, 0x17171a, 0xa07a4a});
      break;  // skirt
    default:
      l.fem = true;
      l.topT = r.chance(.4f) ? 1 : r.chance(.5f) ? 5 : 0;
      l.top = pk({0xc25a78, 0x4a8a96, 0x8c2a2a, 0x8d9096, 0x5a4a8a, 0x26282e});
      l.pants = pk({0x4c638e, 0x2a3650, 0x26282e});
      l.baggy = r.r(1.05f, 1.3f);
      l.shoe = pk({0xd8d4ca, 0x26262a});
      l.bag = r.chance(.35f) ? 1 : r.chance(.4f) ? 4 : 0;
      l.hold = l.bag != 1 && r.chance(.4f) ? 1 + r.i(2) : 0;
      l.hatT = r.chance(.2f) ? 1 : 0;
      break;
  }  // woman in jeans
  if (l.fem) {
    l.beard = 0;
    l.bulk = r.r(.90f, 1.04f);
    l.scale = r.r(.90f, .98f);
    l.belly = 0;
    static const int HF[] = {1, 1, 4, 5, 9, 2, 1, 5};
    l.hairT = HF[r.i(8)];
    if (l.hairT == 2 && !dark) l.hairT = 1;
    if (l.hatT == 5) l.hatT = 0;
    if (l.hatT) l.hairT = 1;
  } else if (l.topT != 4 && l.topT != 3 && r.chance(.18f)) {
    l.belly = r.r(.6f, 1.1f);
    l.bulk = r.r(1.12f, 1.22f);
  }
  if ((l.topT == 3 || (l.topT == 2 && !l.open)) && r.chance(.45f)) {
    l.wear |= WR_SCARF;
    l.top2 = pk({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24});
  }
  return l;
}
// A kid on the street: short legs, a schoolkid's get-up, no business bag. girl: pigtails and brighter colours.
static Look kidLook(Rng &r, bool girl) {
  Look l = citizenLook(r);
  l.scale = r.r(.60f, .72f);
  l.bulk = r.r(.86f, .96f);
  l.age = -.4f;  // a youngster
  l.belly = 0;
  l.bag = r.chance(.25f) ? 1 : 0;  // the odd backpack
  l.bagC = rgb(girl ? 0xc85a8a : 0x2a4a8a);
  l.hold = 0;
  l.beard = 0;
  l.glasses = r.chance(.1f);
  l.fem = girl;
  l.open = l.skirt = false;
  l.wear = r.chance(.3f) ? WR_SHORTS : 0;
  l.shoeT = 0;
  l.shoe = rgb(0xd8d4ca);
  l.sole = rgb(0x8a8478);
  l.phones = false;
  l.topT = girl ? (r.chance(.5f) ? 0 : 6) : (r.chance(.55f) ? 6 : 0);
  l.stripes = l.topT == 6 && r.chance(.5f);
  l.longS = girl && r.chance(.4f);
  if (girl) {
    l.top = rgb(r.chance(.5f) ? 0xc25a78 : r.chance(.6f) ? 0xe0b040 : 0x7a9ad4);
    l.pants = r.chance(.5f) ? rgb(0x2a3650) : rgb(0x8a6a9a);
    l.hairT = r.chance(.45f) ? 4 : r.chance(.5f) ? 5 : r.chance(.5f) ? 9 : 1;  // pigtails, bob, bun, long
  } else {
    l.top = rgb(r.chance(.5f) ? 0x3f6ab0 : r.chance(.6f) ? 0x4a8a5a : 0x8a8c90);
    l.pants = r.chance(.5f) ? rgb(0x3b4d6e) : rgb(0x5a5e66);
    l.hairT = r.chance(.4f) ? 6 : r.chance(.5f) ? 7 : 0;  // spiky, short
  }
  l.hatT = r.chance(.2f) ? 2 : 0;
  return l;
}
static const uint32_t HERO_FACE = 1;
static Look skaterLook() {
  Look l;
  l.hero = true;
  l.skin = rgb(0xb67f5a);
  l.top = rgb(0x155663);
  l.top2 = rgb(0x7c786e);
  l.longS = true;
  l.pants = rgb(0x33456a);
  l.shoe = rgb(0x26262b);
  l.sole = rgb(0xcfcabd);
  l.trim = rgb(0xc9c4b6);
  l.hair = rgb(0x2c1c12);
  l.hat = rgb(0xb02a1c);
  l.hatT = 1;
  l.topT = 0;
  l.baggy = 1.55f;
  l.beard = 3;
  l.face = HERO_FACE;
  l.age = -.05f;
  l.cut = CT_SHAG;
  l.eyes = 0x7a6234;
  return l;
}
// ---- keyframed poses -----------------------------------------------------------
// A clip is a table of keys. The body is described in its own frame: x forward, y up, z outwards on either side; metres and radians.
enum KeyP {
  KP_T,
  KP_X,
  KP_Y,
  KP_TILT,
  KP_BEND,
  KP_SIDE,
  KP_HTW,
  KP_STW,
  KP_LX,
  KP_LY,
  KP_LZ,
  KP_LP,
  KP_RX,
  KP_RY,
  KP_RZ,
  KP_RP,
  KP_AX,
  KP_AY,
  KP_AZ,
  KP_BX,
  KP_BY,
  KP_BZ,
  KP_LOOK,
  KP_N
};
struct PoseKey {
  float v[KP_N];
};  // time; pelvis forward and height, lean of the whole body, extra bend of the back, lean to the right, twist of hips and shoulders (right side forward);
    // left foot x, sole y, z, toe-up pitch; right foot; left hand from its shoulder along the torso; right hand; gaze
struct Clip {
  const PoseKey *k;
  int n;
  float len() const { return k[n - 1].v[0]; }
};
static const PoseKey CK_JAB[] = {
    {{0, 0, .87f, .05f, .10f, 0, .15f, .25f, .16f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.09f, .06f, .86f, .08f, .10f, 0, -.05f, -.55f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .53f, .03f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.15f, .06f, .86f, .08f, .10f, 0, -.05f, -.50f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .51f, .02f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.32f, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_CROSS[] = {
    {{0, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.05f, .02f, .86f, .04f, .08f, 0, -.15f, -.15f, .20f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .22f, -.05f, -.05f, .05f, -.12f, .02f, -.02f}},
    {{.13f, .12f, .85f, .12f, .14f, 0, .55f, .80f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .54f, .04f, -.16f, 0}},
    {{.19f, .12f, .85f, .12f, .14f, 0, .55f, .74f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .52f, .03f, -.16f, 0}},
    {{.38f, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_HOOK[] = {
    {{0, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.10f, .04f, .80f, .10f, .20f, .10f, -.30f, -.45f, .20f, 0, .11f, 0, -.18f, 0, .13f, -.3f, .20f, -.05f, -.03f, .02f, -.22f, .16f, -.05f}},
    {{.20f, .16f, .90f, .02f, .02f, -.05f, .60f, .85f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .40f, .14f, -.20f, .10f}},
    {{.28f, .16f, .90f, .02f, .02f, -.05f, .60f, .90f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .34f, .24f, -.24f, .10f}},
    {{.55f, .06f, .88f, .03f, .08f, 0, .10f, .15f, .14f, 0, .10f, 0, -.12f, 0, .12f, -.1f, .18f, -.16f, -.02f, .14f, -.18f, -.03f, -.02f}}};
static const PoseKey CK_KICK[] = {
    {{0, 0, .88f, .03f, .08f, 0, 0, 0, .10f, 0, .09f, 0, -.16f, 0, .12f, -.3f, .20f, -.12f, 0, .16f, -.14f, 0, -.02f}},
    {{.13f, .05f, .88f, -.08f, .18f, -.05f, .30f, -.10f, .06f, 0, .06f, 0, .26f, .42f, .08f, -.35f, .24f, -.05f, .06f, .06f, -.18f, .14f, 0}},
    {{.21f, .14f, .91f, -.46f, .14f, -.12f, .70f, -.35f, .04f, 0, .05f, 0, .93f, 1.00f, .02f, .75f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.27f, .14f, .91f, -.42f, .14f, -.12f, .65f, -.30f, .04f, 0, .05f, 0, .90f, .95f, .02f, .70f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.40f, .04f, .88f, -.02f, .12f, 0, .15f, 0, .04f, 0, .08f, 0, .26f, .22f, .10f, 0, .18f, -.20f, .06f, .10f, -.28f, .08f, -.02f}},
    {{.56f, 0, .90f, .01f, .06f, 0, 0, 0, .05f, 0, .10f, 0, .05f, 0, .11f, 0, .10f, -.40f, .06f, .10f, -.40f, .06f, -.03f}}};
static const PoseKey CK_BAT[] = {
    {{0, 0, .87f, .04f, .08f, 0, .05f, -.35f, .16f, 0, .12f, 0, -.16f, 0, .14f, -.1f, .30f, -.05f, -.24f, .10f, .04f, .02f, -.02f}},
    {{.14f, -.04f, .85f, 0, .06f, .05f, -.35f, -1.0f, .20f, 0, .13f, 0, -.18f, 0, .15f, -.1f, .26f, .06f, -.34f, .0f, .12f, .12f, -.02f}},
    {{.25f, .12f, .86f, .10f, .16f, 0, .45f, .55f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.75f, .42f, -.10f, .02f, .50f, -.08f, -.22f, -.05f}},
    {{.33f, .12f, .86f, .10f, .18f, -.05f, .60f, 1.05f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.85f, .20f, -.06f, .24f, .34f, .0f, -.40f, -.05f}},
    {{.62f, .02f, .89f, .03f, .07f, 0, .05f, .0f, .12f, 0, .11f, 0, -.10f, 0, .12f, 0, .14f, -.34f, .03f, .12f, -.40f, .06f, -.03f}}};
static const PoseKey CK_LAND[] = {
    {{0, 0, .80f, .10f, .28f, 0, 0, 0, .10f, 0, .13f, 0, -.06f, 0, .13f, -.1f, .22f, -.12f, .24f, .22f, -.12f, .24f, -.20f}},
    {{.09f, -.02f, .58f, .22f, .55f, 0, 0, .05f, .10f, 0, .14f, 0, -.08f, 0, .14f, -.35f, .24f, -.34f, .22f, .26f, -.36f, .20f, -.30f}},
    {{.40f, 0, .90f, .02f, .08f, 0, 0, 0, .05f, 0, .11f, 0, -.04f, 0, .11f, 0, .10f, -.47f, .08f, .10f, -.47f, .08f, -.05f}}};
static const PoseKey CK_ROLL[] = {
    {{0, 0, .70f, .35f, .55f, 0, 0, 0, .10f, 0, .12f, 0, -.10f, 0, .12f, -.3f, .38f, -.10f, .02f, .38f, -.10f, .02f, -.5f}},
    {{.14f, .10f, .42f, 1.35f, .95f, .10f, 0, .2f, -.22f, .02f, .11f, -.9f, -.30f, .06f, .12f, -1.1f, .34f, .16f, .04f, .30f, .10f, .0f, -1.0f}},
    {{.29f, .18f, .31f, 2.95f, .95f, .10f, 0, .2f, -.02f, .68f, .10f, -2.3f, .06f, .72f, .12f, -2.5f, .28f, -.15f, -.02f, .26f, -.16f, -.02f, -2.4f}},
    {{.43f, .10f, .17f, 4.45f, .80f, 0, 0, 0, .42f, .46f, .10f, -4.6f, .36f, .40f, .12f, -4.8f, .30f, -.22f, 0, .28f, -.22f, 0, -4.4f}},
    {{.56f, -.02f, .36f, 5.60f, .70f, 0, 0, 0, .20f, .02f, .11f, -6.1f, .08f, 0, .12f, -6.28f, .30f, -.18f, .06f, .28f, -.2f, .05f, -5.9f}},
    {{.80f, 0, .90f, 6.283f, .10f, 0, 0, 0, .05f, 0, .11f, -6.283f, -.04f, 0, .11f, -6.283f, .10f, -.45f, .08f, .10f, -.45f, .08f, -6.33f}}};
static const PoseKey CK_UPBACK[] = {
    {{0, -.42f, .13f, -1.50f, .02f, 0, 0, 0, .40f, .05f, .12f, 1.30f, .38f, .06f, .14f, 1.25f, .05f, -.42f, .20f, .05f, -.42f, .20f, 1.3f}},
    {{.32f, -.40f, .13f, -1.05f, .30f, 0, 0, .15f, .26f, .0f, .13f, .45f, .36f, .02f, .15f, .8f, -.12f, -.36f, .24f, .10f, -.36f, .20f, .7f}},
    {{.60f, -.34f, .17f, -.38f, .45f, -.12f, 0, -.25f, .04f, 0, .14f, .05f, .20f, 0, .16f, .15f, -.16f, -.42f, .22f, .30f, -.26f, .10f, .2f}},
    {{.88f, -.15f, .42f, .25f, .50f, -.08f, 0, -.15f, .04f, 0, .13f, 0, -.06f, 0, .14f, -.45f, -.02f, -.48f, .18f, .30f, -.34f, .06f, 0}},
    {{1.12f, -.02f, .74f, .18f, .28f, 0, 0, 0, .05f, 0, .11f, 0, -.05f, 0, .12f, -.1f, .16f, -.44f, .10f, .20f, -.42f, .08f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_UPFRONT[] = {
    {{0, .02f, .12f, 1.50f, -.02f, 0, 0, 0, -.82f, .09f, .10f, -2.5f, -.80f, .09f, .13f, -2.5f, .16f, .14f, .14f, .16f, .14f, .14f, -.2f}},
    {{.30f, -.02f, .20f, 1.28f, -.22f, 0, 0, 0, -.72f, .03f, .10f, -1.7f, -.62f, .02f, .15f, -1.6f, .34f, .02f, .10f, .34f, .02f, .10f, .1f}},
    {{.58f, -.12f, .42f, .95f, -.02f, 0, 0, .10f, -.48f, 0, .11f, -1.2f, .02f, .06f, .15f, -.2f, .42f, -.22f, .06f, .40f, -.26f, .08f, .1f}},
    {{.84f, -.04f, .56f, .45f, .28f, 0, 0, .10f, -.34f, 0, .11f, -.95f, .16f, 0, .13f, 0, .30f, -.38f, .08f, .26f, -.36f, .04f, 0}},
    {{1.10f, .02f, .80f, .15f, .18f, 0, 0, 0, -.14f, 0, .11f, -.4f, .08f, 0, .12f, 0, .14f, -.46f, .08f, .16f, -.44f, .06f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
// Climbing: the root is carried up the wall by the caller; 0..1 is progress, hands are pinned to the edge until about .8.
static const PoseKey CK_CLIMB[] = {
    {{0, -.02f, .90f, .02f, .02f, 0, 0, 0, .10f, 0, .10f, 0, -.05f, 0, .11f, -.4f, .22f, .44f, .02f, .22f, .44f, .02f, .5f}},
    {{.22f, -.10f, .96f, -.05f, -.02f, 0, 0, .1f, .20f, .20f, .10f, .55f, -.02f, .02f, .11f, -.8f, .20f, .50f, .04f, .20f, .50f, .04f, .6f}},
    {{.48f, -.06f, .94f, .10f, .05f, .03f, .1f, -.1f, .06f, .12f, .10f, -.5f, .24f, .46f, .10f, .35f, .30f, .10f, .08f, .30f, .10f, .08f, .3f}},
    {{.70f, .04f, .86f, .50f, .28f, 0, 0, 0, .02f, .24f, .10f, -.9f, .28f, .42f, .14f, .1f, .28f, -.30f, .10f, .28f, -.30f, .10f, -.2f}},
    {{.86f, .02f, .60f, .42f, .40f, 0, 0, .1f, -.22f, .10f, .11f, -.9f, .14f, .02f, .13f, 0, .26f, -.40f, .10f, .26f, -.40f, .10f, -.1f}},
    {{1, 0, .90f, .03f, .08f, 0, 0, 0, -.05f, 0, .10f, -.1f, .06f, 0, .11f, 0, .10f, -.47f, .07f, .10f, -.47f, .07f, -.05f}}};
// Over a low wall or a fence: the left hand takes the weight while the legs swing across.
static const PoseKey CK_VAULT[] = {
    {{0, 0, .86f, .14f, .14f, 0, .1f, -.2f, .20f, .05f, .09f, -.1f, -.30f, .05f, .10f, -.9f, .36f, -.20f, .06f, .05f, -.36f, .16f, -.15f}},
    {{.30f, .02f, .98f, .28f, .22f, -.20f, .3f, -.3f, .0f, .38f, .02f, -.9f, .12f, .60f, .26f, -.5f, .16f, -.44f, .06f, .10f, -.12f, .34f, -.15f}},
    {{.62f, .04f, 1.02f, .10f, .28f, -.22f, .35f, -.4f, .34f, .60f, .02f, -.1f, .42f, .66f, .26f, .1f, -.16f, -.44f, .10f, .24f, .0f, .34f, -.15f}},
    {{1, 0, .82f, .10f, .22f, 0, 0, 0, .20f, 0, .11f, .1f, -.08f, .06f, .12f, -.3f, .12f, -.26f, .24f, .22f, -.16f, .24f, -.2f}}};
static const PoseKey CK_COWER[] = {
    {{0, -.02f, .60f, .16f, .62f, 0, 0, .05f, .10f, 0, .12f, 0, -.14f, 0, .12f, -.45f, .16f, .24f, -.06f, .14f, .28f, -.06f, -.7f}},
    {{1, -.06f, .36f, .22f, .86f, 0, 0, 0, .08f, 0, .12f, 0, -.16f, 0, .13f, -.8f, .06f, .20f, -.11f, .04f, .22f, -.11f, -1.0f}}};
static const PoseKey CK_HANDSUP[] = {{{0, 0, .947f, 0, .03f, 0, 0, 0, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .10f, .40f, .14f, .10f, .40f, .14f, 0}},
                                     {{1, 0, .932f, .02f, .02f, 0, 0, .04f, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .07f, .43f, .10f, .07f, .43f, .10f, -.05f}}};
static const PoseKey CK_FALLEN[] = {
    {{0, 0, .12f, -1.48f, .03f, 0, 0, .1f, .62f, .16f, .14f, .4f, .82f, .05f, .16f, 1.2f, .10f, -.38f, .24f, .20f, -.20f, .30f, 1.2f}},
    {{1, 0, .12f, -1.30f, .12f, .05f, 0, -.1f, .60f, .18f, .12f, .4f, .78f, .06f, .18f, 1.2f, .12f, -.30f, .20f, .24f, -.12f, .18f, 1.0f}}};
// What he does while nobody touches the controls.
static const PoseKey CK_STRETCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.8f, 0, .954f, -.04f, -.02f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .12f, .30f, .10f, .12f, .30f, .10f, .15f}},
    {{1.5f, 0, .967f, -.07f, -.08f, .06f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .02f, .52f, -.06f, .02f, .52f, -.06f, .45f}},
    {{2.2f, 0, .962f, -.06f, -.08f, -.07f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .0f, .52f, -.06f, .02f, .52f, -.06f, .40f}},
    {{3.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_WATCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.16f, -.14f, .06f, -.50f, .06f, -.40f}},
    {{1.6f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.15f, -.14f, .06f, -.50f, .06f, -.42f}},
    {{2.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_SHAKE[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{.8f, 0, .932f, 0, .08f, -.08f, -.1f, .1f, .04f, 0, .08f, 0, .02f, .12f, .16f, -.5f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{1.1f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.30f}},
    {{1.7f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
#define CLIP(a) \
  Clip { a, (int)(sizeof(a) / sizeof(a[0])) }
static const Clip CL_JAB = CLIP(CK_JAB), CL_CROSS = CLIP(CK_CROSS), CL_HOOK = CLIP(CK_HOOK), CL_KICK = CLIP(CK_KICK), CL_BAT = CLIP(CK_BAT),
                  CL_LAND = CLIP(CK_LAND), CL_ROLL = CLIP(CK_ROLL), CL_UPBACK = CLIP(CK_UPBACK), CL_UPFRONT = CLIP(CK_UPFRONT), CL_CLIMB = CLIP(CK_CLIMB),
                  CL_VAULT = CLIP(CK_VAULT), CL_COWER = CLIP(CK_COWER), CL_HANDSUP = CLIP(CK_HANDSUP), CL_FALLEN = CLIP(CK_FALLEN),
                  CL_STRETCH = CLIP(CK_STRETCH), CL_WATCH = CLIP(CK_WATCH), CL_SHAKE = CLIP(CK_SHAKE);
#undef CLIP

static PoseKey keyAt(const Clip &c, float t) {  // smooth through the keys, flat at both ends
  if (t <= c.k[0].v[0]) return c.k[0];
  if (t >= c.len()) return c.k[c.n - 1];
  int i = 1;
  while (c.k[i].v[0] < t) i++;
  const float *a = c.k[i - 1].v, *b = c.k[i].v;
  float h = b[0] - a[0], u = (t - a[0]) / h, u2 = u * u, u3 = u2 * u;
  PoseKey o;
  o.v[0] = t;
  for (int k = 1; k < KP_N; k++) {
    float ma = i > 1 ? (b[k] - c.k[i - 2].v[k]) / (b[0] - c.k[i - 2].v[0]) : 0, mb = i + 1 < c.n ? (c.k[i + 1].v[k] - a[k]) / (c.k[i + 1].v[0] - a[0]) : 0;
    if (i > 1 && (a[k] - c.k[i - 2].v[k]) * (b[k] - a[k]) <= 0) ma = 0;
    if (i + 1 < c.n && (b[k] - a[k]) * (c.k[i + 1].v[k] - b[k]) <= 0) mb = 0;
    o.v[k] = a[k] * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b[k] * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
  }
  return o;
}
static PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t) {
  PoseKey o;
  for (int i = 0; i < KP_N; i++) o.v[i] = lerpM(a.v[i], b.v[i], t);
  return o;
}
static BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip = 0) {
  const float *k = key.v;
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  b.shW = L.fem ? .158f : .185f;
  auto turn = [&](float a) { return U * cosf(a) + F * sinf(a); };
  auto front = [&](float a) { return F * cosf(a) - U * sinf(a); };
  float tl = k[KP_TILT], tb = tl + k[KP_BEND];
  vec3 ff = front(tl), sf = front(tb);
  b.up = norm(turn(tl) + R_ * k[KP_SIDE]);
  b.spine = norm(turn(tb) + R_ * (k[KP_SIDE] * 1.4f));
  b.hipR = norm(projPlane(R_ * cosf(k[KP_HTW]) + ff * sinf(k[KP_HTW]), b.up));
  b.shR = norm(projPlane(R_ * cosf(k[KP_STW]) + sf * sinf(k[KP_STW]), b.spine));
  sf = norm(projPlane(sf, b.spine));
  b.pelvis = p + F * k[KP_X] + U * k[KP_Y];
  b.look = F * cosf(k[KP_LOOK]) + U * sinf(k[KP_LOOK]);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, *f = k + (q ? KP_RX : KP_LX), *h = k + (q ? KP_BX : KP_AX), pt = f[3], pv = sinf(pt) < 0 ? .13f : -.06f;
    vec3 d0 = norm(F + R_ * (o * .14f)), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt),
         at = p + F * f[0] + d0 * pv + U * f[1] + R_ * (o * f[2]), an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = ff + R_ * (o * .14f);
    vec3 sh = shoulderAt(b, q);
    (q ? b.haR : b.haL) = sh + sf * h[0] + b.spine * h[1] + b.shR * (o * h[2]);
    (q ? b.elbR : b.elbL) = -sf * .75f - b.spine * .55f + b.shR * (o * .55f);
    if (grip > 0) (q ? b.pmR : b.pmL) = restPalm(norm((q ? b.haR : b.haL) - sh + sf * .1f), sf, b.spine, q) * lerpM(.07f, .112f, grip);
  }
  return b;
}
static Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip = 0) {
  return sized(solveBody(poseBody(p, yaw, keyAt(c, t), L, grip)), p, L.scale);
}
// Puts a hand somewhere definite. w 0..1 how much; pole: where the elbow points; palm: the way the palm faces (its length sets the grip, .11 is a fist).
static void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm = {0, 0, 0}) {
  vec3 &h = q ? b.haR : b.haL, &e = q ? b.elbR : b.elbL;
  h = lerpM(h, target, w);
  e = lerpM(norm(e), norm(pole), w);
  if (len(palm) > .01f && w > .5f) (q ? b.pmR : b.pmL) = palm;
}
// Turns a closed hand so that what it holds sticks out of the thumb side along t.
static void gripAlong(BodyIn &b, int q, vec3 t) {
  vec3 fd = norm((q ? b.haR : b.haL) - shoulderAt(b, q));
  vec3 pm = norm(cross(t, fd));
  (q ? b.pmR : b.pmL) = pm * (q ? .112f : -.112f);
}
// Both hands on a gun pointed along d. kick 0..1 is the recoil; small guns are held at arm's length, long ones close.
static void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick) {
  vec3 up = norm(projPlane({0, 1, 0}, d)), r = cross(d, up), ch = b.pelvis + b.spine * .36f;
  b.look = norm(lerpM(b.look, d, w));
  vec3 f0 = norm(flat(d)), sr = cross(f0, vec3{0, 1, 0});
  b.shR = norm(lerpM(b.shR, projPlane(sr + f0 * (smg ? -.30f : .10f), b.spine), w));
  b.hipR = norm(lerpM(b.hipR, projPlane(sr - f0 * .12f, b.up), w * .6f));
  vec3 g = ch + vec3{0, smg ? .06f : .15f, 0} + d * (smg ? .30f : .48f) + r * (smg ? .12f : .05f) - d * (.07f * kick) + up * (.05f * kick);
  reachTo(b, 1, g, -up * .9f + r * .5f, w, -r * .112f);
  reachTo(b, 0, smg ? g + d * .13f - r * .03f + up * .012f : g - r * .055f - up * .035f - d * .01f, -up * .8f - r * .6f, w,
          smg ? up * .1f + r * .05f : r * .112f);
}

// ---- working with finished skeletons ---------------------------------------------
static const int8_t PARENT[J_N] = {-1,     J_PELVIS, J_CHEST,  J_NECK, J_HEAD, J_CHEST, J_SHL, J_ELL, J_CHEST, J_SHR, J_ELR, J_PELVIS,
                                   J_HIPL, J_KNL,    J_PELVIS, J_HIPR, J_KNR,  J_ANL,   J_ANR, J_ANL, J_ANR,   J_HAL, J_HAR};
// Between two poses, bone by bone, so that limbs keep their length on the way.
static Skel blendSkel(const Skel &a, const Skel &b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  Skel o;
  o.j[0] = lerpM(a.j[0], b.j[0], t);
  for (int i = 1; i < J_N; i++) {
    int p = PARENT[i];
    vec3 u = a.j[i] - a.j[p], v = b.j[i] - b.j[p];
    float lu = len(u), lv = len(v);
    vec3 d = u * ((1 - t) / std::max(lu, 1e-5f)) + v * (t / std::max(lv, 1e-5f));
    if (dot(d, d) < 1e-4f) d = cross(u, vec3{.3f, .9f, .2f});
    o.j[i] = o.j[p] + norm(d) * lerpM(lu, lv, t);
  }
  return o;
}
static Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1) {
  quat q = qaxis({0, 1, 0}, y0 - y1);
  for (auto &p : k.j) p = to + qrot(q, p - from);
  return k;
}  // carries a pose along with a body that has moved and turned
