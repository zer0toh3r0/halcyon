// Low-altitude autonomous freight and street inspection. The commuter
// shuttles fly higher. Each little craft works a road between two junctions,
// turns inside its own clearance envelope, and heads back on the other side.
// All animation is a function of snapshot time, including in photo mode.
namespace SkyLanes {
static int visible=0;              // submitted craft, after distance and view culling
static float closest=1.e6f;
struct Route {
  vec3 center,along,across;
  float reach,turn,pace,phase,y;
  int type,checked=-1;
};
static std::vector<Route> lines;
static unsigned mixSeed(unsigned n){
  n=(n^(n>>16))*0x7feb352du;
  n=(n^(n>>15))*0x846ca68bu;
  return n^(n>>16);
}
static void survey(){
  // Leave the bridge spans and ramps to the existing high-altitude traffic.
  // Stable seeds prevent a reload, teleport or change of view moving a route.
  lines.reserve(gMap.road.size());
  for(unsigned i=0;i<gMap.road.size();++i){
    const Road &road=gMap.road[i];
    if(road.p.size()!=2 || (road.kind!=RK_STREET && road.kind!=RK_AVENUE))continue;
    vec3 a=road.p.front(),b=road.p.back(),mid=(a+b)*.5f;
    float length=len(b-a);
    if(length<63 || length>243 || fabsf(b.y-a.y)>.15f)continue;
    const unsigned seed=mixSeed(i+71);
    const int ds=districtAt(mid);
    bool terminal=false;
    for(int k=0;k<H_STOP_N;k++){
      vec3 gate=flat(hStopPoint(k)-mid);
      if(fabsf(dot(gate,(b-a)/length))<length*.49f &&
         fabsf(dot(gate,cross((b-a)/length,{0,1,0})))<17){terminal=true;break;}
    }
    if(!terminal && seed%100u>=(length<91?47u:72u))continue;
    const bool works=ds==DS_RUSTLINE||ds==DS_BLACKWATER||ds==DS_CINDERFIELDS||ds==DS_ROOKERY;
    const bool market=ds==DS_LOWMARKET||ds==DS_OLD_TOWN||ds==DS_STACKS;
    const bool garden=ds==DS_GREENHOLLOW||ds==DS_CURRENT||ds==DS_DROWNED_QUARTER;
    const unsigned roll=(seed>>8)%10u;
    int type=roll<(works?8u:market?6u:2u)?0:garden?3:ds==DS_LANTERN_ROW?2:1;
    float speed=(type==0?7.2f:9.8f)+.22f*((seed>>20)%14);
    float reach=length*.5f-(road.hw<6?11.f:18.f);
    float flank=std::min(road.hw*.413f,3.54f);
    vec3 f=norm(flat(b-a));
    lines.push_back({mid,f,cross(f,{0,1,0}),reach,flank,std::min(speed/ reach,.40f),
      (seed>>16)*(TAU/65536.f),0,type});
  }
}
static float ceiling(const Route &lane) {
  // Check a corridor of overlapping capsules on the actual streamed solids.
  // The added half metre above and below covers body roll and suspension.
  // Once fixed, the working height is constant for the entire return trip.
  const float first=lane.type?6.48f:5.74f;
  bool clear[3]={true,true,true};
  for(float x=-lane.reach;x<=lane.reach+1.f;x+=2.f){
    vec3 p=lane.center+lane.along*x;
    W.near(p.x,p.z,lane.turn+1.65f,[&](int,const Solid &s){
      if(s.y0>12.f||std::max(s.ya,s.yb)<4.4f)return false;
      float u,v;
      if(!s.local(p.x,p.z,u,v,lane.turn+1.65f))return false;
      for(int h=0;h<3;h++){
        float y=first+2.10f*h+lane.center.y;
        if(s.y0<y+1.10f && std::max(s.ya,s.yb)>y-1.30f)clear[h]=false;
      }
      return !clear[0]&&!clear[1]&&!clear[2];
    });
    if(!clear[0]&&!clear[1]&&!clear[2])return 0;
  }
  for(int h=0;h<3;h++)if(clear[h])return first+2.10f*h;
  return 0;
}

// Prebuilt once per livery and detail tier. Only the gimbal, fan rotation,
// navigation lights and beam are evaluated per aircraft per frame.
static GpuMesh &part(int type,DroneModels::Detail level,DroneModels::Piece piece){
  static GpuMesh cache[4][3][DroneModels::COUNT];
  int variant=piece==DroneModels::HULL?type:int(type!=0);
  auto &g=cache[variant][level][piece];
  if(!g.n){
    Mesh part;MB m(&part);
    DroneModels::build(m,variant,level,piece);
    g.upload(part);
  }
  return g;
}

static void optics(const mat4 &basis,const Snap &s,int type,float clock,float distance,DroneModels::Detail level){
  const vec3 eye=xform(basis,DroneModels::eye(type));
  vec3 direction=norm(xdir(basis,{.42f+.18f*cosf(.87f*clock),-1.f,
    (type?.74f:.23f)*sinf(clock*1.48f)}));
  float alert=0;
  if(type)for(const auto &car:s.veh_){
    if(car.kind<0 || !(car.lights & (VL_FIRE|RescueRig::BEACON)))continue;
    vec3 target=car.p-eye;
    if(target.y>-1.f || len2(target)>16.f*16.f)continue;
    float weight=smooth(16.f,8.f,len(target));
    if(weight>0){
      direction=norm(lerpM(direction,norm(target),weight));
      alert=std::max(alert,weight);
    }
  }
  // The lens tilts within the recessed yoke. The beam originates just
  // outside the lens so its own glass never occludes the light.
  const mat4 pivot=mTrans(eye)*mQuat(qbasis(direction,xdir(basis,{0,0,1})));
  R.inst(&part(type,level,DroneModels::GIMBAL),pivot);
  const vec3 color=lerpM(type?vec3{.58f,.92f,1.f}:vec3{1,.81f,.46f},vec3{1,.54f,.19f},alert);
  float mask=smooth(47.f,25.f,distance);
  if(mask>.001f){
    float intensity=mask*((type?1.32f:.82f)+.57f*alert);
    R.light(eye+direction*.187f,color*intensity,16.f,direction,type?.961f:.919f).air=.62f;
  }
}
static void draw(MB &b,const Snap &s,const View &v){
  visible=0;closest=1.e6f;
  if(v.eye.y< -1.7f || v.eye.y>66 || gMap.road.empty() || W.cell.empty())return;
  if(lines.empty())survey();
  const vec3 dir=norm(v.at-v.eye),up{0,1,0};
  MB m=b;
  for(auto &lane:lines){
    const float reach=lane.reach;
    const vec3 offset=lane.center-v.eye;
    if(len2(offset)>(reach+134)*(reach+134))continue;
    // A continuous rounded racetrack. The sine eases the craft into its
    // service turnaround; the derivative gives the exact heading at low speed.
    float phase=lane.phase+s.t*lane.pace,along=sinf(phase),drive=cosf(phase);
    float side=tanhf(2.92f*drive);
    vec3 p=lane.center+lane.along*(reach*along)+lane.across*(side*lane.turn);
    if(len2(flat(p-v.eye))>121*121)continue;
    if(lane.checked!=W.version){
      lane.y=ceiling(lane);
      lane.checked=W.version;
    }
    if(!lane.y)continue;
    float t=s.t+lane.phase*5;
    float brake=smooth(.70f,.995f,fabsf(along));
    float glide=.062f*sinf(t*2.15f)+.104f*sinf(t*.97f);
    p.y+=lane.y+glide-.39f*brake;
    vec3 gap=p-v.eye;
    float d=len(gap);
    if(d>121 || d<1.28f || dot(gap,dir)< -3.f)continue;
    const vec3 velocity=lane.along*(reach*drive)-lane.across*(lane.turn*along*2.92f*(1-side*side));
    // The turn is always to port. Bank increases through the curved end,
    // with an independent nose-down pitch on the accelerating straight.
    float roll=-(.22f+.067f*sinf(t*.91f))*brake+.014f*sinf(1.7f*t);
    float pitch=.116f*along*drive*2-.059f*fabsf(drive)+.015f*sinf(2.5f*t);
    mat4 basis=mTrans(p)*mQuat(qbasis(velocity,up))*mQuat(qaxis({1,0,0},roll))*mQuat(qaxis({0,0,1},pitch));
    int type=lane.type;
    using namespace DroneModels;
    Detail level=d<21?STREET:d<53?BLOCK:DISTANT;
    R.inst(&part(type,level,HULL),basis);
    ++visible;closest=std::min(closest,d);
    m.X=basis;
    if(level!=DISTANT){
      for(float flank:{-1.f,1.f}){
        for(int k=0;k<(type?1:2);++k){
          const vec3 c=motor(type,flank,k);
          const float spin=(k?-flank:flank);
          // Mirror the blade pitch as well as reversing the motor.
          const float speed=spin*(t*(type?8.33f:9.19f)+.71f*drive+.33f*brake);
          R.inst(&part(type,level,spin>0?IMPELLER:REVERSE),basis*mTrans(c)*mYaw(speed));
          const float pulse=smooth(.74f,.99f,cosf(t*3.48f-k*.75f));
          m.st=S(flank<0?0xff3048:0x42ffbc,M_GLOW,.21f,.31f+.64f*pulse);
          m.ball(c+vec3{0,.008f,flank*(radius(type)+.006f)},{.034f,.013f,.009f},10,6);
        }
      }
    }
    optics(basis,s,type,t,d,level);
  }
}
}
