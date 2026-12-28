#pragma once
#include "vehicles/Specs.hpp"
#include "underline/Tune.hpp"
namespace HAL {
inline const int LX = 7, LY = 3, LZ = 4, LN = LX * LY * LZ;  // soft-body lattice: nodes along the length, height and width of a vehicle
// ---- the soft body: LX x LY x LZ nodes spread over the body box; d is how far each has moved, in the body frame ----
struct Dent {
  vec3 d[LN];
};  // stored in a ring so that replays show the exact shape at any moment
struct DentPool {
  static const int N = 6000;
  std::vector<Dent> d;
  int at = 0;
  long puts = 0;
  void init() { d.resize(N); }
  int put(const vec3 *s) {
    int i = at;
    at = (at + 1) % N;
    puts++;
    memcpy(d[i].d, s, sizeof(Dent));
    return i;
  }
};
inline float driverSide(int k) { return VEH[k].seat.z > 0 ? 1.f : -1.f; }  // the EK9 was only ever sold with the wheel on the right
inline DentPool gDents;
inline vec3 latticeRest(const VehSpec &s, int i, int j, int k) {
  return {lerpM(-s.half.x, s.half.x, (float)i / (LX - 1)), s.cy + lerpM(-s.half.y, s.half.y, (float)j / (LY - 1)),
          lerpM(-s.half.z, s.half.z, (float)k / (LZ - 1))};
}
inline vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p) {  // displacement at a point of the undeformed body; the vertex shader does the same
  float x = clampf((p.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f), y = clampf(((p.y - s.cy) / s.half.y * .5f + .5f) * (LY - 1), 0, LY - 1.001f),
        z = clampf((p.z / s.half.z * .5f + .5f) * (LZ - 1), 0, LZ - 1.001f);
  int i = (int)x, j = (int)y, k = (int)z;
  x -= i;
  y -= j;
  z -= k;
  vec3 o{0, 0, 0};
  for (int c = 0; c < 8; c++) {
    int a = c & 1, b = c >> 1 & 1, e = c >> 2;
    o += d[((i + a) * LY + j + b) * LZ + k + e] * ((a ? x : 1 - x) * (b ? y : 1 - y) * (e ? z : 1 - z));
  }
  return o;
}

// Where a wheel sits. susp is 0 with the wheel hanging, SUSP_REST standing still and 1 at the bump stop; d is the lattice (or null). Physics and drawing both
// use this, so a bent axle looks and steers alike.
inline const float SUSP_REST = .42f;
inline float suspTravel(int kind) {
  static const float t[VK_N] = {.25f, .23f, .20f, .13f, .20f, .29f, .27f, .20f, .27f, .29f, .30f, .16f, .14f, .13f, .17f, .11f, .225f, .205f, .13f, .13f, .11f, .06f,
    .175f,.158f,.226f,.169f,.288f,.312f,.345f,.208f,.304f,.336f,.311f,
    .132f,.145f,.128f,.178f,.118f,.116f,.218f,.132f,.119f,.100f,.067f};
  return t[kind];
}
// Tyres and half track of one axle: some of the Hondas stand on wider, taller wheels at the back.
struct Axle {
  float R, W, track;
};
inline Axle axleOf(int kind, bool rear) {
  const VehSpec &s = VEH[kind];
  if (kind == VK_S2000) return rear ? Axle{.3157f, .225f, .755f} : Axle{.3160f, .205f, .735f};    // 225/50 and 205/55 R16
  if (kind == VK_NSX) return rear ? Axle{.3157f, .225f, .765f} : Axle{.2930f, .205f, .755f};      // 225/50 R16 and 205/50 R15
  if (kind == VK_PRELUDE) return rear ? Axle{.3057f, .205f, .7575f} : Axle{.3057f, .205f, .7625f};  // 205/50 R16
  return {s.wheelR, s.wheelW, s.track};
}
inline vec3 wheelHub(int kind, int w, float susp, const vec3 *d) {
  const VehSpec &s = VEH[kind];
  const Axle x = axleOf(kind, w > 1);
  vec3 h{w < 2 ? s.axF : s.axR, x.R, w & 1 ? x.track : -x.track};
  if (d) {
    vec3 b = latticeAt(s, d, h);
    h += vec3{b.x * .8f, b.y * .3f, b.z * .8f};
  }
  h.y += (susp - SUSP_REST) * suspTravel(kind);
  return h;
}
inline void wheelBend(int kind, int w, const vec3 *d, float &toe,
                      float &camber) {  // toe turns the wheel about its upright (positive to the right), camber leans its top towards +z
  const VehSpec &s = VEH[kind];
  const Axle a_ = axleOf(kind, w > 1);
  vec3 h{w < 2 ? s.axF : s.axR, a_.R, w & 1 ? a_.track : -a_.track};
  auto z = [&](float x, float y) { return latticeAt(s, d, {h.x + x, h.y + y, h.z}).z; };
  toe = clampf((z(.5f, 0) - z(-.5f, 0)) * .9f, -.32f, .32f);
  camber = clampf((z(0, .5f) - z(0, 0)) * 1.1f, -.42f, .42f);
}

enum VehPart {
  VP_BUMP_F,
  VP_BUMP_R,
  VP_HOOD,
  VP_TRUNK,
  VP_DOOR_FL,
  VP_DOOR_FR,
  VP_DOOR_RL,
  VP_DOOR_RR,
  VP_GLASS_F,
  VP_GLASS_R,
  VP_GLASS_L,
  VP_GLASS_RT,
  VP_WHEEL_FL,
  VP_WHEEL_FR,
  VP_WHEEL_RL,
  VP_WHEEL_RR,
  VP_LAMP_L,
  VP_LAMP_R,
  VP_N
};                                            // *_FL: front, left (-z)
enum VehMode { VM_PARKED, VM_RAIL, VM_SIM };  // asleep at the kerb; placed by the traffic system along a lane; full physics
enum VehLight { VL_HEAD = 1, VL_BRAKE = 2, VL_LEFT = 4, VL_RIGHT = 8, VL_REVERSE = 16, VL_SIREN = 32, VL_HORN = 64, VL_FIRE = 128, VL_TAXI = 256 };
struct VehCtl {
  float thr = 0, brk = 0, steer = 0, lean = 0;
  bool hand = false, horn = false, jump = false;
};  // thr -1..1 (negative reverses), steer -1..1 (positive turns right), lean -1..1 forward/back on two wheels
enum DriverKind { DR_NONE = -1, DR_PLAYER = 0, DR_CIVIL = 1, DR_COP = 2, DR_RACER = 3, DR_GANG = 4 };
struct Vehicle {  // PARKED and RAIL cars turn into SIM ones when something hits them, and a driverless SIM car that has come to rest goes back to PARKED
  bool on = false;
  int kind = 0, id = 0;
  VehMode mode = VM_PARKED;
  uint32_t gen = 0;
  vec3 p, v, w;
  quat q;
  VehCtl in;
  vec3 col{.5f, .52f, .54f};  // p: the point on the road under the middle of the body box; q turns body axes (+x nose, +y up, +z right) into the world; v, w:
                            // velocity and spin of the centre of mass, world frame
  float steer = 0, rpm = 900, thr = 0, spin[4] = {}, susp[4] = {SUSP_REST, SUSP_REST, SUSP_REST, SUSP_REST}, slip[4] = {};
  bool contact[4] = {};
  int gear = 1;
  float lean = 0;  // spin: wheel angle in radians; susp: 0 hanging .. 1 bottomed out
  float health = 1, fuel = 1, burn = 0, hitT = 9;
  uint32_t broken = 0, loose = 0;
  int lights = 0;
  bool engine = false, siren = false, wrecked = false, locked = false, stolen = false, mission = false;  // broken: bit per VehPart gone; loose: hanging on
  bool smoldering = false;  // A wreck left over from the title scene has no fire in the new game.
  vec3 d[LN], dv[LN], set[LN];
  bool soft = false;
  int dent = -1;
  long dentAt = 0;
  int driver = -1, crew = 0;  // crew: gang escorts riding in the back of the player's car, 0..2
  int lane = -1;
  float laneS = 0, door = 0;
  float wipe = 0;  // 0..1 out, -1..0 back. The snapshot carries the position in ex[0] (otherwise used by bikes).
  float blood = 0;  // 0..1: how much blood the bodywork has picked up from people it hit
  vec3 bloodAt = {0, .65f, 0};  // where the last splash landed, in the body frame
  float idle = 0;  // driver: -1 nobody, 0 the player, else a DriverKind; set: how far each node has bent for good; dent: newest shape in gDents, -1 when
                   // undamaged; door: driver's door, 0 shut .. 1 wide open, below 0 the same on the passenger side; idle: seconds at rest
  float wv[4] = {}, toe[4] = {}, hitV = 0, crushT = 0, shiftT = 0, flipT = 0, fireT = 0, wetT = 0, keepT = -9, sndT[3] = {}, exh = 0;
  vec3 mark[4];
  int marking = 0, blame = DR_NONE, fatalBy = DR_NONE;
  uint8_t pin[LN] = {};  // wv: wheel spin, rad/s; toe: bent axles; hitV: closing speed of the last hit and hitT the seconds since; fireT: seconds in flames;
                         // pin: nodes something is pressing on this tick; blame: the kind of driver who last hurt it
  float boil = 0,
        stuck = 0;  // boil: seconds of steam left in a burst radiator, below 0 once it is empty; stuck: seconds a horn goes on by itself after a crash
  void wreck() {
    wrecked = true;
    health = 0;
    burn = 1;
    engine = siren = false;
    idle = 0;
  }
  // Replays need the last impact. The delayed explosion belongs to the hit that started the fire.
  void damage(float amount, int by) {
    if (amount <= 0) return;
    blame = by;
    if (health <= 0) return;
    health = std::max(0.f, health - amount);
    if (health == 0) fatalBy = by;
  }
  Tune tune{};
  mutable uint32_t tuneKey=0;
  mutable VehSpec variant{};
  const VehSpec &s() const {
    uint32_t key=UL::driveKey(kind,tune);
    if(!key)return VEH[kind];
    if(key!=tuneKey){variant=UL::tunedSpec(kind,tune);tuneKey=key;}
    return variant;
  }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 fwd() const { return qrot(q, {1, 0, 0}); }
  vec3 up() const { return qrot(q, {0, 1, 0}); }
  vec3 right() const { return qrot(q, {0, 0, 1}); }
  vec3 local(vec3 a) const { return qrot(qconj(q), a - p); }
  // Picks up blood from a body the car has just struck. at: the contact point in the world; speed: closing speed.
  void bleed(vec3 at, float speed) {
    const vec3 bp = local(at);
    const float add = clampf(.18f + speed * .032f, .18f, .62f);
    bloodAt = blood < .01f ? bp : lerpM(bloodAt, bp, clampf(add * 1.4f, .25f, .75f));
    blood = std::min(1.f, blood + add);
  }
  float yaw() const {
    vec3 f = fwd();
    return atan2f(f.z, f.x);
  }
  float speed() const { return dot(v, fwd()); }
  vec3 cg() const { return at({0, s().cgY, 0}); }
};
inline const int VEH_MAX = 72, PED_HERO = 1000;  // PED_HERO: `who` of an EV_PED_HIT that struck the player; anyone else is an index into Snap::npc


} // namespace HAL
