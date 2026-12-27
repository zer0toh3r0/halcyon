#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::hvEyes(float t, float y, float gap, int eyes, float r, unsigned lamp) {
  o.head=F(t,y,-.061f);
  for(int i=0;i<eyes;++i){
    const float h=t+i*gap;
    const vec3 ax=norm(lerpM(vec3{1,0,0},sh.nrm(h,y),.6f)), center=F(h,y,-.030f);
    pair(o.part[VP_LAMP_L],o.part[VP_LAMP_R],[&](Pen &k){
      k.m.st=hvSteel;
      k.turn(center,ax,{{r*1.1f,-.015f},{r*1.03f,.012f},{r*.89f,.019f},{r*.77f,.017f}},hi?18:8);
      k.m.st=S(0x839fa9,M_METAL,.1f,.035f,.43f);
      k.turn(center,ax,{{r*.77f,.017f},{r*.59f,.021f},{.0001f,.025f}},hi?16:8);
      if(hi){
        k.m.st=hvNickel;
        k.turn(center,ax,{{r*.92f,.019f},{r*.87f,.020f}},18);
      }
    });
    if(hi)pair(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],[&](Pen &k){
      k.m.st=S(lamp,M_GLOW,.18f,.48f);
      k.turn(center,ax,{{r*.745f,.020f},{r*.48f,.026f},{.0001f,.028f}},16);
    });
  }
}

void CarBuild::hvTread(float a,float b,float z,float y,float depth) {
  both(o.body,[&](Pen &k) {
    auto &m=k.m;
    m.st=hvShell;
    m.roundBox({(a+b)*.5f,y,z},{(b-a)*.5f,.032f,depth},.019f);
    m.st=hvNickel;
    k.bar({a+.02f,y+.014f,z+depth},{b-.02f,y+.014f,z+depth},.004f,.007f);
    if(!hi)return;
    m.st=rubber;
    for(float x=a+.055f;x<b-.03f;x+=.083f)k.bar({x,y+.033f,z-depth*.32f},{x,y+.033f,z+depth*.84f},.013f,.004f);
    m.st=hvSteel;
    for(float x:{a+.10f,b-.10f})k.bar({x,y-.024f,z+.015f},{x,y+.076f,z-depth-.084f},.031f,.019f);
  });
}

void CarBuild::hvRunner(float a,float b,float z,float height,Finish f) {
  both(o.body,[&](Pen &k) {
    k.hy=0;k.m.st=f;
    const float w=.039f;
    auto P=[&](float u,float v) {
      float t=lerpM(a,b,u), s_=z+w*v;
      vec3 p=sh.roof(t,s_);
      p.y+=height*smooth(0,.15f,u)*smooth(1,.86f,u)*(1-.24f*v*v)+.004f;
      return p;
    };
    k.grid(lin(0,1,hi?18:9),{-1,0,1},P,0);
    for(float s_:{-1.f,1.f}){
      k.m.st=hvShell;
      k.grid(lin(0,1,hi?18:9),{0,1},[&](float u,float v){return lerpM(P(u,s_),sh.roof(lerpM(a,b,u),z+s_*w),v);});
    }
  });
}

void CarBuild::kestrel() {
  Mesh &f=o.part[VP_BUMP_F], &b=o.part[VP_BUMP_R], &h=o.part[VP_TRUNK];
  both(o.body,[&](Pen &k){coachArch(k,false);coachArch(k,true);});
  kestrelArmor();
  hvTread(-.893f,.899f,.959f,.379f,.119f);
  hvRunner(.041f,.975f,.76f,.073f,hvSteel);
  // Flat shoulder, twin banks of tall intake teeth and a second tier of fog optics.
  hvBand(o.body,HF_NOSE,hvVoid,0,1.065f,.724f,1.016f,.018f,0,14);
  hvBand(o.body,HF_NOSE,hvNickel,0,1.072f,.994f,1.01f,.025f);
  hvBand(o.body,HF_NOSE,hvSteel,0,1.018f,.733f,.754f,.025f);
  for(int i=0;i<(hi?6:4);i++){
    float x=.029f+i*(hi?.070f:.100f);
    hvBand(o.body,HF_NOSE,i==0?hvNickel:hvSteel,x,x+(hi?.037f:.056f),.758f,.980f,.044f,.037f,3);
  }
  hvBand(o.body,HF_NOSE,hvGlass,.52f,1.062f,.762f,.984f,.024f);
  hvEyes(.604f,.845f,.133f,2,.055f,0xe4f7ff);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.538f,.876f,.937f,.970f,.036f,.009f);
  hvSignal(o.body,HF_NOSE,LT_IND_L,.9f,1.050f,.937f,.970f,.036f,.009f);
  for(int i=0;i<3;i++)hvBand(o.body,HF_NOSE,hvSteel,.867f+i*.054f,.884f+i*.054f,.789f,.912f,.033f,.017f);
  hvBand(f,HF_NOSE,hvSteel,0,.48f,.371f,.405f,.032f,0,12);
  hvBand(f,HF_NOSE,hvGlass,.566f,.969f,.467f,.633f,.037f,-.052f,15);
  for(int i=0;i<4;i++)hvSignal(f,HF_NOSE,LT_HEAD_L,.597f+i*.084f,.659f+i*.084f,.503f,.555f,.046f,-.016f,0xffd69a);
  hvBand(f,HF_NOSE,paint,.213f,1.183f,.651f,.699f,.03f,.018f,4);
  // Hood extraction cassettes mounted on the hinged panel.
  both(o.part[VP_HOOD],[&](Pen &k){
    k.hy=0;
    auto cut=[&](float a,float b,float y,float yy,Finish mat) {
      k.m.st=mat;
      k.grid(cuts(a,b,.055f),{.315f,.368f,.436f},[&](float x,float z){
        vec3 p=sh.top(x,z-.09f*(x-1.42f));p.y+=lerpM(y,yy,(x-a)/(b-a));return p;
      },3);
    };
    cut(1.422f,1.851f,.012f,.008f,hvVoid);
    if(hi)for(int j=0;j<5;j++)cut(1.448f+.081f*j,1.493f+.081f*j,.022f,.012f,hvSteel);
  });
  for(int j=0;j<2;j++)pair(o.part[j?VP_DOOR_RL:VP_DOOR_FL],o.part[j?VP_DOOR_RR:VP_DOOR_FR],[&](Pen &k){
    auto panel=[&](float u,float v,float raised) {
      float a=j?-.95f-.053f*v:-.049f-.009f*v,d=j?-.099f-.014f*v:.963f+.003f*v;
      float q=std::min(v,1-v),inset=.023f*smooth(.107f,0,q);
      float x=lerpM(a+inset,d-inset,u);
      float slope=.038f*smooth(-.41f,-.964f,x)+.018f*smooth(.43f,.94f,x);
      float y=lerpM(.489f,.904f+slope-.032f*x,v);
      float end=smooth(0,.059f,std::min(u,1-u)*(d-a));
      float crown=.008f+end*(.015f+.013f*sinf(PI*v)+.012f*smooth(.37f,.79f,v));
      return sh.side(x,y)+vec3{0,0,crown+raised};
    };
    auto band=[&](float a,float b,float gap0,float gap1,Finish mat){
      k.m.st=mat;
      auto U=lin(.068f,.932f,hi?16:6);
      U.insert(U.begin(),{0,.009f,.021f,.042f});
      U.insert(U.end(),{.958f,.979f,.991f,1});
      k.grid(U,lin(a,b,b-a>.12f?(hi?6:3):2),[&](float u,float v){
        return panel(u,v,lerpM(gap0,gap1,(v-a)/(b-a)));
      },3,nullptr,.020f);
    };
    const Finish alloy=S(0x39464e,M_METAL,.37f,0,.43f);
    band(0,.088f,-.018f,.006f,hvShell);
    band(.088f,.328f,.006f,.004f,alloy);
    band(.328f,.366f,.004f,.008f,hvSteel);
    band(.366f,.387f,.008f,.009f,hvNickel);
    band(.387f,.451f,.009f,.002f,hvShell);
    band(.451f,.767f,.002f,.005f,alloy);
    band(.767f,.807f,.005f,.008f,hvShell);
    band(.807f,.878f,.008f,.002f,hvSteel);
    band(.878f,.953f,.002f,-.009f,paint);
    band(.953f,1,-.009f,-.036f,paint);
    for(int q=0;q<4;q++){
      float x=.091f+.045f*q;
      k.m.st=q?hvShell:hvRed;
      k.grid({x,x+.023f},lin(.512f,.707f,hi?6:3),[&](float u,float v){
        return panel(u+.17f*(v-.512f),v,.008f);
      });
    }
  });
  // The lower hatch shut line and rear wiper brow stay attached to the liftgate.
  hvBand(h,HF_TAIL,hvVoid,0,.779f,.837f,.856f,.014f);
  hvBand(h,HF_TAIL,hvShell,0,.779f,.862f,.984f,.018f,0,14);
  hvSignal(h,HF_TAIL,LT_TAIL,0,.778f,.933f,.966f,.025f);
  hvBand(o.body,HF_TAIL,hvGlass,.791f,1.097f,.744f,1.10f,.018f,0,15);
  for(int i=0;i<3;i++)hvSignal(o.body,HF_TAIL,i==1?LT_BRAKE:LT_TAIL,.811f,1.083f,.931f+.057f*i,.964f+.057f*i);
  hvSignal(o.body,HF_TAIL,LT_IND_L,.812f,1.077f,.85f,.888f);
  hvSignal(o.body,HF_TAIL,LT_REV,.812f,1.077f,.779f,.823f);
  hvBand(b,HF_TAIL,hvSteel,0,.448f,.424f,.466f,.029f,0,12);
  hvBand(b,HF_TAIL,paint,.242f,1.110f,.593f,.684f,.028f,.023f,12);
  hvBand(b,HF_TAIL,hvRed,.694f,.988f,.472f,.509f,.026f);
  o.tail=B(.864f,.966f,-.02f);
  if(hi)both(h,[&](Pen &k){
    for(int i=0;i<3;i++){
      k.m.st=i==0?hvNickel:hvSteel;
      k.grid(lin(0,1,7),{0,.53f,1},[&](float t,float v){
        float x=(.133f-.026f*i)*t;
        float y=1.106f-.021f*i+.24f*x+.014f*v;
        return B(x,y,-.014f-.007f*sinf(PI*v));
      },14,nullptr,.016f);
    }
  });
  both(h,[&](Pen &k){
    k.hy=.5f;k.m.st=hvShell;
    k.grid(lin(.927f,1,4),lin(0,1,hi?11:5),[&](float u,float v){
      vec3 p=sh.roof(u,v*.978f);float w=(u-.927f)/.073f;
      p.x-=w*.085f;p.y+=.038f*smooth(0,1,w);return p;
    },10,nullptr,.032f);
  });
}

