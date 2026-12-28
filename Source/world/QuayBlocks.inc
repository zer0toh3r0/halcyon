#include "world/Precincts.inc"
  void quayStall(vec3 c,int art,bool nr){
    bool old=art<10;
    auto m=mb();
    auto pine=S(0x865439,M_WOOD,.8f),bar=S(0x393736,M_METAL,.52f,0,.53f);
    m.st=pine;m.box(c+vec3{0,.5f,0},{1.91f,.51f,1.08f});
    m.st=bar;m.box(c+vec3{0,1.03f,0},{2.04f,.04f,1.2f});
    for(float x:{-1.89f,1.89f})for(float z:{-.99f,.99f})
      m.cyl(c+vec3{x,0,z},c+vec3{x,2.77f,z},.068f,.052f,7);
    for(float s:{-1.f,1.f}){
      for(int k=0;k<8;k++){
        float x=-2.24f+.56f*k;
        vec3 a=c+vec3{x,3.54f,0},b=a+vec3{.56f,0,0},d={0,-.8f,s*1.48f};
        m.st=S(k%2?(old?0xe8c180:0x1762a2):(old?0x843228:0x264f6e),M_CLOTH);
        m.quad(a,b,b+d,a+d);m.quad(b,a,a+d,b+d);
      }
      decal(m,c+vec3{-s*1.78f,2.08f,s*1.41f},{s*3.56f,0,0},{0,.74f,0},quaySign[art],.43f);
    }
    if(!nr)return;
    // Doors and hinges, stitched pelmet and the stock of the actual tenant.
    const unsigned col[]={0x7d4232,0xdfbb6d,0x3e5961,0x944e3d,0x918261,0x395954};
    const vec3 up{0,1,0};
    auto trim=S(old?0xc39449:0x9ca5a5,M_METAL,.29f,0,.72f),
         hot=S(old?0xffbe5f:art==11?0xff7629:0x80eaff,M_GLOW,.31f,.43f),
         iron=S(0x1d2630,M_STEEL,.38f,0,.66f);
    for(float s:{-1.f,1.f}){
      vec3 wall=c+vec3{0,0,s*1.1f};
      m.st=iron;m.box(wall+up*.5f,{1.9f,.456f,.031f});
      for(int k=0;k<4;k++){
        vec3 a=wall+vec3{.93f*(k-1.5f),.51f,s*.05f};
        m.st=old?pine:S((k+art)%3?0x304355:0x724735,M_CORRUGATE,.63f);
        m.box(a,{.441f,.395f,.038f});
        m.st=trim;m.box(a+vec3{0,.285f,.057f*s},{.157f,.026f,.031f});
        if(!old)for(int t=0;t<3;t++){
          m.st=iron;m.box(a+vec3{0,-.24f+.064f*t,s*.04f},{.32f,.015f,.018f});
        }
      }
      m.st=hot;m.box(wall+vec3{0,.973f,s*.09f},{1.844f,.019f,.027f});
      m.st=iron;m.box(c+vec3{0,2.447f,1.35f*s},{1.805f,.402f,.026f});
      m.st=trim;m.cyl(c+vec3{-2.19f,2.73f,1.47f*s},c+vec3{2.19f,2.73f,1.47f*s},.038f,.04f,6);
      for(float t:{-1.f,1.f}){
        vec3 a=c+vec3{1.89f*t,2.713f,.99f*s};
        m.st=bar;m.cyl(a,a+vec3{0,0,s*.49f},.057f,.053f,6);
        m.cyl(a,a+vec3{-.42f*t,-.42f,0},.025f,.025f,5);
        m.st=trim;m.cyl(a-up*.81f,a-up*.76f,.084f,.082f,7);
        m.st=hot;m.cyl(a-up*.73f,a-up*.193f,.034f,.036f,7);
      }
      vec3 ridge=c+vec3{2.22f*s,3.54f,0};
      m.st=trim;m.ball(ridge,{.079f,.115f,.079f},7,5);
      for(float t:{-1.f,1.f})m.cyl(ridge,ridge+vec3{0,-.80f,t*1.48f},.036f,.033f,6);
    }
    m.st=bar;m.cyl(c+vec3{-2.22f,3.54f,0},c+vec3{2.22f,3.54f,0},.053f,.056f,6);
    for(int k=0;k<7;k++){
      vec3 a=c+vec3{(k-3)*.497f,1.075f,((art+k)%3-1)*.39f};
      if(art==11&&k>=2&&k<=4)continue;
      if(art==1||art==4&&k%2){
        int n=(k*3+art)%5+2;
        for(int j=0;j<n;j++){
          vec3 q=a+up*(.037f+j*.082f)+vec3{.023f*sinf(j*3),0,.05f*(j%3)};
          m.st=S(col[(j+k)%6],M_CLOTH);m.box(q,{.212f,.037f,.28f});
          m.st=S(0xdac597,M_PLY,.68f);m.box(q+vec3{.012f,0,0},{.205f,.021f,.281f});
        }
      }else if(art==3||art==4){
        // Enamel carriage clocks and pocket watches displayed in pairs.
        float r=.148f+.023f*(k%3);
        m.st=pine;m.box(a+up*.05f,{.193f,.05f,.091f});
        a=a+up*(.084f+r);m.st=trim;
        m.cyl(a-vec3{0,0,.066f},a+vec3{0,0,.066f},r,r,16);
        for(float t:{-1.f,1.f})decal(m,a+vec3{-r*.87f*t,-r*.87f,.068f*t},{1.74f*r*t,0,0},{0,r*1.74f,0},quayDial,.14f);
      }else if(art==12||art==15||art==18){
        float H=.22f+.116f*((art+k)%3);
        m.st=iron;m.cyl(a,a+up*H,.14f,.14f,10);
        m.st=trim;for(float y:{0.f,H})m.cyl(a+up*y,a+up*(y+.027f),.218f,.218f,10);
        m.st=S(k%2?0xc05726:0x4389a8,M_RUBBER,.53f);
        for(float y=.044f;y<H-.01f;y+=.057f)m.cyl(a+up*y,a+up*(y+.049f),.18f,.18f,10,false);
      }else if(art==11||art==8){
        for(int j=0;j<2+(k%4);j++){
          vec3 bowl=a+up*(.066f*j);
          m.st=S(k%2?0x335463:0xe8cda5,M_TILE,.22f);
          m.cyl(bowl,bowl+up*.146f,.084f,.201f,12);
          m.st=trim;m.cyl(bowl+up*.143f,bowl+up*.157f,.202f,.202f,12);
          m.st=iron;m.cyl(bowl+up*.157f,bowl+up*.159f,.186f,.186f,12);
        }
      }else{
        float H=.33f+.086f*((art+k)%4);
        m.st=S(col[k%6],M_METAL,.42f,0,.47f);m.cyl(a,a+up*H,.17f,.17f,10);
        m.st=trim;for(float y:{.04f,H*.68f,H-.053f})m.cyl(a+up*y,a+up*(y+.028f),.184f,.183f,10);
        m.st=iron;m.cyl(a+up*H,a+up*(H+.079f),.104f,.081f,9);
      }
    }
    // A small payment display under a long, shaded counter lamp.
    m.st=iron;m.box(c+vec3{1.53f,1.24f,.852f},{.216f,.162f,.122f});
    for(float s:{-1.f,1.f}){
      m.st=hot;m.box(c+vec3{1.53f,1.273f,.852f+s*.129f},{.168f,.072f,.01f});
      m.st=iron;m.cyl(c+vec3{s*1.1f,2.64f,0},c+vec3{s*1.1f,3.54f,0},.018f,.018f,5);
    }
    m.st=iron;m.box(c+up*2.634f,{1.338f,.068f,.189f});
    m.st=hot;m.cyl(c+vec3{-1.23f,2.54f,0},c+vec3{1.23f,2.54f,0},.041f,.041f,9);
    if(art==11){
      m.st=S(0xff651a,M_GLOW,.31f,1);m.cyl(c+vec3{0,1.09f,0},c+vec3{0,1.22f,0},.47f,.38f,13);
      m.st=bar;m.cyl(c+vec3{0,1.22f,0},c+vec3{0,1.61f,0},.41f,.59f,13);
      m.st=trim;hRing(m,c+up*1.611f,.585f,.033f,21);
      m.st=S(0xb24e19,M_PLAIN,.17f,.19f);m.cyl(c+up*1.611f,c+up*1.621f,.55f,.56f,19);
      m.st=trim;m.cyl(c+up*1.605f,c+vec3{.659f,1.967f,0},.022f,.028f,8);
      for(float s:{-1.f,1.f})m.box(c+vec3{s*.598f,1.486f,0},{.137f,.031f,.119f});
      emit.push_back({3,c+vec3{0,1.65f,0}});
    }
    solidBox(c+vec3{-1.91f,0,-1.09f},c+vec3{1.91f,1.03f,1.09f},SF_METAL);
    lights.push_back({c+vec3{0,2.12f,0},rgb(old?0xffab5b:art==11?0xff7127:0x83cfff)*6.8f,9,{},0});
  }
