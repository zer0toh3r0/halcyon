namespace LC {
static constexpr unsigned GOLD=0xffcf73;
enum Phase { IDLE,INTRO,VENUE,EXIT,TAKE,CHASE,RAID,GRAB,HAUL,SPAN,CHIP,
  ESCAPE,HOME,DEFEND,NIGHT,AIR,PLAZA,QUAY,DECK,BOOK,SIGNING,OUTRO };
static Phase phase=IDLE;
static const vec3 harp{-1035,CURB,-17},slate{1145,CURB,-661},comb{1145,CURB,108},
  belfry{1320,CURB,634},lab{77,CURB,300},pier{-634,15,970},foundry{-488,CURB,341};
struct Checkpoint{ int job=0;Phase p=IDLE;vec3 at;vec3 item;float left=-1; };
static Checkpoint checkpoint;
struct Target{int who,id;};
static std::vector<Target> targets;
static std::vector<Missions::Slot> hunters;
static int wave=0,stageIndex=0;
static float age=0,idle=0,lifeLeft=1,carHP=1,deadline=-1,notice=0,again=0,bad=0,nextWave=0;
static bool pending=false,pinned=false,primed=false,escaping=false;
static vec3 item,origin,mark;
static Driver courier;
static Lines speech;
static int cursor=0;
static float elapsed=0,skip=0,sceneTime=0;
static std::function<void()> resume;
static bool streetScene=false;
static int portrait=0;
static void stage(Phase p);
static void finish();
static void fail(const char *s);
static int venueFor(int n){
  switch(n){case 4:return 6;case 5:return 7;case 7:case 21:return 2;case 9:return 4;
    case 10:return 1;case 11:return 11;case 14:return 0;case 15:return 9;case 16:return 5;
    case 17:return 9;case 19:return 10;default:return -1;}
}
static bool canVisit(int id){return !mission||(id>=0&&id==venueFor(mission)&&(phase==VENUE||mission==17||mission==19));}
static bool harvest(){return LCHustle::harvest();}
static int secondsLeft(){return (int)ceilf(std::max(0.f,LCCrew::cooldown));}
static bool call(int member){
  return !mission&&member>=0&&member<6&&(markers&(1<<member))&&!under::run.on()&&!visitHall.active()&&!hero.dead&&!hero.busted&&LCCrew::summon(member);
}
static vec3 host(int n){
  if(n==2)return harp;
  if(n==20)return pier;
  int i=ep[n].venue;if(i<0)return lab;
  auto &d=venues[i];if(n==7||n==21)return d.foot();
  return d.foot(2.35f)+vec3{-d.nz,0,d.nx}*4.85f;
}
static float heading(vec3 d){return atan2f(d.z,d.x);}
static bool close(vec3 p,float r){return near2(p,hero.p,r,4);}
static bool ready(){
  return !under::run.on()&&!under::goingDown()&&under::job.state!=under::Job::TAKEN&&!places.busy()
    &&!hero.dead&&!hero.busted&&hero.mode!=PM_JET&&hero.heat<=0&&!gDash.search&&missions.cur<0&&!missions.talking()
    &&missions.race.gate.empty()&&!(drugs.st.raidOn&&drugs.st.raidStage);
}
static bool nearHost(){
  return !mission&&announced&&progress<21&&progress!=6&&progress!=20&&close(host(progress+1),2.85f);
}
// BETWEEN JOBS. Persist only the number of the explicitly silenced job.
static const char *offerText(int n) {
  if(n==1) return "You still drive? Ironworks, Rustline. Don't make me send a map.";
  return ep[n].open.empty() ? "Meet your contact." : ep[n].open.front().text;
}
struct StorySMS {
  static constexpr float w=156,h=138,bar=74,button=31,split=78,muteY=109,muteH=23;
  float age=0,x=0,y=0,mx=42,my=90,scale=1,lastHealth=-1;
  bool shown=false,dismissed=false,held=false,pointed=false,press=false,pinged=false;
  bool lineCard=false,preferLine=false;
  bool jobOffer() const {
    return started&&announced&&progress<21&&!broker&&!dismissed&&UL::data.quietJob!=progress+1;
  }
  bool raceOffer() const {
    auto &d=UL::data;
    return d.invited&&d.quietLine!=d.chapter+1;
  }
  std::string route;
  void sleep() {
    age=0; shown=held=pointed=press=false; scale=1;
  }
  void dismiss() { sleep(); dismissed=true; }
  void silence(){
    if(lineCard)UL::data.quietLine=UL::data.chapter+1;
    else UL::data.quietJob=progress+1;
    saves.due=.1f;
    preferLine=!lineCard;pinged=false;sleep();
  }
  bool overDismiss()const{return mx>=7&&mx<w-7&&my>=muteY&&my<muteY+muteH;}
  void reset() {
    if(!route.empty()&&gDash.task==route)gDash.task.clear();
    *this=StorySMS();
    smsOpen=false;
  }
  bool freeRoam() const {
    return (jobOffer()||raceOffer()) && !opening && !mission && !scene && ready() && !UL::onTrial()
      && (hero.mode==PM_FOOT||hero.mode==PM_BOARD||hero.riding())
      && !IFone::phone.active() && !visitHall.active() && !rapid.active && rapid.fade<=0
      && !hud.help && hud.helpA<.05f && missions.roll<0 && hero.aim<.15f
      && !speechBus::front();  // Ambient dispatch subtitles use the reserved bottom band.
  }
  bool inside() const { return mx>=0&&mx<w&&my>=0&&my<h; }
  bool start() const { return mx>=split+3&&mx<w-6&&my>=bar&&my<bar+button; }
  // With capture disabled, use the actual client pointer, including the pop-in transform.
  bool point(float u,float v,bool click) {
    if(!shown||held||press)return false;
    mx=w*.5f+(u*ink.W-x-w*.5f)/scale;
    my=h*.5f+(v*ink.H-y-h*.5f)/scale;
    pointed=inside();
    press=pointed&&click;
    return pointed;
  }
  void input(Input &in,float dt) {
    if(!freeRoam()){sleep();return;}
    // One point target. Keep the sender fixed while pointing or holding Alt.
    if(!shown||!(lineCard?raceOffer():jobOffer())){
      bool next=raceOffer()&&(!jobOffer()||preferLine);
      if(lineCard!=next){lineCard=next;sleep();pinged=false;}
    }
    const float hp=hero.hp+hero.armor;
    bool hurt=lastHealth>=0&&hp+.0001f<lastHealth;
    lastHealth=hp;
    bool click=press;press=false;
    const bool mouse=shown&&(in.down[K_SMS]||in.hit[K_SMS]||click);
    if(mouse){
      if(!pointed&&!held){mx=42;my=90;}
      held=!pointed;
      if(held){
        mx=clampf(mx+in.mx*gReach*ink.px/scale,-12.f,w+12);
        my=clampf(my+in.my*gReach*ink.px/scale,-12.f,h+12);
      }
      // Never dispatch either mouse button to a gun, the look camera or a phone just opened.
      in.mx=in.my=0;
      for(Key k:{K_FIRE,K_AIM,K_KICK,K_HEEL}){
        in.down[k]=in.hit[k]=in.rel[k]=false;
      }
    }else held=false;
    // The D-pad Down edge is routed to Help in street mode. Consume only
    // this visible card's shortcut and leave Tab and board tricks alone.
    const Key quietKey=Gamepad::connected?K_HELP:K_SHOVE;
    if(shown&&(in.hit[quietKey]||(click&&overDismiss()))){
      in.hit[quietKey]=in.down[quietKey]=in.rel[quietKey]=false;
      silence();return;
    }
    if(hurt||in.hit[K_PHONE]||in.hit[K_PAUSE]||in.hit[K_METHOD]||in.hit[K_HELP]||
       in.down[K_AIM]||in.hit[K_FIRE]||in.down[K_FIRE]||in.hit[K_KICK]||in.hit[K_HEEL]){
      sleep();return;
    }
    if(click&&shown&&inside()){
      bool take=start();
      if(take){
        if(!lineCard)pinOffer();
        else UL::link=UL::data.joined&&UL::data.seen>UL::data.chapter?UL::GRID_OPEN:UL::PIT_PIN;
      }else{
        UL::smsTab=lineCard?3:1;
        smsOpen=true;in.hit[K_PHONE]=true;
      }
      preferLine=!lineCard;pinged=false;sleep();
      return;
    }
    age+=dt;
    // Do not lose the prompt to a clock tick while a player is pointing at it.
    if(mouse||pointed)age=std::min(age,11.65f);
    if(age>=12.f&&shown){shown=false;preferLine=!lineCard;}
    if(age>=29.f){age=2;pinged=false;}
  }
  void draw(GLuint fb,int pw,int ph,const Snap &s,const View &v,float dt) {
    if(!freeRoam()){sleep();return;}
    if(!(lineCard?raceOffer():jobOffer())||age<2||age>=12||pw<1||ph<1)return;
    ink.begin(fb,pw,ph);
    float ax=ink.W*.5f,ay=ink.H*.495f;
    if(!v.streetEyes){
      float a,b;
      if(hud.project(s.pos+vec3{0,hero.riding()?.9f:1.42f,0},a,b)){
        ax=clampf(a,.46f*ink.W,.67f*ink.W);
        ay=clampf(b,.455f*ink.H,.625f*ink.H);
      }
    }
    // Reserve the entire top HUD band and both bottom dials. Ease out torso motion,
    // but keep the input surface absolutely still when it is being pointed at.
    const float tx=clampf(ax+39,.535f*ink.W,ink.W-w-24);
    const float ty=clampf(ay-h*.5f-(hero.riding()?100.f:79.f),.24f*ink.H,.405f*ink.H);
    if(!shown){x=tx;y=ty;}
    else if(!held&&!pointed){x=damp(x,tx,8,dt);y=damp(y,ty,8,dt);}
    x=clampf(x,24,ink.W-w-24);y=clampf(y,146,ink.H-h-212);
    shown=true;
    if(!pinged){snd.play(SX_PAGER,.34f);pinged=true;}
    float t=age-2.f,pop=sat(t/.15f);
    scale=1-.14f*(1-pop)*(1-pop);
    const bool active=(held||pointed)&&inside();
    const bool go=active&&start(),mute=active&&overDismiss(),open=active&&!go&&!mute;
    const unsigned cyan=lineCard?0x61ffcb:0x60f7ff,white=0xf5fbff,night=0x061124;
    auto C=[](unsigned c,float a=1.f){return Ink::C(c,a);};
    {
      Ink::Dim fade(ink,sat((12-age)/.48f)*(.6f+.4f*pop));
      Ink::Turn grow(ink,x+w*.5f,y+h*.5f,0,scale);
      ink.shade(x-2,y+2,w+4,h+4,7,9,C(0x000715,.68f));
      ink.shade(x,y,w,h,4,5,C(cyan,active?.21f:.10f));
      ink.poly({{x+3,y+h-9},{x+21,y+h-1},{x-13,y+h+12}},C(night,.92f));
      ink.line({x+.5f,y+h-7},{x-13,y+h+12},1.2f,C(cyan,.88f));
      ink.line({x-13,y+h+12},{x+18,y+h-.5f},1.f,C(cyan,.62f));
      ink.disc(x-13,y+h+12,1.6f,C(cyan));
      ink.box(x,y,w,h,5,C(0x0b243b,.91f),C(0x040a18,.92f),1,C(cyan,active?1.f:.74f));
      ink.box(x+1.5f,y+1.5f,w-3,19,3,C(cyan,.09f));
      ink.box(x+7,y,25,1.8f,.8f,C(cyan));
      ink.box(x+w-16,y+h-2,11,2,1,C(GOLD));
      ink.box(x+w-2,y+h-13,2,9,1,C(GOLD));
      ink.box(x+8,y+6,13,9,2,C(cyan));
      ink.poly({{x+10,y+13},{x+15,y+13},{x+10,y+18}},C(cyan));
      for(int k=0;k<3;++k)ink.disc(x+11.5f+3*k,y+10.5f,.85f,C(night));
      ink.text(FN_CAPS,10.5f,x+26,y+11,C(cyan),lineCard?"THE UNDERLINE":"LAST CALL");
      ink.text(FN_CAPS,9,x+w-9,y+11,C(0xaccadb),"IFONE",1);
      ink.box(x+8,y+25,2,12,1,C(GOLD));
      ink.fit(FN_CAPS,13,x+14,y+31,C(GOLD),lineCard?std::string("SPIN  /  ")+UL::chapter(UL::data.chapter):ep[progress+1].giver,w-22);
      // The HUD font atlas is ASCII-only, so use three dots for the ellipsis.
      auto text=ink.wrap(FN_BODY,12.5f,lineCard?UL::textMessage(UL::data.chapter):offerText(progress+1),w-18);
      if(text.size()>2){
        auto &l=text[1];
        while(!l.empty()&&ink.width(FN_BODY,12.5f,l+"...")>w-18)l.pop_back();
        while(!l.empty()&&l.back()==' ')l.pop_back();
        l+="...";
      }
      for(int i=0;i<2&&i<int(text.size());++i)
        ink.fit(FN_BODY,12.5f,x+9,y+48+14*i,C(white),text[i],w-18);
      ink.box(x+7,y+bar,68,button,3,C(cyan,open?.30f:.04f),C(cyan,open?.17f:.02f),
              open?1.6f:1,C(open?white:cyan));
      if(Gamepad::connected)ink.key(x+12,y+bar+button*.5f,"@UP",10);
      ink.text(FN_CAPS,12,x+(Gamepad::connected?50:41),y+bar+button*.5f,C(open?white:cyan),"OPEN",0);
      ink.box(x+81,y+bar,68,button,3,C(go?0xfff9d5:0xffe6a4),C(go?0xffe3a8:GOLD),go?1.f:0,C(white));
      if(Gamepad::connected)ink.key(x+85,y+bar+button*.5f,"@RIGHT",10);
      ink.text(FN_CAPS,12,x+(Gamepad::connected?124:115),y+bar+button*.5f,C(night),lineCard&&UL::data.joined&&UL::data.seen>UL::data.chapter?"RACE":"ACCEPT",0);
      ink.box(x+7,y+muteY,w-14,muteH,3,C(mute?0x344c61:0x122334),C(mute?0x263e52:0x0d1b2d),1,C(mute?white:0x526a80));
      const float mid=y+muteY+muteH*.5f;
      ink.key(x+34,mid,Gamepad::connected?"@DOWN":"L",10);
      ink.text(FN_CAPS,12,x+92,mid,C(mute?white:0xc2d6e8),"DISMISS",0);
      if(!held&&!pointed){
        ink.box(x+w-116,y+h+3,116,15,3,C(night,.89f));
        ink.fit(FN_CAPS,9.5f,x+w-58,y+h+10.5f,C(white),Gamepad::connected?"D-PAD   /   UP OR RIGHT":"HOLD LEFT ALT  +  CLICK",106,0);
      }
      if(pop<1){
        for(int i=0;i<3;++i){
          float glitch=(i==1?-8:5)*(1-pop);
          ink.box(x+glitch,y+9+i*31+26*pop,w,1.6f,0,C(i==1?GOLD:cyan,.55f*(1-pop)));
        }
      }
      if(held){
        const float u=x+mx,b=y+my;
        ink.poly({{u-2,b-2},{u+12,b+10},{u-1,b+15}},C(night));
        ink.line({u+4,b+8},{u+8,b+16},5,C(night));
        ink.poly({{u,b+1},{u+9,b+9},{u,b+12}},C(active?white:cyan));
        ink.line({u+4,b+8},{u+8,b+16},2,C(active?white:cyan));
      }
    }
    ink.flush();
  }
};
static StorySMS sms;


static void phoneRead(){
  sms.sleep();
}
static void pinOffer(){
  if(!mission&&progress<21){
    sms.dismiss();
    if(UL::data.quietJob==progress+1){UL::data.quietJob=0;saves.due=.1f;}
    const int n=progress+1;
    gDash.pin=host(n);pinned=gDash.pinOn=true;
    if(!progress&&!announced)idle=20.f;else if(ready())announced=true;
    sms.route=fmt("Meet %s    /    %s",ep[n].giver,ep[n].where);
    if(ready()&&gDash.task.empty())gDash.task=sms.route;
    if(!IFone::phone.active())gDash.say(ep[n].name,sms.route,GOLD,2.7f);
  }
}
static void say(Line q){speechBus::line(q);}
static void bark(int i){
  speechBus::once(mission,i);
}
static void play(Lines l,std::function<void()> next,bool street=false){
  speechBus::clear();
  speech=std::move(l);cursor=0;elapsed=skip=sceneTime=0;scene=true;streetScene=street;resume=std::move(next);
  portrait=mission?mission:std::max(1,progress);
  if(speech.empty()){scene=false;auto f=std::move(resume);f();}else speechBus::scene(speech.front());
}
static void readScene(Input &in,float dt){
  if(visitHall.active())visitHall.time+=dt;
  sceneTime+=dt;elapsed+=dt;skip=in.down[K_OLLIE]?skip+dt:0;
  bool advance=(in.hit[K_ACT]||in.hit[K_OK]||in.hit[K_FIRE])&&elapsed>.10f;
  if(speechBus::over(elapsed,speechBus::sceneDuration)||advance||skip>.7f||in.hit[K_PAUSE]){
    speechBus::hush();
    if(skip>.7f||in.hit[K_PAUSE]||++cursor>=(int)speech.size()){
      scene=false;auto f=std::move(resume);speech.clear();if(f)f();
    }else {elapsed=0;speechBus::scene(speech[cursor]);}
  }
}
static void pin(vec3 p,const std::string &text,float radius=1.6f){
  mark=p;objective=gDash.task=text;
  gDash.goal=p;gDash.goalOn=true;
  if(mission==1&&phase==TAKE)
    gDash.blips.insert(gDash.blips.begin(),{p,GOLD,BI_GOAL,true,"Vandal V8  /  Foundry"});
  else gDash.blip(p,GOLD,BI_GOAL,true);
  if(len2(flat(hero.p-p))<(mission==1&&phase==TAKE?260*260:160*160))beacons.add(p,radius,GOLD);
}
static void meter(const char *what,float hp){gDash.meterName=what;gDash.meter=sat(hp);}
static int foes(){
  int count=0;for(auto q:targets)if(police.alive(q.who)&&police.a[q.who-NPC_N].id==q.id)++count;
  return count;
}
static void disperse(){
  for(auto q:targets)if(police.alive(q.who)&&police.a[q.who-NPC_N].id==q.id){
    Actor &a=police.a[q.who-NPC_N];a.hostile=false;a.job=Actor::FLEE;a.unit=-1;
  }
  targets.clear();
  for(auto q:hunters)for(auto &u:police.u)if(u.on&&u.car==q.i&&u.gen==q.gen){
    u.task=Squad::LEAVE;u.foe=-1;u.weapon=WP_FISTS;u.t=0;u.pilot.reset();
    for(auto &a:police.a)if(a.on&&a.unit==int(&u-police.u)&&a.role==AR_THUG){a.job=Actor::FLEE;a.unit=-1;a.hostile=false;}
  }
  hunters.clear();
}
static void spawnFoes(vec3 at,int count,int gang=-1,float radius=10){
  Rng r(7061+wave*183+mission*310);
  int slots=0;for(auto &a:police.a)slots+=!a.on;
  for(int j=0;j<LAW_N&&slots<count;j++){
    auto &a=police.a[j];if(!a.on||a.gang>=0||a.unit>=0)continue;
    if((a.out||a.job==Actor::FLEE)&&len(a.p-hero.p)>24){police.drop(j);++slots;}
  }
  for(int i=0;i<count;i++){
    float a=TAU*(i+.33f)/count+wave*.42f;
    vec3 p=at;bool valid=false;
    for(int j=0;j<14;j++){
      vec3 trial=at+yawDir(a+j*2.39f)*radius*(1.f-.04f*j);
      trial.y=W.ground(trial.x,trial.z,at.y+1.f).y;
      if(fabsf(trial.y-at.y)>1.65f||!Player::roomAt(trial)||len2(trial-hero.p)<22)continue;
      if(!W.clear(at+vec3{0,1.3f,0},trial+vec3{0,1.3f,0}))continue;
      p=trial;valid=true;break;
    }
    if(!valid){p=Player::freeNear(at+yawDir(a)*radius*.6f,at.y+.8f);if(fabsf(p.y-at.y)>2||!Player::roomAt(p))continue;}
    auto look=gang<0?castLook(C_HOUR,0xb00+mission*73+wave*12+i):gangLook(gang,0,r);
    int w=police.thug(p,heading(hero.p-p),mission>=12&&i==0?WP_SMG:WP_PISTOL,look,true,gang<0?.69f:.58f);
    if(w>=NPC_N){
      auto &b=police.a[w-NPC_N];b.fire=1.75f+i*.41f;b.react=.8f;
      targets.push_back({w,b.id});
    }
  }
}
static vec3 road(vec3 hint,float &yaw,vec3 aim={}){
  float t=0;int l=gMap.nearest(hint,&t,aim,false,160);
  if(l<0)return hint;
  vec3 d,p=gMap.at(l,t,&d);yaw=heading(d);p.y+=.36f;return p;
}
static void pursue(int gang=-1){
  float a=0;vec3 p;
  if(!police.spot(33,81,-1,p,a))p=road(hero.p-yawDir(hero.yaw)*43,a);
  if(len(p-hero.p)<12)return;
  int kind=gang<0?VK_SEDAN:GANG_VEH[gang][0];
  int i=police.gang(kind,p,a,kind==VK_CHOPPER?1:2,WP_PISTOL);
  if(i>=0){
    auto &c=cars.v[i];c.col=rgb(gang<0?0x10121e:GANG_VEH_COL[gang][0]);hunters.push_back({i,c.gen});
  }
}
static Vehicle* get(int k=0){return missions.veh(k);}
static bool owned(Vehicle &c){
  if(!mission)return false;
  for(auto q:hunters)if(q.i==c.id&&q.gen==c.gen)return true;
  return false;
}
static Vehicle* park(int k,int kind,vec3 hint,unsigned paint,vec3 aim={}){
  if(get(k))return get(k);
  float a=0;auto p=road(hint,a,aim);
  if(mission==19&&!k)p={-493.35f,.2f,622},a=PI*.5f;
  if(mission==2&&!k)p={-1030,.28f,4.7f},a=0;
  return missions.need(k,kind,p,a,rgb(paint),mission==1&&!k?165.f:140.f);
}
static void releaseRides(){
  for(int i=0;i<12;i++){
    if(auto c=get(i)){
      c->mission=false;
      if(c->driver==DR_RACER){c->driver=DR_NONE;c->in=VehCtl();c->in.brk=1;}
    }
    missions.car[i]={};
  }
  missions.race=Race();missions.own=false;missions.pull=-1;
}
static void clearJob(){
  if(openedNight&&mission==1){saves.held.lcFurnace=false;saves.due=.1f;}
  sms.reset();
  speechBus::reset();
  if(mission){
    if(LCLine::ride==2||LCLine::flight==2)LCLine::abort();
    LCLine::reset();disperse();releaseRides();police.cap=5;gDash.clearJob();
  }
  mission=room=sockets=0;phase=IDLE;deadline=-1;scene=roomDone=pending=false;
  speech.clear();resume={};objective.clear();roomEpoch++;gDash.tipT=0;
}
static void restore(int done,bool begun){
  clearJob();LCCrew::reset();openedNight=false;
  progress=std::max(0,std::min(21,done));started=begun||progress;markers=earned(progress);lens=progress>=5;
  announced=started;broker=progress==21;idle=again=notice=0;page=0;pinned=false;checkpoint={};
}
static void abandon(){
  if(visitHall.active())visitHall.leave();
  clearJob();again=0;checkpoint={};gDash.say("LAST CALL","Job left. Your contact will wait.",GOLD,2.4f);
}
static void fail(const char *s){
  if(!mission)return;
  if(visitHall.active())visitHall.leave();
  clearJob();again=45;gDash.say("LAST CALL",s,0xff7965,3);
  missions.restT=3;
}
static void clockTick(float dt){
  if(deadline<0||!mission||scene)return;
  deadline=std::max(0.f,deadline-dt);LCLine::clockLeft=deadline;
  gEnv.hour=4.f+(1-deadline/900.f)*.9833f;
  if(!deadline)fail("THE BOOK CLOSED.");
}
static void complete(){
  int n=mission;if(!n||progress+1!=n)return;
  int old=markers;progress=n;markers=earned(progress);broker=progress==21;
  if(n==15)LCHustle::reward();
  if(n==16)LCHustle::serve();
  places.pay(ep[n].pay);clearJob();checkpoint={};again=0;notice=0;
  gDash.big.clear();gDash.bigT=0;
  std::string extra=old==markers?"":std::string("    /    ")+GANG_NAME[ep[n].crew]+" MARKER";
  gDash.say(broker?"BROKER OF THE NIGHT":ep[n].name,"$"+commas(ep[n].pay)+extra,GOLD,4.5f);
  missions.restT=3;idle=0;announced=false;saves.due=.1f;
  if(broker){gEnv.hour=20;for(auto l:mina)say(l);for(auto l:rent)say(l);}
}
static void finish(){
  if(phase==OUTRO)return;
  phase=OUTRO;disperse();
  Lines l;if(mission==9)l=memory1;if(mission==10)l=memory2;if(mission==13)l=tape;
  auto &e=ep[mission];l.insert(l.end(),e.close.begin(),e.close.end());
  if(mission==2||mission==7||mission==8||mission==17)l.insert(l.begin(),e.barks[2]);
  if(mission==3)l.push_back(e.barks[2]);
  if(mission==21)l={{"#THE BOOK CLOSES.","The clock turns over.\n4:59. Then 8:00.\nThe sun doesn't come up."},
    {"#HALCYON  /  LAST CALL","The crews keep their corners.\nThe Exchange opens on time.\nThe name on the door is yours."}};
  play(l,complete,mission!=21&&close(host(mission),20));
}
static vec3 atCar(){
  switch(mission){case 1:return foundry;case 2:return harp;case 3:return slate;case 4:return venues[6].foot();
  case 8:return venues[0].foot();case 18:return venues[8].foot();case 19:return venues[10].foot();default:return origin;}
}
static void stage(Phase p){
  phase=p;age=bad=0;primed=escaping=false;wave=stageIndex=0;nextWave=0;
  origin=hero.p;lifeLeft=1;carHP=get()?get()->health:1;
  if(p==VENUE){room=mission;roomDone=false;roomEpoch++;}
  else room=0;
  if(p==NIGHT)LCLine::ride=1;
  if(p==VENUE&&mission==21)sockets=0;
  if(p==AIR)LCLine::flight=1;
  if(p==ESCAPE&&mission==7)bark(0);
  if(p==ESCAPE&&mission==14)bark(0);
  if(p==SPAN){
    missions.raceStart({{-1030,.4f,5},{-495,.4f,5},{186,.4f,5},{324,.4f,5},{324,.4f,-104},{186,.4f,-104},{186,.4f,-5},{-495,.4f,-5},{-1040,.4f,-5}},2,19);
    for(int k=1;k<=2;k++)if(park(k,VK_SPORT,{-1030.f-10*k,.3f,4.7f},k==1?0x285eff:0x1838a2,{1,0,0}))missions.raceFoe(k,27.f-k*1.7f);
  }
  if(p==GRAB||p==BOOK||p==SIGNING||p==HAUL||p==HOME||p==NIGHT||p==AIR)disperse();
  if(p!=SPAN&&p!=CHIP&&p!=CHASE&&p!=EXIT&&p!=SIGNING)
    checkpoint={mission,p,p==NIGHT?LCLine::gatePoint(mission):hero.p,item,deadline};
  if(p==DECK)checkpoint.at={-625,15,951};
  if(p==QUAY)checkpoint.at=hero.p;
}
static void first(){
  switch(mission){
   case 1:case 2:case 8:case 18:stage(TAKE);break;
   case 3:stage(CHASE);break;
   case 6:case 19:stage(RAID);break;
   case 12:case 17:stage(DEFEND);break;
   case 13:stage(NIGHT);break;
   case 20:stage(AIR);break;
   default:stage(VENUE);
  }
  if(mission==3)checkpoint={3,CHASE,hero.p,{},-1};
}
static void meet(){
  if(mission||progress>=21||!ready()||!announced)return;
  int n=progress+1;if(n==21&&markers!=63)return;
  if(pinned&&len(gDash.pin-host(n))<6)gDash.pinOn=false;
  pinned=false;started=true;again=0;checkpoint={};
  if(!saves.off&&saves.on){saves.ours=true;saves.put(false);}
  LCLine::mission=mission=n;phase=INTRO;hero.heat=0;police.cap=0;
  if(n>=5)lens=true;
  if(n==16)LCHustle::supply();
  if(n==21)gEnv.hour=4;
  gDash.clearJob();gDash.tipT=0;gDash.line.clear();gDash.lineT=0;
  Lines l;
  if(n==1&&openedNight){resumeFurnace();return;}
  if(n==1)l=firstCards;
  if(n==8)l={{"#ACT TWO   /   THE MEMORY TRADE","The clubs are selling memories.\nThe House is buying the best ones.\nThe last morning is for sale.\nThe Night Loop is running again."}};
  if(n==15)l={{"#ACT THREE   /   HARVEST","The House has foreclosed on the night.\nThe only thing not in the Book is what grows in Eden.\nAt 4:59, the Book closes.\nThe last call is coming."}};
  if(n==21)l={{"#LAST CALL","4:00 AM.\nThe Book closes in fifty-nine minutes.\nThe Broker is waiting.\nThe Book is open."}};
  if(n==7||n==21)l.insert(l.end(),ep[n].open.begin(),ep[n].open.end());
  const auto &brief=n==7?margin:n==21?meet21:ep[n].open;
  int heard=speechBus::invitation==n&&n!=7&&n!=21?std::min(speechBus::heard,int(brief.size())):0;
  l.insert(l.end(),brief.begin()+heard,brief.end());
  speechBus::reset();
  play(l,first,n%7!=0&&n!=14);
}
static void restart(){
  if(!checkpoint.job||checkpoint.job!=progress+1||!ready())return;
  speechBus::reset();
  auto c=checkpoint;
  if(hero.mode==PM_ENTER)player.stopEnter();
  if(hero.veh>=0){auto &v=cars.v[hero.veh];v.driver=DR_NONE;v.in=VehCtl();v.in.hand=true;}
  W.stream(c.at,{},true);player.toFoot(Player::freeNear(c.at,c.at.y+1),hero.yaw);
  hero.hp=1;hero.stamina=1;mcam.init=false;
  if(c.job==16)LCHustle::supply();
  LCLine::mission=mission=c.job;police.cap=0;item=c.item;again=0;deadline=c.left;
  if(deadline>=0)deadline=std::max(360.f,deadline);
  stage(c.p);
  if(mission==1&&openedNight)saves.held.lcFurnace=true;
  if(((c.p==HAUL||c.p==GRAB||c.p==RAID)&&mission<=4) || (c.p==HAUL&&(mission==18||mission==19))){
    float yaw=0;vec3 q=road(hero.p,yaw);if(mission==19)q={-493.35f,.25f,622},yaw=PI*.5f;
    Vehicle* v=missions.need(0,mission==3||mission==19?VK_TRUCK:VK_MUSCLE,q,yaw,rgb(0xb70b35));
    if(v){if(mission==19)LCLine::hauler(v->id);
      if(c.p==HAUL)player.enter(v->id);else player.toFoot(Player::freeNear(q+v->right()*2.2f,q.y+1),yaw);}
    else if(c.p==HAUL||mission==1||mission==3) first();
  }
  gDash.say("CHECKPOINT",ep[mission].name,GOLD,1.8f);
}


static void inside(float dt){
  if(scene)return;
  clockTick(dt);
  if(!mission||phase!=VENUE||!roomDone)return;
  phase=EXIT;objective="Exit to the street";
  if(mission==21)play(betray,[]{deadline=900;gEnv.hour=4;});
}
static void leaveVenue(){
  room=0;roomDone=false;
  if(mission==4)stage(TAKE);
  else if(mission==21)stage(PLAZA);
  else stage(ESCAPE);
}
static void offer(float dt){
  const int n=progress+1;
  if(!sms.route.empty()){
    if(!pinned||!gDash.pinOn||progress>=21||len(gDash.pin-host(n))>=6){
      if(gDash.task==sms.route)gDash.task.clear();
      sms.route.clear();pinned=false;
    }else if(!ready()){
      if(gDash.task==sms.route)gDash.task.clear();
    }else if(gDash.task.empty())gDash.task=sms.route;
  }
  if(broker||progress>=21||!ready()){if(!mission)room=0;return;}
  if(IFone::phone.active())return;
  idle+=dt;
  if(!announced&&idle>=(!started&&n==1?20.f:2.f)){
    announced=true;
    if(!started&&n==1){
      snd.play(SX_PAGER,.34f);
      speechBus::add("SLEDGE",offerText(n));
    }
  }
  if(!announced)return;
  room=n==7||n==21?n:0;
  auto p=host(n);
  gDash.blips.insert(gDash.blips.begin(),{p,GOLD,BI_LAST,true,ep[n].name});
  beacons.add(p,1.1f,GOLD);
  if(nearHost())gDash.hint(fmt("[E]   %s   /   %s",ep[n].giver,ep[n].name),.2f);
  if(again>0){again-=dt;gDash.hint("[T]   Retry Last Call from checkpoint",.18f);}
}
static void pickUp(){
  if(phase==BOOK){
    stage(SIGNING);play(sign,[]{},true);
  }else if(phase==SIGNING){
    deadline=LCLine::clockLeft=-1;
    Lines end={{"#DEX   /   THE HOUSE","Six debts struck through.\nSix crews keep their corners.\nOne signature."}};
    end.insert(end.end(),calls.begin(),calls.end());end.insert(end.end(),lap.begin(),lap.end());
    play(end,[]{stage(AIR);});
  }else if(phase==GRAB){
    if(mission==1)stage(HAUL);else {stage(ESCAPE);pursue();}
  }
}
static bool interact(Input &in){
  if(hero.dead||hero.busted||under::run.on()||IFone::phone.active())return false;
  if(in.hit[K_T]&&again>0&&!mission&&ready()){restart();return true;}
  if(!in.hit[K_ACT]||hero.mode!=PM_FOOT)return false;
  if(nearHost()&&ready()){meet();return true;}
  if((phase==GRAB||phase==BOOK||phase==SIGNING)&&close(item,3.15f)){pickUp();return true;}
  return false;
}
static bool failedRide(){
  auto c=get();
  if(!c||c->wrecked||c->health<=.01f||c->p.y<waterY(c->p.x,c->p.z)-.8f){
    fail("Vehicle destroyed.");return true;
  }
  if(len(c->p-hero.p)>350){fail("You left the vehicle behind.");return true;}
  return false;
}
static bool atObjective(vec3 p,float distance){
  if(!close(p,distance))return false;
  return hero.mode==PM_FOOT||hero.riding()||hero.mode==PM_BOARD;
}
static void haul(float dt){
  if(failedRide())return;
  Vehicle *v=get();
  bool cargo=mission==1||mission==3||mission==19;
  if(cargo){
    float loss=std::max(0.f,carHP-v->health);
    lifeLeft-=loss*1.35f;
    Missions::tough(v,.51f,carHP);
    if(lifeLeft<=0){fail("The cargo is gone.");return;}
    meter(mission==1?"VOLT":mission==19?"ENGINE":"OPTICS",lifeLeft);
  }
  if(!primed){
    primed=true;
    if(mission==3)pursue(1);
    else if(mission==19)pursue();
    else if(mission!=1)pursue(0);
    if(mission==1)bark(2);
    if(mission==18)bark(0);
  }
  if(!missions.aboard(0)){
    pin(v->p,"[F]  Get back in the vehicle");missions.pull=v->id;return;
  }
  if(mission==18&&age>12)bark(2);
  if(mission==19){
    pin(LCLine::ramp(),"Drive the flatbed onto the Quay 87 ramp",4);
    if(LCLine::delivered())finish();
    return;
  }
  int id=mission==1?6:mission==3?8:mission==4?7:10;
  vec3 p=venues[id].foot();
  pin(p,mission==1?"Return the Vandal and Volt to Ironworks":mission==3?"Take the truck to Redline Garage":mission==4?"Deliver the Vandal to Prism":"Bring the Vandal to Wrench",3.1f);
  if(close(p,23))finish();
}
static void takeRide(){
  int n=mission,kind=n==8?VK_SPORTBIKE:n==19||n==3?VK_TRUCK:VK_MUSCLE;
  const char *label=n==1?"Take the Vandal V8 at the foundry":n==8?"Take the Katana XR":n==19?"Take the engine flatbed":n==3?"Take the optics truck":"Take the Vandal V8";
  vec3 p=atCar();
  if(!get()&&missions.car[0].i>=0){fail("The vehicle is gone.");return;}
  Vehicle *c=park(0,kind,p,n==8?0x1af0ea:n==19?0xd46429:0xb40e39);
  if(n==1&&!c){
    float yaw=0;pin(road(p,yaw),"Find the Vandal V8 at the foundry");return;
  }
  if(!c){pin(p,label);return;}
  if(failedRide())return;
  missions.pull=c->id;
  pin(c->p,std::string("[F]  ")+label);
  if(n==19)LCLine::hauler(c->id);
  if(!missions.aboard(0))return;
  if(n==4)bark(2);
  else if(n==18)bark(1);
  else if(n==19)bark(2);
  else if(n!=3)bark(0);
  stage(n==1?CHASE:n==2?SPAN:n==8?CHIP:HAUL);
}
static void resumeFurnace(){
  speechBus::reset();
  started=announced=openedNight=true;
  again=idle=notice=0;checkpoint={};pinned=false;
  gDash.pinOn=false;gDash.clearJob();gDash.tipT=gDash.lineT=0;
  gDash.line.clear();gDash.blips.clear();gDash.search=false;
  police.clear();hero.heat=0;police.cap=0;
  LCLine::mission=mission=portrait=1;
  saves.held.lcFurnace=saves.held.lcOpened=saves.held.lcStarted=true;
  first();
  takeRide();
}
static void finishOpening(){
  scene=streetScene=false;speech.clear();resume={};cursor=0;
  elapsed=skip=sceneTime=0;
  const vec3 at=host(1)+vec3{1.76f,0,.37f};
  W.stream(at,yawDir(heading(foundry-at))*13.f,true);
  if(hero.mode==PM_ENTER)player.stopEnter();
  if(hero.veh>=0){
    auto &v=cars.v[hero.veh];v.driver=DR_NONE;v.in=VehCtl();v.in.hand=true;
  }
  hero.dead=hero.busted=false;hero.hp=hero.stamina=1;
  player.toFoot(Player::freeNear(onLand(at),at.y+.8f),heading(foundry-at));
  player.nearVeh=player.target=-1;player.ground=player.board=true;
  player.sinceMode=1;player.shake=player.fadeT=0;
  mcam.yaw=cam.yaw=hero.yaw;mcam.init=false;mcam.pitch=.11f;
  gDash.big.clear();gDash.bigT=0;gEnv.hour=front.startHour=21.3f;
  resumeFurnace();
  saves.saveOpening();
}
static void chase(float dt){
  bool truck=mission==3;
  if(!truck&&failedRide())return;
  int k=truck?0:1;
  vec3 dest=truck?vec3{324,.3f,-214}:venues[7].foot();
  vec3 hint=truck?slate:get()->p+get()->fwd()*19;
  if(!get(k)&&missions.car[k].i>=0){fail("Cargo vehicle lost.");return;}
  auto c=park(k,truck?VK_TRUCK:VK_SPORT,hint,0x263e85);
  if(!c){pin(hint,truck?"Intercept the convoy at The Slate":"Catch the Vector GT");return;}
  if(!primed){
    primed=true;courier=Driver();age=0;
    c->driver=DR_RACER;c->mode=VM_SIM;c->engine=true;
    if(truck){pursue(1);bark(0);}else bark(1);
  }
  if(truck&&(age>6.f||c->health<.98f))bark(1);
  if(c->health<.04f||c->wrecked){fail("You destroyed the shipment.");return;}
  float d=len(flat(hero.p-c->p));
  pin(c->p,truck?"Disable the truck. Keep the cargo intact":"Ram the blue Vector GT to stop the courier");
  meter("ENGINE",sat((c->health-.76f)/.24f));
  if(!truck&&!missions.aboard(0)){missions.pull=get()->id;pin(get()->p,"[F]  Catch them in the Vandal");}
  if((d>370&&age>10)||age>300){fail("The shipment got away.");return;}
  if(c->health<.76f||close(dest,39)&&d<50||age>14&&d<14&&len(c->v)<1.9f||missions.aboard(k)){
    c->driver=missions.aboard(k)?DR_PLAYER:DR_NONE;c->in=VehCtl();c->in.hand=true;c->v=c->v*.18f;
    item=Player::freeNear(c->p+c->right()*2.2f,c->p.y+.8f);
    stage(RAID);
  }else courier.drive(*c,dest,{},truck?11.2f:16.5f,true,dt);
}
static void raid(){
  if((mission==1||mission==3)&&failedRide())return;
  if(mission==6||mission==19)bark(0);
  if(mission==1&&get(1)&&(get(1)->wrecked||get(1)->health<=0)){fail("The crate burned up.");return;}
  vec3 where=mission==6?slate:mission==19?venues[10].foot():item;
  if(!primed){
    if(!close(where,49)||!Driver::loaded(where)){pin(where,"Reach the handoff at The Slate");return;}
    if(mission==6){
      auto c=park(1,VK_SEDAN,slate,0x0d1122);
      item=c?Player::freeNear(c->p+c->right()*2.1f,c->p.y+1):Player::freeNear(slate,.9f);
      spawnFoes(item,3);spawnFoes(item,2,0,15);
    }else if(mission==19)spawnFoes(where,4,-1,15);
    else spawnFoes(where,mission==1?2:3,1,7);
    if(mission==6||mission==19)bark(1);
    if(mission==6)bark(2);
    if(mission==3)bark(1);
    if(!foes()){if((bad+=DT)>5)fail("The street is blocked. Try again.");return;}
    primed=true;
  }
  if(!close(where,160)){fail("You left the handoff.");return;}
  pin(where,fmt("%s    /    %d left",mission==19?"Clear the lot":mission==6?"Break up the deal":"Take down the guards",foes()));
  if(!foes())stage(mission==3||mission==19?TAKE:GRAB);
}
static void defend(float dt){
  bool eden=mission==17;
  auto p=eden?venues[9].foot():comb;
  if(!primed){
    if(!close(p,23)){pin(p,"Find the Spectres' cache at The Comb");return;}
    primed=true;age=0;

  }
  if(!close(p,85)){fail("You abandoned the defense.");return;}
  if(age>=nextWave&&wave<(eden?2:4)&&(!eden||!foes())){
    ++wave;
    if(eden)park(1+wave,VK_VAN,p+vec3{0,0,wave==1?20.f:-20.f},0x151822);
    spawnFoes(p,eden?4:3,eden?-1:2,18);
    if(!foes()){--wave;if((bad+=dt)>5)fail("No clear approach. Regroup and retry.");return;}
    bad=0;
    if(eden&&wave==1)LCCrew::ally(4,p);
    nextWave=age+(eden?6:22);bark(wave-1);
  }
  for(auto q:targets)if(police.alive(q.who)&&police.a[q.who-NPC_N].id==q.id){
    auto &a=police.a[q.who-NPC_N];float d=len(flat(a.p-p));
    if(d<14)lifeLeft-=(14-d)*dt*.0017f;
  }
  meter(eden?"EDEN":"CACHE",lifeLeft);
  if(lifeLeft<=0){fail("The defense fell.");return;}
  pin(p,fmt("%s    /    Wave %d    /    %d left",eden?"Defend Eden":"Hold The Comb",wave,foes()));
  if(!eden)gDash.timer=90-age;
  if(eden?wave>=2&&!foes():age>=90)finish();
}
static void evade(){
  int n=mission;
  if(!primed&&age>.85f){
    primed=true;if(n==5)park(1,VK_SEDAN,origin,0x0b121e);
    if(n!=6)spawnFoes(origin,n==5?2:3,n==9?3:-1,15);
    if(n==10||n==7||n==14)pursue();
    if(n==5||n==15)speechBus::add("THE HOUSE",n==5?"Good evening. Your account is overdue.":"Please remain where you are. This is a courtesy.");
    if(n==7)bark(1);
    else if(n==14){bark(1);bark(2);}
    else if(n!=6)bark(2);
  }
  bool clear=age>1.3f&&!foes();float d=len(flat(hero.p-origin));
  if(n==6||n==10||n==7||n==14)clear=clear&&(d>38||age>20);
  objective=gDash.task=n==9?"Fight the Spectres or get clear":"Fight the Hours or get clear";
  if(primed&&(clear||d>94)){
    disperse();
    if(n==7||n==14||n==16)finish();else stage(HOME);
  }
}
static void finalStreet(){
  auto p=venues[2].foot();
  if(!primed){
    spawnFoes(p,5,-1,18);if(!foes()){if(age>6)fail("The street is blocked. Try again.");return;}primed=true;park(1,VK_SEDAN,p+vec3{0,0,28},0x101324);
    if(!LCCrew::summon(0))LCCrew::ally(0,p);
    bark(4);bark(0);
  }
  if(!close(p,180)){fail("Aurelia got away.");return;}
  pin(p,fmt("Break through the plaza    /    %d Hours",foes()));
  if(!foes()&&age>1){
    if(auto c=get(1)){c->driver=DR_RACER;c->mode=VM_SIM;c->engine=true;courier=Driver();}
    stage(NIGHT);
  }
}
static vec3 bookPoint(){return {-665,15,961};}
static void finale(float dt){
  if(phase==PLAZA){finalStreet();return;}
  if(phase==QUAY||phase==DECK){
    bool deck=phase==DECK;vec3 p=deck?bookPoint():LCLine::ramp();
    if(!primed&&close(p,48)){
      spawnFoes(p,deck?5:3,-1,deck?14:8);
      primed=foes()>0;if(!primed&&(bad+=dt)>5){fail("The approach is blocked. Regroup and retry.");return;}if(deck&&primed)LCCrew::ally(5,p);
    }
    if(!primed)pin(p,deck?"Reach the Broker's jet":"Find Wrench at the Quay 87 ramp");
    else{
      if(len(hero.p-p)>200){fail("Aurelia escaped.");return;}
      pin(p,fmt("Clear the %s    /    %d Hours",deck?"deck":"ramp",foes()));
      if(!foes()){item=bookPoint();stage(deck?BOOK:DECK);}
    }
    return;
  }
  pin(item,phase==BOOK?"[E]  Pick up the Book":"[E]  Sign the Book");
}
static void step(float dt){
  if(scene)return;
  notice=std::max(0.f,notice-dt);
  LCCrew::tick(dt);
  if(!mission){offer(dt);return;}
  if(hero.dead||hero.busted){pending=true;return;}
  if(pending){fail("The House collected.");return;}
  clockTick(dt);if(!mission)return;
  gDash.clearJob();age+=dt;
  for(auto q:targets)if(police.alive(q.who)&&police.a[q.who-NPC_N].id==q.id){
    Actor &a=police.a[q.who-NPC_N];
    if(a.p.y<waterY(a.p.x,a.p.z)-.4f||(phase==DECK&&a.p.y<11)||len(a.p-hero.p)>180){
      a.job=Actor::FLEE;a.hostile=false;police.dismiss(q.who);continue;
    }
    if(phase==RAID||phase==PLAZA||phase==DECK||phase==QUAY||phase==DEFEND){
      if(a.lost>12&&age>12&&len(a.p-hero.p)>6&&!W.clear(a.p+vec3{0,1.3f,0},hero.p+vec3{0,1.25f,0})){
        vec3 p=Player::freeNear(hero.p+yawDir(hero.yaw+PI)*12,hero.p.y+.6f);
        if(fabsf(p.y-hero.p.y)<1.5f&&Player::roomAt(p)){a.p=p;a.lost=0;a.fire=1.6f;}
      }
      gDash.blip(a.p,0xff484e,BI_ENEMY,true);
    }
  }
  switch(phase){
    case VENUE:{
      int v=venueFor(mission);
      pin(venues[v].foot(),fmt("[E]  Enter %s    /    %s",vName[venues[v].type],ep[mission].name));
      break;
    }
    case EXIT:leaveVenue();break;
    case TAKE:takeRide();break;
    case HAUL:haul(dt);break;
    case CHASE:chase(dt);break;
    case RAID:raid();break;
    case GRAB:
      if(mission==1&&failedRide())return;
      pin(item,mission==1?"[E]  Recover the crate of Volt":"[E]  Take the auditor's case");break;
    case SPAN:{
      if(failedRide())return;
      if(!missions.aboard(0)){missions.pull=get()->id;pin(get()->p,"[F]  Get back into the race");return;}
      if(missions.race.at>=4)bark(1);
      if(missions.raceStep(dt,"Harp Tolls    /    Two laps")){
        if(missions.race.place==1)finish();else fail("Blue Shift won the race.");
      }else if(missions.race.count<=0){
        auto &q=missions.race;objective=gDash.task=fmt("The Span    /    Lap %d of 2    /    Gate %d",(q.at-1)/int(q.gate.size())+1,q.at);
      }
      break;
    }
    case CHIP:{
      if(failedRide())return;
      vec3 route[]={{324,CURB,0},{186,CURB,212},venues[4].foot(),venues[0].foot()};
      if(age>=300){fail("The memory went cold.");return;}
      if(!primed&&age>3){pursue(3);primed=true;bark(1);}
      gDash.timer=300-age;
      if(!missions.aboard(0)){missions.pull=get()->id;pin(get()->p,"[F]  Return to the Katana");break;}
      pin(route[stageIndex],stageIndex<2?"Ride through Curve Walk":stageIndex==2?"Cut past Extra Life":"Deliver the chip to Kilo",5);
      if(close(route[stageIndex],22)){snd.play(SX_CHECKPOINT,.62f);if(++stageIndex>=4)finish();}
      break;
    }
    case ESCAPE:evade();break;
    case HOME:{
      vec3 p=mission==15?lab:mission==11?belfry:host(mission);
      pin(p,mission==15?"Deliver the pollen to the Lowmarket lab":mission==11?"Deliver the cold case to The Belfry":fmt("Return to %s",ep[mission].giver));
      if(atObjective(p,mission==15||mission==11?12:5))finish();
      break;
    }
    case DEFEND:defend(dt);break;
    case NIGHT:{
      auto gate=LCLine::gatePoint(mission);
      if(mission==21&&get(1)&&get(1)->driver==DR_RACER)courier.drive(*get(1),gate,{},17,true,dt);
      pin(gate,mission==13?"[E]  Afterglow station    /    Last train":"[E]  Pursue Aurelia to The Exchange");
      if(LCLine::ride<0)fail(LCLine::failure?LCLine::failure:"You missed the last train.");
      else if(LCLine::ride==3){
        if(mission==13){if(LCLine::tape)finish();else fail("You left the recording behind.");}
        else stage(QUAY);
      }
      break;
    }
    case AIR:
      if(LCLine::flight==1)pin(LCLine::jetPoint(),"[F]  Board the Kestrel 27");
      if(LCLine::flight==3)finish();
      else if(LCLine::flight<0){if(mission==21){LCLine::flight=1;LCLine::beacons=0;}else fail("Kestrel down.");}
      break;
    case PLAZA:case QUAY:case DECK:case BOOK:case SIGNING:finale(dt);break;
    default:break;
  }
}
static int role(int n){return ep[n].crew==6?C_BROKER:C_SLEDGE+ep[n].crew;}
static vec3 contact(){
  if(phase==SIGNING||phase==BOOK||phase==DECK)return bookPoint()+vec3{1.35f,0,.2f};
  return host(scene?portrait:mission?mission:std::min(21,progress+1));
}
// Street dialogue is staged on the snapshot, never on a live actor.
static bool streetClose(){
  return scene&&streetScene&&!opening&&phase==INTRO&&hero.mode==PM_FOOT&&!visitHall.active();
}
static void streetActors(MB &b,const Snap &s,const View &v){
  vec3 p=hero.p,d=flat(contact()-p);
  float yaw=len2(d)>.003f?heading(d):hero.yaw;
  Look l=skaterLook();l.lcClock=s.t;
  Skel sk=walkSkel(p,yaw,0,0,0,0,false,l,900);
  float nod=.028f*sinf(s.t*3.1f)-.02f;
  sk.j[J_LOOK]=sk.j[J_HEAD]+(yawDir(yaw+.013f*sinf(s.t*1.6f))+vec3{0,nod,0})*.2f;
  drawPerson(b,sk,l,0,speechBus::expression("DEX",s.t));
  // Soft key and cool edge for street-side night work.
  vec3 axis=norm(flat(v.at-v.eye)), side=cross(axis,vec3{0,1,0});
  R.light(v.at-axis*1.37f+side*1.32f+vec3{0,.92f,0},{1.35f,.86f,.66f},4.75f);
  R.light(v.at+axis*1.81f-side*1.28f+vec3{0,.72f,0},{.11f,.88f,1.21f},4.31f);
}


static View camera(){
  if(visitHall.active())return visitHall.view();
  View v;v.shot=4811+portrait;v.fade=1;v.live=false;
  bool speaker=streetScene&&strcmp(speech.empty()?"":speech[std::min(cursor,(int)speech.size()-1)].name,"DEX")!=0;
  auto subject=speaker?contact():hero.p;
  bool wide=!streetScene||phase==OUTRO||hero.veh>=0;
  if(wide)subject=hero.p;
  float yaw=speaker&&!wide?heading(hero.p-subject):
            streetClose()&&len2(flat(contact()-hero.p))>.003f?heading(contact()-hero.p):hero.yaw;
  float push=smooth(0.f,10.6f,sceneTime);
  v.shot+=wide?0:speaker?64:128;
  v.at=subject+vec3{0,wide?1.06f:1.44f+.028f*push,0};
  v.fov=wide?.9f:(.662f-.035f*push);
  for(float off:{.47f,-.58f,1.14f,-1.34f,2.1f,PI}){
    float angle=!wide&&!speaker?-off:off;
    v.eye=v.at+yawDir(yaw+angle)*(wide?(hero.veh>=0?8.7f:3.6f):2.13f-.12f*push)+vec3{0,wide?1.1f:.18f,0};
    if(W.clear(v.eye,v.at))break;
  }
  v.focus=len(v.eye-v.at);v.dof=.38f;
  if(scene&&phase==OUTRO&&(portrait==9||portrait==10)&&cursor==0){v.eye=hero.p+vec3{1,15,0};v.at={320,102,0};}
  return v;
}
// FIRST NIGHT - build set, cast & motorcycle exclusively in the current render.