void CarBuild::commercialArch(bool rear) {
  const bool cargo=kind==VK_TRUCK, bus=kind==VK_BUS;
  const auto &c=sh.d;
  const float axle=rear?s.axR:s.axF, wy=s.wheelR;
  const float hole=cargo&&rear?.492f:c.ra_(rear), clearance=cargo?.054f:bus?.074f:.053f;
  const float first=wy+clearance, width=cargo?(rear?.050f:.069f):bus?.045f:.043f;
  const float outside=hole+width;
  const float stop=cargo&&!rear?.30f:0.f;
  auto point=[&](float t,float r,float dz){
    float x=axle+cosf(t)*r,y=wy+sinf(t)*r;
    float z=0;
    if(cargo&&rear)z=1.127f;
    else {
      const float u=sat((r-first)/(outside-first));
      float skin=sh.side(x,y).z;
      // A turned-in edge follows the local plan, with a circular painted face clear of the wheel.
      float lip=cargo?1.098f:bus?1.269f:.997f;
      z=lerpM(std::max(lip,skin+.004f),skin,smooth(.57f,1.f,u));
    }
    return vec3{x,y,z+dz};
  };
  auto build=[&](Pen &k){
    k.hy=wy;
    Cuts theta=lin(stop,PI-stop,hi?62:28);
    auto band=[&](Finish f,const Cuts& r,const Cuts& lift){
      k.m.st=f;
      k.grid(theta,lin(0,float(r.size()-1),int(r.size())-1),[&](float t,float h){
        int i=std::max(0,std::min(int(h),int(r.size())-2));
        float v=h-i;
        return point(t,lerpM(r[i],r[i+1],v),lerpM(lift[i],lift[i+1],v));
      });
    };
    // Deep return over the lip and an inner liner, with the original spring travel left clear.
    float shoulder=cargo?.026f:.014f;
    band(hvVoid,{hole+.007f,first+.006f,first},{cargo&&rear?-.453f:-.145f,-.062f,-.011f});
    band(rubber,{first,first+.001f,first+.004f,first+.009f},{-.011f,.001f,shoulder*.57f,shoulder*.84f});
    float blend=outside-.015f;
    band(cargo?hvShell:trim,{first+.009f,first+.014f,blend-.009f,blend},{shoulder*.84f,shoulder,shoulder*.82f,shoulder*.60f});
    band(cargo?hvSteel:hvShell,{blend,blend+.008f,outside-.002f,outside},
         {shoulder*.60f,shoulder*.42f,.003f,cargo&&rear?-.012f:-.006f});
    if(cargo&&rear){
      // The rear fender is hung under the deck and rolls around the exposed dual tires.
      k.m.st=hvShell;
      k.grid(theta,{0,1},[&](float t,float u){return point(t,outside,lerpM(-.012f,-.449f,u));});
      if(hi)for(float t:{.525f,2.617f}){
        auto a=point(t,outside,-.052f);
        k.m.st=hvSteel;k.bar(a,{a.x,1.008f,a.z-.073f},.018f,.018f,{1,0,0});
      }
    }
    if(hi && cargo){
      k.m.st=hvNickel;
      for(int i=0;i<7;++i){
        vec3 a=point(lerpM(stop+.13f,PI-stop-.13f,i/6.f),first+.036f,shoulder*.94f);
        k.m.cyl(a-vec3{0,0,.005f},a+vec3{0,0,.003f},.007f,.006f,8);
      }
    }
  };
  if(cargo&&!rear)pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],build);
  else both(o.body,build);
}

