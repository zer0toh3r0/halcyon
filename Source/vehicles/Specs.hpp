#pragma once
#include "halcyon/Core.hpp"
namespace HAL {
// ============================================================================
//  7. VEHICLES
//     Cars, trucks, motorcycles and bicycles share one description, one state
//     and one pool. Bodies are soft: a lattice of nodes bends when they hit.
// ============================================================================

enum VehKind {
  VK_CAB,
  VK_SEDAN,
  VK_COMPACT,
  VK_SPORT,
  VK_MUSCLE,
  VK_SUV,
  VK_LIMO,
  VK_POLICE,
  VK_VAN,
  VK_TRUCK,
  VK_BUS,
  VK_CIVIC,      
  VK_S2000,      
  VK_NSX,        
  VK_PRELUDE,    
  VK_PRELUDE_R,  // the same shell, lowered, with a carbon hood
  VK_BROUGHAM,
  VK_KEI,
  VK_SPORTBIKE,
  VK_CHOPPER,
  VK_SCOOTER,
  VK_BMX,
  VK_PEBBLE, VK_MICA, VK_DRAY, VK_TILLER,
  VK_BASTION, VK_WAYFARER, VK_MANTICORE, VK_REQUIEM,
  VK_BARGE, VK_CISTERN, VK_REVUE, VK_KITE,
  VK_SONORA, VK_SPLICE, VK_MERIDIAN, VK_CIRRUS,
  VK_VANTA, VK_OBERON, VK_NEEDLE, VK_COFFIN,
  VK_SKIP, VK_PISTON,
  VK_N
};
inline constexpr bool packCar(int k) { return k>=VK_PEBBLE && k<=VK_OBERON; }
inline constexpr bool roadCar(int k) { return (k>=0 && k<VK_SPORTBIKE) || packCar(k); }
inline constexpr int bikeFamily(int k) { return k>=VK_NEEDLE && k<VK_N ? k-VK_NEEDLE+VK_SPORTBIKE : k; }
inline constexpr bool twoWheeler(int k) { return bikeFamily(k)>=VK_SPORTBIKE && bikeFamily(k)<=VK_BMX; }
inline constexpr bool pedalBike(int k) { return bikeFamily(k)==VK_BMX; }
inline constexpr bool workTruck(int k) { return k==VK_TRUCK || k==VK_BARGE || k==VK_CISTERN; }
inline constexpr bool coachBus(int k) { return k==VK_BUS || k==VK_REVUE; }
inline constexpr bool pickupCab(int k) { return k==VK_KEI || k==VK_DRAY || k==VK_TILLER || k==VK_MANTICORE; }
inline constexpr int roadCount=VK_SPORTBIKE+VK_OBERON-VK_PEBBLE+1;
static_assert(VK_SPORTBIKE==18 && VK_PEBBLE==22 && VK_N==44 && roadCount==36 && VK_N<=64);
inline constexpr unsigned dispatchPaint[]={0x566774,0xdfedf2,0x50395f,0x385865,0x9e744f};
inline const unsigned HONDA_RED = 0xc8160c;  
inline bool honda(int k) { return k >= VK_CIVIC && k <= VK_PRELUDE_R; }
inline bool quick(int k) { return k == VK_SPORT || k == VK_MUSCLE || honda(k); }  // what turns up at a street race
// Kinds as they are written in saved games. The Hondas came later: their numbers follow the bicycle's, so that old files still mean what they did.
// Disk codes append after all previously shipped cars AND bikes.
inline constexpr int codeOf(int k) { return k >= VK_PEBBLE || k < VK_CIVIC ? k : k >= VK_SPORTBIKE ? k - VK_SPORTBIKE + 11 : k + 4; }
inline constexpr int kindOf(int c) { return c >= VK_PEBBLE ? c : c < 11 ? c : c < 15 ? c + VK_SPORTBIKE - 11 : c - 4; }
static_assert([]{
  constexpr int disk[]={VK_CAB,VK_SEDAN,VK_COMPACT,VK_SPORT,VK_MUSCLE,VK_SUV,VK_LIMO,VK_POLICE,VK_VAN,VK_TRUCK,VK_BUS,
                        VK_SPORTBIKE,VK_CHOPPER,VK_SCOOTER,VK_BMX,VK_CIVIC,VK_S2000,VK_NSX,VK_PRELUDE,VK_PRELUDE_R,VK_BROUGHAM,VK_KEI,
                        VK_PEBBLE,VK_MICA,VK_DRAY,VK_TILLER,VK_BASTION,VK_WAYFARER,VK_MANTICORE,VK_REQUIEM,VK_BARGE,VK_CISTERN,VK_REVUE,VK_KITE,VK_SONORA,VK_SPLICE,VK_MERIDIAN,VK_CIRRUS,VK_VANTA,VK_OBERON,VK_NEEDLE,VK_COFFIN,VK_SKIP,VK_PISTON};
  for(int i=0;i<VK_N;i++) if(kindOf(i)!=disk[i] || codeOf(disk[i])!=i) return false;
  return true;
}(), "garage and collection codes must survive between editions");
enum VehClass { VC_CAR, VC_MOTO, VC_BICYCLE };
struct VehSpec {
  const char *name;
  VehClass cls;
  vec3 half;
  float cy;                               // half: length, height, width halves of the body box; cy: height of its middle above the road
  float wheelR, wheelW, axF, axR, track;  // axle positions along x, half track
  float mass, power, vmax, grip, brake, steer, cgY,
      drive;  // kg, kW, m/s, tyre friction, brake g, max steer angle, centre of gravity, share of drive on the front axle
  int seats;
  vec3 seat, door;
  int value;  
};
inline const VehSpec VEH[VK_N] = {
    {"Metro Cab",      VC_CAR, {2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f, 1780, 157, 47, 1.00f, .95f, .60f, .52f, 0, 5, {.10f, .62f, -.38f},
     {.25f, 0, -1.55f}, 9000},
    {"Crown N6",         VC_CAR, {2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f, 1650, 150, 52, 1.02f, .95f, .60f, .50f, 0, 5, {.10f, .62f, -.38f},
     {.25f, 0, -1.55f}, 14000},
    {"Chip",           VC_CAR, {1.95f, .66f, .84f}, .80f, .29f, .18f, 1.22f, -1.20f, .72f, 980, 72, 44, .98f, .92f, .66f, .50f, 1, 4, {.05f, .58f, -.33f},
     {.15f, 0, -1.4f}, 6500},
    {"Vector GT",
     VC_CAR,
     {2.22f, .50f, .95f},
     .64f,
     .33f,
     .27f,
     1.36f,
     -1.24f,
     .81f,
     1420,
     360,
     82,
     1.28f,
     1.20f,
     .62f,
     .40f,
     .1f,
     2,
     {-.10f, .44f, -.37f},
     {.05f, 0, -1.55f},
     92000},
    {"Vandal V8",      VC_CAR, {2.46f, .56f, .97f}, .74f, .34f, .26f, 1.44f, -1.36f, .80f, 1610, 300, 71, 1.06f, .98f, .60f, .46f, 0, 4, {-.15f, .54f, -.38f},
     {.05f, 0, -1.55f}, 38000},
    {"Kestrel XL",
     VC_CAR,
     {2.52f, .82f, 1.02f},
     1.06f,
     .40f,
     .26f,
     1.52f,
     -1.50f,
     .86f,
     2550,
     230,
     49,
     .96f,
     .88f,
     .56f,
     .74f,
     .5f,
     7,
     {.25f, .92f, -.42f},
     {.40f, 0, -1.65f},
     41000},
    {"Regent Lux", VC_CAR, {4.05f, .62f, .97f}, .80f, .34f, .23f, 2.95f, -2.75f, .80f, 2700, 190, 46, .98f, .85f, .56f, .52f, 0, 8, {1.75f, .62f, -.38f},
     {1.9f, 0, -1.55f},  60000},
    {"Patrol Unit",
     VC_CAR,
     {2.64f, .62f, .97f},
     .80f,
     .33f,
     .22f,
     1.56f,
     -1.42f,
     .80f,
     1850,
     235,
     62,
     1.12f,
     1.08f,
     .62f,
     .48f,
     0,
     5,
     {.10f, .62f, -.38f},
     {.25f, 0, -1.55f},
     22000},
    {"Relay Van",       VC_CAR, {2.72f, .98f, 1.0f}, 1.18f, .36f, .22f, 1.74f, -1.62f, .84f, 2350, 130, 40, .92f, .85f, .58f, .78f, 0, 3, {1.05f, .92f, -.42f},
     {1.2f, 0, -1.65f}, 16000},
    {"Atlas HD",
     VC_CAR,
     {3.75f, 1.45f, 1.14f},
     1.75f,
     .44f,
     .28f,
     2.30f,
     -2.20f,
     .95f,
     5200,
     165,
     33,
     .86f,
     .78f,
     .54f,
     1.05f,
     0,
     3,
     {1.95f, 1.20f, -.48f},
     {2.1f, 0, -1.85f},
     30000},
    {"MetroLink", VC_CAR, {5.65f, 1.42f, 1.27f}, 1.68f,           .48f, .30f, 4.15f, -2.90f, 1.10f, 12500, 210, 27, .84f, .72f, .62f, 1.05f,
     0,          40,     {4.75f, 1.30f, -.62f}, {4.9f, 0, 2.0f}, 90000},
    {"Tern R-X", VC_CAR, {2.09f, .61f, .8475f}, .75f, .298f, .195f, 1.290f, -1.330f, .740f, 1090, 136, 63, 1.15f, 1.12f, .64f, .43f, 1, 4,
     {-.13f, .47f, .34f}, {.0f, 0, 1.42f}, 21000},
    {"Lark Arc", VC_CAR, {2.0675f, .57f, .875f}, .715f, .316f, .218f, 1.2675f, -1.1325f, .745f, 1270, 179, 67, 1.22f, 1.16f, .62f, .38f, 0, 2,
     {-.47f, .40f, -.36f}, {-.25f, 0, -1.45f}, 34000},
    {"Io Phase", VC_CAR, {2.215f, .515f, .905f}, .655f, .3044f, .225f, 1.365f, -1.165f, .760f, 1370, 206, 75, 1.27f, 1.20f, .61f, .37f, 0, 2,
     {.10f, .37f, -.37f}, {.25f, 0, -1.48f}, 72000},
    {"Fathom SH-X", VC_CAR, {2.261f, .585f, .876f}, .74f, .306f, .207f, 1.304f, -1.281f, .760f, 1380, 149, 62, 1.12f, 1.06f, .62f, .43f, 1, 4,
     {-.13f, .46f, -.36f}, {.05f, 0, -1.45f}, 23000},
    {"Fathom IX", VC_CAR, {2.261f, .585f, .876f}, .70f, .312f, .236f, 1.304f, -1.281f, .752f, 1290, 214, 71, 1.24f, 1.18f, .62f, .39f, 1, 4,
     {-.13f, .415f, -.36f}, {.05f, 0, -1.45f}, 38000},
    {"Marlow E8", VC_CAR, {2.52f,.705f,.985f}, .885f,.351f,.213f,1.56f,-1.45f,.824f,
     1825,172,46,1.03f,1.01f,.62f,.46f,.30f,5, {.06f,.66f,-.385f},{.16f,0,-1.56f},36000},
    {"Finch K3", VC_CAR, {1.86f,.86f,.802f}, 1.035f,.267f,.172f,1.105f,-1.096f,.683f,
     1090,69,38,.995f,.93f,.69f,.568f,.42f,2, {.855f,.755f,-.352f},{.94f,0,-1.37f},7900},
    {"Katana XR",  VC_MOTO, {1.02f, .46f, .33f}, .62f, .31f, .16f, .70f, -.72f, 0, 285, 98, 78, 1.18f, 1.15f, .55f, .55f, 0, 2, {-.12f, .82f, 0},
     {-.1f, 0, -.75f}, 11000},
    {"Wraith",   VC_MOTO, {1.22f, .50f, .42f}, .62f, .33f, .17f, .95f, -.72f, 0, 390, 62, 54, 1.02f, .90f, .50f, .48f, 0, 2, {-.30f, .70f, 0},
     {-.2f, 0, -.8f}, 17000},
    {"Ciao Ion", VC_MOTO,          {.88f, .48f, .32f}, .58f, .23f, .12f, .62f, -.60f, 0, 185, 9, 29, 1.0f, .85f, .60f, .48f, 0,
     2,          {-.22f, .76f, 0}, {-.15f, 0, -.7f},   2400},
    {"Flux BMX", VC_BICYCLE,       {.80f, .40f, .30f}, .52f, .25f, .05f, .48f, -.46f, 0, 92, 1.1f, 13.5f, 1.05f, .85f, .75f, .85f, 0,
     1,     {-.18f, .78f, 0}, {-.1f, 0, -.65f},   300},
#include "vehicles/FoundrySpecs.inc"
#include "vehicles/VelocitySpecs.inc"
#include "vehicles/RiderSpecs.inc"
};


} // namespace HAL
