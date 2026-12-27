// ---- the night shift: phases, moving about, waves, money, saving ----------------
namespace under {
// ---- what is said ----
static const char *const WAVE_SAY[][2] = {
    {"Light Foot Traffic", "Just a few stragglers. Warm up the bat."},
    {"Evening Local", "Small cluster near the stairs. Easy money."},
    {"Off-Peak Rush", "A few more wandered up from the underpass."},
    {"Transfer Crowd", "Doors opened on track two. Keep your elbows up."},
    {"Delayed Express", "They have been waiting forty minutes and it shows."},
    {"Platform Crowding", "Okay, that is more than the brochure promised."},
    {"Signal Failure", "Lights are flickering and the big ones heard you."},
    {"Turnstile Breach", "They stopped paying the fare altogether now."},
    {"Unscheduled Stop", "Whole train just emptied. Do not back into a wall."},
    {"Dispatch Alert", "Marcy here. My screen is solid red. Use the heavy stuff."},
    {"All Tracks Full", "Even the rats are heading up to the street."},
    {"HR Advisory", "Legal says we cannot call this an outbreak. Good luck."},
    {"Total Gridlock", "Forget the tiles. Forget the columns. Just keep firing."},
    {"End Of The Line", "Everything under Halcyon is here. Nobody is coming."},
    // further than the brochure goes: these take turns
    {"After Hours", "Time and a half does not apply to contractors. Keep swinging."},
    {"Night Owl Service", "The rest of the city sleeps. This part gave it up."},
    {"Fare Hike", "They heard about it. They are taking it out on you."},
    {"Double Shift", "Dispatch went home. The relief took one look and went home too."},
    {"Capacity Study", "An engineer came down to count them. Say hello if you see him."},
    {"Holiday Schedule", "Every train is running, every train is full, and nobody is off."},
};
const char *const *waveSay(int w) {
  static const int N = sizeof WAVE_SAY / sizeof *WAVE_SAY, OVER = 14;
  w = std::max(0, w - 1);
  return WAVE_SAY[w < N ? w : OVER + (w - OVER) % (N - OVER)];
}
static const char *const KIND_SAY[Z_N][2] = {
    {"Straphanger", "Still clutching a folded tabloid. Walks at exact Lowmarket sidewalk speed."},
    {"Door Catcher", "Heard the chimes from half a block away and will not miss this train."},
    {"Three-Seater", "Takes up three seats and most of a stairway. Slow, stubborn, hits like a cab."},
    {"Tunnel Spitter", "Clears his throat from forty feet out. Worse than the ceiling drip at Nest Court."},
    {"Fare Crawler", "Lost both legs, still refuses to pay $1.50. Check the floor before reloading."},
    {"Gasbag", "Ate a questionable midnight hot dog in 2081 and never forgave anybody. Keep back."},
    {"Union Hardhat", "Steel cap, bright vest, forty years of seniority. Body shots just annoy him."},
    {"The Conductor", "Still pointing at the zebra board with one hand and throwing punches with the other."},
};
static const char *const RIDE_SAY[] = {
    "Fluorescents flicker. A lone newspaper rolls down the aisle. Next stop is worse.",
    "Doors shut with a sigh. You wipe grease off the shotgun and check the fare map.",
    "No conductor in the cab, yet the train still hits every bump right on schedule.",
    "Your IFONE buzzes in the tunnel: one bar of signal and a fresh bill for tile grout.",
    "You sit on the orange plastic bench. Your sneakers stick to something you hope is soda.",
    "Sparks flash past the scratched glass. Somebody wrote \"GET OUT\" in the window grime.",
    "The car smells like wet steel and spent shells. Still the quietest ride in Halcyon.",
    "Brakes shriek in the dark. The doors are about to open and they already hear you.",
};
static const char *const DEATH_SAY[] = {
    "Shift terminated early. Unbanked pay adjusted.",
    "Marcy marked you as a no-show for the back half.",
    "You woke up on the curb with lighter pockets.",
    "Ambulance fee deducted. Nobody called one.",
    "Platform still open. Try dodging next time.",
    "Lost your nerve and half your take.",
    "Dragged upstairs by a guy who kept your change.",
    "Note from HR: dying voids your surge bonus.",
    "The express did not wait for you.",
};
static const char *const EXIT_SAY[] = {
    "Back on the street. Cold air never smelled so good.",
    "Cash banked. Do not spend it all on bad coffee.",
    "You lock the gate behind you. Tomorrow's problem.",
    "Marcy sent a thumbs-up and a $6 logout fee.",
    "Pockets heavy, shoes ruined. Decent Tuesday.",
    "Rent is covered. Nobody upstairs needs to know.",
    "Five stars from Dispatch. Zero stars from the tiles.",
    "Up the stairs, into the neon. Still got all ten fingers.",
};
// By day the gate stays shut and says why.
static const char *const GATE_SAY[] = {
    "Closed for routine day cleaning. The dead keep office hours: after dark.",
    "Gate's shut. HEADHUNT opens when the sun clocks out.",
    "Locked. The sign says BACK AT NIGHTFALL, in marker, and maybe not marker.",
    "The living have the platform until dark. They are worse, and nobody pays for them.",
    "Padlocked. Marcy has the key and is not up yet.",
};

// ---- what HEADHUNT sells ----
enum Up { UP_DAMAGE, UP_RATE, UP_MAG, UP_RELOAD, UP_RECOIL, UP_HP, UP_ARMOR, UP_REGEN, UP_SPEED, UP_FUEL, UP_SAW, UP_ROCKETS, UP_RADIUS, UP_PAY, UP_CRIT, UP_REVIVE, UP_OVER, UP_N };
struct Ware {
  const char *key, *name, *blurb;
  int most;
  float price, grow;  // of the first level, and by how much each further one costs more
};
static const Ware WARE[UP_N] = {
    {"damage", "Hot-Load Brass", "Uncle Morty's basement reloads. Voided three warranties before noon.", 5, 90, 1.78f},
    {"fire rate", "Hair Trigger", "Filed down with a bodega nail file. Cycles faster than a yellow cab light.", 5, 110, 1.78f},
    {"magazine size", "Duct-Tape Mag", "Two clips taped together. Looks cheap, holds more, annoys compliance.", 5, 70, 1.70f},
    {"reload speed", "Fast Hands", "Practiced on stuck turnstiles. Shaves precious seconds off every reload.", 5, 60, 1.70f},
    {"recoil control", "Rubberized Grip", "Bicycle inner tube wrapped tight. Keeps your muzzle off the ceiling tiles.", 5, 50, 1.65f},
    {"max health", "Midnight Bagel", "Dense enough to stop a screwdriver. Adds stubborn Rustline durability.", 5, 80, 1.74f},
    {"armour", "Phonebook Vest", "Two thick phonebooks under a hoodie. Turns bites into very rude bruises.", 5, 100, 1.78f},
    {"regeneration", "Bodega Coffee", "Blue paper cup, three sugars. Slowly patches whatever the subway took out.", 5, 120, 1.83f},
    {"move speed", "Fresh High-Tops", "New tread for wet tile. Outrun the express and most of the crowd.", 5, 70, 1.70f},
    {"saw fuel", "2-Stroke Reserve", "Siphoned from a parked moped in Rustline. Keeps the chain saw singing longer.", 5, 120, 1.65f},
    {"saw damage", "Carbide Teeth", "Bought off a guy behind a hardware van. Chews through vests and bad attitudes.", 5, 140, 1.70f},
    {"rocket count", "Extra Tube", "Strapped to your backpack. Adds more rockets and twice the liability.", 5, 180, 1.70f},
    {"rocket radius", "Wide-Blast Cap", "Clears a whole platform at once. Marcy will cry when she sees the tile bill.", 5, 200, 1.74f},
    {"pay multiplier", "Peak-Hour Tier", "Unlocks Gold Contractor status. Same biting, noticeably better per-head math.", 5, 120, 1.92f},
    {"crit chance", "Clean Sightline", "Chalk on the front post. Turns lucky panic shots into clean headshots.", 5, 90, 1.78f},
    {"revive once per run", "Pouch Defib", "Fell off a truck, kicks your heart back on once. Do not drop it in a puddle.", 1, 900, 1.00f},
    {"overtime", "Overtime", "Time and a half for a man who owns everything. No upper limit, no union.", 0, 800, 1.26f},
};
static const Ware GUN[AR_N] = {
    {"arm_0", "Slugger", "Came with the apartment.", 1, 0, 1},
    {"arm_1", "Sergeant 9", "Serial number filed off, trigger mostly on.", 1, 0, 1},
    {"arm_2", "Minuteman SMG", "Fifteen rounds a second. Accuracy sold separately.", 1, 220, 1},
    {"arm_3", "Neighbor 12 Shotgun", "The tool named in paragraph three of your contract.", 1, 620, 1},
    {"arm_4", "Timberjack Chain Saw", "For the commuter who will not take a hint.", 1, 1350, 1},
    {"arm_5", "Mule 84 Launcher", "Billed by the square foot.", 1, 2500, 1},
    {"arm_6", "Third Rail Gun", "625 volts, one trigger, no returns.", 1, 5200, 1},
};
static const Ware REFILL = {"refill", "Bodega Ammo Run", "Fills every pocket. The guy does not ask.", 0, 60, 1};
static const Ware MEDIC = {"medic", "First Aid Tin", "Gauze, iodine, one bandage with cartoon ducks. Full health and a fresh vest.", 0, 50, 1};

int upgradeCount() { return AR_N - AR_SMG + UP_N + 2; }
Upgrade upgradeAt(int i) {
  Upgrade u{"", "", "", 0, 0, -1};
  if (i < 0 || i >= upgradeCount()) return u;
  const int guns = AR_N - AR_SMG;
  if (i < guns) {
    const int a = AR_SMG + i;
    const Ware &w = GUN[a];
    const bool mine = career.arms >> a & 1, next = a == AR_SMG || (career.arms >> (a - 1) & 1);
    return {w.key, w.name, w.blurb, mine, 1, mine || !next ? -1 : (long)w.price, (long)w.price};
  }
  if (i == guns + UP_N) {
    const long p = (long)(REFILL.price + 8 * std::max(0, run.wave - 1));
    return {REFILL.key, REFILL.name, REFILL.blurb, 0, 0, p, p};
  }
  if (i == guns + UP_N + 1) {
    const long p = (long)(MEDIC.price + 22 * std::max(0, run.wave - 1));
    return {MEDIC.key, MEDIC.name, MEDIC.blurb, 0, 0, me.hp >= st.hp - .5f && me.armor >= st.armor - .5f ? -1 : p, p};
  }
  const Ware &w = WARE[i -= guns];
  const int l = career.level[i];
  if (!w.most) {  // the one without an end: ten holes to a card, and then a new card. For whoever owns the last gun
    const long p = (long)(roundf(w.price * powf(w.grow, (float)std::min(l, 40)) / 50) * 50);
    return {w.key, w.name, w.blurb, l % 10, 10, career.arms >> AR_RAIL & 1 ? p : -1, p};
  }
  const long p = (long)(roundf(w.price * powf(w.grow, (float)l) / 5) * 5);
  return {w.key, w.name, w.blurb, l, w.most, l >= w.most ? -1 : p, p};
}
long bank() { return hero.cash + run.pay; }
long takeaway() { return bank() - (run.phase == FIGHT ? run.pay / 5 : 0); }
// What the levels make of a cleaner.
static void outfit() {
  const int *l = career.level;
  Stats s;
  s.damage = (1 + .20f * l[UP_DAMAGE]) * (1 + .04f * l[UP_OVER]);
  s.rate = 1 + .10f * l[UP_RATE];
  s.mag = 1 + .20f * l[UP_MAG];
  s.reload = 1 + .16f * l[UP_RELOAD];
  s.recoil = 1 - .13f * l[UP_RECOIL];
  s.hp = 100 + 25.f * l[UP_HP];
  s.armor = 20.f * l[UP_ARMOR];
  s.regen = 1.6f * l[UP_REGEN];
  s.speed = 1 + .045f * l[UP_SPEED];
  s.fuel = 1 + .25f * l[UP_FUEL];
  s.saw = 1 + .25f * l[UP_SAW];
  s.rockets = 3 + l[UP_ROCKETS];
  s.rocketR = 1 + .12f * l[UP_RADIUS];
  s.pay = 1 + .12f * l[UP_PAY] + .04f * l[UP_OVER];
  s.crit = .05f + .05f * l[UP_CRIT];
  s.revive = l[UP_REVIVE];
  st = s;
}
static struct Ledger {  // where the money of this descent came from and went to; for the pay slip
  long heads = 0, tips = 0, combos = 0, waves = 0, job = 0, bill = 0, spent = 0, late = 0;
  long shift = 0;  // what the stairs pay on top for staying on: it grows with each train and is gone when he dies
} ledger;
bool upgradeBuy(int i) {
  const Upgrade u = upgradeAt(i);
  if (u.price < 0 || bank() < u.price) {
    snd.play(SX_CLICK, .5f, 0, .6f);
    return false;
  }
  const long own = std::min(run.pay, u.price);
  run.pay -= own;
  hero.cash -= u.price - own;
  ledger.spent += u.price;
  const int guns = AR_N - AR_SMG;
  if (i < guns) {
    career.arms |= 1u << (AR_SMG + i);
    gunsGive(AR_SMG + i);
  } else if (i == guns + UP_N)
    gunsRefill(1);
  else if (i == guns + UP_N + 1)
    me.hp = st.hp, me.armor = st.armor;
  else {
    const Stats was = st;
    career.level[i - guns]++;
    outfit();
    me.hp += std::max(0.f, st.hp - was.hp);
    me.armor += std::max(0.f, st.armor - was.armor);
  }
  snd.play(SX_CASH, .7f, 0, 1.1f);
  return true;
}
static int levels() {
  int n = 0;
  for (int k = 0; k < UP_N; k++) n += career.level[k];
  return n;
}

// ---- the stations and their stairs in the city ----
struct Stop {
  int av, n;
  const char *name;
};
// In the order the trains go: a loop through town, so that each ride ends near where the last one did.
static constexpr Stop STOPS[]={
  {11,38,"Lowmarket"},
  {12,37,"Silk Steps"},
  {7,35,"Blackwater"},
  {7,39,"Rustline"},
  {1,41,"Cinderfields"},
  {3,41,"The Span"},
  {8,44,"The Current"},
  {11,48,"Greenhollow"},
  {19,47,"Glassworks"},
  {17,45,"Afterglow"},
  {16,43,"Lantern Row"},
  {14,42,"The Exchange"},
  {13,41,"Spire Core"},
  {19,40,"The Stacks"},
  {18,39,"Nest Court"},
  {20,35,"Drowned Quarter"},
  {21,34,"Last Ferry"}};
static const int STOP_N = sizeof STOPS / sizeof *STOPS;
int stationCount() { return STOP_N; }
const char *stationName(int i) { return STOPS[((i % STOP_N) + STOP_N) % STOP_N].name; }
bool gatesOpen() { return gEnv.night() > .55f; }
struct Stair {
  vec3 p, mid;  // in front of the gate, and the middle of the hole
  float yaw;    // the way down
  int stop;
};
// The train, map and physical gates use the same surveyed entrances.
static const std::vector<Stair> &stairs() {
  static const std::vector<Stair> v=[](){
    std::vector<Stair> s;
    for(int k=0;k<STOP_N;k++){
      vec3 p=hStopPoint(k);s.push_back({p-vec3{3.2f,0,0},p,0,k});
    }
    return s;
  }();
  return v;
}
vec3 entrance(int station, vec3 from, float &yaw) {
  const Stair *b = nullptr;
  float bd = 1e18f;
  station = ((station % STOP_N) + STOP_N) % STOP_N;
  bool own = false;
  for (auto &s : stairs()) own |= s.stop == station;
  if (!own) from = {avX(STOPS[station].av), from.y, stZ(STOPS[station].n)};  // they built over them: the nearest ones to where they were
  for (auto &s : stairs()) {
    if (own && s.stop != station) continue;
    const float d = len(flat(s.p - from));
    if (d < bd) bd = d, b = &s;
  }
  yaw = b ? b->yaw : 0;
  return b ? b->p : from;
}
static const Stair *stairNear(vec3 p, float r) {
  const Stair *b = nullptr;
  for (auto &s : stairs())
    if (float d = std::min(len(flat(s.p - p)), len(flat(s.mid - p)) - 1.2f); d < r && fabsf(p.y - s.p.y) < 2.5f) r = d, b = &s;
  return b;
}
int entranceNear(vec3 p, float r) {
  const Stair *s = stairNear(p, r);
  return s ? s->stop : -1;
}

// ---- up in the city ----
static struct Gate {
  float t = -1, moan = 3, puff = 0, told = 0;  // t: seconds since he pushed the gate open, -1 when he has not
  int stop = 0, joke = 0;
  bool led = false, had = false;  // led: the route on his map leads to a job of ours, had: he had the job a tick ago
  vec3 pin;                       // the marker he had set by then; one he sets later comes first
  float back = 9;    // seconds since he came back up
} gate;
// Why he cannot go down now; null when he can.
static const char *barred() {
  if (!gatesOpen()) return GATE_SAY[gate.joke % 5];
  if (missions.cur >= 0 || missions.race.gate.size()) return "Finish the job you are on. Marcy does not share.";
  if (hero.stars() >= 3) return "Not with half the precinct behind you. Lose them first.";
  return nullptr;
}
bool goingDown() { return gate.t >= 0; }
void cityTick(const Input &in, float dt) {
  static Rng r(4711);
  gate.back += dt;
  static const char *straight = getenv("GRIDLOCK_STATION");  // for whoever wants to try it at once: the number of a stop, 0 is the first
  if (straight) {
    const int s = atoi(straight);
    straight = nullptr;
    return begin(s, 0);
  }
  // Whoever has never been down waits for his first evening. It comes three times as fast, so that the phone buzzes after two minutes and not after six.
  if (!career.kills && gEnv.hour > 16.5f && gEnv.hour < 20) gEnv.hour = std::min(20.f, gEnv.hour + 2 * gEnv.rate * dt / 60);
  const float dark_ = gatesOpen() ? 1.f : 0.f;
  // the job he has taken
  const bool want = !LCLine::mission && job.state == Job::TAKEN;
  bool own = false;  // a marker of his own leads the way
  if (want) {
    float yaw;
    const vec3 p = entrance(job.station, hero.p, yaw);
    gDash.blip(p, 0x7dff5a, BI_JOB, true, stationName(job.station));
    if (!gate.had) gate.pin = gDash.pinOn ? gDash.pin : vec3{1e9f, 0, 0};
    own = gDash.pinOn && len(flat(gDash.pin - gate.pin)) > 1;
    if (missions.cur < 0 && !own && (!gDash.goalOn || gate.led)) {
      gDash.goalOn = gate.led = true;
      gDash.goal = p;
    }
  }
  gate.had = want;
  if (gate.led && (!want || own || missions.cur >= 0)) {
    if (missions.cur < 0) gDash.goalOn = false;
    gate.led = false;
  }
  if (dark_ > 0)
    for (auto &s : stairs()) {
      const float d = len(flat(s.p - hero.p));
      // All entrances remain on Chart::fixed during the daytime as well.
      if (d > 75) continue;
      if ((gate.puff -= dt) < 0) {  // what comes up out of there at night is green
        gate.puff = .07f;
        const vec3 down = yawDir(s.yaw), side{-down.z, 0, down.x};
        const vec3 p = s.mid + down * r.r(-1.6f, 1.7f) + side * r.r(-.55f, .55f) + vec3{0, .15f, 0};
        fx.burst(p, vec3{r.r(-.15f, .15f), r.r(.35f, .8f), r.r(-.15f, .15f)}, 1, .25f, vec3{.10f, .30f, .09f} * r.r(.6f, 1.1f), .32f, r.r(.5f, .9f), Fx::VAPOUR, -.16f, r.r(2.2f, 3.6f));
      }
      if (d < 45 && (gate.moan -= dt) < 0) {
        gate.moan = r.r(3.5f, 9);
        snd.at(r.chance(.6f) ? SX_GROAN : SX_OOH, s.mid - vec3{0, 1, 0}, r.r(.25f, .5f), r.r(.45f, .7f));
      }
    }
  if (gate.t >= 0) {  // the gate squeals, he goes down, it gets dark
    const float was = gate.t;
    gate.t += dt;
    if (was < .3f && gate.t >= .3f) snd.play(SX_STEP, .8f, -.1f, .9f);
    if (was < .62f && gate.t >= .62f) snd.play(SX_STEP, .7f, .1f, .84f);
    player.fadeT = smooth(0, .7f, gate.t);
    if (hero.dead || hero.busted || (hero.mode != PM_FOOT && hero.mode != PM_BOARD)) {
      gate.t = -1;
      return;
    }
    if (gate.t > .8f) {
      gate.t = -1;
      if (hero.mode == PM_BOARD) player.leaveBoard();
      if (gate.led) gDash.goalOn = gate.led = false;
      gDash.tipT = 0;
      if(LCLine::mission){
        if(!LCLine::service(gate.stop)){player.fadeT=0;return;}
        police.clear();hero.heat=0;
        LCLine::ride=2;LCLine::wave=1;
        LCLine::cache=LCLine::tape=LCLine::arrived=false;
        LCLine::flash=LCLine::boarding=0;
        LCLine::failure=nullptr;
      }
      begin(gate.stop, 0);
    }
    return;
  }
  if (hero.dead || hero.busted || (hero.mode != PM_FOOT && hero.mode != PM_BOARD) || missions.talking()) return;
  const Stair *s = stairNear(hero.p, 1.9f);
  if (!s) {
    if (gate.told > 0) gate.told = 0, gate.joke++;
    return;
  }
  if (hero.mode == PM_BOARD && (len(flat(hero.v)) > 3.5f || sk8.st != SK_GROUND)) return;
  if (gate.back < 2.5f) {  // he has just come up, perhaps still with the thumb on the key that put the pay slip away
    if (in.hit[K_ACT]) gate.back = std::min(gate.back, 1.4f);
    return;
  }
  gate.told += dt;
  const bool express=LCLine::service(s->stop);
  const char *no=!LCLine::mission?barred():
    !express?"Last Call in progress. Follow the marked route.":
    (missions.cur>=0 || !missions.race.gate.empty() || job.state==Job::TAKEN)?"Finish your current job first.":nullptr;
  if (no) {
    gDash.hint(no, .25f);
    if (in.hit[K_ACT]) snd.play(SX_CLANK, .4f, 0, .8f);
    return;
  }
  if(express)gDash.hint(LCLine::sign(),.25f);
  else gDash.hint(want && s->stop == job.station ? fmt("[E] Go down: %s, $%s waiting", stationName(s->stop), commas(job.pay).c_str()) : fmt("[E] Go down: %s", stationName(s->stop)), .25f);
  if (in.hit[K_ACT]) {
    gate.t = 0;
    gate.stop = s->stop;
    snd.play(SX_SCRAPE, .5f, 0, .7f);
    snd.play(SX_CLANK, .7f, 0, .62f);
  }
}
void cityDraw(MB &b, const View &v) {
  if (!gatesOpen()) return;
  for (auto &s : stairs()) {
    const float d = len(flat(s.p - v.eye));
    if (d > 130) continue;
    const int k = (int)(&s - stairs().data());
    // A tube that has been about to go for years: mostly on, with fits.
    const float a = gTime * 9 + k * 17.3f, fit = sinf(gTime * .7f + k) + sinf(gTime * 1.9f + k * 2.1f);
    float on = .72f + .1f * sinf(a * 3.1f);
    if (fit > .9f) on *= hash1(floorf(gTime * 17) + k * 31) > .45f ? 1.25f : .08f;
    if(LCLine::service(s.stop)){
      R.light(s.mid+vec3{0,1.48f,0},{.19f,1.41f,2.38f},8.f);
      b.st=S(0xffb834,M_GLOW,.31f,.65f);
      for(float side:{1.f,-1.f})
        b.box(s.p+vec3{.71f,.039f,side*1.12f},{1.63f,.021f,.034f});
      continue;
    }
    R.light(s.mid + vec3{0, .55f, 0}, vec3{.25f, 1.25f, .30f} * (on * smooth(130, 90, d)), 7.5f);
    if (d > 60) continue;
    // the glow in the shaft, seen between the bars
    const vec3 f = yawDir(s.yaw), e{-f.z, 0, f.x};
    for (int i = 0; i < 5; i++) {
      const float q = (1 - i * .17f) * on;
      b.st = S(vec3{.10f, .62f, .16f} * (.25f + .75f * q), M_GLOW, .5f, .30f * q);
      const vec3 c = s.mid + f * (-1.9f + i * .78f) + vec3{0, .016f - CURB + s.mid.y, 0} * 0.f + vec3{0, .02f, 0};
      b.quad(c - e * .66f, c - e * .66f + f * .10f, c + e * .66f + f * .10f, c + e * .66f);
    }
  }
}

// ---- his legs ----
static struct Legs {
  vec3 eye, eyeWas;                  // where he looks from, this tick and the last one
  float bob = 0, sway = 0, roll = 0, rollV = 0, dip = 0, dipV = 0, tall = 1.78f;
  float slideT = -1, slideRest = 0;  // seconds into a slide, -1 when he is not in one
  vec3 slideD;
  float climbT = -1, climbD = .4f, push = 0;  // pulling himself up onto something; push: how long he has been leaning on it
  vec3 climbA, climbB;
  float air = 0, jump = 9, rest = 0, pain = 9, dead = 0;  // jump: since he asked for one; rest: since he last sprinted
  float third = 0, stride = 0;
  int foot = 0;
  bool saved = false;  // the defibrillator has gone off
  vec3 kick, kickWas;  // recoil of this tick and the last one
} legs;
static const float TALL = 1.78f, SMALL = 1.12f, G_DOWN = 13.5f;
static void footfall(float vol) {
  const bool track = me.p.y < -.5f, car = aboard(me.p);
  legs.foot ^= 1;
  snd.play(car ? SX_STEP_METAL : track ? SX_STEP_SOFT : SX_STEP, vol, legs.foot ? .12f : -.12f, rnd.r(.92f, 1.08f));
}
// Looks for an edge in front of him that he can pull himself up to.
static bool ledge(vec3 d, vec3 &top) {
  for (float reach : {.42f, .62f}) {
    phys::Hit h;
    const vec3 o = me.p + d * reach + vec3{0, 1.62f, 0};
    if (!space.ray(o, {0, -1, 0}, 1.25f, phys::ON_SOLID, h, me.body) || h.n.y < .7f) continue;
    const float up = h.p.y - me.p.y;
    if (up < .42f || up > 1.56f) continue;
    phys::Hit c;
    if (space.ray(h.p + vec3{0, .06f, 0}, {0, 1, 0}, SMALL + .1f, phys::ON_SOLID, c, me.body)) continue;
    top = h.p + d * .24f + vec3{0, .03f, 0};
    // Room for all of him, not only for a ray: the door posts of the train have a ledge as well, and whoever got up on that stood in the wall for good.
    uint32_t id[6];
    bool tight = false;
    for (float y : {.36f, .84f})
      for (int k = space.touch(top + vec3{0, y, 0}, .20f, phys::ON_STATIC | phys::ON_MOVER, id, 6) - 1; k >= 0; k--) tight |= id[k] != me.body;
    if (tight) continue;
    return true;
  }
  return false;
}
static void walkMe(const Input &in, float dt) {
  const bool can = !me.frozen && run.phase != DOWN && run.phase != DEAD && run.phase != UP && run.phase != OFF;
  const vec3 f = yawDir(me.yaw), r = yawDir(me.yaw + PI / 2);
  legs.jump = can && in.hit[K_OLLIE] ? 0 : legs.jump + dt;
  if (legs.climbT >= 0) {  // hands on the edge, up, and over it
    legs.climbT += dt;
    const float t = sat(legs.climbT / legs.climbD), y = smooth(0, .72f, t), xz = smooth(.45f, 1, t);
    me.p = {lerpM(legs.climbA.x, legs.climbB.x, xz), lerpM(legs.climbA.y, legs.climbB.y, y), lerpM(legs.climbA.z, legs.climbB.z, xz)};
    space.place(me.body, me.p);
    me.v = {};
    me.ground = false;
    if (t >= 1) {
      legs.climbT = -1;
      me.v = norm(flat(legs.climbB - legs.climbA)) * 2.2f;
      footfall(.7f);
    }
    return;
  }
  vec3 w;
  float ahead = 0;
  if (can) {
    ahead = in.axis(K_UP,K_DOWN);
    w = f * ahead + r * in.axis(K_RIGHT,K_LEFT);
    if (const float l = len(w); l > .01f) w = w / l;
  }
  const bool moves = len(w) > .1f;
  vec3 h = flat(me.v);
  float speed = len(h);
  // stamina: a sprint of six seconds, more with better shoes
  const bool wasSprint = me.sprint;
  me.sprint = can && moves && in.down[K_MANUAL] && ahead > 0 && !me.crouch && held.aim < .35f && me.stamina > (wasSprint ? 0 : .12f);
  if (me.sprint && me.ground) {
    me.stamina = std::max(0.f, me.stamina - dt / (6 + 1.3f * career.level[UP_SPEED]));
    legs.rest = 0;
  } else if ((legs.rest += dt) > .7f)
    me.stamina = std::min(1.f, me.stamina + dt / 3.6f);
  // crouching, and the slide out of a sprint
  legs.slideRest -= dt;
  if (can && in.hit[K_X] && me.ground && speed > 5.2f && legs.slideT < 0 && legs.slideRest < 0) {
    legs.slideT = 0;
    legs.slideD = h / speed;
    h = legs.slideD * std::max(speed, 8.4f * st.speed);
    snd.play(SX_SKID, .25f, 0, 1.5f);
    snd.play(SX_CATCH, .3f, 0, .7f);
  }
  if (legs.slideT >= 0) {
    legs.slideT += dt;
    if (legs.slideT > .95f || speed < 2.6f || legs.jump == 0 || (legs.slideT > .25f && !in.down[K_X])) legs.slideT = -1, legs.slideRest = .35f;
  }
  const bool low = (can && in.down[K_X]) || legs.slideT >= 0;
  if (low != me.crouch && space.stature(me.body, low ? SMALL : TALL)) me.crouch = low;
  // friction and thrust, as in the old arena shooters: quick on the ground, a little say in the air
  const float top = ((in.padX || in.padY) ? std::min(1.f,hypotf(in.axis(K_UP,K_DOWN),in.axis(K_RIGHT,K_LEFT))) : 1.f) * (me.crouch ? 2.1f : me.sprint ? 6.7f : 4.3f) * st.speed * (ahead < 0 ? .82f : 1.f) * lerpM(1, .68f, sat(held.aim)) * (legs.pain < .4f ? .8f : 1.f) * (1 - .85f * sat(me.grab));
  if (me.ground) {
    const float fr = legs.slideT >= 0 ? .35f + 1.3f * legs.slideT : 9.5f, s = len(h);
    if (s > 0) h = h * std::max(0.f, 1 - std::max(s, legs.slideT >= 0 ? 0.f : 1.5f) * fr * dt / std::max(s, 1e-4f));
  }
  if (moves && legs.slideT < 0) {
    const float wish = me.ground ? top : std::min(top, 1.5f), add = wish - dot(h, w);
    if (add > 0) h += w * std::min(add, (me.ground ? 13 * top : 16) * dt);
  }
  // up and down
  legs.air = me.ground ? 0 : legs.air + dt;
  float vy = me.v.y;
  if (me.ground && vy <= 0)
    vy = -2;
  else
    vy -= G_DOWN * dt;
  vec3 up;
  legs.push = can && moves && ahead > 0 && dot(flat(me.v), w) < .9f ? legs.push + dt : 0;
  const bool grab = can && moves && ahead > 0 && (legs.jump < .18f || legs.push > .16f || (legs.air > .12f && legs.push > .03f));
  if (grab && ledge(w, up)) {
    legs.climbT = 0;
    legs.climbA = me.p;
    legs.climbB = up;
    legs.climbD = .26f + .20f * (up.y - me.p.y);
    legs.jump = 9;
    legs.push = 0;
    snd.play(SX_CATCH, .5f, 0, .8f);
    return;
  }
  if (legs.jump < .13f && legs.air < .10f && can) {
    vy = 4.75f;
    legs.jump = legs.air = 9;
    legs.dipV += .35f;
    snd.play(SX_SWING, .18f, 0, .8f);
  }
  const vec3 from = me.p;
  const bool stood = me.ground;
  const phys::Walk k = space.walk(me.body, {h.x, vy, h.z}, dt);
  me.p = k.p;
  me.ground = k.ground;
  if (const vec3 got = flat(k.v); len(got) < len(h) - .35f) h = got;  // something is in the way
  if (!stood && k.ground) {
    const float hit = std::max(0.f, -vy);
    me.landed = sat(hit / 9);
    legs.dipV -= .9f * me.landed + .15f;
    if (hit > 2) snd.play(SX_LAND, .25f + .5f * me.landed, 0, .8f), footfall(.6f);
    if (hit > 9.5f) hurtMe((hit - 9.5f) * 7, me.p, -1);
  }
  if (!k.ground && vy > 0 && (k.p.y - from.y) / dt < vy * .3f) vy = 0;  // his head met something
  me.v = {h.x, k.ground ? std::min(vy, 0.f) : vy, h.z};
  me.landed = std::max(0.f, me.landed - dt * 3);
  // steps
  speed = len(h);
  if (me.ground && speed > .5f && legs.slideT < 0) {
    const float was = me.stepPh, stride = me.sprint ? 2.15f : me.crouch ? 1.2f : 1.62f;
    me.stepPh += speed * dt / stride;
    if (floorf(me.stepPh) != floorf(was)) footfall(me.crouch ? .14f : me.sprint ? .62f : .36f);
  }
  // the live rails
  if (me.p.y < RAIL3_Y && me.p.y > RAIL3_Y - .5f && (fabsf(me.p.z - RAIL3_Z) < .22f || fabsf(me.p.z - RAIL3_FAR_Z) < .22f) && (run.phase == FIGHT || run.phase == CLEAR || run.phase == READY)) {
    if ((legs.third -= dt) < 0) {
      legs.third = .12f;
      vec3 a[3] = {{me.p.x + .3f, RAIL3_Y, me.p.z < MID_Z ? RAIL3_Z : RAIL3_FAR_Z}, me.p + vec3{0, .7f, 0}, me.p + vec3{rnd.r(-.4f, .4f), 1.4f, 0}};
      fxArc(a, 3);
      fxSparks(a[0], {0, 1, 0}, 2);
      snd.play(SX_RICO, .6f, 0, .5f);
      hurtMe(34, a[0], -2);
    }
  }
  if (me.p.y < -9 || !(fabsf(me.p.x) < 400) || !(fabsf(me.p.z) < 100)) {  // out of the world: put him back
    float y;
    me.p = stationStart(y);
    me.v = {};
    space.place(me.body, me.p);
  }
}
// What his head does while his legs do that.
static void headMe(float dt) {
  legs.eyeWas = legs.eye;
  legs.kickWas = legs.kick;
  const float speed = len(flat(me.v)), go = me.ground && legs.slideT < 0 ? sat(speed / 5) : 0;
  const float want = legs.slideT >= 0 ? .82f : me.crouch ? 1.02f : 1.66f;
  legs.tall = damp(legs.tall, want, legs.slideT >= 0 ? 16.f : 13.f, dt);
  // the dip of a landing is a spring
  legs.dipV += (-legs.dip * 190 - legs.dipV * 17) * dt;
  legs.dip += legs.dipV * dt;
  const float amp = (me.sprint ? .050f : .027f) * (1 - .8f * held.aim) * go;
  legs.bob = damp(legs.bob, -fabsf(sinf(me.stepPh * PI)) * amp + amp * .6f, 22, dt);
  legs.sway = damp(legs.sway, cosf(me.stepPh * PI) * amp * .7f, 22, dt);
  const vec3 r = yawDir(me.yaw + PI / 2);
  if (run.phase == DEAD) {
    legs.dead += dt;
    legs.tall = lerpM(1.6f, .24f, smooth(0, 1, legs.dead / 1.5f) * (1 + .05f * sinf(sat((legs.dead - 1.3f) * 3) * PI)));
  }
  me.eyeH = std::max(.22f, legs.tall + clampf(legs.dip, -.35f, .2f));
  legs.eye = me.p + vec3{0, me.eyeH + legs.bob, 0} + r * legs.sway;
  // leaning into it, and the jerk of a blow
  float lean = -.018f * dot(flat(me.v), r) / 4 + (legs.slideT >= 0 ? .055f : 0) + sinf(me.stepPh * PI) * amp * .12f;
  if (run.phase == DEAD) lean = 1.15f * smooth(.1f, 1.4f, legs.dead);
  legs.rollV += ((lean - legs.roll) * 120 - legs.rollV * 15) * dt;
  legs.roll += legs.rollV * dt;
  me.shake = std::max(0.f, me.shake - dt * (1.1f + me.shake * 1.6f));
  const float fov = 1.22f + (me.sprint ? .085f : 0) + (legs.slideT >= 0 ? .13f : 0) + .05f * sat((speed - 6.5f) / 3);
  me.fov = damp(me.fov, fov, 9, dt);
  const float back = expf(-8.5f * dt);
  me.kickP *= back;
  me.kickY *= back;
  me.kickR *= expf(-11 * dt);
  legs.kick = {me.kickP, me.kickY, me.kickR};
}
void look(float turn, float tilt) {
  if (shopOpen() || run.phase == DEAD || run.phase == UP) return;
  const float k = tanf(me.fov * .5f * lerpM(1, gunZoom(), smooth(0, 1, held.aim))) / tanf(me.fov * .5f);  // as much less as the picture is magnified
  me.yaw = wrapPi(me.yaw + turn * k);
  me.pitch = clampf(me.pitch + tilt * k, -1.5f, 1.5f);
}

// ---- waves ----
struct Fare {
  int from;        // the first wave they come in
  float cost, share, pay;  // of the budget; how often; dollars a head
};
static const Fare FARE[Z_N] = {{1, 1, 10, 15}, {2, 1.5f, 5, 23}, {8, 5, 2, 105}, {5, 2.1f, 2.6f, 38}, {3, 1.1f, 3.2f, 19}, {4, 1.7f, 2.4f, 30}, {7, 2.6f, 2.6f, 50}, {6, 16, 0, 750}};
static struct Show {
  uint8_t kind[160];
  int n = 0, at = 0;      // who comes, and how many of them have come
  int burst = 0;          // how many more in this rush
  float next = 0, quiet = 0, clear = 0;  // until the next one; since the last kill
  unsigned met = 1;       // kinds he has been introduced to on this descent
  int wave0 = 0;          // kills at the start of the wave
  long pay0 = 0;
  int multi = 0;
  float multiT = 9;
  bool called = false, chimed = false, built = false, waved = false, nagged = false, told = false;  // told: the sign with the station's name has been up
  bool early = false, stowed = false;  // the next train is on its way while the last of them still stand; somebody without a ticket has been let into the car
  float hid[ZMAX] = {}, off[ZMAX] = {}, lost = 0;  // how long each of the last ones has been out of his sight without coming nearer, how near he has got, and all of that time together
  float hurry = 0, away = 0, lineT = 0;
  bool taken = false;     // the train has carried him off before the wave was done
  int quote = 0;
  enum Turn { PLAIN, HAUL, HASTE, FLOOD } turn = PLAIN;  // HAUL: a train full of them pulls in. HASTE: everybody is late. FLOOD: no breath between the rushes
  int haul = 0;           // 0 not yet, 1 called, 2 they pour out, 3 over
  int hauled = 0;
  float haulT = 0;
} show;
static int hordeMake(int kind, float hp, float speed, vec3 p, float yaw);  // 41_zed_mind.inc: one of them at a place of my choice
static void hordeFetch(int i);  // he comes in again by another way
static bool hordeSeen(int i);   // is there nothing between him and the player
static vec3 trainEnd();         // 32_train.inc: the far end of the car he rides in
static char sayA[4][96], sayB[4][160];
static int sayI = 0;
static void tell(const std::string &a, const std::string &b, float secs = 3) {  // say() keeps the pointers for as long as the line shows
  sayI = (sayI + 1) % 4;
  snprintf(sayA[sayI], sizeof sayA[0], "%s", a.c_str());
  snprintf(sayB[sayI], sizeof sayB[0], "%s", b.c_str());
  say(sayA[sayI], sayB[sayI], secs);
}
static void pop(const std::string &s, vec3 p, unsigned col) {
  static char t[32][40];
  static int i = 0;
  i = (i + 1) % 32;
  snprintf(t[i], sizeof t[0], "%s", s.c_str());
  callout(t[i], p, col);
}
static void phaseTo(Phase p) {
  run.phase = p;
  run.t = 0;
}
static void castWave(Show &show, int w, Rng r) {  // who comes
  show.n = 0;
  float budget = 6 + 3.1f * (w - 1) + .24f * (w - 1) * (w - 1);
  auto put = [&](int k) {
    if (show.n < (int)sizeof show.kind) show.kind[show.n++] = (uint8_t)k;
  };
  const bool boss = w % 6 == 0;
  show.turn = boss || w < 3 ? Show::PLAIN : w % 6 == 3 ? Show::HAUL : w % 6 == 5 ? Show::HASTE : w % 6 == 2 ? Show::FLOOD : Show::PLAIN;
  budget *= boss ? (w > 6 ? .62f : .52f) : show.turn == Show::HAUL ? 1.18f : show.turn == Show::FLOOD ? 1.12f : 1.f;
  if (!boss && w > 2 && w < 9) budget *= w == 8 ? 1.1f : 1.3f;  // a slope up to the first conductor and beyond him, not a wall with him on top
  if (w > 8) budget *= std::min(1.8f, 1 + .055f * (w - 8));  // by then he has the big guns
  for (int k = 1; k < Z_BOSS; k++)
    if (FARE[k].from == w)  // the first evening of a kind: there are enough of them to make their acquaintance
      for (int i = 0; i < (k == Z_BRUTE ? 1 : 3); i++) put(k), budget -= FARE[k].cost;
  while (budget > .9f && show.n < 120) {
    float sum = 0;
    for (int k = 0; k < Z_BOSS; k++)
      if (w >= FARE[k].from && FARE[k].cost <= budget + .1f) sum += FARE[k].share * (k == Z_SHAMBLER ? std::max(.35f, 1 - .05f * w) : 1);
    float q = r.f() * sum;
    int pick = Z_SHAMBLER;
    for (int k = 0; k < Z_BOSS; k++)
      if (w >= FARE[k].from && FARE[k].cost <= budget + .1f) {
        q -= FARE[k].share * (k == Z_SHAMBLER ? std::max(.35f, 1 - .05f * w) : 1);
        if (q <= 0) {
          pick = k;
          break;
        }
      }
    put(pick);
    budget -= FARE[pick].cost;
  }
  for (int i = show.n - 1; i > 0; i--) std::swap(show.kind[i], show.kind[r.i(i + 1)]);
  if (boss) {  // he comes third, with company behind him
    for (int i = 0; i < 1 + (w >= 18) && show.n < (int)sizeof show.kind; i++) {
      const int at = std::min(show.n, 3 + i * 6);
      for (int k = show.n; k > at; k--) show.kind[k] = show.kind[k - 1];
      show.kind[at] = Z_BOSS;
      show.n++;
    }
  } else if (w > 1) {  // somebody known opens the evening
    for (int i = 0; i < show.n; i++)
      if (show.kind[i] == Z_SHAMBLER) {
        std::swap(show.kind[i], show.kind[0]);
        break;
      }
  }
}
int waveHeads(int w) {
  static int known[64];
  w = std::max(1, std::min(w, 63));
  if (!known[w]) {
    Show s;
    castWave(s, w, Rng(w * 1009));
    known[w] = s.n;
  }
  return known[w];
}
// Whoever has been further before starts further on, but the conductor never opens an evening. A job says how hard it is, and that is what it is.
int firstWave(int danger) {
  if (!career.best) return 1;
  int w = std::max(1 + career.best / 2, career.best - 2) + (danger ? danger - 3 : 0);
  if (w % 6 == 0) w += danger > 3 ? 1 : -1;
  return std::max(1, w);
}
static void startWave() {
  castWave(show, run.wave, Rng(run.seed * 31 + run.wave * 1009 + run.station * 7));
  run.total = run.left = show.n;
  show.at = show.burst = show.haul = show.hauled = 0;
  show.quiet = show.haulT = 0;
  show.wave0 = run.kills;
  show.pay0 = run.pay;
  show.next = .2f;
  show.waved = false;
  show.hurry = show.lost = 0;
  show.early = false;
  for (float &h : show.hid) h = 0;
  for (float &d : show.off) d = 1e9f;
  phaseTo(FIGHT);
}
static void feedWave(float dt) {
  const int w = run.wave, alive = hordeAlive();
  run.left = show.n - show.at + alive;
  show.quiet += dt;
  // A third of the way through an evening of this kind a train comes in, and nobody on it has a ticket.
  if (show.turn == Show::HAUL && show.haul < 3) {
    show.haulT += dt;
    if (show.haul == 0 && show.at * 3 >= show.n && trainState() == TR_NONE) {
      show.haul = 1;
      show.haulT = 0;
      trainCall();
      tell("UNSCHEDULED STOP", "Something is coming in, and it is not empty.", 4);
      me.shake = std::max(me.shake, .25f);
    } else if (show.haul == 1 && trainState() == TR_OPEN) {
      show.haul = 2;
      show.haulT = 0;
      show.hauled = 0;
      show.next = .1f;
    } else if (show.haul == 2 && (show.haulT > 9 || show.hauled >= 5 + w || show.at >= show.n)) {
      if (trainState() == TR_OPEN && show.haulT > 3 && !aboard(me.p)) trainClose(), show.haul = 3;
    }
  }
  if (show.haul == 1 && alive > 1) show.next = std::max(show.next, .4f);  // the rest of them are on the train
  if (show.at < show.n && (show.next -= dt) <= 0) {
    const int room = std::min(ZMAX - 10, 7 + w * 2 + (show.turn == Show::FLOOD ? 5 : 0) + (show.haul == 2 ? 6 : 0));
    if (alive >= room)
      show.next = .5f;
    else {
      const int k = show.kind[show.at];
      const bool late = show.turn == Show::HASTE;
      const float hp = k == Z_BOSS ? .47f + .45f * (w / 6 - 1) : (1 + .075f * (w - 1) + .004f * (w - 1) * (w - 1)) * rnd.r(.92f, 1.08f) * (late ? .85f : 1.f);
      const float sp = (w == 1 ? .85f : std::min(1.42f, 1 + .024f * (w - 1)) * rnd.r(.92f, 1.1f)) * (late ? 1.3f : 1.f);
      int z = -1;
      if (show.haul == 2 && trainState() == TR_OPEN && k != Z_BOSS) {  // out of the doors, but not the ones next to him
        const vec3 d = trainDoor();
        vec3 p = d + vec3{(rnd.chance(.5f) ? 1.f : -1.f) * (rnd.i(2) ? 5.1f : 10.5f), .03f, .55f};
        if (fabsf(p.x) > PLAT_X - 10) p.x = d.x - (p.x - d.x);
        p.x += rnd.r(-.25f, .25f);
        z = hordeMake(k, hp, sp, p, -PI / 2 + rnd.r(-.3f, .3f));
        if (z >= 0) show.hauled++;
      } else
        z = hordeSpawn(k, hp, sp);
      if (z >= 0) {
        show.at++;
        if (!(show.met >> k & 1)) {
          show.met |= 1u << k;
          tell(KIND_SAY[k][0], KIND_SAY[k][1], k == Z_BOSS ? 5 : 4);
          if (k == Z_BOSS) snd.play(SX_BELL, .5f, 0, .5f), me.shake = std::max(me.shake, .35f);
        }
        // They come in rushes with a breath between them; later the breath gets short.
        if (show.haul == 2)
          show.next = rnd.r(.12f, .4f);
        else if (--show.burst <= 0) {
          show.burst = 2 + rnd.i(3 + w / 2) + (show.turn == Show::FLOOD ? 4 : 0);
          show.next = show.at < show.n ? rnd.r(2.2f, 4.4f) * std::max(.42f, 1.15f - .055f * w) * (show.turn == Show::FLOOD ? .5f : 1.f) : 0;
        } else
          show.next = rnd.r(.18f, .7f);
      } else
        show.next = .4f;
    }
  }
  if (!alive && show.at < show.n) show.next = std::min(show.next, .7f);
  // The last few must not hide: they get in a hurry, one that is out of sight for long comes in again by another way, and if that does not help either, he has died by himself.
  if (show.at >= show.n && alive > 0 && alive <= 3) {
    if (!show.early && show.haul != 1 && show.haul != 2 && trainState() == TR_NONE) {  // the next train is called while they fall, so that nobody has to wait for it
      show.early = true;
      trainCall();
      caption(0, "Next train approaching. Stay off the tracks.", 3);
    }
    show.hurry += dt;
    const bool push = show.hurry > 5;
    if (push) show.hurry = 0;
    for (int i = 0; i < ZMAX; i++) {
      Zed &z = zed[i];
      if (!z.on || z.dead) continue;
      if (push) z.awake = true, z.speed = std::min(z.speed * 1.22f, 6.5f);
      const float d = len(z.p - me.p);
      if (d < show.off[i] - 1 || hordeSeen(i)) {  // he is to be seen, or on his way
        show.off[i] = d;
        show.hid[i] = 0;
        continue;
      }
      show.lost += dt;
      if ((show.hid[i] += dt) < (z.kind == Z_BOSS ? 10 : 7) || show.quiet < 5) continue;
      show.hid[i] = 0;
      show.off[i] = 1e9f;
      if (show.lost < 32 || z.kind == Z_BOSS) {
        hordeFetch(i);
        continue;
      }
      ZHit h;
      h.z = i, h.part = ZP_CHEST, h.t = 0, h.p = z.p + vec3{0, 1, 0}, h.n = {0, 1, 0};
      tell("NATURAL CAUSES", "The last one gave up by himself. Marcy pays half.", 3);
      hordeHurt(h, 99999, {0, 0, 0}, -1);
    }
  }
}
static void cleared() {
  const int w = run.wave;
  const long bonus = (long)((70 + 45 * w) * st.pay);
  run.pay += bonus;
  ledger.waves += bonus;
  career.best = std::max(career.best, w);
  career.stars = std::min(5.f, career.stars + .06f);
  std::string sub = fmt("+$%ld for the wave.", bonus);
  if (job.state == Job::TAKEN && job.station == run.station) {
    run.pay += job.pay;
    ledger.job += job.pay;
    sub += fmt(" +$%ld from HEADHUNT, as agreed.", job.pay);
    job = Job();
    career.shifts++;
    career.stars = std::min(5.f, career.stars + .15f);
  }
  // Staying on is worth more with every train, but only the stairs pay it out.
  const long more = (long)(std::max(0L, run.pay - show.pay0) * .10f * std::min(run.stop + 1, 8));
  ledger.shift += more;
  // What he broke is charged for, but only a token of it: Marcy settles, and wants him back.
  const long due = std::min(run.bill - ledger.bill, (long)((run.pay - show.pay0) * .06f));
  if (due > 0) {
    ledger.bill += due;
    run.pay -= due;
  }
  if (run.stop) sub += fmt(" Shift bonus $%s: the stairs pay it, dying does not.", commas(ledger.shift).c_str());
  me.hp = std::min(st.hp, me.hp + st.hp * .20f);
  me.armor = std::min(st.armor, me.armor + st.armor * .5f);
  gunsRefill(.2f);
  tell(fmt("WAVE %d CLEARED", w), sub, 5);
  snd.play(SX_PASSED, .5f);
  show.called = show.chimed = show.built = show.nagged = show.stowed = false;
  show.away = 0;
  phaseTo(CLEAR);
}

// ---- money ----
void scored(int kind, int arm, Part part, vec3 p, bool gibbed) {
  if(LCLine::ride==2){++run.kills;show.quiet=0;return;}
  if (run.phase == OFF) return;
  kind = std::max(0, std::min(kind, Z_N - 1));
  run.kills++;
  career.kills++;
  career.slain[kind]++;
  show.quiet = 0;
  const bool his = arm >= 0, head = part == ZP_HEAD && his;
  run.combo = his ? run.combo + 1 : run.combo;
  if (his) run.comboT = 3.4f;
  run.best = std::max(run.best, run.combo);
  const float base = FARE[kind].pay * (1 + .10f * (run.wave - 1)) * st.pay * (his ? 1.f : .5f);
  const long plain = std::max(1L, (long)roundf(base)), tip = head ? (long)roundf(base * .5f) : 0;
  const long extra = (long)roundf(base * (.06f * std::min(run.combo - 1, 20) * his + (gibbed && his ? .25f : 0)));
  run.heads += head;
  ledger.heads += plain;
  ledger.tips += tip;
  ledger.combos += std::max(0L, extra);
  run.pay += plain + tip + std::max(0L, extra);
  pop(fmt("$%ld", plain + tip + std::max(0L, extra)), p + vec3{0, .35f, 0}, head ? 0xffd23a : 0xf4f0e4);
  // several at a blow
  if (his) {
    show.multi = show.multiT < .45f ? show.multi + 1 : 1;
    show.multiT = 0;
    if (show.multi >= 2) {
      static const char *const M[] = {"DOUBLE", "TRIPLE", "RUSH HOUR", "FULL CAR", "EXPRESS SERVICE"};
      const long b = (long)(12 * (show.multi - 1) * st.pay);
      run.pay += b;
      ledger.combos += b;
      pop(fmt("%s +$%ld", M[std::min(show.multi, 6) - 2], b), p + vec3{0, .9f, 0}, 0x7ae0ff);
    }
  }
  
}
void broke(long dollars, vec3 p) {
  if(LCLine::ride==2)return;
  if (run.phase == OFF || dollars <= 0) return;
  run.bill += dollars;
  static float last = -9;
  if (dollars >= 60 && gTime - last > .4f) last = gTime, pop(fmt("$%s of tile", commas(dollars).c_str()), p, 0xffb03a);
}
static void slipLine(const char *t, long sum) {
  if (sum && slipN < 16) slip[slipN++] = {t, sum};
}
static void writeSlip(bool dead, bool ran) {
  slipN = 0;
  slipLine("Heads, per piece", ledger.heads);
  slipLine("Clean headshot tip", ledger.tips);
  slipLine("Overtime and piecework", ledger.combos);
  slipLine("Waves swept", ledger.waves);
  slipLine("HEADHUNT contract", ledger.job);
  slipLine("Shift bonus", ledger.shift);
  if (dead || ran)
    slipLine("Shift bonus, void: see paragraph nine", -ledger.shift);
  else
    run.pay += ledger.shift;
  slipLine("Marcy settles the tiles for", -ledger.bill);
  slipLine("Bought on the job", -ledger.spent);
  const long own = std::max(0L, ledger.spent - (ledger.heads + ledger.tips + ledger.combos + ledger.waves + ledger.job + (dead || ran ? 0 : ledger.shift) - ledger.bill - run.pay));
  slipLine("Paid for out of his own pocket", own);
  if (dead || ran) {
    run.lost = dead ? run.pay / 2 : run.pay / 5;
    slipLine(dead ? "Died on the clock" : "Left before closing time", -run.lost);
    run.pay -= run.lost;
  }
  if (const long fee = std::min(run.pay, 4L + rnd.i(9))) {
    slipLine("App convenience fee", -fee);
    run.pay -= fee;
  }
  slipNote = dead ? DEATH_SAY[rnd.i(sizeof DEATH_SAY / sizeof *DEATH_SAY)] : EXIT_SAY[rnd.i(8)];
}
static void finished() {
  run.combo = 0;
  if(LCLine::ride==2)LCLine::failure="Wasted on the Night Loop.";
  else {career.deaths++;career.stars=std::max(1.f,career.stars-.35f);}
  me.frozen = true;
  me.sprint = false;
  legs.dead = 0;
  legs.rollV += 1.4f;
  if(LCLine::ride!=2)writeSlip(true, false);
  phaseTo(DEAD);
  snd.play(SX_BAIL, .8f, 0, .7f);
  snd.play(SX_FAILED, .6f);
}
void hurtMe(float dmg, vec3 from, int kind) {
  if (!(dmg > 0) || run.phase == OFF || run.phase == DOWN || run.phase == DEAD || run.phase == UP) return;
  if (run.phase == RIDE && kind == -3) return;  // the ride moves him about, so the train cannot run him over in it
  const float soak = std::min(me.armor, dmg * .6f);
  me.armor -= soak;
  me.hp -= dmg - soak;
  const vec3 d = flat(from - me.p);
  me.hurtYaw = len(d) > .05f ? atan2f(d.z, d.x) : me.yaw;
  me.hurtT = legs.pain = 0;
  me.shake = std::min(1.4f, me.shake + .10f + dmg * .012f);
  const float side = sinf(wrapPi(me.hurtYaw - me.yaw)), k = std::min(1.f, dmg / 30);
  legs.rollV += side * (1.1f + 2.2f * k);
  me.kickY += side * .035f * k;
  me.kickP += .02f + .03f * k;
  snd.play(SX_PUNCH, std::min(1.f, .35f + dmg * .015f), side * .5f, rnd.r(.75f, .95f));
  if (me.hp > 0) return;
  if (st.revive > 0 && !legs.saved) {  // the pouch goes off
    legs.saved = true;
    me.hp = st.hp * .6f;
    me.shake = 1.2f;
    vec3 a[2] = {me.p + vec3{0, 1.2f, 0}, me.p + vec3{rnd.r(-2, 2), 0, rnd.r(-2, 2)}};
    fxArc(a, 2);
    hordeBlast(me.p, 5, 60, 14, -1);
    snd.play(SX_BACKFIRE, .8f, 0, .5f);
    tell("Pouch Defib", "Clear. That was the only one in the pouch.", 3);
    return;
  }
  me.hp = 0;
  finished();
}

// ---- a descent from beginning to end ----
void begin(int s, int seed) {
  static uint32_t n = 0;
  run = Run();
  run.station = ((s % STOP_N) + STOP_N) % STOP_N;
  run.seed = seed ? (uint32_t)seed : (uint32_t)(gTime * 977) + 7919u * ++n + 1;
  run.phase = DOWN;
  run.wave = firstWave(job.state == Job::TAKEN && job.station == run.station ? job.danger : 0);
  if(LCLine::ride==2)run.wave=1;
  rnd = Rng(run.seed);
  ledger = Ledger();
  show = Show();
  show.quote = (int)(run.seed % 8);
  for (int k = 0; k < Z_N; k++)
    if (FARE[k].from <= career.best) show.met |= 1u << k;
  legs = Legs();
  slipN = 0;
  slipNote = "";
  outfit();
  hudOpen();
  space.open();
  fxOpen();
  stationOpen(run.station, run.seed);
  trainOpen(run.seed);
  hordeOpen();
  gunsOpen();
  noiseOpen();
  me = Me();
  me.hp = st.hp;
  me.armor = st.armor;
  me.p = stationStart(me.yaw);
  me.body = space.walker(me.p, .3f, TALL, U_ME);
  legs.eye = legs.eyeWas = me.eye();
}
// Back in the street, at the stairs of the station he got to.
static void surface(bool dead) {
  const bool express=LCLine::ride==2;
  if(express){
    const bool ok=!dead && !LCLine::failure && LCLine::arrived &&
                  run.station==LCLine::to(LCLine::mission) && (LCLine::mission==21 || LCLine::tape);
    if(!ok){run.station=LCLine::from(LCLine::mission);LCLine::tape=LCLine::cache=false;}
    else if(LCLine::cache)drugs.st.comp[2]=std::min(99999,drugs.st.comp[2]+3);
    LCLine::ride=ok?3:-1;
    run.pay=0;
  }
  float yaw = 0;
  const vec3 at = entrance(run.station, hero.p, yaw) - yawDir(yaw) * 3.f;  // a few steps from the gate, with the street before him
  const long paid = run.pay;
  const int wave = run.wave;
  hero.cash = std::min(CASH_LIMIT, hero.cash + paid);
  career.earned += paid;
  if(!express)gEnv.hour = ::HAL::Env::later(gEnv.hour,.4f+.12f*wave);
  if (hero.heat > 0) police.clear();
  hero.heat = 0;
  hero.hp = dead ? std::max(.45f, hero.hp * .6f) : 1;
  hero.stamina = 1;
  space.clear();
  hordeOpen();
  if(!express)lastRun = run;
  run = Run();
  me = Me();
  if (!stairs().empty()) {
    W.stream(at, {0, 0, 0}, true);
    player.toFoot(Player::freeNear(at, at.y + 1.2f), yaw + PI);
    player.board = true;
    mcam.yaw = cam.yaw = wrapPi(yaw + PI);
  }
  player.equipStreet();
  player.fadeT = 1.25f;
  gate = Gate();
  gate.back = express && LCLine::ride<0 ? 2.4f : 0;
  if(!express)gDash.say(dead ? "OFF THE CLOCK" : "SHIFT OVER", (paid > 0 ? "+$" + commas(paid) + ".  " : std::string()) + slipNote, dead ? 0xff5a4a : 0x7dff5a, 5);
  if (paid > 0) snd.play(SX_CASH, .6f);
  snd.play(SX_CLANK, .5f, 0, .6f);
}
static bool atStairs() {  // at the foot of them or anywhere on the flight: whoever runs to the top in a hurry finds the way out there too
  const vec3 d = me.p - stationExit();
  return fabsf(d.x) < 1.95f && d.z < 1.65f && d.z > -7;
}
static bool wayOut(const Input &in) { return !me.frozen && atStairs() && (in.hit[K_ACT] || me.p.y > 3.1f); }  // he asks for it, or he has climbed all the way up
static void leave() {
  const bool ran = run.phase == FIGHT;
  if (ran) career.stars = std::max(1.f, career.stars - .12f);
  writeSlip(false, ran);
  me.frozen = true;
  phaseTo(UP);
}
// The next station is put together while the current is off in the tunnel: nothing of it is drawn before the train rolls in.
static const float RIDE_T = 8.0f;  // how long the tunnel goes on before the train begins to slow down for the next station
static void nextStation() {
  run.station = LCLine::ride==2 ? LCLine::to(LCLine::mission) : (run.station + 1) % STOP_N;
  run.stop++;
  run.seed = run.seed * 1664525u + 1013904223u;
  fxOpen();
  space.clear();
  stationOpen(run.station, run.seed);
  trainKeep();
  hordeKeep();
  me.body = space.walker(me.p, .3f, me.crouch ? SMALL : TALL, U_ME);
}
// On every other ride the end door of the car opens, and it is not the conductor.
static void stowaways() {
  if (run.stop < 3 || run.stop % 2 == 0 || show.taken) return;  // on the others one comes in through the window, see trainTick()
  const int w = run.wave + 1, n = std::min(3 + w / 4, 6);
  const vec3 e = trainEnd(), in_ = flat(me.p - e);
  if (len(in_) < 3) return;
  for (int i = 0; i < n; i++) {
    const int k = i % 3 == 1 && w > 3 ? Z_RUNNER : i % 3 == 2 && w > 2 ? Z_CRAWLER : Z_SHAMBLER;
    const int z = hordeMake(k, 1 + .06f * (w - 1), k == Z_RUNNER ? .8f : 1.25f, e + norm(in_) * (.75f * (i / 2)) + vec3{0, .03f, i & 1 ? .32f : -.32f}, atan2f(in_.z, in_.x));
    if (z >= 0) zed[z].awake = true;
  }
  tell("TICKET INSPECTION", "The end door just opened. None of them has a ticket.", 3);
  snd.at(SX_DOORS, e + vec3{0, 1, 0}, 1, .8f);
  snd.at(SX_GROAN, e + vec3{0, 1.4f, 0}, 1, .8f);
  me.shake = std::max(me.shake, .2f);
}
// Story express uses the ordinary route's physics, train, walkers and first-person kit.
// The platform rush spills into the car during the blackout. The second rush, if any,
// starts on arrival. No supply screen, pay slip, record or dispatch state is involved.
static bool tapeNear(){
  return LCLine::lab() && len(flat(LCLine::recorder-me.p))<1.94f && me.p.z<-8.35f && me.p.y<1.5f;
}
static void expressEnd(const char* why){
  if(run.phase==UP || run.phase==DEAD) return;
  LCLine::failure=why;
  me.frozen=true;
  me.sprint=false;
  if(why)snd.play(SX_FAILED,.58f);
  phaseTo(UP);
}
static void expressTick(const Input& in,float dt,float wdt){
  using namespace LCLine;
  const bool finale=mission==21;
  if(finale && !arrived && trainState()==TR_OPEN)boarding+=dt;
  if(mission==13&&arrived&&!tape&&tapeNear()&&!(speechBus::barks&(1u<<8))){
    speechBus::barks|=1u<<8;speechBus::add("SABLE","That's the last copy, Dex.",speechBus::TRAIN);
  }
  if(wayOut(in) && !(tapeNear() && !cache && run.phase==CLEAR)){
    bool ok=arrived && run.phase==CLEAR && (finale || tape);
    expressEnd(ok ? nullptr : !arrived ? "You left before the last train." :
               !finale && !tape ? "You left the tape in the lab." : "The platform is still overrun.");
  }
  switch(run.phase){
    case DOWN:
      for(float q:{.10f,.48f,.86f,1.22f}) if(run.t>=q && run.t-dt<q) footfall(.6f);
      if(run.t>1.5f){phaseTo(READY);trainCall();}
      if(mission==13&&run.phase==READY)speechBus::once(13,0,speechBus::TRAIN);
      break;
    case READY:
      if(run.t>(arrived?1.8f:3.f)){
        startWave();
        // Keep this a direct service even if a normal shift would roll a second train.
        show.turn=Show::PLAIN;
        show.early=true;
        show.met=~0u;
        show.n=finale?(arrived?13:10):8;
        for(int i=0;i<show.n;i++)show.kind[i]=(i%4==2)?Z_RUNNER:(i%4==3)?Z_CRAWLER:Z_SHAMBLER;
        if(finale){
          show.kind[1]=Z_ARMOR;
          if(arrived){show.kind[7]=Z_ARMOR;show.kind[5]=Z_SPITTER;}
        }
        if(!finale&&!arrived)speechBus::once(13,1,speechBus::TRAIN);
        run.total=run.left=show.n;
        snd.play(SX_BELL,.4f,0,.8f);
      }
      break;
    case FIGHT:
      feedWave(wdt);
      if(show.at>=show.n && !hordeAlive() && run.t>.5f){
        me.hp=std::min(st.hp,me.hp+.20f*st.hp);
        me.armor=std::min(st.armor,me.armor+.5f*st.armor);
        gunsRefill(.25f);
        snd.play(SX_PASSED,.42f);
        show.away=0;
        phaseTo(CLEAR);
      }
      break;
    case CLEAR:
      if(arrived){
        if(!finale && in.hit[K_ACT] && !me.frozen && tapeNear() && (!tape || !cache)){
          if(tape)cache=true;else tape=true;
          flash=3.25f;
          snd.play(SX_DOOR,.48f,0,1.45f);
          snd.play(SX_BELL,.58f,0,tape && cache?1.38f:1.04f);
        }
      }else{
        if(trainState()==TR_NONE)trainCall();
        if(trainState()==TR_OPEN){
          show.away=aboard(me.p) && !me.frozen ? show.away+dt : 0;
          if(show.away>.65f && (!finale || boarding>3.7f)){
            show.away=0;
            trainClose();
            phaseTo(BOARD);
          }else if(run.t>80 && !aboard(me.p)){
            trainClose();
            expressEnd("You missed the last train.");
          }else if(!show.nagged && run.t>65){
            show.nagged=true;
            snd.play(SX_BELL,.77f,0,.71f);
          }
        }
      }
      break;
    case BOARD:
      show.away=aboard(me.p)?0:show.away+dt;
      if(trainTunnel()){
        show.built=show.called=show.stowed=false;
        phaseTo(RIDE);
        if(finale)speechBus::add("THE HOUSE","Good evening. Your account is overdue.",speechBus::TRAIN);
        else speechBus::once(13,2,speechBus::TRAIN);
      }else if((show.away>1.1f && trainState()==TR_GOING) || trainState()==TR_NONE || run.t>30)
        expressEnd("You missed the last train.");
      break;
    case RIDE:
      if(!show.built && run.t>4.65f){
        show.built=true;
        nextStation();
      }
      if(show.built && !show.stowed && run.t>5.1f){
        show.stowed=true;
        // Put the last two of the ambush in the player's actual car, never across a wall.
        const vec3 e=trainEnd(),d=flat(me.p-e);
        if(len(d)>3.f){
          for(int i=0;i<2;i++){
            int k=hordeMake(i?Z_SHAMBLER:Z_RUNNER,.92f,.86f,e+norm(d)*(i?.1f:1.2f),
                            atan2f(d.z,d.x));
            if(k>=0)zed[k].awake=true;
          }
          snd.at(SX_DOORS,e+vec3{0,1,0},1,.7f);
          snd.at(SX_GROAN,e+vec3{0,1.4f,0},1,.8f);
          me.shake=std::max(me.shake,.16f);
        }
      }
      if(show.built && !show.called && run.t>RIDE_T){show.called=true;trainCall();}
      run.left=hordeAlive();
      if(show.called && trainState()==TR_OPEN && !me.frozen){
        arrived=true;
        show=Show();
        if(finale){
          wave=run.wave=2;
          phaseTo(READY);
        }else{
          show.early=true;
          show.met=~0u;
          phaseTo(run.left?FIGHT:CLEAR);
        }
      }else if(run.t>45)expressEnd("Lost the signal in the tunnel.");
      break;
    case DEAD:
      if(run.t>2.2f)surface(true);
      break;
    case UP:
      for(float q:{.15f,.55f,.95f,1.35f})if(run.t>=q && run.t-dt<q)footfall(.5f);
      if(run.t>1.5f)surface(false);
      break;
    default:break;
  }
  flash=std::max(0.f,flash-dt);
  if(run.on()){
    hudTick(in,dt);
    noiseTick(dt);
  }
}
void tick(const Input &in, float dt) {
  run.t += dt;
  me.hurtT += dt;
  legs.pain += dt;
  show.multiT += dt;
  if (run.combo && (run.comboT -= dt) <= 0) run.combo = 0;
  // the last one of a wave falls slowly
  run.slow = show.clear > 0 ? lerpM(1, .22f, smooth(0, .35f, show.clear) * smooth(0, .06f, 1.5f - show.clear)) : 1;
  show.clear = std::max(0.f, show.clear - dt);
  const float wdt = dt * run.slow;

  walkMe(in, wdt);
  if (run.phase != DOWN && run.phase != DEAD && run.phase != UP) gunsTick(in, wdt);
  headMe(wdt);
  hordeTick(wdt);
  stationTick(wdt);
  if (in.hit[K_ACT] && !me.frozen) trainAct();
  trainTick(wdt);
  if (const vec3 q = trainLeap(); dot(q, q) > 0) {  // the train and all in it are somewhere else at once: his head must not fly there
    legs.eye += q;
    legs.eyeWas += q;
    legs.climbA += q;
    legs.climbB += q;
  }
  fxTick(wdt);
  space.tick(wdt);
  if (st.regen > 0 && legs.pain > 3.5f && me.hp > 0 && me.hp < st.hp) me.hp = std::min(st.hp, me.hp + st.regen * wdt);

  if(LCLine::ride==2){expressTick(in,dt,wdt);return;}
  switch (run.phase) {
    case DOWN:  // the stairs, in the dark
      for (float q : {.10f, .48f, .86f, 1.22f})
        if (run.t >= q && run.t - dt < q) footfall(.6f);
      if (run.t > 1.5f) {
        phaseTo(READY);
        tell(stationName(run.station), (run.wave > 1 ? fmt("Regulars skip the warm-up: you start at wave %d.", run.wave)
                                         : std::string(job.state == Job::TAKEN && job.station == run.station ? "Clear the platform and HEADHUNT pays." : "Your shift starts now.")), 3.2f);
      }
      break;
    case READY: {
      const float wait = run.stop ? 3.1f : 4.2f;
      if (!show.waved && run.t > wait - 2.6f) {
        show.waved = true;
        const char *const *w = run.wave % 6 == 0 ? KIND_SAY[Z_BOSS] : waveSay(run.wave);
        tell(fmt("WAVE %d: %s", run.wave, w[0]), w[1], 3.4f);
        snd.play(SX_BELL, .35f, 0, .8f);
      }
      if (run.t > wait) startWave();
      break;
    }
    case FIGHT:
      feedWave(wdt);
      if (trainState() == TR_OPEN && show.haul != 2 && !show.early) {  // the train he came with goes on without him
        show.away = !aboard(me.p) && len(flat(trainDoor() - me.p)) > 2.2f ? show.away + dt : 0;
        if (show.away > 1) trainClose();
      }
      if (show.at >= show.n && !hordeAlive() && run.t > .5f) {
        if (show.clear <= 0 && !show.chimed) {
          show.clear = 1.5f;
          show.chimed = true;
        } else if (show.clear <= 0)
          cleared();
      }
      if (run.phase == FIGHT && wayOut(in)) leave();
      break;
    case CLEAR:
      if (!show.called && run.t > .9f && (trainState() == TR_NONE || trainState() == TR_OPEN)) {  // the last one has to be out of the way first
        show.called = true;
        if (trainState() == TR_NONE) trainCall();
        tell(trainState() == TR_OPEN ? "YOUR TRAIN IS WAITING" : "NEXT TRAIN ARRIVING", "Get on it for harder work and better pay, or take the stairs and the money.", 5);
        noiseMarcy((trainState() == TR_OPEN ? MARCY_WAITS : MARCY_TRAIN) + (run.stop > 0));
      }
      if (!show.nagged && run.t > 55) {
        show.nagged = true;
        tell("LAST CALL", "The train will not wait. Whoever is on their way down will not either.", 4);
        noiseMarcy(MARCY_LAST);
      }
      if (run.t > 80 && !me.frozen && !aboard(me.p) && trainState() != TR_COMING) {  // he likes it here: the next wave comes to him
        if (trainState() == TR_OPEN) trainClose();
        run.wave++;
        show.waved = show.chimed = false;
        phaseTo(READY);
        break;
      }
      if (wayOut(in)) {
        leave();
        break;
      }
      show.away = trainState() == TR_OPEN && aboard(me.p) && !me.frozen && run.t > 1.6f ? show.away + dt : 0;
      if (show.away > .45f) {
        show.away = 0;
        trainClose();
        phaseTo(BOARD);
      }
      break;
    case BOARD:
      show.away = aboard(me.p) ? 0 : show.away + dt;
      if (show.away > .25f && !trainTunnel() && trainState() != TR_COMING) {  // he has changed his mind: the doors open again, or it leaves without him
        show.called = trainHold();
        show.away = 0;
        phaseTo(CLEAR);
        if (!show.called) tell("MISSED IT", "There is another one right behind it. There always is.", 4);
      } else if (trainTunnel() || run.t > 30) {
        phaseTo(RIDE);
        show.built = false;
        show.called = false;
        tell(fmt("NEXT STOP: %s", stationName(run.station + 1)), RIDE_SAY[show.quote++ % 8], 6);
      }
      break;
    case RIDE:
      me.hp = std::min(st.hp, me.hp + st.hp * .012f * dt);
      if (!show.built && run.t > 4.65f) {  // see DARK_AT
        show.built = true;
        nextStation();
      }
      if (show.built && !show.stowed && run.t > 4.9f) {  // when the lamps come on again, there they are
        show.stowed = true;
        stowaways();
      }
      if (show.built && !show.called && run.t > RIDE_T) {
        show.called = true;
        show.told = false;
        trainCall();
      }
      if (show.called && !show.told && !trainTunnel()) {
        show.told = true;
        tell(stationName(run.station), "Mind the gap. And the arms.", 3.2f);
      }
      if (show.called && (trainState() == TR_OPEN || run.t > 45) && !me.frozen) {
        if (!show.taken) run.wave++;
        show.taken = show.waved = show.chimed = false;
        show.away = 0;
        phaseTo(READY);
      }
      break;
    case DEAD:
      if (run.t > 2.2f && (slipDone() || run.t > 25)) surface(true);
      break;
    case UP:
      for (float q : {.15f, .55f, .95f, 1.35f})
        if (run.t >= q && run.t - dt < q) footfall(.5f);
      if (run.t > 1.5f && (slipDone() || run.t > 25)) surface(false);
      break;
    default:
      break;
  }
  // He got on a train in the middle of it all and it left with him: that is one way out. The same wave waits at the next station.
  if ((run.phase == READY || run.phase == FIGHT || run.phase == CLEAR) && trainTunnel()) {
    show.taken = run.phase != CLEAR;
    show.built = show.called = false;
    show.chimed = false;
    show.clear = 0;
    phaseTo(RIDE);
    tell(fmt("NEXT STOP: %s", stationName(run.station + 1)), RIDE_SAY[show.quote++ % 8], 6);
  }
  if (!run.on()) return;
  hudTick(in, dt);
  noiseTick(dt);
}
static float blackout() {  // 1 clear .. 0 black
  switch (run.phase) {
    case DOWN:
      return smooth(.55f, 1.5f, run.t);
    case UP:
      return 1 - smooth(.1f, 1.2f, run.t);
    case DEAD:
      return 1 - .72f * smooth(1.2f, 2.6f, run.t);
    default:
      return 1;
  }
}
View view(float, float mix) {
  View v;
  v.eye = lerpM(legs.eyeWas, legs.eye, mix);
  const vec3 k = lerpM(legs.kickWas, legs.kick, mix);
  const float t = gTime * 1.f, s = std::min(1.3f, me.shake) * (front.shake ? 1.f : 0.f);
  const float sy = s * .020f * (sinf(t * 47) + .6f * sinf(t * 83 + 1)), sp = s * .020f * (sinf(t * 53 + 2) + .6f * sinf(t * 91)), sr = s * .024f * sinf(t * 39 + 4);
  const float yaw = me.yaw + k.y + sy, pitch = clampf(me.pitch - k.x + sp, -1.54f, 1.54f);
  v.at = v.eye + norm(yawDir(yaw) * cosf(pitch) + vec3{0, -sinf(pitch), 0}) * 5;
  v.fov = me.fov * lerpM(1, gunZoom(), smooth(0, 1, held.aim));
  v.roll = legs.roll + k.z + sr;
  if(held.arm!=AR_SAW && gunMotion.weapon==responseKind(held.arm)) {
    v.at=v.eye+gunMotion.direction(norm(v.at-v.eye))*5;
    v.roll+=gunMotion.angles().z;
    v.fov+=gunMotion.fov();
    if(held.arm==AR_RAIL)v.fade*=1+.17f*gunMotion.pulse;
  }
  v.fade = blackout();
  v.sat = run.phase == DEAD ? lerpM(1.04f, .15f, sat(run.t)) : lerpM(.45f, 1.04f, sat(me.hp / (.35f * st.hp)));
  v.focus = 6;
  return v;
}
void draw(const View &v, float mix, Mesh &m) {
  MB b(&m);
  bodyMix = mix;
  zedDraw(b, v, mix);  // first: helpers bend the dead while the rest is drawn here
  if (!trainTunnel()) stationDraw(b, v, mix);
  else stationAhead();
  trainDraw(b, v, mix);
  if(LCLine::lab())LCLine::drawLab(b);
  if(LCLine::ride==2 && LCLine::mission==21 && !run.stop && LCLine::boarding<3.7f && (run.phase==READY || run.phase==FIGHT || run.phase==CLEAR)){
    static Snap passenger;
    passenger.t=gTime;
    NpcS actor{};
    float t=LCLine::boarding;
    actor.id=918;actor.p={3.8f*smooth(1.95f,3.8f,t),.025f,2.09f+2.9f*smooth(.43f,2.12f,t)};
    actor.speed=t<.43f?0:1.9f;
    actor.yaw=-PI*.5f+PI*smooth(.02f,.43f,t)-PI*.5f*smooth(1.88f,2.3f,t);
    actor.phase=std::max(.0f,t-.43f)*8.5f;
    lcPerform(b,passenger,actor,castLook(C_BROKER),len(v.eye-actor.p),false);
  }
  if (run.phase != DOWN && run.phase != DEAD && run.phase != UP) gunsDraw(b, v, mix);
  fxDraw(b, v, mix);
}
int marks(Mark *out, int most) {
  int n = 0;
  auto put = [&](vec3 p, const char *t, unsigned c) {
    if (n < most) out[n++] = {p, t, c};
  };
  const vec3 out_ = atStairs() ? vec3{stationExit().x, me.p.y + 1.45f, me.p.z - 1.5f} : stationExit() + vec3{0, 1.5f, 0};  // on the flight the sign stays a step ahead of him
if(LCLine::ride==2){
    constexpr unsigned amber=0xffbc53,cyan=0x65ecee;
    if(run.phase==FIGHT || run.phase==RIDE || run.phase==READY){
      if(run.phase==RIDE || (show.at>=show.n && run.left<=4))
        for(auto &z:zed)if(z.on && !z.dead)
          put(z.p+vec3{0,2.1f*z.scale,0},z.kind==Z_ARMOR?"HOUR":run.left==1?"LAST ONE":"",0xff5a4a);
      if(atStairs())put(out_,"[E] Abandon ride",amber);
    }else if(run.phase==CLEAR && !LCLine::arrived){
      if(!aboard(me.p) && trainState()==TR_OPEN)put(trainDoor()+vec3{0,1.63f,0},"BOARD",amber);
      if(atStairs())put(out_,"[E] Abandon ride",cyan);
    }else if(run.phase==CLEAR){
      bool archive=LCLine::lab() && !LCLine::tape;
      if(archive)put(LCLine::recorder+vec3{0,.73f,0},tapeNear()?"[E] Take House tape":"OLD LAB",amber);
      else if(LCLine::lab() && tapeNear() && !LCLine::cache)
        put(LCLine::recorder+vec3{.32f,.22f,.13f},"[E] Take TAR",cyan);
      else put(out_,atStairs()?"[E] Surface":"STAIRS",amber);
    }
    return n;
  }
  if (run.phase == FIGHT) {
    if (run.left <= 3 && show.at >= show.n)
      for (auto &z : zed)
        if (z.on && !z.dead) put(z.p + vec3{0, 2.05f * z.scale, 0}, run.left == 1 ? "LAST ONE" : "", 0xff5a4a);
    if (atStairs()) put(out_, "[E] Run for it, minus a fifth", 0x7dff5a);
  } else if (run.phase == CLEAR) {
    if (trainState() == TR_OPEN) put(trainDoor() + vec3{0, 1.5f, 0}, "BOARD", 0xffc020);
    {
      static char t[64];
      const long b = ledger.shift;
      snprintf(t, sizeof t, b > 0 ? "%s +$%s" : "%s", atStairs() ? "[E] Up to the street" : "STREET", commas(b).c_str());
      put(out_, t, 0x7dff5a);
    }
  }
  return n;
}
}  // namespace under
