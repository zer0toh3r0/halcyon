// ---- particles, tyre marks and everything else that glows, smokes or splashes ----
struct Particle {
  vec3 p, v;
  float life, max, s0, s1;
  vec3 c;
  float a;
  int kind;
  float grav, drag, rot;
};
// What a surface is to somebody who shoots at it or saws it.
enum Stuff { HIT_STONE, HIT_METAL, HIT_GLASS, HIT_WOOD, HIT_DIRT, HIT_LEAF };
static int stuffOf(int mat) {
  switch (mat) {
    case M_METAL:
    case M_CARPAINT:
    case M_FENCE:
    case M_CORRUGATE:
      return HIT_METAL;
    case M_WINDOW:
    case M_SHOPWIN:
    case M_PANE:
    case M_SCREEN:
      return HIT_GLASS;
    case M_WOOD:
    case M_PLY:
      return HIT_WOOD;
    case M_GRASS:
      return HIT_DIRT;
    case M_LEAF:
    case M_CLOTH:
      return HIT_LEAF;
    default:
      return HIT_STONE;
  }
}
struct Fx {
  enum { DROP, VAPOUR, SPARK, LEAF, JET, SHEET, FLAME, MARK, SHADE, CRUMBS, STAR };  // matches the particle shader
  std::vector<Particle> ps;
  Rng r{321};
  float acc[16] = {};
  int ripI = 0;
  float trail = 0;
  struct Quad {
    float d;
    PartV v[4];
  };
  std::vector<Quad> qs;
  std::vector<std::pair<float, int>> ord;
  void add(vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, int kind, float grav, float drag = 0) {
    if (ps.size() < 5200) ps.push_back({p, v, life, life, s0, s1, c, a, kind, grav, drag, r.r(0, 6)});
  }
  void spray(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    for (int i = 0; i < n; i++)
      add(p + r.dir() * .05f, dir + r.dir() * sp * r.r(.3f, 1), life * r.r(.5f, 1), s * r.r(.6f, 1.2f), s * 1.8f, c, a, kind, grav, .8f);
  }
  void ripple(float x, float z) {
    R.rip[ripI & 7] = {x, z, 0, 1};
    ripI++;
  }