void CarBuild::relayVan() {
  Mesh &f=o.part[VP_BUMP_F], &b=o.part[VP_BUMP_R], &h=o.part[VP_TRUNK];
  const Finish mint=S(0x71fff2,M_GLOW,.16f,.146f);
  relayCrown(mint);
  // Compact delivery nose, etched badge, separate square beam pods and swept light guides.
  hvBand(o.body,HF_NOSE,hvGlass,0,1.08f,.655f,.831f,.015f,0,14);
  hvBand(o.body,HF_NOSE,hvSteel,0,1.08f,.830f,.844f,.019f);
  hvBand(o.body,HF_NOSE,hvVoid,.54f,.80f,.666f,.807f,.022f,.018f);
  hvEyes(.599f,.734f,.106f,2,.044f,0xc0fdff);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.090f,.515f,.752f,.777f,.024f,.012f,0xa0fffd);
  for(int i=0;i<3;i++)hvBand(o.body,HF_NOSE,hvSteel,.013f+i*.022f,.025f+i*.022f,.71f,.782f,.024f,.014f);
  hvSignal(o.body,HF_NOSE,LT_IND_L,.832f,1.045f,.712f,.766f,.032f,.037f);
  hvBand(f,HF_NOSE,hvShell,.192f,1.20f,.534f,.614f,.035f,.023f,12);
  hvBand(f,HF_NOSE,hvSteel,0,1.08f,.372f,.397f,.030f,0,4);
  if(hi)for(int j=0;j<5;++j){
    float a=.551f+j*.059f;
    hvBand(f,HF_NOSE,hvVoid,a,a+.036f,.408f,.512f,.029f,.065f,1);
  }
  // Long guide rails, treadplates and separate mid-height rubbing bars across the sliding doors.
  hvRunner(.029f,.973f,.78f,.091f,hvSteel);
  hvTread(-1.021f,.282f,.927f,.312f,.127f);hvTread(.411f,1.238f,.921f,.314f,.124f);
  commercialArch(false);commercialArch(true);
  // The lower edge of the van's front door wraps over the top of the wheel.
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
    hvBead(k,HF_SIDE,hvShell,.413f,1.184f,.437f,.586f,.006f,.020f,.038f,.021f);
    hvBead(k,HF_SIDE,hvSteel,.437f,1.178f,.554f,.567f,.026f,.004f,.006f);
    hvBead(k,HF_SIDE,hvShell,.431f,1.491f,1.09f,1.125f,.006f,.008f,.016f);
    if(hi) for(int j=0;j<3;j++)
      hvBead(k,HF_SIDE,j==0?mint:hvSteel,.496f+.057f*j,.515f+.057f*j,.759f,.878f,.006f,.004f,.008f,.059f);
  });
  both(o.body,[&](Pen &k){
    hvBead(k,HF_SIDE,hvShell,-1.061f,.355f,.437f,.586f,.006f,.020f,.038f);
    hvBead(k,HF_SIDE,hvSteel,-1.025f,.331f,.554f,.567f,.026f,.004f,.006f);
    hvBead(k,HF_SIDE,hvShell,-2.523f,.281f,1.076f,1.143f,.007f,.014f,.025f);
    hvBead(k,HF_SIDE,mint,-2.413f,.169f,1.096f,1.106f,.021f,.003f,.004f);
  });
  for(float x:{-2.49f,-.945f,.252f})
    hvBand(o.body,HF_SIDE,hvAmber,x,x+.074f,.943f,.979f,.018f);
  both(o.body,[&](Pen &k){
    k.hy=1;
    auto G=[&](float x,float u,float gap){
      vec3 p=sh.G(sh.sX(x,x,u),u);p.z+=gap;return p;
    };
    k.m.st=hvShell;
    k.grid(cuts(-2.427f,.281f,.286f),{.824f,.835f,.849f,.865f,.879f},[&](float x,float u){return G(x,u,.009f+.012f*smooth(.824f,.843f,u)*smooth(.879f,.86f,u));},15);
    k.m.st=hvNickel;
    k.grid(cuts(-2.412f,.256f,.35f),{.846f,.855f},[&](float x,float u){return G(x,u,.024f);});
    if(!hi)return;
    for(float x:{-2.413f,.239f}) {
      k.m.st=hvSteel;
      k.grid({x,x+.016f},lin(.129f,.833f,12),[&](float u,float v){return G(u,v,.013f);},3);
    }
  });
  // Paired reinforced rear leaves, inset warning panels and their optical corner towers.
  hvBand(h,HF_TAIL,hvShell,.013f,.896f,.860f,1.122f,.018f,0,15);
  hvBand(h,HF_TAIL,hvVoid,.017f,.885f,.908f,1.072f,.025f);
  hvSignal(h,HF_TAIL,LT_TAIL,.041f,.899f,1.048f,1.078f,.032f);
  for(int i=0;i<3;++i)hvBand(h,HF_TAIL,hvSteel,.426f+i*.085f,.465f+i*.085f,.938f,1.017f,.032f,.043f);
  hvBand(h,HF_TAIL,hvShell,.711f,.894f,.651f,.862f,.016f,0,3);
  hvSignal(h,HF_TAIL,LT_BRAKE,.738f,.781f,.698f,1.027f,.035f);
  hvSignal(h,HF_TAIL,LT_REV,.805f,.879f,.732f,.848f,.032f);
  hvSignal(o.body,HF_TAIL,LT_IND_L,.929f,1.017f,.72f,.962f,.026f);
  hvSignal(o.body,HF_TAIL,LT_TAIL,.929f,1.017f,.969f,1.069f,.026f);
  hvBand(b,HF_TAIL,hvSteel,0,1.07f,.397f,.432f,.041f,0,4);
  hvBand(b,HF_TAIL,hvRed,.68f,.973f,.50f,.524f,.043f);
  o.tail=B(.756f,1.05f,-.034f);
  // The fold-down sill projects beyond the bumper. Its metal stays on the bumper if knocked loose.
  MB deck(&b);deck.st=hvShell;
  deck.roundBox({-2.746f,.461f,0},{.071f,.031f,.603f},.018f);
  if(hi){
    deck.st=hvNickel;
    for(int j=-7;j<=7;++j)deck.box({-2.762f,.493f,j*.077f},{.042f,.003f,.009f});
  }
}

