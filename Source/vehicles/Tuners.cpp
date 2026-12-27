#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::formedTunerArch(bool rear,float width,float depth,Finish body,Finish metal,bool fasteners) {
  const CarDef &c=sh.d;
  const float axle=rear?c.axR:c.axF, hub=c.wy_(rear), opening=c.ra_(rear);
  const Cuts U=lin(0,1,hi?88:32);
  both(o.body,[&](Pen &k) {
    k.hy=hub;
    auto station=[&](float a,float t,float roll) {
      const float radius=opening-.0010f+width*t;
      const bool sport=kind==VK_SPORT||kind==VK_MUSCLE||kind==VK_COMPACT;
      const float intoBumper=rear?smooth(.74f,.95f,a):smooth(.26f,.05f,a);
      float stop=c.y0+.0015f;
      if(sport)stop+=intoBumper*(rear?.06f:kind==VK_COMPACT?.068f:.018f);
      const float lo=asinf(clampf((stop-hub)/radius,-.72f,.2f));
      float theta=lerpM(lo,PI-lo,a);
      const float x=axle+radius*cosf(clampf(theta,0,PI)), h=hub+radius*sinf(theta);
      // The flank is stored in plan-normal offsets. Correct the actual x
      // position before taking z so even a tapered quarter-panel meets it.
      const vec3 s0=sh.side(x,h);
      vec3 p=sh.side(x+(x-s0.x),h);
      p.x=x; p.y=h;
      float kick=smooth(.001f,.182f,h-c.y0);
      float shape=.82f+.18f*smooth(.0f,.26f,t)-1.0f*smooth(.29f,1.02f,t);
      const float dz=(depth*(.41f+.59f*kick)*shape-.0026f*smooth(.86f,1.f,t));
      p.z+=lerpM(dz,-.022f,roll);
      return p;
    };
    // Hem, bright inlay and outer crown use one analytic profile. Sampling
    // that profile across paint rows keeps its normal continuous.
    k.m.st=rubber;
    k.hy=hub+1.45f;
    k.grid(U,{0,.17f,.65f,1},[&](float a,float f){
      return station(a,.044f*(1.f-sinf(f*1.57079633f)),f*f);
    });
    k.hy=hub;k.m.st=metal;
    k.grid(U,{.044f,.092f,.147f},[&](float a,float t){return station(a,t,0);});
    k.m.st=body;
    const Cuts band=hi?Cuts{.147f,.203f,.273f,.359f,.462f,.573f,.686f,.791f,.88f,.955f,1.f}
                      :Cuts{.147f,.285f,.536f,.763f,1.f};
    k.grid(U,band,[&](float a,float t){return station(a,t,0);},3,nullptr,.014f);
    if(hi&&fasteners) {
      for(int i=0;i<8;i++){
        const vec3 p=station(.099f+.802f*i/7.f,.35f,0);
        k.m.st=trim;
        k.turn(p,{0,0,1},{{.010f,-.004f},{.010f,.002f},{.006f,.002f}},10);
        k.m.st=alu; k.m.cyl(p,p+vec3{0,0,.005f},.0056f,.005f,6);
      }
    }
  });
}

void CarBuild::tunerBlackout(bool rear,Mesh &base,float a,float b,float y,float end,float height,float lift,Finish finish) {
  Mesh &right = &base==&o.part[VP_LAMP_L]?o.part[VP_LAMP_R]:base;
  pair(base,right,[&](Pen &k) {
    k.m.st=finish;
    k.grid(cuts(a,b,hi?.030f:.065f),{-1,-.82f,.82f,1},[&](float t,float v){
      const float w=lerpM(y,end,(t-a)/(b-a)) + v*height*.5f;
      return sh.skin(rear?sh.L-t:t,w,lift - .006f*smooth(.8f,1.f,fabsf(v)));
    },hi ? (a==0?14:15) : 0,nullptr,.015f);
  });
}

void CarBuild::tunerEye(float t,float w,float radius,unsigned col) {
  const vec3 ax = norm(sh.nrm(t,w)*.58f+vec3{.42f,0,0});
  const vec3 p = F(t,w,hi?.032f:-.006f);
  pair(o.part[VP_LAMP_L],o.part[VP_LAMP_R],[&](Pen &k) {
    if(hi) {
      k.m.st=S(0x282e36,M_METAL,.24f,0,.68f);
      k.turn(p, ax, {{radius*1.63f,-.044f},{radius*1.63f,-.004f},{radius*1.45f,.002f}},20);
      projector(k,p,radius,ax);
    } else {
      k.m.st=alu;
      k.turn(p, ax,{{radius*1.45f,-.016f},{radius*1.35f,.004f},{.0001f,.005f}},12);
    }
  });
  glowDisc(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],p+ax*.018f,radius*.92f,col,.79f,ax);
}

void CarBuild::tunerVisor(bool carbon) {
  const Finish smoke=S(0x0b141a,M_METAL,.16f,0,.35f);
  const unsigned ice=carbon?0x95dfff:0xc2f4ff;
  Mesh &b=o.part[VP_BUMP_F], &l=o.part[VP_LAMP_L];
  const float z=hi?.011f:.016f;
  // The lenses and the carrier come away separately from the grille.
  tunerBlackout(false,b,0,.378f,.567f,.579f,.083f,z,smoke);
  tunerBlackout(false,l,.375f,1.023f,.579f,.610f,.077f,z,smoke);
  if(!carbon) {
    tunerBeam(false,b,0,.371f,.573f,.585f,.008f,LT_HEAD_L,ice,z+.004f);
    tunerBeam(false,l,.381f,.987f,.585f,.623f,.012f,LT_HEAD_L,ice,z+.004f);
    for(int j=0;j<3;j++)
      tunerBeam(false,l,.522f+j*.094f,.599f+j*.094f,.568f+j*.006f,.573f+j*.006f,.020f,LT_HEAD_L,0xeaecff,z+.005f,.016f);
    tunerBeam(false,l,.820f,.989f,.590f,.596f,.012f,LT_IND_L,0xff8622,z+.004f);
  } else {
    for(int j=0;j<5;j++) {
      const float u=.454f+j*.069f;
      tunerBeam(false,l,u,u+.043f,.579f+j*.004f,.581f+j*.004f,.041f,LT_HEAD_L,j==0?0xffdb94:ice,z+.005f,.027f);
    }
    tunerBeam(false,b,.13f,.365f,.589f,.594f,.011f,LT_HEAD_L,0xff9023,z+.005f);
    tunerBeam(false,l,.822f,.988f,.605f,.610f,.016f,LT_IND_L,0xff8516,z+.004f);
  }
  o.head=F(.626f,.595f,-.019f);
  // Hemmed leading edge above the module.
  tunerBlackout(false,l,.439f,.837f,.629f,.655f,.015f,.005f,carbon?trim:alu);
}

void CarBuild::tunerCivic() {
  Mesh &b=o.part[VP_BUMP_F], &l=o.part[VP_LAMP_L];
  const Finish alloy=S(0x8c979b,M_METAL,.34f,0,.68f);
  tunerEye(.477f,.596f,.0215f,0xfffcf6);
  tunerEye(.578f,.603f,.0225f,0xdbf8ff);
  tunerEye(.676f,.609f,.0210f,0xdbf8ff);
  o.head=F(.586f,.606f);
  tunerBeam(false,l,.403f,.959f,.639f,.658f,.010f,LT_HEAD_L,0xbce8fb,.003f);
  tunerBeam(false,l,.752f,1.009f,.569f,.61f,.014f,LT_IND_L,0xff9123,.005f);
  tunerBeam(false,l,.96f,1.014f,.657f,.62f,.010f,LT_HEAD_L,0xbce8fb,.003f);
  tunerBlackout(false,o.body,0,.365f,.635f,.638f,.022f,.005f,alloy);
  if(hi)decal(o.body,0,.598f,.158f,.035f,CarSigns::honda[5],1,0,{1,1,1},.015f,12);
  // Bars sit behind the bumper opening, with thick crimped tanks and copper couplings on either side.
  both(b,[&](Pen &k){
    k.m.st=trim;
    k.grid(lin(0,.448f,n(12)),{.245f,.406f},[&](float t,float w){return F(t,w,.072f);});
    const int blades=hi?10:4;
    for(int j=0;j<blades;j++){
      const float w=.251f+.151f*(j+.5f)/blades;
      k.m.st=alloy;
      k.grid(lin(0,.420f,n(8)),{-.005f,.002f,.006f},[&](float t,float y){return F(t,w+y,.052f+fabsf(y)*2.1f);});
    }
    k.m.st=alu;
    k.grid({.346f,.359f,.385f,.397f},{.250f,.399f},[&](float t,float w){return F(t,w,.046f+fabsf(t-.371f));});
    if(hi) {
      k.m.st=S(0xc25622,M_METAL,.34f,0,.42f);
      k.m.tube({F(.390f,.353f,.059f),F(.463f,.351f,.059f),F(.525f,.392f,.097f)},.027f,10);
    }
  });
}

void CarBuild::tunerArcLights() {
  Mesh &l=o.part[VP_LAMP_L];
  tunerBlackout(false,o.part[VP_BUMP_F],0,.438f,.524f,.526f,.097f,.007f,S(0x171f25,M_METAL,.21f,0,.50f));
  tunerBeam(false,o.part[VP_BUMP_F],0,.433f,.516f,.518f,.010f,LT_HEAD_L,0xffdb94,.017f);
  for(int j=0;j<4;j++){
    float t=.112f+.069f*j;
    tunerBeam(false,o.part[VP_BUMP_F],t,t+.042f,.546f,.546f,.010f,LT_HEAD_L,0xffdb94,.018f);
  }
  tunerEye(.558f,.528f,.018f,0xffffff);
  tunerEye(.689f,.554f,.020f,0xacefff);
  o.head=F(.62f,.544f);
  tunerBeam(false,l,.448f,.722f,.518f,.518f,.011f,LT_HEAD_L,0xc0fbff,.006f);
  tunerBeam(false,l,.722f,1.094f,.518f,.545f,.014f,LT_HEAD_L,0xc0fbff,.006f);
  tunerBeam(false,l,.773f,1.095f,.564f,.584f,.010f,LT_HEAD_L,0x98d6ff,.006f);
  tunerBeam(false,l,.844f,1.023f,.544f,.557f,.012f,LT_IND_L,0xff9421,.007f);
}

