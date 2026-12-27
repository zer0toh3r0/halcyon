#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF) {  // wings, four doors, arches and sills
  wing(o.body, a(.9f), xNose, a, false);
  if(separateCoachQuarter())coachQuarter(xTail,d_);
  else wing(o.body, xTail, d_(.9f), d_, true);
  arches(rockerF);
  door(0, b, a, inner, b(.8f) + .16f, sh.sh(sh.uOf(b(.8f))) - .155f);
  if (d_ != nullptr && c != nullptr) door(1, d_, c, inner, d_(.8f) + .15f, sh.sh(sh.uOf(d_(.8f))) - .150f);
  o.pivot[VP_DOOR_FL] = {a(.6f), .6f, -sh.side(a(.6f), .6f).z + .03f};
  o.pivot[VP_DOOR_FR] = o.pivot[VP_DOOR_FL] * vec3{1, 1, -1};
  o.pivot[VP_DOOR_RL] = {c ? c(.6f) : 0, .6f, -sh.side(c ? c(.6f) : 0, .6f).z + .03f};
  o.pivot[VP_DOOR_RR] = o.pivot[VP_DOOR_RL] * vec3{1, 1, -1};
}

void CarBuild::arches(Finish rockerF) {
  lipAndWell(o.body, false);
  if (sh.d.axR > -8) lipAndWell(o.body, true);
  rocker(o.body, rockerF);
}

void CarBuild::hood(float xCorner, float xBase, float bow) {  // front lid and the cowl behind it
  Pen k(&o.part[VP_HOOD]);
  k.m.st = paint;
  k.hy = 0;
  auto f = lid(false, xCorner, xBase, bow, .004f);
  k.grid(lidCuts(std::max(n(8), (int)((xCorner - xBase) / step))), acrossCuts(n(20)), f, hi ? 15 : 0);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.05f, .95f, 8), lin(-.80f, .80f, 12), [&](float a, float b) {
      vec3 p = f(a, b);
      p.y -= .034f;
      return p;
    });
  }
  o.pivot[VP_HOOD] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  Pen c(&o.body);
  c.hy = 0;
  c.m.st = S(0x101112, M_PLAIN, .8f);
  float zc = lidZ(xBase);
  c.grid({0, .5f, 1}, lin(-1, 1, n(10)), [&](float a, float b) {
    float q_ = 1 - powf(fabsf(b), 2.4f), x0 = xBase + bow * q_, x1 = sh.screen(false, b, 0).x + .012f;
    vec3 p = sh.top(lerpM(x0, x1, a), b * zc);
    p.y -= .012f * sinf(a * PI);
    return p;
  });
}

void CarBuild::trunk(float xCorner, float xBase, float bow, float faceT, float faceY) {  // boot lid with its rear face
  const CarDef &c = sh.d;
  Pen k(&o.part[VP_TRUNK]);
  k.m.st = paint;
  k.hy = 0;
  auto f = lid(true, xCorner, xBase, -bow, .004f);
  k.grid(lidCuts(n(8)), acrossCuts(n(20)), f, hi ? 14 : 0);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.05f, .97f, 6), lin(-.92f, .92f, 10), [&](float a, float b) {
      vec3 p = f(a, b);
      p.y -= .024f;
      return p;
    });
  }
  o.pivot[VP_TRUNK] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  if (faceT > 0)
    both(o.part[VP_TRUNK], [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, faceT, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
            float w = v < .85f ? lerpM(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f);
            return sh.tub(u, w);
          },
          2 | 4);
    });
  Pen b(&o.body);
  b.hy = 0;
  b.m.st = paint;
  float zd = lidZ(xBase);
  b.grid({0, 1}, lin(-1, 1, n(10)), [&](float a, float t) {
    float q_ = 1 - powf(fabsf(t), 2.4f), x0 = xBase - bow * q_, x1 = sh.screen(true, t, 0).x;
    return sh.top(lerpM(x0, x1, a), t * lerpM(zd, sh.G(1, 0).z, a));
  });
}

void CarBuild::seats(std::initializer_list<vec3> rows, float w) {
  if (hi)
    for (auto &r : rows) {
      if (r.x == s.seat.x)
        for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {r.x, r.y, z}, .235f, seatF);
      else
        bench(o.body, {r.x, r.y, 0}, w, seatF);
    }
}

