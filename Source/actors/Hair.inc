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
  const bool watchHair=!hat&&L.lcRole>=C_WREN&&L.lcRole<C_ROLES;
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
    if (f.grey > .05f && f.grey < .95f && rn.f() < f.grey * .55f) c = lerpM(c, vec3{.62f, .61f, .60f}, watchHair?.046f:.20f);
    return c;
  };
  // a closed layer hides the scalp
  if (D.cap > 0 && cut != CT_ROWS) {
    const int rows = watchHair?(q?23:12):q ? 12 : 7, step = watchHair?(q?1:2):q ? 2 : 4, cols = 2 * C_BACK / step;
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
  // A broad ribbon with one silver colour reads as a strip of foil. Split
  // the same area among narrower locks and keep coverage over the sideburn.
  const int want = watchHair?(q?int(D.n*(pulled?2.16f:1.55f)):D.n/2):q ? D.n : D.n / 4;
  const float wide = watchHair?(q?(pulled?.477f:.69f):1.21f):q ? 1 : 2.1f;
  const int seg = watchHair?(q?std::min(19,D.seg+3):std::max(5,D.seg*2/3)):q ? D.seg : std::max(3, D.seg / 2);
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
      vec3 c=shade(tone);
      if(watchHair&&(L.lcRole==C_WREN||L.lcRole==C_MARLOW)){
        float silver=smooth(.038f,.066f,fabsf(p.z))*smooth(.137f,.072f,p.y)*smooth(-.062f,.005f,p.x);
        if(L.lcRole==C_MARLOW) silver=std::max(silver,smooth(.025f,.010f,fabsf(p.z-.039f))*smooth(-.045f,.018f,p.x));
        const float thread=.5f+.5f*sinf(3251*p.x+4032*p.y);
        float frost=(.08f+.245f*powf(thread,4.f))*silver;
        c=lerpM(c,rgb(0xa6acba),frost);
      }
      const vec3 tips = cut == CT_SPIKES && tp > .5f ? lerpM(f.hair, vec3{.88f, .74f, .42f}, .75f) : c * (longish ? 1.12f : 1.10f);
      const float thick = rn.r(.8f, 1.2f), kind = floorf(rn.f() * 60);
      ribbon(pt, nn, m, D.w0 * wide * thick, D.w1 * wide*(watchHair?.58f:1.f), c, tips, kind, at, false, .58f);
    }
  if (q && !hat && ((watchHair&&pulled) || longish || cut == CT_PART || cut == CT_SLICK || cut == CT_QUIFF || cut == CT_PIXIE) && cut != CT_DREADS) {  // the first fine hairs, so that the hair does not begin at a line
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

