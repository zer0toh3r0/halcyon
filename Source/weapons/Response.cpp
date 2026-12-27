#include "weapons/Response.hpp"
namespace HAL::gunplay {
const Tune &tune(int kind) {
  //          hip       sight   bloom    up    yaw   bank   rate   back   tilt    FOV   damage at distance
  static constexpr Tune table[] = {
    {0,0,0,0,0,0,34,0,0,0,0,0,1}, {0,0,0,0,0,0,29,0,0,0,0,0,1},
    {.0055f,.0015f,.008f, 2.45f,.48f,.64f,23,.053f,13, .008f,23,65,.72f},
    {.0140f,.0050f,.021f, 1.08f,.52f,.34f,15,.029f,5.6f,.004f,12,44,.53f},
    {.0055f,.0012f,0,     5.20f,.78f,.98f,11,.100f,9, .063f,0,0,1},
    {},
    {.0640f,.0390f,.003f, 6.05f,.95f,1.1f,12,.106f,16,.059f,5,24,.22f},
    {.0030f,.00055f,0,    5.65f,.54f,.85f,17,.093f,12,.052f,0,0,1}
  };
  return table[unsigned(kind)<8u?kind:None];
}
void Response::reset(int kind) {
  auto keep=random;
  *this=Response{};
  weapon=kind;
  random=keep;
}
// Exact critically damped integration. No frame-rate-dependent lerp or mouse correction.
template <class T> static void relax(T &x,T &v,float k,float dt) {
  const float e=expf(-k*dt);
  const T b=v+x*k;
  x=(x+b*dt)*e;
  v=(v-b*(k*dt))*e;
}
void Response::step(float dt,int kind) {
  if(kind!=weapon)reset(kind);
  if(kind==None || dt<=0)return;
  idle+=dt;
  const auto &p=tune(kind);
  relax(displacement,velocity,p.rate,dt);
  relax(push,drive,p.rate*1.52f,dt);
  stop=std::max(0.f,stop-dt);
  pulse*=expf(-dt*20);
  // A short-lived residual holds burst climb between shots and bleeds off on release.
  bias*=expf(-dt*(idle>.19f?5.7f:1.55f));
  if(idle>.115f)heat=std::max(0.f,heat-dt*3.1f);
  if(idle>1.8f)displacement=velocity=bias={};
}
vec3 Response::angles() const {
  auto a=displacement+bias;
  return {clampf(a.x,-.032f,.165f),clampf(a.y,-.055f,.055f),clampf(a.z,-.022f,.022f)};
}
float Response::lift() const {return clampf(push,0.f,1.42f);}
float Response::cone(const Stance &s) const {
  auto &p=tune(weapon);
  float motion=sat(s.speed/5.5f);
  const float wide=weapon==Pump?.43f:1.f;
  const float stance=(1+wide*(.78f*motion+(s.airborne?1.48f:0)))*(s.crouch&&!s.airborne?.80f:1.f);
  return stance*(lerpM(p.hip,p.sight,s.aim)+heat*p.growth*(1-.48f*s.aim)
                 +(weapon==Coil?.017f*(1-s.charge)*(1-s.charge):0));
}
vec3 Response::direction(vec3 d,float scale) const {
  vec3 a=angles()*scale;
  if(fabsf(a.x)+fabsf(a.y)<.000001f)return d;
  auto right=norm(cross(d,{0,1,0})+vec3{0,0,.000001f});
  return norm(d+right*a.y+cross(right,d)*a.x);
}
vec3 Response::deviate(vec3 d,float cone) {
  vec3 right=norm(cross(d,{0,1,0})+vec3{0,0,.000001f});
  float a=random.r(0,TAU), radius=cone*sqrtf(random.r(0,1));
  return norm(d+(right*cosf(a)+cross(right,d)*sinf(a))*radius);
}
void Response::kick(const Stance &s) {
  if(weapon==None || weapon<=Club)return;
  const auto &p=tune(weapon);
  const float brace=(1-.36f*s.aim)*(s.crouch&&!s.airborne?.79f:1.f);
  const float effort=(1+.22f*sat(s.speed/6)+(s.airborne?.32f:0))*(weapon==Coil?.48f+.52f*s.charge:1);
  const float k=brace*effort*clampf(s.grip,.35f,1.f);
  const float x=random.r(-1,1);
  side=weapon==Auto?clampf(side*.61f+x*.83f,-1,1):x;
  vec3 peak{p.rise*(1+.18f*heat),p.walk*side,p.roll*(.4f*side+.6f*random.r(-1,1))};
  peak*=k*(PI/180);
  velocity+=peak*(p.rate*2.71828f);
  bias+=peak*(weapon==Auto?.24f:.072f);
  bias.x=std::min(bias.x,.064f);
  bias.y=clampf(bias.y,-.024f,.024f);
  drive+=p.rate*1.52f*2.71828f*sqrtf(k);
  pulse=std::min(1.16f,pulse+.9f*sqrtf(k));
  heat=sat(heat+(weapon==Auto?.19f:.54f));
  idle=0;
}
void Response::contact(float weight) {
  if(weapon>Club)return;
  stop=weight*.045f;
  side=random.r(-1,1);
  velocity=vec3{-.94f,.7f*side,.62f*side}*weight;
  idle=0;
}
} // namespace HAL::gunplay
