// ---- IFONE. A two-leaf handset, drawn into the same picture as the live city. ----
namespace IFoneCase {
struct Body {
  struct Vertex { vec3 p,n,c; vec2 uv; float mat; };
  std::vector<Vertex> v;
  std::vector<uint32_t> i;
  uint32_t put(vec3 p, vec3 n, vec3 color, int material=4, vec2 uv={0,0}) {
    v.push_back({p,n,color,uv,(float)material});
    return (uint32_t)v.size()-1;
  }
  bool indexed = false;
  void tri(uint32_t a,uint32_t b,uint32_t c) {
    if (!indexed) i.insert(i.end(), {a, b, c});
  }
  void quad(uint32_t a,uint32_t b,uint32_t c,uint32_t d) {tri(a,b,c);tri(a,c,d);}
};

// Millimetres in the phone's frame. The right leaf is fixed in the right hand. The cover
// turns on a spindle slightly above the glass, leaving room for the two bezels when shut.
struct Chassis {
  Body &m;
  // A machined profile, with independent radii at the two ends of the folding display.
  void plate(float x0, float x1, float y0, float y1, float z0, float z1, float rl, float rr, float bevel, vec3 c, int surface,
             int back = -1, int edge = 0) {
    constexpr int steps = 10, sides = 4 * (steps + 1);
    const uint32_t first = (uint32_t)m.v.size();
    float ch = std::min(bevel, (z1 - z0) * .49f);
    for (int k = 0; k < 6; k++) {
      const bool top = k >= 3;
      const float a = PI * .25f * (k < 3 ? k - 2 : k - 3);
      float sa = sinf(a), ca = cosf(a), dd = ch * (1 - ca), z = (top ? z1 - ch : z0 + ch) + ch * sa;
      const int mat = k == 0 ? (back < 0 ? edge : back) : k == 5 ? surface : edge;
      for (int r = 0; r < 4; ++r) {
        const bool right = r == 0 || r == 3;
        float rad = right ? rr : rl, x = right ? x1 - rad : x0 + rad, y = r < 2 ? y1 - rad : y0 + rad;
        for (int s = 0; s <= steps; s++) {
          const float p = (r + s / (float)steps) * PI * .5f, cx = cosf(p), cy = sinf(p);
          float xx = x + (rad - dd) * cx, yy = y + (rad - dd) * cy;
          m.put({xx, yy, z}, {ca * cx, ca * cy, sa}, c, mat, {xx, yy});
        }
      }
    }
    for (int k = 0; k < 5; k++)
      for (int s = 0; s < sides; s++) {
        uint32_t a = first + k * sides + s, b = first + k * sides + (s + 1) % sides;
        m.quad(a, b, b + sides, a + sides);
      }
    for (int k : {0, 5}) {
      const uint32_t a = first + k * sides;
      const int mat = k ? surface : back < 0 ? edge : back;
      const float x = (x0 + x1) * .5f, y = (y0 + y1) * .5f;
      uint32_t t = m.put({x, y, k ? z1 : z0}, {0, 0, k ? 1.f : -1.f}, c, mat, {x, y});
      for (int i = 0; i < sides; i++) m.tri(t, a + i, a + (i + 1) % sides);
    }
  }
  void circle(float x, float y, float z, float r_, float h, vec3 c, int mat) {
    plate(x - r_, x + r_, y - r_, y + r_, z, z + h, r_, r_, std::min(h * .3f, .29f), c, mat, mat, mat);
  }
  size_t build() {
    const vec3 bezel = rgb(0x0d1016), rim = rgb(0x7d8c9f), shell = rgb(0x353e4d);
    plate(-74, -.33f, -86, 86, -6, -.62f, 11, 1.3f, .84f, rim, 0);
    plate(-73.22f, -1.08f, -85.24f, 85.24f, -6.19f, -5.77f, 10.36f, 1.08f, .32f, shell, 0, 8);
    plate(-73.3f, -.06f, -85.3f, 85.3f, -.68f, -.07f, 10.4f, .4f, .24f, bezel, 1);
    plate(-70.1f, .02f, -82.1f, 82.1f, -.12f, 0, 7.85f, .09f, .09f, bezel, 2, 1, 1);
    // Sapphire windows, brushed rings, the flash and a recessed ranging sensor.
    plate(-47, -5, 40, 82, -8.13f, -6.0f, 10.6f, 10.6f, .72f, rgb(0x262d3b), 1, 1);
    for (vec2 p : {vec2{-16.9f, 70.0f}, vec2{-16.9f, 51.2f}, vec2{-35.2f, 60.5f}}) {
      circle(p.x, p.y, -9.60f, 8.86f, 1.62f, rim, 0);
      circle(p.x, p.y, -9.85f, 7.99f, .42f, bezel, 1);
      circle(p.x, p.y, -9.98f, 6.40f, .20f, rgb(0x3d4558), 0);
      circle(p.x, p.y, -10.02f, 6.02f, .13f, rgb(0x13182d), 9);
      circle(p.x, p.y, -10.08f, 3.63f, .10f, rgb(0x030916), 9);
    }
    circle(-35.2f, 74.4f, -8.26f, 3.07f, .22f, rgb(0xe4d2a3), 10);
    circle(-35.2f, 46.9f, -8.26f, 3.08f, .22f, rgb(0x151925), 1);
    circle(-42.3f, 47.1f, -8.29f, .72f, .22f, bezel, 1);
    const size_t moving = m.v.size();
    plate(.33f, 74, -86, 86, -6, -.62f, 1.3f, 11, .84f, rim, 0);
    plate(.06f, 73.3f, -85.3f, 85.3f, -.68f, -.07f, .4f, 10.4f, .24f, bezel, 1);
    plate(-.02f, 70.1f, -82.1f, 82.1f, -.12f, 0, .09f, 7.85f, .09f, bezel, 2, 1, 1);
    // Along the spine the articulated barrels are hidden by the flexible screen when flat.
    for (int j = 0; j < 5; j++) {
      float y = -84 + j * 33.60f;
      plate(-2.20f, 2.2f, y, y + 33.46f, -5.7f, -.81f, 1.96f, 1.96f, 1.86f, j & 1 ? shell : rim, 0);
    }
    for (float y : {25.f, 42.f, -4.f}) {
      float size = y < 0 ? 9 : 6.9f;
      plate(73.88f, 74.92f, y - size, y + size, -4.5f, -2.25f, .5f, .5f, .43f, y < 0 ? rgb(0xd58b54) : rim, 0);
    }
    plate(29, 47, 83.1f, 84.28f, -.09f, -.045f, .56f, .56f, .012f, rgb(0x030408), 3);
    circle(54, 83.6f, -.09f, 1.16f, .065f, rgb(0x132038), 9);
    return moving;
  }
};