void CarBuild::shelf(float x0, float y, float w) {
  if (!hi) return;
  Pen k(&o.body);
  k.m.st = S(seatF.col * .6f, M_CLOTH, .95f);
  k.grid({0, 1}, lin(-1, 1, 4), [&](float a, float b) {
    vec3 r = sh.screen(true, b * .95f, .02f);
    return vec3{lerpM(x0, r.x + .02f, a), y, b * w};
  });
  k.m.bbox({x0 - .04f, .27f, -w}, {x0, y, w});
}

void CarBuild::badge(Mesh &d, float u, float w, float W, int i) {
  if (hi) {
    decal(d, u, w, W, W * .21f, CarSigns::badge[i]);
  }
}

void CarBuild::skinGrid(float noseX, float tailX) {  // columns and rows, close together where there are lamps. noseX, tailX: how far round the corners that goes
  const float a = sh.uOf(noseX), b = sh.uOf(tailX), k = hi ? 1.f : 5.f;
  skinU.clear();
  for (float u = 0; u < sh.L - .004f;) {
    skinU.push_back(u);
    float st = u < a || u > b ? .021f : .052f;
    const float x = sh.at(sh.p, u).x;
    for (float ax : {sh.d.axF, sh.d.axR})
      if (fabsf(fabsf(x - ax) - sh.d.ra_(ax == sh.d.axR)) < .06f) st = std::min(st, .024f);
    u += st * k;
  }
  skinU.push_back(sh.L);
  skinV = lin(0, 1, hi ? 27 : 6);
  for (float v : lin(1, 2, hi ? 5 : 2))
    if (v > 1) skinV.push_back(v);
  for (float v : lin(2, 3, hi ? 3 : 1))
    if (v > 2) skinV.push_back(v);
}

void CarBuild::plateWell(Mesh &d, const Zone &z, float depth) {
  taken.push_back(z);
  open.push_back(shrunk(z, -.006f));  // keep the dark shut-line backing outside the well
  Mesh t;
  Pen k(&t);
  k.m.st = paint;
  Cut rim;
  rim.wall = rim.pressed = true;
  rim.depth = depth;
  cut(k, shrunk(z, -seam), rim);
  Cut base;
  base.off = -depth;
  base.depth = 0;
  cut(k, z, base);
  addMesh(d, t);
  addMesh(d, t, true);
}

void CarBuild::restOfBody(Finish f) {  // the metal nobody has claimed, and the dark ledges behind the gaps
  const std::vector<Zone> q = taken, g = seams, h = open;
  const float w = seam;
  const Zone wheels[2] = {arch(false), arch(true)};
  Mesh t;
  Pen k(&t);
  k.m.st = f;
  Cut c;
  c.sides = 4 | 8;
  cut(
      k,
      [=](const At &a) {
        float d = std::min(-wheels[0](a), -wheels[1](a));
        for (auto &z : q) d = std::min(d, -z(a) - w);
        return d;
      },
      c);
  if (hi) {
    k.m.st = S(0x0c0c0e, M_PLAIN, .9f);
    Cut e;
    e.off = -.0165f;
    e.depth = 0;
    cut(
        k,
        [=](const At &a) {
          float d = 1;
          for (auto &z : g) d = std::min(d, fabsf(z(a)));
          d = .020f - d;
          for (auto &z : h) d = std::min(d, -z(a));
          return std::min(d, std::min(-wheels[0](a), -wheels[1](a)));
        },
        e);
  }
  addMesh(o.body, t);
  addMesh(o.body, t, true);
  well(false);
  well(true);
}

void CarBuild::well(bool rear) {  // rolled edge of the arch, and a liner without a chink in it
  const CarDef &c = sh.d;
  const float ra = c.ra_(rear), wy = c.wy_(rear);
  const float ax = rear ? c.axR : c.axF, zi = axleOf(kind, rear).track - s.wheelW * .5f - .13f, a0 = asinf(clampf((c.y0 - wy) / ra, -.7f, .6f));
  both(o.body, [&](Pen &k) {
    auto P = [&](float a, float t) {
      const float r = ra + .0010f * sinf(sat(t / .012f) * PI) - .001f;
      vec3 p = sh.side(ax + cosf(a) * ra, std::max(c.y0, wy + sinf(a) * ra));
      p.x = ax + cosf(a) * r;
      p.y = wy + sinf(a) * r;
      p.z -= t;
      return p;
    };
    const Cuts U = lin(a0, PI - a0, n(44));
    k.in = true;
    if (hi) {
      k.m.st = paint;
      k.grid(U, {0, .003f, .008f, .016f}, P);
    }
    k.m.st = dark;
    k.grid(U, {0, 1}, [&](float a, float t) {
      const vec3 p = P(a, .015f);
      const float r = ra + .020f * t;
      return vec3{ax + cosf(a) * r, wy + sinf(a) * r, lerpM(p.z, zi, t)};
    });
    k.grid(U, {0, 1}, [&](float a, float t) {
      const float r = (ra + .021f) * (1 - t);
      return vec3{ax + cosf(a) * r, lerpM(wy + sinf(a) * r, c.y0, t * .5f), zi};
    });
  });
}

