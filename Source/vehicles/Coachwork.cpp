#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::coachArch(Pen &k,bool rear){
  const auto &c=sh.d;
  const bool taxi=kind==VK_CAB, executive=kind==VK_LIMO, utility=kind==VK_SUV,
             patrol=kind==VK_POLICE, crown=kind==VK_SEDAN;
  const float axle=rear?c.axR:c.axF, wy=c.wy, radius=c.ra;
  const Finish gun=S(0x2d353d,M_METAL,.32f,0,.49f), shadow=S(0x0b0c0e,M_PLAIN,.74f),
        nickel=S(0x889296,M_METAL,.26f,0,.72f), brass=S(0xc29d66,M_METAL,.253f,0,.78f),
        amber=S(0xffaf3a,M_GLOW,.31f,.29f), polymer=S(0x21272d,M_METAL,.39f,0,.32f);
  const float inside=utility?-.018f:taxi?-.012f:-.008f;
  const float bridge=utility?.051f:crown?.030f:.022f;
  // The ends turn down tangentially rather than curling under the tyre.
  float fall=utility?.037f:.096f;
  Cuts A=lin(0,PI,hi?72:28);
  A.insert(A.begin(),{-fall,-fall*.46f});
  A.insert(A.end(),{PI+fall*.46f,PI+fall});
  auto surface=[&](float t,float radial,float lift){
    float a=clampf(t,0.f,PI);
    float x=axle+(radius+radial)*cosf(a), y=wy+(radius+radial)*sinf(a)-fabsf(t-a);
    vec3 p=sh.side(x,y);
    float weight=smooth(.008f,.12f,p.z-.80f);
    return vec3{x,y,p.z+lift+(.005f*weight)*smooth(.14f,.014f,sinf(a))};
  };
  auto roll=[&](float r0,float r1,float z0,float z1,Finish finish,float crown_=0.f){
    k.m.st=finish;
    k.grid(A,lin(0,1,crown_>0?(hi?4:2):1),[&](float t,float u){
      return surface(t,lerpM(r0,r1,u),lerpM(z0,z1,u)+crown_*sinf(PI*u));
    });
  };
  // Opaque inner return seals the gap between the liner and exterior lip.
  // Its outer seam is the very same curve used by the visible flange.
  k.m.st=shadow;
  const float priorY=k.hy;
  k.hy=wy+1.4f; // inward-facing ceiling even on high-clearance trucks
  k.grid(A,{0,.78f,1},[&](float t,float u){
    vec3 p=surface(t,inside,bridge*.34f);
    p.z=lerpM(s.track-s.wheelW*.5f-.112f,p.z,u);
    return p;
  });
  k.hy=priorY;
  k.grid(A,{0,1},[&](float t,float v){
    float theta=clampf(t,0.f,PI);
    vec3 p=surface(t,inside,0);
    float x=axle+(radius+.025f)*cosf(theta), y=wy+(radius+.025f)*sinf(theta)-fabsf(t-theta);
    return vec3{lerpM(p.x,x,v),lerpM(p.y,y,v),s.track-s.wheelW*.5f-.111f};
  });
  roll(inside,inside+.004f,bridge*.34f,bridge*.88f,polymer);
  if(utility){
    roll(inside+.004f,.003f,bridge*.88f,.062f,polymer,.003f);
    roll(.003f,.019f,.062f,.063f,gun,.001f);
    roll(.019f,.061f,.063f,.052f,polymer,.003f);
    roll(.061f,.078f,.052f,.025f,gun,.004f);
    roll(.078f,.092f,.025f,.002f,paint,.002f);
  }else if(crown){
    roll(inside+.004f,.008f,bridge*.88f,.031f,gun,.0015f);
    roll(.008f,.043f,.031f,.029f,S(0x434d55,M_METAL,.342f,0,.44f),.0025f);
    roll(.043f,.049f,.029f,.024f,nickel);
    roll(.049f,.060f,.024f,.002f,paint,.002f);
  }else if(patrol){
    roll(inside+.004f,.014f,bridge*.88f,.024f,polymer,.002f);
    roll(.014f,.031f,.024f,.017f,gun,.002f);
    roll(.031f,.036f,.017f,.012f,nickel);
    roll(.036f,.046f,.012f,.002f,paint,.001f);
  }else if(executive){
    roll(inside+.004f,.005f,bridge*.88f,.023f,gun,.001f);
    roll(.005f,.017f,.023f,.021f,brass,.001f);
    roll(.017f,.021f,.021f,.016f,nickel);
    roll(.021f,.038f,.016f,.002f,paint,.002f);
  }else{
    roll(inside+.004f,.005f,bridge*.88f,.025f,gun,.002f);
    roll(.005f,.012f,.025f,.024f,nickel);
    roll(.012f,.037f,.024f,.020f,paint,.002f);
    roll(.037f,.054f,.020f,.002f,paint,.0015f);
    if(rear)for(float t:{.717f,PI-.717f}){
      k.m.st=gun;
      k.grid(lin(t-.115f,t+.115f,hi?8:4),{.013f,.039f},[&](float a,float r){
        return surface(a,r,.028f);
      },15,nullptr,.015f);
      k.m.st=amber;
      k.grid(lin(t-.095f,t+.095f,hi?7:4),{.019f,.033f},[&](float a,float r){
        return surface(a,r,.031f);
      });
    }
  }
  if(hi&&(utility||crown||patrol))for(int j=0;j<7;j++){
    float t=.139f+(PI-.278f)*j/6;
    vec3 p=surface(t,utility?.039f:crown?.026f:.021f,utility?.061f:crown?.032f:.022f);
    k.m.st=patrol?trim:nickel;
    k.m.cyl(p-vec3{0,0,.004f},p+vec3{0,0,.003f},.008f,.006f,8);
  }
}

void CarBuild::silkExtractor(Pen &k,float x,float y,float width,float height,float rake,Finish accent){
  const Finish bezel=S(0x69717a,M_METAL,.282f,0,.72f),
               fin=S(0x444d54,M_METAL,.332f,0,.41f);
  silkMould(k,bezel,x,x+width,y,y+height,.006f,.003f,.023f,rake);
  silkMould(k,trim,x+.008f,x+width-.008f,y+.008f,y+height-.008f,.010f,.002f,.017f,rake);
  const int nr=hi?4:3;
  for(int j=0;j<nr;j++){
    float t=(j+.5f)/nr,w=y+.014f+(height-.028f)*t;
    float h=x+rake*t+.019f;
    silkMould(k,j==nr-1?accent:fin,h,h+width-.038f,w-.0075f,w+.0065f,.014f,.005f,.006f);
  }
}

