  void tower(float tx, bool fine) {
    MB m = mb();
    Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
    const float zi = 13.5f, zo = 18.7f, HX = 4.4f;
    auto bar = [&](vec3 a, vec3 b, vec3 n, float w, float t = .32f) {
      if (fine) {
        vec3 d = norm(b - a), r = norm(cross(d, n));
        vec3 A = r * (w * .5f), N = n * (t * .5f);
        m.quad(a - A + N, a + A + N, b + A + N, b - A + N);
        m.quad(a + A - N, a - A - N, b - A - N, b + A - N);
        m.quad(a + A + N, a + A - N, b + A - N, b + A + N);
        m.quad(a - A - N, a - A + N, b - A + N, b - A - N);
      } else
        strip(m, a, b, n, w);
    };
    std::vector<float> lv = {5};
    float dkY = bridgeY(tx);
    while (lv.back() < TOWER_TOP - 5) lv.push_back(lv.back() + (lv.back() < dkY ? 8.2f : 7.6f));
    lv.back() = TOWER_TOP - 2;
    for (float s : {-1.f, 1.f}) {
      float z0 = s * zi, z1 = s * zo, cz = (z0 + z1) * .5f;
      m.st = S(0xa8a294, M_STONE, .85f, 0, 1);
      m.bbox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)});
      m.st = S(0x8c8678, M_STONE, .85f, 0, 1);
      m.bbox({tx - 7, 4, BR_Z + cz - 4.6f}, {tx + 7, 5.2f, BR_Z + cz + 4.6f});
      m.st = st;
      for (float x : {-HX, HX})
        for (float z : {z0, z1}) {
          float in = z == z0 ? s * .55f : -s * .55f;
          m.bbox({tx + x - .6f, 5, BR_Z + z + in - .55f}, {tx + x + .6f, TOWER_TOP - 1, BR_Z + z + in + .55f}, 12);
        }  // four corner posts
      for (size_t i = 0; i + 1 < lv.size(); i++) {
        float a = lv[i], b = lv[i + 1];
        m.st = st;
        for (float x : {-HX, HX}) {
          vec3 n{x > 0 ? 1.f : -1.f, 0, 0};
          float X = tx + x + n.x * .3f;
          bar({X, b, BR_Z + z0}, {X, b, BR_Z + z1}, n, .7f);
          bar({X, a, BR_Z + z0}, {X, b, BR_Z + z1}, n, .5f);
          bar({X, a, BR_Z + z1}, {X, b, BR_Z + z0}, n, .5f);
        }
        for (float z : {z0, z1}) {
          vec3 n{0, 0, z == z1 ? s : -s};
          float Z = BR_Z + z;
          bar({tx - HX, b, Z}, {tx + HX, b, Z}, n, .7f);
          m.st = dk;
          bar({tx - HX, a, Z}, {tx + HX, b, Z}, n, .5f);
          bar({tx + HX, a, Z}, {tx - HX, b, Z}, n, .5f);
          m.st = st;
        }
        if (fine && (i % 2)) {
          m.st = dk;
          m.bbox({tx - HX, b - .12f, BR_Z + std::min(z0, z1)}, {tx + HX, b, BR_Z + std::max(z0, z1)});
        }  // inspection floors
      }
      m.st = st;
      m.bbox({tx - HX - 1, TOWER_TOP - 2, BR_Z + std::min(z0, z1) - .8f}, {tx + HX + 1, TOWER_TOP, BR_Z + std::max(z0, z1) + .8f});
      m.st = dk;
      m.bbox({tx - 2.6f, TOWER_TOP, BR_Z + cz - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + cz + 1.5f});  // cable saddle
      if (fine) {
        m.st = st;
        for (float x : {-HX - .9f, HX + .9f})
          for (float y : {.55f, 1.05f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z + s * (zi - .7f)}, {tx + x, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
        for (float y : {.55f, 1.05f})
          strut(m, {tx - HX - .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, {tx + HX + .9f, TOWER_TOP + y, BR_Z + s * (zo + .7f)}, .07f, .07f);
      }
    }
    // arches between the legs: one high over the road, one under it
    auto arch = [&](float spring, float crown, float top, int n) {
      for (float x : {-HX, HX}) {
        vec3 nn{x > 0 ? 1.f : -1.f, 0, 0};
        float X = tx + x + nn.x * .2f;
        auto P = [&](int k, bool up) {
          float z = lerpM(-zi, zi, (float)k / n), q = z / zi, y = up ? top : lerpM(spring, crown, sqrtf(std::max(0.f, 1 - q * q)));
          return vec3{X, y, BR_Z + z};
        };
        m.st = st;
        bar(P(0, true), P(n, true), nn, 1.0f, .5f);
        for (int k = 0; k < n; k++) {
          m.st = st;
          bar(P(k, false), P(k + 1, false), nn, 1.05f, .5f);
          if (k) bar(P(k, false), P(k, true), nn, .42f);
          m.st = dk;
          bar(P(k, false), P(k + 1, true), nn, .34f);
          bar(P(k + 1, false), P(k, true), nn, .34f);
          if (fine && x > 0) {
            vec3 o{-2 * X + 2 * tx, 0, 0};
            m.st = dk;
            if (k % 2 == 0) {
              bar(P(k, false), P(k, false) + o, {0, 1, 0}, .4f);
              bar(P(k, true), P(k, true) + o, {0, 1, 0}, .4f);
            }
          }
        }
      }
    };
    arch(66, 95, 106, 10);
    arch(9, dkY - 12, dkY - 7.2f, 10);
    m.st = st;
    for (float x : {-HX, HX}) m.bbox({tx + x - .5f, TOWER_TOP - 3.4f, BR_Z - zi}, {tx + x + .5f, TOWER_TOP - 2, BR_Z + zi});
    if (fine) {
      m.st = dk;
      m.bbox({tx - 1.6f, TOWER_TOP - .3f, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi});
      m.st = st;
      for (float x : {-1.55f, 1.55f})
        for (float y : {.5f, 1.0f}) strut(m, {tx + x, TOWER_TOP + y, BR_Z - zi + .6f}, {tx + x, TOWER_TOP + y, BR_Z + zi - .6f}, .06f, .06f);
    }
    if (!fine) return;
    m.st = S(0xffffff, M_SIGN, .8f);
    for (float n : {-1.f, 1.f})
      if (tx == BR_TOWER_E) decal(m, {tx + n * 1.2f, 71, BR_Z + n * 5.1f}, {0, 0, -10.2f * n}, {0, 19, 0}, tStars);
    for (float s : {-1.f, 1.f}) {
      float a = BR_Z + s * zi, b = BR_Z + s * zo;
      solidBox({tx - HX - .6f, RIVERBED, std::min(a, b)}, {tx + HX + .6f, TOWER_TOP, std::max(a, b)}, SF_METAL);
      solidBox({tx - 9, RIVERBED, BR_Z + s * 11 - (s < 0 ? 11.f : 0.f)}, {tx + 9, 4, BR_Z + s * 11 + (s > 0 ? 11.f : 0.f)}, SF_CONCRETE);
      solidBox({tx - 2.6f, TOWER_TOP, BR_Z + s * (zi + zo) * .5f - 1.5f}, {tx + 2.6f, TOWER_TOP + 1.5f, BR_Z + s * (zi + zo) * .5f + 1.5f}, SF_METAL, true);
    }
    solidBox({tx - 1.6f, TOWER_TOP - 3, BR_Z - zi}, {tx + 1.6f, TOWER_TOP, BR_Z + zi}, SF_METAL, true);
    for (float s : {-1.f, 1.f})
      rail({{tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z - zi + .6f}, {tx + s * 1.55f, TOWER_TOP + 1.03f, BR_Z + zi - .6f}}, SF_METAL, "Tower Top");
    ladder({tx + 9, RIVERBED, BR_Z - 6}, 0, 4 - RIVERBED);
  }
  // Rungs on a wall that a swimmer can climb: a flight of shallow solids. p at the foot, yaw points away from the wall, h: height.
  void ladder(vec3 p, float yaw, float h) {
    MB m = mb();
    m.X = mAt({p.x, 0, p.z}, yaw);
    m.st = S(0xc8a21c, M_METAL, .5f);
    float y1 = p.y + h, y0 = WATER_Y - 1.4f;
    for (float s : {-.3f, .3f}) {
      m.cyl({.18f, y0, s}, {.18f, y1 + .95f, s}, .035f, .035f, 6, false);
      m.cyl({.18f, y1 + .95f, s}, {-.5f, y1 + .95f, s}, .035f, .035f, 6, false);
      m.cyl({-.5f, y1 + .95f, s}, {-.5f, y1, s}, .035f, .035f, 6, false);
    }
    for (float y = y0 + .2f; y < y1; y += .33f) m.cyl({.18f, y, -.3f}, {.18f, y, .3f}, .02f, .02f, 5, false);
    int n = std::max(3, (int)ceilf((y1 - WATER_Y + .9f) / .34f));
    for (int i = 0; i < n; i++) {
      float t = lerpM(WATER_Y - .55f, y1, (i + 1.f) / n), d = .24f * (n - i);
      solid(SOL_BOX, vec3{p.x, 0, p.z} + yawDir(yaw) * (d * .5f), {d * .5f, 0, .55f}, yaw, t - .4f, t, t, SF_METAL, true);
    }
  }
  void roadSignBoard(vec3 a, vec3 r, float h, vec4 uv, float depth = .10f) {
    MB m = mb();
    vec3 u{0, h, 0}, n = norm(cross(r, u));
    m.st = S(0x9aa2a4, M_METAL, .5f, 0, .5f);
    vec3 b = a - n * depth;
    m.quad(b + r, b, b + u, b + r + u);
    m.quad(b, a, a + u, b + u);
    m.quad(a + r, b + r, b + r + u, a + r + u);
    m.quad(a + u, a + r + u, b + r + u, b + u);
    m.quad(b, b + r, a + r, a);
    decal(m, a, r, u, uv, .04f);
    m.st.param = 1;
  }
  // Truss across the road carrying signs. x0, z0..z1: feet; y: road level; face -1 reads for traffic heading west (east side of the truss), +1 for traffic
  // heading east.
  void gantry(float x, float y, float z0, float z1, const std::vector<std::pair<vec2, vec4>> &west, const std::vector<std::pair<vec2, vec4>> &east) {
    MB m = mb();
    m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
    const float h = 6.0f, H = 1.5f;
    for (float z : {z0, z1}) {
      for (float q : {-.55f, .55f}) m.cyl({x + q, y - .2f, z}, {x + q, y + h + H, z}, .13f, .11f, 8, false);
      for (int k = 0; k < 5; k++) strut(m, {x - .55f, y + .3f + k * 1.2f, z}, {x + .55f, y + 1.4f + k * 1.2f, z}, .05f, .05f);
      solid(SOL_BOX, {x, 0, z}, {.7f, 0, .16f}, 0, y - .2f, y + h + H, y + h + H, SF_METAL, true);
    }
    int n = std::max(4, (int)((z1 - z0) / 1.6f));
    for (float q : {-.55f, .55f})
      for (float v : {h, h + H}) m.cyl({x + q, y + v, z0}, {x + q, y + v, z1}, .075f, .075f, 6, false);
    for (int k = 0; k < n; k++) {
      float a = lerpM(z0, z1, (float)k / n), b = lerpM(z0, z1, (k + 1.f) / n);
      for (float q : {-.55f, .55f}) strut(m, {x + q, y + (k & 1 ? h : h + H), a}, {x + q, y + (k & 1 ? h + H : h), b}, .05f, .05f);
      strut(m, {x - .55f, y + h, a}, {x + .55f, y + h, b}, .05f, .05f);
      strut(m, {x - .55f, y + h + H, b}, {x + .55f, y + h + H, a}, .05f, .05f);
    }
    solidBox({x - .6f, y + h, z0}, {x + .6f, y + h + H, z1}, SF_METAL, true);
    for (int f = 0; f < 2; f++)
      for (auto &b : f ? east : west) {
        float w = b.first.y, c = b.first.x, hh = w * fabsf((b.second.w - b.second.y) / (b.second.z - b.second.x));
        if (f)
          roadSignBoard({x - .72f, y + h - .5f, c - w * .5f}, {0, 0, w}, hh, b.second);
        else
          roadSignBoard({x + .72f, y + h - .5f, c + w * .5f}, {0, 0, -w}, hh, b.second);
        m.st = S(0xfff0d0, M_GLOW, .5f, .2f);
        m.box({x + (f ? -1.5f : 1.5f), y + h - .7f, c}, {.12f, .05f, w * .35f});
        m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      }
  }
  void bridgeNear(float x0, float x1) {
    Way w = deckWay(x0, x1);
    size_t n = w.p.size() - 1;
    const Finish conc = S(0xb9b2a4, M_STONE, .85f, 0, 1), cap = S(0xc6c0b2, M_STONE, .8f, 0, 1), st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f),
                 road = S(0x3a3a3c, M_ASPHALT, .9f);
    MB m = mb();
    ribbon(w, 0, n, -BR_HW, BR_HW, .004f, road);
    wall(w, 0, n, 0, .26f, 0, .34f, conc, cap);
    wall(w, 0, n, 0, .16f, .3f, .84f, conc, cap);
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1];
      float xm = (a.x + b.x) * .5f;
      bool ground_ = xm > -196;
      slope(a, b, BR_OUT, ground_ ? 60.f : 1.5f, 0, SF_ASPHALT);
      slope(a, b, .14f, 0, .84f, SF_CONCRETE, true);
      m.st = dk;
      m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
      for (float s : {-1.f, 1.f}) {  // travelling west, the north side is on the right: offset o = -s * z
        bool open = mouth(s, xm), plat = fabsf(xm - CAB_E) < 3 || fabsf(xm - CAB_W) < 3;
        float o = -s;
        if (open) {
          ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
          continue;
        }
        if (a.x < -103) {  // kerb wall, walkway, railing
          if (merge(s, xm))
            ribbon(w, i, i + 1, std::min(o * BR_HW, o * BR_OUT), std::max(o * BR_HW, o * BR_OUT), .004f, road);
          else {
            wall(w, i, i + 1, o * 10.15f, .30f, 0, .30f, conc, cap);
            wall(w, i, i + 1, o * 10.15f, .16f, .30f, .86f, conc, cap);
            if (a.x < -116) slope(a + vec3{0, 0, s * 10.15f}, b + vec3{0, 0, s * 10.15f}, .13f, 0, .86f, SF_CONCRETE, true);
            ribbon(w, i, i + 1, std::min(o * 10.3f, o * BR_OUT), std::max(o * 10.3f, o * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
            slope(a + vec3{0, 0, s * 11.55f}, b + vec3{0, 0, s * 11.55f}, 1.25f, 0, .17f, SF_CONCRETE);
          }
          if (!plat) {
            vec3 p = a + vec3{0, .17f, s * 12.62f}, q = b + vec3{0, .17f, s * 12.62f};
            int k = std::max(1, (int)roundf(len(b - a) / 2.5f));
            m.st = st;
            strut(m, p + vec3{0, 1.08f, 0}, q + vec3{0, 1.08f, 0}, .11f, .08f);
            for (float y : {.16f, .62f}) strut(m, p + vec3{0, y, 0}, q + vec3{0, y, 0}, .05f, .06f);
            for (int j = 0; j < k; j++) {
              vec3 c = lerpM(p, q, (float)j / k), d = lerpM(p, q, (j + 1.f) / k);
              m.box(c + vec3{0, .56f, 0}, {.05f, .56f, .05f}, 12);
              vec3 u{0, .16f, 0}, v{0, 1.04f, 0};
              strut(m, c + u, d + v, .03f, .04f);
              strut(m, c + v, d + u, .03f, .04f);
            }
            slope(p, q, .06f, .1f, 1.12f, SF_METAL, true);
          } else {
            for (float e : {-1.f, 1.f}) {
              vec3 c = (a + b) * .5f + vec3{e * 3, 0, 0};
              if (e > 0 ? i == 0 || fabsf(w.p[i].x - c.x) > .3f : fabsf(w.p[i + 1].x - c.x) > .3f) continue;
            }
          }
        }
        m.st = st;
        vec3 f{0, 0, s * BR_OUT};
        if (s < 0)
          m.quad(b + f + vec3{0, -1.5f, 0}, a + f + vec3{0, -1.5f, 0}, a + f + vec3{0, .18f, 0}, b + f + vec3{0, .18f, 0});
        else
          m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .18f, 0}, a + f + vec3{0, .18f, 0});
      }
    }
    // grindable edges, one run per tile and side, broken where the ramps join
    auto run = [&](float s, float z, float up, const char *name, float xs) {
      std::vector<vec3> p;
      for (size_t i = 0; i <= n; i++) {
        float xm = i < n ? (w.p[i].x + w.p[i + 1].x) * .5f : 0;
        bool cut = z > 1 && i < n && (mouth(s, xm) || (z < 12 && merge(s, xm)));
        if (w.p[i].x < xs) p.push_back(w.p[i] + vec3{0, up, s * z});
        if ((cut || i == n) && p.size() > 1) rail(p, z > 12 ? SF_METAL : SF_CONCRETE, name);
        if (cut) p.clear();
      }
    };
    run(1, 0, .84f, "Median", -90);
    for (float s : {-1.f, 1.f}) {
      run(s, 10.15f, .86f, "Bridge Barrier", -116);
      run(s, 12.62f, 1.29f, "Bridge Railing", -104);
    }
    // paint
    float L = w.len_;
    for (float s : {-1.f, 1.f}) {
      stripe(w, 0, L, s * .52f, .12f, 0xd8a81c);
      stripe(w, 0, L, s * 9.72f, .12f, 0xe8e4d8);
      for (float q : {3.62f, 6.75f}) stripe(w, fmodf(12 - fmodf(-98 - x1, 12), 12), L, s * q, .11f, 0xe8e4d8, 3, 9);
    }
    // finger joints
    auto joint = [&](float x) {
      if (x < x0 + .3f || x > x1 - .3f) return;
      float y = bridgeY(x) + .012f;
      m.st = S(0x55595a, M_METAL, .4f, 0, .8f);
      m.quad({x - .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z + BR_HW}, {x + .34f, y, BR_Z - BR_HW}, {x - .34f, y, BR_Z - BR_HW});
      m.st = S(0x17181a, M_PLAIN, .9f);
      for (float z = -BR_HW + .1f; z < BR_HW; z += .42f)
        m.quad({x - .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z + .07f}, {x + .16f, y + .005f, BR_Z + z},
               {x - .16f, y + .005f, BR_Z + z});
    };
    for (float x : {-200.f, -360.f, BR_X1, BR_TOWER_E, -700.f, -870.f, -1040.f, BR_TOWER_W, -1260.f, BR_X2 + 1.5f}) joint(x);
    // lamps on both kerbs, staggered
    for (int k = 0; k < 40; k++) {
      float x = -128 - k * 34.f;
      if (x < x0 || x >= x1) continue;
      float s = k & 1 ? 1.f : -1.f;
      if (mouth(s, x) || mouth(s, x - 3) || mouth(s, x + 3) || merge(s, x)) continue;
      prop(PR_LAMP, {x, bridgeY(x) + .03f, BR_Z + s * 10.55f}, s > 0 ? -PI / 2 : PI / 2);
    }
    for (float tx : {BR_TOWER_E, BR_TOWER_W})
      if (tx >= x0 && tx < x1) tower(tx, true);
    under(x0, x1, true);
    cables(x0, x1, true);
    anchorages(x0, x1, true);
    auto on = [&](float x) { return x >= x0 && x < x1; };
    float g = 11.0f;
    if (on(-300)) gantry(-300, bridgeY(-300), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[0]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[1]}});
    if (on(-640)) gantry(-640, bridgeY(-640), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[2]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[3]}});
    if (on(-1000)) gantry(-1000, bridgeY(-1000), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[4]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[5]}});
    if (on(-1330)) gantry(-1330, bridgeY(-1330), BR_Z - g, BR_Z + g, {{{BR_Z - 5.2f, 8.2f}, tGreen[6]}}, {{{BR_Z + 5.2f, 8.2f}, tGreen[7]}});
    if (on(-872))
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(-872) + 1.5f;
        vec3 a{-872 - s * .02f, y, BR_Z + s * 13.0f};
        m.st = st;
        strut(m, {-872, y - 1.4f, a.z}, {-872, y + 1.2f, a.z}, .1f, .1f);
        roadSignBoard({-872 + s * .06f, y, a.z + 1.1f * s}, {0, 0, -2.2f * s}, .75f, tLine[s > 0 ? 1 : 0], .06f);
      }
  }
  // Steel below the road, and what holds up the approach.
  void under(float x0, float x1, bool fine) {
    MB m = mb();
    Finish st = S(STEEL, M_METAL, .5f), dk = S(STEEL2, M_METAL, .55f);
    const float P = 10;
    auto bar = [&](vec3 a, vec3 b, float w, float h) {
      if (fine)
        strut(m, a, b, w, h);
      else
        strip(m, a, b, {0, 0, b.z > BR_Z ? 1.f : -1.f}, h);
    };
    for (float x = x1; x > x0 + .1f; x -= P) {
      float a = std::max(x0, x - P), D = trussDepth((a + x) * .5f), ya = bridgeY(a), yb = bridgeY(x);
      if (x > BR_X1 + .5f) {  // plate girders
        if (x > -190) continue;
        m.st = dk;
        for (float z : {-9.2f, -3.2f, 3.2f, 9.2f})
          if (fine || fabsf(z) > 5) bar({a, ya - 2.0f, BR_Z + z}, {x, yb - 2.0f, BR_Z + z}, .5f, 1.8f);
        if (fine) strut(m, {a, ya - 1.6f, BR_Z - 12.4f}, {a, ya - 1.6f, BR_Z + 12.4f}, .3f, .8f);
        continue;
      }
      for (float s : {-1.f, 1.f}) {
        float z = BR_Z + s * 12.35f;
        m.st = st;
        bar({a, ya - 1.3f, z}, {x, yb - 1.3f, z}, .45f, .6f);
        bar({a, ya - 1.2f - D, z}, {x, yb - 1.2f - D, z}, .5f, .6f);
        m.st = dk;
        bar({a, ya - 1.3f, z}, {a, ya - 1.2f - D, z}, .28f, .34f);
        bar({a, ya - 1.3f, z}, {x, yb - 1.2f - D, z}, .26f, .32f);
        bar({a, ya - 1.2f - D, z}, {x, yb - 1.3f, z}, .26f, .32f);
      }
      if (fine) {
        m.st = dk;
        strut(m, {a, ya - 1.65f, BR_Z - 14.2f}, {a, ya - 1.65f, BR_Z + 14.2f}, .4f, .9f);
        strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {a, ya - 1.2f - D, BR_Z + 12.35f}, .3f, .4f);
        strut(m, {a, ya - 1.2f - D, BR_Z - 12.35f}, {x, yb - 1.2f - D, BR_Z + 12.35f}, .22f, .22f);
        strut(m, {a, ya - 1.2f - D, BR_Z + 12.35f}, {x, yb - 1.2f - D, BR_Z - 12.35f}, .22f, .22f);
        strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z - 12}, .18f, .2f);
        strut(m, {a, ya - 2, BR_Z}, {a, ya - 1.2f - D, BR_Z + 12}, .18f, .2f);
        for (float z : {-6.f, 0.f, 6.f}) strut(m, {a, ya - 1.45f, BR_Z + z}, {x, yb - 1.45f, BR_Z + z}, .22f, .55f);
      }
    }
    
    if (x1 > -196) {
      Way w = deckWay(std::max(x0, -196.f), x1);
      size_t n = w.p.size() - 1;
      for (size_t i = 0; i < n; i++)
        for (float s : {-1.f, 1.f}) {
          vec3 a = w.p[i], b = w.p[i + 1], f{0, 0, s * (BR_OUT - .06f)};
          m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
          vec3 A = a + f, B = b + f, A0{A.x, 0, A.z}, B0{B.x, 0, B.z};
          if (s < 0)
            m.quad(B0, A0, A, B);
          else
            m.quad(A0, B0, B, A);
          if (fine && a.y > 2.2f && i % 2 == 0) {
            m.st = S(0xb8ae9a, M_STONE, .85f, 0, 1);
            m.bbox({a.x - .5f, 0, A.z - (s < 0 ? .16f : 0.f)}, {a.x + .5f, a.y - .4f, A.z + (s > 0 ? .16f : 0.f)});
          }
        }
      if (x0 <= -196) {
        float y = bridgeY(-196) - 1;
        m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
        m.quad({-196, 0, BR_Z - 12.7f}, {-196, 0, BR_Z + 12.7f}, {-196, y, BR_Z + 12.7f}, {-196, y, BR_Z - 12.7f});
        if (fine) {
          m.st = S(0x2c3236, M_METAL, .6f);
          m.box({-196.04f, 1.1f, BR_Z + 5}, {.05f, 1.1f, .6f});
          sign({-196.08f, 1.2f, BR_Z - 4}, {0, 0, 5}, {0, 2.1f, 0}, tTags[2]);
        }
      }
    }
    // steel bents with arched knees
    for (float x : {-222.f, -248.f, -280.f, -304.f, -328.f, -352.f, -376.f, -400.f, -424.f})
      if (x >= x0 && x < x1) {
        float y = bridgeY(x) - 2.9f;
        m.st = st;
        strut(m, {x, y + .1f, BR_Z - 11.2f}, {x, y + .1f, BR_Z + 11.2f}, 1.0f, 1.3f, true);
        for (float s : {-1.f, 1.f}) {
          float z = BR_Z + s * 10.4f;
          m.st = st;
          m.bbox({x - .55f, 0, z - .55f}, {x + .55f, y, z + .55f}, 12);
          m.st = S(0xa49a88, M_STONE, .9f, 0, .6f);
          m.bbox({x - .85f, 0, z - .85f}, {x + .85f, 1.3f, z + .85f}, 4);
          if (fine) {
            solidBox({x - .8f, 0, z - .8f}, {x + .8f, y, z + .8f}, SF_METAL);
            m.st = dk;
            vec3 p{x, y - 6.0f, z - s * .5f};
            for (int k = 1; k <= 7; k++) {
              float t = PI * .5f * k / 7;
              vec3 q{x, y - 6.0f + 5.5f * sinf(t), z - s * (.5f + 7.5f * (1 - cosf(t)))};
              strut(m, p, q, .5f, .4f);
              p = q;
            }
            for (float h = 3.2f; h < y - 1; h += 2.6f) m.box({x, h, z}, {.62f, .07f, .62f});
          }
        }
        if (fine) {
          m.st = dk;
          strut(m, {x, y - 1.2f, BR_Z}, {x, y, BR_Z}, .3f, .3f);
          prop(PR_LAMP, {x + 8, CURB, BR_Z + 9.7f}, -PI / 2);
        }
      }
  }
  void cables(float x0, float x1, bool fine) {
    float a = std::max(x0, CAB_W), b = std::min(x1, CAB_E);
    if (a >= b) return;
    MB m = mb();
    Finish ca = S(0x8c9698, M_METAL, .5f), band = S(STEEL2, M_METAL, .5f), rope = S(0x9aa4a6, M_METAL, .5f);
    auto P = [&](float x, float s, float o, float up = 0) { return vec3{x, cableY(x) + up, BR_Z + s * (cableZ(x) + o)}; };
    std::vector<float> xs;
    for (float x = b; x > a + .1f; x -= fine ? 5.f : 12.5f) xs.push_back(x);
    xs.push_back(a);
    for (float t : {BR_TOWER_E, BR_TOWER_W})
      if (t < b - .1f && t > a + .1f) xs.push_back(t);
    std::sort(xs.rbegin(), xs.rend());
    xs.erase(std::unique(xs.begin(), xs.end(), [](float p, float q) { return fabsf(p - q) < .2f; }), xs.end());
    for (float s : {-1.f, 1.f}) {
      for (size_t i = 0; i + 1 < xs.size(); i++) {
        m.st = ca;
        if (!fine) {
          m.cyl(P(xs[i], s, 0), P(xs[i + 1], s, 0), .85f, .85f, 5, false);
          continue;
        }
        for (float o : {-CAB_GAP, CAB_GAP}) m.cyl(P(xs[i], s, o), P(xs[i + 1], s, o), CAB_R, CAB_R, 10, false);
        m.st = S(0x6c7678, M_METAL, .6f, 0, .5f);
        vec3 p = P(xs[i], s, 0, .36f), q = P(xs[i + 1], s, 0, .36f);
        strut(m, p, q, 1.1f, .05f);
        slope(p, q, CAB_GAP + .2f, .7f, .03f, SF_METAL, true, .05f);
        m.st = rope;
        for (float o : {-1.1f, 1.1f}) {
          strut(m, P(xs[i], s, o, 1.45f), P(xs[i + 1], s, o, 1.45f), .03f, .03f);
          m.box(P(xs[i], s, o, .85f), {.025f, .6f, .025f}, 12);
        }
      }
      for (float o : {-CAB_GAP, CAB_GAP})
        if (fine) {
          std::vector<vec3> p;
          for (float x : xs) p.push_back(P(x, s, o, CAB_R + .02f));
          rail(p, SF_METAL, "Main Cable");
        }
      for (float x = BR_X1; x > CAB_W; x -= 10) {
        if (x >= b || x < a || fabsf(x - BR_TOWER_E) < 6 || fabsf(x - BR_TOWER_W) < 6) continue;
        float yd = bridgeY(x) - 1.3f, yc = cableY(x);
        if (yc < yd + 2.2f || mouth(s, x)) continue;
        float zd = BR_Z + s * std::min(cableZ(x), 14.1f);
        m.st = rope;
        if (!fine) {
          strip(m, {x, yd, zd}, {x, yc, BR_Z + s * cableZ(x)}, {0, 0, s}, .22f);
          continue;
        }
        for (float o : {-.32f, .32f})
          for (float c : {-CAB_GAP, CAB_GAP})
            if (c * o > 0) strut(m, {x + o, yd, zd + s * c * .4f}, {x + o, yc, BR_Z + s * (cableZ(x) + c)}, .075f, .075f);
        m.st = band;
        for (float c : {-CAB_GAP, CAB_GAP}) {
          vec3 q = P(x, s, c), d = norm(P(x + .5f, s, c) - P(x - .5f, s, c));
          m.cyl(q - d * .45f, q + d * .45f, CAB_R + .07f, CAB_R + .07f, 10);
        }
      }
    }
  }
  
  void anchorages(float x0, float x1, bool fine) {
    MB m = mb();
    Finish st = S(0xb0a690, M_STONE, .9f, 0, .7f), tr = S(0xc2b8a2, M_STONE, .85f, 0, 1);
    const float E0 = -477, E1 = -454.5f;
    if (E1 >= x0 && E1 < x1) {
      float top = bridgeY(-466) - 1.4f, z0 = BR_Z - 17.5f, z1 = BR_Z + 17.5f, a = -471.2f, b = -461.8f, sp = 4.4f, cr = 8.6f;
      m.st = st;
      m.bbox({E0, -4, z0}, {a, top, z1}, 4);
      m.bbox({b, -4, z0}, {E1, top, z1}, 4);
      m.st = tr;
      m.bbox({E0 - .35f, top - 1.6f, z0 - .35f}, {E1 + .35f, top, z1 + .35f});
      m.bbox({E0 - .3f, 0, z0 - .3f}, {a, 1.4f, z1 + .3f}, 2);
      m.bbox({b, 0, z0 - .3f}, {E1 + .3f, 1.4f, z1 + .3f}, 1);
      const int N = fine ? 12 : 5;
      auto A = [&](int i) {
        float t = PI * i / N;
        return vec2{(a + b) * .5f - (b - a) * .5f * cosf(t), sp + (cr - sp) * sinf(t)};
      };
      for (int i = 0; i < N; i++) {
        vec2 p = A(i), q = A(i + 1);
        m.st = st;
        for (float z : {z0, z1}) m.quad({p.x, p.y, z}, {q.x, q.y, z}, {q.x, top, z}, {p.x, top, z});
        m.quad({p.x, p.y, z1}, {q.x, q.y, z1}, {q.x, q.y, z0}, {p.x, p.y, z0});
        if (fine) {
          m.st = tr;
          for (float z : {z0 - .12f, z1 + .12f}) {
            vec2 c{(a + b) * .5f, sp};
            vec2 u = p + norm(p - c) * .8f, v = q + norm(q - c) * .8f;
            m.quad({p.x, p.y, z}, {q.x, q.y, z}, {v.x, v.y, z}, {u.x, u.y, z});
          }
        }
      }
      for (float s : {-1.f, 1.f}) {
        float zc = BR_Z + s * 14.8f;
        m.st = tr;
        m.bbox({E0 + 6, top, zc - 2.6f}, {E1, top + 3.4f, zc + 2.6f});
        m.bbox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f});
        if (fine) solidBox({CAB_E + .5f, top, zc - 2.0f}, {E1 - .6f, top + 5.4f, zc + 2.0f}, SF_CONCRETE);
      }
      if (!fine) return;
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(CAB_E);
        m.st = tr;
        m.bbox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
        solidBox({CAB_E - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_E + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
      }
      solidBox({E0, -9, z0}, {a, top, z1}, SF_CONCRETE);
      solidBox({b, -9, z0}, {E1, top, z1}, SF_CONCRETE);
      solidBox({a, cr - .6f, z0}, {b, top, z1}, SF_CONCRETE);
      m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
      for (float z = z0 + 5; z < z1; z += 8) m.box({(a + b) * .5f, cr - .2f, z}, {.5f, .06f, .12f});
      for (float s : {-1.f, 1.f})
        if (s > 0) sign({E1 + .34f, 14, BR_Z + 7.5f}, {0, 0, -15}, {0, 2.6f, 0}, tLine[2]);
    }
    if (CAB_W - 8 >= x0 && CAB_W - 8 < x1)
      for (float s : {-1.f, 1.f}) {
        float y = bridgeY(CAB_W), zc = BR_Z + s * 15.2f;
        m.st = st;
        m.bbox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 3.6f, zc + 3.2f});
        m.st = tr;
        m.bbox({CAB_W - 20.3f, y + 3.6f, zc - 2.7f}, {CAB_W - .2f, y + 4.1f, zc + 3.5f});
        m.bbox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f});
        if (fine) {
          solidBox({CAB_W - 20, 2, zc - 2.4f}, {CAB_W - .5f, y + 4.1f, zc + 3.2f}, SF_CONCRETE);
          solidBox({CAB_W - 3, y - 1.2f, BR_Z + s * 14.3f - 1.6f}, {CAB_W + 3, y + .17f, BR_Z + s * 14.3f + 1.6f}, SF_CONCRETE);
        }
      }
    if (BR_X2 >= x0 && BR_X2 < x1) {
      m.st = st;
      m.bbox({BR_X2 - 3, 10, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, bridgeY(BR_X2 + 3) - 1.2f, BR_Z + BR_OUT + 1});
      if (fine) solidBox({BR_X2 - 3, 2, BR_Z - BR_OUT - 1}, {BR_X2 + 3.5f, NJ_Y - 1.2f, BR_Z + BR_OUT + 1}, SF_CONCRETE);
    }
    for (float x : {-1290.f + 26, -1330.f})
      if (x >= x0 && x < x1) {
        float y = bridgeY(x) - 6.9f, g = x > NJ_SHORE ? RIVERBED : terrainY(x, BR_Z) - 1;
        for (float s : {-1.f, 1.f}) {
          m.st = tr;
          m.bbox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, 12);
          if (fine) solidBox({x - 2, g, BR_Z + s * 11 - 2}, {x + 2, y, BR_Z + s * 11 + 2}, SF_CONCRETE);
        }
        m.st = tr;
        m.bbox({x - 2.3f, y - 2.2f, BR_Z - 13.4f}, {x + 2.3f, y, BR_Z + 13.4f});
      }
  }
  void bridgeFar(float x0, float x1) {
    Way w = deckWay(x0, x1);
    size_t n = w.p.size() - 1;
    MB m = mb();
    ribbon(w, 0, n, -BR_HW, BR_HW, 0, S(0x3a3a3c, M_ASPHALT, .9f));
    wall(w, 0, n, 0, .26f, 0, .84f, S(0xb9b2a4, M_STONE, .85f, 0, 1), S(0xc6c0b2, M_STONE));
    for (size_t i = 0; i < n; i++) {
      vec3 a = w.p[i], b = w.p[i + 1];
      m.st = S(STEEL2, M_METAL, .55f);
      m.quad(a + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, -BR_OUT}, b + vec3{0, -1.1f, BR_OUT}, a + vec3{0, -1.1f, BR_OUT});
      for (float s : {-1.f, 1.f}) {
        if (mouth(s, (a.x + b.x) * .5f)) continue;
        ribbon(w, i, i + 1, std::min(-s * 10.f, -s * BR_OUT), std::max(-s * 10.f, -s * BR_OUT), .17f, S(0xb0a898, M_SIDEWALK, .9f));
        vec3 f{0, 0, s * BR_OUT};
        m.st = S(STEEL, M_METAL, .5f);
        m.quad(a + f + vec3{0, -1.5f, 0}, b + f + vec3{0, -1.5f, 0}, b + f + vec3{0, .5f, 0}, a + f + vec3{0, .5f, 0});
      }
    }
    for (float tx : {BR_TOWER_E, BR_TOWER_W})
      if (tx >= x0 && tx < x1) tower(tx, false);
    under(x0, x1, false);
    cables(x0, x1, false);
    anchorages(x0, x1, false);
  }
  // ---- the interchange beside the eastern tower ----
  // Builds the parts of the three ramps whose middle lies between z0 and z1.
  void ramps(float z0, float z1, bool fine) {
    const Way wy[3] = {Way(rampUp()), Way(rampOff()), Way(rampOn())};
    const float hw[3] = {RAMP_HW, SPUR_HW, SPUR_HW};
    const Finish conc = S(0xb4ac9c, M_STONE, .85f, 0, 1), cap = S(0xc4bdae, M_STONE, .8f, 0, 1), road = S(0x3a3a3c, M_ASPHALT, .9f);
    MB m = mb();
    for (int k = 0; k < 3; k++) {
      const Way &w = wy[k];
      size_t n = w.p.size() - 1;
      std::vector<vec3> edge[2];
      auto flush = [&](int e) {
        if (edge[e].size() > 1) rail(edge[e], SF_CONCRETE, "Ramp Parapet");
        edge[e].clear();
      };
      for (size_t i = 0; i < n; i++) {
        vec3 a = w.p[i], b = w.p[i + 1], c = (a + b) * .5f;
        auto E = [&](size_t j, float o, float up = 0) {
          vec3 q = w.off(j, o, up), q0 = w.p[j];
          if (k) q.y += (bridgeY(q.x) - bridgeY(q0.x)) * (1 - smooth(BR_HW + 4, BR_HW + 16, fabsf(q0.z - BR_Z))) * (q0.y > bridgeY(q0.x) - 6 ? 1.f : 0.f);
          return q;
        };
        if (k == 0 && c.x > avX(A12) - 13) continue;
        if (c.z < z0 || c.z >= z1) {
          if (fine) {
            flush(0);
            flush(1);
          }
          continue;
        }
        float H = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, a.z)),
              H2 = hw[k] + (k ? 0.f : 1.5f * smooth(RAMP_FORK.z + 30, RAMP_FORK.z + 4, b.z)), dz = fabsf(c.z - BR_Z);
        bool rim = dz < BR_OUT && c.y > bridgeY(c.x) - 3;
        if (!rim) {
          m.st = road;
          m.quad(E(i, H, .008f), E(i + 1, H2, .008f), E(i + 1, -H2, .008f), E(i, -H, .008f));
        }
        if (fine && !(rim && dz + H * .7f < BR_HW)) {
          if (k && dz < 26)
            for (float o : {-1.f, 0.f, 1.f}) slope(E(i, o * H * .667f), E(i + 1, o * H * .667f), H / 3 + .1f, 1.1f, 0, SF_ASPHALT, false, .2f);
          else
            slope(a, b, H, c.y < 3 ? 4.f : 1.1f, 0, SF_ASPHALT, false, .3f);
        }
        m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
        m.quad(E(i, -H * .7f, -1.5f), E(i + 1, -H2 * .7f, -1.5f), E(i + 1, H2 * .7f, -1.5f), E(i, H * .7f, -1.5f));
        for (float s : {-1.f, 1.f}) m.quad(E(i, s * H * .7f, -1.5f), E(i + 1, s * H2 * .7f, -1.5f), E(i + 1, s * H2, -.35f), E(i, s * H, -.35f));
        for (int e = 0; e < 2; e++) {  // parapets, left out where another road runs through them
          float o = (e ? 1 : -1) * (H + .05f), o2 = (e ? 1 : -1) * (H2 + .05f);
          vec3 q = c + (w.s[i] + w.s[i + 1]) * (o * .5f);
          bool skip = (fabsf(q.z - BR_Z) < BR_OUT + .1f && q.y > bridgeY(q.x) - 3) || q.x > SHORE_W + 14;
          for (int j = 0; j < 3 && !skip; j++)
            if (j != k) {
              float y, d = wy[j].dist(q, &y);
              skip = d < hw[j] + (c.z < RAMP_FORK.z - 8 && dz > 40 ? 1.f : .1f) && fabsf(y - q.y) < 2.5f;
            }
          if (skip) {
            if (fine) flush(e);
            continue;
          }
          vec3 A = E(i, o), B = E(i + 1, o2);
          m.st = conc;
          Way ww({A, B});
          wall(ww, 0, 1, 0, .28f, -.4f, .82f, conc, cap);
          if (fine) {
            slope(A, B, .14f, .5f, .82f, SF_CONCRETE, true, .06f);
            if (edge[e].empty()) edge[e].push_back(A + vec3{0, .83f, 0});
            edge[e].push_back(B + vec3{0, .83f, 0});
          }
        }
        if (c.y < 3.2f && k == 0) {
          m.st = conc;
          for (float s : {-1.f, 1.f}) {
            vec3 A = w.off(i, s * H), B = w.off(i + 1, s * H);
            m.quad({A.x, -6, A.z}, {B.x, -6, B.z}, B, A);
          }
        }
        if ((int)((w.d[i + 1] + 10) / 24) != (int)((w.d[i] + 10) / 24)) {
          if (c.y > 3.2f && dz > 15 && dz < 400) {
            float gy = c.x > SHORE_W ? 0 : RIVERBED;
            m.st = conc;
            m.cyl({c.x, gy, c.z}, {c.x, c.y - 2.6f, c.z}, 1.0f, .9f, fine ? 14 : 6, false);
            vec3 r = norm(flat(w.s[i])) * (H * .72f);
            vec3 t{0, c.y - 2.0f, 0};
            vec3 f = flat(c);
            strut(m, f + t - r, f + t + r, 1.7f, 1.1f, true);
            m.st = S(0x8c8678, M_STONE, .9f, 0, 1);
            m.cyl({c.x, gy, c.z}, {c.x, std::max(gy + 1, WATER_Y + 1.2f), c.z}, 1.9f, 1.8f, fine ? 14 : 6);
            if (fine) solid(SOL_CYL, {c.x, 0, c.z}, {1.05f, 0, 1.05f}, 0, gy, c.y - 1.2f, c.y - 1.2f, SF_CONCRETE);
          }
        }
      }
      if (!fine) continue;
      flush(0);
      flush(1);
    }
    if (!fine) return;
    for (int k = 0; k < 3; k++) {  // paint and lamps, cut to this tile
      const Way &w = wy[k];
      for (float s = k ? 12.f : 32.f; s + 6 < w.len_; s += 6) {
        vec3 dr, c = w.at(s + 3, &dr), rt = norm(vec3{-dr.z, 0, dr.x});
        if (c.z < z0 || c.z >= z1) continue;
        auto open = [&](float q) {
          for (int j = 0; j < 3; j++)
            if (j != k && wy[j].dist(c + rt * (q * (hw[k] - .35f))) < hw[j]) return false;
          return true;
        };
        if (k == 0)
          for (float q : {-.13f, .13f}) stripe(w, s, s + 6, q, .1f, 0xd8a81c, 0, 0, .022f);
        for (float q : {-1.f, 1.f})
          if ((fabsf(c.z - BR_Z) > 20 || c.y < 24) && open(q)) stripe(w, s, s + 6, q * (hw[k] - .35f), .1f, 0xe8e4d8, 0, 0, .022f);
      }
      for (float s = 40; s < w.len_ - 20; s += 32) {
        vec3 d, c = w.at(s, &d);
        if (c.z < z0 || c.z >= z1 || c.y < 2 || fabsf(c.z - BR_Z) < 24 || fabsf(c.z - RAMP_FORK.z) < 27) continue;
        vec3 r{-d.z, 0, d.x};
        r = norm(r);
        vec3 q = c + r * (hw[k] + .05f);
        prop(PR_LAMP, {q.x, c.y + .66f, q.z}, atan2f(-r.z, -r.x));
      }
    }
    if (RAMP_FORK.z - 20 >= z0 && RAMP_FORK.z - 20 < z1) {
      vec3 c{-497.45f, RAMP_FORK.y + .5f, RAMP_FORK.z - 20};
      m.st = S(0xf2b01a, M_PLAIN, .5f);
      for (int i = 0; i < 5; i++) m.cyl({c.x, c.y - .5f, c.z - i * .72f}, {c.x, c.y + .5f, c.z - i * .72f}, .34f, .34f, 12);
      solidBox({c.x - .4f, c.y - .5f, c.z - 3.3f}, {c.x + .4f, c.y + .5f, c.z + .4f}, SF_METAL, true);
      m.st = S(0x8f999c, M_METAL, .5f, 0, .4f);
      m.cyl({c.x, c.y, c.z - 3.6f}, {c.x, c.y + 4.4f, c.z - 3.6f}, .09f, .09f, 8, false);
      roadSignBoard({c.x - 2.1f, c.y + 2.6f, c.z - 3.5f}, {4.2f, 0, 0}, 1.8f, tGreen[8], .06f);
      solid(SOL_CYL, {c.x, 0, c.z - 3.6f}, {.1f, 0, .1f}, 0, c.y, c.y + 4.4f, c.y + 4.4f, SF_METAL, true);
    }
  }
  
  static constexpr float PROM = -466, KERB12 = -453;
  static float bikeX(float z) { return lerpM(-457.4f, -466.5f, smooth(58, 26, fabsf(z - BR_Z))); }  // the bike path swings through the arch of the anchorage
  // Timber-edged pier from the bulkhead west to x1. Solid down to the riverbed, so a swimmer meets a wall and looks for a ladder.
  void pier(float x0, float x1, float z0, float z1, bool fine, Finish top, float y = CURB, bool curb = true) {
    MB m = mb();
    m.st = top;
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
    m.st = S(0x6b6154, M_STONE, .9f, 0, .6f);
    m.bbox({x0, y - .9f, z0}, {x1, y - .001f, z1}, 12);
    m.st = S(0x14171a, M_PLAIN, .95f);
    m.bbox({x0 + 1.1f, RIVERBED, z0 + 1.1f}, {x1 - 1.1f, y - .9f, z1 - 1.1f}, 12);
    if (!fine) return;
    solidBox({x0, RIVERBED, z0}, {x1, y, z1}, SF_CONCRETE);
    m.st = S(0x4a3c30, M_WOOD, .9f, 0, .6f);
    for (float z : {z0 + .25f, z1 - .25f})
      for (float x = x0 + 1.5f; x < x1; x += 4.5f) m.cyl({x, RIVERBED + 4, z}, {x, y - .85f, z}, .22f, .2f, 7, false);
    for (float z = z0 + 3; z < z1; z += 4) m.cyl({x0 + .25f, RIVERBED + 4, z}, {x0 + .25f, y - .85f, z}, .22f, .2f, 7, false);
    if (curb) {
      const Finish tim = S(0x5c4a38, M_WOOD, .85f, 0, .5f);
      auto beam = [&](vec3 lo, vec3 hi) {
        MB q = mb();
        q.st = tim;
        q.bbox(lo, hi, 4);
        solidBox(lo, hi, SF_WOOD, true);
      };
      beam({x0, y, z0}, {x1 - .3f, y + .3f, z0 + .3f});
      beam({x0, y, z1 - .3f}, {x1 - .3f, y + .3f, z1});
      beam({x0, y, z0}, {x0 + .3f, y + .3f, z1});
      rail({{x1, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z0 + .15f}, {x0 + .15f, y + .31f, z1 - .15f}, {x1, y + .31f, z1 - .15f}}, SF_WOOD, "Stringpiece");
    }
    m.st = S(0x2c2e30, M_METAL, .6f);
    for (float z : {z0 + .8f, z1 - .8f})
      for (float x = x0 + 5; x < x1 - 2; x += 16) {
        m.cyl({x, y, z}, {x, y + .5f, z}, .17f, .14f, 10, false);
        m.cyl({x, y + .5f, z}, {x, y + .62f, z}, .25f, .25f, 10);
      }
    for (float x : {x0 + 9, (x0 + x1) * .5f}) {
      ladder({x, WATER_Y, z0}, -PI / 2, y - WATER_Y);
      ladder({x + 6, WATER_Y, z1}, PI / 2, y - WATER_Y);
    }
  }
  // A pile that is all that is left of a pier.
  void stumps(float x0, float x1, float z0, float z1, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    if (!fine) x1 = std::min(x1, x0 + 70);
    for (float x = x0; x < x1; x += 4.4f)
      for (float z = z0; z < z1; z += 3.6f) {
        if (r.chance(.24f)) continue;
        float h = r.r(-1.7f, .7f), a = r.r(-.16f, .16f);
        vec3 q{x + r.r(-.4f, .4f), 0, z + r.r(-.4f, .4f)};
        m.st = S(rgb(0x4c4034) * r.r(.7f, 1.15f), M_WOOD, .95f, 0, .7f);
        m.cyl({q.x, WATER_Y - 1.4f, q.z}, {q.x + a, h, q.z + a}, .2f, .17f, fine ? 8 : 3, fine);
        if (fine) solid(SOL_CYL, q, {.2f, 0, .2f}, 0, RIVERBED, h, h, SF_WOOD, true);
      }
  }
  // Long shed with a shallow roof along x. Doors on the shore end; windows down both sides.
  void shed(float x0, float x1, float z0, float z1, float y, float h, unsigned wall, unsigned roof, bool fine, bool flat_ = false) {
    MB m = mb();
    m.st = S(wall, M_CORRUGATE, .8f);
    m.bbox({x0, y, z0}, {x1, y + h, z1}, 12);
    float zc = (z0 + z1) * .5f, rise = flat_ ? 0 : (z1 - z0) * .11f;
    m.st = S(roof, M_ROOF, .9f);
    if (flat_)
      m.quad({x0, y + h, z1}, {x1, y + h, z1}, {x1, y + h, z0}, {x0, y + h, z0});
    else {
      const float e = .8f;
      m.quad({x0 - e, y + h - .1f, z1 + e}, {x1 + e, y + h - .1f, z1 + e}, {x1 + e, y + h + rise, zc}, {x0 - e, y + h + rise, zc});
      m.quad({x1 + e, y + h - .1f, z0 - e}, {x0 - e, y + h - .1f, z0 - e}, {x0 - e, y + h + rise, zc}, {x1 + e, y + h + rise, zc});
      m.st = S(wall, M_CORRUGATE, .8f);
      m.quad({x1, y + h, z1}, {x1, y + h, z0}, {x1, y + h + rise, zc}, {x1, y + h, z1});
      m.quad({x0, y + h, z0}, {x0, y + h, z1}, {x0, y + h + rise, zc}, {x0, y + h, z0});
    }
    int n = std::max(1, (int)((x1 - x0) / 7));
    panes({x0, y, z1}, {1, 0, 0}, {0, 0, 1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0);
    panes({x1, y, z0}, {-1, 0, 0}, {0, 0, -1}, x1 - x0, n, 1, 4.6f, 1.7f, h - 3.0f, 3, (int)x0 + 3);
    if (!fine) return;
    solidBox({x0, y - 1, z0}, {x1, y + h, z1}, SF_METAL);
    if (rise > 0)
      for (float s : {-1.f, 1.f})
        solid(SOL_WEDGE, {(x0 + x1) * .5f, 0, zc + s * (z1 - z0) * .25f}, {(z1 - z0) * .25f, 0, (x1 - x0) * .5f}, s * -PI / 2, y + h - .3f, y + h, y + h + rise,
              SF_METAL);
    m.st = S(0x55595a, M_METAL, .6f);
    for (int i = 0; i <= n; i++) {
      float x = lerpM(x0, x1, (float)i / n);
      for (float s : {-1.f, 1.f}) m.box({x, y + h * .5f, (s < 0 ? z0 : z1) + s * .08f}, {.12f, h * .5f, .08f}, 12);
    }
    for (float s : {-1.f, 1.f}) m.box({(x0 + x1) * .5f, y + .5f, (s < 0 ? z0 : z1) + s * .05f}, {(x1 - x0) * .5f, .5f, .05f}, 4);
  }
  // Roll-up doors in a wall. o: foot of the wall, r: along, n: out.
  void docks(vec3 o, vec3 r, vec3 n, float w, int k, float dw, float dh, int tag = -1) {
    MB m = facade(o, r, n);
    for (int i = 0; i < k; i++) {
      float x = (i + .5f) * w / k - dw * .5f;
      rollGate(m, x, 0, dw, dh, tGate, tag < 0 ? -1 : tag + i);
      m.st = S(0xd8a81c, M_PAINT, .7f);
      m.bbox({x - .22f, 0, .02f}, {x - .08f, 1.1f, .14f}, 16);
      m.bbox({x + dw + .08f, 0, .02f}, {x + dw + .22f, 1.1f, .14f}, 16);
    }
  }
  void say(int k, vec3 a, vec3 r, float h, float emis = .05f) { sign(a, r, {0, h, 0}, tSay[k], emis); }
  void lawn(float x0, float x1, float z0, float z1, float y) {
    MB m = mb();
    m.st = S(0x64763e, M_GRASS, .9f);
    m.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0});
  }
  // Leafy crown for planting in numbers: a few hundred vertices near, one blob far away.
  void grove(float x, float y, float z, float h, unsigned leaf, int seed, bool fine) {
    Rng r(seed);
    MB m = mb();
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    m.cyl({x, y - .4f, z}, {x + r.r(-.2f, .2f), y + h * .5f, z}, h * .028f, h * .016f, fine ? 7 : 4, false);
    vec3 c{x, y + h * .66f, z}, lc = rgb(leaf) * r.r(.8f, 1.1f);
    if (!fine) {
      m.crown(c, {h * .27f, h * .34f, h * .27f}, lc * .9f, (float)seed);
      return;
    }
    for (int b = 0; b < 4; b++) {
      float a = TAU * b / 4 + r.r(0, 1);
      m.cyl({x, y + h * r.r(.3f, .45f), z}, {x + cosf(a) * h * .16f, y + h * .66f, z + sinf(a) * h * .16f}, h * .012f, h * .006f, 5, false);
    }
    for (int i = 0; i < 130; i++) {
      vec3 d = r.dir(), t = c + vec3{d.x * h * .27f, d.y * h * .34f, d.z * h * .27f} * r.r(.32f, 1.05f), n = norm(d + r.dir() * .7f),
           u = norm(cross(n, r.dir())), w = cross(n, u);
      float s = h * r.r(.055f, .090f);
      m.st = S(lc * r.r(.65f, 1.2f), M_LEAF, .85f);
      vec2 o{(float)r.i(9), (float)r.i(9)};
      uint32_t k = m.vert(t - u * s - w * s, d, o);
      m.vert(t + u * s - w * s, d, {o.x + 1, o.y});
      m.vert(t + u * s + w * s, d, {o.x + 1, o.y + 1});
      m.vert(t - u * s + w * s, d, {o.x, o.y + 1});
      m.tri(k, k + 1, k + 2);
      m.tri(k, k + 2, k + 3);
    }
    solid(SOL_CYL, {x, 0, z}, {.2f, 0, .2f}, 0, y - .5f, y + 3, y + 3, SF_WOOD, true);
  }
  static unsigned fall(Rng &r) {
    static const unsigned c[] = {0x5f7a30, 0x6c8232, 0xb79a2a, 0xc8761c, 0xa8481f, 0x4f6e2c, 0xd0a030};
    return c[r.i(7)];
  }
  // Swept-wing carrier jet, nose +x. kind: 0 twin-tail fighter, 1 single-tail attack plane.
  void jet(vec3 p, float yaw, int kind, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish sk = S(kind ? 0xb8bec0 : 0x8f999e, M_METAL, .55f), dk = S(0x4a5256, M_METAL, .6f);
    int seg = fine ? 14 : 6;
    m.st = sk;
    lathe(m, {-6.5f, 2.0f, 0}, {1, 0, 0}, {{.55f, 0}, {.8f, 1.2f}, {.95f, 4}, {.95f, 8}, {.72f, 11}, {.34f, 13.6f}, {.02f, 15}}, seg);
    m.st = dk;
    lathe(m, {-6.5f, 2.0f, 0}, {-1, 0, 0}, {{.55f, 0}, {.42f, .5f}, {.02f, .52f}}, seg);
    m.st = sk;
    for (float s : {-1.f, 1.f}) {
      m.st = sk;
      auto Q = [&](float x, float y, float z) { return vec3{x, y, z * s}; };
      plate(m, Q(2.6f, 2.0f, .7f), Q(-1.6f, 1.95f, 5.4f), Q(-3.3f, 1.95f, 5.4f), Q(-3.6f, 2.0f, .7f), .14f);
      plate(m, Q(-4.2f, 2.05f, .6f), Q(-6.0f, 2.05f, 2.9f), Q(-7.2f, 2.05f, 2.9f), Q(-6.7f, 2.05f, .6f), .1f);
      if (!kind) {
        plate(m, Q(-3.4f, 2.5f, .75f), Q(-5.6f, 5.0f, 1.25f), Q(-6.7f, 5.0f, 1.25f), Q(-6.0f, 2.5f, .75f), .1f);
        m.st = dk;
        m.box(Q(1.2f, 1.75f, 1.05f), {2.4f, .5f, .32f});
        m.st = sk;
      }
      if (fine) {
        m.st = S(0xe8e4d8, M_PLAIN, .6f);
        m.cyl(Q(-3.4f, 1.75f, 3.4f), Q(.2f, 1.75f, 3.4f), .12f, .1f, 8);
        m.st = S(0x2a2c2e, M_METAL, .5f);
        m.cyl(Q(-1.8f, .5f, 1.2f), Q(-1.8f, 1.6f, .7f), .07f, .07f, 6, false);
        m.st = S(0x141414, M_RUBBER, .9f);
        m.cyl(Q(-1.8f, .38f, 1.05f), Q(-1.8f, .38f, 1.35f), .38f, .38f, 14);
      }
    }
    m.st = sk;
    if (kind) plate(m, {-3.2f, 2.8f, .06f}, {-6.0f, 5.6f, .06f}, {-7.1f, 5.6f, .06f}, {-6.4f, 2.8f, .06f}, .12f);
    m.st = S(0x2a3a40, M_METAL, .12f, 0, .9f);
    m.ball({4.6f, 2.72f, 0}, {1.5f, .52f, .48f}, fine ? 14 : 6, fine ? 8 : 4);
    m.st = dk;
    m.cyl({5.2f, .3f, 0}, {5.0f, 1.5f, 0}, .08f, .08f, 6, false);
    if (fine) {
      m.st = S(0x141414, M_RUBBER, .9f);
      m.cyl({5.2f, .3f, -.12f}, {5.2f, .3f, .12f}, .3f, .3f, 14);
      vec3 f = yawDir(yaw);
      solid(SOL_BOX, p + f * .8f, {7.2f, 0, .95f}, yaw, p.y, p.y + 2.9f, p.y + 2.9f, SF_METAL, true);
      solid(SOL_BOX, p - f * 1.6f, {2.4f, 0, 5.2f}, yaw, p.y + 1.7f, p.y + 2.0f, p.y + 2.0f, SF_METAL, true);
    }
  }
  void helicopter(vec3 p, float yaw, unsigned c, unsigned trim, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(c, M_CARPAINT, .25f);
    int s = fine ? 18 : 8;
    m.ball({.4f, 1.75f, 0}, {2.3f, 1.15f, 1.05f}, s, s / 2);
    m.st = S(trim, M_CARPAINT, .3f);
    m.cyl({-1.4f, 2.1f, 0}, {-6.4f, 2.5f, 0}, .42f, .14f, s / 2, false);
    plate(m, {-5.9f, 2.4f, .05f}, {-7.2f, 4.0f, .05f}, {-7.7f, 4.0f, .05f}, {-6.6f, 2.4f, .05f}, .1f);
    m.st = S(0x1c2a30, M_METAL, .08f, 0, 1);
    m.ball({1.25f, 1.85f, 0}, {1.55f, .88f, .97f}, s, s / 2);
    m.st = S(0x2a2c2e, M_METAL, .5f);
    m.cyl({0, 2.8f, 0}, {0, 3.35f, 0}, .14f, .1f, 8);
    for (int k = 0; k < 4; k++) {
      float a = k * PI / 2 + .5f;
      vec3 d{cosf(a), 0, sinf(a)};
      strut(m, {d.x * .2f, 3.3f, d.z * .2f}, {d.x * 5.4f, 3.16f, d.z * 5.4f}, .3f, .035f);
    }
    if (!fine) return;
    m.cyl({-6.9f, 3.0f, .2f}, {-6.9f, 3.0f, .26f}, .85f, .85f, 16);
    for (float q : {-1.05f, 1.05f}) {
      m.cyl({-1.7f, .08f, q}, {2.1f, .08f, q}, .055f, .055f, 7);
      m.cyl({2.1f, .08f, q}, {2.5f, .3f, q}, .055f, .04f, 7);
      for (float x : {-1.f, 1.1f}) m.cyl({x, .08f, q}, {x, .95f, q * .6f}, .045f, .045f, 6, false);
    }
    solid(SOL_BOX, p + yawDir(yaw) * .3f, {2.2f, 0, 1.0f}, yaw, p.y, p.y + 2.8f, p.y + 2.8f, SF_METAL, true);
    solid(SOL_BOX, p - yawDir(yaw) * 4.4f, {2.6f, 0, .25f}, yaw, p.y + 1.7f, p.y + 2.7f, p.y + 2.7f, SF_METAL, true);
  }
  // Passenger boat with glazed decks, bow +x, stern at p. decks: how many; name: sign on its side, or -1.
  void tourBoat(vec3 p, float yaw, float L, float B, int decks, unsigned hullC, unsigned band_, int name, bool fine) {
    MB m = mb();
    m.X = mAt(p, yaw);
    Finish wh = S(0xeeece4, M_PLAIN, .45f);
    float y = .1f;
    hull(m, L, B, y + .5f, 2.4f, S(hullC, M_CARPAINT, .4f), 0x5a1e18, fine ? 14 : 7, .6f, .8f, .86f);
    m.st = S(0x8a8f8e, M_PLAIN, .8f);
    deckTop(m, L, B, y, .6f, .86f, 0, fine ? 12 : 6);
    float a = L * .06f, b = L * .74f, w = B * .5f - .55f;
    for (int d = 0; d < decks; d++) {
      float y0 = y + d * 2.6f, k = d * .8f;
      m.st = wh;
      m.bbox({a + k, y0, -w}, {b - k * 2, y0 + .85f, w}, 4);
      m.bbox({a + k - .4f, y0 + 2.35f, -w - .25f}, {b - k * 2 + .6f, y0 + 2.6f, w + .25f});
      m.st = S(band_, M_PLAIN, .5f);
      m.bbox({a + k, y0 + .85f, -w - .02f}, {b - k * 2, y0 + 1.0f, w + .02f}, 12);
      for (int s = 0; s < 2; s++) {
        MB q = facade(xform(m.X, {s ? b - k * 2 : a + k, y0 + 1, s ? -w : w}), xdir(m.X, {s ? -1.f : 1.f, 0, 0}), xdir(m.X, {0, 0, s ? -1.f : 1.f}));
        q.st = S(0xffffff, M_WINDOW, .1f);
        float l = b - a - 3 * k;
        q.quadUV({0, 0, 0}, {l, 0, 0}, {l, 1.36f, 0}, {0, 1.36f, 0}, {s * 40.f + d * 13, 1, s * 40.f + d * 13 + l, 2.36f});
        q.st = wh;
        if (fine)
          for (float x = 0; x <= l; x += 2.4f) q.bbox({x - .07f, 0, 0}, {x + .07f, 1.36f, .05f}, 16);
      }
      m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
      m.quad({b - k * 2, y0 + 1, w}, {b - k * 2, y0 + 1, -w}, {b - k * 2, y0 + 2.36f, -w}, {b - k * 2, y0 + 2.36f, w});
      m.quad({a + k, y0 + 1, -w}, {a + k, y0 + 1, w}, {a + k, y0 + 2.36f, w}, {a + k, y0 + 2.36f, -w});
    }
    float yt = y + decks * 2.6f;
    m.st = wh;
    m.bbox({b * .55f, yt, -1.6f}, {b * .55f + 3.4f, yt + 1, 1.6f}, 4);
    m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
    m.bbox({b * .55f + .05f, yt + 1, -1.55f}, {b * .55f + 3.35f, yt + 1.7f, 1.55f}, 12);
    m.st = wh;
    m.bbox({b * .55f - .3f, yt + 1.7f, -1.9f}, {b * .55f + 3.8f, yt + 1.9f, 1.9f});
    m.cyl({b * .5f, yt, 0}, {b * .5f, yt + 4.6f, 0}, .07f, .04f, 6, false);
    if (name >= 0)
      for (int s = 0; s < 2; s++) {
        float w2 = L * .44f;
        decal(m, {s ? a + L * .56f : a + L * .12f, -1.25f, s ? -B * .5f - .06f : B * .5f + .06f}, {s ? -w2 : w2, 0, 0}, {0, w2 * .115f, 0}, tSay[name]);
      }
    if (!fine) return;
    m.st = S(0xb8bcbc, M_METAL, .4f, 0, .7f);
    for (float s : {-1.f, 1.f})
      for (float h : {.5f, 1.f}) {
        m.cyl({a + decks * .8f, yt + h, s * w}, {b - decks * 1.6f, yt + h, s * w}, .025f, .025f, 5, false);
        if (h > .9f)
          for (float x = a + decks * .8f; x < b - decks * 1.6f; x += 2) m.cyl({x, yt, s * w}, {x, yt + 1, s * w}, .02f, .02f, 5, false);
      }
    hullSolid(p, yaw, L, B, y, SF_METAL);
    vec3 f = yawDir(yaw);
    solid(SOL_BOX, p + f * ((a + b) * .5f), {(b - a) * .5f, 0, w}, yaw, y, yt, yt, SF_METAL);
  }
  void container(MB &m, vec3 lo, bool alongX, unsigned c, int tag, float L = 12.2f) {
    vec3 h = alongX ? vec3{L * .5f, 1.3f, 1.22f} : vec3{1.22f, 1.3f, L * .5f}, q = lo + vec3{alongX ? L * .5f : 1.22f, 1.3f, alongX ? 1.22f : L * .5f};
    m.st = S(c, M_CORRUGATE, .7f);
    m.box(q, h, 4);
    if (tag >= 0) {
      float s = tag & 1 ? 1.f : -1.f, w = 6;
      if (alongX)
        decal(m, {q.x - s * w * .5f, lo.y + .7f, q.z + s * 1.235f}, {s * w, 0, 0}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
      else
        decal(m, {q.x + s * 1.235f, lo.y + .7f, q.z + s * w * .5f}, {0, 0, -s * w}, {0, w * .2f, 0}, tSay[32 + (tag >> 1) % 6]);
    }
  }

  // USS Vigilance: flight deck 15 m above the river, reached by a long ramp from the pier; a stunt jump over the bow.
