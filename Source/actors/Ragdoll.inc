// ---- limp bodies -----------------------------------------------------------------
// The joints of a Skel as Verlet particles held together by the length of the bones, with bending limits for knees, elbows and hips.
// start() from whatever pose the body is in; step() until settled(); then rise() and keep stepping until standing().
// Above ground a Doll of rigid pieces does the falling whenever there is one to be had; the particles are for when there is none.
struct Ragdoll;
static bool dollMake(Ragdoll &g, vec3 v, vec3 spin), dollRead(Ragdoll &g, float dt);
static void dollHit(Ragdoll &g, vec3 at, vec3 dv), dollDrop(Ragdoll &g);
static const uint8_t CUTM[33] = {0, 0, 1, 1, 1, 2, 4, 3, 5, 0, 2, 2, 4, 4, 8, 16, 24, 8, 8, 16, 16, 8, 16, 8, 16, 10, 20, 18, 12, 8, 16, 1, 0};
struct Ragdoll {
  int doll = -1;
  uint32_t dollGen = 0;
  vec3 p[J_N], q[J_N];
  float L[33] = {}, t = 0, still = 0, slam = 0, upT = -1;
  int skip = -1, over = -1;
  bool on = false, front = false, wet = false;
  uint32_t vcut = 0;  // severed groups: pairs/hinges of these bits are cut free
  vec3 foot;
  float yaw = 0;
  Skel lie;  // slam: hardest knock so far, m/s. skip: a vehicle that is ignored for the first moments. foot, yaw: where he stands up
  static const int (*bones())[2] {
    static const int C[33][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                                 {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                                 {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
    return C;
  }
  void start(const Skel &k, vec3 v, vec3 spin = {0, 0, 0}, int skipVeh = -1, float dt = 1 / 120.f, bool particlesOnly = false) {
    const int(*C)[2] = bones();
    on = true;
    t = still = slam = 0;
    upT = -1;
    skip = skipVeh;
    over = -1;
    vcut = 0;
    for (int i = 0; i < 33; i++) L[i] = len(k.j[C[i][0]] - k.j[C[i][1]]);
    for (int i = 0; i < J_N; i++) {
      p[i] = k.j[i];
      q[i] = p[i] - (v + cross(spin, k.j[i] - k.j[J_PELVIS])) * dt;
    }
    dollDrop(*this);
    if (skipVeh < 0 && !particlesOnly) dollMake(*this, v, spin);
  }
  void hit(vec3 at, vec3 dv, float dt = 1 / 120.f) {
    const float dm = len(dv);
    if (dm > 16) dv *= 16 / dm;  // clamp the knock: a huge dv rips joints and stretches limbs
    for (int i = 0; i < J_SOL; i++) q[i] -= dv * (dt * (.25f + .75f * expf(-dot(p[i] - at, p[i] - at) * 9)));
    dollHit(*this, at, dv);
    still = 0;
  }  // a knock at a point: dv is the change of speed right there
  vec3 vel(float dt = 1 / 120.f) const { return ((p[0] - q[0]) + (p[1] - q[1])) * (.5f / dt); }
  bool settled() const { return still > .30f || t > 7; }
  bool standing() const { return upT > 1.30f; }
  static uint32_t goreGroup(int j) {
    switch (j) {
      case J_HEAD: case J_LOOK: return GB_HEAD;
      case J_SHL: case J_ELL: case J_HAL: case J_PML: return GB_ARML;
      case J_SHR: case J_ELR: case J_HAR: case J_PMR: return GB_ARMR;
      case J_HIPL: case J_KNL: case J_ANL: case J_SOL: case J_TOEL: return GB_LEGL;
      case J_HIPR: case J_KNR: case J_ANR: case J_SOR: case J_TOER: return GB_LEGR;
    }
    return 0;
  }
  void goreKick(uint8_t bits, vec3 at, vec3 dv, float power) {  // the freed groups fly away from the trunk, so the pieces come apart at once
    if (!bits) return;
    const float dt = 1 / 120.f;
    const vec3 bias = norm(dv + vec3{0, .38f, 0});
    for (int i = 0; i < J_SOL; i++) {
      const uint32_t bit = goreGroup(i);
      if (!(bits & bit)) continue;
      vec3 d = p[i] - at;
      const float l = len(d);
      d = norm(l > .03f ? d / l + bias * .65f + vec3{0, .25f, 0} : bias);
      q[i] -= d * (power * dt);
    }
  }
  void step(float dt) {
    t += dt;
    if (upT >= 0) {
      upT += dt;
      return;
    }
    if (dollRead(*this, dt)) return;
    const int(*C)[2] = bones();
    static const float RAD[J_SOL] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
    const float g2 = 11.2f * dt * dt, vmax = 45 * dt;
    wet = false;
    for (int i = 0; i < J_SOL; i++) {
      vec3 v = (p[i] - q[i]) * .9992f;
      float l = len(v), wy = waterY(p[i].x, p[i].z);
      if (l > vmax) v *= vmax / l;
      bool w = p[i].y < wy;
      if (w) {
        v *= .955f;
        wet = true;
      }
      if (l > RAD[i] * .8f && l > .02f) {
        float r = W.ray(p[i], v / l, l + RAD[i], true);
        if (r < l) v *= std::max(0.f, r - RAD[i] * .5f) / l;
      }
      q[i] = p[i];
      p[i] += v + vec3{0, w ? g2 * sat((wy - p[i].y) * 3) * .8f - g2 * .35f : -g2, 0};
    }
    auto apart = [&](int a, int b, float m) {
      vec3 d = p[b] - p[a];
      float l = len(d);
      if (l < m && l > 1e-5f) {
        d *= .5f * (l - m) / l;
        p[a] += d;
        p[b] -= d;
      }
    };
    auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
      float e = lim - dot(p[k] - (p[a] + p[c]) * .5f, f);
      if (e > 0) {
        p[k] += f * (e * .4f);
        p[a] -= f * (e * .2f);
        p[c] -= f * (e * .2f);
      }
    };  // knees bend forward, elbows back
    auto grp = [](int j) {
      switch (j) {
        case J_HEAD: case J_LOOK: return 1;
        case J_SHL: case J_ELL: case J_HAL: return 2;
        case J_SHR: case J_ELR: case J_HAR: return 4;
        case J_HIPL: case J_KNL: case J_ANL: case J_TOEL: return 8;
        case J_HIPR: case J_KNR: case J_ANR: case J_TOER: return 16;
      }
      return 0;
    };
    auto cutp = [&](int a, int b) {  // cut only the attachment; bones inside the severed group stay solved so the limb stays a rigid chain
      const uint32_t ga = grp(a), gb = grp(b);
      return ((ga | gb) & vcut) && ga != gb;
    };
    for (int it = 0; it < 9; it++) {
      for (int i = 0; i < 33; i++) {
        if (cutp(C[i][0], C[i][1])) continue;
        vec3 &a = p[C[i][0]], &b = p[C[i][1]];
        vec3 d = b - a;
        float l = len(d);
        if (l < 1e-5f) continue;
        d *= .5f * (l - L[i]) / l;
        a += d;
        b -= d;
      }

      vec3 up = p[J_CHEST] - p[J_PELVIS], f = norm(cross(up, p[J_HIPR] - p[J_HIPL])), fc = norm(cross(p[J_NECK] - p[J_CHEST], p[J_SHR] - p[J_SHL]));
      if (!cutp(J_HIPL, J_KNL)) hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
      if (!cutp(J_HIPR, J_KNR)) hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
      if (!cutp(J_SHL, J_ELL)) hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
      if (!cutp(J_SHR, J_ELR)) hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
      for (int q_ : {(int)J_HIPL, (int)J_HIPR}) {
        if (cutp(q_, q_ + 1)) continue;
        float e = -.17f - dot(p[q_ + 1] - p[q_], f);
        if (e > 0) {
          p[q_ + 1] += f * (e * .5f);
          p[J_PELVIS] -= f * (e * .3f);
        }
      }  // hips do not fold backwards
      if (!cutp(J_HIPL, J_ANL)) apart(J_HIPL, J_ANL, .36f);
      if (!cutp(J_HIPR, J_ANR)) apart(J_HIPR, J_ANR, .36f);
      if (!cutp(J_CHEST, J_KNL)) apart(J_CHEST, J_KNL, .32f);
      if (!cutp(J_CHEST, J_KNR)) apart(J_CHEST, J_KNR, .32f);
      if (!cutp(J_CHEST, J_ANL)) apart(J_CHEST, J_ANL, .50f);
      if (!cutp(J_CHEST, J_ANR)) apart(J_CHEST, J_ANR, .50f);
      if (!cutp(J_ANL, J_ANR)) apart(J_ANL, J_ANR, .16f);
      if (!cutp(J_KNL, J_KNR)) apart(J_KNL, J_KNR, .16f);
      if (!cutp(J_SHL, J_HAL)) apart(J_SHL, J_HAL, .22f);
      if (!cutp(J_SHR, J_HAR)) apart(J_SHR, J_HAR, .22f);
      if (!cutp(J_HEAD, J_HAL)) apart(J_HEAD, J_HAL, .17f);
      if (!cutp(J_HEAD, J_HAR)) apart(J_HEAD, J_HAR, .17f);
      if (!cutp(J_CHEST, J_HAL)) apart(J_CHEST, J_HAL, .19f);
      if (!cutp(J_CHEST, J_HAR)) apart(J_CHEST, J_HAR, .19f);
      if (!cutp(J_PELVIS, J_HAL)) apart(J_PELVIS, J_HAL, .2f);
      if (!cutp(J_PELVIS, J_HAR)) apart(J_PELVIS, J_HAR, .2f);
      if (!cutp(J_HEAD, J_KNL)) apart(J_HEAD, J_KNL, .24f);
      if (!cutp(J_HEAD, J_KNR)) apart(J_HEAD, J_KNR, .24f);
    }
    const Vehicle *near[4];
    int nn = 0;
    for (auto &c : cars.v)
      if (nn < 4 && c.on && !((c.id == skip || c.id == over) && t < .5f) && carNear(c, p[0], 1.3f)) near[nn++] = &c;
    float fast = 0;
    for (int i = 0; i < J_SOL; i++) {  // contacts change the speed only by the impact, never by the push out
      vec3 &a = p[i], v = a - q[i], pn;
      float rd = RAD[i];
      Ground g = W.ground(a.x, a.z, a.y + .35f);
      int ramp = g.n.y < .999f ? g.id : -1;
      if (ramp < 0 && g.y > a.y - rd + .13f) g = W.ground(a.x, a.z, a.y - rd + .13f);
      auto touch = [&](vec3 nn_, float mu, vec3 cv) {
        v -= cv;
        float vn = dot(v, nn_);
        if (vn < 0) {
          slam = std::max(slam, -vn / dt);
          vec3 vt = v - nn_ * vn;
          float l = len(vt), cut = mu * (g2 - vn);
          v = vt * (l > cut ? 1 - cut / l : 0) - nn_ * (vn * .18f);
        }
        v += cv;
      };
      if (g.y + rd > a.y) {
        a.y = g.y + rd;
        touch(g.n, .55f, {0, 0, 0});
      }
      vec3 b = a;
      b.y -= rd;
      if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
        a.x = b.x;
        a.z = b.z;
        touch(pn, .3f, {0, 0, 0});
      }
      for (int k = 0; k < nn; k++)
        if (float dp = carBall(*near[k], a, rd, pn); dp > 0) {
          const vec3 cv = carVel(*near[k], a) * dt;
          a += pn * std::min(dp, .02f + std::max(0.f, dot(cv - v, pn)));
          touch(pn, .35f, cv);
        }  // eased out of a body he lies in: the bones would turn a jump into speed
      q[i] = a - v;
      fast = std::max(fast, dot(v, v));
    }
    still = sqrtf(fast) < .55f * dt || (t > 1.3f && dot(vel(), vel()) < .3f * .3f) ? still + dt
            : wet && t > 1.2f                                                      ? still + dt * .5f
                                                                                   : std::max(0.f, still - dt);
    p[J_SOL] = p[J_ANL];
    p[J_SOR] = p[J_ANR];
    p[J_PML] = p[J_HAL];
    p[J_PMR] = p[J_HAR];
  }
  void rise() {  // on his back he sits up towards his feet, on his face he pushes himself up
    lie = raw();
    dollDrop(*this);
    upT = 0;
    vec3 up = p[J_CHEST] - p[J_PELVIS], f = cross(up, p[J_HIPR] - p[J_HIPL]), h = flat(up);
    front = f.y < 0;
    if (len(h) < .08f) h = flat(front ? f : -f);
    if (len(h) < .01f) h = {1, 0, 0};
    h = norm(h);
    yaw = front ? atan2f(h.z, h.x) : atan2f(-h.z, -h.x);
    foot = p[J_PELVIS] + (front ? h * -.02f : h * -.42f);
    foot.y = p[J_PELVIS].y;
    vec3 n;
    W.collide(foot, .3f, .4f, 1.6f, n);
    for (auto &c : cars.v)
      if (carNear(c, foot, .5f))
        if (float d = carBall(c, foot + vec3{0, .5f, 0}, .32f, n); d > 0 && n.y < .7f) foot += norm(flat(n)) * d;
    foot.y = std::max(W.ground(foot.x, foot.z, p[J_PELVIS].y + .45f).y, carsGround(foot, p[J_PELVIS].y + .25f, nullptr));
  }
  Skel raw() const {
    Skel k;
    memcpy(k.j, p, sizeof k.j);
    return k;
  }
  Skel skel(const Look &l) const {
    if (upT < 0) return raw();
    return blendSkel(lie, clipSkel(foot, yaw, front ? CL_UPFRONT : CL_UPBACK, upT + .06f, l), smooth(0, .42f, upT));
  }
};

// ---- the pose of a passer-by, a policeman or anybody else in Snap::npc -----------
// COWER and HANDSUP: a is how far into it, 0..1. RUN: b > 0 throws the arms up in panic. AIM: a pitch of the gun, b recoil 0..1. PUNCH: a seconds into it, b 0
// jab, 1 cross, 2 hook, 3 kick, 4 bat. FALLEN: lying still, a varies it. The phase of anyone faster than a walk advances by speed * dt * TAU / strideOf(speed).
#include "actors/RescueMotion.inc"
static Skel npcSkel(const NpcS &n, const Look &l, const Snap &s) {
  if(RescueMotion::service(n.pose))return RescueMotion::pose(n,l,s.t);
  static const Clip *hits[] = {&CL_JAB, &CL_CROSS, &CL_HOOK, &CL_KICK, &CL_BAT};
  Move m;
  m.phase = n.phase;
  m.speed = n.speed;
  switch (n.pose) {
    case PK_RAGDOLL: {
      int i = (int)(n.a + .5f);
      if (i >= 0 && i < RAG_ALL) return s.rag[i].k;
      break;
    }
    case PK_COWER: {
      PoseKey k = keyAt(CL_COWER, n.a);
      k.v[KP_Y] += .008f * sinf(s.t * 17 + n.id);
      return sized(solveBody(poseBody(n.p, n.yaw, k, l)), n.p, l.scale);
    }
    case PK_HANDSUP:
      return clipSkel(n.p, n.yaw, CL_HANDSUP, .5f + .5f * sinf(s.t * .9f + n.id), l);
    case PK_FALLEN:
      return clipSkel(n.p, n.yaw, CL_FALLEN, n.a, l);
    case PK_PUNCH:
      return clipSkel(n.p, n.yaw, *hits[std::max(0, std::min(4, (int)(n.b + .5f)))], n.a, l, 1);
    case PK_SIT:
      return walkSkel(n.p, n.yaw, n.phase, 0, n.react, n.cheer, true, l, n.id);
    case PK_RUN: {
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      if (n.b > .05f)
        for (int q = 0; q < 2; q++) {
          vec3 f = yawDir(n.yaw), o = cross(f, vec3{0, 1, 0}) * (q ? 1.f : -1.f), sh = shoulderAt(b, q);
          reachTo(b, q, sh + f * .16f + vec3{0, .34f + .05f * sinf(s.t * 14 + q * 2 + n.id), 0} + o * .10f, o - vec3{0, .5f, 0}, n.b);
        }
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_AIM: {
      m.crouch = n.cheer;
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      vec3 f = yawDir(n.yaw);
      aimPose(b, f * cosf(n.a) + vec3{0, sinf(n.a), 0}, false, 1, n.b);
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_SEX: {
      const vec3 U{0, 1, 0}, fA = yawDir(n.yaw), rt = cross(fA, U);
      const float th = sinf(n.a), s = l.scale;
      BodyIn b;
      b.shW = l.fem ? .158f : .185f;
      b.shR = rt;
      if (n.b < .5f) {  // doggy: on all fours, chest low, facing away from him
        const vec3 P = n.p + U * (.55f * s) + fA * (th * .05f * s);
        b.pelvis = P;
        b.up = U;
        b.spine = norm(U * (.45f + th * .05f) + fA * (.85f + th * .08f));  // torso pitched forward, chest near the ground
        b.look = norm(fA * .9f - U * .35f);
        b.hipR = rt;
        b.haL = P + fA * (.38f * s) - U * (.55f * s) + rt * (.19f * s);  // palms planted just under her shoulders
        b.haR = P + fA * (.38f * s) - U * (.55f * s) - rt * (.19f * s);
        b.elbL = norm(-fA * .35f + rt * .9f - U * .15f);  // elbows bend out and back, arms bracing under her
        b.elbR = norm(-fA * .35f - rt * .9f - U * .15f);
        b.anL = P - fA * (.30f * s) - U * (.55f * s) + rt * (.14f * s);  // knees down behind her, shins flat
        b.anR = P - fA * (.30f * s) - U * (.55f * s) - rt * (.14f * s);
        b.toeL = b.anL - fA * .12f;
        b.toeR = b.anR - fA * .12f;
        b.upL = b.upR = U;
        b.kneeL = b.kneeR = norm(-U * .7f + fA * .4f);
      } else {  // missionary: on her back, legs up around his hips
        const vec3 P = n.p + U * (.13f * s) + fA * (th * .03f * s);
        b.pelvis = P;
        b.up = U;
        b.spine = norm(-fA * .96f + U * .10f);
        b.look = U;
        b.hipR = rt;
        b.haL = P - fA * (.52f * s) + rt * (.42f * s) - U * (.10f * s);
        b.haR = P - fA * (.52f * s) - rt * (.42f * s) - U * (.10f * s);
        b.elbL = norm(rt * .5f - U * .9f + fA * .15f);  // elbows drop to the ground, arms lie beside her head
        b.elbR = norm(-rt * .5f - U * .9f + fA * .15f);
        b.anL = P + fA * (.48f * s) + U * (.34f * s) + rt * (.16f * s);
        b.anR = P + fA * (.48f * s) + U * (.34f * s) - rt * (.16f * s);
        b.toeL = b.anL + fA * .10f + U * .08f;
        b.toeR = b.anR + fA * .10f + U * .08f;
        b.upL = b.upR = U;
        b.kneeL = b.kneeR = norm(U * .6f + fA * .5f);
      }
      return sized(solveBody(b), n.p, s);
    }
    default:
      break;
  }
  return walkSkel(n.p, n.yaw, n.phase, n.speed, n.react, n.cheer, false, l, n.id);
}
