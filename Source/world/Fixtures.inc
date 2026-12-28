  // ---- fixtures of the wider city, built at the origin with y = 0 on the sidewalk ----
  void signPost() {
    MB m = mb();
    m.st = S(0x5a625e, M_METAL, .55f, 0, .4f);
    m.box({0, 1.3f, 0}, {.022f, 1.3f, .03f}, 4);
    for (float s : {-1.f, 1.f}) {
      decal(m, {.026f * s, 1.95f, .155f * s}, {0, 0, -.31f * s}, {0, .45f, 0}, tNoPark);
    }
    solid(SOL_CYL, {0, 0, 0}, {.05f, 0, .05f}, 0, 0, 2.6f, 2.6f, SF_METAL, true);
  }
  // Three metres of sidewalk shed. The wall is at x = 0, the road beyond x = 4.
  void shedBay() {
    MB m = mb();
    Finish pipe = S(0x9aa0a0, M_METAL, .5f, 0, .7f);
    m.st = pipe;
    for (float x : {.35f, 3.6f})
      for (float z : {-1.5f, 1.5f}) {
        m.cyl({x, 0, z}, {x, 2.95f, z}, .045f, .045f, 7, false);
        m.box({x, .03f, z}, {.12f, .03f, .12f}, 4);
        solid(SOL_CYL, {x, 0, z}, {.07f, 0, .07f}, 0, 0, 2.95f, 2.95f, SF_METAL, true);
      }
    m.cyl({3.6f, 1.9f, -1.5f}, {3.6f, 2.9f, 1.5f}, .022f, .022f, 5, false);
    m.cyl({3.6f, 2.9f, -1.5f}, {3.6f, 1.9f, 1.5f}, .022f, .022f, 5, false);
    for (float x : {.35f, 2.f, 3.6f}) m.box({x, 2.92f, 0}, {.05f, .07f, 1.5f}, 48);
    m.st = S(0x6a4c2e, M_WOOD, .9f);
    m.bbox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, 48);
    solidBox({.1f, 3.0f, -1.5f}, {3.85f, 3.14f, 1.5f}, SF_WOOD);
    m.st = S(0x2f5a8a, M_PLY, .8f);
    m.bbox({3.8f, 3.14f, -1.5f}, {3.86f, 4.15f, 1.5f}, 4 | 48);
    decal(m, {3.87f, 3.3f, 1.35f}, {0, 0, -2.7f}, {0, .64f, 0}, tShed);
    m.st = S(0xffe2b0, M_GLOW, .5f, .4f);
    m.box({2, 2.82f, 0}, {.05f, .03f, .3f});
  }
  void newsstand() {  // kiosk facing +x with a wall of magazines under a raised shutter
    MB m = mb();
    m.st = S(0x24453a, M_METAL, .5f, 0, .2f);
    m.bbox({-.95f, 0, -1.9f}, {-.85f, 2.5f, 1.9f});
    for (float z : {-1.9f, 1.8f}) m.bbox({-.95f, 0, z}, {.75f, 2.5f, z + .1f});
    m.bbox({-1.05f, 2.5f, -2.0f}, {1.0f, 2.62f, 2.0f});
    m.st = S(0x1c342c, M_METAL, .5f);
    m.quad({.75f, 2.4f, 1.9f}, {.75f, 2.4f, -1.9f}, {1.65f, 2.75f, -1.9f}, {1.65f, 2.75f, 1.9f});
    m.st = S(0x5a4a38, M_WOOD, .8f);
    m.bbox({-.85f, 0, -1.8f}, {.6f, .85f, 1.8f}, 4);
    decal(m, {-.6f, .87f, 1.78f}, {0, 0, -3.56f}, {0, 1.6f, 0}, tMags, .045f);
    m.st = S(0x2a221c, M_WOOD, .8f);
    for (int j = 0; j < 5; j++) m.bbox({-.6f, .87f + j * .32f, -1.8f}, {-.56f, .89f + j * .32f, 1.8f}, 48);
    m.st = S(0x3a2a20, M_CLOTH, .9f);
    m.box({-.35f, 1.35f, .1f}, {.14f, .32f, .24f}, 4);
    m.st = S(0x8a5a40, M_SKIN, .7f);
    m.ball({-.33f, 1.84f, .1f}, {.115f, .14f, .105f}, 10, 8);
    m.st = S(0x1c2430, M_CLOTH, .9f);
    m.ball({-.35f, 1.92f, .1f}, {.125f, .085f, .115f}, 10, 6);
    Rng r(5);
    for (int i = 0; i < 6; i++) {
      float z = 1.5f - i * .6f;
      m.st = S(0xd8d4c8, M_PLAIN, .9f);
      m.bbox({.15f, .85f, z - .4f}, {.5f, .85f + r.r(.06f, .2f), z}, 4);
    }
    for (int i = 0; i < 2; i++) {
      vec4 u = tMags;
      float t = (u.w - u.y) * .2f;
      u.y += t * (2 + i);
      u.w = u.y + t;
      decal(m, {.612f, .12f + i * .36f, 1.7f}, {0, 0, -3.4f}, {0, .33f, 0}, u);
    }
    decal(m, {1.655f, 2.66f, 1.6f}, {0, 0, -3.2f}, {0, .3f, 0}, tNewsTop, .1f);
    for (float s : {-1.f, 1.f}) decal(m, {s > 0 ? -.8f : .6f, .4f, 1.905f * s}, {1.4f * s, 0, 0}, {0, 1.9f, 0}, tBus, .1f);
    m.st = S(0xffe2b0, M_GLOW, .5f, .3f);
    m.box({.3f, 2.46f, 0}, {.05f, .02f, 1.2f});
    solidBox({-.95f, 0, -1.9f}, {.65f, 2.6f, 1.9f}, SF_METAL);
  }
  // Drift's customer side is -z. The shell doubles as a rain shelter.
  // Leave the rear open so the barista can actually step away in a panic.
  void foodCart() {
    MB m=mb();
    const auto steel=S(0x768d9d,M_METAL,.22f,0,.81f),tin=S(0xcfd4d8,M_METAL,.26f,0,.72f),
               shell=S(0x193449,M_METAL,.30f,0,.62f),dark=S(0x141923,M_METAL,.37f,0,.45f),
               mint=S(0x62ffdf,M_GLOW,.31f,.70f),cream=S(0xffe6c6,M_GLOW,.40f,.54f);
    m.st=dark;
    m.roundBox({0,.69f,0},{1.223f,.349f,.593f},.097f);
    m.st=shell;
    m.roundBox({0,.693f,0},{1.23f,.314f,.622f},.086f);
    m.st=steel;
    m.roundBox({0,1.05f,0},{1.30f,.051f,.708f},.041f);
    for(float a:{-1.f,1.f}){
      for(float b:{-1.f,1.f}){
        m.st=S(0x171b21,M_RUBBER,.85f);
        m.cyl({a*.861f,.244f,b*.55f},{a*.861f,.244f,b*.648f},.244f,.244f,20);
        cartWheel(m,{a*.861f,.244f,b*.648f},b);
      }
      decal(m,{-a*.989f,.472f,a*.627f},{a*1.978f,0,0},{0,.472f,0},tCoffee,.43f);
      m.st=mint;
      m.box({0,.971f,a*.619f},{1.13f,.008f,.009f});
      // Polished outriggers, canvas roof and a set of steel vent louvers.
      m.st=steel;
      m.roundBox({a*1.16f,1.64f,.02f},{.071f,.565f,.58f},.044f);
      m.st=shell;
      m.roundBox({a*1.21f,1.64f,.043f},{.041f,.508f,.493f},.037f);
      for(int j=0;j<7;j++){
        m.st=j==0?mint:dark;
        m.box({a*1.254f,1.32f+j*.106f,.03f},{.011f,.023f,.382f});
      }
      // Insulated grips and end latches make the cart legible from the side.
      for(float z:{-.39f,.39f}){
        m.st=tin;
        m.cyl({a*1.211f,.924f,z},{a*1.314f,.924f,z},.023f,.023f,8);
        m.roundBox({a*1.234f,.693f,z},{.017f,.094f,.046f},.007f);
        m.st=dark;
        m.roundBox({a*1.252f,.711f,z},{.012f,.064f,.028f},.006f);
      }
      m.st=dark;
      m.cyl({a*1.314f,.924f,-.39f},{a*1.314f,.924f,.39f},.024f,.024f,9);
      m.st=mint;
      m.cyl({a*1.163f,1.14f,-.572f},{a*1.163f,2.14f,-.572f},.015f,.015f,9);
      m.st=steel;
      m.cyl({a*1.163f,1.72f,-.55f},{a*1.163f,2.206f,-1.152f},.017f,.017f,9);
    }
    m.st=shell;
    m.roundBox({0,2.245f,-.049f},{1.332f,.08f,1.151f},.071f);
    m.st=dark;
    m.roundBox({0,2.415f,-1.115f},{1.259f,.182f,.097f},.049f);
    decal(m,{.68f,2.265f,-1.22f},{-1.36f,0,0},{0,.309f,0},tCoffee,.66f);
    m.st=mint;
    m.box({0,2.219f,-1.202f},{1.242f,.012f,.012f});
    for(float a:{-1.f,1.f}){
      for(int i=0;i<4;i++){
        float x=a*(.78f+i*.11f);
        m.cyl({x,2.348f,-1.217f},{x+a*.062f,2.49f,-1.217f},.013f,.013f,8);
      }
      m.st=cream;
      m.cyl({-1.f,2.156f,a*.693f},{1.f,2.156f,a*.693f},.018f,.018f,9);
      m.st=mint;
    }
    // Cooling coil and pair of cold-brew towers with swan-neck taps.
    for(float x:{-.89f,-.59f}){
      m.st=steel;
      m.cyl({x,1.101f,-.031f},{x,1.707f,-.031f},.121f,.117f,16);
      m.st=dark;
      m.cyl({x,1.701f,-.031f},{x,1.769f,-.031f},.126f,.098f,16);
      m.st=tin;
      m.cyl({x,1.513f,-.14f},{x,1.513f,-.32f},.026f,.022f,8);
      m.cyl({x,1.513f,-.32f},{x,1.45f,-.32f},.026f,.016f,8);
      m.st=dark;
      m.cyl({x,1.513f,-.27f},{x,1.612f,-.24f},.014f,.026f,9);
      m.st=mint;
      for(float y:{1.23f,1.625f,1.65f})m.cyl({x,y,-.031f},{x,y+.011f,-.031f},.123f,.123f,16,false);
      counterCup(m,{x,1.101f,-.32f},0x228d87);
    }
    for(int k=0;k<2;k++){
      float y=1.145f+k*.179f,z=-.479f+k*.078f;
      m.st=tin;m.roundBox({.58f,y,z},{.403f,.017f,.119f},.013f);
      for(int j=0;j<4;j++){
        vec3 p{.307f+j*.179f,y+.048f,z};
        m.st=S(j==k?0x965834:0xcd863b,M_PLAIN,.74f);
        m.ball(p,{.082f,.052f,.078f},15,9);
        m.st=S(j==k?0xe9a889:0xf8e7c2,M_PLAIN,.34f);
        m.ball(p+vec3{0,.033f,0},{.069f,.022f,.062f},16,7);
        m.st=S(j==k?0x43251c:0xa96530,M_PLAIN,.39f);
        for(int i=-1;i<=1;i++) {
          auto drizzle=[&](int n){
            float x=n*.019f,z=x*.45f+i*.021f;
            float y=.033f+.022f*sqrtf(std::max(.0f,1.f-x*x/.004761f-z*z/.003844f));
            return p+vec3{x,y,z};
          };
          for(int n=-2;n<2;n++)m.cyl(drizzle(n),drizzle(n+1),.0032f,.0032f,5,false);
        }
      }
    }
    for(float x:{.218f,.94f}){
      m.st=steel;
      m.cyl({x,1.10f,-.358f},{x,1.365f,-.358f},.013f,.013f,6);
    }
    // Offset the reader toward the taps so it cannot hide the handoff.
    counterPay(m,{-.306f,1.101f,-.513f},-1.f);
    solid(SOL_BOX,{0,0,0},{1.29f,0,.71f},0,0,1.10f,1.10f,SF_METAL,true);
    for(float a:{-1.f,1.f})
      solid(SOL_BOX,{a*1.168f,0,0},{.08f,0,.586f},0,1.1f,2.25f,2.25f,SF_METAL,true);
  }
  void roundPlanter() {
    MB m = mb();
    m.st = S(0x9a948a, M_STONE, .8f, 0, 1);
    lathe(m, {0, 0, 0}, {0, 1, 0}, {{.34f, 0}, {.5f, .5f}, {.54f, .5f}, {.54f, .6f}, {.44f, .6f}, {.42f, .54f}, {0, .54f}}, 14);
    Rng r(3);
    foliage(m, {0, .85f, 0}, {.42f, .34f, .42f}, 60, r, .15f, .25f);
    solid(SOL_CYL, {0, 0, 0}, {.52f, 0, .52f}, 0, 0, .6f, .6f, SF_CONCRETE, true);
  }
  void vent(vec3 p, float yaw) {
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0x1a1b1c, M_METAL, .7f);
    m.quad({-1.5f, .006f, .55f}, {1.5f, .006f, .55f}, {1.5f, .006f, -.55f}, {-1.5f, .006f, -.55f});
    m.st = S(0x6a6e6e, M_METAL, .5f, 0, .5f);
    for (int i = 0; i <= 20; i++) m.bbox({-1.5f + i * .148f, .006f, -.55f}, {-1.46f + i * .148f, .016f, .55f}, 4 | 48);
    for (float z : {-.57f, 0.f, .55f}) m.bbox({-1.5f, .006f, z}, {1.5f, .018f, z + .03f}, 4);
  }
  // Subway stairs at a corner: steps go down along +x between green railings, shut by a folding gate. p is the middle, at the kerb side. The street next to it
  // names the station.
  void station(vec3 p, float yaw) {
    int stop=0;
    for(int k=0;k<H_STOP_N;k++) if(len(hStopPoint(k)-p)<3) stop=k;
    const vec4 name=tStation[stop];
    MB m = mb();
    m.X = mAt(p, yaw);
    const float L = 2.2f, w = .72f;
    Finish gr = S(0x1f5a3c, M_METAL, .42f);
    vec3 c{0, 0, .95f};
    m.X = m.X * mTrans(c);
    m.st = S(0x0c0d0e, M_PLAIN, .9f);
    m.quad({-L, .008f, w}, {L, .008f, w}, {L, .008f, -w}, {-L, .008f, -w});
    m.st = S(0x9a9488, M_STONE, .8f, 0, .4f);
    for (float z : {-w, w}) m.box({0, .12f, z}, {L + .08f, .12f, .08f}, 4);
    m.box({L, .12f, 0}, {.08f, .12f, w}, 4);
    for (int i = 0; i < 5; i++) {
      m.st = S(rgb(0x8a8a84) * (1 - i * .19f), M_SIDEWALK, .8f);
      m.bbox({-L + i * .3f, .009f, -w}, {-L + i * .3f + .27f, .012f, w}, 4);
    }
    m.st = gr;
    auto rails_ = [&](vec3 a, vec3 b) {
      vec3 d = b - a;
      float l = len(d);
      vec3 u = d / l;
      m.cyl(a + vec3{0, 1.02f, 0}, b + vec3{0, 1.02f, 0}, .035f, .035f, 7);
      m.cyl(a + vec3{0, .34f, 0}, b + vec3{0, .34f, 0}, .018f, .018f, 5, false);
      int n = (int)(l / .15f);
      for (int i = 0; i <= n; i++) {
        vec3 q = a + u * (l * i / n);
        m.box(q + vec3{0, .66f, 0}, {.01f, .34f, .01f}, 12);
      }
      vec3 A = xform(m.X, a + vec3{0, 1.05f, 0}), B = xform(m.X, b + vec3{0, 1.05f, 0});
      rail({A, B}, SF_METAL, "Subway Rail");
      vec3 k = xform(m.X, (a + b) * .5f);
      solid(SOL_BOX, k, {l * .5f, 0, .06f}, atan2f(B.z - A.z, B.x - A.x), 0, p.y + 1.05f, p.y + 1.05f, SF_METAL, true);
    };
    rails_({-L, 0, -w}, {L, 0, -w});
    rails_({-L, 0, w}, {L, 0, w});
    rails_({L, 0, -w}, {L, 0, w});
    rails_({-L, 0, -w}, {-L, 0, w});
    m.st = S(0x8a8e92, M_METAL, .5f, 0, .5f);
    for (int i = 0; i < 9; i++)
      for (float s : {-1.f, 1.f}) {
        float z = -w + (i + .5f) * w * 2 / 9;
        m.cyl({-L, .1f, z - s * .08f}, {-L, 1.0f, z + s * .08f}, .008f, .008f, 4, false);
      }
    vec3 k = xform(m.X, {0, 0, 0});
    solid(SOL_BOX, k, {L, 0, w}, yaw, 0, p.y + 1.02f, p.y + 1.02f, SF_METAL, true);
    for (float z : {-w, w}) {
      m.st = gr;
      m.cyl({-L, 0, z}, {-L, 2.4f, z}, .055f, .045f, 8);
      m.cyl({-L, 2.36f, z}, {-L, 2.42f, z}, .11f, .11f, 10);
      m.st = S(z < 0 ? 0x5cff9a : 0xff5a4a, M_GLOW, .4f, .10f);
      m.ball({-L, 2.58f, z}, {.18f, .18f, .18f}, 12, 8);
    }
    m.st = S(0x141414, M_METAL, .5f);
    m.bbox({-L - .03f, 1.75f, -w}, {-L + .03f, 2.1f, w});
    decal(m, {-L - .035f, 1.77f, -w}, {0, 0, 2 * w}, {0, .3f, 0}, name, .10f);
    decal(m, {-L + .035f, 1.77f, w}, {0, 0, -2 * w}, {0, .3f, 0}, name, .10f);
  }
  // DJ table, two decks and a mixer, speaker stacks at each end. Local +z faces the crowd.
  void djSet(float x, float z, float yaw) {
    float by = ground(x, z, 1).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    m.st = S(0x2a2c30, M_METAL, .5f, 0, .3f);
    for (float a : {-1.05f, 1.05f})
      for (float b : {-.3f, .3f}) m.cyl({a, 0, b}, {a, .9f, b}, .022f, .022f, 6, false);
    m.st = S(0x8a6a48, M_PLY, .6f);
    m.box({0, .92f, 0}, {1.15f, .022f, .38f});
    m.st = S(0x14141c, M_CLOTH, .9f);
    patch(m, 30, 2, [](float u, float v) { return vec3{lerpM(-1.17f, 1.17f, u), lerpM(.02f, .945f, v), .39f + .018f * sinf(u * 60) * (1 - v)}; });
    decal(m, {-1.05f, .30f, .422f}, {2.1f, 0, 0}, {0, .58f, 0}, tDJ, .05f);
    for (float s : {-.62f, .62f}) {
      m.st = S(0x9a9ea2, M_METAL, .35f, 0, .8f);
      m.roundBox({s, .985f, 0}, {.225f, .042f, .175f}, .012f);
      m.st = S(0x2a2a2e, M_METAL, .4f, 0, .5f);
      m.cyl({s - .04f, 1.027f, 0}, {s - .04f, 1.040f, 0}, .152f, .150f, 24);
      m.st = S(0x0c0c0e, M_PLAIN, .22f);
      m.cyl({s - .04f, 1.040f, 0}, {s - .04f, 1.044f, 0}, .148f, .148f, 24);
      m.st = S(s < 0 ? 0xd8301f : 0xf5c518, M_PLAIN, .6f);
      m.cyl({s - .04f, 1.044f, 0}, {s - .04f, 1.046f, 0}, .05f, .05f, 14);
      m.st = S(0xd8dcde, M_METAL, .2f, 0, .9f);
      m.cyl({s + .17f, 1.03f, -.10f}, {s + .17f, 1.09f, -.10f}, .028f, .022f, 8);
      m.cyl({s + .17f, 1.08f, -.10f}, {s + .06f, 1.062f, .06f}, .006f, .005f, 5);
    }
    m.st = S(0x1a1b1f, M_METAL, .4f, 0, .3f);
    m.roundBox({0, .985f, 0}, {.15f, .045f, .175f}, .01f);
    m.st = S(0xe8e8e4, M_PLAIN, .4f);
    for (int i = 0; i < 3; i++) m.box({-.08f + i * .08f, 1.036f, .09f - i * .02f}, {.014f, .010f, .007f});
    for (int i = 0; i < 8; i++) {
      m.st = S(i & 1 ? 0xc8ccd0 : 0xd8301f, M_PLAIN, .4f);
      m.cyl({-.10f + (i % 4) * .066f, 1.03f, -.05f - (i / 4) * .06f}, {-.10f + (i % 4) * .066f, 1.05f, -.05f - (i / 4) * .06f}, .013f, .011f, 7);
    }
    m.st = S(0x60ff90, M_GLOW, .4f, .1f);
    for (int i = 0; i < 5; i++) m.box({.115f, 1.034f, -.02f + i * .02f}, {.008f, .002f, .006f});
    for (float s : {-1.f, 1.f}) {
      float sx = s * 1.68f;
      for (int k = 0; k < 2; k++) {
        float y = .43f + k * .84f;
        m.st = S(0x191a1d, M_PLAIN, .7f);
        m.roundBox({sx, y, 0}, {.33f, .41f, .27f}, .025f);
        auto cone = [&](float cy, float r) {
          m.st = S(0x2c2e33, M_PLAIN, .5f);
          lathe(m, {sx, cy, .268f}, {0, 0, 1},
                {{r * 1.12f, 0}, {r * 1.12f, .012f}, {r, .014f}, {r, .014f}, {r * .9f, .02f}, {r * .35f, -.05f}, {r * .32f, -.03f}, {0, -.012f}}, 20);
        };
        if (k == 0)
          cone(y, .24f);
        else {
          cone(y - .10f, .19f);
          m.st = S(0x0c0c0e, M_PLAIN, .6f);
          m.box({sx, y + .23f, .27f}, {.24f, .085f, .006f});
          m.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
          m.box({sx, y + .23f, .277f}, {.03f, .05f, .004f});
        }
        m.st = S(0x8a8e92, M_METAL, .4f, 0, .8f);
        for (float a : {-.31f, .31f})
          for (float b : {-.39f, .39f}) m.box({sx + a, y + b, .262f}, {.03f, .03f, .012f});
      }
      solid(SOL_BOX, xform(m.X, {sx, 0, 0}), {.33f, 0, .27f}, yaw, 0, by + 1.68f, by + 1.68f, SF_WOOD, true);
    }
    crate(m, {-.55f, 0, -.72f}, .1f, 0xc21d1d, 1);
    crate(m, {.35f, 0, -.78f}, -.2f, 0x1f5fae, 1);
    crate(m, {.35f, .285f, -.78f}, -.1f, 0xf2c21a, 1);
    solid(SOL_BOX, {x, 0, z}, {1.17f, 0, .40f}, yaw, 0, by + .95f, by + .95f, SF_WOOD, true);
    wire({xform(m.X, {1.35f, .1f, -.2f}), xform(m.X, {1.1f, .02f, -.5f}), xform(m.X, {2.6f, .02f, -1.0f}), xform(m.X, {5.2f, .02f, -.6f})}, .012f);
    boombox(xform(m.X, {1.68f, 1.68f, 0}), yaw);
  }
  void popTent(float x, float z, float yaw) {  // party canopy
    float by = ground(x, z, .3f).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    const float a = 2.2f, b0 = -1.55f, b1 = 1.05f, h = 2.45f;
    m.st = S(0xd4d8da, M_METAL, .4f, 0, .7f);
    for (float s : {-a, a})
      for (float q : {b0, b1}) {
        m.cyl({s, 0, q}, {s, h, q}, .022f, .022f, 6, false);
        m.box({s, .01f, q}, {.06f, .01f, .06f});
        solid(SOL_CYL, xform(m.X, {s, 0, q}), {.04f, 0, .04f}, 0, 0, by + h, by + h, SF_METAL, true);
      }
    vec3 ap{0, h + .72f, (b0 + b1) * .5f}, c[] = {{-a, h, b0}, {a, h, b0}, {a, h, b1}, {-a, h, b1}};
    for (int i = 0; i < 4; i++) {
      m.st = S(i & 1 ? 0xf2efe4 : 0x1f8fb0, M_CLOTH, .9f);
      vec3 p = c[i], q = c[(i + 1) % 4], n = cross(q - p, ap - p);
      if (n.y < 0) n = -n;
      uint32_t k = m.vert(p, n, {0, 0});
      m.vert(q, n, {1, 0});
      m.vert(ap, n, {0, 1});
      m.tri(k, k + 1, k + 2);
      int nf = i & 1 ? 6 : 10;
      for (int j = 0; j < nf; j++) {
        vec3 u = lerpM(p, q, (float)j / nf), v = lerpM(p, q, (j + 1.f) / nf);
        m.st = S(j & 1 ? 0xf2efe4 : 0xe5186f, M_CLOTH, .9f);
        m.quad(u - vec3{0, .24f, 0}, v - vec3{0, .24f, 0}, v, u);
      }
    }
  }
  void roadSign(float x, float z, float yaw) {
    MB m = mb();
    m.X = mAt({x, 0, z}, yaw);
    m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
    for (float s : {-.4f, .4f}) {
      m.cyl({-.45f, .02f, s}, {.45f, .02f, -s}, .018f, .018f, 6);
    }
    m.cyl({0, .02f, 0}, {0, .75f, 0}, .025f, .025f, 6);
    for (float s : {-1.f, 1.f}) decal(m, {.03f * s, .55f, .52f * s}, {0, 0, -1.04f * s}, {0, 1.04f, 0}, tWork);
    m.st = S(0xf06a14, M_CLOTH);
    for (float q : {-.3f, .3f}) m.box({0, 1.72f, q}, {.004f, .13f, .16f});
    m.st = S(0x9aa0a2, M_METAL, .5f, 0, .7f);
    for (float q : {-.18f, .18f}) m.cyl({0, 1.45f, q * .5f}, {0, 1.86f, q}, .012f, .012f, 5);
    solid(SOL_BOX, {x, 0, z}, {.10f, 0, .45f}, yaw, 0, 1.6f, 1.6f, SF_METAL, true);
  }
  // Gameplay fixtures share the tile's two detail levels. A fixture belongs to the
  // half-open tile containing its anchor. Collision uses the same dimensions.
  inline static vec4 hActivityText[9];
  static void paintActivities() {
    static const char *title[]={"NIGHT MARKET","ION / FLUX","WARM BOWLS","CINDER EXPORT",
      "LOTT PARKING","THE PIT","CAST & CREW","FLIGHT DECK","LOCAL CALLS"};
    static const char *sub[]={"LOWMARKET     20 - 04","SUPPLY  /  TRADE","24 HOURS   *   CASH",
      "DROP IN YELLOW BAY","WE PUT THE LOT IN LOTT","SINGLE LAP   /   BIKES","ONE TAKE PICTURES","QUAY   /   87","LINE OPEN"};
    for (int i=0;i<9;i++) hActivityText[i]=gAtlas.add(256,80,[i](Paint &p) {
      unsigned stripe=i%2?0x29ffe1:0xffae33;
      p.all(0x101822);
      p.fill(stripe,0,0,6,80);
      p.text(title[i],F_COND,37,133,51,0xfff6e1,228);
      p.text(sub[i],F_HELV,13,133,15,stripe,228);
    });
  }
  void halActivities(float x0,float x1,float z0,float z1,bool nearDetail) {
    auto owns=[&](vec3 p){return p.x>=x0 && p.x<x1 && p.z>=z0 && p.z<z1;};
    MB m=mb();
    Finish deck=S(0x333943,M_GRIP,.85f),shell=S(0x172433,M_METAL,.43f,0,.7f),
           plate=S(0x65727a,M_METAL,.34f,0,.74f), concrete=S(0x606574,M_GRIP,.74f),
           ochre=S(0xe4a937,M_GRIP,.6f), chalk=S(0xd0d5c6,M_GRIP,.64f);
    auto strip=[](unsigned c){return S(c,M_GLOW,.38f,.84f);};
    const unsigned ice=0x40f9ff,amber=0xff952d,red=0xff3355,blue=0x337bff;
    auto light=[&](vec3 o,unsigned c,float radius){
      if(nearDetail) lights.push_back({o,rgb(c)*4.3f,radius,{},0});
    };
    auto box=[&](vec3 c,vec3 h,Finish f,bool hard=false) {
      m.st=f;
      m.box(c,h);
      if (nearDetail && hard) solidBox(c-h,c+h,SF_METAL);
    };
    auto banner=[&](vec3 c,float w,int i) {
      float h=w*.3125f;
      box(c,{w+.08f,h+.08f,.1f},shell);
      for(float s:{-1.f,1.f})
        sign(c+vec3{-s*w,-h,s*.11f},{2*s*w,0,0},{0,2*h,0},hActivityText[i],.52f,{1,1,1},true);
    };
    auto slope=[&](vec3 a,vec3 b,float w,Finish mat,int surf,unsigned c,float thick=-1.f) {
      wSlope(a,b,w,mat,shell,surf,nearDetail,thick);
      vec3 f=norm(flat(b-a)), n{-f.z,0,f.x};
      m.st=strip(c);
      for(float s:{-1.f,1.f}) {
        vec3 u=n*(s*(w-.24f))+vec3{0,.032f,0},v=u+n*.11f;
        m.quad(a+v,b+v,b+u,a+u);
      }
    };
    // Cast the skate block around a long uninterrupted line. Ground anchor 21,282
    // is the rail in Mina's phone call, with the retry position facing it.
    if(owns(HX_Block.p)) {
      vec3 a=HX_BlueRail.p+vec3{-10,.52f,0}, b=a+vec3{20,0,0};
      if(nearDetail) {
        pipeRail(a,b,.055f,strip(blue),"Mina's rail",2.5f,true);
        ledge({5,CURB,270},{21,.6f,271.4f},deck,SF_CONCRETE,"Slate box",plate);
        ledge({30,CURB,290},{39,.68f,291.5f},concrete,SF_CONCRETE,"Block party",plate);
        prop(counters[0].kind,counters[0].pos,counters[0].yaw);
      }
      for(float s:{-1.f,1.f}) {
        if(nearDetail) quarter(22+s*10,240,s>0?0:PI,2,6,2.4f,1.3f,"Night shift");
        box({22+s*12,2.41f,240},{.08f,.074f,6},strip(amber));
        box({21,.15f,282+s*1.35f},{10,.01f,.052f},strip(blue));
      }
      light({21,.76f,282},blue,6);
      light({45,2.18f,257},amber,7);
    }
    // Trading arcade. Closed vending cabinets ring the public bay, with a clear
    // centre for street deals and a distinct canopy beside the player's block.
    if(owns(HX_Market.p)) {
      vec3 c=HX_Market.p;
      for(float s:{-1.f,1.f}) {
        unsigned col=s>0?ice:amber;
        float z=c.z+s*11;
        box({c.x,4.35f,z},{16,.21f,3.8f},shell,true);
        box({c.x,4.08f,z-s*3.77f},{16,.08f,.075f},strip(col));
        for(int i=-2;i<=2;i++) {
          float x=c.x+6*i;
          vec3 plinth{x,CURB,z},back{x,1.54f,z+s*1.65f},front{x,.71f,z-s*1.1f};
          vec3 rearSize{2.95f,1.4f,.95f},frontSize{2.81f,.57f,.44f};
          if(nearDetail){
            streetTag(solidBox(back-rearSize,back+rearSize,SF_METAL),plinth,ST_MARKET);
            streetTag(solidBox(front-frontSize,front+frontSize,SF_METAL),plinth,ST_MARKET);
          }
          if(streetDown(plinth,ST_MARKET)){
            streetCrate(plinth+vec3{0,0,s*1.65f},2.91f,.92f);
            streetRemnant(plinth+vec3{0,0,-s*1.1f},{1,0,0},2.67f,false);
            continue;
          }
          box(back,rearSize,deck);
          box(front,frontSize,shell);
          box({x,1.21f,z-s*1.53f},{2.83f,.058f,.034f},strip(col));
          if(nearDetail) {
            for(float q:{-1.f,1.f}) box({x+q*2.85f,2.64f,z},{.07f,1.5f,.07f},plate);
            for(int j=0;j<6;j++) {
              box({x-2.2f+.88f*j,1.59f,z-s*1.1f},{.32f,.31f,.29f},j&1?deck:plate);
              box({x-2.2f+.88f*j,1.66f,z-s*1.4f},{.16f,.037f,.031f},strip(j&1?ice:amber));
            }
            if(!(i&1)) banner({x,3.32f,z-s*1.5f},1.76f,1+(s>0));
          }
        }
        light({c.x,3.1f,z-s*2.5f},col,12);
      }
      for(float s:{-1.f,1.f}) {
        for(float t:{-1.f,1.f}) box(c+vec3{s*16,2.14f,t*7.9f},{.22f,2.14f,.22f},plate,true);
        if(nearDetail){const auto &stall=counters[s<0?1:2]; prop(stall.kind,stall.pos,stall.yaw);}
      }
      banner(c+vec3{0,6,7.25f},5,0);
      if(nearDetail){
        for(int i=-2;i<=2;++i){
          float u=6*i;
          vec3 a=c+vec3{u,4.36f,-8.1f},b=c+vec3{u,4.36f,8.1f};
          auto cord=sag(a,b,.88f,16);
          wire(cord,.022f,0x151727);
          for(int k=2;k<16;k+=3){
            vec3 q=cord[k]-vec3{0,.23f,0};
            m.st=strip(i&1?0x32e5d6:0xff6935);
            m.cyl(q-vec3{0,.21f,0},q+vec3{0,.21f,0},.17f,.17f,9);
            for(float side:{-1.f,1.f})box(q+vec3{0,.2f*side,0},{.175f,.021f,.175f},shell);
          }
        }
      }
    }
    for(auto *a:{&HX_Host1,&HX_Host3}) if(nearDetail && owns(a->p)) {
      vec3 v=a->p-yawDir(a->yaw)*1.13f;
      payphone(v.x,v.z,a->yaw);
      banner(v+vec3{0,2.38f,0},.78f,8);
      light(v+vec3{0,1.9f,0},ice,4);
    }
    // Distinct venues for trick challenges. Half pipes and boxes at the two
    // major parks, low parallel grinds elsewhere so crossings stay accessible.
    for(auto *s:{&HX_Spot1,&HX_Spot2}) if(owns(s->p)) {
      vec3 c=s->p;
      unsigned col=s==&HX_Spot1?amber:ice;
      for(float sign_:{-1.f,1.f}) {
        if (nearDetail) {
          quarter(c.x+sign_*17,c.z,sign_>0?0:PI,2.6f,6,3,1.5f,"Pressure coping");
          kicker(c.x+sign_*11,c.z-11,sign_>0?PI:0,2.35f,2,.81f,CURB);
          ledge(c+vec3{-6,0,11*sign_-.7f},c+vec3{6,.47f,11*sign_+.7f},
                concrete,SF_CONCRETE,"Weave",plate);
          pipeRail(c+vec3{-8,.62f,4*sign_},c+vec3{8,.62f,4*sign_},.055f,strip(col),"Parallel",2.5f);
        }
        box(c+vec3{sign_*19.6f,2.76f,0},{.072f,.056f,6},strip(col));
        light(c+vec3{sign_*19.6f,3.3f,0},col,9);
      }
    }
    for(auto *s:{&HX_Spot3,&HX_Spot4,&HX_Spot5,&HX_Spot6,&HX_Spot7}) if(nearDetail && owns(s->p)){
      vec3 c=s->p;
      ledge(c+vec3{-8,0,1.6f},c+vec3{8,.48f,2.45f},deck,SF_CONCRETE,"Slipstream",plate);
      pipeRail(c+vec3{-8,.59f,-1.7f},c+vec3{8,.59f,-1.7f},.057f,strip(ice),"Slipstream",3,true);
    }
    for(auto *s:{&HX_Funbox0,&HX_Funbox1}) if(nearDetail && owns(s->p))
      kicker(s->p.x-1.625f,s->p.z,0,1.625f,1.6f,s->p.y-CURB,CURB);
    for(auto *s:{&HX_Launch8,&HX_Launch9,&HX_Launch10,&HX_Launch11,&HX_Launch12,&HX_Launch13,&HX_Launch14})
      if(owns(s->p)) slope(s->p-vec3{5.5f,0,0},s->p+vec3{5.5f,2.3f,0},3,deck,SF_CONCRETE,amber);
    // Two impounds and the six-vehicle demolition yard. Corner beacons flank
    // the entrances rather than occupying the drive-through.
    for (auto *s:{&HX_Pound,&HX_Limo,&HX_Derby,&HX_Export}) if(owns(s->p)) {
      vec3 c=s->p;
      bool exportBay=s==&HX_Export, wide=s==&HX_Derby;
      unsigned col=exportBay?amber:red;
      vec3 tower=c+vec3{wide?-42.f:14.f,0,wide?29.f:12.f};
      for(float d:{-1.f,1.f}) {
        box(tower+vec3{d*2.7f,2.5f,0},{.14f,2.5f,.14f},plate,true);
        box(tower+vec3{d*2.7f,2.2f,-.15f},{.046f,1.49f,.025f},strip(col));
      }
      banner(tower+vec3{0,5,0},3.7f,exportBay?3:4);
      light(tower+vec3{0,4,-.78f},col,12);
      if(nearDetail) {
        if(exportBay) {
          for(float d:{-1.f,1.f}){
            box(c+vec3{0,.022f,d*4},{5,.012f,.16f},ochre);
            box(c+vec3{d*5,.022f,0},{.16f,.012f,4},ochre);
          }
        } else for(int i=-4;i<=4;i++) {
          float dx=4.f*i+2.f;
          box(c+vec3{dx,.022f,0},{.075f,.012f,4.5f},chalk);
          if(wide) box(c+vec3{2*dx,.022f,23},{.12f,.012f,5.5f},ochre);
        }
        if(!wide && !exportBay)
          for(int i=0;i<5;i++) {
            vec3 q=c+vec3{21.f,0,-8.f+4*i};
            parked(q.x,q.z,PI,i%2,0xe29d19);
          }
      }
    }
    // Impound service sheds and charging rows sit behind the mission vehicles.
    // The municipal lot in Rustline has rusted corrugated shutters. The private
    // fleet gets its own three-bay charging dock below a mirrored dispatch room.
    for(auto *s:{&HX_Pound,&HX_Limo}) if(owns(s->p)) {
      bool company=s==&HX_Limo;
      unsigned col=company?ice:amber;
      vec3 o=s->p+(company?vec3{57,0,29}:vec3{-46,0,47});
      auto frame=beginStructure(wRect(o.x-15,o.x+15,o.z-8,o.z+8),10.4f);
      box(o+vec3{0,4.8f,0},{15,4.8f,8},company?shell:S(0x632f27,M_CORRUGATE,.78f),true);
      box(o+vec3{0,5.6f,-8},{15.8f,.3f,3.8f},plate,true);
      box(o+vec3{0,5.66f,-11.82f},{15.74f,.067f,.059f},strip(col));
      box(o+vec3{0,10,0},{15.54f,.4f,8.6f},shell,true);
      box(o+vec3{0,7.51f,-8.11f},{14.92f,1.3f,.11f},S(0x223648,M_PANE,.2f,.11f,.58f));
      for(int k=-1;k<=1;k++) {
        vec3 q=o+vec3{k*9.5f,0,-8};
        box(q+vec3{0,2.51f,-.1f},{3.92f,2.51f,.12f},S(0x45535e,M_CORRUGATE,.46f));
        box(q+vec3{0,2.5f,-.24f},{3.92f,.085f,.046f},strip(col));
        if(nearDetail) {
          for(int j=0;j<9;j++)
            box(q+vec3{0,.41f+j*.52f,-.247f},{3.92f,.033f,.042f},shell);
          for(float d:{-1.f,1.f}){
            box(q+vec3{d*4.25f,2.5f,-.32f},{.19f,2.5f,.39f},plate,true);
            box(q+vec3{d*3.86f,.015f,-6},{.088f,.011f,5.9f},ochre);
            box(q+vec3{d*2.35f,7.58f,-.24f},{.092f,1.5f,.08f},shell);
          }
          box(q+vec3{0,10.95f,-2},{2,.55f,1.3f},plate,true);
        }
      }
      banner(o+vec3{0,10.6f,-8.78f},4.18f,4);
      light(o+vec3{-7,4.98f,-10.65f},col,13);
      light(o+vec3{7,4.98f,-10.65f},col,13);
      finishStructure(frame);
      if(nearDetail) {
        vec3 c=s->p+vec3{24.5f,0,0};
        for(int i=-2;i<=2;i++){
          vec3 q=c+vec3{0,0,i*4.f};
          streetTag(solidBox(q-vec3{.22f,0,.36f},q+vec3{.22f,2.08f,.36f},SF_METAL),q,ST_POST);
          if(streetDown(q,ST_POST))streetRemnant(q,{0,0,1},.29f,false);
          else{
            box(q+vec3{0,1.04f,0},{.22f,1.04f,.36f},shell);
            box(q+vec3{-.23f,1.7f,0},{.012f,.24f,.27f},strip(col));
          }
          box(q+vec3{-3.56f,.014f,1.95f},{3.6f,.01f,.075f},chalk);
        }
        box(c+vec3{-2.88f,3.7f,0},{4.25f,.19f,9.8f},plate,true);
        box(c+vec3{-7.14f,3.68f,0},{.05f,.069f,9.8f},strip(col));
        for(float d:{-1.f,1.f})
          box(c+vec3{.93f,1.77f,9.12f*d},{.19f,1.77f,.19f},shell,true);
      }
    }
    // Pallet racks and high mast yard lights flank the mainland work sites.
    for(auto *s:{&HX_Export,&HX_Derby}) if(owns(s->p)){
      vec3 o=s->p+(s==&HX_Export?vec3{-47,0,18}:vec3{-60,0,-17});
      for(int i=0;i<5;i++){
        vec3 q=o+vec3{0,0,4.f*i};
        const unsigned paint[]={0x742d22,0x344b4d,0x3e4559,0x8e613b,0x5a6762};
        int n=(i*3)%4+1;
        if(nearDetail)streetTag(solidBox(q,q+vec3{12.2f,2.6f*n,2.44f},SF_METAL),q,ST_CARGO);
        if(streetDown(q,ST_CARGO)){streetCrate(q+vec3{6.1f,0,1.22f},6.1f,1.22f);continue;}
        for(int j=0;j<n;j++)
          container(m,q+vec3{0,2.6f*j,0},true,paint[(i+j*2)%5],-1);
        if(nearDetail) {

          for(float dx:{.16f,12.04f}) {
            box(q+vec3{dx,n*1.3f,2.44f},{.081f,n*1.3f,.04f},plate);
            box(q+vec3{dx,n*2.6f,2.44f},{.13f,.069f,.08f},strip(amber));
          }
        }
      }
      vec3 mast=o+vec3{15.f,0,6.6f};
      if(nearDetail)streetTag(solidBox(mast-vec3{.18f,0,.18f},mast+vec3{.18f,12,.18f},SF_METAL),mast,ST_POST);
      if(streetDown(mast,ST_POST)){streetRemnant(mast,{1,0,0},.23f,false);continue;}
      box(mast+vec3{0,6,0},{.18f,6,.18f},plate);
      box(mast+vec3{.95f,12,0},{1.4f,.24f,1.12f},shell);
      box(mast+vec3{1.43f,11.76f,0},{.83f,.075f,.96f},strip(0xffcb71));
      light(mast+vec3{2,11,0},amber,26);
    }
    // Vic's first take uses the same 63 m climb, short timber lip, 14.5 m
    // unsupported gap and 41.5 m downslope as the original stunt.
    if(owns(HX_BikeStart.p)) {
      vec3 lip=HX_BikeLip.p;
      vec3 start=lip+vec3{63,-6.4f,0}, shoulder=lip+vec3{6,-1,0};
      slope(start,shoulder,4.6f,deck,SF_DIRT,amber,.44f);
      slope(shoulder,lip,4.6f,S(0x977255,M_PLY,.68f),SF_WOOD,ice,.5f);
      slope(lip-vec3{56,6.4f,0},lip-vec3{14.5f,3.3f,0},6,deck,SF_DIRT,ice,.55f);
      box(lip-vec3{77,6.77f,0},{21.05f,.37f,6},shell,true);
      if(nearDetail) {
        for(int i=0;i<7;i++) {
          float x=start.x-9*i;
          for(float d:{-1.f,1.f}) {
            vec3 a{x,CURB+i*.85f,start.z+4.4f*d};
            box(a+vec3{0,.22f,0},{.09f,.26f,.09f},strip(i>4?ice:amber));
            box(a-vec3{0,5.5f,0},{.18f,5.5f,.18f},plate);
          }
        }
        banner(HX_BikeStart.p+vec3{2,2.2f,6},2.4f,6);
        box(HX_BikeStart.p+vec3{2,1.1f,6},{.065f,1.1f,.065f},plate,true);
      }
      light(lip+vec3{0,1,3},ice,10);
    }
    // South-facing breakwater. The exit of the dead end is clear to the tide.
    if(owns(HX_Cliff.p)) {
      vec3 lip=HX_Cliff.p;
      slope({lip.x,CURB,426},lip,6,S(0x997656,M_PLY,.63f),SF_WOOD,amber);
      for(float d:{-1.f,1.f}) {
        box(lip+vec3{d*6,-1.7f,0},{.22f,2.1f,.16f},shell,true);
        box(lip+vec3{d*6,.55f,0},{.21f,.31f,.15f},strip(red));
      }
      light(lip+vec3{6,1,1},red,10);
    }
    // Quay 87. The gangway ends flush against a broad uninterrupted flight deck.
    if(owns(HX_FlightRamp.p)) {
      vec3 a{-625,CURB,864}, b{-625,15,945};
      slope(a,b,6,concrete,SF_CONCRETE,ice,.45f);
      for(float d:{-1.f,1.f}) {
        vec3 v{d*6.2f,0,0};
        m.st=plate;
        wBeam(m,a+v,b+v,.2f,.22f);
        for(int i=0;i<8;i++){
          vec3 q=lerpM(a,b,i/8.f)+v;
          box(q-vec3{0,11,0},{.3f,11,.3f},shell);
          box(q+vec3{0,.52f,0},{.15f,.52f,.15f},strip(i&1?ice:amber));
        }
      }
      vec3 mast=a+vec3{8,0,1};
      box(mast+vec3{0,2,0},{.15f,2,.15f},plate,true);
      banner(mast+vec3{0,4.1f,0},2.9f,7);
      light(a+vec3{6,1,0},ice,10);
    }
    vec3 ship{-677.5f,15,970};
    if(owns(ship)) {
      box(ship-vec3{0,10,0},{95,9,21},shell,true);
      box(ship-vec3{0,.5f,0},{102.5f,.5f,25},deck,true);
      for(float d:{-1.f,1.f}) {
        box(ship+vec3{0,-2,d*21.05f},{94,.082f,.08f},strip(ice));
        box(ship+vec3{0,-10,d*21.05f},{94,1,.08f},S(0x952528,M_METAL,.6f));
        box(ship+vec3{8,.012f,d*7},{86,.01f,.083f},chalk);
        for (int i=0;i<15;i++) {
          float dx=86-i*12.f;
          box(ship+vec3{dx,.028f,d*6.7f},{2,.016f,.105f},strip(ice));
          if(nearDetail && i%4==0)
            lights.push_back({ship+vec3{dx,.43f,d*6.7f},rgb(d<0?0x68d7f0:0x9c9bff)*3.3f,
                              7,{},0,{.49f,0,0},false,.56f});
        }
      }
      for(int i=0;i<12;i++)
        box(ship+vec3{68-12.f*i,.018f,0},{3.5f,.012f,.14f},ochre);
      if(nearDetail) for(int i=0;i<7;i++){
        auto j=jetBerth(i); vec3 f=yawDir(j.yaw);
        sol[solid(SOL_BOX,j.pos+f*.75f,{7.55f,0,1.05f},j.yaw,15,18,18,SF_METAL,true)].berth=i;
        sol[solid(SOL_BOX,j.pos-f*1.6f,{2.25f,0,5.5f},j.yaw,16.58f,17.24f,17.24f,SF_METAL,true)].berth=i;
      }
      vec3 tower=ship+vec3{66,0,16};
      box(tower+vec3{0,4,0},{12,4,3.4f},plate,true);
      box(tower+vec3{-2,9,0},{9,1,4},shell,true);
      box(tower+vec3{-2,9,-4},{8,.29f,.08f},strip(ice));
      box(tower+vec3{-2,10.45f,0},{10,.45f,4.4f},plate,true);
      box(tower+vec3{0,16,0},{.28f,5.1f,.28f},shell);
      box(tower+vec3{0,21,0},{.37f,.3f,.37f},strip(red));
      if(nearDetail) {
        banner(tower+vec3{0,4,-3.6f},6.6f,7);
        // Dark bridge windows and mullions break the broad signal strip.
        const auto glass=S(0x192a3e,M_WINDOW,.16f,.053f);
        for(int j=0;j<11;j++){
          vec3 q=tower+vec3{-9.5f+j*1.5f,9,-4.101f};
          box(q,{.675f,.52f,.055f},glass);
          box(q+vec3{0,-.415f,-.062f},{.664f,.047f,.023f},strip(j%4?0x4aa8bc:0xfdb755));
        }
        for(float side:{-1.f,1.f}){
          vec3 q=tower+vec3{side*7.f-2,7.8f,-4.6f};
          box(q,{.84f,.22f,.64f},shell);
          box(q+vec3{0,-.23f,0},{.68f,.055f,.53f},strip(0xffba69));
          lights.push_back({q+vec3{0,-.45f,0},rgb(0xffb46a)*17,18,
                            {.15f*side,-1,-.73f},.67f,{},false,.98f});
        }
        for(int i=1;i<=5;i++)
          box(tower+vec3{0,11.f+1.6f*i,0},{5.f-.58f*i,.12f,.12f},plate);
      }
      slope(HX_DeckLip.p+vec3{21,-4,0},HX_DeckLip.p,6.7f,deck,SF_METAL,amber);
      light(HX_DeckLip.p+vec3{1,1,6},amber,10);
    }
    // Black cinder practice circuit spanning the western service road.
    if(owns(HX_Pit0.p)) {
      const vec3 g[]={HX_Pit0.p,HX_Pit1.p,HX_Pit2.p,HX_Pit3.p,HX_Pit4.p,HX_Pit5.p,HX_Pit6.p,
        HX_Pit7.p,HX_Pit8.p,HX_Pit9.p,HX_Pit10.p,HX_Pit11.p,HX_Pit12.p,HX_Pit13.p,HX_Pit14.p,
        HX_Pit15.p,HX_Pit16.p,HX_Pit17.p,HX_Pit0.p};
      for(int i=0;i<18;i++) {
        vec3 a=g[i],b=g[i+1];
        if(a.x==-1540) a={a.x+(b.x>a.x?16.f:-16.f),CURB,a.z};
        if(b.x==-1540) b={b.x+(a.x>b.x?16.f:-16.f),CURB,b.z};
        vec3 f=norm(flat(b-a)), r{-f.z,0,f.x};
        float D=len(b-a);
        m.st=S(0x655451,M_GRIP,.9f);
        a.y=b.y=.16f;
        vec3 l=a-f*4, h=b+f*4;
        m.quad(l+r*4,h+r*4,h-r*4,l-r*4);
        if (nearDetail) {
          for(float t=8;t<D-6;t+=8)
            for(float s:{-1.f,1.f})
              box(a+f*t+r*(s*4.5f)+vec3{0,.21f,0},{.14f,.21f,.14f},strip(i%3==0?amber:ice));
          if(D>41) {
            vec3 mid=(a+b)*.5f, top=mid+vec3{0,1.7f,0};
            slope(mid-f*9,top,3.8f,concrete,SF_DIRT,amber);
            slope(mid+f*10,top,3.8f,concrete,SF_DIRT,amber);
          }
        }
      }
      banner(HX_Pit0.p+vec3{0,3,-7},2.8f,5);
      box(HX_Pit0.p+vec3{0,1.5f,-7},{.14f,1.5f,.14f},plate,true);
      light(HX_Pit0.p+vec3{0,2.6f,-6},amber,11);
    }
    // Append new props after the legacy ones so old lost-prop offsets stay valid.
    if(nearDetail)for(size_t i=3;i<std::size(counters);++i){
      const Counter &c=counters[i];
      if(owns(c.pos))prop(c.kind,c.pos,c.yaw);
    }
  }

  void sidewalkSale(float x, float z, float yaw) {  // folding table of bootleg CDs and sunglasses. Front = local +z
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    m.st = S(0x3a3c40, M_METAL, .5f, 0, .4f);
    for (float a : {-.8f, .8f}) {
      m.cyl({a, 0, -.28f}, {a, .76f, .28f}, .014f, .014f, 5, false);
      m.cyl({a, 0, .28f}, {a, .76f, -.28f}, .014f, .014f, 5, false);
    }
    m.st = S(0x7a2a5a, M_CLOTH, .9f);
    m.box({0, .775f, 0}, {.95f, .012f, .36f});
    patch(m, 16, 1, [](float u, float v) { return vec3{lerpM(-.95f, .95f, u), lerpM(.44f, .775f, v), .362f + .015f * sinf(u * 40) * (1 - v)}; });
    decal(m, {-.42f, .46f, .385f}, {.84f, 0, 0}, {0, .29f, 0}, tCD);
    Rng r(5);
    static const unsigned c[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x1a7a3c, 0x222228, 0xe5186f};
    for (int i = 0; i < 10; i++)
      for (int j = 0; j < 4; j++) {
        m.st = S(c[r.i(7)], M_PLAIN, .25f);
        mat4 X = m.X;
        m.X = X * mTrans({-.84f + i * .135f, .80f, -.24f + j * .15f}) * mQuat(qaxis({1, 0, 0}, .35f));
        m.box({0, 0, 0}, {.058f, .005f, .062f});
        m.X = X;
      }
    for (int i = 0; i < 5; i++)
      for (int j = 0; j < 3; j++) {
        vec3 p{.56f + j * .13f, .80f, -.24f + i * .11f};
        m.st = S(0x0c0c10, M_CARPAINT, .3f);
        for (float s : {-.026f, .026f}) m.cyl(p + vec3{s, 0, 0}, p + vec3{s, .006f, .008f}, .023f, .023f, 8);
      }
    solid(SOL_BOX, {x, 0, z}, {.96f, 0, .37f}, yaw, 0, CURB + .79f, CURB + .79f, SF_WOOD, true);
  }
  void couch(float x, float z, float yaw) {  // free to a good home; seat front edge grinds
    float by = ground(x, z, 1).y;
    MB m = mb();
    m.X = mAt({x, by, z}, yaw);
    Finish f = S(0x8a5a3a, M_CLOTH, .95f), d = S(0x6a4028, M_CLOTH, .95f);
    m.st = d;
    m.roundBox({0, .22f, 0}, {.98f, .16f, .40f}, .04f);
    m.st = f;
    for (float s : {-.46f, .46f}) {
      m.roundBox({s, .44f, -.05f}, {.45f, .09f, .36f}, .05f);
      m.roundBox({s, .68f, .30f}, {.45f, .24f, .10f}, .06f);
    }
    for (float s : {-1.f, 1.f}) m.roundBox({s * 1.02f, .38f, 0}, {.12f, .28f, .42f}, .06f);
    m.st = d;
    m.roundBox({0, .52f, .42f}, {1.02f, .36f, .05f}, .03f);
    m.st = S(0x2a1c12, M_WOOD);
    for (float a : {-.9f, .9f})
      for (float b : {-.33f, .33f}) m.box({a, .03f, b}, {.03f, .04f, .03f});
    decal(m, {.30f, .56f, .175f}, {-.52f, 0, 0}, {0, .40f, .02f}, tHydro);
    vec3 fw = yawDir(yaw), rt{-fw.z, 0, fw.x}, c{x, 0, z};
    solid(SOL_BOX, c - rt * .06f, {.92f, 0, .36f}, yaw, 0, by + .52f, by + .52f, SF_WOOD, true);
    solid(SOL_BOX, c + rt * .38f, {1.1f, 0, .11f}, yaw, 0, by + .89f, by + .89f, SF_WOOD, true);
    for (float s : {-1.02f, 1.02f}) solid(SOL_BOX, c + fw * s, {.12f, 0, .42f}, yaw, 0, by + .66f, by + .66f, SF_WOOD, true);
  }
  void aFrame(float x, float z, float yaw, vec4 uv) {
    MB m = mb();
    m.X = mAt({x, CURB, z}, yaw);
    for (float s : {-1.f, 1.f}) {
      m.st = S(0x5a3c22, M_WOOD, .7f);
      vec3 a{s * .26f, .02f, -.32f * s}, r{0, 0, .64f * s}, u{-s * .22f, .92f, 0};
      m.quad(a, a + r, a + r + u, a + u);
      decal(m, a + r + vec3{s * .006f, .05f, -.03f * s}, {0, 0, -.58f * s}, u * .9f, uv);
    }
    solid(SOL_BOX, {x, 0, z}, {.26f, 0, .32f}, yaw, 0, CURB + .94f, CURB + .94f, SF_WOOD, true);
  }
  void fruitStand(float x, float z, float w) {  // tiered produce boxes against the deli front (north side, faces +z)
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x1a7a3c, M_WOOD, .7f);
    for (int j = 0; j < 3; j++) m.box({0, .22f + j * .17f, -.30f - j * .24f}, {w * .5f, .22f + j * .17f, .13f});
    Rng r(6);
    static const unsigned fc[] = {0xe8861c, 0xc21d1d, 0x7ab040, 0xf2c230, 0x6a2a4a, 0xf0a08a, 0x3f7a2a};
    int n = (int)(w / .44f);
    for (int j = 0; j < 3; j++)
      for (int i = 0; i < n; i++) {
        float cx = -w * .5f + (i + .5f) * w / n, y = .44f + j * .34f, zz = -.30f - j * .24f;
        m.st = S(0xb8905c, M_WOOD, .8f);
        for (float s : {-1.f, 1.f}) {
          m.box({cx, y + .05f, zz + s * .115f}, {w / n * .47f, .05f, .008f});
          m.box({cx + s * w / n * .46f, y + .05f, zz}, {.008f, .05f, .115f});
        }
        vec3 c = rgb(fc[(i * 3 + j * 2) % 7]);
        for (int k = 0; k < 10; k++) {
          m.st = S(c * r.r(.82f, 1.12f), M_PLAIN, .45f);
          m.ball({cx + ((k % 5) - 2) * .078f, y + .07f + r.r(0, .035f), zz + (k / 5 ? .05f : -.05f)}, {.046f, .044f, .046f}, 7, 4);
        }
      }
    decal(m, {-w * .3f, .12f, -.165f}, {w * .6f, 0, 0}, {0, .24f, 0}, tFresh);
    solidBox({x - w * .5f, 0, z - .9f}, {x + w * .5f, CURB + .55f, z - .16f}, SF_WOOD, true);
  }
  void gumball(float x, float z, unsigned c) {
    MB m = mb();
    m.X = mAt({x, CURB, z});
    m.st = S(0x2a2c30, M_METAL, .5f, 0, .4f);
    m.cyl({0, 0, 0}, {0, .04f, 0}, .15f, .13f, 12);
    m.cyl({0, .04f, 0}, {0, .72f, 0}, .025f, .025f, 7, false);
    m.st = S(c, M_CARPAINT, .3f);
    m.roundBox({0, .82f, 0}, {.10f, .11f, .10f}, .02f);
    m.cyl({0, 1.20f, 0}, {0, 1.26f, 0}, .10f, .06f, 14);
    Rng r((int)(x * 9));
    static const unsigned g[] = {0xd8301f, 0xf5c518, 0x1f5fae, 0xf4f0e4, 0x3fae5a, 0xe5186f};
    for (int i = 0; i < 34; i++) {
      m.st = S(g[r.i(6)], M_CARPAINT, .3f);
      vec3 d = r.dir();
      m.ball(vec3{0, 1.05f, 0} + vec3{d.x * .115f, d.y * .11f, d.z * .115f}, {.03f, .03f, .03f}, 6, 4);
    }
    MB gl(&glass);
    gl.X = m.X;
    gl.st = S(0xb0c4c4, M_PANE, .05f);
    gl.ball({0, 1.06f, 0}, {.155f, .15f, .155f}, 14, 9);
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    m.cyl({0, .82f, .10f}, {0, .82f, .125f}, .035f, .035f, 10);
    solid(SOL_CYL, {x, 0, z}, {.13f, 0, .13f}, 0, 0, CURB + 1.26f, CURB + 1.26f, SF_METAL, true);
  }
  void polePennant(float x, float z, float y, float side, int k) {  // festival banner on a lamp post, facing up and down the street
    MB m = mb();
    m.st = S(0x24302c, M_METAL, .5f, 0, .2f);
    for (float q : {y, y + 1.62f}) m.cyl({x, q, z}, {x, q, z + side * .78f}, .018f, .018f, 6);
    for (float s : {-1.f, 1.f}) {
      float a = side > 0 ? .12f : -.72f;
      decal(m, {x + s * .012f, y + .02f, z + (s > 0 ? a + .60f : a)}, {0, 0, s > 0 ? -.60f : .60f}, {0, 1.58f, 0}, tPole[k & 1], 0, {.78f, .78f, .78f});
    }
  }
  // Clothes line: shirts, trousers and a sheet pegged along a sagging cord.
  void laundry(vec3 a, vec3 b, int seed) {
    Rng r(seed);
    auto p = sag(a, b, .35f, 24);
    wire(p, .008f, 0xd8d4c8);
    MB m = mb();
    vec3 d = norm(flat(b - a)), n = norm(cross(d, vec3{0, 1, 0}));
    static const unsigned c[] = {0xe8e4d8, 0x3a5a9a, 0xb83a3a, 0xe0b84a, 0x5a8a6a, 0xe5a0b0, 0x2c2e36, 0x6ab0d0};
    float s = 1, L = len(b - a);
    while (s < L - 1.4f) {
      int k = r.i(3);
      float w = k == 0 ? 1.1f : .62f, h = k == 0 ? 1.0f : k == 1 ? .72f : .95f;
      float t0 = s / L, t1 = (s + w) / L;
      auto top = [&](float u) {
        float t = lerpM(t0, t1, u);
        return lerpM(a, b, t) - vec3{0, .35f * 4 * t * (1 - t), 0};
      };
      m.st = S(c[r.i(8)], M_CLOTH, .9f);
      float ph = r.r(0, 6), sw = r.r(.04f, .16f);
      auto piece = [&](float u0, float u1, float v0, float v1) {
        patch(m, 4, 3, [&](float u, float v) {
          float U = lerpM(u0, u1, u), V = lerpM(v0, v1, v);
          return top(U) - vec3{0, V * h, 0} + n * (V * (sw + .05f * sinf(U * 7 + ph)));
        });
      };
      if (k == 0)
        piece(0, 1, 0, 1);
      else if (k == 1) {
        piece(.2f, .8f, 0, 1);
        piece(0, .2f, .02f, .42f);
        piece(.8f, 1, .02f, .42f);
      } else {
        piece(.15f, .85f, 0, .32f);
        piece(.15f, .47f, .32f, 1);
        piece(.53f, .85f, .32f, 1);
      }
      s += w + r.r(.15f, .5f);
    }
  }
  // Flat artwork on the pavement.
  void groundArt(vec3 c, vec3 r, vec3 u, vec4 uv, float y = .006f) {
    sign({c.x - (r.x + u.x) * .5f, c.y + y, c.z - (r.z + u.z) * .5f}, r, u, uv, 0, {.92f, .92f, .92f});
  }

