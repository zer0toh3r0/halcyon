// ---- loose things in the street ----------------------------------------------
// Whatever comes off a car or a house, or is knocked down, is a rigid body in a space of its own: it bounces, rolls, piles up, lies in the way and is shoved about
// by cars, blasts and water. The city around each piece is copied into that space cell by cell; cars and people are moved through it by the game. Nothing here is
// simulated while nothing is loose, and a Snap holds every placing, so a replay shows exactly what happened.
static phys::Space street;
static const GpuMesh *rubble(int kind);  // what Havoc draws a piece of a wall with
enum StreetUser { SU_NONE, SU_GROUND, SU_CAR, SU_BIT, SU_SLAB, SU_HERO, SU_LIMB };

// The part of the World that something loose is close to.
struct Bed {
  static const int WIDE = 4;  // cells along the side of a flat piece of land
  struct Copy {
    uint32_t body[4] = {};
    int n = 0, uses = 0;
    Solid like;
  };
  struct Cell {
    int at = -1, land = -1;
    float want = 0, seen = 0;
    std::vector<int> sol;
    std::vector<uint32_t> hill;
  };
  struct Land {
    uint32_t body = 0;
    int uses = 0;
  };
  std::vector<Cell> cell;
  std::vector<int> spare, slot;
  std::unordered_map<int, Copy> copy;
  std::unordered_map<int, Land> land;
  struct Gap {
    vec3 lo, hi;
  };
  std::vector<Gap> gaps;  // where something that may have held up a settled piece has just gone
  float now = 0;
  size_t turn = 0;
  void gap(const Solid &s) {
    vec2 e{fabsf(s.cs) * s.hx + fabsf(s.sn) * s.hz, fabsf(s.sn) * s.hx + fabsf(s.cs) * s.hz};
    for (int i = 0; i < s.np && s.t == SOL_POLY; i++) e = {std::max(e.x, fabsf(s.pt[i].x)), std::max(e.y, fabsf(s.pt[i].y))};
    if (s.y0 < 1e5f) gaps.push_back({{s.cx - e.x, s.y0, s.cz - e.y}, {s.cx + e.x, std::max(s.ya, s.yb), s.cz + e.y}});
  }
  static phys::Spec ground(int sol, int surf) {
    phys::Spec s;
    s.user = SU_GROUND;
    s.sub = sol;
    s.friction = surf == SF_METAL ? .45f : surf == SF_GRASS || surf == SF_DIRT ? .9f : .7f;
    s.bounce = .15f;
    return s;
  }
  static bool same(const Solid &a, const Solid &b) {
    return a.t == b.t && a.cx == b.cx && a.cz == b.cz && a.hx == b.hx && a.hz == b.hz && a.cs == b.cs && a.y0 == b.y0 && a.ya == b.ya && a.yb == b.yb && a.np == b.np;
  }
  static void lift(Copy &k) {
    for (int i = 0; i < k.n; i++) street.remove(k.body[i]);
    k.n = 0;
  }
  static void lay(Copy &k, int id) {
    const Solid &s = k.like = W.sol[id];
    if (s.y0 > 1e5f || std::max(s.ya, s.yb) < s.y0 || W.cone(s)) return;
    const phys::Spec sp = ground(id, s.surf);
    const quat q = qaxis({0, 1, 0}, -atan2f(s.sn, s.cs));
    const float top = std::max(s.ya, s.yb), low = std::max(std::min(s.y0, top - .04f), top - 200);
    const vec3 c{s.cx, (low + top) * .5f, s.cz};
    const float h = (top - low) * .5f;
    vec3 pt[16];
    if (s.t == SOL_BOX)
      k.body[k.n++] = street.box({std::max(s.hx, .03f), h, std::max(s.hz, .03f)}, c, q, sp);
    else if (s.t == SOL_CYL)
      k.body[k.n++] = street.cylinder(std::max(s.hx, .03f), h, c, quat(), sp);
    else if (s.t == SOL_POLY) {
      if (s.np < 3) return;
      for (int i = 0; i < s.np; i++) pt[2 * i] = {s.pt[i].x, -h, s.pt[i].y}, pt[2 * i + 1] = {s.pt[i].x, h, s.pt[i].y};
      k.body[k.n++] = street.hull(pt, 2 * s.np, c, quat(), sp);
    } else {
      const int parts = s.t == SOL_WEDGE ? 1 : 4;
      for (int p = 0; p < parts; p++) {
        const float u0 = lerpM(-s.hx, s.hx, p / (float)parts), u1 = lerpM(-s.hx, s.hx, (p + 1.f) / parts), um = (u0 + u1) * .5f;
        const float y0 = s.top(u0) - c.y, y1 = s.top(u1) - c.y, b = std::min(low - c.y, std::min(y0, y1) - .1f);
        for (int i = 0; i < 2; i++) {
          const float z = i ? s.hz : -s.hz;
          pt[4 * i] = {u0 - um, b, z}, pt[4 * i + 1] = {u1 - um, b, z}, pt[4 * i + 2] = {u0 - um, y0, z}, pt[4 * i + 3] = {u1 - um, y1, z};
        }
        k.body[k.n++] = street.hull(pt, 8, c + qrot(q, {um, 0, 0}), q, sp);
      }
    }
  }
  void drop(int id) {
    auto k = copy.find(id);
    if (k == copy.end() || --k->second.uses > 0) return;
    if (k->second.n) gap(k->second.like);
    lift(k->second);
    copy.erase(k);
  }
  void fresh(Cell &c) {  // the World may have changed since: tiles come and go, walls are opened, things are knocked down
    c.seen = now;
    const std::vector<int> &in = W.cell[c.at];
    for (size_t i = 0; i < c.sol.size(); i++)
      if (std::find(in.begin(), in.end(), c.sol[i]) == in.end()) {
        drop(c.sol[i]);
        c.sol[i--] = c.sol.back();
        c.sol.pop_back();
      }
    for (int id : in) {
      const bool had = std::find(c.sol.begin(), c.sol.end(), id) != c.sol.end();
      Copy &k = copy[id];
      if (!had) c.sol.push_back(id), k.uses++;
      if (k.uses == 1 && !had)
        lay(k, id);
      else if (!same(k.like, W.sol[id]))
        gap(k.like), lift(k), lay(k, id);
    }
  }
  void make(int at) {
    int n;
    if (spare.empty())
      n = (int)cell.size(), cell.emplace_back();
    else
      n = spare.back(), spare.pop_back();
    Cell &c = cell[n];
    c.at = at;
    slot[at] = n + 1;
    const int i = at % World::GX, j = at / World::GX, a = i / WIDE, b = j / WIDE;
    const float S = World::GC, x0 = -2060 + a * WIDE * S, z0 = -1480 + b * WIDE * S;
    bool even = true;
    for (int k = 0; k < 25 && even; k++) even = terrainFlat(x0 + k % 5 * S, z0 + k / 5 * S) && terrainY(x0 + k % 5 * S, z0 + k / 5 * S) == terrainY(x0, z0);
    c.land = even ? b * World::GX + a : -1;
    if (even) {
      Land &l = land[c.land];
      if (!l.uses++) l.body = street.box({WIDE * S * .5f, 1, WIDE * S * .5f}, {x0 + WIDE * S * .5f, terrainY(x0, z0) - 1, z0 + WIDE * S * .5f}, quat(), ground(-1, SF_ASPHALT));
    } else
      for (int k = 0; k < 16; k++) {
        const float x = -2060 + (i + (k % 4 + .5f) * .25f) * S, z = -1480 + (j + (k / 4 + .5f) * .25f) * S;
        const vec3 n_ = terrainN(x, z), f = norm(cross(n_, vec3{0, 0, 1}));
        const float g = 1 / std::max(.3f, n_.y);
        c.hill.push_back(street.box({S * .125f * g + .02f, .5f, S * .125f * g + .02f}, vec3{x, terrainY(x, z), z} - n_ * .5f, qbasis(f, n_), ground(-1, SF_GRASS)));
      }
    fresh(c);
  }
  void shut(int n) {
    Cell &c = cell[n];
    for (int id : c.sol) drop(id);
    for (uint32_t b : c.hill) street.remove(b);
    if (c.land >= 0)
      if (Land &l = land[c.land]; !--l.uses) street.remove(l.body), land.erase(c.land);
    c.sol.clear();
    c.hill.clear();
    slot[c.at] = 0;
    c.at = -1;
    spare.push_back(n);
  }
  bool used = false;
  void want(vec3 lo, vec3 hi) {
    used = true;
    if (slot.empty()) slot.assign((size_t)World::GX * World::GZ, 0);
    for (int b = World::cz(lo.z), b1 = World::cz(hi.z); b <= b1; b++)
      for (int a = World::cx(lo.x), a1 = World::cx(hi.x); a <= a1; a++) {
        const int at = b * World::GX + a;
        if (!slot[at]) make(at);
        Cell &c = cell[slot[at] - 1];
        c.want = now;
        if (now - c.seen > .15f) fresh(c);
      }
  }
  void gone(int sol0, int n) {  // these have just left the World: nothing that takes their place may start inside them
    for (int i = sol0; i < sol0 + n; i++)
      if (auto k = copy.find(i); k != copy.end()) gap(k->second.like), lift(k->second), lay(k->second, i);
  }
  void tidy() {  // cells nobody has asked for lately are given back, a few a tick
    for (int k = 0; k < 12 && !cell.empty(); k++) {
      const size_t n = turn++ % cell.size();
      if (cell[n].at >= 0 && now - cell[n].want > 1.2f) shut((int)n);
    }
  }
  void clear() {
    for (size_t i = 0; i < cell.size(); i++)
      if (cell[i].at >= 0) shut((int)i);
    gaps.clear();
    used = false;
  }
};
static Bed bed;