void CarBuild::atlasHD() {
  Mesh &front=o.part[VP_BUMP_F], &rear=o.part[VP_BUMP_R], &cargo=o.part[VP_TRUNK];
  atlasGuard();
  // Deep pleated cooling grille. Steel corner guards and two small tow eyes protect the lower lamps.
  hvBand(o.body,HF_NOSE,hvShell,0,1.196f,.822f,1.328f,.023f,0,14);
  hvBand(o.body,HF_NOSE,hvVoid,0,.624f,.838f,1.257f,.027f,.036f);
  for(int i=0;i<(hi?6:3);++i){
    float y=.848f+i*(hi?.066f:.134f);
    both(o.body,[&](Pen &k){
      hvPress(k,HF_NOSE,hvSteel,0,.606f,y,y+.036f,.054f,.030f,0,4);
      if(hi)hvPress(k,HF_NOSE,hvNickel,0,.606f,y,y+.007f,.056f,.052f);
    });
  }
  hvBand(o.body,HF_NOSE,hvGlass,.671f,1.160f,.864f,1.15f,.033f,.016f);
  hvEyes(.749f,.964f,.152f,2,.061f,0xffefc6);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.693f,1.09f,1.067f,1.104f,.044f);
  hvSignal(o.body,HF_NOSE,LT_IND_L,.99f,1.145f,.893f,1.018f,.042f,.03f);
  for(int i=0;i<5;i++){
    float a=.049f+.218f*i;hvBand(o.body,HF_NOSE,hvAmber,a,a+.181f,1.275f,1.31f,.033f);
    hvSignal(o.body,HF_NOSE,LT_HEAD_L,a,a+.18f,1.278f,1.304f,.039f,0,0xff900f);
  }
  hvBand(front,HF_NOSE,hvSteel,0,1.23f,.448f,.517f,.055f,0,12);
  hvBand(front,HF_NOSE,hvShell,.214f,1.231f,.547f,.777f,.046f,.031f,15);
  hvBand(front,HF_NOSE,hvVoid,.292f,.94f,.592f,.709f,.054f,.034f);
  for(int j=0;j<6;++j)hvBand(front,HF_NOSE,j%3?hvSteel:hvGold,.313f+.101f*j,.362f+.101f*j,.603f,.695f,.059f,.033f);
  commercialArch(false);commercialArch(true);
  // Wind deflector fairs the cab into the full-height container. Its shaped sides carry marker slits.
  both(o.body,[&](Pen &k) {
    auto deflect=[&](float u,float v){
      const float side=smooth(.74f,.99f,v), crown=1.f-.037f*v*v-.538f*side;
      vec3 p=sh.roof(.069f+.89f*u,v);
      p.y+=.006f+.524f*crown*smooth(.0f,.865f,u);
      p.x-=side*.131f*smooth(0,.27f,u);
      return p;
    };
    k.hy=1.6f;
    k.m.st=paint;
    k.grid(lin(0,1,hi?16:6),hi?Cuts{0,.23f,.56f,.71f,.78f,.85f,.91f,.95f,1}:Cuts{0,.65f,.85f,1},deflect,2);
    k.m.st=hvShell;
    k.grid(lin(0,1,hi?14:7),{0,1},[&](float u,float v){
      return lerpM(sh.roof(.069f+.89f*u,.997f),deflect(u,1),v);
    },2);
    k.m.st=hvAmber;
    k.grid(lin(.62f,.941f,6),{.62f,.81f},[&](float u,float v){
      auto p=lerpM(sh.roof(.069f+.89f*u,.997f),deflect(u,1),v);p.z+=.006f;return p;
    });
    // Footplates, links and heated lines behind the cab.
    auto &m=k.m;
    m.st=hvSteel;
    for(float x:{1.012f,1.372f})
      k.bar({x,.382f,1.01f},{x,.965f,.889f},.035f,.04f);
    for(int j=0;j<3;j++){
      m.st=hvShell;
      m.roundBox({1.192f,.393f+j*.178f,1.04f-j*.024f},{.237f,.029f,.142f},.018f);
      m.st=j?hvNickel:hvGold;
      m.box({1.192f,.403f+j*.178f,1.179f-j*.024f},{.206f,.009f,.006f});
    }
    m.st=hvShell;
    m.cyl({-.89f,.651f,.827f},{.018f,.651f,.827f},.251f,.251f,hi?20:8);
    for(float x:{-.789f,-.254f}){
      m.st=hvSteel;m.cyl({x,.651f,.827f},{x+.074f,.651f,.827f},.265f,.265f,hi?18:8);
    }
    if(hi)for(int j=0;j<3;++j) {
      m.st=j==0?S(0xa8461a,M_PLAIN,.48f):j==1?hvSteel:rubber;
      float z=1.061f+.024f*j; 
      m.tube({{1.f,.797f,z},{.88f,.766f,z},{.705f,.624f,z},{.61f,.612f,z},{.45f,.68f,z},{.34f,.78f,z},{.097f,.818f,z},{-.14f,.797f,z}},.0105f,hi?10:6);
    }
    m.st=hvSteel;
    k.bar({-1.383f,.402f,1.089f},{.885f,.402f,1.089f},.031f,.027f);
    for(float x:{-1.318f,-.087f,.826f})k.bar({x,.402f,1.087f},{x,.954f,.957f},.025f,.03f);
    // Box rails and service locators, clear of the cargo artwork.
    m.st=hvShell;
    for(float y:{1.079f,3.051f})k.bar({-3.694f,y,1.15f},{1.078f,y,1.15f},.029f,.048f);
    for(int j=0;j<7;j++){
      float x=-3.48f+.713f*j;
      m.st=j?S(0xff9911,M_GLOW,.22f,.13f):hvRed;
      k.bar({x,1.079f,1.184f},{x+.176f,1.079f,1.184f},.004f,.014f);
    }
    m.st=hvShell;
    for(float x:{-3.671f,1.055f})
      for(float y:{1.17f,2.966f})m.roundBox({x,y,1.126f},{.112f,.12f,.064f},.019f);
  });
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
    hvBead(k,HF_SIDE,hvShell,1.562f,2.964f,1.164f,1.219f,.005f,.017f,.021f);
    hvBead(k,HF_SIDE,hvGold,1.601f,2.927f,1.189f,1.20f,.022f,.003f,.005f);
    for(int i=0;i<5;++i){
      float x=2.374f+.101f*i;
      hvBead(k,HF_SIDE,hvShell,x,x+.061f,1.263f,1.406f,.003f,.008f,.018f,.051f);
      if(hi){
        hvPress(k,HF_SIDE,hvVoid,x+.009f,x+.042f,1.283f,1.394f,.012f,.012f,.040f);
        hvPress(k,HF_SIDE,hvSteel,x+.043f,x+.055f,1.28f,1.394f,.012f,.012f,.042f);
      }
    }
  });
  both(cargo,[&](Pen &k){
    auto &m=k.m;
    m.st=hvShell;
    for(float z:{.807f,.91f})m.cyl({-3.763f,1.185f,z},{-3.763f,2.999f,z},.023f,.023f,8);
    for(float y:{1.216f,1.793f,2.374f,2.931f}){
      m.st=hvSteel;m.roundBox({-3.765f,y,.858f},{.046f,.043f,.114f},.012f);
      m.st=hvGold;m.box({-3.814f,y,.858f},{.004f,.019f,.09f});
    }
    m.st=hvShell;
    m.roundBox({-3.75f,2.761f,.374f},{.023f,.113f,.393f},.013f);
    m.st=S(0xdd1612,M_GLOW,.21f,.167f);
    for(int j=0;j<4;j++)m.box({-3.775f,2.764f,.116f+j*.174f},{.003f,.019f,.072f});
  });
  both(rear,[&](Pen &k){
    auto &m=k.m;m.st=hvShell;
    m.roundBox({-3.721f,.546f,.80f},{.062f,.117f,.268f},.029f);
    m.st=hvSteel;
    k.bar({-3.792f,.488f,.578f},{-3.792f,.488f,1.005f},.007f,.019f);
    m.st=hvRed;k.bar({-3.789f,.601f,.60f},{-3.789f,.601f,.969f},.009f,.023f);
  });
  both(front,[&](Pen &k){
    auto &m=k.m;
    m.st=hvSteel;
    vec3 p=F(.602f,.66f,-.112f);
    k.bar(p-vec3{.07f,.22f,0},p-vec3{0,.138f,0},.041f,.034f);
    k.bar(p-vec3{0,.138f,0},p+vec3{0,.12f,0},.041f,.034f,{1,0,0});
    k.bar(p+vec3{0,.12f,0},p+vec3{-.104f,.14f,0},.041f,.034f);
    m.st=hvGold;
    m.tube({{3.744f,.451f,.326f},{3.771f,.397f,.326f},{3.771f,.387f,.383f},{3.742f,.453f,.398f}},.016f,7);
  });
}

