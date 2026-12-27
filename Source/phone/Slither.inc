struct Hedge {
  V3 p, n;
  num h = .6;
  int c = 0;
};
struct Slither {
  int state = 0, score = 0, best = 0, grow = 0, combo = 0, eaten = 0, steps = 0;  // 0 waiting 1 going 2 over
  num prog = 0, t = 0, since = 9, goldT = 0, deadT = 0, pop = 0, lastEat = 0;
  V3 dir, next, cn, cu, food, foodN, gold, goldN;
  bool made = false, tilt = false;
  num rec[16] = {};
  Str hedgeFrom;
};
Slither N;
Vec<V3> body, bodyN;  // head first
Vec<V3> crumbs, crumbV;
Vec<Hedge> hedges;
const int SIDE_A[] = {0x8fd05c, 0xe9c878, 0xc8674a, 0x9fdcec, 0xe58fb0, 0xb98a5c}, SIDE_B[] = {0x7cc04c, 0xdcb966, 0xb5583e, 0x8accdf, 0xd67c9f, 0xa8794c}, SIDE_E[] = {0x3f7f34, 0xa8823a, 0x7c3324, 0x4d97ad, 0x94426a, 0x6e4a2c};

int sideOf(const V3 &n) { return n.y > .5 ? 0 : n.x > .5 ? 1 : n.z > .5 ? 2 : n.x < -.5 ? 3 : n.z < -.5 ? 4 : 5; }
V3 sideN(int s) { return s == 0 ? v3(0, 1, 0) : s == 1 ? v3(1, 0, 0) : s == 2 ? v3(0, 0, 1) : s == 3 ? v3(-1, 0, 0) : s == 4 ? v3(0, 0, -1) : v3(0, -1, 0); }
V3 sideU(int s) { return s == 0 || s == 2 || s == 5 || s == 4 ? v3(1, 0, 0) : v3(0, 0, 1); }
V3 cellAt(int s, int i, int j) {
  const V3 n = sideN(s), u = sideU(s), v = cross(n, u);
  const num o = (SN - 1) * .5;
  return mad(mad(mul(n, SN * .5), u, i - o), v, j - o);
}
bool same3(const V3 &a, const V3 &b) { return fabs(a.x - b.x) + fabs(a.y - b.y) + fabs(a.z - b.z) < .2; }
bool freeCell(const V3 &p) {
  for (const V3 &b : body)
    if (same3(b, p)) return false;
  for (const Hedge &h : hedges)
    if (same3(h.p, p)) return false;
  return !same3(N.food, p) && !(N.goldT > 0 && same3(N.gold, p));
}
void placeFood(bool gold) {
  for (int k = 0; k < 400; k++) {
    const int here = sideOf(bodyN[0]);
    int s = int(rnd() * 6);
    if (N.eaten < 3 && !gold) s = here;
    const V3 p = cellAt(s, int(rnd() * SN), int(rnd() * SN));
    if (!freeCell(p) || (s == here && hypot(hypot(p.x - body[0].x, p.y - body[0].y), p.z - body[0].z) < 2.5)) continue;
    if (gold) {
      N.gold = p;
      N.goldN = sideN(s);
      N.goldT = 11;
    } else {
      N.food = p;
      N.foodN = sideN(s);
    }
    return;
  }
}
void snakeReset() {
  body.clear();
  bodyN.clear();
  crumbs.clear();
  crumbV.clear();
  for (int i = 0; i < 4; i++) {
    body.push_back(cellAt(2, 4, 4 - i));
    bodyN.push_back(sideN(2));
  }
  N.dir = less(body[0], body[1]);
  N.next = cp(N.dir);
  N.cn = sideN(2);
  N.cu = cp(N.dir);
  N.prog = 0;
  N.score = N.grow = N.combo = N.eaten = N.steps = 0;
  N.goldT = 0;
  N.since = 9;
  N.state = 0;
  N.food = v3(0, 0, 0);
  if (!len(hedges))
    for (int s = 0; s < 6; s++)
      for (int k = 0; k < 2; k++) {
        Hedge h;
        h.p = cellAt(s, k ? 2 : 6, k ? 6 : 2);
        h.n = sideN(s);
        h.h = .7;
        h.c = 0x2f7d3a;
        hedges.push_back(h);
      }
  placeFood(false);
  N.made = true;
}
bool wayBlocked(const V3 &p) {
  for (int i = 0; i < len(body) - 1; i++)
    if (same3(body[i], p)) return true;
  for (const Hedge &h : hedges)
    if (same3(h.p, p)) return true;
  return false;
}
void steer(num kx, num ky) {  // picture directions, y down: the tangent that points most that way
  const V3 n = bodyN[0];
  num best = .2;
  V3 pick = cp(N.next);
  for (int s = 0; s < 6; s++) {
    const V3 d = sideN(s);
    if (fabs(dot(d, n)) > .5) continue;
    const num a = dot(d, camR) * kx - dot(d, camU) * ky;
    if (a > best) {
      best = a;
      pick = d;
    }
  }
  if (dot(pick, N.dir) > -.5) N.next = pick;
  if (N.state == 0) {
    N.state = 1;
    N.t = 0;
  }
}
void snakeDie() {
  N.state = 2;
  N.deadT = 0;
  N.best = imax(N.best, N.score);
  blip(BL_DEAD);
  for (int i = 0; i < len(body); i++) {
    crumbs.push_back(mad(body[i], bodyN[i], .4));
    crumbV.push_back(mad(v3((rnd() - .5) * 4, (rnd() - .5) * 4, (rnd() - .5) * 4), bodyN[i], 3 + rnd() * 3));
  }
}
void snakeStep() {
  V3 n = bodyN[0];
  if (dot(N.next, n) < .1) N.dir = cp(N.next);
  V3 p = add(body[0], N.dir);
  if (fabs(dot(p, N.dir)) > SN * .5) {  // over the edge
    const V3 h = cp(N.dir);
    p = mad(mad(body[0], h, .5), n, -.5);
    const V3 back = mul(n, -1);
    if (dot(N.cu, h) > .5) N.cu = cp(back);
    else if (dot(N.cu, h) < -.5) N.cu = cp(n);
    N.dir = back;
    N.next = cp(back);
    n = h;
  }
  N.steps++;
  if (wayBlocked(p)) {
    snakeDie();
    return;
  }
  front(body, p);
  front(bodyN, n);
  if (same3(p, N.food)) {
    N.combo = N.since < 6 ? imin(9, N.combo + 1) : 1;
    N.score += N.combo;
    N.grow += 2;
    N.eaten++;
    N.pop = 1;
    for (int i = 0; i < 15; i++) N.rec[i] = N.rec[i + 1];
    N.rec[15] = clamp(1.15 - N.since / 14, .1, 1);
    N.since = 0;
    blip(BL_EAT);
    placeFood(false);
    if (N.eaten % 5 == 0) placeFood(true);
  }
  if (N.goldT > 0 && same3(p, N.gold)) {
    N.score += 10;
    N.grow += 1;
    N.goldT = 0;
    N.pop = 1;
    blip(BL_BITE);
    say("A whole one: +10");
  }
  if (N.grow > 0) N.grow--;
  else {
    body.pop_back();
    bodyN.pop_back();
  }
  N.best = imax(N.best, N.score);
}
void snakeTick(num dt) {
  if (!N.made) snakeReset();
  N.t += dt;
  N.pop = damp(N.pop, 0, 5, dt);
  if (hasKey(KEY_LEFT)) steer(-1, 0);
  if (hasKey(KEY_RIGHT)) steer(1, 0);
  if (hasKey(KEY_UP)) steer(0, -1);
  if (hasKey(KEY_DOWN)) steer(0, 1);
  if (N.state == 2) {
    N.deadT += dt;
    for (int i = 0; i < len(crumbs); i++) {
      crumbV[i] = mad(crumbV[i], crumbs[i], -1.4 * dt);
      crumbs[i] = mad(crumbs[i], crumbV[i], dt);
    }
    if (N.deadT > .6 && (hasKey(KEY_A) || hasKey(KEY_ENTER))) snakeReset();
    return;
  }
  if (N.state != 1) return;
  N.since += dt;
  if (N.goldT > 0) N.goldT -= dt;
  N.prog += dt * (3.7 + fmin(4.6, len(body) * .075)) * (keyOn[KEY_B] ? 1.6 : 1);
  while (N.prog >= 1 && N.state == 1) {
    N.prog -= 1;
    snakeStep();
  }
}
// ---- drawing ---------------------------------------------------------------
V3 sunS, CN, CU;  // the light, and the smoothed frame of the camera
num lamp(const V3 &n) { return .46 + .60 * fmax(0, dot(n, sunS)); }
// Something turned on a lathe: rings of radius r[k] at height h[k] along ax, checked in two colours.
void lathe(const V3 &o, const V3 &ax, const Vec<num> &h, const Vec<num> &r, int c0, int c1, int n = 8, num spin = 0) {
  const V3 u = unit(cross(ax, fabs(ax.y) > .8 ? v3(1, 0, 0) : v3(0, 1, 0))), v = cross(ax, u);
  kind(0, 0, 0, 0);
  for (int k = 0; k + 1 < len(h); k++)
    for (int i = 0; i < n; i++) {
      const num a = TAU * i / n + spin, b = TAU * (i + 1) / n + spin, m = (a + b) * .5, dh = h[k + 1] - h[k], dr = r[k] - r[k + 1], q = 1 / fmax(1e-6, hypot(dh, dr));
      const V3 nn = add(mul(add(mul(u, cos(m)), mul(v, sin(m))), dh * q), mul(ax, dr * q));
      tint(lit((i + k) & 1 ? c1 : c0, lamp(nn)), 1);
      const V3 p0 = mad(mad(mad(o, ax, h[k]), u, cos(a) * r[k]), v, sin(a) * r[k]), p1 = mad(mad(mad(o, ax, h[k]), u, cos(b) * r[k]), v, sin(b) * r[k]);
      const V3 p2 = mad(mad(mad(o, ax, h[k + 1]), u, cos(b) * r[k + 1]), v, sin(b) * r[k + 1]), p3 = mad(mad(mad(o, ax, h[k + 1]), u, cos(a) * r[k + 1]), v, sin(a) * r[k + 1]);
      face(p0.x, p0.y, p0.z, p1.x, p1.y, p1.z, p2.x, p2.y, p2.z, p3.x, p3.y, p3.z);
    }
}
void orb(const V3 &p, num r, int c, int n = 8) {
  const Vec<num> h = {-r, -r * .7, 0, r * .7, r}, q = {0, r * .71, r, r * .71, 0};
  lathe(p, v3(0, 1, 0), h, q, c, c, n);
}
void pine3(const V3 &p, const V3 &n, num s, num spin, bool gold) {
  const Vec<num> h = {0, .10 * s, .34 * s, .58 * s, .72 * s}, r = {.12 * s, .25 * s, .31 * s, .24 * s, .10 * s};
  lathe(p, n, h, r, gold ? 0xffe25a : 0xf7a51c, gold ? 0xffc21c : 0xd97a14, 10, spin);
  for (int k = 0; k < 2; k++) {
    const Vec<num> g = {.66 * s + k * .10 * s, .86 * s + k * .12 * s, 1.0 * s + k * .22 * s}, q = {.08 * s, .17 * s - k * .07 * s, 0};
    lathe(p, n, g, q, 0x4fb04a, 0x2f8038, 6, spin + k);
  }
}
V3 pathAt(int i, num f) {  // from cell i+1 (f 0) to cell i (f 1), round the corner if there is one
  const V3 a = body[i + 1], b = body[i], na = bodyN[i + 1], nb = bodyN[i];
  const num lift = .36;
  if (dot(na, nb) > .5) return mad(mix3(a, b, f), na, lift);
  const V3 e = add(mad(a, nb, .5), mul(unit(add(na, nb)), lift * 1.1));  // on the edge itself
  return f < .5 ? mix3(mad(a, na, lift), e, f * 2) : mix3(e, mad(b, nb, lift), f * 2 - 1);
}
V3 upAt(int i, num f) { return unit(mix3(bodyN[i + 1], bodyN[i], ease(f))); }
void snakeTube() {
  const int n = len(body), SEG = 4, RINGS = 9;
  const num p = N.state == 1 ? N.prog : 0;
  Vec<V3> c, u;
  // the head runs from cell 1 to cell 0 while the step is under way
  for (int i = 0; i < n - 1; i++)
    for (int k = SEG; k > 0; k--) {
      const num f = k / num(SEG);
      if (i == 0 && f > fmax(p, .001)) continue;
      if (i == n - 2 && f <= p && n > 2) continue;
      c.push_back(pathAt(i, f));
      u.push_back(upAt(i, f));
    }
  front(c, pathAt(0, p));
  front(u, upAt(0, p));
  const int m = len(c);
  if (m < 2) return;
  Vec<V3> ring;
  Vec<V3> norm_;
  for (int i = 0; i < m; i++) {
    const V3 t = unit(less(c[imax(0, i - 1)], c[imin(m - 1, i + 1)])), s = unit(cross(t, u[i])), v = cross(s, t);
    const num tail = (m - 1 - i) / num(SEG), r = .33 * fmin(1, .16 + tail * .42) * (1 + .22 * N.pop * exp(-pow((i / num(SEG) - (1 - N.pop) * 6), 2)));
    for (int k = 0; k < RINGS; k++) {
      const num a = TAU * k / (RINGS - 1);
      const V3 d = add(mul(s, cos(a)), mul(v, sin(a)));
      ring.push_back(mad(c[i], d, r));
      norm_.push_back(d);
    }
  }
  // soft shadow under it
  for (int i = 0; i < m; i += 2) {
    const V3 g = mad(c[i], u[i], -.335), a = unit(cross(u[i], fabs(u[i].y) > .8 ? v3(1, 0, 0) : v3(0, 1, 0))), b = cross(u[i], a);
    kind(0, 0, 0, 0);
    tint(0x101008, .34);
    for (int k = 0; k < 8; k++) {
      const num a0 = TAU * k / 8, a1 = TAU * (k + 1) / 8, r = .52;
      const V3 p0 = mad(mad(g, a, cos(a0) * r), b, sin(a0) * r), p1 = mad(mad(g, a, cos(a1) * r), b, sin(a1) * r);
      tri3(g.x, g.y, g.z, p0.x, p0.y, p0.z, p1.x, p1.y, p1.z, 1, 0, 0, 0, 0, 0);
    }
  }
  kind(0, 0, 0, 0);
  for (int i = 0; i + 1 < m; i++)
    for (int k = 0; k + 1 < RINGS; k++) {
      const int q[] = {i * RINGS + k, i * RINGS + k + 1, (i + 1) * RINGS + k + 1, i * RINGS + k, (i + 1) * RINGS + k + 1, (i + 1) * RINGS + k};
      const bool band = (idiv(i, 3) & 1) == 0, belly = k > 3 && k < 8;
      const int col = belly ? 0xffe9b0 : band ? 0xff7a2f : 0xffc23c;
      for (int j = 0; j < 6; j++) {
        const V3 w = ring[q[j]], nn = norm_[q[j]];
        if (!toScreen(w.x, w.y, w.z)) continue;
        const num sp = pow(fmax(0, dot(nn, unit(less(sunS, camD)))), 22) * .55;
        tint(mix(lit(col, lamp(nn)), WHITE, sp), 1);
        vput(sX, sY, sZ, 1, 0);
      }
    }
  // the head
  const V3 h = c[0], up = u[0], fw = unit(less(c[0], c[1])), sd = cross(fw, up);
  const Vec<num> hh = {-.30, -.10, .16, .38, .50}, hr = {.30, .40, .40, .26, .02};
  lathe(h, fw, hh, hr, 0xff7a2f, 0xff7a2f, 12);
  for (int s = -1; s <= 1; s += 2) {
    const V3 e = mad(mad(mad(h, sd, .20 * s), up, .27), fw, .16);
    orb(e, .135, 0xffffff, 8);
    orb(mad(mad(e, fw, .075), up, .035), .085, 0x15131a, 6);
  }
  if (fmod(N.t, 1.3) < .35 && N.state == 1) {
    const V3 a = mad(h, fw, .46), b = mad(a, fw, .32);
    plain(0xe0244a);
    const V3 w = mul(sd, .035);
    face(a.x - w.x, a.y - w.y, a.z - w.z, a.x + w.x, a.y + w.y, a.z + w.z, b.x + w.x, b.y + w.y, b.z + w.z, b.x - w.x, b.y - w.y, b.z - w.z);
    for (int s = -1; s <= 1; s += 2) {
      const V3 q = mad(mad(b, fw, .13), sd, .10 * s);
      face(b.x - w.x, b.y - w.y, b.z - w.z, b.x + w.x, b.y + w.y, b.z + w.z, q.x + w.x, q.y + w.y, q.z + w.z, q.x - w.x, q.y - w.y, q.z - w.z);
    }
  }
}
void gardenCube() {
  const num half = SN * .5;
  for (int s = 0; s < 6; s++) {
    const V3 n = sideN(s), u = sideU(s), v = cross(n, u);
    if (dot(n, unit(less(camE, mul(n, half)))) < .01) continue;
    const num l = lamp(n);
    kind(0, 0, 0, 0);
    for (int i = 0; i < SN; i++)
      for (int j = 0; j < SN; j++) {
        const num a = i - half, b = j - half, k = .96 + .08 * hash(i + s * 31, j);
        const V3 o = mad(mad(mul(n, half), u, a), v, b);
        tint(lit((i + j) & 1 ? SIDE_A[s] : SIDE_B[s], l * k), 1);
        face(o.x, o.y, o.z, o.x + u.x, o.y + u.y, o.z + u.z, o.x + u.x + v.x, o.y + u.y + v.y, o.z + u.z + v.z, o.x + v.x, o.y + v.y, o.z + v.z);
        const num h = hash(i * 7 + s, j * 13 + 5);
        if (h > .60) {  // what grows, lies or cracks here
          const V3 q = mad(mad(o, u, .25 + .5 * hash(i, j, s)), v, .25 + .5 * hash(j, i, s));
          if (s == 0 || s == 4) {
            const Vec<num> hh = {0, .13, .16, .20}, r = {.02, .02, .09, .0};
            lathe(q, n, hh, r, h > .8 ? 0xffffff : s == 0 ? 0xffe04a : 0xfff0a0, h > .8 ? 0xffe9f2 : 0xffc02a, 5);
          } else if (h > .8) {
            const Vec<num> hh = {0, .06, .09}, r = {.10, .08, .0};
            lathe(q, n, hh, r, SIDE_E[s], SIDE_E[s], 5, h * 9);
          }
          kind(0, 0, 0, 0);
        }
      }
    // the rim
    tint(lit(SIDE_E[s], l), 1);
    for (int e = 0; e < 4; e++) {
      const V3 a = e % 2 ? v : u, b = e % 2 ? u : v;
      const num sgn = e < 2 ? 1 : -1, w = .10;
      const V3 o = mad(mad(mul(n, half + .012), b, sgn * half), a, -half), p = mad(o, a, SN), i0 = mad(o, b, -sgn * w), i1 = mad(p, b, -sgn * w);
      face(o.x, o.y, o.z, p.x, p.y, p.z, i1.x, i1.y, i1.z, i0.x, i0.y, i0.z);
    }
  }
}
void softSpot(const V3 &p, const V3 &n, num r, num a) {
  const V3 g = mad(p, n, .015), u = unit(cross(n, fabs(n.y) > .8 ? v3(1, 0, 0) : v3(0, 1, 0))), v = cross(n, u);
  kind(0, 0, 0, 0);
  tint(0x101008, a);
  for (int k = 0; k < 10; k++) {
    const num a0 = TAU * k / 10, a1 = TAU * (k + 1) / 10;
    const V3 p0 = mad(mad(g, u, cos(a0) * r), v, sin(a0) * r), p1 = mad(mad(g, u, cos(a1) * r), v, sin(a1) * r);
    tri3(g.x, g.y, g.z, p0.x, p0.y, p0.z, p1.x, p1.y, p1.z, 1, 0, 0, 0, 0, 0);
  }
}
void snakeDraw() {
  if (!N.made) snakeReset();
  // the camera keeps the side with the head in front and never loses its idea of up
  const num ke = 1 - exp(-5.5 * dtNow);
  if (N.state == 0 || dot(CN, CN) < .1) {
    CN = cp(N.cn);
    CU = cp(N.cu);
  }
  CN = unit(mix3(CN, bodyN[0], ke));
  CU = unit(mix3(CU, N.cu, ke));
  const V3 hp = pathAt(0, N.state == 1 ? N.prog : 0);
  const V3 R = unit(cross(mul(CN, -1), CU));
  const V3 dir = unit(add(mad(mad(CN, CU, -.52), R, .30), mul(hp, .085)));
  camFlat = false;
  camF = 1010 + 40 * N.pop;
  camCX = 360;
  camCY = 420;
  look(mul(dir, 21.5), mul(hp, .16), CU);
  sunS = unit(add(mad(mul(camU, .75), camR, -.55), mul(camD, -.75)));
  grad(0, 0, 720, 840, 0, 0xfbe9c8, 0xe59a72);
  glow(250, 240, 520, 0xffffff, .55, 1.4);
  for (int i = 0; i < 9; i++) {  // a greenhouse behind
    ln(80 * i + 40, 0, 360 + (80 * i - 320) * .55, 840, 2, WHITE, .16);
    ln(0, 100 * i + 20, 720, 100 * i + 20, 1.5, WHITE, .10);
  }
  glow(360, 560, 420, 0x5a2a20, .42, 1.3);
  depthMode(true, true);
  gardenCube();
  for (const Hedge &h : hedges) {
    if (dot(h.n, camD) > .55) continue;
    softSpot(h.p, h.n, .72, .30);
    const Vec<num> hh = {0, .10, h.h * .8, h.h, h.h * 1.04}, r = {.46, .50, .52, .38, 0};
    lathe(h.p, h.n, hh, r, h.c, lit(h.c, .86), 8, .39);
  }
  const num bob = .10 + .07 * sin(N.t * 3.4);
  softSpot(N.food, N.foodN, .42, .34);
  pine3(mad(N.food, N.foodN, bob), N.foodN, .92, N.t * 1.4, false);
  if (N.goldT > 0) {
    softSpot(N.gold, N.goldN, .6, .34);
    if (N.goldT > 3 || fmod(N.goldT * 4, 1) > .35) pine3(mad(N.gold, N.goldN, bob * 1.5), N.goldN, 1.35, -N.t * 2.4, true);
  }
  if (N.state < 2) snakeTube();
  else
    for (int i = 0; i < len(crumbs); i++) orb(crumbs[i], .30 * fmax(.05, 1 - N.deadT * .35), i % 3 ? 0xff7a2f : 0xffc23c, 7);
  depthMode(false, false);
  // where the food is when it is round the back
  if (N.state == 1 && dot(N.foodN, camD) > -.06) {
    const num a = dot(N.food, camR), b = -dot(N.food, camU), L = fmax(.01, hypot(a, b)), x = 360 + a / L * 292, y = 424 + b / L * 292;
    disc(x, y, 25, INK, .72);
    pineapple(x, y, 33);
    const num q = atan2(b, a);
    tri(x + cos(q) * 40, y + sin(q) * 40, x + cos(q + .45) * 29, y + sin(q + .45) * 29, x + cos(q - .45) * 29, y + sin(q - .45) * 29, INK, .72);
  }
  // numbers
  rr(20, 54, 150, 72, 20, INK, .74);
  txt(str(N.score), 38, 90, 42, 13, PINE);
  txt("BEST " + str(N.best), 154, 76, 13, 12, MUTE, 1);
  txt(str(len(body)) + " long", 154, 104, 14, 11, PAPER, 1);
  if (N.combo > 1 && N.since < 6) {
    txt("\204" + str(N.combo), 206, 88, 30, 14, 0xc8401c);
    rr(190, 110, 60 * (1 - N.since / 6), 5, 2.5, 0xc8401c);
  }
  if (N.goldT > 0) {
    pineapple(664, 88, 48, 0xffe86a, 0xffb81c);
    arc(664, 90, 32, 5, -PI * .5, -PI * .5 + TAU * N.goldT / 11, 0xc8401c);
  }
  // steering: a pad, or a swipe anywhere
  const num px = 610, py = 712;
  const Str A[] = {"\211", "\207", "\212", "\210"};
  for (int k = 0; k < 4; k++) {
    const num x = px + (k == 1 ? 58 : k == 3 ? -58 : 0), y = py + (k == 0 ? -56 : k == 2 ? 56 : 0);
    const bool d = held(x - 29, y - 29, 58, 58);
    disc(x, y, 28, d ? PINE : INK, d ? 1 : .50);
    txt(A[k], x, y, 22, 14, d ? INK : PAPER, 0);
    if (struck(x - 29, y - 29, 58, 58)) steer(k == 1 ? 1 : k == 3 ? -1 : 0, k == 0 ? -1 : k == 2 ? 1 : 0);
  }
  if (uiOn && P.down && P.sx < 510) {
    if (P.hit) N.tilt = false;
    const num dx = P.x - P.sx, dy = P.y - P.sy;
    if (!N.tilt && hypot(dx, dy) > 26) {
      N.tilt = true;
      if (fabs(dx) > fabs(dy)) steer(dx > 0 ? 1 : -1, 0);
      else steer(0, dy > 0 ? 1 : -1);
      P.sx = P.x;
      P.sy = P.y;
      N.tilt = false;
    }
  }
  if (N.state == 0) {
    rr(170, 640, 330, 104, 24, INK, .80);
    txt("SNAKE CUBED", 335, 670, 28, 14, PINE, 0, 1, .03);
    txt("Swipe, arrows or the pad to go", 335, 702, 16.5, 11, PAPER, 0);
    txt(len(N.hedgeFrom) ? "Hedges by " + fitTxt(N.hedgeFrom, 14, 200) : "Six sides. No walls. Mind the hedges.", 335, 725, 14, 10, MUTE, 0);
  }
  if (N.state == 2 && N.deadT > .5) {
    const num e = easeOut((N.deadT - .5) * 3);
    rr(190, 300 + (1 - e) * 40, 340, 220, 30, INK, .88 * e);
    txt("Tied in a knot", 360, 340 + (1 - e) * 40, 26, 13, PAPER, 0, e);
    txt(str(N.score), 360, 400 + (1 - e) * 40, 64, 12, PINE, 0, e);
    txt(N.score >= N.best && N.score > 0 ? "Your best yet" : "Best " + str(N.best), 360, 446, 16, 11, MUTE, 0, e);
    if (button(260, 466, 200, 42, "Again", PINE, INK, 18, 21)) snakeReset();
  }
}
bool snakeGive(Item &it) {
  if (N.eaten < 1) return false;
  it.kind = IT_SLITHER;
  it.tint = 0xffa23c;
  it.a = N.score;
  it.name = str(len(body)) + " long, " + str(N.score) + " points";
  for (int i = 0; i < 16; i++) it.loop[i] = fmax(.05, N.rec[i]);
  return true;
}
Str snakeTake(const Item &it) {
  hedges.clear();
  for (int i = 0; i < 16; i++) {
    const num v = it.loop[i];
    const int s = i % 6, n = v > .75 ? 3 : v > .4 ? 2 : v > .12 ? 1 : 0;
    for (int k = 0; k < n; k++) {
      Hedge h;
      const int a = 1 + int(v * 41 + i * 3 + k) % 7, b = 1 + (i * 5 + int(v * 23)) % 7;
      if (s == 2 && a == 4) continue;  // the way out stays open
      h.p = cellAt(s, a, b);
      h.n = sideN(s);
      h.h = .35 + v * .9;
      h.c = mix(0x2f7d3a, it.tint, .45);
      hedges.push_back(h);
    }
  }
  N.hedgeFrom = it.name;
  snakeReset();
  return "A garden from " + it.name;
}
// ============================================================================
//  CAMERA: what the host sees, live. Pictures go into twelve slots. When they
//  cannot be kept it says so, on the picture and all the time.
// ============================================================================
