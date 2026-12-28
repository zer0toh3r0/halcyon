// ---- the bodies of the dead ---------------------------------------------------
// Looks, animation, wounds and pieces. 41_zed_mind.inc decides what they do.
namespace under {
// A limp body: eleven rigid bodies, made by ragOpen() in 41_zed_mind.inc from z.sk with ragShape(), then ragBind(). From then on zedPose() fills z.sk from them.
enum { RG_PELVIS, RG_CHEST, RG_HEAD, RG_UARML, RG_FARML, RG_UARMR, RG_FARMR, RG_THIGHL, RG_SHINL, RG_THIGHR, RG_SHINR, RG_N };
static const int RAG_MAX = 24;
static const int8_t RAG_UP[RG_N] = {-1, RG_PELVIS, RG_CHEST, RG_CHEST, RG_UARML, RG_CHEST, RG_UARMR, RG_PELVIS, RG_THIGHL, RG_PELVIS, RG_THIGHR};           // what each part hangs on
static const int8_t RAG_AT[RG_N] = {-1, J_CHEST, J_NECK, J_SHL, J_ELL, J_SHR, J_ELR, J_HIPL, J_KNL, J_HIPR, J_KNR};                                          // the joint it hangs by
static const int8_t RAG_OF[RG_N] = {ZP_BELLY, ZP_CHEST, ZP_HEAD, ZP_ARML, ZP_ARML, ZP_ARMR, ZP_ARMR, ZP_LEGL, ZP_LEGL, ZP_LEGR, ZP_LEGR};                    // the Part it belongs to; not made when that is gone
static const int8_t RAG_JOINT[J_N] = {RG_PELVIS, RG_CHEST, RG_CHEST, RG_HEAD, RG_HEAD, RG_CHEST, RG_UARML, RG_FARML, RG_CHEST, RG_UARMR, RG_FARMR, RG_PELVIS,  // which part carries each joint of the Skel
                                      RG_THIGHL, RG_SHINL, RG_PELVIS, RG_THIGHR, RG_SHINR, RG_SHINL, RG_SHINR, RG_SHINL, RG_SHINR, RG_FARML, RG_FARMR};
static struct Rag {
  bool on = false, still = false;  // still: it has come to rest and the bodies are gone
  int z = -1;                      // whose, index into zed
  uint32_t id = 0;                 // and his Zed::id, as the slot may have been given away since
  float t = 0, calm = 0;           // seconds since he went limp, and since he last moved
  uint32_t part[RG_N] = {}, joint[RG_N] = {};  // 0: that part is gone
  vec3 bind[J_N];                  // each joint as seen from its part
} rag[RAG_MAX];
static quat turnTo(vec3 a, vec3 b) {  // the shortest turn from a to b, both of length 1
  const vec3 c = cross(a, b);
  const float d = dot(a, b);
  if (d < -.9995f) return qaxis(norm(fabsf(a.y) < .9f ? cross(a, vec3{0, 1, 0}) : cross(a, vec3{1, 0, 0})), PI);
  return qnorm({c.x, c.y, c.z, 1 + d});
}
// The capsule for a part of him as he stands: along local y, half without the caps.
static void ragShape(const Zed &z, int k, vec3 &p, quat &q, float &r, float &half, float &mass) {
  static const float R_[RG_N] = {.125f, .145f, .095f, .050f, .042f, .050f, .042f, .078f, .052f, .078f, .052f}, M_[RG_N] = {13, 22, 5, 2.4f, 1.8f, 2.4f, 1.8f, 8.5f, 4.5f, 8.5f, 4.5f};
  const vec3 *j = z.sk.j;
  vec3 a, b;
  switch (k) {
    case RG_PELVIS: a = (j[J_HIPL] + j[J_HIPR]) * .5f, b = lerpM(j[J_PELVIS], j[J_CHEST], .5f); break;
    case RG_CHEST: a = lerpM(j[J_PELVIS], j[J_CHEST], .72f), b = lerpM(j[J_CHEST], j[J_NECK], .9f); break;
    case RG_HEAD: a = lerpM(j[J_NECK], j[J_HEAD], .75f), b = j[J_HEAD] + (j[J_HEAD] - j[J_NECK]) * .35f; break;
    case RG_UARML: case RG_UARMR: a = j[k == RG_UARML ? J_SHL : J_SHR], b = j[k == RG_UARML ? J_ELL : J_ELR]; break;
    case RG_FARML: case RG_FARMR: a = j[k == RG_FARML ? J_ELL : J_ELR], b = j[k == RG_FARML ? J_HAL : J_HAR], b += (b - a) * .35f; break;
    case RG_THIGHL: case RG_THIGHR: a = j[k == RG_THIGHL ? J_HIPL : J_HIPR], b = j[k == RG_THIGHL ? J_KNL : J_KNR]; break;
    default: a = j[k == RG_SHINL ? J_KNL : J_KNR], b = j[k == RG_SHINL ? J_SOL : J_SOR]; break;
  }
  const float L = std::max(.02f, len(b - a));
  r = R_[k] * z.scale;
  half = std::max(.01f, L * .5f - (k == RG_PELVIS || k == RG_CHEST || k == RG_HEAD ? .3f * r : r));
  mass = M_[k] * z.scale * z.scale * z.scale;
  p = (a + b) * .5f;
  q = turnTo({0, 1, 0}, norm(b - a));
}
static void ragBind(Rag &g, const Skel &s) {  // the bodies are where s has them: remember how the joints sit on them
  for (int i = 0; i < J_N; i++) {
    int k = RAG_JOINT[i];
    while (k > 0 && !g.part[k]) k = RAG_UP[k];
    const phys::Body b = space.get(g.part[k]);
    g.bind[i] = qrot(qconj(b.q), s.j[i] - b.p);
  }
}
static Skel ragSkel(const Rag &g, float mix = 1) {  // and back
  phys::Body b[RG_N];
  for (int k = 0; k < RG_N; k++) b[k] = g.part[k] ? space.get(g.part[k], mix) : b[k ? RAG_UP[k] : 0];
  Skel s;
  for (int i = 0; i < J_N; i++) s.j[i] = b[RAG_JOINT[i]].p + qrot(b[RAG_JOINT[i]].q, g.bind[i]);
  return s;
}

// ---- moving -----------------------------------------------------------------------
// A pose is the place of the pelvis and the directions of twenty bones in the body's own frame (x forward, y up, z to his right), as tools/clips.py wrote them.
enum { ZD_SPINE, ZD_HIPS, ZD_CHEST, ZD_SHO, ZD_SKULL, ZD_LOOK, ZD_UAL, ZD_FAL, ZD_PML, ZD_UAR, ZD_FAR, ZD_PMR, ZD_THL, ZD_SHL, ZD_FTL, ZD_SOL, ZD_THR, ZD_SHR, ZD_FTR, ZD_SOR, ZD_N };
struct ZPose {
  vec3 pel, d[ZD_N];
};
static const std::vector<ZPose> &zclip(int c) {
  static std::vector<ZPose> K[ZC_N];
  static const bool once = [] {
    for (int c = 0; c < ZC_N; c++) {
      std::vector<uint8_t> b;
      uint32_t acc = 0;
      int bits = 0;
      for (const char *s = ZCLIP[c].data; *s && *s != '='; s++) {
        const char h = *s;
        const int v = h >= 'A' && h <= 'Z' ? h - 'A' : h >= 'a' && h <= 'z' ? h - 'a' + 26 : h >= '0' && h <= '9' ? h - '0' + 52 : h == '+' ? 62 : 63;
        acc = acc << 6 | (uint32_t)v;
        if ((bits += 6) >= 8) b.push_back((uint8_t)(acc >> (bits -= 8)));
      }
      K[c].resize(ZCLIP[c].keys);
      for (int k = 0; k < ZCLIP[c].keys; k++) {
        const uint8_t *q = &b[k * 66];
        auto mm = [&](int i) { return (int16_t)(q[i] | q[i + 1] << 8) * .001f; };
        K[c][k].pel = {mm(0), mm(2), mm(4)};
        for (int i = 0; i < ZD_N; i++) K[c][k].d[i] = norm(vec3{(float)(int8_t)q[6 + i * 3], (float)(int8_t)q[7 + i * 3], (float)(int8_t)q[8 + i * 3]});
      }
    }
    return true;
  }();
  (void)once;
  return K[c];
}
static ZPose zmix(const ZPose &a, const ZPose &b, float t) {
  ZPose o;
  o.pel = lerpM(a.pel, b.pel, t);
  for (int i = 0; i < ZD_N; i++) {
    const float c = dot(a.d[i], b.d[i]);
    vec3 v = lerpM(a.d[i], b.d[i], t);
    if (c < .4f && c > -.995f) {  // far apart: round the arc at an even pace, or an arm would be thrown over in a moment
      const float w = acosf(c);
      v = a.d[i] * sinf((1 - t) * w) + b.d[i] * sinf(t * w);
    }
    if (len(v) < .05f) v = b.d[i];
    o.d[i] = norm(v);
  }
  return o;
}
static ZPose zsample(int c, float u) {  // u 0..1 through the clip
  const auto &K = zclip(c);
  const int n = (int)K.size();
  const bool loop = ZCLIP[c].loop;
  float x = loop ? (u - floorf(u)) * n : sat(u) * (n - 1);
  const int i = std::min((int)x, n - 1), j = loop ? (i + 1) % n : std::min(i + 1, n - 1);
  return zmix(K[i], K[j], x - i);
}
static ZPose zmirror(ZPose p) {
  p.pel.z = -p.pel.z;
  for (vec3 &d : p.d) d.z = -d.z;
  p.d[ZD_HIPS] = -p.d[ZD_HIPS], p.d[ZD_SHO] = -p.d[ZD_SHO];
  for (int i = 0; i < 3; i++) std::swap(p.d[ZD_UAL + i], p.d[ZD_UAR + i]);
  for (int i = 0; i < 4; i++) std::swap(p.d[ZD_THL + i], p.d[ZD_THR + i]);
  return p;
}
static void zturn(ZPose &p, int a, int b, quat q) {
  for (int i = a; i <= b; i++) p.d[i] = qrot(q, p.d[i]);
}
static void zupper(ZPose &p, quat q) { zturn(p, ZD_CHEST, ZD_PMR, q), p.d[ZD_SPINE] = norm(p.d[ZD_SPINE] + qrot(q, p.d[ZD_SPINE])); }
static Skel zbones(const ZPose &p, float shW) {  // in the body's own frame, at scale 1
  Skel s;
  vec3 *j = s.j;
  j[J_PELVIS] = p.pel + vec3{0, .035f, 0};
  const vec3 up = p.d[ZD_SPINE], hr = norm(projPlane(p.d[ZD_HIPS], up)), nu = p.d[ZD_CHEST], sr = norm(projPlane(p.d[ZD_SHO], nu));
  j[J_HIPL] = j[J_PELVIS] - hr * .095f - up * .03f;
  j[J_HIPR] = j[J_PELVIS] + hr * .095f - up * .03f;
  j[J_CHEST] = j[J_PELVIS] + up * .36f;
  j[J_NECK] = j[J_CHEST] + nu * .145f;
  j[J_HEAD] = j[J_NECK] + p.d[ZD_SKULL] * .14f;
  j[J_LOOK] = j[J_HEAD] + p.d[ZD_LOOK] * .2f;
  for (int q = 0; q < 2; q++) {
    const int A = q ? ZD_UAR : ZD_UAL, L = q ? ZD_THR : ZD_THL, S0 = q ? J_SHR : J_SHL, H = q ? J_HIPR : J_HIPL;
    const vec3 ua = p.d[A];
    j[S0] = j[J_CHEST] + nu * (.085f + .05f * sat(dot(ua, nu) + .2f)) + sr * (q ? shW : -shW) + projPlane(ua, sr) * .015f;
    j[S0 + 1] = j[S0] + ua * UARM;
    j[S0 + 2] = j[S0 + 1] + p.d[A + 1] * FARM;
    j[q ? J_PMR : J_PML] = j[S0 + 2] + p.d[A + 2] * .07f;
    j[H + 1] = j[H] + p.d[L] * THIGH;
    j[H + 2] = j[H + 1] + p.d[L + 1] * SHIN;
    j[q ? J_TOER : J_TOEL] = j[H + 2] + p.d[L + 2] * .15f;
    j[q ? J_SOR : J_SOL] = j[H + 2] - p.d[L + 3] * ANKLE;
  }
  return s;
}
static ZPose zposeOf(const Skel &s, vec3 at, float yaw, float scale) {  // a pose out of a body, to blend from
  const quat q = qaxis({0, 1, 0}, yaw);  // undoes the heading
  auto D = [&](int a, int b) { return qrot(q, norm(s.j[b] - s.j[a])); };
  ZPose p;
  p.pel = qrot(q, s.j[J_PELVIS] - at) / scale - vec3{0, .035f, 0};
  p.d[ZD_SPINE] = D(J_PELVIS, J_CHEST), p.d[ZD_HIPS] = D(J_HIPL, J_HIPR), p.d[ZD_CHEST] = D(J_CHEST, J_NECK), p.d[ZD_SHO] = D(J_SHL, J_SHR);
  p.d[ZD_SKULL] = D(J_NECK, J_HEAD), p.d[ZD_LOOK] = D(J_HEAD, J_LOOK);
  p.d[ZD_UAL] = D(J_SHL, J_ELL), p.d[ZD_FAL] = D(J_ELL, J_HAL), p.d[ZD_PML] = D(J_HAL, J_PML), p.d[ZD_UAR] = D(J_SHR, J_ELR), p.d[ZD_FAR] = D(J_ELR, J_HAR), p.d[ZD_PMR] = D(J_HAR, J_PMR);
  p.d[ZD_THL] = D(J_HIPL, J_KNL), p.d[ZD_SHL] = D(J_KNL, J_ANL), p.d[ZD_FTL] = D(J_ANL, J_TOEL), p.d[ZD_SOL] = D(J_SOL, J_ANL);
  p.d[ZD_THR] = D(J_HIPR, J_KNR), p.d[ZD_SHR] = D(J_KNR, J_ANR), p.d[ZD_FTR] = D(J_ANR, J_TOER), p.d[ZD_SOR] = D(J_SOR, J_ANR);
  return p;
}
static inline float sq(float v) { return v * v; }
static float zhash(uint32_t s, int k) { return Rng(s * 2654435761u ^ (uint32_t)k * 40503u).f(); }

// What this part keeps for each of them besides the Zed itself.
struct ZWound {
  uint8_t bone = 0;
  vec3 p, n;  // on the body as it was built
  float r = .02f;
};
static const int ZWOUNDS = 24;
struct ZBody {
  uint32_t id = 0;
  int act = -1, cast = 0, walk = 0, run_ = 0, nw = 0;
  ZPose from, last;
  float blendT = 9, blendD = .2f, ph = 0, turn = 0, yaw = 0, jerkT = 0, still = 0, drop = 0;
  float sp = 0, k = 0;  // how fast he goes and how much of that is running, without the jolts
  float way = 1;        // forwards, or -1 when he is driven back: his legs know it
  vec3 lurch;           // where the blow throws him, in his own frame
  int fall = 0;         // the clip he went down with
  vec3 pin[2], off[2], foot[2];  // a foot that stands stays where it is: the place in the world, how far that is from the clip's, where the clip had it last
  uint8_t held[2] = {0, 0};
  vec3 jerk, hit, hitV;
  float gush = 0;  // seconds a fresh stump goes on spurting
  int gushAt = 0;
  unsigned bare = 0;   // pieces of armour that have come off, and the jaw: Z?_ bits
  ZWound w[ZWOUNDS];
  std::vector<std::pair<uint32_t, float>> paint[3];  // corners of each mesh that his wounds have reddened
};
static ZBody zbody[ZMAX];

// ---- the bones a skin hangs on ------------------------------------------------------
enum { ZB_PELVIS, ZB_WAIST, ZB_CHEST, ZB_NECK, ZB_HEAD, ZB_JAW, ZB_UAL, ZB_FAL, ZB_HAL, ZB_UAR, ZB_FAR, ZB_HAR, ZB_THL, ZB_SHL, ZB_FTL, ZB_THR, ZB_SHR, ZB_FTR, ZB_N };
static const uint8_t ZB_PART[ZB_N] = {ZP_BELLY, ZP_BELLY, ZP_CHEST, ZP_HEAD, ZP_HEAD, ZP_HEAD, ZP_ARML, ZP_ARML, ZP_ARML, ZP_ARMR, ZP_ARMR, ZP_ARMR, ZP_LEGL, ZP_LEGL, ZP_LEGL, ZP_LEGR, ZP_LEGR, ZP_LEGR};
struct ZFrame {
  vec3 p;
  quat q;
};
static void zframes(const Skel &s, float jaw, float scale, ZFrame *f) {
  const vec3 *j = s.j;
  const vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), hr = norm(j[J_HIPR] - j[J_HIPL]), nu = norm(j[J_NECK] - j[J_CHEST]), sr = norm(j[J_SHR] - j[J_SHL]);
  f[ZB_PELVIS] = {j[J_PELVIS], qbasis(cross(up, hr), up)};
  f[ZB_CHEST] = {j[J_CHEST], qbasis(cross(nu, sr), nu)};
  f[ZB_WAIST] = {lerpM(j[J_PELVIS], j[J_CHEST], .5f), qlerp(f[ZB_PELVIS].q, f[ZB_CHEST].q, .5f)};
  const vec3 hu = norm(j[J_HEAD] - j[J_NECK]);
  f[ZB_HEAD] = {j[J_HEAD] + nu * (HEAD_UP * scale), qbasis(j[J_LOOK] - j[J_HEAD], hu)};
  f[ZB_NECK] = {j[J_NECK], qlerp(f[ZB_CHEST].q, f[ZB_HEAD].q, .5f)};
  f[ZB_JAW] = {f[ZB_HEAD].p + qrot(f[ZB_HEAD].q, vec3{-.004f, -.012f, 0} * scale), qmul(f[ZB_HEAD].q, qaxis({0, 0, 1}, -jaw))};
  for (int q = 0; q < 2; q++) {
    const int S0 = q ? J_SHR : J_SHL, A = q ? ZB_UAR : ZB_UAL, H = q ? J_HIPR : J_HIPL, L = q ? ZB_THR : ZB_THL;
    const vec3 ua = norm(j[S0 + 1] - j[S0]), fa = norm(j[S0 + 2] - j[S0 + 1]), th = norm(j[H + 1] - j[H]), sh = norm(j[H + 2] - j[H + 1]);
    f[A] = {j[S0], qmul(turnTo(qrot(f[ZB_CHEST].q, norm(vec3{.12f, -.64f, q ? .76f : -.76f})), ua), f[ZB_CHEST].q)};
    f[A + 1] = {j[S0 + 1], qmul(turnTo(ua, fa), f[A].q)};
    vec3 pm = norm(j[q ? J_PMR : J_PML] - j[S0 + 2]);
    const float b = dot(pm, fa);
    if (fabsf(b) > .75f) pm = norm(pm - fa * (b - .75f * sgn(b)));
    vec3 hx = projPlane(fa, pm);
    f[A + 2] = {j[S0 + 2], qbasis(len(hx) > .05f ? hx : fa, pm)};
    f[L] = {j[H], qmul(turnTo(qrot(f[ZB_PELVIS].q, {0, -1, 0}), th), f[ZB_PELVIS].q)};
    f[L + 1] = {j[H + 1], qmul(turnTo(th, sh), f[L].q)};
    f[L + 2] = {j[H + 2], qbasis(j[q ? J_TOER : J_TOEL] - j[H + 2], j[H + 2] - j[q ? J_SOR : J_SOL])};
  }
}
static mat4 zmat(const ZFrame &f, float s = 1) {
  mat4 m = mQuat(f.q);
  for (int i = 0; i < 12; i++) m.m[i] *= s;
  m.m[12] = f.p.x, m.m[13] = f.p.y, m.m[14] = f.p.z;
  return m;
}
static vec3 zin(const ZFrame &f, vec3 p) { return qrot(qconj(f.q), p - f.p); }

// ---- the cast ------------------------------------------------------------------------
// Forty station casualties, made in the neutral stance by the Night Loop atelier.
// Bodies are baked once in three resolutions. From then on a body is only bent. Triangles are sorted into groups, so that what has come off is left out and its stump shows instead.
enum { ZG_STUMP = ZP_N, ZG_JAW = 2 * ZP_N, ZG_NOJAW, ZG_HELM, ZG_PLATE, ZG_SHIELD, ZG_GLOW, ZG_N };
struct ZBind {
  uint8_t a, b, c, wa;  // three bones and the shares of the first two; the third gets the rest
  uint8_t wb, part, pad[2];
};
struct ZHide {
  std::vector<Vtx> v;
  std::vector<ZBind> w;
  std::vector<uint16_t> i;
  int first[ZG_N + 1] = {};
};
struct ZCast {
  int kind = 0, role = 0;
  uint32_t seed = 1;
  Look look;
  float shW = .185f, open = .2f;  // open: how far the jaw hangs
  vec3 tone;
  Skel sk;            // the neutral stance
  ZFrame at[ZB_N];
  ZHide lod[3];
  vec3 eye[2];
  float ms = 0;  // what it took to make
  std::atomic<int> state{0};  // 0 not begun, 1 being made, 2 there
};
static const int ZCAST = 40;
static ZCast zcast[ZCAST];

