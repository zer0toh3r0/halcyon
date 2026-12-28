#pragma once
#include "vehicles/Pilot.hpp"
namespace HAL {
// Somebody at the wheel of a mission car. Far from the player, where the streets are not loaded, the car glides along its route instead of being simulated, and
// one that is stuck out of sight gets free the same way.
struct Driver {
  Pilot ai;
  std::vector<vec3> way;
  size_t k = 0;
  bool ghost = false;
  float v = 0, ghostT = 0, still = 0;
  int tick = 0;
  bool land = true;
  static bool loaded(vec3 p);
  void drive(Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt);
};

struct Race {
  struct Foe {
    int slot, at = 1, place = 0;
    float top;
    Driver d;
    bool in = false;
  };
  std::vector<vec3> gate;
  std::vector<Foe> foe;
  int at = 1, laps = 1, home = 0, place = 1;
  float t = 0, count = 3.6f, R = 10, liftT = 8;
  bool over = false;
  bool registeredGrid = false;  // A board course follows surveyed straight legs.
  struct Mark {
    vec3 p, d;
    int at;
  };
  std::vector<Mark> trail;  // where the player drove, every eight meters, and the gate he was heading for
  vec3 g(int i) const { return gate[i % gate.size()]; }
  int last() const { return laps > 1 ? (int)gate.size() * laps : (int)gate.size() - 1; }
  float along(int i, vec3 p) const { return i * 1000.f - std::min(999.f, len(flat(g(i) - p))); }  // how far somebody is who makes for gate i
};

struct Missions;
struct Dash;
// Game state is borrowed for one tick. There is only one race and one garage.
struct RaceSession {
  Missions &missions;
  Race &race;
  Dash &dash;
  bool &own;
  vec3 player;
  float cameraYaw;
  Vehicle *mine() const;
  Vehicle *veh(int slot) const;
  void goal(vec3 p, const char *label, float radius);
  bool roadClear(vec3 p);
  void play(int sound, float volume, float pan=0, float pitch=1);
  void mend(Vehicle &vehicle);
  void repaired(const Vehicle &vehicle);
  void serviceGate();
  int step(float dt, const char *what);
};

} // namespace HAL
