struct Ruin {
  static constexpr float DECK = .26f, WALL = .30f;
  struct Room {
    int i, j, k;
    float y0, y1;
    Poly p;
  };
  struct Item {
    int kind;
    vec3 c, h;
    float x, z;
    int turn;
  };  // c, h: its box in the world's terms along the house; x, z: where in its room; turn: quarter turns
  Poly p;
  vec2 u{1, 0}, w{0, 1};
  float u0 = 0, w0 = 0, du = 5, dw = 5, y0 = 0, y1 = 0;
  int nu = 1, nw = 1, ns = 1, surf = SF_BRICK;
  uint32_t seed = 1;
  std::vector<float> lv;
  std::vector<uint8_t> open;

  static bool fits(const Solid &s) {  // what counts as a house: thick, tall and built of brick or boards
    if (s.thin || s.prop >= 0 || s.G < 0 || (s.t != SOL_BOX && s.t != SOL_POLY)) return false;
    if(s.G>0 && s.F>0 && (s.surf==SF_CONCRETE || s.surf==SF_METAL))
      return std::min(s.hx,s.hz)>1.9f && s.yb-s.y0>2.9f;
    if(s.surf!=SF_BRICK && s.surf!=SF_WOOD)return false;
    return std::min(s.hx, s.hz) > 2.2f && s.yb - s.y0 > 2.9f;
  }
  static Poly plan(const Solid &s) {
    Poly o;
    if (s.t == SOL_POLY)
      for (int i = 0; i < s.np; i++) o.push_back(s.pt[i] + vec2{s.cx, s.cz});
    else
      for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}})
        o.push_back({s.cx + q.x * s.hx * s.cs - q.y * s.hz * s.sn, s.cz + q.x * s.hx * s.sn + q.y * s.hz * s.cs});
    return o;
  }
  // front: the way the first wall that was hit looks.
  void lay(const Solid &s, vec3 front, uint32_t sd) {
    p = plan(s);
    surf = s.surf;
    seed = sd;
    if (fabsf(front.y) > .7f) {
      float best = 0;
      for (size_t i = 0; i < p.size(); i++) {
        vec2 e = p[(i + 1) % p.size()] - p[i];
        if (len(e) > best) best = len(e), front = norm(vec3{e.y, 0, -e.x});
      }
    }
    front = norm(flat(front));
    u = {front.z, -front.x};
    w = {-front.x, -front.z};
    float u1 = -1e9f, w1 = -1e9f;
    u0 = w0 = 1e9f;
    for (vec2 q : p) {
      u0 = std::min(u0, dot(q, u));
      u1 = std::max(u1, dot(q, u));
      w0 = std::min(w0, dot(q, w));
      w1 = std::max(w1, dot(q, w));
    }
    nu = std::max(1, (int)roundf((u1 - u0) / 5.4f));
    nw = std::max(1, (int)roundf((w1 - w0) / 5.0f));
    du = (u1 - u0) / nu;
    dw = (w1 - w0) / nw;
    y0 = s.y0;
    y1 = s.yb;
    const float land = terrainY(s.cx, s.cz), base = s.y0 < land + CURB ? land + CURB : s.y0;
    lv = {base};
    if (s.F > 0) {
      for (float y = s.G; y < y1 - 1.6f; y += s.F)
        if (y > base + 1.6f) lv.push_back(y);
    } else {
      const int n = std::max(1, (int)roundf((y1 - base) / 3.5f));
      for (int k = 1; k < n; k++) lv.push_back(base + (y1 - base) * k / n);
    }
    lv.push_back(y1);
    ns = (int)lv.size() - 1;
    open.assign((size_t)nu * nw * ns, 0);
  }
  bool has(int i, int j, int k) const { return i >= 0 && j >= 0 && k >= 0 && i < nu && j < nw && k < ns && open[((size_t)k * nw + j) * nu + i]; }
  Poly cells(int i0, int i1, int j0, int j1) const {
    Poly q = p;
    if (i0 > 0) q = clipPoly(q, u * (u0 + i0 * du), u);
    if (i1 < nu - 1) q = clipPoly(q, u * (u0 + (i1 + 1) * du), u * -1.f);
    if (j0 > 0) q = clipPoly(q, w * (w0 + j0 * dw), w);
    if (j1 < nw - 1) q = clipPoly(q, w * (w0 + (j1 + 1) * dw), w * -1.f);
    return q;
  }
  bool inside(vec2 q, float pad) const {
    for (size_t i = 0; i < p.size(); i++) {
      vec2 e = norm(p[(i + 1) % p.size()] - p[i]), d = q - p[i];
      if (e.x * d.y - e.y * d.x < pad) return false;
    }
    return true;
  }
  int storey(float y) const {
    int k = 0;
    while (k + 1 < ns && y >= lv[k + 1] - DECK * .5f) k++;
    return k;
  }
  void unlock(vec2 q, int k) {
    if (k < 0 || k >= ns || !inside(q, .12f)) return;
    const int i = std::max(0, std::min(nu - 1, (int)floorf((dot(q, u) - u0) / du))), j = std::max(0, std::min(nw - 1, (int)floorf((dot(q, w) - w0) / dw)));
    if (fabsf(polyArea(cells(i, i, j, j))) > 2.4f) open[((size_t)k * nw + j) * nu + i] = 1;
  }
  void hit(const Breach &b) {
    if (b.kind == HK_FELL) return;
    const float R = b.half();
    if (b.level()) {
      for (int k : {storey(b.c.y - 1), storey(b.c.y + .7f)})
        if (b.c.y + .7f < y1 || k == storey(b.c.y - 1))
          for (vec2 o : {vec2{0, 0}, vec2{R, 0}, vec2{-R, 0}, vec2{0, R}, vec2{0, -R}}) unlock(vec2{b.c.x, b.c.z} + o, k);
      return;
    }
    const float a = b.c.y - std::min(b.dn, b.kind == HK_SAWN ? 1.1f : b.r * 1.16f), c = b.c.y + std::min(b.up, b.kind == HK_SAWN ? 1.f : b.r * 1.16f);
    const vec3 U = b.U();
    for (int k = 0; k < ns; k++) {
      if (std::min(c, lv[k + 1] - DECK) - std::max(a, lv[k]) < .06f) continue;
      for (int s = -1; s <= (b.in ? 1 : -1); s += 2)
        for (float t : {-1.f, 0.f, 1.f}) {
          const float X = std::max(R, b.kind == HK_SAWN ? .6f : b.r * 1.16f);  // all that can be seen into
          const vec3 q = b.c + b.n * (.75f * s) + U * (t < 0 ? -std::min(b.lf, X) : t > 0 ? std::min(b.rt, X) : 0.f);
          unlock({q.x, q.z}, k);
        }
    }
  }
  std::vector<Room> rooms() const {
    std::vector<Room> o;
    for (int k = 0; k < ns; k++)
      for (int j = 0; j < nw; j++)
        for (int i = 0; i < nu; i++)
          if (has(i, j, k)) o.push_back({i, j, k, lv[k], lv[k + 1] - DECK, cells(i, i, j, j)});
    return o;
  }
  // What is on the far side of an edge of a room: -1 the street, 0 a room still shut, 1 an open one.
  int beyond(const Room &q, vec2 m, vec2 n, int *ni = nullptr) const {
    const vec2 t = m + n * .3f;
    if (!inside(t, .02f)) return -1;
    const int i = std::max(0, std::min(nu - 1, (int)floorf((dot(t, u) - u0) / du))), j = std::max(0, std::min(nw - 1, (int)floorf((dot(t, w) - w0) / dw)));
    if (ni) *ni = j * nu + i;
    return has(i, j, q.k) ? 1 : 0;
  }
  static void prism(std::vector<Solid> &o, Poly q, float a, float b, int surf) {  // any convex outline: a solid holds six corners, so a rounder one is halved
    if (q.size() < 3 || b - a < .02f || fabsf(polyArea(q)) < .04f) return;
    if (q.size() > 6) {
      const size_t m = q.size() / 2;
      prism(o, Poly(q.begin(), q.begin() + m + 1), a, b, surf);
      Poly r(q.begin() + m, q.end());
      r.push_back(q[0]);
      prism(o, r, a, b, surf);
      return;
    }
    Kit k;
    k.solidPoly(q, a, b, surf);
    o.push_back(k.sol[0]);
  }
  // A floor or a roof, less the holes in it.
  void deck(std::vector<Solid> &o, const std::vector<Breach> &br, float a, float b, bool whole) const {
    std::vector<Poly> q{p};
    if (!whole)
      for (const Breach &h : br)
        if (h.kind != HK_FELL && h.level() && fabsf(h.c.y - b) < .7f) {
          const float R = h.half();
          const vec2 c{h.c.x, h.c.z};
          std::vector<Poly> r;
          for (Poly &e : q) {
            r.push_back(clipPoly(e, c - u * R, u * -1.f));
            r.push_back(clipPoly(e, c + u * R, u));
            const Poly m = clipPoly(clipPoly(e, c - u * R, u), c + u * R, u * -1.f);
            r.push_back(clipPoly(m, c - w * R, w * -1.f));
            r.push_back(clipPoly(m, c + w * R, w));
          }
          q.clear();
          for (Poly &e : r)
            if (e.size() > 2 && fabsf(polyArea(e)) > .04f) q.push_back(e);
        }
    for (Poly &e : q) prism(o, e, a, b, whole ? surf : (int)SF_WOOD);
  }
  // What is left to walk on and bump into.
  std::vector<Solid> solids(const std::vector<Breach> &br) const {
    std::vector<Solid> o;
    float from = y0;
    bool shut = true;
    for (int k = 0; k < ns; k++) {
      bool any = false;
      for (int q = 0; q < nu * nw; q++) any |= open[(size_t)k * nw * nu + q] != 0;
      if (!any) {
        shut = true;
        continue;
      }
      deck(o, br, from, lv[k] + .012f, shut);
      const float a = lv[k], b = lv[k + 1] - DECK;
      from = b;
      shut = false;
      auto row = [&](int j) {
        for (int i = 0; i < nu; i++)
          if (has(i, j, k)) return true;
        return false;
      };
      for (int j = 0; j < nw; j++) {
        if (!row(j)) {
          int e = j;
          while (e + 1 < nw && !row(e + 1)) e++;
          prism(o, cells(0, nu - 1, j, e), a, b, surf);
          j = e;
          continue;
        }
        for (int i = 0; i < nu; i++)
          if (!has(i, j, k)) {
            int e = i;
            while (e + 1 < nu && !has(e + 1, j, k)) e++;
            prism(o, cells(i, e, j, j), a, b, surf);
            i = e;
          }
      }
    }
    if (shut)
      prism(o, p, from, y1, surf);
    else
      deck(o, br, from, y1, false);
    for (const Room &q : rooms()) {
      for (size_t e = 0; e < q.p.size(); e++) {
        const vec2 A = q.p[e], B = q.p[(e + 1) % q.p.size()], d = norm(B - A), n{d.y, -d.x}, m = (A + B) * .5f;
        const float L = len(B - A);
        if (L < .12f) continue;
        int other = 0;
        const int bey = beyond(q, m, n, &other);
        if (bey == 0 || (bey == 1 && other < q.j * nu + q.i)) continue;  // a shut room is solid; a wall between two is made once
        const float th = bey < 0 ? WALL : .16f;
        const vec2 off = n * (bey < 0 ? -th * .5f : 0.f);
        struct Gap {
          float a, b, lo, hi;
        };
        std::vector<Gap> gap;
        std::vector<float> cut{0, L};
        for (const Breach &h : br) {
          if (h.kind == HK_FELL || h.level()) continue;
          const vec2 hn{h.n.x, h.n.z}, c{h.c.x, h.c.z};
          if (fabsf(dot(hn, n)) < .7f || fabsf(dot(m - c, n)) > .75f) continue;
          const float s = dot(c - A, d), g = dot(vec2{h.U().x, h.U().z}, d), R = h.half(), l = std::min(R, g > 0 ? h.lf : h.rt), r = std::min(R, g > 0 ? h.rt : h.lf);
          Gap t{std::max(0.f, s - l), std::min(L, s + r), h.c.y - (h.kind == HK_SAWN ? 1.2f : R), h.c.y + std::min(h.up, h.kind == HK_SAWN ? 1.08f : R)};
          if (h.foot || t.lo < q.y0 + .5f) t.lo = std::min(t.lo, q.y0);
          if (t.hi > q.y1 - .45f) t.hi = q.y1;
          if (t.a >= t.b || t.hi <= q.y0 + .3f || t.lo >= q.y1) continue;
          gap.push_back(t);
          cut.push_back(t.a);
          cut.push_back(t.b);
        }
        std::sort(cut.begin(), cut.end());
        for (size_t s = 0; s + 1 < cut.size(); s++) {
          const float sa = cut[s], sb = cut[s + 1], sm = (sa + sb) * .5f;
          if (sb - sa < .02f) continue;
          std::vector<vec2> y;
          for (const Gap &t : gap)
            if (sm > t.a && sm < t.b) y.push_back({t.lo, t.hi});
          std::sort(y.begin(), y.end(), [](vec2 a, vec2 b) { return a.x < b.x; });
          float at = q.y0;
          y.push_back({q.y1, q.y1});
          for (vec2 t : y) {
            if (t.x - at > .05f) {
              const vec2 c = A + d * sm + off;
              Kit k;
              k.solid(SOL_BOX, {c.x, 0, c.y}, {(sb - sa) * .5f, 0, th * .5f}, atan2f(d.y, d.x), at, t.x, t.x, surf);
              o.push_back(k.sol[0]);
            }
            at = std::max(at, t.y);
          }
        }
      }
      for (const Item &t : goods(q, br))
        if (t.h.y > .2f) {
          Kit k;
          k.solid(SOL_BOX, {t.c.x, 0, t.c.z}, {t.h.x, 0, t.h.z}, atan2f(u.y, u.x), t.c.y - t.h.y, t.c.y + t.h.y, t.c.y + t.h.y, SF_WOOD);
          o.push_back(k.sol[0]);
        }
    }
    return o;
  }

  // ---- what people keep in their rooms ----
  enum { IT_SOFA, IT_CHAIR, IT_TABLE, IT_TV, IT_BED, IT_NIGHT, IT_WARDROBE, IT_BOOKS, IT_FRIDGE, IT_STOVE, IT_SINK, IT_TUB, IT_TOILET, IT_DESK, IT_FILES, IT_RACK, IT_CRATES, IT_COUNTER, IT_LAMP, IT_PLANT, IT_N };
  static vec3 size(int k) {  // half width, half height, half depth
    static const vec3 s[IT_N] = {{1.0f, .42f, .45f}, {.42f, .45f, .42f}, {.60f, .38f, .42f}, {.52f, .55f, .28f}, {.78f, .32f, 1.02f}, {.24f, .28f, .22f}, {.62f, 1.0f, .30f},
                                 {.55f, .98f, .17f}, {.36f, .88f, .36f}, {.38f, .47f, .34f}, {.75f, .47f, .32f}, {.40f, .30f, .80f}, {.22f, .40f, .34f}, {.78f, .38f, .40f},
                                 {.24f, .68f, .33f}, {.85f, 1.05f, .28f}, {.62f, .60f, .50f}, {1.1f, .52f, .32f}, {.20f, .80f, .20f}, {.22f, .55f, .22f}};
    return s[k];
  }
  uint32_t mark(const Room &q) const { return seed * 7919u + (uint32_t)(q.i * 131 + q.j * 1721 + q.k * 23); }
  // 0 shop, 1 living room, 2 bedroom, 3 kitchen, 4 bathroom, 5 office, 6 store room
  int use(const Room &q) const {
    Rng r(mark(q));
    if (q.k == 0 && lv[0] < terrainY(p[0].x, p[0].y) + 1) return q.j == 0 ? 0 : r.chance(.6f) ? 6 : 0;
    if (ns > 9) return r.chance(.8f) ? 5 : 6;
    static const int k[] = {1, 2, 3, 1, 2, 4, 1, 2};
    return k[r.i(8)];
  }
  // The box of a room in the terms of the house: x along the front, z negative going in.
  bool box(const Room &q, float &x0, float &x1, float &z0, float &z1) const {
    x0 = u0 + q.i * du + .34f;
    x1 = u0 + (q.i + 1) * du - .34f;
    z1 = -(w0 + q.j * dw + .40f);
    z0 = -(w0 + (q.j + 1) * dw - .34f);
    for (float x : {x0, x1})
      for (float z : {z0, z1})
        if (!inside(u * x - w * z, .1f)) return false;
    return true;
  }
  vec3 world(float x, float y, float z) const {
    const vec2 q = u * x - w * z;
    return {q.x, y, q.y};
  }
  std::vector<Item> goods(const Room &q, const std::vector<Breach> &br) const {
    std::vector<Item> o;
    float x0, x1, z0, z1;
    if (!box(q, x0, x1, z0, z1)) return o;
    Rng r(mark(q) + 77);
    const float W = x1 - x0, D = z1 - z0;
    // side 0: along the back wall, 1: the left one, 2: the right one, 3: out in the room. s: how far along
    auto put = [&](int k, int side, float s) {
      vec3 h = size(k);
      const bool turned = side == 1 || side == 2;
      vec3 e = turned ? vec3{h.z, h.y, h.x} : h;
      if (e.x * 2 > W || e.z * 2 > D) return;
      float x = side == 1 ? x0 + e.x : side == 2 ? x1 - e.x : lerpM(x0 + e.x, x1 - e.x, s), z = side == 0 ? z0 + e.z : lerpM(z0 + e.z, z1 - e.z, side == 3 ? .5f : s);
      if (k == IT_BED && side == 0) z = z0 + e.z;
      for (const Item &t : o)
        if (fabsf(t.x - x) < e.x + t.h.x + .05f && fabsf(t.z - z) < e.z + t.h.z + .05f) return;
      const vec3 c = world(x, q.y0 + .012f + h.y, z);
      for (const Breach &b : br)
        if (b.kind != HK_FELL && len(b.c - c) < b.r * (b.kind == HK_SAWN ? .9f : .85f) + std::max(e.x, e.z)) return;  // that one is all over the street now
      o.push_back({k, c, e, x, z, side == 1 ? 1 : side == 2 ? 3 : 0});
    };
    switch (use(q)) {
      case 0:
        for (int s = 1; s < 3; s++) put(IT_RACK, s, .1f), put(IT_RACK, s, r.r(.5f, .7f));
        put(IT_COUNTER, 0, r.r(.2f, .5f));
        put(IT_RACK, 0, 1);
        break;
      case 1:
        put(IT_SOFA, 0, r.r(.2f, .8f));
        put(IT_TABLE, 3, .5f);
        put(IT_TV, r.chance(.5f) ? 1 : 2, .4f);
        put(IT_BOOKS, 0, 0);
        put(IT_LAMP, 0, 1);
        put(IT_CHAIR, r.chance(.5f) ? 1 : 2, .75f);
        put(IT_PLANT, 2, 0);
        break;
      case 2:
        put(IT_BED, 0, r.r(.3f, .7f));
        put(IT_NIGHT, 0, 0);
        put(IT_LAMP, 0, 1);
        put(IT_WARDROBE, r.chance(.5f) ? 1 : 2, .5f);
        put(IT_BOOKS, r.chance(.5f) ? 1 : 2, .8f);
        break;
      case 3:
        put(IT_FRIDGE, 0, 0);
        put(IT_SINK, 0, .5f);
        put(IT_STOVE, 0, 1);
        put(IT_TABLE, 3, .4f);
        put(IT_CHAIR, 3, .95f);
        break;
      case 4:
        put(IT_TUB, r.chance(.5f) ? 1 : 2, .2f);
        put(IT_TOILET, 0, .5f);
        put(IT_SINK, 0, 0);
        break;
      case 5:
        put(IT_DESK, 0, .15f);
        put(IT_FILES, 0, .6f);
        put(IT_FILES, 0, .75f);
        put(IT_DESK, r.chance(.5f) ? 1 : 2, .6f);
        put(IT_PLANT, 0, 1);
        put(IT_BOOKS, 1, 0);
        break;
      default:
        put(IT_RACK, 0, .1f);
        put(IT_RACK, 0, .9f);
        put(IT_CRATES, 1, .5f);
        put(IT_CRATES, 2, r.r(.4f, .8f));
        break;
    }
    return o;
  }
  // Draws one of them standing on y = 0 around the origin, its face to +z.
  static void draw(MB &m,int k,Rng &r,int ward=2,bool live=true,const Kit::ShopBay *shop=nullptr){
    if(shop)ward=shop->style;
    const vec3 h=size(k);
    const Finish edge=S(0x121823,M_STEEL,.34f,0,.62f);
    const Finish led=S(hFill[ward],live?M_GLOW:M_METAL,.24f,live?.91f:0.f);
    const Finish neon=S(shop?shop->hue:hKey[ward],live?M_GLOW:M_METAL,.32f,live?.76f:0.f);
    auto screen=[&](vec3 at,float a,float b){
      m.st=edge;m.roundBox(at,{a,b,.027f},.018f);
      at.z+=.028f;
      m.st=S(0x041422,M_METAL,.20f,.014f,.38f);
      m.box(at,{a*.958f,b*.924f,.003f});
      if(!live)return;
      m.st=neon;m.box(at+vec3{0,b*.70f,.004f},{a*.85f,b*.055f,.002f});
      for(int j=0;j<7;j++){
        float y=b*(.13f+.45f*r.f());
        m.st=j%3?led:neon;
        m.box(at+vec3{a*(j*.12f-.78f),y*.5f-.56f*b,.005f},{a*.04f,y*.5f,.002f});
      }
      m.st=led;
      for(int i=0;i<4;i++)m.box(at+vec3{.48f*a,(.27f-.25f*i)*b,.005f},{a*r.r(.12f,.29f),b*.025f,.002f});
    };
    static const unsigned cloth[]={0x94234d,0x35384c,0x326468,0xa54a29,0x32405f,0x613451};
    const Finish wood=S(ward==4?0x50342e:0x2a323f,ward==4?M_WOOD:M_STEEL,.43f,0,.41f);
    const Finish steel=S(0x9199a2,M_METAL,.30f,0,.66f),white=S(0x929eab,M_PLAIN,.29f);
    const vec3 fab=rgb(cloth[r.i(6)]);
    switch (k) {
      case IT_SOFA:
        m.st = S(fab, M_CLOTH, .95f);
        m.roundBox({0, .22f, .02f}, {h.x, .14f, h.z}, .05f);
        m.roundBox({0, .56f, -h.z + .12f}, {h.x, .28f, .12f}, .06f);
        for (float s : {-1.f, 1.f}) m.roundBox({s * (h.x - .1f), .40f, .04f}, {.1f, .2f, h.z - .06f}, .06f);
        m.st = S(fab * 1.15f, M_CLOTH, .95f);
        for (float s : {-.44f, .44f}) m.roundBox({s, .42f, .10f}, {.42f, .08f, .32f}, .05f);
        m.st = wood;
        for (float s : {-1.f, 1.f})
          for (float t : {-1.f, 1.f}) m.box({s * (h.x - .1f), .04f, t * (h.z - .08f)}, {.03f, .04f, .03f}, 8);
        break;
      case IT_CHAIR:
        m.st = wood;
        for (float s : {-1.f, 1.f}) {
          m.box({s * .19f, .22f, .19f}, {.02f, .22f, .02f});
          m.box({s * .19f, .45f, -.19f}, {.02f, .45f, .02f});
        }
        for (float y : {.62f, .74f, .86f}) m.box({0, y, -.19f}, {.19f, .03f, .012f});
        m.st = S(fab, M_CLOTH, .9f);
        m.roundBox({0, .46f, 0}, {.22f, .03f, .22f}, .02f);
        break;
      case IT_TABLE:
        m.st = wood;
        m.roundBox({0, h.y * 2 - .025f, 0}, {h.x, .025f, h.z}, .01f);
        for (float s : {-1.f, 1.f})
          for (float t : {-1.f, 1.f}) m.box({s * (h.x - .07f), h.y - .02f, t * (h.z - .07f)}, {.028f, h.y - .02f, .028f}, 8);
        m.st = S(0xe8e4d8, M_PLAIN, .2f);
        m.cyl({.2f, h.y * 2, .1f}, {.2f, h.y * 2 + .012f, .1f}, .12f, .12f, 12);
        m.st = S(0xb03a2a, M_PLAIN, .3f);
        m.cyl({-.2f, h.y * 2, -.05f}, {-.2f, h.y * 2 + .1f, -.05f}, .035f, .04f, 9);
        break;
      case IT_TV:
        m.st=wood;m.roundBox({0,.245f,0},{h.x,.245f,h.z},.042f);
        m.st=steel;m.box({0,.60f,-.085f},{.16f,.12f,.044f});
        screen({0,.816f,-.03f},.506f,.282f);
        m.st=led;m.box({0,.16f,h.z},{.42f,.008f,.009f});
        break;
      case IT_BED:
        m.st = wood;
        m.box({0, .5f, -h.z + .03f}, {h.x, .5f, .03f});
        m.box({0, .15f, 0}, {h.x, .1f, h.z});
        m.st=neon;m.box({0,.92f,-h.z+.065f},{h.x*.92f,.011f,.008f});
        m.st=led;m.box({0,.158f,h.z},{h.x-.03f,.006f,.009f});
        m.st = S(0xe6e2d8, M_CLOTH, .95f);
        m.roundBox({0, .36f, .03f}, {h.x - .03f, .13f, h.z - .05f}, .05f);
        m.st = S(fab, M_CLOTH, .95f);
        m.roundBox({0, .39f, .28f}, {h.x + .02f, .13f, h.z - .27f}, .05f);
        m.st = S(0xf2efe6, M_CLOTH, .95f);
        for (float s : {-.36f, .36f}) m.roundBox({s, .54f, -h.z + .30f}, {.31f, .07f, .19f}, .06f);
        break;
      case IT_NIGHT:
        m.st = wood;
        m.box({0, h.y, 0}, h);
        m.st = S(rgb(0xc8a86a), M_METAL, .3f, 0, .8f);
        for (float y : {.18f, .40f}) m.ball({0, y, h.z + .01f}, {.015f, .015f, .015f}, 6, 4);
        break;
      case IT_WARDROBE:
        m.st = wood;
        m.box({0, h.y, 0}, h);
        m.st = S(wood.col * .86f, M_WOOD, .6f);
        for (float s : {-1.f, 1.f}) m.box({s * h.x * .5f, h.y, h.z + .008f}, {h.x * .46f, h.y - .08f, .008f}, 16);
        m.st = steel;
        for (float s : {-1.f, 1.f}) m.box({s * .05f, h.y, h.z + .025f}, {.008f, .06f, .01f});
        break;
      case IT_BOOKS:
        m.st = wood;
        for (float s : {-1.f, 1.f}) m.box({s * (h.x - .012f), h.y, 0}, {.012f, h.y, h.z});
        m.box({0, h.y, -h.z + .008f}, {h.x, h.y, .008f});
        for (int f = 0; f < 6; f++) {
          const float y = .05f + f * (h.y * 2 - .06f) / 5;
          m.st = wood;
          m.box({0, y, 0}, {h.x, .012f, h.z});
          if (f == 5) break;
          for (float x = -h.x + .04f; x < h.x - .05f;) {
            const float w = r.r(.012f, .03f), t = r.r(.11f, .15f);
            if (r.chance(.12f)) {
              x += .09f;
              continue;
            }
            m.st = S(vec3{r.r(.15f, .8f), r.r(.12f, .5f), r.r(.12f, .5f)}, M_CLOTH, .8f);
            m.box({x + w, y + .012f + t, .02f}, {w, t, .09f}, 4);
            x += 2 * w + .002f;
          }
        }
        break;
      case IT_FRIDGE:
        m.st = S(0xe4e2d6, M_CARPAINT, .3f);
        m.roundBox({0, h.y, -.02f}, {h.x, h.y, h.z - .03f}, .03f);
        m.roundBox({0, h.y * .66f, h.z - .03f}, {h.x - .01f, h.y * .63f, .03f}, .02f);
        m.roundBox({0, h.y * 1.68f, h.z - .03f}, {h.x - .01f, h.y * .30f, .03f}, .02f);
        m.st = steel;
        m.box({-h.x + .06f, h.y * 1.1f, h.z + .02f}, {.012f, .16f, .014f});
        m.box({-h.x + .06f, h.y * 1.58f, h.z + .02f}, {.012f, .09f, .014f});
        for (int i = 0; i < 6; i++) {
          m.st = S(vec3{r.r(.2f, .95f), r.r(.2f, .95f), r.r(.2f, .8f)}, M_PLAIN, .6f);
          m.box({r.r(-.2f, .25f), r.r(.7f, 1.6f), h.z + .003f}, {r.r(.02f, .06f), r.r(.02f, .06f), .002f});
        }
        break;
      case IT_STOVE:
        m.st = white;
        m.roundBox({0, h.y, 0}, h, .02f);
        m.box({0, h.y * 2 + .09f, -h.z + .03f}, {h.x, .09f, .03f});
        m.st = S(0x141416, M_PLAIN, .2f);
        m.box({0, h.y * .95f, h.z + .004f}, {h.x * .7f, .15f, .004f}, 16);
        for (float s : {-.17f, .17f})
          for (float t : {-.13f, .13f}) m.cyl({s, h.y * 2, t}, {s, h.y * 2 + .015f, t}, .085f, .085f, 10);
        m.st = steel;
        m.box({0, h.y * 1.42f, h.z + .03f}, {h.x * .75f, .012f, .012f});
        for (int i = 0; i < 5; i++) m.cyl({-.26f + i * .13f, h.y * 1.7f, h.z}, {-.26f + i * .13f, h.y * 1.7f, h.z + .03f}, .02f, .016f, 8);
        break;
      case IT_SINK:
        m.st = wood;
        m.box({0, h.y - .03f, 0}, {h.x, h.y - .03f, h.z - .02f});
        for (float s : {-.5f, 0.f, .5f}) {
          m.st = S(wood.col * 1.15f, M_WOOD, .55f);
          m.box({s * h.x * 1.3f, h.y - .05f, h.z - .01f}, {h.x * .3f, h.y * .72f, .01f}, 16);
        }
        m.st = S(0xc8c4b4, M_STONE, .3f, 0, 1);
        m.box({0, h.y * 2 - .02f, 0}, {h.x + .01f, .02f, h.z});
        m.st = steel;
        m.box({.1f, h.y * 2 + .002f, .02f}, {.26f, .004f, .2f});
        m.st = S(0x505658, M_METAL, .4f, 0, .6f);
        m.box({.1f, h.y * 2 + .005f, .02f}, {.22f, .003f, .16f});
        m.st = steel;
        m.tube({{.1f, h.y * 2, -.2f}, {.1f, h.y * 2 + .2f, -.2f}, {.1f, h.y * 2 + .24f, -.12f}, {.1f, h.y * 2 + .19f, -.06f}}, .012f, 6);
        break;
      case IT_TUB:
        m.st = white;
        m.roundBox({0, h.y, 0}, h, .08f);
        m.st = S(0xb8c4c4, M_PLAIN, .2f);
        m.roundBox({0, h.y * 2 - .02f, 0}, {h.x - .07f, .03f, h.z - .08f}, .03f);
        m.st = steel;
        m.cyl({0, .62f, -h.z + .05f}, {0, .62f, -h.z + .18f}, .018f, .014f, 7);
        break;
      case IT_TOILET:
        m.st = white;
        m.roundBox({0, .56f, -h.z + .1f}, {.2f, .2f, .1f}, .03f);
        m.cyl({0, 0, .05f}, {0, .36f, .06f}, .1f, .18f, 12);
        m.cyl({0, .36f, .06f}, {0, .40f, .06f}, .2f, .2f, 14);
        m.st = S(0x8a5a34, M_WOOD, .4f);
        m.cyl({0, .40f, .06f}, {0, .42f, .06f}, .19f, .19f, 14);
        break;
      case IT_DESK:
        m.st = wood;
        m.box({0, h.y * 2 - .02f, 0}, {h.x, .02f, h.z});
        for (float s : {-1.f, 1.f}) m.box({s * (h.x - .2f), h.y - .02f, 0}, {.18f, h.y - .02f, h.z - .04f}, 8);
        m.st = steel;
        for (float s : {-1.f, 1.f})
          for (float y : {.2f, .42f, .62f}) m.box({s * (h.x - .2f), y, h.z - .03f}, {.05f, .01f, .012f});
        m.st=edge;
        m.box({-.16f,1.f,-.16f},{.05f,.24f,.033f});
        screen({-.16f,1.115f,-.115f},.46f,.235f);
        m.st=edge;m.box({-.16f,.772f,.175f},{.25f,.012f,.093f});
        for(int i=0;i<4;i++){
          m.st=i==3?neon:steel;m.box({-.16f,.786f,.106f+i*.042f},{.215f,.002f,.011f});
        }
        m.st=wood;m.roundBox({.56f,.95f,-.14f},{.129f,.19f,.15f},.018f);
        m.st=led;m.box({.56f,1.03f,.013f},{.081f,.006f,.004f});
        break;
      case IT_FILES:
        m.st=edge;m.box({0,h.y,0},h);
        for(int j=0;j<8;j++){
          float y=.105f+j*.164f;
          m.st=wood;m.box({0,y,h.z+.006f},{h.x-.015f,.077f,.01f});
          m.st=edge;m.box({-.05f,y,h.z+.020f},{.117f,.023f,.005f});
          m.st=j%3?led:neon;m.box({.15f,y,h.z+.019f},{.019f,.007f,.004f});
        }
        break;
      case IT_RACK:
        m.st=edge;
        m.box({0,h.y,-h.z+.03f},{h.x,h.y,.03f});
        if(ward==0||ward==5||ward==8){
          for(int i=-1;i<=1;i++){
            float x=i*.551f;
            m.st=wood;m.roundBox({x,h.y,0},{.263f,h.y,.25f},.023f);
            for(int j=0;j<10;j++){
              float y=.165f+j*.191f;
              m.st=edge;m.box({x,y,.258f},{.231f,.08f,.012f});
              m.st=steel;m.box({x-.062f,y,.274f},{.113f,.018f,.007f});
              m.st=j%3?led:neon;m.box({x+.154f,y,.274f},{.025f,.01f,.009f});
            }
          }
          break;
        }
        m.st=S(0x5a6468,M_METAL,.5f,0,.2f);
        for (float s : {-1.f, 1.f})
          for (float t : {-1.f, 1.f}) m.box({s * (h.x - .02f), h.y, t * (h.z - .02f)}, {.018f, h.y, .018f});
        for (int f = 0; f < 5; f++) {
          const float y = .1f + f * .47f;
          m.st = S(0x6a7478, M_METAL, .5f, 0, .2f);
          m.box({0, y, 0}, {h.x, .014f, h.z});
          m.st=f%2?neon:led;m.box({0,y,h.z},{h.x-.066f,.007f,.004f});
          if(f<4&&ward==1){
            // Behind the club: smoked glass with shoulder, cap and foil.
            for(int j=0;j<9;++j){
              float x=(j-4)*.174f,z=.055f;
              float top=y+r.r(.197f,.263f);
              unsigned bottle[]={0x143032,0x522036,0x563119,0x233541};
              m.st=S(bottle[(f+j/3)%4],M_CARPAINT,.18f,0,.41f);
              m.cyl({x,y+.011f,z},{x,top,z},.06f,.058f,7);
              m.cyl({x,top,z},{x,top+.033f,z},.058f,.024f,7,false);
              m.cyl({x,top+.033f,z},{x,top+.118f,z},.024f,.023f,7,false);
              m.st=S((j/3+f)%2?0xcea85b:0xb49996,M_METAL,.31f,0,.45f);
              m.cyl({x,top+.093f,z},{x,top+.122f,z},.026f,.027f,7);
              m.st=S(j%2?0xbb9477:0x9ba6bc,M_PLAIN,.50f);
              m.cyl({x,y+.061f,z},{x,y+.146f,z},.061f,.061f,7,false);
            }
            continue;
          }
          for (float x = -h.x + .08f; x < h.x - .12f && f < 4;) {
            const float w = r.r(.05f, .16f), t = r.r(.07f, .18f);
            static const unsigned goods_[] = {0xb08a5a, 0xa87c4c, 0xc8b088, 0xb0342a, 0x2a5a8a, 0xd8b23a, 0x3a7a4a, 0xe0ddd0};
            m.st = S(goods_[r.i(8)], M_PLAIN, .8f);
            if (r.chance(.25f))
              m.cyl({x + w * .7f, y + .014f, .02f}, {x + w * .7f, y + .014f + t * 1.4f, .02f}, w * .6f, w * .6f, 9);
            else
              m.box({x + w, y + .014f + t, r.r(-.04f, .04f)}, {w, t, h.z * r.r(.55f, .85f)}, 4);
            x += 2 * w + r.r(.01f, .08f);
          }
        }
        break;
      case IT_CRATES:
        for (int i = 0; i < 4; i++) {
          const float s = r.r(.20f, .28f), x = i == 3 ? r.r(-.1f, .1f) : (i - 1) * .4f, y = i == 3 ? .54f : 0;
          m.st = S(i&1?0x333d48:0x654130,M_CORRUGATE,.66f);
          m.box({x, y + s, r.r(-.12f, .12f)}, {.19f, s, .22f});
          m.st = S(0xd8c49a, M_PLAIN, .6f);
          m.box({x, y + 2 * s + .001f, 0}, {.19f, .002f, .025f}, 4);
        }
        break;
      case IT_COUNTER:
        m.st = wood;
        m.box({0, h.y - .02f, 0}, {h.x - .03f, h.y - .02f, h.z - .03f});
        m.st = S(0x2a2c30, M_STONE, .2f, 0, 1);
        m.box({0, h.y * 2 - .02f, 0}, {h.x, .02f, h.z});
        m.st=edge;
        m.box({0,.566f,h.z-.006f},{h.x-.08f,.287f,.032f});
        m.st=led;m.box({0,.908f,h.z},{h.x-.072f,.011f,.021f});
        m.st=neon;m.box({0,.163f,h.z},{h.x-.072f,.012f,.021f});
        Kit::decal(m,{-.94f,.388f,h.z+.028f},{1.88f,0,0},{0,.353f,0},shop?shop->art:Kit::hTenant[2*ward],live?.51f:0.f);
        m.st=edge;m.cyl({.47f,1.03f,0},{.47f,1.26f,0},.038f,.032f,8);
        screen({.47f,1.325f,.053f},.249f,.146f);
        for(int i=0;i<3;i++){
          float x=-.785f+.133f*i;
          m.st=steel;m.cyl({x,1.04f,0},{x,1.223f,0},.052f,.05f,10);
          m.st=i?led:neon;m.cyl({x,1.17f,0},{x,1.185f,0},.051f,.051f,10,false);
        }
        break;
      case IT_LAMP:
        m.st=edge;m.cyl({0,0,0},{0,.07f,0},.17f,.134f,14);
        m.cyl({0,.07f,0},{0,1.58f,0},.046f,.038f,8);
        for(float x:{-.055f,.055f}){
          m.st=x>0?led:neon;m.cyl({x,.14f,0},{x,1.5f,0},.016f,.016f,8);
        }
        break;
      default:
        m.st = S(0x353a43,M_STEEL,.57f,0,.47f);
        m.cyl({0, 0, 0}, {0, .3f, 0}, .12f, .17f, 10);
        for (int i = 0; i < 9; i++) {
          const float a = i * 2.4f, l = r.r(.35f, .7f);
          m.st = S(vec3{.16f, r.r(.30f, .44f), .14f}, M_PLAIN, .7f);
          const vec3 q{cosf(a) * .22f, .3f + l, sinf(a) * .22f}, e{cosf(a) * .30f, .24f + l * .8f, sinf(a) * .30f};
          m.cyl({0, .3f, 0}, q, .02f, .035f, 4, false);
          m.cyl(q, e, .035f, .004f, 4, false);
        }
        break;
    }
  }
};
// Draws what a wrecked house shows of itself.