static float znoise(vec3 p) {  // 0..1, smooth, about one bump a metre
  const float fx = floorf(p.x), fy = floorf(p.y), fz = floorf(p.z);
  const int x = (int)fx, y = (int)fy, z = (int)fz;
  vec3 f{p.x - fx, p.y - fy, p.z - fz};
  f = {f.x * f.x * (3 - 2 * f.x), f.y * f.y * (3 - 2 * f.y), f.z * f.z * (3 - 2 * f.z)};
  auto h = [&](int a, int b, int c) {
    uint32_t n = (uint32_t)(x + a) * 73856093u ^ (uint32_t)(y + b) * 19349663u ^ (uint32_t)(z + c) * 83492791u;
    n = (n ^ n >> 13) * 1274126177u;
    return (n >> 8 & 0xffff) * (1 / 65535.f);
  };
  return lerpM(lerpM(lerpM(h(0, 0, 0), h(1, 0, 0), f.x), lerpM(h(0, 1, 0), h(1, 1, 0), f.x), f.y), lerpM(lerpM(h(0, 0, 1), h(1, 0, 1), f.x), lerpM(h(0, 1, 1), h(1, 1, 1), f.x), f.y), f.z);
}
static float zfbm(vec3 p) { return znoise(p) * .55f + znoise(p * 2.1f + vec3{7, 3, 1}) * .29f + znoise(p * 4.3f + vec3{1, 9, 4}) * .16f; }

enum ZRole { ZR_OFFICE, ZR_TOURIST, ZR_COP, ZR_NURSE, ZR_BUILDER, ZR_JOGGER, ZR_SKATER, ZR_BRIDE, ZR_MASCOT, ZR_VENDOR, ZR_CONDUCTOR, ZR_COAT, ZR_WOMAN, ZR_ANY, ZR_RIOT, ZR_SHIRTLESS };
static void zdress(ZCast &c) {
  static const uint8_t SHAMB[] = {ZR_OFFICE, ZR_NURSE, ZR_BUILDER, ZR_COP, ZR_TOURIST, ZR_BRIDE, ZR_VENDOR, ZR_WOMAN, ZR_COAT, ZR_MASCOT, ZR_OFFICE, ZR_ANY, ZR_WOMAN, ZR_ANY},
                       RUNS[] = {ZR_JOGGER, ZR_SKATER, ZR_JOGGER, ZR_ANY, ZR_SKATER, ZR_WOMAN};
  // which slot of the cast is whom: 14 shamblers, 6 runners, 3 brutes, 4 spitters, 4 crawlers, 4 bursters, 3 in riot gear, 2 conductors
  const int i = (int)(&c - zcast);
  c.kind = i < 14 ? Z_SHAMBLER : i < 20 ? Z_RUNNER : i < 23 ? Z_BRUTE : i < 27 ? Z_SPITTER : i < 31 ? Z_CRAWLER : i < 35 ? Z_BURSTER : i < 38 ? Z_ARMOR : Z_BOSS;
  c.seed = 977 + i * 131;
  c.role = c.kind == Z_SHAMBLER ? SHAMB[i] : c.kind == Z_RUNNER ? RUNS[i - 14] : c.kind == Z_ARMOR ? ZR_RIOT : c.kind == Z_BOSS ? ZR_CONDUCTOR : c.kind == Z_BRUTE ? (i == 20 ? ZR_BUILDER : i == 21 ? ZR_SHIRTLESS : ZR_VENDOR) : c.kind == Z_CRAWLER ? (i & 1 ? ZR_OFFICE : ZR_TOURIST) : ZR_ANY;
  Rng r(c.seed);
  Look &l = c.look;
  auto role = [&](int k, int fem) {
    for (int t = 0; t < 40; t++) {
      l = roleLook(k, r);
      if (fem < 0 || l.fem == (fem > 0)) break;
    }
  };
  switch (c.role) {
    case ZR_OFFICE: role(RL_CLERK, -1), l.wear |= WR_TIE, l.trim = r.chance(.5f) ? rgb(0x8c1f26) : rgb(0x1f3f7d); break;
    case ZR_TOURIST: role(RL_TOURIST, 0), l.topT = 0, l.wear |= WR_SHORTS | WR_CAMERA, l.top = rgb(i & 1 ? 0xc2703a : 0x3f8aa8); break;
    case ZR_COP: role(RL_COP, 0); break;
    case ZR_NURSE: role(RL_NURSE, 1), l.top = l.pants = rgb(0x4a93a0); break;
    case ZR_BUILDER: role(RL_WORKER, 0), l.hat = rgb(0xd8a818); break;
    case ZR_JOGGER: role(RL_COURIER, -1), l.topT = i & 1 ? 0 : 6, l.longS = false, l.wear = WR_SHORTS, l.top = rgb(i & 1 ? 0xd04a7a : 0x2f8ac0), l.stripes = true, l.trim = rgb(0xd8d4c8), l.shoeT = 0, l.shoe = rgb(0xe2ded4), l.hatT = 0, l.phones = true, l.bag = 0; break;
    case ZR_SKATER: role(RL_ANY, 0), l.topT = 0, l.longS = i & 1, l.hatT = 2, l.capBack = true, l.top = rgb(i & 1 ? 0x8c2a2a : 0x35533a), l.top2 = rgb(0xa8a496), l.pants = rgb(0x5a6d8e), l.baggy = 1.6f, l.bag = 1, l.wear = 0, l.belly = 0, l.bulk = .95f; break;
    case ZR_BRIDE: role(RL_NURSE, 1), l.topT = 3, l.top = rgb(0xe8e2d6), l.pants = rgb(0xe0dacc), l.shoe = rgb(0xe0dacc), l.wear = 0, l.hatT = 0, l.hairT = 9; break;
    case ZR_MASCOT: role(RL_ANY, 0), l.topT = 5, l.top = rgb(0x7a6650), l.pants = rgb(0x7a6650), l.baggy = 1.6f, l.wear = 0, l.hatT = 0, l.hairT = 3, l.bag = 0, l.shoe = rgb(0xc88a80), l.belly = .6f; break;
    case ZR_VENDOR: role(RL_COOK, 0), l.hatT = 8, l.wear = WR_APRON, l.trim = rgb(0xd2cec4), l.belly = std::max(l.belly, .5f); break;
    case ZR_CONDUCTOR: role(RL_DOORMAN, 0), l.topT = 2, l.top = rgb(0x1c2a4a), l.hat = rgb(0x1c2a4a), l.pants = rgb(0x17181c), l.wear = WR_BRASS | WR_BADGE | WR_BELT, l.beard = 2; break;
    case ZR_COAT:
      for (int t = 0; t < 60 && (t == 0 || l.topT != 3); t++) l = citizenLook(r);
      break;
    case ZR_WOMAN:
      for (int t = 0; t < 60 && (t == 0 || !l.fem); t++) l = citizenLook(r);
      break;
    case ZR_RIOT: role(RL_COP, 0), l.hatT = 0, l.hairT = 3, l.wear = WR_BELT, l.glasses = false, l.shoeT = 2, l.top = rgb(0x1a1e28), l.pants = rgb(0x1a1e28), l.baggy = 1.35f, l.bulk = 1.12f; break;
    case ZR_SHIRTLESS: role(RL_ANY, 0), l.topT = 0, l.longS = false, l.top = rgb(0xb8b0a0), l.pants = rgb(0x3b4d6e), l.wear = 0, l.hatT = 0, l.hairT = 3, l.bag = 0; break;
    default: l = citizenLook(r); break;
  }
  const vec3 trim=rgb(c.kind==Z_SPITTER?0x6fff47:c.kind==Z_BRUTE || c.kind==Z_BOSS?0xff5824:i%3==0?0xff238b:0x28ebff);
  l.trim=trim;
  if(c.role!=ZR_BRIDE && c.role!=ZR_SHIRTLESS){
    l.top=lerpM(l.top,rgb(i%2?0x25356a:0x401242),.43f);
    l.pants=lerpM(l.pants,rgb(0x171731),.56f);
    if(i%3==1) l.top2=lerpM(l.top2,trim,.53f);
  }
  l.hold = 0;
  if (l.bag == 2 || l.bag == 4 || (l.bag == 3 && c.kind != Z_SHAMBLER)) l.bag = 0;
  if (l.hatT == 5) l.hatT = 0;
  l.face = c.seed;
  l.eyes = 0;
  l.scale = 1;
  l.glasses = l.glasses && r.chance(.5f);
  if (c.kind == Z_BRUTE) l.bulk = 1.42f, l.belly = 1.25f, l.baggy = std::max(l.baggy, 1.4f), l.bag = 0, l.fem = false;
  if (c.kind == Z_BOSS) l.bulk = 1.36f, l.belly = .9f, l.fem = false;
  if (c.kind == Z_BURSTER) l.belly = 1.5f, l.bulk = 1.1f, l.bag = 0, l.topT = l.topT == 3 || l.topT == 5 ? 0 : l.topT, l.wear &= ~(WR_APRON | WR_VEST | WR_CAMERA);
  if (c.kind == Z_CRAWLER) l.bag = 0, l.skirt = false, l.topT = l.topT == 3 ? 2 : l.topT;
  if (c.kind == Z_SPITTER) l.bulk = .92f, l.wear &= ~(WR_SCARF | WR_TIE | WR_CAMERA), l.bag = 0;
  c.shW = (l.fem ? .158f : .185f) * (1 + .55f * (l.bulk - 1));
  c.open = c.kind == Z_SPITTER ? .42f : r.r(.10f, .36f);
  static const unsigned TONE[] = {0x737a62, 0x80836f, 0x68756a, 0x756b78, 0x87826f, 0x6a735a, 0x71666f};
  c.tone = rgb(c.kind == Z_SPITTER ? 0x857d66 : c.kind == Z_BURSTER ? 0x82765e : c.kind == Z_BRUTE ? 0x776c76 : TONE[r.i(7)]);
  ZPose p;
  p.pel = {0, .912f, 0};
  p.d[ZD_SPINE] = p.d[ZD_CHEST] = p.d[ZD_SKULL] = {0, 1, 0};
  p.d[ZD_HIPS] = p.d[ZD_SHO] = {0, 0, 1};
  p.d[ZD_LOOK] = {1, 0, 0};
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f;
    p.d[q ? ZD_UAR : ZD_UAL] = norm(vec3{.10f, -.70f, o * .70f});
    p.d[q ? ZD_FAR : ZD_FAL] = norm(vec3{.24f, -.70f, o * .66f});
    p.d[q ? ZD_PMR : ZD_PML] = norm(vec3{-.1f, -.6f, -o * .7f});
    p.d[q ? ZD_THR : ZD_THL] = norm(vec3{.03f, -1, o * .04f});
    p.d[q ? ZD_SHR : ZD_SHL] = norm(vec3{-.03f, -1, o * .02f});
    p.d[q ? ZD_FTR : ZD_FTL] = norm(vec3{1, 0, o * .15f});
    p.d[q ? ZD_SOR : ZD_SOL] = {0, 1, 0};
  }
  c.sk = zbones(p, c.shW);
  zframes(c.sk, 0, 1, c.at);
}

#include "NightLoopSkins.inc"

