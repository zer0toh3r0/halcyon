#pragma once
#include "audio/Radio.hpp"
#include "audio/Acoustics.hpp"
#include "audio/PhoneSynth.hpp"
#include "audio/Dialogue.hpp"
#include "audio/PatrolRadio.hpp"
namespace HAL {
struct Mixer {
  LCVoice::Channel dialogue;
  LCVoice::Overture openingTrack;
  NightBand::Receiver patrol;
  int fittingId=0, fittingPos=0;
  float fittingGain=0;
  void clinicRoom(int n);
  float handsetDuck = 0, priorityGain = 0, priorityStart = 0;
  // Priority follows the actual queue, including the first 28 ms before a
  // broadcast. A soft return keeps the background continuous between words.
  void protectSpeech(int n) {
    float depth=0;
    for(const auto &q:vs)if(q.d && q.broadcast && q.wait<=1235)
      depth=std::max(depth,q.notice?.54f:.19f);
    priorityStart=priorityGain;
    priorityGain+=(depth-priorityGain)*(1.f-expf(-(depth>priorityGain?67.f:5.7f)*n/SR));
  }
  static constexpr float SR = 44100;
  enum { CH = 32, VN = 96, QN = 512, RIDES = 7, ECHO = 65536, LINES = 8, HALL = 8192 };
  struct Ev {
    int sfx, var;
    float vol, pan, pitch, dull;
    int wait;
    bool near;
    float wet = .20f;  // how much of it the room gets
  };
  struct Voice {
    bool report=false, automatic=false;
    float width=0, edge=0;
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, gl = 0, gr = 0, last = 0, a = 1, lp = 0, lp2 = 0, echo = 0, rank = 0, wet = .20f, slow = 1;
    bool near = false, tied = false, ends = false, broadcast = false, notice = false;
  };  // rank: who has to make room first. slow: the world's pitch when it began. near: at the listener's own place, never muffled by the car around him. tied: ends when what makes it ends, and then does not come back
  Ev ring[QN];
  std::atomic<uint32_t> head{0}, tail{0};
  Post post;
  Radio radio;
  std::atomic<bool> music{true};
  std::atomic<int> station{0};
#ifdef __APPLE__
  AudioUnit unit = nullptr;
#elif defined(_WIN32)
  void *unit = nullptr;
#elif defined(__linux__)
  snd_pcm_t *unit = nullptr;
  std::thread audioThread;
  std::atomic<bool> audioRun{false};
#endif
  std::vector<Wave> bank[SX_N];
  std::atomic<bool> up[SX_N] = {}, songUp{false}, talkUp{false};
  Wave song, babble[4];
  // state owned by the audio thread
  Scene in;
  Voice vs[VN];
  // ---- recorded voices: four embedded clips, triggered by gameplay and mixed near the listener ----
  Wav wav[4];  // 0 gasp, 1 stop, 2 stop it hurts, 3 please just finish
  bool wavReady = false;
  struct WVoice {
    const float *d = nullptr;
    int n = 0;
    float pos = 0, step = 1, gl = 0, gr = 0;
  } wvs[8];
  struct WEv {
    int8_t w;
    float vol, pan, pitch;
  };
  WEv wring[64];
  std::atomic<uint32_t> whead{0}, wtail{0};
  void loadWavs();
  void voiceSay(int which, float vol = .6f, float pan = 0, float pitch = 1) {  // called from the game thread
    if (!wavReady) loadWavs();
    const uint32_t h = whead.load(std::memory_order_relaxed);
    if (h - wtail.load(std::memory_order_acquire) >= 64) return;
    wring[h % 64] = {(int8_t)which, vol, pan, pitch};
    whead.store(h + 1, std::memory_order_release);
  }
  void spawnWav(int which, float vol, float pan, float pitch) {
    if (which < 0 || which > 3 || !wav[which].ok || vol < .004f) return;
    WVoice *b = nullptr;
    float least = 1e9f;
    for (auto &v : wvs) {
      if (!v.d) {
        b = &v;
        break;
      }
      const float worth = (1 - v.pos / std::max(1, v.n)) * (.1f + v.gl + v.gr);
      if (worth < least) least = worth, b = &v;
    }
    *b = WVoice();
    b->d = wav[which].d.data();
    b->n = (int)wav[which].d.size() - 1;
    b->step = clampf(pitch, .5f, 2);  // the clip is already at the mixer's rate
    b->gl = vol * (pan > 0 ? 1 - .5f * pan : 1);
    b->gr = vol * (pan < 0 ? 1 + .5f * pan : 1);
  }
  void wavVoices(int n) {  // mixed by the audio thread, next to the listener
    for (auto &v : wvs) {
      if (!v.d) continue;
      for (int i = 0; i < n; i++) {
        const int p = (int)v.pos;
        if (p >= v.n) {
          v.d = nullptr;
          break;
        }
        const float f = v.pos - p;
        const float s = v.d[p] + (v.d[p + 1] - v.d[p]) * f;
        v.pos += v.step;
        nl[i] += s * v.gl;
        nr[i] += s * v.gr;
        send[i] += s * (v.gl + v.gr) * .15f;
      }
    }
  }
  Cellar cel;
  Hiss nz{12345};
  int turn[SX_N] = {};
  float g[12] = {}, surf[6] = {1}, sSpeed = 0, sPan = 0, sTape = 1, sCut = .3f, dist[2] = {}, next[2] = {.4f, .4f}, wheel = 0, grit[2] = {}, slip = 0, popL = 0,
        popR = 0, punch = 0, duck = 1, duck0 = 1, lfo[6] = {}, hornT = 6, lim = 1, brown = 0, pink = 0;
  double pos = 0;
  Svf fr[6], fg[9], fw[6], fc[6], fm[3], fair;
  float drift[6] = {}, chat[6] = {}, hall[LINES][HALL] = {}, hallLp[LINES] = {}, hallAt[LINES] = {}, hallT = 0;
  int hallW = 0;
  Svf rumble[2];
  Ride ride[RIDES];
  Siren siren[3];
  struct Amb {
    float hum = 0, crowd = 0, crowdPan = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, steam = 0, steamPan = 0, inside = 0,
          street = .5f, sub = 0, heli = 0, hydPan = 0, founPan = 0, radio = 0, radioPan = 0, radioDull = 0;
  } am;
  float talk[2] = {}, talkPan[2] = {};
  uint32_t talkKey[2] = {};
  double talkPos[2] = {}, babPos = 0;
  Svf fa[16], fb[8], fh[3], ff[3];
  float gust = 0, gustT = 0, bug[3] = {}, bugT[3] = {}, bugG[3] = {}, roll2 = 0, subT = 20, subE = 0, rail = 0, heliT = 70, heliE = 0, heliP = 0, blade = 0,
        tailR = 0, turb = 0, rotG = 0, rotP = 0, rotD = 1, rotN = 0, fireG = 0, fireP = 0, spark = 0, themeG = 0, birdT[3] = {2, 3, 4}, workT = 3, barkT = 25,
        ferryT = 30, thunT = 20, farT = 12, farE = 0, farP = 0, inL[2] = {}, inR[2] = {}, tuneE = 0, rl1[2] = {}, rr1[2] = {}, mGain = 0,
        was[2] = {}, gone[2] = {};
  int heard = 0, workKind = 0;
  float sawG = 0, sawP = 0, sawR = 0, sawL = 0, jetG = 0, jetP = 0, jetD = 1, jetLp = 0;
  TwoStroke saw_;
  Svf fj[3];
  std::vector<float> echo = std::vector<float>(ECHO, 0.f);
  uint32_t ew = 0;
  float eTap[6] = {9000, 9000, 9000, 9000, 9000, 9000}, eGain[6] = {}, eLp = 0;

