// Standalone actor regression. Only run with a test APPDATA in a fresh directory.
#include "halcyon/Edition.inc"
using namespace HAL;
namespace {
int errors=0,poses=0;
void test(bool ok,const char* name,int i=0,int j=0) {
 if(!ok){if(errors<25)fprintf(stderr,"FAIL %s %d %d\n",name,i,j);errors++;fflush(stderr);}
}
void inspect(const Mesh &m,int i,int p){
 bool sane=!m.i.empty()&&!m.v.empty();
 for(auto &x:m.v) sane=sane&&len2(x.p)<12&&len2(x.n)<9;
 for(auto k:m.i)sane=sane&&k<m.v.size();
 test(sane,"body",i,p);poses++;
}
void posesQA(){
 static Snap s;s.t=2.2f;
 gFacesNow=true;gLensZoom=1;gActorView.active=false;
 Mesh m;MB b(&m);
 Rng r(1929);
 for(int i=0;i<89;i++){
   if(!(i%5))plat::pump();
   Look l=i<60?StreetCast::dress(StreetCast::Job(i+1),r):i<78?gangLook((i-60)/3,(i-60)%3,r):i<86?roleLook(i-77,r):i==86?bootLook(r):i==87?thugLook(r):citizenLook(r);
   test(!npcBenchmark(l),"wrong path",i);
   if(i<60)test(l.skinID==SK_DISTRICT&&l.streetRole==i+1,"district",i);
   else if(i<78)test(l.skinID==14+(i-60)%3&&l.ndCrew==(i-60)/3,"crew",i);
   gShelf.clock++;
   for(int p=0;p<14;p++){
    NpcS n{};n.id=175;n.phase=.9f+i*.55f;n.yaw=.05f;
    if(p==1)n.speed=1.44f;
    if(p==2)n.speed=4.8f,n.pose=PK_RUN;
    if(p==3)n.a=1,n.pose=PK_SIT,n.p.y=.48f;
    if(p==6||p==7)n.pose=PK_AIM,n.b=p==7?1.f:0,n.a=.15f;
    if(p==8)n.pose=PK_PUNCH,n.b=4,n.a=.53f;
    if(p==9)n.react=1;
    if(p==10)n.phone=1,n.hold=HD_CALL;
    if(p==11)n.talk=1;
    if(p==12)n.pose=PK_FALLEN,n.a=.7f;
    auto k=personSkel(n,l,s);
    if(p==4||p==5){VehS o{};o.kind=p==4?VK_CAB:VK_SPORTBIKE;o.steer=.14f;k=riderSkel(o,l,.36f);}
    for(int lod=0;lod<3;lod++){
     gLens={lod==0?1.4f:lod==1?15.f:50.f,1,0};m.clear();
     if(p==13){
       auto u=Life::goreBodySkel(k,31,l);
       auto kit=outfitFor(u,l,lod);kit.cut=31;
       drawPerson(b,u,l,lod,Mood{},&kit);inspect(m,i,130+lod);m.clear();
       Life::goreParts(b,k,l,31,lod,Mood{});
     }else{
       auto kit=outfitFor(k,l,lod);
       drawPerson(b,k,l,lod,moodOf(n),&kit);
       if(p==10||l.streetRole)carry(b,n,l,k,s,lod==0);
     }
     inspect(m,i,p*10+lod);
    }
   }
 }
 int aug[3]={};int crews[6][3][3]{};
 for(int i=0;i<24000;i++){
   Look l=StreetCast::dress(StreetCast::Job(i%60+1),r);
   aug[npcAug(l)]++;int gang=i%6,role=(i/6)%3;auto a=gangLook(gang,role,r);crews[gang][role][a.style%3]++;
 }
 for(auto &a:crews)for(auto &u:a)for(int n:u)test(n>0,"crew variant");
 for(int i=0;i<C_ROLES;i++)test(npcBenchmark(castLook(i,777)),"cast",i);
 fprintf(stderr,"POSES %d / 89 adults x 14 actions x 3 levels, separate severed parts, street styles %d %d %d, errors %d\n",poses,aug[0],aug[1],aug[2],errors);fflush(stderr);
 // Sample ordinary drivers and owners of each reserved paint code with the
 // same generation number. A crew uniform must not replace the base rig.
 int fittings=0;
 for(int g=0;g<GANG_N;g++)for(int style=0;style<2;style++)for(int car=0;car<2;car++){
   for(unsigned j=1;j<=16;j++){
     VehS o{};o.kind=car?reinforcementCar[g]:GANG_VEH[g][0];o.gen=11223u+371u*j;
     o.col=rgb(GANG_VEH_COL[g][style]);o.driver=DR_GANG;
     test(roadCrew(o)==g,"livery",g,car);
     const bool onBike=VEH[o.kind].cls!=VC_CAR;
     auto l=onBike?driverLook(o):crewSeat(g,o.gen);
     auto original=CarArt::crewLook(o.gen,DR_GANG);
     if(onBike){o.driver=DR_CIVIL;original=driverLook(o);}
     test(l.scale==original.scale&&l.bulk==original.bulk&&l.fem==original.fem&&l.ndCrew==g,"fitting",g,j);
     if(j<=3){
       auto k=riderSkel(o,l,.21f);gLens={1.4f,1,0};m.clear();
       Outfit kit=outfitFor(k,l,0);drawPerson(b,k,l,0,Mood{},&kit);inspect(m,g,car);
     }
     fittings++;
   }
 }
 fprintf(stderr,"SEATS %d matched, %d mesh checks total, errors %d\n",fittings,poses,errors);fflush(stderr);
 gFacesNow=false;
}
void impactQA(){
 game.mode=Game::PLAY;LC::restore(0,false);
 vec3 p{678,.3f,-242};W.stream(p,{},true);p.y=W.ground(p.x,p.z,1.3f).y;
 player.toFoot(p,1.57f);player.sinceMode=1;player.ground=true;player.fadeT=0;
 for(int f=0;f<18;f++)game.advance(1.f/60,true);
 auto *c=LC::park(0,VK_SPORT,p,0xb62345,{0,0,1});
 test(c!=nullptr,"vehicle");if(!c)return;
 vec3 fd=yawDir(c->yaw());p=c->p+fd*1.78f;p.y=W.ground(p.x,p.z,p.y+.5f).y;
 Rng r(8731);auto l=roleLook(RL_WORKER,r);l.age=.42f;
 int i=life.hire(l,p,0);
 test(i>=0,"actor slot");if(i<0)return;
 auto &n=life.npc[i];life.release(i);n.p=p;n.gy=p.y;life.hitT[i]=-9;
 c->v=fd*19.f;life.me=p+vec3{4,0,0};long old=fx.marked,first=fx.asked;
 life.person(i,1.f/120,false);
 test(n.gored&&n.gone==31&&n.rag>=0,"impact",n.gone,n.rag);
 test(c->blood>0,"bodywork");test(fx.marked>=old+18,"road marks");
 int count=0;
 for(long j=first;j<fx.asked;j++){auto call=fx.log[j%Fx::LOG];if(call.what==Fx::A_SHEAR){
   count++;Fx a,b;a.run(call);b.run(call);test(a.ps.size()>40&&a.ps.size()==b.ps.size(),"fan size");
   for(size_t t=0;t<a.ps.size();t++)test(len(a.ps[t].v-b.ps[t].v)<.00001f,"fan replay");
 }}
 test(count==1,"spray count",count);
 if(n.rag>=0){
    auto &rag=life.rag[n.rag];
    for(int j=0;j<24;j++)rag.step(1.f/120);
    auto sk=rag.skel(l);Mesh m;MB b(&m);
    Life::goreParts(b,sk,l,n.gone,0,Mood{});
    bool finite=!m.i.empty();for(auto& x:m.v)finite=finite&&len2(x.p-p)<450;
    test(finite,"separation");test(rag.vcut==31,"rag");
 }
 fprintf(stderr,"VEHICLE speed 19 mask %u rag %d bodywork %.3f marks %ld spray %d errors %d\n",n.gone,n.rag,c->blood,fx.marked-old,count,errors);fflush(stderr);
}
void metroQA(){
 using namespace HAL::under;
 begin(0,177);
 for(int k=0;k<Z_N;k++){
   int i=hordeMake(k,1,1,me.p+vec3{1.8f,0,.25f},0);test(i>=0,"spawn",k);if(i<0)continue;
   Zed &z=zed[i];auto &B=zbody[i];zbakery().wait(B.cast);
   zedPose(z,.016f);unsigned old=zmask(z,B);zedGib(z,ZP_ARMR,{1,0,0},1);
   unsigned next=zmask(z,B);test((old&(1<<ZP_ARMR))&&!(next&(1<<ZP_ARMR))&&(next&(1<<(ZG_STUMP+ZP_ARMR))),"tear",k);
   zedPose(z,.016f);test(len(z.sk.j[J_HEAD]-z.p)<4,"head",k);
 }
 for(int a=0;a<ZCAST;a++){
   zbakery().wait(a);
   for(auto &h:zcast[a].lod){
     bool good=h.v.size()>0&&h.v.size()<65536&&h.v.size()==h.w.size();
     for(auto &v:h.v)good=good&&len2(v.p)<9&&len2(v.n)<4;
     for(auto &w:h.w)good=good&&w.a<ZB_N&&w.b<ZB_N&&w.c<ZB_N&&int(w.wa)+int(w.wb)<=255;
     for(auto v:h.i)good=good&&v<h.v.size();
     test(good,"metro binding",a,int(h.v.size()));
   }
 }
 fprintf(stderr,"HEADHUNT %d live kinds %d characters, 3 bindings each, errors %d\n",Z_N,ZCAST,errors);fflush(stderr);
}
}
int main(){
 if(!getenv("HALCYON_NOIR_QA")||!VO::init())return 91;
 quickFloats();plat::open("Halcyon actor checks",Window::onEvent);plat::labels(ink.label);
 saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
 fprintf(stderr,"READY %d\n",int(sizeof(Look)));fflush(stderr);
 posesQA();impactQA();metroQA();
 std::_Exit(errors?2:0);
}

