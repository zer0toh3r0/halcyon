#include "vehicles/FieldTools.inc"
#include "simulation/ServiceMast.inc"
// The quiet channel. Three independent duty rosters share the live vehicle and
// civilian pools but not the law's unit slots, targets, wanted logic or RNG.
// A call always owns its responders by generation, never by bare array index.
struct Responders {
  enum { MED=RescueRig::MED, FIRE=RescueRig::FIRE, TOW=RescueRig::TOW };
  enum Phase { FREE, INBOUND, ARRIVE, WALK, AID, RETURNING, HAUL };
  struct Call {
    int kind=-1,car=-1,worker=-1,uniform=-1,target=-1;
    uint32_t gen=0,token=0;
    Phase state=FREE;
    vec3 site,stop,exit,towEye,approachDir,routed;
    float age=0,t=0,side=1,check=0,still=0,fxT=0;
    float lift=0,divert=1,watchT=0,brakeT=0,stall=0,progress=0;
    int witnesses=0;
    bool mast=false,brake=false;
    Pilot pilot;
    bool flagged=false,cable=false,fastened=false;
    bool active()const{return state>=INBOUND && state<=AID;}
    void phase(Phase s){ state=s; t=still=check=stall=0; progress=1e6f; }
    Vehicle *vehicle()const{
      return car>=0 && cars.v[car].on && cars.v[car].gen==gen ? &cars.v[car]:nullptr;
    }
    Life::Npc *crew()const{
      if(worker<0)return nullptr;
      auto &n=life.npc[worker];
      return n.on && n.puppet && n.id==uniform?&n:nullptr;
    }
    Life::Npc *patient()const{
      if(kind!=MED || target<0)return nullptr;
      auto &n=life.npc[target];
      return n.on && !n.puppet && uint32_t(n.id)==token ? &n:nullptr;
    }
    Vehicle *shell()const{
      if(kind==MED || target<0)return nullptr;
      Vehicle &w=cars.v[target];
      return w.on && w.gen==token ? &w:nullptr;
    }
  };
  Call calls[RescueRig::N];
  float cooldown[RescueRig::N]={},survey=0,dispatch=0;
  uint32_t tagged[RescueRig::N][NPC_N+VEH_MAX]={};
  Rng r{385107};

  bool owns(const Vehicle &c)const{
    for(auto &q:calls)if(q.car==c.id && q.gen==c.gen)return true;
    return false;
  }
  static bool reserved(Vehicle &w) {
    if(w.id==hero.veh || w.id==player.target || w.driver==DR_PLAYER || w.mission || w.stolen ||
       w.crew || LC::owned(w) || w.kind==VK_VANTA || w.id==sk8.tow)return true;
    if(missions.gift.i==w.id && missions.gift.gen==w.gen)return true;
    for(auto &x:missions.car)if(x.i==w.id && x.gen==w.gen)return true;
    for(auto &x:lots.held)if(x.car==w.id && x.gen==w.gen)return true;
    for(auto &x:police.u)if(x.on && x.car==w.id && x.gen==w.gen)return true;
    return false;
  }
  static bool recoverable(Vehicle &w){
    return w.wrecked && !traffic.slot[w.id] && w.driver==DR_NONE && w.s().cls==VC_CAR &&
      !reserved(w) && w.p.y>waterY(w.p.x,w.p.z);
  }
  static void dismount(Call &u,bool boarded=false) {
    if(auto *n=u.crew()){
      if(boarded || unseen(n->p,28))life.drop(u.worker);
      else {
        n->v={};n->pose=PK_NONE;n->cheer=0;
        life.release(u.worker);
      }
    }
    u.worker=-1;
  }
  static bool claimed(const Vehicle &c) {
    return c.id==hero.veh || c.id==player.target || c.driver==DR_PLAYER || c.stolen;
  }
  void finish(Call &u,bool reset=false) {
    if(u.state==FREE)return;
    dismount(u,reset);
    if(auto *v=u.vehicle()){
      Vehicle &c=*v;
      c.siren=false;c.lights&=~(RescueRig::BEACON|VL_LEFT|VL_RIGHT);
      c.mission=false;
      if(!claimed(c)) {
        c.door=0;
        if(reset || unseen(c.p,45))cars.remove(c.id);
        else if(!traffic.slot[c.id]){
          c.in=VehCtl();
          if(c.health<=.15f || c.wrecked || c.up().y<.45f || !traffic.adopt(c.id,true)){
            c.driver=DR_NONE;c.in.hand=true;c.engine=false;
            traffic.stray.push_back({c.id,c.gen,gTime});
          }
        }
      }
    }
    cooldown[u.kind]=u.kind==TOW?5.f:8.f;
    u=Call();
  }
  void reset(){
    for(auto &u:calls)finish(u,true);
    *this=Responders();
  }

