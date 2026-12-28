  // Permanent shops have their own graphic language. All 24 panels use their
  // original 512 x 96 cells, including the copies in broken-open shop interiors.
  static void streetLettering(Paint &p,int i,const char *brand,const char *service){
    int d=i/2;
    constexpr unsigned ink[]={0x0d1524,0x27061e,0x271812,0x211c19,0x312438,0x0a2335,
                              0x0d2823,0x172b3b,0x062b32,0x1e2330,0x221b19,0x12192e};
    constexpr unsigned accent[]={0xffd18c,0xff427f,0xffac43,0xff7843,0xffbb95,0xabebff,
                                 0xc3ef7b,0xffbb57,0x3dfadc,0xff6249,0xff8438,0xc0adff};
    bool pale=i%2&&(d==4||d==5||d==7||d==10);
    unsigned paper=0xfff0d7,bg=pale?accent[d]:ink[d],fg=pale?ink[d]:i%2?hFill[d]:accent[d],small=pale?ink[d]:paper;
    p.all(bg);
    const char *font=F_COND;
    if(d==DS_SPIRE_CORE){
      font=F_COPPER;
      for(int j=0;j<3;j++){
        float x=47+19.f*(j-1),h=j==1?85.f:69.f;
        p.poly(fg,{{x-7,18},{x-7,h-14},{x+7,h},{x+7,18}});
      }
      p.fill(fg,91,14,2,68);p.fill(fg,102,4,392,1);
    }else if(d==DS_LANTERN_ROW){
      font=i%2?F_BRUSH:F_IMPACT;
      p.ring(fg,48,48,33,4);
      p.poly(small,{{50,76},{29,43},{45,43},{41,21},{68,57},{52,57}});
      for(int j=0;j<5;j++)p.disc(j%2?fg:paper,494,16+j*16,3);
      p.fill(fg,104,4,367,3);
    }else if(d==DS_LOWMARKET){
      font=F_ROCK;
      p.disc(fg,48,49,36);p.disc(bg,48,49,31);
      p.disc(fg,48,45,24,18);p.fill(bg,23,45,50,21);
      p.fill(fg,38,24,20,3);
      for(int j=0;j<3;j++){
        int x=38+j*10;
        p.line(small,x,52,x-2,60,3);p.line(small,x-2,60,x+1,68,3);
      }
      for(int j=0;j<3;j++)p.fill(fg,485+j*7,8,4,80);
    }else if(d==DS_RUSTLINE||d==DS_CINDERFIELDS){
      font=F_IMPACT;
      if(d==DS_RUSTLINE){
        p.ring(fg,49,48,22,10);
        for(int j=0;j<8;j++){
          float a=j*TAU/8;
          p.line(fg,49+cosf(a)*24,48+sinf(a)*24,49+cosf(a)*32,48+sinf(a)*32,11);
        }
      }else{
        p.poly(fg,{{48,84},{80,47},{67,18},{28,18},{18,40}});
        p.poly(bg,{{49,55},{61,31},{54,16},{37,16},{34,33}});
      }
      for(int j=0;j<4;j++)p.line(fg,404+22*j,10,416+22*j,25,9);
    }else if(d==DS_STACKS){
      font=F_ROCK;
      for(int j=0;j<4;j++)p.fill(fg,18+j%2*34,16+j/2*34,29,29);
      p.fill(bg,28,58,8,18);p.fill(bg,62,20,8,18);
      p.fill(fg,490,0,9,96);
    }else if(d==DS_GLASSWORKS){
      font=F_HELV;
      p.ring(fg,48,48,32,3);p.disc(fg,48,48,8);
      for(int j=0;j<4;j++){
        float a=j*PI*.5f;
        p.line(fg,48+cosf(a)*19,48+sinf(a)*19,48+cosf(a)*39,48+sinf(a)*39,4);
      }
      for(int j=0;j<7;j++)p.fill(fg,422+j*11,8,2,j%2?9:18);
    }else if(d==DS_GREENHOLLOW){
      font=F_COPPER;
      p.disc(fg,33,57,15,20);p.disc(fg,63,45,14,15);
      p.line(fg,50,17,50,50,4);
      p.line(bg,28,66,50,30,3);p.line(bg,68,50,52,30,3);
      p.fill(fg,105,4,379,2);
    }else if(d==DS_BLACKWATER){
      font=F_IMPACT;
      for(int j=0;j<3;j++)p.fill(fg,14+23*j,48,20,14+j%2*13);
      p.poly(fg,{{12,43},{87,43},{70,23},{26,23}});
      p.fill(fg,13,14,71,4);
      for(int j=0;j<12;j++)p.fill(fg,426+j*6,7,j%2?4:2,18);
    }else if(d==DS_SPAN){
      for(int j=0;j<3;j++){
        float u=j*22+14;
        p.line(fg,u,21,u+20,48,8);p.line(fg,u+20,48,u,75,8);
      }
      p.frame(fg,4,3);
    }else{
      font=d==DS_CURRENT?F_FUTURA:F_ROCK;
      if(d==DS_CURRENT){
        p.ring(fg,48,56,28,5);p.disc(fg,48,56,9);
      }else{
        p.disc(fg,48,59,25);p.fill(bg,23,53,50,14);p.fill(fg,46,53,4,14);
      }
      for(int j=0;j<2;j++)for(int k=0;k<6;k++){
        float x=k*12+12,y=14+j*11;
        p.line(fg,x,y+k%2*6,x+12,y+(1-k%2)*6,4);
      }
      for(int j=0;j<5;j++)p.fill(fg,488,j*18+8,j%2?8:17,4);
    }
    p.text(brand,font,53,105,59,fg,369,-1);
    p.text(service,F_HELV,17,106,17,small,290,-1);
  }

  // Street equipment stays embedded in its owning facade. No new solid,
  // RNG draw, shop entrance or parked-car slot. The 60 cm recess allowance
  // follows the existing planters and jambs, leaving all kerb routes open.
  void streetWindow(MB m,int d,int key,float x,float width){
    const float side=key%2?1.f:-1.f;
    m.X=m.X*mTrans({x+side*width*.306f,0,0});
    const auto iron=S(0x243144,M_METAL,.37f,0,.62f),alloy=S(0xabb9bd,M_STEEL,.32f,0,.87f),
               gold=S(0xbd8d4a,M_METAL,.27f,0,.74f),lime=S(hKey[d],M_GLOW,.31f,.37f),
               warm=S(hFill[d],M_GLOW,.38f,.37f),rust=S(0x834528,M_STEEL,.48f,0,.57f);
    auto panel=[&](Finish f,float u,float y,float z,float a,float b,float c){
      m.st=f;m.box({u,y,z},{a,b,c},16);
    };
    auto dial=[&](float u,float y,float z,float r){
      m.st=iron;m.cyl({u,y,z-.076f},{u,y,z},r,r,10);
      m.st=S(0xe9f9e7,M_GLOW,.41f,.19f);m.cyl({u,y,z},{u,y,z+.016f},r*.82f,r*.82f,10);
      m.st=iron;wBeam(m,{u,y,z+.024f},{u+.27f*r,y+.62f*r,z+.024f},.011f,.011f);
    };
    switch(d){
      case DS_SPIRE_CORE: {
        // Travertine exchange terminal flanked by polished brass rails.
        panel(S(0x736b65,M_STONE,.29f,0,.7f),0,1.29f,.22f,.77f,1.28f,.18f);
        panel(iron,0,1.39f,.39f,.54f,.73f,.075f);
        for(float t:{-1.f,1.f})panel(gold,t*.68f,1.3f,.412f,.03f,1.26f,.017f);
        decal(m,{-.46f,1.57f,.476f},{.92f,0,0},{0,.17f,0},hTrade[key&1],.35f);
        panel(warm,0,.91f,.484f,.22f,.017f,.018f);
        for(int i=0;i<6;i++)panel(i<4?lime:warm,-.29f+.11f*i,1.23f+.018f*i,.473f,.035f,.043f+.018f*i,.01f);
        break;
      }
      case DS_LANTERN_ROW: {
        // Red velvet ticket hatch in a lacquer surround.
        panel(S(0x681133,M_CLOTH,.67f),0,1.29f,.21f,.76f,1.27f,.15f);
        panel(iron,0,1.64f,.35f,.58f,.52f,.075f);
        panel(S(0x331330,M_WINDOW,.16f,.12f),0,1.68f,.432f,.505f,.4f,.02f);
        panel(gold,0,1.07f,.39f,.69f,.05f,.24f);
        panel(warm,0,1.01f,.618f,.68f,.018f,.018f);
        for(float t:{-1.f,1.f})for(int i=0;i<6;i++)panel(i%2?lime:warm,t*.673f,1.29f+.19f*i,.374f,.037f,.037f,.024f);
        break;
      }
      case DS_LOWMARKET: {
        // Tiered bamboo steamers and stacks of glazed bowls.
        auto oak=S(0xb87133,M_WOOD,.65f);
        panel(S(0x4f3121,M_WOOD,.64f),0,.41f,.32f,.92f,.41f,.27f);
        panel(lime,0,.76f,.597f,.91f,.022f,.012f);
        for(int k=-1;k<=1;k++){
          int n=k==1?4:k==0?2:3;
          for(int j=0;j<n;j++){
            vec3 a{.53f*k,.837f+j*.14f,.382f};
            m.st=k==1?S(0xe5ded0,M_TILE,.22f):oak;
            m.cyl(a,a+vec3{0,.13f,0},k==1?.105f:.219f,.225f,9);
          }
        }
        break;
      }
      case DS_RUSTLINE: {
        // Tyre service. Stamped steel wheel with an exposed orange hub.
        panel(S(0x743c2d,M_BRICK,.78f),0,1.33f,.197f,.89f,1.32f,.14f);
        m.st=S(0x1b1b20,M_RUBBER,.78f);m.cyl({0,1.53f,.31f},{0,1.53f,.5f},.56f,.56f,16);
        m.st=alloy;m.cyl({0,1.53f,.5f},{0,1.53f,.54f},.374f,.374f,16);
        for(int i=0;i<6;i++){
          float a=i*TAU/6;
          vec3 b{cosf(a)*.247f,1.53f+sinf(a)*.247f,.54f};
          m.st=iron;m.cyl(b,b+vec3{0,0,.015f},.078f,.078f,6);
        }
        m.st=lime;m.cyl({0,1.53f,.54f},{0,1.53f,.59f},.121f,.107f,10);
        panel(iron,0,.5f,.38f,.75f,.2f,.09f);panel(warm,0,.55f,.49f,.65f,.033f,.025f);
        break;
      }
      case DS_STACKS: {
        // Glazed community notice box, paper posted behind the glass.
        panel(S(0x734834,M_WOOD,.74f),0,1.55f,.254f,.96f,.63f,.107f);
        for(int i=0;i<6;i++){
          float a=(i%3-1)*.566f,y=.35f*(i/3)+1.325f;
          panel(S(i==1?0x83aacc:i==4?0xed9257:0xf9ddbc,M_PLY,.68f,.05f),a,y,.38f,.227f,.159f,.014f);
          panel(iron,a-.035f,y+.077f,.4f,.151f,.018f,.009f);
        }
        panel(iron,0,2.2f,.313f,.99f,.065f,.2f);panel(warm,0,2.13f,.46f,.84f,.018f,.024f);
        break;
      }
      case DS_GLASSWORKS: {
        // Sample transfer station. Paired cryo cylinders behind a ceramic hood.
        panel(S(0xb3cad5,M_TILE,.23f,0,.75f),0,1.38f,.235f,.794f,1.35f,.179f);
        panel(iron,0,1.47f,.424f,.58f,.78f,.066f);
        for(float s:{-1.f,1.f}){
          vec3 a{s*.24f,1.02f,.501f};
          m.st=s<0?lime:warm;m.cyl(a,a+vec3{0,.84f,0},.123f,.123f,9);
          for(float y:{.98f,1.88f})panel(alloy,a.x,y,.513f,.153f,.07f,.127f);
        }
        panel(lime,0,2.48f,.433f,.48f,.027f,.017f);
        break;
      }
      case DS_GREENHOLLOW: {
        // Stacked propagation tubes high enough to clear the existing planters.
        for(int j=0;j<2;j++){
          panel(S(0x714730,M_WOOD,.68f),0,1.65f+.55f*j,.35f,.94f,.065f,.25f);
          for(int k=-2;k<=2;k++){
            vec3 foot{k*.335f,1.72f+j*.55f,.425f};
            m.st=S(0x2d5947,M_METAL,.55f);m.cyl(foot,foot+vec3{0,.21f,0},.102f,.136f,6);
            m.st=S((k+j)%2?0x97be53:0x459560,M_LEAF,.61f,.042f);
            m.ball(foot+vec3{0,.264f,0},{.17f,.142f,.14f},5,3);
          }
        }
        panel(warm,0,2.719f,.411f,.92f,.021f,.1f);
        break;
      }
      case DS_BLACKWATER: {
        // Dock scale with a yellow hazard bumper and an inspection barcode.
        panel(iron,0,1.16f,.26f,.7f,1.13f,.17f);
        panel(S(0xd67a24,M_STEEL,.51f,0,.43f),0,.57f,.447f,.72f,.29f,.108f);
        for(int i=0;i<12;i++)panel(i%3?alloy:warm,.098f*i-.54f,1.42f,.448f,i%2?.02f:.034f,.19f,.018f);
        panel(lime,0,2.07f,.448f,.48f,.042f,.019f);
        for(float s:{-1.f,1.f})panel(iron,.44f*s,.57f,.564f,.119f,.167f,.034f);
        break;
      }
      case DS_CURRENT: case DS_CINDERFIELDS: {
        auto pipe=d==DS_CURRENT?S(0x1d7f84,M_METAL,.36f,0,.6f):rust;
        panel(iron,0,1.27f,.159f,.69f,1.26f,.16f);
        for(float s:{-1.f,1.f}){
          float u=.33f*s;
          m.st=pipe;m.cyl({u,0,.41f},{u,2.52f,.41f},.124f,.124f,8);
          for(float y:{.45f,2.14f})panel(s<0?lime:warm,u,y,.419f,.161f,.061f,.147f);
          if(d==DS_CURRENT)panel(lime,u,1.f+s*.22f,.564f,.024f,.5f+s*.19f,.012f);
          else dial(u,1.56f,.55f,.233f);
        }
        break;
      }
      case DS_DROWNED_QUARTER: {
        panel(S(0x524b49,M_WOOD,.72f),0,1.45f,.253f,.718f,.786f,.171f);
        for(int j=0;j<12;j++){
          auto at=[](int k){float a=TAU*k/12;return vec3{cosf(a)*.479f,1.45f+sinf(a)*.479f,.528f};};
          m.st=j%3?S(0xe5592c,M_RUBBER,.59f):S(0xffefd4,M_GLOW,.52f,.13f);
          m.cyl(at(j),at(j+1),.101f,.101f,6,false);
        }
        panel(warm,0,2.29f,.46f,.66f,.037f,.06f);
        break;
      }
    }
  }

  // Vary the finish of the entire shop cornice, not just its lamp colour.
  // This section, and the large profile of the special fittings below,
  // remain part of the building in both streaming tiers.
  static Finish streetCornice(int d,unsigned v){
    switch(d){
      case DS_SPIRE_CORE:return S(v?0x202633:0x151d27,M_STONE,.19f,0,.79f);
      case DS_LANTERN_ROW:return S(v?0x571537:0x431624,M_METAL,.24f,0,.46f);
      case DS_LOWMARKET:return S(v?0x683b2b:0x4c362c,M_WOOD,.55f);
      case DS_RUSTLINE:return S(v?0x894627:0x73402b,M_STEEL,.49f,0,.48f);
      case DS_STACKS:return S(v?0x7d685e:0x746e6c,M_CONCRETE,.71f,0,.39f);
      case DS_GLASSWORKS:return S(v?0xabbdcc:0x8eabb6,M_TILE,.23f,0,.75f);
      case DS_GREENHOLLOW:return S(v?0x735132:0x915e35,M_WOOD,.62f);
      case DS_BLACKWATER:return S(v?0x455b70:0x874731,M_CORRUGATE,.67f,0,.38f);
      case DS_CURRENT:return S(v?0x186761:0x235975,M_TILE,.36f,0,.25f);
      case DS_CINDERFIELDS:return S(v?0x735449:0x4c4845,M_STEEL,.62f,0,.54f);
      case DS_DROWNED_QUARTER:return S(v?0x625448:0x465167,M_CONCRETE,.74f,0,.83f);
      default:return S(0x243341,M_METAL,.31f,0,.68f);
    }
  }

  // Corner assemblies sit on the shop transom, between the window band and
  // the first tower setback. A projecting sign uses the middle of each bay;
  // keep this relief at the end of the run and off public venue doors.
  void streetCorner(const WWall &w,int d,int seed,float top,bool nr,int bays){
    if(w.w<16 || top<8 || d==DS_SPAN || d>DS_DROWNED_QUARTER)return;
    const unsigned roll=unsigned(seed)*2654435761u;
    if((roll>>25)%5==0)return;
    const bool left=d==DS_STACKS ? !(seed&1) : bool((roll>>19)&1);
    const vec3 anchor=wPt(w,w.w*(left?.5f:bays-.5f)/bays,0,0);
    for(const auto &door:venues)if(len2(anchor-door.wall())<.01f)return;
    const float x=left?1.83f:w.w-1.83f;
    MB m=wAt(w);m.X=m.X*mTrans({x,4.84f,0});
    const auto trim=S(0x253243,M_METAL,.36f,0,.66f),gold=S(0xd0a361,M_METAL,.26f,0,.81f),
               silver=S(0xd0d8d6,M_STEEL,.32f,0,.92f),hazard=S(0xe59032,M_STEEL,.55f,0,.39f),
               orange=S(0x98482c,M_STEEL,.52f,0,.58f),white=S(0xffefd7,M_GLOW,.31f,.42f),
               key=S(hKey[d],M_GLOW,.36f,.51f),fill=S(hFill[d],M_GLOW,.34f,.41f);
    auto block=[&](Finish f,vec3 p,vec3 half){m.st=f;m.box(p,half);};
    auto tube=[&](Finish f,vec3 a,vec3 b,float r,int n=6){m.st=f;m.cyl(a,b,r,r,n,false);};
    auto bar=[&](Finish f,vec3 a,vec3 b,float r){m.st=f;wBeam(m,a,b,r,r);};
    auto ring=[&](Finish f,vec3 c,float r,float t,int n){
      auto point=[&](int i){float a=TAU*i/n;return c+vec3{r*cosf(a),r*sinf(a),0};};
      for(int i=0;i<n;i++)tube(f,point(i),point(i+1),t,5);
    };
    float H=std::min(top-5.22f,9.3f);
    bool bounce=false;
    switch(d){
      case DS_SPIRE_CORE: {
        // Stepped onyx flutes capped by champagne-gold illuminated edges.
        for(int j=-2;j<=2;j++){
          float h=H*(1.f-.15f*abs(j)),z=1.96f-.21f*abs(j);
          block(S(0x1b2533,M_STONE,.23f,0,.88f),{.57f*j,h*.5f,z*.5f},{.276f,h*.5f,z*.5f});
          block(gold,{.57f*j,h*.5f,z+.028f},{.19f,h*.5f,.031f});
          if(nr)block(j==0?key:fill,{.57f*j,h*.5f,z+.068f},{.036f,h*.48f,.019f});
        }
        block(gold,{0,.015f,1.58f},{1.59f,.16f,.46f});
        block(fill,{0,-.153f,1.58f},{1.42f,.015f,.33f});
        bounce=true;
        break;
      }
      case DS_LANTERN_ROW: {
        // Paired lacquer rails and a curled neon heart with two return leads.
        for(float s:{-1.f,1.f}){
          block(trim,{s*.89f,1.44f,.98f},{.087f,.13f,.99f});
          block(trim,{s*.89f,.63f,.99f},{.087f,.1f,1.f});
        }
        block(S(0x370c25,M_METAL,.33f,0,.58f),{0,1.35f,1.96f},{1.52f,1.33f,.124f});
        const vec2 points[]={{0,.31f},{1.08f,1.44f},{1.16f,1.78f},{1.04f,2.1f},{.79f,2.3f},{.44f,2.31f},{.17f,2.16f},{0,1.91f}};
        for(float s:{-1.f,1.f}){
          auto q=[&](vec2 p){return vec3{p.x*s,p.y,2.174f};};
          for(int i=1;i<8;i++){
            tube(i==1?key:fill,q(points[i-1]),q(points[i]),.075f,6);
            if(nr){m.st=i==1?key:fill;m.ball(q(points[i]),{.075f,.075f,.075f},5,3);}
          }
          if(nr)for(int j=0;j<7;j++)block(white,{1.414f*s,.25f+.364f*j,2.103f},{.033f,.033f,.036f});
        }
        bounce=true;
        break;
      }
      case DS_LOWMARKET: {
        // A timber roof over the kitchen. Three staggered rice-paper
        // lanterns, each wrapped with two narrow bands and a short tassel.
        auto oak=S(0x713625,M_WOOD,.59f);
        for(float s:{-1.f,1.f}){
          block(oak,{1.27f*s,2.23f,1.15f},{.08f,.109f,1.24f});
          if(nr)bar(oak,{1.27f*s,.72f,.22f},{1.27f*s,2.22f,1.92f},.069f);
        }
        block(oak,{0,2.3f,2.22f},{1.55f,.13f,.124f});
        for(int j=-1;j<=1;j++){
          float x=j*.901f,y=j?1.24f:.85f;
          tube(trim,{x,y-.88f,2.22f},{x,2.22f,2.22f},.038f,4);
          m.st=j?S(0xff5124,M_GLOW,.5f,.42f):key;
          m.ball({x,y,2.22f},{.372f,.583f,.372f},nr?9:6,nr?6:4);
          if(nr)for(float s:{-1.f,1.f})tube(oak,{x,y+s*.42f,2.22f},{x,y+s*.54f,2.22f},.285f,8);
        }
        bounce=true;
        break;
      }
      case DS_RUSTLINE: {
        // Inspection bay with a trolley hoist and suspended flywheel.
        for(float s:{-1.f,1.f}){
          block(orange,{s*1.17f,2.57f,1.23f},{.144f,.184f,1.23f});
          bar(trim,{s*1.17f,.21f,.31f},{s*1.17f,2.44f,2.21f},.124f);
        }
        block(hazard,{0,2.54f,2.26f},{1.47f,.24f,.21f});
        block(key,{0,2.46f,2.488f},{1.33f,.027f,.032f});
        block(trim,{0,2.35f,2.26f},{.36f,.38f,.34f});
        tube(silver,{0,1.56f,2.26f},{0,1.99f,2.26f},.038f);
        ring(orange,{0,.88f,2.26f},.72f,.132f,nr?14:8);
        if(nr){
          ring(key,{0,.88f,2.391f},.72f,.036f,14);
          for(int i=0;i<5;i++){
            float a=i*TAU/5;
            bar(hazard,{0,.88f,2.26f},{.72f*cosf(a),.88f+.72f*sinf(a),2.26f},.062f);
          }
        }
        break;
      }
      case DS_STACKS: {
        // Two repurposed dishes, independently tilted on a shared mast.
        block(trim,{0,1.27f,1.05f},{.089f,.131f,1.18f});
        tube(trim,{0,-.13f,2.14f},{0,2.73f,2.14f},.07f);
        for(int j=0;j<2;j++){
          float s=j?-1.f:1.f;
          vec3 a{0,.62f+j*1.38f,2.14f},v{s*.36f,.47f,.77f};
          m.st=j?S(0x9d7157,M_STEEL,.57f,0,.52f):silver;
          m.cyl(a,a+v*.31f,.18f,.59f,nr?12:7);
          if(nr){
            tube(trim,a,a+v*.96f,.03f);
            tube(fill,a+v*.76f,a+v*.97f,.073f);
          }
        }
        if(nr){
          float side=left?1.f:-1.f;
          for(float u:{2.13f,7.14f})bar(trim,{u*side,1.77f,0},{u*side,1.77f,1.93f},.046f);
          tube(trim,{2.13f*side,1.78f,1.86f},{7.14f*side,1.78f,1.86f},.021f,4);
          for(int j=0;j<5;j++){
            float u=side*(2.68f+j*.97f);
            m.st=S(j==0?0xc6685b:j==3?0x40678a:0xbda495,M_CLOTH,.73f);
            m.quad({u-.41f,.59f,1.98f},{u+.41f,.54f,2.05f},{u+.45f,1.78f,1.86f},{u-.45f,1.78f,1.86f});
          }
        }
        break;
      }
      case DS_GLASSWORKS: {
        // White ceramic shades with a cyan alignment reticle at the return.
        for(int j=0;j<3;j++){
          float y=j*1.22f;
          block(silver,{0,y,1.13f},{1.545f,.115f,1.2f});
          block(j==1?key:fill,{0,y,2.338f},{1.51f,.041f,.018f});
        }
        block(trim,{0,1.22f,2.39f},{.41f,1.32f,.11f});
        m.st=trim;m.cyl({0,1.22f,2.32f},{0,1.22f,2.56f},.849f,.849f,nr?20:10);
        if(nr)ring(key,{0,1.22f,2.581f},.64f,.033f,18);
        block(white,{0,1.22f,2.59f},{.103f,.353f,.022f});
        block(white,{0,1.22f,2.59f},{.353f,.103f,.022f});
        bounce=true;
        break;
      }
      case DS_GREENHOLLOW: {
        // Timber pergola and descending, staggered banks of flowering vines.
        auto wood=S(0x875838,M_WOOD,.57f);
        for(float s:{-1.f,1.f}){
          bar(wood,{s*1.31f,.31f,.43f},{s*1.31f,2.29f,2.29f},.087f);
          block(wood,{s*1.31f,2.29f,1.2f},{.093f,.108f,1.31f});
        }
        block(wood,{0,2.29f,2.25f},{1.51f,.153f,.24f});
        for(int j=-2;j<=2;j++){
          float x=j*.593f,h=.38f+.3f*((j+int(roll%4)+3)%4);
          m.st=S(j%2?0x659849:0x376b45,M_LEAF,.67f,.023f);
          m.ball({x,2.52f-h,2.32f},{.41f,h+.24f,.43f},nr?7:4,4);
          if(nr){
            m.st=S(j%2?0xf9bd68:0xf5c5b5,M_LEAF,.6f,.12f);
            m.ball({x,2.31f-h,2.72f},{.12f,.134f,.136f},5,3);
          }
        }
        block(fill,{0,-.02f,1.36f},{1.08f,.029f,.161f});
        break;
      }
      case DS_BLACKWATER: {
        // Container doors set vertically over the loading bay, cam locks and
        // individual numbering picked out by a long sodium loading lamp.
        block(S(roll&2?0x255569:0x9b4424,M_CORRUGATE,.57f,0,.46f),{0,1.31f,1.16f},{1.44f,1.31f,1.21f});
        for(float s:{-1.f,1.f}){
          block(hazard,{0,1.31f+1.23f*s,2.42f},{1.52f,.119f,.13f});
          if(nr)for(float j:{.23f,1.21f}){
            tube(silver,{s*j,.13f,2.433f},{s*j,2.46f,2.433f},.054f);
            block(trim,{s*j,.61f,2.48f},{.178f,.046f,.06f});
          }
        }
        decal(m,{.29f,1.31f,2.4f},{.84f,0,0},{0,.84f,0},hUnit[(roll>>24)%4],.27f);
        block(key,{0,-.047f,2.42f},{1.32f,.022f,.1f});
        bounce=true;
        break;
      }
      case DS_CURRENT: {
        // Canal circulation riser and a backlit inspection wheel.
        auto enamel=S(0x277373,M_METAL,.35f,0,.57f);
        for(float s:{-1.f,1.f}){
          tube(enamel,{.92f*s,.14f,0},{.92f*s,.14f,1.97f},.23f,8);
          tube(enamel,{.92f*s,.14f,1.97f},{.92f*s,2.42f,1.97f},.23f,8);
          tube(enamel,{.92f*s,2.42f,1.97f},{.92f*s,2.42f,0},.23f,8);
          if(nr)for(float y:{.36f,2.21f})tube(fill,{.92f*s,y,1.97f},{.92f*s,y+.089f,1.97f},.254f,9);
        }
        tube(enamel,{-.92f,1.1f,1.97f},{.92f,1.1f,1.97f},.2f,9);
        tube(trim,{0,1.1f,1.97f},{0,1.1f,2.41f},.18f,8);
        ring(key,{0,1.1f,2.41f},.61f,.07f,nr?14:8);
        if(nr)for(int j=0;j<3;j++){
          float a=j*TAU/3;
          tube(gold,{0,1.1f,2.41f},{.61f*cosf(a),1.1f+.61f*sinf(a),2.41f},.044f);
        }
        break;
      }
      case DS_CINDERFIELDS: {
        // Finned heat exchanger in front of the insulated steam main.
        for(float s:{-1.f,1.f}){
          block(trim,{0,1.26f+s*1.18f,1.36f},{1.47f,.144f,1.41f});
          block(hazard,{0,1.26f+s*1.18f,2.79f},{1.44f,.108f,.041f});
        }
        for(int j=-2;j<=2;j++){
          float x=.535f*j;
          tube(orange,{x,.13f,2.46f},{x,2.41f,2.46f},.211f,nr?8:5);
          if(nr)for(float y:{.39f,2.f})tube(silver,{x,y,2.46f},{x,y+.136f,2.46f},.223f,8);
        }
        block(key,{0,-.08f,2.34f},{1.31f,.035f,.15f});
        bounce=true;
        break;
      }
      case DS_DROWNED_QUARTER: {
        // Timber davit carrying a drying net, salvage float and marker light.
        auto wood=S(0x705543,M_WOOD,.74f);
        for(float s:{-1.f,1.f}){
          block(wood,{s*1.36f,2.42f,1.32f},{.09f,.12f,1.34f});
          bar(wood,{s*1.36f,.07f,.57f},{s*1.36f,2.34f,2.49f},.081f);
        }
        block(wood,{0,2.42f,2.42f},{1.51f,.094f,.095f});
        m.st=S(0x648387,M_FENCE,.68f);
        m.quad({-1.13f,.31f,2.37f},{.61f,.85f,2.38f},{.61f,2.41f,2.4f},{-1.13f,2.41f,2.4f});
        tube(trim,{.97f,.45f,2.45f},{.97f,2.45f,2.45f},.043f,5);
        m.st=S(0xd87545,M_RUBBER,.53f);m.ball({.97f,1.02f,2.45f},{.26f,.53f,.26f},nr?8:5,5);
        tube(fill,{.97f,.94f,2.45f},{.97f,1.07f,2.45f},.27f,9);
        if(nr)for(int j=0;j<5;j++){
          m.st=j%2?fill:key;
          m.ball({-1.13f+.435f*j,.31f+.135f*j,2.4f},{.085f,.085f,.085f},5,3);
        }
        break;
      }
    }
    if(nr&&bounce){
      auto color=d==DS_SPIRE_CORE?hFill[d]:hKey[d];
      lights.push_back({wPt(w,x,4.48f,2.28f),rgb(color)*4.8f,9,{0,-1,.0f},.66f,w.r*.69f,false,.53f});
    }
  }

  // The Span has no shop plots. Build the station around its surveyed
  // overheads. The two lane centres match RoadMap::run on the causeway.
  void streetInspection(MB m,float x,bool nr){
    m.X=m.X*mTrans({x,0,0});
    const auto steel=S(0x465063,M_STEEL,.42f,0,.65f),dark=S(0x0d1524,M_METAL,.37f,0,.68f),
               red=S(0xff372a,M_GLOW,.4f,.55f),ivory=S(0xfff0d7,M_GLOW,.38f,.46f);
    for(float side:{-1.f,1.f}){
      // A sealed observation cab, mast and sloped windscreen.
      float z=side*16.1f;
      m.st=steel;m.box({0,17.91f,z},{1.91f,1.52f,3.93f});
      m.st=dark;m.box({0,19.5f,z},{2.47f,.2f,4.4f});
      m.st=red;m.box({0,19.53f,z},{2.49f,.048f,4.43f});
      m.st=steel;m.cyl({0,19.5f,z},{0,25.4f,z},.141f,.06f,7);
      m.st=red;m.cyl({0,25.1f,z},{0,25.69f,z},.153f,.123f,7);
      for(float t:{-1.f,1.f}){
        m.st=S(0x89b7ce,M_WINDOW,.17f,.26f);
        m.quad({t*1.94f,17.4f,z+t*3.77f},{t*1.94f,17.4f,z-t*3.77f},
               {t*2.35f,19.34f,z-t*3.77f},{t*2.35f,19.34f,z+t*3.77f});
        if(nr)for(int k=-3;k<=3;k++){
          m.st=dark;wBeam(m,{t*1.96f,17.4f,z+1.23f*k},{t*2.37f,19.34f,z+1.23f*k},.062f,.059f);
        }
        m.st=steel;
        wBeam(m,{t*1.38f,16.3f,z+side*2.42f},{t*1.38f,24.f,side*23.2f},.23f,.25f);
      }
      // Two downward lane arrows facing approaching traffic. The opposite
      // carriageway retains red crossbars. No extra columns touch the road.
      for(float z0:{-6.35f,-2.35f,2.35f,6.35f}){
        m.st=dark;m.box({side*1.39f,13.55f,z0},{.22f,1.13f,1.66f});
        bool inbound=side*z0<0;
        m.st=inbound?S(0x52ffbf,M_GLOW,.32f,.59f):red;
        for(float t:{-1.f,1.f})wBeam(m,{side*1.66f,14.01f,z0+t*.77f},
                                       {side*1.66f,12.92f,z0-(inbound?0.f:t*.77f)},.094f,.109f);
        if(nr){
          m.st=steel;m.box({side*1.83f,14.69f,z0},{.41f,.082f,1.79f});
          m.st=ivory;m.box({side*2.19f,14.67f,z0},{.09f,.043f,1.36f});
        }
      }
      m.st=steel;m.box({side*1.2f,20.8f,0},{.19f,.17f,12.21f});
      if(nr)for(int j=0;j<12;j++){
        m.st=steel;wBeam(m,{side*1.16f,j%2?18.83f:20.81f,-12.f+2*j},
                            {side*1.16f,j%2?20.81f:18.83f,-10.f+2*j},.082f,.094f);
      }
      m.st=dark;m.box({side*1.33f,20.2f,0},{.16f,1.18f,6.34f});
      decal(m,{side*1.52f,19.16f,6.13f*side},{0,0,-12.26f*side},{0,2.06f,0},hTrade[side>0?18:19],.36f);
    }
  }
