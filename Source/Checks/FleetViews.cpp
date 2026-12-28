// Standalone QA. Build against the current modular .o set, pack the two
// banks, and run in a dedicated APPDATA directory via CheckFleet.py.
// No event-loop activation, audio device, visible window or writes to saves.
#include "halcyon/Edition.inc"
#ifdef far
#undef far
#endif
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!fopen("views.txt","r"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Halcyon offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  fprintf(stderr,"READY\n");fflush(stderr);
  game.mode=Game::PLAY;
  const int width=1440,height=810;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=1;R.outputMode=0;R.headroom=1;
  gEnv.hour=22.3f;hero.heat=0;

  constexpr float dt=1.f/60;
  int i=0;
  auto step=[&](bool enter=false,bool gas=false,bool brake=false,bool turn=false){
    game.in=Input();
    game.in.hit[K_ENTER]=game.in.down[K_ENTER]=enter;
    game.in.down[K_UP]=gas;game.in.down[K_DOWN]=brake;game.in.down[K_RIGHT]=turn;
    if(!(i++%20))plat::pump();
    auto v=game.advance(dt,true);
    gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.55f;gEnv.fog=.125f;
    game.mix();
    return v;
  };
  auto capture=[&](const char *name,int id,vec3 eye,vec3 target){
    for(int j=0;j<10;j++){
      View v{};v.eye=eye;v.at=target;v.shot=8190+id;v.fov=.50f;
      game.draw(v,dt,dest.fb,width,height,1);
    }
    char fn[160];snprintf(fn,sizeof(fn),"%s-%03d.rgba",name,id);
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    FILE *f=fopen(fn,"wb");if(!f)std::_Exit(85);
    fwrite(photo.data(),1,photo.size(),f);fclose(f);
    if(glGetError()!=GL_NO_ERROR)std::_Exit(89);
  };

  vec3 hub=districtArrival(DS_OLD_TOWN),bay{-887,CURB,300.5f};
  LC::restore(0,false);police.clear();speechBus::clear();
  W.stream(hub,{},true);player.toFoot(hub,0);player.sinceMode=1;player.ground=true;player.fadeT=0;
  mcam.init=false;mcam.pitch=.035f;mcam.yaw=cam.yaw=hero.yaw=0;
  hero.look=yawDir(0);hero.heat=0;hero.hp=1;hero.armor=1;gDash.search=false;missions.restT=0;
  optics.requested=false;hero.weapon=WP_FISTS;player.equipStreet();
  for(int j=0;j<72;j++)step();
  game.photo.on=true;game.photo.guides=false;
  if(getenv("HALCYON_BAY_QA")) {
    game.shown.veh=0;
    capture("Find",38,vec3{-889,4,311},vec3{-891,1,300.5f});
    capture("Find",39,vec3{-900,2.4f,297},vec3{-894,1,300.5f});
  }
  for(auto &s:traffic.spot)if(s.kind==VK_VANTA)s.gone=game.shown.t-.1f;
  unsigned bayGen=0;
  for(auto &o:game.shown.veh_){
    if(o.kind==VK_BROUGHAM && len(o.p-bay)<1)bayGen=o.gen;
    o.kind=-1;
  }
  if(!bayGen)std::_Exit(83);
  for(auto &n:game.shown.npc)if(n.id>=0 && len(n.p-bay)<16)n.id=-1;
  game.shown.veh=0;
  FILE *plan=fopen("views.txt","r");
  int k,mask;unsigned paint;
  while(fscanf(plan,"%d %x %d",&k,&paint,&mask)==3){
    if(k<0||k>=VK_N)std::_Exit(82);
    const auto &s=VEH[k];auto &o=game.shown.veh_[0];o=VehS();
    o.kind=k;o.p=bay;o.q=qaxis({0,1,0},0);o.col=rgb(paint);o.gen=bayGen;for(float &v:o.susp)v=s.cls==VC_CAR?SUSP_REST:BIKE_SAG;
    o.lights=VL_HEAD|VL_BRAKE;
    float h=s.cy+s.half.y;
    const bool bike=s.cls!=VC_CAR;
    auto target=bay+vec3{0,h*(bike?.56f:.48f),0};
    float scale=std::max((s.half.x*.752f+s.half.z*.662f)*2.87f,h*(bike?3.05f:2.66f));
    if(mask&1)capture("Front",k,bay+vec3{.68f,.21f,.74f}*scale,target);
    if(mask&2)capture("Rear",k,bay+vec3{-.76f,.246f,.67f}*scale,target);
    if(mask&4)capture("Side",k,bay+vec3{.033f,.159f,-1}*std::max(s.half.x*2.74f,h*(bike?3.02f:2.57f)),target);
    fprintf(stderr,"MODEL %d %s %d %.0f %.2f %.2f %d\n",k,s.name,s.seats,s.mass,s.power,s.vmax,s.value);fflush(stderr);
  }
  std::_Exit(0);
}
