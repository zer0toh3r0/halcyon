struct Game {
  CarPhoto photo;
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  Mesh actors;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float underMix = 1;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  // show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
  void init(const std::function<void(float)> &show = [](float) {}) {
    R.capabilities();
    ink.init();
    R.makeNoise();
    startFaces();
    under::gunsWarm();
    show(.1f);
    R.init(show);
    ui.init();
    IFone::phone.stage.init();
    show(.55f);
    W.init(show);
    R.standing = [](vec3 eye, const Cull *map, int maps) { W.standing(eye, map, maps); };
    R.reserveCrowd(actors);
    chart.init();
    for(int j=0;j<ChromeArt::count;++j)
      chart.fixed.push_back({ChromeArt::point(j),ChromeArt::accent(j),BI_HOSPITAL,false,ChromeArt::name(j)});
    Kit().puddles();
    {
      Mesh m;
      MB b(&m);
      buildBoard(b, Kit::tBoard);
      life.boardMesh.upload(m);
    }
    hangar.prepare();
    W.stream(hDoorstep, {0, 0, 0}, true);
    show(.75f);
    cars.init();
    show(.85f);
    bikeArt.init();
    helmetArt.init();
    show(.9f);
    life.init();
    LightWalk::init();
    traffic.init();
    police.init();
    missions.init();
    keepPlaces();
    keepJobs();
    show(.95f);
    (void)IFone::synth();
    snd.prepare();
    ready();
    sk8.respawn(hDoorstep, 0);
    sk8.fade = 1;
    sk8.animate();
    for (int i = 0; i < 4; i++) tick(false);
    prev = cur;
    cam.snapTo(cur);
  }
  // What would otherwise be made in the middle of the game, by whoever needs it first.
  void ready() {
    signalArt.init();

    for (int q = 0; q < 3; q++) {
      for (int t = 0; t < 3; t++) shoeMesh(t, q);
      for (int t = 1; t < 9; t++) hatMesh(t, q);
      for (int t = 0; t < 3 && q < 2; t++) glassesMesh(t, q);
      for (int t = 0; t < 2 && q < 2; t++) handMesh(t, q);
    }
    gShelf.open();
    player.equipStreet();
    under::gunsReady();
    under::trainReady();
  }
  // One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
  // is first drawn with it, and nobody should meet that pause in the street.
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {}) {
    // Exercise every shader at a modest size. Compiling it does not depend
    // on window size, especially on a CPU renderer or a 4K desktop.
    const float warmScale = std::min(scale, 384.f / std::max(pw, ph));
    pw = std::max(64, (int)(pw * warmScale));
    ph = std::max(64, (int)(ph * warmScale));
    const Env sky = gEnv;
    const Puddle at = R.pud.empty() ? Puddle{-33, 0, 1, 1} : R.pud[0];
    View v;
    v.eye = {at.x - 5, 1.6f, at.z};
    v.at = {at.x, 1.4f, at.z};
    static const Mat mat[FM_N] = {M_METAL, M_ASPHALT, M_BRICK, M_SHOPWIN, M_SIGN, M_PANE, M_TILE};
    GpuMesh one[FM_N];
    under::fxWarm(&v);
    for (int k = 0; k < 2 * FM_N; k++) {
      const int f = k % FM_N;
      Mesh m;
      MB b(&m);
      b.st = S(0x808080, mat[f]);
      b.quad({at.x, .3f, at.z - 1}, {at.x, .3f, at.z + 1}, {at.x, 2, at.z + 1}, {at.x, 2, at.z - 1});
      if (!one[f].vb) one[f].upload(m);
      show((k + 1.f) / (2 * FM_N));
      R.resize(pw, ph);
      gEnv.hour = k < FM_N ? 1.f : 21.5f;
      gEnv.rain = gEnv.wet = k < FM_N ? 0 : 1;
      R.insts.clear();
      R.lights.clear();
      R.statics.assign(1, &one[f]);
      R.glassy = R.statics;
      R.fades.assign(1, {&one[f], .25f + k % 4 * .25f, false});
      R.fades.push_back({&one[f], k % 4 * .25f, true});
      R.inst(&one[f], mat4());
      for (R.thin = 1; R.thin < 4; R.thin++) R.inst(&one[f], mat4());
      R.thin = 0;
      R.light(v.at, {1, 1, 1}, 30);
      R.parts.assign(3, PartV());
      R.movers(m);
      R.render(v, v.at, fb, pw, ph);
    }
    under::fxWarm(nullptr);
    ui.begin(pw, ph);
    ui.rect(0, 0, 1, 1, {0, 0, 0, 1});
    ui.flush(fb, pw, ph);
    ink.begin(fb, pw, ph);
    ink.box(0, 0, 1, 1, 0, {0, 0, 0, 1});
    IFone::phone.stage.warm(fb);
    chart.render(Chart::Eye(), 9);
    for (auto &q : one) q.free();
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    R.insts.clear();
    R.parts.clear();
    gEnv = sky;
    for (auto &c : R.cs) c = Renderer::Casc();
    R.roofAt = {1e9f, 0, 0};
    R.lastEye = {1e9f, 0, 0};
    for (bool &q : R.tqOn) q = false;
    R.gpuMs = 0;
    R.scale = 1;
    R.lite = false;
    R.applied = -1;
  }
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }  // false for NaN as well
  void sane() {
    static vec3 well=hDoorstep;
    static int n = 0;
    bool lost = false;
    for (auto &c : cars.v)
      if (c.on && !(fine(c.p) && fine(c.v) && fine(c.w) && fabsf(c.q.x) + fabsf(c.q.y) + fabsf(c.q.z) + fabsf(c.q.w) < 9)) {
        lost |= hero.veh == c.id;
        cars.remove(c.id);
      }
    for (auto &q : life.npc)
      if (q.on && !(fine(q.p) && fine(q.v))) q.on = false;
    if (lost || !(fine(hero.p) && fine(hero.v) && fabsf(hero.yaw) < 1e4f) ||
        (hero.mode == PM_BOARD && !(fine(sk8.pos) && fine(sk8.vel) && fabsf(sk8.yaw) < 1e4f))) {
      player.toFoot(Player::freeNear(well, well.y + 1), 0);
      player.board = true;
    } else if (++n % 60 == 0 && hero.mode != PM_RAGDOLL)
      well = hero.p;
  }
  // Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
  // one would stand about for ever in the place of another, and after hours of play the streets are empty.
  void nobodys() {
    static uint32_t had[VEH_MAX];
    static int n = 0;
    if (++n % 120) return;
    for (auto &c : cars.v) {
      if (!c.on) continue;
      if (traffic.slot[c.id]) had[c.id] = c.gen;
      if (traffic.slot[c.id] || c.id == hero.veh || c.id == player.target) continue;
      bool own = (NW::active()&&NW::fieldOwns(c)) || responders.owns(c) || LC::owned(c) || (missions.gift.i == c.id && missions.gift.gen == c.gen);
      auto is = [&](int car, uint32_t gen) { own |= car == c.id && gen == c.gen; };
      for (auto &q : police.u)
        if (q.on) is(q.car, q.gen);
      for (auto &q : missions.car) is(q.i, q.gen);
      for (auto &q : lots.held) is(q.car, q.gen);
      if (own) {
        had[c.id] = c.gen;
        continue;
      }
      if (had[c.id] != c.gen) continue;
      c.mission = false;
      if (c.driver == DR_PLAYER) c.driver = DR_NONE;
      if (c.driver > DR_PLAYER) {
        c.driver = DR_CIVIL;
        if (traffic.adopt(c.id, true)) continue;
        c.in = VehCtl();
        c.in.brk = 1;
      }
      for (auto &q : traffic.stray) is(q.car, q.gen);
      if (!own) traffic.stray.push_back({c.id, c.gen, gTime});
    }
  }
  // One 120 Hz step of the whole world.
  bool eyesAllowed() const {
    return optics.requested && (mode==PLAY || mode==PAUSE) && hero.mode==PM_FOOT && !hero.dead && !hero.busted &&
       !missions.talking() && !IFone::phone.active() && !under::run.on() && !under::goingDown() &&
       player.act!=Player::A_CLIMB && player.act!=Player::A_FENCE && player.act!=Player::A_VAULT && player.act!=Player::A_ROLL;
  }
  void tick(bool control) {
    Input none;
    Input k = control && (NW::active()||hero.mode==PM_JET || !missions.keys(in)) ? in : none;
    static double clock = 0;
    if ((float)clock != gTime) clock = gTime;
    clock += DT;
    gTime = (float)clock;
    if (under::run.on()) {  // the city waits while he is below it
      under::tick(k, DT);
      LC::clockTick(DT);
      return;
    }
    gEnv.hour = Env::later(gEnv.hour,gEnv.rate*DT/60);
    gEvents.flip();
    gDash.blips.clear();
    hero.look = hero.mode == PM_BOARD ? yawDir(cam.yaw) : yawDir(mcam.yaw) * cosf(mcam.pitch) + vec3{0, -sinf(mcam.pitch), 0};
    optics.live=eyesAllowed() && shown.mode==PM_FOOT;
    if(optics.live && player.act!=Player::A_HIT && !player.aiming) hero.yaw=mcam.yaw;
    if(NW::active()){
      NW::street(k,DT);
      if(NW::interior()||NW::screen)return;
      if(!hero.dead&&!hero.busted)player.step(k,DT);
      NW::fieldDrive(DT);
    }else{
      stuntStep(DT);
      if (mode!=PLAY || !sortie.tick(k)) player.step(k, DT);
    }
    if (hero.mode == PM_BOARD) {
      sk8.step(k);
      hero.p = sk8.pos;
      hero.v = sk8.vel;
      hero.yaw = sk8.yaw;
      if (sk8.towCan >= 0)
        gDash.hint("[E] Grab the bumper", .25f);
      else if (sk8.tow >= 0 && sk8.towT < 4)
        gDash.hint("[A] [D] Swing, [SPACE] jump, [E] let go", .25f);
    }
    vec3 home = hero.p;
    if (mode == TITLE) hero.p = front.focus;  // on the title the city lives where the camera flies
    traffic.step(DT, hero.p);
    lots.step(hero.p);
    police.step(DT);
    const bool patrolAudio=mode==PLAY&&!police.suppressed()&&!hero.busted&&!hero.dead&&!under::run.on()&&
         !UL::menu.page&&Bay::room<0&&UL::scene<0&&!IFone::phone.active()&&!Chrome::panel.open;
    NightRadio::step(patrolAudio,police.level(),police.searching,police.glassLanded>0&&!police.noGlass);
    if(patrolAudio){
      if(police.heli.on)hcpdFX(11,police.heli.p);
      for(auto &m:police.watcher)if(m.on&&!m.dead)hcpdFX(10,m.p);
    }
    if(mode==PLAY&&!NW::active()&&!LC::opening&&!LC::scene)responders.step(DT);
    cars.step(DT);
    havoc.step(DT);
    int h = life.step(DT, hero.p, hero.v, hero.mode == PM_BOARD && sk8.st == SK_BAIL);
    if (h >= 0 && hero.mode == PM_BOARD) {
      sk8.bump(flat(life.npc[h].p - sk8.pos));
    }
    if (mode == PLAY&&!NW::active()) gangs.step(DT);
    if (mode == TITLE)
      hero.p = home;
    else if(!NW::active())
      front.tally.step(DT);
    const bool runningLine=Raceway::active();
    if(runningLine)UL::racing(DT,control&&in.down[K_ACT]);
    else if(!NW::active())missions.step(DT);
    if (mode == PLAY&&!NW::active()) {
      if(!runningLine){
        LC::step(DT);
        if(!LC::opening&&!LC::scene)UL::street(DT);
      }
      if(!LC::opening&&!LC::scene)Chrome::panel.step(DT);
      drugs.step(DT);
      if (drugs.dirty) {
        saves.due = .3f;
        drugs.dirty = false;
      }
      under::jobTick(DT);
      if(hero.mode!=PM_JET) under::cityTick(k, DT);
    }
    if(NW::active()||NW::joining)NW::syncPin();
    nobodys();
    sane();
    static const Snap blank{};
    prev = cur;
    cur = blank;
    cur.t = gTime;
    cur.hour = gEnv.hour;
    if (hero.mode == PM_BOARD) sk8.write(cur);
    if(hero.mode==PM_JET) sortie.write(cur);
    else player.write(cur);
    cars.write(cur);
    life.write(cur);
    police.write(cur);
    havoc.write(cur);
    recd.push(cur);
    fx.step(cur, DT);
  }
  // Hands the audio thread everything that can be heard from the camera at this moment (45h_ears).
  void mix() {
    LCVoice::menuPause.store(mode == PAUSE || mode == REPLAY || photo.on || Chrome::panel.open);
    if(NW::interior()){NW::roomMix();return;}
    if(Bay::room>=0){Bay::sound(mode==PAUSE);return;}
    if(visitHall.active()){visitHall.sound(mode==PAUSE);return;}
    if(Chrome::panel.operating()){
      // No new street chatter, police dispatch or engines in a closed room.
      // Scene changes fade in the mixer. Keep the hardware in the regular
      // playback queue so focus loss and master volume are still respected.
      Scene &o=snd.post.put();o=Scene{};
      o.hum=.095f;o.tape=0;o.street=.08f;o.master=ears.away?0:.57f;
      o.clinic=Chrome::panel.row;
      o.clinicSample=int(Chrome::panel.surgery*44100+.5f);
      for(long i=std::max(snd.told,snd.notes-Audio::NOTES);i<snd.notes;i++){
        const auto &q=snd.note[i%Audio::NOTES];
        if(q.sfx>=SX_TRACE_LINK)ears.tell(q,shown,1,false);
      }
      snd.told=snd.notes;snd.post.send();
      return;
    }
    const bool rp = mode == REPLAY && replay.on, brd = shown.mode == PM_BOARD;
    const vec3 eye = rp ? replay.eye : brd ? cam.eye : mcam.oldEye;
    if (under::run.on()) {
      Scene &o = snd.post.put();
      o = Scene();
      if (mode == PAUSE) o.master = .25f;
      under::noiseScene(o);
      snd.post.send();
      return;
    }
    ears.title = mode == TITLE;
    ears.hear(shown, eye,
              rp    ? replay.at - eye
              : brd ? yawDir(cam.yaw)
                    : mcam.oldAt - eye,
              rp, mode == PAUSE || photo.on || Chrome::panel.open, rp && replay.cur < replay.shots.size() ? replay.shots[replay.cur].speed : 1, [](int i) { return life.npc[i].look.fem; });
  }
  float wantRep = 0;
  void startReplay() {
    if (mode != REPLAY && hero.mode == PM_BOARD && sk8.st != SK_GROUND && sk8.st != SK_BAIL) return;
    if (mode != REPLAY) {
      const Moment *b = moments.best();
      again = b && b->id == clip.id;
      clip = b ? *b : moments.ride();
    } else
      again = true;
    if (clip.beat.empty() && !clip.trick) return;
    variant = again ? variant + 1 : (int)replay.started + 1;
    W.hold = true;
    W.stream(recd.head(clip.trick ? clip.rec.t0 : clip.beat[0].t).pos, {0, 0, 0}, true);  // the place may have been left behind
    if (!replay.start(clip, variant)) {
      if (mode == REPLAY) endReplay();
      W.hold = false;
      return;
    }
    if (mode != REPLAY) {
      liveTime = gTime;
      hour0 = gEnv.hour;
      rain0 = gEnv.rain;
      wet0 = gEnv.wet;
      fog0 = gEnv.fog;
    }
    mode = REPLAY;
    snd.play(SX_TAPE, .8f);
  }
  void endReplay() {
    replay.on = false;
    mode = PLAY;
    W.hold = false;
    gTime = liveTime;
    gEnv.hour = Env::nightHour(hour0);
    gEnv.rain = rain0;
    gEnv.wet = wet0;
    gEnv.fog = fog0;
    for (auto &q : R.rip) q.w = 0;
    fx.step(cur, 1e-4f);
    snd.play(SX_TAPE, .5f, 0, 1.2f);
    acc = 0;
    hud.t = 0;
  }
  // Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
  void menu(float dt) {
    if (transitReboot) {
      transitFade += dt;
      if (transitFade >= .52f) front.quit = true;
      memset(in.hit,0,sizeof in.hit);
      return;
    }
    transitArrival = std::max(0.f,transitArrival-dt);
    if (mode == TITLE && !saves.off && saves.held.city == transitHome && Campaign::request) {
      Campaign::request=0;
      const bool fresh = saves.held.arrival == 2 && transitHome;
      if (fresh) saves.anew(); else saves.resume();
      transitArrival = saves.held.arrival==1?.81f:0.f;
      saves.held.arrival = 0;
      front.leave();
      mode = PLAY;

      saves.due = .25f;  // clear the consumed crossing only after a successful arrival
      acc = DT;
      in = Input();
      return;
    }
    auto pressed = [&](Key k) {
      bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };  // consumed here, so a frame without a sim tick cannot toggle twice
    if(mode!=PLAY||photo.on||visitHall.active()||under::run.on())LC::sms.sleep();
    if (mode != PLAY) photo.on = false;
    bool compose = in.hit[K_CAM] && in.down[K_MANUAL];
    if (photo.on) {
      if (compose || in.hit[K_PAUSE]) {
        photo.on = false;
        memset(in.hit, 0, sizeof in.hit);
        in.mx = in.my = 0;
      }
      return;
    }
    if (mode == PLAY && compose && shown.mode == PM_CAR && shown.veh >= 0 && shown.veh_[shown.veh].kind >= 0 && !hero.dead && !hero.busted) {
      photo = CarPhoto();
      photo.on = true;
      photo.preset(shown.veh_[shown.veh], 0);
      memset(in.hit, 0, sizeof in.hit);
      in.mx = in.my = 0;
      return;
    }
    front.apply(dt);
    if(mode==PLAY&&visitHall.active()){
      if(pressed(K_PAUSE)){mode=PAUSE;front.openPause();}
      else if(pressed(K_METHOD)&&!visitHall.activity.live()){mode=PAUSE;front.openMap(true);}
      return;
    }
    if (mode == PLAY && under::run.on()) {
      if (IFone::phone.active()) IFone::phone.frame(in, dt, false);  // whatever he had in his hand at the gate goes back into the pocket
      if (pressed(K_MUSIC)) snd.button();
      pressed(K_FULL);
      if (!under::me.frozen && pressed(K_PAUSE)) {  // the shop and the pay slip want the key for themselves
        mode = PAUSE;
        front.openPause();
      }
      return;
    }
    if(mode==PLAY&&Raceway::active()){
      Raceway::filter(in);LC::sms.sleep();
      if(pressed(K_PAUSE)){mode=PAUSE;front.openPause();}
      if(pressed(K_CAM)||pressed(K_EYES)){cam.mode=(cam.mode+1)%3;mcam.mode=(mcam.mode+1)%3;}
      if(pressed(K_MUSIC))snd.button();
      return;
    }
    if(mode==PLAY&&NW::active()&&NW::launchInput(in))return;
    if(mode==PLAY&&!NW::active()&&!transitReboot&&transitArrival<=0)LC::sms.input(in,dt);
    if(!NW::active())IFone::phone.frame(in, dt, mode == PLAY && hero.mode!=PM_JET && !missions.talking() && !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL && !under::goingDown());
    if(mode==PLAY&&!NW::active()&&(NW::request||(!IFone::phone.active()&&NW::joining))&&NW::launchInput(in))return;
    if((IFone::garageRequested||UL::link!=UL::NONE)&&mode==PLAY){
      auto what=UL::link;UL::link=UL::NONE;
      IFone::garageRequested=false;
      auto &p=IFone::phone;p.release();p.raised=false;p.motion=0;LC::page=0;
      IFone::events.clear();LC::sms.sleep();in=Input();
      if(what!=UL::NONE)UL::dispatch(what);else UL::openMenu(UL::HUB);
      return;
    }
    if (IFone::phone.active()) return;
    if (mode == TITLE || mode == PAUSE) {
      if (front.steer(in, dt) == Front::RESUME) {
        if (mode == TITLE) in = Input();
        if (mode == TITLE) {
          front.leave();
          acc = DT;
        }
        mode = PLAY;
      }
      memset(in.hit, 0, sizeof in.hit);
      return;
    }  // the title, the pause menu and the big map
    const bool stunt = in.down[K_OLLIE] || (hero.mode == PM_BOARD ? sk8.st != SK_GROUND || sk8.charging
                                                                  : hero.mode == PM_BIKE && hero.veh >= 0 && gBikes[hero.veh].mode != BM_ROLL);
    if (mode == PLAY && in.hit[K_METHOD] && !in.padTrick && !stunt && !hero.dead && !hero.busted) {
      in.hit[K_METHOD] = false;
      mode = PAUSE;
      front.openMap(true);
      return;
    }  // M is a grab in the air and the map everywhere else
    if(mode==PLAY && hero.mode==PM_JET){
      if(pressed(K_PAUSE)){ mode=PAUSE; front.openPause(); }
      else if(pressed(K_CAM)||pressed(K_EYES)) sortie.toggle();
      if(pressed(K_MUSIC)) snd.button();
      if(pressed(K_HELP)) sortie.help=!sortie.help;
      pressed(K_REPLAY); wantRep=0;
      return;
    }
    if(!NW::active()){
    if(mode==PLAY&&in.hit[K_ACT]&&UL::freeStreet()&&!UL::onTrial()){
      int site=Bay::find();
      if(site>=0||UL::siteByCar()>=0){
        LC::sms.sleep();in=Input();wantRep=0;
        if(site>=0)UL::enter(site);else UL::openMenu(UL::STOLEN);return;
      }
    }
    if(mode==PLAY&&Chrome::input(in)){
      LC::sms.sleep();wantRep=0;in.mx=in.my=0;memset(in.hit,0,sizeof in.hit);return;
    }
    if(mode==PLAY&&LC::interact(in)) {memset(in.hit,0,sizeof in.hit);return;}
    if(mode==PLAY&&in.hit[K_ACT]&&PublicVisit::find()>=0&&LC::canVisit(PublicVisit::find())&&!localBlock(true)){
      visitHall.enter(PublicVisit::find());wantRep=0;
      memset(in.hit,0,sizeof in.hit);return;
    }
    if (mode == PLAY && in.hit[K_ACT] && transitNear() && !hero.dead && !hero.busted) {
      if (const char *why = transitBlock()) {
        gDash.say("ARCHIVE LINE",why,0xffc531,2.4f);
        // Keep the normal dismount / leave-car action available.
        if (hero.mode == PM_FOOT) in.hit[K_ACT] = false;
      } else {
        in.hit[K_ACT] = false;
        if (!saves.cross()) gDash.say("LINE CLOSED","Could not save your progress. Check storage and try again.",0xff5a4a,5);
        else snd.play(SX_TAPE,.48f,0,1.2f);
        return;
      }
    }
    if (mode == PLAY && !LC::mission && in.hit[K_ACT] && !under::run.on() && !hero.dead && !hero.busted && !missions.talking() && missions.cur < 0) {
      const int r = drugs.worldAct();
      if (r) {
        in.hit[K_ACT] = false;
        saves.due = .25f;
        if (r == 2) {
          mode = PAUSE;
          front.openPause();
          front.go(Front::HUSTLE);
          front.hustleTab = Front::HT_MARKET;
          front.hustleSel = 0;
          return;
        }
      }
    }
    }else {in.hit[K_REPLAY]=false;wantRep=0;}
    if (pressed(K_MUSIC)) snd.button();
    if (pressed(K_HELP)) hud.help = !hud.help;
    pressed(K_FULL);
    bool cam_ = pressed(K_CAM), pause = pressed(K_PAUSE), rep = pressed(K_REPLAY);
    if (mode == REPLAY) {
      if (pause || in.hit[K_OLLIE] || in.hit[K_OK] || in.hit[K_ENTER]) {
        endReplay();
        in.down[K_OLLIE] = false;
        memset(in.hit, 0, sizeof in.hit);
      } else if (cam_ || rep)
        startReplay();
    } else if (pause && mode == PLAY) {
      mode = PAUSE;
      front.openPause();
    } else if (mode == PLAY && rep) {
      startReplay();
      if (mode != REPLAY) wantRep = 1.8f;
    } else if (mode == PLAY) {
      const bool foot = hero.mode == PM_FOOT && !hero.dead && !hero.busted && !missions.talking();
      if (foot && pressed(K_EYES)) {
        optics.requested = !optics.requested;
        hud.say(optics.requested ? "FIRST PERSON" : "THIRD PERSON", IC_TAPE);
      } else if (cam_ && foot && !optics.requested && mcam.mode==0) {
        optics.requested=true;
        hud.say("FIRST PERSON", IC_TAPE);
      } else if (cam_) {
        if (foot) optics.requested=false;
        cam.mode = (cam.mode + 1) % 3;
        mcam.mode = (mcam.mode + 1) % 3;
      }
    }



    if (mode == PLAY && wantRep > 0) {
      wantRep -= dt;
      if (hero.mode != PM_BOARD || (sk8.st == SK_GROUND && sk8.landT > .35f)) {
        wantRep = 0;
        startReplay();
      }
    }  // Z in the air is kept until the landing
  }
  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.

