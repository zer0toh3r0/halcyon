#pragma once
#include "halcyon/Core.hpp"
#include "halcyon/FloatMode.hpp"
namespace HAL {
// ============================================================================
//  8. AUDIO
//     The mixer combines sampled and synthetic sounds. One-shots, voices and the 48-bar
//     boom-bap tape are rendered into memory by worker threads at start-up;
//     engines, tyres, sirens, wheels, grinds, water, weather and the city are
//     generated live in the Core Audio callback, which never locks, allocates
//     or does unbounded work. The radio stations are played by a small studio
//     on a thread of its own, a bar ahead of what is heard.
// ============================================================================

enum Sfx {
  SX_POP,
  SX_LAND,
  SX_CATCH,
  SX_PUSH,
  SX_CLANK,
  SX_SCRAPE,
  SX_BAIL,
  SX_SPLASH,
  SX_CHEER,
  SX_HORN,
  SX_WHOOSH,
  SX_TAPE,
  SX_FLUTTER,
  SX_BANK,
  SX_CURB,
  SX_SHOUT,
  SX_OOH,
  SX_JOINT,
  SX_DROP,
  SX_CRASH,
  SX_THUD,
  SX_SCRAPE_CAR,
  SX_GLASS,
  SX_BOOM,
  SX_SHOT,
  SX_SMG,
  SX_PUNCH,
  SX_SWING,
  SX_DOOR,
  SX_START,
  SX_SHIFT,
  SX_SKID,
  SX_CASH,
  SX_STAR,
  SX_RICO,
  SX_RELOAD,
  SX_BELL,
  SX_CLICK,
  SX_SCREAM,
  SX_STEP,
  SX_STEP_SOFT,
  SX_STEP_METAL,
  SX_STEP_WOOD,
  SX_STEP_WET,
  SX_STROKE,
  SX_DEBRIS,
  SX_AIRBRAKE,
  SX_BACKFIRE,
  SX_WHISTLE,
  SX_TAXI,
  SX_GULL,
  SX_PIGEON,
  SX_BIRD,
  SX_FERRY,
  SX_JACKHAMMER,
  SX_HAMMER,
  SX_SAW,
  SX_THUNDER,
  SX_BARK,
  SX_PAGER,
  SX_PASSED,
  SX_FAILED,
  SX_CHECKPOINT,
  SX_SPRAY,
  SX_BLOWER,
  SX_BLOWOUT,
  SX_CHATTER,
  SX_SHUTTER,
  SX_PHONE,
  SX_ROCKET,
  SX_RUBBLE,
  SX_GROAN,
  SX_PULL,
  SX_CHIP,
  SX_SPLINTER,
  // below the streets (03_sounds.inc). Variants inside each one turn by themselves
  SX_PISTOL9, SX_SMG9, SX_PUMP, SX_RACK, SX_SHELLIN, SX_MAGOUT, SX_MAGIN, SX_SLIDE, SX_DRYFIRE, SX_LAUNCH, SX_ROCKETBANG, SX_RAILCHARGE, SX_RAILSHOT, SX_ARC,
  SX_SAWBITE, SX_SAWSTONE, SX_SAWSTART, SX_BATFLESH, SX_BATSTONE, SX_CASING1, SX_CASING2, SX_CASING3, SX_SHELLCASE, SX_TILE1, SX_TILE2, SX_TILE3, SX_TILE4,
  SX_TILES, SX_GLASSPANE, SX_LAMPPOP, SX_METALHIT1, SX_METALHIT2, SX_METALHIT3, SX_RICO1, SX_RICO2, SX_RICO3, SX_FLESH1, SX_FLESH2, SX_FLESH3, SX_HEADPOP,
  SX_SPLAT, SX_GIB, SX_BONE, SX_GROAN1, SX_GROAN2, SX_GROAN3, SX_GROAN4, SX_GROAN5, SX_GROAN6, SX_SNARL1, SX_SNARL2, SX_SNARL3, SX_SNARL4, SX_SCREECH,
  SX_YELL, SX_BITE, SX_SPIT, SX_ACID, SX_SWELL, SX_BOSS, SX_CHIME, SX_DOORS, SX_BRAKES, SX_TRAINHIT, SX_BUZZ, SX_BUY, SX_NOPE, SX_WAVE, SX_CLEAR, SX_HEART,
  SX_DEATH, SX_GASP, SX_PA, SX_DRIP, SX_RAT, SX_SHUFFLE, SX_STEP_TILE, SX_LANDTILE, SX_TRAINHORN, SX_RAILJOINT, SX_KIT, SX_LIMB, SX_HIT, SX_KILL, SX_HEADSHOT, SX_RADIO, SX_MARCY,
  SX_WARDEN_START, SX_WARDEN_FIRE, SX_WATCH_LOCK, SX_GLASS_ARC, SX_GLASS_COIL, SX_GLASS_EDGE, SX_KESTREL_RAMP, SX_WARDEN_STOP, SX_ARC_BEGIN, SX_COIL_BEGIN, SX_WATCH_IDLE, SX_JET_WASH,
  // Livewire hardware. Keep the six socket signatures in clinic order.
  SX_TRACE_LINK, SX_CLOCK_LINK, SX_EDGE_LINK, SX_TENDON_LINK, SX_WEAVE_LINK, SX_SINK_LINK,
  SX_LINK_ARM, SX_LINK_ON, SX_LINK_OFF, SX_LINK_DENY, SX_BUS_TRIP, SX_BUS_RESET,
  SX_TRACE_IN, SX_TRACE_OUT, SX_CLOCK_IN, SX_CLOCK_OUT, SX_SPRING, SX_DEFLECT, SX_VENT,
  SX_EDGE_OUT, SX_EDGE_IN, SX_EDGE_CUT, SX_EDGE_RISE, SX_EDGE_BODY, SX_EDGE_SOLID,
  SX_N
};

struct Svf {  // state-variable filter, stable while its cutoff moves
  float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
  Svf &set(float f, float q, float sr = 44100) {
    float g = tanf(PI * std::min(f, sr * .45f) / sr);
    k = 1 / q;
    a1 = 1 / (1 + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
    return *this;
  }
  float bp(float x) {
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1;
    s2 = 2 * v2 - s2;
    return v1 * k;
  }
  float lp(float x) {
    bp(x);
    return s2;
  }
  float hp(float x) {
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1;
    s2 = 2 * v2 - s2;
    return x - k * v1 - v2;
  }
};
struct Hiss {
  uint32_t s;
  explicit Hiss(uint32_t q = 12345) : s(q) {}
  float operator()() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (int32_t)s * 4.6566e-10f;
  }
};
inline float osc(float cycles) {
  float x = cycles - floorf(cycles + .5f);
  float y = x * (8 - 16 * fabsf(x));
  return y * (.775f + .225f * fabsf(y));
}  // sine of a phase in turns
typedef std::vector<float> Wave;

// City foley and voices. PCM16 with frame counts, in front of the campaign
// payload. The audio thread only sees immutable, native-rate floating samples.
#include "career/Voice.hpp"
namespace NightBand {
  struct Clip {std::vector<int16_t> pcm;};
  inline Clip takes[69];
  inline bool load(FILE *f,long long after){
    struct End {char id[8]; uint32_t bytes,n;} tail{};
    if(after<16||_fseeki64(f,after-16,SEEK_SET)||fread(&tail,16,1,f)!=1||memcmp(tail.id,"HCPD0001",8)
       ||tail.n!=std::size(takes)||tail.bytes>18000000||after<16+tail.bytes||_fseeki64(f,after-16-tail.bytes,SEEK_SET))return false;
    for(auto &c:takes){
      uint32_t n=0;if(fread(&n,4,1,f)!=1||n<4800||n>24000*7||_ftelli64(f)+2*n>after-16)return false;
      c.pcm.resize(n);if(fread(c.pcm.data(),2,n,f)!=n)return false;
      if(*std::max_element(c.pcm.begin(),c.pcm.end())<600)return false;
    }
    return _ftelli64(f)==after-16 && (after==16+tail.bytes||CareerVoice::load(f,after-16-tail.bytes));
  }
}
namespace RaceVoice {
inline std::vector<int16_t> pcm;
inline bool load(FILE *f,long long after) {
  struct Tail{char magic[8]; uint32_t size,count;} h{};
  if(after<16||_fseeki64(f,after-16,SEEK_SET)||fread(&h,16,1,f)!=1||
     memcmp(h.magic,"ULRACE01",8)||h.count!=108||h.size<4800000||h.size>48000000||
     (h.size&1)||after<16+h.size||_fseeki64(f,after-16-h.size,SEEK_SET))return false;
  pcm.resize(h.size/2);
  return fread(pcm.data(),1,h.size,f)==h.size&&NightBand::load(f,after-16-h.size);
}
}
namespace DistrictAudio {
enum ClipOffset { Platform=0, Dispatch=16, Street=24, Alarm=44, Hail=52, Patrol=54, Infected=60, Crowd=65, Walla=69, Host=73, Caller=86, Network=94, Bark=109, Sole=111, Count=121 };
inline std::array<Wave,Count> takes;
inline bool load(FILE *f, long long storyStart) {
  struct Footer { char magic[8]; uint32_t bytes,count; } h{};
  const auto end=storyStart-(long long)sizeof h;
  if(end<0 || _fseeki64(f,end,SEEK_SET) || fread(&h,sizeof h,1,f)!=1 ||
     memcmp(h.magic,"HALPA001",8) || h.count!=Count || h.bytes>end ||
     h.bytes>64u*1024*1024 || _fseeki64(f,end-h.bytes,SEEK_SET))return false;
  std::vector<int16_t> pcm;
  for(auto &clip:takes){
    uint32_t n=0;
    if(fread(&n,4,1,f)!=1 || n<2205 || n>20*44100 || _ftelli64(f)+2*n>end)return false;
    pcm.resize(n);
    if(fread(pcm.data(),2,n,f)!=n)return false;
    clip.resize(n);
    int peak=0;
    for(size_t i=0;i<n;++i){
      peak=std::max(peak,std::abs((int)pcm[i]));
      clip[i]=pcm[i]*(1.f/32768.f);
    }
    if(peak<256 || peak>=32767)return false;
  }
  return _ftelli64(f)==end&&RaceVoice::load(f,end-h.bytes);
}
inline const Wave& sound(int i){return takes.at(i);}
inline float duration(int i){return sound(i).size()/44100.f;}
}


// ---- a small two-stroke, bang by bang ----
// The chain saw, both the one that runs in the mixer and the one that is being started. Every turn of the crank is an event of its own: how full the cylinder was, when it went
// off, how fast the port opened. The muffler, the tank and the bar are resonances that stay where they are whatever the revs do; that, and that no two bangs are alike, is
// the difference between an engine and a buzzer.
struct TwoStroke {
  static constexpr float SR = 44100;
  enum { PIPE = 128 };
  float crank = 0, spark = 1;  // crank: turned by hand, so many turns a second. spark: how many of the turns get one
  float hz = 0;                // turns a second
  Svf box[4], steel[3], inlet, hiss, teeth, meat;
  float left = 1, full = 1, burble = 1, port = 0, open_ = 0, rise = .8f, jet = 0, slow_ = 0, back = 0, pipe[PIPE] = {};
  float gulp = 0, gulpIn = 0, gulpAt = 0, knock = 0, knockIn = 0, knockAt = 0, link = 0, bite = 0, dull = 0, lug = 0, lugTo = 0, lugT = 0, drift = 0;
  int odd = 0, run = 0, tooth = 0, w = 0;
  TwoStroke() {
    box[0].set(185, .8f), box[1].set(410, .9f), box[2].set(1010, 1.3f), box[3].set(2700, .8f);
    steel[0].set(1870, 14), steel[1].set(3140, 17), steel[2].set(4730, 15);  // clutch bell, bar, cooling fins
    inlet.set(430, 1.6f), hiss.set(5200, .5f), teeth.set(3600, .6f), meat.set(1500, .5f);
  }
  // rev 0..1: the throttle. load 0..1: how hard it cuts. nz: whose noise it uses
  void play(float *x, int n, float rev, float load, float slow, Hiss &nz) {
    auto uni = [&] { return .5f + .5f * nz(); };
    const float dt = n / SR, want = crank > 0 ? crank : (28 + 138 * rev) * (1 - .22f * load);
    if (hz <= 0 || crank > 0) hz = want;
    hz += (want - hz) * (1 - expf(-dt * (want > hz ? 14 : 6)));  // a flywheel: it takes the throttle quickly and gives it back slowly
    const float race = sat((rev - .55f) * 4) * (1 - sat(load * 3));
    if ((lugT -= dt) < 0) lugT = .04f + .30f * uni() * uni(), lugTo = -.110f * uni() * uni() * load + .032f * nz() * race;  // the chain grabs, the revs drop, it eats its way free; with nothing to grab they hunt, for a revving saw held on one straight note is a drone
    lug += (lugTo - lug) * (1 - expf(-dt * (lugTo < lug ? 30 : 7)));
    drift += (nz() * .45f - drift) * (1 - expf(-dt * 2.5f));  // and no governor holds it to the hair
    const float f = hz * (1 + lug + drift), open = sat((f - 45) / 120), idle = 1 - sat((f - 55) / 45), chain = sat((f - 75) / 50);
    const float fall = expf(-1 / (SR * lerpM(.0027f, .0010f, open))), tear = expf(-1 / (SR * lerpM(.0070f, .0021f, open))), blunt = expf(-1 / (SR * .0007f)), turn = SR / std::max(4.f, f * slow), step = 7 / turn;
    const float loud = .58f * (1 + .66f * idle - .22f * load - .10f * race), out = 1.4f * (1.06f + .16f * idle - .12f * race + .20f * load), wind = .24f + .38f * open, floor_ = .06f * sat(f / 45);
    const float low = lerpM(1.25f, .85f, open), high = lerpM(1, 1.25f, open);  // racing, it rasps more than it hums
    for (int i = 0; i < n; i++) {
      if (--left <= 0) {
        // One that did not fire is full of fresh mixture for the next turn; one that did has its own smoke in it. Idling, that makes it limp; racing with nothing to cut, it burbles.
        if (run-- <= 0) run = 2 + (int)(uni() * 14), burble = uni() < .24f ? .1f : .5f + .5f * uni();
        float k;
        if (uni() < .16f * idle + (odd ? .62f * idle + .9f * race * burble : 0))
          k = lerpM(.10f + .25f * uni(), 1 - .8f * burble, race), odd = 0;
        else
          k = lerpM(lerpM(.86f, 1.12f, uni()) * (odd ? .94f : 1.08f), 1 + .17f * nz(), (1 - idle) * (1 - race)), odd = 1;
        if (uni() > spark) k = .07f;  // only squeezed and let go again
        full = k;
        left += turn * (1 + (.030f * idle + .012f + .01f * race) * nz() - .035f * (k - .8f));
        if (left < 40) left = 40;
        open_ += k * (1 + (.3f - 5 * lug) * load);
        rise = expf(-1 / (SR * (.00009f + .00022f * uni())));  // the piston uncovers the port a little differently each time
        jet = std::max(jet, k * (.8f + .4f * uni()));
        gulpAt = turn * (.46f + .05f * nz());
        if (uni() < .35f + .3f * idle) knockAt = (.0008f + .006f * uni()) * SR, knockIn = (.3f + .9f * uni() * uni()) * (.35f + .65f * idle);  // the clutch shoes and the slack chain, right after it
      }
      if (knockAt > 0 && --knockAt <= 0) knock += knockIn;
      if (gulpAt > 0 && --gulpAt <= 0) gulpIn = .7f + .3f * uni();
      const float a = nz(), b = nz();
      // the port: the pressure is there within a quarter of a millisecond and gone after one or two, and the gas tears as long as it is fast
      open_ *= rise;
      port = port * fall + open_ * (1 - rise);
      jet *= tear;
      const float gas = port * 2.4f + a * (floor_ + jet * wind + port * .9f);
      slow_ += (gas - slow_) * .055f;
      // the muffler sends part of it back upside down
      back += (pipe[(w - 43) & (PIPE - 1)] * .38f + pipe[(w - 101) & (PIPE - 1)] * .12f - back) * .5f;
      const float ex = pipe[w++ & (PIPE - 1)] = gas * .25f + (gas - slow_) * 2.4f - back;  // what leaves a small hole is heard by its changes
      // the carburettor gulps half a turn later
      gulp += (gulpIn - gulp) * .06f;
      gulpIn *= .985f;
      // the chain: seven links a turn over a sprocket that is not quite round
      link += step;
      if (link >= 1) {
        static const float gear[] = {1, .55f, .8f, 1.1f, .6f, .95f, .7f};
        link -= 1, tooth = tooth == 6 ? 0 : tooth + 1, bite = gear[tooth] * (.5f + uni()) * chain;
      }
      bite *= blunt;
      knock *= .955f;
      const float rat = b * (bite * 2.8f + knock * 6.2f);
      const float y = (ex * .45f + box[2].bp(ex) * 1.1f + box[3].bp(ex) * .75f) * high + box[0].bp(gas) * low + box[1].bp(gas) * 1.05f + inlet.bp(gulp * (1.6f + .9f * b)) * .55f +
                      (steel[0].bp(rat) + steel[1].bp(rat) + steel[2].bp(rat)) * 1.1f + teeth.bp(rat) * .8f + hiss.bp(b) * (floor_ + .05f * chain) + meat.bp(a) * load * .5f * (.4f + bite);
      dull += (tanhf((y + .06f * y * y) * loud) - dull) * .6f;  // an ear that is too close, and a housing that keeps the finest hiss to itself
      x[i] = out * dull;
    }
  }
};

inline constexpr float BRAKE_T = 5.4f;
// What the band below plays on. Machines, a break that was sampled once too often, and a guitar through something broken.
enum KitHit { KT_KICK, KT_KICK2, KT_SNARE, KT_SNARE2, KT_GHOST, KT_HAT, KT_OPEN, KT_CRASH, KT_ANVIL, KT_PIPE, KT_TOM, KT_CHUG, KT_CHUG5, KT_RING, KT_CHOIR, KT_RISE, KT_SUB, KT_SIREN, KT_STAB, KT_N };

inline constexpr int voicesPerSet = 10;
inline constexpr float tapeRate = 29400.f;
std::vector<Wave> makeEffects(int kind);
Wave makeTape();

} // namespace HAL