// Limp bodies made of eleven pieces with real joints. A Ragdoll asks for one when it starts and reads its joints back from it; what it says about lying still and
// getting up stays the same. Those that are not asked for any more are given back by themselves, and when all are in use the particles take over. The film command
// `dolls 0` shows everybody as particles.
static bool gDolls = true;
struct Dolls {
  enum { PELVIS, CHEST, SKULL, UPL, LOL, UPR, LOR, THL, SHINL, THR, SHINR, PARTS };
  static const int N = 20;
  struct Doll {
    bool on = false, wet = false, still = false;
    uint32_t id[PARTS] = {}, gen = 0;
    vec3 at[J_N], c, v;
    float seen = 0, slam = 0, t = 0;
  };
  Doll d[N];
  uint32_t gens = 0;
  int live = 0;
  float mix = 1;
  static int part(int j) {
    static const int8_t P[J_N] = {PELVIS, CHEST, CHEST, SKULL, SKULL, CHEST, UPL, LOL, CHEST, UPR, LOR, PELVIS, THL, SHINL, PELVIS, THR, SHINR, SHINL, SHINR, SHINL, SHINR, LOL, LOR};
    return P[j];
  }
  static float weight(int i) {
    static const float KG[PARTS] = {13, 25, 5, 2.2f, 1.7f, 2.2f, 1.7f, 8.5f, 4.5f, 8.5f, 4.5f};
    return KG[i];
  }
  static quat along(vec3 a, vec3 b, vec3 f) {  // y from a to b, x as near to f as can be
    const vec3 u = norm(b - a);
    vec3 x = projPlane(f, u);
    if (len(x) < .05f) x = projPlane(vec3{u.y, u.z, u.x}, u);
    return qbasis(norm(x), u);
  }
  void drop(Doll &k) {
    for (uint32_t &i : k.id)
      if (i) street.remove(i), i = 0;
    k.on = false;
  }
  int make(const vec3 *p, vec3 v, vec3 spin, float now) {
    int n = -1;
    for (int i = 0; i < N && n < 0; i++)
      if (!d[i].on) n = i;
    if (n < 0) return -1;
    Doll &k = d[n];
    k = Doll();
    k.on = true;
    k.gen = ++gens;
    k.seen = now;
    const vec3 up = p[J_NECK] - p[J_PELVIS], side = norm(p[J_HIPR] - p[J_HIPL] + vec3{1e-5f, 0, 0}), f = norm(cross(up, side)), fc = norm(cross(up, p[J_SHR] - p[J_SHL]));
    phys::Spec s;
    s.layer = phys::LIMB;
    s.user = SU_LIMB;
    s.sub = n;
    s.friction = .75f;
    s.bounce = .04f;
    s.spinDrag = .25f;
    s.gravity = 11.2f / 9.81f;
    s.bullet = len(v) > 12;
    auto spec = [&](int i, vec3 c) {
      s.mass = weight(i);
      s.v = v + cross(spin, c - p[J_PELVIS]);
      return s;
    };
    auto rod = [&](int i, vec3 a, vec3 b, float r, vec3 f_) {
      const float L = std::max(.05f, len(b - a));
      k.id[i] = street.capsule(r, std::max(.01f, L * .5f - r * .45f), (a + b) * .5f, along(a, b, f_), spec(i, (a + b) * .5f));
    };
    rod(PELVIS, p[J_HIPL], p[J_HIPR], .105f, f);
    {
      const float L = len(up);
      const vec3 c = p[J_PELVIS] + up * .62f;
      k.id[CHEST] = street.box({.095f, L * .33f, .15f}, c, along(p[J_PELVIS], p[J_NECK], fc), spec(CHEST, c));
    }
    k.id[SKULL] = street.capsule(.09f, .035f, p[J_HEAD], along(p[J_NECK], p[J_HEAD] + vec3{0, .001f, 0}, fc), spec(SKULL, p[J_HEAD]));
    rod(UPL, p[J_SHL], p[J_ELL], .048f, fc), rod(UPR, p[J_SHR], p[J_ELR], .048f, fc);
    rod(LOL, p[J_ELL], p[J_HAL], .040f, fc), rod(LOR, p[J_ELR], p[J_HAR], .040f, fc);
    rod(THL, p[J_HIPL], p[J_KNL], .070f, f), rod(THR, p[J_HIPR], p[J_KNR], .070f, f);
    rod(SHINL, p[J_KNL], p[J_ANL], .055f, f), rod(SHINR, p[J_KNR], p[J_ANR], .055f, f);
    for (uint32_t i : k.id)
      if (!i) {
        drop(k);
        return -1;
      }
    street.limb(k.id[PELVIS], k.id[CHEST], lerpM(p[J_PELVIS], p[J_CHEST], .45f), norm(up), .6f, .45f, 2.5f);
    street.limb(k.id[CHEST], k.id[SKULL], p[J_NECK], norm(p[J_HEAD] - p[J_NECK]), .65f, .8f, 2);
    street.limb(k.id[CHEST], k.id[UPL], p[J_SHL], norm(p[J_ELL] - p[J_SHL]), 1.5f, .9f, 1.6f);
    street.limb(k.id[CHEST], k.id[UPR], p[J_SHR], norm(p[J_ELR] - p[J_SHR]), 1.5f, .9f, 1.6f);
    street.limb(k.id[PELVIS], k.id[THL], p[J_HIPL], norm(p[J_KNL] - p[J_HIPL]), 1.25f, .5f, 1);
    street.limb(k.id[PELVIS], k.id[THR], p[J_HIPR], norm(p[J_KNR] - p[J_HIPR]), 1.25f, .5f, 1);
    // a knee folds back, an elbow forward; bent as they are now, so far they may straighten
    auto bend = [&](int a, int b, vec3 A, vec3 B, vec3 C, vec3 axis, float most, float stiff) {
      const vec3 u = norm(B - A), w = norm(C - B), x = norm(projPlane(axis, u) + vec3{1e-5f, 0, 0});
      const float now_ = atan2f(dot(cross(u, w), x), dot(u, w));
      street.hinge(k.id[a], k.id[b], B, x, std::min(0.f, .04f - now_), std::max(0.f, most - now_), stiff);
    };
    const vec3 left = -norm(cross(f, up)), rc = norm(cross(fc, up));
    bend(THL, SHINL, p[J_HIPL], p[J_KNL], p[J_ANL], left, 2.3f, .8f);
    bend(THR, SHINR, p[J_HIPR], p[J_KNR], p[J_ANR], left, 2.3f, .8f);
    bend(UPL, LOL, p[J_SHL], p[J_ELL], p[J_HAL], rc, 2.5f, 1.2f);
    bend(UPR, LOR, p[J_SHR], p[J_ELR], p[J_HAR], rc, 2.5f, 1.2f);
    for (int j = 0; j < J_N; j++) {
      const phys::Body g = street.get(k.id[part(j)]);
      k.at[j] = qrot(qconj(g.q), p[j] - g.p);
    }
    k.c = p[J_PELVIS];
    k.v = v;
    live++;
    return n;
  }
  void tick(float now) {  // after a step of the space
    live = 0;
    for (Doll &k : d) {
      if (!k.on) continue;
      const phys::Body g = street.get(k.id[PELVIS]);
      if (now - k.seen > .1f || !g.on) {
        drop(k);
        continue;
      }
      live++;
      k.c = g.p;
      k.v = g.v;
      k.still = !g.awake;
      k.t += 1 / 60.f;
      if (k.t > .35f && k.t < 2.6f && len(k.v) < 4.5f && !k.still) {  // he stretches out as he comes down, or he would end up kneeling
        const phys::Body h = street.get(k.id[CHEST]), l = street.get(k.id[SHINL]), r = street.get(k.id[SHINR]);
        const vec3 d = flat(h.p - (l.p + r.p) * .5f), way = len(d) > .05f ? norm(d) : norm(flat(qrot(h.q, {1, 0, 0})) + vec3{1e-4f, 0, 0});
        const float f = 150 * smooth(1.05f, .55f, len(d)) * (1 / 60.f);
        street.push(k.id[CHEST], way * f, h.p);
        street.push(k.id[SHINL], way * (-.5f * f), l.p);
        street.push(k.id[SHINR], way * (-.5f * f), r.p);
      }
      k.wet = g.p.y < waterY(g.p.x, g.p.z);
      if (k.wet)
        for (int i = 0; i < PARTS; i++) {
          const phys::Body b = street.get(k.id[i]);
          const float deep = sat((waterY(b.p.x, b.p.z) - b.p.y) * 3);
          street.speed(k.id[i], b.v * (1 - .09f * deep) + vec3{0, deep * .24f, 0}, b.w * .9f);
        }
    }
  }
};
static Dolls dolls;

