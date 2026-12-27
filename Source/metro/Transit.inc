
// ---- below the streets: what its parts agree on --------------------------------
// The subway is a place of its own. While it is on, the city is neither simulated nor drawn. x runs along the platform (trains go towards +x), y is up with the
// platform at 0, z runs across. It is lit only by its own lamps: R.indoor is on.
// LAST CALL. Only the two story gates and the two Kestrel stages own a transfer.
// 0 idle, 1 waiting, 2 in transit, 3 back on foot, -1 failed / aborted.
namespace LCLine {
static int mission=0,ride=0,flight=0,wave=0,beacons=0;
static bool tape=false,cache=false,arrived=false;
static float clockLeft=-1,flash=0;
static float boarding=0;
static int truck=-1;
static uint32_t truckGen=0;
static vec3 ramp();
static void hauler(int index);
static bool delivered();
static const char *failure=nullptr;
static vec3 recorder,jetPoint(),gatePoint(int id);
static void reset();
static void abort();
static int from(int id){return id==13?9:11;}
static int to(int id){return id==13?15:2;}
static bool service(int station){
  return ride==1 && (mission==13 || mission==21) && station==from(mission);
}
static bool lab(){return ride==2 && mission==13 && arrived;}
static const char* destination(){return mission==13?"DROWNED QUARTER":"BLACKWATER";}
static const char* sign(){return mission==13?"[E] LAST CALL / SERVICE TO DROWNED QUARTER":"[E] LAST CALL / SERVICE TO BLACKWATER";}
static void dashboard();
static void drawLab(MB b);
static void capture();
static void drawAir(MB b,const Snap &s,const View &v);
static void instruments(const Snap &s,const View &v);
static int quota(){return mission==20?4:2;}
static bool flying(){return flight==2;}
static bool permittedJet(int i){
  return flight==1 && (mission==20 || mission==21) && jetBerth(i).kind==0;
}
} // LCLine

