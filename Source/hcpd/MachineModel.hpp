#pragma once
#include "render/Mesh.hpp"

// Nightwatch machine catalogue. The mounting axes are +X nose, +Z starboard.
// Bearings are shared with the animation rig. Each part is immutable, even
// during replays. Only the hoist line and the two telescoping rods are dynamic.
namespace HAL::HCM {
enum Piece {
  DRIVER, TURRET, TRACKER, COXA, TIBIA, SOLE, RECEIVER, ROTARY,
  ORBIT, IRIS, IMPELLER, IMPELLER_R,
  LIFTER, GATE, PROJECTOR, STATOR, TURBINE, TURBINE_R,
  COUNT
};
constexpr vec3 watchEye{.347f,-.176f,0}, liftEye{3.28f,-1.265f,0};
constexpr float upper=.775f, lower=.853f;
inline vec3 watchMotor(float s,int i){return {i?-.39f:.39f,i?.064f:.038f,s*.53f};}
inline vec3 liftMotor(float s,int i){return {i?-2.475f:2.31f,i?.83f:.52f,s*(i?3.44f:3.165f)};}
void make(Mesh &mesh,Piece part,int lod,bool port=false);
}
