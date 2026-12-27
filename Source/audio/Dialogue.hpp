#pragma once
#include "audio/Signal.hpp"
namespace HAL {
// ---- recorded voices: WAV files beside the game, played at their own moments ----
struct Wav {
  std::vector<float> d;  // mono mixdown at 44.1 kHz
  int rate = 0;
  bool ok = false;
  static uint32_t le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
  static uint16_t le16(const unsigned char *p) { return p[0] | (uint16_t)p[1] << 8; }
  bool load(const char *encoded) {
    std::vector<unsigned char> b;
    unsigned bitsLeft=0, buf=0;
    for (const unsigned char *p=(const unsigned char*)encoded; *p && *p!='='; ++p) {
      unsigned digit=*p>='a'&&*p<='z'?*p-'a'+26 : *p>='A'&&*p<='Z'?*p-'A' :
                     *p>='0'&&*p<='9'?*p-'0'+52 : *p=='+'?62:63;
      buf=(buf<<6)|digit;
      bitsLeft+=6;
      if(bitsLeft>=8){bitsLeft-=8;b.push_back((unsigned char)(buf>>bitsLeft));}
    }
    const size_t n=b.size();






    if (n < 12 || memcmp(b.data(), "RIFF", 4) || memcmp(b.data() + 8, "WAVE", 4)) return false;
    static const unsigned char cFmt[4] = {'f', 'm', 't', ' '}, cDat[4] = {'d', 'a', 't', 'a'};
    int fmtTag = 1, ch = 2, bits = 16;
    uint32_t sr = 0;
    size_t dp = 0, dn = 0, p = 12;
    while (p + 8 <= n) {
      const uint32_t id = le32(b.data() + p), sz = le32(b.data() + p + 4);
      p += 8;
      if (p + sz > n) break;
      if (id == le32(cFmt) && sz >= 16) {
        fmtTag = le16(b.data() + p);
        ch = le16(b.data() + p + 2);
        sr = le32(b.data() + p + 4);
        bits = le16(b.data() + p + 14);
      } else if (id == le32(cDat))
        dp = p, dn = sz;
      p += sz + (sz & 1);
    }
    if (!dn || !sr || ch < 1 || ch > 2) return false;
    const size_t per = bits / 8;
    if ((fmtTag != 1 && fmtTag != 3) || (bits != 8 && bits != 16 && bits != 24 && bits != 32)) return false;
    if (fmtTag == 3 && bits != 32) return false;
    std::vector<float> m(dn / (per * ch));
    for (size_t i = 0; i < m.size(); i++) {
      float s = 0;
      for (int c = 0; c < ch; c++) {
        const unsigned char *q = b.data() + dp + (i * ch + c) * per;
        float v = 0;
        if (fmtTag == 3)
          memcpy(&v, q, 4);
        else if (bits == 8)
          v = (q[0] - 128) / 128.f;
        else if (bits == 16)
          v = (float)(int16_t)le16(q) / 32768.f;
        else if (bits == 24) {
          int v24 = q[0] | q[1] << 8 | q[2] << 16;
          if (v24 & 0x800000) v24 |= ~0xFFFFFF;
          v = v24 / 8388608.f;
        } else
          v = (float)(int32_t)le32(q) / 2147483648.f;
        s += v;
      }
      m[i] = s / ch;
    }
    const double k = 44100.0 / sr;  // resample to the mixer's rate (44.1 kHz), linearly
    const size_t out = (size_t)(m.size() / k) + 1;
    d.resize(out);
    for (size_t i = 0; i < out; i++) {
      const double x = i * k;
      const size_t a = (size_t)x;
      const float f = (float)(x - a);
      d[i] = a + 1 < m.size() ? m[a] + (m[a + 1] - m[a]) * f : m[a];
    }
    rate = 44100;
    ok = !d.empty();
    return ok;
  }
};

// LAST CALL. Dialogue has its own dry centre channel. Clip pointers refer to
// immutable bank storage, retained until the audio device has stopped.
namespace LCVoice {
inline constexpr int defaultVolume = 90;

// One writer on the game thread, one reader on the audio thread. An odd
// revision denotes a command in progress. Never spin in the device callback.
inline std::atomic<uint32_t> revision{0};
inline std::atomic<const int16_t *> source{nullptr};
inline std::atomic<int> length{0}, percent{defaultVolume};
inline std::atomic<bool> manualPause{false}, menuPause{false};
inline std::atomic<uint64_t> cursor{0};  // ticket and source frame as a single snapshot

inline void pause(bool p) { manualPause.store(p); }
inline int volume() { return percent.load(); }
inline void volume(int v) { percent.store(std::max(0, std::min(v, 100))); }
inline uint32_t play(const int16_t *samples, int count) {
  if (!samples || count <= 0) { samples = nullptr; count = 0; }
  uint32_t id = revision.load() + 2;
  if (!id) id = 2;
  revision.store(id - 1);
  source.store(samples);
  length.store(count);
  revision.store(id);
  return samples ? id : 0;
}
inline void stop() { if (length.load()) play(nullptr, 0); }
inline bool playing(uint32_t id) {
  const uint64_t c = cursor.load();
  const int count = length.load();
  return id && id == revision.load() && count > 0 &&
         (uint32_t(c >> 32) != id || uint32_t(c) < uint32_t(count));
}
inline bool playing() { return playing(revision.load()); }
inline float position() {
  const uint64_t c = cursor.load();
  return uint32_t(c >> 32) == revision.load() ? uint32_t(c) / 24000.f : 0.f;
}

struct Channel {
  // 24,000 / 44,100 reduces to 80 / 147. Exact phase makes the cursor
  // independent of callback boundaries. Build a short windowed-sinc filter
  // once at construction, before the device opens.
  enum { STEP = 80, PHASES = 147, TAPS = 24, LEFT = TAPS / 2 - 1, FADE = 192 };
  float taps[PHASES][TAPS];
  Channel() {
    auto sinc = [](double x) { return x == 0 ? 1. : sin(x) / x; };
    for (int p = 0; p < PHASES; ++p) {
      double sum = 0;
      for (int k = 0; k < TAPS; ++k) {
        const double x = 3.141592653589793 * (k - LEFT - p / double(PHASES));
        sum += (taps[p][k] = float(sinc(.93 * x) * sinc(x / (TAPS / 2))));
      }
      for (float &v : taps[p]) v *= float(1. / (32768. * sum));
    }
  }
  struct Clip {
    const int16_t *pcm = nullptr;
    int count = 0;
    uint64_t phase = 0;
  } live, tail;
  uint32_t seen = 0;
  int attack = 0, release = 0;
  float gain = defaultVolume * .01f, duck = 0;

