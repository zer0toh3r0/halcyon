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