  // Prefer an unseen lane which already leads towards the incident. Feed a
  // road position to the driver, never the casualty or the wreck itself.
  bool approach(Call &u,vec3 &p,vec3 &f) {
    std::vector<int> lanes;
    gMap.around(u.site,113,lanes);
    // A neighbouring boulevard can look close in a straight line and
    // require a long U-turn through traffic. Prefer the actual incident
    // carriageway, even if the nearest clear gap lies a little farther out.
    int incident=gMap.nearest(u.site,nullptr,{},false,26);
    int road=incident>=0?gMap.lane[incident].road:-1;
    float best=1e6f;
    for(int lane:lanes){
      auto &l=gMap.lane[lane];
      if(l.link || l.len<13 || traffic.geo[lane].shut)continue;
      // On long boulevards a fixed fraction can miss every approach in the
      // streaming radius. Also sample the stretch behind the actual call.
      float projection=0,bestGap=1e9f;
      for(size_t j=1;j<l.p.size();++j){
        vec3 e=l.p[j]-l.p[j-1];
        float f0=sat(dot(u.site-l.p[j-1],e)/std::max(.0001f,len2(e)));
        float gap=len2(u.site-l.p[j-1]-e*f0);
        if(gap<bestGap){bestGap=gap;projection=lerpM(l.d[j-1],l.d[j],f0);}
      }
      float desired=u.kind==FIRE?55.f:70.f;
      for(float offset:{l.len*.19f,l.len*.54f,l.len*.86f,projection-desired,projection-49.f,projection-91.f,projection-62.f,projection-78.f,projection-105.f}){
        if(offset<0 || offset>l.len)continue;
        vec3 d;
        vec3 at=gMap.at(lane,clampf(offset,6,l.len-6),&d);
        vec3 delta=u.site-at;
        float dist=len(delta);
        if(dist<45 || dist>116 || fabsf(delta.y)>6 || len(at-hero.p)>141 ||
           dot(flat(delta),d)<dist*.24f)continue;
        float score=fabsf(dist-desired) + (dist-dot(flat(delta),d))*1.6f + fabsf(delta.y)*5;
        if(road>=0 && l.road!=road)score+=82;
        if(score>=best || !tileReady(at) || !unseen(at,40) || cars.nearest(at,6)>=0 || Life::blocked(at,.65f))continue;
        if(life.crowded(at,4.7f))continue;
        // Don't materialise in front of an unbraked car approaching from behind.
        bool clear=true;
        for(auto &car:cars.v)if(car.on && len2(car.p-at)<29*29 &&
           len2(car.p+car.v*.94f-at)<7.5f*7.5f){clear=false;break;}
        if(!clear)continue;
        // A straight run onto the same deck beats a detour round a tower.
        if(!W.clear(at+vec3{0,1.3f,0},u.site+vec3{0,1.3f,0}))score+=32;
        if(score<best){best=score;p=at;f=d;}
      }
    }
    return best<1e6f && stage(u,p,f);
  }
  static bool stage(Call &u,vec3 p,vec3 f){
    float along=0;
    int lane=gMap.nearest(u.site,&along,f,true,24);
    if(lane<0)lane=gMap.nearest(u.site,&along,{},true,24);
    if(lane<0)return false;
    vec3 d,rd=gMap.at(lane,along,&d);
    if(fabsf(rd.y-u.site.y)>3.6f)return false;
    if(dot(d,u.site-p)<0)d=-d;
    vec3 right=Life::side(d);
    float shoulder=dot(right,u.site-rd);
    vec3 stop=rd+d*(u.kind==TOW?9.8f:u.kind==FIRE?-10.f:-4.6f)
            +right*(u.kind==TOW?(shoulder>0?-1.35f:1.35f):clampf(shoulder,-.85f,.85f));
    // Keep the original lay-by when the incident moves into a shop or
    // upstairs. Check grade and line of sight on each alternative.
    vec3 back=rd-d*(u.kind==FIRE?11.f:5.7f);
    for(vec3 candidate:{stop,back,back-d*3.f,back+right*(shoulder>0?-1.f:1.f)}){
      if(!tileReady(candidate) || Life::blocked(candidate,.68f))continue;
      float y=W.ground(candidate.x,candidate.z,rd.y+.85f).y;
      if(fabsf(y-rd.y)>.67f || y<=waterY(candidate.x,candidate.z))continue;
      candidate.y=y;
      if(!W.clear(candidate+vec3{0,1.1f,0},u.site+vec3{0,.92f,0}))continue;
      u.stop=candidate;
      u.routed=u.site;
      return true;
    }
    return false;
  }
  void send(int kind,int target,uint32_t token,vec3 where) {
    Call &u=calls[kind];
    u.kind=kind;u.target=target;u.token=token;u.site=where;
    vec3 p,d;
    if(!approach(u,p,d)){u=Call();return;}
    int i=cars.spawn(RescueRig::kinds[kind],p+vec3{0,.044f,0},Life::toYaw(d),VM_SIM,rgb(RescueRig::coatings[kind]));
    if(i<0){u=Call();return;}
    Vehicle &c=cars.v[i];
    c.driver=DR_CIVIL;c.engine=c.mission=true;
    c.siren=kind!=TOW;c.lights|=RescueRig::BEACON;
    c.v=d*10.5f;
    for(float &w:c.wv)w=10.5f/c.s().wheelR;
    u.car=i;u.gen=c.gen;u.phase(INBOUND);
    u.pilot.warp=false; // A jam is never cause to teleport a response vehicle.
    tagged[kind][target]=token+1u;
    dispatch=2.75f;
    Wire::post(kind==FIRE?"Foam tender dispatched to vehicle fire":
               kind==TOW?"Heavy recovery called to clear wreck":
                         "Trauma crew responding to street casualty",where);
  }
  void scan() {
    if(hero.dead || hero.busted || hero.mode==PM_JET || visitHall.active() ||
       (!missions.race.gate.empty() && !missions.race.over))return;
    int slots=0;for(auto &c:cars.v)slots+=!c.on;
    if(slots<5)return; // keep room for chases, extraction and mission vehicles
    for(int k:{FIRE,MED,TOW}) {
      if(cooldown[k]>0 || calls[k].state!=FREE)continue;
      int target=-1;uint32_t token=0;vec3 p;float best=72;
      auto select=[&](int i,uint32_t id,vec3 at,float priority){
        float dist=len(hero.p-at);
        if(dist>72 || dist+priority>=best || tagged[k][i]==id+1u || fabsf(at.y-hero.p.y)>9)return;
        best=dist+priority;target=i;token=id;p=at;
      };
      if(k==MED){
        for(int i=0;i<NPC_N;i++){
          auto &n=life.npc[i];
          if(n.on && !n.puppet && (n.rag>=0 || n.mode==Life::M_DOWN || n.limp>4) &&
             n.hp<.86f && n.downT<18 && n.p.y>waterY(n.p.x,n.p.z))
            select(i,n.id,n.p,n.hp>0?-12.f:0.f);
        }
      } else for(auto &w:cars.v){
        if(!w.on || owns(w) || w.p.y<=waterY(w.p.x,w.p.z))continue;
        if(k==FIRE){
          if((w.wrecked?w.smoldering && w.fireT<10:w.health<=0 && w.fireT>.25f))
            select(w.id,w.gen,w.p,0);
        }else if(w.fireT>=11 && (!w.smoldering || w.fireT>=17) && w.fireT<60 &&
                 len(w.v)<1.2f && recoverable(w) && calls[FIRE].shell()!=&w)
          select(w.id,w.gen,w.p,0);
      }
      if(target>=0) {
        send(k,target,token,p);
        if(dispatch>0)return;
      }
    }
  }
  void deploy(Call &u,Vehicle &c){
    vec3 local=c.local(u.site);
    u.side=local.z>0?1.f:-1.f;
    vec3 p;
    bool free=false;
    for(int pass=0;pass<4;pass++) {
      if(pass)u.side=-u.side;
      p=c.at({pass<2?c.s().door.x:-.3f,0,u.side*(c.s().half.z+.59f)});
      float y=W.ground(p.x,p.z,c.p.y+.88f).y;
      if(fabsf(c.p.y-y)>.74f)continue;
      p.y=y;
      if(!Life::blocked(p,.31f) && cars.nearest(p,.36f)<0 && len(hero.p-p)>1.f &&
         !life.crowded(p,.48f)){free=true;break;}
    }
    if(!free)return;
    Look l=StreetCast::dress(u.kind==MED?StreetCast::Care:u.kind==FIRE?StreetCast::Process:StreetCast::Smelter,r);
    l.top=rgb(u.kind==MED?0x057479:u.kind==FIRE?0x31333d:0xc57111);
    l.top2=l.trim=rgb(u.kind==MED?0xd4fff5:u.kind==FIRE?0xffba24:0xffe691);
    l.hat=u.kind==MED?l.top:u.kind==FIRE?rgb(0xd94a13):l.trim;
    l.pants=rgb(0x192333);l.stripes=true;l.shoeT=2;l.hold=0;
    int i=life.hire(l,p,Life::toYaw(u.site-p));
    if(i>=0){
      u.worker=i;u.uniform=life.npc[i].id;
      if(u.kind==TOW && u.shell()){
        Vehicle &w=*u.shell();
        vec3 delta=w.local(c.at({-2.82f,1.98f,0}));
        float x=w.s().half.x+.052f;
        u.towEye={delta.x>0?x:-x,clampf(w.s().cy*.70f,.45f,.69f),clampf(delta.z*.11f,-.41f,.41f)};
        u.approachDir=norm(flat(w.fwd())*(delta.x>0?1.f:-1.f));
      }
      u.phase(WALK);
      c.door=-u.side;
      noiseAt(SX_DOOR,p,.36f);
    }
  }
  static void wait(Vehicle &c) {
    c.in=VehCtl();c.in.hand=true;c.in.brk=1;c.siren=false;
    c.lights|=VL_LEFT|VL_RIGHT;
  }
  // Heading is selected by a short feeler fan. Only ground the selected step.
  static bool walk(Call &u,Life::Npc &n,vec3 goal,float range,float dt){
    vec3 to=flat(goal-n.p);
    float dist=len(to);
    if(dist<=range && fabsf(n.p.y-goal.y)<2.1f){
      n.v={};n.pose=PK_NONE;
      if(dist>.12f)n.yaw=Life::toYaw(to);
      return true;
    }
    // A symmetrical feeler used to pick the opposite detour every time the
    // worker changed heading, leaving them stuck at a parked car or railing.
    if(dist<u.progress-.12f){u.progress=dist;u.stall=0;}else u.stall+=dt;
    u.check-=dt;
    if(u.check<=0) {
      u.check=.105f;
      vec3 previous=norm(flat(n.v));
      n.v={};
      float yaw=Life::toYaw(to),score=-1e6f;
      for(float angle:{0.f,.56f,-.56f,1.05f,-1.05f,1.57f,-1.57f,2.01f,-2.01f}){
        vec3 step=yawDir(yaw+angle*u.side);
        vec3 q=n.p+step*.51f;
        if(cars.nearest(q,.27f)>=0 || Life::blocked(q,.22f) || len(hero.p-q)<.48f)continue;
        float y=W.ground(q.x,q.z,n.p.y+.54f).y;
        if(fabsf(y-n.p.y)>.45f)continue;
        float rank=cosf(angle)+dot(previous,step)*(u.stall>.38f?.74f:.22f);
        if(rank>score){
          score=rank;
          n.v=step*std::min(3.76f,std::min(1.4f+dist*.61f,.67f+std::max(0.f,dist-range)*3.25f));
        }
        if(!angle)break;
      }
    }
    n.pose=len(n.v)>2.1f?PK_RUN:PK_NONE;
    if(len(n.v)>.2f)n.yaw+=wrapPi(Life::toYaw(n.v)-n.yaw)*sat(16*dt);
    n.p+=n.v*dt;
    float y=W.ground(n.p.x,n.p.z,n.p.y+.44f).y;
    if(fabsf(y-n.p.y)<.53f)n.p.y=y;
    return false;
  }
  static vec3 contact(const Call &u,Life::Npc &n){
    if(u.kind==TOW){
      auto *w=u.shell();
      return w?w->at(u.towEye):u.site;
    }
    if(u.kind==MED){
      auto *a=u.patient();
      if(!a)return u.site;
      if(a->rag>=0 || a->mode==Life::M_DOWN){
        Skel k=a->rag>=0?life.rag[a->rag].skel(a->look):clipSkel(a->p,a->yaw,CL_FALLEN,.5f,a->look);
        return k.j[J_CHEST]+vec3{0,.105f,0};
      }
      return a->p+vec3{0,1.18f*a->look.scale,0};
    }
    vec3 across=Life::side(norm(flat(u.site-n.p)));
    return u.site+vec3{0,.64f+.12f*sinf(u.t*3.1f),0}
       +across*(sinf(u.t*2.85f)*.74f);
  }
  static void station(Call &u,Life::Npc &n,vec3 aim){
    n.v={};n.yaw=Life::toYaw(aim-n.p);
    n.pose=RescueMotion::CLINIC+u.kind;
    n.a=0;n.b=0;n.pet=aim;
    u.phase(AID);
  }
  void work(Call &u,Life::Npc &n,float dt){
    n.v={};
    vec3 aim=contact(u,n);
    n.pet=lerpM(n.pet,aim,sat(dt*28));
    n.a=u.t;
    if(u.kind==MED){
      auto *a=u.patient();
      if(!a || len(a->p-n.p)>2.f){
        n.pose=PK_NONE;n.a=n.b=0;u.phase(RETURNING);return;
      }
      // On their feet, a consenting civilian pauses for the check but can
      // still flee a fresh danger. Never interrupt a chase, grab or fight.
      if(Life::up(*a) && !Life::upset(*a) && a->dread<=0){
        a->cool=std::max(a->cool,.72f);
        life.look(*a,n.p+vec3{0,1.42f,0},.52f);
      }
      // A patient already on the ground must not suddenly stand up through
      // the medic halfway through treatment. If interrupted they resume in
      // the ordinary AI on the next ticks.
      if(a->mode==Life::M_DOWN && a->hp>0 && a->rag<0)a->downT=std::min(a->downT,13.93f);
      n.b=a->hp>0 && !a->gored?1.f:0.f;
    }
    if(u.kind==TOW){
      if(auto *w=u.shell();w && len(aim-n.p)<1.32f && u.t>1.56f && W.clear(n.p+vec3{0,.64f,0},aim))
        u.fastened=true;
    }
    if(u.kind==FIRE){
      vec3 nozzle=n.p+vec3{0,1.14f,0}+yawDir(n.yaw)*.52f,focus=n.pet;
      if(RescueMotion::pressure(u.t)>.1f && (u.fxT-=dt)<=0){
        u.fxT=.055f;
        if(!W.clear(nozzle,focus))return;
        fx.burst(focus,{0,1.7f,0},9,1.8f,{.6f,.87f,1},.68f,.03f,Fx::DROP,9.81f,.69f);
        fx.smoke(focus,{0,.86f,0},.68f,.015f,.87f);
      }
      Vehicle *w=u.shell();
      if(!w || !w->wrecked) {
        if(w && u.t<8)return; // don't cancel the explosion or crime attribution
        n.cheer=0;u.phase(RETURNING);return;
      }
      if(u.t>1.3f && w->smoldering && len(focus-nozzle)<13 && W.clear(nozzle,focus)){
        w->smoldering=false;w->lights&=~VL_FIRE;
        Wire::post("Foam crew contains roadside fire",u.site);
      }
    }
    if(u.t<RescueMotion::duration(n.pose))return;
    if(u.kind==MED){
      // A living patient can be stabilised. Never resurrect casualties, hijack a
      // mission character or delete a body under the camera.
      int helped=0;
      for(auto &a:life.folk()){
        if(!a.on || a.puppet || a.hp<=0 || a.gored || a.hp>=.9f || len(a.p-n.p)>4 ||
           !W.clear(n.p+vec3{0,1,0},a.p+vec3{0,.7f,0}))continue;
        a.hp=std::max(a.hp,.90f);a.limp=std::min(a.limp,2.f);a.stun=0;
        if(a.mode==Life::M_DOWN)a.downT=14;
        ++helped;
      }
      Wire::post(helped?"Street trauma team stabilises injured civilian":"Trauma team completes on-site triage",u.site);
    }
    n.cheer=0;n.pose=PK_NONE;n.a=n.b=0;u.phase(RETURNING);
  }