void CarBuild::bonnet(float xCorner, float xBase, float bow, const Zone *over, Finish f) {
  if (over) panel(o.part[VP_HOOD], o.part[VP_HOOD], *over, f, 0);
  Pen k(&o.part[VP_HOOD]);
  k.m.st = f;
  k.hy = 0;
  auto s_ = lid(false, xCorner, xBase, bow, .0038f, over ? 0.f : .0038f);
  hoodF_ = s_;
  k.grid(lin(0, 1, n(26)), lin(-1, 1, n(34)), s_, hi ? over ? 14 : 15 : 0, nullptr, .018f);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.06f, .95f, 8), lin(-.86f, .86f, 12), [&](float a, float b) { return s_(a, b) - vec3{0, .030f, 0}; });
  }
  o.pivot[VP_HOOD] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  Pen c(&o.body);  // the grille under the windscreen
  c.hy = 0;
  c.m.st = S(0x0d0e0f, M_PLAIN, .7f);
  const float zc = lidZ(xBase);
  auto cowl = [&](float a, float b) {
    const float q_ = 1 - powf(fabsf(b), 2.4f), x0 = xBase + bow * q_, x1 = sh.screen(false, b, 0).x + .012f;
    vec3 p = sh.top(lerpM(x0, x1, a), b * zc);
    p.y -= .016f * sinf(a * PI);
    return p;
  };
  c.grid(lin(0, 1, hi ? 4 : 1), lin(-1, 1, n(20)), cowl);
  if (hi) {
    c.m.st = S(0x1d1f21, M_PLAIN, .6f);
    for (int i = -16; i <= 16; i++) {
      const vec3 a = cowl(.2f, i * .05f), b = cowl(.75f, i * .05f);
      c.bar(a, b, .003f, .004f);
    }
  }
}

void CarBuild::deck(float xCorner, float xBase, float bow, const Zone *over, Finish f) {
  if (over) panel(o.part[VP_TRUNK], o.part[VP_TRUNK], *over, f, 0);
  Pen k(&o.part[VP_TRUNK]);
  k.m.st = f;
  k.hy = 0;
  auto s_ = lid(true, xCorner, xBase, -bow, .0038f, over ? 0.f : .0038f);
  k.grid(lin(0, 1, n(14)), lin(-1, 1, n(30)), s_, hi ? over ? 14 : 15 : 0, nullptr, .018f);
  if (hi) {
    k.in = true;
    k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
    k.grid(lin(.05f, .95f, 6), lin(-.90f, .90f, 10), [&](float a, float b) { return s_(a, b) - vec3{0, .026f, 0}; });
  }
  o.pivot[VP_TRUNK] = {xBase, sh.topY(xBase, 0) - .02f, 0};
  Pen b(&o.body);
  b.hy = 0;
  b.m.st = paint;
  const float zd = lidZ(xBase);
  b.grid(lin(0, 1, n(4)), lin(-1, 1, n(24)), [&](float a, float t) {
    const float q_ = 1 - powf(fabsf(t), 2.4f), x0 = xBase - bow * q_, x1 = sh.screen(true, t, 0).x;
    return sh.top(lerpM(x0, x1, a), t * lerpM(zd, sh.G(1, 0).z, a));
  }, hi ? 1 : 0);
}

