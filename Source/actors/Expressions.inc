#include "PortraitMould.inc"
#include "PortraitHardware.inc"
// ---- faces in motion ----
struct Mood {  // expression and gestures
  float talk = 0, smile = 0, brow = 0, shut = 0;  // speaking; mouth corners up (or down); brows up (or down); eyes closed
  bool still = false;                              // no blinking, for the unconscious
  int callHand = -1;
  float lcClock = -1;
  float lcJaw = -1;
};
static vec3 gWatch{0, -1e6f, 0}, gLens{0, -1e6f, 0};  // whom people look at when he is near, and where the picture is taken from
static thread_local bool gUnseen = false;  // set while the dead are built ahead of time: nobody is there to be looked at
static float gLensZoom = 1;
// Keep full detail for anything the camera, puddles or a shadow in either view can show.
struct ActorView {
  Cull view{mat4(), true}, mirror{mat4(), true};
  bool active = false, reflect = false;
  vec3 light;
  void begin(const View &v) {
    const auto cam = R.camera(v);
    view = Cull(cam.VP, true);
    int rc[4];
    const float plane = R.mirrorPlane(v.eye, cam.fwd);
    reflect = !R.lite && R.mirrorRect(cam.VP, v.eye, plane, rc);
    if (reflect) {
      mat4 M;
      M.m[5] = -1;
      M.m[13] = 2 * plane;
      mirror = Cull(R.within(cam.VP * M, rc), true);
    }
    R.environment();  // use this picture's light even on a replay cut or a jump in time
    light = norm(vec3{R.sun.x, std::max(R.sun.y, .055f), R.sun.z});
    if (len(light - R.shSun) <= .0005f) light = R.shSun;
    if (R.sunCol.y <= .002f) light = {};
    active = true;
  }
  // Clip the box swept away from the sun, leaving room for the shadow filter and receiver bias.
  static bool misses(const Cull &cu, vec3 c, vec3 h, vec3 sun) {
    float a = 0, b = 1e9f;
    for (int i = 0; i < cu.n; i++) {
      const vec4 &q = cu.p[i];
      const vec3 n{q.x, q.y, q.z};
      const float d = dot(c, n) + q.w + fabsf(q.x) * h.x + fabsf(q.y) * h.y + fabsf(q.z) * h.z, s = dot(n, sun);
      if (s > 0) b = std::min(b, d / s);
      else if (s < 0) a = std::max(a, d / s);
      else if (d < 0) return true;
      if (b < a) return true;
    }
    return false;
  }
  bool off(const Skel &s, bool head) const {
    vec3 lo = s.j[J_HEAD], hi = lo;
    for (int i = head ? J_NECK : 0; i < (head ? J_HEAD : J_N); ++i) {
      const vec3 p = s.j[i];
      lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
      hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
    // .62 m beyond every joint covers clothes, hair and bags. The far moving map spans 350 m.
    const float pad = .62f + (light.y > 0 ? .25f + 700.f / R.SM : 0);
    const vec3 c = (lo + hi) * .5f, h = (hi - lo) * .5f + vec3{pad, pad, pad};
    auto gone = [&](vec3 d) { return misses(view, c, h, d) && (!reflect || misses(mirror, c, h, d)); };
    return gone(light) && (!light.y || len(R.cs[2].sun - light) < 1e-6f || gone(R.cs[2].sun));
  }
};
static ActorView gActorView;
static bool gFacesNow = false;  // wait for every face at once, for single pictures
struct Shelf {                  // heads that were in use lately, close ones and those for the middle distance
  struct Slot {
    Bust b;
    int used = 0;
    Look look;
    std::atomic<int> state{0};  // 0 finished, 1 waits for a helper, 2 a helper is at it
    bool ready() const { return !state.load(std::memory_order_acquire); }
    void make() {
      b.f = whoIs(look);
      if (npcBenchmark(look)&&!paddockLook(look)) BustMaker(b, look, b.q).make();
      else {
        NeonPortrait::author(b, look);
        NeonPortrait::hardware(b, look);
      }
      b.split();
    }
  };
  std::vector<std::unique_ptr<Slot>> s[2];
  Slot scratch;  // A full shelf must not evict an instance still queued for this frame.
  const Mesh *world = nullptr;
  int clock = 0;
  static uint32_t keyOf(const Look &L, int q) {
    uint32_t key = faceMix(faceMix(faceMix(faceHash(L), (uint32_t)L.hatT), (uint32_t)(q * 7 + L.cut * 31 + L.mane * 131)), L.eyes);
    for (float x : {L.top.x, L.top.y, L.trim.x}) key = faceMix(key, (uint32_t)(x * 255));
    if (!npcBenchmark(L)||paddockLook(L)) {
      key = faceMix(faceMix(key, npcKey(L)), (L.glasses | (L.capBack<<1) | (L.phones<<2)));
      for (float x : {L.hat.x,L.hat.y,L.hat.z,L.trim.y,L.trim.z,L.top.z}) key=faceMix(key,(uint32_t)(x*255));
    }
    return key;
  }
  // Two helpers that stay: starting a thread for every head would cost the picture as much as a small head does.
  std::mutex guard;
  std::condition_variable news;
  std::vector<Slot *> order;  // asked for and not begun
  std::vector<std::thread> crew;
  bool quit = false;
  void open() {
    while (crew.size() < 2) crew.emplace_back([this] {
        std::unique_lock<std::mutex> l(guard);
        for (;;) {
          news.wait(l, [&] { return quit || !order.empty(); });
          if (quit) return;
          Slot *p = order.front();
          order.erase(order.begin());
          p->state = 2;
          l.unlock();
          p->make();
          l.lock();
          p->state.store(0, std::memory_order_release);
          news.notify_all();
        }
      });
  }
  void ask(Slot *p) {
    open();
    {
      std::lock_guard<std::mutex> l(guard);
      p->state = 1;
      order.push_back(p);
    }
    news.notify_all();
  }
  void wait(Slot *p) {  // whoever cannot do without it makes it himself, unless a helper has begun
    std::unique_lock<std::mutex> l(guard);
    if (p->state == 1) {
      order.erase(std::find(order.begin(), order.end(), p));
      l.unlock();
      p->make();
      p->state = 0;
    } else
      news.wait(l, [&] { return p->ready(); });
  }
  ~Shelf() {
    {
      std::lock_guard<std::mutex> l(guard);
      quit = true;
    }
    news.notify_all();
    for (auto &t : crew) t.join();
  }
  // The head if it is there. Otherwise a helper starts on it, unless all places are taken by people still in view or so many already wait for the helpers.
  const Bust *find(const Look &L, int q, bool now, int most = 2) {
    const uint32_t key = keyOf(L, q);
    Slot *old = nullptr;
    int busy = 0;
    for (auto &p : s[q]) {
      if (p->b.key == key && p->b.q == q) {
        p->used = clock;
        if (now && !p->ready()) wait(p.get());
        return p->ready() ? &p->b : nullptr;
      }
      if (!p->ready()) busy++;
      else if (!old || p->used < old->used) old = p.get();
    }
    if (!now && busy >= most) return nullptr;
    if (s[q].size() < (q ? 16u : 128u)) {
      s[q].push_back(std::make_unique<Slot>());
      old = s[q].back().get();
    } else if (!old || old->used == clock || (!now && old->used > clock - 3)) {
      if (!now) return nullptr;
      old = &scratch;
    }
    Bust &b = old->b;
    b.cached = !q && old != &scratch;
    b.v.clear();
    b.i.clear();
    b.at.clear();
    b.key = key;
    b.q = q;
    old->used = clock;
    old->look = L;
    if (now) old->make();
    else ask(old);
    return now ? &b : nullptr;
  }
};
static Shelf gShelf;
static const Bust &bustOf(const Look &L, int q) {
  if (q)
    if (const Bust *b = gShelf.find(L, 1, gFacesNow)) return *b;
  return *gShelf.find(L, 0, true);
}
static void expectFace(const Look &L, int q, int most = 2) {  // somebody is coming nearer
  if (!gFacesNow) gShelf.find(L, q, false, most);
}
static float hash1(float x) { return fabsf(fmodf(sinf(x * 12.9898f) * 43758.547f, 1.f)); }
// Only the render thread touches a rigid head's GL data, in the same order as the bodies.
static void placeHead(const Bust &b, const mat4 &X) {
  if (!b.still.i.empty()) {
    b.fixed.commit(b.still);
    b.still = {};
  }
  R.inst(&b.fixed, X);
}
static void drawBust(MB &m, const Bust &b, const mat4 &X, const mat4 &XN, const Mood &md, int seed, mat4 *later, bool street=false, bool watchFace=false) {
  static thread_local std::vector<vec3> D;
  static thread_local std::vector<uint8_t> hot;
  const FaceBasis &B = faces();
  const float t = (md.still ? 0 : md.lcClock>=0 ? md.lcClock:gTime) + seed * 1.37f;  // a face that keeps still may be made by a helper, and looks the same whenever it is made
  // blinks come every few seconds, sometimes in pairs
  float shut = md.shut;
  if (!md.still) {
    const float per = 3.1f + 1.9f * hash1((float)seed), n = floorf(t / per), at = hash1(n + seed) * (per - 1), x = t - n * per - at;
    auto lidAt = [](float x) { return x < 0 || x > .26f ? 0.f : smooth(0, .07f, x) * smooth(.26f, .10f, x); };
    shut = std::max(shut, std::max(lidAt(x), hash1(n * 3.1f + seed) > .8f ? lidAt(x - .34f) : 0.f));
  }
  const float w = md.talk * (.55f + .45f * sinf(t * 2.3f));
  float jaw = b.q ? sat(w * (.45f + .30f * sinf(t * 11.3f) + .25f * sinf(t * 17.9f + 1)) * 1.3f) : 0;
  const float smile = md.smile * (md.smile > 0 ? sat(1.25f - .6f * b.f.mood) : 1.f) + md.talk * .15f * sinf(t * 1.7f), brow = md.brow + md.talk * .45f * sat(sinf(t * 1.9f + 2)) + .12f * sinf(t * .31f);
  if (b.q && md.lcJaw>=0) jaw=md.lcJaw;
  if (b.q) jaw = std::max(jaw, b.f.part * (md.brow < -.3f ? .3f : 1.f));
  auto &o = *m.out;
  const uint32_t base = (uint32_t)o.v.size();
  const bool use = b.cached && (later || gShelf.world == &o);
  if (use) {
    if (later) *later = X;
    else placeHead(b, X);
  }
  const size_t count = use ? b.bend.size() : b.v.size();
  o.v.resize(base + count);
  Vtx *d = o.v.data() + base;
  if (b.q) {
    D.assign(HR * HW, vec3{0, 0, 0});
    const float a = jaw * .17f, ca = cosf(a) - 1, sa = sinf(a);
    for (int r = 0; r < R_HAIR; r++)
      for (int c = -C_BACK; c <= C_BACK; c++) {
        const int k = gid(r, c), ac = abs(c);
        const vec3 p = b.grid[k];
        vec3 e = B.smile.p[r][ac] * smile + B.brow.p[r][ac] * brow;
        if (c < 0) e.z = -e.z;
        if (jaw > 0 && B.jaw[r][ac] > 0) {
          const float x = p.x + .004f, y = p.y + .012f;
          e += vec3{x * ca + y * sa, y * ca - x * sa, 0} * B.jaw[r][ac];
        }
        D[k] = e;
      }
    if (shut > 0)
      for (int c = -C_OUT - 2; c <= C_OUT + 2; c++) {
        const int ac = abs(c);
        if (ac < C_IN) continue;
        const int cc = c < 0 ? -std::min(ac, (int)C_OUT) : std::min(ac, (int)C_OUT);
        const vec3 e = b.eye[c > 0], lo = b.grid[gid(R_LL, cc)], up = b.grid[gid(R_UL, cc)];
        for (int r = R_ULI; r <= R_FOLD; r++) {
          const float g = shut * (r <= R_UL ? 1.f : 1 - (float)(r - R_UL) / (R_FOLD + 1 - R_UL)) * (ac > C_OUT ? .35f : 1.f);
          const vec3 p = b.grid[gid(r, c)];
          vec3 q = p + (lo + vec3{0, .0006f, 0} - up) * g;
          const float l = len(q - e), want = std::max(len(p - e), Sculpt::BALL + .0012f);
          if (ac <= C_OUT) q = e + (q - e) * (lerpM(l, std::max(l, want), 1.f) / l);
          D[gid(r, c)] += q - p;
        }
        D[gid(R_LL, cc)].y += .0006f * shut;
      }
  }
  for (size_t i = 0; i < count; i++) {
    const size_t j = use ? b.bend[i] : i;
    d[i] = b.v[j];
    const int k = b.at[j];
    const vec3 p = b.q ? b.v[j].p + D[k] : b.v[j].p;
    // hair on the head hangs from the head, skin and beard bend with the neck
    const float w = b.neck[k];
    d[i].p = w > 0 ? lerpM(xform(X, p), xform(XN, p), w) : xform(X, p);
    d[i].n = w > .5f ? xdir(XN, b.v[j].n) : xdir(X, b.v[j].n);
  }
  const auto &index = use ? b.bendI : b.i;
  const size_t k0 = o.i.size();
  o.i.resize(k0 + index.size());
  for (size_t i = 0; i < index.size(); i++) o.i[k0 + i] = base + index[i];
  // eyes: the part of each ball that shows between the lids. They wander, and settle on whoever comes near.
  const vec3 ex{X.m[0], X.m[1], X.m[2]}, ey{X.m[4], X.m[5], X.m[6]}, ez{X.m[8], X.m[9], X.m[10]};
  const float sc = std::max(1e-3f, len(ex));
  vec3 look{1, 0, 0};
  float vergence=street?-.006f:.055f;
  {
    const float n = floorf(t / 1.7f), k = smooth(0, .06f, t / 1.7f - n), h0 = hash1(n + seed * 3.7f), h1 = hash1(n + 1 + seed * 3.7f);
    auto dart = [](float h) { return h < .45f ? vec3{1, -.03f, 0} : vec3{1, -.10f + .16f * hash1(h * 91), .55f * (hash1(h * 37) - .5f)}; };
    look = norm(lerpM(dart(h0), dart(h1), k));
    const vec3 w0 = (gUnseen ? vec3{0, -1e6f, 0} : gWatch) - xform(X, {.07f, .015f, 0});
    if (float l = len(w0); l < 3.6f && l > .3f) {
      const vec3 q{dot(w0, ex), dot(w0, ey), dot(w0, ez)}, a = norm(q);
      const float on = smooth(3.6f, 2.8f, l) * smooth(.70f, .82f, a.x) * (hash1(floorf(t / 4.3f) + seed) < .8f);
      look = norm(lerpM(look, a, on));
      // Both pupils track the same point when a pedestrian meets the
      // player's gaze. Use half the local pupil span and distance to focus.
      if(street && !md.still)vergence=lerpM(vergence,-b.eye[1].z*sc/l,on);
    }
    if(watchFace){
      // A dialogue shot sets gWatch to the lens. The performer has already
      // turned toward the listener. Don't roll both irises after the camera.
      // Centre vertically on the resting opening of the lids, not the globe.
      float follow=md.lcClock>=0?.16f:.55f;
      look=norm(vec3{1,clampf(-.05f+follow*look.y,-.122f,.018f),
                       clampf(follow*look.z,-.207f,.207f)});
      vergence=clampf(vergence,-.033f,-.008f);
    }
    if (md.still) look = {1, 0, 0};
  }
  const vec3 look0 = look;
  for (int sd = 0; sd < 2; sd++) {
    const float out_ = vergence * (sd ? 1.f : -1.f);
    const vec3 look = norm(look0 + vec3{-look0.z, 0, look0.x} * out_), gu = norm(projPlane({0, 1, 0}, look)), gr = cross(look, gu);
    const int nu = watchFace?(b.q?30:10):b.q ? (street?20:14) : 5, nv = watchFace?(b.q?14:6):b.q ? 10 : 3;
    const uint32_t e0 = (uint32_t)o.v.size();
    const vec3 e = b.eye[sd];
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        const float s = lerpM(-.30f, 1.26f, (float)j / nv), tq = (float)i / nu, c = lerpM((float)C_IN - .9f, (float)C_OUT + .4f, tq) * (sd ? 1.f : -1.f);
        auto edge = [&](int r) {
          const int c0 = std::max(-C_OUT, std::min(C_OUT - 1, (int)floorf(c))), k = gid(r, c0);
          const float x = c - c0;
          vec3 p = lerpM(b.grid[k], b.grid[k + 1], x);
          if (b.q) p += lerpM(D[k], D[k + 1], x);
          return p;
        };
        vec3 lo = edge(R_LL), hi = edge(R_UL), p = lo + (hi - lo) * s - e, dq = norm(vec3{std::max(p.x, .0020f), p.y, p.z});
        Vtx x;
        x.p = xform(X, e + dq * Sculpt::BALL);
        x.n = xdir(X, dq);
        x.uv = {dot(dq, gr), dot(dq, gu)};
        if(street){
          const float iris=watchFace?.89f:.922f+.048f*((seed&7)/7.f);
          x.uv={x.uv.x*iris,x.uv.y*iris};
        }
        x.c[0] = MB::b8(b.f.iris.x);
        x.c[1] = MB::b8(b.f.iris.y);
        x.c[2] = MB::b8(b.f.iris.z);
        const float ao = street?smooth(1.02f,.37f,s)*.53f+.47f:smooth(1.02f, .50f, s) * .70f + .30f;
        // The eye shader uses this channel for both the lid shadow and the
        // reflected softbox. A full-strength highlight masks the pupil under
        // the additional lights in precincts.
        x.c[3] = MB::b8((watchFace?.47f:1.f)*ao * smooth(-.15f, .15f, s) * smooth(.02f, .20f, tq) * smooth(1.0f, .86f, tq));
        x.m[0] = M_EYE;
        x.m[1] = 40;
        x.m[2] = 0;
        x.m[3] = (uint8_t)(255 * sat(.35f + .4f * b.f.age));
        o.v.push_back(x);
      }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++) {
        const uint32_t k = e0 + j * (nu + 1) + i;
        m.tri(k, k + 1, k + nu + 2);
        m.tri(k, k + nu + 2, k + nu + 1);
      }
  }
  if (b.q && !gUnseen) {  // the inside of the mouth. Night Loop bakes its own jaw liner.
    const uint32_t e0 = (uint32_t)o.v.size();
    auto add = [&](vec3 p, vec3 c, float rough, Mat mt = M_SKIN, vec3 nn = {1, 0, 0}) {
      Vtx x{};
      x.p = xform(X, p);
      x.n = norm(xdir(X, nn));
      x.uv = {p.y * 8 + p.x * 5, p.z * 8};
      x.c[0] = MB::b8(c.x);
      x.c[1] = MB::b8(c.y);
      x.c[2] = MB::b8(c.z);
      x.c[3] = 0;
      x.m[0] = mt;
      x.m[1] = MB::b8(rough);
      o.v.push_back(x);
    };
    const int n = 2 * C_PUP;
    for (int c = -C_PUP; c <= C_PUP; c++) {
      const vec3 lo = b.grid[gid(R_MLI, c)] + D[gid(R_MLI, c)], hi = b.grid[gid(R_MUI, c)] + D[gid(R_MUI, c)];
      const float mid = 1 - powf(fabsf((float)c / C_PUP), 3), in = .016f * mid + .0016f, tuck = .0009f;
      const vec3 wet = b.f.lip * .60f;
      add(lo + vec3{-tuck, 0, 0}, wet, .4f);
      add(lerpM(lo, hi, .4f) - vec3{in, 0, 0}, lerpM(wet * .8f, vec3{.17f, .052f, .046f}, mid), .5f);
      add(hi - vec3{in, -.002f, 0}, lerpM(wet * .7f, vec3{.11f, .032f, .028f}, mid), .6f);
      add(hi - vec3{tuck, 0, 0}, wet * .7f, .5f);
    }
    for (int c = 0; c < n; c++) {
      const uint32_t k = e0 + c * 4;
      for (int j = 0; j < 3; j++) {
        m.tri(k + j, k + j + 4, k + j + 5);
        m.tri(k + j, k + j + 5, k + j + 1);
      }
    }
    if (jaw > .04f) {
      const vec3 mid = b.grid[gid(R_MUI, 0)] + D[gid(R_MUI, 0)], cl = b.grid[gid(R_MUI, -C_PUP)] + D[gid(R_MUI, -C_PUP)], cr = b.grid[gid(R_MUI, C_PUP)] + D[gid(R_MUI, C_PUP)];
      static const float Wd[] = {.0086f, .0067f, .0077f, .0070f}, Dn[] = {0, .0007f, .0002f, .0009f};  // incisors, canine, the first behind it
      for (int sd = -1; sd <= 1; sd += 2) {
        float z0 = 0;
        const float yc = (sd < 0 ? cl : cr).y - mid.y;
        for (int t_ = 0; t_ < 4; t_++) {
          const float zc = z0 + Wd[t_] * .5f;
          z0 += Wd[t_];
          const uint32_t k0_ = (uint32_t)o.v.size();
          for (int i = 0; i < 4; i++)
            for (int k = 0; k < 5; k++) {
              const float u = k * .5f - 1, v = i / 3.f, z = zc + u * Wd[t_] * .497f, side = smooth(.004f, .024f, z), up_ = yc * sat(z / .027f) * sat(z / .027f);
              const float y1 = mid.y + up_ - .0050f + Dn[t_] + .0009f * u * u * u * u + (t_ == 2 ? .0007f * fabsf(u) : 0.f), y0 = mid.y + up_ + .0030f;
              const vec3 p{mid.x - .0040f - 21 * z * z + .0008f * (1 - u * u) - .0006f * v * v, lerpM(y0, y1, v), sd * z};
              add(p, vec3{.60f, .565f, .505f} * (lerpM(.62f, 1.f, v) * lerpM(1.f, .34f, side) * (1 - .22f * u * u * u * u)), .22f, M_PLAIN, vec3{1, -.10f + .15f * (1 - v), sd * (z * 30 + u * .42f)});
            }
          for (int i = 0; i < 3; i++)
            for (int k = 0; k < 4; k++) {
              const uint32_t e = k0_ + i * 5 + k;
              m.tri(e, e + 1, e + 6);
              m.tri(e, e + 6, e + 5);
            }
        }
      }
    }
  }
}

