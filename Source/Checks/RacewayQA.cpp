// Offscreen only. CheckRaceway.py supplies throwaway APPDATA directories.
#include "halcyon/Edition.inc"
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  using namespace HAL::Raceway;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("racing.qa","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Race inspection",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int width=2560,height=1080;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  LC::restore(0,false);police.clear();speechBus::clear();
  optics.requested=false;
  constexpr float dt=1.f/60;
  int shot=0,errors=0,tick=0;
  View view{};
  auto check=[&](bool ok,const char* what){
    fprintf(stderr,"%s %s\n",ok?"PASS":"FAIL",what);if(!ok)++errors;fflush(stderr);
  };
  auto advance=[&](int count,int key=-1){
    for(int n=0;n<count;n++){
      game.in=Input();
      if(key>=0){game.in.down[key]=true;game.in.hit[key]=!n;}
      if(!(tick++%16))plat::pump();
      view=game.advance(dt,true);
      gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.55f;gEnv.fog=.28f;
    }
  };
  auto shotAt=[&](const char *name,View v,int w=1920){
    v.focus=len(v.at-v.eye);v.shot=4320+shot++;
    for(int i=0;i<6;i++)game.draw(v,dt,dest.fb,w,height,1);
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);
    glReadPixels(0,0,w,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    if(glGetError()!=GL_NO_ERROR)std::_Exit(85);
    FILE* fp=fopen((std::string(name)+".rgba").c_str(),"wb");
    if(!fp||fwrite(photo.data(),1,w*height*4,fp)!=size_t(w*height*4))std::_Exit(88);
    fclose(fp);fprintf(stderr,"SHOT %s %dx1080\n",name,w);fflush(stderr);
  };
  vec3 startAt=hDoorstep;
  W.stream(startAt,{},true);
  player.toFoot(startAt,0);
  hero.hp=1;hero.heat=0;hero.weapon=WP_FISTS;
  mcam.yaw=cam.yaw=0;mcam.init=false;
#include "Checks/RacePace.inc"
  advance(60);
  Tune me{};me.lamps=1;me.livery=4;me.finish=1;me.glow=1;me.wide=1;me.kit=1;me.accent=0x5ef9df;
  Tune other=me;other.accent=0xf75b49;other.wing=2;other.tyres=2;
  auto launch=[&](int id,int a,int b){
    return Raceway::start(id,1,a,0x437ed6,me,b,0xe64232,other);
  };
  bool entered=launch(1,VK_CIVIC,VK_PRELUDE_R);
  check(entered,"Head-to-head start");
  if(!entered)std::_Exit(1);
  // Traffic prewarms a whole queue when it detects the grid teleport.
  // Check real agents after reset, and both extents of the exclusion zone.
  auto &grid=missions.race;
  vec3 startLine=grid.g(0),forward=norm(flat(grid.g(1)-startLine));
  check(gridReserve(startLine+forward*40.f,2.f)&&!gridReserve(startLine+forward*115.f,2.f)
    &&!gridReserve(startLine+vec3{0,1,0}*9.f,2.f),"Launch lanes reserved only on grid deck");
  advance(1);
  bool reserved=true;
  for(auto &car:cars.v)if(car.on&&car.mode==VM_RAIL&&gridReserve(car.p,0))reserved=false;
  check(reserved,"Fresh traffic queues clear of both racers");
  advance(143);
  check(active() && missions.veh(0) && missions.veh(1) && missions.veh(0)->tune.accent==me.accent &&
      missions.veh(1)->tune.accent==other.accent,"Both tuned vehicles persist on the starting grid");
  if(!active()||!missions.veh(0))std::_Exit(1);
  shotAt("Countdown",view);
  advance(92);
  auto &q=missions.race;
  check(!missions.own && q.count<=0 && q.t>0,"Control returns after the lights");
  check(!gridReserve(startLine,2.f),"Launch lanes reopen at green");
  advance(144,K_UP);
  if(!active()||!missions.veh(0))std::_Exit(1);
  check(len(hero.v)>2,"Real driving input accelerates the car");
  shotAt("Straight",view);
  // Apply the same lethal impact work and damaged axle to a signed entry,
  // regular traffic, and a street car after returning from the event.
  constexpr unsigned wheelBit=1u<<VP_WHEEL_FL, panelBit=1u<<VP_BUMP_F;
  auto hardHit=[&](Vehicle& v){
    Shell s{};s.set(v);
    s.work=1800;s.at=v.at({2,1,0});s.away=v.fwd()*-1.f;
    v.broken|=wheelBit|panelBit;v.loose|=wheelBit;v.toe[0]=.23f;
    suffer(s,DR_PLAYER,nullptr);
  };
  auto stockDamage=[&](const Vehicle& v){
    return v.health==0&&(v.broken&wheelBit)&&v.toe[0]>.2f&&v.fatalBy==DR_PLAYER;
  };
  {
    auto &v=*missions.veh(0);
    check(raceChassis(v)&&missions.veh(1)&&raceChassis(*missions.veh(1)),"Both registered race cars protected");
    Vehicle trafficCar=v;trafficCar.mission=false;
    hardHit(trafficCar);
    check(stockDamage(trafficCar),"Traffic still takes lethal damage during a race");
    q.registeredGrid=false;
    check(raceChassis(v),"Street and story event driver recognised");
    q.registeredGrid=true;
    q.over=true;
    Vehicle before=v;
    hardHit(v);
    check(stockDamage(v),"Protection stops on the finish tick");
    v=before;q.over=false;
    hardHit(v);
    check(v.health>=.53f&&!(v.broken&wheelBit)&&!(v.loose&wheelBit)&&v.toe[0]==0&&v.fireT==0&&
          v.fatalBy==DR_NONE&&(v.broken&panelBit),"Heavy hit preserves drive and steering but leaves missing bumper");
    float hp=hero.hp;
    gEvents.push(EV_CRASH,v.at({2,1,0}),38,v.id,DR_PLAYER);
    gEvents.flip();player.events();
    check(hero.veh==v.id&&hero.mode==PM_CAR&&hero.hp>=hp-.026f,"Harness holds through a frontal crash");
    v.v=v.w={};
    for(float& spin:v.wv)spin=0;
    advance(48,K_UP);
    check(active()&&v.engine&&!v.wrecked&&len(hero.v)>1&&v.health>=.53f,"Can accelerate away before reaching any repair gate");
  }
  // Place the car on a real corner approach to inspect the gate glyph.
  int idx=1;
  while(idx<q.last()&&fabsf(readGate(q,hero.p,yawDir(hero.yaw)).turn)<.35f)q.at=++idx;
  vec3 approach=norm(flat(q.g(idx)-q.g(idx-1)));
  vec3 p=q.g(idx)-approach*42.f+cross(approach,{0,1,0})*2.15f;
  W.stream(p,{},true);
  auto &c=*missions.veh(0);
  c.p=onLand(p);c.v=c.w={};c.q=qbasis(approach,{0,1,0});
  hero.p=c.p;mcam.init=false;
  mcam.yaw=cam.yaw=hero.yaw=atan2f(approach.z,approach.x);
  advance(8);
  shotAt("Corner",view);
  View hood=view;
  hood.eye=c.p+vec3{0,1.35f,0}+approach*1.72f;
  hood.at=hood.eye+approach*35.f;hood.fov=1.1f;
  shotAt("HoodWide",hood,2560);
  View reverse=view;
  reverse.at=view.eye+cross(approach,{0,1,0})*9.f-approach*28.f;
  shotAt("Behind",reverse);
  int result=0;
  auto pass=[&](){
    vec3 gate=q.g(q.at);
    auto *v=missions.veh(0);
    if(!v)return -1;
    v->p=gate;v->health=.34f;hero.p=gate;
    return Raceway::step(DT);
  };
  result=pass();
  check(!result&&q.at==idx+1&&c.health==1&&gDash.repairedCar==c.id&&
        len(gDash.goal-q.g(q.at))<.01f,"Repair and immediate next target after crossing");
  for(int n=0;n<64&&active();n++)result=pass();
  check(result==1&&!active()&&!inView()&&hero.veh<0&&q.gate.empty(),"Clean first-place handoff");
  if(launch(3,VK_PRELUDE_R,VK_CIRRUS)){
    q.count=0;int last=q.last();
    for(int i=1;i<=last&&active();i++){
      result=pass();
      if(i==last/2)check(!result&&q.at==i+1&&len(q.g(q.at)-q.g(1))<.01f,"Circuit lap wrap");
    }
    check(result==1&&!active(),"Circuit finish");
  }else check(false,"Circuit start");
  if(launch(0,VK_CIVIC,VK_CIVIC)){
    q.count=0;q.t=limit(0,1)+.1f;
    check(Raceway::step(DT)==2&&!active(),"Missed time trial");
  }else check(false,"Time attack start");
  if(launch(5,VK_VANTA,VK_VANTA)){
    check(missions.veh(0)&&missions.veh(1)&&missions.veh(0)!=missions.veh(1)&&
          cars.spawn(VK_VANTA,hero.p,0)<0,"Distinct registered Vantas still suppress the ambient spawn");
    missions.veh(0)->wrecked=true;
    check(Raceway::step(DT)==2&&!active(),"A wreck cannot claim service");
  }else check(false,"Two registered Vantas");
  if(launch(16,VK_SPORTBIKE,VK_SKIP)){
    Input riding{};
    for(Key k:{K_KICK,K_HEEL,K_SHOVE,K_FIRE})riding.hit[k]=riding.down[k]=true;
    Raceway::filter(riding);
    check(!riding.hit[K_FIRE]&&!riding.down[K_KICK]&&!riding.down[K_HEEL]&&!riding.down[K_SHOVE],"No racing combat on two wheels");
    q.count=0;
    auto *bike=missions.veh(0);
    bike->driver=DR_NONE;bike->health=.44f;
    player.toFoot(q.g(1),0);
    auto &driver=q.foe.front().d;
    int tickBefore=driver.tick;
    Raceway::step(DT);
    check(active()&&q.at==1&&bike->health<.5f&&q.t>0&&driver.tick>tickBefore,"Dismounted rider cannot score or freeze opponent");
    player.toFoot(bike->p,bike->yaw());player.enter(bike->id);Raceway::step(DT);
    check(active()&&run.unseated==0,"A rider can remount");
    for(int n=0;n<240&&active();n++)result=Raceway::step(DT,true);
    check(result==3&&!active()&&missions.race.gate.empty(),"Withdraw by holding E or X");
  }else check(false,"Bike launch");
  // A full kerb used to fail rematches even with the whole outbound
  // carriageway open. Ensure neither the signed cars nor parked cars
  // get silently removed when the same grid is immediately reused.
  auto route=course(16);
  vec3 fwd=norm(flat(route[1]-route[0])),side={-fwd.z,0,fwd.x};
  std::vector<std::pair<int,unsigned>> parked;
  for(float d=-16;d<=40;d+=8){
    vec3 at=route[0]+fwd*d-side*5.7f;
    if(cars.nearest(at,3.f)>=0)continue;
    int slot=cars.spawn(VK_CIVIC,at,atan2f(fwd.z,fwd.x),VM_PARKED);
    if(slot>=0)parked.emplace_back(slot,cars.v[slot].gen);
  }
  bool clear=launch(16,VK_OBERON,VK_VANTA);
  check(clear,"Full kerb rematch for the staked Vanta");
  if(clear){abortRace();Raceway::step(DT);}
  bool shared=launch(16,VK_VANTA,VK_VANTA);
  check(shared&&missions.veh(0)&&missions.veh(1)&&missions.veh(0)!=missions.veh(1)&&
       cars.spawn(VK_VANTA,hero.p,0)<0,"Registered Vanta rematch without an ambient duplicate");
  if(shared){abortRace();Raceway::step(DT);}
  bool intact=!parked.empty();
  for(auto p:parked)intact&=cars.v[p.first].on&&cars.v[p.first].gen==p.second;
  check(intact,"Parked kerbside vehicles preserved");
  check(!active()&&missions.cur<0&&!LC::mission&&hero.veh<0,"Mission state and on-foot return");
  check(traffic.ease==1.f,"Normal traffic after race handoff");
  if(!parked.empty()){
    auto &street=cars.v[parked.front().first];
    player.toFoot(street.p,street.yaw());player.enter(street.id);
    hardHit(street);
    check(stockDamage(street)&&!raceChassis(street),"Lethal running gear damage restored in free roam");
    gEvents.push(EV_CRASH,street.at({2,1,0}),38,street.id,DR_PLAYER);
    gEvents.flip();player.events();
    check(hero.veh<0&&hero.mode!=PM_CAR,"Free roam still ejects on a severe frontal crash");
  }
  fprintf(stderr,"Race QA %d shots %d failures\n",shot,errors);fflush(stderr);
  std::_Exit(errors>0?1:0);
}