void CarBuild::tunerTail(const Zone &z) {
  const Finish smoked=S(0x130f16,M_METAL,.21f,0,.36f), crystal=S(0x9ca9be,M_PANE,.04f,0,-.08f);
  lampCase(o.body,o.body,o.pane[VP_BUMP_R],o.pane[VP_BUMP_R],z,.039f,smoked,trim,crystal,.016f);
  Mesh &b=o.body, &gate=o.part[VP_TRUNK];
  const float lift=hi?.0035f:.014f;
  auto strip=[&](float t,float end,float w,float w1,float h,int light=LT_TAIL,float tilt=0) {
    tunerBeam(true,b,t,end,w,w1,h,light,light==LT_TAIL?0xff112a:light==LT_REV?0xfaf8ff:0xff7814,lift,tilt);
  };
  if(kind==VK_CIVIC) {
    o.tail=B(.735f,.821f);
    strip(.633f,.927f,.913f,.927f,.018f);
    strip(.925f,1.117f,.927f,.9f,.017f);
    strip(1.059f,1.113f,.847f,.90f,.014f);
    strip(.737f,1.063f,.81f,.847f,.011f);
    for(int j=0;j<9;j++){
      float t=.66f+.04f*j;
      strip(t,t+.027f,.865f+.002f*j,.868f+.002f*j,.019f);
    }
    strip(.645f,.756f,.75f,.755f,.018f,LT_REV);
    strip(.776f,.934f,.757f,.767f,.018f,LT_IND_L);
    tunerBlackout(true,gate,0,.643f,.894f,.893f,.109f,.006f,smoked);
    tunerBeam(true,gate,0,.644f,.91f,.913f,.012f,LT_TAIL,0xff192b,.014f);
  } else if (kind==VK_NSX) {
    o.tail=B(.614f,.764f);
    for(int lane=0;lane<2;++lane) {
      const float w=.753f+lane*.036f;
      for(int i=0;i<8;++i)strip(.127f+.118f*i,.234f+.118f*i,w,w,.017f,LT_TAIL,.012f);
    }
    strip(.301f,.417f,.705f,.705f,.012f,LT_REV);
    strip(.548f,.768f,.704f,.704f,.014f,LT_IND_L);
    strip(.849f,1.137f,.706f,.711f,.012f);
    strip(.855f,1.137f,.824f,.823f,.012f);
    if(hi)decal(o.body,sh.L,.729f,.219f,.044f,CarSigns::honda[4],1,0,{1,1,1},.005f,10);
  } else if(kind==VK_S2000) {
    o.tail=B(.657f,.694f);
    tunerBlackout(true,gate,0,.458f,.692f,.700f,.051f,.008f,smoked);
    tunerBeam(true,gate,0,.454f,.692f,.700f,.014f,LT_TAIL,0xff1534,.014f);
    strip(.454f,.847f,.700f,.719f,.020f);
    strip(.515f,.568f,.655f,.658f,.015f,LT_REV);
    strip(.601f,.839f,.66f,.666f,.014f,LT_IND_L);
    tunerBeam(true,gate,0,.302f,.810f,.813f,.011f,LT_BRAKE,0xff170a,.006f);
  } else {
    o.tail=B(.626f,.795f);
    const bool ix=kind==VK_PRELUDE_R;
    tunerBlackout(true,gate,0,.385f,.793f,.793f,.093f,.006f,smoked);
    tunerBeam(true,gate,0,.372f,.796f,.796f,.014f,LT_TAIL,0xff1925,.011f);
    if(ix) {
      for(int j=0;j<7;j++) {
        const float t=.388f+.079f*j;
        strip(t,t+.048f,.797f,.797f,.061f,LT_TAIL,.027f);
      }
    } else {
      strip(.374f,.976f,.796f,.816f,.018f);
      strip(.556f,.963f,.776f,.789f,.008f);
    }
    strip(.374f,.488f,.748f,.748f,.012f,LT_REV);
    strip(.579f,.912f,.747f,.747f,.013f,LT_IND_L);
  }
}

void CarBuild::tunerArches(bool rear, float width, float depth, Finish shell, Finish accent, bool studs) {
  const auto &c=sh.d;
  const float wy=c.wy_(rear), axle=rear?c.axR:c.axF, radius=c.ra_(rear);
  const float lo=asinf(clampf((c.y0+.026f-wy)/radius,-.65f,.2f));
  const Cuts U=lin(lo,PI-lo,hi?56:22);
  both(o.body,[&](Pen &k) {
    auto P=[&](float a,float t,float disp) {
      const float u=sinf(a), v=cosf(a), bottom=smooth(lo-.08f,.50f,u);
      const float thick=width*(.62f+.27f*bottom);
      const float r=radius+.0015f+t*thick;
      float x=axle+v*r, h=std::max(c.y0+.001f,wy+u*r);
      h=std::min(h,sh.sh(sh.uOf(x))-c.rs-.003f);
      vec3 p=sh.side(x,h);
      p.z += disp*(.62f+.38f*bottom);
      return p;
    };
    auto rim=[&](float a,float b,float i,float j,Finish f) {
      k.m.st=f;
      k.grid(U,{0,1},[&](float angle,float v){return P(angle,lerpM(a,b,v),lerpM(i,j,v));});
    };
    rim(0,.035f,-.008f,depth*.84f,rubber);
    rim(.035f,.15f,depth*.84f,depth,accent);
    rim(.15f,.38f,depth,depth*.98f,shell);
    rim(.38f,.58f,depth*.98f,depth*.87f,shell);
    rim(.58f,.81f,depth*.87f,depth*.53f,shell);
    rim(.81f,1,depth*.53f,-.002f,shell);
    if (hi && studs) {
      for(int i=0;i<8;i++){
        const vec3 p=P(-.09f+(PI+.18f)*i/7,.38f,depth*.98f);
        k.m.st=trim;
        k.turn(p,{0,0,1},{{.012f,-.004f},{.012f,.002f},{.006f,.002f}},8);
        k.m.st=alu; k.m.cyl(p,p+vec3{0,0,.005f},.006f,.005f,6);
      }
    }
  });
}

void CarBuild::tunerSplit(float off, float lip, Finish metal, int count) {
  const float end=sh.uOf(sh.d.axF+sh.d.ra_(false)+.025f);
  const Finish resin=S(0x12171a,M_METAL,.31f,0,.34f);
  both(o.part[VP_BUMP_F],[&](Pen &k) {
    const Cuts U=cuts(0,end,hi?.045f:.102f,{.4f,.77f});
    auto plate=[&](float a,float b,float e,float f,Finish st){
      k.m.st=st;
      k.grid(U,{0,1},[&](float u,float v) {
        const float tip = smooth(.46f,.9f,u), d=smooth(end+.08f,end-.27f,u);
        const float w=lip+lerpM(a,b,v)+.025f*tip;
        vec3 p=F(u,std::max(sh.d.y0+.028f,w)); p.y=w;
        const vec2 n_=sh.at(sh.n,u);
        return p+vec3{n_.x,0,n_.y} * (lerpM(e,f,v)*d);
      });
    };
    plate(.050f,.015f,-.005f,off*.57f,resin);
    plate(.015f,.011f,off*.57f,off,metal);
    plate(.011f,-.006f,off,off-.005f,resin);
    plate(-.006f,-.005f,off-.005f,-.100f,rubber);
  });
  const float ax=sh.d.axR+sh.d.ra+.009f, fx=sh.d.axF-sh.d.ra_(false)-.009f;
  both(o.body,[&](Pen &k){
    const Cuts U=cuts(0,1,hi?.022f:.055f,{.02f,.06f,.94f,.98f});
    auto blade=[&](float h,float e,float h1,float e1,Finish st){
      k.m.st=st;
      k.grid(U,{0,.5f,1},[&](float t,float v){
        float rear=smooth(.241f,0,t);
        float end=1-smooth(.002f,.104f,t)*smooth(.998f,.882f,t);
        float y=lip+lerpM(h,h1,v)+rear*.018f;
        float x=lerpM(ax,fx,t);
        vec3 p=sh.side(x,std::max(y,sh.d.y0+.010f));
        p.z+=lerpM(e,e1,v)*(1.f-.23f*end);
        p.y=y;
        return p;
      },3,nullptr,.015f);
    };
    blade(.111f,-.009f,.084f,off*.20f,paint);
    blade(.084f,off*.20f,.052f,off*.51f,paint);
    blade(.052f,off*.51f,.025f,off*.69f,resin);
    blade(.025f,off*.69f,.017f,off*.73f,metal);
    blade(.017f,off*.73f,.005f,off*.76f,resin);
    blade(.005f,off*.76f,-.003f,off*.66f,resin);
    blade(-.003f,off*.66f,.0f,-.075f,rubber);
  });
  both(o.part[VP_BUMP_R],[&](Pen &k) {
    const float tip=kind==VK_CIVIC?.385f:kind==VK_NSX?.517f:.338f;
    k.m.st=resin;
    k.grid(lin(0,tip,n(16)),{0,.56f,1},[&](float u,float v) {
      const float y=lerpM(lip+.006f,.263f-.024f*powf(u/tip,3),v);
      vec3 p=B(u,std::max(.227f,y),-.027f); p.y=y; return p;
    },14);
    for(int j=0;j<count;j++){
      const float t=tip*(j+.65f)/count;
      vec3 p=B(t,.237f,-.022f);
      k.m.st=trim;
      k.m.quad({p.x+.090f,.245f,p.z},{p.x-.021f,.245f,p.z},{p.x-.040f,lip-.012f,p.z},{p.x+.180f,lip+.022f,p.z});
      k.m.st=S(0x697177,M_METAL,.34f,0,.62f);
      k.bar({p.x-.021f,.244f,p.z},{p.x-.040f,lip-.010f,p.z},.005f,.004f);
    }
  });
}

void CarBuild::tunerHood(float start,float length,float z,float width,int blades,Finish rim) {
  both(o.part[VP_HOOD],[&](Pen &k){
    k.hy=0;
    auto P=[&](float a,float b,float h){
      const float x=start+length*a + .037f*b;
      const float w=z-.072f*a + width*b*(.84f+.16f*smooth(0,.26f,a)-.28f*smooth(.74f,1.f,a));
      return sh.top(x,w) + vec3{0,h,0};
    };
    k.m.st=S(0x0b1216,M_PLAIN,.35f);
    k.grid(lin(0,1,n(15)),lin(-1,1,n(6)),[&](float a,float b){return P(a,b,hi?.005f:.011f);},15);
    for(float edge:{-1.f,1.f}){
      k.m.st=rim;
      k.grid(lin(0,1,n(15)),{0,.4f,1},[&](float a,float v){
        return P(a,(1-v*.07f)*edge,.012f+.005f*sinf(v*PI));
      });
    }
    const int amount=hi?blades:(blades+1)/2;
    for(int j=0;j<amount;j++) {
      const float a=.050f+.91f*j/amount;
      k.m.st=S(0x41494f,M_METAL,.3f,0,.57f);
      k.grid({0,.18f,1},lin(-1,1,hi?7:3),[&](float v,float b) {
        return P(a+.65f*v/amount,b*.935f,.012f + .026f*(1-v)*(1-.70f*b*b));
      },7,nullptr,.012f);
    }
  });
}

void CarBuild::tunerArcCanopy(){
  // Sweep a single load-bearing arch over the two rollover loops. The polished
  // reveal is continuous around the radius where the roof drops to the shoulders.
  const Finish frame=S(0x8897a5,M_METAL,.23f,0,.88f);
  both(o.body,[&](Pen &k){
    k.hy=.965f;
    const Tab rail={{0,1.228f},{.353f,1.226f},{.531f,1.210f},{.588f,1.191f},
                    {.628f,1.159f},{.724f,.985f},{.763f,.922f}};
    const Cuts U=cuts(0,6,hi?.188f:.42f,{1,2,3,4,5});
    auto arch=[&](float a,float v){
      const int i=std::min(5,int(a));
      float e=a-i;
      const vec2 p=rail[i]+(rail[i+1]-rail[i])*e;
      const float h=sat((1.228f-p.y)/.298f);
      float x=-.821f+.083f*h-(.178f+.236f*h)*v;
      return vec3{x,p.y-.016f*v+.013f*sinf(PI*v)*(1-h),p.x+.032f*v*h};
    };
    k.m.st=paint;
    k.grid(U,lin(0,1,n(9)),arch,14,nullptr,.040f);
    k.m.st=frame;
    k.grid(U,{.010f,.083f},[&](float a,float v){
      return arch(a,v)+vec3{0,.0023f,.002f*smooth(0,3,a)};
    },14,nullptr,.005f);
    k.m.st=trim;
    k.grid(U,{.87f,1.f},[&](float a,float v){return arch(a,v)+vec3{0,.002f,.002f*smooth(0,3,a)};},14,nullptr,.008f);
    for(int j=0;j<3;j++){
      k.m.st=trim;
      k.grid(lin(4.41f+j*.180f,4.52f+j*.180f,3),{.21f,.78f},[&](float a,float v){return arch(a,v)+vec3{0,0,.005f};},15,nullptr,.008f);
    }
  });
  for(float z:{s.seat.z,-s.seat.z}){
    Pen k(&o.body);
    auto ring=[&](float a) {
      const float v=sinf(a), u=cosf(a);
      return vec3{-.946f-.063f*v,.916f+.236f*powf(std::max(0.f,v),.70f),z+.173f*u*(1-.18f*v)};
    };
    std::vector<vec3> bend;
    bend.push_back(ring(0)-vec3{-.012f,.128f,0});
    for(int i=0;i<=n(25);i++) bend.push_back(ring(PI*i/n(25)));
    bend.push_back(ring(PI)-vec3{-.012f,.128f,0});
    k.m.st=frame; k.m.tube(bend,.029f,hi?14:7);
    if(hi){
      for(vec3 &a:bend) a.x-=.024f;
      k.m.st=trim; k.m.tube(bend,.013f,8);
      for(float sign:{-1.f,1.f}){
        const vec3 p={-.936f,.867f,z+.173f*sign};
        k.m.st=trim;k.turn(p,{0,1,0},{{.055f,-.027f},{.052f,.019f},{.045f,.030f},{.030f,.033f}},16);
      }
    }
  }
  Pen g(&o.pane[VP_GLASS_R]),k(&o.body);
  auto P=[](float v,float h){return vec3{-.979f-.043f*h+.022f*v*v,.852f+h*(.218f-.013f*v*v),v*.211f};};
  g.m.st=S(0x367081,M_PANE,.058f,0,.21f);
  g.grid(lin(-1,1,n(16)),{0,1},P);
  k.m.st=trim; k.grid(lin(-1,1,n(16)),{.95f,1.f},[&](float v,float h){return P(v,h)-vec3{.0025f,0,0};},15,nullptr,.010f);
}