  // Millimetres in a right-hand grip. The opposite hand rolls from a low pinch
  // under the cover to a side grip, in the moving leaf's own frame.
  struct PhoneGrip {
    Body &m;
    const bool left;
    vec3 skin, cuff;
    float fold, cs, sn, roll, cr, sr, close, pull, tx, ty, flex, slide;
    PhoneGrip(Body &b, bool l, float open, float reach, vec3 s, vec3 c) : m(b), left(l), skin(s), cuff(c) {
      fold = PI * open;
      cs = cosf(fold);
      sn = sinf(fold);
      roll = l ? .5f * PI * (1 - smooth(.10f, .97f, open)) : 0;
      cr = cosf(roll);
      sr = sinf(roll);
      close = l ? 1 - smooth(.02f, .175f, open) : 0;
      pull = l ? 1 - reach : 0;
      flex = sinf(fold) + pull;
      slide = (l ? 1.4f : -2.2f) * sinf(2 * fold);
      tx = l ? 50 + 30.8f * smooth(.035f, .73f, open) : 80.8f;
      ty = l ? -94.5f + 70 * smooth(.15f, .95f, open) : 12;
    }
    // A cross section along the radius, metacarpals or phalanges. Section
    // orientation follows the tangent. Shallow paired grooves mark flexion.
    struct Joint {
      vec3 p;
      float w, d, tone = 1, twist = 0;
    };
    struct Frame {
      vec3 p, u, v;
      float tone;
    };
    enum Region { PALM, THUMB, FINGERS, FABRIC, BAND };
    static vec3 warm(vec3 s, float t) { return s * vec3{1 + .044f * t, 1 - .088f * t, 1 - .094f * t}; }
    static void frame(Frame *a, const Joint *j, int count, float side = 1) {
      for (int i = 0; i < count; ++i) {
        vec3 t0 = norm(j[std::max(1, i)].p - j[std::max(0, i - 1)].p);
        vec3 t1 = norm(j[std::min(count - 1, i + 1)].p - j[std::min(count - 2, i)].p);
        vec3 t = norm(t0 + t1), u = norm(cross(t, {0, 0, side})), v = cross(u, t);
        float c = cosf(j[i].twist), s = sinf(j[i].twist);
        a[i] = {j[i].p, (u * c - v * s) * j[i].w, (v * c + u * s) * j[i].d, j[i].tone};
      }
    }
    vec3 pose(vec3 p, Region region) const {
      float u = p.x - 80.8f, h = p.y - 12;
      if (left) {
        // The wrist stays on the cover side until the leaf is nearly flat.
        p.z -= sr * smooth(84, 121, p.x) * (22 + .36f * p.z);
        if (region == THUMB) p.z -= close * (11.4f + .085f * h);
      }
      p.x = tx + cr * u + sr * h;
      p.y = ty + cr * h - sr * u;
      // A soft contact at the back and the bevel. Skin wraps the edge rather
      // than clipping into the housing. Keep the screen side of the grip free.
      float x = p.x - 63, y = -p.y - 75;
      vec2 n = {std::max(0.f, x), std::max(0.f, y)};
      float l = len(n), gap = l + std::min(std::max(x, y), 0.f) - 11.2f;
      if (gap < 2) {
        n = l > .0001f ? n * (1 / l) : (x > y ? vec2{1, 0} : vec2{0, 1});
        bool front = region == THUMB;
        float z = front ? .20f - p.z : p.z + 6.27f;
        // Move only as far as the nearest free face. The small rounding at
        // equal distances keeps a pad from snapping between edge and glass.
        float a = z + gap;
        float k = std::max(0.f, .5f * (z - gap - sqrtf(a * a + .04f)));
        p.x += k * n.x;
        p.y -= k * n.y;
        p.z += front ? k : -k;
      }
      if (!left) return p;
      // Pivot at (0, .7) and approach from out of frame. The first finger
      // catches the underside before there is room between the two panels.
      float lift = sinf(PI * pull);
      vec3 q{p.x * cs + (p.z - .7f) * sn, p.y, .7f + p.x * sn - (p.z - .7f) * cs};
      if (region == THUMB && openGap(q)) q.y = std::min(q.y, -86.3f);
      return q + vec3{-187 * pull, -134 * pull - 17 * lift, 31 * pull + 10 * lift};
    }
    bool openGap(vec3 q) const { return close > 0 && q.z < .25f && q.x > -.3f && q.x < 74.3f; }
    // Positions are final before normals are reconstructed. Soft contacts,
    // taper and creases therefore shade correctly while the hand moves.
    template <class F>
    void surface(int rows, int cols, bool loop, Region region, int mat, F sample) {
      const uint32_t base = (uint32_t)m.v.size();
      for (int i = 0; i < rows; ++i)
        for (int k = 0; k < cols; ++k) {
          vec3 p, color;
          sample(i, k, p, color);
          m.put(pose(p, region), {}, color, mat);
        }
      for (int i = 0; i < rows; ++i)
        for (int k = 0; k < cols; ++k) {
          const uint32_t q = base + i * cols + k;
          uint32_t a = k ? q - 1 : loop ? q + cols - 1 : q;
          uint32_t b = k + 1 < cols ? q + 1 : loop ? q - cols + 1 : q;
          const vec3 du = m.v[b].p - m.v[a].p;
          const vec3 dv = m.v[i + 1 < rows ? q + cols : q].p - m.v[i ? q - cols : q].p;
          m.v[q].n = norm(left ? cross(dv, du) : cross(du, dv));
          if (i + 1 < rows && (loop || k + 1 < cols)) {
            if (left) m.quad(q, q + cols, b + cols, b);
            else m.quad(q, b, b + cols, q + cols);
          }
        }
    }
    void skinSurface(const Frame *a, int count, int seg, Region region) {
      surface(count, seg, true, region, 4, [&](int i, int k, vec3 &p, vec3 &c) {
        const Frame &r = a[i];
        float theta = TAU * k / seg, u = sinf(theta), v = cosf(theta);
        float f = float(i) / (count - 1);
        // Flatten the fleshy undersides and crown the back of each digit.
        float width = 1 + .046f * v * v - .033f * v;
        float depth = 1 + (v > 0 ? .08f : .155f) * u * u;
        if (region == PALM) {
          const float belly = smooth(.34f, .58f, f) * smooth(.91f, .62f, f);
          width += .064f * belly * u;
          depth += belly * (.15f * u - .18f * v * v);
        }
        p = r.p + r.u * (u * width) + r.v * (v * depth);
        float tint = .22f - .16f * v + (region != PALM ? .42f * smooth(.72f, .98f, f) : 0);
        c = warm(skin, tint) * (r.tone * (.96f + .04f * v));
      });
    }
    // Arched nail plate, cuticle, milky half-moon and a thin ivory free edge.
    void nail(const Frame *a, float root, float tip, float width, bool thumb) {
      static const float progress[] = {0, .032f, .095f, .20f, .43f, .70f, .885f, .926f, .973f, 1};
      const int cols = thumb ? 13 : 9;
      surface(10, cols, false, thumb ? THUMB : FINGERS, 5, [&](int i, int k, vec3 &p, vec3 &c) {
        float s = progress[i], x = 2.f * k / (cols - 1) - 1, xx = x * x;
        float r = .11f * xx + .035f * xx * xx;
        float t = lerpM(root, tip, s + r * (1 - 2 * s));
        int j = (int)t;
        float f = t - j, ang = x * width * (.94f + .06f * sinf(PI * s));
        vec3 u = lerpM(a[j].u, a[j + 1].u, f), v = lerpM(a[j].v, a[j + 1].v, f);
        float ca = cosf(ang), sa = sinf(ang), lift = .46f - .16f * xx;
        if (!i || i == 9 || !k || k == cols - 1) lift = -.16f;
        p = lerpM(a[j].p, a[j + 1].p, f) + u * (sa * (1 + .046f * ca * ca - .033f * ca))
            + v * (ca * (1 + .08f * sa * sa)) + norm(u * sa + v * ca) * lift;
        vec3 bed = lerpM(skin * vec3{1.1f, .86f, .91f}, rgb(0xe4aa9d), .57f);
        c = lerpM(bed, rgb(0xf1d1bc), i >= 7 ? .80f : i == 2 ? .33f * (1 - xx) : .03f);
        c *= (1 - .08f * xx) * (!i || i == 9 || !k || k == cols - 1 ? .74f : 1);
      });
    }
    void palm() {
      const Joint j[] = {
          {{170, -148, 48}, 29, 23}, {{152, -114, 32}, 28, 22}, {{135, -88, 19}, 25.8f, 20},
          {{126, -73, 11}, 24.7f, 18.4f}, {{120, -62, 6}, 24.3f, 17.5f, .95f}, {{117, -56.2f, 3.9f}, 24.1f, 17.5f},
          {{116.6f, -55.4f, 3.5f}, 24, 17.1f, .88f}, {{116, -54.4f, 3}, 24.2f, 17.55f}, {{112, -48, .2f}, 25, 18.8f},
          {{106, -40, -4}, 26.4f, 20.6f, 1, .14f}, {{100, -31, -8}, 26.8f, 21.3f, 1, .21f},
          {{95, -21, -11}, 25.4f, 20.8f, 1, .25f}, {{91, -10, -13}, 23.8f, 18.5f, .99f, .22f},
          {{88, 0, -15.5f}, 21.1f, 16, .97f, .18f}, {{87, 10, -17.5f}, 17.1f, 13.5f, .95f, .13f},
          {{85, 17, -18.6f}, 13.8f, 11, .94f}, {{84, 22.8f, -18}, 9.5f, 8.2f, .94f},
          {{84, 25.4f, -18}, 5.6f, 4.9f}, {{84, 26.4f, -18}, .8f, .7f}};
      Frame a[19];
      frame(a, j, 19);
      skinSurface(a, 19, 24, PALM);
    }
    void thumb() {
      Joint j[] = {
          {{118, -59, -1}, 13.5f, 12.2f, .96f}, {{113, -51, 3.2f}, 16.6f, 13.5f, 1},
          {{108, -42, 8.6f}, 18.6f, 14.8f, 1}, {{103, -33, 12.6f}, 18.2f, 14.1f, 1},
          {{97.5f, -24, 15.1f}, 16.4f, 13.5f, 1}, {{93.3f, -17.5f, 15.2f}, 14.5f, 12.4f},
          {{91.8f, -14.6f, 14.9f}, 14.1f, 12.05f, .96f}, {{89.5f, -10.7f, 14}, 12.9f, 11.35f},
          {{87, -5.7f, 12.3f}, 11.7f, 10.1f}, {{85.8f, -3.2f, 11.6f}, 11.6f, 10.3f, .99f},
          {{85.3f, -2.1f, 11.3f}, 11.5f, 10, .87f}, {{84.9f, -1.2f, 11}, 11.6f, 10.3f},
          {{84.6f, -.3f, 10.8f}, 11.3f, 9.9f, .90f}, {{84.1f, .8f, 10.5f}, 11.3f, 10.15f},
          {{83.3f, 3.4f, 9.9f}, 10.8f, 9.55f}, {{82.2f, 6.7f, 9.4f}, 10.2f, 9.2f},
          {{81.3f, 10.2f, 8.9f}, 10, 8.9f}, {{80.7f, 13.9f, 8.4f}, 9.8f, 8.6f},
          {{80.3f, 17, 7.9f}, 9.45f, 8.2f}, {{80.1f, 19.7f, 7.6f}, 8.6f, 7.5f},
          {{80, 21.6f, 7.4f}, 7.1f, 6.2f}, {{80, 23.25f, 7.3f}, 4.9f, 4.3f},
          {{80, 24.2f, 7.25f}, 2.9f, 2.6f}, {{80, 24.6f, 7.23f}, .35f, .35f}};
      for (auto &q : j) {
        float t = smooth(-43, 9, q.p.y);
        q.p.y += slide * t;
        q.p.x += t * (2.4f * close + 1.6f * flex);
        q.p.z += t * (.8f * flex + 2.5f * pull);
        q.twist = -.13f - t * .14f;
      }
      Frame a[24];
      frame(a, j, 24);
      const size_t start = m.v.size();
      skinSurface(a, 24, 20, THUMB);
      // The thumb pad grows out of the heel of the hand. Carry the palm's
      // shading over the base, then recover the thumb's own knuckle normals.
      vec3 heel = pose({118, -57, 2}, PALM);
      vec3 axis = norm(pose({92, -17, -11}, PALM) - heel);
      for (int i = 0; i < 9 * 20; i++) {
        auto &v = m.v[start + i];
        vec3 delta = v.p - heel;
        vec3 radial = norm(delta - axis * dot(delta, axis));
        v.n = norm(lerpM(v.n, radial, .88f * smooth(9, 3, float(i / 20))));
      }
      nail(a, 14.1f, 20.4f, .81f, true);
    }
    void finger(int i) {
      static const float yy[] = {26, 5.3f, -14.6f, -33.2f}, ends[] = {16, 8, 15, 32};
      static const float radii[] = {9.1f, 9.6f, 9.1f, 7.9f}, slopes[] = {.13f, .035f, -.05f, -.154f};
      const float y = yy[i], w = radii[i], d = w * .90f, r = slopes[i];
      const float tuck = sr * (i == 1 ? 17 : 13) + pull * (4 + 1.5f * i);
      const float end = ends[i] + tuck, first = 67.f + 1.75f * i + .36f * tuck;
      float root = 94 + i * 2.6f;
      Joint j[18];
      auto station = [&](int k, float x, float lift, float z, float width, float depth, float tone = 1.f) {
        j[k] = {{x, y + r * (72 - x) + lift, z}, width * w, depth * d, tone, .08f * (i - 1)};
      };
      station(0, root, i ? 3 : -14, -12, .87f, .9f);
      station(1, lerpM(root, first, .32f), i ? .9f : -5, -17.6f, 1.12f, 1.14f);
      station(2, lerpM(root, first, .64f), 0, -19.3f, 1.09f, 1.15f);
      station(3, first, 0, -18.2f, 1.00f, 1.03f);
      station(4, lerpM(first, end, .20f), .1f, -17.7f, 1.01f, 1.06f);
      station(5, lerpM(first, end, .28f), .3f, -17, 1.05f, 1.09f);
      station(6, lerpM(first, end, .32f), .4f, -16.8f, 1.03f, 1.04f, .895f);
      station(7, lerpM(first, end, .37f), .6f, -16.6f, 1.03f, 1.065f);
      station(8, lerpM(first, end, .52f), .9f, -15.9f, .92f, .945f);
      station(9, lerpM(first, end, .59f), .9f, -15.6f, .955f, .975f);
      station(10, lerpM(first, end, .625f), .85f, -15.3f, .94f, .94f, .89f);
      station(11, lerpM(first, end, .67f), .9f, -15.1f, .93f, .98f);
      station(12, lerpM(first, end, .74f), .8f, -15.0f, .90f, .973f);
      station(13, lerpM(first, end, .85f), .6f, -14.8f, .89f, .957f);
      station(14, lerpM(first, end, .91f), .4f, -14.8f, .82f, .86f);
      station(15, lerpM(first, end, .965f), .1f, -14.7f, .62f, .68f);
      station(16, lerpM(first, end, .99f), .025f, -14.6f, .34f, .4f);
      station(17, end, 0, -14.6f, .08f, .09f);
      Frame a[18];
      frame(a, j, 18, -1);
      skinSurface(a, 18, 12, FINGERS);
      nail(a, 11.35f, 15.1f, .755f, false);
    }
    void sleeve() {
      const vec3 wrist{119, -60, 5}, t = norm(vec3{.525f, -.81f, .435f});
      vec3 u = norm(cross(t, {0, 0, -1})), v = cross(t, u);
      // The knit cuff overlaps a creased shirt with a turned, stitched hem.
      const float folds[][4] = {
          {7, 24, 17, .50f}, {6.5f, 25.8f, 19.5f, .8f}, {7.3f, 27.1f, 20.9f, 1.08f}, {9, 27.6f, 21.6f, 1},
          {11, 27.4f, 21.5f, .82f}, {12, 27.8f, 22.1f, 1}, {18, 28.5f, 22.6f, .90f}, {20, 28, 22.1f, .74f},
          {21, 28.8f, 22.6f, .88f}, {22.5f, 29.3f, 23.2f, 1}, {24, 28.9f, 22.7f, .72f}, {25, 28.3f, 22.1f, .52f},
          {24.7f, 30, 23.7f, .68f}, {24, 32.2f, 25.7f, .95f}, {26, 34, 26.9f, 1.04f}, {31, 35, 27, 1},
          {35, 33, 25.4f, .86f}, {38, 31.7f, 25, .75f}, {42, 34.6f, 27, .96f}, {55, 36, 30.6f, 1},
          {71, 37, 31.7f, .92f}, {92, 40, 35, .9f}, {138, 44, 38, .82f}};
      surface(23, 40, true, FABRIC, 6, [&](int i, int k, vec3 &p, vec3 &c) {
        float a = -TAU * k / 40, h = folds[i][0], e = smooth(22, 38, h);
        float seam = sinf(3 * a + .15f * h) * .6f + .38f * sinf(5 * a - .06f * h);
        float rib = (k % 2 ? -.32f : .25f) * (1 - e), arc = sinf(a + .34f) * 1.8f;
        float warp = rib + e * (seam * 2.7f + sinf(7 * a + h * .08f) * 1.2f);
        p = wrist + t * (h + arc + 3.4f * e * sinf(2 * a)) + u * ((folds[i][1] + warp) * sinf(a)) + v * ((folds[i][2] + warp) * cosf(a));
        c = (cuff * .96f + rgb(0x171719) * .12f) * (folds[i][3] + .035f * seam + rib * .08f);
      });
      if (left) return;
      // A leather inlay between two rolled gold edges follows the wrist.
      const float band[][3] = {{-3.1f, -.3f, .52f}, {-3.5f, .8f, .82f}, {-3, 1.6f, 1}, {-2.4f, 1.8f, .97f}, {-1.9f, 1.3f, .65f},
                               {-1.5f, 1.55f, .9f}, {1.7f, 1.55f, 1}, {2.1f, 1.3f, .72f}, {2.5f, 1.8f, 1}, {3, 1.6f, 1}, {3.5f, .8f, .86f}, {3.6f, -.4f, .64f}};
      surface(12, 36, true, BAND, 7, [&](int i, int k, vec3 &p, vec3 &c) {
        float a = -TAU * k / 36, h = band[i][0], r = band[i][1];
        p = wrist + t * (h + sinf(a) * 1.25f) + u * ((24.5f + r) * sinf(a)) + v * ((17.8f + r) * cosf(a));
        c = (i == 5 || i == 6 ? rgb(0x4c3021) : rgb(0xe7be78)) * band[i][2];
      });
    }
    void draw() {
      palm();
      for (int i = 0; i < 4; ++i) finger(i);
      thumb();
      sleeve();
    }
  };
  static void hands(Body &m, float open, float reach, vec3 skin, vec3 cuff) {
    m.v.reserve(m.v.size() + 7040);
    if (!m.indexed) m.i.reserve(m.i.size() + 39840);
    PhoneGrip(m, false, open, reach, skin, cuff).draw();
    PhoneGrip(m, true, open, reach, skin, cuff).draw();
  }

// Hardware is rigid. Keep the fixed leaf and rotate only the cover from
// its rest pose each time. The two grips bend but their topology is fixed.
struct Handset : Body {
  struct Rest { vec3 p, n; };
  std::vector<Rest> cover;
  size_t chassis = 0;
  void assemble() {
    v.reserve(23000);
    i.reserve(127000);
    cover.resize(Chassis{*this}.build());
    for (size_t j = 0; j < cover.size(); ++j) cover[j] = {v[j].p, v[j].n};
    chassis = v.size();
  }
  void pose(float open, float reach, vec3 skin, vec3 cuff) {
    const float a = PI * (1 - open), cs = cosf(a), sn = sinf(a);
    auto turn = [=](vec3 p) { return vec3{p.x * cs + p.z * sn, p.y, p.z * cs - p.x * sn}; };
    for (size_t j = 0; j < cover.size(); ++j) {
      v[j].p = turn(cover[j].p - vec3{0, 0, .7f}) + vec3{0, 0, .7f};
      v[j].n = turn(cover[j].n);
    }
    v.resize(chassis);
    hands(*this, open, reach, skin, cuff);
  }
};

static const char *VS_POCKET = R"GLSL(
layout(location=0) in vec3 aP;
layout(location=1) in vec3 aN;
layout(location=2) in vec3 aC;
layout(location=3) in vec2 aU;
layout(location=4) in float aMat;
uniform mat4 uModel, uClip;
out vec3 p, n, c, body;
out vec2 uv;
flat out int kind;
void main(){
  vec4 q=uModel*vec4(aP,1.);
  p=q.xyz; n=mat3(uModel)*aN; c=aC; uv=aU; body=aP; kind=int(aMat+.5);
  gl_Position=uClip*q;
}
)GLSL";

