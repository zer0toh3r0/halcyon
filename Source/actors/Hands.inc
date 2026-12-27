// ---- hands ----
// Modelled like the heads, as a distance field: the bones of the palm, three joints to a finger, the ball of the thumb, tendons and knuckles, melted together
// where skin joins them. The surface is taken off once on a fine lattice. Left hand, wrist at the origin: x along the fingers, y off the back, z on the thumb side.
struct HandSculpt {
  struct Bone {
    vec3 a, b;
    float ra, rb;
    int part;
  };  // part: 0 the palm, 1..5 a finger or the thumb
  std::vector<Bone> bone;
  vec3 nail[5], nailD[5], nailN[5];
  float nailR[5];
  explicit HandSculpt(int grip) {
    for (int i = 0; i < 4; i++) {
      static const float Ln[] = {.070f, .078f, .072f, .057f}, R0[] = {.0094f, .0097f, .0092f, .0080f};
      const float z = .0300f - .0198f * i, r = R0[i];
      const vec3 knuckle{.082f - .0022f * fabsf(i - 1.f) * (i > 1 ? 2.2f : 1), .0010f - .0012f * fabsf(i - 1.2f), z};
      bone.push_back({{.004f, .0005f, z * .42f}, knuckle, .0128f, .0112f, 0});
      bone.push_back({knuckle + vec3{-.002f, .0030f, 0}, knuckle + vec3{.003f, .0026f, 0}, .0088f, .0086f, 0});
      bone.push_back({{.010f, .0066f, z * .42f}, knuckle + vec3{-.006f, .0066f, 0}, .0050f, .0046f, 0});
      // On a call the last two fingers lie across the back of the case.
      // Let the fingertips hook around it, leaving the earpiece exposed.
      const bool call = grip == 2;
      float A = call ? .16f - .05f * i : grip ? 1.0f : .22f + .06f * i;
      const float turn[] = {call ? .42f - .075f * i : grip ? 1.25f : .36f, call ? .55f : grip ? .5f : .20f}, part[] = {.46f, .29f, .25f};
      vec3 c = knuckle;
      for (int k = 0; k < 3; k++) {
        const vec3 d = norm(vec3{cosf(A), -sinf(A), (1.5f - i) * (grip ? -.02f : .055f)}), e = c + d * (Ln[i] * part[k] * (k == 0 ? 1.10f : 1));
        const float ra = r * (k == 0 ? 1.06f : k == 1 ? .98f : .92f), rb = r * (k == 0 ? .96f : k == 1 ? .91f : .80f);
        bone.push_back({c, e, ra, rb, i + 1});
        if (k == 2) {
          const vec3 n = norm(vec3{sinf(A), cosf(A), 0});
          nail[i] = lerpM(c, e, .80f) + n * (rb * 1.02f), nailD[i] = d, nailN[i] = n, nailR[i] = r * .80f;
        }
        c = e;
        if (k < 2) A += turn[k];
      }
    }
    // the ball of the thumb, the thumb, the heel of the hand
    const vec3 t0{.014f, -.007f, .017f}, d0 = grip == 2 ? norm(vec3{.70f, -.14f, .70f}) : grip ? norm(vec3{.62f, -.62f, .48f}) : norm(vec3{.74f, -.36f, .60f}), t1 = t0 + d0 * .038f, d1 = grip == 2 ? norm(vec3{.91f, -.43f, -.02f}) : grip ? norm(vec3{.74f, -.62f, -.12f}) : norm(vec3{.90f, -.28f, .34f}),
               t2 = t1 + d1 * .031f, d2 = grip == 2 ? norm(vec3{.90f, -.41f, -.24f}) : grip ? norm(vec3{.72f, -.50f, -.42f}) : norm(vec3{.97f, -.20f, .16f}), t3 = t2 + d2 * .021f;
    bone.push_back({t0, t1, .0150f, .0118f, 0});
    bone.push_back({t1, t2, .0108f, .0098f, 5});
    bone.push_back({t2, t3, .0104f, .0084f, 5});
    {
      const vec3 side = norm(cross(d2, vec3{0, 1, 0})), n = norm(cross(side, d2) + side * .55f);
      nail[4] = lerpM(t2, t3, .72f) + n * .0090f, nailD[4] = d2, nailN[4] = n, nailR[4] = .0084f;
    }
    bone.push_back({{.010f, -.0050f, -.0140f}, {.060f, -.0050f, -.0270f}, .0135f, .0108f, 0});
    bone.push_back({{.030f, -.0020f, .0060f}, {.066f, -.0010f, .0120f}, .0120f, .0120f, 0});
    bone.push_back({{.030f, -.0020f, -.0100f}, {.066f, -.0010f, -.0120f}, .0120f, .0120f, 0});
  }
  float operator()(vec3 p) const {
    // the wrist is flat
    float palm = Sculpt::ell({0, p.y, p.z}, {0, 0, 0}, {1, .0180f + .02f * std::max(0.f, -p.x - .02f), .0262f + .05f * std::max(0.f, -p.x - .02f)});
    palm = std::max(palm, p.x - .012f);
    float f[6] = {1, 1, 1, 1, 1, 1};
    for (const Bone &b : bone) {
      const float d = Sculpt::cone(p, b.a, b.b, b.ra, b.rb);
      if (b.part == 0) palm = Sculpt::join(palm, d, .012f);
      else f[b.part] = f[b.part] > .9f ? d : Sculpt::join(f[b.part], d, .0040f);
    }
    float d = 1;
    for (int k = 1; k < 5; k++) d = Sculpt::join(d, f[k], .0022f);
    d = Sculpt::join(d, palm, .0100f);
    d = Sculpt::join(d, f[5], d < .02f ? .0080f : .001f);
    return d;
  }
};
static void netHand(Mesh &o, const HandSculpt &f, vec3 lo, vec3 hi, float h) {
  const int nx = (int)((hi.x - lo.x) / h) + 2, ny = (int)((hi.y - lo.y) / h) + 2, nz = (int)((hi.z - lo.z) / h) + 2;
  std::vector<float> d(nx * ny * nz);
  std::vector<int> id(nx * ny * nz, -1);
  auto K = [&](int x, int y, int z) { return (x * ny + y) * nz + z; };
  auto at = [&](float x, float y, float z) { return lo + vec3{x, y, z} * h; };
  for (int x = 0; x < nx; x++)
    for (int y = 0; y < ny; y++)
      for (int z = 0; z < nz;) {
        const float v = f(at((float)x, (float)y, (float)z));
        const int skip = std::max(1, (int)(fabsf(v) / h * .7f) - 1);  // far from the skin one value does for a whole stretch
        for (int k = 0; k < skip && z < nz; k++) d[K(x, y, z++)] = v;
      }
  for (int x = 0; x + 1 < nx; x++)
    for (int y = 0; y + 1 < ny; y++)
      for (int z = 0; z + 1 < nz; z++) {
        vec3 s{0, 0, 0};
        int n = 0;
        for (int e = 0; e < 12; e++) {
          static const int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
          const int a = E[e][0], b = E[e][1];
          const float va = d[K(x + (a & 1), y + (a >> 1 & 1), z + (a >> 2))], vb = d[K(x + (b & 1), y + (b >> 1 & 1), z + (b >> 2))];
          if ((va < 0) == (vb < 0)) continue;
          const float t = va / (va - vb);
          s += lerpM(vec3{(float)(a & 1), (float)(a >> 1 & 1), (float)(a >> 2)}, vec3{(float)(b & 1), (float)(b >> 1 & 1), (float)(b >> 2)}, t);
          n++;
        }
        if (!n) continue;
        vec3 p = at((float)x, (float)y, (float)z) + s * (h / n), g;
        for (int k = 0; k < 2; k++) {
          const float e = .0005f, v = f(p);
          g = norm(vec3{f(p + vec3{e, 0, 0}) - v, f(p + vec3{0, e, 0}) - v, f(p + vec3{0, 0, e}) - v});
          p -= g * v;
        }
        // creases are darker, and the nails are nails
        float shade = lerpM(.66f, 1.f, sat((f(p + g * .006f)) / .006f)) * (g.y < -.5f ? 1.05f : 1);
        for (const HandSculpt::Bone &bn : f.bone)  // folds over the joints, and the pads between them
          if (bn.part) {
            const vec3 d = norm(bn.b - bn.a), q = p - bn.a;
            const float x = dot(q, d);
            if (len(q) < bn.ra * 1.7f) shade *= 1 - (g.y > 0 ? .20f : .30f) * (expf(-x * x / (.0011f * .0011f)) + (g.y > 0 ? .55f * (expf(-(x - .0032f) * (x - .0032f) / 8e-7f) + expf(-(x + .0032f) * (x + .0032f) / 8e-7f)) : 0.f));
          }
        int sl = C_SKIN;
        for (int k = 0; k < 5; k++) {
          const vec3 q = p - f.nail[k];
          const float u = dot(q, f.nailD[k]) / (f.nailR[k] * 1.05f), w = dot(q, cross(f.nailD[k], f.nailN[k])) / (f.nailR[k] * .86f), r = u * u * u * u + w * w * w * w;
          if (dot(g, f.nailN[k]) > .25f && len(q) < .012f) {
            if (r < 1) sl = C_TIP, p += f.nailN[k] * .0002f, g = norm(g + f.nailD[k] * .15f);
            else if (r < 2.4f) shade *= .82f;
          }
        }
        id[K(x, y, z)] = (int)o.v.size();
        MB b(&o);
        b.st = S(slot(sl, shade));
        b.vert(p, g, {p.x * 8, p.z * 8});
      }
  for (int x = 1; x + 1 < nx; x++)
    for (int y = 1; y + 1 < ny; y++)
      for (int z = 1; z + 1 < nz; z++) {
        const bool in = d[K(x, y, z)] < 0;
        auto quad = [&](int a, int b, int c, int e) {
          if (a < 0 || b < 0 || c < 0 || e < 0) return;
          for (int k : {a, b, c, a, c, e}) o.i.push_back((uint32_t)k);
        };
        if (in != (d[K(x + 1, y, z)] < 0)) quad(id[K(x, y - 1, z - 1)], id[K(x, y, z - 1)], id[K(x, y, z)], id[K(x, y - 1, z)]);
        if (in != (d[K(x, y + 1, z)] < 0)) quad(id[K(x - 1, y, z - 1)], id[K(x, y, z - 1)], id[K(x, y, z)], id[K(x - 1, y, z)]);
        if (in != (d[K(x, y, z + 1)] < 0)) quad(id[K(x - 1, y - 1, z)], id[K(x, y - 1, z)], id[K(x, y, z)], id[K(x - 1, y, z)]);
      }
}