// Interior and flight cameras do not use Hud::live. Read from the same
// authoritative queue without advancing its playhead on a redraw.
static void radioText(GLuint fb,int w,int h,float y){
  if(!speechBus::front()||LC::scene)return;
  auto &l=gDash.line.front();
  ink.begin(fb,w,h);
  float width=std::min(780.f,ink.W-70),x=ink.W*.5f,base=ink.H*y;
  auto lines=ink.wrap(FN_BODY,19,l.text,width-36);
  float high=35.f+23.f*lines.size();
  ink.box(x-width*.5f,base-high,width,high,5,Ink::C(0x051428,.89f));
  ink.text(FN_CAPS,14,x,base-high+16,Ink::C(l.who=="DEX"?0x6dfff6:0xffcf73),l.who,0);
  int j=0;
  for(auto &t:lines)ink.fit(FN_BODY,19,x,base-high+38+23*j++,Ink::C(0xf5f2e7),t,width-32,0);
  ink.flush();
}
  View openingFrame(float dt){
    if(mode==PLAY&&in.hit[K_PAUSE]){
      mode=PAUSE;front.openPause();LC::skip=0;
    }
    bool running=mode==PLAY&&!transitReboot&&!front.quit;
    if(running&&LC::rollOpening(in,dt)){
      in=Input();acc=0;wantRep=0;
      tick(false);prev=shown=cur;
      View v=mcam.update(shown,dt);v.fade=0;
      return v;
    }
    in.mx=in.my=0;in.any=false;memset(in.hit,0,sizeof in.hit);
    auto v=LC::openingCamera(LC::openingBeat,LC::openingU,LC::openingTime);
    bool cut=LC::openingShot!=v.shot;LC::openingShot=v.shot;
    front.focus=flat(v.eye)+norm(flat(v.at-v.eye))*18;
    W.stream(front.focus,{},cut);
    gEnv.hour=21.3f;gEnv.wet=.85f;gEnv.fog=.022f;
    gEnv.rain=LC::openingBeat>=2&&LC::openingBeat<10?0.f:.118f;
    if(running){
      // Traffic and the street crowd advance at the camera. The player
      // and the story clock remain outside the simulation until handoff.
      mode=TITLE;acc=std::min(acc+dt,8.*DT);
      while(acc>=DT*.999){tick(false);acc-=DT;}
      mode=PLAY;
    }
    shown=cur;
    LC::openingStage(shown,v,LC::openingBeat);
    return v;
  }


  View advance(float dt, bool fixed = false) {
    auto v=advanceCity(dt,fixed);
    if(NW::interior()||NW::screen)return v;
    if(NW::active()&&mode==PLAY&&!photo.on)NW::Stop::frame(v,dt);
    NW::lastView=v;
    if(mode==TITLE||Raceway::active()||UL::scene>=0||LC::scene||LC::opening||Bay::room>=0||under::run.on()||
       visitHall.active()||IFone::phone.active()||Chrome::panel.open||UL::menu.page||hero.dead||hero.busted)
      NightRadio::step(false,0,false,false);
    if(UL::scene>=0)return v;
    if(mode==PLAY&&!UL::menu.page&&Bay::room<0)UL::lastView=v;
    bool done=mode==TITLE||front.quit||transitReboot||hero.dead||hero.busted||
              (under::run.on()&&(under::run.phase==under::DEAD||under::run.phase==under::UP));
    if(done){
      if(speechBus::front()||speechBus::live||speechBus::sceneAudio)speechBus::clear();
    }else{
      speechBus::freeze(mode!=PLAY||photo.on||IFone::phone.active()||Chrome::panel.open);
      speechBus::tick(dt);
      speechBus::sample(dt);
    }
    if(mode==PLAY&&!Chrome::panel.open)Chrome::panel.camera=v;
    return v;
  }
  View advanceCity(float dt, bool fixed) {
    View v;
    bool was = mode == REPLAY;
    if(mode==PLAY)rapid.fade=std::max(0.f,rapid.fade-dt);
    if(mode==PLAY&&(NW::screen||NW::interior())){
      if(NW::screen)NW::keyScreen(in);
      else if(NW::scene>=0)NW::runFilm(in,dt);
      else NW::roomInput(in,dt);
      memset(in.hit,0,sizeof in.hit);in.mx=in.my=0;acc=0;
      if(NW::interior())return NW::camera();
      if(NW::screen)return NW::lastView;
      in=Input{};acc=DT;
    }
    if(mode==PLAY&&LC::opening)return openingFrame(dt);
    if(mode==PLAY)LC::openingFade=std::max(0.f,LC::openingFade-dt);
    if(mode==PLAY&&LC::scene) {
      if(IFone::phone.active()){
        IFone::phone.frame(in,dt,false);acc=0;
        return LC::camera();
      }
      if(!visitHall.active())shown.t+=dt;
      LC::readScene(in,dt); in.mx=in.my=0; in.any=false;memset(in.hit,0,sizeof in.hit);acc=0;
      return LC::camera();
    }
    if(mode==PLAY&&UL::after>=0){
      int n=UL::after;UL::after=-1;
      W.stream(Bay::door(0),{},true);player.toFoot(Bay::door(0),PI*.5f);
      Bay::enter(0);UL::roll(n);
    }
    if(mode==PLAY&&(UL::menu.page||Bay::room>=0)){
      if(UL::scene>=0){
        if(in.hit[K_PAUSE]){mode=PAUSE;front.openPause();LCVoice::pause(true);}
        auto view=UL::storyView(in,mode==PLAY?dt:0);
        memset(in.hit,0,sizeof in.hit);in.mx=in.my=0;acc=0;return view;
      }
      if(UL::menu.page)UL::input(in,dt);
      else if(in.hit[K_PAUSE]){mode=PAUSE;front.openPause();}
      else{
        float gain=MouseSpeed::turn(front.speed);
        Bay::tick(in,in.mx*gain,in.my*(front.invert?-gain:gain),dt);
      }
      in.mx=in.my=0;in.any=false;memset(in.hit,0,sizeof in.hit);acc=0;
      if(!Raceway::active())saves.step(dt);
      if(UL::menu.page)return UL::menuView(dt);
      if(Bay::room>=0)return Bay::view();
      acc=DT;
    }
    if(mode!=PLAY)Chrome::panel.open=false;
    if(Chrome::panel.open){
      Chrome::panel.handle(in,dt);memset(in.hit,0,sizeof in.hit);
      in.any=false;in.mx=in.my=0;acc=0;
      if(Chrome::panel.operating())return Chrome::Operation{}.camera();
      return Chrome::panel.camera;
    }
    if(Bay::room<0||mode!=PLAY)menu(dt);
    if(NW::interior()||NW::screen){acc=0;return NW::interior()?NW::camera():NW::lastView;}
    if(UL::menu.page)return UL::menuView(dt);
    if(Bay::room>=0){if(mode==PLAY&&UL::scene>=0)LCVoice::pause(false);acc=0;return Bay::view();}
    if(Chrome::panel.open){acc=0;return Chrome::panel.camera;}
    if(LC::opening)return openingFrame(dt);
    if(mode==PLAY&&LC::scene)return LC::camera();
    if(rapid.arrived){
      rapid.arrived=false;visitHall.id=-1;visitHall.guests.clear();
      in=Input();acc=DT;wantRep=0;
    }
    if(visitHall.active()){
      if(mode==PLAY){
        float gain=MouseSpeed::turn(front.speed);
        visitHall.tick(in,in.mx*gain,in.my*(front.invert?-gain:gain),dt);
        LC::inside(dt);
        saves.step(dt);
      }
      in.mx=in.my=0;in.any=false;memset(in.hit,0,sizeof in.hit);
      if(visitHall.active())return visitHall.view();
      acc=DT;
    }
    if (photo.on) {
      v = photo.view(shown.veh_[shown.veh], shown.veh, in, dt);
      memset(in.hit, 0, sizeof in.hit);
      in.any = false;
      in.mx = in.my = 0;
      return v;
    }
    if (mode == REPLAY) {
      float sdt = 0;
      if (!replay.step(dt, sdt))
        endReplay();
      else {
        shown = replay.snap;
        gTime = shown.t;
        gEnv.hour = Env::nightHour(shown.hour);
        const auto &x = recd.extra((long)replay.t);
        gEnv.rain = x.rain;
        gEnv.wet = x.wet;
        gEnv.fog = x.fog;
        W.stream(shown.pos, {0, 0, 0});
        fx.step(shown, sdt);
        v = replay.view();
      }
    }
    if (mode != REPLAY) {
      if (mode == PLAY) {
        const float g = MouseSpeed::turn(front.speed), turn = in.mx * g, tilt = in.my * (front.invert ? -g : g);
        if (!under::run.on()) {
          if(hero.mode==PM_JET) sortie.look(turn,tilt,dt);
          else if (hero.mode != PM_BOARD && !missions.talking()) mcam.look(turn, tilt);  // else the camera looks after itself
        } else if (const float k = gReach * ink.H / std::max(1, ink.ph); !under::hudMouse(in.mx * k, in.my * k))
          under::look(turn, tilt);
      }
      if (transitReboot) acc = 0;
      else if (mode != PAUSE && !was) {
        if(mode==PLAY&&!under::run.on())Chrome::panel.age(dt);
        const bool warp=mode==PLAY&&Chrome::rig.slow>0&&Chrome::allowed();
        acc+=dt*(warp?.38f:1.f);
      }
      int n = 0;
      while (acc >= DT * .999 && n < 8) {
        tick(mode == PLAY && (under::run.on() || !IFone::phone.active()));
        if(NW::interior()||NW::screen){in=Input{};acc=0;return NW::interior()?NW::camera():NW::lastView;}
        acc -= DT;
        n++;
        memset(in.hit, 0, sizeof in.hit);
      }
      if (n == 8 || fixed) acc = 0;
      if (under::run.on()) {
        optics.live=false; optics.weapon=-1; optics.rear=optics.zoom=optics.low=0;
        v = under::view(mode == PAUSE ? 0 : dt, fixed ? 1.f : (float)(acc / DT));
        underMix = fixed ? 1.f : (float)(acc / DT);
        if (mode == PAUSE) memset(in.hit, 0, sizeof in.hit);
        in.any = false;
        in.mx = in.my = 0;
        saves.step(dt);
        return v;
      }
      mixSnap(shown, prev, cur, fixed ? 1.f : (float)(acc / DT));
      if (!front.shake) shown.shake = sk8.shake = 0;
      float cd = mode == PAUSE ? 0 : dt;
      const bool first = eyesAllowed() && shown.mode==PM_FOOT;
      if (!first && (optics.live || optics.weapon>=0)) {
        optics.live=false; optics.weapon=-1; optics.rear=optics.zoom=0;
        mcam.pitch=clampf(mcam.pitch,-.75f,1.25f);
        mcam.piv=shown.pos+vec3{0,1.52f,0}; mcam.blend=1; mcam.lift=0; mcam.seen=gTime;
        mcam.was=10+mcam.mode;
      }
      if (shown.jet>=0) {
        v=sortie.view(shown);
        mcam.oldEye=v.eye; mcam.oldAt=v.at;
      } else if (shown.mode == PM_BOARD) {
        v = cam.update(shown, sk8, cd, mode == TITLE);
        mcam.yaw = cam.yaw;
        mcam.init = true;
      } else {
        v = first ? mcam.streetView(shown,cd,in.down[K_AIM]) : mcam.update(shown, cd);
        cam.yaw = mcam.yaw;
      }
      if (mode == TITLE) v = front.fly(dt);
      if (mode == PLAY) {
        if(!NW::active())missions.film(v);
        IFone::phone.lens(v, shown);
        saves.step(dt);
      }
    }
    if (!(fine(v.eye) && fine(v.at) && fabsf(v.fov) < 4)) {
      cam = ChaseCam();
      mcam = ModeCam();
      cam.snapTo(cur);
      mcam.yaw = cam.yaw;
      v = View();
      v.at = hero.p + vec3{0, 1.2f, 0};
      v.eye = v.at + vec3{-3, 1, 0};
    }
    if (mode == REPLAY || mode == PAUSE) memset(in.hit, 0, sizeof in.hit);
    in.any = false;
    in.mx = in.my = 0;
    if (mode != REPLAY) W.stream(mode == TITLE ? front.focus : hero.p, hero.v);
    return v;
  }
  void frame(float dt, GLuint fb, int pw, int ph, float scale) {
    if (in.hit[K_PERF]) {
      in.hit[K_PERF] = false;  // a high-refresh frame may run no simulation ticks
      meter = FrameMeter{!meter.on};
    }
    dt = std::min(dt, .05f);
    // Where every picture takes a whole number of ticks it should show the last of them as it is: a blend with the one before holds back what the hands just did.
    if (const float n = dt / DT; n > .5f && fabsf(n - floorf(n + .5f)) < 1e-3f && mode == PLAY && !Chrome::rig.slow) acc += clampf((float)(DT * .96 - acc), 0, DT * .03f);
    View v = advance(dt);
    mix();
    draw(v, dt, fb, pw, ph, scale);
  }
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    if(v.clearLens)scale=R.detailScale(scale,pw,ph);
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    R.indoor = NW::interior()||Bay::room>=0||UL::showcase()||under::run.on()||visitHall.active()||Chrome::panel.operating();
    R.nearZ = (R.indoor || v.streetEyes) ? .045f : .16f;
    if (R.indoor) {
      R.statics.clear();
      R.glassy.clear();
      R.fades.clear();
      actors.clear();
      gShelf.clock++;
      gShelf.world = &actors;
      gActorView.begin(v);
      gLens = v.eye;
      gLensZoom = tanf(v.fov * .5f) / tanf(.5f) * R.coarse();
      gWatch = v.eye;
      if(NW::interior()){
        R.house();R.parts.clear();MB b(&actors);
        bool prior=gFacesNow;gFacesNow=true;gCast.begin(&actors);
        NW::renderSet(b,v,shown);
        gShelf.world=nullptr;gActorView.active=false;gCast.close();gFacesNow=prior;
        R.render(v,NW::scene>=0?vec3{0,1.1f,0}:NW::pos+vec3{0,1,0},fb,pw,ph);
        NW::overlay(fb,pw,ph);return;
      }
      if(Chrome::panel.operating()){
        R.house();R.parts.clear();MB b(&actors);
        Chrome::Operation op;
        bool prior=gFacesNow;gFacesNow=true;
        gWatch=op.sk.j[J_HEAD];gCast.begin(&actors);
        op.draw(b);
        gShelf.world=nullptr;gActorView.active=false;
        gCast.close();gFacesNow=prior;
        R.render(v,op.anchor,fb,pw,ph);
        op.titles(fb,pw,ph);
        return;
      }
      if(Bay::room>=0||UL::showcase()){
        R.house();R.parts.clear();MB b(&actors);gCast.begin(&actors);
        int realRoom=Bay::room;
        if(realRoom<0)Bay::room=1;
        Bay::draw(b,v,shown);
        Bay::room=realRoom;
        gShelf.world=nullptr;gActorView.active=false;gCast.close();
        R.render(v,Bay::pos+vec3{0,.86f,0},fb,pw,ph);
        if(mode!=PLAY)front.paint(false,false,shown,v,dt,fb,pw,ph);
        else if(UL::menu.page||UL::scene>=0)UL::titles(fb,pw,ph);
        else Bay::overlay(fb,pw,ph);
        return;
      }
      if(visitHall.active()){
        R.house();R.parts.clear();MB b(&actors);
        roomArt.draw(b,visitHall.time);
        gCast.begin(&actors);
        float streetTime=shown.t;
        shown.t=streetTime+visitHall.time;
        visitHall.people(b,v,shown);
        shown.t=streetTime;
        gShelf.world=nullptr;gActorView.active=false;
        gCast.close();
        R.render(v,visitHall.pos+vec3{0,.86f,0},fb,pw,ph);
        if(mode==PLAY){if(!LC::scene)visitHall.overlay(fb,pw,ph);LC::overlay(fb,pw,ph);radioText(fb,pw,ph,.34f);}
        else front.paint(false,false,shown,v,dt,fb,pw,ph);
        return;
      }
      under::draw(v, underMix, actors);
      gShelf.world = nullptr;
      gActorView.active = false;
      R.house();
      R.movers(actors);
      R.render(v, under::me.p + vec3{0, .8f, 0}, fb, pw, ph);
      if (mode == PLAY)
        {under::hudDraw(v, fb, pw, ph);radioText(fb,pw,ph,.31f);}
      else
        front.paint(false, false, shown, v, dt, fb, pw, ph);
      return;
    }
    W.draw(v.eye, norm(v.at - v.eye), clampf(tanf(v.fov * .5f) / .55f, .65f, 1.25f));
    R.house();
    R.startWalls(v);
    lanternLights(v.eye);
    Mesh &m = actors;
    m.clear();
    MB b(&m);
    const Snap &s = shown;
    Kit::westLive(b, v.eye);
    Kit::ndSkyline(b,v.eye,gTime);
    if((mode==PLAY||mode==PAUSE)&&!LC::opening&&!LC::scene){
      SkyLanes::draw(b,s,v);
      LightWalk::draw(b,s,v);
    }
    gShelf.clock++;
    gShelf.world = &m;
    gActorView.begin(v);
    gLens = v.eye;
    gLensZoom = tanf(v.fov * .5f) / tanf(.5f) * R.coarse();
    gWatch = s.flags & SNF_HIDE ? vec3{0, -1e6f, 0} : s.sk.j[J_HEAD];
    gCast.begin(&m);
    hangar.draw(b,s,v,mode!=REPLAY && sortie.inside);
    if(!NW::active())ChromeArt::draw(b,s,v);
    if(!NW::active()&&mode!=REPLAY&&!LC::opening&&!LC::scene)Bay::street(b,v,s.t);
    if(LC::streetClose())LC::streetActors(b,s,v);
    else if (!LC::opening && !v.streetEyes && s.jet<0) player.draw(b, s, v);
    havoc.draw(b, s, v);
    if (!LC::scene && !v.streetEyes && (s.flags & SNF_BOARD) && (s.mode == PM_BOARD || (len(s.boardP - v.eye) > .62f && len(v.eye - s.sk.j[J_HEAD]) > .42f)))
      R.inst(&life.boardMesh, mTrans(s.boardP) * mQuat(s.boardQ));
    if(LC::streetClose()){
      // Clear background extras from the reverse shot. Only this render is affected.
      for(auto &extra:shown.npc)if(extra.id>=0&&(len2(extra.p-v.eye)<6.25f||len2(extra.p-hero.p)<8.4f||len2(extra.p-LC::contact())<8.4f))extra.id=-1;
    }
    life.draw(b, s, v);
    police.draw(b, s, v);
    if(NW::active()||NW::joining)NW::drawStreet(b,s,v);
    drawRiders(b, s, v);
    cars.draw(s, v);
    if(mode!=REPLAY&&!LC::opening&&!LC::scene)responders.draw(b,s,v);
    traffic.drawSignals(b, v.eye);

    if(!LC::scene&&mode==PLAY&&!photo.on)Raceway::gateArt(b,s,v);
    if(!NW::active()&&!LC::scene)missions.draw(b, s, v);
    if(LC::opening){
      bool prior=gFacesNow;gFacesNow=true;
      LC::openingDraw(b,s,v,LC::openingBeat,LC::openingU,LC::openingTime);
      gFacesNow=prior;
    }else if(!NW::active())LC::draw(b,s,v);
    if(mode==PLAY && !LC::scene && !LC::opening)under::streetBrass();
    if(v.streetEyes) under::streetHands(b,v,s);
    if((mode==PLAY||mode==PAUSE)&&!LC::scene&&!LC::opening)ChromeArt::blades(b,s,v);
    under::cityDraw(b, v);
    gShelf.world = nullptr;
    gActorView.active = false;
    gCast.close();
    fx.emitQuads(v);
    auto &hand = IFone::phone;
    if (hand.active()) {
      R.render(v, s.pos + vec3{0, .8f, 0}, hand.stage.prepare(pw, ph), pw, ph);
      hand.present(fb, pw, ph);
      return;
    }
    hand.stage.expect(pw, ph);
    R.render(v, s.pos + vec3{0, .8f, 0}, fb, pw, ph);
    if(mode==PLAY&&NW::screen){NW::overlay(fb,pw,ph);return;}
    if(mode==PLAY&&UL::menu.page){UL::titles(fb,pw,ph);return;}
    if(mode==PLAY&&Chrome::panel.open){Chrome::terminal(fb,pw,ph);return;}
    if(mode==PLAY&&LC::opening){LC::openingTitles(fb,pw,ph);return;}
    if(mode==PLAY&&LC::scene){LC::overlay(fb,pw,ph);return;}
    if(mode==PLAY && s.jet>=0) { sortie.panel(s,v,dt,fb,pw,ph);radioText(fb,pw,ph,.88f); return; }
    if (photo.on)
      photo.paint(s.veh_[s.veh], fb, pw, ph);
    else
      front.paint(mode == PLAY, mode == REPLAY, s, v, dt, fb, pw, ph);
    if(mode==PLAY&&!photo.on&&(NW::active()||NW::joining)){
      NW::overlay(fb,pw,ph);if(NW::active())return;
    }
    if(mode==PLAY&&!photo.on){
      int door=PublicVisit::find();if(!LC::canVisit(door)||LC::nearHost())door=-1;
      if(rapid.fade>0||door>=0){
        ink.begin(fb,pw,ph);
        if(door>=0){
          int k=venues[door].type;
          auto why=localBlock(true);
          float x=ink.W*.5f,y=ink.H*.78f;
          ink.box(x-156,y-29,312,58,8,Ink::C(0x061124,.95f));
          ink.box(x-156,y-29,4,58,2,Ink::C(vTone[k]));
          ink.key(x-137,y,"E",16);
          ink.fit(FN_CAPS,16,x-94,y-10,Ink::C(clubList[door].accent),clubList[door].house,230);
          ink.fit(FN_BODY,14,x-94,y+11,Ink::C(0xf4f7ff),why?std::string(why):std::string("Enter   /   ")+clubList[door].name,233);
        }
        if(rapid.fade>0){
          float f=rapid.fade;
          if(!rapid.banner.empty()){
            Ink::Dim mask(ink,sat(f*3));
            float x=ink.W*.5f;
            ink.box(x-190,22,380,62,7,Ink::C(0x051526,.92f));
            ink.fit(FN_STEN,23,x,45,Ink::C(0xf3ffff),rapid.banner,342,0);
            ink.text(FN_CAPS,12,x,67,Ink::C(0x72ffd6),DS_NAME[districtAt(hero.p)],0);
          }
          ink.box(0,0,ink.W,ink.H,0,Ink::C(0x02091a,rapid.banner.empty()?sat(f*2.3f):smooth(1.65f,2.1f,f)));
        }
        ink.flush();
      }
    }
    if (mode == PLAY && !photo.on){ IFone::huntBanner(fb,pw,ph);
      if(Chrome::allowed()&&!hud.help&&!rapid.fade)Chrome::overlay(fb,pw,ph,v);
      if(!Raceway::active()&&!transitReboot&&transitArrival<=0)LC::sms.draw(fb,pw,ph,s,v,dt);
      LC::overlay(fb,pw,ph);
      if(!hud.help&&!rapid.fade){
        Raceway::guide(fb,pw,ph,s,v);
        if(UL::freeStreet()&&!UL::onTrial())Bay::streetHint(fb,pw,ph);

      }
      if(LC::openingFade>0){
        ink.begin(fb,pw,ph);ink.box(0,0,ink.W,ink.H,0,Ink::C(0x02040a,smooth(.0f,.6f,LC::openingFade)));ink.flush();
      }
    }
  }
};
static Game game;
static int hIssues=0,hCount=0;
static void checkLocation(const char* label,vec3 p){
  W.stream(p,{},true);
  vec3 q=onLand(p+vec3{0,.32f,0});
  bool in=p.x>=MAP_X0&&p.x<=MAP_X1&&p.z>=MAP_Z0&&p.z<=MAP_Z1;
  bool clear=Player::roomAt(q,!strcmp(label,"Garage")?missions.gift.i:-1),dry=waterY(p.x,p.z)<q.y+.3f;
  bool safe=in&&clear&&dry;
  hCount++;hIssues+=!safe;
  fprintf(stderr,"POINT %s %d %.2f %.2f %.2f %.2f %d %d %d %s\n",safe?"ok":"CHECK",districtAt(p),p.x,p.y,p.z,q.y,in,clear,dry,label);
}
static void hAudit(){
  for(int n=1;n<=21;n++)checkLocation(LC::ep[n].name,LC::host(n));
  checkLocation("Deck Book",LC::bookPoint());
  checkLocation("Kestrel",LCLine::jetPoint());
  checkLocation("Late Shift",LCLine::ramp());
  checkLocation("Belfry",LC::belfry);
  checkLocation("Travel",transitPoint());
  checkLocation("Arrival",transitPoint()+vec3{0,0,-1.2f});
  checkLocation("Home",SAFE.p);
  for(auto &s:under::stairs())checkLocation(under::stationName(s.stop),s.p);
  for(auto p:GANG_TURF_POS)checkLocation("Turf",p);
  checkJobs(checkLocation);
  auto target=HX_Water.p;
  hCount++;
  const bool wet=target.x>=MAP_X0&&target.x<=MAP_X1&&target.z>=MAP_Z0&&target.z<=MAP_Z1&&!halLand(target.x,target.z);
  hIssues+=!wet;
  fprintf(stderr,"FINALE %.2f %.2f water %d\n",target.x,target.z,int(wet));
  if(hCount!=381){fprintf(stderr,"Original survey changed: %d anchors\n",hCount);hIssues++;}
  for(int d=0;d<DS_COUNT;d++){
    const vec3 p=districtArrival(d);
    checkLocation(DS_NAME[d],p);
    if(districtAt(p)!=d || districtAt({hHub[d].x,0,hHub[d].y})!=d)++hIssues;
  }
  checkLocation("Old Tramway",{-924,CURB,226});
  checkLocation("Long Gallery",{-981,CURB,262});
  checkLocation("The Drip",{498,CURB,958});
  checkLocation("The Cut",{532,CURB,1011});
  if(hCount!=381+DS_COUNT+4)++hIssues;
  for(int d=0;d<DS_COUNT;d++){
    const auto station=HCPD::station(d),corner=HCPD::corner(d);
    checkLocation(station.name,station.p);
    checkLocation("HCPD corner",corner.p);
    bool ok=districtAt(station.p)==d&&districtAt(corner.p)==d&&
            gMap.nearest(station.bay,nullptr,{},false,3)>=0;
    for(float side:{-1.f,1.f}){
      for(auto p:{corner.p+vec3{side*2.2f,0,0},station.p+vec3{side*5,0,0}}){
        auto foot=onLand(p+vec3{0,.32f,0});
        ok&=fabsf(foot.y-CURB)<.17f && Player::roomAt(foot);
      }
    }
    if(!ok){fprintf(stderr,"HCPD forecourt or deployment failed in %s\n",DS_NAME[d]);++hIssues;}
  }
  if(hCount!=381+3*DS_COUNT+4)++hIssues;
  hIssues+=!gMap.halAudit(true);
  unsigned int service=0,turf=0,work=0;
  for(auto &s:under::stairs())service|=1u<<districtAt(s.p);
  for(auto p:GANG_TURF_POS)turf|=1u<<districtAt(p);
  for(auto &d:DEF)work|=1u<<districtAt(d.at);
  hIssues+=((service&turf&work)!=4095 || under::stairs().size()!=17);
  fprintf(stderr,"COVERAGE subway %03x turf %03x story %03x\n",service,turf,work);
  fprintf(stderr,"AUDIT %d issues in %d anchors\n",hIssues,hCount);
}

