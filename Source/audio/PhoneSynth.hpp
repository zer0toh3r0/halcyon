#pragma once
#include "audio/Signal.hpp"
namespace HAL {
// ---- IFONE. The same 720 by 840 OS and 44.1 kHz drum machine as the standalone browser edition. ----
namespace IFone { inline std::atomic<bool> audioReady{false}; }
inline std::atomic<float> gLoud{1};  // the volume from the options, behind everything else
namespace IFone {
typedef double num;
typedef std::string Str;
typedef std::function<void()> Fn;
template <class T> using Vec = std::vector<T>;
template <class T> inline int len(const Vec<T> &v) { return (int)v.size(); }
inline int len(const Str &s) { return (int)s.size(); }
template <class T> inline T cp(const T &v) { return v; }
template <class T> inline void cut(Vec<T> &v, int i) { v.erase(v.begin() + i); }
template <class T> inline void front(Vec<T> &v, const T &x) { v.insert(v.begin(), x); }
template <class T> inline T &last(Vec<T> &v) { return v.back(); }
template <class T> inline const T &last(const Vec<T> &v) { return v.back(); }
template <class T, class F> inline void sortBy(Vec<T> &v, F key) {
  std::stable_sort(v.begin(), v.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
}
inline int idiv(int a, int b) { return a / b; }
inline int imin(int a, int b) { return a < b ? a : b; }
inline int imax(int a, int b) { return a > b ? a : b; }
inline int ord(const Str &s, int i) { return (uint8_t)s[(size_t)i]; }
inline Str chr(int c) { return Str(1, (char)c); }
inline Str sub(const Str &s, int a, int n = 1 << 30) { return a >= (int)s.size() ? Str() : s.substr((size_t)a, (size_t)n); }
inline int find(const Str &s, const Str &q, int from = 0) {
  size_t p = s.find(q, (size_t)from);
  return p == Str::npos ? -1 : (int)p;
}
inline Str str(int n) { return std::to_string(n); }
inline Str fix(num v, int d) {
  char b[64];
  snprintf(b, sizeof b, "%.*f", d, v);
  return b;
}
inline Str lower(Str s) {
  for (char &c : s)
    if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
  return s;
}
inline num numOf(const Str &s) { return strtod(s.c_str(), nullptr); }
// Phone saves also carry numbers as text inside Strip items. Validate them before clamps, casts or tempo scaling.
inline num savedNumber(const Str &s) {
  // IFONE1 stores decimal numbers. Reject alternate bases accepted by just one host.
  if (s.find_first_not_of("0123456789+-.eE") != Str::npos) return 0;
  char *end = nullptr;
  const num value = strtod(s.c_str(), &end);
  return end == s.c_str() + s.size() && std::isfinite(value) ? value : 0;
}
inline Str general(num v, int digits) {
  char b[64];
  snprintf(b, sizeof b, "%.*g", digits, v);
  return b;
}
inline uint32_t gSeed = 0x2002;
inline uint32_t bits(uint32_t a) {
  a = (a ^ (a >> 15)) * (a | 1u);
  a ^= a + (a ^ (a >> 7)) * (a | 61u);
  return a ^ (a >> 14);
}
inline num rnd() { return bits(gSeed += 0x6D2B79F5u) / 4294967296.0; }
inline num hash(int a, int b = 0, int c = 0) { return bits((uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (uint32_t)c * 2246822519u + 0x6D2B79F5u) / 4294967296.0; }
inline void seed(int s) { gSeed = (uint32_t)s; }

// ---- what the host draws ----
struct Vtx {
  float x, y, z, u, v, k[4];
  uint8_t c[4], d[4];
};
struct Batch {
  int first = 0, count = 0, tex = 0;
  bool depth = false, clearDepth = false;
  int sx = 0, sy = 0, sw = 720, sh = 840;
};
struct Frame {
  std::vector<Vtx> v;
  std::vector<Batch> b;
};
enum { TX_FONT = 0, TX_CAM = 1, TX_PHOTO = 16, PHOTOS = 12 };  // TX_CAM and TX_PHOTO + slot: v = 0 at the bottom, as GL draws them
struct Atlas {
  int w = 0, h = 0;
  std::vector<uint8_t> px;
};  // R8, linear, clamp to edge, no mipmaps; row 0 is v = 0
const Atlas &atlas();
const Str &shaderVS();
const Str &shaderFS();  // without #version; good for "410 core" and "300 es"

// ---- what the host tells ----
// World metres, x east, z south. yaw in radians, forward = (cos yaw, sin yaw) in (x, z).
struct Clock {
  int year = 2087, mon = 10, day = 12, wday = 0, hour = 12, min = 0, sec = 0;  // mon 1..12, wday 0 Sunday
  bool h24 = true;
  Str date;
};  // date in the locale's words; may be empty. UTF-8 is folded to ASCII
struct Pt {
  num x = 0, z = 0;
};
struct Way {
  Str name;
  int kind = 0;
  num hw = 6;
  Vec<Pt> p;
};  // Road categories for the phone map.
struct Area {
  int kind = 0;
  Vec<Pt> p;
};  // 0 water 1 park 2 block 3 landmark 4 land, in drawing order
struct Spot {
  Str name;
  int kind = 0;
  num x = 0, z = 0;
};  // 0 primary 1 secondary 2 hospital 3 police
struct City {
  Vec<Way> way;
  Vec<Area> area;
  Vec<Spot> spot;
  num x0 = -1000, z0 = -1000, x1 = 1000, z1 = 1000;
};
struct Fix {
  num x = 0, z = 0, yaw = 0, speed = 0;  // speed in m/s
  bool driving = false;
};
struct Shot {
  int slot = 0;
  bool ok = false, saved = false;
  Str where, when;     // place and time, shown under the picture; may be empty
  num loop[16] = {};   // mean luminance 0..1 of 16 equal columns, left to right
  int tint = 0x808080; // mean colour
};
struct Host {
  virtual ~Host() {}
  virtual void resetKeys() {}                     // drop physical aliases and text repeat on focus changes
  virtual void clock(Clock &c) = 0;
  virtual int camState() { return 1; }             // 0 starting, 1 live, 2 permission refused, 3 no camera
  virtual num camAspect() = 0;                     // width / height of TX_CAM
  virtual void camOpen(bool on) = 0;               // draw into TX_CAM only while on
  virtual void camAim(num dyaw, num dpitch, num zoom) = 0;  // degrees since the last call; zoom 1..8 absolute
  virtual void camShoot(int slot) = 0;             // copy TX_CAM into TX_PHOTO + slot, try to store it
  virtual bool camDone(Shot &s) = 0;               // true once for each finished picture
  virtual void photoDrop(int slot) = 0;
  virtual Str storage() = 0;                       // "" when pictures are kept; otherwise why they are temporary
  virtual void city(City &c) = 0;                  // asked once, at the first opening of the map
  virtual void where(Fix &f) = 0;
  virtual bool route(num x, num z, Vec<Pt> &out) = 0;  // false while pending; polled about twice a second
  virtual void pin(bool on, num x, num z) = 0;     // the waypoint in the real game
};

// ---- sound ----
enum { TRACKS = 8, STEPS = 16, PATTERNS = 8, CHAIN = 16 };
struct Trk {
  num level = .8, tune = 0, decay = .5, tone = .5, pan = 0, send = 0;  // tune -12..12 semitones, pan -1..1, the rest 0..1
  int kit = 0;                                                         // 0 808, 1 909
  bool mute = false;
};
struct Step {
  int vel = 0, note = 0;  // vel 0 off 1 soft 2 on 3 accent; note in semitones above the root (acid, stab)
  bool slide = false;
};
struct Song {
  Trk trk[TRACKS];
  Step pat[PATTERNS][TRACKS][STEPS];
  int chain[CHAIN] = {}, chainN = 1, root = 33;  // root: MIDI note of the bass
  num bpm = 132, swing = 0, drive = .3, cut = .5, reso = .2, pump = .5, echo = .35, room = .25, volume = .8;  // cut .5 open, below low-pass, above high-pass
  bool playing = false;
  bool follow = false;  // play the chain; otherwise loop `cue`
  int cue = 0;
};
struct SynthPort {
  virtual ~SynthPort() {}
  virtual void post(const Song &s) = 0;                 // UI thread
  virtual void blip(int id, num gain = 1) = 0;          // UI thread: interface and game sounds, BL_*
  virtual void engine(num rpm, num gain) = 0;           // UI thread: the little car's motor, 0..1
  virtual void render(float *l, float *r, int n) = 0;   // audio thread, 44100 Hz, adds; never allocates or locks
  virtual int step() const = 0;                         // pattern * 16 + step under the playhead, -1 stopped
  virtual bool playing() const = 0;
  virtual num level() const = 0;                        // peak of the last few ms, 0..1
  virtual num meter(int track) const = 0;
  virtual num duck() const = 0;                         // 0..1: how far the game's own radio should step back
};
SynthPort &synth();  // one instance, made in static storage; safe before the OS exists
enum { BL_TAP = 0, BL_BACK, BL_OPEN, BL_KEY, BL_SHUTTER, BL_SENT, BL_MAIL, BL_EAT, BL_BITE, BL_DEAD, BL_COIN, BL_HIT, BL_CRASH, BL_HORN, BL_THROW, BL_WIN, BL_FAIL, BL_BOOM, BL_UNLOCK, BL_STRIP, BL_SIREN, BL_N };

// ---- the phone ----
enum { KEY_LEFT = 1, KEY_RIGHT, KEY_UP, KEY_DOWN, KEY_A, KEY_B, KEY_BACK, KEY_HOME, KEY_ENTER, KEY_BKSP, KEY_TAB };  // A space, B shift
struct OS {
  bool closeRequested = false;  // set by BACK on the home screen; the host clears it
  void boot(Host *h, int seed);
  void power(num unfold);       // 0 folded .. 1 flat, every frame
  void pointer(int phase, num x, num y);  // 0 down 1 move 2 up 3 cancel
  void wheel(num dy);           // + scrolls down
  void key(int code, bool down);
  void text(int c);             // a Unicode code point, see sysText()
  void tick(num dt);
  const Frame &draw();
  bool ready() const;           // unlocked
  bool wantsText() const;
  bool wantsKeys() const;
  void restore(const Shot &s);  // after boot(): a stored picture whose texture the host has loaded
  void open(const Str &app);    // "mini", "snake", "camera", "maps", "mail", "calc", "sublevel", "walls", "strip", "guide", "" for home
  Str save() const;             // printable ASCII without line breaks
  void load(const Str &s);
};
}  // namespace IFone

namespace IFone {
enum { V_KICK = 0, V_SNARE, V_CLAP, V_HAT, V_OPEN, V_PERC, V_ACID, V_STAB };
}

} // namespace HAL
