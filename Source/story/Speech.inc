namespace VO {
static bool init();
static float duration(const std::string&,const std::string&);
static bool play(const std::string&,const std::string&);
static void stop(), pause(bool);
static bool active();
static float mouth();
}
static Dash gDash;
// A line enters the mixer exactly once, from the update loop. The traditional
// Dash queue still owns the subtitle and keeps dispatch chatter in order.
namespace speechBus {
enum Cue { RADIO=1, OFFER, TRAIN, PLANE, PA=10 };
static unsigned sequence=0, live=0, barks=0;
static int invitation=0, heard=0;
static bool frozen=false, sceneAudio=false;
static std::string speaker;
static bool recorded=false;
static float aperture=0;
static float sceneDuration=0;
static bool front(){return !gDash.line.empty() && gDash.line.front().ticket;}
static void freeze(bool state){
  if(state==frozen)return;
  frozen=state;VO::pause(state);
}
static void hush(){
  if(live||sceneAudio)VO::stop();
  live=0;sceneAudio=false;speaker.clear();recorded=false;aperture=0;
}
static void clear(){
  hush();
  if(front())gDash.lineT=0;
  auto &q=gDash.line;
  q.erase(std::remove_if(q.begin(),q.end(),[](const Dash::Line &l){return l.ticket!=0;}),q.end());
}
static void reset(){
  clear();barks=0;invitation=heard=0;
}
static void add(const std::string &who,const std::string &text,int cue=RADIO,float fallback=0){
  if(text.empty())return;
  auto &q=gDash.line;
  auto it=q.begin();
  while(it!=q.end() && it->ticket)++it;
  if(it==q.begin())gDash.lineT=0;
  if(++sequence==0)++sequence;
  q.insert(it,Dash::Line{who,text,fallback>0?fallback:1.6f+text.size()*.055f,sequence,cue});
}
static void line(LC::Line l,int cue=RADIO){add(l.name,l.text,cue);}
static void once(int n,int i,int cue=RADIO){
  if(n<=0||n>21||i<0||i>30||i>=int(LC::ep[n].barks.size())||(barks&(1u<<i)))return;
  barks|=1u<<i;line(LC::ep[n].barks[i],cue);
}
static float start(const std::string &who,const std::string &text,float fallback){
  float length=VO::duration(who,text);
  speaker=who;
  recorded=length>0&&VO::play(who,text);
  if(recorded)return std::max(.78f,length+.18f);
  return fallback;
}
static bool over(float t,float span){
  return t>=span && (!VO::active() || t>=span+1.f);
}
static void scene(LC::Line l){
  hush();
  sceneAudio=l.name[0]!='#';
  sceneDuration=sceneAudio?start(l.name,l.text,2.f+strlen(l.text)*.052f):3.9f;
}
// Sample once per update. Each render worker gets the same value copied in
// its Mood, even if an audio callback completes before it draws the head.
static void sample(float dt){
  if(!recorded||frozen)return;
  float target=VO::active()?sat(VO::mouth()):0;
  aperture=damp(aperture,target,target>aperture?52.f:27.f,dt);
}
static bool speaks(const char *role){
  const int k=LC::openingBeat;
  if(LC::opening&&k!=6&&k!=8&&(k<13||k>16))return false;
  return (sceneAudio||live)&&speaker==role;
}
static void perform(Mood &m,float t){
  m.lcClock=t;
  m.talk=recorded?.32f+.68f*aperture:1.f;
  if(recorded)m.lcJaw=aperture*.9f;
}
static Mood expression(const char *role,float t){
  Mood m;
  if(speaks(role))perform(m,t);
  return m;
}
static void tick(float dt){
  if(frozen||LC::scene)return;
  if(live&&(!front()||live!=gDash.line.front().ticket))hush();
  if(!front())return;
  auto &l=gDash.line.front();
  if(!live){
    live=l.ticket;gDash.lineT=0;
    l.dur=start(l.who,l.text,l.dur);
  }
  gDash.lineT+=dt;
  if(!over(gDash.lineT,l.dur))return;
  if(l.cue==OFFER&&invitation>0)++heard;
  hush();gDash.line.pop_front();gDash.lineT=0;
}
} // speechBus

