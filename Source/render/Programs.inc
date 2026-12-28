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
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER, TU_GRAIN, TU_ENV, TU_IRR, TU_LAMPSH, TU_ENAMEL };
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
                                                    {"uEnamel", TU_ENAMEL}, {"uGrain", TU_GRAIN}, {"uEnv", TU_ENV},     {"uIrr", TU_IRR},   {"uLampSh", TU_LAMPSH}, {"uSrc", TU_A}};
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
  uint32_t coat; // RGBA8 accent and paint/livery selector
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
    glEnableVertexAttribArray(15);
    glVertexAttribDivisor(15, 1);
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
    glVertexAttribPointer(15, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(InstV), (void *)(p + offsetof(InstV, coat)));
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
  bool streetEyes = false;
  bool clearLens = false;  // Close detail inserts. Preserve AA and the light grade.
};  // live: the camera behind the player. What moves in between it and keep, or the point low metres below, is drawn thin
struct Puddle {
  float x, z, r, sq;
};
struct PartV {
  float px, py, pz, s;
  uint8_t c[4];
  float qx, qy, k, pad;
};

// Halcyon runs from eight at night to five in the morning. The clock
// crosses midnight as usual for rent, trading and other calendar events.
struct Env {
  float hour = 21.3f, rain = .48f, wet = .98f, fog = .115f, rate = .5f;  // rate: game minutes per real second
  static float nightHour(float h) {
    return ((h>=20.f && h<24.f)||(h>=0.f && h<5.f))?h:21.3f;
  }
  static float later(float h,float delta) {
    // Add small ticks directly, preserving sub-minute precision at midnight.
    float x=nightHour(h)+delta;
    while(x>=24 || (x>=5 && x<20)){
      if(x>=24)x-=24;
      else x+=15;
    }
    return x;
  }
  float skyHour() const {
    // A continuous moonlit sky across both clock wraps. Avoid twilight
    // colours near 20:00 without freezing moonlight and reflections.
    float h=nightHour(hour),phase=(h<5?h+4:h-20)/9.f;
    return fmodf(24.f-2.7f*cosf(TAU*phase),24.f);
  }
  float night() const { return 1.f; }
  bool lamps() const { return night() > .25f; }
  // Solar path along the coast. Low angles reach between the towers.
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

struct BakedBounce {
  struct Patch {vec3 p,flux;};
  std::vector<Patch> patches;
  void bake(const Mesh &mesh,const std::vector<Light> &sources) {
    patches.clear();
    if(sources.empty())return;
    std::map<std::pair<int,int>,vec3> sum;
    for(size_t j=2;j<mesh.i.size();j+=3) {
      auto &a=mesh.v[mesh.i[j-2]], &b=mesh.v[mesh.i[j-1]], &c=mesh.v[mesh.i[j]];
      if(a.m[2]||a.p.y>10||a.p.y<-.3f)continue;
      vec3 e=b.p-a.p,f=c.p-a.p;
      vec3 cross_=cross(e,f);
      float area2=dot(cross_,cross_);
      if(area2<.036f)continue;
      float area=sqrtf(area2)*.5f;
      vec3 albedo=vec3{float(a.c[0]),float(a.c[1]),float(a.c[2])}*(1.f/255.f);
      int count=area>6?4:1;
      for(int k=0;k<count;k++){
        vec3 p=a.p+(e+f)*(count==1?.33333f:.167f);
        if(k==1)p+=e*.5f;
        if(k==2)p+=f*.5f;
        if(k==3)p+=(e+f)*.167f;
        if(p.y>8.f||p.y<-.05f)continue;
        vec3 energy{};
        for(const auto &light:sources) {
          vec3 d=light.p-p;
          float d2=dot(d,d), r2=light.r*light.r;
          if(d2>=r2||d2<.016f)continue;
          float cosTheta=dot(a.n,d)/sqrtf(d2);
          if(cosTheta<=0)continue;
          float att=1-d2/r2;
          energy+=light.c*(att*att*cosTheta/(1+7*d2/r2));
        }
        if(energy.x+energy.y+energy.z<.02f)continue;
        vec3 sample=p+a.n*1.25f;
        auto key=std::make_pair(int(floorf(sample.x*.5f)),int(floorf(sample.z*.5f)));
        sum[key]+=vec3{energy.x*albedo.x,energy.y*albedo.y,energy.z*albedo.z}*(std::min(area/count,6.f)*.5f);
      }
    }
    for(auto &cell:sum){
      vec3 v=cell.second;float peak=std::max(v.x,std::max(v.y,v.z));
      if(peak>.025f)patches.push_back({{cell.first.first*2.f+1,0,cell.first.second*2.f+1},v/(1.f+peak*.32f)});
    }
  }
};
// Fine peel in enamel and an independent distribution of flecks. A 2.048 m
// repeating lacquer film, 0.5 mm per texel. The gradients of the periodic
// height field (A) occupy RG, B controls local gloss and metallic flakes.
// Construct once, without an external content directory.
static GLuint enamelTile(){
  constexpr int W=4096, mask=W-1;
  std::vector<uint8_t> height(W*W), rgba(W*W*4);
  auto hash=[](unsigned x,unsigned y){
    unsigned z=x*0x85ebca6bu+y*0xc2b2ae35u;
    z^=z>>16;z*=0x7feb352du;z^=z>>15;z*=0x846ca68bu;return z^(z>>16);
  };
  auto scan=[&](int from,int to){
    for(int y=from;y<to;++y){
      auto octave=[&](int power,int weight){
        int n=1<<power,period=W/n,row=y>>power;
        float fy=(float(y&(n-1))+.5f)/n; fy=fy*fy*(3-2*fy);
        auto h=[&](int x){
          x&=period-1;
          int a=hash(x,row)&255,b=hash(x,(row+1)&(period-1))&255;
          return (a+(b-a)*fy)*weight;
        };
        float a=h(0);
        for(int i=0;i<period;i++){
          float b=h(i+1);
          for(int j=0;j<n;++j){
            float f=(j+.5f)/n;
            auto &t=height[y*W+i*n+j];
            t+=uint8_t((a+(b-a)*f*f*(3-2*f))*.125f);
          }
          a=b;
        }
      };
      octave(5,2);octave(3,4);octave(2,2);
    }
  };
  auto stripes=[&](auto &fn){
    std::thread a(fn,0,W/4),b(fn,W/4,W/2),c(fn,W/2,3*W/4);
    fn(3*W/4,W);a.join();b.join();c.join();
  };
  stripes(scan);
  auto normals=[&](int from,int to){
    for(int y=from;y<to;y++)for(int x=0;x<W;x++){
      int i=y*W+x;
      int dx=height[y*W+((x+1)&mask)]-height[y*W+((x-1)&mask)];
      int dy=height[((y+1)&mask)*W+x]-height[((y-1)&mask)*W+x];
      rgba[i*4]=uint8_t(128-dx);rgba[i*4+1]=uint8_t(128-dy);
      rgba[i*4+2]=uint8_t(hash(x+1741,y+5103));rgba[i*4+3]=height[i];
    }
  };
  stripes(normals);
  GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
  bool bc7=glHas("GL_ARB_texture_compression_bptc");
  glTexImage2D(GL_TEXTURE_2D,0,bc7?0x8e8c:GL_RGBA8,W,W,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
  GLint level=0;glGetTexLevelParameteriv(GL_TEXTURE_2D,0,GL_TEXTURE_WIDTH,&level);
  if(level!=W)glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,W,W,0,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
  glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
  mips();anisotropy(GL_TEXTURE_2D,16);
  return id;
}