void CarBuild::saloonFront() {
  const bool n6=kind==VK_SEDAN, patrol=kind==VK_POLICE, lux=kind==VK_LIMO;
  const Finish gun=S(0x282e35,M_METAL,.34f,0,.60f), blade=S(0x939c9e,M_METAL,.245f,0,.80f),
               gold=S(0xbe965e,M_METAL,.26f,0,.80f), wet=S(0x131b24,M_METAL,.15f,0,.33f),
               smoke=S(0x0b1115,M_PLAIN,.29f), graphite=S(0x181e27,M_METAL,.31f,0,.40f);
  const float end=sh.uOf(lux?3.65f:n6?2.22f:2.24f), corner=end-.044f,
              lo=n6?.570f:patrol?.599f:.572f, top=n6?.777f:patrol?.817f:.914f,
              split=n6?.303f:patrol?.451f:.405f, mid=(lo+top)*.5f;
  fascia(o.body,false,0,end,sh.d.yF+.006f,{{0,corner,lo,top}},n6?paint:graphite);
  both(o.body,[&](Pen &k){
    k.m.st=smoke;
    k.recess(0,corner,lo,top,.106f,[&](float t,float h,float z){return F(t,h,z);},hi?18:8);
    saloonBand(k,false,gun,0,corner,lo-.012f,lo,.004f,.012f,0,0,4);
    saloonBand(k,false,lux?gold:n6?chrome:blade,0,corner,top,top+.011f,.013f,.004f);
    saloonBand(k,false,smoke,0,split,lo,top,-.044f,-.044f);
    if(lux){
      // Upright, gently raked flutes and a raised brass centre keel.
      int N=hi?14:8;
      for(int i=0;i<N;i++){
        float u=.035f+i*(split-.056f)/N;
        k.m.st=i%4==0?gold:blade;
        k.grid({-.009f,0,.008f},{lo,mid,top},[&](float x,float y){
          return F(u+x+.052f*(y-lo),y,fabsf(x)*4.9f-.033f);
        });
      }
      saloonBand(k,false,gold,0,.022f,lo,top,.046f,.059f,0,0,2);
      saloonBand(k,false,chrome,split-.016f,split+.007f,lo,top,.047f,.038f,0,0,3);
      saloonBand(k,false,gold,0,split+.010f,top-.020f,top+.018f,.052f,.041f,0,0,12);
      saloonBand(k,false,gold,0,split+.010f,lo-.024f,lo+.005f,.053f,.050f,0,0,12);
      saloonBand(k,false,wet,0,.093f,.741f,.826f,.066f,.066f,0,.009f,15);
      for(int j=0;j<3;j++)
        saloonBand(k,false,gold,0,.074f-.015f*j,.806f-j*.022f,.815f-j*.022f,.071f,.072f,-.013f);
    }else{
      int N=patrol?6:3;
      for(int i=0;i<N;++i){
        float h=lo+.018f+i*(top-lo-.028f)/N;
        saloonBand(k,false,patrol?gun:i==1?blade:trim,0,split,h,h+.011f,-.019f,-.003f);
      }
      if(hi)for(int j=0;j<9;++j){
        float t=.018f+j*(split-.04f)/9;
        saloonBand(k,false,graphite,t,t+.008f,lo,top,-.032f,-.032f,0,.018f);
      }
      if(n6){
        saloonBand(k,false,graphite,0,corner,.714f,.767f,.009f,.021f,0,0,12);
        saloonBand(k,false,blade,.303f,.58f,.728f,.740f,.019f,.025f);
        for(int i=0;i<5;i++){
          float t=.624f+.045f*i;
          saloonBand(k,false,i==0?blade:trim,t,t+.021f,.723f,.756f,.019f,.026f,0,.023f);
        }
        saloonBand(k,false,chrome,0,.18f,mid-.005f,mid+.005f,.006f,.009f,-.020f);
        saloonBand(k,false,gun,0,.041f,mid-.031f,mid+.031f,.013f,.013f,0,0,14);
        saloonBand(k,false,S(0xe88739,M_GLOW,.31f,.08f),0,.032f,mid-.008f,mid+.009f,.016f,.016f,-.013f);
      }
    }
  });
  const float lampLo=patrol?.65f:lux?.636f:.596f;
  o.head=F(.586f,lampLo+.046f,.008f);
  auto lights=[&](Pen &k,bool lit){
    const Finish light=lit?S(lux?0xffefc8:patrol?0xb5eaff:0xffe6b9,M_GLOW,.23f,.58f):
                            S(lux?0xd4c597:patrol?0x99ccd9:0xe9ddb7,M_GLOW,.20f,.065f);
    if(!lit){
      k.m.st=wet;
      k.recess(split,corner,lo,top,.079f,[&](float t,float w,float dep){return F(t,w,dep);},hi?15:6);
      saloonBand(k,false,lux?gold:gun,split,split+.020f,lo,top,.009f,.009f,0,0,3);
    }
    if(n6){
      // Old rectangular reflector buckets inside a serviceable modern housing.
      for(int j=0;j<2;j++){
        float a=.349f+.196f*j,b=a+.177f;
        if(!lit){
          saloonBand(k,false,blade,a,b,.588f,.702f,-.029f,-.027f,0,.003f,15);
          saloonBand(k,false,smoke,a+.007f,b-.007f,.599f,.691f,-.023f,-.022f);
        }
        saloonBand(k,false,light,a+.014f,b-.014f,.608f,.683f,lit?-.010f:-.016f,lit?-.010f:-.016f);
        if(!lit&&hi)for(int l=1;l<10;l++){
          float u=a+.009f+l*.0158f;
          saloonBand(k,false,alu,u,u+.004f,.608f,.683f,-.012f,-.012f);
        }
      }
      saloonBand(k,false,light,.349f,.826f,.581f,.590f,lit?.005f:.001f,lit?.005f:.001f);
    }else{
      // Rectangular jewel cells sit in the Regent's folded surround.
      if(lux){
        for(int i=0;i<4;i++){
          float u=.442f+i*.080f;
          if(!lit){
            saloonBand(k,false,blade,u,u+.071f,.640f,.756f,-.022f,-.023f,0,.021f,15);
            saloonBand(k,false,wet,u+.006f,u+.065f,.650f,.746f,-.016f,-.017f,0,.021f);
          }
          saloonBand(k,false,light,u+.015f,u+.056f,.666f,.733f,lit?-.003f:-.009f,lit?-.003f:-.009f,0,.02f);
        }
        if(!lit){
          saloonBand(k,false,graphite,.427f,corner-.01f,.823f,.903f,.009f,.017f,-.036f);
          saloonBand(k,false,blade,.429f,corner-.01f,.873f,.891f,.019f,.028f,-.036f);
          for(int j=0;j<6;j++){
            float u=.454f+j*.059f;
            saloonBand(k,false,gold,u,u+.034f,.819f,.853f,.014f,.021f,0,.012f,15);
          }
        }
        saloonBand(k,false,light,.431f,corner-.02f,.786f,.817f,lit?.014f:.007f,lit?.014f:.007f,-.034f);
        saloonBand(k,false,light,.791f,.814f,.626f,.786f,lit?.015f:.009f,lit?.015f:.009f,-.003f,.007f);
        saloonBand(k,false,lit?S(0xff9d36,M_GLOW,.16f,.32f):gold,.428f,corner-.02f,.596f,.609f,lit?.005f:.001f,lit?.005f:.001f,.033f);
      }else{
        for(int j=0;j<2;j++){
          const vec3 axis=norm(vec3{1,.05f,.12f+j*.14f}),p=F(.544f+j*.149f,.699f,.027f);
          int seg=hi?22:9;
          if(!lit){
            k.m.st=blade;
            k.turn(p,axis,{{.065f,-.047f},{.068f,-.008f},{.061f,.003f},{.051f,.002f}},seg);
            k.m.st=wet;
            k.turn(p,axis,{{.051f,.002f},{.042f,.011f},{.0001f,.018f}},seg);
          }else{
            k.m.st=light;
            k.turn(p,axis,{{.044f,.014f},{.033f,.020f},{.0001f,.024f}},seg);
          }
        }
        float z=lit?.008f:.004f;
        saloonBand(k,false,light,.478f,.778f,.775f,.796f,z,z);
        saloonBand(k,false,light,.757f,.778f,.619f,.777f,z,z);
        saloonBand(k,false,light,.545f,.778f,.616f,.634f,z,z);
      }
    }
  };
  auto indicator=[&](Pen &k,bool lit){
    int count=n6?3:lux?2:6;
    for(int i=0;i<count;++i){
      float pitch=(corner-.817f)/count,a=.789f+pitch*i;
      const Finish ind=lit?S(0xff951d,M_GLOW,.26f,.57f):S(0xc56921,M_GLOW,.20f,.068f);
      if(lux)saloonBand(k,false,ind,.810f,corner-.041f,.675f+i*.036f,.694f+i*.036f,lit?.003f:0,lit?.003f:0,.009f);
      else saloonBand(k,false,ind,a,a+.78f*pitch,n6?.603f:.646f,n6?.683f:.777f,lit?.004f:-.006f,lit?.004f:-.006f,0,patrol?.024f:.008f);
    }
  };
  pair(o.part[VP_LAMP_L],o.part[VP_LAMP_R],[&](Pen &k){lights(k,false);indicator(k,false);});
  pair(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],[&](Pen &k){lights(k,true);});
  pair(o.lit[LT_IND_L],o.lit[LT_IND_R],[&](Pen &k){indicator(k,true);});
  if(hi)pair(o.pane[VP_LAMP_L],o.pane[VP_LAMP_R],[&](Pen &k){
    saloonBand(k,false,S(n6?0xf7eedb:0xb8d5e0,M_PANE,.045f,0,-.12f),split+.022f,corner,lo+.004f,top-.004f,.011f,.011f);
  });
  // Heavy energy absorbers, weathered replacement guards or chrome blades.
  bumper(false,.258f,sh.d.yF,patrol?.72f:lux?.53f:.48f,.284f,.377f,lux?paint:n6?trim:graphite);
  chin(false,.176f,.264f,smoke);
  both(o.part[VP_BUMP_F],[&](Pen &k){
    saloonBand(k,false,patrol?gun:lux?gold:blade,0,end,.514f,.528f,.021f,.020f,0,0,12);
    saloonBand(k,false,lux?blade:gun,0,end,.243f,.269f,.008f,.025f,0,0,12);
    if(patrol){
      saloonBand(k,false,blade,.19f,.742f,.396f,.422f,.019f,.028f,.03f);
      for(int j=0;j<4;j++)saloonBand(k,false,trim,.803f+j*.05f,.835f+j*.05f,.290f,.490f,.019f,.025f,0,.046f,3);
    }else if(lux){
      saloonBand(k,false,smoke,.58f,1.022f,.314f,.43f,.021f,.022f,.027f,.035f,15);
      for(int j=0;j<3;j++)
        saloonBand(k,false,j==1?gold:blade,.619f,.996f,.336f+.033f*j,.345f+.033f*j,.025f,.034f,.028f);
    }else{
      saloonBand(k,false,wet,.594f,.811f,.304f,.405f,.017f,.023f,0,.013f,15);
      saloonBand(k,false,S(0xfcbb6e,M_GLOW,.31f,.105f),.636f,.775f,.336f,.374f,.026f,.034f);
    }
  });
}

