  void paintEast() { East::paint(); }
  bool eastNear(const Block &b) { return East(*this, true).block(b); }
  bool eastFar(const Block &b) { return East(*this, false).block(b); }
  void parkNear(float x0, float x1, float z0, float z1) { East(*this, true).park({x0, x1, z0, z1}); }
  void parkFar(float x0, float x1, float z0, float z1) { East(*this, false).park({x0, x1, z0, z1}); }
  static int parkSurf(float x, float z) {
    return East::surface(x, z);
  }  // what the park is paved with at a point: roads asphalt, paths concrete, the rest grass
  // Rolling ground as a grid of the given step.
  void hills(float x0, float x1, float z0, float z1, float step) {
    MB m = mb();
    m.st = S(0x5a6a34, M_GRASS, .95f);
    int nx = (int)ceilf((x1 - x0) / step), nz = (int)ceilf((z1 - z0) / step);
    std::vector<uint32_t> id;
    for (int j = 0; j <= nz; j++)
      for (int i = 0; i <= nx; i++) {
        float x = lerpM(x0, x1, (float)i / nx), z = lerpM(z0, z1, (float)j / nz);
        id.push_back(m.vert({x, terrainY(x, z), z}, terrainN(x, z), {x, z}));
      }
    for (int j = 0; j < nz; j++)
      for (int i = 0; i < nx; i++) {
        uint32_t a = id[j * (nx + 1) + i], b = a + 1, c = a + nx + 1;
        m.tri(a, c, c + 1);
        m.tri(a, c + 1, b);
      }
  }
  bool specialNear(const Block &b) {
    if (b.special == BK_SKATE) {
      if (b.n == 46) {
        ground_();
        plaza();
        park();
        street();
        city();
      }
      return true;
    }
    return b.special != BK_CITY && (westNear(b) || eastNear(b));
  }
  bool specialFar(const Block &b) { return b.special != BK_CITY && (westFar(b) || eastFar(b)); }
  
  // A line through the world with distances and sideways vectors; roads, railings and cables are swept along it.
  struct Way {
    std::vector<vec3> p, s;
    std::vector<float> d;
    float len_ = 0;  // s: unit vector to the right of travel, stretched on the outside of bends so that offsets stay parallel
    explicit Way(std::vector<vec3> q) : p(std::move(q)) {
      size_t n = p.size();
      s.resize(n);
      d.assign(n, 0);
      for (size_t i = 0; i < n; i++) {
        vec3 a = i ? norm(flat(p[i] - p[i - 1])) : vec3{0, 0, 0}, b = i + 1 < n ? norm(flat(p[i + 1] - p[i])) : vec3{0, 0, 0};
        if (!i) a = b;
        if (i + 1 == n) b = a;
        vec3 t = norm(a + b);
        float k = 1 / std::max(.5f, dot(t, a));
        s[i] = vec3{-t.z, 0, t.x} * k;
        if (i) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
      }
      len_ = d.back();
    }
    vec3 at(float q, vec3 *dir = nullptr) const {
      size_t i = 1;
      while (i + 1 < p.size() && d[i] < q) i++;
      vec3 e = p[i] - p[i - 1];
      if (dir) *dir = norm(e);
      return p[i - 1] + e * ((q - d[i - 1]) / std::max(1e-4f, d[i] - d[i - 1]));
    }
    vec3 off(size_t i, float o, float y = 0) const { return p[i] + s[i] * o + vec3{0, y, 0}; }
    // Distance on the map from a point to the line; y gets the height there.
    float dist(vec3 q, float *y = nullptr) const {
      float bd = 1e9f;
      for (size_t i = 1; i < p.size(); i++) {
        vec3 a = p[i - 1], e = p[i] - a;
        float t = sat(((q.x - a.x) * e.x + (q.z - a.z) * e.z) / std::max(1e-5f, e.x * e.x + e.z * e.z)), dx = q.x - a.x - e.x * t, dz = q.z - a.z - e.z * t,
              D = dx * dx + dz * dz;
        if (D < bd) {
          bd = D;
          if (y) *y = a.y + e.y * t;
        }
      }
      return sqrtf(bd);
    }
  };
  // Rectangular bar between two points: w across (level), h upright.
  static void strut(MB &m, vec3 a, vec3 b, float w, float h, bool caps = false) {
    vec3 d = norm(b - a), r = fabsf(d.y) > .99f ? vec3{0, 0, 1} : norm(cross(d, vec3{0, 1, 0})), u = cross(r, d);
    vec3 R_ = r * (w * .5f), U = u * (h * .5f);
    m.quad(a - R_ + U, a + R_ + U, b + R_ + U, b - R_ + U);
    m.quad(a + R_ - U, a - R_ - U, b - R_ - U, b + R_ - U);
    m.quad(a + R_ + U, a + R_ - U, b + R_ - U, b + R_ + U);
    m.quad(a - R_ - U, a - R_ + U, b - R_ + U, b - R_ - U);
    if (caps) {
      m.quad(a - R_ - U, a + R_ - U, a + R_ + U, a - R_ + U);
      m.quad(b + R_ - U, b - R_ - U, b - R_ + U, b + R_ + U);
    }
  }
  // Single flat strip between two points, for things seen from afar.
  static void strip(MB &m, vec3 a, vec3 b, vec3 n, float w) {
    vec3 s = norm(cross(b - a, n)) * (w * .5f);
    m.quad(a - s, a + s, b + s, b - s);
  }
  // Collision under a sloping line from a to b: the top runs from a.y + up to b.y + up, the underside is down below the lower end.
  int slope(vec3 a, vec3 b, float hw, float down, float up, int surf, bool thin = false, float grow = 0) {
    vec3 e = flat(b - a);
    float L = len(e);
    if (L < .01f) return -1;
    float g = (b.y - a.y) / L, yaw = atan2f(e.z, e.x);
    vec3 c = (a + b) * .5f;
    float hl = L * .5f + grow, lo = std::min(a.y, b.y) - fabsf(g) * grow + up, hi = std::max(a.y, b.y) + fabsf(g) * grow + up;
    if (hi - lo < .004f) return solid(SOL_BOX, c, {hl, 0, hw}, yaw, lo - up - down, hi, hi, surf, thin);
    return solid(SOL_WEDGE, c, {hl, 0, hw}, g >= 0 ? yaw : yaw + PI, lo - up - down, lo, hi, surf, thin);
  }
  // A strip of surface between two offsets to the right of a line.
  void ribbon(const Way &w, size_t i0, size_t i1, float a, float b, float y, Finish f) {
    MB m = mb();
    m.st = f;
    for (size_t i = i0; i < i1; i++) m.quad(w.off(i, b, y), w.off(i + 1, b, y), w.off(i + 1, a, y), w.off(i, a, y));
  }
  // Wall swept along a line: th thick, from y0 to y1 above it.
  void wall(const Way &w, size_t i0, size_t i1, float o, float th, float y0, float y1, Finish f, Finish cap) {
    MB m = mb();
    float a = o - th * .5f, b = o + th * .5f;
    for (size_t i = i0; i < i1; i++) {
      m.st = f;
      m.quad(w.off(i, b, y0), w.off(i + 1, b, y0), w.off(i + 1, b, y1), w.off(i, b, y1));
      m.quad(w.off(i + 1, a, y0), w.off(i, a, y0), w.off(i, a, y1), w.off(i + 1, a, y1));
      m.st = cap;
      m.quad(w.off(i, b, y1), w.off(i + 1, b, y1), w.off(i + 1, a, y1), w.off(i, a, y1));
    }
  }
  // Painted line along a road; dash > 0 breaks it into dashes with gaps.
  void stripe(const Way &w, float s0, float s1, float o, float wd, unsigned c, float dash = 0, float gap = 0, float y = .016f) {
    MB m = mb();
    m.st = S(c, M_PAINT, .7f);
    float s = s0;
    while (s < s1 - .2f) {
      float e = dash > 0 ? std::min(s1, s + dash) : s1;
      for (float q = s; q < e - .05f;) {
        float r = std::min(e, q + 4);
        vec3 da, db, a = w.at(q, &da), b = w.at(r, &db);
        vec3 na = norm(vec3{-da.z, 0, da.x}), nb = norm(vec3{-db.z, 0, db.x}), u{0, y, 0};
        a += na * o + u;
        b += nb * o + u;
        m.quad(a + na * (wd * .5f), b + nb * (wd * .5f), b - nb * (wd * .5f), a - na * (wd * .5f));
        q = r;
      }
      s = e + (dash > 0 ? gap : 1e9f);
    }
  }
  // Four-cornered plate of thickness th, corners counter-clockwise seen from its top.
  static void plate(MB &m, vec3 a, vec3 b, vec3 c, vec3 d, float th) {
    vec3 n = norm(cross(b - a, c - a)) * th;
    m.quad(a, b, c, d);
    m.quad(d - n, c - n, b - n, a - n);
    m.quad(a - n, b - n, b, a);
    m.quad(b - n, c - n, c, b);
    m.quad(c - n, d - n, d, c);
    m.quad(d - n, a - n, a, d);
  }
  // Rows of windows on a wall. o: bottom left, r: along it, n: out of it.
  void panes(vec3 o, vec3 r, vec3 n, float w, int nx, int ny, float ww, float wh, float y0, float fh, int seed, unsigned trim = 0) {
    MB m = facade(o, r, n);
    float bw = w / std::max(1, nx);
    for (int j = 0; j < ny; j++)
      for (int i = 0; i < nx; i++) {
        float x = i * bw + (bw - ww) * .5f, y = y0 + j * fh, u = i * 3.1f + (3.1f - ww) * .5f + seed * 31.f;
        if (trim) {
          m.st = S(trim, M_WOOD, .7f, 0, .1f);
          m.bbox({x - .1f, y - .12f, 0}, {x + ww + .1f, y + wh + .1f, .04f}, 16);
        }
        m.st = S(0xffffff, M_WINDOW, .1f);
        m.quadUV({x, y, .045f}, {x + ww, y, .045f}, {x + ww, y + wh, .045f}, {x, y + wh, .045f}, {u, y, u + ww, y + wh});
      }
  }
  // Ship's hull, stern at local x = 0 and bow at x = L; heights are the world's. Red below the waterline.
  static void hull(MB &m, float L, float B, float yd, float rake, Finish paint, unsigned boot, int n, float full = .66f, float sheer = 0, float stern = .8f) {
    auto P = [&](float t, float v, float s) {
      float f = full - .10f * (1 - v), q = t < f ? 0 : (t - f) / (1 - f),
            w = B * .5f * powf(std::max(0.f, 1 - q * q), lerpM(1.15f, .7f, v)) * lerpM(stern, 1, smooth(0, .14f, t)) * lerpM(.86f, 1, smooth(0, .4f, v));
      return vec3{t * (L - rake * (1 - v)), lerpM(WATER_Y - 1.4f, yd + sheer * t * t, v), s * std::max(w, .04f)};
    };
    float vw = (1.4f + .45f) / (yd - WATER_Y + 1.4f);
    for (float s : {-1.f, 1.f})
      for (int k = 0; k < 2; k++) {
        m.st = k ? paint : S(boot, M_METAL, .6f);
        float a = k ? vw : 0, b = k ? 1.f : vw;
        patch(m, n, k ? 3 : 1, [&](float u, float v) { return P(s > 0 ? u : 1 - u, lerpM(a, b, v), s); }, {0, 0, L, yd});
      }
    m.st = paint;
    for (int k = 0; k < 4; k++) m.quad(P(0, k * .25f, -1), P(0, k * .25f, 1), P(0, k * .25f + .25f, 1), P(0, k * .25f + .25f, -1));
  }
  static void deckTop(MB &m, float L, float B, float y, float full, float stern, float sheer, int n) {
    auto W_ = [&](float t) {
      float q = t < full ? 0 : (t - full) / (1 - full);
      return B * .5f * powf(std::max(0.f, 1 - q * q), .7f) * lerpM(stern, 1, smooth(0, .14f, t));
    };
    for (int i = 0; i < n; i++) {
      float a = (float)i / n, b = (i + 1.f) / n;
      m.quad({a * L, y + sheer * a * a, W_(a)}, {b * L, y + sheer * b * b, W_(b)}, {b * L, y + sheer * b * b, -W_(b)}, {a * L, y + sheer * a * a, -W_(a)});
    }
  }
  // Six-cornered solid for a hull; p, yaw as the mesh's transform.
  void hullSolid(vec3 p, float yaw, float L, float B, float y1, int surf = SF_METAL) {
    vec3 f = yawDir(yaw), r{-f.z, 0, f.x};
    Poly q;
    for (vec2 c : {vec2{0, -.44f}, vec2{.72f, -.5f}, vec2{.99f, -.06f}, vec2{.99f, .06f}, vec2{.72f, .5f}, vec2{0, .44f}}) {
      vec3 w = p + f * (c.x * L) + r * (c.y * B);
      q.push_back({w.x, w.z});
    }
    solidPoly(q, RIVERBED, y1, surf);
  }
  
  static constexpr unsigned STEEL = 0x74868c, STEEL2 = 0x5d6f76;
  static constexpr float CAB_E = -463, CAB_W = -1352, TOWER_TOP = 116, CAB_GAP = .78f, CAB_R = .40f;
  static float cableY(float x) {  // centre of the main cables
    const float mid = (BR_TOWER_E + BR_TOWER_W) * .5f, h = (BR_TOWER_E - BR_TOWER_W) * .5f, low = bridgeY(mid) + 4.6f;
    if (x <= BR_TOWER_E && x >= BR_TOWER_W) {
      float u = (x - mid) / h;
      return low + (BR_TOWER_H - low) * u * u;
    }
    bool e = x > BR_TOWER_E;
    float x0 = e ? BR_TOWER_E : BR_TOWER_W, x1 = e ? CAB_E : CAB_W, y1 = bridgeY(x1) + .3f, u = sat((x - x0) / (x1 - x0));
    return lerpM(BR_TOWER_H, y1, u) - 4 * (e ? 4.f : 9.f) * u * (1 - u);
  }
  static float cableZ(float x) {
    float t = std::max(0.f, 1 - std::min(fabsf(x - BR_TOWER_E), fabsf(x - BR_TOWER_W)) / 110);
    return 14.3f + 1.9f * t * t * (3 - 2 * t);
  }  // how far from the centre line; the planes lean out to the towers
  static bool mouth(float s, float x) { return s > 0 ? x > -559 && x < -535 : x > -566 && x < -550; }  // where a ramp breaks through the side of the deck
  static bool merge(float s, float x) { return s < 0 && x > -590 && x <= -566; }  // no kerb here: cars from the ramp swing wide into the slow lane
  static float trussDepth(float x) { return x > BR_X1 ? 0.f : x > BR_TOWER_E ? 2.4f : 5.6f; }
  Way deckWay(float x0, float x1) const {  // the deck from x1 west to x0, cut finely where it curves and at the ramps
    std::vector<float> xs;
    for (float x = x1; x > x0 + .1f; x -= x > -148 ? 5.f : 10.f) xs.push_back(x);
    xs.push_back(x0);
    for (float q : {-196.f, -535.f, -550.f, -559.f, -566.f, -590.f, BR_X1, CAB_E + 3, CAB_E - 3, CAB_W + 3, CAB_W - 3})
      if (q < x1 - .1f && q > x0 + .1f) xs.push_back(q);
    std::sort(xs.rbegin(), xs.rend());
    xs.erase(std::unique(xs.begin(), xs.end(), [](float a, float b) { return fabsf(a - b) < .2f; }), xs.end());
    std::vector<vec3> p;
    for (float x : xs) p.push_back({x, bridgeY(x), BR_Z});
    return Way(p);
  }
  // The bare steel of one tower. fine: every member as a box, else flat strips on the outside faces.