  // Pull from the actual wreck. A soft horizontal constraint is speed limited,
  // breaks away if snagged, and never writes through an old vehicle reference.
  static bool attached(const Vehicle &truck,const Vehicle &w) {
    vec3 l=truck.local(w.p);
    return l.x<-3.3f && l.x>-14 && fabsf(l.z)<7.f && fabsf(l.y)<1.9f &&
      len(w.v)<9 && W.clear(truck.at({-2.8f,1.92f,0}),w.cg());
  }
  void haul(Call &u,Vehicle &c,float dt){
    auto *w=u.shell();
    if(!w || !recoverable(*w))return finish(u);
    if(u.t>.8f && unseen(w->p,27) && len(w->p-hero.p)>25){
      cars.remove(w->id);
      Wire::post("Recovery clears wreck from carriageway",u.site);
      return finish(u);
    }
    if(u.t>17 || len(c.p-w->p)>36)return finish(u);
    if(u.cable && !attached(c,*w))u.cable=false;
    if(!u.cable){
      // A parked shell cannot turn through a solid obstruction. Leave the actual
      // recovery for an unseen moment instead of teleporting through traffic.
      if(u.t<3){wait(c);return;}
      if(u.t>8)return finish(u);
    }else{
      vec3 hitch=c.at({-3.54f-w->s().half.x,0,0});
      vec3 pull=flat(hitch-w->p);
      if(len(pull)>8.5f || len(hero.p-w->p)<3.2f || len(hero.p-hitch)<3.2f ||
         cars.nearest(w->p+norm(pull)*1.3f,.87f,[&](const Vehicle &v){return v.id!=c.id && v.id!=w->id;})>=0){
        u.cable=false;wait(c);return;
      }
      w->mode=VM_SIM;w->idle=0;
      vec3 desired=slower(flat(c.v)+pull*1.35f,6.8f);
      w->v+=slower(desired-flat(w->v),12.8f*dt);
      vec3 nose=c.fwd();if(dot(w->fwd(),nose)<0)nose=-nose;
      float angle=wrapPi(Life::toYaw(nose)-w->yaw());
      if(w->up().y>.75f)w->w.y=damp(w->w.y,clampf(-angle*1.9f,-1,1),4,dt);
    }
    c.in=u.pilot.drive(c,u.exit,{},5.2f,false,dt);
  }
  // No crowd injection. A few people on the pavement notice the siren.
  // At the cordon a free walker may stop to watch or film from where they
  // already are. Normal danger responses can interrupt either at any time.
  static void bystanders(Call &u,const Vehicle &c,float dt){
    if((u.watchT-=dt)>0 || !u.active() || len2(c.p-hero.p)>44*44)return;
    u.watchT=.67f;
    bool arrived=u.state==WALK || u.state==AID;
    if(arrived && u.witnesses>=2)return;
    vec3 at=arrived?u.site+vec3{0,.74f,0}:c.cg();
    int glances=0;
    for(auto &n:life.folk()){
      if(!n.on || n.puppet || n.mode!=Life::M_WALK || n.rag>=0 || n.link<0 ||
         n.mate>=0 || n.vendor || n.jog || n.post>=0 || n.site>=0 || n.car>=0 ||
         n.limp>0 || n.eyeT>0 || n.dread>0 || n.cool>0 || n.stun>0 || n.sayT>0 ||
         n.hp<.9f || n.phone>0 || n.cheer>0 || n.hypeT>0 || n.want<=0)continue;
      auto &link=life.at(n.link);
      if(link.kind!=WalkNet::SIDE && link.kind!=WalkNet::PLAZA)continue;
      vec3 delta=at-n.p;
      float d=len(delta);
      if(d<5 || d>16 || fabsf(delta.y)>2.7f ||
         dot(yawDir(n.yaw),delta)<-.25f*d || !W.clear(n.p+vec3{0,1.52f,0},at))continue;
      if(arrived && !n.hold && !n.kit && !n.look.hold && u.witnesses<2 &&
         d>(u.kind==FIRE?9:5) && len2(c.p-n.p)>25 && len2(n.p-hero.p)>9 &&
         !StreetCast::occupied(n.look) && cars.nearest(n.p,1.1f)<0){
        n.mode=Life::M_GAWK;n.t=0;n.goal=n.p;
        n.fuss=2.8f+.43f*(n.id%7);
        n.act=u.witnesses++?Life::AC_NONE:Life::AC_PHOTO;
        n.lines=&L_LOOK;
        life.look(n,at,n.fuss);
        return;
      }
      life.look(n,at,.81f);
      if(++glances>=3)return;
    }
  }