void CarBuild::saloonTail() {
  const bool n6=kind==VK_SEDAN, patrol=kind==VK_POLICE, lux=kind==VK_LIMO;
  const float end=sh.L-sh.uOf(lux?-3.71f:n6?-2.26f:-2.30f), edge=end-.038f;
  const float cut=n6?.46f:.44f;
  const Finish gun=S(0x262e36,M_METAL,.37f,0,.46f), alloy=S(0x868c90,M_METAL,.24f,0,.81f),
               gold=S(0xc49256,M_METAL,.28f,0,.75f), smoke=S(0x0d1118,M_METAL,.157f,0,.28f),
               red=S(0x970e1a,M_PLAIN,.17f,.051f), amber=S(0xc9601a,M_PLAIN,.20f,.052f),
               tail=S(0xff1622,M_GLOW,.16f,.23f), stop=S(0xff271d,M_GLOW,.15f,.46f);
  Mesh &lid=o.part[VP_TRUNK], &val=o.part[VP_BUMP_R];
  fascia(o.body,true,cut+.005f,end,sh.d.yR+.006f,{},paint);
  o.tail=B(.666f,patrol?.865f:.778f,-.030f);
  for(int wing=0;wing<2;wing++){
    Mesh &where=wing?o.body:lid;
    const float a=wing?cut+.008f:0,b=wing?edge:cut-.006f;
    both(where,[&](Pen &k){
      float low=patrol?.665f:lux?.651f:.621f, top=patrol?.936f:lux?.954f:.912f;
      saloonBand(k,true,gun,a,b,low-.014f,low,.005f,.023f);
      saloonBand(k,true,smoke,a,b,low,top,.023f,.029f,0,0,wing?3:2);
      saloonBand(k,true,lux?gold:alloy,a,b,top,top+.012f,.030f,.027f);
      saloonBand(k,true,gun,a,b,top+.012f,top+.024f,.027f,.002f);
      if(hi&&patrol)for(int j=0;j<4;j++){
        float y=.709f+j*.059f;
        saloonBand(k,true,gun,a,b,y,y+.009f,.026f,.032f);
      }
    });
    // Break the pattern at the boot seam so all centre cells move with the lid.
    auto cell=[&](int lamp,float t,float u,float y,float h,Finish ink,Finish glow,float skew=0,float slope=0) {
      both(where,[&](Pen &k){
        saloonBand(k,true,ink,t,u,y,y+h,.038f,.038f,slope,skew,15);
        if(hi&&h>.052f)
          saloonBand(k,true,alloy,t+skew,u+skew,y+h,y+h+.004f,.039f,.034f,slope);
      });
      if(hi)pair(o.lit[lamp],o.lit[lamp==LT_IND_L?LT_IND_R:lamp],[&](Pen &k){
        saloonBand(k,true,glow,t,u,y+.001f,y+h-.001f,.042f,.042f,slope,skew);
      });
    };
    if(lux){
      cell(LT_TAIL,a,b,.914f,.013f,gold,tail);
      cell(LT_TAIL,a,b,.846f,.024f,red,tail);
      cell(LT_TAIL,a,b,.680f,.011f,red,tail);
      if(wing)for(int j=0;j<9;++j){
        float t=a+.026f+j*(b-a-.045f)/9;
        cell(LT_BRAKE,t,t+(b-a)*.070f,.720f,.097f,red,stop,.024f);
      }
      if(wing)cell(LT_IND_L,a+.103f,b-.019f,.878f,.011f,amber,S(0xff9322,M_GLOW,.22f,.45f));
    }else if(patrol){
      if(!wing){
        cell(LT_TAIL,0,b,.906f,.013f,red,tail);
        for(int i=0;i<4;i++)cell(LT_BRAKE,.235f+i*.049f,.263f+i*.049f,.725f,.147f,red,stop,.017f);
      }else{
        cell(LT_TAIL,a+.006f,b-.008f,.898f,.024f,red,tail);
        cell(LT_TAIL,a+.006f,b-.008f,.680f,.015f,red,tail);
        for(int j=0;j<5;++j){
          float t=a+.019f+j*.068f;
          cell(LT_BRAKE,t,t+.048f,.717f,.156f,red,stop,.050f);
        }
        cell(LT_IND_L,a+.417f,b-.020f,.728f,.045f,amber,S(0xffaa23,M_GLOW,.25f,.48f),.018f);
      }
    }else{
      if(wing)for(int j=0;j<4;j++){
        float p=a+.016f+j*.061f;
        cell(LT_TAIL,p,p+.041f,.848f,.037f,red,tail,.015f);
      }
      cell(LT_TAIL,a,b,.806f,.025f,red,tail);
      if(wing){
        for(int j=0;j<3;j++)
          cell(LT_BRAKE,a+.017f,b-.095f,.643f+j*.051f,.037f,red,stop);
        cell(LT_IND_L,b-.077f,b-.014f,.639f,.146f,amber,S(0xff9519,M_GLOW,.22f,.54f));
      }
    }
    if(!wing)cell(LT_REV,.315f,b-.043f,patrol?.675f:lux?.73f:.651f,patrol?.038f:.060f,alloy,S(0xe4efff,M_GLOW,.24f,.44f));
  }
  if(hi){
    flag(lid,on(sh.L,patrol?.808f:lux?.762f:.715f,.049f),patrol?.426f:.531f,patrol?.085f:.076f,
         patrol?CarSigns::copRear:lux?CarSigns::regentMark:CarSigns::crownMark,.04f);
  }
  bumper(true,.263f,sh.d.yR,0,0,0,lux?paint:n6?trim:gun);
  chin(true,.18f,.269f,trim);
  both(val,[&](Pen &k){
    saloonBand(k,true,lux?gold:alloy,0,end,.524f,.539f,.020f,.022f,0,0,12);
    saloonBand(k,true,smoke,.22f,end,.288f,.386f,.023f,.019f,.038f,.018f,15);
    saloonBand(k,true,lux?alloy:gun,0,end,.233f,.271f,.012f,.026f,0,0,12);
    saloonBand(k,true,red,.692f,.835f,.459f,.484f,.021f,.020f,.004f);
    if(hi&&!n6)for(int j=0;j<5;j++){
      float t=.25f+j*.041f;
      saloonBand(k,true,gun,t,t+.016f,.209f,.366f,.019f,.03f,0,.038f,3);
    }
  });
  plates(n6?.455f:.461f,.424f,VP_BUMP_R,.034f,.046f);
  MB frame(&val);
  frame.X=o.plate[1];
  frame.st=rubber;
  frame.roundBox({0,0,-.021f},{.192f,.098f,.018f},.011f);
  if(hi)for(float x:{-.174f,.174f}){
    frame.st=alloy;
    frame.cyl({x,0,-.006f},{x,0,.004f},.008f,.007f,8);
  }
  // Rolled twin outlets in the rear diffuser.
  if(!n6)both(val,[&](Pen &k){
    for(float z:{.563f,.680f}){
      vec3 p=B(z,.31f,-.050f),ax{-1,-.04f,.05f};
      int count=hi?18:9;
      k.m.st=lux?alloy:gun;
      k.turn(p,ax,{{.053f,-.125f},{.053f,0},{.048f,.006f},{.04f,.006f}},count);
      k.m.st=dark;
      k.turn(p,ax,{{.04f,.005f},{.039f,-.013f},{.0001f,-.015f}},count);
    }
  });
}