// Boxes that stand in for the look of a thing. Its triangles are cut into layers, and layers alike are joined.
struct Lump {
  std::vector<phys::Space::Piece> part;  // round the middle
  vec3 mid, half;
  void make(const Mesh &m, bool tall) {
    static const int N = 10;
    vec3 lo{1e9f, 1e9f, 1e9f}, hi = lo * -1.f;
    auto grow = [](vec3 &a, vec3 &b, vec3 p) {
      a = {std::min(a.x, p.x), std::min(a.y, p.y), std::min(a.z, p.z)};
      b = {std::max(b.x, p.x), std::max(b.y, p.y), std::max(b.z, p.z)};
    };
    for (uint32_t i : m.i) grow(lo, hi, m.v[i].p);
    if (hi.x < lo.x) lo = {-.2f, 0, -.2f}, hi = {.2f, .4f, .2f};
    if (tall) lo.y = std::max(lo.y, .22f);  // stands clear of the road, or it could not swing about its foot
    mid = (lo + hi) * .5f;
    half = (hi - lo) * .5f;
    vec3 a[N], b[N];
    for (int k = 0; k < N; k++) a[k] = {1e9f, 1e9f, 1e9f}, b[k] = a[k] * -1.f;
    const float H = (hi.y - lo.y) / N;
    for (size_t t = 0; t + 2 < m.i.size(); t += 3)
      for (int e = 0; e < 3; e++) {
        const vec3 p = m.v[m.i[t + e]].p, q = m.v[m.i[t + (e + 1) % 3]].p;
        const float y0 = std::min(p.y, q.y), y1 = std::max(p.y, q.y);
        for (int k = std::max(0, (int)((y0 - lo.y) / H)); k < N && lo.y + k * H <= y1; k++) {
          const float s = lo.y + k * H, r = s + H, d = q.y - p.y;
          const float u = fabsf(d) < 1e-5f ? 0 : sat((clampf(s, y0, y1) - p.y) / d), v = fabsf(d) < 1e-5f ? 1 : sat((clampf(r, y0, y1) - p.y) / d);
          grow(a[k], b[k], lerpM(p, q, u));
          grow(a[k], b[k], lerpM(p, q, v));
        }
      }
    for (int k = 0; k < N; k++) {
      if (b[k].x < a[k].x) continue;
      vec3 l = a[k], h = b[k];
      int e = k;
      while (e + 1 < N && b[e + 1].x > a[e + 1].x) {
        const vec3 d0 = a[e + 1] - a[k], d1 = b[e + 1] - b[k];
        if (std::max({fabsf(d0.x), fabsf(d0.z), fabsf(d1.x), fabsf(d1.z)}) > .07f + .08f * std::max(half.x, half.z)) break;
        e++;
        grow(l, h, a[e]);
        grow(l, h, b[e]);
      }
      l.y = lo.y + k * H;
      h.y = lo.y + (e + 1) * H;
      k = e;
      phys::Space::Piece q;
      q.half = {std::max(.025f, (h.x - l.x) * .5f), std::max(.025f, (h.y - l.y) * .5f), std::max(.025f, (h.z - l.z) * .5f)};
      q.p = (l + h) * .5f - mid;
      part.push_back(q);
    }
  }
};
static Lump lumps[PR_COUNT];

// Loose pieces: torn-off car parts, knocked-down street furniture, masonry.
struct Debris {
  enum { BRICKS = 1000 };
  static_assert(100 + VK_N * VP_N <= BRICKS);  // mesh numbers from here on are Arms' kinds of rubble, DebS::dent then is their size in thousandths
  struct Bit {
    bool on = false, still = false;
    int mesh = -1, dent = -1, by = -1, lit = DR_NONE;  // by: who moved it last, lit: whose blast set it on fire
    long dentAt = 0;
    vec3 col, c, v, w, h, off;
    quat q, turn;  // turn: from the body's axes to the mesh's
    float m = 10, t = 0, rest = 0, life = 240, size = 1, loud = 0, fuse = -1, sink = 0;
    float calm = 0;
    vec3 calmP;                 // where it was when it began to be calm
    quat calmQ;
    int tries = 0;
    bool set = false;           // set: at rest for good, part of the ground until something comes near
    uint32_t id = 0, foot = 0;  // foot: the hinge a post still hangs on
    vec3 c1;                    // where it is at the end of the step, c and q being what is shown
    quat q1;
  };
  Bit b[DEB_N];
  Rng r{606};  // c: middle, h: half size, off: from the mesh's origin to its middle
  struct Cart {
    uint32_t id = 0, gen = 0;
    int kind = -1;
    float want = 0, thump = 0;
  };
  Cart cart[VEH_MAX];  // the cars that are near enough to touch something
  uint32_t body = 0;   // the player on foot
  struct Down {        // a slab of a falling house
    int fall = 0, k = 0;
    uint32_t id = 0;
    float free_ = 0, m = 0;
    vec3 at, h, calmP;
    quat q, calmQ;
    float calm = 0;
    bool loose = false, still = false, set = false;
    int hits = 0, tries = 0;
  };
  std::vector<Down> slab;
  struct Heavy {  // what nobody walks through
    vec3 c, h;
    quat q;
    float R;
    int by;
    bool still;
    bool holds(vec3 p, float r_) const {  // somebody of width r_ standing at p would be in it
      if (fabsf(p.x - c.x) > R + r_ || fabsf(p.z - c.z) > R + r_ || fabsf(p.y + .8f - c.y) > R + .7f) return false;
      for (float y : {.5f, 1.05f, 1.5f}) {
        const vec3 l = qrot(qconj(q), p + vec3{0, y, 0} - c), d = l - vec3{clampf(l.x, -h.x, h.x), clampf(l.y, -h.y, h.y), clampf(l.z, -h.z, h.z)};
        if (dot(d, d) < r_ * r_) return true;
      }
      return false;
    }
  };
  std::vector<Heavy> heavy;
  struct Low {  // what a wheel can climb
    vec3 c, h;
    quat q;
    float top, R;
  };
  std::vector<Low> low;
  // How far what lies at p lifts a wheel off the ground at height y. A soft hump, so that a car always gets over it.
  float hump(vec3 p, float y) const {
    float up = 0;
    for (const Low &o : low) {
      if (fabsf(p.x - o.c.x) > o.R || fabsf(p.z - o.c.z) > o.R || o.top < y + .03f || o.c.y > y + .5f) continue;
      const vec3 l = qrot(qconj(o.q), vec3{p.x, o.c.y, p.z} - o.c), d = l - vec3{clampf(l.x, -o.h.x, o.h.x), clampf(l.y, -o.h.y, o.h.y), clampf(l.z, -o.h.z, o.h.z)};
      up = std::max(up, std::min(.17f, o.top - y) * smooth(.30f, .04f, len(d)));
    }
    return up;
  }
  void thump(Vehicle &c, vec3 at, float up);
  void weigh();
  int close(vec3 p, float r_, const Heavy **out, int most) const {
    int n = 0;
    for (const Heavy &o : heavy)
      if (n < most && fabsf(o.c.x - p.x) < r_ + o.R && fabsf(o.c.z - p.z) < r_ + o.R && fabsf(o.c.y - p.y - .8f) < o.R + 1) out[n++] = &o;
    return n;
  }
  void crowd();
  void inspect();
  int look = 0;
  // A wall for whoever rolls into it: moves p out and says which way that was.
  bool wall(vec3 &p, float r_, float step, float h, vec3 &n) const {
    bool any = false;
    for (const Heavy &o : heavy) {
      if (fabsf(o.c.x - p.x) > r_ + o.R || fabsf(o.c.z - p.z) > r_ + o.R || o.c.y + o.R < p.y + step || o.c.y - o.R > p.y + h) continue;
      if (o.c.y + box(o.q, o.h).y < p.y + step + .04f) continue;  // flat: the wheels take it
      for (float y : {step + .05f, .6f, h * .8f}) {
        const vec3 l = qrot(qconj(o.q), p + vec3{0, y, 0} - o.c), k{clampf(l.x, -o.h.x, o.h.x), clampf(l.y, -o.h.y, o.h.y), clampf(l.z, -o.h.z, o.h.z)};
        const float e = len(l - k);
        if (e >= r_) continue;
        vec3 w = flat(e > 1e-3f ? qrot(o.q, (l - k) / e) : p - o.c);
        if (len(w) < .3f) w = flat(p - o.c);
        w = norm(w + vec3{1e-4f, 0, 0});
        p += w * (r_ - e);
        n = w;
        any = true;
        break;
      }
    }
    return any;
  }
  int seenFall = 0, full = 0, live = 0, awake = 0;
  bool odd = false;
  float ms = 0;

