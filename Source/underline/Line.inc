namespace UL {
enum Page { CLOSED,HUB,STORE,DETAIL,BOARD,ENTRY,BENCH,LOT,CUT,INSPECT,MAP,NOTE,STOLEN };
struct Menu {
  int page=0,row=0,car=0,event=0,diff=0,who=0,previous=0;
  bool ask=false,phone=false;
  float angle=.76f,phase=0;
  std::string status;
  Car draft{},priorLook{};
  int lookIndex=0;
  void go(int p,int r=0){page=p;row=r;ask=false;status.clear();phase=0;}
  void close(){
    page=0;Bay::preview=false;Bay::delay=.25f;
    if(Bay::room>=0)Bay::lineup();
    gKeys=Keys();
  }
};
static Menu menu;
static int scene=-1,lineIndex=0;
static float idle=0,lineTime=0,skip=0;
static bool aired=false,away=false;
static int testId=-1,testGen=0;
static float testLeft=0;
static View lastView{};
static int driverId=0,level=0,after=-1;
constexpr unsigned ice=0x5ef7e0,red=0xff636e,gold=0xffbd63,white=0xf5fbff,faint=0xb4c6d3,dark=0x08131f;
static bool freeStreet(){
  return !LC::mission&&!LC::opening&&!LC::scene&&LC::ready()&&!visitHall.active()&&!Raceway::active()
    &&!Chrome::panel.open&&!rapid.active&&!hero.dead&&!hero.busted&&!transitReboot&&hero.mode!=PM_RAGDOLL;
}
static Vehicle* activeCar(){
  int i=missions.gift.i;
  return i>=0&&cars.v[i].on&&cars.v[i].gen==missions.gift.gen?&cars.v[i]:nullptr;
}
static bool remote(){return away&&activeCar();}
static void uncall(){away=false;data.active=0;}
static bool store(){
  auto *p=activeCar();
  if(p&&hero.veh==p->id)return false;
  if(p){
    p->mission=false;
    if(p->driver==DR_NONE)cars.remove(p->id);
  }
  missions.gift={};missions.giftGone=true;uncall();saves.due=.1f;return true;
}
static bool onTrial(){
  return testId>=0&&cars.v[testId].on&&cars.v[testId].gen==testGen;
}
static void resetUI(){
  if(scene>=0)LCVoice::stop();
  scene=-1;Bay::room=Bay::speaker=Bay::handover=-1;
  Bay::preview=false;menu=Menu{};away=false;idle=0;link=NONE;smsTab=1;
  IFone::garageRequested=false;
  testId=-1;after=-1;Raceway::reset();
}
static void tell(const char *a,const std::string &b,unsigned col=ice){
  gDash.say(a,b,col,3.8f);saves.due=.17f;
}
static void pin(vec3 p){
  gDash.pinOn=true;gDash.pin=p;saves.due=.1f;
}
static int siteByCar(){
  if(hero.veh<0||!freeStreet())return -1;
  for(int site:{3,4})if(len(flat(hero.p-Bay::door(site)))<15&&len(hero.v)<2)return site;
  return -1;
}
// Look in actual streamed lanes. Test corners, sides, and roof height,
// reject both occupied and drivable-but-unsafe spots before swapping keys.
static bool parking(const Car &c,vec3 &point,float &yaw){
  auto spec=tunedSpec(c.kind,c.tune);
  float quality=1.e7f;
  for(int j=0;j<int(gMap.lane.size());++j){
    auto &l=gMap.lane[j];
    if(l.link||l.road<0||l.p.size()<2||l.len<19||len(flat(l.p[0]-hero.p))>l.len+48)continue;
    for(float a=spec.half.x+4.f;a<l.len-spec.half.x-4.f;a+=5.5f){
      vec3 f,p=gMap.at(j,a,&f);
      float d=len(flat(p-hero.p));
      if(d<15||d>45||fabsf(p.y-hero.p.y)>3.5f||fabsf(f.y)>.16f||!Driver::loaded(p))continue;
      float score=d+(l.right>=0?11:0)-dot(norm(flat(p-hero.p)),hero.look)*3;
      if(score>=quality)continue;
      f=norm(flat(f));vec3 z={-f.z,0,f.x};
      bool ok=true;
      for(auto &u:cars.v)if(u.on&&fabsf(u.p.y-p.y)<3.f){
        auto delta=flat(u.p-p);
        if(len2(delta)<powf(spec.half.x+u.s().half.x+1.6f,2)){ok=false;break;}
      }
      if(!ok)continue;
      for(auto &n:life.folk())if(n.on&&len2(flat(n.p-p))<powf(spec.half.x+.82f,2)){ok=false;break;}
      if(!ok)continue;
      for(float s:{-1.f,0.f,1.f}){
        vec3 q=p+z*((spec.half.z+.21f)*s),dist=f*(spec.half.x+.32f);
        for(float h:{.45f,spec.cy+spec.half.y}){
          vec3 b=q+vec3{0,h,0};if(!W.clear(b-dist,b+dist))ok=false;
        }
      }
      if(!ok)continue;
      quality=score;point=p;yaw=atan2f(f.z,f.x);
    }
  }
  return quality<1.e6f;
}
static bool deliver(Car c,bool trial=false){
  if(hero.mode!=PM_FOOT||hero.veh>=0||!freeStreet()||Bay::room>=0||onTrial()){
    menu.status="Return to free roam on foot first.";return false;
  }
  vec3 p;float yaw;
  if(!parking(c,p,yaw)){menu.status="No clear bay nearby. Try another block.";return false;}
  int slot=cars.spawn(c.kind,onLand(p),yaw,VM_PARKED,rgb(c.col),true);
  if(slot<0){menu.status="Street full. No car moved.";return false;}
  store();
  auto &v=cars.v[slot];v.tune=c.tune;v.mission=true;
  if(trial){
    testId=slot;testGen=v.gen;testLeft=65;
    player.toFoot(p,yaw);player.enter(slot);mcam.init=false;
    tell("CROWN   /   TEST DRIVE","One minute on the road. Exit to return the vehicle.");
  }else{
    away=true;missions.gift={slot,v.gen};missions.giftGone=false;
    data.active=c.id;refresh(c.id);pin(p);
    tell("DELIVERY",fmt("%s    /    %.0f m",VEH[c.kind].name,len(flat(p-hero.p))));
  }
  return true;
}
static void trialStep(float dt){
  if(testId<0)return;
  if(!onTrial()){testId=-1;return;}
  auto &v=cars.v[testId];
  testLeft-=dt;
  if(hero.veh==testId&&testLeft>0&&!v.wrecked){
    gDash.hint(fmt("Crown test drive   /   %d s    [F] to return",int(ceilf(testLeft))),.22f);return;
  }
  if(hero.veh==testId)player.toFoot(Player::freeNear(v.p,.8f),v.yaw());
  cars.remove(testId);testId=-1;
  if(!hero.dead&&!hero.busted&&!LC::mission&&missions.cur<0){
    W.stream(Bay::door(2),{},true);
    player.toFoot(Bay::door(2),PI*.5f);mcam.init=false;
  }
  tell("CROWN","Demonstrator returned. No charge.");
}
static void street(float dt){
  sync();trialStep(dt);
  if(away&&!activeCar()){uncall();missions.giftGone=true;missions.gift={};}
  if(auto *p=activeCar();p&&data.active)gDash.blip(p->p,ice,BI_CAR,true,"Personal vehicle");
  for(int j=0;j<Bay::count;j++)if(Bay::access(j))
    gDash.blip(Bay::door(j),j==0?red:j==1?ice:j==2?gold:j<5?0xff925e:0xd08bff,
       j==0||j>=5?BI_JOB:j==1?BI_CAR:BI_MONEY,false,Bay::title(j));
  if(!freeStreet()||onTrial()||LC::page||IFone::phone.active()||speechBus::front()){idle=0;return;}
  idle+=dt;
  if(!data.invited&&idle>2.8f){
    data.invited=true;saves.due=.25f;
  }
  if(siteByCar()>=0)gDash.hint("[E]   /   Appraise this vehicle",.25f);
}
struct Clip {int actor,scene,start,frames;const char *line;};
static constexpr Clip script[]={
#include "underline/Script.inc"
};
static_assert(std::size(script)==108);
static const char* chapter(int n){
  const char* title[]={"Signal","Glass Teeth","Patch Cable","Closed Loop","On Credit","Line Champion","The Long Run"};
  return title[std::clamp(n,0,6)];
}
static void roll(int n){
  menu.close();
  if(Bay::room!=0)Bay::enter(0);
  Bay::handover=n>=2?n-2:-1;
  speechBus::clear();LCVoice::pause(false);LC::sms.sleep();
  lineIndex=0;while(script[lineIndex].scene<n)++lineIndex;
  scene=n;lineTime=-1.85f;skip=0;aired=false;Bay::speaker=script[lineIndex].actor;
}
static void endScene(){
  LCVoice::stop();data.seen=std::max(data.seen,scene+1);scene=-1;
  Bay::speaker=Bay::handover=-1;Bay::preview=false;Bay::delay=.26f;
  Bay::populate();saves.due=.08f;
}
static View storyView(const Input &in,float dt){
  Bay::clock+=dt;
  lineTime+=dt;
  skip=in.down[K_OLLIE]?skip+dt:0;
  if(skip>.72f){endScene();return Bay::view();}
  const Clip &c=script[lineIndex];float duration=c.frames/24000.f;
  if(lineTime>=0&&!aired){
    aired=true;Bay::speaker=c.actor;
    if(c.start+c.frames<=int(RaceVoice::pcm.size()))LCVoice::play(RaceVoice::pcm.data()+c.start,c.frames);
  }
  float u=sat(lineTime/duration);
  View v{};v.shot=15100+lineIndex;
  int i=c.actor;
  int featured=scene>1?scene-2:scene==1?0:4;
  if(lineTime<0){
    v.shot=15900+scene;v.eye={5.f+lineTime,4.2f,9};v.at={0,1,-7};v.fov=.84f;
  }else if(lineIndex%5==2||lineIndex%8==6){
    int focus=i<5?i:featured;
    v.at=Bay::carAt(focus)+vec3{0,.74f,0};
    v.eye=v.at+yawDir(.73f+.44f*u)*5.05f+vec3{0,.67f+.23f*u,0};v.fov=.69f;
  }else{
    vec3 up{0,1,0},p=Bay::who(i);
    float dir=Bay::heading(i)+((lineIndex%2)?.26f:-.31f);
    v.at=p+up*(lineIndex%3?1.46f:1.16f);
    v.eye=v.at+yawDir(dir+.09f*u)*((lineIndex%3?1.91f:3.34f)-.23f*u)+up*(.058f+.09f*u);
    v.fov=lineIndex%3?.61f:.70f;
  }
  v.focus=len(v.eye-v.at);
  if(lineTime>duration+.31f || (aired&&in.hit[K_ACT]&&lineTime>.3f)){
    LCVoice::stop();
    if(lineIndex+1==int(std::size(script))||script[lineIndex+1].scene!=scene)endScene();
    else{++lineIndex;lineTime=0;aired=false;Bay::speaker=script[lineIndex].actor;}
  }
  return v;
}
static Car loaner(int n){
  Car c{n<2?VK_CIVIC:n==2?VK_PRELUDE_R:VK_SPORT,0x33daca};
  c.tune.rims=1;c.tune.livery=1;c.tune.kit=1;c.tune.tyres=2;
  c.tune.motor=n>2?2:1;c.tune.gears=1;c.tune.accent=0x092e47;
  return c;
}
static int rating(const Car&c){
  auto s=tunedSpec(c.kind,c.tune);
  return std::clamp(int(4*s.vmax+520*s.power/s.mass+79*s.grip+26*s.brake),1,999);
}
static const char* grade(int rank){
  return rank==0?"Rookie":rank==1?"Street":rank==2?"Pro":"Legend";
}
static int bracket(const Car &c){int r=rating(c);return r<370?0:r<475?1:r<575?2:3;}
static int fee(int n,int g){return n<6||!g||n>=16?0:100*g*g;}
static int payout(int n,int g){return n<6?500+375*n:fee(n,g)+std::min(5500,350+int(Raceway::distance(n)/6)+g*490);}
static bool rare(int k){return k==VK_VANTA||k==VK_OBERON||k==VK_CIRRUS||k==VK_REQUIEM||k==VK_MANTICORE||k==VK_BASTION;}
static int shop(int kind){return std::max(350,VEH[kind].value*(Bay::room==0?30:47)/100);}
static int appraisal(Car c){return std::max(60,VEH[c.kind].value/7+(c.tune.active()?110:0));}
static void cash(int amount){hero.cash=std::clamp(hero.cash+long(amount),0L,long(CASH_LIMIT));saves.due=.1f;}
static void drop(int id){
  int i=data.find(id);if(i<0)return;
  if(id==data.active)store();
  data.fleet.erase(data.fleet.begin()+i);refresh(data.active);
}
static void result(int n,int place){
  int who=Raceway::event(n).rival;
  bool slip=n>=16;
  if(place==3){cash(fee(n,level));tell("NO CONTEST","Stake and entry returned.");return;}
  if(place==1){
    data.wins[n]++;
    int &best=data.best[4*n+level],time=std::max(1,int(Raceway::elapsed*1000));
    if(!best||time<best)best=time;
    int prize=payout(n,level);cash(prize);
    if(n<6&&data.chapter<6){
      if(n>0)data.append(signature(n-1));
      if(n==1)data.append({VK_CIVIC,0xe6e1d3});
      data.chapter=n+1;refresh(driverId);
      tell("THE UNDERLINE",std::string(n?VEH[signature(n-1).kind].name:"Board unlocked")+"   + $"+commas(prize));
      pin(Bay::door(0));
    }else if(slip){
      auto c=rival(who);bool back=c.id!=0;
      data.held[who]={};data.append(c);if(!back)++data.swap[who];refresh(driverId);
      tell(back?"RECOVERED":"SIGNED OVER",std::string(VEH[c.kind].name)+"   + $"+commas(prize));
    }else tell("THE LONG RUN",fmt("%.2f s    /    + $",Raceway::elapsed)+commas(prize));
  }else if(slip){
    int i=data.find(driverId);
    if(i>=0&&data.held[who].id==0){
      data.held[who]=data.fleet[i];drop(driverId);
      tell("KEYS TRANSFERRED",std::string("Challenge ")+racerName(who)+" again to recover it.",red);
    }else tell("REMATCH","Your original build is still held. Try again.",gold);
  }else tell("SECOND CHANCE",n<6?"Your car is safe. Open Garage to retry.":"Entry lost. Your car is safe.",gold);
}
static void racing(float dt,bool held){
  int id=Raceway::run.id;
  int p=Raceway::step(dt,held);
  if(p){
    result(id,p);
    if(p==1&&id<6&&data.chapter==id+1&&data.seen<=data.chapter)after=id+1;
  }
}
static void enter(int place){
  Bay::enter(place);
  if(place==0&&data.seen<=data.chapter)roll(data.chapter);
}
static int offered(int n){
  int count=0;for(int k=0;k<VK_N;k++)if(!rare(k)&&(Bay::room!=0||VEH[k].value<=22000)){
    if(count==n)return k;count++;
  }
  return -1;
}
static int lotSize(){int n=0;while(offered(n)>=0)n++;return n;}
static Car sample(int row){return {offered(row),0x6bb2c6};}
static bool reclaim(int n){
  return n>=16&&data.held[Raceway::event(n).rival].id!=0;
}
static Car choice(int n,int i){
  return i>=1&&i<=int(data.fleet.size())&&n!=0?data.fleet[i-1]:loaner(n);
}
static void runRace(){
  auto &s=menu;int n=s.event,g=s.diff;int who=Raceway::event(n).rival;
  Car c=choice(n,s.car),r=rival(who);
  bool stake=n>=16&&!reclaim(n);
  if(n<6&&data.chapter!=n&&data.chapter!=6){s.status="Win the current round first.";return;}
  if(n>=6&&data.chapter<6){s.status="Earn the Line Champion title first.";return;}
  if(stake&&!c.id){s.status="Select an owned car to sign a slip.";return;}
  if(((n>=1&&n<6&&data.chapter<6)||n>=16)&&!reclaim(n)&&data.count()+(n==1?2:1)>capacity){
    s.status="Make space in your garage first.";return;
  }
  if(hero.cash<fee(n,g)){s.status="Not enough cash. Rookie entry is free.";return;}
  if(!freeStreet()||hero.veh>=0||onTrial()){s.status="Finish your current job and return on foot.";return;}
  const int priorRoom=Bay::room;
  if(priorRoom>=0)Bay::leave();
  store();
  if(!Raceway::start(n,g,c.kind,c.col,c.tune,r.kind,r.col,r.tune)){
    if(priorRoom>=0)Bay::enter(priorRoom);
    s.status="Grid blocked. Try again once traffic clears.";s.ask=false;return;
  }
  level=g;driverId=c.id;cash(-fee(n,g));s.close();
}
using Part=uint8_t Tune::*;
struct Upgrade{const char *name;Part field;int limit,price;const char *option[8];};
static const Upgrade parts[]={
  {"Finish",&Tune::finish,6,120,{"Factory","Metal flake","Pearl","Satin","Clearcoat","Two-tone","Ceramic"}},
  {"Livery",&Tune::livery,7,155,{"Bare","Stripes","Voltage","Contour","Slipstream","Static","Heat pulse","Prism tape"}},
  {"Body kit",&Tune::kit,2,350,{"Factory","Street","Rally"}},
  {"Aero",&Tune::wing,2,240,{"Factory","Lip","Wing"}},
  {"Arches",&Tune::wide,1,640,{"Factory","Wide track"}},
  {"Suspension",&Tune::stance,2,360,{"Factory","Street low","Rough road"}},
  {"Rims",&Tune::rims,3,200,{"Factory","Sweep","Cell","Split"}},
  {"Tyres",&Tune::tyres,2,215,{"Factory","Dry grip","All weather"}},
  {"Power unit",&Tune::motor,2,950,{"Factory","Lightweight","High output"}},
  {"Induction",&Tune::boost,2,680,{"Factory","Progressive","Race boost"}},
  {"Transmission",&Tune::gears,2,460,{"Factory","Short ratio","Long ratio"}},
  {"Underglow",&Tune::glow,3,140,{"Off","Steady","Breathe","Chase"}},
  {"Optics",&Tune::lamps,3,185,{"Factory","Glacier","Amber","Adaptive"}},
  {"Brakes",&Tune::brakes,1,310,{"Factory","Composite"}},
  {"Intensity",&Tune::level,2,75,{"Standard","Low","Bright"}}
};
static constexpr int NP=int(std::size(parts)),STYLE=NP+6,RESET=STYLE+1;
// Paint recipes are drafts, not a second type of saved equipment. They
// leave performance parts alone and pass through the normal itemised bill.
struct Scheme{const char* name;unsigned body,accent;uint8_t coat,film,kit,wing,rim,glow,lamp;};
static constexpr Scheme styles[]={
  {"Ion storm",0x212439,0x52ecfb,6,7,1,2,3,3,1},
  {"Blood orange",0xb72d18,0xffba57,1,4,2,1,2,2,2},
  {"Porcelain",0xdad7d0,0x8e163b,6,3,1,1,1,1,3},
  {"Night orchid",0x281333,0xff66bd,2,2,2,2,3,2,3},
  {"Black mint",0x0d272a,0x8bffbb,3,6,2,1,2,3,1}
};
static void styleDraft(Menu &s,int direction){
  if(!s.lookIndex)s.priorLook=s.draft;
  int n=int(std::size(styles))+1;
  s.lookIndex=(s.lookIndex+direction+n)%n;
  s.draft=s.priorLook;
  if(!s.lookIndex)return;
  auto &r=styles[s.lookIndex-1];auto &t=s.draft.tune;
  s.draft.col=r.body;t.accent=r.accent;t.finish=r.coat;t.livery=r.film;
  t.kit=r.kit;t.wing=r.wing;t.rims=r.rim;t.glow=r.glow;t.lamps=r.lamp;
}
static int price(Car c,Car d){
  int total=(c.col!=d.col?150:0)+(c.tune.accent!=d.tune.accent?80:0);
  for(auto &p:parts)if(c.tune.*(p.field)!=d.tune.*(p.field)){
    int q=d.tune.*(p.field);if(q)total+=p.price+(q-1)*p.price/2;
  }
  return Bay::room==3||Bay::room==4?total*3/4:total;
}
static std::string partName(int j,const Car &d){
  if(j==STYLE)return "Studio collection";
  if(j==RESET)return "Restore factory parts";
  if(j>=NP)return std::string(j<NP+3?"Body  /  ":"Accent  /  ")+std::string(1,"RGB"[(j-NP)%3]);
  if(twoWheeler(d.kind)){
    if(j==2)return "Fairing";
    if(j==3)return "Tail";
    if(j==4)return "Swingarm";
    if(j==5)return "Fork tune";
    if(j==9)return "Drive boost";
  }
  if(j==9&&d.kind==VK_CIRRUS)return "Inverter";
  if((workTruck(d.kind)||coachBus(d.kind))&&j==3)return "Roof aero";
  return parts[j].name;
}
static std::string option(int j,const Car&c){
  if(j==STYLE)return menu.lookIndex?styles[menu.lookIndex-1].name:"Current";
  if(j==RESET)return "Reset";
  if(j>=NP)return std::to_string(int(((j<NP+3?c.col:inkOf(c.tune))>>(8*(2-(j-NP)%3)))&255));
  auto n=c.tune.*(parts[j].field);
  if(twoWheeler(c.kind)&&n){if(j==4)return "Reinforced";if(j==3)return n==1?"Solo seat":"Sport tail";}
  return parts[j].option[n];
}
static void change(Car &d,int j,int dx,int amount=8){
  if(j>=STYLE)return;
  if(j>=NP){
    unsigned &q=j<NP+3?d.col:d.tune.accent;
    if(j>=NP+3&&!q)q=inkOf(d.tune);
    int sh=8*(2-(j-NP)%3);
    int v=int((q>>sh)&255);
    int next=std::clamp(v+dx*amount,0,255);
    q=(q&~(255u<<sh))|unsigned(next)<<sh;
    // Zero is the legacy "unpainted" sentinel. Keep a black chip dark.
    if(!q&&j>=NP+3)q=1;
  }else{
    auto &p=parts[j];auto &v=d.tune.*(p.field);
    v=uint8_t((v+p.limit+1+dx)%(p.limit+1));
  }
}
static void bench(int i){
  menu.lookIndex=0;menu.car=i;menu.draft=data.fleet[i];menu.go(BENCH);
}
static int rotation(){
  int count=int(gTime/360.f);
  for(int n=6;n<races;++n)count+=data.wins[n];
  return count;
}
static void board(int i=-1){
  if(!data.joined){menu.go(NOTE);return;}
  if(data.seen<=data.chapter){menu.status="Visit the Pit to meet Spin.";return;}
  int stage=data.chapter<6?data.chapter:i;
  menu.diff=stage<6?(stage<=1?0:stage<=3?1:stage-2):0;
  menu.diff=std::min(3,menu.diff);menu.go(BOARD,i<0?(data.chapter<6?data.chapter:6+(rotation()*5)%16):i);
}
static int listSize(){
  switch(menu.page){
    case HUB:return 4;
    case STORE:case CUT:return std::max(1,int(data.fleet.size()));
    case DETAIL:return 5;
    case BOARD:return data.chapter<6?1:16;
    case ENTRY:return menu.event?int(data.fleet.size())+1:1;
    case BENCH:return RESET+1;
    case LOT:return lotSize();
    case MAP:return Bay::count;
    default:return 1;
  }
}
static bool garageSite(){return Bay::room==0||Bay::room==1;}
static void calling(Car c,bool trial=false){
  const int room=Bay::room;
  if(room>=0)Bay::leave();
  if(deliver(c,trial))menu.close();
  else if(room>=0)Bay::enter(room);
}
static const char *whySell(){
  if(data.fleet.empty())return "No vehicles in storage.";
  Car &c=data.fleet[menu.row];
  if(c.origin>=0&&c.origin<5&&data.chapter<6)return "Finish the ladder to sell a signature car.";
  if(data.active==c.id&&hero.veh>=0)return "Get out of the vehicle first.";
  return nullptr;
}
static void openMenu(int page,int row=0){
  sync();menu=Menu{};menu.phone=Bay::room<0;menu.go(page,row);snd.play(SX_CLICK,.32f);
}
static int boardRow(int r,int delta){
  if(data.chapter<6)return data.chapter;
  if(r<6)return r;
  return 6+(r-6+delta+16)%16;
}
static void input(const Input&in,float dt){
  Menu &s=menu;int n=int(data.fleet.size());
  s.phase+=dt;
  int dx=int(in.hit[K_RIGHT])-int(in.hit[K_LEFT]),dy=int(in.hit[K_DOWN])-int(in.hit[K_UP]);
  bool ok=in.hit[K_OK]||in.hit[K_ACT],alt=in.hit[K_OLLIE];
  bool back=in.hit[K_PAUSE]||in.hit[K_INDY];
  if(back){
    if(s.ask){s.ask=false;s.status.clear();return;}
    if(s.page==BENCH&&(Bay::room==3||Bay::room==4))s.go(CUT,s.car);
    else if(s.page==DETAIL||s.page==BENCH)s.go(STORE,s.car);
    else if(s.page==ENTRY)s.go(BOARD,s.event);
    else if(s.phone&&s.page!=HUB&&s.page!=STOLEN)s.go(HUB);
    else s.close();
    return;
  }
  if(s.page==BENCH||s.page==LOT||s.page==ENTRY||s.page==INSPECT||s.page==DETAIL||s.page==STORE){
    s.angle=wrapPi(s.angle+clampf(in.mx*.004f,-.2f,.2f)+dt*(s.page==BENCH&&in.down[K_OLLIE]?1.3f:.115f));
  }
  if(s.ask&&(dx||dy)){s.ask=false;s.status.clear();return;}
  if(dx||dy){
    if(s.page==BOARD){
      s.row=boardRow(s.row,dy);if(data.chapter>=6&&s.row>=6)s.diff=(s.diff+4+dx)%4;
    }else if(s.page==ENTRY){s.car=(s.car+listSize()+dy+dx)%listSize();}
    else{
      s.row=(s.row+dy+listSize())%listSize();
      if(s.page==BENCH&&dx){
        if(s.row==STYLE)styleDraft(s,dx);
        else{s.lookIndex=0;change(s.draft,s.row,dx,in.down[K_OLLIE]?1:8);}
      }
    }
    snd.play(SX_CLICK,.22f);s.status.clear();return;
  }
  if(s.page==CUT&&alt&&!s.ask&&n){
    bench(s.row);auto &c=s.draft;
    int a=(Bay::rotation+rotation()+Bay::room)%5;
    const unsigned paints[]={0x671f37,0x054452,0xf17426,0x21232a,0xd3cbbd};
    c.col=paints[a];c.tune.accent=colors[(a*3+Bay::room)%15];
    c.tune.finish=1+a;c.tune.livery=2+a;c.tune.glow=2+a%2;c.tune.kit=1+a%2;
    s.status="Night stock   /   25% off parts. Adjust before paying.";return;
  }
  if(s.page==LOT&&alt&&!s.ask){
    Car c=sample(s.row);
    if(!freeStreet()||onTrial()){s.status="Complete your current job first.";return;}
    calling(c,true);return;
  }
  if(!ok)return;
  snd.play(SX_CLICK,.35f);
  if(s.page==HUB){
    if(s.row==0)s.go(STORE);
    else if(s.row==1)s.go(NOTE);
    else if(s.row==2)board();
    else s.go(MAP);
  }else if(s.page==NOTE){
    if(!data.invited){s.status="Spin will contact you in free roam.";return;}
    if(!freeStreet()){s.status="Return to free roam first.";return;}
    data.joined=true;data.quietLine=data.chapter+1;pin(Bay::door(0));s.close();tell("SPIN","The Pit marked. Follow the pin on foot.");
  }else if(s.page==MAP){
    if(!Bay::access(s.row)){s.status="Join the line and beat Mole first.";return;}
    pin(Bay::door(s.row));s.close();tell("ROUTE SET",Bay::title(s.row));
  }else if(s.page==STORE){
    if(n){s.car=s.row;s.go(DETAIL);}
    else s.status="Keep a find at home or visit Crown Motor House.";
  }else if(s.page==DETAIL){
    auto &c=data.fleet[s.car];
    if(s.row==0)calling(c);
    if(s.row==1){
      if(freeStreet()&&store())s.status="Active ride returned to storage.";
      else s.status="Leave your car and finish your job first.";
    }
    if(s.row==2){
      if(garageSite())bench(s.car);
      else s.status="Visit your home garage or the Pit.";
    }
    if(s.row==3){
      int old=c.display;c.display=(old+2)%9-1;
      for(auto &d:data.fleet)if(c.display>=0&&c.id!=d.id&&d.display==c.display)d.display=old;
      saves.due=.1f;s.status=c.display<0?"In storage":fmt("Assigned to display %02d",c.display+1);
    }
    if(s.row==4){pin(Bay::door(1));s.close();}
  }else if(s.page==BENCH){
    Car &c=data.fleet[s.car];
    if(s.row==RESET&&!s.ask){s.lookIndex=0;s.draft.tune={};s.draft.col=c.col;}
    int bill=price(c,s.draft);
    if(!s.ask){s.ask=true;return;}
    s.ask=false;
    if(hero.cash<bill){s.status="Insufficient cash.";return;}
    if(data.chapter<4&&((s.draft.tune.motor==2&&c.tune.motor!=2)||(s.draft.tune.boost==2&&c.tune.boost!=2))){s.status="Beat Static for race boost and high output.";return;}
    if(c.id==data.active&&activeCar()){activeCar()->tune=s.draft.tune;activeCar()->col=rgb(s.draft.col);}
    s.lookIndex=0;c=s.draft;cash(-bill);refresh(c.id);s.status="Installed. Build saved.";snd.play(SX_DOOR,.34f);
  }else if(s.page==LOT){
    auto c=sample(s.row);int bill=shop(c.kind);
    if(!s.ask){s.ask=true;return;}
    s.ask=false;
    if(hero.cash<bill){s.status="Insufficient cash.";return;}
    if(data.count()>=120){s.status="Public bays full. Sell a car at Cut's.";return;}
    data.append(c);refresh(data.active);cash(-bill);s.status="Registered. Call this build from Garage.";
  }else if(s.page==CUT){
    if(auto error=whySell()){s.status=error;return;}
    if(!s.ask){s.ask=true;return;}
    auto c=data.fleet[s.row];drop(c.id);cash(appraisal(c));s.go(CUT);s.status="Title transferred. Cash received.";
  }else if(s.page==STOLEN){
    if(siteByCar()<0||hero.veh<0){s.close();return;}
    auto &c=cars.v[hero.veh];
    if(c.mission||c.wrecked||onTrial()||activeCar()==&c||rare(c.kind)){s.status="Protected vehicle. No offer.";return;}
    if(!s.ask){s.ask=true;return;}
    int pay=VEH[c.kind].value/18;int site=siteByCar(),id=c.id;
    player.toFoot(Bay::door(site),1.57f);cars.remove(id);cash(pay);s.close();tell("SALVAGE","Paid $"+commas(pay));
  }else if(s.page==INSPECT){
    if(data.chapter<6){
      if(s.who!=data.chapter-1){s.status="Follow the current challenge on the board.";return;}
      board();
    }else{
      int q=21;while(q>=6&&Raceway::event(q).rival!=s.who)--q;
      if(q<6&&s.who>=0&&s.who<5)q=s.who+1;
      if(q<1){s.status="See Spin for the open events.";return;}board(q);
    }
  }else if(s.page==BOARD){
    s.event=s.row;s.car=s.event&&n?n:0;
    if(s.event>1&&s.event<6&&data.chapter<6)
      for(int j=0;j<n;++j)if(data.fleet[j].origin==s.event-2)s.car=j+1;s.go(ENTRY);
  }else if(s.page==ENTRY){
    if(!s.ask){s.ask=true;return;}s.ask=false;runRace();
  }
}

static void dispatch(Link what){
  if(what==MY_CARS){openMenu(STORE);return;}
  if(!freeStreet()||onTrial()){tell("IFONE","Finish your current activity and clear any heat.",gold);return;}
  if(what!=PIT_PIN&&(hero.veh>=0||hero.mode!=PM_FOOT)){
    tell("IFONE","Start on foot. The offer is still in Dispatch.",gold);return;
  }
  auto travel=[](vec3 at){
    W.stream(at,{},true);player.toFoot(Player::freeNear(at,at.y+.7f),PI*.5f);
    mcam.init=false;mcam.yaw=cam.yaw=hero.yaw;HAL::optics.live=false;player.aiming=false;
    rapid.banner.clear();rapid.fade=.33f;
  };
  if(what==JOB_START){
    int n=LC::progress+1;
    if(n>21||LC::broker)return;
    if(n==21&&LC::markers!=63){tell("LAST CALL","Collect the six crew markers first.",gold);return;}
    LC::pinOffer();LC::announced=true;
    travel(LC::host(n));
    LC::room=(n==7||n==21)?n:0;
    if(LC::room)visitHall.enter(2);
    LC::meet();return;
  }
  if(!data.invited){tell("IFONE","Spin will contact you between jobs.",ice);return;}
  data.joined=true;data.quietLine=data.chapter+1;saves.due=.08f;
  if(what==PIT_PIN){
    pin(Bay::door(0));tell("SPIN","The Pit marked. Follow the pin on foot.");return;
  }
  if(what==PIT_VISIT||data.seen<=data.chapter){
    travel(Bay::door(0));enter(0);return;
  }
  openMenu(HUB);board();
}
#include "underline/Terminal.inc"
