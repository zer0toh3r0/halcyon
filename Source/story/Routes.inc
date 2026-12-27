namespace LCLine {
static vec3 gatePoint(int id){
  float yaw=0;
  return under::entrance(from(id),hero.p,yaw);
}
static vec3 jetPoint(){
  const auto j=jetBerth(2);
  return xform(mAt(j.pos,j.yaw),{4,0,-2.65f});
}
static vec3 ramp(){return {-625,CURB,864};}
static void hauler(int index){
  truck=(index>=0 && index<VEH_MAX && cars.v[index].on && cars.v[index].kind==VK_TRUCK)?index:-1;
  truckGen=truck<0?0:cars.v[truck].gen;
}
static bool delivered(){
  if(mission!=19 || hero.mode!=PM_CAR || truck<0 || hero.veh!=truck)return false;
  const auto &c=cars.v[truck];
  if(!c.on || c.gen!=truckGen || c.kind!=VK_TRUCK || c.health<=0 || c.burn>.01f)return false;
  const vec3 d=c.p-ramp();
  // Only count a real approach to the ramp. The street below it is walkable too.
  if(d.z>=-6 && d.z<=81 && fabsf(d.x)<5.35f && fabsf(d.y-14.86f*sat(d.z/81))<1.6f)
    return true;
  return d.z>81 && d.z<130 && c.p.x>-780 && c.p.x<-575 && fabsf(c.p.y-15)<1.6f;
}
static void abort(){
  if(ride==1 || ride==2){
    if(under::gate.t>=0)under::gate.t=-1,player.fadeT=0;
    if(ride==2 && under::run.on()){
      failure="Service interrupted.";
      under::surface(false);
    }
    ride=-1;
  }
  if(flight==1 || flying()){
    if(flying() && hero.mode==PM_JET){
      W.stream(sortie.entry,{},true);
      sortie.leave();
      player.fadeT=1;
    }
    flight=-1;
  }
}
static void reset(){
  LCLine::abort();
  mission=ride=flight=wave=beacons=0;
  clockLeft=-1;flash=boarding=0;
  tape=cache=arrived=false;
  failure=nullptr;truck=-1;truckGen=0;
}
static void dashboard(){
  using namespace under;
  const bool finale=mission==21;
  const float cx=ink.W*.5f;
  auto tint=[](unsigned col,float a=1.f){return Ink::C(col,a);};
  const unsigned gold=0xffbc53,cyan=0x65ecee,paper=0xeefff9,dark=0x06121c,warn=0xff6952;
  if(run.phase==DEAD || run.phase==UP){
    const char* text=run.phase==DEAD?"SIGNAL LOST":failure?failure:finale?"BLACKWATER":"THE HOUSE TAPE";
    ink.text(FN_CAPS,22,cx,ink.H*.5f,tint(run.phase==DEAD||failure?warn:cyan),text,0);
    return;
  }
  const bool train=run.phase==BOARD || run.phase==RIDE;
  const bool fight=run.phase==FIGHT;
  const bool board=run.phase==CLEAR && !arrived;
  int remaining=std::max(run.left,hordeAlive());
  std::string action;
  if(run.phase==READY)action=arrived?"Hold the train doors":"Clear the platform";
  else if(fight)action=fmt("Clear the %s    /    %02d left",aboard(me.p)?"car":"platform",remaining);
  else if(train)action=remaining?fmt("Sweep the car    /    %02d left",remaining):fmt("Next stop    /    %s",destination());
  else if(board)action=trainState()!=TR_OPEN?"Stand behind the line":fmt("Board the last train    /    %02d s",std::max(0,(int)ceilf(80-run.t)));
  else if(!finale && !tape)action="Find the tape in the old lab";
  else action=fmt("Take the stairs    /    %s",destination());
  const float hw=224;
  ink.box(cx-hw,20,2*hw,64,5,tint(dark,.9f));
  ink.box(cx-hw,20,3,64,1,tint(board && run.t>65?warn:gold));
  ink.text(FN_CAPS,12,cx-hw+15,37,tint(gold),finale?"21    /    LAST CALL":"13    /    DEAD AIR");
  ink.text(FN_CAPS,12,cx+hw-15,37,tint(cyan),fmt("%s   /   %d OF %d",train?"EXPRESS":stationName(run.station),wave,finale?2:1),1);
  ink.text(FN_BODY,19,cx-hw+15,63,tint(board && run.t>65?warn:paper),action);
  if(finale && clockLeft>=0){
    int q=std::max(0,(int)ceilf(clockLeft));
    ink.box(ink.W-234,21,213,34,4,tint(dark,.91f));
    ink.text(FN_CAPS,12,ink.W-128,38,tint(q<90?warn:gold),fmt("BOOK CLOSES 4:59     %02d:%02d",q/60,q%60),0);
  }
  const char *bark=nullptr;
  if(flash>0)bark=cache?"Cache secured    /    +3 TAR":"House tape recovered";
  else if(run.phase==READY && !arrived)
    bark=Gamepad::connected?"RT  Fire     LT  Aim     Y  Reload     LB / RB  Switch weapon":"LMB  Fire     RMB  Aim     R  Reload     Wheel  Switch weapon";
  if(bark){
    float w=ink.width(FN_BODY,16,bark)+36,y=ink.H-135;
    ink.box(cx-w*.5f,y-18,w,36,4,tint(dark,.94f));
    ink.text(FN_BODY,16,cx,y,tint(flash>0?gold:paper),bark,0);
  }
}
// ---- Route markers are objective geometry only. Collision and flight controls stay with JetPilot. ----
struct Beacon {vec3 p;const char *name;};
static vec3 capturedNormal;
static const Beacon& beacon(int index){
  // The Spire gate is on the approach side of the crown. The return lane runs south of the tip.
  static const Beacon chain[]={{{-500,165,720},"BLACKWATER"},{{1285,178,645},"DROWNED QUARTER"},
                               {{320,238,93},"THE NEEDLE"},{{-957,176,32},"THE SPAN"}};
  return chain[mission==21?(index?2:0):std::max(0,std::min(index,3))];
}
static void capture(){
  if(!flying())return;
  flash=std::max(0.f,flash-DT);
  if(sortie.state!=JetPilot::FLY || beacons>=quota())return;
  if(len2(hero.p-beacon(beacons).p)>101*101)return;
  capturedNormal=norm(flat(hero.p-beacon(beacons).p));
  if(len2(flat(capturedNormal))<.1f)capturedNormal=-yawDir(hero.yaw);
  ++beacons;flash=4.8f;
  if(beacons==quota())speechBus::add("WRENCH",mission==21?"Welcome home, Broker.":"All four. Bring her home.",speechBus::PLANE);
  else if(mission==21)speechBus::line(LC::sign.back(),speechBus::PLANE);
  else if(beacons==2){
    speechBus::once(20,2,speechBus::PLANE);speechBus::once(20,1,speechBus::PLANE);
  }
  snd.play(SX_BELL,.56f,0,1.08f+.09f*beacons);
  if(beacons==quota())snd.play(SX_PASSED,.47f);
}
static void drawAir(MB b,const Snap &s,const View &v){
  if(!flying() || s.jet<0)return;
  if(sortie.state!=JetPilot::FLY && sortie.state!=JetPilot::RETURN)return;
  // The target changes at the generous capture distance. Leave its physical
  // ring in place long enough to fly through it, with a brief cyan pulse.
  if(beacons && flash>1.3f){
    const vec3 center=beacon(beacons-1).p;
    if(len2(v.eye-center)<240*240){
      vec3 side{-capturedNormal.z,0,capturedNormal.x};
      float life=smooth(1.3f,3.8f,flash);
      auto last=[&](float a){return center+side*(74*cosf(a))+vec3{0,74*sinf(a),0};};
      b.st=S(0x54f5e1,M_GLOW,.31f,life*.95f);
      for(int i=0;i<80;i++)
        b.cyl(last(TAU*i/80),last(TAU*(i+1)/80),.91f*life,.91f*life,6,false);
    }
  }
  if(beacons>=quota() || sortie.state!=JetPilot::FLY)return;
  const vec3 p=beacon(beacons).p;
  if(len2(p-v.eye)>1150*1150)return;
  // Face the approaching aircraft. A complete amber annulus, broken cyan chase and four range ticks.
  const vec3 normal=len2(flat(v.eye-p))<1?-yawDir(s.heading):norm(flat(v.eye-p)),right{-normal.z,0,normal.x},up{0,1,0};
  auto point=[&](float a,float r){return p+right*(r*cosf(a))+up*(r*sinf(a));};
  const int N=80;
  for(int j=0;j<N;j++){
    float a=TAU*j/N,q=TAU/N;
    b.st=S(0xffaf3e,M_GLOW,.31f,.70f);b.cyl(point(a,74),point(a+q,74),1.04f,1.04f,6,false);
    if(j%5<3){
      float theta=a+gTime*.147f;
      b.st=S(0x4ef6ef,M_GLOW,.27f,.76f);b.cyl(point(theta,78),point(theta+q,78),.54f,.54f,5,false);
    }
    if(j%20==0){
      b.st=S(0xffdb8a,M_GLOW,.31f,.82f);
      b.cyl(point(a,64),point(a,84),.45f,1.03f,6);
      b.cyl(point(a,64),point(a+.06f,69),.65f,.4f,6);
      b.cyl(point(a,64),point(a-.06f,69),.65f,.4f,6);
    }
  }
}
static void instruments(const Snap &s,const View &v){
  if(!flying())return;
  const int count=quota();
  bool full=beacons>=count,finale=mission==21,manual=sortie.state==JetPilot::FLY;
  const float c=ink.W*.5f,h=ink.H;
  auto C=[](unsigned col,float a=1.f){return Ink::C(col,a);};
  const unsigned dark=0x041426,teal=0x75fff2,amber=0xffc45a,paper=0xeaffff;
  const Beacon &next=beacon(beacons);
  auto state=sortie.state;
  std::string label=full?"QUAY 87":next.name;
  std::string hint;
  if(state==JetPilot::READY)hint=ink.mark("W")+(full?"   Relaunch and land":"   Launch");
  else if(state==JetPilot::RECOVER)hint="Relaunch from deck";
  else if(state==JetPilot::PARKED)hint=full?ink.mark("F")+"   Leave the jet":ink.mark("W")+"   Relaunch";
  else if(state==JetPilot::LAUNCH)hint=full?"Return for landing":"Bank right over the water";
  else if(state==JetPilot::RETURN || state==JetPilot::FINAL || state==JetPilot::ROLL)
    hint=full?"Returning to deck":"Relaunch after landing";
  else if(full)hint=ink.mark("R")+"   Assisted return";
  else{
    vec3 d=next.p-s.pos;
    float heading=wrapPi(atan2f(d.z,d.x)-s.heading);
    int angle=int(lroundf(fabsf(heading)*180/PI));
    hint=angle<=3?"ON COURSE":fmt("%s %02d DEG",heading<0?"LEFT":"RIGHT",angle);
    hint+=fmt("    /    %s %d M",fabsf(d.y)<14?"ALT":d.y>0?"CLIMB TO":"DIVE TO",int(lroundf(next.p.y-WATER_Y)));
    // Keep an aim point visible beyond the scene's far plane and in heavy rain.
    const vec3 z=norm(v.at-v.eye),x=norm(cross(z,v.up)),y=cross(x,z),rel=next.p-v.eye;
    const float depth=dot(z,rel),scale=h*.5f/tanf(v.fov*.5f);
    if(depth>2){
      float a=c+dot(x,rel)*scale/depth,b=h*.5f-dot(y,rel)*scale/depth;
      if(a>62 && a<ink.W-62 && b>160 && b<h-68){
        float r=clampf(74*scale/depth,14,39);
        ink.ring(a,b,r,4,C(dark,.70f));
        ink.ring(a,b,r,1.65f,C(amber));
        ink.disc(a,b,2.4f,C(teal));
        for(float side:{1.f,-1.f}){
          ink.line({a+side*(r-5),b},{a+side*(r+6),b},2.1f,C(teal));
          ink.line({a,b+side*(r-5)},{a,b+side*(r+6)},2.1f,C(teal));
        }
      }
    }
  }
  float top=manual?91:90;
  ink.box(c-203,top,406,55,5,C(dark,.89f));
  ink.box(c-203,top,3,55,1,C(full?teal:amber));
  ink.text(FN_CAPS,12,c-189,top+15,C(full?teal:amber),fmt("%s    /    %d OF %d",finale?"VICTORY LAP":"QUAY 87",beacons,count));
  ink.text(FN_CAPS,12,c+190,top+15,C(paper),hint,1);
  ink.text(FN_CAPS,14,c-189,top+36,C(paper),label);
  if(!full)ink.text(FN_CAPS,13,c+189,top+36,C(teal),fmt("%d M",int(len(next.p-s.pos))),1);
  for(int i=0;i<count;i++){
    float step=402.f/count;
    ink.box(c-199+i*step,top+53,step-3,2,0,C(i<beacons?teal:i==beacons?amber:0x314454));
  }
}
} // LCLine