  // ---- in ----
  bool ready() {
    if (street.ready()) return true;
    street.open(4096, 1);
    for (int k = 0; k < PR_COUNT; k++) {
      Lump &l = lumps[k];
      l.make(W.proto[k].mesh, PROPS[k].h > 2.5f);
      if (k >= PR_TREE_A && k <= PR_TREE_C) {  // the trunk is hard, the crown gives
        const float h = l.half.y, R = std::min(l.half.x, l.half.z) * .55f;
        l.part.clear();
        phys::Space::Piece t;
        t.half = {.14f, h * .5f, .14f};
        t.p = {-l.mid.x, -h * .5f, -l.mid.z};
        l.part.push_back(t);
        t.half = {R, h * .42f, R};
        t.p.y = h * .45f;
        l.part.push_back(t);
      }
    }
    return true;
  }
  static vec3 box(quat q, vec3 h) {  // half the size of the upright box round a turned one
    const vec3 x = qrot(q, {h.x, 0, 0}), y = qrot(q, {0, h.y, 0}), z = qrot(q, {0, 0, h.z});
    return {fabsf(x.x) + fabsf(y.x) + fabsf(z.x), fabsf(x.y) + fabsf(y.y) + fabsf(z.y), fabsf(x.z) + fabsf(y.z) + fabsf(z.z)};
  }
  static vec3 extent(const Bit &o) { return box(qmul(o.q1, qconj(o.turn)), o.h); }
  // It no longer holds up what lies on it.
  static void leaves(vec3 c, vec3 e) { bed.gaps.push_back({{c.x - e.x, c.y, c.z - e.z}, c + e}); }
  // Whatever has settled on something that has gone moves again, and so does what lies on that in turn.
  bool undermine() {
    bool any = false;
    for (size_t n = 0; n < bed.gaps.size(); n++) {
      const Bed::Gap g = bed.gaps[n];
      auto on = [&](vec3 c, vec3 e) {
        e += vec3{.12f, .15f, .12f};
        return c.x + e.x > g.lo.x && c.x - e.x < g.hi.x && c.z + e.z > g.lo.z && c.z - e.z < g.hi.z && c.y + e.y > g.lo.y && c.y - e.y < g.hi.y;
      };
      for (Bit &o : b)
        if (o.on && o.id && o.still && on(o.c1, extent(o))) loosen(o), any = true;
      for (Down &o : slab)
        if (o.id && o.loose && o.still && on(o.at, box(o.q, o.h))) loosen(o), any = true;
    }
    bed.gaps.clear();
    return any;
  }
  void lose(Bit &o) {
    if (o.id && o.still) leaves(o.c1, extent(o));
    if (o.id) street.remove(o.id);
    o.id = o.foot = 0;
    o.on = false;
  }
  static float stale(const Bit &o) {  // how little it would be missed
    const vec3 d = o.c - hero.p;
    const float l = len(d);
    return o.t * (o.mesh >= BRICKS ? 3 : 1) + l * .5f + (o.mesh >= BRICKS ? 30 : 0) + (l > 60 ? 40 : 0) + (l > 6 && dot(flat(d), flat(hero.look)) < 0 ? 60 : 0) - (o.m > 30 ? 15 : 0);
  }
  int room(float worth) {  // a free place, or that of whatever is oldest and least in view
    int k = -1;
    float worst = -1;
    for (int i = 0; i < DEB_N; i++) {
      if (!b[i].on) return i;
      const float q = b[i].sink > 0 ? 1e6f - b[i].sink : stale(b[i]);
      if (q > worst) worst = q, k = i;
    }
    if (worst < worth) return -1;
    lose(b[k]);
    return k;
  }
  void retire(Bit &o) {  // sinks into the ground
    if (!o.id) return;
    if (o.still) leaves(o.c1, extent(o));
    street.remove(o.id);
    o.id = o.foot = 0;
    o.sink = 1.6f;
  }
  int put(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent, float size = 1) {
    ready();
    const int k = room(mesh >= BRICKS ? 12 : 0);
    if (k < 0) return -1;
    Bit n;
    n.on = true;
    n.mesh = mesh;
    n.dent = dent;
    n.dentAt = gDents.puts;
    n.col = col;
    n.h = h;
    n.size = size;
    n.m = m;
    if (mesh < PR_COUNT) off = lumps[mesh].mid, n.h = lumps[mesh].half;
    if (const int part = mesh >= 100 && mesh < BRICKS ? (mesh - 100) % VP_N : -1; part >= VP_WHEEL_FL && part <= VP_WHEEL_RR) n.turn = qaxis({1, 0, 0}, -PI / 2);
    n.off = off;
    n.c = n.c1 = origin + qrot(q, off);
    n.q = n.q1 = q;
    n.v = v;
    n.w = w;
    if (const float l = len(w); l > 24) n.w *= 24 / l;
    b[k] = n;
    solid(k, false);
    live++;
    return k;
  }
  static phys::Layer layer(const Bit &o) { return o.m >= 7 ? phys::PROP : phys::DEBRIS; }
  void solid(int k, bool set) {  // gives it a body. set: one that stands like the ground, until loosen()
    Bit &o = b[k];
    if (o.id) street.remove(o.id);
    const bool metal = o.mesh >= 100 && o.mesh < BRICKS;
    const vec3 h = o.h;
    phys::Spec s;
    s.layer = set ? phys::STATIC : layer(o);
    s.mass = o.m;
    s.user = SU_BIT;
    s.sub = k;
    s.v = o.v;
    s.w = o.w;
    s.friction = metal ? .45f : .65f;
    s.bounce = o.mesh == PR_CONE ? .4f : metal ? .3f : .16f;
    s.spinDrag = .35f;
    s.drag = .1f;
    s.gravity = CAR_G / 9.81f;
    s.bullet = std::min(h.x, std::min(h.y, h.z)) < .12f && len(o.v) > 6;
    if (o.mesh < PR_COUNT)
      o.id = street.boxes(lumps[o.mesh].part.data(), (int)lumps[o.mesh].part.size(), o.c1, o.q1, s);
    else if (o.turn.w < .9f) {  // a wheel rolls away
      s.friction = .9f;
      s.bounce = .45f;
      o.id = street.cylinder(std::max(h.x, .1f), std::max(h.z, .05f), o.c1, qmul(o.q1, qconj(o.turn)), s);
    } else
      o.id = street.box({std::max(h.x, .02f), std::max(h.y, .016f), std::max(h.z, .02f)}, o.c1, o.q1, s);
    o.set = set;
  }
  void loosen(Bit &o) {
    o.calm = 0;
    if (o.set)
      street.loosen(o.id, o.m, {0, 0, 0}, {0, 0, 0}, layer(o)), leaves(o.c1, extent(o));
    else if (o.still)
      street.wake(o.id);
    o.set = o.still = false;
  }
  void loosen(Down &o) {
    o.calm = 0;
    if (o.set)
      street.loosen(o.id, o.m, {0, 0, 0}, {0, 0, 0}), leaves(o.at, box(o.q, o.h));
    else if (o.still)
      street.wake(o.id);
    o.set = o.still = false;
  }
  void around(vec3 c, float R) {  // everything that has settled near c may move again
    for (Bit &o : b)
      if (o.on && o.id && o.still && fabsf(o.c.x - c.x) < R + o.h.x && fabsf(o.c.z - c.z) < R + o.h.z && fabsf(o.c.y - c.y) < R + 3) loosen(o);
    for (Down &o : slab)
      if (o.id && o.still && len(flat(o.at - c)) < R + 2) loosen(o);
  }
  void brush(const Vehicle &c, float ahead) {  // the same for what a car is about to touch. One that only drives past leaves a heap alone
    const vec3 h = c.s().half, u = c.dir({1, 0, 0}), s = c.dir({0, 0, 1}), mid = c.at({0, c.s().cy, 0});
    const float fx_ = h.x + .35f + ahead * fabsf(dot(norm(c.v), u)), fz = h.z + .35f + ahead * fabsf(dot(norm(c.v), s));
    auto near_ = [&](vec3 p, vec3 e) {
      const vec3 d = p - mid;
      return fabsf(dot(d, u)) < fx_ + fabsf(u.x) * e.x + fabsf(u.y) * e.y + fabsf(u.z) * e.z && fabsf(dot(d, s)) < fz + fabsf(s.x) * e.x + fabsf(s.y) * e.y + fabsf(s.z) * e.z &&
             fabsf(d.y) < h.y + e.y + .6f;
    };
    for (Bit &o : b)
      if (o.on && o.id && o.still && fabsf(o.c.x - c.p.x) < 9 + o.h.y && fabsf(o.c.z - c.p.z) < 9 + o.h.y && near_(o.c1, extent(o))) loosen(o);
    for (Down &o : slab)
      if (o.id && o.still && fabsf(o.at.x - c.p.x) < 11 && fabsf(o.at.z - c.p.z) < 11 && near_(o.at, box(o.q, o.h))) loosen(o);
  }
  void add(int mesh, vec3 origin, quat q, vec3 off, vec3 h, float m, vec3 v, vec3 w, vec3 col, int dent) { put(mesh, origin, q, off, h, m, v, w, col, dent); }
  // A piece of rubble. kind: Arms' LUMP, STONE, BRICK or PLANK.
  bool brick(int kind, vec3 p, vec3 v, float size, vec3 col, float life) {
    static const vec3 H[4] = {{.36f, .15f, .06f}, {.18f, .11f, .14f}, {.105f, .032f, .05f}, {.6f, .018f, .055f}};
    static const float KG[4] = {24, 20, 2.6f, 2.2f};
    const int k = put(BRICKS + kind, p, qaxis(r.dir(), r.r(0, TAU)), {0, 0, 0}, H[kind] * size, KG[kind] * size * size * size, v, r.dir() * r.r(3, 13), col, (int)(size * 1000), size);
    if (k >= 0) b[k].life = life;
    return k >= 0;
  }
  void prop(int id, vec3 v, vec3 hitAt) {  // a fixture leaves the ground at speed v, struck at hitAt
    ready();
    const Prop q = W.props[id];
    const PropDef &d = PROPS[q.kind];
    const Lump &l = lumps[q.kind];
    bed.gone(q.sol0, q.nsol);
    const quat face = qaxis({0, 1, 0}, -q.yaw);
    const vec3 c = q.p + qrot(face, l.mid), arm = hitAt - c;
    const vec3 ax = cross(arm, v), to = norm(flat(v) + vec3{1e-4f, 0, 0});
    const bool post = q.kind == PR_LAMP || q.kind == PR_SIGNAL || q.kind == PR_SIGNAL_B || q.kind == PR_SIGPOLE || q.kind == PR_SIGNPOST;
    if (post && len(v) < 17) {  // it breaks at the foot, hangs on by a strip of metal and comes down as slowly as it is long
      const float H = l.half.y * 2;
      const vec3 axis = norm(cross(vec3{0, 1, 0}, to)), w = axis * clampf(len(v) * 1.1f / H, .35f, 1.6f);
      const int k = put(q.kind, q.p, face, l.mid, l.half, d.mass, cross(w, c - q.p), w, {1, 1, 1}, -1);
      if (k < 0) return;
      b[k].foot = street.hinge(b[k].id, 0, q.p + vec3{0, .12f, 0}, axis, -PI, PI, 0, d.mass * 700);
      return;
    }
    const float k = d.h > 2.5f ? .55f : 1.f, hy = l.half.y;
    const int n = put(q.kind, q.p, face, l.mid, l.half, d.mass, v * k,
                      ax * (1.4f / (hy * hy + .15f)) * (d.h > 2.5f ? .5f : .3f) + r.dir() * (d.h > 2.5f ? .2f : 2.f), {1, 1, 1}, -1);
    if (n >= 0 && (q.kind == PR_HOTDOG || q.kind == PR_CART) && len(v) > 5) b[n].fuse = r.r(1.1f, 2.6f);  // the gas bottle under the grill
  }
  // Everything loose within reach is thrown. A light thing flies further.
  void blast(vec3 at, float reach, float power, int by) {
    if (!street.ready()) return;
    const float R = reach * 1.25f;
    auto shove = [&](uint32_t id, vec3 c, float m, float size) {
      const vec3 d = c - at;
      const float l = len(d);
      if (l > R) return false;
      const float dv = 21 * power * powf(1 - l / R, 1.3f) * std::min(1.f, powf(45 / std::max(8.f, m), .45f));
      street.wake(id);
      street.push(id, norm(d + vec3{0, .35f * l + .5f, 0}) * (dv * m), c + r.dir() * (.35f * size));
      return true;
    };
    around(at, reach * .9f);
    for (Bit &o : b)
      if (o.on && o.id && !o.set && shove(o.id, o.c, o.m, std::min(o.h.x, std::min(o.h.y, o.h.z)))) {
        o.still = false;
        o.by = by;
        if (o.foot) street.cut(o.foot), o.foot = 0;
        if ((o.mesh == PR_HOTDOG || o.mesh == PR_CART) && o.fuse == -1 && len(o.c - at) < reach * .7f) o.fuse = r.r(.4f, 1.3f), o.lit = by;
      }
    for (Dolls::Doll &k : dolls.d)
      if (k.on)
        for (int i = 0; i < Dolls::PARTS; i++) shove(k.id[i], street.get(k.id[i]).p, Dolls::weight(i), .1f);
    for (Down &o : slab)
      if (o.id && o.loose && !o.set && shove(o.id, street.get(o.id).p, o.m, 1)) o.still = false;
  }