  // ---- effects other systems ask for ----
  // Each request goes into a log with its moment and its own random seed, so that the cinematic replay shows the same sparks again.
  enum Ask { A_BURST, A_SMOKE, A_FIRE, A_SPARKS, A_SHARDS, A_SPLASH, A_BOOM, A_FLASH, A_TYRE, A_DUST, A_EXHAUST, A_WAKE, A_CHIPS, A_WRECK, A_PLUME, A_TRAIL, A_BACK, A_STREAM, A_SHEAR };
  struct Call {
    float t;
    int what, n, kind;
    uint32_t seed;
    vec3 a, b, c;
    float x, y, z, w, u;
  };
  static const int LOG = 16384;
  std::vector<Call> log;
  long asked = 0;
  float live = -1, shown = -1, at = 0;
  bool past = false;
  std::vector<Particle> kept;  // live: newest moment simulated; at: the moment being simulated; past: a replay is running and the live particles are kept aside
  struct Glow {
    vec3 p, c;
    float r, t, life;
  };
  std::vector<Glow> glow;  // light thrown by fire
  void ask(Ask what, vec3 a, vec3 b, float x = 0, float y = 0, float z = 0, int n = 0, vec3 c = {0, 0, 0}, float w = 0, float u = 0, int kind = 0) {
    if (past) return;
    if (log.empty()) log.resize(LOG);
    Call q{gTime, what, n, kind, (uint32_t)asked * 7919u + 17u, a, b, c, x, y, z, w, u};
    log[asked++ % LOG] = q;
    run(q);
  }
  void burst(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    ask(A_BURST, p, dir, sp, a, s, n, c, life, grav, kind);
  }
  void smoke(vec3 p, vec3 v, float size, float dark, float life) { ask(A_SMOKE, p, v, size, dark, life); }  // one puff. dark: 0 steam .. 1 burning oil
  void fire(vec3 p, vec3 v, float size, float life) { ask(A_FIRE, p, v, size, life); }                      // one tongue of flame
  void sparks(vec3 p, vec3 v, int n) { ask(A_SPARKS, p, v, 0, 0, 0, n); }
  void shards(vec3 p, vec3 v, int n) { ask(A_SHARDS, p, v, 0, 0, 0, n); }  // broken glass
  void splash(vec3 p, float power, vec3 v = {0, 0, 0}) {
    ask(A_SPLASH, p, v, power);
    for (int i = 0; i < (int)(7 * power); i++) foam(p + vec3{r.r(-1, 1), 0, r.r(-1, 1)} * (.4f + .8f * power), r.r(.3f, .7f) * (.5f + .5f * power), .30f);
  }  // v: how fast it came in
  void explode(vec3 p, float power) {
    ask(A_BOOM, p, {0, 0, 0}, power);
    mark(p, {0, 0, 0}, 0, .9f, SF_ASPHALT, 2.4f * power);
  }
  void flash(vec3 p, vec3 d) { ask(A_FLASH, p, d); }  // gun muzzle
  void chips(vec3 p, vec3 n, vec3 col, int kind, float k) { ask(A_CHIPS, p, n, k, 0, 0, 0, col, 0, 0, kind); }  // a surface hit by something small. kind: a Stuff
  void wreck(vec3 p, vec3 n, vec3 col, float k) { ask(A_WRECK, p, n, k, 0, 0, 0, col); }                         // a wall blown in: dust and grit out of the hole
  void plume(vec3 p, vec3 v, vec3 col, float size, float life) { ask(A_PLUME, p, v, size, life, 0, 0, col); }  // one rolling cloud of a falling house
  void contrail(vec3 p, vec3 d, bool lit) { ask(A_TRAIL, p, d, lit); }
  void backblast(vec3 p, vec3 d) { ask(A_BACK, p, d); }
  void stream(vec3 p, vec3 v, vec3 col, int kind, float k) { ask(A_STREAM, p, v, k, 0, 0, 0, col, 0, 0, kind); }  // what a saw throws
  // Moving impacts leave a swept, tapered footprint. Marks are world-space
  // history, not part of particle resimulation. Never consume a gameplay seed.
  void impactFan(vec3 p,vec3 dir,float speed,bool augmented) {
    if(past || speed<4 || len2(flat(dir))<.01f)return;
    const vec3 axis=norm(flat(dir)),across={-axis.z,0,axis.x};
    const float energy=sat((speed-4)/18);
    ask(A_SHEAR,p,axis,energy,augmented?1.f:0.f);
    Rng q(0x59d9a1u+uint32_t(asked)*313u);
    const float floorY=W.ground(p.x,p.z,p.y+.35f).y;
    if(marks.empty())marks.resize(MARKS);
    auto streak=[&](vec3 at,vec3 heading,float length,float width,float strength){
      const float y=W.ground(at.x,at.z,floorY+.38f).y;
      if(fabsf(y-floorY)>.33f)return;
      at.y=y+.013f;
      Mark m{};
      const vec3 t=norm(heading);
      m.a=at-t*length;m.b=at+t*length;
      m.sa=vec3{-t.z,0,t.x}*width;m.sb=m.sa*q.r(.28f,.83f);
      m.ka=strength;m.kb=strength*q.r(.57f,.87f);
      m.t=gTime;m.kind=7;m.disc=true;
      marks[marked++%MARKS]=m;
    };
    float reach=1.35f+energy*3.25f;
    for(int branch=-1;branch<=1;branch++) {
      const vec3 f=axis+across*(branch*q.r(.31f,.68f));
      for(int j=0;j<6;j++){
        float a=(j+q.r(.05f,.91f))/6.f;
        vec3 c=p+f*(a*a*reach)+across*q.r(-.13f,.13f);
        float w=q.r(.04f,.135f)*(1.33f-a);
        streak(c,f+across*q.r(-.17f,.17f),w*(1.55f+energy),w,q.r(.68f,1.f));
      }
    }
  }
  // Gate secondary calls from the same ragdoll. Let the moving drops carry
  // the shape. Dense red fog hides the articulated break and wheel contact.
  void blood(vec3 p, vec3 d, float k) {
    static float bloodT = -1e9f;
    static vec3 bloodP;
    if (gTime - bloodT < .45f && len(p - bloodP) < 2.5f) return;  // the many calls of one hit are one burst
    bloodT = gTime;
    bloodP = p;
    const float s = clampf(k, .2f, 12.f), q = sqrtf(s);
    const vec3 red{.29f, .006f, .009f};
    d = len(d) > .01f ? norm(d) : vec3{0, 1, 0};
    burst(p + d * .08f, d * .75f, (int)(4 + 1.25f * s), 1.7f + .17f * s, red, .34f, .105f + .037f * q, VAPOUR, .45f, .42f + .048f * s);
    burst(p, d * .25f, (int)(3 + .68f * s), 2.8f + .18f * s, red, .28f, .07f + .029f * q, VAPOUR, .70f, .52f + .052f * s);
    burst(p, d * (2.0f + .25f * s) + vec3{0, .9f, 0}, (int)(4 + 3 * s), 3.6f + .20f * s, red * 1.08f, 1.f, .012f + .003f * q, DROP, 9.8f, .75f + .06f * s);
    burst(p, norm(d + vec3{0, .6f, 0}) * 1.4f + vec3{0, .5f, 0}, (int)(2 + 2 * s), 2.6f, red, 1.f, .017f + .0045f * q, DROP, 9.8f, 1.0f);
  }
  void bloodMark(vec3 p, vec3 n, float r, float k) {
    if (past || n.y < .55f || r <= .01f) return;
    if (marks.empty()) marks.resize(MARKS);
    Mark m;
    const float y = W.ground(p.x, p.z, p.y + .35f).y + .02f;
    m.a = {p.x - r, y, p.z};
    m.b = {p.x + r, y, p.z};
    m.sa = m.sb = {0, 0, r};
    m.ka = m.kb = clampf(k, .2f, 1.f);
    m.t = gTime;
    m.kind = 7;
    m.disc = true;
    m.n = {0, 1, 0};
    m.end = 1e9f;
    marks[marked++ % MARKS] = m;
  }
  // Something left on a wall: r metres wide, on the surface at p that looks along n. kind: 3 soot, 5 a pale scar, 6 a dark hole.
  void pock(vec3 p, vec3 n, float r_, float k, int kind) {
    if (past) return;
    vec3 u = norm(cross(fabsf(n.y) > .9f ? vec3{1, 0, 0} : vec3{0, 1, 0}, n)), w = cross(n, u);
    score(p - u * r_, p + u * r_, n, w * r_, k, kind, true);
  }
  void score(vec3 a, vec3 b, vec3 n, vec3 half, float k, int kind, bool disc = false) {  // a cut from a to b, half: half its width
    if (past) return;
    if (marks.empty()) marks.resize(MARKS);
    Mark m;
    m.a = a + n * .012f;
    m.b = b + n * .012f;
    m.sa = m.sb = half;
    m.ka = m.kb = k;
    m.t = gTime;
    m.kind = kind;
    m.disc = disc;
    m.n = n;
    marks[marked++ % MARKS] = m;
  }
  void wipe(vec3 c, float R_) {  // the wall they were on is gone
    for (long i = std::max(0L, marked - MARKS); i < marked; i++) {
      Mark &m = marks[i % MARKS];
      if (m.n.y < .7f && m.end > gTime && len((m.a + m.b) * .5f - c) < R_) m.end = gTime;
    }
  }
  void tyre(vec3 p, vec3 v, float k, int surf) {
    ask(A_TYRE, p, v, k, surf == SF_GRASS || surf == SF_DIRT ? 1 : 0);
  }  // smoke off a sliding tyre, or dirt thrown up
  void dust(vec3 p, vec3 v, float k) { ask(A_DUST, p, v, k); }
  void exhaust(vec3 p, vec3 v, float k) { ask(A_EXHAUST, p, v, k); }
  void wake(vec3 p, vec3 v, float half) {
    ask(A_WAKE, p, v, half);
    vec3 d = norm(v), s{-d.z, 0, d.x};
    for (float q : {-1.f, 1.f}) foam(p + s * (q * half * r.r(.9f, 1.5f)) - d * r.r(0, 1.4f), r.r(.25f, .6f), .17f);
    foam(p - d * r.r(.6f, 2.2f) + s * (half * r.r(-.8f, .8f)), r.r(.4f, .9f), .11f);
  }                                                                                              // something ploughing through water at the surface
  void foam(vec3 p, float rad, float k) { mark(p + vec3{0, .02f, 0}, p, 0, k, SF_WATER, rad); }  // a patch of white water, gone after a few seconds
  void litter(vec3 p, float rad, float k, vec3 col) {
    if (past) return;
    mark(p, col, 0, k, SF_ASPHALT, rad);
    Mark &m = marks[(marked - 1) % MARKS];
    m.kind = 4;
    m.sb = col;
  }  // glass and bits of trim left lying where something was hit; col: its paint
  void geyser(vec3 p) {
    spout.push_back({p, gTime});
    if (spout.size() > 12) spout.erase(spout.begin());
  }  // a broken hydrant
  void run(const Call &q) {
    Rng keep = r;
    r = Rng(q.seed);
    vec3 p = q.a, v = q.b;
    float k = q.x;
    switch (q.what) {
      case A_SHEAR: {
        // One replay event generates two opposing fans with correlated velocity,
        // thick leading drops and a finer, quicker spray on the trailing edge.
        const vec3 side={-v.z,0,v.x},up={0,1,0};
        const int count=6+int(k*6);
        for(int i=0;i<count;i++){
          const float t=r.r(0,1), sideSpeed=(i&1?1.f:-1.f)*r.r(1.2f,4.7f);
          const vec3 lead=p+side*(sideSpeed*.032f)+up*r.r(-.15f,.23f);
          const vec3 flow=v*(i%4?t*(4.4f+5.9f*k):-r.r(.6f,3.8f))+side*sideSpeed+up*r.r(.9f,4.35f+k);
          for(int j=0;j<7;j++){
            float s=(1.f-j*.119f)*r.r(.012f,.026f);
            add(lead+r.dir()*.056f,flow*(1.f-.071f*j)+r.dir()*(.32f+.12f*j),r.r(.38f,.76f),
                s,s*.48f,vec3{.37f,.006f,.009f}*r.r(.42f,1.3f),1,DROP,9.81f,.46f);
          }
          if(q.y>0 && i<5)add(lead,flow*.78f,.15f,.008f,.002f,{1.f,.51f,.2f},.84f,SPARK,8.f);
        }
        break;
      }
      case A_BURST:
        spray(p, v, q.n, q.x, q.c, q.y, q.z, q.kind, q.u, q.w);
        break;
      case A_SMOKE: {
        float g = 1 - q.y * .93f;
        add(p, v, q.z, q.x * .34f, q.x, vec3{g, g * .985f, g * .96f}, lerpM(.26f, .60f, q.y), VAPOUR, -.35f, .75f);
        break;
      }
      case A_FIRE:
        add(p, v, q.y, q.x * .7f, q.x * .28f, {1, .62f, .22f}, .9f, FLAME, -2.2f, .9f);
        shine(p + vec3{0, .3f, 0}, vec3{3.4f, 1.5f, .45f} * std::min(1.6f, q.x + .3f), 5 + 5 * q.x, .22f);
        break;
      case A_SPARKS: {
        float l = len(v);
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * .04f, v * r.r(.15f, .75f) + r.dir() * r.r(.6f, 2.2f + l * .22f) + vec3{0, r.r(.2f, 1.6f + l * .05f), 0}, r.r(.12f, .62f),
              r.r(.003f, .007f), .002f, {9, 5.2f, 2}, 1, SPARK, 9, .7f);
        break;
      }
      case A_SHARDS:
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * r.r(0, .25f), v * r.r(.3f, .8f) + r.dir() * r.r(.5f, 3.4f) + vec3{0, r.r(0, 1.6f), 0}, r.r(.7f, 1.6f), r.r(.006f, .017f),
              r.r(.006f, .014f), {.74f, .92f, .95f}, .92f, DROP, 9.8f, .25f);
        break;
      case A_SPLASH: {  // a crown of heavy drops, a column behind it, and mist
        const vec3 w{.88f, .94f, 1};
        float u = sqrtf(k);
        for (int i = 0; i < (int)(120 * k); i++) {
          float a = r.r(0, TAU), o = r.r(.2f, 1);
          add(p + vec3{cosf(a), 0, sinf(a)} * (o * (.5f + .6f * k)),
              vec3{cosf(a) * o * (1 + 1.5f * k), r.r(2, 6.5f) * u * (1.25f - .5f * o), sinf(a) * o * (1 + 1.5f * k)} + v * r.r(.1f, .5f), r.r(.7f, 1.6f),
              r.r(.012f, .05f), .03f, w, .75f, DROP, 9.8f, .3f);
        }
        for (int i = 0; i < (int)(26 * k); i++) {
          float a = r.r(0, TAU), o = r.r(0, 1);
          add(p + vec3{cosf(a) * o, .1f, sinf(a) * o} * (.3f + .5f * k),
              vec3{cosf(a) * o * k * 1.5f, r.r(2, 6.2f) * u, sinf(a) * o * k * 1.5f} + v * r.r(.1f, .4f), r.r(.6f, 1.3f), .22f + .10f * k, .7f + .5f * k, w,
              .34f, VAPOUR, 7, .8f);
        }
        break;
      }
      case A_BOOM: {
        for (int i = 0; i < 54; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y) * .8f + .1f;
          add(p + d * .4f, d * (r.r(2, 11) * k), r.r(.35f, 1.05f), r.r(.6f, 1.2f) * k, r.r(1.2f, 2.4f) * k, {1, r.r(.5f, .72f), r.r(.16f, .34f)}, 1, FLAME, -2,
              2.6f);
        }
        for (int i = 0; i < 64; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          float g = r.r(.035f, .12f);
          add(p + d * .7f, d * (r.r(1, 4.6f) * k) + vec3{0, r.r(1.5f, 5.5f), 0}, r.r(2.2f, 6.0f), 1.0f * k, r.r(2.2f, 3.8f) * k, {g * 1.06f, g, g * .92f}, 1,
              VAPOUR, -.7f, 1.3f);
        }
        for (int i = 0; i < 30; i++) {
          float a = r.r(0, TAU);
          add({p.x + cosf(a), p.y - .5f, p.z + sinf(a)}, {cosf(a) * r.r(5, 12) * k, r.r(.2f, 1.2f), sinf(a) * r.r(5, 12) * k}, r.r(.8f, 1.9f), .5f,
              r.r(1.4f, 2.6f), {.60f, .56f, .50f}, .30f, VAPOUR, -.1f, 2.4f);
        }
        for (int i = 0; i < 130; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          add(p, d * r.r(4, 19) * k, r.r(.4f, 1.7f), r.r(.006f, .016f), .003f, {9, 4.6f, 1.6f}, 1, SPARK, 9, .5f);
        }
        shine(p + vec3{0, 1.6f, 0}, vec3{13, 6.2f, 2.2f} * k, 32 * k, .7f);
        break;
      }
      case A_FLASH:
        add(p - v * .05f, v * .5f, .045f, .17f, .20f, {1, .62f, .26f}, 1, STAR, 0);
        for (int i = 0; i < 3; i++) add(p + v * .05f, (v + r.dir() * .25f) * r.r(5, 15), r.r(.05f, .16f), .003f, .002f, {9, 5, 2}, 1, SPARK, 6);
        add(p + v * .04f, v * 3.f, .045f, .05f, .10f, {1, .7f, .3f}, 1, FLAME, 0);
        add(p + v * .1f, v * 1.4f + vec3{0, .3f, 0}, .7f, .04f, .30f, {.75f, .74f, .72f}, .16f, VAPOUR, -.3f, 2);
        shine(p + v * .2f, {2.4f, 1.5f, .6f}, 5, .06f);
        break;
      case A_TYRE:
        if (q.y > .5f) {
          add(p + vec3{0, .1f, 0}, v + vec3{r.r(-.7f, .7f), r.r(.5f, 1.8f), r.r(-.7f, .7f)}, r.r(.7f, 1.6f), .16f, r.r(.7f, 1.5f), {.50f, .42f, .30f},
              .16f + .18f * k, VAPOUR, .2f, 1.6f);
          if (k > .4f) spray(p, v * 1.4f + vec3{0, 2, 0}, 3, 1.6f, {.16f, .12f, .07f}, 1, .018f, DROP, 9.8f, .8f);
        } else
          add(p + vec3{0, .10f, 0}, v + vec3{r.r(-.6f, .6f), r.r(.25f, .9f), r.r(-.6f, .6f)}, r.r(.8f, 1.9f), .20f, r.r(.9f, 1.8f), {.86f, .87f, .89f},
              .10f + .20f * k, VAPOUR, -.22f, 1.5f);
        break;
      case A_DUST:
        for (int i = 0; i < 5 + (int)(16 * k); i++)
          add(p + r.dir() * .3f, v + r.dir() * r.r(.4f, 2.4f) + vec3{0, .5f, 0}, r.r(.6f, 1.6f), .16f, r.r(.5f, 1.3f), {.66f, .62f, .56f}, .14f + .12f * k,
              VAPOUR, 0, 2.2f);
        break;
      case A_EXHAUST:
        add(p, v + r.dir() * (.2f + .35f * k), r.r(.5f, 1.1f), .05f, .25f + .55f * k, {.50f, .50f, .53f}, .040f - .010f * k, VAPOUR, -.35f, 1.4f);
        break;
      case A_WAKE: {
        float l = len(v);
        vec3 d = v / std::max(l, .1f), s{-d.z, 0, d.x};
        for (int i = 0; i < 6; i++) {
          float o = r.chance(.5f) ? 1.f : -1.f;
          add(p + d * r.r(-.2f, .5f) + s * (o * q.x), s * (o * r.r(.4f, 1.6f)) + d * l * .3f + vec3{0, r.r(.6f, 1.7f), 0}, r.r(.3f, .7f), r.r(.01f, .03f), .02f,
              {.9f, .95f, 1}, .7f, DROP, 9.8f);
        }
        break;
      }
      case A_CHIPS:
        chip(p, v, q.c, q.kind, k);
        break;
      case A_STREAM: {
        const vec3 g = q.c * .8f + vec3{.16f, .15f, .13f};
        if (q.kind == HIT_METAL || q.kind == HIT_STONE)
          for (int i = 0; i < (q.kind == HIT_METAL ? 7 : 2); i++)
            add(p + r.dir() * .02f, v * r.r(.6f, 1.3f) + r.dir() * r.r(.4f, 1.7f), r.r(.15f, .6f), r.r(.003f, .006f), .002f, {9, 5.4f, 2.1f}, 1, SPARK, 9, .5f);
        if (q.kind == HIT_WOOD || q.kind == HIT_LEAF)
          for (int i = 0; i < 3; i++)
            add(p + r.dir() * .03f, v * r.r(.4f, 1.1f) + r.dir() * r.r(.2f, 1.1f), r.r(.5f, 1.1f), r.r(.005f, .014f), .008f, vec3{.80f, .60f, .34f} * r.r(.7f, 1.1f), 1, DROP, 7, 1.1f);
        if (q.kind != HIT_METAL) add(p, v * .45f + r.dir() * .4f, r.r(.6f, 1.5f), .06f, r.r(.35f, .75f), g, .22f * k, VAPOUR, .3f, 1.9f);
        break;
      }
      case A_WRECK: {
        const vec3 up{0, 1, 0}, u = norm(cross(fabsf(v.y) > .8f ? vec3{1, 0, 0} : up, v)), w = cross(v, u), g = q.c * .55f + vec3{.30f, .285f, .26f};
        for (int i = 0; i < (int)(46 * k); i++) {  // the dust comes out in a crown and hangs
          const float a = r.r(0, TAU), o = sqrtf(r.f());
          const vec3 e = u * cosf(a) + w * sinf(a);
          add(p + e * (o * 1.3f * k), v * r.r(1.5f, 9.5f) + e * r.r(.5f, 4.5f) + vec3{0, r.r(-.4f, 1.4f), 0}, r.r(1.6f, 5.2f), r.r(.35f, .8f), r.r(1.5f, 3.4f) * k,
              g * r.r(.8f, 1.12f), r.r(.34f, .66f), VAPOUR, .22f, 2.1f);
        }
        for (int i = 0; i < (int)(90 * k); i++)
          add(p + r.dir() * (.7f * k), v * r.r(2, 15) + r.dir() * r.r(1, 6) + vec3{0, r.r(0, 3.5f), 0}, r.r(.7f, 1.8f), r.r(.008f, .034f), .02f,
              lerpM(q.c, {.55f, .53f, .50f}, r.f()) * r.r(.4f, 1), 1, DROP, 9.8f, .5f);
        for (int i = 0; i < 12; i++)
          add(p + r.dir() * .6f, v * r.r(.4f, 2) + vec3{0, r.r(.6f, 2.2f), 0}, r.r(3.5f, 8), .7f, r.r(1.8f, 3.4f) * k, vec3{.16f, .15f, .14f}, .5f, VAPOUR, -.35f, 1.1f);
        break;
      }
      case A_PLUME:
        add(p, v, k * .55f * q.y, k * .45f, k, q.c * r.r(.86f, 1.1f), r.r(.62f, .92f), VAPOUR, -.05f, .9f);
        if (r.chance(.5f)) add(p + r.dir() * (k * .3f), v * r.r(.6f, 1.6f) + vec3{0, 2, 0}, r.r(.8f, 1.7f), r.r(.012f, .04f), .02f, q.c * .6f, 1, DROP, 9.8f, .4f);
        break;
      case A_TRAIL:
        if (k > .5f) {
          add(p - v * .34f, v * r.r(20, 34), .055f, .19f, .07f, {1, .74f, .40f}, 1, FLAME, 0);
          add(p - v * .5f, r.dir() * 1.6f - v * r.r(3, 8), r.r(.2f, .5f), .006f, .003f, {9, 5, 1.8f}, 1, SPARK, 6, .8f);
        }
        add(p - v * (.35f + r.r(0, .8f)), r.dir() * .45f - v * r.r(.5f, 3), r.r(1.3f, 3.3f), .10f, r.r(.45f, 1.0f), vec3{.80f, .79f, .77f} * r.r(.85f, 1), .40f, VAPOUR, -.10f, 1.4f);
        break;
      case A_BACK: {
        const vec3 u = norm(cross(v, vec3{0, 1, 0})), w = cross(u, v);
        for (int i = 0; i < 34; i++) {
          const float a = r.r(0, TAU), o = r.r(0, .42f), z = r.r(5, 24);
          add(p + v * .1f, (v + (u * cosf(a) + w * sinf(a)) * o) * z, r.r(.7f, 2.2f), .12f, r.r(.8f, 2.1f), vec3{.72f, .70f, .66f} * r.r(.8f, 1.05f), .40f, VAPOUR, -.15f, 3.4f);
        }
        for (int i = 0; i < 6; i++) add(p + v * .1f, (v + r.dir() * .14f) * r.r(6, 17), r.r(.04f, .09f), .07f, r.r(.12f, .24f), {1, .62f, .26f}, .8f, FLAME, 0, 3);
        for (int i = 0; i < 22; i++) add(p, (v + r.dir() * .25f) * r.r(7, 20), r.r(.15f, .5f), .005f, .002f, {9, 5, 1.8f}, 1, SPARK, 7, 1.2f);
        shine(p + v * .5f, {3.4f, 2.0f, .8f}, 9, .14f);
        break;
      }
    }
    r = keep;
  }
  // What comes off a surface. k: 1 is a pistol bullet.
  void chip(vec3 p, vec3 n, vec3 c, int kind, float k) {
    auto bits = [&](int m, vec3 col, float s, float sp, int as, float life) {
      for (int i = 0; i < (int)(m * k + .5f); i++)
        add(p + n * .02f + r.dir() * .02f, n * r.r(.5f, sp) + r.dir() * (sp * .45f) + vec3{0, r.r(0, 1.2f), 0}, life * r.r(.5f, 1.2f), s * r.r(.5f, 1.3f), s * .8f, col * r.r(.6f, 1.15f), 1, as,
            9.8f, .5f);
    };
    auto puff = [&](int m, vec3 col, float s, float a) {
      for (int i = 0; i < m; i++)
        add(p + n * .04f, n * r.r(.4f, 2.6f) + r.dir() * .55f, r.r(.5f, 1.5f), s * .25f, s * r.r(.7f, 1.4f), col, a, VAPOUR, .1f, 2.4f);
    };
    switch (kind) {
      case HIT_METAL:
        for (int i = 0; i < (int)(11 * k); i++) add(p, n * r.r(1, 6) + r.dir() * r.r(.6f, 3.4f), r.r(.12f, .5f), r.r(.003f, .006f), .002f, {9, 5.2f, 2}, 1, SPARK, 9, .7f);
        puff(1, {.5f, .5f, .5f}, .18f, .12f);
        shine(p + n * .1f, {1.4f, .8f, .3f}, 2.2f, .05f);
        break;
      case HIT_GLASS:
        for (int i = 0; i < (int)(15 * k); i++)
          add(p + r.dir() * r.r(0, .12f), n * r.r(.3f, 2.4f) + r.dir() * r.r(.3f, 1.8f), r.r(.6f, 1.3f), r.r(.005f, .013f), .008f, {.74f, .92f, .95f}, .92f, DROP, 9.8f, .25f);
        break;
      case HIT_WOOD:
        bits(11, {.72f, .52f, .30f}, .011f, 3.2f, DROP, .8f);
        puff(2, {.66f, .56f, .42f}, .30f, .20f);
        break;
      case HIT_DIRT:
        bits(12, {.17f, .12f, .07f}, .016f, 3.6f, DROP, .8f);
        puff(2, {.40f, .33f, .24f}, .42f, .30f);
        break;
      case HIT_LEAF:
        for (int i = 0; i < (int)(6 * k); i++) add(p, r.dir() * 1.2f + vec3{0, .6f, 0}, r.r(1, 2.4f), .035f, .035f, vec3{.24f, .34f, .10f} * r.r(.7f, 1.3f), 1, LEAF, .8f, 1.8f);
        break;
      default:
        bits(10, c * .85f, .012f, 3.4f, DROP, .8f);
        puff(3, c * .5f + vec3{.32f, .31f, .28f}, .42f, .34f);
        if (r.chance(.3f)) add(p, n * 4 + r.dir() * 2.f, .25f, .004f, .002f, {8, 5, 2}, 1, SPARK, 9, .6f);
    }
  }
  void shine(vec3 p, vec3 c, float rad, float life) {
    for (Glow &g : glow)
      if (len(g.p - p) < 1.6f && g.r <= rad * 1.6f) {
        g = {lerpM(g.p, p, .2f), lerpM(g.c, c, .3f), std::max(g.r, rad), 0, life};
        return;
      }
    if (glow.size() < 24) glow.push_back({p, c, rad, 0, life});
  }

  // ---- marks on the ground: tyre rubber, ruts, scorched road and foam. They carry their time, so a replay of the past does not show marks made later ----
  struct Mark {
    vec3 a, b, sa, sb;
    float ka, kb, t;
    int kind;
    bool disc;
    vec3 n{0, 1, 0};
    float end = 1e9f;
  };  // n: the way the surface looks; end: when that surface went to pieces
  static const int MARKS = 5000;
  std::vector<Mark> marks;
  long marked = 0;
  struct Spout {
    vec3 p;
    float t;
  };
  std::vector<Spout> spout;
  void mark(vec3 a, vec3 b, float w, float k, int surf, float disc) {
    if (past) return;
    if (marks.empty()) marks.resize(MARKS);
    Mark m;
    m.a = a;
    m.b = b;
    m.ka = m.kb = k;
    m.t = gTime;
    m.kind = surf == SF_WATER ? 2 : surf == SF_GRASS || surf == SF_DIRT ? 1 : 0;
    m.disc = disc > 0;
    if (m.disc) {
      float y = m.kind == 2 ? a.y : W.ground(a.x, a.z, a.y + .3f).y + .02f;
      m.a = {a.x - disc, y, a.z};
      m.b = {a.x + disc, y, a.z};
      m.sa = m.sb = {0, 0, disc};
      if (m.kind != 2) m.kind = 3;
    } else {
      vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0})) * (w * .5f);
      m.sa = m.sb = s;
      for (long i = marked - 1; i >= 0 && i > marked - 14; i--) {
        const Mark &o = marks[i % MARKS];
        if (len(o.b - a) < .004f && dot(o.sb, s) > 0) {
          m.sa = o.sb;
          m.ka = o.kb;
          break;
        }
      }
    }
    marks[marked++ % MARKS] = m;
  }
  void skid(vec3 a, vec3 b, float w, float k, int surf = SF_ASPHALT) {
    mark(a, b, w, k, surf, 0);
  }  // tyre mark from a to b on the ground, k 0..1 darkness; joins onto the one that ended at a

  // ---- contact shadows: the dark right under a thing that stands on the ground, whatever the light. Filled while people and vehicles are drawn, emptied by
  // emitQuads ----
  struct Shade {
    vec3 c, a, b;
    float rim, k;
  };
  std::vector<Shade> shades;
  void shade(vec3 c, vec3 a, vec3 b, float rim, float k) {
    if (k > .02f) shades.push_back({c, a, b, rim, k});
  }                                    // c: middle on the ground; a, b: half sizes along and across; rim: how far it fades out beyond them, metres; k: 0..1
  void feet(const Skel &s, float d) {  // under a person: standing, in the air or lying down. d: distance to the eye
    if (d > 70) return;
    const vec3 l = s.j[J_SOL], r_ = s.j[J_SOR], m = (l + r_) * .5f, ch = s.j[J_CHEST];
    const float far = smooth(70, 45, d);
    float y = std::min(std::min(l.y, r_.y), s.j[J_PELVIS].y - .12f);
    Ground g = W.ground(m.x, m.z, y + .35f);
    const float h = std::max(0.f, y - g.y), k = far * expf(-2.2f * h);
    if (h > 2.5f) return;
    y = g.y + .012f;
    if (ch.y - g.y < .62f) {
      vec3 a = flat(s.j[J_HEAD] - m) * .5f;
      float L = len(a);
      if (L < .2f) a = {.2f, 0, 0}, L = .2f;
      const vec3 u = a / L;
      shade({(s.j[J_HEAD].x + m.x) * .5f, y, (s.j[J_HEAD].z + m.z) * .5f}, a, vec3{-u.z, 0, u.x} * .16f, .28f, .62f * k);
      return;
    }
    vec3 w = flat(r_ - l);
    const float W_ = len(w);
    const vec3 u = W_ > .02f ? w / W_ : vec3{1, 0, 0};
    shade({m.x, y, m.z}, u * (W_ * .5f + .06f), vec3{-u.z, 0, u.x} * .10f, .42f + .3f * h, .50f * k);
    if (d > 16) return;
    for (int q = 0; q < 2; q++) {
      const vec3 f = q ? r_ : l, t = flat(s.j[q ? J_TOER : J_TOEL] - f), n = len(t) > .02f ? norm(t) : vec3{1, 0, 0};
      shade({f.x + n.x * .055f, y + .002f, f.z + n.z * .055f}, n * .150f, vec3{-n.z, 0, n.x} * .056f, .060f, .82f * k * expf(-14 * std::max(0.f, f.y - g.y)));
    }
  }
  void under(const VehS &o, float d) {  // under a vehicle: a dark box as wide as its body, which loosens as it leaves the ground
    if (d > 150) return;
    const VehSpec &s = VEH[o.kind];
    const vec3 f = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0});
    vec3 c = o.p, n = up;
    float h = 0;
    const bool bike = s.cls != VC_CAR;
    if (d < 60) {
      const Ground g = W.ground(o.p.x, o.p.z, o.p.y + .6f);
      h = std::max(0.f, o.p.y - g.y);
      if (h > .10f || up.y < .85f || fabsf(o.p.y - g.y) < .10f) {
        c.y = g.y;
        n = h > .10f || up.y < .85f ? g.n : up;
        if (up.y < .5f) h = 0;
      }
    }
    if (h > 6 || n.y < .3f) return;
    const vec3 a = norm(projPlane(f, n)), b = cross(a, n);
    const float lie = 1 - fabsf(up.y), hx = s.half.x * (bike ? .80f : .95f), hz = bike ? lerpM(.10f, .42f, lie) : lerpM(s.half.z * .93f, s.half.y, lie);
    shade(c + n * .014f, a * hx, b * hz, (bike ? .40f : .55f + .25f * s.half.y) + .5f * h, (bike ? .60f : .86f) * expf(-.75f * h) * smooth(150, 100, d));
    if (bike || d > 15 || o.burn > .8f || up.y < .8f) return;
    for (int w = 0; w < 4; w++) {  // each tyre presses its own darker patch under itself
      if (o.broken >> (VP_WHEEL_FL + w) & 1 || o.susp[w] < .02f) continue;
      const vec3 q = o.p + qrot(o.q, wheelHub(o.kind, w, o.susp[w], nullptr)) - up * axleOf(o.kind, w > 1).R;
      const float air = std::max(0.f, dot(q - c, n));
      if (air > .12f) continue;
      shade(q - n * (dot(q - c, n) - .017f), a * (s.wheelR * .34f), b * (s.wheelW * .46f), .13f, .80f * (1 - air / .12f) * smooth(15, 11, d));
    }
  }

  int rate(int k, float perSec, float dt) {
    acc[k] += perSec * dt;
    int n = (int)acc[k];
    acc[k] -= n;
    return n;
  }

  // Advances everything to the moment of s. During a replay s comes from the past: the requests logged for the time in between are played back.
  void step(const Snap &s, float dt) {
    if (dt <= 0) return;
    bool old = s.t < live - .004f;
    if (old != past) {
      past = old;
      ps.swap(kept);
      if (past) ps.clear();
      glow.clear();
      shown = 1e9f;
    }
    if (!past) {
      live = s.t;
      sim(s, dt);
      return;
    }
    if (s.t < shown || s.t > shown + .15f) {
      ps.clear();
      glow.clear();
      static Snap z;
      z = s;
      z.flags = 0;
      z.vel = {0, 0, 0};
      for (int i = 0; i < 75; i++) {
        z.t = s.t - (74 - i) / 30.f;
        again(z.t - 1 / 30.f, z.t);
        sim(z, 1 / 30.f);
      }
    } else {
      again(shown, s.t);
      sim(s, dt);
    }
    shown = s.t;  // after a cut, two and a half seconds of smoke are caught up with first
  }
  void again(float a, float b) {
    for (long i = std::max(0L, asked - LOG); i < asked; i++) {
      const Call &q = log[i % LOG];
      if (q.t > a && q.t <= b) run(q);
    }
  }
  void sim(const Snap &s, float dt) {
    for (auto &q : R.rip)
      if (q.w > 0) {
        q.z += dt;
        q.w -= dt * .55f;
      }
    size_t ng = 0;
    for (Glow &g : glow) {
      g.t += dt;
      if (g.t < g.life) glow[ng++] = g;
    }
    glow.resize(ng);
    for (const Spout &q : spout)
      if (s.t > q.t && s.t < q.t + 45 && len(q.p - s.pos) < 110) {  // the main under a broken hydrant blows for a while
        float k = smooth(45, 38, s.t - q.t);
        for (int i = rate(13, 330 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU), o = r.r(0, 1.5f);
          add(q.p + vec3{0, r.r(.2f, 2.5f), 0}, {cosf(a) * o, r.r(6, 11.5f) * sqrtf(k), sinf(a) * o}, r.r(1.2f, 2.1f), r.r(.008f, .026f), .016f,
              {.90f, .95f, 1}, .75f, DROP, 9.8f, .35f);
        }
        for (int i = rate(14, 26 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add(q.p + vec3{r.r(-.3f, .3f), r.r(1.5f, 5), r.r(-.3f, .3f)}, {cosf(a) * .8f, r.r(.5f, 2), sinf(a) * .8f}, r.r(.8f, 1.7f), .4f, 1.6f, {.92f, .96f, 1},
              .10f, VAPOUR, 1.6f, .8f);
        }
      }
    const vec3 water{.90f, .95f, 1.f}, steam{1.f, .985f, .965f};
    for (auto &e : W.emit) {
      if (dot(e.p - s.pos, e.p - s.pos) > 9026 || len(e.p - s.pos) > 95) continue;
      if (e.kind == 0) {  // open hydrant: loose drops around the jet, mist, and the splash on the road
        for (int i = rate(0, 420, dt); i > 0; i--) {
          vec3 v{r.r(-.50f, .50f), r.r(1.2f, 2.6f), r.r(4.4f, 6.1f)};
          add(e.p + v * r.r(0, .3f), v, r.r(.7f, 1.05f), r.r(.003f, .010f), .008f, water, .7f, DROP, 9.8f, .2f);
        }
        for (int i = rate(13, 20, dt); i > 0; i--) {
          vec3 v{r.r(-.4f, .4f), r.r(.2f, .7f), r.r(.4f, 1.3f)};
          add(e.p + vec3{r.r(-.4f, .4f), r.r(-.35f, .0f), r.r(1.8f, 3.6f)}, v, r.r(.6f, 1.3f), .18f, .65f, water, .085f, VAPOUR, .2f, 1.2f);
        }
        for (int i = rate(14, 420, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f());
          add({e.p.x + cosf(a) * q * .50f, .03f, e.p.z + 3.05f + sinf(a) * q * .75f}, {cosf(a) * r.r(.1f, 1.3f), r.r(.6f, 2.2f), sinf(a) * .7f + r.r(0, 1.1f)},
              r.r(.2f, .45f), r.r(.003f, .009f), .006f, water, .75f, DROP, 9.8f);
        }
      }
      if (e.kind == 1) {  // fountain: spray off the plume, drops shaken from the rim jets, splashes in the pool
        for (int i = rate(1, 170, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.5f, 1.3f);
          add(e.p, {cosf(a) * q, r.r(2.5f, 3.4f), sinf(a) * q}, .95f, r.r(.006f, .012f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(3, 190, dt); i > 0; i--) {
          float a = TAU * r.i(10) / 10 + r.r(-.04f, .04f);
          vec3 q{cosf(a), 0, sinf(a)};
          add(vec3{e.p.x, .5f, e.p.z} + q * 3.0f, q * -r.r(1.2f, 1.6f) + vec3{0, r.r(3.9f, 4.4f), 0}, .9f, r.r(.005f, .011f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(2, 330, dt); i > 0; i--) {
          bool rim = r.chance(.6f);
          float a = rim ? TAU * r.i(10) / 10 + r.r(-.07f, .07f) : r.r(0, TAU), q = rim ? r.r(1.65f, 1.95f) : r.r(1.36f, 1.5f);
          add({e.p.x + cosf(a) * q, .44f, e.p.z + sinf(a) * q}, {r.r(-.5f, .5f), r.r(.6f, 1.7f), r.r(-.5f, .5f)}, r.r(.15f, .35f), r.r(.005f, .010f), .007f,
              water, .75f, DROP, 9.8f);
        }
        for (int i = rate(15, 5, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add({e.p.x + cosf(a) * 1.6f, .7f, e.p.z + sinf(a) * 1.6f}, {r.r(-.1f, .3f), .15f, r.r(-.2f, .2f)}, r.r(1, 2), .3f, .8f, water, .05f, VAPOUR, 0, .6f);
        }
      }
      if (e.kind == 2) {
        int k = 4 + (int)(&e - &W.emit[0]) % 4;
        for (int i = rate(k, 15, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f()) * .34f;
          add(e.p + vec3{cosf(a) * q, -.05f, sinf(a) * q}, {cosf(a) * q * .6f + r.r(.0f, .5f), r.r(.6f, 2.3f), sinf(a) * q * .6f + r.r(-.25f, .1f)},
              r.r(1.2f, 4.2f), r.r(.08f, .16f), r.r(.7f, 1.5f), steam, .16f, VAPOUR, -.05f, .45f);
        }
      }
      if (e.kind == 4 && len(e.p - s.pos) < 60)
        for (int i = (int)(70 * dt + r.f()); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.2f, .7f);
          add(e.p + vec3{0, r.r(0, .9f), 0}, {cosf(a) * q, r.r(1.5f, 3.4f), sinf(a) * q}, r.r(.4f, .8f), r.r(.005f, .011f), .009f, water, .75f, DROP, 9.8f);
        }  // plain fountain plume
      if (e.kind == 3)
        for (int i = rate(8, 6, dt); i > 0; i--)
          add(e.p, {r.r(-.05f, .25f), r.r(.45f, .85f), r.r(-.1f, .1f)}, 2.0f, .06f, .50f, steam, .20f, VAPOUR, -.1f, .4f);
    }
    for (int i = rate(9, 5, dt); i > 0; i--) {
      vec3 p{r.r(-45, 45), r.r(5, 8), r.r(8, 44)};
      static const unsigned lc[] = {0xc98f24, 0xb0651f, 0xa3942c, 0x94401f};
      add(p, {r.r(-.8f, .1f), -.5f, r.r(-.4f, .3f)}, 11, .050f, .050f, rgb(lc[r.i(4)]) * r.r(.75f, 1), 1, LEAF, .1f, .9f);
    }
    float sp = len(s.vel);
    if (s.flags & SNF_GRIND) {
      bool mt = s.flags & SNF_METAL;
      for (int i = rate(10, mt ? 260 : 60, dt); i > 0; i--) {
        vec3 v = s.vel * r.r(-.15f, .55f) + r.dir() * r.r(.4f, 1.9f) + vec3{0, r.r(.3f, 1.7f), 0};
        if (mt)
          add(s.boardP + vec3{0, .01f, 0} + r.dir() * .05f, v, r.r(.10f, .55f), r.r(.003f, .006f), .002f, {9.f, 5.2f, 2.0f}, 1, SPARK, 7.5f, .6f);
        else
          add(s.boardP, v * .4f, .7f, .03f, .20f, {.78f, .74f, .68f}, .24f, VAPOUR, .5f, 2);
      }
    }
    if ((s.flags & SNF_WET) && sp > 1) {  // rooster tail off the wheels, and rings in the puddle
      vec3 side = norm(cross(norm(s.vel), {0, 1, 0}));
      for (int i = rate(11, 60 * sp, dt); i > 0; i--) {
        float q = r.chance(.5f) ? 1.f : -1.f;
        add(s.boardP + side * q * .08f - norm(s.vel) * r.r(-.2f, .3f) + vec3{0, -.03f, 0},
            s.vel * r.r(.05f, .55f) + side * q * r.r(.1f, 1.5f) + vec3{0, r.r(.5f, 2.0f), 0}, r.r(.25f, .55f), r.r(.005f, .012f), .008f, water, .8f, DROP,
            9.8f);
      }
      trail += sp * dt;
      if (trail > .55f) {
        trail = 0;
        ripple(s.boardP.x, s.boardP.z);
      }
    }
    if ((s.flags & SNF_BRAKE) && sp > 2)
      for (int i = rate(12, 30, dt); i > 0; i--) add(s.boardP, s.vel * .2f + r.dir() * .3f, .6f, .05f, .32f, {.72f, .68f, .62f}, .18f, VAPOUR, -.1f, 2);
    size_t n = 0;
    float drag = 0, slow = 1;  // bits of the same kind lie next to each other
    for (auto &p : ps) {
      p.life -= dt;
      if (p.life <= 0) continue;
      p.v.y -= p.grav * dt;
      if (p.drag != drag) drag = p.drag, slow = expf(-p.drag * dt);
      p.v *= slow;
      if (p.kind == LEAF) {
        if (p.rot >= 100) {
          ps[n++] = p;
          continue;
        }
        p.v.x += sinf(p.life * 3 + p.rot) * dt * 1.2f;
        p.v.z += cosf(p.life * 2.6f + p.rot) * dt * 1.2f;
        p.v.y = std::max(p.v.y, -.9f);
      }
      p.p += p.v * dt;
      if (p.kind == LEAF && p.p.y < 2) {
        float g = W.ground(p.p.x, p.p.z, p.p.y + .1f).y + .012f;
        if (p.p.y < g) {
          p.p.y = g;
          p.v = {0, 0, 0};
          p.rot += 100;
          p.life = std::min(p.life, 6.f);
        }
      }  // settled leaves lie flat
      if (p.kind != VAPOUR && p.kind != LEAF && p.kind != FLAME) {
        float g = terrainY(p.p.x, p.p.z) + .02f;
        if (p.p.y < g || p.p.y < waterY(p.p.x, p.p.z)) {
          if (p.kind != SPARK) continue;
          p.v.y = fabsf(p.v.y) * .4f;
          p.p.y = std::max(p.p.y, g);
        }
      }
      ps[n++] = p;
    }
    ps.resize(n);
  }

  void quad(float d, const vec3 *k, const float (*q)[2], vec3 c, float a, int kind, float seed, float size) {
    Quad o;
    o.d = d;
    uint8_t col[4] = {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), MB::b8(a)};
    for (int i = 0; i < 4; i++) o.v[i] = {k[i].x, k[i].y, k[i].z, size, {col[0], col[1], col[2], col[3]}, q[i][0], q[i][1], (float)kind, seed};
    qs.push_back(o);
  }
  // A coherent stream: camera-facing strip along a ballistic arc. The shader scrolls streaks along it and breaks it up.
  void jet(const View &v, vec3 f, vec3 p0, vec3 v0, float T, float w0, float w1, float a, float seed, int seg) {
    vec3 pa, sa;
    float ta = 0;
    for (int i = 0; i <= seg; i++) {
      float t = T * i / seg;
      vec3 p = p0 + v0 * t + vec3{0, -4.9f * t * t, 0}, sd = norm(cross(v0 + vec3{0, -9.8f * t, 0}, p - v.eye)) * lerpM(w0, w1, t / T);
      if (i) {
        vec3 k[4] = {pa - sa, pa + sa, p + sd, p - sd};
        float q[4][2] = {{-1, ta}, {1, ta}, {1, t}, {-1, t}};
        float d = dot((pa + p) * .5f - v.eye, f);
        if (d > .2f) quad(d, k, q, {.90f, .95f, 1.f}, a, JET, seed, w0);
      }
      pa = p;
      sa = sd;
      ta = t;
    }
  }
  // One fire response can be active. Publish a snapshot at the same time as
  // the camera so the particle worker never sees a half-updated hose.
  struct Spray { vec3 p{},v{}; float duration=0; } nozzleSpray, frameSpray;
  void streams(const View &v, vec3 f) {
    const Spray &h=frameSpray;
    if(h.duration>.001f){
      vec3 side=norm(cross(h.v,{0,1,0})),up=norm(cross(side,h.v));
      jet(v,f,h.p,h.v,h.duration,.022f,.051f,.45f,.233f,12);
      // The centre stays cohesive. Individual flecks peel away with a
      // distribution of launch angles, so the edges thin into spray.
      const float q[4][2]={{-1,-1},{1,-1},{1,1},{-1,1}};
      for(int i=0;i<144;i++){
        float w=.5f+.5f*sinf(i*13.85f),a=i*2.4f;
        float t=fmodf(gTime+i*.183344f+.018f*sinf(i*4.571f),.48f);
        if(t>h.duration)continue;
        vec3 radial=side*cosf(a)+up*sinf(a);
        vec3 vel=h.v+radial*(.14f+1.12f*w*w*w);
        vec3 c=h.p+radial*(.008f+.023f*w)+vel*t+vec3{0,-4.9f*t*t,0};
        float d=dot(c-v.eye,f);
        if(d<.2f)continue;
        vec3 tail=norm(projPlane(vel+vec3{0,-9.8f*t,0},f));
        vec3 l=tail*(.102f-.061f*w),r=cross(f,tail)*std::max(.011f-.005f*w,d*.00085f);
        vec3 k[4]={c-l-r,c+l-r,c+l+r,c-l+r};
        quad(d,k,q,{.78f,.89f,.97f},.84f-.39f*w,DROP,a,.011f);
      }
    }
    for (auto &e : W.emit) {
      vec3 d = e.p - v.eye;
      float L = len(d);
      if (L > 110 || dot(d, f) < -5) continue;
      int hi = L < 30 ? 2 : 1;
      float T = gTime;
      if (e.kind == 0)
        for (int i = 0; i < 12; i++) {
          float q = (i - 5.5f) / 5.5f, h = sinf(i * 2.4f);
          vec3 u{q * .34f + sinf(T * 7 + i) * .03f, 1.95f + h * .34f + sinf(T * 9 + i * 1.7f) * .05f, 5.3f + cosf(i * 1.9f) * .40f};
          float t1 = (u.y + sqrtf(u.y * u.y + 19.6f * (e.p.y - .02f))) / 9.8f;
          jet(v, f, e.p, u, t1, .045f, .19f, .55f, i * .173f, 7 * hi);
        }
      if (e.kind == 4)
        for (int i = 0; i < 7; i++) {
          float a = TAU * i / 7, q = .16f + .12f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 4.3f + .5f * sinf(i * 1.9f + T * 2.5f), sinf(a) * q}, .92f, .018f, .06f, .5f, i * .137f, 5 * hi);
        }
      if (e.kind == 1) {
        for (int i = 0; i < 13; i++) {
          float a = TAU * i / 13 + sinf(i * 5.f) * .2f, q = .80f + .32f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 2.75f + .3f * sinf(i * 1.9f + T * 3), sinf(a) * q}, .70f, .020f, .050f, .62f, i * .137f, 6 * hi);
        }
        for (int i = 0; i < 10; i++) {
          float a = TAU * i / 10;
          vec3 q{cosf(a), 0, sinf(a)};
          jet(v, f, vec3{e.p.x, .47f, e.p.z} + q * 3.02f, q * -1.42f + vec3{0, 4.15f + .05f * sinf(T * 5 + i * 2.f), 0}, .85f, .016f, .040f, .72f,
              .5f + i * .091f, 7 * hi);
        }
        const int N = 20 * hi, V = 4;
        for (int i = 0; i < N; i++)
          for (int j = 0; j < V; j++) {  // the bowl overflowing
            vec3 k[4];
            float q[4][2];
            for (int c = 0; c < 4; c++) {
              float a = TAU * (i + (c == 1 || c == 2)) / N, t = .44f * (j + (c > 1)) / V, r2 = 1.27f + .34f * t;
              k[c] = {e.p.x + cosf(a) * r2, 1.355f - 4.9f * t * t, e.p.z + sinf(a) * r2};
              q[c][0] = a * 1.27f;
              q[c][1] = t;
            }
            vec3 m = (k[0] + k[2]) * .5f - v.eye;
            float dd = dot(m, f);
            if (dd > .2f) quad(dd, k, q, {.90f, .95f, 1.f}, .50f, SHEET, 0, .1f);
          }
      }
    }
    for (const Spout &q : spout) {
      float t = gTime - q.t;
      if (t < 0 || t > 45 || len(q.p - v.eye) > 100) continue;
      float k = smooth(45, 38, t);
      for (int i = 0; i < 11; i++) {
        float a = i * 2.4f + sinf(gTime * 3 + i), o = .25f + .55f * fabsf(sinf(i * 1.9f));
        jet(v, f, q.p + vec3{0, .05f, 0}, {cosf(a) * o, (10.5f + 1.6f * sinf(i * 1.3f + gTime * 6)) * sqrtf(k), sinf(a) * o}, .82f, .07f, .30f, .6f, i * .173f,
            10);
      }
    }
  }
  View lens;
  void emitQuads(const View &v) {  // everything translucent. A helper lays it out while the main thread goes on to the shadows; nothing here may change until R.partsLeft is 0
    gTeam.wait(R.partsLeft);
    for (const Glow &g : glow) {
      float k = 1 - g.t / g.life;
      R.light(g.p, g.c * (k * (.85f + .15f * sinf(gTime * 31 + g.p.x))), g.r);
    }
    frameSpray=nozzleSpray;
    nozzleSpray.duration=0;
    lens = v;
    gTeam.send([](void *who, int) { ((Fx *)who)->layQuads(((Fx *)who)->lens); }, this, 0, R.partsLeft);
  }
  void layQuads(const View &v) {  // sorted back to front
    R.parts.clear();
    qs.clear();
    vec3 f = norm(v.at - v.eye), rt = norm(cross(f, {0, 1, 0})), up = cross(rt, f);
    for (const Shade &q : shades) {
      const vec3 e = q.c - v.eye;
      const float L = len(e), A = len(q.a), B = len(q.b), ma = 1 + q.rim / A, mb = 1 + q.rim / B;
      if (dot(e, f) < -(A + B + q.rim)) continue;
      const vec3 a = q.a * ma, b = q.b * mb, m = q.c + vec3{0, L * .0006f, 0}, k[4] = {m - a - b, m + a - b, m + a + b, m - a + b};
      const float x = A * ma, z = B * mb, u[4][2] = {{-x, -z}, {x, -z}, {x, z}, {-x, z}};
      quad(0, k, u, {std::min(1.f, q.rim), 0, 0}, q.k, SHADE, B, A);
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs.back().v[i]);
    }
    shades.clear();
    for (long i = std::max(0L, marked - MARKS); i < marked; i++) {  // marks lie under everything else, so they go first
      const Mark &m = marks[i % MARKS];
      float age = gTime - m.t, last = m.kind == 2 ? 5.f : 150.f;
      vec3 c = (m.a + m.b) * .5f - v.eye;
      if (age < 0 || age > last || gTime > m.end || dot(c, c) > 95 * 95 || dot(c, f) < -4) continue;
      float k = std::min(1.f, 1.6f * (1 - age / last)), d = m.disc;
      static const vec3 col[8] = {{.030f, .030f, .034f}, {.15f, .11f, .07f}, {.9f, .95f, 1}, {.022f, .020f, .018f}, {}, {.50f, .46f, .41f}, {.012f, .011f, .010f},
                                   {.245f, .006f, .009f}};
      const bool bits = m.kind == 4;
      if (bits && dot(c, c) > 45 * 45) continue;
      float lift = len(c) * .0006f;
      const vec3 sb = bits ? m.sa : m.sb;
      vec3 q[4] = {m.a - m.sa, m.b - sb, m.b + sb, m.a + m.sa};
      for (vec3 &p : q) p += m.n * lift;
      const float u[4][2] = {{-1, d ? -1.f : 0.f}, {-1, d ? 1.f : 0.f}, {1, d ? 1.f : 0.f}, {1, d ? -1.f : 0.f}};
      quad(0, q, u, bits ? m.sb : col[m.kind], 1, bits ? CRUMBS : MARK, (float)(i % 97), 0);
      float ka = m.ka * k * (bits ? 1 : d ? .82f : .74f), kb = m.kb * k * (bits ? 1 : d ? .82f : .74f);
      Quad &o = qs.back();
      o.v[0].c[3] = o.v[3].c[3] = MB::b8(ka);
      o.v[1].c[3] = o.v[2].c[3] = MB::b8(kb);
      for (int n : {0, 1, 2, 0, 2, 3}) R.parts.push_back(o.v[n]);
    }
    qs.clear();
    streams(v, f);
    for (const Particle &p : ps) {
      float d = dot(p.p - v.eye, f);
      if (d < .15f || d > 120) continue;
      float t = 1 - p.life / p.max, s = lerpM(p.s0, p.s1, sqrtf(t));
      vec3 a, b;
      float al = p.a * (p.kind == VAPOUR ? smooth(0, .12f, t) * (1 - t) * sat(d * .45f - .4f) : p.kind == LEAF ? sat(p.life) : 1 - t * t);
      if (p.kind == DROP || p.kind == SPARK) {  // stretched along its motion on screen, never thinner than about a pixel
        float mn = d * (p.kind == SPARK ? .0011f : .0008f);
        if (s < mn) {
          al *= std::max(.35f, s / mn);
          s = mn;
        }
        vec3 q = projPlane(p.v, f);
        float l = len(q);
        if (l > .3f) {
          vec3 u = q / l;
          a = u * (s + l * (p.kind == SPARK ? .020f : .0065f));
          b = cross(f, u) * s;
        } else {
          a = rt * s;
          b = up * s;
        }
      } else if (p.kind == LEAF) {
        bool lie = p.rot >= 100;
        float r1 = lie ? p.rot * 7 : p.rot + p.life * 2.2f;
        if (lie) {
          a = vec3{cosf(r1), 0, sinf(r1)} * s;
          b = vec3{-sinf(r1), .25f, cosf(r1)} * s;
        } else {
          a = (rt * cosf(r1) + vec3{0, sinf(r1), 0}) * s;
          b = norm(cross(a, f) + f * sinf(r1 * 1.3f)) * s;
        }
      } else if (p.kind == FLAME) {
        al = p.a * sat(t * 12) * (1 - t) * (1 + .4f * t);
        a = rt * s;
        b = up * (s * 1.3f);
      } else {
        float r1 = p.rot + t * .5f;
        a = (rt * cosf(r1) + up * sinf(r1)) * s;
        b = (up * cosf(r1) - rt * sinf(r1)) * s;
      }
      vec3 k[4] = {p.p - a - b, p.p + a - b, p.p + a + b, p.p - a + b};
      static const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
      quad(d, k, q,
           p.kind == SPARK   ? lerpM(p.c, {6, 1.5f, .3f}, t) * .1f
           : p.kind == FLAME ? p.c * lerpM(vec3{1, 1, 1}, {.42f, .20f, .12f}, t)
                             : p.c,
           al, p.kind, p.rot, s);
    }
    ord.clear();
    for (int i = 0; i < (int)qs.size(); i++) ord.push_back({-qs[i].d, i});
    std::sort(ord.begin(), ord.end());
    for (auto &o : ord)
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs[o.second].v[i]);
  }
};
static Fx fx;