void CarBuild::saloonCoach() {
  const bool n6=kind==VK_SEDAN, patrol=kind==VK_POLICE, lux=kind==VK_LIMO;
  const auto &c=sh.d;
  const Finish gun=S(0x1b2532,M_METAL,.31f,0,.61f), nick=S(0xaaa79e,M_METAL,.29f,0,.77f),
               satin=S(0xb59160,M_METAL,.28f,0,.74f), blue=S(0x1354aa,M_PLAIN,.29f),
               warm=S(0xffa640,M_GLOW,.31f,.187f);
  // Individual door strips respect the shut lines. Even the light pipe
  // on the back of the limousine travels with its door.
  auto rail=[&](Pen &k,float lo,float hi_,float y0,float y1,float z0,float z1,Finish mat,bool relative=false,float yaw=0) {
    k.m.st=mat;
    k.grid(cuts(lo,hi_,hi?.092f:.23f),lin(0,1,std::max(1,int((y1-y0)/.042f))),[&](float x,float q_){
      float xx=x+q_*yaw;
      float w=lerpM(y0,y1,q_)+(relative?sh.sh(sh.uOf(xx)):0);
      return sh.side(xx,w)+vec3{0,0,lerpM(z0,z1,q_)};
    });
  };
  auto leaf=[&](Pen &k,float lo,float hi_,bool rear){
    if(patrol){
      const Finish navy=S(0x131f35,M_METAL,.34f,0,.26f);
      auto stripe=[&](float a,float b,float z,Finish mat) {
        k.m.st=mat;
        k.grid(lin(0,1,hi?19:8),lin(a,b,std::max(1,int((b-a)/(hi?.025f:.065f)))),[&](float u,float y){
          float v=(y-.342f)/.435f;
          float x=lerpM(lo-(rear?.104f:.015f)*v,hi_+(rear?-.023f:.009f)*v,u);
          return sh.side(x,y)+vec3{0,0,z};
        });
      };
      stripe(.367f,.416f,.009f,navy);
      stripe(.416f,.442f,.009f,blue);
      stripe(.442f,.452f,.009f,nick);
      stripe(.452f,.765f,.009f,navy);
      stripe(.765f,.777f,.009f,blue);
      silkMould(k,gun,lo+.004f,hi_-.004f,.307f,.361f,.007f,.011f,.013f);
      if(rear)for(int j=0;j<3;j++)
        rail(k,lo+.055f*j+.04f,lo+.055f*j+.067f,.474f,.751f,.014f,.014f,j==0?nick:blue,false,-.077f);
    }else if(n6){
      const Finish shell=rear?S(0x525b62,M_METAL,.41f,0,.38f):S(0x434d56,M_METAL,.36f,0,.42f);
      auto mould=[&](float u,float v,float raised) {
        float x=lerpM(lo-(rear?.085f:.013f)*v,hi_+(rear?-.019f:.013f)*v,u);
        float y=lerpM(.296f,.561f-.045f*x,v);
        float round=smooth(0,.044f,std::min(u,1-u)*(hi_-lo));
        float d=.006f+round*(.010f+.017f*sinf(PI*v));
        return sh.side(x,y)+vec3{0,0,d+raised};
      };
      auto panel=[&](float a,float b,Finish mat,float dz0,float dz1){
        k.m.st=mat;
        auto U=lin(.06f,.94f,hi?17:6);
        U.insert(U.begin(),{0,.011f,.027f,.045f});
        U.insert(U.end(),{.955f,.973f,.989f,1});
        k.grid(U,lin(a,b,b-a>.3f?(hi?7:4):2),[&](float u,float v){
          return mould(u,v,lerpM(dz0,dz1,(v-a)/(b-a)));
        },3,nullptr,.012f);
      };
      panel(0,.156f,gun,-.012f,.002f);
      panel(.156f,.207f,nick,.002f,.003f);
      panel(.207f,.728f,shell,.003f,.005f);
      panel(.728f,.803f,gun,.005f,.004f);
      panel(.803f,.856f,shell,.004f,.004f);
      panel(.856f,1,paint,.004f,-.014f);
      if(hi){
        for(int i=0;i<3;i++){
          k.m.st=i==0?warm:gun;
          float x=.101f+i*.042f;
          k.grid({x,x+.019f},lin(.419f,.623f,4),[&](float u,float v){
            return mould(u+.073f*(v-.419f),v,.007f);
          });
        }
        for(float t:{.067f,.939f}){
          vec3 p=mould(t,.439f,.004f);
          k.m.st=nick;
          k.m.cyl(p,p+vec3{0,0,.004f},.007f,.006f,8);
        }
      }
      rail(k,lo,hi_,-.043f,-.035f,.007f,.008f,chrome,true);
    }else{
      // A single rolled chrome sill, continuous beneath the passenger bay.
      rail(k,lo,hi_,.302f,.331f,.005f,.025f,gun);
      rail(k,lo,hi_,.331f,.359f,.025f,.032f,satin);
      rail(k,lo,hi_,.359f,.369f,.032f,.031f,nick);
      rail(k,lo,hi_,.369f,.433f,.031f,.019f,gun);
      rail(k,lo,hi_,.433f,.475f,.019f,.004f,paint);
      rail(k,lo,hi_,-.074f,-.044f,.009f,.011f,gun,true);
      rail(k,lo,hi_,-.068f,-.061f,.013f,.014f,warm,true);
      rail(k,lo,hi_,-.053f,-.041f,.012f,.004f,satin,true);
    }
  };
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
    leaf(k,lux?1.32f:n6?-.10f:-.148f,lux?2.45f:n6?1.f:.936f,false);
  });
  pair(o.part[VP_DOOR_RL],o.part[VP_DOOR_RR],[&](Pen &k){
    leaf(k,lux?-2.295f:-.964f,lux?-1.493f:n6?-.172f:-.208f,true);
  });
  if(lux)both(o.body,[&](Pen &k){leaf(k,-1.433f,1.261f,false);});
  both(o.body,[&](Pen &k){
    coachArch(k,false);
    coachArch(k,true);
    float xa=c.axR+c.ra+.014f, xb=c.axF-c.ra-.015f;
    rail(k,xa,xb,.194f,.237f,.010f,.044f,trim);
    rail(k,xa,xb,.237f,.269f,.044f,.016f,lux?nick:gun);
    rail(k,xa,xb,.269f,.283f,.016f,.007f,lux?satin:patrol?blue:trim);
    if(lux){
      for(int i=0;i<5;i++){
        float a=3.48f+i*.052f;
        rail(k,a,a+.034f,.533f,.816f,.012f,.009f,gun,false,.046f);
        rail(k,a,a+.009f,.544f,.803f,.015f,.012f,satin,false,.046f);
      }
      // Brushed reveal bordering the stretched passenger cell.
      k.m.st=nick;
      k.grid(lin(.24f,.953f,hi?38:14),{.920f,.958f},[&](float t,float v){
        return sh.G(t,v)+vec3{0,0,.009f};
      });
      k.grid({.423f,.456f},lin(.021f,.936f,hi?10:4),[&](float t,float v){
        return sh.G(sh.sC(t,v),v)+vec3{0,0,.011f};
      });
    }
    if(patrol||n6){
      silkExtractor(k,patrol?-2.249f:-2.212f,.684f,.314f,.127f,.028f,patrol?blue:alu);
    }
  });
  both(o.part[VP_HOOD],[&](Pen &k){
    k.hy=0;
    if(patrol){
      k.m.st=gun;
      k.grid(lin(1.335f,2.447f,hi?21:8),lin(0,.27f,hi?6:3),[&](float x,float z){
        return sh.top(x,z*(1-.38f*(x-1.34f)))+vec3{0,hi?.008f:.016f,0};
      });
      for(int i=0;i<7;++i){
        float t=1.412f+.070f*i;
        k.m.st=i==0?nick:trim;
        k.grid({0,.007f,.014f,.022f,.041f,.059f},lin(0,.184f,hi?9:4),[&](float u,float z){
          return sh.top(t+u+.14f*z,z)+vec3{0,.014f+.013f*smooth(0,.014f,u)*smooth(.059f,.014f,u),0};
        });
      }
    }else if(lux){
      k.m.st=satin;
      k.grid(lin(2.837f,3.951f,hi?24:9),{0,.011f},[&](float x,float z){
        return sh.top(x,z)+vec3{0,.008f,0};
      });
      k.m.st=nick;
      k.grid(lin(2.886f,3.764f,hi?18:8),{.534f,.543f},[&](float x,float z){
        return sh.top(x,z)+vec3{0,.009f,0};
      });
    }else if(hi){
      for(int i=0;i<7;i++){
        k.m.st=i==0?nick:gun;
        k.grid({1.387f,1.493f},lin(.287f+.036f*i,.311f+.036f*i,4),[&](float x,float z){
          return sh.top(x,z)+vec3{0,.009f,0};
        });
      }
    }
  });
  if(n6)crownStreet();
  if(lux)regentCoach();
}