#include "world/QuayFurniture.inc"
  void quayBlock(const Block &b,bool nr){
    bool old=b.special==BK_OLD_TOWN,center=b.i==1&&b.n==1;
    auto &pad=b.pad.front();
    auto trim=S(old?0xa38c71:0x787777,M_STONE,.68f,0,.7f);
    padPoly(pad,CURB,S(old?0x887568:0x726f70,old?M_PAVER:M_CONCRETE,.74f,0,.7f),trim,CURB);
    if(nr)solidPoly(pad,0,CURB,SF_CONCRETE,true);
    auto m=mb();
    const float x=(b.x0+b.x1)*.5f,z=(b.z0+b.z1)*.5f;
    if(center){
      quayMarket(old,nr);
      if(old){
        oldClock(nr);heritageLine(nr);
        quayStall({-920,CURB,259},1,nr);quayStall({-920,CURB,277},3,nr);
        quayStall({-880,CURB,253},4,nr);quayStall({-880,CURB,277},8,nr);
        for(float t:{-1.f,1.f})for(float f:{247.f,267.f,286.f})quayLamp({x+t*11.8f,CURB,f},true,nr);
        for(int j=0;j<2;j++){
          float a=j?16.f:8.f;
          m.st=S(0xc9a371,M_METAL,.46f,0,.67f);
          for(int i=0;i<56;i++){
            auto at=[&](int k){return vec3{-900+a*cosf(k*TAU/56),CURB+.009f,264+a*sinf(k*TAU/56)};};
            m.cyl(at(i),at(i+1),.033f,.033f,5,false);
          }
        }
      }else{
        cutRook(nr);
        quayStall({545,CURB,960},11,nr);quayStall({493,CURB,975},12,nr);quayStall({545,CURB,975},16,nr);
        for(float t:{-1.f,1.f})for(float f:{955.f,976.f})quayLamp({520+t*17,CURB,f},false,nr);
      }
    }else{
      // Mid-block corridors are left clear. Back-to-back buildings step away from the quays.
      int cols=old?2:3;
      float left=b.x0+7.25f,top=b.z0+7.25f,dx=(b.x1-7.25f-left)/cols,dz=z-top;
      int key=671+37*b.n+119*b.i;
      for(int i=0;i<cols;i++)for(int j=0;j<2;j++){
        int seed=key+i*19+j*7;
        float a=left+dx*i+(i?(old?4.f:1.55f+seed%3):0);
        float r=left+dx*(i+1)-(i+1<cols?(old?4.f:2.1f):0);
        float t=top+dz*j+(j?2.36f:0),d=top+dz*(j+1)-(j?0:2.36f);
        if(!old){a+=seed%3;t+=seed%4;}
        int district=old?DS_OLD_TOWN:DS_ROOKERY;
        const auto &s=HCPD::precincts[district];
        if(b.i==s.avenue&&b.n==s.street&&i==s.column&&j==1){
          hPrecinct(district,t,nr);
          continue;
        }
        auto lot=wRect(a,r,t,d);
        if(old)oldHouse(lot,seed,nr);else cutHouse(lot,seed,nr);
      }
      if(old&&b.i==0&&b.n==1){
        // The Long Gallery. Glazed barrel roof over the shop alley.
        for(int i=0;i<11;i++){
          float d=top+(z-top)*2*i/10;
          auto arc=[&](int k){return vec3{x-4.1f*cosf(k*PI/12),5+3*sinf(k*PI/12),d};};
          for(int k=0;k<12;k++){
            auto a=arc(k),c=arc(k+1);
            m.st=S(0xa98251,M_METAL,.33f,.08f,.65f);m.cyl(a,c,.086f,.086f,6);
            if(i==10)continue;
            vec3 e{0,0,(z-top)*.2f};
            if(nr){MB pane(&glass);pane.st=S(0x2b7977,M_PANE,.19f,.048f);pane.quad(a,c,c+e,a+e);}
          }
          if(nr&&i%2==1){
            lights.push_back({{x,5,d},rgb(0xffcd86)*8,10,{},0});
            // Pendant lantern suspended from the actual glazed rib.
            vec3 c{x,5.32f,d};
            m.st=S(0x624b33,M_STEEL,.29f,0,.74f);
            m.cyl(c,c+vec3{0,2.68f,0},.043f,.043f,7);
            m.cyl(c-vec3{0,.16f,0},c+vec3{0,.16f,0},.53f,.134f,10);
            m.st=S(0xffd294,M_GLOW,.31f,.55f);m.ball(c-vec3{0,.382f,0},{.315f,.425f,.315f},12,8);
            m.st=S(0xad8341,M_METAL,.32f,0,.74f);
            hRing(m,c-vec3{0,.41f,0},.318f,.038f,12);
            m.cyl(c-vec3{0,.959f,0},c-vec3{0,.714f,0},.04f,.247f,9);
          }
        }
        decal(m,{x-4,4.76f,b.z1-7.15f},{8,0,0},{0,1.69f,0},quaySign[0],.72f);
      }
      if(!old){
        // Abandoned service track below a catwalk spanning the two retaining rows.
        for(float t:{-.78f,.78f}){
          m.st=S(0x825c48,M_STEEL,.51f,0,.5f);m.box({x,CURB+.038f,z+t},{(b.x1-b.x0)*.48f,.041f,.062f});
        }
        m.st=S(0x7a5442,M_STEEL,.57f,0,.4f);m.box({x,7.63f,z},{1.74f,.17f,6.65f});
        for(float s:{-1.f,1.f}){
          m.box({x+1.6f*s,8.85f,z},{.07f,.065f,6.62f});
          for(int k=-3;k<=3;k++)m.box({x+1.6f*s,8.22f,z+k*1.71f},{.048f,.63f,.048f});
        }
        if(nr)solidBox({x-1.74f,7.46f,z-6.65f},{x+1.74f,7.8f,z+6.65f},SF_METAL);
        quayWire(m,{b.x0+8,7.2f,z-2},{b.x1-8,8.2f,z-2},2.12f,true);
        if(nr)emit.push_back({2,{b.x0+9,.28f,z-.8f}});
      }
    }
    for(float f:{b.z0+5.46f,b.z1-5.46f})for(float l:{b.x0+11,b.x1-11})quayLamp({l,CURB,f},old,nr);
  }
