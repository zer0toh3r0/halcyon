static bool raceChassis(const Vehicle &c) {
  const Race &q=missions.race;
  if(q.gate.empty()||q.over||!c.on||c.wrecked||c.s().cls!=VC_CAR)return false;
  // A signed entry stays with the registered car, even during a dismount.
  // Street events and the Span use the player's current ride.
  if((q.registeredGrid?missions.veh(0):missions.mine())==&c)return true;
  for(const auto &foe:q.foe)if(!foe.in&&missions.veh(foe.slot)==&c)return true;
  return false;
}
Vehicle *RaceSession::mine() const { return missions.mine(); }
Vehicle *RaceSession::veh(int slot) const { return missions.veh(slot); }
void RaceSession::goal(vec3 p, const char *label, float radius) { missions.goal(p,label,radius,false); }
bool RaceSession::roadClear(vec3 p) { return cars.nearest(p, 7) < 0; }
void RaceSession::play(int sound, float volume, float pan, float pitch) { snd.play(sound,volume,pan,pitch); }
void RaceSession::mend(Vehicle &c) {
  Places::mend(c);
  if (missions.nurseV == hero.veh) missions.nurseHp = c.health;
}
void RaceSession::repaired(const Vehicle &c) {
  dash.repairedCar = hero.veh;
  dash.repairedGen = c.gen;
  dash.repairedAt = gTime;
}
