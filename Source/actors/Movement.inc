// ---- walking, jogging, sprinting ----
struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off
// Metres covered by one cycle of two steps. Advance phase by speed * dt * TAU / strideOf(speed) and planted feet stay where they are.
static float strideOf(float v) {
  static const float T[][2] = {{0, 1.32f}, {1.6f, 1.32f}, {2.4f, 1.72f}, {3.9f, 2.45f}, {5.5f, 3.2f}, {7.2f, 3.9f}, {9, 4.5f}};
  return v < 1.6f ? 1.32f : curve(T, 7, v);
}
static vec3 shoulderAt(const BodyIn &b, int q) { return b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (q ? b.shW : -b.shW); }
static BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm) {
  BodyIn b;
  const bool back = fabsf(m.dir) > 1.95f;
  const float dir = back ? wrapPi(m.dir + PI) : m.dir;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U), D = yawDir(yaw + dir), H = yawDir(yaw + dir * .55f), HR = cross(H, U);
  b.shW = L.fem ? .158f : .185f;
  const float v = m.speed, st = smooth(.05f, .8f, v), rn = smooth(2.1f, 3.6f, v), sp = smooth(4.4f, 7.f, v), per = strideOf(v),
              cl = std::min(.62f * per, lerpM(.84f, .92f, sp)), duty = cl / per, lat = lerpM(L.fem ? .062f : .082f, .055f, rn), cr = m.crouch;
  float c0 = m.phase / TAU, cyc = c0 - floorf(c0);
  if (back) cyc = 1 - cyc;
  const float sw = cosf(TAU * cyc), roll = cosf(TAU * (cyc - .30f)), br = sinf(tm * 1.6f);
  float hh = lerpM(lerpM(.950f, .914f, st), .900f - .008f * sp, rn) -
             st * lerpM(.027f * cosf(2 * TAU * (cyc - .06f)), (.034f + .008f * sp) * cosf(2 * TAU * (cyc - duty * .5f)), rn) - .26f * cr -
             .05f * std::max(0.f, -m.acc);
  b.up = norm(U + F * (.05f * rn + .05f * sp + .12f * m.acc + .10f * cr) + R_ * (m.lean * .7f));
  b.pelvis = p + U * hh + HR * (.020f * st * (1 - .5f * rn) * roll) + F * (.02f * rn + .05f * m.acc - .06f * cr) + R_ * (m.lean * .22f);
  b.hipR = norm(HR + H * (lerpM(.13f, .24f, rn) * st * sw) + U * (.035f * st * roll));
  b.spine = norm(U + F * (.045f + .045f * st + .11f * rn + .10f * sp + .22f * m.acc + .42f * cr - .03f * L.belly) + R_ * (m.lean * .9f) +
                 F * (.004f * br * (1 - st)));
  b.shR = norm(R_ - F * (lerpM(.16f, .34f, rn) * st * sw));
  b.look = norm(F + U * (-.06f - .05f * sp + .05f * cr) + R_ * (m.lean * .3f));
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, x1 = lerpM(cl * .5f - .055f, cl * .42f, rn), x0 = x1 - cl;
    float c = cyc + (q ? 0 : .5f), x, pt, y = 0;
    c -= floorf(c);
    if (c < duty) {
      float k = c / duty;
      x = x1 - c * per;
      pt = lerpM(.30f, .12f, rn) * smooth(.16f, 0, k) - .95f * powf(sat((k - .55f) / .45f), 1.4f);
    } else {
      float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = lerpM(-.28f, -.85f, rn);
      x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
      pt = lerpM(-.95f, .30f, smooth(.05f, .80f, u));
      pt = lerpM(pt, lerpM(-1.35f, .12f, smooth(.25f, .85f, u)), rn);
      y = lerpM(.045f * sinf(PI * u), lerpM(.21f, .34f, sp) * sinf(PI * powf(u, .72f)), rn);
    }
    float side = lerpM(.105f, lat, st);
    x = lerpM(q ? -.05f : .06f, x, st);
    pt *= st;
    y *= st;
    vec3 d0 = norm(H + HR * (o * lerpM(.26f, .08f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt), at;
    float pv = pt < 0 ? .13f : -.06f;
    at = p + D * x + d0 * pv + HR * (o * side) + U * y;
    vec3 an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = H + HR * (o * .10f);
  }
  for (int q = 0; q < 2; q++) {  // arms swing against the legs; elbows fold as the pace rises
    const float o = q ? 1.f : -1.f, a = q ? -sw : sw, fs = a * st, t = .5f + .5f * a;
    vec3 sh = shoulderAt(b, q), out = R_ * o;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    vec3 w = F * (.055f + (fs > 0 ? .21f : .18f) * fs + .06f * cr) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs) - .004f * br * (1 - st)) +
             out * (.045f + fat - .03f * std::max(0.f, fs)),
         bk = lerpM(F * -.17f - U * .31f + out * .07f, F * -.27f - U * .25f + out * .06f, sp),
         fw = lerpM(F * .31f - U * .13f - out * .07f, F * .36f + U * .02f - out * .09f, sp), r = lerpM(bk, fw, t) - U * (.07f * sinf(PI * t));
    vec3 fd = lerpM(w, r, rn);
    (q ? b.haR : b.haL) = sh + fd;
    (q ? b.elbR : b.elbL) = F * lerpM(-1.f, -.7f, rn) - U * lerpM(.35f, .55f, rn) + out * .35f;
    if (rn > .5f) (q ? b.pmR : b.pmL) = restPalm(norm(fd + F * .3f), F, b.spine, q) * .105f;
  }
  return b;
}
static Skel sized(Skel k, vec3 p, float s) {
  if (s != 1)
    for (auto &q : k.j) q = p + (q - p) * s;
  return k;
}  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
static Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed) {
  if (speed > 2.1f && !sit) {
    Move m;
    m.phase = phase;
    m.speed = speed;
    return sized(solveBody(moveBody(p, yaw, m, L, gTime + seed)), p, L.scale);
  }  // running people: see strideOf for the phase
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float st = sit ? 0 : smooth(.05f, .7f, speed), idle = 1 - st, sc = L.scale, tm = (L.lcRole>=0 ? L.lcClock : gTime) + seed * 1.7f;
  const int kind = seed % 5;
  b.shW = L.fem ? .158f : .185f;
  // the phase runs 4.75 rad per metre, so a planted foot travels back exactly as fast as the body moves on
  const float per = TAU / 4.75f / sc, duty = .62f, c0 = phase / TAU;
  float cyc = c0 - floorf(c0), sw = cosf(TAU * cyc);
  float lat = L.fem ? .062f : .082f;
  float hh = lerpM(.950f, .913f - .027f * cosf(2 * TAU * (cyc - .06f)), st) - .085f * react, wt = idle * (kind & 1 ? 1.f : -1.f),
        sway = .006f * sinf(tm * .9f) * idle;
  cheer = sat(cheer * 1.8f);
  float beat = sinf(tm * 8.5f);
  hh -= cheer * (.045f + .035f * beat);
  b.up = U;
  b.pelvis = p + U * hh + R_ * (.020f * st * cosf(TAU * (cyc - .30f)) + .045f * wt * (1 - cheer) + sway) - F * (react * .10f - .01f * st);
  b.hipR = norm(R_ + F * (.13f * st * sw + .10f * wt) + U * (.035f * st * cosf(TAU * (cyc - .30f)) + .05f * wt));
  b.spine = norm(U + F * (.045f + .045f * st - .03f * L.belly - react * .22f + cheer * .02f) - R_ * (.045f * wt * (1 - cheer)));
  b.shR = norm(R_ - F * (.16f * st * sw + .06f * wt));
  float lk = .32f * sinf(tm * .37f) + .12f * sinf(tm * 1.1f);
  b.look = norm(F + U * (-.06f + react * .05f) + R_ * (lk * (1 - st * .75f) * (1 - react)));
  if (sit) {
    Ground g = W.ground(p.x + F.x * .5f, p.z + F.z * .5f, p.y - .05f);
    float gy = std::max(g.y, p.y - .52f) - p.y;
    b.pelvis = p + U * .115f - F * .02f;
    b.spine = norm(U + F * .22f);
    b.hipR = b.shR = R_;
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 a = p + F * (.44f - .06f * q) + R_ * (o * .13f) + U * (gy + ANKLE);
      (q ? b.anR : b.anL) = a;
      (q ? b.toeR : b.toeL) = a + norm(F + R_ * (o * .25f)) * .15f;
      (q ? b.kneeR : b.kneeL) = U + F * .4f + R_ * (o * .15f);
    }
  } else
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f, c = cyc + (q ? 0 : .5f);
      c -= floorf(c);
      const float x1 = duty * per * .5f - .055f, x0 = x1 - duty * per;
      float x, pt, y = 0;
      if (c < duty) {
        x = x1 - c * per;
        pt = .30f * smooth(.10f, 0, c) - .95f * powf(sat((c - .36f) / (duty - .36f)), 1.4f);
      } else {
        float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = -.28f;
        x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
        pt = lerpM(-.95f, .30f, smooth(.05f, .80f, u));
        y = .045f * sinf(PI * u);
      }
      float side = lerpM(L.fem ? .085f : .105f, lat, st), rx = -.10f * react * q + .03f * react * !q;
      x = lerpM((q == (kind & 1) ? -.005f : .035f) + rx * 2, x, st);
      pt *= st;
      y *= st;
      vec3 d0 = norm(F + R_ * (o * lerpM(.26f, .10f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt);
      float pv = pt < 0 ? .13f : -.06f;
      vec3 at = p + F * x + d0 * pv + R_ * (o * side) + U * y, an = at - d * pv + up * ANKLE;
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + d * .15f;
      (q ? b.upR : b.upL) = up;
      (q ? b.kneeR : b.kneeL) = F + R_ * (o * .10f);
    }
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + U * .5f) * .085f, hd = b.pelvis + b.spine * .36f + U * .305f + F * .03f;
  bool pock = !L.bag && !L.hold && (L.topT == 1 || L.topT == 5) && kind < 3;
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f, a = q ? -sw : sw;
    const bool load = q && (L.bag == 2 || L.bag == 3);
    vec3 sh = ch + b.shR * (o * b.shW), out = R_ * o, h, pm{}, el = -F - U * .35f + out * .35f;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    float fs = a * st;
    h = sh + F * (.055f + (fs > 0 ? .21f : .18f) * fs) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs)) +
        out * (.045f + fat - .03f * std::max(0.f, fs));
    if (sit) {
      h = b.pelvis + F * .33f + out * .11f + U * .10f;
      el = -F * .3f - U + out * .5f;
      pm = -U * .07f;
    }
    if (pock) {
      h = b.pelvis + out * .165f + F * .10f - U * .015f;
      el = -F + out * .8f;
      pm = -out * .07f;
    } else if (idle > .5f && !sit && !L.hold && L.bag < 2) {
      if (kind == 2) {
        h = q ? ch - R_ * .115f + F * .185f - U * .145f : ch + R_ * .085f + F * .165f - U * .205f;
        el = -U + out * .7f + F * .1f;
        pm = -F * .07f;
      }  // arms folded
      else if (kind == 4) {
        h = b.pelvis + out * .19f + U * .07f + F * .04f;
        el = out - F * .5f;
        pm = -out * .07f;
      }  // hands on hips
    }
    if (L.hold == 1 && !q) {
      h = hd - R_ * .150f + F * .015f - U * .060f;
      pm = R_ * .075f - U * .01f;
      el = -U - R_ * .55f + F * .2f;
    }
    if (L.hold == 2 && !q) {
      h = ch - R_ * .13f + F * (.20f + .01f * sw * st) - U * .16f;
      pm = R_ * .07f;
      el = -U - R_ * .3f - F * .3f;
    }
    if (load) {
      h = sh + out * (.075f + fat) - U * .535f + F * (.03f + .06f * fs);
    }
    if (react > .02f) {
      float k = smooth(0, .8f, react) * (load ? .25f : 1);
      h = lerpM(h, sh + F * .33f + U * (.06f + .05f * o) + out * .06f, k);
      if (k > .5f) pm = norm(F + U * .25f) * .07f;
      el = lerpM(el, -U + out * .8f, k);
    }
    // personSkel layers claps, cheers and speech onto these resting arm positions.
    (q ? b.haR : b.haL) = h;
    (q ? b.elbR : b.elbL) = el;
    (q ? b.pmR : b.pmL) = pm;
  }
  Skel k = solveBody(b);
  if (sc != 1)
    for (auto &q : k.j) q = p + (q - p) * sc;
  return k;
}
// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };
static Look citizenLook(Rng &r);
// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
static Look roleLook(int role, Rng &r) {
  Look l = citizenLook(r);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const bool man = !l.fem;
  if (role == RL_ANY) return l;
  l.skinID=uint8_t(role);
  l.bag = l.hold = l.hatT = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = false;
  l.longS = true;
  l.sole = rgb(0x141210);
  if (man && l.hairT == 2) l.hairT = 0;
  const int hair = man ? (l.hairT == 6 ? 0 : l.hairT) : 9;
  switch (role) {
    case RL_COP:
      l.topT = 2;
      l.top = rgb(0x18213a);
      l.pants = rgb(0x141a2c);
      l.baggy = 1.14f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = rgb(0x18213a);
      l.wear = WR_BELT | WR_BADGE | WR_PATCH;
      l.beard = l.beard == 2 ? 0 : l.beard;
      l.hairT = hair;
      l.glasses = r.chance(.25f);
      l.belly = man && r.chance(.3f) ? r.r(.3f, .8f) : 0;
      break;
    case RL_WORKER:
      l.topT = r.chance(.5f) ? 0 : 1;
      l.top = pk({0x6a6f78, 0x4a5d80, 0x7a6a4a, 0x35533a});
      l.top2 = l.top * .8f;
      l.pants = pk({0x3b4d6e, 0x7a5f3a, 0x4a4434});
      l.baggy = 1.35f;
      l.shoeT = 2;
      l.shoe = rgb(0xa8743a);
      l.hatT = 7;
      l.hat = pk({0xd8a818, 0xd8d8d2, 0xc8641c, 0x2f62a8});
      l.wear = WR_VEST;
      l.hairT = hair;
      break;
    case RL_TOURIST:
      l.topT = r.chance(.3f) ? 6 : 0;
      l.longS = false;
      l.top = pk({0xc2703a, 0x3f8aa8, 0xb84a52, 0x5a9a5e, 0xc2a83a, 0x8a5aa0, 0xb8b4a8});
      l.pants = pk({0xa8946a, 0x8a8468, 0x5a6d8e});
      l.baggy = 1.25f;
      l.wear = WR_CAMERA | (r.chance(.6f) ? WR_POUCH : 0) | (r.chance(.6f) && l.topT == 0 ? WR_SHORTS : 0);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.sole = rgb(0xd0ccc0);
      l.hatT = r.chance(.4f) ? 3 : r.chance(.5f) ? 2 : 0;
      l.hat = pk({0xb8ac8a, 0xb84a52, 0x3f6a9a});
      l.bag = r.chance(.4f) ? 1 : 0;
      l.glasses = r.chance(.4f);
      if (man) {
        l.belly = r.r(.2f, .9f);
        l.bulk = r.r(1, 1.15f);
      }
      break;
    case RL_COOK:
      l.topT = 2;
      l.top = rgb(0xb8b4aa);
      l.pants = pk({0x3a3d46, 0x26282e});
      l.trim = pk({0xd2cec4, 0x2a2d35, 0x5a1c20});
      l.baggy = 1.25f;
      l.shoeT = 1;
      l.shoe = rgb(0x17171a);
      l.hatT = r.chance(.6f) ? 8 : 0;
      l.hat = rgb(0xc0bcb2);
      l.wear = WR_APRON;
      l.hairT = hair;
      break;
    case RL_NURSE:
      l.topT = 0;
      l.longS = r.chance(.4f);
      l.top = pk({0x3a7f86, 0x4a78a8, 0x8a5a86, 0x4a8a6a});
      l.top2 = rgb(0xb0aca2);
      l.pants = l.top;
      l.baggy = 1.22f;
      l.shoe = rgb(0xc8c4ba);
      l.sole = rgb(0xc0bcb2);
      l.wear = WR_BADGE;
      l.hairT = hair;
      break;
    case RL_DOORMAN:
      l.topT = 3;
      l.top = pk({0x5a1a20, 0x1c2a4a, 0x23402f});
      l.pants = rgb(0x17181c);
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = l.top;
      l.wear = WR_BRASS;
      l.hairT = hair;
      break;
    case RL_COURIER:
      l.topT = r.chance(.5f) ? 2 : 0;
      l.top = pk({0x2f6a4a, 0x8a3a1c, 0x3a4a7a});
      l.top2 = l.top;
      l.pants = l.topT ? l.top * .7f : rgb(0x26282e);
      l.baggy = 1.2f;
      l.shoe = rgb(0x26262a);
      l.hatT = 2;
      l.hat = l.top;
      l.bag = 4;
      l.bagC = pk({0xc07a1c, 0x24262c, 0x8a2a26});
      l.wear = l.topT ? 0 : WR_SHORTS;
      break;
    default:
      l.topT = 0;
      l.longS = true;
      l.top = pk({0xb0aca2, 0x8aa0b8, 0xb09a9a, 0x9a9ab0});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x343841, 0x4a4434});
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0x2f5a44, 0x6a4a1c});
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x1a1614);
      l.wear = WR_TIE;
      l.hold = r.chance(.3f) ? 1 + r.i(2) : 0;
      l.bag = r.chance(.3f) ? 3 : 0;
      l.bagC = rgb(0x2a1a12);
      l.hairT = hair;
      break;
  }
  return l;
}
// Anybody in the street: mostly private people, now and then somebody at work.
static vec3 worn(vec3 c) {
  const float L = dot(c, vec3{.21f, .72f, .07f});
  return lerpM(vec3{1.02f, 1, .95f} * L, c, .62f) * (L > .30f ? .30f / L + (1 - .30f / L) * .6f : 1.f);
}  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
static Look randomLook(Rng &r) {
  float k = r.f();
  Look l = k > .30f ? citizenLook(r)
                    : roleLook(k < .11f    ? RL_TOURIST
                               : k < .17f  ? RL_CLERK
                               : k < .21f  ? RL_WORKER
                               : k < .24f  ? RL_COURIER
                               : k < .27f  ? RL_NURSE
                               : k < .285f ? RL_COOK
                                           : RL_DOORMAN,
                               r);
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC}) *c = worn(*c);
  return l;
}
static Look citizenLook(Rng &r) {
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  Look l;
  l.style=uint8_t(r.s>>16);
  int sk = r.i(9);
  static const unsigned skin[] = {0xb58666, 0xa2714f, 0x8a5c3d, 0x6a4128, 0x503020, 0xaa7a56, 0x432a1c, 0xbd8f70, 0xb08062};
  l.skin = rgb(skin[sk]);
  bool dark = sk == 3 || sk == 4 || sk == 6;
  l.hair = dark ? pk({0x14100e, 0x1c1411}) : pk({0x1a1210, 0x2c1c12, 0x4a2f1a, 0x8a5f2c, 0x5c2a18});
  l.hat = pk({0x1f3f7d, 0xa82626, 0x202024, 0xc09a34, 0x35533a, 0x5a5e66});
  l.trim = rgb(0xd8d4c8);
  l.shoe = pk({0xd8d4ca, 0x26262a, 0x8a8c90});
  l.bagC = pk({0x24262c, 0x1f3a5c, 0x7a2420, 0x4a4a34});
  l.scale = r.r(.95f, 1.05f);
  l.bulk = r.r(.94f, 1.10f);
  l.hairT = dark ? (r.chance(.25f) ? 2 : r.chance(.3f) ? 7 : r.chance(.4f) ? 3 : 0) : (r.chance(.25f) ? 6 : 0);
  l.beard = r.chance(.2f) ? 1 : r.chance(.15f) ? 2 : r.chance(.35f) ? 3 : 0;
  const vec3 denim = pk({0x3b4d6e, 0x2a3650, 0x47597a, 0x5a6d8e});
  switch (r.i(10)) {
    case 0:
      l.topT = 5;
      l.top = pk({0xb0281f, 0x1b1c22, 0xc07a1c, 0x24407a, 0x8d9096, 0x2f5a44});
      l.pants = denim;
      l.baggy = r.r(1.45f, 1.6f);
      l.shoeT = 2;
      l.shoe = rgb(0xb07a3c);
      l.sole = rgb(0x6a4a2c);
      l.hatT = r.chance(.6f) ? 1 : r.chance(.5f) ? 2 : 0;
      l.bulk += .04f;
      break;  // puffer, denim, boots
    case 1:
      l.topT = 6;
      l.top = pk({0x16376e, 0x7c1a24, 0x1a1a1e, 0x1f5c3c, 0x6a6f78});
      l.pants = r.chance(.7f) ? l.top : rgb(0x1a1a1e);
      l.stripes = true;
      l.baggy = 1.3f;
      l.shoe = rgb(0xe2ded4);
      l.phones = r.chance(.4f);
      l.hatT = l.phones ? 0 : r.chance(.5f) ? 2 : 3;
      break;  // tracksuit
    case 2:
    case 3:
      l.topT = r.chance(.65f) ? 4 : 3;
      l.top = l.topT == 4 ? pk({0x23262f, 0x343841, 0x3b332c, 0x1f2a40}) : pk({0x8a6f4c, 0x26282e, 0x4a4f5a});
      l.pants = l.topT == 4 ? l.top : rgb(0x24262c);
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0xb08a2c, 0x2f5a44});
      l.baggy = 1.12f;
      l.shoeT = 1;
      l.shoe = pk({0x1a1614, 0x3a2416});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 3 : 0;
      l.bagC = pk({0x2a1a12, 0x15151a, 0x5a3a20});
      l.hatT = r.chance(.25f) ? 4 : 0;
      l.hat = l.top * .9f;
      l.hairT = r.chance(.4f) ? 8 : dark ? 3 : 0;
      if (r.chance(.5f)) {
        l.hair = pk({0x77736c, 0x9a968e, 0x4a4643});
        l.belly = r.r(.3f, .9f);
      }
      l.glasses = r.chance(.35f);
      l.hold = l.bag == 3 || r.chance(.4f) ? 0 : 1;
      if (l.bag == 3 && r.chance(.35f)) l.hold = 1;
      break;  // business
    case 4:
      l.topT = 1;
      l.top = pk({0x6a6f78, 0x22242a, 0x7a2424, 0x27405e, 0x3d5a3f, 0xa8752c});
      l.pants = r.chance(.5f) ? denim : pk({0x7a6a4a, 0x3a3d33, 0x26282e});
      l.baggy = 1.5f;
      l.bag = r.chance(.6f) ? 1 : 0;
      l.phones = r.chance(.35f);
      l.hatT = l.phones ? 0 : r.chance(.35f) ? 5 : r.chance(.4f) ? 2 : 0;
      if (l.hatT == 5) l.hat = l.top;
      l.capBack = r.chance(.4f);
      break;  // hoodie
    case 5:
      l.topT = 2;
      l.open = true;
      l.top = pk({0x4a5d80, 0x6a4526, 0x1c1c20, 0x6b2a22, 0x4d5636});
      l.top2 = pk({0xb8b2a4, 0x9c9a94, 0x8a2a26, 0x30333c});
      l.pants = r.chance(.6f) ? pk({0x2a3650, 0x26282e}) : pk({0x7a6a4a, 0x3a3d33});
      l.baggy = r.r(1.15f, 1.45f);
      l.hatT = r.chance(.3f) ? 2 : 0;
      l.hold = r.chance(.35f) ? 2 : 0;
      break;  // open jacket
    case 6:
      l.longS = r.chance(.4f);
      l.top = pk({0x8c2a2a, 0x2c4a78, 0x3a6a4c, 0xb07a24, 0x6a6f78, 0x5a3a6a});
      l.top2 = pk({0xa8a496, 0x26282e});
      l.pants = r.chance(.6f) ? denim : rgb(0x7a6a4a);
      l.baggy = r.r(1.35f, 1.6f);
      l.hatT = r.chance(.5f) ? 2 + r.i(2) : 0;
      l.capBack = r.chance(.5f);
      l.phones = !l.hatT && r.chance(.3f);
      break;  // tee and baggy jeans
    case 7:
      l.topT = 3;
      l.fem = true;
      l.top = pk({0x7c2028, 0x2a2c34, 0x9a7c54, 0x51604a, 0x5b3a55});
      l.pants = pk({0x26282e, 0x2a3650});
      l.baggy = 1.1f;
      l.shoeT = 2;
      l.shoe = pk({0x2a1a12, 0x17171a});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.5f) ? 2 : 4;
      l.bagC = l.bag == 2 ? pk({0xb08a5a, 0xc8c2b2, 0xa83a4c}) : pk({0x5a2a1a, 0x17171a, 0x8a5a2c});
      break;  // woman in a long coat
    case 8:
      l.fem = true;
      l.skirt = true;
      l.topT = r.chance(.5f) ? 2 : 0;
      l.longS = true;
      l.top = pk({0x9c3040, 0x2f5a78, 0xa8926a, 0x3a3d46, 0x6b4a72});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x5a2a30, 0x34507a, 0x6b5a3a});
      l.trim = r.chance(.5f) ? l.skin : pk({0x1c1a1e, 0x3a2c2c});
      l.shoeT = 1;
      l.shoe = pk({0x17171a, 0x5a2420});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 4 : 2;
      l.bagC = pk({0x6a2a20, 0x17171a, 0xa07a4a});
      break;  // skirt
    default:
      l.fem = true;
      l.topT = r.chance(.4f) ? 1 : r.chance(.5f) ? 5 : 0;
      l.top = pk({0xc25a78, 0x4a8a96, 0x8c2a2a, 0x8d9096, 0x5a4a8a, 0x26282e});
      l.pants = pk({0x4c638e, 0x2a3650, 0x26282e});
      l.baggy = r.r(1.05f, 1.3f);
      l.shoe = pk({0xd8d4ca, 0x26262a});
      l.bag = r.chance(.35f) ? 1 : r.chance(.4f) ? 4 : 0;
      l.hold = l.bag != 1 && r.chance(.4f) ? 1 + r.i(2) : 0;
      l.hatT = r.chance(.2f) ? 1 : 0;
      break;
  }  // woman in jeans
  if (l.fem) {
    l.beard = 0;
    l.bulk = r.r(.90f, 1.04f);
    l.scale = r.r(.90f, .98f);
    l.belly = 0;
    static const int HF[] = {1, 1, 4, 5, 9, 2, 1, 5};
    l.hairT = HF[r.i(8)];
    if (l.hairT == 2 && !dark) l.hairT = 1;
    if (l.hatT == 5) l.hatT = 0;
    if (l.hatT) l.hairT = 1;
  } else if (l.topT != 4 && l.topT != 3 && r.chance(.18f)) {
    l.belly = r.r(.6f, 1.1f);
    l.bulk = r.r(1.12f, 1.22f);
  }
  if ((l.topT == 3 || (l.topT == 2 && !l.open)) && r.chance(.45f)) {
    l.wear |= WR_SCARF;
    l.top2 = pk({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24});
  }
  { // Night commuters, courier jackets and dyed hair. Reuse an existing identity, never advance r.
    unsigned id_=faceHash(l); vec3 stripe=rgb(ndColour(id_>>4));
    l.top=lerpM(l.top, (id_&2)?rgb(0x12162b):stripe, (id_&1)?.55f:.22f);
    l.pants=lerpM(l.pants,rgb(0x171933),.47f);
    l.trim=stripe; l.top2=lerpM(l.top2,stripe,.55f);
    if((id_&15)<5)l.hair=lerpM(l.hair,stripe,.58f);
    if(l.bag)l.bagC=lerpM(rgb(0x0d1523),stripe,.18f);
  }
  return l;
}
// A kid on the street: short legs, a schoolkid's get-up, no business bag. girl: pigtails and brighter colours.
static Look kidLook(Rng &r, bool girl) {
  Look l = citizenLook(r);
  l.skinID=SK_JUNIOR;
  l.scale = r.r(.60f, .72f);
  l.bulk = r.r(.86f, .96f);
  l.age = -.4f;  // a youngster
  l.belly = 0;
  l.bag = r.chance(.25f) ? 1 : 0;  // the odd backpack
  l.bagC = rgb(girl ? 0xc85a8a : 0x2a4a8a);
  l.hold = 0;
  l.beard = 0;
  l.glasses = r.chance(.1f);
  l.fem = girl;
  l.open = l.skirt = false;
  l.wear = r.chance(.3f) ? WR_SHORTS : 0;
  l.shoeT = 0;
  l.shoe = rgb(0xd8d4ca);
  l.sole = rgb(0x8a8478);
  l.phones = false;
  l.topT = girl ? (r.chance(.5f) ? 0 : 6) : (r.chance(.55f) ? 6 : 0);
  l.stripes = l.topT == 6 && r.chance(.5f);
  l.longS = girl && r.chance(.4f);
  if (girl) {
    l.top = rgb(r.chance(.5f) ? 0xc25a78 : r.chance(.6f) ? 0xe0b040 : 0x7a9ad4);
    l.pants = r.chance(.5f) ? rgb(0x2a3650) : rgb(0x8a6a9a);
    l.hairT = r.chance(.45f) ? 4 : r.chance(.5f) ? 5 : r.chance(.5f) ? 9 : 1;  // pigtails, bob, bun, long
  } else {
    l.top = rgb(r.chance(.5f) ? 0x3f6ab0 : r.chance(.6f) ? 0x4a8a5a : 0x8a8c90);
    l.pants = r.chance(.5f) ? rgb(0x3b4d6e) : rgb(0x5a5e66);
    l.hairT = r.chance(.4f) ? 6 : r.chance(.5f) ? 7 : 0;  // spiky, short
  }
  l.hatT = r.chance(.2f) ? 2 : 0;
  return l;
}
static const uint32_t HERO_FACE = 1;
// The same physical actor is used in the street, in the venues and in the car.
// Stable head IDs keep a portrait consistent between the different face LODs.
static Look skaterLook() {
  Look l;
  l.skinID=SK_CAST; l.lcRole=C_DEX; l.hero=true;
  l.face=HERO_FACE; l.skin=rgb(0xb67f5a); l.eyes=0x9cceb6; l.age=-.05f;
  l.cut=CT_QUIFF; l.mane=BD_STUBBLE; l.hair=rgb(0x211c23); l.beard=3;
  l.longS=true; l.topT=2; l.open=true;
  l.top=rgb(0x232933); l.top2=rgb(0x3c1b22); l.trim=rgb(0x61e7e5);
  l.pants=rgb(0x211e26); l.baggy=1.04f;
  l.shoeT=2; l.shoe=rgb(0x1c1a21); l.sole=rgb(0x44434a);
  return l;
}

