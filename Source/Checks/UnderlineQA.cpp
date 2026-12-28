// Actual campaign input and handoffs, isolated by CheckUnderline.py.
#include "halcyon/Edition.inc"
#include <fcntl.h>
#include <io.h>
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("underline.test","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Underline offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int width=1920,height=1080;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  LC::restore(1,true);police.clear();speechBus::clear();
  optics.requested=false;
  constexpr float dt=1.f/60;
  int shot=0,errors=0,tick=0;
  View view{};
  vec3 up{0,1,0};
  auto check=[&](bool ok,const char* what){
    fprintf(stderr,"%s %s\n",ok?"PASS":"FAIL",what);if(!ok)++errors;fflush(stderr);
  };
  auto advance=[&](int count,int key=-1){
    for(int n=0;n<count;n++){
      game.in=Input();
      if(key>=0){game.in.down[key]=true;game.in.hit[key]=!n;}
      if(!(tick++%16))plat::pump();
      view=game.advance(dt,true);
      gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.32f;gEnv.fog=.09f;
    }
  };
  auto place=[&](vec3 p,float yaw){
    W.stream(p,{},true);player.toFoot(p,yaw);player.ground=true;player.sinceMode=1;player.fadeT=0;
    mcam.init=false;mcam.pitch=.052f;mcam.yaw=cam.yaw=hero.yaw=yaw;
    hero.look=yawDir(yaw);hero.heat=0;hero.hp=1;hero.weapon=WP_FISTS;
    advance(48);
  };
  auto render=[&](View v,int passes,bool hud){
    game.photo.on=!hud;game.photo.guides=false;
    for(int i=0;i<passes;i++)game.draw(v,dt,dest.fb,width,height,1);
    game.photo.on=false;
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    if(glGetError()!=GL_NO_ERROR)std::_Exit(85);
  };
  auto cap=[&](const char *name){
    render(view,6,true);
    auto f=fopen((std::string(name)+".rgba").c_str(),"wb");
    if(!f||fwrite(photo.data(),1,photo.size(),f)!=photo.size())std::_Exit(88);
    fclose(f);
  };
  auto &d=UL::data;auto &s=UL::menu;
  hero.cash=240000;
  for(int m:{22,44}){
    missions.owns.clear();for(int j=0;j<m;j++)missions.owns.push_back({j,unsigned(0x10fbac+j)});
    UL::restore({});SaveData a,b;a.rides=missions.owns;a.underline=d;
    check(Saves::parse(Saves::text(a),b)&&b.underline.count()==m&&b.underline.fleet[m-1].col==unsigned(0x10fbac+m-1)&&b.rides==missions.owns,"22/44 collection and paint round-trip");
  }
  missions.owns={{VK_VANTA,0x114488},{VK_SPORT,0x22a172}};
  UL::restore({});
  check(d.count()==2&&d.fleet[0].kind==VK_VANTA&&d.fleet[1].id==2,"Legacy fleet migration");
  int end=0,voiced=0;
  for(auto &c:UL::script){
    if(c.start!=end||c.frames<1200||c.start+c.frames>int(RaceVoice::pcm.size()))break;
    int peak=0;for(int a=c.start;a<c.start+c.frames;++a)peak=std::max(peak,abs(int(RaceVoice::pcm[a])));
    if(peak>100)++voiced;
    end=c.start+c.frames;
  }
  check(voiced==108&&end==int(RaceVoice::pcm.size()),"108 dialogue regions present and audible");
  place(hDoorstep,0);speechBus::clear();gDash.line.clear();advance(290);
  fprintf(stderr,"Free %d LC %d mission %d cur %d line %d idle %.2f mode %d page %d heat %d\n",UL::freeStreet(),LC::ready(),LC::mission,missions.cur,int(gDash.line.size()),UL::idle,int(hero.mode),int(LC::page),int(hero.heat));
  check(d.invited,"Free roam invitation");
  IFone::garageRequested=true;advance(2);
  check(s.page==UL::HUB,"Phone opens Garage");
  cap("phone");advance(1,K_DOWN);advance(1,K_OK);advance(1,K_OK);
  check(d.joined&&!s.page,"Accept Spin's invite");
  place(Bay::door(0),0);advance(1,K_ACT);advance(169);
  check(UL::scene==0&&UL::aired,"Pit scene triggers");
  if(UL::scene!=0)std::_Exit(1);
  cap("intro");advance(50,K_OLLIE);
  check(UL::scene<0&&d.seen==1,"Skip returns to Pit");
  auto start=[&](int n){
    Bay::action(0,0,-1);
    if(n>=6)UL::board(n);
    advance(1,K_OK);advance(1,K_OK);advance(1,K_OK);
    if(!Raceway::active())fprintf(stderr,"event %d page %d msg %s free %d\n",n,s.page,s.status.c_str(),UL::freeStreet());
    check(Raceway::active(),"Confirmed race start");
    if(!Raceway::active())std::_Exit(1);
  };
  auto finish=[&](){
    auto &q=missions.race;
    q.count=0;
    for(int k=0;k<64&&Raceway::active();++k){
      auto *v=missions.veh(0);
      if(!v)break;
      hero.p=v->p=q.g(q.at);UL::racing(DT,false);
    }
    check(!Raceway::active(),"Finish handoff");
  };
  for(int n=0;n<6;++n){
    start(n);finish();advance(3);
    check(d.chapter==n+1&&UL::scene==n+1,"Advance and launch the next chapter");
    if(UL::scene!=n+1)std::_Exit(1);
    if(n==3){advance(138);cap("static");}
    advance(52,K_OLLIE);
  }
  check(d.count()==8&&d.fleet[7].kind==VK_VANTA&&d.fleet[7].origin==4&&d.fleet[0].id!=d.fleet[7].id,"Five prizes, project and two independent Vantas");
  if(d.count()!=8)std::_Exit(1);
  Bay::action(0,1,-1);advance(1,K_UP);advance(16);cap("garage");
  s.close();UL::openMenu(UL::HUB);UL::bench(2);
  advance(9);cap("workshop");
  int old=d.fleet[2].tune.finish,cash=hero.cash;
  // Cycle through every studio variant, preserve mechanical upgrades, undo,
  // then buy the new finish and decal and verify their saved upper IDs.
  advance(1,K_UP);advance(1,K_UP);
  check(s.row==UL::STYLE,"Studio collection keyboard access");
  int motor=d.fleet[2].tune.motor;
  for(int j=0;j<5;++j){
    advance(1,K_RIGHT);
    check(s.lookIndex==j+1&&s.draft.tune.motor==motor,"Style preview preserves powertrain");
    if(!j){advance(6);cap("studio");}
  }
  advance(1,K_RIGHT);
  check(!s.lookIndex&&UL::price(d.fleet[2],s.draft)==0,"Revert to original style for free");
  advance(1,K_RIGHT);
  int quote=UL::price(d.fleet[2],s.draft);
  advance(1,K_OK);advance(1,K_OK);
  check(quote>0&&hero.cash==cash-quote&&d.fleet[2].tune.finish==6&&d.fleet[2].tune.livery==7,"Ceramic and Prism billed at quoted price");
  s.close();UL::openMenu(UL::HUB);UL::bench(2);
  { SaveData a,b;a.underline=d;a.rides=missions.owns;
    check(Saves::parse(Saves::text(a),b)&&b.underline.count()>2&&b.underline.fleet[2].tune.finish==6&&b.underline.fleet[2].tune.livery==7,"Studio paint persists through reload"); }
  old=d.fleet[2].tune.finish;cash=hero.cash;
  advance(1,K_LEFT);advance(1,K_OK);advance(1,K_PAUSE);
  check(!s.ask&&d.fleet[2].tune.finish==old&&hero.cash==cash,"Cancel keeps cash and original paint");
  advance(1,K_OK);advance(1,K_OK);
  check(d.fleet[2].tune.finish!=old&&hero.cash<cash,"Upgrade billed and installed");
  auto snapshot=[&](){
    SaveData a,b;a.underline=d;a.rides=missions.owns;
    bool ok=Saves::parse(Saves::text(a),b);
    check(ok&&b.underline.count()==d.count()&&b.underline.chapter==6&&b.underline.fleet[2].tune.finish==d.fleet[2].tune.finish,"Save serialization and reload");
    if(!ok||b.underline.count()!=d.count())std::_Exit(1);
    missions.owns=b.rides;UL::restore(b.underline);
  };
  s.close();UL::openMenu(UL::HUB);UL::board(4);advance(1,K_RIGHT);
  check(s.diff==2,"Champion rematch retains original pace");
  UL::board(16);advance(1,K_OK);advance(20);cap("entry");s.close();
  auto stake=d.fleet.back();int who=Raceway::event(16).rival;
  start(16);
  missions.veh(0)->wrecked=true;UL::racing(DT,false);
  check(!Raceway::active()&&d.find(stake.id)<0&&d.held[who].id==stake.id,"Lose exact stake on wreck");
  if(Raceway::active())std::_Exit(1);
  snapshot();
  check(d.held[who].id==stake.id&&UL::rival(who).col==stake.col,"Opponent retains exact build after reload");
  start(16);finish();
  check(d.find(stake.id)>=0&&!d.held[who].id&&d.count()==8,"Win back same build once");
  start(16);finish();
  check(d.count()==9&&d.swap[who]==1,"Win a rival's signed car");
  snapshot();
  place(Bay::door(2),0);advance(4);
  bool ok=UL::deliver(d.fleet[2]);
  check(ok&&UL::activeCar()&&UL::activeCar()->tune.finish==d.fleet[2].tune.finish,"Curbside delivery preserves tune");
  check(UL::store()&&!UL::activeCar(),"Store the personal car");
  Bay::enter(2);Bay::action(2,2,VK_CIVIC);cash=hero.cash;
  advance(1,K_OK);advance(1,K_OK);check(d.count()==10&&hero.cash<cash,"Buy in showroom");
  advance(1,K_OLLIE);check(UL::onTrial()&&hero.veh>=0,"Test drive starts");
  UL::trialStep(70);check(!UL::onTrial()&&hero.veh<0&&d.count()==10,"Demonstrator returned");
  Bay::enter(3);Bay::action(3,3,-1);advance(1,K_UP);cash=hero.cash;
  check(s.page==UL::CUT,"Salvage counter opens");
  if(s.page!=UL::CUT)std::_Exit(1);
  advance(1,K_OLLIE);advance(2);cap("parts");
  check(s.page==UL::BENCH&&s.draft.tune.livery>0&&UL::price(d.fleet.back(),s.draft)>0,"Rotating night parts offered");
  advance(1,K_PAUSE);check(s.page==UL::CUT&&hero.cash==cash,"Back to counter without payment");
  advance(1,K_OK);advance(1,K_OK);check(d.count()==9&&hero.cash>cash,"Chop shop sells one instance");
  s.close();Bay::leave();place(Bay::door(1),0);
  UL::openMenu(UL::HUB);advance(1,K_OK);advance(3);cap("collection");
  check(UL::showcase()&&Bay::room<0&&s.page==UL::STORE,"Phone shows vehicle without moving player inside");
  s.close();cash=hero.cash;start(17);Raceway::abortRace();UL::racing(DT,false);
  check(!Raceway::active()&&d.count()==9&&hero.cash==cash,"No transfer on pink-slip withdrawal");
  Bay::enter(0);Bay::action(0,4,4);advance(1,K_OK);advance(1,K_OK);advance(1,K_OK);advance(1,K_OK);
  check(Raceway::active(),"Idle accepts rematch");
  if(Raceway::active())finish();
  check(d.count()==9&&UL::after==-1&&d.chapter==6,"Cash rematch, no duplicate title or cutscene");
  place(Bay::door(0),0);int success=0;
  for(int j:{0,1,2,3,4,5,6}){
    if(j)place(Bay::door(j),0);
    if(UL::deliver(d.fleet[2])){
      auto p=UL::activeCar()->p;
      float length=len(flat(p-hero.p));check(length>=14.9f&&length<=45.1f,"Street delivery radius");
      success++;
    }else check(d.count()==9&&!s.status.empty(),"Safe delivery decline");
  }
  check(success>=4,"Delivery coverage");
  int activeId=d.active;UL::store();
  fprintf(stderr,"Delivered at %d/7 sites, last ID %d\n",success,activeId);
  // A full timed pass through each scene. Render the first close-up of
  // each role and feed every dialogue callback exactly 735 frames per tick.
  LCVoice::Channel channel;
  int fired=0,frames=0;
  bool faces[17]{};float peaks[108]{};
  Bay::enter(0);
  for(int n=0;n<7;n++){
    UL::roll(n);
    int prior=-1;
    for(int q=0;q<12500&&UL::scene==n;++q){
      advance(1);game.mix();++frames;
      float left[735]{},right[735]{},a[735]{},b[735]{};
      channel.mix(left,right,a,b,735);
      if(!UL::aired||UL::scene<0)continue;
      int k=UL::lineIndex;
      auto &c=UL::script[k];
      if(k!=prior){
        if(c.start+RaceVoice::pcm.data()!=LCVoice::source.load()||LCVoice::length.load()!=c.frames)++errors;
        prior=k;++fired;
      }
      for(auto x:a)peaks[k]=std::max(peaks[k],fabsf(x));
      if(!faces[c.actor]&&UL::lineTime>.65f&&len(view.eye-view.at)<2.1f){
        faces[c.actor]=true;
        cap(fmt("talk-%02d",c.actor).c_str());
      }
    }
    check(UL::scene==-1,"Scene ends automatically");
  }
  int heard=0;for(float x:peaks)if(x>.01f&&x<1.01f)++heard;
  fprintf(stderr,"Complete timeline %.2fs, %d cues, %d audible through LCVoice\n",frames/60.f,fired,heard);
  check(fired==108&&heard==108,"Every race voice reaches the mixer");
  fprintf(stderr,"%d errors\n",errors);fflush(stderr);std::_Exit(errors?1:0);
}
