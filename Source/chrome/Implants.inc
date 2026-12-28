// Livewire / street-only augmentations. Never change an existing weapon ID,
// physics step or save version. Only the installed hardware and strain persist.
namespace Chrome {
enum Part { LENS, CLOCK, EDGE, TENDON, WEAVE, SINK, PARTS };
struct Record {
  int owned=1, enabled=1, cases=0;
  float strain=0, crash=0, lock[2]={}, front=0;
  int phase=0, prints=0;
  template<class V> void each(V &v){
    v.num("lc.chrome",owned,1,(1<<PARTS)-1);
    v.num("lc.chrome_live",enabled,0,(1<<PARTS)-1);
    v.num("lc.neural",strain,0,100);
    v.num("lc.overload",crash,0,14);
    v.row("lc.recharge",lock,2,0,30);
    v.num("lc.witness",cases,0,999999);
    v.num("lc.front",front,0,500);
    v.num("lc.forecast",phase,0,5);
    v.num("lc.lightwalk",prints,0,(1<<DS_COUNT)-1);
  }
};
struct Circuit : Record {
  float scan=0, slow=0, lastLoad=0, flash=0, echo=0, coolant=0;
  float shield=0, sleeve=0, spring=0, bladeHold=0;
  bool pendingShield=false, armed=false, tripped=false;
  void fold(){sleeve=bladeHold=0;armed=false;}
  bool active(Part p)const{return !crash && (enabled & owned & (1<<p));}
  void stress(float n){
    if(crash>0)return;
    lastLoad=2.4f;
    strain=std::min(100.f,strain+n*(active(SINK)?.73f:1.f)*(coolant>0?.6f:1.f));
    if(strain>=100){crash=14;scan=slow=0;echo=2;}
  }
  void tick(float t){
    for(auto &v:lock)v=std::max(0.f,v-t);
    auto age=[=](float &v){v=std::max(0.f,v-t);};
    age(shield);age(spring);
    age(flash);age(echo);age(scan);age(slow);age(lastLoad);age(coolant);
    if(crash>0){
      age(crash); strain=crash*100.f/14;
    }else if(!lastLoad&&!slow&&!scan)strain=std::max(0.f,strain-t*(active(SINK)?5.2f:3.1f));
  }
};
static Circuit rig;
static bool blades(){return rig.active(EDGE);}
static bool canCool(){return rig.strain>1 || rig.crash>0;}
static void cool(){rig.strain=rig.crash=rig.echo=0;rig.coolant=45;}
static void reset(const Record &d);
}
