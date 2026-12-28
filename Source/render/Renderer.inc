struct NightLight {vec3 sky,haze,lamp; float depth;};
static NightLight nightLight(vec3);
struct Renderer {
  int SM = 2048;
  static const int CASC = 4, GRID = 96, PER = 24, LMAX = 480, DMAX = 80;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells, lights in each and their size in metres, lights and bent vehicles per frame
  Prog scene[FM_N], low[FM_N], depth, depthCut, keep, sky, part, rainP, linz, stipple, halve, ssr, mellow, comp, air, meter, ao, blur, taa, tile, reach, smear, down, up, post, ui, restore;
  GpuMesh dyn;
  std::vector<const GpuMesh *> statics, glassy;
  struct Fade {
    const GpuMesh *m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  struct PavementIrradiance {
    GLuint atlas=0;
    int x=-100000,z=-100000,version=-1000;
    static constexpr int N=96;
    std::vector<vec4> field;
    bool refresh=false;
    void begin(vec3 eye,int rev){
      int a=int(floorf(eye.x/12))*12-N/2,b=int(floorf(eye.z/12))*12-N/2;
      refresh=a!=x||b!=z||rev!=version||!atlas;
      if(refresh){x=a;z=b;version=rev;field.assign(N*N,vec4{0,0,0,0});}
    }
    void add(const BakedBounce &b){
      if(!refresh)return;
      for(auto &patch:b.patches){
        int u=int(patch.p.x)-x,v=int(patch.p.z)-z;
        if(u<-6||u>N+6||v<-6||v>N+6)continue;
        for(int i=std::max(0,u-6);i<std::min(N,u+7);i++)
          for(int j=std::max(0,v-6);j<std::min(N,v+7);j++){
            float r=float((i-u)*(i-u)+(j-v)*(j-v)),k=std::max(0.f,1.f-r/38.f);
            k*=k*.037f/(1+r*.22f);
            auto &o=field[j*N+i];o.x+=k*patch.flux.x;o.y+=k*patch.flux.y;o.z+=k*patch.flux.z;
          }
      }
    }
    void send(Prog &p,bool active) {
      glActiveTexture(GL_TEXTURE0+TU_E); if(!atlas)atlas=makeTex(N,N,GL_RGBA16F,GL_RGBA,GL_FLOAT,nullptr);
      Renderer::tex(TU_E,GL_TEXTURE_2D,atlas);
      if(active&&refresh&&!field.empty()){
        glTexSubImage2D(GL_TEXTURE_2D,0,0,0,N,N,GL_RGBA,GL_FLOAT,field.data());
        refresh=false;
      }
      p.v3("uBakeAt",{float(x)-.5f,float(z)-.5f,active?1.f/N:0.f});
    }
  } pavement;
  int statVer = 0;
  Grain grains;
  GLuint enamel = 0, grain = 0, noise = 0, wear = 0, wave = 0, atlas = 0, font = 0, words = 0, emptyVao = 0, ubo = 0, lubo = 0, ivb = 0, defTex = 0, leaf = 0, lDat = 0, lIdx = 0, smTex = 0,
         smFb[CASC] = {}, keepTex = 0, keepFb[3] = {}, roofTex = 0, roofFb = 0;
  int W = 0, H = 0;
  int msW = 0, msH = 0;
  GLuint msFb = 0, msCol = 0, msDep = 0;
  static const int BL = 5;
  // gb: the scene as it is drawn (colour in hdr, motion, normals and gloss in the sheet, depth). compT: put together. past_: smoothed over time, this picture's and
  // the last one's, at the size of the window; blurT, tileT, reachT: motion blur. halfT: the colour at half its size and smaller, for blurred reflections.
  Target hdr, gb, refl, halfT, zT, ssrT, ssrB, aoT, aoB, airT, compT, tileT, reachT, eyeT, past_[2], blurT, bloom[BL];
  bool multi = true;     // four samples a pixel instead of smoothing over time, for the slowest machines
  int pictures = 0, pastAt = 0;
  bool pastOk = false;
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0;
  GLuint partVao = 0, partVb = 0, uiVao = 0, uiVb = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  std::vector<Puddle> pud, pudIn;  // the street's, and those of the station
  vec4 rip[8];
  float nearZ = .16f;  // closer below the street, where he holds things in front of his eyes
  const float farZ = 6000;
  int outputMode = 0;   // SDR, scRGB, HDR10
  bool allowHDR = true;
  bool streaks = true, film = true;  // motion blur; bloom, grain and the colours at the rim of the lens
  bool indoor = false;  // below the street: no sun, no sky, no weather, only lamps
  float headroom = 1;  // peak display luminance divided by paper white
  FrameU fr;
  std::vector<PartV> parts;
  int partsLeft = 0;  // helpers still at work on them
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin, show;
    vec4 blood;
    uint32_t coat=0;
  };
  std::vector<Inst> insts;
  // Who draws a thing: the camera with its mirror, the maps of the sun, those of the lamps. What stands still for good is not in the queue for them, see standing.
  enum { EYE = 1, SUN0 = 2, SUN1 = 4, SUN2 = 8, LAMP = 16, SEEN = 31 };
  int show = SEEN;
  void (*standing)(vec3 eye, const Cull *map, int maps) = nullptr;  // queues all round eye that stands still and reaches into one of these maps, whichever way the camera looks
  int restVer = 0;                       // another number as soon as one of those things is gone
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  std::function<void(const mat4 &, const View &)> extra;  // draws into the resolved picture right after the scene, with its depth on TU_C and no depth buffer: marks and particles below ground
  GLuint overFb = 0;  // the picture and the sheet without a depth, for extra
  // Whether what extra draws also marks its pixels in the sheet: the past says little about quick bright things and smoke.
  void beside(bool on) {
    if (multi) return;
    static const GLenum both[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(on ? 2 : 1, both);
    glColorMaski(1, !on, !on, !on, 1);
    if (on) glBlendFunci(1, GL_ONE, GL_ONE);
  }
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  // blood: x is how much blood is on the car (0..1), yzw the last splash in its body frame.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1, vec4 blood = {0, 0, 0, 0}, uint32_t coat = 0) {
    insts.push_back({m, x, tint, def, thin, show, blood, coat});
  }
  // Immutable rows after the dent lattices hold both blade paths, one row per angle, shared by every car of a kind.
  static constexpr int SWEEP = sweepSteps;
  static int sweepRow(int kind) { return DMAX + kind * (SWEEP + 1); }
  static int defRows();
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d) {
    if (defN >= DMAX) return -1;
    vec4 *o = &defs[defN * (LN + 1)];
    for (int i = 0; i < LN; i++) o[i] = {d[i].x, d[i].y, d[i].z, 0};
    o[LN] = {half.x, half.y, half.z, cy};
    return defN++;
  }
  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  // The result can be given a shadow or the shape of a tube, see Light.
  Light &light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0) {
    lights.push_back({p, col, r, d, cone, {0, 0, 0}, false});
    return lights.back();
  }

  std::vector<vec3> bulbs;
  void lamp(vec3 p) { bulbs.push_back(p); }  // the standard sodium street lamp; p: its bulb
  NightLight district{};
  static bool lowLighting() {
    static const bool low=[](){const char *v=getenv("HALCYON_LIGHTING");return v && !strcmp(v,"low");}();
    return low;
  }
  void lampLights(vec3 eye) {
    for (vec3 p : bulbs)
      if (float k = smooth(185, 125, len(flat(p - eye))) * smooth(.22f, .60f, gEnv.night()); k > 0) {
        const bool sodium=sinf(p.x*.083f+p.z*.12f)>.37f;
        const vec3 base=sodium?vec3{3.97f,1.79f,.60f}:vec3{1.42f,2.35f,2.86f};
        const auto c=district.lamp;
        light(p,vec3{base.x*c.x,base.y*c.y,base.z*c.z}*k,sodium?20.5f:19.f,{0,-1,0},.49f);
      }
    bulbs.clear();
  }  // farther away lampGlow in the shaders takes over

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come, 0 .. 1 of the whole start
    grains.start();
    static const char *fam[FM_N] = {"P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE", "P_DEEP"};
    for (int f = 0; f < FM_N; f++) {
      std::string d = std::string("#define COLOUR\n#define LAMPSHADE\n#define ") + fam[f] + "\n" + (f == FM_CUT ? LEAF_GLSL : "");
      scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d);
      if (f != FM_PANE) low[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d + "#undef LAMPSHADE\n#define LOW\n#define MIRROR\n");
      show(.1f + .05f * (f + 1));
    }
    depth = makeProg("depth", VS_SCENE, "void main(){}", "", false, false);
    depthCut = makeProg("depth cut-out", VS_SCENE, FS_DEPTH, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
    keep = makeProg("depth of what stays", VS_SCENE, FS_KEEP, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
    restore = makeProg("shadows again", VS_AGAIN, FS_AGAIN, "", false, false);
    sky = makeProg("sky", VS_FULL, FS_SKY);
    part = makeProg("particles", VS_PART, FS_PART, "", true);
    rainP = makeProg("rain", VS_RAIN, FS_RAIN, "", true);
    linz = makeProg("depth resolve", VS_FULL, FS_LINZ);
    halve = makeProg("half size", VS_FULL, FS_COPY);
    ssr = makeProg("reflections", VS_FULL, FS_SSR);
    mellow = makeProg("averaged reflections", VS_FULL, FS_MELLOW);
    comp = makeProg("composition", VS_FULL, FS_COMP);
    stipple = makeProg("stipple", VS_FULL, FS_STIPPLE);
    taa = makeProg("smoothing over time", VS_FULL, FS_TAA, "", false, true, false, VEL_GLSL);
    tile = makeProg("motion tiles", VS_FULL, FS_TILE, "", false, true, false, VEL_GLSL);
    reach = makeProg("motion reach", VS_FULL, FS_REACH);
    smear = makeProg("motion blur", VS_FULL, FS_BLURM, "", false, true, false, VEL_GLSL);
    air = makeProg("air light", VS_FULL, FS_AIR);
    meter = makeProg("exposure meter", VS_FULL, FS_METER);
    ao = makeProg("ao", VS_FULL, FS_AO);
    blur = makeProg("blur", VS_FULL, FS_BLUR);
    down = makeProg("down", VS_FULL, FS_DOWN);
    up = makeProg("up", VS_FULL, FS_UP);
    post = makeProg("post", VS_FULL, FS_POST, "#define EYE\n", false, true, false, VEL_GLSL);
    ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
    glGenVertexArrays(1, &emptyVao);
    makeWear();
    makeWaves();
    makeLeaves();
    grain = grains.finish();
    enamel = enamelTile();
    probe.init();
    glGenBuffers(1, &ubo);
    glGenBuffers(1, &lubo);
    glBindBuffer(GL_UNIFORM_BUFFER, lubo);
    glBufferData(GL_UNIFORM_BUFFER, LMAX * 4 * sizeof(vec4), nullptr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, lubo);
    glGenBuffers(1, &ivb);
    auto depthArray = [&](GLuint &t, GLuint *fb, int n, bool cmp) {
      glGenTextures(1, &t);
      glBindTexture(GL_TEXTURE_2D_ARRAY, t);
      glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SM, SM, n, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
      GLenum f = cmp ? GL_LINEAR : GL_NEAREST;
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      if (cmp) {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
      }
      glGenFramebuffers(n, fb);
      for (int i = 0; i < n; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glClear(GL_DEPTH_BUFFER_BIT);
      }
    };
    depthArray(smTex, smFb, CASC, true);
    depthArray(keepTex, keepFb, 3, false);
    roofTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glGenFramebuffers(1, &roofFb);
    glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, roofTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    defs.resize(DMAX * (LN + 1));
    defTex = makeTex(LN + 1, defRows(), GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr);  // bend uses exact texels, blades interpolate
    lDat = makeTex(4, LMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
    lIdx = makeTex(GRID * PER / 4, GRID, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
    glGenVertexArrays(1, &partVao);
    glGenBuffers(1, &partVb);
    glBindVertexArray(partVao);
    glBindBuffer(GL_ARRAY_BUFFER, partVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(PartV), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PartV), (void *)16);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(PartV), (void *)20);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, 0, sizeof(PartV), (void *)28);
    glGenVertexArrays(1, &uiVao);
    glGenBuffers(1, &uiVb);
    glBindVertexArray(uiVao);
    glBindBuffer(GL_ARRAY_BUFFER, uiVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 32, (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, 32, (void *)8);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, 0, 32, (void *)16);
  }
  void makeNoise() {  // R,G: tiling fbm   B: fine grain   A: fbm for cracks
    const int N = 512;
    std::vector<uint16_t> px(N * N * 4);
    Rng r(5);
    std::vector<float> g(N * N * 4);
    auto b16 = [](float v) { return (uint16_t)(sat(v) * 65535 + .5f); };  // 16 bits, or the broad layers would show steps
    auto layer = [&](int ch, int f, float amp) {
      std::vector<float> l(f * f);
      for (auto &v : l) v = r.f();
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float u = (float)x * f / N, v = (float)y * f / N;
          int a = (int)u, b = (int)v;
          u -= a;
          v -= b;
          u = u * u * (3 - 2 * u);
          v = v * v * (3 - 2 * v);
          float t = lerpM(lerpM(l[b * f + a], l[b * f + (a + 1) % f], u), lerpM(l[(b + 1) % f * f + a], l[(b + 1) % f * f + (a + 1) % f], u), v);
          g[(y * N + x) * 4 + ch] += t * amp;
        }
    };
    for (int c : {0, 1, 3}) {
      float a = .5f;
      for (int f = 8; f <= 256; f *= 2) {
        layer(c, f, a);
        a *= .5f;
      }
    }
    for (int i = 0; i < N * N; i++) {
      for (int c : {0, 1, 3}) px[i * 4 + c] = b16((g[i * 4 + c] / .984f - .5f) * 1.5f + .5f);
    }
    std::vector<float> w(N * N), b(N * N);
    for (auto &v : w) v = r.f() - .5f;  // grain with its low frequencies removed, so tiling never shows as bands
    for (int pass = 0; pass < 2; pass++) {
      const auto &src = pass ? b : w;
      std::vector<float> t(N * N);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float sum = 0;
          for (int k = -3; k <= 3; k++) sum += pass ? src[((y + k) & (N - 1)) * N + x] : src[y * N + ((x + k) & (N - 1))];
          t[y * N + x] = sum / 7;
        }
      b.swap(t);
    }
    for (int i = 0; i < N * N; i++) px[i * 4 + 2] = b16(w[i] - b[i] + .5f);
    noise = makeTex(N, N, GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWear() {  // tiling road wear, 12 m across.  R: cracks  G: tar sealant  B: alligator cracking  A: drips
    const int N = 2048;
    const float S = N / 12.f;
    std::vector<uint8_t> px((size_t)N * N * 4, 0);
    Rng r(41);
    auto dab = [&](float x, float y, float rad, int ch, float v) {
      int q = (int)ceilf(rad + .5f), ix = (int)floorf(x), iy = (int)floorf(y);
      for (int j = -q; j <= q; j++)
        for (int i = -q; i <= q; i++) {
          float dx = ix + i + .5f - x, dy = iy + j + .5f - y, a = sat(rad + .5f - sqrtf(dx * dx + dy * dy)) * v;
          uint8_t &o = px[((size_t)((iy + j) & (N - 1)) * N + ((ix + i) & (N - 1))) * 4 + ch];
          o = std::max(o, MB::b8(a));
        }
    };
    std::function<void(float, float, float, float, float, int)> crack = [&](float x, float y, float dir, float L, float w,
                                                                            int depth) {  // jagged walk with side branches, tapering out
      float a = dir, k = 1;
      for (float s = 0; s < L; s += 1) {
        if (r.chance(.22f)) a += r.r(-.75f, .75f);
        a += (dir - a) * .07f;
        dir += r.r(-.012f, .012f);
        if (r.chance(.03f)) k = r.r(.35f, 1.25f);
        x += cosf(a);
        y += sinf(a);
        dab(x, y, w * k * (1 - .7f * s / L), 0, .95f);
        if (depth < 2 && r.chance(.0035f)) crack(x, y, dir + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.3f), L * r.r(.10f, .32f), w * .75f, depth + 1);
      }
    };
    for (int i = 0; i < 17; i++) crack(r.r(0, N), r.r(0, N), (r.chance(.6f) ? 0 : PI / 2) + r.r(-.35f, .35f), S * r.r(2.5f, 9), r.r(.7f, 1.35f), 0);
    for (int i = 0; i < 7; i++) {
      float x = r.r(0, N), y = r.r(0, N), d = r.r(0, TAU), a = d, w = r.r(3.2f, 4.6f), k = 1, L = S * r.r(2, 6);
      for (float s = 0; s < L; s += 1.5f) {
        a += r.r(-.09f, .09f) + (d - a) * .012f;
        k = clampf(k + r.r(-.05f, .05f), .7f, 1.25f);
        x += cosf(a) * 1.5f;
        y += sinf(a) * 1.5f;
        dab(x, y, w * k * smooth(0, 30, std::min(s, L - s)), 1, 1);
      }
    }
    const int C = 80;
    std::vector<vec2> P(C * C);
    for (int i = 0; i < C * C; i++) P[i] = {(i % C + r.r(.12f, .88f)) * N / C, (i / C + r.r(.12f, .88f)) * N / C};
    for (int j = 0; j < C; j++)
      for (int i = 0; i < C; i++)
        for (int e = 0; e < 2; e++) {
          if (r.chance(.13f)) continue;
          int i2 = i + (e == 0), j2 = j + (e == 1);
          vec2 a = P[j * C + i], b = P[(j2 % C) * C + i2 % C];
          if (i2 == C) b.x += N;
          if (j2 == C) b.y += N;
          vec2 m = (a + b) * .5f + vec2{r.r(-4, 4), r.r(-4, 4)};
          float w = r.r(.45f, 1.0f);
          for (int h = 0; h < 2; h++) {
            vec2 u = h ? m : a, v = h ? b : m;
            float L = len(v - u);
            for (float s = 0; s < L; s += 1) {
              vec2 q = u + (v - u) * (s / L);
              dab(q.x, q.y, w, 2, .9f);
            }
          }
        }
    for (int i = 0; i < 34; i++) {
      float x = r.r(0, N), y = r.r(0, N), sp = r.r(8, 60);
      for (int k = r.i(26) + 4; k > 0; k--) {
        float a = r.r(0, TAU), d = sp * r.f();
        dab(x + cosf(a) * d, y + sinf(a) * d, r.r(.8f, 5.5f) * (1 - .6f * d / sp), 3, r.r(.25f, .8f));
      }
    }
    wear = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWaves() {  // tiling wind waves. RG: slope  B: slope squared, so that mip levels know how rough the water inside a pixel is  A: height
    const int N = 256;
    std::vector<float> g((size_t)N * N * 4, 0);
    Rng r(99);
    struct Wv {
      int a, b;
      float ph, amp;
    };
    std::vector<Wv> w;
    for (int i = 0; i < 46; i++) {
      float k = 1.5f * powf(1.075f, (float)i), t = r.r(-1.15f, 1.15f);
      Wv q{(int)lrintf(k * cosf(t)), (int)lrintf(k * sinf(t)), r.r(0, TAU), 0};
      float kk = sqrtf((float)(q.a * q.a + q.b * q.b));
      if (kk < 1) continue;
      q.amp = .085f / (kk * powf(kk, .12f));
      w.push_back(q);
    }
    std::vector<float> sn(N), cs(N);
    for (int i = 0; i < N; i++) {
      sn[i] = sinf(TAU * i / N);
      cs[i] = cosf(TAU * i / N);
    }
    for (auto &q : w) {
      float sp = sinf(q.ph), cp = cosf(q.ph);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          int k = ((q.a * x + q.b * y) % N + N) % N;
          float s = sn[k] * cp + cs[k] * sp, c = cs[k] * cp - sn[k] * sp;
          float *o = &g[((size_t)y * N + x) * 4];
          o[0] += q.amp * q.a * c;
          o[1] += q.amp * q.b * c;
          o[3] += q.amp * s;
        }
    }
    for (size_t i = 0; i < g.size(); i += 4) {
      g[i + 2] = g[i] * g[i] + g[i + 1] * g[i + 1];
      g[i + 3] = sat(g[i + 3] * 1.4f + .5f);
    }
    wave = makeTex(N, N, GL_RGBA16F, GL_RGBA, GL_FLOAT, g.data(), true, GL_REPEAT);
    mips();
  }
  void makeLeaves() {  // R: light and shade on each leaf  G: its hue  B: how near the front it lies  A: cover. See LEAF_GLSL for the layers
    const int N = 512, K = 5;
    std::vector<vec4> px((size_t)N * N);
    std::vector<uint8_t> out;
    glGenTextures(1, &leaf);
    glBindTexture(GL_TEXTURE_2D_ARRAY, leaf);
    for (int l = 0, n = N; n; l++, n /= 2) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, n, n, K, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    anisotropy(GL_TEXTURE_2D_ARRAY, 4);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int k = 0; k < K; k++) {
      Rng r(77 + k);
      std::fill(px.begin(), px.end(), vec4{0, 0, 0, 0});
      auto one = [&](float cx, float cy, float a, float L, float w, float tone, float hue,
                     float front) {  // a pointed oval from its stalk at (cx, cy), one half in shade, with a pale midrib
        cx *= N;
        cy *= N;
        L *= N;
        w *= N;
        float c = cosf(a), s = sinf(a);
        int x0 = (int)floorf(cx + std::min(0.f, c * L) - w), x1 = (int)ceilf(cx + std::max(0.f, c * L) + w), y0 = (int)floorf(cy + std::min(0.f, s * L) - w),
            y1 = (int)ceilf(cy + std::max(0.f, s * L) + w);
        for (int y = y0; y <= y1; y++)
          for (int x = x0; x <= x1; x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / L, v = dy * c - dx * s;
            if (u <= 0 || u >= 1) continue;
            float cov = sat(w * powf(sinf(PI * powf(u, .72f)), .85f) - fabsf(v) + .5f);
            if (cov <= 0) continue;
            vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
            float t = tone * (v > 0 ? 1.f : .74f) * (1 + .22f * sat(1 - fabsf(v) / (w * .16f + .4f)) - .12f * u);
            o = {lerpM(o.x, t, cov), lerpM(o.y, hue, cov), lerpM(o.z, front, cov), std::max(o.w, cov)};
          }
      };
      auto twig = [&](int n, float size, float R0) {
        float ph = r.r(0, 9);
        for (int i = 0; i < n; i++) {
          float t = r.r(0, TAU), q = R0 * powf(r.f(), .56f) * (.74f + .20f * sinf(t * 3 + ph) + .20f * sinf(t * 7 + ph * 2)), k_ = size * r.r(.8f, 1.2f);
          one(.5f + cosf(t) * q, .5f + sinf(t) * q, t + r.r(-1.1f, 1.1f), k_, k_ * r.r(.25f, .33f), r.r(.42f, .92f), r.f(), (float)i / n);
        }
      };
      if (k == 0)
        twig(300, .078f, .43f);
      else if (k == 1)
        twig(84, .150f, .35f);
      else if (k == 2)
        for (int i = 0; i < 760; i++) {
          float q = .115f * r.r(.8f, 1.2f);
          one(r.f(), r.f(), r.r(0, TAU), q, q * r.r(.25f, .33f), r.r(.40f, .92f), r.f(), i / 760.f);
        }
      else if (k == 3)
        for (int c = 0; c < 46; c++) {
          float t = r.r(0, TAU), q = .37f * powf(r.f(), .55f), x = .5f + cosf(t) * q, y = .5f + sinf(t) * q, R0 = r.r(.055f, .095f),
                up = .62f + .30f * (y - .3f), h = r.f();
          for (int i = 0; i < 70; i++) {
            float a = r.r(0, TAU), d = R0 * sqrtf(r.f()), k_ = r.r(.026f, .038f);
            one(x + cosf(a) * d, y + sinf(a) * d, r.r(0, TAU), k_, k_ * .36f, sat(up + .34f * sinf(a) * d / R0 + r.r(-.12f, .12f)), lerpM(h, r.f(), .4f),
                c / 46.f);
          }
        }  // y runs up a crown, so its top is lit and its underside dark
      else
        for (int i = 0; i < 17; i++) {
          float q = r.r(.13f, .20f);
          one(r.r(.14f, .86f), r.r(.14f, .86f), r.r(0, TAU), q, q * r.r(.27f, .36f), r.r(.45f, .92f), r.f(), 1);
        }
      vec4 mean{0, 0, 0, 0};
      float cov = 0;
      for (vec4 &q : px) {
        mean.x += q.x * q.w;
        mean.y += q.y * q.w;
        mean.z += q.z * q.w;
        mean.w += q.w;
        cov += q.w > .5f;
      }
      mean = {mean.x / mean.w, mean.y / mean.w, mean.z / mean.w, 0};
      cov /= N * N;
      std::vector<vec4> a = px, b;
      for (vec4 &q : a) q = {q.x * q.w, q.y * q.w, q.z * q.w, q.w};
      for (int l = 0, n = N; n; l++, n /= 2) {  // smaller copies keep the same share of cover, so that trees do not thin out with distance
        if (l) {
          b.assign((size_t)n * n, vec4{0, 0, 0, 0});
          for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++)
              for (int e = 0; e < 4; e++) {
                const vec4 &q = a[(size_t)(y * 2 + (e >> 1)) * n * 2 + x * 2 + (e & 1)];
                vec4 &o = b[(size_t)y * n + x];
                o = {o.x + q.x * .25f, o.y + q.y * .25f, o.z + q.z * .25f, o.w + q.w * .25f};
              }
          a.swap(b);
        }
        float lo = .5f, hi = 6;
        for (int i = 0; i < 12 && l; i++) {
          float m = (lo + hi) * .5f, c = 0;
          for (auto &q : a) c += q.w * m > .5f;
          (c / (n * n) < cov ? lo : hi) = m;
        }
        float sc = l ? lo : 1;
        out.resize((size_t)n * n * 4);
        for (int i = 0; i < n * n; i++) {
          const vec4 &q = a[i];
          float w = q.w > 1e-3f ? 1 / q.w : 0;
          vec4 o = w > 0 ? vec4{q.x * w, q.y * w, q.z * w, q.w * sc} : mean;
          out[i * 4] = MB::b8(o.x);
          out[i * 4 + 1] = MB::b8(o.y);
          out[i * 4 + 2] = MB::b8(o.z);
          out[i * 4 + 3] = MB::b8(o.w);
        }
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, k, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
      }
    }
  }
  // Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
  float mirrorPlane(vec3 eye, vec3 fwd) const {
    float best = 1e9f, y = 0;
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      float r = pool ? 3.2f : q.r, dx = std::max(0.f, fabsf(q.x - eye.x) - r), dz = std::max(0.f, fabsf(q.z - eye.z) - r * q.sq), d = dx * dx + dz * dz;
      if ((q.x - eye.x) * fwd.x + (q.z - eye.z) * fwd.z < -r) d += 900;
      if (d < best) {
        best = d;
        y = pool ? .42f : fabsf(q.z-312.f) < 7 ? 0.f : .14f;
      }
    }
    return y;
  }
  // Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles at this height. Returns false when there are none within sight.
  // each: a rectangle for every one of them, long ones in pieces.
  struct Patch {
    int r[4];
  };
  bool mirrorRect(const mat4 &VP, vec3 eye, float plane, int *rc, const Veil *veil = nullptr, std::vector<Patch> *each = nullptr) const {
    int lo[2] = {refl.w, refl.h}, hi[2] = {0, 0};
    const int size[2] = {refl.w, refl.h};
    Cull cu(VP, true);
    if (each) each->clear();
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      const float r = pool ? 3.4f : q.r * 1.46f, y = pool ? .42f : fabsf(q.z-312.f) < 7 ? 0.f : .14f, hz = pool ? r : r * q.sq;  // as far as water can stand, see puddle() in the shader
      if (fabsf(q.x - eye.x) + fabsf(q.z - eye.z) > 95 || eye.y > 30 || fabsf(y - plane) > (pool ? .12f : .2f)) continue;
      const int parts_ = std::min(std::max((int)(r * .4f), 1), 6);
      for (int part_ = 0; part_ < parts_; part_++) {
        const float hx = r / parts_, x = q.x - r + hx * (part_ * 2 + 1);
        if (cu.out({x, y, q.z}, {hx, .05f, hz}) || (veil && veil->hides({x, y, q.z}, {hx, .05f, hz}))) continue;
        vec4 c[4];
        for (int i = 0; i < 4; i++) {
          const vec3 p{x + (i == 1 || i == 2 ? hx : -hx), y, q.z + (i > 1 ? hz : -hz)};
          const float *m = VP.m;
          c[i] = {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], 0, m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]};
        }
        float a[2] = {1, 1}, b[2] = {-1, -1}, near_ = 1e9f;
        auto add = [&](float cx, float cy, float w) {
          const float at[2] = {cx / w, cy / w};
          for (int k = 0; k < 2; k++) a[k] = std::min(a[k], at[k]), b[k] = std::max(b[k], at[k]);
          near_ = std::min(near_, w);
        };
        for (int i = 0; i < 4; i++) {  // the part of it in front of the camera
          const vec4 &u = c[i], &v = c[(i + 1) & 3];
          const float N = .1f;
          if (u.w >= N) add(u.x, u.y, u.w);
          if ((u.w >= N) != (v.w >= N)) add(lerpM(u.x, v.x, (N - u.w) / (v.w - u.w)), lerpM(u.y, v.y, (N - u.w) / (v.w - u.w)), N);
        }
        const float far_ = smooth(6, 24, near_), edge[2] = {lerpM(.10f, .03f, far_), lerpM(.14f, .05f, far_)};  // ripples shift the picture, less so far away
        Patch t;
        for (int k = 0; k < 2; k++) {
          t.r[k] = (int)((clampf(a[k] - edge[k], -1, 1) * .5f + .5f) * size[k]);
          t.r[k + 2] = std::min(size[k], (int)((clampf(b[k] + edge[k], -1, 1) * .5f + .5f) * size[k]) + 1) - t.r[k];
        }
        if (t.r[2] <= 0 || t.r[3] <= 0) continue;
        for (int k = 0; k < 2; k++) lo[k] = std::min(lo[k], t.r[k]), hi[k] = std::max(hi[k], t.r[k] + t.r[k + 2]);
        if (each) each->push_back(t);
      }
    }
    for (int k = 0; k < 2; k++) rc[k] = lo[k], rc[k + 2] = hi[k] - lo[k];
    return rc[2] > 0 && rc[3] > 0;
  }
  // The part of a view that shows in a rectangle of the mirror texture, blown up to fill it: what lies outside of it need not be drawn.
  mat4 within(mat4 m, const int *rc) const {
    const float x0 = (rc[0] - 2) * 2.f / refl.w - 1, x1 = (rc[0] + rc[2] + 2) * 2.f / refl.w - 1, y0 = (rc[1] - 2) * 2.f / refl.h - 1, y1 = (rc[1] + rc[3] + 2) * 2.f / refl.h - 1;
    for (int c = 0; c < 4; c++) {
      m.m[c * 4] = (m.m[c * 4] * 2 - (x0 + x1) * m.m[c * 4 + 3]) / (x1 - x0);
      m.m[c * 4 + 1] = (m.m[c * 4 + 1] * 2 - (y0 + y1) * m.m[c * 4 + 3]) / (y1 - y0);
    }
    return m;
  }
  static Target makeTarget(int w, int h, GLenum fmt, bool dep) {
    Target t;
    t.w = w;
    t.h = h;
    glGenFramebuffers(1, &t.fb);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    t.tex = makeTex(w, h, fmt, GL_RGBA, GL_FLOAT, nullptr);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
    if (dep) {
      t.depth = makeTex(w, h, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    }
    return t;
  }
  static void freeTarget(Target &t) {
    if (t.fb) {
      glDeleteFramebuffers(1, &t.fb);
      if (t.tex) glDeleteTextures(1, &t.tex);
      if (t.depth) glDeleteTextures(1, &t.depth);
      if (t.sheet) glDeleteTextures(1, &t.sheet);
    }
    t = Target();
  }
  // Smoothed over time, except on a processor that has to draw by itself.
  bool temporal() const { return !lite || !software; }
  // ---- the scene in four sizes ----
  // Making a set of targets holds a picture up for thirty milliseconds, just when there is no time for it. So all that ADAPTIVE may need are made as soon as the
  // window has kept its size for half a second, which is on the title page.
  static const int RUNGS = 4;
  static float rungAt(int r) {
    static const float k[RUNGS] = {1, .85f, .73f, .62f};
    return k[r];
  }
  struct Shelf {
    int w = 0, h = 0;
    Target t[13];
  } shelf[RUNGS];
  int stood = 0;
  void trade(Shelf &s) {
    int k = 0;
    for (Target *t : {&hdr, &gb, &refl, &halfT, &zT, &ssrT, &ssrB, &aoT, &aoB, &airT, &compT, &tileT, &reachT}) std::swap(*t, s.t[k++]);
    std::swap(W, s.w);
    std::swap(H, s.h);
  }
  static void clear(Shelf &s) {
    for (Target &t : s.t) freeTarget(t);
    s.w = s.h = 0;
  }
  void rungSize(int r, int &w, int &h) const {  // as the game reckons it
    const float k = rungAt(r) * fit;
    w = std::max(64, (int)(fullW * k));
    h = std::max(64, (int)(fullH * k));
  }
  bool aRung(int w, int h) const {
    for (int r = 0; r < RUNGS; r++) {
      int a, b;
      rungSize(r, a, b);
      if (a == w && b == h) return true;
    }
    return false;
  }
  void stock() {
    if (quality != ADAPTIVE || software || multi || ++stood != 30 || !aRung(W, H)) return;
    for (int r = 0; r < RUNGS; r++) {
      int w, h;
      rungSize(r, w, h);
      bool there = w == W && h == H;
      Shelf *room = nullptr;
      for (Shelf &s : shelf) {
        there |= s.w == w && s.h == h;
        if (!s.w) room = &s;
      }
      if (there || !room) continue;
      Shelf now;
      trade(now);
      sized(w, h);
      glBindFramebuffer(GL_FRAMEBUFFER, gb.fb);
      glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
      trade(*room);
      trade(now);
    }
  }
  void resize(int w, int h) {
    const bool changed = multi != !temporal();
    if (w == W && h == H && !changed) {
      stock();
      return;
    }
    multi = !temporal();
    for (Shelf &s : shelf)  // of another window, or no longer wanted
      if (s.w && (changed || quality != ADAPTIVE || !aRung(s.w, s.h))) clear(s);
    Shelf last;
    const bool good = W > 0 && !changed && !multi && quality == ADAPTIVE && !software && aRung(W, H) && aRung(w, h);
    trade(last);
    for (Shelf &s : shelf)
      if (s.w == w && s.h == h) {
        trade(s);
        break;
      }
    for (Shelf &s : shelf)
      if (good && !s.w) {
        std::swap(s, last);
        break;
      }
    clear(last);
    if (W) return;
    stood = 0;
    if (!multi && msFb) {
      glDeleteFramebuffers(1, &msFb);
      glDeleteRenderbuffers(1, &msCol);
      glDeleteRenderbuffers(1, &msDep);
      msFb = 0;
      msW = msH = 0;
    }
    if (multi && (!msFb || w != msW || h != msH)) {
      msW = w;
      msH = h;
      if (msFb) {
        glDeleteFramebuffers(1, &msFb);
        glDeleteRenderbuffers(1, &msCol);
        glDeleteRenderbuffers(1, &msDep);
      }
      glGenFramebuffers(1, &msFb);
      glBindFramebuffer(GL_FRAMEBUFFER, msFb);
      glGenRenderbuffers(1, &msCol);
      glBindRenderbuffer(GL_RENDERBUFFER, msCol);
      glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, w, h);
      glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msCol);
      glGenRenderbuffers(1, &msDep);
      glBindRenderbuffer(GL_RENDERBUFFER, msDep);
      glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH24_STENCIL8, w, h);
      glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, msDep);
    }
    sized(w, h);
  }
  void sized(int w, int h) {
    W = w;
    H = h;
    int hw = std::max(1, w / 2), hh = std::max(1, h / 2);
    hdr = makeTarget(w, h, GL_RGBA16F, false);
    halfT = makeTarget(hw, hh, GL_R11F_G11F_B10F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 4);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    gb.w = w;
    gb.h = h;
    glGenFramebuffers(1, &gb.fb);
    glBindFramebuffer(GL_FRAMEBUFFER, gb.fb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdr.tex, 0);
    gb.depth = makeTex(w, h, GL_DEPTH24_STENCIL8, GL_DEPTH_STENCIL, GL_UNSIGNED_INT_24_8, nullptr, false);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_TEXTURE_2D, gb.depth, 0);
    if (!multi) {
      gb.tex = makeTex(w, h, GL_RG16F, GL_RG, GL_FLOAT, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gb.tex, 0);
      gb.sheet = makeTex(w, h, GL_RGB10_A2, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT2, GL_TEXTURE_2D, gb.sheet, 0);
      const GLenum all[] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2};
      glDrawBuffers(3, all);
      tileT = makeTarget((w + 19) / 20, (h + 19) / 20, GL_RG16F, false);
      reachT = makeTarget((w + 19) / 20, (h + 19) / 20, GL_RG16F, false);
    }
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) fprintf(stderr, "scene framebuffer incomplete\n");
    compT = makeTarget(w, h, GL_R11F_G11F_B10F, false);
    airT = makeTarget(hw, hh, GL_R11F_G11F_B10F, false);
    if (!eyeT.fb) eyeT = makeTarget(1, 1, GL_RGBA16F, false), lastHour = -9;
    refl = makeTarget(hw, hh, GL_RGBA16F, true);
    zT = makeTarget(hw, hh, GL_R32F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    ssrT = makeTarget(hw, hh, GL_RGBA16F, false);
    ssrB = makeTarget(hw, hh, GL_RGBA16F, false);
    aoT = makeTarget(hw, hh, GL_RGBA16F, false);
    aoB = makeTarget(hw, hh, GL_RGBA8, false);
  }
  // What follows the smoothing has the size of the window, up to 1440p. It outlives every change of the scene's scale, so those do not show.
  void outputs(int w, int h) {
    const float most = quality == NATIVE ? 3840 * 2160 : 2560 * 1440, k = std::min(1.f, sqrtf(most / (w * (float)h)));
    w = std::max(64, (int)(w * k));
    h = std::max(64, (int)(h * k));
    if (multi) w = W, h = H;
    if (bloom[0].fb && bloom[0].w == std::max(1, w / 4) && bloom[0].h == std::max(1, h / 4) && (multi ? !past_[0].fb : past_[0].w == w && past_[0].h == h)) return;
    pastOk = false;
    for (auto &t : past_) freeTarget(t);
    for (auto &t : bloom) freeTarget(t);
    freeTarget(blurT);
    if (!multi) {
      for (auto &t : past_) t = makeTarget(w, h, GL_RGBA16F, false);
      blurT = makeTarget(w, h, GL_R11F_G11F_B10F, false);
    }
    for (auto &b : bloom) {  // a quarter of the size, an eighth, and so on
      const int by = &b == bloom ? 4 : 2;
      w = std::max(1, w / by);
      h = std::max(1, h / by);
      b = makeTarget(w, h, GL_R11F_G11F_B10F, false);
    }
  }

  // ---- where things were a picture ago ----------------------------------------
  struct Trail {
    std::vector<GVtx> last;
    size_t lastN = 0, front = 0;  // front: how many vertices of the herd lie before these in the buffer
    std::vector<int16_t> go;  // four a vertex: how far it has come, in units of 4 m
    std::vector<int> head, next, at;
    GLuint vb = 0;
    MeshUpload now{};
    bool pending = false, herd = false;  // herd: all of the picture lies in gHerd
  } trail;
  // Room for everybody who moves. All of it is touched now: a page of memory costs its first visitor more than what he does there.
  void reserveCrowd(Mesh &m) {
    dyn.reserveCrowd(m);
    const size_t n = GpuMesh::streamScratch().v.size();
    m.v.resize(m.v.capacity());
    m.i.resize(m.i.capacity());
    m.clear();
    trail.last.resize(n);
    trail.go.resize(n * 4);
  }
  // A helper for one small piece of work at a time. If it has not begun by the time somebody waits for it, it is done on the spot.
  struct Errand {
    enum { NONE, POSTED, BUSY } state = NONE;
    std::mutex guard;
    std::condition_variable news;
    std::function<void()> job;
    std::thread worker;
    bool stop = false;
    void send(std::function<void()> f) {
      wait();
      std::lock_guard<std::mutex> l(guard);
      job = std::move(f);
      state = POSTED;
      if (std::thread::hardware_concurrency() < 4) return;
      if (!worker.joinable()) worker = std::thread([this] {
          std::unique_lock<std::mutex> l(guard);
          for (;;) {
            news.wait(l, [&] { return stop || state == POSTED; });
            if (stop) return;
            state = BUSY;
            l.unlock();
            job();
            l.lock();
            state = NONE;
            news.notify_all();
          }
        });
      news.notify_all();
    }
    void wait() {
      std::unique_lock<std::mutex> l(guard);
      if (state == POSTED) {
        state = NONE;
        job();
      } else
        news.wait(l, [&] { return state == NONE; });
    }
    ~Errand() {
      {
        std::lock_guard<std::mutex> l(guard);
        stop = true;
      }
      news.notify_all();
      if (worker.joinable()) worker.join();
    }
  } errand;
  // Everybody and everything that moves, once a picture and before render().
  void movers(const Mesh &m) {
    trail.herd = false;
    if (!gHerd.join) gHerd.nv = gHerd.ni = 0;
    trail.front = gHerd.nv;
    trail.pending = true;
    errand.wait();
    trail.now = brew(m, GpuMesh::streamScratch(), (uint32_t)trail.front);
    errand.send([this] {
      if (!multi) follow(GpuMesh::streamScratch().v.data(), trail.now.nv, trail.last.data(), trail.lastN, trail);
      portion(GpuMesh::streamScratch(), trail.now, (uint32_t)trail.front);
    });
  }
  // The same when helpers build all of it, each a part of gHerd (see Cast).
  void movers() {
    errand.wait();
    Cooked &o = GpuMesh::streamScratch();
    o.ch.clear();
    o.lo = {1e9f, 1e9f, 1e9f}, o.hi = {-1e9f, -1e9f, -1e9f};
    trail.now = {};
    trail.lastN = 0;
    trail.pending = trail.herd = true;
  }
  // Sends all of it to the GPU, as late as possible: until then helpers are at work on the herd and on the matching.
  void settle(bool fresh) {
    Trail &t = trail;
    errand.wait();
    if (gHerd.join) gHerd.join(), gHerd.join = nullptr;
    if (t.herd) t.front = gHerd.nv;
    const size_t n = t.now.nv;
    const bool made = t.pending;
    t.pending = false;
    if (made) {
      Cooked &o = GpuMesh::streamScratch();
      dyn.commit(o, &t.now, &gHerd);
      if (n) o.v.swap(t.last);  // the next brew() writes over the older one
      t.lastN = n;
    }
    if (multi || !dyn.vao) return;
    glBindVertexArray(dyn.vao);
    if (made && !fresh && t.front + n) {
      if (!t.vb) glGenBuffers(1, &t.vb);
      glBindBuffer(GL_ARRAY_BUFFER, t.vb);
      glBufferData(GL_ARRAY_BUFFER, (t.front + n) * 8, nullptr, GL_STREAM_DRAW);
      if (t.front) glBufferSubData(GL_ARRAY_BUFFER, 0, t.front * 8, gHerd.go.data());
      if (n) glBufferSubData(GL_ARRAY_BUFFER, t.front * 8, n * 8, t.go.data());
      glEnableVertexAttribArray(13);
      glVertexAttribPointer(13, 4, GL_SHORT, GL_TRUE, 8, nullptr);
    } else
      glDisableVertexAttribArray(13);  // play() then says: nothing has moved
    glBindVertexArray(0);
  }
  // Whether two vertices can be the same corner of the same thing, a picture apart; then also how far it has come. Not the colour: blood dries, lamps flash.
  static bool same(const GVtx &a, const GVtx &b, int16_t *o) {
#if defined(__SSE2__) && !defined(__FMA__)
    static_assert(offsetof(GVtx, uv) == 16 && offsetof(GVtx, m) == 28);
    const __m128i kind = _mm_and_si128(_mm_xor_si128(_mm_loadu_si128((const __m128i *)&a.uv), _mm_loadu_si128((const __m128i *)&b.uv)), _mm_setr_epi32(-1, -1, 0, 255));
    const __m128 xyz = _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0)), d = _mm_and_ps(_mm_sub_ps(_mm_and_ps(_mm_loadu_ps(&a.p.x), xyz), _mm_and_ps(_mm_loadu_ps(&b.p.x), xyz)), xyz);
    const __m128 far_ = _mm_cmpnlt_ps(_mm_andnot_ps(_mm_set1_ps(-0.f), d), _mm_set1_ps(GO_MOST));
    if (_mm_movemask_epi8(_mm_cmpeq_epi32(_mm_or_si128(kind, _mm_castps_si128(far_)), _mm_setzero_si128())) != 0xffff) return false;
    const __m128i q = _mm_cvttps_epi32(_mm_mul_ps(d, _mm_set1_ps(GO_UNIT)));
    _mm_storel_epi64((__m128i *)o, _mm_packs_epi32(q, q));