// ============================================================================
//      The program's icon: a cab with the G of the crate stencil on it, and
//      from 48 pixels up the red spray with '02. Drawn for this game, one
//      picture for each size, kept as PNG files, eight bytes to a number.
// ============================================================================
#if defined(_WIN32) || defined(__linux__)
#define ICON_16 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x1000000010000000, 0xfff31f0000000608, 0x414449f900000061, 0x41c57ff863da7854, 0x39afff45fb35ffe2, \
  0x18513fe1dd7ff8bc, 0xefe197a807a416a4, 0x27fcd8aeffe59b15, 0xfe6f3bfc32f48307, 0x59dc30ff8b05dfe1, 0x062b0a58445ff9a8, 0x77f865e905ab21c9, \
  0x8619a5c6323ff4c6, 0x1ff8693dfc33d5d1, 0x0cc30627c62b2319, 0x8a28c647feea8f7f, 0x35073f8661b0e4d1, 0x30f9d003646323ff, 0x030ff7f0c2cc6431, \
  0x2ecfec5d0e4d804e, 0x623c36c518c8ffc5, 0x647fdcbb7bf0cc30, 0xfffd33d5d016284c, 0xf6e3fb17190197fd, 0xb58fc33d5d0e4811, 0x7da7300cc129ff92, \
  0xf133e5498c0f70ff, 0xf4fe7c172067ffb0, 0xc95f7996e0e18199, 0xc8789535f6c419b1, 0xf707e3ef2ef2eaf4, 0x9b588ff7fee2117e, 0xf7fca560c779bcdf, \
  0xb39d001f67e8969e, 0x0000989cf843d207, 0x42ae444e45490000, 0x0000000000008260
#define ICON_20 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x1400000014000000, 0x1d898d0000000608, 0x414449350100000d, 0xff82006063da7854, 0x023870dffe7c1dd7, \
  0x3df8893ff881efc4, 0xd761b0060cd02f58, 0x154ffdb55ffe036c, 0xe3ab25dfe18b340c, 0xfd691677191ffc40, 0xd06a418bc2961117, 0x47f3f86262cc81f5, \
  0xbddc64065fefe193, 0xa6835600210303f0, 0xfc7fbfc31316640f, 0xb3407d7402c41218, 0xbc1918e81903fe98, 0xbd360191828e26dc, 0xee4d10bba0b6184c, \
  0x6497a6c6381166e5, 0x8989865e82610903, 0x98997994c0c7bc07, 0x683b140ff81b0148, 0x00e0ac5ec5401918, 0x2597a098c8726c63, 0x949963ca60a07e22, \
  0xd019ff3f948e0874, 0xb06a40b3613fb171, 0x353ff246b1f865e9, 0x8b34998252175631, 0x3c181899b3641918, 0xb3ff2e4d8831818e, 0x5fffc11926064ed5, \
  0x8ff4793c9e04a818, 0xdc3fdf3592b4ed61, 0x3cfcb93620739783, 0x909eace0a676f12f, 0xf7f894d72d274bed, 0xf55d527ffffd9789, 0xff2f976b8667d3e9, \
  0xcbdb6934d5f9368d, 0xbfec96b1ce5c004a, 0x4549000000007b82, 0x0000826042ae444e
#define ICON_24 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x1800000018000000, 0x3d77e00000000608, 0x4144497e010000f8, 0xff82806063da7854, 0xfb3c775fff3ded37, \
  0xff1c37fffbc386ff, 0xcd0066417a818793, 0xfff9819ffc1b8062, 0xaafff7fe2036db55, 0x6c5759a060ea7fdd, 0x0d62bffe3366419a, 0x5ee81a031f719ab4, \
  0x8209a501898c1ef0, 0xcffc63fffe0a8c60, 0x200ee5a2eff0cee8, 0xc248a584458e8ffe, 0xf7f0c4cd9900ccd8, 0x015260603310019f, 0xf2633bff66403336, \
  0x30f2892170c61b1f, 0x186c065feffff4cc, 0xff0c4cc30f2a901d, 0xfc9a01d186c15e80, 0xc039971828a22dcb, 0xe308c61b06ba0038, 0xb05b40ffa66164bf, \
  0xbffb8b8a80208c61, 0xa0220c0399718ac3, 0x4710e1104630d84d, 0xee1792384cc34797, 0x2f07dd25325a4864, 0xf8603eb131807056, 0x4e6a4c363fe143bd, \
  0x7004203ef10e65c6, 0xc5c36138607fc1c5, 0x1ccb8b520d9bc401, 0x0312d3fea5eb9f86, 0x39019896819ff07d, 0x12d4c707b87fbea2, 0x4cd94647f9e21267, \
  0x9c93031de6f3781c, 0xe1e4f0595a3bc310, 0xa4cde4a76b0cdfdd, 0xff92c2a2f880b076, 0x58ed36c10a44bd8b, 0x9073882db515e135, 0x59a97dd59de28038, \
  0xfe2414743762e681, 0xeffec76bbdc16b90, 0x2f888fb943e33f59, 0xc654f9af48005ccc, 0x49000000005e8cda, 0x00826042ae444e45
#define ICON_32 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x2000000020000000, 0x7a7a730000000608, 0x414449be010000f4, 0xff02406063da7854, 0xf6b8eebffec7da6f, \
  0xca9ffc40a7c70dff, 0xe80c1da06cd829f8, 0xecd7fff92b35ffe0, 0x183e9fff66bffe76, 0xaeff01dc3c959764, 0x7d3ff6c577f91cd8, 0x25592fef8861cdb1, \
  0x2cee1f1ffd6cbbfe, 0x0612452c222ffad6, 0x7f866ec82e6421e9, 0xb85c7ff100772d17, 0x008ee1cb649348b3, 0x7f866ec83667c5ea, 0x985c7ff1005fcde7, \
  0xbb20d99f1861cb5c, 0x25a06717fdfe1859, 0xdfc338ac9f1ff7f8, 0xa2be6c61f1ff26d3, 0x8ffff86166185a86, 0xbfda9087a2915f74, 0x457d58c3e3fe0c27, \
  0x08c8069818290f40, 0x00ee0300e0f47201, 0xd8c3e3feb4873f86, 0xf0d8b52e3c9080a2, 0xb5210147da422780, 0x06b187c7fcaaf67f, 0xc087c0f0c2d4152b, \
  0xeb4a61f1ff0a9def, 0x69ab2810b3e64202, 0x1e2953813030175d, 0xbd60ddb648c8125c, 0x3ffa59b5f867cc04, 0xf483d07a4c9edc21, 0xc6408dafc3366310, \
  0x0ffea4eb9f866200, 0x40fff246b1f86624, 0x1ee1fefbb8f40662, 0x0300c3133cb5a60a, 0x81a4add66a6e2126, 0x3309c93031de6f37, 0xf778793c07281bbc, \
  0x19e86b25e9dac337, 0x4cede23e7972c8e7, 0xfa9ece17213d99c1, 0x317dfc289bdf6f4d, 0x7a7c22704acbcb69, 0x66e93f9fcff66f79, 0x1f850b063fdb1739, \
  0xf5ef9567eb1218be, 0x97f12f2eaa7b1230, 0x87ffc9d6f0f051da, 0x03322ae59efc2fb6, 0xb036df826d004ed9, 0x4900000000e7ad9b, 0x00826042ae444e45
#define ICON_40 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x2800000028000000, 0xb8fe8c0000000608, 0x414449560200006d, 0x14484196d5da7854, 0x043a09a73fc71851, \
  0x5907604928db1a81, 0xd0639b9bad120f22, 0x2ea75463a8208229, 0x043c148b1d8f621d, 0x41492618e8976812, 0x6c9ad22a5ed85106, 0x6cdd230a2cad61cc, \
  0xb2b337fbcced993d, 0xebed333b5fb0e691, 0xcfffcdf7987b1f83, 0x4c29ad11efb3fef7, 0x33d2c00d754c09eb, 0xa8a52217560e6fee, 0x7e4da7bf7a596ae1, \
  0x60f6775e137d1985, 0x68d76c25505db74a, 0xa3b339b571b6d037, 0x81487ee4c2ca6615, 0x663a0cbf4f3c3299, 0xd3cf09905330b747, 0xd244c527b55ef4ca, \
  0x71739e8e50fb1311, 0x47077bc20435d7d4, 0xf7b463a29c54f3cb, 0xab730c239449978b, 0xbd8c246f3d34324c, 0x5732c2394091844f, 0x725546245e29a382, \
  0xb3804beff43542d0, 0x7d08701ef8c485aa, 0x8381b59e725d4c82, 0x820254257d54509f, 0x84953eccfda5556d, 0xb8f39f6d11259808, 0x295fd98ab77c1c15, \
  0x6e4197aab3209bd5, 0x77316df8383899d9, 0x18af83fe3f3eb95d, 0x654fb33f69543301, 0xecfbcaac8f41391e, 0xf5114b37c1c13b07, 0x0a9067d2827e9095, \
  0xae19b7d8438076f7, 0xea35793c4609f06e, 0x559790a911e82aa3, 0xef8bbb5de123e906, 0x72e08ddb8fd2ea62, 0x1bf8ef79ecf054e9, 0x33719900d5be5a4d, \
  0x43320d41f7d77248, 0xaa0feeff2964e5eb, 0xdda949837c914eb5, 0x4a40b72e614da42c, 0x87d3f06ac82d2d53, 0x35646f05b62505b7, 0x9ef46e9e71ff38b8, \
  0xfc41f1496738b13c, 0xdd70fe70d349bcfe, 0xc8ccf5dafa78e501, 0x8677183bd36caccd, 0xcf15f8b0faf9dc2f, 0x1642cd9d3dd97d8c, 0x3b9f90da58f5cd73, \
  0xdf5f6ceb705972b6, 0xd0c8e8db607771b2, 0x81a94bfbd538e3ac, 0xd5dacff6faa7b937, 0x99f2f068bbac2a71, 0xb15dcec9b113478b, 0xece0cea226a3737c, \
  0x1fdf6c347b18e7fb, 0xb5e9eb687d2df2ba, 0x813bb3bc41027e7e, 0x4900000000d24665, 0x00826042ae444e45
