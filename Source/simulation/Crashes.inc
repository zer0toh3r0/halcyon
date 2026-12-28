// ============================================================================
//  9. DRIVING AND CRASHING
//     Rigid bodies on four sprung wheels, wrapped in a lattice of nodes that
//     bends. A contact is a point with a depth: while the metal can still give
//     it only resists with the force the sheet yields at and the lattice takes
//     the depth; once it has folded up the contact turns hard. That is what
//     makes a crash take time and stop a car over half a metre of crumple.
// ============================================================================

static const float CAR_G = 11.5f;  // a little more than real, so that cars feel planted and fall quickly

// How each car drives, on top of its VehSpec.
struct Feel {
  float front, rear, lean, turn, hand, spin;
  int gears;
  float red, pull, cam = 0;
};  // tyre grip front and rear, share of cornering force that rolls the body, steering quickness, handbrake turn, wheelspin the engine may cause, gears, red
    // line, extra pull for the heavy ones, revs at which the valve timing changes (0 = never)
static const Feel FEEL[VK_NEEDLE] = {{1.02f, 1.06f, .95f, 1.0f, 1.00f, .96f, 4, 5400, 1},      {1.02f, 1.08f, .92f, 1.0f, 1.00f, .94f, 4, 5600, 1},
                                        {1.04f, 1.08f, .85f, 1.25f, 1.05f, .95f, 5, 6400, 1.15f}, {1.06f, 1.10f, .45f, 1.45f, 1.05f, .96f, 6, 8000, 1},
                                        {1.05f, 1.00f, .80f, 1.15f, 1.20f, 1.35f, 4, 6200, 1},    {.98f, 1.08f, 1.0f, .85f, .85f, .93f, 5, 5400, 1},
                                        {.96f, 1.08f, .95f, .75f, .70f, .93f, 5, 5600, 1},        {1.05f, 1.07f, .70f, 1.2f, 1.10f, 1.02f, 5, 6000, 1},
                                        {.97f, 1.10f, 1.0f, .85f, .75f, .93f, 5, 4800, 1.3f},     {.95f, 1.12f, .95f, .7f, .50f, .92f, 5, 3400, 1.7f},
                                        {.95f, 1.14f, .95f, .62f, .40f, .92f, 5, 2700, 2.0f},
                                        {1.10f, 1.06f, .70f, 1.40f, 1.15f, .97f, 5, 8400, 1.05f, 5800},   // turns in like a kart and lifts a wheel over it
                                        {1.05f, 1.04f, .55f, 1.42f, 1.15f, 1.06f, 6, 9000, 1.02f, 5850},  // balanced; the tail comes when asked
                                        {1.05f, 1.12f, .45f, 1.40f, 1.02f, .97f, 5, 8000, 1.02f, 5800},   // weight over the driven wheels
                                        {1.11f, 1.08f, .78f, 1.24f, 1.05f, .96f, 5, 7400, 1.05f, 5200},   // the SH pushes itself round the bend
                                        {1.12f, 1.06f, .45f, 1.36f, 1.15f, 1.00f, 5, 8200, 1.02f, 5400},
                                        {1.01f, 1.10f, .81f, 1.06f, .88f, .94f, 2, 7200, 1.08f},
                                        {1.04f, 1.06f, .9f, 1.26f, 1.05f, .94f, 5, 6500, 1.2f},
  {},{},{},{}, // the original two-wheelers use Riding.inc
  {1.04f,1.11f,0.80f,1.27f,1.06f,0.94f,2,7600,1.14f},
  {1.02f,1.08f,1.02f,1.39f,1.10f,0.91f,2,6800,1.21f},
  {1.00f,1.03f,0.92f,0.99f,1.14f,1.09f,6,6450,1.09f},
  {1.01f,1.09f,1.07f,1.19f,0.95f,0.94f,5,5950,1.31f},
  {0.97f,1.09f,0.91f,0.82f,0.73f,0.96f,6,5100,1.34f},
  {1.01f,1.08f,1.00f,0.91f,0.91f,0.98f,6,5250,1.16f},
  {1.04f,1.05f,0.93f,1.08f,1.12f,1.08f,6,6200,1.19f},
  {0.97f,1.11f,0.91f,0.78f,0.75f,0.92f,5,4950,1.10f},
  {0.95f,1.09f,1.05f,0.73f,0.68f,0.92f,6,3800,1.56f},
  {0.93f,1.14f,1.03f,0.65f,0.51f,0.91f,6,3150,1.78f},
  {0.96f,1.14f,0.97f,0.71f,0.46f,0.91f,5,3050,1.92f},
  {1.08f,1.05f,0.49f,1.46f,1.17f,1.12f,6,8100,1.02f},
  {1.06f,1.14f,0.46f,1.26f,0.95f,0.92f,2,9800,1.05f},
  {1.09f,1.06f,0.55f,1.37f,1.23f,1.19f,6,7850,1.03f},
  {1.02f,1.05f,0.74f,1.07f,1.08f,1.04f,6,6650,1.03f},
  {1.08f,1.14f,0.37f,1.43f,0.96f,1.02f,7,9200,1.00f},
  {1.05f,1.17f,0.40f,1.27f,0.92f,1.01f,7,9350,1.00f},
  {0.99f,1.11f,0.76f,0.86f,0.74f,0.92f,6,5500,1.23f}
};