void CarBuild::metrolink() {
  Mesh &f=o.part[VP_BUMP_F], &b=o.part[VP_BUMP_R];
  const Finish lagoon=S(0x16595f,M_METAL,.24f,0,.4f), teal=S(0x47f3e8,M_GLOW,.28f,.161f);
  metroGlider(lagoon,teal);
  commercialArch(false);commercialArch(true);
  // Broad glass mask above a U-shaped white guide, low set passenger-side kerb lights.
  hvBand(o.body,HF_NOSE,hvGlass,0,1.337f,.785f,1.099f,.017f,0,14);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,0,.712f,.901f,.929f,.026f,0,0x93f4fa);
  hvBand(o.body,HF_NOSE,hvSteel,0,.728f,.863f,.886f,.024f);
  hvBand(o.body,HF_NOSE,hvVoid,.735f,1.139f,.818f,1.011f,.027f);
  hvEyes(.826f,.901f,.151f,2,.065f,0xe5f8ff);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.707f,1.289f,1.024f,1.063f,.034f);
  hvSignal(o.body,HF_NOSE,LT_IND_L,1.141f,1.272f,.827f,.988f,.032f,.037f);
  hvBand(f,HF_NOSE,lagoon,0,1.32f,.664f,.747f,.049f,0,12);
  hvBand(f,HF_NOSE,hvSteel,0,1.284f,.356f,.394f,.043f,0,4);
  hvBand(f,HF_NOSE,hvVoid,.201f,1.18f,.444f,.622f,.044f,.054f);
  if(hi) for(int j=0;j<3;j++)
    hvBand(f,HF_NOSE,hvShell,.248f+j*.013f,1.166f+j*.013f,.462f+.051f*j,.479f+.051f*j,.052f,.004f,4);
  // Lower sill interlocks terminate clear of the door leaves and the arches.
  for(float side:{-1.f,1.f}){
    Mesh rail;
    Pen k(&rail); k.hy=1.5f;
    auto sill=[&](float a,float c) {
      hvBead(k,HF_SIDE,hvShell,a,c,.405f,.476f,.007f,.014f,.018f);
      hvBead(k,HF_SIDE,teal,a,c,1.209f,1.224f,.024f,.002f,.006f);
    };
    if(side<0)sill(-2.217f,3.456f);
    else {sill(-2.217f,-.656f);sill(.656f,3.456f);}
    sill(-5.225f,-3.591f);
    hvBead(k,HF_SIDE,hvVoid,-5.27f,-3.73f,.546f,.855f,.009f,.009f,.05f,.073f);
    for(int j=0;j<(hi?4:2);j++){
      float y=.572f+j*(hi?.073f:.142f);
      hvPress(k,HF_SIDE,hvSteel,-5.218f,-3.761f,y,y+.034f,.037f,.02f,0,4);
    }
    auto G=[&](float x,float h,float off){
      vec3 p=sh.G(clampf(sh.sX(x,x,h),0,1),h);p.z+=off;return p;
    };
    k.m.st=lagoon;
    k.grid(cuts(-5.42f,5.08f,hi?.24f:.58f),{.746f,.757f,.781f,.81f,.82f,.835f},[&](float x,float h){return G(x,h,.014f+.013f*smooth(.746f,.773f,h)*smooth(.835f,.81f,h));},15);
    k.m.st=teal;
    k.grid(cuts(-5.4f,5.076f,hi?.24f:.58f),{.782f,.792f},[&](float x,float h){return G(x,h,.032f);});
    for(int j=0;j<8;++j){
      float x=-5.016f+j*1.382f;k.m.st=hvAmber;
      k.grid({x,x+.162f},{.861f,.879f},[&](float t,float h){return G(t,h,.012f);});
    }
    addMesh(o.body,rail,side<0);
  }
  // Arched housings above the driven axle contain the traction packs and their heat exchangers.
  both(o.body,[&](Pen &k) {
    auto &m=k.m;
    k.hy=1.6f;
    for(int j=0;j<3;j++){
      const float u0=.627f+.102f*j,u1=u0+.098f;
      auto P=[&](float t,float v){
        float u=lerpM(u0,u1,t);
        vec3 p=sh.roof(u,v*.86f);
        const float shoulder=smooth(.69f,.99f,v), crown=1.f-.8f*shoulder;
        p.y+=.029f+.198f*crown*(.51f+.49f*smooth(0,.172f,t)*smooth(1,.82f,t));
        return p;
      };
      m.st=hvShell;
      k.grid(hi?Cuts{0,.052f,.115f,.174f,.826f,.88f,.95f,1}:Cuts{0,.156f,.835f,1},
             hi?Cuts{0,.34f,.65f,.73f,.822f,.91f,.972f,1}:Cuts{0,.65f,.90f,1},P);
      for(float t:{0.f,1.f}){
        m.st=trim;
        k.grid(lin(0,1,hi?9:5),{0,1},[&](float v,float h){return lerpM(P(t,v),sh.roof(lerpM(u0,u1,t),v*.86f),h);});
      }
      m.st=hvSteel;
      k.grid(lin(0,1,6),{0,1},[&](float t,float h){return lerpM(P(t,1),sh.roof(lerpM(u0,u1,t),.86f),h);});
      if(hi)for(int j_=0;j_<7;j_++){
        float t=.19f+.087f*j_;
        m.st=j_==0?hvNickel:hvVoid;
        k.grid({t,t+.038f},{.10f,.638f},[&](float a,float v){return P(a,v)+vec3{0,.009f,0};},3);
      }
    }
    if(hi){
      std::vector<vec3> hose;
      for(int j=0;j<12;j++)hose.push_back(sh.roof(.603f+j*.03f,.914f)+vec3{0,.023f,0});
      m.st=hvGold;m.tube(hose,.017f,6);
    }
  });
  hvRunner(.053f,.589f,.76f,.043f,hvShell);
  // Rear power compartment. Tall corner lights are carried on the fixed body instead of the service hatch.
  both(o.body,[&](Pen &k) {
    k.hy=1.55f;
    auto plate=[&](float a,float c,float h0,float h1,float off,Finish mat) {
      k.m.st=mat;k.grid(cuts(a,c,.146f),cuts(h0,h1,.155f),[&](float x,float h){
        return sh.screen(true,x,h)-vec3{off,0,0};
      });
    };
    plate(.015f,.723f,.427f,.867f,.018f,hvShell);
    plate(.073f,.67f,.48f,.80f,.025f,hvVoid);
    for(int j=0;j<5;j++)plate(.092f,.653f,.50f+.06f*j,.527f+.06f*j,.038f,j==4?hvSteel:trim);
    plate(0,.974f,.9f,.948f,.012f,lagoon);
    plate(.765f,.944f,.047f,.846f,.024f,hvGlass);
    for(int j=0;j<7;j++)plate(.79f,.919f,.071f+j*.108f,.15f+j*.108f,.032f,hvRed);
  });
  if(hi)for(int lamp:{LT_BRAKE,LT_TAIL})both(o.lit[lamp],[&](Pen &k){
    k.hy=1.55f;k.m.st=S(lamp==LT_TAIL?0xeb0818:0xff261f,M_GLOW,.21f,lamp==LT_BRAKE?.43f:.163f);
    for(int j=0;j<7;j++){
      float y=.071f+j*.108f;
      k.grid({.79f,.919f},{y,y+.079f},[&](float t,float v){
        return sh.screen(true,t,v)-vec3{lamp==LT_BRAKE?.042f:.037f,0,0};
      });
    }
  });
  hvBand(o.body,HF_TAIL,hvGlass,.738f,1.283f,.784f,1.151f,.021f,.029f,15);
  hvSignal(o.body,HF_TAIL,LT_TAIL,.803f,1.253f,1.051f,1.113f,.028f);
  hvSignal(o.body,HF_TAIL,LT_IND_L,.790f,1.190f,.947f,1.007f,.028f);
  hvSignal(o.body,HF_TAIL,LT_REV,.79f,1.02f,.833f,.898f,.028f);
  hvBand(b,HF_TAIL,lagoon,0,1.29f,.605f,.711f,.043f,0,12);
  hvBand(b,HF_TAIL,hvSteel,0,1.23f,.382f,.411f,.044f,0,4);
  o.tail=B(1.014f,1.094f,-.02f);
}

void CarBuild::kestrelArmor() {
  Mesh &f=o.part[VP_BUMP_F];
  const Finish gun=S(0x34383e,M_METAL,.24f,0,.68f), hot=S(0xda2c16,M_PLAIN,.29f);
  // Upper running-light gallery. The bonnet overhangs the light wells.
  hvBand(o.body,HF_NOSE,gun,0,1.30f,1.015f,1.113f,.038f,.009f,14);
  hvBand(o.body,HF_NOSE,hvVoid,0,1.15f,1.035f,1.102f,.046f,.008f,4);
  hvBand(o.body,HF_NOSE,hvNickel,0,.38f,1.074f,1.087f,.052f,.003f);
  for(int i=0;i<5;i++){
    float t=.441f+.137f*i;
    hvSignal(o.body,HF_NOSE,i==4?LT_IND_L:LT_HEAD_L,t,t+.116f,1.048f,1.091f,.059f,.017f, i==4?0xff7714:0xd9edff);
  }
  both(o.body,[&](Pen &k){
    k.hy=1.13f;
    k.m.st=paint;
    k.grid(lin(0,1.19f,hi?33:15),lin(0,1,hi?7:4),[&](float u,float v){
      const float q=smooth(0,.68f,u);
      float y=lerpM(1.114f,1.175f,v)+.004f*q;
      float lift=.003f+.054f*(1.f-smooth(.039f,.996f,v));
      return F(u+.056f*q*v,y,-lift);
    },14,nullptr,.021f);
    hvPress(k,HF_NOSE,hvVoid,.424f,.493f,.729f,1.014f,.073f,.062f,.019f,15);
    hvPress(k,HF_NOSE,hot,.442f,.467f,.76f,.986f,.08f,.067f,.018f);
    hvPress(k,HF_NOSE,gun,1.067f,1.33f,.754f,1.018f,.047f,.033f,.052f,15);
    for(int i=0;i<3;i++)hvPress(k,HF_NOSE,i?hvSteel:hot,1.093f,1.278f,.796f+.063f*i,.821f+.063f*i,.055f,.050f,.021f,4);
    // Smoke-black quarter sail, metal ribs with an oblique leading return on the fixed C-pillar.
    auto sail=[&](float x,float z,float y,float h,float gap,Finish m){
      k.m.st=m;
      k.grid(cuts(x,z,hi?.068f:.136f),lin(y,h,(h-y>.18f)?(hi?13:6):3),[&](float u,float v){
        const float end=sh.G(1,v).x+.076f, begin=-1.24f-.111f*v;
        auto p=sh.G(sh.sX(lerpM(begin,end,u),lerpM(begin,end,u),v),v);
        p.z+=gap+.014f*sinf(PI*v)+.004f*sinf(PI*(v-y)/(h-y));return p;
      },15,nullptr,.018f);
    };
    sail(.021f,.996f,.029f,.968f,.015f,gun);
    sail(.07f,.93f,.166f,.824f,.021f,hvGlass);
    for(int i=0;i<5;i++)sail(.106f,.889f,.215f+i*.119f,.251f+i*.119f,.034f,i==0?hvRed:hvSteel);
    // Raked polymer visor and compact rooftop warning array.
    hvFrame(k,hvGlass,0,.999f,.824f,.937f,.014f,.077f,0,14);
    hvFrame(k,gun,0,.999f,.935f,.998f,.077f,.006f,0,14);
    hvFrame(k,hvSteel,0,.999f,.924f,.936f,.078f,.080f,0,0);
    if(hi)for(int j=0;j<3;j++)
      hvFrame(k,hvAmber,.43f+j*.124f,.518f+j*.124f,.891f,.921f,.065f,.080f,0,0);
    silkMould(k,gun,-2.176f,-1.365f,1.153f,1.198f,.009f,.009f,.018f,.013f,-.025f);
    silkMould(k,hvRed,-2.145f,-1.870f,1.168f,1.183f,.019f,.004f,.006f,.004f,-.008f);
  });
  both(f,[&](Pen &k){
    // Independent crash beam. Forged end cheeks meet the wraparound grille above the plate.
    auto &m=k.m;m.st=gun;
    m.tube({{2.467f,.423f,.378f},{2.589f,.502f,.384f},{2.651f,.654f,.412f},
           {2.652f,.718f,.419f},{2.64f,.74f,.438f},{2.585f,.74f,.514f},{2.482f,.732f,.543f}},.046f,hi?12:7);
    m.st=hvSteel;
    m.tube({{2.648f,.715f,.413f},{2.655f,.715f,.314f},{2.663f,.715f,0}},.025f,hi?12:7);
    hvPress(k,HF_NOSE,gun,.951f,1.315f,.444f,.667f,.046f,.073f,-.043f,15);
    hvPress(k,HF_NOSE,hvSteel,.965f,1.33f,.556f,.607f,.069f,.074f,-.012f);
    hvPress(k,HF_NOSE,hvSteel,0,.622f,.315f,.416f,-.053f,.071f,-.004f,14);
    for(float t:{.132f,.246f,.36f,.474f})hvPress(k,HF_NOSE,hvVoid,t,t+.058f,.338f,.392f,-.016f,.054f,.011f);
  });
  both(o.part[VP_TRUNK],[&](Pen &k){
    k.hy=1.f;k.m.st=gun;
    for(int i=0;i<4;i++)k.grid(lin(0,.935f,hi?10:5),{0,.81f,1},[&](float b,float w){
      auto p=sh.screen(true,b,.638f+i*.077f+.044f*w);p.x-=.056f*(1.f-w)+.009f;return p;
    },10,nullptr,.015f);
  });
}