#define ICON_48 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x3000000030000000, 0xf902570000000608, 0x414449dd06000087, 0x5550095addda7854, 0xab1ad465c5fe1855, \
  0x944d914c0fedf0d1, 0xa52d1d4753db1e5d, 0xb714b4b71c932a65, 0x4911d1872c51cd09, 0xd40b725116c9dcd1, 0x7318a99b52adcd02, 0x4b082832474d1248, \
  0xb9d7ef7780b64406, 0x1e03df7067b3c9e7, 0xdff3dce6f99fed3c, 0x7ffffcf7fdf39ff3, 0xd18ae08cd440bbee, 0x266367e097a35717, 0xcc50938066288eae, \
  0x5b22712c5c6cfc39, 0x96b8d5713d8d5f82, 0x8a718180f0189819, 0xb5fc9e6f7604035e, 0x0f01957d12b8a188, 0x9adfca397172a236, 0x602c8fc823df9e7c, \
  0xddef9ae24050f037, 0x989ef0d97080e2c3, 0x5ac47e420987811f, 0x327f106614bfd3f3, 0xbc724390e14fe208, 0x3cd21bb555f5fa17, 0xc3f901060fb2d6b6, \
  0x19e6203868b849c3, 0xbe421dbdcb2d8720, 0x4207b4d6b67cd209, 0x145e863f891a585e, 0xcbccb2d84b470e2f, 0xd6e579b04e2de4a1, 0xdc86e62439a10fb5, \
  0x26f9047425a04e66, 0x2c6ef718176badc8, 0x5fed229c80231e0d, 0x24bc893a246eb1f7, 0xbf8d3a201bbb580e, 0xb60e4007ce16d643, 0x8f0b85ed6ca3b8e2, \
  0x6b611dc713d83943, 0x9b0728db64485c27, 0xdfa1e276b641dc71, 0x8cd839021dbe1201, 0xaeed6e8d1df61b63, 0xb528ca96196270c5, 0x9d31730cb13994b7, \
  0xc76b50856c1c82f3, 0x07210dce05b6d9cb, 0x80e62701c1ffdf84, 0x776b40e7f1c7f203, 0x8b5624096e105fe0, 0x39ed15a848837ee6, 0x35b28de7b0b24189, \
  0x92fea917adb7efe3, 0x7e44ea9c6261afc0, 0xc126e0d95433d62d, 0xda4959b0721dca74, 0xde4f018d5682fb60, 0x3724aa86e5dbadb3, 0x6e1d55eca3d7cc54, \
  0x6efd47a29d51ebc7, 0x5a5bf7e3a959dc37, 0x1cb60e41ba4f1a83, 0x29460d4f0eed8b68, 0x1d68d28f46b3b855, 0x7467cfe22df4424a, 0x78d41ae2df40fda8, \
  0x60da074d8194dd82, 0x15b56f74895fdc1b, 0x5f4cfd56b4fcafd1, 0x7253f5d0d4aa462d, 0x5069256e3548c49b, 0xe65ed3a35ab5a099, 0x485dfdcda1757b82, \
  0x515a1899f43415d1, 0x66575a052a328bdd, 0xd3f957ad252689a2, 0x4e89855a507abf98, 0xbed82d3d6f7d3355, 0x25655ba15faef283, 0x51ed2e7a5deb3ee4, \
  0xc6a45ca1245bd3ba, 0x39034c78de09bbc2, 0x43129d6cfc47f238, 0x705fa3d1c92082fd, 0x39996ff0db4de6dd, 0x5c5c503de9b875e3, 0xe6bc11e650e5fb82, \
  0x6a66ca3526cd42af, 0xc0ca88ca3c6a3f39, 0xb9dcc2a4186c0e91, 0x3473f77bbd99380b, 0xec77ae5abf1b8dc9, 0x1f8c22c2c2dbc9d8, 0xadada811f0888317, \
  0xf7d5ec4b0d5f3ae3, 0x0470721a964351f8, 0x58956b2615571f71, 0x89c27f77bb1a94fa, 0xf4663c21607ea6a4, 0x59f7d3d26362f0d3, 0x10d8e02f8998f13d, \
  0x8dfa2a2855aac60d, 0x9d68e6e286bdbceb, 0x1c1c82a67fd51f85, 0xd5035589429040e1, 0xe1bee7738d5dc378, 0x1999b788fcee7644, 0x87402f2151a31187, \
  0x835d5d575ce180c0, 0x665c6af5d3118370, 0x2d2d2fae3f6f48fa, 0xb162bc93c54ab445, 0x544611c0e4b4259a, 0x1f61c4e31dd34906, 0x0a3915106b79760d, \
  0x9c29c9bbc7cce673, 0xc343c922276f3bd4, 0xd7017ae0a7554949, 0xf987503d70188547, 0xa7dd720ffbfde9cc, 0xf2b63cc03f113307, 0x3efe073117ca256d, \
  0x176ca2bc242d84a4, 0x2e6bee7e44acd3f9, 0x6563a29875fc1793, 0xef1bb52527357131, 0x734f2793f13d203a, 0x18d9847063e3d3fd, 0x40641c15212da2c2, \
  0x935b8758279b006e, 0x18320732514aa895, 0xac4e7da930903b49, 0xc6168bf1aab1a81a, 0x83f583399edf5273, 0x8eb2b20731a6f7cd, 0xa15423cf09c4fd72, \
  0xa3f8ffde79ce4e42, 0x30f671f827624c34, 0x1799b25545a61fbe, 0x5132a06740aa7dd5, 0x4868468580a07169, 0xa528825252562704, 0x5de5e72259bdae39, \
  0x2fc7c470e090fae2, 0x050410b0ffbec4b5, 0xcc6385da9784f186, 0xa809d17601dd52f3, 0xa8d38ed275615f79, 0x08c22dc5e6493139, 0x54545492b89484e6, \
  0x324b73278027d7c0, 0xeadfee979f07b064, 0xa242e683fe37dbba, 0x481c5b6612cae32d, 0xd54b4ac24562d1f7, 0xfef27f9bcdeaca91, 0x8ac7b5db48a96db6, \
  0xb7bf1278e73399f0, 0xd231842ee6e20b71, 0x2ce8429d0f24e7c8, 0x5084e944aeb7ca07, 0x3ececf7d5813138b, 0x793c9bb256d39ff6, 0xbb832c964bb92f2a, \
  0xb239614c167e60db, 0x6e44cdc7d6046464, 0xba2e01705efc29ce, 0xbd7a101f59de54be, 0x049932f4be7a953a, 0x3eda574506d2bbf3, 0x26d69d32994d3667, \
  0x5e6eb469d8d8a3ad, 0x5fb9614aeca87d1c, 0x9d3b283449d8c6d3, 0x69ddd58fa3abf44e, 0xcd276fb8942e13d6, 0x5c5481cf2f20f408, 0xdf7ffb1ac5234bf4, \
  0x17ef164884d03b59, 0x59ad2a6c39786986, 0x6b5799afd2f8b443, 0x1a5e219d8838a636, 0xfac0e277cf5aba78, 0xae8f62623ef71712, 0xc7a72f2c4a71f79d, \
  0xb6e7b4899436885d, 0x0289dd14376c5540, 0xb4a5fb862f21767b, 0x412b7b4455c3a041, 0x550343437d3dc265, 0x493ec73bce5e5f16, 0x9ab8d2dda7a8ec2e, \
  0xd54548ccadbcf382, 0x76148d4dcb30270f, 0xdf6b2a75a767ec1e, 0xce2db3a5f546a01c, 0xbb378b71eb846d37, 0xb159de5af7d73d97, 0xab6e514d42681d33, \
  0x481d9daca9ee1be7, 0xab6e29b19072ffd6, 0x0bf65738ed681c33, 0x567dee937ec4e96d, 0xdf6f36dc2e2f2bb9, 0x73be98fac67dd59a, 0x25fecdb60fdce2e9, \
  0xc47f43f1ece81049, 0x4076559c9ded2a0e, 0xc33b3efa135bf076, 0x4f62d700f8f664f8, 0x96bc281dace4c29d, 0xb69d9b53d8be6f83, 0xc73416d794c1caea, \
  0xf29a1cc1c0b71ff5, 0x4549000000005774, 0x0000826042ae444e
#define ICON_64 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x4000000040000000, 0x7169aa0000000608, 0x41444962090000de, 0x1450095aedda7854, 0xb7765a84827e1a57, \
  0x80ccf4f74c302acc, 0x8515065c30078288, 0x788d573d644b08a8, 0xe3529a9623c1abac, 0xe35131bba2265319, 0x2823112945d8689a, 0x78964c2f1477ae58, \
  0x10789b23044118a0, 0xbdf7fe81ce40745d, 0x6430b7620e38d0d7, 0xebdefddd57d55e40, 0x77f7ffbfebefffbf, 0x9dc1fc8348d420cf, 0x09c8548c24f046e0, \
  0xd160211b8628c1ce, 0x8c14fde367063ea0, 0x4deb706dc901c228, 0xe395067211b43605, 0x1036830e106eb42d, 0xec808a0f67c8d24e, 0x29cc05b685bc7a81, \
  0x807501c4f9f23827, 0xae1e20f5c156821f, 0x39682dc209b6840f, 0x6226030fc02a6ae1, 0x90cfa9ff40d5e001, 0x6bf81806b3e10c0f, 0xc82aff564095e003, \
  0x2fdabf80144437ea, 0xb859cc052bc27715, 0x8f206afe0a0159fb, 0xfb00f02dd60e403b, 0x47f5cb6c40598c2e, 0xc82251f03e71023e, 0x303904095fcd1bec, \
  0x1725fa6411237927, 0x67c53df72fe23b84, 0xd9bbbe6eb15201be, 0xedf1c96be0228bc9, 0xa4bcff5e23a47025, 0x54b453d78f7f4816, 0x73cc9d49c2d6bbab, \
  0xf82bfc0238be8001, 0x9fe7752d052001cb, 0x4702bfc3e4ff5485, 0x606e8b2052c5b200, 0x6b78d19a3b6cff36, 0x0040ad000bb50010, 0x90a903a19358fab3, \
  0x45605356d25ab893, 0xd94b6d86e42a4bc3, 0x5da0176805da026a, 0x0bde9354005b5780, 0xd7f76196e65642a4, 0x096050d6a10af984, 0x043ad417aab9a095, \
  0x500224ad05955730, 0xa039390a907769f5, 0x75a17356c8bfe7a9, 0x402ed836f95680e4, 0x04ad968042ad00bb, 0x41a82aa80340229b, 0xcbc1507d463585d5, \
  0x0b72152d82e9852c, 0xe12f8b6a6f9ca681, 0x4308b8febab13e91, 0xf9554790babf6f5f, 0x480bb8faa9c5923c, 0xfb0cb6cccba5ac85, 0x12beca19c122a19d, \
  0x992ce03b1c58e4b6, 0x2c844b27863eaa13, 0x5884af6d4b689ba7, 0x374ab6f595820e77, 0xa885ee06a668a169, 0x68bfa404c6bf8ee1, 0x925543538e1e0696, \
  0xc81fa179a9feca16, 0xa6804721520b5470, 0x0717b52067b172da, 0xfdc0d0afd018e67f, 0x3e640f3f49069aa1, 0xc81fa8d3452aaf39, 0x34025908904f0470, \
  0xd4bd6703053f2d83, 0x157082adec1f4992, 0x60c058b00c8e1e0b, 0x8db07859bda58186, 0x6739fa50d50fe283, 0xc85483561c3207e2, 0xb78761056c25e012, \
  0x2bf825677d8150f6, 0x790c989ebee0c094, 0xc58c1c9ed3c10814, 0x18181c3cfb8ee111, 0xceb63097afb0b1cf, 0x761d329d4c6d454d, 0xb4819d4ea709d8ec, \
  0x53bb9e2bb8f4d3b4, 0x8640fd4c4f9282a7, 0x4bc0259089155843, 0x1dbc64a599d77ad8, 0x8f8723800ef3a095, 0x3504d8e863ab47c2, 0x73f4878f4663b74b, \
  0xe93ee83b5fee21e7, 0x2a6f77bf2055d65b, 0x9c5a023c1d0ed434, 0x871c7942c4de7e53, 0x38640fc4b7470573, 0xa701df8968a902a8, 0x2fcbe12a5408186b, \
  0x3f4f2f7e900912bf, 0xb75b72131bec7638, 0x6341663319f1d2c6, 0x161bb44067532fed, 0xb0e3f0c3fb819e20, 0x9c98dfe1909ca585, 0xd708fb270084b444, \
  0xbb7dbf1d4abcccc9, 0xd6ff3f21ddb59c00, 0x727204b85c2dc973, 0xd7052d168bc7886e, 0x3bec543c12101eae, 0x9a294e70e828e87c, 0xaa84e4562ec541c3, \
  0x9e4e24e61520b00e, 0x82c9ed484a0e6eeb, 0x64ebe7be3a2aeb9a, 0xf8041ce67b3ed0a3, 0xddeee0a3e1c887f7, 0x4f1c4cb4b4afb4bb, 0x1082b0854f044848, \
  0x97cbfed164ae57bb, 0x48a86abe9df1e932, 0x524e1488564e4464, 0x6e5a3593a9f6c661, 0xd1f3a42256ae8d6f, 0xa1a1465d2e97fd89, 0xf467e9fa7e99ffc2, \
  0x546dfd04d193dbf6, 0xda46fd7eb43be975, 0x2e2e2dba1bf7676f, 0xbdfa8d0dfcd66b46, 0x385384ff08d95215, 0xdd7a0949496dd03a, 0x639954077c7e570a, \
  0x654caa72d61e6a85, 0x0af1db011dcc2a40, 0x88a71389c2270b30, 0xf1ffb88e7a3a3477, 0x3289a19a8c616b47, 0x231c4dc6ad61df09, 0x5cfc6693ddc3d149, \
  0xfcbdbc76c4cc355f, 0xbf5faf8e9cbcbca1, 0x8b6e8a9441f73c41, 0x127260a65501663f, 0x293af8027cd53311, 0xfc7c4196138eaae1, 0x9832d178b065e2fe, \
  0x0998ec72489a693c, 0x615f3cf9c13741f0, 0xb3b2c749bdcdcd29, 0x979ce36c45f1e873, 0x6c373c453937b630, 0x047ef73da98870d8, 0x0892bf4167df8f07, \
  0xcd29988193930fb0, 0x5968ef0b0bbe7e4f, 0x1c1e9df4d611f3c8, 0x225171f8d8c8622d, 0x02082489c6a3d189, 0xb93c84f992498c9c, 0x8f47fd8a84866fd3, \
  0x54509d15d185a31c, 0x8058bbd141c7eddd, 0xc5c825648a805815, 0x0e2e601566cac99a, 0x55c63e390b0d28d7, 0x29631188ec9887df, 0x0d1c8c8822a2a289, \
  0x696198304c61b551, 0xe882dadac02d3fe8, 0x83817efec4eff9fc, 0xd5027770bd6bb960, 0x248aa0b9431578f0, 0xa41022dcd025ea4c, 0x021c7e05f00b1a7b, \
  0x4cd86e3644880602, 0x2d819630f1bac5ab, 0x9d3c62c0091ab65b, 0xac2e3ba013e3e237, 0x8a387de386ade3fe, 0x71ef9503c89ca1fb, 0x25c3aa725d414b02, \
  0x2e17772dd594b09d, 0x8759436ad7c7a45c, 0xb0ac747da4e4811f, 0xaf5ea112463a17f0, 0x6eb7023d1e8f7da7, 0xd060ba92d93f693d, 0x66fae128c9e021c0, \
  0x6e2f8ddf2a26bd05, 0xf8e0bc9a52afd021, 0x28ef16ed76bb9263, 0x3e9be0ab3b6601a9, 0x8f8e4bb94871236a, 0xccdc0225ce213f1f, 0x89c2a372b2b283cd, \
  0xca89ae12df738d54, 0x02bb6ca0858ef113, 0x10fce1e60c7e3693, 0x3489c4fe7442343a, 0x8f7bbddb5271d421, 0x7b33981af57abfd8, 0x7782af962b69481e, \
  0xb00a5db2a26b84c2, 0xadf0091ac6983c24, 0xefa7a3179018f097, 0x14498f16de3f8fec, 0xd909aff8282f1090, 0xf403feff61d36773, 0xa5b2c39f67c3710d, \
  0x2e5a1c3b8baba12b, 0xfe5664d30a310f5c, 0xce6af25e788356f8, 0x738c07ae0cb573f9, 0x09ed7374151702c1, 0x79293e084cd75959, 0x71eddcf49161e102, \
  0x435a7be3232fb4f1, 0xc5a38cefd2087790, 0x0aa5f895fdc7971b, 0x1738b59c08bae5f3, 0xa9fa4b1a83b67558, 0x323c8525a102bd2e, 0x8970f7e497e2f0d4, \
  0x89188ade8c7cabac, 0x33779c4968e36362, 0xdbddea09fb5bad1f, 0x5b3af340c85ee507, 0x2cf60e462e160fa1, 0x871ddddd1c3e1d1a, 0xd11db56fa295da56, \
  0xb213bdd0741b1739, 0x0f506c9c3ff1d5c6, 0x1550efc3fe4ca15b, 0x50114967b8a7e61a, 0x61717c0a16773887, 0xf2414d4fc0a387e4, 0x92c7c9623ebec681, \
  0x8de7d5d2c856b855, 0xb86f45afd339bd03, 0xee107e26bde9c940, 0x400a258a4560da68, 0x008254bdefbd2a40, 0xbc320e4f34c7254f, 0xf3e2fbe64654f91b, \
  0x5c9e17dc2f7cb970, 0x8263a8747ed06b49, 0x6afe259b7e75e295, 0xad08d6cee90e1efd, 0x6c8447072b23c07c, 0xd6203ad7b731c56d, 0x75906c6c06e343a6, \
  0xd6b2367a2ec81e8f, 0x05f0cec5d29c1a68, 0x2312c0f4edec19dd, 0x438c92aa270c2080, 0x802ed70f01979a50, 0x67f7504ee02319c2, 0x85c5c83844793aee, \
  0x4296cfbff846f913, 0x8be61fda8d8bede9, 0xfd3e9a6f25aebfc3, 0xf345f44aaff66171, 0x3e8caad1cc0c5523, 0xc50a9b392ed0939b, 0x7db25d3b34a09327, \
  0x3851b854637935c2, 0x680592c6725b6ca4, 0x7fead24bb1a9f9ce, 0x9d04c466236dad1c, 0x708de36a0175f03c, 0x20044d82635fd3fc, 0x6d7787b44b518fed, \
  0x4e239b7c6bedfa4e, 0x1a384894dc4e1d38, 0xd3eb391b4cfe3cff, 0x4d5c3e010c0313b1, 0x234e10b84f215b61, 0x11f9c4eb20986e67, 0xf10e4e290526730e, \
  0x787cacaae5e2fc54, 0xb7a3e200e7c59ae7, 0x71482a39f11553ab, 0x9801ffe38c68708a, 0x0082cc0718851f3b, 0xae444e4549000000, 0x0000000000826042