struct ZHole {
  vec3 p;
  float r;
  int what;  // 0 torn cloth, 1 a bite, 2 open ribs, 3 open belly
};
static void zbake(ZCast &c) {
  struct Unseen { Unseen() { gUnseen = true; } ~Unseen() { gUnseen = false; } } unseen;
  const Look &L = c.look;
  const vec3 *j = c.sk.j;
  Rng r(c.seed * 7 + 5);
  const vec3 off{r.r(0, 40), r.r(0, 40), r.r(0, 40)}, BLOOD{.150f, .0060f, .0050f}, GORE{.34f, .028f, .022f}, BONE{.72f, .66f, .50f};
  const bool skirt = ZTailor(c,0).longCut || c.role==ZR_VENDOR;
  const float bk = L.bulk;
  // where he was bitten and torn
  std::vector<ZHole> hole;
  std::vector<vec3> spot;
  auto trunk = [&](float a, float y, float k) {  // a point of the trunk: a = 0 in front, growing to his right
    const float bulge = L.belly * .085f * expf(-(y - 1.08f) * (y - 1.08f) * 60) * std::max(0.f, cosf(a));
    return vec3{(.112f * bk * cosf(a)) * k + bulge, y, .155f * bk * sinf(a) * k};
  };
  const float side = r.chance(.5f) ? 1.f : -1.f;
  if (c.kind == Z_BURSTER) hole.push_back({trunk(0, 1.06f, 1.1f) + vec3{.06f, 0, 0}, .20f, 0});
  else if (c.kind == Z_ARMOR) hole.push_back({lerpM(j[side > 0 ? J_KNR : J_KNL], j[side > 0 ? J_HIPR : J_HIPL], .4f), .07f, 0});
  else {
    if (r.chance(.62f)) hole.push_back({trunk(side * .75f, 1.21f, 1), .105f, 2});
    if (r.chance(.45f) || c.kind == Z_BRUTE) hole.push_back({trunk(-side * .35f, 1.03f, 1), .09f, 3});
    hole.push_back({j[side > 0 ? J_SHR : J_SHL] + vec3{.03f, .035f, -side * .04f}, .06f, 1});
  }
  for (int k = 0; k < 5; k++) {
    const int q = r.i(2), leg = r.i(5) < 3;
    const vec3 a = j[leg ? (q ? J_HIPR : J_HIPL) : (q ? J_SHR : J_SHL)], b = j[leg ? (q ? J_KNR : J_KNL) : (q ? J_ELR : J_ELL)], e = j[leg ? (q ? J_ANR : J_ANL) : (q ? J_HAR : J_HAL)];
    const float t = r.r(.35f, 1.7f);
    hole.push_back({(t < 1 ? lerpM(a, b, t) : lerpM(b, e, t - 1)) + vec3{r.r(-.02f, .08f), 0, r.r(-.05f, .05f)}, r.r(.035f, .075f), 0});
  }
  for (auto &h : hole) if (h.what || r.chance(.6f)) spot.push_back(h.p);
  spot.push_back(trunk(0, 1.30f, 1.1f));
  spot.push_back(j[side > 0 ? J_HAR : J_HAL]);
  auto wet = [&](vec3 p) {  // how bloody a place is; blood runs down
    float o = 0;
    const float n = zfbm(p * 14.f + off) - .5f, m = znoise(vec3{p.x * 50, p.y * 6, p.z * 50} + off) - .5f;
    for (vec3 s : spot) {
      vec3 d = p - s;
      d.y *= d.y < 0 ? .38f : 1.5f;
      const float f = len(d) + n * .20f + m * .085f;
      o = std::max(o, std::max(smooth(.098f, .076f, f), .8f * smooth(.26f, .16f, f) * smooth(.70f, .76f, znoise(p * 62.f + off))));
    }
    return o;
  };
  float slv[2], leg[2];  // how far along the limb the cloth still goes
  for (int q = 0; q < 2; q++) slv[q] = c.kind == Z_ARMOR || c.kind == Z_BOSS ? 9 : r.chance(.45f) ? r.r(.9f, 1.75f) : 9, leg[q] = skirt || c.kind == Z_ARMOR || c.kind == Z_BOSS ? 9 : r.chance(.5f) ? r.r(1.25f, 1.85f) : 9;
  Bust bust[2];
  for(int q=0;q<2;q++) ZTailor(c,q).sculpt(bust[q],q);
  c.eye[0] = bust[1].eye[0], c.eye[1] = bust[1].eye[1];
  const float hs = L.fem ? .95f : 1;
  const float my = (bust[1].grid[gid(R_MLI, 0)].y + bust[1].grid[gid(R_MUI, 0)].y) * .5f;
  auto lum = [](vec3 v) { return dot(v, vec3{.3f, .55f, .15f}); };
  for (int q = 0; q < 3; q++) {
    Mesh M;
    MB out(&M);
    const ZTailor tailor(c,q);
    const Bust &sculpt=bust[q==0];
    const size_t scalp=tailor.base(out,sculpt);
    ZHide &H = c.lod[q];
    const size_t n = M.v.size();
    H.w.resize(n);
    const ZFrame &hf = c.at[ZB_HEAD];
    std::vector<uint8_t> cloth(n);
    const float flesh = std::max(.02f, lum(bust[0].f.skin));
    for (size_t i = 0; i < n; i++) {
      Vtx &x = M.v[i];
      const vec3 p = x.p;
      const int mat = x.m[0];
      const vec3 h = zin(hf, p) / hs;
      ZBind &w = H.w[i];
      // ---- which bones carry it
      const int s = p.z > 0;
      const float az = fabsf(p.z);
      const vec3 sh = j[s ? J_SHR : J_SHL], el = j[s ? J_ELR : J_ELL], ha = j[s ? J_HAR : J_HAL];
      const vec3 ua = norm(el - sh), fa = norm(ha - el);
      const float au = dot(p - sh, ua), af = dot(p - el, fa);
      const vec3 near_ = au < UARM ? sh + ua * clampf(au, 0, UARM) : el + fa * std::max(0.f, af);
      const float na = len(p - near_) / (.062f * bk), nt = sqrtf(sq(p.x / (.115f * bk + L.belly * .05f)) + sq(p.z / (.158f * bk)));
      float arm = smooth(-.35f, .45f, nt - na * .8f) * smooth(-.045f, .075f, au);
      if (az > .30f * bk && p.y < 1.45f) arm = 1;
      const bool isHead = mat == M_FACE || mat == M_EYE || mat == M_HAIR || mat == M_LOCK || (p.y > j[J_NECK].y + .01f && az < .17f && len(p - j[J_HEAD]) < .27f);
      float share[ZB_N] = {};
      if (isHead) {
        const float k = smooth(j[J_CHEST].y + .10f, j[J_NECK].y + .02f, p.y), up = smooth(j[J_NECK].y - .01f, j[J_NECK].y + .085f, p.y);
        float lw = lerpM(.0009f, .016f, smooth(.020f, .036f, fabsf(h.z))), jw = smooth(my + lw, my - lw, h.y) * smooth(-.020f, .030f, h.x) * smooth(-.150f, -.128f, h.y) * up * (mat == M_HAIR || mat == M_LOCK ? .9f : 1);
        // Opposing lip loops overlap in the neutral head. A height test
        // assigned their weights in reverse and sealed the mouth over the teeth.
        // Follow the same indexed hinge that the living sculpt uses.
        if(i>=scalp && i-scalp<sculpt.at.size()){
          const int id=sculpt.at[i-scalp],row=id/HW,col=abs(id%HW-C_BACK);
          if(row>=R_JAW && row<=R_TIP)jw=faces().jaw[row][col]*up;
        }
        share[ZB_CHEST] = 1 - k, share[ZB_NECK] = k * (1 - up), share[ZB_HEAD] = k * up * (1 - jw), share[ZB_JAW] = k * up * jw;
      } else {
        const int A = s ? ZB_UAR : ZB_UAL, G = s ? ZB_THR : ZB_THL;
        const float e = smooth(-.055f, .055f, au < UARM - .1f ? -1.f : af), wr = smooth(FARM - .035f, FARM + .012f, af);
        share[A] = arm * (1 - e), share[A + 1] = arm * e * (1 - wr), share[A + 2] = arm * e * wr;
        const float rest = 1 - arm, hipY = j[J_HIPL].y, th = smooth(hipY + .075f, hipY - .11f, p.y), kn = smooth(j[J_KNL].y + .06f, j[J_KNL].y - .06f, p.y), an = smooth(.135f, .075f, p.y);
        if (th > 0) {
          // The split coat panels only bridge both thighs down to their
          // hem. Trouser legs below the knee must follow the shin all the
          // way or they will stretch clear of their separate boot on a lunge.
          const float span=skirt?lerpM(.012f,.106f,smooth(.625f,.775f,p.y)):.012f;
          const float mid=smooth(-span,span,p.z), mine=s?mid:1-mid;
          share[ZB_PELVIS] += rest * (1 - th);
          const float nk=kn;
          share[G] += rest * th * mine * (1 - nk), share[G + 1] += rest * th * mine * nk * (1 - an), share[G + 2] += rest * th * mine * nk * an;
          share[G == ZB_THR ? ZB_THL : ZB_THR] += rest * th * (1 - mine);
        } else {
          const float t = (p.y - j[J_PELVIS].y) / .36f;  // pelvis, waist, chest
          const float a = smooth(.05f, .45f, t), b = smooth(.50f, .92f, t);
          share[ZB_PELVIS] += rest * (1 - a), share[ZB_WAIST] += rest * a * (1 - b), share[ZB_CHEST] += rest * b;
        }
      }
      int o[3] = {0, 0, 0};
      float ow[3] = {0, 0, 0};
      for (int b = 0; b < ZB_N; b++)
        if (share[b] > ow[0]) ow[2] = ow[1], o[2] = o[1], ow[1] = ow[0], o[1] = o[0], ow[0] = share[b], o[0] = b;
        else if (share[b] > ow[1]) ow[2] = ow[1], o[2] = o[1], ow[1] = share[b], o[1] = b;
        else if (share[b] > ow[2]) ow[2] = share[b], o[2] = b;
      const float sum = std::max(1e-4f, ow[0] + ow[1] + ow[2]);
      w = {(uint8_t)o[0], (uint8_t)o[1], (uint8_t)(ow[2] > 0 ? o[2] : o[1]), (uint8_t)(255 * ow[0] / sum + .5f), 0, 0, {0, 0}};
      w.wb = ow[2] > .004f ? (uint8_t)std::min(255.f - w.wa, 255 * ow[1] / sum) : (uint8_t)(255 - w.wa);
      // the part it goes with when that comes off: cut a little way out from the joint, along a ragged line
      const float rag_ = (znoise(p * 38.f + off) - .5f) * .045f;
      const int bone = o[0];
      w.part = ZB_PART[bone];
      if (bone >= ZB_UAL && bone <= ZB_HAR) w.part = au + rag_ < .075f ? ZP_CHEST : w.part;
      if (bone >= ZB_THL) w.part = p.y + rag_ > j[J_HIPL].y - .11f ? ZP_BELLY : w.part;
      if (w.part == ZP_HEAD && p.y + rag_ * .6f < j[J_NECK].y + .012f) w.part = ZP_CHEST;
      if (w.part <= ZP_BELLY && w.part >= ZP_CHEST) w.part = p.y + rag_ > 1.13f ? ZP_CHEST : ZP_BELLY;
      // ---- dead
      vec3 col{x.c[0] / 255.f, x.c[1] / 255.f, x.c[2] / 255.f};
      const float n1 = zfbm(p * 9.f + off), n2 = zfbm(p * 21.f - off), bl = wet(p);
      if (mat == M_SKIN || (mat == M_FACE)) {
        const float k = powf(clampf(lum(col) / flesh, .15f, 1.5f), 1.25f);
        vec3 t = c.tone * (k * lerpM(.62f, 1.18f, n1));
        t = lerpM(t, vec3{.27f, .15f, .22f} * k, .75f * smooth(.52f, .70f, n2));       // livid patches
        t = lerpM(t, vec3{.16f, .20f, .13f} * k, .55f * smooth(.55f, .40f, n1));       // and rotten ones
        float open = .12f + .32f * smooth(.60f, .74f, n2);
        if (isHead) {
          for (int e = 0; e < 2; e++) t = lerpM(t, vec3{.085f, .040f, .050f}, .85f * smooth(.030f, .013f, len(h - c.eye[e] - vec3{.010f, 0, 0})));  // sunken eyes
          const float mouth = len(vec3{(h.x - .085f) * .7f, h.y - my, h.z * .75f});
          const float m = smooth(.052f, .014f, mouth + (n2 - .5f) * .05f) * smooth(-.14f, -.09f, h.y + (h.x > .05f ? .06f : 0));
          float torn=clampf(.36f+(n2-.36f)*1.75f,.15f,1.f);
          float trail=smooth(.008f,.001f,fabsf(h.z-(c.seed&1?-.016f:.018f)+.005f*(n1-.5f)))*
                      smooth(my+.006f,my-.004f,h.y)*smooth(-.125f,-.078f,h.y)*smooth(.035f,.071f,h.x);
          // Broken capillaries run from one socket. Keep the affected
          // side and the wound pattern consistent across all three hides.
          const float capillary=znoise(h*137.f+off), fleck=znoise(h*251.f-off);
          float angle=(c.seed%2?1.f:-1.f)*h.z, underEye=smooth(.010f,.002f,h.y)*smooth(-.052f,-.020f,h.y);
          float path=angle-.034f-.004f*sinf(h.y*134.f+c.seed%30);
          float leak=underEye*smooth(.008f,.0009f,fabsf(path))*smooth(.031f,.056f,h.x);
          t*=lerpM(.86f,1.10f,capillary);
          float abrasion=smooth(.52f,.73f,capillary+.15f*fleck)*smooth(.6f,.81f,n2);
          float splash=smooth(.59f,.88f,fleck)*smooth(.11f,.058f,mouth);
          t=lerpM(t,BLOOD*lerpM(.52f,1.18f,fleck),sat(.77f*m*torn+.93f*trail+leak*.91f+.91f*abrasion+.91f*splash));
          open=std::max(open,trail*.41f);
          const float cheek = expf(-(sq(h.x - .052f) + sq(h.y + .035f) + sq(fabsf(h.z) - .052f)) / sq(.021f)), socket = expf(-(sq(h.y - .006f) / sq(.013f) + sq(fabsf(h.z) - .036f) / sq(.017f))) * (h.x > .055f);
          t = t * (1 - .45f * cheek);
          if (mat == M_FACE) x.p -= qrot(hf.q, vec3{.0045f * socket, 0, sgn(h.z) * .010f * cheek * (c.kind != Z_BRUTE && c.kind != Z_BOSS)}) * hs;
        }
        t = lerpM(t, BLOOD * lerpM(1.2f, 2.2f, n2), .85f * bl);
        open = std::max(open, bl * .48f);
        x.c[0] = MB::b8(t.x), x.c[1] = MB::b8(t.y), x.c[2] = MB::b8(t.z);
        if (!isHead) x.uv = {p.z + p.x * .7f, p.y};
        // Keep the facial pore map continuous. Switching the material at a
        // stubble threshold produced a jagged line around the scalp and jaw.
        if(mat==M_FACE) x.m[1]=MB::b8(.59f-.14f*bl-.15f*open);
        else x.m[0]=M_FLESH,x.m[1]=MB::b8(.59f-.20f*bl),x.m[2]=0,x.m[3]=MB::b8(open),x.c[3]=255;
      } else if (mat == M_EYE) {
        x.c[0] = 235, x.c[1] = 190, x.c[2] = 90, x.m[3] = 255;
      } else if (mat == M_HAIR || mat == M_LOCK) {
        col = lerpM(col * .6f, vec3{.10f, .09f, .07f}, .3f);
        x.c[0] = MB::b8(col.x), x.c[1] = MB::b8(col.y), x.c[2] = MB::b8(col.z);
      } else {
        const float g = lerpM(.42f, .92f, smooth(.25f, .7f, n1));
        col = lerpM(col * g, vec3{.11f, .095f, .070f}, .40f * smooth(.5f, .75f, n2) + .35f * smooth(.35f, .05f, p.y));
        col = lerpM(col, BLOOD * lerpM(.55f, 1.2f, n2), .92f * bl);
        x.c[0] = MB::b8(col.x), x.c[1] = MB::b8(col.y), x.c[2] = MB::b8(col.z);
        if (mat == M_CLOTH || mat == M_GARB) cloth[i] = 1;
        if (cloth[i]) {  // the sleeve or trouser leg ends in rags
          const int A = s;
          const float t = arm > .5f ? (au < UARM ? au / UARM : 1 + af / FARM) : -1, tl = arm < .5f && p.y < j[J_HIPL].y ? (j[J_HIPL].y - p.y) / THIGH : -1;
          const float jag = (znoise(vec3{p.x * 45, p.y * 9, p.z * 45} + off) - .5f) * .30f;
          if (t > 0 && t + jag > slv[A]) cloth[i] = 2;
          if (tl > 0 && tl + jag > leg[A] && p.y > .12f) cloth[i] = 2;
          for (auto &a : hole)
            if (len(p - a.p) + (zfbm(p * 26.f + off) - .5f) * a.r * 1.3f < a.r) cloth[i] = 2;
        }
        if (cloth[i] == 1 && bl < .3f) x.p += x.n * ((n2 - .5f) * .006f);
      }
      if (!cloth[i] && (x.m[0] == M_FLESH) && !isHead)
        for (auto &a : hole)
          if (a.what && len(p - a.p) + (zfbm(p * 26.f + off) - .5f) * a.r * 1.2f < a.r) cloth[i] = 2;
      if (c.kind == Z_BRUTE && !isHead) {  // swollen, lopsided
        const float b = zfbm(p * 5.f + off);
        x.p += x.n * (.055f * smooth(.45f, .75f, b) * (arm > .5f ? 1.f : .6f));
      }
    }
    // ---- triangles, with the group each belongs to
    std::vector<std::pair<uint8_t, uint32_t>> T;
    std::vector<uint32_t> I;
    T.reserve(M.i.size() / 3 + 3000);
    auto tri = [&](int g, uint32_t a, uint32_t b, uint32_t e) { T.push_back({(uint8_t)g, (uint32_t)I.size()}), I.push_back(a), I.push_back(b), I.push_back(e); };
    for (size_t t = 0; t + 2 < M.i.size(); t += 3) {
      const uint32_t a = M.i[t], b = M.i[t + 1], e = M.i[t + 2];
      if ((cloth[a] == 2) + (cloth[b] == 2) + (cloth[e] == 2) >= 2) continue;
      const int p0 = H.w[a].part, p1 = H.w[b].part, p2 = H.w[e].part, g = p1 == p2 ? p1 : p0;
      const bool jaw = g == ZP_HEAD && (H.w[a].a == ZB_JAW) + (H.w[b].a == ZB_JAW) + (H.w[e].a == ZB_JAW) >= 2;
      tri(jaw ? ZG_JAW : g, a, b, e);
    }
    H.v = std::move(M.v);
    // ---- things built onto a bone, in its own frame
    auto add = [&](int g, int bone, const std::function<void(MB &)> &fn) {
      Mesh e;
      MB m(&e);
      m.X = zmat(c.at[bone], bone == ZB_HEAD || bone == ZB_JAW ? hs : 1.f);
      fn(m);
      for (Vtx &x : e.v)
        if (x.m[0] == M_FLESH || x.m[0] == M_GORE) x.uv = {x.p.z + x.p.x * .7f, x.p.y};  // its grain is in metres
      const uint32_t b0 = (uint32_t)H.v.size();
      H.v.insert(H.v.end(), e.v.begin(), e.v.end());
      H.w.resize(H.v.size(), ZBind{(uint8_t)bone, (uint8_t)bone, (uint8_t)bone, 255, 0, (uint8_t)std::min(g, (int)ZP_N), {(uint8_t)(g == ZG_GLOW), 0}});
      for (size_t t = 0; t + 2 < e.i.size(); t += 3) tri(g, b0 + e.i[t], b0 + e.i[t + 1], b0 + e.i[t + 2]);
    };
    const int fine = q == 0 ? 2 : q == 1 ? 1 : 0, sg = fine == 2 ? 12 : fine ? 8 : 5;
    const Finish gore = S(GORE, M_FLESH, .25f, 0, 1), dark = S(BLOOD * .55f, M_GORE, .3f, 0, .6f), bone_ = S(BONE, M_PLAIN, .45f);
    auto tube = [&](MB &m, vec3 a, vec3 b, float r0, float r1, Finish f, int k, float bumps) {  // a limb without skin
      Ring g[7];
      const vec3 d = norm(b - a), u = norm(fabsf(d.y) < .8f ? cross(d, vec3{0, 1, 0}) : cross(d, vec3{1, 0, 0})), v = cross(u, d);
      for (int i = 0; i < 7; i++) {
        const float t = i / 6.f, e = lerpM(r0, r1, t) * (1 + bumps * (znoise(vec3{t * 7, r0 * 90, r1 * 90} + off) - .5f));
        g[i] = {lerpM(a, b, t), u * e, v * e, f.col * lerpM(.8f, 1.2f, znoise(vec3{t * 9, 3, r0 * 50} + off)), f.mat, f.rough};
      }
      m.st = f;
      m.loft(g, 7, k);
    };
    auto lump = [&](MB &m, vec3 p, vec3 r_, int a, int b, float rough_) {  // a ball gone wrong
      const size_t v0 = m.out->v.size();
      m.ball(p, r_, a, b);
      for (size_t i = v0; i < m.out->v.size(); i++) {
        Vtx &x = m.out->v[i];
        const float n = zfbm(x.p * 34.f + off), w = 1 - fabsf(2 * znoise(x.p * 26.f - off) - 1);
        x.p += x.n * ((n - .55f) * rough_ * (r_.x + r_.y));
        const float vein = smooth(.80f, .97f, w), k = lerpM(.65f, 1.15f, n);
        const vec3 col = lerpM(vec3{x.c[0] / 255.f, x.c[1] / 255.f, x.c[2] / 255.f} * k, vec3{.20f, .035f, .06f}, .75f * vein);
        x.c[0] = MB::b8(col.x), x.c[1] = MB::b8(col.y), x.c[2] = MB::b8(col.z);
        x.m[2] = (uint8_t)(x.m[2] * (1 - .9f * vein) * lerpM(.35f, 1.3f, smooth(.4f, .7f, n)));
      }
    };
    const Finish skin = S(c.tone * .85f, M_FLESH, .5f, 0, .30f);
    const size_t fittings=H.v.size();
    add(ZP_CHEST,ZB_CHEST,[&](MB &m){tailor.equipment(m);});
    if(L.hatT || tailor.boss) add(L.hatT?int(ZG_HELM):int(ZP_HEAD),ZB_HEAD,[&](MB &m){tailor.cap(m);});
    // Bare arms and legs under the torn outerwear. A mechanical forearm has
    // no second skin tube through its rods. The contact frames remain identical.
    for (int s = 0; s < 2; s++) {
      const int A = s ? ZB_UAR : ZB_UAL, S0 = s ? J_SHR : J_SHL, P = s ? ZP_ARMR : ZP_ARML;
      const float am = lerpM(1.f, bk, .7f);
      add(P, A, [&](MB &m) {
        vec3 a=zin(c.at[A],j[S0]), b=zin(c.at[A],j[S0+1]);
        tube(m,lerpM(a,b,.25f),b,.046f*am,.036f*am,skin,sg,.20f);
        m.st=skin;m.ball(lerpM(a,b,.56f),vec3{.049f,.077f,.050f}*am,sg,fine?7:4);
      });
      if(!s || tailor.a.mod!=ZM_RAM) add(P,A+1,[&](MB &m) {
        vec3 d=zin(c.at[A+1],j[S0+2]);
        m.st=skin;
        m.ball({},vec3{.037f,.037f,.037f}*am,sg,fine?6:4);
        tube(m,{},d*.33f,.036f*am,.042f*am,skin,sg,.15f);
        tube(m,d*.33f,d,.042f*am,.025f*am,skin,sg,.15f);
        if(fine==2)for(int k=-1;k<=1;k++){
          vec3 u=norm(projPlane({1,0,0},norm(d)))+cross(norm(d),{1,0,0})*(.21f*k);
          m.st=S(c.tone*.85f,M_FLESH,.45f,0,.43f);
          m.cyl(d*.46f+u*(.038f*am),d*.9f+u*(.027f*am),.0027f,.0014f,5,false);
        }
      });
      add(P,A+1,[&](MB &m){tailor.forearm(m,s);});
      add(P,A+2,[&](MB &m){tailor.hand(m,s);});
      const int G = s ? ZB_THR : ZB_THL, H0 = s ? J_HIPR : J_HIPL, Q = s ? ZP_LEGR : ZP_LEGL;
      add(Q,G+2,[&](MB &m){tailor.boot(m,s);});
      add(Q,G,[&](MB &m){
        tube(m,zin(c.at[G],lerpM(j[H0],j[H0+1],.27f)),zin(c.at[G],j[H0+1]),.072f*am,.050f*am,skin,sg,.2f);
      });
      add(Q,G+1,[&](MB &m){
        vec3 d=zin(c.at[G+1],j[H0+2]);
        m.st=skin;
        m.ball({},vec3{.055f,.059f,.053f}*am,sg,fine?7:4);
        tube(m,{},d*.31f,.050f*am,.058f*am,skin,sg,.13f);
        tube(m,d*.31f,d,.058f*am,.034f*am,skin,sg,.12f);
      });
    }
    for(size_t k=fittings;k<H.v.size();k++) tailor.abrasion(H.v[k],off);
    {
      const int nu = fine == 2 ? 28 : fine ? 16 : 8, nv = fine == 2 ? 22 : fine ? 12 : 5;
      const uint32_t b0 = (uint32_t)H.v.size();
      std::vector<uint8_t> out_((nu + 1) * (nv + 1));
      for (int y = 0; y <= nv; y++)
        for (int x = 0; x <= nu; x++) {
          const float a = TAU * x / nu, v = (float)y / nv, py = lerpM(.93f, 1.42f, v), k = .90f * (1 - .30f * smooth(.72f, 1, v));
          Vtx e{};
          e.p = trunk(a, py, k);
          e.n = norm(vec3{cosf(a), 0, sinf(a) * .75f});
          e.uv = {a * .14f, py};
          const float n = zfbm(e.p * 13.f + off), bl = std::max(wet(e.p), smooth(.60f, .68f, zfbm(e.p * 11.f - off)));
          const vec3 col = lerpM(c.tone * lerpM(.45f, .9f, n), lerpM(BLOOD, GORE, n), bl);
          e.c[0] = MB::b8(col.x), e.c[1] = MB::b8(col.y), e.c[2] = MB::b8(col.z), e.c[3] = 255;
          e.m[0] = M_FLESH, e.m[1] = 120, e.m[3] = MB::b8(.25f + .7f * bl);
          for (auto &h : hole) if (h.what >= 2 && len(h.p - e.p) < h.r * 1.25f) out_[y * (nu + 1) + x] = 1;
          H.v.push_back(e);
          const float t = (py - j[J_PELVIS].y) / .36f, wc = smooth(.50f, .92f, t);
          H.w.push_back({(uint8_t)(t > .5f ? ZB_CHEST : ZB_PELVIS), ZB_WAIST, ZB_WAIST, (uint8_t)(255 * (t > .5f ? wc : 1 - smooth(.05f, .45f, t))), 0, (uint8_t)(py > 1.13f ? ZP_CHEST : ZP_BELLY), {0, 0}});
          H.w.back().wb = (uint8_t)(255 - H.w.back().wa);
        }
      for (int y = 0; y < nv; y++)
        for (int x = 0; x < nu; x++) {
          const int k = y * (nu + 1) + x;
          if (out_[k] + out_[k + 1] + out_[k + nu + 1] + out_[k + nu + 2] > 1) continue;
          const int g = H.w[b0 + k].part;
          tri(g, b0 + k, b0 + k + nu + 2, b0 + k + 1), tri(g, b0 + k, b0 + k + nu + 1, b0 + k + nu + 2);
        }
    }
    // cavities behind the holes in the trunk
    for (auto &h : hole)
      if (h.what >= 2) {
        const float a0 = atan2f(h.p.z / (.155f * bk), h.p.x / (.112f * bk)), R = h.r * 1.45f;
        const int B = h.what == 2 ? ZB_CHEST : ZB_WAIST, P = h.p.y > 1.13f ? ZP_CHEST : ZP_BELLY, nn = fine ? 12 : 6;
                add(P, B, [&](MB &m) {
          m.X = mat4();  // the trunk is worked in the stance itself
          auto at = [&](float u, float v) {
            const float d = std::min(1.f, u * u + v * v), k = .90f - .34f * (1 - d) + .05f * (zfbm(vec3{u * 3, v * 3, 5} + off) - .5f);
            return trunk(a0 + u * R / (.135f * bk), h.p.y + v * R, k);
          };
          const uint32_t b0 = (uint32_t)m.out->v.size();
          for (int y = 0; y <= nn; y++)
            for (int x = 0; x <= nn; x++) {
              const float u = 2.f * x / nn - 1, v = 2.f * y / nn - 1, e = .04f;
              const vec3 n = norm(cross(at(u, v + e) - at(u, v - e), at(u + e, v) - at(u - e, v)));
              const float d = sat(1 - u * u - v * v);
              m.st = S(lerpM(GORE, BLOOD * .35f, d) * lerpM(.7f, 1.3f, znoise(vec3{u * 9, v * 9, 1} + off)), d > .75f ? M_GORE : M_FLESH, .22f, 0, 1);
              const vec3 p = at(u, v);
              m.vert(p, dot(n, p - vec3{0, p.y, 0}) < 0 ? -n : n, {u * R, v * R});
            }
          for (int y = 0; y < nn; y++)
            for (int x = 0; x < nn; x++) {
              const uint32_t k = b0 + y * (nn + 1) + x;
              m.tri(k, k + 1, k + nn + 2), m.tri(k, k + nn + 2, k + nn + 1);
            }
          if (h.what == 2)
            for (int i = -2; i <= 2; i++) {  // ribs
              const float y = h.p.y + i * .036f;
              Ring g[8];
              for (int k = 0; k < 8; k++) {
                const float u = lerpM(-1, 1, k / 7.f), t = a0 + u * R * .95f / (.135f * bk), yy = y - .025f * cosf(t) - .01f * u;
                const vec3 p = trunk(t, yy, .905f), o_ = norm(vec3{p.x, 0, p.z});
                const bool snap = i == 1 && k > 4;
                g[k] = {snap ? trunk(t, yy, .84f) : p, vec3{0, .0085f, 0}, o_ * .0055f, lerpM(BONE, BLOOD * 1.6f, .15f + .7f * smooth(.45f, .7f, znoise(p * 40.f + off))), M_PLAIN, .4f};
              }
              m.st = bone_;
              m.loft(g, 8, fine ? 6 : 4);
            }
          else  // guts that have come loose
            for (int i = 0; i < (fine ? 5 : 3); i++) {
              vec3 a = trunk(a0 + (i - 2) * .16f, h.p.y - .02f, .86f);
              const float w = i * 1.7f;
              m.st = S(vec3{.46f, .16f, .15f} * (.8f + .1f * i), M_FLESH, .2f, 0, .95f);
              for (int k = 0; k < (fine ? 6 : 3); k++) {
                const vec3 b = a + vec3{.016f + .010f * sinf(w + k * 1.3f), -.030f, .020f * sinf(w * 2 + k * 1.9f)};
                m.cyl(a, b, .013f, .013f, fine ? 7 : 4);
                a = b;
              }
            }
        });
      }
    // stumps: raw flesh, the bone in the middle, rags of skin round the edge
    auto stump = [&](int part, int bone, vec3 at, vec3 d, float R, float br) {
      add(ZG_STUMP + part, bone, [&](MB &m) {
        m.X = mat4();
        const vec3 u = norm(fabsf(d.y) < .8f ? cross(d, vec3{0, 1, 0}) : cross(d, vec3{1, 0, 0})), v = cross(u, d);
        const int k = fine ? 14 : 8;
        m.st = dark;
        const uint32_t mid = m.vert(at + d * .012f, d, {0, 0});
        for (int e = 0; e < 3; e++)
          for (int i = 0; i < k; i++) {
            const float t = TAU * i / k, n = znoise(vec3{(float)i, e * 3.f, part * 7.f} + off), rr = R * (e == 0 ? .55f : e == 1 ? .98f : 1.03f), y = e == 0 ? .020f * n : e == 1 ? .030f * n : -.045f - .03f * n;
            const vec3 o = u * cosf(t) + v * sinf(t);
            m.st = S(e == 2 ? BLOOD : GORE * lerpM(.6f, 1.4f, n), e == 2 ? M_GORE : M_FLESH, .25f, 0, 1);
            m.vert(at + o * rr + d * y, norm(o * (e == 2 ? 1.f : .3f) + d * (e == 2 ? .1f : 1.f)), {t * R, y});
          }
        for (int i = 0; i < k; i++) {
          const uint32_t a = mid + 1 + i, b = mid + 1 + (i + 1) % k;
          m.tri(mid, a, b), m.tri(mid, b, a);
          for (int e = 0; e < 2; e++) m.tri(a + e * k, a + (e + 1) * k, b + e * k), m.tri(b + e * k, a + (e + 1) * k, b + (e + 1) * k), m.tri(a + e * k, b + e * k, a + (e + 1) * k), m.tri(b + e * k, b + (e + 1) * k, a + (e + 1) * k);
        }
        m.st = bone_;
        m.cyl(at - d * .03f, at + d * .045f, br, br * .85f, fine ? 9 : 5);
        m.st = S(BLOOD, M_GORE, .3f, 0, 1);
        m.cyl(at + d * .044f, at + d * .0465f, br * .6f, br * .5f, fine ? 8 : 5);
        if (fine)
          for (int i = 0; i < 5; i++) {  // rags of skin
            const float t = TAU * (i + .4f * znoise(vec3{i * 3.f, 1, part * 2.f} + off)) / 5;
            const vec3 o = u * cosf(t) + v * sinf(t), w = cross(d, o) * (R * .28f), a = at + o * R, b = a + d * .05f + vec3{0, -.03f, 0} + o * .012f;
            m.st = S(c.tone * .55f, M_FLESH, .5f, 0, .6f);
            m.quad(a - w, a + w, b + w * .3f, b - w * .4f), m.quad(b - w * .4f, b + w * .3f, a + w, a - w);
          }
      });
    };
    const float am = lerpM(1.f, bk, .7f);
    stump(ZP_HEAD, ZB_NECK, j[J_NECK] + vec3{-.004f, .012f, 0}, {0, 1, 0}, .060f * am, .017f);
    for (int s = 0; s < 2; s++) {
      const int S0 = s ? J_SHR : J_SHL, H0 = s ? J_HIPR : J_HIPL;
      const vec3 d = norm(j[S0 + 1] - j[S0]);
      stump(s ? ZP_ARMR : ZP_ARML, s ? ZB_UAR : ZB_UAL, j[S0] + d * .075f, d, .058f * am, .013f);
      stump(s ? ZP_LEGR : ZP_LEGL, s ? ZB_THR : ZB_THL, j[H0] + vec3{0, -.11f, 0}, norm(j[H0 + 1] - j[H0]), .088f * am, .019f);
    }
    // teeth, and what is left when the jaw is gone
    const Bust &fb = bust[1];
    const Finish tooth = S(0xb3a38c, M_PLAIN, .49f);
    // Recessed oral lining. Top and lower edge track their own lip loops,
    // with an intermediate fold pulled back behind the teeth during a bite.
    if(fine){
      for(int r0=0;r0<=4;r0++)for(int col=-C_PUP;col<=C_PUP;col++){
        float f=.25f*r0, w=faces().jaw[R_MLI][abs(col)], upper=faces().jaw[R_MUI][abs(col)];
        vec3 p=lerpM(fb.grid[gid(R_MLI,col)],fb.grid[gid(R_MUI,col)],f);
        float recess=1-sq(float(col)/C_PUP);
        p.x-=.0010f+recess*.025f*sinf(f*PI);
        p.y+=(f-.5f)*.003f;
        Vtx v0{};v0.p=xform(zmat(hf,hs),p);v0.n=qrot(hf.q,{1,0,0});
        v0.c[0]=uint8_t(r0==2?4:12);v0.c[1]=1;v0.c[2]=2;v0.c[3]=255;
        v0.m[0]=M_PLAIN;v0.m[1]=136;H.v.push_back(v0);
        uint8_t amount=MB::b8(lerpM(w,upper,f));
        H.w.push_back({ZB_JAW,ZB_HEAD,ZB_HEAD,amount,uint8_t(255-amount),ZP_HEAD,{0,0}});
        if(r0&&col>-C_PUP){
          uint32_t d=uint32_t(H.v.size())-1,p0=d-2*C_PUP-1;
          tri(ZG_JAW,p0-1,d-1,d);tri(ZG_JAW,p0-1,d,p0);
        }
      }
    }
    if (fine)
      for (int up = 0; up < 2; up++)
        add(up ? (int)ZP_HEAD : (int)ZG_JAW, up ? ZB_HEAD : ZB_JAW, [&](MB &m) {
          m.X = zmat(hf, hs);
          for (int k = -12; k <= 12; k += 3) {
            const vec3 g = fb.grid[gid(up ? R_MUI : R_MLI, k)] + vec3{-.0048f - .00033f * fabsf((float)k), up ? .0005f : -.0010f, 0};
            const float h = (up ? .0062f : .0056f) * r.r(.7f, 1.25f);
            m.st = tooth;
            m.st.col = lerpM(tooth.col, BLOOD, r.r(.09f, .57f));
            if((c.seed+unsigned(k+12)*7+19*up)%8==0)continue;
            const float taper=up?-h:h;
            m.cyl(g-vec3{0,.40f*taper,0},g+vec3{0,1.16f*taper,0},.0031f,.0027f,fine==2?8:5);
          }
        });
    add(ZG_NOJAW, ZB_HEAD, [&](MB &m) {
      m.st = dark;
      m.ball({.030f, -.070f, 0}, {.042f, .026f, .044f}, sg, fine ? 8 : 4);
      m.st = gore;
      m.ball({.012f, -.092f, 0}, {.036f, .026f, .036f}, sg, fine ? 8 : 4);
      m.st = S(vec3{.36f, .11f, .12f}, M_PLAIN, .2f);  // the tongue hangs out
      vec3 a{.050f, -.082f, .004f};
      for (int k = 0; k < 5; k++) {
        const vec3 b = a + vec3{.014f - .006f * k, -.016f - .003f * k, .002f * k};
        m.cyl(a, b, .013f - .0012f * k, .0125f - .0012f * k, fine ? 8 : 4);
        a = b;
      }
    });
    const size_t faceGear=H.v.size();
    add(ZP_HEAD,ZB_HEAD,[&](MB &m){tailor.chassis(m,fb,false);});
    add(ZG_JAW,ZB_JAW,[&](MB &m){
      m.X=zmat(hf,hs);
      tailor.chassis(m,fb,true);
    });
    for(size_t k=faceGear;k<H.v.size();k++) tailor.abrasion(H.v[k],off);
    // Keep the eye gain on its own binding so dead eyes still go dark.
    const size_t ey=H.w.size();
    add(ZP_HEAD,ZB_HEAD,[&](MB &m){tailor.eyes(m);});
    for(size_t i=ey;i<H.w.size();i++) H.w[i].pad[0]=2;
    // what makes each kind
    if (c.kind == Z_SPITTER)
      add(ZG_GLOW, ZB_NECK, [&](MB &m) {
        // the crop: skin stretched thin over what he brings up, veins across it
        m.st = S(vec3{.47f, .45f, .24f}, M_PLAIN, .30f, .07f);
        lump(m, {.050f, .000f, 0}, {.066f, .078f, .080f}, fine ? 44 : 16, fine ? 30 : 11, .14f);
        lump(m, {.040f, -.018f, .062f}, {.036f, .044f, .036f}, fine ? 24 : 9, fine ? 16 : 6, .14f);
        lump(m, {.036f, .006f, -.066f}, {.033f, .040f, .032f}, fine ? 24 : 9, fine ? 16 : 6, .14f);
        if (fine)
          for (int k = 0; k < 9; k++) {
            const float a0 = -1.15f + k * .29f;
            m.st = S(k % 3 ? vec3{.24f, .13f, .16f} : vec3{.20f, .24f, .10f}, M_PLAIN, .35f);
            vec3 was;
            for (int n = 0; n < 7; n++) {
              const float b = 1.15f - n * .36f, a = a0 + .16f * sinf(n * 1.7f + k * 2.3f);
              const vec3 p = vec3{.050f, 0, 0} + vec3{.0665f * cosf(b) * cosf(a), .0785f * sinf(b), .0805f * cosf(b) * sinf(a)};
              if (n) m.cyl(was, p, .0021f - .0002f * n, .0019f - .0002f * n, 5);
              was = p;
            }
          }
      });
    if (c.kind == Z_BURSTER)
      add(ZG_GLOW, ZB_WAIST, [&](MB &m) {
        m.st = S(vec3{.62f, .32f, .15f}, M_PLAIN, .22f, .13f);
        lump(m, {.095f, -.045f, 0}, {.165f, .185f, .185f}, fine ? 40 : 16, fine ? 28 : 11, .22f);
        for (int k = 0; k < 9; k++) {
          const float a = r.r(-1.1f, 1.1f), b = r.r(-.9f, .9f), s = r.r(.022f, .048f);
          lump(m, vec3{.095f, -.045f, 0} + vec3{cosf(a) * cosf(b) * .160f, sinf(b) * .18f, sinf(a) * cosf(b) * .18f}, {s, s, s}, fine ? 12 : 6, fine ? 8 : 4, .4f);
        }
      });
    if (c.kind == Z_BRUTE || c.kind == Z_BOSS)
      for (int k = 0; k < 8; k++) {
        const int B = k < 3 ? ZB_CHEST : k < 6 ? ZB_UAR : ZB_FAR;
        add(B == ZB_CHEST ? ZP_CHEST : ZP_ARMR, B, [&](MB &m) {
          m.st = S(c.tone * r.r(.7f, 1.1f), M_FLESH, .35f, 0, r.r(.2f, .7f));
          const float s = r.r(.03f, .062f);
          if (B == ZB_CHEST) lump(m, {r.r(-.15f, -.08f), r.r(.02f, .13f), r.r(-.16f, .16f)}, {s * 1.5f, s, s * 1.5f}, fine ? 16 : 7, fine ? 11 : 5, .45f);
          else {
            const int J = B == ZB_UAR ? J_SHR : J_ELR;
            const vec3 a = zin(c.at[B], lerpM(j[J], j[J + 1], r.r(.3f, .9f)));
            lump(m, a + vec3{r.r(-.04f, .04f), r.r(-.02f, .04f), r.r(.0f, .05f)}, {s, s * 1.4f, s}, fine ? 16 : 7, fine ? 11 : 5, .45f);
          }
        });
      }
    if (c.kind == Z_ARMOR) {
      const size_t riotGear=H.v.size();
      const Finish shell = S(0x29354a,M_STEEL,.39f,0,.49f), pad = S(0x212531,M_RUBBER,.64f);
      add(ZG_PLATE,ZB_CHEST,[&](MB &m){tailor.armour(m);});
      add(ZG_HELM, ZB_HEAD, [&](MB &m) {
        const int nu = fine ? 26 : 12, nv = fine ? 12 : 6;
        for (int in = 0; in < 2; in++) {
          m.st = in ? S(0x0a0a0c, M_PLAIN, .8f) : shell;
          const uint32_t b0 = (uint32_t)m.out->v.size();
          for (int y = 0; y <= nv; y++)
            for (int x = 0; x <= nu; x++) {
              const float a = TAU * x / nu, back = smooth(.4f, -.6f, cosf(a)), e = lerpM(-.12f - .62f * back, PI / 2, (float)y / nv);
              const vec3 d{cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)};
              m.vert(vec3{-.012f, .034f, 0} + d * vec3{.132f, .128f, .112f} * (in ? .96f : 1.f), in ? -d : d, {a, e});
            }
          for (int y = 0; y < nv; y++)
            for (int x = 0; x < nu; x++) {
              const uint32_t k = b0 + y * (nu + 1) + x;
              if (in) m.tri(k, k + 1, k + nu + 2), m.tri(k, k + nu + 2, k + nu + 1);
              else m.tri(k, k + nu + 2, k + 1), m.tri(k, k + nu + 1, k + nu + 2);
            }
        }
        // A shear fracture took out the centre of the visor. The remaining
        // pieces are retained by a bent double lip, clear of the sight line.
        auto visor=[](float t,float y,float off=0.f) {
          return vec3{cosf(t)*(.143f+off)-.010f,y,sinf(t)*(.120f+off)};
        };
        int n=fine?24:12;
        auto arc=[&](Finish f,float lo,float hi,float d,float start,float end) {
          ZTailor::panel(m,f,n,2,{.35f,hi-lo},[&](float u,float v){
            float t=lerpM(start,end,u);
            return visor(t,lerpM(lo,hi,v)+.009f*cosf(t*1.7f),d);
          });
        };
        arc(shell,.032f,.053f,0,-1.69f,1.69f);
        arc(tailor.alloy,.046f,.054f,.002f,-1.63f,1.63f);
        arc(tailor.enamel,.035f,.040f,.002f,-1.49f,1.49f);
        for(float s:{-1.f,1.f}){
          int count=fine?8:4;
          auto cut=[&](float u,float v){
            float t=s*(.88f+.64f*u+.04f*sinf(v*9.f+3*u));
            float chip=.013f*znoise(vec3{7*u,20*s,6}+off);
            float y=lerpM(-.012f-.080f*smooth(0.f,.85f,u)+chip,.041f,v);
            return visor(t,y);
          };
          ZTailor::panel(m,S(0x293443,M_METAL,.16f,0,.54f),count,4,{.095f,.124f},cut,false,s<0);
          vec3 a=cut(0,0);
          for(int k=1;k<=count;k++){
            vec3 b=cut(float(k)/count,0);
            m.st=tailor.rim;m.cyl(a,b,.0016f,.0015f,5,false);a=b;
          }
          m.st=pad;m.cyl({0,.028f,s*.103f},{0,.028f,s*.128f},.036f,.033f,fine?14:7);
          m.st=tailor.alloy;m.cyl({0,.028f,s*.128f},{0,.028f,s*.133f},.024f,.024f,fine?13:7);
          m.st=tailor.lens;m.cyl({0,.028f,s*.132f},{0,.028f,s*.135f},.017f,.017f,fine?12:6);
          if(fine){
            tailor.wire(m,tailor.alloy,{.090f,.093f,s*.052f},{.0f,.197f,s*.053f},{-.116f,.098f,s*.056f},.006f,.006f);
            for(int k=0;k<3;k++){
              float t=s*(.47f+k*.14f);
              m.st=k==0?tailor.filament:tailor.tread;
              m.cyl(visor(t,.038f,.004f),visor(t+s*.086f,.038f,.004f),.0025f,.002f,5,false);
            }
          }
        }
      });
      add(ZG_PLATE, ZB_CHEST, [&](MB &m) {
        m.st = pad;
        m.roundBox({.118f, -.045f, 0}, {.030f, .150f, .145f}, .022f);
        m.roundBox({-.128f, -.045f, 0}, {.026f, .150f, .140f}, .022f);
        for (float z : {-1.f, 1.f}) m.roundBox({0, .085f, z * .125f}, {.10f, .022f, .035f}, .014f), m.roundBox({0, -.10f, z * .165f}, {.09f, .07f, .014f}, .012f);
        m.st = S(0x0f1114, M_PLAIN, .7f);
        for (int k = 0; k < 3; k++) m.roundBox({.158f, -.135f, -.085f + k * .085f}, {.018f, .045f, .034f}, .010f);
        m.st = S(0xc8c8c0, M_PLAIN, .6f);
        m.cyl({.15f,.068f,-.062f},{.15f,.068f,.062f},.004f,.004f,fine?8:4);
      });
      for (int s = 0; s < 2; s++) {
        add(ZG_PLATE, s ? ZB_UAR : ZB_UAL, [&](MB &m) {
          const vec3 d = zin(c.at[s ? ZB_UAR : ZB_UAL], j[s ? J_ELR : J_ELL]);
          m.st = shell;
          for (int e = 0; e < 3; e++) m.roundBox(d * (.10f + .055f * e) + vec3{.0f, .030f - .012f * e, (s ? .030f : -.030f) * (1 - .2f * e)}, {.070f - .006f * e, .020f, .062f - .006f * e}, .014f);
        });
        add(s ? ZP_LEGR : ZP_LEGL, s ? ZB_SHR : ZB_SHL, [&](MB &m) {
          m.st = shell;
          m.ball({.048f, -.005f, 0}, {.038f, .058f, .055f}, fine ? 14 : 7, fine ? 10 : 5);
          m.roundBox({.052f, -.19f, 0}, {.020f, .13f, .048f}, .012f);
        });
      }
      add(ZG_SHIELD, ZB_FAL, [&](MB &m) {  // a riot shield strapped to the forearm, scratched and bloody
        const vec3 a = zin(c.at[ZB_FAL], lerpM(j[J_ELL], j[J_HAL], .55f)), o = norm(zin(c.at[ZB_FAL], j[J_ELL] + vec3{.75f, .15f, -.65f}));
        const quat t = qbasis(o, norm(projPlane(qrot(qconj(c.at[ZB_FAL].q), {0, 1, 0}), o)));
        m.X = zmat(c.at[ZB_FAL]) * mTrans(a + o * .175f) * mQuat(t);
        const int nu = fine ? 18 : 9, nv = fine ? 26 : 12;
        for (int sd = 0; sd < 2; sd++) {
          const uint32_t b0 = (uint32_t)m.out->v.size();
          for (int y = 0; y <= nv; y++)
            for (int x = 0; x <= nu; x++) {
              const float u = 2.f * x / nu - 1, w = lerpM(-.52f, .42f, (float)y / nv), n = zfbm(vec3{u * 3.2f, w * 9, 2} + off), sc = znoise(vec3{u * 40, w * 5, 6} + off);
              m.st = S(lerpM(vec3{.085f, .10f, .115f} * (sc > .74f ? 2.2f : 1.f), BLOOD, smooth(.56f, .60f, n)), M_PLAIN, .16f + .3f * n);
              m.vert({-.10f * u * u + (sd ? -.007f : 0), w, u * .27f}, norm(vec3{sd ? -1.f : 1.f, 0, u * (sd ? -.7f : .7f)}), {u, w});
            }
          for (int y = 0; y < nv; y++)
            for (int x = 0; x < nu; x++) {
              const uint32_t k = b0 + y * (nu + 1) + x;
              const float u = fabsf(2.f * (x + .5f) / nu - 1), w = fabsf(2.f * (y + .5f) / nv - 1), e = std::max(u, w), n = znoise(vec3{x * .55f, y * .45f, 3} + off);
              if (n + .75f * e > 1.28f) continue;  // bits have broken off along the rim
              const bool c1 = n + .75f * e > 1.20f;
              if (sd) {
                m.tri(k, k + nu + 2, k + 1);
                if (!c1) m.tri(k, k + nu + 1, k + nu + 2);
              } else {
                m.tri(k, k + 1, k + nu + 2);
                if (!c1) m.tri(k, k + nu + 2, k + nu + 1);
              }
            }
        }
        m.st = S(0xd8d4c8, M_PLAIN, .5f);
        for (int k_ = 0; k_ < 6; k_++) m.box({.003f, .16f, -.10f + k_ * .04f}, {.0015f, .026f, k_ == 2 ? .004f : .013f});  // what is left of the lettering
        m.st = S(0x2a2c30, M_PLAIN, .5f);
        m.roundBox({-.035f, 0, 0}, {.028f, .06f, .02f}, .008f);
      });
      for(size_t k=riotGear;k<H.v.size();k++) tailor.abrasion(H.v[k],off);
    }
    if (c.kind == Z_CRAWLER)
      add(ZP_BELLY, ZB_PELVIS, [&](MB &m) {  // he drags his guts behind him
        for (int k = 0; k < 4; k++) {
          vec3 a{-.02f, -.12f, (k - 1.5f) * .045f};
          m.st = S(vec3{.44f, .14f, .13f} * (.7f + .15f * k), M_FLESH, .2f, 0, .95f);
          for (int i = 0; i < (fine ? 14 : 6) - k; i++) {
            const float w = k * 2.1f + i * (fine ? .8f : 1.7f), s = fine ? 1.f : 2.1f;
            const vec3 b = a + vec3{.012f * sinf(w * 1.4f), -.034f, .026f * sinf(w)} * s;
            m.cyl(a, b, .015f - .0005f * i, .015f - .0005f * i, fine ? 7 : 4);
            a = b;
          }
        }
        m.st = bone_;
        for (int i = 0; i < 6; i++) m.roundBox({-.035f, -.08f - i * .030f, .004f * (i & 1)}, {.016f, .011f, .017f}, .004f);  // the end of his spine
      });
    if (c.role == ZR_BRIDE)
      add(ZP_HEAD, ZB_HEAD, [&](MB &m) {
        const int nu = fine ? 16 : 8, nv = fine ? 10 : 5;
        const uint32_t b0 = (uint32_t)m.out->v.size();
        for (int y = 0; y <= nv; y++)
          for (int x = 0; x <= nu; x++) {
            const float u = 2.f * x / nu - 1, v = (float)y / nv, a = PI + u * 1.35f;
            const vec3 p{cosf(a) * (.105f + .16f * v) - .01f, .125f - .10f * v * v - .62f * v + .02f * sinf(u * 9) * v, sinf(a) * (.088f + .16f * v)};
            m.st = S(vec3{.62f, .60f, .55f} * lerpM(1.f, .45f, zfbm(p * 8.f + off)), M_CLOTH, .9f);
            m.vert(p, norm(vec3{cosf(a), .2f, sinf(a) + .4f * cosf(u * 9)}), {u * .4f, v * .6f});
          }
        for (int y = 0; y < nv; y++)
          for (int x = 0; x < nu; x++) {
            const uint32_t k = b0 + y * (nu + 1) + x;
            if (znoise(vec3{x * .8f, y * .9f, 3} + off) > .72f || (y == nv - 1 && x % 3 == 0)) continue;
            m.tri(k, k + 1, k + nu + 2), m.tri(k, k + nu + 2, k + nu + 1), m.tri(k, k + nu + 2, k + 1), m.tri(k, k + nu + 1, k + nu + 2);
          }
        m.st = S(0xe8e2d6, M_PLAIN, .5f);
        for (int k = 0; k < 9; k++) {
          const float a = lerpM(-1.4f, 1.4f, k / 8.f);
          m.ball({cosf(a) * .090f, .100f, sinf(a) * .082f}, {.013f, .013f, .013f}, 7, 5);
        }
      });
    if (c.role == ZR_MASCOT)
      add(ZG_HELM, ZB_HEAD, [&](MB &m) {  // Ricky the subway rat; his own face shows where the front has been bitten off
        const vec3 fur = rgb(0x7a6650);
        // Frayed foam, stitched crown and a sheared-off second eye.
        auto skull=[&](float a,float e,float pad){
          float snout=.088f*expf(-(a*a*5+sq(e+.15f)*7));
          return vec3{-.02f,.045f,0}+vec3{cosf(a)*cosf(e),sinf(e),sinf(a)*cosf(e)}*
                 vec3{.21f+snout+pad,.225f+pad,.205f+pad};
        };
        const int nu = fine==2 ? 56 : fine?36:18, nv = fine==2 ? 36 : fine?22:12;
        const uint32_t b0 = (uint32_t)m.out->v.size();
        for (int y = 0; y <= nv; y++)
          for (int x = 0; x <= nu; x++) {
            const float a = TAU * x / nu - PI, e = lerpM(-1.25f, PI / 2, (float)y / nv);
            const vec3 d{cosf(a) * cosf(e), sinf(e), sinf(a) * cosf(e)}, p = skull(a,e,.004f*sinf(21*a+e)*cosf(e));
            m.st = S(lerpM(fur * lerpM(.6f, 1.1f, zfbm(p * 12.f + off)), BLOOD, wet(p * .5f + spot[0]) * .5f + .8f * smooth(.55f, .65f, zfbm(p * 7.f - off))), M_CLOTH, .95f);
            m.st.mat=M_GARB;m.st.param=.47f;
            m.vert(p,d,{a*.20f,e*.23f});
          }
        for (int y = 0; y < nv; y++)
          for (int x = 0; x < nu; x++) {
            const uint32_t k = b0 + y * (nu + 1) + x;
            const float a = TAU * (x + .5f) / nu - PI, e = lerpM(-1.25f, PI / 2, (y + .5f) / nv);
            if (sq((a + .22f) / .62f) + sq((e + .30f) / .62f) + (znoise(vec3{x * .7f, y * .7f, 9} + off) - .5f) * .8f < 1) continue;
            m.tri(k, k + nu + 2, k + 1), m.tri(k, k + nu + 1, k + nu + 2), m.tri(k, k + 1, k + nu + 2), m.tri(k, k + nu + 2, k + nu + 1);
          }
        for (float z : {-1.f, 1.f}) {
          if (z < 0 && c.seed % 2) continue;  // one ear is gone
          m.st = S(fur * .9f, M_CLOTH, .95f);
          m.ball({-.03f, .255f, z * .150f}, {.022f, .095f, .085f}, fine ? 16 : 8, fine ? 10 : 6);
          m.st = S(vec3{.62f, .36f, .36f}, M_CLOTH, .9f);
          m.ball({-.012f, .255f, z * .150f}, {.014f, .068f, .060f}, fine ? 14 : 8, fine ? 8 : 5);
        }
        m.st = S(0xe8e4d8, M_PLAIN, .3f);
        m.ball({.165f, .125f, .095f}, {.030f, .046f, .040f}, fine ? 14 : 8, fine ? 10 : 6);
        m.st = S(0x101010, M_PLAIN, .15f);
        m.ball({.190f, .125f, .098f}, {.012f, .020f, .018f}, fine ? 10 : 6, fine ? 8 : 4);

        if(fine){
          for(int k=0;k<32;k++){
            float a=TAU*k/32-PI;
            m.st=S(0x493b32,M_GARB,.74f);
            m.cyl(skull(a,.70f,.003f),skull(a+TAU/32,.70f,.003f),.005f,.005f,5,false);
            m.st=S(0xceb190,M_GARB,.74f);
            m.cyl(skull(a,.66f,.005f),skull(a+.021f,.74f,.005f),.0025f,.0024f,5,false);
          }
          vec3 anchor=skull(-.56f,.40f,.006f),axis=norm(anchor-vec3{-.02f,.045f,0});
          m.st=S(0x60493b,M_RUBBER,.75f);
          m.cyl(anchor-axis*.012f,anchor+axis*.01f,.044f,.04f,14);
          m.st=S(0x141820,M_METAL,.5f,0,.68f);
          m.cyl(anchor,anchor+axis*.012f,.032f,.029f,14);
          for(int k=0;k<3;k++){
            vec3 tip=anchor+vec3{.036f-k*.012f,-.066f-k*.012f,-.013f*k};
            tailor.wire(m,k?tailor.hide:tailor.rim,anchor+axis*.013f,anchor+axis*.065f,tip,.004f,.0025f,7);
          }
        }
      });
    // ---- sort by group
    H.v.shrink_to_fit(), H.w.shrink_to_fit();
    int cnt[ZG_N + 1] = {};
    for (auto &t : T) cnt[t.first + 1]++;
    for (int g = 0; g < ZG_N; g++) cnt[g + 1] += cnt[g];
    for (int g = 0; g <= ZG_N; g++) H.first[g] = cnt[g] * 3;
    H.i.resize(I.size());
    for (auto &t : T) {
      const int k = cnt[t.first]++ * 3;
      for (int e = 0; e < 3; e++) H.i[k + e] = (uint16_t)std::min<uint32_t>(I[t.second + e], 65535);
    }
  }
}

