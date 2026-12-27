#pragma once
#include "vehicles/Models.hpp"
namespace HAL {
struct Ln {
  int k;
  float a, b;
};  // a pillar edge: 0 = a metres behind the front edge, 1 = a metres before the rear edge, 2 = at x = a on the belt leaning to b at the gutter
struct Win {
  Ln f, r;
  int door;
};  // a side window between two edges; door 0 front, 1 rear, -1 fixed

struct CarBuild {
  int kind, q;
  const VehSpec &s;
  BodySkin sh;
  CarModel &o;
  const bool hi;
  const float step;  // q: level of detail, 0 near, 1 middle
  const Finish paint = S(0xffffff, M_CARPAINT, .255f), trim = S(0x17191b, M_PLAIN, .55f), rubber = S(0x0e0f10, M_PLAIN, .75f),
               chrome = S(0xced2d6, M_METAL, .16f, 0, .95f), alu = S(0xa9aeb2, M_METAL, .32f, 0, .85f), dark = S(0x08090a, M_PLAIN, .95f),
               pan = S(0x141516, M_PLAIN, .95f);
  Finish pane = S(0x37484e, M_PANE, .05f, 0, .18f);
  CarBuild(int k, int lod, const CarDef &d, CarModel &m) : kind(k), q(lod), s(VEH[k]), sh(d), o(m), hi(lod == 0), step(lod ? .235f : d.fine ? .061f : .046f) {
    if (!hi) pane = S(0x10161a, M_METAL, .07f, 0, .30f);
  }
  int n(int a) const { return hi ? a : std::max(1, (a + 2) / 4); }

  // Builds the right-hand half and mirrors it.
  template <class F>
  void both(Mesh &d, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(d, t);
    addMesh(d, t, true);
  }
  template <class F>
  void pair(Mesh &l, Mesh &r, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  vec3 F(float t, float w, float dep = 0) const {
    return dep ? sh.skin(t, w, -dep) : sh.tub(t, w);
  }  // nose: t metres round from the middle, dep metres below the skin
  vec3 B(float t, float w, float dep = 0) const { return dep ? sh.skin(sh.L - t, w, -dep) : sh.tub(sh.L - t, w); }  // tail
  // The retrofit is cut on the actual curved panels. Dimensions in metres.
  void streetMetal();
  mat4 on(float u, float w, float off = 0) const {
    vec3 p = sh.skin(u, w, off), nn = sh.nrm(u, w), up = norm(projPlane({0, 1, 0}, nn));
    return mTrans(p) * mQuat(qbasis(cross(up, nn), up));
  }  // frame on the skin: x to the right of someone facing it, z out
  // A printed panel that follows the skin; side -1 puts it on the left with the text still readable.
  void decal(Mesh &d, float u, float w, float W, float H, vec4 uv, int lr = 1, float em = 0, vec3 tint = {1, 1, 1}, float off = .006f, int nx = 10) {
    MB m(&d);
    m.st = S(tint, M_SIGN, .4f, em);
    uint32_t b = (uint32_t)d.v.size();
    const int ny = hi ? std::max(5,int(H*60)) : 5;
    if(hi)nx=std::max(nx,int(W*36));
    for (int j = 0; j <= ny; j++)
      for (int i = 0; i <= nx; i++) {
        float a = (float)i / nx, c = (float)j / ny, uu = u - (a - .5f) * W * lr, ww = w + (c - .5f) * H;
        vec3 p = sh.skin(uu, ww, off), n = sh.nrm(uu, ww);
        p.z *= lr;
        n.z *= lr;
        m.vert(p, n, {lerpM(uv.x, uv.z, a), lerpM(uv.y, uv.w, c)});
      }
    for (int j = 0; j < ny; j++)
      for (int i = 0; i < nx; i++) {
        uint32_t k = b + j * (nx + 1) + i;
        m.tri(k, k + 1, k + nx + 2);
        m.tri(k, k + nx + 2, k + nx + 1);
      }
  }
  static void flag(Mesh &d, const mat4 &X, float W, float H, vec4 uv, float em = 0) {
    MB m(&d);
    flag(m, X, W, H, uv, em);
  }
  static void flag(MB &m, const mat4 &X, float W, float H, vec4 uv, float em = 0, vec3 tint = {1, 1, 1}) {
    mat4 k = m.X;
    m.X = k * X;
    m.st = S(tint, M_SIGN, .45f, em);
    m.quadUV({-W / 2, -H / 2, 0}, {W / 2, -H / 2, 0}, {W / 2, H / 2, 0}, {-W / 2, H / 2, 0}, uv);
    m.X = k;
  }  // flat printed quad facing local +z

  // ---- flanks ----
  float archX(float w, bool rear, bool aft) const {
    float ax = rear ? sh.d.axR : sh.d.axF, dy = std::max(0.f, w - sh.d.wy), r = sh.d.ra;
    float e = dy < r ? sqrtf(r * r - dy * dy) : 0;
    return aft ? ax - e : ax + e;
  }
  float low(float x) const {
    const CarDef &d = sh.d;
    float y = x > d.axF ? d.yF : x < d.axR ? d.yR : d.yb;
    for (float ax : {d.axF, d.axR})
      if (fabsf(x - ax) < d.ra) y = std::max(y, d.wy + sqrtf(d.ra * d.ra - (x - ax) * (x - ax)));
    return y;
  }
  Cuts rows() const {
    if(hi)return {0,.04f,.086f,.132f,.18f,.224f,.268f,.311f,.355f,.39f,.425f,.46f,.496f,.531f,.566f,.602f,.635f,.668f,.7f,.723f,.746f,.769f,.792f,.815f,.838f,.86f,.93f,1};
    if (kind == VK_CAB || kind == VK_POLICE || kind == VK_LIMO || kind == VK_SEDAN)
      return hi ? Cuts{0,.12f,.25f,.38f,.42f,.46f,.5f,.54f,.58f,.62f,.7f,.753f,.807f,.86f,1}
                : Cuts{0,.28f,.39f,.45f,.5f,.56f,.7f,.86f,1};
    return hi ? Cuts{0, .12f, .25f, .38f, .5f, .6f, .7f, .753f, .807f, .86f, 1} : Cuts{0, .35f, .7f, .86f, 1}; }
  float row(float u, float w0, float v) const {
    float y1 = sh.sh(u) - sh.d.rs, a = sh.d.rs * PI / 2;
    if (kind == VK_SPORT && w0 > y1 - sh.d.rs) {  // the top of the arch is already on the rounded shoulder
      const float top = y1 + a;
      y1 = lerpM(y1, lerpM(w0, top, .4f), smooth(y1 - sh.d.rs, y1, w0));
      a = top - y1;
    }
    return v < .7f ? lerpM(w0, y1, v / .7f) : v < .86f ? lerpM(y1, y1 + a, (v - .7f) / .16f) : lerpM(y1 + a, sh.wTop(u), (v - .86f) / .14f);
  }
  Cuts cols(float x0, float x1) const {  // columns that hit the arch exactly
    std::vector<float> k{x0, x1};
    const CarDef &d = sh.d;
    for (bool r : {false, true}) {
      float ax = r ? d.axR : d.axF, yb = r ? d.yR : d.yF;
      for (int i = 0, m = hi ? 42 : 10; i <= m; i++) {
        float a = -cosf(PI * i / m) * d.ra;
        k.push_back(ax + a * .9995f);
      }
      k.push_back(archX(yb, r, r));
      k.push_back(archX(d.yb, r, !r));
    }
    Cuts o;
    std::sort(k.begin(), k.end());
    std::vector<float> in;
    for (float a : k)
      if (a >= x0 && a <= x1) in.push_back(a);
    for (size_t i = 0; i + 1 < in.size(); i++) {
      float g = in[i + 1] - in[i];
      if (g < .004f) continue;
      int m = std::max(1, (int)(g / step + .5f));
      for (int j = 0; j < m; j++) o.push_back(in[i] + g * j / m);
    }
    o.push_back(x1);
    return o;
  }
  typedef std::function<float(float)> Edge;  // x of a shut line at a height
  static Edge line(float bottom, float top, float y0 = .3f, float y1 = .95f, float bow = 0) {
    return [=](float w) {
      float t = sat((w - y0) / (y1 - y0));
      return lerpM(bottom, top, t) + bow * 4 * t * (1 - t);
    };
  }
  // Where row v of a panel meets a leaning column: x depends on the height and the height on x (the arch cuts in). Returns the skin coordinates.
  vec2 shut(const Edge &x, float v, float gap) const {
    float w = lerpM(sh.d.yb, .95f, std::min(1.f, v / .8f)), u = 0;
    for (int i = 0; i < 7; i++) {
      float X = x(std::min(w, .95f));
      u = sh.uOf(X);
      w = lerpM(w, row(u, std::max(sh.d.yb + gap, low(X)), v), i < 6 ? .7f : 1.f);
    }
    return {u, w};
  }
  // The pillar or sill edge you see down a shut line, and what is left when the door is gone.
  bool separateCoachQuarter() const {
    return kind==VK_CAB||kind==VK_POLICE||kind==VK_SEDAN||kind==VK_SUV||kind==VK_LIMO;
  }
  // With the arch on a different patch the sill height stays constant.
  // This avoids a second intersection when a swept pillar passes above
  // a wheel. Door, rubber seal and quarter use the same height mapping.
  vec2 coachShut(const Edge &e,float v,float floor) const {
    float w=lerpM(floor,.95f,std::min(v/.7f,1.f));
    float u=0;
    for(int i=0;i<5;i++){
      u=sh.uOf(e(std::min(w,.95f)));
      w=row(u,floor,v);
    }
    return {u,w};
  }
  void coachQuarter(float tail,const Edge &e);
  void jamb(const Edge &e);
  // Wing or quarter: fixed end x0 at one side, a shut line at the other.
  void wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi);
  void lipAndWell(Mesh &d, bool rear);



