#define ICON_128 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x8000000080000000, 0x613ec30000000608, 0x414449ec150000cb, 0x1478795dedda7854, 0x7bce37debfafb655, \
  0x77bd5d2407bcdef3, 0x0213df640900b236, 0x8bec8881b706a2c8, 0x0c03022220e82a2c, 0x4459444a880a224b, 0x882302088b0841d9, 0x2e1b82110210a0a0, \
  0x1021312048492803, 0x554bd55dd53dde72, 0xbf7524bdbe93ba77, 0x3edce7baedc5a7ef, 0x618754f7397757e7, 0xbbe09fd672e050dc, 0x297079ecdbe1fbec, \
  0x232ecb2821c11d7b, 0xc02b46413d4b81a8, 0x2db4536722fb30d9, 0xb378ce6c4d6d18da, 0xe1e7a1d21a19f7c0, 0x1d27aacb2801f662, 0x3f6b3cda049e1905, \
  0x39e545108e7cca5c, 0x3af03a48eaca5fc7, 0x43219f04ec837c71, 0x9e89de977c3e411d, 0xce662e0bfeb34be3, 0x640b317035590b85, 0x81cfff916f3222f8, \
  0x270fa9fbb8bfd4b2, 0xc85c13f606ca2f82, 0xf38f720b4dbe06fc, 0x0937198b82f5a42f, 0xb83c9ca15f8640bb, 0x09e3e937fe73ad69, 0x9be21f8640091a9b, \
  0xce15ac3190b8068c, 0x2e97c4006d1900cf, 0x0610ee0953d2f82e, 0xaa6965f400368c81, 0xd2fbfb279c01d373, 0x010da3203584ebb4, 0x25dff9d8eb7c4a7d, \
  0x6953715a695377fe, 0xf76bac9cd217f83a, 0x009767df26bf0338, 0x464e1a31cda7cef7, 0xaf1fbcced8fa055b, 0xdc9e74dd5a973a68, 0x5c155a5ce2eda328, \
  0xccb29fd3c4abf98e, 0x99de0e2dbd3a1d1b, 0xa7f70a141a9e15db, 0x6a21110746312019, 0x8f9e0a34e941d8e8, 0x222064573ac5c912, 0xb2030b5ddc90d543, \
  0x34bed8674c7d300c, 0x7048e6d89a7eae06, 0x4f5fd3d4be5a5cef, 0x8de192a71fc09e00, 0x49d972a416105119, 0x773ac0e9148804d2, 0x15dec030cbf446c8, \
  0x4a494750fb29e031, 0xa9fe562d65885c1d, 0xdcaec2dd7ca53de3, 0x3c008278e72ee693, 0x205b5623262a7470, 0xf2495340205cfa01, 0x27d513402973a6fe, \
  0x629ddbb06e686112, 0xb1e0041a3eb58026, 0x20ea2f6da037496d, 0xc81b924afd6f373e, 0xe2012c7950b400b0, 0x48b9e0a439a96aba, 0x3eb10fa5a3ac4e91, \
  0x37247d19b4d02bbf, 0x389250307fe46940, 0x036cc1e26803fc98, 0x89d221173c146755, 0x01e8efce22753475, 0x97dc925013476db4, 0xa92ce9bf293677b9, \
  0x23823be9934584a0, 0x452720104f5e8d80, 0x938af71b476d3407, 0x4d9d35ef3fe430e6, 0x4eea3893f5f81a02, 0x800827b75ac01330, 0xda3f65a068aad7f8, \
  0x084749c54d33df40, 0x0219ee1b3e160680, 0xe84f3ac6e910894c, 0x00f3f65a0069edce, 0x271535942402108e, 0x40221ed5e8840d02, 0xe2374279d63748b8, \
  0x48ba4365a058c1ca, 0x9d3754274e9a6328, 0xda20fcbe3370ff21, 0x93dfa36008e00e63, 0x21b0d00bb4b9d804, 0x8012674d33df1075, 0xac0130f48ece5606, \
  0x0284c63300927bf5, 0x0340008e06d23b2d, 0xc393008e78870713, 0xef1ffa53ceb1fa45, 0x80420da4765a0063, 0x120f3a190181a078, 0x7f4a79d63f48b3a0, \
  0xa83691d96816924e, 0x2010ddb687b52011, 0x0e3af804c7ed4226, 0xd80259ed4c2a2068, 0xd0252ab40124f7e8, 0x8ca78023506d23b2, 0xee012df840040bef, \
  0xe7e349e0340b157d, 0xec9e758fd2261b3f, 0x76804c86d23b2d03, 0x613c06803d53804f, 0x176d62700c0321f4, 0xc3ac7e9118f3e3f8, 0x4a00433deafaf2cf, \
  0xfd13c025bf0da476, 0xe04807b065f74e0d, 0xb680681dd93804bf, 0x2317d0b28bae4fc1, 0x009d4bde1d7307d1, 0x5b804b7e1b48ec94, 0xdd43ca97dd3b469f, \
  0x82e497c025d80264, 0x2be3fbcfdc1ba802, 0x37d0052543200420, 0xa0132057c7f77fb8, 0x005297320be013dd, 0x32057c7f79fb8375, 0x1a03744e013dda01, \
  0x40af8fef3f706ea0, 0x40aef1c027bb4026, 0x15f1fde7ee0dd403, 0xcf8047b0c8021bb4, 0x7ea50027500d00bb, 0x3804f76804c837b7, 0xfa94009d40340516, \
  0x244026401320dedd, 0x0370ca44027d00d0, 0x1368068122cfc698, 0x2201081bdbbf5680, 0x1b86422013e80680, 0x9d401417251e34c0, 0x1d7c7f6aebd25e00, \
  0xee0df40340e10084, 0x34c1d7c7f6aebd1d, 0x5ee0dd401417211e, 0x00841d7c7f6aebd2, 0x7a3bdc1be806819d, 0x94fc6983af8fed5d, 0xaf497b837500505c, \
  0x0184021075f1fdab, 0xdabaf477b837d00d, 0x41722ff8d3075f1f, 0xf6aebd25ee0dd401, 0x284026401321d7c7, 0xabaf477b837d00d0, 0x05c9878d3075f1fd, \
  0xdabaf497b8375005, 0x00d0084021075f1f, 0xf1fdabaf477b837d, 0x500505c8878d3075, 0x7b1fdabaf497b837, 0xa0eb7ad7041453b8, 0x312ed4f7bb3a6ffc, \
  0x0847cb40f4a78dc0, 0xf706fa01a0608042, 0x1061f0d3fa575e8e, 0xe8832add41d48c54, 0xc7412570f40b5bb3, 0xb1cafb648346f6e1, 0xfcb404147eee7bc6, \
  0xdd401417241e34c4, 0x56ea7f4aebd25ee0, 0xfc97a69cde073818, 0xec18d7ea01a57ebc, 0x7361a0837bbb977e, 0x1500108211f2d010, 0xaebd1dee0df41fb8, \
  0x6365a00607f6e7f6, 0x00505c84fc698077, 0x1914ee7f69fb8375, 0x2bed43d0add45238, 0x3ac6bc08cb39b87a, 0xa37b776db1ef0cfc, 0x7bbbebb9ebe66a1e, \
  0x2113f16e0ddb3dc9, 0xbbdc1be83f720a00, 0x0d08aac1506299fd, 0x864f5fb3fa0eb364, 0x9862a0e87fe0e278, 0x39bf79856a66ae0e, 0xfadb5c75c315bde0, \
  0xf6f6d8d278a87ab5, 0x1fd7075dff541d7a, 0x0603ddcc4fc5b9d1, 0xfa7f66f004da01a0, 0x456b478ea38294a9, 0xc431ca87a75fa9fd, 0xaaa459bc3bcee989, \
  0x3d9df64e5abef7e1, 0x089f8b77a6d8687a, 0xde009f41fb905001, 0xd1c3804cd2b64feb, 0x93c2752b753fa11a, 0xe8d611094315134a, 0x029cad009927e2dc, \
  0xfae12b521e190932, 0x2d3cf28b6f1df4e3, 0x40113f6011d6ba47, 0x3ff9fd0be009d401, 0x75fc9d54d4c3f216, 0x412981ae11bc2d77, 0xd0c16475d1ea6e2a, \
  0xaad10c250ac90951, 0x85ac98dc0d48fde0, 0x01bf5aef856b1fbb, 0x804b7e2eca75a189, 0xbaf782fba71aedf2, 0xe9226b0b03b2bf5b, 0x3bd38c0d776cff39, \
  0xe83e19081375a7f7, 0x553550b47bbb86a3, 0x124e34f22a3dadcb, 0x04da0cdc7b1363e0, 0xbde0bee9dab962f8, 0xc9e30949d411d12d, 0xa7903aebe6068f50, \
  0xa51bae681ee8259e, 0xe4729016b209c153, 0x04c3510ccc0d28a6, 0x80b328118d11e722, 0x082cdba43dc51c8c, 0x1263dd2fa6ca8155, 0x3369b4c1078791e0, \
  0x55ff20a0d78295e0, 0x50b1e7bab1cf48c8, 0x0b55357992637c25, 0x12df8db59a697677, 0x2dfcbee9ca97af20, 0xeffa9c9b0e3a65bb, 0x89df9d1807842d78, \
  0x889c2c4e90deea40, 0xdb0538ed87143b31, 0x987b4a2109478eac, 0xa03e7e5ba4380fd7, 0xaf600ffdff7c2e7f, 0x11f7667a1070381c, 0x1a824ce164088fee, \
  0x3eeee61b673a272a, 0x706df444f00a12c2, 0x2eed41532c4e128e, 0xd9f73522adff48b5, 0x7cb3ce8d932d9ea0, 0xcefce4c1d7d1712a, 0x6bb025e2f1605d61, \
  0x06d0947436181ed7, 0x5ac29034dd83e5e7, 0x8783790491ed8acb, 0x2f69c5e17359ecc2, 0x1cc6ad060e8f63c3, 0x3bb484fae4208eb6, 0xf7faf9e39c7be645, \
  0x16f37996ce0fbed6, 0x50ecd42c0d32ed08, 0x73216c80ffa8b609, 0x4d7e4ed2daf01c35, 0xb1fa44a8c68b1e00, 0x212f4e259f72b5ae, 0xc47ce0b5089ae74f, \
  0xe8f47f8cad6b55ea, 0x383cb1e84b7fd267, 0xda2a2b4ebb53f87c, 0x12d4b11fc651510d, 0x6d369b354c5a27c7, 0xfb423be1614b5701, 0x8f304e549b662969, \
  0x23088f804d6d784c, 0xe912ad1804a3c028, 0x9d38b9c6c8773ac7, 0x5b93e0e72699d13c, 0xeb37747e322f5f5f, 0x9ca73acd76b1923f, 0x807bd3e84de6f376, \
  0x4e265a5a251c5b55, 0x768c338ff7e8567c, 0xcd3224d58b242ba9, 0x513b6b04c6e0ebc4, 0x1f58041b6d9a8023, 0xa5fdc6f1707a7c69, 0x641c1f0d24c7dcd0, \
  0xbeaf810da74d2d7c, 0x41555555a725dafa, 0x2cefa0ded73a6262, 0x4e0572b95cbe3049, 0xd9cfe173f0e33e9f, 0xca6da336c3415675, 0x04b64be6e3df8cf3, \
  0xf5982a20282e4bd8, 0x2c0083bbf46c012c, 0xc168171ac595ead9, 0x8c8be7e60b758c9d, 0x1c8e6d0b3f4fd3fe, 0x5f53a9ee4f45acf9, 0x9f2a97cab26e8719, \
  0x9e826909890e3b1f, 0x24976565003cfbfb, 0x6f4f773c7a331def, 0xdc7b3868472a12a5, 0x513b6255ba826b21, 0x620027ff576a4023, 0xb4a79b478e12b06a, \
  0xf6e1fe0c8b0f0783, 0xa1d37b2faf67dc9d, 0xed76b847e1f87f93, 0x2e1a7f8fc7cfdd9a, 0x27f97cbfaa28b85c, 0xc4bb5d9a27c4ab50, 0xf08a35c16d87a372, \
  0xefb55f6b79096d67, 0xff40d0151ecee627, 0x1fa4529460120f24, 0x3dc500e3172b5aeb, 0xd9ce13266e1850d4, 0xb93db933e9a5e5b6, 0x0523a1d0c42382bd, \
  0xc6efbc964e269319, 0xb30de44ff5921b8d, 0xcb7213308c2a883a, 0xb3f3fe435b926de6, 0xdb0d03472d716764, 0x1726ecee627e9295, 0xb004b3d2ae74f014, \
  0x55c6b064021adfd1, 0x185af1413c9aae79, 0x3a4964a6a5c88a6f, 0x552028dcfeaf77a8, 0x2b158ea490e4f93e, 0x64bdb6103ebd3a56, 0x1f193b43e6afc21d, \
  0x122750ed59de77b0, 0x1a89fb4896051b80, 0x3028049fea9bde01, 0x51164853a831f6c5, 0x29b9e00ed3248048, 0xdadabf0b849d2553, 0x36c2353535f5443f, \
  0x8ebc4493c244810f, 0x7f2c6f008a718c8a, 0x225d709a07cf684b, 0xb66d44bb9deae1fc, 0xbfdb7005356ed96e, 0x282e45d8043b6af1, 0x14a9180483d0b4a0, \
  0x3124e010d6bac7e9, 0x6cce21f81ab1b7f6, 0xf27d8c89361b0dec, 0xe74971f0381829e4, 0x51cddb42f3ccfb3d, 0x7a93af88a061e746, 0x4102ff3fcfcb2d7a, \
  0xa7e674c3ef2be306, 0xa8a8a80a79a46d7f, 0xacfb98b45fcbb514, 0x0b5b2d759839804b, 0x543502cd42543e77, 0x989da34add40d48c, 0xb0bb921282e4453b, \
  0x001296ee8d80239e, 0x8d6b87b189a3cff7, 0xce8b813f8b79cf4f, 0x9acc36f5bd6f2db6, 0xd43c3b7c81d24739, 0x14a719500e2a8cb1, 0xf4e4e5ea8bdbffdc, \
  0x98c58e12a3a9f735, 0xd4b4fb634a39c5c3, 0x17adc06678f6c96c, 0x64efc5cd6f7ad6d4, 0x4c4ece5a83dbf394, 0xcf14d56168129143, 0x2385eeb148e16010, \
  0xf82471885673275b, 0xb6cae2e2c4fcd626, 0xe67c56216a5eac60, 0x588e96bcc30ed0ac, 0x0b45954b04fcd9de, 0xf6e62eaefe72b15f, 0xdaa446a40ace2deb, \
  0x4fad8297f3e15a9a, 0x154a5909539eab2b, 0xc49d86989d9cd5c3, 0x8abd0599b5509460, 0xbac6eb108e16093e, 0xb55740f3a1c3ca96, 0xe3e3eb1955f4b4f0, \
  0xbd8c157e5f97e052, 0x9f67d8feae56f379, 0xde4126fd7eb11c8b, 0x11167c22c9d6b177, 0xf18886494f2fcbe2, 0xac442603eb474d33, 0xcf67b1d76f623d69, \
  0x1cabc436fdec8247, 0xac59a8589bdb86a5, 0x09544ece5977ba84, 0xacb008ffc53d5880, 0xe6ceb71d18e4ff33, 0xbf42ad030181ee84, 0x6f9bc472297c4e27, \
  0x7b8fe096c3cd10ac, 0x82b7d2e972db3ef1, 0x316a5c4ecd5d7dec, 0xd72fdfe8633bd872, 0x06b07cb7a1256078, 0x1579ac30bcdb78fe, 0xf586328c1883b009, \
  0x04aba746c013e966, 0x270c350649b853c0, 0xaf1aff673258fff3, 0x5b5ec129c0800815, 0xa38c6b55aaefd0a9, 0x3e3cfc009252a046, 0x7ababadb5158c472, \
  0x8a38fde1441e3641, 0x1f9d16f67eb69984, 0x38b3bd7bb4203bef, 0x679e503407b7e559, 0x959002452ed4175e, 0x085ba1606e546d21, 0x573ac4eb170c0245, \
  0xaadc186f06926064, 0xa1928efc738ac595, 0x78fd91e425d9117b, 0x6c0535243839a54f, 0x00229013c859b8dc, 0x5c3b0f03e0f3ed9f, 0x0105a67239372e40, \
  0x14b47150f98085ed, 0x51fca44931a108e9, 0x15029a82a41f5c0d, 0x02782c87f6e62767, 0x44a5953720295797, 0x28c64573ac3eb100, 0x5b004d2b2a566d8b, \
  0xb73fb84082a56df0, 0x09190417e55b8bdd, 0xdc073982a9244180, 0x309913b56d54270e, 0x2f5badd7fbc919e1, 0x439f3916a11853dc, 0xede7bf18c62a168a, \
  0x0b93b7b7313b46cd, 0xac0c221664f5620f, 0x700255c7a36009fb, 0xbe60d40e6b588f7f, 0xa437929bd004737f, 0x9496261101fc7aa2, 0xb4f4e89fe2cb10f4, \
  0x9e364d8b8d0e929e, 0xb4798d20fc9591e8, 0x4b030329a93ed3c1, 0x38bfb7694289f25c, 0xb32add40546fd405, 0x518785c8dbdb989d, 0xa610156365859eb5, \
  0xc0eb130e16110f73, 0x03d97adcb4c8d6ba, 0xb70ed98cf2f5f29f, 0x350c2d658a47ef63, 0x74dce1c96d87153a, 0xcb6bdaf224996c3c, 0x3dc2a5d5f57def24, \
  0x11a41f5eaa241d1b, 0xaf17c4b0042bc9d9, 0x29fb630b2270a028, 0x842c91090b1c4fa0, 0x4c8c922010af59eb, 0xc1c0504ff42c5149, 0x8fe0c4717e33e6ac, \
  0xcfb9fbcf4e4aa566, 0x63108ff596241eff, 0x11908658aa47bc5b, 0xf4f8900f7699c929, 0x0c196b264ec85c32, 0x8afb6403c1b9e164, 0xd523959eb706d1c0, \
  0x310c80556fd40262, 0x8d8600259aa9272a, 0x4f39c8423074051d, 0x1b8e045a6b1e5862, 0x83fd675eadb2413b, 0x85efbc979dcee757, 0x24a09ba17e725e17, \
  0xb7ea64f7d5a06fa3, 0x9b67cadc22190b90, 0x9854beb88b7ec025, 0x38da4d815884eb18, 0x07d3476ef4c60e1f, 0x6cff3a49173ffe62, 0x13cc1c48c9c88971, \
  0x80e21f7d7ecb93c0, 0xfeb09f73e7fc5587, 0x5c206361ec01329e, 0x307407c8217e6b4d, 0x9f737b32b2552b7c, 0xdf3d55c1b7cf90e3, 0xce6736a21db6fb6e, \
  0x1eec32938d339b14, 0x2d9891a303eee116, 0x5349e9e5474e8b84, 0xc020b40cae3f9904, 0x9a23151243217266, 0xa9f10982b9f0075f, 0x01e2103ef7b3dbd2, \
  0xdad310ce80c01bb8, 0x6d45ababab08f301, 0xb98aa61677982330, 0x34eb732f219e60a3, 0x16b700e0099477f3, 0x428ea20be00d3f35, 0xf9f6c7c3d83058c2, \
  0x86a5ed0b46040e44, 0xc674e8a6b45ddbd9, 0x402668109c2bd19f, 0x03eb07619040a6dd, 0x38fbe069e3965ae0, 0x6c3e1d868762772d, 0x484bb57c1eacddb4, \
  0x475d832373843335, 0x1d9471265f1b3991, 0xf57121447cc16aec, 0x4eb991d4c8efe69f, 0x98147e6ecf547d86, 0xaa4389306a073068, 0xa30bbf6fdbd07660, \
  0x019b61c499253d47, 0xd71f39b73eef77b4, 0xc1a4898cbd199908, 0x327ef8402f78dc2c, 0x7d9a690f6fc09c01, 0x5a232190c0279b85, 0xb673fdbf062428ec, \
  0xd17114763b023be0, 0x1371b8c1e7b3d9c8, 0x469300b947a1f721, 0x77f5a668fe24ce2d, 0xd5f52602e74af463, 0x2abe30835704ba3f, 0xe1a8bb3b0940323f, \
  0x9520f4c153c77897, 0x8e4f93caf65ea9d3, 0x77bb248fc4c07870, 0xff9d824204cee5ef, 0x179b075b6af86ceb, 0x41b630f74cf7d15b, 0xc61febf8f97d8026, \
  0x260461a1d3ad411c, 0xa2e5325f2c52b866, 0xdc03e3ffb6c1647a, 0x031e035382849867, 0x19e25c5935377d4b, 0x7a60abd08d80a600, 0x5e9261a986961ab0, \
  0x06b459f055833309, 0x99efa049efc4e8c6, 0xf2c7004cb54568ec, 0xe4f87b1d898be431, 0x084c413bfc1a320c, 0x3b9bb7347433dbcc, 0xfd7ca8e350773e77, \
  0x47d36f88d32e69f5, 0x6f83efb9a11f7c65, 0xc4d26ea1d141e322, 0xb6af70527646bec4, 0x475bf4436cf1bfe3, 0x659f8a0983ccf7c4, 0x22e015df1f273802, \
  0xde19ed2d17c6f17a, 0x29ac3b9a22217cea, 0xedf058df0dcf3929, 0xef79674a30269c1f, 0x42ac6a747fbca623, 0x4e23c7f010731fac, 0x006a3efd1a3c7775, \
  0xb4d4c88cb7ee57d7, 0x7d0259b5a4235221, 0xe009962c0b4a0ccf, 0xcb216ca6c1e9fcbc, 0x20921d536fff0135, 0x25cb59d1639785c5, 0xa87e606944b67832, \
  0xc6ac42e1aa45361a, 0x2d5dd7e741969fa9, 0x3fd4999efa2f4a75, 0x21c7c9ae009975f0, 0xf8192da5c265a0fa, 0x2fb5aa1b8e21879f, 0x4fdec3e130ea4f07, \
  0x07dacef9de0ab8c5, 0x0d869f7c1fcccf7d, 0xbd1e3e40b4026560, 0x56ed8025dad38e5e, 0x3c7c5cc88b3c1311, 0x392ba3b78f0e85a6, 0xe8ffa97029ac6e18, \
  0xf4b06599fc8f05f3, 0x7cbce0099728aeea, 0x4ab165fe8f8c557c, 0xb83371ce44bd17ee, 0x338ae9358fca2745, 0x5c8ac75b820a4ae9, 0x3ef8cbe19cfa0fb6, \
  0x61ff273802641b01, 0x26127c5532cd42d3, 0x3a24f255c286a694, 0xa71f6c04495b7a7e, 0xdb2e5beb7aad1111, 0x7fa3d660102e7d07, 0x09c0132b03b1deed, \
  0x9a46b4d7c60151f9, 0x1eb4d8fa2818d5f6, 0x4898ff9501159ab8, 0x84a440043a20e486, 0xf5fee6e1e7a2e540, 0xda9fcca809e53e50, 0x76ffee62f0b0fb02, \
  0x9911c56cb0cb2c65, 0x053a3bd5c7c9ae00, 0x7d39ae0e64550463, 0x5fca147a5b5b6b80, 0xdfcfed43d2570118, 0xc67cab2208f5ccae, 0x8ffbab78eca3f818, \
  0x34fbdcfccb6c66be, 0x97ad00993dc55a61, 0x0e5c6f541f72735f, 0x4036079b845fbf75, 0x277880dae067bcc5, 0x0e9340b8251a6f9c, 0xf184a5be01dd934e, \
  0x146987fe8ee59401, 0x2a918a9f7e3fe6f7, 0xf5b43b2739ccd7bb, 0x78bc42a26188f9f2, 0x9bd58b22e2ad587c, 0xc56aa18bb5aa84df, 0x821e63eff5c8233c, \
  0x4236075b874daf1b, 0x331f47fd2a21f16d, 0xd5f2fea369eacaf6, 0x1f275a01328d9dd1, 0xe34423423779fadf, 0xa235158fa7ffa57c, 0x69e3fe6b6547198f, \
  0xe4c6d009971c2f97, 0x4bce2eb60278be5f, 0x719b8c965b299c66, 0xbf2236c06c92fcab, 0x74dc64bed805daea, 0xb293ecf57bb295c6, 0xf75385edfc86db01, \
  0xcbd79b8248292d31, 0xd15df47ca9f90764, 0x2db6535a671f2fbb, 0x83b233a7f57f949f, 0x6d829ddf2ffe4cfc, 0x16b651dc602c27cb, 0x3b27515c292c7b0c, \
  0x6fd4567427e43fc8, 0xed4cb3b8c39c182b, 0x0dbb4eace8e7fcc3, 0x47ca6f907649b64a, 0xc57d17b4eeca8cdf, 0x383f49fe06732ad0, 0x83b2c8477374e025, \
  0x8c90c2c81d5f273c, 0xe5e553c61be8e380, 0xe514076646121d81, 0x41d95902ab960744, 0x5816e9cf368f961e, 0xc73fc0d66bb07c41, 0x67fe62f62f2cde32, \
  0x380f4c9e334ebf72, 0x8a6ecf7df81f1b9a, 0x295c55369fb3b2ca, 0x4bc368f94ad00995, 0xb45b68a6d09a4725, 0xfddf0eee6d1ada31, 0x64ae58e59d1cdf3f, \
  0x4e4549000000002b, 0x000000826042ae44
