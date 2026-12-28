#include "halcyon/Edition.inc"
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!fopen("livewire.test","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Halcyon offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;
  constexpr int w=1536,h=864;
  auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
  std::vector<unsigned char> photo(w*h*4);
  R.quality=1;R.outputMode=0;R.headroom=1;
  View v;
  auto run=[&](int count,bool skip=false){
    for(int k=0;k<count;k++){
      game.in=Input();
      game.in.down[K_OLLIE]=skip;
      if(k%12==0)plat::pump();
      v=game.advance(1.f/60);
      if(k%3==0)game.draw(v,1.f/60,dest.fb,w,h,1);
    }
  };
  auto capture=[&](const char *name){
    game.draw(v,1.f/60,dest.fb,w,h,1);
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    auto f=fopen(name,"wb");if(!f)std::_Exit(87);
    fwrite(photo.data(),1,photo.size(),f);fclose(f);
    if(glGetError())std::_Exit(84);
    fprintf(stderr,"SHOT %s\n",name);fflush(stderr);
  };
  run(140);capture("title.rgba");
  if(!saves.begin(Saves::inspect(2),true)||!LC::opening||!saves.pendingOpening)std::_Exit(52);
  front.leave();game.mode=Game::PLAY;
  run(110);capture("opening.rgba");
  run(120,true);run(112);capture("mission.rgba");
  bool first=LC::mission==1&&gDash.goalOn&&!LC::opening&&!LC::scene&&Chrome::rig.owned==1&&Saves::inspect(2).used;
  fprintf(stderr,"MISSION %d  goal %d  opened %d  chrome %d  saved %d\n",LC::mission,gDash.goalOn,LC::openedNight,Chrome::rig.owned,Saves::inspect(2).used);
  game.in.hit[K_INDY]=true;v=game.advance(1.f/60);
  bool ok=Chrome::panel.open;run(3);capture("mission-wire.rgba");
  game.in.hit[K_PAUSE]=true;v=game.advance(1.f/60);run(3);
  first=first&&ok&&LC::mission==1&&gDash.goalOn&&game.mode==Game::PLAY;
  if(!saves.toTitle())first=false;
  auto card=Saves::inspect(2);
  SaveData parsed{};
  bool clean=Saves::parse(card.data,parsed)&&parsed.lcFurnace&&parsed.hardware.owned==1&&parsed.lcOpened;
  fprintf(stderr,"BOOT %d  saved handoff %d\n",first,clean);fflush(stderr);
  std::_Exit(first&&clean?0:1);
}