  // The pursuit pilot may ordinarily push through crowds. A service unit
  // instead yields if a pedestrian is predicted to cross its braking path.
  static void yieldToPeople(Call &u,Vehicle &c,float dt){
    const float speed=dot(c.v,c.fwd());
    if(speed<.35f){u.brake=false;u.brakeT=0;return;}
    u.brakeT-=dt;
    if(u.brakeT<=0){
      u.brakeT=.077f;
      const float stop=c.s().half.x+.74f+speed*(.145f+speed*.081f);
      auto unsafe=[&](vec3 at,vec3 velocity){
        vec3 rel=c.local(at);
        if(fabsf(rel.y)>1.9f || rel.x<.18f || rel.x>stop+3)return false;
        vec3 predicted=c.local(at+velocity*clampf((rel.x-c.s().half.x)/speed,0,.81f));
        return predicted.x<stop && fabsf(predicted.z)<c.s().half.z+.41f;
      };
      u.brake=!hero.riding() && unsafe(hero.p,hero.v);
      for(auto &n:life.folk()){
        if(u.brake)break;
        if(!n.on || len2(n.p-c.p)>(stop+4)*(stop+4))continue;
        if(unsafe(n.p,n.rag>=0?vec3{}:n.v))u.brake=true;
      }
    }
    if(u.brake){c.in.thr=0;c.in.brk=1;}
  }

