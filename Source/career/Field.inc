// The on-duty simulation. Included inside HAL, after the city pilot,
// actors, combat system and career state. Owns no NPC or response slots.
namespace NW {
namespace Stop {
  bool owns(const Vehicle &);
  bool pickupActor(const Actor &,bool prone=false);
  bool pendingTransfer();
  void drawCuffs(MB &,const Skel &);
}
void fieldRadio(int);
void custody();
namespace Beat {
constexpr vec3 up{0,1,0};
static float heading(vec3 v){return atan2f(v.z,v.x);}
static vec3 forward(vec3 v){return len2(flat(v))>.0001f?norm(flat(v)):vec3{1,0,0};}
static bool visible(vec3 a,vec3 b){
  a+=up*1.28f;b+=up*1.16f;
  return W.clear(a,b);
}
static vec3 footing(vec3 p){
  p=Player::freeNear(p,p.y+.83f);
  return p;
}
// Keep only generation-checked references to the physical vehicles. Every
// pilot belongs to this watch; no takeover of normal squad or traffic slots.
struct Unit {
  int id=-1;uint32_t token=0;
  Pilot pilot;vec3 goal{};
  float age=0,stuck=0;int sector=-1;
  Vehicle *car()const {
    if(id<0||id>=VEH_MAX)return nullptr;
    auto &c=cars.v[id];return c.on&&c.gen==token?&c:nullptr;
  }
  bool owns(const Vehicle &c)const{return c.id==id&&c.gen==token;}
  void clear(){
    if(auto *c=car()){
      c->mission=c->siren=false;
      if(c->id!=hero.veh&&c->driver!=DR_PLAYER&&!(hero.mode==PM_ENTER&&c->id==player.target))cars.remove(id);
    }
    *this=Unit{};
  }
  bool put(int kind,vec3 p,vec3 f,int who,int paint,bool siren=false){
    if(car())return false;
    int slot=cars.spawn(kind,p+up*.04f,heading(f),who==DR_NONE?VM_PARKED:VM_SIM,rgb(paint),true);
    if(slot<0)return false;
    *this=Unit{};
    id=slot;Vehicle &c=cars.v[id];token=c.gen;pilot.warp=false;
    c.siren=siren;c.driver=who;c.mission=true;c.locked=false;c.in.hand=who<0;
    return true;
  }
};
struct BayMark { vec3 p{},dir{1,0,0}; };
// A real road lane, near the call, away from cars, pedestrians and junctions.
// Units waiting for a gap never evict a passing vehicle.
static bool mark(vec3 p,BayMark &spot,float radius,vec3 dir={},float minimum=0){
  std::vector<int> choices;gMap.around(p,radius,choices);
  float best=1e8f;
  for(int id:choices){
    const auto &lane=gMap.lane[id];
    if(lane.link||lane.len<10||traffic.geo[id].shut)continue;
    float at=0,bestGap=1e8f;
    for(size_t j=1;j<lane.p.size();++j){
      vec3 e=lane.p[j]-lane.p[j-1];
      float a=sat(dot(p-lane.p[j-1],e)/std::max(.0001f,len2(e)));
      float diff=len2(p-lane.p[j-1]-e*a);
      if(diff<bestGap){bestGap=diff;at=lerpM(lane.d[j-1],lane.d[j],a);}
    }
    for(float off:{0.f,7.f,-7.f,13.f,-13.f,20.f,-20.f,30.f,-30.f,44.f,-44.f}){
      vec3 f,q=gMap.at(id,clampf(at+off,4.f,lane.len-4.f),&f);
      float d=len(q-p),cost=d+fabsf(q.y-p.y)*5+12*(1-dot(dir,f));
      if(cost>=best||d>radius||fabsf(q.y-p.y)>4||len2(q-hero.p)<std::max(16.f,minimum*minimum))continue;
      if(!tileReady(q)||Life::blocked(q,.95f)||cars.nearest(q,5.75f)>=0||life.crowded(q,2.4f))continue;
      bool safe=true;
      for(auto &c:cars.v)if(c.on&&len2(c.p-q)<28*28&&len2(c.p+c.v*.58f-q)<24){safe=false;break;}
      if(!safe)continue;
      best=cost;spot={q,forward(f)};
    }
  }
  return best<1e8f;
}
static vec3 nextRoad(vec3 p,vec3 f,float spread){
  vec3 goal=p+forward(f)*spread;
  float at=0;
  int lane=gMap.nearest(goal,&at,{},false,102);
  if(lane>=0)return gMap.at(lane,at);
  for(float a:{1.25f,-1.25f,2.6f}){
    lane=gMap.nearest(p+turned(forward(f),a)*spread,&at,{},false,92);
    if(lane>=0)return gMap.at(lane,at);
  }
  return p+forward(f)*50;
}
#include "career/Takedown.inc"
enum Stage { WAIT, APPROACH, ESCAPE, BRAKING, CONTACT, CHECK_ID, CHASE, ENGAGED, HANDS, INJURED, SECURING, PICKUP, CLOSED };
struct Subject {
  Actor man;
  Stage mode=WAIT;
  float clock=0,fire=1.6f,track=0,stress=0;
  bool armored=false,named=false,assisted=false;
  Spear::Fall fall{};
  float tackle=0,demand=0,orderGap=0;
  bool cuffs=false;
  float resistance()const{return armored?2.45f:named?2.1f:mode==CHASE?1.38f:1.75f;}
  bool exposed()const{return man.on&&mode>=CONTACT&&mode<PICKUP;}
  bool dangerous()const{return mode==ENGAGED||mode==CHASE;}
  void phase(Stage next){mode=next;clock=0;man.probe=0;man.turn=0;}
};
struct Interdiction {
  vec3 p{},dir{};float t=0;bool block=false;
};
struct Call {
  int job=0,variant=0,rounds=0;
  vec3 site{};
  float time=0,wait=0,away=0,feedback=0;
  bool arrived=false,done=false,reckless=false,ordered=false;
  bool dispatched=false,transferring=false;
  float pickupTime=0,departTime=0;
  Subject perp[4];
  Unit target,barrier;
  Interdiction strip;
  void retire(){target.clear();barrier.clear();*this=Call{};}
  int pick()const{
    int sel=-1;float best=1e8f;
    for(int i=0;i<4;i++){
      const auto &a=perp[i];if(!a.man.on||a.mode==CLOSED)continue;
      float d=len(hero.p-a.man.p);
      // Commit to the current restraint, otherwise prefer a reachable suspect
      // along the sight line. A distant cuff prompt must not mask live fire.
      if(a.mode==SECURING&&!a.assisted)return i;
      bool ready=d<2.85f&&(a.mode==HANDS||a.mode==INJURED);
      float facing=dot(forward(hero.look),forward(a.man.p-hero.p));
      float w=d+(ready?-7.f:a.dangerous()?0.f:a.mode==PICKUP||a.mode==SECURING?400.f:24.f);
      if(a.dangerous()&&d>2.35f&&d<19)w+=(1-facing)*8;
      if(d<15&&a.exposed()&&!visible(hero.p,a.man.p))w+=26;
      if(w<best){best=w;sel=i;}
    }
    return sel;
  }
  bool traffic()const{return job==STOP||job==GETAWAY||job==INTERCEPT;}
};
struct Watch {
  Call run;
  Unit issued,cruiser,armour,patrol[2];
  bool autoDrive=false,inSeat=false;
  int outfit=0,order=-1,deploy=-1,remote=-1,pending=-1;
  float commandT=0,voiceT=0,radioDelay=0,noticeT=0,moveT=0,inspect=0,recall=0,hazard=0,penalty=0;
  float cooldown[15]={},unitTime[15]={};
  vec3 impact{},arcFrom{},stunAim{};float arc=0,stunPose=0;
  std::string notice;
  Actor wren,cover[4],detail[2],leg;
  MachineS warden,scout,detailBot,ship;
  bool airDrop=false;
  float airAge=0,deployAt=0;
  vec3 landing{};
  void note(const std::string &text,float seconds=3.4f){notice=text;noticeT=seconds;}
  void say(int id){
    if(id>=100&&id<110&&!partner())return;
    if(screen){pending=id;return;} // announce phone actions after closing it
    if(radioDelay>0||quiet>0||interior())return;
    fieldRadio(id);if(quiet<=0)return;
    radioDelay=6.5f;
    if(id>=100&&id<110)voiceT=2.7f;
  }
  void markForce(){
    if(penalty>0)return;
    penalty=2.5f;run.reckless=true;
    conduct(-2);note("Conduct review  /  excessive force");say(partner()?102:118);
  }
  bool issue(){
    if(rank()<2||hero.riding()||hero.mode==PM_ENTER)return false;
    BayMark m;if(!mark(hero.p,m,49,yawDir(hero.yaw)))return false;
    const int r=rank();
    const int kind=r==4?VK_REQUIEM:r==3?VK_SPORT:r>=5&&r<=7?VK_SUV:VK_POLICE;
    issued.clear();autoDrive=false;
    outfit=r;
    return issued.put(kind,m.p,m.dir,DR_NONE,r==4?0x202c3b:r==3?0x163252:r==9?0x131d31:0xe9eff3);
  }
  void clear(){
    run.retire();issued.clear();cruiser.clear();armour.clear();
    for(auto &m:patrol)m.clear();
    *this=Watch{};
  }
  void begin(int id,vec3 point,int variation){
    run.retire();run.job=id;run.variant=variation;run.site=point;
    order=pending=-1;commandT=0;autoDrive=false;
    stunPose=arc=moveT=0;
    if(!partner())wren={};
    if(id>0)say(partner()&&id<=RUNNER?100:110);
    if(rank()>=2&&(!issued.car()||outfit!=rank())&&!hero.riding())issue();
  }
};
static Watch shift;
static vec3 target(){
  auto &q=shift.run;
  if(q.traffic()&&q.perp[0].mode<=BRAKING)if(auto *car=q.target.car())return car->p;
  int i=q.pick();
  return i>=0?q.perp[i].man.p:q.site;
}
static bool contact(vec3 p,float dist){
  return hero.mode==PM_FOOT&&len2(hero.p-p)<dist*dist&&visible(hero.p,p);
}
static bool comply(Subject &a){return a.mode==HANDS||a.mode==INJURED;}
static void stop(Vehicle &c){
  c.in=VehCtl{};c.in.brk=1;c.in.hand=len(c.v)<2.7f;
}
static void beginCustody(Subject &a,bool assisted=false){
  if(!comply(a))return;
  a.phase(SECURING);a.assisted=assisted;a.man.v={};a.man.sp=0;
  if(!assisted){shift.stunPose=0;hero.weapon=WP_FISTS;shift.note(a.fall.active?"Ground arrest":"Checking pockets",.65f);}
  noiseAt(SX_MAGOUT,a.man.p,.25f,.76f);
}
static void surrender(Subject &a,bool hurt=false){
  if(!a.dangerous()&&a.mode!=CONTACT&&a.mode!=CHECK_ID)return;
  a.phase(hurt?INJURED:HANDS);
  a.man.v={};a.man.aim=0;a.man.flash=0;a.man.sp=0;
  a.demand=0;
  shift.note(hurt?"Injured  /  secure and request medical help":"Hands up  /  move in to cuff",1.65f);
}
static bool issueTicket(bool fine){
  auto &q=shift.run;auto &a=q.perp[0];
  if(a.mode!=CHECK_ID||!contact(a.man.p,3.8f))return false;
  a.phase(CLOSED);q.done=true;
  conduct(fine?1:2);
  shift.note(fine?"Citation filed  /  driver released":"Warning logged  /  resolved");
  shift.say(partner()?101:114);snd.play(SX_CLICK,.31f);return true;
}
static void backupTeam(Actor *team,int count,vec3 p,int kind){
  for(int i=0;i<count;i++){
    Actor &a=team[i];a={};a.id=30000+kind+i;a.on=true;a.role=AR_SWAT;
    a.p=footing(p+vec3{0,0,(i%2?1.f:-1.f)*(1.3f+i*.32f)});
    a.yaw=heading(hero.p-a.p);a.look=WatchKit::landing((kind+i)%12);
  }
}
static void deploySupport(int id){
  auto &w=shift;
  vec3 p=hero.p,d=yawDir(hero.yaw);
  if(id==WATCHER||id==WARDEN||id==DETAIL){
    MachineS &m=id==WATCHER?w.scout:id==WARDEN?w.warden:w.detailBot;
    m={};m.on=true;m.dir=d;m.hp=id==DETAIL?8.f:1.f;m.scan=true;
    m.p=footing(p-d*(id==WATCHER?7.f:5.7f));
    if(id==WATCHER)m.p.y+=7;
    if(id==DETAIL)backupTeam(w.detail,2,p-d*4,2);
    hcpdFX(id==WATCHER?2:0,m.p);
  }else if(id==TACTICAL||id==GLASS){
    backupTeam(w.cover,4,p-d*8,id==GLASS?8:0);
  }else if(id==KESTREL){
    w.ship={};w.ship.on=true;w.airAge=0;
    w.landing=p;
    // Find open air vertically over a road, clear of elevated track decks.
    for(float s:{12.f,24.f,-15.f,4.f,-27.f,38.f}){
      vec3 q=nextRoad(p,d*(s>0?1.f:-1.f),fabsf(s));
      if(W.clear(q+up*.82f,q+up*30.f)){w.landing=q;break;}
    }
    w.ship.dir=d;w.ship.p=w.landing+up*28-d*26;
    w.ship.aim=w.landing;w.airDrop=false;w.deployAt=0;
  }
  w.unitTime[id]=id==DETAIL?125.f:id==KESTREL?21.f:74.f;
}

static bool deploy(int id){
  auto &w=shift;auto &q=w.run;
  if(id==CRUISER||id==CARRIER){
    Unit &u=id==CARRIER?w.armour:w.cruiser;
    if(u.car())return false;
    BayMark m;vec3 f=yawDir(hero.yaw);
    if(!mark(hero.p-f*34,m,46,f,21))return false;
    if(!u.put(id==CARRIER?VK_VAN:VK_POLICE,m.p,m.dir,DR_COP,id==CARRIER?0x233349:0xd9e4f0,true))return false;
    w.unitTime[id]=88.f;
  }else if(id==TEETH||id==BLOCK){
    Vehicle *c=q.target.car();
    if(!c||q.perp[0].mode!=ESCAPE)return false;
    vec3 f=forward(c->fwd());
    BayMark spot;bool ok=false;
    // Use the suspect's pilot plan, including imminent turns.
    auto &nav=q.target.pilot;
    for(int skip:{11,14,9,16}){
      vec3 goal=nav.at+skip<nav.path.size()?nav.path[nav.at+skip]:c->p+f*(skip*4.f);
      if(mark(goal,spot,14,f)&&len(spot.p-c->p)>22){ok=true;break;}
    }
    if(!ok)return false;
    if(id==BLOCK){
      q.barrier.clear();
      if(!q.barrier.put(VK_POLICE,spot.p,turned(spot.dir,1.26f),DR_NONE,0xe1e6f4,true))return false;
      auto &b=*q.barrier.car();b.engine=true;b.locked=true;b.mode=VM_SIM;
      spot.p-=spot.dir*4;
    }
    q.strip={spot.p,spot.dir,32.f,id==BLOCK};
  }else deploySupport(id);
  return true;
}
static bool command(int id,int district){
  auto &w=shift;
  if(!active()||id<0||id>FINE)return false;
  auto reject=[&](const char *why){w.note(why);return false;};
  static constexpr int minimum[]={1,1,2,2,3,3,6,6,6,7,9,9,2,5,1};
  if(rank()<minimum[id])return reject("Higher rank required");
  if(id==GLASS&&!reform())return reject("Black Glass retired  /  request tactical");
  if(id<=DRIVE){
    if(!partner())return reject("No field partner assigned");
    if(id==DRIVE){
      auto *c=w.issued.car();
      if(!c||hero.veh!=c->id||hero.mode!=PM_CAR)return reject("Get into the duty vehicle first");
      if(!w.run.job&&!gDash.goalOn)return reject("Take an assignment first");
      w.autoDrive=!w.autoDrive;w.issued.pilot.reset();w.issued.pilot.warp=false;
      w.note(w.autoDrive?"Calder driving  /  steer to take over":"You have the wheel");
      if(w.autoDrive)w.say(105);
    }else{
      w.order=id;w.commandT=24.f;w.say(id==ASSIST?104:106);
      w.note(id==ASSIST?"Calder  /  moving to assist":"Calder  /  covering your approach");
    }
    return true;
  }
  if(id==FINE)return issueTicket(true)||reject("Check ID and stand next to the subject");
  if(w.cooldown[id]>0||w.unitTime[id]>0){
    w.note(fmt("Unit busy  /  %d s",int(ceilf(std::max(w.cooldown[id],w.unitTime[id])))));
    return false;
  }
  if(id==REISSUE){
    if(hero.riding()||hero.mode==PM_ENTER)return reject("Step out before requesting a replacement");
    if(!w.issue())return reject("Move nearer to an open road");
    w.cooldown[id]=12;w.note("Duty vehicle  /  marked in blue");return true;
  }
  if(district>=0&&district<DS_COUNT&&districtAt(hero.p)!=district&&id!=DETAIL&&id!=TEETH&&id!=BLOCK){
    if(w.remote>=0)return reject("Remote unit already on assignment");
    w.remote=district;w.deploy=id;
    w.note(fmt("Unit staged  /  %s",DS_NAME[district]));w.say(111);return true;
  }
  if((id==TACTICAL||id==GLASS)&&w.cover[0].on)return reject("Response team already on the ground");
  if(!deploy(id))return reject(id==TEETH||id==BLOCK?"Need a running pursuit and clear road ahead":"Dispatch needs an open lane");
  w.cooldown[id]=id==DETAIL?155.f:id==WARDEN?90.f:id==KESTREL?67.f:id==TEETH||id==BLOCK?13.f:45.f;
  w.say(id==TEETH||id==BLOCK?112:id==DETAIL?117:id==CRUISER||id==CARRIER?111:115);
  w.note(id==TEETH?"Strips down  /  guide them through":id==BLOCK?"Roadblock established":id==DETAIL?"Detail assigned  /  two officers and Warden":"Unit dispatched");
  return true;
}
static void appear(){
  auto &w=shift;auto &q=w.run;
  Rng r(5489u+uint32_t(q.variant)*431u+q.job*71u);
  if(q.traffic()){
    BayMark bay;
    if(!mark(q.site,bay,37))return;
    if(!q.target.put(q.job==INTERCEPT?VK_SONORA:q.job==GETAWAY?VK_MUSCLE:VK_SEDAN,bay.p,bay.dir,DR_CIVIL,
                     q.job==INTERCEPT?0xb64526:q.job==GETAWAY?0x522d58:0x507477))return;
    q.site=bay.p;
    auto &c=*q.target.car();stop(c);c.locked=true;
  }else q.site=footing(q.site);
  q.arrived=true;
  int n=q.job==SEIZURE?3:q.job==FINAL_ARREST?3:q.job==HOLDOUT&&rank()>=5?2:1;
  for(int i=0;i<n;++i){
    Subject &a=q.perp[i];Actor &m=a.man;
    m.on=true;m.id=21000+i;
    m.p=footing(i?q.site+vec3{i==1?3.5f:-3.5f,0,2}:q.site);
    m.yaw=heading(hero.p-m.p);m.hp=1;
    a.armored=(q.job==SEIZURE||q.job==FINAL_ARREST)&&i>0;
    a.named=q.job==FINAL_ARREST&&!i;
    m.look=a.named?castLook(C_RENN):a.armored?WatchKit::landing(i+7):
           q.job==CITATION||q.job==WELFARE||q.job==SURVEY?roleLook(q.job==CITATION?RL_COURIER:RL_WORKER,r):
           gangLook((i+q.job)%6,0,r);
    m.look.hold=0;m.look.bag=0;
    m.fire=1.6f+i*.73f;
    a.phase(q.traffic()?APPROACH:CONTACT);
  }
  if(q.job==SURVEY)w.say(partner()?108:110);
  else if(partner()&&q.job<=RUNNER)w.say(100);
}
static void dismount(Subject &a,bool run){
  auto &q=shift.run;auto *car=q.target.car();
  vec3 spot=q.site;
  if(car){
    if(car->driver!=DR_PLAYER){car->driver=DR_NONE;stop(*car);car->engine=false;}
    car->locked=false;spot=car->at({-.2f,0,-car->s().half.z-.73f});
    if(car->burn>.1f||car->health<=0)spot-=car->right()*4;
    noiseAt(SX_DOOR,spot,.6f);
  }
  a.man.p=footing(spot);a.man.yaw=heading(hero.p-a.man.p);
  a.phase(run?CHASE:CONTACT);
  a.stress=a.track=0; // A disabled car is not a surrendered driver.
  q.strip={};
  if(run){shift.note("Driver on foot  /  make the arrest");shift.say(partner()?109:116);}
}
static bool pitReady(const Vehicle &c){
  if(rank()<3||!hero.riding()||hero.veh<0||len(hero.v)<4)return false;
  vec3 local=c.local(hero.p);
  return local.x> -4.8f&&local.x<.12f&&fabsf(local.z)<3.05f&&fabsf(local.z)>1.05f&&fabsf(local.y)<1.9f&&
         dot(forward(hero.v),c.fwd())>.54f;
}
static void carChase(Subject &a,bool action,float dt){
  auto &w=shift;auto &q=w.run;auto *unit=q.target.car();
  if(!unit||unit->driver==DR_PLAYER){dismount(a,true);return;}
  auto &c=*unit;auto &pilot=q.target.pilot;
  a.man.p=c.p;
  float dist=len(hero.p-c.p);
  if(c.wrecked||c.health<=0||c.up().y<.38f||c.driver!=DR_CIVIL||c.p.y<waterY(c.p.x,c.p.z)){
    dismount(a,true);return;
  }
  if(a.mode==APPROACH){
    stop(c);
    // The target waits for the stop signal. E also activates the siren, so
    // an approach made with a dark unmarked car does not deadlock the stop.
    bool audible=hero.riding()&&hero.veh>=0&&cars.v[hero.veh].siren;
    if(dist<22&&visible(hero.p,c.p)&&(action||audible)){
      if(hero.riding()&&hero.veh>=0)cars.v[hero.veh].siren=true;
      if(q.job==STOP){dismount(a,false);w.note("Vehicle stopped  /  check the driver's ID");return;}
      if(!hero.riding()){w.note("Get in your duty vehicle");return;}
      a.phase(ESCAPE);
      q.target.goal=nextRoad(c.p,c.fwd(),q.job==INTERCEPT?340:235);
      w.say(partner()?103:116);w.note("Failure to yield  /  maintain contact");
    }
    return;
  }
  if(a.mode==BRAKING){
    stop(c);
    if(len(c.v)<1.6f||a.clock>4.5f)dismount(a,true);
    return;
  }
  const bool fast=q.job==INTERCEPT;
  if(len2(flat(c.p-q.target.goal))<20*20)q.target.goal=nextRoad(c.p,c.fwd(),245);
  pilot.way=Pilot::GO;
  float top=fast?30.f:19.f;
  if(dist>48)top*=.71f;
  if(dist>90)top*=.59f;
  c.in=pilot.drive(c,q.target.goal,{},top,true,dt);
  auto &sp=q.strip;
  if(sp.t>0){
    sp.t-=dt;
    vec3 d=sp.p-c.p;
    if(fabsf(dot(d,sp.dir))<2.1f&&len(d)<6.f){
      police.puncture(c.id,0);police.puncture(c.id,1);
      sp.t=0;a.phase(BRAKING);w.note("Tires down  /  secure the driver");return;
    }
  }
  if(action&&pitReady(c)){
    const float side=c.local(hero.p).z>0?1.f:-1.f;
    c.w.y-=side*1.72f;c.v+=c.right()*(-side*2.35f);
    noiseAt(SX_BLOWOUT,c.p,.61f,.93f);a.phase(BRAKING);w.note("PIT  /  vehicle spinning out");return;
  }
  if(action&&rank()>=3&&sp.t<=0)command(TEETH,-1);
  // Pressure accumulates only in contact. Drivers who lose their pursuer
  // can escape; a jam also leads to a foot chase rather than a frozen car.
  if(dist<33&&visible(hero.p,c.p))a.stress+=dt*(hero.riding()?1.f:.25f);
  if(auto *p=w.cruiser.car())if(len2(p->p-c.p)<20*20)a.stress+=dt*.51f;
  if(w.scout.on&&len2(w.scout.p-c.p)<30*30)a.stress+=dt*.62f;
  a.track=len(c.v)<1.35f?a.track+dt:0;
  if(a.track>5.5f||pilot.jams>3||c.health<.62f||a.stress>(fast?34:18)||a.clock>90){
    a.phase(BRAKING);w.note("Driver giving up  /  pull over");
  }else if(dist>115&&w.hazard<=0){
    w.hazard=18;w.say(partner()?109:116);w.note("Losing visual  /  follow the marker");
  }
}
static void approach(Subject &a,vec3 p,float speed,float dt){
  auto &m=a.man;
  police.go(m,p,speed,dt,true);
}
static constexpr float cycleTime=1.28f,stunRange=11.5f,orderRange=13.f;
static void spark(vec3 from,vec3 hit){
  auto &w=shift;w.impact=hit;w.arcFrom=from;w.arc=.19f;
  noiseAt(SX_ARC,w.impact,.43f,1.04f);fx.sparks(hit,up*.65f,6);
}
static void discharge(vec3 aim){
  auto &w=shift;
  w.moveT=cycleTime;w.stunPose=.73f;w.stunAim=aim;
  vec3 dir=forward(aim-hero.p);
  spark(hero.p+up*1.33f+dir*.62f+Life::side(dir)*.12f,aim);
  player.shake=std::max(player.shake,.052f);
  snd.play(SX_CATCH,.25f,0,1.07f);
}
static void shock(Subject &a,vec3 from,bool own=false){
  vec3 point=a.man.p+up*1.16f;
  if(own)discharge(point);else spark(from,point);
  a.stress+=a.armored?1.31f:2.15f;a.man.stun=1.37f;
  a.man.flash=0;a.man.fire=std::max(a.man.fire,1.67f);a.man.v={};a.man.sp=0;
  if(a.stress>=a.resistance())surrender(a);
  else shift.note("Armor hit  /  order them down or stun again",1.7f);
}
static bool aligned(const Subject &a,float facing){
  return dot(forward(hero.look),forward(a.man.p-hero.p))>facing;
}
static bool clearShot(const Subject &a){
  const vec3 o=hero.p+up*1.29f,hit=a.man.p+up*1.16f;
  if(!police.lineFree(o,hit,-1))return false;
  auto blocked=[&](const Actor &m){
    if(!m.on)return false;
    vec3 n=m.p+up*1.14f,d=hit-o;
    float t=dot(n-o,d)/std::max(.01f,len2(d));
    return t>0&&t<1&&len2(n-o-d*t)<.175f;
  };
  if(blocked(shift.wren))return false;
  for(auto &m:shift.cover)if(blocked(m))return false;
  for(auto &m:shift.detail)if(blocked(m))return false;
  for(auto &b:shift.run.perp)if(&b!=&a&&b.exposed()&&blocked(b.man))return false;
  return true;
}
static void takedown(Subject &a){
  a.fall={};surrender(a);hero.weapon=WP_FISTS;
  a.tackle=Spear::recover+clampf((len(flat(a.man.p-hero.p))-.62f)/7.6f+.099f,.15f,.46f);
  shift.stunPose=0;
  shift.note("Suspect down  /  secure them",1.4f);
}
static void fire(Subject &a,float dt,int index){
  auto &m=a.man;auto &w=shift;
  vec3 aim=hero.p+up*1.07f,o=m.p+up*1.31f;float d=len(aim-o);
  m.yaw=lerpAng(m.yaw,heading(aim-o),1-expf(-dt*7));
  m.pitch=atan2f(aim.y-o.y,std::max(.1f,len(flat(aim-o))));
  bool sight=d<36&&W.clear(o,aim);
  police.go(m,hero.p,sight&&d<21?0.f:3.26f,dt,false);
  m.fire-=dt;
  if(m.fire<0&&sight&&d>.1f&&m.stun<=0){
    m.flash=.087f;++w.run.rounds;
    m.fire=(a.armored?1.67f:2.31f)+.14f*index;
    vec3 miss{.97f,.38f,1.f};int step=(w.run.rounds+index)%4;
    bool hits=step!=1&&d<30;
    vec3 beam=aim+(hits?vec3{}:miss)-o;
    fx.add(o,norm(beam)*170.f,len(beam)/170.f,.009f,.004f,{7,3,1},.85f,Fx::SPARK,0);
    noiseAt(SX_PISTOL9,o,.66f,.96f);fx.sparks(o,forward(beam),3);
    if(hits&&police.lineFree(o,aim,-1)){
      if(hero.riding()&&hero.veh>=0)cars.hurt(hero.veh,aim,norm(beam),.021f,DR_GANG);
      else {hero.hurt(a.armored?.085f:.062f);player.shake=std::max(player.shake,.12f);}
    }
  }
}

static void encounter(Subject &a,int i,bool action,bool hold,bool tackle,bool stun,float dt){
  auto &w=shift;auto &q=w.run;
  auto &m=a.man;
  a.clock+=dt;m.stun-=dt;m.flash-=dt;
  a.tackle=std::max(0.f,a.tackle-dt);a.demand=std::max(0.f,a.demand-dt);a.orderGap-=dt;
  if(a.mode==CLOSED)return;
  if(q.traffic()&&a.mode<=BRAKING){carChase(a,action,dt);return;}
  if(a.mode==PICKUP){
    // Hand the actor to the independent transport pool. A full city pool can
    // defer the copy briefly, but a delayed unit must never stall a case.
    if(a.clock<=dt||int((a.clock-dt)*6)!=int(a.clock*6)){
      if(Stop::pickupActor(m,a.fall.active)){
        a.phase(CLOSED);m.on=false;q.dispatched=true;
        if(q.pick()<0)q.site=m.p;
        return;
      }
    }
    if(a.clock>.77f){a.phase(CLOSED);m.on=false;}
    return;
  }
  if(a.mode==SECURING){
    if(a.fall.active)a.fall.step(dt,m.p,m.yaw);
    if(!a.assisted&&!contact(m.p,3.3f)){
      a.phase(HANDS);a.cuffs=false;w.note("Cuffs interrupted  /  move closer",1.3f);return;
    }
    if(!a.assisted&&!a.fall.active)m.yaw=lerpAng(m.yaw,heading(m.p-hero.p),1-expf(-dt*12.f));
    if(!a.assisted&&a.clock-dt<.39f&&a.clock>=.39f)
      noiseAt(SX_SHUFFLE,m.p+up*.9f,.23f,1.08f);
    if(a.clock>=.72f&&!a.cuffs){
      a.cuffs=true;
      noiseAt(SX_MAGIN,m.p,.39f,.94f);
      w.note(a.named?"Renn's pass secured":a.armored?"Weapon secured":q.job==RUNNER?"Stolen pass recovered":q.job==WARRANT?"Warrant matched":"ID confirmed",1.6f);
    }
    if(a.clock-dt<.92f&&a.clock>=.92f)
      noiseAt(SX_SLIDE,m.p+up*.9f,.20f,1.24f);
    if(a.clock>=1.19f){
      a.phase(PICKUP);custody();conduct(q.reckless?0:2);w.say(113);
      noiseAt(SX_CATCH,m.p,.26f,.91f);
      w.note(a.assisted?"Partner arrest  /  transport requested":q.job==RUNNER?"Pass recovered  /  suspect in custody":"In custody  /  transport requested");
    }
    return;
  }
  float dist=len(hero.p-m.p);bool foot=hero.mode==PM_FOOT;
  if(a.mode==HANDS||a.mode==INJURED){
    if(a.tackle>0||a.fall.active){
      if(a.tackle>Spear::recover){
        m.yaw=lerpAng(m.yaw,heading(m.p-hero.p),1-expf(-dt*17.f));
      }else if(!a.fall.active){
        if(!foot||dist>1.3f||!visible(hero.p,m.p)){
          a.tackle=0;a.phase(CHASE);w.note("Tackle missed",1.3f);return;
        }
        a.fall.begin(m.p,forward(m.p-hero.p),m.look);
      }
      a.fall.step(dt,m.p,m.yaw);
      if(action&&contact(m.p,2.85f))a.fall.buffer=true;
      if(a.tackle<=0&&a.fall.buffer){
        a.fall.buffer=false;
        if(contact(m.p,2.85f))beginCustody(a);
      }
      return;
    }
    m.yaw=lerpAng(m.yaw,heading(m.p-hero.p),1-expf(-dt*3.1f));
    if(action&&contact(m.p,2.85f))beginCustody(a);
    return;
  }
  if(foot&&a.dangerous()&&stun){
    if(w.moveT>0)w.note("Taser charging",.45f);
    else if(dist>stunRange)w.note("Taser out of range  /  close to 11 m",1.1f);
    else if(dist>2.1f&&!aligned(a,.77f))w.note("Face the suspect",.9f);
    else if(!clearShot(a))w.note("Taser blocked  /  get a clear shot",1.15f);
    else if(dist<1.6f){takedown(a);return;}
    else {shock(a,{},true);return;}
  }
  if(a.mode==CONTACT||a.mode==CHECK_ID){
    m.yaw=lerpAng(m.yaw,heading(hero.p-m.p),1-expf(-dt*4));
    if((q.job==HOLDOUT||q.job==SEIZURE||q.job==FINAL_ARREST)&&dist<28&&visible(hero.p,m.p)){
      a.phase(ENGAGED);w.say(partner()?106:115);
      if(a.named)m.fire=3.1f;
    }else if(action&&contact(m.p,5.2f)){
      if(q.job==WELFARE){
        if(a.mode==CONTACT){a.phase(CHECK_ID);w.note("Night clerk  /  needs medical assistance");w.say(107);}
        else {a.phase(CLOSED);q.done=true;conduct(2);w.note("Care team requested  /  clerk safe");w.say(101);}
      }else if(q.job==CITATION||q.job==STOP){
        if(a.mode==CONTACT){
          a.phase(CHECK_ID);
          w.note(q.job==STOP?"License clear  /  broken tail light":"ID clear  /  noise complaint",2.5f);
          w.say(107);
        }
        else {if(!issueTicket(false))w.note("Move closer to give a warning");}
      }else if(q.job==SURVEY){
        if(a.mode==CONTACT){a.phase(CHECK_ID);w.note("Witness statement  /  archive drive located");w.say(108);}
        else if(dist<2.8f){
          a.phase(CLOSED);q.done=true;conduct(2);w.note("Evidence bagged  /  custody seal intact");w.say(114);
          snd.play(SX_MAGIN,.41f);
        }
      }else{
        a.phase(CHASE);w.say(partner()?107:116);
        w.note(q.job==WARRANT?"Warrant served  /  suspect running":"Suspect running  /  stay close");
      }
    }
    return;
  }
  if(!a.dangerous())return;
  if(hero.riding()&&hero.veh>=0&&dist<4.7f&&len(hero.v)>5){
    auto &c=cars.v[hero.veh];auto p=c.local(m.p);
    if(fabsf(p.x)<c.s().half.x+.18f&&fabsf(p.z)<c.s().half.z+.17f&&fabsf(p.y)<1.9f){
      surrender(a,true);w.markForce();return;
    }
  }
  if(foot&&(action||tackle)&&dist<(tackle?2.85f:2.35f)&&visible(hero.p,m.p)){
    takedown(a);return;
  }
  if(tackle&&foot)w.note("Get within 2.8 m to tackle",1.f);
  // One order gets their attention. Maintain eye contact to build pressure.
  // Taps are rate limited and never freeze the suspect AI on a failed order.
  if((hold||action)&&foot&&dist<=orderRange&&visible(hero.p,m.p)&&aligned(a,.48f)){
    if(a.orderGap<=0){
      if(a.stress<.1f)w.say(107);
      a.stress+=.36f;a.orderGap=.85f;
    }
    a.demand=.35f;
    a.stress+=dt*(m.stun>0?1.88f:a.mode==CHASE?.84f:.76f);
    if(a.stress>=a.resistance()){surrender(a);return;}
  }else if(action&&foot)w.note(dist>orderRange?"Move within 13 m to give an order":"Face the suspect with a clear view",1.4f);
  if(a.mode==CHASE){
    if((m.think-=dt)<=0){
      m.think=.54f;
      vec3 f=forward(m.p-hero.p);
      float along=0;int lane=gMap.nearest(m.p,&along,{},false,30);
      if(lane>=0){
        vec3 dir;gMap.at(lane,along,&dir);
        if(dot(dir,f)<0)dir=-dir;
        f=forward(f*.38f+dir*.84f);
      }
      m.at=m.p+f*10;
      if(waterY(m.at.x,m.at.z)>m.p.y-.5f)m.at=m.p+turned(f,1.31f)*7;
    }
    approach(a,m.at,(a.clock<6?4.65f:3.24f)*(1-.37f*sat(a.stress/a.resistance())),dt);
    if(a.clock>23||m.p.y<waterY(m.p.x,m.p.z)){
      if(m.p.y<waterY(m.p.x,m.p.z))m.p=footing(hero.p+yawDir(hero.yaw)*2);
      surrender(a);
    }
  }else if(a.mode==ENGAGED){
    fire(a,dt,i);
    // Stunned subjects do not bank shots to fire on the first frame back.
    if(m.stun>0)m.fire=std::max(m.fire,.51f);
  }
}
static void teammate(Actor &n,int role,vec3 post,float dt){
  auto &w=shift;int i=w.run.pick();
  Subject *a=i<0?nullptr:&w.run.perp[i];
  const bool assist=role!=0||w.order==ASSIST;
  bool danger=a&&a->dangerous();
  bool cuff=a&&comply(*a)&&assist&&len2(hero.p-a->man.p)<18*18;
  bool follow=role==0&&w.order!=COVER;
  if(danger&&(assist||follow)&&len2(hero.p-a->man.p)<30*30){
    vec3 out=forward(hero.p-a->man.p);
    post=a->man.p+turned(out,n.id%2?.32f:-.41f)*(assist?3.7f:6.f);
  }else if(cuff)post=a->man.p+forward(n.p-a->man.p)*.94f;
  if(len2(n.p-hero.p)>62*62&&!hero.riding())n.p=footing(hero.p-yawDir(hero.yaw)*4);
  bool face=danger&&len2(n.p-a->man.p)<19*19;
  n.aim=damp(n.aim,face?1.f:0.f,9,dt);
  n.flash-=dt;n.fire-=dt;
  float speed=clampf(len(post-n.p)*1.62f,1.6f,assist?6.75f:6.f);
  police.go(n,post,len2(n.p-post)>.56f?speed:0,dt,!face);
  if(face){
    n.yaw=lerpAng(n.yaw,heading(a->man.p-n.p),1-expf(-9*dt));
    if(n.fire<0&&a->clock>(assist?1.9f:6.f)&&len2(n.p-a->man.p)<11*11&&visible(n.p,a->man.p)){
      n.fire=3.1f;n.flash=.088f;shock(*a,n.p+up*1.29f+forward(a->man.p-n.p)*.6f);
      if(role==0)w.say(106);
    }
  }else if(cuff&&len2(n.p-a->man.p)<2.1f*2.1f&&a->clock>.6f&&visible(n.p,a->man.p))beginCustody(*a,true);
  else if(n.sp<.26f)n.yaw=lerpAng(n.yaw,heading(hero.p-n.p),1-expf(-3*dt));
}
static void friends(float dt){
  auto &w=shift;auto &q=w.run;
  vec3 p=hero.p,d=yawDir(hero.yaw),r=Life::side(d);
  bool seated=hero.mode==PM_CAR&&hero.veh>=0&&hero.veh==w.issued.id&&w.issued.car();
  if(w.commandT<=0)w.order=-1;
  if(partner()){
    auto &a=w.wren;
    if(!a.on||(!seated&&w.inSeat)){
      a={};a.on=true;a.id=21070;a.look=castLook(C_WREN);
      a.p=footing(p+r*(w.inSeat?1.9f:1.28f)-d*.74f);a.yaw=hero.yaw;
    }
    if(!seated){
      if(!hero.riding()||len2(p-a.p)<45*45)teammate(a,0,p-d*.97f+r*1.25f,dt);
      else a.sp=0;
    }
  }else {w.wren={};w.autoDrive=false;}
  w.inSeat=seated;
  if(!seated)w.autoDrive=false;
  for(int id:{TACTICAL,GLASS,DETAIL,WATCHER,WARDEN,KESTREL}){
    if(w.unitTime[id]>0)w.unitTime[id]=std::max(0.f,w.unitTime[id]-dt);
  }
  if(!reform())w.unitTime[GLASS]=0;
  if(w.unitTime[TACTICAL]<=0&&w.unitTime[GLASS]<=0)for(auto &a:w.cover)a.on=false;
  if(w.unitTime[DETAIL]<=0){w.detailBot.on=false;for(auto &a:w.detail)a.on=false;}
  if(w.unitTime[WARDEN]<=0)w.warden.on=false;
  if(w.unitTime[WATCHER]<=0)w.scout.on=false;
  if(w.unitTime[KESTREL]<=0)w.ship.on=false;
  int i=q.pick();
  vec3 lock=i>=0?target():p+d*7;
  if(len2(lock-p)>80*80)lock=p+d*6;
  if(w.ship.on){
    auto &m=w.ship;w.airAge+=dt;
    float t=w.airAge;m.phase=t;m.angle+=dt*31;
    m.p=w.landing+up*(17+.16f*sinf(t*1.5f)+11*(1-smooth(0.f,5.f,t))+smooth(15.f,21.f,t)*17)
          +m.dir*(32*smooth(15.f,21.f,t)-26*(1-smooth(0.f,5.f,t)));
    m.door=smooth(4.f,6.f,t)*smooth(14.f,12.f,t);
    if(!w.airDrop&&t>6){
      w.airDrop=true;
      if(!w.cover[0].on){
        backupTeam(w.cover,4,w.landing,0);w.unitTime[TACTICAL]=54;
        for(auto &a:w.cover)a.post=a.p;
        w.deployAt=t;hcpdFX(6,m.p);
      }
    }
    hcpdFX(11,m.p);
  }
  for(int j=0;j<6;j++){
    Actor &a=j<4?w.cover[j]:w.detail[j-4];
    if(!a.on)continue;
    if(j<4&&w.deployAt>0&&w.ship.on&&w.airAge-w.deployAt<5){
      float t=w.airAge-w.deployAt-j*.65f;
      vec3 line=w.ship.p+Life::side(w.ship.dir)*(j%2?1.69f:-1.69f);
      a.p=lerpM(line,a.post,smooth(0.f,2.88f,t));a.aim=.9f;
    }else if(!hero.riding()||len2(a.p-p)<50*50){
      vec3 post=p+r*((j%2?-1:1)*(j<4?3.1f:1.7f))-d*(j<4?4.f+j*.8f:1.9f);
      teammate(a,1,post,dt);
    }else a.sp=0;
  }
  for(int j=0;j<3;j++){
    auto &m=j==0?w.scout:j==1?w.warden:w.detailBot;
    if(!m.on)continue;
    m.phase+=dt;m.angle+=dt*34;m.aim=lock+up;
    bool hostile=i>=0&&q.perp[i].dangerous()&&len2(p-lock)<36*36;
    vec3 post=p-d*(j==2?4.f:6.f)+r*(j==2?2.45f:-2.3f);
    if(hostile&&j<2)post=lock+forward(p-lock)*4.3f;
    if(j==0){
      post+=up*(6.1f+sinf(m.phase*1.95f)*.24f);
      vec3 near=damp(m.p,post,2.3f,dt);
      if(W.clear(m.p,near))m.p=near;
      else m.p.y+=dt*3.5f;
      hcpdFX(10,m.p);
    }else{
      auto &leg=w.leg;
      if(len2(m.p-p)>65*65&&!hero.riding())m.p=footing(post);
      if(len2(m.p-p)<75*75){
        leg.p=m.p;leg.v=m.dir*m.speed;leg.probe=0;
        // The leg rig retains its steering between nearby probes.
        float distance=len2(post-m.p);
        if(distance>1.6f){
          vec3 delta=forward(post-m.p);float speed=std::min(5.2f,sqrtf(distance)*1.15f);
          if(m.flash<=0){m.dir=police.course(leg,delta,std::min(sqrtf(distance),3.f));m.flash=.12f;}
          m.flash-=dt;m.speed=damp(m.speed,speed,5.f,dt);
          vec3 next=m.p+m.dir*(m.speed*dt),out;
          W.collide(next,.69f,.5f,2.65f,out);next=police.outOfCars(next,.67f);
          float ground=W.ground(next.x,next.z,m.p.y+.67f).y;
          if(fabsf(ground-m.p.y)<.74f){m.stride+=len(next-m.p);m.p=next;m.p.y=ground;}
        }else {m.speed=damp(m.speed,0.f,7.f,dt);m.dir=forward(lock-m.p);}
        m.scan=hostile;
      }
    }
    if(j==0)m.dir=forward(lock-m.p);
    if(hostile&&len2(m.p-lock)<14*14&&visible(m.p,lock)){
      auto &a=q.perp[i];
      if(j==0)a.stress+=dt*.15f;
      else a.stress+=dt*.58f;
      if(a.stress>=2.f)surrender(a);
    }
  }
}

static void units(float dt){
  auto &w=shift;
  int district=districtAt(hero.p);
  if(w.remote==district&&w.inspect<=0){
    int id=w.deploy;
    if(deploy(id)){w.remote=w.deploy=-1;w.cooldown[id]=70;w.note("Assigned unit on station");w.say(111);}
  }
  for(int id:{CRUISER,CARRIER}){
    Unit &u=id==CARRIER?w.armour:w.cruiser;
    auto *c=u.car();if(!c){w.unitTime[id]=0;continue;}
    w.unitTime[id]-=dt;
    if(w.unitTime[id]<=0||c->wrecked||c->driver!=DR_COP||len2(hero.p-c->p)>205*205){
      u.clear();continue;
    }
    auto &q=w.run;
    bool chasing=q.perp[0].mode==ESCAPE&&q.target.car();
    vec3 destination=chasing?q.target.car()->p:hero.p;
    float dist=len(c->p-destination);
    if(!chasing&&dist<(id==CARRIER?16.f:11.f)){
      c->siren=false;stop(*c);
      if(u.sector<=0&&id==CARRIER&&!w.cover[0].on){
        backupTeam(w.cover,2,c->p+c->right()*2.2f,0);w.unitTime[TACTICAL]=50;u.sector=1;
      }
    }else{
      c->siren=dist>20||chasing;
      u.pilot.way=chasing?Pilot::BEHIND:Pilot::GO;
      u.pilot.prey=chasing?q.target.id:-1;
      c->in=u.pilot.drive(*c,destination,chasing?q.target.car()->v:hero.v,chasing?27:std::min(19.f,dist*.53f),true,dt);
      if(id==CARRIER&&u.sector==-1)u.sector=0;
    }
    gDash.blip(c->p,0x68b4ff,BI_FRIEND,false,id==CARRIER?"HCPD carrier":"HCPD backup");
  }
  bool scan=w.inspect<=0;
  if(scan)w.inspect=1.5f;
  for(int j=0;j<2;++j){
    Unit &u=w.patrol[j];auto *c=u.car();
    if(c&&(c->wrecked||c->driver!=DR_COP||len2(hero.p-c->p)>148*148||u.pilot.jams>3||
             (j>=presence(district)&&unseen(c->p,20)))){u.clear();c=nullptr;}
    if(scan&&!c&&j<presence(district)){
      BayMark m;vec3 f=yawDir(hero.yaw)*(j?1.f:-1.f);
      if(mark(hero.p+f*62,m,49,-f,41)&&u.put(VK_POLICE,m.p,m.dir,DR_COP,0xd2dff0)){
        u.goal=nextRoad(hero.p,-f,79);
        u.sector=district;c=u.car();
      }
    }
    if(!c)continue;
    if(len2(u.goal-c->p)<13*13)u.goal=nextRoad(c->p,c->fwd(),136);
    c->in=u.pilot.drive(*c,u.goal,{},11.4f,false,dt);
    if(rank()==9)gDash.blip(c->p,0x72a1e2,BI_COP,false,"District patrol");
  }
}
static void activity(Input &k,float dt){
  auto &w=shift;auto &q=w.run;
  if(w.pending>=0&&!screen){w.say(w.pending);w.pending=-1;}
  for(float &v:w.cooldown)v=std::max(0.f,v-dt);
  w.commandT-=dt;w.voiceT-=dt;w.radioDelay-=dt;w.noticeT-=dt;w.moveT-=dt;
  w.inspect-=dt;w.recall-=dt;w.hazard-=dt;w.penalty-=dt;w.arc-=dt;w.stunPose-=dt;
  for(const auto &e:gEvents.last){
    if(e.by!=DR_PLAYER)continue;
    if((e.type==EV_PED_HIT&&e.who>=0&&e.who<NPC_N&&e.mag>2.5f)||
       (e.type==EV_CRASH&&e.causedCrash&&e.mag>17&&e.who!=q.target.id))w.markForce();
    if(e.type==EV_CRASH&&e.who==q.target.id&&q.perp[0].mode==ESCAPE&&e.mag>4)
      q.perp[0].stress+=std::min(5.f,e.mag*.36f);
  }
  auto *car=w.issued.car();
  if(rank()>=2&&w.recall<=0&&!hero.riding()&&hero.mode!=PM_ENTER&&
     (!car||car->wrecked||w.outfit!=rank()||len2(car->p-hero.p)>196*196)){
    w.recall=2.3f;w.issue();car=w.issued.car();
  }
  if(car&&car->id!=hero.veh)gDash.blip(car->p,0x58c9ff,BI_CAR,true,"Duty vehicle");
  if(car&&car->id==hero.veh&&hero.mode==PM_CAR){
    if(car->kind!=VK_POLICE&&k.hit[K_HORN]){
      car->siren=!car->siren;k.hit[K_HORN]=k.down[K_HORN]=false;
    }
    if(w.autoDrive&&(k.down[K_UP]||k.down[K_DOWN]||k.down[K_LEFT]||k.down[K_RIGHT]||k.down[K_OLLIE]))w.autoDrive=false;
    if(len(car->v)>14&&partner()&&w.hazard<=0&&
       W.ray(car->p+up*.72f,car->fwd(),14,true)<10){
      w.say(109);w.hazard=18;
    }
  }
  if(q.job&&!q.arrived&&len2(hero.p-q.site)<95*95&&(q.wait-=dt)<=0){
    q.wait=.54f;appear();
    if(!q.arrived&&q.time>18&&len2(hero.p-q.site)<35*35)w.note("Traffic holding  /  move clear of the lane");
  }
  q.time+=dt;
  if(q.job&&q.arrived&&!q.done){
    bool action=k.hit[K_ACT],stun=hero.mode==PM_FOOT&&hero.weapon==WP_FISTS&&(k.hit[K_FIRE]||k.hit[K_KICK]);
    int focus=q.pick();
    if(focus>=0){
      auto &a=q.perp[focus];
      // Consume stun input even during cooldown so a failed trigger pull
      // cannot leak through as an ordinary punch against a bystander.
      if(stun&&a.exposed()&&len2(a.man.p-hero.p)<36*36){
        k.hit[K_FIRE]=k.hit[K_KICK]=k.down[K_FIRE]=k.down[K_KICK]=false;
        if(!a.dangerous())w.note("No threat  /  keep the Taser down",1.2f);
      }
      bool tackle=k.hit[K_BOARD]&&a.dangerous()&&len2(a.man.p-hero.p)<13*13;
      if(tackle)k.hit[K_BOARD]=k.down[K_BOARD]=false;
      for(int i=0;i<4;i++)if(q.perp[i].man.on)encounter(q.perp[i],i,action&&focus==i,k.down[K_ACT]&&focus==i,tackle&&focus==i,stun&&focus==i,dt);
      if(!Stop::busy()&&hero.mode==PM_FOOT&&(k.down[K_AIM]||k.down[K_Q])&&
         hero.weapon==WP_FISTS&&a.dangerous()&&aligned(a,.65f)&&len2(a.man.p-hero.p)<15*15&&w.arc<=0){
        w.stunAim=a.man.p+up*1.16f;w.stunPose=std::max(.45f,w.stunPose);
      }
      if(!Stop::busy()&&hero.mode==PM_FOOT&&((!a.assisted&&(a.mode==SECURING||a.tackle>0))||w.stunPose>.37f||a.demand>0)){
        hero.yaw=lerpAng(hero.yaw,heading(a.man.p-hero.p),1-expf(-dt*18.f));
        if(!a.assisted&&(a.mode==SECURING||a.tackle>0)){
          // Approach through the player's usual movement and collision pass.
          vec3 offset=flat(a.man.p-hero.p);float gap=len(offset);
          float rate=clampf((gap-(a.tackle>0?.51f:.70f))*12.f,-1.45f,a.tackle>0?7.7f:4.85f);
          player.hv=a.fall.active&&a.fall.t>.40f?Spear::pinVelocity(a.man.p,a.fall,dt):forward(offset)*(rate+sgn(rate)*17*dt);
          k.padX=k.padY=0;
          for(auto key:{K_UP,K_DOWN,K_LEFT,K_RIGHT,K_FIRE,K_KICK,K_OLLIE,K_ENTER,K_AIM,K_Q,K_HEEL})k.hit[key]=k.down[key]=false;
          hero.v.x*=expf(-dt*27.f);hero.v.z*=expf(-dt*27.f);
        }
      }
      if(action)k.hit[K_ACT]=false;
    }
    if(q.pick()<0)q.done=true;
    // Calder radios a single supporting cruiser if a pursuit drags on
    // or an armed suspect opens fire. Respect manual requests and limits.
    const auto &lead=q.perp[0];
    if(!q.done&&partner()&&rank()>=2&&!q.ordered&&!w.cruiser.car()&&
       w.cooldown[CRUISER]<=0&&w.unitTime[CRUISER]<=0&&w.inspect<=0&&
       ((lead.mode==ESCAPE&&lead.clock>12)||(lead.mode==ENGAGED&&q.rounds>0))){
      if(deploy(CRUISER)){
        q.ordered=true;w.cooldown[CRUISER]=45;w.say(111);
        w.note("Calder called a backup cruiser");
      }
    }
    if(len2(hero.p-target())>162.f*162.f&&q.perp[0].mode==ESCAPE)q.away+=dt;
    else q.away=0;
    if(q.strip.t>0)gDash.blip(q.strip.p,0x58caff,BI_COP,false,q.strip.block?"Roadblock":"Spikes");
  }
  units(dt);friends(dt);
}
static std::string prompt(){
  auto &w=shift;auto &q=w.run;
  if(q.transferring)return q.departTime>0?"[E]  Continue  /  pickup complete":"Watch the pickup  /  [E]  Continue now";
  if(!q.job||q.done)return "";
  const bool in=hero.riding();
  if(!q.arrived){
    auto *car=w.issued.car();
    if(car&&!in&&len2(hero.p-car->p)<5*5&&len2(hero.p-q.site)>54*54)return "[F]  Take the duty vehicle";
    if(w.autoDrive)return "Calder driving  /  steer to take over";
    return q.traffic()&&!in?"Take the blue duty car to the stop":"Respond to the call";
  }
  int i=q.pick();if(i<0)return "";
  auto &a=q.perp[i];float dist=len(a.man.p-hero.p);
  switch(a.mode){
  case APPROACH:
    if(!in&&q.job!=STOP)return "Use your duty car  /  blue marker";
    if(dist>22)return "Get within 22 m of the car";
    return in?"[H]  Signal traffic stop":"[E]  Order driver out";
  case ESCAPE:
    if(q.away>0)return fmt("Losing visual  /  %d s",std::max(0,int(ceilf(8-q.away))));
    if(rank()>=3&&q.target.car()&&pitReady(*q.target.car()))return "[E]  PIT  /  rear quarter";
    if(q.strip.t>0)return q.strip.block?"Force them toward the roadblock":"Steer them toward the spikes";
    if(rank()>=3&&w.cooldown[TEETH]<=0)return "[E]  Request spike strip  /  flank for PIT";
    return "Keep within 33 m  /  force a stop";
  case BRAKING:return "Car slowing  /  get ready to jump out";
  case CHASE:case ENGAGED:
    if(in)return "[F]  Get out and chase on foot";
    if(dist>orderRange)return a.mode==CHASE?"Stay close  /  get within 13 m":"Armed suspect  /  take cover or call backup";
    if(!visible(hero.p,a.man.p))return "Get a clear view of the suspect";
    if(dist<2.35f)return "[G]  Tackle  /  [E]  Restrain";
    if(!aligned(a,.48f))return "Face the suspect to give an order";
    if(a.demand>0)return "Keep holding [E]  /  hands up!";
    if(hero.weapon!=WP_FISTS)return "Hold [E]  Order surrender  /  switch to fists for Taser";
    if(dist>stunRange)return "Hold [E]  Order surrender  /  Taser range 11 m";
    return w.moveT>0?"Hold [E]  Order surrender  /  Taser charging":"[J]  Taser  /  Hold [E]  Order surrender";
  case HANDS:case INJURED:
    if(in)return "[F]  Get out to make the arrest";
    if(a.fall.active||a.tackle>0)return dist<2.85f?"[E]  Cuff on ground":"Move closer to make the arrest";
      return dist<2.85f?"[E]  Frisk and arrest":"Move closer to make the arrest";
  case SECURING:return a.cuffs?"Securing cuffs":a.fall.active?"Ground arrest":"Checking pockets";
  case PICKUP:return "Custody confirmed  /  transport requested";
  case CONTACT:
    if(in)return "[F]  Get out and walk over";
    if(dist>5.2f)return "Walk over to the person";
    if(q.job==WELFARE)return "[E]  Check for injuries";
    if(q.job==SURVEY)return "[E]  Interview witness";
    if(q.job==WARRANT)return "[E]  Serve warrant";
    if(q.job==CITATION||q.job==STOP)return "[E]  Check identification";
    return "[E]  Order to stop";
  case CHECK_ID:
    if(q.job==WELFARE)return "[E]  Request medical aid";
    if(q.job==SURVEY)return dist<2.8f?"[E]  Bag evidence":"Walk over to the evidence";
    return dist<3.8f?"[E]  Warn  /  use your phone to write a ticket":"Move closer to finish the stop";
  default:return "";
  }
}

static void drawPersonAt(MB &b,const Snap &s,const View &v,const Actor &m,const Subject *a=nullptr){
  if(!m.on)return;
  float d=len(v.eye-m.p);if(d>113||d>14&&dot(m.p-v.eye,v.at-v.eye)<-3)return;
  NpcS n{};n.id=int16_t(m.id);n.p=m.p;n.yaw=m.yaw;n.phase=m.phase;n.speed=m.sp;
  if(n.speed>.12f)n.pose=PK_RUN;
  if(a){
    if(a->mode==HANDS)n.pose=PK_HANDSUP;
    if(a->mode==INJURED){n.pose=PK_COWER;n.a=.72f;}
    if(a->mode==SECURING||a->mode==PICKUP){
      // Street transport takes over on the next tick. Use its exact behind-
      // back solver and restraints throughout, including while a unit queues.
      n.pose=Stop::detainedPose;
      n.a=a->mode==PICKUP?1:smooth(.38f,.72f,a->clock);
      n.b=0;
    }
    if(a->mode==CHECK_ID)n.talk=1;
    if(a->mode==ENGAGED){
      n.pose=PK_AIM;
      n.a=m.pitch-.67f*smooth(.0f,1.f,a->stress/a->resistance())-.81f*sat(m.stun*4);
      n.b=std::max(0.f,m.flash)*5;
      n.item=(a->armored?WP_SMG:WP_PISTOL)|(m.flash>0?16:0);
    }
  }else if(m.aim>.4f){
    n.pose=PK_AIM;n.a=-.11f;n.item=WP_PISTOL|(m.flash>0?16:0);
  }
  if(m.look.lcRole==C_WREN&&!a)n.talk=shift.voiceT>0;
  if((m.look.lcRole==C_WREN||m.look.lcRole==C_RENN)&&!n.item&&(!a||a->mode<HANDS)){
    lcPerform(b,s,n,m.look,d,true);
  }else{
    auto sk=n.pose==Stop::detainedPose?Stop::civilian(n,m.look,s):npcSkel(n,m.look,s);
    if(a&&a->fall.active)sk=a->fall.body(m.p,m.look,n.pose==Stop::detainedPose?n.a:0);
    if(a&&d<26&&!a->fall.active){
      auto &j=sk.j;
      vec3 f=yawDir(m.yaw),r=Life::side(f);
      float sc=m.look.scale;
      if(m.stun>0){
        float w=sat(m.stun*4);
        StreetHands::lean(j,f,r,sc,.024f*sinf(s.t*46.f)*w,.21f*w,.107f*w);
      }

    }
    if(a&&a->cuffs&&d<14)Stop::drawCuffs(b,sk);
    drawPerson(b,sk,m.look,d<13?0:lodFor(d),moodOf(n));
    if((a&&a->armored)||(!a&&m.role==AR_SWAT))WatchKit::outfit(b,sk,m.look,n,d);
    if(n.item&&d<50)player.drawItem(sk,n.item,yawDir(n.yaw)*cosf(n.a)+up*sinf(n.a));
    fx.feet(sk,d);
  }
}
static void pinpoint(MB &b,const Snap &s,vec3 p,bool hot){
  float t=s.t;
  vec3 c=p+up*(.1f+.052f*sinf(t*3));
  MB m=b;m.X=mTrans(c)*mYaw(t*.8f);m.st=S(hot?0xff6348:0x55dfff,M_GLOW,.22f,1.3f);
  for(float z:{1.f,-1.f})m.cyl({0,0,0},{.17f*z,.18f,0},.027f,.027f,6);
}
static void vehicleKit(MB &b,const Snap &s,const View &v,const Unit &u){
  if(!u.car())return;
  const auto &o=s.veh_[u.id];if(o.kind<0||o.gen!=u.token||o.burn>.3f||len2(v.eye-o.p)>113*113)return;
  const auto &sp=VEH[o.kind];
  if(o.kind==VK_POLICE){
    if(o.driver<=0&&shift.outfit<9)WatchFleet::unit(o,v);
    return;
  }
  bool carrier=o.kind==VK_SUV||o.kind==VK_VAN;
  if(carrier)WatchFleet::unit(o,v);
  MB m=b;m.X=mTrans(o.p)*mQuat(o.q);
  bool dark=o.kind==VK_REQUIEM;
  for(float z:{-1.f,1.f}){
    float y=sp.cy+sp.half.y;
    bool blink=(o.lights&VL_SIREN)&&fmodf(s.t*12,1.f)<.61f&&(z<0)==(fmodf(s.t*2.7f,1.f)<.5f);
    if(dark&&!blink)continue;
    vec3 at{carrier?(o.kind==VK_VAN?.35f:0.f):sp.half.x+.018f,carrier?y+.089f:.474f,z*.46f};
    if(!carrier){
      m.st=S(0x121921,M_METAL,.24f);m.roundBox(at,{.032f,.037f,.21f},.018f);
      at.x+=.037f;
    }
    for(int k=-2;k<=2;k++){
      m.st=blink?S(z<0?0xff281c:0x338aff,M_GLOW,.15f,3.8f):S(0x22304a,M_METAL,.18f);
      m.roundBox(at+vec3{0,0,k*.068f},{carrier?.127f:.013f,.024f,.03f},.008f);
    }
    if(blink)R.light(xform(m.X,at)+up*.18f,z<0?vec3{3.1f,.15f,.12f}:vec3{.1f,.87f,3.5f},8.f);
    if(o.kind==VK_SPORT){
      // Low pursuit package. Keep the low hood line clear of a roof bar.
      m.st=S(0x11151c,M_METAL,.32f);m.cyl({sp.half.x-.14f,.28f,z*.61f},{sp.half.x+.04f,.36f,z*.42f},.024f,.032f,10);
      m.cyl({sp.half.x+.04f,.36f,z*.42f},{sp.half.x+.04f,.36f,0},.032f,.032f,10);
    }
  }
}
static void draw(MB &b,const Snap &s,const View &v){
  auto &w=shift;auto &q=w.run;
  if(partner()&&w.inSeat&&w.issued.car()){
    const auto &car=s.veh_[w.issued.id];
    if(car.kind>=0&&car.gen==w.issued.token&&len2(v.eye-car.p)<43*43){
      Look l=castLook(C_WREN);l.lcSeated=true;l.lcClock=s.t;
      auto sk=w.autoDrive?driverSkel(car):carSkel(car,l,0,1);
      drawPerson(b,sk,l,lodFor(len(v.eye-car.p)),Mood());
    }
  }else if(partner())drawPersonAt(b,s,v,w.wren);
  for(auto &a:w.cover)drawPersonAt(b,s,v,a);
  for(auto &a:w.detail)drawPersonAt(b,s,v,a);
  for(auto &a:q.perp)if(a.exposed()||a.mode==PICKUP)drawPersonAt(b,s,v,a.man,&a);
  if(q.arrived&&!q.done&&q.pick()>=0&&len2(v.eye-target())<81*81){
    auto &a=q.perp[q.pick()];
    if(a.mode==SECURING&&!a.assisted&&a.clock>.14f&&a.clock<.60f){
      MB scan=b;float t=smooth(.14f,.54f,a.clock);
      vec3 r=Life::side(yawDir(a.man.yaw)),f=yawDir(a.man.yaw);
      vec3 p=a.man.p+up*((1.35f-.53f*t)*a.man.look.scale)-f*.19f;
      scan.st=S(0x55dfff,M_GLOW,.16f,1.35f);
      scan.cyl(p-r*.212f,p+r*.212f,.005f,.005f,6);
    }
    pinpoint(b,s,target()+up*(a.mode==INJURED?1.41f:2.08f),a.dangerous()||a.mode==ESCAPE);
    if(q.job==SURVEY&&a.mode==CHECK_ID&&len2(v.eye-a.man.p)<25*25){
      MB m=b;
      m.X=mTrans(a.man.p+up*.041f+Life::side(yawDir(a.man.yaw))*.62f)*mYaw(.77f);
      m.st=S(0x172734,M_METAL,.28f);m.roundBox({0,0,0},{.187f,.049f,.113f},.024f);
      for(float x:{-.13f,.13f}){
        m.st=S(0x6a8194,M_METAL,.33f);m.roundBox({x,0,0},{.016f,.054f,.119f},.009f);
      }
      m.st=S(0x50e6ff,M_GLOW,.21f,1.2f);m.box({0,.05f,0},{.064f,.006f,.014f});
    }
  }
  for(auto *m:{&w.warden,&w.detailBot,&w.scout,&w.ship}){
    float d=len(m->p-v.eye);if(!m->on||d>144)continue;
    MB mech=b;
    if(m==&w.ship)HCM::lift(mech,*m,d);
    else if(m==&w.scout)HCM::scout(mech,*m,d);
    else HCM::sentinel(mech,*m,d);
  }
  if(w.arc>0){
    MB t=b;
    // Paired dart wires run to the actual emitters. At distance the small
    // luminous core reads against rain without flooding nearby faces.
    vec3 from=w.arcFrom;
    bool own=w.stunPose>0&&len2(w.stunAim-w.impact)<.001f;
    if(own&&v.streetEyes){
      vec3 f=norm(v.at-v.eye);from=v.eye+f*.23f-up*.029f+Life::side(f)*.024f;
    }else if(own){
      mat4 frame;
      if(Player::fist(s.sk,WP_PISTOL,norm(w.impact-s.sk.j[J_HAR]),frame))from=xform(frame,{.177f,0,.074f});
    }
    vec3 side=Life::side(forward(w.impact-from));
    for(float sign:{-1.f,1.f}){
      vec3 prev=from+side*(sign*.011f);
      t.st=sign<0?S(0x8feaff,M_GLOW,.16f,1.72f):S(0x599bff,M_GLOW,.18f,1.05f);
      for(int i=1;i<=14;i++){
        float f=i/14.f,bend=f*(1-f);
        vec3 p=lerpM(from,w.impact,f)+side*(sign*(.011f+.045f*f));
        p+=up*(.082f*f*sign+bend*(sinf(s.t*118+i*3+sign)*.088f-.26f));
        t.cyl(prev,p,.0037f,.0033f,5);prev=p;
      }
    }
    R.light(w.impact,vec3{.9f,2.1f,2.5f}*sat(w.arc/.18f),3.2f);
  }
  vehicleKit(b,s,v,w.issued);vehicleKit(b,s,v,w.armour);
  if(q.strip.t>0&&len2(v.eye-q.strip.p)<120*120){
    static GpuMesh spikes;
    if(!spikes.n){Mesh geo;roadTeeth(geo);spikes.upload(geo);}
    vec3 dir=Life::side(q.strip.dir);
    for(int i=-4;i<=4;i++)R.inst(&spikes,mTrans(q.strip.p+dir*float(i))*mYaw(heading(dir)));
    pinpoint(b,s,q.strip.p+up*.5f,false);
  }
}
} // Beat
void fieldBegin(int type,vec3 point,int variant){
  Beat::shift.begin(type,point,variant);
}
bool fieldOwns(const Vehicle &c){
  if(Stop::owns(c))return true;
  auto &w=Beat::shift;
  for(auto *u:{&w.issued,&w.cruiser,&w.armour,&w.patrol[0],&w.patrol[1],&w.run.target,&w.run.barrier})
    if(u->owns(c))return true;
  return false;
}
int fieldVehicle(){auto &u=Beat::shift.issued;return u.car()?u.id:-1;}
bool fieldDriving(int id){return id>=0&&fieldVehicle()==id&&Beat::shift.autoDrive&&partner();}
bool chiefCar(int id){
  return active()&&id>=0&&rank()==9&&Beat::shift.outfit==9&&fieldVehicle()==id;
}
void fieldClear(){Beat::shift.clear();}
bool fieldCommand(int id,int district){return Beat::command(id,district);}
vec3 fieldTarget(){return Beat::target();}
std::string fieldPrompt(){return Beat::prompt();}
FieldReadout fieldReadout(){
  FieldReadout h;
  auto &w=Beat::shift;auto &q=w.run;
  h.cooldown=std::max(0.f,w.moveT);
  if(!active()||interior()||!q.arrived||q.done)return h;
  int i=q.pick();if(i<0)return h;
  auto &a=q.perp[i];h.meters=len(a.man.p-hero.p);
  h.active=h.meters<35||a.mode==Beat::ESCAPE;
  h.hostile=a.dangerous()||a.mode==Beat::ESCAPE;
  switch(a.mode){
    case Beat::APPROACH:h.label="Traffic stop";h.progress=sat(22.f/std::max(1.f,h.meters));break;
    case Beat::ESCAPE:h.label=q.away>0?"Losing visual":"Pursuit";
      h.progress=q.away>0?sat(1-q.away/8):sat(a.stress/(q.job==INTERCEPT?34.f:18.f));break;
    case Beat::BRAKING:h.label="Stopping";h.progress=1;break;
    case Beat::CONTACT:h.label=q.job==SURVEY?"Witness":q.job==WELFARE?"Welfare check":q.job==WARRANT?"Warrant":"Contact";break;
    case Beat::CHECK_ID:h.label=q.job==WELFARE?"Medical aid":q.job==SURVEY?"Evidence":"ID clear";h.progress=.5f;break;
    case Beat::ENGAGED:case Beat::CHASE:
      h.label=a.man.stun>0?"Stunned":a.demand>0?"Surrender":a.mode==Beat::CHASE?"Running":a.armored?"Armored":"Armed";
      h.progress=sat(a.stress/a.resistance());break;
    case Beat::HANDS:case Beat::INJURED:
      h.label=a.mode==Beat::INJURED?"Injured":a.tackle>0||a.fall.active?"Tackled":"Hands up";h.progress=1;break;
    case Beat::SECURING:h.label=a.cuffs?"Cuffing":"Frisk";h.progress=sat(a.clock/1.19f);break;
    case Beat::PICKUP:h.label="In custody";h.progress=1;break;
    default:h.active=false;break;
  }
  return h;
}
std::string fieldNotice(){auto &w=Beat::shift;return w.noticeT>0?w.notice:"";}
void fieldDraw(MB &b,const Snap &s,const View &v){if(active()&&!interior())Beat::draw(b,s,v);}
int fieldTick(Input &k,float dt){
  auto &w=Beat::shift;
  if(!active()||interior()||dt<=0)return 0;
  if(hero.dead||hero.busted)return -1;
  Beat::activity(k,dt);
  if(!w.run.job)return 0;
  if(w.run.away>8)return -1;
  if(!w.run.done)return 0;
  if(w.run.feedback==0){
    if(!w.run.reckless)w.say(partner()?101:119);
    w.run.feedback=.34f;
    // Leave the transport in the street for ordinary calls. If the next
    // story beat changes to an interior, offer a short skippable handoff.
    w.run.transferring=w.run.dispatched&&launched&&!file.operation&&
        file.next<endBeat&&story[file.next+1].job>=100&&Stop::pendingTransfer();
  }
  if(w.run.transferring){
    auto &q=w.run;
    q.pickupTime+=dt;
    if(!Stop::pendingTransfer())q.departTime+=dt;
    if((k.hit[K_ACT]&&q.pickupTime>.22f)||q.pickupTime>22.f||q.departTime>1.3f||
        len2(q.site-hero.p)>45.f*45.f){
      q.transferring=false;k.hit[K_ACT]=false;return 1;
    }
    return 0;
  }
  w.run.feedback-=dt;
  return w.run.feedback<=0?1:0;
}
void fieldDrive(float dt){
  auto &w=Beat::shift;
  auto *c=w.issued.car();
  if(!active()||!w.autoDrive||!partner()||!c||c->id!=hero.veh||hero.mode!=PM_CAR||dt<=0)return;
  auto &q=w.run;vec3 goal=!q.job&&gDash.goalOn?gDash.goal:Beat::target();
  bool chase=q.perp[0].mode==Beat::ESCAPE&&q.target.car();
  float d=len(c->p-goal);
  if(!chase&&(d<11||w.issued.pilot.jams>3)){
    Beat::stop(*c);if(len(c->v)<1){w.autoDrive=false;w.note("Calder  /  your lead");}return;
  }
  w.issued.pilot.way=chase?Pilot::BEHIND:Pilot::GO;
  w.issued.pilot.prey=chase?q.target.id:-1;
  c->in=w.issued.pilot.drive(*c,goal,chase?q.target.car()->v:vec3{},chase?28:std::min(d*.52f,18.f),chase,dt);
}
bool fieldAim(int id,vec3 &at){
  if(id<20||id>=24||interior())return false;
  auto &a=Beat::shift.run.perp[id-20];
  if(!a.dangerous())return false;
  at=a.man.p+Beat::up*1.14f;return true;
}
int fieldTrace(vec3 o,vec3 d,float &distance){
  int hit=-1;if(interior())return hit;
  auto &q=Beat::shift.run;
  for(int j=0;j<4;j++){
    auto &a=q.perp[j];if(!a.exposed())continue;
    float t=Player::body(o,d,a.man.p,a.mode==Beat::INJURED?1.1f:1.81f);
    if(t<distance){distance=t;hit=j+20;}
  }
  return hit;
}
void fieldStrike(int id,vec3 p,vec3 dir,float power,int by){
  if(id<20||id>=24||by!=DR_PLAYER||interior())return;
  auto &w=Beat::shift;auto &a=w.run.perp[id-20];
  if(!a.exposed())return;
  if(hero.weapon==WP_FISTS||hero.weapon==WP_BAT){
    if(!a.dangerous())w.markForce();
    else Beat::surrender(a);
    noiseAt(SX_PUNCH,p,.61f,.9f);return;
  }
  if(a.mode!=Beat::ENGAGED)w.markForce();
  if(!a.dangerous()){
    if(a.mode==Beat::CONTACT&&(w.run.job==HOLDOUT||w.run.job==SEIZURE||w.run.job==FINAL_ARREST||w.run.job==RUNNER||w.run.job==WARRANT))
      a.phase(Beat::ENGAGED);
    else return;
  }
  a.man.hp-=std::max(.08f,power)*(a.armored?1.45f:2.7f);
  a.man.stun=.38f;fx.sparks(p,-dir*1.3f,3);
  if(a.man.hp<=0)Beat::surrender(a,true);
}
} // NW