  // ---- cars and the player ----
  static uint32_t shell(const Vehicle &c) {  // a few boxes as high as bonnet, cabin and boot
    const VehSpec &s = c.s();
    const Hull &h = gHull[c.kind];
    phys::Space::Piece p[LX];
    int n = 0;
    phys::Spec sp;
    sp.layer = phys::MOVER;
    sp.user = SU_CAR;
    sp.sub = c.id;
    sp.friction = .5f;
    sp.bounce = .15f;
    if (s.cls != VC_CAR) {
      p[n].half = {s.half.x * .9f, s.half.y * .8f, .16f};
      p[n++].p = {0, s.cy, 0};
      return street.boxes(p, n, c.p, c.q, sp);
    }
    const float base = s.cy - s.half.y, sx = 2 * s.half.x / (LX - 1);
    float high[LX - 1], belt = 1e9f;
    for (int i = 0; i + 1 < LX; i++) high[i] = base + s.half.y * (h.top[i] + h.top[i + 1]), belt = std::min(belt, high[i]);
    p[n].half = {s.half.x, (belt - h.low) * .5f, s.half.z};
    p[n++].p = {0, (belt + h.low) * .5f, 0};
    for (int i = 0; i + 1 < LX;) {
      int e = i;
      while (e + 2 < LX && fabsf(high[e + 1] - high[i]) < .09f) e++;
      if (high[i] > belt + .06f) {
        p[n].half = {(e + 1 - i) * sx * .5f, (high[i] - belt) * .5f, s.half.z * h.tuck};
        p[n++].p = {-s.half.x + (i + e + 1) * sx * .5f, (high[i] + belt) * .5f, 0};
      }
      i = e + 1;
    }
    return street.boxes(p, n, c.p, c.q, sp);
  }
  void traffic_(float dt) {
    for (Vehicle &c : cars.v) {
      Cart &k = cart[c.id];
      if (k.id && (!c.on || k.gen != c.gen || k.kind != c.kind || bed.now - k.want > .6f)) {
        if (!c.on || k.gen != c.gen) leaves(street.get(k.id).p, {3, 3, 3});  // whatever lay on its roof
        street.remove(k.id);
        k.id = 0;
      }
      if (!c.on || bed.now - k.want > .6f) continue;
      if (!k.id) k.id = shell(c), k.gen = c.gen, k.kind = c.kind;
      // where it will be when the step is over
      const float w = len(c.w);
      const quat q = w > 1e-4f ? qnorm(qmul(qaxis(c.w / w, w * dt), c.q)) : c.q;
      const vec3 G{0, c.s().cgY, 0};
      street.carry(k.id, c.p + qrot(c.q, G) + c.v * dt - qrot(q, G), q, dt);
    }
    const bool walks = (hero.mode == PM_FOOT || hero.mode == PM_BOARD) && !hero.dead;
    if (walks && !body) body = street.walker(hero.p, .3f, 1.7f, SU_HERO);
    if (!walks && body) street.remove(body), body = 0;
    if (body) street.place(body, hero.p + vec3{0, .02f, 0}), street.walk(body, hero.v, dt);
  }
  // Something of mass m has met a car at closing speed v: the car feels it.
  static void bear(Vehicle &c, vec3 at, vec3 n, float v, float m, int by) {
    const VehSpec &s = c.s();
    const float M = s.mass, u = m * M / (m + M), J = 1.1f * v * u;
    if (dot(n, c.at({0, s.cy, 0}) - at) < 0) n = -n;
    if (c.mode != VM_SIM) {
      if (J < M * .30f && v * m < 900) return;
      if (c.mode == VM_RAIL) c.lane = -1, c.in = VehCtl(), c.in.brk = 1;
      c.mode = VM_SIM;
    }
    c.idle = 0;
    Shell q;
    q.pose(c);
    q.push(at, n * J);
    if (m < 11 || v < 2.5f) return;
    float full = 0;
    const vec3 l = c.local(at), way = q.turnIn(n);
    if (s.cls == VC_CAR) dent(c, -1, l, way, clampf(v * std::min(1.f, m / 420) * .055f, .012f, .34f), full);
    c.damage(.5f * v * v * u / M / 420, by);
    if (s.cls == VC_CAR && l.y > s.cy && v * m > 260) {  // glass goes with the roof
      const int g = fabsf(l.z) > s.half.z * .7f ? (l.z > 0 ? VP_GLASS_RT : VP_GLASS_L) : l.x > s.seat.x ? VP_GLASS_F : VP_GLASS_R;
      tearOff(c, g, n * -1.5f);
    }
  }
  // A car that leans on something heavy has to push it: it loses speed to a piece that gives way, and stops at one that is wedged.
  void lean(float dt) {
    for (Vehicle &c : cars.v) {
      if (!c.on || c.mode != VM_SIM || !cart[c.id].id || c.s().cls != VC_CAR || dot(c.v, c.v) < .6f) continue;
      const vec3 h = c.s().half, mid = c.at({0, c.s().cy, 0});
      auto press = [&](vec3 p, quat q, vec3 e, vec3 v, float m) {
        if (fabsf(p.x - mid.x) > 7 || fabsf(p.z - mid.z) > 7) return;
        const vec3 l = qrot(qconj(c.q), p - mid), w = mid + c.dir({clampf(l.x, -h.x, h.x), clampf(l.y, -h.y, h.y), clampf(l.z, -h.z, h.z)}), k = qrot(qconj(q), w - p);
        if (len(k - vec3{clampf(k.x, -e.x, e.x), clampf(k.y, -e.y, e.y), clampf(k.z, -e.z, e.z)}) > .16f) return;
        const vec3 n = fabsf(l.x) / h.x > fabsf(l.z) / h.z ? c.fwd() * sgn(l.x) : c.right() * sgn(l.z);
        const float drive = dot(c.v, n), M = c.s().mass, rel = drive - dot(v, n);
        if (drive < .4f) return;
        c.v -= n * std::min(drive * .4f, std::max(0.f, rel) * m / (m + M) * .25f + 5 * std::min(m, 1500.f) / M * dt);
      };
      for (const Bit &o : b)
        if (o.on && o.id && o.m >= 60) press(o.c1, qmul(o.q1, qconj(o.turn)), o.h, o.v, o.m);
      for (const Down &o : slab)
        if (o.id && o.loose) press(o.at, o.q, o.h, o.still ? vec3{0, 0, 0} : street.get(o.id).v, o.m);
    }
  }
  // ---- falling houses ----
  void houses();
  World::Fall *fallOf(const Down &o) const;
  void slabs(float dt);
  void crack(Down &o, World::Fall &f, Slab &s, float v);
  float hitT[NPC_ALL] = {};
  float soot = 0, shake = 0, heroT = 0;  // shake: read and emptied by Havoc
  void people(float dt);  // whoever is hit by something that flies

