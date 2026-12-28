// Isolated Nightwatch street-stop QA. Poses are captured from gameplay snapshots.
// Stage a clear sidewalk, then use normal controls for every public action.
#include "halcyon/Edition.inc"
using namespace HAL;
namespace D=HAL::NW;
namespace S=HAL::NW::Stop;
int main(int argc,char **argv){
 if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("beat.test","rb"))return 84;
 if(!VO::init()||!D::validateBank())return 91;
 bool views=false;for(int i=1;i<argc;i++)if(!strcmp(argv[i],"--views"))views=true;
 quickFloats();plat::open("Street stops QA",Window::onEvent);plat::labels(ink.label);
 saves.boot();game.init();snd.join();snd.music=false;saves.off=true;game.mode=Game::PLAY;
 int ok=0,bad=0;
 auto check=[&](bool good,const std::string &name){fprintf(stderr,"%s %s\n",good?"PASS":"FAIL",name.c_str());(good?ok:bad)++;fflush(stderr);};
 constexpr int w=1920,h=1080;
 auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
 R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
 View v;constexpr float dt=1.f/60;int count=0;
 auto step=[&](int key=-1,bool edge=true){
  if(++count%8==0)plat::pump();
  gEnv.hour=22.3f;gEnv.wet=1;gEnv.fog=.28f;gEnv.rain=.32f;
  game.in=Input{};if(key>=0){game.in.hit[key]=edge;game.in.down[key]=true;}
  v=game.advance(dt,true);game.mix();float l[735],r[735];snd.Mixer::render(l,r,735);
 };
 auto wait=[&](int frames){for(int i=0;i<frames;i++)step();};
 auto capture=[&](const std::string &label,bool side=false){
  if(!views)return;
  View shot=v;
  if(side){
    vec3 f=yawDir(hero.yaw);
    shot.eye=hero.p+Life::side(f)*2.67f-f*.90f+vec3{0,1.51f,0};
    shot.at=hero.p+f*.42f+vec3{0,1.01f,0};
    shot.fov=.86f;shot.fade=1;shot.live=false;shot.shot=17000+count;shot.vhs=shot.dof=0;
  }
  for(int i=0;i<4;i++){plat::pump();game.draw(shot,dt,dest.fb,w,h,1);}
  std::vector<unsigned char> data(w*h*4);glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);
  glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
  FILE *fp=fopen((label+".rgba").c_str(),"wb");if(!fp)std::_Exit(85);fwrite(data.data(),1,data.size(),fp);fclose(fp);
  check(glGetError()==GL_NO_ERROR,"Draw "+label);
 };
 LC::restore(1,true);police.clear();speechBus::clear();
 saves.dir=getenv("APPDATA");D::filePath=saves.dir;
 D::file={};D::file.badge=2601;D::file.next=1;D::stepType=0;D::duty=true;D::patrolOnly=true;
 D::relocate(1);D::fieldBegin(0,hero.p);D::quiet=999;
 wait(65);
 const auto here=D::lobbyExit(1);
 vec3 foot=here;
 for(float z:{1.75f,.5f,-.5f,2.4f}){
   auto p=here+vec3{0,0,z};
   p.y=W.ground(p.x,p.z,here.y+.4f).y;
   if(!Life::blocked(p,.37f)&&!Life::blocked(p+vec3{3,0,0},.36f)&&S::line(p,p+vec3{4,0,0})){foot=p;break;}
 }
 auto stage=[&](float gap,bool contraband){
   S::clear();player.toFoot(foot,0);mcam.init=false;mcam.pitch=.12f;mcam.yaw=cam.yaw=hero.yaw;player.ground=true;player.fadeT=0;player.sinceMode=1;
   hero.hp=hero.armor=hero.stamina=1;hero.heat=0;D::dress();D::noteT=0;
   wait(4);
   int i=-1;
   for(int j=0;j<NPC_N;++j){
     auto &n=life.npc[j];
     if(!S::eligible(n)||n.look.scale<.91f||n.vendor||n.post>=0||n.mode!=Life::M_WALK)continue;
     if((S::evidence(n.id)>0)==contraband){i=j;break;}
   }
   if(i<0){fprintf(stderr,"No volunteer for test\n");std::_Exit(88);}
   auto &n=life.npc[i];life.part(i);life.leave(n);
   n.p=hero.p+vec3{gap,0,0};n.gy=n.p.y;n.yaw=0;n.dir={1,0,0};n.v={};n.sp=0;
   for(int j=0;j<NPC_N;++j)if(i!=j&&S::eligible(life.npc[j])&&len(life.npc[j].p-hero.p)<6)life.drop(j);
   fprintf(stderr,"Test spot %.1f %.1f %.1f id=%d find=%d\n",hero.p.x,hero.p.y,hero.p.z,n.id,S::evidence(n.id));fflush(stderr);
   return i;
 };
 auto hold=[&](){for(int j=0;j<39;j++)step(K_ACT,j==0);};
 int i=stage(1.27f,true);int prior=D::file.arrests;
 step();check(S::focus()==i&&!S::busy(),"Eligible civilian highlighted");capture("01-Focus");
 check(S::prompt(false).find("Order")!=std::string::npos&&S::prompt(true).find("RT")!=std::string::npos,"Keyboard and gamepad hints");
 {
   auto &job=D::Beat::shift.run;
   job.job=D::WARRANT;job.arrived=true;
   auto &a=job.perp[0];a.man.on=true;a.mode=D::Beat::CONTACT;
   a.man.p=hero.p+vec3{1.8f,0,.2f};
   check(S::acquire(true).slot<0,"Nearby mission suspect takes precedence");
   job.job=0;job.arrived=false;a={};
 }
 step(K_ACT);wait(33);
 check(S::busy()&&S::focus()==i&&life.npc[i].puppet&&S::stop.stage==S::Hands,"Order surrender");
 check(S::angle.weight>.7f&&fabsf(v.eye.z-hero.p.z)>1.1f,"Camera shows both people without altering walking axis");
 {
   View fp=v;fp.streetEyes=true;auto before=S::angle;S::frame(fp,dt);
   check(len2(fp.eye-v.eye)<1e-8f&&len2(fp.at-v.at)<1e-8f,"No first-person camera movement");
   S::angle=before;
 }
 check(D::travelBlock()!=nullptr,"Travel blocked during a stop");
 capture("02-Surrender");capture("02-Surrender-Side",true);
 step(K_ACT);wait(43);check(S::stop.stage==S::Frisk&&S::progress()>.25f,"Tap E to search");
 capture("03-Frisk");capture("03-Frisk-Side",true);
 wait(65);check(S::stop.searched&&S::stop.finding>0,"Evidence surfaced");capture("04-Find");
 int trust=D::file.trust;
 hold();check(S::stop.stage==S::Cuff,"Hold E to arrest");wait(38);capture("05-Cuff-Side",true);capture("05-Cuff");
 wait(48);check(!S::busy()&&D::file.arrests==prior+1&&D::file.trust==trust+6,"Justified arrest and handoff");
 check(life.npc[i].on&&life.npc[i].puppet,"No instant disappearance");
 bool arrived=false,walk=false,board=false,drove=false,behind=true;
 int phase=-1;
 auto &q=S::pickup[0];
 auto sideShot=[&](const std::string &name){
   auto *a=q.person.held();if(!a)return;
   vec3 f=yawDir(a->yaw);auto old=v;
   v.eye=a->p+Life::side(f)*2.8f-f*1.6f+vec3{0,1.3f,0};v.at=a->p+vec3{0,1,0};
   v.fov=.86f;v.fade=1;v.live=false;v.shot=23000+count;v.vhs=v.dof=0;capture(name);v=old;
 };
 sideShot("06-Handoff");
 for(int j=0;j<1750;j++){
   step();
   auto *c=q.unit.car();auto *a=q.person.held();
   if(phase!=int(q.phase)||j%120==0){
     phase=q.phase;
     fprintf(stderr,"Transfer phase %d at %.2f sec speed %.1f car to curb %.1f person to door %.1f\n",phase,q.t,c?len(c->v):0,c?len(c->p-q.curb):0,a?len(a->p-q.door):0);
     fflush(stderr);
   }
   if(a&&q.phase!=S::Leaving){
     auto &snap=game.cur.npc[i];
     auto k=S::civilian(snap,a->look,game.cur);
     for(int hand:{J_HAL,J_HAR})behind&=dot(k.j[hand]-k.j[J_PELVIS],yawDir(snap.yaw))<-.07f;
   }
   if(q.phase==S::Free)break;
   if(q.phase==S::Fetching&&q.age>.38f&&!arrived){arrived=true;sideShot("06-Arrive");}
   if(q.phase==S::Walking&&q.age>.65f&&!walk){walk=true;sideShot("06-Escort");}
   if(q.phase==S::Boarding&&q.age>.46f&&!board){board=true;sideShot("06-Boarding");}
   if(q.phase==S::Leaving&&c&&len(c->v)>1.4f){drove=true;capture("06-Drive");break;}
 }
 check(arrived&&walk&&board&&drove,"Dispatched car arrives, officer walks person to car, boards and drives away");
 check(behind,"Both wrists remain behind back through walk and boarding");
 check(q.passenger.lcSeated&&!q.passenger.hatT&&!q.passenger.bag&&!q.passenger.hold,"Passenger uses seated wardrobe");
 if(auto *c=q.unit.car()){
   auto gen=c->gen;auto id=c->id;
   c->gen++;S::escort(dt);
   check(c->on&&q.phase==S::Free,"Reused car slot left untouched");
   c->gen=gen;cars.remove(id);
 }
 check(S::angle.weight<.03f,"Normal view restored after cuffing");
 D::Record read{};check(D::decode(Saves::readBounded(saves.dir+"/"+D::saveName),read)&&read.arrests==prior+1&&read.next==1,"Arrest persisted without advancing story");
 i=stage(1.20f,false);step(K_ACT);wait(20);step(K_ACT);wait(110);
 check(S::stop.searched&&!S::stop.finding,"Clean search");capture("07-Clear");
 step(K_ENTER);check(!S::busy()&&!life.npc[i].puppet&&D::file.arrests==prior+1,"Release resumes normal crowd");
 // Sample the same skeleton as the draw pass, in world space. A low root or
 // a knee bend alone is not enough to pass as a prone takedown.
 auto body=[&](){return S::civilian(game.cur.npc[i],life.npc[i].look,game.cur);};
 auto prone=[&](){
   const auto &p=game.cur.npc[i];
   auto k=body();
   float chest=k.j[J_CHEST].y-p.p.y,hips=k.j[J_PELVIS].y-p.p.y;
   return p.id==life.npc[i].id&&p.b<-.94f&&chest>-.03f&&hips>-.03f&&chest<.45f&&hips<.45f&&
     fabsf(chest-hips)<.21f&&len(flat(k.j[J_HEAD]-k.j[J_PELVIS]))>.35f;
 };
 auto restrained=[&](){
   auto &p=game.cur.npc[i];auto k=body();
   float ground=sat(-p.b);
   vec3 dorsal=vec3{0,ground,0}-yawDir(p.yaw)*(1-ground);
   if(p.a<.93f||len(k.j[J_HAR]-k.j[J_HAL])>.37f)return false;
   for(int hand:{J_HAL,J_HAR})if(dot(k.j[hand]-k.j[J_PELVIS],dorsal)<.035f)return false;
   return true;
 };
 auto floorShot=[&](const std::string &name){
   if(!views)return;
   auto old=v;auto k=body();auto f=yawDir(game.cur.npc[i].yaw);
   v.at=(k.j[J_CHEST]+k.j[J_PELVIS])*.5f+vec3{0,.23f,0};
   v.eye=v.at+Life::side(f)*2.12f-f*.50f+vec3{0,1.37f,0};
   v.fov=.90f;v.fade=1;v.live=false;v.shot=27000+count;v.vhs=v.dof=0;capture(name);v=old;
 };
 auto tackle=[&](bool photos){
   const auto start=hero.p;float hp=life.npc[i].hp;
   step(K_BOARD);
   bool hit=false,falling=false;
   int contact=-1;
   for(int frame=0;frame<112&&S::stop.stage==S::Tackling;++frame){
     if(frame==11&&photos)capture("08-Tackle-Side",true);
     if(S::stop.fall.active){
       if(!hit){hit=true;contact=frame;}
       if(frame==contact+8){
         falling=true;
         if(photos){capture("08-Hit");capture("08-Hit-Side",true);}
       }
       if(frame==contact+26&&photos)floorShot("08-Impact");
     }
     step();
   }
   wait(4);
   auto k=body();auto p=game.cur.npc[i].p;
   fprintf(stderr,"Tackle contact %d, officer ran %.2fm, prone %.2f, hips %.2f chest %.2f head %.2f, remaining gap %.2fm\n",
     contact,len(flat(hero.p-start)),game.cur.npc[i].b,k.j[J_PELVIS].y-p.y,k.j[J_CHEST].y-p.y,k.j[J_HEAD].y-p.y,len(p-hero.p));
   check(hit&&falling&&hero.mode==PM_FOOT&&len(flat(hero.p-start))>1.f,"G triggers a running shoulder tackle on foot");
   check(S::stop.stage==S::Hands&&S::focus()==i&&prone()&&life.npc[i].hp==hp,"Prone on the ground after impact, alive and detained");
 };
 i=stage(2.84f,false);trust=D::file.trust;
 tackle(true);
 check(S::busy()&&D::file.trust==trust-6,"Unnecessary force costs trust");
 capture("09-Detained");floorShot("09-Prone");
 hold();check(S::stop.stage==S::Cuff&&prone(),"Hold E starts the arrest on the ground");
 bool floor=true,bound=false;
 for(int j=0;j<120&&S::stop.stage==S::Cuff;++j){
   floor&=prone();
   if(!bound&&game.cur.npc[i].a>.985f){
     bound=true;
     auto k=body();auto p=game.cur.npc[i].p;
     fprintf(stderr,"Ground cuff: hips %.2f chest %.2f hands %.2f %.2f wrist separation %.2f\n",k.j[J_PELVIS].y-p.y,k.j[J_CHEST].y-p.y,k.j[J_HAL].y-p.y,k.j[J_HAR].y-p.y,len(k.j[J_HAL]-k.j[J_HAR]));
     check(restrained(),"Both wrists restrained behind back while lying down");
     capture("09-Cuff");floorShot("09-Ground-Cuffs");
   }
   step();
 }
 check(floor&&bound,"No standing or kneeling during ground arrest");
 check(D::file.arrests==prior+2&&D::file.trust==trust-18&&!S::busy(),"Arrest without grounds costs trust");
 bool continuous=true,rising=false,stood=false,escorted=false,seated=false;
 float prev=-1;int riseFrames=0;
 for(int frame=0;frame<2400&&q.phase!=S::Free;++frame){
   if(q.phase==S::Leaving){seated=q.passenger.lcSeated;break;}
   if(q.person.held()){
     auto &snap=game.cur.npc[i];
     if(continuous&&!restrained()){
       auto k=body();
       fprintf(stderr,"Binding interrupted on frame %d: phase %d b %.3f a %.3f wrist separation %.3f\n",frame,int(q.phase),snap.b,snap.a,len(k.j[J_HAL]-k.j[J_HAR]));
       continuous=false;
     }
     if(snap.b<0||prev<0){
       continuous&=fabsf(snap.b-prev)<.25f;
       if(snap.b>-.98f&&snap.b<-.02f)riseFrames++;
       if(!rising&&snap.b>-.55f){rising=true;floorShot("09-Rise");}
       prev=snap.b;
     }
     if(snap.b>=-.01f&&q.phase!=S::Boarding&&body().j[J_CHEST].y-snap.p.y>.95f)stood=true;
     if(q.phase==S::Walking&&stood&&!escorted){escorted=true;sideShot("09-After-Tackle");}
   }
   step();
 }
 fprintf(stderr,"Transfer after tackle: phase %d age %.2f frames rising %d\n",int(q.phase),q.t,riseFrames);
 check(rising&&riseFrames>5&&stood&&continuous,"Smooth recovery with wrists restrained through vehicle transfer");
 check(escorted&&seated,"Ground arrest ends with an escorted walk and vehicle boarding");
 i=stage(2.84f,false);tackle(false);
 int before=D::file.arrests;
 step(K_ENTER);wait(90);
 check(!S::busy()&&!life.npc[i].puppet&&D::file.arrests==before&&!S::stop.fall.active,"F releases prone target without booking or leaving a stale fall");
 // Keep timeout coverage independent of the successful physical transfers.
 i=stage(1.20f,false);step(K_ACT);wait(25);hold();wait(84);
 check(q.phase!=S::Free&&q.person.held(),"New custody request for a blocked transfer");
 q.t=40;S::escort(dt);
 check(q.phase==S::Free&&!life.npc[i].puppet,"Blocked transfer cannot leave a permanent detention");
 i=stage(3.14f,false);float hp=life.npc[i].hp;
 step(K_FIRE);wait(6);check(S::stop.stage==S::Shock&&D::Beat::shift.stunPose>0,"Taser uses police gear");capture("10-Taser");capture("10-Taser-Side",true);
 wait(54);check(S::stop.knelt&&life.npc[i].hp==hp,"Stun is nonlethal");step(K_ENTER);
 i=stage(1.13f,false);D::Beat::shift.moveT=.35f;
 step(K_FIRE);check(!S::busy()&&player.act!=Player::A_HIT,"Charging Taser cannot trigger a punch");
 i=stage(1.04f,false);step(K_ACT);life.npc[i].hp=0;step();
 check(!S::busy()&&!life.npc[i].puppet,"Dead target released");life.drop(i);
 i=stage(1.13f,false);step(K_ACT);
 auto &n=life.npc[i];n.id+=317;n.pose=PK_HANDSUP;
 step();check(!S::busy()&&n.pose==PK_HANDSUP&&n.puppet,"Reused slot left untouched");life.drop(i);
 i=stage(1.18f,false);life.npc[i].puppet=true;life.npc[i].mode=Life::M_PUPPET;
 step(K_ACT);check(!S::busy(),"Other systems' puppets excluded");life.drop(i);
 i=stage(1.26f,false);life.npc[i].p=hero.p-vec3{1.26f,0,0};step(K_ACT);
 check(!S::busy(),"No blind interaction behind officer");
 i=stage(1.26f,false);step(K_ACT);D::relocate(1);check(!S::busy()&&!life.npc[i].puppet,"Relocation cleanup");
 // Sweep a real building and a parked patrol car from point-blank range.
 auto safeFall=[&](vec3 start,vec3 axis){
   D::Beat::Spear::Fall fall;
   Look model{};fall.begin(start,axis,model);
   float yaw=0;vec3 p=start;
   for(int k=0;k<45;k++)fall.step(dt,p,yaw);
   auto sk=fall.body(p,model,1);
   bool safe=fall.dist<1.10f||dot(axis,fall.f)<.91f;
   for(int a:{J_PELVIS,J_CHEST,J_NECK,J_HEAD,J_SHL,J_SHR}){
     vec3 origin=start+vec3{0,.23f,0},d=sk.j[a]-origin;
     safe&=W.clear(origin,sk.j[a])&&carsRay(origin,norm(d),len(d),nullptr)>=len(d)-.01f;
   }
   fprintf(stderr,"Surface test: displacement %.2f heading dot %.2f\n",fall.dist,dot(fall.f,axis));
   return safe;
 };
 bool building=false;
 for(int k=0;k<48&&!building;k++){
    vec3 f=yawDir(TAU*k/48),o=foot+vec3{0,.9f,0};
    float hit=W.ray(o,f,12.f,true);
    if(hit<1.4f||hit>11.8f)continue;
    vec3 p=foot+f*(hit-.92f);
    if(Life::blocked(p,.31f)||W.ray(p+vec3{0,.27f,0},f,2.f,true)>1.05f)continue;
    building=safeFall(p,f);break;
 }
 check(building,"Shoulder tackle turns or stops short of an actual building");
 D::Beat::Unit parked;
 vec3 axis={1,0,0};
 bool vehicle=parked.put(VK_POLICE,foot+axis*2.15f,{0,0,1},DR_NONE,0xeedddd);
 if(vehicle){
    vehicle=carsRay(foot+vec3{0,.71f,0},axis,2.1f,nullptr)<1.55f&&safeFall(foot,axis);
    parked.clear();
 }
 check(vehicle,"Ground arrest clears a parked cruiser");
 fprintf(stderr,"Street QA %d passed %d failures\n",ok,bad);fflush(stderr);std::_Exit(bad?1:0);
}
