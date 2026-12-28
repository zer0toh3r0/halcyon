#pragma once
#include "render/Mesh.hpp"

namespace HAL::DroneModels {
// +X nose, +Y roof, +Z starboard. Distances in metres.
// The duct, its rotor and its marker light share these hard points.
inline vec3 motor(int type,float side,int pair) {
  return type?vec3{-.112f,.049f,side*.764f}:vec3{pair?-.476f:.476f,.108f,side*.674f};
}
inline float radius(int type){return type?.412f:.317f;}
inline vec3 eye(int type){return type?vec3{.469f,-.19f,0}:vec3{.708f,-.106f,0};}
enum Piece { HULL, IMPELLER, REVERSE, GIMBAL, COUNT };
enum Detail { STREET, BLOCK, DISTANT };
void build(MB &m,int type,Detail lod,Piece part);
}
