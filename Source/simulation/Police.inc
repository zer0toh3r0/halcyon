// ============================================================================
//  12. POLICE AND ARMED PEOPLE
//      Wanted stars, precincts, patrols, tactical response and crews.
//      Dispatch uses the same law, witnesses and escape clocks at every tier.
// ============================================================================
namespace Raceway { static bool active(); }
static const int LAW_N = NPC_ALL - NPC_N;
enum ActorRole { AR_COP, AR_SWAT, AR_THUG };
struct Actor {  // slot k is person NPC_N + k for everybody else (life.npc, Snap::npc, `who` of an event)
  enum Job {
    BEAT,
    HUNT,
    BOARD,
    POST,
    FLEE
  };  // walking his round or standing about; after the player; back to his car; keeping to a spot and shooting from there; running for his life
  bool on = false, hostile = false, out = false;
  int id = 0, role = AR_COP, job = BEAT, unit = -1, weapon = WP_PISTOL, rag = -1, turn = 0, blow = 0, shots = 0,
      block = -1;  // out: he will not get up again. unit: the car he belongs to. turn: which way round he goes about an obstacle
  vec3 p, v, post, dir, at;
  float yaw = 0, sp = 0, phase = 0, hp = 1, react = 0, t = 0, probe = 0, think = 0, fire = 1, aim = 0, pitch = 0, kick = 0, hold = 0, stun = 0, swing = -1,
        struck = -9, lost = 9, downT = 0, crouch = 0, duck = 0, beat = 0, flash = 0, sayT = 0;
  bool sees = false, open = true;
  const char *say = nullptr;
  Look look;  // at: what the gun points at. hold: seconds of having a grip on the suspect. lost: seconds since he saw him. duck: seconds left behind cover.
              // open: his last look along the barrel showed nothing in the way
  int gang = -1, gangRole = 0, gangZone = -1, gangGroup = -1;  // a street crew: faction, soldier/dealer/street girl, the corner he belongs to, the fight he is in (-2 escort)
  int precinct = -1;  // 0..13 corner watch, 14..27 station walk
  int partner = 0;
  bool gangFollow = false;  // stays close to the player instead of holding a corner
  float fightT = 0;         // seconds left of being in a gang fight; police and rivals can see it
  int gangFoe = -1;         // for officers: the fighting crewman this one is dealing with
  bool gun() const { return weapon >= WP_PISTOL; }
};
struct Squad {  // a car with people in it who act together
  enum Task { PATROL, CHASE, BLOCK, LEAVE, CROOK, ANSWER, DEPLOY };
  bool on = false, law = true, boots = false;
  int station = -1;
  float pitT=0,pitSide=0;
  int car = -1, crew = 2, task = CHASE, rank = 0, weapon = WP_PISTOL, foe = -1;
  int gang = -1, side = -1, zone = -1;  // a crew car: which crew, which side of the war, which corner
  uint32_t gen = 0;
  Pilot pilot;
  float t = 0, still = 0, fire = 2, over = 0, toT = 0;
  vec3 to;  // crew: how many are inside; boots: a Boot Boy's crew; rank: 0 the closest pursuer; foe: vehicle it is after, -1 the player; CROOK: runs from
                 // the police; ANSWER: somebody has called them to that place.
};
struct Chopper : MachineS {
  enum Stage { APPROACH, HOVER, INSERT, EXTRACT } stage=APPROACH;
  bool down=false, elite=false;
  vec3 v, beam, via, origin;
  quat q;
  float yaw=0, rotor=0, t=0, stageT=0, next=0, blocked=0;
  int dropped=0, station=-1;
};
struct GroundMachine : MachineS {
  vec3 v,home,face,lock;
  int post=-1;
  float yaw=0, provoke=0, burst=0, fire=0, cool=0, scanT=0, track=0, wreckT=0, bump=0;
};
struct DropOfficer : Actor {
  enum Arm { BREACH, ARC, COIL, TALON } arm=BREACH;
  float rope=0,charge=0,blade=0,coverT=0,avoid=0;
  vec3 landing, ropeStart, lock, cover;
  bool hasCover=false;
};
struct ResponseTier {
  int cruisers, watchers, armour, wardens;
  bool blocks, transport, glass;
};
// Additive free-roam response. The chase fleet excludes stationary
// barricades and cars currently answering gang/civil calls.
static constexpr ResponseTier responseTable[6]={
  {0,0,0,0,false,false,false},
  {0,0,0,0,false,false,false},
  {2,0,0,0,false,false,false},
  {3,2,0,0,true, false,false},
  {3,2,1,2,true, true, false},
  {4,2,2,2,true, true, true}
};
struct Police {
  static const int UNITS = 14, STRIPS = 4;
  Actor a[LAW_N];
  Squad u[UNITS];
  Ragdoll rag[RAG_ALL - RAG_N];
  int ragOf[RAG_ALL - RAG_N];
  Chopper heli;
  GroundMachine warden[5], watcher[2]; // 3 sentries plus 2 mobile pairs of cannons
  DropOfficer team[12];               // 8 tactical and 4 Black Glass, outside NPC_ALL
  int hq=-1, tier=0, landed=0, glassLanded=0, watchersSent=0, wardensSent=0;
  bool tacticalSent=false,eliteSent=false,noGlass=false,searching=false;
  float postT=0, scoutT=0, heavyT=0, phaseT=0, attackT=0, reconT=0, shiftT=0;
  float lostPost[14]={},lostPair[28]={};
  bool secureTransport(const Vehicle &c) const {
    if(!c.mission || (c.kind!=VK_VAN&&c.kind!=VK_SUV))return false;
    for(const auto &m:u)if(m.law&&m.on&&m.car==c.id&&m.gen==c.gen)return true;
    return false;
  }
  bool suppressed() const { return NW::active()||Raceway::active()||cap<=0||LC::mission||LC::opening||LC::scene; }
  int level() const {return suppressed()||hero.dead||hero.busted?0:std::clamp(std::min(hero.stars(),int(ceilf(cap))),0,5);}
  void incident(float dt);
  void standDown(int st);
  void presence(float dt);
  bool stationLane(vec3 &p,float &heading);
  void patrol(Actor &n,float d,float dt);
  void support(float dt);
  void guard(GroundMachine &m,int index,float dt);
  void surveil(GroundMachine &m,int index,float dt);
  bool launch(bool glass);
  void withdraw();
  void boots(int index,float dt);
  bool stageOfficer(int i);
  void teamShot(DropOfficer &n,int i);
  int trace(vec3 o,vec3 d,float &distance) const;
  void strike(int id,vec3 p,vec3 dir,float power,int by);
  void shock(vec3 p,int by,float size);
  void snapshot(LawS &l) const;
  LawS::Strip strip[STRIPS];
  float stripT[STRIPS] = {};
  Rng r{9111};
  Look faces[64];
  int ids = 0;
  uint8_t holes[VEH_MAX] = {};
  uint32_t holesGen[VEH_MAX] = {};
  struct Report {
    float t, stars;
    int least;
    vec3 p;
  };
  std::vector<Report> calls;
  vec3 last;
  float unseen = 0, evade = 0, shown = 0, armed = 0, fought = 0, crimeT[4] = {}, spawnT = 0, blockT = 12, heliT = 0, rankT = 0, crookT = 140, answerT = 0,
        hurtT = 0, hp0 = 1, talkT = 0, beatT = 0;
  uint32_t known = 0;
  int shooters = 0, melee = 0, quick = 0;
  long tick = 0;
  float cap = 5, grip = 1;  // faces: looks by person number, so that a replay can still show who has left. last: where he was last seen; unseen: seconds ago;
                            // evade: 0..1 of the way to being forgotten; armed, fought: seconds left of "he has a gun", "he hits back"; known: the car they
                            // look for; quick: cars that come at once, after them a lost one takes its time to be replaced. Set by a running job every tick:
                            // cap: no more stars than this; grip: how many times longer an arrest takes