#define ICON_256 \
  0x0a1a0a0d474e5089, 0x524448490d000000, 0x0001000000010000, 0xa8725c0000000608, 0x4144493d2b000066, 0x5478077dedda7854, 0x73efffe7dcf6b755, \
  0x47ef77ee7deffdef, 0x4812348490a7a642, 0x904104def426a123, 0x822a220208202022, 0x220a2ba3f148a222, 0x45014441749a4d20, 0x2053f1011435288a, \
  0x5eff5944509250d4, 0xcfb3267399924c93, 0x861f79e7ed667df4, 0x3df7acebdace7324, 0x73817004d1adaebb, 0xce9c1db73a70d139, 0x779f622ee4ce1979, \
  0x1d70c2fc308f7fb1, 0x58c0ffc1020234ce, 0x645d18d291e4c4b4, 0x6b0c62da8db3d989, 0xce168e42fd9070a8, 0x716bbd1b9f8074e4, 0x55045814c546e9e2, \
  0x34686112a2a374e0, 0x250fd6ce1edbfd89, 0x5317fce44fe923c6, 0x0c731f672a707eca, 0x7c37cc4b03410810, 0xfe23e08ffecf7e06, 0x273017f1193539cf, \
  0x19b71c8210305214, 0x33fc4fd42720e60f, 0x2743d3376558f539, 0x2a23919b055b6410, 0x6ffc6f66b6e7e37c, 0x395c603c081321e9, 0x3f5b3fc4f8a5b0d3, \
  0x81010ab2f673f581, 0x0121c61dc60a5040, 0x29c364e1bffb5f89, 0x8100d66b11e73270, 0x270d93a1c8117040, 0x4ff90627ffb4e5c3, 0x23c3d1cfa331a6e5, \
  0x815b90e7042a3c10, 0x1474330bfcd07c4b, 0xde081181e83fab53, 0xb5c891c356e40110, 0x54e0c3b52fff22c0, 0xde08102038cced83, 0xe62c805ce31ae306, \
  0x100322e994c09fa9, 0x90efe1af211f0408, 0xcdfafdfdcfd13757, 0x7e081081e9b73199, 0xff21fe86c1c66dc1, 0x43d27f0198bd06c9, 0xa0d790078afc1020, \
  0x39107f579fc96faf, 0xa7fd412ea408409e, 0xecdd86d7afecd47d, 0x04021020403aa62f, 0xf26de768623c1a27, 0x08138727dd9bb0e7, 0x97a67ea270fb8901, \
  0x2eff9bd91375fd9a, 0x9380dc6808409939, 0xd87fe3ac9d3c9275, 0xba11040973902f85, 0xebff7ab1c3cff503, 0x040fedec95feb9c9, 0xfc8a7ace30104102, \
  0x4102040fa89f1e7d, 0xaccbf41cdd77202c, 0x441024ce48542ec2, 0x65c4272670bbbd44, 0x44e445fd44ebf801, 0xfb7b5d87205c4102, 0x04080414c397af1f, \
  0x130ac6ecbc80d882, 0x4f7563e3dbff447a, 0x041020402ece3e3f, 0x2fc3ff9a0053dd47, 0x0811a721f4eac700, 0xe3c7b13b9a7201ea, 0xdf7eb3b304cef563, \
  0x77a2c2a7167b0599, 0x6661a1e3e7cde192, 0x04d631219b246404, 0x057bd15484036691, 0xc42456feeb79f6bc, 0x8c355a1996bb2118, 0x62dd4183575aa782, \
  0x44e8da61d5fe95e0, 0x87503c285493faf8, 0x912b9e8b581a2548, 0x100c9ac0eecb1c08, 0x959f3e0b3fb3b82c, 0xe169ba858e9ec302, 0x02c7304ebc19d060, \
  0xdc88abecbfb367c0, 0x99ac1c5fb97808ac, 0x14c10da9bf970291, 0x15385bb2f202a233, 0xe388eed5fb14a600, 0x36d0892bc661d3eb, 0xd800a224c8203237, \
  0x4d41fcd8488365a3, 0x23272ecea3405a22, 0xf8ad40004c3959ff, 0x90111bab341a6561, 0xd5023d670008b204, 0x58993e198a66447e, 0xd68e0322471cd403, \
  0x22eeac7fef3c72cd, 0xb6784ccee2fa5635, 0x60022d4713404c4b, 0x01323c98466af545, 0x20200bc4459b7c6e, 0xf3ff9347fedfe5c7, 0x80eac7c7a2ecd1f1, \
  0xc68713f7fac8505a, 0xeaf8004caf5fb5f9, 0x03d341c0ac5d4225, 0xee3825714d41522b, 0x5ff359957fb4a1c2, 0x0667717a2a9a9ba7, 0x0a3516450b30d7a4, \
  0x0be449afde5b1580, 0x68eff074bf40e010, 0x9f5c9c06a00cf59d, 0xf5bc248d12ca996e, 0x02484f1f10005113, 0xf95d2f58e098c4b5, 0xc0ee543503ceb477, \
  0x88248419370854f2, 0x2264d4d9f10005da, 0xbbfce42e1f71ffa0, 0x6e65b62a0abfe8ed, 0x3880020c11c9a14d, 0xe72067e8488d2ebe, 0x7c7f8d668fff47cb, \
  0xc2a9b5b1c6441b34, 0x66b3d7a2aeb78313, 0xc7a209977d6e0982, 0x0ffff797ce40c89c, 0x6042fd847c7aed67, 0xaeb38005e155d2e0, 0x882459b9d113d7a2, \
  0xffbcbe718342731e, 0x7b7995c881fb247f, 0x80024c11482a9c68, 0x943fe8889e2a3a98, 0x572259dad1c0038c, 0xd82210d5549ad8e4, 0xe8c88333bf910004, \
  0xcfab387035f72027, 0x8d353a2a205923e3, 0x024d59d5f0009152, 0x44fe39103885e930, 0xf1ace1d7f35f7206, 0x91553486f4e056a2, 0x6448d22620051821, \
  0xaa7ebf9afb9013f4, 0x2311102ce1f1f2bd, 0xadeb38004ba8c57b, 0xa201ab4f56233aa6, 0xf348b00260c8a0c6, 0xe6fe3444dbdaa7f8, 0xa005582111d50cee, \
  0xb8c03fa42208bd45, 0x10067ef6b87c79af, 0xf000a1578e5f330d, 0x91da5c46f56d5dd5, 0x04cfd8e0a1c62206, 0x6ea8d7c688b4f320, 0x224ccfd611500122, \
  0x700bb1a7991cfa42, 0xaa29a5c1c2440185, 0xd7f758d5fd6f0124, 0x5c02a8716882c7fa, 0x3fc33440f9900261, 0xa93432a002409b18, 0xa01f3239f4844e13, \
  0xa54a39d018688000, 0x511dd6357f57c002, 0x43228f1888067dfc, 0xa80091324b480148, 0x009252264c2edf10, 0x0096a9a75feb8e54, 0xa44eac5f53002ec1, \
  0x84083ec8fc00b9f4, 0x7d380057a86b736d, 0xa20d1ae90ffad6a0, 0x5dfac00260e8a3c5, 0x00162ab1a19de102, 0x46dabdfeb5a81f3e, 0x0013843a28f16882, \
  0x43a1e80092000eb5, 0xe8e54009252208e3, 0x6ff5a54004922ade, 0x0e005cfa52266d9c, 0xf570c34da1020fb1, 0xdaff5ad40fa7000a, 0x1307451e2d106629, \
  0x2acc330d09107480, 0xf1feb5a81f3e0016, 0x7087451e2d1006d1, 0x69500124689a9002, 0x27001200123a8dfd, 0xfeb4a80090308e88, 0xe0a0015208407c4a, \
  0xfd7f00283c101f27, 0x3e4fc1cd41220e90, 0x00983a28f16883d0, 0x0f93f077504881a4, 0x02400241d1478b44, 0x0240024002400240, 0x7d9070029c100240, \
  0xa2fd31f80b6a0810, 0x0d497070f149b3e1, 0xbbf077e2dfe01f6e, 0x307451e2c10013aa, 0xef4096a091054801, 0xdb764c6c2e0234d2, 0x20047a96bc0d781f, \
  0x5d01f8009043e095, 0x445add2fdc78479b, 0x6fc0440048100090, 0x0926bc17ee3c525b, 0x041f601c00b94100, 0xd78c446d3e01e882, 0x4412b9f89879337c, \
  0x8816a004c1d1478b, 0x5e49b5e7fc03d104, 0x80102a49d5c9cdf3, 0xb8c7c004821f045a, 0x35b4b9be6bd93dba, 0x01ac100240800499, 0x024087f926bbb85e, \
  0x132821fe4e01cc10, 0xe01f08244135fd80, 0x120b6087fabf1fe4, 0x1200120012001200, 0x1200120012001200, 0x8013208012001200, 0xf2700f841220297d, \
  0x000905b043fd5f8f, 0x0009000900090009, 0x0009000900090009, 0x324009b040090009, 0x4fe3fc9c03f10488, 0xf67bebf9a16c10ff, 0xbf1fe4e01f082041, \
  0x001200120b6087fa, 0x0012001200120012, 0x0012001200120012, 0x4035bd8013208012, 0xfabf1fe4e01f0824, 0x12001200120b6087, 0x02700a0012001200, \
  0xc821000900090009, 0x0bc2091024bbe004, 0x00241ba826fe6080, 0x1200120012040024, 0x0009000900090200, 0xf88244112004d821, 0x7f340c0420489002, \
  0x4005e104083ecb7d, 0x1200120dd4137f30, 0x0009000900090200, 0xf882440120054821, 0x7f340c0420409002, 0x8800ba20910049ee, 0x02400241ba826fe6, \
  0x2001200120012040, 0x5f104883c400a904, 0x000901808409e200, 0xfb376005a8210009, 0xafab208017841020, 0x2400240f7043fdb7, 0x2400240024002400, \
  0x2071002a41002400, 0xb7afaae0f00fc412, 0xb1773f9a0f7043fd, 0xfab20f00f841020f, 0x400240f7043fdb7a, 0x4002400240024002, 0x1d5002a410024002, \
  0xf5f55c1e01f88244, 0x37e7f341ee087fb6, 0xac83c03e104083ec, 0x00903dc10ff6debe, 0x0090009000900090, 0xc400a90400900090, 0xbeab83c03f104882, \
  0x9000903dc10ff6de, 0xcd7c00b504009000, 0xeac83c03e104083e, 0x000903dc10ff6deb, 0x0c400b7040090009, 0xebeab83c03f10488, 0x09000903dc10ff6d, \
  0xf64ec00b50400900, 0x5f5641e01f082041, 0x4800481ee087fb6f, 0x41a2005b82004800, 0x6f5f55c1e01f8824, 0x004800481ee087fb, 0x0048004800480048, \
  0x1f62be0053820048, 0xf5f5641e01f08204, 0xa0d52da3c15c7fb6, 0xd5c386e7e4046060, 0x6be5d2293850e1f6, 0x4550e3440d56583d, 0x03f103880ac00130, \
  0x82b8ff6debeab83c, 0x19786652e022f7a2, 0x14a2db9fc3851bf2, 0x31cfc8289ae1e35d, 0xc688385db57fbe5b, 0xf684004800482b23, 0x489df0a123f7bdcf, \
  0x0ef46f813f2363f8, 0x7dc9475e040011b7, 0x22b3c5222b6abcef, 0xe97c004800480049, 0x25a57849cb633b9f, 0x4bfb8113e0ef0b7b, 0x37f2abbd7bc86d22, \
  0xdf5cb8d7e585bdf8, 0x83b002381105b8ac, 0xd5907807c208107d, 0x2deec9d6b9fe9bd7, 0x228bfbddfbc948ce, 0x011719dc047060a1, 0x7c1f1629728fac7f, \
  0xd5c3c0462777091a, 0x200120ac8f1a2051, 0x97c016923fd61001, 0x220510028fd112e2, 0xdb7afaae0f00fc41, 0xec3be14046e6f73f, 0x40e58b441221be2d, \
  0x21fed08009000900, 0xc208126cd8002bb8, 0xd821feafc7f93807, 0x79fed54004800482, 0xbb848ecdee023cb0, 0xdeb808d0d6e023e3, 0x6dab870c75ae1c23, \
  0x686e5c3869a570cc, 0xfc33f2586fcd1f2e, 0xbf077e2dfe0dfe1d, 0x9eeb9222b078d78b, 0x78dd19165b8586b7, 0xc3cefdb26d1e1c26, 0x7120d0004d0322cf, \
  0x214c7fb707807e20, 0x466aa8c3d26ce83a, 0x479d50d8806e15e8, 0x467ce9233368f3fc, 0xe2c96060a1c337d6, 0xdbbf7cc966594b9c, 0x670a0c176bc4d760, \
  0x65112da3e7b92af7, 0xd345f7fb6a583c76, 0xcfc975b5777ecbc2, 0x00913e180f0d8cee, 0x70f555710cf80090, 0xd0cdd3e79496d522, 0xa2fa483fc9706f44, \
  0xdb2b5d93db4deca9, 0x5e8df7bb05e7640b, 0x00565989ffbf6425, 0xf6734aecff94678a, 0xc10024002411edb3, 0x5a04b28da2b79fe5, 0x2808d6cff7e46497, \
  0x7b26b3fb3701159e, 0x2ba6d001de923f5d, 0xe8c0b841c5964c4d, 0x6e151edfa272a6d1, 0xc0169808b99c0a11, 0x02e88205494ceda3, 0x25926490d9fecc10, \
  0x5c3cff53b334e9cd, 0x781a695f3a696117, 0x63fe6d15b40477a4, 0x1a000989f2c0447d, 0x0ff5e08017c40e27, 0xd662fee7d6d8009f, 0x886170eccd801edf, \
  0x21cdc331d415692f, 0x00489f1a04ba96e1, 0x84c55805defc0048, 0x97349597f73fdec1, 0x07a446e023bd2545, 0xcf8200480049c22b, 0x6db648ec1d10e63f, \
  0xfcb6aa41354e1c05, 0x5e21fc6f65ae1e6f, 0xd6e19b64140fc11a, 0x04003c3cf835d670, 0x0017841020fb1b60, 0x2965a1e830b40ff2, 0x286cc3de7fca4322, \
  0x2ce2bac00c1f63db, 0x100d0004c4f93f81, 0xf11ec7f9000be207, 0x621aa4d132b0f555, 0x300da2e334bace7f, 0xc9d00dc27d00d234, 0xd2693c0346568064, \
  0x98065111fff67f43, 0x1ba1ada59d846b12, 0xf85fb32ae1e198cf, 0x63f457e002400244, 0x2f3f5bf626953884, 0x0c1ea37b742164cd, 0x930755549feaca21, \
  0x49ddc335d5cf77d8, 0xd6b870c2dee0458e, 0xcf37b866b9f904c9, 0x7931afae2a20024c, 0x4480fc516d7837cd, 0x2597f13428c124f9, 0x0c8f8d4f776f2c98, \
  0xc7f04cdde3862d67, 0x3e43314e178272a6, 0x7debc91728ce572e, 0x27bd730fc5840048, 0x7e83807c116d7800, 0x8b16c7e4db88a4df, 0xf00cb509872f88a7, \
  0xd9514171c9094560, 0x2613dae0844a33bd, 0x410246ec17c00a0f, 0xbe6bd1ac6cf80174, 0x5dfcabdd72076bc1, 0xf83a5e687a612907, 0xfa0c4c997adece17, \
  0xd82b80ecfd806eb2, 0x66f08ce2f304c35a, 0x237be92c8b9e118c, 0x5cf93eb06fcfb106, 0xae0fbbdc93cfbbf6, 0x11aafb6f0b31c45a, 0x4242df251f1c4eeb, \
  0x18f80090cc54f051, 0xdaf06f9af06b3eef, 0xaa42deb34f4bacbe, 0xd900c62778268915, 0x035ebb3847c4c75a, 0xc02dd6538c3e1ebd, 0x6fca16ab541c4469, \
  0x2855adc60e0f0a37, 0x6326b02e57ab3306, 0x7e4ca615d8ea7414, 0x91389c177afebe0f, 0xeef77b825d2e9707, 0x3399c1af57ab9603, 0xecce60fbbddec33f, \
  0xa4dda743764ea1f7, 0x02446fc8fea5d5e9, 0xd6b050f463922c20, 0x5cb2675adcbf71e4, 0xe7a8b32718f557db, 0x5f9295aa9a79ac9f, 0xc6467684615fb5e9, \
  0xeb777611964d353d, 0xc0f664964eaabd51, 0xb04b57446ba38416, 0xa0c50525744ada10, 0x3572f8da9581df5f, 0x3420024fecdc7f5b, 0x0b77a02b7cf7b506, \
  0xfb91f92d48e1d6df, 0x604777e40ac6d109, 0xbe7831b60d570e0c, 0xd3af954bc855d83e, 0x9adf13fcdf8e11f3, 0x72b96ee0c5454504, 0x7de1dbdeef742ae5, \
  0x53a58ed5d48a9666, 0x0b2645fdc2c49586, 0xa08143fb2b6004f8, 0xfce1ea9bdd57d496, 0xce746bc0fedba362, 0xa5ca6f475eb6fdf1, 0x5ebf9bc9c8cfa509, \
  0x55a809eedf685cdd, 0x9f337c54dfe1d333, 0x38bb77934741334c, 0x982dd76d583aa131, 0x70ba8cccfe4f2314, 0xee7732e9e023a7f8, 0xbc7951edadf6873c, \
  0x55d6584d3257bd14, 0x243f1e57a68b9f60, 0x62b00da7d8c67e00, 0x60fb7032cc0e018c, 0x3fdddabcef92acff, 0x9fbb9c39d1558736, 0xa21a37f4d8746b1c, \
  0x916151409f05e3e0, 0x2842c7bddeefd04d, 0xc196e79ac1afbffb, 0xe68b5bc0d71364bd, 0xc361b0e9b4da616d, 0x7e49a598e4723826, 0xac20e0703875daed, \
  0xa436f0984c0d6cfa, 0x4be20b3af4edaad6, 0x4bbefdc8ea170044, 0x1fa1d0e59bc0a7e7, 0xbf77bdecba46b921, 0x099f4a1bf24e38e0, 0x0242459440048cfe, \
  0x65bf6c1f6e8900f9, 0x48fc90e0ce9ea198, 0x41b22bfce04d8774, 0xc0e07f5bf9d9b4ff, 0xeefd4571d8ec7021, 0xe30b9af4a88fcfa1, 0x4d66f3fa4c2b508d, \
  0xc6c61e0e0a2f835b, 0x16f7074c31454a24, 0x18e3c732c1e26348, 0x038f001200123bf8, 0xd659c134d5f6c607, 0x9fc5772e34b7c01a, 0x5349dde00548abeb, \
  0x1def79b9be3d069d, 0xf97cbf46f2dd5119, 0x8d093bcbcb24cbb2, 0x393add67bee0b71b, 0xe1f955f06df6fb70, 0xc03148cc76b24387, 0xc0801200124655c3, \
  0x002a542e3f919683, 0x516afa0ae2dd6eb7, 0xee5f67abd1ef4ef1, 0xcc10ffdff794f1eb, 0x1cf9fd9cb087e726, 0xdeeca9f45e2cbaf8, 0xd1937ed3599d6b89, \
  0x805d676d72e01769, 0x2002d5410222ec2d, 0x45460b3ab5d20fb0, 0x0ee3b45b2dec9b49, 0xd7179e38dacde6f8, 0xb442bd4bc5e2c247, 0x1bced6f2a9fc7f1f, \
  0x75c86d8e0abf816f, 0xa28b89b264bf6ec1, 0x466237315cb84669, 0xc61c1a1f7bc1eac9, 0x0048ead060027092, 0x23e59adeef596c02, 0x3b1b8df6a5e34be7, \
  0xbd9336e51bd83b9e, 0xbbd67738334e6e4f, 0x3bdeca57cbe5e06f, 0x6fdf7fbfdc16b131, 0x984d8916d369b002, 0xb02dee09a67cf94d, 0xc325b2a6fe828d8d, \
  0xa2120049aa266765, 0xb6f1f9e6c9020048, 0xd66ffec568b866d3, 0xd2d131ec1dc8dfaf, 0x6c8cfa5a4d26af81, 0x79bcffb9271d5e63, 0x5f97d68a1ebe5df3, \
  0x4ba585ce66b3057e, 0x4eba5d371b8dc057, 0x7cd65c2ec4b65a7a, 0x78272c6fe26b1dad, 0x598df90163b67bd1, 0x7d99b0026553612b, 0x4e00162a49590810, \
  0xf536ed3bcd92041f, 0xcf9f9f93a45994b4, 0x48cddf25e7739647, 0x59592d5c6932e3af, 0x87f032baf7966df5, 0xe1b3e728215c09ad, 0x3c55deef7708bc2f, \
  0xfd9094c496e9214e, 0x00c0b7b8f8db58ee, 0x1e118a70a119c777, 0x66801384963caeae, 0xd8016e0080127a99, 0xf20ee54c4a4f87ef, 0x9b1ba65db6ae56cf, \
  0x726f3e6fe7fcff04, 0x8f86230dab01bae3, 0xf64faeab145df452, 0x1ba92856ec37ea70, 0x594617035fda734e, 0x093e35dab1fd0737, 0x681005a8725d0027, \
  0xb01ad8b425d60063, 0xf20ee59e7d33fdff, 0x6c5fbbe6d57a5e97, 0xaf51a8f77eb7eedd, 0xbe8afdfbfef86c58, 0xa5a5df6e1743a1d7, 0xdb6bee3df1714166, \
  0x5af0ab26a6e054cf, 0x104a9c00125d0406, 0xe9c005b8a95bfd08, 0xa621058239b24083, 0xfed2b1e9a741c6f5, 0x67d0382de1926e3f, 0x874d5ddd45be1efd, \
  0xcb8fdf5c16aefb23, 0xdf2b67d319949595, 0xb5da5ac23eb1ca1d, 0x79737499fef924ed, 0xd8fe693e7295602b, 0x057ab3a230910064, 0x5dc573648107d780, \
  0xefb7dbceecc8cf81, 0x74e2b09be3705700, 0x42160b05ff4dab9f, 0x3473496fe57acced, 0x963937e28cf9ecf4, 0x170768bdb92f178b, 0xc9d7d4423e658d47, \
  0xe78f7dc66dcffbec, 0x1b0ab1fef92a1b9e, 0x7093e62a328f6e98, 0x8020048e97be3002, 0x326911fdbeb3face, 0x677eb5cf2c9400f9, 0xdff7f59314f794ca, \
  0x0717b32a0b665a2f, 0xfd64807f7055bcd2, 0x3e1bb6b1a3ba5183, 0x0aa9866948d8617a, 0xca9570f015b132bb, 0x140802d44bf16005, 0xd9734ca5cf93317b, \
  0xde5b32e3dffb3d6e, 0x617fb7b29cc67332, 0x5eedf77df222a161, 0xaefb719b1e60d2cb, 0x2d32df926e6e0ba7, 0xde468ecc84f2384d, 0x5dfbbe4b2f8be2f2, \
  0x2a52df777fd5db4d, 0xa1f7908107d91b00, 0xcbb6be07d380058a, 0x32300d994ff9fac8, 0xb6f9fd63dac968ca, 0x2deb4c1382d96364, 0xc6e0ee35fa316449, \
  0x29cffed9e77e3a66, 0xdf9372bf0b85df22, 0xb92cdc6e377a4b5b, 0xf54d067cf92653c7, 0xc657d5e5bc524dd2, 0x88a4c1dabd869d3a, 0x23a0c2220009c24f, \
  0xd070f442a211f001, 0xd3aba8fd2607f92e, 0x968d8eff64aa2797, 0xb83b8ebd59ae4e0e, 0x3345c1df2c53e213, 0x3132d5a51cea064a, 0x25f664624803c2d1, \
  0x180c0653cc9a5928, 0x6374f904e2c7b92c, 0xcfaed76acba97651, 0x73ee498783c19f7d, 0xeaf48fbdcb312640, 0x59f002d4b96e8016, 0x99afea6c8348a2f6, \
  0xf4b2e56ad9360dd5, 0xefdbf6fca799dbe0, 0xae0a4a408dc7bf96, 0x4fc037a9a84d97cf, 0xfab972819cb2a6a9, 0xb1c7e423c6fcee77, 0xc4a5d2e7839cb907, \
  0x23c5a4aa4d332ddc, 0x18860a644e424fb7, 0x4c3041f606c00815, 0x7f7f59c002a5567d, 0x73fb65a91c47fbef, 0xdd65bc3c45fb7a0c, 0x863d1e8cef96f5ba, \
  0x9f34b0dfafd73bfb, 0xca26de0664638b25, 0x0447bfbbd3e9f564, 0x551ed7255d4e89e0, 0x4d37b8c76f67de4d, 0x1ecb2a331253bf6a, 0x8f2fac7f0cc4de4b, \
  0x118afdb80619a2a7, 0xb1b69583c236df0a, 0xc004977aec00a424, 0xa3f601f6bda5c057, 0xcf29256dbe16e0dd, 0xe6f37efebc56f7ba, 0xd209f5fd79dfdcad, \
  0x7b48c196f55575d5, 0x2b4c9471b7b3cf7b, 0xb23b705ab905b300, 0xff9be553877f15a3, 0x18e4785032452c98, 0x538ecc899924fdf7, 0x77ae9e24b0fbddb3, \
  0xa16152e38a524935, 0x65f0012663110005, 0xd8c727b8698a8fe2, 0x8b70e4a0377165be, 0x28ecb30993736f09, 0xde20b01bcb939c1d, 0x3f0b9ec4b96f9a71, \
  0x879e8341bf7dc45e, 0x4227e3f1800ccfbe, 0x3991199939ba27e7, 0x0c94cd58bd2640b3, 0x0938e518bc19d6b7, 0x6f2b9e2846319dc8, 0xc8780172a6fecdcb, \
  0x1bea9ecde2220a9a, 0x60dcedbfbbade408, 0x92adbe991bf33897, 0x74fd3f61d3a57cb9, 0xe5bd696546493658, 0x5cf7dc3ee9fa7c6c, 0xf4e81ae7e712c9f4, \
  0xcd2bfe8fda25730e, 0xaacfeffb055d8031, 0xfdb8266ef5f99d24, 0x9635814ce000bcba, 0xf800931ff3801584, 0xdbccbb7c82eda70b, 0x67a15c14f1f4f30d, \
  0x998ff1fe5bcc12cd, 0x0259f9cd54bdfb92, 0xefb863c3c2950bf6, 0xac6693e6547a0789, 0xaedb71f901d674ab, 0xb4b784283c13725c, 0x3a6b6f8d725ed56e, \
  0xe573c5fa9b15543e, 0x8002f8a300e6f145, 0xff563f800931aa78, 0x24e7091927959dc9, 0xa5bcd79b0b6a7597, 0x38e6adfb927eaf77, 0xf3da2424346707e5, \
  0x6cc3bc648a96e29d, 0xbd636fba38338cb0, 0x53c064a18638bef4, 0xfbdf5a77ab4891b2, 0x1d4018dd9875314b, 0x9f0020afaf9bdc33, 0x6aea098be2820fb3, \
  0x11e2369fdbd6f005, 0x001f664bd6c172d8, 0xc67d3e9cacaee8a6, 0xbc2e45c5bfc426f2, 0xc6238e39e7912e45, 0xe6f9bdeffb6234f1, 0xf2b3577d15b2b744, \
  0x377d5dc2902dcafb, 0x6592c977df70166f, 0x3d34e143920b4f4e, 0x708d235b87a5583c, 0xc508d67cdc1329ed, 0xa440016849636cf3, 0x2026b57c0048e8c4, \
  0x0db29ca6b1cf4f02, 0x77efeb452649f5b6, 0x6fe5b1e11109d8ec, 0x18a70213726f71c4, 0x2277ed9cf324b7ed, 0xf703bad36952da55, 0xdfa79a417e0c877d, \
  0xde93ff2372c729c9, 0x3d6ea9e1c668a299, 0xedea9871c6d8d725, 0xb370628331650c97, 0x6f3b826d3fae11af, 0x0120df9b0023d41a, 0x864455fe56ca05f0, \
  0xefcab815b63ed2b9, 0x5877dbed81deb7ad, 0x6bcb97aa7f7562d2, 0x87f0b8ac1aee2bf4, 0xb598ff5cfb4f80f7, 0x1e3bc41f3cac9dc7, 0xc8cacac90959c388, \
  0x2cf0195c00394538, 0x7ddcbc63c233ebeb, 0x02a50dc35b9fea5b, 0x49d118e095058eb0, 0xfdbcbf5f5bc0221d, 0x074e000bda045665, 0xcba89e01e5bd2dca, \
  0x5e3f5cee5eee7053, 0x92878c7d3322e801, 0xcbde9244d83c14f0, 0xe6413012b8a641c1, 0x763a5254c01c2334, 0xf57c91618d72527c, 0x9204282f180035c5, \
  0x010aa77e4a6d42c5, 0x002489990752b3b8, 0xd6002672026e04de, 0x7d3fafca2191aee5, 0x48141414422e2cfa, 0x4d5abc00814ddbbe, 0x7bae1ed76bb00e3a, \
  0xfcb31fa6c9436e63, 0x68f4c08decc9c7bd, 0xccd890ceb6104e4a, 0xdf74dcab3072541e, 0x02e55dd1b87a25fd, 0xc1e002474b323880, 0x336c964d122b5f34, \
  0x6fb4a5d28de4d9b8, 0xbfff7cbd35fea0b1, 0x510a6a7fb020009c, 0xc9829e4c50f03cf6, 0x5b49942c0169dd34, 0xc64b835317f59bce, 0x8348cae24a566410, \
  0xaad292a1e7311d4c, 0xbb9194646fea74a5, 0xfc9652e0999a57ae, 0xb580152c66182a73, 0x2d8baf2d8254a82c, 0x6a5b1db6f4f5bc02, 0xd1ff28e94fac8348, \
  0xd770a5be0fb7be54, 0x1a6de0727af9dca0, 0xb7208e8487941be3, 0x43f8cf004cc94f22, 0x2566e20a67fbb34f, 0xfa704eacb59fdbc9, 0xd80054a73c1292df, \
  0xd9b1a5701bac1be7, 0xb1658ce7cdd07a72, 0x9ec26a0756b079a4, 0x6f30bb7417083ac9, 0x7fb9bd998369bd1d, 0xe6f257107c637993, 0x58d8ad003f9d25fc, \
  0x79e2cd8390d964c3, 0xbf2f2befbfb02571, 0x200e27bb650932e6, 0xb8f8dfe649596cb7, 0x92c604ce4889c964, 0x369a58a5e1c14bba, 0x7f6f273551f52569, \
  0x659d6856662edcf6, 0xc97d232d03e8a19b, 0x754962493275aef7, 0x66310b533c388002, 0x3ffbfec00b80091d, 0xd41ecb90f6002c3d, 0x0159e0726e40efaf, \
  0x2c2e37b9292716ce, 0xf911b2bf7fb82de2, 0x05ad22abcbbd3aba, 0x64ed3837e5cb21b3, 0x0cf8edb34cc5c3ad, 0x7a2bed6d63db8013, 0xc42a0fb0d6005edf, \
  0x044b168e485ab9a9, 0xec19c0174226eb78, 0xb4826e474db6d9ef, 0xbdef3c5f6b99df6f, 0x363337e5c27bb7db, 0xb2da5d599dd7adcb, 0x45ac1967784583c1, \
  0x1ce33cd1ebc9c92e, 0xb7b866b9f933e3b6, 0x005bca991a00b598, 0x5b5c40015aa4b176, 0x2e0024755d3185a2, 0xfa6cb2689a7e020c, 0xb50ffd3f6151bc41, \
  0x66ee6453f600233c, 0xfdb7bee26299d9c6, 0x2defb98dfa83452c, 0x199661e63ad013b7, 0x85fcfe74e09a54f8, 0x2ecfc3d50b546b92, 0xf17c272f34aebcb4, \
  0x715800b55258f93c, 0x0091d6367a83f586, 0xf600233c537b0078, 0x002cef1faf31b229, 0x3fc713905925ad1e, 0x88d30156b76d1e3a, 0x1bdc9774bb2796f3, \
  0x6bcffd803f70e607, 0x208f14543a29a524, 0x25d1ac4a6c4e3b93, 0x414b1a726f6d5f1f, 0x8d075779ec560021, 0xc917c0dc0048e96a, 0x3571ee6600088f26, \
  0xf32997191f5cae3b, 0x6e4d81f5aede3bde, 0xd61fc9c41f1fba77, 0x38fede8a97db7db2, 0xf6b8471fa6caea10, 0x0c821f66ac008f04, 0xa41d376c6168a6fb, \
  0x9fdfb5e0312c0f56, 0xf40088f46f1c7e36, 0x5d5c2f49843cd993, 0xdaab92510147580d, 0x6d24dc268361b0fa, 0x3ff6dd51ecadbcd1, 0x3f9ff222afb3d5eb, \
  0xab913371bfac8bff, 0x829634e8d3d1be3e, 0xf074f787e22a0052, 0x0048e826641d0f66, 0x300223c19aba3038, 0x982c2062f2e8d629, 0x52eccd3bee92474d, \
  0xadf7dce6a371a00b, 0x4a4469e023997c78, 0x4449882dca3bfaf6, 0x05ce6176ec016cf0, 0x716964c124b02bcc, 0x3660cd8cb46ead4c, 0x88924986b5bcfc66, \
  0xb8250012068bd6f4, 0xc7616a67470b58b6, 0x9f7785a11e2c1d04, 0xad1290741d0bc2d1, 0x1090023417568303, 0xd4ccb41d44ac83a9, 0x83a56c0c1d1cb741, \
  0x3d6b2fa530b59dd1, 0x764b6c0088f7a73d, 0x49b5c081b95120ef, 0xdeb8c12cfb4b6f7c, 0xbfea70356764b79e, 0x2aec7e44562e164f, 0xc2d096b165d9ea78, \
  0x021cf477ddda56d2, 0xfc513810207d8ab0, 0x156221600223ce81, 0x5d5c0733c7128fd7, 0x5bcbe6dc3dff6b26, 0xc290333cacccd56a, 0x9e813c1aeb727f15, \
  0xf3e9d6ba65758bac, 0x1b810205a55fdcd4, 0x04cccf6d52e0c32b, 0xf3ecf3004b399334, 0x5bcea12e5a4b988e, 0xede77c06e4cbdf27, 0xe7738471300f8ac9, \
  0x56f2826e3f222bce, 0xc3b379074a312e4b, 0xb8c50400249e7d2a, 0x609e38013333c9da, 0x206677004678b41f, 0x9585f63effb777d6, 0x05a6ee9f84c20566, \
  0xe44534eef0a19cb3, 0x926b9dddbd9013c7, 0x040fb19f002273aa, 0x807199e91adc0282, 0x5ba474361c6432e5, 0x972f2bd93b8741c9, 0x77eeb81fc1e0fc1e, \
  0x7d5677bee39e44e2, 0x6056febdb97f4dc5, 0xf41300f11ca700b7, 0x4d277780ded7d8c9, 0x1e782aa4c12524b5, 0xb0f7ddfbde636e21, 0xc3cc08dacb5ad57a, \
  0x967e3acf99ad7728, 0xf5ad9c28c5040024, 0x898fcbacc9e40088, 0x14974ba5d026e44e, 0xe3e7e6950849cb67, 0x47b090ee7cd76b2d, 0x572b95fe44551f0e, \
  0x78bf6c961af55c41, 0x96eb617399acf7ec, 0x7e5f96aec3ec966d, 0x0c22ec94d29960b9, 0x1000900aec49c1d3, 0x67b1b9706195823c, 0x6494679b323901ba, \
  0x3b367d3a51d4edea, 0x787dd3c0e2ddc4ce, 0x161e3f23932da60b, 0xe0a4a60b4928b4a2, 0xb507a4b58989ead1, 0x940f895802d470f4, 0x1eb43d039b865040, \
  0x318219253edce640, 0xb2744223f7fda0cf, 0x249572a665d2969b, 0x64afbfeccee3c0e9, 0xa49b0d86caaf830f, 0x0012473fcb9b2dbb, 0xc06e99e59c284b82, \
  0x350989bd4cd25aa1, 0x34fb1ce2dcbc0515, 0xb826c7d5accb4f61, 0x040b8e191c772292, 0x782001240c1d9162, 0x44d01ba679db5712, 0xbe5bcb86cc0ce0e6, \
  0x9e9e39a6d92bf2fc, 0x4ae7f95920dc3fdb, 0xf4d6e5debfafce82, 0xe1ea82de7d8bafa1, 0xb82040fb0560048e, 0xccaa62ae1364fb00, 0xf014525e2391fa3e, \
  0xbf563d34560c0603, 0xe41acc70fd45235e, 0x1733c54b2fbfa8ee, 0x50cfb275921dfb2c, 0xa0ae081018456f73, 0x057729a8e5987178, 0xc48f1491cbbbd700, \
  0x43cd49102b982de2, 0xcd3bbc1ce3ca6c7e, 0xf1f92c074ea753ff, 0x95a36d0f3afb6594, 0x3050b7040024867d, 0x8fee4d2780ad33cc, 0xf641c5b940eae3ae, \
  0x7f62929de771754b, 0x722ebe1f24d2801e, 0x0020730e0fe60b39, 0x7f1445c10207d9cb, 0xf015bf73d72e1552, 0x1516c66c20e6cca5, 0xb13305c3069e2916, \
  0x2b65b2ff26928931, 0xb96a05b14e1426dc, 0xfd886231ecb2f97c, 0x6dc100091f9fe493, 0xccada02b4cf08c14, 0x084cbbc7637180de, 0x7a3841ff7fb4285c, \
  0x9c601fb0d7cbb8f4, 0x0ab31b139f03e73b, 0xc2f05b92cb75badd, 0xa3c2e2aa872d5f85, 0xb0a20256580efb7d, 0xf6ab41d97cf41a0d, 0x0048ecf873ad90e8, \
  0xb8e7e4187163ee08, 0x93d180e0e0d80adf, 0x53bf6aadedf94f27, 0x9fe7e5251f96694f, 0x66014f71f0e65acf, 0x4805eeee6554c62a, 0x2256ab8f95c2d68e, \
  0xdc4dc10207d8cb00, 0x4ccb1b84db33dd7e, 0xa09828fedcb1e209, 0x1b8dca8e5f34ddc4, 0xf47a308dfafd6137, 0xdde2923dc763d918, 0x1a6e7f2ad32383a0, \
  0xfdbfdc4c1367987d, 0xbf6453ddede1578b, 0x5f306fded6e3f66b, 0xc1c1ddb0027b8660, 0xb9327a637a6ebe1a, 0xbcdca571ca6e3526, 0xfde4b16d369b0059, \
  0xe55071ebd73757ab, 0x236e72a552a83aef, 0xdfb200127a1135f7, 0xa039b60e4fedfb3d, 0xe9e21c9584db43c2, 0xbd1e6498e472396e, 0xe16ba2b25c51b36c, \
  0xca59f1f47a3d5f11, 0xd8e9c7cefff10b36, 0x2ff6b3589a5fed70, 0xecabfd8eefd91022, 0x21901e3fb8657153, 0xe8743bdcee20a673, 0x33f6e1fb1f92af47, \
  0xaf4aaf54fee8f608, 0x7dfb33981dcee771, 0x4a1a59eb76cb4f48, 0x400e58306d6b3d8f, 0x1cf00dc37de3d4c5, 0xead6c8065111dc13, 0xb00c23030f542621, \
  0xc77e4a132b08de38, 0xb5353fda511afd7b, 0x3bbf6440890f7562, 0x736b8a9b6ea8cff6, 0xf005751d844bfb92, 0xf57dc7bfad6f00fc, 0x84d3c67e5c719151, \
  0x437ff9e0b150a5b0, 0xa211de3470e11f9f, 0x2fa35246384e4a42, 0xf995c309e1ff33d7, 0x94d5f78e53d2e3e7, 0xfb917ddf034b5dfe, 0xd9102242da497a9a, \
  0x925d7b9298fd8eef, 0x08c130b0cd52f211, 0x03f381e1d83aa1f1, 0xf3cd8fb7cf9188de, 0x80e3e231ee5d3f4f, 0x31e637f15dd5be1c, 0x243c81e283bad36c, \
  0xd3f05cdb7eac9be9, 0x10c8d3624b66c957, 0xe400ad9ce1d7e9f9, 0x88113e584645a6be, 0x70755549fdb4f7ec, 0xcf3accf5ae4b66cc, 0x7e7e40173020078c, \
  0xa7726414c7e45bbe, 0xea5bd3a61b1d94f1, 0xc363c173dee0d6d1, 0x5bbe9a5122be79b0, 0x7e56ab125b338e09, 0x3d35f72000af2b90, 0x6f7ec88111f6c272, \
  0xb374d7e6919cdfd8, 0x22654118e1404c74, 0xdcade6f377dd3d60, 0x967747d83505c7a4, 0x9294cfbff5973be2, 0x80220bb9b7fb3cf5, 0x82ccf79eb36305a7, \
  0xc5405672cd5d914a, 0x4269e16ee997afeb, 0x0ab5cf35f721b63c, 0x7f65bdfb2204405b, 0x7a4b64de1181b30f, 0x7c7580899d090617, 0x47d1f75538f29b00, \
  0x77dca571ece65b1f, 0xbfedc2f3a4b5eedf, 0x7cb45c61ca7b8772, 0xe7543a2fa73c718a, 0x7ab601844faef074, 0x9dc0476a0b3518e8, 0xae28f93f26c89f8d, \
  0xcfbc86038100dc64, 0x1fb429dd19afb906, 0x6129fd96f7ec8811, 0x558640091df9297a, 0x964de3f30bbbe41c, 0x2dec16bfe9bd7293, 0x7a93c5c4e566b7bf, \
  0x5a8064c278813027, 0xde78bfd93515b3a5, 0x7b334e9c13389ce1, 0x8e72bdbfe4a5f88e, 0x89b979afb907e3c7, 0x0222062e0f066fe6, 0x92c6895bb492fd91, \
  0x1dac97f263ba6abe, 0x1f6014d7ec157690, 0x3145bf71e0d987b8, 0x3d712cf267139961, 0xb91e720fc64f7e4c, 0x013373d12f52c1af, 0xb93d2a11dfb22044, \
  0x12cbe7fe40ab61c7, 0x56ae2ffbaabd504c, 0xf4f59ded678dadec, 0xc64f7e48a843db5b, 0xba5ac6b6f68a6e4f, 0x7dfb22044c3b0bd6, 0x91c9ce1e93677f61, \
  0xf66587815800a14d, 0x5b50daf3b28c9734, 0xad48fe1358b787ab, 0xdc026e72e23d24c0, 0x572bd3f16bccb6d9, 0x9b09b586004cabbb, 0x3d7f657dfb220444, \
  0xf2e1cf91da0e019d, 0xcf4eec1b86030561, 0x8f09022e7a7a5f1d, 0x7a4b014d923b6583, 0x5df1d14266dbf22b, 0x2b5ec36de19f8d5e, 0xb43a3bfe5df18013, \
  0x7eccfbf644088e8a, 0x7441c8c352dbcc1c, 0xa54698e1d613c073, 0x23a03abfbff29e03, 0xae47feabd876ff14, 0x258a9a51eff4ef8f, 0xf7ec881136ec2527, \
  0x19aa6388165afda5, 0x10c817adc80ad7cb, 0xa3bb2454ba92fc8f, 0xc3afd9828357667a, 0xbae47feebc671bfd, 0x11017422d73cbec6, 0x185db8fd96f7ec88, \
  0xa74753e4db93e5cf, 0xc28cdf4aa6299d87, 0x6d39374e7e2bfdbd, 0x83f167d1387c14e9, 0x33feeddbc008975c, 0x8f7ec88111d3accc, 0xdf2f57385dbf6fdb, \
  0x200b5f2c6091581a, 0x305b4b2fa75808b2, 0xfedf00040e1be3b6, 0xb6af0b4e931f883e, 0x1590e95c8d50affc, 0x7eda7bf644088e76, 0x0ad7272038c2edfb, \
  0xbf667c9e50006770, 0xdab482aeb45c018f, 0x02fd6779083f2e92, 0x8ca8e35c720fc49f, 0x7bf644089c321b6c, 0x74c772c2edfb7eda, 0x6b9c61bbd63b920d, \
  0x1969c0c2cac96ffd, 0xdb643bf212dde95c, 0x1f8b3e3993cafcfc, 0xdeec9392b2a6b8e4, 0x5db677ec88112060, 0xb550977f59b17718, 0x5fd7309ed704b804, \
  0x2feb87aedf850be9, 0xcb7c1e29920cb1f5, 0xd51f5fb66001100c, 0x9de3f32baf770a1b, 0xff2c93f9adc2962f, 0x65671adb907e2afa, 0xbf644088d7d0db78, \
  0x7485c1d10f0fec2f, 0x795c6e65a9b805b3, 0xede514165dbf214b, 0xd6e0872ff16fbb2e, 0x16b2864dbf2013fb, 0x0140675bf3e73f80, 0xb723ff040f6d19b3, \
  0xc5b413b25fe51c35, 0x5447f6dbdfb22044, 0x6d4e7c95d2f08010, 0x9964596cee1679b8, 0xadfff42f3e4c772f, 0xd9ddb682a21c7983, 0x391ff8a06b62c8b4, \
  0x1690cd0011e6dc8d, 0xdba07f6440893361, 0x10f9acee0f3f2f7f, 0x3ca3b33592790dae, 0x6bfe2a48515f973f, 0x06d759cb60282e27, 0x61ffe8814da32497, \
  0x3480cb786926c2ad, 0x9102200adababfcd, 0x96a3c5deffb0defd, 0xc8364b4f91f5c02e, 0xddee1414f57f7e58, 0x0ec63707bd16b708, 0x3b05175d72dd2b84, \
  0x8bfd9dfbd29c5792, 0xa4706099c766b929, 0xff6c090869a532c1, 0xcd65251ad3919723, 0xa184d0b917af818c, 0x8e70ff61bdfb2700, 0xd3ec96d5487204b5, \
  0xb846eabdff7d817f, 0xae1cd9ed5c0bb836, 0x38dcb84f19606974, 0xc33f8cfb0e037ca9, 0xb71db6531bae5ddf, 0x14397dbbb844de60, 0xebc391ff9c2dd89d, \
  0xb6d94ae34d7e0fa6, 0x103fb2400a35c66a, 0xb1c98a58295b2fec, 0xdc10e17c5fdaaf46, 0xed08f6f38a1d3a5a, 0x1fe1b2d5c6b0e47f, 0x900291f85d2fa25d, \
  0xc7e4ac8793880fec, 0x09dff91d50d8c4e9, 0x12eadf1b07de9c2e, 0xdcfcf99daca771a9, 0xefdfb220447382e2, 0x3006e17e817ae3f6, 0x8c305aceffc8e885, \
  0x44f1a3990e67abb3, 0x648014aff274b2d9, 0x8d59c8fd8e2fd93f, 0xc1efffe3f1f8caa7, 0xc9fb2403d11f6bdd, 0x1eebdd87ffb7c0fe, 0x76a62b2c9e356721, \
  0x64807a2ed8e67dab, 0x914723f6c01fd93f, 0xeaf5a6cf946f1aab, 0x4fd9201e90506ced, 0x547226e47ec7fbf6, 0x7749e0f66ab2cde3, 0xfd93f64807a19faf, \
  0xf1a9b912723f6401, 0x03d0f757a3fcf945, 0x391fb1c0fec9fb24, 0x7db5ff3f5965f1a9, 0x93f64807a67e3785, 0xfe7dfa571fb47efd, 0x3eeb28fe356f98d1, \
  0x00f453d5f6fcbe18, 0xf723f60fdfb27ec9, 0xb2cfe344be19ccd6, 0x4a3b7f57b9e0e676, 0xff687dfb27ec900f, 0xd4cc867335b9c635, 0xbcef57ad3e594204, \
  0xc9fb2403d31e3b43, 0x1eafa7f27fdbef7e, 0xca902687bbd69caf, 0xe1f0debee93a63a7, 0x3defd93f64807a1d, 0x3be3258dce66b97c, 0x7434d8196a04d556, \
  0x93f64807a5a75981, 0x0f52514a72041efd, 0x936cc9543ad7967f, 0xf64fd9201e8dfda6, 0x3fc7dfda69d68fbb, 0x8b6465688d74b7f1, 0x0283fda6a94c8fbf, \
  0x8c56a395fb27ec90, 0x2234c3a156a8e1f6, 0x34dc18ff9ad91197, 0x20053ef6ac465e64, 0xf68c7a473bf64fd9, 0x95351a3b91a57601, 0x16d649c98e865a17, \
  0xde4cbf64fd920050, 0x5e432da182da1afe, 0x5ba43adcbcbda8d7, 0xb12175567fb0f49b, 0xb5fb26afd9200503, 0x390e76199f683aa1, 0xbf6875aa32c609a1, \
  0x7da51c94feaa75ae, 0x18fd8307f6480144, 0xaadd181d85eaddeb, 0x6d07b30a950d4f4a, 0x6f2eaa8db3deb7fe, 0x052254d1df355a9e, 0x18cb18fd9a2fd920, \
  0x138c62574373fdd3, 0x68d6ff6d2bcb39d3, 0xdd561bbd0990f378, 0xb08d4e5cec233eda, 0xde5cf8f97e0fc7db, 0xec8811295934a077, 0x1893188b18fd96f7, \
  0xc3b318ab18a3189b, 0x8e640e18c44e859a, 0x213f414596787ffd, 0x4549000000005f34, 0x0000826042ae444e
