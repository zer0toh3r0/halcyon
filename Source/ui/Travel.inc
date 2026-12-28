// ============================================================================
//  21. CITY PLAN
//      One drawing of the whole city as soft-edged polygons, built once from
//      gMap, turned and scaled on the GPU. The radar is a round window onto it,
//      the big map the same drawing with names, a legend and a pin.
// ============================================================================
#include <future>

static const char *VS_PLAN = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aN; layout(location=2) in vec3 aW; layout(location=3) in vec4 aC; uniform vec2 uX,uY,uO,uScr; uniform float uPpm; out vec4 vC;
void main(){ vec2 q=aP+aN*(max(aW.x,aW.y/uPpm)+(aW.z-.5)/uPpm),s=vec2(dot(uX,q),dot(uY,q))+uO; vC=vec4(aC.rgb,aC.a*(1.-aW.z)); gl_Position=vec4(s.x/uScr.x*2.-1.,1.-s.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_PLAN = R"GLSL(
in vec4 vC; out vec4 o; uniform vec3 uRound; void main(){ o=vC; if(uRound.z>0.) o.a*=clamp(uRound.z-distance(gl_FragCoord.xy,uRound.xy)+.5,0.,1.); }
)GLSL";

struct Chart {
  struct V {
    float x, z, nx, nz, w, least, out;
    uint8_t c[4];
  };  // the corner moves along n by w metres, by `least` pixels at the least, and half a pixel in or out for the soft edge
  static constexpr unsigned WATER = 0x071932, ROAD = 0x5886b3, WALK = 0x273253, LAND = 0x13182e, GREEN = 0x135353, SAND = 0x645278, WAY = 0xfbb51c,
                            HOT = 0xd9b98a;
  std::vector<V> vb;
  GLuint vao = 0, vbo = 0, rao = 0, rbo = 0;
  GLsizei n = 0, rn = 0;
  Prog prog;
  struct Part {
    vec2 c;
    float r;
    GLint first;
    GLsizei n;
  };
  std::vector<Part> part;
  std::vector<GLint> from;
  std::vector<GLsizei> many;
  struct Mark {
    const char *name;
    vec2 p;
    int tier;
  };
  std::vector<Mark> marks;
  std::vector<Blip> fixed;  // names on the big map; places that are always on it

  // A corner post can be less than ten metres from its front desk. Keep
  // the two pins separate at street scale without stacking them when zoomed
  // out. Only the station is a fast travel destination.
  std::array<Blip,DS_COUNT> beats{};
  bool showBeat(int i,float scale) const {
    return scale*len(flat(beats[i].p-HCPD::station(i).p))>17.f &&
        (!missions.race.registeredGrid || missions.race.over || missions.race.gate.empty());
  }
  // ---- drawing it ----
  void put(vec2 p, vec2 q, float w, float least, float out, vec4 c) {
    V v{p.x, p.y, q.x, q.y, w, least, out, {Ink::b8(c.x), Ink::b8(c.y), Ink::b8(c.z), Ink::b8(c.w)}};
    vb.push_back(v);
  }
  void fill(const Poly &q, vec4 c) {
    const size_t N = q.size();
    if (N < 3) return;
    float s = polyArea(q) > 0 ? 1.f : -1.f;
    std::vector<vec2> u(N);
    vec2 m{0, 0};
    for (size_t i = 0; i < N; i++) {
      m = m + q[i] * (1.f / N);
      vec2 a = norm(q[i] - q[(i + N - 1) % N]), b = norm(q[(i + 1) % N] - q[i]), k = norm(vec2{a.y + b.y, -a.x - b.x} * s);
      u[i] = k * (1 / std::max(.4f, dot(k, vec2{b.y, -b.x} * s)));
    }
    for (size_t i = 0; i < N; i++) {
      size_t j = (i + 1) % N;
      put(m, {0, 0}, 0, 0, 0, c);
      put(q[i], u[i], 0, 0, 0, c);
      put(q[j], u[j], 0, 0, 0, c);
      for (int k : {0, 1, 2, 0, 2, 3}) {
        bool a = k == 0 || k == 3;
        put(q[a ? i : j], u[a ? i : j], 0, 0, k > 1 ? 1.f : 0.f, c);
      }
    }
  }
  void rect(float x0, float z0, float x1, float z1, vec4 c) { fill({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, c); }
  void disc(float x, float z, float r, vec4 c, float ry = -1) {
    Poly q;
    for (int i = 0; i < 28; i++) q.push_back({x + r * cosf(TAU * i / 28), z + (ry > 0 ? ry : r) * sinf(TAU * i / 28)});
    fill(q, c);
  }
  void band(const std::vector<vec2> &p, float hw, float least, vec4 c) {
    const size_t N = p.size();
    if (N < 2) return;
    std::vector<vec2> u(N);
    for (size_t i = 0; i < N; i++) {
      vec2 a = norm(p[std::max<size_t>(i, 1)] - p[std::max<size_t>(i, 1) - 1]), b = norm(p[std::min(i + 1, N - 1)] - p[std::min(i + 1, N - 1) - 1]),
           k = norm(vec2{-a.y - b.y, a.x + b.x});
      u[i] = k * (1 / std::max(.5f, dot(k, vec2{-b.y, b.x})));
    }
    for (size_t i = 0; i + 1 < N; i++) {
      vec2 a = p[i], b = p[i + 1], ua = u[i], ub = u[i + 1];
      put(a, ua, hw, least, 0, c);
      put(b, ub, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua * -1.f, hw, least, 0, c);
      for (float s : {1.f, -1.f})
        for (int k : {0, 1, 2, 0, 2, 3}) {
          bool e = k == 0 || k == 3;
          put(e ? a : b, (e ? ua : ub) * s, hw, least, k > 1 ? 1.f : 0.f, c);
        }
    }
  }
  static std::vector<vec2> flatten(const std::vector<vec3> &p, float ext = 0) {
    std::vector<vec2> o;
    for (vec3 v : p)
      if (o.empty() || len(vec2{v.x, v.z} - o.back()) > .5f) o.push_back({v.x, v.z});
    if (ext > 0 && o.size() > 1) {
      o.front() = o.front() - norm(o[1] - o[0]) * ext;
      size_t k = o.size() - 1;
      o[k] = o[k] + norm(o[k] - o[k - 1]) * ext;
    }
    return o;
  }

  void build() {
    auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
    const float FAR = 4200;
    const vec4 road = C(ROAD), walk = C(WALK), dim = C(0x403e46);
    for(auto &s:halLandmass)rect(s.x0,s.z0,s.x1,s.z1,C(0x243546));
    for(auto &b:gMap.block){
      int area=districtAt({(b.x0+b.x1)*.5f,0,(b.z0+b.z1)*.5f});
      for(auto &p:b.pad){
        fill(p,C(0x354858));
        if(!RoadMap::canalPlot(b.i,b.n)){
          fill(insetPoly(p,[](vec2){return 6.5f;}),RoadMap::reservedPlot(b.i,b.n)?C(0x524760):C(0x172637));
          fill(insetPoly(p,[](vec2){return 7.5f;}),C(hKey[area],.105f));
        }
      }
    }
    for(int pass=0;pass<2;pass++)for(const Road&r:gMap.road){
      if((r.hw>=11)!=(pass==1))continue;
      auto strip=flatten(r.p,3);
      if(r.kind==RK_BRIDGE)band(strip,r.hw+8,1.3f,C(0x45596b));
      band(strip,r.hw,pass?1.12f:.65f,r.hw==11?C(0x4ab4c3):r.hw==13?C(0xc8aa72):r.kind==RK_BRIDGE?C(0x8dd3ca):C(0x83909c));
    }
  }
  // Outlines of the great buildings, each in a warmer tone than the rows around it.
  void special(const Block &b) {
    const vec4 c = Ink::C(0x5c4b37), hi = Ink::C(0x8f7043), g = Ink::C(GREEN);
    const float x0 = b.x0 + 6, x1 = b.x1 - 6, z0 = b.z0 + 6, z1 = b.z1 - 6, cx = (x0 + x1) * .5f, cz = (z0 + z1) * .5f;
    auto whole = [&](vec4 k) {
      for (auto &p : b.pad) fill(insetPoly(p, [](vec2) { return 6.f; }), k);
    };
    switch (b.special) {
      case BK_GARDEN:
        rect(cx + 34, z0, x1, z1, c);
        disc(cx - 14, cz, 34, hi, 25);
        break;
      case BK_BRYANT:
        if (b.n == 41) break;
        {
          float a = avX(b.i) + avHW(b.i), e = avX(b.i + 1) - avHW(b.i + 1), t = b.z0, u = b.z1;
          rect(a, t, e, u, Ink::C(WALK));
          rect(a + 7, t + 8, a + 84, u - 8, g);
          rect(a + 18, t + 22, a + 74, u - 22, Ink::C(0x4c7a40));
          rect(a + 96, t + 10, e - 8, u - 10, hi);
        }
        break;
      case BK_EMPIRE:
        whole(c);
        rect(cx - 8, cz - 16, cx + 46, cz + 16, hi);
        break;
      case BK_ROCK:
        whole(c);
        if (b.n == 49)
          rect(x0 + 8, cz - 11, cx + 8, cz + 11, hi);
        else
          rect(x0 + 6, z0 + 4, x0 + 40, z1 - 4, hi);
        rect(cx + 18, cz - 9, x1 - 8, cz + 9, Ink::C(WALK));
        break;
      case BK_PATRICK:
        rect(x0, cz - 13, x1 - 40, cz + 13, hi);
        rect(cx - 2, cz - 22, cx + 14, cz + 22, hi);
        break;
      case BK_CIRCLE:
        whole(c);
        break;
      case BK_JAVITS:
        rect(x0 + 4, z0 - 4, x1 - 4, z1 + 4, Ink::C(0x465a5c));
        rect(x0 + 30, z0 - 4, x1 - 30, z1 + 4, Ink::C(0x5a7376));
        break;
      case BK_CHRYSLER:
        whole(c);
        rect(x0 + 12, cz - 15, x0 + 42, cz + 15, hi);
        break;
      case BK_CENTRAL:
        whole(c);
        rect(x0 + 10, z0 + 4, x1 - 60, z1 - 4, hi);
        break;
      case BK_LEVER:
        rect(x0, z0 + 8, x0 + 60, z1 - 8, c);
        rect(cx + 20, z0, x1, z1, c);
        break;
      default:
        whole(c);
    }
  }
  void cut(vec2 at, float r) {
    GLint a = part.empty() ? 0 : part.back().first + part.back().n;
    if ((GLint)vb.size() > a) part.push_back({at, r, a, (GLsizei)((GLint)vb.size() - a)});
  }  // closes a piece of the drawing that can be left out when it is far away
  void init() {
    prog = makeProg("plan", VS_PLAN, FS_PLAN, "", false, false);
    build();
    cut({0, 0}, 1e9f);
    n = (GLsizei)vb.size();
    auto arrays = [](GLuint &a, GLuint &b) {
      glGenVertexArrays(1, &a);
      glGenBuffers(1, &b);
      glBindVertexArray(a);
      glBindBuffer(GL_ARRAY_BUFFER, b);
      static const int k[] = {2, 2, 3};
      size_t o = 0;
      for (int i = 0; i < 3; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, k[i], GL_FLOAT, 0, sizeof(V), (void *)o);
        o += k[i] * 4;
      }
      glEnableVertexAttribArray(3);
      glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(V), (void *)o);
    };
    arrays(vao, vbo);
    glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STATIC_DRAW);
    arrays(rao, rbo);
    std::vector<V>().swap(vb);
    for(int j=0;j<DS_COUNT;++j)marks.push_back({hLandmark[j],j==DS_OLD_TOWN?vec2{-900,235}:j==DS_ROOKERY?vec2{520,940}:hHub[j]+vec2{47,-48},1});
    for(int i=0;i<H_STOP_N;++i)fixed.push_back({hStopPoint(i)-vec3{3.2f,0,0},0x71ebd2,BI_SUBWAY,false,hStations[i].name});
    for (int law = 0; law < 2; law++) {
      std::vector<const void *> seen;
      for (auto &j : gMap.node) {
        auto &r = player.refuge(j.p, law);
        if (std::find(seen.begin(), seen.end(), &r) != seen.end()) continue;
        seen.push_back(&r);
        fixed.push_back({r.p, law ? 0x3d7bffu : 0xf4f1e8u, law ? BI_PRECINCT : BI_HOSPITAL, false, r.name});
      }
    }
    for(int i=0;i<DS_COUNT;i++)beats[i]={HCPD::corner(i).p,0x68f7dd,BI_PRECINCT,false,"HCPD / Warden post"};
    for(auto &d:venues)fixed.push_back({d.foot(),clubList[&d-venues].accent,BI_VENUE,false,clubList[&d-venues].house});
    fixed.push_back({{-634,15,970},0x52e6ff,BI_STUNT,false,"QUAY 87   /   JETS"});
    fixed.push_back({transitPoint(), 0x37e1d0, BI_TRANSIT, false, transitLabel()});
    fixed.push_back({{24,0,278},0x62d884,BI_SKATE,false,"THE SKATE BLOCK"});
  }

  // ---- views ----
  struct Eye {
    vec2 at{0, 0};
    float k = 1, a = 0;
    vec2 mid{0, 0};
    vec2 to(vec2 w) const {
      vec2 d = (w - at) * k;
      float c = cosf(a), s = sinf(a);
      return {mid.x + d.x * c - d.y * s, mid.y + d.x * s + d.y * c};
    }
    vec2 back(vec2 q) const {
      vec2 d = (q - mid) * (1 / k);
      float c = cosf(a), s = sinf(a);
      return {at.x + d.x * c + d.y * s, at.y - d.x * s + d.y * c};
    }
  };                                        // world point `at` lands on `mid`, k canvas units to the metre, turned by a
  void render(const Eye &e, float round) {  // round > 0 cuts a circle of that radius out of it
    ink.flush();
    glBindFramebuffer(GL_FRAMEBUFFER, ink.fb);
    glViewport(0, 0, ink.pw, ink.ph);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    float c = cosf(e.a) * e.k, s = sinf(e.a) * e.k, u = 1 / ink.px;
    prog.use();
    prog.v2("uX", c, -s);
    prog.v2("uY", s, c);
    prog.v2("uO", e.mid.x - c * e.at.x + s * e.at.y, e.mid.y - s * e.at.x - c * e.at.y);
    prog.v2("uScr", ink.W, ink.H);
    prog.f("uPpm", e.k * u);
    prog.v3("uRound", {e.mid.x * u, ink.ph - e.mid.y * u, round * u});
    if (round > 0) {
      glEnable(GL_SCISSOR_TEST);
      glScissor((int)((e.mid.x - round) * u) - 1, (int)(ink.ph - (e.mid.y + round) * u) - 1, (int)(2 * round * u) + 3, (int)(2 * round * u) + 3);
    }
    from.clear();
    many.clear();
    const float R_ = (round > 0 ? round : len(vec2{ink.W, ink.H}) * .5f) / e.k;
    const vec2 mid = e.back(round > 0 ? e.mid : vec2{ink.W * .5f, ink.H * .5f});
    for (auto &q : part)
      if (len(q.c - mid) < R_ + q.r) {
        if (!from.empty() && from.back() + many.back() == q.first)
          many.back() += q.n;
        else {
          from.push_back(q.first);
          many.push_back(q.n);
        }
      }
    glBindVertexArray(vao);
    glMultiDrawArrays(GL_TRIANGLES, from.data(), many.data(), (GLsizei)from.size());
    if (rn) {
      glBindVertexArray(rao);
      glDrawArrays(GL_TRIANGLES, 0, rn);
    }
    if (round > 0) glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
  }

  // ---- the way to go: worked out beside the frame, since it can take milliseconds ----
  std::vector<vec3> way;
  std::future<std::vector<vec3>> job;
  float wayT = 9;
  vec3 wayTo{1e9f, 0, 0}, wayAsk{1e9f, 0, 0};
  size_t wayAt = 0;
  void routing(float dt, vec3 from, vec3 head) {
    bool on = gDash.goalOn || gDash.pinOn;
    vec3 to = gDash.goalOn ? gDash.goal : gDash.pin;
    wayT += dt;
    if (job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      way = job.get();
      wayTo = wayAsk;
      wayAt = 0;
    }
    if (!on) {
      way.clear();
      rn = 0;
      wayTo.x = 1e9f;
      wayT = 9;
      return;
    }
    float off = 0;
    if (way.size() > 1) {
      float best = 1e18f;
      size_t at = wayAt;
      for (size_t i = wayAt; i + 1 < way.size() && i < wayAt + 24; i++) {
        vec3 e = flat(way[i + 1] - way[i]), d = flat(from - way[i]);
        float t = sat(dot(d, e) / std::max(1e-3f, dot(e, e))), q = len(d - e * t);
        if (q < best) {
          best = q;
          at = i;
        }
      }
      wayAt = at;
      off = best;
    }
    // The street GPS can snap a gate on the centre line to the opposing
    // carriageway and suggest a detour around a block. Registered course
    // legs were surveyed against the road centre lines. Follow the actual
    // leg while the driver is in its corridor. Use normal GPS off course.
    const Race &qRace=missions.race;
    bool onLeg=false;
    if(qRace.registeredGrid && !qRace.over && qRace.at>0 &&
       qRace.at<=qRace.last() && gDash.goalOn && len2(qRace.g(qRace.at)-to)<.01f){
      vec3 a=qRace.g(qRace.at-1),leg=flat(to-a);
      vec3 pos=flat(from-a);
      vec3 closest=leg*sat(dot(leg,pos)/std::max(.01f,len2(leg)));
      onLeg=len2(pos-closest)<16.f*16.f;
    }
    if (!onLeg && !job.valid() && (len(to - wayTo) > 4 || wayT > 1.6f || (off > 30 && wayT > .5f))) {
      wayT = 0;
      wayAsk = to;
      job = std::async(std::launch::async, [from, to, head] {
        auto w = gMap.route(from, to, head);
        if (!w.empty()) return w;
        vec3 q = to;
        float d = 1e9f;
        for (auto &n : gMap.node)
          if (len(flat(n.p - to)) < d) {
            d = len(flat(n.p - to));
            q = n.p;
          }
        return gMap.route(from, q, head);
      });
    }
    std::vector<vec2> p;
    if(onLeg){
      if(len2(flat(to-from))>4)p={{from.x,from.z},{to.x,to.z}};
    }else if (len(flat(to - from)) > 14 && way.size() > 1) {
      for (size_t i = wayAt + 1; i < way.size(); i++) p.push_back({way[i].x, way[i].z});
      vec2 me{from.x, from.z};
      if (!p.empty() && len(p[0] - me) > 1) p.insert(p.begin(), me);
      std::vector<vec2> q;
      for (vec2 v : p)
        if (q.empty() || len(v - q.back()) > 2.5f) q.push_back(v);
      p.swap(q);
      float L = 0, straight = len(flat(to - from));
      for (size_t i = 0; i + 1 < p.size(); i++) L += len(p[i + 1] - p[i]);
      if (!hero.riding() && straight < 130 && L > 2 * straight) p = {me, {to.x, to.z}};
    }  // on foot nobody walks round the block for the traffic's sake
    vb.clear();
    if (p.size() > 1) {
      band(p, 3.4f, 3.1f, Ink::C(0x1b1403));
      band(p, 2.2f, 1.9f, Ink::C(gDash.goalOn ? WAY : 0xff5fa8));
    }
    rn = (GLsizei)vb.size();
    if (rn) {
      glBindBuffer(GL_ARRAY_BUFFER, rbo);
      glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
    }
  }

  // ---- blips ----
  static int iconOf(int b) {
    static const int k[] = {IC_DOT,    IC_FLAG, IC_PHONE, IC_COP,   IC_CAR,   IC_SPRAY, IC_PISTOL, IC_CROSS,
                            IC_SHIELD, IC_JOB,  IC_RAMP,  IC_CASH,  IC_SKULL, IC_SMILE, IC_BOARD,  IC_SKULL,
                            IC_CASH,   IC_SKULL, IC_PIN, IC_CHEV, IC_STAR, IC_FLAG};
    return b >= 0 && b < BI_N ? k[b] : (int)IC_DOT;
  }
  static bool pale(unsigned c) {
    vec3 k = rgb(c);
    return k.x * .3f + k.y * .6f + k.z * .1f > .42f;
  }
  void blip(float x, float y, const Blip &b, float t, float sz, float dy = 0, float a = 1) {
    if(b.icon==BI_PRECINCT){
      // A split chevron on a pentagonal shield matches the facade seal.
      const float u=sz*.63f;
      auto shield=[&](float k,unsigned c){
        float v=u*k;
        ink.poly({{x-.86f*v,y-.91f*v},{x+.86f*v,y-.91f*v},{x+.77f*v,y+.34f*v},{x,y+1.04f*v},
                  {x-.77f*v,y+.34f*v}},Ink::C(c,a));
      };
      bool post=b.col==0x68f7dd;
      shield(1.13f,0x030a20);shield(1.f,post?0x68f7dd:0x89eaff);shield(.84f,post?0x075952:0x133d91);
      if(post)ink.line({x-.48f*u,y-.47f*u},{x+.48f*u,y-.47f*u},.18f*u,Ink::C(0xeaffff,a));
      for(float f:{-1.f,1.f})
        ink.line({x+u*.48f*f,y-.24f*u},{x,y+.24f*u},.23f*u,Ink::C(0xeaffff,a));
      return;
    }
    if (b.icon == BI_COP) {
      bool r = fmodf(t, .5f) < .25f;
      ink.disc(x, y, sz * .42f, Ink::C(r ? 0xff3b2a : 0x3d7bff, a), sz * .12f, Ink::C(Ink::NIGHT));
      ink.disc(x, y, sz * .8f, Ink::C(r ? 0xff3b2a : 0x3d7bff, .18f * a));
      return;
    }
    if (b.icon==BI_LAST){
      float u=sz*.78f;auto diamond=[&](float r,unsigned color){ink.poly({{x,y-r},{x+r,y},{x,y+r},{x-r,y}},Ink::C(color,a));};
      diamond(u*1.14f,0x191426);diamond(u,0xffcf73);diamond(u*.77f,0x191426);
      ink.poly({{x-u*.33f,y-u*.41f},{x+u*.33f,y-u*.41f},{x,y+.06f*u}},Ink::C(0xffcf73,a));
      ink.poly({{x-u*.33f,y+u*.41f},{x+u*.33f,y+u*.41f},{x,y-.06f*u}},Ink::C(0xffcf73,a));
      return;
    }
    if (b.icon == BI_DOT) {
      ink.disc(x, y, sz * .40f, Ink::C(b.col, a), sz * .12f, Ink::C(Ink::NIGHT));
      return;
    }
    if (b.icon == BI_GOAL) {
      float q = fmodf(t, 1.1f) / 1.1f;
      ink.ring(x, y, sz * (.5f + .8f * q), 1.8f, Ink::C(b.col, (1 - q) * a));
    }
    vec4 dark = Ink::C(Ink::NIGHT, a), c = Ink::C(b.col, a);
    ink.box(x - sz * .56f, y - sz * .56f, sz * 1.12f, sz * 1.12f, sz * .30f, c, {0, 0, 0, -1}, sz * .09f, dark);
    ink.icon(iconOf(b.icon), x, y, sz * .74f, pale(b.col) ? dark : Ink::C(Ink::PAPER, a));
    if (fabsf(dy) > 5.5f) {
      Ink::Fx f;
      f.ol = 1.2f;
      ink.icon(IC_CHEV, x + sz * .82f, y + (dy > 0 ? -1.f : 1.f) * sz * .14f, sz * .52f, Ink::C(Ink::PAPER, a), f, dy > 0 ? 0 : PI);
    }
  }
  float zoom = 150, lead = 0;
  double clock = 0;
  // The round window at the lower left: up is where the camera looks.
  void radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a) {
    clock += dt;
    const float t = (float)clock;
    float sp = len(flat(s.vel));
    bool ride = s.mode == PM_CAR || s.mode == PM_BIKE;
    zoom = damp(zoom, ride ? 135 + 4.2f * sp : s.mode == PM_BOARD ? 105 + 3 * sp : 90 + 3 * sp, 1.6f, dt);
    lead = damp(lead, ride ? .34f : .12f, 2, dt);
    vec3 f = v.at - v.eye;
    float yaw = atan2f(f.z, f.x);
    vec3 to = flat(f);
    routing(dt, s.pos, sp > 3 ? norm(flat(s.vel)) : norm(to));
    Eye e;
    e.k = r / zoom;
    e.a = -PI / 2 - yaw;
    e.mid = {cx, cy};
    vec2 fw{cosf(yaw), sinf(yaw)};
    e.at = vec2{s.pos.x, s.pos.z} + fw * (lead * zoom);
    if (a < .02f) return;
    ink.shade(cx - r - 5, cy - r - 2, 2 * r + 10, 2 * r + 12, r + 6, 9, Ink::C(0, .45f));
    ink.disc(cx, cy, r + 5, Ink::C(Ink::NIGHT));
    ink.disc(cx, cy, r, Ink::C(WATER));
    render(e, r - .5f);
    for (const auto &t : gangs.turf) {  // the corners held by each crew, in its colour
      const vec2 q = e.to({t.at.x, t.at.z});
      const float R = 38.f * e.k, d = len(q - e.mid);
      if (d + R > r - 3) continue;
      ink.disc(q.x, q.y, R, Ink::C(GANG_COL[t.owner], .15f));
      ink.ring(q.x, q.y, R, 2.4f, Ink::C(GANG_COL[t.owner], .82f));
    }
    if (gDash.search) {
      vec2 q = e.to({gDash.searchAt.x, gDash.searchAt.z});
      float R_ = gDash.searchR * e.k, d = len(q - e.mid);
      if (d < R_ + r) {
        int m = 40;
        for (int i = 0; i < m; i++) {
          float u = TAU * i / m, w = TAU * (i + .55f) / m;
          vec2 A{q.x + cosf(u) * R_, q.y + sinf(u) * R_}, B{q.x + cosf(w) * R_, q.y + sinf(w) * R_};
          if (len(A - e.mid) < r - 2 && len(B - e.mid) < r - 2) ink.line(A, B, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
        }
      }
    }
    ink.ring(cx, cy, r - 1, 5, Ink::C(0, .20f));
    ink.ring(cx, cy, r + 2.2f, 4.6f, Ink::C(Ink::NIGHT));
    ink.ring(cx, cy, r + 3.4f, 1.3f, Ink::C(Ink::CAB, .95f));
    auto show = [&](const Blip &b, bool rim, float sz) {
      vec2 q = e.to({b.p.x, b.p.z}), d = q - e.mid;
      float L = len(d), R_ = r - sz * .34f;
      if (L > R_) {
        if (!rim) return;
        q = e.mid + d * (R_ / L);
      }
      blip(q.x, q.y, b, t, sz * (L > R_ ? .88f : 1), L > R_ ? 0 : b.p.y - s.pos.y);
    };
    for (auto &b : fixed)
      if (len(flat(b.p - s.pos)) < zoom * 1.5f && (b.icon!=BI_PRECINCT || !missions.race.registeredGrid || missions.race.over || missions.race.gate.empty()))
        show(b, b.edge, 15);
    for (auto &b : gDash.blips)
      if (b.icon != BI_COP) show(b, b.edge, b.icon == BI_DOT ? 13 : 16);
    for (auto &b : gDash.blips)
      if (b.icon == BI_COP) show(b, b.edge, 14);
    if (gDash.pinOn) {
      vec2 q = e.to({gDash.pin.x, gDash.pin.z}), d = q - e.mid;
      if (len(d) > r - 5) q = e.mid + d * ((r - 5) / len(d));
      Ink::Fx k;
      k.ol = 1.8f;
      ink.icon(IC_PIN, q.x, q.y - 7, 20, Ink::C(0xff5fa8), k);
    }
    if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, true, 18);
    vec2 n_ = norm(vec2{-cosf(-PI / 2 - e.a), sinf(-PI / 2 - e.a)});
    float na = -PI / 2 + e.a;
    n_ = {cosf(na), sinf(na)};
    ink.disc(cx + n_.x * (r + 2), cy + n_.y * (r + 2), 8.5f, Ink::C(Ink::CAB), 1.4f, Ink::C(Ink::NIGHT));
    ink.text(FN_CAPS, 11.5f, cx + n_.x * (r + 2), cy + n_.y * (r + 2), Ink::C(Ink::NIGHT), "N", 0);
    vec2 me = e.to({s.pos.x, s.pos.z});
    Ink::Fx fx;
    fx.ol = 1.8f;
    fx.drop = 1.2f;
    ink.icon(IC_ARROW, me.x, me.y, 17, Ink::C(0xffffff), fx, s.heading + e.a + PI / 2);
  }

  // ---- the big map ----
  vec2 look{0, 0}, cur{640, 360};
  float mag = .3f, magTo = .3f, openT = 0;
  bool drag = false, moved = false;
  vec2 grabAt{0, 0}, grabLook{0, 0};
  Eye eye;
  std::string flash;
  float flashT = 9;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> used;
  bool room(float x, float y, float w, float h, bool keep = true) {
    for (auto &b : used)
      if (x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h) return false;
    if (keep) used.push_back({x, y, w, h});
    return true;
  }
  float least() const { return std::max(ink.H / (MAP_Z1 - MAP_Z0 + 60), ink.W / (MAP_X1 - MAP_X0 + 260)); }
  void open(vec3 p) {
    openT = 0;
    look = {p.x, p.z};
    magTo = .62f;
    mag = .9f;
    drag = false;
    cur = {ink.W * .5f, ink.H * .5f};
  }
  // One frame of handling it. mv: held direction keys; zm: +1 in, -1 out; mouse in canvas units; press is held, click a finished press that did not drag.
  // Returns true when a sound should tick.
  int steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok) {
    openT += dt;
    flashT += dt;
    int snd_ = 0;
    magTo = clampf(magTo * expf(zm * 1.7f * dt + wheel * .12f), least(), 2.4f);
    if (mouseMoved) cur = mouse;
    vec2 before = view().back(cur);
    mag = damp(mag, magTo, 12, dt);
    vec2 after = view().back(cur);
    if (openT > .4f) look = look + (before - after);  // zooms about the cursor
    if (len(mv) > 0) {
      look = look + mv * (dt * 620 / mag);
    }
    if (press && !drag) {
      drag = true;
      moved = false;
      grabAt = cur;
      grabLook = look;
    }
    if (!press) drag = false;
    if (drag) {
      if (len(cur - grabAt) > 5) moved = true;
      if (moved) look = grabLook - (cur - grabAt) * (1 / mag);
    }
    float hx = ink.W * .5f / mag, hz = ink.H * .5f / mag, x0 = MAP_X0 - 130, x1 = MAP_X1 + 130, z0 = MAP_Z0 - 30, z1 = MAP_Z1 + 30;
    look.x = x1 - x0 < 2 * hx ? (x0 + x1) * .5f : clampf(look.x, x0 + hx, x1 - hx);
    look.y = z1 - z0 < 2 * hz ? (z0 + z1) * .5f : clampf(look.y, z0 + hz, z1 - hz);
    if ((click && !moved) || ok) {
      vec2 w = view().back(cur);
      if (gDash.pinOn && len(view().to({gDash.pin.x, gDash.pin.z}) - cur) < 16) {
        gDash.pinOn = false;
        flash = "PIN REMOVED";
        snd_ = 2;
      } else {
        vec3 p{w.x, 0, w.y};
        float bd = 15;
        auto near = [&](const Blip &b) {
          float d = len(view().to({b.p.x, b.p.z}) - cur);
          if (d < bd) {
            bd = d;
            p = b.p;
          }
        };
        for (auto &b : fixed) near(b);
        for(int i=0;i<DS_COUNT;i++)if(showBeat(i,mag))near(beats[i]);
        for (auto &b : gDash.blips)
          if (b.icon != BI_COP) near(b);
        p.y = std::max(0.f, W.ground(p.x, p.z, 200).y);
        gDash.pin = p;
        gDash.pinOn = true;
        flash = "PIN SET";
        snd_ = 1;
      }
      flashT = 0;
      wayT = 9;
    }
    return snd_;
  }
  Eye view() const {
    Eye e;
    e.at = look;
    e.k = mag;
    e.a = 0;
    e.mid = {ink.W * .5f, ink.H * .5f};
    return e;
  }
  void name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad = 3, bool must = false, float ol = 2) {
    vec2 q = eye.to(at);
    float w = ink.width(f, sz, s, track) + pad * 2, h = sz * .9f + pad * 2;
    if (rot != 0) std::swap(w, h);
    if (q.x + w < 0 || q.y + h < 0 || q.x - w > ink.W || q.y - h > ink.H) return;
    if (!room(q.x - w * .5f, q.y - h * .5f, w, h) && !must) return;
    Ink::Fx fx;
    fx.ol = ol;
    fx.oc = Ink::C(0x17161c, .85f);
    fx.track = track;
    Ink::Turn t(ink, q.x, q.y, rot);
    ink.text(f, sz, q.x, q.y, c, s, 0, fx);
  }
  void big(const Snap &s, float dt) {
    clock += dt;
    const float t = (float)clock, W_ = ink.W, H = ink.H, a = smooth(0, .22f, openT);
    eye = view();
    routing(dt, s.pos, {0, 0, 0});
    ink.box(0, 0, W_, H, 0, Ink::C(WATER));
    render(eye, 0);
    for (const auto &t : gangs.turf) {  // territory: each held corner swings its whole block into the crew's colour
      const vec2 q = eye.to({t.at.x, t.at.z});
      const float R = 38.f * mag;
      if (q.x + R < 0 || q.y + R < 0 || q.x - R > W_ || q.y - R > H) continue;
      ink.disc(q.x, q.y, R, Ink::C(GANG_COL[t.owner], .17f));
      ink.ring(q.x, q.y, R, 2.6f, Ink::C(GANG_COL[t.owner], .88f));
    }
    used.clear();
    const float k = mag;
    // panels first, so that names keep clear of them
    const float lw = 196, lx = W_ - lw - 24;
    std::vector<std::pair<int, std::string>> leg;
    std::vector<unsigned> lc;
    static const char *what[] = {"",         "Destination", "Phone job", "Police", "Vehicle", "Spray shop", "Weapons", "Hospital", "Police station",
                                 "Side job", "Stunt",       "Money",     "Enemy",  "Friend",  "Skate spot", "Subway, after dark",
                                 "Deal",   "Stash raid",  "Night market", "Archive Line", "Open door", "Last Call"};
    auto note = [&](const Blip &b) {
      if (b.icon <= 0 || b.icon >= BI_N) return;
      for (auto &q : leg)
        if (q.first == b.icon) return;
      leg.push_back({b.icon, what[b.icon]});
      lc.push_back(b.col);
    };
    if (gDash.goalOn) note({gDash.goal, 0xffc531, BI_GOAL, true, nullptr});
    for (auto &b : gDash.blips) note(b);
    for (auto &b : fixed) note(b);
    const float lh = 62 + (leg.size() + 1) * 23.f + 36 + GANG_N * 23.f, ly = 24;
    used.push_back({lx - 4, ly - 4, lw + 8, lh + 8});
    used.push_back({0, 0, 330, 104});
    used.push_back({0, H - 62, W_, 62});
    for (auto &b : fixed) {
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    for (auto &b : gDash.blips) {
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    // Give district names first claim on the overview. Streets and smaller
    // destinations have room when the player zooms in.
    for(int j=0;j<DS_COUNT;++j)name(FN_MARK,clampf(24*sqrtf(k/.5f),16,34),hHub[j]+vec2{0,j==DS_ROOKERY?-64.f:52.f},Ink::C(hKey[j],.96f),DS_NAME[j],0,.06f,5);
    for (int tier = 0; tier < (k > .7f ? 2 : 1); tier++)
      for (auto &m : marks)
        if (m.tier == tier) name(FN_CAPS, tier ? 11.5f : 13, m.p, Ink::C(tier ? 0xf0dcb4 : 0xffe2a0), m.name, 0, .02f, 4);
    name(FN_DIN,22,{-1095,-370},Ink::C(0x87bccc,.85f),"TIDAL BAY",0,.28f,4);
    const float fs = clampf(10.5f * sqrtf(k / .45f), 9.6f, 15);
    auto road = [&](vec2 at, const std::string &s_, float hw, float rot, float tr) {
      bool in = 2 * hw * k > fs * .72f;
      name(FN_DIN, fs, at, in ? Ink::C(0x1d1a20) : Ink::C(Ink::PAPER, .86f), s_, rot, tr, 1.5f, false, in ? 0 : 2);
    };  // on the road itself where it is wide enough, outlined where it is not
    int at=0;
    for(auto &r:gMap.road) {
      if((++at%(k>1.3f?1:k>.62f?3:8))!=0 || r.p.size()<2)continue;
      auto a=r.p.front(),b=r.p.back(),m=(a+b)*.5f;
      float angle=atan2f(b.z-a.z,b.x-a.x);
      if(angle>PI*.5f)angle-=PI;
      if(angle<-PI*.5f)angle+=PI;
      road({m.x,m.z},r.name,r.hw,angle,.035f);
    }
    // what is where
    if (gDash.search) {
      vec2 q = eye.to({gDash.searchAt.x, gDash.searchAt.z});
      ink.disc(q.x, q.y, gDash.searchR * k, Ink::C(0xff4b3a, .13f));
      ink.ring(q.x, q.y, gDash.searchR * k, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
    }
    const Blip *hover = nullptr;
    float hd = 13;
    auto show = [&](const Blip &b, float z) {
      vec2 q = eye.to({b.p.x, b.p.z});
      if (q.x < -20 || q.y < -20 || q.x > W_ + 20 || q.y > H + 20) return;
      blip(q.x, q.y, b, t, z);
      float d = len(q - cur);
      if (b.name && d < hd) {
        hd = d;
        hover = &b;
      }
    };
    for (auto &b : fixed) show(b, 18);
    for(int i=0;i<DS_COUNT;i++)if(showBeat(i,mag))show(beats[i],12);
    for (auto &b : gDash.blips) show(b, 18);
    if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, 21);
    if (gDash.pinOn) {
      vec2 q = eye.to({gDash.pin.x, gDash.pin.z});
      Ink::Fx f;
      f.ol = 2;
      f.drop = 2;
      ink.icon(IC_PIN, q.x, q.y - 13, 30, Ink::C(0xff5fa8), f);
    }
    {
      vec2 q = eye.to({s.pos.x, s.pos.z});
      float u = fmodf(t, 1.4f) / 1.4f;
      ink.ring(q.x, q.y, 8 + 22 * u, 2, Ink::C(0xffffff, 1 - u));
      Ink::Fx f;
      f.ol = 2.4f;
      f.drop = 2;
      ink.icon(IC_ARROW, q.x, q.y, 24, Ink::C(Ink::CAB), f, s.heading + PI / 2);
    }
    // cursor, and what lies under it
    vec2 w = eye.back(cur);
    vec3 w3{w.x, w.x < NJ_SHORE ? NJ_Y : 0, w.y};
    for (int i = 0; i < 4; i++) {
      vec2 d{i == 0 ? 1.f : i == 1 ? -1.f : 0.f, i == 2 ? 1.f : i == 3 ? -1.f : 0.f};
      ink.line(cur + d * 7.f, cur + d * 20.f, 4.4f, Ink::C(Ink::NIGHT, .9f));
      ink.line(cur + d * 8.f, cur + d * 19.f, 2, Ink::C(0xffffff));
    }
    if (hover) {
      float hw = ink.width(FN_CAPS, 14, hover->name) + 22, hx = clampf(cur.x + 18, 8, W_ - hw - 8);
      ink.box(hx, cur.y - 38, hw, 25, 5, Ink::C(Ink::CAB));
      ink.text(FN_CAPS, 14, hx + 11, cur.y - 25.5f, Ink::C(Ink::NIGHT), hover->name);
    }
    ink.side(0, 0, 210, H, Ink::C(Ink::NIGHT, .42f), Ink::C(Ink::NIGHT, 0));
    ink.side(W_ - 210, 0, 210, H, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .42f));
    ink.grad(0, 0, W_, 120, Ink::C(Ink::NIGHT, .75f), Ink::C(Ink::NIGHT, 0));
    ink.grad(0, H - 110, W_, 110, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .85f));
    {
      Ink::Turn tr(ink, 40, 50, -.03f);
      ink.brush(-60, 16, 312, 64, Ink::C(Ink::CAB), .37f, .98f);
      ink.text(FN_STEN, 46, 36, 48, Ink::C(Ink::NIGHT), "THE MAP", -1);
    }
    const char *st = gMap.nameAt(w3);
    std::string here = DS_NAME[districtAt(w3)];
    if (*st) here += std::string("   ") + st;
    Ink::Fx sh;
    sh.ol = 1.6f;
    ink.text(FN_BODY, 17, 36, 92, Ink::C(Ink::PAPER), here, -1, sh);
    const int localMinutes = int(gEnv.hour*60+.001f)%1440;
    ink.text(FN_CAPS, 14, 36, 116, Ink::C(Ink::PAPER),
             fmt("%s   %02d:%02d",transitCity(),localMinutes/60,localMinutes%60), -1, sh);
    ink.text(FN_BODY, 14, 36, 137, Ink::C(0x89fbe4),
             transitHome ? "Archive Line at The Span" : "Archive Line at the bus terminal", -1, sh);
    ink.plate(lx, ly, lw, lh, .84f);
    ink.text(FN_STEN, 19, lx + 16, ly + 22, Ink::C(Ink::CAB), "LEGEND", -1);
    ink.checkRow(lx + 16, ly + 37, lw - 32, 3.4f, .8f);
    float yy = ly + 62;
    ink.icon(IC_ARROW, lx + 27, yy, 18, Ink::C(Ink::CAB));
    ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "You");
    for (size_t i = 0; i < leg.size(); i++) {
      yy += 23;
      blip(lx + 27, yy, {{0, 0, 0}, lc[i], leg[i].first, false, nullptr}, t, 15);
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), leg[i].second);
    }
    yy += 30;
    ink.text(FN_STEN, 16, lx + 16, yy, Ink::C(Ink::CAB), "TERRITORY", -1);
    ink.checkRow(lx + 16, yy + 14, lw - 32, 3.4f, .8f);
    for (int g = 0; g < GANG_N; g++) {
      yy += 23;
      ink.disc(lx + 27, yy, 8.5f, Ink::C(GANG_COL[g]), 1.3f, Ink::C(Ink::NIGHT));
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), GANG_NAME[g]);
      ink.text(FN_TAPE, 13, lx + lw - 16, yy, Ink::C(Ink::PAPER, .72f), fmt("%d", gangs.countOwned(g)), 1);
    }
    float x = 28, y = H - 27;
    struct K {
      const char *k, *d;
    };
    for (auto &e :
         {K{"W A S D", "Move"}, K{"Q E", "Zoom"}, K{"ENTER", gDash.pinOn && len(eye.to({gDash.pin.x, gDash.pin.z}) - cur) < 16 ? "Remove pin" : "Set a pin"},
          K{"R", "Find me"}, K{"M", "Back"}}) {
      x += ink.keys(x, y, e.k, 13) + 8;
      ink.text(FN_BODY, 16, x, y, Ink::C(Ink::PAPER), e.d);
      x += ink.width(FN_BODY, 16, e.d) + 24;
    }
    {
      float m = 200 * k > 170 ? 91.44f : 182.88f, L = m * k;
      x = W_ - 30 - L;
      ink.line({x, y + 5}, {x + L, y + 5}, 2.2f, Ink::C(Ink::PAPER));
      for (float q : {x, x + L}) ink.line({q, y}, {q, y + 6}, 2.2f, Ink::C(Ink::PAPER));
      ink.text(FN_DIN, 15, x + L * .5f, y - 6, Ink::C(Ink::PAPER), fmt("%.0f FT", m / .3048f), 0);
    }
    if (flashT < 1.5f) {
      float q = sat(flashT * 9) * sat((1.5f - flashT) * 4);
      ink.text(FN_STEN, 30, W_ * .5f, H - 92, Ink::C(flash == "PIN SET" ? 0xff8cc2 : Ink::PAPER, q), flash, 0, [] {
        Ink::Fx f;
        f.ol = 2.5f;
        f.drop = 2;
        return f;
      }());
    }
    if (a < 1) ink.box(0, 0, W_, H, 0, Ink::C(Ink::NIGHT, 1 - a));
  }
};
static Chart chart;
// An in-city stop directory on the pause map. The street itself stays
// loaded until a destination has passed the same checks as a walkable spawn.
static const char *localBlock(bool doors=false){
  if(LC::mission&&(!doors||(!LC::room&&LC::mission!=17&&LC::mission!=19)))return "Finish Last Call first";
  if(hero.dead||hero.busted||under::run.on()||under::goingDown())return "Unavailable right now";
  if(hero.heat>0 || gDash.search)return "Lose the police first";
  if(missions.cur>=0||missions.talking()||places.busy()||!missions.race.gate.empty()||
      (drugs.st.raidOn&&drugs.st.raidStage!=0))return "Finish the current activity first";
  if(hero.mode==PM_FOOT && player.ground && player.sexNpc<0 &&
     player.act!=Player::A_FENCE && player.act!=Player::A_CLIMB && player.act!=Player::A_VAULT)return nullptr;
  if(!doors && hero.mode==PM_BOARD && sk8.st==SK_GROUND && sk8.tow<0)return nullptr;
  if(!doors && hero.riding() && hero.veh>=0){
    if(len(cars.v[hero.veh].v)<.8f)return nullptr;
    return "Stop your vehicle to travel";
  }
  return "Stand on foot to continue";
}
// Leases are declared by world/Map. The live unlocks follow the save record,
// which is initialized after the travel UI in this edition.
namespace Bay { static bool access(int site); }
namespace UL { static bool onTrial(); }
struct CityTravel {
  struct Stop{std::string title,detail; vec3 p; unsigned col;int group,icon,door=-1,bay=-1,precinct=-1;};
  enum {DISTRICTS,INSIDE,PLAY,SHOPS,LINE,CREWS,UNDERGROUND,POLICE,GROUPS};
  const char* tabs[GROUPS]={"Districts","Venues","Activities","Services","Subway","Turf","Underground","Police"};
  std::vector<Stop> all;
  std::vector<int> list;
  int group=0,pick=0;
  bool active=false,arrived=false;
  float t=0,fade=0,retry=0;
  std::string banner;
  Chart::Eye map;
  void add(int g,const char* name,vec3 p,unsigned c,int icon,const char *detail=nullptr,int door=-1){
    if(!name||!*name)return;
    for(auto &q:all)if(q.group==g && len2(flat(q.p-p))<4)return;
    all.push_back({name,detail?detail:DS_NAME[districtAt(p)],p,c,g,icon,door});
  }
  static bool leaseMarker(const Blip &b){
    if(!b.name)return false;
    for(int i=0;i<Bay::count;++i)
      if(len2(b.p-Bay::door(i))<.01f&&!strcmp(b.name,Bay::title(i)))return true;
    return false;
  }
  static const char *lock(const Stop &q){
    if(q.bay<0||Bay::access(q.bay))return nullptr;
    return !Bay::access(0)?"Accept Spin's invitation":"Beat Mole in Patch Cable";
  }
  static const char *blocked(const Stop &q){
    if(NW::active())return q.group==POLICE?NW::travelBlock():"On duty   /   Use the Police tab";
    if(auto why=lock(q))return why;
    if(q.bay>=0&&UL::onTrial())return "Return the test car first";
    return localBlock();
  }
  void build(){
    all.clear();
    for(int d=0;d<DS_COUNT;d++){
      vec3 p=districtArrival(d);
      add(DISTRICTS,DS_NAME[d],p,hKey[d],BI_TRANSIT,cityUse[d]);
    }
    for(int i=0;i<venueCount;i++){
      const auto &q=venues[i];int k=q.type;
      add(INSIDE,clubList[i].house,q.foot(),clubList[i].accent,BI_VENUE,clubList[i].name,i);
    }
    add(PLAY,"QUAY 87",{-634,15,970},0x52e6ff,BI_STUNT,"Flight deck");
    add(PLAY,"THE PIT",LAP_AT,0xfba32c,BI_JOB,"Time trial");
    for(auto &q:SPOTS)add(PLAY,q.name,q.p,0xff83c4,BI_SKATE,"Skate spot");
    if(missions.done&2)for(auto &q:RACES)add(PLAY,q.name,q.gate[0],0xff916d,BI_JOB,"Street race");
    for(int k=0;k<ChromeArt::count;++k)
      add(SHOPS,ChromeArt::name(k),ChromeArt::point(k),ChromeArt::accent(k),BI_HOSPITAL,"PATCH   /   Chrome clinic");
    add(SHOPS,"SAFEHOUSE",SAFE.p,0x71ffb4,BI_FRIEND);
    add(SHOPS,"GARAGE",HX_Garage.p,0x65eaff,BI_CAR);
    add(SHOPS,"NIGHT MARKET",HX_Market.p,0xffdb4d,BI_MARKET);
    add(SHOPS,transitLabel(),transitPoint(),0x41eaca,BI_TRANSIT,"Walk through to change city");
    for(auto &b:chart.fixed){
      if(b.icon==BI_SUBWAY)add(LINE,b.name,b.p,b.col,b.icon);
      if(b.icon==BI_HOSPITAL||b.icon==BI_PRECINCT)add(SHOPS,b.name,b.p,b.col,b.icon);
    }
    // Registry, not transient HUD blips. Locked stops stay discoverable.
    static constexpr const char *roles[]={
      "Race board, workshop & used cars","Personal collection & workshop",
      "Dealer & test drives","Sell cars & buy night parts","Salvage & night parts",
      "Street meet & rival challenges","Show meet & rival challenges"
    };
    static_assert(std::size(roles)==Bay::count);
    for(int i=0;i<Bay::count;++i)
      all.push_back({Bay::title(i),roles[i],Bay::door(i),Bay::sites[i].colour,UNDERGROUND,
                     i==0||i>=5?BI_JOB:i==1||i==2?BI_CAR:BI_MONEY,-1,i});
    for(int i=0;i<14;i++){
      bool goal=i==NW::dutyDestination();
      auto detail=goal?(NW::joining?"Recruitment entrance":"Current assignment"):i==1?"Career intake":"Station entrance";
      all.push_back({NW::houseName(i),detail,NW::door(i),goal?0xffcc48u:0x64dcffu,POLICE,BI_PRECINCT,-1,-1,i});
    }
    for(auto &b:gDash.blips){
      if(leaseMarker(b))continue;
      if(b.icon==BI_LAST||b.icon==BI_JOB||b.icon==BI_MISSION||b.icon==BI_DEAL||b.icon==BI_STUNT)
        add(PLAY,b.name,b.p,b.col,b.icon,b.icon==BI_LAST?"Last Call":b.icon==BI_MISSION?"Neighborhood":nullptr);
      if(b.icon==BI_SPRAY||b.icon==BI_GUN||b.icon==BI_MARKET||b.icon==BI_CAR)add(SHOPS,b.name,b.p,b.col,b.icon);
    }
    for(auto &q:gangs.turf)add(CREWS,q.label,q.at,GANG_COL[q.owner],BI_FRIEND);
  }
  void filter(int g){
    group=(g+GROUPS)%GROUPS;pick=0;list.clear();retry=0;
    for(int i=0;i<int(all.size());i++)if(all[i].group==group)list.push_back(i);
    if(list.empty()&&group!=DISTRICTS)filter(DISTRICTS);
  }
  void open(){
    active=true;t=0;build();filter(DISTRICTS);
    if(NW::active()||NW::joining){
      filter(POLICE);pick=NW::dutyDestination();
      if(pick<0)pick=std::clamp(int(districtAt(hero.p)),0,13);
      return;
    }
    int target=-1;float best=19;
    auto e=chart.view();
    for(int i=0;i<(int)all.size();i++){
      auto &d=all[i];float l=len(e.to({d.p.x,d.p.z})-chart.cur);
      if(l<best){best=l;target=i;}
    }
    if(target>=0){
      filter(all[target].group);
      pick=int(std::find(list.begin(),list.end(),target)-list.begin());
    }else pick=districtAt(hero.p);
  }
  static bool landing(const Stop &q,vec3 &at,float &yaw){
    W.stream(q.p,{},true);
    auto occupied=[](vec3 a){
      for(auto &n:life.npc)if(n.on&&len2(n.p-a)<1.1f)return true;
      return false;
    };
    if(q.group==POLICE){
      for(float z:{2.2f,2.7f,1.68f,3.15f})for(float x:{0.f,.85f,-.85f,1.54f,-1.54f}){
        auto a=q.p+vec3{x,0,z};a.y=W.ground(a.x,a.z,1.55f).y;
        if(fabsf(a.y-CURB)>.22f||occupied(a)||!Player::roomAt(a))continue;
        bool free=true;
        for(auto &c:cars.v)if(c.on&&fabsf(c.p.y-a.y)<2.9f){
          auto d=flat(a-c.p);
          if(fabsf(dot(d,c.fwd()))<c.s().half.x+.52f&&fabsf(dot(d,c.right()))<c.s().half.z+.52f){free=false;break;}
        }
        if(free){at=a;yaw=radiansTo(a,q.p);return true;}
      }
      return false;
    }
    if(q.bay>=0){
      // These shutters face south. Keep Dex facing the entrance, within
      // Bay::find range and on the walking surface, even on a busy street.
      for(float z:{0.f,.54f,-.41f,1.08f,1.6f})for(float x:{0.f,.7f,-.7f,1.32f,-1.32f,1.93f,-1.93f}){
        vec3 a=Bay::door(q.bay)+vec3{x,0,z};
        a.y=W.ground(a.x,a.z,1.4f).y;
        if(fabsf(a.y-CURB)>.14f||occupied(a)||!Player::roomAt(a))continue;
        bool clear=true;
        for(auto &v:cars.v)if(v.on&&fabsf(v.p.y-a.y)<2.9f){
          auto d=flat(a-v.p),h=v.s().half;
          if(fabsf(dot(d,v.fwd()))<h.x+.52f&&fabsf(dot(d,v.right()))<h.z+.52f){clear=false;break;}
        }
        if(clear){at=a;yaw=radiansTo(a,Bay::wall(q.bay));return true;}
      }
      return false;
    }
    if(q.door>=0){
      auto &d=venues[q.door];
      yaw=d.facing();
      for(bool allowCrowd:{false,true})for(float x:{2.32f,2.77f,1.85f,1.35f})for(float v:{0.f,.67f,-.67f,1.32f,-1.32f}){
        vec3 a=d.foot(x)+vec3{d.nz,0,-d.nx}*v;
        float y=W.ground(a.x,a.z,1.4f).y;
        if(fabsf(y-CURB)>.14f)continue;
        a.y=y;
        if((allowCrowd||!occupied(a))&&Player::roomAt(a)){at=a;return true;}
      }
      return false;
    }
    if(q.group==SHOPS)for(int j=0;j<ChromeArt::count;++j){
      if(len2(q.p-ChromeArt::point(j))>.01f)continue;
      for(float z:{.35f,.86f,1.35f,1.77f})for(float x:{0.f,.72f,-.72f,1.18f,-1.18f}){
        vec3 a=q.p+vec3{x,0,z};
        float y=W.ground(a.x,a.z,1.4f).y;
        if(fabsf(y-CURB)>.14f)continue;
        a.y=y;
        if(!occupied(a)&&Player::roomAt(a)){at=a;yaw=-PI*.5f;return true;}
      }
    }
    bool found=false;float score=1e6f;
    const bool deck=q.p.y>10&&q.p.z>944&&q.p.x<-575&&q.p.x>-780;
    for(float r:{0.f,1.7f,3.8f,5.4f,7.f,9.f,11.f,13.f,16.f,19.f,22.f}){
      int steps=r?24:1;
      for(int k=0;k<steps;k++){
        vec3 p=q.p+yawDir(TAU*k/steps)*r;
        p.y=W.ground(p.x,p.z,deck?15.6f:1.55f).y;
        if(p.y<-.01f||waterY(p.x,p.z)>p.y-.35f || (deck&&fabsf(p.y-15)>.12f))continue;
        float rank=(deck||fabsf(p.y-CURB)<.045f?0:30)+fabsf(r-(q.group==LINE||q.group==DISTRICTS?0:4.f));
        if(rank>=score||!Player::roomAt(p))continue;
        if(occupied(p))continue;
        at=p;score=rank;found=true;
      }
    }
    yaw=deck?PI:radiansTo(at,q.p);
    if(q.group==DISTRICTS&&districtAt(q.p)>=DS_OLD_TOWN)yaw=-PI*.5f;
    return found;
  }
  static float radiansTo(vec3 from,vec3 p){
    vec3 d=flat(p-from);
    return len2(d)>.1f?atan2f(d.z,d.x):0.f;
  }
  bool travel(){
    if(list.empty()||blocked(all[list[pick]]))return false;
    Stop q=all[list[pick]];vec3 p;float yaw=0;
    if(!landing(q,p,yaw)){
      W.stream(hero.p,hero.v,true);
      retry=t+2;return false;
    }
    if(NW::active()){
      NW::travelPrecinct(q.precinct,p,yaw);
      active=false;chart.drag=false;arrived=true;chart.wayT=9;
      snd.play(SX_TAPE,.38f,0,1.27f);return true;
    }
    if(hero.riding()){
      Vehicle &c=cars.v[hero.veh];c.in=VehCtl();c.in.hand=true;c.driver=DR_NONE;
      gEvents.push(EV_EXIT,c.p,0,hero.veh,0);
    }
    player.toFoot(p,yaw);player.nearVeh=-1;player.target=-1;player.shake=0;player.ground=true;
    mcam.init=false;mcam.yaw=cam.yaw=yaw;mcam.pitch=.11f;
    gDash.tipT=0;gDash.pinOn=false;chart.wayT=9;
    banner=q.title;fade=2.1f;active=false;arrived=true;
    snd.play(SX_TAPE,.38f,0,1.27f);
    return true;
  }
  float wide()const{return std::min(376.f,ink.W*.404f);}
  static constexpr float rowsY=183;
  float stride()const{return group==UNDERGROUND||group==POLICE?57.f:40.f;}
  int visible()const{return std::max(1,std::min(int(list.size()),int((ink.H-rowsY-81)/stride())));}
  int top()const{return std::max(0,std::min(pick-visible()/2,(int)list.size()-visible()));}
  static bool button(vec2 p){return p.x>=32&&p.x<=256&&p.y>=154&&p.y<199;}
  bool input(Input &in,float dt,int dx,int dy,float wh,bool click,vec2 mouse){
    auto tick=[](){snd.play(SX_CLICK,.31f,0,1.23f);};
    t+=dt;
    if(in.hit[K_PAUSE]||in.hit[K_METHOD]||in.hit[K_T]||in.hit[K_HELP]){
      active=false;chart.drag=false;tick();return false;
    }
    if(dx||dy||click||wh)retry=0;
    if(dx){filter(group+dx);tick();}
    if(in.hit[K_DOWN]||in.hit[K_UP]||wh){
      pick=(pick+dy+(wh>0?-1:wh<0?1:0)+int(list.size()))%int(list.size());tick();
    }
    float w=wide();
    if(click&&mouse.x>=16&&mouse.x<w+16&&mouse.y>=76&&mouse.y<144){
      filter(int((mouse.x-16)*3/w)+3*int((mouse.y-76)/34));tick();
    }else if(click&&mouse.x>=16&&mouse.x<w+16&&mouse.y>=144&&mouse.y<175){
      filter(mouse.x<16+w*.5f?UNDERGROUND:POLICE);tick();
    }else if(click&&mouse.x>=16&&mouse.x<w+16&&mouse.y>=rowsY&&mouse.y<rowsY+visible()*stride()){
      pick=top()+int((mouse.y-rowsY)/stride());tick();
    }else if(click&&mouse.x>=w+16){
      float best=19;
      for(int i=0;i<(int)list.size();i++){
        auto &q=all[list[i]];float d=len(map.to({q.p.x,q.p.z})-mouse);
        if(d<best){pick=i;best=d;}
      }
    }
    bool go=in.hit[K_OK]||in.hit[K_OLLIE]||in.hit[K_ACT]||
          (click&&mouse.x>=28&&mouse.x<w+4&&mouse.y>=ink.H-78&&mouse.y<ink.H-31);
    if(go){
      if(travel())return true;
      snd.play(SX_CLICK,.42f,0,.62f);
    }
    return false;
  }
  static void launchButton(){
    ink.box(32,155,224,40,5,Ink::C(0xffcd48));
    ink.key(43,175,"T",13);ink.text(FN_CAPS,16,84,175,Ink::C(0x071325),"FAST TRAVEL");
    ink.icon(IC_CHEV,235,175,14,Ink::C(0x071325),{},PI*.5f);
  }
  void paint(vec2 mouse){
    float w=wide(),h=ink.H,u=ink.W,l=w+30,cx=(u+l)*.5f;
    auto C=[](unsigned x,float a=1){return Ink::C(x,a);};
    auto &s=all[list[pick]];auto dark=C(0x071525),aqua=C(0x5cffe3),white=C(0xf4fcff);
    map.at={70,-146};map.k=std::min((u-l-76)/3660,(h-193)/2450);map.mid={cx,h*.5f-12};
    if(group==UNDERGROUND){
      // Frame the actual seven doorways, leaving room for the label rails.
      map.at={50,330};map.mid={cx,h*.5f};
      map.k=std::min((u-l-120)/1440,(h-250)/1230);
    }
    ink.box(0,0,u,h,0,C(0x061325));chart.render(map,0);
    ink.grad(0,0,u,166,C(0x040d18,.93f),C(0x040d18,0));
    ink.grad(0,h-155,u,155,C(0x040d18,0),C(0x040d18,.94f));
    auto to=[&](vec3 p){return map.to({p.x,p.z});};
    auto from=to(hero.p),at=to(s.p);
    bool route=group!=UNDERGROUND||(from.x>l&&from.x<u-16&&from.y>98&&from.y<h-96);
    if(route&&!lock(s))for(int i=0;i<32;i+=2)ink.line(from+(at-from)*(i/32.f),from+(at-from)*((i+1)/32.f),1.85f,C(0x95ffe5,.84f));
    if(route)ink.disc(from.x,from.y,7,aqua,2,dark);
    for(int id:list)if(id!=list[pick]){
      auto &q=all[id];vec2 b=to(q.p);
      if(group==UNDERGROUND||group==POLICE)chart.blip(b.x,b.y,{q.p,lock(q)?0x788ca3:q.col,q.icon,false,nullptr},t,16);
      else ink.disc(b.x,b.y,6,C(q.col),1.7f,dark);
    }
    ink.ring(at.x,at.y,20+2*sinf(t*5),2,C(s.col,.9f));
    chart.blip(at.x,at.y,{s.p,s.col,s.icon,false,nullptr},t,23);
    if(group==UNDERGROUND){
      float d=at.x<cx?1.f:-1.f;
      vec2 stem{at.x+35*d,at.y+(at.y<map.mid.y?-29.f:29.f)};
      auto colour=lock(s)?C(0xffbb7a):C(s.col);
      ink.line(at+(stem-at)*.54f,stem,1.8f,colour);
      ink.line(stem,stem+vec2{d*95,0},1.8f,colour);
      float x=stem.x+(d<0?-95:0),y=stem.y+(stem.y<at.y?-24:1);
      ink.box(x,y,95,23,2,C(0x071525,.97f));
      ink.fit(FN_CAPS,13,x+47.5f,y+11.5f,colour,lock(s)?"LOCKED":Bay::sites[s.bay].sign,87,0);
    }
    int d=s.precinct>=0?s.precinct:districtAt(s.p);
    ink.text(FN_CAPS,14,l+16,33,C(s.col),fmt("HALCYON   /   %s",DS_NAME[d]));
    ink.fit(FN_STEN,32,l+16,66,white,s.title,u-l-55);
    ink.fit(FN_CAPS,15,l+16,h-65,white,s.detail,u-l-48);
    ink.fit(FN_BODY,15,l+16,h-37,C(0xbce5ea),fmt("%.2f KM     /     %s",len(flat(s.p-hero.p))*.001f,lock(s)?lock(s):group==POLICE&&NW::active()?(NW::dutyDestination()==s.precinct?"Restart at this assignment":NW::dutyDestination()>=0?"Pause call and start free patrol":"Start at station entrance"):hero.riding()?"Vehicle stays here":s.bay>=0?"Arrive at the entrance":"Arrive on foot"),u-l-48);
    ink.box(16,16,w,h-32,10,C(0x081629,.98f),C(0x101a2b,.97f),1,C(0x29556d));
    ink.text(FN_STEN,26,32,46,white,"FAST TRAVEL");
    ink.text(FN_CAPS,13,w-2,46,aqua,fmt("%02d / %02d",pick+1,int(list.size())),1);
    for(int i=0;i<UNDERGROUND;i++){
      float x=16+(i%3)*w/3, y=76+i/3*34;
      ink.box(x+3,y,w/3-6,29,4,i==group?aqua:C(0x1b3149));
      ink.fit(FN_CAPS,13,x+w/6,y+14.5f,i==group?dark:white,tabs[i],w/3-10,0);
    }
    bool night=group==UNDERGROUND;
    for(int tab:{UNDERGROUND,POLICE}){
      float start=19+(tab==POLICE?w*.5f:0),width=w*.5f-6;
      bool hot=group==tab;
      auto accent=tab==POLICE?C(0x79dafb):aqua;
      ink.box(start,144,width,31,4,hot?accent:C(tab==POLICE?0x123859:0x10333e));
      if(tab==POLICE)ink.icon(IC_SHIELD,start+width*.19f,159.5f,18,hot?dark:accent);
      ink.fit(FN_CAPS,15,start+width*(tab==POLICE?.56f:.5f),159.5f,hot?dark:accent,tabs[tab],width-12,0);
    }
    int start=top();
    for(int i=start;i<std::min((int)list.size(),start+visible());i++){
      auto &q=all[list[i]];float y=rowsY+(i-start)*stride();
      bool over=mouse.x>=16&&mouse.x<w+16&&mouse.y>=y&&mouse.y<y+stride();
      if(night||group==POLICE){
        bool chosen=i==pick,sealed=lock(q);
        unsigned col=sealed?0x788ca3:q.col;
        ink.box(24,y+1,w-16,52,4,C(col,chosen?.22f:over?.12f:.05f));
        ink.box(25,y+5,3,44,1,C(col));
        chart.blip(50,y+27,{q.p,col,q.icon,false,nullptr},t,21);
        ink.fit(FN_CAPS,17,72,y+17,sealed?C(0xb9c6d6):white,q.title,w-145);
        std::string info=DS_NAME[q.precinct>=0?q.precinct:districtAt(q.p)];
        info+="  /  ";info+=q.detail;
        ink.fit(FN_BODY,13,72,y+37,C(0xb5cddd),info,w-85);
        if(sealed)ink.text(FN_CAPS,11,w-9,y+17,C(0xffbb7a),"LOCKED",1);
        else if(chosen)ink.icon(IC_CHEV,w-7,y+17,13,aqua,{},PI*.5f);
        continue;
      }
      if(pick==i||over)ink.box(24,y,w-16,39,4,C(q.col,pick==i?.24f:.09f));
      ink.box(27,y+4,3,32,1,C(q.col));
      ink.fit(FN_CAPS,14,40,y+12,white,q.title,w-92);
      ink.fit(FN_BODY,12.5f,40,y+29,C(0xa6cee2),q.group==DISTRICTS||q.detail==DS_NAME[districtAt(q.p)]?q.detail:std::string(DS_NAME[districtAt(q.p)])+"   /   "+q.detail,w-62);
      if(pick==i)ink.icon(IC_CHEV,w-7,y+20,13,aqua,{},PI*.5f);
    }
    const char* reason=retry>t?"No clear landing. Try again":blocked(s);
    ink.box(28,h-78,w-24,42,5,reason?C(0x512436):C(0xffcc48));
    ink.fit(FN_CAPS,16,16+w*.5f,h-57,reason?white:dark,reason?reason:Gamepad::connected?"A     /     TRAVEL":"ENTER     /     TRAVEL",w-40,0);
    ink.fit(FN_BODY,12,16+w*.5f,h-25,C(0xbed0dd),Gamepad::connected?"LB / RB  Category       D-PAD  Select       B  Back":ink.mark("A")+" / D  Category      "+ink.mark("W")+" / S  Select      Esc  Back",w-30,0);
    if(mouse.x>=0)ink.ring(mouse.x,mouse.y,6,2,white);
  }
};
static CityTravel rapid;
