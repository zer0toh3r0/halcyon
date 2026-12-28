// Hidden, isolated simulation exercises. Uses real sight, collision, car and
// weapon code. Fixed targets remain alive during the dispatch stress tests.
#include "halcyon/Edition.inc"
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("nightwatch.qa","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Nightwatch simulation",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  LC::restore(0,false);police.clear();speechBus::clear();
  int ok=0,bad=0;
  auto test=[&](bool result,const char *label){
    (result?ok:bad)++;
    fprintf(stderr,"%s %s\n",result?"PASS":"FAIL",label);fflush(stderr);
  };
  auto reset=[&](vec3 at){
    police.clear();
    for(int i=0;i<LAW_N;i++)if(police.a[i].on)police.drop(i);
    for(auto &c:cars.v)if(c.on)cars.remove(c.id);
    police=Police{};police.init();police.grip=999;
    W.stream(at,{},true);player.toFoot(at,0);
    hero.hp=1;hero.armor=1;hero.heat=0;hero.look={1,0,0};hero.dead=hero.busted=false;
    gEvents.now.clear();gEvents.last.clear();life.calls.clear();gDash.blips.clear();
    player.sinceMode=1;player.ground=true;player.fadeT=0;
    hero.weapon=WP_FISTS;optics.requested=false;player.equipStreet();streets.init();
  };
  auto run=[&](float seconds,bool sight=true,bool vehicles=false){
    for(int frame=0;frame<int(seconds/DT+.5f);++frame){
      if(frame%32==0)plat::pump();
      gTime+=DT;gEvents.flip();gDash.blips.clear();
      if(sight&&hero.heat>0)police.spotted();
      hero.hp=1;hero.armor=1;hero.dead=hero.busted=false;
      police.step(DT);
      if(vehicles)cars.step(DT);
    }
  };
  auto counts=[&](int level){
    int guards=0,local=0,cruisers=0,tactical=0,blocks=0,eyes=0,machines=0,team=0,elite=0;
    for(auto &n:police.a)if(n.on&&!n.out&&n.role==AR_COP){++local;guards+=n.precinct>=0;}
    for(auto &q:police.u)if(q.on&&q.law&&q.foe<0&&q.task!=Squad::LEAVE){
      if(q.task==Squad::BLOCK)++blocks;
      else if(cars.v[q.car].kind==VK_POLICE)++cruisers;
      else ++tactical;
    }
    for(auto &m:police.watcher)eyes+=m.on&&!m.dead;
    for(auto &m:police.warden)machines+=m.on&&m.angry;
    for(int i=0;i<12;++i)if(police.team[i].on)(i>=8?elite:team)++;
    fprintf(stderr,"Tier %d posts %d beat %d cars %d blocks %d Watchers %d transports %d Wardens %d air %d tactical %d (%d landed) elite %d (%d landed)\n",
       level,guards,local,cruisers,blocks,eyes,tactical,machines,police.heli.on,team,police.landed,elite,police.glassLanded);
    return police.tier==level && local>=1 && (level>=2?cruisers>=1:!cruisers) &&
      (level>=3?eyes==2:eyes==0&&!blocks) &&
      (level>=4?tactical>=1&&machines>=2&&police.landed==8:!machines&&!tactical&&!team&&!police.heli.on) &&
      (level>=5?elite==4&&police.glassLanded==4:!elite);
  };
  int posts=0,stationPatrols=0,dropColumns=0;
  for(int j=0;j<14;j++){
    const auto site=HCPD::station(j);reset(site.bay);
    run(.08f);
    int cops=0,local=0,machine=0;
    for(auto &n:police.a)if(n.on&&!n.out){cops+=n.precinct==j;local+=n.precinct==14+j;}
    for(auto &n:police.warden)machine+=n.on&&!n.angry&&n.post==j;
    posts+=cops==2&&machine==1&&hero.heat==0;
    stationPatrols+=local==2&&police.hq==j;
    police.last=hero.p;hero.heat=4;
    if(police.launch(false)&&openDrop(police.heli.beam,police.heli.dir))++dropColumns;
    fprintf(stderr,"Post %d pair %d patrol %d mech %d air %d\n",j,cops,local,machine,police.heli.on);fflush(stderr);
  }
  test(posts==14,"Fourteen corner pairs with non-hostile Warden");
  test(stationPatrols==14,"Fourteen precinct pair patrols and nearest dispatch source");
  test(dropColumns>=10,"Multiple clear approaches passing roof and rope clearance");
  vec3 start=HCPD::station(0).bay;
  reset(start);
  run(.5f);
  test(counts(0),"Zero stars, guards only");
  police.crime(.5f,1,hero.p,true);
  run(.7f);test(counts(1),"One star, local officers only");
  hero.heat=2;run(3.f);test(counts(2),"Two stars, pursuit cars");
  hero.heat=3;run(4.f);test(counts(3),"Three stars, surveillance support");
  test(police.watcher[0].angry||police.watcher[1].angry,"Watcher has a clear acquisition");
  hero.heat=4;run(16.f);
  test(counts(4),"Four stars, ground transport plus eight tactical drops");
  test(police.tacticalSent&&police.landed==8&&!police.eliteSent&&!police.heli.on,"One insertion then withdrawal");
  hero.heat=5;run(14.f);
  test(counts(5),"Five stars, four Black Glass via second sortie");
  test(police.tacticalSent&&police.eliteSent&&!police.heli.on,"Both bounded flights completed");
  {
    static Snap a{},b{},out{};
    police.write(a);run(.25f);police.write(b);mixSnap(out,a,b,.5f);
    test(out.law.team[8].id==30008&&out.law.warden[3].on&&out.law.watcher[0].on,"Replay carries team and machine state");
  }
  int kills=0;
  for(int i=8;i<12;i++){
    auto &n=police.team[i];
    if(!n.on)continue;
    police.strike(8+i,n.p+vec3{0,1.56f,0},{1,0,0},2,DR_PLAYER);
    kills+=n.out;
  }
  run(2.f);
  test(kills==4&&police.noGlass&&!police.heli.on&&police.glassLanded==4,"Elite team is finite and killable");
  police.bribe();run(.05f);test(police.tier==4&&!police.team[8].on,"Bribe retires elite team");
  police.bribe();run(.05f);
  test(police.tier==3&&!police.warden[3].on&&!police.team[0].on,"Bribe retires tactical line and active Wardens");
  police.bribe();run(.05f);
  test(police.tier==2&&!police.watcher[0].on&&!police.watcher[1].on,"Bribe retires drones");
  police.bribe();run(.05f);test(counts(1),"No pursuit unit remains at one star");
  police.clear();run(.05f);test(hero.heat==0&&!gDash.search,"Clear restores ordinary world");
  reset(start);hero.heat=5;run(14.f);
  test(police.landed==8&&police.glassLanded==4,"Direct five-star escalation combines both teams without duplicate aircraft");
  run(8.f);test(!police.heli.on&&police.landed==8&&police.glassLanded==4,"No infinite air waves");
  // A shot at exactly 4.0 heat adds a fifth star and a second sortie.
  // Leave room inside the same four-star tier for the damage report.
  reset(start);hero.heat=3.35f;run(3.1f);
  test(police.heli.on&&police.heli.stage==Chopper::APPROACH&&police.landed==0,"Telegraphed approach");
  police.strike(7,police.heli.p,{1,0,0},8,DR_PLAYER);run(8.f);
  test(!police.heli.on&&police.landed==0&&police.tacticalSent,"Disabled airframe aborts before the ropes");
  reset(start);run(.1f);
  int guard=-1;
  for(int i=0;i<3;i++)if(police.warden[i].on&&police.warden[i].post==0)guard=i;
  if(guard>=0){
    auto &m=police.warden[guard];vec3 hit=m.p+vec3{0,2.1f,0};
    float t=16;
    int victim=police.trace(hit+m.dir*4,-m.dir,t);
    test(victim==guard&&t<4,"Warden ballistic volume");
    police.strike(guard,hit,-m.dir,.3f,DR_PLAYER);
    float normal=1-m.hp;
    run(.08f);
    test(m.angry&&hero.heat>0&&hero.stars()<4,"Self defence without global tactical escalation");
    float health=m.hp;police.strike(guard,hit,m.dir,.3f,DR_PLAYER);
    test(health-m.hp>normal*1.6f,"Rear assembly weak point");
    police.strike(guard,hit,m.dir,8,DR_PLAYER);
    test(m.dead&&!m.angry&&m.hp==0,"Persistent wreck after destruction");
  }else test(false,"Corner Warden present for ballistic test");
  reset(start);hero.heat=3;run(3.4f);
  if(police.watcher[0].on){
    auto &m=police.watcher[0];vec3 o=m.p+vec3{0,3,0};
    int n,c,unit;
    hero.weapon=WP_PISTOL;
    bool picked=player.pick(o,{0,-1,0},10,.99f,n,c,&unit);
    test(picked&&unit==5&&n<0&&c<0,"Aim assist identifies Watcher without borrowing NPC or vehicle slots");
    player.bullet(o,{0,-1,0},10,2,DR_PLAYER,-1);
    test(m.dead,"Watchers can be destroyed with a real bullet");
  }else test(false,"Watcher ballistic target");
  reset(start);
  bool roadblock=false;
  for(int j=0;j<14&&!roadblock;++j){
    vec3 hub=HCPD::station(j).bay;reset(hub);
    hero.mode=PM_CAR;hero.veh=cars.spawn(VK_CIVIC,hub,0,VM_SIM);
    cars.v[hero.veh].driver=DR_PLAYER;hero.heat=3;
    police.spotted();police.watch(DT);police.incident(DT);
    for(auto f:{vec3{1,0,0},vec3{-1,0,0}}){
      if(roadblock)break;
      hero.v=f*18;hero.look=-f;police.spotted();
      for(float dist:{115.f,184.f,260.f}){
        police.barricade(dist);
        for(auto &s:police.strip)if(s.half>0){
          roadblock=len(s.p-hub)>66.f&&dot(s.p-hub,f)>50;
          break;
        }
        if(roadblock)break;
      }
    }
  }
  test(roadblock,"Graph roadblock and strip ahead with earlier detour");
  police.bribe();run(.05f);bool clear=true;
  for(auto &s:police.strip)clear&=s.half==0;
  test(clear,"Strips removed below three stars");
  reset(start);hero.heat=5;run(5.f);
  LC::mission=2;police.cap=0;hero.heat=0;run(.2f);
  test(!police.heli.on&&!police.watcher[0].on&&!police.warden[3].on&&!police.team[0].on,"Story suspension retires tactical units");
  LC::mission=0;police.cap=5;reset(start);
  police.cap=2;police.crime(5,5,hero.p,true);run(4.f);
  test(hero.stars()==2&&police.tier==2&&!police.heli.on&&!police.watcher[0].on,"Mission cap remains authoritative");
  reset(start);
  for(int stars=1;stars<=5;stars++){
    hero.heat=float(stars);police.shown=hero.heat;police.spotted();
    hero.p=start+vec3{370,0,0};
    for(int i=0;i<1500&&hero.heat>0;++i)police.watch(DT);
    test(hero.heat<=0&&!gDash.search,"Search circle still permits escape");
    hero.p=start;
  }
  reset(start);run(.12f);
  Tune me{};
  bool race=Raceway::start(1,1,VK_CIVIC,0x437ed6,me,VK_PRELUDE_R,0xe64232,me);
  test(race,"Real Underline entry");
  if(race){
    police.crime(5,5,hero.p,true);
    gEvents.push(EV_SHOT,hero.p,1,-1,DR_PLAYER);
    run(.33f);
    test(police.tier==0&&hero.heat==0&&!police.heli.on&&!police.warden[0].on&&raceChassis(*missions.veh(0)),
         "Registered race suppresses crime, police and machine contacts with harness intact");
    Raceway::abortRace();Raceway::step(DT);police.crime(.5f,1,hero.p,true);
    test(!Raceway::active()&&hero.stars()==1,"Policing resumes after race withdrawal");
  }
  // Verify a live transport closes on the target using acceleration,
  // steering and normal deck physics rather than simply being registered.
  reset(start);hero.heat=2;run(2.f);
  int driver=-1;float span=1e9f;
  for(const auto &q:police.u)if(q.on&&q.law&&q.task==Squad::CHASE){
    float d=len(cars.v[q.car].p-start);
    if(d<span){span=d;driver=q.car;}
  }
  run(2.6f,true,true);
  test(driver>=0&&cars.v[driver].on&&len(cars.v[driver].p-start)<span-2,"Cruiser physically pursues along streamed road");
  reset(start);hero.heat=5;run(20.f,true,true);
  bool safe=true;
  int heavy=0;
  for(const auto &m:police.u)if(m.on&&m.law&&m.foe<0&&cars.v[m.car].kind!=VK_POLICE){
    heavy++;safe&=police.secureTransport(cars.v[m.car]);
  }
  fprintf(stderr,"Stress check %d dropped, %d elite, %d secured transports\n",police.landed,police.glassLanded,heavy);
  test(heavy>=1&&safe&&police.landed==8&&police.glassLanded==4,"Combined five-star stress with vehicle physics and secured transports");
  // Timed, unarmored exposure. No aim, cover, movement or healing from
  // the harness here. The test stops at the first natural takedown.
  for(int stars:{3,4,5}){
    reset(start);hero.heat=float(stars);hero.armor=0;police.grip=1;
    float elapsed=0,first=-1,spike=0;
    for(int tick=0;tick<3600&&!hero.dead&&!hero.busted;++tick){
      if(tick%48==0)plat::pump();
      gTime+=DT;gEvents.flip();gDash.blips.clear();elapsed+=DT;
      float hp=hero.hp;
      police.step(DT);cars.step(DT);
      if(first<0&&hero.hp<hp)first=elapsed;
      spike=std::max(spike,hp-hero.hp);
    }
    fprintf(stderr,"Exposure %d first hit %.2f sec stopped %.2f sec peak damage %.3f HP %.3f\n",
      stars,first,elapsed,spike,hero.hp);
    test(first>=0&&elapsed>=6.f&&spike<=.35f,"Unarmored exposure is survivable through first warning");
  }
  // Start a cruiser one car length behind a live car at speed in the
  // same city. Observe the warning, flank, contact phase, and release.
  reset(start);
  {
    float begin=0;
    int lane=gMap.nearest(start,&begin,{1,0,0},false,30);
    vec3 f,p=gMap.at(lane,begin,&f);
    vec3 side{-f.z,0,f.x};
    float yaw=atan2f(f.z,f.x);
    int own=cars.spawn(VK_CIVIC,onLand(p),yaw,VM_SIM);
    player.enter(own);
    auto &v=cars.v[own];hero.heat=2;
    int index=police.unit(VK_POLICE,onLand(p-f*7.7f-side*1.3f),yaw,2,Squad::CHASE);
    auto &cruiser=cars.v[police.u[index].car];
    for(auto car:{&v,&cruiser}){
      car->v=car->fwd()*14.5f;
      for(float &w:car->wv)w=14.5f/car->s().wheelR;
    }
    bool warning=false,flank=false,contact=false,released=false;
    float nearest=100;
    police.spawnT=100;police.shown=2;police.tier=2;
    for(int frame=0;frame<460;++frame){
      gTime+=DT;gEvents.flip();gDash.blips.clear();hero.v=v.v;hero.p=v.p;
      hero.look=v.fwd();police.spotted();
      v.in=VehCtl{};v.in.thr=sat(14.5f-v.speed());
      v.in.steer=Pilot::wheel(v,dot(flat(p-v.p),side)*.02f);
      police.step(DT);cars.step(DT);
      auto &q=police.u[index];
      warning|=q.pitT>8;
      flank|=q.pilot.way==Pilot::BESIDE;
      contact|=q.pilot.way==Pilot::RAM;
      released|=contact&&q.pilot.way==Pilot::BEHIND;
      nearest=std::min(nearest,len(v.p-cruiser.p));
    }
    fprintf(stderr,"PIT prewarning %d flank %d contact mode %d release %d closest %.2fm final integrity %.3f\n",
      warning,flank,contact,released,nearest,v.health);
    test(warning&&flank&&contact&&released&&v.health>.25f&&!v.wrecked,"Cruiser telegraphs rear-quarter contact and releases");
  }
  // Force a moving suspect down the main avenues, facing forward.
  int posted=0;
  for(int j=0;j<14;j++){
    const auto at=HCPD::station(j).bay;reset(at);
    hero.mode=PM_CAR;hero.veh=cars.spawn(VK_CIVIC,at,0,VM_SIM);
    cars.v[hero.veh].driver=DR_PLAYER;hero.heat=3;
    police.spotted();police.watch(DT);police.incident(DT);
    vec3 f;
    float offset;
    int lane=gMap.nearest(at,&offset,{},false,15);
    if(lane<0)continue;
    gMap.at(lane,offset,&f);hero.look=f;hero.v=f*18;
    police.blockT=0;
    for(float dist:{135.f,152.f,178.f,208.f,268.f}){
      police.barricade(dist);
      if(police.strip[0].half>0)break;
    }
    if(police.strip[0].half>0)++posted;
  }
  fprintf(stderr,"Forward-facing roadblocks %d of 14 precinct approaches\n",posted);
  test(posted>0,"A forward camera can encounter a safe roadblock");
  fprintf(stderr,"Nightwatch %d passed %d failures\n",ok,bad);fflush(stderr);
  std::_Exit(bad?1:0);
}