  float uni() { return .5f + .5f * nz(); }
  // echo: how much of it comes back from the walls, punch: how far everything else steps back for it, rank: 0 crumbs, 1 most things, 2 what must be heard
  struct Trait {
    float echo = 0, punch = 0, rank = 1;
  };
  static Trait trait(int t) {
    switch (t) {
      case SX_BOOM:
      case SX_ROCKETBANG:
        return {1, 1.3f, 3};
      case SX_SHOT:
      case SX_SMG:
      case SX_PISTOL9:
      case SX_SMG9:
        return {.8f, .55f, 2};
      case SX_PUMP:
        return {1, .85f, 2.5f};
      case SX_RAILSHOT:
        return {.8f, .9f, 2.5f};
      case SX_ROCKET:
      case SX_LAUNCH:
        return {.55f, .8f, 2.5f};
      case SX_CRASH:
      case SX_TRAINHIT:
        return {.55f, .9f, 2};
      case SX_RUBBLE:
      case SX_BACKFIRE:
      case SX_TILES:
        return {.55f, 0, 1.5f};
      case SX_THUNDER:
      case SX_BAIL:
        return {0, .5f, 1.5f};
      case SX_BOSS:
      case SX_WAVE:
        return {.4f, .6f, 3};
      case SX_SCREAM:
      case SX_WHISTLE:
      case SX_GLASS:
      case SX_RICO:
      case SX_YELL:
      case SX_SCREECH:
      case SX_GLASSPANE:
        return {.30f, 0, 1.2f};
      case SX_DEATH:
      case SX_CLEAR:
      case SX_PA:
      case SX_MARCY:
        return {0,0,4};
      case SX_GASP:
      case SX_BITE:
      case SX_RACK:
      case SX_MAGIN:
      case SX_HEADPOP:
        return {0, 0, 2};
      case SX_CASING1:
      case SX_CASING2:
      case SX_CASING3:
      case SX_SHELLCASE:
      case SX_DROP:
      case SX_JOINT:
      case SX_DRIP:
      case SX_RAT:
      case SX_SHUFFLE:
        return {0, 0, .3f};
      default:
        return {0, 0, 1};
    }
  }
  // Start a one-shot. If every voice is busy the one that matters least is replaced: the nearly finished, the quiet and the crumbs go first. Its last sample
  // fades out instead of clicking. A new sound that matters less than all of them is left out.
  void spawn(int t, float vol, float pan, float pitch, int wait = 0, int var = -1, float dull = 0, bool near = false, float wet = .20f) {
    if (t < 0 || t >= SX_N || vol < .004f || !up[t].load(std::memory_order_acquire) || bank[t].empty()) return;
    const Wave &w = bank[t][var >= 0 ? var % bank[t].size() : (turn[t] = (turn[t] + 1 + (nz() > .3f)) % (int)bank[t].size())];
    const bool burst=t==SX_SMG || t==SX_SMG9;
    const bool report=burst || t==SX_SHOT || t==SX_PISTOL9 || t==SX_PUMP ||
                      t==SX_LAUNCH || t==SX_ROCKET || t==SX_RAILSHOT;
    // Keep rapid fire within its own budget. Coalesce remote bursts first.
    if (report) {
      Voice *oldest=nullptr;
      int count=0;
      for(auto &v:vs) if(v.d && v.report && v.near==near) {
        ++count;
        if(!oldest || v.pos>oldest->pos) oldest=&v;
      }
      if(oldest && count>=(near?7:13)) {
        if(!near && oldest->pos<740 && vol<oldest->gl+oldest->gr) return;
        popL+=oldest->last*oldest->gl;
        popR+=oldest->last*oldest->gr;
        oldest->d=nullptr;
      }
      if(!near) { dull=std::max(.105f,dull); vol*=.89f; }
      wet*=near?(burst?.48f:.83f):1.14f;
    }
    const Trait tr = trait(t);
    if (t == SX_PA || t == SX_CHATTER)  // Replace obsolete PA or patrol messages cleanly.
      for (auto &v : vs)
        for (const Wave &q : bank[t])
          if (v.d == q.data()) popL += v.last * v.gl, popR += v.last * v.gr, v.d = nullptr;
    Voice *b = nullptr;
    float least = 1e9f;
    for (auto &v : vs) {
      if (!v.d) {
        b = &v;
        break;
      }
      const float left = 1 - v.pos / std::max(1, v.n), worth = v.rank * (.15f + left) * (.10f + v.gl + v.gr);
      if (worth < least) least = worth, b = &v;
    }
    if (b->d) {
      if (least > tr.rank * 1.15f * (.10f + 2 * vol)) return;
      popL += b->last * b->gl;
      popR += b->last * b->gr;
    }
    if (vol > .3f) punch = std::max(punch, sat(vol * tr.punch));  // the rest of the world steps back for a moment
    *b = Voice();
    b->d = w.data();
    b->n = (int)w.size() - 1;
    b->step = clampf(pitch, .2f, 3);
    b->wait = wait;
    b->gl = vol * (pan > 0 ? 1 - .75f * pan : 1);
    b->gr = vol * (pan < 0 ? 1 + .75f * pan : 1);
    b->a = 1 - .95f * sqrtf(sat(dull));
    b->near = near;
    b->report = report;
    b->automatic = burst;
    // Short, decorrelated hardware and reflection taps share the source voice.
    if (report && near) b->width=burst?.083f:.135f;
    if (near && (t==SX_RACK || t==SX_SLIDE || t==SX_SHELLIN)) b->width=.085f;
    b->tied = t == SX_RAILCHARGE;
    b->broadcast = (t==SX_PA || t==SX_MARCY || t==SX_CHATTER);
    b->notice=t==SX_PA || t==SX_MARCY;
    if(b->broadcast)b->step=1;
    b->echo = tr.echo*(report && burst?.47f:1.f);
    b->rank = tr.rank;
    b->wet = wet;
    b->slow = std::max(.1f, in.slow);
  }
  // Sound of urethane on each surface: three noise bands (Hz, gain), loose grit, and the seams that go by underneath.
  struct Ground6 {
    float f0, a0, f1, a1, f2, a2, grit, seam, hit, tone;
  };
  static const Ground6 &under(int i) {
    static const Ground6 t[6] = {{165, .62f, 700, .80f, 2300, .40f, .55f, 0, 0, 1},
                                 {120, .66f, 480, .46f, 1800, .13f, .12f, 1.52f, 1.35f, 1},
                                 {140, .66f, 640, .60f, 2200, .26f, .30f, .285f, .62f, 1.35f},
                                 {96, 1.35f, 290, .80f, 1300, .10f, .06f, 1.22f, .45f, .72f},
                                 {240, .50f, 1250, .60f, 4100, .34f, .15f, 0, 0, 1},
                                 {150, .60f, 820, .80f, 2500, .42f, .60f, .215f, .36f, 1.2f}};
    return t[i];
  }

