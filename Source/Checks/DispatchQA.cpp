// Actual campaign input and handoffs, isolated by CheckDispatch.py.
#include "halcyon/Edition.inc"
#include <fcntl.h>
#include <io.h>
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("dispatch.test","rb"))return 84;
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
  auto &d=UL::data;auto &msg=LC::sms;auto &p=IFone::phone;
  auto touch=[&](int x,int y){
    p.os.pointer(0,x,y);advance(1);p.os.draw();
    p.os.pointer(2,x,y);advance(1);p.os.draw();advance(2);
  };
  auto phone=[&](){
    IFone::hunt.pill=99;IFone::hunt.ping.clear();
    advance(1,K_PHONE);advance(194);
    if(IFone::S.app>=0){IFone::openApp(-1);advance(36);}
    p.os.draw();
    fprintf(stderr,"IFONE state room %d scene %d mode %d ready %d raised %d page %d\n",Bay::room,UL::scene,int(game.mode),int(p.os.ready()),int(p.raised),LC::page);
    check(p.raised&&p.os.ready(),"Handset raised");
  };
  auto lower=[&](){if(p.raised)advance(1,K_PHONE);advance(70);};
  hero.cash=7600;place(hDoorstep,0);speechBus::clear();gDash.line.clear();advance(210);
  cap("message-job");
  fprintf(stderr,"SMS %.2f visible %d job %d invited %d free %d\n",msg.age,msg.shown,msg.jobOffer(),d.invited,UL::freeStreet());
  check(msg.shown&&!msg.lineCard,"Last Call card visible");
  advance(1,K_SHOVE);check(d.quietJob==2&&!msg.shown&&!p.active(),"Dismiss job without opening phone");
  advance(177);cap("message-race");
  check(msg.shown&&msg.lineCard,"Spin uses same card surface");
  msg.point((msg.x+88)/ink.W,(msg.y+120)/ink.H,true);advance(1);
  check(d.quietLine==1&&!msg.shown&&!p.active(),"Click dismiss for Spin");
  SaveData a,b;a.underline=d;
  check(Saves::parse(Saves::text(a),b)&&b.underline.quietJob==2&&b.underline.quietLine==1,"Per-offer dismissal saved");
  LC::restore(1,true);UL::restore(b.underline);advance(190);cap("quiet");
  check(!msg.shown&&!msg.jobOffer()&&!msg.raceOffer(),"Reload cannot requeue dismissed cards");
  phone();cap("home");touch(172,167);cap("race");
  check(LC::page==3,"Underline widget opens separate inbox");
  touch(139,134);cap("jobs");check(LC::page==1,"Switch to Last Call");
  touch(365,134);check(LC::page==2,"Neighborhood retained");
  touch(585,133);touch(180,439);
  fprintf(stderr,"pit state %d %d %d %d %d\n",d.joined,Bay::room,UL::scene,LC::page,p.active());
  check(d.joined&&Bay::room==0&&UL::scene==0&&!LC::mission,"Start racing story from handset");
  if(UL::scene!=0)std::_Exit(1);
  advance(70,K_OLLIE);advance(1,K_ENTER);advance(88);check(Bay::room<0,"Left Pit through exit");
  phone();touch(152,172);touch(165,439);
  check(UL::menu.page==UL::BOARD&&UL::menu.row==0,"Phone opens Signal board");
  advance(1,K_OK);advance(1,K_OK);advance(1,K_OK);
  check(Raceway::active()&&!LC::mission,"Start Signal from IFONE with confirmation");
  if(!Raceway::active())std::_Exit(1);
  Raceway::abortRace();UL::racing(DT,false);
  d.chapter=6;d.seen=7;advance(176);cap("champion");
  check(msg.shown&&msg.lineCard,"New chapter can notify after earlier dismissal");
  msg.point((msg.x+43)/ink.W,(msg.y+90)/ink.H,true);advance(1);advance(200);cap("longrun");
  check(p.raised&&LC::page==3,"Open SMS deep-links to Spin");
  touch(162,440);check(UL::menu.page==UL::BOARD&&UL::menu.row>=6,"Champion can start Long Run from IFONE");
  UL::menu.close();advance(32);phone();touch(157,93);
  check(LC::page==1,"Last Call widget stays independent");
  touch(531,421);check(LC::pinned&&gDash.pinOn&&!LC::mission,"Original route-only action");
  touch(160,427);check(LC::mission==2&&d.chapter==6,"Start Last Call mission from handset");
  lower();
  int jobs=0;
  for(int j=1;j<=21;++j){
    if(visitHall.active())visitHall.leave();
    LC::restore(j-1,true);police.clear();hero.heat=0;gDash.search=false;hero.hp=1;rapid.active=false;
    UL::dispatch(UL::JOB_START);
    if(LC::mission==j&&(j!=7&&j!=21||visitHall.active()))jobs++;
    else fprintf(stderr,"FAILED JOB %d available %d mode %d markers %d\n",j,UL::freeStreet(),hero.mode,LC::markers);
  }
  check(jobs==21&&d.chapter==6,"All 21 briefing launches, including Exchange jobs");
  fprintf(stderr,"%d errors\n",errors);fflush(stderr);std::_Exit(errors?1:0);
}