void CarBuild::patrolEquipment(){
  const Finish powder=S(0x171d24,M_METAL,.40f,0,.45f), edge=S(0x7d8b98,M_METAL,.27f,0,.72f);
  for(int q_:{-1,1}){
    decal(o.part[q_>0?VP_DOOR_FR:VP_DOOR_FL],sh.uOf(.395f),.609f,.912f,.273f,
          CarSigns::copDoor,q_,.038f,{1,1,1},.018f,hi?12:5);
    decal(o.part[q_>0?VP_DOOR_RR:VP_DOOR_RL],sh.uOf(-.503f),.616f,.415f,.178f,
          CarSigns::copRoof,q_,.029f,{1,1,1},.017f,hi?7:4);
  }
  const vec3 roof=sh.roof(.382f,0);
  MB m(&o.body);
  m.st=powder;
  m.roundBox(roof+vec3{0,.042f,0},{.129f,.023f,.586f},.018f);
  m.roundBox(roof+vec3{0,.113f,0},{.104f,.012f,.523f},.011f);
  if(hi)flag(m,mTrans(sh.roof(.795f,0)+vec3{0,.009f,0})*mQuat(qbasis({0,0,1},{1,0,0})),
             .568f,.237f,CarSigns::copRoof);
  for(float side:{-1.f,1.f}){
    Pen k(&o.part[VP_BUMP_F]);
    k.m.st=powder;
    float z=side*.382f;
    k.m.tube({{2.563f,.325f,z},{2.716f,.322f,z},{2.746f,.385f,z},{2.726f,.741f,z},
              {2.702f,.786f,z},{2.649f,.806f,z},{2.534f,.804f,z}},.042f,hi?12:6);
    k.m.st=rubber;
    k.m.cyl({2.747f,.419f,z},{2.73f,.703f,z},.046f,.046f,10);
    k.m.st=powder;
    k.m.tube({{2.724f,.542f,z},{2.657f,.542f,z+side*.272f},{2.608f,.495f,z+side*.33f},
              {2.53f,.446f,z+side*.350f}},.023f,8);
    m.st=powder;m.cyl(roof+vec3{0,-.047f,side*.458f},roof+vec3{0,.035f,side*.458f},.044f,.039f,8);
    MB live(&o.lit[side<0?LT_RED:LT_BLUE]);
    const Finish light=S(side<0?0xff1a22:0x326aff,M_GLOW,.22f,.77f),
                 lens=S(side<0?0x9c1121:0x153782,M_METAL,.15f,0,.21f);
    // Side-by-side strobes in the roof, radiator opening and rear window.
    for(int j=0;j<5;++j){
      vec3 p=roof+vec3{-.02f*smooth(2,5,j),.082f,side*(.068f+j*.106f)};
      m.st=lens;
      if(hi)m.roundBox(p,{.114f,.027f,.049f},.01f);
      else m.box(p,{.114f,.027f,.049f});
      live.st=light;
      live.box(p,{.117f,.023f,.046f});
    }
    for(int j=0;j<3;++j){
      vec3 p=F(.079f+j*.089f,.686f,-.023f);
      p.z*=side;
      m.st=lens;m.box(p,{.016f,.026f,.039f});
      live.box(p+vec3{.018f,0,0},{.003f,.023f,.036f});
      vec3 rear=sh.screen(true,(.39f+.139f*j)*side,.247f);
      rear.x+=.016f;
      m.st=powder;m.box(rear+vec3{.032f,0,0},{.030f,.029f,.048f});
      live.box(rear,{.004f,.024f,.043f});
    }
    if(hi){
      vec3 a=sh.roof(.90f,.65f*side);
      m.st=powder;m.cyl(a,a+vec3{0,.04f,0},.034f,.021f,9);
      m.cyl(a,a+vec3{-.108f,side>0?.23f:.386f,0},.006f,.002f,7);
    }
  }
  MB bars(&o.part[VP_BUMP_F]);
  bars.st=powder;
  for(float y:{.327f,.574f,.768f})bars.cyl({2.723f,y,-.378f},{2.723f,y,.378f},.024f,.024f,hi?12:7);
  if(hi)for(float z:{-.383f,.383f}){
    bars.st=edge;bars.cyl({2.762f,.372f,z},{2.783f,.372f,z},.014f,.014f,8);
  }
}