struct ZBakery {  // two helpers build the cast in the background, whoever is needed first
  std::vector<std::thread> crew;
  std::mutex guard;
  std::condition_variable news;
  std::deque<int> want;
  bool stop = false;
  void open() {
    if (!crew.empty() || stop) return;
    faces();
    for (ZCast &c : zcast) zdress(c);  // who they are is known at once and never changes; the helpers only make the bodies
    for (int k : {0, 14, 3, 1, 15, 27, 23, 20, 31, 35, 38, 2, 4, 5, 6, 7, 8, 9, 16, 17, 24, 28, 32, 36, 10, 11, 12, 13, 18, 19, 21, 22, 25, 26, 29, 30, 33, 34, 37, 39}) want.push_back(k);
    for (int i = 0; i < 2; i++)
      crew.emplace_back([this] {
        std::unique_lock<std::mutex> l(guard);
        for (;;) {
          news.wait(l, [&] { return stop || !want.empty(); });
          if (stop) return;
          ZCast &c = zcast[want.front()];
          want.pop_front();
          if (c.state) continue;
          c.state = 1;
          l.unlock();
          const auto t0 = std::chrono::steady_clock::now();
          zbake(c);
          c.ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
          c.state = 2;
          l.lock();
          news.notify_all();
        }
      });
  }
  void hurry(int c) {
    std::lock_guard<std::mutex> l(guard);
    if (zcast[c].state) return;
    want.push_front(c);
    news.notify_all();
  }
  void wait(int c) {
    hurry(c);
    std::unique_lock<std::mutex> l(guard);
    news.wait(l, [&] { return zcast[c].state == 2; });
  }
  void close() {
    {
      std::lock_guard<std::mutex> l(guard);
      stop = true;
    }
    news.notify_all();
    for (auto &t : crew)
      if (t.joinable()) t.join();
  }
  ~ZBakery() { close(); }
};
static bool zbaking = false;
static ZBakery &zbakery() {
  faces();
  static ZBakery b;
  b.open();
  zbaking = true;
  return b;
}
static void gunsStop();  // 50_guns.inc
void stop() {  // they use tables that go before they do once the program ends, so they stop first
  if (zbaking) zbakery().close();
  if (stn::stShellJob.valid()) stn::stShellJob.wait();
  gunsStop();
}
enum { ZOFF_JAW = 1, ZOFF_HELM = 2, ZOFF_PLATE = 4, ZOFF_SHIELD = 8 };  // ZBody::bare