namespace NW {
// Committed hand gestures play on the same solved skeleton used by the street
// renderer. The camera, legs and coat all inherit the live locomotion pose.
void fieldPose(Snap &s){
  auto &w=Beat::shift;
  if(interior()||s.item!=WP_FISTS||s.mode!=PM_FOOT)return;
  auto &j=s.sk.j;
  auto f=yawDir(s.heading),r=Life::side(f);
  auto hand=[&](int side,vec3 goal,float weight){
    int sh=side?J_SHR:J_SHL,pm=side?J_PMR:J_PML;
    vec3 reach=goal-j[sh];
    vec3 wrist=j[sh]+slower(reach,.536f);
    vec3 pole=r*(side?.72f:-.72f)-Beat::up*.82f-f*.28f;
    j[sh+2]=lerpM(j[sh+2],wrist,weight);
    j[sh+1]=ik2(j[sh],j[sh+2],UARM,FARM,pole);
    j[pm]=j[sh+2]+norm(lerpM(norm(j[pm]-j[sh+2]+f*.001f),r*(side?-1.f:1.f),weight))*.069f;
  };
  if(w.stunPose>0){
    float blend=smooth(.74f,.60f,w.stunPose)*smooth(0,.27f,w.stunPose);
    hand(1,w.stunAim,blend);hand(0,j[J_HAR]-r*.068f-Beat::up*.029f,blend*.91f);
    return;
  }
  for(const auto &a:w.run.perp)if(!a.assisted&&len2(a.man.p-s.pos)<3.2f*3.2f){
    if(a.tackle>0||a.fall.active){
      float u=a.fall.active?a.fall.t:Beat::Spear::recover-a.tackle;
      float pin=smooth(.43f,.68f,u)*(1-smooth(1.21f,1.51f,u));
      if(a.tackle<=0)pin*=1-smooth(.28f,.65f,len(flat(s.pos-a.man.p+a.fall.f*.29f+Life::side(a.fall.f)*.54f)));
      if(a.mode==Beat::SECURING)pin=std::max(pin,smooth(0,.36f,a.clock)*(1-smooth(.90f,1.18f,a.clock)));
      Beat::Spear::officer(s,a.man.p,a.fall.active?a.fall.f:f,a.man.look.scale,u,smooth(-.21f,-.015f,u),pin);
      if(pin>0||a.tackle>0)return;
      continue;
    }
    if(a.mode==Beat::SECURING){
      float t=a.clock,blend=smooth(0.f,.19f,t)*smooth(1.19f,.99f,t),close=smooth(.49f,.81f,t);
      StreetHands::lean(j,f,r,1.f,.022f*blend,.39f*blend,.11f*blend);
      for(int q=0;q<2;q++){
        float height=lerpM(1.35f-.53f*smooth(.14f,.48f,t+q*.079f),1.04f,close);
        hand(q,a.man.p+Beat::up*height*a.man.look.scale-f*.19f+r*((q?1.f:-1.f)*lerpM(.15f,.063f,close)),blend);
      }
      return;
    }
    if(a.demand>0){
      float weight=sat(a.demand*5.f);
      hand(0,j[J_SHL]+f*.43f+Beat::up*.21f,weight);return;
    }
  }
}
// Both viewpoints share this rig. Positive X follows the cartridges, Z is
// the sight plane. The rear cell gauge is visible from the officer's eye.
static void stunModel(MB m,float charge){
  auto rubber=S(0x12161a,M_RUBBER,.64f),shell=S(0x22334b,M_METAL,.29f,0,.62f),
       steel=S(0x94a2a9,M_METAL,.21f,0,.74f),safety=S(0xffad29,M_PAINT,.31f),
       light=S(0x46d5ff,M_GLOW,.16f,1.42f);
  MB grip=m;grip.X=m.X*mQuat(qaxis({0,1,0},.305f));
  grip.st=rubber;grip.roundBox({0,0,-.021f},{.025f,.0176f,.068f},.011f);
  for(int n=0;n<9;n++){
    grip.st=shell;
    grip.roundBox({0,0,-.066f+n*.0105f},{.0264f,.0189f,.0026f},.002f);
  }
  grip.st=safety;grip.roundBox({0,0,-.089f},{.029f,.020f,.007f},.005f);
  grip.st=shell;grip.roundBox({0,0,-.096f},{.028f,.018f,.004f},.003f);
  m.st=shell;m.roundBox({.044f,0,.062f},{.102f,.024f,.028f},.011f);
  m.st=safety;m.roundBox({.037f,0,.079f},{.091f,.026f,.022f},.010f);
  m.st=rubber;m.roundBox({.052f,0,.098f},{.074f,.017f,.005f},.004f);
  m.st=shell;m.roundBox({.14f,0,.072f},{.022f,.028f,.028f},.008f);
  m.st=rubber;m.roundBox({.157f,0,.072f},{.01f,.029f,.029f},.006f);
  m.st=safety;m.roundBox({.139f,0,.104f},{.008f,.004f,.007f},.002f);
  // Trigger guard, latch, cable sockets and retaining screws.
  m.st=shell;
  m.cyl({.067f,0,.043f},{.056f,0,.003f},.005f,.004f,10);
  m.cyl({.056f,0,.003f},{.014f,0,.003f},.004f,.005f,10);
  m.st=steel;m.cyl({.032f,0,.041f},{.041f,0,.015f},.005f,.003f,9);
  for(float side:{-1.f,1.f}){
    m.st=shell;m.roundBox({-.036f,.013f*side,.103f},{.008f,.005f,.006f},.002f);
    m.st=light;m.ball({-.044f,.013f*side,.104f},{.0017f,.002f,.002f},8,5);
    m.st=steel;m.cyl({.162f,.013f*side,.074f},{.172f,.013f*side,.074f},.0104f,.0093f,14);
    m.st=rubber;m.cyl({.172f,.013f*side,.074f},{.174f,.013f*side,.074f},.007f,.007f,12);
    m.st=steel;m.cyl({.174f,.013f*side,.074f},{.18f,.013f*side,.074f},.0041f,.0028f,10);
    for(int k=0;k<6;k++){
      m.st=shell;m.roundBox({.037f+k*.012f,side*.0255f,.081f},{.003f,.0016f,.011f},.001f);
    }
    for(float x:{-.022f,.112f}){
      m.st=steel;m.cyl({x,side*.025f,.072f},{x,side*.027f,.072f},.0036f,.0034f,10);
    }
    m.st=rubber;m.roundBox({.004f,side*.026f,.072f},{.014f,.002f,.009f},.0019f);
    m.st=light;m.box({.003f,side*.028f,.072f},{.008f,.0006f,.0014f});
  }
  m.st=rubber;m.roundBox({-.057f,0,.071f},{.004f,.018f,.015f},.003f);
  for(int i=0;i<4;i++){
    m.st=i<charge*4?light:S(0xbf5123,M_GLOW,.24f,.52f);
    m.roundBox({-.0614f,0,.062f+i*.006f},{.0008f,.011f,.00165f},.0006f);
  }
}
bool fieldEyes(MB &b,const View &v,const Snap &s){
  auto &w=Beat::shift;
  if(interior()||s.mode!=PM_FOOT||(s.item&15)!=WP_FISTS||w.stunPose<=0||(s.flags&SNF_HIDE))return false;
  under::gunsMake();
  auto eye=under::frameOf(v.eye,norm(v.at-v.eye),v.roll,v.fov);
  float blend=smooth(.74f,.60f,w.stunPose)*smooth(0,.27f,w.stunPose);
  float f[under::F_N]={};
  f[under::F_AIM]=blend*.70f;f[under::F_SWAP]=1-blend;
  f[under::F_TRIG]=sat(w.arc/.14f);
  under::Arsenal state{};state.mag[under::AR_PISTOL]=1;
  auto rig=under::rigOf(under::AR_PISTOL,f,state,1);
  under::handsDraw(b,eye,true,f,under::AR_PISTOL,rig,state,true,true);
  MB m=b;const float k=under::VM_S;
  m.X=frame(eye.f*k,eye.u*(k*eye.wide),eye.r*(k*eye.wide),eye.e)
       *under::matOf(rig.gun)*mQuat(under::TOOL_Q);
  stunModel(m,sat(1-w.moveT/Beat::cycleTime));return true;
}
bool fieldTool(MB &b,const Snap &s){
  if(interior()||s.mode!=PM_FOOT)return false;
  auto &w=Beat::shift;mat4 frame;
  bool baton=(s.item&15)==WP_BAT;
  if(!baton&&(s.item!=WP_FISTS||w.stunPose<=0))return false;
  vec3 line=baton?vec3{}:norm(w.stunAim-s.sk.j[J_HAR]);
  if(!Player::fist(s.sk,baton?WP_BAT:WP_PISTOL,line,frame))return false;
  MB m=b;m.X=frame;
  auto rubber=S(0x161b22,M_RUBBER,.57f),shell=S(0x20344b,M_METAL,.31f,0,.58f),
       steel=S(0x8996a9,M_METAL,.19f,0,.71f),safety=S(0xffaf36,M_PAINT,.29f),
       light=S(0x46d5ff,M_GLOW,.19f,.83f);
  if(baton){
    auto ring=[&](float a,float b,float size,float end,Finish finish){
      m.st=finish;m.cyl({0,0,a},{0,0,b},size,end,14);
    };
    ring(-.134f,.112f,.021f,.020f,rubber);
    ring(-.142f,-.127f,.026f,.024f,shell);ring(-.142f,-.139f,.016f,.016f,steel);
    for(int i=0;i<14;i++)ring(-.11f+i*.0145f,-.106f+i*.0145f,.0219f,.0217f,shell);
    ring(.099f,.125f,.029f,.029f,shell);ring(.111f,.118f,.0294f,.0294f,light);
    ring(.125f,.154f,.027f,.019f,steel);ring(.154f,.361f,.019f,.017f,shell);
    ring(.36f,.371f,.018f,.018f,steel);ring(.371f,.683f,.015f,.014f,shell);
    ring(.612f,.628f,.0148f,.0148f,safety);ring(.682f,.699f,.016f,.016f,rubber);
    m.ball({0,0,.7f},{.016f,.016f,.012f},12,6);
  }else{
    stunModel(m,sat(1-w.moveT/Beat::cycleTime));
  }
  return true;
}
}
