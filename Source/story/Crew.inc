namespace LCCrew {
static bool indoors();
static constexpr int DETAIL=-3, SCRIPT=-4, RETURNING=-5;
static int job=0, scriptJob=0, passengers=0;
static float timeLeft=0.f, retiring=0.f, cooldown=0.f;
static Gangs::VehRef ride;

static bool isAlly(const Actor &n) {
  return n.gangGroup==DETAIL || n.gangGroup==SCRIPT || n.gangGroup==RETURNING;
}
static bool truce(int g) {
  if(g<0 || g>=GANG_N)return false;
  // Joining a crew remains meaningful in post-game. With no membership all
  // six crews are neutral, as they are on the day the Compact is signed.
  if(LC::progress>=21)return gangs.member<0;
  if((LC::markers>>g)&1)return true;
  int i=LC::mission;
  if(!i && LC::started)i=LC::progress+1;
  return i>0 && i<=21 && (i==21 || LC::ep[i].crew==g);
}
static bool friendly(const Actor &n) {
  return isAlly(n) || (n.gang>=0 && (gangs.member==n.gang || truce(n.gang)));
}
static bool rivals(const Actor &a,const Actor &b) {
  if(b.gang<0 || a.gang==b.gang || b.gangRole!=0)return false;
  if(!isAlly(a) && !isAlly(b))return true;
  if(isAlly(a) && isAlly(b))return false;
  const auto &other=isAlly(a)?b:a;
  // A called crew defends Dex against current enemies. It does not go
  // looking for a new war, nor does it fight his permanent escort.
  return other.gang!=gangs.member && !truce(other.gang)
    && (gangs.member>=0 || other.fightT>0);
}
static bool signal(const Squad &m) {
  return !m.law && m.gang>=0 && m.zone==DETAIL && m.side==DETAIL;
}
static int soldier(int g,vec3 p,float yaw,int group,int slot) {
  if(g<0 || g>=GANG_N)return -1;
  int who=police.thug(p,yaw,slot?WP_PISTOL:WP_SMG,gangLook(g,0,gangs.rng),true,.80f);
  if(who<0)return -1;
  Actor &n=police.a[who-NPC_N];
  n.gang=g;n.gangGroup=group;n.gangFollow=true;n.gangZone=-1;n.post=p;n.job=Actor::HUNT;
  n.beat=-slot-1;
  return who-NPC_N;
}
static Vehicle *getRide() {
  if(ride.id<0 || ride.id>=VEH_MAX)return nullptr;
  auto &c=cars.v[ride.id];
  return c.on&&c.gen==ride.gen&&!c.wrecked&&c.driver!=DR_PLAYER?&c:nullptr;
}
static Squad *getSquad() {
  for(auto &m:police.u)
    if(m.on && signal(m) && m.car==ride.id && m.gen==ride.gen)return &m;
  return nullptr;
}
static void dismiss(int group) {
  for(int k=0;k<LAW_N;k++)
    if(police.a[k].on && police.a[k].gangGroup==group)police.drop(k);
}
static void release() {
  Squad *m=getSquad();
  Vehicle *c=getRide();
  if(m&&c&&passengers>0) {
    m->crew=passengers;m->zone=m->side=-1;
    m->task=Squad::LEAVE;m->t=m->toT=m->still=0;m->pilot.reset();
    c->driver=DR_GANG;c->engine=true;c->in=VehCtl();c->crew=passengers-1;c->door=.55f;
  } else {
    if(m)m->on=false;
    if(c){
      c->mission=false;c->driver=DR_NONE;c->crew=0;
      c->in=VehCtl();c->in.hand=true;
    }
  }
  ride={};passengers=job=0;timeLeft=retiring=0;
}
static void reset() {
  dismiss(SCRIPT);dismiss(DETAIL);dismiss(RETURNING);
  passengers=0;release();cooldown=0;scriptJob=0;
}
static void ally(int gang,vec3 p) {
  dismiss(SCRIPT);
  scriptJob=LC::mission;
  vec3 f=norm(flat(hero.look));if(len(f)<.5f)f=yawDir(hero.yaw);
  const vec3 side{-f.z,0,f.x};
  // Keep the last armed slot available for the wave that triggers this
  // encounter. Distant battles can already have both reinforcements out.
  int free=0;for(auto &n:police.a)if(!n.on)++free;
  for(int i=0;i<2 && i+1<free;++i){
    vec3 a=p+side*(i?1.26f:-1.26f),normal;
    W.collide(a,.32f,.45f,1.6f,normal);
    if(fabsf(W.ground(a.x,a.z,a.y+.8f).y-p.y)>1.2f)a=p-f*(.7f+i);
    soldier(gang,a,atan2f(f.z,f.x),SCRIPT,i);
  }
}
static bool summon(int gang) {
  auto refuse=[&](const char *why){
    gDash.say("MARKERS",why,0xefaf48,2.4f);
    return false;
  };
  if(gang<0 || gang>=GANG_N || !(LC::markers&(1<<gang)))return refuse("Earn this crew's marker first.");
  const bool finale=LC::mission==21;
  if(hero.dead||hero.busted||indoors()||hero.mode==PM_RAGDOLL||LC::scene||
     under::run.on()||under::goingDown()||under::job.state==under::Job::TAKEN)
    return refuse("Call us from the street.");
  if(!finale){
    if(LC::mission||missions.cur>=0||missions.talking()||places.busy()||
       !missions.race.gate.empty()||(drugs.st.raidOn&&drugs.st.raidStage!=0))
      return refuse("Finish your job before calling backup.");
    if(hero.heat>0||gDash.search)return refuse("Lose the police first.");
    if(cooldown>0)return refuse("Give the crew time to regroup.");
  }
  if(ride.id>=0 || timeLeft>0 || retiring>0)return refuse("You've already called a crew.");
  int seats=0;
  for(const Actor &n:police.a)if(!n.on)seats++;
  if(seats<3)return refuse("We're tied up. Try again in a minute.");
  vec3 at,target;float yaw;
  if(!responseLane(hero.p,2,at,yaw,target))
    return refuse("No clear road. Move closer to a street and call back.");
  int id=police.gangBackup(reinforcementCar[gang],at,yaw,gang,3,DETAIL,DETAIL,GANG_VEH_COL[gang][0],target);
  if(id<0)return refuse("No wheels available. Try again in a minute.");
  ride={id,cars.v[id].gen};timeLeft=52;job=LC::mission;passengers=0;
  if(!finale)cooldown=180;
  return true;
}
static bool returning(int k,float dt) {
  auto &n=police.a[k];
  if(n.gangGroup!=RETURNING)return false;
  Vehicle *c=getRide();
  n.fightT=0;n.swing=-1;n.aim=damp(n.aim,0,10,dt);
  vec3 aim=n.post;
  if(c) {
    vec3 door=c->s().door;
    if(n.id&1)door.z=-door.z;
    aim=c->at(door);
    if(len(flat(n.p-aim))<1.6f) {
      c->door=.6f;
      passengers++;
      police.drop(k);return true;
    }
  }
  police.go(n,aim,4.0f,dt);
  return true;
}
static void tick(float dt) {
  cooldown=std::max(0.f,cooldown-dt);
  if(scriptJob && (LC::mission!=scriptJob || hero.dead || hero.busted || under::run.on() || under::goingDown())){
    dismiss(SCRIPT);scriptJob=0;
  }
  if(ride.id<0 && timeLeft<=0 && retiring<=0)return;
  Vehicle *c=getRide();
  Squad *m=getSquad();
  if(job!=LC::mission || hero.dead || hero.busted || (c&&len(c->p-hero.p)>130.f)){
    dismiss(DETAIL);dismiss(RETURNING);passengers=0;release();return;
  }
  if(c && m && m->crew>0 && m->task==Squad::DEPLOY)
    gDash.blip(c->p,GANG_COL[m->gang],BI_FRIEND);
  timeLeft=std::max(0.f,timeLeft-dt);
  if(timeLeft>0)return;
  if(retiring<=0){
    retiring=9;
    for(Actor &n:police.a)if(n.on&&n.gangGroup==DETAIL)n.gangGroup=RETURNING;
  }
  retiring-=dt;
  bool still=false;
  for(auto &n:police.a)if(n.on&&!n.out&&n.gangGroup==RETURNING)still=true;
  if(retiring<=0||!still){
    dismiss(RETURNING);release();
  }
}
}


static PublicVisit visitHall;
// LAST CALL. Only persistent milestones enter the city profile. Every other
// reference belongs to this job and is generation-checked before re-use.
