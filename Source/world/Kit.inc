struct Kit {
  std::vector<FixtureScar> streetScars;
  std::vector<Solid> streetExtras;
  bool streetDown(vec3 p,int kind)const{
    for(const auto &q:streetScars)if(q.match(p,kind))return true;
    return false;
  }
  void streetTag(int id,vec3 p,int kind,bool extra=false) {
    auto &s=sol[id];
    s.streetKind=kind;
    s.streetKey=p;
    s.G=-1;
    // Append additional collision after all original building IDs. This
    // preserves existing save references to houses in the same tile.
    if(extra){
      streetExtras.push_back(s);
      sol.pop_back();
    }
  }
  // Each panel has its own cap, expansion joint and steel reinforcement.
  // Destroyed parts leave chips at the floor and sheared reinforcement in
  // the exposed edge. Geometry here never protrudes to block an opening.
  void streetRemnant(vec3 p,vec3 axis,float span,bool stone) {
    if(farView)return;
    MB m=mb();
    const vec3 side{-axis.z,0,axis.x},up{0,1,0};
    Rng q(1u+uint32_t(fabsf(p.x*101+p.z*263)));
    auto dark=S(0x28272a,M_STONE,.87f),cut=S(0x4e5053,M_STONE,.81f),iron=S(0x553f38,M_METAL,.52f,0,.47f);
    if(stone){
      for(int j=0;j<10;j++){
        vec3 a=p+axis*q.r(-span,span)+side*q.r(-.16f,.16f);
        float h=q.r(.018f,.072f);
        m.st=j%3?dark:cut;
        m.cyl(a-up*.01f,a+up*h+axis*q.r(-.05f,.05f),q.r(.05f,.17f),q.r(.023f,.081f),5);
      }
    }
    for(float sign:{-1.f,1.f}){
      vec3 a=p+axis*(sign*.79f*span)+side*q.r(-.07f,.07f);
      vec3 b=a+up*q.r(.062f,.15f);
      m.st=iron;
      m.cyl(a,b,.018f,.017f,5,false);
      m.cyl(b,b-axis*(sign*std::min(.17f,span*.7f))+up*.02f,.017f,.015f,5);
    }
    if(!stone){
      m.st=S(0x302f2f,M_STEEL,.44f,0,.52f);
      m.cyl(p,p+up*.067f,.171f,.139f,8);
      m.cyl(p+up*.067f,p+up*.161f+axis*.054f,.09f,.074f,7);
    }
  }
  void streetQuay(float a,float b,float c,float d,bool nr,Finish curb) {
    const vec3 o{(a+b)*.5f,0,(c+d)*.5f},h{(b-a)*.5f,0,(d-c)*.5f};
    const bool across=h.x>=h.z;
    const vec3 axis=across?vec3{1,0,0}:vec3{0,0,1};
    const float span=std::max(h.x,h.z);
    const int count=std::max(1,int(ceilf(span*2/2.7f)));
    const float segment=span/count;
    MB m=mb();
    m.st=curb;
    m.bbox({a,-4.1f,c},{b,CURB,d});
    if(nr)solidBox({a,-4.1f,c},{b,CURB,d},SF_CONCRETE);
    for(int i=0;i<count;i++){
      const vec3 p=o+axis*((i*2+1)*segment-span)+vec3{0,CURB,0};
      const vec3 half=across?vec3{segment,0,h.z}:vec3{h.x,0,segment};
      if(nr)streetTag(solidBox(p-half,p+half+vec3{0,.86f,0},SF_CONCRETE),p,ST_QUAY,true);
      if(streetDown(p,ST_QUAY)){
        streetRemnant(p,axis,segment,true);
        continue;
      }
      vec3 skin=half-axis*std::min(.003f,segment*.1f);
      m.st=curb;
      m.box(p+vec3{0,.4f,0},skin+vec3{0,.4f,0});
      m.st=S(0x253342,M_PLAIN,.29f);
      m.box(p+vec3{0,.762f,0},skin+vec3{.036f,.06f,.036f}-axis*.036f);
      m.st=S(0xef9648,M_PLAIN,.40f,.38f);
      m.box(p+vec3{0,.664f,0},skin+vec3{.014f,.028f,.014f}-axis*.014f);
    }
  }
  // A crushed freight stack leaves buckled ribs and collapsed corrugation.
  void streetCrate(vec3 p,float w,float h) {
    MB m=mb();
    m.st=S(0x3c3939,M_CORRUGATE,.67f,0,.26f);
    m.box(p+vec3{0,.04f,0},{w,.04f,h});
    if(farView)return;
    const vec3 up{0,1,0};
    for(float side:{-1.f,1.f})for(int j=0;j<7;j++){
      float x=-w+j*w*2/7;
      vec3 a=p+vec3{x,.08f,h*side},b=a+vec3{w*2/7,0,0};
      vec3 bend={.08f,.055f+.09f*sinf(j*13.9f+side),-.28f*side};
      vec3 u=a+bend+up*.05f,v=b+bend+up*.02f;
      m.st=S(j%2?0x473632:0x433e3e,M_STEEL,.48f,0,.38f);
      m.quad(a,b,v,u);m.quad(u,v,b,a);
      m.cyl(u,v,.027f,.035f,5);
    }
  }
  void hAccess(int idx,bool nearDetail) {
    vec3 o=hStopPoint(idx);
    if(nearDetail)station(o-vec3{0,0,.95f},0);
    MB m=mb(); m.X=mTrans(o);
    Finish slate=S(0x152635,M_METAL,.24f,0,.6f);
    unsigned c=hFill[districtAt(o)];
    m.st=slate;
    m.box({.1f,3.11f,0},{2.68f,.18f,1.32f});
    for(float s:{-1.f,1.f}){
      m.st=slate;
      m.box({2.19f,1.61f,s*.72f},{.17f,1.61f,.1f});
      m.box({.1f,3.38f,s*1.24f},{2.65f,.38f,.085f});
      m.st=S(c,M_GLOW,.4f,.8f);
      m.box({.1f,2.94f,s*1.24f},{2.67f,.037f,.09f});
      m.box({2.03f,1.95f,s*.72f},{.04f,.97f,.11f});
      decal(m,{.1f-s*2.51f,3.02f,s*1.34f},{s*5.02f,0,0},{0,.71f,0},tStation[idx],.56f);
    }
    if(nearDetail)lights.push_back({o+vec3{-2,2.76f,0},rgb(c)*6.5f,10,{},0});
  }

  inline static vec4 hGate;
  void transferArch(bool nearDetail) {
    vec3 o=transitPoint();
    MB m=mb(); m.X=mTrans(o);
    unsigned rail = transitHome?0x55ffe5:0xffae41, steel=transitHome?0x253444:0x38414a;
    Finish iron=S(steel,M_METAL,.33f,0,.7f),light=S(rail,M_GLOW,.4f,.78f);
    m.st=iron;
    m.box({0,3.55f,.34f},{2.64f,.58f,1.43f});
    for(float a:{-1.f,1.f}){
      m.st=iron;
      m.box({a*2.15f,1.6f,.63f},{.21f,1.6f,.91f});
      m.box({a*2.15f,.23f,.63f},{.31f,.23f,1.05f});
      m.st=light;
      m.box({a*2.15f,1.7f,-.3f},{.085f,1.3f,.04f});
      if(nearDetail) solidBox(o+vec3{a*2.15f-.3f,0,-.4f},o+vec3{a*2.15f+.3f,3,1.7f},SF_METAL);
    }
    m.st=light;
    m.box({0,2.95f,-.77f},{2.4f,.04f,.05f});
    for(float s:{-1.f,1.f})
      decal(m,{-s*2.54f,3.04f,.34f+s*1.45f},{s*5.08f,0,0},{0,1.02f,0},hGate,.5f);
    if (!nearDetail) return;
    if(transitHome)for (int i=0;i<5;i++){
      m.st=light;
      m.box({0,.017f,1.4f-i*.6f},{1.85f,.006f,.029f});
      m.box({0,2.93f,1.4f-i*.45f},{2,.025f,.03f});
    }
    lights.push_back({o+vec3{0,2.7f,-1},rgb(rail)*6,10,{},0});
  }
  Mesh mesh, glass;
  std::vector<LotCar> lotCars;
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Emitter> emit;
  std::vector<Light> lights;
  std::vector<Prop> props;
  vec3 fountain{-28,0,281};
  float fountainR = 3.7f, fountainY = .42f;

  // ---- collision ----
  int solid(SolidType t, vec3 c, vec3 h, float yaw, float y0, float ya, float yb, int surf, bool thin = false) {
    Solid s;
    s.t = t;
    s.cx = c.x;
    s.cz = c.z;
    s.hx = h.x;
    s.hz = h.z;
    s.cs = cosf(yaw);
    s.sn = sinf(yaw);
    s.y0 = y0;
    s.ya = ya;
    s.yb = yb;
    s.surf = surf;
    s.thin = thin;
    float w = 2 * h.x, H = yb - ya;
    s.R = t == SOL_QUARTER ? (w * w + H * H) / (2 * H) : 0;
    sol.push_back(s);
    return (int)sol.size() - 1;
  }
  int solidBox(vec3 lo, vec3 hi, int surf, bool thin = false) {
    vec3 c = (lo + hi) * .5f;
    return solid(SOL_BOX, c, (hi - lo) * .5f, 0, lo.y, hi.y, hi.y, surf, thin);
  }
  // Prism over a convex outline on the map (x, z), any winding, up to six corners.
  int solidPoly(const Poly &p, float y0, float y1, int surf, bool thin = false) {
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    vec2 c = (lo + hi) * .5f;
    int i = solid(SOL_POLY, {c.x, 0, c.y}, {(hi.x - lo.x) * .5f, 0, (hi.y - lo.y) * .5f}, 0, y0, y1, y1, surf, thin);
    Solid &s = sol[i];
    s.np = std::min(6, (int)p.size());
    bool rev = polyArea(p) < 0;
    for (int k = 0; k < s.np; k++) s.pt[k] = p[rev ? s.np - 1 - k : k] - c;
    return i;
  }
  void storeys(int i, float g, float f) {
    sol[i].G = g;
    sol[i].F = f;
  }  // tells a house how high its floors are, for when a hole is made in it
  // While a tile is being built only its own solids and the land exist.
  Ground ground(float x, float z, float yMax) const {
    Ground g{terrainY(x, z), {0, 1, 0}, SF_ASPHALT, -1};
    for (size_t i = 0; i < sol.size(); i++) {
      const Solid &s = sol[i];
      float u, v;
      if (s.vacant()) continue;
      if (!s.local(x, z, u, v)) continue;
      float y = s.top(u);
      if (y <= yMax && y > g.y) {
        g.y = y;
        g.surf = s.surf;
        g.id = (int)i;
      }
    }
    return g;
  }
  Rail &rail(std::vector<vec3> p, int surf, const char *name, bool closed = false) {
    Rail r;
    r.p = std::move(p);
    r.surf = surf;
    r.name = name;
    r.closed = closed;
    r.finish();
    rails.push_back(r);
    return rails.back();
  }

  void edges() {  // work out which rails are the edge of a ledge, and how wide its top is
    for (Rail &q : rails) {
      vec3 d, c = q.at(q.total * .45f, &d), s = norm(cross(d, vec3{0, 1, 0}));
      float w[2] = {0, 0};
      for (int k = 0; k < 2; k++)
        for (float x = .06f; x < 3; x += .06f) {
          vec3 p = c + s * (k ? -x : x);
          if (fabsf(ground(p.x, p.z, c.y + .08f).y - c.y) > .09f) break;
          w[k] = x;
        }
      q.side = w[0] < .05f && w[1] < .05f ? 0 : w[0] > w[1] ? 1 : -1;
      float t = std::max(w[0], w[1]);
      q.in = t < 1.15f ? std::max(.3f, t * .5f + .06f) : .3f;
    }
  }
  // Lifts fixtures out of the pavement and drops the ones that ended up inside a wall, under a low deck or on top of their double.
  void settle() {
    std::vector<Prop> keep;
    for (Prop &q : props) {
      const float h = PROPS[q.kind].h;
      const bool tree = q.kind >= PR_TREE_A && q.kind <= PR_TREE_C, tall = tree || q.kind == PR_LAMP;
      bool bad = false;
      float u, v, y = terrainY(q.p.x, q.p.z);
      if (q.kind != PR_SHED && q.kind != PR_TOLLARM) {
        for (const Solid &s : sol) {
          if (!s.local(q.p.x, q.p.z, u, v)) continue;
          float t = s.top(u);
          if (t < q.p.y + .35f)
            y = std::max(y, t);
          else if (s.y0 < q.p.y + .6f && t > q.p.y + .7f)
            bad = true;
          else if (tall && s.y0 > q.p.y + .8f && s.y0 < q.p.y + h - .3f)
            bad = true;
        }
        if (y > q.p.y + .02f && !tree) q.p.y = y;
      }
      for (const Prop &o : keep)
        if (o.kind == q.kind && len(o.p - q.p) < .4f) bad = true;
      if (!bad) keep.push_back(q);
    }
    props.swap(keep);
  }

  // ---- small building blocks ----
  MB mb() { return MB(&mesh); }
  void slab(vec3 lo, vec3 hi, Finish s, int surf, bool thin = false) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, hi);
    solidBox(lo, hi, surf, thin);
  }
  // Axis-aligned ledge: chamfered block whose long top edges can be ground.
  void ledge(vec3 lo, vec3 hi, Finish s, int surf, const char *name, Finish cap, bool capMetal = true) {
    MB m = mb();
    m.st = s;
    m.bbox(lo, {hi.x, hi.y - .06f, hi.z});
    m.st = cap;
    m.bbox({lo.x - .03f, hi.y - .06f, lo.z - .03f}, {hi.x + .03f, hi.y, hi.z + .03f});
    solidBox(lo, hi, surf, hi.y - lo.y < 1.2f);
    int e = capMetal ? SF_METAL : SF_CONCRETE;
    float y = hi.y;
    if (hi.x - lo.x >= hi.z - lo.z) {
      rail({{lo.x, y, lo.z}, {hi.x, y, lo.z}}, e, name);
      rail({{lo.x, y, hi.z}, {hi.x, y, hi.z}}, e, name);
    } else {
      rail({{lo.x, y, lo.z}, {lo.x, y, hi.z}}, e, name);
      rail({{hi.x, y, lo.z}, {hi.x, y, hi.z}}, e, name);
    }
  }
  void pipeRail(vec3 a, vec3 b, float r, Finish s, const char *name, float postEvery, bool square = false) {
    MB m = mb();
    m.st = s;
    vec3 d = norm(b - a);
    if (square) {
      mat4 X = mTrans((a + b) * .5f - vec3{0, r, 0}) * mQuat(qbasis(d, {0, 1, 0}));
      m.X = X;
      m.box({0, 0, 0}, {len(b - a) * .5f, r, r * 1.2f});
      m.X = mat4();
    } else {
      m.cyl(a - vec3{0, r, 0}, b - vec3{0, r, 0}, r, r, 10);
      m.ball(a - vec3{0, r, 0}, {r, r, r}, 10, 6);
      m.ball(b - vec3{0, r, 0}, {r, r, r}, 10, 6);
    }
    int n = std::max(1, (int)(len(b - a) / postEvery));
    for (int i = 0; i <= n; i++) {
      vec3 q = lerpM(a + d * .15f, b - d * .15f, (float)i / n);
      float gy = ground(q.x, q.z, q.y - .1f).y;
      m.cyl({q.x, gy, q.z}, {q.x, q.y - r, q.z}, r * .85f, r * .85f, 8, false);
      m.cyl({q.x, gy, q.z}, {q.x, gy + .015f, q.z}, r * 2.4f, r * 2.4f, 10);
    }
    rail({a, b}, SF_METAL, name);
  }
  void sign(vec3 a, vec3 r, vec3 u, vec4 uv, float emis = 0, vec3 tint = {1, 1, 1}, bool opaque = false) {
    MB m = mb();
    m.st = S(tint, M_SIGN, .55f, emis, opaque ? 1 : 0);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }

  // A fixture that can be hit: drawn as an instance of its prototype. y is the ground it stands on.
  void prop(int kind, vec3 p, float yaw = 0) {
    if (underDeck(p, PROPS[kind].h)) return;
    Prop q;
    q.kind = kind;
    q.p = p;
    q.yaw = yaw;
    props.push_back(q);
  }

