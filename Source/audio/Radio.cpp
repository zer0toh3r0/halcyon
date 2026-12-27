#include "audio/Radio.hpp"
namespace HAL {
#include "audio/Studio.inc"
#include "audio/Stations.inc"

Radio::Radio() = default;
Radio::~Radio() = default;
StationTiming stationTiming(int st, int variant) {
  auto form = Band::form(st, variant);
  return {form.bars,form.brk,Band::barLen(st, variant)};
}
bool Radio::pump() {
    const int w = want.load(std::memory_order_acquire), st = w & 255;
    if (st == ST_OFF || st == ST_TAPE) return false;
    uint32_t h = head.load(std::memory_order_relaxed);
    if (h - tail.load(std::memory_order_acquire) >= QN) return false;
    if (w != have) {
      have = w;
      if (!band) band.reset(new Band);
      band->wipe();
      static const int8_t LEAD[ST_N] = {0, 14, 28, 26, 30, 0, 0, 0};
      double into, now = clock.load() + st * 61.7;
      Band::tune(st, now + boot, v, b, into);
      if (first && LEAD[st]) {
        boot += (LEAD[st] - b) * (double)Band::barLen(st, v) - into;
        Band::tune(st, now + boot, v, b, into);
      }
      first = false;  // the very first tune comes on just before its chorus
      band->bar(st, v, b, bar);
      at = std::min(bar.size() / 2, (size_t)(into * 44100));
    }
    if (at >= bar.size() / 2) {
      Band::Form f = Band::form(st, v);
      if (++b >= f.bars + f.brk) {
        b = 0;
        v = (v + 1) % 12;
      }
      band->bar(st, v, b, bar);
      at = 0;
    }
    Blk &o = q[h % QN];
    o.serial = w;
    o.n = (int)std::min<size_t>(BLK, bar.size() / 2 - at);
    memcpy(o.s, &bar[at * 2], o.n * 2 * sizeof(float));
    at += o.n;
    head.store(h + 1, std::memory_order_release);
    return true;
  }

} // namespace HAL