static const float ZSIZE[Z_N] = {1, .99f, 1.33f, 1.03f, 1, 1.04f, 1.06f, 1.48f};
void zedLook(Zed &z) {
  static const int8_t BASE[Z_N] = {0, 14, 20, 23, 27, 31, 35, 38}, MANY[Z_N] = {14, 6, 3, 4, 4, 4, 3, 2};
  ZBody &B = zbody[&z - zed];
  B = ZBody();
  B.id = z.id;
  const int k = z.kind < 0 || z.kind >= Z_N ? 0 : z.kind;
  Rng r(z.seed);
  static int turn[Z_N];
  B.cast = BASE[k] + (turn[k]++ * 5 + (int)(z.seed % 3 == 0)) % MANY[k];  // no twins side by side
  z.scale = ZSIZE[k] * r.r(.95f, 1.05f);
  B.walk = k == Z_BRUTE || k == Z_BOSS ? ZC_HEAVY : k == Z_BURSTER ? ZC_DRUNK : k == Z_ARMOR ? ZC_WALK1 : (const int[]){ZC_WALK1, ZC_DRUNK, ZC_WALK3, ZC_INJURED, ZC_WALK1, ZC_DRUNK}[r.i(6)];
  B.run_ = r.chance(.75f) ? ZC_RUN : ZC_RUN2;
  B.ph = r.f();
  B.yaw = z.yaw;
  if (k == Z_CRAWLER) z.gone |= 1 << ZP_LEGL | 1 << ZP_LEGR;
  if (r.chance(.16f) && k != Z_ARMOR && k != Z_BOSS && k != Z_SPITTER) B.bare |= ZOFF_JAW;
  if (r.chance(.10f) && k == Z_SHAMBLER) z.gone |= 1 << (r.chance(.5f) ? ZP_ARML : ZP_ARMR);
  if (zcast[B.cast].state != 2)
    for (int i = 0; i < MANY[k]; i++)
      if (zcast[BASE[k] + i].state == 2 && r.chance(.6f)) B.cast = BASE[k] + i;
  if (zcast[B.cast].state != 2) zbakery().hurry(B.cast);
}

// ---- what he does ----
// Going down and getting up: the clips carry the pelvis along, and here the whole man goes with it, so that he gets up where he lies.
static const float ZBELLY = .60f;  // from here on ZC_RISE is a man on his hands and knees getting up
static float zfallU(int c, float t) { return c == ZC_DEATHA ? sat((.90f + 1.25f * t) / 2.6f) : sat(t / std::min(ZCLIP[c].secs, 2.6f)); }
static float zupU(int fall, float u) { return fall == ZC_DEATHA || fall == ZC_DEATHB ? lerpM(ZBELLY, 1.f, u * smooth(-.25f, .55f, u)) : u; }
static int zupClip(int fall) { return fall == ZC_DEATHA || fall == ZC_DEATHB ? ZC_RISE : ZC_LAYUP; }
static vec3 zroot(const Zed &z, const ZBody &B, float t) {
  return z.act == Zed::FALL ? zsample(B.fall, zfallU(B.fall, t)).pel : z.act == Zed::GETUP ? zsample(zupClip(B.fall), zupU(B.fall, sat(t / std::max(.05f, z.actD)))).pel : vec3();
}
vec3 zedCarry(const Zed &z) {  // metres a second that the clip moves him over the floor
  const ZBody &B = zbody[&z - zed];
  if ((z.act != Zed::FALL && z.act != Zed::GETUP) || B.act != z.act || z.actT > 4) return {};
  return qrot(qaxis({0, 1, 0}, -z.yaw), flat(zroot(z, B, z.actT + .02f) - zroot(z, B, z.actT))) * (z.scale / .02f);
}
static ZPose zact(Zed &z, ZBody &B, float dt) {
  const float sp = B.sp, t = z.actT, u = sat(z.actT / std::max(.05f, z.actD)), sd = zhash(z.seed, 1);
  // going somewhere, or standing about
  auto gait = [&]() {
    int c = B.walk;
    float k = B.k;
    if (z.act == Zed::CRAWL || (z.gone >> ZP_LEGL & 1 && z.gone >> ZP_LEGR & 1)) c = ZC_CRAWL, k = 0;
    const float stride = (c == ZC_CRAWL ? .62f : ZCLIP[c].speed) * z.scale, rs = ZCLIP[B.run_].speed * z.scale;
    const float want = sp / stride, rate = want > 1 ? sqrtf(want) : std::max(want, .35f * smooth(.02f, .2f, sp));
    B.ph += dt * lerpM(rate / ZCLIP[c].secs, clampf(sp / rs, .55f, 1.6f) / ZCLIP[B.run_].secs, k) * (c == ZC_CRAWL ? 1 : B.way);
    B.ph -= floorf(B.ph);
    ZPose p = zsample(c, B.ph);
    if (k > .005f) {  // left foot with left foot: the clips do not start at the same step
      static const float STEP[] = {.03f, .05f, .05f, .10f, .09f, .04f, .91f, .05f};
      const ZPose q = zsample(B.run_, B.ph + STEP[B.run_] - STEP[std::min(c, 7)]);
      p = k > .995f ? q : zmix(p, q, k);
    }
    const float reach = want > 1 ? std::min(1.55f, want / rate) : 1;  // longer steps than the clip's when he is faster than it
    if (reach > 1.01f && c != ZC_CRAWL && k < 1)
      for (int i : {(int)ZD_THL, (int)ZD_THR}) p.d[i] = norm(vec3{p.d[i].x * lerpM(reach, 1.f, k), p.d[i].y, p.d[i].z});
    if (c != ZC_CRAWL && sp < .45f) {
      const int idle = sd < .12f ? ZC_IDLE1 : ZC_IDLE2;
      p = zmix(zsample(idle, gTime / ZCLIP[idle].secs * (.7f + .5f * sd) + sd * 9), p, smooth(.06f, .45f, sp));
    }
    return z.seed & 4 && c != ZC_CRAWL ? zmirror(p) : p;
  };
  auto over = [&](ZPose top, ZPose low, float k) {  // top half of one, legs of the other
    for (int i = ZD_THL; i < ZD_N; i++) top.d[i] = lerpM(top.d[i], low.d[i], k), top.d[i] = norm(top.d[i]);
    top.d[ZD_HIPS] = norm(lerpM(top.d[ZD_HIPS], low.d[ZD_HIPS], k));
    top.pel = lerpM(top.pel, low.pel, k);
    return top;
  };
  const float go = smooth(.2f, .8f, sp);
  const bool low = z.gone >> ZP_LEGL & 1 && z.gone >> ZP_LEGR & 1;
  switch (z.act) {
    case Zed::RISE: {  // through the hole he has made: bent, his hands on the edges
      ZPose p = gait();
      if (low) return p;
      const float k = smooth(-.1f, .15f, u) * smooth(1, .7f, u);
      zupper(p, qaxis({0, 0, 1}, -.62f * k)), zturn(p, ZD_SKULL, ZD_LOOK, qaxis({0, 0, 1}, .55f * k));
      p.pel.y -= .13f * k;
      for (int s = 0; s < 2; s++) {
        const float o = s ? 1.f : -1.f, w = .22f * sinf(B.ph * TAU + s * PI);
        p.d[s ? ZD_UAR : ZD_UAL] = norm(lerpM(p.d[s ? ZD_UAR : ZD_UAL], vec3{.75f + w, .05f - w, o * .62f}, k));
        p.d[s ? ZD_FAR : ZD_FAL] = norm(lerpM(p.d[s ? ZD_FAR : ZD_FAL], vec3{.85f, .30f + w, o * .10f}, k));
        p.d[s ? ZD_PMR : ZD_PML] = norm(lerpM(p.d[s ? ZD_PMR : ZD_PML], vec3{.5f, -.6f, o * .5f}, k));
      }
      return p;
    }
    case Zed::SWIPE: {
      const ZPose g = gait();
      if (low) {
        ZPose p = g;
        const float k = sinf(PI * u);
        zupper(p, qaxis({0, 0, 1}, .55f * k));
        p.d[ZD_UAR] = norm(lerpM(p.d[ZD_UAR], vec3{1, .7f - 1.8f * u, .2f}, k));
        p.d[ZD_FAR] = norm(lerpM(p.d[ZD_FAR], vec3{1, .3f - 1.4f * u, -.3f}, k));
        return p;
      }
      // back goes the arm, stays there long enough to be seen, and comes round when the blow lands (u = 1/2)
      const float c = u < .36f ? .285f * smooth(0, .32f, u) : u < .42f ? lerpM(.285f, .305f, (u - .36f) / .06f) : u < .55f ? lerpM(.305f, .355f, (u - .42f) / .13f) : u < .60f ? lerpM(.355f, .395f, (u - .55f) / .05f) : lerpM(.395f, 1.f, (u - .60f) / .40f);
      return over(z.side ? zsample(ZC_SCRATCH, c) : zmirror(zsample(ZC_SCRATCH, c)), g, go);
    }
    case Zed::BITE: {
      ZPose p = gait();
      const bool got = me.grab > 0 && len(me.p - z.p) < 1.3f;  // face to face
      const float k = smooth(0, .25f, u) * (got ? 1.f : smooth(1, .85f, u)), snap = sinf(u * PI * 7) * k;
      zupper(p, qaxis({0, 0, 1}, (got ? -.12f - .10f * snap : -.45f) * k));
      zturn(p, ZD_SKULL, ZD_LOOK, qmul(qaxis({0, 1, 0}, (got ? .22f : .45f) * snap), qaxis({0, 0, 1}, -.30f * k + .35f * snap * k)));
      for (int s = 0; s < 2; s++) {
        const float o = s ? 1.f : -1.f;
        p.d[s ? ZD_UAR : ZD_UAL] = norm(lerpM(p.d[s ? ZD_UAR : ZD_UAL], vec3{.92f, .05f, o * .42f}, k));
        p.d[s ? ZD_FAR : ZD_FAL] = norm(lerpM(p.d[s ? ZD_FAR : ZD_FAL], vec3{.90f, .12f, -o * .35f}, k));
        p.d[s ? ZD_PMR : ZD_PML] = norm(lerpM(p.d[s ? ZD_PMR : ZD_PML], vec3{.2f, -.5f, -o * .8f}, k));
      }
      return p;
    }
    case Zed::SPIT: {
      ZPose p = gait();
      const float back = smooth(0, .45f, u) * smooth(.62f, .5f, u), out = smooth(.5f, .62f, u) * smooth(1, .75f, u);
      zupper(p, qaxis({0, 0, 1}, .55f * back - .55f * out));
      zturn(p, ZD_SKULL, ZD_LOOK, qaxis({0, 0, 1}, .50f * back - .15f * out));
      for (int s = 0; s < 2; s++) {
        const float o = s ? 1.f : -1.f, k = std::max(back, out);
        p.d[s ? ZD_UAR : ZD_UAL] = norm(lerpM(p.d[s ? ZD_UAR : ZD_UAL], vec3{-.55f, -.45f, o * .7f}, k));
        p.d[s ? ZD_FAR : ZD_FAL] = norm(lerpM(p.d[s ? ZD_FAR : ZD_FAL], vec3{.1f, -.9f, o * .4f}, k));
      }
      return p;
    }
    case Zed::SLAM: {
      const ZPose g = gait();
      if (low) return g;
      const float c = u < .36f ? .105f * smooth(0, .30f, u) : u < .50f ? lerpM(.105f, .25f, (u - .36f) / .14f) : lerpM(.25f, .29f, (u - .5f) * 2);  // both fists up, and down at u = 1/2
      return zmix(over(zsample(ZC_POUND, c), g, go * .5f), g, smooth(.74f, 1, u));
    }
    case Zed::YELL: return low ? gait() : zsample(ZC_YELL, sat(t / std::max(ZCLIP[ZC_YELL].secs * .75f, z.actD)));
    case Zed::FLINCH: return low ? gait() : over(zsample(dot(z.flinchD, z.flinchD) > .01f && z.cut[ZP_HEAD] > 0 && sd < .5f ? ZC_HITHEAD : ZC_HITCHEST, u), gait(), go);
    case Zed::STAGGER: {  // thrown back over his own feet, arms out, and caught again
      ZPose p = gait();
      if (low) return p;
      const float k = smooth(0, .10f, u) * smooth(1, .35f, u), late = smooth(.04f, .22f, u) * smooth(1, .45f, u), L = std::min(1.f, len(B.lurch));
      const vec3 ax = norm(cross(vec3{0, 1, 0}, B.lurch) + vec3{0, 0, 1e-4f});
      zupper(p, qaxis(ax, .72f * k * L));
      zturn(p, ZD_SKULL, ZD_LOOK, qaxis(ax, (.55f * late - .30f * k) * L));  // the head comes after
      zturn(p, ZD_CHEST, ZD_PMR, qaxis({0, 1, 0}, (sd - .5f) * 1.3f * late));
      p.pel += flat(B.lurch) * (.05f * k) - vec3{0, .11f * late, 0};
      for (int s = 0; s < 2; s++) {
        const float o = s ? 1.f : -1.f, a = late * (s == (z.seed >> 5 & 1) ? 1.f : .65f), w = .25f * sinf(t * 11 + s * 2);
        p.d[s ? ZD_UAR : ZD_UAL] = norm(lerpM(p.d[s ? ZD_UAR : ZD_UAL], vec3{.35f - .3f * B.lurch.x, .10f + w, o * .85f}, a));
        p.d[s ? ZD_FAR : ZD_FAL] = norm(lerpM(p.d[s ? ZD_FAR : ZD_FAL], vec3{.55f, .45f - w, o * .45f}, a));
      }
      return p;
    }
    case Zed::FALL: {
      ZPose p = zsample(B.fall, zfallU(B.fall, t));
      p.pel.x = p.pel.z = 0;  // his place in the world has moved instead: zedCarry
      if (B.fall == ZC_DEATHB) p.pel.y -= .09f * smooth(.8f, 1.2f, t);
      return p;
    }
    case Zed::GETUP: {
      if (low) return gait();
      ZPose p = zsample(zupClip(B.fall), zupU(B.fall, u));
      p.pel.x = p.pel.z = 0;
      return p;
    }
    case Zed::CLIMB: {
      ZPose p = zsample(ZC_CLIMB, u);
      p.pel -= vec3{1.56f * u, .98f * u, 0};
      return p;
    }
    case Zed::LIMP: return B.last;
    default: return gait();
  }
}
static bool low_(const Zed &z) { return z.gone >> ZP_LEGL & 1 && z.gone >> ZP_LEGR & 1; }
static bool zupright(const Zed &z) { return z.act != Zed::FALL && z.act != Zed::GETUP && z.act != Zed::LIMP && z.act != Zed::CLIMB; }
static void zsettle(Zed &z);

