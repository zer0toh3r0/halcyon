#include "underline/Compass.inc"
namespace Raceway {
static constexpr unsigned MINT=0x5df7df,NIGHT=0x06121e,AMBER=0xffc566,CORAL=0xff644d,PALE=0xf2f9fa,SMOKE=0xaac2d0;
static bool inView(){
  return !missions.race.over&&missions.race.gate.size()>1&&
    missions.race.at>0&&missions.race.at<=missions.race.last()&&!hero.dead&&!hero.busted&&
    !LC::opening&&!LC::scene&&!IFone::phone.active()&&!missions.talking()&&
    !under::run.on()&&(!active()||!run.unseated);
}
static const char *description(const Reading &h){
  if(h.finish)return "FINISH";
  if(fabsf(h.turn)>2.58f)return h.turn<0?"HAIRPIN L":"HAIRPIN R";
  if(fabsf(h.turn)<.35f)return "STRAIGHT";
  if(fabsf(h.turn)<.96f)return h.turn<0?"BEAR LEFT":"BEAR RIGHT";
  return h.turn<0?"TURN LEFT":"TURN RIGHT";
}
// Work in the gate's approach plane. Keep all mass outside the racing
// line except for one high-mounted direction sign. No physics objects.
static void gateArt(MB &b,const Snap &s,const View &v){
  if(!inView())return;
  const Race &q=missions.race;
  Reading h=readGate(q,s.pos,len2(flat(v.at-v.eye))>.001f?norm(flat(v.at-v.eye)):yawDir(hero.yaw));
  float d=len(v.eye-h.point);
  if(!h.valid||d>490||d<1.6f)return;
  bool corner=fabsf(h.turn)>=.35f&&!h.finish;
  unsigned colour=h.finish?AMBER:MINT;
  float power=smooth(490,320,d)*(.38f+.25f*smooth(22,155,d));
  auto frame=S(0x0d1523,M_METAL,.24f,0,.7f),steel=S(0x465269,M_STEEL,.32f);
  auto key=S(colour,M_GLOW,.15f,power),turn=S(corner?AMBER:colour,M_GLOW,.16f,power);
  auto white=S(0xf7fcff,M_GLOW,.19f,power*.9f);
  vec3 up{0,1,0},right=norm(cross(h.approach,up));
  vec3 floor=h.point;floor.y=onLand(h.point+up*.16f).y+.068f;
  if(fabsf(floor.y-h.point.y)>2)floor.y=h.point.y-.3f;
  float wide=clampf(q.R*.74f,3.8f,9.25f),y=5.56f;
  float large=1.f+.51f*smooth(54,245,d),beam=.069f*large;
  MB m=b;m.X=mQuat(quat{});
  auto line=[&](Finish f,vec3 a,vec3 z,float w){
    m.st=f;m.cyl(a,z,w,w,d<80?8:5,true);
  };
  auto arc=[&](Finish f,vec3 a,vec3 c,vec3 end,float w){
    vec3 last=a;
    for(int j=1;j<=6;j++){
      float t=j/6.f;
      vec3 p=a*((1-t)*(1-t))+c*(2*t*(1-t))+end*(t*t);
      line(f,last,p,w);last=p;
    }
  };
  bool back=dot(v.eye-h.point,h.approach)>0;
  vec3 front=h.approach*(back?1.f:-1.f),offset=front*.161f;
  for(float sign:{-1.f,1.f}){
    vec3 side=right*sign,rim=floor+side*wide;
    vec3 in=rim+up*(y-1.42f),cap=rim+up*y,cornerPt=cap-side*1.42f;
    vec3 tail=cornerPt-side*std::max(.35f,wide-3.38f*large);
    bool outside=corner&&sign*h.turn>0;
    auto colourSide=outside?turn:key;
    for(int layer:{0,1}){
      vec3 delta=layer?offset:vec3{};
      Finish coat=layer?colourSide:frame;
      float w=beam*(layer?1.f:2.22f);
      line(coat,rim+up*.14f+delta,in+delta,w);
      arc(coat,in+delta,cap+delta,cornerPt+delta,w);
      line(coat,cornerPt+delta,tail+delta,w);
    }
    // A second laminated rail, sockets and a sequence of direction vanes.
    if(d<136){
      line(steel,rim+side*.26f+up*.12f,rim+side*.26f+up*3.94f,.066f);
      for(int i=0;i<5;i++){
        vec3 p=rim+up*(.23f+i*.91f);
        line(frame,p,p+side*.315f,.105f);
        line(colourSide,p+side*.27f+up*.16f,p+side*.27f+up*.53f,.041f);
      }
      R.lights.push_back({rim+up*.88f,rgb(outside?AMBER:colour)*2.8f,4.7f,h.approach*1.28f,.22f});
      for(int i=0;i<6;i++){
        vec3 p=rim-h.approach*(1.9f+1.6f*i);
        line(i?colourSide:white,p,p+h.approach*.91f,.050f);
      }
      if(wide>5&&!back){
        MB plaque=b;
        plaque.X=mAt(rim-side*1.28f+up*(y-.66f)+offset,atan2f(right.z,right.x));
        plaque.st=frame;plaque.box({},{1.09f,.33f,.068f});
        Bay::lettering(plaque,h.finish?"LINE":fmt("%02d",q.at).c_str(),{0,0,.076f},.414f,white);
        plaque.st=colourSide;plaque.box({sign*.91f,0,.077f},{.036f,.23f,.016f});
      }
    }
    for(int i=0;i<3;i++){
      float a=fmodf(s.t*.85f+.33f*i,1.f);
      auto f=a>.62f?white:colourSide;
      vec3 c=rim-side*(.48f+i*.615f)+up*1.79f;
      for(float k:{-1.f,1.f}){
        vec3 from=c+up*(k*.73f),to=c-side*.47f;
        line(frame,from,to,beam*1.96f);
        line(f,from+offset,to+offset,beam*1.13f);
      }
    }
    // Delineate the precise crossing with alternating flush luminous pads.
    if(d<72.f)for(int j=0;j<7;j++){
      vec3 a=floor+side*(wide*(j+.09f)/7);
      line(j%2?white:colourSide,a,a+side*(wide*.109f),.031f);
    }
  }
  vec3 mid=floor+up*y;
  vec3 rx=back?-right:right;
  // Cut corners and a directional rim keep the arrow legible against a
  // bright billboard. Double-sided approach uses a true exit vector.
  auto plate=[&](Finish finish,vec3 c,float w,float hgt,float bevel){
    vec3 x=rx*w,y=up*hgt,o=rx*bevel,z=up*bevel;
    m.st=finish;
    m.quad(c-x+o-y,c+x-o-y,c+x-o+y,c-x+o+y);
    m.quad(c-x-y+z,c-x+o-y,c-x+o+y,c-x+y-z);
    m.quad(c+x-o-y,c+x-y+z,c+x+y-z,c+x-o+y);
  };
  float card=h.finish?2.36f:1.75f;
  plate(turn,mid,card*large,1.22f*large,.35f);
  plate(frame,mid+front*.031f,(card-.086f)*large,1.135f*large,.34f);
  mid+=front*.16f;
  if(h.finish){
    for(int i=0;i<10;i++)for(int j=0;j<4;j++)if((i+j)%2==0){
      vec3 p=mid+rx*((i-4.5f)*.38f*large)+up*((j-1.5f)*.38f*large);
      m.st=white;vec3 w=rx*(.19f*large),z=up*(.19f*large);
      m.quad(p-w-z,p+w-z,p+w+z,p-w+z);
    }
    return;
  }
  vec3 direction=up*(dot(h.exit,h.approach)*(back?-1.f:1.f))+rx*dot(h.exit,rx);
  vec3 wing=rx*dot(direction,up)-up*dot(direction,rx);
  vec3 peak=mid+direction*(.78f*large);
  for(float a:{-1.f,1.f})line(white,peak,peak+(wing*a-direction)*(.62f*large),large*.148f);
  line(turn,peak-direction*(.1f*large),peak-direction*(1.51f*large),large*.142f);
  if(d<104.f){
    // Project the same vector on the tarmac immediately beyond the line.
    for(int j=0;j<3;j++){
      vec3 head=floor+h.exit*(1.7f+j*1.72f);
      for(float sign:{-1.f,1.f}){
        vec3 w=cross(h.exit,up)*sign;
        line(j==1?white:turn,head,head+w*.96f-h.exit*1.14f,.061f);
      }
    }
  }
}

// The same pointer is used by the windscreen compass and edge return cue.
static void needle(vec2 p,vec2 d,float r,unsigned col){
  vec2 x{-d.y,d.x},tip=p+d*r,heel=p-d*(r*.69f),notch=p-d*(r*.18f);
  ink.poly({tip,heel-x*(r*.72f),notch},Ink::C(PALE));
  ink.poly({tip,notch,heel+x*(r*.72f)},Ink::C(col));
}
// Clipped anodised panels. The rim is cut back at two corners so adjacent
// information groups read separately against busy shop windows.
static void panel(float x,float y,float w,float h,unsigned col,float edge=10){
  auto shape=[&](float margin,vec4 c){
    float a=x+margin,b=y+margin,r=x+w-margin,d=y+h-margin;
    ink.poly({{a+edge,b},{r,b},{r,d-edge},{r-edge,d},{a,d},{a,b+edge}},c);
  };
  ink.shade(x,y+3,w,h,7,9,Ink::C(0x000510,.45f));
  shape(0,Ink::C(col,.69f));
  shape(1,Ink::C(NIGHT,.967f));
  ink.box(x+edge,y,std::min(w*.39f,84.f),2.6f,0,Ink::C(col));
  ink.box(x+w-edge-23,y+h-2,23,2,0,Ink::C(col));
}
static void slashes(float x,float y,float h,unsigned col){
  for(int j=0;j<4;j++){
    float a=x+j*6.2f;
    ink.poly({{a,y+h},{a+4,y},{a+7.5f,y},{a+3.5f,y+h}},Ink::C(j==3?CORAL:col));
  }
}
static void manoeuvre(vec2 p,float turn,bool finish,unsigned col){
  auto c=Ink::C(col);
  if(finish){
    ink.checks(p.x-10,p.y-10,23,15,4,Ink::C(PALE),Ink::C(0x324658));
    ink.line({p.x-11,p.y-13},{p.x-11,p.y+14},2.4f,c);return;
  }
  float side=turn<0?-1.f:1.f,a=fabsf(turn);
  auto point=[&](float x,float y){return p+vec2{x*side,y};};
  auto stroke=[&](float x,float y,float u,float v){ink.line(point(x,y),point(u,v),4.6f,c);};
  auto head=[&](vec2 tip,vec2 f){
    vec2 r{-f.y,f.x},heel=tip-f*10;
    ink.poly({tip,heel-r*7.8f,heel+r*7.8f},c);
  };
  if(a<.35f){stroke(0,13,0,-6);head(point(0,-15),{0,-1});}
  else if(a<.96f){
    stroke(-7,13,-7,4);stroke(-7,4,6,-8);
    head(point(12,-13),{side*.735f,-.679f});
  }else if(a<2.58f){
    stroke(-9,13,-9,-1);stroke(-9,-1,-5,-5);stroke(-5,-5,6,-5);
    head(point(15,-5),{side,0});
  }else{
    stroke(-9,13,-9,-2);stroke(-9,-2,-4,-9);stroke(-4,-9,4,-9);
    stroke(4,-9,9,-2);stroke(9,-2,9,4);head(point(9,13),{0,1});
  }
}
static std::string timerText(float seconds){
  int cs=std::max(0,int(seconds*100.f));
  return fmt("%01d:%02d.%02d",cs/6000,(cs/100)%60,cs%100);
}
static void timing(const Race &q){
  const auto &ev=event(run.id);
  const bool timed=ev.mode==TIME;
  unsigned col=ev.mode==SLIP?CORAL:timed?AMBER:MINT;
  auto paper=Ink::C(PALE),fg=Ink::C(col),dim=Ink::C(SMOKE);
  float x=26,y=18,w=253;
  panel(x,y,w,106,col);
  slashes(x+14,y+11,11,col);
  static const char *names[]={"SPRINT","CIRCUIT","TIME ATTACK","PINK SLIP"};
  ink.text(FN_CAPS,12.5f,x+50,y+16,fg,names[int(ev.mode)]);
  std::string tag=q.laps>1?fmt("LAP  %d / %d",(q.at-1)/int(q.gate.size())+1,q.laps):fmt("%.2f KM",distance(run.id)*.001f);
  ink.fit(FN_CAPS,12.5f,x+w-15,y+16,dim,tag,80,1);
  ink.fit(FN_STEN,24,x+14,y+40,paper,ev.name,w-28);
  ink.box(x+14,y+56,w-28,1,0,Ink::C(0x436379,.77f));
  ink.text(FN_CAPS,11.5f,x+14,y+68,dim,timed?"GATES":"POSITION");
  ink.text(FN_CAPS,11.5f,x+111,y+68,dim,timed?"TIME LEFT":"RACE TIME");
  const float clock=timed?std::max(0.f,limit(run.id,run.level)-q.t):q.t;
  int place=timed?q.at-1:q.place,field=timed?q.last():1+int(q.foe.size());
  ink.fit(FN_STEN,22,x+14,y+87,fg,fmt("%02d / %02d",place,field),87);
  ink.box(x+98,y+66,1,27,0,Ink::C(0x3c5965));
  ink.fit(FN_DIN,24,x+111,y+87,timed&&clock<10?Ink::C(CORAL):paper,timerText(clock),125);
}
static void lights(const Race &q){
  // Use only the simulation's countdown and running clock. Pausing, a
  // dropped frame, or a skipped number cannot leave a lamp latched.
  if(q.count<=0&&q.t>.67f)return;
  bool green=q.count<=0;
  float fade=green?1-smooth(.34f,.67f,q.t):smooth(3.6f,3.37f,q.count);
  if(fade<.005f)return;
  Ink::Dim dim(ink,fade);
  int digit=std::clamp(int(ceilf(q.count)),0,3);
  unsigned col=green?MINT:digit==1?AMBER:CORAL;
  float cx=ink.W*.5f,y=std::max(167.f,ink.H*.259f);
  float pulse=green?1-smooth(0,.27f,q.t):1-smooth(.0f,.26f,ceilf(q.count)-q.count);
  panel(cx-127,y,254,68,col,13);
  for(float k:{-1.f,1.f})for(int i=0;i<3;i++){
    float a=cx+k*(136.f+11.f*i+3*pulse);
    ink.line({a+6*k,y+16},{a-2*k,y+50},4.0f,Ink::C(col,.92f-.24f*i));
  }
  for(int i=0;i<3;i++){
    float x=cx-94+41*i;
    bool live=green||(q.count<=3-i);
    ink.disc(x,y+34,17,Ink::C(0x09121b),1.25f,Ink::C(live?col:0x567280));
    if(live){
      ink.shade(x-12,y+22,24,24,12,10,Ink::C(col,.53f));
      ink.disc(x,y+34,12.9f,Ink::C(col));
      ink.arc(x,y+34,9.f,1.8f,3.7f,5.25f,Ink::C(0xffffff,.56f));
    }else ink.disc(x,y+34,12.5f,Ink::C(0x223447));
  }
  ink.box(cx+17,y+12,1,44,0,Ink::C(0x426070));
  std::string value=green?"GO":q.count>3?"READY":std::to_string(digit);
  ink.fit(FN_STEN,q.count>3?23.f:42.f+3*pulse,cx+71,y+34,Ink::C(green?MINT:PALE),value,82,0);
}

static void guide(GLuint fb,int pw,int ph,const Snap &s,const View &v){
  if(!inView())return;
  const Race &q=missions.race;
  vec3 f=norm(v.at-v.eye);
  vec3 nose=len2(flat(f))>.0001f?norm(flat(f)):yawDir(hero.yaw);
  Reading h=readGate(q,s.pos,nose);
  if(!h.valid)return;
  ink.begin(fb,pw,ph);
  if(active())timing(q);
  const bool reverse=dot(yawDir(s.heading),h.aim)<-.65f;
  bool corner=fabsf(h.turn)>=.35f&&!h.finish;
  unsigned col=reverse?CORAL:h.finish?AMBER:MINT;
  unsigned next=reverse?CORAL:corner||h.finish?AMBER:MINT;
  auto paper=Ink::C(PALE),soft=Ink::C(SMOKE),neon=Ink::C(col);
  float x=ink.W*.5f-172,y=15;
  int gate=std::min(q.at,q.last()),last=q.last();
  std::string metres=fmt("%d m",int(h.metres+.5f));
  panel(x,y,344,72,col,12);
  float cx=x+38,cy=y+34;
  ink.disc(cx,cy,23,Ink::C(0x102536));
  ink.ring(cx,cy,24,1.3f,Ink::C(col,.45f));
  for(int j=0;j<12;j++){
    float a=TAU*j/12.f;
    float r=j%3?2.5f:4.7f;
    vec2 d{cosf(a),sinf(a)},p{cx,cy};
    ink.line(p+d*(24-r),p+d*24.f,j%3?1.f:1.55f,Ink::C(col,j%3?.48f:.91f));
  }
  needle({cx,cy},{sinf(h.bearing),-cosf(h.bearing)},16,col);
  ink.text(FN_CAPS,12.5f,x+75,y+19,neon,h.finish?"LAST GATE":fmt("GATE  %02d / %02d",gate,last));
  ink.fit(FN_STEN,29,x+75,y+43,paper,metres,92);
  ink.box(x+173,y+11,1,44,0,Ink::C(0x3c5965));
  manoeuvre({x+201,y+34},reverse?h.bearing:h.turn,!reverse&&h.finish,next);
  std::string note=reverse?"OFF COURSE":h.finish?"AT LINE":corner?
    fmt("AT GATE   /   %d DEG",int(fabsf(h.turn)*180/PI+.5f)):"AT GATE";
  ink.fit(FN_CAPS,11.8f,x+227,y+19,soft,note,103);
  ink.fit(FN_CAPS,18.3f,x+227,y+42,Ink::C(next),reverse?"U-TURN":description(h),103);
  // Project progress along each required leg. The tick cadence follows
  // gate order, including across the lap line. Never advance state here.
  int n=std::min(36,last);
  float cell=314.f/n;
  float fraction=sat(1.f-h.metres/std::max(.01f,len(q.g(gate)-q.g(gate-1))));
  float progress=(gate-1.f+fraction)*n/last;
  for(int i=0;i<n;++i){
    float a=x+15+i*cell,bar=cell-2;
    ink.box(a,y+62,bar,3,0,Ink::C(0x33505e));
    float t=sat(progress-i);
    if(t>0)ink.box(a,y+62,bar*t,3,0,neon);
  }
  if(active()&&run.held>.045f){
    panel(x,y,344,72,AMBER,12);
    ink.key(x+21,y+34,"E",17);
    ink.text(FN_CAPS,18,x+69,y+23,Ink::C(AMBER),"HOLD TO WITHDRAW");
    ink.text(FN_BODY,15,x+69,y+45,paper,"No car changes hands");
    ink.box(x+15,y+61,314*sat(run.held/GIVE_UP),4,0,Ink::C(AMBER));
  }
  lights(q);
  vec3 delta=h.point+vec3{0,1,0}-v.eye;
  auto e=edge(delta,f,qrot(qaxis(f,v.roll),v.up),v.fov,ink.W,ink.H);
  if(e.visible){
    float side=e.at.x>ink.W*.5f?1.f:-1.f;
    float bx=e.at.x-53,by=e.at.y-21;
    panel(bx,by,106,42,col,7);
    needle(e.at+vec2{side*32,0},e.heading,13,col);
    ink.fit(FN_CAPS,16,e.at.x-side*14,e.at.y,paper,metres,59,0);
  }
  ink.flush();
}
}
