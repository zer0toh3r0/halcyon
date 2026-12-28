#pragma once
#include "vehicles/Vehicle.hpp"
#include "render/Mesh.hpp"
#include "underline/Parts.hpp"
namespace HAL {
struct CarSigns {
  inline static vec4 pack[VK_N-VK_PEBBLE], packFreight[3];
  static void paintPack();
  inline static vec4 streetBadge[3], crewVinyl[3];
  static const int PLATES = 16;
  inline static vec4 plate[PLATES], cabDoor, cabRoof[2], cabMedal, cabAd[3], copDoor, copRear, copRoof, regentMark, crownMark, truck[4], truckRear, van[4], busAd[4], busDest[3],
      busNum, dials, radio, crack, shard, badge[8], honda[8], carbon;
  static std::string serial(Rng &r, const char *f) {
    std::string s;
    for (; *f; f++) s += *f == 'A' ? (char)"ABCDEFGHJKLMNPRSTUVWXYZ"[r.i(23)] : *f == '0' ? (char)('0' + r.i(10)) : *f;
    return s;
  }
  static void paint();
};
// ---- vehicle bodies ----------------------------------------------------------
// A car is cut out of a few smooth master surfaces: a tub (plan outline swept by a height profile), the lid over it (hood and deck)
// and a glasshouse (side sheets, screens, roof). Every panel is a patch of one of them, so neighbours always meet, shut lines are real
// gaps, and the metal has a vertex every 10-15 cm for the soft body to bend.

typedef std::vector<float> Cuts;
typedef std::vector<vec2> Tab;

inline float spl(const Tab &t, float x) {  // smooth lookup in a table sorted by x; never overshoots its points
  int n = (int)t.size();
  if (x <= t[0].x) return t[0].y;
  if (x >= t[n - 1].x) return t[n - 1].y;
  int i = 1;
  while (t[i].x < x) i++;
  auto sl = [&](int k) { return (t[k + 1].y - t[k].y) / (t[k + 1].x - t[k].x); };
  auto tan = [&](int k) {
    if (k == 0) return sl(0);
    if (k == n - 1) return sl(n - 2);
    float a = sl(k - 1), b = sl(k);
    return a * b <= 0 ? 0.f : 2 * a * b / (a + b);
  };
  float h = t[i].x - t[i - 1].x, u = (x - t[i - 1].x) / h, u2 = u * u, u3 = u2 * u;
  return t[i - 1].y * (2 * u3 - 3 * u2 + 1) + tan(i - 1) * h * (u3 - 2 * u2 + u) + t[i].y * (3 * u2 - 2 * u3) + tan(i) * h * (u3 - u2);
}
inline vec2 bez(const vec2 *p, float t) { return p[0] * ((1 - t) * (1 - t)) + p[1] * (2 * t * (1 - t)) + p[2] * (t * t); }
inline Cuts lin(float a, float b, int n) {
  Cuts c;
  for (int i = 0; i <= n; i++) c.push_back(lerpM(a, b, (float)i / n));
  return c;
}
inline Cuts cuts(float a, float b, float step,
                 std::initializer_list<float> ex = {}) {  // evenly spaced from a to b, passing exactly through every extra value inside
  Cuts k{a};
  for (float e : ex)
    if ((e - a) * (e - b) < 0) k.push_back(e);
  k.push_back(b);
  std::sort(k.begin(), k.end());
  if (a > b) std::reverse(k.begin(), k.end());
  Cuts o;
  for (size_t i = 0; i + 1 < k.size(); i++) {
    float d = k[i + 1] - k[i];
    if (fabsf(d) < 1e-4f) continue;
    int n = std::max(1, (int)(fabsf(d) / step + .5f));
    for (int j = 0; j < n; j++) o.push_back(k[i] + d * j / n);
  }
  o.push_back(b);
  return o;
}

struct CarDef {
  Tab plan;                             // half outline (x, z) from the middle of the nose round to the middle of the tail
  Tab sh, ctr;                          // height of the shoulder and of the centre line of hood and deck, along x
  Tab side, nose, tail;                 // how far the skin lies inside the outline at each height
  Tab over;                             // how far the flanks wrap over the top before the lid starts, along x
  float y0, yb, yF, yR, rs, ra, flare;  // underside, top of the rocker, tops of the bumpers, shoulder radius, wheel arch radius, lip of the arch
  float overF, overR;                   // the same at nose and tail
  vec2 A[3], C[3];                      // front and rear edge of the side glass sheet, seen from the side: bottom, control point, top
  float roofUp, crown, roofW, bulge, bowF, bowR, bowT,
      edge;  // arch of the roof along and across, its half width, belly of the side glass, bow of the screens and of the roof edges, rounding of the gutters
  float axF, axR, wy;
  float raF = 0, wyF = 0;  // arch radius and height of the hub in front, where they differ from the back
  float ra_(bool rear) const { return rear || raF <= 0 ? ra : raF; }
  float wy_(bool rear) const { return rear || wyF <= 0 ? wy : wyF; }
  // Only for shells with fine coachwork: heights are then read where the metal really is, not on the outline, and two functions press shapes into it.
  bool fine = false;
  bool even = true;  // the shoulder is settled where the metal is, and lids start out flat across: no crease where they meet nose and tail
  float (*press)(vec2 o, vec2 n, float y) = nullptr;  // how much farther in the flank lies at a point of the outline with normal n, height y
  bool formed=false;
  float (*swell)(float x, float z) = nullptr;         // how much higher hood, deck and wing tops are at x, z
};

struct BodySkin {
  CarDef d;
  static const int N = 704;
  vec2 p[N + 1], n[N + 1], rim[N + 1];
  float ys[N + 1] = {};  // fine shells: the shoulder, settled between its height and how far in it lies there
  float L = 0;
  explicit BodySkin(const CarDef &c) : d(c) {
    const Tab &q = d.plan;
    int m = (int)q.size();
    auto P = [&](int i) { return i < 0 ? vec2{q[-i].x, -q[-i].y} : i >= m ? vec2{q[2 * m - 2 - i].x, -q[2 * m - 2 - i].y} : q[i]; };
    auto T = [&](int i) {
      vec2 a = P(i) - P(i - 1), b = P(i + 1) - P(i);
      float la = len(a), lb = len(b);
      return (a * (lb / la) + b * (la / lb)) * (1 / (la + lb));
    };
    std::vector<vec2> f;
    for (int i = 0; i + 1 < m; i++) {
      vec2 a = P(i), b = P(i + 1);
      float h = len(b - a);
      vec2 ta = T(i) * h, tb = T(i + 1) * h;
      for (int k = 0; k < 56; k++) {
        float u = k / 56.f, u2 = u * u, u3 = u2 * u;
        f.push_back(a * (2 * u3 - 3 * u2 + 1) + ta * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + tb * (u3 - u2));
      }
    }
    f.push_back(P(m - 1));
    std::vector<float> s{0};
    for (size_t i = 1; i < f.size(); i++) s.push_back(s.back() + len(f[i] - f[i - 1]));
    L = s.back();
    size_t j = 1;
    for (int i = 0; i <= N; i++) {
      float u = L * i / N;
      while (j + 1 < f.size() && s[j] < u) j++;
      p[i] = f[j - 1] + (f[j] - f[j - 1]) * sat((u - s[j - 1]) / (s[j] - s[j - 1]));
    }
    for (int i = 0; i <= N; i++) {
      vec2 a = i ? p[i - 1] : vec2{p[1].x, -p[1].y}, b = i < N ? p[i + 1] : vec2{p[N - 1].x, -p[N - 1].y}, t = norm(b - a);
      n[i] = {t.y, -t.x};
    }
    if (d.fine || d.even)
      for (int i = 0; i <= N; i++) {
        float u = L * i / N, y = spl(d.sh, p[i].x);
        for (int k = 0; k < 14; k++) y = lerpM(y, spl(d.sh, p[i].x - n[i].x * (ins(u, y - d.rs) + d.rs)), .6f);
        ys[i] = y;
      }
    for (int i = 0; i <= N; i++) rim[i] = lip(L * i / N, 0);
  }
  vec2 at(const vec2 *a, float u) const {
    if (u < 0 || u > L) {
      vec2 q = at(a, clampf(u < 0 ? -u : 2 * L - u, 0, L));
      return {q.x, -q.y};
    }
    float f = u / L * N;
    int i = std::min(N - 1, (int)f);
    f -= i;
    return a[i] * (1 - f) + a[i + 1] * f;
  }
  float ins(float u, float y) const {
    vec2 o = at(p, u);
    float nx = at(n, u).x, f = smooth(.20f, .92f, nx), r = smooth(.20f, .92f, -nx),
          i = spl(d.side, y) * (1 - f - r) + (f > 0 ? spl(d.nose, y) * f : 0) + (r > 0 ? spl(d.tail, y) * r : 0);
    for (float ax : {d.axF, d.axR}) {
      const float wy = d.wy_(ax == d.axR), e = std::max(0.f, len(vec2{o.x - ax, y - wy}) - d.ra_(ax == d.axR));
      if (e < .2f && f + r < .5f && y > wy - .1f) i -= (d.fine ? i + d.flare : d.flare) * expf(-e * e / .0045f) * smooth(wy - .1f, wy + .05f, y);
    }
    if (d.fine) i += (d.flare + .001f) * (1 - f - r);  // the arches are the widest part of the car, not wider than it: their lips lie on the outline
    if (d.press) i += d.press({o.x, fabsf(o.y)}, {nx, 0}, y);
    if(d.formed && f+r<.5f)for(bool rear:{false,true}){
      float dx=o.x-(rear?d.axR:d.axF),dy=std::max(0.f,y-d.wy_(rear));
      float e=sqrtf(dx*dx+dy*dy)-d.ra_(rear);
      if(e<.144f){
        float w=(1-smooth(.006f,.144f,e))*(1-smooth(.13f,.5f,f+r));
        float plane=at(p,uOf(rear?d.axR:d.axF)).y;
        float fall=.016f*smooth(d.wy_(rear),d.y0,y);
        i=lerpM(i,fabsf(o.y)-plane+.006f+fall+.07f*dx*dx,w);
      }
    }
    return i;
  }
  float sh(float u) const {
    if (!d.fine && !d.even) return spl(d.sh, at(p, u).x);
    float f = clampf(u < 0 ? -u : u > L ? 2 * L - u : u, 0, L) / L * N;
    int i = std::min(N - 1, (int)f);
    return lerpM(ys[i], ys[i + 1], f - i);
  }
  float over(float u) const {
    float nx = at(n, u).x, f = smooth(.3f, .8f, nx), r = smooth(.3f, .8f, -nx);
    return spl(d.over, at(p, u).x) * (1 - f - r) + d.overF * f + d.overR * r;
  }
  float wTop(float u) const { return sh(u) - d.rs + d.rs * PI / 2 + over(u); }  // the end of the skin, in the running coordinate of tub()
  vec2 lip(float u, float k) const {
    vec2 o = at(p, u), m = at(n, u);
    return o - m * (ins(u, sh(u) - d.rs) + d.rs + k);
  }
  float uOf(float x) const {
    int a = 0, b = N;
    while (b - a > 1) {
      int c = (a + b) / 2;
      (p[c].x > x ? a : b) = c;
    }
    return L * (a + sat((p[a].x - x) / std::max(1e-5f, p[a].x - p[b].x))) / N;
  }
  float rimZ(float x) const {
    int a = 0, b = N;
    while (b - a > 1) {
      int c = (a + b) / 2;
      (rim[c].x > x ? a : b) = c;
    }
    return lerpM(rim[a].y, rim[b].y, sat((rim[a].x - x) / std::max(1e-5f, rim[a].x - rim[b].x)));
  }
  float topY(float x, float z) const {
    float b = std::min(1.f, fabsf(z) / std::max(.02f, rimZ(x)));
    float ys = spl(d.sh, x), y = lerpM(spl(d.ctr, x), ys, powf(b, 2.6f));
    if (d.fine || d.even) y = lerpM(ys, y, smooth(0, .16f, std::min(rim[0].x - x, x - rim[N].x)));  // both lids start out flat across, or there would be a beak in the middle
    return d.swell ? y + d.swell(x, fabsf(z)) : y;
  }
  vec3 top(float x, float z) const { return {x, topY(x, z), z}; }
  // The skin. u runs round the outline; w is the height up to the shoulder, then the way over it and inwards along the top. off lifts the point off the metal.
  vec3 tub(float u, float w) const {
    vec2 o = at(p, u), m = at(n, u);
    float ys = sh(u), y1 = ys - d.rs;
    if (w <= y1) {
      vec2 q = o - m * ins(u, w);
      return {q.x, w, q.y};
    }
    float i1 = ins(u, y1), th = (w - y1) / d.rs;
    if (th < PI / 2) {
      vec2 q = o - m * (i1 + d.rs * (1 - cosf(th)));
      return {q.x, y1 + d.rs * sinf(th), q.y};
    }
    vec2 q = o - m * (i1 + d.rs + (w - y1 - d.rs * PI / 2));
    return {q.x, topY(q.x, q.y), q.y};
  }
  vec3 nrm(float u, float w) const {
    const float e = .006f;
    vec3 a = tub(u + e, w) - tub(u - e, w), b = tub(u, w + e) - tub(u, w - e);
    return norm(cross(b, a));
  }
  vec3 skin(float u, float w, float off) const { return tub(u, w) + nrm(u, w) * off; }
  vec3 side(float x, float w, float off = 0) const {
    float u = uOf(x);
    return off ? skin(u, w, off) : tub(u, w);
  }
  // Side sheet of the glasshouse: s from the front to the rear pillar edge, h from belt to gutter.
  float len0(float h) const { return bez(d.A, h).x - bez(d.C, h).x; }
  vec3 G(float s, float h) const {
    vec2 a = bez(d.A, h), c = bez(d.C, h);
    float x = lerpM(a.x, c.x, s), x0 = lerpM(d.A[0].x, d.C[0].x, s), u0 = uOf(x0);
    vec2 b = lip(u0, over(u0));
    float yb = spl(d.sh, x0), yt = lerpM(d.A[2].y, d.C[2].y, s) + d.roofUp * 4 * s * (1 - s),
          k = lerpM((a.y - d.A[0].y) / (d.A[2].y - d.A[0].y), (c.y - d.C[0].y) / (d.C[2].y - d.C[0].y), s), y = lerpM(yb, yt, k),
          z = lerpM(b.y, d.roofW - .03f * (2 * s - 1) * (2 * s - 1), k) + d.bulge * 4 * k * (1 - k);
    float H = d.A[2].y - d.A[0].y, e = std::min(std::min((1 - h) * H, s * len0(h) * .75f), (1 - s) * len0(h) * .75f);
    e = sat(1 - e / d.edge);
    z -= d.edge * .8f * (1 - sqrtf(std::max(0.f, 1 - e * e)));
    return {x, y, z};
  }
  vec3 roof(float s, float b) const {
    vec3 e = G(s, 1);
    float q = 1 - powf(fabsf(b), 2.5f);
    return {e.x + lerpM(d.bowT, -d.bowT, s) * q, e.y + d.crown * q, e.z * b};
  }
  vec3 screen(bool rear, float b, float h) const {  // windshield or rear window
    float s = rear ? 1.f : 0.f;
    vec3 e = G(s, h), e0 = G(s, 0);
    float bow = rear ? -d.bowR : d.bowF, q = 1 - powf(fabsf(b), 2.4f), xb = e0.x + bow * q;
    float k = (e.y - e0.y) / (G(s, 1).y - e0.y);
    return {e.x + lerpM(bow, rear ? -d.bowT : d.bowT, k) * q, e.y + lerpM(topY(xb, b * e0.z) - topY(e0.x, e0.z), d.crown * q, k), e.z * b};
  }
  float sX(float x0, float x1, float h) const {
    vec2 a = bez(d.A, h), c = bez(d.C, h);
    return (a.x - lerpM(x0, x1, h)) / (a.x - c.x);
  }  // a pillar line leaning from x0 at the belt to x1 at the gutter
  float sA(float w, float h) const { return w / len0(h); }
  float sC(float w, float h) const { return 1 - w / len0(h); }
};

// Writes patches of a surface into a mesh, with normals taken from the surface itself so that panels shade as one.
struct Pen {
  MB m;
  float hy = .7f;
  bool in = false;
  explicit Pen(Mesh *o) : m(o) {}
  // f(u, v) over a grid of cuts. rim: edges that turn inwards as a dark flange (1 first u, 2 last u, 4 first v, 8 last v). skip(i, j) leaves holes.
  template <class F>
  void grid(const Cuts &U, const Cuts &V, F f, int rim = 0, const std::function<bool(int, int)> &skip = nullptr, float depth = .022f) {
    int nu = (int)U.size() - 1, nv = (int)V.size() - 1;
    if (nu < 1 || nv < 1) return;
    Mesh &o = *m.out;
    uint32_t b = (uint32_t)o.v.size();
    float eu = std::max(1e-4f, fabsf(U[nu] - U[0]) * .004f) * sgn(U[nu] - U[0]), ev = std::max(1e-4f, fabsf(V[nv] - V[0]) * .004f) * sgn(V[nv] - V[0]);
    std::vector<vec3> P, Nn;
    float vote = 0;
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        vec3 q = f(U[i], V[j]), a = f(U[i] + eu, V[j]) - f(U[i] - eu, V[j]), c = f(U[i], V[j] + ev) - f(U[i], V[j] - ev), n = cross(a, c);
        if (len(n) < 1e-12f) {
          float mu = lerpM(U[i], (U[0] + U[nu]) * .5f, .05f), mv = lerpM(V[j], (V[0] + V[nv]) * .5f, .05f);
          n = cross(f(mu + eu, mv) - f(mu - eu, mv), f(mu, mv + ev) - f(mu, mv - ev));
        }
        n = norm(n);
        P.push_back(q);
        Nn.push_back(n);
        vote += dot(n, q - vec3{q.x * .8f, hy, 0});
      }
    if((m.st.mat==M_CARPAINT||m.st.mat==M_PANE) && nu>=4 && nv>=3){
      auto initial=Nn;
      const int stride=nu+1;
      for(int j=1;j<nv;j++)for(int i=1;i<nu;i++){
        int id=j*stride+i;
        vec3 n=initial[id],sum=n*3.f;
        for(int k:{1,stride}){
          vec3 a=initial[id-k],b=initial[id+k];
          float da=len(P[id]-P[id-k]),db=len(P[id]-P[id+k]);
          float w=smooth(.963f,.995f,std::min(dot(a,n),dot(b,n)));
          if(da+db>.0001f)sum+=(a*db+b*da)*(w/(da+db));
        }
        Nn[id]=norm(sum);
      }
    }
    bool fl = (vote < 0) != in;
    float su = 0;
    for (int j = 0; j <= nv; j++) {
      su = 0;
      for (int i = 0; i <= nu; i++) {
        int k = j * (nu + 1) + i;
        if (i) su += len(P[k] - P[k - 1]);
        m.vert(P[k], fl ? -Nn[k] : Nn[k], {su, P[k].y});
      }
    }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++)
        if (!skip || !skip(i, j)) {
          uint32_t k = b + j * (nu + 1) + i;
          if (fl) {
            m.tri(k, k + nu + 2, k + 1);
            m.tri(k, k + nu + 1, k + nu + 2);
          } else {
            m.tri(k, k + 1, k + nu + 2);
            m.tri(k, k + nu + 2, k + nu + 1);
          }
        }
    if (rim) {
      Finish keep = m.st;
      m.st = S(keep.col * .16f, keep.mat == M_CARPAINT ? M_CARPAINT : M_PLAIN, .8f);
      for (int e = 0; e < 4; e++) {
        if (!(rim >> e & 1)) continue;
        int c = e < 2 ? nv : nu;
        auto id = [&](int k) { return e == 0 ? k * (nu + 1) : e == 1 ? k * (nu + 1) + nu : e == 2 ? k : nv * (nu + 1) + k; };
        uint32_t r = (uint32_t)o.v.size();
        vec3 ctr = P[(nv / 2) * (nu + 1) + nu / 2];
        for (int k = 0; k <= c; k++) {
          vec3 q = P[id(k)], n = fl ? -Nn[id(k)] : Nn[id(k)], w = norm(q - ctr);
          m.vert(q, w, {0, 0});
          m.vert(q - n * depth, w, {0, 0});
        }
        for (int k = 0; k < c; k++) {
          m.tri(r + k * 2, r + k * 2 + 2, r + k * 2 + 3);
          m.tri(r + k * 2, r + k * 2 + 3, r + k * 2 + 1);
        }
      }
      m.st = keep;
    }
  }
  template <class F>
  void patch(int nu, int nv, F f, int rim = 0) {
    grid(lin(0, 1, nu), lin(0, 1, nv), f, rim);
  }
  // A piece of the surface f(u, v) with an outline of any shape: what lies where z(u, v) > 0, z being roughly the distance to the outline in metres. Triangles
  // are clipped exactly along it, so curved shut lines and lamp openings stay smooth whatever the grid. depth: how far the edge is folded in, 0 for a bare
  // edge; roll: the fold starts with a small radius in the colour of the panel, as pressed metal does; sides: borders of the grid that are folded too, as in
  // grid(); wall: only the fold, seen from inside the hole.
  struct Carve {
    float depth = 0;
    bool roll = false, wall = false, pressed = false;
    int sides = 0;
    Finish fold = S(0x050506, M_PLAIN, .95f);
  };
  template <class F, class Z>
  void carve(const Cuts &U, const Cuts &V, F f, Z z, const Carve &c) {
    const int nu = (int)U.size() - 1, nv = (int)V.size() - 1, w = nu + 1;
    if (nu < 1 || nv < 1) return;
    struct Pt {
      vec2 q;
      vec3 p, n;
      float z;
      int id;
    };
    std::vector<Pt> a((size_t)w * (nv + 1));
    float vote = 0;
    auto fill = [&](Pt &t, vec2 q) {
      const float e = .003f;
      t.q = q;
      t.p = f(q.x, q.y);
      t.n = norm(cross(f(q.x + e, q.y) - f(q.x - e, q.y), f(q.x, q.y + e) - f(q.x, q.y - e)));
      t.id = -1;
    };
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        Pt &t = a[j * w + i];
        t.q = {U[i], V[j]};
        t.z = z(U[i], V[j]);
        t.id = -1;
      }
    std::vector<char> use(a.size(), 0);  // the surface is dear: only look where something will be drawn
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        const int k[4] = {j * w + i, j * w + i + 1, j * w + w + i, j * w + w + i + 1};
        bool in_ = false;
        for (int q : k) in_ |= a[q].z > 0;
        if (in_)
          for (int q : k) use[q] = 1;
      }
    for (size_t i = 0; i < a.size(); i++)
      if (use[i]) {
        fill(a[i], a[i].q);
        vote += dot(a[i].n, a[i].p - vec3{a[i].p.x * .8f, hy, 0});
      }
    const float sg = (vote < 0) != in ? -1.f : 1.f;
    std::vector<Pt> cut;
    std::vector<std::array<int, 2>> line;        // pieces of the outline: indices, crossings counted from a.size()
    const int A = (int)a.size();
    auto pt = [&](int i) -> Pt & { return i < A ? a[i] : cut[i - A]; };
    auto put = [&](int i) {
      Pt &t = pt(i);
      if (t.id < 0) t.id = (int)m.vert(t.p, t.n * sg, {t.p.x + t.p.z, t.p.y});
      return (uint32_t)t.id;
    };
    std::vector<int> find((size_t)A * 3, -1);  // right, up and across from every node
    auto cross_ = [&](int i, int j) {
      if (i > j) std::swap(i, j);
      const int d = j - i == 1 ? 0 : j - i == w ? 1 : 2;
      int &at = find[(size_t)i * 3 + d];
      if (at >= 0) return at;
      vec2 p0 = a[i].q, p1 = a[j].q;
      float z0 = a[i].z;
      for (int k = 0; k < 12; k++) {
        const vec2 mi = (p0 + p1) * .5f;
        const float zm = z(mi.x, mi.y);
        if ((zm > 0) == (z0 > 0))
          p0 = mi;
        else
          p1 = mi;
      }
      Pt t;
      fill(t, (p0 + p1) * .5f);
      t.z = 0;
      cut.push_back(t);
      return at = A + (int)cut.size() - 1;
    };
    auto tri3 = [&](int i, int j, int k) {
      int in_[3] = {i, j, k}, o[4], n = 0, x[2], nx = 0;
      for (int e = 0; e < 3; e++) {
        const int p = in_[e], q = in_[(e + 1) % 3];
        const bool pi = a[p].z > 0, qi = a[q].z > 0;
        if (pi) o[n++] = p;
        if (pi != qi) o[n++] = x[nx++] = cross_(p, q);
      }
      if (n < 3) return;
      if (nx == 2) line.push_back({x[0], x[1]});
      if (c.wall) return;
      for (int e = 1; e + 1 < n; e++)
        if (sg > 0)
          m.tri(put(o[0]), put(o[e]), put(o[e + 1]));
        else
          m.tri(put(o[0]), put(o[e + 1]), put(o[e]));
    };
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        const int k = j * w + i;
        if (!(use[k] && use[k + 1] && use[k + w] && use[k + w + 1])) continue;
        tri3(k, k + 1, k + w + 1);
        tri3(k, k + w + 1, k + w);
      }
    if (c.depth <= 0) return;
    auto side = [&](int p, int q) {
      const bool pi = a[p].z > 0, qi = a[q].z > 0;
      if (pi && qi)
        line.push_back({p, q});
      else if (pi != qi)
        line.push_back({pi ? p : q, cross_(p, q)});
    };
    if (c.sides & 3)
      for (int j = 0; j < nv; j++) {
        if (c.sides & 1) side(j * w, j * w + w);
        if (c.sides & 2) side(j * w + nu, j * w + w + nu);
      }
    if (c.sides & 12)
      for (int i = 0; i < nu; i++) {
        if (c.sides & 4) side(i, i + 1);
        if (c.sides & 8) side(nv * w + i, nv * w + i + 1);
      }
    std::vector<vec3> out(A + cut.size(), vec3{0, 0, 0});  // away from the panel, along its surface
    auto inner = [&](vec2 q) {
      const float e = .004f;
      return vec2{z(q.x + e, q.y) - z(q.x - e, q.y), z(q.x, q.y + e) - z(q.x, q.y - e)};
    };
    for (auto &l : line) {
      const Pt &p = pt(l[0]), &q = pt(l[1]);
      const vec3 d = q.p - p.p;
      vec3 o = cross(d, p.n + q.n);
      const vec2 mq = (p.q + q.q) * .5f, g = inner(mq);
      const float e = .004f;
      const vec3 g3 = (f(mq.x + e, mq.y) - f(mq.x - e, mq.y)) * g.x + (f(mq.x, mq.y + e) - f(mq.x, mq.y - e)) * g.y;
      if (l[0] < A && l[1] < A) {  // on the border of the grid the way out is away from its middle
        const vec3 mid = f((U[0] + U[nu]) * .5f, (V[0] + V[nv]) * .5f);
        if (dot(o, p.p - mid) < 0) o = -o;
      } else if (dot(o, g3) > 0)
        o = -o;
      out[l[0]] += o;
      out[l[1]] += o;
    }
    const Finish keep = m.st;
    std::vector<int> r0(out.size(), -1), r1(out.size(), -1);
    const float turn = c.wall ? -1.f : 1.f;
    auto ring = [&](int i, bool deep) {
      int &id = (deep ? r1 : r0)[i];
      if (id >= 0) return (uint32_t)id;
      const Pt &t = pt(i);
      const vec3 n = t.n * sg, o = norm(out[i]);
      if (c.pressed) {
        // A pressed licence recess slopes toward the plate. The radius at
        // the lip meets the bumper, and its foot sits inside the painted floor.
        m.st = keep;
        vec3 lip = t.p - o * .0024f - n * .0022f;
        if (!deep) {
          id = (int)m.vert(t.p, n, {0, 0});
          m.vert(lip, norm(n - o), {0, 0});
        } else {
          id = (int)m.vert(c.roll ? lip : t.p, norm(n * .38f - o), {0, 0});
          m.vert(t.p - o * .009f - n * (c.depth + .001f), norm(n * .55f - o), {0, 0});
        }
      } else if (!deep) {
        m.st = keep;
        id = (int)m.vert(t.p, n, {0, 0});
        m.st.col = keep.col * .55f;
        m.vert(t.p + o * .0012f - n * .0024f, n * .5f + o, {0, 0});
      } else {
        m.st = c.fold;
        const vec3 q = c.roll ? t.p + o * .0012f - n * .0024f : t.p;
        id = (int)m.vert(q, o * turn, {0, 0});
        m.vert(t.p + (c.roll ? o * .0012f : vec3{0, 0, 0}) - n * c.depth, o * turn, {0, 0});
      }
      return (uint32_t)id;
    };
    for (auto &l : line)
      for (int e = c.roll ? 0 : 1; e < 2; e++) {
        const uint32_t p = ring(l[0], e), q = ring(l[1], e);
        m.tri(p, q, q + 1);
        m.tri(p, q + 1, p + 1);
      }
    m.st = keep;
  }
  // Four walls and a floor sunk into a surface; f(u, v, depth) with depth in metres below the skin.
  template <class F>
  void recess(float u0, float u1, float v0, float v1, float dep, F f, int nu = 3, bool floor = true) {
    bool k = in;
    in = !in;
    for (int e = 0; e < 4; e++) {
      bool h = e < 2;
      grid(lin(0, 1, h ? nu : 1), lin(0, 1, 1),
           [&](float a, float t) { return h ? f(lerpM(u0, u1, a), e ? v1 : v0, t * dep) : f(e == 3 ? u1 : u0, lerpM(v0, v1, a), t * dep); });
    }
    in = k;
    if (floor) grid(lin(u0, u1, nu), lin(v0, v1, 1), [&](float u, float v) { return f(u, v, dep); });
  }
  // Turned shape: profile of (radius, distance along the axis).
  void turn(vec3 o, vec3 ax, const Tab &pr, int seg, float a0 = 0, float a1 = TAU) {
    vec3 u = fabsf(ax.y) < .9f ? norm(cross(ax, vec3{0, 1, 0})) : vec3{1, 0, 0}, w = cross(ax, u);
    int n = (int)pr.size();
    uint32_t b = (uint32_t)m.out->v.size();
    for (int j = 0; j < n; j++) {
      vec2 t = pr[std::min(j + 1, n - 1)] - pr[std::max(j - 1, 0)];
      if (len(t) < 1e-6f) t = {0, 1};
      vec2 q = norm(vec2{t.y, -t.x});
      for (int i = 0; i <= seg; i++) {
        float a = lerpM(a0, a1, (float)i / seg);
        vec3 r = u * cosf(a) + w * sinf(a);
        m.vert(o + r * pr[j].x + ax * pr[j].y, r * q.x + ax * q.y, {a * pr[j].x, pr[j].y});
      }
    }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = b + j * (seg + 1) + i;
        m.tri(k, k + 1, k + seg + 2);
        m.tri(k, k + seg + 2, k + seg + 1);
      }
  }
  void turnFlat(vec3 c, vec3 a, vec3 b, int seg = 16) {
    vec3 n = norm(cross(a, b));
    uint32_t k = m.vert(c, n, {0, 0});
    for (int i = 0; i <= seg; i++) {
      float t = TAU * i / seg, x = cosf(t), y = sinf(t);
      m.vert(c + a * (sgn(x) * powf(fabsf(x), .72f)) + b * (sgn(y) * powf(fabsf(y), .72f)), n, {x, y});
    }
    for (int i = 0; i < seg; i++) m.tri(k, k + 1 + i, k + 2 + i);
  }  // flat disc with squarish corners
  void bar(vec3 a, vec3 b, float w, float h, vec3 up = {0, 1, 0}) {
    vec3 d = b - a;
    mat4 k = m.X;
    m.X = k * mTrans((a + b) * .5f) * mQuat(qbasis(d, up));
    m.box({0, 0, 0}, {len(d) * .5f, h, w});
    m.X = k;
  }
};
inline void addMesh(Mesh &o, const Mesh &a, bool mirror = false) {  // append, reflected left to right when asked
  uint32_t b = (uint32_t)o.v.size();
  for (Vtx v : a.v) {
    if (mirror) {
      v.p.z = -v.p.z;
      v.n.z = -v.n.z;
    }
    o.v.push_back(v);
  }
  for (size_t i = 0; i < a.i.size(); i += 3) {
    o.i.push_back(b + a.i[i]);
    o.i.push_back(b + a.i[i + (mirror ? 2 : 1)]);
    o.i.push_back(b + a.i[i + (mirror ? 1 : 2)]);
  }
}