  // ---- one tick ----
  // The space moves in steps of two ticks. On the first of them everything is shown half way.
  void step(float dt) {
    bed.now += dt;
    if (!street.ready()) ready();
    if (!wire.empty()) spit(dt);
    if (!live && !dolls.live && slab.empty() && !bed.used && (W.falls.empty() || W.falls.back().id)) return;
    houses();
    if (hero.mode == PM_FOOT && !hero.dead && !heavy.empty()) block(hero.p, .3f, .05f);
    odd = !odd;
    if (odd) weigh();
    if (!heavy.empty()) crowd();
    dolls.mix = odd ? .5f : 1;
    live = 0;
    bool any = false;
    if (full > DEB_N - 50 && odd) {  // some places are kept free, so that nothing has to vanish in plain view
      int k = -1;
      for (int i = 0; i < DEB_N; i++)
        if (b[i].on && b[i].id && b[i].t > 5 && (k < 0 || stale(b[i]) > stale(b[k]))) k = i;
      if (k >= 0) retire(b[k]);
    }
    full = 0;
    for (int i = 0; i < DEB_N; i++) {
      Bit &o = b[i];
      if (!o.on) continue;
      full += o.id != 0;
      live++;
      o.t += dt;
      o.rest = o.still || dot(o.v, o.v) < 1 ? o.rest + dt : 0;
      if (o.dent >= 0 && o.mesh < BRICKS && gDents.puts - o.dentAt > DentPool::N * 2 / 5) {
        const Dent k = gDents.d[o.dent];
        o.dent = gDents.put(k.d);
        o.dentAt = gDents.puts;
      }
      if (o.sink > 0) {
        o.c.y -= dt * .35f;
        if ((o.sink -= dt) <= 0) o.on = false;
        continue;
      }
      if (len(o.c - hero.p) > 190 || o.c.y < -60) {
        lose(o);
        continue;
      }
      if (o.t > o.life) {
        retire(o);
        continue;
      }
      if (o.fuse > 0) burn(o, dt);
      any |= !o.still;
    }
    for (Down &o : slab) any |= o.id && !o.still;
    for (const Dolls::Doll &k : dolls.d) any |= k.on && !k.still;
    if (!odd) {
      for (Bit &o : b)
        if (o.on && o.id && !o.still) o.c = o.c1, o.q = o.q1;
      return;
    }
    if (!live && slab.empty() && !dolls.live) {
      heavy.clear();
      low.clear();
      if (bed.used) bed.clear(), carts();
      return;
    }
    static int beat = 0;
    beat++;
    const auto t0 = std::chrono::steady_clock::now();
    const float h = 2 * dt;
    for (int i = 0; i < DEB_N; i++) {  // the ground under everything, and the cars around it
      const Bit &o = b[i];
      if (!o.on || !o.id || (o.still && (beat + i) % 24)) continue;
      const float R = std::max(o.h.x, std::max(o.h.y, o.h.z)) + .5f;
      const vec3 g{R, R, R}, a = o.still ? vec3{0, 0, 0} : o.v * .10f;
      bed.want(o.c - g + vec3{std::min(0.f, a.x), 0, std::min(0.f, a.z)}, o.c + g + vec3{std::max(0.f, a.x), 0, std::max(0.f, a.z)});
    }
    for (int i = 0; i < (int)slab.size(); i++)
      if (const Down &o = slab[i]; o.id && o.loose && (!o.still || (beat + i) % 24 == 0)) bed.want(o.at - vec3{3, 0, 3}, o.at + vec3{3, 0, 3});
    for (const Dolls::Doll &k : dolls.d)
      if (k.on) {
        const vec3 g{1.6f, 0, 1.6f}, a = flat(k.v) * .10f;
        bed.want(k.c - g + vec3{std::min(0.f, a.x), 0, std::min(0.f, a.z)}, k.c + g + vec3{std::max(0.f, a.x), 0, std::max(0.f, a.z)});
      }
    near_(beat);
    inspect();
    any |= undermine();
    tBed = std::max(tBed, std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count());
    if (any || moving) {
      traffic_(h);
      water(h);
      street.step(h);
      read(h);
      dolls.tick(bed.now);
      slabs(h);
      lean(h);
      knocks();
      people(h);
    }
    bed.tidy();
    const float took = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    ms += (took - ms) * .05f;
    if (took > worst) worst = took;
  }
  float worst = 0, tBed = 0;  // milliseconds: the slowest step, and what of it went into copying the city
  bool moving = false;  // a car or the player is close to something that lies about
  void carts() {
    for (Cart &k : cart)
      if (k.id) street.remove(k.id), k.id = 0;
    if (body) street.remove(body), body = 0;
  }
  void near_(int beat) {
    if (beat % 3 == 0 || !moving) {
      moving = false;
      for (Vehicle &c : cars.v) {
        if (!c.on) continue;
        const float R = c.s().half.x + 1.5f + len(c.v) * .12f, go = len(c.v);
        bool in = false;
        for (const Bit &o : b)
          if (o.on && o.id && fabsf(o.c.x - c.p.x) < R + o.h.x + o.h.y && fabsf(o.c.z - c.p.z) < R + o.h.z + o.h.y && fabsf(o.c.y - c.p.y) < 14) {
            in = true;
            if (go > .1f) moving = true;
            if (moving) break;
          }
        if (!in)
          for (const Down &o : slab)
            if (o.id && len(flat(o.at - c.p)) < R + 5) {
              in = true;
              if (go > .1f) moving = true;
              break;
            }
        if (!in)
          for (const Dolls::Doll &k : dolls.d)
            if (k.on && len(flat(k.c - c.p)) < R + 2 && fabsf(k.c.y - c.p.y) < 6) {
              in = true;
              if (go > .1f) moving = true;
              break;
            }
        if (in) {
          cart[c.id].want = bed.now;
          if (go > .4f) brush(c, .35f + go * .10f);
        }
      }
      if ((hero.mode == PM_FOOT || hero.mode == PM_BOARD) && !hero.dead && len(hero.v) > .3f) {
        bool in = false;
        for (const Bit &o : b)
          if (o.on && o.id && len(o.c - hero.p) < 2 + len(hero.v) * .1f + std::max(o.h.x, o.h.y)) in = true;
        if (in) moving = true, around(hero.p + hero.v * .12f, .8f);
      }
    }
  }
  // Something that is just tipping over is slow as well, but it does not stay where it is.
  static bool stays(vec3 &p, quat &q, const phys::Body &g, float calm) {
    if (calm > 0 && (len(g.p - p) > .04f || fabsf(g.q.x * q.x + g.q.y * q.y + g.q.z * q.z + g.q.w * q.w) < .9990f)) return false;
    if (calm <= 0) p = g.p, q = g.q;
    return true;
  }
  void read(float) {
    awake = 0;
    for (Bit &o : b) {
      if (!o.on || !o.id) continue;
      const phys::Body g = street.get(o.id);
      if (!g.on || !(fabsf(g.p.x) + fabsf(g.p.y) + fabsf(g.p.z) < 2e4f)) {
        lose(o);
        continue;
      }
      const bool was = o.still;
      o.still = !g.awake;
      if (o.still && was) continue;
      awake++;
      // a heap never quite comes to rest by itself: what has hardly moved for a while becomes part of the ground
      o.calm = dot(g.v, g.v) < .10f && dot(g.w, g.w) < .5f && o.t > 1 && !o.foot && stays(o.calmP, o.calmQ, g, o.calm) ? o.calm + 1 / 60.f : 0;
      if (o.calm > .6f) {
        o.c = o.c1 = g.p;
        o.q = o.q1 = qmul(g.q, o.turn);
        o.v = o.w = {0, 0, 0};
        solid((int)(&o - b), true);
        o.still = true;
        continue;
      }
      const phys::Body m = street.get(o.id, .5f);
      o.c = m.p;
      o.q = qmul(m.q, o.turn);
      o.c1 = g.p;
      o.q1 = qmul(g.q, o.turn);
      if (o.still) o.c = o.c1, o.q = o.q1;
      o.v = g.v;
      o.w = g.w;
      o.loud = std::max(0.f, o.loud - 1 / 60.f);
      if (o.foot && (o.t > 7 || qrot(g.q, {0, 1, 0}).y < .12f || !street.joined(o.foot))) street.cut(o.foot), o.foot = 0;
      const float wy = waterY(o.c.x, o.c.z);
      if (o.c.y < wy) street.speed(o.id, o.v * .93f, o.w * .93f);
      if (o.mesh >= 100 && o.mesh < BRICKS && fabsf(o.v.y) < .8f && r.chance(.07f) && len(flat(o.v)) > 5 && len(o.c - hero.p) < 70)
        fx.sparks(o.c - vec3{0, std::min(o.h.y, o.h.z) * .8f, 0}, o.v, 2);
    }
  }
  void knocks() {
    int noise = 0;
    for (const phys::Knock &k : street.knocks()) {
      for (int side = 0; side < 2; side++) {
        const int ua = side ? k.userB : k.userA, sa = side ? k.subB : k.subA, ub = side ? k.userA : k.userB, sb = side ? k.subA : k.subB;
        if (ua == SU_BIT && sa >= 0 && sa < DEB_N && b[sa].on) {
          Bit &o = b[sa];
          if (ub == SU_CAR && cars.v[sb].on) {
            o.by = cars.v[sb].driver;
            if (o.t > .3f && o.m > 6 && k.speed > .5f) bear(cars.v[sb], k.p, k.n, k.speed, o.m, o.by);
          }
          if (o.m > 5 && k.speed > 2 && o.loud <= 0 && noise < 5 && len(o.c - hero.p) < 90) {
            o.loud = .14f;
            noise++;
            const bool metal = (o.mesh >= 100 && o.mesh < BRICKS) || (o.mesh < 100 && !(o.mesh >= PR_TREE_A && o.mesh <= PR_TREE_C) && o.mesh != PR_GARBAGE);
            noiseAt(metal ? o.m > 60 && k.speed > 4 ? SX_CRASH : SX_CLANK : SX_THUD, k.p, sat(k.speed / 14) * (o.m > 60 ? .75f : .5f), clampf(1.25f - o.m * .0025f, .7f, 1.25f) * r.r(.94f, 1.06f));
            if (metal && k.speed > 4) fx.sparks(k.p, o.v * .6f, 3 + (int)k.speed / 3);
          }
          if (o.mesh >= BRICKS && k.speed > 5 && noise < 6 && r.chance(.3f)) fx.dust(k.p, {0, .5f, 0}, .12f * o.size);
          if ((o.mesh == PR_HOTDOG || o.mesh == PR_CART) && o.fuse == -1 && k.speed > 7) o.fuse = r.r(.8f, 2.2f);
        }
        if (ua == SU_LIMB) dolls.d[sa].slam = std::max(dolls.d[sa].slam, k.speed);
        if (ua == SU_SLAB) slabHit(sa, ub, sb, k);
      }
    }
  }
  void slabHit(int i, int other, int sub, const phys::Knock &k);
  // Live cables in a broken foot spit for a few seconds.
  struct Wire {
    vec3 p;
    float t;
  };
  std::vector<Wire> wire;
  void shorted(vec3 p) {
    wire.push_back({p + vec3{0, .25f, 0}, 0});
    if (wire.size() > 8) wire.erase(wire.begin());
  }
  void spit(float dt) {
    for (size_t i = 0; i < wire.size(); i++) {
      Wire &q = wire[i];
      q.t += dt;
      if (q.t > 6) {
        wire.erase(wire.begin() + (long)i--);
        continue;
      }
      if (!r.chance(dt * 9 * smooth(6, 1, q.t)) || len(q.p - hero.p) > 90) continue;
      fx.sparks(q.p, {r.r(-2, 2), r.r(2, 6), r.r(-2, 2)}, 7);
      fx.flash(q.p, {0, 1, 0});
      noiseAt(SX_CHIP, q.p, .5f, r.r(1.3f, 1.9f));
    }
  }
  void burn(Bit &o, float dt) {  // hissing gas, a flame, and then the bottle goes up
    if (r.chance(dt * 34)) fx.fire(o.c + r.dir() * .3f, vec3{r.r(-1, 1), r.r(1.5f, 4), r.r(-1, 1)}, r.r(.2f, .5f), r.r(.25f, .5f));
    if (r.chance(dt * 9)) fx.sparks(o.c, {0, 3, 0}, 4);
    if ((o.fuse -= dt) > 0) return;
    o.fuse = -2;
    const vec3 at = o.c;
    const int by = o.lit;  // a crash that set it off is an accident, whoever drove
    for (int i = 0; i < 7; i++) brick(3, at + r.dir() * .4f, r.dir() * r.r(3, 9) + vec3{0, r.r(3, 9), 0}, r.r(.4f, .8f), vec3{.55f, .56f, .58f} * r.r(.4f, 1), 40);
    fx.explode(at, .8f);
    noiseAt(SX_BOOM, at, 1.1f, r.r(1.05f, 1.2f));
    gEvents.push(EV_EXPLODE, at, .8f, -1, by);
    cars.blast(at, 8.5f, .8f, by, -1);
  }
  // Whoever walks does not walk through what is too heavy to kick aside.
  void block(vec3 &p, float r_, float most) const {
    for (const Heavy &o : heavy) {
      if (fabsf(o.c.x - p.x) > r_ + o.R || fabsf(o.c.z - p.z) > r_ + o.R || fabsf(o.c.y - p.y - .8f) > o.R + 1) continue;
      for (float y : {.5f, 1.05f}) {
        const vec3 l = qrot(qconj(o.q), p + vec3{0, y, 0} - o.c), k{clampf(l.x, -o.h.x, o.h.x), clampf(l.y, -o.h.y, o.h.y), clampf(l.z, -o.h.z, o.h.z)}, d = l - k;
        float e = len(d);
        if (e >= r_) continue;
        vec3 n;
        if (e > 1e-3f)
          n = qrot(o.q, d / e);
        else  // inside: out through the nearest side
          n = norm(flat(p - o.c) + vec3{1e-3f, 0, 0}), e = 0;
        if (fabsf(n.y) > .85f) continue;
        p += norm(flat(n)) * std::min(most, (r_ - e) * .5f);
      }
    }
  }
  // The main under a broken hydrant lifts whatever gets into its way.
  void water(float dt) {
    for (const Fx::Spout &q : fx.spout) {
      const float t = gTime - q.t, k = smooth(45, 38, t);
      if (t < .2f || k <= 0 || len(q.p - hero.p) > 120) continue;
      if (awake || t < 1) around(q.p + vec3{0, .5f, 0}, .3f);
      for (Bit &o : b)
        if (o.on && o.id && !o.set && len(flat(o.c - q.p)) < .55f + std::min(o.h.x, o.h.z) && o.c.y > q.p.y - .3f && o.c.y < q.p.y + 4) {
          const float lift = std::min(1500 * k * (1 - (o.c.y - q.p.y) / 5), o.m * 34);
          street.wake(o.id);
          street.push(o.id, vec3{(o.c.x - q.p.x) * .3f, 1, (o.c.z - q.p.z) * .3f} * (lift * dt), lerpM(o.c, vec3{q.p.x, o.c.y, q.p.z}, .5f));
          o.still = false;
        }
      for (Vehicle &c : cars.v) {
        if (!c.on || c.mode == VM_RAIL || !carNear(c, q.p, .2f)) continue;
        const vec3 l = c.local(q.p), h = c.s().half;
        if (fabsf(l.x) > h.x || fabsf(l.z) > h.z || c.p.y > q.p.y + 2.5f) continue;
        c.mode = VM_SIM;
        c.idle = 0;
        Shell s;
        s.pose(c);
        s.push({q.p.x, c.p.y, q.p.z}, vec3{0, 1, 0} * (9200 * k * dt * (1 - sat((c.p.y - q.p.y) / 2.5f)) * (1 + .5f * sinf(gTime * 9))));
      }
    }
  }
  // Heavy things lying in the road, for drivers: fn(place, direction, speed, half length, half width, number)
  template <class F>
  void inTheRoad(F &&fn) const {
    for (int i = 0; i < DEB_N; i++) {
      const Bit &o = b[i];
      if (!o.on || !o.id || o.m < 60 || o.t > 40 || o.c.y > 3 + o.h.y) continue;
      if (o.m < 450 && o.rest > 3 + i % 4) continue;  // nobody waits long for a lamp post in this town: they push it along
      const vec3 ax[3] = {qrot(o.q, {1, 0, 0}) * o.h.x, qrot(o.q, {0, 1, 0}) * o.h.y, qrot(o.q, {0, 0, 1}) * o.h.z};
      int k = 0;
      for (int a = 1; a < 3; a++)
        if (len(flat(ax[a])) > len(flat(ax[k]))) k = a;
      const vec3 f = norm(flat(ax[k]) + vec3{1e-4f, 0, 0}), s{-f.z, 0, f.x};
      float hx = 0, hz = 0;
      for (vec3 a : ax) hx += fabsf(dot(a, f)), hz += fabsf(dot(a, s));
      fn(o.c, f, o.v, hx, std::max(.15f, hz), i);
    }
    for (int i = 0; i < (int)slab.size() && i < 260; i++)
      if (slab[i].id && slab[i].loose) fn(slab[i].at, vec3{1, 0, 0}, vec3{0, 0, 0}, 1.3f, 1.3f, DEB_N + i);
  }
  void clear() {
    for (Bit &o : b)
      if (o.on) lose(o);
    for (Down &o : slab)
      if (o.id) street.remove(o.id);
    slab.clear();
    for (Dolls::Doll &k : dolls.d)
      if (k.on) dolls.drop(k);
    dolls.live = 0;
    heavy.clear();
    low.clear();
    wire.clear();
    carts();
    bed.clear();
    live = 0;
  }
  void write(Snap &s) const {
    for (int i = 0; i < DEB_N; i++) {
      const Bit &o = b[i];
      DebS &d = s.deb[i];
      d.mesh = o.on ? (int16_t)o.mesh : (int16_t)-1;
      if (!o.on) continue;
      d.q = o.q;
      d.p = o.c - qrot(o.q, o.off);
      d.dent = (int16_t)o.dent;
      d.col = o.col;
    }
  }
};
static Debris debris;

