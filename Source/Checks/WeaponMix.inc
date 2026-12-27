namespace weaponCheck {
static void expect(bool ok,const char *label) {
  if(!ok){fprintf(stderr,"FAILED %s\n",label);fflush(stderr);std::_Exit(85);}
}
static int mix() {
  using namespace HAL;
  quickFloats();
  auto &m=snd;
  m.prepare();m.join();
  int n=0;
  for(const auto &c:VO::lines) {
    expect(!c.pcm.empty() && VO::play(c.name,c.words) && VO::duration(c.name,c.words)>0,"cue lookup");
    ++n;
    VO::stop();
  }
  expect(n==241,"all dialogue");
  fprintf(stderr,"%d voice cues loaded and resolved\n",n);
  for(int t:{SX_PULL,SX_SAW,SX_SAWSTART,SX_SAWBITE,SX_SAWSTONE}) {
    unsigned long long fingerprint=14695981039346656037ull;
    for(const auto &w:m.bank[t])for(float x:w) {
      uint32_t bits; memcpy(&bits,&x,4);
      fingerprint=(fingerprint^bits)*1099511628211ull;
    }
    fprintf(stderr,"Saw event %d %zu %016llx\n",t,m.bank[t].size(),fingerprint);
  }
  for(int w:{WP_PISTOL,WP_SMG,WP_SHOTGUN,WP_RPG,WP_RAIL}) {
    gunplay::Response j; j.reset(w);
    gunplay::Stance a{0,0,false,false,1,1},aim{1,0,true,false,1,1},jump{0,5,false,true,1,1};
    expect(j.cone(aim)<j.cone(a)&&j.cone(a)<j.cone(jump),"stance spread");
    auto measure=[&](gunplay::Stance s,int rate) {
      j.reset(w); j.kick(s);
      float peak=0;
      for(int i=0;i<rate*2;++i) {
        j.step(1.f/rate,w);
        peak=std::max(peak,j.angles().x*180/PI);
        expect(fabsf(j.angles().z)<.023f,"roll");
      }
      expect(len2(j.angles())<.000001f,"recovery");
      return peak;
    };
    float peak=measure(a,120), slow=measure(a,60), fast=measure(a,240), sight=measure(aim,120);
    aim.grip=.35f;
    float grip=measure(aim,120);
    fprintf(stderr,"Weapon %d peak %.3f crouch/ADS %.3f max grip %.3f deg\n",w,peak,sight,grip);
    expect(fabsf(slow-fast)<.1f && peak>sight && sight>grip && grip>0,"spring stability");
    j.reset(w);
    float base=j.cone(a);
    for(int i=0;i<26;i++){
      j.kick(a);
      for(int k=0;k<10;k++)j.step(1/120.f,w);
    }
    if(w==WP_SMG)expect(j.cone(a)>base && j.direction({1,0,0}).y>.035f,"burst walk");
    j.step(.008f,WP_SAW);expect(!len2(j.angles())&&!j.fov(),"no carry into saw");
  }
  float left[441],right[441],data[882],peak=0,minDuck=1,maxPriority=0;
  int voices=0,reports=0;
  double cost=0,energy=0;
  FILE *fp=fopen("weapons.raw","wb");expect(fp,"mix output");
  auto cue=[&](int t,float volume,bool own=true,float pan=0,float dull=0) {
    m.push({t,-1,volume,pan,1.f,dull,0,own});
  };
  for(int i=0;i<1950;++i) {
    auto &b=m.post.put();b=Scene();b.master=1;b.street=.53f;b.hum=.04f;
    for(int wall=0;wall<6;wall++)b.wall[wall]=9.f+(wall*17)%47;
    if(i==32||i==112||i==155)cue(SX_SHOT,.8f);
    if((i>=232&&i<326&&i%9==0)||(i>=356&&i<402&&i%9==0))cue(SX_SMG,.80f);
    if(i==472||i==590)cue(SX_PUMP,.84f);
    if(i==493||i==611)cue(SX_RACK,.72f);
    if(i==541||i==660)cue(SX_SHELLCASE,.21f,false,.36f);
    if(i==703)cue(SX_ROCKET,1);
    if(i==788)cue(SX_ROCKETBANG,1.08f,false,-.34f,.2f);
    if(i>=931&&i<1003)b.below.volt=1;
    if(i==931)cue(SX_RAILCHARGE,.75f);
    if(i==1003)cue(SX_RAILSHOT,1);
    if(i==1140||i==1178)cue(SX_BATFLESH,.76f);
    if(i==1220)cue(SX_BATSTONE,.74f);
    if(i==1330) {
      const auto &c=VO::lines[61];
      expect(VO::play(c.name,c.words),"dialogue under fire");
    }
    if(i>=1300 && i<1780) {
      if(i%8==0)cue(SX_SMG,.8f);
      for(int p=0;p<10;p++)if((i+p*3)%(10+p%5)==0)
        cue((p%3)?SX_SMG:SX_SHOT,.48f,false,p*.2f-.9f,.24f+p*.05f);
      if(i%95==0)cue(SX_PUMP,.84f);
      if(i%110==0)cue(SX_RAILSHOT,1);
      if(i%105==0)cue(SX_ROCKET,1);
      if(i%105==21)cue(SX_ROCKETBANG,1.1f,false,.2f);
    }
    m.post.send();
    auto start=std::chrono::steady_clock::now();
    m.Mixer::render(left,right,441);
    cost+=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    minDuck=std::min(minDuck,m.duck);
    maxPriority=std::max(maxPriority,m.dialogue.duck);
    int alive=0,fire=0;
    for(auto &v:m.vs)if(v.d){alive++;fire+=v.report;}
    reports=std::max(reports,fire); voices=std::max(voices,alive);
    for(int j=0;j<441;++j){
      data[j*2]=left[j]; data[j*2+1]=right[j];
      for(float x:{left[j],right[j]}){
        expect(std::isfinite(x),"finite mix");
        peak=std::max(peak,fabsf(x));energy+=x*x;
      }
    }
    fwrite(data,sizeof(data),1,fp);
  }
  fclose(fp);
  fprintf(stderr,"Weapon mix peak %.5f, RMS %.5f, voices %d/%d, reports %d, duck %.3f, speech %.3f, %.3f ms per 10 ms block\n",peak,sqrt(energy/(1950*882)),voices,int(Mixer::VN),reports,minDuck,maxPriority,cost/1950);
  expect(peak<1 && peak>.18f && reports<=20 && minDuck<.95f && maxPriority>.02f,"stress mix");
  return 0;
}
} // namespace weaponCheck