  // ---- for everyone else ----
  void init() {
    for (int &i : ragOf) i = -1;
  }
  void step(float dt);
  void write(Snap &s) const;
  void draw(MB &b, const Snap &s, const View &v);
  void crime(
      float stars, int least, vec3 p,
      bool certain = false);  // something the law minds: adds stars (fewer the more there are), at least `least`, if anybody saw it; certain: no witness needed
  // Free-roam incident accounting. The HUD, missions and saves continue
  // to use fractional heat. No second persistent wanted meter.
  float incidentTime=0,incidentBase=0;
  void raise(float stars, int least);
  void clear();  // resprayed, changed, forgiven: nobody looks for him any more
  void bribe() {
    if (hero.heat > 0) {
      const int reduced=hero.stars()-1;
      hero.heat = reduced<=0?0.f:cap<5?float(reduced):float(reduced-1)+.22f;
      incidentTime=0;
      shown = hero.heat;
      if (hero.heat <= 0) clear();
    }
  }
  int thug(vec3 p, float yaw, int weapon, const Look &k, bool hostile = true,
           float hp = .6f);  // a gangster on foot; hostile: attacks on sight, else only when provoked. Returns his person number or -1
  void gangAct(int k, float dt);                 // a member of a street crew: fights rivals, holds his corner or follows the player
  void gangBrawl(int k, int target, vec3 h, float d, float dt);
  void gangShoot(int k, int target, int by = DR_GANG);
  bool pickGangFoe(int k);
  void copGangAct(int k, float dt);
  int gang(int kind, vec3 p, float yaw, int crew, int weapon);  // a car full of them that hunts the player. Returns the vehicle or -1
  int gangCruise(int kind, vec3 p, float yaw, int gang, int crew, unsigned col);  // a signature ride out on its rounds
  int gangBackup(int kind, vec3 p, float yaw, int gang, int crew, int zone, int side, unsigned col, vec3 target);  // a full car to a turf war
  void enlist(int car, int crew);                               // a mission car whose Boot Boys come after the player from now on, bare-knuckled
  void rouse(int who, const char *s) {
    if (alive(who)) {
      Actor &n = a[who - NPC_N];
      if (!n.hostile) {
        n.hostile = true;
        n.job = Actor::HUNT;
        n.sayT = 0;
        say(n, s, 2.2f);
      }
    }
  }                // somebody hired by thug() has seen enough
  void callOff();  // the gangsters of a job go home
  bool alive(int who) const { return who >= NPC_N && who < NPC_ALL && a[who - NPC_N].on && !a[who - NPC_N].out; }
  void dismiss(int who) {
    if (who >= NPC_N && who < NPC_ALL) drop(who - NPC_N);
  }
  void puncture(int car, int wheel);
  bool wanted() const { return hero.heat > 0; }
  bool hunted() const { return hero.heat > 0 && unseen < 1.2f; }

