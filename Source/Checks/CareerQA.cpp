// Controlled simulation and presentation checks. No code path in the retail game.
#include "halcyon/Edition.inc"
#include <psapi.h>
int main(int argc,char **argv){
 using namespace HAL;
 bool views=false,bench=false,soak=false;
 for(int i=1;i<argc;i++){if(!strcmp(argv[i],"--views"))views=true;if(!strcmp(argv[i],"--bench"))bench=true;if(!strcmp(argv[i],"--soak"))soak=true;}
 if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("duty.test","rb"))return 84;
 if(!VO::init()||!NW::validateBank())return 91;
 quickFloats();plat::open("Nightwatch career QA",Window::onEvent);plat::labels(ink.label);
 saves.boot();game.init();snd.join();snd.music=false;saves.off=true;game.mode=Game::PLAY;
 int ok=0,bad=0;
 auto check=[&](bool good,const std::string &name){fprintf(stderr,"%s %s\n",good?"PASS":"FAIL",name.c_str());(good?ok:bad)++;fflush(stderr);};
 constexpr int w=1920,h=1080;
 auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
 R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
 View v;constexpr float dt=1.f/60;int count=0;
 auto step=[&](int key=-1){
  if(++count%8==0)plat::pump();
  game.in=Input{};if(key>=0)game.in.hit[key]=game.in.down[key]=true;
  v=game.advance(dt,true);game.mix();float l[735],r[735];snd.Mixer::render(l,r,735);
 };
 auto capture=[&](const std::string &label){
  if(!views)return;
  for(int i=0;i<5;i++){plat::pump();game.draw(v,dt,dest.fb,w,h,1);}
  std::vector<unsigned char> data(w*h*4);glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);
  glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data.data());
  FILE *fp=fopen((label+".rgba").c_str(),"wb");if(!fp)std::_Exit(85);fwrite(data.data(),1,data.size(),fp);fclose(fp);
  check(glGetError()==GL_NO_ERROR,"Draw "+label);
 };
 auto now=[](){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();};
 auto perf=[&](bool chief){
  if(!bench)return;
  for(int q:{Renderer::NATIVE,Renderer::ADAPTIVE,Renderer::PERFORMANCE}){
    R.quality=q;double t0=0,proc=0,gpu=0,prior=0;double timing[240];
    auto cpu=[](){FILETIME a,b,k,u;GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
      auto ms=[](FILETIME t){return ((double)t.dwHighDateTime*4294967296.+t.dwLowDateTime)*.0001;};return ms(k)+ms(u);};
    for(int i=-42;i<240;i++){
     if(!i){glFinish();t0=prior=now();proc=cpu();}
     hero.hp=hero.armor=1;hero.dead=hero.busted=false;police.grip=999;
     if(!chief){hero.heat=5;police.spotted();}
     step();game.draw(v,dt,dest.fb,w,h,R.sceneScale(w,h));
     if(i>=0){double x=now();timing[i]=R.own=float((x-prior)*1000.);prior=x;gpu+=R.gpuMs;}
    }
    glFinish();double ms=(now()-t0)*1000./240;proc=(cpu()-proc)/240;std::sort(timing,timing+240);
    PROCESS_MEMORY_COUNTERS_EX c{};c.cb=sizeof(c);
    GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&c,sizeof(c));
    fprintf(stderr,"PERF %s %s %.1f FPS mean %.2f p95 %.2f CPU %.2f GPU %.2f working %zu private %zu MiB\n",chief?"Chief":"Five",q==Renderer::NATIVE?"Native":q==Renderer::PERFORMANCE?"Performance":"Adaptive",1000/ms,ms,timing[228],proc,gpu/240,size_t(c.WorkingSetSize>>20),size_t(c.PrivateUsage>>20));fflush(stderr);
  }
 };
 LC::restore(1,true);police.clear();speechBus::clear();
 vec3 p=NW::lobbyExit(1);W.stream(p,{},true);player.toFoot(p,-PI*.5f);hero.hp=1;hero.armor=.63f;hero.cash=8373;hero.heat=0;
 mcam.init=false;mcam.pitch=.04f;mcam.yaw=cam.yaw=hero.yaw;player.ground=true;player.fadeT=0;
 hero.weapon=WP_PISTOL;player.equipStreet();hero.ammo[WP_PISTOL]=79;
 for(int i=0;i<28;i++)step();
 check(C_ROLES==34&&C_WREN==27&&C_SPIN==26&&VK_N==44,"Append-only cast and fleet");
 check(NW::validateBank()&&VO::lines.size()==241&&std::size(NightBand::takes)==69,"Career and legacy voice banks");
 int played=0;LCVoice::Channel ch;LCVoice::stop();LCVoice::pause(false);
 for(int i=0;i<(int)std::size(NW::lines);i++){
   NW::speak(i);float peak=0;int left=44100*20;
   while(LCVoice::playing()&&left>0){
     float a[512]={},b[512]={},c[512]={},d[512]={};ch.mix(a,b,c,d,512);
     for(float sample:c)peak=std::max(peak,fabsf(sample));
     left-=512;
   }
   if(peak>.001f)played++;
 }
 fprintf(stderr,"Voice check %d of %zu\n",played,std::size(NW::lines));check(played==std::size(NW::lines),"Every career line reaches dialogue mixer");
 NW::silent();saves.dir=getenv("APPDATA");saves.off=false;saves.on=saves.ours=true;
 hero.heat=.6f;check(NW::denied()!=nullptr,"Wanted blocks intake");police.clear();
 LC::mission=2;check(NW::denied()!=nullptr,"Story blocks intake");LC::mission=0;
 // Exercise the real IFONE hit area, including release into the city input path.
 IFone::hunt.pill=99;IFone::hunt.ping.clear();
 UL::data.quietJob=2;UL::data.quietLine=1;
 LC::sms.sleep();
 step(K_PHONE);for(int j=0;j<197;j++)step();
 if(IFone::S.app>=0){IFone::openApp(-1);for(int j=0;j<36;j++)step();}
 auto &phone=IFone::phone;phone.os.draw();check(phone.raised&&phone.os.ready(),"Handset raised");
 capture("HomePhone");
 phone.os.pointer(0,563,317);step();phone.os.draw();phone.os.pointer(2,563,317);step();phone.os.draw();step();step();
 check(NW::screen&&!NW::active(),"Recruitment app");capture("App");
 step(K_OK);check(NW::joining&&gDash.pinOn&&len(gDash.pin-NW::door(1))<.1f,"Intake pinned");
 player.toFoot(NW::door(1),-PI*.5f);step(K_ACT);
 check(NW::active()&&NW::scene==0&&NW::room==1,"Station door and recruitment");
 if(!NW::active()){fprintf(stderr,"Intake error %s\n",NW::status.c_str());std::_Exit(4);}
 auto profile=Saves::readBounded(saves.dir+"/save.txt");auto personal=NW::home.body;auto progress=LC::progress;
 check(!profile.empty()&&NW::stored&&Chrome::rig.enabled==0&&!hero.has[WP_RPG],"Personal profile committed before duty");
 bool valid=true;int awarded=0,scenes=0,calls=0;
 for(int turn=0;turn<90&&NW::file.next<NW::endBeat;turn++){
   int cursor=NW::file.next;
   if(NW::scene>=0){
    int n=NW::scene;scenes++;
    NW::sceneAge=1.8f;step();
    check(NW::heard&&NW::lines[NW::filmCue].scene==n&&LCVoice::playing(NW::voiceTicket),fmt("Scene %d begins with voice",n));
    if(n==0||n==1||n==6||n==7||n==10||n==11||n==19||n==24||n==25){
      for(int q=0;q<28;q++)step();
      if(n==0){step(K_ACT);step(K_ACT);}
      if(n==10)step(K_ACT);
      if(n==11)for(int j=0;j<3;j++)step(K_ACT);
      if(n==25)for(int j=0;j<4;j++)step(K_ACT);
      capture(fmt("Film%02d",n));
    }
    if(n==1){
      for(int j=0;NW::scene==n&&j<3000;++j)step();
      check(NW::scene!=n,"Unit 26 runs through every line and hands over to live play");
    }else for(int j=0;NW::scene==n&&j<24;++j)step(K_ACT);
    if(auto r=NW::filmRank(n)){valid&=r==++awarded&&NW::rank()==r;}
    if(n==10)check(!NW::partner()&&NW::stepType==NW::ESCAPE,"Ridge Street handoff");
    if(n>10)valid&=!NW::partner();
   }else if(NW::stepType==NW::ANNEX){
     NW::relocate(4);player.toFoot(NW::door(4),-PI*.5f);step(K_ACT);
     check(NW::room==14,"Annex door");capture("Annex");
     for(int j=0;j<2;j++){
       for(int i=0;i<220&&len(flat(NW::indoorGoal()-NW::pos))>.95f;i++){
         auto dir=NW::indoorGoal()-NW::pos;NW::yaw=atan2f(dir.z,dir.x);step(K_UP);
       }
       check(len(flat(NW::indoorGoal()-NW::pos))<2.1f,"Walk to the records and the recorder");
       step(K_ACT);
     }
   }else if(NW::room==14){NW::pos=NW::indoorGoal();step(K_ACT);}
   else if(NW::menu==6&&NW::screen){step(K_OK);}
   else{
     // Field actions and pilot transitions are exercised independently in CareerField.cpp.
     if(NW::site!=NW::file.station||len(hero.p-HCPD::station(NW::site).p)>90)NW::relocate(NW::site);
     for(int i=0;i<25;i++)step();
     check(NW::launched&&NW::stepType==NW::Beat::shift.run.job&&gDash.goalOn&&!hero.stars(),fmt("Field assignment %d",cursor));
     if(calls==0){capture("Patrol");step(K_PHONE);capture("Duty");step(K_PAUSE);}
     if(calls==3)capture("Stop");
     if(calls==5)capture("Chase");
     if(calls==9)capture("Evidence");
     if(!calls){
       vec3 who=NW::fieldTarget();
       player.toFoot(who+vec3{.8f,0,0},PI);step();step(K_ACT);step();step(K_ACT);
       check(NW::Beat::shift.run.done,"Clerk interaction accepted");
       for(int q=0;q<65&&NW::file.next==cursor;q++)step(); // includes the 340 ms feedback period
       check(NW::file.next==cursor+1,"Talk to the clerk and request help with E");
     }else NW::finishCall();
     ++calls;
   }
   if(cursor==NW::file.next){check(false,fmt("Stalled at %d, room %d, scene %d",cursor,NW::room,NW::scene));break;}
   NW::Record re{};valid&=NW::decode(Saves::readBounded(saves.dir+"/"+NW::saveName),re)&&re.next==NW::file.next;
 }
 check(valid&&awarded==9&&scenes==26&&calls>=15&&NW::rank()==9,"Nine ranks, 26 scenes, all checkpoint records");
 check(NW::reform()&&NW::room==0,"Chief office and policy");
 if(NW::rank()!=9)std::_Exit(7);
 for(int d=0;d<14;d++){
   NW::enterRoom(d);NW::hall.buildHall(d);NW::roomTime=3;
   v=NW::camera();check(NW::hall.clear(NW::pos),"Clear entrance "+std::string(NW::house[d]));
   v.eye={-1.11f,1.9f,6.91f};v.at={.51f,1.84f,-3.3f};v.fov=1.08f;
   capture(fmt("Desk%02d",d));
 }
 NW::enterRoom(0);v=NW::camera();NW::openScreen(4);capture("Command");NW::select(61);
 check(!NW::reform()&&NW::file.policy==2,"Dissolve policy");
 NW::select(60);NW::leaveRoom();for(int i=0;i<8;i++)step();
 check(NW::fieldVehicle()>=0&&NW::chiefCar(NW::fieldVehicle()),"Chief vehicle assigned");
 for(int op=2;op<=4;op++){
  NW::agencyPick=0;NW::select(40+op);step();
  if(views){for(int i=0;i<24;i++)step();capture(fmt("Watch%d",op));}
  check(NW::file.operation==op&&NW::launched,"Chief operation "+std::to_string(op));
  int n=op==4?3:1;while(n--)NW::finishCall();
 }
 check(NW::file.ops==3&&NW::file.operation==0,"All Chief operation returns");
 NW::fieldCommand(NW::DETAIL);for(int i=0;i<20;i++)step();
 check(NW::Beat::shift.detailBot.on&&NW::Beat::shift.detail[0].on&&!NW::fieldCommand(NW::DETAIL),"Detail and cooldown");
 if(views){
   auto p=NW::Beat::shift.detailBot.p;v.eye=p+vec3{3.62f,2.1f,5.6f};v.at=p+vec3{0,1.45f,0};v.fov=.94f;capture("Escort");
 }
 perf(true);
 if(soak){
   // Repeated station changes used to watch for leaked GPU meshes, actor pools and audio.
   size_t first=0,last=0;
   for(int pass=0;pass<14;++pass){
     for(int d=0;d<14;++d){
       NW::enterRoom(d);NW::hall.buildHall(d);v=NW::camera();
       for(int j=0;j<4;j++){step();game.draw(v,dt,dest.fb,w,h,1);}
       if(glGetError()!=GL_NO_ERROR)check(false,"Precinct streaming");
     }
     glFinish();PROCESS_MEMORY_COUNTERS_EX c{};c.cb=sizeof(c);
     GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&c,sizeof(c));
     last=size_t(c.PrivateUsage>>20);if(pass==3)first=last;
     fprintf(stderr,"Precinct cycle %d private %zu working %zu MiB\n",pass+1,last,size_t(c.WorkingSetSize>>20));fflush(stderr);
   }
   check(first>0&&last<first+112,"196 station changes stay within memory budget after warmup");
   NW::leaveRoom();
 }
 check(saves.flushGame()&&Saves::readBounded(saves.dir+"/save.txt")==profile,"Normal save unchanged during duty");
 NW::stopDuty();
 check(!NW::active()&&!NW::interior()&&hero.cash==personal.cash&&hero.weapon==personal.weapon&&hero.ammo[WP_PISTOL]==personal.ammo[WP_PISTOL]&&progress==LC::progress&&police.cap==5,"Return restores normal mode");
 NW::loadFile();check(NW::stored&&NW::file.ops==3,"Reload career from this slot");
 check(NW::enlist(false)&&NW::rank()==9&&!NW::partner(),"Chief resume without replacing partner");
 // Geometry QA covers the actual dressed meshes in the front seats, not only the joint centres.
 for(int model:{VK_POLICE,VK_SPORT,VK_REQUIEM,VK_SUV}){
   VehS o{};o.kind=model;o.q={0,0,0,1};
   for(int seat:{0,1})for(int who:{C_WREN,C_DEX}){
     auto l=castLook(who);l.lcSeated=true;
     Skel sk=seat?carSkel(o,l,0,seat):driverSkel(o);
     Mesh art;MB writer(&art);drawPerson(writer,sk,l,0,Mood{});
     float peak=-10;
     for(auto &vertex:art.v)peak=std::max(peak,vertex.p.y);
     float margin=carArt.info[model].roofY-peak;
     check(margin>=.015f,fmt("Cabin %d seat %d actor %d headroom %.3fm",model,seat,who,margin));
   }
 }
 NW::select(42);step();
 const int savedStep=NW::file.next;
 NW::openScreen();NW::select(15);step();
 check(NW::patrolOnly&&!NW::stepType&&!NW::launched&&NW::file.operation==2,"Pause dispatch for street patrol");
 NW::openScreen(7);capture("Guide");NW::screen=false;
 step(K_METHOD);step(K_T);
 check(rapid.active&&rapid.group==CityTravel::POLICE&&rapid.list.size()==14,"Open police tab on duty");
 capture("Precincts");
 step(K_PAUSE);step(K_METHOD);step();
 for(int d=0;d<14;d++){
    rapid.open();rapid.filter(CityTravel::POLICE);rapid.pick=d;
    check(rapid.travel()&&NW::nearDoor()==d&&NW::file.next==savedStep,fmt("Fast travel to precinct %d",d));step();
    step(K_ACT);check(NW::room==d,"Lobby entry");if(NW::interior())step(K_ENTER);
    step();
 }
 NW::openScreen();NW::select(16);step();
 check(!NW::patrolOnly&&NW::file.operation==2&&NW::launched,"Resume operation after travel");
 NW::select(40);
 NW::stopDuty();saves.off=true;
 perf(false);
 fprintf(stderr,"Career QA %d passed %d failures\n",ok,bad);fflush(stderr);std::_Exit(bad?1:0);
}