  float sample(Clip &clip, int envelope) const {
    const int first = int(clip.phase / PHASES) - LEFT;
    const float *row = taps[clip.phase % PHASES];
    float v = 0;
    if (first >= 0 && first <= clip.count - TAPS) {
      const int16_t *x = clip.pcm + first;
      for (int k = 0; k < TAPS; ++k) v += row[k] * x[k];
    } else {
      for (int k = 0; k < TAPS; ++k) {
        const int64_t i = int64_t(first) + k;
        if (i >= 0 && i < clip.count) v += row[k] * clip.pcm[i];
      }
    }
    const uint64_t end = uint64_t(clip.count) * PHASES;
    const float t = float(std::min<uint64_t>(envelope, (end - clip.phase) / STEP)) / FADE;
    clip.phase += STEP;
    if (clip.phase >= end) clip.pcm = nullptr;
    return v * t * t * (3.f - 2.f * t);
  }

  // Audio thread only. A pause releases a copy of the outgoing line, keeping
  // its real cursor stationary. A skip makes the same short transition even
  // when several new commands arrive inside the release window.
  void mix(float *wl, float *wr, float *nl, float *nr, int n) {
    const bool held = menuPause.load() || manualPause.load();
    const uint32_t id = revision.load();
    Clip next;
    bool changed = false;
    if (!(id & 1) && id != seen) {
      next.pcm = source.load();
      next.count = length.load();
      changed = revision.load() == id;
    }
    if ((changed || held) && live.pcm && attack) {
      tail = live;
      release = attack;
      attack = 0;
    }
    if (changed) {
      live = next;
      attack = 0;
      seen = id;
    }
    const float level = percent.load() * .01f;
    if (!release && !duck && (held || !live.pcm)) { gain = level; return; }
    const bool advance = live.pcm && !held;
    const float depth = .625f * std::min(1.f, level * 1.6f);
    for (int i = 0; i < n; ++i) {
      float speech = 0;
      if (release) {
        speech = sample(tail, release--);
        if (!tail.pcm) release = 0;
      } else if (live.pcm && !held) {
        if (attack < FADE) ++attack;
        speech = sample(live, attack);
      }
      // Hold across syllables. Ease the city back up after a line, and
      // leave it at full strength when the player mutes dialogue.
      const float target = (live.pcm && !held) || release ? depth : 0.f;
      duck += (target - duck) * (target > duck ? .00185f : .000092f);
      gain += (level - gain) * .003f;
      nl[i] = (1.f - duck) * (wl[i] + nl[i]) + speech * gain;
      nr[i] = (1.f - duck) * (wr[i] + nr[i]) + speech * gain;
      wl[i] = wr[i] = 0;
    }
    if (duck < .000001f) duck = 0;
    if (fabsf(level - gain) < .00002f) gain = level;
    if (advance) cursor.store((uint64_t(seen) << 32) | (live.phase / PHASES));
  }
};
// The score has its own cursor. Follow actual output samples, using the
// game timeline to seek only after a skip or a long interruption.
inline std::atomic<const int16_t*> reel{nullptr};
inline std::atomic<int> reelEnd{0},reelAt{-1};
struct Overture {
  double head=0;
  float mixIn=0, gain=0, last=0;
  int wanted=-1;
  void render(float* wl,float* wr,float* nl,float* nr,int n,bool musicOn){
    const int dest=reelAt.load();
    if(dest<0&&mixIn==0)return;
    const auto *pcm=reel.load();
    int end=reelEnd.load()-1;
    if(!pcm||end<1)return;
    bool held=manualPause.load()||menuPause.load();
    // A held frame can be an I/O stall during a camera cut. Don't
    // restart the cue every audio callback while the frame is loading.
    if(dest>=0&&dest!=wanted&&(wanted<0||fabs(head-dest)>12000))head=dest;
    wanted=dest;
    for(int i=0;i<n;++i){
      mixIn+=((dest>=0?.87f:0.f)-mixIn)*.00072f;
      gain+=((musicOn&&!held&&dest>=0?1.f:0.f)-gain)*.002f;
      int j=int(head);float sample=0;
      if(j>=0&&j<end){
        sample=(pcm[j]+float(head-j)*(pcm[j+1]-pcm[j]))/32768.f;
        if(!held)head+=80./147.;
      }
      last+=(sample*gain-last)*.64f;
      wl[i]*=1-mixIn;wr[i]*=1-mixIn;
      nl[i]=nl[i]*(1-mixIn)+last;nr[i]=nr[i]*(1-mixIn)+last;
    }
    if(mixIn<.00001f&&dest<0){mixIn=gain=last=0;}
  }
};


} // namespace LCVoice


} // namespace HAL