#else
    const vec3 d = a.p - b.p;
    if (memcmp(&a.uv, &b.uv, 8) || a.m[0] != b.m[0] || !(fabsf(d.x) < GO_MOST && fabsf(d.y) < GO_MOST && fabsf(d.z) < GO_MOST)) return false;
    o[0] = (int16_t)(d.x * GO_UNIT), o[1] = (int16_t)(d.y * GO_UNIT), o[2] = (int16_t)(d.z * GO_UNIT), o[3] = 0;
#endif
    return true;
  }
  // Cloth is measured along the bent limb, so its texture places creep a little with every step: beside each other two corners only have to be alike.
  static bool alike(const GVtx &a, const GVtx &b, float most, int16_t *o) {
    const vec3 d = a.p - b.p;
    if (a.m[0] != b.m[0] || !(fabsf(a.uv.x - b.uv.x) < most && fabsf(a.uv.y - b.uv.y) < most) || !(dot(d, d) < .3f)) return false;
    o[0] = (int16_t)(d.x * GO_UNIT), o[1] = (int16_t)(d.y * GO_UNIT), o[2] = (int16_t)(d.z * GO_UNIT), o[3] = 0;
    return true;
  }
  // The mesh of everybody who moves is built anew for each picture, and people come and go in it. Vertices keep their order, materials and texture places, so both
  // meshes are walked side by side; after a gap the walk picks up again at marks that depend on the contents alone. The herd knows its own way.
  static void follow(const GVtx *a, size_t n, const GVtx *b, size_t ln, Trail &t) {
    if (t.go.size() < n * 4) t.go.resize((n + 16384) * 4);
    int16_t *go = t.go.data();
    auto sig = [](const GVtx &x) {
      uint32_t q[2];
      memcpy(q, &x.uv, 8);
      const uint32_t h = q[0] * 73856093u ^ q[1] * 19349663u ^ x.m[0] * 2654435761u;
      return h ^ h >> 15;
    };
    auto mark = [&](const GVtx *q) { return (sig(q[0]) * 31 + sig(q[1])) * 31 + sig(q[2]); };
    bool built = false;
    size_t j = 0, open_ = 0;  // open_: the first vertex since the walk lost its way
    if (ln > 2)
      for (size_t i = 0; i < n; i++) {
        if (j < ln && (same(a[i], b[j], go + i * 4) || alike(a[i], b[j], .03f, go + i * 4))) {
          j++;
          open_ = i + 1;
          continue;
        }
        if (open_ == i && j < ln) {  // a corner or a whole limb that has changed too much, with everything after it in its place?
          int16_t q[4];
          auto fits = [&](size_t k) {
            for (size_t e = k + 4; k < e; k++)
              if (!same(a[i + k], b[j + k], q) && !alike(a[i + k], b[j + k], .03f, q)) return false;
            return true;
          };
          size_t k = 1;
          const size_t most = std::min({n - i, ln - j, (size_t)900});
          while (k + 4 <= most && !fits(k)) k++;
          if (k + 4 <= most) {
            for (size_t x = 0; x < k; x++)
              if (!alike(a[i + x], b[j + x], 9e9f, go + (i + x) * 4)) memset(go + (i + x) * 4, 0, 8);
            i += k - 1, j += k, open_ = i + 1;
            continue;
          }
        }
        memset(go + i * 4, 0, 8);
        if (i + 2 >= n) continue;
        const uint32_t h = mark(a + i);
        if ((h >> 7 & 7) != 0) continue;
        if (!built) {
          built = true;
          t.head.assign(8192, -1);
          t.next.clear();
          t.at.clear();
          for (size_t k = 0; k + 2 < ln; k++) {
            const uint32_t g = mark(b + k);
            if ((g >> 7 & 7) != 0) continue;
            int &s = t.head[(g ^ g >> 13) & 8191];
            t.next.push_back(s);
            t.at.push_back((int)k);
            s = (int)t.at.size() - 1;
          }
        }
        float best = 1.5f;
        int found = -1, tries = 0;
        for (int k = t.head[(h ^ h >> 13) & 8191]; k >= 0 && tries < 200; k = t.next[k], tries++) {
          const GVtx &q = b[t.at[k]];
          if (memcmp(&q.uv, &a[i].uv, 8) || q.m[0] != a[i].m[0]) continue;
          const vec3 d = a[i].p - q.p;
          if (dot(d, d) < best) best = dot(d, d), found = t.at[k];
        }
        if (found < 0) continue;
        for (size_t x = i, y = (size_t)found; x > open_ && y > 0 && (same(a[x - 1], b[y - 1], go + (x - 1) * 4) || alike(a[x - 1], b[y - 1], .03f, go + (x - 1) * 4)); x--, y--) {}
        same(a[i], b[found], go + i * 4);
        j = (size_t)found + 1;
        open_ = i + 1;
      }
    if (ln <= 2) std::fill(t.go.begin(), t.go.begin() + (ptrdiff_t)n * 4, (int16_t)0);
  }
  struct Placed {
    const GpuMesh *m;
    mat4 x;
  };
  std::vector<Placed> placed;
  std::vector<mat4> instWas;
  std::vector<WasV> wv;
  GLuint wvb = 0;
  // Finds for every instance the one of the same mesh that it was in the last picture. Both queues are sorted by mesh and mostly keep their order.
  void recall(bool fresh) {
    const size_t n = insts.size();
    instWas.resize(n);
    size_t c = 0;
    for (size_t a = 0; a < n;) {
      const GpuMesh *m = insts[a].m;
      while (c < placed.size() && placed[c].m < m) c++;
      size_t e = c, p = c;
      while (e < placed.size() && placed[e].m == m) e++;
      for (; a < n && insts[a].m == m; a++) {
        const mat4 &x = insts[a].x;
        instWas[a] = x;
        if (fresh || c == e) continue;
        if (p < e && !memcmp(&placed[p].x, &x, sizeof x)) {
          p++;
          continue;
        }
        float best = 9;
        size_t found = e;
        for (size_t k = p > c + 6 ? p - 6 : c, z = std::min(e, p + 20); k < z; k++) {
          const float *o = placed[k].x.m;
          const float dx = o[12] - x.m[12], dy = o[13] - x.m[13], dz = o[14] - x.m[14], d = (dx * dx + dy * dy + dz * dz) * (k == p ? .4f : 1.f);
          if (d < best) best = d, found = k;
        }
        if (found < e) instWas[a] = placed[found].x, p = found + 1;
      }
      c = e;
    }
    placed.resize(n);
    for (size_t i = 0; i < n; i++) placed[i] = {insts[i].m, insts[i].x};
  }
  static void tex(int u, GLenum t, GLuint id) {
    glActiveTexture(GL_TEXTURE0 + u);
    glBindTexture(t, id);
  }
  static void common(Prog &p, vec3 cam, float w, float h) {
    p.use();
    p.v3("uCam", cam);
    p.v2("uRes", w, h);
  }
  void full(Target &t) {
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    glViewport(0, 0, t.w, t.h);
    glBindVertexArray(emptyVao);
  }

  // ---- light and weather of this moment -----------------------------------
  static float byHour(const float (*k)[2], int n, float h) {
    for (int i = 1; i < n; i++)
      if (h < k[i][0]) return lerpM(k[i - 1][1], k[i][1], (h - k[i - 1][0]) / (k[i][0] - k[i - 1][0]));
    return k[n - 1][1];
  }
  void environment() {
    const float hr = gEnv.skyHour(), rain = sat(gEnv.rain), fog = sat(gEnv.fog), nt = gEnv.night(), grey = sat(rain * 1.4f);
    vec3 s = Env::orb(hr, 15), mo = Env::orb(hr + 11, -8), c[PA_N];
    float e = asinf(s.y) * 180 / PI, ex;
    const int NK = (int)(sizeof SKY / sizeof *SKY);
    int k = 1;
    while (k + 1 < NK && SKY[k].e < e) k++;
    float t = sat((e - SKY[k - 1].e) / (SKY[k].e - SKY[k - 1].e));
    for (int i = 0; i < PA_N; i++) c[i] = lerpM(SKY[k - 1].c[i], SKY[k].c[i], t);
    ex = lerpM(SKY[k - 1].exp, SKY[k].exp, t);
    auto lum = [](vec3 v) { return v.x * .25f + v.y * .66f + v.z * .09f; };
    float L = lum(c[PA_HOR2]) * .8f + lum(c[PA_ZEN]) * .3f;
    vec3 g = lerpM(vec3{.93f, 1, 1.09f} * L, vec3{.082f, .067f, .060f}, nt);
    for (int i : {PA_HOR, PA_HOR2}) c[i] = lerpM(c[i], g, grey * .92f);
    for (int i : {PA_MID, PA_MID2}) c[i] = lerpM(c[i], g * .82f, grey * .92f);
    c[PA_ZEN] = lerpM(c[PA_ZEN], g * .62f, grey * .92f);
    for (int i : {PA_HAZE, PA_HAZE2}) c[i] = lerpM(c[i], g * .86f, std::max(grey * .92f, fog));
    for (int i : {PA_GLOW, PA_SIDE, PA_BACK, PA_RIM})
      c[i] *= 1 - .93f * grey;  // an overcast flattens everything towards grey; at night it throws the light of the city back
    c[PA_CLOUD] = lerpM(c[PA_CLOUD], g * .86f, grey);
    c[PA_CLOUD2] = lerpM(c[PA_CLOUD2], g * .50f, grey);
    c[PA_UP] = lerpM(c[PA_UP], lerpM(vec3{.95f, 1, 1.05f} * (lum(c[PA_UP]) * .80f), vec3{.112f, .098f, .094f}, nt), grey);
    c[PA_DOWN] = lerpM(c[PA_DOWN], vec3{1, 1, 1} * (lum(c[PA_DOWN]) * lerpM(.75f, 1.2f, nt)), grey);
    ex *= 1 + .20f * grey;
    // Sign light carried by low clouds, and cooler fill below the skyline.
    auto ndSky=[&](int i,vec3 nightCol,float strength=1.f) {
      c[i]=lerpM(c[i]*.9f+vec3{.015f,.012f,.026f},nightCol,nt*strength);
    };
    const auto &m=district;
    // Keep mid-distance haze coloured by local practicals. Cloud light stays cool.
    const vec3 aerosol=lerpM(m.haze,vec3{.036f,.063f,.087f},.12f+.25f*rain);
    ndSky(PA_HOR,aerosol*.87f); ndSky(PA_HOR2,{.023f,.057f,.086f});
    ndSky(PA_MID,lerpM(aerosol,vec3{.016f,.031f,.056f},.70f));
    ndSky(PA_MID2,{.011f,.027f,.051f}); ndSky(PA_ZEN,{.004f,.007f,.017f});
    ndSky(PA_HAZE,aerosol); ndSky(PA_HAZE2,lerpM(vec3{.024f,.062f,.089f},aerosol,.26f));
    ndSky(PA_CLOUD,aerosol*.83f,.90f); ndSky(PA_CLOUD2,{.025f,.042f,.063f},.92f);
    ndSky(PA_UP,m.sky); ndSky(PA_DOWN,lerpM(vec3{.027f,.026f,.027f},aerosol,.18f));
    ndSky(PA_SIDE,{.025f,.052f,.079f},.78f); ndSky(PA_BACK,aerosol*.64f,.74f);
    bool moon = e < -2.5f;
    float mi = smooth(-3, -10, e) * smooth(.02f, .2f, mo.y) * (1 - .9f * grey);
    sun = moon ? mo : s;
    sunCol = moon ? vec3{.105f, .14f, .22f} * mi : c[PA_SUN] * (smooth(-1.5f, 2.f, e) * (1 - .97f * grey) * (1 - .7f * fog));
    exposure = ex;
    static const float HM[][2] = {{0, .30f},  {2, .13f},     {4.5f, .06f},  {6.5f, .30f},  {8, .28f}, {10, .16f},
                                  {15, .18f}, {17.1f, .34f}, {19.5f, .60f}, {21.5f, .62f}, {24, .30f}},
                       OF[][2] = {{0, .17f},  {3, .10f},  {5.5f, .12f}, {8, .55f}, {16, .55f},
                                  {18, .72f}, {20, .52f}, {22, .30f},   {24, .17f}};  // share of windows lit through the day: homes, offices
    for (int i = 0; i < PA_SUN; i++) fr.pal[i] = {c[i].x, c[i].y, c[i].z, 0};
    vec3 d = c[PA_SUN] * 8.f * smooth(-3, 0, e);
    fr.pal[15] = {d.x, d.y, d.z, 0};
    float day = lum(c[PA_UP]) / .70f, gain = .94f / ex * lerpM(1, 1.2f, nt);
    fr.pal[16] = {.16f * day + .012f, .145f * day + .008f, .135f * day + .005f, day};
    fr.pal[17] = {.48f * gain, .35f * gain, .24f * gain, hr};
    fr.sunT = {sun.x, sun.y, sun.z, gTime};
    fr.sunC = {sunCol.x, sunCol.y, sunCol.z, ex};
    fr.sky = {s.x, s.y, s.z, smooth(-5, -14, e) * (1 - grey)};
    fr.moon = {mo.x, mo.y, mo.z, smooth(-1, -9, e) * smooth(-.01f, .06f, mo.y) * (1 - .97f * grey)};
    fr.envA = {nt, std::max(sat(gEnv.wet),.18f*rain), rain, byHour(HM, 11, hr)};
    fr.envB = {byHour(OF, 9, hr)+nt*.145f, gain, grey, (float)std::min<int>(16, (int)pud.size())};
    fr.fog = {.00020f + .00032f*nt + .00005f * smooth(35, 8, fabsf(e)) + .0010f * rain * rain + .009f * fog * fog, 200,
              .05f + .05f * smooth(45, 10, fabsf(e)) + .15f * rain + .3f * fog, sat(.35f * rain + fog)};
    // A clear foreground followed by a low, denser layer behind the street.
    fr.fog.x*=.95f+.37f*m.depth;
    fr.fog.y=148.f;
    fr.fog.z+=.048f*m.depth;
    if (indoor) {
      sunCol = {0, 0, 0};
      for (auto &q : fr.pal) q = {.010f, .012f, .012f, 0};
      fr.pal[8] = {.036f, .063f, .102f, 0};
      fr.pal[9] = {.045f, .026f, .062f, 0};
      fr.pal[16] = {.03f, .03f, .028f, .05f};
      fr.sunC = {0, 0, 0, exposure = 1.35f};
      fr.sky.w = fr.moon.w = 0;
      fr.envA = {0, 0, 0, 0};
      std::partial_sort(pudIn.begin(), pudIn.begin() + std::min<size_t>(16, pudIn.size()), pudIn.end(),
                        [&](const Puddle &a, const Puddle &b) { return len2(vec3{a.x - lastEye.x, 0, a.z - lastEye.z}) < len2(vec3{b.x - lastEye.x, 0, b.z - lastEye.z}); });
      fr.envB = {0, 1, 0, (float)std::min<size_t>(16, pudIn.size())};
      fr.fog = {.004f, 200, 0, 0};
    }
    for (int i = 0; i < 16; i++) {
      const auto &q = indoor ? pudIn : pud;
      fr.pud[i] = i < (int)q.size() ? vec4{q[i].x, q[i].z, q[i].r, q[i].sq} : vec4{};
    }
    for (int i = 0; i < 8; i++) fr.rip[i] = rip[i];
  }
  float glow = 0;  // how much light all lamps, fires and flashes near the camera give
  // Lights go into a table, and each 7 m cell of a grid around the camera lists the ones that reach it, after how high they reach.
  void gridLights(vec3 eye) {
    const float R = CELL * GRID * .5f;
    float x0 = floorf(eye.x / CELL) * CELL - R, z0 = floorf(eye.z / CELL) * CELL - R;
    struct Q {
      float k;
      int i;
    };
    static std::vector<Q> ord;
    ord.clear();
    for (int i = 0; i < (int)lights.size(); i++) {
      Light &l = lights[i];
      float d = len(vec3{l.p.x - eye.x, 0, l.p.z - eye.z}), f = 1 - smooth(R * .72f, R * .93f, d);
      if (f <= 0 || l.r <= 0) continue;
      l.c *= f;
      ord.push_back({d / l.r, i});
    }
    if (ord.size() > (size_t)LMAX) {
      std::nth_element(ord.begin(), ord.begin() + LMAX, ord.end(), [](const Q &a, const Q &b) { return a.k < b.k; });
      ord.resize(LMAX);
    }
    fr.grid = {x0, z0, 1 / CELL, (float)ord.size()};
    glow = 0;
    for (const Q &q : ord) {
      const Light &l = lights[q.i];
      glow += (l.c.x + l.c.y + l.c.z) * l.r / (1 + q.k * q.k * l.r * l.r * .002f);
    }
    if (ord.empty()) return;
    if (indoor) {  // his eye gets used to a lit room, where the torch then counts for less
      static float room = 0;
      for (const Light &t : lights) {
        if (!t.shadow) continue;
        const vec3 at = t.p + norm(t.d) * 2.5f;
        float sum = 0;
        for (const Light &l : lights) {
          const float q = len2(l.p - at) / (l.r * l.r);
          if (!l.shadow && l.r > 4 && l.cone <= 0 && q < 1) sum += (1 - q) * (1 - q) * .75f / (1 + 18 * q) * (l.c.x + l.c.y + l.c.z) * .33f;
        }
        room += (sum - room) * sat((gTime - lastT) * 2.5f);
        if (!(room >= 0 && room < 1e3f)) room = 0;
        break;
      }
      for (Light &t : lights)
        if (t.shadow) t.c *= 1 / (1 + .8f * room);
    }
    static std::vector<vec4> dat;
    dat.assign(ord.size() * 4, vec4{});
    lampPick(eye, ord.size(), [&](size_t n) -> Light & { return lights[ord[n].i]; });
    struct Slot {
      float k;
      uint16_t i;
    };
    static std::vector<Slot> cell;
    static std::vector<uint8_t> cnt;
    cell.resize((size_t)GRID * GRID * PER);
    cnt.assign((size_t)GRID * GRID, 0);
    static std::vector<float> top;  // how high the lights of a cell reach
    top.assign((size_t)GRID * GRID, -1e3f);
    int row0 = GRID, row1 = -1;
    for (int n = 0; n < (int)ord.size(); n++) {
      const Light &l = lights[ord[n].i];
      bool spot = l.cone > 0;
      vec3 dir = spot ? norm(l.d) : vec3{0, -1, 0};
      vec3 c = l.c * fr.envB.y;
      dat[n * 4] = {l.p.x, l.p.y, l.p.z, 1 / (l.r * l.r)};
      dat[n * 4 + 1] = {c.x, c.y, c.z, spot ? l.cone : 0};
      dat[n * 4 + 2] = {dir.x, dir.y, dir.z, spot && fabsf(dir.y) < .3f && !l.shadow && !indoor ? 1.f : 0.f};
      dat[n * 4 + 3] = {l.tube.x, l.tube.y, l.tube.z, 0};
      int layer = 0;
      for (auto &q : lampSh.cast)
        if (q.light == n) {
          const float *m = q.M.m;
          const vec3 x{m[0], m[4], m[8]}, z{m[2], m[6], m[10]}, d{m[3], m[7], m[11]};
          const float a = dot(z, d);
          layer = q.layer + 1;
          fr.lampM[q.layer] = q.M;
          fr.lampK[q.layer] = {1 / len(x), std::min(q.k, 1.f), a, m[14] - a * m[15]};
        }
      const uint16_t entry = (uint16_t)((n + 1) | layer << 10 | (spot && dir.y > -.99999f ? 1 << 13 : 0) | (len2(l.tube) > 0 ? 1 << 15 : 0));  // see lamps() in the shaders
      const float up = l.p.y + fabsf(l.tube.y) + (spot ? l.r * std::max(0.f, dir.y >= l.cone ? 1.f : cosf(acosf(dir.y) - acosf(l.cone))) : l.r), reach = l.r * (indoor ? .93f : .95f);  // beyond that the shaders leave it out
      float pw = c.x + c.y + c.z, sn = spot ? sqrtf(std::max(0.f, 1 - l.cone * l.cone)) : 0, fl = sqrtf(dir.x * dir.x + dir.z * dir.z);
      int a0 = std::max(0, (int)((l.p.x - l.r - x0) / CELL)), a1 = std::min(GRID - 1, (int)((l.p.x + l.r - x0) / CELL)),
          b0 = std::max(0, (int)((l.p.z - l.r - z0) / CELL)), b1 = std::min(GRID - 1, (int)((l.p.z + l.r - z0) / CELL));
      row0 = std::min(row0, b0), row1 = std::max(row1, b1);
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) {
          float cx = x0 + (a + .5f) * CELL - l.p.x, cz = z0 + (b + .5f) * CELL - l.p.z, d = sqrtf(cx * cx + cz * cz), m = CELL * .71f;
          const float ex = std::max(0.f, fabsf(cx) - CELL * .5f - fabsf(l.tube.x)), ez = std::max(0.f, fabsf(cz) - CELL * .5f - fabsf(l.tube.z));
          if (ex * ex + ez * ez > reach * reach) continue;
          if (spot && fl > .6f && d > m) {
            float along = (cx * dir.x + cz * dir.z) / fl, off = fabsf(cx * dir.z - cz * dir.x) / fl;
            if (along < -m || (off - m) * l.cone > (along + m) * sn * 1.05f) continue;
          }  // cells beside a headlight's cone
          float q = std::max(0.f, d - m) / l.r, k = pw * (1 - q * q) / (1 + 7 * q * q);
          int ci = b * GRID + a;
          Slot *s = &cell[(size_t)ci * PER];
          int nn = cnt[ci];
          top[ci] = std::max(top[ci], up);
          if (nn == PER - 1) {
            if (s[PER - 2].k >= k) continue;
            nn = PER - 2;
          }
          int at = nn;
          while (at > 0 && s[at - 1].k < k) {
            s[at] = s[at - 1];
            at--;
          }
          s[at] = {k, entry};
          cnt[ci] = (uint8_t)(nn + 1);
        }
    }
    static std::vector<uint16_t> ix;
    static int was0 = 0, was1 = GRID - 1;  // the rows of cells that had any light in them the last time
    const int a = std::min(row0, was0), b = std::max(row1, was1);
    ix.assign((size_t)std::max(b - a + 1, 0) * GRID * PER, 0);
    for (int i = row0 * GRID; i < (row1 + 1) * GRID; i++)
      if (cnt[i]) {
        uint16_t *o = &ix[(size_t)(i - a * GRID) * PER];
        *o = (uint16_t)std::min(65535.f, std::max(1.f, (top[i] + 1024) * 32 + 1));
        for (int j = 0; j < cnt[i]; j++) *++o = cell[(size_t)i * PER + j].i;
      }
    was0 = row0, was1 = row1;
    if (lampRows()) {
      glBindBuffer(GL_UNIFORM_BUFFER, lubo);
      glBufferData(GL_UNIFORM_BUFFER, LMAX * 4 * sizeof(vec4), nullptr, GL_STREAM_DRAW);
      glBufferSubData(GL_UNIFORM_BUFFER, 0, dat.size() * sizeof(vec4), dat.data());
      glBindBufferBase(GL_UNIFORM_BUFFER, 1, lubo);
    } else {
      tex(TU_LDAT, GL_TEXTURE_2D, lDat);
      glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 4, (GLsizei)ord.size(), GL_RGBA, GL_FLOAT, dat.data());
    }
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    if (b >= a) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, a, GRID * PER / 4, b - a + 1, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, ix.data());
  }

  // Picks the twenty lights that glow most in the air in front of the camera.
  void airLights(vec3 eye, vec3 fwd) {
    struct Q {
      float k;
      int i;
    };
    static std::vector<Q> o;
    o.clear();
    air_.clear();
    for (int i = 0; i < (int)lights.size(); i++) {
      const Light &l = lights[i];
      vec3 e = l.p - eye;
      float d = len(e), a = dot(e, fwd);
      if (a < -l.r * .5f || d > 260) continue;
      o.push_back({(l.c.x + l.c.y + l.c.z) * l.air * smooth(260, 150, d) * (a > d * .5f ? 1.f : .45f) / (d + 6), i});
    }
    const size_t limit=indoor?15u:lowLighting()?6u:quality==ADAPTIVE?10u:15u;
    size_t n = std::min<size_t>(o.size(),limit);
    std::partial_sort(o.begin(), o.begin() + n, o.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
    const float last = o.size() > n && n ? o[n - 1].k : 0;
    for (size_t i = 0; i < n; i++) {
      const Light &l = lights[o[i].i];
      vec3 c = l.c * (fr.envB.y * l.air * smooth(260, 150, len(l.p - eye)) * (last > 0 ? sat((o[i].k - last) / (last * .5f + 1e-6f)) : 1) *
                      (l.cone > .5f ? .67f
                       : l.r > 24   ? .25f
                                    : sat(l.r * .09f - .15f))),
           d = l.cone > .36f ? norm(l.d) : vec3{0, 0, 0};
      air_.push_back({l.p.x, l.p.y, l.p.z, l.cone > .36f ? l.cone : 0});
      air_.push_back({c.x, c.y, c.z, 1.f/std::max(3.f,l.r)});
      air_.push_back({d.x, d.y, d.z, 0});
    }  // the weakest fade out, so that none pops
  }

  // ---- geometry -------------------------------------------------------------
  struct Run {
    GLuint vao;
    uint32_t first, n;
    GLint base;  // added to every index
    float off;
  };
  typedef std::vector<Run> Runs[FM_N];
  Runs runs;
  bool sorted_ = false;  // near ones first: worth more draw calls where a pixel is dear
  bool ordered = false;  // whether the runs that see() has found are in such an order, which play() then keeps
  // Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
  // distance from eye, is left out. Only to is written, so that a helper may do it.
  static void gather(Runs &to, bool nearFirst, const Cull &cu, const GpuMesh *const *src, size_t count, vec3 eye, float small, float fine, float maxD, const Veil *veil) {
    auto gap = [&](vec3 c, vec3 h) {
      vec3 d{std::max(0.f, fabsf(c.x - eye.x) - h.x), std::max(0.f, fabsf(c.y - eye.y) - h.y), std::max(0.f, fabsf(c.z - eye.z) - h.z)};
      return len(d);
    };
    for (const GpuMesh *const *end = src + count; src < end; src++) {
      const GpuMesh *m = *src;
      if (!m->n || cu.out(m->c, m->h) || (maxD < 1e8f && gap(m->c, m->h) > maxD) || (veil && veil->hides(m->c, m->h))) continue;
      const bool many = m->ch.size() > 1;
      for (auto &q : m->ch) {
        if (many && cu.out(q.c, q.h)) continue;
        const float off = gap(q.c, q.h);
        int l = level(std::max(fine, small * off));
        uint32_t n = q.n[l], at = q.first[l] + m->pageI;
        const GLint base = (GLint)m->pageV;
        if (!n || (many && veil && veil->hides(q.c, q.h))) continue;
        auto &r = to[q.fam];
        if (!r.empty() && r.back().vao == m->vao && r.back().base == base && r.back().first + r.back().n == at && (!nearFirst || fabsf(r.back().off - off) < 3))
          r.back().n += n, r.back().off = std::min(r.back().off, off);
        else
          r.push_back({m->vao, at, n, base, off});
      }
    }
  }
  static void nearest(Runs &to) {
    for (auto &r : to) std::stable_sort(r.begin(), r.end(), [](const Run &a, const Run &b) { return a.off < b.off; });
  }
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr) {
    for (auto &r : runs) r.clear();
    ordered = sorted_;
    gather(runs, sorted_, cu, src.data(), src.size(), eye, small, fine, maxD, veil);
    if (sorted_) nearest(runs);
  }
  // All still things but those that change places with others just now: these are drawn by themselves.
  void solids(std::vector<const GpuMesh *> &o) const {
    o = statics;
    for (auto &q : fades)
      if (!q.rest) o.erase(std::find(o.begin(), o.end(), q.m));
  }
  // The main view, solid or glass: see() with what has been found ahead of time, if it was, and with what moves behind it.
  void seeMain(const Cull &view, const std::vector<const GpuMesh *> &src, vec3 eye, float px, bool glass) {
    if (!ahead.good || sorted_) return see(view, src, eye, px, 0, 1e9f, &veil);
    for (int f = 0; f < FM_N; f++) runs[f].swap(glass ? ahead.glass[f] : ahead.solid[f]);
    ordered = false;
    const GpuMesh *moving = &dyn;
    if (!glass) gather(runs, false, view, &moving, 1, eye, px, 0, 1e9f, &veil);
  }
  static int level(float size) {
    int l = 0;
    while (l + 1 < LODS && LOD_SIZE[l + 1] <= size) l++;
    return l;
  }  // the coarsest level whose losses stay below this size
  static void solidSides(int f, bool mirrored) {
    if (f == FM_WALL || f == FM_GROUND) {
      glEnable(GL_CULL_FACE);
      glFrontFace(mirrored ? GL_CW : GL_CCW);
    } else
      glDisable(GL_CULL_FACE);
  }  // walls and roads are closed bodies: their far sides need no drawing
  static void still() {
    glVertexAttrib4f(5, 1, 0, 0, 0);
    glVertexAttrib4f(6, 0, 1, 0, 0);
    glVertexAttrib4f(7, 0, 0, 1, 0);
    glVertexAttrib4f(8, 1, 1, 1, 0);
    glVertexAttrib1f(9, 0);
    glVertexAttrib4f(10, 1, 0, 0, 0);
    glVertexAttrib4f(11, 0, 1, 0, 0);
    glVertexAttrib4f(12, 0, 0, 1, 0);
    glVertexAttrib4f(13, 0, 0, 0, 0);
  }  // identity placement for meshes that are not instances
  static int row(int f) {  // the order of families in a list of draws: those that only show their shape in a map of depth lie side by side
    static const int at[FM_N] = {0, 4, 3, 1, 5, 6, 2};  // base, rich, deep; walls; ground, cut-outs and panes
    return at[f];
  }
  // Draws what see() has found of a family, or of all from f to last in the order of row(): whatever lies in the same buffers with a single call.
  // within: of the many small parts of the base and of leaves only what is nearer than so many metres.
  void play(int f, int last = -1, float within = 1e9f) const {
    struct List {
      GLuint vao;
      std::vector<GLsizei> n;
      std::vector<const void *> from;
      std::vector<GLint> base;
    };
    static std::vector<List> list;
    size_t used = 0;
    for (int k = 0; k < FM_N; k++) {
      if (row(k) < row(f) || row(k) > row(last < 0 ? f : last)) continue;
      for (const Run &r : runs[k]) {
        if (r.off >= within && (k == FM_BASE || k == FM_CUT)) continue;
        size_t i = ordered || k == FM_PANE ? std::max<size_t>(used, 1) - 1 : 0;
        while (i < used && list[i].vao != r.vao) i++;
        if (i == used) {
          if (used++ == list.size()) list.emplace_back();
          list[i].vao = r.vao;
          list[i].n.clear(), list[i].from.clear(), list[i].base.clear();
        }
        list[i].n.push_back((GLsizei)r.n);
        list[i].from.push_back((const void *)((size_t)r.first * 4));
        list[i].base.push_back(r.base);
      }
    }
    if (!used) return;
    still();
    for (size_t i = 0; i < used; i++) {
      const List &q = list[i];
      glBindVertexArray(q.vao);
      glMultiDrawElementsBaseVertex(GL_TRIANGLES, q.n.data(), GL_UNSIGNED_INT, q.from.data(), (GLsizei)q.n.size(), q.base.data());
    }
  }
  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
    uint32_t fams;  // a bit for each family it has at this level
  };
  std::vector<InstV> iv;
  std::vector<vec4> sph;
  std::vector<float> ballX, ballY, ballZ, ballR;  // the same again, by rows
  std::vector<uint8_t> seen_;
  // Sorts the queue by mesh so that every pass can draw each mesh once.
  void sortInsts() {
    struct Key {
      const GpuMesh *m;
      uint32_t i;
    };
    static std::vector<Key> key;
    static std::vector<Inst> sorted;
    const size_t n = insts.size();
    key.clear();
    bool done = true;
    for (size_t i = 0; i < n; i++) {
      done &= !i || insts[i - 1].m <= insts[i].m;
      key.push_back({insts[i].m, (uint32_t)i});
    }
    if (!done) {
      std::sort(key.begin(), key.end(), [](const Key &a, const Key &b) { return a.m != b.m ? a.m < b.m : a.i < b.i; });
      sorted.clear();
      for (const Key &k : key) sorted.push_back(insts[k.i]);
      insts.swap(sorted);
    }
    sph.clear();
    for (auto *row : {&ballX, &ballY, &ballZ, &ballR}) row->assign((n + 3) & ~(size_t)3, 0.f);
    seen_.resize((n + 3) & ~(size_t)3);
    for (auto &i : insts) {
      vec3 c = xform(i.x, i.m->c);
      float s = len(vec3{i.x.m[0], i.x.m[1], i.x.m[2]});
      const size_t k = sph.size();
      sph.push_back({c.x, c.y, c.z, (len(i.m->h) + (i.def >= 0 ? .4f : 0)) * std::max(s, .01f)});
      ballX[k] = c.x, ballY[k] = c.y, ballZ[k] = c.z, ballR[k] = sph[k].w;
    }
  }
  Veil veil;
  // Rasterize the static occluders while the main thread builds the people,
  // vehicles and effects. The world owns the meshes until the next stream().
  // Only the main thread touches GL. Always join this frame before drawing it.
  struct WallJob {
    static const int BANDS = 4;
    int left = 0;
    mat4 vp;
    vec3 eye;
    float px = 0;
    std::atomic<int> open{0};                          // bands of the veil still to be drawn
    std::vector<std::pair<float, const vec3 *>> most;  // the walls that fill most of the view, with how much
  } walls;
  // Then a helper looks what still things the main view shows. That holds for exactly the view and the fineness it was told.
  struct Ahead {
    Runs solid, glass;
    std::vector<const GpuMesh *> from;
    bool good = false;
  } ahead;
  float fineness(const View &v) const { return 2 * tanf(v.fov * .5f) / H * (lite ? 2.8f : 1.6f); }  // metres a pixel covers at one metre, and some
  // What stands still moves into the shared pages as soon as it is on show. To be called when the lists are complete.
  void house() {
    for (auto *list : {&statics, &glassy})
      for (const GpuMesh *m : *list) const_cast<GpuMesh *>(m)->house();
    for (const Fade &q : fades) const_cast<GpuMesh *>(q.m)->house();
  }
  struct Camera {
    mat4 P, Vm, VP;
    vec3 fwd, upv;
  };
  Camera camera(const View &v) const {
    Camera c;
    c.P = mPersp(v.fov, (float)W / H, nearZ, farZ);
    c.fwd = norm(v.at - v.eye);
    c.upv = v.roll != 0 ? qrot(qaxis(c.fwd, v.roll), v.up) : v.up;
    c.Vm = mLook(v.eye, v.at, c.upv);
    c.VP = c.P * c.Vm;
    return c;
  }
  bool wallsStarted = false;  // set and consumed on the render thread
  void startWalls(const View &v) {
    if (!Team::hands() || statics.empty()) return;
    walls.vp = camera(v).VP;
    walls.eye = v.eye;
    walls.px = fineness(v);
    wallsStarted = true;
    gTeam.send([](void *who, int) {
      Renderer &r = *(Renderer *)who;
      r.choose(Cull(r.walls.vp, true), r.walls.vp, r.walls.eye);
      r.walls.open = WallJob::BANDS;
      for (int k = 0; k < WallJob::BANDS; k++) gTeam.send(drape, who, k, r.walls.left, true);
    }, this, 0, walls.left);
  }
  static void drape(void *who, int band) {  // whoever is done last looks what shows beside the veil
    Renderer &r = *(Renderer *)who;
    r.hang(band, WallJob::BANDS);
    if (r.walls.open.fetch_sub(1) == 1) r.lookAhead();
  }
  void lookAhead() {
    const Cull view(walls.vp, true);
    for (int f = 0; f < FM_N; f++) ahead.solid[f].clear(), ahead.glass[f].clear();
    solids(ahead.from);
    gather(ahead.solid, false, view, ahead.from.data(), ahead.from.size(), walls.eye, walls.px, 0, 1e9f, &veil);
    gather(ahead.glass, false, view, glassy.data(), glassy.size(), walls.eye, walls.px, 0, 1e9f, &veil);
  }
  void stopWalls() {
    gTeam.wait(walls.left);
    wallsStarted = false;
  }
  std::vector<vec4> air_;                                // what FS_AIR needs: the lights in view that show in the air
  void choose(const Cull &cu, const mat4 &vp, vec3 eye) {  // the walls that fill most of the view: hang() then draws the veil from them
    auto &w = walls.most;
    w.clear();
    veil.begin(vp);
    for (const GpuMesh *m : statics) {
      if (m->face.empty() || cu.out(m->c, m->h)) continue;
      for (size_t i = 0; i < m->face.size(); i++) {
        const WallFace &q = m->face[i];
        const vec3 e = eye - q.c;
        const float far_ = dot(e, e);
        if (far_ > q.reach || dot(q.n, e) <= 0) continue;
        const float d = std::max(4.f, sqrtf(far_) - q.r), k = 4 * q.r * q.r / (d * d);
        if (k > WALL_LEAST) w.push_back({k, &m->wall[i * 3]});
      }
    }
    if (w.size() > 400) {
      std::nth_element(w.begin(), w.begin() + 400, w.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
      w.resize(400);
    }
  }
  void hang(int band, int bands) {  // one of so many bands of the veil, each a whole number of its blocks high
    const int rows = Veil::VH / Veil::BK, a = rows * band / bands * Veil::BK, b = rows * (band + 1) / bands * Veil::BK;
    for (auto &q : walls.most) veil.wall(q.second, a, b);
    veil.finish(a, b);
  }
  // Where on a map of the sun something that moves has been drawn, in 32 by 32 squares: only those have to be taken from the kept map again.
  struct Print {
    static constexpr int N = 32;
    uint32_t row[N] = {};
    void mark(float x, float y, float rx, float ry) {  // middle and half size, in units of half the map
      auto at = [](float f) { return (int)clampf((f + 1) * (N / 2), 0, N - 1); };
      if (x + rx < -1 || x - rx > 1 || y + ry < -1 || y - ry > 1) return;
      const uint32_t bits = (0xffffffffu >> (N - 1 - at(x + rx))) & (0xffffffffu << at(x - rx));
      for (int i = at(y - ry), e = at(y + ry); i <= e; i++) row[i] |= bits;
    }
    void box(const mat4 &M, vec3 c, vec3 h, float more) {
      const float *m = M.m;
      mark(m[0] * c.x + m[4] * c.y + m[8] * c.z + m[12], m[1] * c.x + m[5] * c.y + m[9] * c.z + m[13], fabsf(m[0]) * (h.x + more) + fabsf(m[4]) * (h.y + more) + fabsf(m[8]) * (h.z + more),
           fabsf(m[1]) * (h.x + more) + fabsf(m[5]) * (h.y + more) + fabsf(m[9]) * (h.z + more));
    }
    // The same for a box that has been turned and moved by X.
    void body(const mat4 &M, const mat4 &X, vec3 c, vec3 h, float more) {
      const float *m = M.m, *x = X.m;
      float at[2], half_[2];
      for (int k = 0; k < 2; k++) {
        const vec3 u{m[k], m[4 + k], m[8 + k]};
        const float a = u.x * x[0] + u.y * x[1] + u.z * x[2], b = u.x * x[4] + u.y * x[5] + u.z * x[6], d = u.x * x[8] + u.y * x[9] + u.z * x[10];
        at[k] = a * c.x + b * c.y + d * c.z + u.x * x[12] + u.y * x[13] + u.z * x[14] + m[12 + k];
        half_[k] = fabsf(a) * h.x + fabsf(b) * h.y + fabsf(d) * h.z + more * len(u);
      }
      mark(at[0], at[1], half_[0], half_[1]);
    }
    void add(const Print &o) {
      for (int i = 0; i < N; i++) row[i] |= o.row[i];
    }
    // As few rectangles as it takes without much ado: x, y, end of x, end of y, six bits each. More than most: one for everything.
    int rects(int *o, int most) const {
      struct Open {
        int x, e, y;
      } open_[N];
      int n = 0, no = 0;
      for (int y = 0; y <= N; y++) {
        const uint32_t r = y < N ? row[y] : 0;
        Open cur[N];
        int nc = 0;
        for (int x = 0; x < N;) {
          if (!(r >> x & 1)) {
            x++;
            continue;
          }
          int e = x;
          while (e < N && r >> e & 1) e++;
          cur[nc++] = {x, e, y};
          x = e;
        }
        for (int i = 0; i < no; i++) {
          bool on = false;
          for (int k = 0; k < nc; k++)
            if (cur[k].x == open_[i].x && cur[k].e == open_[i].e) cur[k].y = open_[i].y, on = true;
          if (on) continue;
          if (n == most) return o[0] = 32 << 12 | 32 << 18, 1;
          o[n++] = open_[i].x | open_[i].y << 6 | open_[i].e << 12 | y << 18;
        }
        no = nc;
        std::copy(cur, cur + nc, open_);
      }
      return n;
    }
  };
  // Which casters a map of the sun can do without: those that stand wholly where the finer map before it is asked, and those whose shadow falls beside the picture
  // and beside what the puddles show.
  struct Shade {
    const Cull *view, *mirror;
    vec3 sun;  // towards it
    const mat4 *finer = nullptr, *map = nullptr;
    Print *print = nullptr;  // gets the place of all that is not left out
    bool beside(const Cull &cu, vec3 c, vec3 end, float r) const {
      for (int i = 0; i < cu.n; i++) {
        const vec4 &q = cu.p[i];
        if (std::max(q.x * c.x + q.y * c.y + q.z * c.z, q.x * end.x + q.y * end.y + q.z * end.z) + q.w < -r - .6f) return true;
      }
      return false;
    }
    bool idle(vec3 c, float r) const {
      if (finer) {
        const float *m = finer->m, k = (r + .3f) * sqrtf(m[0] * m[0] + m[4] * m[4] + m[8] * m[8]);
        const float x = m[0] * c.x + m[4] * c.y + m[8] * c.z + m[12], y = m[1] * c.x + m[5] * c.y + m[9] * c.z + m[13];
        if (std::max(fabsf(x), fabsf(y)) + k < .88f) return true;
      }
      const vec3 end = c - sun * (std::max(0.f, c.y + r + 8) / sun.y);  // where the shadow has reached the lowest ground
      return beside(*view, c, end, r) && (!mirror || beside(*mirror, c, end, r));
    }
  };
  // Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1, int who = EYE,
                          const Shade *shade = nullptr) {
    std::vector<Batch> o;
    o.reserve(128);
    static std::vector<uint32_t> by[LODS];
    const size_t count = insts.size();
    cu.balls(ballX.data(), ballY.data(), ballZ.data(), ballR.data(), count, seen_.data());
    for (size_t i = 0; i < count;) {
      if (!seen_[i]) {
        i++;
        continue;
      }
      const GpuMesh *m = insts[i].m;
      for (; i < count && insts[i].m == m; i++) {
        if (!seen_[i] || (only >= 0 && insts[i].thin != only) || !(insts[i].show & who)) continue;
        const vec4 &s = sph[i];
        vec3 c{s.x, s.y, s.z};
        float d = std::max(0.f, len(c - eye) - s.w), sz = std::max(fine, small * d);
        if (s.w * 2 < sz || d > maxD || (veil && veil->hides(c, {s.w, s.w, s.w})) || (shade && shade->idle(c, s.w))) continue;
        if (shade) shade->print->body(*shade->map, insts[i].x, m->c, m->h, insts[i].def >= 0 ? .4f : .12f);
        if (who == SUN0 && insts[i].tint.w > 0 && s.w > 1.2f) sz = std::max(sz, LOD_SIZE[1]);  // the shadow of a car does not show its trim
        // Preserve the trim and lamps on nearby cars even at low render scales.
        if (only == 0 && insts[i].tint.w > 0 && d < 9) sz = std::min(sz, .055f);
        by[level(sz)].push_back((uint32_t)i);
      }
      for (int l = 0; l < LODS; l++) {
        if (by[l].empty()) continue;
        uint32_t fams = 0;
        for (auto &q : m->ch)
          if (q.n[l]) fams |= 1u << q.fam;
        if (m->n && fams) {
          o.push_back({m, (int)iv.size(), (int)by[l].size(), l, fams});
          for (uint32_t k : by[l]) {
            const Inst &q = insts[k];
            iv.emplace_back();
            InstV &v = iv.back();
            for (int r = 0; r < 3; r++)
              for (int j = 0; j < 4; j++) v.m[r * 4 + j] = q.x.m[j * 4 + r];
            v.tint[0] = q.tint.x;
            v.tint[1] = q.tint.y;
            v.tint[2] = q.tint.z;
            v.tint[3] = q.tint.w;
            v.def = (float)(q.def + 1);
            v.was = (float)k;
            v.coat = q.coat;
            v.blood[0] = q.blood.x;
            v.blood[1] = q.blood.y;
            v.blood[2] = q.blood.z;
            v.blood[3] = q.blood.w;
          }
        }
        by[l].clear();
      }
    }
    return o;
  }
  // The draws of such lists, for the card to read: laid down when a pass first asks for a list, family by family.
  struct Laid {
    int at;    // its first instance, which no other list has
    size_t n;  // how many batches
    uint32_t from[FM_N + 1];
  };
  std::vector<DrawV> orders;
  std::vector<Laid> laid;
  GLuint orderVb = 0;
  size_t orderRoom = 0, sent = 0;
  GpuMesh depot;  // stands for the whole depot: its buffers with the attributes of instances
  const Laid &lay(const std::vector<Batch> &b) {
    for (const Laid &l : laid)
      if (l.at == b[0].at && l.n == b.size()) return l;
    static std::vector<DrawV> by[FM_N];
    for (const Batch &q : b) {
      const Depot::Slot &s = q.m->slot;
      if (!s.fresh) gDepot.put(q.m->vb, q.m->ib, q.m->nv, q.m->ni, q.m->slot);
      for (const Chunk &c : q.m->ch)
        if (c.n[q.lod]) by[row(c.fam)].push_back({(GLuint)c.n[q.lod], (GLuint)q.n, s.i + (GLuint)c.first[q.lod], (GLint)s.v, (GLuint)q.at});
    }
    Laid l{b[0].at, b.size(), {}};
    for (int k = 0; k < FM_N; k++) {
      l.from[k] = (uint32_t)orders.size();
      orders.insert(orders.end(), by[k].begin(), by[k].end());
      by[k].clear();
    }
    l.from[FM_N] = (uint32_t)orders.size();
    laid.push_back(l);
    return laid.back();
  }
  void sendOrders() {
    if (sent == orders.size()) return;
    if (!orderVb) glGenBuffers(1, &orderVb);
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, orderVb);
    if (!sent || orders.size() > orderRoom) {
      orderRoom = std::max(orderRoom, orders.size() * 2);
      glBufferData(GL_DRAW_INDIRECT_BUFFER, (GLsizeiptr)(orderRoom * sizeof(DrawV)), nullptr, GL_STREAM_DRAW);
      sent = 0;
    }
    glBufferSubData(GL_DRAW_INDIRECT_BUFFER, (GLintptr)(sent * sizeof(DrawV)), (GLsizeiptr)((orders.size() - sent) * sizeof(DrawV)), &orders[sent]);
    sent = orders.size();
  }
  // Draws one family of a list, or all from f to last in the order of row().
  void play(const std::vector<Batch> &b, int f, int last_ = -1) {
    if (b.empty()) return;
    if (const DrawMany many = drawMany()) {
      const Laid &l = lay(b);
      const uint32_t from = l.from[row(f)], to = l.from[row(last_ < 0 ? f : last_) + 1];
      if (from == to) return;
      sendOrders();
      if (!gDepot.vao || !depot.vaoI) {
        depot.vb = gDepot.vb, depot.ib = gDepot.ib;
        depot.layoutI(depot.vaoI);
        gDepot.vao = depot.vaoI;
      } else
        glBindVertexArray(depot.vaoI);
      depot.aim(ivb, 0, multi ? 0 : wvb);
      many(GL_TRIANGLES, GL_UNSIGNED_INT, (const void *)(from * sizeof(DrawV)), (GLsizei)(to - from), 0);
      return;
    }
    if (last_ >= 0 && last_ != f) {
      for (int k = 0; k < FM_N; k++)
        if (row(k) >= row(f) && row(k) <= row(last_)) play(b, k);
      return;
    }
    const GpuMesh *last = nullptr;
    bool bound = false;
    for (auto &q : b) {
      if (!(q.fams >> f & 1)) continue;
      if (q.m != last) last = q.m, bound = false;
      q.m->instances(ivb, (size_t)q.at, q.n, f, q.lod, multi ? 0 : wvb, bound);  // only the main view reads where they were, and only it has these rows
    }
  }

  // Lays down the depth of the main view before its colours, so that the costly shaders run little more than once a pixel: the still things that see() has found, small
  // parts and leaves only nearby, and of the others those that hide more than they cost. Both programs place a corner alike to the last bit; the small offset is for a
  // driver that does not. turn: the number of the picture as the scene shader gets it, by which leaves and fences thin out; 0: smooth edges, which are left to it.
  // VS_SCENE is shared with the shadow maps and cube captures. Bind both
  // uniforms together so those passes never inherit the player's projection.
  static void sceneView(Prog &p, const mat4 &vp, const mat4 *projection = nullptr) {
    p.m("uVP", vp);
    p.v2("uClipDepth", projection ? -projection->m[10] : 0.f, projection ? projection->m[14] : 0.f);
  }
  void lay(const mat4 &vp, const mat4 &projection, vec3 eye, float turn, const std::vector<Batch> &b) {
    static std::vector<Batch> big;
    big.clear();
    for (auto &q : b) {
      uint32_t corners = 0;
      for (auto &c : q.m->ch)
        if (c.fam != FM_CUT && c.fam != FM_PANE) corners += c.n[q.lod];
      // How much of the view they fill, as the square of size over distance: a pixel is about 1e-6 of it, and hidden once saves the card as much time as a corner or two cost.
      const float r2 = len2(q.m->h);
      float fills = 0;
      for (int i = q.at; i < q.at + q.n; i++) fills += r2 / std::max(r2, len2(vec3{iv[i].m[3], iv[i].m[7], iv[i].m[11]} - eye));
      if (fills > .0025f + (float)corners * (float)q.n * 2e-7f) big.push_back(q);
    }
    for (int k = 0; k < 3; k++) glColorMaski(k, 0, 0, 0, 0);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(.02f, 1.f);
    static const int from[] = {FM_WALL, FM_BASE, FM_CUT}, to[] = {FM_GROUND, FM_DEEP, FM_CUT};
    for (int k = 0; k < (turn > 0 ? 3 : 2); k++) {  // closed bodies, what is seen from both sides, what has holes
      Prog &p = k == 2 ? keep : depth;
      p.use();
      sceneView(p, vp, &projection);
      p.f("uGust", gTime);
      if (k == 2) p.f("uTurn", turn);
      solidSides(from[k], false);
      play(from[k], to[k], 60);
      play(big, from[k], to[k]);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    for (int k = 0; k < 3; k++) glColorMaski(k, 1, 1, 1, 1);
  }

  // A local, scene-linear reflection of the real skyline, street and signs.
  // Refresh one side per picture. Only the static city goes into the cube, so
  // a car never reflects its own interior. The distant fleet uses envAt().
  struct CarReflection {
    static constexpr int side = 384;
    GLuint fb = 0, cube = 0, depth = 0;
    vec3 at;
    int face = 0, age = 0, idle = 0;
    float hour = -100, weight = 0;
    bool failed = false, sound = false;  // sound: the graphics have said that they can draw into it. Asked once, for a driver on a thread of its own has to catch up first
    int due = 0;    // so many sides are drawn one after another
    float lit = 0;  // the light about when that began
    // While the car has hardly moved since the last side its picture will do as it is. A side now and then keeps up with the lights of the street. When there is suddenly more or
    // less light about (glow) or another hour all sides go round once: a flash must not stay behind in the paint.
    bool rests(vec3 eye, float glow) {
      if (fabsf(glow - lit) > lit * .12f + .5f) lit = glow, due = 6 + (6 - face) % 6;
      if (age < 16 || len(eye - at) > .16f || fabsf(hour - gEnv.hour) > .3f || due > 0 || ++idle % 4 == 0) {
        due = std::max(due - 1, 0);
        return false;
      }
      Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, cube);
      return true;
    }
    bool start(vec3 eye) {
      if (failed) return false;
      if (!fb) {
        glGenFramebuffers(1, &fb);
        glGenTextures(1, &cube);
        Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, cube);
        for (int i = 0; i < 6; i++)
          glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA16F, side, side, 0, GL_RGBA, GL_FLOAT, nullptr);
        for (GLenum axis : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R})
          glTexParameteri(GL_TEXTURE_CUBE_MAP, axis, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, 5);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
        depth = makeTex(side, side, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr, false);
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depth, 0);
      }
      Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, 0);
      if (age && (len(eye - at) > 10 || fabsf(hour - gEnv.hour) > .3f)) reset();
      at = eye;
      hour = gEnv.hour;
      glBindFramebuffer(GL_FRAMEBUFFER, fb);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + face, cube, 0);
      if (!sound && !(sound = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE)) {
        failed = true;
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        return false;
      }
      glViewport(0, 0, side, side);
      glClearColor(0, 0, 0, 0);
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      return true;
    }
    mat4 view() const {
      static const vec3 d[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
      const vec3 up = face == 2 ? vec3{0, 0, 1} : face == 3 ? vec3{0, 0, -1} : vec3{0, -1, 0};
      return mPersp(PI * .5f, 1, .32f, 950) * mLook(at, at + d[face], up);
    }
    void finish() {
      glBindFramebuffer(GL_FRAMEBUFFER, 0);
      Renderer::tex(TU_D, GL_TEXTURE_CUBE_MAP, cube);
      face = (face + 1) % 6;
      age = std::min(age + 1, 16);
      if (age >= 6 && !face) glGenerateMipmap(GL_TEXTURE_CUBE_MAP);  // once all sides have been round
      weight = smooth(5, 10, (float)age);
    }
    void reset() {
      face = age = 0;
      weight = 0;
    }
    void bind(Prog &p) const {
      p.v3("uCarAt", at);
      p.f("uCarStrength", weight);
    }
  } reflection;

  bool carInView(vec3 eye, vec3 fwd, vec3 &at) const {
    // Look for a painted body rather than a wheel or a detached part.
    float best = 30;
    for (size_t i = 0; i < insts.size(); ++i) {
      if (insts[i].tint.w <= 0 || sph[i].w < 1.65f) continue;
      vec3 p{sph[i].x, sph[i].y, sph[i].z}, v = p - eye;
      float z = dot(v, fwd);
      if (z < -sph[i].w) continue;
      float d = len(v), score = d + 2 * (d - z);
      if (score < best) {
        at = p + vec3{0, .35f, 0};
        best = score;
      }
    }
    return best < 30;
  }

  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player. The still parts of 0, 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing that moves.
  bool farTurn = false;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, rest = 0, age = 0, late = 0;
    uint32_t still = 0;  // what stands on it, see standsOn
  };
  uint32_t standsOn(const mat4 &M) const {  // another number as soon as a mesh that reaches into this map is made anew, comes or goes
    const Cull cu(M, false);
    uint32_t sum = 1;
    for (const GpuMesh *m : statics)
      if (m->n && !cu.out(m->c, m->h)) sum += m->made * 2654435761u ^ m->made >> 7;
    return sum;
  }
  Casc cs[CASC];
  Print printed[3];  // where the maps hold something that moves
  static constexpr float LOOSE = .08f;  // how far the player may stray from the middle of cascade 0 before it is drawn anew, in units of half its size
  vec3 focusWas;
  mat4 sunView(vec3 ctr, vec3 sn, float r) const {  // orthographic, snapped to whole texels so that edges hold still while the camera moves
    const float D = r > 300 ? 2200.f : 420.f;
    mat4 L = mLook(ctr + sn * D, ctr, {0, 1, 0});
    float tx = 2 * r / SM;
    vec3 o = xform(L, {0, 0, 0});
    L.m[12] -= fmodf(o.x, tx);
    L.m[13] -= fmodf(o.y, tx);
    return mOrtho(-r, r, -r, r, 1, D * 2 + 60) * L;
  }
  // What belongs to the tiles and stirs in the wind close to the player. It is drawn anew each time, all else on cascade 0 that stands still is kept.
  struct {
    std::vector<Run> runs, firm;  // firm: fences and the like, which are cut out as well but stand still
    Print print;
  } leaves;
  void findLeaves(const mat4 &M) {
    const Cull cu(M, false);
    leaves.runs.clear();
    leaves.firm.clear();
    leaves.print = Print();
    for (const GpuMesh *m : statics) {
      if (!m->n || cu.out(m->c, m->h)) continue;
      for (const Chunk &q : m->ch) {
        if (q.fam != FM_CUT || !q.n[0] || cu.out(q.c, q.h)) continue;
        (q.stirs ? leaves.runs : leaves.firm).push_back({m->vao, q.first[0] + m->pageI, q.n[0], (GLint)m->pageV, 0});
        if (q.stirs) leaves.print.box(M, q.c, q.h, .15f);
      }
    }
  }
  // Takes the squares of a map in which something has moved from the kept one again, or all of it.
  void again(int c, const Print &p, bool all) {
    int o[260] = {};
    const int n = all ? (o[0] = 32 << 12 | 32 << 18, 1) : p.rects(o, 256);
    if (!n) return;
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, keepTex);
    restore.use();
    restore.i("uLayer", c);
    glUniform4iv(restore.u("uRun"), (n + 3) / 4, o);
    glBindVertexArray(emptyVao);
    glDepthFunc(GL_ALWAYS);
    glDrawArrays(GL_TRIANGLES, 0, n * 6);
    glDepthFunc(GL_LEQUAL);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
  }
  enum Cast { SOLID = 1, LEAVES = 2, MOVING = 4 };  // all that belongs to the tiles, without and with what stirs in the wind; the mesh of those who move
  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine) { cast(vp, Cast((still_ ? SOLID | LEAVES : 0) | (moving ? MOVING : 0)), moving, fine); }
  // Those who move, one by one: whoever throws a shadow into the picture and is not in a finer map.
  void seeMoving(const Cull &cu, const Shade &sh, bool stirring) {
    for (auto &r : runs) r.clear();
    if (stirring) runs[FM_CUT] = leaves.runs;
    if (dyn.n)
      for (const Chunk &q : dyn.ch) {
        if (!q.n[0] || cu.out(q.c, q.h) || sh.idle(q.c, len(q.h))) continue;
        sh.print->box(*sh.map, q.c, q.h, .05f);
        auto &r = runs[q.fam];
        if (!r.empty() && r.back().vao == dyn.vao && r.back().first + r.back().n == q.first[0])
          r.back().n += q.n[0];
        else
          r.push_back({dyn.vao, q.first[0], q.n[0], 0});
      }
  }
  void cast(const mat4 &vp, Cast what, const std::vector<Batch> *things, float fine, const Shade *shade = nullptr) {
    Cull cu(vp, false);
    static std::vector<const GpuMesh *> dy;
    dy = {&dyn};
    for (int k = 0; k < 2; k++) {
      if (!(what & (k ? MOVING : SOLID | LEAVES))) continue;
      if (k && shade)
        seeMoving(cu, *shade, shade->map == &fr.sh[0]);
      else
        see(cu, k ? dy : statics, {0, 0, 0}, 0, k ? 0 : fine);
      if (what == SOLID) runs[FM_CUT] = leaves.firm;
      for (int cut = 0; cut < 2; cut++) {
        const bool own = k || what & SOLID, more = things && (k || !(what & MOVING));
        if (!own && !more) continue;
        if (shade && things->empty() && (cut ? runs[FM_CUT].empty() : runs[FM_BASE].empty() && runs[FM_WALL].empty() && runs[FM_RICH].empty() && runs[FM_DEEP].empty())) continue;
        Prog &p = cut ? depthCut : depth;
        p.use();
        sceneView(p, vp);
        p.f("uGust", gTime);
        for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_DEEP, (int)FM_CUT})
          if ((f == FM_CUT) == (cut == 1)) {
            if (f == FM_RICH || f == FM_DEEP) continue;  // together with the first
            const int last = f == FM_BASE ? (int)FM_DEEP : f;
            solidSides(f, false);
            if (own) play(f, last);
            if (more) play(*things, f, last);
          }
      }
    }
    glDisable(GL_CULL_FACE);
  }

  // ---- light from all round ----
  // A small cube of what can be seen from one place, sifted for every roughness, and a smaller one of what falls on a matt surface. In the city the shaders
  // paint the picture (sky and street of the hour), below ground it is taken of the station itself, one side a frame, from where the player stands.
  struct Probe {
    static const int SIDE = 128, LEVELS = 5, MATT = 16;
    GLuint fb = 0, raw = 0, env = 0, irr = 0, depth = 0;
    Prog sift;
    int face = 0, todo = 0;
    bool in = false, ready = false;
    float hour = -99, rain = 0, fog = 0;
    vec3 at, lo{-95, -1.1f, -5.2f}, hi{95, 4.3f, 10.7f};  // lo, hi: the room it stands in, to set reflections right
    static GLuint cube(int side, int levels, bool mip) {
      GLuint t = 0;
      glGenTextures(1, &t);
      tex(TU_A, GL_TEXTURE_CUBE_MAP, t);
      for (int l = 0; l < levels; l++)
        for (int i = 0; i < 6; i++)
          glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, l, GL_RGBA16F, side >> l, side >> l, 0, GL_RGBA, GL_FLOAT, nullptr);
      for (GLenum a : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_CUBE_MAP, a, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
      glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAX_LEVEL, levels - 1);
      return t;
    }
    void init() {
      sift = makeProg("probe", VS_FULL, FS_PROBE);
      raw = cube(SIDE, 8, true);
      env = cube(SIDE, LEVELS, true);
      irr = cube(MATT, 1, false);
      depth = makeTex(SIDE, SIDE, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr, false);
      glGenFramebuffers(1, &fb);
      glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
    }
    mat4 view(int f) const {  // starts beyond his own arms and the gun; where a wall is nearer than that the picture stays as it was
      static const vec3 d[] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
      return mPersp(PI * .5f, 1, .8f, 260) * mLook(at, at + d[f], f == 2 ? vec3{0, 0, 1} : f == 3 ? vec3{0, 0, -1} : vec3{0, -1, 0});
    }
    void target(GLuint t, int f, int level, bool deep) {
      glBindFramebuffer(GL_FRAMEBUFFER, fb);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, deep ? depth : 0, 0);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_CUBE_MAP_POSITIVE_X + f, t, level);
    }
    void pass(GLuint emptyVao, int f, float mode, float blend) {
      sift.i("uFace", f);
      sift.f("uMode", mode);
      sift.f("uSide", (float)SIDE);
      sift.f("uBlend", blend);
      glBindVertexArray(emptyVao);
      glDrawArrays(GL_TRIANGLES, 0, 3);
    }
  } probe;
  std::vector<Batch> inProbe;
  int probeFaces = 0;
  // Called before the instances are sent off: says how many sides are due and queues what stands about for them.
  void probePlan(vec3 eye) {
    Probe &p = probe;
    const float dh = fabsf(gEnv.hour - p.hour);
    const bool cut = !p.ready || p.in != indoor || (!indoor && dh > .2f && dh < 23.8f) || (indoor && len(eye - p.at) > 25);
    if (cut)
      p.todo = 6, p.face = 0;
    else if (!p.todo && (indoor || dh > .004f || fabsf(gEnv.rain - p.rain) > .01f || fabsf(gEnv.fog - p.fog) > .01f))
      p.todo = 6;
    if (cut || (p.todo == 6 && !indoor)) p.hour = gEnv.hour, p.rain = gEnv.rain, p.fog = gEnv.fog;
    if (indoor) p.at = eye;
    p.in = indoor;
    probeFaces = cut ? 6 : p.todo ? 1 : 0;
    inProbe.clear();
    if (indoor && probeFaces == 1 && !insts.empty()) inProbe = pick(Cull(p.view(p.face), true), eye, .02f, .03f, 60);
    fr.probe[0] = {p.at.x, p.at.y, p.at.z, indoor ? 1.f : 0.f};
    fr.probe[1] = {p.lo.x, p.lo.y, p.lo.z, multi ? 0.f : (float)(pictures & 63)};  // and which picture this is, for noise that comes to rest over a few of them
    fr.probe[2] = {p.hi.x, p.hi.y, p.hi.z, 0};
  }
  void probeDraw() {
    Probe &p = probe;
    if (!p.fb) p.init();
    tex(TU_ENV, GL_TEXTURE_CUBE_MAP, p.env);
    tex(TU_IRR, GL_TEXTURE_CUBE_MAP, p.irr);
    if (!probeFaces) return;
    const bool all = probeFaces == 6;
    static std::vector<const GpuMesh *> scenery;
    if (indoor) {
      scenery = statics;
      scenery.push_back(&dyn);
    }
    if (all && indoor) {  // nothing is known yet: start from a dim grey
      glClearColor(.05f, .05f, .05f, 1);
      for (int f = 0; f < 6; f++) {
        for (int l = 0; l < Probe::LEVELS; l++) p.target(p.env, f, l, false), glClear(GL_COLOR_BUFFER_BIT);
        p.target(p.irr, f, 0, false);
        glClear(GL_COLOR_BUFFER_BIT);
      }
    }
    for (int round = 0; round < (all && indoor ? 2 : 1); round++) {
      for (int k = 0; k < probeFaces; k++) {
        const int f = (p.face + k) % 6;
        p.target(p.raw, f, 0, indoor);
        glViewport(0, 0, Probe::SIDE, Probe::SIDE);
        glDisable(GL_BLEND);
        if (!indoor) {
          glDisable(GL_DEPTH_TEST);
          common(p.sift, p.at, (float)Probe::SIDE, (float)Probe::SIDE);
          p.pass(emptyVao, f, -2, 1);
          continue;
        }
        glEnable(GL_DEPTH_TEST);
        glClearColor(0, 0, 0, 0);
        glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
        const mat4 vp = p.view(f);
        see(Cull(vp, true), scenery, p.at, .012f, 0, 120);
        for (int m : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND, (int)FM_DEEP}) {
          Prog &q = low[m];
          common(q, p.at, (float)Probe::SIDE, (float)Probe::SIDE);
          sceneView(q, vp);
          q.f("uPlane", -10000);
          q.f("uGust", gTime);
          solidSides(m, false);
          play(m);
          if (!all) play(inProbe, m);
        }
        glDisable(GL_CULL_FACE);
      }
      glDisable(GL_DEPTH_TEST);
      tex(TU_A, GL_TEXTURE_CUBE_MAP, p.raw);
      if (all || !indoor || p.face == 5) glGenerateMipmap(GL_TEXTURE_CUBE_MAP);  // of all sides at once, so only when all have been round
      const float blend = all || !indoor ? 1.f : .45f;
      if (blend < 1) {
        glEnable(GL_BLEND);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
      }
      for (int k = 0; k < probeFaces; k++) {
        const int f = (p.face + k) % 6;
        for (int l = 0; l <= Probe::LEVELS; l++) {
          const bool matt = l == Probe::LEVELS;
          const int side = matt ? Probe::MATT : Probe::SIDE >> l;
          p.target(matt ? p.irr : p.env, f, matt ? 0 : l, false);
          glViewport(0, 0, side, side);
          common(p.sift, p.at, (float)side, (float)side);
          p.pass(emptyVao, f, matt ? -1.f : l / (Probe::LEVELS - 1.f), blend);
        }
      }
      glDisable(GL_BLEND);
    }
    if (!all) p.face = (p.face + 1) % 6;
    p.todo = all ? 0 : p.todo - 1;
    p.ready = true;
    tex(TU_A, GL_TEXTURE_CUBE_MAP, 0);
    glEnable(GL_DEPTH_TEST);
  }

  // ---- shadows of lamps ----
  // The few lamps that count most round the camera get a depth map each: first whoever asks for one (the light on a gun), then the strongest near ones. What
  // stands still is kept, only what moves is drawn afresh. Of the headlights in the street two have to do, and they take turns: a map is looked up with the
  // matrix it was drawn with, so it may be a picture old.
  struct LampShadows {
    static const int N = 6;
    enum How { KEPT, WHOLE, OLD };  // walls from the store and what moves on top, all of it anew, the map as it is
    struct Cast {
      mat4 M;
      size_t light = 0;
      int layer = 0;
      float k = 0;  // how much it counts, so that a lamp which leaves the few does not blink
      bool fresh = false, asked = false;
      How how = KEPT;
      vec3 p;
      float wide = 1;  // half the width of what it lights a metre away
      std::vector<Batch> in;
    };
    struct Stay {  // a thing among the instances that stands still: it is in the store with the walls
      size_t key;
      int lod;
      bool there;
    };
    struct Slot {
      vec3 p, d;  // where the map was drawn from
      float cone = -9;
      size_t seen = 0, moved = 0;  // the walls that are in the store, and what moves in the map
      int rect[4] = {0, 0, 0, 0};  // where the map differs from the store: x, y from and to
      int age = 0;
      bool used = false;
      vec3 at;  // where the lamp was last
      mat4 M;
      int old = 0;
      std::vector<Stay> stay;     // by key
      int rested = 0, calm = 0;  // for how many pictures there have been others that could go there, and from which picture on they may
      int late = 0;              // how often other walls had to wait for their turn to go there
    } slot[N];
    int side = 0;
    GLuint tex = 0, keep = 0, fb[N] = {}, keepFb[N] = {};
    std::vector<Cast> cast;
    std::vector<vec3> was;
  } lampSh;
  template <class F>
  void lampPick(vec3 eye, size_t n, F &&get) {
    LampShadows &S = lampSh;
    S.cast.clear();
    static std::vector<vec3> now;
    now.clear();
    struct C {
      float k;
      size_t i;
    };
    static std::vector<C> o;
    o.clear();
    if (indoor || gEnv.night() > .05f)
      for (size_t i = 0; i < n; i++) {
        const Light &l = get(i);
        const float d = len(l.p - eye), pw = l.c.x + l.c.y + l.c.z, reach = !indoor ? 34.f : std::max(30.f, l.r * .8f);  // the head-lights of a train come from far
        if (l.r < 3.5f || pw < .05f || d > reach) continue;
        if (!l.shadow) {
          if (l.cone <= 0 && (!indoor || l.p.y < 1.6f)) continue;  // a bare bulb only throws them downwards
          now.push_back(l.p);
          bool old = false;  // a flash that was not there a moment ago gets none
          for (vec3 q : S.was) old |= len(q - l.p) < .8f;
          if (!old) continue;
        }
        o.push_back({l.shadow ? 1e6f / (1 + d) : pw * smooth(reach, reach * .75f, d) / (1 + d * d * (indoor ? 5.5f / (l.r * l.r) : .06f)), i});
      }
    S.was.swap(now);
    if (o.empty()) return;
    std::sort(o.begin(), o.end(), [](const C &a, const C &b) { return a.k > b.k; });
    const size_t most = lite && !software ? 2 : indoor ? 5 : 4;
    auto beam = [&](const Light &l) { return !indoor && l.cone > 0 && fabsf(norm(l.d).y) < .3f; };
    float next_ = 0, nextBeam = 0;  // the strongest of those that get none
    size_t few = 0;
    int beams = 0;
    for (const C &c : o) {
      const bool b = beam(get(c.i));
      if (few < most && (!b || beams < 2)) {
        o[few++] = c;
        beams += b;
        continue;
      }
      if (few >= most && next_ <= 0) next_ = c.k;
      if (b && nextBeam <= 0) nextBeam = c.k;
      if (few >= most) break;
    }
    o.resize(few);
    bool taken[LampShadows::N] = {};
    for (int turn = 0; turn < 3; turn++)  // first those who stand where they stood, then those who have moved a little, then the new ones
      for (const C &c : o) {
        if (std::any_of(S.cast.begin(), S.cast.end(), [&](const LampShadows::Cast &q) { return q.light == c.i; })) continue;
        const Light &l = get(c.i);
        const vec3 d = l.cone > 0 ? norm(l.d) : vec3{0, -1, 0};
        int at = -1;
        float best = 1.2f;
        for (int s = 0; s < LampShadows::N; s++) {
          const auto &q = S.slot[s];
          if (taken[s]) continue;
          if (turn == 2) {
            if (at < 0 || q.age > S.slot[at].age) at = s;
            continue;
          }
          if (!q.used || q.cone != l.cone || dot(q.d, d) < (turn ? .9f : .9999f)) continue;
          const float gone = turn ? len(q.at - l.p) : len(q.p - l.p) * 60;
          if (gone < best) at = s, best = gone;
        }
        if (at < 0) continue;
        taken[at] = true;
        LampShadows::Cast q;
        q.light = c.i;
        q.layer = at;
        q.asked = l.shadow;
        q.fresh = turn > 0;
        q.how = turn == 1 || (turn == 2 && (l.shadow || beam(l))) ? LampShadows::WHOLE : LampShadows::KEPT;
        q.k = l.shadow ? 1 : sat((c.k / std::max(beam(l) ? std::max(next_, nextBeam) : next_, 1e-4f) - 1) / .35f);
        const float half = l.cone > 0 ? std::min(acosf(std::min(l.cone, .999f)) * 1.04f, 1.22f) : 1.24f;
        q.M = mPersp(half * 2, 1, l.shadow ? .42f : l.cone > 0 ? .3f : .16f, l.r) * mLook(l.p, l.p + d, fabsf(d.y) > .95f ? vec3{1, 0, 0} : vec3{0, 1, 0});
        q.p = l.p;
        q.wide = tanf(half);
        auto &sl = S.slot[at];
        sl.at = l.p;
        if (turn == 1 && !indoor && !l.shadow) q.how = LampShadows::OLD;  // unless it is its turn
        if (!turn) q.M = sl.M;  // the walls in the store were drawn with this one. Turning a lamp on the spot moves no shadow
        S.cast.push_back(q);
        if (turn == 2) sl.old = 0, sl.used = true, sl.cone = l.cone;
        if (turn && q.how != LampShadows::OLD) sl.p = l.p, sl.d = d, sl.M = q.M, sl.seen = 0;
      }
    LampShadows::Cast *due = nullptr;
    for (auto &q : S.cast)
      if (q.how == LampShadows::OLD && ++S.slot[q.layer].old && (!due || S.slot[q.layer].old > S.slot[due->layer].old)) due = &q;
    for (auto &q : S.cast) {
      auto &sl = S.slot[q.layer];
      if (&q == due) {
        const Light &l = get(q.light);
        q.how = LampShadows::WHOLE;
        sl.p = l.p, sl.d = norm(l.d), sl.M = q.M, sl.seen = 0, sl.old = 0;
      } else if (q.how == LampShadows::OLD) {
        q.M = sl.M;
        q.fresh = false;
      }
    }
    for (int s = 0; s < LampShadows::N; s++) S.slot[s].age = taken[s] ? 0 : std::min(S.slot[s].age + 1, 9999);
  }
  void lampPlan(vec3 eye) {
    int others = 0;
    for (auto &q : lampSh.cast)  // under all lamps but the strongest every other picture will do for what moves
      if (q.how == LampShadows::KEPT && !q.asked && !q.fresh && others++ && ((pictures + others) & 1) && lampSh.slot[q.layer].seen) q.how = LampShadows::OLD;
    for (auto &q : lampSh.cast) {  // coarser for all but the one that was asked for. Under a lamp that hangs still it does not depend on where the eye is, so that what stands there can stay in the store
      if (q.how == LampShadows::OLD) continue;
      const bool hangs = q.how == LampShadows::KEPT && !q.asked && lampSh.side;
      q.in = pick(Cull(q.M, true).ends(q.M), hangs ? q.p : eye, hangs ? 3 * q.wide / lampSh.side : q.asked ? .003f : .006f, q.asked ? .015f : !indoor || (hangs && len(q.p - eye) > 14) ? .06f : .03f, 1e9f, nullptr, -1, LAMP);  // in the street a point of the map is four centimetres wide on the ground
    }
  }
  // What moves in the light of a lamp: a number that stays the same as long as all of it stands still, and the part of the map it takes up.
  size_t lampStir(const LampShadows::Cast &q, const Cull &cu, int side, int *rect) const {
    float lo[2] = {1, 1}, hi[2] = {-1, -1};
    const float *m = q.M.m;
    const float zoom = 1 / q.wide;
    auto add = [&](vec3 c, float r) {
      const float w = m[3] * c.x + m[7] * c.y + m[11] * c.z + m[15];
      for (int k = 0; k < 2; k++) {
        const float at = m[k] * c.x + m[4 + k] * c.y + m[8 + k] * c.z + m[12 + k], R = r * zoom, a = at - R, b = at + R;
        if (w - r < .05f) {
          lo[k] = -1, hi[k] = 1;
          continue;
        }
        lo[k] = std::min(lo[k], a / (a < 0 ? w - r : w + r));
        hi[k] = std::max(hi[k], b / (b > 0 ? w - r : w + r));
      }
    };
    size_t h = 1469598103934665603ull;
    for (const Batch &b : q.in) {
      h = ((h ^ (size_t)b.m ^ (size_t)b.lod << 4) * 1099511628211ull ^ b.m->made) * 1099511628211ull;
      bool leaves = false;
      for (const Chunk &c : b.m->ch) leaves |= c.fam == FM_CUT;
      if (leaves) h = (h ^ (size_t)pictures) * 1099511628211ull;  // these stir in the wind
      for (int i = b.at; i < b.at + b.n; i++) {
        const InstV &v = iv[(size_t)i];
        uint32_t w[13];
        memcpy(w, v.m, 48);
        memcpy(w + 12, &v.def, 4);
        for (uint32_t x : w) h = (h ^ x) * 1099511628211ull;
        const vec4 &s = sph[(size_t)v.was];
        add({s.x, s.y, s.z}, s.w);
      }
    }
    if (dyn.n)
      for (const Chunk &c : dyn.ch)
        if (!cu.out(c.c, c.h)) h = ((h ^ (c.look && (indoor || c.fam != FM_CUT) ? c.look : (size_t)pictures)) * 1099511628211ull ^ (size_t)c.n[0]) * 1099511628211ull, add(c.c, len(c.h));
    for (int k = 0; k < 2; k++) {
      rect[k] = std::max(0, (int)floorf((lo[k] * .5f + .5f) * side) - 2);
      rect[k + 2] = std::min(side, (int)ceilf((hi[k] * .5f + .5f) * side) + 2);
      if (rect[k + 2] <= rect[k]) rect[0] = rect[1] = rect[2] = rect[3] = 0;
    }
    return h;
  }
  // Most instances are furniture that never moves. Sorts those in the light of a lamp: held are in the store, rest have not moved since the last picture and could be, the others stay in q.in.
  // Returns whether all that is in the store still stands there, in no less detail than wanted now.
  bool lampRest(LampShadows::Cast &q, LampShadows::Slot &s, std::vector<Batch> &held, std::vector<Batch> &rest, std::vector<LampShadows::Stay> &keys) const {
    static std::vector<Batch> top;
    top.clear(), held.clear(), rest.clear(), keys.clear();
    for (auto &k : s.stay) k.there = false;
    auto put = [](std::vector<Batch> &to, const Batch &b, int i) {
      if (!to.empty() && to.back().m == b.m && to.back().lod == b.lod && to.back().at + to.back().n == i) {
        to.back().n++;
        return;
      }
      to.push_back(b);
      to.back().at = i, to.back().n = 1;
    };
    const bool known = !multi && instWas.size() == insts.size();
    for (const Batch &b : q.in) {
      bool still_ = known && b.m->made <= lampMade[(pictures + (b.m->live ? 8 : 31)) & 31];  // not a body that is bent anew every few pictures
      for (const Chunk &c : b.m->ch) still_ &= indoor || c.fam != FM_CUT;  // nor leaves in the wind
      for (int i = b.at; i < b.at + b.n; i++) {
        const InstV &v = iv[(size_t)i];
        const size_t w = (size_t)v.was;
        if (!still_ || v.def > 0 || sph[w].w < .25f || memcmp(&insts[w].x, &instWas[w], sizeof(mat4))) {
          put(top, b, i);
          continue;
        }
        size_t h = ((1469598103934665603ull ^ (size_t)b.m) * 1099511628211ull ^ b.m->made) * 1099511628211ull;
        uint32_t x[12];
        memcpy(x, v.m, 48);
        for (uint32_t k : x) h = (h ^ k) * 1099511628211ull;
        auto at = std::lower_bound(s.stay.begin(), s.stay.end(), h, [](const LampShadows::Stay &a, size_t k) { return a.key < k; });
        const bool in = at != s.stay.end() && at->key == h && b.lod >= at->lod;
        if (in) at->there = true;
        put(in ? held : rest, b, i);
        keys.push_back({h, b.lod, true});
      }
    }
    q.in.swap(top);
    return std::all_of(s.stay.begin(), s.stay.end(), [](const LampShadows::Stay &k) { return k.there; });
  }
  uint32_t lampMade[32] = {};  // the last mesh that was made by each of the last pictures
  // The depth of what stands (walls) or moves in the light of a lamp, things come with whichever is last. Detail that is finer than the points of the map is left out.
  void lampCast(const LampShadows::Cast &q, const Cull &cu, bool walls, bool moving, const std::vector<Batch> &things, float fine = .02f) {
    static std::vector<const GpuMesh *> dy;
    dy.assign(1, &dyn);
    for (int k = 0; k < 2; k++) {
      if (!(k ? moving : walls)) continue;
      see(cu, k ? dy : statics, q.p, k ? 0 : 3 * q.wide / lampSh.side, k ? 0 : fine);
      for (int cut = 0; cut < 2; cut++) {
        Prog &p = cut ? depthCut : depth;
        p.use();
        sceneView(p, q.M);
        p.f("uGust", gTime);
        for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_DEEP, (int)FM_CUT})
          if ((f == FM_CUT) == (cut == 1)) {
            if (f == FM_RICH || f == FM_DEEP) continue;  // together with the first
            const int last = f == FM_BASE ? (int)FM_DEEP : f;
            solidSides(f, false);
            play(f, last);
            if (k == moving) play(things, f, last);
          }
      }
    }
    glDisable(GL_CULL_FACE);
  }
  void lampDraw() {
    LampShadows &S = lampSh;
    lampMade[pictures & 31] = GpuMesh::serial;
    if (!S.side) {
      S.side = software ? 512 : 1024;
      for (int k = 0; k < 2; k++) {
        GLuint &t = k ? S.keep : S.tex, *fb = k ? S.keepFb : S.fb;
        glGenTextures(1, &t);
        tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, t);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, S.side, S.side, LampShadows::N, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        const GLenum f = k ? GL_NEAREST : GL_LINEAR;
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        if (!k) {
          glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
          glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        }
        glGenFramebuffers(LampShadows::N, fb);
        for (int i = 0; i < LampShadows::N; i++) {
          glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
          glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
          glDrawBuffer(GL_NONE);
          glReadBuffer(GL_NONE);
          glClear(GL_DEPTH_BUFFER_BIT);
        }
      }
    }
    if (S.cast.empty()) {
      tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, S.tex);
      return;
    }
    tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, 0);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.4f, 2.f);
    glDisable(GL_DEPTH_CLAMP);
    glViewport(0, 0, S.side, S.side);
    static std::vector<Batch> held, rest;
    static std::vector<LampShadows::Stay> keys;
    bool anew = false;  // the store of one lamp a picture is made anew, the others wait their turn, but only once: a fresh hole in a wall lies in the shadow of what was there
    for (auto &q : S.cast) {
      auto &s = S.slot[q.layer];
      if (q.how == LampShadows::OLD) continue;
      const Cull cu = Cull(q.M, true).ends(q.M);
      if (q.how == LampShadows::WHOLE) {
        glBindFramebuffer(GL_FRAMEBUFFER, S.fb[q.layer]);
        glClear(GL_DEPTH_BUFFER_BIT);
        lampCast(q, cu, true, true, q.in, indoor ? .02f : .06f);
        s.seen = 0;
        continue;
      }
      size_t sum = 1;  // changes when anything does that this lamp shines on
      for (const GpuMesh *m : statics)
        if (m->n && !cu.out(m->c, m->h)) sum = sum * 31 + m->made;
      if (q.fresh || !s.seen) s.stay.clear(), s.calm = 0;
      const bool holds = lampRest(q, s, held, rest, keys);
      s.rested = rest.empty() ? 0 : s.rested + 1;
      const bool store = q.fresh || !s.seen || !holds || (s.seen != sum && (!anew || ++s.late > 1)) || (s.rested > 20 && pictures > s.calm && !anew);
      if (store) {
        if (!holds) s.calm = pictures + (pictures < s.calm + 20 ? 90 : 0);  // things come and go here all the time: only the walls then, for a while
        if (pictures < s.calm) keys.clear();
        for (auto *more : {&held, &rest})
          if (pictures < s.calm) q.in.insert(q.in.end(), more->begin(), more->end()), more->clear();
        held.insert(held.end(), rest.begin(), rest.end());
        std::sort(keys.begin(), keys.end(), [](const LampShadows::Stay &a, const LampShadows::Stay &b) { return a.key < b.key; });
        s.stay = keys;
        s.rested = s.late = 0;
      } else
        q.in.insert(q.in.end(), rest.begin(), rest.end());
      int rect[4], all[4] = {0, 0, S.side, S.side};
      const size_t moved = lampStir(q, cu, S.side, rect);
      if (!store && moved == s.moved) continue;
      if (store) {
        anew |= !q.fresh;
        s.seen = sum;
        glBindFramebuffer(GL_FRAMEBUFFER, S.keepFb[q.layer]);
        glClear(GL_DEPTH_BUFFER_BIT);
        lampCast(q, cu, true, false, held);
      } else {  // only what moved then or moves now
        const bool was = s.rect[2] > s.rect[0], is = rect[2] > rect[0];
        for (int k = 0; k < 4; k++) all[k] = !is ? s.rect[k] : !was ? rect[k] : k < 2 ? std::min(rect[k], s.rect[k]) : std::max(rect[k], s.rect[k]);
      }
      s.moved = moved;
      memcpy(s.rect, rect, sizeof rect);
      glBindFramebuffer(GL_READ_FRAMEBUFFER, S.keepFb[q.layer]);
      glBindFramebuffer(GL_DRAW_FRAMEBUFFER, S.fb[q.layer]);
      if (all[2] > all[0]) glBlitFramebuffer(all[0], all[1], all[2], all[3], all[0], all[1], all[2], all[3], GL_DEPTH_BUFFER_BIT, GL_NEAREST);
      glBindFramebuffer(GL_FRAMEBUFFER, S.fb[q.layer]);
      if (rect[2] > rect[0]) lampCast(q, cu, false, true, q.in);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    tex(TU_LAMPSH, GL_TEXTURE_2D_ARRAY, S.tex);
  }

  // ---- profiling, and the resolution the main loop should use ----------------
  GLuint tq[4] = {};
  int tqAt = 0;
  bool tqOn[4] = {};
  float gpuMs = 0;
  float budget = 13.5f;
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  bool timing = false;
  std::chrono::steady_clock::time_point began;
  float news = 0;       // milliseconds that pace() has not seen yet
  bool listened = false;
  // Reads what the graphics needed some pictures ago. A driver that works on a thread of its own has to catch up before it can answer, so the window asks between
  // two pictures, when it has nothing left to do.
  void listen() {
    listened = true;
    if (!tqOn[tqAt]) return;
    GLint ok = 0;
    glGetQueryObjectiv(tq[tqAt], GL_QUERY_RESULT_AVAILABLE, &ok);
    if (!ok) return;  // a busy GPU must never stall the CPU for a measurement
    GLuint64 ns = 0;
    glGetQueryObjectui64v(tq[tqAt], GL_QUERY_RESULT, &ns);
    news = std::min(ns * 1e-6f, 400.f);
    if (news > .05f) gpuMs = gpuMs == 0 ? news : lerpM(gpuMs, news, .1f);
    tqOn[tqAt] = false;
  }
  void clockStart() {
    const auto t = std::chrono::steady_clock::now();
    const float gap = std::chrono::duration<float, std::milli>(t - began).count();
    began = t;
    timing = false;
    if (!tq[0]) glGenQueries(4, tq);
    if (!listened) listen();
    listened = false;
    const bool full = tqOn[tqAt];
    pace(gap, news);
    news = 0;
    if (full) return;
    glBeginQuery(GL_TIME_ELAPSED, tq[tqAt]);
    timing = true;
  }
  void clockStop() {
    if (!timing) return;
    glEndQuery(GL_TIME_ELAPSED);
    tqOn[tqAt] = true;
    tqAt = (tqAt + 1) & 3;
  }
  bool lite = false;  // PERFORMANCE, and the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of the sun, no reflections of the
                      // screen on dry ground
  enum Quality { ADAPTIVE, NATIVE, PERFORMANCE };
  int quality = ADAPTIVE, applied = -1;
  bool software = false;
  bool sorts = false;  // Apple's own chips leave out hidden pixels by themselves
  // A small treatment room does not need to inherit the last busy street's
  // adaptive rung. Bound work by the output budget, never downscale Native.
  float detailScale(float street,int w,int h) const {
    if(quality==NATIVE)return 1.f;
    if(software)return street;
    float budget=quality==PERFORMANCE?1920.f*1080:2560.f*1440;
    return std::max(street,std::min(1.f,sqrtf(budget/(float(w)*h))));
  }
  void capabilities() {
    const char *gpu = (const char *)glGetString(GL_RENDERER);
    software = gpu && (strstr(gpu, "llvmpipe") || strstr(gpu, "softpipe") || strstr(gpu, "Software Rasterizer") || strstr(gpu, "SWR"));
    sorts = gpu && strstr(gpu, "Apple");
    if (software && quality != NATIVE) SM = 1024;
    fprintf(stderr, "OpenGL %s on %s%s\n", glGetString(GL_VERSION), gpu ? gpu : "unknown renderer", software ? " (software)" : "");
  }
  // The HUD always uses the drawable's native dimensions. Adapt just the
  // 3D picture, with a ceiling on the pixel count for ultrawide displays.
  int fullW = 0, fullH = 0;
  float fit = 1;
  float sceneScale(int w, int h) {
    if (applied != quality) {
      applied = quality;
      measureAnew();
      gpuMs = 0;
      rung = 0;
      patience = 2000;
      sinceUp = 1e9f;
      thrift = 0;
      strain = ease = 0;
      wary = 4000;
      poor = false;
      lite = quality == PERFORMANCE || (software && quality != NATIVE);
    }
    const float pixels = software ? 960 * 540 : quality == PERFORMANCE ? 1280 * 720 : 2560 * 1440;
    fullW = w;
    fullH = h;
    fit = quality == NATIVE ? 1.f : std::min(1.f, sqrtf(pixels / (w * (float)h)));
    scale = quality == NATIVE ? 1.f : software ? .58f : rungAt(rung);
    return scale * fit;
  }
  // Down goes the size when pictures come late and it is the graphics that hold them up, and then at once as far as it takes: a blast is over in a second. The
  // milliseconds alone do not tell. A chip with little to do slows its clock until it seems busy, and each step down would only make it slower still. Up again
  // after a second without trouble if there is room by the numbers, and otherwise after a few, to see: each time that fails it waits twice as long.
  // A screen that makes a late picture wait for its next beat hides who was late: then it is the graphics if they need more than a beat and the processor does not.
  float beat = 1000 / 60.f;  // milliseconds from one picture to the next when all is well
  float own = 0;             // what the processor needed for the last one
  int rung = 0, samples = 0;
  float recent[3] = {}, lag = 0, every = 1000 / 60.f, calm = 0, stuck = 0, patience = 2000, sinceUp = 1e9f;
  void measureAnew() {
    samples = 0;
    calm = stuck = 0;
    for (bool &q : tqOn) q = false;  // what is still on its way was measured at the old size
  }
  static float share(int r) { return .4f + .6f * rungAt(r) * rungAt(r); }  // of the full cost: shadows and the like do not care about the size
  // A smaller picture is of no use when it is the processor that is late: it gets less to do instead. thrift 1: people and cars that are not close are drawn as
  // coarsely as those farther away, 2: also without what lite leaves out. After a while with room to spare the full picture is tried again, each time later.
  int thrift = 0;
  bool poor = false;  // lite for the sake of the graphics
  float mine = 0, strain = 0, ease = 0, eased = 1e9f, wary = 4000;
  float coarse() const { return thrift || quality == PERFORMANCE ? 1.6f : 1.f; }
  bool relieve(float gap) {
    mine += (std::min(own, 100.f) - mine) * .1f;
    eased += gap;
    strain = lag > beat * .3f && mine > beat * .92f ? strain + gap : std::max(0.f, strain - gap * .5f);
    if (strain > 1500 && thrift < 2) {
      if (eased < 10000) wary = std::min(wary * 2, 120000.f);
      thrift++;
      strain = ease = 0;
    } else if (thrift && (ease = mine < beat * .62f ? ease + gap : 0) > wary) {
      thrift--;
      ease = eased = 0;
    } else
      return false;
    lite = poor || thrift > 1;
    measureAnew();
    return true;
  }
  // gap: since the last picture. ms: what the graphics needed for one a little while ago, 0 when there is no news.
  void pace(float gap, float ms) {
    if (dozing || quality != ADAPTIVE || software) {
      samples = 0;
      calm = stuck = lag = 0;
      return;
    }
    gap = clampf(gap, 0, 100);
    every += (gap - every) * .2f;
    lag = clampf(lag * .92f + gap - beat, 0, beat * .6f);
    sinceUp += gap;
    if (ms > .05f) recent[samples++ % 3] = ms;
    const float cost = std::max(std::min(recent[0], recent[1]), std::min(std::max(recent[0], recent[1]), recent[2]));  // the middle one: a hiccup counts for nothing
    if (samples < 3) return;
    if (relieve(gap)) return;
    if (cost > budget && lag > beat * .3f && (cost > std::max(every, gap) * .85f || (cost > beat * .97f && own < beat * (thrift > 1 ? .95f : .8f)))) {
      calm = 0;
      if (rung < RUNGS - 1) {
        int r = rung + 1;
        while (r < RUNGS - 1 && cost * share(r) / share(rung) > budget * .95f) r++;
        if (sinceUp < 4000) patience = std::min(patience * 2, 60000.f);
        rung = r;
        measureAnew();
      } else if (!lite && cost > budget * 1.15f && (stuck += gap) > 1000) {
        lite = poor = true;
        measureAnew();
      }
      return;
    }
    stuck = 0;
    calm += gap;
    if (rung == 0 && !poor) {
      if (sinceUp > 20000) patience = 2000;
      return;
    }
    const float next = poor ? cost * 1.5f : cost * share(rung - 1) / share(rung);
    if (calm < (next < budget * .9f ? 1000 : patience)) return;
    if (poor) {
      poor = false;
      lite = thrift > 1;
    } else
      rung--;
    sinceUp = 0;
    measureAnew();
  }

  void render(const View &v, vec3 focus, GLuint outFb, int outW, int outH) {
    clockStart();
    const Camera cam = camera(v);
    const mat4 &Vm = cam.Vm;
    const vec3 fwd = cam.fwd, upv = cam.upv;
    outputs(outW, outH);
    pictures++;
    // Every picture looks through another part of the pixel. A jump of the camera or the clock starts the smoothing over.
    const float passed = gTime - lastT;
    const bool jump = len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f, 
               fresh = multi || !pastOk || jump || v.shot != shotWas || passed > .2f || len(v.eye - lastEye) > 1.5f + 110 * clampf(passed, 0, .05f) || dot(fwd, was.fwd) < .3f || fabsf(v.fov - fovWas) > .25f * fovWas;
    vec2 jit{0, 0};
    if (!multi) {
      const int turn = pictures % (W < past_[0].w * .8f ? 32 : 16) + 1;
      auto halton = [](int i, int b) {
        float f = 1, r = 0;
        for (; i > 0; i /= b) r += (f /= b) * (i % b);
        return r;
      };
      jit = {(halton(turn, 2) - .5f) / W, (halton(turn, 3) - .5f) / H};
    }
    mat4 P = cam.P;
    P.m[8] -= jit.x * 2;
    P.m[9] -= jit.y * 2;
    const mat4 VP = P * Vm, &still_ = cam.VP;  // still_: without the shift
    const float turn64 = multi ? -1.f : (float)(pictures & 63);
    district=nightLight(v.eye);
    environment();
    lampLights(v.eye);
    airLights(v.eye, fwd);
    gridLights(v.eye);
    lights.clear();
    iv.clear();
    sortInsts();
    if (!multi) recall(fresh);
    // which shadow maps need work: the sun moves in steps of a thirtieth of a degree, the big maps take turns
    static const float R[CASC] = {12.5f, 48, 175, 760}, SNAP[CASC] = {0, 8, 24, 110};
    static const int WAIT[CASC] = {0, 0, 14, 45};
    static const int LATE[CASC] = {0, 3, 30, 60};
    vec3 ls = norm(vec3{sun.x, std::max(sun.y, .055f), sun.z});
    if (len(ls - shSun) > .0005f) shSun = ls;
    const bool lit = sunCol.y > .002f;
    bool redo[CASC] = {};
    int budget = 1;  // one of them in a picture, as long as the others can wait
    for (int c = 0; c < CASC; c++) {
      Casc &k = cs[c];
      float g = SNAP[c];
      vec3 a = v.eye + flat(fwd) * (c == 1 ? 16.f : c == 2 ? 40.f : 0.f);
      if (c) a = {floorf(a.x / g + .5f) * g, c == 1 ? floorf(a.y / 6) * 6 : 0.f, floorf(a.z / g + .5f) * g};
      k.age++;
      if (lit && k.ver != statVer && k.ver != -1 && standsOn(k.M) == k.still) k.ver = statVer;  // something has changed, but somewhere else
      bool moved = len(a - k.at) > .01f, far = len(a - k.at) > R[c] * .4f;
      if (c) {
        redo[c] = lit && (far || ((moved || k.ver != statVer || (c < 3 && k.rest != restVer) || len(k.sun - shSun) > 1e-6f) && k.age > WAIT[c]));
        if (redo[c] && !far && budget <= 0 && k.late++ < LATE[c]) redo[c] = false;
      } else {
        const vec3 o = xform(k.M, focus), go = focus - focusWas;
        redo[c] = lit && (std::max(fabsf(o.x), fabsf(o.y)) > LOOSE || k.ver != statVer || k.rest != restVer || len(k.sun - shSun) > 1e-6f);
        a = focus + go * std::min(R[0] * LOOSE * .85f / std::max(len(go), 1e-3f), 12.f);  // ahead of a player who runs or drives, so that it lasts longer
        focusWas = focus;
      }
      if (redo[c]) {
        k.at = a;
        k.sun = shSun;
        k.ver = statVer;
        k.rest = restVer;
        k.age = k.late = 0;
        k.M = sunView(a, shSun, R[c]);
        k.still = standsOn(k.M);
        budget--;
      }
      fr.sh[c] = k.M;
    }
    const vec3 mid0 = lit ? xform(cs[0].M, focus) : vec3{0, 0, 0};  // where the player stands on cascade 0: that is the middle of the part that is asked
    const bool raining = gEnv.rain > .02f || gEnv.wet > .02f;
    vec3 ra{floorf(v.eye.x / 10) * 10, 0, floorf(v.eye.z / 10) * 10};
    fr.rainM = mOrtho(-45, 45, -45, 45, 1, 460) * mLook(ra + vec3{0, 420, 0}, ra, {0, 0, -1});
    fr.rainP = {fr.envA.x * smooth(.2f, .45f, v.vhs) * .9f, 0, mid0.x * .5f, mid0.y * .5f};
    const float plane = mirrorPlane(v.eye, fwd);
    mat4 M;
    M.m[5] = -1;
    M.m[13] = 2 * plane;
    mat4 RVP = P * Vm * M;
    vec3 rcam{v.eye.x, 2 * plane - v.eye.y, v.eye.z};
    const float px = fineness(v), crude = lite ? 6.f : 3.f;
    auto TX = [this, crude](int c) { return R[c] / SM * crude; };
    const Cull view(still_, true);
    if (wallsStarted) {
      wallsStarted = false;
      gTeam.wait(walls.left);
      ahead.good = walls.px == px;
    } else {
      ahead.good = false;
      choose(view, still_, v.eye);
      hang(0, 1);
    }
    int rc[4];
    static std::vector<Patch> patches;
    static std::vector<Cull> slits;
    const bool mirror = !lite && !indoor && mirrorRect(VP, v.eye, plane, rc, &veil, &patches);
    slits.clear();
    if (mirror && patches.size() > 1)
      for (auto &q : patches) slits.emplace_back(within(RVP, q.r), true);
    Cull inPuddles(mirror ? within(RVP, rc) : RVP, true);
    if (!slits.empty()) inPuddles.some = &slits;
    std::vector<Batch> inMain = pick(view, v.eye, px, 0, 1e9f, &veil, 0), inMirror, inSh[3], inRest[3], inThin[3];
    bool any = false;
    for (auto &q : insts) any |= q.thin > 0;
    if (any)
      for (int k = 0; k < 3; k++) inThin[k] = pick(view, v.eye, px, 0, 1e9f, nullptr, k + 1);
    if (!multi) {  // only the main view asks where things were
      wv.resize(iv.size());
      for (size_t i = 0; i < iv.size(); i++) {
        const float *x = instWas[(size_t)iv[i].was].m;
        for (int r = 0; r < 3; r++)
          for (int k = 0; k < 4; k++) wv[i].m[r * 4 + k] = x[k * 4 + r];
      }
    }
    const float rpx = px * 5;  // the mirrored scene is half as large and never quite still
    if (mirror) inMirror = pick(inPuddles, rcam, rpx, 0, 130);
    const bool skipFar = lit && !redo[2] && (farTurn = !farTurn);
    Print fresh_[3];  // what will be drawn into the maps of the sun this time
    Shade shades[3];
    if (lit)
      for (int c = 0; c < (skipFar ? 2 : 3); c++) {
        Shade &sh = shades[c] = {&view, mirror ? &inPuddles : nullptr, cs[c].sun, c == 2 ? &fr.sh[1] : nullptr, &fr.sh[c], &fresh_[c]};  // the second map holds all: the beams in the air start with that one
        inSh[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c), 1e9f, nullptr, -1, SUN0 << c, &sh);
      }
    if (standing && (redo[0] || redo[1] || redo[2])) {
      auto swap = [&] {  // the queue of what moves makes room for that of what stands, and comes back
        static std::vector<Inst> q;
        static std::vector<vec4> s;
        static std::vector<float> b[4];
        static std::vector<uint8_t> e;
        insts.swap(q), sph.swap(s), ballX.swap(b[0]), ballY.swap(b[1]), ballZ.swap(b[2]), ballR.swap(b[3]), seen_.swap(e);
      };
      swap();
      insts.clear();
      std::vector<Cull> maps;
      for (int c = 0; c < 3; c++)
        if (redo[c]) maps.emplace_back(fr.sh[c], false);
      standing(v.eye, maps.data(), (int)maps.size());
      sortInsts();
      for (int c = 0; c < 3; c++)
        if (redo[c]) inRest[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c), 1e9f, nullptr, -1, SUN0 << c);
      swap();
    }
    lampPlan(v.eye);
    probePlan(v.eye);
    glBindBuffer(GL_ARRAY_BUFFER, ivb);
    if (!iv.empty()) glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(InstV), iv.data(), GL_STREAM_DRAW);
    if (!multi && !iv.empty()) {  // a row for every instance, though only those of the main view are read
      if (!wvb) glGenBuffers(1, &wvb);
      glBindBuffer(GL_ARRAY_BUFFER, wvb);
      glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(WasV), nullptr, GL_STREAM_DRAW);
      if (!wv.empty()) glBufferSubData(GL_ARRAY_BUFFER, 0, wv.size() * sizeof(WasV), wv.data());
    }
    orders.clear();
    laid.clear();
    sent = 0;
    tex(TU_DEF, GL_TEXTURE_2D, defTex);
    if (defN) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LN + 1, defN, GL_RGBA, GL_FLOAT, defs.data());
    defN = 0;
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof fr, &fr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
    tex(TU_NOISE, GL_TEXTURE_2D, noise);
    tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, atlas);
    tex(TU_WEAR, GL_TEXTURE_2D, wear);
    tex(TU_WAVE, GL_TEXTURE_2D, wave);
    tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, leaf);
    tex(TU_WORDS, GL_TEXTURE_2D, words);
    tex(TU_LDAT, GL_TEXTURE_2D, lDat);
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    tex(TU_REFL, GL_TEXTURE_2D, noise);
    tex(TU_GRAIN, GL_TEXTURE_2D_ARRAY, grain);
    tex(TU_ENAMEL, GL_TEXTURE_2D, enamel);
    tex(TU_ENV, GL_TEXTURE_CUBE_MAP, probe.env);
    tex(TU_IRR, GL_TEXTURE_CUBE_MAP, probe.irr);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.6f, 2.f);
    glEnable(GL_DEPTH_CLAMP);
    glViewport(0, 0, SM, SM);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
    for (int c = 0; c < CASC; c++)
      if (redo[c]) {
        glBindFramebuffer(GL_FRAMEBUFFER, c < 3 ? keepFb[c] : smFb[c]);
        glClear(GL_DEPTH_BUFFER_BIT);
        if (!c) findLeaves(fr.sh[c]);
        cast(fr.sh[c], Cast(c ? SOLID | LEAVES : SOLID), c < 3 ? &inRest[c] : nullptr, TX(c));
      }
    settle(fresh);  // as late as possible: the helpers may still be at it
    if (lit)
      for (int c = 0; c < (skipFar ? 2 : 3); c++) {  // what moves more than fifty metres away may do so every other picture
        const mat4 &M_ = fr.sh[c];
        glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
        again(c, printed[c], redo[c]);
        if (!c) fresh_[c].add(leaves.print);
        cast(M_, MOVING, &inSh[c], 0, &shades[c]);
        printed[c] = fresh_[c];
      }
    size_t roofs = 1;  // another number when what stands under this patch of sky changes
    if (raining) {
      const Cull patch(fr.rainM, false);
      for (const GpuMesh *m : statics)
        if (m->n && !patch.out(m->c, m->h)) roofs = roofs * 31 + m->made;
    }
    if (raining && (len(ra - roofAt) > .1f || roofVer != roofs)) {
      roofAt = ra;
      roofVer = roofs;
      glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
      glViewport(0, 0, 512, 512);
      glClear(GL_DEPTH_BUFFER_BIT);
      cast(fr.rainM, true, nullptr, .6f);
    }  // what shelters the ground from the rain
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_DEPTH_CLAMP);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, smTex);
    tex(TU_E, GL_TEXTURE_2D, roofTex);
    lampDraw();
    probeDraw();

    gTeam.wait(partsLeft);
    if (!parts.empty()) {
      glBindBuffer(GL_ARRAY_BUFFER, partVb);
      glBufferData(GL_ARRAY_BUFFER, parts.size() * sizeof(PartV), parts.data(), GL_STREAM_DRAW);
    }
    auto drawParts = [&](const mat4 &vp, vec3 cam, float w, float h) {
      if (parts.empty()) return;
      common(part, cam, w, h);
      part.m("uVP", vp);
      part.f("uSoft", cam.y == v.eye.y ? 1.f : 0.f);
      glBindVertexArray(partVao);
      glDrawArrays(GL_TRIANGLES, 0, (GLsizei)parts.size());
    };
    auto drawSky = [&](const mat4 &vp, vec3 cam, float w, float h) {
      common(sky, cam, w, h);
      sky.m("uIVP", mInv(vp));
      glBindVertexArray(emptyVao);
      glDepthMask(GL_FALSE);
      glDrawArrays(GL_TRIANGLES, 0, 3);
      glDepthMask(GL_TRUE);
    };
    const mat4 VPw = fresh ? still_ : was.VP;
    auto motion = [&](Prog &p) {
      p.m("uVPw", VPw);
      p.f("uGustW", fresh ? gTime : lastT);
      p.v3("uJit", {jit.x, jit.y, multi ? 0.f : turn64 + 1});
    };
    auto opaque = [&](Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b) {
      static const int fam[] = {FM_BASE, FM_WALL, FM_RICH, FM_DEEP, FM_GROUND, FM_CUT};
      for (int f : fam) {
        if (f == FM_CUT) {
          glEnable(GL_BLEND);
          glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO);
          if (pr == scene && multi) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        }
        Prog &p = pr[f];
        common(p, cam, w, h);
        sceneView(p, vp, &P);
        p.f("uPlane", mirror ? plane : -10000.f);
        p.f("uGust", gTime);
        if (pr == scene) motion(p);
        if (pr == scene && f == FM_BASE) reflection.bind(p);
        solidSides(f, pr == low);
        play(f);
        play(b, f);
      }
      glDisable(GL_CULL_FACE);
      glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      glDisable(GL_BLEND);
    };
    static std::vector<const GpuMesh *> all;
    solids(all);
    all.push_back(&dyn);
    vec3 carEye=v.eye;
    const bool shiny=!lite && !lowLighting() && !indoor && !statics.empty();
    if(shiny && !carInView(v.eye,fwd,carEye)) carEye=v.eye+fwd*.6f;

    if (shiny && reflection.rests(carEye, glow)) {
    } else if (shiny && reflection.start(carEye)) {
      const mat4 cv = reflection.view();
      see(Cull(cv, true), statics, carEye, .009f, .16f, 280);
      const float size = (float)CarReflection::side;
      for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND}) {
        Prog &p = low[f];
        common(p, carEye, size, size);
        sceneView(p, cv);
        p.f("uPlane", -18000);
        p.f("uGust", gTime);
        solidSides(f, false);
        play(f);
      }
      glDisable(GL_CULL_FACE);
      drawSky(cv, carEye, size, size);
      reflection.finish();
    } else {
      reflection.reset();
    }
    if (mirror) {  // mirrored scene for the puddles; only the part of the screen that shows them is worth drawing
      full(refl);
      glEnable(GL_SCISSOR_TEST);
      glScissor(rc[0], rc[1], rc[2], rc[3]);
      glClearColor(0, 0, 0, 0);
      glClearDepth(0);  // nothing is as near as that: only where there is water may anything be drawn
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      glClearDepth(1);
      for (auto &q : patches) {
        glScissor(q.r[0], q.r[1], q.r[2], q.r[3]);
        glClear(GL_DEPTH_BUFFER_BIT);
      }
      glScissor(rc[0], rc[1], rc[2], rc[3]);
      glEnable(GL_CLIP_DISTANCE0);
      see(inPuddles, all, rcam, rpx, 0, 260);
      float w = (float)refl.w, h = (float)refl.h;
      opaque(low, RVP, rcam, w, h, inMirror);
      glDisable(GL_CLIP_DISTANCE0);
      drawSky(RVP, rcam, w, h);
      glEnable(GL_BLEND);
      glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      glDepthMask(GL_FALSE);
      drawParts(RVP, rcam, w, h);
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
      glDisable(GL_SCISSOR_TEST);
      tex(TU_REFL, GL_TEXTURE_2D, refl.tex);
    }
    // main view
    const float fw = (float)W, fh = (float)H;
    const GLuint into = multi ? msFb : gb.fb;
    glBindFramebuffer(GL_FRAMEBUFFER, into);
    glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 0);
    glClear(GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    auto tri = [] { glDrawArrays(GL_TRIANGLES, 0, 3); };
    auto sheets = [&](bool on) {  // whether motion and the sheet of normals are written along with the colour
      if (!multi)
        for (int k = 1; k < 3; k++) glColorMaski(k, on, on, on, on);
    };
    if (!multi) {
      static const float none[] = {9, 9, 9, 9};
      glClearBufferfv(GL_COLOR, 1, none);
      if (any || !fades.empty()) {
        for (int k = 0; k < 3; k++) glColorMaski(k, 0, 0, 0, 0);
        glDisable(GL_DEPTH_TEST);
        glEnable(GL_STENCIL_TEST);
        glStencilFunc(GL_ALWAYS, 255, 255);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);
        glBindVertexArray(emptyVao);
        stipple.use();
        stipple.f("uFrame", turn64);
        for (int bit = 0; bit < 3; bit++) {
          glStencilMask(1u << bit);
          stipple.i("uBit", bit);
          tri();
        }
        glStencilMask(255);
        glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);
        glDisable(GL_STENCIL_TEST);
        glEnable(GL_DEPTH_TEST);
        for (int k = 0; k < 3; k++) glColorMaski(k, 1, 1, 1, 1);
      }
    }
    // Draws with a share of the pixels, in eighths: those below it, or with rest the others.
    auto partly = [&](int share, bool rest, const std::function<void()> &draw) {
      if (rest ? share >= 8 : share <= 0) return;
      if (multi) {
        static const GLbitfield some[] = {0, 1, 9, 11, 15};
        const GLbitfield b = some[share / 2];
        glEnable(GL_SAMPLE_MASK);
        glSampleMaski(0, rest ? 15 & ~b : b);
        draw();
        glDisable(GL_SAMPLE_MASK);
        return;
      }
      glEnable(GL_STENCIL_TEST);
      glStencilFunc(share <= 0 || share >= 8 ? GL_ALWAYS : rest ? GL_LEQUAL : GL_GREATER, share, 7);
      draw();
      glDisable(GL_STENCIL_TEST);
    };
    glEnable(GL_MULTISAMPLE);
    seeMain(view, all, v.eye, px, false);
    if (!sorts) lay(VP, P, v.eye, multi ? 0.f : turn64 + 1, inMain);
    opaque(scene, VP, v.eye, fw, fh, inMain);
    for (auto &q : fades)
      partly((int)(q.k * 4 + .5f) * 2, q.rest, [&] {
        see(view, {q.m}, v.eye, px, 0, 1e9f, &veil);
        opaque(scene, VP, v.eye, fw, fh, {});
      });
    auto thinly = [&](const std::function<void(const std::vector<Batch> &)> &draw) {
      if (any)
        for (int k = 0; k < 3; k++)
          if (!inThin[k].empty()) partly(6 - 2 * k, false, [&] { draw(inThin[k]); });
    };
    thinly([&](const std::vector<Batch> &b) {
      see(view, {}, v.eye, px);
      opaque(scene, VP, v.eye, fw, fh, b);
    });
    sheets(false);
    drawSky(VP, v.eye, fw, fh);
    // The depth is complete. Everything that follows may read it: smoke that meets a wall, reflections, occlusion.
    if (multi) {
      glBindFramebuffer(GL_READ_FRAMEBUFFER, msFb);
      glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gb.fb);
      glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    }
    glDisable(GL_DEPTH_TEST);
    full(zT);
    linz.use();
    tex(TU_C, GL_TEXTURE_2D, gb.depth);
    linz.m("uP", P);
    tri();
    tex(TU_B, GL_TEXTURE_2D, zT.tex);
    glBindFramebuffer(GL_FRAMEBUFFER, into);
    glViewport(0, 0, W, H);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    seeMain(view, glassy, v.eye, px, true);
    common(scene[FM_PANE], v.eye, fw, fh);
    sceneView(scene[FM_PANE], VP, &P);
    motion(scene[FM_PANE]);
    reflection.bind(scene[FM_PANE]);
    play(FM_PANE);
    play(inMain, FM_PANE);
    thinly([&](const std::vector<Batch> &b) { play(b, FM_PANE); });
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    if (!multi) {
      glColorMaski(2, 0, 0, 0, 1);
      glBlendFunci(2, GL_ONE, GL_ONE);
    }
    drawParts(VP, v.eye, fw, fh);
    if (gEnv.rain > .02f && !indoor) {
      common(rainP, v.eye, fw, fh);
      rainP.m("uVP", VP);
      glBindVertexArray(emptyVao);
      glDrawArrays(GL_TRIANGLES, 0, 6 * 14000);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    sheets(true);
    if (multi) {
      glBindFramebuffer(GL_READ_FRAMEBUFFER, msFb);
      glBindFramebuffer(GL_DRAW_FRAMEBUFFER, gb.fb);
      glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    }
    if (extra) {  // by itself, since it reads the depth and blends with two colours of its own
      glDisable(GL_DEPTH_TEST);
      if (multi) {
        full(hdr);
      } else {
        if (!overFb) glGenFramebuffers(1, &overFb);
        glBindFramebuffer(GL_FRAMEBUFFER, overFb);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, hdr.tex, 0);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gb.sheet, 0);
        glViewport(0, 0, W, H);
      }
      tex(TU_C, GL_TEXTURE_2D, gb.depth);
      extra(VP, v);
    }
    // post
    vec3 sp = v.eye + sun * 100.f;
    const float *m = still_.m;
    float cw = m[3] * sp.x + m[7] * sp.y + m[11] * sp.z + m[15];
    vec3 c = xform(still_, sp);
    vec3 ss{0, 0, 0};
    if (cw > 0 && sunCol.x > .3f) ss = {c.x / cw * .5f + .5f, c.y / cw * .5f + .5f, sat(dot(fwd, sun) * 2.f - .4f) * sat(sunCol.x)};
    glDisable(GL_DEPTH_TEST);
    glBindVertexArray(emptyVao);
    tex(TU_DEF, GL_TEXTURE_2D, gb.sheet);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    const bool river = !indoor && (v.eye.x < -150 || v.eye.x > 1500 || v.eye.y > 25);
    const float th = tanf(v.fov * .5f);
    const vec3 rt = norm(cross(fwd, upv)), rgt = rt * (th * W / H), top = cross(rt, fwd) * th, ahead = fwd - rgt * (jit.x * 2) - top * (jit.y * 2);
    auto rays = [&](Prog &p) {
      p.v3("uFwd", ahead);
      p.v3("uRight", rgt);
      p.v3("uUp", top);
      p.f("uFrame", turn64);
    };
    // Wet streets, open water, polished floors and steel mirror what is on the screen. On a dry day the sky outshines it. Below ground always: the probe alone makes
    // dark gloss close to a wall look pale.
    const bool shine = indoor || (!lowLighting() && (raining || !lite));
    if (shine) {
      full(halfT);
      halve.use();
      tri();
      tex(TU_E, GL_TEXTURE_2D, halfT.tex);
      glGenerateMipmap(GL_TEXTURE_2D);
      full(ssrT);
      common(ssr, v.eye, (float)ssrT.w, (float)ssrT.h);
      reflection.bind(ssr);
      tex(TU_D, GL_TEXTURE_CUBE_MAP, reflection.cube);
      ssr.m("uVP", VP);
      rays(ssr);
      tri();
      full(ssrB);
      common(mellow, v.eye, (float)ssrB.w, (float)ssrB.h);
      mellow.f("uFrame", turn64);
      tex(TU_D, GL_TEXTURE_2D, ssrT.tex);
      tri();
    }
    const float shaft = !lite && !indoor && sunCol.y > .25f ? .00067f : 0.f;
    const bool hazy = !lite || (indoor && !air_.empty());
    if (hazy) {
      full(airT);
      common(air, v.eye, (float)airT.w, (float)airT.h);
      tex(TU_A,GL_TEXTURE_2D,hdr.tex);
      air.f("uBounce",lite||multi||lowLighting() ? 0.f:quality==ADAPTIVE?.66f:1.f);
      rays(air);
      pavement.send(air,!indoor);
      if (!air_.empty()) glUniform4fv(air.u("uL"), (GLsizei)air_.size(), &air_[0].x);
      air.i("uN", (int)air_.size() / 3);
      air.f("uDens", indoor ? .0085f : (.009f + .012f*fr.envA.z + .028f*sat(gEnv.fog))*(.87f+.18f*district.depth));
      air.f("uDust", indoor ? .78f : .45f);
      air.f("uShaft", shaft);
      tri();
    }
    full(aoT);
    common(ao, v.eye, (float)aoT.w, (float)aoT.h);
    ao.m("uP", P);
    ao.m("uVP", VP);
    ao.f("uTouch", lite || multi || lowLighting() ? 0.f : quality==ADAPTIVE?.67f:1.f);
    rays(ao);
    tri();
    full(aoB);
    common(blur, v.eye, (float)aoT.w, (float)aoT.h);
    tex(TU_A, GL_TEXTURE_2D, aoT.tex);
    blur.v3("uSunS", ss);
    tri();
    full(compT);
    common(comp, v.eye, fw, fh);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    tex(TU_D, GL_TEXTURE_2D, ssrB.tex);
    tex(TU_E, GL_TEXTURE_2D, aoB.tex);
    tex(TU_REFL, GL_TEXTURE_2D, airT.tex);
    comp.v3("uOn", {shine ? 1.f : 0.f, hazy ? 1.f : 0.f, multi ? 0.f : 1.f});
    comp.f("uFrame", turn64);
    tri();
    tex(TU_A, GL_TEXTURE_2D, compT.tex);
    GLuint shown = compT.tex;
    float shut = 0;  // how long the shutter is open, for the last pass to blur what moves
    if (!multi) {
      // From this picture's screen to the last one's, by way of the eye, so that no large coordinate takes part.
      mat4 turnNow = cam.Vm, turnWas = fresh ? cam.Vm : was.Vm, back;
      for (mat4 *q : {&turnNow, &turnWas}) q->m[12] = q->m[13] = q->m[14] = 0;
      for (int a = 0; a < 3; a++)
        for (int b = 0; b < 3; b++) back.m[a * 4 + b] = turnNow.m[b * 4 + a];
      const mat4 re = (fresh ? cam.P : was.P) * turnWas * mTrans(fresh ? vec3{0, 0, 0} : v.eye - lastEye) * back * mInv(cam.P);
      Target &now = past_[pastAt ^= 1], &then = past_[pastAt ^ 1];
      auto moved = [&](Prog &p, Target &t) {
        common(p, v.eye, (float)t.w, (float)t.h);
        p.m("uRe", re);
        p.v3("uJit", {jit.x, jit.y, 1});
        p.v2("uLin", P.m[10], P.m[14]);
        p.f("uShut", shut);
        p.f("uHand", indoor ? 1.f : v.streetEyes ? .80f : 0.f);
        p.f("uFrame", turn64);
        p.v2("uOut", (float)now.w, (float)now.h);
      };
      tex(TU_WORDS, GL_TEXTURE_2D, gb.tex);
      tex(TU_WEAR, GL_TEXTURE_2D, then.tex);
      full(now);
      moved(taa, now);
      taa.f("uFresh", fresh ? 1.f : 0.f);
      taa.f("uClearLens", v.clearLens ? 1.f : 0.f);
      tri();
      shown = now.tex;
      pastOk = true;
      if (!v.clearLens && !lite && streaks && !fresh && passed > .001f && passed < .07f) {
        full(tileT);
        moved(tile, tileT);
        tri();
        full(reachT);
        reach.use();
        tex(TU_A, GL_TEXTURE_2D, tileT.tex);
        tri();
        tex(TU_A, GL_TEXTURE_2D, now.tex);
        tex(TU_REFL, GL_TEXTURE_2D, reachT.tex);
        shut = std::min(.46f, (v.streetEyes ? .15f : .235f) / 60 / passed);  // short shutter for moving figures and street signs
        if (v.dof > .01f || v.vhs > .01f || outW > now.w || outH > now.h) {  // the last pass has other things to do with it, or more pixels than there are
          full(blurT);
          moved(smear, blurT);
          tri();
          shown = blurT.tex;
          shut = 0;
        }
      }
      moved(post, now);
    }
    full(eyeT);
    common(meter, v.eye, 1, 1);
    tex(TU_A, GL_TEXTURE_2D, compT.tex);
    meter.f("uSqz", multi ? 0.f : 1.f);
    meter.f("uRate", jump ? 1.f : 1 - expf(-(indoor ? 1.65f : 1.10f) * clampf(passed, 0, .1f)));
    meter.v2("uLim", indoor ? -.85f : -.46f, indoor ? .05f : .48f + .12f * fr.envA.x);  // below ground the dark stays dark
    if (!jump) glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
    tri();
    glDisable(GL_BLEND);
    tex(TU_METER, GL_TEXTURE_2D, eyeT.tex);
    was = cam;
    fovWas = v.fov;
    shotWas = v.shot;
    lastEye = v.eye;
    lastHour = gEnv.hour;
    lastT = gTime;
    down.use();
    down.v2("uRes", 1, 1);
    for (int i = 0; i < BL && film; i++) {
      full(bloom[i]);
      tex(TU_A, GL_TEXTURE_2D, i ? bloom[i - 1].tex : shown);
      down.f("uFirst", i ? 0 : 1);
      tri();
    }
    up.use();
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    if (film) {
      up.f("uGlare", lite ? 0.f : 1.f);
      full(bloom[0]);
      tex(TU_A, GL_TEXTURE_2D, bloom[1].tex);
      tex(TU_D, GL_TEXTURE_2D, bloom[2].tex);
      tex(TU_DEF, GL_TEXTURE_2D, bloom[3].tex);
      tex(TU_WEAR, GL_TEXTURE_2D, bloom[4].tex);
      tri();
    }
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, outFb);
    glViewport(0, 0, outW, outH);
    glBindVertexArray(emptyVao);
    common(post, v.eye, (float)outW, (float)outH);
    post.f("uShut", shut);
    tex(TU_A, GL_TEXTURE_2D, shown);
    tex(TU_D, GL_TEXTURE_2D, bloom[0].tex);
    post.v3("uSunS", ss);
    post.v3("uJit", {jit.x, jit.y, 0});
    post.f("uVhs", v.vhs);
    post.f("uDof", v.dof);
    post.f("uFocus", v.focus);
    post.f("uFade", v.fade);
    post.f("uSat", v.sat);
    post.f("uHeadroom", headroom);
    post.f("uNear", nearZ);
    post.f("uFar", farZ);
    post.f("uSharp", multi ? 0.f : lite ? .67f : .71f);
    static const float tone = getenv("GRIDLOCK_TONE") ? (float)atof(getenv("GRIDLOCK_TONE")) : 1.f;
    post.f("uTone", tone);
    post.f("uClearLens", v.clearLens ? 1.f : 0.f);
    post.f("uFilm", film ? (v.clearLens ? .58f : 1.f) : 0.f);
    tri();
    clockStop();
  }
  vec3 roofAt{1e9f, 0, 0};
  size_t roofVer = 0;
  Camera was;  // of the last picture
  float fovWas = 1;
  int shotWas = 0;
};
static Renderer R;

