// The Cut. The ground level stays on the raised flood slab. Service galleries
// straddle the disused rails. All upper construction belongs to a destructible lot.
  void cutTank(MB &m,vec3 p,float r,float h,bool nr){
    const vec3 up{0,1,0};
    m.st=S(0x794435,M_CORRUGATE,.66f,0,.62f);m.cyl(p,p+up*h,r,r,16);
    m.st=S(0x404552,M_STEEL,.44f,0,.55f);m.cyl(p+up*h,p+up*(h+r*.46f),r*1.14f,.22f,16);
    for(float t:{.06f,.46f,.95f})m.cyl(p+up*(t*h),p+up*(t*h+.13f),r+.064f,r+.064f,16,false);
    if(!nr)return;
    // Keep ladder rungs entirely clear of the wrapped lettering and taps.
    for(float s:{-.32f,.32f})m.cyl(p+vec3{-r-.14f,0,s},p+vec3{-r-.14f,h+.33f,s},.046f,.046f,6);
    for(float y=.22f;y<h+.36f;y+=.38f)m.box(p+vec3{-r-.14f,y,0},{.034f,.026f,.34f});
  }
  void cutHouse(const Poly &p,int seed,bool nr){
    const unsigned patch[]={0x6a483d,0x354956,0x917455,0x484848,0x715249,0x175686,0x86553b};
    const vec3 up{0,1,0};
    vec3 c=hCentre(p);
    int floors=2+seed%5;
    float h=4.4f+floors*3.1f;
    auto part=beginStructure(p,h);
    auto m=mb();
    auto steel=S(0x624a41,M_STEEL,.59f,0,.43f),lamp=S(0xb2eaff,M_GLOW,.31f,1);
    wMass(p,0,4.4f,S(0x645f59,M_CONCRETE,.77f,0,.83f),seed,nr,WM_PLAINTOP);
    wMass(p,4.4f,h,wStyle(2,patch[seed%7]),seed+11,nr,WM_PLAINTOP);
    for(auto w:wWalls(p)){
      int index=seed+int(w.n.x*4+w.n.z*7);
      quayBay(w,false,index,nr);
      auto f=wAt(w);
      int n=std::max(2,int(w.w/6.1f));
      float step=w.w/n;
      for(int j=0;j<floors;j++){
        float y=4.38f+3.1f*j;
        int k=(index+3*j)%n;
        float a=(k+.5f)*step;
        f.st=S(patch[(index+j*17)%7],M_CORRUGATE,.64f,0,.31f);
        f.box({a,y+1.54f,.43f},{.48f*step,1.51f,.54f},16);
        f.st=steel;f.box({a,y+3.03f,.63f},{.52f*step,.098f,.75f});
        f.st=S(j%2?0x35312c:0xed995d,M_WINDOW,.35f,j%2?.014f:.27f);
        f.box({a,y+1.74f,1.015f},{.285f*step,.546f,.067f},16);
        if(!nr)continue;
        f.st=steel;f.box({a,y+1.74f,1.092f},{.061f,.56f,.039f});
        if((index+j)%2==0){
          f.st=S(j%3?0x1d548c:0x903c25,M_CLOTH,.68f);
          f.quad({a-step*.41f,y+2.55f,1.02f},{a-step*.46f,y+2.24f,2.1f},
                 {a+step*.46f,y+2.07f,2.1f},{a+step*.41f,y+2.55f,1.02f});
        }
      }
      if(nr){
        f.st=steel;
        for(float t:{.42f,.69f})f.cyl({t,0,.26f},{t,h+.4f,.26f},.099f,.099f,6);
        for(float x:{1.22f,w.w-1.22f})f.box({x,5.32f,1.34f},{.05f,.91f,.05f});
        f.box({w.w*.5f,6.17f,1.34f},{w.w*.5f,.046f,.055f});
        f.box({w.w*.5f,4.45f,.69f},{w.w*.5f,.083f,.8f});
        quayWire(f,{1,7.23f,1.5f},{w.w-1,7.14f,1.54f},.83f,false,true);
        f.st=lamp;f.box({w.w*.5f,4.36f,1.38f},{1.08f,.041f,.062f});
        if(index%5==1)wBoard(w,1.7f,8.5f,7,4.8f,quaySun,.24f,nr,1.31f);
      }
    }
    c.y=CURB+h;
    m.st=S(0x3b5660,M_CORRUGATE,.57f,0,.4f);m.box(c+vec3{-3,1.29f,0},{2.77f,1.29f,3.8f});
    m.st=steel;m.box(c+vec3{-3,2.64f,0},{3.1f,.087f,4.28f});
    if(seed%3)cutTank(m,c+vec3{3.3f,0,2.56f},1.76f,3.1f,nr);
    if(nr){
      m.st=steel;m.cyl(c,c+up*7.7f,.083f,.053f,6);
      for(int i=0;i<4;i++)m.box(c+up*(6.55f+i*.32f),{.82f,.022f,.028f});
      if(seed%4==0)emit.push_back({2,c+vec3{-3,2.74f,-1}});
    }
    finishStructure(part);
  }

  void cutRook(bool nr){
    MB m=mb();const vec3 o{520,CURB,940},up{0,1,0};
    auto p=wRect(514,526,936,946);
    auto frame=beginStructure(p,38);
    wMass(p,0,12,S(0x595353,M_CONCRETE,.79f,0,.85f),4,nr,WM_PLAINTOP);
    auto metal=S(0x544139,M_STEEL,.4f,0,.62f),glow=S(0xb7faff,M_GLOW,.28f,.99f);
    const unsigned colour[]={0xad512c,0x316085,0x724844,0x836043,0x2a6671};
    for(float x:{-4.2f,4.2f})for(float z:{-4.2f,4.2f}){
      vec3 a=o+vec3{x,8,z},b=o+vec3{x+2.5f,32,z};
      m.st=metal;m.cyl(a,b,.51f,.36f,8);
      for(int j=0;j<4;j++){
        vec3 c=a+(b-a)*(.25f*j);
        m.cyl(c,c+vec3{-x*2+.63f,6,0},.17f,.17f,6);
      }
    }
    for(int j=0;j<9;j++){
      vec3 c=o+vec3{.25f*j,3.38f+3.23f*j,0};
      float r=j%3==2?7.53f:6.81f;
      if(j==6)continue;
      m.st=metal;m.box(c+up*1.59f,{r+.31f,.126f,r+.22f});
      for(int i=0;i<4;i++){
        vec3 n=yawDir(i*PI*.5f),d={n.z,0,-n.x};
        for(int k=-1;k<=1;k++){
          vec3 a=c+n*(r-.7f)+d*(k*4.29f);
          auto f=facade(a,d,n); f.st=S(colour[(j+i*3+k+1)%5],M_CORRUGATE,.65f,0,.46f);
          f.box({0,0,0},{2.08f,1.48f,1.05f});
          f.st=S((j+i+k)%3?0xffab5b:0x294058,M_WINDOW,.21f,(j+i+k)%3?.33f:.015f);
          f.box({0,.25f,1.08f},{1.27f,.61f,.04f});
          if(!nr)continue;
          f.st=metal;f.box({0,.2f,1.14f},{.048f,.63f,.056f});
          f.box({0,-.435f,1.152f},{1.37f,.066f,.161f});
          for(float u:{-1.315f,1.315f})f.box({u,.211f,1.118f},{.047f,.597f,.071f},16);
          int kit=(j*7+i*13+1+k)%5;
          if(kit<2){
            // Stitched shrouds on bent metal stays.
            f.st=S(kit?0x24649a:0xb25529,M_CLOTH,.71f);
            f.quad({-1.63f,1.13f,1.02f},{-1.78f,.69f,2.25f},{1.66f,.49f,2.25f},{1.63f,1.13f,1.02f});
            f.st=metal;
            f.cyl({-1.77f,.69f,2.25f},{1.66f,.49f,2.25f},.058f,.058f,6);
            for(float s:{-1.f,1.f})f.cyl({s*1.52f,.14f,1.04f},{s*1.52f,.59f-s*.09f,2.25f},.044f,.044f,6);
          }else if(kit==2){
            f.st=S(0x566776,M_STEEL,.53f,0,.51f);
            f.box({.63f,-.79f,1.19f},{.58f,.291f,.21f});
            f.st=metal;
            f.cyl({.43f,-.79f,1.4f},{.43f,-.79f,1.49f},.25f,.243f,12);
            for(int t=0;t<4;t++)f.box({.934f,-.951f+.1f*t,1.419f},{.18f,.021f,.017f});
          }else if(kit==4){
            f.st=S(j%2?0x88e3ff:0xff9d55,M_GLOW,.31f,.46f);
            f.box({0,.937f,1.159f},{.843f,.027f,.036f});
          }
        }
      }
    }
    // Steel access galleries interrupt the repeated floor plates.
    for(int k=0;k<4;k++){
      float y=8.24f+k*6.46f;
      vec3 a=o+vec3{.5f*k,y,8.15f};
      m.st=metal;m.box(a,{8.94f,.121f,1.21f});
      for(int j=-7;j<=7;j++)m.box(a+vec3{1.24f*j,.56f,1.12f},{.038f,.61f,.036f});
      m.box(a+vec3{0,1.15f,1.12f},{8.9f,.044f,.054f});
      m.st=S(k%2?0xff793c:0x61e5ff,M_GLOW,.31f,.8f);
      m.box(a+vec3{.2f,-.044f,1.226f},{8.6f,.054f,.041f});
      if(nr){
        m.st=metal;
        for(float t:{-8.f,8.f}){
          m.cyl(a+vec3{t,0,1.08f},a+vec3{t,3.04f,1.08f},.068f,.048f,6);
          m.cyl(a+vec3{t,0,1.08f},a+vec3{t,-1.62f,-1.31f},.13f,.071f,6);
        }
        quayWire(m,a+vec3{-8,2.77f,1.06f},a+vec3{8,2.91f,1.12f},1.14f,k==2,k!=2);
      }
    }
    cutTank(m,o+vec3{2.3f,31,0},6.62f,9.3f,nr);
    vec3 hub=o+vec3{2.3f,31,0};
    auto axis=[](float a){return vec3{sinf(a),0,cosf(a)};};
    for(float side:{0.f,PI}){
      for(int k=0;k<12;k++){
        auto at=[&](int i){return hub+axis(side+(i-6)*.19635f)*6.713f+up*4.74f;};
        vec4 uv=rookBadge;
        float u=(uv.z-uv.x)/12;
        uv.z=uv.x+(k+1)*u;
        uv.x+=k*u;
        m.st=S(0xffffff,M_SIGN,.53f,.31f);
        m.quadUV(at(k),at(k+1),at(k+1)+up*2.39f,at(k)+up*2.39f,uv);
      }
    }
    m.st=metal;m.cyl(hub+up*1.27f,hub+up*1.49f,7.77f,7.77f,32);
    if(nr){
      // Elevated maintenance ring with pipe return, railings and feed hangers.
      for(int j=0;j<24;j++){
        vec3 a=axis(j*TAU/24);
        m.st=metal;
        m.cyl(hub+a*7.61f+up*1.5f,hub+a*7.61f+up*2.66f,.061f,.05f,6);
        m.cyl(hub+a*6.51f+up*.16f,hub+a*7.72f+up*1.32f,.11f,.08f,6);
        if(j%6==1){
          vec3 b=hub+a*7.18f;
          m.st=S(0x9c5e33,M_METAL,.42f,0,.53f);
          m.cyl(b-up*3,b+up*3.4f,.206f,.206f,9);
          m.cyl(b+up*3.4f,b-a*.81f+up*3.4f,.206f,.206f,9);
          m.st=metal;
          for(float t:{-.48f,.36f,2.42f,3.28f})m.cyl(b+up*t,b+up*(t+.11f),.28f,.28f,9);
        }
      }
      for(float y:{2.03f,2.64f})hRing(m,hub+up*y,7.61f,.054f,24);
      m.st=S(0xff7629,M_GLOW,.31f,.56f);hRing(m,hub+up*1.31f,7.78f,.042f,32);
      for(float s:{-1.f,1.f}){
        vec3 a=hub+vec3{6.69f*s,1.41f,0};
        m.st=metal;m.cyl(a,a+up*10.99f,.13f,.072f,8);
        m.cyl(a+up*9,a+up*9.94f+vec3{s*.74f,0,0},.081f,.073f,6);
        m.st=S(0xff3d29,M_GLOW,.35f,1);m.cyl(a+up*10.87f,a+up*11.41f,.112f,.112f,7);
        quayWire(m,a+up*10.51f,hub+up*15,2.23f,false);
      }
    }
    m.st=glow;m.cyl(o+vec3{2.3f,39.14f,0},o+vec3{2.3f,39.44f,0},6.94f,6.94f,24,false);
    m.st=metal;m.cyl(o+vec3{2.3f,42,0},o+vec3{2.3f,50,0},.14f,.06f,8);
    m.st=S(0xff3527,M_GLOW,.3f,1);m.box(o+vec3{2.3f,50,0},{.21f,.31f,.21f});
    for(auto w:wWalls(p)){
      wBoard(w,.14f,5.1f,11.72f,2.23f,quaySign[13],.68f,nr,2.1f);
      if(nr)lights.push_back({wPt(w,5,4.68f,3.01f),rgb(0x64edf8)*9,14,{},0});
    }
    if(nr)emit.push_back({2,o+vec3{-4,13.3f,3}});
    if(nr){
      solidPoly(wRect(515,527,934,946),CURB+12,CURB+31,SF_CONCRETE);
      solid(SOL_CYL,o+vec3{2.3f,0,0},{6.62f,0,6.62f},0,CURB+31,CURB+40.3f,CURB+40.3f,SF_METAL);
    }
    finishStructure(frame);
    // Water collection manifold with colour-coded taps and returnable drums.
    vec3 q{493,CURB,958};
    cutTank(m,q,2.f,4.75f,nr);
    decal(m,q+vec3{-2.1f,2.5f,2.05f},{4.2f,0,0},{0,.91f,0},quaySign[10],.5f);
    if(nr){
      solid(SOL_CYL,q,{2,0,2},0,0,4.83f,4.83f,SF_METAL,true);
      // Feed line, elbows and embossed return cans. The existing queue
      // approaches along +x. Face the actual outlet labels that way too.
      m.st=metal;m.cyl(q+vec3{2.19f,1.11f,-1.59f},q+vec3{2.19f,1.11f,1.59f},.148f,.148f,11);
      m.box(q+vec3{1.96f,2.56f,0},{.108f,.482f,1.78f});
      decal(m,q+vec3{2.112f,2.24f,1.35f},{0,0,-2.70f},{0,.61f,0},quaySign[10],.26f);
      for(float side:{-1.f,1.f}){
        m.st=metal;
        m.cyl(q+vec3{2.19f,1.11f,1.52f*side},q+vec3{2.19f,3.27f,1.52f*side},.128f,.128f,9);
        m.cyl(q+vec3{2.19f,3.27f,1.52f*side},q+vec3{1.05f,3.27f,1.52f*side},.128f,.128f,9);
        for(float y:{1.11f,3.27f})m.ball(q+vec3{2.19f,y,1.52f*side},{.154f,.154f,.154f},10,6);
        m.st=S(0x263646,M_STEEL,.4f,0,.61f);
        for(float y:{1.38f,2.93f})m.cyl(q+vec3{2.19f,y,1.52f*side},q+vec3{2.19f,y+.095f,1.52f*side},.159f,.159f,10);
      }
      m.st=glow;m.box(q+vec3{2.12f,2.047f,0},{.122f,.026f,1.69f});
      for(int k=0;k<5;k++){
        vec3 a=q+vec3{1.88f,1.11f,(k-2)*.61f};
        m.st=metal;m.cyl(a-vec3{.44f,0,0},a+vec3{.58f,0,0},.071f,.071f,7);
        vec3 b=a+vec3{.59f,0,0},can=b-up*1.1f;
        m.st=metal;m.cyl(b,b-up*.16f,.068f,.059f,8);
        m.cyl(b-up*.14f,b-up*.19f,.074f,.074f,8);
        m.cyl(b-vec3{.13f,0,0},b+vec3{-.13f,.22f,0},.061f,.045f,8);
        m.st=k%3?glow:S(0xf55428,M_GLOW,.32f,.46f);
        m.cyl(b+vec3{-.13f,.209f,-.12f},b+vec3{-.13f,.209f,.12f},.034f,.034f,7);
        m.st=S(k%2?0x2876b3:0xdb9334,M_PLAIN,.45f);
        m.cyl(can,can+up*.61f,.221f,.216f,14);
        m.cyl(can+up*.61f,can+up*.704f,.216f,.103f,14);
        m.st=metal;m.cyl(can+up*.70f,can+up*.768f,.102f,.094f,14);
        for(float y:{.055f,.53f})m.cyl(can+up*y,can+up*(y+.032f),.23f,.23f,14,false);
        m.st=S(0xdcd3ab,M_PLY,.65f);
        m.cyl(can+up*.234f,can+up*.395f,.222f,.223f,14,false);
        m.st=S(0x2a414e,M_METAL,.31f,0,.62f);
        for(float s:{-1.f,1.f}){
          vec3 a=can+vec3{.131f,.606f,s*.114f},b=can+vec3{.209f,.696f,s*.114f};
          m.cyl(a,b,.021f,.019f,6);
        }
        m.cyl(can+vec3{.209f,.696f,-.128f},can+vec3{.209f,.696f,.128f},.023f,.023f,7);
        for(int j=0;j<8;j++){
          float u=(j-3.5f)*.018f;
          m.box(can+vec3{.219f-u*u*2.15f,.315f,u},{.007f,j%2?.037f:.049f,j%3?.004f:.006f});
        }
        if(k==2){
          m.st=S(0x91c6d6,M_WATER,.14f,.025f);
          m.cyl(b-up*.18f,b-up*.366f,.024f,.014f,6);
        }
      }
      lights.push_back({q+vec3{2.7f,3,1.8f},rgb(0xa6e4ff)*7,9,{},0});
    }
    // Short, sagging rows leave a slit framing the water crown from the approach.
    for(float s:{-1.f,1.f}){
      float a=520+s*13,b=520+s*32;
      for(float x:{a,b})for(float z:{951.f,966.f,981.f}){
        m.st=metal;m.cyl({x,0,z},{x,8.33f,z},.12f,.09f,7);
      }
      for(int j=0;j<2;j++){
        float z=951+15*j;
        for(int i=0;i<5;i++){
          auto pt=[&](float x,float t){return vec3{x,7.99f-1.91f*4*t*(1-t)-.052f*fabsf(x-a),z+15*t};};
          vec3 p=pt(a,i*.2f),q=pt(a,(i+1)*.2f),r=pt(b,(i+1)*.2f),u=pt(b,i*.2f);
          m.st=S(i==2&&j?0xb6633c:i%3?0x1b6799:0x17466b,M_CLOTH,.63f);
          m.quad(p,q,r,u);m.quad(u,r,q,p);
          m.st=S(0x6e9899,M_CLOTH);m.cyl(p,u,.054f,.054f,5);
        }
        quayWire(m,{a,7.8f,z},{a,7.8f,z+15},2.19f,true);
      }
    }
    for(float z:{951.f,966.f,981.f})quayWire(m,{507,8.24f,z},{533,8.24f,z},1.69f,true);
  }