static Look lcLook(int who, uint32_t seed) {
  Look l;
  l.skinID=SK_CAST; l.lcRole=who; l.face=3100+who;
  l.shoeT=2; l.shoe=rgb(0x232129); l.sole=rgb(0x3e3a40);
  l.longS=true; l.topT=2;
  l.pants=rgb(0x23232c); l.top2=rgb(0x161924); l.mane=BD_NONE;
  l.trim=rgb((who>=C_SLEDGE && who<=C_WRENCH)?GANG_COL[who-C_SLEDGE]:0xe5b557);
  switch(who) {
    case C_SLEDGE:
      l.scale=1.075f; l.bulk=1.24f; l.belly=.33f; l.baggy=1.12f;
      l.age=.62f; l.skin=rgb(0x975e49); l.eyes=0xa44920;
      l.hair=rgb(0x938b86); l.cut=CT_CREW; l.mane=BD_FULL; l.beard=2;
      l.top=rgb(0x44332f); l.open=true; l.top2=rgb(0x711f23);
      l.pants=rgb(0x2a292c); l.shoe=rgb(0x2a1c17);
      break;
    case C_VALE:
      l.scale=1.055f; l.bulk=.94f; l.fem=true; l.age=.04f;
      l.skin=rgb(0xe4b89d); l.eyes=0x6292ad; l.hair=rgb(0xd0d5df);
      l.cut=CT_BOB; l.hairT=5;
      l.topT=3; l.top=rgb(0x214686); l.top2=rgb(0x98b9ce);
      l.pants=rgb(0x13182c); l.shoeT=1; l.shoe=rgb(0x0b1120);
      break;
    case C_KILO:
      l.scale=.955f; l.bulk=.94f; l.fem=true; l.age=-.16f;
      l.skin=rgb(0x784c38); l.eyes=0xa87a37; l.hair=rgb(0x141318);
      l.cut=CT_BUZZ; l.hairT=3;
      l.topT=6; l.top=rgb(0x16747f); l.pants=rgb(0x173040);
      l.bag=4; l.bagC=rgb(0x1f2735); l.sole=rgb(0x43888e);
      break;
    case C_SABLE:
      l.scale=.99f; l.bulk=.99f; l.fem=true; l.age=.97f;
      l.skin=rgb(0xa3705a); l.eyes=0xa892c5; l.hair=rgb(0xb8acbd);
      l.cut=CT_BUN; l.hairT=9;
      l.top=rgb(0x231e32); l.top2=rgb(0x463060); l.open=true; l.pants=rgb(0x1a161e);
      break;
    case C_MOTH:
      l.scale=.915f; l.bulk=1.01f; l.fem=true; l.age=-.24f;
      l.skin=rgb(0xda9366); l.eyes=0x83862c; l.hair=rgb(0xaf336b);
      l.cut=CT_TWISTS; l.hairT=6;
      l.topT=2; l.open=true; l.top=rgb(0x9fbe38); l.top2=rgb(0x30311e);
      l.baggy=1.22f; l.pants=rgb(0x403449); l.sole=rgb(0xab6847);
      break;
    case C_WRENCH:
      l.bulk=1.19f; l.scale=1.035f; l.belly=.50f; l.baggy=1.18f; l.age=.43f;
      l.skin=rgb(0xc48a64); l.eyes=0x593321; l.hair=rgb(0x3e2e25);
      l.cut=CT_MOHAWK; l.mane=BD_CIRCLE;
      l.topT=0; l.longS=false; l.top=rgb(0x293740); l.pants=rgb(0x302b2e);
      l.wear=WR_APRON; l.trim=rgb(0x633924); l.shoe=rgb(0x3e261c);
      break;
    case C_BROKER:
      l.scale=1.058f; l.bulk=.965f; l.fem=true; l.age=.29f;
      l.skin=rgb(0xdcb290); l.eyes=0x776b51; l.hair=rgb(0xc8bda2);
      l.cut=CT_BUN; l.hairT=9;
      l.topT=4; l.top=rgb(0x19191e); l.top2=rgb(0x393434); l.pants=rgb(0x17161a);
      l.shoeT=1; l.shoe=rgb(0x100f14); l.sole=rgb(0x2d2017);
      break;
    case C_HOUR: {
      const unsigned variant=seed%10;
      l.face=3700+variant; l.age=.13f+.07f*(variant%4);
      const unsigned tones[5]={0xb58365,0x86563d,0xc58b65,0x654130,0xd3a281};
      l.skin=rgb(tones[variant%5]); l.hair=rgb(variant==5?0x554d47:0x2b221f);
      l.eyes=0x503428; l.cut=(variant%2)?CT_PART:CT_SLICK;
      l.topT=4; l.top=rgb(0x313138); l.top2=rgb(0x818087); l.trim=rgb(0x1a1b1f);
      l.pants=l.top; l.shoeT=1; l.shoe=rgb(0x121217); l.sole=rgb(0x151619);
      break;
    }
  }
  return l;
}

