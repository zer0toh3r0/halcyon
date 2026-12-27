namespace weaponCheck {
static void run() {
  using namespace HAL;
  int failures=0;
  auto expect=[&](bool ok,const char* why){if(!ok){++failures;fprintf(stderr,"FAILED %s\n",why);fflush(stderr);}};
  constexpr float dt=1.f/120;
  auto trace=[](const char *s){fprintf(stderr,"Weapons: %s\n",s);fflush(stderr);};
  weaponCheck::expect(getenv("GRIDLOCK_WEAPON_TEST")!=nullptr,"requires isolated profile");
  plat::open("Halcyon offline weapon check",Window::onEvent);
  plat::labels(ink.label);
  saves.boot();
  game.init();
  snd.join();
  game.mode=Game::PLAY;
  LC::finishOpening();
  expect(LC::mission==1 && LC::phase==LC::TAKE,"Last Call opening handoff");
  trace("Furnace active");
  if(getenv("GRIDLOCK_WEAPON_FRAMES")) {
    LC::lens=true;
    optics.requested=false;
    game.in=Input();
    auto frame=[](){
      game.frame(1.f/60,0,960,540,1);
      glFinish();
    };
    for(int i=0;i<5;i++)frame();
    for(int pass=0;pass<2;pass++) {
      game.in.hit[K_EYES]=true;
      game.in.hit[K_1+WP_SMG]=true;
      game.in.down[K_AIM]=true;
      frame();
      expect(game.eyesAllowed()==(pass==0),"Y / Lens");
      game.in.down[K_FIRE]=true;
      auto begin=std::chrono::steady_clock::now();
      int rounds=hero.ammo[WP_SMG];
      for(int i=0;i<36;i++)frame();
      auto total=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
      fprintf(stderr,"%s fire frames %.2f ms mean at 960 x 540 / rounds %d / %u ejections\n",pass?"third":"first",total/36,rounds-hero.ammo[WP_SMG],player.nextCase);
      expect(hero.ammo[WP_SMG]<rounds,"fired while rendering");
      game.in.down[K_FIRE]=false;
      for(int i=0;i<5;i++)frame();
    }
    fflush(stderr);std::_Exit(failures?85:0);
  }
  // Exercise the first objective and its map marker with actual mission code.
  for(int n=0;n<12;n++)game.tick(false);
  auto startPoint=hero.p;
  expect(LC::mission==1 && gDash.goalOn,"foundry objective");
  trace("Last Call objective and map marker");
  if(auto *v=LC::get()){
    hero.mode=PM_CAR;hero.veh=v->id;v->driver=DR_PLAYER;
    LC::takeRide();
    expect(LC::phase==LC::CHASE,"mission transitions to chase");
    hero.p=v->p;
    LC::chase(dt);
    if(auto *courier=LC::get(1)) {
      // Fixture substitutes for driving the chase, the objective and guard logic run normally.
      courier->health=.72f;
      LC::chase(dt);
      expect(LC::phase==LC::RAID,"intercept");
      v->driver=DR_NONE;
      player.toFoot(LC::item,0);
      LC::raid();
      expect(!LC::targets.empty(),"handoff guards");
      hero.weapon=WP_SHOTGUN;
      for(auto q:LC::targets) {
        if(q.who<NPC_N || !police.alive(q.who))continue;
        // Approach from a metre out and resolve a real 9-pellet group.
        auto target=player.chestOf(q.who);
        auto f=norm(flat(target-hero.p)+vec3{.001f,0,0});
        player.toFoot(target-f*1.3f-vec3{0,1.34f,0},atan2f(f.z,f.x));
        optics.live=true;
        player.aimDir=norm(target-optics.eye());
        player.aimAt=target;
        player.feel.reset(WP_SHOTGUN);
        player.shoot();
        fprintf(stderr,"Guard after close shot %.3f HP\n",police.a[q.who-NPC_N].hp);
        // Finish any survivors through the normal player hit path.
        for(int i=0;i<5 && police.alive(q.who);i++)
          player.bulletHit(q.who,target,f,.42f,DR_PLAYER);
      }
      LC::raid();
      expect(LC::phase==LC::GRAB,"guards cleared");
      if(LC::phase==LC::GRAB) {
        LC::pickUp();
        v->p=venues[6].foot();hero.p=v->p;
        hero.mode=PM_CAR;hero.veh=v->id;v->driver=DR_PLAYER;
        LC::haul(dt);
        expect(LC::phase==LC::OUTRO,"delivery");
        if(LC::resume){auto done=std::move(LC::resume);LC::scene=false;done();}
        expect(LC::progress==1,"mission completion");
        trace("Furnace objective chain");
      }
    } else expect(false,"courier spawned");
    v->driver=DR_NONE;
    hero.veh=-1;hero.mode=PM_FOOT;
  } else expect(false,"mission vehicle");
  auto select=[&](int kind){
    Input k;
    k.hit[K_1+kind]=true;
    player.arms(k,1.f/120);
    expect(hero.weapon==kind,"switch slot");
  };
  auto tick=[&](int n,bool fire,bool aim=false) {
    for(int i=0;i<n;++i) {
      Input k;
      k.hit[K_FIRE]=fire&&i==0;
      k.down[K_FIRE]=fire;
      k.down[K_AIM]=aim;
      gTime+=dt;
      player.arms(k,dt);
      player.updateCases(dt);
      player.pose(dt);
    }
  };
  auto event=[](long first,int sfx) {
    for(long i=first;i<snd.notes;i++)if(snd.note[i%Audio::NOTES].sfx==sfx)return true;
    return false;
  };
  player.equipStreet();
  player.toFoot(startPoint,hero.yaw);
  player.ground=true;
  hero.look=norm(yawDir(hero.yaw)+vec3{0,.3f,0});
  player.camHub=hero.p+vec3{0,1.45f,0};
  for(int w:{WP_FISTS,WP_BAT}) {
    select(w);
    tick(1,true);
    expect(player.act==Player::A_HIT,"melee swing");
    player.actT=player.clipHit+dt;
    tick(1,false);
    expect(player.struck,"impact frame");
    player.actT=player.actD+dt;
    tick(1,false);
    player.feel.contact(1);
    expect(player.feel.stop>0,"contact");
  }
  trace("melee");
  const int sound[8]={0,0,SX_SHOT,SX_SMG,SX_ROCKET,0,SX_PUMP,SX_RAILSHOT};
  for(bool fp:{false,true}) {
    optics.live=optics.requested=fp;
    LC::lens=true;
    expect(game.eyesAllowed()==fp,"Lens preserves view");
    for(int w:{WP_PISTOL,WP_SMG,WP_SHOTGUN,WP_RAIL,WP_RPG}) {
      select(w);
      player.fireT=0;
      player.loaded=true;
      player.loadT=-1;
      tick(35,false,true);
      int rounds=hero.ammo[w];
      long first=snd.notes;
      tick(w==WP_RAIL?87:1,true,true);
      expect(hero.ammo[w]==rounds-1,"one round");
      expect(event(first,sound[w]),"shot sound");
      if(w==WP_RAIL)expect(event(first,SX_RAILCHARGE)&&!player.railCharge,"charging");
      if(w==WP_RPG)expect(!player.loaded,"tube empty");
      tick(5,false,true);
      View v;v.eye={0,0,0};v.at={1,0,0};v.roll=0;v.fov=1;
      player.cameraResponse(v,fp);
      expect(v.at.y>0 && v.fov>1 && player.feel.lift()>0,"aim and viewmodel");
      if(w==WP_RPG||w==WP_SHOTGUN||w==WP_RAIL)expect(player.shake>0,"heavy kick");
      if(w==WP_SHOTGUN) {
        tick(33,false,true);
        expect(event(first,SX_RACK)&&player.pump()>.1f,"pump and action");
      }
      if(w==WP_SMG) {
        tick(70,true);
        expect(rounds-hero.ammo[w]>=6 && player.feel.heat>.5f,"automatic climb");
      }
      tick(w==WP_RPG?330:135,false);
      if(w==WP_RPG)expect(player.loaded&&player.loadT<0,"launcher reseated");
      int left=hero.ammo[w];hero.ammo[w]=0;
      first=snd.notes;
      tick(1,true);
      if(w==WP_RPG)tick(22,false,true); // the empty launcher must reach the shoulder first
      expect(hero.ammo[w]==0 && event(first,SX_CLICK),"empty trigger");
      hero.ammo[w]=left;
      fprintf(stderr,"street %s slot %d OK\n",fp?"first":"third",w+1);
    }
  }
  expect(player.nextCase>8,"ejection");
  for(int w:{WP_PISTOL,WP_SMG,WP_RPG,WP_SAW}) {
    hero.ammo[w]=0;
    places.take(PU_BAT+w-WP_BAT);
    expect(hero.ammo[w]>0,"street ammo pickup");
  }
  select(WP_PISTOL);
  tick(60,false);
  auto &target=cars.v[0];
  const auto saved=target;
  target.kind=VK_SEDAN;target.on=true;target.p=hero.p+yawDir(hero.yaw)*6;
  hero.look=yawDir(hero.yaw);
  player.lockCar=0;
  Input lock; lock.down[K_Q]=lock.hit[K_FIRE]=true;
  player.arms(lock,dt);
  expect(player.lockCar==0,"Q car lock");
  lock.hit[K_FIRE]=false;
  for(int i=0;i<6;i++)player.arms(lock,dt);
  expect(player.feel.angles().x>0 && player.lockCar==0,"lock recoil remains");
  // Use the real flight and detonation path at vehicle height.
  const vec3 along=yawDir(hero.yaw);
  havoc.launch(target.p+vec3{0,.55f,0}-along*4,along,DR_PLAYER);
  bool impact=false;
  for(auto &q:havoc.rk)if(q.on && len(q.p-target.p)<5) {
    for(int n=0;n<40 && q.on;n++)havoc.fly(q,dt);
    impact|=!q.on;
  }
  expect(impact,"rocket contact at car");
  target=saved;
  trace("locked shot and pickup");
  select(WP_SAW);
  long first=snd.notes;int fuel=hero.ammo[WP_SAW];
  tick(300,true);
  expect(hero.ammo[WP_SAW]<fuel && player.rev>.8f && !len2(player.feel.angles()),"street saw fuel");
  // The slot change starts the cord before the first held frame.
  expect(event(first-3,SX_PULL),"street saw pull");
  trace("street chainsaw");
  select(WP_PISTOL);
  LC::abandon();
  namespace U=HAL::under;
  U::job.state=U::Job::TAKEN;
  U::job.station=0;
  U::begin(0,1931);
  auto sim=[&](int n,bool fire) {
    for(int i=0;i<n;i++) {
      Input k;
      k.down[K_FIRE]=fire;k.hit[K_FIRE]=fire&&!i;
      gTime+=dt;
      U::tick(k,dt);
    }
  };
  sim(204,false);
  expect(U::run.phase==U::READY,"HEADHUNT arrival");
  for(int a:{U::AR_SAW,U::AR_PISTOL,U::AR_SMG,U::AR_SHOTGUN,U::AR_RAIL,U::AR_RPG,U::AR_BAT}){
    first=snd.notes;
    U::gunsGive(a);
    sim(88,false);
    expect(U::held.arm==a,"metro equip");
    int mag=U::ar.mag[a];
    sim(a==U::AR_SAW?166:a==U::AR_RAIL?90:a==U::AR_BAT?41:10,true);
    if(a==U::AR_SAW)expect(event(first,SX_SAWSTART)&&U::held.running && U::held.fuel<1,"metro saw");
    else if(a!=U::AR_BAT) {
      const int shots[]={0,SX_PISTOL9,SX_SMG9,SX_PUMP,0,SX_LAUNCH,SX_RAILSHOT};
      expect(U::ar.mag[a]<mag && event(first,shots[a]),"metro shot");
    }
    fprintf(stderr,"metro arm %d OK, HP %.1f\n",a,U::me.hp);
    sim(16,false);
  }
  expect(U::run.wave>0&&U::run.phase!=U::READY,"wave started");
  trace("HEADHUNT live combat");
  for(int n=0;n<120 && U::run.phase==U::FIGHT;n++)sim(60,true);
  fprintf(stderr,"HEADHUNT phase %d after encounter, wave %d and %.2f HP\n",int(U::run.phase),U::run.wave,U::me.hp);
  fflush(stderr);std::_Exit(failures?85:0);
}
} // namespace weaponCheck
