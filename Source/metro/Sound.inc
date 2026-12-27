// The clip and caption always have the same station index. Slot two is the door interlock.
static const char *const PA_LINES[] = {
    "Attention riders. The harbour local is delayed due to a minor disagreement on the platform.",
    "Good evening. Metro Transit reminds you that biting fellow passengers violates Rule 14.",
    "Stand clear of the closing doors, please. And the open doors. Honestly, stand clear of all doors.",
    "The fare remains $1.50 for all living passengers.",
    "An express train is bypassing this stop because the driver did not like the look of it.",
    "Unauthorized rocket use on the mezzanine will be reported to your supervisor.",
    "Please do not touch the third rail, or each other.",
    "Thank you for riding Metro Transit. Please exit through the hole in the north wall.",
    "Please step back from the yellow strip. Also from the gentleman eating the yellow strip.",
    "Service is running with minor delays while we investigate a loud chainsaw near the token booth.",
    "This station is closed for routine night cleaning. Loud explosions are part of the polish.",
    "Please offer priority seating to seniors, expectant mothers, and anyone missing a jaw.",
    "Please hold the handrail on the stairs. Some steps may be slippery due to unscheduled maintenance.",
    "Lost and found is closed until 8 AM. Please stop throwing detached limbs into the booth slot.",
    "For your comfort, the air conditioning is broken and the exits are temporarily locked.",
    "A reminder. Solicitation, panhandling, and consuming track workers are prohibited on the system."
};
static_assert(sizeof PA_LINES/sizeof *PA_LINES==DistrictAudio::Dispatch-DistrictAudio::Platform);
// ---- the ears below the street -------------------------------------------------
// Everything the parts ask for with snd.play, snd.at or noiseAt goes into the same diary as in the city; here it is placed round his head, behind whatever stands
// in between. What goes on without being asked for (steps, voices of the dead, brass on the floor, beds, music, his heart) is watched and made here.
namespace under {
struct Hush {  // a ration: so many at once, so many a second
  float n, most, rate;
  void fill(float dt) { n = std::min(most, n + rate * dt); }
  bool take() {
    if (n < 1) return false;
    n -= 1;
    return true;
  }
};
struct Throng {  // what was last heard of one of the dead
  uint32_t id = 0;
  int act = -1, stage = 0;
  float next = 0, step = 0, hp = 0;
  uint8_t gone = 0, plate = 0;
  bool dead = false, half = false, fat = false;
};
struct Ear {
  Throng z[ZMAX];
  Hush voices{3, 3, 1.5f}, feet{4, 4, 9}, brass{6, 6, 14}, knock{3, 3, 5}, meat{5, 5, 13}, gore{3, 3, 7}, teeth{1, 1, 3.4f}, stone{1, 1, 3.0f}, rage{1, 1, .4f}, radio{1, 1, .33f};
  Rng r{909};
  float wool = 0, dread = 0, paT = 1e9f, stateT = 0, heat = 0, calmT = 9, near_ = 99, occT = 0, creak = 14;
  int phase = -1, train = -1, paAt = 0, alive = 0, kills = 0, seen = 0;
  bool boss = false;
  float wall[6] = {3, 6, 40, 40, 3, 1.7f};
  int probe = 0;
  float hpWas = 100;
  float saw = 0, sawRev = 0, sawLoad = 0, sawAge = 9, volt = 0;  // sawAge: seconds since it caught
  float cueDelay=0;
  bool notice=false;
  int pendingTrain=-1;
  const char *text = nullptr;  // what the loudspeaker is saying, and for how much longer
  float slow = 1, marcyT = 0, tileT = 0, textT = 0, far_ = 1;  // far_: how much of the platform he still hears. On the stairs it stays behind
};
static Ear ear;
static void requestNotice(){ear.notice=true;}
const char *paText() { return ear.textT>0 && ear.cueDelay<=0 ? ear.text : nullptr; }
static void paSubtitle(const char *text,float seconds) {
  // Replace a stale notice, keeping unrelated queued captions intact.
  for(int i=glass.quotes-1;i>=0;--i)if(glass.quote[i].who==0){
    for(int j=i+1;j<glass.quotes;++j)glass.quote[j-1]=glass.quote[j];
    --glass.quotes;
    if(i==0)glass.quoteT=0;
  }
  caption(0,text,seconds);
  if(glass.quotes>1){
    const auto fresh=glass.quote[glass.quotes-1];
    if(glass.quoteT>0)glass.quote[0].d=std::max(.45f,glass.quote[0].d-glass.quoteT);
    if(glass.quoteT>0)glass.quote[0].voice=-1;
    for(int j=glass.quotes-1;j>0;--j)glass.quote[j]=glass.quote[j-1];
    glass.quote[0]=fresh;
  }
  glass.quoteT=0;
}

static void give(Audio::Ev e) {  // begun while time runs slowly, it is slow from the first sample on
  e.pitch *= ear.slow;
  snd.push(e);
}
// 0 in the open, 1 behind something thick: three looks, past the source's middle, over it and beside it.
static float behind(vec3 p) {
  const vec3 e = me.eye(), d = p - e;
  const float L = len(d);
  if (L < 1.6f || !space.ready()) return 0;
  const vec3 s = norm(cross(d, vec3{0, 1, 0}));
  float shut = 0;
  for (int k = 0; k < 3; k++) {
    const vec3 q = d + (k == 1 ? vec3{0, 1.1f, 0} : k == 2 ? s * (.9f + L * .04f) : vec3());
    const float l = len(q);
    phys::Hit h;
    if (space.ray(e, q / l, l - .7f, phys::ON_STATIC | phys::ON_MOVER, h, me.body)) shut += k ? .3f : .4f;
  }
  return shut;
}
struct Seat {  // how something at p sounds from here
  float vol, pan, dull, wet, wait, d;
  bool close;
};
static Seat seat(vec3 p, float reach, bool look = true) {
  const vec3 d = p - me.eye(), right = yawDir(me.yaw + PI / 2), front_ = yawDir(me.yaw);
  Seat q;
  q.d = len(d);
  const float o = look ? behind(p) : 0, away = std::max(0.f, q.d - 2.5f), a = away / reach, back = sat(-dot(norm(flat(d)), front_));
  const bool in = run.phase == RIDE || aboard(me.p), its = run.phase == RIDE || aboard(p);
  q.vol = (1 - .45f * o) / (1 + a * a);
  q.pan = clampf(dot(d, right) / (q.d + 1.2f), -.9f, .9f) * smooth(.2f, 2, q.d);
  q.dull = sat(q.d / 190 + .34f * o + .05f * back);  // what is behind him loses a little of its edge: the only front and back two speakers have
  q.wet = in && its ? .10f : .16f + .40f * smooth(3, 32, q.d) + .16f * o;
  q.wait = q.d > 14 ? q.d / 340 : 0;
  q.close = in && its;
  return q;
}
static void sound(int sfx, vec3 p, float vol, float pitch = 1, int var = -1, bool look = true) {
  const Seat q = seat(p, Ears::reach(sfx), look);
  const float v = vol * q.vol * ear.far_;
  if (v < .006f) return;
  give({sfx, var, v, q.pan, pitch, q.dull, (int)(q.wait * Audio::SR), q.close, q.wet});
}
static void self(int sfx, float vol, float pitch = 1, float pan = 0, float wet = .22f, int var = -1) { give({sfx, var, vol, pan, pitch, 0, 0, true, aboard(me.p) ? wet * .3f : wet}); }

void noiseSaw(float throttle, float load) {
  if (ear.saw <= 0) ear.sawAge = 0;
  ear.saw = 1, ear.sawRev = throttle, ear.sawLoad = load;
  if (load > .35f && ear.teeth.n > .3f && ear.stone.take()) self(SX_SAWSTONE, .50f * sat(load), ear.r.r(.9f, 1.08f), .15f);  // not in flesh, so it is in the wall
}

void noiseOpen() {
  const int pa = ear.paAt, ph = ear.phase;
  ear = Ear();
  ear.paAt = pa;
  ear.phase = run.phase == READY && ph == RIDE ? RIDE : -1;
  ear.r = Rng(run.seed * 31 + 7);
  ear.hpWas = me.hp;
  snd.below = true;
  snd.told = snd.notes;
}

void noiseMarcy(int line) {
  if(LCLine::ride==2)return;
  const bool bill = line >= MARCY_TILE && line <= MARCY_LOAD;
  if(line<0 || !snd.up[SX_MARCY].load(std::memory_order_acquire) || line>=(int)snd.bank[SX_MARCY].size())return;
  if(bill && (ear.tileT>0 || ear.textT>0 || ear.marcyT>0))return;
  if(ear.marcyT>0 || ear.textT>0){ear.pendingTrain=line;return;}
  const float wait=.22f;
  ear.marcyT = snd.bank[SX_MARCY][line].size() / Audio::SR + wait;
  if (bill) ear.tileT = 75;  // a joke that is told at every wall is a nuisance
  ear.radio.n = 0;  // her line brings its own clicks
  give({SX_MARCY, line, .58f, .035f, 1, 0, (int)(wait * Audio::SR), true, .025f});
}

static int groanOf(const Zed &z) {
  const int g = (int)(z.seed % 3);
  switch (z.kind) {
    case Z_BRUTE:
    case Z_BOSS:
      return SX_GROAN5;
    case Z_RUNNER:
      return g ? SX_GROAN4 : SX_GROAN3;
    case Z_SPITTER:
      return SX_GROAN6;
    case Z_BURSTER:
      return g ? SX_GROAN2 : SX_GROAN5;
    case Z_CRAWLER:
      return g ? SX_GROAN6 : SX_GROAN4;
    default:
      return g == 0 ? SX_GROAN1 : g == 1 ? SX_GROAN2 : SX_GROAN3;
  }
}
static float throatOf(const Zed &z) {  // the same pitch for the whole of his second life
  return (z.kind == Z_BOSS ? .72f : z.kind == Z_BRUTE ? .80f : z.kind == Z_RUNNER ? 1.12f : 1) * (.90f + .20f * ((z.seed >> 5 & 63) / 63.f));
}
static void hearDead(float dt) {
  int most = -1, mad = -1;
  float best = 1e9f, madD = 1e9f;
  ear.alive = 0, ear.boss = false, ear.near_ = 99;
  for (int i = 0; i < ZMAX; i++) {
    const Zed &z = zed[i];
    Throng &t = ear.z[i];
    if (!z.on) {
      if (t.id && t.id == z.id) {  // gone since the last tick. All at once: he burst
        int n = 0;
        for (int k = 0; k < ZP_N; k++) n += (z.gone & ~t.gone) >> k & 1;
        if (n >= 3) sound(SX_GIB, z.p + vec3{0, 1, 0}, 1.1f, z.kind == Z_BURSTER ? .82f : ear.r.r(.92f, 1.06f)), sound(SX_SPLAT, z.p, .6f, .85f);
      }
      t.id = 0;
      continue;
    }
    const vec3 mouth = z.p + vec3{0, z.act == Zed::CRAWL || z.kind == Z_CRAWLER ? .4f : 1.6f * z.scale, 0};
    const float d = len(mouth - me.eye()), k = throatOf(z), pop = ear.r.r(.96f, 1.05f);
    if (t.id != z.id) {
      t = Throng();
      t.id = z.id;
      t.next = ear.r.r(.2f, 3.5f);
      t.act = -1;
      t.hp = z.hp, t.gone = z.gone, t.plate = z.plate;
      if (z.kind == Z_BOSS) sound(SX_BOSS, mouth, 1.1f, 1);
    }
    // what has been done to him since the last tick
    const float lost = t.hp - z.hp;
    const vec3 chest = z.p + vec3{0, 1.1f * z.scale, 0};
    if (lost > .5f) {
      if (ear.saw > .5f && d < 3) {
        if (ear.teeth.take()) sound(SX_SAWBITE, chest, .8f, pop * .97f);
      } else if (held.arm != AR_BAT && ear.meat.take())
        sound(SX_FLESH1 + (int)ear.r.i(3), chest, .50f + .35f * sat(lost / 70), pop);
    }
    t.hp = z.hp;
    if (const uint8_t off = (uint8_t)(z.gone & ~t.gone)) {
      if (ear.gore.take()) off & 1 << ZP_HEAD ? sound(SX_HEADPOP, mouth, 1.05f, pop) : (sound(SX_GIB, chest, .62f, pop * 1.12f), sound(SX_BONE, chest, .6f, pop));
      t.gone = z.gone;
    }
    if (t.plate != z.plate) sound(SX_METALHIT2, chest, .7f, pop), t.plate = z.plate;
    if (z.dead) {
      if (!t.dead) {
        t.dead = true;
        if (!(z.gone & 1) && ear.voices.take()) sound(SX_SNARL1 + (int)(z.seed >> 3 & 3), mouth, .42f, k * .78f);
      }
      continue;
    }
    ear.alive++;
    ear.boss |= z.kind == Z_BOSS;
    ear.near_ = std::min(ear.near_, d);
    if (t.act != z.act) {
      t.act = z.act;
      t.half = false;
      const bool say_ = ear.voices.n > .5f || d < 5;
      switch (z.act) {
        case Zed::RISE:
        case Zed::CLIMB:
          if (say_) sound(groanOf(z), mouth, .7f, k * pop), ear.voices.n -= .5f;
          break;
        case Zed::YELL:
          sound(z.kind == Z_BOSS ? SX_BOSS : z.kind == Z_RUNNER || z.kind == Z_CRAWLER ? SX_SCREECH : SX_YELL, mouth, z.kind == Z_BOSS ? 1.05f : ear.voices.n > 1 ? .62f : .36f, k * pop);
          ear.voices.n -= 1.2f;
          t.next = 3;
          break;
        case Zed::SWIPE:
          sound(SX_SNARL1 + (int)ear.r.i(4), mouth, .52f, k * pop);
          t.next = 2.4f;
          break;
        case Zed::BITE:
          sound(SX_SNARL1 + (int)ear.r.i(4), mouth, .60f, k * pop * 1.05f);
          break;
        case Zed::SPIT:
          sound(SX_SPIT, mouth, .8f, k * pop);
          t.next = 2;
          break;
        case Zed::SLAM:
          sound(SX_YELL, mouth, .62f, k * .9f);
          break;
        case Zed::FLINCH:
        case Zed::STAGGER:
          if (ear.r.chance(.55f) && ear.voices.take()) sound(SX_SNARL1 + (int)ear.r.i(4), mouth, .5f, k * pop * 1.1f);
          break;
        case Zed::FALL:
          if (ear.knock.take()) sound(SX_LIMB, z.p, .62f, .86f * pop);
          break;
        default:
          break;
      }
    }
    if (!t.half && z.actD > 0 && z.actT > z.actD * .42f) {
      t.half = true;
      if (z.act == Zed::SWIPE) sound(SX_SWING, mouth, .55f, .85f * pop);
      if (z.act == Zed::BITE && d < 2.6f) sound(SX_BITE, mouth, .95f, k * pop);
      if (z.act == Zed::SLAM) sound(SX_TRAINHIT, z.p, .9f, .9f), sound(SX_RUBBLE, z.p, .4f, 1.5f);
    }
    if (z.kind == Z_BURSTER && (z.swell > .05f || z.fuse >= 0) && !t.fat) t.fat = true, sound(SX_SWELL, mouth, 1, 1);
    if (z.stage > t.stage) {  // he has lost his temper. When they do so together, the nearest speaks for them
      if (z.kind == Z_BOSS) sound(SX_BOSS, mouth, 1, .94f);
      else if (d < madD) madD = d, mad = i;
    }
    t.stage = z.stage;
    // What comes from behind while he looks the other way is a little louder than it should be: his neck knows. It has its own ration of steps, too
    const float rear = 1 + .7f * sat(-dot(norm(flat(mouth - me.eye())), yawDir(me.yaw))) * smooth(10, 5, d);
    // feet, from the same phase that moves the legs: two steps in a turn of 2 pi
    const float sp = len(flat(z.v));
    if (sp > .25f && z.act != Zed::RISE && d < 17) {
      const float s = floorf(z.phase / PI);
      if (s != t.step) {
        t.step = s;
        if (d < 6 ? ear.feet.n > -2 : ear.feet.n > 2.2f) {
          ear.feet.n -= 1;
          const bool big = z.kind == Z_BRUTE || z.kind == Z_BOSS;
          sound(big ? SX_LANDTILE : sp > 2.6f ? SX_STEP_TILE : SX_SHUFFLE, z.p, (big ? .60f : sp > 2.6f ? .42f : .38f) * rear, big ? .72f : pop * (z.kind == Z_ARMOR ? .85f : 1), -1, d < 12);
          if (z.kind == Z_ARMOR && ear.r.chance(.4f)) sound(SX_STEP_METAL, z.p, .3f, 1.3f);
        }
      }
    }
    t.next -= dt;
    if (t.next < 0 && d < best && (z.act == Zed::IDLE || z.act == Zed::WALK || z.act == Zed::RUN_ || z.act == Zed::CRAWL)) best = d, most = i;
  }
  if (mad >= 0 && ear.rage.take()) {
    const Zed &z = zed[mad];
    const vec3 mouth = z.p + vec3{0, z.act == Zed::CRAWL || z.kind == Z_CRAWLER ? .4f : 1.6f * z.scale, 0};
    if (z.kind == Z_BRUTE) sound(SX_YELL, mouth, .52f, throatOf(z) * .95f);
    else sound(ear.r.chance(.3f) ? SX_YELL : SX_SCREECH, mouth, .55f, throatOf(z) * ear.r.r(.94f, 1.06f));
    ear.voices.n -= .5f, ear.z[mad].next = 3;
  }
  if (most >= 0 && ear.voices.take()) {  // the nearest who has something to say says it; the others wait their turn
    const Zed &z = zed[most];
    const vec3 mouth = z.p + vec3{0, z.kind == Z_CRAWLER ? .4f : 1.6f * z.scale, 0};
    const bool hot = best < 7 && (z.act == Zed::RUN_ || ear.r.chance(.45f));
    sound(hot ? SX_SNARL1 + (int)(z.seed >> 3 & 3) : groanOf(z), mouth, hot ? .48f : best > 18 ? .85f : .52f, throatOf(z) * ear.r.r(.95f, 1.06f));
    ear.z[most].next = ear.r.r(2.2f, 5.5f) * (z.act == Zed::RUN_ ? .6f : 1) + ear.alive * .10f;
  }
}

static void hearHim() {
  if (me.hp < ear.hpWas - 1.5f && me.hp > 0) self(SX_GASP, .30f + .2f * sat((ear.hpWas - me.hp) / 25), ear.r.r(.94f, 1.05f), 0, .1f);
  ear.hpWas = me.hp;
}

static void hearThings() {  // what falls, by itself or because somebody hit it
  int n = 0;
  for (const phys::Knock &k : space.knocks()) {
    if (++n > 24) break;
    if (k.speed < 1.1f) break;  // hardest first
    const bool ca = k.userA == U_CASING, cb = k.userB == U_CASING;
    const float s = sat(k.speed / 9), p = ear.r.r(.94f, 1.07f);
    if (ca || cb) {
      if (ear.brass.take()) sound((ca ? k.subA : k.subB) == AR_SHOTGUN ? SX_SHELLCASE : SX_CASING1 + (int)ear.r.i(3), k.p, .15f + .22f * s, p, -1, false);
    } else if (k.layerA == phys::LIMB || k.layerB == phys::LIMB) {
      if (k.speed > 2.2f && ear.knock.take()) sound(k.userA == U_GIB || k.userB == U_GIB ? SX_SPLAT : SX_LIMB, k.p, .14f + .5f * s, k.userA == U_GIB || k.userB == U_GIB ? 1.2f * p : lerpM(1.12f, .86f, s) * p);
    }
  }
}

static void hearStory(float dt) {  // phases, the train, the loudspeaker, how afraid he should be
  const TrainState tr = trainState();
  if (ear.phase != run.phase) {
    const int was = ear.phase;
    ear.phase = run.phase;
    ear.stateT = 0;
    switch (run.phase) {
      case FIGHT:
        self(SX_WAVE, .62f, run.wave % 5 == 0 ? .84f : 1);
        ear.heat = .25f;
        break;
      case CLEAR:
        if (was != BOARD) self(SX_CLEAR, .50f);  // else he has only got off again
        ear.paT = tr == TR_OPEN ? 5.5f : 1e9f;  // otherwise when the train stands
        break;
      case DOWN:
        ear.paT = .3f;
        break;
      case RIDE:
        ear.paT = 1.5f;  // before the brakes come on again
        break;
      case DEAD:
        self(SX_DEATH, .85f);
        break;
      default:
        break;
    }
  }
  ear.stateT += dt;
  const float up_ = run.phase == UP ? 1 - smooth(.1f, 1.3f, run.t) : run.phase == DEAD ? 1 - .65f * smooth(1.5f, 6, run.t) : 1;
  ear.far_ += (up_ - ear.far_) * std::min(1.f, dt * 20);
  // Reserve one intelligible announcement at a time. Never start a second
  // notice over a departure or allow a damage report to mask the platform.
  ear.textT=std::max(0.f,ear.textT-dt);
  ear.marcyT=std::max(0.f,ear.marcyT-dt);
  ear.tileT-=dt;
  const bool shut_=tr==TR_CLOSING && ear.train!=tr && run.phase!=FIGHT && fabsf(trainNoise().x-me.p.x)<60;
  if(ear.train!=tr && tr==TR_OPEN && run.phase==CLEAR)ear.paT=3.5f;
  ear.train=tr;
  if(ear.cueDelay>0 && (ear.cueDelay-=dt)<=0 && ear.textT>0 && LCLine::ride!=2)
    paSubtitle(ear.text,ear.textT);
  if(ear.pendingTrain>=0 && run.phase!=CLEAR)ear.pendingTrain=-1;
  if(!shut_ && ear.pendingTrain>=0 && ear.marcyT<=0 && ear.textT<=0){
    int line=ear.pendingTrain;
    ear.pendingTrain=-1;
    noiseMarcy(line);
  }
  constexpr int N=sizeof PA_LINES/sizeof *PA_LINES;
  if(!ear.paAt)ear.paAt=1+(int)(run.seed%N);
  const bool idle=ear.notice && (run.phase==READY||run.phase==CLEAR||run.phase==FIGHT);
  ear.notice=false;
  const bool window=run.phase==DOWN || run.phase==CLEAR || (run.phase==RIDE && tr!=TR_COMING);
  if(window)ear.paT-=dt;
  const bool available=ear.marcyT<=0 && ear.textT<=0 && ear.pendingTrain<0 && !captionOn();
  if((shut_ || (available && (idle || (window && ear.paT<=0)))) &&
      snd.up[SX_PA].load(std::memory_order_acquire) && snd.bank[SX_PA].size()==N &&
      !(LCLine::ride==2 && VO::active())){
    int k=shut_?2:-1;
    for(int n=0;n<N && k<0;++n){
      const int j=(ear.paAt++*5)%N;
      float seconds=snd.bank[SX_PA][j].size()/Audio::SR;
      if(j==2 || (run.phase==DOWN && seconds>4.5f) || (run.phase==FIGHT && seconds>4.5f))continue;
      k=j;
    }
    ear.paT=ear.r.r(26,44);
    if(k>=0){
      const bool in=aboard(me.p)||run.phase==RIDE;
      const float lead=std::max(in?(shut_?.49f:.20f):shut_?.52f:run.phase==DOWN?.02f:.84f,ear.marcyT+.025f);
      if(!in && !shut_ && lead>.6f)sound(SX_CHIME,{floorf(me.p.x/12+.5f)*12,3.8f,1},.30f,1,-1,false);
      const float gain=in?.54f:run.phase==FIGHT?.46f:run.phase==DOWN?.62f:.78f;
      give({SX_PA,k,gain,.042f,1,in?0.f:.025f,(int)(lead*Audio::SR),in,in?.048f:.18f});
      ear.text=PA_LINES[k];
      ear.cueDelay=lead;
      ear.textT=lead+snd.bank[SX_PA][k].size()/Audio::SR;
    }
  }
  // how hot the fight is: how many, how near, how much has been fired and lost
  const float want = sat(ear.alive / 14.f) * .45f + sat((14 - ear.near_) / 12) * .35f + (1 - sat(me.hp / 60)) * .3f + (run.kills > ear.kills ? .3f : 0);
  ear.kills = run.kills;
  ear.heat += (want - ear.heat) * (1 - expf(-dt * (want > ear.heat ? 1.6f : .22f)));
  ear.calmT = ear.alive ? 0 : ear.calmT + dt;
  ear.wool = std::max(0.f, ear.wool - dt * .45f);
  ear.saw = std::max(0.f, ear.saw - dt * 5);
  ear.sawAge += dt;
  if ((ear.creak -= dt) < 0) ear.creak = ear.r.r(16, 40), sound(SX_GROAN, {me.p.x + ear.r.r(-30, 30), 4, 3}, .16f, ear.r.r(.6f, .8f), -1, false);
}

void noiseTick(float dt) {
  for (Hush *h : {&ear.voices, &ear.feet, &ear.brass, &ear.knock, &ear.meat, &ear.gore, &ear.teeth, &ear.stone, &ear.rage, &ear.radio}) h->fill(dt);
  hearStory(dt);
  hearHim();
  if (ear.far_ > .01f) hearDead(dt);
  if (++ear.seen % 2 == 0 && ear.far_ > .01f) hearThings();  // the bodies are moved at 60 Hz
}

// Parts that were written with the city's sounds in mind get the ones made for this place. False: that sound is made here already.
static bool fits(Audio::Note &q) {
  const bool his = q.where != Audio::AT_PLACE;
  switch (q.sfx) {
    case SX_STEP:
      q.sfx = SX_STEP_TILE;
      return true;
    case SX_LAND:
      q.sfx = SX_LANDTILE;
      return true;
    case SX_RADIO:
      return ear.radio.take();
    case SX_PASSED:
    case SX_FAILED:
      return false;
    case SX_BAIL:
      return !his;
    case SX_PUNCH:
      q.vol *= .8f;
      return true;
    case SX_SPRAY:
      q.vol *= .7f;
      return true;
    case SX_CASH:
      q.sfx = SX_BUY, q.pitch = 1;
      return true;
    case SX_OOH:
      q.sfx = SX_GROAN2, q.pitch *= 1.3f;
      return true;
    case SX_HORN:
      q.sfx = SX_TRAINHORN, q.pitch = 1;
      return true;
    case SX_BELL:  // the train's two notes are one sound here
      if (q.pitch < .6f) return false;
      if (q.pitch > 1.05f) q.sfx = SX_CHIME, q.pitch = 1;
      return q.pitch != .89f;
    case SX_DOOR:
      if (!his) q.sfx = SX_DOORS, q.pitch = q.pitch < .78f ? .95f : 1;
      return true;
    case SX_SKID:
      q.sfx = SX_SHUFFLE, q.vol *= 1.5f, q.pitch = .8f;
      return his;
    case SX_THUNDER:
    case SX_JOINT:
      return his;
    case SX_GLASS:
      if (q.vol > .6f && q.pitch < 1.05f) q.sfx = SX_GLASSPANE;
      return true;
    case SX_POP:
      if (!his) q.sfx = SX_LAMPPOP, q.pitch = ear.r.r(.92f, 1.08f);
      return true;
    case SX_CHIP:
      q.sfx = (int16_t)(q.vol > .9f ? SX_TILE4 : SX_TILE1 + ear.r.i(4)), q.vol = std::min(1.3f, q.vol * 1.6f);  // what he breaks he wants to hear break
      return true;
    case SX_DEBRIS:
      q.sfx = q.vol > .9f ? SX_TILES : SX_TILE3;
      return true;
    case SX_CLANK:
      if (!his && q.vol <= .5f) q.sfx = (int16_t)(SX_METALHIT1 + ear.r.i(3));
      return true;
    case SX_SHOT:
      q.sfx = SX_PISTOL9;
      return true;
    case SX_SMG:
      q.sfx = SX_SMG9;
      return true;
    case SX_ROCKET:
      q.sfx = SX_LAUNCH;
      return true;
    case SX_BOOM:
      q.sfx = SX_ROCKETBANG;
      return true;
    case SX_RICO:
      q.sfx = (int16_t)(ear.r.chance(.3f) ? SX_RICO1 + ear.r.i(3) : SX_METALHIT1 + ear.r.i(3));
      return true;
    default:
      return true;
  }
}
void noiseScene(Scene &s) {
  const float keep = s.master;
  s.hum = s.core = s.day = s.street = 0;
  s.slow = ear.slow = clampf(powf(run.slow, .62f), .34f, 1);  // the last one of a wave falls slowly, and sounds like it
  s.master = keep * .80f;  // the fight goes on for half an hour, and a rocket needs somewhere to go
  snd.below = true;
  // what the others asked for since the last picture
  static Audio::Note lately[8];
  static int late = 0;
  for (long i = std::max(snd.told, snd.notes - Audio::NOTES); i < snd.notes; i++) {
    Audio::Note q = snd.note[i % Audio::NOTES];
    if (!fits(q)) continue;
    bool twin = false;
    if (q.sfx != SX_PISTOL9 && q.sfx != SX_SMG9)
      for (Audio::Note &o : lately)
        if (o.sfx == q.sfx && q.t >= o.t && q.t - o.t < .05f && dot(o.p - q.p, o.p - q.p) < 1) twin = true;
    if (twin) continue;
    lately[late++ & 7] = q;
    if (q.sfx >= SX_HIT && q.sfx <= SX_RADIO)  // for him alone, and a moment late, so that they fall into the gap behind the shot
      give({q.sfx, -1, q.vol, 0, q.pitch, 0, q.sfx == SX_RADIO ? 0 : (int)(.040f * Audio::SR), true, 0});
    else if (q.where == Audio::AT_PLACE) {
      if (q.sfx == SX_ROCKETBANG || q.sfx == SX_BOOM) {
        const float d = len(q.p - me.eye());
        ear.wool = std::max(ear.wool, sat(1.25f - d / 9) * std::min(1.f, q.vol));
        sound(SX_TILES, q.p, .55f * q.vol, ear.r.r(.85f, 1));
      }
      sound(q.sfx, q.p, q.vol, q.pitch);
    } else
      give({q.sfx, -1, q.vol, q.pan, q.pitch, 0, 0, true, q.where == Audio::AT_SCREEN ? 0 : aboard(me.p) ? .08f : .30f});
  }
  snd.told = snd.notes;

  Cave &b = s.below;
  b.on = 1;
  const bool ride = run.phase == RIDE, in = aboard(me.p), quiet = run.phase == DEAD || run.phase == UP || run.phase == DOWN;
  const float sp = trainSpeed();
  const TrainState tr = trainState();
  const bool doors = tr == TR_OPEN;
  b.car = in ? doors ? .55f : 1 : 0;
  s.inside = in ? doors ? .10f : ride ? .55f : .45f : 0;
  // the walls round him, two looks a picture
  static const vec3 W6[6] = {{0, 0, -1}, {0, 0, 1}, {-1, 0, 0}, {1, 0, 0}, {-.7f, .2f, .68f}, {.7f, .2f, -.68f}};
  for (int k = 0; k < 2 && space.ready(); k++, ear.probe = (ear.probe + 1) % 6) {
    phys::Hit h;
    const vec3 d = norm(W6[ear.probe]);
    ear.wall[ear.probe] = space.ray(me.eye(), d, 80, phys::ON_STATIC | phys::ON_MOVER, h, me.body) ? h.t : 80;
  }
  for (int k = 0; k < 6; k++) s.wall[k] = in ? 90 : ear.wall[k];
  b.tunnel = sat((fabsf(me.p.x) - PLAT_X) / 10);
  // fans stand behind the wall every 32 m, tubes hang every 8 m over the platform; every fifth is on its way out
  const vec3 right = yawDir(me.yaw + PI / 2);
  auto place = [&](vec3 p, float reach, float &g, float &pan) {
    const vec3 d = p - me.eye();
    const float L = len(d);
    g = 1 / (1 + (L / reach) * (L / reach));
    pan = clampf(dot(d, right) / (L + 1), -.9f, .9f);
  };
  const float fx_ = floorf(me.p.x / 32 + .5f) * 32, lx = floorf(me.p.x / 8 + .5f) * 8;
  float g = 0;
  place({fx_, 3.6f, BACK_Z}, 7, g, b.ventPan);
  b.vent = (in ? .05f : .14f + .26f * g) * (quiet ? .4f : 1);
  place({lx, CEIL_Y - .3f, 0}, 1.9f, g, b.lampPan);
  b.lamp = in ? .020f : .11f * g * smooth(PLAT_X + 4, PLAT_X - 2, fabsf(me.p.x));
  b.lampBad = ((int)(lx / 8) + 40) % 5 == 2 ? .45f : 0;
  b.drip = in ? 0 : .55f + b.tunnel * 1.2f;
  b.rats = in || ear.alive > 4 ? 0 : .06f + .1f * b.tunnel;
  b.talk = ear.textT > 0 || ear.marcyT > 0 ? 1 : 0;
  b.dread = quiet ? .10f : in ? .04f : .16f + .16f * ear.heat;
  // the train and the air it pushes ahead of it through the tube
  if (sp > .05f || tr == TR_COMING || tr == TR_GOING || tr == TR_CLOSING) {
    const vec3 at = trainNoise();
    const Seat q = seat(at + vec3{0, 1, 0}, 16, false);
    if (in)
      b.ride = .34f * sat(sp / 5), b.trainV = sp;
    else {
      b.trainV = std::max(sp, tr == TR_COMING ? 6.f : 0);
      b.train = .62f * ear.far_ * std::min(1.f, q.vol * 1.25f) * sat(.15f + b.trainV / 11);
      b.trainPan = q.pan, b.trainDull = sat(q.d / 120);
      b.wind = tr == TR_COMING ? .42f * sat(1.2f - q.d / 130) * sat(sp / 6) : .12f * sat(sp / 9) * q.vol, b.windPan = q.pan;
    }
  }
  if (doors) b.wind = std::max(b.wind, .03f);
  // the saw in his hands
  if (ear.saw > 0) {
    // SX_SAWSTART has an engine of its own in it. This one takes over where that one settles down, or, when he squeezes, once that one has revved up: there must not be two
    const float here = std::max(smooth(1.15f, 1.65f, ear.sawAge), smooth(.62f, .92f, ear.sawAge) * smooth(.25f, .7f, ear.sawRev));
    s.saw = (.26f + .24f * ear.sawRev + .10f * ear.sawLoad) * sat(ear.saw * 4) * here, s.sawPan = .18f, s.sawRev = ear.sawRev, s.sawLoad = ear.sawLoad;
  }
  // the rail gun: its hum lives as long as the charge grows
  const float volt = held.arm == AR_RAIL ? held.charge : 0;
  b.volt = volt > 0 && volt >= ear.volt ? 1 : 0;
  ear.volt = volt;
  // his own state
  const float hurt = sat((38 - me.hp) / 30) * (run.phase == DEAD ? 0 : 1);
  b.heart = hurt > 0 ? 1.15f + .95f * hurt : 0;
  b.muffle = std::max(ear.wool, run.phase == DEAD ? .5f : .28f * hurt * hurt);
  // which song
  b.heat = sat(ear.heat);
  b.score = run.phase == DEAD ? 5 : quiet || !run.on() ? 0 : ear.boss ? 4 : run.phase == FIGHT ? ear.alive && (ear.stateT > .7f) ? 3 : ear.calmT > 3 ? 2 : 3 : run.phase == READY && run.wave > 0 ? 2 : 1;
}
}  // namespace under
