// Hidden game driver. Run CheckHardware.py, optionally --movie for a real-time
// 1920 x 1080 at 60 fps and the matching 44.1 kHz stereo output from the game mixer.
#include "halcyon/Edition.inc"
#include <fcntl.h>
#include <io.h>
int main(){
  using namespace HAL;
  using namespace HAL::Chrome;
  using HAL::Chrome::rig;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!fopen("hardware.qa","r"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Clinic offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const bool film=getenv("FILM_HARDWARE");
  if(film&&_setmode(_fileno(stdout),_O_BINARY)<0)std::_Exit(83);
  const int w=1920,h=1080;
  auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
  std::vector<unsigned char> photo(w*h*4);
  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  LC::restore(0,false);police.clear();speechBus::clear();
  int frame=0,errors=0;
  auto check=[&](bool ok,const char* s){fprintf(stderr,"%s %s\n",ok?"PASS":"FAIL",s);fflush(stderr);if(!ok)++errors;};
  if(!R.software){
    R.quality=Renderer::ADAPTIVE;
    check(R.detailScale(.62f,w,h)==1 && R.detailScale(.5f,2560,1440)==1,"1080p and 1440p detailed clinic");
    R.quality=Renderer::PERFORMANCE;
    check(R.detailScale(.62f,w,h)==1 && R.detailScale(.5f,3840,2160)==.5f,"Performance mode clinic budget");
    R.quality=Renderer::NATIVE;
    check(R.detailScale(.5f,3840,2160)==1,"Native 4K scale");
  }
  auto sample=fopen("kit.f32","wb");
  float top=0;double sum=0;int count=0;
  for(int k=SX_TRACE_LINK;k<SX_N;++k){
    for(auto &clip:snd.bank[k]){
      float peak=0; double energy=0;
      for(float x:clip){peak=std::max(peak,fabsf(x));energy+=x*x;}
      if(!(energy>1&&peak<=.741f&&peak>.31f&&fabsf(clip[0])<.00001f&&fabsf(clip.back())<.001f))errors++;
      if(&clip==&snd.bank[k][0]){
        fwrite(clip.data(),sizeof(float),clip.size(),sample);
        float silence[7000]={};fwrite(silence,4,7000,sample);
      }
    }
  }
  fclose(sample);check(!errors,"Hardware transients, levels and tails");
  View view;
  auto step=[&](int k=-1){
    game.in=Input();
    if(k>=0)game.in.hit[k]=game.in.down[k]=true;
    if(!(frame++%20))plat::pump();
    view=game.advance(1.f/60);
    game.mix();
    gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.24f;gEnv.fog=.125f;
  };
  auto place=[&](vec3 p,float yaw){
    W.stream(p,{},true);player.toFoot(p,yaw);player.ground=true;player.sinceMode=1;player.fadeT=0;
    mcam.init=false;mcam.pitch=.07f;mcam.yaw=cam.yaw=hero.yaw=yaw;
    hero.look=yawDir(yaw);hero.heat=0;hero.hp=1;hero.weapon=WP_FISTS;
    for(int i=0;i<34;i++)step();
    snd.tail.store(snd.head.load());
  };
  auto got=[](int k,long start){for(long i=start;i<snd.notes;i++)if(snd.note[i%Audio::NOTES].sfx==k)return true;return false;};
  auto audio=[&](FILE* file){
    float l[735],r[735];snd.Mixer::render(l,r,735);
    for(int j=0;j<735;j++)for(float x:{l[j],r[j]}){
      if(file)fwrite(&x,4,1,file);
      top=std::max(top,fabsf(x));sum+=x*x;++count;
    }
  };
  auto capture=[&](const char *name,int i,bool keep,FILE* movie){
    if(!keep&&!movie)return;
    for(int j=0;j<(movie?1:4);j++)game.draw(view,1.f/60,dest.fb,w,h,panel.operating()?.61f:1.f);
    if(panel.operating()&&(!view.clearLens||view.dof!=0||R.W!=w||R.H!=h))++errors;
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    if(movie&&fwrite(photo.data(),1,photo.size(),movie)!=photo.size())std::_Exit(86);
    if(keep){
      FILE* f=fopen(fmt("%s-%03d.rgba",name,i).c_str(),"wb");if(!f)std::_Exit(85);
      fwrite(photo.data(),1,photo.size(),f);fclose(f);
    }
    if(glGetError()!=GL_NO_ERROR)std::_Exit(89);
  };
  hero.cash=2500;
  if(film){fflush(stdout);fprintf(stderr,"Start 1080p60 capture\n");fflush(stderr);}
  for(int k=1;k<PARTS;k++){
    const bool record=film;
    place(ChromeArt::point((k+3)%5),-PI*.5f);
    step(K_ACT);for(int tries=0;tries<PARTS&&panel.row<k;tries++)step(K_DOWN);
    step(K_OK);
    check(panel.buying&&panel.site>=0,"Buy from a clinic");
    auto money=hero.cash;float start=gTime;long before=snd.notes;
    auto fp=record?stdout:nullptr;
    auto fx=fopen(fmt("room-%d.f32",k).c_str(),"wb");
    if(!fx)std::_Exit(87);
    int synchronized=0;
    for(int i=0;i<306;i++){
      step(i?-1:K_OK);
      if(panel.operating()&&(snd.in.chat[0].gain>0||snd.in.chat[1].gain>0)&&i>2)++errors;
      audio(fx);
      if(panel.operating()&&snd.fittingId==k&&fabsf(snd.fittingPos/44100.f-panel.surgery)<.0335f)++synchronized;
      capture(stock[k].name,i,i==46||i==92||i==138||i==178||i==208||i==244||i==300,i<282?fp:nullptr);
    }
    fclose(fx);
    check(synchronized>=281&&snd.fittingId==0,"Stereo reel tracks the camera and exits");
    check(!view.clearLens,"Restore street lens");
    check(panel.open&&!panel.operating()&&start==gTime&&hero.cash==money-stock[k].price&&rig.active(Part(k)),"Timeline, price and frozen world");
    check(got(SX_TRACE_LINK+k,before)&&!got(SX_CASH,before),"Installation latch audio");
    step(K_PAUSE);
  }
  // Replay, skip before contact and return directly to the street.
  // These samples are never appended to the preview.
  place(ChromeArt::point(2),-PI*.5f);
  step(K_ACT);step(K_OLLIE);
  for(int j=0;j<20;j++){step();audio(nullptr);}
  check(panel.operating()&&snd.fittingId==panel.row,"Replayed clip audible");
  step(K_OK);audio(nullptr);
  check(panel.open&&!panel.operating()&&snd.fittingId==0&&snd.fittingGain==0,"Early skip clears the treatment audio");
  step(K_PAUSE);
  long skills=snd.notes;
  step(K_HARD);step(K_TRE);
  check(got(SX_TRACE_IN,skills)&&got(SX_CLOCK_IN,skills),"Scan and reflex audio");
  hero.hurt(.15f);step();
  check(got(SX_DEFLECT,skills),"Weave damage cue");
  rig.slow=rig.scan=rig.strain=rig.lock[0]=rig.lock[1]=0;
  for(int pass=0;pass<2;pass++){
    vec3 place0=ChromeArt::sites[0].base+vec3{.91f,0,4.07f};
    place(place0,.29f);
    // Keep an empty rehearsal space. Move bystanders out of the hit cone
    // in the simulation too, so no invisible target can take a blow.
    for(auto &n:life.npc)if(n.on&&len2(n.p-hero.p)<7*7)n.p.x-=8;
    auto fp=film?stdout:nullptr;
    auto fx=film?fopen(pass?"third.f32":"first.f32","wb"):nullptr;
    const char* name=pass?"third":"first";
    check(!rig.armed && !rig.sleeve,"Razors equipped and sheathed before attack");
    long before=snd.notes;float load=rig.strain;
    int draws=0,returns=0;
    bool stayedOut=true;
    for(int i=0;i<124;i++){
      long start=snd.notes;
      step((i==14||i==29||i==53)?K_FIRE:-1);
      for(long e=start;e<snd.notes;e++){
        auto cue=snd.note[e%Audio::NOTES].sfx;
        draws+=cue==SX_EDGE_OUT;
        returns+=cue==SX_EDGE_IN;
      }
      if(i==21)check(rig.sleeve==1&&!player.struck&&player.actT<player.clipHit,"Draw completes before the first hit");
      if(i>=21 && i<100 && rig.sleeve<.999f)stayedOut=false;
      audio(fx);
      auto q=game.shown.pos;
      view={};view.shot=8520+pass;view.fov=pass?.67f:.993f;view.streetEyes=!pass;
      view.eye=q+(pass?vec3{1.46f,1.35f,2.31f}:vec3{0,1.609f,0});
      view.at=pass?q+vec3{.26f,1.16f,0}:view.eye+vec3{1,-.076f,.34f};
      if(pass)for(auto &extra:game.shown.npc)if(len2(extra.p-view.eye)<1.9f*1.9f)extra.id=-1;
      capture(name,i,i==10||i==20||i==24||i==28||i==32||i==48||i==76||i==82,i<120?fp:nullptr);
    }
    if(fp){fflush(fp);fclose(fx);}
    check(stayedOut&&draws==2&&returns==1,"Combo keeps both blades extended with one paired draw and one return");
    check(got(SX_EDGE_CUT,before)&&got(SX_EDGE_RISE,before)&&!got(SX_SWING,before)&&fabsf(rig.strain-load-21.9f)<.1f,"Three genuine queued attacks, no punch layer");
  }
  hero.weapon=WP_FISTS;hero.yaw=.29f;player.clip=&CL_JAB;
  const vec3 front=yawDir(hero.yaw);
  for(auto &n:life.npc)if(n.on&&len2(n.p-hero.p)<4*4)n.p.x-=8;
  auto &car=cars.v[0];
  const auto original=car;
  car.kind=VK_SEDAN;car.on=true;car.p=hero.p+front*1.52f;car.q=qaxis({0,1,0},-hero.yaw);
  long first=snd.notes;
  player.blow();check(got(SX_EDGE_SOLID,first)&&!got(SX_THUD,first),"Solid contact cue");
  car=original;
  bool struck=false;
  for(auto &n:life.npc)if(n.on&&n.rag<0&&n.hp>.1f){
    n.p=hero.p+front*1.1f;
    first=snd.notes;player.blow();
    struck=got(SX_EDGE_BODY,first)&&!got(SX_PUNCH,first)&&!got(SX_BATFLESH,first);
    break;
  }
  check(struck,"Soft contact cue");
  first=snd.notes;
  rig.stress(150);step();check(rig.crash>0&&got(SX_BUS_TRIP,first),"Bus trip");
  rig.crash=.002f;step();check(!rig.crash&&got(SX_BUS_RESET,first),"Bus restart");
  fprintf(stderr,"Audio %.2fs peak %.4f rms %.5f\n",count/88200.,top,sqrt(sum/count));
  check(top<=1&&sum/count>.00001&&std::isfinite(sum),"Real stereo mix");
  fprintf(stderr,"Hardware %d failures\n",errors);fflush(stderr);
  std::_Exit(errors>0?1:0);
}
