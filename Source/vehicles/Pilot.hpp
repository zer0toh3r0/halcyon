#pragma once
#include "vehicles/Vehicle.hpp"
namespace HAL {
struct Pilot {
  enum Way {
    GO,
    RAM,
    BESIDE,
    AHEAD,
    BEHIND
  };  // what to do with the goal when it is near: stop there, run into it, keep level with it, get in front of it and slow it down, or sit on its tail
  static constexpr float H = 4;  // metres between points of the path
  std::vector<vec3> path;
  size_t at = 0;
  float again = 0, stuck = 0, back = 0;
  void reset() {
    *this = Pilot();
  }  // again: seconds until it may look for another way; stuck: seconds without getting anywhere; back: seconds of reversing left
  std::vector<float> lim, lo, hi;
  vec3 to, from;
  int way = GO, prey = -1, jams = 0, shape = 0;
  float side = 1, off = 0, frac = 0, hold = 99, think = 0, swerve = 0, vt = 0, stop = 1e9f, gone = 0, wall = 0;
  bool direct = false, warp = true, arrived = false, shut = false;
  vec3 fork;
  uint32_t gen =
      0;  // lim: speed each point can be taken at; lo, hi: room to the left (negative) and right of it. prey: vehicle being hunted, never dodged. side: which
          // side of it to keep, +1 its right. off: how far it swerves off its line now. hold: speed allowed by what is in front. stop: distance to a red light.
          // shut: a wall or something parked is in the way, and wall: for how many seconds. warp: may reappear elsewhere when hopelessly stuck out of sight

  // ---- what the vehicle can do ----
  struct Can {
    float lat, brk, wb, half, wide;
    bool two;
  };
  static Can can(const Vehicle &c, bool rude);
  // Steering input that bends the way of the vehicle by k (1 / radius, positive to the right).
  static float wheel(const Vehicle &c, float k);

  // ---- finding the way ----
  // Turns a rough line with room on both sides into points H apart that take the bends as wide as the room allows, and works out how fast each can be driven.
  struct Knot {
    vec3 p, n;
    float lo, hi, o;
  };
  void lay(std::vector<Knot> &k, const Can &q, float top, bool rude);
  void plan(const Vehicle &c, vec3 goal, float top, bool rude);

  // ---- watching the road ----
  struct Block {
    float s, lat, half, w;
    bool man;
  };  // s metres ahead something will be lat to the right of the line, half wide each way, going w m/s the same way
  // The line it means to follow, s metres ahead: along the path, or straight at the goal.
  vec3 line(const Vehicle &c, float s, vec3 &n) const;
  // Is a wall, post or tree on the way when it moves over to o within D metres and stays there until far?
  float walls(const Vehicle &c, const Can &q, float o, float e0, float D, float far) const;
  void look(const Vehicle &c, const Can &q, bool rude, float v);

  // Controls for this tick to get c to goal, by road while it is far and straight at it when it is near and in sight. top: m/s. rude: ignores lights and lanes,
  // cuts corners, and may ram.
  VehCtl drive(const Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt);
  // Hopelessly wedged and nobody looking: the car turns up on the road nearby.
  bool rescue(const Vehicle &c);
};

} // namespace HAL
