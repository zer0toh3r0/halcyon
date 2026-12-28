namespace Chrome {
struct Module { const char *name,*socket,*detail,*effect; int price; unsigned color; };
static constexpr Module stock[]={
  {"Trace","OPTICS","Read gang colors, police units and vehicle diagnostics. Scan within 32 m of a live response to file evidence for the Wire.","8 sec scan   /   14 sec cycle",0,0x52f4dd},
  {"Split Second","REFLEXES","Stretch a firefight into slow motion. You can still aim at full speed. Move and cycle your gun faster than everyone around you.","5 sec burst   /   17 sec cycle",180,0xffbb60},
  {"Razors","FOREARMS","Select fists. Chain two diagonal slashes and a rising finisher with three attacks. Kicks stay blunt.","1.84 m reach   /   10 load per slash",240,0xff7089},
  {"Springheel","LEGS","Cross an alley in a running jump. Boost your sprint speed, jump height and endurance without changing your walking pace.","9.25 m/s sprint   /   24 sec reserve",160,0x72c6ff},
  {"Underweave","TORSO","Articulated plates wrap the sternum and ribs to absorb impacts. Catastrophic impacts can still kill you.","24% damage reduction",310,0xbe94ff},
  {"Cold Loop","SPINE","Wick heat out of the neural bus. Build less load with every active implant and recover faster between fights.","27% less load   /   5.2 per sec recovery",220,0xa7ec7e}
};
static_assert(std::size(stock)==PARTS);
struct Session {
  bool open=false, buying=false, preview=false;
  // Debiting and granting the part is one transaction. This timeline is
  // presentation only. A skip can never issue a second purchase or refund.
  static constexpr float finish=4.72f,latch=2.04f;
  float surgery=-1,pulse=0;
  bool operating()const{return open&&surgery>=0&&site>=0&&!tab&&row>0&&row<PARTS;}
  void operation(const Input &in,float dt){
    const float was=surgery;
    surgery+=dt;
    const bool skip=in.hit[K_PAUSE]||in.hit[K_OK]||in.hit[K_ACT]||in.hit[K_INDY];
    // The clinic's stereo track carries the driver, room and power test.
    // Keep a single physical latch on the event bus, even on an early skip.
    if(was<latch && (surgery>=latch||skip))snd.play(SX_TRACE_LINK+row,skip?.42f:.47f);
    if(skip||surgery>=finish){surgery=-1;pulse=1;}
  }
  int tab=0, row=0, site=-1, seen=0;
  float t=0, noticeT=0, menuT=0, tip=0, scanPaid=0;
  std::string notice, feedback;
  View camera;
  int nearest()const{
    int i=0;
    for(int k=1;k<ChromeArt::count;k++)
      if(len2(hero.p-ChromeArt::point(k))<len2(hero.p-ChromeArt::point(i)))i=k;
    return i;
  }
  int nearby()const{
    if(hero.mode!=PM_FOOT||hero.dead||hero.busted)return -1;
    int k=nearest();auto d=ChromeArt::point(k)-hero.p;
    return len2(flat(d))<2.2f*2.2f && fabsf(d.y)<1.05f && d.z<.79f?k:-1;
  }
  void tell(std::string text,float seconds=3){
    notice=text;noticeT=seconds;
  }
  void track(vec3 p,const char *label){
    gDash.pinOn=true;gDash.pin=p;saves.due=.25f;
    tell(std::string("PINNED   /   ")+label);
    snd.play(SX_CLICK,.35f,0,1.08f);open=false;
  }
  void boot(int clinic){
    open=true;site=clinic;tab=clinic<0?1:0;row=clinic<0?0:1;
    if(site>=0)while(row<PARTS-1 && (rig.owned&(1<<row)))++row;
    feedback.clear();buying=false;menuT=0;surgery=-1;pulse=0;preview=false;
    snd.play(SX_CLICK,.28f,0,.81f);
  }
  void handle(const Input &in,float dt){
    menuT+=dt;pulse=std::max(0.f,pulse-dt*1.52f);
    if(operating()){operation(in,dt);return;}
    if(in.hit[K_PAUSE]||in.hit[K_INDY]){
      if(buying){buying=false;snd.play(SX_LINK_OFF,.36f);return;}
      open=false;return;
    }
    const int dx=int(in.hit[K_RIGHT])-int(in.hit[K_LEFT]),dy=int(in.hit[K_DOWN])-int(in.hit[K_UP]);
    if(dx || dy){
      if(dx){tab=1-tab;row=0;}
      int n=tab?3+int(Wire::feed.size()):int(PARTS);
      row=(row+n+dy)%n;
      feedback.clear();buying=false;pulse=0;snd.play(SX_CLICK,.23f,0,1.1f);return;
    }
    if(!tab&&site>=0&&row>0&&(rig.owned&(1<<row))&&in.hit[K_OLLIE]){
      preview=true;surgery=0;feedback.clear();
      // Playback begins with the first camera frame.
      return;
    }
    if(!in.hit[K_OK] && !in.hit[K_ACT])return;
    if(tab){
      if(row==0){int k=nearest();track(ChromeArt::point(k),ChromeArt::name(k));}
      else if(row==1){
        auto p=NightMarket::nearest(hero.p);
        if(len2(p)<.01f||len2(p-hero.p)<.00001f)feedback="No closer stand found";
        else track(p,"STREET VENDOR");
      }else if(row==2){
        int i=LightWalk::closest(false);
        if(i<0)feedback="No projection nearby. Try a district station.";
        else track(LightWalk::atlas[i].p,LightWalk::programs[LightWalk::atlas[i].district].name);
      }else if(row-3<int(Wire::feed.size()))track(Wire::feed[row-3].at,"NEWS SITE");
      return;
    }
    int mask=1<<row;
    if(rig.owned&mask){
      rig.enabled^=mask;
      if(row==CLOCK)rig.slow=0;
      if(row==LENS)rig.scan=0;
      feedback=(rig.enabled&mask)?"Module online":"Module disabled";
      pulse=1;
      snd.play((rig.enabled&mask)?(row==LENS?SX_TRACE_LINK:SX_LINK_ON):SX_LINK_OFF,.62f);
    }else if(site<0){
      int k=nearest();track(ChromeArt::point(k),ChromeArt::name(k));return;
    }else if(hero.cash<stock[row].price){
      feedback=fmt("Need $%ld more",stock[row].price-hero.cash);
      snd.play(SX_LINK_DENY,.57f);return;
    }else if(!buying){buying=true;feedback.clear();snd.play(SX_LINK_ARM,.53f);return;}
    else{
      if(!places.spend(stock[row].price,false))return;
      preview=false;surgery=0;
      // No toggle sound over the opening lock.
      rig.owned|=mask;rig.enabled|=mask;
      rig.crash=rig.strain=rig.echo=0;rig.tripped=false;
      feedback=LC::mission?"Installed   /   Saves after the mission":"Installed and linked";buying=false;
    }
    saves.due=.16f;
  }
  void trigger(Part p){
    if(rig.crash>0){tell("NEURAL BUS OFFLINE");return;}
    if(!(rig.owned&(1<<p))){tell(Gamepad::connected?"VIEW + A   /   Find a clinic":"N   /   Find a clinic");return;}
    if(!rig.active(p)){tell(Gamepad::connected?"VIEW + A   /   Enable module":"N   /   Enable module");return;}
    if(p==CLOCK&&rig.slow>0){rig.slow=0;snd.play(SX_CLOCK_OUT,.45f);return;}
    if(rig.lock[p]>0){tell(fmt("%s   /   Ready in %.0fs",stock[p].name,ceilf(rig.lock[p])),1.55f);return;}
    rig.lock[p]=p==CLOCK?17.f:14.f;
    if(p==CLOCK)rig.slow=5;
    else rig.scan=8;
    rig.stress(p==CLOCK?48.f:24.f);
    rig.flash=.58f;
    if(!rig.crash)snd.play(p==CLOCK?SX_CLOCK_IN:SX_TRACE_IN,.67f);
  }
  void report(){
    if(!rig.scan || scanPaid>0)return;
    for(auto &c:responders.calls){
      if(!c.active()||c.flagged||len2(hero.p-c.site)>32*32)continue;
      c.flagged=true;
      ++rig.cases;
      int fee=60+(rig.cases%5==0?90:0);
      places.pay(fee);
      scanPaid=1.6f;
      tell(fmt("WIRE   /   Scene %03d filed   +$%d",rig.cases,fee),3.7f);
      saves.due=.25f;
      return;
    }
    // A real service report always wins. Light Walk stamps are one-time,
    // neighbourhood-specific discoveries, independent of the call counter.
    int id=LightWalk::closest(true);
    if(id<0)return;
    const auto &piece=LightWalk::atlas[id];
    rig.prints|=1<<piece.district;
    int n=LightWalk::count(),fee=n==DS_COUNT?120:20;
    LightWalk::success=id;LightWalk::flash=2;
    places.pay(fee);scanPaid=1.6f;
    tell(fmt("%s   /   LIGHT WALK   %02d / %02d    +$%d",LightWalk::programs[piece.district].name,n,DS_COUNT,fee),3.7f);
    saves.due=.25f;
  }
  void step(float dt){
    LightWalk::step(dt);
    Wire::step(dt);
    if(rig.scan>0 && hero.mode==PM_FOOT && !hero.dead&&!hero.busted)report();
  }

  void age(float dt){
    t+=dt;noticeT=std::max(0.f,noticeT-dt);scanPaid=std::max(0.f,scanPaid-dt);
    const bool foot=hero.mode==PM_FOOT&&!hero.dead&&!hero.busted;
    if(!foot)rig.slow=rig.scan=0;
    bool clock=rig.slow>0,trace=rig.scan>0;
    rig.tick(dt);
    if(clock&&!rig.slow)snd.play(SX_CLOCK_OUT,.48f);
    if(trace&&!rig.scan)snd.play(SX_TRACE_OUT,.32f);
    if(rig.pendingShield){
      rig.pendingShield=false;
      if(!hero.dead&&!rig.crash&&rig.active(WEAVE)){
        rig.shield=.52f;snd.play(SX_DEFLECT,.45f);
      }
    }
    if(!rig.tripped&&rig.crash){snd.play(SX_BUS_TRIP,.71f);rig.tripped=true;}
    if(rig.tripped&&!rig.crash){
      rig.tripped=false;
      if(!rig.coolant)snd.play(SX_BUS_RESET,.57f);
      tell("NEURAL BUS ONLINE",2.4f);
    }
    if(Wire::revision!=seen&&!noticeT&&!Wire::feed.empty()){
      seen=Wire::revision;
      if(gTime-Wire::feed.front().stamp<7 && !rig.scan && !rig.slow && !LC::sms.shown)
        tell("WIRE   /   "+Wire::feed.front().headline,4);
    }
    if(!tip&&t>5&&!noticeT&&hero.mode==PM_FOOT&&!LC::sms.shown&&!IFone::phone.active()){
      tip=1;tell(Gamepad::connected?"VIEW + A   /   Livewire     VIEW + LB   /   Scan":"N   /   Livewire      I   /   Scan      U   /   Reflex",8);
    }
  }
};
static Session panel;
static void reset(const Record &d){
  responders.reset();
  LightWalk::reset();
  rig=Circuit{};
  static_cast<Record&>(rig)=d;
  rig.owned|=1;rig.enabled&=rig.owned;
  panel=Session{};
  Wire::feed.clear();Wire::lastWar=-1;Wire::revision=Wire::pursuit=0;Wire::quiet=0;
}
static bool allowed(){
  return !LC::opening&&!LC::scene&&!hero.dead&&!hero.busted&&!under::goingDown()&&
         !under::run.on()&&!visitHall.active()&&!IFone::phone.active()&&!missions.talking()&&
         !transitReboot&&transitArrival<=0 && !rapid.arrived;
}
static bool input(Input &in){
  if(!allowed())return false;
  const bool foot=hero.mode==PM_FOOT;
  if(in.hit[K_INDY] && (foot||hero.mode==PM_CAR)){
    panel.boot(panel.nearby());return true;
  }
  if(!foot)return false;
  if(in.hit[K_ACT]&&panel.nearby()>=0&&!LC::nearHost()){
    panel.boot(panel.nearby());return true;
  }
  // This menu runs once per picture. A slowed picture often spans zero
  // simulation ticks, so consume these edges here like the camera keys.
  bool scan=in.hit[K_HARD],reflex=in.hit[K_TRE];
  in.hit[K_HARD]=in.hit[K_TRE]=false;
  if(scan)panel.trigger(LENS);
  else if(reflex)panel.trigger(CLOCK);
  return false;
}
}
