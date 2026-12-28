namespace NW {
struct Line{int scene,who;const char *text;int trust;};
static constexpr Line lines[]={
#include "career/Script.inc"
};
static bool validateBank(){
 if(std::size(lines)!=CareerVoice::takes.size()||std::size(lines)<220)return false;
 int cast[7]={},coverage[26]={};
 for(auto &l:lines){
   if(l.who<C_WREN||l.who>C_SOREL||!*l.text)return false;
   ++cast[l.who-C_WREN];if(l.scene>=0&&l.scene<26)++coverage[l.scene];
 }
 for(int n:cast)if(!n||n>cast[0])return false;
 for(int n:coverage)if(!n)return false;
 return true;
}
static constexpr const char *names[]={"Wren Calder","Ines Marlow","Ruben Osei","Priya Nand","Milo Trask","Halvard Renn","Ada Sorel"};
static float speak(int i){
 if(i<0||i>=int(CareerVoice::takes.size()))return 0;
 auto &p=CareerVoice::takes[i].pcm;
 LCVoice::pause(false);voiceTicket=LCVoice::play(p.data(),int(p.size()));return p.size()/24000.f;
}
void fieldRadio(int id){
 if(!duty||interior()||screen||quiet>0||LCVoice::playing()||(id<110&&!partner()))return;
 static unsigned cycle[20]={};
 if(id<100||id>119)return;
 int match[64],count=0;
 for(unsigned i=0;i<std::size(lines);i++)if(lines[i].scene==id&&count<64)match[count++]=i;
 if(!count)return;
 radio=match[cycle[id-100]++%count];radioLeft=speak(radio)+.15f;quiet=radioLeft+10;
}
struct Home {
 Hero body;
 decltype(Chrome::rig) rig;
 decltype(UL::data) fleet;
 decltype(front.tally) tally;
 Dash dash;
 float cap=5;
 bool first=false,parked=false,locked=false,remote=false,personalLocked=false;
 uint32_t gen=0;
} static home;
static vec3 homePin;
static bool homePinOn=false;
static int menu=0,row=0,agencyPick=1,selectedOrder=0;
static std::string status;
static void openScreen(int page){
 screen=true;menu=page;row=0;status.clear();
 if(!duty)loadFile();
}
static void dress(){
 hero.weapon=WP_FISTS;player.equipStreet();player.look=skaterLook();player.board=false;
 for(int i=0;i<WP_N;i++){
   bool issue=i==WP_FISTS||i==WP_BAT||i==WP_PISTOL||(rank()>=3&&i==WP_SHOTGUN)||(rank()>=5&&i==WP_SMG);
   hero.has[i]=issue;if(!issue)hero.ammo[i]=0;
 }
}
static void dismount(){
 Stop::clear();
 if(hero.mode==PM_ENTER)player.stopEnter();
 if(hero.veh>=0){
   auto &c=cars.v[hero.veh];c.driver=DR_NONE;c.in=VehCtl{};c.in.hand=true;c.siren=false;
 }
 player.toFoot(hero.p,hero.yaw);
}
static void clearLocal(){
 auto &w=Beat::shift;
 int remote=w.remote,deploy=w.deploy;float timers[15];std::copy_n(w.cooldown,15,timers);
 fieldClear();
 if(rank()==9){w.remote=remote;w.deploy=deploy;std::copy_n(timers,15,w.cooldown);}
 launched=false;
}
static void relocate(int d){
 dismount();clearLocal();file.station=d;hud.dist=-1;hud.askT=0;
 auto p=lobbyExit(d);W.stream(p,{},true);p=Player::freeNear(p,p.y+1);
 player.toFoot(p,PI*.5f);mcam.init=false;mcam.pitch=.08f;cam.yaw=mcam.yaw=hero.yaw;
 hero.hp=hero.armor=hero.stamina=1;hero.dead=hero.busted=false;hero.heat=hero.deadT=0;
 player.fadeT=0;player.ground=true;player.sinceMode=1;dress();gEvents.now.clear();gEvents.last.clear();
}
static int stepType=0,site=1,stamp=0;
static float sceneAge=0,elapsed=0,voiceLen=0,skipT=0,respawnT=0;
static bool heard=false,waitRelease=false;
static int roomStage=0;
static vec3 pos;
static float yaw=0,speed=0,phase=0;
static int spotlight=-1;
static int roomFor(int n){
 if(n==1)return 17;
 if(n==6)return 15;
 if(n==7||n==11)return 16;
 if(n==9||n==10)return 14;
 if(n>=16)return 0;
 return 1;
}
static void resetSet(){
 pos={0,0,4.7f};yaw=-PI*.5f;speed=phase=0;roomStage=0;
}
static void enterRoom(int d){
 silent();dismount();clearLocal();room=d;screen=false;resetSet();
 if(room<14){file.station=d;save();}
}
static const char *taskName(){
 if(patrolOnly)return "Free patrol";
 if(file.operation){
   if(file.operation==4)return file.stage==0?"Sweep the first block":file.stage==1?"Secure the second block":"Arrest the ringleader";
   if(file.operation==3)return "Back up the response team";
   if(file.operation==2)return "Intercept the stolen car";
   return "Take the local call";
 }
 return story[file.next].objective;
}
static Docket assignment(){
 if(!file.operation)return story[file.next];
 int d=(file.district+file.stage*3)%14;
 constexpr int patrol[]={WELFARE,CITATION,RUNNER,STOP,GETAWAY,HOLDOUT,INTERCEPT,WARRANT};
 constexpr int sweep[]={SURVEY,GETAWAY,SEIZURE};
 int type=file.operation==1?patrol[(file.shift+file.district)%std::min(8,rank()+2)]:file.operation==2?INTERCEPT:file.operation==3?SEIZURE:sweep[file.stage];
 return {type,d,taskName()};
}
static vec3 destination(){
 return stepType==ANNEX?door(4):launched&&stepType?fieldTarget():HCPD::station(site).p;
}
static void startBeat(){
 Stop::releaseActive();
 auto b=assignment();stepType=b.job;site=b.site;launched=false;respawnT=0;room=scene=-1;screen=false;
 gDash.clearJob();gDash.pinOn=false;silent();clockT=0;
 if(patrolOnly){stepType=0;site=file.station;fieldBegin(0,hero.p);return;}
 if(b.job>=100){
   dismount();fieldClear();scene=b.job-100;room=roomFor(scene);sceneAge=elapsed=voiceLen=skipT=0;
   heard=false;filmCue=-1;resetSet();speechBus::clear();return;
 }
 if(b.job==VAULT||b.job==ESCAPE){enterRoom(14);if(b.job==ESCAPE){pos={0,0,-2.5f};yaw=PI*.5f;}return;}
 if(b.job==POLICY){enterRoom(0);openScreen(6);return;}
 if(b.job==END){stepType=0;site=file.station;}
 if(b.job==ANNEX){site=4;fieldBegin(0,hero.p);return;}
 fieldBegin(0,hero.p);
 if(stepType)notice(taskName(),3);
}
static void progress(){
 if(!duty||file.next>=endBeat)return;
 int award=filmRank(story[file.next].job-100);
 if(award){file.kit=0;file.station=award>=7?0:1;}
 if(award||story[file.next].job==101||story[file.next].job==125)relocate(file.station);
 if(story[file.next].job==125)file.station=0;
 file.next++;save();startBeat();
}
static void finishCall(){
 file.calls=std::min(999999,file.calls+1);
 file.merit=std::min(999999,file.merit+4);
 if(!file.operation){progress();return;}
 if(file.operation==4&&file.stage<2){file.stage++;}
 else {
   file.shift=std::min(999999,file.shift+1);
   if(file.operation>1)file.ops=std::min(999999,file.ops+1);
   file.stage=file.operation=0;
 }
 save();startBeat();notice("Call closed   /   +4 merit");
}
static void stopDuty(){
 if(!duty||!save()){status="Storage unavailable. Please try again.";return;}
 silent();dismount();fieldClear();room=scene=radio=-1;duty=screen=joining=launched=patrolOnly=false;
 police.clear();police.cap=home.cap;Chrome::rig=home.rig;UL::data=home.fleet;UL::away=home.remote;front.tally=home.tally;
 if(auto *p=UL::activeCar())p->locked=home.personalLocked;
 hero=home.body;auto p=hero.p;W.stream(p,{},true);player.look=skaterLook();
 int id=hero.veh;player.toFoot(Player::freeNear(p,p.y+1),home.body.yaw);player.equipStreet();
 if(home.parked&&id>=0&&cars.v[id].on&&cars.v[id].gen==home.gen){
    auto &c=cars.v[id];c.locked=home.locked;
    if(!c.wrecked&&c.driver==DR_NONE)player.enter(id);
 }
 auto mode=hero.mode;int vehicle=hero.veh;auto where=hero.p;
 hero=home.body;hero.mode=mode;hero.veh=vehicle;hero.p=where;hero.v={};
 player.feel.reset(hero.weapon);optics.requested=home.first;mcam.init=false;
 gDash=home.dash;hud.dist=-1;hud.askT=0;gEvents.now.clear();gEvents.last.clear();LC::sms.sleep();
 gDash.say("OFF DUTY","Welcome back to Halcyon",0x82e4ff,2);
}
static bool enlist(bool fresh){
 if(auto why=denied()){status=why;return false;}
 if(!fresh&&!stored){status="No valid career in this slot";return false;}
 auto pin=gDash.pin;bool pinOn=gDash.pinOn;
 if(joining){gDash.pin=homePin;gDash.pinOn=homePinOn;}
 bool committed=saves.flushGame();
 gDash.pin=pin;gDash.pinOn=pinOn;
 if(!committed){status="Could not store your street checkpoint";return false;}
 auto backup=file;
 if(fresh){file=Record{};file.badge=2600+std::clamp(Campaign::active,1,99);}
 filePath=saves.dir;duty=true;patrolOnly=false;
 if(!save()){file=backup;duty=false;status="Cannot write this slot";return false;}
 silent();NightRadio::step(false,0,false,false);speechBus::clear();LC::sms.sleep();
 home.body=hero;home.rig=Chrome::rig;home.fleet=UL::data;home.tally=front.tally;home.cap=police.cap;
 home.first=optics.requested;home.dash=gDash;home.remote=UL::away;home.parked=hero.riding();
 if(joining){home.dash.pin=homePin;home.dash.pinOn=homePinOn;}
 if(auto *p=UL::activeCar()){home.personalLocked=p->locked;p->locked=true;}
 if(home.parked){auto &c=cars.v[hero.veh];home.gen=c.gen;home.locked=UL::activeCar()==&c?home.personalLocked:c.locked;c.locked=true;}
 joining=false;screen=false;quiet=0;noteT=0;optics.requested=false;
 police.clear();police.cap=0;Chrome::rig=Chrome::Circuit{};Chrome::rig.owned=Chrome::rig.enabled=0;
 gDash=Dash{};hero.cash=0;relocate(file.station);agencyPick=file.district;
 startBeat();return true;
}
static void intake(bool begin){
 if(!begin){joining=false;gDash.pinOn=homePinOn;gDash.pin=homePin;screen=false;return;}
 if(auto why=denied()){status=why;return;}
 if(!joining){homePin=gDash.pin;homePinOn=gDash.pinOn;}
 joining=true;screen=false;gDash.pinOn=true;gDash.pin=door(1);
 gDash.say("NIGHTWATCH","Report to HCPD Vice & Nightlife for intake",0x6eddff);
}
static void syncPin(){
 if(joining&&!duty){
   if(LC::mission||missions.cur>=0||Raceway::active()){joining=false;return;}
   gDash.pinOn=true;gDash.pin=door(1);gDash.blip(door(1),0x6ef1ff,BI_PRECINCT,true,"HCPD intake");
 }
 if(!duty||interior())return;
 gDash.goalOn=stepType!=0;
 if(stepType){
   gDash.goal=destination();gDash.blip(gDash.goal,0xffbc53,BI_GOAL,true,"Duty call");
 }
}
static void street(Input &k,float dt){
 if(!duty||interior())return;
 clockT+=dt;noteT-=dt;quiet-=dt;radioLeft-=dt;
 if(radioLeft<=0)radio=-1;
 hero.heat=0;police.cap=0;
 if(hero.dead||hero.busted||hero.hp<=0||respawnT>0){
   if(respawnT<=0){Stop::clear();respawnT=1.2f;}
   k=Input{};hero.deadT=0;
   if((respawnT-=dt)<=0){relocate(site);startBeat();notice("Back on duty   /   Try again");}
   return;
 }
 if(!Stop::busy()&&!launched&&stepType&&stepType!=ANNEX&&len(flat(hero.p-HCPD::station(site).p))<92){
   vec3 p=HCPD::station(site).p;
   p.x+=(file.next%2?1.f:-1.f)*(15.f+3.f*(file.next%3));p.z+=1.95f;
   fieldBegin(stepType,p,file.calls);launched=true;
   fieldRadio(partner()?100:110);
 }
 Stop::tick(k,dt);
 k.hit[K_REPLAY]=false;
 if(hero.mode==PM_FOOT&&k.hit[K_ENTER]&&player.canEnter()!=fieldVehicle()){
   k.hit[K_ENTER]=false;notice("Use your issued car   /   Request it on the phone");
 }
 int result=fieldTick(k,dt);
 k.hit[K_BOARD]=k.down[K_BOARD]=false;
 if(result<0){respawnT=.9f;notice("Call lost   /   Regrouping");}
 else if(result>0&&launched){finishCall();k=Input{};}
}
static void runFilm(Input &k,float dt){
 if(scene<0)return;
 sceneAge+=dt;elapsed+=dt;
 if(!k.down[K_OLLIE])waitRelease=false;
 skipT=k.down[K_OLLIE]&&!waitRelease?skipT+dt:0;
 if(skipT>.8f){waitRelease=true;silent();progress();return;}
 if(!heard&&sceneAge<1.6f)return;
 if(heard&&!(k.hit[K_ACT]||k.hit[K_OK])&&(elapsed<voiceLen+.35f||LCVoice::playing(voiceTicket)))return;
 silent();
 while(++filmCue<int(std::size(lines))){
   auto &l=lines[filmCue];if(l.scene!=scene)continue;
   if(l.trust&&((file.trust>=55)!=(l.trust>0)))continue;
   heard=true;elapsed=0;voiceLen=speak(filmCue);return;
 }
 progress();
}
}
