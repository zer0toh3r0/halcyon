// Hidden, offline district integration test. Run through an isolated CheckCity.py workspace.
#include "halcyon/Edition.inc"
namespace HAL {
namespace WalkingQA {
static int errors=0;
static void check(bool ok, const char* text, int d=-1) {
  if(!ok){++errors;fprintf(stderr,"FAIL %d %s\n",d,text);}
}
static bool finite3(vec3 p) {return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
static constexpr float dt=1.f/60;
static void step(int n,bool drive=false) {
  for(int i=0;i<n;++i){
    if(i%20==0)plat::pump();
    game.in=Input();
    if(drive)game.in.down[K_UP]=true;
    gEnv.hour=22.3f;gEnv.rain=.65f;gEnv.wet=.94f;gEnv.fog=.30f;
    game.advance(dt,true);
    if(!(i%3))game.mix();
  }
}
static void freeRoam() {
  game.mode=Game::PLAY;
  game.in=Input();
  if(hero.veh>=0){
    auto &c=cars.v[hero.veh];c.driver=DR_NONE;c.in=VehCtl();c.in.hand=true;
    vec3 p=Player::freeNear(hero.p+vec3{0,0,3},1.3f);
    player.toFoot(p,0);
  }
  LC::restore(0,false);police.clear();speechBus::clear();
  player.ground=true;player.fadeT=0;player.sinceMode=1;
  hero.heat=0;hero.hp=1;hero.armor=1;gDash.search=false;missions.restT=0;
  optics.requested=false;hero.weapon=WP_FISTS;player.equipStreet();
}
static bool confirm(){
  Input in{};in.hit[K_OK]=true;
  return rapid.input(in,dt,0,0,0,false,{});
}
static void restrictions(){
  rapid.build();rapid.filter(CityTravel::DISTRICTS);rapid.active=true;
  const vec3 start=hero.p;
  hero.heat=1;check(!confirm(),"pursuit lock");hero.heat=0;
  LC::mission=2;check(!confirm(),"story lock");LC::mission=0;
  missions.cur=0;check(!confirm(),"job lock");missions.cur=-1;
  missions.race.gate.push_back(start);check(!confirm(),"race lock");missions.race.gate.pop_back();
  check(len(hero.p-start)<.01f&&!rapid.arrived,"blocked travel moved the player");
  rapid.active=false;
  fprintf(stderr,"GUARDS checks 4 errors %d\n",errors);
}
static bool warp(int d){
  freeRoam();
  rapid.build();rapid.filter(CityTravel::DISTRICTS);rapid.active=true;
  if(rapid.list.size()!=DS_COUNT){check(false,"wrong district count",d);return false;}
  rapid.pick=d;
  const auto q=rapid.all[rapid.list[d]];
  check(q.title==DS_NAME[d] && q.detail==cityUse[d] && q.col==hKey[d],"district metadata",d);
  if(!confirm()){
    fprintf(stderr,"BLOCKED %s %s\n",DS_NAME[d],localBlock()?localBlock():"no landing");
    check(false,"travel rejected",d);return false;
  }
  check(rapid.arrived&&!rapid.active&&rapid.banner==DS_NAME[d],"arrival banner",d);
  check(hero.mode==PM_FOOT && player.ground && hero.veh<0,"foot arrival",d);
  check(districtAt(hero.p)==d&&finite3(hero.p),"district arrival",d);
  check(Player::roomAt(hero.p)&&waterY(hero.p.x,hero.p.z)<=hero.p.y-.35f,"dry arrival with clearance",d);
  check(len(flat(hero.p-q.p))<=22.1f,"arrival distance",d);
  return true;
}
// Count travel styles by family, including substitute silhouettes, e.g. a
// two-wheeler in Rookery or a clean coupe in the Spire. Keep the raw histogram.
static bool signature(int d,int k){
  if(k>=VK_PEBBLE)return StreetFleet::of(k).odds[d]>0;
  auto any=[&](std::initializer_list<int> ks){return std::find(ks.begin(),ks.end(),k)!=ks.end();};
  switch(d){
    case DS_SPIRE_CORE:return any({VK_CAB,VK_SEDAN,VK_LIMO,VK_SPORT,VK_S2000,VK_NSX});
    case DS_LANTERN_ROW:return any({VK_CAB,VK_SPORT,VK_S2000,VK_NSX,VK_PRELUDE,VK_PRELUDE_R,VK_BUS,VK_VAN,VK_SPORTBIKE});
    case DS_LOWMARKET:return any({VK_COMPACT,VK_CIVIC,VK_VAN,VK_SCOOTER,VK_KEI,VK_BMX,VK_CAB});
    case DS_RUSTLINE:return any({VK_MUSCLE,VK_VAN,VK_SUV,VK_KEI,VK_TRUCK,VK_CHOPPER});
    case DS_STACKS:return any({VK_COMPACT,VK_CIVIC,VK_VAN,VK_SUV,VK_BUS});
    case DS_GLASSWORKS:return any({VK_VAN,VK_SEDAN,VK_COMPACT,VK_NSX,VK_S2000,VK_SPORT,VK_BMX});
    case DS_GREENHOLLOW:return any({VK_COMPACT,VK_CIVIC,VK_VAN,VK_KEI,VK_BMX,VK_SCOOTER});
    case DS_BLACKWATER:return any({VK_TRUCK,VK_SUV,VK_VAN,VK_KEI});
    case DS_CURRENT:return any({VK_VAN,VK_COMPACT,VK_CIVIC,VK_KEI,VK_SCOOTER,VK_BMX});
    case DS_SPAN:return any({VK_CAB,VK_BUS,VK_LIMO,VK_VAN,VK_TRUCK,VK_SEDAN});
    case DS_CINDERFIELDS:return any({VK_SUV,VK_MUSCLE,VK_TRUCK,VK_KEI,VK_VAN});
    case DS_DROWNED_QUARTER:return any({VK_SUV,VK_KEI,VK_VAN,VK_TRUCK,VK_SCOOTER,VK_BMX});
    case DS_OLD_TOWN:return any({VK_BROUGHAM,VK_CAB,VK_SEDAN});
    case DS_ROOKERY:return k==VK_KEI||k==VK_VAN||VEH[k].cls!=VC_CAR;
    default:return false;
  }
}
static void tour(int d) {
  if(!warp(d))return;
  const vec3 first=hero.p;
  step(15);
  int ids[NPC_N]={};vec3 starts[NPC_N]={};
  for(int i=0;i<NPC_N;i++){ids[i]=life.npc[i].id;starts[i]=life.npc[i].p;}
  step(105);
  int people=0,local=0,roles=0,moved=0,posts=0,farCount=0,bad=0;
  int cast[StreetCast::JobCount]={},kinds[VK_N]={};
  for(int i=0;i<NPC_N;i++){
    auto &n=life.npc[i];if(!n.on||n.puppet)continue;
    if(!finite3(n.p)||!finite3(n.v)||n.lk<0||n.look.streetRole>=StreetCast::JobCount){++bad;continue;}
    if(districtAt(n.p)!=d)continue;
    ++people;
    int role=n.look.streetRole;
    auto &row=StreetCast::pools[d];
    if(std::find(std::begin(row.pick),std::end(row.pick),role)!=std::end(row.pick)){
      ++local;
      if(!cast[role]++)++roles;
    }
    moved+=ids[i]==n.id && len(flat(starts[i]-n.p))>.55f;
    posts+=n.post>=0;
  }
  for(const auto &q:life.fig)if(q.link>=0&&q.link<(int)life.net.link.size()){
    const auto &lk=life.net.link[q.link];
    farCount+=districtAt(lk.p+lk.d*q.s)==d;
  }
  int carsHere=0,moving=0,fleet=0,bikes=0;
  for(const auto &a:traffic.ag)if(a.on&&a.drv==DR_CIVIL&&a.st==Traffic::T_DRIVE){
    if(!finite3(a.p)||!std::isfinite(a.v)||a.kind>=VK_N||a.plan[0]<0||a.plan[0]>=(int)gMap.lane.size()){++bad;continue;}
    if(districtAt(a.p)!=d)continue;
    ++carsHere;
    if(a.v>1){
      ++moving;++kinds[a.kind];
      bikes+=VEH[a.kind].cls!=VC_CAR;
      fleet+=signature(d,a.kind);
    }
  }
  float floorY=W.ground(hero.p.x,hero.p.z,hero.p.y+.35f).y;
  bool safe=hero.mode==PM_FOOT&&hero.hp>0&&districtAt(hero.p)==d&&finite3(hero.p)&&fabsf(floorY-hero.p.y)<.30f&&Player::roomAt(hero.p);
  check(safe,"standing after 2 seconds",d);check(!bad,"invalid actor / lane",d);
  auto light=nightLight(hero.p);
  check(finite3(light.lamp)&&finite3(light.sky)&&finite3(light.haze)&&light.depth>0,"invalid light",d);
  fprintf(stderr,"WARP %d safe %d %.2f %.2f %.2f drift %.2f people %d local %d roles %d posts %d walked %d far %d traffic %d moving %d fleet %d bikes %d fog %.3f invalid %d %s\n",
    d,safe,hero.p.x,hero.p.y,hero.p.z,len(hero.p-first),people,local,roles,posts,moved,farCount,carsHere,moving,fleet,bikes,light.depth,bad,DS_NAME[d]);
  fprintf(stderr,"FLEET %d",d);for(int k:kinds)fprintf(stderr," %d",k);fprintf(stderr,"\nROLES %d",d);
  for(int i=1;i<StreetCast::JobCount;i++)if(cast[i])fprintf(stderr," %d=%d",i,cast[i]);
  fprintf(stderr,"\n");fflush(stderr);
  if(d>=DS_OLD_TOWN){
    check(roles>=4,"fewer than four signature roles",d);
    check(posts>0,"no square activity",d);
    check(moved>0,"no pedestrian displacement",d);
    check(moving>0,"no moving traffic",d);
  }
}
static void marketPath(int d,float x,float lo,float hi){
  // Test streamed environment geometry independently of moving people/cars.
  int links=0,samples=0,blocked=0,roads=0,laneSamples=0,laneBlocked=0;
  const vec3 c{x,CURB,(lo+hi)*.5f};
  W.stream(c,{},true);
  for(auto &l:life.net.link)if(l.kind==WalkNet::PLAZA && districtAt(l.p+l.d*(l.len*.5f))==d)++links;
  auto clear=[&](vec3 p,float rad){
    vec3 delta{};
    float y=W.ground(p.x,p.z,.65f).y;
    if(fabsf(y-p.y)>.26f||y<waterY(p.x,p.z)+.30f)return false;
    vec3 q{p.x,y,p.z};
    return !W.collide(q,rad,.35f,1.64f,delta)||len(flat(q-p))<.035f;
  };
  for(float z=lo;z<=hi;z+=.75f){
    ++samples;
    if(!clear({x,CURB,z},.28f)){
      if(!blocked)fprintf(stderr,"WALK_OBSTRUCTION %d %.2f %.2f\n",d,x,z);
      ++blocked;
    }
  }
  for(auto &l:gMap.lane)if(!l.link&&l.p.size()>=2&&districtAt((l.p.front()+l.p.back())*.5f)==d){
    ++roads;
    for(size_t i=1;i<l.p.size();++i){
      vec3 a=l.p[i-1],b=l.p[i];
      for(float f=0;f<len(b-a);f+=2.f){
        vec3 p=a+norm(b-a)*f;
        if(len(flat(c-p))>95)continue;
        ++laneSamples;
        if(!clear(p,.84f)){
          if(laneBlocked<5)fprintf(stderr,"LANE_OBSTRUCTION %d %.2f %.2f %s\n",d,p.x,p.z,gMap.road[l.road].name);
          ++laneBlocked;
        }
      }
    }
  }
  fprintf(stderr,"PATH %d squareLinks %d walkSamples %d walkBlocked %d lanes %d laneSamples %d laneBlocked %d\n",d,links,samples,blocked,roads,laneSamples,laneBlocked);
  check(links>=2 && samples>0 && !blocked,"market through walk",d);
  check(roads>=2 && laneSamples>0 && !laneBlocked,"market lane clearance",d);
}
} // WalkingQA
} // HAL

int main(){
  using namespace HAL;
  using namespace HAL::WalkingQA;
  if(!getenv("HALCYON_NOIR_QA"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Halcyon walking test",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  fprintf(stderr,"READY Walking QA %d districts\n",DS_COUNT);fflush(stderr);
  freeRoam();
  player.toFoot(SAFE.p,0);player.ground=true;
  restrictions();
  check(gMap.halAudit(true),"graph connectivity");
  for(int d=0;d<DS_COUNT;++d)tour(d);
  marketPath(DS_ROOKERY,508,934,993);
  marketPath(DS_OLD_TOWN,-907,221,303);
  // Quay 87's carrier is west of the fill. Exercise the actual jet controller
  // with both airframes, including a return from over the Rookery.
  for(int berth:{0,1}){
    freeRoam();jetAway=berth;player.mode(PM_JET);player.ground=false;
    JetPilot test;test.lineUp();W.stream(hero.p,{},true);
    Input throttle{};throttle.down[K_UP]=true;
    for(int tick=0;tick<1500&&test.state!=JetPilot::FLY;tick++)test.tick(throttle);
    check(test.state==JetPilot::FLY,"flight launch");
    hero.p={704,126,970};hero.yaw=PI;test.speed=69;test.pitch=0;test.bank=0;
    test.resetView();W.stream(hero.p,{},true);
    Input air{};bool crossed=false;
    for(int tick=0;tick<800&&hero.p.x>330&&test.state==JetPilot::FLY;tick++){
      if(tick%120==0)W.stream(hero.p,{},true);
      test.tick(air);crossed|=districtAt(hero.p)==DS_ROOKERY;
    }
    check(crossed&&hero.p.x<335&&test.state==JetPilot::FLY,"Rookery overflight");
    air.hit[K_RESET]=true;test.tick(air);air.hit[K_RESET]=false;
    for(int tick=0;tick<9400&&test.state!=JetPilot::PARKED&&test.state!=JetPilot::RECOVER;tick++){
      if(tick%120==0)W.stream(hero.p,{},true);
      test.tick(air);
    }
    check(test.state==JetPilot::PARKED,"carrier return");
    fprintf(stderr,"FLIGHT %d crossed %d parked %d %.2f %.2f %.2f\n",berth,int(crossed),int(test.state==JetPilot::PARKED),hero.p.x,hero.p.y,hero.p.z);
    jetAway=-1;player.toFoot(SAFE.p,0);
  }
  fprintf(stderr,"WALKING COMPLETE errors %d\n",WalkingQA::errors);fflush(stderr);
  std::_Exit(WalkingQA::errors?2:0);
}