void CarBuild::tunerTurbines(){
  both(o.body,[&](Pen &k){
    auto torus=[&](float a,float r,float dz){
      const float x=.680f+cosf(a)*r, y=.524f+sinf(a)*r;
      vec3 p=sh.side(x,y);
      p.z+=dz+(hi?0:.006f);
      return p;
    };
    auto ring=[&](float r0,float z0,float r1,float z1,Finish f){
      k.m.st=f;
      k.grid(lin(0,TAU,hi?40:18),{0,1},[&](float a,float b){
        return torus(a,lerpM(r0,r1,b),lerpM(z0,z1,b));
      });
    };
    const Finish alloy=S(0x858f97,M_METAL,.29f,0,.67f),bronze=S(0xb3825b,M_METAL,.26f,0,.62f);
    ring(.078f,-.004f,.069f,.013f,paint);
    ring(.069f,.013f,.064f,.016f,alloy);
    ring(.064f,.016f,.060f,.007f,bronze);
    ring(.060f,.007f,.001f,.007f,S(0x303a42,M_METAL,.35f,0,.35f));
    if(hi){
      for(int j=0;j<9;j++){
        k.m.st=alloy;
        k.grid({.013f,.036f,.059f},{0,.4f,1},[&](float r,float v){
          return torus(j*TAU/9+r*8.2f+.261f*v,r,.010f+.005f*(1-v));
        });
      }
      ring(.017f,.008f,.014f,.017f,alloy);
      ring(.014f,.017f,.001f,.018f,bronze);
    }
  });
}

void CarBuild::tunerGlassDeck(float corner,float base,float bow,const Zone *over,Finish paintF) {

  Mesh &lidPanel=o.part[VP_TRUNK];
  if(over)panel(lidPanel,lidPanel,*over,paintF,0);
  Pen k(&lidPanel), glass(&o.pane[VP_TRUNK]);
  auto P=lid(true,corner,base,-bow,.0038f,0.f);
  k.hy=glass.hy=0;
  const float a=.134f, b=.902f, span=.69f;
  const Cuts U=cuts(0,1,hi?.056f:.131f,{a,b}), V=cuts(-1,1,hi?.067f:.139f,{-span,span});
  k.m.st=paintF;
  k.grid(U,V,P,14,[&](int i,int j){return U[i]>=a-.0001f&&U[i]<b-.0001f&&V[j]>=-span-.0001f&&V[j]<span-.0001f;});
  const Cuts slots=lin(a,b,n(15)), across=lin(-span,span,n(20));
  glass.m.st=S(0x427589,M_PANE,.048f,0,.08f);
  glass.grid(slots,across,P);
  k.m.st=trim;
  for(float t : {a,b})k.grid({t-.022f,t+.022f},across,[&](float u,float v){return P(u,v)+vec3{0,.007f,0};},15,nullptr,.026f);
  for(float z : {-span,span})k.grid(slots,{z-.028f,z+.028f},[&](float u,float v){return P(u,v)+vec3{0,.009f,0};},15,nullptr,.030f);
  for(int j=0;j<5;j++){
    k.m.st=S(0x161b22,M_METAL,.25f,0,.46f);
    k.grid({0,.35f,1},across,[&](float u,float v){
      return P(.183f+.151f*j+.046f*u,v)+vec3{0,.027f-.019f*u+.009f*(1-v*v),0};
    },15,nullptr,.010f);
  }
  o.pivot[VP_TRUNK]={base,sh.topY(base,0)-.02f,0};
  Pen crossbar(&o.body);crossbar.hy=0;
  crossbar.m.st=trim;
  crossbar.grid(lin(0,1,n(5)),lin(-1,1,n(25)),[&](float u,float v){
    float x0=base-bow*(1-powf(fabsf(v),2.4f));
    return sh.top(lerpM(x0,sh.screen(true,v,0).x,u),v*lerpM(lidZ(base),sh.G(1,0).z,u));
  },1);
  // Finned plenums, a central rail and six intake trumpets under the cover.
  MB &m=crossbar.m;
  m.st=S(0x070b0e,M_PLAIN,.55f);m.roundBox({-1.66f,.807f,0},{.365f,.016f,.504f},.014f);
  for(float z:{-.251f,.251f}) {
    m.st=S(0x863b22,M_METAL,.29f,0,.67f);m.roundBox({-1.664f,.836f,z},{.254f,.041f,.12f},.026f);
    if(hi)for(int j=0;j<8;++j){
      m.st=alu;
      crossbar.bar({-1.856f+.055f*j,.877f,z-.102f},{-1.856f+.055f*j,.877f,z+.102f},.006f,.004f);
    }
    for(int i=0;i<3;i++){
      vec3 v={-1.79f+.141f*i,.832f,z*.31f};
      m.st=alu;crossbar.turn(v,{0,1,0},{{.041f,-.012f},{.046f,.024f},{.059f,.041f},{.050f,.043f},{.027f,.002f}},hi?14:8);
    }
    m.st=S(0x51b9cb,M_GLOW,.31f,.16f);crossbar.bar({-1.936f,.847f,z*1.61f},{-1.402f,.847f,z*1.61f},.007f,.007f);
  }
}

void CarBuild::tunerDuck(float x0,float x1,float width,float rise,Finish topF) {
  // Smooth ducktail pressed into the lid. Both ends taper into the rear quarters.
  Pen k(&o.part[VP_TRUNK]);k.hy=0;
  const Cuts U=lin(-1,1,n(38));
  auto P=[&](float v,float u,float under) {
    const float tip=smooth(.74f,1,fabsf(v)), d=v*v;
    const float x=lerpM(x0,x1,u)+d*(.031f+.085f*u);
    const float z=width*v;
    const float y=sh.topY(x,z)+(.002f+rise*powf(std::max(.0f,u),1.6f))*(1-.82f*tip);
    return vec3{x,y-under,z};
  };
  k.m.st=topF;
  k.grid(U,lin(0,1,n(10)),[&](float v,float u){return P(v,u,0);},3);
  k.m.st=trim;
  k.grid(U,{0,1},[&](float v,float h){return P(v,1,(rise+.021f)*h);});
  k.m.st=alu;
  k.grid(U,{.002f,.007f},[&](float v,float h){return P(v,1,h)-vec3{.0015f,0,0};});
}

void CarBuild::tunerBlade(bool rear,float to,float h,float rise,float span,Finish f,Finish edge) {
  both(o.part[rear?VP_BUMP_R:VP_BUMP_F],[&](Pen &k){
    const Cuts U=cuts(0,1,hi?.018f:.038f,{.85f,.931f,.975f});
    auto shell=[&](float a,float v,float out){
      const float tip=smooth(.55f,1.12f,a), cap=smooth(.862f,1.015f,a);
      const float t=a*to+(.019f*v*tip)-.028f*cap*powf(2*v-1,2);
      const float y=h+tip*rise+span*(.46f+(v-.50f)*(.795f-.216f*tip-.419f*cap));
      float u=rear?sh.L-t:t;
      vec2 nn=sh.at(sh.n,u);
      return sh.tub(u,y)+vec3{nn.x,0,nn.y}*(out*(1-.48f*tip-.33f*cap));
    };
    k.m.st=f;
    k.grid(U,{0,.08f,.18f,.31f,.68f,.82f,.92f,1},[&](float a,float v){
      return shell(a,v,.0015f+.0230f*smooth(0,.27f,v)*smooth(1,.73f,v));
    },14,nullptr,.010f);
    k.m.st=edge;
    k.grid(U,{.28f,.37f},[&](float a,float v){return shell(a,v,.028f);},14,nullptr,.005f);
  });
}