enum CarLit {
  LT_HEAD_L,
  LT_HEAD_R,
  LT_TAIL,
  LT_BRAKE,
  LT_IND_L,
  LT_IND_R,
  LT_REV,
  LT_ROOF,
  LT_RED,
  LT_BLUE,
  LT_N
};                 // meshes that glow, drawn over the lamps while they are on
struct CarModel {  // everything one kind of vehicle is made of, at one level of detail, in body axes
  std::vector<vec4> sweep;
  Mesh body, part[VP_N], pane[VP_N], dpane[4], guts, lit[LT_N], livery[4];
  Mesh club[VP_N+1];  // bolt-on parts mounted to doors, bumpers, lids or the fixed shell
  vec3 pivot[VP_N];
  mat4 plate[2];
  int plateOn[2] = {-1, -1};
  vec3 helm, head{2.4f, .65f, .7f}, tail{-2.5f, .75f, .7f};
  float helmR = .185f, helmTilt = .42f, floorY = .27f, roofY = 1.4f;  // plateOn: the part each plate is screwed to
};
// ---- wheels ----
enum WheelStyle { WS_COVER, WS_POLICE, WS_FIVE, WS_MULTI, WS_AERO, WS_MUSCLE, WS_EXOTIC, WS_SIX, WS_TRUCK, WS_LIMO, WS_BUS, WS_EK9, WS_AP1, WS_NA1, WS_SH, WS_BRONZE, WS_N };
struct VehicleMeshes {  // everything one kind is drawn with, before it goes to the graphics card
  Mesh far;
  CarModel m[2];
  Mesh w[3][3], stop[2];
};

inline constexpr float lampAngle = .50f;
inline constexpr int sweepSteps = 64;
int vehicleSweepRow(int kind);
void wheelLathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg);
void wheelsFor(int kind, std::vector<int> &w);
void makeWheels(int kind, VehicleMeshes &out);
void makeVehicle(int kind, VehicleMeshes &out);
void plateDecal(MB &b, int i);
Mesh makeLotCar(int kind);

} // namespace HAL
