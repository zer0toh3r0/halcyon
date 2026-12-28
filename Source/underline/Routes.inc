// Included from Edition.inc in namespace HAL. Underline rents the legacy
// race session and two mission slots only while it has a running entry.
// The board owns the money, the saved build IDs and the result transaction.
#include "underline/Courses.inc"
namespace Raceway {
struct Session {
  int id=-1,level=0;
  bool cancel=false,armed=false;
  float held=0,unseated=0;
  vec3 home;
  float heading=0;
};
static Session run;
static float elapsed=0;
static bool active(){return run.id>=0;}
static void abortRace(){if(active())run.cancel=true;}
static void filter(Input &in){
  if(!active())return;
  auto off=[&](Key k){in.down[k]=in.hit[k]=in.rel[k]=false;};
  for(Key k:{K_FIRE,K_AIM,K_PHONE,K_SMS,K_BOARD,K_REPLAY,K_KICK,K_HEEL,K_SHOVE})off(k);
  if(hero.riding())off(K_ENTER);
  else{
    for(int k=K_1;k<=K_8;k++)off(Key(k));
  }
}
static void releaseEntry(int ix){
  auto &slot=missions.car[ix];
  if(auto *v=missions.veh(ix)){
    if(player.target==v->id)player.target=-1;
    cars.remove(v->id);
  }
  slot=Missions::Slot{};
}
static void clear(){
  releaseEntry(0);releaseEntry(1);
  missions.own=false;missions.pull=-1;missions.face=false;
  missions.race=Race();
  traffic.ease=1;
  gDash.clearJob();
  gDash.repairedCar=-1;
  gKeys=Keys();
  beacons.list.clear();
  run=Session{};
}
static void reset(){
  // During a load the world may already have been replaced. Never release
  // a new mission's slots in response to a stale abort.
  if(active()&&missions.cur<0&&!LC::mission&&!missions.race.gate.empty())clear();
  run=Session{};elapsed=0;
}
static void onStreet(vec3 p,float yaw){
  W.stream(p,{},true);
  player.toFoot(Player::freeNear(p,p.y+.54f),yaw);
  hero.look=yawDir(yaw);
  mcam.yaw=cam.yaw=yaw;
  mcam.init=false;
}
static int finish(int result){
  auto &race=missions.race;
  elapsed=race.t;
  vec3 exit=run.home;
  float yaw=run.heading;
  // Drop winners on a pavement beside the finish, not in the live lane.
  // An abort/loss returns to the departure point for a quick retry.
  if(result==1){
    const int j=race.last();
    vec3 last=race.g(j);
    vec3 path=norm(flat(last-race.g(j-1)));
    int lane=gMap.nearest(last,nullptr,path,false,40);
    if(lane>=0){
      const auto &road=gMap.road[gMap.lane[lane].road];
      vec3 z={-path.z,0,path.x};
      // A parked van or a lamp may occupy the first exit. Try both
      // sidewalks along the finish block before falling back to home.
      bool found=false;
      for(float offset:{0.f,-3.6f,3.6f,-7.2f,7.2f,-11.f}){
        for(float side:{1.f,-1.f}){
          vec3 trial=last+z*((road.hw+2.6f)*side)+path*offset;
          trial.y=CURB;
          if(!halLand(trial.x,trial.z)||waterY(trial.x,trial.z)>.2f||
             crossingClearance({trial.x,trial.z})<6.f||cars.nearest(trial,1.05f)>=0||
             !Player::roomAt(trial))continue;
          exit=trial;
          yaw=atan2f(-side*z.z,-side*z.x);
          found=true;break;
        }
        if(found)break;
      }
    }
  }
  bool okay=!hero.dead&&!hero.busted;
  if(hero.veh>=0){
    auto &c=cars.v[hero.veh];
    if(c.driver==DR_PLAYER){c.driver=DR_NONE;c.in=VehCtl();}
  }
  clear();
  if(okay)onStreet(exit,yaw);
  else if(hero.veh>=0)player.toFoot(hero.p,hero.yaw);
  return result;
}
// All entrants go through the normal vehicle pool, including tuned bikes.
// A registered Vanta carries its own ID/livery and isn't an ambient spawn.
static Vehicle *gridCar(int slot,int kind,unsigned paint,const Tune &t,vec3 p,float yaw){
  int i=cars.spawn(kind,onLand(p),yaw,VM_SIM,rgb(paint),true);
  if(i<0){
    // A dense block may have consumed the entire pool. Recycle a single
    // far traffic car just as the mission spawner does. Never steal the
    // player's/another job's car or release a parked garage exhibit.
    int victim=-1;float best=95.f;
    for(const auto &c:cars.v)if(c.on&&!c.mission&&c.driver==DR_CIVIL&&
        traffic.slot[c.id]==c.gen&&!c.stolen&&c.kind!=VK_VANTA&&c.id!=hero.veh&&c.id!=player.target){
      float d=len(c.p-p);
      if(d>best){best=d;victim=c.id;}
    }
    if(victim<0)return nullptr;
    traffic.release(victim);cars.remove(victim);
    i=cars.spawn(kind,onLand(p),yaw,VM_SIM,rgb(paint),true);
    if(i<0)return nullptr;
  }
  Vehicle &v=cars.v[i];
  v.tune=t;
  v.driver=slot?DR_RACER:DR_NONE;
  v.engine=v.s().cls!=VC_BICYCLE;
  v.in.hand=true;
  missions.car[slot]={i,v.gen};
  return &v;
}
static bool start(int id,int level,int kind,unsigned paint,const Tune &t,
                  int rival,unsigned col,const Tune &other){
  if(id<0||id>=N||kind<0||kind>=VK_N||active()||!missions.race.gate.empty()||
     missions.cur>=0||missions.talking()||LC::mission||LC::scene||LC::opening||
     hero.dead||hero.busted||hero.veh>=0||places.busy()||under::run.on())return false;
  const auto &e=event(id);
  bool solo=e.mode==TIME;
  if(!solo&&(rival<0||rival>=VK_N))return false;
  if(missions.veh(0)||missions.veh(1))return false;
  auto route=course(id);
  vec3 f=norm(flat(route[1]-route[0])),z{-f.z,0,f.x};
  float yaw=atan2f(f.z,f.x);
  // Cars share the outbound half of the carriageway wherever the kerb
  // allows. Stagger the stands so the rival is visible in the chase view
  // and a long bus can clear the other entrant at the start.
  int lane=gMap.nearest(route[0],nullptr,f,false,20);
  float road=lane<0?7.f:gMap.road[gMap.lane[lane].road].hw;
  float edge=std::min(3.35f,road-2.85f);
  vec3 one=z*(solo?2.15f:edge),two=z*(edge-3.18f)+f*1.35f;
  // A rematch can have parked vehicles along both kerbs. Reserve the
  // actual launch boxes, not an empty circle the full width of the road.
  // Project each nearby car onto the grid axes, allowing for body roll.
  vec3 grid=route[0];
  bool free=false;
  std::vector<int> clearTraffic;
  float maxLead=std::min(40.f,len(flat(route[1]-route[0]))-44.f);
  for(float advance:{0.f,8.f,-8.f,16.f,-16.f,24.f,32.f,40.f,4.f,-4.f,12.f,-12.f}){
    if(advance>0&&advance>maxLead)continue;
    vec3 anchor=route[0]+f*advance;
    if(crossingClearance({anchor.x,anchor.z})<14.f)continue;
    bool blocked=false;
    std::vector<int> trafficHere;
    for(const auto &c:cars.v)if(c.on&&len2(c.p-anchor)<28.f*28.f&&fabsf(c.p.y-anchor.y)<4.f){
      vec3 h=c.s().half;
      auto reach=[&](vec3 axis){
        return h.x*fabsf(dot(c.fwd(),axis))+h.z*fabsf(dot(c.right(),axis))+h.y*fabsf(dot(c.up(),axis));
      };
      float rx=reach(f)+2.25f,rz=reach(z)+.55f;
      auto overlaps=[&](vec3 offset,int k){
        vec3 d=c.p-anchor-offset;
        return fabsf(dot(d,f))<rx+VEH[k].half.x&&fabsf(dot(d,z))<rz+VEH[k].half.z;
      };
      if(!overlaps(one,kind)&&(solo||!overlaps(two,rival)))continue;
      if(c.driver!=DR_CIVIL||c.mission||c.stolen||c.id==hero.veh||c.id==player.target||
         c.kind==VK_VANTA||traffic.slot[c.id]!=c.gen){blocked=true;break;}
      trafficHere.push_back(c.id);
    }
    if(blocked||(free&&trafficHere.size()>=clearTraffic.size()))continue;
    grid=anchor;free=true;clearTraffic=std::move(trafficHere);
    if(clearTraffic.empty())break;
  }
  if(!free)return false;
  // Use the ordinary mission spawn policy only for a completely full
  // queue. Never clear a personal, service, parked or unique car.
  for(int id:clearTraffic){traffic.release(id);cars.remove(id);}
  vec3 home=hero.p;
  float heading=hero.yaw;
  W.stream(grid,{},true);
  Vehicle *me=gridCar(0,kind,paint,t,grid+one,yaw);
  Vehicle *them=solo?nullptr:gridCar(1,rival,col,other,grid+two,yaw);
  if(!me||(!solo&&!them)){
    if(me)releaseEntry(0);
    if(them)releaseEntry(1);
    W.stream(home,{},true);
    return false;
  }
  run=Session{};run.id=id;run.level=std::clamp(level,0,3);
  run.home=home;run.heading=heading;
  elapsed=0;
  gKeys=Keys();gDash.clearJob();gDash.repairedCar=-1;
  beacons.list.clear();
  missions.raceStart(std::move(route),e.mode==CIRCUIT?2:1,11.75f,false);
  missions.race.registeredGrid=true;
  if(!solo)missions.raceFoe(1,targetSpeed(id,level));
  missions.own=true;missions.pull=-1;
  // Match the native street race traffic budget. The reset will reserve
  // both starting lanes before it instantiates cars near the new grid.
  traffic.ease=.22f;
  traffic.last.x+=1e6f;
  player.toFoot(me->p,yaw);
  player.enter(me->id);
  hero.look=f;
  mcam.init=false;
  cam.yaw=mcam.yaw=yaw;
  return true;
}
static constexpr float GIVE_UP=1.4f;
static int step(float dt,bool held=false){
  if(!active())return 0;
  auto &q=missions.race;
  const Event &e=event(run.id);
  gKeys=Keys();
  gDash.clearJob();beacons.list.clear();
  if(q.gate.empty()){clear();return 3;}
  Vehicle *mine=missions.veh(0);
  if(hero.dead||hero.busted||!mine||mine->wrecked||q.home>0)return finish(2);
  if(!held)run.armed=true; // opening the board with X is never an abandon
  run.held=held&&run.armed?run.held+dt:0;
  if(run.cancel||run.held>=GIVE_UP)return finish(3);
  if(!missions.aboard(0)){
    // A rider may remount after a spill. Time continues, but walking
    // through the next gate cannot repair or finish on another vehicle.
    if(hero.veh>=0||(run.unseated+=dt)>18)return finish(2);
    // The opponent keeps driving while a rider gets back up. No
    // dismounted checkpoint, paid repair, or frozen AI during a spill.
    RaceSession rolling=missions.racing();
    rolling.cameraYaw=mcam.yaw;
    rolling.step(dt,e.name);
    if(q.home>0||(e.mode==TIME&&q.t>limit(run.id,run.level)))return finish(2);
    missions.own=false;
    missions.pull=mine->id;
    missions.goal(mine->p,"Get back on your ride",1.3f,false);
    gDash.timer=18-run.unseated;
    return 0;
  }
  run.unseated=0;missions.pull=-1;
  // In a car mcam follows the driver's view, while cam may still face
  // the start. Give stock out-of-sight recovery the actual bearing.
  RaceSession session=missions.racing();
  session.cameraYaw=mcam.yaw;
  bool done=session.step(dt,e.name)!=0;
  elapsed=q.t;
  const float cap=limit(run.id,run.level);
  if(e.mode==TIME && elapsed>cap)return finish(2);
  if(done)return finish(q.place==1?1:2);
  if(q.home>0)return finish(2);
  if(q.count>0)gDash.task=fmt("%s    /    %d m",e.name,int(distance(run.id)+.5f));
  else if(e.mode==TIME){
    gDash.countName="GATES";gDash.count=q.at-1;gDash.countMax=q.last();
    gDash.timer=std::max(0.f,cap-elapsed);
  }else if(q.laps>1)gDash.task=fmt("%s    /    Lap %d of %d",e.name,(q.at-1)/int(q.gate.size())+1,q.laps);
  if(q.count>0||!gDash.goalOn){gDash.goalOn=true;gDash.goal=q.g(q.at);}
  return 0;
}
}
static bool gridReserve(vec3 p,float radius){
  const auto &q=missions.race;
  if(!q.registeredGrid||q.gate.size()<2||q.count<=0)return false;
  vec3 axis=norm(flat(q.g(1)-q.g(0))),delta=p-q.g(0);
  float s=dot(axis,delta);
  return fabsf(delta.y)<4&&s>-52-radius&&s<96+radius&&fabsf(dot(cross(axis,vec3{0,1,0}),delta))<6.2f;
}
#include "underline/Guidance.inc"