namespace under {
static phys::Space space;  // cleared for every station
// The shape of every station. The platform runs from its back wall (z = -5.2) to the edge; behind the edge come the near track, a row of columns, the far track and
// the far wall. Tunnels go on past both ends. A train on the near track stops with its middle at x = 0 and its floor level with the platform.
static const float PLAT_X = 48, BACK_Z = -5.2f, EDGE_Z = 3.4f, TRACK_Z = 5.0f, MID_Z = 7.0f, FAR_TRACK_Z = 9.0f, FAR_Z = 10.7f, BED_Y = -1.1f, CEIL_Y = 4.3f, TUNNEL_X = 95;
static const float CAR_L = 15.6f, CAR_W = 2.9f, CAR_H = 3.0f, CAR_GAP = .5f;  // five cars; CAR_H from the floor to the roof outside
static const int CARS = 5;
static const float RAIL3_Z = 6.35f, RAIL3_FAR_Z = 7.65f, RAIL3_Y = -.86f;  // the live rail beside each track and the height of its top. Whoever touches it below that height gets it
enum Phase { OFF, DOWN, READY, FIGHT, CLEAR, BOARD, RIDE, DEAD, UP };
// DOWN: walking down from the street (a second or two of black). READY: a short count before a wave. CLEAR: nobody left, the train is called, shop and exit are open.
// BOARD: he stands in the car and the doors close. RIDE: between stations. DEAD: the pay slip. UP: going back to the street.
enum Arm { AR_BAT, AR_PISTOL, AR_SMG, AR_SHOTGUN, AR_SAW, AR_RPG, AR_RAIL, AR_N };  // RAIL: the last thing to unlock, a gun built from the third rail that throws lightning
enum Kind { Z_SHAMBLER, Z_RUNNER, Z_BRUTE, Z_SPITTER, Z_CRAWLER, Z_BURSTER, Z_ARMOR, Z_BOSS, Z_N };
enum Part { ZP_HEAD, ZP_CHEST, ZP_BELLY, ZP_ARML, ZP_ARMR, ZP_LEGL, ZP_LEGR, ZP_N };
enum User { U_NONE, U_STATION, U_TRAIN, U_PROP, U_SHARD, U_ZED, U_GIB, U_ME, U_CASING };  // phys::Spec::user of whoever made the body; sub is the owner's own index

struct Stats {  // what the upgrades change; 1 is a new cleaner
  float damage = 1, rate = 1, mag = 1, reload = 1, recoil = 1, hp = 100, armor = 0, regen = 0, speed = 1, fuel = 1, saw = 1, rocketR = 1, pay = 1, crit = .05f;
  int rockets = 3, revive = 0;
};
// Only the firearm and bat paths can address this state.
static gunplay::Response gunMotion;
static int responseKind(int arm) {
  constexpr int kind[AR_N]={WP_BAT,WP_PISTOL,WP_SMG,WP_SHOTGUN,WP_SAW,WP_RPG,WP_RAIL};
  return kind[arm];
}
struct Me {
  vec3 p, v;                 // the feet
  float yaw = 0, pitch = 0;  // pitch > 0 looks down, as in ModeCam
  float hp = 100, armor = 0, hurtT = 9, hurtYaw = 0, shake = 0, eyeH = 1.66f, stepPh = 0, landed = 0, fov = 1.22f;
  float kickP = 0, kickY = 0, kickR = 0;  // what recoil adds to the view, radians
  bool ground = true, crouch = false, sprint = false, frozen = false;  // frozen: a screen is open or a scene plays
  uint32_t body = 0;                                                   // phys walker
  float stamina = 1;                                                   // 0..1, for sprinting
  float grab = 0;  // 0 free, up to 1: how tightly one of them holds him. Shaking the mouse, firing and hitting loosen it
  vec3 eye() const { return p + vec3{0, eyeH, 0}; }
  vec3 look() const {
    const float y = yaw + kickY, q = pitch - kickP;
    return norm(yawDir(y) * cosf(q) + vec3{0, -sinf(q), 0});
  }
};
struct Run {  // one descent
  Phase phase = OFF;
  float t = 0;  // seconds in this phase
  int station = 0, wave = 0, stop = 0;  // station: index into the list of stations. wave counts from 1, stop: how many trains he has taken
  int kills = 0, heads = 0, combo = 0, best = 0;
  float comboT = 0;
  long pay = 0, bill = 0;  // earned and not yet banked; what he has broken
  uint32_t seed = 1;
  int left = 0, total = 0;  // of this wave: who still stands or is still to come, and how many it was at the start
  float slow = 1;           // speed of the world below 1 while a wave's last one falls. Everybody's dt has it in already
  long lost = 0;            // what dying or running has cost him
  bool on() const { return phase != OFF; }
};
struct Career {  // what outlives a descent; saved with the game
  int level[24] = {};  // of each upgrade
  unsigned arms = 1u << AR_BAT | 1u << AR_PISTOL;
  int shifts = 0, best = 0, deaths = 0;  // best: the furthest wave
  long kills = 0, earned = 0;
  float stars = 4.2f;  // what Marcy thinks of him
  long slain[Z_N] = {};  // kills of each kind, for the field guide
  unsigned told = 0;     // which hints he has had, a bit each
};
struct Job {  // what HEADHUNT has for him, up in the city
  enum State { NONE, OFFERED, TAKEN } state = NONE;
  int station = 0, note = 0;  // note: which text goes with it
  long pay = 0;               // paid on top once the first wave is cleared
  float left = 0;             // seconds until the offer lapses
  int danger = 2;             // 1..5, what the card promised: a higher one starts with more of them
};
struct ZHit {
  int z = -1;  // index, -1 nobody
  Part part = ZP_CHEST;
  float t = 1e9f;
  vec3 p, n;
};
static Stats st;
static Me me;
static Run run;
static Run lastRun;  // the descent that ended last, as it stood on the stairs; its phase is OFF once Marcy has read it
static Career career;
static Job job;
static Rng rnd{2002};
static float bodyMix = 1;  // while drawing: the mix for space.get(), the same that every draw() is handed

// the app on his phone. In gridlock.cpp next to the other apps
void jobTick(float dt);  // every tick up in the city: after dark offers come in
bool jobTake();
void jobDrop();

// flow: phases, moving about, waves, money, saving. 30_flow.inc
void begin(int station, int seed = 0);        // go down
void tick(const Input &in, float dt);         // instead of the city's tick, 120 Hz. in.mx, my are 0 here, see look()
void look(float turn, float tilt);            // once a picture: how far the mouse turns his head, in radians
View view(float dt, float mix);               // the picture he sees; mix between the last two ticks
void draw(const View &v, float mix, Mesh &m);  // fills R.statics, R.insts, R.lights and the moving mesh
void hurtMe(float dmg, vec3 from, int kind);  // called by zombies, blasts and trains
void scored(int kind, int arm, Part part, vec3 p, bool gibbed);  // called once for each kill. arm -1: a train, the third rail, fire or one of their own did it
void broke(long dollars, vec3 p);             // called for damage to the station or the train
int stationCount();
vec3 entrance(int station, vec3 from, float &yaw);  // the stairs of that station nearest to from, in the city: the point in front of them and the way they go down
int entranceNear(vec3 p, float r);                  // the station whose stairs he stands at, or -1
void cityTick(const Input &in, float dt);           // up in the city: the prompt at the stairs, the marker of a job he has taken
const char *stationName(int i);
bool goingDown();                            // he has pushed the gate open and is on the stairs: the phone stays in his pocket
int firstWave(int danger);                   // the wave a descent begins with: from his record and, with a job, from its danger. 0: no job
int waveHeads(int wave);                     // about how many come in that wave
bool gatesOpen();                            // dark enough for the gates to be open and for offers to come in
void cityDraw(MB &b, const View &v);         // up in the city: the green light over the stairs at night
struct Mark {                                // what the counters should point at: the last few of a wave, the train's door, the stairs, his way back up from the tracks
  vec3 p;
  const char *text;
  unsigned col;
};
int marks(Mark *out, int most);
struct SlipLine {  // the pay slip, complete when run.phase becomes DEAD or UP
  const char *text;
  long sum;
};
static SlipLine slip[16];
static int slipN = 0;
static const char *slipNote = "";  // one of HEADHUNT's last words, at the foot of it

// station: walls, tiles, columns, lamps, things that stand about. 31_station.inc
void stationOpen(int i, uint32_t seed);  // builds meshes and bodies, needs the GL context
void stationTick(float dt);
void stationDraw(MB &b, const View &v, float mix);
void stationShot(const phys::Hit &h, vec3 d, int arm, float power);  // a bullet (power 1 is a pistol) hit something of user U_STATION or U_PROP or U_SHARD
void stationBlast(vec3 p, float r, float power);                     // power 1 is a rocket
bool stationSaw(const phys::Hit &h, vec3 d, float dt);               // the chain bites; false when it only skates over
vec3 stationStart(float &yaw);                                       // where he comes down the stairs
vec3 stationExit();                                                  // the stairs up; he leaves within 1.6 m of it
vec3 spawnAt(int kind, vec3 away, float &yaw);                       // a place out of his sight for one of them to come from
vec3 flow(vec3 from, vec3 to, float r);                              // unit direction to walk, round whatever stands in the way
float floorAt(vec3 p);                                               // height of the ground under p
bool walkable(vec3 p, float r);
int stationWeak(vec3 &out);           // a whole piece of the back wall that he can see from where he stands, best in front of him, and the floor before it. -1: none left
float stationHole(vec3 p);            // x of the middle of the nearest hole that has been broken through the back wall
void stationKnock(int i, float k);    // something large is behind it: cracks and dust; with k = 1 it comes through

// train. 32_train.inc
enum TrainState { TR_NONE, TR_COMING, TR_OPEN, TR_CLOSING, TR_GOING };
void trainOpen(uint32_t seed);  // after stationOpen: a clean slate. The dead train on the other track is made here too
void trainCall();               // comes in, brakes, opens its doors
void trainClose();              // doors shut, then it pulls out. While run.phase is RIDE the tunnel goes by outside and the player walks about in the car
void trainTick(float dt);
void trainDraw(MB &b, const View &v, float mix);
void trainShot(const phys::Hit &h, vec3 d, int arm, float power);
void trainBlast(vec3 p, float r, float power);
bool trainSaw(const phys::Hit &h, vec3 d, float dt);
TrainState trainState();
bool aboard(vec3 p);   // inside a car, clear of the doors
vec3 trainDoor();      // the open door nearest to him, for the marker
vec3 trainWayOut(vec3 from);  // the door on the platform side nearest to somebody who stands in a car
void trainKeep();      // the next station is being built: the car he rides in stays, with him in it
// A ride, step by step, for flow. trainClose() with him aboard: doors shut, the train really moves through the station and out of it. Go on drawing the station until
// trainTunnel() is true; from then on the car stands still round x = 0 and the tunnel runs by. Now build the next station (space cleared or not) and call trainKeep(),
// which makes the bodies of the train again. Then trainCall() whenever the ride has lasted long enough: trainTunnel() turns false, the station must be drawn again, the
// train rolls in with him, stops and opens (TR_OPEN). If nobody calls it, the train comes in by itself 30 s after trainKeep().
bool trainHold();      // the doors have begun to close: open them again, somebody has changed his mind. false when it is too late
bool trainTunnel();    // between two stations: nothing of a station is to be seen
vec3 trainLeap();      // how far the train and all in it, me.p too, were moved at once during the last trainTick(), mostly 0. Add it to places kept from the tick before
float trainSpeed();    // m/s, past the tunnel walls
void trainAct();       // he pressed ACT with nothing better to do: perhaps the handle of the emergency brake hangs by him
vec3 trainNoise();     // where most of its noise comes from
int deadDoors();       // the dead train on the far track: doors jammed half open, a place for them to come from
vec3 deadDoor(int i);  // stands on the sill of door i; the track bed is to the -z of it

// the dead. 40_zed_body.inc draws and moves the bodies, 41_zed_mind.inc runs them
static const int ZMAX = 48;
struct Zed {
  bool on = false, dead = false, awake = true;
  int kind = Z_SHAMBLER;
  uint32_t seed = 1, id = 0;  // id: a new number for each one
  vec3 p, v, knock;
  float yaw = 0, hp = 100, maxHp = 100, scale = 1, speed = 1;
  enum Act { RISE, IDLE, WALK, RUN_, CRAWL, CLIMB, SWIPE, BITE, SPIT, SLAM, YELL, FLINCH, STAGGER, FALL, LIMP, GETUP } act = WALK;
  float actT = 0, actD = 1, phase = 0, flinch = 0, look = 0, burn = 0, fuse = -1;  // actT: seconds into act, actD how long it takes
  vec3 flinchD;
  uint8_t gone = 0;  // bit per Part that has come off
  float cut[ZP_N] = {};  // damage each part has taken, 1 is off
  Skel sk, was;  // this tick's body and the last one's
  uint32_t body = 0;  // phys walker while he is up
  int rag = -1;       // index of his ragdoll once he is limp
  float deadT = 0;
  uint8_t plate = 0;  // bit per Part still under steel (hard hat, vest, shin guards); shot off piece by piece
  uint8_t side = 0;   // the arm that strikes: 0 left, 1 right, 2 both
  uint8_t stage = 0;  // the conductor's phases 0, 1, 2; for others 1 is furious
  float swell = 0;    // a burster fills up, 0..1, and then goes off
};
// How the minds use Act: in RISE, CLIMB, FALL and GETUP p already moves along, so the body only poses round it. CLIMB starts with the feet on the track bed under the edge
// and ends with them on the platform. FALL holds its last picture until GETUP. LIMP: a ragdoll has him. SWIPE, BITE, SPIT, SLAM: the blow lands at half of actD.
static Zed zed[ZMAX];
void stop();                                           // body: the game is about to quit, the helpers in the background put their tools down
void zedLook(Zed &z);                                  // body: picks face and clothes for kind and seed
void zedPose(Zed &z, float dt);                        // body: fills z.sk from act, phase and speed
void zedDraw(MB &b, const View &v, float mix);         // body: everybody, limp ones and loose limbs too
void zedGib(Zed &z, Part part, vec3 dir, float power);  // body: that part comes off now; pieces fly
void zedBurst(Zed &z, vec3 dir, float power);          // body: nothing is left of him but pieces
void hordeOpen();                                      // mind: nobody
int hordeSpawn(int kind, float hp, float speed);       // mind: hp and speed multiply. Returns the slot or -1
void hordeKeep();                                      // mind: nobody but those who ride along with him; the space has been emptied
void hordeShift(int i, vec3 d);                        // mind: the train and all in it are somewhere else at once, he too
int hordeGuest(int kind, vec3 from, vec3 to);           // mind: one who climbs in from one place to the other, through a window say
void hordeTick(float dt);
int hordeAlive();
bool hordeRay(vec3 o, vec3 d, float far_, ZHit &h);
void hordeHurt(const ZHit &h, float dmg, vec3 push, int arm);
void hordeBlast(vec3 p, float r, float dmg, float push, int arm);
int hordeSaw(vec3 o, vec3 d, float reach, float dmg);  // the chain along d: hurts and cuts whoever is in it, returns how many
int hordeArc(vec3 o, vec3 d, float reach, float dmg, vec3 *chain, int most);  // lightning that jumps on; the points it passes through
void ragOpen(Zed &z, vec3 push, vec3 at);              // mind: he goes limp (space bodies and joints)
void zedWound(Zed &z, vec3 p, vec3 d, float dmg, int arm);  // body: called for each hit that lands on him, at p going in direction d; leaves a mark that stays
void zedTick(float dt);  // body: called once a tick from hordeTick: pieces, and bodies that have come to rest. A dead Zed in LIMP turns off (on = false) by itself when he lies still

// guns. 50_guns.inc
struct Held {
  int arm = AR_PISTOL, mag = 12, spare = 0, want = -1;
  float t = 0, reloadT = -1, swapT = 0, heat = 0, aim = 0, fuel = 1;
  float rev = 0, bite = 0, charge = 0;  // the saw's throttle and how hard it cuts, the rail gun's charge, all 0..1
  bool running = false;                 // the saw's engine
  bool hums = false;                    // the rail gun is winding up and can be heard
};
static Held held;
void gunsOpen();                  // a new descent
void gunsGive(int arm);           // now he has it
bool gunsHas(int arm);
void gunsRefill(float share);     // ammunition bought or picked up, 0..1 of a full load
void gunsTick(const Input &in, float dt);
void gunsDraw(MB &b, const View &v, float mix);
const char *gunName(int arm);
int gunMag(int arm);   // rounds a magazine holds, with upgrades; for the saw, percent of the tank
int gunSpare(int arm);
static bool flashOn = true;  // his torch. While it is on it is the first of R.lights
float gunZoom();             // what is left of the angle of view when he aims, for the gun in his hands
float gunSpread();           // how far shots stray, radians, for the cross hairs
void gunsPaint();            // lettering for the atlas, at start-up

// marks and particles. 55_fx.inc
void fxOpen();
void fxTick(float dt);
void fxDraw(MB &b, const View &v, float mix);
void fxBlood(vec3 p, vec3 d, float k);                 // k 1: a pistol wound, 4: an arm comes off
void fxTile(vec3 p, vec3 n, vec3 col, float k);        // chips and dust off tile, stone or concrete
void fxSparks(vec3 p, vec3 n, float k);
void fxGlass(vec3 p, vec3 n, float k);
void fxMuzzle(vec3 p, vec3 d, int arm);
void fxTracer(vec3 a, vec3 b, int arm);
void fxMuzzleNow(vec3 p);  // while drawing: the muzzle has kicked up since the shot, and the flash goes with it
void fxCasing(vec3 p, vec3 v, int arm);
void fxBlast(vec3 p, float r);
void fxArc(const vec3 *p, int n);
void fxAcid(vec3 p, vec3 d, float k);
void fxSteam(vec3 p, vec3 d, float k);
enum Decal { DC_HOLE, DC_CRACK, DC_BLOOD, DC_POOL, DC_SCORCH, DC_ACID };
void fxDecal(int what, vec3 p, vec3 n, float size, vec3 col = {1, 1, 1});
// size of a decal: its radius in metres; .05 for the hole of a pistol, .3 .. .8 for blood, 1.5 for a rocket. It finds its own surface within 12 cm and rides along on trains and props.
void fxTrail(vec3 p, vec3 v);              // behind a rocket that flies with v, every tick: fire, smoke, light
void fxFire(vec3 p, float size);           // something burns there, every tick: flames about size metres high, embers, smoke, light
void fxWater(vec3 p, vec3 d, float k);     // a leaking pipe, every tick. k 0: it only drips
void fxSpurt(int z, int joint, float k);   // zed[z] bleeds in pulses from that joint of his skeleton for a while
void fxDust(vec3 p, vec3 v, vec3 col, float size, float life);  // one cloud, for anything that falls over
void fxWipe(vec3 p, float r);              // the surface there has gone: so do its marks
float fxLens();                            // 0..1: how much blood he has in his face

// the shop, the counters, the pay slip. 60_hud.inc
struct Upgrade {
  const char *key, *name, *blurb;
  int level, most;
  long price;
  long list = 0;  // what the label says, also while price is -1
};
// The list: guns (key "arm_2".."arm_6", the number is the Arm; most 1; only the next one in line has a price, the others and what is complete -1), then the
// upgrades (key is the effect as in copy.json), then "refill" (most 0). upgradeBuy() makes the noise and does everything else.
int upgradeCount();
Upgrade upgradeAt(int i);
bool upgradeBuy(int i);  // flow: takes the money, false when there is not enough
long bank();             // flow: what he has put away
long takeaway();         // flow: what of it is his if he stops this minute: leaving a wave costs a fifth, whichever way he leaves
const char *const *waveSay(int w);  // flow: name and small print of a wave
void hudTick(const Input &in, float dt);
void hudDraw(const View &v, GLuint fb, int pw, int ph);
void say(const char *title, const char *sub, float secs = 3);  // a line across the middle
void callout(const char *text, vec3 at, unsigned col);         // a number or a word that floats up from a place
bool shopOpen();
// How the glass and the flow fit together. The shop opens and shuts by itself on E or TAB while run.phase is CLEAR or RIDE (E is left alone within 2.6 m of the stairs, where it
// means leaving) and sets me.frozen meanwhile. Keys of the list may read "arm_N" for a gun and "refill" for ammunition too. In DEAD and UP the pay slip is printed; the flow goes on
// once slipDone(). The combo, the count and hit marks need no calls, they follow run and zed. Titles that start with WAVE get the big sign with the number in its bullet.
bool slipDone();                                          // the slip has been read and put away
bool hudMouse(float mx, float my);                        // an open screen takes the mouse for a pointer of its own, in units of the canvas; false: none is open
void caption(int who, const char *text, float secs = 5);  // a subtitle. who: 0 the loudspeaker, 1 Marcy, 2 Dex himself
bool captionOn();                                         // somebody is being quoted: wait before you say the next thing
void walkOff();                                           // from the pause menu: up the stairs, whatever that costs
const char *walkOffNote();                                // what it costs him right now
void breakCard(float x, float y, float w);                // how the shift goes, beside the pause menu
void hudOpen();                                           // a new descent: nothing on the glass. Called by the glass itself when a run begins

// sound. 65_noise.inc
void noiseOpen();
void noiseTick(float dt);
void noiseScene(Scene &s);  // called instead of the city's ears
enum MarcySays { MARCY_TRAIN, MARCY_TRAIN_AGAIN, MARCY_LAST, MARCY_TILE, MARCY_REGARDS, MARCY_LOAD, MARCY_WAITS, MARCY_WAITS_AGAIN };
void noiseMarcy(int line);  // one of the lines she has a voice for, over his radio. The caption is somebody else's business
static void requestNotice();
const char *paText();       // what the loudspeaker is saying just now, for a subtitle, or nullptr
// Who makes which sound. Call snd.play(SX_, vol, pan, pitch) for what he does himself, noiseAt(SX_, place, vol, pitch) or snd.at for what happens somewhere; distance,
// walls, echo and variants are added here. Yours: shots, reloads, dry fire, bat and saw blows, hits on flesh, tile, metal and glass, heads and limbs that burst, things that
// break, blasts (SX_ROCKETBANG also shakes tiles loose and muffles his hearing), buying. Made in 65_noise.inc by watching zed[], me, run, the train and space.knocks(),
// so do not call them: voices, steps and swings of the dead (from Zed::act, phase, swell, stage), his gasps, cases and pieces that hit the floor
// (U_CASING with Arm in sub, U_GIB, U_SHARD, U_PROP), the rumble, wind, rails and brakes of the train, loudspeaker, stings at each phase, heart, music. The running saw: Scene::saw, see noiseSaw.
void noiseSaw(float throttle, float load);  // guns: every tick while he holds the saw and it runs; load 0..1: how hard it cuts

// Work that nobody should have to wait for at the first descent.
void gunsWarm();               // 50_guns: starts helpers, no GL
void gunsReady();              // and this makes all of them, which takes the GL context and a moment: before the game begins
void trainReady();             // 32_train: the same for the cars
void stationAhead();           // 31_station: once a picture while nothing of the next station can be seen yet: makes a part of what will be
void fxWarm(const View *v);    // 55_fx: the shaders of marks, sprites and dust; with a view the next pictures draw one of each. nullptr: that will do
}  // namespace under