// What a kind of vehicle is like from outside: where its skin is, how far each node may move and what it takes to bend it.
struct Hull {
  vec3 rest[LN], shape[LN], lo[LN], hi[LN], invI;
  float give[LN], top[LX], tuck, yield, R, low;
  int skin[LN],
      n = 0;  // rest: lattice nodes, shape: the same nodes pulled in to the real outline (bonnet, roof, sloping glass). lo, hi: limits of displacement
  void make(int kind) {
    static const float T[VK_N][LX] = {{.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                      {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                      {.80f, .98f, 1, 1, .84f, .62f, .52f},
                                      {.74f, .82f, .96f, 1, .82f, .62f, .46f},
                                      {.62f, .68f, .95f, 1, .80f, .66f, .56f},
                                      {.94f, 1, 1, 1, .86f, .66f, .60f},
                                      {.60f, .95f, 1, 1, 1, .68f, .54f},
                                      {.60f, .66f, .97f, 1, .76f, .64f, .54f},
                                      {.98f, 1, 1, 1, 1, .82f, .54f},
                                      {1, 1, 1, 1, 1, .84f, .78f},
                                      {1, 1, 1, 1, 1, 1, .98f},
                                      {.68f, .95f, 1, 1, .78f, .62f, .46f},
                                      {.60f, .68f, .78f, .92f, .68f, .58f, .40f},
                                      {.72f, .76f, .92f, 1, .72f, .56f, .40f},
                                      {.64f, .72f, .95f, 1, .72f, .58f, .40f},
                                      {.64f, .72f, .95f, 1, .72f, .58f, .40f},
                                      {.51f,.74f,.99f,1,.91f,.65f,.57f},
                                      {.43f,.50f,.56f,.62f,1,.98f,.54f},
                                      {.8f, .9f, .75f, .8f, .9f, 1, .8f},
                                      {.6f, .7f, .6f, .7f, .8f, 1, .8f},
                                      {.7f, .9f, .8f, .6f, .8f, 1, .8f},
                                      {.6f, .8f, .8f, .7f, .8f, 1, .8f},
#include "vehicles/ImpactProfiles.inc"
};
    const VehSpec &s = VEH[kind];
    vec3 h = s.half;
    float sx = 2 * h.x / (LX - 1), sy = 2 * h.y / (LY - 1), sz = 2 * h.z / (LZ - 1);
    bool tall = coachBus(kind) || workTruck(kind) || kind == VK_VAN || kind == VK_KEI || kind==VK_TILLER, car = s.cls == VC_CAR;
    tuck = !car ? .5f : tall ? .97f : .84f;
    low = s.cy - h.y + (car ? .05f : 0);
    for (int i = 0; i < LX; i++) top[i] = T[kind][i];
    for (int i = 0; i < LX; i++)
      for (int j = 0; j < LY; j++)
        for (int k = 0; k < LZ; k++) {
          int n0 = (i * LY + j) * LZ + k;
          vec3 p = rest[n0] = latticeRest(s, i, j, k);
          int e = std::min(i, LX - 1 - i);
          float ty = s.cy - h.y + 2 * h.y * top[i];
          p.y = j == 0 ? low + (e == 0 && car ? .06f : 0) : lerpM(low, ty, j * .5f);
          if (j == 2) p.z *= tuck;
          shape[n0] = p;
          if (e == 0 || j != 1 || k == 0 || k == LZ - 1) skin[n++] = n0;
          float cx = std::min(sx * (e == 0   ? .90f
                                    : e == 1 ? .68f
                                             : .20f),
                              e == 0 ? .95f : .62f),
                cz = k == 0 || k == LZ - 1 ? std::min(sz * .72f, .46f) : .22f, cy = j == 2 ? std::min(sy * .60f, .55f) : .16f;
          lo[n0] = {i < 3 ? -.12f : -cx, -cy, k < 2 ? -.14f : -cz};
          hi[n0] = {i > 3 ? .12f : cx, j == 0 ? .22f : j == 2 && e == 1 && !tall ? .44f : .26f, k < 2 ? cz : .14f};
          give[n0] = e == 0 ? 1 : e == 1 ? .7f : j == 2 ? .5f : .34f;
        }
    vec3 b = h * h;
    float m = s.mass;
    invI = vec3{1 / (m * (b.y + b.z) * .42f), 1 / (m * (b.x + b.z) * .30f), 1 / (m * (b.x + b.y) * .34f)};
    yield = m * 11.5f;
    R = len(h) + .15f;
  }
};
struct Hulls {
  Hull h[VK_N];
  Hulls() {
    for (int k = 0; k < VK_N; k++) h[k].make(k);
  }
  const Hull &operator[](int k) const { return h[k]; }
};
static const Hulls gHull;

// The links of the lattice: along each axis and across every face of its cells.
struct Links {
  struct L {
    uint8_t a, b;
    float k;
  };
  std::vector<L> l;
  Links() {
    auto id = [](int i, int j, int k) { return (uint8_t)((i * LY + j) * LZ + k); };
    auto in = [](int i, int j, int k) { return i >= 0 && j >= 0 && k >= 0 && i < LX && j < LY && k < LZ; };
    static const int D[9][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, 1, 0}, {1, -1, 0}, {1, 0, 1}, {1, 0, -1}, {0, 1, 1}, {0, 1, -1}};
    for (auto &d : D)
      for (int i = 0; i < LX; i++)
        for (int j = 0; j < LY; j++)
          for (int k = 0; k < LZ; k++)
            if (in(i + d[0], j + d[1], k + d[2]))
              l.push_back({id(i, j, k), id(i + d[0], j + d[1], k + d[2]), std::abs(d[0]) + std::abs(d[1]) + std::abs(d[2]) == 1 ? .30f : .16f});
  }
};
static const Links gLinks;

// A vehicle as the collision code sees it during one tick: axes, mass and its skin in the world, bent as it is now.
struct Shell {
  Vehicle *c = nullptr;
  const Hull *h = nullptr;
  vec3 X, Y, Z, O, G, lo, hi, P[LN], i0, i1, i2, v0;
  float im = 0, work = 0, bang = 0, slide = 0;
  vec3 at, away, l0, l1, slideP, slideV, move;
  int foe = -1;
  bool deep = false;  // work: energy lost to metal per kilogram; bang: hardest closing speed this tick, at: where, away: which way is out of the other body
                      // there, l0, l1: corners of the touching part, body frame, foe: against which vehicle
  void pose(Vehicle &v) {
    c = &v;
    h = &gHull[v.kind];
    X = v.fwd();
    Y = v.up();
    Z = v.right();
    O = v.p;
    G = O + Y * v.s().cgY;
    im = 1 / v.s().mass;
    vec3 d = h->invI;
    i0 = X * (d.x * X.x) + Y * (d.y * Y.x) + Z * (d.z * Z.x);
    i1 = X * (d.x * X.y) + Y * (d.y * Y.y) + Z * (d.z * Z.y);
    i2 = X * (d.x * X.z) + Y * (d.y * Y.z) + Z * (d.z * Z.z);
  }
  void fix() {
    im = 0;
    i0 = i1 = i2 = {0, 0, 0};
  }  // stands like a rock
  void set(Vehicle &v) {
    pose(v);
    work = bang = slide = 0;
    foe = -1;
    deep = false;
    v0 = v.v;
    move = {0, 0, 0};
    l0 = {1e9f, 1e9f, 1e9f};
    l1 = l0 * -1.f;
    lo = {1e9f, 1e9f, 1e9f};
    hi = lo * -1.f;
    bool bent = v.dent >= 0 || v.soft;
    for (int k = 0; k < h->n; k++) {
      int n = h->skin[k];
      vec3 shape=h->shape[n];
      if(v.tune.wide)shape.z*=v.s().half.z/VEH[v.kind].half.z;
      shape.y+=UL::drop(v.kind,v.tune);
      vec3 p = world(bent ? shape + v.d[n] : shape);
      P[n] = p;
      lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
      hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
  }
  vec3 world(vec3 l) const { return O + X * l.x + Y * l.y + Z * l.z; }
  vec3 turnIn(vec3 a) const { return {dot(a, X), dot(a, Y), dot(a, Z)}; }
  vec3 local(vec3 p) const { return turnIn(p - O); }
  float roof(float x) const {
    const VehSpec &s = c->s();
    const float u = clampf((x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    const int i = (int)u;
    return s.cy + s.half.y * (2 * lerpM(h->top[i], h->top[i + 1], u - i) - 1);
  }  // height of the undented body x metres ahead of its middle
  vec3 vel(vec3 p) const { return c->v + cross(c->w, p - G); }
  vec3 spin(vec3 t) const { return {dot(i0, t), dot(i1, t), dot(i2, t)}; }
  void push(vec3 p, vec3 J) {
    c->v += J * im;
    c->w += spin(cross(p - G, J));
  }  // an impulse at a point
  float easy(vec3 p, vec3 n) const {
    vec3 r = cross(p - G, n);
    return im + dot(r, spin(r));
  }  // how easily that point moves along n, 1/kg
  // Is a point (body frame, moving at vl) inside the bent body, grown by rad? Gives the way out through the side it came in by. over, under: how far the body
  // the point belongs to reaches below and above it. Out over the top or underneath the whole of that body has to go, not the point alone, or bonnets would act
  // as wedges and lift the car in front (a truck at speed does climb over a car).
  bool inside(vec3 l, vec3 vl, float rad, vec3 &n, float &depth, bool sides = false, float over = 0, float under = 0) const {
    const VehSpec &s = c->s();
    if (!(fabsf(l.x) <= s.half.x + rad + .15f) || fabsf(l.z) > s.half.z + rad + .15f || l.y < h->low - rad - .1f || l.y > s.cy + s.half.y + rad + .2f)
      return false;
    float u = clampf((l.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    int i = (int)u;
    float ty = s.cy - s.half.y + 2 * s.half.y * lerpM(h->top[i], h->top[i + 1], u - i), by = h->low,
          hz = s.half.z * lerpM(1.f, h->tuck, sat((l.y - s.cy + s.half.y * .3f) / s.half.y)), xf = s.half.x, xr = -s.half.x, zl = -hz, zr = hz;
    if (c->dent >= 0 || c->soft) {
      xf += latticeAt(s, c->d, {s.half.x, l.y, l.z}).x;
      xr += latticeAt(s, c->d, {-s.half.x, l.y, l.z}).x;
      zr += latticeAt(s, c->d, {l.x, l.y, s.half.z}).z;
      zl += latticeAt(s, c->d, {l.x, l.y, -s.half.z}).z;
      ty += latticeAt(s, c->d, {l.x, s.cy + s.half.y, l.z}).y;
    }
    const float D[6] = {xf - l.x + rad, l.x - xr + rad, zr - l.z + rad, l.z - zl + rad, ty - l.y + rad, l.y - by + rad},
                in[6] = {-vl.x, vl.x, -vl.z, vl.z, -vl.y, vl.y};
    static const vec3 N[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, 1, 0}, {0, -1, 0}};
    float best = 1e9f;
    int b = -1;
    for (int k = 0; k < 6; k++) {
      if (D[k] <= 0) return false;
      if (sides && k > 3) continue;
      float way = k == 4 ? D[k] + over : k == 5 ? D[k] + under : D[k], q = way / (std::max(in[k], 0.f) + .5f);
      if (way > D[k] && way > .16f + .03f * std::max(in[k], 0.f)) q *= 5;
      if (q < best) {
        best = q;
        b = k;
      }
    }
    if (b < 0) return false;
    n = N[b];
    depth = D[b];
    return true;
  }
};

// One contact. n points towards a. b is null when a touches the world.
struct Hit {
  Shell *a, *b;
  vec3 p, n;
  float depth;
  int na = -1, nb = -1, sol = -1;
  float grip = .25f, wide = 1;
  bool soft = false;
  float cap = 1e18f, e = 0, mn = 0, mt = 0, jn = 0, jt = 0, v0 = 0, vt = 0, left = 0, part = 1, mid = 0;
  bool level = false;
  vec3 t, an, bn, at, bt, ian, ibn, iat, ibt;
};  // na, nb: the lattice node that touches, -1 when the point lies between nodes; wide: how many nodes' worth of metal resists; left: depth the metal could
    // not take; part: a's share of the crumple; level: two upright cars push each other, mid: half way up the height they share

// ---- finding contacts --------------------------------------------------------
struct Contacts {
  std::vector<Hit> hit;
  std::vector<int> near;
  static bool holds(const Solid &s, vec3 p) {
    float u, v;
    return p.y > s.y0 && s.local(p.x, p.z, u, v) && p.y < s.top(u);
  }
  // The way out of a solid for a point inside it that moves at v: through the face it entered by, never one that is buried in a neighbouring solid. from: the
  // middle of the body, which must end up outside.
  bool wayOut(int id, vec3 p, vec3 v, vec3 from, vec3 &n, float &depth) const {
    const Solid &s = W.sol[id];
    float u, w;
    if (p.y <= s.y0 || !s.local(p.x, p.z, u, w)) return false;
    float sl, ty = s.top(u, &sl);
    if (p.y >= ty) return false;
    float best = 1e9f;
    bool first = true;
    auto face = [&](vec3 m, float d, bool side) {
      if (d < 0) return;
      float q = d / (std::max(-dot(v, m), 0.f) + .5f);
      if (dot(from - p, m) + .25f < d) q += 20;
      if (side && (d > .02f || !first))
        for (int o : near)
          if (o != id && holds(W.sol[o], p + m * (d + .04f))) {
            q += 10;
            break;
          }
      first = false;
      if (q < best) {
        best = q;
        n = m;
        depth = d;
      }
    };
    vec3 up = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
    float dt = (ty - p.y) * up.y;
    if (dt < .07f && from.y > ty - .1f) {
      n = up;
      depth = dt;
      return true;
    }
    face(up, dt, false);
    if (s.y0 > .5f) face({0, -1, 0}, p.y - s.y0, false);
    if (s.t == SOL_CYL) {
      float r = sqrtf(u * u + w * w);
      face(r > .01f ? vec3{(u * s.cs - w * s.sn) / r, 0, (u * s.sn + w * s.cs) / r} : norm(flat(from - p)), s.hx - r, true);
    } else if (s.t == SOL_POLY) {
      for (int i = 0; i < s.np; i++) {
        vec2 a = s.pt[i], e = norm(s.pt[(i + 1) % s.np] - a), o{e.y, -e.x};
        face({o.x, 0, o.y}, -((u - a.x) * o.x + (w - a.y) * o.y), true);
      }
    } else {
      face({s.cs, 0, s.sn}, s.hx - u, true);
      if (s.t == SOL_BOX) face({-s.cs, 0, -s.sn}, s.hx + u, true);
      face({-s.sn, 0, s.cs}, s.hz - w, true);
      face({s.sn, 0, -s.cs}, s.hz + w, true);
    }
    return best < 1e9f;
  }
  void add(Shell &a, Shell *b, vec3 p, vec3 n, float depth, int na, int nb, float grip, int sol = -1, float wide = 1) {
    Hit h;
    h.a = &a;
    h.b = b;
    h.p = p;
    h.n = n;
    h.depth = depth;
    h.na = na;
    h.nb = nb;
    h.grip = grip;
    h.sol = sol;
    h.wide = wide;
    hit.push_back(h);
  }
  // Contacts of a body with the land and everything standing on it.
  void world(Shell &s) {
    const Hull &h = *s.h;
    float ground = terrainY(s.G.x, s.G.z);
    if (s.lo.y < ground + .02f || !terrainFlat(s.G.x, s.G.z) || !terrainFlat(s.lo.x, s.lo.z) || !terrainFlat(s.hi.x, s.hi.z))
      for (int k = 0; k < h.n; k++) {
        vec3 p = s.P[h.skin[k]];
        float y = terrainY(p.x, p.z);
        if (p.y >= y) continue;
        vec3 n = terrainN(p.x, p.z);
        float d = (y - p.y) * n.y;
        if (d > .9f && terrainY(s.G.x, s.G.z) < y - .8f) {
          n = norm(flat(s.G - p));
          d = .3f;
        }
        add(s, nullptr, p, n, d, h.skin[k], -1, .42f);
      }
    near.clear();
    float R = h.R;
    vec3 c = (s.lo + s.hi) * .5f;
    W.near(c.x, c.z, R, [&](int i, const Solid &q) {
      if (q.y0 > s.hi.y || std::max(q.ya, q.yb) < s.lo.y) return false;
      vec2 r = q.reach();
      if (q.cx + r.x < s.lo.x || q.cx - r.x > s.hi.x || q.cz + r.y < s.lo.z || q.cz - r.y > s.hi.z) return false;
      near.push_back(i);
      return false;
    });
    for (int id : near) {
      const Solid &q = W.sol[id];
      vec2 r = q.reach();
      int from = (int)hit.size();
      if (q.prop < 0 && (q.thin || q.yb > s.hi.y) && (q.t == SOL_BOX || q.t == SOL_WEDGE) && std::min(q.hx, q.hz) < .2f &&
          std::max(q.hx, q.hz) > .5f) {  // a fence or a thin wall: at speed the nodes would step over it, so whatever is on the far side of it from the middle
                                         // of the body has hit it
        float gu, gv, sg;
        q.local(s.G.x, s.G.z, gu, gv);
        const bool ax = q.hx < q.hz;
        const float hT = ax ? q.hx : q.hz, hL = ax ? q.hz : q.hx, gT = ax ? gu : gv, gL = ax ? gv : gu;
        sg = gT < 0 ? -1.f : 1.f;
        if (fabsf(gT) > hT) {
          const vec3 n = (ax ? vec3{q.cs, 0, q.sn} : vec3{-q.sn, 0, q.cs}) * sg;
          for (int k = 0; k < h.n; k++) {
            vec3 p = s.P[h.skin[k]];
            float u, v;
            q.local(p.x, p.z, u, v);
            float pT = (ax ? u : v) * sg, pL = ax ? v : u, d = hT - pT;
            if (d < 0 || d > 1.1f) continue;
            float f = d / (gT * sg - pT), y = lerpM(p.y, s.G.y, f), l = lerpM(pL, gL, f);
            if (fabsf(l) < hL && fabsf(pL) < hL + .3f && y > q.y0 && y < q.top(ax ? 0 : l)) add(s, nullptr, p, n, d, h.skin[k], -1, .20f, id);
          }
          if ((int)hit.size() > from) continue;
        }
      }
      for (int k = 0; k < h.n; k++) {
        int nd = h.skin[k];
        vec3 p = s.P[nd];
        if (fabsf(p.x - q.cx) > r.x || fabsf(p.z - q.cz) > r.y) continue;
        vec3 n;
        float d;
        if (!wayOut(id, p, s.vel(p), s.G, n, d)) continue;
        if (n.y < .3f && q.prop < 0 && q.t != SOL_CYL) {
          float lift = q.top(clampf((p.x - q.cx) * q.cs + (p.z - q.cz) * q.sn, -q.hx, q.hx)) - p.y;
          if (lift < .27f && s.G.y + .1f > p.y + lift && dot(n, s.X) * (dot(s.vel(p), s.X) + s.c->in.thr) < 0) {
            n = norm(n * .45f + vec3{0, 1, 0});
            d = lift * n.y;
          }
        }  // the nose rides up over a stair instead of digging in
        add(s, nullptr, p, n, d, nd, -1, n.y > .7f ? .42f : .20f, id);
      }
      // posts and corners slip between the nodes: test the solid's upright edges against the body instead
      float rad = q.t == SOL_CYL ? q.hx : 0;
      if (rad > .6f) continue;
      int ne = q.t == SOL_CYL ? 1 : q.t == SOL_POLY ? q.np : 4;
      for (int e = 0; e < ne; e++) {
        float u = 0, v = 0;
        if (q.t == SOL_POLY) {
          u = q.pt[e].x;
          v = q.pt[e].y;
        } else if (ne == 4) {
          u = e & 1 ? q.hx : -q.hx;
          v = e & 2 ? q.hz : -q.hz;
        }
        float x = q.cx + (q.t == SOL_POLY ? u : u * q.cs - v * q.sn), z = q.cz + (q.t == SOL_POLY ? v : u * q.sn + v * q.cs);
        if (x < s.lo.x - rad || x > s.hi.x + rad || z < s.lo.z - rad || z > s.hi.z + rad) continue;
        float y0 = std::max(q.y0, s.lo.y), y1 = std::min(q.top(clampf(u, -q.hx, q.hx)), s.hi.y);
        if (y1 < y0 + (rad > 0 || q.prop >= 0 ? .03f : .24f)) continue;
        vec3 bn;  // the end of a low median is a kerb, not a post
        float bd = 1e9f, by = 0;
        for (int k = 0; k < 4; k++) {
          vec3 p{x, lerpM(y0, y1, .1f + .8f * k / 3), z}, l = s.local(p), n;
          float d;
          if (s.inside(l, s.turnIn(s.vel(p) * -1.f), rad, n, d, s.Y.y > .6f) && d < bd) {
            bd = d;
            bn = n;
            by = p.y;
          }
        }
        if (bd < 1e8f) {
          vec3 n = (s.X * bn.x + s.Y * bn.y + s.Z * bn.z) * -1.f;
          add(s, nullptr, {x, by, z}, n, bd, -1, -1, .22f, id, rad > 0 ? 3.2f : 2.2f);
        }
      }
      if (q.prop >= 0 && (int)hit.size() > from && knock(s, id, from)) hit.resize(from);
    }
  }
  // Contacts between two bodies: the nodes of each inside the other.
  void pair(Shell &a, Shell &b) {
    if (a.lo.x > b.hi.x || b.lo.x > a.hi.x || a.lo.z > b.hi.z || b.lo.z > a.hi.z || a.lo.y > b.hi.y || b.lo.y > a.hi.y) return;
    const bool level = dot(a.Y, b.Y) > .75f && a.c->s().cls == VC_CAR && b.c->s().cls == VC_CAR;
    for (int side = 0; side < 2; side++) {
      Shell &p = side ? b : a, &q = side ? a : b;
      for (int k = 0; k < p.h->n; k++) {
        int nd = p.h->skin[k];
        vec3 w = p.P[nd];
        if (w.x < q.lo.x || w.x > q.hi.x || w.y < q.lo.y || w.y > q.hi.y || w.z < q.lo.z || w.z > q.hi.z) continue;
        vec3 n;
        float d, over = 0, under = 0;
        const vec3 lp = level ? p.local(w) : vec3{0, 0, 0}, lq = q.local(w);
        if (level && !(p.c->s().mass > 2.2f * q.c->s().mass && len(p.c->v - q.c->v) > 15)) {
          over = std::max(0.f, lp.y - p.h->low);
          under = std::max(0.f, p.roof(lp.x) - lp.y);
        }
        if (!q.inside(lq, q.turnIn(p.vel(w) - q.vel(w)), 0, n, d, false, over, under)) continue;
        n = q.X * n.x + q.Y * n.y + q.Z * n.z;
        const bool push = level && fabsf(n.y) < .65f;
        if (push) n = norm(vec3{n.x, 0, n.z});
        if (side)
          add(a, &b, w, -n, d, -1, nd, .25f);
        else
          add(a, &b, w, n, d, nd, -1, .25f);
        if (push)
          hit.back().level = true, hit.back().mid = (std::max(w.y - over, w.y - lq.y + q.h->low) + std::min(w.y + under, w.y - lq.y + q.roof(lq.x))) * .5f;
      }
    }
  }
  bool knock(Shell &s, int id, int from);  // street furniture: true when it gave way
};

// ---- bending -----------------------------------------------------------------
static float nodeNoise(uint32_t gen, int n, int ch) {
  uint32_t h = gen * 73856093u ^ (uint32_t)n * 19349663u ^ (uint32_t)ch * 83492791u;
  h ^= h >> 13;
  h *= 0x5bd1e995u;
  h ^= h >> 15;
  return (h & 0xffff) / 32768.f - 1;
}  // -1..1, the same for one car every time
static vec3 clampNode(const Hull &h, int n, vec3 d) {
  return {clampf(d.x, h.lo[n].x, h.hi[n].x), clampf(d.y, h.lo[n].y, h.hi[n].y), clampf(d.z, h.lo[n].z, h.hi[n].z)};
}
// Pushes the skin in by up to depth along m (body frame), at one node or spread around a point. Returns how much the metal took; full is how much of its travel
// is used up.
static float dent(Vehicle &c, int node, vec3 at, vec3 m, float depth, float &full) {
  const Hull &h = gHull[c.kind];
  if (depth <= 0) return 0;
  auto used = [&](int n) {
    vec3 d = c.d[n];
    float cap =
        fabsf(m.x) * (m.x > 0 ? h.hi[n].x : -h.lo[n].x) + fabsf(m.y) * (m.y > 0 ? h.hi[n].y : -h.lo[n].y) + fabsf(m.z) * (m.z > 0 ? h.hi[n].z : -h.lo[n].z);
    return dot(d, m) / std::max(.05f, cap);
  };
  auto fold = [&](int n, float a) {  // a panel pushed from its end folds: the next row of nodes rises and swells out
    int i = n / (LY * LZ), j = n / LZ % LY, k = n % LZ;
    if (fabsf(m.x) > .6f) {
      int q = i + (m.x > 0 ? 1 : -1);
      if (q < 0 || q >= LX) return;
      int b = (q * LY + j) * LZ + k;
      float r = .70f + .30f * nodeNoise(c.gen, b, 1);
      if (j == 2) c.d[b].y += a * .66f * r * (k == 0 || k == LZ - 1 ? .55f : 1);
      if (k == 0 || k == LZ - 1) c.d[b].z += (k ? 1 : -1) * a * .20f * r;
      c.d[b] = clampNode(h, b, c.d[b]);
    } else if (m.y < -.6f && j == 2)
      for (int e : {0, LZ - 1}) {
        int b = (i * LY + 1) * LZ + e;
        c.d[b].z += (e ? 1 : -1) * a * .16f;
        c.d[b] = clampNode(h, b, c.d[b]);
      }
    vec3 t{0, nodeNoise(c.gen, n, 2), nodeNoise(c.gen, n, 3)};
    c.d[n] = clampNode(h, n, c.d[n] + projPlane(t, m) * (a * .20f));
  };
  c.soft = true;
  c.crushT = 0;
  if (node >= 0) {
    vec3 o = c.d[node];
    c.d[node] = clampNode(h, node, o + m * depth);
    c.pin[node] = 1;
    float got = dot(c.d[node] - o, m);
    fold(node, got);
    full = std::max(full, used(node));
    return got;
  }
  float ww = 0, w[LN];
  vec3 q0 = latticeAt(c.s(), c.d, at);
  for (int k = 0; k < h.n; k++) {
    int n = h.skin[k];
    vec3 e = h.shape[n] - at;
    e.y *= .45f;
    w[n] = expf(-dot(e, e) / .30f);
    if (dot(e, m) > .5f) w[n] = 0;
  }  // a deep narrow dent: only the near side moves
  for (int it = 0; it < 2; it++) {
    vec3 D[LN];
    for (int n = 0; n < LN; n++) D[n] = {0, 0, 0};
    for (int k = 0; k < h.n; k++) D[h.skin[k]] = m * w[h.skin[k]];
    ww = std::max(.12f, dot(latticeAt(c.s(), D, at), m));
    float left = depth - dot(latticeAt(c.s(), c.d, at) - q0, m);
    if (left < .002f) break;
    for (int k = 0; k < h.n; k++) {
      int n = h.skin[k];
      if (w[n] < .02f) continue;
      float a = std::min(left * w[n] / ww, depth * 1.6f);
      c.d[n] = clampNode(h, n, c.d[n] + m * a);
      if (w[n] > .5f) c.pin[n] = 1;
      if (w[n] > .35f && !it) {
        fold(n, a * .7f);
        full = std::max(full, used(n) * w[n]);
      }
    }
  }
  return std::max(0.f, dot(latticeAt(c.s(), c.d, at) - q0, m));
}
// The links of every kind of body when nothing is bent: from node to node, and how long they are.
struct LinkRest {
  struct R {
    vec3 r;
    float l0;
  };
  std::vector<R> k[VK_N];
  LinkRest() {
    for (int i = 0; i < VK_N; i++)
      for (auto &e : gLinks.l) {
        const vec3 r = gHull[i].rest[e.a] - gHull[i].rest[e.b];
        k[i].push_back({r, len(r)});
      }
  }
};
// One tick of the lattice: springs to its bent shape, links that carry the blow through the body, yield. kick: the body's own change of speed (body frame),
// which the loose metal resists.
static void bendStep(Vehicle &c, vec3 kick, float dt) {
  static const LinkRest rests;
  const Hull &h = gHull[c.kind];
  vec3 was[LN];
  memcpy(was, c.d, sizeof was);
  c.crushT += dt;
  float big = 0;
  for (int n = 0; n < LN; n++) {
    if (c.pin[n]) {
      c.dv[n] = {0, 0, 0};
      continue;
    }
    float g = h.give[n], w = lerpM(54.f, 27.f, g);
    c.dv[n] += (c.set[n] - c.d[n]) * (w * w * dt) - kick * (.20f * g);
    c.dv[n] *= 1 / (1 + 2 * .30f * w * dt);
    float l = len(c.dv[n]);
    if (l > 22) c.dv[n] *= 22 / l;
    c.d[n] += c.dv[n] * dt;
  }
  const int links = (int)gLinks.l.size();
  const LinkRest::R *rest = rests.k[c.kind].data();
  float as[LN * 9];  // how long each link means to be now
  for (int i = 0; i < links; i++) {
    const Links::L &e = gLinks.l[i];
    as[i] = len(rest[i].r + c.set[e.a] - c.set[e.b]);
  }
  for (int it = 0; it < 2; it++)
    for (int i = 0; i < links; i++) {
      const Links::L &e = gLinks.l[i];
      const vec3 a = rest[i].r + c.d[e.a] - c.d[e.b];
      const float la = len(a), lb = as[i], l0 = rest[i].l0;
      if (la < 1e-4f) continue;
      float k = e.k, x = la - lb;
      if (la > l0 * 1.08f) {
        k = .45f;
        x = std::max(x, la - l0 * 1.08f);
      }
      if (la < l0 * .24f) {
        k = .5f;
        x = la - l0 * .24f;
      }
      float ga = c.pin[e.a] ? .02f : h.give[e.a], gb = c.pin[e.b] ? .02f : h.give[e.b];
      vec3 q = a * (x * k / (la * (ga + gb)));
      c.d[e.a] -= q * ga;
      c.d[e.b] += q * gb;
    }
  for (int i = 0; i + 1 < LX; i++)
    for (int j = 0; j < LY * LZ; j++) {
      int a = i * LY * LZ + j, b = a + LY * LZ;
      float r = h.rest[b].x - h.rest[a].x, g = r + c.d[b].x - c.d[a].x;
      if (g < r * .16f) {
        float q = (r * .16f - g), t = c.pin[a] == c.pin[b] ? h.give[a] / (h.give[a] + h.give[b]) : c.pin[b];
        c.d[a].x -= q * t;
        c.d[b].x += q * (1 - t);
      }
    }  // rows never pass through each other
  for (int n = 0; n < LN; n++) {
    c.d[n] = clampNode(h, n, c.d[n]);
    vec3 e = c.d[n] - c.set[n];
    float l = len(e), y = lerpM(.034f, .046f, h.give[n]);
    if (l > y) c.set[n] += e * (1 - y / l);
    vec3 nv = (c.d[n] - was[n]) / dt;
    c.dv[n] = lerpM(c.dv[n], nv, .5f);
    float lv = len(c.dv[n]);
    if (lv > 22) c.dv[n] *= 22 / lv;
    big = std::max(big, std::max(l * 6, lv));
    c.pin[n] = 0;
  }
  if (c.crushT > .35f && big < .06f) {
    memcpy(c.d, c.set, sizeof c.d);
    for (vec3 &v : c.dv) v = {0, 0, 0};
    c.soft = false;
  }
  float move = 0;
  if (c.dent >= 0) {
    const Dent &k = gDents.d[c.dent];
    for (int n = 0; n < LN; n++) {
      vec3 e = c.d[n] - k.d[n];
      move = std::max(move, dot(e, e));
    }
  } else
    for (vec3 &d : c.d) move = std::max(move, dot(d, d) * .5f);
  if (move > .004f * .004f || (!c.soft && move > 1e-8f)) {
    c.dent = gDents.put(c.d);
    c.dentAt = gDents.puts;
    for (int w = 0; w < 4; w++) {
      float cam;
      wheelBend(c.kind, w, c.d, c.toe[w], cam);
    }
  }
}

// ---- noises, wreckage and broken parts ---------------------------------------
static void noiseAt(int sfx, vec3 p, float vol, float pitch = 1) { snd.at(sfx, p, std::min(vol, 1.2f), pitch); }

// Where a part of a car is, body frame: middle and half size. Used when it comes off.
static void partBox(int kind, int part, vec3 &c, vec3 &h) {
  // Use measured hinges, panes and metal extents on the short noses and split cabs.
  if(packCar(kind) && len(carArt.size[kind][part])>0){
    c=carArt.mid[kind][part]; h=carArt.size[kind][part]; return;
  }
  const VehSpec &s = VEH[kind];
  vec3 b = s.half;
  float lo = s.cy - b.y;
  const Hull &hl = gHull[kind];
  auto top = [&](float x) {
    float u = clampf((x / b.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f);
    int i = (int)u;
    return lo + 2 * b.y * lerpM(hl.top[i], hl.top[i + 1], u - i);
  };
  // The Finch has a cab-over window behind the seats, an open bed
  // and a low drop tail. Center glass shards and detachable parts on
  // these surfaces, above the real deck height at the nose and stern.
  if(kind==VK_KEI){
    switch(part){
      case VP_GLASS_F:c={1.565f,1.435f,0};h={.159f,.327f,.599f};return;
      case VP_GLASS_R:c={.366f,1.468f,0};h={.034f,.350f,.607f};return;
      case VP_GLASS_L:
      case VP_GLASS_RT:c={.963f,1.374f,part==VP_GLASS_RT?.716f:-.716f};h={.430f,.275f,.044f};return;
      case VP_TRUNK:c={-1.795f,.795f,0};h={.044f,.143f,.737f};return;
      case VP_LAMP_L:
      case VP_LAMP_R:c={1.788f,.749f,part==VP_LAMP_R?.535f:-.535f};h={.058f,.088f,.211f};return;
    }
  }
  switch (part) {
    case VP_BUMP_F:
      c = {b.x - .08f, lo + .30f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_BUMP_R:
      c = {-b.x + .08f, lo + .32f, 0};
      h = {.10f, .13f, b.z * .97f};
      break;
    case VP_HOOD:
      c = {b.x * .70f, top(b.x * .7f), 0};
      h = {b.x * .24f, .035f, b.z * .84f};
      break;
    case VP_TRUNK:
      c = {-b.x * .82f, top(-b.x * .82f), 0};
      h = {b.x * .15f, .035f, b.z * .82f};
      break;
    case VP_DOOR_FL:
    case VP_DOOR_FR:
    case VP_DOOR_RL:
    case VP_DOOR_RR: {
      bool r = part == VP_DOOR_FR || part == VP_DOOR_RR, back = part >= VP_DOOR_RL;
      c = {s.door.x + (back ? -1.05f : .12f), lerpM(lo, top(s.door.x), .55f), r ? b.z - .03f : -b.z + .03f};
      h = {.52f, b.y * .82f, .05f};
      break;
    }
    case VP_WHEEL_FL:
    case VP_WHEEL_FR:
    case VP_WHEEL_RL:
    case VP_WHEEL_RR:
      c = wheelHub(kind, part - VP_WHEEL_FL, SUSP_REST, nullptr);
      h = {axleOf(kind, part >= VP_WHEEL_RL).R, axleOf(kind, part >= VP_WHEEL_RL).R, axleOf(kind, part >= VP_WHEEL_RL).W * .5f};
      break;
    case VP_LAMP_L:
    case VP_LAMP_R:
      c = {b.x - .05f, lerpM(lo, top(b.x), .72f), part == VP_LAMP_R ? b.z * .74f : -b.z * .74f};
      h = {.06f, .08f, .16f};
      break;
    case VP_GLASS_F:
      c = {s.seat.x + .75f, top(0) - .28f, 0};
      h = {.25f, .22f, b.z * .7f};
      break;
    case VP_GLASS_R:
      c = {s.seat.x - 1.6f, top(0) - .28f, 0};
      h = {.25f, .2f, b.z * .7f};
      break;
    default:
      c = {s.seat.x - .2f, top(0) - .25f, part == VP_GLASS_RT ? b.z * .86f : -b.z * .86f};
      h = {.8f, .2f, .04f};
      break;
  }
}
static bool hasPart(int kind, int part) {
  if(packCar(kind))return len(carArt.size[kind][part])>0;
  if (kind == VK_KEI && (part == VP_HOOD || part == VP_DOOR_RL || part == VP_DOOR_RR)) return false;
  if (part == VP_DOOR_RL || part == VP_DOOR_RR)
    return !honda(kind) && kind != VK_COMPACT && kind != VK_SPORT && kind != VK_MUSCLE && kind != VK_BUS && kind != VK_TRUCK && kind != VK_VAN;
  if (kind == VK_BUS) return part != VP_HOOD && part != VP_TRUNK && part != VP_DOOR_FL && part != VP_DOOR_FR;
  if (part == VP_TRUNK || part == VP_HOOD) return kind != VK_TRUCK && !(kind == VK_VAN && part == VP_TRUNK);
  return true;
}

static void tearOff(Vehicle &c, int part, vec3 kick);
