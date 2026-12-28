// On-duty street stops. A pedestrian keeps their live slot, wardrobe, position,
// collision and damage responses throughout. Never write into a recycled slot.
// Included in HAL after career/Watch.inc.
namespace NW { namespace Stop {
constexpr vec3 up{0,1,0};
constexpr float reach=1.76f, tackleRange=3.35f, taserRange=10.95f;
constexpr float holdTime=.56f, friskTime=1.60f, cuffTime=1.22f;
enum Stage {Idle, Hands, Tackling, Shock, Frisk, Cuff, Rising};
struct Ref {
 int slot=-1,id=-1,originalKit=0;
 Life::Npc *get()const{
   if(slot<0||slot>=NPC_N)return nullptr;
   auto &n=life.npc[slot];
   return n.on&&n.id==id?&n:nullptr;
 }
 Life::Npc *held()const{
   auto *n=get();
   return n&&n->puppet&&n->mode==Life::M_PUPPET&&n->pose==detainedPose&&n->rag<0&&n->hp>0?n:nullptr;
 }
 void free(bool booked=false)const{
   auto *n=get();
   if(!n||!n->puppet||n->pose!=detainedPose)return;
   if(booked&&held()){life.drop(slot);return;}
   n->puppet=false;
   n->pose=PK_NONE;
   if(n->rag<0&&n->mode==Life::M_PUPPET){
     n->v={};n->sp=n->react=0;n->kit=originalKit;
     if(gEnv.rain<.10f)n->kit&=~KT_UMBRELLA;
     life.resume(*n);
   }
 }
};
struct Encounter {
 Ref person;
 Beat::Spear::Fall fall{};
 Stage stage=Idle;
 float time=0,age=0,hold=0,blind=0,impact=.25f;
 bool pressed=false,searched=false,assault=false,knelt=false,force=false;
 int finding=0;
 void enter(Stage next){stage=next;time=hold=0;pressed=false;}
} static stop;
enum Transfer {Free,Requested,Arriving,Fetching,Walking,Boarding,Leaving};
struct Handoff {
 Ref person;Actor escort{};Beat::Unit unit{};Look passenger{};
 float t=0,age=0,side=0;
 vec3 curb{},door{},boardStart{},waypoint{};
 bool detour=false,prone=false;
 Transfer phase=Free;bool mission=false;
 void enter(Transfer next){phase=next;age=0;}
} static pickup[4];
static void retire(Handoff &);
static Ref selected;
static int recently=-1;
static float ignore=0;
struct Shoulder {
 int id=-1;
 float weight=0,side=1;
 vec3 center{};
} static angle;
bool busy(){return stop.stage!=Idle;}
int focus(){return busy()?stop.person.slot:selected.slot;}
float progress(){
 if(stop.stage==Frisk)return sat(stop.time/friskTime);
 if(stop.stage==Cuff)return sat(stop.time/cuffTime);
 return stop.pressed?sat(stop.hold/holdTime):0.f;
}
static void reset(){
 if(busy()){recently=stop.person.id;ignore=1.45f;}
 stop.person.free();stop={};selected={};
}
void releaseActive(){reset();angle={};}
void clear(){
 reset();recently=-1;ignore=0;angle={};
 for(auto &q:pickup)retire(q);
}
static bool line(vec3 from,vec3 to){
 auto a=from+up*1.21f,b=to+up*1.13f;
 if(!W.clear(a,b))return false;
 float l=len(b-a);
 return l<.47f||carsRay(a,(b-a)/l,l,nullptr)>l-.14f;
}
static bool eligible(const Life::Npc &n){
 return Life::up(n)&&n.hp>0&&!n.puppet&&n.mode!=Life::M_PUPPET&&!n.gone&&!n.gored&&n.lk>=0&&n.look.lcRole<0;
}
// Strict enough to pick one person out of a crowd with the camera. Prefer
// the previous selection until another person is clearly closer to the axis.
static Ref acquire(bool aim){
 if(Beat::shift.run.transferring||nearDoor()>=0||!player.ground||player.act!=Player::A_MOVE)return {};
 auto f=Beat::forward(hero.look);
 float best=1e5f;Ref pick;
 for(int i=0;i<NPC_N;i++){
   auto &n=life.npc[i];if(!eligible(n)||(n.id==recently&&ignore>0))continue;
   vec3 delta=n.p-hero.p;
   float gap=len(delta);
   if(gap>(aim?taserRange:3.85f)||fabsf(delta.y)>1.18f)continue;
   float dotF=dot(f,Beat::forward(delta));
   if(dotF<(gap>3.85f?.96f:gap>1.55f?.74f:.30f))continue;
   float score=gap*.41f+(1-dotF)*7.4f-(selected.id==n.id?.17f:0.f);
   if(score>=best||!line(hero.p,n.p))continue;
   best=score;pick={i,n.id,n.kit};
 }
 // Protect the live call. Stop a bystander only when they are the clearer
 // target, even on a packed sidewalk.
 const auto &q=Beat::shift.run;
 if(q.job&&q.arrived&&!q.done){
   for(auto &a:q.perp)if(a.exposed()){
     vec3 d=a.man.p-hero.p;
     float l=len(d),alignment=dot(f,Beat::forward(d));
     if(l<2.8f||(l<5.4f&&alignment>.47f)||(l<13&&alignment>.77f&&a.dangerous()))return {};
   }
 }
 return pick;
}
// An ID produces the same result on a repeat stop. No free-merit loop for
// stopping, releasing and stopping the same citizen. Actual assault takes precedence.
static int evidence(int id){
 uint32_t h=uint32_t(id)*2654435761u+0x6821e402u;
 h^=h>>15;h*=2246822519u;h^=h>>13;
 return h%100u<28u?1+int(h/100u%5):0;
}
static const char *finding(int id){
 static const char *const result[]={"No warrant or illegal items","Stolen access card","Unlicensed pistol","Open arrest warrant","Counterfeit chips","Stolen cyberware","Assault witnessed"};
 return result[std::clamp(id,0,6)];
}
static void take(Ref who,Life::Npc &n){
 noteT=0;
 stop={};stop.person=who;stop.assault=n.mode==Life::M_FIGHT;
 stop.finding=stop.assault?6:evidence(who.id);
 if(n.mode==Life::M_SIT)life.unseat(n);
 life.part(who.slot);if(!n.vendor)life.leave(n);
 n.puppet=true;n.mode=Life::M_PUPPET;n.pose=detainedPose;
 n.focus=n.focusId=n.pal=-1;n.act=Life::AC_NONE;
 n.v={};n.sp=n.t=n.a=n.b=n.react=n.cheer=n.clap=n.cheerPose=n.clapPose=n.stun=n.phone=n.talk=n.gaze=n.dread=n.sayT=n.hype=n.hypeT=0;
 n.hold=HD_NONE;n.kit&=~KT_UMBRELLA;n.say=nullptr;
 stop.enter(Hands);
}
static void warnForce(){
 stop.force=true;
 if(stop.assault)return;
 conduct(-2);save();notice("Unnecessary force   /   Trust -6",2.5f);
 Beat::shift.say(partner()?102:118);
}
static bool moveOnFoot(vec3 &p,vec3 step){
 vec3 q=p+step;
 if(!W.clear(p+up*.82f,q+up*.82f)||Life::blocked(q,.22f))return false;
 float y=W.ground(q.x,q.z,p.y+.44f).y;
 if(fabsf(y-p.y)>.33f||y<waterY(q.x,q.z)-.04f)return false;
 q.y=y;p=q;return true;
}
// A road on the far side of the block may look close but leave the escort
// facing a wall. Check the actual walk from the passenger door, both ways.
static bool clearWalk(vec3 a,vec3 b){
 if(!W.clear(a+up*.82f,b+up*.82f))return false;
 int samples=std::max(1,int(len(b-a)*1.8f));
 for(int i=1;i<samples;++i)
   if(Life::blocked(lerpM(a,b,float(i)/float(samples)),.24f))return false;
 return true;
}
static bool escortRoute(vec3 a,vec3 b,vec3 &via,bool &bend){
 bend=false;
 if(clearWalk(a,b))return true;
 vec3 r=Life::side(Beat::forward(b-a));
 for(float offset:{1.65f,-1.65f,3.8f,-3.8f,6.f,-6.f}){
   vec3 mid=(a+b)*.5f+r*offset;
   mid.y=W.ground(mid.x,mid.z,mid.y+.55f).y;
   if(fabsf(mid.y-a.y)>1.3f||Life::blocked(mid,.32f))continue;
   if(clearWalk(a,mid)&&clearWalk(mid,b)){via=mid;bend=true;return true;}
 }
 return false;
}
// Find a drivable approach along an actual, open lane. Prefer the
// passenger's side of the road and an unoccupied run-in to the curb.
static bool dispatch(Handoff &q,vec3 p){
 std::vector<int> nearby;gMap.around(p,54,nearby);
 float best=1e8f;
 vec3 origin{},heading{},curb{};
 for(int id:nearby){
   auto &lane=gMap.lane[id];
   if(lane.link||lane.len<13||traffic.geo[id].shut)continue;
   float x=0,nearest=1e8f;
   for(size_t j=1;j<lane.p.size();j++){
     vec3 e=lane.p[j]-lane.p[j-1];
     float u=sat(dot(p-lane.p[j-1],e)/std::max(.0001f,len2(e)));
     float cost=len2(p-lane.p[j-1]-e*u);
     if(cost<nearest){nearest=cost;x=lerpM(lane.d[j-1],lane.d[j],u);}
   }
   for(float run:{22.f,16.f,29.f,10.f,13.f,19.f,25.f,34.f,39.f,44.f}){
     if(lane.len<run+6)continue;
     float at=clampf(x,run+3,lane.len-3);
     vec3 f,d;
     vec3 a=gMap.at(id,at-run,&f),b=gMap.at(id,at,&d);
     if(fabsf(b.y-p.y)>2.45f||len2(b-p)>43*43||!tileReady(a)||!tileReady(b)||
        len2(a-hero.p)<8*8||len2(a-p)<7*7||Life::blocked(a,1.f)||Life::blocked(b,1.f)||
        life.crowded(a,1.9f)||cars.nearest(a,5.1f)>=0)continue;
     float score=len(p-b)*2.65f+fabsf(run-22)*.15f+fabsf(b.y-p.y)*6;
     if(dot(Life::side(d),p-b)<0)score+=4;
     if(score>=best)continue;
     if(!Beat::visible(b,p))score+=26;
     bool blocked=false;
     for(auto &c:cars.v)if(c.on&&len2(c.p-a)<57*57){
       if(len2(c.p+c.v*.52f-a)<4.4f*4.4f){blocked=true;break;}
       auto delta=c.p-a;
       if(fabsf(dot(delta,Life::side(f)))<2.1f&&dot(delta,f)>0&&dot(delta,f)<run+3)score+=6;
     }
     if(blocked||score>=best)continue;
     vec3 near=b+Life::side(d)*(dot(Life::side(d),p-b)<0?-1.6f:1.6f);
     vec3 via{};bool bend=false;
     if(!escortRoute(near,p,via,bend))continue;
     if(bend)score+=7;
     if(score>=best)continue;
     best=score;origin=a;heading=f;curb=b;
   }
 }
 if(best>1e7f||!q.unit.put(VK_POLICE,origin,heading,DR_COP,0xdbe6ee,true))return false;
 auto *c=q.unit.car();c->locked=true;c->engine=true;
 q.curb=curb;q.unit.goal=curb;q.enter(Arriving);return true;
}
bool owns(const Vehicle &c){
 for(auto &q:pickup)if(q.phase!=Free&&q.unit.owns(c))return true;
 return false;
}
bool pendingTransfer(){
 for(auto &q:pickup)if(q.mission&&q.phase!=Free&&q.phase!=Leaving&&q.person.held())return true;
 return false;
}
static void retire(Handoff &q){
 if(auto *c=q.unit.car()){c->door=0;c->locked=false;}
 q.unit.clear();q.person.free(true);q=Handoff{};
}
static Handoff *vacancy(){
 for(auto &q:pickup)if(q.phase==Free)return &q;
 for(auto &q:pickup)if(q.phase==Leaving&&q.age>2){retire(q);return &q;}
 return nullptr;
}
static void queue(Handoff &q,Ref who,bool mission){
 q.person=who;q.mission=mission;q.enter(Requested);
 auto &n=*who.held();n.a=1;n.b=0;n.react=0;n.v={};
}
bool pickupActor(const Actor &m,bool prone){
 auto *q=vacancy();if(!q)return false;
 int i=life.hire(m.look,m.p,m.yaw);if(i<0)return false;
 auto &n=life.npc[i];n.pose=detainedPose;
 queue(*q,{i,n.id},true);q->prone=prone;if(prone)n.b=-1;return true;
}
// Walk the escort around props and crowds. The assignment never owns or
// steers a passing vehicle. The only driver inputs go to its marked unit.
static void walkTo(vec3 &p,float &yaw,vec3 goal,float speed,float dt){
 vec3 d=flat(goal-p);float gap=len(d);if(gap<.035f)return;
 vec3 f=d/gap;
 for(float a:{0.f,.72f,-.72f,1.31f,-1.31f}){
   auto h=turned(f,a);
   if(!moveOnFoot(p,h*std::min(dt*speed,gap)))continue;
   yaw=lerpAng(yaw,Beat::heading(h),1-expf(-dt*11));break;
 }
}
static void arrive(Handoff &q,Vehicle &c,Life::Npc &n){
 c.siren=false;Beat::stop(c);
 float side=dot(n.p-c.p,c.right())>=0?1.f:-1.f;
 for(float s:{side,-side}){
   vec3 door=c.at({c.s().door.x-.42f,0,s*(c.s().half.z+.59f)});
   door.y=W.ground(door.x,door.z,c.p.y+.93f).y;
   if(Life::blocked(door,.28f)||fabsf(door.y-c.p.y)>1.94f)continue;
   if(!escortRoute(door,n.p,q.waypoint,q.detour))continue;
   q.door=door;q.side=s;break;
 }
 if(q.side==0)return;
 auto &o=q.escort;
 o.on=true;o.id=29340+int(&q-pickup);o.role=AR_SWAT;o.p=q.door;
 o.look=WatchKit::landing(n.id%12);o.yaw=Beat::heading(n.p-o.p);
 q.enter(Fetching);
}
static void escort(float dt){
 for(auto &q:pickup){
   if(q.phase==Free)continue;
   q.t+=dt;q.age+=dt;
   auto *n=q.person.held();auto *c=q.unit.car();
   if(q.phase==Leaving){
     if(!c||q.age>16||c->wrecked||c->driver!=DR_COP||len2(c->p-hero.p)>104*104||
        (q.age>3&&len2(c->p-hero.p)>28*28&&!life.seen(c->p))){retire(q);continue;}
     c->door=0;
     c->in=q.unit.pilot.drive(*c,q.unit.goal,{},15,false,dt);
     if(len2(q.unit.goal-c->p)<13*13)q.unit.goal=Beat::nextRoad(c->p,c->fwd(),112);
     continue;
   }
   if(!n||q.t>40||len2(n->p-hero.p)>82*82||
      (q.t>7&&len2(n->p-hero.p)>24*24&&!life.seen(n->p))){
     retire(q);continue;
   }
   if(q.prone){
     n->b=smooth(.20f,1.56f,q.t)-1;
     if(n->b>=0)q.prone=false;
   }
   if(n->kit&KT_DOG)life.heel(*n,dt);
   if(q.phase==Requested){
     if(q.age>.06f&&!dispatch(q,n->p)){
       q.age=-.38f;
       if(q.t>10){if(len2(hero.p-n->p)<23*23)notice("Road blocked   /   Custody handled by dispatch");retire(q);}
     }
     continue;
   }
   if(!c||c->wrecked||c->driver!=DR_COP||c->up().y<.56f){
     q.unit.clear();q.escort={};q.side=0;q.enter(Requested);n->b=0;n->v={};continue;
   }
   gDash.blip(c->p,0x68b4ff,BI_FRIEND,false,"Custody car");
   if(q.phase==Arriving){
     float gap=len(q.curb-c->p),spd=len(c->v),to=len(c->p-n->p);
     bool brake=gap<2.1f+.073f*spd*spd||(dot(q.curb-c->p,c->fwd())<0&&to<18)||
                (q.age>4&&to<18)||(q.age>9&&to<32);
     if(brake)Beat::stop(*c);
     else c->in=q.unit.pilot.drive(*c,q.curb,{},clampf(gap*.75f,5.f,12.2f),true,dt);
     if((brake||q.age>2.6f&&to<13)&&spd<.56f)arrive(q,*c,*n);
     if(q.age>14){if(len2(hero.p-n->p)<23*23)notice("Backup taking over   /   Route blocked");retire(q);}
     continue;
   }
   Beat::stop(*c);auto &o=q.escort;
   if(len(c->p-q.door)>3.6f){o={};q.side=0;q.enter(Arriving);n->b=0;n->v={};continue;}
   auto last=o.p;
   float sign=q.side*(c->s().door.z<0?-1.f:1.f);
   if(q.phase==Fetching){
     c->door=sign*smooth(0,.27f,q.age)*(1-smooth(.53f,.89f,q.age));
     vec3 aim=n->p+Beat::forward(q.door-n->p)*.72f;
     if(q.detour){
       if(len(flat(q.waypoint-o.p))<.32f)q.detour=false;
       else aim=q.waypoint;
     }
     if(q.age>.26f)walkTo(o.p,o.yaw,aim,3.54f,dt);
     if(q.age>.58f&&len(flat(o.p-n->p))<1.17f){
       c->door=0;escortRoute(n->p,q.door,q.waypoint,q.detour);q.enter(Walking);
     }
   }else if(q.phase==Walking){
     if(q.detour&&len(flat(q.waypoint-n->p))<.32f)q.detour=false;
     auto dest=q.detour?q.waypoint:q.door;
     vec3 f=Beat::forward(dest-n->p);auto before=n->p;
     if(q.age>.32f)walkTo(n->p,n->yaw,dest,2.25f,dt);
     n->v=(n->p-before)/dt;
     walkTo(o.p,o.yaw,n->p-f*.61f+Life::side(f)*.54f,2.94f,dt);
     if(len(flat(n->p-q.door))<.32f){
       q.boardStart=n->p;n->v={};q.enter(Boarding);noiseAt(SX_DOOR,c->p,.41f,.93f);
     }
   }else if(q.phase==Boarding){
     float t=q.age;
     c->door=sign*smooth(0,.32f,t)*(1-smooth(1.02f,1.37f,t));
     vec3 inside=c->at({c->s().seat.x,0,c->s().half.z*.41f*q.side});
     inside.y=q.boardStart.y;
     n->yaw=lerpAng(n->yaw,Beat::heading(-c->right()*q.side),1-expf(-dt*9));
     n->p=lerpM(q.boardStart,inside,smooth(.33f,.98f,t));n->b=smooth(.15f,.63f,t);
     if(t>.85f){
       // The person is now below the sill; retain the identity for the
       // passenger rendering pass as the officer follows into the car.
       q.passenger=n->look;q.passenger.lcSeated=true;
       q.passenger.hatT=q.passenger.bag=q.passenger.hold=0;
       q.passenger.phones=q.passenger.capBack=false;
       n->p=inside;n->b=1;
       o.p=lerpM(q.door,inside,smooth(.85f,1.28f,t));o.p.y-=smooth(.86f,1.16f,t)*.43f;
     }
     if(t>1.36f){
       c->door=0;noiseAt(SX_DOOR,c->p,.45f,.86f);o={};
       q.person.free(true);q.person={};q.enter(Leaving);
       q.unit.goal=Beat::nextRoad(c->p,c->fwd(),115);
       q.unit.pilot.reset();q.unit.pilot.warp=false;
       continue;
     }
   }
   o.sp=len(flat(o.p-last))/dt;o.phase+=dt*o.sp*4.25f;
 }
}
static void booked(Life::Npc &n){
 auto *q=vacancy();
 if(!q){notice("All units busy   /   Try again shortly",2.5f);reset();return;}
 bool justified=stop.assault||(stop.searched&&stop.finding>0);
 custody();conduct(justified?2:-4);save();
 notice(justified?"Pickup sent   /   Trust +6":"No grounds for arrest   /   Trust -12",3.6f);
 Beat::shift.say(113);
 queue(*q,stop.person,false);q->prone=stop.fall.active;if(q->prone)n.b=-1;
 stop={};selected={};
}
static void blockMotion(Input &k){
 k.padX=k.padY=0;
 for(Key a:{K_UP,K_DOWN,K_LEFT,K_RIGHT,K_MANUAL,K_OLLIE,K_AIM,K_Q,K_X,K_RESET,K_HEEL,K_SHOVE})k.hit[a]=k.down[a]=false;
 for(int a=K_1;a<=K_8;a++)k.hit[a]=k.down[a]=false;
}
static void closeIn(Life::Npc &n,float dt,bool tackle){
 vec3 f=Beat::forward(n.p-hero.p);float gap=len(flat(n.p-hero.p));
 hero.yaw=lerpAng(hero.yaw,Beat::heading(f),1-expf(-20*dt));
 // Steer through Player::onFoot's normal collision pass.
 if(stop.fall.active&&stop.fall.t>.40f){
   player.hv=Beat::Spear::pinVelocity(n.p,stop.fall,dt);return;
 }
 float desired=tackle?.52f:.67f;
 float rate=clampf((gap-desired)*12.f,-1.45f,tackle?8.2f:3.68f);
 player.hv=f*(rate+sgn(rate)*17*dt);
}
void tick(Input &k,float dt){
 escort(dt);ignore-=dt;
 if(!duty||interior()||hero.mode!=PM_FOOT||hero.dead||hero.busted||hero.hp<=0){reset();return;}
 bool use=k.hit[K_ACT],held=k.down[K_ACT],release=k.hit[K_ENTER],dive=k.hit[K_BOARD];
 bool stun=(k.hit[K_FIRE]||k.hit[K_KICK])&&hero.weapon==WP_FISTS;
 if(!busy()){
   selected=acquire(k.down[K_AIM]||k.down[K_Q]||stun);
   auto *n=selected.get();
   if(!n||(!use&&!dive&&!stun))return;
   if(dive&&len(n->p-hero.p)>tackleRange){notice("Move closer to tackle",1.3f);return;}
   if(stun&&Beat::shift.moveT>0){
     k.hit[K_FIRE]=k.hit[K_KICK]=k.down[K_FIRE]=k.down[K_KICK]=false;
     notice("Taser charging",1);return;
   }
   take(selected,*n);
   if(!stun&&!dive)Beat::shift.say(107);
   use=false;
 }
 auto *n=stop.person.held();
 if(!n){reset();return;}
 if(n->kit&KT_DOG)life.heel(*n,dt);
 vec3 d=n->p-hero.p;float gap=len(d);
 bool visible=line(hero.p,n->p);
 stop.blind=visible?0:stop.blind+dt;
 stop.age+=dt;stop.time+=dt;
 bool trigger=k.hit[K_FIRE]||k.hit[K_KICK];
 for(Key a:{K_ACT,K_ENTER,K_BOARD,K_FIRE,K_KICK,K_HEEL})k.hit[a]=k.down[a]=false;
 if(stop.stage==Rising){
   n->b=smooth(.0f,1.08f,stop.time)-1;n->a=0;
   if(stop.time>=1.08f){reset();notice("Released   /   Back on patrol",1.8f);}
   return;
 }
 if(release&&stop.fall.active&&stop.fall.t>=.5f){stop.enter(Rising);return;}
 if(release||gap>13.5f||stop.blind>.85f||stop.age>45.f){
   notice(release?"Released   /   Back on patrol":"Stop ended",1.8f);
   reset();return;
 }
 if(!visible){stop.pressed=false;stop.hold=0;return;}
 if(stop.stage==Hands){
   if(stun||dive){
     if(stop.knelt||stop.searched||stop.force){notice("Already detained",1.2f);return;}
     if(!player.ground||player.act!=Player::A_MOVE){notice("Wait for your footing",1);return;}
     if(dive&&gap>tackleRange){notice("Move closer to tackle",1.3f);return;}
     if(stun&&(gap>taserRange||Beat::shift.moveT>0)){notice(gap>taserRange?"Out of range":"Taser charging",1);return;}
     if(dive){
       hero.weapon=WP_FISTS;stop.impact=clampf((gap-.62f)/7.6f+.12f,.18f,.51f);
       stop.enter(Tackling);
     }else{
       stop.enter(Shock);Beat::discharge(n->p+up*(1.15f*n->look.scale));
       hero.yaw=Beat::heading(d);warnForce();
     }
   }else if(trigger&&hero.weapon!=WP_FISTS){
     notice("Release the person first",1.5f);
   }else if(gap>reach||!player.ground||player.act!=Player::A_MOVE){
     stop.pressed=false;stop.hold=0;
   }else{
     if(use)stop.pressed=true;
     if(stop.pressed){
       if(held)stop.hold+=dt;
       if(stop.hold>=holdTime||!held){
         bool cuff=stop.hold>=holdTime;
         if(cuff||!stop.searched){
           noteT=0;
           hero.weapon=WP_FISTS;
           stop.enter(cuff?Cuff:Frisk);
         }else{stop.pressed=false;stop.hold=0;}
       }
     }
   }
 }
 float t=stop.time;
 float turn=Beat::heading(d);
 bool lock=stop.stage==Tackling||stop.stage==Cuff||stop.stage==Frisk;
 if(lock){
   if(!player.ground||player.act!=Player::A_MOVE||(stop.stage!=Tackling&&gap>reach+.25f)){
     reset();notice("Stop interrupted",1.65f);return;
   }
   blockMotion(k);closeIn(*n,dt,stop.stage==Tackling);
 }
 if(!stop.fall.active)n->yaw=lerpAng(n->yaw,turn,1-expf(-(lock?13.f:6.f)*dt));
 n->a=-1+smooth(0,.34f,stop.age);
 n->react=0;
 n->b=stop.fall.active?-1.f:stop.knelt?1.f:0.f;
 if(stop.fall.active&&stop.stage!=Tackling)stop.fall.step(dt,n->p,n->yaw);
 switch(stop.stage){
 case Tackling:{
   float contact=t-stop.impact;
   if(contact<0){if(stop.age-t<.24f)n->a=-1;break;}
   if(!stop.fall.active){
     if(gap>1.18f){reset();notice("Tackle missed",1.2f);return;}
     stop.fall.begin(n->p,Beat::forward(d),n->look);
     hero.stamina=std::max(.02f,hero.stamina-.14f);warnForce();
   }
   stop.fall.step(dt,n->p,n->yaw);n->b=-1;n->a=0;
   if(stop.fall.t>Beat::Spear::recover){
     stop.knelt=true;stop.enter(Hands);stop.pressed=held;
   }
   break;
 }
 case Shock:
   n->b=smooth(.12f,.65f,t);
   n->react=smooth(.0f,.08f,t)*(1-smooth(.19f,.69f,t))*(.86f+.14f*cosf(t*86));
   if(t>.86f){stop.knelt=true;stop.enter(Hands);}
   break;
 case Frisk:
 case Cuff:{
   bool cuff=stop.stage==Cuff;
   if(t>.48f&&gap>1.06f){reset();notice("Move closer and try again",1.4f);return;}
   if(!stop.fall.active)n->b*=1-smooth(.02f,.43f,t);
   if(cuff)n->a=smooth(.18f,.63f,t);
   auto cue=[&](float at,int id,float gain,float pitch){if(t>=at&&t-dt<at)noiseAt(id,n->p+up*.92f,gain,pitch);};
   if(cuff){
     cue(.68f,SX_MAGIN,.36f,1.27f);cue(.90f,SX_SLIDE,.26f,1.35f);
     if(t>=cuffTime)booked(*n);
   }else{
     cue(.48f,SX_SHUFFLE,.24f,1.12f);cue(.99f,SX_SHUFFLE,.27f,.93f);
     if(t>=friskTime){
       stop.knelt=false;stop.searched=true;stop.enter(Hands);
       snd.play(SX_MAGOUT,.21f,0,1.27f);
       if(stop.finding>0)Beat::shift.say(108);
     }
   }
   break;
 }
 default:break;
 }
}
std::string status(){
 auto *n=stop.person.held();
 if(!n)return {};
 if(stop.stage==Frisk)return "Checking pockets and running ID";
 if(stop.stage==Cuff)return "Securing cuffs   /   Requesting transport";
 if(stop.stage==Shock)return "Taser deployed   /   Move in";
 if(stop.stage==Tackling)return "Takedown";
 if(stop.stage==Rising)return "Releasing";
 if(stop.fall.active&&!stop.searched)return "Suspect down   /   Check ID or cuff";
 if(stop.searched||stop.assault)return fmt("%s   /   %s",finding(stop.finding),stop.finding?"Arrest advised":"Release advised");
 if(stop.pressed)return "Hold to arrest without a search";
 return fmt("ID %05d   /   Check for evidence first",n->id);
}
std::string prompt(bool pad){
 if(!busy()){
   auto *n=selected.get();if(!n||!eligible(*n))return {};
   std::string text=pad?"X  Order surrender":"[E]  Order surrender";
   if(len2(hero.p-n->p)<tackleRange*tackleRange)text+=pad?"    D-pad left  Tackle":"    [G]  Tackle";
   if(hero.weapon==WP_FISTS)text+=Beat::shift.moveT>0?"    Charging":pad?"    RT  Taser":"    [J]  Taser";
   return text;
 }
 auto *n=stop.person.held();if(!n)return {};
 if(stop.stage==Rising)return {};
 if(stop.stage!=Hands)return pad?"Y  Cancel":"[F]  Cancel";
 std::string release=pad?"Y  Release":"[F]  Release";
 if(stop.blind>0)return "Get a clear view    "+release;
 if(len(n->p-hero.p)>reach)return "Move closer    "+release;
 std::string text=pad?"Hold X  Arrest":"Hold [E]  Arrest";
 if(stop.fall.active)text=pad?"Hold X  Cuff on ground":"Hold [E]  Cuff on ground";
 if(!stop.searched)text=(pad?"Tap X  Frisk    ":"Tap [E]  Frisk    ")+text;
 return text+"    "+release;
}
// Ease to a view of both actors while the player works. Offset the rendered
// view only: no change to walking, aim axes or the user's camera settings.
void frame(View &v,float dt){
 if(!duty||interior()||!v.live||v.streetEyes||optics.live||hero.mode!=PM_FOOT||
    hero.dead||hero.busted||player.aiming||player.lookBack){angle={};return;}
 auto *n=stop.person.held();
 if(!n&&angle.weight<.002f){angle={};return;}
 auto f=Beat::forward(v.at-v.eye),r=Life::side(f);
 auto room=[](vec3 a,vec3 e){
   auto q=e-a;float l=len(q);
   if(l<.4f)return 0.f;
   return std::min(ModeCam::room(a,q/l,l),ChaseCam::traffic(a,q/l,l,.28f));
 };
 float target=0;
 if(n){
   vec3 d=flat(n->p-hero.p);
   float near=smooth(3.35f,1.42f,len(d));
   target=near*smooth(.28f,.86f,dot(f,Beat::forward(d)))*
          (1-smooth(.26f,.64f,fabsf(mcam.pitch)));
   if(angle.id!=n->id){
     angle.id=n->id;
     auto quality=[&](float side){
       vec3 a=hero.p+up*1.12f+slower(d*.49f,.65f),e=a+r*(side*2.35f)-f*1.82f+up*.54f;
       float score=room(a,e);
       for(const auto &q:life.npc)if(q.on&&q.id!=n->id&&q.rag<0){
         auto ray=flat(e-a);auto pos=flat(q.p+q.v*.34f-a);
         float along=dot(pos,ray)/len2(ray);
         if(along>.04f&&along<1.17f&&len2(pos-ray*along)<.49f)score-=.67f;
       }
       return score;
     };
     angle.side=quality(-1)>quality(1)+.07f?-1.f:1.f;
   }
   float down=stop.fall.active?smooth(.03f,.54f,stop.fall.t)*sat(-n->b):0;
   angle.center=slower(d*(.49f+.46f*down),.92f)+up*(1.02f-.12f*sat(n->b)-.50f*down);
 }
 angle.weight=damp(angle.weight,target,target>angle.weight?6.6f:7.7f,clampf(dt,0,.065f));
 float w=smooth(.002f,1.f,angle.weight);if(w<=0)return;
 vec3 at=hero.p+angle.center;
 float down=smooth(1.02f,.52f,angle.center.y);
 vec3 eye=at+r*(angle.side*(2.35f-.24f*down))-f*(1.82f-.86f*down)+up*(.54f+.84f*down+clampf(mcam.pitch,-.2f,.4f));
 w*=smooth(1.34f,2.52f,room(at,eye));
 vec3 dest=lerpM(v.eye,eye,w),aim=lerpM(v.at,at,w);
 vec3 delta=dest-aim;
 float l=len(delta);if(l<1.f)return;
 float range=room(aim,dest);
 if(range<1.33f)return;
 v.eye=aim+delta*(std::min(range,l)/l);v.at=aim;
 v.keep=lerpM(v.keep,at,w);v.fov=lerpM(v.fov,.884f,w);
}
// Keep feet on the street and solve elbows and knees as the body folds.
// A single joint path drives regular skins, gear, shadow and wrist restraints.
static void dip(Skel &k,vec3 f,float depth,float tilt,float sc){
 auto j=k.j;
 for(int h:{J_PELVIS,J_HIPL,J_HIPR})j[h]-=up*(depth*sc);
 auto offset=(f*tilt-up*(depth+.34f*tilt))*sc;
 for(int h:{J_CHEST,J_NECK,J_HEAD,J_LOOK,J_SHL,J_SHR,J_ELL,J_ELR,J_HAL,J_HAR,J_PML,J_PMR})j[h]+=offset;
 for(int h:{J_HIPL,J_HIPR})j[h+1]=ik2(j[h],j[h+2],THIGH*sc,SHIN*sc,f+Life::side(f)*(h==J_HIPL?-.16f:.16f));
}
static void reachArm(Skel &k,int side,vec3 target,float w,vec3 f,float sc){
 auto j=k.j;int a=side?J_SHR:J_SHL,p=side?J_PMR:J_PML;
 vec3 out=Life::side(f)*(side?1.f:-1.f);
 vec3 old=j[p]-j[a+2],elbow=j[a+1];
 vec3 dir=slower(target-j[a],.535f*sc);
 j[a+2]=lerpM(j[a+2],j[a]+dir,w);
 j[a+1]=lerpM(elbow,ik2(j[a],j[a+2],UARM*sc,FARM*sc,out-up*.58f-f*.32f),w);
 j[p]=j[a+2]+lerpM(old,norm(j[a+2]-j[a+1]-out*.07f)*(.072f*sc),w);
}
Skel civilian(const NpcS &n,const Look &l,const Snap &s){
 if(n.b<0){
   if(stop.fall.active&&n.id==stop.person.id&&stop.stage==Tackling)return stop.fall.body(n.p,l,0);
   return Beat::Spear::prone(n.p,n.yaw,l,sat(n.a),sat(-n.b));
 }
 vec3 f=yawDir(n.yaw),r=Life::side(f);
 auto k=walkSkel(n.p,n.yaw,n.phase,n.speed,0,0,false,l,n.id);
 float hands=sat(1.f+n.a),bound=sat(n.a),kneel=sat(n.b);
 if(kneel>0||n.react>0)dip(k,f,.42f*kneel+.045f*n.react,.14f*kneel+.19f*n.react,l.scale);
 for(int q=0;q<2;q++){
   vec3 out=r*(q?1.f:-1.f);
   auto open=k.j[q?J_SHR:J_SHL]+(out*.22f+f*.08f+up*(.296f+.014f*sinf(s.t*3+n.id+q)))*l.scale;
   auto back=k.j[J_PELVIS]+(out*.068f-f*.218f+up*.13f)*l.scale;
   auto goal=lerpM(open,back,bound)+out*(.29f*sinf(bound*PI)*l.scale);
   goal=lerpM(goal,k.j[J_PELVIS]+(f*.47f+out*.27f+up*.02f)*l.scale,n.react);
   reachArm(k,q,goal,std::max(hands,n.react),f,l.scale);
 }
 return k;
}
void pose(Snap &s){
 auto *n=stop.person.held();
 if(!n||s.mode!=PM_FOOT||(s.item&15)!=WP_FISTS)return;
 auto f=Beat::forward(n->p-s.pos),r=Life::side(f);
 float t=stop.time,w=0,depth=0,tilt=0,z=.23f,y=1.22f,span=.18f;
 if(stop.stage==Tackling||stop.fall.active){
   float u=stop.fall.active?stop.fall.t:t-stop.impact;
   float pin=smooth(.43f,.68f,u)*(1-smooth(1.56f,1.96f,u));
   if(stop.stage==Hands)pin*=1-smooth(.06f,.38f,len(flat(s.pos-n->p+stop.fall.f*.29f+Life::side(stop.fall.f)*.54f)));
   if(stop.stage==Rising)pin*=1-smooth(0,.35f,t);
   if(stop.stage==Hands&&stop.pressed)pin=std::max(pin,smooth(0,.35f,stop.hold)*smooth(1.48f,.58f,len(s.pos-n->p)));
   if(stop.stage==Frisk||stop.stage==Cuff){
     float duration=stop.stage==Frisk?friskTime:cuffTime;
     pin=std::max(pin,stop.stage==Cuff?smooth(1.60f,.58f,len(s.pos-n->p)):smooth(.0f,.35f,t))*(1-smooth(duration-.34f,duration,t));
   }
   Beat::Spear::officer(s,n->p,stop.fall.active?stop.fall.f:f,n->look.scale,u,smooth(-.21f,-.015f,u),pin,stop.stage==Frisk);
   return;
 }else if(stop.stage==Cuff){
   w=smooth(.05f,.52f,t)*(1-smooth(.94f,cuffTime,t));
   depth=.17f*w;tilt=.115f*w;span=.072f;y=1.07f;
 }else if(stop.stage==Frisk){
   w=smooth(.03f,.42f,t)*(1-smooth(1.34f,friskTime,t));
   float scan=smooth(.43f,1.10f,t)*(1-smooth(1.13f,1.46f,t));
   depth=(.095f+.28f*scan)*w;tilt=.175f*w;
   z=.113f;span=.238f;y=1.37f-.62f*scan;
 }else if(stop.stage==Hands&&stop.age<.95f&&Beat::shift.stunPose<=0){
   w=smooth(.0f,.19f,stop.age)*(1-smooth(.48f,.89f,stop.age));
   reachArm(s.sk,1,s.sk.j[J_SHR]+f*.51f+up*.075f,w,f,1);
   return;
 }
 if(w<=0)return;
 dip(s.sk,f,depth,tilt,1);
 for(int q=0;q<2;q++){
   float dy=0;
   if(stop.stage==Frisk){
     float u=t-.11f*q,pat=.5f+.5f*cosf((u-.48f)*22);
     dy=.12f*(smooth(.0f,.26f,u)-smooth(.26f,.80f,u))+.068f*(q?1.f:-1.f)*sinf(u*7.f);
     z=.11f+.082f*pat;span=.217f+.043f*pat;
   }
   vec3 goal=n->p+(up*(y+dy)+r*(q?span:-span)-f*z)*n->look.scale;
   reachArm(s.sk,q,goal,w,f,1);
 }
}
void drawCuffs(MB &,const Skel &);
static void cuffs(MB &b,const Snap &s,const Ref &target){
 if(!target.held())return;
 auto &n=s.npc[target.slot];
 if(n.id!=target.id||n.look<0||n.pose!=detainedPose||n.a<.93f)return;
 drawCuffs(b,civilian(n,gWardrobe[n.look],s));
}
void drawCuffs(MB &b,const Skel &sk){
 MB m=b;vec3 points[2];
 for(int i=0;i<2;i++){
   vec3 hand=sk.j[i?J_HAR:J_HAL],elbow=sk.j[i?J_ELR:J_ELL];
   vec3 axis=norm(elbow-hand);
   points[i]=hand+axis*.045f;
   m.st=S(0x9ca8af,M_METAL,.24f,0,.81f);
   m.cyl(hand+axis*.012f,hand+axis*.083f,.057f,.061f,14);
   m.st=S(0x182634,M_RUBBER,.37f);
   m.cyl(hand+axis*.02f,hand+axis*.076f,.059f,.063f,14);
   m.st=S(0xffa43a,M_GLOW,.16f,.86f);
   m.cyl(hand+axis*.038f,hand+axis*.049f,.061f,.063f,14);
 }
 m.st=S(0x405269,M_METAL,.24f,0,.76f);
 m.cyl(points[0],points[1],.017f,.017f,10);
}
void draw(MB &b,const Snap &s,const View &v){
 if(!duty||interior())return;
 for(auto &q:pickup)if(q.phase!=Free){
   Beat::vehicleKit(b,s,v,q.unit);
   if(q.person.held()){
     if(q.phase!=Boarding||q.age<1.17f)Beat::drawPersonAt(b,s,v,q.escort);
     cuffs(b,s,q.person);
   }else if(q.phase==Leaving&&q.unit.car()){
     auto &o=s.veh_[q.unit.id];
     if(o.kind==VK_POLICE&&o.gen==q.unit.token&&len2(v.eye-o.p)<38*38)
       drawPerson(b,carSkel(o,q.passenger,0,2),q.passenger,1,Mood{});
   }
 }
 cuffs(b,s,stop.person);
 auto ref=busy()?stop.person:selected;
 auto *n=ref.get();
 if(!n||s.npc[ref.slot].id!=ref.id)return;
 MB m=b;
 vec3 p=s.npc[ref.slot].p;
 // Small broken circle on the pavement, visible without obscuring faces.
 m.X=mTrans(p+up*.038f)*mYaw(.22f*s.t);
 m.st=S(stop.searched?(stop.finding?0xffa14c:0x68ffaf):0x56deff,M_GLOW,.28f,.86f);
 for(int i=0;i<24;i++)if(i%6<4){
   float a=TAU*i/24,beta=TAU*(i+1)/24;
   m.cyl(yawDir(a)*.363f,yawDir(beta)*.363f,.011f,.011f,5);
 }
 if(stop.stage==Frisk&&!stop.fall.active){
   float u=smooth(.42f,1.14f,stop.time);
   m.X=mTrans(p+up*((1.4f-.69f*u)*n->look.scale))*mYaw(n->yaw);
   m.st=S(0x67d9fd,M_GLOW,.2f,1.3f);
   if(stop.time>.4f&&stop.time<1.17f)
     m.cyl({-.194f,0,-.213f},{-.194f,0,.213f},.004f,.004f,6);
 }
}
} }
