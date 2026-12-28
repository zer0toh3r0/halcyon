// Overhead commuter routes. Only the flight lights are animated geometry.
// Three cached hulls have the same endpoints and use shared docking gear.
// All coordinates are local with the nose along +X.
static void skyCoach(MB &m,int type,int lod){
  constexpr unsigned liveries[]={0x6a868a,0xac7042,0x535979};
  constexpr unsigned lit[]={0x69e8ff,0xffb949,0xff639b};
  const auto skin=S(liveries[type],M_METAL,.24f,0,.60f),gunmetal=S(0x263344,M_METAL,.27f,0,.72f),
      seam=S(0x0b121e,M_METAL,.44f,0,.54f),sill=S(0x68707a,M_METAL,.33f,0,.78f),
      window=S(0x102234,M_METAL,.125f,0,.91f),strip=S(lit[type],M_GLOW,.24f,.43f);
  const bool near=lod==0,mid=lod<=1;
  int seg=near?20:mid?12:8;
  // Radius changes through stations along the chine and glasshouse.
  struct Section{float x,y,h,w;};
  auto shell=[&](Finish f,const std::initializer_list<Section> &p,float z,float curve){
    Ring ring[16];int n=0;
    for(auto a:p)ring[n++]={{a.x,a.y,z},{0,a.h,0},{0,0,-a.w},f.col,f.mat,f.rough};
    m.st=f;m.loft(ring,n,seg,true,curve);
  };
  const float back=type==1?-.22f:0.f;
  shell(skin,{{-2.27f+back,.13f,.106f,.612f},{-2.17f+back,.104f,.22f,.79f},
    {-1.84f+back,.084f,.31f,.907f},{-1.42f,.058f,.34f,.961f},{-.26f,.038f,.35f,.976f},
    {.90f,.046f,.32f,.956f},{1.59f,.059f,.25f,.893f},{2.04f,.068f,.189f,.742f},
    {2.26f,.083f,.097f,.554f},{2.303f,.084f,.046f,.32f}},0,.64f);
  const float h=type==1?.17f:type==2?-.076f:0.f;
  shell(window,{{-1.92f+back,.234f,.064f,.53f},{-1.44f+back,.36f,.25f,.74f},
    {-.95f+back,.43f,.31f+h,.772f},{-.24f,.44f,.327f+h,.793f},
    {.34f,.423f,.318f+h*.73f,.78f},{.88f,.352f,.223f+h*.51f,.746f},
    {1.53f,.252f,.063f,.655f}},0,.69f);
  shell(gunmetal,{{-2.30f+back,-.042f,.057f,.51f},{-1.85f,-.161f,.19f,.744f},
    {-.42f,-.209f,.225f,.782f},{.74f,-.204f,.211f,.75f},{1.82f,-.104f,.087f,.666f},
    {2.23f,-.012f,.026f,.34f}},0,.66f);
  auto bar=[&](vec3 a,vec3 b,float r,float e,Finish f){m.st=f;m.cyl(a,b,r,e,near?8:5,false);};
  for(float s:{-1.f,1.f}){
    const auto light=S(0xbdeeff,M_GLOW,.17f,.91f),tail=S(0xff143c,M_GLOW,.20f,.75f);
    bar({2.316f,.091f,s*.27f},{2.23f,.095f,s*.61f},.036f,.043f,light);
    bar({2.23f,.095f,s*.61f},{2.033f,.124f,s*.736f},.043f,.025f,light);
    bar({-2.29f+back,.136f,0},{-2.29f+back,.136f,.597f*s},.042f,.046f,tail);
    bar({-2.29f+back,.136f,.597f*s},{-2.14f+back,.14f,.783f*s},.045f,.017f,tail);
    bar({-.87f,.11f,.975f*s},{.83f,.11f,.963f*s},.021f,.020f,strip);
    if(!mid)continue;
    bar({-.98f,-.274f,s*.71f},{1.11f,-.244f,s*.712f},.045f,.030f,seam);
    bar({-.93f,-.317f,s*.71f},{1.04f,-.28f,s*.712f},.014f,.012f,strip);
    bar({-.18f,.33f,.789f*s},{-.36f,.643f+h*.78f,.712f*s},.030f,.043f,skin);
    bar({-.36f,.643f+h*.78f,.712f*s},{-.41f,.763f+h,.483f*s},.042f,.035f,skin);
    if(near){
      bar({.75f,.36f,s*.76f},{.168f,.696f+h*.72f,s*.632f},.025f,.021f,skin);
      for(int k=0;k<8;k++){
        float x=-1.85f+k*.097f;
        bar({x,-.342f,.47f*s},{x+.095f,-.378f,.13f*s},.018f,.024f,sill);
      }
    }
    for(float a:{-1.f,1.f}){
      vec3 hub{a*1.35f,-.075f,1.066f*s};const vec3 up{0,1,0};
      auto collar=[&](float start,float end,float r0,float r1,Finish f,bool cap=false){
        m.st=f;m.cyl(hub+up*start,hub+up*end,r0,r1,seg,cap);
      };
      collar(-.274f,.088f,.389f,.485f,gunmetal,true);
      collar(.059f,.169f,.498f,.459f,skin);
      collar(.169f,.192f,.459f,.397f,sill);
      collar(.192f,.14f,.397f,.354f,seam,true);
      collar(-.23f,-.31f,.415f,.384f,sill);
      collar(-.313f,-.259f,.384f,.268f,seam);
      collar(-.316f,-.28f,.335f,.31f,strip,true);
      collar(-.318f,-.329f,.277f,.282f,gunmetal,true);
      collar(-.331f,-.376f,.153f,.117f,seam,true);
      if(near)for(int j=0;j<12;j++){
        float t=TAU*j/12;
        auto at=[&](float phase,float r){return hub+yawDir(phase)*r-up*.331f;};
        bar(at(t,.14f),at(t+.32f,.286f),.015f,.008f,sill);
      }
    }
  }
  if(mid){
    shell(skin,{{-1.33f+back,.64f+h,.019f,.406f},{-.98f+back,.719f+h,.048f,.527f},
         {-.26f,.749f+h,.036f,.576f},{.36f,.722f+h*.82f,.022f,.455f}},0,.73f);
    for(float x:{-.68f,.57f}){
      bar({x,-.415f,-.39f},{x,-.415f,.39f},.022f,.022f,seam);
      bar({x,-.43f,-.18f},{x,-.43f,.18f},.013f,.013f,strip);
    }
  }
}
static void overhead(MB &m,vec3 p,float yaw,unsigned id,float distance,float t){
  static GpuMesh flight[3][3];
  const int type=(id*7u+(id>>2))%3u, lod=distance<55?0:distance<134?1:2;
  GpuMesh &body=flight[type][lod];
  if(!body.n){
    Mesh a;MB maker(&a);skyCoach(maker,type,lod);body.upload(a);
  }
  const mat4 basis=mAt(p,yaw)*mQuat(qaxis({1,0,0},.032f*sinf(t*1.21f+id)));
  R.inst(&body,basis);
  if(lod>=2)return;
  m.X=basis;
  float signal=1-smooth(.83f,.99f,cosf(t*4.9f+id));
  for(float side:{-1.f,1.f}){
    m.st=S(side>0?0x2ffad9:0xff3345,M_GLOW,.32f,.17f+.78f*(1-signal));
    m.ball({-1.35f,-.005f,1.538f*side},{.093f,.047f,.051f},7,4);
  }
  if(distance<55){
    float k=smooth(55,32,distance)*.88f;
    R.light(p-vec3{0,.57f,0},vec3{.56f,.82f,1.f}*k,6.8f,{0,-1,0},.67f);
  }
}
