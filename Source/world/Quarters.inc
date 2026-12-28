// Quayside additions. Shared survey, streaming, materials and demolition with the city.
// Art is packed by the same measured sign-sheet pass as the shopfronts.
  inline static vec4 quaySign[20],quaySun,quayDial;
  static void quayLettering(Sheet &a){
    const char *name[]={"THE LONG GALLERY","OLD INK","VESPER OPTICS","BLACK COIN","MOTH & BRASS",
      "THE MATCH ROOM","BRASS LINE","FOUNDERS' SQUARE","EIGHT O'CLOCK","HOUSE ARCHIVE",
      "THE DRIP","NIGHT BROTH","CABLE CO-OP","TARP SQUARE","NO CREDIT",
      "PATCH BAY","FERRY SALVAGE","THE CUT","ROOF RADIO","WATERLINE"};
    const char *sub[]={"SILVER    /    CLOCKWORK    /    RARITIES","BOOKBINDERS    +    DATA RECOVERY","RETINALS THROUGH THE BOOKSHOP","APPRAISALS    /    BY APPOINTMENT","ANTIQUES     *     HALCYON",
      "MEMBERS    /    PRIVATE ROOMS","06     /     OLD TRAMWAY","HERITAGE TRUST      1887 - 2087","EVENING TEA    +    WIRELESS","VISITORS    /    PLEASE REGISTER",
      "TANK  04     +     TAKE A NUMBER","PAY WHAT YOU CAN","REPAIR    /    TRADE    /    SHARE","ROOKERY   09     /     ALL HOURS","EXCEPT FOR NEIGHBOURS",
      "SOLDER   +   SPARE PARTS","BOXES    /    ROPE    /    DRUMS","WATCH YOUR STEP","87.6     LOCAL     /     ON AIR","LIDS ON    +    KEEP IT CLEAN"};
    for(int i=0;i<20;i++)quaySign[i]=a.add(480,104,[&](Paint &p){
      bool old=i<10;
      unsigned ink=old?(i%2?0x38212a:0x0d3032):i%2?0x932e19:0x063251;
      unsigned trim=old?0xffce81:i%2?0xffd456:0x61f5ec;
      p.all(ink);
      if(old){p.frame(trim,5,2);p.frame(0x9b8659,10,1);
        for(int x:{14,466})for(int y:{14,90})p.disc(trim,x,y,4);}
      else{for(int j=0;j<4;j++)p.line(trim,8+10*j,8,26+10*j,96,6);
        for(int j=0;j<8;j++)p.fill(trim,414+7*j,8,2+j%3,15); }
      p.text(name[i],old?F_COPPER:i%3?F_IMPACT:F_MARK,54,old?240:262,64,old?0xffedc4:0xf4f5dd,old?423:391);
      p.text(sub[i],old?F_HELV:F_VCR,16,old?240:235,24,trim,old?414:344);
      for(int k=0;k<57;k++)p.fill(ink,float((k*71+13*i)%467),float((k*13+i)%99),3+k%14,1,.41f);
    });
    quaySun=a.add(528,368,[](Paint &p){
      p.all(0x143050);p.disc(0xf05a3b,264,154,139);p.disc(0xffb648,264,154,115);
      for(int k=0;k<11;k++)p.fill(0x143050,0,45+12*k,528,9-k*.62f);
      p.text("SUNRISE",F_FUTURA,98,264,233,0xefffff,476);
      p.text("A HOUSE MEMORY     /     RENT  06:17",F_VCR,21,264,49,0x8cfff9,487);
      for(int k=0;k<368;k+=4)p.fill(0x112f40,0,k,528,1,.38f);
    });
    quayDial=a.add(512,512,[](Paint &p){
      p.all(0x302a22);p.disc(0xffd786,256,256,233);p.ring(0x694228,256,256,240,8);
      p.ring(0x5d3426,256,256,220,4);p.ring(0x965336,256,256,134,3);
      for(int k=0;k<60;k++){
        float x=sinf(k*TAU/60),y=cosf(k*TAU/60),r=k%5?206:194;
        p.line(0x261d1e,256+x*r,256+y*r,256+x*220,256+y*220,k%5?2:6);
        if(k%5==0){const char *digits[]={"XII","I","II","III","IV","V","VI","VII","VIII","IX","X","XI"};
          p.text(digits[k/5],F_COPPER,43,256+x*166,256+y*166,0x231619,62);}
      }
      p.text("HALCYON",F_COPPER,21,256,318,0x5a3426,135);
      p.line(0x161b22,256,231,256,452,16);p.line(0x161b22,276,268,145,192,21);
      p.disc(0x251d1b,256,256,21);p.disc(0xb65a23,256,256,9);
    });
  }

  static void quayWire(MB &m,vec3 a,vec3 b,float dip,bool lit,bool laundry=false){
    const vec3 up{0,1,0};
    for(int i=0;i<12;i++){
      auto at=[&](float t){return a+(b-a)*t-up*(dip*4*t*(1-t));};
      vec3 p=at(i/12.f),q=at((i+1)/12.f);
      m.st=S(0x141920,M_RUBBER);m.cyl(p,q,.035f,.035f,4,false);
      if(lit){
        m.st=S(i%4==0?0xff6843:i%3?0xffdf96:0x56faff,M_GLOW,.31f,1);
        m.cyl(p-up*.16f,p,.09f,.055f,6);
      }else if(laundry&&i%3){
        const unsigned dyes[]={0xcfbda1,0x696096,0x4ca6b7,0xb5492a,0x9f8961};
        vec3 u=p+(q-p)*.08f,v=q-(q-p)*.11f,d={.13f,-.74f-.16f*(i%4),.2f};
        m.st=S(dyes[i%5],M_CLOTH,.87f);
        m.quad(u,v,v+d,u+d);m.quad(u,u+d,v+d,v);
      }
    }
  }
  void quayLamp(vec3 base,bool old,bool nr){
    MB m=mb(); vec3 h=base+vec3{0,old?4.25f:5.7f,0},up{0,1,0};
    auto frame=S(old?0x283332:0x564738,M_STEEL,.38f,0,.62f);
    auto trim=S(old?0xbd8648:0xff6a23,M_METAL,.34f,.04f,.72f);
    unsigned bulb=old?0xffc478:0xbfeaff;
    m.st=frame;m.cyl(base,h,.103f,.072f,8);
    if(old){
      m.cyl(base,base+up*.86f,.24f,.128f,9);m.cyl(h+up*.62f,h+up*.93f,.445f,.028f,6);
      m.st=S(0xffdf93,M_GLOW,.21f,1);m.cyl(h,h+up*.62f,.209f,.344f,6);
      if(nr){
        for(float t:{.08f,.75f,.91f,3.98f,4.2f}){m.st=trim;m.cyl(base+up*t,base+up*(t+.078f),t<1?.215f:.153f,t<1?.202f:.18f,9);}
        for(int i=0;i<6;i++){
          vec3 a{cosf(i*TAU/6),0,sinf(i*TAU/6)};
          m.st=frame;m.cyl(h+a*.205f,h+up*.62f+a*.332f,.025f,.023f,5);
        }
        m.st=trim;m.cyl(h+up*.91f,h+up*1.14f,.065f,0,7);
      }
    }else{
      m.box(h,{.76f,.096f,.28f});
      m.st=S(bulb,M_GLOW,.31f,1);m.box(h-up*.104f,{.681f,.042f,.216f});
      m.st=trim;m.box(base+up*1.25f,{.149f,.34f,.18f});
      if(nr)for(int j=0;j<3;j++){m.st=frame;m.box(base+up*(1.12f+.128f*j),{.16f,.028f,.19f});}
    }
    if(!nr)return;
    lights.push_back({h+up*(old?.21f:-.42f),rgb(bulb)*(old?7.4f:10.3f),old?12.f:15.f,{},0});
    solid(SOL_CYL,base,{.15f,0,.15f},0,0,h.y,h.y,SF_METAL,true);
  }
  void quayBay(const WWall &w,bool old,int seed,bool nr){
    MB m=wAt(w);
    int count=std::max(1,int(w.w/(old?8.f:6.4f)));
    float bay=w.w/count;
    auto frame=S(old?0x3e3027:0x273342,old?M_WOOD:M_STEEL,.47f,0,.48f);
    auto trim=S(old?0xcea15c:0x9c8171,M_METAL,.36f,0,.63f);
    unsigned glow=old?0xffc274:(seed%2?0x87faff:0xff9262);
    // Recess the continuous backing. At grazing angles a distant display must
    // still clear it by several 24-bit depth steps in first person.
    m.st=frame;m.box({w.w*.5f,1.98f,.028f},{w.w*.5f,1.98f,.080f},16);
    for(int i=0;i<count;i++){
      int j=seed+17*i;
      float c=(i+.5f)*bay;
      if(!old&&motorDoor(w,c,bay,nr))continue;
      constexpr int vintage[]={1,2,3,4,5,8,9},salvage[]={11,12,14,15,16,17,18,19};
      const unsigned rotation=(w.n.x<-.5f||w.n.z<-.5f)?3u:0u;
      int brand=old?vintage[(unsigned(j)+rotation)%7]:salvage[(unsigned(j)+rotation)%8];
      if(!nr)continue;
      m.st=S(j%4==0?0x283034:old?0xe49954:j%2?0x70bfcd:0xd28058,M_SHOPWIN,.17f,j%4==0?.02f:.19f,.32f);
      m.quad({c-bay*.44f,.43f,.19f},{c+bay*.44f,.43f,.19f},{c+bay*.44f,2.96f,.19f},{c-bay*.44f,2.96f,.19f});
      m.st=trim;
      for(int k=-2;k<=2;k++)m.box({c+k*bay*.215f,1.715f,.231f},{.042f,1.32f,.048f},16);
      m.box({c,2.41f,.215f},{bay*.46f,.053f,.045f},16);
      m.st=frame;m.box({c-bay*.487f,1.9f,.19f},{.095f,1.9f,.14f});
      if(j%4==0){
        m.st=S(0x494848,M_CORRUGATE,.74f,0,.45f);m.box({c,1.53f,.315f},{bay*.44f,1.48f,.06f});
        decal(m,{c-1.6f,1.67f,.415f},{3.2f,0,0},{0,.68f,0},quaySign[brand],.14f);
      }else{
        decal(m,{c-bay*.393f,3.02f,.255f},{bay*.786f,0,0},{0,1.08f,0},quaySign[brand],old?.35f:.47f);
        // A proper doorway and sill instead of uninterrupted stock glass.
        // Keep the side recess inside the existing pier footprint.
        float u=c+(j%2?1.f:-1.f)*bay*.3225f;
        m.st=frame;m.box({u,1.23f,.291f},{bay*.104f,1.23f,.044f},16);
        m.st=S(old?0x284747:0x22334b,M_WINDOW,.16f,.034f);
        m.box({u,1.434f,.345f},{bay*.087f,.846f,.016f},16);
        m.st=trim;m.box({u+bay*.068f,1.17f,.394f},{.023f,.321f,.036f},16);
        m.box({c,2.973f,.257f},{bay*.447f,.036f,.085f},16);
        if(old){
          // Radial glazing over the central pair of display windows.
          float rx=.209f*bay;
          auto arch=[&](int k){
            float t=PI*k/8;
            return vec3{c+rx*cosf(t),2.441f+.475f*sinf(t),.288f};
          };
          for(int k=0;k<8;k++){
            wBeam(m,arch(k),arch(k+1),.027f,.027f);
            if(k%2)wBeam(m,{c,2.441f,.288f},arch(k),.019f,.019f);
          }
          m.st=frame;m.box({c,4.11f,.232f},{bay*.436f,.053f,.172f},16);
        }
        if(j%3!=1){
          unsigned cloth=old?(j%3?0x17574e:0x722e29):(j%2?0x186c9a:0xa14b33);
          m.st=S(cloth,M_CLOTH,.7f);
          m.quad({c-bay*.46f,2.99f,.29f},{c-bay*.46f,2.52f,1.89f},{c+bay*.46f,2.52f,1.89f},{c+bay*.46f,2.99f,.29f});
          m.box({c,2.48f,1.87f},{bay*.46f,.096f,.054f});
          for(float s:{-1.f,1.f}){
            float q=c+s*bay*.42f;
            m.st=trim;m.cyl({q,2.13f,.209f},{q,2.52f,1.88f},.036f,.026f,5,false);
          }
          m.st=S(glow,M_GLOW,.36f,.81f);m.box({c,2.48f,1.81f},{bay*.41f,.025f,.051f});
        }
      }
      if(i==count/2)lights.push_back({wPt(w,c,3.3f,2.12f),rgb(glow)*4.7f,10.5f,{},0});
    }
  }
#include "world/Clockhouse.inc"
#include "world/RailCut.inc"
