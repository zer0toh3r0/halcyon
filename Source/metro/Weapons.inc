// ---- his hands, and what they hold ---------------------------------------------
// Everything here lives in the frame of the eye: x ahead, y up, z to the right, metres. A gun has its origin in the middle of its grip. The lot is drawn right
// at the eye, scaled down towards it, so that a barrel two feet long never sinks into a wall he stands at.
namespace under {
struct Pose {
  vec3 p;
  quat q;
};
static Pose operator*(const Pose &a, const Pose &b) { return {a.p + qrot(a.q, b.p), qmul(a.q, b.q)}; }
static vec3 operator*(const Pose &a, vec3 v) { return a.p + qrot(a.q, v); }
static mat4 matOf(const Pose &a) { return mTrans(a.p) * mQuat(a.q); }
static Pose mixPose(const Pose &a, const Pose &b, float k) { return {lerpM(a.p, b.p, k), qlerp(a.q, b.q, k)}; }
static quat turned(vec3 r) {  // degrees: x muzzle up, y muzzle to the right, z top to the right
  const float k = PI / 180;
  return qmul(qaxis({0, 1, 0}, -r.y * k), qmul(qaxis({0, 0, 1}, r.x * k), qaxis({1, 0, 0}, r.z * k)));
}
static const quat TOOL_Q = qaxis({1, 0, 0}, -PI / 2);  // struct Arms builds with y to the left and z up

// ---- shapes ----
// A flat shape cut from plate: outline o in the x, y plane, from z0 to z1, its edges broken by a bevel e.
static void slab(MB &b, std::vector<vec2> o, float z0, float z1, float e) {
  const int n = (int)o.size();
  float area = 0;
  for (int i = 0; i < n; i++) area += o[i].x * o[(i + 1) % n].y - o[(i + 1) % n].x * o[i].y;
  if (area < 0) std::reverse(o.begin(), o.end());
  std::vector<vec2> in(n), en(n);
  for (int i = 0; i < n; i++) {
    const vec2 d = norm(o[(i + 1) % n] - o[i]);
    en[i] = {d.y, -d.x};  // the way out of edge i
  }
  for (int i = 0; i < n; i++) {
    const vec2 a = en[(i + n - 1) % n], c = en[i], m = norm(a + c);
    in[i] = o[i] - m * (e / std::max(.4f, dot(m, c)));
  }
  // cut the face into triangles, ear by ear
  std::vector<int> id(n), tr;
  for (int i = 0; i < n; i++) id[i] = i;
  auto cr = [&](int a, int c, int d) { return (in[c].x - in[a].x) * (in[d].y - in[a].y) - (in[c].y - in[a].y) * (in[d].x - in[a].x); };
  for (int guard = 0; id.size() > 2 && guard < 4000; guard++) {
    bool cutOne = false;
    const int k = (int)id.size();
    for (int i = 0; i < k && !cutOne; i++) {
      const int a = id[(i + k - 1) % k], c = id[i], d = id[(i + 1) % k];
      if (cr(a, c, d) <= 0) continue;
      bool ear = true;
      for (int q : id)
        if (q != a && q != c && q != d && cr(a, c, q) >= 0 && cr(c, d, q) >= 0 && cr(d, a, q) >= 0) ear = false;
      if (!ear) continue;
      tr.insert(tr.end(), {a, c, d});
      id.erase(id.begin() + i);
      cutOne = true;
    }
    if (!cutOne) id.erase(id.begin());
  }
  for (int s = 0; s < 2; s++) {
    const uint32_t k = (uint32_t)b.out->v.size();
    for (vec2 p : in) b.vert({p.x, p.y, s ? z1 : z0}, {0, 0, s ? 1.f : -1.f}, p);
    for (size_t i = 0; i < tr.size(); i += 3) s ? b.tri(k + tr[i], k + tr[i + 1], k + tr[i + 2]) : b.tri(k + tr[i], k + tr[i + 2], k + tr[i + 1]);
  }
  float run_ = 0;
  for (int i = 0; i < n; i++) {
    const int j = (i + 1) % n, h = (i + n - 1) % n;
    const vec2 na = dot(en[h], en[i]) > .72f ? norm(en[h] + en[i]) : en[i], nb = dot(en[j], en[i]) > .72f ? norm(en[j] + en[i]) : en[i];
    const float l = len(o[j] - o[i]);
    auto strip = [&](vec2 a, vec2 c, float za, vec2 a2, vec2 c2, float zb, float nz) {
      const uint32_t k = b.vert({a.x, a.y, za}, {na.x, na.y, nz}, {run_, za});
      b.vert({c.x, c.y, za}, {nb.x, nb.y, nz}, {run_ + l, za});
      b.vert({c2.x, c2.y, zb}, {nb.x, nb.y, nz}, {run_ + l, zb});
      b.vert({a2.x, a2.y, zb}, {na.x, na.y, nz}, {run_, zb});
      b.tri(k, k + 2, k + 1);
      b.tri(k, k + 3, k + 2);
    };
    auto rev = [&](vec2 a, vec2 c, float za, vec2 a2, vec2 c2, float zb, float nz) { strip(a2, c2, zb, a, c, za, nz); };
    rev(o[i], o[j], z0 + e, o[i], o[j], z1 - e, 0);
    rev(o[i], o[j], z1 - e, in[i], in[j], z1, 1);
    rev(in[i], in[j], z0, o[i], o[j], z0 + e, -1);
    run_ += l;
  }
}
// The same cut across the gun: a cross-section (left, up) drawn out from x0 to x1.
static void bar(MB &b, const std::vector<vec2> &o, float x0, float x1, float e) {
  const mat4 keep = b.X;
  b.X = keep * mQuat(qaxis({0, 1, 0}, PI / 2));
  slab(b, o, x0, x1, e);
  b.X = keep;
}
static void strap(MB &b, const std::vector<vec2> &p, float t, float hz, float e) {  // a bent strip of metal along p, t thick
  std::vector<vec2> o;
  const int n = (int)p.size();
  for (int s = 0; s < 2; s++)
    for (int k = 0; k < n; k++) {
      const int i = s ? n - 1 - k : k;
      const vec2 d = norm(p[std::min(i + 1, n - 1)] - p[std::max(i - 1, 0)]);
      o.push_back(p[i] + vec2{d.y, -d.x} * (s ? -t * .5f : t * .5f));
    }
  slab(b, o, -hz, hz, e);
}
static std::vector<vec2> oct(float w, float lo, float hi, float c) {  // a box with its corners cut, as a cross-section
  return {{-w + c, lo}, {w - c, lo}, {w, lo + c}, {w, hi - c}, {w - c, hi}, {-w + c, hi}, {-w, hi - c}, {-w, lo + c}};
}
static void screw(MB &b, vec3 p, float r, int side, float a) {  // a slotted head on the flank
  b.st = S(0xa4a8aa, M_METAL, .25f, 0, .9f);
  b.cyl(p, p + vec3{0, 0, side * .0011f}, r, r * .85f, 12);
  b.st = S(0x15161a, M_PLAIN, .8f);
  const mat4 keep = b.X;
  b.X = keep * mTrans(p + vec3{0, 0, side * .00115f}) * mQuat(qaxis({0, 0, 1}, a));
  b.box({0, 0, 0}, {r * .8f, r * .14f, .0001f});
  b.X = keep;
}
static void label(MB &b, vec3 m, float hx, float hy, int side, vec4 uv, vec3 tint = {1, 1, 1}) {  // lettering on the right (1) or left (-1) flank
  b.st = S(tint, M_SIGN, .5f);
  const vec3 x{side * hx, 0, 0}, y{0, hy, 0};
  b.quadUV(m - x - y, m + x - y, m + x + y, m - x + y, uv);
}

// ---- lettering ----
static vec4 tgSergeant, tgProp, tgMinute, tgRustline, tgShell, tgSlugger, tgSayAh, tgDial, tgVolt, tgRailTag, tgCoin, tgExpired;
void gunsPaint() {
  auto plate = [](int w, int h, const std::function<void(Paint &)> &f) { return gAtlas.add(w, h, f); };
  tgSergeant = plate(256, 40, [](Paint &p) {
    p.text("SERGEANT 9", F_COND, 28, 4, 24, 0xc9ccd0, 160, -1);
    p.text("CAL 9 MM  *  RUSTLINE HCA", F_HELV, 9, 4, 6, 0xa9acb0, 200, -1);
    p.text("NR 0417", F_HELV, 15, 252, 24, 0xc9ccd0, 70, 1);
  });
  tgProp = plate(160, 56, [](Paint &p) {
    p.all(0xe9e4d2);
    p.fill(0xb3261e, 0, 40, 160, 16);
    p.text("LOST & FOUND", F_COND, 14, 80, 48, 0xf6f0e0, 150);
    p.text("RIFLE, QTY 1. NO CALLS.", F_HELV, 10, 80, 28, 0x24231f, 150);
    p.text("claim by 12/31/98", F_MARK, 12, 80, 12, 0x27408c, 150);
  });
  tgMinute = plate(256, 48, [](Paint &p) {
    p.text("MINUTEMAN M9-S", F_COND, 26, 4, 34, 0xb9bdc0, 230, -1);
    p.text("9 MM  *  34 REASONS PER MAGAZINE", F_HELV, 11, 4, 13, 0x9da1a4, 240, -1);
  });
  tgRustline = plate(320, 56, [](Paint &p) {
    p.text("RUSTLINE ARMS CO.", F_ROCK, 26, 6, 38, 0xc4c0b2, 300, -1);
    p.text("12 GA  2 3/4 IN  *  MODEL 5  \"THE NEIGHBOR\"", F_HELV, 11, 6, 13, 0xaaa699, 306, -1);
  });
  tgShell = plate(128, 64, [](Paint &p) {
    p.text("12", F_IMPACT, 44, 34, 32, 0xf0d060, 60);
    p.text("00 BUCK", F_COND, 17, 92, 42, 0xf4ead0, 64);
    p.text("LOUD", F_COND, 17, 92, 20, 0xf4ead0, 64);
  });
  tgSlugger = plate(320, 90, [](Paint &p) {
    p.text("YONKERS SLUGGER", F_ROCK, 31, 160, 56, 0x2c1408, 300);
    p.text("OFFICIAL SOFTBALL & OTHER PURPOSES", F_HELV, 11, 160, 28, 0x2c1408, 290);
    p.ring(0x2c1408, 160, 45, 1, 1);
  });
  tgSayAh = plate(200, 60, [](Paint &p) { p.text("TICKETS PLEASE", F_MARK, 25, 100, 30, 0x111114, 190, 0, 0, 0, .03f); });
  tgDial = plate(200, 200, [](Paint &p) {
    p.disc(0xe8e2cc, 100, 100, 99);
    p.ring(0x24231f, 100, 100, 95, 3);
    for (int i = 0; i <= 12; i++) {
      const float a = PI * (1 - i / 12.f), r0 = i % 3 ? 76.f : 68.f;
      p.line(i > 9 ? 0xb3261e : 0x24231f, 100 + cosf(a) * r0, 86 + sinf(a) * r0, 100 + cosf(a) * 86, 86 + sinf(a) * 86, i % 3 ? 2.5f : 5);
    }
    p.text("MINUTES", F_COND, 15, 100, 126, 0x24231f, 90);
    p.text("TO LIVE", F_COND, 15, 100, 111, 0xb3261e, 90);
    p.fill(0x24231f, 30, 26, 140, 34);
    p.text("25c = 4 ZAPS", F_COND, 20, 100, 43, 0xf0d060, 130);
  });
  tgVolt = plate(128, 96, [](Paint &p) {
    p.all(0xf2c21c);
    p.frame(0x17181a, 4, 4);
    p.poly(0x17181a, {{34, 86}, {16, 44}, {28, 44}, {20, 12}, {46, 54}, {33, 54}, {44, 86}});
    p.text("DANGER", F_COND, 19, 85, 70, 0x17181a, 72);
    p.text("600", F_IMPACT, 30, 85, 43, 0xb3261e, 72);
    p.text("VOLTS", F_COND, 16, 85, 19, 0x17181a, 72);
  });
  tgRailTag = plate(256, 40, [](Paint &p) {
    p.text("DO NOT TOUCH", F_IMPACT, 27, 6, 22, 0xe9e2c4, 170, -1);
    p.text("(unless)", F_MARK, 20, 180, 20, 0xf0d060, 74, -1);
  });
  tgCoin = plate(72, 72, [](Paint &p) {
    p.disc(0xb9bcbe, 36, 36, 35);
    p.ring(0x7d8184, 36, 36, 31, 2);
    p.disc(0x94989b, 36, 38, 14, 18);
    p.disc(0xaeb2b5, 39, 42, 9, 12);
    p.text("LIBERTY", F_COPPER, 9, 36, 62, 0x65696c, 40);
  });
  tgExpired = plate(128, 40, [](Paint &p) {
    p.all(0xc8231c);
    p.text("EXPIRED", F_COND, 26, 64, 20, 0xfdf4e0, 116);
  });
}

// ---- hands ----
// Grips are poses of the same sculpture as the hands of everybody up in the city, laid round a thing: hold is the middle of what the fist closes on.
enum { HD_TRIGGER, HD_FIST, HD_CUP, HD_PINCH, HD_N };
static vec3 holdOf(int g) { return g == HD_TRIGGER ? vec3{.079f, -.0275f, .002f} : g == HD_FIST ? vec3{.073f, -.0300f, 0} : g == HD_CUP ? vec3{.080f, -.0365f, 0} : vec3{.112f, -.034f, .010f}; }
static HandSculpt handPose(int g) {
  HandSculpt h(1);
  h.bone.clear();
  struct Curl {
    float a, b, c;
  };
  static const Curl CU[HD_N][4] = {{{.20f, .42f, .30f}, {.52f, 1.18f, 1.10f}, {.56f, 1.22f, 1.10f}, {.62f, 1.22f, 1.05f}},
                                   {{1.00f, 1.22f, .58f}, {1.02f, 1.24f, .60f}, {1.04f, 1.24f, .60f}, {1.06f, 1.22f, .58f}},
                                   {{.62f, .95f, .72f}, {.64f, 1.00f, .74f}, {.67f, 1.00f, .74f}, {.72f, .98f, .70f}},
                                   {{.40f, .62f, .34f}, {.46f, .70f, .36f}, {.62f, .95f, .50f}, {.80f, 1.10f, .60f}}};
  static const vec3 TH[HD_N][3] = {{{.42f, -.78f, .46f}, {.80f, -.58f, .10f}, {.97f, -.22f, .02f}},
                                   {{.60f, -.66f, .46f}, {.72f, -.66f, -.14f}, {.70f, -.52f, -.44f}},
                                   {{.62f, -.62f, .50f}, {.80f, -.58f, .12f}, {.88f, -.40f, -.10f}},
                                   {{.74f, -.50f, .46f}, {.86f, -.50f, .02f}, {.92f, -.34f, -.12f}}};
  for (int i = 0; i < 4; i++) {
    static const float Ln[] = {.070f, .078f, .072f, .057f}, R0[] = {.0094f, .0097f, .0092f, .0080f}, part[] = {.46f, .29f, .25f};
    const float z = .0300f - .0198f * i, r = R0[i];
    const vec3 knuckle{.082f - .0022f * fabsf(i - 1.f) * (i > 1 ? 2.2f : 1), .0010f - .0012f * fabsf(i - 1.2f), z};
    h.bone.push_back({{.004f, .0005f, z * .42f}, knuckle, .0128f, .0112f, 0});
    h.bone.push_back({knuckle + vec3{-.002f, .0036f, 0}, knuckle + vec3{.003f, .0030f, 0}, .0090f, .0086f, 0});
    h.bone.push_back({{.010f, .0070f, z * .42f}, knuckle + vec3{-.006f, .0070f, 0}, .0050f, .0046f, 0});
    float A = CU[g][i].a;
    vec3 c = knuckle;
    for (int k = 0; k < 3; k++) {
      const vec3 d = norm(vec3{cosf(A), -sinf(A), (1.5f - i) * (g == HD_PINCH ? .02f : -.02f) + (g == HD_TRIGGER && !i ? .06f : 0)}), e = c + d * (Ln[i] * part[k] * (k == 0 ? 1.10f : 1));
      const float ra = r * (k == 0 ? 1.06f : k == 1 ? .98f : .92f), rb = r * (k == 0 ? .96f : k == 1 ? .91f : .80f);
      h.bone.push_back({c, e, ra, rb, i + 1});
      if (k == 2) {
        const vec3 n = norm(vec3{sinf(A), cosf(A), 0});
        h.nail[i] = lerpM(c, e, .80f) + n * (rb * 1.02f), h.nailD[i] = d, h.nailN[i] = n, h.nailR[i] = r * .80f;
      }
      c = e;
      A += k ? CU[g][i].c : CU[g][i].b;
    }
  }
  const vec3 t0{.014f, -.007f, .017f}, d0 = norm(TH[g][0]), t1 = t0 + d0 * .038f, d1 = norm(TH[g][1]), t2 = t1 + d1 * .031f, d2 = norm(TH[g][2]), t3 = t2 + d2 * .021f;
  h.bone.push_back({t0, t1, .0150f, .0118f, 0});
  h.bone.push_back({t1, t2, .0108f, .0098f, 5});
  h.bone.push_back({t2, t3, .0104f, .0084f, 5});
  const vec3 side = norm(cross(d2, vec3{0, 1, 0})), n = norm(cross(side, d2) + side * .55f);
  h.nail[4] = lerpM(t2, t3, .72f) + n * .0090f, h.nailD[4] = d2, h.nailN[4] = n, h.nailR[4] = .0084f;
  h.bone.push_back({{.010f, -.0050f, -.0140f}, {.060f, -.0050f, -.0270f}, .0135f, .0108f, 0});
  h.bone.push_back({{.030f, -.0020f, .0060f}, {.066f, -.0010f, .0120f}, .0120f, .0120f, 0});
  h.bone.push_back({{.030f, -.0020f, -.0100f}, {.066f, -.0010f, -.0120f}, .0120f, .0120f, 0});
  return h;
}
static Pose seat(int g, vec3 at, vec3 fingers, vec3 back) {  // where the wrist is when a hand holds what lies at at
  const quat q = qbasis(fingers, back);
  return {at - qrot(q, holdOf(g)), q};
}
// The forearm behind a wrist at the origin, the elbow towards -x. long_: a sleeve down to the hand, else rolled up over the elbow.
static void foreArm(MB &b, bool long_, vec3 skin, vec3 cloth, bool left) {
  const int N = long_ ? 40 : 14;
  b.st = S(cloth, M_CLOTH, .92f, 0, 1);  // what the rings do not say: no shine, no glow, a fine knit
  if (!long_) {
    Ring g[14];
    static const float X[] = {.012f, 0, -.012f, -.03f, -.05f, -.08f, -.11f, -.14f, -.17f, -.20f, -.23f, -.26f, -.29f, -.32f},
                       W[] = {.0245f, .0262f, .0268f, .0275f, .029f, .033f, .037f, .0405f, .043f, .0445f, .045f, .0445f, .044f, .043f},
                       T[] = {.0165f, .0182f, .0190f, .0200f, .022f, .026f, .031f, .0350f, .038f, .0400f, .0415f, .042f, .042f, .042f};
    for (int i = 0; i < 14; i++) g[i] = {{X[i], -.001f * i * .3f, 0}, {0, 0, W[i]}, {0, T[i], 0}, skin * (1 - .06f * (i & 1)), M_SKIN, .55f};
    b.loft(g, 14, 22);
    Ring up[7];  // the rolled sleeve and what goes on to the shoulder: a long look at a gun turns the elbow into the picture
    static const float UX[] = {-.286f, -.290f, -.306f, -.322f, -.334f, -.50f, -.72f}, UW[] = {.0450f, .0515f, .0535f, .0530f, .0505f, .056f, .064f};
    for (int i = 0; i < 7; i++) up[i] = {{UX[i], -.004f, 0}, {0, 0, UW[i]}, {0, UW[i] * .95f, 0}, cloth * (i < 4 ? .85f : 1.f), M_CLOTH, .92f};
    b.loft(up, 7, 22);
  } else {
    std::vector<Ring> g;
    Rng r(left ? 5 : 9);
    for (int i = 0; i < N; i++) {
      const float u = i / (N - 1.f), x = .010f - .444f * u, cuff = u < .075f ? 1.f : 0.f;
      const float fold = cuff ? .0008f * sinf(i * 2.6f) : .0014f * sinf(u * 34 + sinf(u * 13) * 1.6f) * (1 - .5f * u) + .0005f * sinf(u * 91);
      const float w = lerpM(.0325f, .056f, powf(u, .8f)) + (cuff ? -.0022f * (1 - u / .075f) : .0018f) + fold, t = lerpM(.0250f, .051f, powf(u, .8f)) + (cuff ? -.0022f * (1 - u / .075f) : .0018f) + fold;
      const float tw = .25f * sinf(u * 9 + (left ? 1.f : 0.f)) * (1 - cuff);
      g.push_back({{x, -.0015f, .0012f * sinf(u * 21)}, {fold * tw * 4, 0, w}, {fold * 1.5f, t, 0}, cloth * (cuff ? .82f : 1 - .10f * sat(-fold * 400)), M_CLOTH, .92f});
    }
    for (int i = 1; i <= 9; i++) {  // over the elbow and on to the shoulder: a long look at a gun, or a shell going in, turns it into the picture
      const float u = i / 9.f, fold = .0022f * sinf(i * 2.4f) * (1 - .4f * u);
      g.push_back({{-.434f - .286f * u, -.0015f, .0012f * sinf(21.f + 9 * u)}, {0, 0, .0578f + .008f * u + fold}, {0, .0528f + .010f * u + fold, 0}, cloth * (1 - .10f * sat(-fold * 400)), M_CLOTH, .92f});
    }
    b.loft(g.data(), (int)g.size(), 26, false);
    b.st = S(cloth * .25f, M_CLOTH, .95f);  // the dark inside of the cuff
    Ring in[2] = {{{.0100f, -.0015f, 0}, {0, 0, .0302f}, {0, .0227f, 0}, cloth * .55f, M_CLOTH, .95f}, {{-.008f, -.0015f, 0}, {0, 0, .0262f}, {0, .0188f, 0}, cloth * .30f, M_CLOTH, .95f}};
    b.loft(in, 2, 20, false);
  }
  b.st = S(skin, M_SKIN, .55f);
  Ring s[8];  // the wrist: round at the end, so that the hand may bend on it, and it goes on into the sleeve
  static const float SX[] = {.030f, .0275f, .022f, .013f, 0, -.012f, -.024f, -.036f}, SK[] = {.10f, .48f, .76f, .95f, 1, 1.02f, 1.04f, 1.06f};
  for (int i = 0; i < 8; i++) s[i] = {{SX[i], -.001f, 0}, {0, 0, .0252f * SK[i]}, {0, .0178f * SK[i], 0}, rgb(0x292a29), M_RUBBER, .56f};
  b.loft(s, 8, 22);
  {
    float w=long_?.0342f:.029f, h=long_?.027f:.022f;
    Ring wrap[6];const float pos[]={.015f,.013f,.009f,-.013f,-.019f,-.022f};
    for(int k=0;k<6;k++){
      float r=k==0||k==5?.89f:k==1||k==4?.99f:1.f;
      wrap[k]={{pos[k],-.0014f,0},{0,0,w*r},{0,h*r,0},rgb(k==1||k==4?0x735640:0x272721),M_RUBBER,.53f};
    }
    b.loft(wrap,6,26,false);
    for(int i=0;i<23;i++){
      float a=TAU*i/23;
      b.st=S(0x69543d,M_CLOTH,.65f);
      auto pin=[&](float d){return vec3{-.010f,-.0014f+(h+.0004f)*cosf(d),(w+.0004f)*sinf(d)};};
      b.cyl(pin(a),pin(a+.14f),.00062f,.00062f,5);
    }
  }
  if (!left) return;
  // a watch from a street table: rubber strap, steel case, a green display that is eleven minutes fast
  const float x = long_ ? .004f : -.022f, w = long_ ? .0258f : .0276f, t = long_ ? .0254f : .0202f;
  Ring band[2] = {{{x + .009f, 0, 0}, {0, 0, w}, {0, t, 0}, rgb(0x17181a), M_RUBBER, .7f}, {{x - .009f, 0, 0}, {0, 0, w + .0006f}, {0, t + .0006f, 0}, rgb(0x17181a), M_RUBBER, .7f}};
  b.loft(band, 2, 22);
  b.st = S(0x9ea2a6, M_METAL, .25f, 0, .9f);
  b.roundBox({x, t + .0035f, 0}, {.0165f, .0045f, .0175f}, .003f);
  b.st = S(0x1a1c1e, M_PLAIN, .3f);
  b.box({x, t + .0081f, 0}, {.0120f, .0003f, .0130f});
  b.st = S({.78f, .38f, .049f}, M_GLOW, .4f, .10f);
  b.box({x, t + .0084f, 0}, {.0070f, .0002f, .0105f});
  b.st = S(0x0b1a0c, M_PLAIN, .5f);
  for (int i = 0; i < 4; i++) {
    const float z = -.0078f + i * .0046f + (i > 1 ? .0018f : 0);
    b.box({x, t + .0086f, z}, {.0044f, .0001f, .0006f});
    b.box({x + (i & 1 ? .0040f : -.0040f), t + .0086f, z + .0012f}, {.0005f, .0001f, .0013f});
  }
}

// ---- blood that stays on ----
// Spots, runs and smears laid on the skin of a mesh. Several layers, so that more and more of them show.
static void bloody(const Mesh &src, Mesh &out, int n, float size, uint32_t seed) {
  Rng r(seed);
  MB b(&out);
  const int nt = (int)src.i.size() / 3;
  float big = 0;
  std::vector<float> sum(nt);
  for (int i = 0; i < nt; i++) {
    const vec3 A = src.v[src.i[i * 3]].p, B = src.v[src.i[i * 3 + 1]].p, C = src.v[src.i[i * 3 + 2]].p;
    sum[i] = big += len(cross(B - A, C - A));
  }
  if (big <= 0) return;
  for (int k = 0; k < n; k++) {
    const int t = std::min(nt - 1, (int)(std::lower_bound(sum.begin(), sum.end(), r.f() * big) - sum.begin()));
    const Vtx &A = src.v[src.i[t * 3]], &B = src.v[src.i[t * 3 + 1]], &C = src.v[src.i[t * 3 + 2]];
    float u = r.f(), v = r.f();
    if (u + v > 1) u = 1 - u, v = 1 - v;
    const vec3 p = A.p + (B.p - A.p) * u + (C.p - A.p) * v, nn = norm(A.n * (1 - u - v) + B.n * u + C.n * v);
    const float s = size * powf(r.f(), 2.6f) + size * .10f, wet = r.f(), lng = r.chance(.25f) ? r.r(1.8f, 4.5f) : r.r(.8f, 1.4f);
    vec3 dn = projPlane(vec3{r.r(-.4f, .4f), -1, r.r(-.4f, .4f)}, nn);
    dn = len(dn) > .1f ? norm(dn) : norm(cross(nn, vec3{1, 0, 0}));
    const vec3 sd = cross(nn, dn);
    b.st = S(vec3{.30f, .012f, .008f} * r.r(.55f, 1.1f), M_GORE, .22f, 0, .55f + .45f * wet);
    const uint32_t c0 = b.vert(p + nn * (.0005f + s * .07f), nn, {p.x + p.z, p.y});
    const int m = 11;
    for (int i = 0; i < m; i++) {
      const float a = TAU * i / m, q = s * r.r(.62f, 1.15f), l = cosf(a) > 0 ? lng : 1;
      b.vert(p + dn * (cosf(a) * q * l) + sd * (sinf(a) * q) + nn * .0002f, norm(nn + (dn * cosf(a) + sd * sinf(a)) * .8f), {p.x + p.z + cosf(a) * q, p.y + sinf(a) * q});
    }
    const bool flip = dot(cross(dn, sd), nn) < 0;
    for (int i = 0; i < m; i++) {
      const uint32_t a = c0 + 1 + i, d = c0 + 1 + (i + 1) % m;
      flip ? b.tri(c0, d, a) : b.tri(c0, a, d);
    }
  }
}

// ---- the guns themselves ----
static const Finish G_BLUE = S(0x555d5e, M_METAL, .285f, 0, .73f), G_BLACK = S(0x313336, M_METAL, .46f, 0, .4f), G_WORN = S(0x8b8f93, M_METAL, .30f, 0, .9f), G_STEEL = S(0xb4b8bb, M_METAL, .20f, 0, .95f),
                    G_DARK = S(0x0b0b0d, M_PLAIN, .9f), G_POLY = S(0x343130, M_RUBBER, .70f), G_BRASS = S(0xc79a3e, M_METAL, .24f, 0, .9f), G_COPPER = S(0xb8623a, M_METAL, .28f, 0, .9f);
enum Piece_ { PC_PISTOL, PC_SLIDE, PC_HAMMER, PC_TRIGGER, PC_MAG9, PC_SMG, PC_BOLT, PC_MAGS, PC_SHOTGUN, PC_PUMP, PC_SHELL, PC_CASE9, PC_CASE12, PC_BAT, PC_SAW, PC_LINK0, PC_LINK1, PC_CORD, PC_RPG, PC_ROUND, PC_FLYER, PC_RAIL, PC_COIL, PC_NEEDLE,
               PC_COIN, PC_FLAG, PC_CAN, PC_FLASH, PC_FLASH2, PC_SLEEVEL, PC_SLEEVER, PC_HAND0, PC_N = PC_HAND0 + HD_N * 2 };
static GpuMesh piece[PC_N], goreOf[PC_N][3];

static void pistolBody(MB &b) {
  b.st = G_POLY;
  slab(b, {{-.062f, .053f}, {-.058f, .046f}, {-.046f, .040f}, {-.034f, .026f}, {-.036f, .010f}, {-.050f, -.038f}, {-.054f, -.056f}, {-.050f, -.062f}, {-.010f, -.066f}, {-.005f, -.058f}, {.002f, -.034f}, {.011f, -.008f}, {.015f, .014f}, {.020f, .030f},
           {.030f, .040f}, {.120f, .040f}, {.128f, .046f}, {.128f, .057f}, {-.062f, .057f}},
       -.0125f, .0125f, .0028f);
  for (int s : {-1, 1}) {  // grip panels with cut diamonds
    const mat4 keep = b.X;
    b.st = S(0x2a2321, M_RUBBER, .62f);
    slab(b, {{-.032f, .018f}, {-.048f, -.040f}, {-.044f, -.054f}, {-.012f, -.058f}, {.004f, -.012f}, {.009f, .014f}, {0, .024f}, {-.024f, .026f}}, s > 0 ? .0110f : -.0158f, s > 0 ? .0158f : -.0110f, .0022f);
    b.st = S(0x1b1614, M_RUBBER, .7f);
    for (int j = 0; j < 11; j++)
      for (int i = 0; i < 6; i++) {
        const float y = .012f - j * .0058f, x = -.026f + i * .0062f + (j & 1 ? .0031f : 0) - j * .0018f;
        b.X = keep * mTrans({x, y, s * .0158f}) * mQuat(qaxis({0, 0, 1}, PI / 4 - .3f));
        b.box({0, 0, 0}, {.0017f, .0017f, .0006f});
      }
    b.X = keep;
    screw(b, {-.016f, -.022f, s * .0160f}, .0042f, s, .7f);
  }
  b.st = G_BLACK;
  strap(b, {{.017f, .034f}, {.022f, .014f}, {.036f, .007f}, {.058f, .006f}, {.069f, .014f}, {.073f, .030f}, {.076f, .042f}}, .0042f, .0062f, .0012f);
  for (int i = 0; i < 4; i++) b.box({.088f + i * .009f, .0395f, 0}, {.0025f, .0016f, .0095f});  // rail for a lamp nobody issued
  b.box({-.018f, .0400f, -.0140f}, {.016f, .0036f, .0014f});                                    // slide stop
  for (int i = 0; i < 4; i++) b.box({-.012f - i * .004f, .0400f, -.0156f}, {.0011f, .0032f, .0004f});
  b.box({-.046f, .0470f, -.0138f}, {.010f, .0030f, .0018f});  // safety
  b.st = S(0xc8231c, M_PLAIN, .5f);
  b.box({-.0445f, .0415f, -.0128f}, {.0014f, .0014f, .0004f});
  b.st = G_BLACK;
  b.cyl({-.004f, .021f, -.0120f}, {-.004f, .021f, -.0155f}, .0042f, .0040f, 12);  // the button that lets the magazine go
  for (float x : {.036f, -.052f}) screw(b, {x, .0490f, -.0126f}, .0026f, -1, 1.1f);
  b.st = G_STEEL;  // the barrel, which stays when the slide goes
  b.cyl({-.010f, .0745f, 0}, {.146f, .0745f, 0}, .0075f, .0075f, 18);
  b.st = G_DARK;
  b.cyl({.1462f, .0745f, 0}, {.1463f, .0745f, 0}, .0048f, .0048f, 14);
  b.st = G_WORN;
  b.box({.026f, .0762f, .0022f}, {.027f, .0085f, .0068f});
  b.cyl({.040f, .0630f, 0}, {.136f, .0630f, 0}, .0042f, .0042f, 10);
  label(b, {.078f, .0485f, -.0127f}, .032f, .0050f, -1, tgSergeant);
}
static void pistolSlide(MB &b) {
  b.st = G_BLUE;
  bar(b, {{-.0130f, .058f}, {.0130f, .058f}, {.0134f, .062f}, {.0134f, .0800f}, {.0104f, .0888f}, {.0060f, .0905f}, {-.0060f, .0905f}, {-.0104f, .0888f}, {-.0134f, .0800f}, {-.0134f, .062f}}, -.060f, .0f, .0016f);
  bar(b, {{-.0130f, .058f}, {.0130f, .058f}, {.0134f, .062f}, {.0134f, .0800f}, {.0104f, .0888f}, {.0060f, .0905f}, {-.0060f, .0905f}, {-.0104f, .0888f}, {-.0134f, .0800f}, {-.0134f, .062f}}, .052f, .142f, .0016f);
  bar(b, {{-.0045f, .058f}, {.0130f, .058f}, {.0134f, .062f}, {.0134f, .0800f}, {.0104f, .0888f}, {.0060f, .0905f}, {-.0045f, .0905f}}, -.001f, .053f, .0004f);  // left of the port
  b.box({.026f, .0615f, -.0090f}, {.027f, .0035f, .0042f});
  b.st=G_BLACK;
  bar(b,oct(.0092f,.059f,.086f,.0038f),-.0620f,-.0596f,.00065f);
  for(int j=0;j<6;j++){
    b.st=j==5?G_WORN:G_DARK;
    b.cyl({-.0621f,.061f+j*.0024f,-.0065f},{-.0621f,.061f+j*.0024f,.0065f},.00058f,.00058f,7);
  }
  b.st=G_WORN;
  Kit::lathe(b,{-.0618f,.079f,0},{-1,0,0},{{.0044f,0},{.0037f,.0011f},{.0029f,.00115f},{.0024f,.0004f}},20);
  b.st=G_DARK;b.cyl({-.062f,.079f,0},{-.0625f,.079f,0},.0026f,.0026f,12);
  b.st=G_COPPER;b.cyl({-.0625f,.079f,0},{-.063f,.079f,0},.0016f,.0014f,12);
  for(float z:{-1.f,1.f}){
    b.st=G_BLACK;
    for(int k=0;k<4;k++){
      float x=.061f+.0104f*k;
      b.cyl({x,.082f,.0129f*z},{x+.004f,.0883f,.0107f*z},.0017f,.0014f,8);
    }
    b.st=G_WORN;
    b.cyl({.057f,.059f,z*.0131f},{.136f,.059f,z*.0131f},.00042f,.00042f,7);
  }
  b.st = G_DARK;
  for (int s : {-1, 1})
    for (int i = 0; i < 7; i++) {
      b.X = mTrans({-.052f + i * .0056f, .0715f, s * .01345f}) * mQuat(qaxis({0, 0, 1}, -.12f));
      b.box({0, 0, 0}, {.0012f, .0088f, .0003f});
      if (i < 5) {
        b.X = mTrans({.108f + i * .0056f, .0700f, s * .01345f}) * mQuat(qaxis({0, 0, 1}, -.12f));
        b.box({0, 0, 0}, {.0012f, .0070f, .0003f});
      }
    }
  b.X = mat4();
  b.cyl({.1421f, .0745f, 0}, {.1424f, .0745f, 0}, .0092f, .0092f, 18);
  b.cyl({.1421f, .0630f, 0}, {.1424f, .0630f, 0}, .0048f, .0048f, 12);
  b.st = S(0x5e6267, M_METAL, .25f, 0, .9f);  // blueing rubbed off along the edges
  for (int s : {-1, 1}) {
    b.box({.097f, .0800f, s * .01338f}, {.044f, .0005f, .0002f});
    b.box({-.030f, .0800f, s * .01338f}, {.029f, .0005f, .0002f});
  }
  b.st = G_BLACK;  // sights with three dots
  slab(b, {{-.056f, .0895f}, {-.040f, .0895f}, {-.044f, .0975f}, {-.056f, .0985f}}, -.0105f, -.0032f, .0008f);
  slab(b, {{-.056f, .0895f}, {-.040f, .0895f}, {-.044f, .0975f}, {-.056f, .0985f}}, .0032f, .0105f, .0008f);
  b.box({-.048f, .0910f, 0}, {.008f, .0016f, .0050f});
  slab(b, {{.122f, .0895f}, {.138f, .0895f}, {.136f, .0982f}, {.128f, .0984f}}, -.0018f, .0018f, .0005f);
  b.st = S({.18f, .98f, .8f}, M_GLOW, .5f, .55f);
  for (int s : {-1, 1}) b.cyl({-.0561f, .0945f, s * .0066f}, {-.0566f, .0945f, s * .0066f}, .0013f, .0013f, 10);
  b.cyl({.1275f, .0958f, 0}, {.1268f, .0958f, 0}, .0014f, .0014f, 10);
}
static void round9(MB &b, vec3 p, vec3 d) {  // a cartridge lying along d
  b.st = G_BRASS;
  Kit::lathe(b, p, d, {{0, 0}, {.0046f, 0}, {.0046f, 0}, {.0046f, .0014f}, {.0040f, .0022f}, {.0048f, .0032f}, {.0047f, .0190f}, {.0047f, .0190f}, {.0044f, .0190f}}, 12);
  b.st = G_COPPER;
  Kit::lathe(b, p, d, {{.0044f, .0188f}, {.0044f, .0220f}, {.0036f, .0262f}, {.0018f, .0288f}, {0, .0294f}}, 12);
}
static void mag9(MB &b, float up, float len_, bool curved) {  // the magazine: top at up, y down
  b.st = S(0x35383c, M_METAL, .32f, 0, .8f);
  slab(b, {{-.018f, up}, {-.018f, up - len_}, {.016f, up - len_}, {.016f, up}}, -.0092f, .0092f, .0014f);
  b.st = G_POLY;
  slab(b, {{-.0225f, up - len_}, {-.0225f, up - len_ - .008f}, {.0210f, up - len_ - .010f}, {.0210f, up - len_}}, -.0128f, .0128f, .0020f);
  b.st = G_DARK;
  for (int s : {-1, 1})
    for (int i = 0; i < 6; i++) b.cyl({.002f, up - .018f - i * (len_ - .03f) / 6, s * .0091f}, {.002f, up - .018f - i * (len_ - .03f) / 6, s * .0094f}, .0022f, .0022f, 8);
  round9(b, {-.0145f, up + .0030f, .0012f}, norm(vec3{1, .10f, 0}));
  round9(b, {-.0145f, up - .0050f, -.0020f}, norm(vec3{1, .06f, 0}));
  (void)curved;
}
static void smgBody(MB &b) {
  b.st = G_POLY;  // the grip is also the well of the magazine
  slab(b, {{-.028f, .046f}, {-.032f, -.050f}, {-.028f, -.058f}, {.024f, -.058f}, {.027f, -.050f}, {.024f, .046f}}, -.0150f, .0150f, .0036f);
  b.st = S(0x101113, M_RUBBER, .8f);
  for (int s : {-1, 1})
    for (int i = 0; i < 9; i++) b.box({-.003f, .020f - i * .0078f, s * .0151f}, {.021f, .0016f, .0006f});
  const Finish stamped = S(0x585956, M_METAL, .37f, 0, .69f);
  b.st = stamped;
  bar(b,oct(.0204f,.043f,.078f,.0065f),-.100f,.146f,.0025f);
  b.st=G_BLUE;
  b.cyl({-.108f,.082f,0},{.150f,.082f,0},.0220f,.0218f,36);
  b.st=G_BLACK;
  Kit::lathe(b,{-.103f,.082f,0},{-1,0,0},{{.022f,0},{.024f,.002f},{.024f,.008f},{.022f,.010f},{.018f,.011f},{.017f,.008f}},32);
  b.st=G_WORN;
  Kit::lathe(b,{-.110f,.082f,0},{-1,0,0},{{.0168f,0},{.016f,.003f},{.013f,.0032f},{.011f,.001f}},32);
  b.st=G_BLACK;
  b.cyl({-.109f,.082f,0},{-.112f,.082f,0},.016f,.014f,26);
  b.st=G_DARK;
  b.cyl({-.112f,.082f,0},{-.113f,.082f,0},.008f,.009f,12);
  b.st=S(0xab783f,M_METAL,.31f,0,.81f);
  b.cyl({-.113f,.082f,0},{-.115f,.082f,0},.006f,.0052f,6);
  b.st=G_BLACK;b.cyl({-.115f,.082f,0},{-.1154f,.082f,0},.0026f,.0026f,6);
  for(int i=0;i<8;i++){
    float a=TAU*(i+.5f)/8; vec3 v{-.1135f,.082f+.014f*cosf(a),.014f*sinf(a)};
    b.st=G_DARK; b.cyl(v,v-vec3{.0005f,0,0},.00145f,.00145f,8);
  }
  for(int j=0;j<3;j++){
    float x=j==0?-.086f:j==1?.094f:.14f;
    b.st=j==2?G_WORN:G_BLACK;
    Kit::lathe(b,{x,.082f,0},{1,0,0},{{.021f,0},{.0234f,.0016f},{.0234f,.0064f},{.021f,.008f}},24);
  }
  for(float z:{-1.f,1.f}){
    b.st=G_BLACK;
    b.roundBox({.021f,.060f,z*.0202f},{.121f,.0088f,.0032f},.0028f);
    b.st=G_WORN;
    b.cyl({-.096f,.068f,.0217f*z},{.138f,.068f,.0217f*z},.0007f,.0007f,8);
    for(int k=0;k<7;k++){
      float x=-.072f+.0068f*k;
      b.st=G_DARK;b.cyl({x,.088f,.0209f*z},{x+.004f,.1f,.0124f*z},.0019f,.0019f,10);
    }
    b.st=S(0xbd8a4c,M_METAL,.35f,0,.80f);
    b.cyl({-.072f,.0555f,z*.0235f},{.084f,.0555f,z*.0235f},.00075f,.00075f,9);
    for(int j=0;j<5;j++)screw(b,{-.074f+.011f*j,.061f,z*.0235f},.0025f,z>0?1:-1,.5f+j);
  }
  // Sight saddle and worn dovetail.
  b.st=G_BLACK;
  bar(b,oct(.0105f,.099f,.105f,.0019f),-.102f,.147f,.0011f);
  for(int j=0;j<7;j++){
    b.st=stamped;
    b.roundBox({.077f+.007f*j,.105f,0},{.0026f,.0018f,.0105f},.0014f);
  }


  b.st = G_BLACK;
  b.cyl({.150f, .078f, 0}, {.158f, .078f, 0}, .0180f, .0180f, 22);
  b.st = G_WORN;
  b.cyl({.158f, .078f, 0}, {.168f, .078f, 0}, .0150f, .0150f, 22);
  b.st = G_BLACK;
  b.cyl({.166f, .078f, 0}, {.246f, .078f, 0}, .0165f, .0165f, 24);  // a shroud with holes
  b.st = G_DARK;
  for (int i = 0; i < 4; i++)
    for (int k = 0; k < 8; k++) {
      const float a = TAU * (k + (i & 1) * .5f) / 8, x = .178f + i * .018f;
      const vec3 n{0, sinf(a), cosf(a)};
      b.cyl(vec3{x, .078f, 0} + n * .0160f, vec3{x, .078f, 0} + n * .0167f, .0044f, .0044f, 10);
    }
  b.cyl({.2461f, .078f, 0}, {.2463f, .078f, 0}, .0062f, .0062f, 14);
  b.st = G_STEEL;
  Kit::lathe(b, {.246f, .078f, 0}, {1, 0, 0}, {{.0165f, 0}, {.0150f, .0010f}, {.0070f, .0010f}}, 22);
  // trigger guard, front grip on a clamp, turned from a chair leg
  b.st = stamped;
  strap(b, {{.024f, .010f}, {.040f, .002f}, {.066f, .002f}, {.078f, .012f}, {.082f, .044f}}, .0032f, .0070f, .0010f);
  b.st = G_BLACK;
  b.roundBox({.128f, .040f, 0}, {.018f, .008f, .015f}, .003f);
  b.st = S(0x7a4a26, M_WOOD, .45f);
  Kit::lathe(b, {.128f, .034f, 0}, {0, -1, 0}, {{.0130f, 0}, {.0165f, .004f}, {.0150f, .012f}, {.0178f, .024f}, {.0150f, .038f}, {.0178f, .052f}, {.0152f, .066f}, {.0182f, .078f}, {.0170f, .086f}, {.0170f, .086f}, {0, .087f}}, 20);
  // port, slot for the handle, sights, wire stock folded under the back
  b.st = G_DARK;
  b.box({.040f, .0880f, .0214f}, {.026f, .0085f, .0006f});
  b.box({.030f, .1042f, 0}, {.052f, .0004f, .0040f});
  b.st = G_BLACK;
  slab(b, {{-.098f, .103f}, {-.082f, .103f}, {-.086f, .119f}, {-.094f, .119f}}, -.0100f, -.0040f, .0008f);
  slab(b, {{-.098f, .103f}, {-.082f, .103f}, {-.086f, .119f}, {-.094f, .119f}}, .0040f, .0100f, .0008f);
  slab(b, {{.128f, .103f}, {.146f, .103f}, {.142f, .118f}, {.136f, .118f}}, -.0014f, .0014f, .0004f);
  for (int s : {-1, 1}) slab(b, {{.128f, .103f}, {.146f, .103f}, {.146f, .121f}, {.140f, .124f}}, s > 0 ? .0085f : -.0100f, s > 0 ? .0100f : -.0085f, .0004f);
  b.st=S(0x9dffbb,M_GLOW,.31f,.29f);
  for(float z:{-1.f,1.f})b.cyl({-.0978f,.113f,z*.0071f},{-.099f,.113f,z*.0071f},.00138f,.0012f,12);
  b.st=G_WORN;
  for(float x:{-.094f,.136f})for(float z:{-1.f,1.f})
    b.cyl({x,.108f,.0098f*z},{x,.108f,.011f*z},.0026f,.0025f,12);
  b.st = S({1, .56f, .13f}, M_GLOW, .5f, .45f);
  b.box({.1355f, .1155f, 0}, {.0004f, .0016f, .0010f});
  b.st = G_WORN;
  for (int s : {-1, 1}) b.tube({{-.106f, .060f, s * .017f}, {-.128f, .058f, s * .017f}, {-.134f, .040f, s * .017f}, {-.132f, .000f, s * .019f}, {-.120f, -.020f, s * .019f}}, .0028f, 7);
  b.tube({{-.120f, -.020f, -.019f}, {-.120f, -.020f, .019f}}, .0028f, 7);
  for (float x : {-.088f, .100f}) screw(b, {x, .061f, -.0233f}, .0036f, -1, x * 30);
  b.st = G_BLACK;
  b.box({-.040f, .0400f, -.0165f}, {.010f, .0030f, .0026f});
  label(b, {.030f, .0890f, -.0217f}, .044f, .0080f, -1, tgMinute);
  label(b, {-.066f, .0610f, -.0234f}, .024f, .0084f, -1, tgProp);
}
static void shotgunBody(MB &b) {
  const Finish wood = S(0x623720, M_WOOD, .36f), blued = S(0x474b4b, M_METAL, .28f, 0, .65f);
  b.st = wood;  // the stock, thick at the cheek, thin at the wrist
  slab(b, {{.030f, .052f}, {.030f, .014f}, {.010f, -.016f}, {-.016f, -.030f}, {-.040f, -.030f}, {-.080f, -.046f}, {-.330f, -.120f}, {-.338f, -.112f}, {-.330f, .012f}, {-.300f, .016f}, {-.120f, .020f}, {-.060f, .020f}, {-.020f, .032f}, {.006f, .052f}}, -.0170f, .0170f, .0085f);
  b.st = S(0x141416, M_RUBBER, .9f);
  slab(b, {{-.330f, -.121f}, {-.350f, -.114f}, {-.342f, .008f}, {-.328f, .013f}}, -.0165f, .0165f, .004f);
  b.st = S(0x3a2012, M_WOOD, .7f);
  for (int s : {-1, 1})
    for (int j = 0; j < 7; j++)
      for (int i = 0; i < 6; i++) {
        b.X = mTrans({.006f - i * .0066f - j * .0030f, .014f - j * .0058f + (i & 1) * .0029f, s * .0171f}) * mQuat(qaxis({0, 0, 1}, PI / 4));
        b.box({0, 0, 0}, {.0018f, .0018f, .0005f});
      }
  b.X = mat4();
  b.st = blued;
  slab(b, {{.022f, .030f}, {.028f, .024f}, {.226f, .024f}, {.232f, .030f}, {.232f, .084f}, {.224f, .090f}, {.062f, .090f}, {.036f, .078f}, {.022f, .056f}}, -.0165f, .0165f, .0036f);
  b.st = G_DARK;
  b.box({.140f, .0710f, .0163f}, {.036f, .0120f, .0006f});  // port
  b.box({.150f, .0238f, 0}, {.040f, .0006f, .0110f});       // the gate below
  b.st = G_WORN;
  b.box({.136f, .0710f, .0150f}, {.031f, .0095f, .0008f});  // the bolt behind it
  b.box({.128f, .0905f, 0}, {.095f, .0006f, .0010f});
  b.st = S(0x2a2d32, M_METAL, .4f, 0, .6f);
  for (int i = 0; i < 16; i++) b.box({.050f + i * .0112f, .0908f, 0}, {.0020f, .0006f, .0060f});  // the top is cut against glare
  b.st = blued;
  strap(b, {{.030f, .026f}, {.034f, .004f}, {.050f, -.004f}, {.074f, -.004f}, {.088f, .006f}, {.092f, .026f}}, .0046f, .0080f, .0014f);
  b.st = blued;
  b.cyl({.228f, .0755f, 0}, {.720f, .0755f, 0}, .0128f, .0122f, 24);
  b.cyl({.228f, .0470f, 0}, {.640f, .0470f, 0}, .0118f, .0118f, 20);
  b.st = G_STEEL;
  Kit::lathe(b, {.720f, .0755f, 0}, {1, 0, 0}, {{.0122f, 0}, {.0116f, .0014f}, {.0094f, .0014f}, {.0094f, .0014f}, {.0094f, -.04f}}, 24);
  b.st = G_DARK;
  b.cyl({.700f, .0755f, 0}, {.7001f, .0755f, 0}, .0094f, .0094f, 20);
  b.st = G_WORN;
  Kit::lathe(b, {.640f, .0470f, 0}, {1, 0, 0}, {{.0118f, 0}, {.0132f, .001f}, {.0132f, .001f}, {.0132f, .014f}, {.0132f, .014f}, {.0060f, .019f}, {0, .019f}}, 20);
  b.st = blued;
  b.box({.610f, .0610f, 0}, {.008f, .0080f, .0060f});
  // a heat shield bent from sheet, slotted
  b.st = S(0x43464b, M_METAL, .5f, 0, .4f);
  for (int k = 0; k < 9; k++) {
    const float a0 = lerpM(-1.25f, 1.25f, k / 9.f), a1 = lerpM(-1.25f, 1.25f, (k + 1) / 9.f), R0 = .0182f;
    auto P = [&](float x, float a) { return vec3{x, .0755f + cosf(a) * R0, sinf(a) * R0}; };
    if (k % 2 == 0) b.quad(P(.250f, a1), P(.560f, a1), P(.560f, a0), P(.250f, a0));
    else
      for (int i = 0; i < 8; i++) b.quad(P(.250f + i * .0415f, a1), P(.2700f + i * .0415f, a1), P(.2700f + i * .0415f, a0), P(.250f + i * .0415f, a0));
  }
  b.st = G_BRASS;
  b.ball({.706f, .0905f, 0}, {.0026f, .0026f, .0026f}, 12, 8);
  b.st = blued;
  b.box({.706f, .0880f, 0}, {.005f, .0014f, .0018f});
  // carrier on the left flank
  b.st = S(0x17181a, M_RUBBER, .8f);
  b.roundBox({.128f, .056f, -.0190f}, {.066f, .013f, .0030f}, .002f);
  b.st = G_STEEL;
  for (float x : {.052f, .206f}) screw(b, {x, .040f, -.0168f}, .0040f, -1, x * 20);
  label(b, {.150f, .0355f, -.0167f}, .058f, .0074f, -1, tgRustline);
}
static void shell12(MB &b, bool empty) {  // brass at the origin, along +x
  const vec3 O{0, 0, 0}, X{1, 0, 0};
  b.st = G_BRASS;
  Kit::lathe(b, O, X, {{0, .0004f}, {.0035f, .0004f}, {.0035f, 0}, {.0112f, 0}, {.0112f, 0}, {.0112f, .0016f}, {.0112f, .0016f}, {.0102f, .0022f}, {.0102f, .0160f}, {.0102f, .0160f}, {.0099f, .0160f}}, 20);
  b.st = S(0xb0201a, M_PLAIN, .32f);
  Kit::lathe(b, O, X, {{.0099f, .0158f}, {.0099f, .0560f}, {.0094f, .0580f}, {.0070f, .0586f}, {.0070f, .0586f}, {empty ? .0068f : 0.f, empty ? .030f : .0560f}}, 20);
  Kit::patch(b, 8, 1, [&](float u, float v) { const float a = -1.3f + 2.6f * u; return vec3{.0545f - .034f * (1 - v), .01000f * sinf(a), -.01000f * cosf(a)}; }, {tgShell.x, tgShell.y, tgShell.z, tgShell.w});
}
static void batBody(MB &b) {
  const vec3 O{0, 0, 0}, X{1, 0, 0};
  b.st = S(0x905738, M_WOOD, .42f);
  Kit::lathe(b, O, X, {{0, -.168f}, {.0200f, -.166f}, {.0245f, -.160f}, {.0240f, -.152f}, {.0150f, -.143f}, {.0125f, -.130f}, {.0122f, .02f}, {.0128f, .12f}, {.0165f, .24f}, {.0230f, .36f}, {.0300f, .46f}, {.0335f, .55f}, {.0340f, .64f}, {.0325f, .672f}, {.0260f, .688f}, {.0150f, .693f}, {0, .694f}}, 30);
  // friction tape on the handle, wound in a spiral
  b.st = S(0x1b1b1d, M_CLOTH, .95f);
  std::vector<vec2> w = {{.0122f, -.138f}};
  for (int i = 0; i < 20; i++) {
    const float x = -.136f + i * .0135f;
    w.push_back({.0136f, x});
    w.push_back({.0146f, x + .0118f});
    w.push_back({.0146f, x + .0118f});
  }
  w.push_back({.0125f, .134f});
  Kit::lathe(b, O, X, w, 24);
  b.st = S(0x5c6363, M_METAL, .45f, 0, .35f);  // silver tape where it cracked once
  Kit::lathe(b, O, X, {{.0205f, .318f}, {.0222f, .319f}, {.0252f, .366f}, {.0252f, .366f}, {.0236f, .367f}}, 26);
  Kit::lathe(b, O, X, {{.0233f, .352f}, {.0252f, .353f}, {.0282f, .398f}, {.0282f, .398f}, {.0260f, .399f}}, 26);
  b.st=G_BLACK;
  for(int j=0;j<7;j++){
    float x=.325f+.010f*j,r=.0233f+.00062f*j;
    Kit::lathe(b,O,X,{{r-.0016f,x},{r,x+.001f},{r,x+.004f},{r-.0012f,x+.005f}},28);
  }
  Rng r(19);
  for (int i = 0; i < 26; i++) {  // nails, none of them straight
    const float x = r.r(.425f, .672f), a = i * 2.399f, rr = x > .5f ? .0335f : .028f;
    const vec3 n = norm(vec3{r.r(-.25f, .25f), cosf(a), sinf(a)}), c{x, 0, 0}, tip = c + n * (rr + r.r(.016f, .040f));
    b.st = i % 4 ? S(0x8c8f90, M_METAL, .35f, 0, .9f) : S(0x7a4a30, M_METAL, .7f, 0, .4f);
    const vec3 m = c + n * (rr + .012f), bend = m + (n + vec3{r.r(-.3f, .3f), r.r(-.3f, .3f), r.r(-.3f, .3f)}) * (len(tip - m));
    b.cyl(c + n * (rr * .8f), m, .0019f, .0019f, 7, false);
    if (i % 5) b.cyl(m, bend, .0019f, .0003f, 7);
    else b.cyl(m, m + n * .0016f, .0048f, .0048f, 10);
  }
  b.st = S(0x9b9fa2, M_METAL, .3f, 0, .9f);  // a turn of wire
  vec3 last{};
  for (int i = 0; i <= 90; i++) {
    const float a = i * .42f, x = .432f + i * .0024f, rr = Kit::tab({{.36f, .0238f}, {.46f, .0308f}, {.55f, .0343f}, {.66f, .0346f}}, x);
    const vec3 p{x, cosf(a) * rr, sinf(a) * rr};
    if (i) b.cyl(last, p, .0011f, .0011f, 5, false);
    if (i % 9 == 4) {
      const vec3 n = norm(vec3{0, p.y, p.z});
      b.cyl(p, p + n * .011f + vec3{.006f, 0, 0}, .0009f, .0002f, 5);
      b.cyl(p, p + n * .011f - vec3{.006f, 0, 0}, .0009f, .0002f, 5);
    }
    last = p;
  }
  b.st = S(0xffffff, M_SIGN, .6f);
  Kit::patch(b, 1, 8, [&](float u, float v) { const float a = lerpM(.95f, -.35f, v), x = lerpM(.62f, .47f, u), rr = lerpM(.0345f, .0312f, u); return vec3{x, cosf(a - .2f) * rr, -sinf(a - .2f) * rr}; }, tgSlugger);
}
static void railBody(MB &b) {
  // two feet of third rail, polished on top where the shoes ran, on a stock from a bench
  const Finish rust = S(0x7a4d33, M_STEEL, .75f, 0, .5f), iron = S(0x4a4c4e, M_STEEL, .5f, 0, .2f);
  b.st = rust;
  bar(b, {{-.026f, .040f}, {.026f, .040f}, {.026f, .046f}, {.008f, .054f}, {.006f, .060f}, {.006f, .080f}, {.010f, .086f}, {.020f, .090f}, {.020f, .104f}, {.016f, .108f}, {-.016f, .108f}, {-.020f, .104f}, {-.020f, .090f}, {-.010f, .086f}, {-.006f, .080f}, {-.006f, .060f}, {-.008f, .054f}, {-.026f, .046f}},
      -.050f, .600f, .0012f);
  b.st = G_STEEL;
  b.box({.275f, .1084f, 0}, {.322f, .0008f, .0130f});
  b.st = S(0x5f3a20, M_WOOD, .5f);
  slab(b, {{-.050f, .104f}, {-.050f, .040f}, {-.110f, .022f}, {-.290f, -.020f}, {-.298f, -.010f}, {-.290f, .090f}, {-.120f, .100f}}, -.0200f, .0200f, .007f);
  b.st = S(0xa9adb0, M_METAL, .45f, 0, .35f);
  bar(b, oct(.0235f, .030f, .109f, .006f), -.092f, -.052f, .001f);  // tape
  // pistol grip off a power drill, with its trigger
  b.st = S(0x9e7231, M_PLAIN, .5f);
  slab(b, {{-.026f, .042f}, {-.030f, .012f}, {-.046f, -.048f}, {-.044f, -.060f}, {-.008f, -.066f}, {-.002f, -.054f}, {.010f, -.004f}, {.016f, .016f}, {.040f, .026f}, {.044f, .042f}}, -.0165f, .0165f, .0050f);
  b.st = S(0x1a1a1c, M_RUBBER, .8f);
  slab(b, {{-.034f, .000f}, {-.048f, -.048f}, {-.042f, -.054f}, {-.020f, -.056f}, {-.008f, -.006f}}, -.0180f, .0180f, .0030f);
  screw(b, {.022f, .032f, -.0166f}, .0032f, -1, .4f);
  // transformers: plates of iron with copper wound round their middle
  for (int k = 0; k < 2; k++) {
    const float x = k ? .390f : .245f;
    b.st = iron;
    for (int i = 0; i < 9; i++) b.box({x - .036f + i * .009f, .076f, 0}, {.0036f, .050f, .044f});
    b.st = S(0x2e3032, M_STEEL, .6f, 0, .1f);
    b.box({x, .076f, 0}, {.036f, .0485f, .0425f});
    b.st = G_COPPER;
    for (int s : {-1, 1}) {
      std::vector<vec2> c = {{.018f, -.026f}};
      for (int i = 0; i < 13; i++) {
        const float q = -.026f + i * .004f;
        c.push_back({.0235f, q + .0006f});
        c.push_back({.0250f, q + .0020f});
        c.push_back({.0235f, q + .0034f});
      }
      c.push_back({.018f, .026f});
      Kit::lathe(b, {x, .080f, s * .052f}, {1, 0, 0}, c, 20);
    }
    b.st = G_BRASS;
    for (int s : {-1, 1}) {
      b.cyl({x - .020f, .126f, s * .024f}, {x - .020f, .138f, s * .024f}, .0040f, .0040f, 6);
      b.cyl({x - .020f, .130f, s * .024f}, {x - .020f, .133f, s * .024f}, .0072f, .0072f, 6);
    }
  }
  // insulators, and the two horns the lightning climbs
  for (int s : {-1, 1}) {
    b.st = S(0x6b2f1c, M_PLAIN, .12f);
    Kit::lathe(b, {.500f, .092f, s * .020f}, norm(vec3{.55f, .12f, s * .80f}), {{.010f, 0}, {.019f, .006f}, {.010f, .012f}, {.019f, .018f}, {.010f, .024f}, {.018f, .030f}, {.009f, .036f}}, 18);
    b.st = G_COPPER;
    b.tube({{.524f, .098f, s * .052f}, {.560f, .100f, s * .058f}, {.610f, .102f, s * .040f}, {.660f, .104f, s * .026f}, {.704f, .108f, s * .034f}}, .0052f, 9);
    b.st = G_STEEL;
    b.ball({.706f, .108f, s * .0345f}, {.0085f, .0085f, .0085f}, 14, 10);
  }
  // the parking meter, turned so that he can read it
  b.X = mTrans({.105f, .150f, -.002f}) * mQuat(qaxis({0, 0, 1}, .32f));
  b.st = S(0x6f777c, M_STEEL, .42f, 0, .15f);
  bar(b, {{-.040f, -.050f}, {.040f, -.050f}, {.046f, -.040f}, {.046f, .016f}, {.040f, .036f}, {.026f, .051f}, {.009f, .058f}, {-.009f, .058f}, {-.026f, .051f}, {-.040f, .036f}, {-.046f, .016f}, {-.046f, -.040f}}, -.026f, .026f, .007f);
  b.st = G_BLACK;
  b.cyl({.0f, -.048f, 0}, {.0f, -.078f, 0}, .018f, .022f, 18);
  b.st = G_STEEL;
  Kit::lathe(b, {-.0255f, .014f, 0}, {-1, 0, 0}, {{.0385f, 0}, {.0385f, .0040f}, {.0365f, .0058f}, {.0335f, .0040f}, {.0335f, .0010f}}, 30);
  b.st = S(0xffffff, M_SIGN, .3f, .22f);
  {
    const float R1 = .0335f, x = -.0268f;
    const vec3 c{x, .014f, 0};
    b.quadUV(c + vec3{0, -R1, -R1}, c + vec3{0, -R1, R1}, c + vec3{0, R1, R1}, c + vec3{0, R1, -R1}, tgDial);
  }
  b.st = G_STEEL;
  b.roundBox({-.0275f, -.035f, .022f}, {.0025f, .0090f, .0090f}, .0015f);  // slot
  b.st = G_DARK;
  b.box({-.0302f, -.035f, .022f}, {.0003f, .0070f, .0012f});
  b.st = G_STEEL;
  b.cyl({-.026f, -.034f, -.020f}, {-.038f, -.034f, -.020f}, .0085f, .0075f, 14);  // the handle that swallows the coin
  b.box({-.040f, -.034f, -.020f}, {.0030f, .0024f, .0125f});
  b.X = mat4();
  // valves in a row, glowing, and cables everywhere
  for (int i = 0; i < 3; i++) {
    const vec3 p{.170f + i * .0f, .112f, -.018f + i * .018f};
    b.st = G_BLACK;
    b.cyl(p, p + vec3{0, .008f, 0}, .0078f, .0078f, 12);
    b.st = S({.21f, .72f, .87f}, M_GLOW, .3f, .35f);
    Kit::lathe(b, p + vec3{0, .008f, 0}, {0, 1, 0}, {{.0060f, 0}, {.0066f, .006f}, {.0066f, .020f}, {.0040f, .026f}, {0, .029f}}, 12);
  }
  const unsigned col[4] = {0x9c1c16, 0x17181a, 0x1c3f86, 0xc79a1c};
  for (int i = 0; i < 4; i++) {
    const float s = i & 1 ? 1.f : -1.f, o = i > 1 ? .010f : 0;
    b.st = S(col[i], M_RUBBER, .5f);
    std::vector<vec3> p;
    const vec3 A{.128f, .118f + o, s * .030f}, B{i > 1 ? .370f : .225f, .134f, s * .024f}, C = lerpM(A, B, .5f) + vec3{0, i > 1 ? .032f : -.020f, s * (i > 1 ? .030f : .034f)};
    for (int k = 0; k <= 10; k++) {
      const float t = k / 10.f;
      p.push_back(lerpM(lerpM(A, C, t), lerpM(C, B, t), t));
    }
    b.tube(p, .0042f, 7);
  }
  for (int s : {-1, 1}) {
    b.st = S(0x17181a, M_RUBBER, .5f);
    std::vector<vec3> p;
    const vec3 A{.370f, .134f, s * .024f}, B{.518f, .098f, s * .046f}, C{.470f, .165f, s * .060f};
    for (int k = 0; k <= 10; k++) {
      const float t = k / 10.f;
      p.push_back(lerpM(lerpM(A, C, t), lerpM(C, B, t), t));
    }
    b.tube(p, .0046f, 7);
  }
  b.st = S(0x5f3a20, M_WOOD, .5f);  // the piece of handrail for the left hand
  b.cyl({.300f, .022f, 0}, {.470f, .022f, 0}, .0205f, .0205f, 20);
  b.st = G_BLACK;
  for (float x : {.308f, .462f}) b.box({x, .034f, 0}, {.006f, .014f, .022f});
  label(b, {.318f, .099f, -.0204f}, .030f, .0062f, -1, tgRailTag);
  label(b, {.245f, .046f, -.0446f}, .022f, .0165f, -1, tgVolt);
}
static void flashStar(MB &b, uint32_t seed, float wide) {  // the fire at a muzzle, along +x, about .2 long
  Rng r(seed);
  auto petal = [&](vec3 d, float l, float w, vec3 col, float e) {
    const vec3 u = norm(cross(d, vec3{.3f, .8f, .1f})), v = cross(d, u);
    b.st = S(col, M_GLOW, 1, e);
    const vec3 tip = d * l, m = d * (l * .35f);
    for (vec3 q : {u, v}) {
      b.quad({0, 0, 0}, m - q * w, tip, m + q * w);
      b.quad({0, 0, 0}, m + q * w, tip, m - q * w);
    }
  };
  petal({1, 0, 0}, .20f, .030f * wide, {1, .72f, .30f}, 1);
  petal({1, 0, 0}, .11f, .022f * wide, {1, .95f, .75f}, 1);
  for (int i = 0; i < 5; i++) {
    const float a = TAU * (i + r.r(-.2f, .2f)) / 5;
    petal(norm(vec3{r.r(.35f, 1.1f) / wide, cosf(a), sinf(a)}), r.r(.06f, .12f) * wide, .013f, {1, .62f, .20f}, 1);
  }
  b.st = S({1, .90f, .60f}, M_GLOW, 1, 1);
  b.ball({.012f, 0, 0}, {.022f, .015f * wide, .015f * wide}, 10, 7);
}

static void petrolCan(MB &b) {  // the origin is the tip of its spout, which points to +z; the handle is towards him
  b.st = S(0xc3271c, M_PLAIN, .38f);
  b.roundBox({0, .055f, -.165f}, {.042f, .080f, .082f}, .014f);
  b.st = S(0xa81e15, M_PLAIN, .42f);
  for (int s : {-1, 1})
    for (int t : {-1, 1}) {
      const vec3 m{s * .0425f, .055f, -.165f}, d{0, t * .055f, .055f};
      b.cyl(m - d, m + d, .0045f, .0045f, 6);
    }
  b.st = S(0xe9e2cc, M_PLAIN, .5f);
  b.box({-.0425f, .055f, -.165f}, {.0022f, .024f, .030f});
  b.st = S(0x1b1c1e, M_RUBBER, .7f);
  b.tube({{0, 0, 0}, {0, .002f, -.030f}, {0, .012f, -.060f}, {0, .020f, -.090f}}, .0085f, 10);
  b.cyl({0, .020f, -.082f}, {0, .024f, -.098f}, .0165f, .0165f, 12);
  b.tube({{-.036f, .118f, -.150f}, {-.066f, .112f, -.150f}, {-.071f, .055f, -.150f}, {-.066f, -.002f, -.150f}, {-.036f, -.008f, -.150f}}, .0085f, 8);
}

static Mesh handRaw[HD_N];
static vec3 madeSkin{-1, 0, 0}, madeCloth;
static bool madeLong = false;
static bool longSleeve(const Look &l) { return l.longS || (l.topT >= 1 && l.topT <= 6); }
static std::future<void> handJob[HD_N];
void gunsWarm() {  // his hands round each kind of grip: a tenth of a second and more apiece, done while somebody looks at the title
  for (int k = 0; k < HD_N; k++)
    if (!handJob[k].valid()) handJob[k] = std::async(std::launch::async, [k] { netHand(handRaw[k], handPose(k), {-.012f, -.092f, -.052f}, {.160f, .024f, .080f}, .0021f); });
}
static void gunsStop() {
  for (auto &j : handJob)
    if (j.valid()) j.wait();
}
static void gunsMake() {  // needs the GL context
  Mesh m;
  MB b(&m);
  auto up = [&](int k, int gore = 0, float size = .010f) {
    piece[k].upload(m);
    piece[k].h *= 1.7f;  // room for the wide way it is drawn
    for (int g = 0; g < 3 && gore; g++) {
      Mesh o;
      bloody(m, o, gore * (g + 1), size * (1 + .5f * g), k * 7 + g);
      goreOf[k][g].upload(o);
      goreOf[k][g].h *= 1.7f;
    }
    m.clear();
    b.X = mat4();
  };
  if (!piece[PC_PISTOL].n) {
    pistolBody(b), up(PC_PISTOL, 10, .007f);
    pistolSlide(b), up(PC_SLIDE, 14, .007f);
    b.st = G_BLACK;
    slab(b, {{-.004f, 0}, {.004f, 0}, {.003f, .014f}, {-.004f, .021f}, {-.010f, .020f}, {-.006f, .012f}}, -.0035f, .0035f, .0008f), up(PC_HAMMER);
    b.st = S(0x3a3d42, M_METAL, .25f, 0, .9f);
    strap(b, {{0, 0}, {.001f, -.009f}, {.004f, -.017f}, {.009f, -.022f}}, .0036f, .0036f, .0008f), up(PC_TRIGGER);
    mag9(b, .040f, .096f, false), up(PC_MAG9);
    smgBody(b), up(PC_SMG, 16, .009f);
    b.st = G_STEEL;
    b.cyl({0, 0, 0}, {0, .014f, 0}, .0042f, .0042f, 10);
    Kit::lathe(b, {0, .012f, 0}, {0, 1, 0}, {{.0040f, 0}, {.0078f, .002f}, {.0082f, .008f}, {.0060f, .011f}, {0, .012f}}, 16), up(PC_BOLT);
    mag9(b, .040f, .170f, false), up(PC_MAGS);
    shotgunBody(b), up(PC_SHOTGUN, 26, .012f);
    b.st = S(0x7a4726, M_WOOD, .36f);
    {
      std::vector<vec2> w = {{.0125f, -.075f}, {.0200f, -.075f}, {.0235f, -.071f}, {.0240f, -.062f}};
      for (int i = 0; i < 9; i++) {
        const float x = -.056f + i * .0125f;
        w.push_back({.0240f, x});
        w.push_back({.0216f, x + .002f});
        w.push_back({.0216f, x + .0045f});
        w.push_back({.0240f, x + .0065f});
      }
      w.push_back({.0235f, .068f});
      w.push_back({.0195f, .075f});
      w.push_back({.0125f, .075f});
      Kit::lathe(b, {0, 0, 0}, {1, 0, 0}, w, 26);
      b.st = G_BLUE;
      for (int s : {-1, 1}) b.box({-.145f, .004f, s * .0135f}, {.078f, .0050f, .0014f});
    }
    up(PC_PUMP, 8, .010f);
    shell12(b, false), up(PC_SHELL);
    shell12(b, true), up(PC_CASE12);
    b.st = G_BRASS;
    Kit::lathe(b, {0, 0, 0}, {1, 0, 0}, {{0, 0}, {.0046f, 0}, {.0046f, 0}, {.0046f, .0014f}, {.0040f, .0022f}, {.0048f, .0032f}, {.0047f, .0190f}, {.0047f, .0190f}, {.0040f, .0190f}, {.0038f, .004f}}, 12), up(PC_CASE9);
    batBody(b), up(PC_BAT, 40, .016f);
    Arms::saw(b), up(PC_SAW, 44, .016f);
    Arms::link(b, false), up(PC_LINK0);
    Arms::link(b, true), up(PC_LINK1);
    b.st = G_POLY;
    b.cyl({0, 0, -.022f}, {0, 0, .022f}, .0072f, .0072f, 12), up(PC_CORD);
    Arms::launcher(b), up(PC_RPG, 30, .014f);
    Arms::round(b, false), up(PC_ROUND);
    Arms::round(b, true), up(PC_FLYER);
    railBody(b), up(PC_RAIL, 26, .012f);
    b.st = S({.35f, .65f, 1}, M_GLOW, 1, 1);
    for (float x : {.245f, .390f})
      for (int s : {-1, 1})
        for (int i = 0; i < 6; i++) b.cyl({x - .022f + i * .008f, .080f, s * .052f}, {x - .0205f + i * .008f, .080f, s * .052f}, .0256f, .0256f, 20);
    up(PC_COIL);
    b.st = S(0xb3261e, M_PLAIN, .4f);
    b.box({0, .012f, 0}, {.0004f, .0140f, .0009f});
    b.st = G_BLACK;
    b.cyl({.0004f, 0, 0}, {-.0014f, 0, 0}, .0030f, .0030f, 12), up(PC_NEEDLE);
    b.st = S(0xb9bcbe, M_METAL, .2f, 0, .95f);
    b.cyl({0, 0, -.0009f}, {0, 0, .0009f}, .0121f, .0121f, 24);
    label(b, {0, 0, -.0011f}, .0118f, .0118f, -1, tgCoin), up(PC_COIN);
  petrolCan(b), up(PC_CAN);
    b.st = S(0xffffff, M_SIGN, .4f, .4f);
    b.quadUV({0, -.0062f, -.020f}, {0, -.0062f, .020f}, {0, .0062f, .020f}, {0, .0062f, -.020f}, tgExpired), up(PC_FLAG);
    flashStar(b, 3, 1), up(PC_FLASH);
    flashStar(b, 8, 1.7f), up(PC_FLASH2);
  }
  const Look &l = player.look;
  if (len(madeSkin - l.skin) + len(madeCloth - l.top) < .001f && madeLong == longSleeve(l)) return;
  madeSkin = l.skin, madeCloth = l.top, madeLong = longSleeve(l);
  const float lum = dot(l.top, vec3{.3f, .6f, .1f});
  const vec3 cloth = lerpM(l.top, vec3{1, .96f, .90f} * lum, .51f) * .92f;  // what he wears, after a night of this
  gunsWarm();
  for (int k = 0; k < HD_N; k++) {
    handJob[k].wait();
    for (int s = 0; s < 2; s++) {  // 0 the left one, 1 the right one
      m = handRaw[k];
      for (Vtx &v : m.v) {
        float ridges=.5f+.5f*cosf(v.p.x*370.f+v.p.z*115.f);
        float band=smooth(.03f,.022f,v.p.x);
        float palm=smooth(.009f,-.005f,v.p.y);
        float seam=smooth(.0012f,.0002f,fabsf(v.p.x-.031f-v.p.z*.19f));
        vec3 c=lerpM(rgb(0x393834),rgb(0x222527),palm);
        c=lerpM(c,rgb(0x161b1f),band*(.3f+.7f*ridges));
        c=lerpM(c,rgb(0x956137),seam*.85f);
        float sh=v.c[1]/180.f;
        v.c[0]=MB::b8(c.x*sh);v.c[1]=MB::b8(c.y*sh);v.c[2]=MB::b8(c.z*sh);v.c[3]=255;
        v.m[0]=M_RUBBER; v.m[1]=MB::b8(.48f+.16f*palm);v.m[2]=v.m[3]=0;



        if (s) v.p.z = -v.p.z, v.n.z = -v.n.z;
      }
      if (s)
        for (size_t i = 0; i < m.i.size(); i += 3) std::swap(m.i[i + 1], m.i[i + 2]);
      up(PC_HAND0 + k * 2 + s, 12, .008f);
    }
  }
  foreArm(b, madeLong, l.skin, cloth, true), up(PC_SLEEVEL, 10, .013f);
  foreArm(b, madeLong, l.skin, cloth, false), up(PC_SLEEVER, 10, .013f);
}

void gunsReady() { gunsMake(); }

// ---- how each of them behaves ----




















struct Arsenal {
  bool has[AR_N];
  int mag[AR_N], spare[AR_N], last;
  float wait, buf, burst, still;  // until the next shot; a click not yet answered; shots in a row; seconds without a deed
  int loading;                    // 0 no, 1 magazine out, 2 magazine in, 3 bolt; the shotgun counts shells
  bool empty, fired, wound;       // reload with an empty gun; the button has not been let go since the last shot; the bat is drawn back
  float swing, swingT, strike;    // the bat: which way, seconds into it, how hard
  int hitZ[12], hitN;
  bool hitWall, coin;
  float pull;       // seconds since he pulled the cord, -1 at rest
  float lastYaw, lastPitch, lastStep;
  float flash, flashRoll, gore[AR_N], goreHand;
  int flashArm;
  float grit, load, hum, sawTick, shellGone;
  uint32_t shotN;
  Pose loose, looseL;  // a movement was broken off: how far gun and left hand still are from where they belong, and
  float looseT;        // how much of that is left, 1..0
  float wheel, wheelT;
} static ar;
static Rng grng{505};  // looks only

// Everything that moves by itself. Drawn between the last two ticks.
enum { F_SX, F_SY, F_RZ, F_RP, F_RY, F_RR, F_BOB, F_PH, F_RUN, F_LOW, F_DIP, F_AIM, F_SWAP, F_SLIDE, F_PUMP, F_HAM, F_TRIG, F_LOAD, F_SWING, F_WIND, F_INSP, F_REV, F_CHAIN, F_CHARGE, F_VX, F_VY, F_LEAN, F_FWD, F_CORD, F_BUZZ, F_NEEDLE, F_FALL, F_N };
static float fnow[F_N], fwas[F_N], fvel[F_N];
static void spring(int k, float to, float stiff, float dampK, float dt) {
  fvel[k] += ((to - fnow[k]) * stiff - fvel[k] * dampK) * dt;
  fnow[k] += fvel[k] * dt;
}
static float vkP, vkY, vkR, vvP, vvY, vvR;  // the view's own recoil, a spring too

// ---- what flies off ----
struct Casing {
  uint32_t body = 0;
  int kind = 0;
  float t = 0;
};
static const int CASINGS = 48;
static Casing casing[CASINGS];
static int casingAt = 0;
static void eject(int kind, int arm, vec3 p, vec3 v, quat q, vec3 w) {  // kind: a Piece_
  Casing &c = casing[casingAt++ % CASINGS];
  if (c.body) space.remove(c.body);
  phys::Spec s;
  s.layer = phys::DEBRIS;
  s.user = U_CASING;
  s.sub = arm;
  s.friction = .5f, s.bounce = .42f, s.spinDrag = .25f;
  s.v = v, s.w = w;
  const bool mag = kind == PC_MAG9 || kind == PC_MAGS;
  s.mass = mag ? .25f : .012f;
  if (kind == PC_MAG9) c.body = space.box({.020f, .050f, .012f}, p, q, s);
  else if (kind == PC_MAGS) c.body = space.box({.020f, .088f, .012f}, p, q, s);
  else c.body = space.box(kind == PC_CASE12 ? vec3{.028f, .0105f, .0105f} : vec3{.0100f, .0050f, .0050f}, p, q, s);
  c.kind = kind, c.t = 0;
}

struct Rocket {
  bool on = false;
  vec3 p, v, was;
  float t = 0, roll = 0;
};
static const int ROCKETS = 8;
static Rocket rocket_[ROCKETS];

// ---- where a gun is held ----
struct Stance {
  vec3 hip, hipR, aim, aimR;  // in front of the eye, metres and degrees
};
static const Stance ST[AR_N] = {{{.440f, -.128f, .128f}, {66, -14, 0}, {.40f, -.120f, .150f}, {84, 20, 0}},
                                {{.455f, -.138f, .098f}, {1.5f, -3.0f, 0}, {.365f, -.0972f, 0}, {0, 0, 0}},
                                {{.420f, -.158f, .104f}, {1.5f, -3.5f, -2}, {.420f, -.1172f, 0}, {0, 0, 0}},
                                {{.330f, -.146f, .100f}, {1.2f, -2.5f, -1}, {.345f, -.0945f, 0}, {.25f, 0, 0}},
                                {{.360f, -.270f, .240f}, {16, -38, -20}, {.410f, -.235f, .175f}, {12, -30, -24}},
                                {{.330f, -.205f, .135f}, {1, -2, 0}, {.260f, -.1925f, 0}, {0, 0, 0}},
                                {{.360f, -.215f, .125f}, {2, -4, -3}, {.400f, -.268f, .022f}, {2.5f, -.5f, 0}}};
static const float VM_FOV = .93f, VM_S = .30f;  // the lens the guns are drawn through, and how far they are drawn in towards the eye
struct Frame3 {
  vec3 e, f, u, r;
  float wide;
};
static Frame3 frameOf(vec3 eye, vec3 f, float roll, float fov) {
  Frame3 o;
  o.e = eye, o.f = norm(f), o.r = norm(cross(o.f, vec3{0, 1, 0})), o.u = cross(o.r, o.f);
  if (roll != 0) o.u = qrot(qaxis(o.f, roll), o.u), o.r = cross(o.f, o.u);
  o.wide = tanf(fov * .5f) / tanf(VM_FOV * .5f);
  return o;
}
static vec3 toWorld(const Frame3 &o, vec3 p) { return o.e + o.f * p.x + o.u * (p.y * o.wide) + o.r * (p.z * o.wide); }  // at full size, not drawn in

struct Way {
  float t;
  vec3 p, r;
};
template <int N> static Pose along(const Way (&k)[N], float t) {  // smooth through all keys, still at both ends
  if (t <= k[0].t) return {k[0].p, turned(k[0].r)};
  if (t >= k[N - 1].t) return {k[N - 1].p, turned(k[N - 1].r)};
  int i = 0;
  while (t > k[i + 1].t) i++;
  const float h = k[i + 1].t - k[i].t, x = (t - k[i].t) / h, x2 = x * x, x3 = x2 * x;
  auto H = [&](auto get) {
    auto sl = [&](int j) { return j <= 0 || j >= N - 1 ? vec3{0, 0, 0} : (get(j + 1) - get(j - 1)) / (k[j + 1].t - k[j - 1].t); };
    return get(i) * (2 * x3 - 3 * x2 + 1) + sl(i) * ((x3 - 2 * x2 + x) * h) + get(i + 1) * (3 * x2 - 2 * x3) + sl(i + 1) * ((x3 - x2) * h);
  };
  return {H([&](int j) { return k[j].p; }), turned(H([&](int j) { return k[j].r; }))};
}

// Where the elbow of a hand at p hangs: beside the ribs, and it goes along a little.
static vec3 elbowOf(vec3 p, int side, int arm, float cord) {
  const vec3 rest = side ? vec3{.02f, -.46f, .30f} : arm == AR_SAW ? vec3{.08f, -.55f, -.02f - .30f * cord} : vec3{.00f, -.46f, -.26f};
  return rest + (p - vec3{.35f, -.2f, 0}) * .30f;
}
// A fist round the bat, x along it. The forefinger lies towards the barrel, the thumb's side of either hand; the hand turns about the handle with its forearm and
// leans along it as far as a wrist gives, so that it is right all through a swing.
static Pose fistOnBat(const Pose &g, float x, int side) {
  const vec3 A{1, 0, 0}, h = g * vec3{x, 0, 0}, d = qrot(qconj(g.q), norm(h - elbowOf(h, side, AR_BAT, 0)));
  const vec3 fore = qrot(qconj(g.q), norm(vec3{.80f, .30f, side ? -.35f : .35f}));  // for when bat and forearm are in one line
  vec3 f = norm(vec3{0, d.y, d.z} + vec3{0, fore.y, fore.z} * .25f);
  const vec3 back = side ? cross(f, A) : cross(A, f);
  return seat(HD_FIST, {x, 0, 0}, f + A * clampf(d.x * .55f, -.40f, .40f), back);
}
// The whole picture of a moment: where the gun, its parts and both hands are, from the numbers above.
struct Rig {
  Pose gun, left, right, mag;
  int handL = HD_FIST, handR = HD_FIST;
  bool showL = true, magOn = true, shellOn = false, roundIn = true, roundHand = false, coinOn = false;
  Pose shell;
  vec3 muzzle{0, 0, 0}, port{0, 0, 0};
};
static const Way SWING_A[] = {{0, {.440f, -.128f, .128f}, {66, -14, 0}}, {.09f, {.30f, -.13f, .27f}, {38, 78, 40}}, {.19f, {.46f, -.12f, .10f}, {6, 8, 70}}, {.26f, {.42f, -.15f, -.16f}, {-4, -70, 90}}, {.34f, {.34f, -.22f, -.24f}, {2, -104, 80}}, {.50f, {.440f, -.128f, .128f}, {66, -14, 0}}},
                 SWING_B[] = {{0, {.440f, -.128f, .128f}, {66, -14, 0}}, {.10f, {.34f, -.12f, -.16f}, {44, -82, -30}}, {.19f, {.46f, -.13f, .02f}, {4, -4, -60}}, {.26f, {.42f, -.17f, .22f}, {-6, 62, -80}}, {.34f, {.34f, -.23f, .28f}, {4, 92, -70}}, {.50f, {.440f, -.128f, .128f}, {66, -14, 0}}},
                 SWING_C[] = {{0, {.440f, -.128f, .128f}, {66, -14, 0}}, {.12f, {.26f, .02f, .10f}, {132, -6, 0}}, {.20f, {.46f, -.05f, .05f}, {28, -4, 0}}, {.26f, {.48f, -.24f, .02f}, {-38, -4, 0}}, {.34f, {.42f, -.32f, .02f}, {-52, -6, 0}}, {.52f, {.440f, -.128f, .128f}, {66, -14, 0}}};
static float swingLong() { return .50f; }
static Rig rigOf(int arm, const float *f, const Arsenal &ar = under::ar, int rounds = held.mag) {
  Rig o;
  const Stance &s = ST[arm];
  const float aim = smooth(0, 1, f[F_AIM]), hipK = 1 - aim * .88f, L = f[F_LOAD];
  vec3 p = lerpM(s.hip, s.aim, aim), r = lerpM(s.hipR, s.aimR, aim);
  // breath, steps, the drag of the mouse
  const float br = f[F_BUZZ];
  p += vec3{0, .0016f * sinf(br * 1.5f), .0010f * sinf(br * .9f)} * hipK;
  const float ph = f[F_PH], bob = f[F_BOB] * hipK, run_ = f[F_RUN] * (1 - aim);
  p += vec3{.004f * sinf(ph * 2) * bob, -.0070f * fabsf(sinf(ph)) * bob, .0085f * cosf(ph) * bob} * (1 + 1.6f * run_);
  r += vec3{1.1f * sinf(ph * 2) * bob, 1.5f * cosf(ph) * bob, 1.8f * cosf(ph) * bob} * (1 + 1.5f * run_);
  p += vec3{-.012f * f[F_FWD], .0f, -.010f * f[F_LEAN]} * hipK;
  r += vec3{0, 0, 5.0f * f[F_LEAN]} * hipK;
  p += vec3{0, f[F_SY] * .022f, f[F_SX] * -.022f} * (1 - .72f * aim);
  r += vec3{f[F_SY] * 4.2f, f[F_SX] * -5.0f, f[F_SX] * 4.0f} * (1 - .80f * aim);
  p.y -= f[F_DIP] * .055f + .5f * f[F_FALL] * .03f;
  r.x -= f[F_DIP] * 6;
  p += vec3{-.015f, -.012f, -.028f} * (f[F_LOW] * (1 - aim));  // squatting: drawn in and canted
  r.z -= 9 * f[F_LOW] * (1 - aim);
  Pose g;
  if (arm == AR_BAT) {
    g = f[F_SWING] > 0 ? along(ar.swing == 0 ? SWING_A : ar.swing == 1 ? SWING_B : SWING_C, f[F_SWING]) : Pose{p, turned(r)};
    if (f[F_SWING] > 0) {
      const float k = smooth(0, .06f, f[F_SWING]) * smooth(swingLong(), swingLong() - .1f, f[F_SWING]);
      g = mixPose({p, turned(r)}, g, k);
    }
    g = mixPose(g, {{.38f, -.088f, .205f}, turned({94, 22, 8})}, smooth(0, 1, f[F_WIND]));
    g = Pose{{0, 0, 0}, turned(vec3{20, 24, 0} * (-run_ * .7f))} * g;
  } else {
    if (arm >= AR_RPG) {
      r += vec3{-12, -20, 0} * run_, p += vec3{-.05f, -.07f, -.02f} * run_;
    } else {
      r += (arm == AR_PISTOL ? vec3{26, -16, 10} : arm == AR_SAW ? vec3{-8, -26, -10} : vec3{-14, -46, 22}) * run_;
      p += (arm == AR_PISTOL ? vec3{-.06f, -.045f, .01f} : vec3{-.02f, -.050f, -.035f}) * run_;
    }
    g = {p, turned(r)};
  }
  // put away: down and out of sight
  const float sw = smooth(0, 1, f[F_SWAP]);
  g = Pose{vec3{-.06f, -.34f, .03f} * sw, turned(vec3{arm == AR_BAT ? -34.f : -38.f, 14, 18} * sw)} * g;
  // a long look at it when nothing happens
  if (const float t = f[F_INSP]; t > 0 && arm != AR_BAT) {
    static const Way LOOK[] = {{0, {}, {}}, {.7f, {.02f, .045f, -.050f}, {22, -52, -30}}, {1.7f, {.02f, .050f, -.055f}, {26, -60, -36}}, {2.5f, {-.02f, .055f, .010f}, {30, 30, 48}}, {3.6f, {-.02f, .060f, .010f}, {34, 38, 56}}, {4.4f, {}, {}}};
    const Pose q = along(LOOK, t);
    const float big = arm == AR_PISTOL ? 1 : arm == AR_SMG ? .8f : .45f;
    g = {g.p + q.p, qmul(qlerp(quat(), q.q, big), g.q)};
  } else if (t > 0) {
    static const Way SPIN[] = {{0, {}, {}}, {.8f, {.03f, .06f, -.09f}, {-8, -30, -40}}, {2.0f, {.03f, .07f, -.09f}, {-6, -34, -330}}, {3.4f, {.03f, .06f, -.09f}, {-8, -30, -330}}, {4.4f, {}, {0, 0, -360}}};
    const Pose q = along(SPIN, t);
    g = {g.p + q.p, qmul(g.q, q.q)};
  }
  // reloading
  o.mag = {{0, 0, 0}, quat()};
  const Pose rel0 = g;
  const vec3 WELL{-.31f, -.95f, 0};
  float hand = 0, hand2 = 0;  // how far the left hand has gone to the magazine, and to the bolt
  Pose mh, bh;
  switch (arm) {
    case AR_PISTOL: {
      o.handR = HD_TRIGGER, o.handL = HD_CUP;
      o.right = seat(HD_TRIGGER, {-.013f, -.008f, 0}, {.95f, -.30f, -.06f}, {.06f, 0, 1});
      o.left = seat(HD_CUP, {.002f, -.020f, .003f}, {.86f, -.36f, .36f}, {.40f, -.18f, -.92f});
      o.muzzle = {.150f, .0745f, 0}, o.port = {.026f, .083f, .012f};
      if (L > 0) {
        static const Way G[] = {{0, {}, {}}, {.14f, {-.02f, .045f, -.045f}, {14, 12, 24}}, {.30f, {-.02f, .066f, -.056f}, {22, 16, 30}}, {.50f, {-.02f, .062f, -.054f}, {20, 14, 28}}, {.575f, {-.015f, .078f, -.054f}, {26, 14, 28}}, {.68f, {-.02f, .040f, -.040f}, {10, 8, 14}}, {.80f, {-.02f, .020f, -.024f}, {6, 4, 6}}, {1, {}, {}}};
        const Pose q = along(G, L);
        g = {g.p + q.p, qmul(q.q, g.q)};
        const float in = smooth(.36f, .50f, L), seated = smooth(.52f, .565f, L);
        o.mag = Pose{lerpM(lerpM(vec3{-.10f, -.30f, -.10f}, WELL * .105f, in), WELL * (.105f * (1 - seated)), L > .50f ? 1.f : 0.f), turned(vec3{-24, 0, 34} * (1 - in))};
        o.magOn = L < .13f || L > .27f;
        if (L < .13f) o.mag = {{0, 0, 0}, quat()};
        hand = smooth(.05f, .26f, L) * (1 - smooth(.62f, .82f, L));
        mh = o.mag * seat(HD_FIST, {-.010f, -.088f, 0}, {.80f, .10f, .55f}, {.50f, -.20f, -.84f});
      }
      break;
    }
    case AR_SMG: {
      o.handR = HD_TRIGGER, o.handL = HD_FIST;
      o.right = seat(HD_TRIGGER, {-.004f, -.004f, 0}, {.98f, -.16f, -.04f}, {.04f, 0, 1});
      o.left = seat(HD_FIST, {.128f, -.010f, 0}, {.90f, .18f, .34f}, {.36f, -.06f, -.93f});
      o.muzzle = {.250f, .078f, 0}, o.port = {.040f, .090f, .024f};
      if (L > 0) {
        static const Way G[] = {{0, {}, {}}, {.14f, {-.01f, .050f, -.040f}, {16, 8, 22}}, {.45f, {-.01f, .078f, -.050f}, {20, 10, 28}}, {.55f, {-.01f, .096f, -.050f}, {25, 10, 28}}, {.64f, {-.01f, .028f, -.026f}, {10, 4, 6}}, {.78f, {-.02f, .010f, -.020f}, {4, -4, -20}}, {.86f, {-.035f, .008f, -.018f}, {5, -3, -18}}, {1, {}, {}}};
        const Pose q = along(G, L);
        g = {g.p + q.p, qmul(q.q, g.q)};
        const float in = smooth(.33f, .46f, L), seated = smooth(.48f, .54f, L);
        o.mag = Pose{lerpM(lerpM(vec3{-.08f, -.34f, -.10f}, vec3{0, -.180f, 0}, in), vec3{0, -.180f * (1 - seated), 0}, L > .46f ? 1.f : 0.f), turned(vec3{-20, 0, 30} * (1 - in))};
        o.magOn = L < .12f || L > .25f;
        if (L < .12f) o.mag = {{0, 0, 0}, quat()};
        hand = smooth(.04f, .24f, L) * (1 - smooth(.58f, .70f, L));
        mh = o.mag * seat(HD_FIST, {-.002f, -.125f, 0}, {.84f, .12f, .50f}, {.48f, -.16f, -.86f});
        hand2 = smooth(.60f, .72f, L) * (1 - smooth(.86f, .97f, L));
        bh = seat(HD_FIST, {.076f - .055f * f[F_SLIDE], .117f, .002f}, {.42f, -.30f, .86f}, {.10f, .93f, .28f});
      }
      break;
    }
    case AR_SHOTGUN: {
      o.handR = HD_TRIGGER, o.handL = HD_CUP;
      const float px = .440f - .092f * f[F_PUMP];
      o.right = seat(HD_TRIGGER, {-.002f, .006f, 0}, {.90f, -.44f, -.05f}, {.10f, .10f, 1});
      o.left = seat(HD_CUP, {px, .047f, 0}, {.30f, .22f, .93f}, {.06f, -.97f, .22f});
      o.muzzle = {.730f, .0755f, 0}, o.port = {.140f, .072f, .020f};
      g = g * Pose{{0, 0, 0}, turned({-2.5f * f[F_PUMP], 1.5f * f[F_PUMP], 5 * f[F_PUMP]})};
      if (L > 0) {  // tipped over, the gate up; one shell for every whole second of L
        const float in = smooth(0, .8f, L) * (1 - f[F_INSP]);
        g = {g.p + vec3{-.02f, .030f, -.030f} * in, qmul(turned(vec3{22, 10, 46} * in), g.q)};
        const float c = L < 1 ? 0 : L - floorf(L);
        const Pose gate{{.150f, .012f, 0}, turned({6, 0, 0})};
        const float push = smooth(.42f, .72f, c), go_ = smooth(.80f, 1.0f, c), come = smooth(0, .40f, c);
        o.shellOn = L >= 1 && c < .74f && c > .04f;
        vec3 at = lerpM(vec3{.060f, -.20f, -.13f}, vec3{.096f, .004f, 0}, come) + vec3{.052f, .012f, 0} * push;
        at = lerpM(at, vec3{.060f, -.20f, -.13f}, go_);
        o.shell = {at, turned({12 - 8 * push, 0, 0})};
        hand = smooth(.35f, .95f, L);
        mh = Pose{at, quat()} * seat(HD_PINCH, {.018f, -.004f, 0}, {.88f, .30f, .36f}, {.12f, -.93f, -.34f});
        o.handL = hand > .5f ? HD_PINCH : HD_CUP;
        (void)gate;
      }
      break;
    }
    case AR_SAW: {
      const vec3 bz = vec3{f[F_VX], f[F_VY], -f[F_VX]};
      const float cut = f[F_REV];  // into the thick of it, from side to side
      g = {g.p + vec3{.030f, .012f, -.030f + .018f * sinf(br * 6.5f)} * cut, qmul(turned(vec3{-5, 12 + 13 * sinf(br * 6.5f), 4} * cut), g.q)};
      g.p += bz * .0022f;
      g = g * Pose{{0, 0, 0}, turned(bz * .7f)};
      o.right = seat(HD_FIST, {-.016f, .008f, 0}, {.97f, .06f, -.10f}, {.10f, .06f, 1});
      o.left = seat(HD_FIST, {.176f, .163f, .002f}, {.90f, -.40f, .16f}, {.40f, .90f, -.10f});
      o.muzzle = {.62f, .004f, .030f};
      if (const float t = f[F_CORD]; t > 0) {  // one pull at the starter
        static const Way G[] = {{0, {}, {}}, {.22f, {.02f, -.03f, .03f}, {-12, 8, 14}}, {.40f, {.05f, -.055f, .02f}, {-18, 4, 6}}, {.55f, {-.01f, .01f, .03f}, {8, 6, 18}}, {.75f, {.02f, -.02f, .02f}, {-6, 6, 8}}, {1.0f, {}, {}}};
        const Pose q = along(G, t);
        g = {g.p + q.p, qmul(q.q, g.q)};
        const float out = smooth(.36f, .50f, t) * (1 - smooth(.56f, .72f, t));
        o.shell = {vec3{.262f, .093f, -.076f} + vec3{-.12f, .10f, -.13f} * out, quat()};
        hand = smooth(.10f, .32f, t) * (1 - smooth(.72f, .94f, t));
        mh = Pose{o.shell.p, quat()} * seat(HD_FIST, {0, 0, 0}, {.40f, -.35f, .85f}, {-.60f, .60f, -.50f});
      } else
        o.shell = {{.262f, .093f, -.076f}, quat()};
      if (L > 0) {  // on its side, the cap up, and a can to it
        static const Way G[] = {{0, {}, {}}, {.16f, {.01f, .055f, -.045f}, {-4, 14, 34}}, {.30f, {.02f, .085f, -.070f}, {-8, 22, 52}}, {.50f, {.02f, .088f, -.070f}, {-9, 23, 54}}, {.74f, {.02f, .084f, -.068f}, {-7, 21, 52}}, {.90f, {.0f, .02f, -.01f}, {-2, 4, 12}}, {1, {}, {}}};
        const Pose q = along(G, L);
        g = {g.p + q.p, qmul(q.q, g.q)};
        const float in = smooth(.10f, .30f, L) * (1 - smooth(.76f, .94f, L)), pour = smooth(.28f, .36f, L) * (1 - smooth(.70f, .78f, L));
        o.mag = {lerpM(vec3{-.16f, -.34f, -.34f}, vec3{.090f, .010f, -.062f - .030f * (1 - pour)}, in), turned(vec3{lerpM(-30.f, 8.f + 2.5f * sinf(L * 40) * pour, in), 10, 0})};
        o.roundHand = L > .06f && L < .95f;
        hand = smooth(.02f, .12f, L) * (1 - smooth(.88f, 1, L));
        mh = o.mag * seat(HD_FIST, {-.070f, .055f, -.150f}, {.25f, .10f, .95f}, {-.95f, 0, .28f});
      }
      break;
    }
    case AR_RPG: {
      o.handR = HD_TRIGGER, o.handL = HD_CUP;
      o.right = seat(HD_TRIGGER, {-.010f, .002f, 0}, {.96f, -.24f, -.05f}, {.05f, 0, 1});
      o.left = seat(HD_CUP, {.150f, .118f, 0}, {.34f, .30f, .89f}, {.10f, -.95f, .28f});
      o.muzzle = {.60f, .118f, 0};
      o.roundIn = L <= 0 ? rounds > 0 : L > .62f;
      if (L > 0) {
        static const Way G[] = {{0, {}, {}}, {.16f, {.03f, -.045f, -.040f}, {-4, -18, 6}}, {.34f, {.02f, -.040f, -.060f}, {8, -30, 12}}, {.58f, {-.01f, -.030f, -.060f}, {9, -30, 12}}, {.66f, {-.07f, -.030f, -.055f}, {10, -28, 10}}, {.80f, {.0f, -.030f, -.030f}, {-2, -12, 4}}, {1, {}, {}}};
        const Pose q = along(G, L);
        g = {g.p + q.p, qmul(q.q, g.q)};
        const float in = smooth(.24f, .52f, L), push = smooth(.54f, .64f, L);
        const vec3 seat_{LAUNCH_X, LAUNCH_Z, 0};
        o.shell = {lerpM(vec3{.10f, -.30f, -.16f}, seat_ + vec3{.085f * (1 - push), 0, 0}, in), turned(vec3{34, -20, 0} * (1 - in))};
        o.roundHand = L > .14f && L <= .62f;
        hand = smooth(.02f, .16f, L) * (1 - smooth(.70f, .90f, L));
        mh = o.shell * seat(HD_CUP, {.210f, -.012f, 0}, {.30f, .28f, .90f}, {.10f, -.95f, .28f});
      }
      break;
    }
    case AR_RAIL: {
      o.handR = HD_TRIGGER, o.handL = HD_CUP;
      const float c = f[F_CHARGE];
      g.p += vec3{f[F_VX] * .0016f - .020f * c, f[F_VY] * .0016f, 0} * c;
      o.right = seat(HD_TRIGGER, {-.016f, -.006f, 0}, {.95f, -.28f, -.05f}, {.05f, 0, 1});
      o.left = seat(HD_CUP, {.385f, .022f, 0}, {.32f, .24f, .92f}, {.08f, -.96f, .26f});
      o.muzzle = {.706f, .108f, 0};
      if (L > 0) {  // a quarter into the meter, and a turn of the handle
        static const Way G[] = {{0, {}, {}}, {.18f, {.0f, .010f, -.040f}, {-6, 16, -10}}, {.55f, {.0f, .014f, -.044f}, {-7, 18, -12}}, {.62f, {.004f, .010f, -.044f}, {-8, 18, -10}}, {.80f, {0, .012f, -.040f}, {-6, 15, -8}}, {1, {}, {}}};
        const Pose q = along(G, L);
        g = {g.p + q.p, qmul(q.q, g.q)};
        const vec3 slot_{.088f, .108f, .020f};
        const float in = smooth(.18f, .44f, L), push = smooth(.46f, .56f, L), turn = smooth(.60f, .66f, L);
        vec3 at = lerpM(vec3{-.02f, -.16f, -.14f}, slot_ - vec3{.024f, 0, 0}, in) + vec3{.022f, 0, 0} * push;
        at = lerpM(at, vec3{.060f, .112f, -.022f}, turn);
        o.shell = {at, turned(vec3{0, 0, 90 * sinf(PI * smooth(.66f, .80f, L))})};
        o.coinOn = L > .10f && L < .55f;
        hand = smooth(.02f, .18f, L) * (1 - smooth(.82f, .98f, L));
        o.handL = hand > .5f ? HD_PINCH : HD_CUP;
        mh = o.shell * seat(HD_PINCH, {-.012f, 0, 0}, {.72f, .30f, .62f}, {-.10f, .84f, -.52f});
      }
      break;
    }
    default:  // the bat: both fists on the tape
      o.right = fistOnBat(g, .002f, 1);
      o.left = fistOnBat(g, -.082f, 0);
      o.muzzle = {.62f, 0, 0};
  }
  (void)rel0;
  // recoil goes on top of everything
  g = Pose{{-f[F_RZ], f[F_RZ] * .10f, 0}, quat()} * g * Pose{{0, 0, 0}, turned({f[F_RP], f[F_RY], f[F_RR]})};
  if (hand > 0) {
    if (hand > .5f && arm <= AR_SMG) o.handL = HD_FIST;
    o.left = mixPose(o.left, mh, hand);
  }
  if (hand2 > 0) o.left = mixPose(o.left, bh, hand2);
  o.gun = g;
  if (ar.looseT > 0) {
    const float k = smooth(0, 1, ar.looseT);
    o.gun = mixPose({{0, 0, 0}, quat()}, ar.loose, k) * g;
    o.left = mixPose({{0, 0, 0}, quat()}, ar.looseL, k) * o.left;
  }
  return o;
}
static Rig rigNow() { return rigOf(held.arm, fnow); }
static Pose back(const Pose &a) { return {qrot(qconj(a.q), -a.p), qconj(a.q)}; }
template <class F> static void breakOff(F change) {  // change ends a movement half-way: nothing jumps, what is left of it fades in a tenth of a second
  const Rig a = rigNow();
  change();
  ar.looseT = 0;
  const Rig b = rigNow();
  ar.loose = a.gun * back(b.gun), ar.looseL = a.left * back(b.left), ar.looseT = 1;
  for (int k : {F_LOAD, F_INSP, F_SWING}) fwas[k] = fnow[k];
}
float gunZoom() { return IRON[held.arm].zoom; }
static Frame3 frameNow() { return frameOf(me.eye(), me.look(), me.kickR, me.fov * lerpM(1, gunZoom(), smooth(0, 1, held.aim))); }
static vec3 muzzleAt(const Rig &r, const Frame3 &w) {  // in the world at full size, but never beyond a wall
  const vec3 p = toWorld(w, r.gun * r.muzzle), d = p - w.e;
  phys::Hit h;
  const float l = len(d);
  if (space.ray(w.e, d / l, l + .05f, phys::ON_SOLID, h, me.body)) return w.e + d * (std::max(.12f, h.t - .08f) / l);
  return p;
}

// ---- what a shot does ----
static void addGore(int arm, float k) {
  ar.gore[arm] = std::min(3.f, ar.gore[arm] + k);
  ar.goreHand = std::min(3.f, ar.goreHand + k * .6f);
}
static float fallOff(const GunSpec &g, float t) { return lerpM(1, g.low, sat((t - g.full) / std::max(.1f, g.none - g.full))); }
static void hitThing(const phys::Hit &h, vec3 d, int arm, float power, float knock) {
  if (h.layer == phys::LIMB || h.user == U_GIB || h.user == U_ZED) {
    fxBlood(h.p, d, .6f * power);
    space.push(h.id, d * knock, h.p);
    return;
  }
  if (h.user == U_TRAIN) trainShot(h, d, arm, power);
  else if (h.user != U_CASING) stationShot(h, d, arm, power);
  if (h.layer != phys::STATIC && h.layer != phys::MOVER) space.push(h.id, d * (knock * .35f), h.p);
}
static vec3 strew(vec3 d, float a) {  // d, astray by up to a radians, more often a little than a lot
  if (a <= 0) return d;
  const vec3 u = norm(cross(d, fabsf(d.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0})), v = cross(d, u);
  const float t = rnd.r(0, TAU), r = a * sqrtf(rnd.f()) * rnd.r(.55f, 1);
  return norm(d + u * (cosf(t) * r) + v * (sinf(t) * r));
}
static vec3 bullet(vec3 o, vec3 d, int arm, float scale = 1) {  // returns where it ended
  const GunSpec &g = IRON[arm];
  phys::Hit h;
  const bool wall = space.ray(o, d, 95, phys::ON_SOLID | phys::ON_DEBRIS | phys::ON_LIMB, h, me.body);
  const float reach = wall ? h.t : 95;
  float at = 0, k = 1;
  for (int n = 0; n <= g.pierce && at < reach; n++) {
    ZHit z;
    if (!hordeRay(o + d * at, d, reach - at, z) || z.z < 0) break;
    const float t = at + z.t, crit = rnd.chance(st.crit) ? 2.f : 1.f;
    hordeHurt(z, g.dmg * st.damage * fallOff(g, t) * k * crit * scale, d * (g.knock * k * scale) + vec3{0, g.knock * .08f, 0}, arm);
    if (t < 1.6f) addGore(arm, .05f);
    k *= g.pierce > 3 ? .97f : .65f;
    if (n == g.pierce) return z.p;
    at = t + .40f;
  }
  if (!wall) return o + d * 95;
  hitThing(h, d, arm, g.power * scale * lerpM(.6f, 1.f, fallOff(g, h.t)), g.knock * scale);
  const float graze = 1 - fabsf(dot(h.n, d));
  if (h.layer == phys::STATIC && arm != AR_RAIL && rnd.f() < graze * .5f) {  // glances off
    const vec3 b = norm(d - h.n * (2 * dot(d, h.n)) + rnd.dir() * .12f);
    fxSparks(h.p, b, 1);
    phys::Hit q;
    space.ray(h.p + b * .05f, b, 14, phys::ON_SOLID, q);
    fxTracer(h.p, h.p + b * std::min(q.t, 14.f), arm);
    if (rnd.chance(.6f)) noiseAt(SX_RICO1, h.p, .45f);
  }
  return h.p;
}
static void boom(vec3 p) {
  const float r = 4.7f * st.rocketR;
  stationBlast(p, r, 1);
  trainBlast(p, r, 1);
  hordeBlast(p, r, IRON[AR_RPG].dmg * st.damage, 15, AR_RPG);
  space.blast(p, r * 1.35f, 240, .45f);
  fxBlast(p, r);
  noiseAt(SX_ROCKETBANG, p, 1.6f);
  const vec3 d = me.p + vec3{0, .9f, 0} - p;
  const float l = len(d), k = sat(1 - l / (r * 1.1f));
  me.shake = std::max(me.shake, 1.4f * sat(1.2f - l / 26));
  if (k <= 0) return;
  phys::Hit h;
  const bool behind = space.ray(p, d / std::max(l, .01f), l - .3f, phys::ON_STATIC | phys::ON_MOVER, h, me.body);
  const float q = k * (behind ? .25f : 1);
  hurtMe(58 * q, p, -1);
  me.v += norm(d + vec3{0, .45f, 0}) * (12.5f * q);  // hop, look down, fire: up he goes
  me.ground = false;
  me.kickR += rnd.r(-.12f, .12f) * q, me.kickP += .10f * q;
}
static gunplay::Stance handling(float charge=1) {
  return {fnow[F_AIM],len(flat(me.v)),me.crouch,!me.ground,st.recoil,charge};
}
static void recoil(int arm,float k=1) {
  gunMotion.kick(handling(k));
  const auto &p=gunplay::tune(responseKind(arm));
  float scale=sqrtf(st.recoil*k)*lerpM(1,.74f,fnow[F_AIM]);
  fvel[F_RZ]+=p.push*31*scale;
  fvel[F_RP]+=p.tilt*27*scale;
  fvel[F_RY]+=gunMotion.side*p.tilt*8*scale;
  fvel[F_RR]+=gunMotion.side*p.tilt*11*scale;
  if (arm == AR_SHOTGUN) me.shake = std::max(me.shake, .28f);
  if (arm == AR_RAIL) me.shake = std::max(me.shake, .55f * k);
  if (arm == AR_RPG) me.shake = std::max(me.shake, .40f);
}
static void fire(int arm, float k = 1) {
  const GunSpec &g = IRON[arm];
  if(gunMotion.weapon!=responseKind(arm))gunMotion.reset(responseKind(arm));
  const vec3 o=me.eye(), aim=gunMotion.direction(me.look());
  const Frame3 w=frameOf(o,aim,me.kickR+gunMotion.angles().z,me.fov*lerpM(1,gunZoom(),smooth(0,1,held.aim)));
  const Rig r=rigNow();
  const vec3 mz=muzzleAt(r,w);
  held.mag = --ar.mag[arm];
  ar.shotN++;
  held.t = 0;
  ar.still = 0;
  me.grab = std::max(0.f, me.grab - (arm == AR_SHOTGUN ? .5f : .12f));
  const float sp=gunMotion.cone(handling(k));
  const vec3 d=(arm==AR_RPG || arm==AR_RAIL)?gunMotion.deviate(aim,sp):aim;
  if (arm == AR_RPG) {
    phys::Hit h;
    space.ray(o, d, 90, phys::ON_SOLID, h, me.body);
    const vec3 to = o + d * std::max(h.t < 90 ? h.t : 90.f, 5.f);
    Rocket *q = &rocket_[0];
    for (Rocket &c : rocket_)
      if (!c.on) {
        q = &c;
        break;
      } else if (c.t > q->t) q = &c;
    *q = Rocket();
    q->on = true, q->p = q->was = mz, q->v = norm(to - mz) * 24;
    snd.play(SX_LAUNCH, 1, 0, rnd.r(.96f, 1.04f));
    const vec3 tail = toWorld(w, r.gun * vec3{NOZZLE_X, .118f, 0});  // nobody stands behind him
    fxSteam(tail, -d, 3);
    hordeBlast(tail - d * 1.0f, 1.9f, 60, 9, AR_RPG);
    space.blast(tail - d * .8f, 2.6f, 60);
  } else if (arm == AR_RAIL) {
    const vec3 end = bullet(o,d,arm,k);
    vec3 c[24];
    int n = hordeArc(o, d, 60, g.dmg * .55f * st.damage * k, c, 24);
    if (n >= 2) c[0] = mz, fxArc(c, n);
    c[0] = mz, c[1] = end;
    fxArc(c, 2);
    fxTracer(mz, end, arm);
    snd.play(SX_RAILSHOT, 1, 0, lerpM(1.25f, 1, k));
    noiseAt(SX_ARC, end, .8f);
  } else {
    for (int i = 0; i < g.shots; i++) {
      vec3 e = d;
      if (g.shots > 1) {  // one in the middle, the others in a ring, so that no two shots are quite alike and none is empty
        const vec3 a = strew(d, sp * .28f);
        const float t = TAU * (i + rnd.r(-.35f, .35f)) / (g.shots - 1), q = i ? sp * rnd.r(.45f, 1) : 0;
        e = norm(a + w.r * (cosf(t) * q) + w.u * (sinf(t) * q));
      } else e = strew(d, sp);
      const vec3 end = bullet(o, e, arm);
      fxTracer(mz, end, arm);
    }
    if (arm == AR_PISTOL) snd.play(SX_PISTOL9, .66f, 0, rnd.r(.97f, 1.03f));
    if (arm == AR_SMG) snd.play(SX_SMG9, .44f, 0, rnd.r(.96f, 1.04f));
    if (arm == AR_SHOTGUN) snd.play(SX_PUMP, .84f, 0, rnd.r(.97f, 1.03f));
  }
  fxMuzzle(mz, d, arm);
  recoil(arm, k);
  ar.flash = arm == AR_RAIL ? .09f : .042f, ar.flashRoll = rnd.r(0, TAU), ar.flashArm = arm;
  ar.burst++;
  if (arm == AR_PISTOL || arm == AR_SMG) {
    const vec3 p = toWorld(w, r.gun * r.port), v = me.v + w.r * rnd.r(1.7f, 2.7f) + w.u * rnd.r(1.2f, 2.3f) - w.f * rnd.r(-.2f, .8f);
    eject(PC_CASE9, arm, p, v, qbasis(w.f, w.u), rnd.dir() * rnd.r(10, 34));
    held.heat = std::min(1.f, held.heat + (arm == AR_SMG ? .034f : .05f));
  }
}
static void punchline(const ZHit &z, vec3 push, float dmg) {  // wood meets head
  Zed &q = zed[z.z];
  const bool was = q.dead;
  hordeHurt(z, dmg, push, AR_BAT);
  if (z.part == ZP_HEAD && q.on && (q.dead || ar.strike > 1.5f) && !was && !(q.gone & 1 << ZP_HEAD) && q.kind != Z_BOSS && q.kind != Z_BRUTE) zedGib(q, ZP_HEAD, norm(push + vec3{0, len(push) * .45f, 0}), 2 + ar.strike * 1.6f);
  fxBlood(z.p, norm(push), 1.6f * ar.strike);
  snd.play(SX_BATFLESH, .95f, 0, (z.part == ZP_HEAD ? 1.06f : .95f) * rnd.r(.96f, 1.04f));
  addGore(AR_BAT, .24f * ar.strike);
  me.shake = std::max(me.shake, .30f * ar.strike);
  me.grab = std::max(0.f, me.grab - .5f);
  ar.swingT -= .035f;  // the blow is felt
  if(ar.hitN==1)gunMotion.contact(1.f);
}
static void swingTick(float dt) {
  if (ar.swing < 0) return;
  const float t0 = ar.swingT, rate = sqrtf(st.rate);
  ar.swingT += dt * rate;
  const float t1 = ar.swingT;
  fnow[F_SWING] = std::max(t1, .001f);
  if (t0 < .10f && t1 >= .10f) snd.play(SX_SWING, .75f, 0, ar.strike > 1.5f ? .8f : rnd.r(.95f, 1.1f));
  const float a0 = sat((t0 - .10f) / .16f), a1 = sat((t1 - .10f) / .16f);
  if (a1 > a0) {
    const int s = (int)ar.swing;
    const vec3 e = me.eye(), F = me.look(), Rr = yawDir(me.yaw + PI / 2);
    const float from = s == 0 ? 1.15f : -1.15f, A0 = lerpM(from, -from, a0), A1 = lerpM(from, -from, a1), reach = 2.15f;
    for (int i = 0; i < ZMAX && ar.hitN < 12; i++) {
      Zed &z = zed[i];
      if (!z.on || z.dead) continue;
      bool had = false;
      for (int k = 0; k < ar.hitN; k++) had |= ar.hitZ[k] == i;
      if (had) continue;
      const bool noHead = z.gone & 1 << ZP_HEAD;
      const vec3 hd = z.sk.j[noHead ? J_CHEST : J_HEAD], ch = z.sk.j[J_CHEST], c = lerpM(ch, hd, .5f) - e;
      const float l = len(flat(c)) - .22f * z.scale;
      if (l > reach || c.y > 1.6f || c.y < -1.9f) continue;
      const float yaw_ = atan2f(dot(c, Rr), dot(c, yawDir(me.yaw))), lo = std::min(A0, A1) - .06f, hi = std::max(A0, A1) + .06f;
      if (s < 2 ? yaw_ < lo || yaw_ > hi : fabsf(yaw_) > .5f || a1 < .4f) continue;
      phys::Hit w;
      if (space.ray(e, norm(c), len(c) - .3f, phys::ON_STATIC | phys::ON_MOVER, w, me.body)) continue;
      ar.hitZ[ar.hitN++] = i;
      ZHit h;
      h.z = i;
      const float up = -asinf(clampf(F.y, -1, 1)), ph = -atan2f(hd.y - e.y, std::max(.3f, len(flat(hd - e)))), pc = -atan2f(ch.y - e.y, std::max(.3f, len(flat(ch - e))));
      h.part = !noHead && (fabsf(up - ph) <= fabsf(up - pc) + .10f || s == 2) ? ZP_HEAD : ZP_CHEST;
      const vec3 at = h.part == ZP_HEAD ? hd : ch;
      h.t = len(at - e), h.n = norm(e - at), h.p = at + h.n * .10f;
      const vec3 way = s == 2 ? norm(flat(F)) * .7f + vec3{0, -.5f, 0} : Rr * (s == 0 ? -.75f : .75f) + norm(flat(F)) * .75f + vec3{0, .30f, 0};
      const float left = 1.f / (1 << std::min(ar.hitN - 1, 3));  // each of them takes half of what is left in the swing
      punchline(h, norm(way) * (IRON[AR_BAT].knock * ar.strike), IRON[AR_BAT].dmg * ar.strike * left * st.damage * (rnd.chance(st.crit) ? 2 : 1));
    }
    if (!ar.hitWall && !ar.hitN && (s == 2 ? a1 > .6f : a0 <= .5f && a1 >= .5f)) {  // nobody there: the wall, then
      phys::Hit h;
      if (space.ray(e, F, 1.9f, phys::ON_SOLID | phys::ON_LIMB, h, me.body)) {
        ar.hitWall = true;
        const vec3 d = norm(F + Rr * (s == 0 ? -.5f : s == 1 ? .5f : 0));
        hitThing(h, d, AR_BAT, IRON[AR_BAT].power * ar.strike, IRON[AR_BAT].knock * ar.strike);
        snd.play(SX_BATSTONE, .8f, 0, rnd.r(.95f, 1.05f));
        fxSparks(h.p, h.n, .5f);
        me.shake = std::max(me.shake, .25f * ar.strike);
        fvel[F_RZ] += .8f, fvel[F_RP] += 160;
        ar.swingT -= .03f;
      gunMotion.contact(.86f);
      }
    }
  }
  if (t1 >= swingLong()) ar.swing = -1, fnow[F_SWING] = 0;
}
static void sawTick(bool pull, float dt) {
  float &tank = held.fuel;
  if (ar.pull >= 0) {
    const float t0 = ar.pull;
    ar.pull += dt / .95f;
    fnow[F_CORD] = std::min(1.f, ar.pull);
    if (t0 < .36f && ar.pull >= .36f) snd.play(SX_SAWSTART, .9f);
    if (t0 < .50f && ar.pull >= .50f) held.running = tank > 0, held.rev = 1, me.shake = std::max(me.shake, .12f);
    if (ar.pull >= 1) ar.pull = -1, fnow[F_CORD] = 0;
  }
  if (held.running && tank <= 0) held.running = false, snd.play(SX_BACKFIRE, .5f);
  const bool cut_ = held.running && pull && ar.pull < 0;
  if (pull && !held.running && ar.pull < 0 && tank > 0) ar.pull = 0;
  fnow[F_REV] = damp(fnow[F_REV], cut_ ? 1.f : 0.f, 9, dt);
  held.rev = damp(held.rev, held.running ? cut_ ? 1.f : .12f : 0, cut_ ? 16 : 7, dt);
  if (held.running) tank = std::max(0.f, tank - dt / (st.fuel * (cut_ ? 42 : 420)));
  float bite = 0;
  if (cut_ && held.rev > .5f) {
    const vec3 o = me.eye() - vec3{0, .14f, 0}, d = me.look();
    ar.sawTick -= dt * st.rate;
    if (ar.sawTick <= 0) {
      ar.sawTick += IRON[AR_SAW].gap;
      if (const int n = hordeSaw(o, d, 2.3f, IRON[AR_SAW].dmg * st.saw * st.damage)) {
        ar.hum = .12f;
        addGore(AR_SAW, .03f * n);
        me.grab = std::max(0.f, me.grab - .10f);
        fxBlood(o + d * .9f, norm(-d + vec3{0, .8f, 0} + rnd.dir() * .5f), 1.1f);
        me.shake = std::max(me.shake, .20f);
      }
    }
    if (ar.hum > 0) bite = 1;
    phys::Hit h;
    if (space.ray(o, d, 1.55f, phys::ON_SOLID | phys::ON_LIMB, h, me.body)) {
      bool in = true;
      if (h.user == U_TRAIN) in = trainSaw(h, d, dt);
      else if (h.layer == phys::LIMB) fxBlood(h.p, -d, .7f), space.push(h.id, d * 2, h.p);
      else in = stationSaw(h, d, dt);
      bite = std::max(bite, in ? .85f : .4f);
      if (rnd.chance(dt * 14)) fxSparks(h.p, norm(h.n + vec3{0, .6f, 0} - yawDir(me.yaw) * .5f), .7f);
      me.shake = std::max(me.shake, .13f);
      if (h.layer == phys::PROP) space.push(h.id, d * (30 * dt), h.p);
    }
  }
  ar.hum -= dt;
  held.bite = damp(held.bite, bite, 12, dt);
  fnow[F_CHAIN] += dt * (held.running ? .25f + 9 * held.rev * (1 - .35f * held.bite) : 9 * held.rev) * (held.rev > .2f);
  const float buzz = held.running ? .30f + .35f * held.rev + 1.1f * held.bite : 0;
  fnow[F_VX] = rnd.r(-1, 1) * buzz, fnow[F_VY] = rnd.r(-1, 1) * buzz;
  spring(F_RP, held.bite * 2.2f - (cut_ ? 3.f : 0.f), 160, 16, dt);
  spring(F_RZ, held.bite * .03f - (cut_ ? .07f : 0.f), 160, 17, dt);
  if (held.running) noiseSaw(held.rev, held.bite);
  ar.mag[AR_SAW] = held.mag = (int)ceilf(tank * 100);
}

// ---- the parts others call ----
static void bring(int a) {
  if (a < 0 || a >= AR_N || !gunsHas(a) || a == held.want) return;
  held.want = a == held.arm ? -1 : a;
}
static int spareMost(int a) { return a == AR_RPG ? std::max(IRON[a].most - 3 + st.rockets, 1) : IRON[a].most; }
void gunsOpen() {
  gunsMake();
  ar = Arsenal();
  ar.swing = ar.pull = -1;
  ar.last = AR_BAT;
  front.wheel = 0;
  for (Casing &c : casing) c = Casing();
  for (Rocket &r : rocket_) r = Rocket();
  for (int i = 0; i < F_N; i++) fnow[i] = fwas[i] = fvel[i] = 0;
  vkP = vkY = vkR = 0;
  held = Held();
  gunMotion.reset(responseKind(held.arm));
  held.arm = LCLine::ride==2?AR_SMG:(career.arms & 1u << AR_PISTOL ? AR_PISTOL : AR_BAT);
  for (int a = 0; a < AR_N; a++) {
    ar.has[a] = LCLine::ride==2 || (career.arms >> a & 1);
    ar.mag[a] = gunMag(a), ar.spare[a] = IRON[a].start;
  }
  ar.spare[AR_RPG] = std::min(spareMost(AR_RPG), st.rockets + 1);
  ar.lastYaw = me.yaw, ar.lastPitch = me.pitch;
  held.mag = ar.mag[held.arm], held.spare = gunSpare(held.arm);
  fnow[F_SWAP] = fwas[F_SWAP] = 1;
}
void gunsGive(int a) {
  if (a < 0 || a >= AR_N) return;
  if (!ar.has[a]) ar.mag[a] = gunMag(a), ar.spare[a] = std::max(ar.spare[a], IRON[a].start);
  ar.has[a] = true;
  bring(a);
}
bool gunsHas(int a) { return a >= 0 && a < AR_N && (ar.has[a] || career.arms >> a & 1); }
void gunsRefill(float share) {
  for (int a = 0; a < AR_N; a++) {
    const int most = spareMost(a);
    if (a != AR_PISTOL && a != AR_BAT) ar.spare[a] = std::min(most, ar.spare[a] + (int)ceilf(most * sat(share)));
    if (share >= .99f && a != held.arm) ar.mag[a] = std::max(ar.mag[a], gunMag(a));
  }
  held.fuel = std::min(1.f, held.fuel + share);
  held.spare = gunSpare(held.arm);
}
const char *gunName(int a) { return a >= 0 && a < AR_N ? IRON[a].name : ""; }
int gunMag(int a) { return a == AR_BAT ? 0 : a == AR_SAW ? 100 : a == AR_RPG ? 1 : (int)(IRON[a].mag * st.mag + .5f); }
int gunSpare(int a) { return a == AR_PISTOL ? 999 : a == AR_BAT ? 0 : ar.spare[a]; }
float gunSpread() {
  if(held.arm!=AR_SAW && held.arm!=AR_BAT && gunMotion.weapon==responseKind(held.arm))
    return gunMotion.cone(handling(held.arm==AR_RAIL?sat(held.charge):1));
  const GunSpec &g = IRON[held.arm];
  const float move = sat(len(flat(me.v)) / 6), air = me.ground ? 0.f : 1.f;
  float s = lerpM(g.hip * (1 + .9f * move + 1.2f * air) * (me.crouch ? .7f : 1), g.aim * (1 + .8f * move + 2 * air), fnow[F_AIM]);
  if (held.arm != AR_SHOTGUN) s += g.hip * .09f * std::min(ar.burst, 14.f) * lerpM(1, .35f, fnow[F_AIM]);
  return s;
}

static void startLoad() {
  const int a = held.arm;
  if (ar.loading || a == AR_BAT || held.want >= 0 || fnow[F_SWAP] > .4f) return;
  if (a == AR_SAW) {
    if (held.fuel < .98f && ar.spare[a] > 0 && ar.pull < 0) ar.loading = 1, ar.load = 0, held.running = false, fnow[F_LOAD] = fwas[F_LOAD] = .001f, fnow[F_INSP] = 0;
    return;
  }
  if (ar.mag[a] >= gunMag(a) || gunSpare(a) <= 0 || (a == AR_SHOTGUN && ar.wait > .12f)) return;
  ar.loading = 1, ar.empty = ar.mag[a] <= 0, fnow[F_LOAD] = fwas[F_LOAD] = .001f;
  fnow[F_INSP] = 0;
  held.charge = 0;
}
static void stopLoad() { ar.loading = 0, ar.coin = false, fnow[F_LOAD] = 0, held.reloadT = -1; }
static void loadTick(float dt) {
  if (!ar.loading) return;
  const int a = held.arm;
  const GunSpec &g = IRON[a];
  float &L = fnow[F_LOAD];
  const float was = L;
  auto at = [&](float t) { return was < t && L >= t; };
  if (a == AR_SHOTGUN) {
    if (ar.loading == 3) {  // rolls back; if it was empty, one goes up the spout
      if ((L -= dt / .24f) <= 0) {
        stopLoad();
        if (ar.empty) ar.shellGone = 1, ar.wait = .46f;
      }
      return;
    }
    L += dt * (L < 1 ? 1 / .30f : 1 / g.load) * st.reload;
    held.reloadT = L;
    const float c = L - floorf(L), c0 = was - floorf(was);
    if (L >= 1 && c0 < .70f && c >= .70f) {
      ar.mag[a]++, ar.spare[a]--;
      snd.play(SX_SHELLIN, .75f, 0, rnd.r(.96f, 1.05f));
      fvel[F_RP] += 40, fvel[F_RZ] -= .25f;
    }
    const bool full = L >= 2 && floorf(L) > floorf(was) && (ar.mag[a] >= gunMag(a) || ar.spare[a] <= 0);
    if (full || (ar.coin && c < .70f))  // he wants to shoot: a shell that is not in yet goes back into his pocket
      breakOff([&] { ar.loading = 3, L = std::min(L, .999f), ar.coin = false; });
    return;
  }
  const float T = g.load * (ar.empty ? 1.12f : 1);
  L = std::min(1.f, L + dt / T * st.reload);
  held.reloadT = L;
  if (a == AR_SAW) {  // a can on the belt, its spout in the tank
    if (at(.12f)) snd.play(SX_CLICK, .5f, 0, .8f);
    if (at(.30f)) ar.spare[a]--, snd.play(SX_SPRAY, .3f, 0, .7f);
    if (L > .30f) held.fuel = std::max(held.fuel, smooth(.28f, .74f, L));
    if (at(.55f)) snd.play(SX_SPRAY, .25f, 0, .8f);
    if (L >= 1) stopLoad(), ar.pull = 0;
    return;
  }
  const Frame3 w = frameNow();
  if (a == AR_PISTOL || a == AR_SMG) {
    if (at(.10f)) snd.play(SX_MAGOUT, .7f, 0, a == AR_PISTOL ? 1.05f : .92f);
    if (at(.125f)) {  // the old one falls out
      const Rig r = rigNow();
      const vec3 dn = qrot(r.gun.q, a == AR_PISTOL ? vec3{-.31f, -.95f, 0} : vec3{0, -1, 0});
      const vec3 p = toWorld(w, r.gun * vec3{a == AR_PISTOL ? -.03f : 0.f, -.11f, 0}), v = w.f * dn.x + w.u * dn.y + w.r * dn.z;
      eject(a == AR_PISTOL ? PC_MAG9 : PC_MAGS, a, p, me.v + v * 1.7f, qbasis(w.f, w.u), rnd.dir() * 3);
    }
    if (at(.53f)) {
      const int want = gunMag(a), take = a == AR_PISTOL ? want : std::min(want - ar.mag[a], ar.spare[a]);
      if (a == AR_PISTOL) ar.mag[a] = want;
      else ar.mag[a] += take, ar.spare[a] -= take;
      snd.play(SX_MAGIN, .85f, 0, a == AR_PISTOL ? 1.05f : .92f);
      fvel[F_RP] += 60, fvel[F_RZ] += .2f;
      if (ar.gore[a] > .5f) ar.gore[a] -= .02f;
    }
    if (a == AR_PISTOL && ar.empty && at(.68f)) snd.play(SX_SLIDE, .75f), fvel[F_RP] -= 70, fvel[F_RZ] -= .35f;
    if (a == AR_SMG && at(.74f)) snd.play(SX_SLIDE, .7f, 0, .85f);
    if (a == AR_SMG && at(.84f)) fvel[F_RZ] -= .3f;
  }
  if (a == AR_RPG) {
    if (at(.10f)) snd.play(SX_CLICK, .5f, 0, .7f);
    if (at(.60f)) ar.mag[a] = 1, ar.spare[a]--, snd.play(SX_MAGIN, .95f, 0, .62f), fvel[F_RZ] += .5f, me.shake = std::max(me.shake, .10f);
  }
  if (a == AR_RAIL) {
    if (at(.55f)) snd.play(SX_CASING1, .6f, 0, .9f), fvel[F_RP] -= 20;
    if (at(.68f)) snd.play(SX_RELOAD, .7f, 0, .75f);
    if (at(.78f)) ar.mag[a] = gunMag(a), ar.spare[a]--, snd.play(SX_BELL, .35f, 0, 1.5f);
  }
  if (L >= 1) stopLoad();
}

static void rocketsTick(float dt) {
  for (Rocket &r : rocket_) {
    if (!r.on) continue;
    r.t += dt, r.was = r.p;
    const vec3 d = norm(r.v);
    const float sp = std::min(64.f, len(r.v) + dt * 62), step_ = sp * dt;
    r.v = d * sp;
    r.v.y -= .8f * dt;
    r.roll += dt * 9;
    phys::Hit h;
    ZHit z;
    const bool wall = space.sweep(r.p, .04f, d, step_ + .05f, phys::ON_SOLID, h, me.body);
    const float reach = wall ? h.t : step_ + .05f;
    if (hordeRay(r.p, d, reach, z) && z.z >= 0) {
      r.on = false;
      hordeHurt(z, 90 * st.damage, d * 300.f, AR_RPG);
      boom(z.p - d * .1f);
    } else if (wall || r.t > 5) {
      r.on = false;
      boom(wall ? h.p + h.n * .06f : r.p);
    } else {
      r.p += d * step_;
      if (len(r.p - me.eye()) > 1.9f) fxTrail(r.p - d * .30f, r.v);  // not into his own eyes
    }
  }
}
static void casingsTick(float dt) {
  for (Casing &c : casing)
    if (c.body && (c.t += dt) > 26) space.remove(c.body), c.body = 0;
}

void gunsTick(const Input &in, float dt) {
  if (dt <= 0) return;
  for (int i = 0; i < F_N; i++) fwas[i] = fnow[i];
  casingsTick(dt);
  rocketsTick(dt);
  const bool busy = me.frozen || run.phase == DEAD || run.phase == UP || run.phase == DOWN, down = in.down[K_FIRE] && !busy;
  bool press = in.hit[K_FIRE] && !busy;
  held.t += dt;
  ar.still += dt;
  ar.flash -= dt;
  if (press) ar.buf = .15f;
  else ar.buf -= dt;
  ar.looseT -= dt / .13f;
  if (press || down || in.down[K_AIM] || in.hit[K_RESET]) {
    ar.still = 0;
    if (fnow[F_INSP] > 0) breakOff([] { fnow[F_INSP] = 0; });
  }
  if (!down) ar.fired = false;
  if (in.hit[K_V] && !me.frozen) flashOn = !flashOn, snd.play(SX_CLICK, .4f, 0, 1.6f);
  // which one
  if (!busy) {
    static const int KEYS[7] = {K_1, K_2, K_3, K_4, K_5, K_6, K_T};
    for (int i = 0; i < 7; i++)
      if (in.hit[KEYS[i]] || (i == AR_RAIL && in.hit[K_7])) bring(i);
    if (in.hit[K_Q]) bring(ar.last);
    if (!me.frozen) ar.wheel += front.wheel;  // a notch, a gun
    if ((ar.wheelT -= dt) <= 0 && fabsf(ar.wheel) >= .5f) {
      const int s = ar.wheel > 0 ? AR_N - 1 : 1;
      int k = held.want >= 0 ? held.want : held.arm;
      do k = (k + s) % AR_N;
      while (!gunsHas(k));
      k == held.arm ? (void)(held.want = -1) : bring(k);
      ar.wheel = fabsf(ar.wheel) < 1.5f ? 0 : ar.wheel + (ar.wheel > 0 ? -1 : 1);
      ar.wheelT = .05f;
    } else if (ar.wheelT < -.25f)
      ar.wheel = 0;
  }
  front.wheel = 0;
  if (held.want >= 0) {
    if (ar.loading || ar.swing >= 0 || fnow[F_INSP] > 0) breakOff([] {
      stopLoad();
      ar.swing = -1, fnow[F_SWING] = fnow[F_INSP] = 0;
    });
    ar.buf = std::min(ar.buf, .15f);
    if (fnow[F_SWAP] == 0) snd.play(SX_CATCH, .25f, 0, .8f);
    if ((fnow[F_SWAP] += dt / .13f) >= 1) {
      ar.last = held.arm;
      held.arm = held.want, held.want = -1;
      fnow[F_SWAP] = 1;
      ar.wait = 0, ar.burst = 0, ar.shellGone = 0, ar.looseT = 0;
      held.running = false, held.charge = held.rev = held.bite = held.heat = 0;
      ar.pull = held.arm == AR_SAW && held.fuel > 0 ? 0.f : -1.f;
      for (int k : {F_RZ, F_RP, F_RY, F_RR, F_SLIDE, F_PUMP, F_CORD, F_VX, F_VY, F_CHARGE, F_WIND, F_REV}) fnow[k] = fwas[k] = fvel[k] = 0;
      snd.play(held.arm == AR_BAT ? SX_CATCH : SX_RELOAD, .4f, 0, held.arm >= AR_SHOTGUN ? .75f : 1.15f);
    }
  } else
    fnow[F_SWAP] = std::max(0.f, fnow[F_SWAP] - dt / .22f);
  held.swapT = fnow[F_SWAP];
  const int a = held.arm;
  gunMotion.step(dt,responseKind(a));
  const GunSpec &g = IRON[a];
  const bool ready = held.want < 0 && fnow[F_SWAP] < .30f && !busy;

  // aiming, the lens, what the body does
  const bool aims = in.down[K_AIM] && ready && !ar.loading && !me.sprint && a != AR_BAT && a != AR_SAW;
  fnow[F_AIM] = clampf(fnow[F_AIM] + (aims ? dt / (a >= AR_RPG ? .26f : a == AR_PISTOL ? .15f : .19f) : -dt / (held.want >= 0 ? .10f : .16f)), 0, 1);
  held.aim = fnow[F_AIM];
  const float sprint_ = me.sprint && len(flat(me.v)) > 3.5f && held.t > .30f && !ar.loading && !down ? 1.f : 0.f;
  if (down || ar.buf > 0 || in.down[K_AIM]) spring(F_RUN, 0, 1300, 72, dt);  // up with it
  else spring(F_RUN, sprint_, 90, 17, dt);
  const float yv = wrapPi(me.yaw - ar.lastYaw) / dt, pv = (me.pitch - ar.lastPitch) / dt, sp = len(flat(me.v));
  ar.lastYaw = me.yaw, ar.lastPitch = me.pitch;
  spring(F_SX, clampf(yv * .16f, -1.2f, 1.2f), 120, 15, dt);
  spring(F_SY, clampf(pv * .16f, -1.0f, 1.0f), 120, 15, dt);
  const vec3 fw = yawDir(me.yaw), rt = yawDir(me.yaw + PI / 2);
  spring(F_LEAN, clampf(dot(me.v, rt) / 4.5f, -1.2f, 1.2f), 70, 13, dt);
  spring(F_FWD, clampf(dot(me.v, fw) / 4.5f, -1.2f, 1.4f), 70, 13, dt);
  spring(F_LOW, me.crouch ? 1.f : 0.f, 110, 18, dt);
  if (me.ground && ar.grit < -3) fvel[F_DIP] += std::min(11.f, -ar.grit * 1.5f);
  ar.grit = me.ground ? 0 : me.v.y;
  spring(F_DIP, me.ground ? 0.f : clampf(-me.v.y * .10f, -.5f, .5f), 150, 17, dt);
  fnow[F_BOB] = damp(fnow[F_BOB], me.ground ? sat(sp / 4.2f) : 0, 9, dt);
  if (me.stepPh != ar.lastStep) fnow[F_PH] = me.stepPh * PI, ar.lastStep = me.stepPh;
  else fnow[F_PH] += dt * sp * 2.05f;
  fnow[F_BUZZ] += dt;

  // the view's recoil: goes up in a twentieth of a second; the flow lets it sink back
  for (int k = 0; k < 3; k++) {
    float &todo = k == 0 ? vkP : k == 1 ? vkY : vkR, &kick = k == 0 ? me.kickP : k == 1 ? me.kickY : me.kickR;
    const float q = todo * (1 - expf(-dt * 42));
    todo -= q;
    kick += q;
  }
  if (a != AR_SAW) {
    spring(F_RZ, 0, a == AR_SHOTGUN || a >= AR_RPG ? 170 : 330, a == AR_SHOTGUN || a >= AR_RPG ? 17 : 24, dt);
    spring(F_RP, 0, a == AR_SHOTGUN || a >= AR_RPG ? 150 : 280, a == AR_SHOTGUN || a >= AR_RPG ? 15 : 21, dt);
  }
  spring(F_RY, 0, 260, 20, dt);
  spring(F_RR, 0, 260, 20, dt);
  if (held.t > .24f) ar.burst = std::max(0.f, ar.burst - dt * 26);
  held.heat = std::max(0.f, held.heat - dt * .22f);
  if (held.heat > .45f && held.t > .05f && held.t < 2.2f && rnd.chance(dt * 22)) fxSteam(muzzleAt(rigNow(), frameNow()), {0, 1, 0}, .12f * held.heat);

  // what each one does
  if (in.hit[K_RESET] && !busy) ar.load = .9f;
  if ((ar.load -= dt) > 0 && ready && (startLoad(), ar.loading)) ar.load = 0;
  loadTick(dt);
  ar.wait -= dt;
  if (a == AR_BAT) {
    const bool back = in.down[K_AIM] && ready && ar.swing < 0;
    fnow[F_WIND] = clampf(fnow[F_WIND] + (back ? dt / .34f : ar.swing >= 0 ? -dt / .05f : -dt / .2f), 0, 1);
    const bool loose = ar.wound && (!in.down[K_AIM] || press);
    if (ready && ar.swing < 0 && ar.wait <= 0 && (loose || ar.buf > 0 || down)) {
      ar.strike = fnow[F_WIND] > .85f ? 2.4f : 1;  // drawn all the way back: a home run
      if (loose || down || ar.buf > 0) {
        static int turn_ = 0;
        turn_++;
        ar.swing = ar.strike > 1.5f ? 0 : turn_ % 5 == 4 ? 2 : turn_ & 1;
        ar.swingT = ar.strike > 1.5f ? .06f : .03f, ar.hitN = 0, ar.hitWall = false, ar.buf = 0;
        ar.wait = IRON[AR_BAT].gap / sqrtf(st.rate);
        ar.still = 0, held.t = 0, fnow[F_INSP] = 0;
        vkY += (ar.swing == 0 ? -.03f : ar.swing == 1 ? .03f : 0) * ar.strike, vkR += (ar.swing == 0 ? -.035f : .035f) * ar.strike;
      }
    }
    ar.wound = back && fnow[F_WIND] > .3f;
    swingTick(gunMotion.stop>0?0.f:dt);
  } else if (a == AR_SAW) {
    if (down && ready && held.fuel <= 0) {
      if (press && ar.spare[a] <= 0) snd.play(SX_DRYFIRE, .7f, 0, .7f);
      startLoad();
    }
    sawTick(down && ready && !ar.loading, dt);
  }
  else if (a == AR_RAIL) {
    const bool can = ready && !ar.loading && ar.wait <= 0 && ar.mag[a] > 0;
    if (can && down) {
      if (held.charge <= 0 || !held.hums) snd.play(SX_RAILCHARGE, .75f, 0, st.rate);  // also when he pulls again before the last of it has drained
      held.hums = true;
      held.charge += dt / .72f * st.rate;
      if (held.charge >= 1) fire(a), held.charge = 0, ar.wait = g.gap;
    } else if (can && !down && held.charge > .35f)
      fire(a, held.charge), held.charge = 0, ar.wait = g.gap;
    else
      held.charge = std::max(0.f, held.charge - dt * 3), held.hums = false;
    fnow[F_VX] = rnd.r(-1, 1) * held.charge, fnow[F_VY] = rnd.r(-1, 1) * held.charge;
    if (held.charge > .2f) me.shake = std::max(me.shake, .10f * held.charge);
  } else {
    if (ar.loading && a == AR_SHOTGUN && ar.buf > 0 && ar.mag[a] > 0 && ar.loading != 3) ar.coin = true, ar.buf = 1.3f;  // enough of them, shoot
    const bool want = g.hold ? down || ar.buf > 0 : ar.buf > 0;
    const int had = ar.shotN;
    for (int n = 0; n < 4 && want && ready && fnow[F_RUN] < .25f && !ar.loading && ar.wait <= 0 && ar.mag[a] > 0 && (g.hold || n == 0) && !(a == AR_SHOTGUN && n); n++) {
      fire(a);
      ar.buf = 0;
      ar.wait = std::max(ar.wait, -dt) + g.gap / st.rate;  // what is left over counts towards the next one
      if (a == AR_SHOTGUN) ar.shellGone = 1;
    }
    if (ar.shotN != had) press = false;  // spent: that was the last round, not a click on nothing
  }
  if (a != AR_BAT && a != AR_SAW && ready && !ar.loading && ar.mag[a] <= 0) {
    if (press) {
      snd.play(SX_DRYFIRE, .8f);
      fvel[F_RP] -= 26;
      if (gunSpare(a) <= 0) ar.buf = 0;
    }
    if (gunSpare(a) > 0 && ar.wait < (a == AR_SHOTGUN ? .10f : g.gap - .16f)) startLoad();
  }

  // moving parts
  const float since = held.t;
  if (a == AR_PISTOL || a == AR_SMG) {
    float s = since < .016f ? since / .016f : std::max(0.f, 1 - (since - .016f) / (a == AR_SMG ? .036f : .055f));
    if (ar.mag[a] <= 0 && since > .010f) s = 1;
    if (ar.loading && ar.empty) s = a == AR_PISTOL ? fnow[F_LOAD] < .67f ? 1.f : std::max(0.f, 1 - (fnow[F_LOAD] - .67f) * 40) : fnow[F_LOAD] < .82f ? 1.f : std::max(0.f, 1 - (fnow[F_LOAD] - .82f) * 30);
    else if (ar.loading && a == AR_SMG) s = smooth(.72f, .79f, fnow[F_LOAD]) * (1 - smooth(.82f, .85f, fnow[F_LOAD]));
    fnow[F_SLIDE] = ar.loading || held.t < 60 ? s : 0;
  }
  if (a == AR_SHOTGUN && ar.shellGone > 0) {  // ka-chunk
    const float t = IRON[a].gap / st.rate - ar.wait, T = IRON[a].gap / st.rate, u0 = (t - dt) / T, u = t / T;
    if (ar.wait <= 0) ar.shellGone = 0, fnow[F_PUMP] = 0;
    else {
      fnow[F_PUMP] = smooth(.26f, .46f, u) * (1 - smooth(.56f, .78f, u));
      if (u0 < .27f && u >= .27f) snd.play(SX_RACK, .85f, 0, rnd.r(.97f, 1.03f));
      if (u0 < .60f && u >= .60f) fvel[F_RZ] -= .3f;
      if (u0 < .44f && u >= .44f && !ar.empty) {
        const Frame3 w = frameNow();
        const Rig r = rigNow();
        eject(PC_CASE12, a, toWorld(w, r.gun * r.port), me.v + w.r * rnd.r(1.9f, 2.6f) + w.u * rnd.r(1.0f, 1.7f), qbasis(w.f, w.u), rnd.dir() * rnd.r(8, 20));
      }
      if (u >= .5f) ar.empty = false;
    }
  }
  fnow[F_TRIG] = damp(fnow[F_TRIG], down && !ar.loading ? 1.f : 0.f, 60, dt);
  fnow[F_HAM] = damp(fnow[F_HAM], since < .02f ? 1.f : 0.f, 70, dt);
  fnow[F_CHARGE] = held.charge;
  spring(F_NEEDLE, gunMag(AR_RAIL) > 0 ? clampf((float)ar.mag[AR_RAIL] / gunMag(AR_RAIL), 0, 1) - held.charge * .12f : 0, 180, 11, dt);
  // nothing to do for a while: he has a look at it
  if (fnow[F_INSP] > 0) {
    fnow[F_INSP] += dt;
    if (fnow[F_INSP] > 4.4f || sp > 1.5f) breakOff([] { fnow[F_INSP] = 0, ar.still = 0; });
  } else if (ar.still > 11 && ready && sp < .3f && !ar.loading && a != AR_SAW) fnow[F_INSP] = .001f;
  held.mag = a == AR_SAW ? held.mag : ar.mag[a], held.spare = gunSpare(a);
}

// ---- drawing ----

// The city hand frame is Z-up. The subway viewmodel is Y-up.
static void streetLong(int w, const mat4 &x, float pump, float charge, int rounds, bool flash) {
  gunsMake();
  const mat4 G = x * mQuat(qaxis({1, 0, 0}, PI / 2));
  if (w == WP_SHOTGUN) {
    R.inst(&piece[PC_SHOTGUN], G);
    R.inst(&piece[PC_PUMP], G * mTrans({.440f - .092f * pump, .047f, 0}));
    R.inst(&piece[PC_TRIGGER], G * mTrans({.058f, .026f, 0}));
    for (int i = 0; i < std::min(5, rounds - 1); ++i)
      R.inst(&piece[PC_SHELL], G * mTrans({.078f + i * .025f, .036f, -.0235f}) * mQuat(qaxis({0, 0, 1}, PI / 2)) * mQuat(qaxis({1, 0, 0}, PI)));
    if (flash) R.light(xform(G, {.73f, .0755f, 0}), {8, 5, 2}, 5);
  } else {
    R.inst(&piece[PC_RAIL], G);
    const float glow = flash ? 1.f : charge;
    if (glow > .02f) {
      R.inst(&piece[PC_COIL], G, {glow, glow, glow, -1});
      R.light(xform(G, {.6f, .108f, 0}), vec3{.45f, 1.8f, 3} * glow, flash ? 5.f : 1.25f);
    }
    const mat4 M = G * mTrans({.105f, .150f, -.002f}) * mQuat(qaxis({0, 0, 1}, .32f));
    R.inst(&piece[PC_NEEDLE], M * mTrans({-.0275f, .0093f, 0}) * mQuat(qaxis({1, 0, 0}, lerpM(-1.45f, 1.45f, sat(rounds / 16.f - charge * .12f)))));
    if (!rounds) R.inst(&piece[PC_FLAG], M * mTrans({-.0285f, .026f, 0}));
  }
}
static void handsDraw(MB &b, const Frame3 &w, bool own, const float *f, int a, const Rig &r, const Arsenal &ar, bool city, bool fists=false);
void gunsDraw(MB &b, const View &v, float mix) {
  gunsMake();
  // his torch, from the left shoulder, a little behind the way he looks
  const vec3 F = norm(v.at - v.eye);
  Frame3 w = frameOf(me.eye(), F, v.roll, v.fov);
  const bool own = len(v.eye - me.eye()) < .8f && !(run.phase == DEAD && run.t > 1.2f) && run.phase != DOWN;  // else somebody films him from outside
  if (own) w.e = v.eye;
  else w = frameOf(me.eye(), me.look(), 0, VM_FOV);
  if (flashOn && run.phase != DOWN) {
    const float dx = lerpM(fwas[F_SX], fnow[F_SX], mix), dy = lerpM(fwas[F_SY], fnow[F_SY], mix);
    const vec3 d = norm(w.f + w.r * (-.05f * dx + .012f) + w.u * (.05f * dy - .012f));
    Light &l = R.light(w.e - w.r * .15f - w.u * .10f + w.f * .27f, vec3{5.4f, 5.0f, 4.2f}, 27, d, cosf(.44f));
    l.shadow = true;
    const Light keep = l;
    R.lights.pop_back();
    R.lights.insert(R.lights.begin(), keep);
  }
  for (const Casing &c : casing) {
    if (!c.body || !space.has(c.body)) continue;
    const phys::Body q = space.get(c.body, bodyMix);
    if (len2(q.p - v.eye) > 400) continue;
    const vec3 off = c.kind == PC_MAG9 ? vec3{.001f, .010f, 0} : c.kind == PC_MAGS ? vec3{.001f, .046f, 0} : c.kind == PC_CASE12 ? vec3{-.028f, 0, 0} : vec3{-.010f, 0, 0};
    R.inst(&piece[c.kind], mTrans(q.p) * mQuat(q.q) * mTrans(off));
  }
  for (const Rocket &r : rocket_)
    if (r.on) {
      const vec3 p = lerpM(r.was, r.p, mix), d = norm(r.v);
      if (r.t < .02f) continue;
      R.inst(&piece[PC_FLYER], mTrans(p) * mQuat(qbasis(d, {0, 1, 0})) * mQuat(qaxis({1, 0, 0}, r.roll)));
      R.light(p - d * .5f, vec3{1, .62f, .28f} * 2.2f, 8).air = .3f;
    }
  if (run.phase == DOWN) return;
  float f[F_N];
  for (int i = 0; i < F_N; i++) f[i] = fabsf(fnow[i] - fwas[i]) > .5f && i != F_RP && i != F_RY && i != F_RR ? fnow[i] : lerpM(fwas[i], fnow[i], mix);
  const int a = held.arm;
  const Rig r = rigOf(a, f);
  handsDraw(b,w,own,f,a,r,ar,false);
}
static void handsDraw(MB &b, const Frame3 &w, bool own, const float *f, int a, const Rig &r, const Arsenal &ar, bool city, bool fists) {
  const float K = own ? VM_S : 1, wide = own ? w.wide : 1;
  mat4 W;
  for (int k = 0; k < 3; k++) W.m[k] = (&w.f.x)[k] * K, W.m[4 + k] = (&w.u.x)[k] * K * wide, W.m[8 + k] = (&w.r.x)[k] * K * wide, W.m[12 + k] = (&w.e.x)[k];
  const mat4 G = W * matOf(r.gun), Q = mQuat(TOOL_Q);
  auto put = [&](int k, const mat4 &x, float gore = 0, vec4 tint = {1, 1, 1, 0}) {
    R.inst(&piece[k], x, tint);
    for (int g = 0; g < 3; g++)
      if (gore > g + .15f && goreOf[k][g].n) R.inst(&goreOf[k][g], x);
  };
  const float gore = ar.gore[a];
  if(!fists) switch (a) {
    case AR_BAT: put(PC_BAT, G, gore); break;
    case AR_PISTOL:
      put(PC_PISTOL, G, gore);
      put(PC_SLIDE, G * mTrans({-.034f * f[F_SLIDE], 0, 0}), gore);
      put(PC_HAMMER, G * mTrans({-.056f, .060f, 0}) * mQuat(qaxis({0, 0, 1}, lerpM(.95f, .1f, f[F_HAM]))));
      put(PC_TRIGGER, G * mTrans({.036f, .036f, 0}) * mQuat(qaxis({0, 0, 1}, -.30f * f[F_TRIG])));
      if (r.magOn) put(PC_MAG9, G * matOf(r.mag) * mTrans({-.018f, -.012f, 0}) * mQuat(qaxis({0, 0, 1}, -.315f)));
      break;
    case AR_SMG:
      put(PC_SMG, G, gore);
      put(PC_BOLT, G * mTrans({.076f - .055f * f[F_SLIDE], .103f, 0}));
      put(PC_TRIGGER, G * mTrans({.044f, .044f, 0}) * mQuat(qaxis({0, 0, 1}, -.30f * f[F_TRIG])));
      if (r.magOn) put(PC_MAGS, G * matOf(r.mag));
      break;
    case AR_SHOTGUN:
      put(PC_SHOTGUN, G, gore);
      put(PC_PUMP, G * mTrans({.440f - .092f * f[F_PUMP], .047f, 0}), gore);
      put(PC_TRIGGER, G * mTrans({.058f, .026f, 0}) * mQuat(qaxis({0, 0, 1}, -.25f * f[F_TRIG])));
      for (int i = 0; i < std::min(5, ar.spare[a]); i++) put(PC_SHELL, G * mTrans({.078f + i * .0250f, .036f, -.0235f}) * mQuat(qaxis({0, 0, 1}, PI / 2)) * mQuat(qaxis({1, 0, 0}, PI)));
      if (r.shellOn) put(PC_SHELL, G * matOf(r.shell));
      break;
    case AR_SAW: {
      put(PC_SAW, G * Q, gore);
      put(PC_CORD, G * matOf(r.shell));
      if (r.roundHand) put(PC_CAN, G * matOf(r.mag));
      const vec3 h0{.262f, .088f, -.068f};
      if (len(r.shell.p - h0) > .03f) {
        b.X = G;
        b.st = S(0xd8d4c4, M_CLOTH, .9f);
        b.cyl(h0, r.shell.p, .0016f, .0016f, 5, false);
        b.X = mat4();
      }
      const float gap = Arms::loop() / Arms::LINKS, off = fmodf(f[F_CHAIN], gap * 2);
      for (int i = 0; i < Arms::LINKS; i++) R.inst(&piece[i & 1 ? PC_LINK1 : PC_LINK0], G * Q * Arms::onBar(fmodf(i * gap + off, Arms::loop())));
      break;
    }
    case AR_RPG:
      put(PC_RPG, G * Q, gore);
      if (r.roundIn) put(PC_ROUND, G * mTrans({LAUNCH_X, LAUNCH_Z, 0}) * Q);
      if (r.roundHand) put(PC_ROUND, G * matOf(r.shell) * Q);
      break;
    default: {
      put(PC_RAIL, G, gore);
      const float c = f[F_CHARGE], glow = std::max(c, ar.flash > 0 ? 1.f : 0.f);
      if (glow > .02f) put(PC_COIL, G, 0, {glow, glow, glow, -1});
      const mat4 M = G * mTrans({.105f, .150f, -.002f}) * mQuat(qaxis({0, 0, 1}, .32f));
      put(PC_NEEDLE, M * mTrans({-.0275f, .0093f, 0}) * mQuat(qaxis({1, 0, 0}, lerpM(-1.45f, 1.45f, f[F_NEEDLE]))));
      if (ar.mag[a] <= 0) put(PC_FLAG, M * mTrans({-.0285f, .026f, 0}));
      if (r.coinOn) put(PC_COIN, G * matOf(r.shell));
      if (glow > .05f || grng.chance(.03f)) {  // it climbs between the horns
        b.X = G;
        b.st = S({.62f, .80f, 1}, M_GLOW, 1, 1);
        for (int n = 0; n < 1 + (int)(glow * 4); n++) {
          const float u = powf(grng.f(), .6f), x = lerpM(.535f, .706f, u), z = lerpM(.056f, .034f, u);
          vec3 last{x, .102f, -z};
          for (int k = 1; k <= 7; k++) {
            const float t = k / 7.f, q = sinf(PI * t) * .013f;
            const vec3 p{x + grng.r(-q, q), .102f + sinf(PI * t) * .016f + grng.r(-q, q), lerpM(-z, z, t)};
            b.cyl(last, p, .0013f, .0013f, 4, false);
            last = p;
          }
        }
        b.X = mat4();
        R.light(xform(G, {.66f, .15f, 0}), vec3{.45f, .65f, 1} * (2.2f * glow * grng.r(.6f, 1.2f)), 5);
      }
    }
  }
  if (ar.flash > 0) {
    const float k = sat(ar.flash / .03f);
    if (a != AR_RAIL && a != AR_RPG) {
      const float s = (city?2.12f:1.f)*(a == AR_SHOTGUN ? .50f : a == AR_SMG ? .36f : .34f) * (.7f + .3f * k);  // only the hot core, the rest is the business of fxMuzzle
      R.inst(&piece[a == AR_SHOTGUN ? PC_FLASH2 : PC_FLASH], G * mTrans(r.muzzle) * mQuat(qaxis({1, 0, 0}, ar.flashRoll)) * mScale(s));
    }
    if (own && !city) fxMuzzleNow(muzzleAt(r, w));
    const vec3 c = a == AR_RAIL ? vec3{.55f, .75f, 1} : vec3{1, .70f, .36f};
    R.light(own ? w.e + w.f * .5f - w.u * .02f + w.r * .10f : toWorld(w, r.gun * r.muzzle), c * (k * (a == AR_RPG ? 1.3f : a == AR_SHOTGUN || a == AR_RAIL ? 3.f : 2.2f)), 2.2f);  // on the gun itself, the room is the business of fxMuzzle
  }
  if(own){
    auto soft=[&](vec3 p,vec3 col,float radius){
      auto &k=R.light(p,col,radius);
      k.air=0; k.tube=w.f*.122f;
    };
    soft(w.e+w.f*.27f+w.u*.19f-w.r*.24f, flashOn?vec3{1.22f,1.08f,.84f}:vec3{.63f,.56f,.44f},1.20f);
    soft(w.e+w.f*.63f+w.u*.06f+w.r*.34f,{.16f,.34f,.49f},.85f);
  }
  // both hands, and the arms behind them
  auto arm_ = [&](const Pose &h, int pose, int side) {
    const Pose t = r.gun * h;
    put(PC_HAND0 + pose * 2 + side, W * matOf(t), ar.goreHand);
    const float cord = smooth(0, .2f, f[F_CORD]) * (1 - smooth(.8f, 1, f[F_CORD]));
    const vec3 d = norm(norm(t.p - elbowOf(t.p, side, a, cord)) + qrot(t.q, {1, 0, 0}) * .28f);  // the elbow, and a wrist that does not break
    const vec3 back = qrot(t.q, {0, 1, 0});
    put(side ? PC_SLEEVER : PC_SLEEVEL, W * mTrans(t.p) * mQuat(qbasis(d, back)), ar.goreHand);
  };
  arm_(r.right, r.handR, 1);
  if (r.showL) arm_(r.left, r.handL, 0);
}
// The city uses the metro case meshes, but never touches the underground physics world.
static void streetBrass() {
  for(const auto &c:player.brass) if(c.life>0) {
    gunsMake();
    const float size=(c.shell?1.08f:1.28f)*sat(c.life*7);
    R.inst(&piece[c.shell?PC_CASE12:PC_CASE9],mTrans(c.p)*mYaw(c.spin)*mQuat(qaxis({0,0,1},c.bounced?.06f:c.spin*.81f))*mScale(size));
  }
}
// The street knuckles and their optional implants share one wrist transform.
// Timing comes from the same clips that drive hit testing in the city.
static Razor::Arc streetArc(){
  return Razor::Arc(player.act==Player::A_HIT?player.clip:nullptr,player.actT,player.clipHit,player.actD);
}
static float streetStrike(float side,bool edge) {
  if(player.act!=Player::A_HIT || player.clip==&CL_KICK)return 0;
  if(edge){auto a=streetArc();return a.side==side?a.slice:0;}
  const float active=player.combo%2?1.f:-1.f;
  if(side!=active)return 0;
  const float t=player.actT,hit=std::max(.01f,player.clipHit);
  return smooth(0,hit,t)*smooth(player.actD,hit,t);
}
static Pose streetFist(float side,bool edge) {
  const auto &o=optics;
  const float lead=streetStrike(side,edge);
  const float y=-.157f+.077f*o.zoom+.012f*sinf(o.stride)*o.walk-.20f*std::max(o.drawIn,o.rear);
  if(edge){
    const auto a=streetArc();
    bool main=side==a.side;
    float wind=main?a.wind:0,finish=main?a.through:0,rest=main?0:a.load;
    // Keep the installed cuffs on the same transform as the hands at rest.
    float low=1-smooth(.015f,.95f,Chrome::rig.sleeve);
    float b=.005f*sinf(player.clock*1.54f+.28f*side)+.013f*o.walk*sinf(o.stride+side*1.57f);
    vec3 hand{.444f-.094f*wind+.215f*lead-.117f*rest+b,
        y+.029f+b-.106f*o.dash-.105f*rest+.099f*lead+a.rise*(.179f*finish-.178f*wind)
          -.158f*low,
        side*(.208f+.035f*low+.126f*wind-.511f*finish+.072f*lead+.046f*rest)};
    return seat(HD_FIST,hand,{.68f+.4f*lead,.49f-.46f*a.load*main-.36f*low,-side*(.14f+.74f*finish)},
      {.16f,main?-.49f*a.rise*a.load:0,side});
  }
  return seat(HD_FIST,{.435f+.26f*lead,y+.17f*lead,side*(.164f-.147f*lead)},
              {.58f+lead,.76f-.62f*lead,-.20f*side},{.19f,0,side});
}
// Feed the same articulated models from the city's simulation. No tick or write to the subway arsenal.
static void streetHands(MB &b,const View &v,const Snap &s) {
  if(NW::active()&&NW::fieldEyes(b,v,s))return;
  const int item = s.item & 15;
  if (item>=WP_N || (s.flags & SNF_HIDE)) return;
  gunsMake();
  static const int map[WP_N]={AR_BAT,AR_BAT,AR_PISTOL,AR_SMG,AR_RPG,AR_SAW,AR_SHOTGUN,AR_RAIL};
  const auto &o=optics;
  const int a=map[item];
  const auto w=frameOf(v.eye,norm(v.at-v.eye),v.roll,v.fov);
  const bool swing=player.act==Player::A_HIT && player.clip!=&CL_KICK;
  const float hit=std::max(.01f,player.clipHit), t=player.actT;
  const float recoil=player.kick, k=recoil*recoil;
  float f[F_N]={};
  f[F_AIM]=o.zoom; f[F_BUZZ]=s.t; f[F_BOB]=o.walk; f[F_PH]=o.stride;
  f[F_LOW]=o.low; f[F_RUN]=o.dash; f[F_SWAP]=std::max(o.drawIn,o.rear);
  f[F_SX]=o.swayX; f[F_SY]=o.swayY;
  f[F_RZ]=IRON[a].back*recoil; f[F_RP]=IRON[a].tilt*recoil;
  f[F_RR]=recoil*1.6f; f[F_TRIG]=sat(3*recoil); f[F_SLIDE]=sat(2.4f*k); f[F_HAM]=k;
  if(isGun(item) && item!=WP_SAW && player.feel.weapon==item) {
    const auto &p=gunplay::tune(item);
    const auto &j=player.feel;
    float lift=j.lift();
    f[F_RZ]=p.push*lift;
    f[F_RP]=p.tilt*lift;
    f[F_RY]=j.side*lift*2.7f;
    f[F_RR]=lift*(j.side*3.6f+1.25f);
    f[F_SLIDE]=smooth(.002f,.021f,j.idle)*(1-smooth(.027f,.069f,j.idle));
    if(item==WP_SHOTGUN)f[F_RP]-=player.pump()*2.9f;
    if(item==WP_RPG)f[F_RR]-=player.loadW()*3.8f;
  }
  f[F_CHAIN]=s.chain; f[F_REV]=player.rev; f[F_CORD]=player.sawT>.81f?0:sat(player.sawT/.81f);
  f[F_VX]=player.rev*sinf(s.t*104); f[F_VY]=player.rev*cosf(s.t*85);
  if (a==AR_RPG) f[F_LOAD]=sat(player.loadT/Player::LOAD);
  if (a==AR_BAT && swing) f[F_SWING]=t<hit?.19f*t/hit:lerpM(.19f,.5f,sat((t-hit)/std::max(.01f,player.actD-hit)));
  Arsenal state{};
  state.mag[a]=hero.ammo[item];
  state.spare[a]=std::max(0,state.mag[a]-1);
  f[F_PUMP]=player.pump(); f[F_CHARGE]=player.railCharge;
  f[F_NEEDLE]=sat(state.mag[a]/16.f-player.railCharge*.12f);
  if(a==AR_RAIL){f[F_VX]=player.railCharge*sinf(s.t*107); f[F_VY]=player.railCharge*cosf(s.t*97);}
  state.flash=isGun(item) ? player.flashT:0;
  state.flashRoll=s.t*31.f;
  Rig r;
  if(item==WP_FISTS) {
    const bool edge=Chrome::blades();
    r.gun={{0,0,0},quat()}; r.right=streetFist(1,edge); r.left=streetFist(-1,edge);
  } else r=rigOf(a,f,state,player.loaded?1:0);
  handsDraw(b,w,true,f,a,r,state,true,item==WP_FISTS);
}
}  // namespace under