// Keep their old landmarks (Mina's phones, Murray's cab cap, Vic's camera),
// then bring their clothing and kit into the same period as the six crews.
static void lcContacts(Look &l, int who) {
  l.lcRole=who;
  switch(who) {
    case C_MINA:
      l.top=rgb(0x9d244a); l.top2=rgb(0x2a222e); l.hat=rgb(0xd8752e); l.trim=rgb(0x55efcf);
      l.pants=rgb(0x242735); l.shoe=rgb(0xbfb8ab); l.sole=rgb(0x554550);
      break;
    case C_MURRAY:
      l.top=rgb(0x584337); l.hat=rgb(0xd89024); l.top2=rgb(0x635b56); l.trim=rgb(0xffae33);
      break;
    case C_LORRAINE:
      l.top=rgb(0x62223d); l.top2=rgb(0x261b26); l.trim=rgb(0xd39542); l.hair=rgb(0x9b442f);
      l.glasses=false;
      break;
    case C_MO:
      l.top=rgb(0x1b696a); l.trim=rgb(0x67e9be); l.sole=rgb(0x352f3f);
      break;
    case C_VIC:
      l.top=rgb(0x756450); l.trim=rgb(0xb62948); l.hat=rgb(0x251e22); l.top2=rgb(0x262832);
      break;
    case C_CHIP:
      l.top=rgb(0x3b4146); l.hat=rgb(0xc89727); l.trim=rgb(0xfcba35); l.shoe=rgb(0x3e291d);
      break;
    case C_LOTT:
      l.top=rgb(0xbdb9b3); l.pants=l.top; l.trim=rgb(0x995627);
      break;
    case C_BEA:
      l.top=rgb(0x355266); l.trim=rgb(0x71d9de);
      break;
    case C_DOT:
      l.top=rgb(0x6a3449); l.trim=rgb(0xe0b081);
      break;
    case C_FAY:
      l.top=rgb(0x423958); l.trim=rgb(0xbd8da7); l.bagC=rgb(0x634455);
      break;
  }
}