void CarBuild::crownStreet(){
  const Finish ash=S(0x282e36,M_METAL,.384f,0,.40f), alum=S(0x7d898a,M_METAL,.28f,0,.75f),
               ink=S(0x11151c,M_METAL,.26f,0,.21f), copper=S(0xe4661e,M_METAL,.31f,0,.34f),
               amber=S(0xff9a22,M_GLOW,.28f,.22f);
  // Offset air-filter cartridge and flexible conduits all bolt to the moving bonnet.
  Pen bonnet(&o.part[VP_HOOD]);
  bonnet.hy=0;
  auto hatch=[&](float t,float v){
    float z=lerpM(-.376f,.204f,v);
    float x=1.525f+t*.701f-.042f*v;
    float c=smooth(0,.125f,v)*smooth(1,.875f,v)*smooth(0,.16f,t)*smooth(1,.81f,t);
    return sh.top(x,z)+vec3{0,.005f+c*(.049f-.019f*t),0};
  };
  bonnet.m.st=ash;
  bonnet.grid(lin(0,1,hi?25:10),lin(0,1,hi?21:8),hatch,15,nullptr,.010f);
  bonnet.m.st=ink;
  bonnet.grid(lin(.151f,.825f,hi?15:6),lin(.136f,.856f,hi?15:6),[&](float t,float v){
    return hatch(t,v)+vec3{0,.004f,0};
  });
  for(int i=0;i<6;i++){
    float x=.172f+i*.103f;
    bonnet.m.st=i==0?alum:ash;
    bonnet.grid({0,.15f,.56f,1},lin(.173f,.513f,hi?6:3),[&](float u,float v){
      return hatch(x+.076f*u,v)+vec3{0,.008f+.013f*sinf(PI*(.28f+.72f*u)),0};
    },hi?15:0,nullptr,.017f);
  }
  for(int j=0;j<3;j++){
    float v=.58f+.103f*j;
    auto P=[&](float t,float h){return hatch(t,v)+vec3{0,h,0};};
    bonnet.m.st=j==1?copper:alum;
    bonnet.m.tube({P(.196f,.006f),P(.236f,.024f),P(.278f,.026f),P(.727f,.026f),P(.775f,.019f),P(.795f,.006f)},.014f,hi?12:6);
    if(hi)for(float t:{.33f,.657f}){
      bonnet.m.st=trim;
      bonnet.m.cyl(P(t,.026f),P(t+.025f,.026f),.018f,.018f,9);
    }
  }
  // Broad ventilated buttresses, rain channels and louvres over the backlight.
  both(o.body,[&](Pen &k){
    k.m.st=ash;
    k.grid(lin(.036f,.408f,hi?7:4),lin(.042f,.924f,hi?9:4),[&](float w,float h){
      return sh.G(sh.sC(w,h),h)+vec3{0,0,.014f+.024f*sinf(w*7.54f)};
    },15,nullptr,.024f);
    k.m.st=alum;
    k.grid({.368f,.387f},lin(.05f,.926f,hi?9:4),[&](float w,float h){
      return sh.G(sh.sC(w,h),h)+vec3{0,0,.028f};
    });
    for(int i=0;i<4;i++){
      float y=.133f+i*.152f;
      k.m.st=i==0?copper:ink;
      k.grid(lin(.095f,.313f,hi?6:3),{0,1},[&](float w,float v){
        float h=y+.080f*v;
        return sh.G(sh.sC(w,h),h)+vec3{0,0,.064f-.023f*v};
      },hi?15:0,nullptr,.046f);
    }
    k.hy=0;
    k.m.st=ash;
    k.grid(lin(.03f,.977f,hi?16:6),{.787f,.839f,.855f},[&](float t,float b){
      return sh.roof(t,b)+vec3{0,.021f-.34f*fabsf(b-.839f),0};
    },15,nullptr,.019f);
    k.m.st=ink;
    k.grid(lin(.098f,.66f,hi?11:5),lin(0,.68f,hi?8:4),[&](float t,float b){
      return sh.roof(t+.032f*b*b,b)+vec3{0,.009f,0};
    });
    k.m.st=ash;
    k.grid(lin(.047f,.949f,hi?13:6),{.828f,.891f},[&](float h,float b){
      return sh.screen(true,b,h)+vec3{-.029f,.031f,0};
    },15,nullptr,.045f);
    for(int i=0;i<5;i++){
      float h=.241f+i*.167f;
      auto blade=[&](float b,float v){
        return sh.screen(true,b,h)+vec3{-.142f+.136f*v,.008f+.011f*v,0};
      };
      k.m.st=ash;
      k.grid(lin(0,.847f,hi?12:5),{0,1},blade,hi?6:4,nullptr,.014f);
      if(hi){
        k.m.st=i==4?alum:trim;
        k.grid(lin(0,.847f,11),{0,1},[&](float b,float v){
          return blade(b,0)+vec3{-.003f,-.017f*v,0};
        });
      }
    }
  });
  vec3 aerial=sh.roof(.872f,-.592f);
  MB roof(&o.body);
  roof.st=trim;
  roof.cyl(aerial,aerial+vec3{0,.048f,0},.046f,.024f,9);
  roof.cyl(aerial,aerial+vec3{-.14f,.355f,0},.009f,.003f,7);
  // Bent steel front cradle with amber corner pods.
  both(o.part[VP_BUMP_F],[&](Pen &k){
    k.m.st=ash;
    k.m.tube({{2.57f,.291f,.314f},{2.707f,.291f,.314f},{2.722f,.32f,.314f},
              {2.708f,.492f,.314f},{2.689f,.507f,.314f},{2.57f,.505f,.314f}},.033f,hi?10:6);
    k.m.st=alum;
    k.m.tube({{2.704f,.491f,.317f},{2.644f,.491f,.647f},{2.576f,.467f,.781f},
              {2.445f,.429f,.876f},{2.262f,.396f,.906f}},.023f,hi?10:6);
    saloonBand(k,false,ash,.36f,.548f,.303f,.455f,.026f,.036f,0,.017f,15);
    for(int j=0;j<3;j++)
      saloonBand(k,false,j==1?amber:trim,.383f,.52f,.322f+j*.045f,.344f+j*.045f,.044f,.048f);
  });
  both(o.part[VP_BUMP_R],[&](Pen &k){
    saloonBand(k,true,ash,.375f,.506f,.265f,.556f,.046f,.051f,0,.013f,15);
    saloonBand(k,true,alum,.401f,.48f,.312f,.488f,.051f,.057f);
    if(hi)for(float y:{.339f,.462f})saloonBand(k,true,trim,.421f,.462f,y,y+.015f,.061f,.063f);
  });
  both(o.part[VP_TRUNK],[&](Pen &k){
    k.hy=0;k.m.st=ash;
    k.grid(lin(0,1,hi?9:5),lin(0,.411f,hi?17:8),[&](float u,float b){
      float x=-2.556f+.143f*u+.04f*b*b;
      float rise=smooth(.411f,.309f,b)*smooth(1.f,.17f,u);
      return sh.top(x,b)+vec3{0,.005f+.036f*rise,0};
    },15,nullptr,.047f);
  });
}

