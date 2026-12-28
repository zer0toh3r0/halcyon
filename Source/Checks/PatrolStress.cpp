// Hidden, isolated simulation exercises. Uses real sight, collision, car and
// weapon code. Fixed targets remain alive during the dispatch stress tests.
#include "halcyon/Edition.inc"
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("nightwatch.qa","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Nightwatch simulation",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  LC::restore(0,false);police.clear();speechBus::clear();
  int ok=0,bad=0;
  auto test=[&](bool result,const char *label){
    (result?ok:bad)++;
    fprintf(stderr,"%s %s\n",result?"PASS":"FAIL",label);fflush(stderr);
  };
  auto reset=[&](vec3 at){
    police.clear();
    for(int i=0;i<LAW_N;i++)if(police.a[i].on)police.drop(i);
    for(auto &c:cars.v)if(c.on)cars.remove(c.id);
    police=Police{};police.init();police.grip=999;
    W.stream(at,{},true);player.toFoot(at,0);
    hero.hp=1;hero.armor=1;hero.heat=0;hero.look={1,0,0};hero.dead=hero.busted=false;
    gEvents.now.clear();gEvents.last.clear();life.calls.clear();gDash.blips.clear();
    player.sinceMode=1;player.ground=true;player.fadeT=0;
    hero.weapon=WP_FISTS;optics.requested=false;player.equipStreet();streets.init();
  };

  const vec3 at=HCPD::station(0).bay;
  reset(at);
  auto report=[&](int t,int who,float magnitude=12){
    gEvents.push(t,hero.p+vec3{3,0,0},magnitude,who,DR_PLAYER);
  };
  auto process=[&](){gEvents.flip();police.hear();police.spotted();police.watch(DT);};
  report(EV_SHOT,-1);process();test(hero.stars()==1,"Unwitnessed gunfire still gets a patrol");
  police.clear();report(EV_CRASH,1);process();test(hero.stars()==1,"Hard crash gets a patrol");
  police.clear();report(EV_SHOT,-1);report(EV_PED_HIT,0);process();test(hero.stars()==1,"Pedestrian hit responds on first tick");
  police.clear();
  for(int n=0;n<28;n++){
    report(EV_WRECKED,n);report(EV_PED_HIT,n);report(EV_COLLAPSE,-1);
  }
  process();float initial=hero.heat;
  test(hero.stars()==1,"A cascade of 84 consequences counts once");
  for(int i=0;i<100;i++){report(EV_COLLAPSE,-1);process();}
  test(hero.heat==initial,"No duplicate follow-up charges");
  for(int i=0;i<12000;i++){police.spotted();police.watch(DT);}
  test(hero.heat==initial,"Time in pursuit adds no heat");
  police.clear();
  int crossed[6]={};
  for(int k=0;k<40;k++){
    int prior=hero.stars();
    for(int q=0;q<15;q++)report(EV_COLLAPSE,-1);
    process();
    int current=hero.stars();
    if(current!=prior){crossed[current]=k+1;fprintf(stderr,"Star %d at heavy incident %d (%.1fs)\n",current,k+1,2.7*k);}
    for(int j=0;j<int(2.7f/DT);j++){police.spotted();police.watch(DT);}
  }
  test(crossed[1]==1&&crossed[2]==2&&crossed[3]==4&&crossed[4]==8&&crossed[5]==17,"Every tier needs fresh harm, 17 major incidents for five");
  police.bribe();report(EV_COLLAPSE,-1);process();test(hero.stars()==4,"One new event cannot undo a bribe");
  // Replay independent free-roam reports through hear() and watch(). The
  // same car slot is reused only as a source of vehicle type for each event.
  auto vehicleRun=[&](int run,const char *label,int second,int third,int fourth,int fifth){
    police.clear();
    auto &car=cars.v[1];
    const int driver=car.driver;const bool siren=car.siren;
    int arrival[6]={};
    for(int count=1;count<=60&&hero.stars()<5;count++){
      int prior=hero.stars();
      const int event=run==0?(count-1)%3:run;
      car.driver=event==1?DR_CIVIL:DR_COP;car.siren=false;
      report(event==0?EV_CRASH:EV_WRECKED,1);
      process();
      if(hero.stars()!=prior)arrival[hero.stars()]=count;
      for(int j=0;j<int(2.7f/DT);j++){police.spotted();police.watch(DT);}
    }
    car.driver=driver;car.siren=siren;
    fprintf(stderr,"%s, stars at incidents %d %d %d %d %d\n",label,arrival[1],arrival[2],arrival[3],arrival[4],arrival[5]);
    test(arrival[1]==1&&arrival[2]==second&&arrival[3]==third&&arrival[4]==fourth&&arrival[5]==fifth,label);
  };
  vehicleRun(0,"Mixed collision and wreck pursuit",3,7,14,29);
  vehicleRun(1,"Civilian vehicle wrecks",3,8,15,32);
  vehicleRun(2,"Patrol vehicle wrecks",2,5,9,20);
  police.clear();
  for(int i=0;i<180;i++){
    report(EV_SHOT,-1);process();
    for(int j=0;j<int(2.75f/DT);j++){police.spotted();police.watch(DT);}
  }
  test(hero.stars()==2,"Stray gunfire alone cannot summon heavy support");
  police.clear();police.cap=0;report(EV_COLLAPSE,-1);process();
  test(hero.heat==0,"Mission heat suppression");
  police.cap=5;police.clear();
  // Saturate all report sources, including events that fire each frame.
  gTime=0;gDash.line.clear();NightRadio::step(false,0,false,false);
  float lastEnd=-1000,shortest=10000,lastClip[69]={};
  int last=-1,starts=0;bool repeats=false,didDuck=false;
  for(int k=0;k<60*360;++k){
    gTime=k/60.f;
    if(k%3==0)for(int e=1;e<=30;e++)NightRadio::queue(e);
    NightRadio::step(true,5,false,true);
    int now=NightRadio::live;
    if(now>=0&&last<0){
      ++starts;shortest=std::min(shortest,gTime-lastEnd);lastEnd=NightRadio::until;
      if(lastClip[now]&&gTime-lastClip[now]<149.9f)repeats=true;
      lastClip[now]=gTime;
      if(LCVoice::playing())didDuck=true;
    }
    last=now;
  }
  fprintf(stderr,"Stress 360s, %d transmissions, %.2fs minimum silence\n",starts,shortest);
  test(starts>=3&&starts<=17&&shortest>=19.99f&&!repeats&&!didDuck,"Hard call rate, duplicate suppression and separate voice bus");
  NightRadio::step(false,0,false,false);
  test(NightRadio::live<0&&NightRadio::pending<0&&gDash.line.empty(),"Cut clears queued reports and subtitles");
  gTime+=90;
  for(int k=0;k<120;k++){
    gTime+=1.f/60;NightRadio::queue(4);NightRadio::step(false,4,false,false);
  }
  NightRadio::step(true,4,false,false);
  test(NightRadio::live<0&&NightRadio::pending<0,"No radio backlog after interruption");
  // Exercise live game mixing in an isolated profile, including normal
  // world and response noise. Keep a fixed target alive through the drop.
  reset(at);LC::restore(1,true);speechBus::clear();gDash.line.clear();
  LCVoice::stop();LCVoice::pause(false);mcam.init=false;
  auto mixTest=[&](int tier){
    auto f=fopen(fmt("tier%d.f32",tier).c_str(),"wb");
    float peak=0;double sum=0;int starts=0,prior=-1;bool ducks=false;
    int heard=0;float maxRide=0;
    for(int i=0;i<60*9;i++){
      if(i%30==0)plat::pump();
      game.in=Input();hero.heat=float(tier);hero.hp=hero.armor=1;hero.dead=hero.busted=false;
      police.grip=999;police.spotted();
      game.advance(1.f/60,true);game.mix();
      float l[735],r[735];snd.Mixer::render(l,r,735);
      int live=NightRadio::live;
      if(live>=0&&prior<0){
        fprintf(stderr,"Tier %d at %.2fs radio %d %s\n",tier,i/60.f,live,NightRadio::script[live].text);
        ++starts;
      }
      if(live>=0&&snd.patrol.src&&snd.patrol.level>.01f){
        ++heard;maxRide=std::max(maxRide,snd.patrol.boost);
      }
      if(live>=0&&snd.dialogue.duck>.005f)ducks=true;
      prior=live;
      for(int q=0;q<735;q++){
        float x=(l[q]+r[q])*.5f;
        peak=std::max(peak,fabsf(x));sum+=x*x;
        fwrite(&x,4,1,f);
      }
    }
    fclose(f);fprintf(stderr,"Tier %d peak %.3f RMS %.4f, calls %d, duck %d\n",tier,peak,sqrt(sum/(9*44100)),starts,ducks);
    test(peak<1&&peak>.001f&&starts<=1&&!ducks,"Live mix headroom and no dialogue duck");
    if(starts){
      fprintf(stderr,"Tier %d receiver active %.2fs, peak lift %.2f dB over 1.1\n",tier,heard/60.f,20*log10(.136*(1.+maxRide)/.038));
      test(heard>30&&maxRide<=1.001f&&maxRide>=0,"Transmission reaches mixer for more than half a second");
    }
    return starts;
  };
  mixTest(0);
  int audible=0;
  for(int tier=1;tier<=5;tier++){
    NightRadio::step(false,0,false,false);
    // Each run is a new pursuit with a fresh channel.
    NightRadio::freeAt=0;NightRadio::nextBark=gTime+60;
    for(auto &t:NightRadio::eventReady)t=0;
    for(auto &t:NightRadio::clipReady)t=0;
    gDash.line.clear();speechBus::clear();
    audible+=mixTest(tier);
  }
  test(audible>=4,"Fresh calls across the pursuit ladder");
  fprintf(stderr,"Patrol stress %d passed %d failures\n",ok,bad);fflush(stderr);std::_Exit(bad?1:0);
}