namespace LCLine {
// The abandoned exchange in the passage behind the Drowned Quarter turnstiles.
// Cassette is intentional, slim amber metal shell, black reels and white leaders.
// Archive terminal and pressure rack replace one news box and have solid bases.
static void drawLab(MB b){
  if(!lab()||len2(under::me.p-recorder)>62*62)return;
  b.X=mTrans({recorder.x,0,recorder.z});
  const auto steel=S(0x858fac,M_METAL,.24f,0,.68f), shell=S(0x354357,M_STEEL,.49f,0,.79f),
      dark=S(0x0d1523,M_METAL,.43f,0,.44f), line=S(0x44e6fb,M_GLOW,.31f,.64f),
      amber=S(0xff9131,M_GLOW,.28f,.47f),tan=S(0xffd184,M_METAL,.28f,0,.66f);
  float phase=gTime*4.85f;
  // The return wall of the lab. Keep the rack flush with the tiled wall so
  // the passage to the turnstiles stays clear for every stair layout.
  b.st=dark;b.roundBox({-.629f,1.108f,1.376f},{.049f,.918f,.721f},.018f);
  for(float z:{.673f,2.079f}){
    b.st=steel;b.cyl({-.562f,.07f,z},{-.562f,2.284f,z},.028f,.028f,8);
    b.st=amber;b.box({-.532f,1.013f,z},{.006f,.201f,.008f});
  }
  for(int j=0;j<4;j++){
    float z=.89f+j*.326f;
    b.st=shell;
    b.cyl({-.537f,.52f,z},{-.537f,1.795f,z},.096f,.096f,16);
    b.st=steel;
    for(float y:{.51f,.64f,1.6f,1.78f})
      b.cyl({-.537f,y,z},{-.537f,y+.054f,z},.105f,.105f,16);
    b.st=dark;
    b.box({-.438f,1.118f,z},{.01f,.402f,.047f});
    for(int n=0;n<9;n++){
      b.st=n<(j==2?7:4-j)?(j==2?amber:line):shell;
      b.box({-.426f,.807f+n*.077f,z},{.005f,.023f,.031f});
    }
    b.st=steel;
    b.tube({{-.531f,1.841f,z},{-.531f,2.014f,z},{-.551f,2.096f,z-.035f},{-.663f,2.11f,z-.043f}},.019f,7);
    b.st=tan;
    b.tube({{-.527f,.54f,z},{-.527f,.37f,z},{-.55f,.286f,z+.023f},{-.659f,.257f,z+.074f}},.017f,7);
  }
  b.st=dark;b.box({-.568f,2.185f,1.377f},{.112f,.067f,.739f});
  b.st=line;b.box({-.478f,2.116f,1.377f},{.017f,.008f,.601f});
  b.st=shell;b.tube({{-.632f,2.203f,1.94f},{-.632f,2.203f,.342f},
                     {-.521f,2.116f,.091f},{-.461f,1.97f,-.2f}},.023f,7);
  R.light(recorder+vec3{-.21f,.806f,1.42f},{.085f,.51f,.75f},2.4f);
  b.st=dark;b.roundBox({0,1.14f,-.35f},{.556f,1.14f,.203f},.036f);
  for(float d:{1.f,-1.f}){
    float x=d*.548f;
    b.st=steel;b.cyl({x,0,-.34f},{x,2.38f,-.34f},.034f,.034f,10);
    b.st=line;b.box({x,1.64f,-.29f},{.009f,.529f,.009f});
    b.st=dark;b.box({d*.445f,.479f,.021f},{.052f,.479f,.203f});
    b.st=shell;b.cyl({x,.13f,.241f},{x,2.33f,-.283f},.014f,.014f,7);
    b.st=tan;
    b.tube({{d*.504f,1.00f,.143f},{d*.498f,1.078f,.025f},{d*.461f,1.12f,-.055f},
            {d*.461f,1.68f,-.092f},{d*.427f,1.76f,-.166f}},.012f,6);
  }
  b.st=steel;b.roundBox({0,.91f,-.095f},{.566f,.053f,.427f},.021f);
  b.st=shell;b.roundBox({0,.46f,-.1f},{.436f,.425f,.319f},.024f);
  for(int j=0;j<3;j++){
    float y=.229f+j*.244f;
    b.st=dark;b.roundBox({0,y,.229f},{.39f,.104f,.011f},.009f);
    b.st=steel;b.box({0,y+.045f,.249f},{.156f,.009f,.021f});
    for(int k=0;k<6;k++){b.st=(j+k)%4?steel:amber;b.box({-.322f+.032f*k,y-.062f,.241f},{.009f,.009f,.004f});}
  }
  b.st=dark;b.roundBox({0,2.302f,-.241f},{.593f,.051f,.262f},.03f);
  b.st=tape?line:amber;b.box({0,2.29f,.026f},{.501f,.008f,.009f});
  b.st=shell;b.roundBox({0,1.748f,-.131f},{.438f,.332f,.105f},.027f);
  b.st=dark;b.roundBox({0,1.767f,-.033f},{.39f,.249f,.029f},.022f);
  b.st=S(0x052a36,M_GLOW,.25f,.062f);b.box({0,1.763f,.002f},{.35f,.2f,.009f});
  for(int i=0;i<36;i++){
    float a=i-.5f*35, x=.018f*a;
    float s=.009f+.066f*fabsf(sinf(phase*.5f+a*.46f)+.60f*cosf(.733f*a-phase));
    b.st=i%7?line:amber;
    b.box({x,1.746f,.013f},{.0024f,tape?.003f:s,.001f});
  }
  b.st=line;b.box({-.245f,1.922f,.014f},{.076f,.005f,.002f});b.box({-.266f,1.602f,.014f},{.057f,.003f,.002f});
  for(int j=0;j<8;j++){
    b.st=j*2<8+8*sinf(phase*.27f)?amber:dark;
    b.box({.155f+j*.023f,1.917f,.014f},{.007f,.009f,.002f});
  }
  b.st=dark;b.roundBox({0,1.085f,.028f},{.221f,.12f,.191f},.013f);
  b.st=steel;b.box({0,1.191f,.106f},{.205f,.038f,.10f});
  b.st=dark;b.box({0,1.202f,.139f},{.149f,.03f,.083f});
  for(int j=0;j<6;j++){b.st=(j==2)?amber:steel;b.box({-.151f+j*.058f,1.02f,.232f},{.022f,.018f,.02f});}
  // Four capped ampoules with dark resin in an insulated caddy.
  for(float d:{1.f,-1.f}){
    b.st=dark;b.roundBox({.343f*d,1.015f,.088f},{.112f,.052f,.13f},.008f);
    for(float a:{-.047f,.047f}){
      vec3 p{.344f*d+a,1.036f,.083f};
      if(d<0 || !cache){
        b.st=S(0x41304b,M_METAL,.12f,0,.4f);
        b.cyl(p,p+vec3{0,.241f,0},.038f,.038f,12);
        b.st=steel;b.cyl(p+vec3{0,.238f,0},p+vec3{0,.27f,0},.041f,.039f,12);
        b.st=d>0?amber:line;b.cyl(p+vec3{0,.185f,0},p+vec3{0,.202f,0},.039f,.039f,12,false);
      }
    }
  }
  if(!tape){
    b.st=tan;b.roundBox({0,1.249f,.208f},{.114f,.065f,.018f},.007f);
    b.st=amber;b.box({0,1.295f,.227f},{.098f,.007f,.001f});
    for(float x:{-.055f,.055f}){
      b.st=dark;b.cyl({x,1.238f,.226f},{x,1.238f,.23f},.027f,.027f,14);
      b.st=steel;b.cyl({x,1.238f,.23f},{x,1.238f,.232f},.009f,.009f,10);
    }
    b.st=dark;b.box({0,1.238f,.227f},{.033f,.009f,.002f});
    R.light(recorder+vec3{0,.17f,.487f},vec3{2.96f,1.12f,.133f}*(.73f+.2f*sinf(phase)),2.55f);
  }
  R.light(recorder+vec3{0,.882f,.45f},{.12f,1.72f,2.53f},4.75f);
}
}
void JetPilot::panel(const Snap &s,const View &v,float dt,GLuint fb,int pw,int ph){
  ink.begin(fb,pw,ph);
  auto C=[](unsigned c,float a=1){return Ink::C(c,a);};
  float w=ink.W,h=ink.H,c=w*.5f,y=h*.5f;
  unsigned teal=0x75fff2,amber=0xffc45a,paper=0xeaffff,dark=0x041426;
  int deg=(int(lroundf(s.heading*180/PI))+450)%360;
  auto home=flat(launchPoint()-s.pos);
  bool stopped=state==PARKED||state==READY;
  const char *phase=state==LAUNCH?"CATAPULT":state==READY?"CLEARED FOR LAUNCH":state==RETURN?"AUTO RETURN":
      state==FINAL?"ON APPROACH":state==ROLL?"ARRESTING":state==PARKED?"DECK SECURE":state==RECOVER?"FLIGHT RESET":
      edge?"LIMIT   /   TURNING":warn>0?"PULL UP":LCLine::flying()?"LAST CALL":"FREE FLIGHT";
  bool alert=state==RECOVER||(state==FLY&&(edge||warn>0));
  ink.box(c-174,16,348,49,6,C(dark,.84f));
  ink.text(FN_CAPS,12,c-156,32,C(teal),name(s.jet));
  ink.text(FN_CAPS,12,c-156,51,C(paper),fmt("HDG    %03d",deg));
  ink.box(c-11,23,1,34,0,C(teal,.48f));
  ink.text(FN_CAPS,12,c+81,32,C(alert?amber:paper),phase,0);
  ink.text(FN_CAPS,11,c+81,51,C(teal),fmt("QUAY 87   /   %d M",int(len(home))),0);
  // A signed bearing bug travels round the heading tape.
  if(!stopped){
    ink.box(c-126,69,252,18,3,C(dark,.64f));
    for(int i=-12;i<=12;i++){
      float x=c+i*10;ink.line({x,71},{x,71+(i%3?4.f:8.f)},1,C(paper,.65f));
    }
    vec3 destination=LCLine::flying() && state==FLY && LCLine::beacons<LCLine::quota() ?
        LCLine::beacon(LCLine::beacons).p-s.pos : home;
    float d=wrapPi(atan2f(destination.z,destination.x)-s.heading);
    ink.box(c-1,70,2,15,0,C(teal));ink.ring(c+118*d/PI,79,4,2,C(amber));
  }
  float offset=std::min(w*.307f,h*.48f);
  for(int side:{-1,1}){
    float x=c+offset*side;
    ink.box(x-49,y-29,98,58,4,C(dark,.79f));
    ink.box(x+side*47-1,y-22,2,44,0,C(teal));
    ink.text(FN_CAPS,11,x,y-15,C(teal),side<0?"SPEED   KT":"ALT   M",0);
    ink.text(FN_STEN,26,x,y+9,C(paper),fmt("%03d",int(.5f+(side<0?speed*1.94384f:s.pos.y-WATER_Y))),0);
    if(side<0){
      ink.box(x-44,y+34,88,4,1,C(dark,.81f));
      ink.box(x-44,y+34,88*thrust,4,1,C(thrust>.83f?amber:teal));
    }else if(gear>.01f){
      ink.box(x-44,y+31,88,20,3,C(dark,.77f));
      ink.text(FN_CAPS,11,x,y+41,C(gear>.98f?teal:amber),gear>.98f?"GEAR DOWN":"GEAR",0);
    }
  }
  if(inside){
    ink.ring(c,y,6,1.7f,C(teal,.88f));
    ink.line({c,y-6},{c,y-13},2,C(teal));
    for(float side:{-1.f,1.f})ink.line({c+6*side,y},{c+22*side,y},2,C(teal));
    Ink::Turn t(ink,c,y,-s.bank);
    float base=y+clampf(tanf(s.elevation-tilt-.046f)*h*.5f/tanf(v.fov*.5f),-130,130);
    for(float side:{-1.f,1.f}){
      ink.line({c+47*side,base},{c+123*side,base},1.6f,C(teal,.88f));
      ink.line({c+123*side,base},{c+123*side,base-6},1.6f,C(teal,.88f));
    }
  }
  chart.radar(s,v,dt,98,h-126,68,.93f);
  LCLine::instruments(s,v);
  if(help || stopped){
    struct Bind{const char *k,*a;};
    std::vector<Bind> row;
    if(stopped)row={{"W","Launch"},{"C","View"},{"F","Leave jet"}};
    else if(state==RETURN)row={{"R","Cancel return"},{"C","View"}};
    else if(state==FINAL||state==ROLL||state==LAUNCH)row={{"C","View"}};
    else if(Gamepad::connected)row={{"@RT @LT","Throttle / brake"},{"@LS","Bank / climb / dive"},{"@X","Land"},{"@RS","View"}};
    else row={{"W S","Throttle"},{"A D","Bank"},{"SPACE","Climb"},{"SHIFT","Dive"},{"R","Land"},{"C","View"}};
    float total=0;
    for(auto b:row)total+=ink.keysW(b.k,12)+ink.width(FN_BODY,14,b.a)+22;
    float x=c-total*.5f+6;
    ink.box(c-total*.5f-9,h-50,total+18,36,6,C(dark,.85f));
    for(auto b:row){
      x+=ink.keys(x,h-32,b.k,12)+7;
      ink.text(FN_BODY,14,x,h-32,C(paper),b.a);x+=ink.width(FN_BODY,14,b.a)+15;
    }
  }
  saves.mark();meter.paint();ink.flush();
}
// Public venues. Coordinates are local to the threshold. Only the occupied
// room has resident geometry. Fixed lighting shares the same coordinate system
// as its fixtures, the real time traces and the foot navigation rectangles.