#define ICONS(X) \
  X(16, 306, ICON_16) \
  X(20, 366, ICON_20) \
  X(24, 439, ICON_24) \
  X(32, 503, ICON_32) \
  X(40, 655, ICON_40) \
  X(48, 1814, ICON_48) \
  X(64, 2459, ICON_64) \
  X(128, 5669, ICON_128) \
  X(256, 11126, ICON_256)
#endif
#ifdef _WIN32
// In the program file it is a resource, which is where Explorer, the taskbar and the window look for it. The layout is the one windres would make: a table for the
// kind (3: a picture, 14: the list of all sizes), under it one for the number, then one for the language, and that leads to the bytes.
#define ICON_TEXT(...) #__VA_ARGS__
#define ICON_TABLE(entries) ".long 0, 0, 0\n .short 0, " #entries "\n"
#define ICON_DOWN(id, to) ".long " #id ", .Licon_" #to " - .Licon + 0x80000000\n"
#define ICON_NUMBER(size, bytes, ...) ICON_DOWN(size, size)
#define ICON_LANGUAGE(size, bytes, ...) ".Licon_" #size ":\n" ICON_TABLE(1) ".long 0, .Licon_at" #size " - .Licon\n"
#define ICON_AT(size, bytes, ...) ".Licon_at" #size ":\n .rva .Licon_png" #size "\n .long " #bytes ", 0, 0\n"
#define ICON_LISTED(size, bytes, ...) ".byte " #size " & 255, " #size " & 255, 0, 0\n .short 1, 32\n .long " #bytes "\n .short " #size "\n"
#define ICON_PNG(size, bytes, ...) ".p2align 3\n.Licon_png" #size ":\n .quad " ICON_TEXT(__VA_ARGS__) "\n"
asm(".section .rsrc, \"dr\"\n .p2align 3\n.Licon:\n" ICON_TABLE(2) ICON_DOWN(3, pictures) ICON_DOWN(14, lists)
    ".Licon_pictures:\n" ICON_TABLE(9) ICONS(ICON_NUMBER)
    ".Licon_lists:\n" ICON_TABLE(1) ICON_DOWN(1, list)
    ICONS(ICON_LANGUAGE)
    ".Licon_list:\n" ICON_TABLE(1) ".long 0, .Licon_atlist - .Licon\n"
    ICONS(ICON_AT)
    ".Licon_atlist:\n .rva .Licon_sizes\n .long 132, 0, 0\n"
    ".Licon_sizes:\n .short 0, 1, 9\n" ICONS(ICON_LISTED)
    ICONS(ICON_PNG)
    ".text\n");