void CarBuild::tunerFinish(){
  const Finish gun=S(0x282e38,M_METAL,.25f,0,.62f), carbonF=S(0x101419,M_METAL,.28f,0,.35f),
               copper=S(0xc18049,M_METAL,.33f,0,.64f), ice=S(0x6ad3e6,M_GLOW,.31f,.112f),
               redF=S(0xdc3420,M_GLOW,.32f,.095f);
  if(kind==VK_CIVIC) {
    formedTunerArch(false,.042f,.012f,paint,trim,false);
    formedTunerArch(true,.05f,.014f,paint,trim,false);
    tunerSplit(.049f,.151f,gun,3);
    if(hi)decal(o.part[VP_TRUNK],sh.L,.876f,.235f,.042f,CarSigns::honda[5],1,0,{1,1,1},.018f,16);
    // A folded roof extension with a recessed black undertray and a thin stop lens
    auto visor=[&](float s,float t,float depth){
      float edge=smooth(.8f,1,s);
      vec3 p=sh.screen(true,.995f*s,.979f);
      p.x+=.049f-(.382f-.061f*edge)*t;
      p.y+=.014f+.013f*sinf(PI*t)+.042f*t-.027f*edge*t-depth;
      p.z+=s*(.026f*t-.02f*edge*t*t);
      return p;
    };
    both(o.part[VP_TRUNK],[&](Pen &k){
      k.hy=1.28f;const Cuts spans=lin(0,1,hi?30:14);
      k.m.st=paint;
      k.grid(spans,lin(0,1,hi?11:6),[&](float s,float t){return visor(s,t,0);},15,nullptr,.029f);
      k.m.st=gun;
      k.grid(spans,{0,.2f,.81f,1},[&](float s,float t){return visor(s,.44f+t*.564f,.038f-.012f*t);},15,nullptr,.011f);
      k.m.st=S(0x73171c,M_METAL,.2f,0,.34f);
      k.grid(lin(0,.52f,10),{.012f,.026f},[&](float s,float t){return visor(s,1.006f,t);});
    });
    both(o.lit[LT_BRAKE],[&](Pen &k){
      k.m.st=S(0xff221b,M_GLOW,.15f,.67f);
      k.grid(lin(0,.52f,10),{.012f,.026f},[&](float s,float t){return visor(s,1.009f,t);});
    });
  } else if(kind==VK_S2000) {
    tunerBlade(false,1.169f,.383f,.010f,.082f,gun,copper);
    tunerBlade(true,1.177f,.546f,-.036f,.057f,carbonF,copper);
    formedTunerArch(false,.036f,.018f,paint,alu,false);
    formedTunerArch(true,.042f,.022f,paint,alu,false);
    tunerSplit(.052f,.141f,copper,2);
    tunerTurbines();
    tunerHood(.924f,.379f,.525f,.073f,6,copper);
    tunerDuck(-1.773f,-1.964f,.665f,.049f,paint);
    // A pair of tapering nacelles aft of the two safety hoops.
    both(o.part[VP_TRUNK],[&](Pen &k) {
      const float z=fabsf(s.seat.z);
      k.hy=0;
      k.m.st=paint;
      k.grid(lin(0,1,n(13)),lin(-1,1,n(12)),[&](float a,float b){
        const float w=.181f*(1-.69f*a);
        float x=-1.330f-.418f*a;
        return sh.top(x,z+b*w)+vec3{0,.089f*powf(sat(1-a),1.6f)*(1-b*b),0};
      },15,nullptr,.018f);
      k.m.st=gun;
      k.grid({0,1},lin(-1,1,n(12)),[&](float v,float b) {
        return sh.top(-1.327f,z+.181f*b)+vec3{0,.089f*(1-b*b)*v,0};
      });
    });
  } else if(kind==VK_NSX) {
    tunerBlade(false,1.206f,.374f,-.053f,.055f,carbonF,alu);
    tunerBlade(true,1.169f,.560f,.017f,.089f,gun,ice);
    formedTunerArch(false,.046f,.031f,paint,trim,false);
    formedTunerArch(true,.068f,.052f,paint,gun,false);
    tunerSplit(.091f,.135f,ice,3);
    tunerHood(1.190f,.259f,.362f,.125f,4,gun);
    tunerBlackout(false,o.part[VP_BUMP_F],.358f,.94f,.243f,.214f,.025f,.012f,gun);
    wingOn(-2.089f,1.064f,.897f,.174f,.037f,.969f);
    both(o.part[VP_TRUNK],[&](Pen &k) {
      k.m.st=carbonF;
      k.grid(lin(0,1,n(6)),{0,1},[&](float t,float v) {
        const float z=.656f+.053f*t,x=-1.967f-.145f*t+.068f*v;
        return vec3{x,lerpM(sh.topY(x,z)-.028f,1.063f,t),z};
      },15,nullptr,.018f);
    });
    // A buttress follows the glass down to the corner intake.
    both(o.body,[&](Pen &k){
      k.hy=.49f;
      const Cuts U=lin(0,1,n(17));
      auto P=[&](float t,float v) {
        const vec3 a=sh.screen(true,.940f,1-t);
        const float z=lerpM(a.z,.588f+.239f*t,v);
        const float x=a.x-.506f*t*v;
        return vec3{x,lerpM(a.y+.021f,sh.topY(x,z)-.009f,v)+.084f*sinf(PI*v),z};
      };
      k.m.st=gun;k.grid(U,lin(0,1,n(8)),P,15,nullptr,.022f);
      k.m.st=alu;k.grid(U,{.08f,.13f},[&](float u,float v){return P(u,v)+vec3{0,.003f,0};});
    });
  } else if(kind==VK_PRELUDE_R){
    tunerBlade(false,1.284f,.433f,.004f,.084f,carbonF,copper);
    tunerBlade(true,1.203f,.534f,.055f,.104f,gun,copper);
    formedTunerArch(false,.046f,.038f,carbonF,copper,true);
    formedTunerArch(true,.070f,.053f,carbonF,copper,true);
    tunerSplit(.086f,.148f,copper,2);
    tunerHood(1.147f,.532f,.434f,.134f,7,copper);
    tunerDuck(-1.855f,-2.181f,.769f,.087f,carbonF);
    // The canards detach with the bumper. No surfaces connect a moving panel to a fixed one.
    both(o.part[VP_BUMP_F],[&](Pen &k) {
      k.hy=.20f;
      for(int i=0;i<2;++i){
        k.m.st=carbonF;
        k.grid(lin(.0f,1,n(12)),{0,1},[&](float a,float v){
          const float t=.682f+.584f*a+.018f*i;
          return F(t,.247f+.048f*i+.065f*a*a+v*.025f,-.006f-v*(.033f+.035f*sinf(PI*a)));
        },15,nullptr,.012f);
      }
    });
    // Slotted clamshell at the base of the rear glass.
    both(o.body,[&](Pen &k){
      k.hy=.5f;
      for(int i=0;i<4;i++){
        k.m.st=gun;
        k.grid(lin(0,.914f,n(13)),{0,1},[&](float b,float v){
          return sh.screen(true,b,.136f+i*.128f+.051f*v)+vec3{-.049f+.036f*v,.029f-.013f*v,0};
        },14,nullptr,.010f);
      }
    });
    // The IX has a duct running back from the quarter pane to the rear shoulder.
    // Keep the duct entirely aft of the front door's trailing edge at full travel.
    both(o.body,[&](Pen &k) {
      auto Q=[&](float a,float h,float f) {
        float from=sh.sX(-.677f,-.683f,h),s0=lerpM(from,.985f,a);
        const vec3 p=sh.G(s0,h);
        float scoop=.052f*smooth(0,.39f,a)*smooth(1.05f,.728f,a)*smooth(.94f,.066f,h);
        return p+vec3{-.010f*f,.009f*f,.004f+scoop+.039f*f};
      };
      k.m.st=carbonF;
      const Cuts U=lin(0,1,n(18));
      k.grid(U,lin(.008f,.916f,n(9)),[&](float a,float h){
        return Q(a,h,0);
      },15,nullptr,.015f);
      for(int i=0;i<4;i++) {
        k.m.st=i==0?copper:gun;
        k.grid(U,{0,.17f,1},[&](float a,float v){
          float h=.055f+i*.197f+v*.112f;
          return Q(a,h,(.14f+v*.78f)*smooth(0,.24f,a)*smooth(1.f,.74f,a));
        },15,nullptr,.012f);
      }
    });
  } else {
    tunerBlade(false,1.311f,.440f,.012f,.067f,gun,alu);
    tunerBlade(true,1.220f,.548f,.029f,.087f,gun,alu);
    formedTunerArch(false,.031f,.015f,paint,alu,false);
    formedTunerArch(true,.043f,.022f,paint,alu,false);
    tunerSplit(.042f,.159f,alu,2);
    tunerDuck(-1.90f,-2.102f,.640f,.035f,paint);
    // A near-black, polished surround visually joins the rear quarter panes and backlight.
    both(o.body,[&](Pen &k){
      k.m.st=S(0x101820,M_METAL,.106f,0,.44f);
      k.grid(lin(0,1,n(19)),lin(0,1,n(11)),[&](float v,float h){
        const vec3 p=sh.G(.965f-.068f*v,h);
        return p+vec3{-.002f,.002f,.004f};
      });
      k.m.st=alu;
      k.grid(lin(.68f,.983f,n(14)),{.011f,.027f},[&](float a,float b){return sh.G(a,b)+vec3{0,0,.007f};});
      k.grid(lin(.026f,.951f,n(18)),{.959f,.968f},[&](float h,float a){
        return sh.G(a,h)+vec3{-.003f,.002f,.009f};
      });
    });
  }
}