void CarBuild::regentCoach(){
  const Finish palladium=S(0xcebd9b,M_METAL,.24f,0,.78f), champagne=S(0x9c8462,M_METAL,.29f,0,.70f),
               dusk=S(0x142232,M_METAL,.204f,0,.40f), lacquer=S(0x18202d,M_METAL,.135f,0,.46f),
               honey=S(0xffba57,M_GLOW,.31f,.163f), brass=S(0xd19a4f,M_METAL,.22f,0,.76f);
  both(o.body,[&](Pen &k){
    const vec3 center=sh.side(-3.428f,.805f)+vec3{0,0,.011f};
    for(int i=0;i<3;i++){
      float y=.672f+i*.022f;
      silkMould(k,i==0?honey:champagne,-3.622f+.024f*i,-3.164f-.019f*i,y,y+.010f,.008f,.004f,.004f);
    }
    k.m.st=champagne;
    k.turn(center,{0,0,1},{{.074f,-.022f},{.073f,.018f},{.064f,.025f},{.053f,.025f}},hi?22:9);
    k.m.st=lacquer;
    k.turn(center,{0,0,1},{{.053f,.025f},{.0001f,.031f}},hi?22:9);
    if(hi){
      k.m.st=palladium;
      for(int p=-1;p<=1;p++){
        float dx=p*.024f;
        k.m.cyl(center+vec3{dx-.009f,-.033f,.033f},center+vec3{dx+.009f,.041f-.018f*abs(p),.033f},.005f,.005f,6);
      }
    }
    // Broad fixed coach pillars separate the smoked cabin into three bays.
    auto window=[&](float a,float b,float v0,float v1,float depth,Finish ink){
      k.m.st=ink;
      k.grid(lin(a,b,b-a>.10f?6:1),lin(v0,v1,hi?9:4),[&](float u,float h){
        float x=u-.196f*h;
        return sh.G(sh.sX(x,x,h),h)+vec3{0,0,depth};
      },3,nullptr,.021f);
    };
    window(-.214f,.194f,.047f,.938f,.016f,dusk);
    window(-.210f,-.191f,.053f,.931f,.022f,palladium);
    window(.165f,.188f,.053f,.931f,.022f,palladium);
    window(-.106f,.081f,.062f,.929f,.022f,champagne);
    for(int j=0;j<3;j++){
      float x=-.063f+.048f*j;
      window(x,x+.016f,.18f,.77f,.028f,j==1?honey:lacquer);
    }
    k.m.st=lacquer;
    k.grid(lin(.044f,.417f,hi?8:4),lin(.047f,.946f,hi?10:4),[&](float w,float h){
      return sh.G(sh.sC(w,h),h)+vec3{0,0,.014f+.026f*sinf(7.05f*w)};
    },15,nullptr,.031f);
    for(int j=0;j<5;j++){
      float a=.089f+j*.059f;
      k.m.st=j==0?brass:champagne;
      k.grid({a,a+.018f},lin(.116f,.567f+.071f*j,hi?7:4),[&](float w,float h){
        return sh.G(sh.sC(w,h),h)+vec3{0,0,.021f+.026f*sinf(7.05f*w)};
      },hi?15:0,nullptr,.010f);
    }
    // Dark inset panels trace the roof arc, leaving the champagne cant rails exposed.
    k.hy=0;
    for(int panel=0;panel<2;++panel){
      float start=panel?.461f:.061f, end=panel?.916f:.391f;
      k.m.st=lacquer;
      k.grid(lin(start,end,hi?14:7),lin(0,.765f,hi?8:4),[&](float x,float z){
        return sh.roof(x,z)+vec3{0,.011f,0};
      },15,nullptr,.013f);
      k.m.st=palladium;
      k.grid(lin(start,end,hi?14:7),{.765f,.786f},[&](float x,float z){
        return sh.roof(x,z)+vec3{0,.012f,0};
      });
    }
  });
  // Folded, tapering radiator spine runs between the headlamps into the bonnet.
  both(o.part[VP_HOOD],[&](Pen &k){
    k.hy=0;
    auto blade=[&](float a,float b,float y,float y1,Finish ink){
      k.m.st=ink;
      k.grid(lin(2.789f,3.951f,hi?23:9),{a,b},[&](float x,float z){
        float scale=.44f-.143f*(x-2.789f);
        return sh.top(x,z*scale)+vec3{0,lerpM(y,y1,(z-a)/(b-a)),0};
      },12,nullptr,.041f);
    };
    blade(0,.047f,.051f,.042f,palladium);
    blade(.047f,.94f,.042f,.032f,dusk);
    blade(.94f,1,.032f,.009f,brass);
    blade(1,1.05f,.009f,.005f,champagne);
    if(hi){
      k.m.st=brass;
      vec3 p=sh.top(3.836f,0)+vec3{0,.043f,0};
      k.m.tube({p,p+vec3{-.03f,.083f,.043f},p+vec3{-.092f,.067f,.018f},p+vec3{-.118f,0,0}},.008f,8);
    }
  });
  both(o.part[VP_BUMP_F],[&](Pen &k){
    saloonBand(k,false,dusk,.205f,.425f,.389f,.542f,.039f,.046f,0,0,15);
    for(int j=0;j<7;j++){
      float u=.228f+j*.028f;
      saloonBand(k,false,j%2==0?champagne:palladium,u,u+.013f,.405f,.537f,.045f,.055f,0,.008f);
    }
    saloonBand(k,false,brass,.211f,.436f,.384f,.403f,.041f,.056f);
    saloonBand(k,false,champagne,.421f,.446f,.383f,.557f,.051f,.061f);
    saloonBand(k,false,palladium,.465f,.951f,.452f,.477f,.032f,.047f,.041f,0,15);
  });
  both(o.part[VP_TRUNK],[&](Pen &k){
    k.hy=0;
    k.m.st=lacquer;
    k.grid(lin(-3.92f,-3.39f,hi?12:6),lin(0,.35f,hi?7:4),[&](float x,float z){
      return sh.top(x,z)+vec3{0,.024f-.027f*(x+3.92f),0};
    },15,nullptr,.024f);
    k.m.st=champagne;
    k.grid(lin(-3.92f,-3.39f,hi?12:6),{.346f,.36f},[&](float x,float z){
      return sh.top(x,z)+vec3{0,.028f-.027f*(x+3.92f),0};
    });
  });
}