// ---- what a Ragdoll asks for ----
static bool dollMake(Ragdoll &g, vec3 v, vec3 spin) {
  if (!gDolls) return false;
  debris.ready();
  bed.want(g.p[J_PELVIS] - vec3{2, 0, 2}, g.p[J_PELVIS] + vec3{2, 0, 2});
  g.doll = dolls.make(g.p, v, spin, bed.now);
  if (g.doll < 0) return false;
  g.dollGen = dolls.d[g.doll].gen;
  return true;
}
static bool dollRead(Ragdoll &g, float dt) {
  if (g.doll < 0) return false;
  Dolls::Doll &k = dolls.d[g.doll];
  if (!k.on || k.gen != g.dollGen) {
    g.doll = -1;
    return false;
  }
  k.seen = bed.now;
  phys::Body b[Dolls::PARTS];
  for (int i = 0; i < Dolls::PARTS; i++) b[i] = street.get(k.id[i], dolls.mix);
  float fast = 0;
  for (int j = 0; j < J_N; j++) {
    const phys::Body &o = b[Dolls::part(j)];
    g.q[j] = g.p[j];
    g.p[j] = o.p + qrot(o.q, k.at[j]);
    if (j < J_SOL) fast = std::max(fast, dot(g.p[j] - g.q[j], g.p[j] - g.q[j]));
  }
  g.slam = std::max(g.slam, k.slam);
  g.wet = k.wet;
  g.still = k.still || sqrtf(fast) < .55f * dt || (g.t > 1.3f && dot(g.vel(dt), g.vel(dt)) < .3f * .3f) ? g.still + dt
            : g.wet && g.t > 1.2f                                                                         ? g.still + dt * .5f
                                                                                                          : std::max(0.f, g.still - dt);
  return true;
}
static void dollHit(Ragdoll &g, vec3 at, vec3 dv) {
  if (g.doll < 0 || !dolls.d[g.doll].on || dolls.d[g.doll].gen != g.dollGen) return;
  Dolls::Doll &k = dolls.d[g.doll];
  for (int i = 0; i < Dolls::PARTS; i++) {
    const vec3 c = street.get(k.id[i]).p, e = c - at;
    street.push(k.id[i], dv * (Dolls::weight(i) * (.25f + .75f * expf(-dot(e, e) * 9))), c);
  }
}
static void dollDrop(Ragdoll &g) {
  if (g.doll >= 0 && dolls.d[g.doll].gen == g.dollGen && dolls.d[g.doll].on) dolls.drop(dolls.d[g.doll]);
  g.doll = -1;
}