inline void LotCar::draw(vec3 eye, float zoom) const {
  const int k = van ? VK_VAN : VK_SEDAN;
  const vec3 c = rgb(tint);
  const vec4 paint{c.x, c.y, c.z, 1};
  const float metres = len(p - eye), d = metres * zoom;
  mat4 size;
  size.m[0] = size.m[5] = size.m[10] = .96f;  // fit the original stalls, including the bumpers
  const mat4 X = mAt(p, yaw) * size;
  if (metres < 60) {  // the lot already supplied the ground height
    const vec3 h = VEH[k].half;
    fx.shade(p + vec3{0, .014f, 0}, xdir(X, {h.x * .95f, 0, 0}), xdir(X, {0, 0, h.z * .93f}), .55f + .25f * h.y, .86f * smooth(60, 42, metres));
  }
  // Only the closest row needs separate glass, interiors and wheels. The rest batch by model, across lots and paint colours.
  if (d >= 9) {
    R.inst(d < 30 ? &carArt.mids[k] : &distant[van], X, paint);
    return;
  }
  const CarArt::Lod &body = carArt.lod[k][0];
  R.inst(&body.whole, X, paint);
  R.inst(&body.glass, X);
  for (int i = 0; i < 4; i++) {
    mat4 hub = mTrans(CarArt::hub(k, i, SUSP_REST));
    if (!(i & 1)) hub.m[0] = hub.m[10] = -1;
    R.inst(&carArt.wheel[k][0][d < 6.5f ? 0 : 1], X * hub);
  }
  const auto &f = carArt.info[k];
  size.m[0] = size.m[5] = size.m[10] = f.helmR;
  R.inst(&carArt.helm, X * mTrans(f.helm) * mQuat(qaxis({0, 0, 1}, -f.helmTilt)) * size);
  const unsigned plate = (tint ^ unsigned(int(p.x)) ^ unsigned(int(p.z))) % 4;
  for (const mat4 &M : f.plate) R.inst(&carArt.plate[plate], X * M);
}
inline void LotCar::cast() const {
  mat4 size;
  size.m[0] = size.m[5] = size.m[10] = .96f;
  R.inst(&carArt.mids[van ? VK_VAN : VK_SEDAN], mAt(p, yaw) * size);
}
