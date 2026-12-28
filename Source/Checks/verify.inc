static void streetTest(){using namespace HAL;
// Offline fixtures. Acoustics, vehicle voices, scene mailbox, limiter,
// speech ducking and one-shot queue all run on the production mixer.
{
  auto &mx = HAL::snd;
  const bool prevMusic = mx.music.exchange(false);
  const int prevStation = mx.station.exchange(HAL::ST_OFF);
  auto demand = [](bool ok,const char* why) {
    if(!ok){fprintf(stderr,"Street mix check failed: %s\n",why); exit(73);}
  };
  demand(mx.talkUp.load() && mx.babble[0].size()>9 && mx.babble[1].size()>9,"crowd unavailable");
  auto cue = [&](int type,int variant,float volume,float pan,float pitch,bool close=false,int delay=0) {
    demand(mx.up[type].load() && !mx.bank[type].empty(),"sample unavailable");
    mx.push({type,variant,volume,pan,pitch,0.f,delay,close});
  };
  auto line = [&](int id) {
    demand(id>0 && size_t(id)<=HAL::VO::lines.size(),"missing dialogue");
    const auto &c=HAL::VO::lines[id-1];
    demand(!HAL::VO::active() && HAL::VO::play(c.name,c.words),"dialogue collision");
    fprintf(stderr,"streetChase +VO %d %s %s\n",id,c.name.c_str(),c.words.c_str());
  };
  constexpr int block=441, frames=1500;
  float l[block],r[block],pair[block*2];
  const char* names[] = {"streetRain.raw","streetCity.raw","streetChase.raw"};
  int plays=0;
  for(int mode=0;mode<3;++mode) {
    FILE* fp=fopen(names[mode],"wb");
    demand(fp!=nullptr,"open output");
    float peak=0.f,gait=.28f,jaw=0.f;
    double sum=0;
    int playerSteps=0,localSteps=0;
    // Let earlier tails release off disk. Keep the same bus throughout.
    for(int tick=-180; tick<frames; ++tick) {
      auto &sc=mx.post.put();
      sc=HAL::Scene();
      const float t=.01f*tick;
      auto fade=[&](float a,float b){return HAL::smooth(a,b,t);};
      const float out=1.f-fade(13.9f,14.95f);
      sc.master=.85f*fade(-.02f,.35f)*out;
      sc.day=0;
      sc.wind=.08f;
      sc.core=.62f;
      sc.hum=.4f;
      sc.street=.69f;
      for(int k=0;k<6;k++)sc.wall[k]=9.f+float((k*17)%47);
      if(mode==0){
        // Same wet-surface choice, gain, speed scaling and foot phase as
        // the first-person pedestrian, plus two separate passers-by.
        sc.rain=.42f+.18f*fade(3.f,10.f);
        sc.wet=.97f;
        sc.wind=.05f+.22f*sc.rain;
        sc.crowd=.035f;
        const float v=(1.61f+5.25f*fade(4.f,7.3f))*fade(.3f,.62f)*(1.f-fade(11.9f,13.2f));
        gait+=v*.02f/HAL::strideOf(v);
        if(gait>=1.f){
          gait-=1.f;
          if(v>.8f){
            cue(HAL::Audio::stepSfx(0,true),-1,.21f+.045f*v,0,.94f+.012f*v,true);
            ++playerSteps;
          }
        }
        if(tick>170 && tick<505 && (tick-180)%49==0){
          const float p=(t-3.27f)/1.58f;
          cue(HAL::SX_STEP_WET,-1,.144f/(1.f+3*p*p),p*.84f,1.08f);
          ++localSteps;
        }
        if(tick>=890 && tick<1120 && (tick-890)%37==0){
          const float p=(10.f-t)/1.22f;
          cue(HAL::SX_STEP_WET,-1,.132f/(1.f+3*p*p),p*.88f,1.45f);
          ++localSteps;
        }
      }else if(mode==1){
        // A quiet courtyard opens onto a busy taxi stand.
        const float rush=fade(1.6f,7.f)*(1.f-fade(12.5f,15.f));
        sc.core=.41f+.56f*rush;
        sc.hum=.18f+.91f*rush;
        sc.street=.27f+.59f*rush;
        sc.crowd=.018f+.345f*rush;
        sc.crowdPan=.41f-.75f*fade(2,11);
        sc.steam=.056f*rush; sc.steamPan=-.58f;
        sc.chat[0]={913u,false,.34f*fade(2.4f,3.8f)*(1-fade(5.3f,6.1f)),-.6f};
        sc.chat[1]={914u,true,.30f*fade(4.2f,5.6f)*(1-fade(7.5f,8.4f)),.47f};
        const int fleet[]={HAL::VK_SEDAN,HAL::VK_CAB,HAL::VK_BUS,HAL::VK_SPORT,HAL::VK_MUSCLE,HAL::VK_CAB};
        for(int k=0;k<6;++k){
          float p=(t-4.1f-1.6f*k)*(k&1?-.7f:.8f);
          auto &a=sc.ride[k+1];
          a.key=200+k; a.kind=fleet[k];a.engine=true;a.speed=11.f+1.5f*k;
          a.rpm=1700.f+204.f*k;a.load=.46f;a.pan=p/sqrtf(1.f+p*p);
          a.gain=.47f*rush/(1.f+p*p);a.dop=1.f-a.pan*(k&1?-.042f:.042f);
          a.horn=k==1 && t>5.72f && t<5.98f;
        }
        if(tick==797)cue(HAL::SX_TAXI,1,.43f,-.5f,1);
        if(tick==1095)cue(HAL::SX_SHOUT,0,.28f,.61f,.99f);
        if(tick>625 && tick<1180 && tick%42==0)cue(HAL::SX_STEP,-1,.096f,.2f,.96f);
      }else{
        // Pursuit. The dialogue is the existing three-line exchange from
        // mission 7. A crash tests the live gain envelope during speech.
        const float run=fade(-.2f,1.2f)*(1-fade(10.2f,14.2f));
        const float crash=fade(6.28f,6.5f)*(1.f-fade(6.9f,9.8f));
        sc.hum=.86f;sc.wet=.82f;sc.rain=.18f;sc.inside=.24f;
        sc.rotor=.14f*run;sc.rotorPan=.64f-1.23f*fade(1,10);sc.rotorNear=.63f*run;
        for(int k=0;k<3;++k){
          auto &a=sc.ride[k];
          a.key=500+k;a.own=k==0;a.kind=k?HAL::VK_POLICE:HAL::VK_SPORT;a.engine=true;
          a.speed=6.f+run*(22.f+2.f*k)-crash*(k?4.f:14.f);
          a.rpm=890.f+run*(k?2990.f:4260.f)-crash*1980.f;
          a.load=.2f+run*.68f-crash*.55f;a.spray=sc.wet;
          a.gain=(k?.31f:.5f)*run;
          a.pan=k==0?0.f:k==1?-.6f+.93f*fade(4,8):.59f;
          a.slip=(k?.45f:.88f)*fade(5.49f,6.08f)*(1.f-fade(6.42f,7.f));
          if(k){
            sc.siren[k-1]={a.key,(k==1?.058f:.041f)*run,a.pan,1.054f-.104f*fade(4,8),0.f,t>3 && t<9};
          }
        }
        if(tick==26 || tick==1174)cue(HAL::SX_CHATTER,tick==26?0:5,.29f,-.22f,1);
        if(tick==207)line(60);
        if(tick==439)line(61);
        if(tick==566)line(62);
        if(tick==630){
          cue(HAL::SX_CRASH,5,1.19f,.32f,.92f);
          cue(HAL::SX_DEBRIS,-1,.178f,.32f,.97f,false,7497);
        }
        if(tick==936)cue(HAL::SX_GLASS,-1,.69f,-.74f,.99f);
      }
      mx.post.send();
      mx.Mixer::render(l,r,block);
      if(tick<0)continue;
      if(HAL::VO::active()){ ++plays; jaw=std::max(jaw,HAL::VO::mouth()); }
      for(int i=0;i<block;i++){
        demand(std::isfinite(l[i]) && std::isfinite(r[i]),"non-finite sample");
        pair[2*i]=l[i];pair[2*i+1]=r[i];
        peak=std::max(peak,std::max(fabsf(l[i]),fabsf(r[i])));
        sum+=l[i]*l[i]+r[i]*r[i];
      }
      demand(fwrite(pair,sizeof(pair),1,fp)==1,"write output");
    }
    demand(fclose(fp)==0,"close output");
    fprintf(stderr,"%s 15s peak %.4f rms %.5f jaw %.3f steps %d + %d\n",names[mode],peak,sqrt(sum/(2*block*frames)),jaw,playerSteps,localSteps);
    demand(peak>.02f && peak<1.01f && sum>1.0,"level outside bounds");
    if(!mode)demand(playerSteps>=30 && localSteps>=11,"stride cadence");
    if(mode==2)demand(plays>=550 && jaw>.15f && !HAL::VO::active(),"voice playback");
  }
  mx.music=prevMusic;
  mx.station=prevStation;
}

}
static void platformTest(){using namespace HAL;
{
  // Test only. Publish ordinary subway scenes and one-shots to the actual HAL device mixer.
  auto &ptAudio=HAL::snd;
  const bool ptMusic=ptAudio.music.exchange(false);
  constexpr int ptBlock=441, ptLength=2000;
  auto ptRequire=[](bool ok,const char *msg) {
    if(!ok){fprintf(stderr,"PLATFORM TEST FAILED %s\n",msg);fflush(stderr);exit(81);}
  };
  auto ptCheck=[&](int fx,int v) {
    ptRequire(fx>=0 && fx<SX_N && ptAudio.up[fx].load() && !ptAudio.bank[fx].empty(),"missing SFX");
    ptRequire(v<0 || (v<int(ptAudio.bank[fx].size()) && !ptAudio.bank[fx][v].empty()),"missing variant");
  };
  auto ptRun=[&](bool fight,const char *path) {
    FILE *fp=fopen(path,"wb");
    ptRequire(fp!=nullptr,"open output");
    float l[ptBlock],r[ptBlock],stereo[ptBlock*2];
    float peak=0; double sum=0;
    int eventCount=0, voiceEnd=-1, heard=0;
    const float *spoken=nullptr;
    unsigned voiceBlocks=0;
    for(int frame=-200;frame<ptLength;++frame) {
      auto &sc=ptAudio.post.put();
      sc=HAL::Scene();
      sc.hum=sc.core=sc.day=sc.street=0;
      sc.master=.85f*.80f;
      const float walls[]={3,6,40,40,3,1.7f};
      for(int k=0;k<6;++k)sc.wall[k]=walls[k];
      auto &b=sc.below;
      b.on=1; b.vent=.22f; b.ventPan=-.44f;
      b.lamp=.046f; b.lampPan=.32f; b.dread=.16f;
      b.drip=.55f; b.score=0;
      const float t=frame*.01f;
      auto ptCue=[&](int at,int kind,float gain,float side=0.f,float pitch=1.f,bool nearListener=false,
                     float wet=.20f,float dull=.024f,int choice=-1) {
        if(at!=frame)return;
        ptCheck(kind,choice);
        ptAudio.push({kind,choice,gain,side,pitch,nearListener?0.f:dull,0,nearListener,wet});
        ++eventCount;
      };
      auto ptVoice=[&](int at,int fx,int v) {
        if(frame!=at)return;
        ptCheck(fx,v);
        const auto &clip=ptAudio.bank[fx][v];
        ptRequire(!spoken,"overlapping speech");
        spoken=clip.data();
        voiceEnd=frame+int((clip.size()+ptBlock-1)/ptBlock);
        ptRequire(voiceEnd<ptLength,"speech cut off by end of preview");
        const bool pa=fx==SX_PA;
        ptCue(frame,fx,pa?.54f:.58f,pa?.042f:.035f,1,true,pa?.048f:.025f,0.f,v);
        fprintf(stderr,"%s %.2fs %s[%d] %.2fs\n",path,t,pa?"PA":"MARCY",v,clip.size()/44100.);
      };
      if(!fight) {
        // Board, stand clear, doors bounce once, brakes release, floor starts moving.
        ptCue(7,SX_STEP_TILE,.26f,-.04f,1,true);
        ptCue(43,SX_STEP_TILE,.30f,.04f,.97f,true);
        ptCue(82,SX_STEP_TILE,.29f,-.04f,1.03f,true);
        ptCue(118,SX_STEP_METAL,.24f,.05f,1,true);
        ptCue(151,SX_CHIME,.70f,-.14f,1,true,.10f);
        ptVoice(200,SX_PA,2);
        ptCue(285,SX_DOORS,.90f,-.20f,.95f,true,.10f);
        ptCue(379,SX_THUD,.50f,-.20f,1.2f,true,.10f);
        ptCue(379,SX_AIRBRAKE,.35f,-.20f,1.6f,true,.10f);
        ptCue(460,SX_AIRBRAKE,.70f,.16f,1.2f,true,.10f);
        ptVoice(1100,SX_PA,4);
        if(frame>=118) {
          b.car=frame<175?.55f:1.f;
          sc.inside=frame<175?.10f:frame<460?.45f:.55f;
          for(float &wall:sc.wall)wall=90;
          b.vent=.05f; b.lamp=.020f; b.drip=0; b.dread=.04f;
          b.tunnel=std::clamp((t-11.3f)/1.2f,0.f,1.f);
          b.trainV=std::clamp((t-5.1f)*2.9f,0.f,17.f);
          b.ride=.34f*std::min(1.f,b.trainV/5.f);
        }
      } else {
        // Gunfire and hit feedback on the listener bus, monsters and hard
        // contacts through the platform reverb. Brass lags behind the shot.
        ptCue(7,SX_GROAN3,.54f,-.60f,.96f);
        ptCue(32,SX_SNARL1,.55f,.39f,1.02f);
        ptCue(64,SX_PISTOL9,.66f,0,1,true,.30f);
        ptCue(68,SX_METALHIT2,.61f,.48f);
        ptCue(72,SX_RICO2,.30f,-.53f);
        ptCue(99,SX_CASING1,.23f,.33f);
        ptCue(106,SX_PISTOL9,.66f,0,.98f,true,.30f);
        ptCue(112,SX_FLESH2,.54f,-.46f);
        ptCue(132,SX_SCREECH,.48f,-.31f);
        ptCue(141,SX_CASING2,.22f,.33f);
        for(int k=0;k<13;++k) {
          const int shot=171+9*k+(k>5?38:0);
          const float pan=-.54f+.084f*k;
          ptCue(shot,SX_SMG9,.44f,0,.96f+.02f*((3*k)%5),true,.30f);
          ptCue(shot+4,(k%4==0?SX_TILE1+k%3:SX_FLESH1+k%3),.49f,pan);
          if(k%2==0)ptCue(shot+36,SX_CASING1+k%3,.22f,.35f+.035f*k);
        }
        ptCue(221,SX_GLASSPANE,.72f,-.49f,.95f);
        ptCue(238,SX_LAMPPOP,.39f,.50f);
        ptCue(312,SX_HEADPOP,.72f,.42f);
        ptCue(316,SX_KILL,.46f,0,1,true,0);
        ptCue(348,SX_BOSS,.63f,-.52f,.94f);
        ptCue(407,SX_PUMP,.84f,0,1,true,.30f);
        ptCue(412,SX_GIB,.55f,-.38f);
        ptCue(417,SX_TILES,.58f,-.56f,.92f);
        ptCue(449,SX_RACK,.57f,0,1,true);
        ptCue(498,SX_SHELLCASE,.27f,.45f);
        ptCue(523,SX_SNARL3,.49f,-.34f);
        ptCue(584,SX_LAUNCH,.72f,.08f,1,true,.30f);
        ptCue(619,SX_ROCKETBANG,.93f,-.23f,.96f);
        ptCue(619,SX_TILES,.51f,-.23f,.91f);
        ptCue(640,SX_DEBRIS,.26f,.34f,.93f);
        ptCue(654,SX_SPLAT,.41f,-.57f);
        ptCue(734,SX_GROAN4,.40f,.38f);
        ptCue(790,SX_PUMP,.84f,0,.99f,true,.30f);
        ptCue(794,SX_HEADPOP,.8f,.37f);
        ptCue(798,SX_KILL,.46f,0,.93f,true,0);
        ptCue(849,SX_SHELLCASE,.22f,.5f);
        if(frame>=619)b.muffle=std::max(0.f,.44f-(t-6.19f)*.45f);
        if(frame>=0 && frame<825)b.dread=.29f;
        ptVoice(930,SX_MARCY,HAL::under::MARCY_TRAIN);
        // From the tunnel to an exact stop and the pneumatic door sequence.
        ptCue(1220,SX_TRAINHORN,.28f,-.70f,1,false,.47f,.23f);
        ptCue(1280,SX_BRAKES,.52f,-.32f,1,false,.22f,.04f);
        ptCue(1820,SX_AIRBRAKE,.80f,.04f);
        ptCue(1865,SX_CHIME,.70f,.06f);
        ptCue(1895,SX_DOORS,.90f,.09f);
        if(frame>=1120 && frame<1820) {
          float speed=2.6f*(18.20f-t);
          float prox=std::clamp((t-11.2f)/2.5f,0.f,1.f);
          b.trainV=std::max(6.f,speed);
          b.train=.62f*prox*std::min(1.f,.15f+b.trainV/11.f);
          b.trainPan=b.windPan=-.8f+.83f*std::clamp((t-11.2f)/4.3f,0.f,1.f);
          b.trainDull=.03f+.29f*(1-prox);
          b.wind=.42f*prox*std::min(1.f,speed/6.f);
        }
      }
      b.talk=frame<voiceEnd?1.f:0.f;
      ptAudio.post.send();
      ptAudio.Mixer::render(l,r,ptBlock);
      if(spoken) {
        for(auto &voice:ptAudio.vs)
          if(voice.d==spoken && voice.pos>0)++voiceBlocks;
        if(frame+1>=voiceEnd) {
          ptRequire(voiceBlocks>10,"missing voice in live mixer");
          ++heard;
          voiceBlocks=0;
          spoken=nullptr;
        }
      }
      if(frame<0)continue;
      for(int i=0;i<ptBlock;++i) {
        ptRequire(std::isfinite(l[i]) && std::isfinite(r[i]),"non-finite sample");
        stereo[2*i]=l[i];
        stereo[2*i+1]=r[i];
        peak=std::max(peak,std::max(fabsf(l[i]),fabsf(r[i])));
        sum+=l[i]*l[i]+r[i]*r[i];
      }
      ptRequire(fwrite(stereo,sizeof stereo,1,fp)==1,"write output");
    }
    ptRequire(fclose(fp)==0,"close output");
    ptRequire(heard==(fight?1:2) && peak>.01f,"incomplete render");
    fprintf(stderr,"%s events=%d spoken=%d peak=%.4f rms=%.4f\n",path,eventCount,heard,peak,sqrt(sum/(2.*ptLength*ptBlock)));
  };
  ptRun(false,"subwayRide.raw");
  ptRun(true,"subwayFight.raw");
  ptAudio.music.store(ptMusic);
}


}
static void radioTest(){using namespace HAL;
// HAL only, after VO::init. The radio fills its own queue synchronously
// while offline. No window, output device, radio thread or live saves.
{
  HAL::quickFloats();
  FILE *reel = fopen("radioTalk.raw", "wb");
  if (!reel) std::exit(81);
  constexpr int hz = 44100;
  int cursor = 0;
  auto stationPass = [&](int station) {
    // Keep each receiver independent so queued samples and room tails from
    // previous tests cannot end up under the next station's announcement.
    auto rx = std::make_unique<HAL::Mixer>();
    auto &fm = rx->radio;
    const bool spoken = station == HAL::ST_CHATTER;
    const auto form = HAL::stationTiming(station, 0);
    const double bar = form.length;
    const double start = spoken ? 0. : form.bars * bar - 1.;
    const int frames = int((spoken ? 5. * bar : 2. + form.brk * bar) * hz + .5);
    // Start already tuned as in ordinary driving. Undo the game's per-station
    // offset, preserving the actual bar scheduler, station break and handoff.
    fm.first = false;
    fm.boot = start - station * 61.7;
    rx->heard = station;
    rx->station.store(station);
    fm.want.store(256 | station);
    HAL::Scene cabin{};
    cabin.inside = .72f;
    cabin.hum = 0.f;
    cabin.radio = 1.f;
    rx->post.put() = cabin;
    rx->post.send();
    float left[441], right[441], stereo[882], peak = 0.f;
    double sum = 0.;
    for (int p = 0; p < frames; p += 441) {
      const int n = std::min(441, frames - p);
      rx->render(left, right, n);
      for (int i = 0; i < n; ++i) {
        stereo[2*i] = left[i];
        stereo[2*i+1] = right[i];
      }
      for (int i = 0; i < 2*n; ++i) {
        const float x = stereo[i];
        if (!std::isfinite(x) || std::abs(x) > 1.001f) std::exit(82);
        peak = std::max(peak, std::abs(x));
        sum += double(x)*x;
        // Only soften the last 25 ms at each edit in this listening copy.
        stereo[i] *= std::min(1.f, (frames - 1 - p - i/2) / 1102.f);
      }
      if (fwrite(stereo, sizeof(float)*2, n, reel) != size_t(n)) std::exit(83);
    }
    fprintf(stderr,"radioTalk.raw %.3f-%.3f s  %s  RMS %.4f  peak %.4f\n",
            double(cursor)/hz, double(cursor+frames)/hz, HAL::ST_NAME[station],
            sqrt(sum/(2.*frames)), peak);
    if (!fm.band || fm.dry || peak < .02f || sum/(2.*frames) < .00001) std::exit(84);
    cursor += frames;
  };
  for (int id : {HAL::ST_CHATTER, HAL::ST_CRATE, HAL::ST_MIRROR,
                 HAL::ST_GUTTER, HAL::ST_CANDELA, HAL::ST_BLUE}) stationPass(id);
  if (fclose(reel)) std::exit(85);
}

}