void zedPose(Zed &z, float dt) {
  const int me_ = (int)(&z - zed);
  ZBody &B = zbody[me_];
  if (B.id != z.id) zedLook(z);
  const bool first = B.act < 0;
  z.was = z.sk;
  if (B.gush > 0 && dt > 0) {  // the heart has not been told yet
    const float t0 = B.gush;
    B.gush -= dt;
    if ((int)(t0 * 15) != (int)(B.gush * 15)) {
      const vec3 *j = z.sk.j;
      const int P = B.gushAt, a = P == ZP_HEAD ? J_CHEST : P == ZP_ARML ? J_SHL : P == ZP_ARMR ? J_SHR : P == ZP_LEGL ? J_HIPL : J_HIPR, b = P == ZP_HEAD ? J_NECK : a + 1;
      const vec3 d = norm(j[b] - j[a]);
      fxBlood(P == ZP_HEAD ? j[b] : lerpM(j[a], j[b], .3f), d + vec3{0, .3f, 0}, (.35f + .75f * std::max(0.f, sinf(B.gush * 11))) * sat(B.gush));
    }
  }
  if (z.act != B.act && z.act == Zed::FALL) {  // the way he was pushed, forwards or on his back
    static const uint8_t FWD[] = {ZC_DEATHA, ZC_SPIN}, BACK[] = {ZC_DEATHC, ZC_DEATHB, ZC_DEATHD, ZC_DEATHC, ZC_DEATHD};
    const float f = dot(z.flinchD, yawDir(z.yaw));
    const unsigned n = z.seed / 7 + (unsigned)(gTime * 3);
    B.fall = f > .25f || (f > -.25f && z.seed % 5 < 2) ? FWD[n % 2] : BACK[n % 5];
  }
  if (z.act != B.act && z.act == Zed::GETUP && (B.fall == ZC_SPIN || B.fall == ZC_DEATHB)) {  // his feet point the other way: from now on that is ahead
    z.yaw = wrapPi(z.yaw + PI), B.yaw = z.yaw;
    B.last.pel.x = -B.last.pel.x, B.last.pel.z = -B.last.pel.z;
    for (vec3 &d : B.last.d) d.x = -d.x, d.z = -d.z;
  }
  const quat head = qaxis({0, 1, 0}, -z.yaw);
  if (z.rag >= 0 && z.rag < RAG_MAX && rag[z.rag].on && rag[z.rag].id == z.id) {
    Rag &g = rag[z.rag];
    z.sk = ragSkel(g);
    B.last = zposeOf(z.sk, z.p, z.yaw, z.scale);
    B.act = Zed::LIMP;
    float fast = 0;
    for (int i : {(int)J_PELVIS, (int)J_HEAD, (int)J_HAL, (int)J_HAR, (int)J_KNL, (int)J_KNR}) fast = std::max(fast, len(z.sk.j[i] - z.was.j[i]));
    B.still = fast < .10f * dt + 1e-5f ? B.still + dt : 0;
    if (z.dead && (g.still || B.still > .8f || g.t > 9)) zsettle(z);
    return;
  }
  if (z.act != B.act) {
    B.from = B.last;
    B.blendD = first ? 0 : B.act == Zed::LIMP || z.act == Zed::GETUP ? .40f : z.act == Zed::FALL ? .17f : z.act == Zed::FLINCH || z.act == Zed::STAGGER ? .09f : z.act == Zed::SWIPE || z.act == Zed::BITE ? .13f : .24f;
    B.blendT = 0;
    B.act = z.act;
  }
  B.blendT += dt;
  {
    const float v = std::min(len(flat(z.v)), 9.f), k = low_(z) || z.act == Zed::CRAWL ? 0 : smooth(1.7f, 2.9f, B.sp);
    const vec3 f = yawDir(z.yaw);
    B.way = damp(B.way, v > .25f && dot(flat(z.v), f) < -.35f * v ? -1.f : 1.f, 10, dt);
    B.lurch = damp(B.lurch, vec3{dot(z.flinchD, f), 0, dot(z.flinchD, vec3{-f.z, 0, f.x})}, 16, dt);
    B.sp = first ? v : damp(B.sp, v, 7, dt), B.k = first ? k : damp(B.k, k, 7, dt);
  }
  ZPose p = zact(z, B, dt);
  const bool up = zupright(z), low = z.gone >> ZP_LEGL & 1 && z.gone >> ZP_LEGR & 1;
  if (!z.dead) {
    const float s1 = zhash(z.seed, 2), s2 = zhash(z.seed, 3), s3 = zhash(z.seed, 4), tm = gTime + s1 * 50;
    const vec3 to = qrot(qconj(head), me.eye() - (z.p + vec3{0, 1.5f * z.scale, 0}));
    const float far_ = len(to), ahead = to.x / std::max(.1f, len(flat(to)));
    if (up && z.act != Zed::SWIPE && z.act != Zed::BITE && z.act != Zed::SLAM && z.act != Zed::SPIT) {
      // each has his own way of holding himself
      const float k = z.act == Zed::RUN_ ? .4f : 1;
      zturn(p, ZD_SKULL, ZD_LOOK, qaxis(p.d[ZD_LOOK], (s1 - .5f) * 1.1f * k + .10f * sinf(tm * 1.3f)));
      zupper(p, qaxis({1, 0, 0}, (s2 - .5f) * .28f * k + .03f * sinf(tm * .9f)));
      const bool case_ = zcast[B.cast].look.bag == 3;
      const int limp = case_ ? 1 : s3 < .15f ? 0 : s3 < .30f ? 1 : -1;
      if (limp >= 0 && !low)
        for (int s : {limp}) {  // an arm that only hangs, or still has his briefcase
          const float w = .16f * sinf(tm * 2.7f) + .10f * sinf(B.ph * TAU);
          p.d[s ? ZD_UAR : ZD_UAL] = norm(lerpM(p.d[s ? ZD_UAR : ZD_UAL], vec3{w, -1, s ? .16f : -.16f}, .88f));
          p.d[s ? ZD_FAR : ZD_FAL] = norm(lerpM(p.d[s ? ZD_FAR : ZD_FAL], vec3{.12f + w * 1.5f, -1, 0}, .88f));
        }
      const float reach = (z.act == Zed::RUN_ ? .5f : .9f) * (.35f + .65f * s2) * smooth(6.5f, 2.2f, far_) * sat(ahead);
      if (!low && reach > .01f)
        for (int s = 0; s < 2; s++) {
          if (s == limp) continue;
          const float o = s ? 1.f : -1.f, w = .12f * sinf(tm * 3.1f + s * 2);
          p.d[s ? ZD_UAR : ZD_UAL] = norm(lerpM(p.d[s ? ZD_UAR : ZD_UAL], vec3{.90f, -.12f + w, o * .34f}, reach));
          p.d[s ? ZD_FAR : ZD_FAL] = norm(lerpM(p.d[s ? ZD_FAR : ZD_FAL], vec3{.95f, .16f - w, -o * .12f}, reach));
          p.d[s ? ZD_PMR : ZD_PML] = norm(lerpM(p.d[s ? ZD_PMR : ZD_PML], vec3{.35f, -.85f, -o * .2f}, reach));
        }
    }
    if (up && ahead > -.2f && far_ < 25) {  // he looks at whom he wants
      const vec3 w = norm(vec3{std::max(to.x, .35f * len(flat(to))), clampf(to.y, -1.2f * far_, .8f * far_), to.z});
      const bool got = z.act == Zed::BITE && me.grab > 0 && far_ < 1.3f;
      const float k = got ? .85f : .70f * smooth(25, 10, far_);
      const vec3 a = p.d[ZD_LOOK], b = norm(lerpM(a, got ? norm(qrot(qconj(head), me.eye() - z.p) / z.scale - zbones(p, .185f).j[J_HEAD]) : w, k));
      zturn(p, ZD_SKULL, ZD_LOOK, turnTo(a, b));
      p.d[ZD_SKULL] = norm(p.d[ZD_SKULL] + p.d[ZD_CHEST] * .9f);
    }
    // twitches
    if ((B.jerkT -= dt) < 0) {
      B.jerkT = rnd.chance(.4f) ? rnd.r(.06f, .16f) : rnd.r(.5f, 3.2f);
      B.jerk += vec3{rnd.r(-1, 1), rnd.r(-1, 1), rnd.r(-1, 1)} * (z.act == Zed::RUN_ ? 2.5f : 4.f);
    }
    // leaning into a turn
    const float w = dt > 0 ? wrapPi(z.yaw - B.yaw) / dt : 0;
    B.turn = damp(B.turn, clampf(w, -4, 4), 6, dt);
    if (up && !low) zturn(p, ZD_SPINE, ZD_PMR, qaxis({1, 0, 0}, B.turn * len(flat(z.v)) * .035f));
  }
  B.yaw = z.yaw;
  // blows: the upper body gives way and swings back
  B.hitV += (B.hit * -170.f - B.hitV * 15.f) * dt;
  B.hit += B.hitV * dt;
  B.jerk *= expf(-9 * dt);
  if (const float a = len(B.hit); a > .002f) zupper(p, qaxis(B.hit / a, std::min(a, .8f)));
  if (const float a = len(B.jerk); a > .02f) zturn(p, ZD_SKULL, ZD_LOOK, qaxis(B.jerk / a, std::min(a * .10f, .5f)));
  if (B.blendT < B.blendD) p = zmix(B.from, p, smooth(0, 1, B.blendT / B.blendD));
  B.last = p;
  Skel s = zbones(p, zcast[B.cast].state == 2 ? zcast[B.cast].shW : .185f);
  vec3 *j = s.j;
  if (up && !low) {  // feet on the floor
    const bool L0 = !(z.gone >> ZP_LEGL & 1), R0 = !(z.gone >> ZP_LEGR & 1);
    float lo = 9;
    for (int q = 0; q < 2; q++)
      if (q ? R0 : L0) lo = std::min(lo, std::min(j[q ? J_SOR : J_SOL].y, j[q ? J_TOER : J_TOEL].y - .055f));
    const float run_ = B.k;
    const float dy = lo > 0 ? -std::min(lo, .25f) * (1 - run_) : 0;
    for (int i = 0; i < J_N; i++) j[i].y += dy;
    for (int q = 0; q < 2; q++) {
      const int H = q ? J_HIPR : J_HIPL, T = q ? J_TOER : J_TOEL, O = q ? J_SOR : J_SOL;
      const float d = -std::min(j[O].y, j[T].y - .055f);
      if (d <= 0) continue;
      vec3 an = j[H + 2] + vec3{0, d, 0};
      const vec3 k = norm(j[H + 1] - (j[H] + j[H + 2]) * .5f + vec3{.05f, 0, 0}), t0 = j[T] - j[H + 2], o0 = j[O] - j[H + 2];
      j[H + 1] = ik2(j[H], an, THIGH, SHIN, k);
      j[H + 2] = an, j[T] = an + t0, j[O] = an + o0;
    }
    for (int q = 0; q < 2 && dt > 0; q++) {  // and the one he stands on stays there while he goes on over it
      if (!(q ? R0 : L0)) continue;
      const int H = q ? J_HIPR : J_HIPL, T = q ? J_TOER : J_TOEL, O = q ? J_SOR : J_SOL;
      const vec3 at = flat(z.p + qrot(head, j[H + 2]) * z.scale), was = B.foot[q];
      vec3 &off = B.off[q];
      B.foot[q] = at;
      const float h = std::min(j[O].y, j[T].y - .055f), v = first ? 0 : len(at - was) / dt, slow = std::max(.6f, .8f * B.sp);
      const bool down = B.k < .6f && fabsf(z.v.y) < .6f && (B.held[q] == 1 ? h < .05f && v < slow * 1.5f : h < .028f && v < slow);
      if (!down) B.held[q] = 0;
      else if (!B.held[q]) B.pin[q] = at + off, B.held[q] = 1;
      if (B.held[q] == 1) {
        off = B.pin[q] - at;
        if (len(off) > .36f * z.scale) B.held[q] = 2;  // as far as the leg will go
      }
      if (B.held[q] != 1) off = damp(off, {}, 11, dt);
      if (len(off) > 1) off = {};
      if (len(off) < .003f) {
        if (B.held[q] == 2) B.held[q] = 0;
        continue;
      }
      vec3 an = j[H + 2] + qrot(qconj(head), off) / z.scale;
      const vec3 k = norm(j[H + 1] - (j[H] + j[H + 2]) * .5f + vec3{.05f, 0, 0}), t0 = j[T] - j[H + 2], o0 = j[O] - j[H + 2];
      j[H + 1] = ik2(j[H], an, THIGH, SHIN, k);
      j[H + 2] = an, j[T] = an + t0, j[O] = an + o0;
    }
  } else if (z.act != Zed::CLIMB) {  // lying or crawling: nothing goes through the floor
    static const float RAD[J_N] = {.12f, .12f, .07f, .10f, .05f, .07f, .05f, .03f, .07f, .05f, .03f, .09f, .06f, .05f, .09f, .06f, .05f, .03f, .03f, .0f, .0f, .0f, .0f};
    const float lift = std::max(0.f, RAD[0] - j[J_PELVIS].y);
    for (int i = 0; i < J_N; i++) j[i].y = std::max(j[i].y + lift, RAD[i]);
  }
  for (int i = 0; i < J_N; i++) j[i] = z.p + qrot(head, j[i]) * z.scale;
  z.sk = s;
  if (first) z.was = z.sk;
}

// ---- drawing -------------------------------------------------------------------------
static unsigned zmask(const Zed &z, const ZBody &B) {  // the groups that show
  unsigned m = 1u << ZG_GLOW;
  for (int p = 0; p < ZP_N; p++) m |= 1u << (z.gone >> p & 1 ? ZG_STUMP + p : p);
  if (!(z.gone >> ZP_HEAD & 1)) {
    m |= 1u << (B.bare & ZOFF_JAW ? ZG_NOJAW : ZG_JAW);
    if (!(B.bare & ZOFF_HELM)) m |= 1u << ZG_HELM;
  } else if (zcast[B.cast].kind == Z_SPITTER) m &= ~(1u << ZG_GLOW);
  if (!(B.bare & ZOFF_PLATE)) m |= 1u << ZG_PLATE;
  if (!(B.bare & ZOFF_SHIELD) && !(z.gone >> ZP_ARML & 1)) m |= 1u << ZG_SHIELD;
  return m;
}
struct ZTask {
  const ZHide *h = nullptr;
  const std::vector<std::pair<uint32_t, float>> *paint = nullptr;
  mat4 m[ZB_N];
  unsigned mask = 0;
  float swell = 0, glow = 1, eyes = 1, char_ = 0;
  int slot = 0, cast = 0, lod = 0;  // who it is
  uint32_t id = 0;
  GVtx *v = nullptr;
  const GVtx *was = nullptr;  // the same corners a picture ago
  int16_t *go = nullptr;
  uint32_t base = 0, n[FM_N] = {}, at[FM_N] = {};  // indices of each family, and where they go
  uint32_t *i = nullptr;
  vec3 lo, hi;
  void bend() {
    const size_t count = h->v.size();
    const Vtx *s = h->v.data();
    const ZBind *w = h->w.data();
    float low[4] = {1e9f, 1e9f, 1e9f}, high[4] = {-1e9f, -1e9f, -1e9f};
#if defined(__SSE2__) && !defined(__FMA__)
    __m128 L = _mm_loadu_ps(low), H = _mm_loadu_ps(high);
    const __m128i xyz = _mm_setr_epi32(-1, -1, -1, 0);
#endif
    for (size_t k = 0; k < count; k++) {
      const Vtx &a = s[k];
      const ZBind &b = w[k];
      const float *A = m[b.a].m, *B = m[b.b].m, *C = m[b.c].m, wa = b.wa * (1 / 255.f), wb = b.wb * (1 / 255.f), wc = 1 - wa - wb;
      GVtx &o = v[k];
      const vec3 p = b.pad[0] == 1 ? a.p + a.n * swell : a.p;
#if defined(__SSE2__) && !defined(__FMA__)
      __m128 c[4];
      if (b.wa == 255)
        for (int e = 0; e < 4; e++) c[e] = _mm_loadu_ps(A + e * 4);
      else {
        const __m128 x = _mm_set1_ps(wa), y = _mm_set1_ps(wb), z = _mm_set1_ps(wc);
        for (int e = 0; e < 4; e++) c[e] = _mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_loadu_ps(A + e * 4), x), _mm_mul_ps(_mm_loadu_ps(B + e * 4), y)), _mm_mul_ps(_mm_loadu_ps(C + e * 4), z));
      }
      const __m128 at_ = _mm_add_ps(_mm_add_ps(_mm_mul_ps(c[0], _mm_set1_ps(p.x)), _mm_mul_ps(c[1], _mm_set1_ps(p.y))), _mm_add_ps(_mm_mul_ps(c[2], _mm_set1_ps(p.z)), c[3]));
      __m128 q = _mm_add_ps(_mm_add_ps(_mm_mul_ps(c[0], _mm_set1_ps(a.n.x)), _mm_mul_ps(c[1], _mm_set1_ps(a.n.y))), _mm_mul_ps(c[2], _mm_set1_ps(a.n.z)));
      q = _mm_and_ps(q, _mm_castsi128_ps(xyz));
      const __m128 q2 = _mm_mul_ps(q, q), l2 = _mm_add_ss(_mm_add_ss(q2, _mm_shuffle_ps(q2, q2, 1)), _mm_movehl_ps(q2, q2)), r = _mm_rsqrt_ss(_mm_max_ss(l2, _mm_set_ss(1e-12f)));
      q = _mm_max_ps(_mm_min_ps(_mm_mul_ps(q, _mm_shuffle_ps(r, r, 0)), _mm_set1_ps(1)), _mm_set1_ps(-1));
      int g[4];
      _mm_storeu_si128((__m128i *)g, _mm_and_si128(_mm_sub_epi32(_mm_cvttps_epi32(_mm_add_ps(_mm_mul_ps(q, _mm_set1_ps(511)), _mm_set1_ps(512.5f))), _mm_set1_epi32(512)), _mm_set1_epi32(1023)));
      L = _mm_min_ps(L, at_), H = _mm_max_ps(H, at_);
      if (was) {
        const __m128 d = _mm_and_ps(_mm_sub_ps(at_, _mm_and_ps(_mm_loadu_ps(&was[k].p.x), _mm_castsi128_ps(xyz))), _mm_castsi128_ps(xyz)), most = _mm_set1_ps(GO_MOST);
        const __m128i t = _mm_cvttps_epi32(_mm_mul_ps(_mm_max_ps(_mm_min_ps(d, most), _mm_sub_ps(_mm_setzero_ps(), most)), _mm_set1_ps(GO_UNIT)));
        _mm_storel_epi64((__m128i *)(go + k * 4), _mm_packs_epi32(t, t));
      }
      _mm_storeu_ps(&o.p.x, at_);
      o.n = (uint32_t)(g[0] | g[1] << 10 | g[2] << 20);
#else
      float M[16];
      for (int e = 0; e < 16; e++) M[e] = A[e] * wa + B[e] * wb + C[e] * wc;
      o.p = {M[0] * p.x + M[4] * p.y + M[8] * p.z + M[12], M[1] * p.x + M[5] * p.y + M[9] * p.z + M[13], M[2] * p.x + M[6] * p.y + M[10] * p.z + M[14]};
      vec3 q{M[0] * a.n.x + M[4] * a.n.y + M[8] * a.n.z, M[1] * a.n.x + M[5] * a.n.y + M[9] * a.n.z, M[2] * a.n.x + M[6] * a.n.y + M[10] * a.n.z};
      q = q * (1 / sqrtf(std::max(1e-12f, dot(q, q))));
      auto ten = [](float f) { return (uint32_t)((int)(clampf(f, -1, 1) * 511 + 512.5f) - 512) & 1023; };
      o.n = ten(q.x) | ten(q.y) << 10 | ten(q.z) << 20;
      const float e[3] = {o.p.x, o.p.y, o.p.z};
      for (int t = 0; t < 3; t++) low[t] = std::min(low[t], e[t]), high[t] = std::max(high[t], e[t]);
      if (was) {
        const vec3 d = o.p - was[k].p;
        go[k * 4] = (int16_t)(clampf(d.x, -GO_MOST, GO_MOST) * GO_UNIT);
        go[k * 4 + 1] = (int16_t)(clampf(d.y, -GO_MOST, GO_MOST) * GO_UNIT);
        go[k * 4 + 2] = (int16_t)(clampf(d.z, -GO_MOST, GO_MOST) * GO_UNIT);
        go[k * 4 + 3] = 0;
      }