  void render(float *L, float *Rr, int n);
  // Controls move once per chunk; every gain is ramped across it so nothing steps.
  float wl[CH], wr[CH], nl[CH], nr[CH], send[CH],
      ech[CH];  // the world outside, the listener's own place, what goes to the reverb and to the echo between the houses
  void add(const float *x, int n, float g0, float g1, float pan, float rev, float *l, float *r) {
    const float a = pan > 0 ? 1 - .75f * pan : 1, b = pan < 0 ? 1 + .75f * pan : 1, d = (g1 - g0) / n;
    for (int i = 0; i < n; i++) {
      float s = x[i] * (g0 + d * (i + 1));
      l[i] += s * a;
      r[i] += s * b;
      send[i] += s * rev;
    }
  }
  void chunk(float *L, float *Rr, int n);
  enum { AHEAD = 60 };
  float lh[2][4] = {}, limG[AHEAD] = {}, limL[128] = {}, limR[128] = {}, limSum = 0, limLong = 0, loud = 1;
  uint32_t limW = 0;
  int limAt = 0, limHold = 0;

  template <class E> void board(int n, E &ease);
  template <class E> void places(int n, E &ease);
  template <class E> void air(int n, E &ease);
  float roofHit = 0;
  void copter(float *x, int n);
  void chance(float dt);
  void vehicles(int n);
  template <class E> void tunes(int n, E &ease);
  void shots(int n);
};

} // namespace HAL