static int checkExtras(){
 using namespace HAL;
 if(!VO::init())return 111;
 quickFloats();snd.prepare();snd.join();
 float left[441],right[441],out[882];
 const char *names[]={"surfaces.raw","collapse.raw","tuning.raw","board.raw"};
 int surfaces[]={SX_STEP,SX_STEP_SOFT,SX_STEP_WOOD,SX_STEP_METAL,SX_STEP_TILE,SX_STEP_WET};
 int hits[]={SX_GLASSPANE,SX_TILES,SX_SHUTTER,SX_RUBBLE,SX_LAMPPOP,SX_DEBRIS,SX_TILE4,SX_SHELLCASE,SX_CASING1,SX_ROCKETBANG,SX_BOOM,SX_CRASH};
 int stations[]={ST_MIRROR,ST_CHATTER,ST_GUTTER,ST_BLUE,ST_CRATE,ST_CANDELA,ST_OFF,ST_CHATTER,ST_OFF};
 for(int mode=0;mode<4;++mode){
  FILE *fp=fopen(names[mode],"wb"); if(!fp)return 112;
  float peak=0,mute=0,recover=0;double sum=0;
  for(int i=0;i<1800;++i){
   auto &b=snd.post.put();b=Scene();b.day=0;b.master=1;b.hum=.15f;b.street=.15f;
   auto cue=[&](int id,float gain,float pan=0.f,bool close=false,int v=-1){
    if(snd.bank[id].empty())exit(122);
    snd.push({id,v,gain,pan,1,0,0,close});
   };
   if(mode==0){
    b.wet=i>=1500;b.rain=b.wet*.2f;
    if((i%300)%30==5)cue(surfaces[i/300],.4f,0,true);
   }else if(mode==1){
    b.rain=.39f;b.crowd=.22f;b.fire=.25f;b.works=.35f;
    if(i<1200&&i%100==10)cue(hits[i/100],.68f,i%200==10?.43f:-.43f);
    if(i==1220||i==1390)for(int j=0;j<12;++j)cue(hits[j],.91f,j*.15f-.83f);
    if(i>1360&&i<1680&&i%15==0)cue(SX_SMG9,.68f,-.35f,true);
   }else if(mode==2){
    b.inside=.89f;b.radio=.89f;b.wet=.85f;b.rain=.7f;
    if(i%200==0)snd.tune(stations[i/200]);
    auto &a=b.ride[0];a.own=true;a.key=107;a.engine=true;a.kind=VK_SEDAN;a.speed=11;a.rpm=2090;a.gain=.38f;a.load=.44f;
    if(i==143||i==739){
     auto &line=VO::lines[i==143?59:61];
     if(!VO::play(line.name,line.words))return 114;
    }
    if(i==1060)gLoud.store(0.f);
    if(i==1240)gLoud.store(1.f);
   }else{
    b.roll=7.6f;b.under=(i/300)%6;b.grind=i%600>459?.46f:0.f;
    b.grindMetal=i<950?1:0;
    b.air=i%600<47?.75f:0;
    b.water=.32f;b.wind=.23f;b.crowd=.12f;
    if(i==20)snd.tune(ST_TAPE);
    b.radio=.45f;
    if(i==812)cue(SX_SHOUT,.24f,.45f);
   }
   snd.post.send();snd.Mixer::render(left,right,441);
   if(mode==2 && i%200==185 && stations[i/200]!=ST_OFF && snd.radio.dry) return 132;
   for(int k=0;k<882;++k){
    float y=(k%2?right:left)[k/2];out[k]=y;
    if(!std::isfinite(y)||fabsf(y)>=1)return 115;
    peak=std::max(peak,fabsf(y));sum+=y*y;
    if(mode==2&&i>=1110&&i<1240)mute=std::max(mute,fabsf(y));
    if(mode==2&&i>1300)recover=std::max(recover,fabsf(y));
   }
   fwrite(out,sizeof(float),882,fp);
  }
  fclose(fp);
  fprintf(stderr,"%s peak=%.4f rms=%.5f mute=%.8f restored=%.3f\n",names[mode],peak,sqrt(sum/(1800*882)),mute,recover);
  if(peak<.03f||mute>1e-5f||(mode==2&&recover<.04f))return 116;
 }
 return 0;
}

