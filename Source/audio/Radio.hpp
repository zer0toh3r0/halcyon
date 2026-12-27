#pragma once
#include "audio/Signal.hpp"
namespace HAL {
// ---- the stations ------------------------------------------------------------
// Every station plays its own band live: a full arrangement of about two minutes, then the announcer, then the next version in another key with other riffs.
// All tunes are original.
enum Station { ST_OFF, ST_CRATE, ST_MIRROR, ST_GUTTER, ST_CANDELA, ST_BLUE, ST_CHATTER, ST_TAPE, ST_N };
inline const char *ST_NAME[ST_N] = {"RADIO OFF",       "CRATE 93.7",     "MIRRORBALL 99.1", "GUTTER RADIO 101",
                                    "LA CANDELA 97.3", "BLUE HOUR 88.5", "CHATTER 770 AM",  "SKATE TAPE"};
inline const char *ST_STYLE[ST_N] = {"",        "OLD-SCHOOL HIP-HOP", "FUNK AND DISCO HOUSE", "PUNK AND SKA", "SALSA AND REGGAETON", "LATE-NIGHT JAZZ", "TALK",
                                     "BOOM BAP"};


struct Band;
struct StationTiming { int bars, brk; double length; };
StationTiming stationTiming(int station, int variant);
// ---- on the air --------------------------------------------------------------
// The studio works on its own thread and hands finished blocks over through a ring that needs no lock. Stations keep to the clock whether anybody listens or
// not, so coming back finds the tune further on.
struct Radio {
  Radio();
  ~Radio();
  enum { BLK = 1024, QN = 160 };
  struct Blk {
    int serial, n;
    float s[BLK * 2];
  };
  std::unique_ptr<Blk[]> q{new Blk[QN]};
  std::atomic<uint32_t> head{0}, tail{0};
  std::atomic<int> want{0};
  std::atomic<bool> quit{false};
  std::atomic<double> clock{0};
  std::thread th;
  bool live = false;
  bool first = true;
  double boot = 0;  // want: station in the low byte, a serial number above it
  std::unique_ptr<Band> band;
  int have = 0, v = 0, b = 0;
  std::vector<float> bar;
  size_t at = 0;
  double spent = 0;
  // Studio side: makes and queues one block. Returns false when there is nothing to do.
  bool pump();
  void start(double t0) {
    boot = t0;
    live = true;
    th = std::thread([this] {
      quickFloats();
      while (!quit)
        if (!pump()) std::this_thread::sleep_for(std::chrono::milliseconds((want & 255) == ST_OFF ? 30 : 8));
    });
  }
  void stop() {
    quit = true;
    if (th.joinable()) th.join();
  }
  // Listener side, audio thread only.
  int pos = 0;
  float c[2] = {}, p[2] = {}, fr = 0, on = 0;
  bool dry = true;
  bool fetch() {
    const int w = want.load(std::memory_order_relaxed);
    for (;;) {
      uint32_t t = tail.load(std::memory_order_relaxed);
      if (t == head.load(std::memory_order_acquire)) return false;
      Blk &k = q[t % QN];
      if (k.serial != w || pos >= k.n) {
        pos = 0;
        tail.store(t + 1, std::memory_order_release);
        continue;
      }
      c[0] = k.s[pos * 2];
      c[1] = k.s[pos * 2 + 1];
      pos++;
      return true;
    }
  }
  void read(float *l, float *r, int n, float step) {
    if (!live)
      while (pump()) {
      }
    for (int i = 0; i < n; i++) {
      fr += step;
      while (fr >= 1) {
        fr -= 1;
        p[0] = c[0];
        p[1] = c[1];
        if (!fetch()) {
          dry = true;
          c[0] *= .98f;
          c[1] *= .98f;
        } else if (dry) {
          dry = false;
          on = 0;
        }
      }
      on += (1 - on) * .002f;
      l[i] = (p[0] + (c[0] - p[0]) * fr) * on;
      r[i] = (p[1] + (c[1] - p[1]) * fr) * on;
    }
  }
};

} // namespace HAL