void CarBuild::prelude(bool hero) {
  const CarDef &c = sh.d;
  const float dy = drop();
  skinGrid(1.55f, -1.78f);
  inner = S(0x1d1e21, M_PLAIN, .8f);
  seatF = S(0x1b1c1f, M_CLOTH, .85f);
  lining = S(hero ? 0x1a1b1d : 0x55544f, M_CLOTH, .95f);
  pane = S(hero ? 0x20343c : 0x274551, M_PANE, .042f, 0, hero ? .29f : .25f);
  setHelm(.47f, .335f + dy);
  const Finish pit = S(0x050506, M_PLAIN, .95f), gloss = S(0x08090a, M_PLAIN, .16f), amber = S(0xd8690c, M_PLAIN, .10f), lens = S(0xdfe8ec, M_PANE, .03f, 0, -.10f),
               house = hero ? S(0x0b0c0e, M_PLAIN, .32f) : S(0x0c1318, M_METAL, .34f, 0, .45f);

  // --- the nose ---
  const Zone lamp=nose({{.371f,.530f},{.933f,.554f},{1.078f,.602f},{1.062f,.65f},{.860f,.675f},{.382f,.628f}},.012f);
  const Zone grille=nose({{-1,.545f},{.352f,.548f},{.363f,.610f},{-1,.610f}},.007f);

  const float tH = fx(1.862f, .708f).x;
  const Zone lidF = less(nose({fz(-1, .6115f), fz(.47f, .6115f), {tH, .712f}, {tH, 3}, {-1, 3}}, .004f), lamp);
  const Zone mouth = nose({{-1,.248f},{.403f,.259f},{.494f,.385f},{.482f,.415f},{-1,.416f}},.012f);
  const Zone side_ = nose({{.583f,.259f},{.803f,.266f},{.955f,.358f},{.929f,.412f},{.565f,.412f}},.011f);

  const float wm = .362f;
  const Zone mark = both(side_, [=](const At &a) { return a.w - wm; }), duct = both(side_, [=](const At &a) { return wm - .007f - a.w; });
  const float axf = c.axF, axr = c.axR;
  const float tM = fx(1.88f, .425f).x;
  const Zone marker = nose({{tM - .078f, .409f}, {tM + .078f, .409f}, {tM + .078f, .443f}, {tM - .078f, .443f}}, .007f);
  const float tA = fx(1.6f, .54f).x;
  Zone bumpF = both(below({{0, .6115f}, {fz(.47f, .6115f).x, .6115f}, {fz(.52f, .60f).x, .6115f}, {fz(.60f, .58f).x, .551f}, {fz(.7f, .54f).x, .551f}, {tA, .542f}, {tA + .5f, .546f}}, false), [=](const At &a) { return a.x - axf; });
  bumpF = less(bumpF, lamp);

  hole(o.part[VP_BUMP_F], grille, .045f, gloss, pit);
  hole(o.part[VP_BUMP_F], mouth, hero ? .115f : .075f, hero ? paint : gloss, pit);
  hole(o.part[VP_BUMP_F], duct, .070f, gloss, pit);
  panel(o.part[VP_BUMP_F], o.part[VP_BUMP_F], less(less(less(bumpF, mouth), side_), grille), paint);
  lampCase(o.part[VP_LAMP_L], o.part[VP_LAMP_R], o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], lamp, .058f, house, hero ? S(0x0a0b0c, M_PLAIN, .35f) : house, lens);
  onSkin(o.part[VP_BUMP_F], o.part[VP_BUMP_F], marker, amber, .0035f, .004f, .012f);
  if (hi) ribbon(o.part[VP_BUMP_F], o.part[VP_BUMP_F], marker, .001f, .003f, pit, .0008f);
  if (hero)
    strands(o.part[VP_BUMP_F], false, grille, -.012f, netting(.46f, .55f, .62f, .021f), .0024f, S(0x17181a, M_PLAIN, .35f), .004f);
  else {
    strands(o.part[VP_BUMP_F], false, grille, -.012f, rowsOf(0, .44f, .562f, .610f, 3), .0046f, S(0x101113, M_PLAIN, .28f), .014f);

  }
  if (hero) {  // the intercooler behind the mouth, with its piping
    Mesh &b = o.part[VP_BUMP_F];
    const Finish core = S(0x5c6164, M_METAL, .55f, 0, .45f), blue = S(0x6a737b, M_METAL, .34f, 0, .54f);
    const Zone in_ = shrunk(mouth, .004f);
    onSkin(b, b, both(in_, [](const At &a) { return std::min(a.w - .305f, .392f - a.w); }), S(0x1b1d1f, M_METAL, .6f, 0, .4f), -.080f);
    strands(b, false, in_, -.066f, rowsOf(0, .50f, .305f, .392f, 7), .0032f, core, .010f);
    Lines fins;
    for (float t = .012f; t < .47f; t += .016f) fins.push_back({{t, .303f}, {t + .004f, .394f}});
    strands(b, false, in_, -.076f, fins, .0016f, S(0x484d50, M_METAL, .55f, 0, .45f), .003f);
    strands(b, false, mouth, -.012f, {{{0, .350f}, {.52f, .346f}}}, .0060f, S(0x0c0d0e, M_PLAIN, .4f), .010f);
    if (hi) {
      MB m(&b);
      m.st = blue;
      for (float q_ : {-1.f, 1.f}) {
        const vec3 p = nose3(.36f, .33f);
        m.tube({{p.x - .13f, .395f, q_ * .33f}, {p.x - .098f, .335f, q_ * .25f}, {p.x - .096f, .306f, q_ * .12f}, {p.x - .090f, .300f, 0}}, .013f, 10);
        m.tube({{p.x - .16f, .33f, q_ * .56f}, {p.x - .11f, .345f, q_ * .46f}, {p.x - .10f, .372f, q_ * .33f}}, .024f, 10);
      }
    }
  } else
    strands(o.part[VP_BUMP_F], false, mouth, -.020f, rowsOf(0, .52f, .292f, .418f, 4), .0045f, S(0x0e0f10, M_PLAIN, .5f), .012f);
  strands(o.part[VP_BUMP_F], false, duct, -.018f, rowsOf(0, 1.0f, .292f, .356f, 2), .004f, S(0x424950, M_METAL, .33f, 0, .56f), .012f);
  {  // turn signals and running lamps over the ducts
    const float t0 = fz(.632f, .39f).x;
    Mesh none;
    lampCase(o.part[VP_BUMP_F], o.part[VP_BUMP_F], o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], mark, .034f, S(0x8c9296, M_PLAIN, .5f), S(0x3a3d40, M_PLAIN, .5f), lens);
    const Zone out_ = both(shrunk(mark, .003f), [=](const At &a) { return a.t - t0; }), in_ = both(shrunk(mark, .003f), [=](const At &a) { return t0 - .004f - a.t; });
    inside(o.part[VP_BUMP_F], o.part[VP_BUMP_F], out_, -.012f, S(0xe06c08, M_PLAIN, .08f), .0012f, .007f);
    inside(o.part[VP_BUMP_F], o.part[VP_BUMP_F], in_, -.022f, S(0xa8adb0, M_PLAIN, .30f), .0016f, .010f);
    glowZone(o.lit[LT_IND_L], o.lit[LT_IND_R], shrunk(out_, .004f), 0xff9a1e, .5f, -.004f);
    glowZone(o.lit[LT_IND_L], o.lit[LT_IND_R], shrunk(marker, .003f), 0xff9a1e, .35f, .0050f);
  }
  tunerVisor(hero);





















































































  // --- the tail ---
  const float bS = bx(-1.925f, .75f).x;
  const Zone rear_=tail({{.341f,.718f},{1.064f,.718f},{1.158f,.821f},{1.130f,.866f},{.374f,.842f}},.013f);
  const float bT = bz(.708f, .93f).x;
  const Zone lidR = less(tail({{-1, .7235f}, bz(.36f, .7235f), bz(.70f, .82f), {bT, .95f}, {bT, 3}, {-1, 3}}, .004f), rear_);
  const Zone plateR = tail({{-1, .332f}, {.196f, .332f}, {.214f, .350f}, {.222f, .530f}, {-1, .535f}}, .012f);
  Zone bumpR = both(below({{0, .7195f}, {bS - .02f, .7185f}, {bS + .02f, .660f}, {bS + .06f, .648f}, {bS + .7f, .622f}}, true), [=](const At &a) { return axr - a.x; });
  plateWell(o.part[VP_BUMP_R], plateR, .022f);
  panel(o.part[VP_BUMP_R], o.part[VP_BUMP_R], less(bumpR, plateR), paint);
  tunerTail(rear_);












  // --- the flanks ---
  coupeDoor({{.668f, .256f}, {.704f, .46f}, {.703f, .68f}, {.664f, .815f}, {.638f, 3}, {-.556f, 3}, {-.560f, .90f}, {-.606f, .70f}, {-.592f, .47f}, {-.512f, .256f}}, .012f, inner,
            seatF);












  if(hero) fuelDoor(-1.718f,-1.563f,.774f,.927f);
  else fuelDoor(-1.665f,-1.508f,.723f,.886f);

  // --- lids, and everything that is left over ---
  const Finish hoodF = hero ? S(0x11151b, M_METAL, .21f, 0, .22f) : paint;
  carbon = hero;
  const float uh = tH, ur = sh.L - bT;
  bonnet(sh.lip(uh, sh.over(uh)).x, .892f, .109f, &lidF, hoodF);
  deck(sh.lip(ur, sh.over(ur)).x, -1.673f, .069f, &lidR, paint);
  if (carbon) weave(lidF);
  restOfBody(paint);
  if (hero && hi) {  // flush pins hold it down
    for (float q_ : {-1.f, 1.f}) {
      const vec3 p = sh.top(1.945f, .335f * q_), n1 = norm(cross(sh.top(1.945f, .345f * q_) - sh.top(1.945f, .325f * q_), sh.top(1.955f, .335f * q_) - sh.top(1.935f, .335f * q_)));
      const vec3 up = n1.y < 0 ? -n1 : n1;
      Pen k(&o.part[VP_HOOD]);
      k.m.st = S(0xc9ced2, M_METAL, .16f, 0, .95f);
      k.turn(p, up, {{.036f, 0}, {.036f, .0030f}, {.033f, .0045f}, {.024f, .0045f}, {.0225f, .0020f}, {.0205f, .0020f}, {.0195f, .0060f}, {.016f, .0085f}, {.0005f, .0090f}}, 28);
      const vec3 f = norm(vec3{1, -dot(vec3{1, 0, 0}, up), 0}), r = norm(cross(f, up));
      k.m.st = S(0xb8bdc2, M_METAL, .2f, 0, .95f);
      k.bar(p + up * .010f - r * .030f - f * .006f, p + up * .010f + r * .030f + f * .006f, .0035f, .0022f, up);
      k.m.cyl(p + up * .006f - r * .034f, p + up * .013f - r * .034f, .006f, .005f, 10);
    }
  }

  // --- the cabin ---
  greenhouse({{.653f,.80f},{.621f,.895f},{-.147f,1.221f},{-.39f,1.244f},{-.55f,1.251f},{-.562f,.805f}},.008f,
            {{{{.476f,.887f},{-.473f,.980f},{-.497f,1.182f},{-.241f,1.174f},{.114f,1.045f}},.016f,.011f,0,rubber},
             {{{-.601f,.993f},{-1.226f,1.068f},{-.805f,1.169f},{-.614f,1.181f}},.015f,.009f,-1,rubber}},
            hero ? gloss : paint,gloss,gloss,nullptr);




  bigPane(false, o.body, o.pane[VP_GLASS_F], .07f, .030f, .045f, .040f);
  bigPane(true, o.body, o.pane[VP_GLASS_R], .07f, .042f, .045f, .045f, 0, true);
  if (!hero && hi) {  // glass sunroof
    Pen k(&o.body);
    k.hy = 0;
    auto R_ = [&](float x, float z, float up) {
      const float s_ = sat((sh.G(0, 1).x - x) / (sh.G(0, 1).x - sh.G(1, 1).x));
      return sh.roof(s_, z / sh.G(s_, 1).z) + vec3{0, up, 0};
    };
    auto rz = [&](float x, float z) { return convex({{-.555f, -.40f}, {-.193f, -.40f}, {-.193f, .40f}, {-.555f, .40f}}, {x, z}, .05f); };
    Pen::Carve q;
    k.m.st = S(0x070809, M_PLAIN, .5f);
    k.carve(lin(-.60f, -.07f, 18), lin(-.44f, .44f, 26), [&](float x, float z) { return R_(x, z, .0012f); }, [&](float x, float z) { return rz(x, z); }, q);
    q.depth = .006f;
    k.m.st = S(0x0b0e10, M_METAL, .05f, 0, .35f);
    k.carve(lin(-.60f, -.07f, 18), lin(-.44f, .44f, 26), [&](float x, float z) { return R_(x, z, .0050f); }, [&](float x, float z) { return rz(x, z) - .012f; }, q);
  }
  mirror(sh.side(.545f, sh.sh(sh.uOf(.545f)) - .012f), {.500f, .925f, .925f}, {.066f, .066f, .100f}, gloss, gloss);
  flapHandle(-.385f, .722f, paint);
  if (hi) {
    SeatDef q;
    q.face = S(hero ? 0x1a1b1e : 0x26282b, M_CLOTH, .9f);
    q.wing = S(0x141517, M_CLOTH, .85f);
    q.back = S(0x101113, M_PLAIN, .6f);
    q.stitch = hero ? rgb(0x2a4ed0) : rgb(0x4a4d52);
    q.tomb = q.holes = hero;
    q.wingUp = hero ? .090f : .062f;
    for (float z : {s.seat.z, -s.seat.z}) {
      sculptedSeat(o.body, {s.seat.x, s.seat.y + dy, z}, q);
      if (hero) belts(o.body, {s.seat.x, s.seat.y + dy, z}, q, S(0x1438b4, M_CLOTH, .7f));
    }
    rearBench(o.body, {-.90f, .50f + dy * .5f, 0}, .56f, q.face, .42f, .44f);
    shelf(-1.20f, .925f, .68f);
    quarterTrim(-1.42f, -.57f, 1, inner);
    cabin(.86f, -1.26f, .895f, .74f, .255f, hero ? S(0x18191b, M_PLAIN, .78f) : S(0x2b2c2f, M_PLAIN, .78f), S(0x3b3d41, M_PLAIN, .45f), hero);
  }

  // --- lips, skirts, wing, pipes ---
  const float t1 = sh.uOf(c.axF + c.ra_(false)) - .004f, r1 = sh.L - sh.uOf(c.axR - c.ra) - .004f;
  if (hero)
    sweep(o.part[VP_BUMP_F], false, 0, t1, {{.000f, .283f}, {.006f, .277f}, {.018f, .225f}, {.030f, .180f}, {.031f, .160f}, {.024f, .150f}, {-.05f, .150f}}, paint);
  else
    sweep(o.part[VP_BUMP_F], false, 0, t1, {{.000f, .262f}, {.005f, .256f}, {.012f, .205f}, {.014f, .176f}, {.008f, .168f}, {-.05f, .168f}}, paint);


  sweep(o.part[VP_BUMP_R], true, 0, r1, {{.000f, .262f}, {.005f, .256f}, {.012f, .212f}, {.013f, .188f}, {.005f, .180f}, {-.06f, .184f}}, paint);
  tunerFinish();
  if (hi) for (int lr : {-1,1})
    decal(o.part[lr>0 ? VP_DOOR_FR:VP_DOOR_FL], sh.uOf(-.313f), .350f, .220f, .045f, CarSigns::honda[hero?2:1], lr, 0, {1,1,1}, .005f);
  if (hi) lettering(o.part[VP_BUMP_R], sh.L, .677f, .336f, 8);
















  const float rp = hero ? .045f : .030f;
  if (hero) {
    Pen k(&o.part[VP_BUMP_R]);
    k.m.st = S(0xaeb4b8, M_METAL, .18f, 0, .95f);
    k.turn({-2.245f, .195f, .42f}, {1, 0, 0}, {{rp * .86f, .22f}, {rp * .90f, .01f}, {rp * .93f, -.004f}, {rp * 1.04f, -.004f}, {rp * 1.06f, .006f}, {rp, .012f}, {rp, .30f}}, 28);
    k.m.st = pit;
    k.turn({-2.12f, .195f, .42f}, {-1, 0, 0}, {{rp * .92f, 0}, {.0005f, .001f}}, 20);
  } else
    for (float z : {.375f, .445f}) {
      Pen k(&o.part[VP_BUMP_R]);
      k.m.st = S(0xaeb4b8, M_METAL, .18f, 0, .95f);
      k.turn({-2.235f, .190f, z}, {1, 0, 0}, {{rp * .86f, .22f}, {rp * .88f, .004f}, {rp * .92f, 0}, {rp, 0}, {rp, .26f}}, hi ? 24 : 8);
      k.m.st = pit;
      k.turn({-2.13f, .190f, z}, {-1, 0, 0}, {{rp * .90f, 0}, {.0005f, .001f}}, 16);
    }
  underside(.150f + dy, 2.05f, -2.10f, .72f);
  hondaBay(.95f, 2.02f, .66f, .28f, .74f, false, hero ? 0xb0181c : 0x1a1b1d, hero ? 0x1238b8 : 0x0c0c0d);
  boot(-2.08f, -1.40f, .62f, .36f, .90f);
  o.plate[0] = on(0, .468f, .037f);
  o.plate[1] = on(sh.L, .432f, -.014f);
  o.plateOn[0] = VP_BUMP_F;
  o.plateOn[1] = VP_BUMP_R;
  if (hero)
    for (float &v : o.plate[0].m) v = 0;  // only the two holes where one would go
  if (hero && hi)
    both(o.part[VP_BUMP_F], [&](Pen &k) {
      k.m.X = on(fz(.075f, .478f).x, .478f);
      k.m.st = pit;
      k.m.cyl({0, 0, 0}, {0, 0, .0012f}, .0065f, .0065f, 12);
    });
}

