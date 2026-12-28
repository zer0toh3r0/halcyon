// ---- one instant of the world ------------------------------------------------
// Everything that moves is written into a Snap each tick. The live view and the replay both draw from interpolated Snaps, so a replay shows exactly what
// happened.

static const int NPC_N = 96, NPC_ALL = NPC_N + 26, BIRD_N = 20,
                 FAR_N = 448;  // people from NPC_N to NPC_ALL belong to the police module: officers and gangsters
enum SnapFlag {
  SNF_GROUND = 1,
  SNF_GRIND = 2,
  SNF_METAL = 4,
  SNF_WET = 8,
  SNF_BAIL = 16,
  SNF_MANUAL = 32,
  SNF_LAND = 64,
  SNF_BRAKE = 128,
  SNF_BOARD = 256,
  SNF_HIDE = 512
};  // BOARD: draw the skateboard. HIDE: the player is inside something closed
enum PMode {
  PM_FOOT,
  PM_BOARD,
  PM_CAR,
  PM_BIKE,
  PM_RAGDOLL,
  PM_SWIM,
  PM_ENTER,
  PM_SEX,
  PM_JET
};  // PM_BIKE: motorcycles and bicycles. PM_ENTER: climbing in or out, nobody steers. PM_SEX: bent over somebody, thrusting
struct NpcS {
  vec3 p;
  float yaw = 0, phase = 0, speed = 0, react = 0, cheer = 0, phone = 0, talk = 0, clap = 0, gaze = 0;
  int16_t id = -1, pose = 0;
  float a = 0, b = 0;
  int16_t look = -1;
  int8_t hold = 0, kit = 0;
  uint8_t gone = 0;
  vec3 pet;
  float petYaw = 0, petPh = 0;
  int16_t item = 0;
};  // id: which person (stable while they exist), -1 empty. pose: PoseKind, a and b its parameters. look: index into gWardrobe. hold, kit: what the hands do
    // and carry (HD_ and KT_ in 50c_hands.inc). pet: the dog on the leash
