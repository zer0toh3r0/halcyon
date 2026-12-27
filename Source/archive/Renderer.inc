
static float gTime = 0;  // world time in seconds; drives water, signs and signals (rewinds during replay)

// ============================================================================
//  2. RENDERER
//     One vertex format, one "uber" material shader with procedural surfaces.
//     Frame: sun shadow cascades -> mirrored scene (puddles, water) -> HDR MSAA
//     scene -> ambient occlusion, bloom, sun shafts -> grade (or VHS look).
// ============================================================================

enum Mat : uint8_t {
  M_PLAIN,
  M_BRICK,
  M_ASPHALT,
  M_SIDEWALK,
  M_WINDOW,
  M_SHOPWIN,
  M_SIGN,
  M_METAL,
  M_WOOD,
  M_PLY,
  M_WATER,
  M_CLOTH,
  M_LEAF,
  M_FENCE,
  M_STONE,
  M_PAVER,
  M_GLOW,
  M_CARPAINT,
  M_SKIN,
  M_PAINT,
  M_ROOF,
  M_CORRUGATE,
  M_PANE,
  M_RUBBER,
  M_GRIP,
  M_GRASS,
  M_ROCK,
  M_RIVER,
  M_CURTAIN,
  M_FACADE,
  M_SCREEN,  // see the renderer notes: M_FACADE and M_CURTAIN draw a whole wall of windows on one quad, M_SCREEN is a moving video billboard
  M_FACE,  // skin with uv in metres round the head; alpha: short hair. Then eyes, locks of hair with gaps, closed hair, and clothes on a body
  M_EYE,
  M_HAIR,
  M_LOCK,
  M_GARB,
  // Below the streets. uv in metres for all of them, colour from the vertex.
  M_TILE,      // glazed wall tile with grout; param 0: 152 x 76 mm running bond, .25: 108 mm squares, .5: 25 mm mosaic, .75: 305 mm squares. A tile's corner is at uv 0, 0
  M_CONCRETE,  // poured, stained, with form marks; param: how wet and dirty
  M_TERRAZZO,  // platform floors, worn; param: how dirty
  M_STEEL,     // param 0: painted over many times, 1: brushed bare, .5: rust coming through
  M_FLESH,     // dead skin and open flesh; param: how much of it is open
  M_GORE       // blood; param 0: dried, 1: fresh and wet
};

static const int LX = 7, LY = 3, LZ = 4, LN = LX * LY * LZ;  // soft-body lattice: nodes along the length, height and width of a vehicle

struct Vtx {
  vec3 p, n;
  vec2 uv;
  uint8_t c[4];
  uint8_t m[4];
};  // m = material, roughness, emissive, parameter
struct Finish {
  vec3 col{.8f, .8f, .8f};
  Mat mat = M_PLAIN;
  float rough = .7f, emis = 0, param = 0;
};
struct Mesh {
  std::vector<Vtx> v;
  std::vector<uint32_t> i;
  void clear() {
    v.clear();
    i.clear();
  }
};
struct Ring {
  vec3 c, a, b;
  vec3 col;
  Mat mat = M_CLOTH;
  float rough = .85f;
};  // ellipse cross-section used by lofts

static Finish S(vec3 c, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0) {
  Finish s;
  s.col = c;
  s.mat = m;
  s.rough = r;
  s.emis = e;
  s.param = p;
  return s;
}
static Finish S(unsigned h, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0) { return S(rgb(h), m, r, e, p); }

struct MB {  // mesh builder: writes into a Mesh through a transform
  Mesh *out;
  mat4 X;
  Finish st;
  explicit MB(Mesh *m) : out(m) {}
  static uint8_t b8(float f) { return (uint8_t)(sat(f) * 255.f + .5f); }
  Vtx surface() const {
    Vtx v;
    v.c[0] = b8(st.col.x);
    v.c[1] = b8(st.col.y);
    v.c[2] = b8(st.col.z);
    v.c[3] = 255;
    v.m[0] = st.mat;
    v.m[1] = b8(st.rough);
    v.m[2] = b8(st.emis);
    v.m[3] = b8(st.param);
    return v;
  }
  uint32_t vert(vec3 p, vec3 n, vec2 uv) {
    Vtx v = surface();
    v.p = xform(X, p);
    v.n = norm(xdir(X, n));
    v.uv = uv;
    out->v.push_back(v);
    return (uint32_t)out->v.size() - 1;
  }
  void tri(uint32_t a, uint32_t b, uint32_t c) {
    out->i.push_back(a);
    out->i.push_back(b);
    out->i.push_back(c);
  }
  // The same strip of quads joins each pair of neighbouring rings.
  void grid(uint32_t base, int rows, int seg) {
    if (rows <= 0 || seg <= 0) return;
    auto &indices = out->i;
    const size_t start = indices.size();
    indices.resize(start + (size_t)rows * seg * 6);
    uint32_t *p = indices.data() + start;
    for (int j = 0; j < rows; j++)
      for (int i = 0; i < seg; i++) {
        const uint32_t k = base + j * (seg + 1) + i;
        *p++ = k; *p++ = k + seg + 1; *p++ = k + seg + 2;
        *p++ = k; *p++ = k + seg + 2; *p++ = k + 1;
      }
  }
  // Counter-clockwise quad seen from outside. UVs default to metres measured along the edges.
  void quad(vec3 a, vec3 b, vec3 c, vec3 d) {
    vec3 n = norm(cross(b - a, c - a)), t, w;
    if (fabsf(n.y) > .75f) {
      t = norm(vec3{1, 0, 0} - n * n.x);
      w = cross(t, n);
    } else {
      t = norm(cross(vec3{0, 1, 0}, n));
      w = cross(n, t);
    }
    auto uv = [&](vec3 p) { return vec2{dot(p, t), dot(p, w)}; };
    uint32_t i = vert(a, n, uv(a));
    vert(b, n, uv(b));
    vert(c, n, uv(c));
    vert(d, n, uv(d));
    tri(i, i + 1, i + 2);
    tri(i, i + 2, i + 3);
  }
  void quadUV(vec3 a, vec3 b, vec3 c, vec3 d, vec4 r) {  // r = u0 v0 u1 v1, a is bottom-left
    vec3 n = norm(cross(b - a, c - a));
    uint32_t i = vert(a, n, {r.x, r.y});
    vert(b, n, {r.z, r.y});
    vert(c, n, {r.z, r.w});
    vert(d, n, {r.x, r.w});
    tri(i, i + 1, i + 2);
    tri(i, i + 2, i + 3);
  }
  void box(vec3 c, vec3 h, int skip = 0) {  // skip bits: 1=-x 2=+x 4=-y 8=+y 16=-z 32=+z
    vec3 a = c - h, b = c + h;
    if (!(skip & 32)) quad({a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z});
    if (!(skip & 16)) quad({b.x, a.y, a.z}, {a.x, a.y, a.z}, {a.x, b.y, a.z}, {b.x, b.y, a.z});
    if (!(skip & 2)) quad({b.x, a.y, b.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z});
    if (!(skip & 1)) quad({a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}, {a.x, b.y, a.z});
    if (!(skip & 8)) quad({a.x, b.y, b.z}, {b.x, b.y, b.z}, {b.x, b.y, a.z}, {a.x, b.y, a.z});
    if (!(skip & 4)) quad({a.x, a.y, a.z}, {b.x, a.y, a.z}, {b.x, a.y, b.z}, {a.x, a.y, b.z});
  }
  void bbox(vec3 lo, vec3 hi, int skip = 0) { box((lo + hi) * .5f, (hi - lo) * .5f, skip); }
  void roundBox(vec3 c, vec3 h, float r) {  // box with chamfered edges; catches highlights
    r = std::min(r, std::min(h.x, std::min(h.y, h.z)) * .98f);
    vec3 q = h - vec3{r, r, r};
    for (int ax = 0; ax < 3; ax++)
      for (int s = -1; s <= 1; s += 2) {
        vec3 n{ax == 0 ? (float)s : 0, ax == 1 ? (float)s : 0, ax == 2 ? (float)s : 0};
        vec3 u = ax == 0 ? vec3{0, 1, 0} : ax == 1 ? vec3{0, 0, 1} : vec3{1, 0, 0}, w = cross(n, u);
        vec3 o = c + n * (ax == 0 ? h.x : ax == 1 ? h.y : h.z), U = u * fabsf(dot(u, q)), W = w * fabsf(dot(w, q));
        quad(o - U - W, o + U - W, o + U + W, o - U + W);
      }
    for (int e = 0; e < 12; e++) {
      int ax = e / 4, a1 = (ax + 1) % 3, a2 = (ax + 2) % 3;
      float s1 = e & 1 ? 1 : -1, s2 = e & 2 ? 1 : -1;
      auto v = [&](int k, float f) { return vec3{k == 0 ? f : 0, k == 1 ? f : 0, k == 2 ? f : 0}; };
      auto g = [&](vec3 t, int k) { return k == 0 ? t.x : k == 1 ? t.y : t.z; };
      vec3 L = v(ax, g(q, ax)), A = c + v(a1, s1 * g(h, a1)) + v(a2, s2 * g(q, a2)), B = c + v(a1, s1 * g(q, a1)) + v(a2, s2 * g(h, a2));
      vec3 n = v(a1, s1) + v(a2, s2);
      if (dot(cross(L * 2.f, B - A), n) > 0)
        quad(A - L, A + L, B + L, B - L);
      else
        quad(A + L, A - L, B - L, B + L);
    }
    for (int k = 0; k < 8; k++) {
      float sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1, sz = k & 4 ? 1 : -1;
      vec3 A = c + vec3{sx * h.x, sy * q.y, sz * q.z}, B = c + vec3{sx * q.x, sy * h.y, sz * q.z}, C = c + vec3{sx * q.x, sy * q.y, sz * h.z},
           n = norm(vec3{sx, sy, sz});
      // Each corner is an equilateral triangle. A single UV for all three points gives anisotropic filters a zero-area footprint.
      float u = r * sqrtf(.5f);
      uint32_t i = vert(A, n, {0, 0});
      vert(B, n, {2 * u, 0});
      vert(C, n, {u, u * sqrtf(3.f)});
      tri(i, i + 1, i + 2);
    }
  }
  // Share the unit circles between limbs. Keep the last sample separate for seams.
  static vec2 circle(int seg, int i) {
    struct Circles {
      vec2 pt[33][33];
      Circles() {
        for (int n = 1; n <= 32; n++)
          for (int j = 0; j <= n; j++) {
            const float t = TAU * j / n;
            pt[n][j] = {cosf(t), sinf(t)};
          }
      }
    };
    static const Circles rings;
    if (seg > 0 && seg <= 32) return rings.pt[seg][i];
    const float t = TAU * i / seg;
    return {cosf(t), sinf(t)};
  }
  void cyl(vec3 a, vec3 b, float r0, float r1, int seg = 12, bool caps = true) {
    vec3 d = norm(b - a), u = fabsf(d.y) < .9f ? norm(cross(d, vec3{0, 1, 0})) : norm(cross(d, vec3{1, 0, 0})), w = cross(d, u);
    float L = len(b - a), sl = L > 1e-5f ? (r0 - r1) / L : 0;
    const uint32_t base = (uint32_t)out->v.size();
    Vtx v = surface();
    for (int i = 0; i <= seg; i++) {
      float t = TAU * i / seg;
      vec2 cs = circle(seg, i);
      vec3 n = u * cs.x + w * cs.y;
      v.n = norm(xdir(X, n + d * sl));  // both ends of a spoke have the same normal
      v.p = xform(X, a + n * r0);
      v.uv = {t * r0, 0};
      out->v.push_back(v);
      v.p = xform(X, b + n * r1);
      v.uv.y = L;
      out->v.push_back(v);
    }
    for (int i = 0; i < seg; i++) {
      uint32_t k = base + i * 2;
      tri(k, k + 2, k + 3);
      tri(k, k + 3, k + 1);
    }
    if (caps)
      for (int e = 0; e < 2; e++) {
        vec3 c = e ? b : a, n = e ? d : -d;
        float r = e ? r1 : r0;
        if (r < 1e-4f) continue;
        uint32_t m = vert(c, n, {0, 0});
        for (int i = 0; i <= seg; i++) {
          vec2 cs = circle(seg, i);
          vec3 q = u * cs.x + w * cs.y;
          vert(c + q * r, n, {cs.x * r, cs.y * r});
        }
        for (int i = 0; i < seg; i++) tri(m, m + 1 + i + (e ? 0 : 1), m + 1 + i + (e ? 1 : 0));
      }
  }
  void tube(const std::vector<vec3> &p, float r, int seg = 8) {
    for (size_t i = 0; i + 1 < p.size(); i++) cyl(p[i], p[i + 1], r, r, seg, false);
    for (auto &q : p) ball(q, {r, r, r}, seg, 4);
  }
  void ball(vec3 c, vec3 r, int seg = 14, int ring = 9) {
    uint32_t base = (uint32_t)out->v.size();
    Vtx v = surface();
    for (int j = 0; j <= ring; j++) {
      const float a = PI * j / ring - PI / 2, ca = cosf(a), sa = sinf(a);
      for (int i = 0; i <= seg; i++) {
        float t = TAU * i / seg;
        vec2 cs = circle(seg, i);
        vec3 n{ca * cs.x, sa, ca * cs.y};
        v.p = xform(X, c + n * r);
        v.n = norm(xdir(X, {n.x / r.x, n.y / r.y, n.z / r.z}));
        v.uv = {t * r.x, a * r.y};
        out->v.push_back(v);
      }
    }
    grid(base, ring, seg);
  }
  // A leafy crown to look at from afar: three upright pictures of one crossing each other and one lying flat, shaded like a ball. e: half sizes.
  void crown(vec3 c, vec3 e, vec3 col, float turn = 0) {
    Finish keep = st;
    st = S(col, M_LEAF, .9f, 0, .5f);
    for (int k = 0; k < 4; k++) {
      float a = turn + k * PI / 3;
      vec3 u = vec3{cosf(a), 0, sinf(a)} * (e.x * 1.22f), w = k < 3 ? vec3{0, e.y * 1.18f, 0} : vec3{-sinf(a), 0, cosf(a)} * (e.z * 1.22f),
           o = k < 3 ? c : c + vec3{0, e.y * .22f, 0};
      uint32_t v = (uint32_t)out->v.size();
      for (int i = 0; i < 4; i++) {
        float x = i == 1 || i == 2 ? 1.f : -1.f, y = i > 1 ? 1.f : -1.f;
        vert(o + u * x + w * y, u * (x / e.x) + w * (y / (k < 3 ? e.y : e.z)) + vec3{0, k < 3 ? .3f : 1.4f, 0}, {k + (x + 1) * .5f, (y + 1) * .5f});
      }
      tri(v, v + 1, v + 2);
      tri(v, v + 2, v + 3);
    }
    st = keep;
  }
  // Smooth surface through a list of elliptical rings; the workhorse behind people, cars and cloth.
  void loft(const Ring *rg, int n, int seg = 12, bool caps = true, float pw = 1.f) {
    uint32_t base = (uint32_t)out->v.size();
    Finish keep = st;
    std::vector<vec3> P(n * (seg + 1));
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        vec2 cs = circle(seg, i == seg ? 0 : i);
        float c = cs.x, s = cs.y;
        if (pw != 1.f) {
          c = sgn(c) * powf(fabsf(c), pw);
          s = sgn(s) * powf(fabsf(s), pw);
        }
        P[j * (seg + 1) + i] = rg[j].c + rg[j].a * c + rg[j].b * s;
      }
    for (int j = 0; j < n; j++) {
      st.col = rg[j].col;
      st.mat = rg[j].mat;
      st.rough = rg[j].rough;
      for (int i = 0; i <= seg; i++) {
        int ip = i == seg ? 1 : i + 1, im = i ? i - 1 : seg - 1, jp = std::min(j + 1, n - 1), jm = std::max(j - 1, 0);
        vec3 q = P[j * (seg + 1) + i], du = P[j * (seg + 1) + ip] - P[j * (seg + 1) + im], dv = P[jp * (seg + 1) + i] - P[jm * (seg + 1) + i];
        vec3 nn = cross(du, dv);
        vec3 rad = q - rg[j].c;
        if (len(nn) < 1e-9f) nn = rad;
        if (dot(nn, rad) < 0 && len(rad) > 1e-5f) nn = -nn;
        vert(q, nn, {(float)i / seg, (float)j / std::max(1, n - 1)});
      }
    }
    grid(base, n - 1, seg);
    if (caps)
      for (int e = 0; e < 2; e++) {
        int j = e ? n - 1 : 0;
        st.col = rg[j].col;
        st.mat = rg[j].mat;
        st.rough = rg[j].rough;
        vec3 nn = norm(rg[j].c - rg[e ? n - 2 : 1].c);
        uint32_t m = vert(rg[j].c, nn, {0, 0});
        for (int i = 0; i <= seg; i++) vert(P[j * (seg + 1) + i], nn, circle(seg, i == seg ? 0 : i) * (1.f / TAU));
        for (int i = 0; i < seg; i++) tri(m, m + 1 + i, m + 2 + i);
      }
    st = keep;
  }
};

// The helpers of the picture: one crew for everything that can be split. Pieces are taken in the order they came in, each writes only into places of its own, and whoever waits
// for them takes part instead of sleeping. On machines with few cores there are no helpers and the main thread does it all in wait().
struct Team {
  struct Job {
    void (*run)(void *who, int k);
    void *who;
    int k, *left;
  };
  static const unsigned ROOM = 1024;
  std::mutex guard;
  std::condition_variable news, over;
  std::vector<std::thread> crew;
  Job ring[ROOM];
  unsigned in = 0, out = 0;
  int idle = 0, waiting = 0;
  bool hired = false, stop = false, called = false;  // called: one of the idle is on his way. He calls the next if there is more to do, so that the sender need not
  static int hands() {  // how many helpers this machine can spare
    const unsigned cores = std::thread::hardware_concurrency();
    return cores >= 12 ? 5 : cores >= 8 ? 4 : cores >= 6 ? 3 : cores >= 4 ? 2 : 0;
  }
  void hire() {
    hired = true;
    for (int i = 0, n = hands(); i < n; i++) try {
      crew.emplace_back([this] {
        std::unique_lock<std::mutex> l(guard);
        while (!stop)
          if (!one(l)) {
            idle++;
            news.wait(l);
            idle--;
            called = false;
          }
      });
    } catch (const std::system_error &) {
      break;  // whoever waits does the work of those who did not come
    }
  }
  bool one(std::unique_lock<std::mutex> &l) {
    if (in == out) return false;
    const Job j = ring[out++ % ROOM];
    const bool more = in != out && idle > 0 && !called;
    called |= more;
    l.unlock();
    if (more) news.notify_one();
    j.run(j.who, j.k);
    l.lock();
    if (--*j.left == 0 && waiting) over.notify_all();
    return true;
  }
  // left counts what has been sent and is not done yet. It belongs to the sender, and only the team touches it. urgent: before everything else that waits.
  void send(void (*run)(void *, int), void *who, int k, int &left, bool urgent = false) {
    std::unique_lock<std::mutex> l(guard);
    if (!hired) hire();
    ++left;
    if (in - out == ROOM) one(l);
    ring[(urgent ? --out : in++) % ROOM] = {run, who, k, &left};
    const bool wake = idle > 0 && !called, tell = waiting > 0;
    called |= wake;
    l.unlock();
    if (wake) news.notify_one();
    if (tell) over.notify_all();
  }
  void wait(int &left) {
    std::unique_lock<std::mutex> l(guard);
    while (left > 0)
      if (!one(l)) {
        waiting++;
        over.wait(l, [&] { return left <= 0 || in != out; });
        waiting--;
      }
  }
  ~Team() {
    {
      std::lock_guard<std::mutex> l(guard);
      stop = true;
    }
    news.notify_all();
    for (auto &t : crew) t.join();
  }
};
static Team gTeam;
// ---- scene shaders: sky, haze, reflections, lamps and every procedural material ----

// Shared by every stage that needs light, sky or weather. The Frame block is filled once per frame by Renderer::environment().
static const char *GLSL_COMMON = R"GLSL(
layout(std140) uniform Frame{ mat4 uSh[4]; vec4 uPal[18],uPud[16],uRip[8]; vec4 uSunT,uSunC,uSky,uMoon,uEnvA,uEnvB,uGridP,uFog,uRainP; mat4 uRainM; vec4 uProbe[3]; mat4 uLampM[6]; vec4 uLampK[6]; vec4 uTurf[12],uTurfC[12]; };
#define uSun uSunT.xyz
#define uTime uSunT.w
#define uSunCol uSunC.rgb
#define uExp uSunC.a
#define uNight uEnvA.x
#define uWet uEnvA.y
#define uRain uEnvA.z
#define uHomes uEnvA.w
#define uOffice uEnvB.x
#define uGain uEnvB.y
#define uCloud uEnvB.z
#define uNPud int(uEnvB.w)
#define uIndoor uProbe[0].w
uniform vec3 uCam; uniform vec2 uRes; uniform sampler2D uNoise,uLDat; uniform usampler2D uLIdx;
// The table of lamps, four rows each: place and 1 / reach^2, colour and cone, direction and whether it is a headlight, half a tube.
#ifdef LAMPROWS
layout(std140) uniform Lamps{ vec4 uLRow[1920]; };
vec4 lampRow(int k,int i){ return uLRow[i*4+k]; }
#else
vec4 lampRow(int k,int i){ return texelFetch(uLDat,ivec2(k,i),0); }
#endif
const float PI=3.14159265;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float nsl(vec2 p,float l){return textureLod(uNoise,p,l).r;}
float lum(vec3 c){return dot(c,vec3(.25,.66,.09));}
float ign(vec2 p,float f){ p+=5.588238*mod(f,64.); return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }      // even noise for pixel p of picture f
// The thin sheet beside the picture: a normal in two numbers, and in the third how rough a surface is and how much it mirrors.
vec2 octE(vec3 n){ n/=abs(n.x)+abs(n.y)+abs(n.z); vec2 p=n.y>=0.?n.xz:(1.-abs(n.zx))*(step(vec2(0.),n.xz)*2.-1.); return (p*511.+512.)/1023.; }
vec3 octD(vec2 e){ vec2 p=(e*1023.-512.)/511.; vec3 n=vec3(p.x,1.-abs(p.x)-abs(p.y),p.y); if(n.y<0.) n.xz=(1.-abs(n.zx))*(step(vec2(0.),n.xz)*2.-1.); return normalize(n); }
vec2 glossOf(vec4 g){ float k=floor(g.b*1023.+.5); vec2 r=vec2(floor(k/32.),mod(k,32.))/31.; return vec2(r.x,r.y*r.y); }
float toSun(vec3 d){ return dot(normalize(d.xz+1e-5),normalize(uSky.xz+1e-5))*.5+.5; }      // 1 towards the sun's side of the horizon, 0 away from it
vec3 hazeCol(vec3 d){ float az=toSun(d); return mix(uPal[7].rgb,uPal[6].rgb,az*az*az); }
vec3 skyCol(vec3 d){
  float h=clamp(d.y,0.,1.), s=max(dot(d,uSky.xyz),0.), az=toSun(d), a3=az*az*az;
  vec3 c=mix(mix(uPal[1].rgb,uPal[0].rgb,a3),mix(uPal[3].rgb,uPal[2].rgb,a3*az),smoothstep(0.,.26,h)); c=mix(c,uPal[4].rgb,smoothstep(.12,.80,h));
  return c+uPal[5].rgb*(pow(s,7.)*.42+pow(s,80.)*1.1);
}
// Light from all round (Renderer::Probe). uEnv: what a mirror sees, blurrier in each level as a rougher surface sees it. uIrr: what falls on a matt surface.
uniform samplerCube uEnv,uIrr;
vec3 envAt(vec3 d,float rough,float y){
  if(uIndoor<.5) d.y*=1.+max(y-6.,0.)*.016;        // higher up the street below sinks away
  return textureLod(uEnv,d,rough*4.).rgb; }
// Below ground the probe stands in a box: a ray from p is followed to the wall it meets, and looked up from the middle of the probe.
vec3 roomRay(vec3 p,vec3 d){ if(uIndoor<.5||any(lessThan(p,uProbe[1].xyz-.3))||any(greaterThan(p,uProbe[2].xyz+.3))) return d; vec3 e=d+1e-5*(step(0.,d)*2.-1.),k=max((uProbe[1].xyz-p)/e,(uProbe[2].xyz-p)/e); return p+d*max(min(k.x,min(k.y,k.z)),0.)-uProbe[0].xyz; }
// The picture for the probe in the city, from a point low in a street: sky, plus a believable canyon near the horizon with its windows lit at night.
vec3 cityAt(vec3 d,float rough,float y){
  vec3 c=skyCol(vec3(d.x,abs(d.y),d.z));
  float az=atan(d.z,d.x)*9.; float id=floor(az); float top=(.16+.34*h11(id+3.))/(1.+max(y-6.,0.)*.016);
  float w=mix(.004,.25,rough), b=1.-smoothstep(top-w,top+w,d.y);
  vec2 g=vec2(fract(az)*5.,d.y*34.); vec2 f=abs(fract(g)-.5);
  float win=smoothstep(.36+rough*.5,.30-rough*.8,max(f.x,f.y))*(1.-smoothstep(.05,.4,rough)), lit=step(1.-uHomes*.45,h21(floor(g)+id));
  vec3 bc=mix(vec3(.15,.11,.09),vec3(.22,.19,.17),h11(id))*uPal[16].w; bc=mix(bc,vec3(.07,.09,.13)*uPal[16].w,win*.7);
  bc*=.65+.75*max(dot(normalize(d.xz+1e-4),-normalize(uSky.xz+1e-5)),0.); bc+=vec3(.55,.36,.20)*uGain*mix(uHomes*.10,win*lit*.5,1.-smoothstep(.05,.4,rough));
  c=mix(c,bc,b);
  if(d.y<0.) c=mix(c,uPal[16].rgb,smoothstep(0.,-.12-rough*.3,d.y));
  return c;
}
// Aerial perspective: a light, height-dependent haze. A kilometre of street stays readable; rain and fog thicken it.
float hazeAmt(vec3 p){ vec3 v=p-uCam; float d=length(v),k=v.y/uFog.y,h=exp(-max(uCam.y,0.)/uFog.y)*(abs(k)>.001?(1.-exp(-k))/k:1.); return 1.-exp(-d*uFog.x*h-uFog.z*(1.-exp(-d/170.))*min(h,1.)); }
vec3 fogged(vec3 c,vec3 p){ return mix(c,hazeCol(p-uCam),min(hazeAmt(p),.97)); }
// ---- how a rough surface throws light back: GGX with the height-correlated shadowing of Smith ----
float ggxV(float nl,float nv,float a2){ return .5/max(nl*sqrt(nv*nv*(1.-a2)+a2)+nv*sqrt(nl*nl*(1.-a2)+a2),1e-4); }
vec3 gF0=vec3(.04);                                // what the surface at hand mirrors at right angles, for lamps()
#ifdef P_BASE
float gCoat=0.; vec3 gShine=vec3(0.);              // cars: whether there is clear coat over the paint, and how the lamps shine in it
#endif
float gFilm=0.;                                   // how wet the ground at hand is: there lamps leave narrow streaks that fade to the sides, not a white field cut off at the top
#ifdef LAMPSHADE
uniform sampler2DArrayShadow uLampSh;
// How much of the lamp in layer l of the shadow maps reaches p. uLampK: how wide a texel is a metre from the lamp, how much the shadow counts, and for a tube or a globe the two numbers that turn a distance into a depth.
float lampShade(int l,vec3 p,vec3 n){
  mat4 M=uLampM[l]; vec4 q=uLampK[l],h=M*vec4(p,1.); if(h.w<.05) return 1.;
  float px=1./float(textureSize(uLampSh,0).x),tx=2.*px*h.w*q.x; h=M*vec4(p+n*(tx*1.5+.006),1.); vec3 t=h.xyz/h.w*.5+.5; vec2 e=abs(t.xy-.5); float m=max(e.x,e.y); if(m>.497||t.z>=1.) return 1.;
  float an=ign(gl_FragCoord.xy,uProbe[1].w)*6.2832,r=0.,w=px*clamp(.030/max(tx,.004),1.1,3.2),z=float(l),far_=0.,ref=t.z-.00012; int N=6; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  const vec2 K[7]=vec2[7](vec2(.707,.0),vec2(-.903,.827),vec2(.138,-1.575),vec2(1.138,1.485),vec2(-2.089,-.369),vec2(1.979,-1.259),vec2(-.662,2.462)),Z[3]=vec2[3](vec2(.005,.0),vec2(-.0075,.01299),vec2(-.0075,-.01299));
  if(q.x>1.){      // a tube or a globe, not a narrow beam: what hangs close under it throws an edge half a metre wide, what stands on the floor a crisp one
    float half_=.5+.5*(q.z+q.w/(h.w*.64)); for(int k=0;k<3;k++) far_+=(1.-texture(uLampSh,vec4(t.xy+R*Z[k],z,half_)))/3.;
    if(far_>0.){ N=7; w=mix(w,.021,far_); ref=min(ref,.5+.5*(q.z+q.w/(h.w*(1.-.09*far_)))); } }
  R*=w*inversesqrt(float(N)); for(int k=1;k<4;k++) r+=texture(uLampSh,vec4(t.xy+R*K[N-k],z,ref));      // three on the rim agree nearly everywhere; the others are for the edges
  if(r>0.&&r<3.){ for(int k=N-4;k>=0;k--) r+=texture(uLampSh,vec4(t.xy+R*K[k],z,ref)); r/=float(N); } else r/=3.;
  return mix(1.,r,q.y*smoothstep(.497,.44,m)); }
#endif
// ---- lamps, headlights, sirens, neon. Each cell of a map-aligned grid lists the lights that reach it, strongest first ----
void lamps(vec3 p,vec3 n,vec3 v,float rough,float wrap,inout vec3 dif,inout vec3 spe){
  if(uGridP.w<.5) return; ivec2 c=ivec2(floor((p.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=96) return; uvec4 four=texelFetch(uLIdx,ivec2(c.x*6,c.y),0); if(four.x==0u||p.y>float(four.x)*.03125-1024.) return;      // the first number of a cell says how high its lights reach
  float a=max(rough*rough,.02),a2=a*a,fv=dot(n,v),nv=clamp(abs(fv),.03,1.),seen=smoothstep(-.20,.06,fv),f9=min(1.,.06+1.5*(1.-rough)); bool low=uIndoor>.5; vec3 R=reflect(-v,n);      // seen: a fold that leans away from the eye shows it no glint. f9: how much a surface mirrors at a grazing look; wool never becomes a mirror
  for(int k=1;k<24;k++){ four=four.yzwx; if((k&3)==0) four=texelFetch(uLIdx,ivec2(c.x*6+(k>>2),c.y),0); uint q=four.x; if(q==0u) return; int i=int(q&1023u)-1;      // bits 10 to 12: 1 + its layer in the shadow maps, 13: a beam that does not point straight down, 15: a tube, whose half is less than .08 of its reach
    vec4 A=lampRow(0,i); vec3 L=A.xyz-p,S=L,T=S; float tt=0.; if(q>32767u){ if(dot(L,L)*A.w>1.17) continue; T=lampRow(3,i).xyz; tt=dot(T,T); }
    if(tt>0.){ L+=T*clamp(-dot(L,T)/tt,-1.,1.); float rt=dot(R,T); S+=T*clamp((dot(R,S)*rt-dot(S,T))/max(tt-rt*rt,1e-4),-1.,1.); }      // a tube lights from its nearest point and shines from the one that comes closest to the mirrored ray
    float d2=dot(L,L),w=1.-d2*A.w; if(w<=0.) continue; L*=inversesqrt(d2+1e-4); float nl=dot(n,L); if(nl<=-wrap&&(tt<=0.||dot(n,S)<=0.)) continue; vec4 B=lampRow(1,i);      // out of reach or behind the surface: nothing more to read
    float at=low?w*w*1.5/(1.+d2*A.w*18.):w*w/(1.+d2*A.w*7.),gz=low?0.:.22,hi=low?mix(6.,1.,smoothstep(.08,.40,A.w)):6.;      // below ground the light falls with the square of the distance; up in the streets it reaches further than that. A small light held close makes no glint, or wool would sparkle
    if(B.w>0.){ vec4 D=vec4(0.,-1.,0.,0.); if((q&8192u)!=0u) D=lampRow(2,i); float c=clamp((-dot(L,D.xyz)-B.w)/(1.-B.w),0.,1.); at*=D.w>.5?c*c*(1.8-.8*c)*mix(1.,.16,smoothstep(-.015,.07,-L.y)):low?smoothstep(0.,.88,c)*(.27+.66*c*c)*(.16+.84*d2/(d2+22.))*smoothstep(.2,.9,d2)*(A.w<.0004?1.-.5*max(n.y,0.):1.):smoothstep(0.,.45,c); if(D.w>.5){ gz=.12; hi=1.8; at*=min(1.,.2+d2*.02)*mix(.36,1.,abs(n.y)); } } if(at<.002) continue;      // a headlight is brightest in its middle, fades out sideways and is cut off above the lamp, so that it lights the road and not the faces
#ifdef LAMPSHADE
    int z=int(q>>10u)&7; if(z>0&&nl>-wrap&&at*lum(B.rgb)>.012){ at*=lampShade(z-1,p,nl>0.?n:-n); if(at<.002) continue; }
#endif
    if(B.w>0.) nl=mix(nl,1.,gz*step(0.,nl)); dif+=B.rgb*(at*max((nl+wrap)/(1.+wrap),0.));
    if(tt>0.){ L=normalize(S); nl=dot(n,L); }
    if(nl>0.){ vec3 H=normalize(L+v); float nh=clamp(dot(n,H),0.,1.),dd=nh*nh*(a2-1.)+1.,f=1.-clamp(dot(v,H),0.,1.); f=f*f*f*f*f; float x=a2/(dd*dd)*ggxV(nl,nv,a2); spe+=B.rgb*(gF0*(1.-f)+max(gF0,vec3(f9))*f)*(at*nl*seen*mix(min(x,hi),x*hi/(x+hi*26.),gFilm));
#ifdef P_BASE
      if(gCoat>0.){ dd=nh*nh*(4e-4-1.)+1.; x=4e-4/(dd*dd)*ggxV(nl,nv,4e-4); gShine+=B.rgb*((.04+.96*f)*at*nl*seen*min(x,hi)); }
#endif
    } }
}
// The city's street lamps beyond the reach of real lights: pools along the kerbs, seen from afar as strings of orange. x: strength at p
float lampGlow(vec3 p){ float d=length(p.xz-uCam.xz),f=smoothstep(120.,175.,d); if(f<=0.||uNight<=.01) return 0.; vec2 q=p.xz; float in_=step(-478.,q.x)*step(q.x,1908.),lo=in_>0.?p.y:q.x<-1370.?p.y-40.:p.y-2.; f*=mix(.14,1.,in_); float r=(.55+.45*cos(q.x*.2417))*(.55+.45*cos(q.y*.2417)); return f*uNight*exp(-max(lo-1.,0.)*.13)*mix(.45,.35+r,exp(-d*.0018)); }
// ---- rain lying on the ground. x: damp, y: standing water, z: depth ----
vec3 pools(vec2 p){ if(uWet<.01) return vec3(0.); float n=nsl(p*.021,1.)*.55+nsl(p*.093+.31,1.)*.45; return vec3(uWet,smoothstep(.565,.625,n+uWet*.055)*smoothstep(.15,.7,uWet),clamp((n-.55)*6.,0.,1.)); }
vec2 dropRings(vec2 p,float cell,float rate){      // slope of small rings from scattered falling drops
  vec2 g=vec2(0.); for(int k=0;k<3;k++){ vec2 q=p/cell+float(k)*7.31; vec2 gi=floor(q); float s=h21(gi+float(k)*13.),t0=uTime*rate+s*7.,t=fract(t0); vec2 dv=(fract(q)-.5-(h22(gi+floor(t0)*3.7)-.5)*.5)*cell; float r=length(dv),x=(r-t*cell*.46)/(cell*.075);
    g+=dv/(r+1e-3)*cos(x*2.4)*exp(-x*x*.55)*(1.-t)*(1.-t)*smoothstep(.02,.22,t); } return g;
}
// River surface: wind waves from three layers of a slope map. xy: mean slope over the pixel, z: how much the slopes inside it vary, w: height
uniform sampler2D uWave;
vec4 river(vec2 p,float amp){ vec2 w=vec2(-.79,.61)*uTime; vec4 a=texture(uWave,(p+w*1.7)/11.),b=texture(uWave,(p.yx*vec2(1.,-1.)+w.yx*2.6)/37.+.3),c=texture(uWave,(p+w*4.1)/131.+.6); vec2 bs=vec2(-b.y,b.x);
  vec2 s=a.xy*.55+bs*.60+c.xy*.45; float v=max(a.z-dot(a.xy,a.xy),0.)*.30+max(b.z-dot(b.xy,b.xy),0.)*.36+max(c.z-dot(c.xy,c.xy),0.)*.20; return vec4(s*amp,v*amp*amp,a.w*.25+b.w*.4+c.w*.35); }
)GLSL";

// Attributes 5..9 place an instance: rows of its matrix, paint colour (w > 0: use it, w - 1: wiper travel) and 1 + its row in the deformation texture. Static tiles leave them at their
// constant defaults.
static const char *VS_SCENE = R"GLSL(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint; layout(location=9) in float aDef;
#ifdef COLOUR
layout(location=14) in vec4 aBlood;  // car blood: x amount, yzw last splash in the body frame
#endif
uniform mat4 uVP; uniform sampler2D uDef; uniform float uGust;
invariant gl_Position;      // the main view lays down the depth first: both programs have to agree to the last bit
#if defined(COLOUR)&&!defined(LOW)
// The same place a picture ago: the instance's rows then, and for the mesh that is built anew each time how far each vertex has come, in units of 4 m.
layout(location=10) in vec4 aJ0; layout(location=11) in vec4 aJ1; layout(location=12) in vec4 aJ2; layout(location=13) in vec4 aWas; uniform mat4 uVPw; uniform float uGustW; out vec3 vWas;
#endif
vec3 sway(vec3 w,float g){ float a=.035+.03*sin(g*.43+w.x*.031+w.z*.023); w.x+=a*sin(g*1.9+w.x*.55+w.z*.37+w.y*.6)+.012*sin(g*6.3+dot(w,vec3(2.1,3.3,1.7))); w.z+=a*cos(g*1.6+w.x*.41-w.z*.52+w.y*.5); w.y+=.5*a*sin(g*2.7+w.x*.9+w.z*.7); return w; }      // foliage stirs in the wind
#ifdef MIRROR
uniform float uPlane;
#endif
#ifdef COLOUR
out vec4 vN; out vec4 vC; out vec4 vBlood;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
out vec3 vP; out vec2 vUV; flat out int vId;
#endif
// Soft body: trilinear displacement by the vehicle's lattice (same as latticeAt), and the normal carried through its gradient so that creases catch the light.
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
// Sheet metal does not shrink, it folds: sharp crests over round valleys that cross each other at a slant. p: undeformed point, k: how much the skin is squeezed along the car, across it, and sheared. Height in metres.
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
// The folds rise along a direction that depends on the place alone, not on the normal, so that panels that share an edge stay closed.
void bend(inout vec3 p,inout vec3 n,out vec3 sq,out float amt){ int r=int(aDef+.5)-1; vec4 h=texelFetch(uDef,ivec2(84,r),0); vec3 g=clamp((vec3(p.x,p.y-h.w,p.z)/h.xyz*.5+.5)*vec3(6.,2.,3.),vec3(0.),vec3(5.999,1.999,2.999)); ivec3 i=ivec3(g); vec3 f=g-vec3(i),o=vec3(0.),dx=o,dy=o,dz=o;
  for(int c=0;c<8;c++){ ivec3 e=ivec3(c&1,(c>>1)&1,c>>2); vec3 d=texelFetch(uDef,ivec2(((i.x+e.x)*3+i.y+e.y)*4+i.z+e.z,r),0).xyz,w=mix(1.-f,f,vec3(e)),s=vec3(e)*2.-1.; o+=d*(w.x*w.y*w.z); dx+=d*(s.x*w.y*w.z); dy+=d*(s.y*w.x*w.z); dz+=d*(s.z*w.x*w.y); }
  vec3 X=vec3(1,0,0)+dx*3./h.x,Y=vec3(0,1,0)+dy/h.y,Z=vec3(0,0,1)+dz*1.5/h.z; sq=clamp(vec3(1.-X.x,1.-Z.z,.5*(abs(X.y)+abs(X.z)+abs(Z.x)+abs(Z.y))),vec3(0.),vec3(.8,.8,.5)); vec3 q=p; p+=o+normalize(vec3(0.,.35+max(p.y-h.w,-.2*h.y),p.z))*(crease(folds(q),sq)*.55); n=n.x*cross(Y,Z)+n.y*cross(Z,X)+n.z*cross(X,Y); amt=length(o); }
#if defined(P_BASE)&&defined(COLOUR)
out vec3 vB; out vec3 vK;
#endif
void main(){ vec3 p=aP,n=aN.xyz,sq=vec3(0.); float amt=0.; int m=int(aM.x*255.+.5);
  if(aDef!=0.){  // 0 rigid, -1 sweeping, positive rows carry collision damage
#if defined(P_BASE) || (!defined(COLOUR) && !defined(CUTDEPTH))
    // The spindle turns in the plane of the screen. Follow the actual glass along its normal, then dent both together.
    if(aC.a<1.5/255.){
      int side=int(aC.a*255.+.5);
      vec4 h=texelFetch(uDef,ivec2(side,int(aUV.y)),0);
      vec2 axis=vec2(h.y,-h.x);
      if(aDef>.5 && aUV.x>2.5) p.xy+=.0004*axis;  // leave clearance for the creases in a damaged screen
      if(aTint.w>1.){
        vec4 b=textureLod(uDef,(aUV+vec2(.5,aTint.w-.5))/vec2(textureSize(uDef,0)),0.);
        vec2 r=normalize(b.zw);
        mat2 turn=mat2(r.y-1.,r.x,-r.x,r.y-1.);
        vec2 d=turn*(vec2(p.z,dot(p.xy,h.xy))-h.zw),k=turn*vec2(n.z,dot(n.xy,h.xy));
        p.z+=d.x; p.xy+=h.xy*d.y+axis*b[side];
        n.z+=k.x; n.xy+=h.xy*k.y;
      }
    }
#endif
    if(aDef>.5){ bend(p,n,sq,amt); if(m==19||m==6) p+=normalize(n)*min(.16*(sq.x+sq.y+sq.z)+.02*amt,.035); }
  }
  vec4 q=vec4(p,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.); if(m==12) w.xyz=sway(w.xyz,uGust);
  gl_Position=uVP*w;
#if defined(COLOUR)&&!defined(LOW)
  vec4 q0=vec4(p-aWas.xyz*4.,1.); vec3 w0=vec3(dot(aJ0,q0),dot(aJ1,q0),dot(aJ2,q0)); if(m==12) w0=sway(w0,uGustW); vWas=(uVPw*vec4(w0,1.)).xyw;
#endif
#ifdef COLOUR
  vBlood=aBlood;
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),m>=31?aC.a:amt); vec3 c=aC.rgb; if((m==17&&aTint.w>0.)||aTint.w<0.) c*=aTint.rgb; c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); vC=vec4(c,aM.y);
  if(m==19||m==6) gl_Position.z-=gl_Position.w*5e-7;                 // paint and posters win over the surface they lie on, however far away
#endif
#if defined(P_BASE)&&defined(COLOUR)
  vB=aP; vK=sq;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
  vP=w.xyz; vUV=aUV; vId=m|int(aM.w*255.+.5)<<8|int(aM.z*255.+.5)<<16;
  // A metallic finish belongs to the whole car. Dirt and light can change the
  // albedo across a panel, so only the original tint selects the paint type.
  if(m==17&&aTint.w>0.&&max(aTint.r,max(aTint.g,aTint.b))<.88&&fract(sin(dot(floor(aTint.rgb*63.),vec3(1.,7.,31.)))*43.7)>.42) vId|=1<<24;
  if(aDef>.5) vId|=1<<25;  // bent body
#endif
#ifdef MIRROR
  gl_ClipDistance[0]=w.y-uPlane-.012;
#endif
}
)GLSL";

// Foliage picture (Renderer::makeLeaves), shared by the scene and the shadow maps. Layers: 0 a branch of small leaves, 1 a twig of big ones, 2 a closed hedge
// that tiles, 3 the crown of a whole tree, 4 leaves lying about. The parameter of M_LEAF picks one: 0 a card (one picture per unit of uv, turned over by its
// whole part; small cards get big leaves), .25 litter, .5 crown, 1 hedge.
static const char *LEAF_GLSL = R"GLSL(
uniform sampler2DArray uLeaf;
float leafLayer(float par,float metres){ return par>.75?2.:par>.4?3.:par>.15?4.:metres>1.15?0.:1.; }
vec2 leafUV(vec2 uv,float par){ if(par>.75) return uv; vec2 k=floor(uv),f=uv-k; float h=fract(sin(dot(k,vec2(12.98,78.23)))*437.5); if(h>.5) f.x=1.-f.x; if(fract(h*7.)>.5) f.y=1.-f.y; return f; }
)GLSL";

// The scene shader is compiled once per family of materials (P_BASE, P_GROUND, P_WALL, P_RICH, P_CUT, P_PANE): small programs keep far more pixels in flight on
// the GPU than one that knows everything. LOW: the mirror image in puddles.
static const char *FS_SCENE = R"GLSL(
in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC; flat in int vId; in vec4 vBlood;
#ifdef P_BASE
in vec3 vB; in vec3 vK;                           // cars: the point on the undamaged body, and how much the skin there is squeezed
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }      // the same as in the vertex shader
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
#endif
layout(location=0) out vec4 oC;                    // alpha: how strongly wet ground here mirrors the screen, picked up by the reflection pass
#ifndef LOW
layout(location=1) out vec2 oV; layout(location=2) out vec4 oG; in vec3 vWas; uniform vec3 uJit;        // how far this point moved on the screen; normal, roughness and mirror share. uJit: shift of this picture in uv, and its number if pictures are smoothed over time
vec3 gN=vec3(0.); float gR=1.,gS=0.;                // what shade() leaves for the sheet
#endif
uniform sampler2DArray uAtlas,uGrain; uniform sampler2D uRefl,uWear,uWords; uniform sampler2DArrayShadow uShadow; uniform float uPlane;
#ifdef LOW
const bool hi=false;
#else
const bool hi=true;
#endif
#define ENV(d,r) envAt(roomRay(vP,d),r,vP.y)
#if defined(P_PANE) || defined(P_BASE)
#ifndef LOW
uniform samplerCube uCarCity; uniform float uCarStrength; uniform vec3 uCarAt;
#endif
vec3 bodyReflection(vec3 ray,float rough){
  vec3 horizon=ENV(ray,rough);
#ifndef LOW
  if(uCarStrength>0.){
    vec3 delta=vP-uCarAt; float nearCar=1.-smoothstep(5.,23.,length(delta));
    if(nearCar>0.){
      // A small parallax correction keeps reflected windows moving across
      // the panels as the eye travels along the car.
      vec3 sampleDir=ray+clamp(delta*.049,vec3(-.25),vec3(.25));
      vec3 city=textureLod(uCarCity,sampleDir,clamp(.15+rough*17.,.25,4.5)).rgb;
      return mix(horizon,min(city,vec3(9.)),nearCar*uCarStrength*.86);
    }
  }
#endif
  return horizon;
}
#endif
vec3 projOn(vec3 v,vec3 n){ return v-n*dot(v,n); }
// ---- the grain of surfaces, see struct Grain. xy: slope, z: roughness, w: tone, 1 leaves the colour alone. Metres across one picture stand in the comments ----
const float G_GLAZE=0.,G_BRICK=1.,G_CONCRETE=2.,G_ASPHALT=3.,G_SLAB=4.,G_STONE=5.,G_TERRAZZO=6.,G_PAINT=7.,G_BRUSHED=8.,G_RUST=9.,G_WOOD=10.,G_CLOTH=11.,G_LEATHER=12.,G_PORES=13.,G_FLESH=14.,G_GRIME=15.;      // .6 .5 1.5 .9 1.5 1 .6 .8 .5 .8 1 .05 .12 .05 .25
vec4 gr(vec2 p,float l){ vec4 gt=texture(uGrain,vec3(p,l)); return vec4(gt.rg*2.-1.,gt.b,gt.a*2.); }
// How place and texture place change from pixel to pixel. Taken once at the start, where all four pixels of a block run together: inside a branch that a neighbour has not
// taken a derivative is anything at all, on some cards not even a number.
vec3 gPx,gPy; vec2 gUx,gUy;
// Tilts n by the slope s, given along u and v of the surface.
vec3 onto(vec3 n,vec2 s){ vec3 dx=gPx,dy=gPy; vec2 a=gUx,b=gUy; float det=a.x*b.y-a.y*b.x; vec3 T=projOn((dx*b.y-dy*a.y)*sign(det),n),B=projOn((dy*a.x-dx*b.x)*sign(det),n); return normalize(n-T*(s.x*inversesqrt(max(dot(T,T),1e-20)))-B*(s.y*inversesqrt(max(dot(B,B),1e-20)))); }
#if defined(P_BASE)||defined(P_CUT)
// Direction in which v grows over the surface: along a lock of hair, up a cheek or round an eye.
vec3 along(vec2 a,vec2 b,vec3 N){ vec3 px=dFdx(vP),py=dFdy(vP); vec3 t=(py*a.x-px*b.x)*sign(a.x*b.y-a.y*b.x); return normalize(projOn(t,N)+N*1e-5); }
// Single hairs across a lock: x 0..1 over its width, v along it.
float hairs(float x,float s){ float i=floor(x),f=fract(x); return mix(h21(vec2(i,s)),h21(vec2(i+1.,s)),f*f*(3.-2.*f)); }
float lockOf(float x,float v,float s){ x+=.05*sin(v*5.+s*2.); return clamp(.5+(hairs(x*9.,s)-.5)*.75+(hairs(x*23.,s+7.)-.5)*.85+.12*sin(v*9.+s),0.,1.); }
#endif
vec4 out_(vec3 c,float a){ return vec4(fogged(c.r+c.g+c.b<1e6?min(c,vec3(48.)):vec3(0.),vP),a); }      // what leaves the shader: neither a glint near infinity nor a sliver of a triangle with no direction may get into the smaller copies of the picture. Asked before min(), which on some cards makes 48 of what is no number
float ns(vec2 p){return texture(uNoise,p).r;}
// The same for broad patches, k texture sizes a metre: one plain look-up at the size of the pixel instead of up to eight along its slant, which fine grain needs and clouds do not. May stand in a branch.
float gSize=0.;                                    // log2 of the pixel's footprint in 1/512 m
float nb(vec2 p,float k){ return textureLod(uNoise,p,gSize+k).r; }

float shadowTap(vec3 t,float c,mat2 R){
  const vec2 K[8]=vec2[8](vec2(-.32,-.94),vec2(.52,-.68),vec2(.96,-.1),vec2(.46,.52),vec2(-.15,.95),vec2(-.72,.45),vec2(-.85,-.32),vec2(.08,-.12));
#ifdef LOW
  return texture(uShadow,vec4(t.xy,c,t.z));
#endif
  float r=0.; R*=1./float(textureSize(uShadow,0).x); for(int i=0;i<8;i+=2) r+=texture(uShadow,vec4(t.xy+R*K[i],c,t.z)); if(r<=0.||r>=4.) return r*.25;      // four all round agree nearly everywhere; the others are for the edges
  for(int i=1;i<8;i+=2) r+=texture(uShadow,vec4(t.xy+R*K[i],c,t.z)); return r/8.;
}
float shadowAt(vec3 p,vec3 n){                     // four cascades, each fading into the next near its edge
  if(uSunCol.g<=.002) return 0.;
  float an=ign(gl_FragCoord.xy,uProbe[1].w)*6.2832,r=1.,k=1.; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  for(int c=0;c<4;c++){                            // the first moves in steps, but what is asked of it stays centred on the player
    vec3 q=p+n*(c==0?.025:c==1?.06:c==2?.20:.80),t=(uSh[c]*vec4(q,1.)).xyz*.5+.5; vec2 e=abs(t.xy-.5-(c==0?uRainP.zw:vec2(0.))); float m=max(e.x,e.y)+(c==0?.04:0.); if(m>.49||t.z>=1.) continue;
    float s=shadowTap(vec3(t.xy,t.z-(c<3?.0005:.0002)),float(c),R*(c==0?1.8:c==1?1.3:1.1)); r=k<1.?mix(s,r,k):s; if(k<1.||m<.44) return r; k=1.-smoothstep(.44,.49,m);
  }
  return r;
}
vec3 bump(vec3 n,float h,float k){                 // perturb a normal from a scalar height, using screen derivatives
  vec3 dx=gPx,dy=gPy,r1=cross(dy,n),r2=cross(n,dx); float det=dot(dx,r1); vec2 e=vec2(dFdx(h),dFdy(h)); if(!(abs(e.x)+abs(e.y)<8.)) return n;      // next to the edge of a material the neighbour has no height
  vec3 g=sign(det)*(e.x*r1+e.y*r2); return normalize(abs(det)*n-g*k);
}
// Repeating line of half width w (in periods) that fades to its average once a period is smaller than a pixel.
float pline(float x,float w,float f){ f=max(f,1e-4); float d=abs(fract(x-.5)-.5); return mix(clamp((min(d+f*.5,w)-max(d-f*.5,-w))/f,0.,1.),min(2.*w,1.),smoothstep(.35,1.1,f)); }
float above(float e,float x,float f){ return clamp((x-e)/max(f,1e-4)+.5,0.,1.); }     // step() softened over the pixel footprint f
float inside(vec2 q,vec2 lo,vec2 hi,vec2 f){ vec2 k=clamp((min(q+f*.5,hi)-max(q-f*.5,lo))/f,0.,1.); return k.x*k.y; }      // share of the pixel that a rectangle covers
float bar(float x,float c,float w,float f){ return clamp((min(x+f*.5,c+w)-max(x-f*.5,c-w))/f,0.,1.); }
vec3 desat(vec3 c,float s){ return mix(vec3(lum(c)),c,s); }
vec3 ambient(vec3 n,float y){ if(uIndoor>.5){ vec3 a=texture(uIrr,n).rgb; float l=lum(a); return mix(a,l*vec3(.62,1.03,1.42),.6*smoothstep(.18,.02,l))+vec3(.0028,.0058,.0085); }      // below ground: what the lamps and lit walls round here send, and cold where hardly anything does. Above: sky above, glow from the sun side, light bounced off sunny walls. Down in a street less sky shows, and more of what arrives has been thrown from wall to wall, which makes it warmer
  vec3 sf=normalize(vec3(uSky.x,0.,uSky.z)+1e-5); vec3 a=mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)+uPal[10].rgb*max(dot(n,sf),0.)+uPal[11].rgb*max(-dot(n,sf),0.); float open_=smoothstep(-.5,24.,y+n.y*4.);
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }

// ---- standing water ----
#if defined(P_GROUND)||defined(P_RICH)
vec3 mirror(vec2 g){                               // half-resolution mirror image, four taps to smooth its edges
  vec2 u=gl_FragCoord.xy/uRes+g,e=1./vec2(textureSize(uRefl,0)); return .25*(texture(uRefl,u+e*vec2(.75,.3)).rgb+texture(uRefl,u+e*vec2(-.3,.75)).rgb+texture(uRefl,u-e*vec2(.75,.3)).rgb+texture(uRefl,u-e*vec2(-.3,.75)).rgb);
}
vec3 puddle(vec2 p){                               // the skate block's own puddles. x: damp ground, y: water cover, z: depth
  if(max(abs(p.x)-92.,abs(p.y-20.)-62.)>0.) return vec3(0.); float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; if(q.z>.1) L=max(L,1.-length((p-q.xy)/vec2(1.,q.w))/q.z); }
  if(L<-.7) return vec3(0.);
  L+=(nsl(p*.13,3.)-.5)*.75+(nsl(p*.43+.3,2.)-.5)*.34-.08;
  return vec3(smoothstep(-.42,.02,L)*(.75+.5*nsl(p*.9,2.)),smoothstep(.0,.11,L),clamp(L*2.2,0.,1.));
}
vec2 waves(vec2 p,float k0){                       // slope of a few crossing wavelets
  vec2 g=vec2(0.); float ph=nsl(p*.21,3.)*9.; for(int i=0;i<5;i++){ float f=float(i),a=f*2.4+.7,k=k0*(1.+f*.62); vec2 d=vec2(cos(a),sin(a)); g+=d*cos(dot(p,d)*k+uTime*sqrt(9.8*k)*.55+ph)/(1.+f*.35); } return g;
}
vec2 wakeRings(vec2 p){ vec2 g=vec2(0.); for(int i=0;i<8;i++){ vec4 q=uRip[i]; if(q.w<=0.) continue; vec2 dv=p-q.xy; float r=length(dv),x=(r-q.z*.95)/(.07+q.z*.05); g+=dv/(r+.02)*sin(x*3.)*exp(-x*x*.35)*q.w*q.w; } return g; }
#endif
#ifdef P_DEEP
// Water on a platform. x: damp, y: standing, z: depth
vec3 laid(vec3 w){ if(abs(w.y)>.05) return vec3(0.); vec2 p=w.xz; float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; L=max(L,1.-length((p-q.xy)/vec2(1.4,q.w))/q.z); } if(L<-1.2) return vec3(0.); L+=(nsl(p*.17,1.)-.5)*1.1+(nsl(p*.71+.3,1.)-.5)*.55+(nsl(p*2.9+.7,1.)-.5)*.12;
  return vec3(smoothstep(-.50,.03,L),smoothstep(.0,.07,L),clamp(L*2.,0.,1.)); }
#endif

// ---- rooms behind glass ----
#if defined(P_WALL)||defined(P_RICH)
vec3 pack(float h){                                // printed packaging: a handful of ink colours rather than a rainbow
  const vec3 K[10]=vec3[10](vec3(.52,.07,.05),vec3(.62,.44,.09),vec3(.60,.57,.50),vec3(.07,.14,.36),vec3(.09,.27,.12),vec3(.58,.24,.06),vec3(.25,.15,.08),vec3(.55,.48,.36),vec3(.10,.30,.34),vec3(.44,.10,.16)); return desat(K[int(fract(h)*9.99)],.88);
}
// Light of a lit room by its hash: mostly warm bulbs, some tubes, a few televisions.
vec3 bulb(float r,float office){ vec3 c=mix(mix(vec3(1.0,.62,.31),vec3(1.0,.80,.54),h11(r*31.)),vec3(.80,.94,.98),step(1.-.22-.45*office,h11(r*53.))); float tv=step(.955,h11(r*71.))*(1.-office); return mix(c,vec3(.34,.50,.95)*(.65+.35*h11(floor(uTime*3.+r*90.)+r)),tv); }
// A box room seen from its window at p (x, y across the opening, z into the building) along d. r: its hash, lit: 0 dark, 1 lights on.
vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){
  vec3 inv=1./(max(abs(d),vec3(1e-4))*(step(vec3(0.),d)*2.-1.)),t=max(-p*inv,(room-p)*inv); t.z=(room.z-p.z)*inv.z; float k=min(t.x,min(t.y,t.z)); vec3 h=p+d*k,c=mix(vec3(.52,.44,.34),vec3(.36,.42,.42),h11(r*91.)); c=mix(c,vec3(.58,.58,.55),office); float gl=0.;
  if(k==t.z){ c*=.85; vec2 f=abs(h.xy-vec2(room.x*(.3+.4*h11(r*7.)),1.7)); if(f.x<.42&&f.y<.30&&office<.5) c=mix(vec3(.30,.13,.09),vec3(.10,.17,.24),h11(r*13.)); c*=1.-.6*step(h.y,.82)*step(abs(h.x-room.x*.5),.9); if(office>.5) c*=1.-.45*step(h.y,1.35)*step(.3,fract(h.x*.62+r)); }
  else if(k==t.y){ if(h.y>1.6){ c=vec3(.66,.62,.54); if(office>.5){ vec2 g=abs(fract(vec2(h.x/1.6,h.z/1.9))-.5); gl=step(g.x,.36)*step(g.y,.07); } else gl=smoothstep(.20,.13,length(h.xz-room.xz*.5)); } else c=vec3(.20,.13,.08); }
  else c*=1.-.5*step(h.y,.75+.9*h11(r*3.))*step(abs(h.z-room.z*.55),.7);
  vec3 b=bulb(r,office); return c*(b*uGain*lit*(.30+.62*smoothstep(.3,3.2,h.y))*exp(-h.z*.10)+vec3(.10,.12,.16)*uPal[16].w*exp(-h.z*.22)*(1.-h.z*.12))+b*gl*lit*uGain*1.5;
}
#endif
#ifdef P_WALL
float glint(){ return 1.+1.5*uNight*smoothstep(150.,1100.,distance(vP,uCam)); }      // lit windows read brighter against the dark from afar, as they do to the eye
// The glass of one window: q runs over the opening from lo to up (metres), id its hash, V3 the view in wall space (z inwards). Rooms up close, a flat average far away.
vec3 windowCol(vec2 q,vec2 lo,vec2 up,float r,vec3 d,vec3 N,vec3 V,float sh,float fw,float lit,float office,float far){
  vec2 cq=clamp((q-lo)/(up-lo),0.,1.); float near=1.-smoothstep(.03,.09,fw); vec3 b=bulb(r,office)*glint(),in_=mix(vec3(.028,.032,.042)*uPal[16].w,b*uGain*.36,lit);
  if(near>0.&&hi) in_=mix(in_,roomAt(vec3(q.x+1.6,q.y,0.),d,vec3(3.2,3.35,office>.5?7.:4.),r,lit,office),near);
  float bl=h11(r*37.),ty=h11(r*61.),m; vec3 day=ambient(N,vP.y)*.36+uSunCol*max(dot(N,uSun),0.)*sh*.42,bc; vec3 back=b*uGain*lit*(office>.5?.20:.30);
  if(office>.5){ m=above(1.-bl*bl*.95,cq.y,fw)*step(.25,ty); bc=vec3(.60,.60,.56)*mix(.55+.45*smoothstep(0.,.4,abs(fract(q.y/.055)-.5)*2.),.80,smoothstep(.012,.035,fw)); }      // venetian blinds, down by different amounts
  else if(ty>.55){ m=step(.34,bl)*above(.24+.05*bl,abs(cq.x-.5),fw); bc=mix(vec3(.60,.56,.47),mix(vec3(.42,.47,.48),vec3(.36,.20,.15),step(.7,h11(r*17.))),h11(r*5.))*(.72+.28*sin(q.x*70.+sin(q.y*2.)*.6)*(1.-smoothstep(.01,.04,fw))); }      // curtains
  else { m=step(.22,bl)*above(.92-bl*.62,cq.y,fw); bc=mix(vec3(.62,.58,.48),vec3(.50,.52,.50),h11(r*5.)); }                                                                       // roller shades
  in_=mix(in_,bc*(day+back),m);
  vec3 mean=mix(mix(vec3(.030,.034,.044)*uPal[16].w,b*uGain*.33,lit),vec3(.5,.48,.42)*(day+back),.33); return mix(in_,mean,far);
}
#endif
#ifdef P_RICH
// A shelf bay seen face on: groups of repeated products, shelf boards with a price strip, dark gaps.
vec3 shelves(vec2 q,float rh,float seed,float f,float gaudy){
  float row=floor(q.y/rh), y=fract(q.y/rh), fy=f/rh, gx=q.x/.42+row*.37; float gi=floor(gx); vec2 id=vec2(gi+seed*17.,row); float hh=h21(id),h2=h21(id+41.3),u=mix(.055,.14,h2),x=fract(q.x/u);
  vec3 c=mix(vec3(.46,.40,.31)*(.6+.6*h2),pack(mix(h11(floor(hh*3.)+seed*37.),hh,step(.72,h2))),step(h21(id+7.),.45+.5*gaudy));      // most goods in a shop share three colours of its own
  float near=1.-smoothstep(.03,.10,f), top=mix(.52,.86,h21(id+3.1));
  float item=(1.-above(top,y,fy))*mix(1.,.72+.28*smoothstep(.0,.18,min(x,1.-x)),near)*step(.06,h2); c*=1.-.35*near*above(.35*top,y,fy)*(1.-above(.62*top,y,fy))*step(.5,h21(id+19.));
  vec3 b=mix(vec3(.030,.026,.022),c*(.55+.45*y/top),item); return mix(b,mix(vec3(.62,.60,.54),vec3(.45,.10,.06),step(.8,h21(id+5.))),(1.-above(.075,y,fy))*.8*mix(.6,1.,near));
}
// A dressed shop behind its window; the trade follows from the position along the street.
vec3 rail_(vec2 q,float seed,float f,vec3 wall){      // clothes on a rail, folded things on the board above
  float g=q.x/.085,id=floor(g),lo=.52+.34*h11(floor(id*.13)+seed); vec3 c=pack(h11(floor(id*.34)+seed*9.))*(.50+.60*mix(fract(g+.18*sin(q.y*7.+id)),.5,smoothstep(.02,.07,f)));
  c=mix(wall,c,step(lo,q.y)*step(q.y,1.52)*step(.10,h11(id+seed))); c=mix(c,vec3(.55),(1.-smoothstep(.0,.012+f,abs(q.y-1.60)))); return q.y>1.78&&q.y<2.3?shelves(q-vec2(0.,1.78),.26,seed+5.,f,.5):c;
}
vec3 interior(vec3 N,vec3 V,vec2 uv,float dist,float fw,float sh){
  vec3 R=normalize(cross(vec3(0,1,0),N)+vec3(1e-5,0.,0.)),d=vec3(dot(-V,R),-V.y,max(dot(V,N),.03)); vec3 sl=vec3(dot(uSun,R),uSun.y,-dot(uSun,N));
  float si=floor(uv.x/25.2),i=mod(si,14.); vec3 p=vec3(uv.x-si*25.2,uv.y,0.); float sd=h11(si+4.7),D=5.4+1.8*sd;
  vec3 tone=mix(vec3(1.0,.90,.74),vec3(.84,.96,1.0),step(.45,h11(si*3.+.2))); bool cool=i==3.||i==7.; float vr=i==4.||i==10.||i==11.||i==2.||i==8.?mod(floor(si/14.),4.):0.; if(cool) tone=vec3(.74,.90,1.05);
  bool records=i==1.,food=i==2.||i==8.,net=i==3.,skate=i==5.,wash=i==7.,cuts=i==12.,desk=i==6.||i==9.||i==13.; float gaudy=i==11.?1.:i==10.?.25:.6;
  vec3 wall=mix(vec3(.46,.42,.35),.30+.22*cos(6.28*(h11(si*7.7)*.35+vec3(0.,.12,.25))),.55); if(net) wall=vec3(.07,.08,.15); if(cuts) wall=vec3(.50,.52,.52);
  float tb=D/d.z,ty=d.y>0.?(3.0-p.y)/d.y:-p.y/min(d.y,-1e-4),tx=d.x<0.&&p.x>2.6?(2.6-p.x)/min(d.x,-1e-4):1e4; float k=min(tb,min(ty,tx)); vec3 h=p+d*k,c; float glow=0.;
  float f=fw*(dist+k)/dist;
  if(k==tb){ vec2 q=h.xy; c=wall;                  // back wall, dressed for the trade
    if(records){ vec2 g=q/.36; vec2 id=floor(g); vec2 e=abs(fract(g)-.5); vec3 s=pack(h21(id+si))*mix(.35,1.2,h21(id+9.)); s=mix(s,pack(h21(id+27.)),step(length(fract(g)-.5),.2)); c=mix(wall,s,(1.-above(.43,max(e.x,e.y),f/.36))*step(1.0,q.y)*(1.-above(2.52,q.y,f))); if(q.y<1.) c=shelves(q,.33,sd,f,.9); }
    else if(skate){ float g=q.x/.27; vec2 e=vec2(abs(fract(g)-.5)*.27,abs(q.y-1.75)); float dk=length(max(vec2(e.x,e.y-.30),0.))-.095; vec3 s=pack(h11(floor(g)*1.7+si)); s=mix(s,pack(h11(floor(g)*3.1+4.)),step(abs(q.y-1.75),.14)); c=mix(wall,s,smoothstep(f,0.,dk)); if(q.y<1.05) c=shelves(q,.35,sd,f,.4); }
    else if(food&&vr==1.){ vec2 g=vec2(q.x/1.15,q.y); vec2 id=vec2(floor(g.x),3.),e=abs(vec2((fract(g.x)-.5)*1.15,q.y-1.72)); float fr=max(e.x-.20-.12*h21(id+si),e.y-.27); c=mix(pack(h11(si*8.7)),vec3(.48,.34,.22),.55)*.85; c=mix(c,mix(pack(h21(id+sd))*(.4+.7*fract(q.x*1.3+q.y)),vec3(.52,.40,.20),step(-.045,fr)),step(fr,0.));      // a dining room: panelling and pictures
      if(q.y<1.) c=vec3(.19,.105,.055)*(1.-.4*step(.93,fract(q.x/.45))*(1.-smoothstep(.02,.05,f)))*(q.y>.93?1.7:1.); }
    else if(food&&vr==3.){ float x=q.x/.115,b=floor(x),r=floor(q.y/.40),y=fract(q.y/.40),a=h21(vec2(b+si*3.,r)),bw=y<.42+.12*a?.34:.12; c=vec3(.17,.09,.05); if(q.y>1.2&&q.y<2.4){ c=vec3(.95,.52,.20)*(.45+.55*y); glow=.55; float s=step(y,.62+.18*a)*step(.12,a)*mix(step(abs(fract(x)-.5),bw),.55,smoothstep(.03,.08,f)); c=mix(c,mix(vec3(.05,.10,.04),vec3(.22,.07,.02),h21(vec2(b,r+9.)))*(.6+a),s); glow*=1.-s; if(y<.07){ c=vec3(.10,.055,.03); glow=0.; } } }      // a bar: bottles in front of a lit wall
    else if(food){ if(q.y>1.75&&q.y<2.5){ vec2 g=vec2(fract(q.x/1.3),(q.y-1.75)/.75); glow=step(.03,g.x)*step(g.x,.97); c=mix(mix(vec3(.75,.70,.58),vec3(.12,.11,.10),step(.5,h11(si*2.3))),pack(h11(si*5.1)),step(.8,g.y)); float tx1=step(.45,h21(vec2(floor(q.x/.05),floor(g.y*9.))))*step(.3,fract(g.y*9.))*step(g.y,.78); c=mix(c,vec3(.90,.86,.74)-c*.98,.75*mix(tx1,.35,smoothstep(.02,.06,f))); } else if(q.y<1.75){ vec3 tile=sd<.3?vec3(.42,.42,.40):mix(pack(h11(si*8.7)),vec3(.50,.47,.40),.35); c=mix(tile*(1.-.3*max(step(.92,fract(q.x/.2)),step(.92,fract(q.y/.2)))*(1.-smoothstep(.01,.03,f))),vec3(.10,.10,.10),step(abs(fract(q.x/1.7)-.5),.32)*step(.7,q.y)*step(q.y,1.5)); if(abs(fract(q.x/1.7)-.5)<.25&&q.y>.95&&q.y<1.1) { c=vec3(1.0,.42,.10); glow=.8; } } }
    else if(net){ c=wall*(.7+.6*q.y/3.); vec2 g=vec2(fract(q.x/2.4)-.5,q.y-2.); glow=step(length(g*vec2(2.4,1.)),.34)*step(.27,length(g*vec2(2.4,1.))); c=mix(c,vec3(.15,.75,.85),glow); }
    else if(wash){ vec2 g=vec2(fract(q.x/.74)-.5,q.y-(q.y>1.05?1.55:.52)); vec2 e=abs(g)*vec2(.74,1.); float r=length(g*vec2(.74,1.)); c=q.y<2.1?mix(vec3(.55,.57,.58),vec3(.60),step(r,.24)):wall; c=mix(c,vec3(.035,.05,.06),step(r,.19)); c*=1.-.6*step(.345,e.x); }
    else if(cuts){ vec2 e=abs(vec2(fract(q.x/1.8)-.5,(q.y-1.65)/1.8))*1.8; c=mix(wall,vec3(.20,.24,.27)+.12*step(.3,fract((q.x+q.y)*.9)),step(e.x,.55)*step(e.y,.55)); if(q.y<.95&&q.y>.8) c=vec3(.10,.08,.07); }
    else if(i==0.){ if(q.y<2.15){ float g=fract(q.x/.78); c=shelves(q,.36,sd,f,1.)*vec3(1.1,1.25,1.4); glow=.45; c=mix(c,vec3(.10,.10,.11),step(abs(g-.5),.5)*step(.455,abs(g-.5))); } else if(q.y<2.45){ c=vec3(.55,.05,.05); glow=.5; } }
    else if(desk&&i!=9.){ vec2 g=q/vec2(.24,.30); vec2 id=floor(g),e=abs(fract(g)-.5); c=mix(wall*.8,pack(h21(id+si)),step(max(e.x*1.2,e.y),.34)*step(1.,q.y)*step(q.y,2.4)*step(.2,h21(id+2.))); }
    else if(vr==1.) c=rail_(q,sd,f,wall);
    else if(vr==2.){ vec2 g=q/vec2(.72,.62)+vec2(0.,.12); vec2 id=floor(g),e=abs(fract(g)-.5)*vec2(.72,.62); float fr=max(e.x-.16-.12*h21(id+si),e.y-.20); c=mix(wall,mix(pack(h21(id+sd))*(.5+.7*fract(q.x*1.3+q.y)),vec3(.62,.56,.42),step(-.035,fr)),step(fr,0.)*step(1.,q.y)*step(q.y,2.6)); if(q.y<.95) c=shelves(q,.31,sd,f,gaudy); }
    else c=q.y<2.3?shelves(q,.36,sd,f,gaudy):wall;
    c*=mix(1.,.45,smoothstep(1.6,3.,abs(fract(q.x/6.3+sd)-.5)*6.3)*.6); }
  else if(k==ty){ if(d.y>0.){ c=vec3(.34,.33,.30); vec2 g=vec2(fract(h.x/1.9)-.5,fract(h.z/1.7)-.5); float s=smoothstep(.42+f,.40,abs(g.x))*(1.-smoothstep(.045,.05+f,abs(g.y))); glow=s*2.6; c=mix(c,vec3(1.),s); }
    else { vec2 g=floor(h.xz/.4); c=mix(vec3(.24,.21,.17),vec3(.33,.30,.26),mod(g.x+g.y,2.)*step(f,.2)*step(.35,sd)); } }
  else c=h.y<2.2&&!net&&!cuts&&!food?(vr==1.?rail_(h.zy,sd+3.,f,wall*.8):shelves(h.zy,.36,sd+3.,f,gaudy)):wall*.8;
  // an island or counter part way in gives the parallax that sells the depth
  float zc=desk||food?2.1:2.5,hc=food||desk?1.08:net?1.2:records?.98:wash?.55:cuts?1.15:1.38, tc=zc/d.z; vec3 q=p+d*tc; float px=net?1.15:cuts?1.8:desk||food?30.:3.1, gx=fract(q.x/px), gw=net||cuts?.62:desk||food?1.:.72; bool dine=food&&vr==1.,bar_=food&&vr==3.; if(dine){ px=1.75; gx=fract(q.x/px); }
  if(tc<k&&q.y<hc&&gx<gw){ float ff=fw*(dist+tc)/dist,gl=0.; vec2 u=vec2(gx*px,q.y); vec3 ci=vec3(.03); bool on=true;
    if(net){ vec2 e=abs(vec2(u.x-.36,q.y-.98)); if(q.y>.74){ on=max(e.x-.21,e.y-.18)<0.; ci=vec3(.42,.40,.35); if(e.x<.165&&e.y<.13){ ci=mix(vec3(.10,.30,.75),vec3(.35,.70,.90),h21(vec2(floor(q.x/px),floor(uTime*.4)))); gl=1.4; } } else if(q.y>.70) ci=vec3(.34,.24,.15); }
    else if(cuts){ float e=abs(u.x-.5); on=q.y>.45?e<.24:e<.09; ci=q.y>.45?vec3(.30,.03,.025):vec3(.45); }
    else if(records) ci=q.y>.70?mix(pack(h11(floor(q.x/.05)+si)),vec3(.32,.24,.17),smoothstep(.02,.06,ff)):vec3(.20,.13,.075)*(q.y<.12?.3:1.);
    else if(dine){ float tx_=abs(u.x-.54),cx=abs(u.x-1.40); bool tb_=tx_<.52&&q.y<.78&&(q.y>.50||tx_<.05); on=tb_||(cx<.19&&q.y<.95&&(q.y>.42||cx>.155)); ci=!tb_?vec3(.17,.09,.05)*(.75+.5*step(.12,fract(u.y/.11))):q.y>.50?mix(vec3(.60,.56,.48),pack(h11(si*3.9)),.55*step(.5,fract(q.x/.13))*step(ff,.08))*(q.y>.74?1.15:.8):vec3(.05); }
    else if(bar_) ci=q.y>1.02?vec3(.42,.24,.12):vec3(.20,.11,.06)*(1.-.45*step(.94,fract(q.x/.6)))*(q.y<.12?.4:1.);
    else if(food||desk){ ci=q.y>1.02?vec3(.50,.48,.44):mix(pack(h11(si*3.9)),vec3(.42,.40,.36),desk?.8:step(.6,sd)); if(q.y>.55&&q.y<1.&&food){ ci=mix(vec3(.10,.09,.08),vec3(.62,.40,.16),step(h21(vec2(floor(q.x/.28),1.)),.75)*step(abs(fract(q.x/.28)-.5),.4)*step(q.y,.78)); gl=.4; } ci*=q.y<.1?.3:1.; }
    else if(wash) ci=vec3(.52,.24,.05)*(q.y>.42?1.:.12);
    else if(vr==1.){ ci=rail_(vec2(q.x,q.y+.22),sd+1.,ff,vec3(.03)); on=q.y>.3; } else ci=shelves(vec2(q.x,q.y+.02),.34,sd+1.,ff,gaudy);
    if(on){ c=ci; glow=gl; h=q; k=tc; } }
  if(dine&&tc<k&&q.y>1.9&&q.y<3.&&abs(gx*px-.54)<(q.y>2.12?.012:.09+.55*(2.12-q.y))){ c=q.y>2.12?vec3(.04):vec3(1.,.66,.30); glow=q.y>2.12?0.:1.5; h=q; k=tc; }      // a lamp over every table
  // goods in the window itself, standing on the sill in daylight
  if(!net&&!wash&&!cuts&&!dine&&!bar_){ float tw=.42/d.z; vec3 w=p+d*tw; float g=w.x/.62; vec2 id=vec2(floor(g),si); float a=h21(id),bw=mix(.10,.24,h21(id+3.)),bh=.62+mix(.12,.50,h21(id+5.)); if(tw<k&&a>.42&&w.y<bh&&abs(fract(g)-.5)*.62<bw){ vec2 e=vec2(abs(fract(g)-.5)*.62/bw,(w.y-.6)/(bh-.6)); c=pack(h21(id+8.)); c=mix(c,pack(h21(id+13.)),step(.42,e.y)*step(e.y,.74)*step(e.x,.78)); c*=.75+.25*e.y; h=w; k=tw; glow=0.; } }
  float sy=h.y+uSun.y*h.z/max(-sl.z,.05); float beam=sl.z<0.&&h.z>.05?step(.62,sy)*step(sy,2.7)*sh:0.; if(h.z<.05) beam=0.;
  vec3 light=tone*uGain*(.34+.50*smoothstep(-.2,3.,h.y))*mix(1.,.66,h.z/D)+vec3(.24,.26,.30)*uPal[16].w*exp(-h.z*.9)+uSunCol*beam*.42; return c*(light+tone*uGain*glow*.80);
}
// ---- moving pictures on the big screens. u: 0..1 each way, a: width over height ----
float word(vec2 q,float k,float w){ q=q/vec2(w,w*.25)+.5; if(min(q.x,q.y)<0.||max(q.x,q.y)>1.) return 0.; return texture(uWords,vec2((mod(k,4.)+q.x)*.25,.25+(floor(k*.25)+1.-q.y)*.125)).r; }       // printed word k centred on the origin, w wide and a quarter as high
float ticker(float x,float y,float row,float sp){ return y<0.||y>1.?0.:texture(uWords,vec2(fract(x/32.+uTime*sp),(row+1.-y)/16.)).r; }    // x in letter heights
float blob(vec2 p,vec2 c,vec2 r){ return length((p-c)/r)-1.; }
float seg(vec2 p,vec2 a,vec2 b,float w){ vec2 e=b-a; return length(p-a-e*clamp(dot(p-a,e)/dot(e,e),0.,1.))-w; }
float dancer(vec2 p,float b){                    // distance to a figure dancing on the spot; b: the beat
  float s=sin(b),k=abs(sin(b*.5)),z=.05*s; vec2 h=vec2(z,-.06+.03*k),sl=h+vec2(-.085-z,.20),sr=h+vec2(.085-z,.20),el=sl+vec2(-.13,.05+.10*s),er=sr+vec2(.13,.05-.10*s),kl=h+vec2(-.12-.04*s,-.16+.05*k),kr=h+vec2(.12-.05*s,-.17),fl=vec2(-.15,-.40+.06*max(s,0.)),fr=vec2(.14,-.40+.06*max(-s,0.));
  float d=min(blob(p,h+vec2(-z*.6,.33),vec2(.070,.085))*.07,seg(p,h+vec2(0.,.02),h+vec2(-z*.8,.17),.090)); d=min(d,min(seg(p,h,kl,.066),seg(p,h,kr,.066))); d=min(d,min(seg(p,kl,fl,.048),seg(p,kr,fr,.048))); d=min(d,min(seg(p,fl,fl+vec2(-.05,-.005),.034),seg(p,fr,fr+vec2(.05,-.005),.034)));
  d=min(d,min(seg(p,sl,el,.038),seg(p,sr,er,.038))); return min(d,min(seg(p,el,el+vec2(.02+.05*s,.15),.030),seg(p,er,er+vec2(-.02+.05*s,.14),.030)));
}
vec3 screenCol(int ch,vec2 u,float a,float seed){
  vec2 p=(u-.5)*vec2(a,1.); float t=uTime,m=min(a,1.); vec3 c=vec3(0.); p/=m;
  if(ch==0){ vec2 q=vec2(u.x*a,fract(u.y*3.)); float r=floor(u.y*3.); float s=ticker(q.x*3.*1.3,(q.y-.16)*1.45,r,.010+.004*r); vec3 k=r<.5?vec3(1.,.55,.06):r<1.5?vec3(.95,.16,.10):vec3(.25,.95,.35); c=vec3(.012)+k*s; }
  else if(ch==1){ float b=floor(u.x*7.); c=vec3(step(b,1.)+step(4.,b)*step(b,5.),step(b,3.),1.-mod(b,2.)); c=u.y<.25?vec3(.03+.9*step(.4,u.x)*step(u.x,.6)):c*.75; c=mix(c,vec3(1.),smoothstep(.02,.0,abs(u.y-fract(t*.21)))*.5); }
  else if(ch==2){ float g=.5+.5*sin(t*.8); c=mix(vec3(.55,.02,.02),vec3(.95,.12,.03),u.y+.25*sin(p.x*3.+t)); vec2 q=p*mat2(cos(.12*sin(t)),sin(.12*sin(t)),-sin(.12*sin(t)),cos(.12*sin(t))); float w=.115-.055*smoothstep(.02,.20,q.y)+.02*smoothstep(-.10,-.25,q.y); float b=max(abs(q.x)-w,abs(q.y+.02)-.36); float sh=.35+.65*smoothstep(-w,w,q.x)*smoothstep(w,.2*w,q.x)*1.4; vec3 gl=vec3(.20,.06,.02)*sh+vec3(.7,.5,.4)*smoothstep(.012,.0,abs(q.x+w*.55)); gl=mix(gl,vec3(.95,.93,.88)*sh,step(abs(q.y+.08),.075)); c=mix(c,gl,step(b,0.)); vec2 bb=fract(vec2(p.x*7.,p.y*7.-t*.7))-.5; c+=.25*step(length(bb),.09)*step(.7,h21(floor(vec2(p.x*7.,p.y*7.-t*.7)))); c=mix(c,vec3(1.,.95,.85),word(p-vec2(0.,.40+.01*g),0.,.80)); }
  else if(ch==3){ float A=max(a,1.),nb=floor(A/.72+.5),bw=A/nb,i=floor((p.x+A*.5)/bw),b=t*7.5+i*2.1,k=clamp(1./a,1.,1.55),n=mod(floor(t*.4)+i,3.); vec3 bg=n<.5?vec3(.90,.36,.12):n<1.5?vec3(.10,.52,.56):vec3(.80,.62,.14); p.x-=(i+.5)*bw-A*.5; p/=k; c=bg*(1.05-.45*length(p))*(1.+.16*step(.5,fract(length(p-vec2(0.,.06))*4.5-t*.9))); c=mix(c,bg*.42,smoothstep(-.405,-.41,p.y));      // a dancer in each band of colour, over spreading rings, with two echoes of the step before
    c=mix(c,c*.72,step(dancer(p-vec2(-.17,0.),b-1.1),0.)); c=mix(c,c*.72,step(dancer(p-vec2(.17,0.),b-1.1),0.)); c=mix(c,vec3(.012,.010,.016),step(dancer(p,b),0.)); vec2 h=vec2(.02*sin(b),.27+.03*abs(sin(b*.5))); c=mix(c,vec3(1.,.93,.80),step(abs(blob(p,h,vec2(.085,.098)))-.09,0.)*step(h.y,p.y)); c=mix(c,vec3(1.,.93,.80),step(min(blob(p,h+vec2(-.078,-.008),vec2(.020,.034)),blob(p,h+vec2(.078,-.008),vec2(.020,.034))),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,-.46),1.,.42)); }
  else if(ch==4){ c=vec3(.01,.02,.05)+vec3(.02,.06,.12)*max(pline(u.x*12.,.03,.02),pline(u.y*7.,.03,.02)); float x=u.x+t*.03,y=.30+.42*nsl(vec2(x*.11,.37+seed),1.)+.10*nsl(vec2(x*.7,.7),0.); vec3 k=mix(vec3(.95,.15,.10),vec3(.2,.95,.35),step(.5,nsl(vec2(floor(x*8.)/8.*.11+.1,.37+seed),1.))); c+=k*(smoothstep(.02,.004,abs(u.y-y))+.22*step(u.y,y)*step(.17,u.y)); if(u.y<.15) c=vec3(.5,.04,.03)+ticker(u.x*a*7.,(u.y-.02)*8.5,3.,.012); }
  else if(ch==5){ c=mix(vec3(.90,.40,.02),vec3(.95,.70,.05),u.y); c=mix(c,vec3(1.,.9,.3),.45*step(.5,fract((p.x+p.y*.5)*3.-t*.4))); vec2 q=p-vec2(.03*sin(t*2.),.02+.05*abs(sin(t*2.))); float so=max(abs(q.x)-.36,abs(q.y+.13)-.030),up_=max(max(q.y-.10+.55*max(q.x+.02,0.),-q.y-.10),abs(q.x)-.34); up_=min(up_,max(abs(q.x+.24)-.10,abs(q.y-.04)-.13)); c=mix(c,vec3(.10,.14,.55),step(up_,0.)); c=mix(c,vec3(.98),step(so,0.)); float sw=abs(q.y+.02-.35*(q.x+.05)*(q.x+.05)-.02)-.022*(1.-smoothstep(-.2,.3,q.x)); c=mix(c,vec3(.95,.2,.1),step(max(sw,abs(q.x)-.22),0.)*step(up_,0.)); c=mix(c,vec3(.10,.08,.12),word(p-vec2(0.,-.36),2.,.85)); }
  else if(ch==6){ c=mix(vec3(.02,.10,.35),vec3(.10,.45,.75),u.y)+.10*sin(length(p-vec2(-.2,0.))*30.-t*4.); vec2 q=p-vec2(-.18,-.02); float bd=min(max(abs(q.x)-.11,abs(q.y+.14)-.15),max(abs(q.x)-.11,abs(q.y-.17)-.15)); c=mix(c,vec3(.72,.75,.80)*(.8+.3*q.y),step(bd,0.)); c=mix(c,mix(vec3(.15,.75,.35),vec3(.95,.8,.2),step(.5,fract(t*.5+q.y*3.))),step(max(abs(q.x)-.08,abs(q.y-.18)-.10),0.)); vec2 kp=abs(fract((q-vec2(-.09,-.27))/vec2(.06,.052))-.5); c=mix(c,vec3(.10,.12,.2),step(max(kp.x,kp.y),.34)*step(max(abs(q.x)-.09,abs(q.y+.16)-.11),0.)); c=mix(c,vec3(1.),word(p-vec2(.22,.10),3.,.42)+word(p-vec2(.22,.0),4.,.42)); }
  else if(ch==7){ c=mix(vec3(.02,.06,.20),vec3(.06,.18,.42),u.y)*(.8+.4*step(.5,fract(p.x*3.+t*.05))); float hd=blob(p,vec2(-.05+.006*sin(t*2.3),.12),vec2(.105,.135)); float bd=max(blob(p,vec2(-.05,-.34),vec2(.30,.32)),0.); c=mix(c,vec3(.08,.08,.12),step(bd,0.)); c=mix(c,vec3(.9),step(max(abs(p.x+.05)-.05,abs(p.y+.09)-.07),0.)); c=mix(c,vec3(.7,.1,.08),step(max(abs(p.x+.05)-.018,abs(p.y+.11)-.09),0.)); c=mix(c,vec3(.80,.55,.42),step(hd,0.)); c=mix(c,vec3(.16,.09,.05),step(hd,0.)*step(.175,p.y)); c=mix(c,vec3(.35,.08,.07),step(blob(p,vec2(-.05,.055),vec2(.032,.006+.012*abs(sin(t*9.)*sin(t*3.1)))),0.)); if(u.y<.24){ c=u.y>.13?vec3(.75,.05,.05):vec3(.93); c=mix(c,u.y>.13?vec3(1.):vec3(.05),u.y>.13?word(vec2(u.x*a-.30,u.y-.185),5.,.55):ticker(u.x*a*10.,(u.y-.015)*9.5,1.,.010)); } }
  else if(ch==8){ float n=22.,i=floor(u.x*n),e=.18+.70*nsl(vec2(i*.071,t*.35),0.)*(.6+.5*abs(sin(t*4.+i*.4))); vec3 k=.5+.5*cos(6.28*(u.y*.6+t*.1+vec3(0.,.33,.67))); c=k*step(u.y,e)*step(.14,fract(u.x*n))*step(.2,fract(u.y*26.)); c+=k.zxy*.12; }
  else if(ch==9){ if(abs(u.y-.5)<.36){ float n=nsl(p*.22+vec2(t*.012,-t*.02),1.),f=nsl(p*.5+n*.3-vec2(0.,t*.05),0.); c=mix(vec3(.02,.01,.03),vec3(1.0,.42,.08),smoothstep(.35,.75,f+.25-length(p)*.6))+vec3(1.,.9,.6)*pow(max(1.-length(p*vec2(1.,1.6))*1.6,0.),3.)*(.7+.3*sin(t*13.)); c=mix(c,vec3(1.),word(p,6.+step(.5,fract(t*.2)),.90)*smoothstep(0.,.2,abs(fract(t*.2+.5)-.5))); } }
  else if(ch==10){ float hr=floor(uPal[17].w),mi=floor(fract(uPal[17].w)*60.); vec2 q=p*vec2(5.2,3.1)+vec2(2.6,.0); float i=floor(q.x); if(i>=0.&&i<5.&&abs(q.y)<.75){ float dg=i<.5?floor(hr/10.):i<1.5?mod(hr,10.):i<2.5?-1.:i<3.5?floor(mi/10.):mod(mi,10.); vec2 g=vec2(fract(q.x)-.5,q.y); if(dg<-.5) c=vec3(1.,.25,.05)*step(length(vec2(g.x,abs(g.y)-.25)),.09); else { int s=int[10](0x77,0x12,0x5D,0x5B,0x3A,0x6B,0x6F,0x52,0x7F,0x7B)[int(dg)]; float w=.075,o=0.; vec2 e=abs(g); 
        o=max(o,float((s>>6)&1)*step(abs(g.y-.6),w)*step(e.x,.26)); o=max(o,float((s>>5)&1)*step(abs(g.x+.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>4)&1)*step(abs(g.x-.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>3)&1)*step(abs(g.y),w)*step(e.x,.26)); o=max(o,float((s>>2)&1)*step(abs(g.x+.33),w)*step(abs(g.y+.3),.24)); o=max(o,float((s>>1)&1)*step(abs(g.x-.33),w)*step(abs(g.y+.3),.24)); o=max(o,float(s&1)*step(abs(g.y+.6),w)*step(e.x,.26)); c=vec3(1.,.25,.05)*o; } } c+=vec3(.03,.01,.01); }
  else if(ch==11){ float hz=.06; c=u.y>.5+hz?mix(vec3(1.,.45,.15),vec3(.15,.12,.45),(u.y-.5)*2.):vec3(.05); if(u.y>.5+hz) c=mix(c,vec3(1.,.85,.4),smoothstep(.16,.15,length(p-vec2(0.,.16)))); if(u.y<.5+hz){ float z=.12/(.5+hz-u.y+.01),x=p.x*z; c=mix(vec3(.05,.05,.06),vec3(.9,.8,.3),step(abs(x),.03)*step(.5,fract(z*1.5+t*3.))); c=mix(c,vec3(.12,.05,.14),step(.55,abs(x))); } vec2 q=p-vec2(.03*sin(t*.9),-.20+.004*sin(t*21.)); float b=min(max(abs(q.x)-.25,abs(q.y)-.055),max(abs(q.x)-.17+max(q.y-.06,0.)*.7,abs(q.y-.10)-.055)); c=mix(c,vec3(.80,.05,.03),step(b,0.)); c=mix(c,vec3(1.,.1,.05)*1.5,step(max(abs(abs(q.x)-.18)-.05,abs(q.y-.01)-.017),0.)); c=mix(c,vec3(.02),step(max(abs(abs(q.x)-.17)-.05,abs(q.y+.075)-.03),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,.40),8.,.75)); }
  else if(ch==12){ c=mix(vec3(.03,.02,.05),vec3(.45,.22,.30),smoothstep(.0,1.,u.x+.3*sin(u.y*3.+t*.4))); float f=blob(p,vec2(.14,.06),vec2(.20,.29)); f=min(f,seg(p,vec2(.16,-.2),vec2(.22,-.5),.09)); f=min(f,max(blob(p,vec2(-.055,.05),vec2(.045,.05)),0.)); c=mix(c,vec3(.02,.01,.02),step(f,0.)*.95); c=mix(c,vec3(.95,.70,.35),step(max(abs(p.x+.22)-.055,abs(p.y+.17)-.09),0.)*(.6+.5*smoothstep(-.28,-.17,p.x))); c=mix(c,vec3(.95,.85,.7),word(p-vec2(0.,-.40),9.,.6)); }
  else if(ch==13){ c=mix(vec3(.95,.70,.05),vec3(.90,.35,.02),length(p)*1.4); c=mix(c,vec3(1.,.85,.2),.4*step(.5,fract(atan(p.y,p.x)*1.91+t*.08))); vec2 q=p-vec2(0.,-.02); float o=.03*abs(sin(t*2.2)); 
    c=mix(c,vec3(.72,.38,.12),step(max(blob(q,vec2(0.,.06+o*2.),vec2(.30,.20)),-(q.y-.06-o*2.)),0.)); c=mix(c,vec3(.25,.65,.12),step(abs(q.y-.035-o*1.4-.012*sin(q.x*40.))-.018,0.)*step(abs(q.x),.32)); c=mix(c,vec3(.98,.75,.05),step(max(abs(q.y+.005-o)-.016,abs(q.x)-.30),0.)); c=mix(c,vec3(.28,.12,.05),step(max(abs(q.y+.055-o*.5)-.035,abs(q.x)-.29),0.)); c=mix(c,vec3(.75,.42,.15),step(max(abs(q.y+.14)-.045,abs(q.x)-.28),0.)); c=mix(c,vec3(.75,.05,.03),word(p-vec2(0.,.38),10.,.85)); }
  else if(ch==14){ float n=nsl(p*.12+vec2(t*.01,0.),2.),k=sin(p.x*5.+n*14.+t)+sin(p.y*6.-n*11.+t*.7); c=.5+.5*cos(k*1.5+vec3(0.,1.6,3.2)+t*.3); c*=c; c=mix(c,vec3(1.),word(p,11.,.80)*smoothstep(.1,.3,fract(t*.1))); }
  else { vec2 q=floor(p*56.); c=vec3(.01,.01,.04)+.5*step(.992,h21(q+floor(t*.5))); vec2 g=q-vec2(floor(sin(t*.6)*8.),4.); vec2 k=floor(g/vec2(12.,10.)); vec2 e=mod(g,vec2(12.,10.)); if(abs(k.x+.5)<2.&&k.y>=0.&&k.y<2.){ float x=abs(e.x-5.),y=e.y,fr=step(.5,fract(t*1.5)); bool on=(y==3.||y==4.)&&x<6.||y==5.&&x<5.&&x!=2.||y==6.&&x<4.||y==7.&&x==3.||y==2.&&(fr>.5?x==2.:x==4.)||y==1.&&(fr>.5?x==4.:x==1.); if(on) c=k.y<.5?vec3(.3,1.,.4):vec3(1.,.4,.9); } float sx=floor(sin(t*1.1)*16.); if(q.y>-22.&&q.y<-18.&&abs(q.x-sx)<(q.y<-20.?5.:1.5)) c=vec3(.3,.8,1.); if(q.x==sx&&mod(q.y+22.-floor(t*40.),44.)<3.&&q.y>-18.) c=vec3(1.,1.,.4); c=mix(c,vec3(1.,.9,.3),word(p-vec2(0.,.42),12.,.5)); }
  return c;
}
#endif

// The share of light from all round that a surface mirrors: x times what it mirrors head on, plus y (Karis' fit of the integral over GGX).
vec2 splitSum(float r,float nv){ vec4 k=r*vec4(-1.,-.0275,-.572,.022)+vec4(1.,.0425,1.04,-.04); float a=min(k.x*k.x,exp2(-9.28*nv))*k.x+k.y; return vec2(-1.04,1.04)*a+k.zw; }
float burley(float nl,float nv,float vh,float r){ float f=.5+2.*vh*vh*r-1.,x=1.-nl,y=1.-nv; x*=x*x*x*x; y*=y*y*y*y; return (1.+f*x)*(1.+f*y)*(1.-.33*r*.5); }
void shade(){
  gPx=dFdx(vP); gPy=dFdy(vP); gUx=dFdx(vUV); gUy=dFdy(vUV); vec3 V=uCam-vP; float dist=length(V); V/=dist; vec3 Ng=cross(gPx,gPy); Ng=dot(Ng,Ng)>0.?normalize(Ng):V; if(dot(Ng,V)<0.) Ng=-Ng;
  vec3 N=dot(vN.xyz,vN.xyz)>1e-8?normalize(vN.xyz):Ng; if(dot(N,Ng)<0.) N=-N;      // where normals cancel each other out, the surface itself says which way it faces
  int id=vId&255; float par=float((vId>>8)&255)/255.; vec3 alb=vC.rgb; float rough=vC.a, metal=0., em=float((vId>>16)&255)/255.*8.*uGain, alpha=1., spec=.04, clear=0., wrap=0.; vec3 emi=alb*em; vec2 uv=vUV; vec3 wet=vec3(0.),film=vec3(0.);
  vec2 f2=max(abs(dFdx(uv)),abs(dFdy(uv)))+1e-6, fp=max(abs(dFdx(vP.xz)),abs(dFdy(vP.xz))); float fw=max(f2.x,f2.y), fg=max(fp.x,fp.y);     // pixel footprint in uv and on the ground
  float close=1.-smoothstep(.008,.05,fw); int kind=0; vec3 grain=vec3(0.,1.,0.); float strand=.5,gleam=1.;      // kind: 1 skin, 2 hair, 3 eye

#ifdef P_WALL
  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14,known=false; float open=0.,pane=0.,sh=-1.; vec3 glass=vec3(0.);
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); known=dot(N,uSun)>0.; sh=known?shadowAt(vP,Ng):0.; float bh=h11(floor(uv.x/64.)*1.7+3.),day=uPal[16].w; int st=int(par*8.+.5);
    if(fac){
      const vec4 WR[8]=vec4[8](vec4(.62,.90,2.75,.15),vec4(.74,.85,2.85,.24),vec4(1.34,.95,2.45,.07),vec4(.72,.72,2.92,.34),vec4(1.34,.62,3.04,.50),vec4(1.46,.98,3.18,.06),vec4(1.30,.72,3.02,.20),vec4(.70,.90,2.80,.20));      // half width, sill, head, depth of the reveal
      const vec2 P=vec2(3.2,3.4); vec4 w=WR[st]; vec2 id2=floor(uv/P),q=uv-id2*P-vec2(1.6,0.),lo=vec2(-w.x,w.y),up=vec2(w.x,w.z); float r=h21(id2*1.37+7.3),far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),mean=(up.x-lo.x)*(up.y-lo.y)/(P.x*P.y);
      vec2 g=q+d.xy/d.z*w.w*near; open=inside(q,lo,up,f2); pane=open*inside(g,lo,up,f2); open=mix(open,mean,far); pane=mix(pane,mean*.93,far);
      bool off=st>=3&&st<=5; float lv=max(log2(fw*2.2),0.),cs=exp2(floor(lv)); vec2 lc=floor(id2/cs); float share=off?uOffice*mix(.25,1.5,h21(vec2(floor(id2.y),floor(uv.x/64.)*3.1))):uHomes; share=clamp(share,0.,.96); float lit=mix(step(1.-share,h21(lc*2.13+.7)),share,1.-1./(cs*mix(1.,2.,fract(lv))));
      if(pane>.004){
        float shg=sh; if(near>0.&&sh>0.&&sl.z<0.){ vec2 s3=g+sl.xy/max(-sl.z,.04)*w.w; shg*=mix(1.,inside(s3,lo,up,vec2(.03)),near); }
        glass=windowCol(g,lo,up,r,d,N,V,shg,fw,lit,off?1.:0.,far);
        vec2 e=g; float fr=1.-inside(e,lo+.05,up-.05,f2),mid=(lo.y+up.y)*.5; vec3 fc=vec3(.42,.40,.36);
        if(st<=1||st==3||st==7){ fr=max(fr,bar(e.y,mid,.025,f2.y)); if(st==1) fr=max(fr,bar(e.x,0.,.018,f2.x)); fc=mix(vec3(.10,.09,.08),vec3(.50,.47,.40),step(.45,h11(bh*17.))); if(st==7) fc=vec3(.07,.10,.08); }
        else if(st==2){ fr=max(fr,max(bar(abs(e.x),.50,.03,f2.x),bar(e.y,1.45,.025,f2.y)*step(.50,abs(e.x)))); fc=vec3(.45,.46,.46); }
        else if(st==6){ vec2 mt=(e-lo)/vec2(.433,.46); fr=max(fr,max(pline(mt.x,.035,f2.x/.433),pline(mt.y,.035,f2.y/.46))); fc=vec3(.075,.095,.09); }
        else { fr=max(fr,max(bar(e.x,0.,.03,f2.x),st==4?bar(e.y,2.35,.03,f2.y):0.)); fc=vec3(.20,.20,.20); }
        fr=mix(fr,.16,far); vec2 tl=(h22(id2+bh*9.)-.5)*(.012+.02*step(3.,float(st)))*(1.-far); float wob=(nsl(g*vec2(.055,.04)+r,3.)-.5)*.03*near; vec3 n2=normalize(N+R3*(tl.x+wob)+vec3(0,1,0)*(tl.y+wob*.6)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,off?.20:.11);
        glass=mix(glass*mix(1.,.80,float(off)),ENV(R,mix(.14,.40,smoothstep(.03,.25,fw))),F)+uSunCol*pow(max(dot(R,uSun),0.),mix(900.,120.,far))*shg*mix(7.,1.2,far);
        glass=mix(glass,fc*(ambient(N,vP.y)*.8+uSunCol*max(dot(N,uSun),0.)*shg),fr);
        if((st==0||st==2||st==7)&&fract(r*13.7)<.17&&near>0.){ float ac=inside(q,vec2(-.33,lo.y-.02),vec2(.33,lo.y+.40),f2)*near; vec3 k=vec3(.42,.41,.37)*(.75+.25*smoothstep(.2,.5,abs(fract(q.y/.05)-.5)))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh); glass=mix(glass,k,ac); }      // a window air conditioner
      }
      float jam=clamp(open-pane,0.,1.),dress=0.; brick=st==0||st==2||st==6||st==7; stone=!brick; vec3 trim=mix(vec3(.50,.46,.38),vec3(.32,.20,.15),step(.6,h11(bh*7.)));
      if(st==2) alb=mix(alb,vec3(.50),.25);
      if(st==0||st==1||st==7||st==6){ float sill=inside(q,vec2(lo.x-.10,lo.y-.14),vec2(up.x+.10,lo.y),f2),lin=st==1?0.:inside(q,vec2(lo.x-.13,up.y),vec2(up.x+.13,up.y+.22),f2); dress=max(sill,lin); if(st==7) dress=max(dress,(inside(q,vec2(lo.x-.14,lo.y),vec2(up.x+.14,up.y),f2)-open)); if(st==1) trim=alb*1.08; if(st==6) trim=vec3(.34,.32,.29); dress=mix(dress,.07,far); }
      if(st==7||st==1){ float bd=pline((uv.y+.35)/(3.4*4.),.018,f2.y/13.6); dress=max(dress,bd); }
      if(st==3){ float rib=inside(vec2(abs(q.x),0.),vec2(1.12,-1.),vec2(1.7,1.),vec2(f2.x,.1)),sp=(1.-step(1.12,abs(q.x))); alb*=mix(mix(1.,.62,sp*(1.-far)),.85,far); N=normalize(N+R3*(.5*bar(q.x,-1.12,.05,f2.x)-.5*bar(q.x,1.12,.05,f2.x))*(1.-far)); dress=0.; }
      if(st==4){ float jt=max(pline(uv.x/3.2,.004,f2.x/3.2),pline(uv.y/3.4,.004,f2.y/3.4)); alb*=1.-.4*jt; }
      if(st==5){ float jt=max(pline(uv.x/1.6,.008,f2.x/1.6),max(bar(q.y,.86,.02,f2.y),bar(q.y,3.30,.02,f2.y))); alb*=1.-.55*mix(jt,.05,far); stone=false; rough=.35; metal=.15; }
      if((!off||st==4)&&far<1.&&q.y<lo.y){ float str=textureLod(uNoise,vec2(q.x*.9+r*3.,uv.y*.05),log2(max(fw,1e-5))+7.9).r; alb*=1.-.20*smoothstep(.45,.75,str)*step(abs(q.x),w.x+.1)*smoothstep(lo.y,lo.y-.7,q.y)*step(q.y,lo.y)*(1.-far); }      // rain streaks under the sills
      alb=mix(alb,trim,dress); if(dress>.5) brick=stone=false,alb*=.8+.35*textureLod(uNoise,uv*.23,log2(max(fw,1e-5))+6.3).r;
      if(jam>.01){ vec3 jn=g.x>up.x?-R3:g.x<lo.x?R3:g.y>up.y?vec3(0,-1,0):vec3(0,1,0); alb=mix(alb,(g.y<lo.y?trim:alb*.85),jam/max(1.-pane,.02)); N=normalize(mix(N,jn,jam)); brick=stone=false; }
    } else {                                       // curtain wall: mullions every 1.6 m, a spandrel band at every 3.9 m floor
      const vec3 TN[6]=vec3[6](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30)); vec3 tn=TN[clamp(st,0,5)]; const vec2 P=vec2(1.6,3.9); vec2 id2=floor(uv/P),q=uv-id2*P; float far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),ofw=smoothstep(.35,.9,f2.y/P.y);
      float sp=mix(1.-above(.98,q.y,f2.y),.25,ofw),mu=max(pline(uv.x/P.x,.026,f2.x/P.x),max(bar(q.y,.98,.035,f2.y),bar(q.y,.03,.03,f2.y)+bar(q.y,3.9,.03,f2.y))); if(ofw>0.) mu=mix(mu,.08,ofw);
      float fh=h21(vec2(id2.y,floor(uv.x/64.)*7.7)),lv=max(log2(fw*3.4),0.),cs=exp2(floor(lv)); vec2 room=vec2(floor(id2.x/3.),id2.y),lc=floor(room/cs); float share=clamp(uOffice*mix(.15,1.7,fh),0.,.97),lit=mix(step(1.-share,h21(lc*2.13+4.1)),share,1.-1./(cs*mix(1.,2.,fract(lv)))),r=h21(room+bh*31.); vec3 b=mix(vec3(1.,.90,.72),vec3(.84,.96,1.),step(.5,fract(r*7.+bh)));
      vec3 in_=mix(vec3(.030,.034,.040)*day,b*uGain*.40*glint(),lit); if(near>0.&&hi){ vec3 rc=roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit,1.); float bl=step(.45,fract(r*17.)),bd=bl*above(3.6-2.2*fract(r*41.),q.y,fw); in_=mix(in_,rc,near); in_=mix(in_,vec3(.55)*(ambient(N,vP.y)*.3+b*lit*uGain*.2),bd*near); }
      in_*=mix(vec3(.9),tn*3.2,.6); in_=mix(in_,tn*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)*.55,sp);
      vec2 tl=(h22(id2+bh*5.)-.5)*.016*(1.-far); vec2 pq=(q/P-.5)*vec2(1.,.6); vec3 n2=normalize(N+R3*(tl.x+pq.x*.010*(1.-far))+vec3(0,1,0)*(tl.y+pq.y*.010*(1.-far))),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,st==2?.42:st==3?.16:.30); vec3 rt=mix(vec3(1.),tn/max(max(tn.r,tn.g),tn.b),.45);
      glass=mix(in_,ENV(R,mix(.10,.35,smoothstep(.03,.25,fw)))*rt,F)+uSunCol*rt*pow(max(dot(R,uSun),0.),mix(1200.,160.,far))*sh*mix(9.,1.6,far); pane=1.-clamp(mu,0.,1.); alb=st==1?vec3(.17,.12,.07):st==3?vec3(.05):vec3(.36,.37,.38); metal=.5; rough=.4; open=1.;
    }
  }
  if(lid){ float g=texture(uNoise,vP.xz*.9).b,l=ns(vP.xz*.031); alb=mix(vec3(.17,.155,.14),vec3(.26,.245,.22),h21(floor(vP.xz/30.)))*(.6+.5*l)*(.8+.4*g); rough=.95; }      // the flat top of a box whose walls are one of these
  gSize=log2(max(fw,1e-5))+8.4;
  if(pane<.996&&brick){                            // running bond, sooty and uneven
    vec2 sz=vec2(.215,.075), b=uv/sz, fb=f2/sz; float rowf=floor(b.y); b.x+=.5*mod(rowf,2.); vec2 c=vec2(floor(b.x),rowf); float far=smoothstep(.25,.9,fb.y);
    float m=max(pline(b.y,.075,fb.y),pline(b.x,.028,fb.x)); float v=mix(h21(c),.5,far),v2=mix(h21(c+9.),.5,far);
    alb=desat(alb,.80); vec3 bc=alb*(.70+.52*v)*mix(vec3(1.06,.96,.92),vec3(.92,1.02,1.06),v2); bc*=mix(1.,.55,step(.95,v2)*(1.-far)); vec3 mort=mix(vec3(.21,.195,.18),alb,.25);
    alb=mix(bc,mort,m); float soot=nb(uv*vec2(.35,.035),-2.), blot=nb(uv*.09,-3.5); alb*=.80+.40*blot; alb*=mix(1.,.80,smoothstep(.48,.78,soot)); alb=mix(alb,alb*vec3(1.12,1.08,1.04)+.012,smoothstep(.62,.8,nb(uv*vec2(.22,.11)+.4,-2.7))*.6);
    rough=.92; vec4 gt=gr(uv/.5+v*.37,G_BRICK); alb*=mix(1.,gt.a,.55*(1.-m)); rough=mix(rough,gt.b,1.-m); if(hi&&fb.y<.8){ if(fw<.010) N=onto(N,gt.rg*(.8*(1.-m)*(1.-smoothstep(.002,.010,fw)))); N=bump(N,v*.25*(1.-m)-m,.0032*(1.-far)); }
  } else if(pane<.996&&stone){                     // cut stone; param = block size
    vec2 bs=fac?vec2(1.6,.85):mix(vec2(.9,.45),vec2(2.4,1.0),par); vec2 b=uv/bs; b.x+=.5*mod(floor(b.y),2.); float fs=smoothstep(.4,1.2,fw/bs.y),j=max(pline(b.x,.007/bs.x,f2.x/bs.x),pline(b.y,.007/bs.y,f2.y/bs.y)); float g=texture(uNoise,uv*1.1).b,l=nb(uv*.13,-2.9); alb*=(.74+.20*mix(h21(floor(b)),.5,fs))*(.72+.35*l+.18*g); alb*=1.-.45*j; alb*=mix(1.,.83,smoothstep(.5,.8,nb(uv*vec2(.5,.05)+.2,-1.5))); vec4 gt=gr(uv,G_STONE); alb*=mix(1.,gt.a,.55); rough=gt.b+.05; if(hi){ if(fw<.014) N=onto(N,gt.rg*(.9*(1.-j)*(1.-smoothstep(.003,.014,fw)))); N=bump(N,g*.3*close-j,.003); }
  } else if(id==4){                                // apartment glass with a room behind it, set in a modelled frame
    vec2 cid=floor(uv/vec2(3.1,3.3)),lq=vec2(uv.x-cid.x*3.1-1.55,uv.y-cid.y*3.3); float r=h21(cid*1.7+floor(vP.xz*.05)); vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); sh=shadowAt(vP,N); float share=mix(uHomes,uOffice*.6,step(.8,h21(floor(vP.xz*.02)))),far=smoothstep(.5,1.6,fw),lit=mix(step(1.-share,fract(r*7.13)),share,far);
    vec3 inn=windowCol(vec2(lq.x*1.05,lq.y),vec2(-.72,.9),vec2(.72,2.7),r,vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),N,V,sh,fw,lit,0.,far);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05*(1.-smoothstep(.05,.3,fw)); vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.14);
    vec3 c=inn*.90*(1.-F)+ENV(R,mix(.05,.4,smoothstep(.03,.25,fw)))*F; c=mix(c,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),ns(uv*vec2(.21,.33))*.025)+uSunCol*pow(max(dot(R,uSun),0.),900.)*sh*6.; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.25,0.,dl,sl); oC=vec4(fogged(c+dl*.04+sl*.5,vP),0.); return;
  }
#endif

#ifdef P_GROUND
  gSize=log2(max(fg,1e-5))+8.4;
  if(id==2||id==19){                               // asphalt, and paint worn into it
    vec2 p=vP.xz; float g=texture(uNoise,p*1.7).b, l=nb(p*.045,-4.5), q=nb(p*.23+.4,-2.1); vec4 w1=texture(uWear,p/12.); vec3 a; float ck=0.,seal=0.,oil=0.; bool block=abs(p.x)<88.&&abs(p.y)<6.&&vP.y<3.;
    if(block){                                     // the skate block keeps its own well-worn street
      vec4 w2=texture(uWear,mat2(.8,.6,-.6,.8)*p/17.+.37); a=vec3(.097,.095,.092)*(.72+.38*l+.24*q)*(.72+.56*g); a+=.05*smoothstep(.80,.95,g)*close;                     // aggregate showing through
      float ln=abs(abs(p.y)-2.); a*=1.+.10*smoothstep(.45,.15,abs(ln-.78)); a*=1.-.24*smoothstep(.55,.05,ln+(q-.5)*.5)*smoothstep(.25,.7,nb(vec2(p.x*.05,3.7),-4.3)); a*=1.-.42*smoothstep(4.9,6.,abs(p.y)+(q-.5)*.8);      // wheel tracks, drip line, gutter grime
      vec2 cs=vec2(11.,5.2),pc=floor((p+vec2(3.,.8))/cs),pf=(fract((p+vec2(3.,.8))/cs)-.5)*cs; float hp=h21(pc); if(hp>.60){ vec2 hs=vec2(.6+4.*h21(pc+3.),.45+1.6*h21(pc+5.)); vec2 e=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e.x,e.y)+(q-.5)*.05; float in_=smoothstep(.012+fg,-.012,bd); a=mix(a,mix(vec3(.066,.066,.068),vec3(.150,.144,.135),step(.86,hp))*(.7+.35*l+.6*(g-.5)),in_*.9); seal=smoothstep(.034+fg,.02,abs(bd)); w1*=1.-in_; w2*=1.-in_*.8; }  // utility cuts
      float al=w1.b*smoothstep(.60,.72,nb(p*.052+.23,-4.3)); ck=max(max(w1.r*smoothstep(.36,.50,l),w2.r*smoothstep(.56,.68,nb(p*.031+.6,-5.0))),al); seal=max(seal,max(w1.g*smoothstep(.40,.46,nb(p*.027+.1,-5.2)),smoothstep(.030+fg,.012,abs(p.y+.10*(nb(p*.05,-4.3)-.5)-.42)))); a*=1.-.30*smoothstep(.62,.72,nb(p*.052+.23,-4.3)); oil=max(smoothstep(.70,.82,nb(p*.13+.7,-2.9)),w2.a);
    } else {                                       // the rest of the city: lanes worn along the grid, blocks resurfaced at different times, the odd trench
      bool isl=p.x>-478.&&p.x<1908.&&vP.y<2.; float ax=mod(p.x+528.,176.)-88.,sz=mod(p.y+38.,76.)-38.; bool av=isl&&abs(ax)<13.; float s=av?p.y:p.x,t=av?ax:sz,e=isl?(av?abs(ax)-8.:abs(sz)-6.):-9.; if(isl&&e>4.) t=p.x*.96-p.y*.19,s=p.y,e=-9.; vec2 blk=isl?floor(vec2((p.x+(av?528.:440.))/176.,(p.y+38.)/(av?152.:76.))):floor(p/90.); float age=h21(blk+(av?31.:0.)),big=nb(p*.0063+.2,-7.3),mid=nb(p*.017+.7,-5.9);
      a=mix(vec3(.040,.041,.044),vec3(.063,.062,.061),age*.7+.3*big)*(.82+.24*mid+.14*l+.10*q)*(.76+.48*g); a+=.028*smoothstep(.80,.95,g)*close*age;
      float ln=isl||vP.y>3.?(av?abs(fract(t/3.5+.5)-.5)*3.5:abs(abs(t)-1.8)):9.; a*=1.+.09*smoothstep(.50,.10,abs(ln-.78)); a*=1.-.20*smoothstep(.60,.05,ln+(q-.5)*.6)*smoothstep(.30,.75,nb(vec2(s*.031,floor(t/3.5+.5)*.13+.3),-5.0));      // polished wheel tracks, a darker drip line between them
      a*=1.-.38*smoothstep(-1.3,.1,e+(q-.5)*1.2)*step(e,3.);
      vec2 cs=vec2(37.,3.3),k=vec2(s+11.*h11(floor(t/cs.y)+3.),t)/cs,pc=floor(k),pf=(k-pc-.5)*cs; float hp=h21(pc+blk*3.); if(hp>.80&&isl){ vec2 hs=vec2(1.2+15.*h21(pc+3.)*h21(pc+4.),.30+1.0*h21(pc+5.)); vec2 e2=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e2.x,e2.y)+(q-.5)*.10+(l-.5)*.2,in_=smoothstep(.03+fg,-.03,bd),nw=h21(pc+9.); a=mix(a,mix(vec3(.052,.053,.056),vec3(.104,.102,.098),nw)*(.75+.35*l+.5*(g-.5)),in_*.75); seal=.6*smoothstep(.05+fg,.02,abs(bd))*(1.-smoothstep(.05,.3,fg)); w1*=1.-in_; }
      if(max(w1.r,max(w1.g,w1.b))>.008){ float m1=smoothstep(.54,.70,nb(p*.0137+.4,-6.2))*age; ck=max(w1.r*m1,w1.b*smoothstep(.70,.78,nb(p*.0191+.23,-5.7))*step(.4,age)*.8); seal=max(seal,w1.g*smoothstep(.55,.62,nb(p*.0113+.1,-6.5))*.8); }
      if(isl&&h21(floor(p/7.)+3.)>.9875){ vec2 mc=fract(p/7.)*7.-3.5-2.*(h22(floor(p/7.))-.5),mk=abs(fract(mc/.075)-.5); float mr=length(mc),st=mix(smoothstep(.34,.24,max(mk.x,mk.y)),.4,smoothstep(.015,.05,fg)); a=mix(a,mix(vec3(.026,.025,.024),vec3(.085,.080,.074),mr>.345?smoothstep(.006+fg,.0,abs(mr-.352))*-.8+.8:st),smoothstep(.41+fg,.40,mr)); }      // cast iron covers: a waffle of studs in a ring
      vec2 r2=mat2(.8,.6,-.6,.8)*p; oil=max(smoothstep(.60,.74,nb(r2*.057+.7,-4.1)*.55+nb(p*.0127+.2,-6.3)*.45),0.)*.7; float dr=smoothstep(.55,.70,nb(p*.0091+.5,-6.8)); if(dr>0.) oil=max(oil,textureLod(uWear,r2/23.+.2,gSize-1.9).a*dr*.7);
    }
    a*=1.-.80*ck; a=mix(a,vec3(.020,.020,.022),seal*.88); a*=1.-.36*oil; rough=.94-.20*oil-.14*seal;
    if(id==19){ float w=smoothstep(.26,.50,texture(uNoise,p*.9+.3).r*.6+nb(p*.17,-2.6)*.55); w*=1.-.85*ck; a=mix(a,desat(alb,.82)*(.55+.30*q+.16*g),mix(w*.90,.72,smoothstep(.05,.3,fg))); rough=.75; }
    vec4 gt=gr(p/.9,G_ASPHALT); float gk=(1.-seal)*(1.-.6*oil); a*=mix(1.,gt.a,.45*gk); rough+=(gt.b-.84)*gk; alb=a; if(vP.y<3.&&p.y>-7.) wet=puddle(p); film=pools(p); if(hi&&fg<.016) N=normalize(N-vec3(gt.r,0.,gt.g)*(.75*gk*(id==19?.5:1.)*(1.-smoothstep(.003,.016,fg))));
  } else if(id==3){                                // sidewalk flags with joints, gum, stains and the odd hairline crack
    vec2 p=vP.xz; vec2 c=p/1.52; float j=max(pline(c.x,.0065,fp.x/1.52),pline(c.y,.0065,fp.y/1.52)),ff=smoothstep(.4,1.1,fg/1.52); vec2 ci=floor(c); float t=mix(h21(ci),.5,ff);
    float g=texture(uNoise,p*1.3).b,l=nb(p*.07,-3.8),q=nb(p*.31,-1.7); alb*=(.60+.20*t)*(.68+.36*l+.24*q)*(.84+.32*g)*mix(vec3(1.02,1.,.96),vec3(.96,1.,1.04),mix(h21(ci+2.),.5,ff));
    vec2 gc=p*2.3; vec2 gi=floor(gc); vec2 go=h22(gi); float gz=h21(gi+4.),gum=smoothstep(.30,.75,nb(p*.043+.6,-4.5))*step(.74,gz)*smoothstep(.02+fg*2.,-.01,length((fract(gc)-.15-.7*go)*vec2(1.,.8+.5*go.x))-.045-.3*(gz-.74)); alb=mix(alb,vec3(.055),gum*.7);
    float ck=texture(uWear,p/9.+h22(ci)).r*step(.78,h21(ci+6.))*(1.-ff); alb*=1.-.7*ck; alb*=1.-.60*j; alb*=1.-.30*smoothstep(.58,.78,nb(p*.11+.3,-3.2)); alb*=1.-.45*texture(uWear,p/10.).a;
    wet=puddle(p); film=pools(p)*vec3(1.,.55,1.); bool turn=h21(ci+11.)>.5; vec4 gt=gr((turn?p.yx:p)/1.5,G_SLAB); alb*=mix(1.,gt.a,.55); rough=gt.b+.06; if(hi&&fg<.05){ vec2 sl=(turn?gt.gr:gt.rg)*(.8*(1.-smoothstep(.003,.016,fg))); N=normalize(N-vec3(sl.x,0.,sl.y)); N=bump(N,-j,.0035*(1.-smoothstep(.01,.05,fg))); }
  } else if(id==15){                               // hexagonal plaza pavers
    vec2 p=vP.xz/.32; const vec2 s=vec2(1.,1.7320508); vec4 hc=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec4 h=vec4(p-hc.xy*s,p-(hc.zw+.5)*s); vec4 z=dot(h.xy,h.xy)<dot(h.zw,h.zw)?vec4(h.xy,hc.xy):vec4(h.zw,hc.zw+.5);
    vec2 a=abs(z.xy); float d=.5-max(dot(a,s*.5),a.x); float k=fg/.32; float j=mix(clamp((.034-d)/max(k,.02)+.5,0.,1.),.13,smoothstep(.12,.45,k)); float fd=1.-smoothstep(.2,.7,k),l=nb(vP.xz*.06,-4.1),g=texture(uNoise,vP.xz*1.4).b,q=nb(vP.xz*.27+.1,-1.9),t=mix(.5,h21(z.zw),fd);
    alb*=(.70+.30*t)*(.66+.42*l+.16*q)*(.84+.32*g)*mix(vec3(1.05,.98,.93),vec3(.95,1.,1.05),mix(.5,h21(z.zw+7.),fd)); alb*=1.-.52*j; alb*=1.-.35*smoothstep(.60,.78,nb(vP.xz*.10+.5,-3.3)); alb*=1.-.4*texture(uWear,vP.xz/11.).a; wet=puddle(vP.xz); vec4 gt=gr(vP.xz,G_STONE); alb*=mix(1.,gt.a,.5); rough=gt.b+.06; if(hi&&k<.5){ N=normalize(N-vec3(gt.r,0.,gt.g)*(.8*(1.-smoothstep(.003,.016,fg)))); N=bump(N,-j,.0045*fd); }
    film=pools(vP.xz)*vec3(1.,.55,1.);
  }
#endif

#ifdef P_RICH
  if(id==5){                                       // shop glass with a dressed interior behind it
    float lit,sh=shadowAt(vP,N); vec3 inn=interior(N,V,uv,dist,fw,sh);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05; vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)); vec3 R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.10);
    vec3 e=ENV(R,.10); float s=pow(max(dot(R,uSun),0.),900.)*sh; float dirt=ns(uv*vec2(.21,.33))*.25+smoothstep(1.0,.55,uv.y)*.5; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.2,0.,dl,sl);
    vec3 c=mix(inn*.90*(1.-F)+e*F,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),dirt*.10)+uSunCol*s*6.+sl*.6+dl*.05; oC=out_(c,0.); return;
  } else if(id==30){                               // video billboard: LED dots up close
    if(dot(vN.xyz,V)<0.){ oC=out_(vec3(.045,.047,.050)*(.7+.6*ns(vP.xz*.7+vP.y*1.3))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*shadowAt(vP,N)),0.); return; }
    vec3 Px=dFdx(vP),Py=dFdy(vP); vec2 ux=dFdx(uv),uy=dFdy(uv); float det=ux.x*uy.y-uy.x*ux.y; det=abs(det)<1e-12?1e-12:det; float su=length(Px*uy.y-Py*ux.y),sv=length(Py*ux.x-Px*uy.x),a=clamp(su/max(sv,1e-9),.1,10.); a=exp2(floor(log2(a)*4.+.5)*.25); float W=su/abs(det);
    int ch=int(par*16.+.5)&15; vec2 cell=clamp(vec2(W,W/a)/.055,vec2(1.),vec2(4e3)),u=uv; float px=max(f2.x*cell.x,f2.y*cell.y),led=1.-smoothstep(.25,.6,px); u=mix(u,(floor(u*cell)+.5)/cell,led); vec3 c=pow(max(screenCol(ch,clamp(u,0.,1.),a,h21(floor(vP.xz*.1))),0.),vec3(1.6)); vec2 e=fract(uv*cell)-.5; c*=mix(1.,smoothstep(.55,.25,length(e))*1.9,led*.85);
    vec3 R=reflect(-V,N); float sh=shadowAt(vP,N); c=c*max(em,1.2*uGain)*mix(.34,.52,uNight)+vec3(.008)*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)+ENV(R,.5)*.012; oC=out_(c,0.); return;
  } else if(id==10){                               // fountain water over a tiled floor
    vec2 p=vP.xz,c0=p-uPud[0].xy; float r=length(c0),sh=shadowAt(vP,vec3(0,1,0)); bool pool=par<.5; vec2 g=waves(p,9.)*.016; float turb=0.;
    if(pool){ float a=atan(c0.y,c0.x),sg=PI*.2,ai=(a-sg*floor(a/sg+.5)); vec2 dv=vec2(r*cos(ai)-1.8,r*sin(ai)); float rr=length(dv); vec2 er=c0/max(r,.01),et=vec2(-er.y,er.x); vec2 dd=(er*dv.x+et*dv.y)/(rr+.02);          // rings where the ten rim jets and the overflow land
      g+=dd*sin(rr*34.-uTime*11.)*exp(-rr*1.9)*.13; float r2=r-1.42; g+=er*sign(r2)*sin(abs(r2)*30.-uTime*9.)*exp(-abs(r2)*2.4)*.10; turb=smoothstep(.34,.05,rr)+smoothstep(.22,.02,abs(r2)); g+=dropRings(p,.55,1.6)*.10*smoothstep(3.2,1.8,r); }
    else { g+=c0/max(r,.01)*sin(r*26.-uTime*8.)*.09*exp(-r*.8); turb=smoothstep(.36,.10,r); }
    g*=1.-.75*smoothstep(.012,.09,fg); g+=(vec2(nsl(p*1.3+uTime*.11,1.),nsl(p*1.3-uTime*.13+.4,1.))-.5)*turb*.35; N=normalize(vec3(-g.x,1.,-g.y));
    vec3 R=reflect(-V,N); R.y=abs(R.y); float nv=max(dot(N,V),0.),F=.02+.98*pow(1.-nv,5.); bool mir=hi&&pool&&abs(vP.y-uPlane)<.12; vec3 rf=mir?mirror(g*vec2(.55,.35)):ENV(R,.05);
    float dep=pool?.30:.12; vec3 T=refract(-V,N,.75); vec2 b=p+T.xz/max(-T.y,.2)*dep; vec2 bw=b-uPud[0].xy; float bf=fg*1.3/.22; float tl=max(pline(b.x/.22,.035,bf),pline(b.y/.22,.035,bf)); float tv=h21(floor(b/.22));
    vec3 bed=mix(vec3(.20,.33,.34),vec3(.26,.40,.39),mix(tv,.5,smoothstep(.3,1.,bf)))*(1.-.35*tl); if(!pool) bed=vec3(.24,.29,.27); bed*=.72+.4*ns(b*.3);
    vec2 cu=b*2.1+vec2(uTime*.10,-uTime*.07); float c1=1.-abs(nsl(cu*.13,2.)*2.-1.),c2=1.-abs(nsl(cu*.17+.3-uTime*.013,2.)*2.-1.); float cau=pow(clamp(c1*c2*1.12,0.,1.),7.)*2.6;
    vec3 deep=bed*(vec3(.16,.21,.27)*uPal[16].w+uSunCol*sh*.52*(.62+cau))*mix(vec3(1.),vec3(.66,.90,.92),clamp(dep*2.4/max(nv,.3),0.,1.)); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.12,0.,dl,sl); deep+=bed*dl; vec3 H=normalize(V+uSun); float s=pow(max(dot(N,H),0.),700.)*sh;
    float foam=turb*smoothstep(.42,.70,nsl(p*1.1+vec2(uTime*.23,-uTime*.19),.5)); vec3 c=deep*(1.-F)+rf*F+uSunCol*s*8.+sl; c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+uSunCol*sh*.42),foam*.72); oC=out_(c,0.); return;
  } else if(id==27){                               // big water: wind waves, a sun path, foam along the shore; colour = its body, param = how rough
    vec2 p=vP.xz; float amp=.35+1.1*par+.25*uRain,sh=shadowAt(vP,vec3(0,1,0)); vec4 wv=river(p,amp); float shore=min(min(abs(p.x+478.),abs(p.x+1270.)),abs(p.x-1908.)); if(min(shore,0.)<0.) shore=0.; vec2 g=wv.xy; if(uRain>.05&&fg<.12) g+=dropRings(p,.9,1.1)*.10*uRain;
    N=normalize(vec3(-g.x,1.,-g.y)); float nv=max(dot(N,V),.001),flat_=max(V.y,.001),F=.02+.98*pow(1.-max(nv,.06),5.); F*=1./(1.+wv.z*9.); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02+wv.z*.6; R=normalize(R);
    vec3 body=alb*(uPal[8].rgb*.42+uSunCol*sh*.16*max(uSun.y,0.))*mix(.75,1.35,wv.w); vec3 c=body*(1.-F)+ENV(R,clamp(.12+wv.z*2.,0.,.6))*F;
    vec3 H=normalize(V+uSun); float a2=clamp(.0009+wv.z*1.1,.0009,.25); float ch=max(dot(N,H),1e-3),tn=(1.-ch*ch)/(ch*ch),D=exp(-tn/a2)/(PI*a2*ch*ch*ch*ch); c+=uSunCol*sh*min(D*.06,14.)*(.02+.98*pow(1.-max(dot(V,H),0.),5.))*max(uSun.y*2.,.12)/max(nv,.08);      // slopes inside the pixel widen the highlight, so the glitter path never sparkles
    float fn=nsl(p*.11+uTime*vec2(.011,-.007),0.)*.6+nsl(p*.031-uTime*vec2(.004,.006),0.)*.4,lace=1.-5.*abs(nsl(p*.19+(fn-.5)*.35+uTime*vec2(.004,-.003),0.)-.5),edge=smoothstep(7.,.2,shore+(fn-.5)*7.+sin(uTime*.6+p.y*.07)*.8),fo=edge*mix(smoothstep(.35,.95,lace),.8,smoothstep(.9,.1,shore+sin(uTime*.9+p.y*.21)*.4))*smoothstep(.02,.35,lace+edge*.5); fo=max(fo,smoothstep(.70,.80,wv.w+.12*(fn-.5))*.5*par*(1.-smoothstep(.2,1.2,fg))); c=mix(c,vec3(.62,.66,.68)*(uPal[8].rgb*.55+uSunCol*sh*.35),fo*.75);
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,clamp(.12+wv.z*2.,0.,.7),0.,dl,sl); c+=sl*.5+dl*alb*.3; oC=out_(c,F*(1.-fo)*(1.-hazeAmt(vP))*step(.5,float(hi))); return;
  } else if(id==25){                               // grass: clumps, blades close by, worn paths and fallen leaves
    vec2 p=vP.xz; float l=ns(p*.021),q=ns(p*.13+.3),g=texture(uNoise,p*1.9).b,b=ns(p*vec2(2.7,2.1)); float bl=1.-smoothstep(.006,.03,fg); alb=desat(alb,.50)*vec3(1.04,1.,.90)*(.50+.36*l+.26*q)*(.72+.56*g)*mix(vec3(.94,1.,.88),vec3(1.20,1.02,.78),smoothstep(.30,.72,ns(p*.037+.6))); alb*=mix(1.,.62+.75*b,bl); float dry=smoothstep(.62,.80,ns(p*.05+.13)+.18*(q-.5)); alb=mix(alb,vec3(.170,.135,.085)*(.7+.6*q),dry*.60);
    vec2 lp=p*3.1,li=floor(lp),lo=h22(li+5.),lv=(fract(lp)-.25-.5*lo)*mat2(cos(lo.x*6.),sin(lo.x*6.),-sin(lo.x*6.),cos(lo.x*6.)); float lf=step(.72,h21(li+1.)+.30*(ns(p*.06)-.5))*smoothstep(.17+fg*3.,.14,length(lv*vec2(1.,1.8)))*(1.-smoothstep(.05,.2,fg)); alb=mix(alb,mix(vec3(.36,.20,.03),vec3(.30,.09,.02),h21(li+9.)),lf*.9); rough=.92; wrap=.25; if(hi) N=bump(N,(b+g)*bl*.5+q*.5,.02*bl+.004); alb*=mix(1.,mix(.72,.88,uNight),uWet)*(1.+.8*uNight);
  } else if(id==26){                               // rock: weathered beds that tilt a little, broken by joints, with stains running down and lichen on the ledges
    vec3 an=pow(abs(N),vec3(6.)); an/=an.x+an.y+an.z; vec2 h=vec2(ns(vP.xz*.013),ns(vP.zy*.017+.4))-.5; float bed=vP.y+dot(vP.xz,vec2(.07,-.05))+h.x*3.5+h.y*1.5,along=vP.x*.75-vP.z*.66,b1=floor(bed/1.35+.35*h.y),s1=h11(b1*1.7+3.),fy=fract(bed/1.35+.35*h.y);
    float g=an.x*texture(uNoise,vP.zy*.75).b+an.y*texture(uNoise,vP.xz*.75).b+an.z*texture(uNoise,vP.xy*.75).b,m=an.x*ns(vP.zy*vec2(.11,.17))+an.y*ns(vP.xz*.12)+an.z*ns(vP.xy*vec2(.11,.17)),f=an.x*ns(vP.zy*vec2(.62,.85)+.3)+an.y*ns(vP.xz*.66+.3)+an.z*ns(vP.xy*vec2(.62,.85)+.3); float wd=2.2+3.*h11(b1+9.),jx=along/wd+s1*7.+(m-.5)*.5,jt=smoothstep(.030+fg*.3,.0,abs(fract(jx)-.5)*step(.35,h21(vec2(floor(jx+.5),b1)))+.0)*(1.-an.y),lb=smoothstep(.10,.0,min(fy,1.-fy)*1.35)*(1.-an.y),blk=h21(vec2(floor(jx+.5),b1+5.));
    alb=desat(alb,.75)*(.62+.42*m+.34*f)*(.78+.44*g)*mix(.86,1.12,blk*.7+.3*s1)*mix(vec3(1.04,.99,.94),vec3(.96,1.,1.04),s1); alb*=1.-.50*jt; alb*=1.-.22*lb; float run=ns(vec2(along*.42,vP.y*.021)); alb*=mix(1.,.66,smoothstep(.52,.78,run)*(1.-an.y)); alb=mix(alb,vec3(.17,.17,.115)*(.6+.8*g),smoothstep(.50,.74,f*.45+m*.35+.32*(N.y-.25))*.55); alb=mix(alb,vec3(.16,.135,.095)*(.6+.8*f),smoothstep(.70,.95,N.y)*.55); alb*=mix(1.,.6,uWet); rough=mix(.90,.45,uWet*.8);
    if(hi) N=bump(N,(m*1.3+f*.9+g*.25+blk*.5)*(1.-smoothstep(.12,.9,fg))-jt*.5-lb*.45,.085*(1.-smoothstep(.15,1.2,fg)));
  }
#endif

#ifdef P_CUT
  if(id==6){                                       // printed signage
    vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); alpha=t.a; if(alpha<.35) discard; alb=desat(t.rgb,.90)*vC.rgb*.90; emi=alb*em; alb*=.80+.3*ns(vP.xz*.4+vP.y*.3); if(par>.5) alpha=1.; if(rough<.68&&dot(vN.xyz,V)<0.){ alb=vec3(.115,.118,.122)*(.7+.6*ns(vP.xz*.9+vP.y*1.7)); emi=vec3(0.); } rough=.55;      // from behind: plain sheet metal; cloth (rough) shows through
  } else if(id==12){                               // foliage: cards cut out by a picture of twigs, lit as one soft crown
    vec2 dx=dFdx(uv),dy=dFdy(uv); float lay=leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7)); vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),lay),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); if(alpha<.02) discard;
    float sh=t.r*1.35+.10,hue=t.g-.5; alb=desat(alb,.86)*mix(vec3(1.),vec3(1.22,.96,.62),hue)*sh*(.60+.62*t.b); N=normalize(vN.xyz+vec3(0,.25,0)+V*.6*max(1.-length(vN.xyz),0.)); wrap=.45; rough=.72; spec=.03; alb*=mix(1.,.8,uWet);
    float back=max(dot(-N,uSun),0.)*.55+pow(max(dot(-V,uSun),0.),4.)*.8; if(uSunCol.g>.002) emi+=alb*vec3(1.05,1.,.55)*uSunCol*back*shadowAt(vP+uSun*.35,uSun)*.62;      // the sun shining through
  } else if(id==33){                               // a lock of hair: many fine ones, thinning out towards the tip. par .5: short ones lying on skin
    kind=2; float x=fract(uv.x),sd=floor(uv.x),v=uv.y,e=abs(x-.5)*2.; float n=lockOf(x,v,sd),far=smoothstep(.0014,.0045,length(fwidth(vP)));
    float th=par>.3?.36+.5*smoothstep(.5,1.,abs(v-.5)*2.):.10+.62*v*v+.55*smoothstep(.55,1.,e)+.95*(1.-smoothstep(0.,.20,v)); alpha=mix(smoothstep(th-.16,th+.16,n+.10),clamp(1.32-th*1.15,0.,1.),far*.75); if(par>.3) alpha*=.8; if(alpha<.03) discard;
    strand=mix(n,.5,far*.6); alb*=.60+.80*strand; N=normalize(vN.xyz); grain=along(vec2(dFdx(uv.x),dFdx(uv.y)).xy,vec2(dFdy(uv.x),dFdy(uv.y)),N); wrap=.32; rough=.95; spec=.02; emi=vec3(0.);
  } else {                                         // chain link
    vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085; vec2 f=abs(fract(g)-.5); float d=.5-max(f.x,f.y); float k=fw/.085; alpha=mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k)); if(alpha<.06) discard; metal=.7; rough=.45;
#ifndef LOW
    if(uJit.z>0.) alpha=.30+.40*mix(1.-smoothstep(.10-k*.7,.10+k*.7,d),.36,smoothstep(.4,1.,k));      // one sample a pixel (see main): kept as often as wire covers the pixel, or the fence closes into a grey sheet some metres away
#endif
  }
#endif
#ifdef P_PANE
  {
    vec3 R=reflect(-V,N); float nv=clamp(dot(N,V),0.,1.);
    bool tinted=par>.08&&rough<.13;  // laminated windscreens and side windows
    float base=tinted?.098:.045, F=base+(1.-base)*pow(1.-nv,5.);
    float tint=tinted?min(.92,.47+par*.92):.095+par, alpha=F+(1.-F)*min(tint,1.);
    vec3 ref=tinted?bodyReflection(R,.052):ENV(R,.06);
    // Straight alpha: the blend stage applies alpha once. Reflections should
    // retain Fresnel weight even on a nearly transparent headlamp cover.
    vec3 c=mix(alb*(tinted?.17:.25)*uPal[16].w,ref,F/max(.001,alpha));
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.15,0.,dl,sl);
    float sun=dot(R,uSun);
    if(uSunCol.g>.002&&sun>.965) c+=uSunCol*pow(min(sun,1.),700.)*4.*shadowAt(vP,N);
    oC=out_(c+sl*.65,alpha); return;
  }
#endif

#ifdef P_BASE
  if(id==7){                                // metal; param = bare metal amount
    metal=par; gSize=log2(max(fw,1e-5))+8.4; float s=nb(uv*vec2(.7,3.),.5); vec4 gt=gr(uv/(par>.5?.5:.8),par>.5?G_BRUSHED:G_PAINT); gt=mix(gt,vec4(0.,0.,par>.5?.36:.40,1.),smoothstep(.006,.030,fw)); float chip=par>.5?0.:smoothstep(.52,.36,gt.a)*smoothstep(.34,.62,nb(uv*.061+vP.xz*.017,-4.)); rough=clamp(rough*(.75+.5*s)+(gt.b-(par>.5?.36:.40))*.5,.05,1.); alb*=(.82+.3*s)*mix(1.,max(gt.a,.55),.6); if(hi&&fw<.012) N=onto(N,gt.rg*((par>.5?.38:.7)*(1.-smoothstep(.002,.012,fw)))); float rust=smoothstep(.60,.86,nb(uv*vec2(.37,.21)+vP.zx*.043,-1.8)*.65+nb(uv*vec2(1.9,.55),0.)*.45)*(1.-par); rust=max(rust,chip*.8); alb=mix(desat(alb,.82)*mix(.92,1.,par),vec3(.16,.075,.035),rust*.40); rough=mix(rough,.85,rust*.5); clear=(1.-par)*.35*(1.-rust);
  } else if(id==8||id==9){                         // planks / skate-lite plywood
    if(id==8&&par>.5){ float br=ns(uv*vec2(1.7,.30)); alb*=.45+1.0*br; rough=.95; if(hi) N=bump(N,br*close,.010); }      // bark: furrows running up the trunk
    else { float w=id==8?.14:1.22; float k=floor(uv.y/w); float f=fract(uv.y/w); vec2 q=vec2(uv.x*.35+h11(k)*7.,uv.y*(id==8?3.5:1.2)); float gr=ns(q)*.7+ns(q*vec2(3.,4.))*.3;
    alb=desat(alb,.86)*(.62+.55*gr)*(id==8?.82+.3*h11(k+2.):1.); float j=pline(uv.y/w,.004/w,f2.y/w); alb*=1.-.65*j; vec4 gt=texture(uGrain,vec3(uv+h11(k)*3.,G_WOOD)); gt.rg=gt.rg*2.-1.; alb*=mix(1.,gt.a*2.,.5); rough=(id==8?.75:.55)+(gt.b-.62)*.7; if(hi){ N=onto(N,gt.rg*(.9*(1.-smoothstep(.002,.010,fw)))); N=bump(N,-j,.0016); }
    if(id==9){ float sc=smoothstep(.56,.72,texture(uNoise,uv*vec2(.12,1.9)).r); alb=mix(alb,alb*.58,sc*.5); alb*=1.-.35*smoothstep(.55,.8,ns(uv*.17+.2)); } }
  } else if(id==35){                               // clothes on a body. uv in metres; alpha: how much the cloth is gathered here; par: 0 jersey 1 denim 2 fleece 3 nylon 4 leather 5 wool 6 suit 7 twill
    float px=length(fwidth(vP)),near1=1.-smoothstep(.0004,.0018,px),near2=1.-smoothstep(.004,.016,px),fold=vN.w; int fab=int(par*16.);
    vec2 p=uv*vec2(1.,1.)+.13*floor(em*0.); float lf=max(3.6,log2(px*620.)); float a1=textureLod(uNoise,vec2(p.x*.62+p.y*.40,p.y*1.15-p.x*.30),lf).r,a2=textureLod(uNoise,vec2(p.x*.55-p.y*.46,p.y*1.05+p.x*.34)+.37,lf).g,a3=textureLod(uNoise,p*vec2(1.6,2.6)+.7,max(2.6,lf)).a;
    float r1=1.-abs(a1*2.-1.),r2=1.-abs(a2*2.-1.); r1*=r1; r2*=r2; float h=(r1*.55+r2*.45)*(.35+.65*smoothstep(.25,.75,a3))+.18*a3; float stiff=fab==4||fab==3?1.25:fab==5||fab==2?.65:fab==6?.55:1.;
    N=bump(N,h*near2,.0085*stiff*(.10+.90*fold)); alb=desat(alb,.94)*(1.-(.17*fold+.02)*(1.-smoothstep(.10,.55,h))*near2)*(.97+.06*a3); wrap=.22; rough=.93; spec=.03; emi=vec3(0.);
    float nvw=clamp(dot(N,V),0.,1.); if(fab==1){ float t=fract((p.x+p.y*.8)*520.); alb*=mix(1.,.80+.40*smoothstep(.2,.8,t)*texture(uNoise,p*60.).r*1.6,near1); alb=mix(alb,alb*1.28+vec3(.012),smoothstep(.55,.95,h)*.55); alb*=.93+.14*texture(uNoise,p*vec2(9.,1.2)).r; rough=.88; }
    else if(fab==2||fab==5){ float f=texture(uNoise,p*22.).b; if(hi) N=bump(N,f*near1,.0009); alb*=1.+(f-.5)*.35*near1; alb+=alb*.55*pow(1.-nvw,3.); rough=.97; }
    else if(fab==3){ rough=.60; spec=.04; alb*=.96+.08*h; }
    else if(fab==4){ vec4 gt=gr(p/.12,G_LEATHER); if(hi) N=onto(N,gt.rg*(.8*near1)); rough=mix(.52,gt.b,near1); spec=.045; alb*=(.82+.35*h)*mix(1.,gt.a,.8*near1); }
    else if(fab==8){ float rb=sin(p.x*70.*6.2832); N=bump(N,rb*near2,.0016); alb*=1.-.28*near2*(1.-smoothstep(-1.,.2,rb)); float kn=sin(uv.y*900.+rb*1.6); alb*=1.+.10*kn*near1; alb+=alb*.5*pow(1.-nvw,3.); rough=.97; }
    else if(fab==6){ alb*=1.+.10*near1*(fract(p.x*640.)-.5); alb+=alb*.25*pow(1.-nvw,3.); rough=.82; }
    else { vec4 gt=gr(p/.05,G_CLOTH); float k=1.-smoothstep(.00015,.0007,px); if(hi) N=onto(N,gt.rg*(.30*k)); alb*=mix(1.,gt.a+.05,.45*k); alb+=alb*.22*pow(1.-nvw,3.); }
  } else if(id==11){ float w=ns(uv*2.3); alb=desat(alb,.94)*(.88+.10*w+.08*ns(uv*7.1)); wrap=.30; rough=.95; spec=.03; float k=1.-smoothstep(.0002,.0011,length(fwidth(vP)));
    if(uIndoor>.5) alb/=1.+2.2*max(max(alb.r,max(alb.g,alb.b))-.22,0.);      // under old tubes no dye glows
    if(k>0.){ vec4 gt=gr(uv/.05,G_CLOTH); alb*=mix(1.,gt.a+.02,.75*k); if(hi){ float f=textureLod(uNoise,uv*vec2(3.1,1.7),2.).r; N=bump(onto(N,gt.rg*(.45*k)),(1.-abs(f*2.-1.))*k,mix(.0035,.0006,par)); } }           // cloth
  } else if(id==16){ emi=alb*(em+1.5*uGain);             // neon, lamps
  } else if(id==17){                               // car paint under clear coat. Some colours carry flakes, all carry dust near the sills and streaks where the rain ran down
    // The paint stays on the panel as it moves and crumples. Only the light should travel across it.
    vec3 b=vB; bool flakes=(vId>>24&1)!=0; clear=1.; rough=max(rough,.42);
    alb=desat(alb,1.02)*(.81+.034*ns(b.xz*.5+b.y*vec2(.13,.21)));
    float dust=smoothstep(.85,.22,b.y)*(.45+.55*ns(b.xy*vec2(.7,1.3)+b.z)),run=smoothstep(.50,.95,ns(vec2(b.x*2.1+b.z*1.7,b.y*.16+.3)))*smoothstep(.55,.25,abs(N.y)); dust=max(dust,run*.30)*mix(.45,1.,smoothstep(.02,.22,lum(alb))); alb=mix(alb,vec3(.13,.115,.10),dust*.28); clear=1.-dust*.44;
    if(hi&&flakes){ alb*=mix(.74,1.22,pow(clamp(dot(N,V),0.,1.),1.4)); metal=.38; rough=.38; float c0=1.-smoothstep(.0008,.0026,length(fwidth(b)));
      if(c0>0.) alb*=1.+c0*(h21(floor(b.xy*690.)+floor(b.z*690.)*7.)-.5)*.23; }
    if((vId>>25&1)!=0){                      // bent: the folds again, sharp to the pixel, scuffs where something rubbed, and a little bare metal where a fold is sharp enough to crack the paint
      vec4 f=folds(b); vec3 k=max(vK-.015,0.); float bent=smoothstep(.01,.06,vN.w),dm=min(k.x+k.y+k.z,1.); if(hi) N=bump(N,crease(f,k)*bent,.8);
      float n=ns(b.xy*.42+b.z*.31),m=ns(b.zy*1.3+b.x*.9),near=smoothstep(.10,.42,vN.w),rub=near*smoothstep(.55,.72,n*.5+m*.5+dm*.10),lines=ns(vec2(b.x*.55+b.z*.5,b.y*4.6)); rub*=smoothstep(.40,.64,lines)*.9+.1;
      vec4 e4=smoothstep(vec4(.80),vec4(.985),abs(f))*vec4(k.x+k.z*.5,k.x+k.z*.5,k.x*.6,k.y); float crack=max(max(e4.x,e4.y),max(e4.z,e4.w)); crack=smoothstep(.16,.46,crack*(.35+1.3*m)*smoothstep(.42,.60,n+dm*.12));
      vec3 mark=mix(vec3(.115,.11,.105),vec3(.05,.047,.044),smoothstep(.03,.30,lum(alb))); alb=mix(alb*mix(1.,.80,smoothstep(.05,.7,dm)),mark,rub*.62); alb=mix(alb,vec3(.20,.195,.19),crack*.75); metal=max(metal,crack*.55); clear*=1.-.80*max(rub,crack); rough=mix(rough,mix(.66,.42,crack),max(rub,crack)); }
    if(vBlood.x>.001){                        // blood on the bodywork: broad spatter, with a wetter splash where the last body was struck
      float bloodAmt=clamp(vBlood.x,0.,1.);
      float bloodSeed=fract(dot(vC.rgb,vec3(3.17,5.53,7.91)))*37.;
      vec2 bloodQ=vec2(b.x*2.9+b.z*1.7,b.y*2.6+b.z*1.2)+bloodSeed;
      float bloodN=nb(bloodQ,-1.2)*.55+nb(bloodQ*2.35+7.1,-2.4)*.45;
      float bloodBlot=smoothstep(.56-.22*bloodAmt,.77-.20*bloodAmt,bloodN);
      float bloodNear=(1.-smoothstep(.22,2.35,length(b-vBlood.yzw)))*smoothstep(.22,.65,bloodN+.24);
      float bloodDrip=smoothstep(.62,.74,nb(vec2((b.x*.8+b.z)*5.8+bloodSeed,b.y*.22+bloodSeed),-1.8))*(1.-smoothstep(.35,1.35,b.y))*smoothstep(.28,.78,bloodAmt);
      float bloodSpeck=smoothstep(.69,.76,ns(vec2(b.x*15.7+b.z*9.3,b.y*12.1+b.z*14.7)+bloodSeed))*.55;
      float bloodMix=clamp(bloodBlot*bloodAmt*.85+bloodNear*(.35+.65*bloodAmt)+bloodDrip*bloodAmt*.55+bloodSpeck*bloodAmt,0.,1.);
      vec3 bloodCol=vec3(.32,.012,.008)*(.72+.34*ns(bloodQ*4.1+bloodSeed));
      alb=mix(alb,bloodCol,bloodMix); metal=mix(metal,0.,bloodMix); rough=mix(rough,.34,bloodMix); clear=mix(clear,.68,bloodMix);
    }
  } else if(id==18||id==31){                       // skin: light goes in and comes out redder; pores, freckles and stubble up close
    kind=1; float px=length(fwidth(vP)),fine=1.-smoothstep(.0003,.0014,px); vec2 su=id==31?uv:uv*.12; vec4 t1=texture(uNoise,su*5.),t2=texture(uNoise,su*1.9+.3);
    alb=desat(alb,1.0)*(.86+.14*t2.r); alb=mix(alb,alb*vec3(1.03,.95,.93),smoothstep(.40,.74,t2.g)*.5); wrap=.36; spec=.034; emi=vec3(0.);
    if(id==31){
      float age=floor(em*0.+float((vId>>16)&15))/15.,frk=float((vId>>20)&15)/15.,m=vN.w; vec2 a=abs(uv);
      if(frk>0.){ vec2 g=uv*330.,i=floor(g); float h=h21(i),d=length(fract(g)-.5-(h22(i)-.5)*.5); alb*=1.-vec3(.22,.34,.42)*frk*step(.52,h)*(1.-smoothstep(.10,max(.36*h,.12),d))*(1.-smoothstep(.010,.036,abs(uv.y+.012)))*(1.-smoothstep(.05,.085,a.x)); }
      if(hi&&age>.12){ float y=uv.y+.0022*sin(uv.x*70.+1.)+.003*(t2.r-.5),l=0.; l+=smoothstep(.045,.052,uv.y)*(1.-smoothstep(.070,.080,uv.y))*(1.-smoothstep(.035,.055,a.x))*(1.-smoothstep(.0,.0022,abs(fract(y*118.+.10*sin(uv.x*160.))-.5)*.0085))*(.15+.75*smoothstep(.30,.62,t1.a)); vec2 c=vec2(a.x-.050,uv.y-.0145); float an=atan(c.y,c.x); l+=smoothstep(.0,.004,c.x)*(1.-smoothstep(.006,.016,length(c)))*(1.-smoothstep(.0,.22,abs(fract(an*1.55+.5)-.5)))*.8; l*=age*(.55+.6*t2.g); alb*=1.-.13*l; N=bump(N,-l*fine,.00055); }
      if(m>.02){ vec2 g=uv*1050.; g.y*=.62; vec2 i=floor(g); float h=h21(i),d=length((fract(g)-.5-(h22(i)-.5)*.6)*vec2(1.,.62)); float s=(1.-smoothstep(.12,.34,d))*step(h,.35+.65*m),k=mix(.42,s,1.-smoothstep(.00025,.0009,px)); vec3 tint=mix(vec3(.018,.015,.014),vec3(.30,.27,.23),par*par*1.4); alb=mix(alb,tint,clamp(m*(.32+.95*k),0.,.94)); rough=mix(rough,.62,m*.7); }
    } else rough=.52;
    vec4 gt=gr(su/.05,G_PORES); if(hi&&dot(fwidth(su),vec2(1.))>0.) N=onto(N,gt.rg*(.55*fine)); alb*=mix(1.,gt.a,.5*fine); rough=clamp(rough+(t1.r-.5)*.16+(gt.b-.52)*fine,.2,.9);
  } else if(id==32){                               // an eye. uv: the place on the ball seen from where it is looking, in radii
    kind=3; float r=length(uv); vec3 Ty=along(vec2(dFdx(uv.x),dFdx(uv.y)),vec2(dFdy(uv.x),dFdy(uv.y)),N),Tx=normalize(cross(Ty,N)); if(dot(dFdx(vP),Tx)*dFdx(uv.x)+dot(dFdy(vP),Tx)*dFdy(uv.x)<0.) Tx=-Tx;
    vec2 Vt=vec2(dot(V,Tx),dot(V,Ty)); const float I=.50; float w=max(fwidth(r),.004); vec2 g=uv-Vt*.085*(1.-smoothstep(.2,I,r)); float ir=length(g)/I,an=atan(g.y,g.x); float fb=texture(uNoise,vec2(an*.42,ir*.07+.2)).r*.6+texture(uNoise,vec2(an*1.1,ir*.12)).r*.4;
    alb*=1.+1.1*(1.-smoothstep(.03,.13,dot(alb,vec3(.3,.55,.15)))); vec3 iris=alb*mix(1.55,.75,smoothstep(.45,1.,ir))*(.22+.75*fb); iris=mix(iris*vec3(1.35,1.02,.70),iris,smoothstep(.36,.62,ir)); iris*=1.-.80*smoothstep(.80,1.02,ir); vec2 Lt=vec2(dot(uSun,Tx),dot(uSun,Ty)); iris*=1.+.9*max(dot(-g/(length(g)+.02),Lt),0.)*max(dot(N,uSun),0.); float pup=mix(.36,.46,uNight); iris*=smoothstep(pup-.05-w*2.,pup+.05+w*2.,ir);
    vec3 wh=mix(vec3(.37,.335,.31),vec3(.37,.235,.195),smoothstep(.62,1.05,abs(uv.x))*.55); float vein=smoothstep(.60,.72,texture(uNoise,uv*vec2(.10,.42)+.3).r); wh=mix(wh,vec3(.50,.17,.13),vein*.30*par*smoothstep(.5,.9,r));
    alb=mix(iris,wh,smoothstep(I-w-.02,I+w+.03,r))*mix(.30,1.,vN.w); gleam=vN.w; float dome=(1.-smoothstep(I-.12,I+.06,r)); N=normalize(N+(Tx*uv.x+Ty*uv.y)*.55*dome); rough=mix(.24,.10,dome); spec=.035; wrap=.25; emi=vec3(0.);
  } else if(id==34){                               // hair seen as one mass, plaits and single hairs
    kind=2; if(par<.9){ float x=uv.x,v=uv.y; strand=mix(lockOf(fract(x),v,floor(x)),.5,smoothstep(.0014,.0045,length(fwidth(vP)))*.6); alb*=.58+.8*strand; } grain=along(vec2(dFdx(uv.x),dFdx(uv.y)),vec2(dFdy(uv.x),dFdy(uv.y)),N); wrap=.32; rough=.95; spec=.02; emi=vec3(0.); gleam=vN.w*(par>.9?.35:1.);
  } else if(id==20){ float g=texture(uNoise,uv*.9).b,l=ns(uv*.07); alb*=(.6+.6*l)*(.8+.4*g); vec4 gt=gr(uv/1.1,G_ASPHALT); alb*=mix(1.,gt.a,.4); rough=gt.b; if(hi&&fw<.016) N=onto(N,gt.rg*(.6*(1.-smoothstep(.003,.016,fw))));
  } else if(id==21){ float f=fract(uv.y/.09),k=smoothstep(.045,.012,f2.y); f=sqrt(max(4.*f*(1.-f),0.)); alb*=mix(.92,.52+.48*f,k); if(hi) N=bump(N,f*k,.004); float bare=smoothstep(.5,.9,par); metal=mix(.35,.95,bare); rough=mix(.5,rough,bare); if(bare>0.) alb*=mix(1.,.82+.3*ns(uv*vec2(.7,3.)),bare);
  } else if(id==23){ rough=.72+.2*texture(uNoise,uv*.7).r; alb*=.8+.4*texture(uNoise,uv*2.).b;
  } else if(id==24){ float g=texture(uNoise,uv*9.).b; alb*=.6+.9*g; rough=.95; }
#endif

#ifdef P_DEEP
  // Below the streets. Everything here is made for a lamp close by: relief in the normal, dirt and wear in the roughness.
  float near2=1.-smoothstep(.002,.010,fw); vec4 grime=gr(uv*vec2(.43,.23),G_GRIME); float run=1.-.5*grime.a,smear=grime.b;      // run: what has run down the wall, smear: where a rag or a shoulder went
  if(id==36){                                      // glazed tile, each set a little crooked, with chipped edges and black grout
    int pt=int(par*4.+.5); vec2 sz=pt==0?vec2(.152,.076):pt==1?vec2(.108):pt==2?vec2(.025):vec2(.305); float gw=pt==2?.0011:pt==3?.0022:.0014;
    vec2 b=uv/sz,fb=f2/sz; if(pt==0) b.x+=.5*mod(floor(b.y),2.); vec2 c=floor(b),q=b-c,h=h22(c+.7),ed=min(q,1.-q)*sz; float far=smoothstep(.25,.9,max(fb.x,fb.y)),v=mix(h21(c),.5,far),edge=min(ed.x,ed.y),tight=1.-smoothstep(.0010,.0050,fw);
    float m=max(pline(b.x,gw/sz.x,fb.x),pline(b.y,gw/sz.y,fb.y)); vec4 t=gr(uv/.6,G_GLAZE),bi=gr(uv/.5,G_BRICK); float ch=texture(uNoise,uv*1.9+h*.1).r;
    float chip=pt==2?0.:step(.93,h21(c+5.))*smoothstep(.0008+fw,-.0008,edge-(ch-.56)*.050)*(1.-far)*(1.-m),bad=pt==2?0.:step(.965,h21(c+9.))*(1.-far); vec2 cr=q-.5-(h-.5)*.4; float crack=bad*smoothstep(.0011+fw,.0004,abs(cr.x*sz.x*(h.y*2.-1.)+cr.y*sz.y+(ch-.5)*.05))*(1.-m);
    float dirt=clamp(run*run*(.75+.5*ch)+.07*(1.-smoothstep(0.,.010,edge)),0.,1.); vec3 body=alb;
    alb=desat(alb*(.93+.11*v),.95+.1*h.x)*t.a*mix(1.,.84,step(.94,h.y)*(1.-far)); alb=mix(alb,alb*vec3(.52,.43,.32)+vec3(.010,.008,.005),dirt*.75);
    rough=clamp(t.b+.04*h.x+.40*dirt+.10*(smear-.45),.055,.8); rough=mix(rough,max(rough,.20),far); spec=.055;
    vec2 tilt=(h-.5)*.034*(1.-far),bev=smoothstep(vec2(gw+.0032),vec2(gw),ed)*.60*tight*(step(q,vec2(.5))*2.-1.),sl=t.rg*near2+tilt+bev;
    vec3 grout=mix(vec3(.21,.195,.17),body*.5,.15)*(.40+.75*ch)*(1.-.45*run); alb=mix(alb,grout,m); rough=mix(rough,.90,m); sl=mix(sl,bi.rg*.6*near2,m);
    float open_=max(chip,crack*.8); alb=mix(alb,mix(vec3(.42,.33,.25),vec3(.12,.10,.08),crack)*bi.a,open_); rough=mix(rough,.92,open_); sl=mix(sl,bi.rg*near2,chip); N=onto(N,sl);
  } else if(id==37){                               // poured concrete: the boards of the form, tie holes, stains, water on its way down. par: how wet and dirty
    vec4 t=gr(uv/1.5,G_CONCRETE),t2=gr(uv/.47+.3,G_CONCRETE); float big=ns(uv*.043+.2),mid=ns(uv*.17+.6),bd=pline(uv.y/.30,.006,f2.y/.30),lift=pline(uv.y/2.4,.0022,f2.y/2.4); vec2 th=(fract(uv/vec2(1.2,.9))-.5)*vec2(1.2,.9); float hole=smoothstep(.016+fw,.012,length(th));
    alb=desat(alb,.85)*mix(1.,t.a,.9)*mix(1.,t2.a,.35)*(.66+.44*big+.24*mid); alb*=1.-.16*bd; alb*=1.-.45*lift; alb*=1.-.75*hole;
    float wetk=smoothstep(.62-.42*par,.78-.36*par,mid*.55+big*.45+.18*(run-.3)),dirt=clamp(run*(.35+.9*par),0.,1.); alb=mix(alb,alb*vec3(.42,.38,.31),dirt); alb=mix(alb,vec3(.52,.50,.46),smoothstep(.62,.80,ns(uv*vec2(.55,.045)+.7))*smoothstep(.5,.7,big)*.35);      // lime that has seeped out
    alb*=mix(1.,.46,wetk); rough=mix(t.b+.05,.16+.20*t.b,wetk); spec=mix(.04,.045,wetk); N=onto(N,(t.rg*.9+t2.rg*.35)*near2*(1.-.75*wetk)+vec2(0.,.10*bd));
  } else if(id==38){                               // terrazzo: chips of marble in cement, brass strips, gum trodden black. par: how dirty
    vec4 t=gr(uv/.6,G_TERRAZZO); vec2 cell=floor(uv/1.22); float far=smoothstep(.004,.016,fw),big=ns(uv*.031),mid=ns(uv*.13+.4),cv=h21(floor(uv/.022)); float st=max(pline(uv.x/1.22,.0014,f2.x/1.22),pline(uv.y/1.22,.0014,f2.y/1.22));
    alb=desat(alb,1.)*mix(t.a,1.,far*.6)*(.86+.16*h21(cell))*(.80+.40*big); float dirt=clamp((par*.9+.15)*(smoothstep(.40,.72,mid)+.35*big),0.,1.); alb=mix(alb,alb*vec3(.50,.45,.38),dirt);
    vec2 gc=uv*2.7,gi=floor(gc),go=h22(gi); float gz=h21(gi+4.),gum=step(.84-.30*par,gz)*smoothstep(.012+fw*2.7,-.008,length((fract(gc)-.2-.6*go)*vec2(1.,.8+.5*go.x))-.028-.10*max(gz-.75,0.)); alb=mix(alb,vec3(.045,.042,.038),gum*.8);
    rough=clamp(t.b+.30*dirt-.06+.12*(smear-.5),.10,.85); float slick=smoothstep(.66-.16*par,.78-.16*par,big*.6+mid*.4); alb*=mix(1.,.62,slick); rough=mix(rough,.07,slick*.9); rough=mix(rough,.55,gum); spec=.045;
    N=onto(N,t.rg*near2*(1.-slick)); alb=mix(alb,vec3(.42,.30,.13),st*.8); metal=st*.8; rough=mix(rough,.32,st);
    if(uIndoor>.5&&uNPud>0&&Ng.y>.6){ vec3 w=laid(vP); if(w.x>.004){ alb*=mix(1.,.50,w.x)*mix(1.,.66,w.y*(.5+.5*w.z)); rough=mix(mix(rough,.24,w.x*.8),.045,w.y); spec=mix(spec,.055,w.y); metal*=1.-w.y; vec2 g=(vec2(nsl(vP.xz*.83+uTime*.013,1.),nsl(vP.zx*.83-uTime*.011+.4,1.))-.5)*.022; N=normalize(mix(N,vec3(-g.x,1.,-g.y),max(w.y,w.x*.5))); } }      // what has leaked through the vault lies in the hollows
  } else if(id==39){                               // steel: painted over and over, going to rust, or brushed bare
    vec4 pa=gr(uv/.8,G_PAINT),br=gr(uv/.5,G_BRUSHED),ru=gr(uv/.8+.4,G_RUST); float n=ns(uv*.31+.1)*.6+ns(uv*vec2(1.3,.4)+.5)*.4,bare=smoothstep(.55,.95,par),old=clamp(1.-abs(par-.5)*2.,0.,1.); float off=smoothstep(.62,.36,pa.a),rust=clamp(smoothstep(.74-.50*old,.86-.40*old,n+.10*(run-.3)+.20*off)+off*(.35+.65*old),0.,1.)*(1.-bare*.85);
    vec3 paint=alb*pa.a*mix(1.,.72,run*.8),steel=mix(vec3(.50,.49,.47),alb,.55)*br.a,rc=mix(vec3(.045,.021,.012),vec3(.185,.076,.028),clamp(ru.a*.9-.45+.5*n,0.,1.)); metal=bare*(1.-rust); alb=mix(paint,steel,bare); alb=mix(alb,rc,rust); alb=mix(alb,alb*.6,run*.3*bare);
    rough=mix(clamp(pa.b+.18*run+.1*(smear-.5),.15,.9),clamp(br.b+.18*run*run+.08*(smear-.5),.16,.8),bare); rough=mix(rough,ru.b,rust); N=onto(N,mix(mix(pa.rg,br.rg,bare),ru.rg*.9,rust)*near2);
  } else if(id==40){                               // the dead: skin gone grey and blotched, and where it has come open, wet meat. par: how much of it is open
    vec4 t=gr(uv/.05,G_PORES),me=gr(uv/.16,G_FLESH); float px=length(fwidth(vP)),fine=1.-smoothstep(.0004,.0020,px),n=ns(uv*1.7+.3),n2=ns(uv*5.3+.1),blo=ns(uv*.71+.6); float gash=smoothstep(.0,.10,par*1.25-.08-(n*.55+n2*.45)),rim=smoothstep(-.12,.0,par*1.25-.08-(n*.55+n2*.45))*(1.-gash);
    float vein=smoothstep(.055,.0,abs(ns(uv*2.3+.9)-.5))*smoothstep(.42,.60,blo); alb=desat(alb,.92)*(.72+.55*n)*mix(1.,t.a,.8*fine); alb=mix(alb,alb*vec3(.62,.60,.74),smoothstep(.52,.72,blo)*.8); alb=mix(alb,alb*vec3(.45,.50,.62),vein*.7); alb=mix(alb,vec3(.16,.035,.028),rim*.75);
    vec3 meat=mix(vec3(.13,.010,.009),vec3(.34,.17,.09),smoothstep(1.05,1.6,me.a)*.8)*(.45+.75*me.a); alb=mix(alb,meat,gash); rough=mix(clamp(t.b-.08+.2*(n2-.5),.24,.8),me.b*.8+.03,gash); rough=mix(rough,.22,rim*.7); spec=.038; wrap=.30; kind=gash>.5?0:1;
    N=onto(N,mix(t.rg*.7*fine,me.rg*1.1*(1.-smoothstep(.0008,.005,px)),gash));
  } else {                                         // blood: a dark lacquer while it is fresh, going brown and dull from the thin places inwards
    vec4 me=gr(uv/.4,G_FLESH); float n=ns(uv*2.1),n2=ns(uv*7.3+.4),fresh=smoothstep(.0,.30,par*1.3-.55*n2-.10+.25*vN.w),clot=smoothstep(.50,.72,n); alb=mix(alb*vec3(.40,.60,.65)+vec3(.018,.009,.005),alb*mix(vec3(1.),vec3(.42,.38,.40),clot),fresh)*mix(.8,1.25,n2);
    rough=mix(.70+.2*n2,mix(.045,.20,clot),fresh); spec=mix(.035,.05,fresh); N=onto(N,me.rg*(mix(.35,.16,fresh)+.45*clot*fresh)*near2); emi=vec3(0.);
  }
#endif

#if defined(P_CUT)&&!defined(LOW)
  if(uJit.z>0.&&alpha<.30+.40*ign(gl_FragCoord.xy,uJit.z)) discard;      // one sample a pixel: the edge of a leaf comes together over several pictures
#endif
  // ---- lighting
  float damp=max(min(wet.x,1.),film.x), mw=0.;
  if(damp>0.){ alb*=mix(1.,.46,damp); alb=desat(alb,1.+.25*damp); rough=mix(rough,mix(.38,.27,film.x),damp*.85); spec=mix(spec,.05,damp); N=normalize(mix(N,vec3(0.,1.,0.),damp*.6+.35*film.y)); }
#if defined(P_BASE)||defined(P_WALL)
  if(uWet>0.){ float k=uWet*smoothstep(.1,.7,Ng.y+.12); alb*=1.-.35*k; rough=mix(rough,min(rough,.42),k); }
#endif
  if(!(dot(N,N)>.5)) N=Ng; { vec3 u=dFdx(N),v=dFdy(N); float a=rough*rough; rough=sqrt(sqrt(min(a*a+min(.35*(dot(u,u)+dot(v,v)),.16)*(1.-.85*film.x),1.))); }      // normals that turn within a pixel widen the highlight instead of making it sparkle
  gF0=mix(vec3(spec),alb,metal);
#ifdef P_WALL
  if(pane>=.999){                                  // nothing but glass in this pixel: what lies behind it is reckoned already, only the shine of the lamps is missing
    vec3 ld=vec3(0.),ls=ld; lamps(vP,N,V,rough,wrap,ld,ls); if(!hi&&uIndoor>.5) emi=min(emi,vec3(2.)); oC=out_(glass+ls*.5+emi,0.);
#ifndef LOW
    gN=N; gS=(.04+.96*pow(1.-clamp(dot(N,V),.03,1.),5.))*(1.-hazeAmt(vP)); gR=.06;
#endif
    return;
  }
#else
  const bool known=false; const float sh=0.;
#endif
  float ndl=dot(N,uSun),sn=ndl>-wrap&&uSunCol.g>.002?known?sh:shadowAt(vP,Ng):0.,dif=max((ndl+wrap)/(1.+wrap),0.)*(id==35?sn*smoothstep(0.,.45,ndl):sn); vec3 ld=uPal[17].rgb*(lampGlow(vP)*(.6+.4*N.y)),ls=vec3(0.); gFilm=Ng.y>.6?film.x:0.;
#ifdef P_BASE
  gCoat=clear;
#endif
  lamps(vP,N,V,rough,wrap,ld,ls); gFilm=0.; if(uIndoor>.5) ld/=1.+.7*max(lum(ld)-.6,0.); vec3 amb=ambient(N,vP.y); vec3 dif3=vec3(dif); if(kind==1){ const vec3 w3=vec3(.36,.24,.18); dif3=max((ndl+w3)/(1.+w3),0.)*mix(sn,1.,.10); amb=mix(amb,ambient(normalize(N+vec3(0.,.8,0.)),vP.y)*vec3(1.05,.99,.95),.5); } if(kind==3) dif3*=.66;
  vec3 F0=mix(vec3(spec),alb,metal),dcol=alb*(1.-metal);
  vec3 H=normalize(V+uSun); float a=max(rough*rough,.012),nh=max(dot(N,H),0.),vh=clamp(dot(V,H),0.,1.),nv=clamp(dot(N,V),.03,1.),nl=max(ndl,0.),a2=a*a; vec2 ab=splitSum(rough,nv); vec3 ec=1.+F0*(1./max(ab.x+ab.y,.05)-1.),own=F0*ab.x+ab.y;      // own: what the surface mirrors of light from all round. ec: light that bounces more than once between its facets
  vec3 c=dcol*(1.-own)*(uSunCol*dif3*burley(nl,nv,vh,rough)+amb+ld)+(kind==2?.2:1.)*ls*ec;
  if(sn>0.&&kind!=2){ float dd=nh*nh*(a2-1.)+1.,f=1.-vh; f=f*f*f*f*f; c+=uSunCol*(F0*(1.-f)+f)*ec*(min(a2/(dd*dd)*ggxV(nl,nv,a2)*.6,18.)*nl*sn); }
  vec3 R=reflect(-V,N);
#ifdef P_GROUND
  if(film.x>0.&&Ng.y>.6){ mw=(.05+.95*pow(1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.),3.5))*mix(film.x*.95,1.,film.y)*(1.-wet.y); c*=1.-.35*film.y*film.z; } else if(hi&&uNight>.01&&Ng.y>.6) mw=uNight*(id==2||id==19?.62:.20)*pow(1.-max(V.y,0.),3.)*(1.-wet.y)*(.55+.9*nb(vP.xz*.05,-4.3));      // the reflection itself is added by the screen-space pass
  if(!hi||mw==0.||film.x<=0.)
#endif
  c+=ENV(normalize(mix(R,N,a*rough*.6)),rough)*own*ec*(uIndoor>.5?smoothstep(-.35,.25,dot(R,Ng)):mix(.55,1.,metal)*(1.-.45*smoothstep(.5,1.,rough)));      // little of the open sky reaches a surface down in a street
#ifdef P_BASE
  if(clear>0.){
    float f0=id==17?.062:.04, Fc=f0+(1.-f0)*pow(1.-nv,5.);
    vec3 coat=id==17?bodyReflection(R,mix(.070,.046,uWet)):ENV(R,mix(.05,.20,uNight));
    c=mix(c,coat,Fc*clear);
    c+=(uSunCol*pow(clamp(dot(R,uSun),0.,1.),520.)*4.5*sn+gShine)*clear;
  }
  if((kind>0||id==11||id==35)&&uNight>.01) c+=dcol*vec3(.70,.82,1.)*uNight*(.055+.24*pow(1.-nv,2.5)*max(.35+N.y,0.))*(1.-smoothstep(6.,16.,distance(vP,uCam)));      // people close by never sink into the dark altogether
#endif
#if defined(P_BASE)||defined(P_CUT)
  if(kind==2){                                     // hair shines along bands that lie across it, a white one and one in its own colour
    float k0=(strand-.5)*.26; vec3 t1=normalize(grain+N*(k0-.07)),t2=normalize(grain+N*(k0+.10)); vec3 H2=normalize(V+normalize(vec3(uSky.x*.3,1.,uSky.z*.3)));
    vec4 d4=vec4(dot(t1,H),dot(t2,H),dot(t1,H2),dot(t2,H2)); d4=sqrt(max(1.-d4*d4,0.)); d4=vec4(pow(d4.x,120.),pow(d4.y,24.),pow(d4.z,60.),pow(d4.w,14.));
    c+=gleam*(uSunCol*sn*smoothstep(-.15,.5,ndl)*(vec3(.013)*d4.x+alb*.30*d4.y)+amb*(vec3(.018)*d4.z+alb*.20*d4.w)*smoothstep(-.3,.6,N.y+.3)); }
  if(kind==1){ float f5=pow(1.-max(dot(N,V),0.),4.),lu=dot(alb,vec3(.3,.55,.15)); c+=ambient(reflect(-V,N),vP.y)*mix(alb/max(lu,.02),vec3(1.),.45)*(.034+.11*f5*smoothstep(-.35,.25,N.y))*mix(1.55,.75,smoothstep(.06,.30,lu))*smoothstep(.012,.05,lu); }      // skin has a sheen of its own, which is most of what one sees of dark skin in the shade
  if(kind==3){ vec3 K=normalize(V*.8+vec3(0.,.46,0.)+cross(V,vec3(0.,1.,0.))*.42); c+=gleam*(amb*2.6+ld+uSunCol*.35*sn)*smoothstep(.9905,.9955,dot(N,normalize(K+V*.35)))*.8; }      // every living eye holds a window
#endif
  if(uRainP.x>0.){ float L=distance(vP,uCam); c+=dcol*vec3(1.,.93,.82)*uRainP.x*max(dot(N,V),0.)/(1.+.07*L*L); }      // the lamp on the video camera, in replays of tricks after dark
#ifdef P_GROUND
  if(wet.y>.004&&Ng.y>.6){                         // the block's puddles: a clean mirror of the scene, disturbed by drops and wheels
    vec2 p=vP.xz; vec2 g=waves(p,13.)*.0022; vec2 jp=p-uPud[1].xy+vec2(.5,.75); float jet=uNPud>1?smoothstep(2.2,.2,length(jp)):0.; if(jet>.01) g+=dropRings(p,.34,1.9)*.085*jet+waves(p*1.7,16.)*.012*jet; g+=dropRings(p,1.7,.35)*.012; if(uRain>.02) g+=dropRings(p,.5,1.6)*.05*uRain; g+=wakeRings(p)*.075; g*=1.-.8*smoothstep(.01,.08,fg);
    vec3 wn=normalize(vec3(-g.x,1.,-g.y)); float Fw=.05+.95*pow(1.-clamp(dot(wn,V),0.,1.),3.4); bool mir=hi&&abs(vP.y-uPlane)<.2;
    vec3 rf=mir?mirror(g*vec2(.75,.55)):ENV(reflect(-V,wn),.05); float s=pow(max(dot(wn,H),0.),900.)*sn; c=mix(c,c*mix(.85,.50,wet.z)*(1.-Fw)+rf*Fw+uSunCol*s*6.,wet.y);
    if(jet>.3){ float fo=smoothstep(.45,1.,jet)*smoothstep(.40,.86,nsl(p*.9+vec2(-uTime*.05,uTime*.21),.5)*.6+nsl(p*2.3-vec2(uTime*.11,uTime*.33),0.)*.4); c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+ld*.28+uSunCol*sn*.42),fo*.75*wet.y); }      // churned white where the hydrant lands
  }
#endif
#ifdef P_WALL
  c=mix(c,glass+ls*.5,pane);
#endif
#ifdef LOW
  if(uIndoor>.5) emi=min(emi,vec3(2.));             // the lamps themselves are reckoned with as lights
#endif
  c+=emi;
#if defined(P_GROUND)||defined(P_WALL)
  if(uIndoor<.5){  // the corner belongs to a crew: its road, pavement and façades take on that crew's colour. Below the street, nothing
    float tw=0.; vec3 tc=vec3(0.);
    for(int i=0;i<12;i++){
      if(uTurfC[i].a<.001) continue;
      vec2 td=vP.xz-uTurf[i].xy; float tr=uTurf[i].z, tl2=dot(td,td);
      if(tl2>=tr*tr) continue;
      float t0=uTurf[i].w*(1.-smoothstep(tr*.32,tr,sqrt(tl2)));
      if(t0>tw){tw=t0; tc=uTurfC[i].rgb;}
    }
    if(tw>.001){
      float tl=dot(c,vec3(.299,.587,.114));
      c=mix(c, c*mix(vec3(1.),tc,.62) + tc*(tl*.18+.012+.055*uNight), tw*.74);
    }
  }
#endif
#ifndef LOW
  gN=N; gR=rough; gS=lum(own*ec)*(uIndoor>.5?1.:mix(.55,1.,metal));
#ifdef P_BASE
  if(clear>0.){ float k0=(.05+.95*pow(1.-nv,5.))*clear; if(k0>gS*.5){ gS=max(gS,k0); gR=.08; } }
#endif
#ifdef P_WALL
  gS*=1.-pane; if(pane>.5){ gS=.04+.96*pow(1.-nv,5.); gR=.06; }
#endif
  gS*=1.-hazeAmt(vP);
#endif
#ifdef P_CUT
  oC=out_(c,alpha);
#else
  oC=out_(c,mw*(1.-hazeAmt(vP)));
#endif
}
void main(){ shade();
#ifndef LOW
  oV=vWas.z>.05?gl_FragCoord.xy/uRes-uJit.xy-(vWas.xy/vWas.z*.5+.5):vec2(9.); if(!(dot(gN,gN)>.5)) gN=normalize(vN.xyz+vec3(0.,1e-4,0.));
  oG=vec4(octE(gN),(floor(clamp(gR,0.,1.)*31.+.5)*32.+floor(sqrt(clamp(gS,0.,1.))*31.+.5))/1023.,0.);
#endif
}
)GLSL";
// ---- helper, particle and post shaders ----

// Puts rectangles of a kept shadow map back into the one that is drawn on. uRun: x and y of both corners in 32nds of the map, six bits each.
static const char *VS_AGAIN = R"GLSL(
uniform ivec4 uRun[64];
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6,r=uRun[i>>2][i&3]; vec2 a=vec2(r&63,(r>>6)&63),b=vec2((r>>12)&63,(r>>18)&63); gl_Position=vec4(vec2(c==1||c==2||c==4?b.x:a.x,c>1&&c!=3?b.y:a.y)/16.-1.,0.,1.); }
)GLSL";
static const char *FS_AGAIN = R"GLSL(
uniform sampler2DArray uShadow; uniform int uLayer;
void main(){ gl_FragDepth=texelFetch(uShadow,ivec3(ivec2(gl_FragCoord.xy),uLayer),0).r; }
)GLSL";
static const char *FS_DEPTH = R"GLSL(
in vec3 vP; in vec2 vUV; flat in int vId;
uniform sampler2DArray uAtlas;
void main(){ int id=vId&255; if(id==13){ vec2 g=vec2(vUV.x+vUV.y,vUV.x-vUV.y)/.085; vec2 f=abs(fract(g)-.5); if(.5-max(f.x,f.y)>.13) discard; }
  if(id==12){ float par=float((vId>>8)&255)/255.; vec2 dx=dFdx(vUV),dy=dFdy(vUV); if(textureGrad(uLeaf,vec3(leafUV(vUV,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7))),dx,dy).a<.5) discard; }
  if(id==6&&texture(uAtlas,vec3(fract(vUV.x),vUV.y,floor(vUV.x))).a<.4) discard; }
)GLSL";

// The same for the main view, see Renderer::lay(): depth only where the scene shader is sure to keep its pixel. It asks as that does and is a little stricter. Locks of hair are left to it.
static const char *FS_KEEP = R"GLSL(
in vec3 vP; in vec2 vUV; flat in int vId; uniform sampler2DArray uAtlas; uniform float uTurn;
float ign(vec2 p,float f){ p+=5.588238*mod(f,64.); return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715)))); }
void main(){ int id=vId&255; float par=float((vId>>8)&255)/255.,alpha=1.; vec2 uv=vUV,dx=dFdx(uv),dy=dFdy(uv);
  if(id==6){ alpha=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))).a; if(alpha<.36) discard; if(par>.5) alpha=1.; }
  else if(id==12){ vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7))),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); }
  else if(id==33) discard;
  else { vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085,f=abs(fract(g)-.5),f2=max(abs(dx),abs(dy))+1e-6; float d=.5-max(f.x,f.y),k=max(f2.x,f2.y)/.085; if(mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k))<.07) discard; alpha=.30+.40*mix(1.-smoothstep(.10-k*.7,.10+k*.7,d),.36,smoothstep(.4,1.,k)); }
  if(alpha<.303+.40*ign(gl_FragCoord.xy,uTurn)) discard; }
)GLSL";

static const char *VS_FULL = R"GLSL(
out vec2 q;
#ifdef EYE
flat out float vEye; uniform sampler2D uMeter;
#endif
void main(){ q=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(q*2.-1.,.99999,1.);
#ifdef EYE
  vEye=texelFetch(uMeter,ivec2(0),0).r;
#endif
}
)GLSL";

static const char *FS_SKY = R"GLSL(
in vec2 q; out vec4 o; uniform mat4 uIVP;
float dens(vec2 p){ vec2 w=vec2(texture(uNoise,p*.7+.31).g,texture(uNoise,p*.7+.77).g)-.5; return texture(uNoise,p+w*.05).r*.72+texture(uNoise,p*3.1+w*.12+.4).r*.28; }
void main(){ vec4 f=uIVP*vec4(q*2.-1.,1.,1.); vec3 d=normalize(f.xyz/f.w-uCam); vec3 c=skyCol(d); float s=dot(d,uSky.xyz),mu=max(s,0.),ms=max(dot(d,uMoon.xyz),0.);
  if(uSky.w>.01&&d.y>0.){ vec3 a=abs(d); vec3 k=a.x>a.y&&a.x>a.z?vec3(d.yz/a.x,sign(d.x)):a.y>a.z?vec3(d.xz/a.y,sign(d.y)*2.):vec3(d.xy/a.z,sign(d.z)*3.); vec2 g=k.xy*95.,gi=floor(g); vec2 h=h22(gi+k.z*37.); float m=h21(gi+k.z*11.); float r=length(fract(g)-.2-.6*h),w=max((fwidth(g.x)+fwidth(g.y))*.55,.03); if(w<.8) c+=vec3(.85,.92,1.)*uSky.w*pow(max(0.,(m-.95)*20.),3.)*smoothstep(w,0.,r)*.30*smoothstep(.06,.55,d.y)*(.75+.25*sin(uTime*(2.+m*5.)+m*90.)); }      // stars, few of them over a lit city
  if(uMoon.w>.001){ float md=smoothstep(.99990,.99994,ms); vec3 mx=normalize(cross(uMoon.xyz,vec3(0,1,0))),my=cross(mx,uMoon.xyz); vec2 mp=vec2(dot(d,mx),dot(d,my))*70.; float mr=.72+.5*(nsl(mp*.11+.2,1.)-.5)-.35*smoothstep(.5,.62,nsl(mp*.05+.6,1.)); c+=uMoon.w*(vec3(1.,.96,.88)*md*mr*1.6+vec3(.20,.24,.34)*(pow(ms,900.)*.30+pow(ms,60.)*.05)); }
  if(d.y>.004){ vec2 p=d.xz/(d.y+.11); vec2 e=normalize(uSky.xz+1e-5);
    float ci=texture(uNoise,vec2(dot(p,vec2(.8,.6))*.012,dot(p,vec2(-.6,.8))*.060)+uTime*.0002).r; c=mix(c,uPal[12].rgb*.74+uPal[14].rgb*.53*mu*mu,smoothstep(.52,.80,ci)*.34*smoothstep(.05,.3,d.y));                          // high streaks
    vec2 u=p*.046+vec2(uTime*.0006,.17); float n=dens(u)+uCloud*.32,n2=dens(u+e*.011)+uCloud*.32; float cl=smoothstep(.515,.625,n)*smoothstep(.015,.13,d.y); float lit=clamp(.5+(n-n2)*5.5,0.,1.)*mix(1.,.62,smoothstep(.60,.80,n))*(1.-.55*uCloud);       // fair-weather heaps, lit from the sun side
    vec3 cc=mix(uPal[13].rgb,uPal[12].rgb,lit)+uPal[14].rgb*pow(mu,6.)*(1.-.6*cl)*(1.-uCloud)+uMoon.w*vec3(.10,.12,.17)*pow(ms,24.)*(1.-cl*.7); c=mix(c,mix(cc,hazeCol(d),smoothstep(.22,.03,d.y)*.7),cl*.90); }
  c+=uPal[15].rgb*smoothstep(.99955,.99985,s)*(1.-uCloud); if(d.y<0.) c=mix(c,hazeCol(d),smoothstep(0.,-.03,d.y)); o=vec4(mix(c,hazeCol(d),uFog.w*exp(-max(d.y,0.)*5.)),0.); }
)GLSL";

static const char *VS_PART = R"GLSL(
layout(location=0) in vec4 aPS; layout(location=1) in vec4 aCol; layout(location=2) in vec2 aQ; layout(location=3) in vec2 aK;
uniform mat4 uVP; out vec4 vC; out vec2 vQ; flat out vec2 vK; flat out float vS; out vec3 vP; out vec3 vL;
void main(){ vC=aCol; vQ=aQ; vK=aK; vS=aPS.w; vP=aPS.xyz; vL=vec3(0.); if(aK.x<7.5){ vL=uPal[17].rgb*lampGlow(vP); vec3 sp=vec3(0.); lamps(vP,vec3(0.,1.,0.),vec3(0.,1.,0.),1.,3.,vL,sp); vL/=max(1.,max(vL.r,vL.g)); } gl_Position=uVP*vec4(aPS.xyz,1.); }
)GLSL";
// kinds: 0 water drop, 1 vapour or dust, 2 spark, 3 leaf, 4 water jet (q.y = seconds in flight), 5 falling water sheet, 6 flame, 7 mark on the ground, 8
// contact shadow, 9 crumbs of glass and trim, 10 the star of a muzzle flash
static const char *FS_PART = R"GLSL(
in vec4 vC; in vec2 vQ; flat in vec2 vK; flat in float vS; in vec3 vP; in vec3 vL; layout(location=0) out vec4 o; layout(location=2) out vec4 oR; uniform sampler2DArrayShadow uShadow; uniform sampler2D uZ; uniform float uSoft;
// oR.a: how little the past says about this pixel (quick bright things). uSoft 1: uZ holds the depth of the scene in metres, half size, for a soft meeting with walls and floor
float soften(float d){ return uSoft>.5?clamp((texture(uZ,gl_FragCoord.xy/uRes).r-1./gl_FragCoord.w)/d,0.,1.):1.; }
void main(){ float r=length(vQ),a,k=vK.x,sd=vK.y; vec3 c=vC.rgb; oR=vec4(0.,0.,0.,k>1.5&&k<2.5||k>5.5&&k<6.5||k>9.5?1.:k<.5||k>3.5&&k<5.5?.34:0.);
  if(k>7.5&&k<8.5){ float R=min(min(vS,sd),.35); vec2 e=abs(vQ)-vec2(vS,sd)+R; float d=length(max(e,0.))+min(max(e.x,e.y),0.)-R; a=(1.-smoothstep(-c.r*.25,c.r,d))*vC.a*(1.-hazeAmt(vP)); if(a<.004) discard; o=vec4(0.,0.,0.,a); return; }      // 8 contact shadow: a soft box, vQ in metres from its middle, vS and sd its half sizes, c.r the width of the rim
  if(k>1.5&&k<2.5){ a=exp(-vQ.y*vQ.y*4.)*smoothstep(1.,.3,abs(vQ.x))*vC.a; o=vec4(c*10.*a*mix(uGain,1.,.4),0.); return; }
  if(k>9.5){ vec2 w=vQ+(vec2(nsl(vQ*.21+sd,0.),nsl(vQ*.21+sd+.5,0.))-.5)*.30; float an=atan(w.y,w.x),n=nsl(vec2(cos(an),sin(an))*.55+sd,0.),p=pow(abs(cos(an*(4.+floor(h11(sd)*3.))*.5+sd*9.)),9.); a=clamp(1.-r/(.18+.85*p*smoothstep(.25,.75,n)),0.,1.); a=a*(.35+1.1*a)+exp(-r*r*34.)*1.3; o=vec4(mix(c,vec3(1.),smoothstep(.3,1.1,a))*a*14.*mix(uGain,1.,.4)*vC.a,min(a*.35,.5)*vC.a); return; }      // 10 the star of a shot
  if(k>5.5&&k<6.5){ vec2 u=vQ*vec2(.17,.13)+vec2(sd*.37,sd*.71-uTime*.42); float n=nsl(u,0.)*.62+nsl(u*2.7+vec2(0.,-uTime*.5),0.)*.38,e=(1.-r)*1.25+(n-.5)*1.5-max(vQ.y,0.)*.25; a=smoothstep(.02,.75,e)*smoothstep(1.,.75,r)*soften(.1+vS*.35); vec3 h=mix(vec3(.85,.10,.01),vec3(1.,.42,.06),smoothstep(.0,.45,a)); h=mix(h,vec3(1.,.82,.45),smoothstep(.45,1.,a)); float bg=smoothstep(.45,1.1,vS); o=vec4(h*c*(a*vC.a*mix(7.,2.3,bg)*(1.-.45*uNight)),a*vC.a*mix(.35,.88,bg)); return; }      // 6 flame. Big ones hide each other, so that a fireball keeps its billows
  vec3 vd=normalize(vP-uCam); float mu=max(dot(vd,uSun),0.),sh=1.; for(int i=0;i<4;i++){ vec3 t=(uSh[i]*vec4(vP,1.)).xyz*.5+.5; if(all(greaterThan(t.xy,vec2(.01)))&&all(lessThan(t.xy,vec2(.99)))){ sh=texture(uShadow,vec4(t.xy,float(i),t.z-.001)); break; } }
  vec3 sky=uPal[8].rgb*vec3(.47,.53,.60)+vL*.8;
  if(k<.5){ a=smoothstep(1.,.45,r); float gl=smoothstep(.5,.0,length(vQ-vec2(.2,.3))); c=c*(sky*1.15+uSunCol*sh*(.13+.50*pow(mu,5.)))+(uSunCol*sh+vL)*gl*.30; }
  else if(k<1.5){ float n1=nsl(vQ*.085+sd*.37-vec2(0.,uTime*.012),1.),n2=nsl(vQ*.24+sd*.71+(n1-.5)*.10,1.),n=n1*.62+n2*.38; a=clamp((1.-r*r)*1.15-smoothstep(.10,1.1,vS)*(1.-n)*1.25,0.,1.); a*=a*(3.-2.*a)*max(smoothstep(-.10,.12+vS*.3,vP.y),step(vP.y,-1.))*soften(.12+vS*.7); vec3 rt=normalize(cross(vd,vec3(0.,1.,0.))+vec3(1e-4,0.,0.)),N=normalize(rt*(vQ.x*.9+(n1-.5)*2.2)+cross(rt,vd)*(vQ.y*.9+(n2-.5)*2.2)-vd*(sqrt(max(1.-r*r,0.))+.3)); c*=sky*(1.15+.42*N.y)*mix(.80,1.22,n)+uSunCol*sh*(.16+.34*max(dot(N,uSun),0.)*smoothstep(.05,.5,vS)+.75*pow(mu,5.)); }      // billows with a lit and a shaded side
  else if(k>8.5){ vec2 g=vP.xz*31.,i=floor(g); float h=h21(i+sd),z=max(fwidth(g.x),fwidth(g.y)),t=h21(i+7.7),cv=smoothstep(1.,.1,r)*vC.a; vec2 p=(fract(g)-.5)*mat2(cos(h*40.),sin(h*40.),-sin(h*40.),cos(h*40.))*vec2(1.,1.+1.6*t); a=mix(step(1.-.55*cv,h)*step(max(abs(p.x),abs(p.y)),.16+.22*t),cv*.10,smoothstep(.25,.9,z)); c=t<.55?vec3(.42,.55,.55):t<.85?vec3(.03):c; c*=sky*1.1+uSunCol*sh*(.45+1.6*step(.93,h21(i+2.))); }      // 9 crumbs of glass, plastic and paint
  else if(k>6.5){ float e=max(abs(vQ.x),length(vQ)*step(.001,abs(vQ.y)+abs(dFdx(vQ.y))+abs(dFdy(vQ.y)))),n=nsl(vP.xz*.9+sd,0.); a=smoothstep(1.,.62,e+(n-.5)*.35)*(.72+.5*(n-.3)); c*=sky*1.1+uSunCol*sh*.5; }      // 7 tyre mark, scorch, foam
  else if(k<3.5){ float w=.62*(1.-vQ.x*vQ.x)*(.85+.3*vQ.x); a=smoothstep(w,w-.12,abs(vQ.y)); c*=(.75+.35*smoothstep(.0,.12,abs(vQ.y)))*(sky*1.1+uSunCol*sh*(.42+.5*pow(mu,3.))); }
  else { float t=vQ.y,e=k<4.5?abs(vQ.x):0.; vec2 u=k<4.5?vec2(vQ.x*.035+sd,(t-uTime)*.42):vec2(vQ.x*.16,(t*.55-uTime)*.30);      // moving water: long streaks that travel with the flow and tear apart as it falls
    float n=nsl(u*vec2(1.,.55),0.)*.55+nsl(u*vec2(3.1,1.4)+.37,0.)*.45,br=k<4.5?smoothstep(.10,vK.y<0.?.6:.8,t):smoothstep(.05,.5,t)*.75; a=smoothstep(.30+br*.30,.44+br*.36,n+(1.-br)*.22)*smoothstep(1.,.35,e+(n-.5)*.9*br);
    a*=k<4.5?.70+.45*n:mix(.60,1.,smoothstep(.02,.40,t)); float gl=smoothstep(.60,.74,n); c=c*(sky*1.05+uSunCol*sh*(.12+.55*pow(mu,5.)))*(.78+.5*n)+(uSunCol*sh+vL)*gl*.30; }
  a*=vC.a; if(a<.004) discard; o=vec4(fogged(c,vP)*a,a); }
)GLSL";

// Falling rain: streaks in a box that travels with the camera, placed from their number alone. They catch the light of lamps they fall past.
static const char *VS_RAIN = R"GLSL(
uniform mat4 uVP; uniform sampler2D uRoof; out vec2 vQ; out vec3 vC; 
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:0.); float s=float(i); vec3 h=vec3(h11(s*.717+1.),h11(s*1.313+7.),h11(s*.531+3.)); const vec3 B=vec3(30.,16.,30.); vec3 v=vec3(-1.1,-8.6-1.6*h.x,.7);
  vec3 p=uCam+mod(h*B+v*uTime-uCam,B)-B*.5; vec3 dir=normalize(v); vec4 k=uVP*vec4(p+dir*.15,1.); vec2 m=.25+.25*vec2(length(vec3(uVP[0].x,uVP[1].x,uVP[2].x)),length(vec3(uVP[0].y,uVP[1].y,uVP[2].y)));
  gl_Position=vec4(0.,0.,2.,1.); vQ=vec2(0.); vC=vec3(0.); if(h.z>uRain*1.05||k.w<-.25||any(greaterThan(abs(k.xy),k.w+m))) return;      // most fall beside the picture and need no lamps
  vec4 t=uRainM*vec4(p,1.); vec2 u=t.xy*.5+.5; if(min(u.x,u.y)>0.&&max(u.x,u.y)<1.&&textureLod(uRoof,u,0.).r<t.z*.5+.5-.0005) return;
  vec3 e=p-uCam; float d=length(e); vec3 sd=normalize(cross(dir,e)); float w=max(.0018,d*1.1/uRes.y),al=min(.0018/w*2.,1.)*smoothstep(15.,8.,d)*smoothstep(.8,3.5,d); vec3 l=uPal[8].rgb*.50+uSunCol*.05,sp=vec3(0.); lamps(p,vec3(0,1,0),vec3(0,1,0),1.,3.,l,sp); vC=min(l,vec3(.8))*al; vQ=vec2(q.x,q.y);
  p+=sd*q.x*w+dir*(q.y*(.22+.16*h.x)); gl_Position=uVP*vec4(p,1.); }
)GLSL";
static const char *FS_RAIN = R"GLSL(
in vec2 vQ; in vec3 vC; layout(location=0) out vec4 o; layout(location=2) out vec4 oR; void main(){ oR=vec4(0.,0.,0.,.34); float a=(1.-abs(vQ.x))*smoothstep(0.,.25,vQ.y)*smoothstep(1.,.6,vQ.y)*.62; o=vec4(vC*a,a*.16); }
)GLSL";

static const char *FS_LINZ = R"GLSL(
out vec4 o; uniform sampler2D uDepth; uniform mat4 uP; void main(){ o=vec4(uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy)*2,0).r*2.-1.+uP[2][2])); }        // half-size view depth
)GLSL";
// A pattern of eight levels in the stencil bits, another one every picture. Things that dissolve or stand in the way of the camera are drawn where their share allows.
static const char *FS_STIPPLE = R"GLSL(
out vec4 o; uniform float uFrame; uniform int uBit; void main(){ if(((int(ign(gl_FragCoord.xy,uFrame)*8.)>>uBit)&1)==0) discard; o=vec4(0.); }
)GLSL";
// Reflections, half size: follows the mirrored ray through the picture itself. Wet ground, water and dark asphalt mark themselves in the picture's alpha and get
// everything from here; what is not found comes from the sky and the stand-in canyon. All other glossy things already hold their share of the surroundings, so
// they get the difference between what the ray finds and that.
static const char *FS_SSR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ,uNrm,uDim; uniform mat4 uVP; uniform vec3 uRight,uUp,uFwd; uniform float uFrame;
vec3 at(vec2 u,float z){ return uCam+(uFwd+uRight*(u.x*2.-1.)+uUp*(u.y*2.-1.))*z; }
vec3 boxedAt(vec3 w,vec3 d){ if(uIndoor<.5||any(lessThan(w,uProbe[1].xyz-.3))||any(greaterThan(w,uProbe[2].xyz+.3))) return d; vec3 i=d+1e-5*(step(0.,d)*2.-1.),k=max((uProbe[1].xyz-w)/i,(uProbe[2].xyz-w)/i); return w+d*min(k.x,min(k.y,k.z))-uProbe[0].xyz; }      // as boxed() in the scene
void main(){ float m=textureLod(uTex,q,0.).a; vec4 g=uFrame<0.?vec4(0.):texelFetch(uNrm,ivec2(gl_FragCoord.xy)*2,0); vec2 rs=glossOf(g); bool own=m<.004; if(own&&(rs.y<.02||rs.x>.62)){ o=vec4(0.); return; }
  float z=texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r; vec3 p=at(q,z),V=normalize(uCam-p); float d=length(uCam-p); ivec2 t4=ivec2(gl_FragCoord.xy)&3; int b4=(t4.x^t4.y)&1,c4=t4.y&1,d4=((t4.x^t4.y)>>1)&1,e4=t4.y>>1; vec2 r=(vec2(b4*8+c4*4+d4*2+e4,e4*8+d4*4+c4*2+b4)+h21(gl_FragCoord.xy+7.))/16.;      // sixteen directions in every 4 x 4 pixels, which the pass that adds the reflections averages
  if(uFrame>=0.) r=fract(r+vec2(.754878,.569840)*mod(uFrame,64.)); vec3 n,R,c; float rg;
  if(own){ if(z>160.){ o=vec4(0.,0.,0.,rs.y); return; } n=octD(g.xy); if(dot(n,V)<0.) n=reflect(n,V); rg=rs.x*rs.x; vec3 X=normalize(cross(n,abs(n.y)<.9?vec3(0.,1.,0.):vec3(1.,0.,0.))),Y=cross(n,X); float a=6.2832*r.x,k=rg*sqrt(r.y/(1.02-r.y))*.6; R=reflect(-V,normalize(n+(X*cos(a)+Y*sin(a))*min(k,.7))); if(dot(R,n)<.02) R=normalize(R+n*(.03-dot(R,n))); c=vec3(0.); }
  else {
    if(p.y<-1.2&&uCam.y>-30.&&uSky.y>-2.&&uPal[16].w!=.05){ vec4 w=river(p.xz,.55+.25*uRain); n=normalize(vec3(-w.x,1.,-w.y)); rg=sqrt(w.z)*.8; }      // open water
    else { vec3 k=pools(p.xz); float g=nsl(p.xz*1.7,0.); vec2 b=(vec2(texture(uNoise,p.xz*2.3).b,texture(uNoise,p.zx*2.3+.4).b)-.5)*.16*(1.-k.y)/(1.+d*.05); if(uRain>.02) b+=dropRings(p.xz,.42,1.7)*.07*uRain*k.y/(1.+d*.12); n=normalize(vec3(b.x,1.,b.y)); rg=mix(mix(.20,.10+.05*g,min(k.x*1.6,1.)),.006,k.y); }
    vec3 f=normalize(vec3(-V.x,0.,-V.z)+1e-5); n=normalize(n+f*(r.x-.5)*rg*1.2+cross(f,vec3(0,1,0))*(r.y-.5)*rg*.22);                   // roughness smears along the line of sight, which is what draws lamps out into long streaks
    R=reflect(-V,n); if(R.y<.01) R=normalize(vec3(R.x,.01,R.z)); c=envAt(R,.12,p.y+1.);
  }
  float t=(own?.04:.12)+z*.012,s0=0.,L=0.; bool hit=false,hid=false; float grow=1.24+.06*r.x,most=own?90.:900.; vec4 h0=uVP*vec4(p,1.),hd=uVP*vec4(R,0.);
  for(int i=0;i<26;i++){ vec4 h=h0+hd*t; if(h.w<.1) break; vec2 u=h.xy/h.w*.5+.5; if(min(u.x,u.y)<0.||max(u.x,u.y)>1.) break; float zz=textureLod(uZ,u,0.).r,dz=h.w-zz; if(dz>(own?.012*z:0.)&&dz<(own?.25:.6)+(t-s0)*1.5){ hit=true; L=t; break; } hid=hid||dz>0.; s0=t; t=t*grow+(own?.05:.10); if(t>most) break; }
  if(hit){ float a=s0,b=L; for(int i=0;i<5;i++){ float mt=(a+b)*.5; vec4 h=h0+hd*mt; vec2 u=h.xy/h.w*.5+.5; if(h.w>textureLod(uZ,u,0.).r) b=mt; else a=mt; } vec4 h=h0+hd*b; vec2 u=h.xy/h.w*.5+.5; vec2 e=smoothstep(vec2(0.),vec2(.06,.10),min(u,1.-u)); float sp=rg*b/(z+b*.6)*uRes.y*1.5; float ml=clamp(log2(max(sp,1.)),own?1.5:0.,5.); vec2 at_=u+(r.yx-.5)*exp2(ml)*.6/uRes; vec3 k=textureLod(uDim,at_,max(ml-1.,0.)).rgb; if(ml<1.) k=mix(textureLod(uTex,at_,0.).rgb,k,ml); float l=lum(k)*uExp;
    if(own){ k*=min(1.,mix(3.5,.8,smoothstep(.10,.34,rs.x))/max(l,1e-3)); float f=e.x*e.y*smoothstep(.62,.42,rs.x)*smoothstep(.75,.35,dot(R,V))*smoothstep(160.,100.,z); c=(k-envAt(boxedAt(p,R),rs.x,p.y))*f; }
    else { k*=min(1.+uNight*4.5*smoothstep(.04,.32,l),mix(6.,1.5,smoothstep(.01,.10,rg))/max(l,1e-3)); c=mix(c,k,e.x*e.y); } }        // signs are far brighter than a picture can show: their reflections say so
  else if(hid&&!own) c*=mix(.85,.40,uNight);           // lost behind something close: most likely a dark wall, not open sky
  if(own) m=rs.y; o=vec4(c*m,m); }
)GLSL";
// Averages the reflections of neighbours, half size, since every pixel followed another ray. rgb: what is mirrored, times a: how much of it this place takes.
static const char *FS_MELLOW = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uSsr,uZ,uNrm; uniform float uFrame;
void main(){ ivec2 px=ivec2(gl_FragCoord.xy); vec2 e=1./vec2(textureSize(uZ,0)); vec4 near_=textureGather(uSsr,q+e,3)+textureGather(uSsr,q-e,3)+textureGather(uSsr,q+vec2(e.x,-e.y),3)+textureGather(uSsr,q+vec2(-e.x,e.y),3); if(near_.x+near_.y+near_.z+near_.w<.004){ o=vec4(0.); return; }
  vec2 rs=uFrame<0.?vec2(1.,0.):glossOf(texelFetch(uNrm,px*2,0)); float m=texelFetch(uSsr,px,0).a,z=texelFetch(uZ,px,0).r; bool own=rs.y>.004&&rs.x<=.62&&abs(m-rs.y)<.004; int N=own&&rs.x<.14?1:2; float an=ign(gl_FragCoord.xy,max(uFrame,0.))*1.5708; mat2 T=own?mat2(cos(an),sin(an),-sin(an),cos(an))*(.4+rs.x*3.):mat2(1.); vec4 s=vec4(0.);
  for(int y=0;y<=N;y++)for(int x=0;x<=N;x++){ vec2 g=(vec2(x,y)-float(N)*.5)*(N>1?1.5:1.),u=q+T*g*e; vec4 t=texture(uSsr,u); float k=step(.004,t.a)*(g.x==0.?.67:1.)*(g.y==0.?.67:1.)/((1.+abs(texture(uZ,u).r-z)*(own?3.:.6))*(1.+abs(lum(t.rgb))*uExp*.35)); s+=t*k; }
  if(s.a<1e-4){ o=vec4(0.); return; } m=max(m,.02); o=vec4(s.rgb/s.a*m,m); }
)GLSL";
// Puts the picture together: occlusion, contact shadows, what the ground mirrors, the light in the air. uOn: reflections, light in the air, and whether to squeeze
// what is bright, as the smoothing over time wants it.
static const char *FS_COMP = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uSsr,uAir,uAO,uNrm; uniform float uFrame; uniform vec3 uOn;
void main(){ ivec2 px=ivec2(gl_FragCoord.xy); vec4 s=texelFetch(uTex,px,0); vec3 c=s.rgb,a=texture(uAO,q).rgb; c*=mix(1.,a.r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp))*a.b;        // occlusion mostly dims ambient light
  if(uOn.x>0.){ vec4 r=texture(uSsr,q); if(r.a>0.){ if(s.a>=.004) c+=r.rgb*s.a; else if(uFrame>=0.){ vec2 rs=glossOf(texelFetch(uNrm,px,0)); if(rs.y>.004&&rs.x<=.62) c=max(c+r.rgb/r.a*rs.y,c*.25); } } }
  if(uOn.y>0.) c+=texture(uAir,q).rgb;
  c=clamp(mix(c,vec3(0.),isnan(c)),0.,60.); if(uOn.z>0.) c/=1.+lum(c)*uExp; o=vec4(c,1.); }
)GLSL";
// Light scattered by the air between the eye and what it sees, half size: halos around lamps and the beams of headlights. uL: place and beam (cosine of its
// half angle, 0 all round), colour, direction of each of the strongest lights in view. uDust: how much floating dust breaks it up. uShaft: sunlight that
// comes between the houses, followed through the shadow maps.
static const char *FS_AIR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform vec3 uRight,uUp,uFwd; uniform vec4 uL[45]; uniform int uN; uniform float uDens,uDust,uShaft,uFrame; uniform sampler2DArrayShadow uShadow;
float wide(float y,float x){ float r=(abs(x)-y)/(abs(x)+y),a=(.1963*r*r-.9817)*r+.7854; return x<0.?PI-a:a; }      // atan(y,x) for y>0, right to a hundredth
float dust(vec3 p){ return nsl(p.xz*.045+vec2(uTime*.004,p.y*.05),1.)*.6+nsl(p.xy*.11+vec2(-uTime*.006,p.z*.07),1.)*.4; }
void main(){ float z=min(texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r,900.); vec3 d=uFwd+uRight*(q.x*2.-1.)+uUp*(q.y*2.-1.); float k=length(d),D=z*k; d/=k; vec3 s=vec3(0.);
  for(int i=0;i<uN;i++){ vec4 A=uL[i*3]; vec3 B=uL[i*3+1].rgb,l=A.xyz-uCam; float b=dot(l,d),h=sqrt(max(dot(l,l)-b*b,0.)+.06),g=wide(D*h,h*h-(D-b)*b)/h,near_=clamp(b,0.,D); if(A.w>0.){ vec3 e=d*near_-l; float c=dot(e,uL[i*3+2].xyz)/(length(e)+1e-3); g*=smoothstep(A.w-.05,1.,c)*1.6+.05; } g=max(g-.02,0.); if(uDust>0.&&g>.004) g*=mix(1.,.35+1.3*smoothstep(.2,.8,dust(uCam+d*near_)),uDust); s+=B*g; }
  s*=uDens;
  if(uShaft>0.){ float far_=min(D,170.),j=ign(gl_FragCoord.xy,max(uFrame,0.)),lit=0.; for(int i=0;i<12;i++){ float f=(float(i)+j)/12.,t=far_*f*f; vec3 p=uCam+d*t; float v=1.; for(int c=1;c<4;c++){ vec3 w=(uSh[c]*vec4(p,1.)).xyz*.5+.5; vec2 e=abs(w.xy-.5); if(max(e.x,e.y)<.48&&w.z<1.){ v=texture(uShadow,vec4(w.xy,float(c),w.z-.0008)); break; } } lit+=v*f*exp(-max(p.y,0.)*.02); }
    float mu=max(dot(d,uSun),0.); s+=uSunCol*(lit*far_/6.*uShaft*(.03+.50*pow(mu,3.)+2.2*pow(mu,24.))); }
  o=vec4(min(s,vec3(6.)),1.); }
)GLSL";
// The probe (Renderer::Probe). uFace: which side of the cube. uMode -2: paints the sky and the street of the city; -1: what falls on a matt surface; 0..1: what a surface this rough mirrors.
static const char *FS_PROBE = R"GLSL(
in vec2 q; out vec4 o; uniform samplerCube uSrc; uniform int uFace; uniform float uMode,uSide,uBlend;
vec3 dirOf(vec2 p){ return normalize(uFace==0?vec3(1.,-p.y,-p.x):uFace==1?vec3(-1.,-p.y,p.x):uFace==2?vec3(p.x,1.,p.y):uFace==3?vec3(p.x,-1.,-p.y):uFace==4?vec3(p.x,-p.y,1.):vec3(-p.x,-p.y,-1.)); }
float dens(vec2 p){ vec2 w=vec2(textureLod(uNoise,p*.7+.31,2.).g,textureLod(uNoise,p*.7+.77,2.).g)-.5; return textureLod(uNoise,p+w*.05,2.).r*.72+textureLod(uNoise,p*3.1+w*.12+.4,2.).r*.28; }
void main(){ vec3 d=dirOf(q*2.-1.);
  if(uMode<-1.5){ vec3 c=cityAt(d,.03,0.);
    if(d.y>.14){ vec2 p=d.xz/(d.y+.11),e=normalize(uSky.xz+1e-5),u=p*.046+vec2(uTime*.0006,.17); float n=dens(u)+uCloud*.32,n2=dens(u+e*.011)+uCloud*.32,cl=smoothstep(.515,.625,n)*smoothstep(.14,.36,d.y),lit=clamp(.5+(n-n2)*5.5,0.,1.)*(1.-.55*uCloud); c=mix(c,mix(uPal[13].rgb,uPal[12].rgb,lit),cl*.8); }
    o=vec4(c,1.); return; }
  vec3 up=abs(d.y)<.99?vec3(0.,1.,0.):vec3(1.,0.,0.),X=normalize(cross(up,d)),Y=cross(d,X),s=vec3(0.); float w=0.,a=max(uMode*uMode,.003),a2=a*a; if(uMode==0.){ o=vec4(textureLod(uSrc,d,0.).rgb,uBlend); return; }
  const int K=40; float rot=h21(gl_FragCoord.xy)*.5;
  for(int i=0;i<K;i++){ float u=(float(i)+.5)/float(K),f=(float(i)*.618034+rot)*6.28318; vec3 l; float pdf,k;
    if(uMode<0.){ float r=sqrt(u),z=sqrt(1.-u); l=X*(r*cos(f))+Y*(r*sin(f))+d*z; pdf=z/PI; k=1.; }
    else { float z=sqrt((1.-u)/(1.+(a2-1.)*u)),r=sqrt(max(1.-z*z,0.)); vec3 h=X*(r*cos(f))+Y*(r*sin(f))+d*z; l=2.*z*h-d; k=dot(d,l); if(k<=0.) continue; float dd=z*z*(a2-1.)+1.; pdf=a2/(PI*dd*dd)*.25; }
    float lod=max(.5*log2(6.*uSide*uSide/(4.*PI*float(K)*max(pdf,1e-3)))+.8,0.); s+=min(textureLod(uSrc,l,lod).rgb,vec3(12.))*k; w+=k; }
  o=vec4(s/max(w,1e-3),uBlend); }
)GLSL";
static const char *FS_COPY = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ o=vec4(texture(uTex,q).rgb,0.); }
)GLSL";
// The eye's own exposure: brightness of the picture, weighted to its middle and the ground, smoothed over time in a single pixel. uRate 1 takes the new value
// at once. It looks at the picture before that is smoothed over time, uSqz 1: with what is bright squeezed.
static const char *FS_METER = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform float uRate,uSqz; uniform vec2 uLim; void main(){ float s=0.,w=0.; for(int y=0;y<11;y++){ vec4 t[17]; for(int x=0;x<17;x++){ vec2 u=(vec2(x,y)+.5)/vec2(17.,11.); t[x]=vec4(textureLod(uTex,u,0.).rgb,texture(uZ,u).r); }      // a row of reads at once
    for(int x=0;x<17;x++){ vec2 c=(vec2(x,y)+.5)/vec2(17.,11.)-vec2(.5,.42); float k=exp(-dot(c,c)*5.)*(t[x].a>3000.?.25:1.); float l=lum(t[x].rgb)*uExp; l/=max(1.-l*uSqz,.015); s+=k*log2(clamp(l,.006,2.5)); w+=k; } }
  float want=exp2(clamp((log2(mix(.185,.074,uNight))-s/w)*mix(.42,.30,uNight),uLim.x,uLim.y)); if(!(want>.05&&want<20.)) want=1.; float m=s/w; if(!(abs(m)<50.)) m=0.; o=vec4(want,m,0.,clamp(uRate,0.,1.)); }
)GLSL";
// Occlusion of the light from all around, half size: along a line through each pixel it finds how far the horizon rises on both sides and takes the share of
// the sky between them (ground truth ambient occlusion). b: a short shadow ray through the picture towards the sun, or towards whichever lamp lights the place
// most, for the contact that shadow maps are too coarse for. Other angles every picture; the smoothing over time adds them up.
static const char *FS_AO = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ,uNrm; uniform mat4 uP,uVP; uniform vec3 uRight,uUp,uFwd; uniform float uFrame,uTouch; uniform sampler2DArrayShadow uShadow;
vec3 pos(vec2 u){ ivec2 i=clamp(ivec2(u*uRes),ivec2(0),ivec2(uRes)-1); vec2 t=(vec2(i)+.25)/uRes*2.-1.; return (uFwd+uRight*t.x+uUp*t.y)*texelFetch(uZ,i,0).r; }      // from the eye, rebuilt where the depth was taken, else flat ground shades itself in bands
void main(){ ivec2 px=ivec2(gl_FragCoord.xy); float z=texelFetch(uZ,px,0).r; if(z>140.){ o=vec4(1.); return; } vec3 p=pos(q),V=normalize(-p),n; vec2 e=1./uRes;
  vec4 g=uFrame<0.?vec4(0.):texelFetch(uNrm,px*2,0); if(g.x+g.y>0.) n=octD(g.xy); else { vec3 a=pos(q+vec2(e.x,0))-p,b=p-pos(q-vec2(e.x,0)),c=pos(q+vec2(0,e.y))-p,d=p-pos(q-vec2(0,e.y)); n=normalize(cross(dot(a,a)<dot(b,b)?a:b,dot(c,c)<dot(d,d)?c:d)); }
  if(dot(n,V)<.02) n=normalize(n+V*(.03-dot(n,V)));
  const float R=1.4; float N1=ign(gl_FragCoord.xy,max(uFrame,0.)),N2=fract(N1*7.13+h21(gl_FragCoord.xy)),sr=min(R*uP[1][1]*.5/max(z,.3),.22),ph=N1*PI; vec2 om=vec2(cos(ph),sin(ph));
  vec3 D=normalize(uRight)*om.x+normalize(uUp)*om.y,oD=D-V*dot(D,V),ax=normalize(cross(oD,V)),pn=n-ax*dot(n,ax); float ln=length(pn)+1e-5,cn=clamp(dot(pn,V)/ln,-1.,1.),sd=sign(dot(oD,pn)),an=sd*acos(cn),sn=sd*sqrt(1.-cn*cn); vec2 hz=vec2(-sn,sn),st=vec2(om.x*uRes.y/uRes.x,om.y);
  for(int k=0;k<5;k++){ float t=(float(k)+.15+.85*N2)/5.; t=t*t*sr+1.2*e.y; vec3 A=pos(q+st*t)-p,B=pos(q-st*t)-p; float la=length(A)+1e-4,lb=length(B)+1e-4; hz=max(hz,mix(vec2(-sn,sn),vec2(dot(A,V)/la,dot(B,V)/lb),clamp(2.-2.*vec2(la,lb)/R,0.,1.))); }
  float h1=min(acos(clamp(hz.x,-1.,1.))-an,1.5708)+an,h2=max(-acos(clamp(hz.y,-1.,1.))-an,-1.5708)+an,vis=ln*(2.*(cn+(h1+h2)*sn)-cos(2.*h1-an)-cos(2.*h2-an))*.25;
  float touch=1.;      // one line alone may see more than all there is: only the average of many is cut off at that, in FS_BLUR
  if(uTouch>0.&&z<45.){ vec3 w=uCam+p,L=vec3(0.),sum=L; float all=lum(mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)),top=0.;
    float nl=dot(n,uSun); if(uSunCol.g>.01&&nl>0.){ float v=1.; for(int c=0;c<3;c++){ vec3 t=(uSh[c]*vec4(w+n*.06*float(1+c*2),1.)).xyz*.5+.5; vec2 f=abs(t.xy-.5); if(max(f.x,f.y)<.48&&t.z<1.){ v=texture(uShadow,vec4(t.xy,float(c),t.z-.0006)); break; } } top=lum(uSunCol)*nl*v; all+=top; L=uSun; }
    else if(uGridP.w>.5){ ivec2 c=ivec2(floor((w.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)>=0&&max(c.x,c.y)<96) { uvec4 four=texelFetch(uLIdx,ivec2(c.x*6,c.y),0); for(int k=1;k<9;k++){ if((k&3)==0) four=texelFetch(uLIdx,ivec2(c.x*6+(k>>2),c.y),0); uint i=four[k&3]; if(i==0u) break; i&=1023u; vec4 A=lampRow(0,int(i)-1); vec3 l=A.xyz-w; float d2=dot(l,l),t=1.-d2*A.w,nl=dot(n,l); if(t<=0.||nl<=0.) continue; vec4 B=lampRow(1,int(i)-1); float r=inversesqrt(d2+1e-4),v=t*t/(1.+d2*A.w*7.)*nl*r*lum(B.rgb); l*=r; if(B.w>0.) v*=smoothstep(0.,.45,(-dot(l,lampRow(2,int(i)-1).xyz)-B.w)/(1.-B.w)); all+=v; sum+=l*v; if(v>top){ top=v; L=l; } } } }
    float share=top/max(all,1e-5); if(uIndoor>.5){ float many=length(sum)/max(all,1e-5)*.80*smoothstep(.45,.85,n.y); if(share<many){ share=many; L=normalize(sum+n*1e-4); } }      // many tubes of one strength: towards the middle of them, for what lies flat
    if(share>.08){ float len=.10+min(z*.035,.55),j=N2; vec4 h0=uVP*vec4(w+n*(.004+z*.0016)+L*.004,1.),hd=uVP*vec4(L*len,0.); for(int i=0;i<9;i++){ float t=(float(i)+j)/9.; vec4 h=h0+hd*(t*t); vec2 u=h.xy/h.w*.5+.5; if(h.w<.1||min(u.x,u.y)<0.||max(u.x,u.y)>1.) break; float dz=h.w-textureLod(uZ,u,0.).r; if(dz>.004+z*.0025&&dz<.10+len*.6){ touch=1.-share*.85*(1.-t*t)*smoothstep(45.,30.,z); break; } } } }
  o=vec4(vis,z/120.,touch,1.); }
)GLSL";
static const char *FS_BLUR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform vec3 uSunS;
float rays(vec2 u){ vec2 d=uSunS.xy-u; float g=0.,jt=h21(gl_FragCoord.xy); for(int i=0;i<16;i++){ vec2 v=u+d*(float(i)+jt)/16.*.85; if(v.x<0.||v.y<0.||v.x>=1.||v.y>=1.) break; g+=step(3000.,texture(uZ,v).r)*(1.-float(i)/21.); } vec2 a=d*vec2(uRes.x/uRes.y,1.); return g/16.*exp(-dot(a,a)*2.2); }      // open sky between this pixel and the sun
void main(){ vec2 e=1./uRes,s=vec2(0.); float z=texture(uTex,q).g,w=1e-4; for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){ vec3 t=texture(uTex,q+vec2(x,y)*1.5*e).rgb; float k=(.02+max(0.,1.-abs(t.g-z)/(.004+z*.06)))*(x==0?.67:1.)*(y==0?.67:1.); s+=t.rb*k; w+=k; } o=vec4(mix(pow(clamp(s.x/w+.03,0.,1.),1.35),1.,smoothstep(.58,1.17,z)),uSunS.z>0.?rays(q):0.,s.y/w,1.); }
)GLSL";
// Where each pixel was a picture ago, in units of the screen. What did not say so itself stands still, and only the camera moved.
static const char *VEL_GLSL = R"GLSL(
uniform sampler2D uVel,uDepth; uniform mat4 uRe; uniform vec3 uJit; uniform vec2 uLin;
vec2 velOf(vec2 v,ivec2 p,float d){ if(v.x>8.){ vec2 u=(vec2(p)+.5)/vec2(textureSize(uVel,0))-uJit.xy; vec4 h=uRe*vec4(u*2.-1.,d*2.-1.,1.); v=h.w>0.?u-(h.xy/h.w*.5+.5):vec2(0.); } return v; }
vec2 velAt(ivec2 p,float d){ return velOf(texelFetch(uVel,p,0).rg,p,d); }
float zOf(float d){ return uLin.y/(d*2.-1.+uLin.x); }
uniform sampler2D uReach; uniform float uHand,uShut; uniform vec2 uOut;
// Motion blur at q of the smoothed picture t, whose alpha is the distance: a gather along the longest way that anything around here came. c, z: what t holds at q. j: a number for this pixel.
// Gives back how long the way is, in pixels; 0: nothing moves, c stays.
float smeared(sampler2D t,vec2 q,float z0,float j,inout vec3 c){ vec2 S=vec2(textureSize(uVel,0)); ivec2 ts=textureSize(uReach,0),sz=ivec2(S)-1,to=textureSize(t,0); vec2 v=texelFetch(uReach,clamp(ivec2(q*S/20.+(vec2(j,fract(j*7.7))-.5)*.6),ivec2(0),ts-1),0).rg*uShut; float L=length(v*uOut); if(L<1.2||z0<uHand) return 0.; if(L>.05*uOut.y){ v*=.05*uOut.y/L; L=.05*uOut.y; }
  float l0=max(length(velAt(clamp(ivec2((q+uJit.xy)*S),ivec2(0),sz),(uLin.y/z0-uLin.x)*.5+.5)*uShut*uOut),.5)*.5,w=1./max(l0,1.); c*=w;
  for(int i=0;i<8;i++){ float k=(float(i)+j)/8.-.5; vec2 u=q+v*k; if(min(u.x,u.y)<0.||max(u.x,u.y)>=1.) continue; float z=abs(texelFetch(t,ivec2(u*vec2(to)),0).a); if(z<uHand) continue; vec3 s=textureLod(t,u,0.).rgb; float l=max(length(velAt(clamp(ivec2((u+uJit.xy)*S),ivec2(0),sz),(uLin.y/z-uLin.x)*.5+.5)*uShut*uOut),.5)*.5,r=abs(k)*L,sp=.04*min(z0,z)+.05,f=clamp(1.-(z-z0)/sp,0.,1.),bk=clamp(1.-(z0-z)/sp,0.,1.);
    k=f*clamp(1.-r/l+.3,0.,1.)/max(l,1.)+bk*clamp(1.-r/l0+.3,0.,1.)/max(l0,1.)+step(r,l)*step(r,l0)/max(min(l,l0),1.); c+=min(s,vec3(24.))*k; w+=k; }
  c/=w; return L; }
)GLSL";
// Smoothing over time, at the size of the window whatever the size of the scene. Every picture is shifted by a part of a pixel; this gathers them, follows what
// moves, and drops from the past whatever the neighbourhood of a pixel cannot explain. uTex comes squeezed (FS_COMP), so that one glint does not outweigh its neighbours.
static const char *FS_TAA = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uHist,uNrm; uniform float uFresh;
vec3 yc(vec3 c){ float t=(c.r+c.b)*.25,g=c.g*.5; return vec3(t+g,(c.r-c.b)*.5,g-t); }
vec3 cy(vec3 y){ float t=y.x-y.z; vec3 c=max(vec3(t+y.y,y.x+y.z,t-y.y),0.); return c/max(1.-lum(c)*uExp,.015); }
vec4 past(vec2 u){ vec2 p=u*uOut,c=floor(p-.5)+.5,f=p-c,w0=f*(-.5+f*(1.-.5*f)),w1=1.+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2.-1.5*f)),w3=f*f*(-.5+.5*f),w12=w1+w2; vec2 a=(c-1.)/uOut,b=(c+w2/w12)/uOut,d=(c+2.)/uOut;
  vec4 s=textureLod(uHist,b,0.); float z=s.a; s=vec4(s.rgb,1.)*(w12.x*w12.y); s+=vec4(textureLod(uHist,vec2(a.x,b.y),0.).rgb,1.)*(w0.x*w12.y)+vec4(textureLod(uHist,vec2(d.x,b.y),0.).rgb,1.)*(w3.x*w12.y)+vec4(textureLod(uHist,vec2(b.x,a.y),0.).rgb,1.)*(w12.x*w0.y)+vec4(textureLod(uHist,vec2(b.x,d.y),0.).rgb,1.)*(w12.x*w3.y); return vec4(max(s.rgb/s.a,0.),z); }
void main(){ ivec2 sz=textureSize(uTex,0),top=sz-1; vec2 s=(q+uJit.xy)*vec2(sz),e=1./vec2(sz); ivec2 b=ivec2(floor(s)),dp; vec3 m1=vec3(0.),m2=m1,acc=m1,lo=vec3(1e9),hi=-lo; float wa=0.,wm=0.,up=max(1.,uOut.y*e.y),re=0.;
  vec2 f=(fract(s)-.5)*up; vec3 wx=vec3(-up,0.,up)-f.x,wy=vec3(-up,0.,up)-f.y; wx=exp(-2.29*wx*wx); wy=exp(-2.29*wy*wy);
  for(int y=0;y<3;y++)for(int x=0;x<3;x++){ vec3 c=yc(texelFetch(uTex,clamp(b+ivec2(x,y)-1,ivec2(0),top),0).rgb); float w=wx[x]*wy[y]; acc+=c*w; wa+=w; wm=max(wm,w); m1+=c; m2+=c*c; lo=min(lo,c); hi=max(hi,c); }
  vec4 A=textureGather(uDepth,vec2(b)*e),B=textureGather(uDepth,vec2(b+ivec2(1,0))*e),C=textureGather(uDepth,vec2(b+ivec2(0,1))*e),D=textureGather(uDepth,vec2(b+1)*e);      // the nearest of the nine says how this place moves
  vec3 n=vec3(-1.,-1.,A.w); if(A.z<n.z) n=vec3(0.,-1.,A.z); if(B.z<n.z) n=vec3(1.,-1.,B.z); if(A.x<n.z) n=vec3(-1.,0.,A.x); if(A.y<n.z) n=vec3(0.,0.,A.y); if(B.y<n.z) n=vec3(1.,0.,B.y); if(C.x<n.z) n=vec3(-1.,1.,C.x); if(C.y<n.z) n=vec3(0.,1.,C.y); if(D.y<n.z) n=vec3(1.,1.,D.y);
  float dn=n.z,z=zOf(dn); dp=clamp(b+ivec2(n.xy),ivec2(0),top); vec3 cur=acc/max(wa,1e-5); if(uFresh>.5){ o=vec4(cy(cur),z); return; }
  re=texelFetch(uNrm,clamp(b,ivec2(0),top),0).a; vec2 uv=(vec2(dp)+.5)*e-uJit.xy,v=texelFetch(uVel,dp,0).rg; vec4 cm=uRe*vec4(uv*2.-1.,dn*2.-1.,1.); vec2 cv=uv-(cm.xy/cm.w*.5+.5); if(v.x>8.) v=cm.w>0.?cv:vec2(0.); vec2 h=q-v; float mv=length(v*uOut),a,ob=smoothstep(.2,1.5,length((v-cv)*uOut));      // ob: it moves by itself, bends and turns, and the past is worth less
  if(min(h.x,h.y)<0.||max(h.x,h.y)>1.){ o=vec4(cy(cur),z); return; }
  vec4 H=mv<.004?texelFetch(uHist,ivec2(gl_FragCoord.xy),0):past(h); float left=step(H.a,-1e-3)*(1.-smoothstep(.05,.4,ob)),zs=ob>.5?-z:z; H.a=abs(H.a); vec3 old=yc(H.rgb/(1.+lum(H.rgb)*uExp)); m1/=9.; vec3 sg=sqrt(max(m2/9.-m1*m1,0.)); float still=(1.-smoothstep(.05,.6,mv))*(1.-ob),lost=smoothstep(.10,.22,(z-H.a)/z-.04)*step(1e-3,H.a); lost=max(lost,left);      // the depth is kept with a minus for what moved by itself: where such a thing has just left the ground behind it, nothing of it may stay, however close it was
  float gm=mix(mix(mix(1.5,1.,smoothstep(1.,16.,mv)),.75,ob),.6,lost); vec3 bl=max(m1-sg*gm,lo),bh=min(m1+sg*gm,hi),mid=(bl+bh)*.5,ex=(bh-bl)*.5+1e-4,of=old-mid,un=abs(of/ex); float far_=max(un.x,max(un.y,un.z)); vec3 cl=far_>1.?mid+of/far_:old; old=mix(cl,old,still*(1.-lost)*.55*(1.-re));      // a wire that this picture missed is still there in the last one
  float df=abs(cur.x-old.x)/max(max(cur.x,old.x),.12),k=1.-df; a=mix(.13,.045,k*k); a=mix(a,max(a,.10),smoothstep(2.,24.,mv)); a*=mix(1.,wm,min((up-1.)*4.,1.)); a=max(a,max(ob*.22,max(lost*.40,max(re*.75,left*.9)))); cur=mix(cur,m1,left*.5);
  o=vec4(cy(mix(old,cur,a)),zs); if(any(isnan(o))) o=vec4(cy(cur),z); }
)GLSL";
// Motion blur: the longest way anything went within each tile, then in the tiles around it. The gather along it is smeared() above; FS_BLURM is for pictures out of focus or on tape, else FS_POST does it.
static const char *FS_TILE = R"GLSL(
out vec4 o; void main(){ ivec2 sz=textureSize(uVel,0),t=ivec2(gl_FragCoord.xy)*20; vec2 m=vec2(0.),v[16]; float l=0.,d[16]; for(int i=0;i<16;i++){ ivec2 p=min(t+ivec2(i&3,i>>2)*5+2,sz-1); d[i]=texelFetch(uDepth,p,0).r; v[i]=texelFetch(uVel,p,0).rg; }      // all reads first, so that none waits for another
  for(int i=0;i<16;i++){ vec2 w=velOf(v[i],min(t+ivec2(i&3,i>>2)*5+2,sz-1),d[i]); float k=zOf(d[i])<uHand?0.:dot(w,w); if(k>l){ l=k; m=w; } } o=vec4(m,0.,1.); }
)GLSL";
static const char *FS_REACH = R"GLSL(
out vec4 o; uniform sampler2D uTex; void main(){ ivec2 c=ivec2(gl_FragCoord.xy),sz=textureSize(uTex,0); vec2 m=vec2(0.); float l=0.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ vec2 v=texelFetch(uTex,clamp(c+ivec2(x,y),ivec2(0),sz-1),0).rg; float k=dot(v,v); if(k>l){ l=k; m=v; } } o=vec4(m,0.,1.); }
)GLSL";
static const char *FS_BLURM = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFrame; void main(){ vec4 s=textureLod(uTex,q,0.); vec3 c=s.rgb; smeared(uTex,q,abs(s.a),ign(gl_FragCoord.xy,uFrame),c); o=vec4(c,1.); }
)GLSL";
// Bloom: nine taps down over six by six pixels, a small tent up, and no threshold: every light spreads a little, as it does in a lens.
static const char *FS_DOWN = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFirst; vec3 T(vec2 u){ return min(textureLod(uTex,u,0.).rgb,vec3(48.)); }
void main(){ vec2 e=(uFirst>.5?2.:1.75)/vec2(textureSize(uTex,0)); vec3 s=vec3(0.); float sum=0.; for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){ vec3 c=T(q+e*vec2(x,y)); float w=(x==0?2.:1.)*(y==0?2.:1.); if(uFirst>.5) w/=1.+lum(c)*uExp*.35; s+=c*w; sum+=w; }      // one glint must not flash up as a disc
  o=vec4(s/sum,1.); }
)GLSL";
// All that is smaller goes up in one pass, each through a smooth cubic, and is added to the largest.
static const char *FS_UP = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uNrm,uHist;
vec3 up(sampler2D t){ vec2 z=vec2(textureSize(t,0)),p=q*z-.5,f=fract(p),g=f*f,h=g*f,w0=(1.-3.*(f-g)-h)/6.,w1=(4.-6.*g+3.*h)/6.,w3=h/6.,w2=1.-w0-w1-w3,a=w0+w1,b=w2+w3,u=(p-f-.5+w1/a)/z,v=(p-f+1.5+w3/b)/z;
  return (texture(t,u).rgb*a.x+texture(t,vec2(v.x,u.y)).rgb*b.x)*a.y+(texture(t,vec2(u.x,v.y)).rgb*a.x+texture(t,v).rgb*b.x)*b.y; }
void main(){ o=vec4((up(uTex)+.9*up(uBloom)+.81*up(uNrm)+.729*up(uHist))*.4263,1.); }
)GLSL";
static const char *FS_POST = R"GLSL(
in vec2 q; flat in float vEye; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ; uniform vec3 uSunS; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar,uHeadroom,uSharp,uTone,uFilm,uFrame;
float lin(vec2 u){ ivec2 sz=textureSize(uDepth,0); float z=texelFetch(uDepth,clamp(ivec2((u+uJit.xy)*vec2(sz)),ivec2(0),sz-1),0).r*2.-1.; return 2.*uNear*uFar/(uFar+uNear-z*(uFar-uNear)); }
vec3 scene(vec2 u){ return textureLod(uTex,u,0.).rgb; }
vec3 right_,left_,over_,under_;      // the neighbours that keen() has read
float keen(vec2 u,vec3 c){      // contrast adaptive sharpening that cannot overshoot its neighbours: what to multiply c with
  if(uSharp<=0.) return 1.; vec2 e=1./vec2(textureSize(uTex,0)); right_=scene(u+vec2(e.x,0.)),left_=scene(u-vec2(e.x,0.)),over_=scene(u+vec2(0.,e.y)),under_=scene(u-vec2(0.,e.y)); vec4 l=vec4(lum(right_),lum(left_),lum(over_),lum(under_))*uExp; l=l/(1.+l); float m=lum(c)*uExp; m=m/(1.+m); float lo=min(m,min(min(l.x,l.y),min(l.z,l.w))),hi=max(m,max(max(l.x,l.y),max(l.z,l.w)));
  float k=clamp(min(lo,1.-hi)/max(hi,1e-3),0.,1.),w=-uSharp*sqrt(k)*.2,t=(m+(l.x+l.y+l.z+l.w)*w)/(1.+4.*w); t=clamp(t,lo,hi); return clamp((t/max(1.-t,.02))/max(m/max(1.-m,.02),1e-4),.6,1.6); }
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
// Film: channels leak into each other before the curve, so that a light too bright for the screen goes towards white instead of a flat primary.
vec3 film(vec3 x){ const mat3 I=mat3(.8566,.1373,.1119,.0951,.7612,.0768,.0483,.1015,.8113),O=mat3(1.1271,-.1413,-.1413,-.1107,1.1578,-.1107,-.0165,-.0165,1.2519); vec3 y=clamp(O*aces(I*x),0.,1.);
  float h=max(x.r,max(x.g,x.b)),l=min(x.r,min(x.g,x.b)),a=max(y.r,max(y.g,y.b)),b=min(y.r,min(y.g,y.b)); vec3 own; if(uIndoor>.5) own=b+(a-b)*(x-l)/max(h-l,1e-4); else own=aces(x); return mix(y,own,.8*step(1e-4,h-l)*(1.-smoothstep(1.2,7.,h))); }      // the leak turns red into orange, so what is not a light keeps its own hue. Up in the city it takes the curve without the leak, for which paint and skin were mixed: strictly its own hue makes yellow cabs orange
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  vec4 mid_=textureLod(uTex,u,0.); vec3 c=mid_.rgb; float way=0.;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=mix(mid_.rgb*keen(u,mid_.rgb),s/w,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else { if(uShut>0.) way=smeared(uTex,u,abs(mid_.a),ign(gl_FragCoord.xy,uFrame),c); if(way<5.) c*=mix(keen(u,mid_.rgb),1.,smoothstep(1.2,5.,way)); }      // what is drawn out has nothing left to sharpen
  if(way<5.&&uVhs<.01&&uSharp*uFilm>0.){ vec2 ce=(q-.5)*dot(q-.5,q-.5)*.0032*uSharp,p=ce*vec2(textureSize(uTex,0)),n=abs(p); float r,b; if(max(n.x,n.y)<1.){ vec3 m=mid_.rgb,x0=p.x>0.?left_:right_,x1=p.x>0.?right_:left_,y0=p.y>0.?under_:over_,y1=p.y>0.?over_:under_; r=m.r+(x0.r-m.r)*n.x+(y0.r-m.r)*n.y; b=m.b+(x1.b-m.b)*n.x+(y1.b-m.b)*n.y; } else { r=scene(u-ce).r; b=scene(u+ce).b; }
    float dull=1./max(way,1.); c.r*=mix(1.,clamp(r/max(mid_.r,1e-4),.5,2.),dull); c.b*=mix(1.,clamp(b/max(mid_.b,1e-4),.5,2.),dull); }      // a trace of colour at the rim, as any lens has: less than a pixel lies between neighbours that are known. An edge that is drawn out has less of it
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  if(uFilm>0.){ vec3 bl=texture(uBloom,u).rgb*.4055; c=mix(c,bl,(.040+.030*uNight)*(1.+.7*uVhs)*uFilm); if(lum(bl)*uExp>1.2) c+=bl*smoothstep(.45,.80,nsl(q*vec2(uRes.x/uRes.y,1.)*.9,2.)*.6+nsl(q*3.1+.3,1.)*.4)*smoothstep(1.2,7.,lum(bl)*uExp)*.05*uFilm; }      // without it nothing is drawn into uBloom, which may hold anything. Dirt on the glass, before bright lights
  if(uSunS.z>0.) c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.24*uSunS.z;
  vec3 exposed=c*uExp*vEye*(1.+.16*uVhs);
  exposed=clamp(mix(exposed,vec3(0.),isnan(exposed)),0.,65504.);
  c=pow(uTone>.5?film(exposed):aces(exposed),vec3(1./2.2));
  float l=dot(c,vec3(.299,.587,.114)); c=mix(vec3(l),c,uSat*mix(1.,.45+.55*smoothstep(.02,.32,l),uNight)); c=mix(c,c*c*(3.-2.*c),uIndoor>.5?.46:.24*(1.-.45*uNight)); c*=mix(mix(vec3(1.005,1.,.995),vec3(.97,1.,1.05),uNight),vec3(1.035,1.0,.945),smoothstep(.12,.80,l)); c+=vec3(.012,.008,.004)*(1.-l)*(1.-uNight);
  vec2 vq=q-.5; c*=1.-dot(vq,vq)*(.50+.22*uVhs); 
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*mix(.004,.012,uFilm);
  if(uHeadroom>1.){
    // Leave diffuse tones and the overlay at paper white. Roll the scene
    // highlights toward the display peak with a single gain for all channels.
    vec3 h=max(exposed-.85,vec3(0.));
    float high=max(max(h.r,h.g),h.b), extra=uHeadroom-1.;
    h*=high/(high+.55);
    float gain=extra/(extra+max(max(h.r,h.g),h.b));
    c=pow(pow(clamp(c,0.,1.),vec3(2.2))+gain*h*(1.-dot(vq,vq)*.5),vec3(1./2.2));
  }
  o=vec4(c*uFade,1.); }
)GLSL";

static const char *VS_UI = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC; uniform vec2 uScr; out vec2 vU; out vec4 vC; void main(){ vU=aUV; vC=aC; gl_Position=vec4(aP.x/uScr.x*2.-1.,1.-aP.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_UI = R"GLSL(
in vec2 vU; in vec4 vC; out vec4 o; uniform sampler2D uFont; void main(){ float a=vU.x<0.?1.:texture(uFont,vU).r; o=vec4(vC.rgb,vC.a*a); }
)GLSL";

// A program and its uniforms. Their names are literals and keep their address, so after the first time the address alone finds them. What was sent last is remembered, and the same
// value is not sent again: nobody may set these uniforms any other way.
struct Prog {
  GLuint id = 0;
  struct Uniform {
    std::string name;
    GLint at;
    int n = 0;  // how many floats were sent last, -1: a whole number, 0: nothing yet
    float was[16] = {};
  };
  std::vector<Uniform> all;
  struct Known {
    const char *name = nullptr;
    int i = 0;
  } known[64];
  int knowns = 0;
  Uniform &find(const char *n) {
    size_t h = (size_t)((uint64_t)(uintptr_t)n * 0x9E3779B97F4A7C15ull >> 58);
    for (int k = 0; k < 64 && known[h].name; k++, h = (h + 1) & 63)
      if (known[h].name == n) return all[known[h].i];
    size_t i = 0;
    while (i < all.size() && all[i].name != n) i++;
    if (i == all.size()) {
      all.emplace_back();
      all[i].name = n;
      all[i].at = glGetUniformLocation(id, n);
    }
    if (knowns < 60) known[h] = {n, (int)i}, knowns++;
    return all[i];
  }
  static bool other(Uniform &q, const void *v, int n) {
    const size_t bytes = (n < 0 ? 1 : n) * sizeof(float);
    if (q.at < 0 || (q.n == n && !memcmp(q.was, v, bytes))) return false;
    memcpy(q.was, v, bytes);
    q.n = n;
    return true;
  }
  void use() { glUseProgram(id); }
  template <size_t N>
  GLint u(const char (&n)[N]) { return find(n).at; }  // for whoever sends it himself, every time
  template <size_t N>
  void f(const char (&n)[N], float a) {
    if (Uniform &q = find(n); other(q, &a, 1)) glUniform1f(q.at, a);
  }
  template <size_t N>
  void i(const char (&n)[N], int a) {
    if (Uniform &q = find(n); other(q, &a, -1)) glUniform1i(q.at, a);
  }
  template <size_t N>
  void v2(const char (&n)[N], float a, float b) {
    const float v[] = {a, b};
    if (Uniform &q = find(n); other(q, v, 2)) glUniform2f(q.at, a, b);
  }
  template <size_t N>
  void v3(const char (&n)[N], vec3 a) {
    const float v[] = {a.x, a.y, a.z};
    if (Uniform &q = find(n); other(q, v, 3)) glUniform3f(q.at, a.x, a.y, a.z);
  }
  template <size_t N>
  void m(const char (&n)[N], const mat4 &a) {
    if (Uniform &q = find(n); other(q, a.m, 16)) glUniformMatrix4fv(q.at, 1, GL_FALSE, a.m);
  }
};
// Every sampler keeps one texture unit for good, so a pass only binds what changes.
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER, TU_GRAIN, TU_ENV, TU_IRR, TU_LAMPSH };
// Whether the table of lamps fits into a uniform block, which most cards read faster than a texture. All machines of today have room for it, the oldest drivers of OpenGL 4.1 need not.
static bool lampRows() {
  static const bool fits = [] {
    GLint most = 0;
    glGetIntegerv(GL_MAX_UNIFORM_BLOCK_SIZE, &most);
    return most >= 1920 * 16;
  }();
  return fits;
}
static GLuint compileStage(GLenum t, const char *name, const char *src, bool common, const std::string &defs, const char *extra = "") {
  GLuint s = glCreateShader(t);
  if (!s) {
    fprintf(stderr, "cannot create shader %s\n", name);
    return 0;
  }
  const char *p[6] = {"#version 410 core\n", lampRows() ? "#define LAMPROWS\n" : "", defs.c_str(), common ? GLSL_COMMON : "", extra, src};
  glShaderSource(s, 6, p, nullptr);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096]{};
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    fprintf(stderr, "shader %s failed:\n%s\n", name, log);
    glDeleteShader(s);
    return 0;
  }
  return s;
}
// Optional display passes can fall back to the window framebuffer if shader creation fails.
static Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs = "", bool vsCommon = false,
                     bool fsCommon = true, bool optional = false, const char *extra = "") {
  Prog p;
  GLuint a = compileStage(GL_VERTEX_SHADER, name, vs, vsCommon, defs);
  GLuint b = a ? compileStage(GL_FRAGMENT_SHADER, name, fs, fsCommon, defs, extra) : 0;
  if (a && b) {
    p.id = glCreateProgram();
    if (p.id) {
      glAttachShader(p.id, a);
      glAttachShader(p.id, b);
      glLinkProgram(p.id);
      GLint ok = 0;
      glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
      if (!ok) {
        char log[4096]{};
        glGetProgramInfoLog(p.id, sizeof log, nullptr, log);
        fprintf(stderr, "link %s failed:\n%s\n", name, log);
        glDeleteProgram(p.id);
        p.id = 0;
      }
    } else {
      fprintf(stderr, "cannot create program %s\n", name);
    }
  }
  if (a) glDeleteShader(a);
  if (b) glDeleteShader(b);
  if (!p.id) {
    if (!optional) exit(1);
    return p;
  }
  GLuint k = glGetUniformBlockIndex(p.id, "Frame");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 0);
  k = glGetUniformBlockIndex(p.id, "Lamps");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 1);
  p.use();
  static const std::pair<const char *, int> un[] = {{"uNoise", TU_NOISE}, {"uAtlas", TU_ATLAS}, {"uRefl", TU_REFL}, {"uShadow", TU_SHADOW}, {"uWear", TU_WEAR},
                                                    {"uLDat", TU_LDAT},   {"uLIdx", TU_LIDX},   {"uWave", TU_WAVE}, {"uWords", TU_WORDS},   {"uDef", TU_DEF},
                                                    {"uLeaf", TU_LEAF},   {"uMeter", TU_METER}, {"uTex", TU_A},     {"uZ", TU_B},           {"uDepth", TU_C},
                                                    {"uNrm", TU_DEF},     {"uVel", TU_WORDS},   {"uHist", TU_WEAR}, {"uAir", TU_REFL}, {"uReach", TU_REFL},
                                                    {"uBloom", TU_D},     {"uSsr", TU_D},       {"uCarCity", TU_D},       {"uAO", TU_E},      {"uDim", TU_E},      {"uRoof", TU_E},        {"uFont", TU_A},
                                                    {"uGrain", TU_GRAIN}, {"uEnv", TU_ENV},     {"uIrr", TU_IRR},   {"uLampSh", TU_LAMPSH}, {"uSrc", TU_A}};
  for (auto &q : un) {
    GLint l = glGetUniformLocation(p.id, q.first);
    if (l >= 0) glUniform1i(l, q.second);
  }
  return p;
}

// Side planes of a view volume; meshes are skipped chunk by chunk when they fall outside.
struct Cull {
  vec4 p[6];
  int n;
  const std::vector<Cull> *some = nullptr;  // smaller volumes, if only what lies in one of them counts
  float side[8][4];  // the first four planes again, all their x together and so on, then the same without signs
  Cull(const mat4 &a, bool persp) : n(persp ? 5 : 4) {  // shadow volumes only use the four sides (casters may sit nearer the sun)
    const float *m = a.m;
    for (int i = 0; i < n; i++) {
      int r = i / 2;
      float s = i & 1 ? -1.f : 1.f;
      vec4 q{m[3] + s * m[r], m[7] + s * m[4 + r], m[11] + s * m[8 + r], m[15] + s * m[12 + r]};
      float l = 1 / len(vec3{q.x, q.y, q.z});
      p[i] = {q.x * l, q.y * l, q.z * l, q.w * l};
    }
    for (int i = 0; i < 4; i++) {
      const float q[] = {p[i].x, p[i].y, p[i].z, p[i].w};
      for (int k = 0; k < 4; k++) side[k][i] = q[k], side[k + 4][i] = fabsf(q[k]);
    }
  }
  Cull &ends(const mat4 &a) {  // nothing beyond the far end either: a lamp reaches only so far
    const float *m = a.m;
    const vec4 q{m[3] - m[2], m[7] - m[6], m[11] - m[10], m[15] - m[14]};
    const float l = 1 / len(vec3{q.x, q.y, q.z});
    p[n++] = {q.x * l, q.y * l, q.z * l, q.w * l};
    return *this;
  }
  bool out(vec3 c, vec3 h) const {
#if defined(__SSE2__) && !defined(__FMA__)
    auto at = [&](int k, float f) { return _mm_mul_ps(_mm_loadu_ps(side[k]), _mm_set1_ps(f)); };
    const __m128 d = _mm_add_ps(_mm_add_ps(_mm_add_ps(at(0, c.x), at(1, c.y)), at(2, c.z)), _mm_loadu_ps(side[3])), e = _mm_add_ps(_mm_add_ps(at(4, h.x), at(5, h.y)), at(6, h.z));
    if (_mm_movemask_ps(_mm_cmplt_ps(d, _mm_xor_ps(e, _mm_set1_ps(-0.f))))) return true;
    for (int i = 4; i < n; i++) {
#else
    for (int i = 0; i < n; i++) {
#endif
      const vec4 &q = p[i];
      if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -(fabsf(q.x) * h.x + fabsf(q.y) * h.y + fabsf(q.z) * h.z)) return true;
    }
    return some && std::all_of(some->begin(), some->end(), [&](const Cull &q) { return q.out(c, h); });
  }
  bool out(vec3 c, float r) const {
    for (int i = 0; i < n; i++) {
      const vec4 &q = p[i];
      if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -r) return true;
    }
    return some && std::all_of(some->begin(), some->end(), [&](const Cull &q) { return q.out(c, r); });
  }
  // Which of n balls (their x, y, z and radius, in rows with room for a multiple of four) lie inside: a byte each.
  void balls(const float *x, const float *y, const float *z, const float *r, size_t count, uint8_t *in) const {
#if defined(__SSE2__) && !defined(__FMA__)
    for (size_t i = 0; i < count; i += 4) {
      const __m128 X = _mm_loadu_ps(x + i), Y = _mm_loadu_ps(y + i), Z = _mm_loadu_ps(z + i), R = _mm_xor_ps(_mm_loadu_ps(r + i), _mm_set1_ps(-0.f));
      __m128 gone = _mm_setzero_ps();
      for (int k = 0; k < n; k++) {
        const __m128 d = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(p[k].x), X), _mm_mul_ps(_mm_set1_ps(p[k].y), Y)), _mm_mul_ps(_mm_set1_ps(p[k].z), Z)), _mm_set1_ps(p[k].w));
        gone = _mm_or_ps(gone, _mm_cmplt_ps(d, R));
      }
      const uint32_t four = (uint32_t)_mm_cvtsi128_si32(_mm_packs_epi16(_mm_packs_epi32(_mm_castps_si128(gone), _mm_setzero_si128()), _mm_setzero_si128())) ^ 0xffffffffu;
      memcpy(in + i, &four, 4);
    }
#else
    for (size_t i = 0; i < count; i++) in[i] = !out({x[i], y[i], z[i]}, r[i]);
#endif
    if (some)
      for (size_t i = 0; i < count; i++) in[i] = in[i] && !out({x[i], y[i], z[i]}, r[i]);
  }
};

// What tall walls hide: a small picture of 1 / distance, drawn on the CPU from the big walls nearest the camera. Whatever lies wholly behind it is never sent
// to the GPU.
struct Veil {
  static const int VW = 320, VH = 192, BK = 8;
  std::vector<float> z, lo;
  mat4 M;  // z: per pixel; lo: smallest value of each 8 x 8 block
  void begin(const mat4 &vp) {
    M = vp;
    z.assign(VW * VH, 0.f);
    lo.assign(VW / BK * (VH / BK), 0.f);
  }
  vec4 clip(vec3 p) const {
    const float *m = M.m;
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], 0, m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]};
  }
  static vec3 pixel(vec4 c) {
    float i = 1 / c.w;
    return {(c.x * i * .5f + .5f) * VW, (c.y * i * .5f + .5f) * VH, i};
  }
  void wall(const vec3 *p, int top = 0, int end = VH) {  // only the rows from top up to end
    vec4 a[3] = {clip(p[0]), clip(p[1]), clip(p[2])};
    vec3 q[4];
    int n = 0;
    const float N = .4f;
    for (int i = 0; i < 3; i++) {
      const vec4 &u = a[i], &v = a[(i + 1) % 3];
      if (u.w > N) q[n++] = pixel(u);
      if ((u.w > N) != (v.w > N)) {
        float t = (N - u.w) / (v.w - u.w);
        q[n++] = pixel({lerpM(u.x, v.x, t), lerpM(u.y, v.y, t), 0, N});
      }
    }
    for (int k = 2; k < n; k++) {
      vec3 A = q[0], B = q[k - 1], C = q[k];
      float ar = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
      if (fabsf(ar) < .5f) continue;
      if (ar < 0) {
        std::swap(B, C);
        ar = -ar;
      }
      float gx = ((B.z - A.z) * (C.y - A.y) - (C.z - A.z) * (B.y - A.y)) / ar, gy = ((C.z - A.z) * (B.x - A.x) - (B.z - A.z) * (C.x - A.x)) / ar,
            z0 = A.z - gx * A.x - gy * A.y - .5f * (fabsf(gx) + fabsf(gy));
      int y0 = std::max(top, (int)std::min({A.y, B.y, C.y})), y1 = std::min(end - 1, (int)std::max({A.y, B.y, C.y}));
      const vec3 *e[4] = {&A, &B, &C, &A};
      for (int y = y0; y <= y1; y++) {
        float cy = y + .5f, l = 0, r = VW;
        for (int i = 0; i < 3; i++) {
          float dx = e[i + 1]->x - e[i]->x, dy = e[i + 1]->y - e[i]->y, f = dx * (cy - e[i]->y) + dy * e[i]->x;
          if (dy > 1e-6f)
            r = std::min(r, f / dy);
          else if (dy < -1e-6f)
            l = std::max(l, f / dy);
          else if (f < 0)
            r = -1;
        }
        float *o = &z[y * VW], v = z0 + gy * cy + gx * .5f;
        for (int x = std::max(0, (int)ceilf(l - .5f)), xe = std::min(VW - 1, (int)floorf(r - .5f)); x <= xe; x++) o[x] = std::max(o[x], v + gx * x);
      }
    }
  }
  void finish(int top = 0, int end = VH) {
    for (int b = top / BK; b < end / BK; b++)
      for (int a = 0; a < VW / BK; a++) {
        float m = 1e9f;
        for (int y = 0; y < BK; y++)
          for (int x = 0; x < BK; x++) m = std::min(m, z[(b * BK + y) * VW + a * BK + x]);
        lo[b * (VW / BK) + a] = m;
      }
  }
  bool hides(vec3 c, vec3 h) const {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, zn = 0;
#if defined(__SSE2__) && !defined(__FMA__)
    const float *m = M.m;
    __m128 lx = _mm_set1_ps(1e9f), ly = lx, hx = _mm_set1_ps(-1e9f), hy = hx, hz = _mm_setzero_ps();
    const __m128 X = _mm_setr_ps(c.x - h.x, c.x + h.x, c.x - h.x, c.x + h.x), Y = _mm_setr_ps(c.y - h.y, c.y - h.y, c.y + h.y, c.y + h.y), half = _mm_set1_ps(.5f);
    for (int k = 0; k < 2; k++) {  // four corners at a time
      const __m128 Z = _mm_set1_ps(k ? c.z + h.z : c.z - h.z);
      auto row = [&](int r) {
        return _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(m[r]), X), _mm_mul_ps(_mm_set1_ps(m[4 + r]), Y)), _mm_mul_ps(_mm_set1_ps(m[8 + r]), Z)), _mm_set1_ps(m[12 + r]));
      };
      const __m128 w = row(3);
      if (_mm_movemask_ps(_mm_cmplt_ps(w, _mm_set1_ps(.3f)))) return false;
      const __m128 i = _mm_div_ps(_mm_set1_ps(1), w), sx = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(_mm_mul_ps(row(0), i), half), half), _mm_set1_ps(VW)),
                   sy = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(_mm_mul_ps(row(1), i), half), half), _mm_set1_ps(VH));
      lx = _mm_min_ps(lx, sx), hx = _mm_max_ps(hx, sx), ly = _mm_min_ps(ly, sy), hy = _mm_max_ps(hy, sy), hz = _mm_max_ps(hz, i);
    }
    auto least = [](__m128 v) { v = _mm_min_ps(v, _mm_movehl_ps(v, v)); return _mm_cvtss_f32(_mm_min_ss(v, _mm_shuffle_ps(v, v, 1))); };
    auto most = [](__m128 v) { v = _mm_max_ps(v, _mm_movehl_ps(v, v)); return _mm_cvtss_f32(_mm_max_ss(v, _mm_shuffle_ps(v, v, 1))); };
    x0 = least(lx), y0 = least(ly), x1 = most(hx), y1 = most(hy), zn = most(hz);
#else
    for (int i = 0; i < 8; i++) {
      vec4 q = clip({c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)});
      if (q.w < .3f) return false;
      vec3 s = pixel(q);
      x0 = std::min(x0, s.x);
      x1 = std::max(x1, s.x);
      y0 = std::min(y0, s.y);
      y1 = std::max(y1, s.y);
      zn = std::max(zn, s.z);
    }
#endif
    int a0 = std::max(0, (int)floorf(x0) - 1), a1 = std::min(VW - 1, (int)floorf(x1) + 1), b0 = std::max(0, (int)floorf(y0) - 1),
        b1 = std::min(VH - 1, (int)floorf(y1) + 1);
    if (a0 > a1 || b0 > b1) return true;
    zn *= 1.002f;  // a pixel of margin, so nothing peeps past the edge of a wall
    if (z[(b0 + b1) / 2 * VW + (a0 + a1) / 2] <= zn) return false;  // most of what can be seen can be seen in its middle
    for (int b = b0 / BK; b <= b1 / BK; b++)
      for (int a = a0 / BK; a <= a1 / BK; a++) {
        if (lo[b * (VW / BK) + a] > zn) continue;
        const int ya = std::max(b0, b * BK), ye = std::min(b1, b * BK + BK - 1), xa = std::max(a0, a * BK), xe = std::min(a1, a * BK + BK - 1);
        if (ye - ya == BK - 1 && xe - xa == BK - 1) return false;  // all of the block counts, and somewhere in it lies its smallest value
        for (int y = ya; y <= ye; y++)
          for (int x = xa; x <= xe; x++)
            if (z[y * VW + x] <= zn) return false;
      }
    return true;
  }
};

// Families of materials, one shader each. Ground never casts shadows; panes are blended last.
enum Fam : uint8_t { FM_BASE, FM_GROUND, FM_WALL, FM_RICH, FM_CUT, FM_PANE, FM_DEEP, FM_N };
static Fam famOf(uint8_t m) {
  switch (m) {
    case M_ASPHALT:
    case M_PAINT:
    case M_SIDEWALK:
    case M_PAVER:
      return FM_GROUND;
    case M_BRICK:
    case M_STONE:
    case M_WINDOW:
    case M_FACADE:
    case M_CURTAIN:
      return FM_WALL;
    case M_SHOPWIN:
    case M_WATER:
    case M_RIVER:
    case M_SCREEN:
    case M_GRASS:
    case M_ROCK:
      return FM_RICH;
    case M_SIGN:
    case M_LEAF:
    case M_FENCE:
    case M_HAIR:
      return FM_CUT;
    case M_PANE:
      return FM_PANE;
    case M_TILE:
    case M_CONCRETE:
    case M_TERRAZZO:
    case M_STEEL:
    case M_FLESH:
    case M_GORE:
      return FM_DEEP;
    default:
      return FM_BASE;
  }
}
struct GVtx {
  vec3 p;
  uint32_t n;
  vec2 uv;
  uint8_t c[4], m[4];
};  // what the GPU gets: 32 bytes, normal in 10 bits an axis
static const int LODS = 4;
static const float LOD_SIZE[LODS] = {0, .06f, .15f, .4f};  // levels of detail: parts below this size in metres are gone and points closer than it are merged
struct Chunk {
  vec3 c, h;
  uint32_t first[LODS], n[LODS];
  Fam fam;
  bool stirs = false;  // has leaves that move in the wind
  uint32_t look = 0;  // of what moves: another number when it has moved. 0: nobody has looked
};  // centre, half size, index range of each level
static const float WALL_LEAST = .003f;  // how much of the view a wall must fill to be worth drawing into the veil
struct WallFace {
  vec3 n, c;
  float reach, r;
};  // one big triangle of a wall as Renderer::choose() asks for it. n: square to it, twice its area long; c: its middle; reach: the square of the distance up to which it hides enough
struct Cooked {
  std::vector<GVtx> v;
  std::vector<uint32_t> i;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  std::vector<WallFace> face;
  vec3 lo, hi;
};  // a mesh sorted for the GPU, and the corners of its biggest walls; made on any thread
// Finds equal keys: same(i, j) compares two items, hash(i) mixes one; returns for each item the first one equal to it.
template <class H, class E>
static std::vector<uint32_t> firstOf(uint32_t n, H &&hash, E &&same) {
  uint32_t cap = 16;
  while (cap < n * 2) cap *= 2;
  std::vector<uint32_t> tab(cap, ~0u), o(n);
  for (uint32_t i = 0; i < n; i++) {
    uint32_t h = hash(i) * 2654435761u;
    for (h = (h ^ h >> 15) & (cap - 1);; h = (h + 1) & (cap - 1)) {
      if (tab[h] == ~0u) {
        tab[h] = o[i] = i;
        break;
      }
      if (same(tab[h], i)) {
        o[i] = tab[h];
        break;
      }
    }
  }
  return o;
}
struct Cell3 {
  int x, y, z;
  bool operator==(const Cell3 &o) const { return x == o.x && y == o.y && z == o.z; }
  uint32_t mix() const { return (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u; }
};
static std::vector<Cell3> cellsOf(const Mesh &m, float k) {
  std::vector<Cell3> o(m.v.size());
  for (size_t i = 0; i < o.size(); i++) {
    vec3 p = m.v[i].p;
    o[i] = {(int)floorf(p.x * k), (int)floorf(p.y * k), (int)floorf(p.z * k)};
  }
  return o;
}
// Coarsest level at which each triangle still shows, judged by the whole connected piece it belongs to: a small box counts as small, a sliver of a wall does
// not.
static std::vector<uint8_t> partLevels(const Mesh &m) {
  const uint32_t nv = (uint32_t)m.v.size();
  auto cl = cellsOf(m, 512);
  auto up = firstOf(nv, [&](uint32_t i) { return cl[i].mix(); }, [&](uint32_t a, uint32_t b) { return cl[a] == cl[b]; });
  auto root = [&](uint32_t i) {
    while (up[i] != i) i = up[i] = up[up[i]];
    return i;
  };
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    uint32_t a = root(m.i[t]), b = root(m.i[t + 1]), c = root(m.i[t + 2]);
    up[b] = a;
    up[root(c)] = a;
  }
  std::vector<vec3> lo(nv, vec3{1e9f, 1e9f, 1e9f}), hi(nv, vec3{-1e9f, -1e9f, -1e9f});
  for (uint32_t i = 0; i < nv; i++) {
    uint32_t r = root(i);
    vec3 p = m.v[i].p;
    lo[r] = {std::min(lo[r].x, p.x), std::min(lo[r].y, p.y), std::min(lo[r].z, p.z)};
    hi[r] = {std::max(hi[r].x, p.x), std::max(hi[r].y, p.y), std::max(hi[r].z, p.z)};
  }
  std::vector<uint8_t> o(m.i.size() / 3);
  for (size_t t = 0; t < o.size(); t++) {
    uint32_t r = root(m.i[t * 3]);
    vec3 d = hi[r] - lo[r];
    float a = std::max(d.x, std::max(d.y, d.z)), c = std::min(d.x, std::min(d.y, d.z)), b = d.x + d.y + d.z - a - c, s = sqrtf(a * std::max(b, a * .02f));
    int k = LODS - 1;
    while (k > 0 && s < LOD_SIZE[k] * 1.5f) k--;
    o[t] = famOf(m.v[m.i[t * 3]].m[0]) == FM_CUT ? LODS - 1 : (uint8_t)k;
  }
  return o;  // leaves are small but make up a tree
}
// Sorts triangles by family and cell, turns them to face along their normals, and adds the coarser levels, which use the same vertices. grain: cell size in
// metres, 0 for a single cell; lod: false for meshes that are rebuilt every frame.
static Cooked cook(const Mesh &m, float grain, bool lod = true) {
  Cooked o;
  size_t nt = m.i.size() / 3;
  o.i.resize(nt * 3);
  o.v.resize(m.v.size());
  o.lo = {1e9f, 1e9f, 1e9f};
  o.hi = {-1e9f, -1e9f, -1e9f};
  auto cell = [&](float v) { return (uint32_t)std::max(0, std::min(1023, (int)floorf((v + 4096) / grain))); };
  for (size_t k = 0; k < m.v.size(); k++) {
    const Vtx &a = m.v[k];
    auto q = [](float f) { return (uint32_t)((int)lrintf(clampf(f, -1, 1) * 511) & 1023); };
    GVtx &g = o.v[k];
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
  }
  std::vector<uint64_t> key(nt);
  for (size_t t = 0; t < nt; t++) {
    const Vtx &a = m.v[m.i[t * 3]];
    key[t] = (uint64_t)((uint32_t)famOf(a.m[0]) << 20 | (grain > 0 ? cell(a.p.x) << 10 | cell(a.p.z) : 0)) << 32 | (uint32_t)t;
  }
  if (grain > 0)
    std::sort(key.begin(), key.end());
  else {
    size_t at[FM_N + 1] = {};
    for (uint64_t k : key) at[(k >> 52) + 1]++;
    for (int f = 0; f < FM_N; f++) at[f + 1] += at[f];
    std::vector<uint64_t> t(nt);
    for (uint64_t k : key) t[at[k >> 52]++] = k;
    key.swap(t);
  }
  for (size_t t = 0; t < nt;) {
    size_t e = t;
    uint64_t k0 = key[t] >> 32;
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    Chunk c{};
    for (; e < nt && key[e] >> 32 == k0; e++) {
      const uint32_t *w = &m.i[(size_t)(uint32_t)key[e] * 3];
      const Vtx &va = m.v[w[0]], &vb = m.v[w[1]], &vc = m.v[w[2]];
      c.stirs |= va.m[0] == M_LEAF;
      bool rev = lod && dot(cross(vb.p - va.p, vc.p - va.p), va.n + vb.n + vc.n) < 0;
      for (int j = 0; j < 3; j++) {
        uint32_t q = o.i[e * 3 + j] = w[rev ? 2 - j : j];
        vec3 p = m.v[q].p;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
      }
    }
    c.c = (lo + hi) * .5f;
    c.h = (hi - lo) * .5f;
    c.fam = (Fam)(k0 >> 20);
    for (int l = 0; l < LODS; l++) {
      c.first[l] = (uint32_t)t * 3;
      c.n[l] = (uint32_t)(e - t) * 3;
    }
    o.ch.push_back(c);
    o.lo = {std::min(lo.x, o.lo.x), std::min(lo.y, o.lo.y), std::min(lo.z, o.lo.z)};
    o.hi = {std::max(hi.x, o.hi.x), std::max(hi.y, o.hi.y), std::max(hi.z, o.hi.z)};
    t = e;
  }
  for (size_t t = 0; t < nt && lod; t++) {
    const Vtx &a = m.v[o.i[t * 3]], &b = m.v[o.i[t * 3 + 1]], &c = m.v[o.i[t * 3 + 2]];
    if (const vec3 n = cross(b.p - a.p, c.p - a.p); (famOf(a.m[0]) == FM_WALL || a.m[0] == M_ROOF) && len(n) > 20) {
      for (vec3 p : {a.p, b.p, c.p}) o.wall.push_back(p);
      const float r = .5f * sqrtf(len(n)), far_ = sqrtf(len(n) / WALL_LEAST) + r;
      o.face.push_back({n, (a.p + b.p + c.p) / 3, far_ * far_, r});
    }
  }
  if (!lod || nt < 60) return o;
  auto lev = partLevels(m);
  o.i.reserve(nt * 6);
  auto near_ = [&](uint32_t a, uint32_t b) {  // two house fronts share a corner but not their windows: there the texture coordinates have to agree too
    const uint8_t k = m.v[a].m[0];
    if (k != M_FACADE && k != M_CURTAIN && k != M_WINDOW && k != M_SHOPWIN && k != M_SCREEN) return true;
    vec2 d = m.v[a].uv - m.v[b].uv;
    const float t = k == M_SCREEN ? .01f : .8f;
    return fabsf(d.x) < t && fabsf(d.y) < t && abs(m.v[a].c[0] - m.v[b].c[0]) + abs(m.v[a].c[1] - m.v[b].c[1]) + abs(m.v[a].c[2] - m.v[b].c[2]) < 12;
  };
  std::vector<uint32_t> tag(m.v.size());
  for (size_t i = 0; i < tag.size(); i++) {
    const Vtx &v = m.v[i];
    tag[i] = (uint32_t)(lrintf(v.n.x * 1.4f) + 1) | (uint32_t)(lrintf(v.n.y * 1.4f) + 1) << 2 | (uint32_t)(lrintf(v.n.z * 1.4f) + 1) << 4 |
             (uint32_t)v.m[0] << 6 | (uint32_t)(v.c[0] >> 6) << 14 | (uint32_t)(v.c[1] >> 6) << 16 | (uint32_t)(v.c[2] >> 6) << 18 |
             (uint32_t)(v.m[2] >> 5) << 20;
  }
  for (int l = 1; l < LODS; l++) {  // merge points of one material that face the same way and share a cell of this level's size
    auto cl = cellsOf(m, 1 / LOD_SIZE[l]);
    auto rep = firstOf((uint32_t)m.v.size(), [&](uint32_t i) { return cl[i].mix() ^ tag[i] * 40503u; },
                       [&](uint32_t a, uint32_t b) { return tag[a] == tag[b] && cl[a] == cl[b] && near_(a, b); });
    for (auto &c : o.ch) {
      uint32_t f = (uint32_t)o.i.size();
      for (uint32_t k = c.first[0], e = k + c.n[0]; k < e; k += 3) {
        if (lev[(uint32_t)key[k / 3]] < l) continue;
        uint32_t q[3] = {o.i[k], o.i[k + 1], o.i[k + 2]};  // the full-detail prefix stays put as coarser indices are appended
        if (c.fam != FM_CUT)
          for (uint32_t &i : q) i = rep[i];
        else if (l > 1 && m.v[q[0]].m[0] == M_LEAF && (uint32_t)key[k / 3] / 2 * 2654435761u >> 24 > (l == 2 ? 190u : 130u))
          continue;
        if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
        o.i.insert(o.i.end(), q, q + 3);
      }
      c.first[l] = f;
      c.n[l] = (uint32_t)o.i.size() - f;
    }
  }
  return o;
}
// The short form of cook() for the mesh of all that moves, which is made anew for every picture: one part per family, a single level, one box around
// everything, and the memory is kept.
// Only these prefixes are live. The indices may refer directly to the input until commit() uploads them.
struct MeshUpload {
  size_t nv, ni;
  const uint32_t *indices;
};
static const std::array<uint8_t, 256> FAM = [] {
  std::array<uint8_t, 256> t;
  for (int i = 0; i < 256; i++) t[i] = famOf((uint8_t)i);
  return t;
}();
static MeshUpload brew(const Mesh &m, Cooked &o, uint32_t base = 0, GVtx *to_ = nullptr) {  // base: how many vertices lie before these in the buffer; to_: where they go, if not into o
  const size_t nv = m.v.size(), nt = m.i.size() / 3;
  // Driver meshes and the whole crowd share this scratch space. Keep the larger size to avoid zeroing it after each small upload.
  if (!to_ && o.v.size() < nv) o.v.resize(nv);
  GVtx *const packed = to_ ? to_ : o.v.data();
  o.ch.clear();
  static thread_local std::vector<uint8_t> family;
  if (family.size() < nv) family.resize(std::max(nv, o.v.size()));
  bool baseOnly = true;
  float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
  size_t k = 0;
#if defined(__SSE2__) && !defined(__FMA__)
  // Pack four normals together. Keep the scalar path on FMA targets to preserve rounding.
  static_assert(offsetof(Vtx, n) == 12 && offsetof(Vtx, uv) == 24 && offsetof(GVtx, uv) == 16 && sizeof(Vtx) == 40 && sizeof(GVtx) == 32);
  __m128 lower = _mm_set1_ps(1e9f), upper = _mm_set1_ps(-1e9f);
  auto quantize = [](__m128 v) {
    v = _mm_min_ps(_mm_max_ps(v, _mm_set1_ps(-1)), _mm_set1_ps(1));
    const __m128i i = _mm_cvttps_epi32(_mm_add_ps(_mm_mul_ps(v, _mm_set1_ps(511)), _mm_set1_ps(512.5f)));
    return _mm_and_si128(_mm_sub_epi32(i, _mm_set1_epi32(512)), _mm_set1_epi32(1023));
  };
  for (; k + 4 <= nv; k += 4) {
    __m128 ns[4];
    for (int j = 0; j < 4; j++) memcpy(&ns[j], (const char *)&m.v[k + j] + offsetof(Vtx, n), sizeof(__m128));
    _MM_TRANSPOSE4_PS(ns[0], ns[1], ns[2], ns[3]);  // x, y, z and the unused first UV coordinate
    const __m128i n = _mm_or_si128(quantize(ns[0]), _mm_or_si128(_mm_slli_epi32(quantize(ns[1]), 10), _mm_slli_epi32(quantize(ns[2]), 20)));
    uint32_t normals[4];
    memcpy(normals, &n, sizeof normals);
    for (int j = 0; j < 4; j++) {
      const Vtx &a = m.v[k + j];
      GVtx &g = packed[k + j];
      __m128 p;
      memcpy(&p, &a, sizeof p);
      lower = _mm_min_ps(p, lower);  // previous value wins on a tie, as with std::min and std::max
      upper = _mm_max_ps(p, upper);
      family[k + j] = FAM[a.m[0]];
      baseOnly &= family[k + j] == FM_BASE;
      g.p = a.p;
      g.n = normals[j];
      memcpy((char *)&g + offsetof(GVtx, uv), (const char *)&a + offsetof(Vtx, uv), 16);
    }
  }
  memcpy(lo, &lower, sizeof lo);
  memcpy(hi, &upper, sizeof hi);
#endif
  for (; k < nv; k++) {
    const Vtx &a = m.v[k];
    GVtx &g = packed[k];
    family[k] = FAM[a.m[0]];
    baseOnly &= family[k] == FM_BASE;
    g.p = a.p;
    auto q = [](float f) { return (uint32_t)((int)(clampf(f, -1, 1) * 511 + 512.5f) - 512) & 1023; };
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
    const float p[3] = {a.p.x, a.p.y, a.p.z};
    for (int j = 0; j < 3; j++) {
      lo[j] = std::min(lo[j], p[j]);
      hi[j] = std::max(hi[j], p[j]);
    }
  }
  uint32_t n[FM_N] = {}, at[FM_N] = {};
  // Plain crowds need no index scan. For mixed meshes only the first vertex of each triangle selects its family.
  struct Span { uint32_t first, count, family; };
  static thread_local std::vector<Span> spans;
  spans.clear();
  bool ordered = true;
  if (baseOnly)
    n[FM_BASE] = (uint32_t)nt * 3;
  else
    for (size_t t = 0; t < nt;) {
      const size_t start = t;
      uint32_t f = family[m.i[t * 3]];
      do { ++t; } while (t < nt && family[m.i[t * 3]] == f);
      uint32_t count = (uint32_t)(t - start) * 3;
      n[f] += count;
      if (!spans.empty() && spans.back().family > f) ordered = false;
      spans.push_back({(uint32_t)start * 3, count, f});
    }
  for (int f = 1; f < FM_N; f++) at[f] = at[f - 1] + n[f - 1];
  o.lo = {lo[0], lo[1], lo[2]};
  o.hi = {hi[0], hi[1], hi[2]};
  for (int f = 0; f < FM_N; f++)
    if (n[f]) {
      Chunk c{};
      c.c = (o.lo + o.hi) * .5f;
      c.h = (o.hi - o.lo) * .5f;
      c.fam = (Fam)f;
      for (int l = 0; l < LODS; l++) {
        c.first[l] = at[f];
        c.n[l] = n[f];
      }
      o.ch.push_back(c);
    }
  if (ordered && !base) return {nv, nt * 3, m.i.data()};  // avoid copying indices that already have the required order
  if (o.i.size() < nt * 3) o.i.resize(nt * 3);
  if (baseOnly) spans.push_back({0, (uint32_t)nt * 3, FM_BASE});
  for (const Span &s : spans) {
    const uint32_t *from = m.i.data() + s.first;
    uint32_t *to = o.i.data() + at[s.family];
    for (uint32_t k = 0; k < s.count; k++) to[k] = from[k] + base;
    at[s.family] += s.count;
  }
  return {nv, nt * 3, o.i.data()};
}
// Cuts what brew() has made into parts that lie together, so that a view or a lamp only has to do with those near it.
static void portion(Cooked &o, const MeshUpload &now, uint32_t base) {
  static std::vector<Chunk> whole;
  whole.swap(o.ch);
  o.ch.clear();
  for (const Chunk &c : whole) {
    const uint32_t *const start = now.indices + c.first[0], *const end = start + c.n[0], *from = start;
    const vec3 none{1e9f, 1e9f, 1e9f};
    vec3 lo = none, hi = none * -1.f;
    uint32_t look = 2166136261u;
    auto close = [&](const uint32_t *to) {
      Chunk p = c;
      p.c = (lo + hi) * .5f;
      p.h = (hi - lo) * .5f;
      for (int l = 0; l < LODS; l++) p.first[l] = c.first[0] + (uint32_t)(from - start), p.n[l] = (uint32_t)(to - from);
      p.look = look | 1;
      o.ch.push_back(p);
      from = to, lo = none, hi = none * -1.f, look = 2166136261u;
    };
    for (const uint32_t *i = start; i < end; i += 3) {
      vec3 a = lo, b = hi;
      for (int turn = 0; turn < 2; turn++) {
        for (int k = 0; k < 3; k++) {
          const vec3 &q = o.v[i[k] - base].p;
          a = {std::min(a.x, q.x), std::min(a.y, q.y), std::min(a.z, q.z)};
          b = {std::max(b.x, q.x), std::max(b.y, q.y), std::max(b.z, q.z)};
        }
        if (turn || i - from < 60 || o.ch.size() > 250 || std::max(b.x - a.x, std::max(b.y - a.y, b.z - a.z)) < 4) break;
        close(i);
        a = none, b = none * -1.f;
      }
      lo = a, hi = b;
      for (int k = 0; k < 3; k++) {
        uint32_t w[3];
        memcpy(w, &o.v[i[k] - base].p, 12);
        for (uint32_t x : w) look = (look ^ x) * 16777619u;
      }
    }
    if (from < end) close(end);
  }
}
// The same for one helper's share of the crowd, whose corners may lie elsewhere (v). It looks at 96 corners together, and closer only where one thing ends and the next begins.
static void pieces(Cooked &o, const MeshUpload &up, const GVtx *v) {
  const uint32_t step = 96, most = 6144;  // corners that are looked at together, and in one piece
  const float wide = 6;                   // what lies closer together than so many metres stays together
  const size_t whole = o.ch.size();
  for (size_t k = 0; k < whole; k++) {
    const Chunk q = o.ch[k];
    vec3 LO{1e9f, 1e9f, 1e9f}, HI{-1e9f, -1e9f, -1e9f};
    uint32_t from = 0;
    auto close = [&](uint32_t to) {
      if (to == from) return;
      Chunk c = q;
      c.c = (LO + HI) * .5f;
      c.h = (HI - LO) * .5f;
      for (int l = 0; l < LODS; l++) c.first[l] = q.first[0] + from, c.n[l] = to - from;
      o.ch.push_back(c);
      from = to;
    };
    for (uint32_t at = 0, n = 0, single = 0; at < q.n[0]; at += n) {
      n = std::min(at < single ? 3 : step, q.n[0] - at);
      const uint32_t *ix = up.indices + q.first[0] + at;
      vec3 lo = v[ix[0]].p, hi = lo;
      for (uint32_t i = 1; i < n; i++) {
        const vec3 p = v[ix[i]].p;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
      }
      if (n > 3 && std::max({hi.x - lo.x, hi.y - lo.y, hi.z - lo.z}) > wide) {
        single = at + n, n = 0;
        continue;
      }
      const vec3 a{std::min(lo.x, LO.x), std::min(lo.y, LO.y), std::min(lo.z, LO.z)}, b{std::max(hi.x, HI.x), std::max(hi.y, HI.y), std::max(hi.z, HI.z)};
      if (at > from && (at - from >= most || (o.ch.size() < 400 && std::max({b.x - a.x, b.y - a.y, b.z - a.z}) > wide))) {
        close(at);
        LO = lo, HI = hi;
      } else
        LO = a, HI = b;
    }
    close(q.n[0]);
  }
  o.ch.erase(o.ch.begin(), o.ch.begin() + (ptrdiff_t)whole);
}
// Bodies that helpers bend straight into the form the GPU reads. They lie in front of what brew() makes, with a part of their own for each body and family.
struct Herd {
  std::vector<GVtx> v, last;
  std::vector<int16_t> go;  // four a vertex, as in Renderer::follow
  std::vector<uint32_t> i;
  std::vector<Chunk> ch;
  size_t nv = 0, ni = 0;
  void (*join)() = nullptr;  // waits for the helpers and fills in ch; nobody at work: null
};
static Herd gHerd;
static const float GO_UNIT = 8191.f, GO_MOST = 1.6f;  // steps a metre, and how far in one picture still counts as the same corner

struct InstV {
  float m[12];
  float tint[4];
  float def, was;  // was: its number in the queue, by which the main view finds its placing a picture ago
  float blood[4];  // x: how much blood is on the car, yzw: the last splash in its body frame
};  // one instance as the vertex shader reads it
struct WasV {
  float m[12];
};
// Functions that not every driver has: null where they are missing.
#ifndef APIENTRY
#define APIENTRY
#endif
#if defined(__APPLE__)
#define GL_LATE(name) nullptr
#elif defined(_WIN32)
#define GL_LATE(name) plat::glProc(#name)
#elif defined(GLX_VERSION_1_3)
#define GL_LATE(name) glXGetProcAddressARB((const GLubyte *)#name)
#else
#define GL_LATE(name) &name
#endif
static bool glHas(const char *extension) {
  GLint n = 0;
  glGetIntegerv(GL_NUM_EXTENSIONS, &n);
  for (int i = 0; i < n; i++)
    if (const char *name = (const char *)glGetStringi(GL_EXTENSIONS, i); name && !strcmp(name, extension)) return true;
  return false;
}
// A draw that begins at any instance: nearly all drivers but Apple's have it. Without it the attributes are pointed anew for every batch.
typedef void(APIENTRY *DrawFrom)(GLenum, GLsizei, GLenum, const void *, GLsizei, GLuint);
static DrawFrom drawFrom() {
  static const DrawFrom f = glHas("GL_ARB_base_instance") ? (DrawFrom)GL_LATE(glDrawElementsInstancedBaseInstance) : nullptr;
  return f;
}
// A whole list of draws that lies in a buffer, one of these each.
struct DrawV {
  GLuint n, instances, first;
  GLint base;
  GLuint from;
};
typedef void(APIENTRY *DrawMany)(GLenum, GLenum, const void *, GLsizei, GLsizei);
static DrawMany drawMany() {
  static const DrawMany f = drawFrom() && glHas("GL_ARB_multi_draw_indirect") ? (DrawMany)GL_LATE(glMultiDrawElementsIndirect) : nullptr;
  return f;
}
// Every mesh that is drawn by the instance lies here once more, end to end in one pair of buffers: then nothing has to be bound between them, and one call draws them all.
struct Depot {
  struct Slot {
    uint32_t v = 0, i = 0, nv = 0, ni = 0;  // the first vertex and index, and room for how many
    bool fresh = false;                     // whether it holds what the mesh holds
  };
  GLuint vao = 0, vb = 0, ib = 0;
  size_t roomV = 0, roomI = 0, nv = 0, ni = 0;
  std::vector<Slot> holes;
  static void copy(GLuint from, GLuint to, size_t at, size_t bytes) {
    if (!bytes) return;
    glBindBuffer(GL_COPY_READ_BUFFER, from);
    glBindBuffer(GL_COPY_WRITE_BUFFER, to);
    glCopyBufferSubData(GL_COPY_READ_BUFFER, GL_COPY_WRITE_BUFFER, 0, (GLintptr)at, (GLsizeiptr)bytes);
  }
  void back(Slot &s) {
    if (s.nv) holes.push_back(s);
    s = Slot();
  }
  void put(GLuint fromV, GLuint fromI, uint32_t n, uint32_t k, Slot &s) {
    if (n > s.nv || k > s.ni) {
      back(s);
      size_t h = 0;
      while (h < holes.size() && (holes[h].nv < n || holes[h].ni < k)) h++;
      if (h < holes.size()) {
        s = holes[h];
        holes.erase(holes.begin() + (ptrdiff_t)h);
      } else {
        if (nv + n > roomV) grow(vb, roomV, nv, nv + n, sizeof(GVtx));
        if (ni + k > roomI) grow(ib, roomI, ni, ni + k, 4);
        s.v = (uint32_t)nv, s.i = (uint32_t)ni, s.nv = n, s.ni = k;
        nv += n, ni += k;
      }
    }
    copy(fromV, vb, s.v * sizeof(GVtx), n * sizeof(GVtx));
    copy(fromI, ib, (size_t)s.i * 4, (size_t)k * 4);
    s.fresh = true;
  }
  void grow(GLuint &buffer, size_t &room, size_t used, size_t wanted, size_t each) {
    GLuint larger = 0;
    glGenBuffers(1, &larger);
    room = std::max(wanted + wanted / 2, ((size_t)64 << 20) / each);  // what a drive across town fills: a move in the middle of it holds a picture up
    glBindBuffer(GL_COPY_WRITE_BUFFER, larger);
    glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr)(room * each), nullptr, GL_STATIC_DRAW);
    copy(buffer, larger, 0, used * each);
    if (buffer) glDeleteBuffers(1, &buffer);
    buffer = larger;
    if (vao) glDeleteVertexArrays(1, &vao);
    vao = 0;
  }
};
static Depot gDepot;
// The still scene lies in a few large pages in the same way, so that a pass draws all of it with one call a page. A mesh that has moved into one has no buffers of its own any more.
struct Page {
  static constexpr uint32_t V = 1 << 20, I = 6 * V;  // vertices and indices, about as many for each as the city has; more for a mesh that is larger still
  struct Free {  // stretches that nobody uses, in order and never two side by side
    struct S {
      uint32_t at, n;
    };
    std::vector<S> s;
    bool take(uint32_t n, uint32_t &at) {
      for (size_t k = 0; k < s.size(); k++)
        if (s[k].n >= n) {
          at = s[k].at;
          s[k].at += n;
          if (!(s[k].n -= n)) s.erase(s.begin() + (ptrdiff_t)k);
          return true;
        }
      return false;
    }
    void give(uint32_t at, uint32_t n) {
      if (!n) return;
      size_t k = 0;
      while (k < s.size() && s[k].at < at) k++;
      s.insert(s.begin() + (ptrdiff_t)k, {at, n});
      if (k + 1 < s.size() && at + n == s[k + 1].at) s[k].n += s[k + 1].n, s.erase(s.begin() + (ptrdiff_t)k + 1);
      if (k && s[k - 1].at + s[k - 1].n == at) s[k - 1].n += s[k].n, s.erase(s.begin() + (ptrdiff_t)k);
    }
  };
  GLuint vao = 0, vb = 0, ib = 0;
  Free v, i;
};
static std::vector<Page> gPages;
struct GpuMesh {
  GLuint vao = 0, vb = 0, ib = 0;
  mutable GLuint vaoI = 0;
  size_t streamV = 0, streamI = 0;
  GLsizei n = 0;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  std::vector<WallFace> face;
  uint32_t made = 0;  // another number each time it is made anew
  bool live = false;  // it has been, so it may be again
  static inline uint32_t serial = 0;
  vec3 c, h;  // vaoI: the same buffers with per-instance attributes; wall: big walls, three corners each; c, h: bounds
  uint32_t nv = 0, ni = 0;  // how many vertices and indices the buffers hold
  mutable Depot::Slot slot;
  int page = -1;  // the page it lies in, whose vertex array is then its vao, and from which vertex and index on
  uint32_t pageV = 0, pageI = 0;
  void house() {
    if (page >= 0 || !vb || !nv || !ni) return;
    int p = 0;
    uint32_t v = 0, i = 0;
    for (;; p++) {
      if (p == (int)gPages.size()) {
        Page q;
        const uint32_t roomV = std::max(nv, Page::V), roomI = std::max(ni, Page::I);
        glGenBuffers(1, &q.vb);
        glGenBuffers(1, &q.ib);
        glBindBuffer(GL_COPY_WRITE_BUFFER, q.vb);
        glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr)roomV * sizeof(GVtx), nullptr, GL_STATIC_DRAW);
        glBindBuffer(GL_COPY_WRITE_BUFFER, q.ib);
        glBufferData(GL_COPY_WRITE_BUFFER, (GLsizeiptr)roomI * 4, nullptr, GL_STATIC_DRAW);
        GpuMesh m;
        m.vb = q.vb, m.ib = q.ib;
        m.layout(q.vao);
        q.v.give(0, roomV);
        q.i.give(0, roomI);
        gPages.push_back(std::move(q));
      }
      if (!gPages[(size_t)p].v.take(nv, v)) continue;
      if (gPages[(size_t)p].i.take(ni, i)) break;
      gPages[(size_t)p].v.give(v, nv);
    }
    const Page &q = gPages[(size_t)p];
    Depot::copy(vb, q.vb, v * sizeof(GVtx), nv * sizeof(GVtx));
    Depot::copy(ib, q.ib, (size_t)i * 4, (size_t)ni * 4);
    GLuint names[] = {vb, ib};
    glDeleteBuffers(2, names);
    glDeleteVertexArrays(1, &vao);
    vb = ib = 0;
    vao = q.vao;
    page = p, pageV = v, pageI = i;
  }
  void moveOut() {
    if (page < 0) return;
    gPages[(size_t)page].v.give(pageV, nv);
    gPages[(size_t)page].i.give(pageI, ni);
    page = -1;
    pageV = pageI = 0;
    vao = 0;
  }
  void layout(GLuint &a) const {
    glGenVertexArrays(1, &a);
    glBindVertexArray(a);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
    for (int k = 0; k < 5; k++) glEnableVertexAttribArray(k);
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, p));
    glVertexAttribPointer(1, 4, GL_INT_2_10_10_10_REV, 1, sizeof(GVtx), (void *)offsetof(GVtx, n));
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, uv));
    glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, c));
    glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, m));
  }
  void bindForUpload() {  // GL thread only
    if (!vb) {
      glGenBuffers(1, &vb);
      glGenBuffers(1, &ib);
      layout(vao);
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
  }
  static Cooked &streamScratch() {
    static Cooked mesh;
    return mesh;
  }
  void reserveCrowd(Mesh &m) {
    // Allow a few close-ups among the pedestrians without moving the whole
    // stream as they come into view. Larger crowds still grow it on demand.
    constexpr size_t nv = 144 * 1024, ni = 3 * 208 * 1024;
    m.v.reserve(nv);
    m.i.reserve(ni);
    auto &scratch = streamScratch();
    scratch.v.resize(nv);
    scratch.i.resize(ni);
    bindForUpload();
    streamV = nv * sizeof(GVtx);
    streamI = ni * sizeof(uint32_t);
    glBufferData(GL_ARRAY_BUFFER, streamV, nullptr, GL_STREAM_DRAW);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, streamI, nullptr, GL_STREAM_DRAW);
  }
  void commit(const Cooked &m, const MeshUpload *stream = nullptr, const Herd *herd = nullptr) {
    live = vb || page >= 0;
    moveOut();
    bindForUpload();
    made = ++serial;
    ch = m.ch;
    wall = m.wall;
    face = m.face;
    vec3 lo = m.lo, hi = m.hi;
    const size_t hv = herd ? herd->nv : 0, hi_ = herd ? herd->ni : 0;
    if (hv) {
      for (Chunk &q : ch)
        for (uint32_t &f : q.first) f += (uint32_t)hi_;
      ch.insert(ch.begin(), herd->ch.begin(), herd->ch.end());
      for (const Chunk &q : herd->ch) {
        const vec3 a = q.c - q.h, b = q.c + q.h;
        lo = {std::min(lo.x, a.x), std::min(lo.y, a.y), std::min(lo.z, a.z)};
        hi = {std::max(hi.x, b.x), std::max(hi.y, b.y), std::max(hi.z, b.z)};
      }
    }
    c = (lo + hi) * .5f;
    h = (hi - lo) * .5f;
    if (stream) {
      // Keep buffer sizes stable as people come and go. Grow the store on demand and copy only the active prefix.
      // The graphics may still be reading what the last picture sent: a new store each time, or some drivers wait for them here.
      auto send = [](GLenum target, size_t &capacity, size_t front, const void *first, size_t bytes, const void *data) {
        const size_t page = 512 * 1024;
        if (front + bytes > capacity || !capacity) capacity = (front + bytes + page - 1) / page * page;
        glBufferData(target, capacity, nullptr, GL_STREAM_DRAW);
        if (front) glBufferSubData(target, 0, front, first);
        if (bytes) glBufferSubData(target, front, bytes, data);
      };
      send(GL_ARRAY_BUFFER, streamV, hv * sizeof(GVtx), hv ? herd->v.data() : nullptr, stream->nv * sizeof(GVtx), m.v.data());
      send(GL_ELEMENT_ARRAY_BUFFER, streamI, hi_ * sizeof(uint32_t), hi_ ? herd->i.data() : nullptr, stream->ni * sizeof(uint32_t), stream->indices);
    } else {
      streamV = streamI = 0;
      glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(GVtx), m.v.data(), GL_STATIC_DRAW);
      glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.i.size() * sizeof(uint32_t), m.i.data(), GL_STATIC_DRAW);
    }
    nv = (uint32_t)(stream ? hv + stream->nv : m.v.size());
    ni = (uint32_t)(stream ? hi_ + stream->ni : m.i.size());
    slot.fresh = false;
    n = 0;
    for (auto &q : ch) n += (GLsizei)q.n[0];
  }
  // The same in portions, so that no picture has to carry megabytes: call it once a picture until it says that all is there. Nothing is drawn of it before.
  // sent: how many bytes have gone, 0 at first. most: how many may still go in this picture.
  bool trickle(const Cooked &m, size_t &sent, size_t &most) {
    if (!most) return false;
    const size_t bv = m.v.size() * sizeof(GVtx), bi = m.i.size() * sizeof(uint32_t);
    if (!sent) live = vb || page >= 0, moveOut();
    bindForUpload();
    if (!sent) {
      streamV = streamI = 0;
      n = 0;
      glBufferData(GL_ARRAY_BUFFER, bv, nullptr, GL_STATIC_DRAW);
      glBufferData(GL_ELEMENT_ARRAY_BUFFER, bi, nullptr, GL_STATIC_DRAW);
    }
    auto part = [&](GLenum target, size_t from, size_t bytes, const void *p) {
      if (sent < from || sent >= from + bytes || !most) return;
      const size_t at = sent - from, k = std::min(most, bytes - at);
      glBufferSubData(target, at, k, (const char *)p + at);
      sent += k;
      most -= k;
    };
    part(GL_ARRAY_BUFFER, 0, bv, m.v.data());
    part(GL_ELEMENT_ARRAY_BUFFER, bv, bi, m.i.data());
    if (sent < bv + bi) return false;
    made = ++serial;
    ch = m.ch;
    wall = m.wall;
    face = m.face;
    c = (m.lo + m.hi) * .5f;
    h = (m.hi - m.lo) * .5f;
    nv = (uint32_t)m.v.size();
    ni = (uint32_t)m.i.size();
    slot.fresh = false;
    for (auto &q : ch) n += (GLsizei)q.n[0];
    return true;
  }
  void upload(const Mesh &m, bool dyn = false) {
    if (!dyn) return commit(cook(m, 0));
    auto &o = streamScratch();
    const MeshUpload stream = brew(m, o);
    commit(o, &stream);
  }  // small things that move or repeat; tiles are cooked with a grain
  void free() {
    ivbAt = 0;
    gDepot.back(slot);
    moveOut();
    if (vb) {
      glDeleteVertexArrays(1, &vao);
      if (vaoI) glDeleteVertexArrays(1, &vaoI);
      glDeleteBuffers(1, &vb);
      glDeleteBuffers(1, &ib);
    }
    vao = vaoI = vb = ib = 0;
    streamV = streamI = 0;
    n = 0;
    ch.clear();
    wall.clear();
    face.clear();
  }
  void layoutI(GLuint &a) const {
    layout(a);
    for (int k = 5; k < 13; k++) {
      glEnableVertexAttribArray(k);
      glVertexAttribDivisor(k, 1);
    }
    glEnableVertexAttribArray(14);
    glVertexAttribDivisor(14, 1);
    ivbAt = 0;
  }
  // Points the vertex array that is bound at the instances from number `at` on. wvb: a buffer whose rows say where they were a picture ago; 0: nobody asks.
  mutable GLuint ivbAt = 0, wvbAt = 0;
  mutable size_t atAt = 0;  // where it reads from now
  void aim(GLuint ivb, size_t at, GLuint wvb) const {
    if (ivb == ivbAt && at == atAt && wvb == wvbAt) return;
    const size_t p = at * sizeof(InstV), w = wvb ? at * sizeof(WasV) : p;
    glBindBuffer(GL_ARRAY_BUFFER, ivb);
    for (int a = 0; a < 4; a++) glVertexAttribPointer(5 + a, 4, GL_FLOAT, 0, sizeof(InstV), (void *)(p + a * 16));
    glVertexAttribPointer(9, 1, GL_FLOAT, 0, sizeof(InstV), (void *)(p + offsetof(InstV, def)));
    glVertexAttribPointer(14, 4, GL_FLOAT, 0, sizeof(InstV), (void *)(p + offsetof(InstV, blood)));
    if (wvb) glBindBuffer(GL_ARRAY_BUFFER, wvb);
    for (int a = 0; a < 3; a++) glVertexAttribPointer(10 + a, 4, GL_FLOAT, 0, wvb ? sizeof(WasV) : sizeof(InstV), (void *)(w + a * 16));
    ivbAt = ivb, atAt = at, wvbAt = wvb;
  }
  // Draws k instances of one family, from number `at` of the instance buffer on. bound: whether vaoI is bound already; afterwards it is, if there was anything to draw.
  void instances(GLuint ivb, size_t at, int k, int fam, int lod, GLuint wvb, bool &bound) const {
    const DrawFrom from = drawFrom();
    for (auto &q : ch)
      if (q.fam == fam && q.n[lod]) {
        if (!vaoI)
          layoutI(vaoI);
        else if (!bound)
          glBindVertexArray(vaoI);
        bound = true;
        aim(ivb, from ? 0 : at, wvb);
        const void *first = (const void *)((size_t)q.first[lod] * 4);
        if (from)
          from(GL_TRIANGLES, (GLsizei)q.n[lod], GL_UNSIGNED_INT, first, k, (GLuint)at);
        else
          glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)q.n[lod], GL_UNSIGNED_INT, first, k);
      }
  }
};

struct Target {
  GLuint fb = 0, tex = 0, depth = 0, sheet = 0;
  int w = 0, h = 0;
};
static GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin = true, GLenum wrap = GL_CLAMP_TO_EDGE) {
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  return t;
}
// Anisotropy is optional on a 4.1 core context. A driver may also expose
// the extension but support fewer taps than the signs and lettering request.
static void anisotropy(GLenum target, float wanted) {
  static const float maximum = [] {
    GLint n = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (int i = 0; i < n; ++i) {
      const char *name = (const char *)glGetStringi(GL_EXTENSIONS, i);
      if (name && (!strcmp(name, "GL_EXT_texture_filter_anisotropic") || !strcmp(name, "GL_ARB_texture_filter_anisotropic"))) {
        GLfloat m = 1;
        glGetFloatv(0x84ff, &m);  // GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT
        return m;
      }
    }
    return 1.f;
  }();
  if (maximum > 1) glTexParameterf(target, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(maximum, wanted));
}
static void mips() {
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  anisotropy(GL_TEXTURE_2D, 8);
}

struct View {
  vec3 eye, at;
  float fov = 1.0f, roll = 0;
  vec3 up{0, 1, 0};
  float dof = 0, focus = 6, vhs = 0, fade = 1, sat = 1.04f;
  vec3 keep;
  float low = 0;
  bool live = false;
  int shot = 0;  // another number than in the last picture: the camera has been put somewhere else, by however little
};  // live: the camera behind the player. What moves in between it and keep, or the point low metres below, is drawn thin
struct Puddle {
  float x, z, r, sq;
};
struct PartV {
  float px, py, pz, s;
  uint8_t c[4];
  float qx, qy, k, pad;
};

// Time of day and weather. hour runs 0..24; everything that changes with it reads it here.
struct Env {
  float hour = 17.1f, rain = 0, wet = 0, fog = 0, rate = .5f;  // rate: game minutes per real second
  float night() const {
    float h = fmodf(hour + 24, 24.f);
    return h > 12 ? smooth(18.6f, 20.4f, h) : 1 - smooth(5.2f, 6.8f, h);
  }
  bool lamps() const { return night() > .25f; }
  // Towards the sun (or, half a day behind it, the moon) as seen from the turned Manhattan grid in late summer: it sets over New Jersey. In the afternoon it
  // lags a little to the south, so that it still reaches into the cross streets.
  static vec3 orb(float hour, float dec) {
    float ha = (hour - 12.9f) * PI / 12, la = 40.7f * PI / 180;
    dec *= PI / 180;
    float up = sinf(la) * sinf(dec) + cosf(la) * cosf(dec) * cosf(ha), east = -cosf(dec) * sinf(ha),
          north = cosf(la) * sinf(dec) - sinf(la) * cosf(dec) * cosf(ha),
          g = (29 + (dec > 0 ? 38 * smooth(12.5f, 16.5f, hour) * smooth(19.8f, 17.3f, hour) : 0)) * PI / 180;
    return norm(vec3{east * cosf(g) - north * sinf(g), up, -(north * cosf(g) + east * sinf(g))});
  }
};
static Env gEnv;

// Colours of sky and light by the height of the sun, in linear HDR units; blended between rows.
enum Pal {
  PA_HOR,
  PA_HOR2,
  PA_MID,
  PA_MID2,
  PA_ZEN,
  PA_GLOW,
  PA_HAZE,
  PA_HAZE2,
  PA_UP,
  PA_DOWN,
  PA_SIDE,
  PA_BACK,
  PA_CLOUD,
  PA_CLOUD2,
  PA_RIM,
  PA_SUN,
  PA_N
};  // horizon on the sun's side and opposite, the same further up, zenith, glow around the sun, haze likewise, ambient light from above, below, the sun's side
    // and behind, clouds lit, shaded and rimmed, sunlight
struct SkyKey {
  float e, exp;
  vec3 c[PA_N];
};  // e: degrees above the horizon; exp: exposure
static const SkyKey SKY[] = {{-18,
                              1.95f,
                              {{.066f, .044f, .034f},
                               {.056f, .040f, .036f},
                               {.021f, .019f, .026f},
                               {.018f, .018f, .028f},
                               {.0055f, .0075f, .017f},
                               {0, 0, 0},
                               {.050f, .036f, .029f},
                               {.044f, .034f, .031f},
                               {.072f, .074f, .100f},
                               {.082f, .062f, .048f},
                               {0, 0, 0},
                               {0, 0, 0},
                               {.030f, .029f, .038f},
                               {.014f, .014f, .020f},
                               {0, 0, 0},
                               {0, 0, 0}}},
                             {-9,
                              1.75f,
                              {{.080f, .050f, .050f},
                               {.050f, .050f, .078f},
                               {.035f, .038f, .078f},
                               {.026f, .034f, .082f},
                               {.012f, .018f, .050f},
                               {.05f, .02f, .01f},
                               {.060f, .046f, .046f},
                               {.044f, .045f, .066f},
                               {.072f, .085f, .145f},
                               {.060f, .050f, .050f},
                               {.004f, .003f, .002f},
                               {0, 0, 0},
                               {.055f, .050f, .070f},
                               {.028f, .028f, .046f},
                               {0, 0, 0},
                               {0, 0, 0}}},
                             {-4,
                              1.42f,
                              {{.60f, .22f, .11f},
                               {.16f, .15f, .23f},
                               {.30f, .20f, .26f},
                               {.085f, .11f, .24f},
                               {.030f, .055f, .16f},
                               {.75f, .30f, .10f},
                               {.36f, .20f, .14f},
                               {.13f, .13f, .19f},
                               {.17f, .19f, .30f},
                               {.085f, .075f, .085f},
                               {.06f, .035f, .025f},
                               {.02f, .014f, .012f},
                               {.60f, .28f, .20f},
                               {.12f, .11f, .18f},
                               {.5f, .18f, .07f},
                               {0, 0, 0}}},
                             {0,
                              1.12f,
                              {{1.32f, .53f, .20f},
                               {.40f, .31f, .42f},
                               {.74f, .39f, .37f},
                               {.19f, .24f, .46f},
                               {.050f, .105f, .29f},
                               {1.3f, .44f, .13f},
                               {.86f, .41f, .23f},
                               {.29f, .27f, .36f},
                               {.40f, .40f, .52f},
                               {.19f, .16f, .16f},
                               {.15f, .085f, .05f},
                               {.08f, .05f, .035f},
                               {1.45f, .66f, .36f},
                               {.28f, .24f, .34f},
                               {1.1f, .45f, .15f},
                               {1.15f, .44f, .14f}}},
                             {6,
                              .99f,
                              {{1.42f, .82f, .42f},
                               {.50f, .44f, .52f},
                               {.78f, .56f, .44f},
                               {.22f, .33f, .60f},
                               {.062f, .145f, .38f},
                               {1.1f, .58f, .24f},
                               {.92f, .60f, .37f},
                               {.38f, .40f, .50f},
                               {.56f, .58f, .70f},
                               {.27f, .22f, .195f},
                               {.17f, .11f, .07f},
                               {.115f, .075f, .05f},
                               {1.45f, .92f, .60f},
                               {.38f, .36f, .46f},
                               {1.0f, .55f, .22f},
                               {2.35f, 1.22f, .55f}}},
                             {15,
                              .94f,
                              {{1.36f, .88f, .49f},
                               {.52f, .50f, .60f},
                               {.78f, .60f, .45f},
                               {.23f, .37f, .65f},
                               {.068f, .168f, .43f},
                               {1.0f, .58f, .25f},
                               {.92f, .65f, .42f},
                               {.40f, .45f, .58f},
                               {.62f, .67f, .79f},
                               {.30f, .25f, .215f},
                               {.17f, .12f, .075f},
                               {.125f, .085f, .055f},
                               {1.25f, .98f, .76f},
                               {.40f, .41f, .51f},
                               {.95f, .55f, .22f},
                               {2.75f, 1.72f, .95f}}},
                             {30,
                              .94f,
                              {{1.30f, .88f, .50f},
                               {.52f, .53f, .64f},
                               {.78f, .60f, .44f},
                               {.23f, .38f, .66f},
                               {.070f, .175f, .44f},
                               {1.0f, .58f, .25f},
                               {.90f, .65f, .43f},
                               {.40f, .46f, .60f},
                               {.64f, .70f, .82f},
                               {.31f, .26f, .22f},
                               {.17f, .12f, .075f},
                               {.125f, .085f, .055f},
                               {1.16f, .98f, .82f},
                               {.40f, .42f, .52f},
                               {.95f, .55f, .22f},
                               {2.62f, 1.80f, 1.10f}}},
                             {62,
                              .84f,
                              {{.86f, .92f, 1.0f},
                               {.66f, .76f, .92f},
                               {.42f, .58f, .86f},
                               {.27f, .46f, .80f},
                               {.075f, .20f, .52f},
                               {.55f, .50f, .42f},
                               {.62f, .70f, .80f},
                               {.50f, .62f, .80f},
                               {.72f, .82f, .98f},
                               {.40f, .38f, .35f},
                               {.10f, .09f, .08f},
                               {.11f, .10f, .085f},
                               {1.20f, 1.18f, 1.15f},
                               {.52f, .56f, .64f},
                               {.3f, .28f, .24f},
                               {2.62f, 2.32f, 1.94f}}}};

struct Light {
  vec3 p, c;
  float r;
  vec3 d;
  float cone;
  vec3 tube{0, 0, 0};   // half of a fluorescent tube's length, along it: the light then comes from the line p - tube .. p + tube
  bool shadow = false;  // must throw shadows, whatever else is near (the lamp on a gun). The nearest other lamps get them by themselves
  float air = 1;        // how much of it shows in the air: a flash is over before the dust can glow
};  // point light when cone is 0, else a spot along d with cos half-angle cone
struct FrameU {
  mat4 sh[4];
  vec4 pal[18], pud[16], rip[8];
  vec4 sunT, sunC, sky, moon, envA, envB, grid, fog, rainP;
  mat4 rainM;
  vec4 probe[3];
  mat4 lampM[6];  // one for each layer of the lamps' shadow maps, see lampShade
  vec4 lampK[6];
  vec4 turf[12];   // gang ground wash: x, z, radius, strength
  vec4 turfC[12];  // its linear colour, with 1 in w while the corner is held
};  // the shaders' Frame block, std140

// ---- what surfaces are made of, up close ----
// One tiling picture for each stuff, made on a few threads while the shaders compile. R, G: slope along u and v (.5 is level, 0 and 1 are 45 degrees)
// B: roughness  A: tone, how light the place is and how open to the light (.5 leaves the colour as it is). FS_SCENE names the layers and their size in metres.
struct Grain {
  enum { GLAZE, BRICK, CONCRETE, ASPHALT, SLAB, STONE, TERRAZZO, PAINT, BRUSHED, RUST, WOOD, CLOTH, LEATHER, PORES, FLESH, GRIME, KINDS };
  static const int N = 512;
  std::vector<uint8_t> px;
  std::vector<std::thread> crew;
  std::atomic<int> next{0};
  static float rnd(int x, int y, uint32_t s) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + s * 2246822519u;
    h = (h ^ h >> 13) * 1274126177u;
    return (float)((h ^ h >> 16) & 0xffffff) / 16777215.f;
  }
  // Smooth noise with a u- and b v-cells over the picture.
  static float soft(float u, float v, int a, int b, uint32_t s) {
    u *= a;
    v *= b;
    const int i = (int)floorf(u), j = (int)floorf(v);
    float x = u - i, y = v - j;
    x = x * x * (3 - 2 * x);
    y = y * y * (3 - 2 * y);
    auto w = [](int k, int n) { return ((k % n) + n) % n; };
    const int i0 = w(i, a), i1 = w(i + 1, a), j0 = w(j, b), j1 = w(j + 1, b);
    return lerpM(lerpM(rnd(i0, j0, s), rnd(i1, j0, s), x), lerpM(rnd(i0, j1, s), rnd(i1, j1, s), x), y);
  }
  static float fbm(float u, float v, int a, int b, int oct, uint32_t s) {
    float t = 0, k = .5f, n = 0;
    for (int o = 0; o < oct && a <= N && b <= N; o++, a *= 2, b *= 2, k *= .5f) t += k * soft(u, v, a, b, s + o * 17), n += k;
    return t / n;
  }
  struct Cell {
    float d1 = 9, d2 = 9, id = 0;  // to the nearest and second nearest point, in cells, and a number of the nearest one's own
  };
  static Cell cells(float u, float v, int n, uint32_t s) {
    Cell c;
    u *= n;
    v *= n;
    const int i = (int)floorf(u), j = (int)floorf(v);
    for (int b = j - 1; b <= j + 1; b++)
      for (int a = i - 1; a <= i + 1; a++) {
        const int x = (a + n) % n, y = (b + n) % n;
        const float dx = a + .08f + .84f * rnd(x, y, s) - u, dy = b + .08f + .84f * rnd(x, y, s + 1) - v, d = dx * dx + dy * dy;
        if (d < c.d1)
          c.d2 = c.d1, c.d1 = d, c.id = rnd(x, y, s + 2);
        else if (d < c.d2)
          c.d2 = d;
      }
    c.d1 = sqrtf(c.d1);
    c.d2 = sqrtf(c.d2);
    return c;
  }
  struct Dot {
    float h = 0, rough = .8f, tone = .5f;  // height in millimetres
  };
  static Dot at(int kind, float u, float v) {
    Dot o;
    switch (kind) {
      case GLAZE: {  // fired enamel: a slow wobble, pinholes, a net of hairlines here and there
        const Cell c = cells(u, v, 13, 3), p = cells(u, v, 41, 9);
        const float net = smooth(.035f, .0f, c.d2 - c.d1) * smooth(.50f, .66f, fbm(u, v, 3, 3, 3, 5)), pin = p.id > .82f ? smooth(.11f, .03f, p.d1) : 0;
        o.h = .75f * fbm(u, v, 9, 9, 2, 1) + .10f * fbm(u, v, 40, 40, 2, 2) - .10f * net - .25f * pin;
        o.rough = .08f + .10f * smooth(.35f, .8f, fbm(u, v, 5, 5, 5, 7)) + .35f * net + .3f * pin;
        o.tone = .5f - .13f * net - .20f * pin + .05f * (fbm(u, v, 6, 6, 4, 11) - .5f);
        break;
      }
      case BRICK: {
        const float f = fbm(u, v, 14, 14, 6, 21), g = fbm(u, v, 90, 90, 3, 22);
        const Cell c = cells(u, v, 34, 23);
        const float pit = c.id > .7f ? smooth(.26f, .10f, c.d1) : 0;
        o.h = 2.4f * f + .7f * g - 1.3f * pit;
        o.rough = .84f + .12f * g;
        o.tone = .5f + .26f * (f - .5f) + .22f * (g - .5f) - .16f * pit;
        break;
      }
      case CONCRETE: {  // bubbles that burst against the form, cloudy cement
        const float f = fbm(u, v, 5, 5, 7, 31), g = fbm(u, v, 128, 128, 2, 32);
        const Cell c = cells(u, v, 30, 33), k = cells(u, v, 70, 34);
        const float hole = std::max(c.id > .80f ? smooth(.05f + .20f * (c.id - .8f) * 5, .02f, c.d1) : 0, k.id > .86f ? smooth(.28f, .10f, k.d1) : 0);
        o.h = 3.0f * f + .5f * g - 2.4f * hole;
        o.rough = .74f + .16f * f + .06f * g;
        o.tone = .5f + .34f * (f - .5f) + .10f * (g - .5f) - .24f * hole;
        break;
      }
      case ASPHALT: {  // stones in tar, worn flat on top
        const Cell c = cells(u, v, 58, 41), k = cells(u, v, 122, 42);
        const float a = smooth(.62f, .15f, c.d1), b = smooth(.6f, .2f, k.d1), top = std::max(a, b * .7f), g = fbm(u, v, 128, 128, 2, 43);
        o.h = 2.6f * top + .5f * g;
        o.rough = .93f - .20f * top;
        o.tone = .37f + .20f * a * (.25f + c.id) + .10f * b * k.id + .10f * (g - .5f);
        break;
      }
      case SLAB: {  // floated concrete drawn over with a broom
        const float b = soft(u + .02f * soft(u, v, 4, 4, 50), v, 3, 150, 51) * .6f + soft(u, v, 9, 256, 52) * .4f, g = fbm(u, v, 110, 110, 2, 53), f = fbm(u, v, 6, 6, 5, 54);
        const Cell c = cells(u, v, 44, 55);
        const float pit = c.id > .86f ? smooth(.22f, .08f, c.d1) : 0;
        o.h = 1.1f * b + .7f * g + 1.2f * f - 1.5f * pit;
        o.rough = .80f + .12f * g;
        o.tone = .5f + .10f * (b - .5f) + .14f * (g - .5f) + .14f * (f - .5f) - .2f * pit;
        break;
      }
      case STONE: {
        const float f = fbm(u, v, 9, 9, 6, 61), g = fbm(u, v, 120, 120, 2, 62), q = fbm(u, v, 4, 4, 5, 63), vein = smooth(.035f, 0, fabsf(q - .5f));
        o.h = 2.6f * f + .8f * g - .5f * vein;
        o.rough = .72f + .16f * g;
        o.tone = .5f + .22f * (f - .5f) + .16f * (g - .5f) - .05f * vein;
        break;
      }
      case TERRAZZO: {  // marble chips in cement, ground flat and scratched by a century of shoes
        const Cell c = cells(u, v, 26, 71), k = cells(u, v, 61, 72);
        const float a = smooth(.07f, .13f, c.d2 - c.d1) * (c.id > .30f ? 1.f : 0.f), b = (1 - a) * smooth(.10f, .20f, k.d2 - k.d1) * (k.id > .45f ? 1.f : 0.f);
        const float w = fbm(u, v, 5, 5, 6, 73), s = smooth(.72f, .80f, soft(u, v, 6, 240, 74)) + smooth(.74f, .82f, soft(u + v, v, 200, 5, 75));
        o.h = .07f * a + .05f * b + .25f * fbm(u, v, 12, 12, 3, 76) - .03f * s;
        o.rough = .20f + .20f * w + .16f * (1 - std::max(a, b)) + .10f * s;
        o.tone = lerpM(lerpM(.47f, .24f + .52f * (k.id - .45f) / .55f, b), .20f + .62f * (c.id - .3f) / .7f, a) + .06f * (w - .5f);
        break;
      }
      case PAINT: {  // twenty coats over each other: lumps, runs, and places where it has come off
        const float l = fbm(u, v, 7, 7, 4, 81), p = fbm(u, v, 48, 48, 2, 82), n = fbm(u, v, 5, 5, 6, 83), run = soft(u, v, 40, 3, 84), off = smooth(.655f, .675f, n),
                    rim = smooth(.625f, .655f, n) * (1 - off);
        o.h = 1.2f * l + .16f * p + .35f * run * run - .7f * off + .16f * rim;
        o.rough = lerpM(.30f + .22f * l, .82f, off);
        o.tone = lerpM(.5f + .10f * (l - .5f) + .07f * rim, .10f + .10f * p, off);
        break;
      }
      case BRUSHED: {
        const float a = soft(u, v, 5, 512, 91), b = soft(u, v, 13, 256, 92), w = fbm(u, v, 5, 5, 4, 93), sc = smooth(.80f, .9f, soft(u + .3f * v, v, 3, 170, 94));
        o.h = .035f * a + .05f * b + .3f * w - .05f * sc;
        o.rough = .24f + .14f * a + .16f * smooth(.4f, .8f, w) + .12f * sc;
        o.tone = .5f + .10f * (a - .5f) + .08f * (b - .5f) + .06f * (w - .5f) - .06f * sc;
        break;
      }
      case RUST: {
        const float f = fbm(u, v, 8, 8, 6, 101), g = fbm(u, v, 80, 80, 3, 102);
        const Cell c = cells(u, v, 22, 103);
        const float flake = smooth(.0f, .10f, c.d2 - c.d1);
        o.h = 1.6f * f + 1.0f * g + .7f * flake * c.id;
        o.rough = .80f + .16f * g;
        o.tone = .5f + .7f * (f - .5f) + .24f * (g - .5f) - .10f * (1 - flake);
        break;
      }
      case WOOD: {
        const float w = fbm(u, v, 3, 5, 4, 111), r = .5f + .5f * sinf(TAU * (9 * v + 2.2f * w)), g = fbm(u, v, 6, 128, 3, 112), pore = smooth(.70f, .80f, soft(u, v, 24, 256, 113));
        o.h = .35f * r + .5f * g - .45f * pore;
        o.rough = .52f + .22f * g + .1f * pore;
        o.tone = .5f + .14f * (r - .5f) + .24f * (g - .5f) - .12f * pore;
        break;
      }
      case CLOTH: {  // plain weave, 40 threads across
        const float x = u * 40, y = v * 40, a = fabsf(sinf(PI * x)), b = fabsf(sinf(PI * y)), f = fbm(u, v, 128, 128, 2, 121);
        const bool over = (((int)x + (int)y) & 1) != 0;
        const float warp = a * (over ? .55f + .45f * b : .45f - .35f * b), weft = b * (over ? .45f - .35f * a : .55f + .45f * a), h = std::max(warp, weft);
        o.h = .34f * h + .05f * f;
        o.rough = .86f + .1f * f;
        o.tone = .30f + .26f * h + .10f * (f - .5f);
        break;
      }
      case LEATHER: {
        const Cell c = cells(u, v, 34, 131);
        const float e = smooth(0, .22f, c.d2 - c.d1), f = fbm(u, v, 6, 6, 5, 132);
        o.h = .30f * e + .6f * f;
        o.rough = .38f + .22f * (1 - e) + .16f * f;
        o.tone = .42f + .10f * e + .10f * (f - .5f);
        break;
      }
      case PORES: {
        const Cell c = cells(u, v, 46, 141), k = cells(u, v, 88, 142);
        const float e = smooth(0, .20f, c.d2 - c.d1), pore = k.id > .5f ? smooth(.30f, .08f, k.d1) : 0, f = fbm(u, v, 7, 7, 4, 143);
        o.h = .055f * e - .06f * pore + .10f * f;
        o.rough = .46f + .14f * (1 - e) - .06f * f;
        o.tone = .5f + .05f * (e - .7f) - .07f * pore + .10f * (f - .5f);
        break;
      }
      case FLESH: {  // torn muscle: strands that wander, fat between them, wet all over
        const float w = fbm(u, v, 3, 3, 3, 151), st = fabsf(sinf(PI * (22 * v + 7 * w))), g = fbm(u, v, 24, 24, 4, 152);
        const Cell c = cells(u, v, 9, 153);
        const float lump = 1 - sat(c.d1 * 1.1f), fat = smooth(.60f, .72f, fbm(u, v, 6, 6, 4, 154));
        o.h = 1.7f * st + 1.6f * lump + 1.1f * g + .8f * fat;
        o.rough = .16f + .20f * g;
        o.tone = .27f + .20f * st + .10f * (g - .5f) + .32f * fat;
        break;
      }
      default: {  // GRIME: what ran down a wall, v up; and the smears of a rag in B
        const float s = soft(u, v, 56, 2, 161) * .5f + soft(u, v, 120, 3, 162) * .25f + soft(u, v, 17, 2, 163) * .25f, b = fbm(u, v, 4, 4, 6, 164);
        o.h = 0;
        o.rough = fbm(u + .06f * b, v + .3f * u * 0, 6, 11, 5, 165);
        o.tone = 1 - sat(.9f * smooth(.52f, .86f, s) * smooth(.30f, .62f, b) + .8f * smooth(.56f, .78f, b));
        break;
      }
    }
    return o;
  }
  void paint(int kind) {
    static const float SIZE[KINDS] = {.6f, .5f, 1.5f, .9f, 1.5f, 1, .6f, .8f, .5f, .8f, 1, .05f, .12f, .05f, .25f, 1};  // metres across, as in FS_SCENE
    std::vector<float> h((size_t)N * N);
    uint8_t *q = &px[(size_t)kind * N * N * 4];
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        const Dot d = at(kind, (x + .5f) / N, (y + .5f) / N);
        const size_t i = (size_t)y * N + x;
        h[i] = d.h;
        q[i * 4 + 2] = MB::b8(d.rough);
        q[i * 4 + 3] = MB::b8(d.tone);
      }
    const float k = .001f * N / (2 * SIZE[kind]) * .5f;
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        auto H = [&](int a, int b) { return h[(size_t)(b & (N - 1)) * N + (a & (N - 1))]; };
        uint8_t *o = q + ((size_t)y * N + x) * 4;
        o[0] = MB::b8(.5f + (H(x + 1, y) - H(x - 1, y)) * k);
        o[1] = MB::b8(.5f + (H(x, y + 1) - H(x, y - 1)) * k);
      }
  }
  void start() {
    px.resize((size_t)N * N * 4 * KINDS);
    for (int i = (int)clampf((float)std::thread::hardware_concurrency() - 1, 1, 6); i > 0; i--)
      crew.emplace_back([this] {
        for (int k; (k = next++) < KINDS;) paint(k);
      });
  }
  ~Grain() {  // closed while it still loads
    next = KINDS;
    for (auto &t : crew) t.join();
  }
  GLuint finish() {  // GL thread
    for (auto &t : crew) t.join();
    crew.clear();
    GLuint t = 0;
    glGenTextures(1, &t);
    glBindTexture(GL_TEXTURE_2D_ARRAY, t);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, N, N, KINDS, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    anisotropy(GL_TEXTURE_2D_ARRAY, 4);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    std::vector<uint8_t>().swap(px);
    return t;
  }
};

struct Renderer {
  int SM = 2048;
  static const int CASC = 4, GRID = 96, PER = 24, LMAX = 480, DMAX = 80;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells, lights in each and their size in metres, lights and bent vehicles per frame
  Prog scene[FM_N], low[FM_N], depth, depthCut, keep, sky, part, rainP, linz, stipple, halve, ssr, mellow, comp, air, meter, ao, blur, taa, tile, reach, smear, down, up, post, ui, restore;
  GpuMesh dyn;
  std::vector<const GpuMesh *> statics, glassy;
  struct Fade {
    const GpuMesh *m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  int statVer = 0;
  Grain grains;
  GLuint grain = 0, noise = 0, wear = 0, wave = 0, atlas = 0, font = 0, words = 0, emptyVao = 0, ubo = 0, lubo = 0, ivb = 0, defTex = 0, leaf = 0, lDat = 0, lIdx = 0, smTex = 0,
         smFb[CASC] = {}, keepTex = 0, keepFb[3] = {}, roofTex = 0, roofFb = 0;
  int W = 0, H = 0;
  int msW = 0, msH = 0;
  GLuint msFb = 0, msCol = 0, msDep = 0;
  static const int BL = 5;
  // gb: the scene as it is drawn (colour in hdr, motion, normals and gloss in the sheet, depth). compT: put together. past_: smoothed over time, this picture's and
  // the last one's, at the size of the window; blurT, tileT, reachT: motion blur. halfT: the colour at half its size and smaller, for blurred reflections.
  Target hdr, gb, refl, halfT, zT, ssrT, ssrB, aoT, aoB, airT, compT, tileT, reachT, eyeT, past_[2], blurT, bloom[BL];
  bool multi = true;     // four samples a pixel instead of smoothing over time, for the slowest machines
  int pictures = 0, pastAt = 0;
  bool pastOk = false;
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0;
  GLuint partVao = 0, partVb = 0, uiVao = 0, uiVb = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  std::vector<Puddle> pud, pudIn;  // the street's, and those of the station
  vec4 rip[8];
  float nearZ = .16f;  // closer below the street, where he holds things in front of his eyes
  const float farZ = 6000;
  int outputMode = 0;   // SDR, scRGB, HDR10
  bool allowHDR = true;
  bool streaks = true, film = true;  // motion blur; bloom, grain and the colours at the rim of the lens
  bool indoor = false;  // below the street: no sun, no sky, no weather, only lamps
  float headroom = 1;  // peak display luminance divided by paper white
  FrameU fr;
  std::vector<PartV> parts;
  int partsLeft = 0;  // helpers still at work on them
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin, show;
    vec4 blood;
  };
  std::vector<Inst> insts;
  // Who draws a thing: the camera with its mirror, the maps of the sun, those of the lamps. What stands still for good is not in the queue for them, see standing.
  enum { EYE = 1, SUN0 = 2, SUN1 = 4, SUN2 = 8, LAMP = 16, SEEN = 31 };
  int show = SEEN;
  void (*standing)(vec3 eye, const Cull *map, int maps) = nullptr;  // queues all round eye that stands still and reaches into one of these maps, whichever way the camera looks
  int restVer = 0;                       // another number as soon as one of those things is gone
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  std::function<void(const mat4 &, const View &)> extra;  // draws into the resolved picture right after the scene, with its depth on TU_C and no depth buffer: marks and particles below ground
  GLuint overFb = 0;  // the picture and the sheet without a depth, for extra
  // Whether what extra draws also marks its pixels in the sheet: the past says little about quick bright things and smoke.
  void beside(bool on) {
    if (multi) return;
    static const GLenum both[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(on ? 2 : 1, both);
    glColorMaski(1, !on, !on, !on, 1);
    if (on) glBlendFunci(1, GL_ONE, GL_ONE);
  }
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  // blood: x is how much blood is on the car (0..1), yzw the last splash in its body frame.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1, vec4 blood = {0, 0, 0, 0}) {
    insts.push_back({m, x, tint, def, thin, show, blood});
  }
  // Immutable rows after the dent lattices hold both blade paths, one row per angle, shared by every car of a kind.
  static constexpr int SWEEP = 64;
  static int sweepRow(int kind) { return DMAX + kind * (SWEEP + 1); }
  static int defRows();
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d) {
    if (defN >= DMAX) return -1;
    vec4 *o = &defs[defN * (LN + 1)];
    for (int i = 0; i < LN; i++) o[i] = {d[i].x, d[i].y, d[i].z, 0};
    o[LN] = {half.x, half.y, half.z, cy};
    return defN++;
  }
  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  // The result can be given a shadow or the shape of a tube, see Light.
  Light &light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0) {
    lights.push_back({p, col, r, d, cone, {0, 0, 0}, false});
    return lights.back();
  }

  std::vector<vec3> bulbs;
  void lamp(vec3 p) { bulbs.push_back(p); }  // the standard sodium street lamp; p: its bulb
  void lampLights(vec3 eye) {
    for (vec3 p : bulbs)
      if (float k = smooth(185, 125, len(flat(p - eye))) * smooth(.22f, .60f, gEnv.night()); k > 0) light(p, vec3{2.5f, 1.43f, .60f} * k, 22, {0, -1, 0}, .26f);
    bulbs.clear();
  }  // farther away lampGlow in the shaders takes over

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come, 0 .. 1 of the whole start
    grains.start();
    static const char *fam[FM_N] = {"P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE", "P_DEEP"};
    for (int f = 0; f < FM_N; f++) {
      std::string d = std::string("#define COLOUR\n#define LAMPSHADE\n#define ") + fam[f] + "\n" + (f == FM_CUT ? LEAF_GLSL : "");
      scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d);
      if (f != FM_PANE) low[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d + "#undef LAMPSHADE\n#define LOW\n#define MIRROR\n");
      show(.1f + .05f * (f + 1));
    }
    depth = makeProg("depth", VS_SCENE, "void main(){}", "", false, false);
    depthCut = makeProg("depth cut-out", VS_SCENE, FS_DEPTH, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
    keep = makeProg("depth of what stays", VS_SCENE, FS_KEEP, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
    restore = makeProg("shadows again", VS_AGAIN, FS_AGAIN, "", false, false);
    sky = makeProg("sky", VS_FULL, FS_SKY);
    part = makeProg("particles", VS_PART, FS_PART, "", true);
    rainP = makeProg("rain", VS_RAIN, FS_RAIN, "", true);
    linz = makeProg("depth resolve", VS_FULL, FS_LINZ);
    halve = makeProg("half size", VS_FULL, FS_COPY);
    ssr = makeProg("reflections", VS_FULL, FS_SSR);
    mellow = makeProg("averaged reflections", VS_FULL, FS_MELLOW);
    comp = makeProg("composition", VS_FULL, FS_COMP);
    stipple = makeProg("stipple", VS_FULL, FS_STIPPLE);
    taa = makeProg("smoothing over time", VS_FULL, FS_TAA, "", false, true, false, VEL_GLSL);
    tile = makeProg("motion tiles", VS_FULL, FS_TILE, "", false, true, false, VEL_GLSL);
    reach = makeProg("motion reach", VS_FULL, FS_REACH);
    smear = makeProg("motion blur", VS_FULL, FS_BLURM, "", false, true, false, VEL_GLSL);
    air = makeProg("air light", VS_FULL, FS_AIR);
    meter = makeProg("exposure meter", VS_FULL, FS_METER);
    ao = makeProg("ao", VS_FULL, FS_AO);
    blur = makeProg("blur", VS_FULL, FS_BLUR);
    down = makeProg("down", VS_FULL, FS_DOWN);
    up = makeProg("up", VS_FULL, FS_UP);
    post = makeProg("post", VS_FULL, FS_POST, "#define EYE\n", false, true, false, VEL_GLSL);
    ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
    glGenVertexArrays(1, &emptyVao);
    makeWear();
    makeWaves();
    makeLeaves();
    grain = grains.finish();
    probe.init();
    glGenBuffers(1, &ubo);
    glGenBuffers(1, &lubo);
    glBindBuffer(GL_UNIFORM_BUFFER, lubo);
    glBufferData(GL_UNIFORM_BUFFER, LMAX * 4 * sizeof(vec4), nullptr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, lubo);
    glGenBuffers(1, &ivb);
    auto depthArray = [&](GLuint &t, GLuint *fb, int n, bool cmp) {
      glGenTextures(1, &t);
      glBindTexture(GL_TEXTURE_2D_ARRAY, t);
      glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SM, SM, n, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
      GLenum f = cmp ? GL_LINEAR : GL_NEAREST;
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      if (cmp) {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
      }
      glGenFramebuffers(n, fb);
      for (int i = 0; i < n; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glClear(GL_DEPTH_BUFFER_BIT);
      }
    };
    depthArray(smTex, smFb, CASC, true);
    depthArray(keepTex, keepFb, 3, false);
    roofTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glGenFramebuffers(1, &roofFb);
    glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, roofTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    defs.resize(DMAX * (LN + 1));
    defTex = makeTex(LN + 1, defRows(), GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr);  // bend uses exact texels, blades interpolate
    lDat = makeTex(4, LMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
    lIdx = makeTex(GRID * PER / 4, GRID, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
    glGenVertexArrays(1, &partVao);
    glGenBuffers(1, &partVb);
    glBindVertexArray(partVao);
    glBindBuffer(GL_ARRAY_BUFFER, partVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(PartV), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PartV), (void *)16);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(PartV), (void *)20);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, 0, sizeof(PartV), (void *)28);
    glGenVertexArrays(1, &uiVao);
    glGenBuffers(1, &uiVb);
    glBindVertexArray(uiVao);
    glBindBuffer(GL_ARRAY_BUFFER, uiVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 32, (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, 32, (void *)8);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, 0, 32, (void *)16);
  }
  void makeNoise() {  // R,G: tiling fbm   B: fine grain   A: fbm for cracks
    const int N = 512;
    std::vector<uint16_t> px(N * N * 4);
    Rng r(5);
    std::vector<float> g(N * N * 4);
    auto b16 = [](float v) { return (uint16_t)(sat(v) * 65535 + .5f); };  // 16 bits, or the broad layers would show steps
    auto layer = [&](int ch, int f, float amp) {
      std::vector<float> l(f * f);
      for (auto &v : l) v = r.f();
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float u = (float)x * f / N, v = (float)y * f / N;
          int a = (int)u, b = (int)v;
          u -= a;
          v -= b;
          u = u * u * (3 - 2 * u);
          v = v * v * (3 - 2 * v);
          float t = lerpM(lerpM(l[b * f + a], l[b * f + (a + 1) % f], u), lerpM(l[(b + 1) % f * f + a], l[(b + 1) % f * f + (a + 1) % f], u), v);
          g[(y * N + x) * 4 + ch] += t * amp;
        }
    };
    for (int c : {0, 1, 3}) {
      float a = .5f;
      for (int f = 8; f <= 256; f *= 2) {
        layer(c, f, a);
        a *= .5f;
      }
    }
    for (int i = 0; i < N * N; i++) {
      for (int c : {0, 1, 3}) px[i * 4 + c] = b16((g[i * 4 + c] / .984f - .5f) * 1.5f + .5f);
    }
    std::vector<float> w(N * N), b(N * N);
    for (auto &v : w) v = r.f() - .5f;  // grain with its low frequencies removed, so tiling never shows as bands
    for (int pass = 0; pass < 2; pass++) {
      const auto &src = pass ? b : w;
      std::vector<float> t(N * N);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float sum = 0;
          for (int k = -3; k <= 3; k++) sum += pass ? src[((y + k) & (N - 1)) * N + x] : src[y * N + ((x + k) & (N - 1))];
          t[y * N + x] = sum / 7;
        }
      b.swap(t);
    }
    for (int i = 0; i < N * N; i++) px[i * 4 + 2] = b16(w[i] - b[i] + .5f);
    noise = makeTex(N, N, GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWear() {  // tiling road wear, 12 m across.  R: cracks  G: tar sealant  B: alligator cracking  A: drips
    const int N = 2048;
    const float S = N / 12.f;
    std::vector<uint8_t> px((size_t)N * N * 4, 0);
    Rng r(41);
    auto dab = [&](float x, float y, float rad, int ch, float v) {
      int q = (int)ceilf(rad + .5f), ix = (int)floorf(x), iy = (int)floorf(y);
      for (int j = -q; j <= q; j++)
        for (int i = -q; i <= q; i++) {
          float dx = ix + i + .5f - x, dy = iy + j + .5f - y, a = sat(rad + .5f - sqrtf(dx * dx + dy * dy)) * v;
          uint8_t &o = px[((size_t)((iy + j) & (N - 1)) * N + ((ix + i) & (N - 1))) * 4 + ch];
          o = std::max(o, MB::b8(a));
        }
    };
    std::function<void(float, float, float, float, float, int)> crack = [&](float x, float y, float dir, float L, float w,
                                                                            int depth) {  // jagged walk with side branches, tapering out
      float a = dir, k = 1;
      for (float s = 0; s < L; s += 1) {
        if (r.chance(.22f)) a += r.r(-.75f, .75f);
        a += (dir - a) * .07f;
        dir += r.r(-.012f, .012f);
        if (r.chance(.03f)) k = r.r(.35f, 1.25f);
        x += cosf(a);
        y += sinf(a);
        dab(x, y, w * k * (1 - .7f * s / L), 0, .95f);
        if (depth < 2 && r.chance(.0035f)) crack(x, y, dir + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.3f), L * r.r(.10f, .32f), w * .75f, depth + 1);
      }
    };
    for (int i = 0; i < 17; i++) crack(r.r(0, N), r.r(0, N), (r.chance(.6f) ? 0 : PI / 2) + r.r(-.35f, .35f), S * r.r(2.5f, 9), r.r(.7f, 1.35f), 0);
    for (int i = 0; i < 7; i++) {
      float x = r.r(0, N), y = r.r(0, N), d = r.r(0, TAU), a = d, w = r.r(3.2f, 4.6f), k = 1, L = S * r.r(2, 6);
      for (float s = 0; s < L; s += 1.5f) {
        a += r.r(-.09f, .09f) + (d - a) * .012f;
        k = clampf(k + r.r(-.05f, .05f), .7f, 1.25f);
        x += cosf(a) * 1.5f;
        y += sinf(a) * 1.5f;
        dab(x, y, w * k * smooth(0, 30, std::min(s, L - s)), 1, 1);
      }
    }
    const int C = 80;
    std::vector<vec2> P(C * C);
    for (int i = 0; i < C * C; i++) P[i] = {(i % C + r.r(.12f, .88f)) * N / C, (i / C + r.r(.12f, .88f)) * N / C};
    for (int j = 0; j < C; j++)
      for (int i = 0; i < C; i++)
        for (int e = 0; e < 2; e++) {
          if (r.chance(.13f)) continue;
          int i2 = i + (e == 0), j2 = j + (e == 1);
          vec2 a = P[j * C + i], b = P[(j2 % C) * C + i2 % C];
          if (i2 == C) b.x += N;
          if (j2 == C) b.y += N;
          vec2 m = (a + b) * .5f + vec2{r.r(-4, 4), r.r(-4, 4)};
          float w = r.r(.45f, 1.0f);
          for (int h = 0; h < 2; h++) {
            vec2 u = h ? m : a, v = h ? b : m;
            float L = len(v - u);
            for (float s = 0; s < L; s += 1) {
              vec2 q = u + (v - u) * (s / L);
              dab(q.x, q.y, w, 2, .9f);
            }
          }
        }
    for (int i = 0; i < 34; i++) {
      float x = r.r(0, N), y = r.r(0, N), sp = r.r(8, 60);
      for (int k = r.i(26) + 4; k > 0; k--) {
        float a = r.r(0, TAU), d = sp * r.f();
        dab(x + cosf(a) * d, y + sinf(a) * d, r.r(.8f, 5.5f) * (1 - .6f * d / sp), 3, r.r(.25f, .8f));
      }
    }
    wear = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWaves() {  // tiling wind waves. RG: slope  B: slope squared, so that mip levels know how rough the water inside a pixel is  A: height
    const int N = 256;
    std::vector<float> g((size_t)N * N * 4, 0);
    Rng r(99);
    struct Wv {
      int a, b;
      float ph, amp;
    };
    std::vector<Wv> w;
    for (int i = 0; i < 46; i++) {
      float k = 1.5f * powf(1.075f, (float)i), t = r.r(-1.15f, 1.15f);
      Wv q{(int)lrintf(k * cosf(t)), (int)lrintf(k * sinf(t)), r.r(0, TAU), 0};
      float kk = sqrtf((float)(q.a * q.a + q.b * q.b));
      if (kk < 1) continue;
      q.amp = .085f / (kk * powf(kk, .12f));
      w.push_back(q);
    }
    std::vector<float> sn(N), cs(N);
    for (int i = 0; i < N; i++) {
      sn[i] = sinf(TAU * i / N);
      cs[i] = cosf(TAU * i / N);
    }
    for (auto &q : w) {
      float sp = sinf(q.ph), cp = cosf(q.ph);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          int k = ((q.a * x + q.b * y) % N + N) % N;
          float s = sn[k] * cp + cs[k] * sp, c = cs[k] * cp - sn[k] * sp;
          float *o = &g[((size_t)y * N + x) * 4];
          o[0] += q.amp * q.a * c;
          o[1] += q.amp * q.b * c;
          o[3] += q.amp * s;
        }
    }
    for (size_t i = 0; i < g.size(); i += 4) {
      g[i + 2] = g[i] * g[i] + g[i + 1] * g[i + 1];
      g[i + 3] = sat(g[i + 3] * 1.4f + .5f);
    }
    wave = makeTex(N, N, GL_RGBA16F, GL_RGBA, GL_FLOAT, g.data(), true, GL_REPEAT);
    mips();
  }
  void makeLeaves() {  // R: light and shade on each leaf  G: its hue  B: how near the front it lies  A: cover. See LEAF_GLSL for the layers
    const int N = 512, K = 5;
    std::vector<vec4> px((size_t)N * N);
    std::vector<uint8_t> out;
    glGenTextures(1, &leaf);
    glBindTexture(GL_TEXTURE_2D_ARRAY, leaf);
    for (int l = 0, n = N; n; l++, n /= 2) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, n, n, K, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    anisotropy(GL_TEXTURE_2D_ARRAY, 4);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int k = 0; k < K; k++) {
      Rng r(77 + k);
      std::fill(px.begin(), px.end(), vec4{0, 0, 0, 0});
      auto one = [&](float cx, float cy, float a, float L, float w, float tone, float hue,
                     float front) {  // a pointed oval from its stalk at (cx, cy), one half in shade, with a pale midrib
        cx *= N;
        cy *= N;
        L *= N;
        w *= N;
        float c = cosf(a), s = sinf(a);
        int x0 = (int)floorf(cx + std::min(0.f, c * L) - w), x1 = (int)ceilf(cx + std::max(0.f, c * L) + w), y0 = (int)floorf(cy + std::min(0.f, s * L) - w),
            y1 = (int)ceilf(cy + std::max(0.f, s * L) + w);
        for (int y = y0; y <= y1; y++)
          for (int x = x0; x <= x1; x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / L, v = dy * c - dx * s;
            if (u <= 0 || u >= 1) continue;
            float cov = sat(w * powf(sinf(PI * powf(u, .72f)), .85f) - fabsf(v) + .5f);
            if (cov <= 0) continue;
            vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
            float t = tone * (v > 0 ? 1.f : .74f) * (1 + .22f * sat(1 - fabsf(v) / (w * .16f + .4f)) - .12f * u);
            o = {lerpM(o.x, t, cov), lerpM(o.y, hue, cov), lerpM(o.z, front, cov), std::max(o.w, cov)};
          }
      };
      auto twig = [&](int n, float size, float R0) {
        float ph = r.r(0, 9);
        for (int i = 0; i < n; i++) {
          float t = r.r(0, TAU), q = R0 * powf(r.f(), .56f) * (.74f + .20f * sinf(t * 3 + ph) + .20f * sinf(t * 7 + ph * 2)), k_ = size * r.r(.8f, 1.2f);
          one(.5f + cosf(t) * q, .5f + sinf(t) * q, t + r.r(-1.1f, 1.1f), k_, k_ * r.r(.25f, .33f), r.r(.42f, .92f), r.f(), (float)i / n);
        }
      };
      if (k == 0)
        twig(300, .078f, .43f);
      else if (k == 1)
        twig(84, .150f, .35f);
      else if (k == 2)
        for (int i = 0; i < 760; i++) {
          float q = .115f * r.r(.8f, 1.2f);
          one(r.f(), r.f(), r.r(0, TAU), q, q * r.r(.25f, .33f), r.r(.40f, .92f), r.f(), i / 760.f);
        }
      else if (k == 3)
        for (int c = 0; c < 46; c++) {
          float t = r.r(0, TAU), q = .37f * powf(r.f(), .55f), x = .5f + cosf(t) * q, y = .5f + sinf(t) * q, R0 = r.r(.055f, .095f),
                up = .62f + .30f * (y - .3f), h = r.f();
          for (int i = 0; i < 70; i++) {
            float a = r.r(0, TAU), d = R0 * sqrtf(r.f()), k_ = r.r(.026f, .038f);
            one(x + cosf(a) * d, y + sinf(a) * d, r.r(0, TAU), k_, k_ * .36f, sat(up + .34f * sinf(a) * d / R0 + r.r(-.12f, .12f)), lerpM(h, r.f(), .4f),
                c / 46.f);
          }
        }  // y runs up a crown, so its top is lit and its underside dark
      else
        for (int i = 0; i < 17; i++) {
          float q = r.r(.13f, .20f);
          one(r.r(.14f, .86f), r.r(.14f, .86f), r.r(0, TAU), q, q * r.r(.27f, .36f), r.r(.45f, .92f), r.f(), 1);
        }
      vec4 mean{0, 0, 0, 0};
      float cov = 0;
      for (vec4 &q : px) {
        mean.x += q.x * q.w;
        mean.y += q.y * q.w;
        mean.z += q.z * q.w;
        mean.w += q.w;
        cov += q.w > .5f;
      }
      mean = {mean.x / mean.w, mean.y / mean.w, mean.z / mean.w, 0};
      cov /= N * N;
      std::vector<vec4> a = px, b;
      for (vec4 &q : a) q = {q.x * q.w, q.y * q.w, q.z * q.w, q.w};
      for (int l = 0, n = N; n; l++, n /= 2) {  // smaller copies keep the same share of cover, so that trees do not thin out with distance
        if (l) {
          b.assign((size_t)n * n, vec4{0, 0, 0, 0});
          for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++)
              for (int e = 0; e < 4; e++) {
                const vec4 &q = a[(size_t)(y * 2 + (e >> 1)) * n * 2 + x * 2 + (e & 1)];
                vec4 &o = b[(size_t)y * n + x];
                o = {o.x + q.x * .25f, o.y + q.y * .25f, o.z + q.z * .25f, o.w + q.w * .25f};
              }
          a.swap(b);
        }
        float lo = .5f, hi = 6;
        for (int i = 0; i < 12 && l; i++) {
          float m = (lo + hi) * .5f, c = 0;
          for (auto &q : a) c += q.w * m > .5f;
          (c / (n * n) < cov ? lo : hi) = m;
        }
        float sc = l ? lo : 1;
        out.resize((size_t)n * n * 4);
        for (int i = 0; i < n * n; i++) {
          const vec4 &q = a[i];
          float w = q.w > 1e-3f ? 1 / q.w : 0;
          vec4 o = w > 0 ? vec4{q.x * w, q.y * w, q.z * w, q.w * sc} : mean;
          out[i * 4] = MB::b8(o.x);
          out[i * 4 + 1] = MB::b8(o.y);
          out[i * 4 + 2] = MB::b8(o.z);
          out[i * 4 + 3] = MB::b8(o.w);
        }
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, k, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
      }
    }
  }
  // Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
  float mirrorPlane(vec3 eye, vec3 fwd) const {
    float best = 1e9f, y = 0;
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      float r = pool ? 3.2f : q.r, dx = std::max(0.f, fabsf(q.x - eye.x) - r), dz = std::max(0.f, fabsf(q.z - eye.z) - r * q.sq), d = dx * dx + dz * dz;
      if ((q.x - eye.x) * fwd.x + (q.z - eye.z) * fwd.z < -r) d += 900;
      if (d < best) {
        best = d;
        y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f;
      }
    }
    return y;
  }
  // Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles at this height. Returns false when there are none within sight.
  // each: a rectangle for every one of them, long ones in pieces.
  struct Patch {
    int r[4];
  };
  bool mirrorRect(const mat4 &VP, vec3 eye, float plane, int *rc, const Veil *veil = nullptr, std::vector<Patch> *each = nullptr) const {
    int lo[2] = {refl.w, refl.h}, hi[2] = {0, 0};
    const int size[2] = {refl.w, refl.h};
    Cull cu(VP, true);
    if (each) each->clear();
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      const float r = pool ? 3.4f : q.r * 1.46f, y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f, hz = pool ? r : r * q.sq;  // as far as water can stand, see puddle() in the shader
      if (fabsf(q.x - eye.x) + fabsf(q.z - eye.z) > 95 || eye.y > 30 || fabsf(y - plane) > (pool ? .12f : .2f)) continue;
      const int parts_ = std::min(std::max((int)(r * .4f), 1), 6);
      for (int part_ = 0; part_ < parts_; part_++) {
        const float hx = r / parts_, x = q.x - r + hx * (part_ * 2 + 1);
        if (cu.out({x, y, q.z}, {hx, .05f, hz}) || (veil && veil->hides({x, y, q.z}, {hx, .05f, hz}))) continue;
        vec4 c[4];
        for (int i = 0; i < 4; i++) {
          const vec3 p{x + (i == 1 || i == 2 ? hx : -hx), y, q.z + (i > 1 ? hz : -hz)};
          const float *m = VP.m;
          c[i] = {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], 0, m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]};
        }
        float a[2] = {1, 1}, b[2] = {-1, -1}, near_ = 1e9f;
        auto add = [&](float cx, float cy, float w) {
          const float at[2] = {cx / w, cy / w};
          for (int k = 0; k < 2; k++) a[k] = std::min(a[k], at[k]), b[k] = std::max(b[k], at[k]);
          near_ = std::min(near_, w);
        };
        for (int i = 0; i < 4; i++) {  // the part of it in front of the camera
          const vec4 &u = c[i], &v = c[(i + 1) & 3];
          const float N = .1f;
          if (u.w >= N) add(u.x, u.y, u.w);
          if ((u.w >= N) != (v.w >= N)) add(lerpM(u.x, v.x, (N - u.w) / (v.w - u.w)), lerpM(u.y, v.y, (N - u.w) / (v.w - u.w)), N);
        }
        const float far_ = smooth(6, 24, near_), edge[2] = {lerpM(.10f, .03f, far_), lerpM(.14f, .05f, far_)};  // ripples shift the picture, less so far away
        Patch t;
        for (int k = 0; k < 2; k++) {
          t.r[k] = (int)((clampf(a[k] - edge[k], -1, 1) * .5f + .5f) * size[k]);
          t.r[k + 2] = std::min(size[k], (int)((clampf(b[k] + edge[k], -1, 1) * .5f + .5f) * size[k]) + 1) - t.r[k];
        }
        if (t.r[2] <= 0 || t.r[3] <= 0) continue;
        for (int k = 0; k < 2; k++) lo[k] = std::min(lo[k], t.r[k]), hi[k] = std::max(hi[k], t.r[k] + t.r[k + 2]);
        if (each) each->push_back(t);
      }
    }
    for (int k = 0; k < 2; k++) rc[k] = lo[k], rc[k + 2] = hi[k] - lo[k];
    return rc[2] > 0 && rc[3] > 0;
  }
  // The part of a view that shows in a rectangle of the mirror texture, blown up to fill it: what lies outside of it need not be drawn.
  mat4 within(mat4 m, const int *rc) const {
    const float x0 = (rc[0] - 2) * 2.f / refl.w - 1, x1 = (rc[0] + rc[2] + 2) * 2.f / refl.w - 1, y0 = (rc[1] - 2) * 2.f / refl.h - 1, y1 = (rc[1] + rc[3] + 2) * 2.f / refl.h - 1;
    for (int c = 0; c < 4; c++) {
      m.m[c * 4] = (m.m[c * 4] * 2 - (x0 + x1) * m.m[c * 4 + 3]) / (x1 - x0);
      m.m[c * 4 + 1] = (m.m[c * 4 + 1] * 2 - (y0 + y1) * m.m[c * 4 + 3]) / (y1 - y0);
    }
    return m;
  }
  static Target makeTarget(int w, int h, GLenum fmt, bool dep) {
    Target t;
    t.w = w;
    t.h = h;
    glGenFramebuffers(1, &t.fb);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    t.tex = makeTex(w, h, fmt, GL_RGBA, GL_FLOAT, nullptr);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
    if (dep) {
      t.depth = makeTex(w, h, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    }
    return t;
  }
  static void freeTarget(Target &t) {
    if (t.fb) {
      glDeleteFramebuffers(1, &t.fb);
      if (t.tex) glDeleteTextures(1, &t.tex);
      if (t.depth) glDeleteTextures(1, &t.depth);
      if (t.sheet) glDeleteTextures(1, &t.sheet);
    }
    t = Target();
  }
  // Smoothed over time, except on a processor that has to draw by itself.
  bool temporal() const { return !lite || !software; }
  // ---- the scene in four sizes ----
  // Making a set of targets holds a picture up for thirty milliseconds, just when there is no time for it. So all that ADAPTIVE may need are made as soon as the
  // window has kept its size for half a second, which is on the title page.
  static const int RUNGS = 4;
  static float rungAt(int r) {
    static const float k[RUNGS] = {1, .85f, .73f, .62f};
    return k[r];
  }
  struct Shelf {
    int w = 0, h = 0;
    Target t[13];
  } shelf[RUNGS];
  int stood = 0;
  void trade(Shelf &s) {
    int k = 0;
    for (Target *t : {&hdr, &gb, &refl, &halfT, &zT, &ssrT, &ssrB, &aoT, &aoB, &airT, &compT, &tileT, &reachT}) std::swap(*t, s.t[k++]);
    std::swap(W, s.w);
    std::swap(H, s.h);
  }
  static void clear(Shelf &s) {
    for (Target &t : s.t) freeTarget(t);
    s.w = s.h = 0;
  }
  void rungSize(int r, int &w, int &h) const {  // as the game reckons it
    const float k = rungAt(r) * fit;
    w = std::max(64, (int)(fullW * k));
    h = std::max(64, (int)(fullH * k));
  }
  bool aRung(int w, int h) const {
    for (int r = 0; r < RUNGS; r++) {
      int a, b;
      rungSize(r, a, b);
      if (a == w && b == h) return true;
    }
    return false;
  }
  void stock() {
    if (quality != ADAPTIVE || software || multi || ++stood != 30 || !aRung(W, H)) return;
    for (int r = 0; r < RUNGS; r++) {
      int w, h;
      rungSize(r, w, h);
      bool there = w == W && h == H;
      Shelf *room = nullptr;
      for (Shelf &s : shelf) {
        there |= s.w == w && s.h == h;
        if (!s.w) room = &s;
      }
      if (there || !room) continue;
      Shelf now;
      trade(now);
      sized(w, h);
      glBindFramebuffer(GL_FRAMEBUFFER, gb.fb);
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
      trade(*room);
      trade(now);
    }
  }
  void resize(int w, int h) {
    const bool changed = multi != !temporal();
    if (w == W && h == H && !changed) {
      stock();
      return;
    }
    multi = !temporal();
    for (Shelf &s : shelf)  // of another window, or no longer wanted
      if (s.w && (changed || quality != ADAPTIVE || !aRung(s.w, s.h))) clear(s);
    Shelf last;
    const bool good = W > 0 && !changed && !multi && quality == ADAPTIVE && !software && aRung(W, H) && aRung(w, h);
    trade(last);
    for (Shelf &s : shelf)
      if (s.w == w && s.h == h) {
        trade(s);
        break;
      }
    for (Shelf &s : shelf)
      if (good && !s.w) {
        std::swap(s, last);
        break;
      }
    clear(last);
    if (W) return;
    stood = 0;
    if (!multi && msFb) {
      glDeleteFramebuffers(1, &msFb);
      glDeleteRenderbuffers(1, &msCol);
      glDeleteRenderbuffers(1, &msDep);
      msFb = 0;
      msW = msH = 0;
    }
    if (multi && (!msFb || w != msW || h != msH)) {
      msW = w;
      msH = h;
      if (msFb) {
        glDeleteFramebuffers(1, &msFb);
        glDeleteRenderbuffers(1, &msCol);
        glDeleteRenderbuffers(1, &msDep);
      }
      glGenFramebuffers(1, &msFb);
      glBindFramebuffer(GL_FRAMEBUFFER, msFb);
      glGenRenderbuffers(1, &msCol);
      glBindRenderbuffer(GL_RENDERBUFFER, msCol);
      glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, w, h);
      glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msCol);
      glGenRenderbuffers(1, &msDep);
      glBindRenderbuffer(GL_RENDERBUFFER, msDep);
      glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH24_STENCIL8, w, h);
      glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, msDep);
    }
    sized(w, h);
  }
  void sized(int w, int h) {
    W = w;
    H = h;
    int hw = std::max(1, w / 2), hh = std::max(1, h / 2);
    hdr = makeTarget(w, h, GL_RGBA16F, false);
    halfT = makeTarget(hw, hh, GL_R11F_G11F_B10F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    gb.w = w;
    gb.h = h;
    glGenFramebuffers(1, &gb.fb);
    glBindFramebuffer(GL_FRAMEBUFFER, gb.fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdr.tex, 0);
    gb.depth = makeTex(w, h, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, nullptr, false);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, gb.depth, 0);
    if (!multi) {
      gb.tex = makeTex(w, h, GL_RG16F, GL_RG, GL_FLOAT, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gb.tex, 0);
      gb.sheet = makeTex(w, h, GL_RGB10_A2, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gb.sheet, 0);
      const GLenum all[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
      glDrawBuffers(3, all);
      tileT = makeTarget((w + 19) / 20, (h + 19) / 20, GL_RG16F, false);
      reachT = makeTarget((w + 19) / 20, (h + 19) / 20, GL_RG16F, false);
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) fprintf(stderr, "scene framebuffer incomplete\n");
    compT = makeTarget(w, h, GL_R11F_G11F_B10F, false);
    airT = makeTarget(hw, hh, GL_R11F_G11F_B10F, false);
    if (!eyeT.fb) eyeT = makeTarget(1, 1, GL_RGBA16F, false), lastHour = -9;
    refl = makeTarget(hw, hh, GL_RGBA16F, true);
    zT = makeTarget(hw, hh, GL_R32F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    ssrT = makeTarget(hw, hh, GL_RGBA16F, false);
    ssrB = makeTarget(hw, hh, GL_RGBA16F, false);
    aoT = makeTarget(hw, hh, GL_RGBA16F, false);
    aoB = makeTarget(hw, hh, GL_RGBA8, false);
  }
  // What follows the smoothing has the size of the window, up to 1440p. It outlives every change of the scene's scale, so those do not show.
  void outputs(int w, int h) {
    const float most = quality == NATIVE ? 3840 * 2160 : 2560 * 1440, k = std::min(1.f, sqrtf(most / (w * (float)h)));
    w = std::max(64, (int)(w * k));
    h = std::max(64, (int)(h * k));
    if (multi) w = W, h = H;
    if (bloom[0].fb && bloom[0].w == std::max(1, w / 4) && bloom[0].h == std::max(1, h / 4) && (multi ? !past_[0].fb : past_[0].w == w && past_[0].h == h)) return;
    pastOk = false;
    for (auto &t : past_) freeTarget(t);
    for (auto &t : bloom) freeTarget(t);
    freeTarget(blurT);
    if (!multi) {
      for (auto &t : past_) t = makeTarget(w, h, GL_RGBA16F, false);
      blurT = makeTarget(w, h, GL_R11F_G11F_B10F, false);
    }
    for (auto &b : bloom) {  // a quarter of the size, an eighth, and so on
      const int by = &b == bloom ? 4 : 2;
      w = std::max(1, w / by);
      h = std::max(1, h / by);
      b = makeTarget(w, h, GL_R11F_G11F_B10F, false);
    }
  }

  // ---- where things were a picture ago ----------------------------------------
  struct Trail {
    std::vector<GVtx> last;
    size_t lastN = 0, front = 0;  // front: how many vertices of the herd lie before these in the buffer
    std::vector<int16_t> go;  // four a vertex: how far it has come, in units of 4 m
    std::vector<int> head, next, at;
    GLuint vb = 0;
    MeshUpload now{};
    bool pending = false, herd = false;  // herd: all of the picture lies in gHerd
  } trail;
  // Room for everybody who moves. All of it is touched now: a page of memory costs its first visitor more than what he does there.
  void reserveCrowd(Mesh &m) {
    dyn.reserveCrowd(m);
    const size_t n = GpuMesh::streamScratch().v.size();
    m.v.resize(m.v.capacity());
    m.i.resize(m.i.capacity());
    m.clear();
    trail.last.resize(n);
    trail.go.resize(n * 4);
  }
  // A helper for one small piece of work at a time. If it has not begun by the time somebody waits for it, it is done on the spot.
  struct Errand {
    enum { NONE, POSTED, BUSY } state = NONE;
    std::mutex guard;
    std::condition_variable news;
    std::function<void()> job;
    std::thread worker;
    bool stop = false;
    void send(std::function<void()> f) {
      wait();
      std::lock_guard<std::mutex> l(guard);
      job = std::move(f);
      state = POSTED;
      if (std::thread::hardware_concurrency() < 4) return;
      if (!worker.joinable()) worker = std::thread([this] {
          std::unique_lock<std::mutex> l(guard);
          for (;;) {
            news.wait(l, [&] { return stop || state == POSTED; });
            if (stop) return;
            state = BUSY;
            l.unlock();
            job();
            l.lock();
            state = NONE;
            news.notify_all();
          }
        });
      news.notify_all();
    }
    void wait() {
      std::unique_lock<std::mutex> l(guard);
      if (state == POSTED) {
        state = NONE;
        job();
      } else
        news.wait(l, [&] { return state == NONE; });
    }
    ~Errand() {
      {
        std::lock_guard<std::mutex> l(guard);
        stop = true;
      }
      news.notify_all();
      if (worker.joinable()) worker.join();
    }
  } errand;
  // Everybody and everything that moves, once a picture and before render().
  void movers(const Mesh &m) {
    trail.herd = false;
    if (!gHerd.join) gHerd.nv = gHerd.ni = 0;
    trail.front = gHerd.nv;
    trail.pending = true;
    errand.wait();
    trail.now = brew(m, GpuMesh::streamScratch(), (uint32_t)trail.front);
    errand.send([this] {
      if (!multi) follow(GpuMesh::streamScratch().v.data(), trail.now.nv, trail.last.data(), trail.lastN, trail);
      portion(GpuMesh::streamScratch(), trail.now, (uint32_t)trail.front);
    });
  }
  // The same when helpers build all of it, each a part of gHerd (see Cast).
  void movers() {
    errand.wait();
    Cooked &o = GpuMesh::streamScratch();
    o.ch.clear();
    o.lo = {1e9f, 1e9f, 1e9f}, o.hi = {-1e9f, -1e9f, -1e9f};
    trail.now = {};
    trail.lastN = 0;
    trail.pending = trail.herd = true;
  }
  // Sends all of it to the GPU, as late as possible: until then helpers are at work on the herd and on the matching.
  void settle(bool fresh) {
    Trail &t = trail;
    errand.wait();
    if (gHerd.join) gHerd.join(), gHerd.join = nullptr;
    if (t.herd) t.front = gHerd.nv;
    const size_t n = t.now.nv;
    const bool made = t.pending;
    t.pending = false;
    if (made) {
      Cooked &o = GpuMesh::streamScratch();
      dyn.commit(o, &t.now, &gHerd);
      if (n) o.v.swap(t.last);  // the next brew() writes over the older one
      t.lastN = n;
    }
    if (multi || !dyn.vao) return;
    glBindVertexArray(dyn.vao);
    if (made && !fresh && t.front + n) {
      if (!t.vb) glGenBuffers(1, &t.vb);
      glBindBuffer(GL_ARRAY_BUFFER, t.vb);
      glBufferData(GL_ARRAY_BUFFER, (t.front + n) * 8, nullptr, GL_STREAM_DRAW);
      if (t.front) glBufferSubData(GL_ARRAY_BUFFER, 0, t.front * 8, gHerd.go.data());
      if (n) glBufferSubData(GL_ARRAY_BUFFER, t.front * 8, n * 8, t.go.data());
      glEnableVertexAttribArray(13);
      glVertexAttribPointer(13, 4, GL_SHORT, GL_TRUE, 8, nullptr);
    } else
      glDisableVertexAttribArray(13);  // play() then says: nothing has moved
    glBindVertexArray(0);
  }
  // Whether two vertices can be the same corner of the same thing, a picture apart; then also how far it has come. Not the colour: blood dries, lamps flash.
  static bool same(const GVtx &a, const GVtx &b, int16_t *o) {
#if defined(__SSE2__) && !defined(__FMA__)
    static_assert(offsetof(GVtx, uv) == 16 && offsetof(GVtx, m) == 28);
    const __m128i kind = _mm_and_si128(_mm_xor_si128(_mm_loadu_si128((const __m128i *)&a.uv), _mm_loadu_si128((const __m128i *)&b.uv)), _mm_setr_epi32(-1, -1, 0, 255));
    const __m128 xyz = _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0)), d = _mm_and_ps(_mm_sub_ps(_mm_and_ps(_mm_loadu_ps(&a.p.x), xyz), _mm_and_ps(_mm_loadu_ps(&b.p.x), xyz)), xyz);
    const __m128 far_ = _mm_cmpnlt_ps(_mm_andnot_ps(_mm_set1_ps(-0.f), d), _mm_set1_ps(GO_MOST));
    if (_mm_movemask_epi8(_mm_cmpeq_epi32(_mm_or_si128(kind, _mm_castps_si128(far_)), _mm_setzero_si128())) != 0xffff) return false;
    const __m128i q = _mm_cvttps_epi32(_mm_mul_ps(d, _mm_set1_ps(GO_UNIT)));
    _mm_storel_epi64((__m128i *)o, _mm_packs_epi32(q, q));
#else
    const vec3 d = a.p - b.p;
    if (memcmp(&a.uv, &b.uv, 8) || a.m[0] != b.m[0] || !(fabsf(d.x) < GO_MOST && fabsf(d.y) < GO_MOST && fabsf(d.z) < GO_MOST)) return false;
    o[0] = (int16_t)(d.x * GO_UNIT), o[1] = (int16_t)(d.y * GO_UNIT), o[2] = (int16_t)(d.z * GO_UNIT), o[3] = 0;
#endif
    return true;
  }
  // Cloth is measured along the bent limb, so its texture places creep a little with every step: beside each other two corners only have to be alike.
  static bool alike(const GVtx &a, const GVtx &b, float most, int16_t *o) {
    const vec3 d = a.p - b.p;
    if (a.m[0] != b.m[0] || !(fabsf(a.uv.x - b.uv.x) < most && fabsf(a.uv.y - b.uv.y) < most) || !(dot(d, d) < .3f)) return false;
    o[0] = (int16_t)(d.x * GO_UNIT), o[1] = (int16_t)(d.y * GO_UNIT), o[2] = (int16_t)(d.z * GO_UNIT), o[3] = 0;
    return true;
  }
  // The mesh of everybody who moves is built anew for each picture, and people come and go in it. Vertices keep their order, materials and texture places, so both
  // meshes are walked side by side; after a gap the walk picks up again at marks that depend on the contents alone. The herd knows its own way.
  static void follow(const GVtx *a, size_t n, const GVtx *b, size_t ln, Trail &t) {
    if (t.go.size() < n * 4) t.go.resize((n + 16384) * 4);
    int16_t *go = t.go.data();
    auto sig = [](const GVtx &x) {
      uint32_t q[2];
      memcpy(q, &x.uv, 8);
      const uint32_t h = q[0] * 73856093u ^ q[1] * 19349663u ^ x.m[0] * 2654435761u;
      return h ^ h >> 15;
    };
    auto mark = [&](const GVtx *q) { return (sig(q[0]) * 31 + sig(q[1])) * 31 + sig(q[2]); };
    bool built = false;
    size_t j = 0, open_ = 0;  // open_: the first vertex since the walk lost its way
    if (ln > 2)
      for (size_t i = 0; i < n; i++) {
        if (j < ln && (same(a[i], b[j], go + i * 4) || alike(a[i], b[j], .03f, go + i * 4))) {
          j++;
          open_ = i + 1;
          continue;
        }
        if (open_ == i && j < ln) {  // a corner or a whole limb that has changed too much, with everything after it in its place?
          int16_t q[4];
          auto fits = [&](size_t k) {
            for (size_t e = k + 4; k < e; k++)
              if (!same(a[i + k], b[j + k], q) && !alike(a[i + k], b[j + k], .03f, q)) return false;
            return true;
          };
          size_t k = 1;
          const size_t most = std::min({n - i, ln - j, (size_t)900});
          while (k + 4 <= most && !fits(k)) k++;
          if (k + 4 <= most) {
            for (size_t x = 0; x < k; x++)
              if (!alike(a[i + x], b[j + x], 9e9f, go + (i + x) * 4)) memset(go + (i + x) * 4, 0, 8);
            i += k - 1, j += k, open_ = i + 1;
            continue;
          }
        }
        memset(go + i * 4, 0, 8);
        if (i + 2 >= n) continue;
        const uint32_t h = mark(a + i);
        if ((h >> 7 & 7) != 0) continue;
        if (!built) {
          built = true;
          t.head.assign(8192, -1);
          t.next.clear();
          t.at.clear();
          for (size_t k = 0; k + 2 < ln; k++) {
            const uint32_t g = mark(b + k);
            if ((g >> 7 & 7) != 0) continue;
            int &s = t.head[(g ^ g >> 13) & 8191];
            t.next.push_back(s);
            t.at.push_back((int)k);
            s = (int)t.at.size() - 1;
          }
        }
        float best = 1.5f;
        int found = -1, tries = 0;
        for (int k = t.head[(h ^ h >> 13) & 8191]; k >= 0 && tries < 200; k = t.next[k], tries++) {
          const GVtx &q = b[t.at[k]];
          if (memcmp(&q.uv, &a[i].uv, 8) || q.m[0] != a[i].m[0]) continue;
          const vec3 d = a[i].p - q.p;
          if (dot(d, d) < best) best = dot(d, d), found = t.at[k];
        }
        if (found < 0) continue;
        for (size_t x = i, y = (size_t)found; x > open_ && y > 0 && (same(a[x - 1], b[y - 1], go + (x - 1) * 4) || alike(a[x - 1], b[y - 1], .03f, go + (x - 1) * 4)); x--, y--) {}
        same(a[i], b[found], go + i * 4);
        j = (size_t)found + 1;
        open_ = i + 1;
      }
    if (ln <= 2) std::fill(t.go.begin(), t.go.begin() + (ptrdiff_t)n * 4, (int16_t)0);
  }
  struct Placed {
    const GpuMesh *m;
    mat4 x;
  };
  std::vector<Placed> placed;
  std::vector<mat4> instWas;
  std::vector<WasV> wv;
  GLuint wvb = 0;
  // Finds for every instance the one of the same mesh that it was in the last picture. Both queues are sorted by mesh and mostly keep their order.
  void recall(bool fresh) {
    const size_t n = insts.size();
    instWas.resize(n);
    size_t c = 0;
    for (size_t a = 0; a < n;) {
      const GpuMesh *m = insts[a].m;
      while (c < placed.size() && placed[c].m < m) c++;
      size_t e = c, p = c;
      while (e < placed.size() && placed[e].m == m) e++;
      for (; a < n && insts[a].m == m; a++) {
        const mat4 &x = insts[a].x;
        instWas[a] = x;
        if (fresh || c == e) continue;
        if (p < e && !memcmp(&placed[p].x, &x, sizeof x)) {
          p++;
          continue;
        }
        float best = 9;
        size_t found = e;
        for (size_t k = p > c + 6 ? p - 6 : c, z = std::min(e, p + 20); k < z; k++) {
          const float *o = placed[k].x.m;
          const float dx = o[12] - x.m[12], dy = o[13] - x.m[13], dz = o[14] - x.m[14], d = (dx * dx + dy * dy + dz * dz) * (k == p ? .4f : 1.f);
          if (d < best) best = d, found = k;
        }
        if (found < e) instWas[a] = placed[found].x, p = found + 1;
      }
      c = e;
    }
    placed.resize(n);
    for (size_t i = 0; i < n; i++) placed[i] = {insts[i].m, insts[i].x};
  }
  static void tex(int u, GLenum t, GLuint id) {
    glActiveTexture(GL_TEXTURE0 + u);
    glBindTexture(t, id);
  }
  static void common(Prog &p, vec3 cam, float w, float h) {
    p.use();
    p.v3("uCam", cam);
    p.v2("uRes", w, h);
  }
  void full(Target &t) {
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    glViewport(0, 0, t.w, t.h);
    glBindVertexArray(emptyVao);
  }

  // ---- light and weather of this moment -----------------------------------
  static float byHour(const float (*k)[2], int n, float h) {
    for (int i = 1; i < n; i++)
      if (h < k[i][0]) return lerpM(k[i - 1][1], k[i][1], (h - k[i - 1][0]) / (k[i][0] - k[i - 1][0]));
    return k[n - 1][1];
  }
  void environment() {
    const float hr = fmodf(gEnv.hour + 48, 24.f), rain = sat(gEnv.rain), fog = sat(gEnv.fog), nt = gEnv.night(), grey = sat(rain * 1.4f);
    vec3 s = Env::orb(hr, 15), mo = Env::orb(hr + 11, -8), c[PA_N];
    float e = asinf(s.y) * 180 / PI, ex;
    const int NK = (int)(sizeof SKY / sizeof *SKY);
    int k = 1;
    while (k + 1 < NK && SKY[k].e < e) k++;
    float t = sat((e - SKY[k - 1].e) / (SKY[k].e - SKY[k - 1].e));
    for (int i = 0; i < PA_N; i++) c[i] = lerpM(SKY[k - 1].c[i], SKY[k].c[i], t);
    ex = lerpM(SKY[k - 1].exp, SKY[k].exp, t);
    auto lum = [](vec3 v) { return v.x * .25f + v.y * .66f + v.z * .09f; };
    float L = lum(c[PA_HOR2]) * .8f + lum(c[PA_ZEN]) * .3f;
    vec3 g = lerpM(vec3{.93f, 1, 1.09f} * L, vec3{.082f, .067f, .060f}, nt);
    for (int i : {PA_HOR, PA_HOR2}) c[i] = lerpM(c[i], g, grey * .92f);
    for (int i : {PA_MID, PA_MID2}) c[i] = lerpM(c[i], g * .82f, grey * .92f);
    c[PA_ZEN] = lerpM(c[PA_ZEN], g * .62f, grey * .92f);
    for (int i : {PA_HAZE, PA_HAZE2}) c[i] = lerpM(c[i], g * .86f, std::max(grey * .92f, fog));
    for (int i : {PA_GLOW, PA_SIDE, PA_BACK, PA_RIM})
      c[i] *= 1 - .93f * grey;  // an overcast flattens everything towards grey; at night it throws the light of the city back
    c[PA_CLOUD] = lerpM(c[PA_CLOUD], g * .86f, grey);
    c[PA_CLOUD2] = lerpM(c[PA_CLOUD2], g * .50f, grey);
    c[PA_UP] = lerpM(c[PA_UP], lerpM(vec3{.95f, 1, 1.05f} * (lum(c[PA_UP]) * .80f), vec3{.112f, .098f, .094f}, nt), grey);
    c[PA_DOWN] = lerpM(c[PA_DOWN], vec3{1, 1, 1} * (lum(c[PA_DOWN]) * lerpM(.75f, 1.2f, nt)), grey);
    ex *= 1 + .20f * grey;
    bool moon = e < -2.5f;
    float mi = smooth(-3, -10, e) * smooth(.02f, .2f, mo.y) * (1 - .9f * grey);
    sun = moon ? mo : s;
    sunCol = moon ? vec3{.105f, .14f, .22f} * mi : c[PA_SUN] * (smooth(-1.5f, 2.f, e) * (1 - .97f * grey) * (1 - .7f * fog));
    exposure = ex;
    static const float HM[][2] = {{0, .30f},  {2, .13f},     {4.5f, .06f},  {6.5f, .30f},  {8, .28f}, {10, .16f},
                                  {15, .18f}, {17.1f, .34f}, {19.5f, .60f}, {21.5f, .62f}, {24, .30f}},
                       OF[][2] = {{0, .17f},  {3, .10f},  {5.5f, .12f}, {8, .55f}, {16, .55f},
                                  {18, .72f}, {20, .52f}, {22, .30f},   {24, .17f}};  // share of windows lit through the day: homes, offices
    for (int i = 0; i < PA_SUN; i++) fr.pal[i] = {c[i].x, c[i].y, c[i].z, 0};
    vec3 d = c[PA_SUN] * 8.f * smooth(-3, 0, e);
    fr.pal[15] = {d.x, d.y, d.z, 0};
    float day = lum(c[PA_UP]) / .70f, gain = .94f / ex * lerpM(1, 1.2f, nt);
    fr.pal[16] = {.16f * day + .012f, .145f * day + .008f, .135f * day + .005f, day};
    fr.pal[17] = {.62f * gain, .36f * gain, .155f * gain, hr};
    fr.sunT = {sun.x, sun.y, sun.z, gTime};
    fr.sunC = {sunCol.x, sunCol.y, sunCol.z, ex};
    fr.sky = {s.x, s.y, s.z, smooth(-5, -14, e) * (1 - grey)};
    fr.moon = {mo.x, mo.y, mo.z, smooth(-1, -9, e) * smooth(-.01f, .06f, mo.y) * (1 - .97f * grey)};
    fr.envA = {nt, sat(gEnv.wet), rain, byHour(HM, 11, hr)};
    fr.envB = {byHour(OF, 9, hr), gain, grey, (float)std::min<int>(16, (int)pud.size())};
    fr.fog = {.00017f + .00005f * smooth(35, 8, fabsf(e)) + .0010f * rain * rain + .009f * fog * fog, 200,
              .05f + .05f * smooth(45, 10, fabsf(e)) + .15f * rain + .3f * fog, sat(.35f * rain + fog)};
    if (indoor) {
      sunCol = {0, 0, 0};
      for (auto &q : fr.pal) q = {.010f, .012f, .012f, 0};
      fr.pal[8] = {.040f, .054f, .064f, 0};
      fr.pal[9] = {.026f, .033f, .038f, 0};
      fr.pal[16] = {.03f, .03f, .028f, .05f};
      fr.sunC = {0, 0, 0, exposure = 1.35f};
      fr.sky.w = fr.moon.w = 0;
      fr.envA = {0, 0, 0, 0};
      std::partial_sort(pudIn.begin(), pudIn.begin() + std::min<size_t>(16, pudIn.size()), pudIn.end(),
                        [&](const Puddle &a, const Puddle &b) { return len2(vec3{a.x - lastEye.x, 0, a.z - lastEye.z}) < len2(vec3{b.x - lastEye.x, 0, b.z - lastEye.z}); });
      fr.envB = {0, 1, 0, (float)std::min<size_t>(16, pudIn.size())};
      fr.fog = {.004f, 200, 0, 0};
    }
    for (int i = 0; i < 16; i++) {
      const auto &q = indoor ? pudIn : pud;
      fr.pud[i] = i < (int)q.size() ? vec4{q[i].x, q[i].z, q[i].r, q[i].sq} : vec4{};
    }
    for (int i = 0; i < 8; i++) fr.rip[i] = rip[i];
  }
  float glow = 0;  // how much light all lamps, fires and flashes near the camera give
  // Lights go into a table, and each 7 m cell of a grid around the camera lists the ones that reach it, after how high they reach.
  void gridLights(vec3 eye) {
    const float R = CELL * GRID * .5f;
    float x0 = floorf(eye.x / CELL) * CELL - R, z0 = floorf(eye.z / CELL) * CELL - R;
    struct Q {
      float k;
      int i;
    };
    static std::vector<Q> ord;
    ord.clear();
    for (int i = 0; i < (int)lights.size(); i++) {
      Light &l = lights[i];
      float d = len(vec3{l.p.x - eye.x, 0, l.p.z - eye.z}), f = 1 - smooth(R * .72f, R * .93f, d);
      if (f <= 0 || l.r <= 0) continue;
      l.c *= f;
      ord.push_back({d / l.r, i});
    }
    if (ord.size() > (size_t)LMAX) {
      std::nth_element(ord.begin(), ord.begin() + LMAX, ord.end(), [](const Q &a, const Q &b) { return a.k < b.k; });
      ord.resize(LMAX);
    }
    fr.grid = {x0, z0, 1 / CELL, (float)ord.size()};
    glow = 0;
    for (const Q &q : ord) {
      const Light &l = lights[q.i];
      glow += (l.c.x + l.c.y + l.c.z) * l.r / (1 + q.k * q.k * l.r * l.r * .002f);
    }
    if (ord.empty()) return;
    if (indoor) {  // his eye gets used to a lit room, where the torch then counts for less
      static float room = 0;
      for (const Light &t : lights) {
        if (!t.shadow) continue;
        const vec3 at = t.p + norm(t.d) * 2.5f;
        float sum = 0;
        for (const Light &l : lights) {
          const float q = len2(l.p - at) / (l.r * l.r);
          if (!l.shadow && l.r > 4 && l.cone <= 0 && q < 1) sum += (1 - q) * (1 - q) * .75f / (1 + 18 * q) * (l.c.x + l.c.y + l.c.z) * .33f;
        }
        room += (sum - room) * sat((gTime - lastT) * 2.5f);
        if (!(room >= 0 && room < 1e3f)) room = 0;
        break;
      }
      for (Light &t : lights)
        if (t.shadow) t.c *= 1 / (1 + .8f * room);
    }
    static std::vector<vec4> dat;
    dat.assign(ord.size() * 4, vec4{});
    lampPick(eye, ord.size(), [&](size_t n) -> Light & { return lights[ord[n].i]; });
    struct Slot {
      float k;
      uint16_t i;
    };
    static std::vector<Slot> cell;
    static std::vector<uint8_t> cnt;
    cell.resize((size_t)GRID * GRID * PER);
    cnt.assign((size_t)GRID * GRID, 0);
    static std::vector<float> top;  // how high the lights of a cell reach
    top.assign((size_t)GRID * GRID, -1e3f);
    int row0 = GRID, row1 = -1;
    for (int n = 0; n < (int)ord.size(); n++) {
      const Light &l = lights[ord[n].i];
      bool spot = l.cone > 0;
      vec3 dir = spot ? norm(l.d) : vec3{0, -1, 0};
      vec3 c = l.c * fr.envB.y;
      dat[n * 4] = {l.p.x, l.p.y, l.p.z, 1 / (l.r * l.r)};
      dat[n * 4 + 1] = {c.x, c.y, c.z, spot ? l.cone : 0};
      dat[n * 4 + 2] = {dir.x, dir.y, dir.z, spot && fabsf(dir.y) < .3f && !l.shadow && !indoor ? 1.f : 0.f};
      dat[n * 4 + 3] = {l.tube.x, l.tube.y, l.tube.z, 0};
      int layer = 0;
      for (auto &q : lampSh.cast)
        if (q.light == n) {
          const float *m = q.M.m;
          const vec3 x{m[0], m[4], m[8]}, z{m[2], m[6], m[10]}, d{m[3], m[7], m[11]};
          const float a = dot(z, d);
          layer = q.layer + 1;
          fr.lampM[q.layer] = q.M;
          fr.lampK[q.layer] = {1 / len(x), std::min(q.k, 1.f), a, m[14] - a * m[15]};
        }
      const uint16_t entry = (uint16_t)((n + 1) | layer << 10 | (spot && dir.y > -.99999f ? 1 << 13 : 0) | (len2(l.tube) > 0 ? 1 << 15 : 0));  // see lamps() in the shaders
      const float up = l.p.y + fabsf(l.tube.y) + (spot ? l.r * std::max(0.f, dir.y >= l.cone ? 1.f : cosf(acosf(dir.y) - acosf(l.cone))) : l.r), reach = l.r * (indoor ? .93f : .95f);  // beyond that the shaders leave it out
      float pw = c.x + c.y + c.z, sn = spot ? sqrtf(std::max(0.f, 1 - l.cone * l.cone)) : 0, fl = sqrtf(dir.x * dir.x + dir.z * dir.z);
      int a0 = std::max(0, (int)((l.p.x - l.r - x0) / CELL)), a1 = std::min(GRID - 1, (int)((l.p.x + l.r - x0) / CELL)),
          b0 = std::max(0, (int)((l.p.z - l.r - z0) / CELL)), b1 = std::min(GRID - 1, (int)((l.p.z + l.r - z0) / CELL));
      row0 = std::min(row0, b0), row1 = std::max(row1, b1);
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) {
          float cx = x0 + (a + .5f) * CELL - l.p.x, cz = z0 + (b + .5f) * CELL - l.p.z, d = sqrtf(cx * cx + cz * cz), m = CELL * .71f;
          const float ex = std::max(0.f, fabsf(cx) - CELL * .5f - fabsf(l.tube.x)), ez = std::max(0.f, fabsf(cz) - CELL * .5f - fabsf(l.tube.z));
          if (ex * ex + ez * ez > reach * reach) continue;
          if (spot && fl > .6f && d > m) {
            float along = (cx * dir.x + cz * dir.z) / fl, off = fabsf(cx * dir.z - cz * dir.x) / fl;
            if (along < -m || (off - m) * l.cone > (along + m) * sn * 1.05f) continue;
          }  // cells beside a headlight's cone
          float q = std::max(0.f, d - m) / l.r, k = pw * (1 - q * q) / (1 + 7 * q * q);
          int ci = b * GRID + a;
          Slot *s = &cell[(size_t)ci * PER];
          int nn = cnt[ci];
          top[ci] = std::max(top[ci], up);
          if (nn == PER - 1) {
            if (s[PER - 2].k >= k) continue;
            nn = PER - 2;
          }
          int at = nn;
          while (at > 0 && s[at - 1].k < k) {
            s[at] = s[at - 1];
            at--;
          }
          s[at] = {k, entry};
          cnt[ci] = (uint8_t)(nn + 1);
        }
    }
    static std::vector<uint16_t> ix;
    static int was0 = 0, was1 = GRID - 1;  // the rows of cells that had any light in them the last time
    const int a = std::min(row0, was0), b = std::max(row1, was1);
    ix.assign((size_t)std::max(b - a + 1, 0) * GRID * PER, 0);
    for (int i = row0 * GRID; i < (row1 + 1) * GRID; i++)
      if (cnt[i]) {
        uint16_t *o = &ix[(size_t)(i - a * GRID) * PER];
        *o = (uint16_t)std::min(65535.f, std::max(1.f, (top[i] + 1024) * 32 + 1));
        for (int j = 0; j < cnt[i]; j++) *++o = cell[(size_t)i * PER + j].i;
      }
    was0 = row0, was1 = row1;
    if (lampRows()) {
      glBindBuffer(GL_UNIFORM_BUFFER, lubo);
      glBufferData(GL_UNIFORM_BUFFER, LMAX * 4 * sizeof(vec4), nullptr, GL_STREAM_DRAW);
      glBufferSubData(GL_UNIFORM_BUFFER, 0, dat.size() * sizeof(vec4), dat.data());
      glBindBufferBase(GL_UNIFORM_BUFFER, 1, lubo);
    } else {
      tex(TU_LDAT, GL_TEXTURE_2D, lDat);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 4, (GLsizei)ord.size(), GL_RGBA, GL_FLOAT, dat.data());
    }
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    if (b >= a) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, a, GRID * PER / 4, b - a + 1, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, ix.data());
  }

  // Picks the twenty lights that glow most in the air in front of the camera.
  void airLights(vec3 eye, vec3 fwd) {
    struct Q {
      float k;
      int i;
    };
    static std::vector<Q> o;
    o.clear();
    air_.clear();
    for (int i = 0; i < (int)lights.size(); i++) {
      const Light &l = lights[i];
      vec3 e = l.p - eye;
      float d = len(e), a = dot(e, fwd);
      if (a < -l.r * .5f || d > 260) continue;
      o.push_back({(l.c.x + l.c.y + l.c.z) * l.air * smooth(260, 150, d) * (a > d * .5f ? 1.f : .45f) / (d + 6), i});
    }
    size_t n = std::min<size_t>(o.size(), 15);
    std::partial_sort(o.begin(), o.begin() + n, o.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
    const float last = o.size() > n && n ? o[n - 1].k : 0;
    for (size_t i = 0; i < n; i++) {
      const Light &l = lights[o[i].i];
      vec3 c = l.c * (fr.envB.y * l.air * smooth(260, 150, len(l.p - eye)) * (last > 0 ? sat((o[i].k - last) / (last * .5f + 1e-6f)) : 1) *
                      (l.cone > .5f ? .55f
                       : l.r > 24   ? .25f
                                    : sat(l.r * .09f - .15f))),
           d = l.cone > .5f ? norm(l.d) : vec3{0, 0, 0};
      air_.push_back({l.p.x, l.p.y, l.p.z, l.cone > .5f ? l.cone : 0});
      air_.push_back({c.x, c.y, c.z, 0});
      air_.push_back({d.x, d.y, d.z, 0});
    }  // the weakest fade out, so that none pops
  }

  // ---- geometry -------------------------------------------------------------
  struct Run {
    GLuint vao;
    uint32_t first, n;
    GLint base;  // added to every index
    float off;
  };
  typedef std::vector<Run> Runs[FM_N];
  Runs runs;
  bool sorted_ = false;  // near ones first: worth more draw calls where a pixel is dear
  bool ordered = false;  // whether the runs that see() has found are in such an order, which play() then keeps
  // Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
  // distance from eye, is left out. Only to is written, so that a helper may do it.
  static void gather(Runs &to, bool nearFirst, const Cull &cu, const GpuMesh *const *src, size_t count, vec3 eye, float small, float fine, float maxD, const Veil *veil) {
    auto gap = [&](vec3 c, vec3 h) {
      vec3 d{std::max(0.f, fabsf(c.x - eye.x) - h.x), std::max(0.f, fabsf(c.y - eye.y) - h.y), std::max(0.f, fabsf(c.z - eye.z) - h.z)};
      return len(d);
    };
    for (const GpuMesh *const *end = src + count; src < end; src++) {
      const GpuMesh *m = *src;
      if (!m->n || cu.out(m->c, m->h) || (maxD < 1e8f && gap(m->c, m->h) > maxD) || (veil && veil->hides(m->c, m->h))) continue;
      const bool many = m->ch.size() > 1;
      for (auto &q : m->ch) {
        if (many && cu.out(q.c, q.h)) continue;
        const float off = gap(q.c, q.h);
        int l = level(std::max(fine, small * off));
        uint32_t n = q.n[l], at = q.first[l] + m->pageI;
        const GLint base = (GLint)m->pageV;
        if (!n || (many && veil && veil->hides(q.c, q.h))) continue;
        auto &r = to[q.fam];
        if (!r.empty() && r.back().vao == m->vao && r.back().base == base && r.back().first + r.back().n == at && (!nearFirst || fabsf(r.back().off - off) < 3))
          r.back().n += n, r.back().off = std::min(r.back().off, off);
        else
          r.push_back({m->vao, at, n, base, off});
      }
    }
  }
  static void nearest(Runs &to) {
    for (auto &r : to) std::stable_sort(r.begin(), r.end(), [](const Run &a, const Run &b) { return a.off < b.off; });
  }
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr) {
    for (auto &r : runs) r.clear();
    ordered = sorted_;
    gather(runs, sorted_, cu, src.data(), src.size(), eye, small, fine, maxD, veil);
    if (sorted_) nearest(runs);
  }
  // All still things but those that change places with others just now: these are drawn by themselves.
  void solids(std::vector<const GpuMesh *> &o) const {
    o = statics;
    for (auto &q : fades)
      if (!q.rest) o.erase(std::find(o.begin(), o.end(), q.m));
  }
  // The main view, solid or glass: see() with what has been found ahead of time, if it was, and with what moves behind it.
  void seeMain(const Cull &view, const std::vector<const GpuMesh *> &src, vec3 eye, float px, bool glass) {
    if (!ahead.good || sorted_) return see(view, src, eye, px, 0, 1e9f, &veil);
    for (int f = 0; f < FM_N; f++) runs[f].swap(glass ? ahead.glass[f] : ahead.solid[f]);
    ordered = false;
    const GpuMesh *moving = &dyn;
    if (!glass) gather(runs, false, view, &moving, 1, eye, px, 0, 1e9f, &veil);
  }
  static int level(float size) {
    int l = 0;
    while (l + 1 < LODS && LOD_SIZE[l + 1] <= size) l++;
    return l;
  }  // the coarsest level whose losses stay below this size
  static void solidSides(int f, bool mirrored) {
    if (f == FM_WALL || f == FM_GROUND) {
      glEnable(GL_CULL_FACE);
      glFrontFace(mirrored ? GL_CW : GL_CCW);
    } else
      glDisable(GL_CULL_FACE);
  }  // walls and roads are closed bodies: their far sides need no drawing
  static void still() {
    glVertexAttrib4f(5, 1, 0, 0, 0);
    glVertexAttrib4f(6, 0, 1, 0, 0);
    glVertexAttrib4f(7, 0, 0, 1, 0);
    glVertexAttrib4f(8, 1, 1, 1, 0);
    glVertexAttrib1f(9, 0);
    glVertexAttrib4f(10, 1, 0, 0, 0);
    glVertexAttrib4f(11, 0, 1, 0, 0);
    glVertexAttrib4f(12, 0, 0, 1, 0);
    glVertexAttrib4f(13, 0, 0, 0, 0);
  }  // identity placement for meshes that are not instances
  static int row(int f) {  // the order of families in a list of draws: those that only show their shape in a map of depth lie side by side
    static const int at[FM_N] = {0, 4, 3, 1, 5, 6, 2};  // base, rich, deep; walls; ground, cut-outs and panes
    return at[f];
  }
  // Draws what see() has found of a family, or of all from f to last in the order of row(): whatever lies in the same buffers with a single call.
  // within: of the many small parts of the base and of leaves only what is nearer than so many metres.
  void play(int f, int last = -1, float within = 1e9f) const {
    struct List {
      GLuint vao;
      std::vector<GLsizei> n;
      std::vector<const void *> from;
      std::vector<GLint> base;
    };
    static std::vector<List> list;
    size_t used = 0;
    for (int k = 0; k < FM_N; k++) {
      if (row(k) < row(f) || row(k) > row(last < 0 ? f : last)) continue;
      for (const Run &r : runs[k]) {
        if (r.off >= within && (k == FM_BASE || k == FM_CUT)) continue;
        size_t i = ordered || k == FM_PANE ? std::max<size_t>(used, 1) - 1 : 0;
        while (i < used && list[i].vao != r.vao) i++;
        if (i == used) {
          if (used++ == list.size()) list.emplace_back();
          list[i].vao = r.vao;
          list[i].n.clear(), list[i].from.clear(), list[i].base.clear();
        }
        list[i].n.push_back((GLsizei)r.n);
        list[i].from.push_back((const void *)((size_t)r.first * 4));
        list[i].base.push_back(r.base);
      }
    }
    if (!used) return;
    still();
    for (size_t i = 0; i < used; i++) {
      const List &q = list[i];
      glBindVertexArray(q.vao);
      glMultiDrawElementsBaseVertex(GL_TRIANGLES, q.n.data(), GL_UNSIGNED_INT, q.from.data(), (GLsizei)q.n.size(), q.base.data());
    }
  }
  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
    uint32_t fams;  // a bit for each family it has at this level
  };
  std::vector<InstV> iv;
  std::vector<vec4> sph;
  std::vector<float> ballX, ballY, ballZ, ballR;  // the same again, by rows
  std::vector<uint8_t> seen_;
  // Sorts the queue by mesh so that every pass can draw each mesh once.
  void sortInsts() {
    struct Key {
      const GpuMesh *m;
      uint32_t i;
    };
    static std::vector<Key> key;
    static std::vector<Inst> sorted;
    const size_t n = insts.size();
    key.clear();
    bool done = true;
    for (size_t i = 0; i < n; i++) {
      done &= !i || insts[i - 1].m <= insts[i].m;
      key.push_back({insts[i].m, (uint32_t)i});
    }
    if (!done) {
      std::sort(key.begin(), key.end(), [](const Key &a, const Key &b) { return a.m != b.m ? a.m < b.m : a.i < b.i; });
      sorted.clear();
      for (const Key &k : key) sorted.push_back(insts[k.i]);
      insts.swap(sorted);
    }
    sph.clear();
    for (auto *row : {&ballX, &ballY, &ballZ, &ballR}) row->assign((n + 3) & ~(size_t)3, 0.f);
    seen_.resize((n + 3) & ~(size_t)3);
    for (auto &i : insts) {
      vec3 c = xform(i.x, i.m->c);
      float s = len(vec3{i.x.m[0], i.x.m[1], i.x.m[2]});
      const size_t k = sph.size();
      sph.push_back({c.x, c.y, c.z, (len(i.m->h) + (i.def >= 0 ? .4f : 0)) * std::max(s, .01f)});
      ballX[k] = c.x, ballY[k] = c.y, ballZ[k] = c.z, ballR[k] = sph[k].w;
    }
  }
  Veil veil;
  // Rasterize the static occluders while the main thread builds the people,
  // vehicles and effects. The world owns the meshes until the next stream().
  // Only the main thread touches GL. Always join this frame before drawing it.
  struct WallJob {
    static const int BANDS = 4;
    int left = 0;
    mat4 vp;
    vec3 eye;
    float px = 0;
    std::atomic<int> open{0};                          // bands of the veil still to be drawn
    std::vector<std::pair<float, const vec3 *>> most;  // the walls that fill most of the view, with how much
  } walls;
  // Then a helper looks what still things the main view shows. That holds for exactly the view and the fineness it was told.
  struct Ahead {
    Runs solid, glass;
    std::vector<const GpuMesh *> from;
    bool good = false;
  } ahead;
  float fineness(const View &v) const { return 2 * tanf(v.fov * .5f) / H * (lite ? 2.8f : 1.6f); }  // metres a pixel covers at one metre, and some
  // What stands still moves into the shared pages as soon as it is on show. To be called when the lists are complete.
  void house() {
    for (auto *list : {&statics, &glassy})
      for (const GpuMesh *m : *list) const_cast<GpuMesh *>(m)->house();
    for (const Fade &q : fades) const_cast<GpuMesh *>(q.m)->house();
  }
  struct Camera {
    mat4 P, Vm, VP;
    vec3 fwd, upv;
  };
  Camera camera(const View &v) const {
    Camera c;
    c.P = mPersp(v.fov, (float)W / H, nearZ, farZ);
    c.fwd = norm(v.at - v.eye);
    c.upv = v.roll != 0 ? qrot(qaxis(c.fwd, v.roll), v.up) : v.up;
    c.Vm = mLook(v.eye, v.at, c.upv);
    c.VP = c.P * c.Vm;
    return c;
  }
  bool wallsStarted = false;  // set and consumed on the render thread
  void startWalls(const View &v) {
    if (!Team::hands() || statics.empty()) return;
    walls.vp = camera(v).VP;
    walls.eye = v.eye;
    walls.px = fineness(v);
    wallsStarted = true;
    gTeam.send([](void *who, int) {
      Renderer &r = *(Renderer *)who;
      r.choose(Cull(r.walls.vp, true), r.walls.vp, r.walls.eye);
      r.walls.open = WallJob::BANDS;
      for (int k = 0; k < WallJob::BANDS; k++) gTeam.send(drape, who, k, r.walls.left, true);
    }, this, 0, walls.left);
  }
  static void drape(void *who, int band) {  // whoever is done last looks what shows beside the veil
    Renderer &r = *(Renderer *)who;
    r.hang(band, WallJob::BANDS);
    if (r.walls.open.fetch_sub(1) == 1) r.lookAhead();
  }
  void lookAhead() {
    const Cull view(walls.vp, true);
    for (int f = 0; f < FM_N; f++) ahead.solid[f].clear(), ahead.glass[f].clear();
    solids(ahead.from);
    gather(ahead.solid, false, view, ahead.from.data(), ahead.from.size(), walls.eye, walls.px, 0, 1e9f, &veil);
    gather(ahead.glass, false, view, glassy.data(), glassy.size(), walls.eye, walls.px, 0, 1e9f, &veil);
  }
  void stopWalls() {
    gTeam.wait(walls.left);
    wallsStarted = false;
  }
  std::vector<vec4> air_;                                // what FS_AIR needs: the lights in view that show in the air
  void choose(const Cull &cu, const mat4 &vp, vec3 eye) {  // the walls that fill most of the view: hang() then draws the veil from them
    auto &w = walls.most;
    w.clear();
    veil.begin(vp);
    for (const GpuMesh *m : statics) {
      if (m->face.empty() || cu.out(m->c, m->h)) continue;
      for (size_t i = 0; i < m->face.size(); i++) {
        const WallFace &q = m->face[i];
        const vec3 e = eye - q.c;
        const float far_ = dot(e, e);
        if (far_ > q.reach || dot(q.n, e) <= 0) continue;
        const float d = std::max(4.f, sqrtf(far_) - q.r), k = 4 * q.r * q.r / (d * d);
        if (k > WALL_LEAST) w.push_back({k, &m->wall[i * 3]});
      }
    }
    if (w.size() > 400) {
      std::nth_element(w.begin(), w.begin() + 400, w.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
      w.resize(400);
    }
  }
  void hang(int band, int bands) {  // one of so many bands of the veil, each a whole number of its blocks high
    const int rows = Veil::VH / Veil::BK, a = rows * band / bands * Veil::BK, b = rows * (band + 1) / bands * Veil::BK;
    for (auto &q : walls.most) veil.wall(q.second, a, b);
    veil.finish(a, b);
  }
  // Where on a map of the sun something that moves has been drawn, in 32 by 32 squares: only those have to be taken from the kept map again.
  struct Print {
    static constexpr int N = 32;
    uint32_t row[N] = {};
    void mark(float x, float y, float rx, float ry) {  // middle and half size, in units of half the map
      auto at = [](float f) { return (int)clampf((f + 1) * (N / 2), 0, N - 1); };
      if (x + rx < -1 || x - rx > 1 || y + ry < -1 || y - ry > 1) return;
      const uint32_t bits = (0xffffffffu >> (N - 1 - at(x + rx))) & (0xffffffffu << at(x - rx));
      for (int i = at(y - ry), e = at(y + ry); i <= e; i++) row[i] |= bits;
    }
    void box(const mat4 &M, vec3 c, vec3 h, float more) {
      const float *m = M.m;
      mark(m[0] * c.x + m[4] * c.y + m[8] * c.z + m[12], m[1] * c.x + m[5] * c.y + m[9] * c.z + m[13], fabsf(m[0]) * (h.x + more) + fabsf(m[4]) * (h.y + more) + fabsf(m[8]) * (h.z + more),
           fabsf(m[1]) * (h.x + more) + fabsf(m[5]) * (h.y + more) + fabsf(m[9]) * (h.z + more));
    }
    // The same for a box that has been turned and moved by X.
    void body(const mat4 &M, const mat4 &X, vec3 c, vec3 h, float more) {
      const float *m = M.m, *x = X.m;
      float at[2], half_[2];
      for (int k = 0; k < 2; k++) {
        const vec3 u{m[k], m[4 + k], m[8 + k]};
        const float a = u.x * x[0] + u.y * x[1] + u.z * x[2], b = u.x * x[4] + u.y * x[5] + u.z * x[6], d = u.x * x[8] + u.y * x[9] + u.z * x[10];
        at[k] = a * c.x + b * c.y + d * c.z + u.x * x[12] + u.y * x[13] + u.z * x[14] + m[12 + k];
        half_[k] = fabsf(a) * h.x + fabsf(b) * h.y + fabsf(d) * h.z + more * len(u);
      }
      mark(at[0], at[1], half_[0], half_[1]);
    }
    void add(const Print &o) {
      for (int i = 0; i < N; i++) row[i] |= o.row[i];
    }
    // As few rectangles as it takes without much ado: x, y, end of x, end of y, six bits each. More than most: one for everything.
    int rects(int *o, int most) const {
      struct Open {
        int x, e, y;
      } open_[N];
      int n = 0, no = 0;
      for (int y = 0; y <= N; y++) {
        const uint32_t r = y < N ? row[y] : 0;
        Open cur[N];
        int nc = 0;
        for (int x = 0; x < N;) {
          if (!(r >> x & 1)) {
            x++;
            continue;
          }
          int e = x;
          while (e < N && r >> e & 1) e++;
          cur[nc++] = {x, e, y};
          x = e;
        }
        for (int i = 0; i < no; i++) {
          bool on = false;
          for (int k = 0; k < nc; k++)
            if (cur[k].x == open_[i].x && cur[k].e == open_[i].e) cur[k].y = open_[i].y, on = true;
          if (on) continue;
          if (n == most) return o[0] = 32 << 12 | 32 << 18, 1;
          o[n++] = open_[i].x | open_[i].y << 6 | open_[i].e << 12 | y << 18;
        }
        no = nc;
        std::copy(cur, cur + nc, open_);
      }
      return n;
    }
  };
  // Which casters a map of the sun can do without: those that stand wholly where the finer map before it is asked, and those whose shadow falls beside the picture
  // and beside what the puddles show.
  struct Shade {
    const Cull *view, *mirror;
    vec3 sun;  // towards it
    const mat4 *finer = nullptr, *map = nullptr;
    Print *print = nullptr;  // gets the place of all that is not left out
    bool beside(const Cull &cu, vec3 c, vec3 end, float r) const {
      for (int i = 0; i < cu.n; i++) {
        const vec4 &q = cu.p[i];
        if (std::max(q.x * c.x + q.y * c.y + q.z * c.z, q.x * end.x + q.y * end.y + q.z * end.z) + q.w < -r - .6f) return true;
      }
      return false;
    }
    bool idle(vec3 c, float r) const {
      if (finer) {
        const float *m = finer->m, k = (r + .3f) * sqrtf(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]);
        const float x = m[0] * c.x + m[4] * c.y + m[8] * c.z + m[12], y = m[1] * c.x + m[5] * c.y + m[9] * c.z + m[13];
        if (std::max(fabsf(x), fabsf(y)) + k < .88f) return true;
      }
      const vec3 end = c - sun * (std::max(0.f, c.y + r + 8) / sun.y);  // where the shadow has reached the lowest ground
      return beside(*view, c, end, r) && (!mirror || beside(*mirror, c, end, r));
    }
  };
  // Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1, int who = EYE,
                          const Shade *shade = nullptr) {
    std::vector<Batch> o;
    o.reserve(128);
    static std::vector<uint32_t> by[LODS];
    const size_t count = insts.size();
    cu.balls(ballX.data(), ballY.data(), ballZ.data(), ballR.data(), count, seen_.data());
    for (size_t i = 0; i < count;) {
      if (!seen_[i]) {
        i++;
        continue;
      }
      const GpuMesh *m = insts[i].m;
      for (; i < count && insts[i].m == m; i++) {
        if (!seen_[i] || (only >= 0 && insts[i].thin != only) || !(insts[i].show & who)) continue;
        const vec4 &s = sph[i];
        vec3 c{s.x, s.y, s.z};
        float d = std::max(0.f, len(c - eye) - s.w), sz = std::max(fine, small * d);
        if (s.w * 2 < sz || d > maxD || (veil && veil->hides(c, {s.w, s.w, s.w})) || (shade && shade->idle(c, s.w))) continue;
        if (shade) shade->print->body(*shade->map, insts[i].x, m->c, m->h, insts[i].def >= 0 ? .4f : .12f);
        if (who == SUN0 && insts[i].tint.w > 0 && s.w > 1.2f) sz = std::max(sz, LOD_SIZE[1]);  // the shadow of a car does not show its trim
        // Preserve the trim and lamps on nearby cars even at low render scales.
        if (only == 0 && insts[i].tint.w > 0 && d < 9) sz = std::min(sz, .055f);
        by[level(sz)].push_back((uint32_t)i);
      }
      for (int l = 0; l < LODS; l++) {
        if (by[l].empty()) continue;
        uint32_t fams = 0;
        for (auto &q : m->ch)
          if (q.n[l]) fams |= 1u << q.fam;
        if (m->n && fams) {
          o.push_back({m, (int)iv.size(), (int)by[l].size(), l, fams});
          for (uint32_t k : by[l]) {
            const Inst &q = insts[k];
            iv.emplace_back();
            InstV &v = iv.back();
            for (int r = 0; r < 3; r++)
              for (int j = 0; j < 4; j++) v.m[r * 4 + j] = q.x.m[j * 4 + r];
            v.tint[0] = q.tint.x;
            v.tint[1] = q.tint.y;
            v.tint[2] = q.tint.z;
            v.tint[3] = q.tint.w;
            v.def = (float)(q.def + 1);
            v.was = (float)k;
            v.blood[0] = q.blood.x;
            v.blood[1] = q.blood.y;
            v.blood[2] = q.blood.z;
            v.blood[3] = q.blood.w;
          }
        }
        by[l].clear();
      }
    }
    return o;
  }
  // The draws of such lists, for the card to read: laid down when a pass first asks for a list, family by family.
  struct Laid {
    int at;    // its first instance, which no other list has
    size_t n;  // how many batches
    uint32_t from[FM_N + 1];
  };
  std::vector<DrawV> orders;
  std::vector<Laid> laid;
  GLuint orderVb = 0;
  size_t orderRoom = 0, sent = 0;
  GpuMesh depot;  // stands for the whole depot: its buffers with the attributes of instances
  const Laid &lay(const std::vector<Batch> &b) {
    for (const Laid &l : laid)
      if (l.at == b[0].at && l.n == b.size()) return l;
    static std::vector<DrawV> by[FM_N];
    for (const Batch &q : b) {
      const Depot::Slot &s = q.m->slot;
      if (!s.fresh) gDepot.put(q.m->vb, q.m->ib, q.m->nv, q.m->ni, q.m->slot);
      for (const Chunk &c : q.m->ch)
        if (c.n[q.lod]) by[row(c.fam)].push_back({(GLuint)c.n[q.lod], (GLuint)q.n, s.i + (GLuint)c.first[q.lod], (GLint)s.v, (GLuint)q.at});
    }
    Laid l{b[0].at, b.size(), {}};
    for (int k = 0; k < FM_N; k++) {
      l.from[k] = (uint32_t)orders.size();
      orders.insert(orders.end(), by[k].begin(), by[k].end());
      by[k].clear();
    }
    l.from[FM_N] = (uint32_t)orders.size();
    laid.push_back(l);
    return laid.back();
  }
  void sendOrders() {
    if (sent == orders.size()) return;
    if (!orderVb) glGenBuffers(1, &orderVb);
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, orderVb);
    if (!sent || orders.size() > orderRoom) {
      orderRoom = std::max(orderRoom, orders.size() * 2);
      glBufferData(GL_DRAW_INDIRECT_BUFFER, (GLsizeiptr)(orderRoom * sizeof(DrawV)), nullptr, GL_STREAM_DRAW);
      sent = 0;
    }
    glBufferSubData(GL_DRAW_INDIRECT_BUFFER, (GLintptr)(sent * sizeof(DrawV)), (GLsizeiptr)((orders.size() - sent) * sizeof(DrawV)), &orders[sent]);
    sent = orders.size();
  }
  // Draws one family of a list, or all from f to last in the order of row().
  void play(const std::vector<Batch> &b, int f, int last_ = -1) {
    if (b.empty()) return;
    if (const DrawMany many = drawMany()) {
      const Laid &l = lay(b);
      const uint32_t from = l.from[row(f)], to = l.from[row(last_ < 0 ? f : last_) + 1];
      if (from == to) return;
      sendOrders();
      if (!gDepot.vao || !depot.vaoI) {
        depot.vb = gDepot.vb, depot.ib = gDepot.ib;
        depot.layoutI(depot.vaoI);
        gDepot.vao = depot.vaoI;
      } else
        glBindVertexArray(depot.vaoI);
      depot.aim(ivb, 0, multi ? 0 : wvb);
      many(GL_TRIANGLES, GL_UNSIGNED_INT, (const void *)(from * sizeof(DrawV)), (GLsizei)(to - from), 0);
      return;
    }
    if (last_ >= 0 && last_ != f) {
      for (int k = 0; k < FM_N; k++)
        if (row(k) >= row(f) && row(k) <= row(last_)) play(b, k);
      return;
    }
    const GpuMesh *last = nullptr;
    bool bound = false;
    for (auto &q : b) {
      if (!(q.fams >> f & 1)) continue;
      if (q.m != last) last = q.m, bound = false;
      q.m->instances(ivb, (size_t)q.at, q.n, f, q.lod, multi ? 0 : wvb, bound);  // only the main view reads where they were, and only it has these rows
    }
  }

  // Lays down the depth of the main view before its colours, so that the costly shaders run little more than once a pixel: the still things that see() has found, small
  // parts and leaves only nearby, and of the others those that hide more than they cost. Both programs place a corner alike to the last bit; the small offset is for a
  // driver that does not. turn: the number of the picture as the scene shader gets it, by which leaves and fences thin out; 0: smooth edges, which are left to it.
  void lay(const mat4 &vp, vec3 eye, float turn, const std::vector<Batch> &b) {
    static std::vector<Batch> big;
    big.clear();
    for (auto &q : b) {
      uint32_t corners = 0;
      for (auto &c : q.m->ch)
        if (c.fam != FM_CUT && c.fam != FM_PANE) corners += c.n[q.lod];
      // How much of the view they fill, as the square of size over distance: a pixel is about 1e-6 of it, and hidden once saves the card as much time as a corner or two cost.
      const float r2 = len2(q.m->h);
      float fills = 0;
      for (int i = q.at; i < q.at + q.n; i++) fills += r2 / std::max(r2, len2(vec3{iv[i].m[3], iv[i].m[7], iv[i].m[11]} - eye));
      if (fills > .0025f + (float)corners * (float)q.n * 2e-7f) big.push_back(q);
    }
    for (int k = 0; k < 3; k++) glColorMaski(k, 0, 0, 0, 0);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(.02f, 1.f);
    static const int from[] = {FM_WALL, FM_BASE, FM_CUT}, to[] = {FM_GROUND, FM_DEEP, FM_CUT};
    for (int k = 0; k < (turn > 0 ? 3 : 2); k++) {  // closed bodies, what is seen from both sides, what has holes
      Prog &p = k == 2 ? keep : depth;
      p.use();
      p.m("uVP", vp);
      p.f("uGust", gTime);
      if (k == 2) p.f("uTurn", turn);
      solidSides(from[k], false);
      play(from[k], to[k], 60);
      play(big, from[k], to[k]);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    for (int k = 0; k < 3; k++) glColorMaski(k, 1, 1, 1, 1);
  }

  // A local, scene-linear reflection of the real skyline, street and signs.
  // Refresh one side per picture. Only the static city goes into the cube, so
  // a car never reflects its own interior. The distant fleet uses envAt().
  struct CarReflection {
    static constexpr int side = 192;
    GLuint fb = 0, cube = 0, depth = 0;
    vec3 at;
    int face = 0, age = 0, idle = 0;
    float hour = -100, weight = 0;
    bool failed = false, sound = false;  // sound: the graphics have said that they can draw into it. Asked once, for a driver on a thread of its own has to catch up first
    int due = 0;    // so many sides are drawn one after another
    float lit = 0;  // the light about when that began
    // While the car has hardly moved since the last side its picture will do as it is. A side now and then keeps up with the lights of the street. When there is suddenly more or
    // less light about (glow) or another hour all sides go round once: a flash must not stay behind in the paint.
    bool rests(vec3 eye, float glow) {
      if (fabsf(glow - lit) > lit * .12f + .5f) lit = glow, due = 6 + (6 - face) % 6;
      if (age < 16 || len(eye - at) > .16f || fabsf(hour - gEnv.hour) > .3f || due > 0 || ++idle % 4 == 0) {
        due = std::max(due - 1, 0);
        return false;
      }
      Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, cube);
      return true;
    }
    bool start(vec3 eye) {
      if (failed) return false;
      if (!fb) {
        glGenFramebuffers(1, &fb);
        glGenTextures(1, &cube);
        Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, cube);
        for (int i = 0; i < 6; i++)
          glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA16F, side, side, 0, GL_RGBA, GL_FLOAT, nullptr);
        for (GLenum axis : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R})
          glTexParameteri(GL_TEXTURE_CUBE_MAP, axis, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 5);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
        depth = makeTex(side, side, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr, false);
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
      }
      Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, 0);
      if (age && (len(eye - at) > 10 || fabsf(hour - gEnv.hour) > .3f)) reset();
      at = eye;
      hour = gEnv.hour;
      glBindFramebuffer(GL_FRAMEBUFFER, fb);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, cube, 0);
      if (!sound && !(sound = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)) {
        failed = true;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return false;
      }
      glViewport(0, 0, side, side);
      glClearColor(0, 0, 0, 0);
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      return true;
    }
    mat4 view() const {
      static const vec3 d[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
      const vec3 up = face == 2 ? vec3{0, 0, 1} : face == 3 ? vec3{0, 0, -1} : vec3{0, -1, 0};
      return mPersp(PI * .5f, 1, .32f, 950) * mLook(at, at + d[face], up);
    }
    void finish() {
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, cube);
      face = (face + 1) % 6;
      age = std::min(age + 1, 16);
      if (age >= 6 && !face) glGenerateMipmap(GL_TEXTURE_CUBE_MAP);  // once all sides have been round
      weight = smooth(5, 15, (float)age);
    }
    void reset() {
      face = age = 0;
      weight = 0;
    }
    void bind(Prog &p) const {
      p.v3("uCarAt", at);
      p.f("uCarStrength", weight);
    }
  } reflection;

  bool carInView(vec3 eye, vec3 fwd, vec3 &at) const {
    // Look for a painted body rather than a wheel or a detached part.
    float best = 30;
    for (size_t i = 0; i < insts.size(); ++i) {
      if (insts[i].tint.w <= 0 || sph[i].w < 1.65f) continue;
      vec3 p{sph[i].x, sph[i].y, sph[i].z}, v = p - eye;
      float z = dot(v, fwd);
      if (z < -sph[i].w) continue;
      float d = len(v), score = d + 2 * (d - z);
      if (score < best) {
        at = p + vec3{0, .35f, 0};
        best = score;
      }
    }
    return best < 30;
  }

  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player. The still parts of 0, 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing that moves.
  bool farTurn = false;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, rest = 0, age = 0, late = 0;
    uint32_t still = 0;  // what stands on it, see standsOn
  };
  uint32_t standsOn(const mat4 &M) const {  // another number as soon as a mesh that reaches into this map is made anew, comes or goes
    const Cull cu(M, false);
    uint32_t sum = 1;
    for (const GpuMesh *m : statics)
      if (m->n && !cu.out(m->c, m->h)) sum += m->made * 2654435761u ^ m->made >> 7;
    return sum;
  }
  Casc cs[CASC];
  Print printed[3];  // where the maps hold something that moves
  static constexpr float LOOSE = .08f;  // how far the player may stray from the middle of cascade 0 before it is drawn anew, in units of half its size
  vec3 focusWas;
  mat4 sunView(vec3 ctr, vec3 sn, float r) const {  // orthographic, snapped to whole texels so that edges hold still while the camera moves
    const float D = r > 300 ? 2200.f : 420.f;
    mat4 L = mLook(ctr + sn * D, ctr, {0, 1, 0});
    float tx = 2 * r / SM;
    vec3 o = xform(L, {0, 0, 0});
    L.m[12] -= fmodf(o.x, tx);
    L.m[13] -= fmodf(o.y, tx);
    return mOrtho(-r, r, -r, r, 1, D * 2 + 60) * L;
  }
  // What belongs to the tiles and stirs in the wind close to the player. It is drawn anew each time, all else on cascade 0 that stands still is kept.
  struct {
    std::vector<Run> runs, firm;  // firm: fences and the like, which are cut out as well but stand still
    Print print;
  } leaves;
  void findLeaves(const mat4 &M) {
    const Cull cu(M, false);
    leaves.runs.clear();
    leaves.firm.clear();
    leaves.print = Print();
    for (const GpuMesh *m : statics) {
      if (!m->n || cu.out(m->c, m->h)) continue;
      for (const Chunk &q : m->ch) {
        if (q.fam != FM_CUT || !q.n[0] || cu.out(q.c, q.h)) continue;
        (q.stirs ? leaves.runs : leaves.firm).push_back({m->vao, q.first[0] + m->pageI, q.n[0], (GLint)m->pageV, 0});
        if (q.stirs) leaves.print.box(M, q.c, q.h, .15f);
      }
    }
  }
  // Takes the squares of a map in which something has moved from the kept one again, or all of it.
  void again(int c, const Print &p, bool all) {
    int o[260] = {};
    const int n = all ? (o[0] = 32 << 12 | 32 << 18, 1) : p.rects(o, 256);
    if (!n) return;
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, keepTex);
    restore.use();
    restore.i("uLayer", c);
    glUniform4iv(restore.u("uRun"), (n + 3) / 4, o);
    glBindVertexArray(emptyVao);
    glDepthFunc(GL_ALWAYS);
    glDrawArrays(GL_TRIANGLES, 0, n * 6);
    glDepthFunc(GL_LEQUAL);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
  }
  enum Cast { SOLID = 1, LEAVES = 2, MOVING = 4 };  // all that belongs to the tiles, without and with what stirs in the wind; the mesh of those who move
  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine) { cast(vp, Cast((still_ ? SOLID | LEAVES : 0) | (moving ? MOVING : 0)), moving, fine); }
  // Those who move, one by one: whoever throws a shadow into the picture and is not in a finer map.
  void seeMoving(const Cull &cu, const Shade &sh, bool stirring) {
    for (auto &r : runs) r.clear();
    if (stirring) runs[FM_CUT] = leaves.runs;
    if (dyn.n)
      for (const Chunk &q : dyn.ch) {
        if (!q.n[0] || cu.out(q.c, q.h) || sh.idle(q.c, len(q.h))) continue;
        sh.print->box(*sh.map, q.c, q.h, .05f);
        auto &r = runs[q.fam];
        if (!r.empty() && r.back().vao == dyn.vao && r.back().first + r.back().n == q.first[0])
          r.back().n += q.n[0];
        else
          r.push_back({dyn.vao, q.first[0], q.n[0], 0});
      }
  }
  void cast(const mat4 &vp, Cast what, const std::vector<Batch> *things, float fine, const Shade *shade = nullptr) {
    Cull cu(vp, false);
    static std::vector<const GpuMesh *> dy;
    dy = {&dyn};
    for (int k = 0; k < 2; k++) {
      if (!(what & (k ? MOVING : SOLID | LEAVES))) continue;
      if (k && shade)
        seeMoving(cu, *shade, shade->map == &fr.sh[0]);
      else
        see(cu, k ? dy : statics, {0, 0, 0}, 0, k ? 0 : fine);
      if (what == SOLID) runs[FM_CUT] = leaves.firm;
      for (int cut = 0; cut < 2; cut++) {
        const bool own = k || what & SOLID, more = things && (k || !(what & MOVING));
        if (!own && !more) continue;
        if (shade && things->empty() && (cut ? runs[FM_CUT].empty() : runs[FM_BASE].empty() && runs[FM_WALL].empty() && runs[FM_RICH].empty() && runs[FM_DEEP].empty())) continue;
        Prog &p = cut ? depthCut : depth;
        p.use();
        p.m("uVP", vp);
        p.f("uGust", gTime);
        for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_DEEP, (int)FM_CUT})
          if ((f == FM_CUT) == (cut == 1)) {
            if (f == FM_RICH || f == FM_DEEP) continue;  // together with the first
            const int last = f == FM_BASE ? (int)FM_DEEP : f;
            solidSides(f, false);
            if (own) play(f, last);
            if (more) play(*things, f, last);
          }
      }
    }
    glDisable(GL_CULL_FACE);
  }

  // ---- light from all round ----
  // A small cube of what can be seen from one place, sifted for every roughness, and a smaller one of what falls on a matt surface. In the city the shaders
  // paint the picture (sky and street of the hour), below ground it is taken of the station itself, one side a frame, from where the player stands.
  struct Probe {
    static const int SIDE = 128, LEVELS = 5, MATT = 16;
    GLuint fb = 0, raw = 0, env = 0, irr = 0, depth = 0;
    Prog sift;
    int face = 0, todo = 0;
    bool in = false, ready = false;
    float hour = -99, rain = 0, fog = 0;
    vec3 at, lo{-95, -1.1f, -5.2f}, hi{95, 4.3f, 10.7f};  // lo, hi: the room it stands in, to set reflections right
    static GLuint cube(int side, int levels, bool mip) {
      GLuint t = 0;
      glGenTextures(1, &t);
      tex(TU_A, GL_TEXTURE_CUBE_MAP, t);
      for (int l = 0; l < levels; l++)
        for (int i = 0; i < 6; i++)
          glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, l, GL_RGBA16F, side >> l, side >> l, 0, GL_RGBA, GL_FLOAT, nullptr);
      for (GLenum a : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_CUBE_MAP, a, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
      glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
      return t;
    }
    void init() {
      sift = makeProg("probe", VS_FULL, FS_PROBE);
      raw = cube(SIDE, 8, true);
      env = cube(SIDE, LEVELS, true);
      irr = cube(MATT, 1, false);
      depth = makeTex(SIDE, SIDE, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr, false);
      glGenFramebuffers(1, &fb);
      glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    }
    mat4 view(int f) const {  // starts beyond his own arms and the gun; where a wall is nearer than that the picture stays as it was
      static const vec3 d[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
      return mPersp(PI * .5f, 1, .8f, 260) * mLook(at, at + d[f], f == 2 ? vec3{0, 0, 1} : f == 3 ? vec3{0, 0, -1} : vec3{0, -1, 0});
    }
    void target(GLuint t, int f, int level, bool deep) {
      glBindFramebuffer(GL_FRAMEBUFFER, fb);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, deep ? depth : 0, 0);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, t, level);
    }
    void pass(GLuint emptyVao, int f, float mode, float blend) {
      sift.i("uFace", f);
      sift.f("uMode", mode);
      sift.f("uSide", (float)SIDE);
      sift.f("uBlend", blend);
      glBindVertexArray(emptyVao);
      glDrawArrays(GL_TRIANGLES, 0, 3);
    }
  } probe;
  std::vector<Batch> inProbe;
  int probeFaces = 0;
  // Called before the instances are sent off: says how many sides are due and queues what stands about for them.
  void probePlan(vec3 eye) {
    Probe &p = probe;
    const float dh = fabsf(gEnv.hour - p.hour);
    const bool cut = !p.ready || p.in != indoor || (!indoor && dh > .2f && dh < 23.8f) || (indoor && len(eye - p.at) > 25);
    if (cut)
      p.todo = 6, p.face = 0;
    else if (!p.todo && (indoor || dh > .004f || fabsf(gEnv.rain - p.rain) > .01f || fabsf(gEnv.fog - p.fog) > .01f))
      p.todo = 6;
    if (cut || (p.todo == 6 && !indoor)) p.hour = gEnv.hour, p.rain = gEnv.rain, p.fog = gEnv.fog;
    if (indoor) p.at = eye;
    p.in = indoor;
    probeFaces = cut ? 6 : p.todo ? 1 : 0;
    inProbe.clear();
    if (indoor && probeFaces == 1 && !insts.empty()) inProbe = pick(Cull(p.view(p.face), true), eye, .02f, .03f, 60);
    fr.probe[0] = {p.at.x, p.at.y, p.at.z, indoor ? 1.f : 0.f};
    fr.probe[1] = {p.lo.x, p.lo.y, p.lo.z, multi ? 0.f : (float)(pictures & 63)};  // and which picture this is, for noise that comes to rest over a few of them
    fr.probe[2] = {p.hi.x, p.hi.y, p.hi.z, 0};
  }
  void probeDraw() {
    Probe &p = probe;
    if (!p.fb) p.init();
    tex(TU_ENV, GL_TEXTURE_CUBE_MAP, p.env);
    tex(TU_IRR, GL_TEXTURE_CUBE_MAP, p.irr);
    if (!probeFaces) return;
    const bool all = probeFaces == 6;
    static std::vector<const GpuMesh *> scenery;
    if (indoor) {
      scenery = statics;
      scenery.push_back(&dyn);
    }
    if (all && indoor) {  // nothing is known yet: start from a dim grey
      glClearColor(.05f, .05f, .05f, 1);
      for (int f = 0; f < 6; f++) {
        for (int l = 0; l < Probe::LEVELS; l++) p.target(p.env, f, l, false), glClear(GL_COLOR_BUFFER_BIT);
        p.target(p.irr, f, 0, false);
        glClear(GL_COLOR_BUFFER_BIT);
      }
    }
    for (int round = 0; round < (all && indoor ? 2 : 1); round++) {
      for (int k = 0; k < probeFaces; k++) {
        const int f = (p.face + k) % 6;
        p.target(p.raw, f, 0, indoor);
        glViewport(0, 0, Probe::SIDE, Probe::SIDE);
        glDisable(GL_BLEND);
        if (!indoor) {
          glDisable(GL_DEPTH_TEST);
          common(p.sift, p.at, (float)Probe::SIDE, (float)Probe::SIDE);
          p.pass(emptyVao, f, -2, 1);
          continue;
        }
        glEnable(GL_DEPTH_TEST);
        glClearColor(0, 0, 0, 0);
        glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
        const mat4 vp = p.view(f);
        see(Cull(vp, true), scenery, p.at, .012f, 0, 120);
        for (int m : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND, (int)FM_DEEP}) {
          Prog &q = low[m];
          common(q, p.at, (float)Probe::SIDE, (float)Probe::SIDE);
          q.m("uVP", vp);
          q.f("uPlane", -10000);
          q.f("uGust", gTime);
          solidSides(m, false);
          play(m);
          if (!all) play(inProbe, m);
        }
        glDisable(GL_CULL_FACE);
      }
      glDisable(GL_DEPTH_TEST);
      tex(TU_A, GL_TEXTURE_CUBE_MAP, p.raw);
      if (all || !indoor || p.face == 5) glGenerateMipmap(GL_TEXTURE_CUBE_MAP);  // of all sides at once, so only when all have been round
      const float blend = all || !indoor ? 1.f : .45f;
      if (blend < 1) {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
      }
      for (int k = 0; k < probeFaces; k++) {
        const int f = (p.face + k) % 6;
        for (int l = 0; l <= Probe::LEVELS; l++) {
          const bool matt = l == Probe::LEVELS;
          const int side = matt ? Probe::MATT : Probe::SIDE >> l;
          p.target(matt ? p.irr : p.env, f, matt ? 0 : l, false);
          glViewport(0, 0, side, side);
          common(p.sift, p.at, (float)side, (float)side);
          p.pass(emptyVao, f, matt ? -1.f : l / (Probe::LEVELS - 1.f), blend);
        }
      }
      glDisable(GL_BLEND);
    }
    if (!all) p.face = (p.face + 1) % 6;
    p.todo = all ? 0 : p.todo - 1;
    p.ready = true;
    tex(TU_A, GL_TEXTURE_CUBE_MAP, 0);
    glEnable(GL_DEPTH_TEST);
  }

  // ---- shadows of lamps ----
  // The few lamps that count most round the camera get a depth map each: first whoever asks for one (the light on a gun), then the strongest near ones. What
  // stands still is kept, only what moves is drawn afresh. Of the headlights in the street two have to do, and they take turns: a map is looked up with the
  // matrix it was drawn with, so it may be a picture old.
  struct LampShadows {
    static const int N = 6;
    enum How { KEPT, WHOLE, OLD };  // walls from the store and what moves on top, all of it anew, the map as it is
    struct Cast {
      mat4 M;
      size_t light = 0;
      int layer = 0;
      float k = 0;  // how much it counts, so that a lamp which leaves the few does not blink
      bool fresh = false, asked = false;
      How how = KEPT;
      vec3 p;
      float wide = 1;  // half the width of what it lights a metre away
      std::vector<Batch> in;
    };
    struct Stay {  // a thing among the instances that stands still: it is in the store with the walls
      size_t key;
      int lod;
      bool there;
    };
    struct Slot {
      vec3 p, d;  // where the map was drawn from
      float cone = -9;
      size_t seen = 0, moved = 0;  // the walls that are in the store, and what moves in the map
      int rect[4] = {0, 0, 0, 0};  // where the map differs from the store: x, y from and to
      int age = 0;
      bool used = false;
      vec3 at;  // where the lamp was last
      mat4 M;
      int old = 0;
      std::vector<Stay> stay;     // by key
      int rested = 0, calm = 0;  // for how many pictures there have been others that could go there, and from which picture on they may
      int late = 0;              // how often other walls had to wait for their turn to go there
    } slot[N];
    int side = 0;
    GLuint tex = 0, keep = 0, fb[N] = {}, keepFb[N] = {};
    std::vector<Cast> cast;
    std::vector<vec3> was;
  } lampSh;
  template <class F>
  void lampPick(vec3 eye, size_t n, F &&get) {
    LampShadows &S = lampSh;
    S.cast.clear();
    static std::vector<vec3> now;
    now.clear();
    struct C {
      float k;
      size_t i;
    };
    static std::vector<C> o;
    o.clear();
    if (indoor || gEnv.night() > .05f)
      for (size_t i = 0; i < n; i++) {
        const Light &l = get(i);
        const float d = len(l.p - eye), pw = l.c.x + l.c.y + l.c.z, reach = !indoor ? 34.f : std::max(30.f, l.r * .8f);  // the head-lights of a train come from far
        if (l.r < 3.5f || pw < .05f || d > reach) continue;
        if (!l.shadow) {
          if (l.cone <= 0 && (!indoor || l.p.y < 1.6f)) continue;  // a bare bulb only throws them downwards
          now.push_back(l.p);
          bool old = false;  // a flash that was not there a moment ago gets none
          for (vec3 q : S.was) old |= len(q - l.p) < .8f;
          if (!old) continue;
        }
        o.push_back({l.shadow ? 1e6f / (1 + d) : pw * smooth(reach, reach * .75f, d) / (1 + d * d * (indoor ? 5.5f / (l.r * l.r) : .06f)), i});
      }
    S.was.swap(now);
    if (o.empty()) return;
    std::sort(o.begin(), o.end(), [](const C &a, const C &b) { return a.k > b.k; });
    const size_t most = lite && !software ? 2 : indoor ? 5 : 4;
    auto beam = [&](const Light &l) { return !indoor && l.cone > 0 && fabsf(norm(l.d).y) < .3f; };
    float next_ = 0, nextBeam = 0;  // the strongest of those that get none
    size_t few = 0;
    int beams = 0;
    for (const C &c : o) {
      const bool b = beam(get(c.i));
      if (few < most && (!b || beams < 2)) {
        o[few++] = c;
        beams += b;
        continue;
      }
      if (few >= most && next_ <= 0) next_ = c.k;
      if (b && nextBeam <= 0) nextBeam = c.k;
      if (few >= most) break;
    }
    o.resize(few);
    bool taken[LampShadows::N] = {};
    for (int turn = 0; turn < 3; turn++)  // first those who stand where they stood, then those who have moved a little, then the new ones
      for (const C &c : o) {
        if (std::any_of(S.cast.begin(), S.cast.end(), [&](const LampShadows::Cast &q) { return q.light == c.i; })) continue;
        const Light &l = get(c.i);
        const vec3 d = l.cone > 0 ? norm(l.d) : vec3{0, -1, 0};
        int at = -1;
        float best = 1.2f;
        for (int s = 0; s < LampShadows::N; s++) {
          const auto &q = S.slot[s];
          if (taken[s]) continue;
          if (turn == 2) {
            if (at < 0 || q.age > S.slot[at].age) at = s;
            continue;
          }
          if (!q.used || q.cone != l.cone || dot(q.d, d) < (turn ? .9f : .9999f)) continue;
          const float gone = turn ? len(q.at - l.p) : len(q.p - l.p) * 60;
          if (gone < best) at = s, best = gone;
        }
        if (at < 0) continue;
        taken[at] = true;
        LampShadows::Cast q;
        q.light = c.i;
        q.layer = at;
        q.asked = l.shadow;
        q.fresh = turn > 0;
        q.how = turn == 1 || (turn == 2 && (l.shadow || beam(l))) ? LampShadows::WHOLE : LampShadows::KEPT;
        q.k = l.shadow ? 1 : sat((c.k / std::max(beam(l) ? std::max(next_, nextBeam) : next_, 1e-4f) - 1) / .35f);
        const float half = l.cone > 0 ? std::min(acosf(std::min(l.cone, .999f)) * 1.04f, 1.22f) : 1.24f;
        q.M = mPersp(half * 2, 1, l.shadow ? .42f : l.cone > 0 ? .3f : .16f, l.r) * mLook(l.p, l.p + d, fabsf(d.y) > .95f ? vec3{1, 0, 0} : vec3{0, 1, 0});
        q.p = l.p;
        q.wide = tanf(half);
        auto &sl = S.slot[at];
        sl.at = l.p;
        if (turn == 1 && !indoor && !l.shadow) q.how = LampShadows::OLD;  // unless it is its turn
        if (!turn) q.M = sl.M;  // the walls in the store were drawn with this one. Turning a lamp on the spot moves no shadow
        S.cast.push_back(q);
        if (turn == 2) sl.old = 0, sl.used = true, sl.cone = l.cone;
        if (turn && q.how != LampShadows::OLD) sl.p = l.p, sl.d = d, sl.M = q.M, sl.seen = 0;
      }
    LampShadows::Cast *due = nullptr;
    for (auto &q : S.cast)
      if (q.how == LampShadows::OLD && ++S.slot[q.layer].old && (!due || S.slot[q.layer].old > S.slot[due->layer].old)) due = &q;
    for (auto &q : S.cast) {
      auto &sl = S.slot[q.layer];
      if (&q == due) {
        const Light &l = get(q.light);
        q.how = LampShadows::WHOLE;
        sl.p = l.p, sl.d = norm(l.d), sl.M = q.M, sl.seen = 0, sl.old = 0;
      } else if (q.how == LampShadows::OLD) {
        q.M = sl.M;
        q.fresh = false;
      }
    }
    for (int s = 0; s < LampShadows::N; s++) S.slot[s].age = taken[s] ? 0 : std::min(S.slot[s].age + 1, 9999);
  }
  void lampPlan(vec3 eye) {
    int others = 0;
    for (auto &q : lampSh.cast)  // under all lamps but the strongest every other picture will do for what moves
      if (q.how == LampShadows::KEPT && !q.asked && !q.fresh && others++ && ((pictures + others) & 1) && lampSh.slot[q.layer].seen) q.how = LampShadows::OLD;
    for (auto &q : lampSh.cast) {  // coarser for all but the one that was asked for. Under a lamp that hangs still it does not depend on where the eye is, so that what stands there can stay in the store
      if (q.how == LampShadows::OLD) continue;
      const bool hangs = q.how == LampShadows::KEPT && !q.asked && lampSh.side;
      q.in = pick(Cull(q.M, true).ends(q.M), hangs ? q.p : eye, hangs ? 3 * q.wide / lampSh.side : q.asked ? .003f : .006f, q.asked ? .015f : !indoor || (hangs && len(q.p - eye) > 14) ? .06f : .03f, 1e9f, nullptr, -1, LAMP);  // in the street a point of the map is four centimetres wide on the ground
    }
  }
  // What moves in the light of a lamp: a number that stays the same as long as all of it stands still, and the part of the map it takes up.
  size_t lampStir(const LampShadows::Cast &q, const Cull &cu, int side, int *rect) const {
    float lo[2] = {1, 1}, hi[2] = {-1, -1};
    const float *m = q.M.m;
    const float zoom = 1 / q.wide;
    auto add = [&](vec3 c, float r) {
      const float w = m[3] * c.x + m[7] * c.y + m[11] * c.z + m[15];
      for (int k = 0; k < 2; k++) {
        const float at = m[k] * c.x + m[4 + k] * c.y + m[8 + k] * c.z + m[12 + k], R = r * zoom, a = at - R, b = at + R;
        if (w - r < .05f) {
          lo[k] = -1, hi[k] = 1;
          continue;
        }
        lo[k] = std::min(lo[k], a / (a < 0 ? w - r : w + r));
        hi[k] = std::max(hi[k], b / (b > 0 ? w - r : w + r));
      }
    };
    size_t h = 1469598103934665603ull;
    for (const Batch &b : q.in) {
      h = ((h ^ (size_t)b.m ^ (size_t)b.lod << 4) * 1099511628211ull ^ b.m->made) * 1099511628211ull;
      bool leaves = false;
      for (const Chunk &c : b.m->ch) leaves |= c.fam == FM_CUT;
      if (leaves) h = (h ^ (size_t)pictures) * 1099511628211ull;  // these stir in the wind
      for (int i = b.at; i < b.at + b.n; i++) {
        const InstV &v = iv[(size_t)i];
        uint32_t w[13];
        memcpy(w, v.m, 48);
        memcpy(w + 12, &v.def, 4);
        for (uint32_t x : w) h = (h ^ x) * 1099511628211ull;
        const vec4 &s = sph[(size_t)v.was];
        add({s.x, s.y, s.z}, s.w);
      }
    }
    if (dyn.n)
      for (const Chunk &c : dyn.ch)
        if (!cu.out(c.c, c.h)) h = ((h ^ (c.look && (indoor || c.fam != FM_CUT) ? c.look : (size_t)pictures)) * 1099511628211ull ^ (size_t)c.n[0]) * 1099511628211ull, add(c.c, len(c.h));
    for (int k = 0; k < 2; k++) {
      rect[k] = std::max(0, (int)floorf((lo[k] * .5f + .5f) * side) - 2);
      rect[k + 2] = std::min(side, (int)ceilf((hi[k] * .5f + .5f) * side) + 2);
      if (rect[k + 2] <= rect[k]) rect[0] = rect[1] = rect[2] = rect[3] = 0;
    }
    return h;
  }
  // Most instances are furniture that never moves. Sorts those in the light of a lamp: held are in the store, rest have not moved since the last picture and could be, the others stay in q.in.
  // Returns whether all that is in the store still stands there, in no less detail than wanted now.
  bool lampRest(LampShadows::Cast &q, LampShadows::Slot &s, std::vector<Batch> &held, std::vector<Batch> &rest, std::vector<LampShadows::Stay> &keys) const {
    static std::vector<Batch> top;
    top.clear(), held.clear(), rest.clear(), keys.clear();
    for (auto &k : s.stay) k.there = false;
    auto put = [](std::vector<Batch> &to, const Batch &b, int i) {
      if (!to.empty() && to.back().m == b.m && to.back().lod == b.lod && to.back().at + to.back().n == i) {
        to.back().n++;
        return;
      }
      to.push_back(b);
      to.back().at = i, to.back().n = 1;
    };
    const bool known = !multi && instWas.size() == insts.size();
    for (const Batch &b : q.in) {
      bool still_ = known && b.m->made <= lampMade[(pictures + (b.m->live ? 8 : 31)) & 31];  // not a body that is bent anew every few pictures
      for (const Chunk &c : b.m->ch) still_ &= indoor || c.fam != FM_CUT;  // nor leaves in the wind
      for (int i = b.at; i < b.at + b.n; i++) {
        const InstV &v = iv[(size_t)i];
        const size_t w = (size_t)v.was;
        if (!still_ || v.def > 0 || sph[w].w < .25f || memcmp(&insts[w].x, &instWas[w], sizeof(mat4))) {
          put(top, b, i);
          continue;
        }
        size_t h = ((1469598103934665603ull ^ (size_t)b.m) * 1099511628211ull ^ b.m->made) * 1099511628211ull;
        uint32_t x[12];
        memcpy(x, v.m, 48);
        for (uint32_t k : x) h = (h ^ k) * 1099511628211ull;
        auto at = std::lower_bound(s.stay.begin(), s.stay.end(), h, [](const LampShadows::Stay &a, size_t k) { return a.key < k; });
        const bool in = at != s.stay.end() && at->key == h && b.lod >= at->lod;
        if (in) at->there = true;
        put(in ? held : rest, b, i);
        keys.push_back({h, b.lod, true});
      }
    }
    q.in.swap(top);
    return std::all_of(s.stay.begin(), s.stay.end(), [](const LampShadows::Stay &k) { return k.there; });
  }
  uint32_t lampMade[32] = {};  // the last mesh that was made by each of the last pictures
  // The depth of what stands (walls) or moves in the light of a lamp, things come with whichever is last. Detail that is finer than the points of the map is left out.
  void lampCast(const LampShadows::Cast &q, const Cull &cu, bool walls, bool moving, const std::vector<Batch> &things, float fine = .02f) {
    static std::vector<const GpuMesh *> dy;
    dy.assign(1, &dyn);
    for (int k = 0; k < 2; k++) {
      if (!(k ? moving : walls)) continue;
      see(cu, k ? dy : statics, q.p, k ? 0 : 3 * q.wide / lampSh.side, k ? 0 : fine);
      for (int cut = 0; cut < 2; cut++) {
        Prog &p = cut ? depthCut : depth;
        p.use();
        p.m("uVP", q.M);
        p.f("uGust", gTime);
        for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_DEEP, (int)FM_CUT})
          if ((f == FM_CUT) == (cut == 1)) {
            if (f == FM_RICH || f == FM_DEEP) continue;  // together with the first
            const int last = f == FM_BASE ? (int)FM_DEEP : f;
            solidSides(f, false);
            play(f, last);
            if (k == moving) play(things, f, last);
          }
      }
    }
    glDisable(GL_CULL_FACE);
  }
  void lampDraw() {
    LampShadows &S = lampSh;
    lampMade[pictures & 31] = GpuMesh::serial;
    if (!S.side) {
      S.side = software ? 512 : 1024;
      for (int k = 0; k < 2; k++) {
        GLuint &t = k ? S.keep : S.tex, *fb = k ? S.keepFb : S.fb;
        glGenTextures(1, &t);
        tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, t);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, S.side, S.side, LampShadows::N, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        const GLenum f = k ? GL_NEAREST : GL_LINEAR;
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (!k) {
          glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
          glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        }
        glGenFramebuffers(LampShadows::N, fb);
        for (int i = 0; i < LampShadows::N; i++) {
          glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
          glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
          glDrawBuffer(GL_NONE);
          glReadBuffer(GL_NONE);
          glClear(GL_DEPTH_BUFFER_BIT);
        }
      }
    }
    if (S.cast.empty()) {
      tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, S.tex);
      return;
    }
    tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, 0);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.4f, 2.f);
    glDisable(GL_DEPTH_CLAMP);
    glViewport(0, 0, S.side, S.side);
    static std::vector<Batch> held, rest;
    static std::vector<LampShadows::Stay> keys;
    bool anew = false;  // the store of one lamp a picture is made anew, the others wait their turn, but only once: a fresh hole in a wall lies in the shadow of what was there
    for (auto &q : S.cast) {
      auto &s = S.slot[q.layer];
      if (q.how == LampShadows::OLD) continue;
      const Cull cu = Cull(q.M, true).ends(q.M);
      if (q.how == LampShadows::WHOLE) {
        glBindFramebuffer(GL_FRAMEBUFFER, S.fb[q.layer]);
        glClear(GL_DEPTH_BUFFER_BIT);
        lampCast(q, cu, true, true, q.in, indoor ? .02f : .06f);
        s.seen = 0;
        continue;
      }
      size_t sum = 1;  // changes when anything does that this lamp shines on
      for (const GpuMesh *m : statics)
        if (m->n && !cu.out(m->c, m->h)) sum = sum * 31 + m->made;
      if (q.fresh || !s.seen) s.stay.clear(), s.calm = 0;
      const bool holds = lampRest(q, s, held, rest, keys);
      s.rested = rest.empty() ? 0 : s.rested + 1;
      const bool store = q.fresh || !s.seen || !holds || (s.seen != sum && (!anew || ++s.late > 1)) || (s.rested > 20 && pictures > s.calm && !anew);
      if (store) {
        if (!holds) s.calm = pictures + (pictures < s.calm + 20 ? 90 : 0);  // things come and go here all the time: only the walls then, for a while
        if (pictures < s.calm) keys.clear();
        for (auto *more : {&held, &rest})
          if (pictures < s.calm) q.in.insert(q.in.end(), more->begin(), more->end()), more->clear();
        held.insert(held.end(), rest.begin(), rest.end());
        std::sort(keys.begin(), keys.end(), [](const LampShadows::Stay &a, const LampShadows::Stay &b) { return a.key < b.key; });
        s.stay = keys;
        s.rested = s.late = 0;
      } else
        q.in.insert(q.in.end(), rest.begin(), rest.end());
      int rect[4], all[4] = {0, 0, S.side, S.side};
      const size_t moved = lampStir(q, cu, S.side, rect);
      if (!store && moved == s.moved) continue;
      if (store) {
        anew |= !q.fresh;
        s.seen = sum;
        glBindFramebuffer(GL_FRAMEBUFFER, S.keepFb[q.layer]);
        glClear(GL_DEPTH_BUFFER_BIT);
        lampCast(q, cu, true, false, held);
      } else {  // only what moved then or moves now
        const bool was = s.rect[2] > s.rect[0], is = rect[2] > rect[0];
        for (int k = 0; k < 4; k++) all[k] = !is ? s.rect[k] : !was ? rect[k] : k < 2 ? std::min(rect[k], s.rect[k]) : std::max(rect[k], s.rect[k]);
      }
      s.moved = moved;
      memcpy(s.rect, rect, sizeof rect);
      glBindFramebuffer(GL_READ_FRAMEBUFFER, S.keepFb[q.layer]);
      glBindFramebuffer(GL_DRAW_FRAMEBUFFER, S.fb[q.layer]);
      if (all[2] > all[0]) glBlitFramebuffer(all[0], all[1], all[2], all[3], all[0], all[1], all[2], all[3], GL_DEPTH_BUFFER_BIT, GL_NEAREST);
      glBindFramebuffer(GL_FRAMEBUFFER, S.fb[q.layer]);
      if (rect[2] > rect[0]) lampCast(q, cu, false, true, q.in);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, S.tex);
  }

  // ---- profiling, and the resolution the main loop should use ----------------
  GLuint tq[4] = {};
  int tqAt = 0;
  bool tqOn[4] = {};
  float gpuMs = 0;
  float budget = 13.5f;
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  bool timing = false;
  std::chrono::steady_clock::time_point began;
  float news = 0;       // milliseconds that pace() has not seen yet
  bool listened = false;
  // Reads what the graphics needed some pictures ago. A driver that works on a thread of its own has to catch up before it can answer, so the window asks between
  // two pictures, when it has nothing left to do.
  void listen() {
    listened = true;
    if (!tqOn[tqAt]) return;
    GLint ok = 0;
    glGetQueryObjectiv(tq[tqAt], GL_QUERY_RESULT_AVAILABLE, &ok);
    if (!ok) return;  // a busy GPU must never stall the CPU for a measurement
    GLuint64 ns = 0;
    glGetQueryObjectui64v(tq[tqAt], GL_QUERY_RESULT, &ns);
    news = std::min(ns * 1e-6f, 400.f);
    if (news > .05f) gpuMs = gpuMs == 0 ? news : lerpM(gpuMs, news, .1f);
    tqOn[tqAt] = false;
  }
  void clockStart() {
    const auto t = std::chrono::steady_clock::now();
    const float gap = std::chrono::duration<float, std::milli>(t - began).count();
    began = t;
    timing = false;
    if (!tq[0]) glGenQueries(4, tq);
    if (!listened) listen();
    listened = false;
    const bool full = tqOn[tqAt];
    pace(gap, news);
    news = 0;
    if (full) return;
    glBeginQuery(GL_TIME_ELAPSED, tq[tqAt]);
    timing = true;
  }
  void clockStop() {
    if (!timing) return;
    glEndQuery(GL_TIME_ELAPSED);
    tqOn[tqAt] = true;
    tqAt = (tqAt + 1) & 3;
  }
  bool lite = false;  // PERFORMANCE, and the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of the sun, no reflections of the
                      // screen on dry ground
  enum Quality { ADAPTIVE, NATIVE, PERFORMANCE };
  int quality = ADAPTIVE, applied = -1;
  bool software = false;
  bool sorts = false;  // Apple's own chips leave out hidden pixels by themselves
  void capabilities() {
    const char *gpu = (const char *)glGetString(GL_RENDERER);
    software = gpu && (strstr(gpu, "llvmpipe") || strstr(gpu, "softpipe") || strstr(gpu, "Software Rasterizer") || strstr(gpu, "SWR"));
    sorts = gpu && strstr(gpu, "Apple");
    if (software && quality != NATIVE) SM = 1024;
    fprintf(stderr, "OpenGL %s on %s%s\n", glGetString(GL_VERSION), gpu ? gpu : "unknown renderer", software ? " (software)" : "");
  }
  // The HUD always uses the drawable's native dimensions. Adapt just the
  // 3D picture, with a ceiling on the pixel count for ultrawide displays.
  int fullW = 0, fullH = 0;
  float fit = 1;
  float sceneScale(int w, int h) {
    if (applied != quality) {
      applied = quality;
      measureAnew();
      gpuMs = 0;
      rung = 0;
      patience = 2000;
      sinceUp = 1e9f;
      thrift = 0;
      strain = ease = 0;
      wary = 4000;
      poor = false;
      lite = quality == PERFORMANCE || (software && quality != NATIVE);
    }
    const float pixels = software ? 960 * 540 : quality == PERFORMANCE ? 1280 * 720 : 2560 * 1440;
    fullW = w;
    fullH = h;
    fit = quality == NATIVE ? 1.f : std::min(1.f, sqrtf(pixels / (w * (float)h)));
    scale = quality == NATIVE ? 1.f : software ? .58f : rungAt(rung);
    return scale * fit;
  }
  // Down goes the size when pictures come late and it is the graphics that hold them up, and then at once as far as it takes: a blast is over in a second. The
  // milliseconds alone do not tell. A chip with little to do slows its clock until it seems busy, and each step down would only make it slower still. Up again
  // after a second without trouble if there is room by the numbers, and otherwise after a few, to see: each time that fails it waits twice as long.
  // A screen that makes a late picture wait for its next beat hides who was late: then it is the graphics if they need more than a beat and the processor does not.
  float beat = 1000 / 60.f;  // milliseconds from one picture to the next when all is well
  float own = 0;             // what the processor needed for the last one
  int rung = 0, samples = 0;
  float recent[3] = {}, lag = 0, every = 1000 / 60.f, calm = 0, stuck = 0, patience = 2000, sinceUp = 1e9f;
  void measureAnew() {
    samples = 0;
    calm = stuck = 0;
    for (bool &q : tqOn) q = false;  // what is still on its way was measured at the old size
  }
  static float share(int r) { return .4f + .6f * rungAt(r) * rungAt(r); }  // of the full cost: shadows and the like do not care about the size
  // A smaller picture is of no use when it is the processor that is late: it gets less to do instead. thrift 1: people and cars that are not close are drawn as
  // coarsely as those farther away, 2: also without what lite leaves out. After a while with room to spare the full picture is tried again, each time later.
  int thrift = 0;
  bool poor = false;  // lite for the sake of the graphics
  float mine = 0, strain = 0, ease = 0, eased = 1e9f, wary = 4000;
  float coarse() const { return thrift || quality == PERFORMANCE ? 1.6f : 1.f; }
  bool relieve(float gap) {
    mine += (std::min(own, 100.f) - mine) * .1f;
    eased += gap;
    strain = lag > beat * .3f && mine > beat * .92f ? strain + gap : std::max(0.f, strain - gap * .5f);
    if (strain > 1500 && thrift < 2) {
      if (eased < 10000) wary = std::min(wary * 2, 120000.f);
      thrift++;
      strain = ease = 0;
    } else if (thrift && (ease = mine < beat * .62f ? ease + gap : 0) > wary) {
      thrift--;
      ease = eased = 0;
    } else
      return false;
    lite = poor || thrift > 1;
    measureAnew();
    return true;
  }
  // gap: since the last picture. ms: what the graphics needed for one a little while ago, 0 when there is no news.
  void pace(float gap, float ms) {
    if (dozing || quality != ADAPTIVE || software) {
      samples = 0;
      calm = stuck = lag = 0;
      return;
    }
    gap = clampf(gap, 0, 100);
    every += (gap - every) * .2f;
    lag = clampf(lag * .92f + gap - beat, 0, beat * .6f);
    sinceUp += gap;
    if (ms > .05f) recent[samples++ % 3] = ms;
    const float cost = std::max(std::min(recent[0], recent[1]), std::min(std::max(recent[0], recent[1]), recent[2]));  // the middle one: a hiccup counts for nothing
    if (samples < 3) return;
    if (relieve(gap)) return;
    if (cost > budget && lag > beat * .3f && (cost > std::max(every, gap) * .85f || (cost > beat * .97f && own < beat * (thrift > 1 ? .95f : .8f)))) {
      calm = 0;
      if (rung < RUNGS - 1) {
        int r = rung + 1;
        while (r < RUNGS - 1 && cost * share(r) / share(rung) > budget * .95f) r++;
        if (sinceUp < 4000) patience = std::min(patience * 2, 60000.f);
        rung = r;
        measureAnew();
      } else if (!lite && cost > budget * 1.15f && (stuck += gap) > 1000) {
        lite = poor = true;
        measureAnew();
      }
      return;
    }
    stuck = 0;
    calm += gap;
    if (rung == 0 && !poor) {
      if (sinceUp > 20000) patience = 2000;
      return;
    }
    const float next = poor ? cost * 1.5f : cost * share(rung - 1) / share(rung);
    if (calm < (next < budget * .9f ? 1000 : patience)) return;
    if (poor) {
      poor = false;
      lite = thrift > 1;
    } else
      rung--;
    sinceUp = 0;
    measureAnew();
  }

  void render(const View &v, vec3 focus, GLuint outFb, int outW, int outH) {
    clockStart();
    const Camera cam = camera(v);
    const mat4 &Vm = cam.Vm;
    const vec3 fwd = cam.fwd, upv = cam.upv;
    outputs(outW, outH);
    pictures++;
    // Every picture looks through another part of the pixel. A jump of the camera or the clock starts the smoothing over.
    const float passed = gTime - lastT;
    const bool jump = len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f, 
               fresh = multi || !pastOk || jump || v.shot != shotWas || passed > .2f || len(v.eye - lastEye) > 1.5f + 110 * clampf(passed, 0, .05f) || dot(fwd, was.fwd) < .3f || fabsf(v.fov - fovWas) > .25f * fovWas;
    vec2 jit{0, 0};
    if (!multi) {
      const int turn = pictures % (W < past_[0].w * .8f ? 32 : 16) + 1;
      auto halton = [](int i, int b) {
        float f = 1, r = 0;
        for (; i > 0; i /= b) r += (f /= b) * (i % b);
        return r;
      };
      jit = {(halton(turn, 2) - .5f) / W, (halton(turn, 3) - .5f) / H};
    }
    mat4 P = cam.P;
    P.m[8] -= jit.x * 2;
    P.m[9] -= jit.y * 2;
    const mat4 VP = P * Vm, &still_ = cam.VP;  // still_: without the shift
    const float turn64 = multi ? -1.f : (float)(pictures & 63);
    environment();
    lampLights(v.eye);
    airLights(v.eye, fwd);
    gridLights(v.eye);
    lights.clear();
    iv.clear();
    sortInsts();
    if (!multi) recall(fresh);
    // which shadow maps need work: the sun moves in steps of a thirtieth of a degree, the big maps take turns
    static const float R[CASC] = {12.5f, 48, 175, 760}, SNAP[CASC] = {0, 8, 24, 110};
    static const int WAIT[CASC] = {0, 0, 14, 45};
    static const int LATE[CASC] = {0, 3, 30, 60};
    vec3 ls = norm(vec3{sun.x, std::max(sun.y, .055f), sun.z});
    if (len(ls - shSun) > .0005f) shSun = ls;
    const bool lit = sunCol.y > .002f;
    bool redo[CASC] = {};
    int budget = 1;  // one of them in a picture, as long as the others can wait
    for (int c = 0; c < CASC; c++) {
      Casc &k = cs[c];
      float g = SNAP[c];
      vec3 a = v.eye + flat(fwd) * (c == 1 ? 16.f : c == 2 ? 40.f : 0.f);
      if (c) a = {floorf(a.x / g + .5f) * g, c == 1 ? floorf(a.y / 6) * 6 : 0.f, floorf(a.z / g + .5f) * g};
      k.age++;
      if (lit && k.ver != statVer && k.ver != -1 && standsOn(k.M) == k.still) k.ver = statVer;  // something has changed, but somewhere else
      bool moved = len(a - k.at) > .01f, far = len(a - k.at) > R[c] * .4f;
      if (c) {
        redo[c] = lit && (far || ((moved || k.ver != statVer || (c < 3 && k.rest != restVer) || len(k.sun - shSun) > 1e-6f) && k.age > WAIT[c]));
        if (redo[c] && !far && budget <= 0 && k.late++ < LATE[c]) redo[c] = false;
      } else {
        const vec3 o = xform(k.M, focus), go = focus - focusWas;
        redo[c] = lit && (std::max(fabsf(o.x), fabsf(o.y)) > LOOSE || k.ver != statVer || k.rest != restVer || len(k.sun - shSun) > 1e-6f);
        a = focus + go * std::min(R[0] * LOOSE * .85f / std::max(len(go), 1e-3f), 12.f);  // ahead of a player who runs or drives, so that it lasts longer
        focusWas = focus;
      }
      if (redo[c]) {
        k.at = a;
        k.sun = shSun;
        k.ver = statVer;
        k.rest = restVer;
        k.age = k.late = 0;
        k.M = sunView(a, shSun, R[c]);
        k.still = standsOn(k.M);
        budget--;
      }
      fr.sh[c] = k.M;
    }
    const vec3 mid0 = lit ? xform(cs[0].M, focus) : vec3{0, 0, 0};  // where the player stands on cascade 0: that is the middle of the part that is asked
    const bool raining = gEnv.rain > .02f || gEnv.wet > .02f;
    vec3 ra{floorf(v.eye.x / 10) * 10, 0, floorf(v.eye.z / 10) * 10};
    fr.rainM = mOrtho(-45, 45, -45, 45, 1, 460) * mLook(ra + vec3{0, 420, 0}, ra, {0, 0, -1});
    fr.rainP = {fr.envA.x * smooth(.2f, .45f, v.vhs) * .9f, 0, mid0.x * .5f, mid0.y * .5f};
    const float plane = mirrorPlane(v.eye, fwd);
    mat4 M;
    M.m[5] = -1;
    M.m[13] = 2 * plane;
    mat4 RVP = P * Vm * M;
    vec3 rcam{v.eye.x, 2 * plane - v.eye.y, v.eye.z};
    const float px = fineness(v), crude = lite ? 6.f : 3.f;
    auto TX = [this, crude](int c) { return R[c] / SM * crude; };
    const Cull view(still_, true);
    if (wallsStarted) {
      wallsStarted = false;
      gTeam.wait(walls.left);
      ahead.good = walls.px == px;
    } else {
      ahead.good = false;
      choose(view, still_, v.eye);
      hang(0, 1);
    }
    int rc[4];
    static std::vector<Patch> patches;
    static std::vector<Cull> slits;
    const bool mirror = !lite && !indoor && mirrorRect(VP, v.eye, plane, rc, &veil, &patches);
    slits.clear();
    if (mirror && patches.size() > 1)
      for (auto &q : patches) slits.emplace_back(within(RVP, q.r), true);
    Cull inPuddles(mirror ? within(RVP, rc) : RVP, true);
    if (!slits.empty()) inPuddles.some = &slits;
    std::vector<Batch> inMain = pick(view, v.eye, px, 0, 1e9f, &veil, 0), inMirror, inSh[3], inRest[3], inThin[3];
    bool any = false;
    for (auto &q : insts) any |= q.thin > 0;
    if (any)
      for (int k = 0; k < 3; k++) inThin[k] = pick(view, v.eye, px, 0, 1e9f, nullptr, k + 1);
    if (!multi) {  // only the main view asks where things were
      wv.resize(iv.size());
      for (size_t i = 0; i < iv.size(); i++) {
        const float *x = instWas[(size_t)iv[i].was].m;
        for (int r = 0; r < 3; r++)
          for (int k = 0; k < 4; k++) wv[i].m[r * 4 + k] = x[k * 4 + r];
      }
    }
    const float rpx = px * 5;  // the mirrored scene is half as large and never quite still
    if (mirror) inMirror = pick(inPuddles, rcam, rpx, 0, 130);
    const bool skipFar = lit && !redo[2] && (farTurn = !farTurn);
    Print fresh_[3];  // what will be drawn into the maps of the sun this time
    Shade shades[3];
    if (lit)
      for (int c = 0; c < (skipFar ? 2 : 3); c++) {
        Shade &sh = shades[c] = {&view, mirror ? &inPuddles : nullptr, cs[c].sun, c == 2 ? &fr.sh[1] : nullptr, &fr.sh[c], &fresh_[c]};  // the second map holds all: the beams in the air start with that one
        inSh[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c), 1e9f, nullptr, -1, SUN0 << c, &sh);
      }
    if (standing && (redo[0] || redo[1] || redo[2])) {
      auto swap = [&] {  // the queue of what moves makes room for that of what stands, and comes back
        static std::vector<Inst> q;
        static std::vector<vec4> s;
        static std::vector<float> b[4];
        static std::vector<uint8_t> e;
        insts.swap(q), sph.swap(s), ballX.swap(b[0]), ballY.swap(b[1]), ballZ.swap(b[2]), ballR.swap(b[3]), seen_.swap(e);
      };
      swap();
      insts.clear();
      std::vector<Cull> maps;
      for (int c = 0; c < 3; c++)
        if (redo[c]) maps.emplace_back(fr.sh[c], false);
      standing(v.eye, maps.data(), (int)maps.size());
      sortInsts();
      for (int c = 0; c < 3; c++)
        if (redo[c]) inRest[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c), 1e9f, nullptr, -1, SUN0 << c);
      swap();
    }
    lampPlan(v.eye);
    probePlan(v.eye);
    glBindBuffer(GL_ARRAY_BUFFER, ivb);
    if (!iv.empty()) glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(InstV), iv.data(), GL_STREAM_DRAW);
    if (!multi && !iv.empty()) {  // a row for every instance, though only those of the main view are read
      if (!wvb) glGenBuffers(1, &wvb);
      glBindBuffer(GL_ARRAY_BUFFER, wvb);
      glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(WasV), nullptr, GL_STREAM_DRAW);
      if (!wv.empty()) glBufferSubData(GL_ARRAY_BUFFER, 0, wv.size() * sizeof(WasV), wv.data());
    }
    orders.clear();
    laid.clear();
    sent = 0;
    tex(TU_DEF, GL_TEXTURE_2D, defTex);
    if (defN) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LN + 1, defN, GL_RGBA, GL_FLOAT, defs.data());
    defN = 0;
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof fr, &fr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
    tex(TU_NOISE, GL_TEXTURE_2D, noise);
    tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, atlas);
    tex(TU_WEAR, GL_TEXTURE_2D, wear);
    tex(TU_WAVE, GL_TEXTURE_2D, wave);
    tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, leaf);
    tex(TU_WORDS, GL_TEXTURE_2D, words);
    tex(TU_LDAT, GL_TEXTURE_2D, lDat);
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    tex(TU_REFL, GL_TEXTURE_2D, noise);
    tex(TU_GRAIN, GL_TEXTURE_2D_ARRAY, grain);
    tex(TU_ENV, GL_TEXTURE_CUBE_MAP, probe.env);
    tex(TU_IRR, GL_TEXTURE_CUBE_MAP, probe.irr);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.6f, 2.f);
    glEnable(GL_DEPTH_CLAMP);
    glViewport(0, 0, SM, SM);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
    for (int c = 0; c < CASC; c++)
      if (redo[c]) {
        glBindFramebuffer(GL_FRAMEBUFFER, c < 3 ? keepFb[c] : smFb[c]);
        glClear(GL_DEPTH_BUFFER_BIT);
        if (!c) findLeaves(fr.sh[c]);
        cast(fr.sh[c], Cast(c ? SOLID | LEAVES : SOLID), c < 3 ? &inRest[c] : nullptr, TX(c));
      }
    settle(fresh);  // as late as possible: the helpers may still be at it
    if (lit)
      for (int c = 0; c < (skipFar ? 2 : 3); c++) {  // what moves more than fifty metres away may do so every other picture
        const mat4 &M_ = fr.sh[c];
        glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
        again(c, printed[c], redo[c]);
        if (!c) fresh_[c].add(leaves.print);
        cast(M_, MOVING, &inSh[c], 0, &shades[c]);
        printed[c] = fresh_[c];
      }
    size_t roofs = 1;  // another number when what stands under this patch of sky changes
    if (raining) {
      const Cull patch(fr.rainM, false);
      for (const GpuMesh *m : statics)
        if (m->n && !patch.out(m->c, m->h)) roofs = roofs * 31 + m->made;
    }
    if (raining && (len(ra - roofAt) > .1f || roofVer != roofs)) {
      roofAt = ra;
      roofVer = roofs;
      glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
      glViewport(0, 0, 512, 512);
      glClear(GL_DEPTH_BUFFER_BIT);
      cast(fr.rainM, true, nullptr, .6f);
    }  // what shelters the ground from the rain
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_DEPTH_CLAMP);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, smTex);
    tex(TU_E, GL_TEXTURE_2D, roofTex);
    lampDraw();
    probeDraw();

    gTeam.wait(partsLeft);
    if (!parts.empty()) {
      glBindBuffer(GL_ARRAY_BUFFER, partVb);
      glBufferData(GL_ARRAY_BUFFER, parts.size() * sizeof(PartV), parts.data(), GL_STREAM_DRAW);
    }
    auto drawParts = [&](const mat4 &vp, vec3 cam, float w, float h) {
      if (parts.empty()) return;
      common(part, cam, w, h);
      part.m("uVP", vp);
      part.f("uSoft", cam.y == v.eye.y ? 1.f : 0.f);
      glBindVertexArray(partVao);
      glDrawArrays(GL_TRIANGLES, 0, (GLsizei)parts.size());
    };
    auto drawSky = [&](const mat4 &vp, vec3 cam, float w, float h) {
      common(sky, cam, w, h);
      sky.m("uIVP", mInv(vp));
      glBindVertexArray(emptyVao);
      glDepthMask(GL_FALSE);
      glDrawArrays(GL_TRIANGLES, 0, 3);
      glDepthMask(GL_TRUE);
    };
    const mat4 VPw = fresh ? still_ : was.VP;
    auto motion = [&](Prog &p) {
      p.m("uVPw", VPw);
      p.f("uGustW", fresh ? gTime : lastT);
      p.v3("uJit", {jit.x, jit.y, multi ? 0.f : turn64 + 1});
    };
    auto opaque = [&](Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b) {
      static const int fam[] = {FM_BASE, FM_WALL, FM_RICH, FM_DEEP, FM_GROUND, FM_CUT};
      for (int f : fam) {
        if (f == FM_CUT) {
          glEnable(GL_BLEND);
          glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO);
          if (pr == scene && multi) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        }
        Prog &p = pr[f];
        common(p, cam, w, h);
        p.m("uVP", vp);
        p.f("uPlane", mirror ? plane : -10000.f);
        p.f("uGust", gTime);
        if (pr == scene) motion(p);
        if (pr == scene && f == FM_BASE) reflection.bind(p);
        solidSides(f, pr == low);
        play(f);
        play(b, f);
      }
      glDisable(GL_CULL_FACE);
      glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      glDisable(GL_BLEND);
    };
    static std::vector<const GpuMesh *> all;
    solids(all);
    all.push_back(&dyn);
    vec3 carEye;
    const bool shiny = !lite && !statics.empty() && carInView(v.eye, fwd, carEye);
    if (shiny && reflection.rests(carEye, glow)) {
    } else if (shiny && reflection.start(carEye)) {
      const mat4 cv = reflection.view();
      see(Cull(cv, true), statics, carEye, .019f, .22f, 240);
      const float size = (float)CarReflection::side;
      for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND}) {
        Prog &p = low[f];
        common(p, carEye, size, size);
        p.m("uVP", cv);
        p.f("uPlane", -10000);
        p.f("uGust", gTime);
        solidSides(f, false);
        play(f);
      }
      glDisable(GL_CULL_FACE);
      drawSky(cv, carEye, size, size);
      reflection.finish();
    } else {
      reflection.reset();
    }
    if (mirror) {  // mirrored scene for the puddles; only the part of the screen that shows them is worth drawing
      full(refl);
      glEnable(GL_SCISSOR_TEST);
      glScissor(rc[0], rc[1], rc[2], rc[3]);
      glClearColor(0, 0, 0, 0);
      glClearDepth(0);  // nothing is as near as that: only where there is water may anything be drawn
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      glClearDepth(1);
      for (auto &q : patches) {
        glScissor(q.r[0], q.r[1], q.r[2], q.r[3]);
        glClear(GL_DEPTH_BUFFER_BIT);
      }
      glScissor(rc[0], rc[1], rc[2], rc[3]);
      glEnable(GL_CLIP_DISTANCE0);
      see(inPuddles, all, rcam, rpx, 0, 260);
      float w = (float)refl.w, h = (float)refl.h;
      opaque(low, RVP, rcam, w, h, inMirror);
      glDisable(GL_CLIP_DISTANCE0);
      drawSky(RVP, rcam, w, h);
      glEnable(GL_BLEND);
      glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      glDepthMask(GL_FALSE);
      drawParts(RVP, rcam, w, h);
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
      glDisable(GL_SCISSOR_TEST);
      tex(TU_REFL, GL_TEXTURE_2D, refl.tex);
    }
    // main view
    const float fw = (float)W, fh = (float)H;
    const GLuint into = multi ? msFb : gb.fb;
    glBindFramebuffer(GL_FRAMEBUFFER, into);
    glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 0);
    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    auto tri = [] { glDrawArrays(GL_TRIANGLES, 0, 3); };
    auto sheets = [&](bool on) {  // whether motion and the sheet of normals are written along with the colour
      if (!multi)
        for (int k = 1; k < 3; k++) glColorMaski(k, on, on, on, on);
    };
    if (!multi) {
      static const float none[] = {9, 9, 9, 9};
      glClearBufferfv(GL_COLOR, 1, none);
      if (any || !fades.empty()) {
        for (int k = 0; k < 3; k++) glColorMaski(k, 0, 0, 0, 0);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_ALWAYS, 255, 255);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        glBindVertexArray(emptyVao);
        stipple.use();
        stipple.f("uFrame", turn64);
        for (int bit = 0; bit < 3; bit++) {
          glStencilMask(1u << bit);
          stipple.i("uBit", bit);
          tri();
        }
        glStencilMask(255);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        glDisable(GL_STENCIL_TEST);
        glEnable(GL_DEPTH_TEST);
        for (int k = 0; k < 3; k++) glColorMaski(k, 1, 1, 1, 1);
      }
    }
    // Draws with a share of the pixels, in eighths: those below it, or with rest the others.
    auto partly = [&](int share, bool rest, const std::function<void()> &draw) {
      if (rest ? share >= 8 : share <= 0) return;
      if (multi) {
        static const GLbitfield some[] = {0, 1, 9, 11, 15};
        const GLbitfield b = some[share / 2];
        glEnable(GL_SAMPLE_MASK);
        glSampleMaski(0, rest ? 15 & ~b : b);
        draw();
        glDisable(GL_SAMPLE_MASK);
        return;
      }
      glEnable(GL_STENCIL_TEST);
      glStencilFunc(share <= 0 || share >= 8 ? GL_ALWAYS : rest ? GL_LEQUAL : GL_GREATER, share, 7);
      draw();
      glDisable(GL_STENCIL_TEST);
    };
    glEnable(GL_MULTISAMPLE);
    seeMain(view, all, v.eye, px, false);
    if (!sorts) lay(VP, v.eye, multi ? 0.f : turn64 + 1, inMain);
    opaque(scene, VP, v.eye, fw, fh, inMain);
    for (auto &q : fades)
      partly((int)(q.k * 4 + .5f) * 2, q.rest, [&] {
        see(view, {q.m}, v.eye, px, 0, 1e9f, &veil);
        opaque(scene, VP, v.eye, fw, fh, {});
      });
    auto thinly = [&](const std::function<void(const std::vector<Batch> &)> &draw) {
      if (any)
        for (int k = 0; k < 3; k++)
          if (!inThin[k].empty()) partly(6 - 2 * k, false, [&] { draw(inThin[k]); });
    };
    thinly([&](const std::vector<Batch> &b) {
      see(view, {}, v.eye, px);
      opaque(scene, VP, v.eye, fw, fh, b);
    });
    sheets(false);
    drawSky(VP, v.eye, fw, fh);
    // The depth is complete. Everything that follows may read it: smoke that meets a wall, reflections, occlusion.
    if (multi) {
      glBindFramebuffer(GL_READ_FRAMEBUFFER, msFb);
      glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gb.fb);
      glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    }
    glDisable(GL_DEPTH_TEST);
    full(zT);
    linz.use();
    tex(TU_C, GL_TEXTURE_2D, gb.depth);
    linz.m("uP", P);
    tri();
    tex(TU_B, GL_TEXTURE_2D, zT.tex);
    glBindFramebuffer(GL_FRAMEBUFFER, into);
    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    seeMain(view, glassy, v.eye, px, true);
    common(scene[FM_PANE], v.eye, fw, fh);
    scene[FM_PANE].m("uVP", VP);
    motion(scene[FM_PANE]);
    reflection.bind(scene[FM_PANE]);
    play(FM_PANE);
    play(inMain, FM_PANE);
    thinly([&](const std::vector<Batch> &b) { play(b, FM_PANE); });
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    if (!multi) {
      glColorMaski(2, 0, 0, 0, 1);
      glBlendFunci(2, GL_ONE, GL_ONE);
    }
    drawParts(VP, v.eye, fw, fh);
    if (gEnv.rain > .02f && !indoor) {
      common(rainP, v.eye, fw, fh);
      rainP.m("uVP", VP);
      glBindVertexArray(emptyVao);
      glDrawArrays(GL_TRIANGLES, 0, 6 * 14000);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    sheets(true);
    if (multi) {
      glBindFramebuffer(GL_READ_FRAMEBUFFER, msFb);
      glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gb.fb);
      glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    }
    if (extra) {  // by itself, since it reads the depth and blends with two colours of its own
      glDisable(GL_DEPTH_TEST);
      if (multi) {
        full(hdr);
      } else {
        if (!overFb) glGenFramebuffers(1, &overFb);
        glBindFramebuffer(GL_FRAMEBUFFER, overFb);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdr.tex, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gb.sheet, 0);
        glViewport(0, 0, W, H);
      }
      tex(TU_C, GL_TEXTURE_2D, gb.depth);
      extra(VP, v);
    }
    // post
    vec3 sp = v.eye + sun * 100.f;
    const float *m = still_.m;
    float cw = m[3] * sp.x + m[7] * sp.y + m[11] * sp.z + m[15];
    vec3 c = xform(still_, sp);
    vec3 ss{0, 0, 0};
    if (cw > 0 && sunCol.x > .3f) ss = {c.x / cw * .5f + .5f, c.y / cw * .5f + .5f, sat(dot(fwd, sun) * 2.f - .4f) * sat(sunCol.x)};
    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(emptyVao);
    tex(TU_DEF, GL_TEXTURE_2D, gb.sheet);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    const bool river = !indoor && (v.eye.x < -150 || v.eye.x > 1500 || v.eye.y > 25);
    const float th = tanf(v.fov * .5f);
    const vec3 rt = norm(cross(fwd, upv)), rgt = rt * (th * W / H), top = cross(rt, fwd) * th, ahead = fwd - rgt * (jit.x * 2) - top * (jit.y * 2);
    auto rays = [&](Prog &p) {
      p.v3("uFwd", ahead);
      p.v3("uRight", rgt);
      p.v3("uUp", top);
      p.f("uFrame", turn64);
    };
    // Wet streets, open water, polished floors and steel mirror what is on the screen. On a dry day the sky outshines it. Below ground always: the probe alone makes
    // dark gloss close to a wall look pale.
    const bool shine = raining || indoor || (!lite && (river || fr.envA.x > .05f));
    if (shine) {
      full(halfT);
      halve.use();
      tri();
      tex(TU_E, GL_TEXTURE_2D, halfT.tex);
      glGenerateMipmap(GL_TEXTURE_2D);
      full(ssrT);
      common(ssr, v.eye, (float)ssrT.w, (float)ssrT.h);
      ssr.m("uVP", VP);
      rays(ssr);
      tri();
      full(ssrB);
      common(mellow, v.eye, (float)ssrB.w, (float)ssrB.h);
      mellow.f("uFrame", turn64);
      tex(TU_D, GL_TEXTURE_2D, ssrT.tex);
      tri();
    }
    const float shaft = !lite && !indoor && sunCol.y > .25f ? .00045f : 0.f;
    const bool hazy = (!lite || indoor) && (!air_.empty() || shaft > 0);
    if (hazy) {
      full(airT);
      common(air, v.eye, (float)airT.w, (float)airT.h);
      rays(air);
      if (!air_.empty()) glUniform4fv(air.u("uL"), (GLsizei)air_.size(), &air_[0].x);
      air.i("uN", (int)air_.size() / 3);
      air.f("uDens", indoor ? .0085f : .010f + .018f * fr.envA.z + .10f * sat(gEnv.fog));
      air.f("uDust", indoor ? .85f : .25f);
      air.f("uShaft", shaft);
      tri();
    }
    full(aoT);
    common(ao, v.eye, (float)aoT.w, (float)aoT.h);
    ao.m("uP", P);
    ao.m("uVP", VP);
    ao.f("uTouch", lite || multi ? 0.f : 1.f);
    rays(ao);
    tri();
    full(aoB);
    common(blur, v.eye, (float)aoT.w, (float)aoT.h);
    tex(TU_A, GL_TEXTURE_2D, aoT.tex);
    blur.v3("uSunS", ss);
    tri();
    full(compT);
    common(comp, v.eye, fw, fh);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    tex(TU_D, GL_TEXTURE_2D, ssrB.tex);
    tex(TU_E, GL_TEXTURE_2D, aoB.tex);
    tex(TU_REFL, GL_TEXTURE_2D, airT.tex);
    comp.v3("uOn", {shine ? 1.f : 0.f, hazy ? 1.f : 0.f, multi ? 0.f : 1.f});
    comp.f("uFrame", turn64);
    tri();
    tex(TU_A, GL_TEXTURE_2D, compT.tex);
    GLuint shown = compT.tex;
    float shut = 0;  // how long the shutter is open, for the last pass to blur what moves
    if (!multi) {
      // From this picture's screen to the last one's, by way of the eye, so that no large coordinate takes part.
      mat4 turnNow = cam.Vm, turnWas = fresh ? cam.Vm : was.Vm, back;
      for (mat4 *q : {&turnNow, &turnWas}) q->m[12] = q->m[13] = q->m[14] = 0;
      for (int a = 0; a < 3; a++)
        for (int b = 0; b < 3; b++) back.m[a * 4 + b] = turnNow.m[b * 4 + a];
      const mat4 re = (fresh ? cam.P : was.P) * turnWas * mTrans(fresh ? vec3{0, 0, 0} : v.eye - lastEye) * back * mInv(cam.P);
      Target &now = past_[pastAt ^= 1], &then = past_[pastAt ^ 1];
      auto moved = [&](Prog &p, Target &t) {
        common(p, v.eye, (float)t.w, (float)t.h);
        p.m("uRe", re);
        p.v3("uJit", {jit.x, jit.y, 1});
        p.v2("uLin", P.m[10], P.m[14]);
        p.f("uShut", shut);
        p.f("uHand", indoor ? 1.f : 0.f);
        p.f("uFrame", turn64);
        p.v2("uOut", (float)now.w, (float)now.h);
      };
      tex(TU_WORDS, GL_TEXTURE_2D, gb.tex);
      tex(TU_WEAR, GL_TEXTURE_2D, then.tex);
      full(now);
      moved(taa, now);
      taa.f("uFresh", fresh ? 1.f : 0.f);
      tri();
      shown = now.tex;
      pastOk = true;
      if (!lite && streaks && !fresh && passed > .001f && passed < .07f) {
        full(tileT);
        moved(tile, tileT);
        tri();
        full(reachT);
        reach.use();
        tex(TU_A, GL_TEXTURE_2D, tileT.tex);
        tri();
        tex(TU_A, GL_TEXTURE_2D, now.tex);
        tex(TU_REFL, GL_TEXTURE_2D, reachT.tex);
        shut = std::min(.7f, .35f / 60 / passed);  // the shutter stays open for a third of a sixtieth of a second at any rate
        if (v.dof > .01f || v.vhs > .01f || outW > now.w || outH > now.h) {  // the last pass has other things to do with it, or more pixels than there are
          full(blurT);
          moved(smear, blurT);
          tri();
          shown = blurT.tex;
          shut = 0;
        }
      }
      moved(post, now);
    }
    full(eyeT);
    common(meter, v.eye, 1, 1);
    tex(TU_A, GL_TEXTURE_2D, compT.tex);
    meter.f("uSqz", multi ? 0.f : 1.f);
    meter.f("uRate", jump ? 1.f : 1 - expf(-1.4f * clampf(passed, 0, .1f)));
    meter.v2("uLim", indoor ? -.85f : -.55f, indoor ? .05f : .55f + .15f * fr.envA.x);  // below ground the dark stays dark
    if (!jump) glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    tri();
    glDisable(GL_BLEND);
    tex(TU_METER, GL_TEXTURE_2D, eyeT.tex);
    was = cam;
    fovWas = v.fov;
    shotWas = v.shot;
    lastEye = v.eye;
    lastHour = gEnv.hour;
    lastT = gTime;
    down.use();
    down.v2("uRes", 1, 1);
    for (int i = 0; i < BL && film; i++) {
      full(bloom[i]);
      tex(TU_A, GL_TEXTURE_2D, i ? bloom[i - 1].tex : shown);
      down.f("uFirst", i ? 0 : 1);
      tri();
    }
    up.use();
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    if (film) {
      full(bloom[0]);
      tex(TU_A, GL_TEXTURE_2D, bloom[1].tex);
      tex(TU_D, GL_TEXTURE_2D, bloom[2].tex);
      tex(TU_DEF, GL_TEXTURE_2D, bloom[3].tex);
      tex(TU_WEAR, GL_TEXTURE_2D, bloom[4].tex);
      tri();
    }
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, outFb);
    glViewport(0, 0, outW, outH);
    glBindVertexArray(emptyVao);
    common(post, v.eye, (float)outW, (float)outH);
    post.f("uShut", shut);
    tex(TU_A, GL_TEXTURE_2D, shown);
    tex(TU_D, GL_TEXTURE_2D, bloom[0].tex);
    post.v3("uSunS", ss);
    post.v3("uJit", {jit.x, jit.y, 0});
    post.f("uVhs", v.vhs);
    post.f("uDof", v.dof);
    post.f("uFocus", v.focus);
    post.f("uFade", v.fade);
    post.f("uSat", v.sat);
    post.f("uHeadroom", headroom);
    post.f("uNear", nearZ);
    post.f("uFar", farZ);
    post.f("uSharp", multi ? 0.f : .8f);
    static const float tone = getenv("GRIDLOCK_TONE") ? (float)atof(getenv("GRIDLOCK_TONE")) : 1.f;
    post.f("uTone", tone);
    post.f("uFilm", film ? 1.f : 0.f);
    tri();
    clockStop();
  }
  vec3 roofAt{1e9f, 0, 0};
  size_t roofVer = 0;
  Camera was;  // of the last picture
  float fovWas = 1;
  int shotWas = 0;
};
static Renderer R;

// Display-referred Rec.709, with extra range above the white of the menu.
// Both presentation APIs take their first row at the top. Only the Linux
// swapchain needs PQ and a change of primaries. Windows composes linear scRGB.
static const char *FS_DISPLAY = R"GLSL(
out vec4 o; uniform sampler2D uTex; uniform int uMode; uniform float uWhite,uPeak;
vec3 pq(vec3 nits){
  const float m1=2610./16384.,m2=2523./32.,c1=3424./4096.,c2=2413./128.,c3=2392./128.;
  vec3 p=pow(nits*.0001,vec3(m1));
  return pow((c1+c2*p)/(1.+c3*p),vec3(m2));
}
void main(){
  ivec2 at=ivec2(gl_FragCoord.xy);
  if(uMode!=0) at.y=textureSize(uTex,0).y-1-at.y;
  vec3 c=texelFetch(uTex,at,0).rgb;
  c=mix(c,vec3(0.),isnan(c));
  c=mix(c,vec3(0.),isinf(c));
  if(uMode==0){ o=vec4(clamp(c,0.,1.),1.); return; }
  vec3 nits=min(pow(max(c,vec3(0.)),vec3(2.2))*uWhite,vec3(uPeak));
  if(uMode==1){ o=vec4(nits/80.,1.); return; }
  const mat3 to2020=mat3(.62740390,.06909729,.01639144,
                         .32928304,.91954040,.08801331,
                         .04331306,.01136231,.89559525);
  o=vec4(pq(to2020*nits),1.);
}
)GLSL";

struct DisplayMap {
  Target canvas;
  Prog finish;
  bool prepare(int w, int h) {
    if (w <= 0 || h <= 0) return false;
    if (canvas.fb && w == canvas.w && h == canvas.h) return true;
    if (!finish.id) finish = makeProg("HDR output", VS_FULL, FS_DISPLAY, "", false, false, true);
    if (!finish.id) return false;
    Renderer::freeTarget(canvas);
    canvas = Renderer::makeTarget(w, h, GL_RGBA16F, false);
    const bool ready = canvas.fb && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!ready) Renderer::freeTarget(canvas);
    return ready;
  }
  void output(GLuint fb, int mode, float white, float peak) {
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(0, 0, canvas.w, canvas.h);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glBindVertexArray(R.emptyVao);
    finish.use();
    finish.i("uMode", mode);
    finish.f("uWhite", white);
    finish.f("uPeak", peak);
    Renderer::tex(TU_A, GL_TEXTURE_2D, canvas.tex);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }
  void close() {
    Renderer::freeTarget(canvas);
    if (finish.id) glDeleteProgram(finish.id);
    finish = Prog();
  }
};

