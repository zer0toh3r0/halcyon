#include "audio/Signal.hpp"
namespace HAL {
#include "audio/Foley.inc"
#include "audio/CitySounds.inc"
#include "audio/Combat.inc"
#include "audio/Subway.inc"
#include "audio/Impacts.inc"

std::vector<Wave> weaponReports(int);
std::vector<Wave> makeEffects(int k) {
  auto reports = weaponReports(k);
  if (!reports.empty()) return reports;
  Smith f;
  f.nz = Hiss(777 + k * 131);
  f.r = Rng(31 + k);
  return f.get(k);
}

} // namespace HAL