// Display-referred Rec.709, with extra range above the white of the menu.
// Both presentation APIs take their first row at the top. Only the Linux
// swapchain needs PQ and a change of primaries. Windows composes linear scRGB.
static const char *FS_DISPLAY = R"GLSL(
out vec4 o; uniform sampler2D uTex; uniform int uMode; uniform float uWhite,uPeak;
vec3 pq(vec3 nits){
  const float m1=2610./16384.,m2=2523./32.,c1=3424./4096.,c2=2413./128.,c3=2392./128.;
  vec3 p=pow(nits*.0001,vec3(m1));
  return pow((c1+c2*p)/(1.+c3*p),vec3(m2));
}
void main(){
  ivec2 at=ivec2(gl_FragCoord.xy);
  if(uMode!=0) at.y=textureSize(uTex,0).y-1-at.y;
  vec3 c=texelFetch(uTex,at,0).rgb;
  c=mix(c,vec3(0.),isnan(c));
  c=mix(c,vec3(0.),isinf(c));
  if(uMode==0){ o=vec4(clamp(c,0.,1.),1.); return; }
  vec3 nits=min(pow(max(c,vec3(0.)),vec3(2.2))*uWhite,vec3(uPeak));
  if(uMode==1){ o=vec4(nits/80.,1.); return; }
  const mat3 to2020=mat3(.62740390,.06909729,.01639144,
                         .32928304,.91954040,.08801331,
                         .04331306,.01136231,.89559525);
  o=vec4(pq(to2020*nits),1.);
}
)GLSL";

struct DisplayMap {
  Target canvas;
  Prog finish;
  bool prepare(int w, int h) {
    if (w <= 0 || h <= 0) return false;
    if (canvas.fb && w == canvas.w && h == canvas.h) return true;
    if (!finish.id) finish = makeProg("HDR output", VS_FULL, FS_DISPLAY, "", false, false, true);
    if (!finish.id) return false;
    Renderer::freeTarget(canvas);
    canvas = Renderer::makeTarget(w, h, GL_RGBA16F, false);
    const bool ready = canvas.fb && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    if (!ready) Renderer::freeTarget(canvas);
    return ready;
  }
  void output(GLuint fb, int mode, float white, float peak) {
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(0, 0, canvas.w, canvas.h);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_FRAMEBUFFER_SRGB);
    glBindVertexArray(R.emptyVao);
    finish.use();
    finish.i("uMode", mode);
    finish.f("uWhite", white);
    finish.f("uPeak", peak);
    Renderer::tex(TU_A, GL_TEXTURE_2D, canvas.tex);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
  }
  void close() {
    Renderer::freeTarget(canvas);
    if (finish.id) glDeleteProgram(finish.id);
    finish = Prog();
  }
};

