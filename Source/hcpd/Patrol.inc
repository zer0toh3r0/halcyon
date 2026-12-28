// Dedicated incident state lasts for one continuous pursuit. A lost contact
// does not refresh the aircraft, the insertion squad or the mobile Wardens.
void Police::standDown(int st) {
  const auto &policy=responseTable[st];
  if(!policy.glass) {
    for(int i=8;i<12;i++)team[i]={};
    if(tier==5 && st>0)hcpdCall(25);
  }
  if(!policy.transport) {
    for(int i=0;i<8;i++)team[i]={};
    for(int i=3;i<5;i++)warden[i]={};
    for(int i=0;i<3;i++)if(warden[i].on) {
      auto &q=warden[i];
      if(st==0)q.provoke=0;
      q.angry=q.scan=false;q.spin=q.burst=q.flash=0;
    }
  }
  if(!policy.watchers){
    for(auto &m:watcher)m={};
    watchersSent=0;
  }
  if(!policy.wardens)wardensSent=0;
  if(heli.on&&(!policy.transport||(heli.elite&&!policy.glass))) {
    // De-escalation closes the deployment channel immediately.
    if(st==0 || suppressed())heli={};
    else withdraw();
  }
  if(!policy.blocks)for(int i=0;i<STRIPS;++i){strip[i].half=0;stripT[i]=0;}
  for(int i=0;i<UNITS;++i) {
    auto &m=u[i];
    if(!m.on||!m.law||m.foe>=0||m.task==Squad::ANSWER||m.task==Squad::PATROL)continue;
    auto &c=cars.v[m.car];
    if(!c.on||c.gen!=m.gen)continue;
    if((m.task==Squad::BLOCK&&!policy.blocks)||!policy.cruisers||
       (!policy.armour&&c.kind!=VK_POLICE)) {
      if(m.task!=Squad::LEAVE){m.t=0;m.task=Squad::LEAVE;m.pilot.reset();}
      c.siren=false;
      for(auto &n:a)if(n.on&&!n.out&&n.unit==i){n.job=Actor::BOARD;n.t=n.hold=0;}
    }
  }
  if(!policy.armour)for(auto &n:a)if(n.on&&!n.out&&n.role==AR_SWAT&&n.unit<0)n.job=Actor::FLEE;
  if(st==0){
    tacticalSent=eliteSent=noGlass=searching=false;
    landed=glassLanded=watchersSent=wardensSent=0;
    phaseT=scoutT=heavyT=shiftT=reconT=attackT=0;
  }
}
void Police::incident(float dt){
  const int now=level();
  if(now!=tier){
    if(now<tier)standDown(now);
    if(now>tier){
      if(tier==0)phaseT=0;
      if(tier<3&&now>=3){scoutT=.55f;blockT=std::min(blockT,3.8f);}
      if(tier<4&&now>=4){heavyT=1.6f;heliT=2.3f;}
      if(tier==4&&now==5&&!heli.on)heliT=1.45f;
      if(now>=2)spawnT=std::min(spawnT,.4f);
    }
    tier=now;postT=0;
  }
  if(suppressed()){
    // An event starts before dispatch on the next tick. Release our
    // transient pools even if crime reporting was already switched off.
    if(heli.on||warden[0].on||warden[1].on||warden[2].on){
      heli={};
      for(auto &m:warden)m={};
    }
    for(int i=0;i<LAW_N;i++)if(a[i].on&&a[i].precinct>=0)drop(i);
    return;
  }
  if(now){
    phaseT+=dt;
    if(searching!=(unseen>1.2f)){
      searching=unseen>1.2f;
      if(searching)hcpdCall(now==5&&glassLanded?24:6);
      else hcpdCall(7);
    }
  }
  if((postT-=dt)<=0){postT=.48f;presence(.48f);}
}
void Police::presence(float elapsed){
  float nearest=1e12f;
  bool want[28]={};
  const vec3 hub=hero.heat>0?last:hero.p;
  for(int j=0;j<14;j++){
    const auto source=HCPD::station(j);
    float d=len2(flat(source.bay-hub));
    if(d<nearest){nearest=d;hq=j;}
    lostPost[j]=std::max(0.f,lostPost[j]-elapsed);
    for(int k:{j,14+j}){
      lostPair[k]=std::max(0.f,lostPair[k]-elapsed);
      const auto site=k<14?HCPD::corner(j):source;
      const float radius=k<14?110.f:98.f;
      want[k]=len2(site.p-hero.p)<radius*radius&&tileReady(site.p);
    }
  }
  for(int i=0;i<LAW_N;++i){
    const auto &n=a[i];
    if(!n.on||n.precinct<0)continue;
    if(n.out){lostPair[n.precinct]=90;continue;}
    if(!want[n.precinct]&&len(n.p-hero.p)>112)drop(i);
  }
  for(int i=0;i<3;++i){
    auto &m=warden[i];
    if(m.on&&m.post>=0&&!want[m.post]&&len(m.p-hero.p)>130)m={};
  }
  for(int k=0;k<28;k++)if(want[k]){
    auto site=k<14?HCPD::corner(k):HCPD::station(k-14);
    const vec3 side{-site.dir.z,0,site.dir.x};
    const float yaw=atan2f(site.dir.z,site.dir.x);
    if(k<14&&lostPost[k]<=0){
      int free=-1;
      for(int i=0;i<3;++i){
        if(warden[i].on&&warden[i].post==k){free=-1;break;}
        if(!warden[i].on)free=i;
      }
      if(free>=0){
        auto &m=warden[free];m={};m.on=true;m.post=k;
        m.p=site.p;m.p.y=W.ground(m.p.x,m.p.z,m.p.y+.7f).y;
        m.home=m.p;m.face=m.dir=site.dir;m.yaw=yaw;
        m.phase=k*1.713f;m.aim=m.p+site.dir*18.f+vec3{0,1.3f,0};
      }
    }
    if(lostPair[k]>0)continue;
    int mask=0,vacancies=0;
    for(const auto &n:a){
      if(!n.on)vacancies++;
      else if(n.precinct==k)mask|=1<<n.partner;
    }
    // Never consume a crew's last slots. A nearby post needs only two
    // ordinary officers, who can still arrest, fight crews and ragdoll.
    if(!mask&&vacancies<9)continue;
    for(int j=0;j<2;++j)if(!(mask&(1<<j))){
      vec3 p=site.p+side*((j?1.f:-1.f)*(k<14?2.2f:.86f));
      int z=person(AR_COP,p,yaw,WP_PISTOL);
      if(z<0)break;
      Actor &n=a[z];n.precinct=k;n.partner=j;n.job=Actor::BEAT;n.post=n.p;
      n.hostile=false;
    }
  }
}
// Alternating watch and paired walks with short stops at each end. Each
// officer keeps their usual witness, gang-response and arrest behavior.
void Police::patrol(Actor &n,float d,float dt){
  const int k=n.precinct;
  const auto site=k<14?HCPD::corner(k):HCPD::station(k-14);
  const vec3 side{-site.dir.z,0,site.dir.x};
  float t=gTime+2.01f*k;
  // Combat uses Actor::post as temporary cover. Always derive the
  // watch position from the actual precinct when that skirmish ends.
  vec3 target=site.p+side*((n.partner?1.f:-1.f)*(k<14?2.2f:.86f));
  if(k>=14)target+=side*(3.65f*clampf(1.48f*sinf(t*.217f),-1.f,1.f));
  go(n,target,len2(target-n.p)>20.f?2.15f:1.3f,dt);
  if(n.sp<.26f){
    float angle=atan2f(site.dir.z,site.dir.x)+.31f*sinf(t*.7f+n.partner*2.7f);
    const vec3 delta=hero.p-n.p;
    if(d<7&&n.sees)angle=atan2f(delta.z,delta.x);
    else if(fmodf(t+n.partner*.8f,16.f)<2.6f)angle+=(n.partner?-1:1)*.92f;
    n.yaw=lerpAng(n.yaw,angle,1-expf(-dt*3));
  }
}
// Prefer an actual patrol bay when the precinct has streamed in. Distant
// precincts send a vehicle already en route on the closest off-screen lane.
bool Police::stationLane(vec3 &p,float &heading){
  if(hq<0||unseen>=1.2f)return false;
  const auto site=HCPD::station(hq);
  if(len(site.bay-last)>145||!tileReady(site.bay))return false;
  float s=0;
  const int l=gMap.nearest(site.bay,&s,norm(flat(last-site.bay)),false,16);
  if(l<0||gMap.lane[l].link)return false;
  vec3 f;
  vec3 at=gMap.at(l,s,&f);
  if(!::HAL::unseen(at,38)||cars.nearest(at,6)>=0)return false;
  p=at;heading=atan2f(f.z,f.x);return true;
}