static const char *FS_POCKET = R"GLSL(
in vec3 p, n, c, body;
in vec2 uv;
flat in int kind;
out vec4 colour;
uniform sampler2D uGlass, uRoad;
uniform float uRise, uOpen, uNight;
uniform vec2 uPointer;
uniform float uPress;
float shine(float x, float w) {return exp(-x*x/w);}
float tooth(vec2 p,vec2 a,vec2 b,float w){
  vec2 e=b-a;
  float t=clamp(dot(p-a,e)/dot(e,e),0.,1.);
  return length(p-a-t*e)-w*sqrt(max(.0001,1.-t*t));
}
// Stamped stainless pineapple, with a bite in the right edge and five leaves.
vec2 crest(vec2 a){
  vec2 v=(a-vec2(36.8,-7.2))*.091;
  vec2 q=vec2(v.x,v.y*.86);
  float fruit=length(q*vec2(1.+q.y*.06,1.))-.94;
  float bite=length(v-vec2(.975,.24))-.48;
  fruit=max(fruit,-bite);
  vec2 b=vec2(abs(v.x),v.y);
  float leaf=min(tooth(b,vec2(.055,1.20),vec2(.055,2.14),.155),tooth(b,vec2(.19,1.18),vec2(.57,1.88),.146));
  leaf=min(leaf,tooth(b,vec2(.41,1.07),vec2(.88,1.53),.144));
  vec2 checks=fract(mat2(1.65,-1.65,1.3,1.3)*v+.5)-.5;
  float edge=min(fruit,leaf);
  float etch=smoothstep(.35,.48,max(abs(checks.x),abs(checks.y)))*step(fruit,0.);
  return vec2(1.-smoothstep(-.02,.02,edge),etch);
}
void main(){
  vec3 N=normalize(n), V=normalize(-p), S=reflect(-V,N);
  float f=clamp(dot(N,V),0.,1.), rim=pow(1.-f,4.);
  vec3 L=normalize(vec3(-.57,.79,.64));
  vec3 h=normalize(L+V);
  float glint=clamp(dot(N,h),0.,1.);
  vec3 bounce=texture(uRoad,clamp(vec2(.5,.53)+S.xy*vec2(.39,.44),vec2(.002),vec2(.998))).rgb;
  vec3 tint=mix(vec3(1.,.957,.93),vec3(.69,.75,.93),uNight);
  float hi=shine(S.y-.62-.18*S.x,.020)+.63*shine(S.y+.78+.17*S.x,.007);
  float sl=shine(S.x-.3*S.y+.34,.0008);
  vec3 sky=mix(vec3(.12,.14,.18),vec3(.72,.79,.94),smoothstep(-.16,.52,S.y));
  vec3 refl=mix(sky,.25+.75*bounce,.38)+hi*.66+sl*.39;
  float diffuse=.57+.43*clamp(dot(N,L),-.6,1.);
  vec3 col=c*diffuse*tint;
  if(kind==2) {
    vec2 t=uv/vec2(140.,164.)+.5;
    float fold=exp(-uv.x*uv.x*.19);
    vec3 screen=texture(uGlass,t).rgb;
    float h=shine(t.x-.37*t.y+.01,.038), bias=clamp(1.-uOpen,0.,1.);
    col=screen*(1.-fold*.044)+vec3(.013,.018,.024)*(.44+.42*h)+refl*(.009+.13*rim+.032*bias);
    col+=.009*fold*sign(uv.x);
    vec2 a=vec2(t.x,1.-t.y)*vec2(720.,840.)-uPointer;
    float d=length(a), ring=9.-2.2*uPress;
    col=mix(col,vec3(.02,.03,.07),.74*(1.-smoothstep(1.8,3.8,abs(d-ring))));
    col=mix(col,vec3(.97,.98,1.),.96*(1.-smoothstep(.65,1.7,abs(d-ring))));
    col+=vec3(.16,.29,.34)*shine(d,.85*ring*ring);
  } else if(kind==4 || kind==5 || kind==6) {
    // Broad wrap light on the fingers and the glow of the screen on the thumb pads.
    float soft=clamp(.49+.51*dot(N,L),0.,1.);
    float back=pow(max(0.,dot(-N,L)),2.);
    float shadow=1.-.24*(1.-smoothstep(1.,11.,abs(abs(body.x)-74.)))*(1.-smoothstep(1.,12.,abs(body.z)));
    float light=smoothstep(-7.,6.,body.z)*(1.-smoothstep(72.,116.,abs(body.x)));
    col=c*tint*(.37+.78*soft)*shadow+(1.-soft)*vec3(.084,.019,.012);
    // Gather the light from the nearest strip of glass. Pale maps and bright
    // wall colours leave a different cast on the hands than the dark player.
    if(light>.001 && uOpen>.20) {
      float edge=body.x>0. ? .89 : .11;
      float here=clamp(.5+body.y/164.,.145,.855);
      vec3 spill=texture(uGlass,vec2(edge,here-.11)).rgb+texture(uGlass,vec2(edge,here+.11)).rgb
                +texture(uGlass,vec2(edge,here)).rgb+texture(uGlass,vec2(mix(edge,.5,.5),here)).rgb;
      float inward=clamp(.46-.54*N.x*sign(body.x),.08,1.);
      col+=light*smoothstep(.20,.89,uOpen)*(.26+.74*inward)*
           (vec3(.024,.037,.062)+spill*(.023+.034*uNight));
    }
    if(kind==6){
      float weave=sin(dot(body,vec3(3.21,.87,1.02)))*sin(dot(body,vec3(.93,-2.61,.14)));
      col=col*(1.+.041*weave)+rim*.11;
    } else {
      float pores=fract(sin(dot(floor(body*3.1),vec3(12.31,73.2,45.11)))*319.736);
      col+=vec3(.08,.02,.008)*back+vec3(.14,.125,.11)*rim+.018*(pores-.5);
      col+=kind==5 ? .27*pow(glint,68.)+.06*refl : vec3(.114,.095,.073)*pow(glint,24.);
    }
  } else if(kind==8) {
    vec2 logo=crest(vec2(-uv.x,uv.y));
    float grain=fract(sin(dot(floor(uv*5.),vec2(12.,18.)))*1263.1);
    float brushed=shine(S.x-.38*S.y+.14,.12);
    col=col*.91+.10*refl+.075*brushed+.019*(grain-.5);
    vec3 bright=vec3(.85,.89,.97)*(.55+.35*brushed)+refl*.28;
    col=mix(col,bright*(1.-.17*logo.y),logo.x);
  } else if(kind==9) {
    float hot=shine(S.x+.07,.018)*shine(S.y-.35,.012);
    col=c+.075*refl+refl*rim*.35+vec3(.16,.45,.81)*hot+.05*hi;
  } else if(kind==10) {
    col=c*.97+.08*refl;
  } else if(kind==0 || kind==7) {
    col=c*(.48+.62*refl)+refl*(.08+rim*.27)+pow(glint,88.)*.48;
  } else if(kind==1) {
    col=col*.72+refl*(.055+.42*rim)+.13*pow(glint,125.);
  }
  colour=vec4(max(col,vec3(0.)),1.);
}
)GLSL";