void CarBuild::relayCrown(Finish mint) {
  // Tall one-piece front cowl. The grille tapers up into the load deck beside the cab.
  both(o.body,[&](Pen &k){
    k.hy=1.13f;
    hvPress(k,HF_NOSE,hvShell,0,1.186f,.843f,.969f,.021f,.064f,.028f,14);
    hvPress(k,HF_NOSE,paint,0,1.218f,.969f,1.030f,.064f,-.005f,.016f,14);
    hvPress(k,HF_NOSE,hvVoid,.117f,.865f,.862f,.947f,.035f,.063f,.051f,4);
    for(int j=0;j<9;j++){
      float t=.152f+.08f*j;
      hvPress(k,HF_NOSE,j%3?hvSteel:mint,t,t+.039f,.872f,.939f,.046f,.067f,.041f);
    }
    hvPress(k,HF_NOSE,hvNickel,.881f,1.121f,.929f,.947f,.059f,.066f);
    hvFrame(k,hvGlass,0,.996f,.860f,.996f,.020f,.010f,0,14);
    hvFrame(k,hvShell,.902f,.995f,.038f,.868f,.021f,.044f);
    hvFrame(k,hvNickel,.913f,.931f,.103f,.81f,.029f,.052f,0,0);
    // Rounded wind deflector with a reefer intake. The rising roof is tangent to the new cab line.
    auto Pod=[&](float u,float v) {
      const float side=smooth(.708f,1,v);
      auto p=sh.roof(u*.379f,v*.86f);
      p.y+=(1.f-.8f*side)*(.11f+.181f*smooth(0,.307f,u))*smooth(1,.706f,u)+.004f;
      p.x+=.107f*(1.f-.7f*side)*smooth(.278f,0,u);
      return p;
    };
    auto Nose=[&](float v,float h){return lerpM(sh.roof(0,v*.86f),Pod(0,v),h);};
    const Cuts U=hi?Cuts{0,.052f,.13f,.176f,.224f,.311f,.698f,.758f,.846f,.906f,.969f,1}:Cuts{0,.151f,.31f,.70f,.84f,1};
    const Cuts V=hi?Cuts{0,.284f,.59f,.708f,.781f,.84f,.926f,.974f,1}:Cuts{0,.32f,.71f,.846f,1};
    k.m.st=paint;k.grid(U,V,Pod);
    k.m.st=hvShell;
    k.grid(U,{0,1},[&](float u,float h){return lerpM(sh.roof(u*.379f,.86f),Pod(u,1),h);});
    k.grid(V,{0,1},Nose);
    k.m.st=hvVoid;
    k.grid(lin(.057f,.728f,7),{.10f,.764f},[&](float v,float h){return Nose(v,h)+vec3{.007f,0,0};});
    k.m.st=mint;
    k.grid(lin(.09f,.661f,5),{.381f,.53f},[&](float v,float h){return Nose(v,h)+vec3{.013f,0,0};});
    for(int j=0;j<4;j++){
      float a=.414f+.074f*j;k.m.st=hvShell;
      k.grid({a,a+.031f},lin(.091f,.624f,5),[&](float u,float v){
        return Pod(u,v)+vec3{0,.017f,0};
      },15);
    }
  });
  both(o.part[VP_BUMP_F],[&](Pen &k){
    hvPress(k,HF_NOSE,hvShell,.192f,.432f,.392f,.624f,.079f,.064f,.082f,15);
    hvPress(k,HF_NOSE,hvSteel,.243f,.351f,.394f,.624f,.091f,.072f,.082f,15);
    hvPress(k,HF_NOSE,hvSteel,.908f,1.323f,.382f,.628f,.042f,.078f,.044f,15);
    hvBead(k,HF_NOSE,hvGlass,.975f,1.295f,.430f,.572f,.074f,.010f,.042f,.025f);
    hvBead(k,HF_NOSE,hvAmber,1.012f,1.26f,.486f,.513f,.085f,.004f,.012f,.004f);
  });
}

void CarBuild::atlasGuard() {
  // Low split glass behind a proud two-stage slab. The spine meets the front radiator guard.
  both(o.body,[&](Pen &k){
    k.hy=1.45f;
    hvFrame(k,hvShell,0,.999f,.009f,.231f,.026f,.064f,0,14);
    hvFrame(k,paint,.089f,.941f,.018f,.168f,.046f,.078f,.057f);
    hvFrame(k,hvSteel,0,.997f,.205f,.221f,.073f,.074f,0,0);
    hvFrame(k,hvShell,0,.084f,.213f,.84f,.094f,.099f,.012f,14);
    hvFrame(k,hvSteel,0,.033f,.227f,.822f,.112f,.116f,0,14);
    hvFrame(k,hvShell,.903f,.999f,.199f,.818f,.076f,.064f,-.006f);
    hvFrame(k,hvShell,0,.998f,.787f,.906f,.14f,.104f,0,14);
    hvFrame(k,hvVoid,0,.995f,.798f,.866f,.15f,.129f,0,14);
    hvFrame(k,paint,0,.997f,.894f,.997f,.116f,.003f,0,14);
    for(int j=0;j<4;j++){
      float t=.15f+.18f*j;
      hvFrame(k,S(0xff920d,M_GLOW,.31f,.182f),t,t+.12f,.807f,.849f,.159f,.146f,0,0);
    }
    // Plate tongue and layered armour either side of the radiator.
    hvPress(k,HF_NOSE,paint,0,1.16f,1.323f,1.408f,.103f,-.003f,.048f,14);
    hvPress(k,HF_NOSE,hvSteel,0,.109f,.831f,1.266f,.115f,.074f,.01f,14);
    hvPress(k,HF_NOSE,hvVoid,0,.081f,.831f,1.266f,.124f,.083f,.005f,14);
    for(int i=0;i<5;i++){
      float y=.87f+.074f*i;
      hvPress(k,HF_NOSE,i==4?hvGold:hvSteel,0,.054f,y,y+.031f,.133f-.007f*i,.126f-.007f*i,0,6);
    }
    hvPress(k,HF_NOSE,hvShell,.498f,.631f,.828f,1.255f,.122f,.095f,.046f,15);
    hvPress(k,HF_NOSE,hvSteel,.528f,.58f,.854f,1.251f,.142f,.107f,.044f,15);
    hvPress(k,HF_NOSE,paint,.674f,1.244f,1.145f,1.255f,.062f,.113f,.045f,15);
    hvPress(k,HF_NOSE,hvVoid,1.164f,1.37f,.831f,1.141f,.045f,.058f,.044f,15);
    for(int i=0;i<3;i++)hvPress(k,HF_NOSE,hvSteel,1.193f,1.343f,.878f+.082f*i,.91f+.082f*i,.075f,.059f,.019f,4);
  });
  both(o.part[VP_BUMP_F],[&](Pen &k){
    hvPress(k,HF_NOSE,hvSteel,.16f,.651f,.383f,.552f,-.014f,.147f,.051f,15);
    hvPress(k,HF_NOSE,hvShell,.676f,1.316f,.441f,.814f,.086f,.11f,.031f,15);
    hvPress(k,HF_NOSE,paint,.738f,1.282f,.691f,.794f,.128f,.117f,.051f,15);
    hvBead(k,HF_NOSE,hvGlass,.782f,1.252f,.481f,.673f,.114f,.014f,.053f,.015f);
    for(int j=0;j<3;j++)
      hvBead(k,HF_NOSE,hvGold,.861f+j*.106f,.903f+j*.106f,.518f,.578f,.130f,.004f,.012f,.035f);
  });
  hvSignal(o.part[VP_BUMP_F],HF_NOSE,LT_HEAD_L,.812f,1.186f,.603f,.635f,.137f,.031f,0xffffbd);
}

