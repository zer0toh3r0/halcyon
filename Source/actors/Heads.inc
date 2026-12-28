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
  if(L.lcRole==C_VALE || L.lcRole==C_BROKER)f.hair=L.hair;
  if(L.lcRole==C_SLEDGE || L.lcRole==C_WRENCH) {
    f.brow=1.30f;
    f.m.corner+=.55f;
    f.m.chinw+=.40f;
  }
  if(L.lcRole==C_DEX) {
    f.brow=1.23f;
    f.m.corner+=.38f;
    f.m.hollow+=.43f;
    f.m.chinw+=.22f;
  }
  if(L.lcRole>=C_WREN && L.lcRole<C_ROLES) {
    // Character-specific skull planes, orbital volume and resting expression.
    // These are applied to the portrait lattice before the lids are projected.
    auto &m=f.m;
    auto &bone=f.s.k;
    f.hair=L.hair;
    f.paint*=.28f;
    // A restrained lip colour under the station's warm ceiling lamps.
    f.iris=lerpM(f.iris,rgb(L.eyes),.45f);
    f.skin=lerpM(f.skin,L.skin,.22f);
    if(L.fem)f.lip=lerpM(f.lip,f.skin*vec3{.93f,.592f,.594f},.605f);
    // Keep an aperture for the iris even on an older, heavy-lidded sculpt.
    bone[FD_EYE]=clampf(bone[FD_EYE],-.2f,.85f);
    bone[FD_LID]=clampf(bone[FD_LID],-.26f,.58f);
    for(int sd=0;sd<2;sd++)f.open[sd]=clampf(f.open[sd],.94f,1.12f);
    switch(L.lcRole) {
      case C_WREN:
        bone[FD_JAW]=.38f;bone[FD_ZYGO]=.91f;bone[FD_MWID]=.38f;
        m.hollow=.32f;m.chinw=.16f;m.tilt=-.08f;m.corner=.04f;m.bags=.45f;
        f.grey=.12f;f.freckle=.48f;f.open[0]=.98f;f.open[1]=1.06f;f.lift[1]=.23f;
        f.rest[1]=.185f;f.rest[0]=-.03f;f.brow=1.13f;f.crook=.49f;
        break;
      case C_MARLOW:
        bone[FD_NLEN]=.64f;bone[FD_HUMP]=.48f;bone[FD_WIDE]=-.25f;
        m.hollow=.55f;m.tall=.32f;m.bags=.68f;m.tilt=.23f;
        f.brow=1.11f;f.grey=.23f;f.lift[0]=-.09f;f.rest[1]=-.13f;
        f.open[1]=1.078f;bone[FD_LID]=.04f;bone[FD_EYE]=.28f;
        break;
      case C_OSEI:
        bone[FD_JAW]=.92f;bone[FD_WIDE]=.67f;bone[FD_NWID]=.67f;bone[FD_LIPS]=.32f;
        m.chinw=.66f;m.corner=.52f;m.mouth=.43f;m.round=.22f;m.jowl=.3f;
        f.brow=1.36f;f.open[0]=.925f;f.rest[0]=.12f;f.rest[1]=.26f;f.crook=-.53f;
        break;
      case C_NAND:
        bone[FD_NLEN]=.37f;bone[FD_TILT]=.41f;bone[FD_CHIN]=-.39f;
        m.round=.31f;m.lipL=.24f;m.tilt=.41f;m.bags=.24f;f.brow=1.21f;
        f.open[0]=1.06f;f.open[1]=1.08f;f.lift[1]=.19f;break;
      case C_TRASK:
        bone[FD_JAW]=.61f;bone[FD_BROW]=.45f;bone[FD_CHINX]=.35f;
        m.round=.05f;m.tall=-.05f;m.chinw=.45f;m.hollow=.19f;
        f.rest[0]=.19f;f.rest[1]=.05f;f.lift[1]=.19f;f.brow=1.08f;break;
      case C_RENN:
        bone[FD_NOUT]=.68f;bone[FD_ZYGO]=.79f;bone[FD_NLEN]=.57f;
        m.tall=.51f;m.hollow=.72f;m.lipU=-.25f;m.chinw=.4f;m.bags=.53f;
        f.open[0]=.91f;f.open[1]=.91f;f.brow=1.34f;f.grey=1;f.rest[0]=-.25f;f.rest[1]=-.19f;break;
      case C_SOREL:
        bone[FD_WIDE]=.19f;bone[FD_CHIN]=.17f;bone[FD_GAP]=.4f;
        m.bags=.70f;m.jowl=.55f;m.round=.11f;m.corner=.04f;m.mouth=.18f;
        f.brow=1.29f;f.grey=.97f;f.rest[0]=-.24f;f.rest[1]=-.14f;break;
    }
  }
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
    const bool portrait=L.lcRole>=C_WREN&&L.lcRole<C_ROLES;
    if(portrait){
      // Relax isolated silhouette steps once in rest space. Preserve the
      // lip and lid contours, nose profile and the attachment to the neck.
      auto weight=[](int r,int a){
        if(a<=C_OUT+1&&r>=R_LL-2&&r<=R_UL+2)return 0.f;
        if(a<=C_PUP+1&&r>=R_LIPB-1&&r<=R_LIPT+1)return 0.f;
        if(a<=C_IN&&r>=R_NOSE-1&&r<=R_BROW)return .09f;
        return .34f;
      };
      auto before=o.grid;
      for(int r=R_JAW;r<R_HAIR;r++)for(int c=-C_EAR+1;c<C_EAR;c++){
        float f0=weight(r,abs(c));
        if(f0<=0)continue;
        int k=gid(r,c);
        vec3 avg=(before[k+1]+before[k-1]+before[k-HW]+before[k+HW])*.25f;
        vec3 d=(avg-before[k])*f0;
        o.grid[k]=before[k]+d*std::min(1.f,.00081f/std::max(.00001f,len(d)));
      }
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
    if(portrait){
      // Broad, continuous highlights across the eyebrows, cheek, jaw and
      // nasolabial fold. Reject neighbours across lip and eyelid seams.
      for(int pass=0;pass<2;pass++){
        auto prev=N;
        for(int r=R_JAW-4;r<R_HAIR+2;r++)for(int c=-C_EAR;c<=C_EAR;c++){
          int a=abs(c),k=gid(r,c);
          if(a>=C_IN-1&&a<=C_OUT+1&&r>=R_LL&&r<=R_UL)continue;
          if(a<=C_PUP&&r>=R_ML&&r<=R_MU)continue;
          vec3 sum=prev[k]*1.45f;
          for(int offset:{-1,1,-HW,HW}){
            vec3 local=prev[k+offset];
            sum+=local*smooth(.34f,.78f,dot(prev[k],local));
          }
          N[k]=norm(sum);
        }
      }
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
        // Stable tonal break-up locked to each portrait's sculpt. Strongest
        // over the zygomatic arch, softer near the forehead and the mouth.
        if(L.lcRole>=C_WREN&&L.lcRole<C_ROLES&&r>R_JAW&&r<R_HAIR&&front>0){
          float cheek=g2(az-.038f,.021f)*g2(y+.019f,.021f)*front;
          float temple=g2(az-.056f,.018f)*g2(y-.019f,.034f)*front;
          float eye=g2(az-.031f,.019f)*g2(y-.016f,.011f)*front;
          float undertone=.5f+.25f*sinf(bp.z*142+y*177)+.25f*cosf(y*247-bp.z*121);
          float detail=sinf(y*812+bp.z*573)*cosf(bp.z*691-y*437);
          col=col*(1.f+detail*.014f*front);
          col=lerpM(col,col*vec3{1.06f,.842f,.794f},cheek*(.30f+undertone*.56f));
          col=lerpM(col,col*vec3{.75f,.738f,.84f},temple*.63f+eye*.54f);
          float lips=r>=R_LIPB&&r<=R_LIPT&&ac<=C_PUP?1.f:0.f;
          rough=clampf(rough+.043f*cheek+.049f*temple+detail*.016f*front+.09f*front+.053f*lips,.32f,.712f);
          if(L.lcRole==C_MARLOW&&c<0){
            float halo=g2(az-.031f,.021f)*g2(y-.015f,.018f);
            col=lerpM(col,col*vec3{.49f,.543f,.635f},halo*.91f);
          }
        }
        if(L.lcRole==C_WREN && c<0) {
          // A mottled burn follows the animated mandible and reaches the neck.
          float x=bp.x, h=bp.y+.071f-.76f*(x-.033f);
          float mass=g2(h+.004f*sinf(251*x),.019f)*smooth(.022f,.051f,az)
                     *smooth(-.036f,.013f,x)*smooth(.078f,.050f,x);
          float scars=.53f+.18f*sinf(854*x+h*380)+.12f*sinf(y*941-x*267);
          col=lerpM(col,col*vec3{1.28f,.47f,.39f},mass*scars);
          col=lerpM(col,col*vec3{1.36f,1.22f,1.21f},mass*g2(h+.008f*sinf(x*345),.0035f));
          rough=lerpM(rough,.38f,mass);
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
      float taper=!solid&&!L.hatT&&L.lcRole>=C_WREN&&L.lcRole<C_ROLES?.14f:.35f;
      const uint32_t a = put(p[k] - s * w, norm(nn[k] - s * taper), {seed + .02f, v}, c, 1, solid ? M_LOCK : M_HAIR, .5f, at, 0, solid ? 1.f : 0.f);
      put(p[k] + s * w, norm(nn[k] + s * taper), {seed + .98f, v}, c, 1, solid ? M_LOCK : M_HAIR, .5f, at, 0, solid ? 1.f : 0.f);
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
  // Anchored to the sculpt's own grid. The jaw, smile and cheek weights are
  // shared with the face beneath, even while the actor is speaking.
  void inlays() {
    const int role = L.lcRole;
    const Finish gun=S(0x302d36,M_METAL,.31f,0,.70f), tin=S(0x9ca5ac,M_METAL,.26f,0,.84f),
                 gold=S(0xc79247,M_METAL,.34f,0,.68f),
                 opal=S(0x57f7e9,M_GLOW,.28f,.055f), ruby=S(0xff3025,M_GLOW,.25f,.077f);
    auto path=[&](std::initializer_list<vec2> points,float side,float w,float h,Finish fin) {
      // Coordinates are row, meridian. Width is in metres.
      const vec2 *a=points.begin(); vec3 last={};
      uint32_t prev=0;
      bool start=true;
      for (int i=1;i<(int)points.size();++i) {
        const vec2 p=a[i-1], e=a[i];
        const int steps=std::max(2,int(std::max(fabsf(e.x-p.x),fabsf(e.y-p.y))*(q?1.5f:.75f)));
        for(int k=0;k<=steps;++k) {
          if(i>1 && !k)continue;
          float t=k/(float)steps; int at; vec3 n;
          float r=lerpM(p.x,e.x,t), c=side*lerpM(p.y,e.y,t);
          vec3 center=on(r,c,&n,&at);
          vec3 diff=on(r+(e.x-p.x)*.02f,c+side*(e.y-p.y)*.02f)-on(r-(e.x-p.x)*.02f,c-side*(e.y-p.y)*.02f);
          vec3 sd=norm(cross(n,diff));
          if(!start && dot(sd,last)<0)sd=-sd;
          if(!start) sd=norm(last*.3f+sd*.7f);
          last=sd;
          uint32_t b=(uint32_t)o.v.size();
          for(int z=-1;z<=1;++z) {
            vec3 pt=center+n*(h+(z?0:w*.23f))+sd*(w*z);
            put(pt,norm(n+sd*(z*.23f)),{},fin.col,1,fin.mat,fin.rough,at,fin.emis,fin.param);
          }
          if(!start) for(int x=0;x<2;x++) {
            tri(prev+x,b+x,b+x+1);tri(prev+x,b+x+1,prev+x+1);
          }
          start=false; prev=b;
        }
      }
    };
    if(role==C_WREN) {
      const auto scar=S(lerpM(f.skin,rgb(0xb36254),.46f),M_SKIN,.47f);
      path({{39,27},{34,27},{32,29},{29,27},{26,29},{21,30},{18,33}},-1,.0014f,.00032f,scar);
      path({{33,27},{31,25},{27,24}},-1,.00085f,.00023f,scar);
      path({{35,27},{29,30},{26,31},{24,34}},-1,.00063f,.00036f,scar);
      // The burned side remains bare. A graphite comms jack sits on
      // the uninjured cheek with a twin fibre return toward the temple.
      path({{58,29},{54,25},{49,25},{46,22},{46,19}},1,.0020f,.0012f,gun);
      path({{58,29},{54,25},{49,25},{46,22}},1,.00077f,.00194f,tin);
      path({{46,22},{46,19}},1,.00081f,.00193f,opal);
      path({{50,28},{46,27},{43,24}},1,.0011f,.00113f,gun);
      path({{43,24},{41,23}},1,.00124f,.00118f,gold);
    }else if(role==C_MARLOW || role==C_RENN) {
      float side=role==C_MARLOW?-1.f:1.f;
      path({{57,30},{54,22},{52,18},{50,16}},side,.0028f,.001f,gun);
      path({{57,29},{54,22},{52,18}},side,.0010f,.002f,role==C_MARLOW?gold:tin);
      path({{50,28},{48,24},{45,20},{45,14}},side,.0017f,.001f,gun);
      path({{50,28},{48,24},{45,20}},side,.00066f,.0017f,role==C_MARLOW?opal:ruby);
      path({{59,18},{62,22},{62,25}},side,.0023f,.001f,gun);
      path({{59,18},{62,22},{62,25}},side,.00081f,.0017f,role==C_MARLOW?gold:tin);
      if(role==C_RENN)path({{46,29},{42,27},{37,27},{34,23}},side,.0014f,.001f,tin);
    }else if(role==C_OSEI) {
      path({{57,29},{63,29},{68,33}},1,.0029f,.0008f,gun);
      path({{57,29},{63,29},{68,33}},1,.0011f,.0016f,gold);
    }else if(role==C_TRASK) {
      for(float o:{-1.f,1.f})path({{51,30},{49,25},{47,24}},o,.00115f,.0008f,tin);
    }else if(role==C_SOREL) {
      path({{50,30},{50,23},{47,22},{45,18}},1,.00155f,.0011f,gold);
      path({{48,30},{48,25},{46,24}},1,.00095f,.0009f,tin);
    }else if (role==C_DEX) {
      path({{58,32},{58,27},{49,25},{49,18},{44,15}},-1,.0021f,.0009f,gun);
      path({{58,31},{58,27},{49,25},{49,20}},-1,.00060f,.0020f,opal);
      path({{51,29},{42,27},{38,24},{33,24}},-1,.0013f,.0010f,tin);
      path({{61,31},{63,25},{67,23}},-1,.0014f,.0008f,gun);
      path({{45,27},{41,27}},1,.0016f,.0010f,gold);
      path({{45,25.5f},{41,25.5f}},1,.0016f,.0010f,gold);
    } else if (role==C_SLEDGE) {
      for(float o:{-1.f,1.f}) {
        path({{56,31},{56,23},{54,19}},o,.0044f,.0010f,gun);
        path({{56,30},{56,23}},o,.0011f,.0025f,ruby);
      }
      path({{70,18},{65,17},{60,19}},1,.0028f,.0009f,S(0xa1604e,M_SKIN,.67f));
      path({{51,19},{44,18},{40,20},{35,20}},1,.0024f,.0009f,S(0x804230,M_SKIN,.67f));
    } else if (role==C_SABLE) {
      for(float o:{-1.f,1.f}) {
        path({{44,31},{34,30},{27,25},{23,19},{21,7},{21,0}},o,.0135f,.002f,tin);
        path({{44,31},{34,30},{27,25},{23,19},{21,7},{21,0}},o,.0024f,.0057f,gun);
        path({{44,31},{34,30},{27,25}},o,.0011f,.0066f,S(0xb69bff,M_GLOW,.33f,.081f));
        path({{51,29},{46,26},{46,22}},o,.0013f,.0010f,gun);
      }
    } else if (role==C_KILO) {
      path({{60,30},{67,32},{70,36},{70,41}},1,.0032f,.0008f,gun);
      path({{60,30},{67,32},{70,36},{70,41}},1,.0011f,.0020f,opal);
      path({{51,17},{51,23},{47,24},{47,30}},1,.0016f,.0010f,tin);
    } else if (role==C_VALE || role==C_LORRAINE || role==C_MINA) {
      path({{49,17},{49,22},{46,24},{46,28}},1,.0014f,.0008f,role==C_VALE?tin:gold);
      path({{47,23},{44,25},{44,28}},1,.0009f,.0011f,role==C_MINA?opal:gun);
    }
  }
  void make() {
    shape();
    skin();
    ears();
    brows();
    lashes();
    if (L.lcRole >= 0) inlays();
    hair();
    beard();
  }
};
