// The news desk only republishes observed changes. No fictitious calls or
// scheduled crimes. Each report stores the site as it was at dispatch time.
namespace Wire {
struct Story { std::string headline; vec3 at; float stamp; };
static std::deque<Story> feed;
static int revision=0, lastWar=-1, pursuit=0;
static float quiet=0;
static void post(const char *headline,vec3 p){
  if(!headline||!*headline)return;
  for(auto &q:feed)if(gTime-q.stamp<20 && q.headline==headline && len2(q.at-p)<900)return;
  feed.push_front({headline,p,gTime});
  if(feed.size()>6)feed.pop_back();
  ++revision;
}
struct FrontCell {const char *name,*alert;float duration,rain,wet,fog;};
static const FrontCell weather[]={
  {"NEON DRIZZLE","Light showers along the tram lines",86,.29f,.92f,.12f},
  {"CLOUDBURST","Heavy rain moving in. Longer stops on wet streets",100,.95f,1,.28f},
  {"COASTAL FOG","Marine layer settling over the city",71,.08f,.85f,.63f},
  {"MOONLIGHT","Cloud cover breaking over Halcyon",129,0,.24f,.025f},
  {"RAIN BANDS","Rain returning to the inner districts",96,.61f,.96f,.16f},
  {"HIGH CLOUD","Rain easing. Wet pavement through the night",116,.02f,.56f,.085f}
};
static const char* skyName(){
  if(front.sky)return front.sky==1?"CLEAR":front.sky==2?"RAIN":"FOG";
  return weather[Chrome::rig.phase].name;
}
static void step(float dt){
  auto &sys=Chrome::rig;
  if(!front.sky){
    if((sys.front+=dt)>=weather[sys.phase].duration){
      sys.front=0;sys.phase=(sys.phase+1)%int(std::size(weather));
      post(weather[sys.phase].alert,hero.p);
    }
    const auto &w=weather[sys.phase];
    auto to=[dt](float &v,float t,float k){v+=std::clamp(t-v,-dt*k,dt*k);};
    to(gEnv.rain,w.rain,.046f);to(gEnv.fog,w.fog,.019f);
    to(gEnv.wet,w.wet,gEnv.wet>w.wet?.008f:.031f);
  }
  const int war=gangs.war.on?gangs.war.turf:-1;
  if(war!=lastWar){
    if(lastWar>=0 && lastWar<GANG_TURF){
      auto &b=gangs.turf[lastWar];
      post(fmt("%s holds %s",GANG_NAME[b.owner],b.name).c_str(),b.at);
    }
    if(war>=0 && war<GANG_TURF){
      auto &b=gangs.turf[war];
      post(fmt("%s and %s clash at %s",GANG_NAME[gangs.war.atk],GANG_NAME[gangs.war.def],b.name).c_str(),b.at);
    }
    lastWar=war;
  }
  quiet=std::max(0.f,quiet-dt);
  int stars=hero.stars();
  if(stars>=2 && stars>pursuit && (!quiet || stars>=5)){
    post(stars>=5?"All units called to intercept a priority suspect":"Police pursuit reported. Keep intersections clear",hero.p);quiet=35;
  }
  pursuit=stars;
}
}