void CarBuild::coupeDoor(const Pts &q, float r, Finish card, Finish accent) {
  const Zone z = flank(q, r);
  panel(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], z, paint);
  float x0 = 1e9f, x1 = -1e9f;
  for (auto &p : q)
    if (p.y < .9f) {
      x0 = std::min(x0, p.x);
      x1 = std::max(x1, p.x);
    }
  o.pivot[VP_DOOR_FL] = {x1 - .01f, .55f, -sh.side(x1, .55f).z + .02f};
  o.pivot[VP_DOOR_FR] = o.pivot[VP_DOOR_FL] * vec3{1, 1, -1};
  if (!hi) return;
  pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) {
    Cut c;
    c.in = true;
    c.depth = 0;
    c.off = -.058f;
    k.m.st = card;
    cut(k, shrunk(z, .02f), c);
    c.off = -.062f;
    k.m.st = accent;
    const float ys_ = sh.sh(sh.uOf(lerpM(x0, x1, .5f)));
    cut(k, both(shrunk(z, .06f), [=](const At &a) { return .055f - fabsf(a.w - ys_ + .20f - .03f * (a.x - x0)); }), c);
    const vec3 p = sh.side(lerpM(x0, x1, .42f), ys_ - .27f);
    k.m.st = card;
    k.m.roundBox(p - vec3{0, 0, .085f}, {(x1 - x0) * .26f, .026f, .034f}, .02f);
    k.m.st = S(0x9a9fa4, M_METAL, .3f, 0, .8f);
    k.m.roundBox(sh.side(lerpM(x0, x1, .78f), ys_ - .15f) - vec3{0, 0, .072f}, {.045f, .012f, .007f}, .005f);
    k.m.st = S(0x0d0d0e, M_PLAIN, .8f);
    k.m.cyl(sh.side(lerpM(x0, x1, .80f), .36f) - vec3{0, 0, .060f}, sh.side(lerpM(x0, x1, .80f), .36f) - vec3{0, 0, .066f}, .075f, .07f, 18);
  });
}

void CarBuild::fuelDoor(float x0, float x1, float y0, float y1) {  // on the left only
  if (!hi) return;
  const Zone z = flank({{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, .024f);
  Mesh none;
  ribbon(o.body, none, z, .0022f, .0008f, S(0x060607, M_CARPAINT, .8f), .0006f);
}

void CarBuild::mirror(vec3 foot, vec3 c, vec3 h, Finish shell, Finish base) {
  pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) {
    if (!hi) {
      k.m.st = shell;
      k.m.ball(c, h * vec3{1.0f, .95f, .98f}, 8, 5);
      return;
    }
    auto sup = [](float a, float p) { return sgn(a) * powf(fabsf(a), p); };
    auto at_ = [&](float a, float v) {  // v 0 at the glass, 1 at the blunt front
      const float th = v * PI / 2, r = powf(cosf(th), .62f), y = sup(sinf(a), .72f), z = sup(cosf(a), .72f);
      return c + vec3{-h.x + 2 * h.x * powf(sinf(th), 1.25f) - .16f * h.z * r * z, h.y * r * y, h.z * r * z};
    };
    k.m.st = shell;
    k.hy = c.y;
    const Mesh &out_ = *k.m.out;
    const size_t v0 = out_.v.size();
    k.grid(lin(0, TAU, 32), lin(0, .995f, 10), [&](float a, float v) { return at_(a, v); });
    for (size_t i = v0; i < k.m.out->v.size(); i++) {  // a closed shape: outwards is away from its middle
      Vtx &q = k.m.out->v[i];
      if (dot(q.n, q.p - c) < 0) q.n = -q.n;
    }
    k.m.st = S(0x0c0d0e, M_PLAIN, .6f);
    const uint32_t m0 = k.m.vert(c - vec3{h.x * .90f, 0, 0}, {-1, 0, 0}, {0, 0});
    for (int i = 0; i <= 32; i++) k.m.vert(lerpM(at_(TAU * i / 32, 0), c - vec3{h.x, 0, 0}, .02f), {-1, 0, 0}, {0, 0});
    for (int i = 0; i < 32; i++) k.m.tri(m0, m0 + 1 + i, m0 + 2 + i);
    k.m.st = S(0x46525c, M_PLAIN, .22f);
    const uint32_t m1 = k.m.vert(c - vec3{h.x * .93f, 0, 0}, {-1, .02f, -.12f}, {0, 0});
    for (int i = 0; i <= 32; i++) k.m.vert(lerpM(at_(TAU * i / 32, 0), c - vec3{h.x, 0, 0}, .09f) - vec3{.002f, 0, 0}, {-1, .02f, -.12f}, {0, 0});
    for (int i = 0; i < 32; i++) k.m.tri(m1, m1 + 1 + i, m1 + 2 + i);
    k.m.st = base;
    const vec3 e = c - vec3{h.x * .1f, h.y * .72f, h.z * .55f};
    Ring r[] = {{foot + vec3{0, 0, -.012f}, {.062f, 0, 0}, {0, .030f, 0}, base.col, base.mat, base.rough},
                {lerpM(foot, e, .35f), {.045f, 0, 0}, {0, .018f, .006f}, base.col, base.mat, base.rough},
                {lerpM(foot, e, .75f), {.036f, 0, 0}, {0, .014f, .008f}, base.col, base.mat, base.rough},
                {e + vec3{0, .012f, .02f}, {.034f, 0, 0}, {0, .012f, .012f}, base.col, base.mat, base.rough}};
    k.m.loft(r, 4, 14, true, .85f);
  });
}