void CarBuild::bigSedan(Finish bump, Finish frame, bool cage) {
  const CarDef &c = sh.d;
  bool lm = kind == VK_LIMO;
  float f = lm ? 1.41f : 0, r = lm ? -1.41f : 0;
  setHelm();
  hood(2.44f + f, 1.13f + (lm ? 1.50f : 0), c.bowF * .8f);
  trunk(-2.42f + r, -1.90f + (lm ? -1.37f : 0), c.bowR * .9f, .44f, c.yR + .012f);
  saloonFront();
  saloonTail();

















  if (lm) return;
  side4(line(.955f, .965f), line(-.17f, -.19f), line(-.18f, -.20f), line(-.985f, -1.17f, .3f, .95f, .02f), 2.24f, -2.30f, trim);
  glasshouse({{{0, .055f, 0}, {2, -.145f, -.215f}, 0}, {{2, -.235f, -.285f}, {1, .415f, 0}, 1}}, .865f, .925f, frame, trim);
  seats({s.seat, {-.82f, .60f, 0}}, .62f);
  shelf(-1.12f, .984f, .80f);
  cockpit(1.02f, -1.14f, .985f, .84f, inner);
  underside(.20f, 2.4f, -2.45f, .80f);

  engineBay(1.05f, 2.36f, .72f, .34f, .86f, 8, 0x1c4a86);
  boot(-2.40f, -1.70f, .70f, .42f, .93f);

  if (cage && hi) {
    MB m(&o.body);
    m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
    for (float z : {-.66f, 0.f, .66f}) m.cyl({-.36f, .5f, z}, {-.38f, 1.34f, z * .9f}, .012f, .012f, 6);
    m.cyl({-.36f, .96f, -.72f}, {-.36f, .96f, .72f}, .012f, .012f, 6);
    MB g(&o.pane[VP_GLASS_L]);
    g.st = pane;
    g.quad({-.37f, .98f, -.68f}, {-.37f, .98f, .68f}, {-.385f, 1.34f, .58f}, {-.385f, 1.34f, -.58f});
  }
}

void CarBuild::doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f) {
  pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { strip(k, x1 + .03f, x0 - .03f, y, h, .014f, f); });
  pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) {
    if (x3 < x2) strip(k, x3 + .03f, x2 - .03f, y, h, .014f, f);
  });
}

} // namespace HAL
