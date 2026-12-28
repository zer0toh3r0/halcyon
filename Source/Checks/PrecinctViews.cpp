// Optional photo audit. Isolated by CheckPrecincts.py, native target, no visible window.
#include "halcyon/Edition.inc"
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("precinct.test","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Precinct photo survey",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int width=2560,height=1440;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  LC::restore(0,false);police.clear();speechBus::clear();
  optics.requested=false;
  constexpr float dt=1.f/60;
  int shot=0,errors=0,tick=0;
  View view{};
  auto advance=[&](int count){
    for(int n=0;n<count;n++){
      game.in=Input();
      if(!(tick++%16))plat::pump();
      view=game.advance(dt,true);
      gEnv.hour=22.3f;gEnv.wet=.87f;gEnv.rain=.15f;gEnv.fog=.09f;
    }
  };
  auto place=[&](vec3 p,float yaw){
    W.stream(p,{},true);player.toFoot(p,yaw);player.ground=true;player.sinceMode=1;player.fadeT=0;
    mcam.init=false;mcam.pitch=.052f;mcam.yaw=cam.yaw=hero.yaw=yaw;
    hero.look=yawDir(yaw);hero.heat=0;hero.hp=1;hero.weapon=WP_FISTS;
    // Allow two dispatch polls before recording posts on a fresh stream.
    advance(70);
  };
  auto save=[&](std::string name){
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    if(glGetError()!=GL_NO_ERROR)std::_Exit(85);
    auto f=fopen((name+".rgba").c_str(),"wb");
    if(!f||fwrite(photo.data(),1,photo.size(),f)!=photo.size())std::_Exit(88);
    fclose(f);fprintf(stderr,"SAVED %s\n",name.c_str());fflush(stderr);
  };
  std::array<int,DS_COUNT> found{};
  for(auto&b:chart.fixed)if(b.icon==BI_PRECINCT)++found[districtAt(b.p)];
  for(int d=0;d<DS_COUNT;d++){
    if(found[d]!=1||len(chart.beats[d].p-HCPD::corner(d).p)>.01f ||
       !chart.showBeat(d,2.4f)||chart.showBeat(d,.32f))++errors;
    auto s=HCPD::station(d),c=HCPD::corner(d);
    place(d==0?s.p+vec3{-23,0,2.1f}:s.p+vec3{3.5f,0,2.1f},PI*1.5f);
    bool clear=true;
    for(auto p:{s.p,c.p,s.p+vec3{5,0,0},s.p-vec3{5,0,0},c.p+vec3{2.2f,0,0},c.p-vec3{2.2f,0,0}}){
      vec3 foot=onLand(p+vec3{0,.32f,0});
      if(!Player::roomAt(foot)||fabsf(foot.y-CURB)>.15f){clear=false;fprintf(stderr,"blocked %.2f %.2f %.2f\n",foot.x,foot.y,foot.z);}
    }
    auto &refuge=Player::refuge(s.p,true);
    bool release=len(refuge.p-s.p)<.02f;
    if(!clear||!release)++errors;
    fprintf(stderr,"%s / map %d / release %d / clear %d\n",s.name,found[d],int(release),int(clear));fflush(stderr);
    game.photo.on=true;game.photo.guides=false;
    // Hide carried gear alongside the subject in architecture photos.
    game.shown.flags=(game.shown.flags|SNF_HIDE)&~SNF_BOARD;
    int officers=0,walkers=0,guards=0;
    for(const auto& n:police.a)if(n.on&&!n.out){officers+=n.precinct==d;walkers+=n.precinct==d+DS_COUNT;}
    for(const auto& w:police.warden)guards+=w.on&&w.post==d;
    fprintf(stderr,"GUARD %s pair %d patrol %d Warden %d\n",s.name,officers,walkers,guards);
    if(officers!=2||walkers!=2||guards!=1)++errors;
    auto render=[&](View v,std::string name){
      v.focus=len(v.at-v.eye);v.shot=4320+shot++;
      for(int i=0;i<6;i++)game.draw(v,dt,dest.fb,width,height,1);
      save(name);
    };
    float w=HCPD::precincts[d].right-HCPD::precincts[d].left;
    float sign=d%2?1.f:-1.f;
    float y=(d==0||d==4||d==5)?8.4f:6.25f;
    float away=d==10?33.f:d==12?15.f:std::min(23.4f,w*.57f);
    View v=view;
    v.eye=s.p+vec3{w*.258f*sign,d==10?6.89f:d==12?2.54f:4.7f,away};
    v.at=s.p+vec3{0,y,-6.8f};
    if(d==6){v.eye=s.p+vec3{9.7f,4.7f,17.1f};v.at=s.p+vec3{0,4.88f,-6.8f};}
    v.fov=d==0||d==4?.988f:d==12?.97f:.953f;
    render(v,"Station"+std::to_string(d));
    if(getenv("PRECINCT_EXTRA")){
      v.eye=s.p+vec3{-w*.147f*sign,2.62f,13.21f};
      v.at=s.p+vec3{0,4.55f,-6.8f};
      v.fov=.81f;render(v,"Desk"+std::to_string(d));
      v.eye=s.p+vec3{-w*.416f*sign,12.41f,away};
      v.at=s.p+vec3{0,y,-6.8f};
      v.fov=1.04f;render(v,"Roof"+std::to_string(d));
      v.eye=c.p+vec3{d==12?-3.1f:3.3f*sign,1.46f,6.45f};v.at=c.p+vec3{0,1.65f,0};
      v.fov=.737f;render(v,"Post"+std::to_string(d));
      if(d==0||d==5||d==7||d==9){
        v.eye=s.p+vec3{w*.451f,26.8f,9.3f};v.at=s.p+vec3{w*.212f,d==0?16.f:11.f,-16.f};
        v.fov=.985f;render(v,"Air"+std::to_string(d));
      }
    }
    game.photo.on=false;
    if(d==0){
      ink.begin(dest.fb,width,height);
      chart.open(s.p);chart.look={s.p.x,s.p.z};chart.openT=1;chart.mag=chart.magTo=1.69f;
      chart.cur={ink.W*.5f,ink.H*.5f};
      chart.big(game.shown,dt);CityTravel::launchButton();ink.flush();save("Map");
    }
  }
  fprintf(stderr,"Precincts: %d faults\n",errors);fflush(stderr);
  std::_Exit(errors>0?1:0);
}