void CarBuild::sculptedSeat(Mesh &d, vec3 hip, const SeatDef &q) {
  Pen k(&d);
  MB &m = k.m;
  const float c = cosf(q.rec), s_ = sinf(q.rec);
  const vec3 root{hip.x - .165f, hip.y - .115f, hip.z};  // where cushion and back meet
  const float fl = sh.d.y0 + .030f;                      // floor: nothing hangs below it
  auto back_ = [&](float a) { return root + vec3{-s_ * a, c * a, 0}; };
  struct K {
    vec3 p;
    float w, up;
  };
  std::vector<K> r;
  const float H = q.height;
  auto cush = [&](float x, float y, float w, float up) { r.push_back({{hip.x + x, hip.y + y, hip.z}, w, up}); };
  cush(.335f, -.235f, q.w * .84f, 0);
  cush(.375f, -.185f, q.w * .90f, .004f);
  cush(.365f, -.125f, q.w * .95f, .012f);
  cush(.300f, -.098f, q.w, .026f);
  cush(.180f, -.105f, q.w * 1.02f, .038f);
  cush(.040f, -.122f, q.w * 1.02f, .042f);
  cush(-.080f, -.130f, q.w, .036f);
  r.push_back({back_(.030f) + vec3{.030f, -.004f, 0}, q.w * .97f, .034f});
  r.push_back({back_(.095f) + vec3{.034f, 0, 0}, q.w * 1.00f, q.wingUp * .72f});
  const float kh = q.tomb ? std::min(1.f, (H - .045f) / .530f) : 1.f;  // a short back keeps its shoulders under its headrest
  r.push_back({back_(.200f * kh) + vec3{.040f, 0, 0}, q.w * 1.06f, q.wingUp});
  r.push_back({back_(.330f * kh) + vec3{.036f, 0, 0}, q.w * 1.08f, q.wingUp * .92f});
  r.push_back({back_(.440f * kh) + vec3{.026f, 0, 0}, q.w * 1.03f, q.wingUp * .55f});
  r.push_back({back_(.530f * kh) + vec3{.020f, 0, 0}, q.w * .88f, q.wingUp * .28f});
  if (q.tomb) {
    r.push_back({back_(H) + vec3{.022f, 0, 0}, q.w * .66f, .012f});
    r.push_back({back_(H + .080f) + vec3{.028f, 0, 0}, q.w * .56f, .012f});
    r.push_back({back_(H + .155f) + vec3{.022f, 0, 0}, q.w * .52f, .008f});
    r.push_back({back_(H + .195f) + vec3{-.012f, 0, 0}, q.w * .46f, 0});
    r.push_back({back_(H + .185f) + vec3{-.052f, 0, 0}, q.w * .42f, 0});
  } else {
    r.push_back({back_(.575f) + vec3{.002f, 0, 0}, q.w * .76f, 0});
    r.push_back({back_(.585f) + vec3{-.035f, 0, 0}, q.w * .70f, 0});
    r.push_back({back_(.560f) + vec3{-.066f, 0, 0}, q.w * .74f, 0});
  }
  const int n_ = (int)r.size();
  auto key = [&](float v, float &w, float &up) {
    const int i = std::max(0, std::min(n_ - 2, (int)v));
    const float t = v - i;
    const K &a = r[std::max(0, i - 1)], &b = r[i], &e = r[i + 1], &f = r[std::min(n_ - 1, i + 2)];
    auto cr = [&](auto x0, auto x1, auto x2, auto x3) {
      return (x1 * 2.f + (x2 - x0) * t + (x0 * 2.f - x1 * 5.f + x2 * 4.f - x3) * (t * t) + (x1 * 3.f - x0 - x2 * 3.f + x3) * (t * t * t)) * .5f;
    };
    w = cr(a.w, b.w, e.w, f.w);
    up = cr(a.up, b.up, e.up, f.up);
    return cr(a.p, b.p, e.p, f.p);
  };
  auto surf = [&](float b, float v) {
    float w, up, w1, u1;
    vec3 p = key(v, w, up);
    p.y = std::max(p.y, fl + .012f);
    const vec3 t = key(std::min(v + .06f, n_ - 1.001f), w1, u1) - key(std::max(v - .06f, 0.f), w1, u1), n = norm(vec3{t.y, -t.x, 0});
    const float a = fabsf(b), lift = up * (smooth(.44f, .80f, a) - 1.35f * smooth(.84f, 1.0f, a)) - .060f * powf(smooth(.80f, 1.0f, a), 2) - .010f * (1 - a * a) * (up > .02f);
    return p + n * lift + vec3{0, 0, b * w};
  };
  const std::vector<std::pair<float, float>> bands = {{-1, -.50f}, {-.50f, .50f}, {.50f, 1}};
  const float vEnd = n_ - 1.001f;
  for (size_t e = 0; e < bands.size(); e++) {
    m.st = e == 1 ? q.face : q.wing;
    k.hy = hip.y - .4f;
    const size_t v0 = d.v.size();
    k.grid(lin(bands[e].first, bands[e].second, q.plain ? 5 : e == 1 ? 8 : 9), lin(0, vEnd, n_ * (q.plain ? 2 : 3)), surf);
    for (size_t i = v0; i < d.v.size(); i++) {  // the padded side looks up and forward
      Vtx &a = d.v[i];
      if (dot(a.n, a.p - (hip + vec3{-.05f, -.30f, 0})) < 0 && fabsf(a.p.z - hip.z) < q.w * .8f) a.n = -a.n;
    }
  }
  m.st = q.back;  // hard shell behind and below
  k.grid(lin(-1, 1, 8), lin(7, vEnd, 14), [&](float b, float v) {
    float w, up;
    const vec3 p = key(v, w, up);
    const float t = 1 - b * b * b * b, in = 1 - smooth(vEnd - 3.2f, vEnd - .4f, v);  // it closes under the roll at the top
    return p + vec3{-c * (.070f + .035f * t) * in, -s_ * .05f * in, b * w * .97f};
  });
  const float ub = std::max(hip.y - .265f, fl), ut = std::max(hip.y - .165f, ub + .03f);
  m.roundBox({hip.x + .14f, (ub + ut) * .5f, hip.z}, {.20f, (ut - ub) * .5f, q.w * .80f}, .014f);
  m.st = S(q.stitch, M_CLOTH, .7f);  // seams
  for (float b : {-.50f, .50f})
    k.grid({b - .007f, b + .007f}, lin(1.4f, std::min(vEnd, 11.4f), q.plain ? 20 : 34), [&](float a, float v) {
      const vec3 p = surf(a, v), n = norm(cross(surf(a + .02f, v) - surf(a - .02f, v), surf(a, v + .05f) - surf(a, v - .05f)));
      return p + (n.x + n.y > 0 ? n : -n) * .0016f;
    });
  for (float v : {4.6f, 8.8f, 10.4f})
    k.grid(lin(-.50f, .50f, 10), {v - .022f, v + .022f}, [&](float a, float y) {
      const vec3 p = surf(a, y), n = norm(cross(surf(a + .02f, y) - surf(a - .02f, y), surf(a, y + .05f) - surf(a, y - .05f)));
      return p + (n.x + n.y > 0 ? n : -n) * .0014f;
    });
  if (q.holes) {
    m.st = S(0x060606, M_PLAIN, .7f);
    const vec3 p = back_(H - .010f) + vec3{.030f, 0, 0};
    for (float z : {-.052f, .052f}) {
      const mat4 X = m.X;
      m.X = X * mTrans(p + vec3{0, 0, z}) * mQuat(qaxis({0, 0, 1}, q.rec));
      m.roundBox({0, 0, 0}, {.010f, .013f, .042f}, .009f);
      m.X = X;
    }
  }
  if (!q.tomb) {  // headrest: a padded block on two posts
    const vec3 p = back_(H + .115f) + vec3{.010f, 0, 0};
    const float up = .085f, w = .128f, dp = .046f;
    m.st = q.wing;
    const size_t v0 = d.v.size();
    auto sup = [](float a, float e) { return sgn(a) * powf(fabsf(a), e); };
    k.grid(lin(0, TAU, 24), lin(-1, 1, 12), [&](float a, float v) {
      const float e = powf(std::max(0.f, 1 - powf(fabsf(v), 5)), .32f);
      const float x = sup(cosf(a), .6f) * dp * e, y = sup(sinf(a), .6f) * up * (.55f + .45f * e);
      return p + vec3{c * x - s_ * y, s_ * x + c * y, v * w};
    });
    for (size_t i = v0; i < d.v.size(); i++)
      if (dot(d.v[i].n, d.v[i].p - p) < 0) d.v[i].n = -d.v[i].n;
    m.st = chrome;
    for (float z : {-.052f, .052f}) m.cyl(back_(.555f) + vec3{-.02f, 0, z}, p + vec3{0, -.05f, z}, .0055f, .0055f, 8, false);
  }
  m.st = S(0x141517, M_PLAIN, .6f);  // rails and the recliner
  for (float z : {-.17f, .17f}) m.box({hip.x + .06f, std::max(hip.y - .285f, fl + .010f), hip.z + z}, {.23f, .014f, .014f});
  for (float z : {-1.f, 1.f}) m.cyl(root + vec3{0, .01f, z * q.w * .95f}, root + vec3{0, .01f, z * (q.w * .95f + .022f)}, .032f, .028f, 14);
}

