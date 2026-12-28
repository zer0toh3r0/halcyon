// HCPD is an ambient receiver. One short decision window collapses reports
// from multiple units, then the channel goes quiet even during a firefight.
namespace NightRadio {
struct Line {int role,event; const char *text;};
static constexpr Line script[]={
#include "hcpd/Calls.inc"
};
static_assert(std::size(script)==std::size(NightBand::takes));
static const char* names[]={"HCPD / DESK","HCPD / JONES","HCPD / BRASS","HCPD / AIR","HCPD / BLACK GLASS"};
static int pending=-1,last=-1,live=-1;
static unsigned cycle[31]={};
static float when=0,freeAt=0,nextBark=0,lateFX[12]={},until=0;
static float eventReady[31]={},clipReady[std::size(script)]={};
static int priority(int e){return e<=5?5:e==17||e==14||e==23?4:e==13||e==9||e==12?3:e>=26?0:1;}
static int pick(int e){
  int match[24],n=0;
  for(unsigned i=0;i<std::size(script);i++)if(script[i].event==e)match[n++]=i;
  for(int j=0;j<n;++j){
    int i=match[cycle[e]++%n];
    if(clipReady[i]<=gTime&&(i!=last||n==1))return i;
  }
  return -1;
}
static void cut(){
  if(live<0)return;
  snd.patrol.stop();
  // A mission may have inserted a line in front since the last frame.
  auto &lines=gDash.line;
  for(auto it=lines.begin();it!=lines.end();++it)if(!it->ticket&&it->cue==-1-live){
    if(it==lines.begin())gDash.lineT=0;
    lines.erase(it);break;
  }
  live=-1;
}
static void queue(int id){
  if(id<0||id>30||gTime<freeAt||gTime<eventReady[id]||live>=0)return;
  if(pending<0){pending=id;when=gTime;}
  else if(priority(id)>priority(pending)||(id<=5&&pending<=5))pending=id;
}
static bool relevant(int e,int tier,bool searching,bool elite){
  if(!tier)return e==0;
  if(!e)return false;
  if(e<=5)return e==tier;
  if(e==6||e==24)return searching&&(e==6||tier==5);
  if(e==25)return tier<5;
  if(searching)return false;
  if(e==8)return tier>=2;
  if(e==9||e==10)return tier>=3;
  if(e>=11&&e<=16)return tier>=4;
  if(e>=17&&e<=23)return tier==5&&(elite||e==23);
  if(e>=26)return e==25+(tier==5&&!elite?4:tier);
  return true;
}
static void step(bool enable,int tier,bool searching,bool elite){
  static float previous=0;
  if(gTime<previous){
    cut();pending=-1;freeAt=gTime+2;nextBark=gTime+50;last=-1;
    for(float &t:eventReady)t=0;
    for(float &t:clipReady)t=0;
  }
  previous=gTime;
  const bool busy=!enable||speechBus::front()||speechBus::live||speechBus::sceneAudio||
                  LCVoice::playing()||LCVoice::volume()==0;
  if(live>=0&&(busy||gTime>=until||(!tier&&script[live].event!=0)))cut();
  // Discard blocked calls. A phone, race or scripted line must never
  // produce a burst of missed reports when control returns to the player.
  if(busy||live>=0||gTime<freeAt||!gDash.line.empty()){
    pending=-1;
    if(!enable)nextBark=gTime+52;
    return;
  }
  if(pending>=0&&(gTime-when>1.3f||!relevant(pending,tier,searching,elite)))pending=-1;
  if(!tier)nextBark=gTime+52;
  if(tier&&!searching&&pending<0&&gTime>=nextBark)
    queue(25+(tier==5&&!elite?4:tier));
  if(pending<0||gTime-when<.36f)return;
  int event=pending;pending=-1;
  int i=pick(event);
  if(i<0){eventReady[event]=gTime+15;return;}
  auto &samples=NightBand::takes[i].pcm;
  if(samples.empty())return;
  snd.patrol.tune(i);
  const float duration=samples.size()/24000.f+.21f;
  last=live=i;until=gTime+duration;
  freeAt=until+20.f+(i*17+cycle[event]*3)%8;
  eventReady[event]=gTime+72.f;clipReady[i]=gTime+150.f;
  nextBark=until+52.f+(i*19)%23;
  gDash.lineT=0;
  gDash.line.push_back({names[script[i].role],script[i].text,duration,0,-1-i});
}
}
static void hcpdCall(int id){NightRadio::queue(id);}
static void hcpdFX(int id,vec3 p){
  if(id<0||id>=12||len2(p-hero.p)>180*180)return;
  static const float cool[]={.48f,.23f,.90f,.17f,.25f,.28f,.6f,.46f,.46f,.48f,1.08f,1.07f};
  static const float vol[]={.85f,1.45f,.68f,1.25f,1.52f,.94f,.95f,1.5f,.85f,.88f,.30f,.65f};
  float &ready=NightRadio::lateFX[id];if(gTime<ready&&ready-gTime<2)return;
  ready=gTime+cool[id];noiseAt(SX_WARDEN_START+id,p,vol[id],1);
}

