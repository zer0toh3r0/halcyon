// Career field simulation harness. Run CheckCareerField.py after building.
// All vehicles and patrol actors here belong to a hidden test profile.
#include "halcyon/Edition.inc"
int main(){
  using namespace HAL;
  namespace D=HAL::NW;
  namespace F=HAL::NW::Beat;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("nightwatch.qa","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Field exercises",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  LC::restore(0,false);police.clear();speechBus::clear();
  int ok=0,bad=0;
  auto test=[&](bool result,const char *label){
    (result?ok:bad)++;
    fprintf(stderr,"%s %s\n",result?"PASS":"FAIL",label);fflush(stderr);
  };
  auto &unit=F::shift;auto &call=unit.run;
  int ticks=0;
  auto step=[&](int key=-1,bool physical=false){
    if(++ticks%60==0)plat::pump();
    gTime+=DT;gEvents.flip();gDash.blips.clear();
    Input k{};if(key>=0)k.hit[key]=k.down[key]=true;
    int result=D::fieldTick(k,DT);D::fieldDrive(DT);
    if(physical)cars.step(DT);
    return result;
  };
  auto wait=[&](float t,bool physical=false){
    int result=0;
    for(int j=0;j<int(t/DT);j++)if((result=step(-1,physical)))break;
    return result;
  };
  auto reset=[&](int rank,int district=1){
    D::dismount();D::fieldClear();D::silent();D::duty=true;D::screen=false;D::scene=D::room=-1;
    D::file={};D::file.badge=2601;D::file.station=district;
    D::file.next=D::endBeat;
    for(int i=1;i<=D::endBeat;i++)if(D::earned(i)==rank){D::file.next=i;break;}
    police.clear();
    for(int i=0;i<LAW_N;i++)if(police.a[i].on)police.drop(i);
    for(auto &c:cars.v)if(c.on)cars.remove(c.id);
    police=Police{};police.init();police.cap=0;
    D::relocate(district);streets.init();
    hero.look=yawDir(hero.yaw);
  };
  auto begin=[&](int type){
    vec3 mark=HCPD::station(D::file.station).p+vec3{12,0,2};
    D::fieldBegin(type,mark);step();
  };
  auto approach=[&](F::Subject &s){
    player.toFoot(Player::freeNear(s.man.p+vec3{.96f,0,0},s.man.p.y+.72f),PI);
    hero.look=F::forward(s.man.p-hero.p);
  };
  int roads=0,clearSites=0;
  bool districts=true;
  for(int district=0;district<14;district++){
    reset(3,district);begin(D::INTERCEPT);
    auto station=HCPD::station(district).p;
    if(districtAt(station)!=district){
      fprintf(stderr,"Precinct %d located on district %d\n",district,int(districtAt(station)));
      districts=false;
    }
    for(float x:{-21.f,-18.f,-15.f,15.f,18.f,21.f}){
      vec3 site=F::footing(station+vec3{x,0,1.95f});
      if(Player::roomAt(site))++clearSites;
      else fprintf(stderr,"Obstructed precinct %d offset %.0f\n",district,x);
    }
    bool met=D::fieldVehicle()>=0&&call.target.car()&&call.arrived&&D::fieldTarget().y>-2.f;
    if(met)++roads;else fprintf(stderr,"Unstaged district %d: car %d, target %d\n",district,D::fieldVehicle(),call.target.id);
  }
  test(clearSites==84,"Standing room at all 84 incident sites");
  test(districts,"Precincts match dispatch districts");
  test(roads==14,"A drivable lane and separate duty car in every district");
  auto &subject=call.perp[0];
  reset(1);begin(D::WELFARE);
  test(unit.wren.on&&D::partner()&&D::fieldVehicle()<0,"Beat officer with Calder on foot");
  test(!D::fieldCommand(D::GLASS)&&!D::fieldCommand(D::CRUISER),"No high-rank deployment on the beat");
  approach(subject);step(K_ACT);step(K_ACT);
  test(wait(1)==1&&D::file.trust>50,"Welfare check, assistance and conduct");
  reset(1);begin(D::CITATION);approach(subject);step(K_ACT);
  test(D::fieldCommand(D::FINE)&&wait(1)==1,"ID and citation close the stop");
  reset(1);begin(D::RUNNER);approach(subject);step(K_ACT);wait(.37f);
  test(subject.mode==F::CHASE&&subject.man.sp>.3f,"A runner escapes on foot");
  approach(subject);step(K_ACT);step(K_ACT);
  wait(.55f);
  test(subject.fall.active&&subject.fall.t>0&&!subject.cuffs&&D::file.arrests==0,
       "An early arrest input waits for the tackled runner to land");
  test(wait(3)==1&&D::file.arrests==1,"Tackle, secure, custody and transport");
  reset(2);begin(D::STOP);
  auto *stopped=call.target.car();
  if(stopped){
    vec3 p=stopped->p-stopped->fwd()*6;
    player.toFoot(Player::freeNear(p,p.y+1.f),stopped->yaw());
    step(K_ACT);approach(subject);step(K_ACT);step(K_ACT);
  }
  test(stopped&&wait(1)==1&&D::file.arrests==0,"Compliant traffic stop and warning");
  reset(3);begin(D::INTERCEPT);
  bool running=false,rolled=false,autoRide=false;
  if(auto *c=call.target.car())if(auto *car=unit.issued.car()){
    car->p=c->p-c->fwd()*7;car->q=c->q;
    player.enter(car->id);hero.p=car->p;
    step(K_ACT);running=subject.mode==F::ESCAPE;
    autoRide=D::fieldCommand(D::DRIVE);
    vec3 start=c->p;wait(2.4f,true);rolled=len(c->p-start)>1.5f;
  }
  test(running&&rolled,"Stop attempt starts a fleeing vehicle on the street pilot");
  test(autoRide&&D::fieldDriving(D::fieldVehicle()),"Calder takes the wheel");
  bool block=D::fieldCommand(D::BLOCK);
  test(block&&call.strip.block&&call.barrier.car(),"Roadblock uses a clear lane ahead");
  if(auto *c=call.target.car()){
    if(block){c->p=call.strip.p;step();}
    if(subject.mode==F::BRAKING){c->v={};step();}
  }
  test(subject.mode==F::CHASE,"Disabled car transitions to foot pursuit");
  // Use different stops to test the alternate takedowns independently.
  auto signal=[&](int rank){
    reset(rank);begin(D::GETAWAY);
    auto *c=call.target.car(),*car=unit.issued.car();
    if(!c||!car)return false;
    car->p=c->p-c->fwd()*7;car->q=c->q;
    player.enter(car->id);hero.p=car->p;
    step(K_ACT);
    return subject.mode==F::ESCAPE;
  };
  bool onRoute=signal(3);wait(.53f,true);
  bool spikes=onRoute&&D::fieldCommand(D::TEETH);
  if(spikes){
    auto *c=call.target.car();
    c->p=call.strip.p;step();
  }
  test(spikes&&!call.strip.block&&subject.mode==F::BRAKING,"Strip punctures tires and forces a stop");
  auto pit=[&](int rank){
    if(!signal(rank))return false;
    auto *c=call.target.car(),*car=unit.issued.car();
    car->p=hero.p=c->at({-2.7f,0,1.98f});
    car->v=hero.v=c->fwd()*12;
    step(K_ACT);
    return subject.mode==F::BRAKING&&fabsf(c->w.y)>.2f;
  };
  test(!pit(2)&&pit(3),"Rear-quarter PIT unlocks at Pursuit Officer");
  bool requested=signal(2);
  if(requested){
    subject.clock=12.1f;
    wait(1.7f);
  }
  test(requested&&call.ordered&&unit.cruiser.car()&&!D::fieldCommand(D::CRUISER),"Wren calls one cruiser for an extended pursuit");
  reset(4);begin(D::SURVEY);approach(subject);step(K_ACT);step(K_ACT);
  test(wait(1)==1&&D::partner(),"Witness and evidence before Ridge Street");
  reset(4);begin(D::WARRANT);approach(subject);step(K_ACT);
  test(D::fieldCommand(D::ASSIST)&&wait(17)==1&&D::file.arrests==1,"Calder closes in and assists with custody");
  reset(5);begin(D::HOLDOUT);
  test(!unit.wren.on&&!D::partner()&&!D::fieldCommand(D::DRIVE),"No replacement partner after Ridge Street");
  auto engage=[&](){
    for(int n=0;n<6;++n){
      int index=call.pick();if(index<0)break;
      auto &a=call.perp[index];approach(a);step();step(K_ACT);step(K_ACT);wait(3.2f);
    }
    return call.done;
  };
  test(engage()&&D::file.arrests==2,"A two-person armed call can be resolved without lethal force");
  reset(5);begin(D::RUNNER);approach(subject);step(K_ACT);wait(.82f);
  hero.look=F::forward(subject.man.p-hero.p);
  step(K_FIRE);
  test(unit.stunPose>0&&unit.arc>0&&subject.mode==F::HANDS,"Unarmed ranged fire uses a taser");
  test(D::fieldReadout().progress==1.f&&D::fieldReadout().cooldown>1&&D::fieldReadout().active,
       "Stun success and remaining charge time reach the duty HUD");
  reset(5);begin(D::RUNNER);approach(subject);step(K_ACT);wait(.82f);
  hero.look=-F::forward(subject.man.p-hero.p);
  step(K_FIRE);
  test(unit.arc<=0&&subject.mode==F::CHASE&&unit.moveT<=0,"A suspect behind the player cannot be auto-stunned");
  hero.look=F::forward(subject.man.p-hero.p);
  subject.armored=true;step(K_FIRE);
  float pressure=subject.stress;
  test(subject.mode==F::CHASE&&subject.man.stun>0&&D::fieldReadout().progress>0&&D::fieldReadout().progress<1,
       "Armor absorbs one dart and stun buys time to give an order");
  step(K_KICK);
  test(subject.stress==pressure&&unit.moveT>1,"A second trigger during recharge neither fires nor increases pressure");
  for(int j=0;j<180&&subject.mode==F::CHASE;j++){
    Input k{};k.down[K_ACT]=true;k.hit[K_ACT]=j==0;
    hero.look=F::forward(subject.man.p-hero.p);
    D::fieldTick(k,DT);
  }
  test(subject.mode==F::HANDS&&!call.reckless,"A sustained order can end an armored pursuit without taking another shot");
  // Start close enough for a running shoulder hit with no teleport during impact.
  // Synchronize samples to contact, allowing for the short approach animation.
  reset(5);begin(D::RUNNER);approach(subject);step(K_ACT);
  player.hv=hero.v=hero.look*5.5f;
  step(K_BOARD);
  auto &fall=subject.fall;
  auto &man=subject.man;
  auto untilFall=[&](float t){
    for(int j=0;j<int(.7f/DT)&&(!fall.active||fall.t<t);++j)step();
    return fall.active&&fall.t>=t;
  };
  auto body=[&](){return fall.active?fall.body(man.p,man.look,subject.cuffs?1.f:0.f):Skel{};};
  auto officer=[&](){
    static Snap s{};
    s.pos=hero.p;s.heading=hero.yaw;s.sk=player.sk;s.item=WP_FISTS;s.mode=PM_FOOT;
    D::fieldPose(s);return s.sk;
  };
  bool contacted=untilFall(.04f);
  test(contacted&&subject.mode==F::HANDS&&fall.rag.on&&fall.rag.t>0&&D::file.arrests==0,
       "Tackle starts an animated restraint without awarding an arrest");
  auto initial=body();
  bool landed=untilFall(.46f);
  auto impact=body(),dive=officer();
  test(landed&&fall.rag.t>.4f&&initial.j[J_CHEST].y-impact.j[J_CHEST].y>.53f&&
       impact.j[J_CHEST].y-man.p.y<.46f&&!subject.cuffs,
       "The live ragdoll falls from chest height to the pavement before restraint");
  test(dive.j[J_CHEST].y-man.p.y<.65f&&len(dive.j[J_SHR]-impact.j[J_PELVIS])<.77f&&
       len(dive.j[J_SOL]-dive.j[J_ANL])<.15f&&len(dive.j[J_SOR]-dive.j[J_ANR])<.15f,
       "The officer follows through at the waist with both feet aligned");
  bool recovered=untilFall(.93f);
  auto down=body();
  test(recovered&&subject.mode==F::HANDS&&down.j[J_CHEST].y-man.p.y<.28f&&
       down.j[J_PELVIS].y-man.p.y<.28f&&len(flat(down.j[J_HEAD]-down.j[J_PELVIS]))>.46f&&
       D::file.arrests==0,"The runner stays prone after impact and can be arrested on the ground");
  step(K_ACT);wait(.35f);
  test(subject.mode==F::SECURING&&fall.active&&!subject.cuffs&&D::fieldReadout().progress>0,"Search precedes cuffs");
  player.toFoot(hero.p+vec3{7,0,0},0);step();
  test(subject.mode==F::HANDS&&!subject.cuffs&&!D::file.arrests,"Breaking contact cancels arrest without awarding credit");
  approach(subject);step(K_ACT);wait(.81f);
  auto locked=body();
  test(subject.mode==F::SECURING&&subject.cuffs&&D::file.arrests==0,"Cuff lock precedes transfer to custody");
  test(fall.active&&locked.j[J_CHEST].y-man.p.y<.28f&&
       std::min(locked.j[J_HAL].y,locked.j[J_HAR].y)>locked.j[J_PELVIS].y+.09f&&
       len(locked.j[J_HAL]-locked.j[J_HAR])<.22f,
       "The cuff lock holds both wrists together behind the prone runner");
  test(wait(2)==1&&D::file.arrests==1,"Resuming the interrupted arrest credits it exactly once");
  // Story transitions unload the street. Let the player see the pickup
  // before the cut and confirm that dispatch cannot block the next scene.
  auto waitForVan=[&](){
    reset(1);D::file.next=4;D::stepType=D::RUNNER;D::launched=true;
    begin(D::RUNNER);approach(subject);step(K_ACT);step(K_BOARD);step(K_ACT);
    return wait(3.f)==0&&call.done&&call.transferring&&D::Stop::pendingTransfer()&&
           !subject.man.on&&D::file.arrests==1;
  };
  test(waitForVan(),"Mission custody transfers to an independent pickup before debrief");
  bool continuous=false;
  for(const auto &q:D::Stop::pickup){
    if(!q.mission||!q.prone)continue;
    auto *n=q.person.held();
    if(!n||len(n->p-man.p)>.001f)continue;
    NpcS actor{};actor.p=n->p;actor.yaw=n->yaw;actor.pose=n->pose;actor.a=n->a;actor.b=n->b;
    auto street=D::Stop::civilian(actor,n->look,game.shown),mission=body();
    continuous=true;
    for(int joint:{J_CHEST,J_PELVIS,J_HEAD,J_HAL,J_HAR})
      continuous&=len(street.j[joint]-mission.j[joint])<.02f;
  }
  test(continuous,"A grounded mission arrest passes to street transport without a pose jump");
  bool armsBehind=true,boundOnRise=true;
  for(float yaw:{0.f,PI*.5f,PI,PI*1.5f}){
    for(auto look:{subject.man.look,castLook(C_RENN),WatchKit::landing(8)}){
      NpcS actor{};actor.yaw=yaw;actor.pose=D::Stop::detainedPose;actor.a=1;
      auto bind=D::Stop::civilian(actor,look,game.shown);
      for(int hand:{J_HAL,J_HAR})
        armsBehind&=dot(bind.j[hand]-bind.j[J_PELVIS],yawDir(yaw))<-.07f;
      for(int i=0;i<=24;++i){
        auto pose=F::Spear::prone({},yaw,look,1.f,1.f-i/24.f);
        auto j=pose.j;
        auto front=norm(cross(j[J_CHEST]-j[J_PELVIS],j[J_SHR]-j[J_SHL]));
        for(int hand:{J_HAL,J_HAR})
          boundOnRise&=dot(j[hand]-j[J_PELVIS],front)<-.07f;
        boundOnRise&=len(j[J_HAL]-j[J_HAR])<.22f;
      }
    }
  }
  test(armsBehind,"Both wrists stay behind the hips for regular, story and armored detainees");
  test(boundOnRise,"Both wrists stay behind the torso throughout the assisted rise");
  bool unitFound=false;
  for(int j=0;j<180&&!unitFound;j++){
    Input k{};D::Stop::tick(k,DT);step(-1,true);
    for(auto &handoff:D::Stop::pickup){
      if(!handoff.mission)continue;
      auto *c=handoff.unit.car();
      if(c&&c->kind==VK_POLICE&&D::fieldOwns(*c)&&handoff.person.held())unitFound=true;
    }
  }
  test(unitFound,"Mission arrest dispatches a real, protected custody car");
  test(D::fieldPrompt().find("[E]")!=std::string::npos&&step(K_ACT)==1&&D::file.arrests==1,
       "Continue skips transport without duplicate credit");
  bool requestedPickup=waitForVan();D::Stop::clear();
  test(requestedPickup&&wait(1.7f)==1,"A retired transport releases the transition after a short lead-out");
  test(waitForVan()&&wait(15)==0&&wait(8)==1,"Dense streets get a longer pickup window with bounded mission advance");
  reset(5);begin(D::RUNNER);approach(subject);step(K_ACT);
  auto hit=[&](int weapon){
    hero.weapon=weapon;
    vec3 o=hero.p+F::up*1.21f,d=norm(subject.man.p+F::up*1.22f-o);
    float t=10;
    int id=police.trace(o,d,t);
    if(id<0)return false;
    police.strike(id,o+d*t,d,1,DR_PLAYER);
    return true;
  };
  test(hit(WP_BAT)&&subject.mode==F::HANDS&&!call.reckless,"Baton uses career hit volumes without injuries");
  reset(5);begin(D::RUNNER);approach(subject);step(K_ACT);
  test(hit(WP_PISTOL)&&subject.mode==F::INJURED&&call.reckless&&D::file.trust<50,"Excessive force carries a conduct penalty");
  reset(5);begin(D::STANDBY);
  gEvents.push(EV_PED_HIT,hero.p,6,0,DR_PLAYER);step();
  test(D::file.trust<50&&hero.heat==0,"Civilian harm lowers trust, never grants criminal stars");
  reset(6);begin(D::SEIZURE);
  test(D::fieldCommand(D::TACTICAL)&&D::fieldCommand(D::WARDEN)&&D::fieldCommand(D::WATCHER)&&!D::fieldCommand(D::GLASS),"Ranked tactical and machine support");
  reset(7);begin(D::STANDBY);
  test(D::fieldCommand(D::KESTREL)&&!D::fieldCommand(D::KESTREL),"One dropship with a cooldown");
  wait(12.f);
  test(unit.cover[0].on&&unit.cover[3].on&&unit.airDrop,"Dropship deploys a finite four-person team");
  reset(8);begin(D::FINAL_ARREST);
  test(subject.named&&subject.man.look.lcRole==C_RENN&&engage()&&D::file.arrests==3,"Renn and two loyalists can be taken alive");
  reset(9);D::file.policy=1;begin(D::STANDBY);
  test(D::chiefCar(D::fieldVehicle())&&D::fieldCommand(D::DETAIL)&&!D::fieldCommand(D::DETAIL),"Chief interceptor and one capped escort");
  test(unit.detailBot.hp==8&&unit.detail[0].on&&unit.detail[1].on,"Detail includes two tactical officers and the command Warden");
  test(D::fieldCommand(D::GLASS),"Reformed CED can be deployed");
  test(D::fieldCommand(D::WATCHER,2)&&unit.remote==2&&!unit.scout.on,"Command stages a remote unit");
  W.stream(HCPD::station(2).p,{},true);player.toFoot(HCPD::station(2).p,-PI*.5f);wait(2.1f);
  test(unit.remote<0&&unit.scout.on&&unit.cooldown[D::WATCHER]>0,"Remote unit moves in when Chief arrives");
  reset(9);D::file.policy=2;D::file.patrol.fill(0);begin(D::STANDBY);
  test(!D::fieldCommand(D::GLASS)&&D::fieldCommand(D::TACTICAL),"Dissolved CED replaced by ordinary tactical units");
  test(!unit.patrol[0].car()&&!unit.patrol[1].car(),"Low patrol presence");
  D::file.patrol.fill(2);wait(3.2f);
  test(unit.patrol[0].car()&&unit.patrol[1].car(),"High patrol presence routes two units");
  reset(3);begin(D::INTERCEPT);
  D::stepType=D::INTERCEPT;D::launched=true;D::site=1;
  bool entered=false;
  if(auto *c=unit.issued.car()){
    int id=c->id;
    vec3 p=c->p-c->right()*1.8f;
    player.toFoot(Player::freeNear(p,p.y+1.f),F::heading(c->p-p));
    mcam.yaw=hero.yaw;
    // The usual enter-button guard runs for the first .2s on foot.
    for(int i=0;i<420;++i){
      game.in=Input{};
      if(i==32)game.in.hit[K_ENTER]=game.in.down[K_ENTER]=true;
      game.tick(true);
      if(hero.mode==PM_CAR&&hero.veh==id){entered=true;break;}
    }
    game.in=Input{};game.in.hit[K_HORN]=true;
    game.tick(true);
    game.in=Input{};game.tick(true);
    if(!entered||!c->siren||!unit.inSeat||!D::fieldOwns(*c))
      fprintf(stderr,"Vehicle %d, owned %d, mode %d, closest %d, player car %d, Wren %d, siren %d, call %d\n",
        id,D::fieldOwns(*c),hero.mode,player.canEnter(),hero.veh,unit.inSeat,c->siren,subject.mode);
    entered=entered&&unit.issued.car()&&c->siren&&unit.inSeat&&D::fieldOwns(*c);
  }
  test(entered&&police.level()==0,"Game tick enters the issued interceptor with Wren, lights and siren");
  D::dismount();D::fieldClear();
  test(!unit.detailBot.on&&!unit.ship.on&&D::fieldVehicle()<0&&hero.heat==0,"End of watch frees dedicated pools with zero heat");
  fprintf(stderr,"Field checks %d passed %d failures\n",ok,bad);fflush(stderr);std::_Exit(bad?1:0);
}