void CarBuild::quarterTrim(float x0, float x1, float yl, Finish f) {  // x0..x1: from the back pillar to the door
  if (!hi) return;
  Mesh t;
  Pen k(&t);
  k.m.st = f;
  Cut c;
  c.in = true;
  c.depth = 0;
  c.off = -.050f;
  const Zone wheel_ = arch(true);
  cut(k, [=](const At &a) { return std::min(std::min(a.x - x0, x1 - a.x), std::min(a.w - .30f, -.035f - wheel_(a))); }, c);
  addMesh(o.body, t);
  addMesh(o.body, t, true);
  Pen r(&o.body);
  r.m.st = f;
  r.in = true;
  r.grid(lin(-.98f, .98f, 16), {0, 1}, [&](float b, float v) { return sh.screen(true, b, .035f) + vec3{.016f + .05f * v, -.004f - (yl > 0 ? .10f : .03f) * v, 0}; });
}

void CarBuild::weave(const Zone &front) {  // the cloth of a carbon hood: one printed tile to every 4 cm, its threads following the metal
  if (!hi) return;
  MB m(&o.part[VP_HOOD]);
  m.st = S(0xffffff, M_SIGN, .10f);
  const vec4 c = CarSigns::carbon;
  auto put = [&](int nu, int nv, const std::function<vec3(float, float, vec3 &)> &f, const std::function<bool(float, float)> &ok, int sub) {
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++)
        for (int b = 0; b < sub; b++)
          for (int a = 0; a < sub; a++) {
            uint32_t v[4];
            float x[4], y[4];
            bool in_ = true;
            for (int q = 0; q < 4; q++) {
              x[q] = i + (a + (q == 1 || q == 2)) / (float)sub;
              y[q] = j + (b + (q > 1)) / (float)sub;
              in_ &= ok(x[q], y[q]);
            }
            vec3 e;
            if (!in_ || len(f(x[0], y[0], e) - f(x[3], y[3], e)) < 1e-4f || len(f(x[1], y[1], e) - f(x[2], y[2], e)) < 1e-4f) continue;
            for (int q = 0; q < 4; q++) {
              vec3 n;
              const vec3 p = f(x[q], y[q], n);
              v[q] = m.vert(p, n, {lerpM(c.x, c.z, x[q] - i), lerpM(c.y, c.w, y[q] - j)});
            }
            m.tri(v[0], v[1], v[2]);
            m.tri(v[0], v[2], v[3]);
          }
  };
  const auto s_ = hoodF_;
  put(34, 28,
      [&](float x, float y, vec3 &n) {
        const float a = y / 28, b = x / 17 - 1, e = .004f;
        n = norm(cross(s_(a, b + e) - s_(a, b - e), s_(a + e, b) - s_(a - e, b)));
        if (n.y < 0) n = -n;
        return s_(a, b) + n * .0013f;
      },
      [](float, float) { return true; }, 2);
  const float T = .041f;
  const int N = (int)(sh.uOf(1.8f) / T) + 1;
  put(2 * N, 12,
      [&](float x, float y, vec3 &n) {
        const float u = (x - N) * T, w = std::min(sh.wTop(u), .60f + y * T * .75f);
        n = sh.nrm(u, w);
        return sh.tub(u, w) + n * .0011f;
      },
      [&](float x, float y) {
        const float u = fabsf(x - N) * T, w = std::min(sh.wTop(u), .60f + y * T * .75f);
        return front(where(u, w)) > .0012f;
      },
      5);
}