void CarBuild::metroGlider(Finish lagoon,Finish teal) {
  Mesh &f=o.part[VP_BUMP_F];
  // Two-tone glazed canopy, rolled lintel extending past the route indicator and down the front pillars.
  both(o.body,[&](Pen &k){
    k.hy=1.48f;
    hvFrame(k,hvGlass,0,.998f,.014f,.139f,.016f,.040f,0,14);
    hvFrame(k,lagoon,0,.994f,.077f,.093f,.043f,.049f,0,0);
    hvFrame(k,hvShell,.908f,.999f,.068f,.805f,.068f,.049f,.0f,15);
    hvFrame(k,teal,.929f,.946f,.100f,.746f,.074f,.057f,.0f,0);
    hvFrame(k,hvGlass,.743f,.902f,.677f,.741f,.042f,.026f,.027f);
    hvFrame(k,hvAmber,.773f,.878f,.696f,.729f,.048f,.041f,.018f,0);
    // The visor joins the top rail above the glazing. Keep the route display unobscured.
    auto crest=[&](float t,float v){
      const float ax=smooth(.68f,.999f,t), round=smooth(.684f,.997f,v);
      auto p=sh.roof(.103f*v,.999f*t);
      p.x+=.315f*smooth(.51f,.0f,v)*(1.f-.81f*ax);
      p.y+=(1.f-.78f*ax)*(.12f+.042f*sinf(PI*v))*(1.f-round)+.006f;
      return p;
    };
    const Cuts T=hi?Cuts{0,.23f,.58f,.68f,.727f,.789f,.83f,.886f,.938f,.972f,1}:Cuts{0,.51f,.681f,.86f,1};
    const Cuts U=hi?Cuts{0,.063f,.183f,.307f,.427f,.513f,.672f,.78f,.905f,1}:Cuts{0,.23f,.50f,.69f,.83f,1};
    k.m.st=hvShell;
    k.grid(T,U,crest);
    k.grid(U,{0,1},[&](float t,float h){return lerpM(crest(1,t),sh.roof(.103f*t,1),h);});
    k.grid(T,{0,1},[&](float t,float h){return lerpM(crest(t,0),sh.roof(0,t),h);});
    k.m.st=lagoon;k.grid(T,{.069f,.155f},[&](float t,float h){
      return crest(t,h)+vec3{.012f,.007f,0};
    });
    // Fixed streamlined hub skirt covering only the upper tire and leaving the wheel visible.
    const float x=sh.d.axR;
    auto skirt=[&](float t,float u,float off){
      float v=fabsf(t),ee=smooth(.808f,1,v);
      return vec3{x+lerpM(.616f*sinf(1.284f*t),.877f*t-.144f,u),
                  lerpM(.48f+.616f*cosf(1.284f*t),1.228f,u),
                  1.275f+.072f*(1.f-ee)*smooth(1,.623f,u)-.014f*smooth(.938f,1,u)+off};
    };
    const Cuts Sx=lin(-1,1,hi?46:20);
    auto apron=[&](Finish m,float a,float b,float gap,int rim){
      k.m.st=m;
      k.grid(Sx,cuts(a,b,.094f),[&](float t,float u){return skirt(t,u,gap);},rim,nullptr,.032f);
    };
    apron(hvShell,0,1,0,15);
    apron(lagoon,.174f,.87f,.008f,0);
    apron(teal,.084f,.111f,.005f,0);
    apron(hvSteel,.932f,.97f,.005f,0);
    for(int j=0;j<7;j++){
      float t=-.78f+j*.225f;
      k.m.st=j==0?hvAmber:hvVoid;
      k.grid({0,.12f,.43f,.68f,.88f,1},{.29f,.314f,.50f,.645f,.674f},[&](float z,float u){
        float r=(u<.298f||u>.651f)?.017f:0;
        return skirt(t+.094f*z+r*(1-2*z)+.13f*u,u,.014f);
      },15,nullptr,.008f);
    }
    // Grille set under the curved nose. Short silver chamfers terminate at the headlight recesses.
    hvPress(k,HF_NOSE,lagoon,0,1.267f,1.071f,1.12f,.111f,.013f,.049f,14);
    hvPress(k,HF_NOSE,hvNickel,0,.72f,.988f,1.01f,.050f,.045f,-.019f);
    hvPress(k,HF_NOSE,hvShell,.639f,.728f,.802f,1.024f,.093f,.071f,-.103f,15);
    hvPress(k,HF_NOSE,hvSteel,.648f,.672f,.822f,.999f,.101f,.081f,-.085f);
    hvPress(k,HF_NOSE,lagoon,0,.653f,.792f,.843f,.048f,.089f,-.024f,14);
  });
  both(f,[&](Pen &k){
    hvPress(k,HF_NOSE,lagoon,.712f,1.301f,.422f,.676f,.091f,.123f,.019f,15);
    hvPress(k,HF_NOSE,hvGlass,.776f,1.23f,.46f,.622f,.114f,.131f,.027f,15);
    hvPress(k,HF_NOSE,hvSteel,.25f,.652f,.329f,.429f,.022f,.133f,.105f,15);
    hvPress(k,HF_NOSE,hvShell,.551f,.710f,.412f,.671f,.128f,.136f,.056f,15);
    hvPress(k,HF_NOSE,teal,.606f,.661f,.449f,.651f,.136f,.144f,.046f);
  });
  for(int j=0;j<3;j++)
    hvSignal(f,HF_NOSE,LT_HEAD_L,.861f+j*.107f,.922f+j*.107f,.486f,.598f,.145f,.032f,0x92ffea);
}

void CarBuild::suv() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x352a26, M_PLAIN, .55f);
  inner = S(0x242729, M_PLAIN, .7f);
  setHelm(.46f, .32f);
  hood(2.36f, 1.17f, c.bowF * .8f);
  Finish clad = S(0x191d21, M_PLAIN, .42f);
  pane = hi ? S(0x1d3034,M_PANE,.046f,0,.24f) : S(0x121a1c,M_METAL,.12f,0,.4f);
  fascia(o.body,false,0,sh.uOf(2.16f),c.yF+.006f,{},paint);
  fascia(o.body,true,.785f,sh.L-sh.uOf(-2.18f),c.yR+.006f,{},paint);
  bumper(false,.362f,c.yF,.49f,.411f,.496f,clad,.017f);
  bumper(true,.372f,c.yR,0,0,0,clad,.014f);












  side4(line(.985f, .995f), line(-.07f, -.08f), line(-.08f, -.09f), line(-.985f, -1.10f, .5f, 1.1f, .01f), 2.16f, -2.18f, clad);
  glasshouse({{{0, .06f, 0}, {2, -.035f, -.095f}, 0}, {{2, -.125f, -.165f}, {2, -1.06f, -1.02f}, 1}, {{2,-1.23f,-1.28f},{1,.26f,0}, -1}}, .811f, .936f,
             trim, trim, false);
  tailgate(.785f, c.yR + .012f, .08f);
  seats({s.seat, {-.72f, .90f, 0}, {-1.62f, .92f, 0}}, .64f);
  cockpit(1.08f, -2.30f, 1.17f, .88f, inner, .48f);
  underside(.36f, 2.25f, -2.3f, .84f);
  exhaust(-2.40f, .40f, .55f, .051f,.24f,true);
  engineBay(1.12f, 2.28f, .74f, .48f, 1.08f, 8, 0x3a3c40);
  plates(.585f, .585f, VP_BUMP_R, .032f, .034f);
  mirrors(.80f, 1.305f, trim, {.06f, .085f, .11f});
  kestrel();































}