static int checkRacing(bool span){
  using namespace HAL;
  gMap.build();
  W.cell.resize(World::GX * World::GZ);
  W.rcell.resize(World::GX * World::GZ);
  auto &m=missions;
  auto &q=m.race;
  Vehicle &c=cars.v[0];
  auto check=[](bool pass,const char* why){
    if (!pass){fprintf(stderr,"FAIL %s at gate %d\n",why,missions.race.at);std::exit(76);}
  };
  auto seat=[&](int kind){
    hero.veh=0;hero.heat=2.1f;hero.cash=825;hero.hp=.7f;
    c=Vehicle();c.on=c.engine=true;c.id=0;c.gen=700;c.kind=kind;c.mode=VM_SIM;
    c.driver=DR_PLAYER;c.gear=3;c.rpm=4400;c.fuel=.58f;c.col={.8f,.1f,.3f};c.stolen=true;
    c.in.thr=.93f;c.in.steer=.21f;
    hero.mode=c.s().cls==VC_CAR?PM_CAR:PM_BIKE;
    m.nurseV=0;m.nurseHp=.19f;
  };
  auto damage=[&]{
    c.health=.12f;c.broken=(1u<<VP_WHEEL_FL)|(1u<<VP_GLASS_F);c.loose=1u<<VP_HOOD;
    c.soft=true;c.dent=7;c.d[0].x=.3f;c.set[1].y=-.3f;c.dv[2].z=.14f;c.pin[3]=1;
    c.toe[1]=.42f;c.fireT=1;c.burn=.2f;c.stuck=.7f;c.boil=1;
    c.lights=VL_HEAD|VL_FIRE|VL_HORN;c.hitV=22;c.v={22,1,-1};c.w={-.1f,.4f,.2f};
  };
  auto initial=[&](vec3 at){
    hero.p=c.p=at;c.q=qaxis({0,1,0},.6f);gTime+=3.f;
    gDash.blips.clear();beacons.list.clear();
  };
  auto valid=[&](vec3 at){
    check(c.health==1&&c.engine&&!c.wrecked&&!c.broken&&!c.loose&&!c.soft&&c.dent==-1,"mechanical");
    check(c.d[0].x==0&&c.dv[2].z==0&&c.set[1].y==0&&!c.pin[3]&&!c.toe[1],"panel and axle");
    check(!c.fireT&&!c.burn&&!c.boil&&!c.stuck&&c.lights==VL_HEAD&&!c.hitV,"fire, cooling and horn");
    check(c.fuel==.58f&&c.gear==3&&c.rpm==4400&&c.col.x==.8f&&c.gen==700&&c.stolen,"identity");
    check(len2(c.p-at)<.00001f&&c.v.x==22&&c.v.z==-1&&c.v.y==1&&c.w.y==.4f,"motion");
    check(hero.heat==2.1f&&hero.hp==.7f&&hero.cash==825,"player and heat");
    check(gDash.repairedCar==0&&gDash.repairedGen==700&&gDash.repairedAt==gTime,"hud");
    check(m.nurseHp==1,"damage baseline");
  };
  fprintf(stderr,"Ready for %s\n",span?"mission two":"race checks");
  if(span){
    seat(VK_MUSCLE);
    initial({-1030,.28f,4.7f});
    c.mission=true;m.car[0]={0,c.gen};
    // Keep the grid populated but park the rivals well behind the finish.
    for(int k=1;k<=2;k++){
      auto &b=cars.v[k];b.on=b.engine=b.mission=true;b.id=k;b.kind=VK_SPORT;b.gen=701+k;
      b.p=c.p+vec3{-9.f*k,0,0};b.health=.68f;m.car[k]={k,b.gen};
    }
    LC::started=true;LC::progress=1;LC::mission=2;
    LC::stage(LC::TAKE);LC::step(.01f);
    check(LC::phase==LC::SPAN&&q.last()==18&&q.foe.size()==2,"Span setup");
    damage();
    for(int it=0;it<500&&q.count>0;it++)LC::step(.01f);
    check(q.at==1&&q.count<=0&&c.health==.12f,"countdown left the car alone");
    fprintf(stderr,"Countdown passed, two laps\n");
    for(int i=1;i<=18;i++){
      damage();vec3 dest=q.g(i);initial(dest+vec3{0,9,0});
      LC::step(.01f);
      check(c.health==.12f&&q.at==i&&LC::mission==2,"above gate");
      initial(dest);LC::step(.01f);valid(dest);
      check(q.at==i+1,"gate advance");
      check(cars.v[1].health<.95f&&cars.v[2].health<.95f,"rival repairs");
      check(i==18?LC::phase==LC::OUTRO:LC::phase==LC::SPAN,"mission progress");
      fprintf(stderr,"%02d  %.2f %.2f %.2f  HP %.2f\n",i,dest.x,dest.y,dest.z,c.health);
    }
    check(q.over&&q.place==1&&LC::scene,"mission result");
    fprintf(stderr,"Grudge on the Span: 18 repairs and winning outro OK\n");
    return 0;
  }
  int n=0;
  auto test=[&](const char* name,int kind,std::vector<vec3> gates,bool pit=false){
    seat(kind);m.raceStart(gates,1,pit?11:12,!pit);if(pit)q.gate.push_back(gates.front());
    q.count=0;
    for(int i=1;i<=q.last();i++){
      damage();initial(q.g(i)+vec3{80,0,0});m.raceStep(.016f,name);
      check(q.at==i&&c.health==.12f,"between gates");
      const vec3 goal=q.g(i);initial(goal);
      int e=m.raceStep(.016f,name);valid(goal);
      check(q.at==i+1&&e==(i==q.last()),"crossing");
      check(c.in.thr==.93f&&c.in.steer==.21f,"input unchanged");
      ++n;
    }
    damage();initial(q.g(q.at));m.raceStep(.016f,name);
    check(c.health==.12f,"finished race");
    fprintf(stderr,"%s: %d repairs OK\n",name,q.last());
  };
  test("Crosstown",VK_SPORT,RUN_CARS);
  test("Bike run",VK_SPORTBIKE,RUN_BIKES);
  test("Pit",VK_SPORTBIKE,GATES_PIT,true);
  for(auto &d:RACES)test(d.name,d.kind,d.gate);
  seat(VK_SPORT);m.raceStart({{1,1,1},{51,1,1},{101,1,1},{151,1,1}},1,10,false);
  damage();initial(q.g(1));m.raceStep(.05f,"countdown");
  check(q.at==1&&c.health==.12f,"countdown");
  q.count=0;damage();initial(q.g(2));m.raceStep(.05f,"wrong");
  check(q.at==1&&c.health==.12f,"wrong order");
  initial(q.g(1));m.raceStep(.05f,"right");valid(q.g(1));
  c.damage(.27f,DR_PLAYER);m.raceStep(.01f,"same");
  check(c.health>.72f&&c.health<.74f&&q.at==2,"remaining in old gate");
  hero.veh=-1;hero.mode=PM_FOOT;m.serviceGate();check(c.health<.74f,"dismounted");
  seat(VK_SPORT);damage();c.wreck();m.serviceGate();check(!c.health&&c.wrecked,"wreck");
  seat(VK_SPORT);c.lights=VL_HORN;c.broken=1u<<VP_GLASS_F;m.serviceGate();
  check(!c.broken&&c.lights==VL_HORN,"glass only, manual horn");
  fprintf(stderr,"Negative cases OK, %d scored non-Span gates\n",n);
  return 0;
}

#include "Vehicles.inc"
#include "Bikes.inc"
#include "WeaponMix.inc"
#include "WeaponRun.inc"
int main(int argc,char**argv){
 if(argc>1&&!strcmp(argv[1],"cars"))return checkCars();
 if(argc>1&&!strcmp(argv[1],"bikes"))return checkBikes();
 if(argc>1&&!strcmp(argv[1],"extra"))return checkExtras();
 if(!HAL::VO::init())return 92;
 HAL::quickFloats();
 if(argc>1&&!strcmp(argv[1],"weapon-mix"))return weaponCheck::mix();
 if(argc>1&&!strcmp(argv[1],"weapon-run"))weaponCheck::run();
 if(argc>1&&(!strcmp(argv[1],"span")||!strcmp(argv[1],"routes")))return checkRacing(!strcmp(argv[1],"span"));
 if(argc==1 || !strcmp(argv[1],"radio")){radioTest();return 0;}
 HAL::snd.prepare();HAL::snd.join();
 if(!strcmp(argv[1],"street"))streetTest();
 else if(!strcmp(argv[1],"platform"))platformTest();
 else if(!strcmp(argv[1],"system")){using namespace HAL;
 #include "validate.inc"
 }
 else return 99;
 return 0;
}