void CarBuild::belts(Mesh &d, vec3 hip, const SeatDef &q, Finish f) {  // a four point harness hanging over the seat
  Pen k(&d);
  k.m.st = f;
  const float c = cosf(q.rec), s_ = sinf(q.rec);
  const vec3 root{hip.x - .165f, hip.y - .115f, hip.z};
  auto strap = [&](std::vector<vec3> p, float w) {
    auto at_ = [&](float t) {
      const int n_ = (int)p.size(), i = std::max(0, std::min(n_ - 2, (int)t));
      const float u = t - i;
      const vec3 a = p[std::max(0, i - 1)], b = p[i], e = p[i + 1], g = p[std::min(n_ - 1, i + 2)];
      return (b * 2.f + (e - a) * u + (a * 2.f - b * 5.f + e * 4.f - g) * (u * u) + (b * 3.f - a - e * 3.f + g) * (u * u * u)) * .5f;
    };
    k.hy = -5;
    k.grid(lin(0, p.size() - 1.001f, (int)p.size() * 4), {-1, 1}, [&](float t, float v) {
      const vec3 a = at_(std::max(0.f, t - .05f)), b = at_(std::min(p.size() - 1.001f, t + .05f)), e = norm(b - a);
      const vec3 r = fabsf(e.z) > .7f ? vec3{1, 0, 0} : vec3{0, 0, 1};
      return at_(t) + norm(r - e * dot(r, e)) * (v * w);
    });
  };
  for (float z : {-1.f, 1.f}) {
    auto b = [&](float a, float o_, float zz) { return root + vec3{-s_ * a + c * o_, c * a + s_ * o_, zz * z}; };
    strap({b(q.height + .02f, -.02f, .050f), b(q.height - .01f, .040f, .055f), b(q.height - .14f, .046f, .066f), b(.28f, .050f, .072f), b(.12f, .058f, .050f), b(.06f, .070f, .016f)}, .024f);
    strap({hip + vec3{-.10f, -.10f, z * q.w * 1.02f}, hip + vec3{-.02f, -.055f, z * q.w * .78f}, hip + vec3{.0f, -.085f, z * .10f}, hip + vec3{-.02f, -.090f, z * .02f}}, .024f);
  }
  k.m.st = chrome;
  k.m.cyl(hip + vec3{-.030f, -.090f, 0}, hip + vec3{-.018f, -.072f, 0}, .026f, .024f, 14);
}