#endif
      static_assert(offsetof(Vtx, m) - offsetof(Vtx, uv) == 12 && offsetof(GVtx, m) - offsetof(GVtx, uv) == 12);
      memcpy((char *)&o + offsetof(GVtx, uv), (const char *)&a + offsetof(Vtx, uv), 16);
      if (b.pad[0]) o.m[2] = (uint8_t)std::min(255.f, a.m[2] * (b.pad[0] == 1 ? glow : eyes));
      if (char_ > 0) for (int e = 0; e < 3; e++) o.c[e] = (uint8_t)(o.c[e] * (1 - .88f * char_));
    }
#if defined(__SSE2__) && !defined(__FMA__)
    _mm_storeu_ps(low, L), _mm_storeu_ps(high, H);
#endif
    lo = {low[0], low[1], low[2]}, hi = {high[0], high[1], high[2]};
    if (!was && go) memset(go, 0, count * 8);
    if (paint)
      for (auto &q : *paint) {
        GVtx &o = v[q.first];
        static const float R_[3] = {46, 3, 2};
        for (int e = 0; e < 3; e++) o.c[e] = (uint8_t)lerpM(o.c[e], R_[e], q.second);
        if (q.second > .7f) o.m[0] = M_GORE, o.m[1] = 50, o.m[3] = 230;
      }
    for (uint32_t &x : n) x = 0;
    for (int g = 0; g < ZG_N; g++)
      if (mask >> g & 1)
        for (int k = h->first[g]; k < h->first[g + 1]; k += 3) n[FAM[v[h->i[k]].m[0]]] += 3;
  }
  void sort() {
    uint32_t *to[FM_N];
    for (int f = 0; f < FM_N; f++) to[f] = i + at[f];
    for (int g = 0; g < ZG_N; g++)
      if (mask >> g & 1)
        for (int k = h->first[g]; k < h->first[g + 1]; k += 3) {
          uint32_t *&d = to[FAM[v[h->i[k]].m[0]]];
          d[0] = base + h->i[k], d[1] = base + h->i[k + 1], d[2] = base + h->i[k + 2];
          d += 3;
        }
  }
  size_t corners() const {
    size_t c = 0;
    for (int g = 0; g < ZG_N; g++) if (mask >> g & 1) c += h->first[g + 1] - h->first[g];
    return c;
  }
};
static void zmats(const ZCast &c, const Skel &s, float jaw, float scale, mat4 *m) {
  ZFrame f[ZB_N];
  zframes(s, jaw, scale, f);
  for (int b = 0; b < ZB_N; b++) {
    const quat q = qmul(f[b].q, qconj(c.at[b].q));
    m[b] = zmat({f[b].p - qrot(q, c.at[b].p) * scale, q}, scale);
  }
}
struct ZCrew {  // bends several bodies at once, behind the back of whoever draws the rest of the picture
  std::vector<std::thread> crew;
  std::mutex guard;
  std::condition_variable news;
  ZTask task[ZMAX];
  struct Was {
    uint32_t id = 0;
    int cast = -1, lod = 0, picture = -9;
    size_t first = 0;
  } was[ZMAX];  // where in the last picture's vertices everybody lies
  int n = 0, next = 0, end = 0, left = 0, picture = 0;
  bool stop = false, sorting = false, busy = false;
  void work(std::unique_lock<std::mutex> &l) {
    while (next < end) {
      ZTask &t = task[next++];
      const bool second = sorting;
      l.unlock();
      second ? t.sort() : t.bend();
      l.lock();
      if (--left) continue;
      if (second) busy = false;
      else parts(), sorting = true, next = 0, end = left = n;
      news.notify_all();
    }
  }
  void parts() {  // every body gets a part of its own, so that a lamp only draws those it can see; those of a family lie side by side
    gHerd.ch.clear();
    uint32_t at = 0;
    for (int f = 0; f < FM_N; f++)
      for (int k = 0; k < n; k++) {
        ZTask &t = task[k];
        t.at[f] = at;
        if (!t.n[f]) continue;
        Chunk c{};
        c.c = (t.lo + t.hi) * .5f, c.h = (t.hi - t.lo) * .5f, c.fam = (Fam)f;
        for (int q = 0; q < LODS; q++) c.first[q] = at, c.n[q] = t.n[f];
        gHerd.ch.push_back(c);
        at += t.n[f];
      }
  }
  ZCrew() {
    const unsigned cores = std::thread::hardware_concurrency();
    for (int i = 0; i < (cores >= 8 ? 3 : cores >= 4 ? 2 : 0); i++)
      crew.emplace_back([this] {
        std::unique_lock<std::mutex> l(guard);
        for (;;) {
          news.wait(l, [&] { return stop || next < end; });
          if (stop) return;
          work(l);
        }
      });
  }
  void start() {
    Herd &h = gHerd;
    picture++;
    h.v.swap(h.last);
    h.nv = h.ni = 0;
    if (!n) return;
    for (int k = 0; k < n; k++) task[k].base = (uint32_t)h.nv, h.nv += task[k].h->v.size(), h.ni += task[k].corners();
    if (h.v.size() < h.nv) h.v = std::vector<GVtx>(h.nv + 32768);
    if (h.go.size() < h.nv * 4) h.go.resize((h.nv + 32768) * 4);
    if (h.i.size() < h.ni) h.i = std::vector<uint32_t>(h.ni + 131072);
    for (int k = 0; k < n; k++) {
      ZTask &t = task[k];
      Was &w = was[t.slot];
      t.v = &h.v[t.base], t.go = &h.go[t.base * 4], t.i = h.i.data();
      t.was = w.picture == picture - 1 && w.id == t.id && w.cast == t.cast && w.lod == t.lod && w.first + t.h->v.size() <= h.last.size() ? &h.last[w.first] : nullptr;
      w = {t.id, t.cast, t.lod, picture, t.base};
    }
    h.join = [] { zcrewJoin(); };
    std::lock_guard<std::mutex> l(guard);
    busy = true, sorting = false, next = 0, end = left = n;
    news.notify_all();
  }
  void join() {
    std::unique_lock<std::mutex> l(guard);
    while (busy) {
      work(l);
      news.wait(l, [&] { return !busy || next < end; });
    }
    n = 0;
  }
  static void zcrewJoin();
  ~ZCrew() {
    {
      std::lock_guard<std::mutex> l(guard);
      stop = true;
    }
    news.notify_all();
    for (auto &t : crew) t.join();
  }
};
static ZCrew &zcrew() {
  static ZCrew c;
  return c;
}
void ZCrew::zcrewJoin() { zcrew().join(); }

// ---- pieces ----------------------------------------------------------------------------
enum { ZM_LUMP, ZM_BONE, ZM_RIBS, ZM_EYE, ZM_GUT, ZM_BRAIN, ZM_JAW, ZM_N };
struct ZGib {
  bool on = false, meat = false, made = false;
  int cast = 0, kind = 0;
  unsigned mask = 0;
  uint32_t body = 0;
  float t = 0, size = 1, calm = 0, drip = 0;
  mat4 rel[ZB_N];
  vec3 last;
};
static const int ZGIBS = 64;
static ZGib zgib[ZGIBS];
static GpuMesh zgibMesh[ZGIBS];  // a piece is stiff: built once in the frame of its body
struct ZCorpse {  // a body that has come to rest: one mesh, no physics
  bool on = false, made = false;
  int cast = 0;
  unsigned mask = 0;
  float t = 0, sink = 0, scale = 1;
  vec3 p;
  mat4 m[ZB_N];
  std::vector<std::pair<uint32_t, float>> paint;
  GpuMesh mesh;
};
static ZCorpse zcorpse[24];
static GpuMesh zmeat[ZM_N];
static int zbeats = 0;
static const Look &zlookOf(const Zed &z) { return zcast[zbody[&z - zed].cast].look; }

static void zmeatMake() {
  if (zmeat[0].n) return;
  Rng r(77);
  for (int k = 0; k < ZM_N; k++) {
    Mesh e;
    MB m(&e);
    const Finish raw = S(vec3{.36f, .035f, .030f}, M_FLESH, .22f, 0, 1), dark = S(vec3{.17f, .012f, .010f}, M_GORE, .25f, 0, .9f), bone = S(vec3{.74f, .66f, .50f}, M_PLAIN, .4f);
    if (k == ZM_LUMP)
      for (int i = 0; i < 5; i++) m.st = i & 1 ? dark : raw, m.ball({r.r(-.03f, .03f), r.r(-.02f, .02f), r.r(-.03f, .03f)}, {r.r(.018f, .036f), r.r(.014f, .026f), r.r(.018f, .034f)}, 9, 6);
    if (k == ZM_BONE) {
      m.st = bone, m.cyl({-.07f, 0, 0}, {.06f, .008f, 0}, .013f, .012f, 9), m.ball({-.072f, .004f, .008f}, {.019f, .018f, .017f}, 8, 6), m.ball({-.072f, .002f, -.010f}, {.018f, .018f, .016f}, 8, 6);
      m.st = raw, m.ball({.035f, .004f, 0}, {.036f, .024f, .023f}, 9, 6);
    }
    if (k == ZM_RIBS) {
      m.st = raw, m.ball({0, 0, 0}, {.075f, .018f, .060f}, 12, 6);
      m.st = bone;
      for (int i = 0; i < 4; i++) {
        vec3 a{-.10f, .012f, -.045f + i * .030f};
        for (int s = 0; s < 6; s++) {
          const vec3 b{-.10f + (s + 1) * .036f, .014f + .040f * sinf((s + 1) / 6.f * PI), a.z};
          m.cyl(a, b, .0065f, .0065f, 6);
          a = b;
        }
      }
    }
    if (k == ZM_EYE) {
      m.st = S(vec3{.80f, .76f, .66f}, M_PLAIN, .12f), m.ball({0, 0, 0}, {.0125f, .0125f, .0125f}, 12, 9);
      m.st = S(vec3{.55f, .42f, .08f}, M_PLAIN, .1f), m.ball({.0065f, 0, 0}, {.0068f, .0066f, .0066f}, 9, 6);
      m.st = S(vec3{.01f, .01f, .01f}, M_PLAIN, .1f), m.ball({.0095f, 0, 0}, {.0042f, .0034f, .0034f}, 8, 5);
      m.st = raw, m.cyl({-.010f, 0, 0}, {-.045f, -.008f, .006f}, .0042f, .0022f, 6);
    }
    if (k == ZM_GUT) {
      vec3 a{-.09f, 0, 0};
      for (int i = 0; i < 12; i++) {
        m.st = S(vec3{.46f, .16f, .14f} * r.r(.8f, 1.2f), M_FLESH, .18f, 0, .95f);
        const vec3 b = a + vec3{.016f, .006f * sinf(i * 1.3f), .024f * sinf(i * .95f)};
        m.cyl(a, b, .014f, .014f, 8);
        a = b;
      }
    }
    if (k == ZM_BRAIN)
      for (int i = 0; i < 11; i++) {
        const float a = i * 2.4f, h = (i - 5) * .008f;
        m.st = S(vec3{.50f, .24f, .23f} * r.r(.75f, 1.1f), M_PLAIN, .18f);
        m.ball({.026f * cosf(a), h * .5f, .024f * sinf(a)}, {.022f, .016f, .018f}, 8, 6);
      }
    if (k == ZM_JAW) {
      m.st = raw;
      for (int i = 0; i < 9; i++) {
        const float a = lerpM(-1.9f, 1.9f, i / 8.f);
        m.ball({.045f * cosf(a), -.004f, .042f * sinf(a)}, {.014f, .012f, .014f}, 7, 5);
      }
      m.st = bone;
      for (int i = 0; i < 9; i++) {
        const float a = lerpM(-1.4f, 1.4f, i / 8.f);
        m.box({.045f * cosf(a), .012f, .040f * sinf(a)}, {.003f, .007f, .0035f});
      }
    }
    zmeat[k].upload(e);
  }
}
static ZGib &zgibSlot() {
  int b = 0;
  for (int i = 0; i < ZGIBS; i++) {
    if (!zgib[i].on) {
      b = i;
      break;
    }
    if (zgib[i].t > zgib[b].t) b = i;
  }
  ZGib &g = zgib[b];
  if (g.on) space.remove(g.body);
  g = ZGib();
  g.on = true;
  return g;
}
static vec3 zscatter(float k) { return vec3{rnd.r(-1, 1), rnd.r(-.3f, 1), rnd.r(-1, 1)} * k; }
static void zchunk(int kind, vec3 p, vec3 v, float size) {
  ZGib &g = zgibSlot();
  g.meat = true, g.kind = kind, g.size = size, g.last = p;
  phys::Spec s;
  s.layer = phys::LIMB, s.mass = .5f * size, s.user = U_GIB, s.sub = (int)(&g - zgib), s.friction = .9f, s.bounce = kind == ZM_EYE ? .5f : .12f, s.spinDrag = kind == ZM_EYE ? .3f : 1.5f;
  s.v = v, s.w = zscatter(14);
  static const vec3 H[ZM_N] = {{.045f, .024f, .045f}, {.075f, .015f, .016f}, {.10f, .025f, .055f}, {}, {.09f, .013f, .022f}, {.042f, .025f, .040f}, {.05f, .014f, .045f}};
  g.body = kind == ZM_EYE ? space.ball(.0125f * size, p, s) : space.box(H[kind] * size, p, qnorm({rnd.r(-1, 1), rnd.r(-1, 1), rnd.r(-1, 1), 1}), s);
}
// A piece of him, frozen as he holds it now, becomes a body of its own.
static void zpiece(const Zed &z, unsigned mask, vec3 a, vec3 b, float r, float mass, vec3 v, vec3 w) {
  const ZBody &B = zbody[&z - zed];
  const ZCast &c = zcast[B.cast];
  if (c.state != 2) return;
  ZGib &g = zgibSlot();
  g.cast = B.cast, g.mask = mask, g.size = z.scale;
  const float L = len(b - a);
  const vec3 p = (a + b) * .5f;
  const quat q = L > .01f ? turnTo({0, 1, 0}, (b - a) / L) : quat();
  phys::Spec s;
  s.layer = phys::LIMB, s.mass = mass, s.user = U_GIB, s.sub = (int)(&g - zgib), s.friction = .85f, s.bounce = .15f, s.spinDrag = .6f, s.v = v, s.w = w;
  g.body = space.capsule(r, std::max(.01f, L * .5f - r), p, q, s);
  g.last = p;
  mat4 m[ZB_N];
  zmats(c, z.sk, c.open, z.scale, m);
  const mat4 in = mQuat(qconj(q)) * mTrans(-p);
  for (int k = 0; k < ZB_N; k++) g.rel[k] = in * m[k];
}

void zedGib(Zed &z, Part part, vec3 dir, float power) {
  if (!z.on || part < 0 || part >= ZP_N || z.gone >> part & 1) return;
  if (part == ZP_CHEST || part == ZP_BELLY) {
    zedBurst(z, dir, power);
    return;
  }
  ZBody &B = zbody[&z - zed];
  const vec3 *j = z.sk.j, d = norm(dir + vec3{0, .25f, 0});
  const float s = z.scale, k = clampf(power, .3f, 4);
  const vec3 v = z.v * .5f + d * (2.2f + 2.6f * k) + zscatter(1.2f) + vec3{0, 1.6f, 0};
  unsigned mask = 1u << part | 1u << (ZG_STUMP + part);
  vec3 cut, a, b;
  float r = .05f, mass = 4;
  if (part == ZP_HEAD) {
    cut = j[J_NECK], a = lerpM(j[J_NECK], j[J_HEAD], .8f), b = j[J_HEAD] + norm(j[J_HEAD] - j[J_NECK]) * (.07f * s), r = .085f, mass = 4.5f;
    if (!(B.bare & ZOFF_HELM) && (zcast[B.cast].kind == Z_ARMOR || zcast[B.cast].role == ZR_MASCOT || zcast[B.cast].look.hatT)) {
      zpiece(z, 1u << ZG_HELM, j[J_HEAD] - vec3{0, .02f, 0}, j[J_HEAD] + vec3{0, .02f, 0}, .13f * s, 1.5f, v * 1.2f + vec3{0, 2, 0}, zscatter(12));
      B.bare |= ZOFF_HELM;
    }
    if (power > 1.25f) {  // it bursts
      const vec3 h = j[J_HEAD];
      fxBlood(h, d, 4 + k), fxBlood(h, vec3{0, 1, 0}, 3), fxBlood(h, d + vec3{0, .4f, 0}, 3);
      zchunk(ZM_BRAIN, h, v + zscatter(2), 1.0f * s);
      for (int e = 0; e < 2; e++) zchunk(ZM_EYE, h + zscatter(.05f), v * 1.1f + zscatter(3), s);
      if (!(B.bare & ZOFF_JAW)) zchunk(ZM_JAW, h - vec3{0, .08f, 0}, v * .6f + zscatter(2), s);
      for (int e = 0; e < 4; e++) zchunk(e & 1 ? ZM_BONE : ZM_LUMP, h + zscatter(.06f), v * rnd.r(.4f, 1.1f) + zscatter(3), rnd.r(.4f, .75f) * s);
      z.gone |= 1 << part;
      B.gush = 2.8f, B.gushAt = part;
      fxBlood(cut, {0, 1, 0}, 4);
      return;
    }
    mask |= 1u << (B.bare & ZOFF_JAW ? ZG_NOJAW : ZG_JAW);
  } else {
    const bool leg = part == ZP_LEGL || part == ZP_LEGR, right = part == ZP_ARMR || part == ZP_LEGR;
    const int J = leg ? (right ? J_HIPR : J_HIPL) : right ? J_SHR : J_SHL;
    cut = lerpM(j[J], j[J + 1], leg ? .27f : .28f), a = cut, b = leg ? j[right ? J_SOR : J_SOL] : j[J + 2] + norm(j[J + 2] - j[J + 1]) * (.09f * s), r = leg ? .068f : .046f, mass = leg ? 11 : 4;
    if (part == ZP_ARML && !(B.bare & ZOFF_SHIELD) && zcast[B.cast].kind == Z_ARMOR) mask |= 1u << ZG_SHIELD;
  }
  zpiece(z, mask, a, b, r * s, mass * s * s * s, v, zscatter(9));
  z.gone |= 1 << part;
  B.gush = 2.4f, B.gushAt = part;
  if (z.rag >= 0 && z.rag < RAG_MAX && rag[z.rag].id == z.id)
    for (int i = 0; i < RG_N; i++)
      if (RAG_OF[i] == part && rag[z.rag].part[i]) space.remove(rag[z.rag].part[i]), rag[z.rag].part[i] = 0;
  fxBlood(cut, d, 4), fxBlood(cut, norm(cut - j[J_CHEST]) + vec3{0, .5f, 0}, 3);
  for (int e = 0; e < 2; e++) zchunk(ZM_LUMP, cut, v * rnd.r(.3f, .8f) + zscatter(2), rnd.r(.4f, .7f) * s);
}
static void zrelease(Zed &z) {  // his bodies go
  if (z.body) space.remove(z.body), z.body = 0;
  if (z.rag >= 0 && z.rag < RAG_MAX && rag[z.rag].on && rag[z.rag].id == z.id) {
    for (uint32_t &p : rag[z.rag].part) if (p) space.remove(p), p = 0;
    rag[z.rag].on = false;
  }
  z.rag = -1;
}
void zedBurst(Zed &z, vec3 dir, float power) {
  if (!z.on) return;
  const vec3 *j = z.sk.j, c = lerpM(j[J_PELVIS], j[J_CHEST], .6f), d = norm(dir + vec3{0, .4f, 0});
  const float s = z.scale, k = clampf(power, .4f, 4);
  for (int p : {(int)ZP_HEAD, (int)ZP_ARML, (int)ZP_ARMR, (int)ZP_LEGL, (int)ZP_LEGR})
    if (!(z.gone >> p & 1)) {
      const int J = p == ZP_HEAD ? J_HEAD : p == ZP_ARML ? J_ELL : p == ZP_ARMR ? J_ELR : p == ZP_LEGL ? J_KNL : J_KNR;
      zedGib(z, (Part)p, norm(norm(j[J] - c) + d * .7f + zscatter(.3f)), p == ZP_HEAD ? (rnd.chance(.5f) ? 1.f : 2.f) : k);
    }
  const vec3 v = z.v * .3f + d * (1.5f + 1.8f * k);
  unsigned all = 0;
  for (int p : {(int)ZP_HEAD, (int)ZP_ARML, (int)ZP_ARMR}) all |= 1u << (ZG_STUMP + p);
  zpiece(z, all | 1u << ZP_CHEST | (zbody[&z - zed].bare & ZOFF_PLATE ? 0 : 1u << ZG_PLATE), lerpM(j[J_PELVIS], j[J_CHEST], .8f), j[J_NECK], .13f * s, 20 * s, v + zscatter(1.5f), zscatter(6));
  if (z.kind != Z_BURSTER) zpiece(z, 1u << ZP_BELLY | 1u << (ZG_STUMP + ZP_LEGL) | 1u << (ZG_STUMP + ZP_LEGR), (j[J_HIPL] + j[J_HIPR]) * .5f, lerpM(j[J_PELVIS], j[J_CHEST], .5f), .12f * s, 14 * s, v * .6f + zscatter(1.5f), zscatter(6));
  static const uint8_t K[] = {ZM_GUT, ZM_RIBS, ZM_LUMP, ZM_GUT, ZM_LUMP, ZM_BONE, ZM_LUMP, ZM_GUT, ZM_RIBS, ZM_LUMP};
  for (int i = 0; i < 10; i++) zchunk(K[i], c + zscatter(.12f * s), v * rnd.r(.5f, 1.5f) + zscatter(3.5f) + vec3{0, 1.5f, 0}, rnd.r(.8f, 1.3f) * s);
  for (int i = 0; i < 4; i++) fxBlood(c + zscatter(.2f), norm(d + zscatter(.9f)), 5);
  zrelease(z);
  z.on = false;
}

