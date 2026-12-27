// ---- what has been knocked down ----------------------------------------------
// Every house in the city is a shell with one solid inside it. A hole in the wall is remembered as a Breach, a few numbers; everything else follows from
// those. The worker that builds a tile cuts the hole through whatever triangles are in its way, and behind it furnishes the rooms it laid open. The collision
// is worked out from the same numbers at once, so a hole can be walked through before the picture of it is ready. A block that is left and visited again is
// built with the same holes, down to the same bricks.
enum HurtKind { HK_BLAST, HK_SAWN, HK_FELL };
struct Breach {
  int tile = -1, src = -1, kind = HK_BLAST;  // src: which solid of its tile, counted as they were built
  vec3 c, n;                                 // the middle of the hole, and the way the wall there looked
  float r = 2, lf = 9, rt = 9, dn = 9, up = 9;  // radius, and how far it may reach before a corner, a floor or the roof stops it
  uint32_t seed = 1;
  float t = -1e9f;  // when it came about
  vec3 col{.5f, .3f, .24f};
  uint8_t mat = M_BRICK;
  bool in = false, foot = false;  // in: through a wall inside the house. foot: open down to the floor, so one can walk in
  vec3 V() const { return fabsf(n.y) > .7f ? vec3{1, 0, 0} : vec3{0, 1, 0}; }
  vec3 U() const { return cross(V(), n); }
  bool level() const { return fabsf(n.y) > .7f; }  // through a floor or a roof
  float half() const { return kind == HK_SAWN ? .60f : r * .74f; }
};
// What a house is made of, for the wrecker: its solids and its triangles are the runs from .. to of the lists of its tile.
static const int RAYS = 20;  // corners of a hole
// The ragged outline of a hole about its middle: one corner on each of RAYS rays. k > 1 gives the rings of bare brick and of soot around it.
static void outline(const Breach &b, vec2 *o, float k0 = 1, float k1 = 1, uint32_t salt = 0) {
  Rng g(b.seed), h(b.seed * 31u + salt);
  for (int i = 0; i < RAYS; i++) {
    const float a = TAU * (i + g.r(-.3f, .3f)) / RAYS, c = cosf(a), s = sinf(a), n = g.r(.80f, 1.14f) * (i & 1 ? .93f : 1.05f), w = g.r(.97f, 1.04f), j = h.r(k0, k1);
    float q = b.kind == HK_SAWN ? w / std::max(fabsf(c) / .62f, fabsf(s) / 1.12f) : b.r * n;
    if (b.foot && b.kind != HK_SAWN && s < -.12f) q = std::max(q, std::min(b.dn / -s * 1.02f, b.r * 1.6f));
    const float lim = std::min(std::min(c > 1e-4f ? b.rt / c : 1e9f, c < -1e-4f ? b.lf / -c : 1e9f), std::min(s > 1e-4f ? b.up / s : 1e9f, s < -1e-4f ? b.dn / -s : 1e9f));
    if (k1 <= 1)
      q = std::min(q, lim);
    else
      q = std::min(q, lim) * j + (b.kind == HK_SAWN ? .03f : .05f);
    o[i] = {c * q, s * q};
  }
}