void CarBuild::wingOn(float x, float y, float hz, float ch, float th, float yd) {  // a low wing on two feet, with the third brake lamp in its edge
  Pen k(&o.part[VP_TRUNK]);
  k.m.st = paint;
  k.hy = y;
  auto P = [&](float z, float v) {
    const float b = fabsf(z), dn = smooth(.84f, 1.0f, b), e = sqrtf(std::max(0.f, 1 - powf(b, 14)));
    const float a = cosf(v), q = sinf(v);  // a: 1 at the front edge
    const float px = x + .5f * ch * (a > 0 ? a * (1 + .35f * dn) : a) + .030f * (1 - b * b) * -.6f + .05f * dn, up = (q > 0 ? .62f : .38f) * th * q * powf(std::max(0.f, (1 - a * a) * .85f + .15f), .30f);
    return vec3{px, lerpM(y, yd, dn) + up * lerpM(.55f, 1, e) - .016f * a * (1 - dn), z * hz};
  };
  k.grid(lin(-1, 1, n(44)), lin(0, TAU, n(18)), P);
  if (!hi) return;
  for (int e = 0; e < 2; e++) {
    Pen g(e ? &o.lit[LT_BRAKE] : &o.part[VP_TRUNK]);
    g.m.st = e ? S(0xff2214, M_GLOW, .5f, .3f) : S(0xa00a10, M_PLAIN, .06f);
    g.grid(lin(-.26f, .26f, 12), {PI - .42f, PI, PI + .42f}, [&](float z, float v) { return P(z, v) - vec3{.0012f + .0012f * e, 0, 0}; });
  }
}

void CarBuild::lower(float y) {  // the body sits closer to its wheels than it was drawn
  auto m = [&](Mesh &a) {
    for (Vtx &v : a.v) v.p.y -= y;
  };
  m(o.body);
  m(o.guts);
  for (auto &a : o.part) m(a);
  for (auto &a : o.pane) m(a);
  for (auto &a : o.dpane) m(a);
  for (auto &a : o.lit) m(a);
  for (auto &a : o.livery) m(a);
  for (auto &a : o.pivot) a.y -= y;
  for (auto &a : o.plate) a.m[13] -= y;
  o.helm.y -= y;
  o.head.y -= y;
  o.tail.y -= y;
  o.floorY -= y;
  o.roofY -= y;
}

} // namespace HAL