void CarBuild::pipe(vec3 p, float r) {  // a bright tail pipe with a rolled end
  Pen k(&o.part[VP_BUMP_R]);
  k.m.st = S(0x9ca2a6, M_METAL, .34f, 0, .85f);
  k.turn(p, {1, 0, 0}, {{r * .86f, .20f}, {r * .88f, .010f}, {r * .92f, -.003f}, {r * 1.02f, -.003f}, {r * 1.05f, .006f}, {r, .012f}, {r, .28f}}, hi ? 26 : 8);
  k.m.st = S(0x050506, M_PLAIN, .95f);
  k.turn(p + vec3{.09f, 0, 0}, {-1, 0, 0}, {{r * .90f, 0}, {.0005f, .001f}}, 16);
}

void CarBuild::keyhole(float y) {
  if (!hi) return;
  MB m(&o.part[VP_TRUNK]);
  m.X = on(sh.L - .215f, y);
  m.st = chrome;
  m.cyl({0, 0, 0}, {0, 0, .003f}, .0115f, .010f, 14);
  m.st = dark;
  m.box({0, 0, .0032f}, {.0014f, .006f, .0004f});
}

void CarBuild::civic() {
  const CarDef &c = sh.d;
  skinGrid(1.55f, -1.72f);
  const vec3 redc = rgb(0xa80f14);
  inner = S(0x17181a, M_PLAIN, .8f);
  seatF = S(redc, M_CLOTH, .92f);
  lining = S(0x45464a, M_CLOTH, .95f);
  pane = S(0x234046, M_PANE, .05f, 0, .18f);
  setHelm(.46f, .335f);
  const Finish pit = S(0x050506, M_PLAIN, .95f), gloss = S(0x0b0c0d, M_PLAIN, .35f), amber = S(0xd8690c, M_PLAIN, .10f), lens = S(0xdfe8ec, M_PANE, .03f, 0, -.10f),
               house = S(0x333b43, M_METAL, .17f, 0, .76f);
  // --- the nose ---
  const Zone lamp=nose({{.373f,.539f},{.742f,.554f},{1.018f,.594f},{1.089f,.665f},{.959f,.677f},{.39f,.655f}},.016f);
  const Zone grille=nose({{-1,.545f},{.343f,.545f},{.37f,.654f},{-1,.654f}},.012f);


  const Zone mouth=nose({{-1,.232f},{.464f,.237f},{.559f,.389f},{.514f,.426f},{-1,.421f}},.024f);
  const float tA = fx(1.6f, .53f).x;
  const Zone bumpF = less(both(below({{0, .513f}, {fz(.38f, .52f).x, .519f}, {fz(.47f, .52f).x, .560f}, {fx(1.80f, .55f).x, .572f}, {tA, .556f}, {tA + .5f, .550f}}, false), [=](const At &a) { return a.x - c.axF; }), lamp);
  hole(o.body, grille, .040f, paint, pit);
  hole(o.part[VP_BUMP_F], mouth, .101f, gloss, pit);
  {
    Zone duct=nose({{.602f,.25f},{.78f,.264f},{.968f,.436f},{.682f,.433f},{.586f,.389f}},.024f);
    Mesh &apron=o.part[VP_BUMP_F];
    hole(apron,duct,.067f,trim,pit);
    panel(apron,apron,less(less(bumpF,mouth),duct),paint);
    both(apron,[&](Pen &k){
      for(int i=0;i<3;i++){
        float h=.295f+.047f*i;
        k.m.st=i==2?house:trim;
        k.grid(lin(.624f,.775f+i*.052f,hi?10:4),{0,.4f,.9f,1},[&](float t,float v){
          return F(t,h+.014f*v+.006f*(t-.63f),.041f-.026f*sinf(PI*v));
        },3,nullptr,.009f);
      }
    });
  }
  lampCase(o.part[VP_LAMP_L], o.part[VP_LAMP_R], o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], lamp, .084f, gloss, gloss, lens, .014f);
  if (hi) {
    // The mesh sits behind a narrow, body-coloured surround. The lower intake has separate braces.
    Pen surround(&o.body);
    auto bezel = [&](float a, float b, Finish f, float off) {
      surround.m.st = f;
      trace(surround, {0, .598f}, [&](vec2 p) { return grille(where(fabsf(p.x), p.y)); },
            [&](vec2 p, float d) { return sh.skin(p.x, p.y, d); }, a, b, off, .003f);
    };
    bezel(-.008f, -.004f, gloss, .0010f);
    bezel(-.005f, .003f, house, .0030f);
    strands(o.body, false, grille, -.018f, netting(.37f, .522f, .689f, .017f), .0018f, S(0x282c30, M_METAL, .34f, 0, .52f), .004f);
  }
  tunerCivic();

























































  side_(flank({{.955f, .652f}, {1.015f, .652f}, {1.015f, .678f}, {.955f, .678f}}, .011f));
  // --- the tail ---
  const Zone rear_=tail({{.594f,.707f},{.935f,.727f},{1.115f,.827f},{1.153f,.919f},{.923f,.962f},{.659f,.951f},{.591f,.89f}},.021f);

  const Zone gate = less(tail({{-1, .590f}, bz(.660f, .590f), {bz(.705f, .95f).x, .93f}, {bz(.705f, .95f).x, 3}, {-1, 3}}, .010f), rear_);
  const Zone plateR = tail({{-1, .642f}, {.318f, .642f}, {.345f, .668f}, {.362f, .800f}, {.345f, .818f}, {-1, .822f}}, .014f);
  const float bS = bx(-1.86f, .60f).x;
  const Zone bumpR = both(below({{0, .586f}, {bz(.6f, .58f).x, .586f}, {bS, .586f}, {bS + .2f, .570f}, {bS + .6f, .560f}}, true), [=](const At &a) { return c.axR - a.x; });
  // The pair of moulded recesses sit above the rear lip, with a rising painted floor in each.
  const Zone slots = tail({{.008f, .278f}, {.584f, .280f}, {.607f, .294f}, {.608f, .326f}, {.587f, .333f}, {.008f, .329f}}, .014f);
  plateWell(o.part[VP_TRUNK], plateR, .018f);
  if (hi) {
    hole(o.part[VP_BUMP_R], slots, .040f, paint, gloss);
    ribbon(o.part[VP_BUMP_R], o.part[VP_BUMP_R], slots, .0015f, .004f, paint, .00083f, .004f);
    sweep(o.part[VP_BUMP_R], true, .005f, .611f, {{-.036f, .322f}, {-.009f, .287f}, {-.005f, .276f}}, paint);
  } else {
    const Zone shade = tail({{.045f, .292f}, {.560f, .288f}, {.596f, .302f}, {.580f, .322f}, {.045f, .314f}}, .008f);
    onSkin(o.part[VP_BUMP_R], o.part[VP_BUMP_R], shade, S(0x989898, M_CARPAINT, .38f), .0012f);
  }
  const Zone bumper = less(bumpR, rear_);
  panel(o.part[VP_BUMP_R], o.part[VP_BUMP_R], hi ? less(bumper, slots) : bumper, paint);
  tunerTail(rear_);























  // --- the flanks ---
  coupeDoor({{.655f, .250f}, {.690f, .45f}, {.690f, .70f}, {.660f, .845f}, {.640f, 3}, {-.520f, 3}, {-.525f, .92f}, {-.560f, .70f}, {-.545f, .45f}, {-.470f, .250f}}, .012f, inner, seatF);
  fuelDoor(-1.500f, -1.340f, .745f, .895f);




  // --- lids ---
  bonnet(1.900f, 1.019f, .095f, nullptr, paint);
  const float ur = sh.L - bz(.705f, .95f).x;
  const Zone gate2 = less(gate, plateR);
  deck(sh.lip(ur, sh.over(ur)).x, -1.955f, .050f, &gate2, paint);
  seams.push_back(gate);
  restOfBody(paint);
  // --- the cabin ---
  greenhouse({{.632f,.80f},{.61f,1.01f},{.284f,1.32f},{-.25f,1.345f},{-.519f,1.336f},{-.524f,.80f}},.012f,
            {{{{.525f,.95f},{-.464f,1.009f},{-.471f,1.259f},{.176f,1.244f},{.517f,1.046f}},.03f,.014f,0,rubber},
             {{{-.577f,1.014f},{-1.551f,1.136f},{-1.469f,1.24f},{-.596f,1.263f}},.029f,.012f,-1,rubber}},
            paint,gloss,gloss,nullptr);



  bigPane(false, o.body, o.pane[VP_GLASS_F], .07f, .030f, .045f, .040f);
  bigPane(true, o.part[VP_TRUNK], o.pane[VP_GLASS_R], .07f, .050f, .045f, .040f, 0, true);
  o.pivot[VP_TRUNK] = {c.C[2].x, c.C[2].y + .03f, 0};
  mirror(sh.side(.560f, sh.sh(sh.uOf(.560f)) - .012f), {.520f, .955f, .910f}, {.068f, .070f, .098f}, gloss, gloss);
  flapHandle(-.390f, .745f, paint);
  if (hi) {
    SeatDef q;
    q.face = S(redc, M_CLOTH, .95f);
    q.wing = S(redc * .82f, M_CLOTH, .92f);
    q.back = S(0x151517, M_PLAIN, .6f);
    q.stitch = redc * .55f;
    q.tomb = q.holes = true;
    q.wingUp = .088f;
    for (float z : {s.seat.z, -s.seat.z}) sculptedSeat(o.body, {s.seat.x, s.seat.y, z}, q);
    rearBench(o.body, {-.98f, .50f, 0}, .60f, S(0x1b1c1f, M_CLOTH, .9f), .40f, .46f);
    shelf(-1.30f, .900f, .68f);
    quarterTrim(-1.80f, -.54f, 1, inner);
    cabin(.95f, -1.32f, .908f, .73f, .245f, S(0x1b1c1f, M_PLAIN, .80f), S(redc, M_CLOTH, .9f), true);
  }
  // --- lips, skirts, wing, pipe, names ---
  const float t1 = sh.uOf(c.axF + c.ra_(false)) - .004f, r1 = sh.L - sh.uOf(c.axR - c.ra) - .004f;
  sweep(o.part[VP_BUMP_F], false, 0, t1, {{.000f, .262f}, {.0034f, .256f}, {.01986f, .205f}, {.024f, .168f}, {.016f, .158f}, {-.05f, .158f}}, paint);

  sweep(o.part[VP_BUMP_R], true, 0, r1, {{.000f, .275f}, {.006f, .269f}, {.016f, .215f}, {.018f, .180f}, {.008f, .170f}, {-.06f, .176f}}, paint);
  tunerFinish();





  for(float z:{-.509f,.509f})pipe({-2.07f,.188f,z},.044f);
  underside(.150f, 1.90f, -1.95f, .68f);
  hondaBay(1.02f, 1.86f, .62f, .28f, .74f, false, 0xb0181c);
  boot(-1.96f, -1.36f, .60f, .34f, .88f);
  o.plate[0] = on(0, .468f, .037f);
  o.plate[1] = on(sh.L, .728f, -.010f);
  o.plateOn[0] = VP_BUMP_F;
  o.plateOn[1] = VP_TRUNK;
}