struct FarS {
  int16_t link = -1, look = 0, id = 0;
  int8_t lat = 0;
  uint8_t kit = 0;
  float s = 0;
};  // somebody too far off to matter: s metres along a link of life.net, lat sixteenths of a metre to the right. kit: KT_ and FG_ bits in 50h_far.inc
struct BirdS {
  vec3 p;
  float yaw = 0, flap = 0, fly = 0, peck = 0;
};
struct RagS {
  int16_t npc = -1;
  Skel k;
};                                                 // a limp body: npc is the slot in Snap::npc it belongs to
static const int RAG_N = 24, RAG_ALL = RAG_N + 6;  // the last ones are the police module's too
// Dedicated Nightwatch snapshot. Actors in a rope team do not borrow the
// addresses reserved for civilians, gang wars or mission actors.
struct MachineS {
  vec3 p{}, dir{1,0,0}, aim{};
  float hp=1, phase=0, speed=0, spin=0, flash=0, door=0, angle=0, stride=0;
  bool on=false, dead=false, angry=false, scan=false;
};
struct LawS {
  MachineS warden[5], watcher[2], ship;
  NpcS team[12];
  float charge[12]={};
  vec3 p, beam;
  quat q;
  float rotor = 0;
  bool heli = false;
  int16_t armour[6] = {-1, -1, -1, -1, -1, -1};
  struct Strip {
    vec3 p;
    float yaw = 0, half = 0;
  } strip[4];
};  // the police helicopter and where its light falls, vehicles with police livery bolted on, and spike strips (half 0: none)
enum PoseKind {
  PK_NONE,
  PK_RAGDOLL,
  PK_COWER,
  PK_RUN,
  PK_AIM,
  PK_PUNCH,
  PK_SIT,
  PK_DRIVE,
  PK_HANDSUP,
  PK_FALLEN,
  PK_ENTER,
  PK_SEX
};  // NpcS::pose. RAGDOLL: a = index into Snap::rag. SEX: a = thrust phase, b = 0 doggy 1 missionary, item bit 0 = anal
static const int ROCKET_N = 3;
struct Snap {
  int jet=-1;
  float bank=0,elevation=0,gear=1,thrust=0;
  float t = 0, hour = 17;
  Skel sk;
  vec3 boardP;
  quat boardQ;
  vec3 pos, vel, up{0, 1, 0};
  float heading = 0, shake = 0;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;
  vec3 aim;  // item: what is in the player's hand (a Weapon), + 16 while the muzzle flashes, 32 while the launcher is empty, 64 with a rocket in the left hand;
             // aim: where he points a gun, 0 when he does not. A launcher or a saw always points somewhere
  float railCharge = 0;
  float saw = 0, rev = 0, load = 0, chain = 0;  // the chain saw: how loud it runs, 0..1 throttle, how hard it bites, metres its chain has run
  struct RocketS {
    vec3 p, d{1, 0, 0};
    float t = -1;
  } rocket[ROCKET_N];  // t: seconds since it left, -1 none
  NpcS npc[NPC_ALL];
  BirdS bird[BIRD_N];
  VehS veh_[VEH_MAX];
  DebS deb[DEB_N];
  RagS rag[RAG_ALL];
  FarS far[FAR_N];
  LawS law;
};
static float lerpAng(float a, float b, float t) { return a + wrapPi(b - a) * t; }
static void mixSnap(Snap &o, const Snap &a, const Snap &b, float t) {
  const Snap &n = t < .5f ? a : b;
  float jump = len(a.pos - b.pos) > 6 ? 1.f : t;
  o.t = lerpM(a.t, b.t, t);
  o.hour = n.hour;
  for (int i = 0; i < J_N; i++) o.sk.j[i] = lerpM(a.sk.j[i], b.sk.j[i], jump);
  o.boardP = lerpM(a.boardP, b.boardP, jump);
  o.boardQ = qlerp(a.boardQ, b.boardQ, t);
  o.pos = lerpM(a.pos, b.pos, jump);
  o.vel = lerpM(a.vel, b.vel, t);
  o.up = norm(lerpM(a.up, b.up, t));
  o.heading = lerpAng(a.heading, b.heading, t);
  o.shake = lerpM(a.shake, b.shake, t);
  o.flags = n.flags;
  o.mode = n.mode;
  o.veh = n.veh;
  o.jet = n.jet;
  const float j = a.jet==b.jet && jump<1 ? t : (&n==&a?0.f:1.f);
  o.bank=lerpM(a.bank,b.bank,j); o.elevation=lerpM(a.elevation,b.elevation,j);
  o.gear=lerpM(a.gear,b.gear,j); o.thrust=lerpM(a.thrust,b.thrust,j);
  if(a.jet!=b.jet) { o.pos=n.pos; o.heading=n.heading; o.vel=n.vel; }
  o.item = n.item;
  o.aim = lerpM(a.aim, b.aim, t);
  o.saw = lerpM(a.saw, b.saw, t);
  o.railCharge = lerpM(a.railCharge, b.railCharge, t);
  o.rev = lerpM(a.rev, b.rev, t);
  o.load = lerpM(a.load, b.load, t);
  o.chain = lerpM(a.chain, b.chain, t);
  for (int i = 0; i < ROCKET_N; i++) {
    const Snap::RocketS &x = a.rocket[i], &y = b.rocket[i];
    o.rocket[i] = y;
    if (x.t >= 0 && y.t >= x.t) o.rocket[i] = {lerpM(x.p, y.p, t), norm(lerpM(x.d, y.d, t)), lerpM(x.t, y.t, t)};
  }
  for (int i = 0; i < NPC_ALL; i++) {
    const NpcS &x = a.npc[i], &y = b.npc[i];
    NpcS &z = o.npc[i];
    float k = x.id != y.id || len(x.p - y.p) > 2 ? 1 : t;
    z = y;
    if (k < 1) {
      z.p = lerpM(x.p, y.p, k);
      z.yaw = lerpAng(x.yaw, y.yaw, k);
      z.phase = lerpM(x.phase, y.phase, k);
      z.speed = lerpM(x.speed, y.speed, k);
      z.react = lerpM(x.react, y.react, k);
      z.cheer = lerpM(x.cheer, y.cheer, k);
      z.phone = lerpM(x.phone, y.phone, k);
      z.talk = lerpM(x.talk, y.talk, k);
      z.clap = lerpM(x.clap, y.clap, k);
      z.gaze = lerpM(x.gaze, y.gaze, k);
      z.a = lerpM(x.a, y.a, k);
      z.b = lerpM(x.b, y.b, k);
      z.pet = lerpM(x.pet, y.pet, k);
      z.petYaw = lerpAng(x.petYaw, y.petYaw, k);
      z.petPh = lerpM(x.petPh, y.petPh, k);
    }
  }
  for (int i = 0; i < FAR_N; i++) {
    const FarS &x = a.far[i], &y = b.far[i];
    o.far[i] = y;
    if (x.link == y.link && x.id == y.id && fabsf(x.s - y.s) < 2) o.far[i].s = lerpM(x.s, y.s, t);
  }
  for (int i = 0; i < BIRD_N; i++) {
    const BirdS &x = a.bird[i], &y = b.bird[i];
    float k = len(x.p - y.p) > 3 ? 1 : t;
    o.bird[i] = {lerpM(x.p, y.p, k), lerpAng(x.yaw, y.yaw, k), lerpM(x.flap, y.flap, k), lerpM(x.fly, y.fly, k), lerpM(x.peck, y.peck, k)};
  }
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &x = a.veh_[i], &y = b.veh_[i];
    VehS &z = o.veh_[i];
    z = t < .5f && x.kind >= 0 ? x : y;
    if (x.kind < 0 || y.kind < 0 || x.gen != y.gen || len(x.p - y.p) > 4) continue;
    z.p = lerpM(x.p, y.p, t);
    z.q = qlerp(x.q, y.q, t);
    z.steer = lerpM(x.steer, y.steer, t);
    z.spinF = lerpM(x.spinF, y.spinF, t);
    z.spinR = lerpM(x.spinR, y.spinR, t);
    for (int k = 0; k < 4; k++) z.susp[k] = lerpM(x.susp[k], y.susp[k], t);
    z.lean = lerpM(x.lean, y.lean, t);
    for (int k = 0; k < 10; k++) z.ex[k] = lerpM(x.ex[k], y.ex[k], t);
    z.rpm = lerpM(x.rpm, y.rpm, t);
    z.burn = lerpM(x.burn, y.burn, t);
  }
  for (int i = 0; i < DEB_N; i++) {
    const DebS &x = a.deb[i], &y = b.deb[i];
    o.deb[i] = y;
    if (x.mesh == y.mesh && len(x.p - y.p) < 3) {
      o.deb[i].p = lerpM(x.p, y.p, t);
      o.deb[i].q = qlerp(x.q, y.q, t);
    }
  }
  {
    const LawS &x = a.law, &y = b.law;
    o.law = y;
    auto blendMachine = [&](MachineS &out,const MachineS &a,const MachineS &b) {
      if(!a.on || !b.on || len2(a.p-b.p)>25) return;
      out.p=lerpM(a.p,b.p,t);
      out.dir=norm(lerpM(a.dir,b.dir,t)+vec3{.00001f,0,0});
      out.aim=lerpM(a.aim,b.aim,t);
      out.phase=lerpM(a.phase,b.phase,t);
      out.angle=lerpM(a.angle,b.angle,t);
      out.stride=lerpM(a.stride,b.stride,t);
      out.spin=lerpM(a.spin,b.spin,t);
      out.door=lerpM(a.door,b.door,t);
      out.flash=lerpM(a.flash,b.flash,t);
    };
    for(int i=0;i<5;++i) blendMachine(o.law.warden[i],x.warden[i],y.warden[i]);
    for(int i=0;i<2;++i) blendMachine(o.law.watcher[i],x.watcher[i],y.watcher[i]);
    blendMachine(o.law.ship,x.ship,y.ship);
    for(int i=0;i<12;++i){
      const NpcS &s0=x.team[i],&s1=y.team[i];
      if(s0.id<0 || s0.id!=s1.id || len2(s0.p-s1.p)>4)continue;
      NpcS &out=o.law.team[i];
      out.p=lerpM(s0.p,s1.p,t);out.phase=lerpM(s0.phase,s1.phase,t);
      out.yaw=lerpAng(s0.yaw,s1.yaw,t);out.speed=lerpM(s0.speed,s1.speed,t);
      if(s0.pose==s1.pose){out.a=lerpM(s0.a,s1.a,t);out.b=lerpM(s0.b,s1.b,t);}
      o.law.charge[i]=lerpM(x.charge[i],y.charge[i],t);
    }
    if (x.heli && y.heli && len(x.p - y.p) < 4) {
      o.law.p = lerpM(x.p, y.p, t);
      o.law.beam = lerpM(x.beam, y.beam, t);
      o.law.q = qlerp(x.q, y.q, t);
      o.law.rotor = lerpM(x.rotor, y.rotor, t);
    }
  }
  for (int i = 0; i < RAG_ALL; i++) {
    const RagS &x = a.rag[i], &y = b.rag[i];
    o.rag[i] = y;
    if (x.npc == y.npc && y.npc >= 0 && len(x.k.j[0] - y.k.j[0]) < 3)
      for (int j = 0; j < J_N; j++) o.rag[i].k.j[j] = lerpM(x.k.j[j], y.k.j[j], t);
  }
}