  void rocker(Mesh &d, Finish f);
  // A door: outer skin, inner trim and pocket. Left and right go to different parts.
  void door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY);
  void handle(Pen &k, float x, float y);
  Finish handleF = S(0x17191b, M_PLAIN, .45f);
  void moulding(Mesh &d, float xa, float xb, float y, float h, float off, Finish f) {
    both(d, [&](Pen &k) { strip(k, xa, xb, y, h, off, f); });
  }
  void strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f);

  // ---- lid, cowl and deck ----
  // Both lids: a runs from the outer edge (nose or tail) to the screen, b across.
  float edgeX(bool rear, float z) const {
    int a = 0, b = 0;
    for (int i = 0; i <= BodySkin::N / 2; i++) {
      int k = rear ? BodySkin::N - i : i;
      vec2 r = sh.lip(sh.L * k / BodySkin::N, sh.over(sh.L * k / BodySkin::N));
      if (r.y >= z) {
        b = i;
        break;
      }
      a = i;
    }
    vec2 r0 = lipAt(rear, a), r1 = lipAt(rear, b);
    return lerpM(r0.x, r1.x, sat((z - r0.y) / std::max(1e-5f, r1.y - r0.y)));
  }
  vec2 lipAt(bool rear, int i) const {
    float u = sh.L * (rear ? BodySkin::N - i : i) / BodySkin::N;
    return sh.lip(u, sh.over(u));
  }
  float lidZ(float x) const {
    float u = sh.uOf(x);
    for (int i = 0; i < 3; i++) u += (sh.lip(u, sh.over(u)).x - x);
    return sh.lip(u, sh.over(u)).y;
  }  // half width of the opening at x
  std::function<vec3(float, float)> lid(bool rear, float xCorner, float xBase, float bow, float g, float g0 = -1) const {  // g: gap all round, g0: at the outer edge
    if (g0 < 0) g0 = g;
    std::vector<vec2> e;
    float zc = lidZ(xCorner) - g;
    for (int i = 0; i <= 40; i++) {
      float z = zc * (1 - (1 - i / 40.f) * (1 - i / 40.f));  // close together where the outline turns the corner
      e.push_back({z, edgeX(rear, z) + (rear ? g0 : -g0)});
    }
    return [this, e, zc, xBase, bow, g](float a, float b) {
      float t = fabsf(b), xf = spl(e, t * zc), xw = xBase + bow * (1 - powf(t, 2.4f)), xs = lerpM(e.back().y, xBase, a), x = lerpM(xf, xw, a);
      return sh.top(x, b * (lidZ(xs) - g));
    };
  }

  // ---- glasshouse ----
  float at(Ln l, float h) const { return l.k == 0 ? sh.sA(l.a, h) : l.k == 1 ? sh.sC(l.a, h) : sh.sX(l.a, l.b, h); }
  void glasshouse(const std::vector<Win> &win, float h1, float h2, Finish frame, Finish pillar, bool rearScreen = true, float roofBack = 1) {
    if (!hi) pane = S(lerpM(rgb(0x10161a), seatF.col, .26f), M_METAL, .07f, 0, .30f);  // from afar the panes are solid and carry a hint of the seats
    const float seal = .012f;
    auto G = [&](float s, float h, float in_) {
      vec3 p = sh.G(s, h);
      p.z -= in_;
      return p;
    };
    const Cuts top = lin(h2, 1, hi ? 4 : 1);
    Cuts all = lin(0, h2, n(8));
    all.insert(all.end(), top.begin() + 1, top.end());  // neighbours share their rows, or daylight shows between them
    auto strip2 = [&](Pen &k, Ln a, Ln b, const Cuts &H, int nx, float in_ = 0, int rim = 0) {
      k.grid(lin(0, 1, nx), H, [&, in_](float t, float h) { return G(lerpM(at(a, h), at(b, h), t), h, in_); }, rim);
    };
    auto sheet = [&](Pen &k, Ln a, Ln b, float ga, float gb, float h0, float h3, int nx, int ny, float in_ = 0, int rim = 0) {
      k.grid(
          lin(0, 1, nx), lin(h0, h3, ny),
          [&, in_](float t, float h) {
            float l = sh.len0(h);
            return G(lerpM(at(a, h) + ga / l, at(b, h) - gb / l, t), h, in_);
          },
          rim);
    };
    const Ln s0{0, 0, 0}, s1{1, 0, 0}, wf = win[0].f, wr = win.back().r;
    const int nr = std::max(n(5), (int)((at(s1, 0) - at(wr, 0)) * sh.len0(0) / step)), nm = std::max(n(8), (int)(sh.len0(.5f) / step));
    both(o.body, [&](Pen &k) {
      k.m.st = kind == VK_LIMO ? S(0x716356,M_METAL,.32f,0,.68f) : kind == VK_SEDAN ? S(0x232933,M_METAL,.385f,0,.32f) : kind == VK_POLICE ? S(0x121a27,M_METAL,.275f,0,.41f) : (kind == VK_CAB || kind==VK_SPORT || kind==VK_COMPACT || kind==VK_MUSCLE) ? S(0x1b2024, M_METAL, .245f, 0, .34f) : paint;
      strip2(k, s0, wf, all, hi ? 4 : 1);
      strip2(k, wr, s1, all, nr);
      strip2(k, wf, wr, top, nm);
      for (size_t i = 0; i + 1 < win.size(); i++) {
        k.m.st = pillar;
        sheet(k, win[i].r, win[i + 1].f, 0, 0, 0, h2, 1, n(6));
      }
      if (!hi) return;
      k.m.st = trim;
      k.grid(cuts(0, 1, .06f), {0, 1, 2}, [&](float s, float v) {
        vec3 p = sh.G(s, 1);
        return p + vec3{0, .005f - .012f * v + (v == 1 ? .004f : 0), v == 1 ? .004f : v > 1 ? .003f : -.004f};
      });
      k.in = true;
      k.m.st = S(inner.col * 1.05f, M_CLOTH, .9f);
      strip2(k, s0, wf, lin(0, .97f, 6), 2, .024f);
      strip2(k, wr, s1, lin(0, .97f, 6), 3, .024f);
      for (size_t i = 0; i + 1 < win.size(); i++) sheet(k, win[i].r, win[i + 1].f, -.012f, -.012f, 0, .97f, 1, 4, .030f);
      k.in = false;
    });
    for (auto &w : win) {
      Mesh &L = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RL : VP_DOOR_FL], &R = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RR : VP_DOOR_FR];
      pair(L, R, [&](Pen &k) {
        k.m.st = frame;
        sheet(k, w.f, w.r, 0, 0, h1, h2, n(6), 1, -.002f, hi ? 4 : 0);
        if (!hi) return;
        k.m.st = rubber;
        Ln f0 = w.f, r0 = w.r;
        auto edge = [&](Ln a, float d0, float d1, float hb) {
          k.grid(
              {0, 1}, lin(0, hb, 5),
              [&](float t, float h) {
                float l = sh.len0(h);
                return G(at(a, h) + lerpM(d0, d1, t) / l, h, -.003f);
              },
              d1 > 0 ? 2 : 1, nullptr, .018f);
        };
        edge(f0, 0, seal * 1.6f, h1);
        edge(r0, -seal * 1.6f, 0, h1);
        sheet(k, f0, r0, 0, 0, 0, .035f, 5, 1, -.004f, 8);
        for (int e = 0; e < 2; e++) {
          Ln a = e ? w.r : w.f;
          float sg = e ? -1.f : 1.f, rr = .055f;
          vec3 c = G(at(a, h1) + sg * seal * 1.5f / sh.len0(h1), h1, -.002f);
          std::vector<vec3> ar;
          float H = sh.G(.5f, 1).y - sh.G(.5f, 0).y;
          for (int i = 0; i <= 5; i++) {
            float t = PI / 2 * i / 5, dx = rr * (1 - cosf(t)), dy = rr * (1 - sinf(t)), h = h1 - dy / H;
            ar.push_back(G(at(a, h) + sg * (seal * 1.5f + dx) / sh.len0(h), h, -.002f));
          }
          uint32_t b = k.m.vert(c, {0, 0, 1}, {0, 0});
          for (auto &p : ar) k.m.vert(p, {0, 0, 1}, {0, 0});
          for (int i = 0; i < 5; i++) {
            if (e)
              k.m.tri(b, b + 2 + i, b + 1 + i);
            else
              k.m.tri(b, b + 1 + i, b + 2 + i);
          }
        }
      });
      Mesh &gl = w.door < 0 ? o.pane[VP_GLASS_L] : o.dpane[w.door ? 2 : 0], &gr = w.door < 0 ? o.pane[VP_GLASS_RT] : o.dpane[w.door ? 3 : 1];
      pair(gl, gr, [&](Pen &k) {
        k.m.st = pane;
        sheet(k, w.f, w.r, 0, 0, 0, h1 + .01f, hi ? 5 : 1, hi ? 3 : 1, hi ? .010f : .003f);
      });
    }
    screen(false, o.body, o.pane[VP_GLASS_F]);
    if (rearScreen) screen(true, o.body, o.pane[VP_GLASS_R]);
    Pen r(&o.body);
    r.m.st = kind == VK_LIMO ? S(0x716356,M_METAL,.32f,0,.68f) : kind == VK_SEDAN ? S(0x232933,M_METAL,.385f,0,.32f) : kind == VK_POLICE ? S(0x121a27,M_METAL,.275f,0,.41f) : (kind == VK_CAB || kind==VK_SPORT || kind==VK_COMPACT || kind==VK_MUSCLE) ? S(0x1b2024, M_METAL, .245f, 0, .34f) : paint;
    r.hy = 0;
    r.grid(lin(0, roofBack, std::max(n(8), (int)(sh.len0(1) / step))), lin(-1, 1, n(12)), [&](float s, float b) { return sh.roof(s, b); });
  }
  void screen(bool rear, Mesh &d, Mesh &gl, float h0 = 0, float mx = .045f, float my0 = .05f, float my1 = .05f) {  // glass with a black printed border
    const int rows_ = hi && h0 == 0 ? 9 : n(5);
    auto P = [&](float b, float h) { return sh.screen(rear, b, lerpM(h0, 1, h)); };
    Cuts U{-1, -1 + mx}, V{0, my0};
    for (int i = 1, k = n(12); i <= k; i++) U.push_back(lerpM(-1 + mx, 1 - mx, (float)i / k));
    U.push_back(1);
    for (int i = 1; i <= rows_; i++) V.push_back(lerpM(my0, 1 - my1, (float)i / rows_));
    V.push_back(1);
    int nu = (int)U.size() - 2, nv = (int)V.size() - 2;
    auto mid = [=](int i, int j) { return i > 0 && i < nu && j > 0 && j < nv; };
    Pen k(&d);
    k.m.st = S(0x0b0c0d, M_PLAIN, .22f);
    k.grid(U, V, P, 0, mid);
    Pen g(&gl);
    g.m.st = pane;
    g.grid(U, V, P, 0, [=](int i, int j) { return !mid(i, j); });
  }

  // ---- lamps ----
  struct Bulb {
    float t, w, r;
  };
  // Headlamp: chrome bowls in a dark housing behind a clear, fluted lens. t runs round from the middle of the nose.
  void headlamp(float t0, float t1, float w0, float w1, float dep, std::initializer_list<Bulb> bulbs, float amber0 = 0, float amber1 = 0,
                Finish house = S(0x7f868b, M_PLAIN, .40f)) {
    vec3 c{};
    int nb = 0;
    for (auto &b : bulbs) {
      c += F(b.t, b.w, .02f);
      nb++;
    }
    o.head = c / (float)nb;
    pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
      auto f = [&](float t, float w, float dp) { return F(t, w, dp); };
      if (!hi) {
        k.m.st = S(0xaab4ba, M_METAL, .10f, 0, .55f);
        k.grid(lin(t0, t1, 3), {w0, w1}, [&](float t, float w) { return F(t, w); });
        if (amber1 > amber0) {
          k.m.st = S(0xd87a1c, M_PLAIN, .2f);
          k.grid(lin(amber0, amber1, 1), {w0, w1}, [&](float t, float w) { return F(t, w, -.004f); });
        }
        return;
      }
      k.m.st = house;
      k.recess(t0, t1, w0, w1, dep, f, 6);
      const float te = amber1 > amber0 ? amber0 : t1, m_ = .006f;
      k.m.st = S(house.col * 1.12f, house.mat, .34f);  // the reflector between the bowls, pressed into steps
      k.grid(lin(t0 + m_, te - m_, 40), {w0 + m_, w1 - m_}, [&](float t, float w) {
        const float a = (t - t0) / .022f, z = a - floorf(a);
        return f(t, w, dep * .60f + .0045f * fabsf(2 * z - 1));
      });
      for (auto &b : bulbs) bowl(k, F(b.t, b.w, .016f), std::min(b.r, (w1 - w0) * .46f), dep * .62f);
      if (amber1 > amber0) {
        k.m.st = S(0x7a3a0a, M_PLAIN, .5f);
        k.recess(amber0, amber1, w0, w1, .020f, f, 2, false);
        k.m.st = S(0xc7650f, M_PLAIN, .10f);
        k.grid(cuts(amber0 + .003f, amber1 - .003f, .006f), lin(w0 + .003f, w1 - .003f, 1), [&](float t, float w) { return F(t, w, .005f + .0011f * sinf(t * 420)); });
        k.m.st = S(0x0a0a0b, M_PLAIN, .7f);
        k.grid({amber0 - .003f, amber0 + .003f}, {w0, w1}, [&](float t, float w) { return F(t, w, .001f); });
      }
    });
    surround(o.body, false, t0, t1, w0, w1, .006f, S(0x0b0c0d, M_PLAIN, .6f), .0012f);
    if (hi)
      pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
        const float te = amber1 > amber0 ? amber0 - .003f : t1;
        k.m.st = S(0xdfe8ec, M_PANE, .03f, 0, -.10f);
        k.grid(cuts(t0, te, .008f), lin(w0, w1, 2), [&](float t, float w) { return F(t, w, .001f + .0009f * sinf(t * 300)); });
      });
    pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
      k.m.st = S(0xfff3dc, M_GLOW, .5f, .55f);
      for (auto &b : bulbs) {
        vec3 p = F(b.t, b.w, .004f);
        k.turn(p, {1, 0, 0}, {{b.r * .92f, 0}, {.0001f, .004f}}, 12);
      }
    });
    if (amber1 > amber0)
      pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
        k.m.st = S(0xff9a1e, M_GLOW, .5f, .35f);
        k.grid(lin(amber0, amber1, 3), {w0 + .01f, w1 - .01f}, [&](float t, float w) { return F(t, w, -.005f); });
      });
  }
  // Tail lamp segment. c: 0 red (tail and brake), 1 amber (indicator), 2 white (reverse).
  void taillamp(float t0, float t1, float w0, float w1, int c, float ribs = 60, bool low = true) {
    static const unsigned base[] = {0x8a0a10, 0xc4620e, 0xaab0b3};
    if (c == 0) o.tail = B((t0 + t1) * .5f, (w0 + w1) * .5f, 0);
    auto rib = [=](float t) { return ribs > 0 ? .0012f * sinf(t * ribs * 4) : 0; };
    both(o.body, [&](Pen &k) {
      k.m.st = S(base[c], M_PLAIN, .10f);
      if (hi) {
        const float g = .0022f;  // a dark joint all round
        auto wave = [=](float w) { return ribs > 0 ? .0010f * cosf((w - w0) / .013f * TAU) : 0; };
        k.grid(cuts(t0 + g, t1 - g, .016f), cuts(w0 + g, w1 - g, ribs > 0 ? .0034f : .02f), [&](float t, float w) { return B(t, w, .0035f + .4f * rib(t) + wave(w)); });
        k.m.st = S(0x2a0608, M_PLAIN, .5f);
        k.recess(t0, t1, w0, w1, .02f, [&](float t, float w, float dp) { return B(t, w, dp); }, 3, false);
      } else
        k.grid({t0, (t0 + t1) / 2, t1}, {w0, w1}, [&](float t, float w) { return B(t, w); });
    });
    surround(o.body, true, t0, t1, w0, w1, .004f, S(0x0b0c0d, M_PLAIN, .6f), .0010f);
    auto lit = [&](Mesh &l, Mesh &r, unsigned col, float e, float off, float sh_) {
      pair(l, r, [&](Pen &k) {
        k.m.st = S(col, M_GLOW, .5f, e);
        float mt = (t1 - t0) * sh_, mw = (w1 - w0) * sh_;
        k.grid(lin(t0 + mt, t1 - mt, 4), {w0 + mw, w1 - mw}, [&](float t, float w) { return B(t, w, -off); });
      });
    };
    if (c == 0) {
      if (low) lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, .0f, .004f, .04f);
      lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, .006f, .06f);
    } else if (c == 1)
      lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .30f, .006f, .05f);
    else
      lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, .006f, .05f);
  }
  // Bumper sweeping from the middle round the corner to the wheel arch. A hole is left for the intake.
  void bumper(bool rear, float yb, float yt, float holeT, float h0, float h1, Finish f, float lipOut = .010f) {
    const CarDef &c = sh.d;
    Mesh &d = o.part[rear ? VP_BUMP_R : VP_BUMP_F];
    float ax = rear ? c.axR : c.axF, L = sh.L, xe = ax + (rear ? -c.ra : c.ra), te = rear ? L - sh.uOf(xe) : sh.uOf(xe), tc = te * .72f;
    auto P = [&, rear](float t, float w, float dep) {
      if (t > tc) {
        float x = archX(w, rear, rear) + (rear ? -.006f : .006f), tt = rear ? L - sh.uOf(x) : sh.uOf(x);
        t = lerpM(tc, tt, (t - tc) / (te - tc));
      }
      return rear ? B(t, w, dep - lipOut) : F(t, w, dep - lipOut);
    };
    both(d, [&](Pen &k) {
      k.m.st = f;
      Cuts U = cuts(0, te, step, {holeT, tc}), V = hi ? cuts(yb, yt, .07f, {h0, h1}) : cuts(yb, yt, .2f, {h0, h1});
      k.grid(
          U, V, [&](float t, float w) { return P(t, w, 0); }, 4 | 8 | 2,
          holeT <= 0 ? std::function<bool(int, int)>() : [&](int i, int j) { return U[i] < holeT - .001f && V[j] > h0 - .001f && V[j] < h1 - .001f; }, .05f);
      if (holeT > 0) {
        k.m.st = dark;
        k.recess(0, holeT, h0, h1, .07f, P, hi ? 5 : 2);
        if (hi) {
          k.m.st = trim;
          for (int i = 1; i < 4; i++) {
            float w = lerpM(h0, h1, i / 4.f);
            k.grid(cuts(0, holeT, .2f), {w - .004f, w + .004f}, [&](float t, float ww) { return P(t, ww, .02f); });
          }
        }
      }
    });
    o.plateOn[rear] = rear ? VP_BUMP_R : VP_BUMP_F;
  }
  void chin(bool rear, float y0, float y1, Finish f);
  void bumperStrip(bool rear, float w, float h, float off, Finish f, float t0 = 0) {  // rubbing strip round a bumper
    if (!hi) return;
    float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .05f;
    both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
      k.m.st = f;
      k.grid(cuts(t0, te, .16f), {0, 1, 2, 3}, [&](float t, float v) {
        static const float yy[] = {-.5f, -.34f, .34f, .5f}, oo[] = {.006f, 1, 1, .006f};
        int i = std::min(2, (int)clampf(v, 0, 3));
        float a = v - i, z = .010f + off * lerpM(oo[i], oo[i + 1], a), y = w + h * lerpM(yy[i], yy[i + 1], a);
        return rear ? B(t, y, -z) : this->F(t, y, -z);
      });
    });
  }
  // Panel between bumper and lid at nose or tail with rectangular openings cut in it.
  void fascia(Mesh &d, bool rear, float t0, float t1, float w0, std::vector<vec4> holes, Finish f, bool top = true) {  // hole: t0 t1 w0 w1
    std::vector<float> ue, we;
    if (hi && kind == VK_MUSCLE && !rear)  // follow the tight return around the outside of the headlamps
      for (float x : {2.30f, 2.325f, 2.345f, 2.365f, 2.38f}) ue.push_back(sh.uOf(x));
    for (auto &h : holes) {
      ue.push_back(h.x);
      ue.push_back(h.y);
      we.push_back(h.z);
      we.push_back(h.w);
    }
    auto mk = [&](float a, float b, float st, std::vector<float> &e) {
      std::sort(e.begin(), e.end());
      Cuts r{a};
      float at = a;
      e.push_back(b);
      for (float x : e)
        if (x > at + .002f && x <= b) {
          int m = std::max(1, (int)((x - at) / st + .5f));
          for (int i = 1; i <= m; i++) r.push_back(lerpM(at, x, (float)i / m));
          at = x;
        }
      return r;
    };
    both(d, [&](Pen &k) {
      float um = rear ? sh.L - t0 : t0, y1 = sh.sh(um) - sh.d.rs, ex = PI / 2 * sh.d.rs;
      Cuts U = mk(t0, t1, step, ue), V = mk(w0, y1, hi ? .06f : .2f, we);
      float wm = w0;
      for (auto &h : holes) wm = std::max(wm, h.w);
      const bool wedge = top && !rear && kind == VK_SPORT;
      if (wedge) {  // the low nose meets the wing at the bottom of its first curved row
        for (float v : rows())
          if (v > 0) V.push_back(y1 + v);
      } else if (top)
        for (float a : hi ? Cuts{.33f, .66f, 1, 2} : Cuts{1, 2}) V.push_back(y1 + a);
      auto P = [&](float t, float w) {
        float u = rear ? sh.L - t : t, yy = sh.sh(u) - sh.d.rs;
        if (w > y1) {
          float a = w - y1;
          w = wedge ? row(u, y1, a) : a <= 1 ? yy + ex * a : lerpM(yy + ex, sh.wTop(u), a - 1);
        } else if (!wedge && w > wm)
          w = wm + (w - wm) * (yy - wm) / (y1 - wm);
        const float ua = sh.uOf(archX(w, rear, rear));  // never past the edge of the wheel arch
        if (w < sh.d.wy + sh.d.ra * .98f) u = rear ? std::max(u, ua) : std::min(u, ua);
        return sh.tub(u, w);
      };
      std::vector<vec4> H(holes);
      k.m.st = f;
      k.grid(U, V, P, top ? 8 : 0, [&](int i, int j) {
        float a = (U[i] + U[i + 1]) / 2, b = (V[j] + V[j + 1]) / 2;
        for (auto &h : H)
          if (a > h.x && a < h.y && b > h.z && b < h.w) return true;
        return false;
      });
    });
  }
  // Grille in an opening: a dark box with bars. style 0 horizontal bars, 1 egg crate, 2 upright bars, 3 mesh.
  void grille(float t0, float t1, float w0, float w1, int style, int nb, Finish bar, float dep = .06f, float tb = 9) {  // tb: the bars end here
    both(o.body, [&](Pen &k) {
      k.m.st = dark;
      k.recess(t0, t1, w0, w1, dep, [&](float t, float w, float dp) { return F(t, w, dp); }, hi ? 3 : 1);
      if (!hi) {
        k.m.st = S(bar.col * .5f, bar.mat, bar.rough, 0, bar.param);
        k.grid({t0, t1}, {lerpM(w0, w1, .35f), lerpM(w0, w1, .65f)}, [&](float t, float w) { return F(t, w, .012f); });
        return;
      }
      k.m.st = bar;
      int nh = style == 2 ? 0 : style == 1 ? nb / 2 : nb, nv = style == 0 ? 0 : style == 2 ? nb : style == 1 ? nb : nb * 2;
      for (int i = 1; i <= nh; i++) {
        float w = lerpM(w0, w1, i / (nh + 1.f)), h = .0035f;
        k.grid(lin(t0, std::min(t1, tb), 6), {0, 1, 2}, [&](float t, float a) { return F(t, w + (a - 1) * h, a == 1 ? .008f : .016f); });
      }
      for (int i = 0; i < nv; i++) {
        float t = lerpM(t0, t1, (i + .5f) / nv), h = .0035f;
        k.grid({0, 1, 2}, {w0, w1}, [&](float a, float w) { return F(t + (a - 1) * h, w, a == 1 ? .007f : .016f); });
      }
    });
  }
  void surround(Mesh &d, bool rear, float t0, float t1, float w0, float w1, float b, Finish f, float off = .006f) {  // bright frame round an opening
    if (hi)
      both(d, [&](Pen &k) {
        k.m.st = f;
        auto P = [&](float t, float w, float o_) { return rear ? B(t, w, -o_) : F(t, w, -o_); };
        for (int e = 0; e < 4; e++) {
          if (e == 2 && t0 <= 0) continue;
          bool h = e < 2;
          float a = e == 0 ? w0 - b : e == 1 ? w1 : e == 2 ? t0 - b : t1;
          k.grid(h ? cuts(std::max(0.f, t0 - b), t1 + b, .035f) : Cuts{0, .5f, 1}, h ? Cuts{0, .5f, 1} : lin(w0 - b, w1 + b, 2), [&](float u, float v) {
            float c = h ? v : u, z = off * (1 - 4 * (c - .5f) * (c - .5f)) + .001f;
            return h ? P(u, a + b * c, z) : P(a + b * c, v, z);
          });
        }
      });
  }

  // ---- trim, glass, inside ----
  void mirrors(float x, float y, Finish f, vec3 h = {.055f, .062f, .105f}, bool arm = false) {
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) {
      vec3 p = sh.side(x, sh.sh(sh.uOf(x)) - .02f), c{x + .015f, y, p.z + h.z + .055f};
      if (!hi) {
        k.m.st = trim;
        k.m.cyl(p + vec3{.01f, .02f, -.03f}, c - vec3{0, h.y * .5f, h.z * .5f}, .034f, .026f, 4);
        k.m.st = f;
        k.m.box(c, h * .9f, 0);
        return;
      }
      k.m.st = trim;
      if (arm) {
        for (float d : {-.8f, .8f}) k.m.cyl(p + vec3{0, .02f, 0}, c + vec3{0, h.y * d, -h.z * .5f}, .012f, .012f, 6);
      } else
        k.m.cyl(p + vec3{.01f, .02f, -.03f}, c - vec3{0, h.y * .5f, h.z * .5f}, .034f, .026f, 8);
      k.m.st = f;
      Ring r[] = {{c + vec3{-h.x, 0, 0}, {0, 0, h.z * .94f}, {0, h.y * .94f, 0}, f.col, f.mat, f.rough},
                  {c + vec3{-h.x * .6f, 0, 0}, {0, 0, h.z}, {0, h.y, 0}, f.col, f.mat, f.rough},
                  {c + vec3{h.x * .3f, 0, -.004f}, {0, 0, h.z * .88f}, {0, h.y * .88f, 0}, f.col, f.mat, f.rough},
                  {c + vec3{h.x, 0, -.012f}, {0, 0, h.z * .45f}, {0, h.y * .5f, 0}, f.col, f.mat, f.rough}};
      k.m.loft(r, 4, 16, true, .72f);
      k.m.st = S(0x9fb0bc, M_METAL, .03f, 0, 1);
      k.turnFlat(c - vec3{h.x + .002f, 0, 0}, {0, 0, h.z * .82f}, {0, h.y * .82f, 0});
    });
  }
  void wipers();
  void seat(Mesh &d, vec3 hip, float w, Finish f, float rec = .30f, float hb = .33f, bool sporty = false) {
    SeatDef q;
    q.face = f;
    q.wing = S(f.col * .84f, f.mat, f.rough);
    q.back = S(f.col * .5f, M_PLAIN, .75f);
    q.stitch = f.col * .55f;
    q.w = w;
    q.wingUp = sporty ? .064f : .036f;
    q.rec = rec;
    q.height = hb * 2 - .08f;
    q.tomb = sporty;
    q.plain = true;
    sculptedSeat(d, hip, q);
  }
  void bench(Mesh &d, vec3 hip, float w, Finish f);
  vec3 keepIn(vec3 p) const {  // pulls a point of the interior inside the pillars and side glass
    float s0 = clampf((sh.d.A[0].x - p.x) / sh.len0(0), 0, 1), yb = sh.G(s0, 0).y;
    if (p.y <= yb) return p;
    float h = 0;
    while (h < .95f && sh.G(0, h).y < p.y) h += .05f;
    float xa = bez(sh.d.A, h).x - .07f + sh.d.bowF * .8f * (1 - powf(sat(fabsf(p.z) / sh.d.roofW), 2.4f));
    p.x = std::min(p.x, xa);
    float zm = sh.G(clampf(sh.sX(p.x, p.x, h), 0, 1), h).z - .05f;
    p.z = clampf(p.z, -zm, zm);
    return p;
  }
  // Dashboard, wheel, floor and trims in the space between firewall x1 and rear wall x0. yd: top of the dash.
  void cockpit(float x1, float x0, float yd, float zw, Finish f, float yf = .27f, bool consoleOn = true) {
    if (!hi) return;
    if (kind <= VK_POLICE) {
      const bool stick = kind == VK_COMPACT || kind == VK_SPORT || kind == VK_MUSCLE;
      lining = S(lerpM(rgb(0x77746b), f.col, .35f), M_CLOTH, .95f);
      cabin(x1, x0, yd, zw, yf, S(f.col * .42f, M_PLAIN, .80f), S(f.col * .6f, M_CLOTH, .9f), false, stick);
      return;
    }
    vec3 st = s.seat;
    o.floorY = yf;
    o.roofY = sh.roof(.4f, st.z / sh.d.roofW).y - .04f;
    Pen k(&o.body);
    k.in = true;
    Finish fd = S(f.col * .62f, M_PLAIN, .75f), top = S(f.col * .42f, M_PLAIN, .85f);
    vec3 h = o.helm;
    float xd = h.x + .17f;
    auto dash = [&](float z, float t) {
      static const vec2 pr[] = {{1, .0f}, {.62f, .02f}, {.12f, .028f}, {0, -.005f}, {.03f, -.10f}, {.10f, -.12f}, {.14f, -.26f}, {.34f, -.34f}, {.5f, -.42f}};
      float a = clampf(t, 0, 8);
      int i = std::min(7, (int)a);
      vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a - i);
      float cv = .05f * (z / zw) * (z / zw);
      return keepIn({lerpM(xd, x1, p.x) + (p.x < .9f ? cv : 0), yd + p.y, z});
    };
    k.in = false;
    k.m.st = top;
    k.grid(lin(-zw, zw, 8), {0, 1, 2, 3}, dash);
    k.grid(lin(-1, 1, 10), {0, 1}, [&](float q_, float v) {
      return v == 0 ? dash(q_ * zw, 0) : sh.screen(false, q_ * .985f, .015f) - vec3{.014f, 0, 0};
    });  // shelf up to the foot of the windscreen
    k.m.st = fd;
    k.grid(lin(-zw, zw, 8), {3, 4, 5, 6, 7, 8}, dash);
    k.m.st = top;
    k.m.roundBox({h.x + .19f, yd + .005f, st.z}, {.10f, .055f, .20f}, .035f);
    flag(k.m, mTrans({h.x + .098f, yd + .002f, st.z}) * mQuat(qbasis({0, 0, 1}, norm(vec3{.25f, 1, 0}))), .30f, .085f, CarSigns::dials, .05f);
    float zr = st.z < -.1f ? 0.f : -.2f;
    flag(k.m, mTrans(dash(zr, 3.6f) - vec3{.012f, .055f, 0}) * mQuat(qbasis({0, 0, 1}, norm(vec3{-.1f, 1, 0}))), .22f, .15f, CarSigns::radio, .04f);
    k.m.st = S(0x101112, M_PLAIN, .6f);
    for (float z : {-zw * .9f, zr - .19f, zr + .19f, zw * .9f}) k.m.box(dash(z, 3.4f) - vec3{.006f, 0, 0}, {.006f, .03f, .06f});
    k.m.st = S(f.col * .5f, M_PLAIN, .8f);
    k.m.cyl(h, h + norm(vec3{cosf(o.helmTilt), -sinf(o.helmTilt), 0}) * .30f, .035f, .045f, 10);
    for (float q_ : {-1.f, 1.f}) k.bar(h + vec3{.07f, -.02f, q_ * .03f}, h + vec3{.05f, .0f, q_ * .15f}, .007f, .007f);
    k.m.st = S(f.col * .35f, M_CLOTH, .95f);
    k.m.bbox({x0, yf - .02f, -zw}, {x1 - .1f, yf, zw});
    k.m.st = dark;
    k.m.bbox({x1 - .14f, yf, -zw}, {x1 - .1f, yd - .02f, zw});
    if (consoleOn) {
      k.m.st = fd;
      k.m.roundBox({h.x - .18f, yf + .10f, 0}, {.42f, .11f, .10f}, .03f);
      k.m.st = rubber;
      k.m.cyl({h.x - .02f, yf + .2f, 0}, {h.x - .05f, yf + .33f, 0}, .009f, .007f, 6);
      k.m.ball({h.x - .05f, yf + .345f, 0}, {.02f, .024f, .02f}, 8, 6);
    }
    k.m.st = rubber;
    for (float z : {st.z - .10f, st.z + .06f}) k.m.box({h.x + .26f, yf + .10f, z}, {.012f, .045f, .035f});
    k.m.st = sh.d.fine ? lining : S(0x8d8a80, M_CLOTH, .95f);
    k.grid(lin(.02f, .98f, 6), lin(-.94f, .94f, 6), [&](float s_, float b) {
      vec3 p = sh.roof(s_, b);
      p.y -= .028f;
      return p;
    });
    k.m.st = rubber;
    vec3 rv = sh.screen(false, 0, .88f);
    k.m.roundBox({rv.x - .07f, rv.y - .035f, 0}, {.012f, .032f, .11f}, .01f);
    k.m.st = S(0x9fb0bc, M_METAL, .03f, 0, 1);
    k.m.box({rv.x - .083f, rv.y - .035f, 0}, {.002f, .026f, .10f});
    k.m.st = sh.d.fine ? S(lining.col * .9f, M_PLAIN, .9f) : S(0x7d7a72, M_PLAIN, .9f);
    for (float q_ : {-1.f, 1.f}) {
      vec3 v = sh.screen(false, q_ * .48f, .90f);
      k.m.box({v.x - .09f, v.y - .012f, v.z}, {.075f, .006f, .20f});
    }
  }
  void underside(float yp, float xh, float xt, float w);
  void exhaust(float x, float y, float z, float r, float L = .22f, bool two = false) {
    if (!hi) return;
    for (float q_ : {1.f, -1.f}) {
      if (q_ < 0 && !two) break;
      Pen k(&o.part[VP_BUMP_R]);
      k.m.st = S(0x9a948a, M_METAL, .30f, 0, .8f);
      k.turn({x, y, z * q_}, {1, 0, 0}, {{r * .8f, L}, {r * .86f, .02f}, {r * .86f, 0}, {r, 0}, {r, L}}, 12);
      k.m.st = dark;
      k.m.cyl({x + .04f, y, z * q_}, {x + .05f, y, z * q_}, r * .85f, r * .85f, 10);
    }
  }
  void antenna(vec3 p, float L, vec3 lean);
  // What the hood hides: engine, battery, radiator, braces. Drawn only when the hood is up or gone.
  void engineBay(float x0, float x1, float w, float y0, float yt, int cyl, unsigned cover);
  // Inline four, with the spare wheel under the luggage deck.
  void hondaBay(float x0, float x1, float w, float y0, float yt, bool along, unsigned cover, unsigned hose = 0x0c0c0d, bool trunk = false) {
    if (!hi) return;
    MB m(&o.guts);
    const Finish alloy = S(0x7f8487, M_METAL, .55f, 0, .5f), cast = S(0x4a4d50, M_METAL, .6f, 0, .4f), black = S(0x131415, M_PLAIN, .55f), steel = S(0xa6abaf, M_METAL, .4f, 0, .7f);
    m.st = pan;
    m.bbox({x0, y0, -w}, {x1, y0 + .02f, w});
    m.bbox({x0 - .01f, y0, -w}, {x0 + .01f, yt, w});
    m.st = S(paint.col * .5f, M_CARPAINT, .5f);
    for (float q_ : {-1.f, 1.f}) {
      m.bbox({x0, y0, q_ * w - .01f}, {x1 - .46f, yt - .03f, q_ * w + .01f});
      m.cyl({x0 + .20f, y0, q_ * (w - .07f)}, {x0 + .17f, yt - .05f, q_ * (w - .10f)}, .085f, .070f, 16);
      m.st = steel;
      m.cyl({x0 + .17f, yt - .05f, q_ * (w - .10f)}, {x0 + .17f, yt - .038f, q_ * (w - .10f)}, .040f, .036f, 14);
      m.st = S(paint.col * .5f, M_CARPAINT, .5f);
    }
    // radiator, two fans, the crossmember over them
    m.st = black;
    m.box({x1 - .06f, y0 + .20f, 0}, {.020f, .18f, w * .72f});
    m.box({x1 - .06f, yt - .10f, 0}, {.035f, .014f, w * .95f});
    for (float q_ : {-1.f, 1.f}) {
      m.cyl({x1 - .11f, y0 + .20f, q_ * w * .36f}, {x1 - .085f, y0 + .20f, q_ * w * .36f}, .145f, .150f, 24);
      m.cyl({x1 - .13f, y0 + .20f, q_ * w * .36f}, {x1 - .11f, y0 + .20f, q_ * w * .36f}, .040f, .040f, 12);
    }
    // battery, washer bottle, brake servo
    m.st = black;
    m.roundBox({x0 + .20f, y0 + .27f, w - .24f}, {.085f, .10f, .11f}, .010f);
    for (float q_ : {-1.f, 1.f}) {
      m.st = q_ > 0 ? S(0xb8bcc0, M_METAL, .4f, 0, .6f) : S(0x9a1410, M_PLAIN, .5f);
      m.cyl({x0 + .20f, y0 + .37f, w - .24f + .06f * q_}, {x0 + .20f, y0 + .387f, w - .24f + .06f * q_}, .011f, .011f, 10);
    }
    m.st = S(0xcfd3cb, M_PLAIN, .45f);
    m.roundBox({x1 - .22f, y0 + .22f, -w + .10f}, {.09f, .11f, .06f}, .02f);
    m.st = black;
    m.cyl({x0 + .015f, yt - .15f, -w * .55f}, {x0 + .11f, yt - .15f, -w * .55f}, .105f, .095f, 22);
    if (trunk) {
      const vec3 c{lerpM(x0, x1, .50f), y0 + .10f, 0};
      m.st = rubber;
      m.cyl(c, c + vec3{0, .11f, 0}, .27f, .27f, 32);
      m.st = black;
      m.cyl(c + vec3{0, .11f, 0}, c + vec3{0, .114f, 0}, .19f, .17f, 28);
      m.st = steel;
      m.cyl(c + vec3{0, .11f, 0}, c + vec3{0, .135f, 0}, .035f, .030f, 12);
      return;
    }
    const vec3 A = along ? vec3{1, 0, 0} : vec3{0, 0, 1}, B = along ? vec3{0, 0, 1} : vec3{1, 0, 0};  // along the crankshaft, and across it
    const float top = std::min(yt - .075f, y0 + .46f);
    const vec3 c{along ? x0 + .40f : lerpM(x0, x1, .50f), 0, along ? 0.f : -.06f};
    auto at_ = [&](float a, float y, float b) { return c + A * a + B * b + vec3{0, y, 0}; };
    auto half_ = [&](float a, float y, float b) { return A * a + B * b + vec3{0, y, 0}; };
    m.st = cast;
    m.roundBox(at_(0, y0 + .15f, 0), half_(.24f, .13f, .13f), .02f);
    m.roundBox(at_(along ? -.33f : .33f, y0 + .12f, 0), half_(.13f, .10f, .13f), .04f);  // gearbox
    m.st = alloy;
    m.roundBox(at_(0, top - .085f, 0), half_(.245f, .055f, .125f), .012f);
    const Finish lid = S(cover, M_PLAIN, .36f);
    m.st = lid;
    m.roundBox(at_(0, top - .020f, 0), half_(.250f, .024f, .128f), .014f);
    for (float q_ : {-1.f, 1.f}) m.roundBox(at_(0, top + .004f, .078f * q_), half_(.240f, .012f, .038f), .010f);  // over the camshafts
    m.st = S(rgb(cover) * .55f, M_PLAIN, .4f);
    m.roundBox(at_(0, top + .003f, 0), half_(.215f, .004f, .026f), .003f);  // the strip over the plugs
    m.st = steel;
    for (int i = 0; i < 5; i++)
      for (float q_ : {-1.f, 1.f}) m.cyl(at_(-.20f + .10f * i, top + .002f, .034f * q_), at_(-.20f + .10f * i, top + .010f, .034f * q_), .0055f, .0050f, 6);
    m.st = black;
    m.cyl(at_(.13f, top, -.085f), at_(.13f, top + .022f, -.085f), .026f, .024f, 14);
    for (int i = 0; i < 4; i++) {  // four runners down to the head on one side, four pipes away from it on the other
      const float a = -.165f + .11f * i;
      m.st = alloy;
      m.tube({at_(a, top - .085f, .12f), at_(a, top - .060f, .19f), at_(a, top - .090f, .25f)}, .021f, 10);
      m.st = S(0x6a5644, M_METAL, .5f, 0, .5f);
      m.tube({at_(a, top - .095f, -.12f), at_(a * .9f, top - .110f, -.175f), at_(a * .5f, top - .24f, -.195f)}, .018f, 10);
    }
    m.st = alloy;
    m.cyl(at_(-.22f, top - .100f, .265f), at_(.22f, top - .100f, .265f), .040f, .040f, 18);
    m.st = S(hose, M_PLAIN, .35f);
    m.tube({at_(.22f, top - .100f, .265f), at_(.30f, top - .080f, .22f), at_(.34f, top - .060f, .08f)}, .034f, 12);
    m.tube({{x1 - .08f, y0 + .36f, w * .34f}, {x1 - .16f, y0 + .38f, w * .30f}, at_(.23f, top - .110f, -.02f)}, .018f, 10);
    m.st = black;
    m.roundBox(at_(.36f, top - .10f, .03f), half_(.075f, .075f, .10f), .02f);  // air box
  }
  void boot(float x0, float x1, float w, float y0, float yt);

  // A few hundred vertices: the shape beyond 140 m and what collisions sample.
  void silhouette(Mesh &d);

  // ---- the models ---------------------------------------------------------------
  // Part of CarBuild: each function dresses one shell. Dimensions in metres; axles, wheels and overall size come from VEH[].
  Finish inner = S(0x6a655c, M_CLOTH, .9f), seatF = S(0x3a3c40, M_CLOTH, .8f);
  bool hasLid[2] = {true, true};

  static CarDef defOf(int k) {
    CarDef d;
    const VehSpec &s = VEH[k];
    d.axF = s.axF;
    d.axR = s.axR;
    d.wy = s.wheelR;
    d.overF = .012f;
    d.overR = .03f;
    d.rs = .045f;
    d.flare = .012f;
    d.ra = s.wheelR + .055f;
    d.bowT = .06f;
    d.edge = .05f;
    d.bulge = .012f;
    auto shift = [](Tab &t, float mid_, float f, float r) {
      for (auto &p : t) p.x += p.x > mid_ ? f : r;
    };
    switch (k) {
      case VK_SEDAN:  // Crown N6. Slab flanks, a low folded nose and a steep Kamm tail.
        d.plan={{2.64f,0},{2.634f,.38f},{2.594f,.65f},{2.521f,.797f},{2.41f,.865f},{2.13f,.91f},
                {1.5f,.975f},{1.08f,.949f},{.86f,.922f},{.12f,.926f},{-.77f,.935f},{-1.42f,.989f},{-2.23f,.954f},
                {-2.498f,.886f},{-2.598f,.78f},{-2.626f,.62f},{-2.64f,0}};
        d.sh={{-2.64f,1.008f},{-2.55f,1.04f},{-1.8f,1.062f},{-.88f,1.018f},{.32f,.955f},{1.08f,.932f},
              {1.72f,.931f},{2.31f,.847f},{2.64f,.813f}};
        d.ctr={{-2.64f,1.008f},{-2.44f,1.067f},{-1.8f,1.082f},{1.08f,.99f},{1.74f,.943f},{2.28f,.885f},{2.64f,.813f}};
        d.side={{.16f,.108f},{.24f,.053f},{.34f,.018f},{.40f,.012f},{.46f,.017f},{.562f,.014f},
                {.685f,.004f},{.728f,0},{.772f,.006f},{.89f,.024f},{1.02f,.051f}};
        d.nose={{.17f,.124f},{.23f,.058f},{.31f,.018f},{.345f,.005f},{.491f,0},{.543f,.027f},
                {.57f,.061f},{.695f,.064f},{.763f,.074f},{.81f,.104f}};
        d.tail={{.18f,.128f},{.28f,.046f},{.325f,.014f},{.44f,0},{.537f,.01f},
                {.58f,.064f},{.72f,.076f},{.898f,.065f},{.98f,.078f}};
        d.over={{-2.05f,.076f},{-1.80f,.024f},{1.08f,.024f},{1.22f,.054f}};
        d.y0=.18f; d.yb=.267f; d.yF=.535f; d.yR=.566f; d.rs=.028f; d.flare=.014f;
        d.A[0]={1.08f,.932f}; d.A[1]={.616f,1.185f}; d.A[2]={.101f,1.334f};
        d.C[0]={-1.89f,1.062f}; d.C[1]={-1.603f,1.254f}; d.C[2]={-1.238f,1.374f};
        d.roofUp=.015f; d.crown=.037f; d.roofW=.711f; d.bulge=.007f; d.edge=.023f;
        d.bowF=.148f; d.bowR=.097f; d.bowT=.044f;
        d.swell=[](float x,float z){
          float l=.502f-.121f*(x-1.25f);
          return .049f*smooth(1.11f,1.29f,x)*smooth(2.545f,2.38f,x)*smooth(l+.032f,l-.02f,z);
        };
        break;



























      case VK_COMPACT:  // three-door hatchback
        d.plan={{1.95f,0},{1.942f,.38f},{1.917f,.594f},{1.85f,.724f},{1.704f,.795f},{1.29f,.838f},{.9f,.833f},{.055f,.813f},
                {-.69f,.825f},{-1.19f,.857f},{-1.59f,.844f},{-1.824f,.813f},{-1.918f,.753f},{-1.945f,.545f},{-1.95f,0}};

        d.sh={{-1.95f,.971f},{-1.62f,.997f},{-1.17f,.997f},{0,.938f},{.90f,.90f},{1.23f,.874f},{1.52f,.826f},{1.84f,.768f},{1.95f,.760f}};
        d.ctr={{-1.95f,.971f},{-1.67f,1.008f},{.85f,.974f},{1.3f,.902f},{1.7f,.805f},{1.95f,.760f}};
        d.side={{.14f,.10f},{.21f,.04f},{.315f,.014f},{.43f,.017f},{.52f,.018f},{.65f,.012f},{.695f,0},{.736f,.003f},{.92f,.036f},{1.05f,.052f}};


        d.nose = {{.14f, .13f}, {.22f, .035f}, {.32f, 0}, {.44f, .004f}, {.52f, .03f}, {.56f, .05f}, {.62f, .065f}, {.72f, .10f}};
        d.tail = {{.16f, .11f}, {.26f, .025f}, {.38f, 0}, {.52f, .008f}, {.57f, .04f}, {.7f, .048f}, {.93f, .075f}};
        d.over = {{-2, .016f}, {.90f, .014f}, {1.04f, .060f}};
        d.overR = .016f;
        d.y0 = .17f;
        d.yb = .25f;
        d.yF = .52f;
        d.yR = .555f;
        d.A[0] = {.90f, .90f};
        d.A[1] = {.47f, 1.24f};
        d.A[2] = {.06f, 1.375f};
        d.C[0] = {-1.82f, .945f};
        d.C[1] = {-1.68f, 1.25f};
        d.C[2] = {-1.42f, 1.385f};
        d.roofUp = .022f;
        d.crown = .05f;
        d.roofW = .555f;
        d.bowF = .15f;
        d.bowR = .075f;
        d.bowT = .045f;
        d.formed=true;d.ra=.327f;
        d.A[1]={.358f,1.255f};d.A[2]={-.117f,1.358f};
        d.C[1]={-1.578f,1.26f};d.C[2]={-1.281f,1.376f};
        d.crown=.033f;d.roofUp=.013f;d.roofW=.666f;d.edge=.028f;d.bulge=.005f;
        d.side={{.14f,.10f},{.21f,.041f},{.315f,.017f},{.42f,0},{.46f,.012f},{.581f,.022f},{.7f,.018f},{.775f,0},{.805f,.004f},{1.015f,.041f}};
        d.nose={{.14f,.122f},{.21f,.026f},{.29f,0},{.421f,.009f},{.52f,.046f},{.552f,.064f},{.675f,.078f},{.743f,.106f}};
        d.tail={{.16f,.122f},{.24f,.025f},{.323f,.005f},{.438f,0},{.51f,.01f},{.57f,.061f},{.742f,.062f},{.88f,.074f},{1,.108f}};
        d.rs=.032f; d.edge=.041f;d.roofW=.627f; d.A[1]={.4f,1.33f}; d.A[2]={-.015f,1.411f};
        d.C[0]={-1.82f,.988f};d.C[1]={-1.752f,1.31f};d.C[2]={-1.56f,1.419f};d.bowF=.118f;
        d.swell=[](float x,float z){return .019f*smooth(1.09f,1.2f,x)*smooth(1.76f,1.57f,x)*smooth(.46f,.40f,z);};
        break;
      case VK_SPORT:  // mid-engined wedge
        d.plan={{2.338f,0},{2.331f,.287f},{2.308f,.535f},{2.273f,.695f},{2.196f,.807f},{2.054f,.884f},{1.858f,.932f},{1.608f,.959f},{1.36f,.966f},{.85f,.928f},
                  {.34f,.898f},{-.21f,.905f},{-.91f,.974f},{-1.44f,.98f},{-1.88f,.95f},{-2.095f,.895f},{-2.176f,.816f},{-2.21f,.635f},{-2.22f,0}};
        d.sh={{-2.22f,.833f},{-1.91f,.888f},{-1.4f,.875f},{-.95f,.844f},{-.28f,.755f},{.52f,.711f},{1.06f,.738f},{1.41f,.75f},{1.73f,.679f},{2.11f,.538f},{2.22f,.505f}};
        d.ctr={{-2.22f,.833f},{-1.93f,.87f},{-1.43f,.92f},{1.06f,.75f},{1.51f,.649f},{1.995f,.535f},{2.22f,.505f}};
        d.side={{.105f,.088f},{.18f,.029f},{.26f,.005f},{.35f,.036f},{.44f,.061f},{.54f,.039f},{.60f,.007f},{.648f,0},{.724f,.012f},{.884f,.042f}};





        d.nose = {{.10f, .15f}, {.16f, .04f}, {.22f, 0}, {.32f, .006f}, {.40f, .040f}, {.46f, .085f}};
        d.tail = {{.18f, .14f}, {.28f, .03f}, {.40f, 0}, {.52f, .02f}, {.58f, .04f}, {.80f, .07f}};
        d.over = {{-1.52f, .085f}, {-1.32f, .014f}, {1.06f, .014f}, {1.16f, .125f}, {1.6f, .15f}};
        d.overF = .010f;
        d.y0 = .13f;
        d.yb = .225f;
        d.yF = .355f;
        d.yR = .515f;
        d.rs = .05f;
        d.flare = .014f;
        d.A[0] = {1.06f, .738f};
        d.A[1] = {.44f, .985f};
        d.A[2] = {-.04f, 1.052f};
        d.C[0] = {-1.42f, .85f};
        d.C[1] = {-.86f, 1.03f};
        d.C[2] = {-.46f, 1.062f};
        d.roofUp = .012f;
        d.crown = .045f;
        d.roofW = .50f;
        d.bulge = .010f;
        d.bowF = .20f;
        d.bowR = .06f;
        d.bowT = .06f;
        d.edge = .045f;
        d.formed=true;d.ra=.364f;
        d.nose={{.112f,.060f},{.16f,.011f},{.207f,.001f},{.288f,.014f},{.340f,.004f},{.377f,0},{.430f,.002f},{.493f,.012f},{.561f,.027f}};
        d.yF=.373f;
        d.press=[](vec2 p,vec2 n,float y){
          float t=smooth(.82f,-.58f,p.x),reach=smooth(-1.04f,-.665f,p.x);
          float h=y-(.406f+.061f*t);
          float duct=.032f*smooth(.104f+.062f*t,0,fabsf(h));
          float edge=.013f*smooth(.071f,.0f,fabsf(h-.077f-.056f*t));
          float x=p.x+.657f+.045f*(y-.449f);
          float pocket=.023f*smooth(.194f,.057f,fabsf(x))*smooth(.134f,.044f,fabsf(h));
          return (duct-edge)*t*reach+pocket;
        };
        d.A[1]={.481f,1.019f};d.A[2]={.003f,1.114f};d.C[0]={-1.42f,.924f};d.C[1]={-.913f,1.098f};d.C[2]={-.599f,1.119f};
        d.roofW=.634f;d.roofUp=.01f;d.crown=.026f;d.bowF=.18f;d.bowR=.048f;
        d.sh={{-2.22f,.879f},{-1.944f,.931f},{-1.416f,.924f},{-1.12f,.902f},{-.624f,.817f},{-.112f,.735f},{.46f,.708f},{1.06f,.738f},{1.40f,.781f},{1.724f,.731f},{2.044f,.623f},{2.243f,.573f},{2.338f,.562f}};
        d.ctr={{-2.22f,.879f},{-1.9f,.912f},{-1.47f,.969f},{1.065f,.746f},{1.526f,.678f},{1.979f,.605f},{2.226f,.566f},{2.338f,.562f}};
        d.tail={{.175f,.209f},{.261f,.115f},{.386f,.066f},{.53f,.028f},{.573f,.049f},{.79f,.058f},{.865f,.017f}};
        d.edge=.027f;d.rs=.029f;d.roofW=.545f;d.bowF=.24f;d.A[1]={.353f,1.035f};d.A[2]={.03f,1.079f};
        d.C[0]={-1.42f,.875f};d.C[1]={-.858f,1.034f};d.C[2]={-.535f,1.084f};
        d.swell=[](float x,float z){return -.022f*smooth(1.22f,1.36f,x)*smooth(1.8f,1.68f,x)*smooth(.45f,.34f,z);};
        break;
      case VK_MUSCLE:  // long hood, hips, fastback
        d.plan={{2.46f,0},{2.456f,.41f},{2.435f,.67f},{2.395f,.805f},{2.278f,.901f},{2.01f,.952f},{1.55f,.969f},{1.03f,.952f},{.62f,.925f},
              {-.18f,.914f},{-.72f,.94f},{-1.29f,.983f},{-1.65f,.987f},{-2.19f,.952f},{-2.365f,.891f},{-2.436f,.776f},{-2.454f,.523f},{-2.46f,0}};
        d.sh={{-2.46f,.909f},{-2.2f,.94f},{-1.6f,.966f},{-1.22f,.945f},{-.697f,.89f},{.318f,.849f},{1,.862f},{1.58f,.87f},{2.22f,.817f},{2.46f,.798f}};
        d.ctr={{-2.46f,.91f},{-2.25f,.954f},{-1.89f,.97f},{.53f,.974f},{1.2f,.94f},{1.9f,.911f},{2.35f,.834f},{2.46f,.798f}};
        d.side={{.16f,.134f},{.225f,.072f},{.32f,.039f},{.502f,.023f},{.61f,.009f},{.679f,.012f},{.738f,0},{.758f,.003f},{.845f,.022f},{.97f,.032f}};




        d.nose = {{.16f, .20f}, {.26f, .10f}, {.36f, .035f}, {.40f, .01f}, {.52f, .01f}, {.555f, .045f}, {.62f, .050f}, {.74f, .025f}, {.80f, .02f}};
        d.tail = {{.18f, .16f}, {.28f, .06f}, {.38f, .02f}, {.52f, .015f}, {.56f, .05f}, {.70f, .055f}, {.86f, .03f}};
        d.over = {{-2.22f, .11f}, {-2.02f, .014f}, {.60f, .014f}, {.74f, .10f}};
        d.y0 = .19f;
        d.yb = .28f;
        d.yF = .545f;
        d.yR = .555f;
        d.rs = .035f;
        d.flare = .010f;
        d.ra = .40f;
        d.A[0] = {.58f, .857f};
        d.A[1] = {.22f, 1.120f};
        d.A[2] = {-.08f, 1.205f};
        d.C[0] = {-2.06f, .905f};
        d.C[1] = {-1.22f, 1.200f};
        d.C[2] = {-.76f, 1.225f};
        d.roofUp = .012f;
        d.crown = .055f;
        d.roofW = .575f;
        d.bulge = .012f;
        d.bowF = .17f;
        d.bowR = .07f;
        d.formed=true;d.ra=.382f;
        d.A[1]={.216f,1.086f};d.A[2]={-.218f,1.207f};d.C[1]={-1.344f,1.231f};d.C[2]={-.912f,1.219f};
        d.roofW=.664f;d.roofUp=.007f;d.crown=.039f;d.bowF=.164f;d.bowR=.035f;
        d.sh={{-2.46f,.954f},{-2.236f,.996f},{-1.75f,1.03f},{-1.43f,1.026f},{-.89f,.943f},{-.346f,.868f},{.58f,.857f},{1.027f,.902f},{1.656f,.927f},{2.285f,.851f},{2.46f,.795f}};
        d.ctr={{-2.46f,.954f},{-2.24f,.97f},{-1.98f,1.045f},{.512f,.985f},{1.18f,.923f},{1.898f,.897f},{2.35f,.823f},{2.46f,.795f}};
        d.C[0]={-2.06f,1.016f};
        d.nose={{.16f,.144f},{.221f,.032f},{.311f,.061f},{.385f,.058f},{.411f,.018f},{.526f,.005f},{.578f,.064f},{.68f,.078f},{.753f,.039f},{.791f,.03f}};
        d.tail={{.18f,.143f},{.28f,.076f},{.43f,.008f},{.561f,.013f},{.607f,.083f},{.814f,.086f},{.941f,.014f}};
        d.C[0]={-2.06f,.949f};d.C[1]={-1.25f,1.216f};d.C[2]={-.776f,1.244f};
        d.A[1]={.195f,1.168f};d.A[2]={-.082f,1.224f};d.edge=.028f;d.roofW=.618f;
        d.swell=[](float x,float z){return .032f*smooth(.827f,1.13f,x)*smooth(2.31f,2.035f,x)*smooth(.095f,.014f,fabsf(z-.447f));};
        d.press=[](vec2 p,vec2 n,float y){return .024f*smooth(1.27f,.747f,fabsf(p.x))*smooth(.124f,0,fabsf(y+.042f*p.x-.535f));};
        break;
      case VK_SUV:  // truck-based wagon
        d.plan={{2.52f,0},{2.505f,.424f},{2.454f,.737f},{2.411f,.823f},{2.275f,.938f},{2.16f,.971f},{1.61f,1.012f},{1.28f,1.004f},
                {.83f,.958f},{-.42f,.953f},{-1.42f,1.024f},{-1.92f,1.011f},{-2.31f,.956f},{-2.415f,.886f},{-2.51f,.72f},{-2.52f,0}};
        d.sh={{-2.52f,1.286f},{-1.6f,1.313f},{0,1.202f},{1.02f,1.212f},{1.61f,1.243f},{2.38f,1.221f},{2.52f,1.184f}};
        d.ctr={{-2.52f,1.287f},{-1.5f,1.304f},{1.02f,1.273f},{1.60f,1.308f},{2.24f,1.28f},{2.52f,1.184f}};
        d.side={{.28f,.12f},{.4f,.05f},{.59f,.013f},{.69f,.018f},{.74f,.055f},{.90f,.043f},{1.015f,.005f},{1.083f,.004f},{1.24f,.069f}};
        d.nose={{.30f,.11f},{.42f,.021f},{.47f,0},{.62f,0},{.68f,.02f},{.72f,.049f},{.85f,.076f},{1.07f,.041f},{1.19f,.064f}};
        d.swell=[](float x,float z){
          float l=.421f+.124f*(x-1.1f);
          return smooth(1.13f,1.36f,x)*smooth(2.42f,2.18f,x)*(.046f*smooth(l+.032f,l-.018f,z)-.009f*smooth(.06f,0,fabsf(z-l-.065f)));
        };





        d.tail = {{.32f, .12f}, {.42f, .03f}, {.50f, 0}, {.64f, 0}, {.69f, .02f}, {.73f, .06f}, {.9f, .065f}, {1.13f, .085f}};
        d.over = {{-3, .016f}, {1.02f, .014f}, {1.18f, .080f}};
        d.overR = .016f;
        d.y0 = .36f;
        d.yb = .46f;
        d.yF = .705f;
        d.yR = .705f;
        d.ra = .475f;
        d.flare = .022f;
        d.A[0]={1.02f,1.212f}; d.A[1]={.617f,1.527f}; d.A[2]={.24f,1.770f};
        d.C[0]={-2.38f,1.297f}; d.C[1]={-2.253f,1.619f}; d.C[2]={-1.885f,1.789f};
        d.roofUp=.012f; d.crown=.043f; d.roofW=.773f; d.bulge=.004f;
        d.rs=.031f;









        d.bowF = .17f;
        d.bowR = .07f;
        d.bowT = .05f;
        d.edge = .06f;
        break;
      case VK_VAN:  // full-size panel van
        d.plan={{2.72f,0},{2.718f,.482f},{2.682f,.757f},{2.583f,.874f},{2.321f,.973f},{1.74f,.996f},{1.32f,.975f},{.405f,.958f},
                {.191f,.997f},{-1.49f,.999f},{-2.48f,.996f},{-2.615f,.95f},{-2.682f,.859f},{-2.71f,.55f},{-2.72f,0}};
        d.sh={{-2.72f,1.18f},{.4f,1.18f},{1.5f,1.166f},{1.97f,1.132f},{2.36f,1.110f},{2.72f,1.040f}};
        d.ctr={{-2.72f,1.18f},{1.6f,1.227f},{2.02f,1.177f},{2.48f,1.125f},{2.72f,1.040f}};



        d.side = {{.24f, .10f}, {.32f, .045f}, {.44f, .010f}, {.60f, 0}, {.9f, 0}, {1.05f, .008f}, {1.18f, .022f}};
        d.nose = {{.24f, .12f}, {.34f, .02f}, {.42f, 0}, {.56f, 0}, {.61f, .02f}, {.65f, .06f}, {.80f, .08f}, {.92f, .12f}};
        d.tail = {{.28f, .10f}, {.36f, .01f}, {.42f, 0}, {.54f, 0}, {.58f, .02f}, {.62f, .04f}, {1.18f, .045f}};
        d.over = {{-3, .010f}, {1.98f, .014f}, {2.12f, .070f}};
        d.overR = .010f;
        d.y0 = .30f;
        d.yb = .40f;
        d.yF = .625f;
        d.yR = .60f;
        d.ra = .43f;
        d.A[0]={1.98f,1.132f};d.A[1]={1.886f,1.608f};d.A[2]={1.534f,1.973f};
        d.C[0]={-2.64f,1.18f};d.C[1]={-2.621f,1.78f};d.C[2]={-2.549f,2.218f};
        d.roofUp=.062f; d.crown=.050f; d.roofW=.832f;








        d.bulge = .020f;
        d.bowF = .19f;
        d.bowR = .02f;
        d.bowT = .07f;
        d.edge = .09f;
        break;
      case VK_TRUCK:  // the cab only; the box is a separate thing
        d.plan={{3.72f,0},{3.71f,.48f},{3.669f,.805f},{3.585f,.947f},{3.418f,1.017f},{3.10f,1.046f},{2.3f,1.073f},{1.58f,1.062f},{1.39f,1.03f},{1.32f,.813f},{1.31f,0}};
        d.sh={{1.31f,1.50f},{3.0f,1.492f},{3.43f,1.48f},{3.72f,1.414f}};
        d.ctr={{1.31f,1.50f},{3.0f,1.537f},{3.45f,1.515f},{3.72f,1.414f}};



        d.side = {{.5f, .09f}, {.62f, .04f}, {.75f, .008f}, {.95f, 0}, {1.25f, 0}, {1.5f, .02f}};
        d.nose = {{.46f, .10f}, {.52f, .02f}, {.56f, 0}, {.74f, 0}, {.79f, .02f}, {.83f, .05f}, {1.1f, .065f}, {1.4f, .11f}};
        d.tail = {{.5f, .02f}, {1.5f, .02f}};
        d.over = {{0, .012f}, {3.36f, .014f}, {3.5f, .04f}};
        d.y0 = .62f;
        d.yb = .80f;
        d.yF = .80f;
        d.yR = .80f;
        d.ra = .53f;
        d.flare = .014f;
        d.axR = -9;
        d.A[0]={3.40f,1.48f};d.A[1]={3.196f,2.04f};d.A[2]={2.782f,2.372f};
        d.C[0]={1.40f,1.5f};d.C[1]={1.40f,1.98f};d.C[2]={1.42f,2.451f};
        d.roofUp=.013f; d.crown=.067f; d.roofW=.943f;








        d.bulge = .015f;
        d.bowF = .20f;
        d.bowR = .02f;
        d.bowT = .07f;
        d.edge = .08f;
        break;
      case VK_BUS:
        d.plan={{5.65f,0},{5.631f,.437f},{5.57f,.827f},{5.486f,1.017f},{5.398f,1.118f},{5.16f,1.25f},{4.14f,1.266f},{3.5f,1.261f},{.4f,1.262f},
                {-2.29f,1.27f},{-3.52f,1.27f},{-5.276f,1.232f},{-5.47f,1.167f},{-5.604f,.982f},{-5.64f,.778f},{-5.65f,0}};
        d.sh={{-5.65f,1.30f},{5.0f,1.30f},{5.4f,1.22f},{5.65f,1.14f}};
        d.ctr={{-5.65f,1.30f},{5.0f,1.30f},{5.4f,1.22f},{5.65f,1.14f}};
        d.side={{.28f,.092f},{.414f,.02f},{.50f,.01f},{.908f,.004f},{1.17f,.00f},{1.3f,.024f}};
        d.nose={{.30f,.095f},{.46f,.016f},{.62f,0},{.736f,.024f},{.782f,.056f},{1.014f,.021f},{1.14f,.042f}};





        d.tail = {{.30f, .04f}, {.42f, 0}, {.70f, 0}, {.74f, .02f}, {1.3f, .02f}};
        d.over = {{-6, .006f}, {6, .006f}};
        d.overF = .006f;
        d.overR = .006f;
        d.rs = .02f;
        d.y0 = .30f;
        d.yb = .40f;
        d.yF = .76f;
        d.yR = .76f;
        d.ra = .60f;
        d.flare = .006f;
        d.A[0]={5.50f,1.19f};d.A[1]={5.464f,2.032f};d.A[2]={4.972f,2.822f};
        d.C[0]={-5.56f,1.30f};d.C[1]={-5.531f,2.07f};d.C[2]={-5.189f,2.892f};
        d.roofUp=.049f; d.crown=.112f; d.roofW=1.065f;








        d.bulge = .055f;
        d.bowF = .10f;
        d.bowR = .04f;
        d.bowT = .10f;
        d.edge = .22f;
        break;
      case VK_PRELUDE:
      case VK_PRELUDE_R:  // fifth generation, BB6: long flat hood, tall lamps that lean back, a small round cabin
        d.fine = true;
        d.plan = {{2.2610f,0.0000f},{2.2510f,0.3660f},{2.2200f,0.6400f},{2.1830f,0.7330f},{2.1000f,0.8010f},{2.0000f,0.8360f},{1.4400f,0.9030f},{0.9410f,0.8900f},{0.3520f,0.8550f},{-0.3190f,0.8560f},{-0.9090f,0.9120f},{-1.4700f,0.9390f},{-1.9100f,0.9150f},{-2.1400f,0.8660f},{-2.2270f,0.7950f},{-2.2580f,0.7030f},{-2.2610f,0.0000f}};
        d.sh = {{-2.2610f,0.9060f},{-2.1000f,0.9700f},{-1.6400f,1.0190f},{-1.2310f,1.0150f},{-0.9540f,0.9980f},{-0.4000f,0.9370f},{0.1000f,0.8940f},{0.6000f,0.8460f},{0.8300f,0.8340f},{1.3250f,0.7930f},{1.7000f,0.7540f},{2.0300f,0.6930f},{2.2010f,0.6560f},{2.2610f,0.6440f}};
        d.ctr = {{-2.2610f,0.9100f},{-2.1000f,0.9720f},{-1.6780f,1.0430f},{-1.3100f,1.0480f},{0.9210f,0.8630f},{1.2100f,0.8240f},{1.6200f,0.7630f},{1.9800f,0.7060f},{2.2610f,0.6440f}};
        d.side = {{.145f,.051f},{.231f,.023f},{.315f,.017f},{.415f,.021f},{.504f,.028f},{.629f,.016f},{.724f,.004f},{.789f,.010f},{.854f,.033f},{.937f,.071f},{1.040f,.122f}};
        d.nose = {{0.1550f,0.0970f},{0.2370f,0.0250f},{0.3370f,0.0170f},{0.4100f,0.0090f},{0.4560f,0.0000f},{0.4980f,0.0020f},{0.5320f,0.0330f},{0.5950f,0.0380f},{0.6640f,0.0350f},{0.7350f,0.0490f}};
        d.tail = {{0.1700f,0.1230f},{0.2800f,0.0410f},{0.3820f,0.0020f},{0.4700f,0.0000f},{0.6020f,0.0210f},{0.6880f,0.0200f},{0.7250f,0.0470f},{0.8480f,0.0460f},{0.9050f,0.0090f},{1.0200f,0.0150f}};
        d.over = {{-2.2610f,0.0210f},{-1.9320f,0.0640f},{-1.6900f,0.0670f},{-1.4800f,0.0210f},{-0.9200f,0.0190f},{0.6200f,0.0160f},{1.3200f,0.0270f},{1.8400f,0.0430f},{2.2610f,0.0190f}};








        d.overF = .012f;
        d.overR = .024f;
        d.y0 = .168f;
        d.yb = .255f;
        d.yF = .545f;
        d.yR = .64f;
        d.rs = .040f;
        d.ra = .366f;
        d.flare = .005f;
        d.wy = s.wheelR + (k == VK_PRELUDE_R ? DROP_R : 0);
        d.A[0] = {0.8300f,0.8340f};
        d.A[1] = {0.3090f,1.0590f};
        d.A[2] = {-0.1490f,1.1940f};
        d.C[0] = {-1.6160f,1.0170f};
        d.C[1] = {-1.1300f,1.1510f};
        d.C[2] = {-0.6890f,1.2050f};
        d.roofUp = 0.0130f;
        d.crown = 0.0280f;
        d.roofW = 0.6100f;
        d.bulge = 0.0080f;
        d.bowF = 0.1210f;
        d.bowR = 0.0820f;
        d.bowT = 0.0470f;
        d.edge = 0.0240f;













        d.swell=[](float x,float z){
          float t=smooth(.98f,1.3f,x)*smooth(2.147f,1.890f,x);
          return t*(.042f*smooth(.25f,.024f,fabsf(z-.595f+.139f*(x-1))) - .026f*smooth(.458f,.201f,z));
        };


        if (k==VK_PRELUDE_R) {
          d.C[1]={-1.339f,1.090f}; d.C[2]={-.837f,1.215f};
          d.roofW=.559f; d.bowR=.066f; d.bowT=.052f;
          for(auto &p:d.sh) p.y+=.038f*smooth(-.840f,-1.364f,p.x)
            +.026f*smooth(.860f,1.238f,p.x)*smooth(1.945f,1.409f,p.x);
          for(auto &p:d.ctr) p.y+=.042f*smooth(-.840f,-1.423f,p.x);
          for(auto &p:d.nose) p.y+=.034f*smooth(.458f,.282f,p.x);
        }
        d.rs = .023f;
        d.flare = k == VK_PRELUDE_R ? .019f : .012f;
        for (auto &p : d.plan) p.y += (k == VK_PRELUDE_R ? .038f : .007f) * smooth(.49f, .84f, p.y) * smooth(.47f, 1.11f, fabsf(p.x));
        d.press = [](vec2 p, vec2 n, float y) {
          const float u=smooth(-1.183f,-.591f,p.x)*smooth(1.055f,.534f,p.x);
          const float t=smooth(.739f,-.615f,p.x), v=y-(.546f+.097f*t);
          const float roll=smooth(.088f+.052f*t,.006f,fabsf(v));
          const float crown=smooth(.095f,.0f,fabsf(v-.118f));
          return u*(roll*(.007f+.023f*t)-.009f*crown)*smooth(.56f,.2f,fabsf(n.x));
        };
        break;
      case VK_CIVIC:  // EK9: a short, upright hatchback with a long roof and a tail cut off square
        d.fine = true;
        d.plan = {{2.0900f,0.0000f},{2.0880f,0.3280f},{2.0670f,0.6190f},{2.0070f,0.7600f},{1.9450f,0.8140f},{1.7200f,0.8650f},{1.3200f,0.8780f},{0.7280f,0.8530f},{-0.4350f,0.8510f},{-1.1170f,0.8770f},{-1.5100f,0.8830f},{-1.8600f,0.8680f},{-2.0100f,0.8070f},{-2.0680f,0.6960f},{-2.0900f,0.0000f}};
        d.sh = {{-2.0900f,0.9990f},{-1.8510f,1.0520f},{-1.2490f,1.0500f},{-0.6880f,0.9830f},{-0.1520f,0.9510f},{0.4780f,0.9260f},{0.9050f,0.8940f},{1.3100f,0.8610f},{1.7750f,0.7940f},{1.9900f,0.7850f},{2.0900f,0.7590f}};
        d.ctr = {{-2.0900f,0.9990f},{-1.8600f,1.0620f},{0.9970f,0.9470f},{1.3550f,0.8740f},{1.7480f,0.8150f},{2.0900f,0.7600f}};
        d.side = {{0.1470f,0.0560f},{0.2260f,0.0170f},{0.3670f,0.0310f},{0.4630f,0.0410f},{0.5870f,0.0140f},{0.6700f,0.0110f},{0.7350f,0.0180f},{0.8430f,0.0070f},{0.8920f,0.0240f},{0.9630f,0.0540f},{1.0600f,0.0720f}};
        d.nose = {{0.1470f,0.0460f},{0.2430f,0.0020f},{0.3810f,0.0050f},{0.4540f,0.0110f},{0.5020f,0.0040f},{0.5540f,0.0290f},{0.6410f,0.0290f},{0.7030f,0.0180f},{0.7800f,0.0510f}};
        d.tail = {{0.1460f,0.1160f},{0.2380f,0.0220f},{0.4400f,0.0050f},{0.4920f,0.0000f},{0.5740f,0.0110f},{0.6080f,0.0510f},{0.7280f,0.0570f},{0.8120f,0.0540f},{0.9340f,0.0290f},{1.0300f,0.0760f}};
        d.over = {{-2.1000f,0.0240f},{-1.6720f,0.0240f},{-0.9740f,0.0160f},{0.6110f,0.0160f},{1.0140f,0.0130f},{1.6290f,0.0330f},{2.0900f,0.0180f}};







        d.overF = .012f;
        d.overR = .012f;
        d.y0 = .172f;
        d.yb = .25f;
        d.yF = .50f;
        d.yR = .55f;
        d.rs = .042f;
        d.ra = .350f;
        d.flare = .005f;
        d.A[0] = {0.9640f,0.8910f};
        d.A[1] = {0.6670f,1.1260f};
        d.A[2] = {0.3560f,1.3210f};
        d.C[0] = {-1.9300f,1.0450f};
        d.C[1] = {-1.8210f,1.2190f};
        d.C[2] = {-1.6860f,1.3180f};
        d.roofUp = 0.0190f;
        d.crown = 0.0310f;
        d.roofW = 0.6580f;
        d.bulge = 0.0080f;
        d.bowF = 0.1090f;
        d.bowR = 0.0660f;
        d.bowT = 0.0340f;
        d.edge = 0.0320f;













        d.swell = [](float x, float z) { return .023f * smooth(.95f, 1.25f, x) * smooth(2.0f, 1.7f, x) * smooth(.07f, -.02f, z - lerpM(.60f, .40f, sat((x - 1) / .9f))); };
        d.formed=true;d.rs=.037f;d.ra=.332f;d.flare=.010f;
        d.plan={{2.09f,0},{2.081f,.362f},{2.044f,.658f},{1.975f,.785f},{1.82f,.861f},{1.566f,.896f},{1.264f,.903f},{.8f,.876f},{.21f,.859f},{-.36f,.866f},{-.97f,.893f},{-1.355f,.91f},{-1.76f,.893f},{-1.969f,.836f},{-2.057f,.693f},{-2.09f,0}};
        d.sh={{-2.09f,.995f},{-1.89f,1.05f},{-1.38f,1.057f},{-.76f,.99f},{-.15f,.945f},{.42f,.911f},{.94f,.893f},{1.285f,.86f},{1.71f,.793f},{1.998f,.745f},{2.09f,.736f}};
        d.ctr={{-2.09f,.995f},{-1.92f,1.061f},{.998f,.94f},{1.317f,.856f},{1.79f,.771f},{2.09f,.736f}};
        d.side={{.145f,.061f},{.222f,.029f},{.32f,.024f},{.465f,.028f},{.636f,.013f},{.764f,.009f},{.888f,.026f},{1.06f,.059f}};
        d.nose={{.145f,.047f},{.231f,.004f},{.342f,.013f},{.457f,.002f},{.493f,.006f},{.548f,.029f},{.638f,.033f},{.721f,.057f}};
        d.tail={{.146f,.117f},{.244f,.038f},{.349f,.012f},{.481f,0},{.562f,.016f},{.615f,.052f},{.735f,.052f},{.905f,.038f},{1.05f,.091f}};
        d.A[1]={.653f,1.105f};d.A[2]={.25f,1.282f};
        d.C[1]={-1.793f,1.19f};d.C[2]={-1.48f,1.297f};
        d.roofW=.64f;d.roofUp=.023f;d.bulge=.013f;d.crown=.034f;d.bowF=.127f;
        d.press=[](vec2 p,vec2 n,float y){
          float t=smooth(.98f,-1.33f,p.x);
          float hip=.713f+.162f*t;
          float tuck=.034f*smooth(.225f,0.f,fabsf(y-.398f-.085f*t))*smooth(-1.16f,-.656f,p.x)*smooth(1.0f,.685f,p.x);
          return smooth(.66f,.11f,fabsf(n.x))*(tuck-.016f*smooth(.078f,.012f,fabsf(y-hip))-.009f*smooth(.069f,0,fabsf(y-.275f-.035f*t)));
        };
        d.swell=[](float x,float z){
          float l=.559f-.159f*smooth(1.01f,2.067f,x);
          return smooth(.976f,1.205f,x)*smooth(2.038f,1.746f,x)*(.021f*smooth(.10f,0,fabsf(z-l))-.009f*smooth(l,.143f,z));
        };
        break;
      case VK_S2000:  // AP1: nearly half of it is bonnet, the seats sit just ahead of the back axle
        d.fine = true;
        d.plan = {{2.0680f,0.0000f},{2.0510f,0.4480f},{2.0220f,0.6620f},{1.9810f,0.7710f},{1.8950f,0.8340f},{1.4810f,0.9050f},{1.2440f,0.9090f},{0.8340f,0.8730f},{0.1390f,0.8420f},{-0.4240f,0.8590f},{-0.8890f,0.9230f},{-1.2910f,0.9550f},{-1.6010f,0.9430f},{-1.8900f,0.9150f},{-2.0170f,0.8610f},{-2.0610f,0.7690f},{-2.0680f,0.0000f}};
        d.sh = {{-2.0680f,0.9070f},{-1.8330f,0.9280f},{-1.3160f,0.9570f},{-1.0510f,0.9530f},{-0.6230f,0.8660f},{-0.2390f,0.8110f},{0.3460f,0.7940f},{0.8800f,0.8060f},{1.2840f,0.8070f},{1.5430f,0.7540f},{1.8540f,0.6710f},{2.0680f,0.6240f}};
        d.ctr = {{-2.0680f,0.9070f},{-1.8620f,0.9420f},{-1.5230f,0.9560f},{-1.0340f,0.9470f},{0.7820f,0.8530f},{0.9980f,0.8100f},{1.3700f,0.7490f},{1.6600f,0.6880f},{2.0680f,0.6240f}};
        d.side = {{.141f,.058f},{.201f,.028f},{.291f,.017f},{.398f,.033f},{.462f,.037f},{.528f,.026f},{.630f,.006f},{.714f,.008f},{.782f,.024f},{.864f,.063f},{.952f,.103f}};
        d.nose = {{0.1550f,0.1220f},{0.2100f,0.0610f},{0.2540f,0.0260f},{0.3440f,0.0170f},{0.3990f,0.0210f},{0.4420f,0.0040f},{0.4680f,0.0000f},{0.4890f,0.0180f},{0.5740f,0.0210f},{0.6060f,0.0080f},{0.6460f,0.0140f}};
        d.tail = {{0.1500f,0.1710f},{0.2280f,0.1150f},{0.2890f,0.0550f},{0.3440f,0.0190f},{0.4700f,0.0090f},{0.5460f,0.0000f},{0.6180f,0.0240f},{0.7400f,0.0450f},{0.8040f,0.0220f},{0.8400f,0.0030f},{0.9370f,0.0130f}};
        d.over = {{-2.1000f,0.0190f},{-1.7880f,0.0500f},{-1.0000f,0.0170f},{0.7110f,0.0130f},{0.9700f,0.0220f},{1.3050f,0.0450f},{1.6420f,0.0580f},{2.0700f,0.0210f}};







        d.overF = .024f;
        d.overR = .012f;
        d.y0 = .150f;
        d.yb = .23f;
        d.yF = .47f;
        d.yR = .60f;
        d.rs = .038f;
        d.ra = .368f;
        d.flare = .008f;
        d.A[0] = {0.6800f,0.8030f};
        d.A[1] = {0.2200f,1.0380f};
        d.A[2] = {-0.1650f,1.1810f};
        d.C[0] = {-1.2200f,0.9550f};
        d.C[1] = {-1.0630f,1.1180f};
        d.C[2] = {-0.8350f,1.1930f};
        d.roofUp = 0.0120f;
        d.crown = 0.0250f;
        d.roofW = 0.6150f;
        d.bulge = 0.0130f;
        d.bowF = 0.1410f;
        d.bowR = 0.0520f;
        d.bowT = 0.0430f;
        d.edge = 0.0290f;













        d.swell = [](float x, float z) { return .012f * smooth(.85f, 1.15f, x) * smooth(2.0f, 1.6f, x) * smooth(.06f, -.02f, z - lerpM(.56f, .36f, sat((x - .9f) / 1.0f))); };
        d.press=[](vec2 p,vec2 n,float y) {
          float blend=smooth(-1.090f,-.569f,p.x)*smooth(.878f,.356f,p.x);
          float t=smooth(.562f,-.630f,p.x), h=y-(.460f+.058f*t);
          float bowl=smooth(.081f+.095f*t,0,fabsf(h));
          float fold=smooth(.079f,.012f,fabsf(h-.097f-.041f*t));
          return blend*(.031f*bowl-.013f*fold);
        };



        d.rs = .027f; d.flare = .014f;
        d.swell = [](float x,float z) {
          return smooth(.73f,1.05f,x)*smooth(1.95f,1.65f,x)*
                 (.031f*smooth(.12f,.01f,fabsf(z-.575f+.17f*(x-1))) - .022f*smooth(.36f,.15f,z));
        };
        break;
      case VK_NSX:  
        d.fine = true;
        d.plan = {{2.2150f,0.0000f},{2.1910f,0.4440f},{2.1520f,0.6530f},{2.0680f,0.7970f},{1.9800f,0.8560f},{1.5250f,0.9370f},{1.3080f,0.9380f},{0.9070f,0.8930f},{0.3310f,0.8420f},{-0.3290f,0.8300f},{-0.8060f,0.9730f},{-1.2510f,1.0150f},{-1.5800f,1.0020f},{-1.9400f,0.9880f},{-2.1460f,0.8810f},{-2.2010f,0.7570f},{-2.2150f,0.0000f}};
        d.sh = {{-2.2150f,0.9250f},{-1.9650f,0.9660f},{-1.3510f,0.9720f},{-1.0300f,0.9450f},{-0.7440f,0.8780f},{-0.4290f,0.7770f},{-0.0500f,0.7290f},{0.5390f,0.7410f},{1.0120f,0.7670f},{1.3390f,0.7620f},{1.5150f,0.7210f},{1.8250f,0.6090f},{2.0660f,0.5500f},{2.2150f,0.5250f}};
        d.ctr = {{-2.2150f,0.9210f},{-1.9220f,0.9390f},{-1.4210f,0.9150f},{-1.0410f,0.8950f},{1.1310f,0.7940f},{1.4970f,0.6920f},{1.7500f,0.6060f},{2.0300f,0.5500f},{2.2150f,0.5250f}};
        d.side = {{.141f,.062f},{.215f,.031f},{.270f,.017f},{.358f,.033f},{.431f,.047f},{.512f,.035f},{.604f,.006f},{.682f,.009f},{.765f,.024f},{.865f,.048f},{.962f,.072f}};
        d.nose = {{0.1520f,0.1340f},{0.2180f,0.0740f},{0.2980f,0.0340f},{0.3750f,0.0370f},{0.4100f,0.0210f},{0.4480f,0.0010f},{0.4770f,0.0010f},{0.5060f,0.0180f},{0.5470f,0.0620f}};
        d.tail = {{0.1500f,0.1810f},{0.2460f,0.1540f},{0.3240f,0.1050f},{0.3730f,0.0480f},{0.4690f,0.0180f},{0.5560f,0.0000f},{0.6100f,0.0230f},{0.6750f,0.0590f},{0.8100f,0.0680f},{0.8530f,0.0490f},{0.9310f,0.0090f},{0.9610f,0.0130f}};
        d.over = {{-2.2400f,0.0160f},{-1.6450f,0.0850f},{-1.2960f,0.0960f},{-0.9950f,0.0610f},{-0.7020f,0.0180f},{0.8240f,0.0120f},{1.3530f,0.0390f},{1.8620f,0.0340f},{2.2200f,0.0230f}};







        d.overF = .012f;
        d.overR = .014f;
        d.y0 = .155f;
        d.yb = .24f;
        d.yF = .43f;
        d.yR = .62f;
        d.rs = .040f;
        d.ra = .358f;
        d.raF = .336f;
        d.wyF = .2930f;
        d.flare = .008f;
        d.A[0] = {1.0360f,0.7670f};
        d.A[1] = {0.6370f,0.9700f};
        d.A[2] = {0.3050f,1.1270f};
        d.C[0] = {-1.1030f,0.9580f};
        d.C[1] = {-0.7630f,1.0720f};
        d.C[2] = {-0.3210f,1.1260f};
        d.roofUp = 0.0150f;
        d.crown = 0.0260f;
        d.roofW = 0.5220f;
        d.bulge = 0.0060f;
        d.bowF = 0.1370f;
        d.bowR = 0.0840f;
        d.bowT = 0.0660f;
        d.edge = 0.0240f;













        d.swell = [](float x, float z) { return .010f * smooth(1.0f, 1.3f, x) * smooth(2.0f, 1.6f, x) * smooth(.05f, -.03f, fabsf(z - .30f) - .10f) * -.6f; };
        d.press=[](vec2 p,vec2 n,float y) {
          float t=smooth(.850f,-.582f,p.x);
          float h=y-(.432f+.082f*t);
          float bowl=smooth(.086f+.097f*t,.018f,fabsf(h));
          float lip=smooth(.109f,.017f,fabsf(h-.084f-.065f*t));
          return (.055f*bowl-.012f*lip)*t*smooth(-.848f,-.468f,p.x);
        };



        d.rs=.027f; d.flare=.013f;
        break;
      case VK_CAB: {  // Metro 09, a high-shouldered city saloon on the five-metre platform
        d.plan = {{2.64f,0},{2.639f,.298f},{2.621f,.587f},{2.57f,.753f},{2.479f,.843f},{2.30f,.906f},
                  {2.08f,.941f},{1.63f,.967f},{1.36f,.966f},{.93f,.953f},{.46f,.943f},{-.29f,.947f},
                  {-.88f,.955f},{-1.42f,.974f},{-1.85f,.97f},{-2.24f,.934f},{-2.445f,.899f},
                  {-2.554f,.839f},{-2.611f,.739f},{-2.636f,.552f},{-2.64f,.308f},{-2.64f,0}};
        d.sh = {{-2.64f,.938f},{-2.46f,.976f},{-2.10f,1.005f},{-1.72f,1.009f},{-1.15f,.999f},{-.4f,.969f},
                {.56f,.933f},{.98f,.919f},{1.59f,.906f},{1.92f,.892f},{2.32f,.839f},{2.52f,.81f},{2.64f,.800f}};
        d.ctr = {{-2.64f,.938f},{-2.43f,.99f},{-1.78f,1.06f},{.95f,1.012f},{1.45f,.973f},{2.04f,.912f},{2.44f,.851f},{2.64f,.80f}};
        d.side = {{.14f,.123f},{.20f,.071f},{.274f,.043f},{.325f,.021f},{.39f,.014f},{.53f,.022f},
                  {.65f,.019f},{.76f,.005f},{.796f,0},{.828f,.005f},{.915f,.025f},{1.01f,.047f}};
        d.nose = {{.18f,.13f},{.25f,.05f},{.31f,.018f},{.36f,.004f},{.50f,0},
                  {.535f,.010f},{.56f,.040f},{.60f,.055f},{.70f,.078f},{.80f,.104f}};
        d.tail = {{.20f,.14f},{.27f,.055f},{.33f,.018f},{.38f,.004f},{.51f,0},
                  {.545f,.010f},{.572f,.040f},{.62f,.052f},{.75f,.068f},{.94f,.10f}};
        d.over = {{-1.98f,.073f},{-1.75f,.030f},{-.2f,.017f},{.98f,.019f},{1.15f,.086f}};
        d.y0=.174f; d.yb=.273f; d.yF=.555f; d.yR=.565f; d.rs=.035f;
        d.edge=.032f; d.ra=.379f; d.flare=.014f;
        d.A[0]={.98f,.919f}; d.A[1]={.592f,1.219f}; d.A[2]={.21f,1.352f};
        d.C[0]={-1.763f,1.01f}; d.C[1]={-1.474f,1.249f}; d.C[2]={-1.151f,1.376f};
        d.roofUp=.021f; d.crown=.048f; d.roofW=.666f; d.bowT=.044f;
        d.bowF=.139f; d.bowR=.097f; d.bulge=.008f;
        d.swell=[](float x, float z){
          const float w=smooth(1.13f,1.46f,x)*smooth(2.49f,2.095f,x);
          const float line=.39f+.165f*(x-1.08f);
          return w*(.028f*smooth(line+.058f,line-.015f,z)-.012f*smooth(.069f,0,fabsf(z-line-.056f)))*smooth(.785f,.645f,z);
        };
        d.press=[](vec2 p,vec2 n,float y){
          const float shoulder=smooth(-2.39f,-1.9f,p.x)*smooth(2.28f,1.92f,p.x);
          const float fold=y-.78f+.030f*p.x;
          return shoulder*(.016f*smooth(.11f,0,fabsf(fold+.089f))-.011f*smooth(.05f,0,fabsf(fold)));
        };
        break;
      }
      default:  // body-on-frame four-door, long, wide and upright: taxi, police car and, stretched, the limousine
        d.plan = {{2.64f, 0},    {2.63f, .30f},  {2.585f, .60f},  {2.47f, .79f},  {2.22f, .895f},  {1.56f, .945f}, {.6f, .965f},
                  {-.5f, .967f}, {-1.42f, .95f}, {-2.10f, .915f}, {-2.45f, .82f}, {-2.585f, .62f}, {-2.63f, .30f}, {-2.64f, 0}};
        d.sh = {{-2.64f, .90f}, {-2.45f, .935f}, {-1.7f, .955f}, {-.3f, .947f}, {1.0f, .925f}, {1.7f, .872f}, {2.15f, .800f}, {2.4f, .772f}, {2.64f, .762f}};
        d.ctr = {{-2.64f, .915f}, {-2.5f, .97f}, {-1.75f, 1.02f}, {1.0f, 1.0f}, {1.6f, .960f}, {2.2f, .870f}, {2.5f, .795f}, {2.64f, .762f}};
        d.side = {{.16f, .115f}, {.22f, .075f}, {.30f, .035f}, {.45f, .010f}, {.60f, 0}, {.70f, .002f}, {.80f, .012f}, {.92f, .036f}, {1.0f, .05f}};
        d.nose = {{.18f, .13f},   {.25f, .05f},  {.31f, .018f}, {.36f, .004f}, {.50f, 0},
                  {.535f, .010f}, {.56f, .040f}, {.60f, .055f}, {.70f, .078f}, {.78f, .110f}};
        d.tail = {{.20f, .14f},   {.27f, .055f},  {.33f, .018f}, {.38f, .004f}, {.51f, 0},
                  {.545f, .010f}, {.572f, .040f}, {.62f, .052f}, {.75f, .068f}, {.90f, .10f}};
        d.over = {{-1.95f, .085f}, {-1.70f, .014f}, {.98f, .014f}, {1.12f, .075f}};
        d.y0 = .19f;
        d.yb = .275f;
        d.yF = .555f;
        d.yR = .565f;
        d.A[0] = {.98f, .925f};
        d.A[1] = {.56f, 1.235f};
        d.A[2] = {.20f, 1.355f};
        d.C[0] = {-1.76f, .955f};
        d.C[1] = {-1.34f, 1.25f};
        d.C[2] = {-1.00f, 1.365f};
        d.roofUp = .030f;
        d.crown = .055f;
        d.roofW = .615f;
        d.bowF = .16f;
        d.bowR = .10f;
        if(k==VK_POLICE){
          // Patrol. Radiused, buttressed fenders stand proud of the armoured door skins.
          d.plan={{2.64f,0},{2.63f,.44f},{2.592f,.675f},{2.479f,.872f},{2.355f,.932f},{2.13f,.963f},
                  {1.55f,.98f},{1.19f,.968f},{.886f,.947f},{0,.938f},{-.76f,.949f},{-1.14f,.978f},
                  {-1.58f,.993f},{-2.05f,.968f},{-2.37f,.954f},{-2.564f,.835f},{-2.62f,.70f},{-2.64f,0}};
          d.sh={{-2.64f,1.024f},{-2.44f,1.06f},{-1.73f,1.081f},{-.884f,1.026f},{.405f,.988f},
                {1.022f,.963f},{1.545f,.971f},{1.988f,.94f},{2.42f,.885f},{2.64f,.874f}};
          d.ctr={{-2.64f,1.024f},{-2.47f,1.055f},{-1.7f,1.066f},{.99f,1.044f},{1.781f,.992f},{2.28f,.92f},{2.64f,.874f}};
          d.side={{.16f,.119f},{.236f,.057f},{.296f,.028f},{.39f,.007f},{.485f,0},{.531f,.007f},
                  {.685f,.018f},{.81f,.006f},{.877f,.001f},{.926f,.009f},{1.1f,.048f}};
          d.nose={{.16f,.154f},{.23f,.056f},{.34f,.015f},{.422f,0},{.52f,.008f},{.574f,.054f},
                  {.765f,.073f},{.83f,.068f},{.90f,.11f}};
          d.tail={{.18f,.151f},{.26f,.052f},{.371f,0},{.517f,.004f},{.58f,.04f},{.63f,.09f},
                  {.80f,.091f},{.957f,.062f},{1.05f,.096f}};
          d.yb=.279f; d.yF=.57f; d.yR=.601f; d.rs=.037f; d.flare=.018f;
          d.A[0]={.98f,.963f}; d.A[1]={.517f,1.28f}; d.A[2]={.166f,1.367f};
          d.C[0]={-1.76f,1.081f}; d.C[1]={-1.432f,1.30f}; d.C[2]={-1.11f,1.389f};
          d.roofUp=.025f; d.crown=.033f; d.roofW=.694f; d.edge=.031f; d.bulge=.009f;
          d.swell=[](float x,float z){
            float e=.45f-.107f*(x-1.13f);
            return smooth(1.13f,1.514f,x)*smooth(2.53f,2.22f,x)*
                   (.055f*smooth(e+.034f,e-.038f,z)-.014f*smooth(.068f,0,fabsf(z-e-.057f)));
          };
        } else if(k==VK_LIMO){
          // Regent. Extended steel rails, prow and tail taper, formal close-coupled roof.
          d.plan={{2.64f,0},{2.624f,.39f},{2.55f,.49f},{2.528f,.736f},{2.474f,.852f},{2.203f,.957f},
                  {1.61f,.991f},{.83f,.959f},{.1f,.96f},{-.11f,.96f},{-.93f,.976f},{-1.57f,.988f},
                  {-2.21f,.964f},{-2.46f,.917f},{-2.579f,.799f},{-2.631f,.47f},{-2.64f,0}};
          d.sh={{-2.64f,1.048f},{-2.33f,1.118f},{-1.7f,1.107f},{-.9f,1.047f},{-.116f,1.022f},
                {.116f,1.015f},{.99f,.991f},{1.58f,.996f},{2.25f,.966f},{2.64f,.957f}};
          d.ctr={{-2.64f,1.048f},{-2.27f,1.113f},{-1.73f,1.142f},{.99f,1.074f},{1.85f,1.054f},{2.38f,1.021f},{2.64f,.957f}};
          d.side={{.16f,.126f},{.236f,.06f},{.323f,.026f},{.38f,.015f},{.44f,.017f},{.64f,.01f},
                  {.854f,0},{.90f,.005f},{1.03f,.032f}};
          d.nose={{.18f,.155f},{.255f,.068f},{.342f,.018f},{.495f,0},{.56f,.034f},{.61f,.04f},{.83f,.03f},{.9f,.07f}};
          d.tail={{.17f,.146f},{.27f,.054f},{.343f,.013f},{.466f,0},{.54f,.01f},{.594f,.051f},{.745f,.068f},{.95f,.054f},{1.01f,.077f}};
          d.yF=.544f; d.yR=.564f; d.rs=.033f; d.flare=.009f; d.bowF=.126f; d.bowR=.082f;
          d.A[0]={.91f,.991f}; d.A[1]={.428f,1.194f}; d.A[2]={.078f,1.364f};
          d.C[0]={-1.76f,1.107f}; d.C[1]={-1.496f,1.297f}; d.C[2]={-1.203f,1.394f};
          d.crown=.035f; d.roofW=.735f; d.bowT=.026f; d.edge=.026f;
          d.swell=[](float x,float z){
            return smooth(2.616f,2.95f,x)*smooth(3.964f,3.535f,x)*(.024f*smooth(.065f,0,z)+.019f*smooth(.12f,0,fabsf(z-.53f)));
          };
        }
        if (k == VK_LIMO) {
          shift(d.plan, 0, 1.41f, -1.41f);
          shift(d.sh, 0, 1.41f, -1.41f);
          shift(d.ctr, 0, 1.41f, -1.41f);
          shift(d.over, 0, 1.52f, -1.36f);
          for (auto &a : d.A) a.x += 1.52f;
          for (auto &a : d.C) a.x -= 1.36f;
          d.roofUp = .012f;
        }
        break;
    }
    return d;
  }

  // ---- shared assemblies ----
  void side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF);
  void arches(Finish rockerF);
  Cuts lidCuts(int m) const {  // from the outer edge to the screen
    if (!hi) return lin(0, 1, m);
    Cuts c{0, .012f, .028f, .050f, .078f};
    for (int i = 1; i <= m; i++)
      if ((float)i / m > .09f) c.push_back((float)i / m);
    return c;
  }
  Cuts acrossCuts(int m) const {
    if (!hi) return lin(-1, 1, m);
    Cuts c;
    for (int i = 0; i <= m; i++) {
      const float t = 2.f * i / m - 1;
      c.push_back(sgn(t) * (1 - powf(1 - fabsf(t), 1.6f)));
    }
    return c;
  }
  void hood(float xCorner, float xBase, float bow);
  void trunk(float xCorner, float xBase, float bow, float faceT, float faceY);
  // Tailgate: the rear screen with its frame, the panel under it, hinged at the roof.
  void tailgate(float faceT, float faceY, float my0 = .06f) {
    const CarDef &c = sh.d;
    screen(true, o.part[VP_TRUNK], o.pane[VP_GLASS_R], 0, .05f, my0, .06f);
    both(o.part[VP_TRUNK], [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, faceT, step), hi ? Cuts{0, .2f, .4f, .6f, .85f, .95f, 1.1f, 1.25f} : Cuts{0, .9f, 1.1f, 1.25f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
            if (v <= 1.1f) return sh.tub(u, v < .85f ? lerpM(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f));
            vec3 p = sh.tub(u, y1 + a + sh.over(u) - .002f), q_ = sh.screen(true, clampf(p.z / sh.G(1, 0).z, -1, 1), 0);
            return lerpM(p, q_, (v - 1.1f) / .15f);
          },
          2 | 4);
    });
    if (hi) {
      Pen k(&o.part[VP_TRUNK]);
      k.in = true;
      k.m.st = S(0x3a3a3c, M_PLAIN, .9f);
      k.grid(lin(-faceT * .95f, faceT * .95f, 5), {0, 1},
             [&](float t, float v) { return sh.skin(sh.L - t, lerpM(faceY + .02f, sh.sh(sh.L) - .06f, v), -.05f); });
    }
    vec3 r = sh.roof(1, 0);
    o.pivot[VP_TRUNK] = {r.x, r.y - .02f, 0};
  }
  void seats(std::initializer_list<vec3> rows, float w);
  void shelf(float x0, float y, float w);
  void setHelm(float fwd = .46f, float up = .30f) { o.helm = {s.seat.x + fwd, s.seat.y + up, s.seat.z}; }
  void plates(float yF, float yR, int partR, float offF = .018f, float offR = .012f) {
    o.plate[0] = on(0, yF, offF);
    o.plate[1] = on(sh.L, yR, offR);
    o.plateOn[1] = partR;
  }
  void badge(Mesh &d, float u, float w, float W, int i);

  // ---- fine coachwork ------------------------------------------------------------
  // The Hondas are cut from one unbroken skin: every panel, lamp and opening is a zone of it with an outline of its own, and what no zone claims is the body.
  // So highlights run through a shut line without a step, and a lens is exactly the piece of surface that is missing from the wing around it.
  struct At {
    float t, b, x, z, w;
  };  // a point of the right-hand skin: metres round from the middle of the nose and of the tail, position along the car, half width, height
  typedef std::function<float(const At &)> Zone;  // how deep inside an area a point lies, metres; below 0 outside
  typedef std::vector<vec2> Pts;
  static float convex(const Pts &q, vec2 p, float r) {  // the same for a convex outline with corners rounded to r
    const int n = (int)q.size();
    float area = 0, d = 1e9f, e2 = 0;
    for (int i = 0; i < n; i++) area += q[i].x * q[(i + 1) % n].y - q[(i + 1) % n].x * q[i].y;
    const float sg = area > 0 ? 1.f : -1.f;
    for (int i = 0; i < n; i++) {
      const vec2 a = q[i], b = q[(i + 1) % n], v = b - a;
      const float l = len(v);
      if (l < 1e-5f) continue;
      const float k = sg * (v.x * (p.y - a.y) - v.y * (p.x - a.x)) / l;
      d = std::min(d, k);
      if (k < r) e2 += (r - k) * (r - k);
    }
    return e2 > 0 ? r - sqrtf(e2) : d;
  }
  float wOf(float u, float y) const {  // running coordinate of the skin at a height, over the rounding of the shoulder too
    const float y1 = sh.sh(u) - sh.d.rs;
    return y <= y1 ? y : y1 + sh.d.rs * asinf(std::min(1.f, (y - y1) / sh.d.rs));
  }
  float find(float a, float b, float want, float y, bool x) const {  // where between a and b on the skin z, or x, first reaches a value
    const int N = 160;
    float v0 = 0, u0 = a;
    for (int i = 0; i <= N; i++) {
      const float u = lerpM(a, b, (float)i / N);
      const vec3 p = sh.tub(u, wOf(u, y));
      const float v = (x ? p.x : p.z) - want;
      if (i && (v0 <= 0) != (v <= 0)) return lerpM(u0, u, v0 / (v0 - v));
      v0 = v;
      u0 = u;
    }
    return b;
  }
  // Corners of an outline: on the nose or tail by half width, or round the corner by x. All of them are where the metal really is.
  vec2 fz(float z, float y) const {
    if (z < 0) return {z, y};
    const float u = find(0, sh.L * .5f, z, y, false);
    return {u, wOf(u, y)};
  }
  vec2 fx(float x, float y) const {
    const float u = find(0, sh.L, x, y, true);
    return {u, wOf(u, y)};
  }
  vec2 bz(float z, float y) const {
    if (z < 0) return {z, y};
    const float u = find(sh.L, sh.L * .5f, z, y, false);
    return {sh.L - u, wOf(u, y)};
  }
  vec2 bx(float x, float y) const {
    const float u = find(0, sh.L, x, y, true);
    return {sh.L - u, wOf(u, y)};
  }
  vec3 nose3(float z, float y) const {
    const vec2 q = fz(z, y);
    return sh.tub(q.x, q.y);
  }
  vec3 tail3(float z, float y) const {
    const vec2 q = bz(z, y);
    return sh.tub(sh.L - q.x, q.y);
  }
  static Zone nose(Pts q, float r = .012f) {
    return [=](const At &a) { return convex(q, {a.t, a.w}, r); };
  }
  static Zone tail(Pts q, float r = .012f) {
    return [=](const At &a) { return convex(q, {a.b, a.w}, r); };
  }
  static Zone flank(Pts q, float r = .012f) {
    return [=](const At &a) { return convex(q, {a.x, a.w}, r); };
  }
  static Zone both(Zone a, Zone b) {
    return [=](const At &p) { return std::min(a(p), b(p)); };
  }
  static Zone either(Zone a, Zone b) {
    return [=](const At &p) { return std::max(a(p), b(p)); };
  }
  static Zone less(Zone a, Zone b) {
    return [=](const At &p) { return std::min(a(p), -b(p)); };
  }
  static Zone shrunk(Zone a, float k) {
    return [=](const At &p) { return a(p) - k; };
  }
  static Zone edgeOf(Zone a, float in_, float out_ = 0) {  // a ribbon along the outline
    return [=](const At &p) {
      const float d = a(p);
      return std::min(in_ - d, d + out_);
    };
  }
  Zone below(Tab line, bool rear) const {  // everything under a line that runs round the car; line: distance round, height
    return [=](const At &a) { return spl(line, rear ? a.b : a.t) - a.w; };
  }
  Zone arch(bool rear) const {
    const float ax = rear ? sh.d.axR : sh.d.axF, wy = sh.d.wy_(rear), ra = sh.d.ra_(rear);
    return [=](const At &a) { return ra - len(vec2{a.x - ax, a.w - wy}); };
  }
  std::vector<Zone> taken, seams, open;  // what has been cut out so far; seams: those with a neighbour behind the gap; open: those one can look into
  Cuts skinU, skinV;
  const float seam = hi ? .0021f : 0;  // half a shut line
  void skinGrid(float noseX, float tailX);
  float rowW(float u, float v) const {
    const float y1 = sh.sh(u) - sh.d.rs, a = sh.d.rs * PI / 2;
    return v <= 1 ? lerpM(sh.d.y0, y1, v) : v <= 2 ? y1 + a * (v - 1) : lerpM(y1 + a, sh.wTop(u), v - 2);
  }
  At where(float u, float w) const {
    const vec3 p = sh.tub(u, w);
    return {u, sh.L - u, p.x, p.z, w};
  }
  struct Cut {
    float off = 0, depth = .018f;
    bool roll = true, wall = false, in = false, pressed = false;
    int sides = 0;
    float (*bump)(float u, float w) = nullptr;
  };  // off: metres outside the metal; bump: added to it from place to place
  void cut(Pen &k, const Zone &z, const Cut &c, float du = 0, const Cuts *uu = nullptr) {  // draws a zone of the right-hand skin. du: finer columns
    // find the part of the grid the zone covers
    Cuts U, V;
    const Cuts &src = uu ? *uu : skinU;
    int u0 = 1 << 30, u1 = -1, v0 = 1 << 30, v1 = -1;
    for (size_t i = 0; i < src.size(); i++)
      for (size_t j = 0; j < skinV.size(); j++)
        if (z(where(src[i], rowW(src[i], skinV[j]))) > -.012f) {
          u0 = std::min(u0, (int)i);
          u1 = std::max(u1, (int)i);
          v0 = std::min(v0, (int)j);
          v1 = std::max(v1, (int)j);
        }
    if (u1 < 0) return;
    u0 = std::max(0, u0 - 1);
    v0 = std::max(0, v0 - 1);
    u1 = std::min((int)src.size() - 1, u1 + 1);
    v1 = std::min((int)skinV.size() - 1, v1 + 1);
    U.assign(src.begin() + u0, src.begin() + u1 + 1);
    V.assign(skinV.begin() + v0, skinV.begin() + v1 + 1);
    if (du > 0 && hi) U = cuts(U.front(), U.back(), du);
    Pen::Carve q;
    q.depth = hi || c.wall ? c.depth : 0;
    q.roll = c.roll && hi;
    q.wall = c.wall;
    q.pressed = c.pressed;
    q.sides = (v1 == (int)skinV.size() - 1 ? c.sides & 8 : 0) | (v0 == 0 ? c.sides & 4 : 0) | (u0 == 0 ? c.sides & 1 : 0);
    if (c.wall) q.fold = k.m.st;
    k.in = c.in;
    k.carve(
        U, V,
        [&](float u, float v) {
          const float w = rowW(u, v), o_ = c.off + (c.bump ? c.bump(u, w) : 0);
          return o_ != 0 ? sh.skin(u, w, o_) : sh.tub(u, w);
        },
        [&](float u, float v) { return z(where(u, rowW(u, v))); }, q);
    k.in = false;
  }
  // A panel of its own: takes its zone out of the body. Right and left may be the same mesh.
  void panel(Mesh &l, Mesh &r, const Zone &z, Finish f, int sides = 4 | 8) {
    Mesh t;
    Pen k(&t);
    k.m.st = f;
    Cut c;
    c.sides = sides;
    const Zone a = arch(false), b = arch(true);
    const float w = seam;
    cut(k, [=](const At &p) { return std::min(z(p) - w, std::min(-a(p), -b(p))); }, c);
    addMesh(r, t);
    addMesh(l, t, true);
    taken.push_back(z);
    seams.push_back(z);
  }
  void onSkin(Mesh &l, Mesh &r, const Zone &z, Finish f, float off, float depth = 0, float du = 0) {  // something laid on the metal or set into it
    Mesh t;
    Pen k(&t);
    k.m.st = f;
    Cut c;
    c.off = off;
    c.depth = depth;
    c.roll = false;
    cut(k, z, c, du);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  // A ribbon along a closed outline, followed point by point, so that it stays even however narrow it is. f: depth inside the outline at a point of a plane, seen from
  // c as a star; at: the plane bent onto the car, with metres outside the metal. Runs from depth a to depth b, stands off proud of the metal and has flanks.
  static void trace(Pen &k, vec2 c, const std::function<float(vec2)> &f, const std::function<vec3(vec2, float)> &at_, float a, float b, float off, float dep) {
    auto hit = [&](float an, float level) {
      const vec2 e{cosf(an), sinf(an)};
      float lo = 0, hi_ = .02f;
      while (hi_ < 4 && f(c + e * hi_) > level) {
        lo = hi_;
        hi_ *= 1.4f;
      }
      for (int i = 0; i < 18; i++) {
        const float m_ = (lo + hi_) * .5f;
        (f(c + e * m_) > level ? lo : hi_) = m_;
      }
      return c + e * lo;
    };
    std::vector<float> an;
    std::function<void(float, vec2, float, vec2, int)> split = [&](float a0, vec2 p0, float a1, vec2 p1, int d) {
      const float m_ = (a0 + a1) * .5f;
      const vec2 p = hit(m_, a);
      if (d < 7 && (len(p1 - p0) > .045f || len(p - (p0 + p1) * .5f) > .0005f)) {
        split(a0, p0, m_, p, d + 1);
        split(m_, p, a1, p1, d + 1);
      } else
        an.push_back(a1);
    };
    for (int i = 0; i < 10; i++) split(TAU * i / 10, hit(TAU * i / 10, a), TAU * (i + 1) / 10, hit(TAU * (i + 1) / 10, a), 0);
    const uint32_t v0 = (uint32_t)k.m.out->v.size();
    const int n_ = (int)an.size();
    for (float t : an) {
      const vec2 p = hit(t, a), q = hit(t, b);
      const vec3 P[4] = {at_(p, -dep * .3f), at_(p, off), at_(q, off), at_(q, -dep)}, up = norm(at_(p, .01f) - at_(p, 0)), out_ = norm(P[1] - P[2]);
      k.m.vert(P[0], norm(up * .3f + out_), {0, 0});
      k.m.vert(P[1], norm(up + out_ * .5f), {0, 0});
      k.m.vert(P[2], norm(up - out_ * .5f), {0, 0});
      k.m.vert(P[3], norm(up * .3f - out_), {0, 0});
    }
    for (int i = 0; i < n_; i++)
      for (uint32_t j = 0; j < 3; j++) {
        const uint32_t p = v0 + i * 4 + j, q = v0 + (i + 1) % n_ * 4 + j;
        const Vtx *v = k.m.out->v.data();
        const bool fl = dot(cross(v[q].p - v[p].p, v[q + 1].p - v[p].p), v[p].n + v[q + 1].n) < 0;
        if (fl) {
          k.m.tri(p, q + 1, q);
          k.m.tri(p, p + 1, q + 1);
        } else {
          k.m.tri(p, q, q + 1);
          k.m.tri(p, q + 1, p + 1);
        }
      }
  }
  void ribbon(Mesh &l, Mesh &r, const Zone &z, float in_, float out_, Finish f, float off, float dep = 0) {
    vec2 c;
    float best = -1;
    for (float u : cuts(0, sh.L, .012f))
      for (int j = 0; j <= 40; j++) {
        const float w = rowW(u, j / 40.f * 2), d = z(where(u, w));
        if (d > best) {
          best = d;
          c = {u, w};
        }
      }
    if (best <= in_) return;
    Mesh t;
    Pen k(&t);
    k.m.st = f;
    trace(k, c, [&](vec2 p) { return z(where(p.x, p.y)); }, [&](vec2 p, float o_) { return sh.skin(p.x, p.y, o_); }, -out_, in_, off, dep);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  void hole(Mesh &d, const Zone &z, float depth, Finish wall_, Finish floor, bool lined = true) {  // an opening with walls and a dark floor
    taken.push_back(z);
    open.push_back(z);
    Mesh t;
    Pen k(&t);
    k.m.st = wall_;
    Cut c;
    c.wall = true;
    c.depth = depth;
    if (lined) cut(k, z, c);
    k.m.st = floor;
    Cut e;
    e.off = -depth;
    e.depth = 0;
    cut(k, z, e);
    addMesh(d, t);
    addMesh(d, t, true);
  }
  void plateWell(Mesh &d, const Zone &z, float depth);
  void restOfBody(Finish f);
  void well(bool rear);
  // A strip of any section swept round nose, tail or flank: lips, skirts, rub strips. pr: (metres outside the metal, height).
  void sweep(Mesh &l, Mesh &r, bool rear, float u0, float u1, const Pts &pr, Finish f, float fade0 = 0, float fade1 = 0) {
    Mesh t;
    Pen k(&t);
    k.m.st = f;
    Cuts V;
    for (size_t i = 0; i < pr.size(); i++) V.push_back((float)i);
    auto P = [&](float a, float v) {
      const int i = std::max(0, std::min((int)pr.size() - 2, (int)v));
      const vec2 q = pr[i] + (pr[i + 1] - pr[i]) * (v - i);
      const float k0 = fade0 > 0 ? smooth(0, fade0, a - u0) : 1, k1 = fade1 > 0 ? smooth(0, fade1, u1 - a) : 1, u = rear ? sh.L - a : a;
      const vec2 g = sh.at(sh.p, u), n_ = sh.at(sh.n, u);
      const float in_ = sh.ins(u, std::max(sh.d.y0 + .02f, q.y)) - q.x * k0 * k1;
      return vec3{g.x - n_.x * in_, q.y, g.y - n_.y * in_};
    };
    if (hi)
      for (size_t i = 0; i + 1 < pr.size(); i++) k.grid(cuts(u0, u1, .035f), {V[i], V[i + 1] - .0005f}, P);  // each face flat across, with crisp edges
    else
      k.grid(cuts(u0, u1, .2f), V, P);
    if (hi)
      for (int e = 0; e < 2; e++) {  // closed ends
        const float a = e ? u1 : u0;
        if ((e ? fade1 : fade0) > 0 || (u0 <= 0 && !e)) continue;
        const uint32_t b = (uint32_t)t.v.size();
        const vec3 nn = norm(P(a + (e ? .01f : -.01f), 0) - P(a, 0));
        for (float v : V) k.m.vert(P(a, v), nn, {0, 0});
        for (uint32_t i = 1; i + 1 < V.size(); i++) k.m.tri(b, b + i, b + i + 1);
      }
    addMesh(r, t);
    addMesh(l, t, true);
  }
  void sweep(Mesh &d, bool rear, float u0, float u1, const Pts &pr, Finish f, float fade0 = 0, float fade1 = 0) { sweep(d, d, rear, u0, u1, pr, f, fade0, fade1); }

  // Lids. The front one may run down over the nose: then its first part is a zone of the skin.
  void bonnet(float xCorner, float xBase, float bow, const Zone *over, Finish f);
  void deck(float xCorner, float xBase, float bow, const Zone *over, Finish f);

  // Glass and pillars. Doors and windows are outlines in side view; a door is one outline from sill to roof, so frame and skin meet.
  struct Pane2 {
    Pts q;
    float r, seal;
    int door;
    Finish frame;
  };  // seal: width of the black surround; door 0: moves with the door, -1 fixed
  vec2 flat(vec2 p) const {  // which point of the side sheet appears at x, y in side view
    vec2 q{.5f, .5f};
    float best = 1e9f;
    for (int i = 0; i <= 12; i++)
      for (int j = 0; j <= 6; j++) {
        const vec3 g = sh.G(i / 12.f, j / 6.f);
        const float d = len(vec2{g.x, g.y} - p);
        if (d < best) {
          best = d;
          q = {i / 12.f, j / 6.f};
        }
      }
    for (int i = 0; i < 7; i++) {
      const float e = .004f;
      const vec3 g = sh.G(q.x, q.y), a = (sh.G(q.x + e, q.y) - g) * (1 / e), b = (sh.G(q.x, q.y + e) - g) * (1 / e);
      const float D = a.x * b.y - a.y * b.x, x = p.x - g.x, y = p.y - g.y;
      if (fabsf(D) < 1e-6f) break;
      q = {clampf(q.x + (x * b.y - y * b.x) / D, -.05f, 1.05f), clampf(q.y + (y * a.x - x * a.y) / D, 0, 1)};
    }
    return q;
  }
  void greenhouse(const Pts &door, float doorR, const std::vector<Pane2> &win, Finish pillar, Finish frame, Finish roofF, const Pts *black = nullptr) {
    if (!hi) pane = S(lerpM(rgb(0x0c1114), seatF.col, .15f), M_METAL, .07f, 0, .30f);
    const Cuts U = lin(0, 1, hi ? 62 : 12), V = lin(0, 1, hi ? 16 : 4);
    auto sheet = [&](Pen &k, const std::function<float(vec2)> &z, float in_, float depth, bool roll) {
      Pen::Carve c;
      c.depth = hi ? depth : 0;
      c.roll = roll && hi;
      k.carve(
          U, V,
          [&](float s_, float h) {
            vec3 p = sh.G(s_, h);
            p.z -= in_;
            return p;
          },
          [&](float s_, float h) {
            const vec3 p = sh.G(s_, h);
            return z({p.x, p.y});
          },
          c);
    };
    auto D = [=](vec2 p) { return convex(door, p, doorR); };
    auto anyWin = [&](vec2 p) {
      float d = -1e9f;
      for (auto &w : win) d = std::max(d, convex(w.q, p, w.r));
      return d;
    };
    auto dark_ = [&](vec2 p) { return black ? convex(*black, p, .012f) : -1.f; };
    // Inside weatherstrip. The sill and glasshouse have different sample points
    // and an open hairline between them is visible through the opposite window.
    auto sill = [&](Pen &k, bool movable) {
      if (!hi) return;
      k.m.st = rubber;
      k.carve(
          U, {0, 1},
          [&](float s_, float h) {
            vec3 p = sh.G(s_, 0);
            p.y += lerpM(-.012f, .019f, h);
            p.z -= lerpM(.009f, .012f, h);
            return p;
          },
          [&](float s_, float) {
            const vec3 p = sh.G(s_, 0);
            return (movable ? 1.f : -1.f) * D({p.x, p.y});
          },
          {});
    };
    both(o.body, [&](Pen &k) {
      sill(k, false);
      k.m.st = pillar;
      sheet(k, [&](vec2 p) { return std::min(std::min(-D(p) - seam, -anyWin(p)), -dark_(p)); }, 0, .016f, true);
      if (hi) {
        k.m.st = S(0x0b0b0d, M_PLAIN, .9f);
        sheet(k, [&](vec2 p) { return std::min(.020f - fabsf(D(p)), -anyWin(p)); }, .015f, 0, false);
        k.in = true;
        k.m.st = lining;
        sheet(k, [&](vec2 p) { return std::min(-D(p) + .02f, -anyWin(p) - .004f); }, .034f, 0, false);
        k.in = false;
      }
      if (black) {
        k.m.st = S(0x08090a, M_PLAIN, .16f);
        sheet(k, [&](vec2 p) { return std::min(std::min(convex(*black, p, .012f), -D(p) - seam), -anyWin(p)); }, -.0010f, .010f, false);
      }
    });
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) {
      sill(k, true);
      k.m.st = frame;
      sheet(k, [&](vec2 p) { return std::min(std::min(D(p) - seam, -anyWin(p)), -dark_(p)); }, 0, .016f, true);
      if (black) {
        k.m.st = S(0x08090a, M_PLAIN, .16f);
        sheet(k, [&](vec2 p) { return std::min(std::min(convex(*black, p, .012f), D(p) - seam), -anyWin(p)); }, -.0010f, .010f, false);
      }
      if (!hi) return;
      k.in = true;
      k.m.st = S(0x101113, M_PLAIN, .7f);
      sheet(k, [&](vec2 p) { return std::min(D(p) - .01f, -anyWin(p) - .002f); }, .030f, 0, false);
      k.in = false;
    });
    for (auto &w : win) {
      Mesh &L = w.door < 0 ? o.body : o.part[VP_DOOR_FL], &R = w.door < 0 ? o.body : o.part[VP_DOOR_FR];
      auto W = [&](vec2 p) { return convex(w.q, p, w.r); };
      pair(L, R, [&](Pen &k) {
        k.m.st = w.frame;
        if (hi) {
          vec2 mid_{0, 0};
          for (auto &p : w.q) mid_ = mid_ + p * (1.f / w.q.size());
          trace(k, mid_, W, [&](vec2 p, float o_) {
            const vec2 q = flat(p);
            vec3 r = sh.G(q.x, q.y);
            r.z += o_;
            return r;
          }, -.004f, w.seal, .0035f, .012f);
          return;
        }
        sheet(k, [&](vec2 p) { return std::min(W(p) + .004f, w.seal - W(p)); }, -.0035f, .012f, true);  // a rubber section standing just proud of the metal
      });
      Mesh &gl = w.door < 0 ? o.pane[VP_GLASS_L] : o.dpane[0], &gr = w.door < 0 ? o.pane[VP_GLASS_RT] : o.dpane[1];
      pair(gl, gr, [&](Pen &k) {
        k.m.st = pane;
        sheet(k, [&](vec2 p) { return W(p) - w.seal + .003f; }, .004f, 0, false);
      });
    }
    Pen r(&o.body);
    r.m.st = roofF;
    r.hy = 0;
    r.grid(lin(0, 1, n(22)), lin(-1, 1, n(28)), [&](float s_, float b) { return sh.roof(s_, b); });
    if (hi)
      both(o.body, [&](Pen &k) {  // the drip channel: a black strip sunk between roof and sides
        k.m.st = S(0x0b0c0d, M_PLAIN, .45f);
        k.grid(lin(.012f, .988f, 26), {0, 1, 2, 3}, [&](float s_, float v) {
          static const float bb[] = {.955f, .961f, .975f, .981f}, up[] = {.0006f, .0030f, .0030f, .0006f};
          const int i = std::min(2, (int)v);
          vec3 p = sh.roof(s_, lerpM(bb[i], bb[i + 1], v - i));
          p.y += lerpM(up[i], up[i + 1], v - i);
          return p;
        });
      });
  }
  // Windscreen or rear window with the black band printed round the glass, a rubber lip and, at the back, heating wires. r: corners, m: width of the band.
  void bigPane(bool rear, Mesh &d, Mesh &gl, float r, float mSide, float mTop, float mBottom, float h0 = 0, bool wires = false) {
    const float H = len(sh.screen(rear, 0, 1) - sh.screen(rear, 0, h0));
    auto P = [&](float b, float h) { return sh.screen(rear, b, lerpM(h0, 1, h)); };
    auto edge = [&](float b, float h) {  // metres to the nearest edge, with the corners rounded
      const float z = fabsf(P(b, h).z), e = sh.G(rear ? 1 : 0, lerpM(h0, 1, h)).z, q[3] = {(e - z) / mSide, h * H / mBottom, (1 - h) * H / mTop};
      const float R_ = r / std::min(mTop, mBottom);
      float s2 = 0, m0 = 1e9f;
      for (float k : q) {
        m0 = std::min(m0, k);
        if (k < R_ + 1) s2 += (R_ + 1 - k) * (R_ + 1 - k);
      }
      return (s2 > 0 ? R_ + 1 - sqrtf(s2) : m0) * std::min(mTop, mBottom);
    };
    const float m0 = std::min(mTop, mBottom);
    const Cuts U = lin(-1, 1, n(44)), V = lin(0, 1, n(18));
    Pen k(&d);
    k.m.st = S(0x070809, M_PLAIN, .14f);
    Pen::Carve c;
    k.carve(U, V, P, [&](float b, float h) { return m0 - edge(b, h); }, c);
    Pen g(&gl);
    g.m.st = pane;
    g.carve(U, V, P, [&](float b, float h) { return edge(b, h) - m0; }, c);
    if (!hi) return;
    Pen t(&d);  // rubber lip all the way round
    t.m.st = S(0x0a0a0b, M_PLAIN, .6f);
    std::vector<vec3> q;
    for (float b : lin(-.995f, .995f, 24)) q.push_back(P(b, .004f));
    for (float h : lin(.02f, .98f, 12)) q.push_back(P(.995f, h));
    for (float b : lin(.995f, -.995f, 24)) q.push_back(P(b, .996f));
    for (float h : lin(.98f, .02f, 12)) q.push_back(P(-.995f, h));
    for (size_t i = 0; i < q.size(); i++) t.bar(q[i], q[(i + 1) % q.size()], .0045f, .0045f);
    if (!wires) return;
    t.m.st = S(0x3a2418, M_PLAIN, .6f);
    for (int i = 0; i < 11; i++) {
      const float h = lerpM(.20f, .84f, i / 10.f);
      t.grid(lin(-.80f, .80f, 14), {-.0011f, .0011f}, [&](float b, float v) {
        vec3 p = P(b, h + v / H);
        p.x += rear ? .002f : -.002f;
        return p;
      });
    }
    for (float b : {-.81f, .81f})
      t.grid({b - .006f, b + .006f}, lin(.18f, .86f, 6), [&](float a, float h) {
        vec3 p = P(a, h);
        p.x += rear ? .002f : -.002f;
        return p;
      });
  }
  // Door: skin, hinge edge, trimmed card with arm rest, and the outline for the body to leave out.
  void coupeDoor(const Pts &q, float r, Finish card, Finish accent);
  void flapHandle(float x, float y, Finish f, float w = .088f) {  // a pull-out flap in a shallow cup, and the lock
    if (!hi) return;
    const float ry = .026f;
    auto oval = [=](float k) { return flank({{x - w * k, y - ry * k}, {x + w * k, y - ry * k}, {x + w * k, y + ry * k}, {x - w * k, y + ry * k}}, ry * k * .92f); };
    ribbon(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], oval(1), .0025f, .001f, S(0x050506, M_PLAIN, .9f), .0008f);
    onSkin(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], both(shrunk(oval(1), .002f), [=](const At &a) { return y - .004f - a.w; }), S(0x0a0a0b, M_PLAIN, .8f), .001f, 0,
           .008f);
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) {
      k.m.st = f;
      k.grid(lin(-1, 1, 14), {0, 1, 2, 3, 4}, [&](float a, float v) {
        static const float yy[] = {.019f, .012f, 0, -.007f, -.009f}, zz[] = {.0010f, .0060f, .0100f, .0085f, .0010f};
        const int i = std::min(3, (int)v);
        const float t = v - i, e = sqrtf(std::max(0.f, 1 - powf(fabsf(a), 8)));
        return sh.side(x + a * (w - .006f), y + lerpM(yy[i], yy[i + 1], t) * (.35f + .65f * e), lerpM(zz[i], zz[i + 1], t) * e + .0008f);
      });
      const mat4 K = k.m.X;
      k.m.X = on(sh.uOf(x - w - .022f), y);
      k.m.st = chrome;
      k.m.cyl({0, 0, 0}, {0, 0, .003f}, .0095f, .0085f, 12);
      k.m.st = dark;
      k.m.box({0, 0, .0032f}, {.0012f, .005f, .0004f});
      k.m.X = K;
    });
  }
  void fuelDoor(float x0, float x1, float y0, float y1);
  // Mirrors: a smooth shell in two halves on a foot that grows out of the door.
  void mirror(vec3 foot, vec3 c, vec3 h, Finish shell, Finish base);
  // The maker's badge: a rounded frame and the H, on a red field for the hot ones. X: its middle, z outwards; W: full width.
  void emblem(Mesh &d, const mat4 &X, float W, bool red = false) {
    if (!hi) return;
    Pen k(&d);
    k.m.X = X;
    const float a = W * .5f, b = W * .41f, r = W * .11f, e = W * .034f;
    auto rim_ = [&](float t, float in_) {  // round the frame
      const float s_ = fmodf(t + 4, 4.f);
      const int q = (int)s_;
      const float f = s_ - q, w = (q & 1 ? b : a) - r, l = PI / 2 * r, L_ = 2 * w + l;
      const float g = f * L_;
      vec2 p;
      if (g < 2 * w)
        p = {-w + g, (q & 1 ? a : b) - in_};
      else {
        const float an = (g - 2 * w) / r;
        p = {w + sinf(an) * (r - in_), (q & 1 ? a : b) - r + cosf(an) * (r - in_)};
      }
      const float ca = q == 0 ? 1 : q == 2 ? -1 : 0, sa = q == 1 ? -1 : q == 3 ? 1 : 0;
      return vec2{p.x * ca - p.y * sa, p.x * sa + p.y * ca};
    };
    k.m.st = red ? S(0xb8101c, M_PLAIN, .12f) : S(0x15171a, M_PLAIN, .4f);
    const uint32_t c0 = k.m.vert({0, 0, .0012f}, {0, 0, 1}, {0, 0});
    for (int i = 0; i <= 40; i++) {
      const vec2 p = rim_(i * .1f, e);
      k.m.vert({p.x, p.y, .0012f}, {0, 0, 1}, {0, 0});
    }
    if (red)
      for (int i = 0; i < 40; i++) k.m.tri(c0, c0 + 1 + i, c0 + 2 + i);
    k.m.st = S(0xaab0b5, M_PLAIN, .22f);
    const uint32_t v0 = (uint32_t)d.v.size();
    for (int i = 0; i <= 40; i++)
      for (int j = 0; j < 4; j++) {
        static const float in_[] = {0, .18f, .82f, 1}, up[] = {0, 1, 1, 0}, nz[] = {-1, -.5f, .5f, 1};
        const vec2 p = rim_(i * .1f, e * in_[j] * 1.35f), q = rim_(i * .1f, e * 2) - rim_(i * .1f, 0);
        k.m.vert({p.x, p.y, .0004f + .0034f * up[j]}, norm(vec3{q.x / (2 * e) * nz[j], q.y / (2 * e) * nz[j], 1}), {0, 0});
      }
    for (int i = 0; i < 40; i++)
      for (int j = 0; j < 3; j++) {
        const uint32_t q = v0 + i * 4 + j;
        k.m.tri(q, q + 4, q + 5);
        k.m.tri(q, q + 5, q + 1);
      }
    auto slab = [&](vec2 p0, vec2 p1, vec2 p2, vec2 p3) {  // a raised bar with slanting flanks
      const vec2 q[4] = {p0, p1, p2, p3}, m_ = (p0 + p1 + p2 + p3) * .25f;
      vec3 lo[4], up[4];
      for (int i = 0; i < 4; i++) {
        lo[i] = {q[i].x, q[i].y, .0006f};
        const vec2 t = q[i] + (m_ - q[i]) * .12f;
        up[i] = {t.x, t.y, .0044f};
      }
      k.m.quad(up[0], up[1], up[2], up[3]);
      for (int i = 0; i < 4; i++) k.m.quad(lo[i], lo[(i + 1) % 4], up[(i + 1) % 4], up[i]);
    };
    for (float s_ : {-1.f, 1.f}) {
      const vec2 p[4] = {{s_ * W * .235f, -b + e * 1.1f}, {s_ * W * .115f, -b + e * 1.1f}, {s_ * W * .185f, b - e * 1.1f}, {s_ * W * .345f, b - e * 1.1f}};
      if (s_ < 0)
        slab(p[0], p[1], p[2], p[3]);
      else
        slab(p[1], p[0], p[3], p[2]);
    }
    slab({-W * .150f, -W * .075f}, {W * .150f, -W * .075f}, {W * .160f, W * .035f}, {-W * .160f, W * .035f});
  }
  void lettering(Mesh &d, float u, float w, float W, int i, int lr = 1) {  // printed or cast letters
    if (hi) decal(d, u, w, W, W * .21f, i < 8 ? CarSigns::badge[i] : CarSigns::honda[i - 8], lr, 0, {1, 1, 1}, .0022f, 12);
  }
  // Head and tail lamps: a deep housing behind a clear cover that carries on the skin. `parts` see to what is inside.
  void lampCase(Mesh &l, Mesh &r, Mesh &gl, Mesh &gr, const Zone &z, float dep, Finish house, Finish wall_, Finish cover, float du = .012f) {
    taken.push_back(z);
    if (!hi) {
      onSkin(l, r, z, house, 0);
      return;
    }
    open.push_back(z);
    Mesh t;
    Pen k(&t);
    k.m.st = wall_;
    Cut c;
    c.wall = true;
    c.depth = dep;
    cut(k, shrunk(z, .003f), c, du);
    k.m.st = house;
    Cut e;
    e.off = -dep;
    e.depth = 0;
    cut(k, z, e, du);
    ribbon(l, r, z, .0056f, -.0004f, S(0x070708, M_PLAIN, .5f), -.0003f, .012f);
    addMesh(r, t);
    addMesh(l, t, true);
    Mesh q;
    Pen m(&q);
    m.m.st = cover;
    Cut h;
    h.off = .0008f;
    h.depth = 0;
    cut(m, shrunk(z, .0045f), h, du);
    addMesh(gr, q);
    addMesh(gl, q, true);
  }
  void inside(Mesh &l, Mesh &r, const Zone &z, float off, Finish f, float rib = 0, float pitch = .006f) {  // a surface in the depth of a lamp, plain or ribbed
    if (!hi) return onSkin(l, r, z, f, .002f);
    Mesh t;
    Pen k(&t);
    k.m.st = f;
    static thread_local float A, B_;
    A = rib;
    B_ = TAU / pitch;
    Cut c;
    c.off = off;
    c.depth = 0;
    if (rib > 0) c.bump = [](float u, float) { return A * sinf(u * B_); };
    cut(k, z, c, rib > 0 ? pitch * .34f : .012f);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  // Reflector bowl looking along the car, with its bulb. p: middle of the rim.
  void bowl(Pen &k, vec3 p, float r, float dep, vec3 ax = {1, 0, 0}, Finish f = S(0xb0b5b9, M_PLAIN, .34f)) {
    k.m.st = f;
    k.turn(p - ax * dep, ax, {{r * .14f, 0}, {r * .40f, dep * .10f}, {r * .66f, dep * .32f}, {r * .86f, dep * .64f}, {r, dep}}, 28);
    k.turn(p, ax, {{r, 0}, {r * 1.04f, .0020f}, {r * 1.07f, 0}}, 28);
    k.m.st = S(f.col * .16f, M_PLAIN, .6f);
    k.turn(p, ax, {{r * 1.07f, 0}, {r * 1.08f, -.004f}, {r * 1.08f, -dep * .6f}}, 28);
    k.m.st = S(0xb8bcc0, M_METAL, .2f, 0, .9f);
    k.m.cyl(p - ax * dep, p - ax * (dep * .42f), r * .13f, r * .11f, 10);
    k.m.st = S(0xf4f6f8, M_PLAIN, .06f);
    k.m.ball(p - ax * (dep * .36f), {r * .12f, r * .12f, r * .12f}, 10, 6);
  }
  void projector(Pen &k, vec3 p, float r, vec3 ax = {1, 0, 0}, bool ring_ = true) {  // glass eye in a bright bezel
    k.m.st = S(0xb2b8bc, M_METAL, .24f, 0, .92f);
    if (ring_) k.turn(p, ax, {{r * 1.42f, -.022f}, {r * 1.40f, -.004f}, {r * 1.28f, .002f}, {r * 1.10f, -.006f}, {r * 1.04f, -.012f}}, 32);
    k.m.st = S(0x101214, M_PLAIN, .4f);
    k.turn(p, ax, {{r * 1.05f, -.020f}, {r * 1.05f, -.008f}, {r * .98f, -.008f}}, 28);
    k.m.st = S(0x2b3a46, M_METAL, .03f, 0, .55f);
    k.turn(p, ax, {{r, -.010f}, {r * .92f, .000f}, {r * .74f, .0085f}, {r * .50f, .0145f}, {r * .24f, .0175f}, {.0005f, .0185f}}, 28);
    k.m.st = S(0xa8c4dc, M_METAL, .04f, 0, .8f);
    k.turn(p + ax * .0006f, ax, {{r * .90f, .0015f}, {r * .80f, .0062f}}, 28);
  }
  void glowDisc(Mesh &l, Mesh &r, vec3 p, float R_, unsigned col, float e, vec3 ax = {1, 0, 0}) {
    pair(l, r, [&](Pen &k) {
      k.m.st = S(col, M_GLOW, .5f, e);
      k.turn(p, ax, {{R_, 0}, {R_ * .5f, .003f}, {.0001f, .004f}}, 18);
    });
  }
  void glowZone(Mesh &l, Mesh &r, const Zone &z, unsigned col, float e, float off) { onSkin(l, r, z, S(col, M_GLOW, .5f, e), off); }

  // A seat with a shape: cushion and back are one skin drawn over a side view, with raised wings that hold you, a headrest and two rows of stitching.
  struct SeatDef {
    Finish face, wing, back;
    vec3 stitch;
    float w = .245f, wingUp = .060f, rec = .36f, height = .60f;
    bool tomb = false, holes = false, split = true, plain = false;
  };  // tomb: headrest and back in one piece; holes: openings for harness belts; split: a gap and two posts under the headrest; plain: fewer facets, for what stands in every street
  void sculptedSeat(Mesh &d, vec3 hip, const SeatDef &q);
  // Everything in front of the seats: a moulded dashboard with a hood over the dials, a stack of switches, tunnel, lever, pedals, floor, roof lining.
  float underGlass(float x, float z) const {  // height of the windscreen over a point
    for (float h = 0; h < 1; h += .02f) {
      const vec3 p = sh.screen(false, clampf(z / sh.G(0, h).z, -1, 1), h);
      if (p.x <= x) return p.y;
    }
    return 9;
  }
  void cabin(float x1, float x0, float yd, float zw, float yf, Finish f, Finish accent, bool race, bool stick = true) {
    if (!hi) return;
    const vec3 st = s.seat, h = o.helm;
    o.floorY = yf;
    o.roofY = sh.roof(.4f, st.z / sh.d.roofW).y - .04f;
    Pen k(&o.body);
    MB &m = k.m;
    const float xd = h.x + .155f, zs = st.z;
    const Finish top = S(f.col * .72f, M_PLAIN, .88f);
    auto face = [&](float z, float v) {  // v: 0 at the glass, 1 crest, 2 lower edge of the face, 3 knees
      const float a = z / zw, hood = smooth(.21f, .13f, fabsf(z - zs)), mid = smooth(.17f, .11f, fabsf(z)), zp = zs < 0 ? z : -z, far = smooth(.10f, .22f, zp) * smooth(zw, zw - .08f, zp);
      static const vec2 q[] = {{1.00f, -.012f}, {.55f, .000f}, {.20f, .006f}, {.02f, -.004f}, {-.02f, -.030f}, {.00f, -.075f}, {.03f, -.150f}, {.09f, -.215f}, {.22f, -.270f}, {.40f, -.330f}};
      const float t = clampf(v, 0, 9);
      const int i = std::min(8, (int)t);
      auto at_ = [&](int j) { return q[std::max(0, std::min(9, j))]; };
      const float u = t - i;
      const vec2 A = at_(i - 1), B_ = at_(i), C = at_(i + 1), D = at_(i + 2);
      vec2 p = (B_ * 2.f + (C - A) * u + (A * 2.f - B_ * 5.f + C * 4.f - D) * (u * u) + (B_ * 3.f - A - C * 3.f + D) * (u * u * u)) * .5f;
      const float up = smooth(1.2f, 2.6f, v) * smooth(5.2f, 3.9f, v), fc = smooth(3.5f, 5, v) * smooth(8.2f, 7, v);
      p.y += .046f * hood * up;
      p.x -= .10f * hood * up + (.045f * mid + .018f * far) * fc - .035f * a * a * smooth(1, 3, v);
      vec3 r{lerpM(xd, x1 + .04f, p.x), yd + p.y, z};
      r.y = std::min(r.y, underGlass(r.x, z) - .012f);
      return keepIn(r);
    };
    m.st = top;
    k.hy = yd - .4f;
    k.grid(lin(-zw, zw, 40), lin(0, 4.4f, 18), face);
    m.st = f;
    k.grid(lin(-zw, zw, 40), lin(4.4f, 9, 18), face);
    m.st = top;
    k.grid(lin(-.985f, .985f, 16), {0, 1}, [&](float b, float v) {
      const vec3 g = sh.screen(false, b, .02f) - vec3{.012f, .008f, 0};
      return v > 0 ? g : face(clampf(g.z, -zw, zw), 0);
    });
    {
      const bool duty=kind==VK_POLICE||kind==VK_SUV, executive=kind==VK_LIMO;
      unsigned hue=executive||kind==VK_MUSCLE||kind==VK_CAB?0xffba57:duty?0x95c6ff:kind==VK_COMPACT||kind==VK_CIVIC?0xff782e:0x50e1ed;
      const float right=zs<0?1.f:-1.f;
      for(int lane=0;lane<2;lane++){
        float z0=lane?.18f:-.145f,z1=lane?zw*.875f:.145f;
        for(int j=0;j<12;j++){
          auto led=[&](int i,float v){return face(lerpM(z0,z1,i/12.f)*right,v)+vec3{-.005f,.001f,0};};
          m.st=S(0x333d3e,M_METAL,.34f,0,.62f);m.cyl(led(j,4.35f),led(j+1,4.35f),.005f,.005f,5,false);
          m.st=S(hue,M_GLOW,.31f,.145f);m.cyl(led(j,4.43f),led(j+1,4.43f),.003f,.003f,5,false);
        }
      }
      for(int i=0;i<8;i++){
        vec3 a=face((.219f+.035f*i)*right,5.25f)-vec3{.005f,0,0};
        m.st=S(0x171b22,M_PLAIN,.40f);
        m.roundBox(a,{.008f,.009f,.014f},.004f);
        m.st=S(i==2?0xf84017:hue,M_GLOW,.2f,i==2?.2f:.112f);
        m.box(a+vec3{-.008f,.002f,0},{.001f,.002f,.009f});
      }
    }
    // dials in their well
    m.st = S(0x060607, M_PLAIN, .6f);
    const vec3 dn = norm(vec3{-1, .22f, 0});
    const vec3 dc = {h.x + .100f, h.y + .032f, zs};
    m.quad(dc + vec3{.004f, -.060f, -.155f}, dc + vec3{.004f, -.060f, .155f}, dc + vec3{.020f, .052f, .155f}, dc + vec3{.020f, .052f, -.155f});
    flag(m, mTrans(dc) * mQuat(qbasis({0, 0, 1}, norm(vec3{.22f, 1, 0}))), .29f, .082f, CarSigns::dials, .05f);
    for (float z : {-.074f, .074f, 0.f}) {
      m.st = S(0xa9aeb2, M_METAL, .3f, 0, .8f);
      const float r = z == 0 ? .0f : .037f;
      if (r > 0) k.turn(dc + vec3{0, -.002f, z} + dn * .002f, dn, {{r + .002f, 0}, {r + .0015f, .002f}, {r - .001f, 0}}, 28);
    }
    // vents, radio and heater
    auto stack = [&](float z, float y, vec2 sz, Finish q, float out_ = .004f) {
      float v = 5;
      for (int i = 0; i < 12; i++) v += (yd + y - face(z, v).y) * -14;
      const vec3 p = face(z, clampf(v, 4.4f, 8.6f));
      const mat4 X = m.X;
      m.X = X * mTrans(p - vec3{out_, 0, 0}) * mQuat(qaxis({0, 0, 1}, -.16f));
      m.st = q;
      m.roundBox({0, 0, 0}, {.010f, sz.y, sz.x}, .006f);
      m.X = X;
      return p;
    };
    const Finish blk = S(0x0c0d0e, M_PLAIN, .5f);
    for (float z : {-zw + .075f, -.070f, .070f, zw - .075f}) {
      const vec3 p = stack(z, -.060f, {.052f, .024f}, blk);
      m.st = S(0x1f2124, M_PLAIN, .5f);
      for (int i = -2; i <= 2; i++) m.box(p + vec3{-.0155f, i * .0085f, 0}, {.004f, .0012f, .046f});
    }
    const vec3 slot = stack(0, -.128f, {.094f, .030f}, blk, .008f);
    {
      const vec3 p = face(0, 6.2f);
      flag(m, mTrans(vec3{std::min(p.x - .026f, slot.x - .0195f), yd - .128f, 0}) * mQuat(qbasis({0, 0, 1}, norm(vec3{.16f, 1, 0}))), .172f, .050f, CarSigns::radio, .04f);
      m.st = S(0x191b1d, M_PLAIN, .5f);
      for (float z : {-.055f, 0.f, .055f}) {
        const vec3 c{p.x - .012f, yd - .192f, z};
        m.cyl(c, c - vec3{.018f, 0, 0}, .0165f, .0145f, 18);
      }
    }
    m.st = S(f.col * .9f, M_PLAIN, .6f);  // glove box
    stack(zs < 0 ? .42f : -.42f, -.150f, {.16f, .055f}, S(f.col * 1.12f, M_PLAIN, .75f), .001f);
    // column and stalks
    m.st = S(0x141517, M_PLAIN, .7f);
    const vec3 ax = norm(vec3{cosf(o.helmTilt), -sinf(o.helmTilt), 0});
    m.cyl(h + ax * .012f, h + ax * .26f, .040f, .056f, 16);
    for (float q : {-1.f, 1.f}) k.bar(h + ax * .05f + vec3{0, 0, q * .03f}, h + ax * .045f + vec3{0, .012f, q * .150f}, .0075f, .006f);
    // floor, bulkhead, tunnel
    m.st = S(f.col * .55f, M_CLOTH, .95f);
    m.bbox({x0, yf - .02f, -zw}, {x1 - .06f, yf, zw});
    m.st = S(f.col * .45f, M_CLOTH, .95f);
    k.in = true;
    k.grid({0, .5f, 1}, {-zw, zw}, [&](float a, float z) { return vec3{x1 - .10f - .16f * (1 - a) * (1 - a), lerpM(yf, yd - .10f, a), z}; });
    k.in = false;
    m.st = f;
    k.hy = yf;
    k.grid(lin(-.42f, .30f, 14), {0, 1, 2, 3, 4, 5}, [&](float a, float v) {
      static const vec2 q[] = {{-.115f, 0}, {-.108f, .150f}, {-.085f, .185f}, {.085f, .185f}, {.108f, .150f}, {.115f, 0}};
      const int i = std::min(4, (int)v);
      const vec2 p = q[i] + (q[i + 1] - q[i]) * (v - i);
      const float up = 1 + .30f * smooth(-.05f, -.40f, a) + .25f * smooth(.12f, .30f, a);
      return vec3{h.x - .10f + a, yf + p.y * up, p.x};
    });
    m.st = S(f.col * 1.2f, M_PLAIN, .6f);
    m.roundBox({h.x - .47f, yf + .265f, 0}, {.12f, .022f, .078f}, .018f);  // arm rest
    const vec3 g{h.x - .095f, yf + .190f, .010f};
    if (!stick) {  // an automatic: the selector is a lever on the column
      m.st = S(0x1c1e20, M_PLAIN, .5f);
      k.bar(h + ax * .07f + vec3{0, .02f, .03f}, h + ax * .03f + vec3{.01f, .075f, .185f}, .0055f, .005f);
      m.st = S(0x101113, M_PLAIN, .5f);
      m.ball(h + ax * .03f + vec3{.01f, .077f, .190f}, {.012f, .012f, .018f}, 12, 8);
    } else {
    m.st = S(0x101113, M_CLOTH, .8f);
    k.turn(g, {0, 1, 0}, {{.052f, 0}, {.044f, .016f}, {.028f, .044f}, {.012f, .072f}}, 18);
    m.st = chrome;
    m.cyl(g + vec3{0, .06f, 0}, g + vec3{-.012f, .150f, 0}, .0065f, .006f, 10);
    m.st = race ? S(0xb9bec2, M_METAL, .28f, 0, .9f) : S(0x151618, M_PLAIN, .4f);
    m.ball(g + vec3{-.013f, .165f, 0}, {.0215f, .024f, .0215f}, 18, 12);
    }
    m.st = S(0x18191b, M_PLAIN, .6f);
    k.bar(vec3{h.x - .22f, yf + .205f, .058f}, vec3{h.x - .40f, yf + .285f, .058f}, .013f, .013f);
    // pedals
    for (int i = stick ? 0 : 1; i < 3; i++) {
      const float z = zs + (i == 0 ? -.115f : i == 1 ? -.015f : .085f);
      const mat4 X = m.X;
      m.X = X * mTrans({h.x + .30f, yf + (i == 2 ? .085f : .125f), z}) * mQuat(qaxis({0, 0, 1}, .62f));
      m.st = race ? S(0xb0b5b9, M_METAL, .35f, 0, .9f) : S(0x1a1b1d, M_RUBBER, .8f);
      m.roundBox({0, 0, 0}, {.007f, i == 2 ? .070f : .030f, i == 2 ? .024f : .034f}, .006f);
      m.X = X;
      m.st = S(0x202224, M_METAL, .5f, 0, .5f);
      if (i < 2) m.cyl({h.x + .305f, yf + .13f, z}, {h.x + .42f, yf + .34f, z}, .006f, .006f, 6, false);
    }
    // lining, visors, mirror
    m.st = lining;
    k.in = true;
    k.hy = 0;
    if (kind != VK_S2000) k.grid(lin(.02f, .98f, 10), lin(-.95f, .95f, 12), [&](float s_, float b) { return sh.roof(s_, b) - vec3{0, .022f, 0}; });
    k.in = false;
    m.st = S(lining.col * .85f, M_CLOTH, .9f);
    for (float q : {-1.f, 1.f})
      k.grid(lin(-.17f, .17f, 4), {0, .5f, 1}, [&](float z, float a) {
        const float b = (q * .27f + z) / sh.G(0, .93f).z;
        const vec3 v = sh.screen(false, b, .96f - .16f * a);
        return v - vec3{.035f + .050f * (1 - a), .012f, 0};
      });
    const vec3 rv = sh.screen(false, 0, .86f) - vec3{.065f, .020f, 0};
    m.st = S(0x0e0f10, M_PLAIN, .5f);
    m.roundBox(rv, {.014f, .030f, .118f}, .012f);
    m.cyl(rv + vec3{.01f, .02f, 0}, sh.screen(false, 0, .92f), .008f, .008f, 8, false);
    m.st = S(0x6f7d88, M_METAL, .22f, 0, 1);
    m.box(rv - vec3{.0145f, 0, 0}, {.0008f, .024f, .108f});
    m.st = accent;
    for (float z : {-1.f, 1.f}) m.cyl({h.x + .07f, yd - .06f, z * (zw + .03f)}, {h.x + .03f, yd - .06f, z * (zw + .03f)}, .02f, .02f, 12, false);
  }
  void quarterTrim(float x0, float x1, float yl, Finish f);
  void rearBench(Mesh &d, vec3 hip, float w, Finish f, float rec, float H, bool plain = false) {  // two shaped places side by side
    for (float z : {-w * .5f, w * .5f}) {
      SeatDef q;
      q.face = f;
      q.wing = S(f.col * .86f, f.mat, f.rough);
      q.back = S(0x141416, M_PLAIN, .8f);
      q.stitch = f.col * .6f;
      q.w = w * .49f;
      q.wingUp = .022f;
      q.rec = rec;
      q.height = H;
      q.tomb = true;
      q.plain = plain;
      sculptedSeat(d, {hip.x, hip.y, hip.z + z}, q);
    }
  }
  static constexpr float DROP_R = .055f;  // how far the tuned one has been let down
  Finish lining = S(0x4c4b47, M_CLOTH, .95f);
  bool carbon = false;
  void weave(const Zone &front);
  std::function<vec3(float, float)> hoodF_;
  void belts(Mesh &d, vec3 hip, const SeatDef &q, Finish f);
  void wingOn(float x, float y, float hz, float ch, float th, float yd);
  // ---- Hondas ----
  void strands(Mesh &d, bool rear, const Zone &z, float off, const std::vector<std::pair<vec2, vec2>> &ln, float hw, Finish f, float deep = .008f) {
    if (!hi) return;  // slats and mesh: ribs along lines (round the car, height), kept inside a zone
    both(d, [&](Pen &k) {
      k.m.st = f;
      for (auto &l : ln) {
        const int N = 48;
        const vec2 e = norm(l.second - l.first), s_{-e.y * hw, e.x * hw};
        auto in_ = [&](float a) {
          const vec2 q = l.first + (l.second - l.first) * a;
          const vec3 p = rear ? sh.tub(sh.L - q.x, q.y) : sh.tub(q.x, q.y);
          return q.x >= -.001f && z({rear ? sh.L - q.x : q.x, rear ? q.x : sh.L - q.x, p.x, p.z, q.y}) > 0;
        };
        float a0 = -1;
        for (int i = 0; i <= N; i++) {
          const bool now = in_((float)i / N);
          if (now && a0 < 0) a0 = i ? (i - .5f) / N : 0;
          if ((!now || i == N) && a0 >= 0) {
            const float a1 = now ? 1 : (i - .5f) / N, L = len(l.second - l.first) * (a1 - a0);
            k.grid(lin(a0, a1, std::max(1, (int)(L / .05f))), {0, 1, 2}, [&](float a, float v) {
              const vec2 q = l.first + (l.second - l.first) * a + s_ * (v - 1);
              const float o_ = off - (fabsf(v - 1)) * deep;
              return rear ? sh.skin(sh.L - q.x, q.y, o_) : sh.skin(q.x, q.y, o_);
            });
            a0 = -1;
          }
        }
      }
    });
  }
  typedef std::vector<std::pair<vec2, vec2>> Lines;
  static Lines rowsOf(float t0, float t1, float w0, float w1, int n_) {
    Lines l;
    for (int i = 0; i < n_; i++) {
      const float w = lerpM(w0, w1, (i + .5f) / n_);
      l.push_back({{t0, w}, {t1, w}});
    }
    return l;
  }
  static Lines netting(float t1, float w0, float w1, float p) {  // two families of slanting wires
    Lines l;
    const float h = w1 - w0;
    for (float t = -h - p * .5f; t < t1; t += p) {
      l.push_back({{t, w0}, {t + h, w1}});
      l.push_back({{t + h, w0}, {t, w1}});
    }
    return l;
  }
  float drop() const { return kind == VK_PRELUDE_R ? DROP_R : 0; }
  void lower(float y);
  void formedTunerArch(bool rear,float width,float depth,Finish body,Finish metal,bool fasteners);
  // Light guides follow the formed skin. The optical material remains visible with the lamps off.
  void tunerBeam(bool rear, Mesh &base, float a, float b, float y, float y1, float width, int lamp, unsigned col, float lift, float skew = 0) {
    Mesh &right = &base == &o.part[VP_LAMP_L] ? o.part[VP_LAMP_R] : base;
    int index = lamp == LT_HEAD_L || lamp == LT_IND_L ? lamp+1 : lamp;
    const Cuts U = cuts(a,b,hi?.028f:.062f);
    auto draw = [&](Pen &k,int stage) {
      const bool live = stage>0;
      const float level = stage==2?.59f:live?(lamp==LT_TAIL?.33f:.54f):(lamp==LT_TAIL?.095f:.075f);
      k.m.st = S(stage==2 ? 0xff2411 : col, M_GLOW,.16f,level);
      k.grid(U,{-1,1},[&](float t,float v){
        const float h = lerpM(y,y1,(t-a)/(b-a)) + v*width*.5f, u=t + skew*v*.5f;
        return sh.skin(rear ? sh.L-u : u,h,lift+stage*.0023f);
      });
    };
    pair(base,right,[&](Pen &k){draw(k,0);});
    pair(o.lit[lamp],o.lit[index],[&](Pen &k){draw(k,1);});
    if(lamp==LT_TAIL) both(o.lit[LT_BRAKE],[&](Pen &k){draw(k,2);});
  }
  void tunerBlackout(bool rear,Mesh &base,float a,float b,float y,float end,float height,float lift,Finish finish);
  void tunerEye(float t,float w,float radius,unsigned col);
  void tunerVisor(bool carbon);
  void tunerCivic();
  void tunerArcLights();
  void tunerTail(const Zone &z);
  
  void tunerArches(bool rear, float width, float depth, Finish shell, Finish accent, bool studs);
  // Rear bumper vanes and an upswept, die-formed front undertray.
  void tunerSplit(float off, float lip, Finish metal, int count);
  // Tapered louvers over a functional heat collector. Each strip rides with its bonnet.
  void tunerHood(float start,float length,float z,float width,int blades,Finish rim);
  void tunerArcCanopy();
  void tunerTurbines();
  void tunerGlassDeck(float corner,float base,float bow,const Zone *over,Finish paintF);
  void tunerDuck(float x0,float x1,float width,float rise,Finish topF);
  void tunerBlade(bool rear,float to,float h,float rise,float span,Finish f,Finish edge);
  void tunerFinish();
  void prelude(bool hero);

  void side_(const Zone &z, unsigned col = 0xd8690c) {  // a small amber lamp on the front wing, with its light
    onSkin(o.body, o.body, z, S(col, M_PLAIN, .10f), .0045f, .005f, .012f);
    if (hi) ribbon(o.body, o.body, z, .001f, .003f, S(0x050506, M_PLAIN, .9f), .0008f);
    glowZone(o.lit[LT_IND_L], o.lit[LT_IND_R], shrunk(z, .002f), 0xff9a1e, .35f, .0060f);
  }
  void pipe(vec3 p, float r);
  void keyhole(float y);
  void civic();
  void s2000();
  static constexpr float POP = lampAngle;  
  void nsx();

  // ---- one after the other ----
  void coachArch(Pen &k,bool rear);
  // Soft radiused mouldings pulled on the actual skin. Use a short
  // cosine return at the ends instead of cutting through the paint.
  void silkMould(Pen &k,Finish finish,float a,float b,float y,float top,
                 float base,float crown,float radius=0.f,float rake=0.f,float pitch=0.f) {
    float span=b-a, ht=top-y, r=std::min(radius,std::min(span,ht)*.492f);
    k.m.st=finish;
    auto U=lin(0,1,std::max(3,(int)(span/(hi?.042f:.118f))));
    Cuts V=hi?Cuts{0,.035f,.09f,.18f,.3f,.50f,.70f,.82f,.91f,.965f,1}:Cuts{0,.12f,.5f,.88f,1};
    if(ht<.032f)V=hi?Cuts{0,.11f,.39f,.66f,.89f,1}:Cuts{0,.5f,1};
    k.grid(U,V,[&](float u,float v){
      float g=std::max(0.f,r-ht*std::min(v,1-v));
      float side=r-sqrtf(std::max(.0000001f,r*r-g*g));
      float x=lerpM(a+side,b-side,u)+rake*v;
      float w=y+ht*v+pitch*u;
      float q=smooth(0,.026f,span*std::min(u,1-u))*sinf(PI*v);
      return sh.side(x,w)+vec3{0,0,base+crown*q};
    },hi&&ht>.034f?15:0,nullptr,base+.003f);
  }
  void silkExtractor(Pen &k,float x,float y,float width,float height,float rake,Finish accent);
  // Parametric light pockets. t is distance around the flank. Positive z
  // pushes trim proud of the skin, negative z recesses the optic.
  void saloonBand(Pen &k, bool rear, Finish ink, float a, float b, float y, float y1, float z, float z1,
                  float slope=0, float lean=0, int rim=0) {
    k.m.st=ink;
    k.grid(cuts(a,b,hi?.037f:.098f),{0,1},[&](float t,float v){
      float u=t+lean*v, w=lerpM(y,y1,v)+slope*(t-a)/(b-a), dep=-lerpM(z,z1,v);
      return rear?B(u,w,dep):F(u,w,dep);
    },hi?rim:0,nullptr,.014f);
  }
  void saloonFront();
  void saloonTail();
  void saloonCoach();
  void patrolEquipment();

  void crownStreet();

  void regentCoach();
  void bigSedan(Finish bump, Finish frame, bool cage);
  void doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f);
  void cabFace();
  void cabTail();
  void cab();
  void cabInterior();
















  // The roof unit is lofted through radiused stations. Both faces tilt up
  // so the vacant lamp can be read from either the street or the chase cam.
  void cabBeacon(Mesh &mesh, bool farShape);
  void cabIdentity();
  void roofLamp(vec3 p);
  void police();
  void limo();
  void sedan();
  void chipClips();
  void velocityChannels();
  void interceptorShoulders();
  // Coach-built panels for three street chassis. U is distance along the mould, not screen space.
  const Finish graphite=S(0x222729,M_METAL,.273f,0,.62f), obsidian=S(0x0b0e11,M_PLAIN,.29f),
               smoke=S(0x293740,M_METAL,.12f,0,.77f), copper=S(0xc69b69,M_METAL,.26f,0,.82f),
               tracer=S(0xff9823,M_GLOW,.15f,.23f), ice=S(0x98e7ff,M_GLOW,.12f,.29f);
  void pressTrim(Pen &b,Finish f,int end_,float a,float z,float y,float end,float height,float lift,float rake,float depth);
  void band(Pen &b,Finish f,bool rear,float a,float z,float y,float end,float height,float lift,float rake=0.f,float depth=0.f){
    pressTrim(b,f,rear?-1:1,a,z,y,end,height,lift,rake,depth);
  }
  void shoulder(Pen &b,Finish f,float a,float z,float y,float end,float height,float lift,float rake=0,float depth=0){
    pressTrim(b,f,0,a,z,y,end,height,lift,rake,depth);
  }
  void ventLid(float x,float z,float length,float width,int blades);
  void rolledArch(Mesh &,bool rear,float lip,Finish finish,bool bolts){
    formedTunerArch(rear,bolts?.051f:.034f,lip*.55f,bolts?finish:paint,trim,bolts);
  }
  void decals(float cx,float y,float W,float bx,float by,float scale);
  void chipWorks();
  void vectorLights();
  void vectorWorks();
  void vandalLights();
  void vandalWorks();
  void compact();
  void sport();
  void roundTail(float t, float w, float r, bool rev);
  void muscle();
  // Coachbuilding tools shared by the four heavy bodies. Distances are in the local skin coordinates.
  enum HeavyFace { HF_NOSE, HF_TAIL, HF_SIDE };
  const Finish hvSteel = S(0x555d5e,M_METAL,.31f,0,.68f), hvNickel = S(0xbbb7a7,M_METAL,.235f,0,.79f),
               hvShell = S(0x232b30,M_METAL,.32f,0,.46f), hvVoid = S(0x090c10,M_PLAIN,.48f),
               hvGlass = S(0x101622,M_METAL,.121f,0,.32f), hvGold = S(0xe8951a,M_METAL,.34f,0,.33f),
               hvRed = S(0xbc0918,M_PLAIN,.18f,.035f), hvAmber = S(0xea7614,M_PLAIN,.17f,.08f);
  void hvPress(Pen &k, HeavyFace side, Finish mat, float a, float b, float bottom, float top_,
               float off0, float off1, float rake=0, int rim=0) {
    k.m.st=mat;
    const float du = side==HF_SIDE ? (hi?.143f:.34f) : (hi?.045f:.094f);
    k.grid(cuts(a,b,du),cuts(bottom,top_,hi?.07f:.152f),[&](float t,float y) {
      const float v=(y-bottom)/(top_-bottom), u=t+rake*v, off=lerpM(off0,off1,v);
      return side==HF_SIDE ? sh.side(u,y,off) : side==HF_TAIL ? B(u,y,-off) : F(u,y,-off);
    },rim,nullptr,.022f);
  }
  void hvBand(Mesh &dst, HeavyFace side, Finish mat, float a, float b, float y0, float y1, float dx,
              float rake=0, int rim=0) {
    both(dst,[&](Pen &k){hvPress(k,side,mat,a,b,y0,y1,dx,dx,rake,rim);});
  }
  void hvSignal(Mesh &housing, HeavyFace side, int lamp, float a, float b, float y0, float y1,
                float depth=.025f, float rake=0, unsigned colour=0) {
    const bool turn=lamp==LT_IND_L, head=lamp==LT_HEAD_L, reverse=lamp==LT_REV, brake=lamp==LT_BRAKE;
    unsigned tint=colour?colour:turn?0xff9014:head?0xd4f6ff:reverse?0xf0faff:brake?0xff260c:0xff1025;
    const Finish base=turn?hvAmber:head||reverse?S(0x9eaeb1,M_METAL,.154f,.038f,.42f):hvRed;
    hvBand(housing,side,base,a,b,y0,y1,depth,rake);
    if(!hi)return;
    pair(o.lit[lamp],o.lit[turn?LT_IND_R:head?LT_HEAD_R:lamp],[&](Pen &k){
      hvPress(k,side,S(tint,M_GLOW,.16f,brake?.41f:head?.35f:turn?.34f:reverse?.31f:.175f),
              a+.001f,b-.001f,y0+.001f,y1-.001f,depth+.0038f,depth+.0038f,rake);
    });
  }
  // Separate optical buckets, reflector rings and powered centres on the breakable lamp meshes.
  void hvEyes(float t, float y, float gap, int eyes, float r, unsigned lamp);
  // Stamped wheel cladding. An outer step and a folded return follow the actual axle and wheel opening.
  void hvArch(bool rear,float width,float bulge, bool flatTop, bool door=false) {
    float ax=rear?sh.d.axR:sh.d.axF, wy=sh.d.wy_(rear), radius=sh.d.ra_(rear);
    auto point=[&](float angle, float extra, float off){
      const float sn=sinf(angle), cs=cosf(angle), r=radius+.0035f+extra;
      float rr=r;
      if(flatTop)rr+=extra*(1.f/powf(powf(fabsf(sn),5.f)+powf(fabsf(cs),5.f),.2f)-1)*2.55f;
      const float x=ax+cs*rr, y=wy+sn*rr;
      vec3 p=sh.side(x,y);p.z+=off;return p;
    };
    pair(door?o.part[VP_DOOR_FL]:o.body,door?o.part[VP_DOOR_FR]:o.body,[&](Pen &k){
      const Cuts A=lin(0,PI,hi?34:14);
      auto ring=[&](float a,float b,float z0,float z1,Finish f){
        k.m.st=f;
        k.grid(A,{0,1},[&](float theta,float v){return point(theta,width*lerpM(a,b,v),lerpM(z0,z1,v));});
      };
      ring(0,.05f,-.038f,bulge*.75f,rubber);
      ring(.05f,.24f,bulge*.75f,bulge,hvShell);
      ring(.24f,.75f,bulge,bulge*.86f,flatTop?trim:hvShell);
      ring(.75f,1,bulge*.86f,-.005f,flatTop?hvSteel:rubber);
      if(hi && flatTop)for(int j=0;j<7;j++){
        vec3 p=point((j+.5f)*PI/7,width*.49f,bulge);
        k.m.st=hvNickel;
        k.m.cyl(p-vec3{0,0,.009f},p+vec3{0,0,.002f},.0095f,.008f,6);
      }
    });
  }
  void hvTread(float a,float b,float z,float y,float depth);
  void hvRunner(float a,float b,float z,float height,Finish f);
  void kestrel();
  void hvBead(Pen &k, HeavyFace side, Finish mat, float a, float b, float y0, float y1,
              float base,float crown,float radius,float rake=0.f) {
    // Chamfer the moulding in both directions. The edge steps down to the mounting face.
    const float h=y1-y0, length=b-a;
    radius=std::min(radius,std::min(h,length)*.48f);
    const float ry=radius/h;
    const float lip=std::min(.2f*length,std::max(.009f,1.18f*radius));
    auto T=cuts(a+lip,b-lip,side==HF_SIDE?(hi?.134f:.325f):(hi?.038f:.077f));
    T.insert(T.begin(),a);T.push_back(b);
    if(hi){T.insert(T.begin()+1,a+.422f*lip);T.insert(T.end()-1,b-.422f*lip);}
    k.m.st=mat;
    k.grid(T,hi?Cuts{0,ry*.31f,ry,.5f,1-ry,1-ry*.31f,1}:Cuts{0,ry,1-ry,1},[&](float x,float v){
      float top=std::min(v,1-v), xt=std::min(x-a,b-x)/lip;
      float u=sat(1.f-top/ry), bend=radius*(1-sqrtf(std::max(0.f,1.f-u*u)));
      float s=x+bend*(1.f-2.f*(x-a)/length)+rake*v, y=y0+h*v;
      float relief=base+crown*(.7f+.3f*sinf(PI*v))*smooth(0,1,xt)*sqrtf(std::max(0.f,1.f-u*u));
      return side==HF_SIDE?sh.side(s,y,relief):side==HF_NOSE?F(s,y,-relief):B(s,y,-relief);
    },15,nullptr,std::min(base+.006f,.034f));
  }
  void commercialArch(bool rear);
  void relayVan();
  void atlasHD();
  void metrolink();

  // A custom moulding tied to the windshield, including the return from the peak to the weather strip.
  void hvFrame(Pen &k, Finish f, float a, float b, float bottom, float top_,
               float lip0, float lip1, float rake=0.f, int edge=15) {
    k.m.st=f;
    k.grid(cuts(a,b,hi?.093f:.21f),cuts(bottom,top_,hi?.092f:.23f),[&](float t,float h){
      float u=(h-bottom)/(top_-bottom);
      return sh.screen(false,t+rake*u,h)+vec3{lerpM(lip0,lip1,u),0,0};
    },edge,nullptr,.032f);
  }
  void kestrelArmor();

  void relayCrown(Finish mint);
  void atlasGuard();

  void metroGlider(Finish lagoon,Finish teal);
  void suv();
  void van();
  void truck();
  void busSide(float q_, const std::vector<vec2> &gaps);
  void bus();
  void busCabin();
  void extras(Mesh &d);
  // What sets two of a kind apart: signwriting, adverts, stripes. Drawn over the body, one of up to four per vehicle.
  void sheetSign(Mesh &d, float x0, float x1, float h0, float h1, vec4 uv, int lr);
  float scoopY(float x, float z) const { return .075f * smooth(1.05f, 1.25f, x) * sqrtf(std::max(0.f, 1 - powf(fabsf(z / .24f), 4))); }
  void livery(int i);
  void build();
};


} // namespace HAL