  // ---- inside ----
  int person(int role, vec3 p, float yaw, int weapon, int unit = -1);
  void dress(int k, const Look &l);
  void drop(int k);
  void hit(int k, vec3 at, vec3 dv, float dmg);
  void hear();
  void watch(float dt);
  void footResponse();
  void spotted();
  void bust();
  int witness(vec3 p);
  void say(Actor &n, const char *s, float t = 1.6f);
  void act(int k, float dt);
  void brawl(int k, vec3 h, float d, float dt);
  void shootout(int k, vec3 h, float d, float dt);
  void go(Actor &n, vec3 to, float sp, float dt, bool face = true);
  vec3 course(Actor &n, vec3 d, float L);
  void shoot(int k);
  bool lineFree(vec3 o, vec3 to, int self);
  vec3 outOfCars(vec3 p, float r);
  vec3 mark(bool tyre = false);
  int unit(int kind, vec3 p, float yaw, int crew, int task);
  void drive(int i, float dt);
  void getOut(int i);
  void dispatch(float dt);
  bool spot(float r0, float r1, int side, vec3 &p, float &yaw);
  bool adopt();
  int room();
  void barricade(float left);
  void crooks();
  void answer(const Life::Call &call);
  void stroll(Actor &n, float d, float dt);
  void tyres(float dt);
  void fly(float dt);
  int insiders(int i) const {
    int n = 0;
    for (auto &q : a) n += q.on && !q.out && q.unit == i;
    return n;
  }
  static vec3 eye(const Actor &n) { return n.p + vec3{0, 1.6f - .55f * n.crouch, 0}; }
};
static Police police;
// Somebody you would rather not meet: dark hood or track top, no tourist's camera. gang 0..3 gives a crew its colour.
static Look thugLook(Rng &r, int gang = 0) {
  static const uint32_t C[] = {0x7a1a1c, 0x1f4a2c, 0x23346e, 0x4a2a66};
  Look l = randomLook(r);
  l.skinID=SK_HIRED;
  l.fem = l.skirt = l.phones = l.open = false;
  l.bag = l.hold = l.wear = 0;
  l.topT = r.chance(.45f) ? 1 : r.chance(.5f) ? 6 : 2;
  l.top = r.chance(.55f) ? rgb(C[gang & 3]) : rgb(r.chance(.5f) ? 0x202227 : 0x2c2a28);
  l.top2 = rgb(C[gang & 3]);
  l.pants = rgb(r.chance(.5f) ? 0x1b1d22 : 0x2f3a4e);
  l.baggy = r.r(1.1f, 1.4f);
  l.shoeT = 0;
  l.shoe = rgb(0xd8d8d4);
  l.hatT = l.topT == 1 && r.chance(.5f) ? 5 : r.chance(.6f) ? 1 : 0;
  l.hat = l.hatT == 5 ? l.top : rgb(C[gang & 3]);
  if (l.hairT == 1 || l.hairT == 4 || l.hairT == 5 || l.hairT == 9) l.hairT = 3;
  l.beard = r.i(4);
  l.belly = 0;
  l.bulk = r.r(1.0f, 1.16f);
  l.glasses = r.chance(.2f);
  return l;
}
// Lott's men: helmet, reflective vest, big yellow boots.
static Look bootLook(Rng &r) {
  Look l = thugLook(r);
  l.skinID=SK_LOTT;
  l.topT = 2;
  l.top = l.top2 = l.hat = rgb(0xf5c518);
  l.pants = rgb(0x26282c);
  l.hatT = 7;
  l.wear = WR_VEST | WR_BELT;
  l.shoeT = 2;
  l.shoe = rgb(0xe8b81a);
  l.belly = r.r(0, .5f);
  return l;
}
static void lawHit(int i, vec3 at, vec3 dv, float dmg) { police.hit(i - NPC_N, at, dv, dmg); }
// ============================================================================
//  12b. STREET CREWS
//      Six factions hold corners across the city. Soldiers walk the blocks,
//      crews meet at contested corners and settle it with bats and pistols,
//      and the player can pick a side from the GANGS page in the pause menu.
// ============================================================================
static constexpr int GANG_N = 6, GANG_TURF = 12;
static const char *const GANG_NAME[GANG_N] = {"REDLINE", "BLUE SHIFT", "ARC RIDERS", "SPECTRES", "ACID KIDS", "SCRAPPERS"};
static const char *const GANG_DESC[GANG_N] = {
  "Red optics, V8s and bootleg stims. They own the after-hours drag strip.",
  "Ex-corporate racers. Blue glass, silent radios, fast coupes.",
  "Bike couriers who move stolen memories under the traffic grid.",
  "Chrome riders from the blackout years. Violet halos on every jacket.",
  "BMX messengers who know every service alley in Halcyon.",
  "Orange visors and salvage steel. They strip cars down to the last chip."
};
static const char *const GANG_RIDE[GANG_N] = {"Vandal V8 muscle cars", "Vector GT sports cars", "Katana XR speedbikes", "Wraith choppers", "Flux BMX bikes", "Chip hatchbacks"};








