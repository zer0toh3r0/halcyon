// Run with CheckNightBench.py. Offscreen. No writes to real saves.
#include "halcyon/Edition.inc"
#include <psapi.h>
#include <io.h>
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  auto now=[](){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();};
  double start=now();
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("nightbench.test","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Nightwatch benchmark",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int width=1920,height=1080;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);

  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  LC::restore(0,false);police.clear();speechBus::clear();
  optics.requested=false;
  constexpr float dt=1.f/60;
  int errors=0,tick=0;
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

  auto cpu=[](){
    FILETIME a,b,k,u;
    GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u);
    auto ms=[](FILETIME t){return ((double)t.dwHighDateTime*4294967296.+t.dwLowDateTime)*.0001;};
    return ms(k)+ms(u);
  };
  auto memory=[](){
    PROCESS_MEMORY_COUNTERS_EX c{}; c.cb=sizeof(c);
    GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&c,sizeof(c));
    fprintf(stderr,"Working set %zu MiB peak %zu MiB private %zu MiB\n",size_t(c.WorkingSetSize>>20),size_t(c.PeakWorkingSetSize>>20),size_t(c.PrivateUsage>>20));
  };
  fprintf(stderr,"Ready %.3fs  GPU %s\n",now()-start,glGetString(GL_RENDERER));memory();
  LCVoice::Channel channel;
  int voiced=0;
  for(auto &c:NightBand::takes){
    LCVoice::play(c.pcm.data(),(int)c.pcm.size()); float peak=0;
    for(int f=0;f<int(c.pcm.size())+2400;f+=400){
      float l[735]{},r[735]{},a[735]{},b[735]{};
      channel.mix(l,r,a,b,735);
      for(float x:a)peak=std::max(peak,fabsf(x));
    }
    voiced+=peak>.005f;
  }
  LCVoice::stop();
  fprintf(stderr,"Radio %d/69\n",voiced);
  check(voiced==69,"radio reached mixer");
  for(int n=0;n<31;n++)if(NightRadio::pick(n)<0)errors++;
  NightRadio::queue(4);NightRadio::queue(27);
  check(NightRadio::pending==4,"air warning beats casual chatter");
  NightRadio::step(false,0,false,false);
  check(NightRadio::pending<0&&NightRadio::live<0,"suspension flushes queue");
  auto sustain=[&](){
    hero.hp=hero.armor=1;hero.dead=hero.busted=false;hero.heat=5;police.spotted();police.grip=999;
  };
  int landed=0,black=0,maxWard=0,maxDrone=0,maxSim=0;
  for(bool heat:{false,true})for(int mode:{Renderer::NATIVE,Renderer::ADAPTIVE,Renderer::PERFORMANCE}){
    R.quality=mode;
    police.clear();hero.heat=0;
    place(HCPD::station(0).bay,0);
    if(heat)for(int n=0;n<1100;n++){sustain();advance(1);if(police.landed==8&&police.glassLanded>=2)break;}
    constexpr int frames=240;
    double timings[frames],ms=0,proc=0,prior=0,gpu=0;
    int seen=0,ward=0,drone=0,crew=0;
    for(int i=-42;i<frames;i++){
      if(i==0){glFinish();proc=cpu();prior=ms=now();}
      if(heat)sustain();
      advance(1);game.mix();
      float l[735],r[735];snd.Mixer::render(l,r,735);
      auto &snap=game.shown.law;
      int w=0,d=0,t=0;
      for(auto &z:snap.warden)w+=z.on;
      for(auto &z:snap.watcher)d+=z.on;
      for(auto &z:snap.team)t+=z.id>=0;
      ward=std::max(ward,w);drone=std::max(drone,d);crew=std::max(crew,t);
      if(w>=2&&d>0&&snap.ship.on&&t==12)seen++;
      landed=std::max(landed,(int)police.landed);black=std::max(black,(int)police.glassLanded);
      game.draw(view,dt,dest.fb,width,height,R.sceneScale(width,height));
      if(i>=0){double end=now();timings[i]=R.own=float((end-prior)*1000.);prior=end;gpu+=R.gpuMs;}
    }
    glFinish();ms=(now()-ms)*1000./frames;proc=(cpu()-proc)/frames;
    std::sort(timings,timings+frames);
    int moving=0,total=traffic.count(&moving);
    fprintf(stderr,"%s %s %.2f fps %.2f ms p95 %.2f CPU %.2f GPU %.2f %dx%d traffic %d (%d moving) team %d wardens %d drones %d overlap %d\n",heat?"wanted":"precinct",mode==Renderer::NATIVE?"native":mode==Renderer::ADAPTIVE?"adaptive":"performance",1000./ms,ms,timings[frames*95/100],proc,gpu/frames,R.W,R.H,total,moving,crew,ward,drone,seen);
    maxWard=std::max(maxWard,ward);maxDrone=std::max(maxDrone,drone);maxSim+=seen;
    memory();fflush(stderr);
  }
  check(landed==8&&black==4&&maxWard>=2&&maxDrone>0&&maxSim>0,"full concurrent deployment");
  std::_Exit(errors?2:0);
}