static const char *FS_FOCUS = R"GLSL(
in vec2 q; out vec4 o;
uniform sampler2D uStreet, uNear;
uniform float uLift;
void main(){
  vec4 h=texture(uNear,q);
  if(h.a>.999){o=vec4(h.rgb,1.);return;}
  vec2 step0=vec2(1.)/vec2(textureSize(uStreet,0));
  vec2 r=step0*float(textureSize(uStreet,0).y)*uLift*.00375;
  vec3 rgb=texture(uStreet,q).rgb*.16;
  vec2 arm=vec2(.0,1.);
  for(int k=0;k<8;k++){
    rgb+=texture(uStreet,q+r*arm).rgb*.105;
    arm=mat2(.7071068,.7071068,-.7071068,.7071068)*arm;
  }
  rgb*=1.-uLift*(.10+.48*dot(q-.5,q-.5));
  o=vec4(h.rgb+(1.-h.a)*rgb,1.);
}
)GLSL";

struct Panel {
  Prog paint;
  GLuint vao = 0, vb = 0, font = 0, ms = 0, colour = 0, depth = 0;
  Target page;
  void init() {
    using namespace IFone;
    paint = makeProg("IFONE applications", shaderVS().c_str(), shaderFS().c_str(), "", false, false);
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vb);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    size_t off = 0;
    for (int i = 0; i < 5; i++) {
      int n = i == 0 ? 3 : i == 1 ? 2 : 4;
      glEnableVertexAttribArray(i);
      glVertexAttribPointer(i, n, i < 3 ? GL_FLOAT : GL_UNSIGNED_BYTE, i >= 3, sizeof(IFone::Vtx), (void *)off);
      off += n * (i < 3 ? sizeof(float) : 1);
    }
    const auto &face = IFone::atlas();
    // Build the strip's lettering, lighting and floor tables with the
    // font during loading. Leave saves and audio off until the first F2.
    if (IFone::dotZ.empty()) IFone::bootMake();
    glActiveTexture(GL_TEXTURE0 + TU_A);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    font = makeTex(face.w, face.h, GL_R8, GL_RED, GL_UNSIGNED_BYTE, face.px.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  }
  void releaseTargets() {
    if (ms) {
      glDeleteFramebuffers(1, &ms);
      glDeleteRenderbuffers(1, &colour);
      glDeleteRenderbuffers(1, &depth);
      Renderer::freeTarget(page);
      ms = colour = depth = 0;
    }
  }
  void resize(int scale) {
    if (!vao) init();
    if (page.w == 720 * scale) return;
    releaseTargets();
    const int w = scale * 720, h = scale * 840;
    page = Renderer::makeTarget(w, h, GL_RGBA8, false);
    glGenFramebuffers(1, &ms);
    glBindFramebuffer(GL_FRAMEBUFFER, ms);
    auto attach = [&](GLuint &b, GLenum slot, GLenum format) {
      glGenRenderbuffers(1, &b);
      glBindRenderbuffer(GL_RENDERBUFFER, b);
      glRenderbufferStorageMultisample(GL_RENDERBUFFER, scale > 1 ? 2 : 4, format, w, h);
      glFramebufferRenderbuffer(GL_FRAMEBUFFER, slot, GL_RENDERBUFFER, b);
    };
    attach(colour, GL_COLOR_ATTACHMENT0, GL_RGBA8);
    attach(depth, GL_DEPTH_ATTACHMENT, GL_DEPTH_COMPONENT24);
  }
  void draw(const IFone::Frame &f, float time, GLuint scene, const GLuint *photos) {
    const int s = page.w / 720;
    glBindFramebuffer(GL_FRAMEBUFFER, ms);
    glViewport(0, 0, page.w, page.h);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glDepthMask(GL_TRUE);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_SCISSOR_TEST);
    glDepthFunc(GL_LEQUAL);
    paint.use();
    paint.v2("uScr", 720, 840);
    paint.f("uPx", 1.f / s);
    paint.f("uT", time);
    paint.i("uTex", TU_A);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBufferData(GL_ARRAY_BUFFER, f.v.size() * sizeof(IFone::Vtx), f.v.data(), GL_STREAM_DRAW);
    for (const auto &b : f.b) {
      const int slot = b.tex - IFone::TX_PHOTO;
      GLuint tex = b.tex == IFone::TX_CAM ? scene : slot >= 0 && slot < IFone::PHOTOS ? photos[slot] : font;
      Renderer::tex(TU_A, GL_TEXTURE_2D, tex);
      glScissor(b.sx * s, (840 - b.sy - b.sh) * s, b.sw * s, b.sh * s);
      if (b.clearDepth) glClear(GL_DEPTH_BUFFER_BIT);
      if (b.depth) glEnable(GL_DEPTH_TEST);
      else glDisable(GL_DEPTH_TEST);
      glDrawArrays(GL_TRIANGLES, b.first, b.count);
    }
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, ms);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, page.fb);
    glBlitFramebuffer(0, 0, page.w, page.h, 0, 0, page.w, page.h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
  }
};