static constexpr int GANG_VEH[GANG_N][2] = {{VK_MUSCLE, VK_MUSCLE}, {VK_SPORT, VK_SPORT}, {VK_SPORTBIKE, VK_SPORTBIKE}, {VK_CHOPPER, VK_CHOPPER}, {VK_BMX, VK_BMX}, {VK_COMPACT, VK_COMPACT}};
static const unsigned GANG_VEH_COL[GANG_N][2] = {{0xf21a48, 0x601436}, {0x325aff, 0x15215e}, {0x06e7ed, 0x08536a}, {0x6528bc, 0x36124c}, {0xaaff14, 0x129949}, {0xff7623, 0x69261c}};
// Riders retain their personal bikes. Each outfit has a car for its four-person response team.
static constexpr int reinforcementCar[GANG_N]={VK_MUSCLE,VK_SPORT,VK_SEDAN,VK_SUV,VK_VAN,VK_COMPACT};
static bool signatureRide(const VehS &o) {
  for(int j=0;j<GANG_N;j++) if(o.kind==GANG_VEH[j][0]||o.kind==reinforcementCar[j]) {
    for(unsigned col:GANG_VEH_COL[j]) if(len(o.col-rgb(col))<.0002f)return true;
    return false;
  }
  return false;
}
static constexpr int GANG_TURF_COUNT = GANG_TURF;
static_assert(GANG_TURF == 12, "the frame block carries one wash per gang corner");
static constexpr int GANG_TURF_INIT[GANG_TURF] = {5, 1, 0, 2, 1, 3, 0, 3, 2, 4, 5, 4};
static const vec3 GANG_TURF_POS[] = {
    HX_Turf1.p,
    HX_Turf2.p,
    HX_Turf3.p,
    HX_Turf4.p,
    HX_Turf5.p,
    HX_Turf6.p,
    HX_Turf7.p,
    HX_Turf8.p,
    HX_Turf9.p,
    HX_Turf10.p,
    HX_Turf11.p,
    HX_Turf12.p
};
static const char *const GANG_TURF_NAME[] = {
    "CRANE ROW",
    "THE NEEDLE",
    "FURNACE LANE",
    "MARQUEE STEPS",
    "THE SLATE",
    "THE COMB",
    "HARP TOLLS",
    "BELFRY LANDING",
    "CURVE WALK",
    "CANOPY GARDENS",
    "THE CHIMNEYS",
    "WEIR STEPS"
};
static const char *const GANG_TURF_KIND[GANG_TURF] = {"DRUG CORNER", "RED LIGHT", "DRUG CORNER", "SPEED SHOP", "HUSTLE", "BAR", "DRUG CORNER", "DOCKS", "PROTECTION", "NUMBERS", "RED LIGHT", "CHOP SHOP"};
static constexpr int GANG_TURF_KINDID[GANG_TURF] = {0, 2, 0, 4, 3, 5, 0, 6, 7, 3, 2, 1};
static constexpr int GANG_TURF_INCOME[GANG_TURF] = {22, 30, 34, 28, 26, 32, 24, 30, 36, 24, 26, 30};
struct Gangs {
  struct Roster {
    bool saved = false;
    float hp[16] = {};
    int arm[16] = {}, backup[2] = {};
  };
  struct Ref {
    int who = -1, id = -1;
  };
  struct VehRef {
    int id = -1;
    uint32_t gen = 0;
  };
  struct Turf {
    vec3 at, dir, side;
    const char *name = nullptr, *kind = nullptr;
    char label[64] = {};  // "CREW - CORNER", for the map hover and blips
    int kindId = 0, owner = 0, income = 0;
    float guardT = 0, streetT = 0, vehT[2] = {-9, -9};
    VehRef veh[2];
  };
  struct War {
    bool on = false;
    int atk = -1, def = -1, turf = -1;
    float t = 0, limit = 80;
    Ref side[2][8];  // three who started it, then a full car of backup each
    int n[2] = {0, 0};
  };
  int member = -1;
  Turf turf[GANG_TURF];
  War war;
  std::vector<Ref> escort;
  Rng rng{0x5eed};
  bool ready = false;
  float warT = 12, incomeT = 30, escortT = 0, lastVisitT = 0, crimeT = 0, patrolT = 5;
  int lastTurf = -1, lastRide = -1, patrolId = -1;
  uint32_t lastRideGen = 0, patrolGen = 0;
  Gangs();
  void ensure();  // fills in lane directions and parking once the city exists
  void reset(int who, const int *owners);
  void join(int g);
  void leave();
  void step(float dt);
  void reportFights(float dt);
  void rideAlong();
  void patrols(float dt);
  void joinEscort();
  void clearEscort();
  void cull();
  void updateTurf(int i, bool focus, float dt);
  void updateVeh(int i);
  void planWar();
  void startWar(int attacker, int defender, int t, const Roster *roster = nullptr);
  void finishWar(bool attackers);
  int spawnSoldier(int g, int zone, vec3 p, float yaw, int group, bool follow, int weapon = -1, float hp = -1);
  int spawnRole(int g, int role, int zone, vec3 p, float yaw);
  int countOwned(int g) const;
  long incomeOf(int g) const;
  int alive(const Ref &r) const;
  void drop(const Ref &r);
  void dropAll();
};
static Gangs gangs;
namespace LCCrew {
static bool isAlly(const Actor &n),friendly(const Actor &n),rivals(const Actor &n,const Actor &o);
static bool signal(const Squad &m),returning(int k,float dt);
static int soldier(int g,vec3 p,float yaw,int group,int slot);
}
// Resolve livery from the immutable vehicle snapshot. A civilian driving a
// repainted car never inherits crew identity. This is purely visual.
static int roadCrew(const VehS &o){
  if(o.driver==DR_PLAYER && o.crew>0 && gangs.member>=0 && gangs.member<GANG_N)return gangs.member;
  if(o.driver!=DR_GANG)return -1;
  for(int j=0;j<GANG_N;j++)if(o.kind==GANG_VEH[j][0]||o.kind==reinforcementCar[j])
    for(unsigned col:GANG_VEH_COL[j])if(len(o.col-rgb(col))<.0002f)return j;
  return -1;
}
