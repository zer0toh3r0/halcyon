// World::Kit extension. Precincts replace a single surveyed corner parcel,
// leaving all circulation, district catchments, mission doors and road IDs intact.
// The local front plane is Z=0, public sidewalk starts at Z=5.5.
  void hPrecinct(int d,float back,bool nr){
    const auto &s=HCPD::precincts[d];
    const float h=(s.right-s.left)*.5f-.38f, x=(s.left+s.right)*.5f, front=s.front-5.5f;
    const float depth=front-back-.36f;
    const bool works=d==3||d==7||d==10||d==13, civic=d==0||d==5||d==9, water=d==7||d==8||d==11;
    const auto lot=wRect(x-h,x+h,front-depth,front);
    const vec3 o{x,CURB,front};
    constexpr unsigned masonry[]={0x28323d,0x732f39,0x795044,0x5e4439,0x8e8477,0xb6cbd3,0x5b6b50,0x3e5364,0x795548,0x686f76,0x77524a,0x637581,0xab957b,0x574e44};
    constexpr unsigned trim[]={0xc89d58,0xff658c,0x39e2cc,0xff8e43,0xffc686,0xadfffd,0xc0fa78,0xffb33e,0x58efe0,0xff774d,0xff6935,0xffda73,0xeabe78,0xff7631};
    constexpr float height[]={78,20,12,16,86,33,8,15,12,13,16,17,14,16};
    const int seed=431+d*31;
    const float H=height[d], base=works||water?8.3f:7.6f;
    auto part=beginStructure(lot,H);
    auto wall=S(masonry[d],works?M_CORRUGATE:d==1||d==2||d==8?M_BRICK:d==0||d==12?M_STONE:M_CONCRETE,.68f,0,.39f);
    auto steel=S(0x586371,M_STEEL,.38f,0,.86f),black=S(0x18202d,M_METAL,.31f,0,.77f),
      panel=S(0x25374a,M_STEEL,.46f,0,.12f),rubber=S(0x0d1521,M_RUBBER,.75f),
      trimMetal=S(d==12||d==0?0xb68b53:0x899aa9,M_METAL,.26f,0,.84f),
      inkBlue=S(0x133678,M_STEEL,.34f,0,.07f),stone=S(0x7d848a,M_CONCRETE,.72f,0,.52f),
      light=S(0xdffaff,M_GLOW,.31f,.62f),blue=S(0x387eff,M_GLOW,.25f,.96f),
      sky=S(0x6ee6ff,M_GLOW,.32f,.74f),amber=S(trim[d],M_GLOW,.31f,.62f),
      safety=S(0xf1ad44,M_PAINT,.53f),claret=S(0xff4630,M_GLOW,.34f,.78f);
    MB m=mb();m.X=mTrans(o);
    auto box=[&](Finish f,vec3 p,vec3 r){m.st=f;m.box(p,r);};
    auto bar=[&](Finish f,vec3 a,vec3 b,float r,int n=7){m.st=f;m.cyl(a,b,r,r,n);};
    auto text=[&](const char* title,vec3 p,float hgt,Finish f){Bay::lettering(m,title,p,hgt,f,.018f);};
    auto lamp=[&](vec3 p,unsigned c,float intensity,float range){
      if(nr)lights.push_back({o+p,rgb(c)*intensity,range,{},0});
    };
    auto badge=[&](vec3 p,float r){
      auto q=[&](float a,float b,float z=0.f){return p+vec3{r*a,r*b,z};};
      for(float f:{-1.f,1.f}){
        bar(sky,q(f*.85f,.88f),q(f*.73f,-.27f),r*.075f);
        bar(sky,q(f*.73f,-.27f),q(0,-.96f),r*.075f);
        bar(light,q(f*.48f,.25f),q(0,-.25f),r*.119f);
      }
      bar(sky,q(-.85f,.88f),q(.85f,.88f),r*.075f);
    };
    // Each facade is a public address. Keep the department crest and radio
    // blue consistent, vary bay names, doors, soffits and the room beyond.
    static constexpr const char *service[]={
      "MOTOR POOL","NIGHT UNIT","MARKET UNIT","HEAVY BAY","RESCUE","LAB UNIT","RANGER",
      "MARINE","LOCK BAY","TRAFFIC","FIRE TEAM","FLOOD BAY","RESPONSE","ARMOUR"
    };
    static constexpr const char *counter[]={
      "CITY PUBLIC DESK","NIGHT INTAKE","LOST PROPERTY","SHIFT OFFICE","COMMUNITY DESK",
      "CYBERCRIME","RANGER POST","HARBOUR OFFICE","LOCK KEEPER","TOLL CONTROL","SAFETY DESK",
      "RESCUE DESK","PUBLIC RECORDS","REPORT HERE"
    };
    char number[4];snprintf(number,sizeof number,"%02d",d+1);
    auto accent=S(trim[d],M_METAL,.33f,.081f,.62f);
    auto sideBand=d==0?trimMetal:works?safety:d==12?trimMetal:accent;
    auto frost=S(0x9fe0ff,M_PLAIN,.29f,.19f);
    auto office=[&](float a,float u,float z,int k){
      // Narrow glass reveal, recessed LCD desks and louvres. Commercial
      // shop parallax is deliberately absent in the station ground floor.
      box(S(k%2?0x345268:0x263e59,M_PLAIN,.63f,.083f),{a,2.38f,z},{u,1.38f,.016f});
      if(!nr)return;
      float left=a-u,right=a+u;
      box(steel,{a,1.09f,z+.14f},{u,.087f,.137f});
      box(S(0xbde2ff,M_PLAIN,.47f,.25f),{a,3.54f,z+.092f},{u*.716f,.022f,.041f});
      for(float f:{-1.f,1.f}){
        float cx=a+f*u*.501f;
        box(rubber,{cx,1.49f,z+.098f},{.042f,.319f,.062f});
        box(black,{cx,1.84f,z+.156f},{u*.36f,.29f,.059f});
        box(S(k%3==0?0x127ba5:0x1e4568,M_PLAIN,.22f,.33f),{cx,1.84f,z+.223f},{u*.32f,.242f,.021f});
        for(int j=0;j<4;j++){
          float span=u*(.12f+.05f*((k+j)%3));
          box(frost,{cx-u*.27f+span,2.02f-j*.091f,z+.251f},{span,.013f,.009f});
        }
      }
      for(int j=0;j<5+(k%4);j++){
        float y=3.40f-.136f*j;
        box(S(0x64798b,M_METAL,.49f,0,.4f),{a,y,z+.118f},{u,.041f,.097f});
      }
      MB panes(&glass);panes.X=m.X;panes.st=S(0x6097ab,M_PANE,.23f,.017f);
      float t=z+.308f;
      panes.quad({left,1.1f,t},{right,1.1f,t},{right,3.61f,t},{left,3.61f,t});
      for(float q:{left,right})box(steel,{q,2.39f,t+.012f},{.046f,1.41f,.031f});
      box(steel,{a,2.39f,t+.033f},{.033f,1.38f,.042f});
      box(frost,{a,2.34f,t+.046f},{u,.036f,.012f});
    };
    auto doorSkin=works?S(masonry[d],M_STEEL,.51f,0,.38f):d==5?S(0x9dacab,M_STEEL,.38f,0,.94f):
                 d==12||d==8?S(0x38504c,M_WOOD,.66f):S(masonry[d],M_METAL,.45f,0,.41f);
    // Pressure door, windows, reinforced columns and visible relays.
    wMass(lot,0,base,wall,seed,nr,WM_PLAINTOP);
    const float span=std::min(5.62f,h*.376f), bay=h*.59f, bayR=std::min(5.2f,h*.236f);
    for(auto &w:wWalls(lot)){
      wBelt(w,base-.33f,.33f,.29f,trimMetal);
      if(w.n.z>.98f)continue;
      auto a=wAt(w);
      int n=std::max(2,int(w.w/5.4f));
      for(int k=0;k<n;k++){
        float dx=w.w/n,t=dx*(k+.5f);
        a.st=black;a.box({t,3.8f,.04f},{dx*.405f,1.31f,.07f});
        a.st=S(0x2d4664,M_WINDOW,.22f,.075f,.61f);a.box({t,3.8f,.126f},{dx*.392f,1.19f,.021f});
        a.st=steel;a.box({t,3.8f,.16f},{.048f,1.2f,.032f});
        if(nr){a.st=trimMetal;a.box({t,2.52f,.18f},{dx*.42f,.077f,.18f});}
      }
      if(w.w>17){
        a.st=inkBlue;a.box({w.w*.5f,6.37f,.14f},{4.32f,.83f,.18f});
        Bay::lettering(a,"HCPD",{w.w*.5f,6.37f,.343f},1.066f,light);
      }
    }
    for(float side:{-1.f,1.f}){
      float a=side*(h-.52f);
      box(works?steel:wall,{a,base*.5f,.28f},{.49f,base*.5f,.39f});
      box(trimMetal,{a,4.27f,.67f},{.36f,3.24f,.06f});
      box(blue,{a,4.28f,.744f},{.072f,3.14f,.031f});
      box(black,{a,1.25f,.634f},{.4f,1.25f,.18f});
      if(nr){
        for(int k=0;k<8;k++)box(steel,{a,.39f+.19f*k,.832f},{.298f,.022f,.036f});
        // Cantilevered dual optical head with pivot, rubber bellows, IR sensor.
        float c=side*(span-.38f);vec3 p{c,3.83f,1.87f};
        bar(steel,p+vec3{0,.5f,-.62f},p,.053f);
        m.st=black;m.ball(p,{.173f,.18f,.18f},9,6);
        box(trimMetal,p+vec3{0,-.168f,.088f},{.208f,.133f,.32f});
        bar(black,p+vec3{0,-.17f,.381f},p+vec3{0,-.17f,.48f},.12f,12);
        bar(sky,p+vec3{0,-.17f,.481f},p+vec3{0,-.17f,.50f},.076f,10);
        box(claret,p+vec3{-.16f,-.116f,.416f},{.023f,.019f,.01f});
      }
    }
    box(panel,{0,2.4f,.13f},{span,2.4f,.18f});
    for(float f:{-1.f,1.f}){
      const float a=span*.5f+.81f,b=span*.5f-.97f;
      box(black,{a*f,2.08f,.32f},{b,1.63f,.17f});
      office(a*f,b-.08f,.512f,d+(f>0));
      box(black,{f*.79f,1.91f,.41f},{.778f,1.91f,.12f});
      box(steel,{f*.79f,1.8f,.549f},{.717f,1.774f,.037f});
      box(S(0x182939,M_WINDOW,.16f,.03f),{f*.79f,2.24f,.602f},{.602f,.79f,.028f});
      box(sky,{f*.79f,2.97f,.642f},{.56f,.039f,.022f});
      if(nr){
        bar(trimMetal,{f*.25f,1.11f,.703f},{f*.25f,1.73f,.703f},.041f);
        for(float y:{1.11f,1.73f})bar(trimMetal,{f*.25f,y,.56f},{f*.25f,y,.704f},.035f);
        box(black,{f*1.67f,1.26f,.61f},{.124f,.248f,.112f});
        box(sky,{f*1.67f,1.36f,.728f},{.078f,.09f,.012f});
        for(int k=0;k<3;k++)box(rubber,{f*.79f,.28f+.175f*k,.596f},{.57f,.041f,.018f});
      }
    }
    const float header=std::min(span+1.65f,h*.297f);
    box(steel,{0,4.32f,1.26f},{span+.59f,.18f,1.45f});
    box(black,{0,4.31f,2.67f},{span+.62f,.178f,.12f});
    box(sky,{0,4.33f,2.808f},{span+.52f,.038f,.032f});
    box(d==12?trimMetal:works?steel:inkBlue,{0,5.97f,.39f},{header,1.41f,.39f});
    box(black,{0,5.97f,.793f},{header-.161f,1.255f,.047f});
    if(d==12||d==8){
      text("HCPD",{0,5.96f,.891f},.88f,light);
      text(s.sign,{0,5.079f,.892f},std::min(.34f,header*1.53f/(.86f*strlen(s.sign))),amber);
    }else{
      badge({-header*.74f,5.98f,.95f},.92f);
      text("HCPD",{header*.156f,6.389f,.891f},1.08f,light);
      text(s.sign,{header*.156f,5.361f,.892f},std::min(.475f,header*1.31f/(.86f*strlen(s.sign))),d==2||d==1||works?amber:sky);
    }
    if(nr){
      text(counter[d],{0,3.86f,.58f},.219f,light);
      for(int k=-2;k<=2;k++)box(light,{1.71f*k,4.122f,1.436f},{.62f,.027f,.073f});
    }
        if(nr){
      // A brass header and stone arcade for the civic offices, green curtain
      // shades at Canopy and hand-painted steel warning flashes at the works.
      for(float f:{-1.f,1.f}){
        if(d==12||d==8){
          for(int k=0;k<8;k++){
            float t=k*PI/16,nt=t+PI/16;
            bar(trimMetal,{f*3.13f*cosf(t),4.8f+2.55f*sinf(t),1.01f},
                {f*3.13f*cosf(nt),4.8f+2.55f*sinf(nt),1.01f},.074f);
          }
        }else if(d==6||d==2){
          box(S(0x483e30,M_WOOD,.67f),{f*(span-.34f),2.02f,1.08f},{.16f,2.01f,.14f});
          box(steel,{f*(span-.34f),.5f,1.08f},{.194f,.49f,.165f});
          if(d==6)for(int j=0;j<14;j++){
            float t=(j%7)*.192f;
            m.st=S(j%3?0x4c7550:0x93aa4a,M_LEAF,.63f);
            m.ball({f*(span-.23f-t),4.10f-.14f*(j/7),2.842f+.074f*sinf((float)j)},{.171f,.186f+.194f*(j%3),.15f},6,4);
          }
        }else if(works){
          float a=f*(span-.19f);
          bar(steel,{a,0,.68f},{a,4.2f,.68f},.13f,7);
          for(int k=0;k<4;k++)bar(sideBand,{a,1.1f+.5f*k,.68f},{a,1.38f+.5f*k,.68f},.139f,7);
        }else{
          box(trimMetal,{f*(span-.124f),2.02f,.72f},{.132f,2.05f,.148f});
          box(d==1?amber:sky,{f*(span-.124f),2.326f,.88f},{.038f,1.32f,.026f});
        }
      }
    }
    // A branch number facing the public path. A walkway into the lobby,
    // a slim illuminated edge, and bollards are clear of the paired patrol.
    if(nr&&h>17.1f){
      float a=(s.east?1.f:-1.f)*(h-1.19f);
      box(black,{a,3.54f,1.17f},{.797f,3.46f,.28f});
      box(trimMetal,{a,3.54f,1.45f},{.736f,3.392f,.076f});
      box(inkBlue,{a,3.54f,1.568f},{.678f,3.315f,.065f});
      badge({a,5.92f,1.714f},.53f);
      text(number,{a,4.71f,1.68f},.639f,light);
      for(int k=0;k<9;k++)
        box(k<3?sky:k>6?amber:steel,{a,3.41f-.298f*k,1.651f},{.399f,.042f,.025f});
      solidBox(o+vec3{a-.71f,0,.91f},o+vec3{a+.71f,6.99f,1.59f},SF_METAL);
    }
    lamp({0,3.53f,2.29f},0xd2eeff,4.42f,8.5f);
    for(float f:{-1.f,1.f}){
      const float a=(d==12?bay+1.08f:bay)*f;
      // The service doors and Warden hoist share a reinforced overhead rail.
      // The rails and jambs remain visible from a distance.
      box(black,{a,2.63f,.17f},{bayR+.25f,2.63f,.21f});
      box(doorSkin,{a,2.52f,.41f},{bayR,2.52f,.045f});
      box(steel,{a,5.31f,.41f},{bayR+.25f,.223f,.29f});
      box(blue,{a,5.36f,.728f},{bayR-.14f,.059f,.038f});
      box(inkBlue,{a,6.26f,.234f},{bayR,.557f,.24f});
      text(f<0?"WARDEN":service[d],{a,6.24f,.501f},.467f,light);
      if(!nr)continue;
      for(int k=1;k<16;k++)box(black,{a,.307f*k,.472f},{bayR,.024f,.025f});
      for(int k=-1;k<=1;k++){
        box(black,{a+bayR*.56f*k,2.89f,.52f},{bayR*.216f,.329f,.045f});
        box(S(0x386585,M_WINDOW,.19f,.13f),{a+bayR*.56f*k,2.89f,.59f},{bayR*.18f,.208f,.028f});
      }
      for(float sign:{-1.f,1.f}){
        float u=a+sign*(bayR-.129f);
        box(steel,{u,2.55f,.607f},{.182f,2.55f,.186f});
        box(rubber,{u,1.27f,.807f},{.157f,1.27f,.06f});
        for(int k=0;k<6;k++){
          float y=k*.42f;
          m.st=safety;m.quad({u-.15f,y,.88f},{u+.15f,y+.172f,.88f},{u+.15f,y+.354f,.88f},{u-.15f,y+.182f,.88f});
        }
        box(f>0?sky:amber,{u,3.89f,.821f},{.046f,.76f,.06f});
        if(f>0){
          box(S(0xacb7bf,M_PAINT,.57f),{u,.016f,3.54f},{.043f,.009f,2.6f});
          continue;
        }
        float rail=a+1.29f*sign;
        bar(black,{rail,.05f,1.066f},{rail,4.91f,1.066f},.146f,10);
        bar(trimMetal,{rail,.078f,1.196f},{rail,4.89f,1.196f},.078f,8);
        box(steel,{rail,2.068f,1.201f},{.298f,.38f,.25f});
        box(amber,{rail,2.12f,1.464f},{.217f,.055f,.027f});
        box(inkBlue,{rail,2.039f,1.64f},{.19f,.16f,.339f});
        vec3 prev{rail,4.93f,1.143f};
        for(int k=1;k<=11;k++){
          float t=k/11.f;
          vec3 q{rail+.716f*sign*sinf(t*PI),4.93f-2.95f*t,.954f+.189f*cosf(PI*2*t)};
          bar(rubber,prev,q,.074f,6);prev=q;
        }
      }
      // Mechanical, maritime and civic intakes each have their own shutter
      // design. A common blue lintel ties all of them to the shield on the map.
      if(f>0){
        if(works||water){
          for(int k=-3;k<=3;k++){
            float u=a+k*bayR*.24f;
            box(steel,{u,1.04f,.534f},{.058f,.97f,.073f});
            box(steel,{u,4.27f,.534f},{.058f,.77f,.073f});
          }
          box(black,{a,1.55f,.607f},{bayR-.18f,.39f,.104f});
          for(int k=-4;k<=4;k++){
            float x=a+k*(bayR-.29f)*.194f;
            m.st=safety;
            m.quad({x-.25f,1.22f,.722f},{x,1.22f,.722f},{x+.31f,1.88f,.722f},{x+.06f,1.88f,.722f});
          }
        }else if(civic){
          box(trimMetal,{a,4.01f,.54f},{bayR-.28f,.42f,.058f});
          box(black,{a,3.99f,.61f},{bayR-.38f,.33f,.037f});
          for(int k=-4;k<=4;k++){
            float x=a+k*(bayR-.49f)*.21f;
            box(k<2?sky:steel,{x,4.03f,.66f},{.23f,.065f,.031f});
          }
        }else if(d==12||d==1){
          for(int k=-2;k<=2;k++)box(trimMetal,{a+k*bayR*.322f,3.51f,.552f},{.052f,1.41f,.048f});
        }
        // Large transit code centered in a separate black panel.
        box(black,{a,.72f,.537f},{1.815f,.36f,.07f});
        text("KEEP CLEAR",{a,.71f,.633f},.262f,light);
      }else{
        box(black,{a,1.64f,.575f},{.71f,.92f,.072f});
        text(number,{a,1.79f,.676f},.66f,amber);
        text("CHARGE",{a,1.13f,.682f},.206f,light);
      }

      lamp({a,4.1f,1.92f},f<0?trim[d]:0x428cff,6,9);
    }
    // A public intercom and a counter sheltered beneath the glass canopy.
    if(nr){
      const float desk=-(span+1.6f)*.5f;
      box(panel,{desk,.54f,.91f},{1.17f,.54f,.38f});
      box(trimMetal,{desk,1.075f,1.03f},{1.28f,.054f,.51f});
      box(inkBlue,{desk,1.337f,.79f},{.49f,.214f,.16f});
      box(sky,{desk,1.377f,.971f},{.372f,.096f,.026f});
      text("HELP",{desk,.698f,1.309f},.25f,light);
      for(float sign:{-1.f,1.f}){
        vec3 a{sign*(span-.44f),0,2.22f};
        bar(black,a,a+vec3{0,.823f,0},.18f,10);
        bar(steel,a+vec3{0,.79f,0},a+vec3{0,.96f,0},.15f,10);
        bar(sky,a+vec3{0,.84f,0},a+vec3{0,.91f,0},.155f,10);
        solidBox(o+a-vec3{.179f,0,.179f},o+a+vec3{.179f,.969f,.179f},SF_METAL);
      }
      solidBox(o+vec3{desk-1.17f,0,.49f},o+vec3{desk+1.17f,1.11f,1.45f},SF_METAL);
      solidBox(o+vec3{-span-.58f,4.14f,0},o+vec3{span+.58f,4.50f,2.79f},SF_METAL);
    }
    // Fronts wider than the three central bays get an annex with glazing,
    // brise-soleil, service lockers or notice panels instead of blank walls.
    for(float side:{-1.f,1.f}){
      auto field=[&](float a,float b){
        float w=b-a;
        if(w<1.38f)return;
        int n=std::max(1,(int)roundf(w/3.3f));
        for(int i=0;i<n;i++){
          float q=(a+(i+.5f)*w/n)*side,u=w/n*.47f;
          box(black,{q,2.52f,.16f},{u,1.98f,.198f});
          box(works?panel:S(0x44647a,M_WINDOW,.22f,.075f,.26f),{q,2.57f,.36f},{u-.088f,1.77f,.031f});
          box(trimMetal,{q,4.59f,.35f},{u+.045f,.053f,.33f});
          if(!nr)continue;
          if(d==2||d==3||d==10){
            // Individual lockers with vent slots and pull tabs.
            for(int j=0;j<3;j++){
              float v=q+u*.628f*(j-1);
              box(steel,{v,1.984f,.429f},{u*.294f,1.39f,.068f});
              box(rubber,{v,1.43f,.52f},{.048f,.139f,.03f});
              for(int k=0;k<4;k++)box(black,{v,3.141f-.104f*k,.504f},{u*.186f,.021f,.017f});
            }
          }else if(d==4){
            box(S(0xbab6a9,M_PLY,.68f),{q,2.24f,.46f},{u-.17f,1.02f,.04f});
            box(inkBlue,{q,2.93f,.52f},{u-.18f,.255f,.032f});
            text(i%2?"LEGAL AID":"MEDICAL",{q,2.94f,.57f},std::min(.21f,u*.18f),light);
            for(int k=0;k<7;k++)box(black,{q,2.43f-.151f*k,.517f},{(u-.34f)*(k%3?.7f:.49f),.019f,.012f});
          }else{
            if(!works)office(q,u-.16f,.41f,d+i);
            if(works)for(int j=0;j<7;j++)
              box(steel,{q,.98f+.489f*j,.473f},{u,.048f,.086f});
          }
          box(S(trim[d],M_PLAIN,.39f,.21f),{q,4.467f,.52f},{u*.68f,.024f,.041f});
        }
      };
      field(span+.12f,bay-bayR-.36f);
      field(bay+bayR+.36f,h-1.11f);
    }

    // Individual roof silhouettes and district materials. All bulk, high
    // architecture, mobile beacons and near-detail share a demolition group.
    auto upper=[&](float l,float r,float a,float b,float y,float top,Finish f,int flags=WM_PLAINTOP){
      auto contour=wRect(x+l,x+r,front+a,front+b);
      wMass(contour,y,top,f,seed+21,nr,flags);
    };
    auto pad=[&](float a,float b,float y,float r,bool air){
      vec3 p{a,y,b};
      bar(black,p,p+vec3{0,.23f,0},r,air?30:14);
      bar(steel,p+vec3{0,.224f,0},p+vec3{0,.295f,0},r*.96f,air?30:14);
      p.y+=.32f;
      if(air){
        for(float sign:{-1.f,1.f})box(light,p+vec3{r*.21f*sign,0,0},{.22f,.036f,r*.35f});
        box(light,p,{r*.206f,.034f,.22f});
      }
      m.st=sky;hRing(m,p,r*.754f,air?.074f:.041f,air?32:16);
      if(nr){
        for(int k=0;k<(air?12:6);k++){
          float z=k*TAU/(air?12:6);
          vec3 q=p+vec3{cosf(z),0,sinf(z)}*(r*.917f);
          bar(rubber,q,q+vec3{0,.177f,0},.128f);
          bar(k%3?sky:claret,q+vec3{0,.178f,0},q+vec3{0,.254f,0},.083f);
        }
        if(!air)for(float sign:{-1.f,1.f}){
          box(black,p+vec3{sign*.43f,.021f,0},{.117f,.097f,.69f});
          box(amber,p+vec3{sign*.43f,.129f,0},{.061f,.032f,.53f});
        }
      }
    };
    auto aerial=[&](float a,float b,float y,float rise){
      hSpire(m,{a,y,b},rise,0xff4630,nr);
      if(!nr)return;
      for(float f:{-1.f,1.f}){
        float r=.57f*f;
        bar(trimMetal,{a,y+rise*.6f,b},{a+r,y+rise*.6f,b},.05f);
        box(steel,{a+r,y+rise*.58f,b},{.06f,.81f,.147f});
        box(light,{a+r,y+rise*.59f,b+.152f},{.043f,.466f,.029f});
      }
    };
    auto truss=[&](float a,float b,float y,float z,float rise,int n,Finish f){
      for(int k=0;k<2;k++)bar(f,{a,y+k*rise,z},{b,y+k*rise,z},.106f,6);
      for(int k=0;k<n;k++){
        vec3 u{a+(b-a)*k/n,y+rise*(k%2),z},v{a+(b-a)*(k+1)/n,y+rise*((k+1)%2),z};
        bar(f,u,v,.069f,5);
      }
    };
    auto dockLocker=[&](float a,float y,float z){
      box(panel,{a,y,z},{1.59f,1.81f,.341f});
      box(trimMetal,{a,y+1.78f,z+.22f},{1.64f,.089f,.52f});
      box(amber,{a,y+1.64f,z+.497f},{1.37f,.062f,.048f});
      for(int i=0;i<16;i++){
        float u=TAU*i/16,v=TAU*(i+1)/16;
        bar(i%4?S(0xe66532,M_RUBBER):light,{a+.58f*cosf(u),y+.58f*sinf(u),z+.501f},
              {a+.58f*cosf(v),y+.58f*sinf(v),z+.501f},.106f);
      }
      text("RESCUE",{a,y-1.18f,z+.404f},.26f,light);
    };
    if(d==0||d==5||d==4){
      // Stacked security gallery, projecting porcelain ribs and flight deck.
      const float top=d==0?17.8f:12.4f, right=d==0?9.f:d==4?2.f:h-3.1f;
      upper(-h+.54f,h-.54f,-depth+.56f,-.5f,base,top,wStyle(civic?13:5,masonry[d]),WM_PLAINTOP|WM_PIERS);
      auto root=wRect(x-h+2.6f,x+right,front-depth+2,front-(d==5?9.f:5.7f));
      hTower(root,d,seed+7,top,H,nr);
      for(float q:{base+.34f,top-.24f}){
        box(trimMetal,{0,q,-.51f},{h-.05f,.148f,.82f});
        box(blue,{0,q,.342f},{h-.57f,.05f,.05f});
      }
      if(d==0){
        pad(h-12.6f,-13,top,10.96f,true);
        pad(h-7.5f,-27.5f,top,2.11f,false);
        for(int k=0;k<4;k++){
          float a=-h+3.4f+k*3.49f;
          box(trimMetal,{a,top+14,-5.585f},{.41f,14,.62f});
          box(amber,{a,top+14,-4.923f},{.094f,13.7f,.06f});
        }
        // Brass command emblem mounted between the first and second floor.
        box(black,{0,12.7f,-.258f},{3.94f,3.83f,.474f});
        badge({0,12.73f,.47f},2.89f);
      }else if(d==4){
        pad(h-6,-6.5f,top,2.46f,false);
        for(int k=0;k<8;k++){
          box(stone,{h-7.5f,top+1.68f,-11.6f-1.77f*k},{4.66f,1.67f,.391f});
          box(amber,{h-7.5f,top+3.29f,-11.6f-1.77f*k},{4.74f,.042f,.49f});
        }
      }else{
        for(int k=-3;k<=3;k++){
          pad(k*5.6f,-4.41f,top,1.83f,false);
          bar(trimMetal,{k*5.6f-1.64f,base,-.106f},{k*5.6f,top,-.106f},.21f);
          bar(trimMetal,{k*5.6f,top,-.106f},{k*5.6f+1.64f,base,-.106f},.21f);
        }
        box(steel,{0,top*.75f,-.31f},{6.06f,.77f,.65f});
        text("DATA / FORENSICS",{0,top*.75f,.39f},.655f,light);
      }
    }else if(d==1||d==8||d==12){
      // Retrofitted masonry. Copper mansard on the heritage house, bright
      // blades facing the night clubs, flanged flood shutters by the locks.
      float roof=d==12?H-2.f:H;
      upper(-h+.47f,h-.47f,-depth+.4f,-.25f,base,roof,wStyle(d==8?0:6,masonry[d]),WM_CORNICE|WM_PLAINTOP|WM_PIERS);
      if(d==12){
        m.st=S(0x376057,M_ROOF,.63f);
        m.quad({-h,roof,0},{h,roof,0},{h-2,roof+2,-2.62f},{2-h,roof+2,-2.62f});
        upper(2-h,h-2,-depth+2,-2.63f,roof,roof+2,m.st);
        for(float side:{-1.f,1.f}){
          float a=side*(span-.31f);
          bar(trimMetal,{a,0,1.12f},{a,4.218f,1.12f},.162f,11);
          bar(stone,{a,0,1.12f},{a,.67f,1.12f},.279f,12);
          bar(blue,{a,2.68f,1.12f},{a,3.35f,1.12f},.22f,12);
        }
        bar(trimMetal,{0,9.33f,-.36f},{0,9.33f,.54f},1.63f,30);
        decal(m,{-1.448f,7.88f,.56f},{2.896f,0,0},{0,2.896f,0},quayDial,.47f);
      }else if(d==1){
        float a=-h+2.82f;
        box(black,{a,13.51f,.18f},{1.45f,6.32f,.59f});
        for(int k=0;k<4;k++){
          char letter[2]={"VICE"[k],0};
          text(letter,{a,17.92f-k*2.83f,.81f},1.93f,amber);
        }
        for(float f:{-1.f,1.f})box(sky,{a+f*1.41f,13.5f,.821f},{.044f,6.28f,.048f});
        for(int j=0;j<4;j++)box(j%2?amber:blue,{2,9.3f+.327f*j,.216f},{h-3.22f,.049f,.052f});
      }else{
        if(nr)dockLocker(-h+2.49f,1.85f,.643f);
        for(float f:{-1.f,1.f}){
          float a=f*(span-.26f);
          bar(steel,{a,0,.892f},{a,4.1f,.892f},.213f,12);
          for(int k=0;k<4;k++)bar(trimMetal,{a,.8f+k*.84f,.892f},{a,.95f+k*.84f,.892f},.26f,10);
        }
      }
      pad(h*.45f,-8,H,2.17f,false);
      aerial(-h*.6f,-8,H,5.1f);
    }else if(d==2||d==6){
      float y=d==6?base:H;
      if(d==2)upper(1-h,h-1,2-depth,-1.3f,base,H,wStyle(6,masonry[d]),WM_CORNICE|WM_PLAINTOP);
      for(float sign:{-1.f,1.f}){
        // Woven market canopies, or cedar louvres and living roof.
        float a=h*.48f*sign;
        float start=h*.271f,end=h*.898f;
        for(int k=0;k<18;k++){
          float u=(start+(end-start)*k/18)*sign,v=(start+(end-start)*(k+1)/18)*sign;
          if(d==2){
            float left=std::min(u,v),r=std::max(u,v);
            m.st=S(k%3?0x286266:0xd9bf84,M_CLOTH,.73f);
            m.quad({left,4.18f,2.31f},{r,4.18f,2.31f},{r,4.91f,.79f},{left,4.91f,.79f});
            m.quad({left,3.84f,2.31f},{r,3.84f,2.31f},{r,4.18f,2.31f},{left,4.18f,2.31f});
          }else{
            box(S(0x986942,M_WOOD,.65f),{u,7.79f,.13f},{.11f,.227f,2.65f});
          }
        }
        if(d==6){
          box(stone,{a,y+.282f,-2.89f},{h*.45f,.281f,2.67f});
          box(S(0x546a37,M_GRASS,.89f),{a,y+.571f,-2.89f},{h*.438f,.11f,2.51f});
          Rng r(seed+(int)a);
          for(int k=0;k<23;k++){
            m.st=S(k%3?0x406742:0x67854b,M_LEAF,.79f);
            m.ball({a+r.r(-h*.42f,h*.42f),y+.59f,r.r(-4.2f,-1.22f)},{1.41f,r.r(.51f,1.79f),1.324f},nr?8:5,nr?5:3);
          }
        }
      }
      pad(0,-10,y,3.12f,false);aerial(-h*.64f,-10,y,5.34f);
    }else if(d==9){
      // Elevated traffic gallery overlooking both toll roads.
      upper(1-h,h-1,1-depth,-.63f,base,H,wStyle(14,0x354e6c),WM_PLAINTOP|WM_PIERS);
      truss(-h,h,base+.14f,.38f,1.25f,28,steel);
      box(black,{0,10.38f,.46f},{10.24f,1.07f,.53f});
      text("HARP / TRAFFIC",{0,10.41f,1.02f},1.27f,amber);
      for(float f:{-1.f,1.f}){
        box(inkBlue,{17*f,10.65f,.24f},{3.06f,1.48f,.284f});
        for(int k=0;k<3;k++){
          float a=17*f+k*1.54f-1.54f;
          for(float q:{-1.f,1.f})bar(sky,{a,10.11f,.6f},{a+q*.5f,10.73f,.6f},.126f);
          box(black,{a,11.91f,.52f},{.241f,.194f,.446f});
          bar(steel,{a,11.91f,.95f},{a,11.91f,1.13f},.164f);
        }
      }
      pad(h-12,-12,H,9.79f,true);pad(-h+9,-6,H,2.41f,false);
      aerial(-h*.51f,-7,H,5);
    }
    else if(d==11){
      // A stilted rescue gallery, emergency access ladder, flood-board stack
      // and an inflatable patrol craft in its maintenance sling.
      upper(-h+1,h-1,2-depth,-3.48f,base,H-3,wall,WM_PLAINTOP);
      upper(-h*.91f,h*.91f,2-depth,.81f,H-3,H,wStyle(12,0x354858),WM_PLAINTOP|WM_PIERS);
      box(steel,{0,H-3.1f,-1.34f},{h*.91f,.246f,2.38f});
      for(int k=-4;k<=4;k++){
        float a=k*h*.205f;
        bar(trimMetal,{a,base,-.83f},{a,H-3,-.83f},.218f);
        bar(steel,{a,base,-.83f},{a,base+.5f,-.83f},.38f);
        bar(amber,{a,base+.5f,-.83f},{a,base+.71f,-.83f},.25f);
      }
      for(float f:{-1.f,1.f}){
        bar(black,{-h*.71f+f*.42f,base,.54f},{-h*.71f+f*.42f,H-2,.54f},.083f);
        bar(steel,{3.42f*f,base+1.23f,-2.f},{3.42f*f,H-3,-2.f},.045f);
        box(steel,{f*2.83f,base+.74f,-2.14f},{.16f,.6f,.966f});
        bar(S(0xb73f1b,M_RUBBER),{-3.64f,base+1.33f,-2.04f+f*.83f},{2.91f,base+1.33f,-2.04f+f*.83f},.422f,13);
        bar(S(0xd75928,M_RUBBER),{2.91f,base+1.33f,-2.04f+f*.83f},{4.14f,base+1.61f,-2.04f},.422f,13);
      }
      for(int k=0;k<16;k++)bar(trimMetal,{-h*.71f-.42f,base+.45f*k,.54f},{-h*.71f+.42f,base+.45f*k,.54f},.042f);
      box(inkBlue,{0,base+1.19f,-2.04f},{3.52f,.29f,.92f});
      box(steel,{.21f,base+1.82f,-2.04f},{.49f,.527f,.568f});
      box(black,{.27f,base+2.42f,-2.04f},{.379f,.198f,.54f});
      box(black,{-3.78f,base+1.4f,-2.04f},{.299f,.918f,.302f});
      if(nr)dockLocker(-h+3.01f,1.88f,.593f);
      pad(2,-7,H,2.32f,false);
    }else if(d==13){
      // Patched rail shed. Staggered lookout on a steel gantry, shield mesh,
      // cable drums, salvaged plates and a narrow, sandbagged service spur.
      upper(-h+.76f,h-.76f,-depth+.92f,-2.f,base,10.48f,wall);
      upper(h-9.62f,h-1,-depth+1,-1.6f,10.48f,H,wStyle(13,0x3a4143),WM_PLAINTOP|WM_PIERS);
      for(float y:{10.64f,H}){
        box(panel,{h-5.31f,y,-5.24f},{4.78f,.21f,4.24f});
        box(amber,{h-5.31f,y,-.97f},{4.77f,.045f,.055f});
      }
      truss(-h+1,h-1,base+.21f,.31f,1.31f,20,steel);
      pad(4-h,-6,10.48f,2.15f,false);
      aerial(h-4.3f,-6,H,4.8f);
      if(nr){
        for(int k=0;k<138;k++){
          auto wire=[&](int i){
            float phi=i*1.188f;
            return vec3{1.28f-h+(h*2-2.56f)*i/138.f,10.2f+.52f*cosf(phi),.663f+.47f*sinf(phi)};
          };
          bar(steel,wire(k),wire(k+1),.027f,5);
        }
        m.st=S(0x73684e,M_CLOTH,.84f);
        for(int k=0;k<4;k++)for(int j=0;j<3;j++)
          m.ball({h-3.57f+.74f*j+.21f*(k%2),.159f+.274f*k,1.34f+.082f*(j%2)},{.46f,.185f,.41f},8,5);
        solidBox(o+vec3{h-4.02f,0,.98f},o+vec3{h-1.42f,1.09f,1.83f},SF_CONCRETE);
      }
    }else{
      // Rustline foundry, marine freight hall, Cinderfields foam depot.
      float cornice=d==3?H-3:H-2.05f;
      upper(.61f-h,h-.61f,1-depth,-.84f,base,cornice,wall);
      box(black,{0,base+2.85f,-.69f},{h-.875f,1.52f,.216f});
      int frames=int(h/1.82f);
      for(int k=-frames;k<frames;k++){
        float spacing=(h-1.44f)/frames,a=(k+.5f)*spacing;
        box(S(k%4?0x596872:0xad8460,M_WINDOW,.24f,k%4?.128f:.27f),{a,base+2.85f,-.432f},{spacing*.45f,1.368f,.081f});
        if(nr)box(steel,{a,base+2.85f,-.32f},{spacing*.47f,.048f,.059f});
      }
      truss(1-h,h-1,base+.05f,.28f,1.081f,24,steel);
      if(d==3){
        float seg=(h*2-4)/4;
        for(int k=0;k<4;k++){
          float a=2-h+k*seg;
          m.st=panel;
          m.quad({a,cornice,-2},{a+seg,H,-2},{a+seg,H,-depth+2},{a,cornice,-depth+2});
          m.st=wall;m.quad({a,cornice,-2},{a+seg,cornice,-2},{a+seg,H,-2},{a,cornice+.012f,-2});
          bar(amber,{a,cornice,-1.97f},{a+seg,H,-1.97f},.095f);
          box(steel,{a+seg,H-1.48f,-depth*.5f},{.078f,1.48f,depth*.5f-2});
        }
      }else if(d==7){
        for(float f:{-1.f,1.f}){
          box(safety,{f*(h-2),10.73f,.61f},{.366f,3.8f,.42f});
          bar(safety,{f*(h-2),11.7f,.61f},{f*(h-6),14.02f,.61f},.138f);
        }
        truss(2-h,h-2,14.01f,.69f,1.63f,28,safety);
        box(panel,{5.43f,13.68f,.664f},{.67f,.46f,.594f});
        for(float f:{-1.f,1.f})bar(rubber,{5.43f+f*.31f,13.29f,.69f},{5.43f+f*.114f,9.79f,.69f},.042f);
        bar(safety,{5.43f,9.79f,.42f},{5.43f,9.79f,.97f},.34f,10);
        if(nr)dockLocker(h-3.04f,1.82f,.751f);
      }else{
        for(int k=0;k<3;k++){
          float a=6-h+k*5.31f,top=cornice+4+k*2.3f;
          bar(steel,{a,cornice,-8},{a,top,-8},1.53f,13);
          for(float b:{top-.78f,top-2.39f})bar(safety,{a,b,-8},{a,b+.324f,-8},1.60f,12);
          bar(claret,{a,top,-8},{a,top+.139f,-8},1.58f,12);
          bar(S(0xa73b1e,M_STEEL),{a,base+.88f,.41f},{a,cornice+1,.41f},.247f,10);
          bar(steel,{a,cornice+1,.41f},{a,cornice+1,-8},.25f);
          for(int b=0;b<4;b++)bar(trimMetal,{a,9.6f+b*1.47f,.41f},{a,9.8f+b*1.47f,.41f},.34f);
        }
      }
      if(d!=3)pad(h-11,-11,cornice,9.35f,true);
      // A separate charger on the rear roof of each works.
      pad(h-6,-depth+4.77f,d==3?H+.16f:cornice,2.22f,false);
    }
    finishStructure(part);
  }

