#pragma once
#include "halcyon/Core.hpp"

namespace HAL::gunplay {
// A response belongs to a player rig. Aim angles never feed back into mouse input.
enum Kind { Hands, Club, Sidearm, Auto, Tube, None, Pump, Coil };
struct Tune {
  float hip, sight, growth;      // radians, burst bloom
  float rise, walk, roll;        // peak degrees
  float rate, push, tilt, zoom;  // 1/s, metres, degrees, radians
  float full, farAt, floor;
};
const Tune &tune(int kind);
struct Stance {
  float aim, speed;
  bool crouch, airborne;
  float grip = 1, charge = 1;
};
struct Response {
  int weapon = None;
  vec3 displacement{}, velocity{}, bias{};
  float heat=0, idle=1, pulse=0, push=0, drive=0, stop=0, side=0;
  Rng random{0xc479};
  void reset(int kind);
  void step(float dt, int kind);
  float cone(const Stance &s) const;
  vec3 deviate(vec3 dir, float angle);
  vec3 direction(vec3 dir, float scale=1) const;
  void kick(const Stance &s);
  void contact(float weight);
  vec3 angles() const;
  float lift() const;
  float fov() const { return pulse*tune(weapon).zoom; }
};
} // namespace HAL::gunplay