#endif

// ---- what the window needs besides Cocoa, kept apart so that it can be tried without one ----
// Everything that can be held down: key codes 0-127, then shift, control and the two mouse buttons.
enum { SRC_SHIFT = 128, SRC_RSHIFT, SRC_CTRL, SRC_RCTRL, SRC_LEFT, SRC_RIGHT, SRC_N };
static int mapKey(int code) {
  static const std::pair<int, int> k[] = {
      {99, K_PERF},
      {13, K_UP},         {126, K_UP},        {1, K_DOWN},       {125, K_DOWN}, {0, K_LEFT},   {123, K_LEFT}, {2, K_RIGHT},  {124, K_RIGHT},
      {120, K_PHONE}, {16, K_EYES}, {58, K_SMS},
      {49, K_OLLIE},      {38, K_KICK},       {40, K_HEEL},      {37, K_SHOVE}, {32, K_TRE},   {34, K_HARD},  {31, K_IMP},   {45, K_INDY},
      {46, K_METHOD},     {6, K_REPLAY},      {8, K_CAM},        {15, K_RESET}, {11, K_MUSIC}, {35, K_PAUSE}, {53, K_PAUSE}, {48, K_HELP},
      {3, K_ENTER},       {5, K_BOARD},       {4, K_HORN},       {14, K_ACT},   {12, K_Q},     {7, K_X},      {9, K_V},      {17, K_T},
      {18, K_1},          {19, K_2},          {20, K_3},         {21, K_4},     {23, K_5},     {22, K_6},     {26, K_7}, {28, K_8},     {36, K_OK},    {76, K_OK},
      {SRC_SHIFT, K_MANUAL}, {SRC_RSHIFT, K_MANUAL}, {SRC_CTRL, K_FIRE}, {SRC_RCTRL, K_FIRE}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return -1;
}
// ANSI positions in the native Mac codes shared by all windows. The phone owns Shift and repeat.
static int phoneKey(int src) {
  static const char keys[] =
      "asdfhgzxcv\0bqweryt"   // 0..17, including the ISO-only position
      "123465=97-80]ou[ip"    // 18..35
      "\rlj'k;\\,/nm.\t \x60\b";  // 36..51
  if (src >= 0 && src < (int)sizeof keys - 1) return keys[src];
  if (src == 53) return 27;
  if (src == 76) return '\n';  // keep keypad Enter distinct from Return until the phone tracks both releases
  static const int arrows[] = {256, 258, 259, 257};  // left, right, down, up
  if (src >= 123 && src <= 126) return arrows[src - 123];
  return mapKey(src) == K_MANUAL ? 260 : 0;
}
struct Held {
  bool on[SRC_N] = {}, typing[SRC_N] = {}, pad[K_COUNT]={};
  // An action stays down as long as one of its sources is: letting go of the mouse does not stop the fire that CTRL holds.
  void set(int src, bool d, Input &in) {
    if (src < 0 || src >= SRC_N || on[src] == d) return;
    on[src] = d;
    // Keep ownership through key-up, even if opening or closing the phone in between.
    const bool taking = src < SRC_LEFT && src != 99 && src != 120 && IFone::takingKeys();
    if (d ? taking : typing[src]) {
      typing[src] = d;
      const int c = phoneKey(src);
      if (!taking || !c) return;
      for (int i = 0; i < SRC_LEFT; ++i)
        if (i != src && typing[i] && phoneKey(i) == c) return;  // the other Shift key is still held
      IFone::key(c, d);
      return;
    }
    if (src == 120) {
      if (d && !pad[K_PHONE]) in.hit[K_PHONE] = true;
      in.down[K_PHONE] = d || pad[K_PHONE];
      return;
    }
    const int k = mapKey(src);
    if (d && k != K_PERF) in.any = true;
    if (k < 0) return;
    bool any = pad[k];
    for (int i = 0; i < SRC_N && !any; i++) any = on[i] && !typing[i] && mapKey(i) == k;
    if (any && !in.down[k]) in.hit[k] = true;
    in.down[k] = any;
  }
  void none(Input &in) {
    memset(on, 0, sizeof on);
    memset(typing, 0, sizeof typing);
    memset(pad,0,sizeof pad);
    in = Input();
    IFone::release();
  }
};
// Waits until the clock says t. A thread that sleeps wakes up somewhat late; by how much it has learnt from the last times, and that much is waited out awake.
template <class Now, class Nap> static void waitUntil(double t, Now now, Nap nap) {
  static double late = 3e-4;
  for (double a = now(); a < t;) {
    if (const double want = t - a - late; want > 1e-4) {
      nap(want);
      const double b = now();
      late = std::clamp(std::max((b - a - want) * 1.25, late * .97), 3e-5, .0015);
      a = b;
      continue;
    }
#if defined(__x86_64__) || defined(__i386__)
    __builtin_ia32_pause();
#endif
    a = now();
  }
}
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  bool loose = false;
#ifndef __APPLE__
  // The screen's own clock, where the system tells it. rate: pages a second by its name, edge: when it turned one, span: how long a page stays, sure: how many
  // came when they were expected, need: so many it takes to believe it, more each time it turned out wrong. Times are in seconds.
  double rate = 60, edge = 0, span = 1 / 60., heard = 0;
  int sure = 0, odd = 0, need = 12;
  // goal: the page that the picture in the making is for, next: that of the one after it, usual and most: from reading the keys to the end of the drawing, as a
  // rule and at worst lately, busy: the processor's part of it. shy: more room, because pictures came now in time and now too late.
  double goal = 0, next = 0, usual = 0, most = 0, busy = 0, shy = 0;
  double ready() const { return std::max(busy + 5e-4, usual - busy * .65); }  // both work at the same time, the graphics begin somewhat later
  int queued = 0;  // pictures that wait for their page before the last one, where the system tells
  bool told = false, eager = false;  // eager: more than 60 pictures a second
  int stay() const { return std::max(1, (int)(rate / 60 + .1)); }  // so many pages for each picture: 144 a second make 72 even ones
  bool locked() const { return sure >= need && (rate / stay() < 62 || eager); }
  double gap() const { return locked() ? stay() * span : 1 / hz; }
  double after(double t) const { return edge + ceil((t - edge) / span) * span; }  // the first page from t on
  // The screen turned a page at t.
  void page(double t) {
    heard = t;
    if (edge <= 0 || t - edge > 4 || t < edge - 4) {
      edge = t;
      sure = odd = 0;
      return;
    }
    if (t < edge + span * .5) return;
    const double n = floor((t - edge) / span + .5), miss = t - edge - n * span;
    if (fabs(miss) > .1 * span) {
      const bool was = sure >= need;
      sure = std::max(0, std::min(sure, need + 8) - 4);
      if (was && sure < need) need = std::min(need * 4, 100000);
      if (++odd > 8) edge = t, sure = odd = 0;
      return;
    }
    odd = 0;
    if (++sure > 20 * need) need = 12;
    edge += n * span + miss * .2;
    span = std::clamp(span + miss / n * .02, .985 / rate, 1.015 / rate);
  }
  // What the picture took: the processor from reading the keys on, and the graphics.
  void took(double own, double gpu) {
    const double c = own + gpu, k = usual > 0 ? .05 : 1;
    usual += (c - usual) * k;
    busy += (own - busy) * k;
    most = std::max(std::min(c, 1.9 * gap()), most + (usual - most) * .002);  // an even longer one could not have been made up for
    shy = std::max(0., shy - 2e-6);
  }
  // The number of pictures handed over that have not been on the screen yet. When it goes to and fro, they come in now just before and now just after the bell.
  void waiting(int n) {
    n = std::clamp(n - 1, 0, 3);
    if (told && n != queued) shy = std::min(.006, shy + .0004);
    queued = n;
    told = true;
  }
#endif
  void screen(double h) {
    if (!(h >= 24 && h <= 500)) h = 60;
#ifndef __APPLE__
    if (h == floor(h) && fmod(h + 1, 12) == 0) h = (h + 1) / 1.001;  // 59 is short for 59.94
    if (fabs(h - rate) > .01 * rate || h >= 62) {
      if (fabs(h - rate) > .01 * rate) edge = goal = next = 0, sure = odd = good = bad = rest = 0, eager = false, span = 1 / h;
      rate = h;
    }
    h = std::min(60., h);  // on its own clock 60 even on 100 or 144 Hz screens
#endif
    if (fabs(h - hz) < .5) return;
    hz = h;
    each = h > 90 ? 2 : 1;
    good = bad = rest = 0;
    owe = 0;
  }
  float step(double t) {
    double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
    if (meter.on && last > 0) meter.sample(dt);
    last = t;
#ifndef __APPLE__
    // With the clock of the screen the game goes from the page of one picture to that of the next, whenever the two were made.
    if (locked() && next > 0) {
      if (t + ready() > next) next = after(t + ready());
      if (goal > 0) dt = std::max(0., next - goal);
      goal = next;
      owe = 0;
      const double n = floor(dt / DT + .5);
      if (n > 0 && fabs(dt - n * DT) < .01 * dt) dt = n * DT;  // 59.94 pages a second: two ticks of the game for each, not three now and then
      return (float)std::min(dt, .05);
    }
#endif
    if (dt > .05) {
      owe = 0;
      return .05f;
    }
    const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
    off += (fabs(dt - n * P) / P - off) * .03;
    if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
    owe += dt - n * P;
    if (fabs(owe) > 2 * P) {
      owe -= dt - n * P;
      return (float)dt;
    }
    const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
    owe -= fix;
    return (float)(n * P + fix);
  }
  // ms: what the slower of processor and graphics needed for the picture.
  void cost(float ms) {
#ifdef __APPLE__
    if (hz <= 90) return;
    const double P = 1000 / hz;
    bool all = each == 1;
#else
    if (sure < need || rate / stay() < 62) return;
    const double P = 1000 * stay() * span;
    bool all = eager;
#endif
    if (rest > 0) rest--;
    if (all) {
      bad = ms > .95 * P ? bad + 3 : std::max(0, bad - 1);
      if (bad > 60) {
        all = false;
        bad = good = 0;
        rest = 1800;
      }
    } else {
#ifdef __APPLE__
      good = ms < .7 * P ? good + 1 : 0;
#else
      good = ms < .85 * P ? good + 1 : std::max(0, good - 10);  // the choice is between even ones and a 60 that does not fit into the beat of the screen
#endif
      if (good > 120 && rest <= 0) {
        all = true;
        good = bad = 0;
      }
    }
#ifdef __APPLE__
    each = all ? 1 : 2;
#else
    eager = all;
#endif
  }
#ifndef __APPLE__
  // Where a picture stays for several pages, a finished one is held back until the page before its own has turned.
  double hold(double now) const { return locked() && stay() > 1 && goal > 0 ? std::clamp(goal - span + .001 - now, 0., .05) : 0; }
  // The picture was handed over. How long to rest before the keys are read for the next one: it should be ready shortly before the screen turns to its page, or,
  // when some took much longer lately, by so much earlier. Without the screen's clock an absolute one of our own paces the pictures, to avoid the drift of timers.
  double idle(double now) {
    if (now - heard > 3) sure = 0;
    if (!locked()) {
      goal = next = 0;
      const double interval = 1 / hz;
      if (due <= 0 || last < due - interval || last > due + interval) due = last;
      due += interval;
      if (now >= due + interval) due = now;  // don't burst after a stall or restore
      return std::max(0., due - now);
    }
    const double G = gap(), lead = std::min(most + .0025 + shy, 1.9 * G);
    double on = std::max(goal, after(now) + queued * span);  // late for its page: it gets the one that comes now
    if (goal <= 0 && !told) on += 2 * span;                  // the driver may still hold some from before. They go first
    next = edge + floor((on + G - edge) / span + .5) * span;
    if (now + ready() > next) next = after(now + ready());
    // Nothing to give away when one of the two is at its limit. But no picture is made further ahead than a full queue would let it: without vertical sync nobody
    // else holds the pictures back, and each one takes the game a whole page on.
    due = next - (busy > .9 * G || usual - busy > G ? 3.5 * G : lead);
    return std::max(0., due - now);
  }
#else
  // Hold a finished picture back so it goes out on the right display beat.
  double wait(double t) {
    double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
    if (e < t || e - t > .1) e = t;
    due = e;
    return e - t;
  }
  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b) {
    if (loose) {
      slip = b - a > .0015 ? slip + 1 : 0;
      if (slip > 10) {
        loose = false;
        slip = 0;
      }
    } else {
      slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
      if (slip > 30) {
        loose = true;
        slip = 0;
      }
    }
    flip = b;
  }
#endif
};

