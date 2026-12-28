int Renderer::defRows() { return sweepRow(VK_NEEDLE); }
int vehicleSweepRow(int k) { return Renderer::sweepRow(k); }
void wheelLathe(MB &m, vec3 c, vec3 d, const std::vector<vec2> &p, int seg) {
  Kit::lathe(m,c,d,p,seg);
}
static int roadCrew(const VehS &o);
static Look crewSeat(int gang, uint32_t gen);
// Keep the actual driver's body, grip, posture and original seed. Only the
// colourway and visual pattern change with affiliation.
static Look crewColours(Look l, int gang) {
  l.ndCrew=gang;
  l.skinID=SK_UNIT;
  l.lcSeated=true;
  l.trim=l.sole=rgb(GANG_COL[gang]);
  l.top=lerpM(rgb(0x101125),l.trim,.58f);
  l.top2=l.trim*.85f;
  l.hat=lerpM(l.top,rgb(0x141329),.6f);
  l.pants=rgb(gang==3?0x25183d:0x15192c);
  return l;
}
struct CarArt {
// Late Shift. A separate pair of LODs for the stolen hauler. Retain the Atlas cab,
// axles, undercarriage and lights. Only the body above the load rails is replaced.
GpuMesh engineTruck[2], serviceRig;
// The same courier van carries surplus water pipe on the flood routes.
// Rig follows the existing bend row and is shed with the burnt shell.
static Mesh waterRig(){
  Mesh m;
  MB b(&m);
  Finish steel=S(0x41494b,M_METAL,.43f,0,.62f), web=S(0xe4a24f,M_CLOTH,.65f),
    clamp=S(0x94948b,M_METAL,.33f,0,.64f), liner=S(0x182122,M_PLAIN,.80f);
  for(float x:{-1.959f,-.89f,.212f}){
    b.st=steel;
    b.cyl({x,2.351f,-.824f},{x,2.351f,.824f},.027f,.027f,9);
    for(float side:{-1.f,1.f}){
      b.roundBox({x,2.187f,.742f*side},{.07f,.174f,.035f},.014f);
      b.cyl({x,2.353f,.807f*side},{x,2.55f,.81f*side},.025f,.019f,8);
    }
  }
  for(int j=0;j<5;j++){
    float z=.207f*(j-2),start=-2.56f+.13f*(j%3),end=.827f-.061f*(j%2);
    b.st=j<3?S(0x315674,M_PLAIN,.51f):clamp;
    b.cyl({start,2.47f,z},{end,2.47f,z},.095f,.095f,12);
    b.st=liner;
    b.cyl({start-.006f,2.47f,z},{end+.006f,2.47f,z},.077f,.077f,12);
  }
  b.st=web;
  for(float x:{-1.959f,.212f}){
    b.roundBox({x,2.571f,0},{.03f,.006f,.47f},.004f);
    for(float s:{-1.f,1.f})b.cyl({x,2.57f,s*.463f},{x,2.352f,s*.566f},.022f,.021f,6);
  }
  return m;
}
static Mesh makeHauler(const Mesh &atlas,bool detail) {
  Mesh cargo;
  cargo.v=atlas.v;
  for(size_t j=0;j+2<atlas.i.size();j+=3){
    bool box=true,high=false;
    for(int k=0;k<3;k++){
      auto p=atlas.v[atlas.i[j+k]].p;
      box &= p.x<1.23f;
      high |= p.y>1.10f;
    }
    if(!box||!high)cargo.i.insert(cargo.i.end(),atlas.i.begin()+j,atlas.i.begin()+j+3);
  }
  MB b(&cargo);
  const Finish gun=S(0x293547,M_METAL,.34f,0,.7f), alloy=S(0x919ead,M_METAL,.26f,0,.91f),
    soot=S(0x101521,M_METAL,.54f,0,.42f), strap=S(0xea6422,M_CLOTH,.52f),
    foil=S(0xbb9166,M_METAL,.37f,0,.71f), lens=S(0xff9d26,M_GLOW,.31f,.57f),
    blue=S(0x53eaff,M_GLOW,.26f,.49f);
  b.st=gun;b.roundBox({-1.30f,1.032f,0},{2.43f,.134f,1.153f},.034f);
  for(float side:{-1.f,1.f}){
    b.st=alloy;b.box({-1.30f,1.144f,side*1.155f},{2.41f,.021f,.017f});
    b.st=soot;b.box({-1.30f,1.077f,side*1.155f},{2.39f,.033f,.016f});
    for(int i=0;i<8;i++){
      b.st=lens;b.box({-3.5f+.63f*i,1.076f,side*1.175f},{.104f,.014f,.009f});
    }
    b.st=S(0xff391e,M_GLOW,.22f,.44f);
    b.box({-3.738f,1.065f,side*.82f},{.012f,.026f,.238f});
    b.st=lens;
    b.box({-3.738f,1.065f,side*.5f},{.012f,.026f,.052f});
  }
  // Ribbed engine stand, tied to the rails. Intake faces the chase camera.
  vec3 axis{0,2.067f,0};
  auto ring=[&](float x,float a,float r){return axis+vec3{x,cosf(a)*r,sinf(a)*r};};
  const int N=detail?40:20;
  auto shell=[&](float x,float x1,float r,float r1,Finish metal,bool cap=false){
    b.st=metal;b.cyl({x,axis.y,0},{x1,axis.y,0},r,r1,N,cap);
  };
  auto hoop=[&](float x,float r,float half,Finish metal){
    shell(x-half,x+half,r,r,metal); 
    shell(x-half-.012f,x-half,r-.033f,r,metal);
    shell(x+half,x+half+.012f,r,r-.033f,metal);
  };
  shell(-3.28f,-2.62f,.785f,.826f,gun,true);
  shell(-2.62f,-2.15f,.826f,.705f,gun);
  shell(-2.15f,-1.79f,.705f,.65f,alloy);
  shell(-1.79f,-1.12f,.65f,.65f,gun);
  shell(-1.12f,-.89f,.65f,.574f,foil);
  shell(-.89f,.47f,.574f,.592f,soot);
  shell(.47f,.73f,.592f,.47f,gun,true);
  hoop(-3.25f,.826f,.052f,alloy);
  hoop(-2.643f,.85f,.029f,foil);
  hoop(-2.173f,.742f,.032f,alloy);
  hoop(-1.81f,.692f,.041f,gun);
  hoop(-1.146f,.687f,.033f,foil);
  hoop(-1.298f,.676f,.014f,blue);
  for(int j=0;j<7;j++)hoop(-.81f+.203f*j,.609f,.014f,(j==6?foil:gun));
  for(float x:{-2.905f,-.39f}){
    float r=x<-2?.841f:.633f;
    b.st=soot;b.roundBox({x,1.226f,0},{.224f,.063f,1.034f},.025f);
    for(float side:{1.f,-1.f}){
      b.st=alloy;
      b.cyl({x,1.268f,.924f*side},{x,1.83f,r*.853f*side},.07f,.052f,9);
      b.box({x,1.328f,side*.95f},{.126f,.045f,.084f});
      b.st=gun;
      b.cyl({x,1.244f,.21f*side},{x,1.72f,r*.78f*side},.13f,.095f,8);
      b.st=strap;
      b.cyl({x,1.331f,.952f*side},{x,2.067f,r*side},.045f,.047f,8);
      b.st=foil;b.box({x,1.508f,side*(.95f+.245f*(r-.95f))},{.073f,.067f,.033f});
    }
    hoop(x,r,.052f,strap);
  }
  // Recessed fan, swept blades, spinner and a pair of cyan inspection lights.
  shell(-3.276f,-3.39f,.694f,.76f,gun);
  shell(-3.39f,-3.354f,.76f,.803f,alloy);
  shell(-3.354f,-3.281f,.803f,.815f,alloy);
  shell(-3.285f,-3.305f,.696f,.696f,soot,true);
  hoop(-3.347f,.806f,.006f,blue);
  for(int j=0;j<(detail?25:16);j++){
    float a=TAU*j/(detail?25:16);
    vec3 u=ring(-3.373f,a,.149f),v=ring(-3.362f,a+.162f,.149f),
         w=ring(-3.328f,a+.492f,.701f),t=ring(-3.344f,a+.302f,.701f);
    b.st=alloy;b.quad(u,v,w,t);b.quad(t,w,v,u);
    if(detail){b.st=gun;b.cyl(u,t,.005f,.016f,5,false);}
  }
  shell(-3.313f,-3.397f,.199f,.169f,gun);
  shell(-3.397f,-3.522f,.169f,.053f,alloy,true);
  hoop(-3.397f,.172f,.008f,foil);
  if(detail){
    for(int j=0;j<22;j++){
      float a=TAU*j/22;
      b.st=alloy;b.cyl(ring(-2.692f,a,.838f),ring(-2.605f,a,.838f),.018f,.018f,7);
      b.st=gun;b.cyl(ring(-1.789f,a,.647f),ring(-1.14f,a,.647f),.014f,.019f,6);
      b.st=foil;b.cyl(ring(-.875f,a,.579f),ring(.422f,a,.602f),.009f,.009f,5,false);
    }
    for(float side:{1.f,-1.f}){
      for(int j=0;j<4;j++){
        float a=(1.03f+j*.14f)*side;
        b.st=j==3?foil:alloy;
        b.tube({ring(-2.40f,a,.713f),ring(-2.1f,a,.79f),ring(-1.61f,a,.738f),
                ring(-1.29f,a,.739f),ring(-.95f,a,.724f),ring(-.69f,a,.574f)},.019f,7);
      }
      b.st=gun;b.roundBox({-.022f,2.141f,.627f*side},{.232f,.13f,.051f},.018f);
      b.st=blue;for(int j=0;j<3;j++)
        b.box({-.06f,2.143f+.04f*(j-1),.68f*side},{.132f,.006f,.005f});
    }
  }
  return cargo;
}
  static const int CREW = 7;  // seated stand-ins: six civilians and a police officer
  struct Lod {
    GpuMesh whole, glass, body, part[VP_N], pane[VP_N], dpane[4];
  };  // whole and glass: everything in one piece, for cars that are still in one piece
  struct Husk {
    GpuMesh body, guts, wheel[2], part[VP_N];
  } husk[VK_N];  // burnt out: bare, rusting metal and ash
  GpuMesh club[VK_N][2][VP_N+1];
  Lod lod[VK_N][2];
  GpuMesh far[VK_N], mids[VK_N], guts[VK_N], lit[VK_N][LT_N], wheel[VK_N][3][3], stop[VK_N][2], helm, plate[CarSigns::PLATES], livery[VK_N][4], crack[VK_N][8], shard[VK_N][8],
      sitter[2][CREW], escort[2][6][3], crew;
  Mesh shape[VK_N];  // mids: the middle version with glass and wheels baked in, one draw per car. sitter[0] holds a steering wheel, [1] rides along; crack,
                     // shard: windscreen, rear, left, right, then the four door windows
  vec3 pivot[VK_N][VP_N], mid[VK_N][VP_N],
      size[VK_N][VP_N];  // hinge, middle and half size of every part, in body axes. A flying piece (DebS) is drawn around its middle
  struct Info {
    vec3 helm, head, tail;
    float helmR, helmTilt, floorY, roofY;
    mat4 plate[2];
    int plateOn[2];
  } info[VK_N];
  float seatTop[2]={}; // Measured from the shared posed meshes, including hats and hair.
  int wheels[VK_N] = {};  // wheels: how many designs a kind comes with
  using Out = VehicleMeshes;
  static void make(int k, Out &q) { makeVehicle(k,q); }
  void take(int k, Out &q) {
    if (R.defTex && !q.m[0].sweep.empty()) {
      Renderer::tex(TU_DEF, GL_TEXTURE_2D, R.defTex);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, Renderer::sweepRow(k), LN + 1, Renderer::SWEEP + 1, GL_RGBA, GL_FLOAT, q.m[0].sweep.data());
    }
    for (int l = 0; l < 2; l++) {
      CarModel &m = q.m[l];
      for(int p=0;p<=VP_N;p++) if(!m.club[p].i.empty()) club[k][l][p].upload(m.club[p]);
      m.body = road(m.body, VEH[k].wheelR, honda(k) ? .35f : 1);
      for (auto &a : m.part) a = road(a, VEH[k].wheelR, honda(k) ? .35f : 1);
      Lod &g = lod[k][l];
      Mesh w = m.body, p;
      g.body.upload(m.body);
      if(k==VK_TRUCK)engineTruck[l].upload(makeHauler(m.body,l==0));
      for (int i = 0; i < VP_N; i++) {
        if (!m.part[i].i.empty()) {
          g.part[i].upload(m.part[i]);
          addMesh(w, m.part[i]);
        }
        if (!m.pane[i].i.empty()) {
          g.pane[i].upload(m.pane[i]);
          addMesh(p, m.pane[i]);
        }
      }
      for (int i = 0; i < 4; i++)
        if (!m.dpane[i].i.empty()) {
          g.dpane[i].upload(m.dpane[i]);
          addMesh(p, m.dpane[i]);
        }
      g.whole.upload(w);
      if (!p.i.empty()) g.glass.upload(p);
      if (l) {
        addMesh(w, p);
        for (int i = 0; i < 4; i++) {
          Mesh t = q.w[honda(k) && i > 1][1];
          vec3 h = hub(k, i, SUSP_REST);
          for (auto &v : t.v) {
            if (!(i & 1)) {
              v.p.x = -v.p.x;
              v.p.z = -v.p.z;
              v.n.x = -v.n.x;
              v.n.z = -v.n.z;
            }
            v.p += h;
          }
          addMesh(w, t);
        }
        mids[k].upload(w);
      }
    }
    CarModel &m = q.m[0];
    husk[k].body.upload(burnt(m.body));
    for (int end = 0; end < (honda(k) ? 2 : 1); end++) husk[k].wheel[end].upload(burnt(q.w[end][1]));
    if (!m.guts.i.empty()) husk[k].guts.upload(burnt(m.guts));
    for (int i = 0; i < VP_N; i++)
      if (!m.part[i].i.empty()) husk[k].part[i].upload(burnt(m.part[i]));
    for (int i = 0; i < LT_N; i++)
      if (!m.lit[i].i.empty()) lit[k][i].upload(m.lit[i]);
    if (!m.guts.i.empty()) guts[k].upload(m.guts);
    far[k].upload(q.far);
    shape[k] = q.far;
    std::vector<int> ws;
    wheelsFor(k, ws);
    wheels[k] = (int)ws.size();
    for (size_t i = 0; i < (honda(k) ? 2 : ws.size()); i++)
      for (int l = 0; l < 3; l++) wheel[k][i][l].upload(q.w[i][l]);
    for (int e = 0; e < 2; e++)
      if (!q.stop[e].i.empty()) stop[k][e].upload(q.stop[e]);
    for (int i = 0; i < VP_N; i++) {
      const Mesh &a = m.part[i].v.empty() ? m.pane[i] : m.part[i];
      vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
      for (auto &v : a.v) {
        lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
        hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
      }
      if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
        const VehSpec &s = VEH[k];
        int c = i - VP_WHEEL_FL;
        const Axle x = axleOf(k, c > 1);
        vec3 h{c < 2 ? s.axF : s.axR, x.R, c & 1 ? x.track : -x.track};
        lo = h - vec3{x.R, x.R, x.W * .5f};
        hi = h + vec3{x.R, x.R, x.W * .5f};
      }
      if (lo.x > hi.x) lo = hi = {0, VEH[k].cy, 0};
      mid[k][i] = (lo + hi) * .5f;
      size[k][i] = (hi - lo) * .5f;
      pivot[k][i] = len(m.pivot[i]) > 0 ? m.pivot[i] : mid[k][i];
    }
    for (int i = 0; i < 4; i++)
      if (!m.livery[i].i.empty()) livery[k][i].upload(m.livery[i]);
    for (int i = 0; i < 8; i++) {
      const Mesh &a = i < 4 ? m.pane[VP_GLASS_F + i] : m.dpane[i - 4];
      if (!a.i.empty()) {
        crack[k][i].upload(printed(a, i < 2, CarSigns::crack));
        shard[k][i].upload(printed(a, i < 2, CarSigns::shard));
      }
    }
    info[k] = {m.helm, m.head, m.tail, m.helmR, m.helmTilt, m.floorY, m.roofY, {m.plate[0], m.plate[1]}, {m.plateOn[0], m.plateOn[1]}};
  }
  void init() {
    serviceRig.upload(waterRig());
    // Bound transient CPU staging while still baking every model before play.
    for(int base : {0, int(VK_PEBBLE)}) for(int offset=0;offset<VK_SPORTBIKE;offset+=9) {
      const int first=base+offset, count=std::min(9,int(VK_SPORTBIKE)-offset);
      std::vector<Out> out(count);
      World::parallel(count, [&](int j) { make(first+j, out[j]); });
      for(int j=0;j<count;++j) take(first+j,out[j]);
    }
    {
      Mesh m;
      MB b(&m);
      b.st = S(0x131415, M_PLAIN, .55f);
      std::vector<vec3> r;
      const int N = 26;
      uint32_t v0 = 0;
      for (int i = 0; i <= N; i++)
        for (int j = 0; j <= 7; j++) {
          float a = TAU * i / N, c = TAU * j / 7;
          vec3 e{0, cosf(a), sinf(a)}, n = e * cosf(c) + vec3{sinf(c), 0, 0};
          uint32_t k = b.vert(e + n * .075f, n, {0, 0});
          if (!i && !j) v0 = k;
        }
      for (int i = 0; i < N; i++)
        for (int j = 0; j < 7; j++) {
          uint32_t k = v0 + i * 8 + j;
          b.tri(k, k + 1, k + 9);
          b.tri(k, k + 9, k + 8);
        }
      b.roundBox({.10f, 0, 0}, {.10f, .30f, .36f}, .08f);
      for (float a : {.25f, PI - .25f, -PI / 2}) {
        vec3 e{0, sinf(a), cosf(a)};
        b.cyl(vec3{.06f, 0, 0} + e * .25f, e * .98f, .09f, .06f, 7, false);
      }
      helm.upload(m);
    }
    for (int c = 0; c < CREW; c++)
      for (int e = 0; e < 2; e++) {
        Mesh m;
        MB b(&m);
        drawPerson(b, sit(info[VK_CAB], VEH[VK_CAB].seat, 0, e), crewLook(c * 31 + 5, c == CREW - 1 ? DR_COP : DR_CIVIL), 2);
        for (auto &v : m.v) v.p -= VEH[VK_CAB].seat;
        for(const auto &v:m.v)seatTop[e]=std::max(seatTop[e],v.p.y);
        sitter[e][c].upload(m);
      }
    // Distant occupied crew cars keep the right uniform on both seat rows.
    // These are shared palette entries rather than separate meshes per car.
    for(int g=0;g<6;g++)for(int variant=0;variant<3;variant++){
      uint32_t gen=301u+g*43u;
      Look l=crewSeat(g,gen);
      for(int tries=0;l.style%3!=variant&&tries<128;tries++)l=crewSeat(g,++gen);
      for(int e=0;e<2;e++){
        Mesh m; MB b(&m);
        drawPerson(b,sit(info[VK_CAB],VEH[VK_CAB].seat,0,e),l,2);
        for(auto &v:m.v)v.p-=VEH[VK_CAB].seat;
        for(const auto &v:m.v)seatTop[e]=std::max(seatTop[e],v.p.y);
        escort[e][g][variant].upload(m);
      }
    }
    for (int i = 0; i < CarSigns::PLATES; i++) {
      Mesh m;
      MB b(&m);
      b.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
      b.box({0, 0, -.002f}, {.156f, .079f, .002f});
      plateDecal(b,i);
      plate[i].upload(m);
    }
  }
  static Mesh printed(Mesh a, bool across, vec4 uv) {  // a pane as a carrier for printed cracks
    vec3 lo = a.v[0].p, hi = lo;
    for (auto &v : a.v) {
      lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
      hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
    }
    for (auto &v : a.v) {
      float u = across ? (v.p.z - lo.z) / (hi.z - lo.z) : (v.p.x - lo.x) / (hi.x - lo.x);
      v.uv = {lerpM(uv.x, uv.z, clampf(u, .004f, .996f)), lerpM(uv.y, uv.w, clampf((v.p.y - lo.y) / (hi.y - lo.y), .004f, .996f))};
      v.p += v.n * .003f;
      v.m[0] = M_SIGN;
      v.m[1] = MB::b8(.2f);
      v.m[2] = v.m[3] = 0;
      v.c[0] = v.c[1] = v.c[2] = 255;
    }
    return a;
  }
  static Mesh burnt(Mesh a) {
    for (auto &v : a.v) {
      vec3 q = v.p * 2.3f;
      float f = sat(.5f + .5f * sinf(q.x * 1.7f + sinf(q.y * 3.1f + q.z)) * sinf(q.z * 2.3f + q.y * 1.3f));
      vec3 c = lerpM(vec3{.045f, .040f, .038f}, v.m[0] == M_CARPAINT ? vec3{.27f, .16f, .10f} : vec3{.10f, .085f, .075f}, f * f);
      v.c[0] = MB::b8(c.x);
      v.c[1] = MB::b8(c.y);
      v.c[2] = MB::b8(c.z);
      v.m[0] = M_PLAIN;
      v.m[1] = MB::b8(.92f);
      v.m[2] = v.m[3] = 0;
    }
    return a;
  }
  static Mesh road(Mesh a, float r, float dirt_ = 1) {
    for (auto &v : a.v)
      if (v.m[0] == M_CARPAINT) {
        float k = smooth(r * 1.7f, r * .5f, v.p.y);
        for (int i = 0; i < 3; i++) v.c[i] = MB::b8(v.c[i] / 255.f * lerpM(1.f, i == 0 ? .74f : i == 1 ? .69f : .62f, k * dirt_));
      }
    return a;
  }  // grime thrown up along the sills
  // Joints of someone sitting in a car, in body axes. steer: angle of the steering wheel; ride: a passenger, hands in the lap.
  static Skel sit(const Info &f, vec3 hip, float steer, bool ride) {
    // Head centre sits another .285 m above the chest. Allow for hair,
    // a cap and the slope of the headliner at the outside seat.
    constexpr float crown=.285f+.260f;
    float rec = .30f;
    while (rec < .54f && hip.y + .36f * cosf(rec) + crown > f.roofY) rec += .04f;
    hip.y = std::min(hip.y, f.roofY - .36f * cosf(rec) - crown);
    BodyIn b;
    b.up = norm(vec3{-.25f, 1, 0});
    b.hipR = b.shR = {0, 0, 1};
    b.spine = {-sinf(rec), cosf(rec), 0};
    if (!ride)
      for (int i = 0; i < 4; i++) {
        const vec3 rim = f.helm + vec3{sinf(f.helmTilt) * .32f * f.helmR - .03f, cosf(f.helmTilt) * .32f * f.helmR, f.helmR},
                   sh = hip + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + vec3{0, 0, .185f};
        hip.x += clampf(len(rim - sh) - .49f, 0, .08f);
      }
    b.pelvis = hip;  // near enough to hold the wheel
    b.look = norm(vec3{1, -.06f, ride ? .3f : 0});
    float fx = ride ? hip.x + .52f : f.helm.x + .20f, fy = ride ? hip.y - .30f : f.floorY + ANKLE + .02f;
    vec3 e1{sinf(f.helmTilt), cosf(f.helmTilt), 0}, ax{cosf(f.helmTilt), -sinf(f.helmTilt), 0};
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 an{fx - (q ? 0 : .04f), fy, hip.z + o * .12f};
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + norm(vec3{1, .25f, o * .15f}) * .15f;
      (q ? b.upR : b.upL) = norm(vec3{-.25f, 1, 0});
      (q ? b.kneeR : b.kneeL) = {.35f, 1, o * .22f};
      float a = o * 1.25f + clampf(steer, -.7f, .7f);
      vec3 h = ride ? hip + vec3{.26f, .11f, o * .08f} : f.helm + (e1 * cosf(a) + vec3{0, 0, sinf(a)}) * f.helmR - ax * .035f;
      (q ? b.haR : b.haL) = h;
      (q ? b.pmR : b.pmL) = ride ? vec3{0, -.07f, 0} : ax * .108f;
      (q ? b.elbR : b.elbL) = {-.3f, -1, o * .7f};
    }
    return solveBody(b);
  }
  static Look crewLook(uint32_t gen, int driver) {  // who drives this one: nothing that would not fit under a roof
    Rng r(gen * 7 + 3);
    Look l = randomLook(r);
    l.skinID=driver==DR_COP?uint8_t(RL_COP):uint8_t(SK_ROAD);
    l.lcSeated=true;
    l.bag = l.hold = 0;
    l.skirt = false;
    if (l.topT == 3) l.topT = 2;
    if (l.hatT > 2) l.hatT = 0;
    if (driver == DR_PLAYER) { Look l=skaterLook(); l.lcSeated=true; return l; }
    if (driver == DR_COP) {
      l.fem = false;
      l.topT = 0;
      l.longS = true;
      l.top = l.top2 = rgb(0x16203a);
      l.pants = rgb(0x12182c);
      l.hatT = 2;
      l.hat = rgb(0x10182e);
      l.phones = l.open = l.stripes = l.capBack = false;
      l.hairT = 0;
      l.baggy = 1.1f;
      l.belly *= .5f;
      l.shoe = rgb(0x121214);
      l.shoeT = 1;
    } else if (driver == DR_GANG) {
      l.topT = 1;
      l.top = rgb(0x1a1a1e);
      l.hatT = 1;
      l.hat = rgb(0x121214);
      l.glasses = true;
    }
    return l;
  }
  // Where a wheel hangs: its hub in body axes.
  static vec3 hub(int k, int i, float susp) { return wheelHub(k, i, susp, nullptr); }
};
static CarArt carArt;
#include "underline/Fittings.inc"

// Two shared silhouettes for the back rows. Sample the same panels as the close models, keeping the lights and wheels at every distance.
inline void LotCar::init() {
  for (int kind : {VK_SEDAN, VK_VAN}) {
    const bool van = kind == VK_VAN;
    Mesh mesh=makeLotCar(kind);
    distant[van].commit(cook(mesh, 0, false));  // already reduced, keep the windows and lights intact
  }
}
// Joints of a car's driver in the world, from the snapshot alone.

static Look crewSeat(int gang, uint32_t gen) {
  return crewColours(CarArt::crewLook(gen,DR_GANG),gang);
}