static void netHand(Mesh &o, int grip, float h) {
  netHand(o, HandSculpt(grip), {-.012f, grip ? -.082f : -.092f, -.052f}, {grip == 1 ? .118f : .168f, .024f, .080f}, h);
}

// Four numbers at a time.
#if defined(__SSE2__)
#define ALWAYS inline __attribute__((always_inline))
struct Four {
  __m128 v;
  ALWAYS Four(float f) : v(_mm_set1_ps(f)) {}
  ALWAYS Four(__m128 q) : v(q) {}
  ALWAYS explicit Four(const float *p) : v(_mm_loadu_ps(p)) {}
  ALWAYS void to(float *p) const { _mm_storeu_ps(p, v); }
};
#undef ALWAYS
static inline Four operator+(Four a, Four b) { return _mm_add_ps(a.v, b.v); }
static inline Four operator-(Four a, Four b) { return _mm_sub_ps(a.v, b.v); }
static inline Four operator*(Four a, Four b) { return _mm_mul_ps(a.v, b.v); }
static inline Four operator/(Four a, Four b) { return _mm_div_ps(a.v, b.v); }
static inline Four least(Four a, Four b) { return _mm_min_ps(a.v, b.v); }
static inline Four most(Four a, Four b) { return _mm_max_ps(a.v, b.v); }
static inline Four rootOf(Four a) { return _mm_sqrt_ps(a.v); }
static inline bool anyBelow(Four a, Four b) { return _mm_movemask_ps(_mm_cmplt_ps(a.v, b.v)); }
static inline Four below(Four a, Four b, Four yes, Four no) {  // a < b ? yes : no
  const __m128 m = _mm_cmplt_ps(a.v, b.v);
  return _mm_or_ps(_mm_and_ps(m, yes.v), _mm_andnot_ps(m, no.v));
}
#else
struct Four {
  float v[4];
  Four() {}
  Four(float f) : v{f, f, f, f} {}
  explicit Four(const float *p) : v{p[0], p[1], p[2], p[3]} {}
  void to(float *p) const { memcpy(p, v, sizeof v); }
};
template <class F>
static inline Four eachOf(F &&f) {
  Four r;
  for (int i = 0; i < 4; i++) r.v[i] = f(i);
  return r;
}
static inline Four operator+(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] + b.v[i]; }); }
static inline Four operator-(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] - b.v[i]; }); }
static inline Four operator*(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] * b.v[i]; }); }
static inline Four operator/(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] / b.v[i]; }); }
static inline Four least(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] < b.v[i] ? a.v[i] : b.v[i]; }); }
static inline Four most(const Four &a, const Four &b) { return eachOf([&](int i) { return a.v[i] > b.v[i] ? a.v[i] : b.v[i]; }); }
static inline Four rootOf(const Four &a) { return eachOf([&](int i) { return sqrtf(a.v[i]); }); }
static inline bool anyBelow(const Four &a, const Four &b) { return a.v[0] < b.v[0] || a.v[1] < b.v[1] || a.v[2] < b.v[2] || a.v[3] < b.v[3]; }
static inline Four below(const Four &a, const Four &b, const Four &yes, const Four &no) { return eachOf([&](int i) { return a.v[i] < b.v[i] ? yes.v[i] : no.v[i]; }); }
#endif

