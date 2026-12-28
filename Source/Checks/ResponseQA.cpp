// Start via CheckResponse.py in an empty APPDATA root. No message loop,
// sound device or on-screen rendering. Use the same physical pilot, contact
// solver, live streets, response state machines and damage as the game.
#include "halcyon/Edition.inc"
#ifdef far
#undef far
#endif
namespace HAL {
static int responseFailures=0;
static void checkResponse(bool ok,const char *label){
  if(!ok){fprintf(stderr,"FAIL %s\n",label);++responseFailures;fflush(stderr);}
}
static void checkMotion() {
  // Both body types, several statures, low and high service targets. Keep
  // bone lengths, verify the kneel transfers weight to the ground and make
  // sure neither wrist teleports between 120 Hz animation samples.
  for(int id:{RescueMotion::CLINIC,RescueMotion::HOSE,RescueMotion::WINCH}){
    float reachError=0,perTick=0,minKnee=4,maxKnee=0,minBoot=4;
    for(bool female:{false,true})for(float scale:{.89f,1.f,1.12f}){
      Look l;l.scale=scale;l.fem=female;
      NpcS n;n.yaw=.33f;n.pose=id;n.b=1;n.id=14;
      n.pet=yawDir(n.yaw)*(id==RescueMotion::HOSE?7.f:.61f*scale);
      n.pet.y=id==RescueMotion::CLINIC?.33f:.61f;
      Skel last;
      for(int tick=0;tick*DT<RescueMotion::duration(id);++tick){
        n.a=tick*DT;
        auto body=RescueMotion::pose(n,l,n.a);
        auto *j=body.j;
        for(int p:{J_SHL,J_SHR,J_HIPL,J_HIPR}){
          float a=p<J_HIPL?UARM:THIGH,b=p<J_HIPL?FARM:SHIN;
          reachError=std::max(reachError,fabsf(len(j[p+1]-j[p])-a*scale));
          reachError=std::max(reachError,fabsf(len(j[p+2]-j[p+1])-b*scale));
        }
        for(int p:{J_HAL,J_HAR,J_KNR,J_KNL})if(tick)
          perTick=std::max(perTick,len(j[p]-last.j[p]));
        minKnee=std::min(minKnee,j[J_KNR].y/scale);
        if(n.a>1 && n.a<2.8f)maxKnee=std::max(maxKnee,j[J_KNR].y/scale);
        minBoot=std::min(minBoot,std::min(j[J_SOL].y,j[J_SOR].y));
        last=body;
      }
    }
    fprintf(stderr,"MOTION %d bone %.5f step %.4f knee %.4f/%.4f boot %.4f\n",id,reachError,perTick,minKnee,maxKnee,minBoot);
    checkResponse(reachError<.003f && perTick<.12f,"skeletal reach and continuity");
    checkResponse(minBoot>-.02f && minKnee>.01f && (id==RescueMotion::HOSE || maxKnee<.172f),"planted boots and kneeling");
  }
}
static void cleanScene(){
  responders.reset();
  for(auto &a:traffic.ag){a.car=-1;a.on=false;}
  for(auto &p:traffic.spot)p.car=-1;
  for(auto &c:cars.v){c.on=false;traffic.slot[c.id]=0;}
  for(int i=0;i<NPC_N;i++)if(life.npc[i].on)life.drop(i);
  traffic.stray.clear();Wire::feed.clear();
}
static void photoResponse(int type,Vehicle &c,vec3 site,bool atWork,int close=0){
  if(!getenv("RESPONSE_VIEWS"))return;
  constexpr int w=1280,h=720;
  static auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
  std::vector<unsigned char> photo(w*h*4);
  game.photo.on=true;game.photo.guides=false;
  static const Snap blank;
  auto &s=game.shown;s=blank;s.t=gTime;s.hour=gEnv.hour;
  cars.write(s);life.write(s);s.veh=c.id;
  vec3 target=c.p+vec3{0,c.s().cy*.99f,0};
  float scale=c.s().half.x*2.9f;
  View v{};v.shot=7201+type*2+int(atWork);v.fov=.58f;
  v.at=atWork?lerpM(target,site+vec3{0,.82f,0},.52f):target;
  v.eye=atWork?v.at+norm(cross(site-c.p,{0,1,0})+vec3{0,.33f*len(site-c.p),0})*
       (scale+len(site-c.p)*.78f):target+(c.fwd()*.68f+vec3{0,.171f,0}+c.right()*.78f)*scale;
  if(close){
    auto &call=responders.calls[type];
    if(close==3){
      v.at=lerpM(c.p,site,.54f)+vec3{0,.92f,0};
      v.eye=v.at+c.right()*13.f+vec3{0,3.8f,0};
    }else{
      auto *a=call.crew();if(!a)return;
      vec3 f=yawDir(a->yaw),side=Life::side(f)*(close==1?1.f:-1.f);
      v.at=a->p+f*.42f+vec3{0,type==1?.96f:.61f,0};
      v.eye=v.at+side*2.85f+f*(type==2?-.58f:.61f)+vec3{0,1.05f,0};
    }
    v.shot=7300+type*10+close;
  }
  for(int j=0;j<6;j++)game.draw(v,1.f/60,dest.fb,w,h,1);
  char fn[80];snprintf(fn,sizeof(fn),"%s-%d.rgba",close==4?"approach":close==3?"tow":close==2?"inspect":close==1?"hands":atWork?"scene":"rig",type);
  glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
  FILE *f=fopen(fn,"wb");if(!f)std::_Exit(85);fwrite(photo.data(),1,photo.size(),f);fclose(f);
  checkResponse(glGetError()==GL_NO_ERROR,"scene render");
  game.photo.on=false;
}
static void scenario(int kind,vec3 at,float yaw,bool view){
  using namespace RescueRig;
  cleanScene();
  auto &call=responders.calls[kind];
  int target=0;
  if(kind==MED){
    auto &n=life.npc[target];n=Life::Npc();n.on=true;n.id=++life.ids;n.p=at;
    n.look=StreetCast::dress(StreetCast::Visitor,responders.r);n.lk=gWardrobe.put(n.look);
    n.mode=Life::M_DOWN;n.hp=.39f;n.limp=9;
  }else{
    target=cars.spawn(VK_COMPACT,at,yaw,VM_PARKED);
    auto &w=cars.v[target];w.wreck();w.smoldering=kind==FIRE;w.fireT=kind==TOW?18.f:0;
  }
  int last=-1,seen=0;float travel=0,pull=0;
  bool work=false,done=false,hook=false,walking=false,close=false,towing=false,walkShot=false;
  vec3 begin;
  for(int j=0;j<64*120;j++){
    if(!(j%120))plat::pump();
    gTime+=DT;gEvents.flip();
    responders.step(DT);cars.step(DT);
    if(auto *n=call.crew())life.person(call.worker,DT,false);
    if(call.state==Responders::FREE && j>120)break;
    auto *c=call.vehicle();
    if(!c)continue;
    if(last==-1){
      begin=c->p;
      checkResponse(unit(c->kind,c->col)==kind,"deployed rig");
      checkResponse(c->siren==(kind!=TOW) && c->lights&BEACON,"dispatch lights and siren");
      checkResponse(responders.owns(*c),"exclusive ownership");
    }
    travel=std::max(travel,len(c->p-begin));
    if(last!=call.state){
      last=call.state;seen|=1<<last;
      fprintf(stderr,"%d : %.2f phase %d at %.1f %.1f y%.2f to site %.1f m, speed %.1f m/s\n",kind,j*DT,last,
        c->p.x,c->p.z,c->p.y,len(c->p-at),len(c->v));fflush(stderr);
      if(call.state==Responders::ARRIVE && view)photoResponse(kind,*c,at,false);
    }
    if(call.state==Responders::WALK && call.t>.36f && !walkShot && view){
      walkShot=true;photoResponse(kind,*c,at,true,4);
    }
    if(call.state==Responders::AID && call.t>1.19f && !work){
      work=true;
      checkResponse(!c->siren && call.crew(),"parked with a crew");
      if(view){photoResponse(kind,*c,at,true);photoResponse(kind,*c,at,true,1);}
    }
    if(call.state==Responders::AID && call.t>2.43f && !close){
      close=true;if(view)photoResponse(kind,*c,at,true,2);
    }
    if(call.state==Responders::HAUL){
      hook|=call.cable;pull=std::max(pull,len(cars.v[target].p-at));
      if(!towing && call.t>2.1f){
        towing=true;
        if(view)photoResponse(kind,*c,cars.v[target].p,true,3);
      }
      if(!walking){
        walking=true;vec3 p=c->local(cars.v[target].p);
        fprintf(stderr,"HITCH x%.2f z%.2f distance %.2f\n",p.x,p.z,len(p));
      }
      if(call.t>4.5f){
        hero.look=norm(hero.p-cars.v[target].p);hero.p+=hero.look*DT*8.f;
      }
    }
    if(call.state==Responders::RETURNING && !done){
      if(kind==MED)checkResponse(life.npc[target].hp>=.8f,"triage");
      if(kind==FIRE)checkResponse(!cars.v[target].smoldering && cars.v[target].wrecked,"extinguished, still a wreck");
      done=true;
    }
  }
  fprintf(stderr,"SERVICE %d completed %d flags %d travel %.1f m cable %d tow %.2f m\n",kind,int(done),seen,travel,int(hook),pull);
  checkResponse(travel>20 && work && done,"physical arrival, intervention and return");
  checkResponse(call.state==Responders::FREE && !call.crew(),"crew and vehicle released");
  if(kind==TOW){
    checkResponse(!cars.v[target].on,"wreck clearance");
    checkResponse(hook && pull>2.f,"physical tow cable");
  }
  for(auto &q:cars.v)if(q.on && unit(q.kind,q.col)==kind)checkResponse(!q.siren && !q.mission && !(q.lights&BEACON),"idle cleanup");
}
static void verifyGuards(vec3 at) {
  cleanScene();
  auto &w=cars.v[cars.spawn(VK_COMPACT,at,0,VM_PARKED)];
  w.wreck();w.fireT=18.f;
  w.mission=true;responders.scan();
  checkResponse(!responders.calls[RescueRig::TOW].active(),"protected mission car");
  w.mission=false;w.stolen=true;responders.scan();
  checkResponse(!responders.calls[RescueRig::TOW].active(),"protected stolen car");
  w.stolen=false;responders.scan();
  auto &u=responders.calls[RescueRig::TOW];
  checkResponse(u.active(),"dispatch on ordinary wreck");
  if(auto *c=u.vehicle()){
    c->driver=DR_PLAYER;c->stolen=true;
    responders.step(DT);
    checkResponse(!u.active() && c->on && c->driver==DR_PLAYER && !c->mission,"claimed rescue truck");
    responders.reset();responders.scan();
    checkResponse(u.active(),"repeat dispatch");
    auto *other=u.vehicle();
    ++w.gen;w.mission=true;responders.step(DT);
    checkResponse(!u.active() && w.on && w.mission && (!other || !responders.owns(*other)),"generation guard");
  }
  cleanScene();
}
static void integration(vec3 site){
  cleanScene();
  hero.p=hDoorstep;hero.look={1,0,0};
  player.toFoot(hDoorstep,0);player.ground=true;player.fadeT=0;
  mcam.yaw=cam.yaw=hero.yaw=0;LC::restore(0,false);
  traffic.last={1e6f,0,0};
  auto &w=cars.v[cars.spawn(VK_COMPACT,site,0,VM_PARKED)];
  w.wreck();w.smoldering=true;w.fireT=0;
  bool arrived=false,covered=false;
  auto &call=responders.calls[RescueRig::FIRE];
  unsigned dispatched=0;
  int phase=-1,rig=-1;
  for(int j=0;j<20*120;j++){
    if(!(j%120))plat::pump();
    game.tick(false);
    if(call.active()){
      if(!dispatched){dispatched=call.gen;rig=call.car;Chrome::rig.scan=6;}
      if(j%120==0 || phase!=call.state){
        phase=call.state;
        auto &c=cars.v[rig];auto *a=call.crew();vec3 p=a?a->p:c.p;
        fprintf(stderr,"CITY %5.2f phase %d rig x%.1f z%.1f dist %.1f speed %.1f health %.2f brake %.2f jams %d worker x%.1f z%.1f target x%.1f z%.1f\n",j*DT,phase,c.p.x,c.p.z,len(c.p-call.site),len(c.v),c.health,c.in.brk,call.pilot.jams,p.x,p.z,call.site.x,call.site.z);
        fflush(stderr);
      }
      arrived|=call.state==Responders::AID;
      covered|=call.flagged;
    }else if(dispatched){
      auto &c=cars.v[rig];
      fprintf(stderr,"CITY finished %5.2f phase %d on %d health %.2f speed %.1f driver %d wreck %d gen %u\n",j*DT,call.state,c.on,c.health,len(c.v),c.driver,w.on,w.gen);
      break;
    }
  }
  fprintf(stderr,"CITY dispatch %u, incident filed %d, arrival %d, extinguisher %d\n",dispatched,covered,arrived,!w.smoldering);
  checkResponse(dispatched>0 && covered,"full city dispatch and Chrome reporting");
  checkResponse(arrived && !w.smoldering,"full city arrival and fire containment in traffic");
  cleanScene();
}
}
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!fopen("response.qa","r"))return 84;
  if(!VO::init())return 91;
  checkMotion();fflush(stderr);
  quickFloats();plat::open("Dispatch offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  LC::restore(0,false);police.clear();speechBus::clear();
  R.quality=1;R.outputMode=0;R.headroom=1;
  gEnv.hour=22.3f;gEnv.wet=.76f;hero.heat=0;
  W.stream(hDoorstep,{},true);player.toFoot(hDoorstep,0);player.ground=true;player.fadeT=0;
  hero.hp=1;hero.armor=1;hero.look={1,0,0};hero.heat=0;
  float s=0;vec3 d;
  int lane=gMap.nearest(hDoorstep,&s);if(lane<0)return 88;
  vec3 site=gMap.at(lane,s,&d);
  fprintf(stderr,"TEST %.2f %.2f %.2f   lane %d   heading %.2f %.2f\n",site.x,site.y,site.z,lane,d.x,d.z);
  verifyGuards(site);
  for(int k=0;k<3;k++){
    hero.p=hDoorstep;hero.look={1,0,0};
    scenario(k,site,Life::toYaw(d),true);
  }
  integration(site);
  fprintf(stderr,"DISPATCH %s  failures %d\n",responseFailures?"FAILED":"PASS",responseFailures);
  fflush(stderr);std::_Exit(responseFailures?77:0);
}