  static void raiseMast(Call &u,const Vehicle &c){
    vec3 foot=c.at(ServiceMast::anchor(u.kind));
    u.mast=true;
    for(float side:{-.84f,0.f,.84f}){
      vec3 p=foot+c.right()*side;
      if(!W.clear(p,p+c.up()*1.41f))u.mast=false;
    }
    // Point away from the work area. For a centred incident on the lane
    // favour the side with a full-width clear shoulder.
    float hazard=c.local(u.site).z;
    u.divert=hazard<0?1.f:-1.f;
    auto clear=[&](float side){
      vec3 p=c.p+c.right()*(3.52f*side);
      return !Life::blocked(p,1.05f) && cars.nearest(p,1.21f)<0 &&
             fabsf(W.ground(p.x,p.z,c.p.y+.8f).y-c.p.y)<.22f;
    };
    if(fabsf(hazard)<.85f && !clear(u.divert) && clear(-u.divert))u.divert=-u.divert;
  }
  void advance(Call &u,float dt){
    Vehicle *v=u.vehicle();
    if(!v || claimed(*v) || v->driver!=DR_CIVIL || v->health<.14f ||
       v->wrecked || v->up().y<.56f || len(hero.p-v->p)>161)return finish(u);
    Vehicle &c=*v;
    u.age+=dt;u.t+=dt;
    if(u.age>62)return finish(u);
    if(u.state==HAUL)return haul(u,c,dt);
    if(u.active()){
      if(u.kind==MED){
        if(auto *p=u.patient()){
          if(len(p->p-u.site)<17)u.site=p->p;
        }else return finish(u);
      }else{
        Vehicle *w=u.shell();
        if(!w || (u.kind==TOW && !recoverable(*w)) || len(w->p-u.site)>24)return finish(u);
        u.site=w->p;
      }
    }
    bystanders(u,c,dt);
    float d=len(c.p-u.site);
    if(u.state==INBOUND) {
      // Dispatch follows a limping casualty or a rolling, burning car to a
      // new safe pull-off instead of circling the original, now empty lane.
      if(u.kind!=TOW && (u.check-=dt)<=0){
        u.check=1.f;
        if(len2(u.site-u.routed)>5*5 && len2(c.p-u.site)>14*14)stage(u,c.p,c.fwd());
      }
      float limit=u.kind==FIRE?13.5f:u.kind==MED?7.f:11.f;
      bool near=u.kind==TOW?(len(c.p-u.stop)<3 || (u.shell() && attached(c,*u.shell()) && d<limit)):d<limit;
      u.still=len(c.v)<1.3f?u.still+dt:0;
      if(u.t>25 || u.pilot.jams>4)return finish(u);
      // A stalled tender can deploy its hose through a traffic queue.
      // Keep the truck in the lane and finish the approach on foot.
      bool blocked=u.kind==FIRE && d<45 && (u.still>.51f || (d<32 && u.pilot.jams>0));
      if((near || blocked || (d<19 && u.still>.65f) || (d<22 && len(c.p-u.stop)<3)) &&
         fabsf(c.p.y-u.site.y)<2.7f && W.clear(c.cg(),u.site+vec3{0,.95f,0})){
        u.phase(ARRIVE);wait(c);return;
      }
      c.in=u.pilot.drive(c,u.stop,{},std::min(u.kind==TOW?13.f:17.f,4.2f+.31f*d),true,dt);
      // If the target is down in the lane, brake before the bumper reaches
      // them. The generic driver avoids pedestrians only when upright.
      if(u.kind==MED && len2(c.v)>1){
        vec3 rel=c.local(u.site);
        if(rel.x>0 && rel.x<c.s().half.x+2.6f+len2(c.v)*.102f && fabsf(rel.z)<1.86f) {
          c.in.thr=0;c.in.brk=1;
        }
      }
      yieldToPeople(u,c,dt);
      if(u.t>14)c.siren=false;
      return;
    }
    wait(c);
    if(d>(u.kind==FIRE?48:25))return finish(u);
    if(u.mast)u.lift=sat(u.lift+dt*(u.state==RETURNING?-1.15f:.87f));
    if(u.state==ARRIVE){
      if(u.t>8.f)return finish(u);
      if(u.kind==FIRE && u.shell() && !u.shell()->wrecked)return;
      if(len(c.v)<.38f && u.t>.38f && (u.check-=dt)<=0) {
        u.check=.33f;
        if(!u.mast)raiseMast(u,c);
        deploy(u,c);
      }
      return;
    }
    Life::Npc *n=u.crew();
    if(!n || n->hp<=0 || n->rag>=0 || n->mode!=Life::M_PUPPET || len(c.v)>2.6f)return finish(u);
    c.door=-u.side*(u.state==WALK?smooth(.91f,.13f,u.t):0.f);
    if(u.state==WALK){
      if(u.t>(u.kind==FIRE?18.f:10.f))return finish(u);
      vec3 aim=contact(u,*n),goal=u.site;
      // Stay in the tender's lee if the hose already has a clear throw.
      // Walking out into the next lane before opening the nozzle needlessly
      // exposes a braced crew to passing traffic. The pressure and 13 m
      // contact checks in work() still govern every actual extinguishment.
      float reach=8.f;
      if(u.kind==FIRE && len2(n->p-goal)<=11.65f*11.65f){
        const vec3 nozzle=n->p+vec3{0,1.14f,0}+norm(flat(aim-n->p))*.52f;
        const vec3 ray=aim-nozzle;
        int obstruction=-1;
        const float distance=len(ray);
        if(distance>.01f && W.clear(nozzle,aim) &&
           (carsRay(nozzle,ray/distance,distance,&obstruction)>=distance || obstruction==u.target))
          reach=11.65f;
      }
      if(u.kind==TOW){
        goal=aim+u.approachDir*(n->look.scale*.56f);reach=.16f;
      }else if(u.kind==MED){
        goal=aim;reach=.625f*n->look.scale;
        if(aim.y-u.site.y<.62f){
          if(len(u.approachDir)<.5f || u.stall>.84f){
            vec3 side=Life::side(norm(flat(aim-u.site)));
            if(len2(side)<.5f)side=norm(flat(n->p-aim));
            if(dot(side,n->p-aim)<0)side=-side;
            if(u.stall>.84f){side=-u.approachDir;u.stall=0;u.progress=1e6f;}
            // A wall or vehicle may block one side of the chest. Try the
            // opposite knee and the two diagonals before giving up access.
            u.approachDir=side;
            for(float angle:{0.f,.67f,-.67f,PI,PI+.67f,PI-.67f}){
              vec3 direction=yawDir(Life::toYaw(side)+angle);
              vec3 place=aim+direction*(.575f*n->look.scale);
              place.y=W.ground(place.x,place.z,u.site.y+.45f).y;
              if(fabsf(place.y-u.site.y)>.39f || Life::blocked(place,.26f) ||
                 cars.nearest(place,.28f)>=0 || len2(hero.p-place)<.49f*.49f)continue;
              u.approachDir=direction;
              break;
            }
          }
          goal=aim+u.approachDir*(.575f*n->look.scale);reach=.124f;
        }
      }
      if(walk(u,*n,goal,reach,dt) && W.clear(n->p+vec3{0,1,0},aim))station(u,*n,aim);
    }else if(u.state==AID){
      if(u.t>11.f)return finish(u);
      work(u,*n,dt);
    }else if(u.state==RETURNING){
      vec3 door=c.at({c.s().door.x,0,u.side*(c.s().half.z+.59f)});
      if(len(n->p-door)<1.9f)c.door=-u.side;
      if(u.t>(u.kind==FIRE?21.f:11.f))return finish(u);
      if(!walk(u,*n,door,.59f,dt) || u.lift>.03f)return;
      dismount(u,true);noiseAt(SX_DOOR,c.p,.35f);c.door=0;
      if(u.kind!=TOW)return finish(u);
      u.phase(HAUL);
      u.cable=u.fastened && u.shell() && attached(c,*u.shell());
      u.pilot.reset();u.pilot.warp=false;
      u.exit=c.p+c.fwd()*56.f;
      float s=0;int l=gMap.nearest(u.exit,&s,c.fwd(),true,24);
      if(l>=0)u.exit=gMap.at(l,s);
    }
  }
  void step(float dt){
    for(auto &q:calls)if(q.state!=FREE)advance(q,dt);
    for(float &t:cooldown)t=std::max(0.f,t-dt);
    dispatch=std::max(0.f,dispatch-dt);
    if((survey-=dt)<=0){survey=.46f;if(dispatch<=0)scan();}
  }