void CarBuild::s2000() {
  const CarDef &c = sh.d;
  skinGrid(1.42f, -1.72f);
  const vec3 redc = rgb(0x8e1418);
  inner = S(0x161719, M_PLAIN, .8f);
  seatF = S(redc, M_PLAIN, .55f);
  lining = S(0x151618, M_CLOTH, .95f);
  pane = S(0x22414a, M_PANE, .05f, 0, .16f);
  setHelm(.46f, .325f);
  const Finish pit = S(0x050506, M_PLAIN, .95f), gloss = S(0x0a0b0c, M_PLAIN, .30f), amber = S(0xd8690c, M_PLAIN, .10f), lens = S(0xdfe8ec, M_PANE, .03f, 0, -.10f),
               house = S(0x6f7579, M_PLAIN, .40f), black = S(0x0b0c0e, M_PLAIN, .22f);
  // --- the nose: no grille, only a mouth ---
  const Zone lamp=nose({{.431f,.475f},{.738f,.477f},{1.120f,.538f},{1.188f,.616f},{1.031f,.619f},{.490f,.585f}},.011f);
  const Zone mouth=nose({{-1,.204f},{.429f,.226f},{.526f,.350f},{.508f,.372f},{-1,.373f}},.014f);
  const Zone duct=nose({{.657f,.218f},{.864f,.213f},{.974f,.310f},{.914f,.356f},{.612f,.356f}},.013f);


  const float tL = fz(.55f, .50f).x, tA = fx(1.6f, .50f).x;
  const Zone bumpF = less(both(below({{0, .92f}, {tL - .08f, .92f}, {tL, .60f}, {tL + .08f, .550f}, {tA, .543f}, {tA + .5f, .505f}}, false), [=](const At &a) { return a.x - c.axF; }), lamp);
  hole(o.part[VP_BUMP_F], mouth, .110f, gloss, pit);
  hole(o.part[VP_BUMP_F], duct, .042f, S(0x2d353d,M_METAL,.34f,0,.45f), pit);
  panel(o.part[VP_BUMP_F], o.part[VP_BUMP_F], less(less(bumpF, mouth), duct), paint);
  lampCase(o.part[VP_LAMP_L], o.part[VP_LAMP_R], o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], lamp, .110f, gloss, black, lens);
  if (hi) {
    strands(o.part[VP_BUMP_F], false, mouth, -.030f, rowsOf(0, .60f, .205f, .360f, 4), .005f, S(0x0e0f10, M_PLAIN, .5f), .014f);
    strands(o.part[VP_BUMP_F], false, duct, -.010f, rowsOf(.6f, .99f, .231f, .346f, 3), .005f, S(0x596168, M_METAL, .32f, 0, .53f), .012f);
  }
  tunerArcLights();






















  side_(flank({{.825f, .630f}, {.878f, .630f}, {.878f, .655f}, {.825f, .655f}}, .011f));
  // --- the tail ---
  const Zone rear_=tail({{.415f,.615f},{.851f,.613f},{1.055f,.684f},{1.062f,.757f},{.415f,.765f}},.014f);
  const float bT = bz(.70f, .93f).x;
  const Zone lidR = less(either(tail({{-1, .601f}, bz(.375f, .601f), bz(.392f, .700f), {bz(.392f, .7f).x, 3}, {-1, 3}}, .006f), tail({{-1, .764f}, bz(.52f, .764f), {bT, .95f}, {bT, 3}, {-1, 3}}, .004f)), rear_);
  const Zone plateR = tail({{-1, .380f}, {.180f, .380f}, {.200f, .400f}, {.200f, .535f}, {-1, .540f}}, .014f);
  const float bS = bx(-1.80f, .60f).x;
  const Zone bumpR = both(below({{0, .598f}, {bz(.4f, .59f).x, .598f}, {bz(.5f, .59f).x, .612f}, {bS, .612f}, {bS + .15f, .600f}, {bS + .6f, .600f}}, true), [=](const At &a) { return c.axR - a.x; });
  plateWell(o.part[VP_BUMP_R], plateR, .020f);
  panel(o.part[VP_BUMP_R], o.part[VP_BUMP_R], less(less(bumpR, plateR), rear_), paint);
  tunerTail(rear_);



















  // --- the flanks ---
  coupeDoor({{.480f, .235f}, {.520f, .42f}, {.525f, .64f}, {.500f, .790f}, {.480f, 3}, {-.640f, 3}, {-.660f, .84f}, {-.690f, .66f}, {-.660f, .43f}, {-.570f, .235f}}, .014f, inner, S(redc, M_PLAIN, .55f));
  fuelDoor(-.990f,-.830f,.739f,.864f);
  // --- lids ---
  bonnet(1.780f, .733f, .129f, nullptr, paint);
  const float ur = sh.L - bT;
  deck(sh.lip(ur, sh.over(ur)).x, -1.255f, .040f, &lidR, paint);
  restOfBody(paint);








  // --- the cockpit, open to the sky ---
  bigPane(false, o.body, o.pane[VP_GLASS_F], .06f, .034f, .040f, .040f);
  {
    MB m(&o.body);
    m.st = black;
    std::vector<vec3> f;
    const int N = hi ? 9 : 3;
    for (float h : lin(0, .955f, N)) f.push_back(sh.screen(false, -1, h) + vec3{-.004f, 0, -.004f});
    for (float b : lin(-.955f, .955f, hi ? 14 : 4)) f.push_back(sh.screen(false, b, .995f) + vec3{-.010f, .004f, 0});
    for (float h : lin(.955f, 0, N)) f.push_back(sh.screen(false, 1, h) + vec3{-.004f, 0, .004f});
    m.tube(f, .0235f, hi ? 14 : 5);
  }
  auto sill = [&](Mesh &l, Mesh &r, float x0, float x1) {  // the padded edge one rests an elbow on, and the wall under it
    pair(l, r, [&](Pen &k) {
      k.m.st = S(0x101113, M_PLAIN, .6f);
      k.hy = -2;
      k.grid(lin(x0, x1, n(16)), {0, 1, 2, 3}, [&](float x, float v) {
        const float u = sh.uOf(x), y = sh.sh(u);
        const vec2 g = sh.lip(u, sh.over(u) - .004f);
        static const vec2 q[] = {{0, .001f}, {.018f, .008f}, {.056f, .004f}, {.074f, -.030f}};
        const int i = std::min(2, (int)v);
        const vec2 p = q[i] + (q[i + 1] - q[i]) * (v - i);
        return vec3{x, y + p.y, g.y - p.x};
      });
      k.m.st = inner;
      k.in = true;
      k.grid(lin(x0, x1, n(8)), {0, 1}, [&](float x, float v) {
        const float u = sh.uOf(x);
        const vec2 g = sh.lip(u, sh.over(u));
        return vec3{x, lerpM(sh.sh(u) - .028f, .24f, v), g.y - .074f - .02f * v};
      });
      k.in = false;
    });
  };
  sill(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], .50f, -.645f);
  sill(o.body, o.body, -.650f, -1.22f);
  sill(o.body, o.body, .69f, .505f);
  {  // the roof lies folded behind the seats
    Pen k(&o.body);
    k.m.st = S(0x131314, M_CLOTH, .95f);
    k.hy = 0;
    k.grid(lin(0, 1, n(12)), lin(-1, 1, n(18)), [&](float a, float b) {
      const float e = 1 - powf(fabsf(b), 6);
      return vec3{lerpM(-.985f, -1.275f + .035f * b * b, a), .868f + .048f * sinf(sat(a * 1.02f) * PI) * e + .010f * sinf(a * 19) * e * sinf(a * PI), b * .735f};
    });
    k.m.st = S(0x101011, M_CLOTH, .95f);
    k.m.quad({-.985f, .24f, .72f}, {-.985f, .24f, -.72f}, {-.985f, .872f, -.735f}, {-.985f, .872f, .735f});
    tunerArcCanopy();














  }
  mirror(sh.side(.405f, sh.sh(sh.uOf(.405f)) - .010f), {.375f, .900f, .925f}, {.070f, .060f, .094f}, gloss, black);
  flapHandle(-.500f, .700f, paint, .080f);
  if (hi) {
    SeatDef q;
    q.face = S(redc, M_PLAIN, .55f);
    q.wing = S(0x17181a, M_PLAIN, .55f);
    q.back = S(0x111213, M_PLAIN, .6f);
    q.stitch = redc * .5f;
    q.tomb = q.holes = true;
    q.rec = .27f;
    q.height = .54f;
    q.w = .235f;
    q.wingUp = .070f;
    for (float z : {s.seat.z, -s.seat.z}) sculptedSeat(o.body, {s.seat.x, s.seat.y, z}, q);
    cabin(.72f, -.98f, .842f, .71f, .205f, S(0x1a1b1d, M_PLAIN, .78f), S(0x8f9599, M_PLAIN, .35f), true);
  }
  // --- lips, skirts, pipes ---
  const float t1 = sh.uOf(c.axF + c.ra) - .004f;
  sweep(o.part[VP_BUMP_F], false, 0, t1, {{.000f, .205f}, {.004f, .198f}, {.006f, .160f}, {-.004f, .140f}, {-.06f, .140f}}, S(0x0d0e0f, M_PLAIN, .55f));

  const Zone diff = tail({{-1, .150f}, {.500f, .150f}, {.455f, .275f}, {.40f, .292f}, {-1, .296f}}, .016f);
  onSkin(o.part[VP_BUMP_R], o.part[VP_BUMP_R], diff, S(0x0c0d0e, M_PLAIN, .55f), .0030f, .003f, .02f);
  onSkin(o.part[VP_BUMP_R], o.part[VP_BUMP_R], tail({{-1, .222f}, {.075f, .222f}, {.075f, .264f}, {-1, .264f}}, .006f), S(0x8c070c, M_PLAIN, .08f), .0060f, .003f, .012f);
  for (float z : {-.545f, .545f}) pipe({-2.020f, .205f, z}, .042f);
  tunerFinish();

  if (hi) {
    for (int q : {1, -1}) decal(o.body, sh.uOf(.699f), .684f, .226f, .226f * .21f, CarSigns::honda[3], q, 0, {1, 1, 1}, .004f, 12);
    MB m(&o.body);
    m.st = rubber;
    const vec3 p = sh.top(-1.62f, .66f);
    m.cyl(p, p + vec3{0, .02f, 0}, .012f, .008f, 10);
    m.cyl(p, p + vec3{-.10f, .27f, 0}, .0045f, .0022f, 7);
  }
  underside(.135f, 1.86f, -1.90f, .70f);
  hondaBay(.74f, 1.74f, .60f, .24f, .68f, true, 0xb0181c);
  boot(-1.92f, -1.30f, .58f, .36f, .84f);
  o.plate[0] = on(0, .397f, .037f);
  o.plate[1] = on(sh.L, .458f, -.012f);
  o.plateOn[0] = VP_BUMP_F;
  o.plateOn[1] = VP_BUMP_R;
}

