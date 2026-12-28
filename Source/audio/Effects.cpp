#include "audio/Signal.hpp"
namespace HAL {
#include "audio/Foley.inc"
#include "audio/CitySounds.inc"
#include "audio/Combat.inc"
#include "audio/Subway.inc"
#include "audio/Impacts.inc"
#include "audio/Chrome.inc"
#include "hcpd/Foley.inc"

std::vector<Wave> weaponReports(int);
std::vector<Wave> makeEffects(int k) {
  if(k>=SX_WARDEN_START && k<SX_TRACE_LINK)return nightFoley(k-SX_WARDEN_START);
  if(k>=SX_TRACE_LINK && k<SX_N)return Hardware::make(k);
  auto reports = weaponReports(k);
  if (!reports.empty()) return reports;
  Smith f;
  f.nz = Hiss(777 + k * 131);
  f.r = Rng(31 + k);
  return f.get(k);
}

} // namespace HAL