  void draw(MB &b,const Snap &s,const View &v)const{
    Finish restore=b.st;
    for(auto &u:calls){
      if(u.state==FREE || len(u.site-v.eye)>75)continue;
      auto &c=s.veh_[u.car];
      if(c.kind<0 || c.gen!=u.gen)continue;
      vec3 mount=c.p+qrot(c.q,{-2.82f,1.98f,0});
      if(u.lift>0 && u.state!=HAUL)
        ServiceMast::draw(b,c,u.kind,s.t,u.lift,u.divert,u.site+vec3{0,.72f,0},v.eye);
      if(u.kind==TOW && u.fastened && u.shell() && (u.state!=HAUL || u.cable)){
        const auto &w=s.veh_[u.target];
        if(w.kind<0 || w.gen!=u.token)continue;
        float slack=u.state==HAUL?smooth(.91f,0,u.t):.96f;
        FieldTools::cable(b,mount,w.p+qrot(w.q,u.towEye),slack);
      }
      auto *worker=u.crew();
      if(!worker || u.state< WALK || u.state>RETURNING)continue;
      auto &n=s.npc[u.worker];if(n.id!=u.uniform || n.pose==PK_RAGDOLL)continue;
      vec3 f=yawDir(n.yaw);
      auto pose=npcSkel(n,worker->look,s);
      ServiceMast::bands(b,u.kind,pose,v.eye);
      vec3 p=pose.j[J_HAR]+f*.047f;
      if(u.kind==TOW && !u.fastened && u.state<=AID && u.shell()){
        auto &w=s.veh_[u.target];
        if(w.kind<0 || w.gen!=u.token)continue;
        vec3 end=w.p+qrot(w.q,u.towEye);
        float st=u.state==AID?smooth(.77f,1.53f,n.a):0;
        FieldTools::cable(b,mount,lerpM(p,end,st),.93f);
      }else if(u.kind==FIRE){
        vec3 coupler=c.p+qrot(c.q,{-.49f,.815f,u.side*1.13f});
        FieldTools::nozzle(b,coupler,p,pose.j[J_HAL],n.pose==RescueMotion::HOSE?n.pet:u.site,n);
      }else if(u.kind==MED){
        FieldTools::medic(b,n,pose,n.p,n.pose==RescueMotion::CLINIC?n.a:0.f);
      }
    }
    b.st=restore;
  }
};
static Responders responders;