static void zarmour(Zed &z, vec3 d) {  // what no longer protects him comes off in pieces; hats go flying too
  ZBody &B = zbody[&z - zed];
  const ZCast &c = zcast[B.cast];
  const vec3 v = d * 2.5f + zscatter(1.5f) + vec3{0, 2.2f, 0}, *j = z.sk.j;
  const bool riot = c.kind == Z_ARMOR;
  if (!(B.bare & ZOFF_HELM) && !(z.gone & 1) && (riot ? !(z.plate >> ZP_HEAD & 1) : !(z.plate >> ZP_HEAD & 1) && z.cut[ZP_HEAD] > .25f)) {
    B.bare |= ZOFF_HELM;
    if (riot || c.role == ZR_MASCOT || c.look.hatT) zpiece(z, 1u << ZG_HELM, j[J_HEAD] + vec3{0, .02f, 0}, j[J_HEAD] + vec3{0, .10f, 0}, (riot || c.role == ZR_MASCOT ? .12f : .085f) * z.scale, 1.5f, v * 1.3f, zscatter(12));
  }
  if (!riot) return;
  if (!(B.bare & ZOFF_SHIELD) && !(z.gone >> ZP_ARML & 1) && (z.cut[ZP_ARML] > .3f || !(z.plate >> ZP_CHEST & 1))) {
    B.bare |= ZOFF_SHIELD;
    zpiece(z, 1u << ZG_SHIELD, j[J_ELL] - vec3{0, .25f, 0}, j[J_ELL] + vec3{0, .25f, 0}, .06f, 3, v, zscatter(7));
  }
  if (!(B.bare & ZOFF_PLATE) && !(z.plate >> ZP_CHEST & 1) && z.cut[ZP_CHEST] > .05f) {
    B.bare |= ZOFF_PLATE;
    zpiece(z, 1u << ZG_PLATE, j[J_CHEST] - vec3{0, .1f, 0}, j[J_CHEST] + vec3{0, .1f, 0}, .12f, 4, v, zscatter(7));
  }
}
void zedWound(Zed &z, vec3 p, vec3 dir, float dmg, int arm) {
  if (!z.on) return;
  ZBody &B = zbody[&z - zed];
  ZCast &c = zcast[B.cast];
  const vec3 d = norm(dir);
  const quat back = qaxis({0, 1, 0}, z.yaw);
  {  // the body gives way: round the axis across the blow
    const vec3 l = qrot(back, d);
    const float hi = sat((p.y - z.p.y) / z.scale - .6f), k = clampf(dmg / 22, .3f, 3.f) * (z.kind == Z_BRUTE || z.kind == Z_BOSS ? .3f : 1) * (.5f + hi);
    B.hitV += cross(vec3{0, 1, 0}, l) * (2.6f * k) + vec3{0, l.z * (p.x - z.p.x > 0 ? 1.f : -1.f) * 1.5f * k, 0};
  }
  if (c.state != 2) return;
  mat4 m[ZB_N];
  zmats(c, z.sk, c.open, z.scale, m);
  mat4 in[ZB_N];
  for (int b = 0; b < ZB_N; b++) in[b] = mInv(m[b]);
  // the corner of his skin the blow meets first
  const ZHide &h = c.lod[1];
  const unsigned mask = zmask(z, B);
  int best = -1;
  float bd = 1e9f;
  vec3 lp[ZB_N], ld[ZB_N];
  for (int b = 0; b < ZB_N; b++) lp[b] = xform(in[b], p), ld[b] = norm(xdir(in[b], d));
  for (size_t i = 0; i < h.v.size(); i++) {
    const ZBind &w = h.w[i];
    if (w.part >= ZP_N || z.gone >> w.part & 1) continue;
    const vec3 e = h.v[i].p - lp[w.a];
    const float t = dot(e, ld[w.a]);
    if (dot(h.v[i].n, ld[w.a]) > .1f || t > .5f) continue;
    const float q = len2(e - ld[w.a] * t) + .02f * t * std::max(0.f, t) + .0004f * (t + .2f);
    if (q < bd) bd = q, best = (int)i;
  }
  (void)mask;
  if (best < 0) return;
  const Vtx &x = h.v[best];
  ZWound &w = B.w[B.nw % ZWOUNDS];
  B.nw++;
  w = {h.w[best].a, x.p, x.n, clampf(.011f + .0011f * dmg, .014f, .05f) * (arm == AR_BAT ? 1.5f : 1)};
  const float R = w.r * 3.2f + .02f;
  for (int q = 0; q < 3; q++) {
    const ZHide &H = c.lod[q];
    if (B.paint[q].size() > 6000) continue;
    for (size_t i = 0; i < H.v.size(); i++) {
      vec3 e = H.v[i].p - w.p;
      if (e.y < 0) e.y *= .45f;
      const float l = dot(e, e);
      if (l < R * R) B.paint[q].push_back({(uint32_t)i, sat(1.25f - 1.2f * sqrtf(l) / R)});
    }
  }
  // armour comes off in pieces, and jaws drop
  const vec3 v = d * 2.5f + zscatter(1.5f) + vec3{0, 2.2f, 0}, *j = z.sk.j;
  const int part = h.w[best].part;
  zarmour(z, d);
  if (part == ZP_HEAD && !(B.bare & ZOFF_JAW) && !(z.gone & 1) && z.cut[ZP_HEAD] > .45f && rnd.chance(.45f)) {
    B.bare |= ZOFF_JAW;
    zchunk(ZM_JAW, j[J_HEAD] - vec3{0, .07f, 0}, v, z.scale);
    fxBlood(j[J_HEAD] - vec3{0, .07f, 0}, d, 2);
  }
}

static void zsettle(Zed &z) {  // he has come to rest: his slot and his bodies are free again
  ZBody &B = zbody[&z - zed];
  const ZCast &c = zcast[B.cast];
  if (c.state == 2) {
    int o = 0;
    for (int i = 0; i < 24; i++) {
      if (!zcorpse[i].on) {
        o = i;
        break;
      }
      if (zcorpse[i].t > zcorpse[o].t) o = i;
    }
    ZCorpse &k = zcorpse[o];
    k.on = true, k.made = false, k.cast = B.cast, k.mask = zmask(z, B), k.t = k.sink = 0, k.scale = z.scale, k.p = z.sk.j[J_PELVIS];
    zmats(c, z.sk, c.open + .25f, z.scale, k.m);
    k.paint = B.paint[1];
  }
  zrelease(z);
  z.on = false;
}
void zedTick(float dt) {
  zbeats++;
  for (const phys::Knock &k : space.knocks()) {  // what lands leaves blood
    const bool a = k.userA == U_GIB, b = k.userB == U_GIB;
    if ((!a && !b) || k.speed < 1.4f) continue;
    const int i = a ? k.subA : k.subB;
    if (i < 0 || i >= ZGIBS || !zgib[i].on || zgib[i].drip > 0) continue;
    ZGib &g = zgib[i];
    g.drip = .12f;
    if (g.t > 6) continue;
    fxDecal(DC_BLOOD, k.p, a ? k.n : -k.n, (g.meat ? .10f : .24f) * rnd.r(.7f, 1.5f) * sat(.4f + k.speed * .12f));
    if (k.speed > 3) fxBlood(k.p, a ? k.n : -k.n, .5f);
  }
  for (ZGib &g : zgib) {
    if (!g.on) continue;
    g.t += dt, g.drip -= dt;
    if (!space.has(g.body)) {
      g.on = false;
      continue;
    }
    if (g.t < 1.6f && g.kind != ZM_EYE && (int)(g.t * 14) != (int)((g.t - dt) * 14)) {
      const phys::Body b = space.get(g.body);
      if (len(b.v) > 2.2f && !(g.mask >> ZG_HELM & 1) && !(g.mask >> ZG_PLATE & 1 && !(g.mask >> ZP_CHEST & 1))) fxBlood(b.p, b.v * -.2f + vec3{0, .3f, 0}, g.meat ? .16f : .34f);
    }
    if (g.t > 45 || space.get(g.body).p.y < -12) space.remove(g.body), g.on = false;
  }
  int n = 0;
  for (ZCorpse &k : zcorpse) n += k.on;
  for (ZCorpse &k : zcorpse) {
    if (!k.on) continue;
    k.t += dt;
    if (k.sink > 0 || k.t > 80 || (n > 20 && k.t > 25)) k.sink += dt * .12f;
    if (trainState() == TR_COMING && k.p.y < -.3f && k.p.z > EDGE_Z && k.p.z < MID_Z && fabsf(k.p.x) < 45) {
      k.on = false;
      fxBlood(k.p, {1, .4f, 0}, 5);
    }
    if (k.sink > .6f) k.on = false;
  }
}
static void zedClear() {  // a new station
  for (ZGib &g : zgib) g.on = false;
  for (ZCorpse &k : zcorpse) k.on = false;
  for (Rag &g : rag) g = Rag();
}
static void zbuild(ZTask &t, const mat4 *m, GpuMesh &to) {  // a mesh of its own, with only the corners it needs
  static std::vector<GVtx> all;
  static Mesh few;
  static std::vector<uint32_t> at;
  memcpy(t.m, m, sizeof t.m);
  all.resize(t.h->v.size());
  t.v = all.data();
  t.bend();
  few.clear();
  at.assign(all.size(), ~0u);
  auto unit = [](uint32_t q) { return (float)((int)(q << 22) >> 22) * (1 / 511.f); };
  for (int g = 0; g < ZG_N; g++)
    if (t.mask >> g & 1)
      for (int k = t.h->first[g]; k < t.h->first[g + 1]; k++) {
        const uint32_t i = t.h->i[k];
        if (at[i] == ~0u) {
          const GVtx &a = all[i];
          Vtx x;
          x.p = a.p, x.n = norm(vec3{unit(a.n), unit(a.n >> 10), unit(a.n >> 20)}), x.uv = a.uv;
          memcpy(x.c, a.c, 4), memcpy(x.m, a.m, 4);
          at[i] = (uint32_t)few.v.size(), few.v.push_back(x);
        }
        few.i.push_back(at[i]);
      }
  to.upload(few);
}
static float zdrawMs = 0;
void zedDraw(MB &b, const View &v, float mix) {
  const auto t0 = std::chrono::steady_clock::now();
  static int beat = -1, place = -1;
  zcrew().join();  // if nobody asked for the last picture
  zbakery();
  zmeatMake();
  if (const int at = run.station * 1000 + run.stop + (int)(run.seed % 97) * 100000; at != place) place = at, zedClear();
  if (beat == zbeats) zedTick(1 / 60.f);
  beat = zbeats;
  ZCrew &crew = zcrew();
  const Cull &cu = gActorView.view;
  const float finer = R.lite ? 5 : 11;  // a slow machine gets the middle size only at arm's length and the finest not at all
  int close_[2] = {-1, -1};  // only the two who are in his face get every hair
  for (int i = 0; i < ZMAX; i++) {
    if (!zed[i].on) continue;
    auto far_ = [&](int k) { return k < 0 ? 3.4f / std::max(.2f, gLensZoom) : len(zed[k].sk.j[J_HEAD] - v.eye); };
    const float d = far_(i);
    if (d < far_(close_[0])) close_[1] = close_[0], close_[0] = i;
    else if (d < far_(close_[1])) close_[1] = i;
  }
  auto seen = [&](vec3 p, float r) {
    for (int i = 0; i < cu.n; i++)
      if (cu.p[i].x * p.x + cu.p[i].y * p.y + cu.p[i].z * p.z + cu.p[i].w < -r) return false;
    return true;
  };
  for (int i = 0; i < ZMAX; i++) {
    Zed &z = zed[i];
    if (!z.on) continue;
    ZBody &B = zbody[i];
    if (zcast[B.cast].state != 2) {
      if (gFacesNow) zbakery().wait(B.cast);
      else {  // take somebody of his kind who is ready
        int k = 0;
        while (k < ZCAST && (zcast[k].state != 2 || zcast[k].kind != z.kind)) k++;
        if (k == ZCAST) continue;
        B.cast = k;
        for (auto &q : B.paint) q.clear();
        B.nw = 0;
      }
    }
    ZCast &c = zcast[B.cast];
    Skel s;
    for (int k = 0; k < J_N; k++) s.j[k] = lerpM(z.was.j[k], z.sk.j[k], mix);
    const vec3 mid = s.j[J_CHEST];
    if (!seen(mid, 1.6f * z.scale)) continue;
    const float d = len(mid - v.eye), tm = gTime + i * 1.7f;
    ZTask &t = crew.task[crew.n++];
    const int q = !R.lite && (i == close_[0] || i == close_[1]) ? 0 : d * gLensZoom < finer ? 1 : 2;
    t.h = &c.lod[q];
    t.slot = i, t.id = z.id, t.cast = B.cast, t.lod = q;
    t.paint = B.paint[q].empty() ? nullptr : &B.paint[q];
    t.mask = zmask(z, B);
    const float bite = z.act == Zed::BITE ? .35f + .35f * sinf(tm * 24) : z.act == Zed::YELL || z.act == Zed::SPIT ? .5f : z.act == Zed::SWIPE ? .3f : .06f * sinf(tm * 2.1f) + .05f * sinf(tm * 5.3f);
    zmats(c, s, clampf(c.open + bite, .02f, .8f), z.scale, t.m);
// The Broker's contaminated repo detail. Use the actual articulated plates
    // and helmet masks so each insignia is lost with its own piece of armour.
    if(LCLine::ride==2 && LCLine::mission==21 && z.kind==Z_ARMOR && d<46){
      MB kit=b;
      const auto gold=S(0xe4b165,M_METAL,.23f,.08f,.75f),inkBlack=S(0x151720,M_METAL,.26f,0,.62f),
                 amber=S(0xffcb70,M_GLOW,.31f,z.dead?.07f:.55f);
      if(t.mask & (1u<<ZG_PLATE)){
        kit.X=t.m[ZB_CHEST]*zmat(c.at[ZB_CHEST]);
        for(float side:{-1.f,1.f}){
          float x=side>0?.156f:-.16f;
          kit.st=inkBlack;kit.roundBox({x,.018f,0},{.007f,.057f,.094f},.005f);
          kit.st=gold;
          for(float edge:{-1.f,1.f}){
            kit.box({x+side*.009f,.018f+.044f*edge,0},{.002f,.003f,.044f});
            kit.cyl({x+side*.009f,-.024f,.034f*edge},{x+side*.009f,.06f,-.034f*edge},.004f,.004f,6);
            kit.box({x+side*.009f,.018f,.072f*edge},{.002f,.022f,.003f});
          }
        }
      }
      if(t.mask & (1u<<ZG_HELM)){
        kit.X=t.m[ZB_HEAD]*zmat(c.at[ZB_HEAD],c.look.fem?.95f:1.f);
        auto visor=[](float a,float y,float off){
          return vec3{(.151f+off)*cosf(a)-.01f,y,(.128f+off)*sinf(a)};
        };
        for(int j=0;j<14;j++){
          float a=-1.33f+j*.19f,e=a+.19f;
          kit.st=inkBlack;
          kit.quad(visor(a,.041f,0),visor(e,.041f,0),visor(e,-.041f,0),visor(a,-.041f,0));
          kit.st=gold;kit.cyl(visor(a,.041f,.001f),visor(e,.041f,.001f),.004f,.004f,5,false);
          if(j!=6 && j!=7){
            kit.st=amber;
            kit.cyl(visor(a,.002f,.002f),visor(e,.002f,.002f),.004f,.004f,6,false);
          }
        }
      }
    }
    const float beat_ = z.fuse >= 0 ? 14.f : 3.2f, pulse = sinf(tm * beat_);
    t.swell = z.kind == Z_BURSTER ? .006f * pulse + .055f * z.swell : z.kind == Z_SPITTER ? .005f * pulse + (z.act == Zed::SPIT ? .022f * sinf(PI * sat(z.actT / std::max(.1f, z.actD))) : 0) : 0;
    t.glow = z.dead ? .25f : 1 + .35f * pulse + 2.5f * z.swell;
    t.eyes = z.dead ? 0 : 1 + .15f * sinf(tm * 7);
    t.char_ = sat(z.burn * .4f);
    if (z.kind == Z_BURSTER && !z.dead && d < 25) R.light(s.j[J_PELVIS] + (s.j[J_CHEST] - s.j[J_PELVIS]) * .4f + norm(flat(s.j[J_LOOK] - s.j[J_HEAD])) * .35f, vec3{1, .55f, .12f} * (.20f * t.glow), 2.6f);
    if (z.act == Zed::BITE && me.grab > 0 && d < 1.4f) R.light(v.eye + norm(s.j[J_HEAD] - v.eye) * .10f + vec3{0, .16f, 0}, vec3{1, .84f, .68f} * .85f, 1.9f);  // his own torch comes back off the face in front of him
    if (z.kind == Z_SPITTER && !z.dead && d < 25) R.light(s.j[J_NECK] + norm(flat(s.j[J_LOOK] - s.j[J_HEAD])) * .2f, vec3{.75f, .95f, .30f} * (.06f * t.glow), 1.8f);
    if (!z.dead && !(z.gone & 1) && d > 3) {  // a glint in each eye that does not get lost in the distance
      const vec3 f = norm(s.j[J_LOOK] - s.j[J_HEAD]), to = norm(v.eye - s.j[J_HEAD]);
      const float k = smooth(-.05f, .5f, dot(f, to)) * smooth(3, 7, d), r = .0042f + d * .00085f;
      if (k > .03f) {
        const vec3 rt = norm(cross(to, {0, 1, 0})), u = cross(rt, to);
        b.st=S(z.kind==Z_SPITTER?0x9cff36:z.kind==Z_BRUTE||z.kind==Z_BOSS?0xff481c:z.kind==Z_BURSTER?0xffae1a:c.seed%3?0xff186a:0x21faff,M_GLOW,.46f,.94f*k);
        for (int e = 0; e < 2; e++) {
          const vec3 p = xform(t.m[ZB_HEAD], c.at[ZB_HEAD].p + qrot(c.at[ZB_HEAD].q, c.eye[e] + vec3{.016f, 0, 0})) + to * (.004f * d);
          b.quad(p - rt * r - u * r * .7f, p + rt * r - u * r * .7f, p + rt * r + u * r * .7f, p - rt * r + u * r * .7f);
        }
      }
    }
    if (d < 9)  // holes that stay where they were made
      for (int k = 0; k < std::min(B.nw, ZWOUNDS); k++) {
        const ZWound &w = B.w[k];
        if (z.gone >> ZB_PART[w.bone] & 1) continue;
        const vec3 p = xform(t.m[w.bone], w.p), n = norm(xdir(t.m[w.bone], w.n)), a = norm(cross(n, fabsf(n.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0})), e = cross(a, n);
        const int m = 9;
        const float r = w.r * z.scale;
        b.st = S(vec3{.020f, .002f, .002f}, M_GORE, .25f, 0, 1);
        const uint32_t c0 = b.vert(p + n * .0015f, n, {0, 0});
        for (int g = 0; g < 3; g++)
          for (int o = 0; o < m; o++) {
            const float an = TAU * o / m, j_ = zhash(k * 31 + i, o + g * 9), rr = r * (g == 0 ? .42f : g == 1 ? .78f : 1.25f) * (.8f + .5f * j_), y = g == 1 ? .0065f : .0025f;
            b.st = S(g == 0 ? vec3{.05f, .004f, .004f} : g == 1 ? vec3{.42f, .05f, .04f} : vec3{.16f, .010f, .008f}, M_GORE, .2f, 0, 1);
            b.vert(p + (a * cosf(an) + e * sinf(an)) * rr + n * (g == 2 ? -.004f : y), norm(n + (a * cosf(an) + e * sinf(an)) * (g == 1 ? -.5f : .6f)), {an * r, r});
          }
        for (int o = 0; o < m; o++) {
          const uint32_t x = c0 + 1 + o, y = c0 + 1 + (o + 1) % m;
          b.tri(c0, x, y), b.tri(c0, y, x);
          for (int g = 0; g < 2; g++) b.tri(x + g * m, x + g * m + m, y + g * m), b.tri(y + g * m, x + g * m + m, y + g * m + m), b.tri(x + g * m, y + g * m, x + g * m + m), b.tri(y + g * m, y + g * m + m, x + g * m + m);
        }
      }
  }
  crew.start();
  int build = 6;  // no more than so many a picture; the rest come a moment later
  for (ZGib &g : zgib) {
    if (!g.on) continue;
    const phys::Body o = space.get(g.body, mix);
    if (!seen(o.p, 1)) continue;
    const mat4 X = mTrans(o.p) * mQuat(o.q);
    if (g.meat) {
      R.inst(&zmeat[g.kind], X * mScale(g.size));
      continue;
    }
    GpuMesh &mesh = zgibMesh[&g - zgib];
    if (!g.made && --build < 0) continue;
    if (!g.made) {
      ZTask t;
      t.h = &zcast[g.cast].lod[1], t.mask = g.mask, t.glow = .2f, t.eyes = 0;
      zbuild(t, g.rel, mesh);
      g.made = true;
    }
    R.inst(&mesh, X);
  }
  for (ZCorpse &k : zcorpse) {
    if (!k.on) continue;
    if (!k.made) {
      ZTask t;
      t.h = &zcast[k.cast].lod[1], t.paint = &k.paint, t.mask = k.mask, t.glow = .12f, t.eyes = 0;
      zbuild(t, k.m, k.mesh);
      k.made = true;
    }
    R.inst(&k.mesh, mTrans({0, -k.sink, 0}));
  }
  zdrawMs = lerpM(zdrawMs, std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count(), .05f);
}
}  // namespace under