// Draw the city once, before the HUD. The viewfinder and a shutter press both use
// that frame. An independent lens and depth buffer keep the hands in front of it.
struct Stage {
  Target road, near_;
  Prog surface, focus;
  Panel panel;
  Handset mesh;
  float lastOpen = -1, lastReach = -1;
  vec3 lastSkin{}, lastCuff{};
  static constexpr float hingeStart = .245f;
  GLuint vao = 0, vb = 0, ib = 0;
  void init() {
    if (vao) return;
    // Precompile during the city's loading screen. Allocate the photo and scene targets only on demand.
    panel.init();
    surface = makeProg("IFONE titanium and glass", VS_POCKET, FS_POCKET, "", false, false);
    focus = makeProg("IFONE focus", VS_FULL, FS_FOCUS, "", false, false);
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vb);
    glGenBuffers(1, &ib);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
    size_t at = 0;
    for (int j = 0; j < 5; j++) {
      int n = j < 3 ? 3 : j == 3 ? 2 : 1;
      glEnableVertexAttribArray(j);
      glVertexAttribPointer(j, n, GL_FLOAT, GL_FALSE, sizeof(Body::Vertex), (void *)at);
      at += n * sizeof(float);
    }
    mesh.assemble();
  }
  void releaseTargets() {
    Renderer::freeTarget(road);
    Renderer::freeTarget(near_);
    panel.releaseTargets();
  }
  GLuint prepare(int w, int h) {
    if (!vao) init();
    glActiveTexture(GL_TEXTURE0 + TU_A);
    if (w != road.w || h != road.h) {
      Renderer::freeTarget(road);
      Renderer::freeTarget(near_);
      road = Renderer::makeTarget(w, h, GL_RGBA16F, false);
      near_ = Renderer::makeTarget(w, h, GL_RGBA8, true);
    }
    panel.resize(h > 1250 ? 2 : 1);
    return road.fb;
  }
  // Its targets are there before he reaches for it: made once the window has kept its size for a moment, and kept.
  int still = 0, wasW = 0, wasH = 0;
  void expect(int w, int h) {
    still = w == wasW && h == wasH ? still + 1 : 0;
    wasW = w;
    wasH = h;
    if (still == 20) prepare(w, h);
  }
  // Some drivers finish compiling a shader the first time a particular
  // framebuffer and depth state use it. Exercise those paths behind the
  // loading screen without opening any apps, running sound or reading photos.
  void warm(GLuint fb) {
    prepare(320, 180);
    glBindFramebuffer(GL_FRAMEBUFFER, road.fb);
    glViewport(0, 0, road.w, road.h);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    IFone::Frame f;
    f.v.resize(3);
    f.v[1].x = f.v[2].y = 24;
    f.b.push_back({0, 3, IFone::TX_FONT});
    f.b.push_back({0, 3, IFone::TX_CAM, true, true});
    GLuint photos[IFone::PHOTOS]{};
    draw(fb, 0, 1, {360, 420}, 0, f, photos);
    releaseTargets();
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glBindVertexArray(0);
    glActiveTexture(GL_TEXTURE0);
  }
  void draw(GLuint target, float t, float motion, vec2 mouse, float press, const IFone::Frame &f, const GLuint *shots) {
    const int w = road.w, h = road.h;
    panel.draw(f, t, road.tex, shots);
    const float lift = smooth(0, .28f, motion), open = smooth(hingeStart, .758f, motion), reach = smooth(.092f, .29f, motion);
    const float settle = smooth(.47f, 1, motion), swing = sinf(open * PI);
    // The wrist lifts the closed cover first. Draw the hinge toward the centre
    // of the frame while the left leaf swings through and both hands settle.
    const float x = -37 * (1 - smooth(.15f,.89f,open)) + 42 * (1 - lift) + sinf(t * 1.17f) * .32f;
    const float y = -248 * (1 - lift) - 5 * swing - 2 * settle + .44f * sinf(1.51f * t);
    // A touch rocks both leaves about the grip. The force depends on where it landed.
    const float z = -350 - 58 * (1 - settle) - 41 * swing - 1.24f * press;
    const float roll = -.17f * (1 - lift) + .061f * (1 - open) - .077f * swing + .0022f * sinf(.96f * t);
    const float turn = -.28f * (1 - lift) + .172f * (1 - open) + .23f * swing + .0036f * sinf(1.23f * t) + .008f * press * (mouse.x / 360 - 1);
    const float pitch = -.46f * (1 - lift) + .105f * (1 - open) + .013f + .003f * cosf(1.24f * t) + .006f * press * (mouse.y / 420 - 1);
    mat4 model = mTrans({x, y, z}) * mQuat(qaxis({0,0,1},roll)) * mQuat(qaxis({1,0,0},pitch)) * mQuat(qaxis({0,1,0},turn));
    const float a = w / (float)h;
    mat4 clip = mPersp(2 * atanf(std::max(93.f, 81.f / a) / 350), a, 28, 1200);
    glBindFramebuffer(GL_FRAMEBUFFER, near_.fb);
    glViewport(0, 0, w, h);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glClearColor(0,0,0,0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glBindVertexArray(vao);
    // When the grip settles, only the wrist matrix, finger light and screen
    // change. Keep the articulated pose on the GPU until a joint moves.
    const vec3 skin = player.look.lcRole==C_DEX?rgb(0x39383d):player.look.skin, cuff = player.look.top;
    auto same = [](vec3 a, vec3 b) { return a.x == b.x && a.y == b.y && a.z == b.z; };
    if (open != lastOpen || reach != lastReach || !same(skin, lastSkin) || !same(cuff, lastCuff)) {
      mesh.pose(open, reach, skin, cuff);
      glBindBuffer(GL_ARRAY_BUFFER, vb);
      glBufferData(GL_ARRAY_BUFFER, mesh.v.size() * sizeof(Body::Vertex), mesh.v.data(), GL_STREAM_DRAW);
      if (!mesh.indexed) {
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, mesh.i.size() * sizeof(uint32_t), mesh.i.data(), GL_STATIC_DRAW);
        mesh.indexed = true;
      }
      lastOpen = open;
      lastReach = reach;
      lastSkin = skin;
      lastCuff = cuff;
    }
    surface.use();
    surface.m("uModel", model);
    surface.m("uClip", clip);
    surface.f("uOpen", open);
    surface.f("uNight", gEnv.night());
    surface.v2("uPointer", mouse.x, mouse.y);
    surface.f("uPress", press);
    surface.i("uGlass", TU_A);
    surface.i("uRoad", TU_B);
    Renderer::tex(TU_A, GL_TEXTURE_2D, panel.page.tex);
    Renderer::tex(TU_B, GL_TEXTURE_2D, road.tex);
    glDrawElements(GL_TRIANGLES, (GLsizei)mesh.i.size(), GL_UNSIGNED_INT, nullptr);
    glBindFramebuffer(GL_FRAMEBUFFER, target);
    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(R.emptyVao);
    focus.use();
    focus.i("uStreet", TU_A);
    focus.i("uNear", TU_B);
    focus.f("uLift", lift);
    Renderer::tex(TU_A, GL_TEXTURE_2D, road.tex);
    Renderer::tex(TU_B, GL_TEXTURE_2D, near_.tex);
    glDrawArrays(GL_TRIANGLES, 0, 3);
  }
};

}  // namespace IFoneCase