void CarBuild::nsx() {
  const CarDef &c = sh.d;
  skinGrid(1.60f, -1.80f);
  inner = S(0x1a1b1d, M_PLAIN, .8f);
  seatF = S(0x17181a, M_PLAIN, .55f);
  lining = S(0x1c1d1f, M_CLOTH, .95f);
  pane = S(0x1f3849, M_PANE, .05f, 0, .20f);
  setHelm(.46f, .325f);
  const Finish pit = S(0x050506, M_PLAIN, .95f), gloss = S(0x08090a, M_PLAIN, .16f), amber = S(0xd8690c, M_PLAIN, .10f), lens = S(0xdfe8ec, M_PANE, .03f, 0, -.10f),
               satin = S(0x0e0f10, M_PLAIN, .50f);
  // --- the nose ---
  const Zone turn_=nose({{.305f,.432f},{.872f,.431f},{.987f,.481f},{.332f,.485f}},.007f);
  const Zone mouth=nose({{-1,.223f},{.316f,.234f},{.403f,.328f},{.385f,.367f},{-1,.371f}},.011f);
  const Zone fog=nose({{.493f,.241f},{.856f,.232f},{.969f,.310f},{.948f,.346f},{.477f,.346f}},.012f);
  const float tF=.778f,tA=fx(1.7f,.42f).x;



  const Zone lampF = both(shrunk(fog, .002f), [=](const At &a) { return a.t - tF; }), airF = both(fog, [=](const At &a) { return tF - .004f - a.t; });
  const Zone bumpF = less(both(below({{0, .418f}, {fz(.42f, .42f).x, .432f}, {fz(.7f, .42f).x, .450f}, {tA, .428f}, {tA + .5f, .424f}}, false), [=](const At &a) { return a.x - c.axF; }), turn_);
  hole(o.part[VP_BUMP_F], mouth, .100f, gloss, pit);
  hole(o.part[VP_BUMP_F], airF, .048f, S(0x374049,M_METAL,.35f,0,.47f), pit);
  panel(o.part[VP_BUMP_F], o.part[VP_BUMP_F], less(less(bumpF, mouth), fog), paint);
  lampCase(o.body, o.body, o.pane[VP_BUMP_F], o.pane[VP_BUMP_F], turn_, .040f, S(0x151b20, M_PLAIN, .4f), S(0x6f7579, M_PLAIN, .4f), lens);
  inside(o.body, o.body, both(shrunk(turn_, .004f), [=](const At &a) { return a.t - fz(.64f, .455f).x; }), -.020f, amber, .0012f, .007f);
  inside(o.body, o.body, both(shrunk(turn_, .004f), [=](const At &a) { return fz(.64f, .455f).x - .004f - a.t; }), -.022f, S(0x0f171f, M_PLAIN, .3f), .0016f, .010f);
  glowZone(o.lit[LT_IND_L], o.lit[LT_IND_R], both(shrunk(turn_, .006f), [=](const At &a) { return a.t - fz(.64f, .455f).x; }), 0xff9a1e, .5f, -.004f);
  lampCase(o.part[VP_BUMP_F], o.part[VP_BUMP_F], o.pane[VP_BUMP_F], o.pane[VP_BUMP_F], lampF, .040f, S(0x111820, M_PLAIN, .4f), S(0x3a3d40, M_PLAIN, .5f), lens);
  inside(o.part[VP_BUMP_F], o.part[VP_BUMP_F], shrunk(lampF,.004f),-.022f,S(0x111820,M_PLAIN,.29f));
  tunerBeam(false, o.body, .445f,.626f,.451f,.455f,.013f,LT_HEAD_L,0x88ecff,.003f);
  strands(o.part[VP_BUMP_F],false,airF,-.012f,rowsOf(.44f,.815f,.25f,.335f,2),.006f,
          S(0x65727b,M_METAL,.31f,0,.6f),.016f);
  strands(o.part[VP_BUMP_F], false, mouth, -.022f, rowsOf(0, .5f, .262f, .374f, 3), .006f, S(0x0e0f10, M_PLAIN, .5f), .016f);
  side_(flank({{1.785f, .428f}, {1.875f, .428f}, {1.875f, .465f}, {1.785f, .465f}}, .007f));
  // --- the tail: one lamp from side to side ---
  const float bR=1.116f;
  const Zone rear_=tail({{-1,.672f},{bR,.672f},{bR+.049f,.700f},{bR+.049f,.819f},{bR,.845f},{-1,.820f}},.013f);

  const float bT = bz(.755f, .95f).x;
  const Zone lidR = less(tail({{-1, .826f}, bz(.745f, .819f), {bT, .90f}, {bT, 3}, {-1, 3}}, .004f), rear_);
  const float bS = bx(-1.95f, .67f).x;
  const Zone plateR = tail({{-1, .385f}, {.185f, .385f}, {.205f, .405f}, {.205f, .540f}, {-1, .545f}}, .014f);
  const Zone bumpR = both(below({{0, .684f}, {bz(.72f, .67f).x, .684f}, {bS, .684f}, {bS + .15f, .575f}, {bS + .7f, .548f}}, true), [=](const At &a) { return c.axR - a.x; });
  plateWell(o.part[VP_BUMP_R], plateR, .022f);
  panel(o.part[VP_BUMP_R], o.part[VP_BUMP_R], less(less(bumpR, plateR), rear_), paint);
  tunerTail(rear_);














  // --- the flanks ---
  coupeDoor({{.870f, .225f}, {.905f, .42f}, {.905f, .64f}, {.880f, .740f}, {.850f, 3}, {-.330f, 3}, {-.446f, .760f}, {-.420f, .60f}, {-.355f, .42f}, {-.250f, .225f}}, .012f, inner, seatF);
  {
    const Zone vent=flank({{-.455f,.439f},{-.625f,.417f},{-.697f,.450f},
                           {-.701f,.608f},{-.654f,.634f},{-.496f,.581f}},.026f);
    hole(o.body,vent,.036f,paint,S(0x272d33,M_PLAIN,.49f));
    if(hi){
      ribbon(o.body,o.body,vent,.010f,.006f,paint,.0035f,.008f);
      Lines guide;
      const float u0=sh.uOf(-.432f),u1=sh.uOf(-.730f);
      for(int j=0;j<3;j++)
        guide.push_back({{u0,.470f+.039f*j},{u1,.459f+.061f*j}});
      strands(o.body,false,shrunk(vent,.007f),-.006f,guide,.0105f,
              S(0x737e85,M_METAL,.27f,0,.54f),.012f);
    }
  }







  fuelDoor(-1.010f,-.870f,.715f,.825f);
  // --- lids ---
  bonnet(1.960f, 1.102f, .123f, nullptr, paint);
  const float ur = sh.L - bT;
  tunerGlassDeck(sh.lip(ur, sh.over(ur)).x, -1.235f, .060f, &lidR, paint);
  restOfBody(paint);
  // --- the lamps under their lids ---
  {
    const float xr = 1.557f, xf = 1.918f, z0 = .434f, z1 = .759f;
    const vec3 piv{xr, sh.topY(xr, .5f) - .004f, 0};
    o.pivot[VP_LAMP_L] = o.pivot[VP_LAMP_R] = piv;
    auto R_ = [=](float x, float z) { return sh.top(x, z); };
    const Pts q{{xr, z0}, {xf - .015f, z0}, {xf - .045f, z1 - .03f}, {xr + .010f, z1}};
    auto P_ = [&](float a, float b, float down) {  // a: back to front, b: inside to outside
      const vec2 i_{lerpM(q[0].x, q[1].x, a), z0}, e = vec2{lerpM(q[3].x, q[2].x, a), lerpM(q[3].y, q[2].y, a)};
      const vec2 p = i_ + (e - i_) * b;
      return R_(p.x, p.y) + vec3{0, .0022f - down, 0};
    };
    pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
      k.m.st = satin;
      k.hy = 0;
      k.grid(lin(.012f, .988f, n(10)), lin(.012f, .988f, n(8)), [&](float a, float b) { return P_(a, b, 0); });
      k.m.st = S(0x0d0e0f, M_PLAIN, .5f);
      const float dp = .128f;
      for (int e = 0; e < 2; e++) {
        const vec3 A = P_(0, e, .004f), B_ = P_(1, e, .004f), C_ = P_(1, e, dp);
        if (e) k.m.tri(k.m.vert(A, {0, 0, 1}, {}), k.m.vert(B_, {0, 0, 1}, {}), k.m.vert(C_, {0, 0, 1}, {}));
        else k.m.tri(k.m.vert(A, {0, 0, -1}, {}), k.m.vert(C_, {0, 0, -1}, {}), k.m.vert(B_, {0, 0, -1}, {}));
        if (e) k.m.quad(C_, B_, A, A);
        else k.m.quad(B_, C_, A, A);
      }
      k.m.quad(P_(1, 1, dp), P_(1, 0, dp), P_(1, 0, .002f), P_(1, 1, .002f));
      k.m.quad(P_(1, 0, dp), P_(1, 1, dp), P_(0, 1, .004f), P_(0, 0, .004f));
      if (hi) {
        const vec3 ax = norm(vec3{cosf(POP), -sinf(POP), 0});
        for (float b : {.213f, .50f, .787f}) projector(k, P_(1,b,.061f) + ax*.006f, .022f, ax);
      }
    });
    auto up = [&](vec3 p) { return piv + qrot(qaxis({0, 0, 1}, POP), p - piv); };
    for (float b : {.213f, .50f, .787f}) {
      const vec3 ax = norm(vec3{cosf(POP), -sinf(POP), 0});
      glowDisc(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], up(P_(1, b, .061f) + ax * .023f), .020f, 0xb9f1ff, .75f);
    }
    o.head = up(P_(1, .5f, .066f));
    if (hi)  // the gap round each lid
      both(o.body, [&](Pen &k) {
        k.m.st = S(0x060607, M_PLAIN, .9f);
        trace(k, {(xr + xf) * .5f, (z0 + z1) * .5f}, [&](vec2 p) { return convex(q, p, .012f); }, [&](vec2 p, float o_) { return R_(p.x, p.y) + vec3{0, o_, 0}; }, -.0030f, .0006f, .0012f, 0);
      });
  }
  // --- the canopy ---
  const Finish top_ = gloss;
  greenhouse({{.835f,.682f},{.823f,.807f},{.214f,1.171f},{-.30f,1.164f},{-.338f,.716f}},.009f,
            {{{{.723f,.784f},{-.287f,.811f},{-.249f,1.093f},{.199f,1.082f},{.458f,.955f}},.019f,.011f,0,rubber},
             {{{-.402f,.837f},{-.807f,.962f},{-.490f,1.054f},{-.380f,1.072f}},.016f,.010f,-1,rubber}},
            top_,top_,top_,nullptr);



  bigPane(false, o.body, o.pane[VP_GLASS_F], .07f, .028f, .045f, .040f);
  bigPane(true, o.body, o.pane[VP_GLASS_R], .07f, .040f, .045f, .045f);
  mirror(sh.side(.690f, sh.sh(sh.uOf(.690f)) - .012f), {.640f, .862f, .945f}, {.074f, .060f, .100f}, gloss, gloss);
  flapHandle(-.290f, .700f, paint, .062f);
  if (hi) {
    SeatDef q;
    q.face = S(0x1b1c1e, M_PLAIN, .52f);
    q.wing = S(0x151618, M_PLAIN, .50f);
    q.back = S(0x101113, M_PLAIN, .6f);
    q.stitch = rgb(0x3a3c40);
    q.tomb = true;
    q.rec = .38f;
    q.height = .52f;
    q.wingUp = .066f;
    for (float z : {s.seat.z, -s.seat.z}) sculptedSeat(o.body, {s.seat.x, s.seat.y, z}, q);
    shelf(-.520f, .805f, .66f);
    quarterTrim(-1.02f, -.36f, 1, inner);
    cabin(1.02f, -.56f, .795f, .74f, .185f, S(0x1a1b1d, M_PLAIN, .78f), S(0x2a2c30, M_PLAIN, .45f), false);
  }
  // --- lips, sills, wing, pipes ---
  const float t1 = sh.uOf(c.axF + c.ra_(false)) - .004f, r1 = sh.L - sh.uOf(c.axR - c.ra) - .004f;
  sweep(o.part[VP_BUMP_F], false, 0, t1 + .014f, {{.000f, .232f}, {.005f, .226f}, {.016f, .190f}, {.018f, .156f}, {.008f, .146f}, {-.06f, .146f}}, satin);

  sweep(o.part[VP_BUMP_R], true, .60f, r1, {{.000f, .245f}, {.004f, .240f}, {.008f, .205f}, {.008f, .150f}, {-.06f, .150f}}, satin);
  tunerFinish();
  for (float q : {-1.f, 1.f})
    for (float z : {.555f, .632f}) pipe({-2.170f, .235f, z * q}, .031f);

  underside(.137f, 2.0f, -2.05f, .72f);
  hondaBay(1.08f, 1.92f, .60f, .24f, .62f, false, 0, 0, true);
  engineBay(-1.30f, -.62f, .50f, .30f, .82f, 6, 0x2a2c30);  // the engine itself sits across the car behind the seats
  boot(-2.06f, -1.32f, .60f, .40f, .79f);
  o.plate[0] = on(0, .369f, .037f);
  o.plate[1] = on(sh.L, .463f, -.014f);
  o.plateOn[0] = VP_BUMP_F;
  o.plateOn[1] = VP_BUMP_R;
}

} // namespace HAL
