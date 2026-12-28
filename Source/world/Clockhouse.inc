// Old Town. Lintel courses and slate hips on the warehouse streets. The faces of
// the four-sided civic clock are printed from a single drawing, stopped at eight.
  void oldHouse(const Poly &p,int seed,bool nr){
    const unsigned brick[]={0x844838,0x68423a,0x9d8b72,0x805645,0x614741,0x92816d};
    float h=10.4f+3.18f*(seed%4);
    auto part=beginStructure(p,h+2.6f);
    wMass(p,0,h,wStyle(seed%2?0:6,brick[seed%6]),seed,nr,WM_CORNICE|WM_PLAINTOP,0xa39178);
    auto stone=S(0xab9982,M_STONE,.68f,0,.91f),cap=S(0x35615a,M_METAL,.42f,0,.53f);
    auto roof=S(seed%2?0x293740:0x35504b,M_ROOF,.63f);
    auto m=mb();
    auto q=insetPoly(p,[](vec2){return 2.4f;});
    for(auto &w:wWalls(p)){
      vec3 a=w.o+vec3{0,h,0},b=a+w.r*w.w;
      vec3 c=b+(w.n+w.r)*-2.4f+vec3{0,2.65f,0},d=a+(w.r-w.n)*2.4f+vec3{0,2.65f,0};
      m.st=roof;m.quad(a,b,c,d);
      wBelt(w,4.14f,.29f,.42f,stone);
      if(!nr)continue;
      m.st=cap;m.cyl(a,d,.084f,.075f,6);
      wPiers(w,4.32f,h-1.6f,7.2f,.155f,.22f,stone);
      m.st=cap;m.cyl(wPt(w,.48f,0,.21f),wPt(w,.48f,h,.21f),.081f,.094f,7);
      quayBay(w,true,seed+int(w.n.x*4+w.n.z*7),nr);
      if(seed%9==0&&w.n.z>0){
        float width=std::min(w.w*.64f,12.f);
        wBoard(w,(w.w-width)*.5f,4.9f,width,width*.69f,quaySun,.63f,nr,.53f);
      }
    }
    padPoly(q,h+CURB+2.65f,roof,cap,0);
    for(float side:{-3.f,3.f}){
      vec3 c=hCentre(p);c.y=h+CURB+2.65f;c.x+=side;
      m.st=S(0x603e39,M_BRICK);m.box(c+vec3{0,.74f,0},{.52f,.83f,.78f});
      m.st=stone;m.box(c+vec3{0,1.52f,0},{.64f,.112f,.89f});
      if(nr)for(float z:{-.39f,.39f}){m.st=cap;m.cyl(c+vec3{0,1.62f,z},c+vec3{0,2.19f,z},.21f,.173f,8);}
    }
    finishStructure(part);
  }

  void oldClock(bool nr){
    auto m=mb();
    const vec3 o{-900,CURB,235},up{0,1,0};
    auto p=wRect(-905,-895,230,240);
    auto frame=beginStructure(p,41);
    auto stone=S(0xa69072,M_STONE,.78f,0,.74f),soot=S(0x514139,M_BRICK,.8f),
      gilt=S(0xc59a4c,M_METAL,.29f,.055f,.79f),patina=S(0x326059,M_METAL,.42f,0,.68f),
      amber=S(0xffc270,M_GLOW,.28f,.88f);
    wMass(p,0,29,soot,3,nr,WM_PLAINTOP);
    for(auto w:wWalls(p)){
      auto f=wAt(w);
      for(float y:{.38f,6.6f,7.1f,19.f,20.f,28.5f})wBelt(w,y,.38f,.46f,stone);
      for(float x:{.36f,9.64f}){
        f.st=stone;f.box({x,14.4f,.12f},{.48f,14.42f,.38f});
        // Both neighbouring elevations meet the same corner pinnacle.
        if(x<1){
          f.st=stone;f.cyl({0,28.42f,0},{0,29.61f,0},1.06f,.89f,8);
          f.st=patina;f.cyl({0,29.61f,0},{0,34,0},.96f,.03f,8);
          f.st=gilt;f.cyl({0,33.6f,0},{0,34.87f,0},.119f,.012f,8);
          f.ball({0,34.04f,0},{.175f,.175f,.175f},8,5);
        }
        if(nr){
          f.st=gilt;f.box({x,12.4f,.54f},{.07f,5.67f,.065f});
          for(int k=0;k<8;k++){
            float y=.68f+ k*.732f;
            f.st=stone;f.box({x,y,.42f},{k%2?.54f:.73f,.341f,.209f},16);
          }
          for(float y:{6.75f,7.36f,18.86f,20.f,28.7f}){
            f.st=stone;f.box({x,y,.34f},{.73f,.22f,.43f},16);
            f.st=gilt;f.box({x,y+.12f,.437f},{.69f,.038f,.35f},16);
          }
        }
      }
      f.st=gilt;f.cyl({5,24.3f,.03f},{5,24.3f,.52f},4.18f,4.06f,32);
      decal(f,{1.14f,20.44f,.56f},{7.72f,0,0},{0,7.72f,0},quayDial,.31f);
      if(nr){
        // Turned bezel, enamel spandrels, twelve bosses and a raised arbor.
        auto dial=[&](int i,float r,float z){return vec3{5+r*sinf(i*TAU/60),24.3f+r*cosf(i*TAU/60),z};};
        for(int i=0;i<60;i++){
          f.st=patina;f.cyl(dial(i,3.98f,.54f),dial(i+1,3.98f,.54f),.193f,.193f,6,false);
          f.st=gilt;f.cyl(dial(i,3.73f,.653f),dial(i+1,3.73f,.653f),.061f,.061f,6,false);
          if(i%5==0)f.ball(dial(i,3.98f,.692f),{.156f,.156f,.16f},8,5);
        }
        f.st=S(0x291e1a,M_METAL,.31f,0,.62f);
        wBeam(f,dial(0,-.4f,.618f),dial(0,2.95f,.618f),.053f,.103f);
        wBeam(f,dial(40,-.4f,.688f),dial(40,1.94f,.688f),.061f,.14f);
        f.st=gilt;f.cyl({5,24.3f,.6f},{5,24.3f,.81f},.312f,.17f,12);
        for(float y:{6.94f,19.5f,28.79f}){
          f.st=patina;f.box({5,y,.28f},{5,.205f,.47f},16);
          f.st=gilt;f.box({5,y-.162f,.745f},{5,.038f,.061f},16);
          for(int k=0;k<13;k++){
            f.st=stone;f.box({1.22f+.63f*k,y-.299f,.395f},{.114f,.15f,.247f},16);
          }
        }
      }
      for(int k=0;k<3;k++){
        float x=2.44f+k*2.56f;
        f.st=stone;f.box({x,13.07f,.13f},{1.07f,5.39f,.13f});
        f.st=patina;f.box({x,12.97f,.28f},{.94f,5.09f,.033f});
        f.st=amber;f.box({x,13.01f,.32f},{.51f,4.82f,.02f});
        if(nr){
          f.st=gilt;for(float a:{-.3f,0.f,.3f})f.box({x+a,13.06f,.37f},{.044f,4.88f,.05f});
          for(int i=0;i<8;i++)f.box({x,8.5f+i*1.27f,.38f},{.72f,.06f,.06f});
        }
      }
      f.st=patina;f.box({5,2.7f,.27f},{2.84f,2.72f,.29f});
      f.st=gilt;f.box({5,2.47f,.59f},{.05f,2.39f,.061f});
      if(nr)for(float s:{-1.f,1.f}){
        float u=5+s*3.23f;
        f.st=stone;f.cyl({u,0,.361f},{u,4.9f,.361f},.397f,.319f,12);
        for(float y:{.43f,4.25f}){
          f.st=gilt;f.cyl({u,y,.361f},{u,y+.19f,.361f},.46f,.43f,12);
        }
        f.st=S(0x39211b,M_WOOD,.54f);
        f.box({5+s*1.418f,2.3f,.59f},{1.252f,2.22f,.069f},16);
        for(int k=0;k<3;k++){
          f.st=gilt;f.box({5+s*1.418f,.796f+k*1.443f,.671f},{1.102f,.639f,.039f},16);
          f.st=patina;f.box({5+s*1.418f,.796f+k*1.443f,.711f},{1.009f,.538f,.041f},16);
        }
        f.st=gilt;f.cyl({5+s*.513f,1.03f,.823f},{5+s*.513f,1.76f,.823f},.064f,.064f,7);
        for(float y:{1.05f,1.74f})f.cyl({5+s*.513f,y,.739f},{5+s*.513f,y,.853f},.073f,.067f,8);
      }
      f.st=patina;f.box({5,5.64f,.4f},{4.07f,.84f,.403f},16);
      decal(f,{1.04f,4.9f,.85f},{7.92f,0,0},{0,1.48f,0},hPlace[DS_OLD_TOWN],.32f);
      if(nr)lights.push_back({wPt(w,5,4.47f,1.6f),rgb(0xffba70)*11,15,{},0});
    }
    m.st=patina;m.cyl(o+up*29,o+up*32,6.67f,3.8f,8);
    m.st=amber;m.cyl(o+up*32,o+up*34,3.f,3.f,12);
    for(int k=0;k<12;k++){
      vec3 a=o+vec3{cosf(TAU*k/12)*3.1f,32,sinf(TAU*k/12)*3.1f};
      m.st=gilt;m.cyl(a,a+up*2,.24f,.2f,6);
      if(nr){
        vec3 axis{cosf(TAU*k/12),0,sinf(TAU*k/12)};
        m.cyl(o+up*34+axis*4.15f,o+up*42+axis*.16f,.067f,.028f,6,false);
      }
    }
    m.st=patina;m.cyl(o+up*34,o+up*42,4.15f,.16f,12);
    m.st=gilt;m.cyl(o+up*41,o+up*46,.22f,.012f,8);
    m.st=amber;m.cyl(o+up*42,o+up*42.73f,.52f,.29f,10);
    if(nr){
      solidPoly(wRect(-903.8f,-896.2f,231.2f,238.8f),CURB+29,CURB+34,SF_CONCRETE);
      solid(SOL_CYL,o,{2.22f,0,2.22f},0,CURB+34,CURB+40.5f,CURB+40.5f,SF_METAL);
    }
    finishStructure(frame);
    // The surveyor's astrolabe floats above the recirculation pool.
    vec3 c{-900,CURB,264};
    m.st=stone;m.cyl(c,c+up*.62f,3.74f,3.6f,28);
    m.st=S(0x125559,M_WATER,.11f,.07f);m.cyl(c+up*.63f,c+up*.68f,3.28f,3.28f,32);
    m.st=patina;m.cyl(c+up*.68f,c+up*2,.92f,.45f,12);
    if(nr){
      for(float y:{.18f,.61f}){m.st=gilt;hRing(m,c+up*y,3.66f,.069f,42);}
      for(int k=0;k<12;k++){
        vec3 axis{cosf(k*TAU/12),0,sinf(k*TAU/12)};
        vec3 a=c+axis*3.32f+up*.67f;
        m.st=patina;m.cyl(a,a+up*.191f-axis*.23f,.128f,.067f,9);
        // Individual streams end inside the bowl, with no solid or emitter.
        auto at=[&](float t){return a+up*(.19f+3.41f*t*(1-t)-.19f*t)-axis*(.23f+1.47f*t);};
        m.st=S(0x79c6be,M_WATER,.14f,.095f);
        for(int j=0;j<12;j++)m.cyl(at(j/12.f),at((j+1)/12.f),.032f,.032f,5,false);
      }
    }
    for(int j=0;j<3;j++){
      auto ring=[&](float t){return c+up*3.48f+(vec3{cosf(j*1.04f),0,sinf(j*1.04f)}*cosf(t)+up*sinf(t))*(1.68f-.15f*j);};
      m.st=j==1?amber:gilt;
      for(int i=0;i<32;i++)m.cyl(ring(i*TAU/32),ring((i+1)*TAU/32),.077f,.077f,6,false);
    }
    if(nr){
      solid(SOL_CYL,c,{3.68f,0,3.68f},0,0,.78f,.78f,SF_CONCRETE,true);
      solid(SOL_CYL,c,{1.26f,0,1.26f},0,0,4.9f,4.9f,SF_METAL,true);
      emit.push_back({4,c+up*.75f});
      lights.push_back({c+up*2.75f,rgb(0xffbd66)*6.1f,11,{},0});
    }
  }

  void heritageLine(bool nr){
    MB m=mb();auto iron=S(0x232e36,M_STEEL,.33f,0,.75f),gold=S(0xc5a266,M_METAL,.31f,0,.77f),
      coat=S(0x164639,M_CARPAINT,.23f,0,.55f),lit=S(0xffce84,M_GLOW,.32f,.74f);
    // Parked carriage on a dedicated bay, never within the live traffic lanes.
    const vec3 o{-919,CURB,224};
    for(float z:{-.79f,.79f}){
      m.st=iron;m.box(o+vec3{13,.019f,z},{27,.018f,.061f});
      m.st=gold;m.box(o+vec3{13,.043f,z},{27,.006f,.034f});
    }
    for(float x:{-6.f,6.f})for(float z:{-.8f,.8f}){
      m.st=iron;m.cyl(o+vec3{x,.39f,z-.14f},o+vec3{x,.39f,z+.14f},.39f,.39f,12);
    }
    // Rolled vestibules, split windshields, destination cassettes and a
    // continuous barrel roof. Trim follows the same section as the enamel.
    constexpr float end=7.1f;
    m.st=iron;m.box(o+vec3{0,.57f,0},{end,.29f,1.08f});
    m.st=coat;m.box(o+vec3{0,1.08f,0},{end,.61f,1.37f});
    m.st=iron;m.box(o+vec3{0,2.25f,0},{end,.7f,1.29f});
    auto section=[&](float a,float t,float y,float inset){
      return o+vec3{a*(end+(.94f-inset)*cosf(t)),y,(1.37f-inset)*sinf(t)};
    };
    for(float a:{-1.f,1.f}){
      for(int k=0;k<24;k++){
        float t=PI*(k/24.f-.5f),u=t+PI/24;
        auto shell=[&](float h,float r,float y,float q,Finish f){
          auto b=section(a,t,h,r),c=section(a,u,h,r),d=section(a,u,y,q),e=section(a,t,y,q);
          m.st=f;if(a>0)m.quad(c,b,e,d);else m.quad(b,c,d,e);
        };
        shell(.29f,.19f,.53f,0,iron);
        shell(.53f,0,1.56f,0,coat);
        shell(.55f,-.044f,.66f,-.039f,gold);
        shell(1.48f,-.031f,1.57f,-.027f,gold);
        shell(1.56f,0,1.69f,.056f,coat);
        shell(1.69f,.056f,2.71f,.124f,S(0x263336,M_METAL,.12f,0,.49f));
        shell(2.71f,.124f,2.95f,.045f,coat);
        shell(2.92f,-.043f,3.02f,-.043f,gold);
        shell(3.02f,-.043f,3.31f,.42f,iron);
        shell(3.31f,.42f,3.38f,.94f,iron);
        if(nr&&k%6==0){
          m.st=gold;m.cyl(section(a,t,1.57f,-.012f),section(a,t,2.77f,.091f),.034f,.037f,6);
        }
      }
      m.st=iron;m.box(o+vec3{a*7.89f,2.77f,0},{.17f,.226f,.91f});
      decal(m,o+vec3{a*8.07f,2.61f,a*.85f},{0,0,-a*1.7f},{0,.351f,0},quaySign[6],.66f);
      m.st=gold;m.cyl(o+vec3{a*8.03f,1.06f,0},o+vec3{a*8.1f,1.06f,0},.182f,.163f,13);
      for(float z:{-.83f,.83f}){
        vec3 p=o+vec3{a*7.77f,1.12f,z},f={a,0,0};
        m.st=gold;m.cyl(p-f*.14f,p+f*.23f,.23f,.21f,16);
        m.st=iron;m.cyl(p+f*.23f,p+f*.265f,.186f,.167f,16);
        m.st=lit;m.cyl(p+f*.267f,p+f*.285f,.137f,.13f,16);
        if(nr){m.st=iron;m.cyl(o+vec3{7.93f*a,1.7f,z*.31f},o+vec3{7.78f*a,2.48f,z*.89f},.018f,.022f,6);}
      }
    }
    for(int k=0;k<12;k++){
      auto at=[&](int i,float x){float t=PI*(i/12.f-.5f);return o+vec3{x,2.94f+.45f*cosf(t),1.4f*sinf(t)};};
      m.st=iron;m.quad(at(k,-end),at(k+1,-end),at(k+1,end),at(k,end));
    }
    for(float z:{1.f,-1.f}){
      for(int i=0;i<10;i++){
        float x=i*1.41f-6.345f;
        bool door=i==0||i==9;
        if(door){
          m.st=iron;m.box(o+vec3{x,1.57f,z*1.382f},{.663f,1.29f,.041f});
          m.st=gold;m.box(o+vec3{x,.388f,z*1.47f},{.694f,.04f,.144f});
        }
        m.st=S(i%3?0xffca82:0xdf9a5c,M_WINDOW,.23f,.23f);
        m.box(o+vec3{x,door?1.87f:2.24f,z*(door?1.428f:1.295f)},{.591f,door?.83f:.511f,.026f});
        if(nr){m.st=gold;m.box(o+vec3{x,door?1.6f:2.24f,z*(door?1.481f:1.333f)},{.028f,door?1.24f:.54f,.024f});}
      }
      m.st=gold;
      for(float y:{.61f,1.53f,2.96f})m.box(o+vec3{0,y,z*1.37f},{end,.044f,.056f});
      decal(m,o+vec3{-z*1.92f,.692f,z*1.382f},{z*3.84f,0,0},{0,.8f,0},quaySign[6],.41f);
    }
    m.st=iron;m.box(o+vec3{0,3.22f,0},{7.37f,.14f,1.17f});
    for(float x:{-1.f,1.f}){
      m.cyl(o+vec3{x*1.9f,3.27f,0},o+vec3{x*2.91f,4.63f,0},.072f,.072f,6);
      m.cyl(o+vec3{x*2.91f,4.63f,0},o+vec3{0,5.83f,0},.072f,.072f,6);
    }
    for(float x:{-13.f,27.f}){
      m.st=iron;m.cyl(o+vec3{x,0,-1.9f},o+vec3{x,6,-1.9f},.11f,.08f,8);
      m.box(o+vec3{x,5.98f,-.89f},{.11f,.05f,1.26f});
    }
    m.st=iron;m.cyl(o+vec3{-13,5.96f,0},o+vec3{27,5.96f,0},.039f,.039f,5);
    m.st=coat;m.box(o+vec3{0,3.4f,4.7f},{6,.11f,1.38f});
    for(float x:{-5.73f,5.73f}){
      m.st=gold;m.cyl(o+vec3{x,0,5.31f},o+vec3{x,3.4f,5.31f},.084f,.07f,8);
    }
    if(nr){solidBox(o+vec3{-8,.12f,-1.39f},o+vec3{8,3.32f,1.39f},SF_METAL);
      lights.push_back({o+vec3{0,2.72f,2},rgb(0xffae51)*6.5f,11,{},0});}
  }
