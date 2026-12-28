#pragma once
#include "underline/Tune.hpp"
#include "render/Mesh.hpp"

namespace HAL::UL {
enum class Fit : uint8_t {
  Arch, Apron, Diffuser, Flank, Spoiler, Cockpit, Rail, Lamp,
  FrontRim, RearRim, Caliper, Motor, Fork, Stay, Roof
};
// One independent component per SKU / model / detail tier. Accent colour,
// finish and moving graphics are instance data, never a new mesh variant.
void fabricate(Mesh &out,int kind,Fit fit,int variant,bool detail);
inline vec4 colour(vec3 c,float w=1){return {c.x,c.y,c.z,w};}
inline vec3 optics(const Tune &t){
  return t.lamps==1?vec3{.60f,.84f,1.f}:t.lamps==2?vec3{1.f,.72f,.41f}:vec3{.82f,.98f,1.f};
}
inline float beam(const Tune &t){return t.lamps==1?.929f:t.lamps==2?.859f:.949f;}
inline float lumens(const Tune &t){return t.level==1?.7f:t.level==2?1.12f:1.f;}
inline mat4 tread(const Tune &t){
  mat4 s;s.m[10]=widthScale(t);return s;
}
}