void CarBuild::van() {
  const CarDef &c = sh.d;
  hasLid[1] = false;
  seatF = S(0x4a4e54, M_PLAIN, .6f);
  inner = S(0x5a5c5e, M_PLAIN, .8f);
  setHelm(.44f, .34f);
  o.helmTilt = .75f;
  hood(2.48f, 2.12f, c.bowF * .8f);
  Finish bump = S(0x2a2c2f, M_PLAIN, .65f);
  pane = hi ? S(0x243b3d,M_PANE,.064f,0,.20f) : S(0x101b20,M_METAL,.12f,0,.42f);
  fascia(o.body,false,0,sh.uOf(2.26f),c.yF+.006f,{},paint);



  bumper(false, .36f, c.yF, .50f, .42f, .50f, bump, .02f);
  bumper(true, .38f, c.yR, 0, 0, 0, bump, .03f);
  const Edge a=line(1.235f,1.235f),b=line(.40f,.38f);
  auto forwardSeam=[&](Mesh &m,size_t start){
    for(size_t i=start;i<m.v.size();++i){
      auto &p=m.v[i].p;
      if(p.y<.815f || p.x<.425f || p.x>2.26f)continue;
      float old=p.x;
      const float weight=old<1.235f?(old-.425f)/.810f:(2.26f-old)/1.025f;
      float x=old+.474f*weight*smooth(.815f,1.063f,p.y);
      float rise=smooth(.914f,1.13f,p.y)*(sh.sh(sh.uOf(x))-sh.sh(sh.uOf(old)));
      float y=std::min(p.y,1.105f);
      p.z+=sgn(p.z)*(sh.side(x,y+rise).z-sh.side(old,y).z);
      p.y+=rise;
      p.x=x;
    }
  };
  size_t cornerStart=o.body.v.size();
  wing(o.body,1.235f,2.26f,a,false);
  forwardSeam(o.body,cornerStart);

  arches(paint);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(
        cols(-2.55f, .38f), rows(),
        [&](float x, float v) {
          float u = sh.uOf(x);
          return sh.tub(u, row(u, low(x), v));
        },
        2 | 8);
  });
  size_t jambStart=o.body.v.size();
  size_t doorStartL=o.part[VP_DOOR_FL].v.size(),doorStartR=o.part[VP_DOOR_FR].v.size();
  door(0,b,a,inner,.56f,1.02f);
  forwardSeam(o.body,jambStart);
  forwardSeam(o.part[VP_DOOR_FL],doorStartL);
  forwardSeam(o.part[VP_DOOR_FR],doorStartR);
  o.pivot[VP_DOOR_FL] = {1.60f, .8f, -.95f};
  o.pivot[VP_DOOR_FR] = {1.60f, .8f, .95f};
  glasshouse({{{0, .06f, 0}, {2, 1.76f, 1.33f}, -1}, {{2, 1.70f, 1.27f}, {2, .46f, .44f}, 0}}, .80f, .86f, trim, trim, false);
  // rear doors: two leaves with a window each
  {
    fascia(o.body,true,.92f,sh.L-sh.uOf(-2.55f),c.yR+.006f,{},paint);



    Mesh &d = o.part[VP_TRUNK];
    Cuts U = cuts(-1, 1, hi ? .16f : .5f, {-.86f, -.10f, .10f, .86f}), V = cuts(0, 1, hi ? .2f : .4f, {.18f, .80f});
    auto hole = [&](int i, int j) {
      float b_ = fabsf(U[i] + U[i + 1]) * .5f, h = (V[j] + V[j + 1]) * .5f;
      return b_ > .10f && b_ < .86f && h > .18f && h < .80f;
    };
    Pen k(&d);
    k.m.st = paint;
    auto P = [&](float b_, float h) { return sh.screen(true, b_, h); };
    k.grid(U, V, P, 0, hole);
    Pen g(&o.pane[VP_GLASS_R]);
    g.m.st = pane;
    g.grid(
        U, V,
        [&](float b_, float h) {
          vec3 p = P(b_, h);
          p.x += .012f;
          return p;
        },
        0, [&](int i, int j) { return !hole(i, j); });
    both(d, [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, .92f, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a_ = PI / 2 * c.rs;
            return sh.tub(u, v < .85f ? lerpM(c.yR + .012f, y1, v / .85f) : y1 + (v - .85f) / .25f * (a_ + sh.over(u)));
          },
          2 | 4);
      if (hi) {
        h.m.st = trim;
        h.m.box({-2.692f, .95f, .06f}, {.012f, .05f, .012f});
        h.m.st = S(0x060606, M_PLAIN, .9f);
        h.m.box({-2.686f, 1.35f, 0}, {.004f, .72f, .0035f});
        h.m.st = rubber;
        for (float y : {.80f, 1.10f}) {
          vec3 q_ = B(.925f, y);
          h.m.box(q_ + vec3{-.004f, 0, 0}, {.012f, .035f, .014f});
        }
        vec3 hp = P(.95f, .62f);
        h.m.box(hp - vec3{.004f, 0, 0}, {.012f, .035f, .014f});
      }
    });
    o.pivot[VP_TRUNK] = {-2.66f, 1.2f, -.93f};
  }
  seats({s.seat}, 0);
  cockpit(2.06f, -2.6f, 1.25f, .84f, inner, .48f, false);
  underside(.32f, 2.45f, -2.5f, .82f);
  exhaust(-2.60f, .36f, .5f, .032f);
  engineBay(1.95f, 2.52f, .66f, .45f, 1.0f, 0, 0x2a2c2e);
  plates(.514f, .732f, VP_TRUNK, .029f, .038f);
  mirrors(1.42f, 1.36f, trim, {.05f, .13f, .10f}, true);
  relayVan();
  if (!hi) return;
  MB m(&o.body);
  m.st = S(0x8a8d90, M_PLAIN, .8f);
  for (float q_ : {-1.f, 1.f}) {
    for (float y : {.9f, 1.3f, 1.65f}) m.bbox({-2.3f, y, q_ * .72f - .16f}, {-.2f, y + .02f, q_ * .72f + .16f});
  }
  for (int i = 0; i < 9; i++) {
    m.st = S(i % 3 == 0 ? 0xa8834e : i % 3 == 1 ? 0x8a6a3c : 0x3a5a7a, M_CLOTH, .9f);
    m.roundBox({-2.1f + i * .21f, 1.0f + (i % 2) * .4f, i % 2 ? .72f : -.72f}, {.09f, .08f, .12f}, .01f);
  }
  m.st = S(0x6a6c6e, M_METAL, .5f, 0, .5f);
  for (float z = -.75f; z < .8f; z += .15f) m.cyl({.33f, .5f, z}, {.33f, 1.95f, z}, .008f, .008f, 5, false);
  both(o.body, [&](Pen &k) {
    k.in = true;
    k.m.st = S(0x8a8d90, M_PLAIN, .8f);
    k.grid(cuts(-2.6f, .30f, .4f), lin(0, 1, 5), [&](float x, float h) {
      vec3 p = sh.G(clampf(sh.sX(x, x, h), 0, .97f), h * .97f);
      p.z -= .05f;
      return p;
    });
    k.m.bbox({-2.55f, .45f, .56f}, {.30f, 1.0f, .58f});
    k.m.bbox({-2.55f, .98f, .56f}, {.30f, 1.0f, .94f});
    k.in = false;
    k.m.st = S(0x08080a, M_PLAIN, .9f);
    auto ln = [&](float x) {
      k.grid({x - .0035f, x + .0035f}, lin(c.yb, 1.14f, 5), [&](float xx, float w) { return sh.side(xx, w, .0015f); });
      k.grid({x - .0035f, x + .0035f}, lin(0, .88f, 5), [&](float xx, float h) {
        float st_ = sh.sX(xx, xx, h);
        vec3 p = sh.G(st_, h);
        p.z += .0015f;
        return p;
      });
    };
    ln(.30f);
    ln(-.92f);


    k.m.st = trim;
    k.m.roundBox({-.78f, 1.02f, .985f}, {.07f, .016f, .012f}, .008f);
  });
}

} // namespace HAL