static const char PART_KG[VP_N] = {9, 9, 16, 14, 22, 22, 20, 20, 0, 0, 0, 0, 24, 24, 24, 24, 0, 0};
// Takes a part off a vehicle: metal flies away as debris, glass and lamps burst. kick: extra speed, world frame.
static void tearOff(Vehicle &c, int part, vec3 kick) {
  if (c.broken >> part & 1 || !hasPart(c.kind, part)) return;
  if (part >= VP_WHEEL_FL && part <= VP_WHEEL_RR && !c.wrecked && gTime >= c.keepT && gTime - c.keepT < .2f) return;  // Job::tough gives it back at once: the street would fill up with wheels
  c.broken |= 1u << part;
  c.loose &= ~(1u << part);
  vec3 m, h;
  partBox(c.kind, part, m, h);
  vec3 at = c.at(m + latticeAt(c.s(), c.d, m)), v = c.v + cross(c.w, at - c.cg());
  if (part >= VP_GLASS_F && part <= VP_GLASS_RT) {
    for (int i = 0; i < 3; i++) fx.shards(c.at(m + latticeAt(c.s(), c.d, m) + vec3{0, 0, h.z * (i - 1) * .6f}), v + kick * .5f, 16);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .8f, debris.r.r(.92f, 1.1f));
      c.sndT[2] = .12f;
    }
    return;
  }
  if (part == VP_LAMP_L || part == VP_LAMP_R) {
    fx.shards(at, v + kick * .4f, 14);
    if (c.sndT[2] <= 0) {
      noiseAt(SX_GLASS, at, .35f, 1.35f);
      c.sndT[2] = .12f;
    }
    return;
  }
  if (const vec3 z = carArt.size[c.kind][part]; z.x > 0)
    m = carArt.mid[c.kind][part],
    h = {std::max(z.x, .03f), std::max(z.y, .03f), std::max(z.z, .03f)};  // the real shape: a bumper wraps round the corners and lies flat
  debris.add(100 + c.kind * VP_N + part, c.p, c.q, m, h, PART_KG[part], v + kick, c.w + debris.r.dir() * (2 + len(kick)), c.col, c.dent);
}