// The player, as every other system sees them. p, v and yaw are right in every mode.
enum Weapon { WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_RPG, WP_SAW, WP_SHOTGUN, WP_RAIL, WP_N };  // from the pistol on they are nothing to argue with
static bool isGun(int w) { return (w >= WP_PISTOL && w <= WP_RPG) || w == WP_SHOTGUN || w == WP_RAIL; }
struct Hero {
  PMode mode = PM_BOARD;
  vec3 p=hDoorstep, v;
  float yaw = 0;
  int veh = -1;
  float hp = 1, armor = 0, stamina = 1;
  long cash = 40;
  float heat = 0;
  int weapon = WP_FISTS, ammo[WP_N] = {};
  bool has[WP_N] = {true};
  bool dead = false, busted = false;
  float deadT = 0, aim = 0;
  vec3 look{1, 0, 0};  // heat: 0..5 stars; look: where the camera points
  int stars() const { return (int)ceilf(heat - .01f); }
  bool riding() const { return mode == PM_CAR || mode == PM_BIKE; }
  void hurt(float a) {
    if (dead) return;
    if(Chrome::rig.active(Chrome::WEAVE) && a>0 && a<1.5f){
      if(a>=.06f&&!Chrome::rig.shield)Chrome::rig.pendingShield=true;
      a*=.76f;
    }
    float s = std::min(armor, a * .7f);
    armor -= s;
    hp -= a - s;
    if (hp <= 0) {
      hp = 0;
      dead = true;
      deadT = 0;
      gEvents.push(EV_WASTED, p);
    }
  }
};
static Hero hero;
