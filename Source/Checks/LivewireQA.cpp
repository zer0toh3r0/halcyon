// Run via CheckLivewire.py. Real renderer, fixed-step simulation and input
// binding tests, with no visible window, sound device or production saves.
#include "halcyon/Edition.inc"
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif
#include "chrome/Import.hpp"
static int failures=0;
static void check(bool good,const char *label){
  fprintf(stderr,"%s %s\n",good?"PASS":"FAIL",label);
  failures+=!good;fflush(stderr);
}
int main(){
  using namespace HAL;
  using namespace HAL::Chrome;
  using HAL::Chrome::rig;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!fopen("livewire.test","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Halcyon offline",Window::onEvent);plat::labels(ink.label);
  SaveData old;old.secs=150;old.cash=951;old.lc[0]=1;old.rides={{VK_VANTA,0x443399}};old.lcStarted=true;
  const std::string before=Saves::text(old);
  std::string legacy;
  for(size_t p=0;p<before.size();){
    auto s=before.substr(p,before.find('\n',p)+1-p);p+=s.size();
    if(s.rfind("hal.lc.chrome",0)&&s.rfind("hal.lc.neural",0))legacy+=s;
  }
  auto write=[](std::string path,const std::string& data){
    auto fp=fopen(path.c_str(),"wb");if(!fp)std::_Exit(85);
    fwrite(data.data(),1,data.size(),fp);fclose(fp);
  };
  write("GRIDLOCK 02 Last Call/Slot 03 - Run 0007/save.txt",legacy);
  write("GRIDLOCK 02 Last Call/slot-03.txt","7\n");
  write("GRIDLOCK 02 Last Call/Slot 03 - Run 0007/ifone.txt","sample");
  importMotorPool();
  auto card=Saves::inspect(3);
  check(card.used&&card.cash==951&&card.completed==1&&card.generation==7&&
        Saves::readBounded(card.dir+"/ifone.txt")=="sample","Motor Pool import");
  saves.boot();game.init();snd.join();snd.music=false;
  check(saves.begin(card,false),"load imported game");
  saves.off=true;
  front.leave();game.mode=Game::PLAY;
  check(hero.cash==951&&rig.owned==1&&missions.owns.size()&&missions.owns[0].first==VK_VANTA,"old car / cash / optics");
  constexpr int w=1536,h=864;
  auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
  std::vector<unsigned char> photo(w*h*4);
  R.quality=1;R.outputMode=0;R.headroom=1;
  gEnv.hour=22.3f;hero.heat=0;hero.hp=1;hero.armor=0;LC::restore(0,false);
  police.clear();speechBus::clear();
  int frame=0;View view;
  auto step=[&](int k=-1){
    game.in=Input();
    if(k>=0)game.in.hit[k]=game.in.down[k]=true;
    if(!(frame++%20))plat::pump();
    view=game.advance(1.f/60);
  };
  auto capture=[&](const char *name){
    for(int j=0;j<4;j++)game.draw(view,1.f/60,dest.fb,w,h,1);
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    auto f=fopen(name,"wb");if(!f)std::_Exit(87);
    fwrite(photo.data(),1,photo.size(),f);fclose(f);
    check(glGetError()==GL_NO_ERROR,name);
  };
  auto place=[&](vec3 p,float yaw){
    W.stream(p,{},true);player.toFoot(p,yaw);player.ground=true;player.sinceMode=1;player.fadeT=0;
    mcam.init=false;mcam.pitch=.07f;mcam.yaw=cam.yaw=hero.yaw=yaw;
    hero.look=yawDir(yaw);hero.heat=0;
    for(int i=0;i<34;i++)step();
  };
  rapid.build();
  int landings=0;
  for(auto &destination:rapid.all)if(destination.detail=="PATCH   /   Chrome clinic"){
    vec3 loc;float yaw=0;
    if(rapid.landing(destination,loc,yaw)&&len2(loc-destination.p)<4.84f&&yaw<0)++landings;
  }
  check(landings==5,"clinic fast travel");
  place(ChromeArt::point(0),-PI*.5f);
  check(panel.nearby()==0,"walk-up clinic");capture("clinic.rgba");
  step(K_ACT);check(panel.open&&panel.site==0&&panel.row==1,"clinic key");
  auto time=gTime;
  for(int j=0;j<15;++j)step();
  check(gTime==time,"menu pauses world");
  capture("shop.rgba");
  step(K_OK);check(panel.buying&&hero.cash==951,"confirmation before purchase");
  step(K_OK);check(hero.cash==771&&rig.active(CLOCK),"installed reflex");
  check(panel.operating(),"install opens treatment room");
  step(K_DOWN);check(panel.row==CLOCK&&panel.operating(),"treatment captures navigation");
  step(K_PAUSE);check(!panel.operating()&&panel.open&&hero.cash==771&&rig.active(CLOCK),"early skip is atomic");
  step(K_DOWN);step(K_OK);step(K_OK);check(hero.cash==531&&blades(),"installed blades");
  for(int j=0;j<133;j++)step();
  capture("fitting.rgba");
  step(K_OK);check(!panel.operating()&&panel.open&&hero.cash==531&&blades(),"skip after latch keeps blades");
  check(gTime==time,"cutscenes pause world");
  step(K_OLLIE);check(panel.operating()&&panel.preview,"clinic replay");
  step(K_OK);check(!panel.operating()&&hero.cash==531&&blades(),"replay is free");
  step(K_OK);check(!blades()&&hero.cash==531,"disable without loss");step(K_OK);
  for(int k=3;k<=4;k++){step(K_DOWN);step(K_OK);step(K_OK);step(K_OK);}
  check(hero.cash==61&&rig.active(TENDON)&&rig.active(WEAVE),"movement and armor");
  step(K_DOWN);step(K_OK);check(hero.cash==61&&!rig.active(SINK)&&!panel.operating(),"no credit");
  step(K_PAUSE);check(!panel.open&&game.mode==Game::PLAY,"close panel");
  hero.hurt(.5f);check(fabsf(hero.hp-.62f)<.001f,"weave mitigation");
  auto data=saves.take();data.secs=300;
  write(card.dir+"/save.txt",Saves::text(data));importMotorPool();
  check(Saves::inspect(3).cash==61&&Saves::readBounded("GRIDLOCK 02 Last Call/Slot 03 - Run 0007/save.txt")==legacy,"independent saves and no reimport");
  SaveData loaded;
  check(Saves::parse(Saves::inspect(3).data,loaded)&&loaded.hardware.owned==31&&loaded.hardware.enabled==31,"persisted hardware");
  place(hDoorstep,PI);
  step(K_INDY);check(panel.open&&panel.tab==1,"N opens Livewire");capture("wire.rgba");
  step(K_OK);check(gDash.pinOn&&len2(gDash.pin-ChromeArt::point(0))<.1f,"clinic pin");
  step(K_INDY);step(K_DOWN);step(K_OK);
  vec3 stand=NightMarket::nearest(hero.p);
  check(len2(gDash.pin-stand)<.05f,"vendor pin");
  step(K_HARD);check(rig.scan>7.8f&&rig.strain==24,"Trace pulse");
  for(int j=0;j<100;j++){step();if(j%3==0)game.draw(view,1.f/60,dest.fb,w,h,1);}
  capture("scan.rgba");
  auto &call=responders.calls[0];auto backup=call;
  call.site=hero.p;call.state=Responders::INBOUND;call.kind=0;call.flagged=false;
  auto was=hero.cash;panel.report();panel.scanPaid=0;panel.report();
  check(rig.cases==1&&hero.cash==was+60&&call.flagged,"report pays exactly once");
  call=backup;
  auto t0=gTime;step(K_TRE);
  for(int i=1;i<120;++i)step();
  fprintf(stderr,"WORLD %.3f seconds in 2 real seconds\n",gTime-t0);
  check(fabsf((gTime-t0)-.76f)<.03f&&rig.strain==72,"fixed-step reflex clock");
  capture("reflex.rgba");
  rig.stress(36);check(rig.crash>0&&!rig.scan&&!rig.slow&&!blades(),"overload and fail-safe");
  capture("overload.rgba");
  place(stand,PI/2);auto cash=hero.cash;
  step(K_ACT);step();check(hero.cash==cash-3&&hero.hp>.99f&&rig.coolant>44&&blades(),"vendor restores health and implants");
  rig.lock[0]=rig.lock[1]=0;
  place(hDoorstep,0);
  PadDriver driver;Held held;Gamepad::Raw raw;raw.slot=0;
  auto pad=[&](unsigned b){
    raw.keys=b;driver.step(held,raw,1.f/60,true);view=game.advance(1.f/60);
  };
  hero.cash=350;
  place(ChromeArt::point(1),-PI*.5f);
  pad(0);pad(Gamepad::ViewBtn|Gamepad::A);pad(0);
  pad(Gamepad::A);pad(0);pad(Gamepad::A);pad(0);
  check(panel.operating()&&panel.row==SINK,"Xbox clinic confirm");
  pad(Gamepad::A);pad(0);
  check(!panel.operating()&&panel.open&&hero.cash==130&&rig.active(SINK),"Xbox skip and one debit");
  pad(Gamepad::Y);pad(0);
  check(panel.operating()&&panel.preview,"Xbox hardware replay");
  pad(Gamepad::B);pad(0);pad(Gamepad::B);pad(0);
  rig.enabled&=~(1<<SINK);
  place(hDoorstep,0);
  pad(0);pad(Gamepad::ViewBtn|Gamepad::A);
  check(panel.open,"Xbox Livewire chord");pad(0);pad(Gamepad::West);pad(0);
  check(!panel.tab,"Xbox switch tab");capture("controller.rgba");pad(Gamepad::B);pad(0);
  check(!panel.open&&game.mode==Game::PLAY,"Xbox B returns");
  pad(Gamepad::ViewBtn|Gamepad::LB);pad(0);check(rig.scan>7,"Xbox Trace");
  pad(Gamepad::ViewBtn|Gamepad::RB);pad(0);check(rig.slow>4,"Xbox Reflex");
  check(game.mode==Game::PLAY,"no map on modifier release");
  for(int j=0;j<10;j++)pad(0);
  check(rig.slow>4,"no retrigger at sub-tick frame rates");
  raw.slot=-1;pad(0);
  front.sky=0;Wire::feed.clear();rig.phase=0;rig.front=85.999f;
  Wire::step(DT);check(rig.phase==1&&Wire::feed.size()==1,"weather news");
  for(int j=0;j<50;j++)Wire::step(1);
  check(gEnv.rain>.9f&&gEnv.wet>.9f,"cloudburst");
  front.sky=1;auto prev=rig.front;Wire::step(100);check(rig.front==prev,"manual weather honored");
  rig.scan=rig.slow=rig.coolant=rig.strain=0;
  hero.weapon=WP_FISTS;player.clip=&CL_JAB;
  player.blow();check(rig.strain==10,"blade combat hook");
  reset({});check(rig.owned==1&&rig.enabled==1&&!rig.cases&&!rig.scan&&!rig.slow&&!rig.strain&&Wire::feed.empty(),"fresh start clears live state");
  fprintf(stderr,"LIVEWIRE %d failures\n",failures);fflush(stderr);
  std::_Exit(failures?1:0);
}
