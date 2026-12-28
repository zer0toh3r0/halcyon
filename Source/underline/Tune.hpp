#pragma once
#include "vehicles/Specs.hpp"
namespace HAL {
struct Tune {
  uint8_t finish=0,livery=0,kit=0,wing=0,wide=0,stance=0,rims=0,tyres=0,motor=0,boost=0,gears=0,glow=0,lamps=0,brakes=0,level=0;
  unsigned accent=0;
  bool active()const{return finish||livery||kit||wing||wide||stance||rims||tyres||motor||boost||gears||glow||lamps||brakes;}
};
namespace UL {
inline unsigned inkOf(const Tune &t){return t.accent?t.accent:0x4feeff;}
// The upper two bits select standard, motorcycle, bespoke or armoured
// panel coordinates. The model's custom profile follows
// the donor model and livery even if an owner changes their base colour.
inline bool bespoke(int k,int l){
  return (k==VK_PRELUDE_R&&l==4)||(k==VK_MANTICORE&&l==2)||
         (k==VK_CIRRUS&&l==5)||(k==VK_OBERON&&l==3)||(k==VK_VANTA&&l==1);
}
inline uint32_t coatOf(const Tune &t,bool bike=false,int kind=-1){
  if(!t.finish&&!t.livery)return 0;
  unsigned col=inkOf(t);
  unsigned profile=bike?64:bespoke(kind,t.livery)?128:
                   (kind==VK_SUV||kind==VK_BASTION)?192:0;
  return ((uint32_t(t.finish+t.livery*8+profile))<<24)|((col&255)<<16)|(col&0xff00)|((col>>16)&255);
}
inline float drop(int kind,const Tune &t){
  const float r=VEH[kind].wheelR;
  return t.stance==1?-r*(twoWheeler(kind)?.048f:.075f):t.stance==2?r*(twoWheeler(kind)?.065f:.128f):0.f;
}
inline float offset(int kind,const Tune &t){
  return !twoWheeler(kind)&&t.wide?VEH[kind].wheelW*.286f:0.f;
}
inline float widthScale(const Tune &t){return 1.f+(t.tyres==2?.09f:t.tyres?.052f:0.f)+(t.wide?.055f:0.f);}
inline uint32_t driveKey(int kind,const Tune &t){
  unsigned p=t.stance|t.wide<<2|t.tyres<<3|t.motor<<5|t.boost<<7|t.gears<<9|t.brakes<<11;
  return p?(p<<8)|unsigned(kind):0;
}
inline VehSpec tunedSpec(int kind,const Tune &t){
  VehSpec s=VEH[kind];
  const float h=drop(kind,t),o=offset(kind,t);
  s.cy+=h;s.cgY+=h*.8f;
  if(s.cls==VC_CAR){
    s.track+=o;s.half.z+=o*1.35f;
  }
  s.wheelW*=widthScale(t);
  s.mass*=t.motor==2?1.041f:t.motor?.971f:1.f;
  s.power*=(t.motor==2?1.196f:t.motor?1.104f:1.f)*(t.boost==2?1.165f:t.boost?1.082f:1.f);
  s.vmax*=(t.motor==2?1.06f:t.motor?1.035f:1.f)*(t.boost==2?1.052f:t.boost?1.025f:1.f)*(t.gears==1?.974f:t.gears?1.047f:1.f);
  s.grip*=(t.tyres==1?1.078f:t.tyres?1.039f:1.f)*(t.stance==1?1.035f:t.stance?.98f:1.f)*(t.wide?1.018f:1.f);
  s.brake*=t.brakes?1.12f:1.f;
  return s;
}
}
}