// Cuts holes out of finished geometry.
struct Cutter {
  static const int MAXV = 20;
  struct Frag {
    int n = 0;
    Vtx v[MAXV];
    vec3 q[MAXV];
  };  // a convex piece of a triangle; q: the same corners seen from the hole: along the wall, up, out
  const Breach &b;
  vec3 U, V;
  vec2 hole[RAYS], bare[RAYS], soot[RAYS];
  float rh = 0, rs = 0, deep, out;
  explicit Cutter(const Breach &w, float in_, float out_) : b(w), U(w.U()), V(w.V()), deep(-in_), out(out_) {
    outline(b, hole);
    outline(b, bare, b.kind == HK_SAWN ? 1.02f : 1.05f, b.kind == HK_SAWN ? 1.08f : 1.34f, 5);
    outline(b, soot, b.kind == HK_SAWN ? 1.25f : 1.7f, b.kind == HK_SAWN ? 1.4f : 2.2f, 9);
    for (int i = 0; i < RAYS; i++) rh = std::max(rh, len(hole[i])), rs = std::max(rs, len(soot[i]));
  }
  vec3 to(vec3 p) const {
    p -= b.c;
    return {dot(p, U), dot(p, V), dot(p, b.n)};
  }
  // Splits f by the plane where dot(q, n) = d: what lies above it goes to a, the rest to z.
  static void split(const Frag &f, vec3 n, float d, Frag *a, Frag *z) {
    if (a) a->n = 0;
    if (z) z->n = 0;
    for (int i = 0; i < f.n; i++) {
      const int j = (i + 1) % f.n;
      const float s = dot(f.q[i], n) - d, t = dot(f.q[j], n) - d;
      auto put = [](Frag *o, const Vtx &v, vec3 q) {
        if (o && o->n < MAXV) o->v[o->n] = v, o->q[o->n++] = q;
      };
      if (s >= 0) put(a, f.v[i], f.q[i]);
      if (s <= 0) put(z, f.v[i], f.q[i]);
      if ((s > 0 && t < 0) || (s < 0 && t > 0)) {
        const float k = s / (s - t);
        const Vtx &A = f.v[i], &B = f.v[j];
        Vtx m = A;
        m.p = lerpM(A.p, B.p, k);
        m.n = lerpM(A.n, B.n, k);
        m.uv = A.uv + (B.uv - A.uv) * k;
        for (int e = 0; e < 4; e++) m.c[e] = (uint8_t)lrintf(lerpM(A.c[e], B.c[e], k));
        const vec3 q = lerpM(f.q[i], f.q[j], k);
        put(a, m, q);
        put(z, m, q);
      }
    }
  }
  static void put(Mesh &m, const Frag &f) {
    if (f.n < 3) return;
    vec3 a{0, 0, 0};
    for (int i = 2; i < f.n; i++) a += cross(f.v[i - 1].p - f.v[0].p, f.v[i].p - f.v[0].p);
    if (dot(a, a) < 4e-9f) return;  // a sliver
    const uint32_t k = (uint32_t)m.v.size();
    m.v.insert(m.v.end(), f.v, f.v + f.n);
    for (int i = 2; i < f.n; i++) {
      m.i.push_back(k);
      m.i.push_back(k + i - 1);
      m.i.push_back(k + i);
    }
  }
  static vec3 nor(vec2 a, vec2 c) {  // across the line from a to c, pointing away from the middle of the hole
    vec2 e = norm(c - a);
    return {e.y, -e.x, 0};
  }
  static bool walls(uint8_t m) { return m == M_BRICK || m == M_STONE || m == M_FACADE || m == M_CURTAIN || m == M_PLAIN; }
  void darken(Frag &f) const {
    for (int i = 0; i < f.n; i++) {
      const float d = len(vec2{f.q[i].x, f.q[i].y}) / rh, k = b.kind == HK_SAWN ? 1 : lerpM(.30f, 1, smooth(.75f, 1.85f, d));
      for (int e = 0; e < 3; e++) f.v[i].c[e] = (uint8_t)(f.v[i].c[e] * k);
      if(b.kind==HK_BLAST && d<1.6f){
        f.v[i].m[2]=(uint8_t)(f.v[i].m[2]*smooth(1.13f,1.6f,d));
        if(f.v[i].m[0]==M_GLOW && d<1.13f)f.v[i].m[0]=M_METAL;
      }
    }
  }
  // One triangle: whatever of it survives goes to m. Returns false when it is out of reach and may stay as it is.
  bool eat(Mesh &m, const Vtx &A, const Vtx &B, const Vtx &C, bool pane) const {
    Frag f;
    f.n = 3;
    f.v[0] = A;
    f.v[1] = B;
    f.v[2] = C;
    for (int i = 0; i < 3; i++) f.q[i] = to(f.v[i].p);
    const vec3 *q = f.q;
    const float w0 = std::min({q[0].z, q[1].z, q[2].z}), w1 = std::max({q[0].z, q[1].z, q[2].z});
    if (w1 < deep || w0 > out) return false;
    if (std::min({q[0].x, q[1].x, q[2].x}) > rs || std::max({q[0].x, q[1].x, q[2].x}) < -rs || std::min({q[0].y, q[1].y, q[2].y}) > rs ||
        std::max({q[0].y, q[1].y, q[2].y}) < -rs)
      return false;
    const uint8_t mat = A.m[0];
    if (famOf(mat) == FM_GROUND || (mat == M_GRASS && !b.level())) return false;
    const vec3 mid = (q[0] + q[1] + q[2]) / 3;
    const float at = len(vec2{std::min({q[0].x, q[1].x, q[2].x}) + std::max({q[0].x, q[1].x, q[2].x}), std::min({q[0].y, q[1].y, q[2].y}) + std::max({q[0].y, q[1].y, q[2].y})}) * .5f;  // the same for both halves of a window
    if (pane) return at < rh * 1.25f;  // glass near a blast is gone altogether
    const float area = len(cross(B.p - A.p, C.p - A.p));
    if (mat == M_WINDOW && b.kind == HK_BLAST && at < rh * 1.7f && area < 12) {  // a blown window: a black hole with the sash still in it
      const uint32_t k = (uint32_t)m.v.size();
      for (int i = 0; i < 3; i++) {
        Vtx v = f.v[i];
        v.m[0] = M_PLAIN;
        v.m[1] = 240;
        v.m[2] = v.m[3] = 0;
        v.c[0] = v.c[1] = v.c[2] = 9;
        f.v[i] = v;
      }
      if (at > rh * 1.1f) {
        m.v.insert(m.v.end(), f.v, f.v + 3);
        for (int i = 0; i < 3; i++) m.i.push_back(k + i);
        return true;
      }
    }
    const bool face = fabsf(dot(norm(A.n), b.n)) > .7f && fabsf(mid.z) < .5f && walls(f.v[0].m[0]) && area > .15f;
    Frag a, z, c, d, e;
    if (w0 < deep) {
      split(f, {0, 0, 1}, deep, &a, &z);
      put(m, z);
      f = a;
    }
    if (w1 > out) {
      split(f, {0, 0, 1}, out, &z, &a);
      put(m, z);
      f = a;
    }
    for (int i = 0; i < RAYS && f.n > 2; i++) {
      const vec2 h0 = hole[i], h1 = hole[(i + 1) % RAYS];
      const vec2 r0 = norm(h0), r1 = norm(h1);
      split(f, {-r0.y, r0.x, 0}, 0, &a, nullptr);
      if (a.n < 3) continue;
      split(a, {r1.y, -r1.x, 0}, 0, &c, nullptr);
      if (c.n < 3) continue;
      vec3 g = nor(h0, h1);
      split(c, g, g.x * h0.x + g.y * h0.y, &d, nullptr);
      if (d.n < 3) continue;
      if (face) {
        const vec2 b0 = bare[i], b1 = bare[(i + 1) % RAYS], s0 = soot[i], s1 = soot[(i + 1) % RAYS];
        g = nor(b0, b1);
        split(d, g, g.x * b0.x + g.y * b0.y, &e, &a);
        if (a.n > 2) {  // the finish is off: what the wall is built of
          const bool br = b.mat == M_BRICK || b.mat == M_FACADE;
          const vec3 col = b.in ? vec3{.62f, .57f, .50f} : br ? lerpM(b.col, vec3{.44f, .23f, .17f}, .55f) : vec3{.50f, .49f, .46f};
          for (int j = 0; j < a.n; j++) {
            Vtx &v = a.v[j];
            v.m[0] = br && !b.in ? M_BRICK : M_STONE;
            v.m[1] = 235;
            v.m[2] = 0;
            v.m[3] = 128;
            v.uv = {a.q[j].x, a.q[j].y};
            v.c[0] = MB::b8(col.x);
            v.c[1] = MB::b8(col.y);
            v.c[2] = MB::b8(col.z);
          }
          darken(a);
          put(m, a);
        }
        if (e.n < 3) continue;
        g = nor(s0, s1);
        split(e, g, g.x * s0.x + g.y * s0.y, &c, &a);
        darken(a);
        put(m, a);
        put(m, c);
      } else {
        darken(d);
        put(m, d);
      }
    }
    return true;
  }
  void run(Mesh &m, bool pane = false, uint32_t from = 0, uint32_t to_ = ~0u) const {
    if (m.i.empty()) return;
    const float R = rs + std::max(out, -deep);
    const vec3 lo = b.c - vec3{R, R, R}, hi = b.c + vec3{R, R, R};
    to_ = std::min(to_, (uint32_t)m.i.size());
    size_t w = from;
    Mesh o;
    for (size_t k = from; k + 2 < to_; k += 3) {
      const Vtx &A = m.v[m.i[k]], &B = m.v[m.i[k + 1]], &C = m.v[m.i[k + 2]];
      auto off = [&](float a, float c, float e, float l, float h) { return (a < l && c < l && e < l) || (a > h && c > h && e > h); };
      const bool keep = off(A.p.x, B.p.x, C.p.x, lo.x, hi.x) || off(A.p.z, B.p.z, C.p.z, lo.z, hi.z) || off(A.p.y, B.p.y, C.p.y, lo.y, hi.y) || !eat(o, A, B, C, pane);
      if (keep) {
        m.i[w] = m.i[k];
        m.i[w + 1] = m.i[k + 1];
        m.i[w + 2] = m.i[k + 2];
        w += 3;
      }
    }
    if (to_ < m.i.size())
      m.i.erase(m.i.begin() + w, m.i.begin() + to_);
    else
      m.i.resize(w);
    const uint32_t v0 = (uint32_t)m.v.size();
    m.v.insert(m.v.end(), o.v.begin(), o.v.end());
    for (uint32_t i : o.i) m.i.push_back(v0 + i);
  }
};

// A house opened up: its solid divided into storeys and rooms, and which of the rooms can be got into.
