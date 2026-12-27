// ============================================================================
//  8. AUDIO
//     Every sound is synthesised by this file. One-shots, voices and the 48-bar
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
static float osc(float cycles) {
  float x = cycles - floorf(cycles + .5f);
  float y = x * (8 - 16 * fabsf(x));
  return y * (.775f + .225f * fabsf(y));
}  // sine of a phase in turns
typedef std::vector<float> Wave;

// The tails of echoes and filters end in numbers too small to be quick; a thread that makes sound calls this first and has them count as nothing.
static void quickFloats() {
#if defined(__SSE__)
  __builtin_ia32_ldmxcsr(__builtin_ia32_stmxcsr() | 0x8040);
#endif
}
// ---- one-shots, rendered once ----
struct Foley {
  static constexpr float SR = 44100;
  Hiss nz{777};
  Rng r{31};
  static Wave len(float s) { return Wave((size_t)(s * SR), 0.f); }
  static void level(Wave &w, float peak) {
    float m = 1e-6f;
    for (float v : w) m = std::max(m, fabsf(v));
    for (float &v : w) v *= peak / m;
    size_t n = w.size(), f = std::min<size_t>(n / 4, 900);
    for (size_t i = 0; i < f; i++) w[n - 1 - i] *= (float)i / f;
  }
  void mode(Wave &w, float at, float f, float decay, float amp) {
    // a dying sine by recursion: y[n] = 2 k cos(a) y[n-1] - k k y[n-2]
    const float a = TAU * f / SR, k = expf(-decay / SR), c = 2 * k * cosf(a), d = k * k;
    float y1 = -sinf(a) / k, y2 = -sinf(2 * a) / d;
    const size_t i0 = (size_t)(at * SR), n = std::min(w.size(), i0 + (size_t)std::min(6.9f / decay * SR, 1e8f));
    for (size_t i = i0; i < n; i++) {
      const float y = c * y1 - d * y2;
      y2 = y1;
      y1 = y;
      w[i] += y * amp * (i - i0 < 12 ? std::min(1.f, (i - i0) * (4000 / SR)) : 1.f);
    }
  }
  void burst(Wave &w, float at, float f, float q, float decay, float amp, float attack = .0004f) {
    Svf s;
    s.set(f, q);
    const float k = expf(-decay / SR), up = 1 / (attack * SR), g = amp * sqrtf(q + .5f) * 1.6f;
    float d = 1;
    const size_t i0 = (size_t)(at * SR);
    for (size_t i = i0; i < w.size(); i++, d *= k) {
      const float a = (i - i0) * up;
      if (a > 1 && d < .001f) break;
      w[i] += s.bp(nz()) * d * std::min(1.f, a) * g;
    }
  }
  void deck(Wave &w, float at, float amp, float p) {
    static const float f[] = {212, 431, 742, 1185, 1710, 2480}, a[] = {.55f, .60f, .5f, .34f, .22f, .12f}, d[] = {42, 52, 70, 95, 130, 180};
    for (int i = 0; i < 6; i++) mode(w, at, f[i] * p, d[i], a[i] * amp);
  }  // seven plies of maple, struck
  // Fragment impacts are finite noise grains. Every contact excites fresh noise
  // with independent, low-Q filters. No oscillators, tuned partials or shared
  // filter memory. The final window bounds each grain, including the filter tail.
  void particle(Wave &w, float at, float colour, float amp, float ms) {
    if (at < 0 || amp == 0) return;
    const size_t start=size_t(at*SR);
    if(start>=w.size())return;
    const size_t count=std::min(w.size()-start, size_t(std::clamp(ms,1.05f,5.95f)*(.001f*SR)));
    if(count<4)return;
    const float cutoff=std::clamp(colour,370.f,5650.f);
    Svf texture,soft;
    texture.set(cutoff,.54f);
    soft.set(std::min(7400.f,2600.f+cutoff*1.07f),.58f);
    const float gain=amp*std::min(5.8f,1.98f*sqrtf(3300.f/cutoff));
    const float polarity=nz()<0?-1.f:1.f;
    for(size_t i=0;i<count;i++){
      const float k=1.f-float(i)/float(count-1);
      const float envelope=std::min(1.f,.34f*i)*k*k*(.38f+.62f*k);
      const float grit=nz()+(i==1?1.24f*polarity:0.f);
      w[start+i]+=gain*envelope*soft.lp(texture.bp(grit));
    }
  }
  void hardware(Wave &w,float at,float amp,float p,float size){
    particle(w,at,820*p,amp,5.4f*size);
    particle(w,at+.0008f,2520*p,amp*.68f,3.8f*size);
    particle(w,at+r.r(.004f,.009f),1460*p,amp*.34f,3.4f*size);
  }

  // A person: glottal pulses with breath, pushed through four formants that glide between two or three vowels.
  struct Vowel {
    float f1, f2, f3;
  };
  enum { V_A, V_E, V_I, V_O, V_U, V_AE };
  void voice(Wave &w, float at, float dur, float f0, float f1, std::initializer_list<int> vow, float size, float amp, float breath, float hStart = 0) {
    static const Vowel V[] = {{790, 1230, 2550}, {540, 1850, 2500}, {310, 2250, 3000}, {500, 900, 2450}, {340, 830, 2300}, {700, 1650, 2450}};
    const int *v = vow.begin();
    int nv = (int)vow.size();
    Svf F[4];
    float ph = r.f(), prev = 0, vib = r.r(4.5f, 6.2f), vp = r.f(), jit = 0;
    size_t i0 = (size_t)(at * SR), n = (size_t)(dur * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      float u = (float)i / n, t = i / SR;
      if (i % 32 == 0) {
        float x = std::min(u * 1.7f, 1.f) * (nv - 1);
        int a = std::min((int)x, std::max(0, nv - 2)), b = std::min(a + 1, nv - 1);
        float k = smooth(0, 1, x - a);
        F[0].set(lerpM(V[v[a]].f1, V[v[b]].f1, k) * size, 6);
        F[1].set(lerpM(V[v[a]].f2, V[v[b]].f2, k) * size, 9);
        F[2].set(lerpM(V[v[a]].f3, V[v[b]].f3, k) * size, 10);
        F[3].set(3500 * size, 8);
        jit = .97f * jit + .012f * nz();
      }
      float f = lerpM(f0, f1, u) * (1 + .10f * sinf(PI * std::min(u * 1.4f, 1.f))) * (1 + .013f * osc(vp + t * vib) + jit);
      ph += f / SR;
      ph -= floorf(ph);
      float g = ph < .42f ? .5f - .5f * cosf(PI * ph / .42f) : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f) : 0;
      float src = (g - prev) * SR / f * .16f;
      prev = g;
      float voiced = smooth(hStart * .5f, hStart + .02f, t);
      src = src * voiced + nz() * (breath + .5f * (1 - voiced) * (hStart > 0)) * (.4f + .6f * g);
      float e = smooth(0, .045f, t) * smooth(1, .62f, u);
      w[i0 + i] += (F[0].bp(src) + .62f * F[1].bp(src) + .34f * F[2].bp(src) + .20f * F[3].bp(src)) * e * amp;
    }
  }
  static void room(Wave &w, float amt) {
    static const int D[] = {1013, 1637, 2309, 3221};
    for (int k = 0; k < 4; k++)
      for (size_t i = w.size() - 1; i >= (size_t)D[k]; i--) w[i] += w[i - D[k]] * amt * (1 - k * .18f);
  }

  std::vector<Wave> make(int kind) {
    std::vector<Wave> out;
    auto add = [&](Wave w, float pk) {
      level(w, pk);
      out.push_back(std::move(w));
    };
    switch (kind) {
      case SX_POP:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.26f);
          burst(w, 0, 4300 + v * 400, .6f, 420, 1.9f, .0002f);
          burst(w, .0005f, 1900, .8f, 210, .9f);
          deck(w, 0, 1.0f, 1.55f + v * .05f);
          mode(w, 0, 131, 42, .55f);
          burst(w, .028f + v * .004f, 900, .8f, 60, .07f, .01f);
          add(w, .95f);
        }
        break;
      case SX_LAND:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.36f);
          float g = .014f + v * .006f;
          for (int k = 0; k < 2; k++) {
            float a = k * g, m = k ? .8f : 1;
            mode(w, a, 88 + k * 9, 26, .85f * m);
            mode(w, a, 146, 34, .5f * m);
            burst(w, a, 2300 + k * 500, .6f, 190, 1.5f * m, .0002f);
            burst(w, a, 620, .8f, 80, .35f * m);
            deck(w, a, .42f * m, .86f + k * .07f);
          }
          for (int k = 0; k < 4; k++) mode(w, .05f + k * .021f + v * .003f, 3100 + k * 270, 120, .035f / (1 + k));
          add(w, .95f);
        }
        break;
      case SX_CATCH:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.12f);
          burst(w, 0, 1100, .7f, 210, .6f);
          burst(w, .017f + v * .006f, 1300, .7f, 230, .45f);
          deck(w, 0, .28f, 1.1f);
          deck(w, .017f + v * .006f, .2f, 1.25f);
          add(w, .8f);
        }
        break;
      case SX_PUSH:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.24f);
          Svf a, b;
          float d = 0;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, u = t / .22f, e = smooth(0, .10f, u) * smooth(1, .35f, u);
            if (i % 32 == 0) {
              a.set(900 + 1300 * u + v * 90, .8f);
              b.set(3600, .7f);
            }
            if (nz() > .93f) d = nz();
            d *= .90f;
            float x = nz() * .55f + d * 1.6f;
            w[i] = (a.bp(x) + .35f * b.bp(x)) * e;
          }
          mode(w, .004f, 95, 60, .16f);
          add(w, .7f);
        }
        break;
      case SX_CLANK:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.62f);
          burst(w, 0, 4200, .6f, 420, .8f, .0002f);
          hardware(w, 0, 1, 1 + v * .06f, 1.1f);
          hardware(w, .023f + v * .006f, .55f, 1.09f - v * .04f, .8f);
          mode(w, 0, 118, 30, .5f);
          deck(w, 0, .3f, .95f);
          add(w, .9f);
        }
        break;
      case SX_SCRAPE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.40f);
          Svf a, b;
          float d = 0;
          a.set(820 + v * 120, .9f);
          b.set(2300, .8f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR;
            if (nz() > .90f) d = nz();
            d *= .86f;
            float x = nz() * .5f + d * 1.7f;
            w[i] = (a.bp(x) + .5f * b.bp(x)) * expf(-t * 11) * std::min(1.f, t * 900);
          }
          mode(w, 0, 150, 40, .5f);
          deck(w, 0, .35f, .8f);
          add(w, .9f);
        }
        break;
      case SX_BAIL:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.25f);
          auto thud = [&](float a, float m) {
            mode(w, a, 62, 17, m);
            mode(w, a, 101, 26, .6f * m);
            burst(w, a, 420, .6f, 48, .55f * m, .002f);
          };
          thud(0, 1);
          thud(.17f + v * .03f, .55f);
          burst(w, .05f, 1100, .6f, 6, .16f, .03f);
          float a = .11f, g = .13f;
          for (int k = 0; k < 7; k++) {
            deck(w, a, .55f * powf(.76f, (float)k), r.r(.85f, 1.25f));
            burst(w, a, 2600, .8f, 260, .35f * powf(.74f, (float)k));
            if (k == 1 || k == 3) hardware(w, a, .16f, 1.2f, .6f);
            a += g;
            g *= r.r(.72f, .9f);
          }
          add(w, .95f);
        }
        break;
      case SX_SPLASH: {
        Wave w = len(1.3f);
        Svf a, b;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR;
          if (i % 32 == 0) {
            a.set(420 + 2900 * expf(-t * 4.2f), .55f);
            b.set(5200, .6f);
          }
          float x = nz();
          w[i] = a.bp(x) * expf(-t * 4.6f) * std::min(1.f, t * 120) + b.bp(x) * .30f * expf(-t * 3.2f) * smooth(.03f, .16f, t);
        }
        mode(w, .01f, 74, 14, .55f);
        for (int k = 0; k < 34; k++) drop(w, r.r(.08f, 1.05f), r.r(420, 1900), r.r(.03f, .12f));
        add(w, .9f);
      } break;
      case SX_CHEER:
        for (int v = 0; v < 2; v++) crowd(out, v, true);
        break;
      case SX_OOH:
        for (int v = 0; v < 2; v++) crowd(out, v, false);
        break;
      case SX_SHOUT:
        for (float h : {1.f, 1.62f}) {
          float z = h > 1 ? 1.17f : 1;
          Wave w = len(.42f);
          voice(w, 0, .34f, 205 * h, 168 * h, {V_E, V_E, V_I}, z, 1, .10f, .035f);
          add(w, .8f);
          w = len(.40f);
          voice(w, 0, .33f, 190 * h, 150 * h, {V_I, V_O, V_O}, .97f * z, 1, .06f);
          add(w, .8f);
          w = len(.55f);
          voice(w, 0, .46f, 185 * h, 225 * h, {V_U, V_O, V_A}, 1.02f * z, 1, .08f);
          add(w, .8f);
          w = len(.45f);
          voice(w, 0, .36f, 240 * h, 160 * h, {V_A, V_A, V_U}, z, 1, .12f);
          add(w, .8f);
        }
        for (auto &q : out) room(q, .12f);
        break;         // "hey!", "yo!", "whoa!", "ow!" by low voices, then by high ones
      case SX_HORN: {  // seven drivers: who taps, who taps twice, who leans on it
        struct Toot {
          float f[3], cut, on[6];
        };
        static const Toot h[] = {{{408, 512}, 1900, {0, .16f, .25f, .70f}},
                                 {{349, 440}, 1900, {0, .60f}},
                                 {{466, 554}, 2100, {0, .17f}},
                                 {{311, 392}, 1700, {0, 1.25f}},
                                 {{370, 466}, 1900, {0, .10f, .19f, .30f, .40f, .62f}},
                                 {{147, 185, 220}, 1300, {0, .85f}},
                                 {{494, 0}, 2300, {0, .12f, .24f, .38f}}};
        for (auto &q : h) {
          Wave w = len(1.6f);
          Svf s;
          s.set(q.cut, .8f);
          float ph[3] = {};
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = 0, x = 0;
            for (int k = 0; k < 6; k += 2)
              if (q.on[k + 1] > 0) e += smooth(q.on[k], q.on[k] + .015f, t) * smooth(q.on[k + 1], q.on[k + 1] - .03f, t);
            for (int k = 0; k < 3; k++)
              if (q.f[k] > 0) {
                ph[k] += q.f[k] * (.96f + .04f * e) / SR;
                x += tanhf(2.6f * osc(ph[k]) + .8f * osc(ph[k] * 2 + .1f));
              }
            w[i] = s.lp(x) * e;
          }
          room(w, .30f);
          add(w, .8f);
        }
      } break;
      case SX_WHOOSH:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.34f);
          Svf s;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR / .32f;
            if (i % 32 == 0) s.set(380 + 1500 * sinf(PI * std::min(1.f, t)) + v * 80, 1.1f);
            float h = .5f + .5f * osc(t * 2 + .1f);
            w[i] = s.bp(nz()) * powf(std::max(0.f, sinf(PI * std::min(1.f, t))), 1.6f) * (.45f + .55f * h);
          }
          add(w, .6f);
        }
        break;
      case SX_TAPE: {
        Wave w = len(.62f);
        burst(w, 0, 1500, .6f, 170, .8f);
        mode(w, 0, 146, 34, .8f);
        mode(w, 0, 820, 90, .3f);
        burst(w, .115f, 2300, .6f, 220, .6f);
        mode(w, .115f, 236, 50, .5f);
        mode(w, .115f, 1240, 120, .25f);
        Svf s;
        float ph = 0;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = smooth(.10f, .2f, t) * smooth(.6f, .34f, t);
          ph += (240 + 900 * smooth(.1f, .5f, t)) / SR;
          if (i % 64 == 0) s.set(1700 + 1500 * t, 2);
          w[i] += (osc(ph) * .05f + osc(ph * 2.01f) * .03f + s.bp(nz()) * .12f) * e;
        }
        add(w, .85f);
      } break;
      case SX_FLUTTER:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.7f);
          for (int b = 0; b < 7; b++) {
            float at = r.r(0, .22f), rate = r.r(8.5f, 11.5f), f = r.r(520, 980), lv = r.r(.5f, 1);
            Svf s, h;
            s.set(f, .9f);
            h.set(f * 3.4f, 1.2f);
            size_t i0 = (size_t)(at * SR);
            for (size_t i = i0; i < w.size(); i++) {
              float t = (i - i0) / SR, q = t * rate * (1 - .10f * t), u = q - floorf(q), e = u < .35f ? sinf(PI * u / .35f) : 0;
              if (e <= 0) {
                s.bp(0);
                h.bp(0);
                continue;
              }
              float x = nz();
              w[i] += (s.bp(x) + .45f * h.bp(x)) * e * e * lv * expf(-t * 2.4f);
            }
          }
          add(w, .8f);
        }
        break;
      case SX_BANK: {
        static const float nt[] = {659.26f, 830.61f, 987.77f, 1318.5f};
        Wave w = len(1.1f);
        for (int k = 0; k < 4; k++) {
          float a = k * .062f, m = k == 3 ? 1 : .62f, d = k == 3 ? 4.2f : 11;
          mode(w, a, nt[k], d, .5f * m);
          mode(w, a, nt[k] * 2.0f, d * 1.8f, .20f * m);
          mode(w, a, nt[k] * 4.07f, d * 5, .16f * m);
          burst(w, a, 6200, 1, 420, .07f * m);
        }
        for (size_t i = w.size() - 1; i > 6615; i--) w[i] += w[i - 6615] * .24f;
        add(w, .7f);
      } break;
      case SX_CURB:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.20f);
          mode(w, 0, 108 + v * 9, 30, .9f);
          burst(w, 0, 1700, .7f, 260, .7f);
          deck(w, 0, .38f, .92f + v * .05f);
          burst(w, .022f + v * .004f, 1500, .7f, 240, .4f);
          mode(w, .022f + v * .004f, 122, 38, .45f);
          add(w, .85f);
        }
        break;
      case SX_JOINT:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.10f);
          mode(w, 0, 122 + v * 11, 52, .9f);
          mode(w, 0, 268 + v * 17, 85, .38f);
          burst(w, 0, 1900 + v * 320, .7f, 330, 1.5f, .0002f);
          add(w, .8f);
        }
        break;
      case SX_DROP:
        for (int v = 0; v < 6; v++) {
          Wave w = len(.09f);
          drop(w, 0, 620 + v * 260, 1);
          add(w, .6f);
        }
        break;
    }
    return out;
  }
  void drop(Wave &w, float at, float f, float amp) {
    size_t i0 = (size_t)(at * SR);
    float ph = 0;
    for (size_t i = i0; i < w.size(); i++) {
      float t = (i - i0) / SR, e = expf(-t * 62) * std::min(1.f, t * 700);
      if (t > .01f && e < .002f) break;
      ph += f * (1 + t * 14) / SR;
      w[i] += osc(ph) * e * amp;
    }
  }  // a bubble: short sine that glides up
  void crowd(std::vector<Wave> &out, int v, bool happy) {
    Wave w = len(happy ? 2.5f : 1.5f);
    int n = happy ? 13 : 9;
    for (int i = 0; i < n; i++) {
      bool high = i % 3 == 1;
      float sz = high ? r.r(1.10f, 1.22f) : r.r(.92f, 1.05f), f = high ? r.r(270, 390) : r.r(135, 215), at = r.r(0, .30f), lv = r.r(.55f, 1);
      if (!happy)
        voice(w, at * .5f, r.r(.75f, 1.15f), f * 1.12f, f * .74f, {V_O, V_O, V_U}, sz, lv, .10f);
      else if (i % 4 == 0)
        voice(w, at, r.r(1.0f, 1.7f), f * 1.7f, f * 2.15f, {V_U, V_U}, sz, lv * .9f, .05f);
      else if (i % 4 == 1)
        voice(w, at, r.r(.8f, 1.4f), f * 1.45f, f * 1.15f, {V_I, V_E, V_AE}, sz, lv, .12f);
      else if (i % 4 == 2)
        voice(w, at, r.r(.9f, 1.5f), f * 1.5f, f * 1.3f, {V_O, V_O, V_O}, sz, lv, .12f);
      else {
        voice(w, at, .38f, f * 1.5f, f * 1.3f, {V_E, V_AE}, sz, lv, .14f, .03f);
        voice(w, at + .52f, .55f, f * 1.6f, f * 1.25f, {V_E, V_AE}, sz, lv, .14f, .03f);
      }
    }
    if (happy) {
      for (int c = 0; c < 9; c++) {
        float t = r.r(.08f, .5f), gap = r.r(.19f, .27f), f = r.r(950, 2100), lv = r.r(.5f, 1.1f);
        while (t < 2.25f) {
          burst(w, t, f, 1.3f, 150, lv * .55f * smooth(2.4f, 1.3f, t), .0008f);
          t += gap * r.r(.93f, 1.07f);
        }
      }
      for (int k = 0; k < 1 + v; k++) {
        float a = .35f + k * .55f, ph = 0;
        for (size_t i = 0; i < SR * .62f; i++) {
          float t = i / SR, u = t / .62f, f = 1750 + 950 * smooth(0, .35f, u) - 520 * smooth(.5f, 1, u);
          ph += f / SR;
          w[(size_t)(a * SR) + i] += (osc(ph) + .12f * nz()) * smooth(0, .05f, u) * smooth(1, .8f, u) * .20f;
        }
      }
    }
    room(w, .20f);
    level(w, .8f);
    out.push_back(std::move(w));
  }
};

// ---- the tape: an original 48-bar beat, sequenced the way a sampler would play it ----
struct Tape {
  static constexpr float SR = 29400, BPM = 90, STEP = 60 / BPM / 4;
  static const int BARS = 48;
  Hiss nz{99};
  Rng r{7};
  Wave out;
  static float hz(float midi) { return 440 * powf(2, (midi - 69) / 12); }
  static void put(Wave &o, const Wave &s, float t, float g, float pitch = 1, float from = 0, float len = 9) {
    long i0 = (long)(t * SR), N = (long)o.size();
    float p = from * SR;
    long n = (long)(len * SR);
    for (long i = 0; i < n; i++, p += pitch) {
      size_t k = (size_t)p;
      if (k + 1 >= s.size()) break;
      float f = p - k, e = std::min(1.f, i / 60.f) * std::min(1.f, (n - i) / 180.f);
      o[(i0 + i) % N] += (s[k] + (s[k + 1] - s[k]) * f) * g * e;
    }
  }
  Wave drum(int k) {  // 0 kick 1 snare 2 closed hat 3 open hat 4 shaker 5 ghost snare
    Wave w((size_t)(SR * (k == 0 ? .42f : k == 1 ? .40f : k == 3 ? .34f : .16f)));
    Svf a, b, c;
    float ph = 0;
    if (k == 0) a.set(2600, .7f, SR);
    if (k == 1 || k == 5) {
      a.set(1900, .6f, SR);
      b.set(4300, .8f, SR);
      c.set(900, .7f, SR);
    }
    if (k == 2 || k == 3) {
      a.set(8200, .8f, SR);
      b.set(6300, .8f, SR);
    }
    if (k == 4) a.set(6400, 1.1f, SR);
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, x = nz(), o = 0;
      if (k == 0) {
        ph += (47 + 88 * expf(-t * 30) + 190 * expf(-t * 230)) / SR;
        o = tanhf(1.9f * osc(ph) * expf(-t * 7.2f)) * .95f + a.lp(x) * expf(-t * 420) * .55f;
      }
      if (k == 1 || k == 5) {
        float g = k == 5 ? .5f : 1, clap = 0;
        for (float d : {0.f, .009f, .019f})
          if (t >= d) clap += expf(-(t - d) * 170);
        o = osc(184 * t + .9f * (1 - expf(-t * 60)) * .3f) * expf(-t * 26) * .62f + osc(329 * t) * expf(-t * 40) * .30f +
            (a.bp(x) * .9f + b.hp(x) * .42f) * (expf(-t * 19) * .75f + clap * .28f) * g + c.bp(x) * expf(-t * 9) * .12f;
        o = tanhf(o * 1.5f);
      }
      if (k == 2 || k == 3) {
        float m = 0;
        static const float q[] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
        for (float f : q) m += osc(t * 545 * f) > 0 ? 1.f : -1.f;
        o = b.hp(a.hp(m * .16f + x * .5f)) * expf(-t * (k == 2 ? 62 : 11));
      }
      if (k == 4) o = a.bp(x) * smooth(0, .022f, t) * expf(-t * 38);
      w[i] = o;
    }
    return w;
  }
  // One bar of "record": electric piano, strings and a little top line, played by a band that never existed.
  Wave record(const float *ch, const float *top) {
    Wave w((size_t)(SR * STEP * 16.5f));
    Svf lo, hi;
    lo.set(4400, .7f, SR);
    hi.set(170, .7f, SR);
    auto key = [&](float at, float m, float g, float d) {
      float f = hz(m), a = r.f(), c = 0;
      size_t i0 = (size_t)(at * STEP * SR);
      for (size_t i = i0; i < w.size(); i++) {
        float t = (i - i0) / SR, e = expf(-t * d);
        a += f / SR;
        c += f * 14 / SR;
        w[i] += osc(a + .20f * e * osc(a) + .035f * expf(-t * 18) * osc(c)) * e * std::min(1.f, t * 260) * g * (1 + .16f * osc(t * 4.7f));
      }
    };
    for (int i = 0; i < 4; i++) {
      key(.12f * i, ch[i], .20f, 1.5f);
      key(6 + .1f * i, ch[i], .13f, 2.6f);
      key(11 + .1f * i, ch[i], .16f, 2.2f);
    }
    static const float at[] = {2, 4, 7, 9, 13};
    for (int i = 0; i < 5; i++)
      if (top[i] > 0) {
        key(at[i], top[i], .15f, 3.2f);
        key(at[i], top[i] + 12, .05f, 6);
      }
    float ph[8];
    for (auto &p : ph) p = r.f();
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, s = 0;
      for (int k = 0; k < 4; k++)
        for (int d = 0; d < 2; d++) {
          float &p = ph[k * 2 + d];
          p += hz(ch[k] + 12) * (d ? 1.0045f : .9965f) / SR;
          p -= floorf(p);
          s += p * 2 - 1;
        }
      w[i] += s * .017f * smooth(0, .5f, t);
      w[i] = hi.hp(lo.lp(tanhf(w[i] * 1.5f)));
    }
    return w;
  }
  void build() {
    size_t N = (size_t)(SR * STEP * 16 * BARS);
    Wave keys(N), bass(N), drums(N), duck(N, 1.f);
    Wave D[6];
    for (int k = 0; k < 6; k++) D[k] = drum(k);
    enum { EM, AM, CM, FS, B7, BM, DS };
    static const float ch[][4] = {{55, 59, 62, 66}, {55, 59, 60, 64}, {55, 59, 62, 64}, {57, 60, 64, 66}, {57, 63, 67, 72}, {57, 59, 62, 66}, {55, 60, 64, 69}},
                       top[][5] = {{71, 74, 76, 74, 71}, {0, 76, 74, 71, 72}, {79, 0, 76, 74, 0}, {72, 0, 76, 0, 72},
                                   {75, 0, 72, 71, 0},   {0, 74, 78, 76, 74}, {76, 0, 74, 0, 69}};
    Wave rec[7];
    for (int k = 0; k < 7; k++) rec[k] = record(ch[k], top[k]);
    static const int root[] = {28, 33, 36, 30, 35, 35, 26},
                     prog[BARS] = {EM, EM, AM, CM, EM, EM, AM, FS, EM, EM, AM, CM, EM, EM, FS, B7, CM, BM, AM, DS, CM, BM, FS, B7,
                                   AM, DS, CM, BM, AM, DS, FS, B7, EM, EM, AM, CM, EM, EM, FS, B7, CM, BM, AM, DS, CM, AM, FS, B7};
    auto T = [&](int bar, float step) {
      int s = (int)step;
      return (bar * 16 + step + ((s & 1) ? .17f : 0.f)) * STEP;
    };  // off-beat sixteenths lean late
    for (int b = 0; b < BARS; b++) {
      const int part = b / 8;
      bool B = part == 2 || part == 5, thin = part == 3, half = b == 3 || b == 11;
      int c = prog[b], v = b % 4;  // two verses, a chorus, a breather, a verse with a new tune, a chorus
      // chops: the same bar of record, re-triggered from different places; a new hit always chokes the last one
      struct Chop {
        float at, from;
        int rec;
      };
      std::vector<Chop> cp;
      if (thin)
        cp = {{0, 0, c}, {8, 7, c}};
      else if (part == 4 && v == 2)
        cp = {{0, 0, c}, {3, 0, c}, {6, 4, c}, {10, 7, c}, {12, 11, c}};
      else if (B)
        cp = {{0, 0, c}, {4, 4, c}, {7, 6, c}, {10, 7, c}, {13, 13, c}};
      else if (v == 1)
        cp = {{0, 6, c}, {3, 0, c}, {6, 9, c}, {10, 11, c}, {14, 2, c}};
      else if (half)
        cp = {{0, 0, c}, {6, 6, c}, {8, 0, B7}, {11, 11, B7}};
      else
        cp = {{0, 0, c}, {6, 0, c}, {8, 7, c}, {11, 11, c}};
      if (b == 7) cp = {{0, 0, FS}, {6, 6, FS}, {8, 0, B7}};
      if (b == 15 || b == 39) cp = {{0, 0, B7}, {3, 0, B7}, {6, 0, B7}};
      for (size_t i = 0; i < cp.size(); i++) {
        float t0 = T(b, cp[i].at), t1 = i + 1 < cp.size() ? T(b, cp[i + 1].at) : T(b + 1, 0);
        put(keys, rec[cp[i].rec], t0, .95f, 1, cp[i].from * STEP, t1 - t0);
      }
      // bass: sits with the kick, walks into the next chord
      int nx = root[prog[(b + 1) % BARS]], rt = root[c];
      struct Nt {
        float at, len;
        int m;
      };
      std::vector<Nt> bs = thin     ? std::vector<Nt>{{0, 7, rt}, {10, 5, rt + (v & 1 ? 7 : 12)}}
                           : B      ? std::vector<Nt>{{0, 3, rt}, {3, 2, rt + 12}, {6, 3, rt + 7}, {10, 3, rt}, {14, 2, nx + (nx > rt ? -1 : 1)}}
                           : v == 1 ? std::vector<Nt>{{0, 5, rt}, {7, 2, rt}, {10, 3, rt + 10}, {13, 3, rt + 7}}
                           : half   ? std::vector<Nt>{{0, 5, rt}, {6, 2, rt}, {8, 4, 35}, {13, 3, 30}}
                                    : std::vector<Nt>{{0, 5, rt}, {6, 3, rt}, {10, 3, rt + (v == 2 ? 7 : 12)}, {14, 2, nx + (nx > rt ? -2 : 2)}};
      if (b == 7 || b == 15 || b == 39) bs = {{0, 5, root[prog[b]]}, {6, 2, root[prog[b]]}, {8, 5, 35}};
      for (auto &q : bs) {
        float t0 = T(b, q.at), L = q.len * STEP * .94f, f = hz((float)q.m), ph = 0;
        Svf s;
        s.set(420, .8f, SR);
        long i0 = (long)(t0 * SR), n = (long)(L * SR);
        for (long i = 0; i < n; i++) {
          float t = i / SR, ff = f * (1 - .06f * expf(-t * 55));
          ph += ff / SR;
          float x = osc(ph) + .34f * osc(ph * 2) + .16f * osc(ph * 3);
          bass[(i0 + i) % N] += s.lp(tanhf(x * 1.3f)) * .50f * std::min(1.f, i / 90.f) * std::min(1.f, (n - i) / 260.f) * (.72f + .28f * expf(-t * 5));
        }
      }
      // drums
      const char *K = B        ? (v & 1 ? "x..x...x..x...x." : "x..x...x..x.....")
                      : v == 1 ? "x......x.xx....."
                      : v == 3 ? "x.x....x..x..x.."
                               : "x......x..x.....",
                 *S = "....x..g.g..x..g",
                 *H = B       ? "s.s.s.s.s.s.s.s."
                      : v & 1 ? "x.x.xxx.x.x.x.o."
                              : "x.x.x.xxx.x.x.x.";
      if (b == 7) {
        K = "x......x........";
        S = "....x..g.gx.xxgx";
        H = "x.x.x.x.........";
      }
      if (thin) {
        K = b < 28 ? "" : "x.......x.......";
        S = b < 28 ? "" : b == 31 ? "....x..x....xxxx" : "....x.......x...";
        H = "s.s.s.s.s.s.s.s.";
      }
      if (b == 15 || b == 39) {
        K = "x..x..x.........";
        S = "....x......gx.xx";
        H = "x.x.x.x...o.....";
      }
      if (b == 23 || b == 47) {
        K = "x......x..x.....";
        S = "....x..g........";
        H = "x.x.x.x.x.......";
      }
      for (int s = 0; s < 16; s++) {
        float hu = r.r(-.0025f, .0025f), t = T(b, (float)s) + .003f + hu;
        const bool on = !thin || b > 27;
        if (on && K[s] == 'x') {
          put(drums, D[0], t, s ? .86f : 1);
          long i0 = (long)(t * SR);
          for (long i = 0; i < (long)(SR * .30f); i++) {
            float &d = duck[(i0 + i) % N], q = i / SR;
            d = std::min(d, 1 - .46f * expf(-q * 11) * std::min(1.f, i / 40.f));
          }
        }
        if (on && S[s] == 'x') put(drums, D[1], t + .006f, b % 8 == 7 && s > 8 ? .45f + .07f * (s - 9) : .84f, r.r(.985f, 1.015f));
        if (on && S[s] == 'g') put(drums, D[5], t + .004f, r.r(.12f, .20f), 1.12f);
        if (H[s] == 'x') put(drums, D[2], t, (s % 4 == 0 ? .62f : s & 1 ? .30f : .46f) * r.r(.85f, 1.1f));
        if (H[s] == 'o') put(drums, D[3], t, .42f, 1, 0, STEP * 1.9f);
        if (H[s] == 's') {
          put(drums, D[4], t, .50f * r.r(.8f, 1));
          if (s % 4 == 2) put(drums, D[2], t, .36f);
        }
      }
      // vibraphone answers the second time round and tops the last chorus; the verse in between belongs to somebody who whistles
      static const int8_t mel[16][16] = {{0, 0, 71, 0, 74, 0, 76, 0, 0, 0, 79, 0, 76, 0, 0, 0},  {0},
                                         {0, 0, 76, 0, 0, 74, 0, 72, 0, 0, 71, 0, 0, 0, 69, 0},  {71, 0, 0, 0, 67, 0, 0, 0, 66, 0, 0, 0, 63, 0, 0, 0},
                                         {0, 0, 71, 0, 74, 0, 76, 0, 0, 0, 83, 0, 81, 0, 79, 0}, {0, 0, 0, 0, 0, 0, 76, 0, 74, 0, 71, 0, 0, 0, 0, 0},
                                         {72, 0, 0, 76, 0, 0, 78, 0, 0, 0, 76, 0, 72, 0, 0, 0},  {71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                         {79, 0, 0, 76, 0, 0, 74, 0, 0, 0, 71, 0, 0, 0, 0, 0},   {74, 0, 0, 78, 0, 0, 74, 0, 0, 0, 69, 0, 0, 0, 0, 0},
                                         {72, 0, 0, 76, 0, 0, 79, 0, 0, 0, 76, 0, 0, 0, 0, 0},   {74, 0, 0, 0, 0, 0, 72, 0, 69, 0, 0, 0, 67, 0, 0, 0},
                                         {71, 0, 0, 74, 0, 0, 79, 0, 83, 0, 0, 0, 0, 0, 0, 0},   {81, 0, 0, 0, 79, 0, 76, 0, 0, 0, 72, 0, 0, 0, 0, 0},
                                         {76, 0, 0, 0, 72, 0, 0, 0, 69, 0, 0, 0, 0, 0, 0, 0},    {71, 0, 0, 0, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
      static const int8_t whis[8][16] = {{71, 0, 0, 74, 0, 0, 76, 0, 0, 0, 0, 0, 74, 0, 71, 0}, {67, 0, 0, 0, 69, 0, 71, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                         {72, 0, 0, 71, 0, 0, 69, 0, 64, 0, 0, 0, 67, 0, 0, 0}, {71, 0, 0, 74, 0, 0, 79, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                         {78, 0, 0, 76, 0, 0, 74, 0, 71, 0, 0, 0, 74, 0, 0, 0}, {0, 0, 76, 0, 0, 0, 0, 0, 0, 0, 71, 0, 0, 74, 0, 0},
                                         {72, 0, 0, 0, 69, 0, 76, 0, 0, 0, 72, 0, 0, 0, 0, 0},  {71, 0, 0, 0, 75, 0, 0, 0, 79, 0, 0, 0, 75, 0, 0, 0}};
      if (part == 4)
        for (int s = 0; s < 16; s++)
          if (int m = whis[b - 32][s]) {
            int e = s + 1;
            while (e < 16 && !whis[b - 32][e]) e++;
            const float d = std::min(6.f, (float)(e - s)) * STEP * .96f, f = hz(m + 12.f);
            float ph = 0, br = 0;
            long i0 = (long)(T(b, (float)s) * SR);
            for (long i = 0; i < (long)((d + .06f) * SR); i++) {
              float t = i / SR;
              ph += f * (1 - .05f * expf(-t * 38) + .008f * osc(t * 5.4f) * smooth(.14f, .35f, t)) / SR;
              if (ph > 64) ph -= 64;
              br += (nz() - br) * .4f;
              keys[(i0 + i) % N] += (osc(ph) + .07f * osc(ph * 2) + .10f * br) * .15f * smooth(0, .035f, t) * smooth(d + .06f, d - .03f, t);
            }
          }
      if (part == 1 || part == 5)
        for (int s = 0; s < 16; s++)
          if (int m = mel[b % 8 + (part == 5) * 8][s]) {
            float f = hz((float)m), t0 = T(b, (float)s);
            long i0 = (long)(t0 * SR);
            for (long i = 0; i < (long)(SR * 1.1f); i++) {
              float t = i / SR;
              keys[(i0 + i) % N] +=
                  (osc(f * t) * expf(-t * 3.4f) + .30f * osc(f * 4 * t) * expf(-t * 13)) * .17f * std::min(1.f, t * 500) * (1 + .25f * osc(t * 5.6f));
            }
          }
      if (b % 8 == 7)
        for (int k = 0; k < 4; k++) {
          float t0 = T(b, 12 + k), ph = 0;
          Svf s;
          long i0 = (long)(t0 * SR), n = (long)(STEP * .8f * SR);
          for (long i = 0; i < n; i++) {
            float u = (float)i / n, w = k & 1 ? 1 - u : u, f = 220 + 900 * w * w;
            ph += f / SR;
            if (i % 32 == 0) s.set(700 + 2300 * w, 2.5f, SR);
            keys[(i0 + i) % N] += s.bp(nz() * .8f + (ph - floorf(ph)) - .5f) * .34f * sinf(PI * u);
          }
        }  // scratch into the next section
    }
    // glue: duck the melody under the kick, saturate, twelve bits, dust
    out.resize(N);
    float crk = 0, dust = 0, hp = 0, px = 0;
    for (size_t i = 0; i < N; i++) {
      float d = duck[i];
      float x = keys[i] * .84f * d + bass[i] * .74f * (.35f + .65f * d) + drums[i] * .80f;
      if (nz() > .99990f) crk = nz() * .30f;
      if (nz() > .9991f) dust = nz() * .05f;
      crk *= .80f;
      dust *= .6f;
      x = tanhf((x + crk + dust + nz() * .0035f) * .92f);
      x = roundf(x * 2048) / 2048;
      hp += (x - hp) * .006f;
      px = x - hp;
      out[i] = px * .92f;
    }
  }
};
// ---- a talking machine -------------------------------------------------------
// Phonemes in, cartoon speech out: one buzzing larynx, four gliding formants and a hiss for the consonants. The street shouts with it, and so do the radio
// announcers.
//   a fAther  A cAt  e bEd  i bEEt  I bIt  o bOAt  O bOUght  u bOOt  U bUt  E thE  r bIRd   w y l R m n N   b d g p t k   s z S(h) C(h) j f v T(h) D(th in the)
//   h   ' stresses the next vowel   : lengthens the last sound   space and comma pause
struct Mouth {
  static constexpr float SR = 44100;
  struct Ph {
    char c;
    float f1, f2, f3, v, n, nf, d;
  };  // three formants, voicing, amount and pitch of noise, seconds
  struct Voice {
    float f0 = 120, size = 1, rate = 1, breath = .04f, swing = 1;
  };
  Hiss nz;
  Rng r;
  explicit Mouth(uint32_t seed = 5) : nz(seed * 7919 + 1), r(seed) {}
  static const Ph *find(char c) {
    static const Ph t[] = {{'a', 730, 1090, 2440, 1, 0, 0, .11f},
                           {'A', 690, 1690, 2410, 1, 0, 0, .11f},
                           {'e', 540, 1840, 2480, 1, 0, 0, .09f},
                           {'i', 280, 2280, 3000, 1, 0, 0, .10f},
                           {'I', 390, 1990, 2550, 1, 0, 0, .07f},
                           {'o', 520, 880, 2410, 1, 0, 0, .11f},
                           {'O', 590, 850, 2420, 1, 0, 0, .12f},
                           {'u', 310, 870, 2240, 1, 0, 0, .10f},
                           {'U', 640, 1190, 2390, 1, 0, 0, .08f},
                           {'E', 500, 1450, 2400, 1, 0, 0, .06f},
                           {'r', 480, 1330, 1680, 1, 0, 0, .10f},
                           {'w', 300, 650, 2150, .8f, 0, 0, .06f},
                           {'y', 280, 2250, 2950, .8f, 0, 0, .05f},
                           {'l', 360, 1080, 2650, .6f, 0, 0, .055f},
                           {'R', 330, 1060, 1450, .7f, 0, 0, .06f},
                           {'m', 250, 1000, 2200, .34f, 0, 0, .065f},
                           {'n', 260, 1700, 2500, .34f, 0, 0, .06f},
                           {'N', 270, 2100, 2700, .34f, 0, 0, .07f},
                           {'b', 250, 800, 2200, .16f, 0, 0, .05f},
                           {'d', 260, 1750, 2600, .16f, 0, 0, .045f},
                           {'g', 260, 1900, 2300, .16f, 0, 0, .05f},
                           {'p', 300, 800, 2200, 0, 0, 0, .055f},
                           {'t', 300, 1750, 2600, 0, 0, 0, .05f},
                           {'k', 300, 1900, 2300, 0, 0, 0, .055f},
                           {'s', 320, 1700, 2600, 0, .55f, 6100, .085f},
                           {'z', 300, 1700, 2600, .30f, .35f, 5800, .07f},
                           {'S', 320, 1900, 2500, 0, .60f, 2900, .09f},
                           {'f', 320, 1100, 2300, 0, .22f, 4200, .075f},
                           {'D', 320, 1400, 2500, .35f, .10f, 4800, .045f},
                           {'v', 280, 1100, 2300, .35f, .12f, 4000, .055f},
                           {'T', 320, 1400, 2500, 0, .18f, 5200, .07f},
                           {'h', 0, 0, 0, 0, .0f, 0, .05f}};
    for (auto &q : t)
      if (q.c == c) return &q;
    return nullptr;
  }
  struct Seg {
    float t0, t1;
    const Ph *p;
    float stress;
    bool burst, pause, breathy;
  };
  // Says s into w from `at` seconds on and returns when it ends. tune: a midi note for every vowel in turn, to sing instead (a negative one holds the note
  // before).
  float say(Wave &w, float at, const char *s, const Voice &q, float amp, const float *tune = nullptr) {
    std::vector<Seg> g;
    float t = 0, stress = 0;
    auto add = [&](char c, float d, bool burst = false) {
      const Ph *p = find(c);
      if (!p) return;
      float D = (d > 0 ? d : p->d) / q.rate * (stress > 0 ? 1.35f : 1) * r.r(.93f, 1.08f);
      g.push_back({t, t + D, p, stress, burst, false, c == 'h'});
      t += D;
      if (p->v == 1) stress = 0;
    };
    for (; *s; s++) {
      char c = *s;
      if (c == '\'') {
        stress = 1;
        continue;
      }
      if (c == ':') {
        if (!g.empty()) {
          g.back().t1 += .09f / q.rate;
          t += .09f / q.rate;
        }
        continue;
      }
      if (c == ' ' || c == ',') {
        float D = (c == ' ' ? .028f : .20f) / q.rate;
        if (!g.empty()) g.push_back({t, t + D, g.back().p, 0, false, c == ',', false}), g.back().pause = true;
        t += D;
        continue;
      }
      if (c == 'C') {
        add('t', .04f, true);
        add('S', .06f);
      } else if (c == 'j') {
        add('d', .035f);
        add('S', .04f);
        g.back().breathy = false;
      } else
        add(c, 0, strchr("ptkbdg", c) != nullptr);
    }
    if (g.empty()) return at;
    const float dur = t, tc = 1 - expf(-64 / SR / .017f);
    Svf F[4], N, B;
    float f1 = g[0].p->f1, f2 = g[0].p->f2, f3 = g[0].p->f3, v = 0, n = 0, h = 0, ph = r.f(), prev = 0, acc = 0, jit = 0, note = 0, vib = 0, pulse = 0,
          lim = q.breath;
    size_t i0 = (size_t)(at * SR), k = 0, vow = 0;
    bool was = false;
    if (f1 <= 0) f1 = 500, f2 = 1500, f3 = 2500;
    float tv = 0, tn = 0, th = 0, f = q.f0;
    for (size_t i = 0; i < (size_t)((dur + .05f) * SR) && i0 + i < w.size(); i++) {
      float T = i / SR;
      if (i % 64 == 0) {
        while (k + 1 < g.size() && T >= g[k].t1) {
          if (g[k].burst && !g[k].pause) pulse = g[k].p->v > 0 ? .5f : 1;
          k++;
        }
        const Seg &a = g[k];
        bool over = T >= dur;
        const Ph *p = a.p, *aim = p;
        for (size_t j = k; aim->f1 <= 0 && j < g.size(); j++) aim = g[j].p;
        if (aim->f1 > 0) {
          f1 += (aim->f1 - f1) * tc;
          f2 += (aim->f2 - f2) * tc;
          f3 += (aim->f3 - f3) * tc;
        }
        tv = over || a.pause ? 0 : p->v;
        tn = over || a.pause ? 0 : p->n;
        th = !over && a.breathy ? .5f : 0;
        bool vw = p->v == 1 && !a.pause;
        if (vw && !was) {
          acc = std::max(acc, a.stress);
          if (tune) {
            float m = tune[vow];
            if (m >= 0) note = 440 * powf(2, (m - 69) / 12);
          }
          vow++;
          vib = 0;
        }
        was = vw;
        vib += 64 / SR;
        acc *= .9965f;
        jit = .96f * jit + .010f * nz();
        float u = T / dur;
        f = tune ? note * (1 + .013f * smooth(.12f, .4f, vib) * osc(T * 5.4f) + jit * .25f - .05f * expf(-vib * 28))
                 : q.f0 * (1.10f - .26f * u + .24f * acc * q.swing + .05f * q.swing * osc(T * 1.7f + q.f0) + jit);
        N.set(p->nf > 0 ? p->nf : p->f2 * 1.3f, 1.6f);
        F[0].set(f1 * q.size, 6);
        F[1].set(f2 * q.size, 9);
        F[2].set(f3 * q.size, 10);
        F[3].set(3500 * q.size, 8);
        B.set(p->f2 < 1000 ? 900 : p->c == 'k' || p->c == 'g' ? 2000 : 4200, 1.1f);
      }
      v += (tv - v) * .0035f;
      n += (tn - n) * .0035f;
      h += (th - h) * .004f;
      pulse *= .9985f;
      ph += f / SR;
      ph -= floorf(ph);
      float gl = ph < .42f ? .5f - .5f * cosf(PI * ph / .42f) : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f) : 0, x = nz();
      float src = (gl - prev) * SR / std::max(60.f, f) * .16f * v + x * (h + lim * v) * (.4f + .6f * gl);
      prev = gl;
      w[i0 + i] +=
          (F[0].bp(src) + .62f * F[1].bp(src) + .36f * F[2].bp(src) + .20f * F[3].bp(src) + N.bp(x) * n * .55f + B.bp(x) * (pulse > .2f ? pulse : 0) * .5f) *
          amp;
    }
    return at + dur;
  }
};

// ---- the noises of the city, rendered once -----------------------------------
struct Noises : Foley {
  enum { VOX = 10 };  // shouts per kind of voice: low ones first, then high ones
  static void drive(Wave &w, float g) {
    for (float &v : w) v = tanhf(v * g);
  }
  // A collision's weight comes from the initial pressure and folded panel.
  // Creases and fasteners shear a few milliseconds apart. Keep the low body.
  void crumple(Wave &w, float at, float T, int n, float amp, float p) {
    for(int i=0;i<n;++i){
      const float u=r.f(), t=at+T*u*u, a=amp*r.r(.44f,1.f)*(1-.66f*u);
      burst(w,t,r.r(220,670)*p,.61f,r.r(52,104),a*1.06f,.00055f);
      particle(w,t,r.r(1050,3150)*p,a*1.10f,r.r(3.1f,5.8f));
      particle(w,t+r.r(.002f,.011f),r.r(840,2100)*p,a*.63f,r.r(2.4f,5.5f));
    }
  }
  // Fragment size affects spectral colour and bounce time. The same piece
  // gets quieter and darker as it loses energy. Many pieces stop on first contact.
  void shards(Wave &w,float at,float T,int n,float amp){
    for(int i=0;i<n;++i){
      const float u=r.f(), arrival=u*u;
      float time=at+T*arrival, colour=r.r(2100,5500);
      float a=amp*r.r(.28f,1.f)*(1-.80f*arrival);
      float gap=r.r(.017f,.073f);
      int bounces=r.chance(.36f)?1:r.chance(.68f)?2:3;
      for(int k=0;k<bounces;++k){
        particle(w,time,colour,a,r.r(1.35f,3.9f));
        time+=gap;gap*=.58f;colour*=.88f;a*=.41f;
      }
    }
  }
  void looseParts(Wave &w,float at,float amp,float p,int n=6){
    float gap=r.r(.066f,.143f);
    for(int k=0;k<n;++k){
      const float shade=p*r.r(.80f,1.12f);
      particle(w,at,780*shade,amp*1.05f,r.r(4.5f,5.95f));
      particle(w,at+.00045f,2140*shade,amp*.75f,r.r(2.2f,4.35f));
      if(k<3)particle(w,at+r.r(.004f,.013f),1270*shade,amp*.35f,3.6f);
      at+=gap;gap*=r.r(.61f,.84f);amp*=r.r(.59f,.76f);
    }
  }
  void pane(Wave &w,float scale,int variant){
    // Compression against the frame, a spreading crack, then fragments on the floor.
    burst(w,0,(360+31*variant)*scale,.57f,46,1.42f,.0006f);
    particle(w,0,3500+260*variant,2.4f,3.1f);
    particle(w,.0007f,1490*scale,2.0f,5.4f);
    for(int k=0;k<23;++k){
      const float u=r.f();
      particle(w,.001f+.062f*u*u,r.r(1600,5150),r.r(.60f,1.4f)*(1-u*.68f),r.r(1.5f,5.6f));
    }
    shards(w,.017f,.13f,25,.68f);
    shards(w,.11f,.65f+variant*.05f,48,.35f);
    looseParts(w,.12f+variant*.014f,.31f,1.16f,5);
  }
  // Noise through a low-pass that closes: smoke, rubble and air after a bang.
  void roar(Wave &w, float at, float f0, float f1, float close, float decay, float amp, float rough = 0) {
    Svf s;
    float b = 0, m = 1;
    size_t i0 = (size_t)(at * SR);
    for (size_t i = i0; i < w.size(); i++) {
      float t = (i - i0) / SR, e = expf(-t * decay);
      if (e < .001f) break;
      if ((i - i0) % 32 == 0) {
        s.set(f1 + (f0 - f1) * expf(-t * close), .7f);
        if (rough > 0) m += (r.r(1 - rough, 1 + rough) - m) * .06f;
      }
      b = b * .6f + nz() * .4f;
      w[i] += s.lp(b) * e * m * amp * std::min(1.f, t * 900);
    }
  }
  void sweep(Wave &w, float at, float d, float f0, float f1, float bend, float amp, float hiss = 0) {
    float ph = 0;
    size_t i0 = (size_t)(at * SR), n = (size_t)(d * SR);
    Svf s;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      float u = (float)i / n, f = f0 * powf(f1 / f0, powf(u, bend));
      ph += f / SR;
      if (i % 32 == 0) s.set(f, 6);
      w[i0 + i] += (osc(ph) + hiss * s.bp(nz())) * amp * smooth(0, .06f, u) * smooth(1, .7f, u);
    }
  }
  void whoosh(Wave &w, float at, float d, float f0, float f1, float amp) {
    Svf s;
    size_t i0 = (size_t)(at * SR), n = (size_t)(d * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      float u = (float)i / n;
      if (i % 32 == 0) s.set(lerpM(f0, f1, sinf(PI * u)), 1);
      w[i0 + i] += s.bp(nz()) * powf(sinf(PI * u), 1.7f) * amp;
    }
  }
  void bell(Wave &w, float at, float f, float d, float a) {
    static const float q[] = {1, 2.01f, 2.98f, 4.2f, 5.43f}, g[] = {1, .5f, .36f, .22f, .12f};
    for (int i = 0; i < 5; i++) mode(w, at, f * q[i], d * (1 + i * .7f), a * g[i]);
  }
  void sing(Wave &w, float at, const char *s, float hz, float size, float amp, float rate = 1, float swing = 1) {
    Mouth m(r.next() & 0xffff);
    m.say(w, at, s, {hz, size, rate, .05f, swing}, amp);
  }

  std::vector<Wave> city(int kind) {
    std::vector<Wave> out;
    auto add = [&](Wave w, float pk) {
      level(w, pk);
      out.push_back(std::move(w));
    };
    switch (kind) {
      case SX_CRASH:
        for (int v = 0; v < 6; v++) {  // 0-1 fender benders, 2-3 proper crashes, 4-5 wrecks
          int z = v / 2;
          float a = z * .5f;
          Wave w = len(.8f + z * .55f);
          burst(w,0,95-z*8,.6f,12-z*2,2.8f);
          burst(w, 0, 210, .6f, 24 - z * 4, .9f, .001f);
          burst(w, 0, 1500, .5f, 60 - z * 14, .8f, .0004f);
          crumple(w, .004f, .10f + .20f * z, 9 + z * 12, .8f, 1.05f - z * .08f + v % 2 * .07f);
          roar(w, .01f, 4200, 500, 9, 11 - z * 2.6f, .35f + a * .3f, .6f);
          drive(w, 1.5f + a);
          if (z) {
            shards(w, .06f, .35f + z * .2f, 14 + z * 14, .10f);
            looseParts(w, .22f + .05f * (v % 2), .16f, 1.2f + v % 2 * .3f, 5 + z);
          }
          room(w, .13f + .05f * z);
          add(w, .95f);
        }
        break;
      case SX_THUD:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.42f);
          mode(w, 0, 72 + v * 7, 21, 1);
          mode(w, 0, 118 + v * 11, 30, .7f);
          mode(w, .002f, 236 + v * 23, 52, .35f);
          burst(w, 0, 420 + v * 60, .6f, 46, .8f, .001f);
          burst(w, 0, 1900, .7f, 150, .35f);
          drive(w, 1.4f);
          add(w, .9f);
        }
        break;
      case SX_GLASS:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.35f);
          pane(w,1.05f,v);
          room(w, .08f);
          add(w, .85f);
        }
        break;
      case SX_DEBRIS:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.5f);
          looseParts(w, .02f, .5f, .8f + v * .22f, 7);
          looseParts(w, .16f + v * .05f, .3f, 1.7f - v * .15f, 8);
          if (v & 1)
            shards(w, .05f, .9f, 26, .22f);
          else {
            float t = .3f, g = .12f;
            for (int k = 0; k < 9; k++) {
              particle(w,t,900,.38f*powf(.8f,float(k)),5.3f);
              t += g;
              g *= .84f;
            }
          }
          add(w, .7f);
        }
        break;
      case SX_BOOM:
        for (int v = 0; v < 2; v++) {
          Wave w = len(4.2f);
          float ph = 0;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR;
            ph += (30 + 74 * expf(-t * 7) + 160 * expf(-t * 60)) / SR;
            w[i] = osc(ph) * expf(-t * 1.9f) * 1.5f * std::min(1.f, t * 900);
          }
          burst(w, 0, 2600, .4f, 34, 2.6f, .0002f);
          roar(w, 0, 5200, 110, 3.4f - v * .5f, 1.35f, 2.6f, .5f);
          roar(w, .16f, 1500, 90, 1.8f, 1.1f, 1.2f, .8f);
          crumple(w, .01f, .5f, 26, .7f, .8f);
          drive(w, 1.9f);
          for (int k = 0; k < 4; k++) looseParts(w, .7f + k * .38f + v * .1f, .13f, .8f + .3f * k, 6);
          shards(w, .5f, 2.2f, 70, .07f);
          room(w, .22f);
          add(w, 1);
        }
        break;
      case SX_SHOT:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.85f);
          burst(w, 0, 3300 + v * 260, .4f, 95, 2.4f, .0001f);
          burst(w, .0008f, 1100, .5f, 42, 1.7f, .0002f);
          sweep(w, 0, .09f, 230, 84, .5f, .75f);
          roar(w, .002f, 5200, 420, 16, 9, 1.0f);
          drive(w, 2.2f);
          hardware(w,.055f,.16f,1.12f,.8f);
          particle(w,.46f+v*.06f,3460,.062f,2.6f);
          particle(w,.55f+v*.05f,2450,.036f,3.5f);
          add(w, .95f);
        }
        break;  // last: the empty case on the pavement
      case SX_SMG:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.42f);
          burst(w, 0, 3900 + v * 310, .4f, 130, 2.2f, .0001f);
          burst(w, .0006f, 1500, .6f, 66, 1.5f, .0002f);
          sweep(w, 0, .06f, 230, 88, .5f, 1.0f);
          roar(w, .002f, 4400, 600, 24, 17, .7f);
          drive(w, 2);
          particle(w,.034f,1900,.15f,3.2f);
          add(w, .9f);
        }
        break;
      case SX_PUNCH:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.26f);
          burst(w, 0, 820 + v * 130, .6f, 92, 1.3f, .0006f);
          burst(w, .003f, 2400, .7f, 190, .6f, .0004f);
          mode(w, 0, 96 + v * 9, 36, 1);
          mode(w, .002f, 168, 48, .5f);
          drive(w, 1.7f);
          add(w, .9f);
        }
        break;
      case SX_SWING:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.24f);
          whoosh(w, 0, .22f, 330, 1500 + v * 260, 1);
          whoosh(w, .03f, .15f, 1500, 3800, .22f);
          add(w, .55f);
        }
        break;
      case SX_DOOR:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.5f);
          burst(w, 0, 2700, .9f, 300, .7f, .0002f);
          mode(w, 0, 1480 + v * 90, 120, .18f);
          float a = .036f + v * .006f;
          mode(w, a, 83 + v * 6, 24, 1.1f);
          mode(w, a, 137, 32, .7f);
          mode(w, a, 262 + v * 14, 60, .3f);
          burst(w, a, 380, .6f, 42, .8f, .001f);
          burst(w, a + .008f, 1700, .8f, 170, .35f);
          mode(w, a + .03f, 410, 48, .12f);
          drive(w, 1.2f);
          add(w, .85f);
        }
        break;  // latch, then a heavy door on its rubber
      case SX_START:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.15f);
          Svf a, b;
          a.set(900, 1.2f);
          b.set(2300, 1.6f);
          float ph = 0, p2 = 0;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = smooth(0, .02f, t) * smooth(.60f, .52f, t), c = .5f + .5f * osc(t * (8.5f + v) + .2f), f = (168 - 26 * c) * (1 + .1f * t);
            ph += f / SR;
            p2 += f * 7.03f / SR;
            float s = tanhf(3 * osc(ph) + osc(ph * 2)) * .5f + .3f * osc(p2);
            w[i] = (a.bp(s + nz() * .5f) + .4f * b.bp(s + nz() * .3f)) * e * (.55f + .45f * c);
          }
          mode(w, 0, 1900, 160, .25f);
          mode(w, .005f, 120, 40, .5f);
          for (int k = 0; k < 7; k++) {
            float t = .53f + k * .052f - k * k * .0016f;
            mode(w, t, 74, 30, .7f);
            burst(w, t, 300, .7f, 60, .6f, .002f);
          }
          drive(w, 1.4f);
          add(w, .8f);
        }
        break;
      case SX_SHIFT:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.22f);
          mode(w, 0, 104 + v * 14, 44, 1);
          burst(w, 0, 1300, .8f, 160, .8f);
          burst(w, .034f, 2500, .9f, 240, .5f);
          mode(w, .034f, 420, 90, .4f);
          add(w, .7f);
        }
        break;
      case SX_BACKFIRE:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.34f);
          for (int k = 0; k < 1 + v % 3; k++) {
            float a = k * (.052f + .012f * v), m = k ? .7f : 1;
            burst(w, a, 700 + v * 130, .5f, 70, 1.4f * m, .0003f);
            burst(w, a, 2600, .6f, 150, .7f * m, .0002f);
            mode(w, a, 105 + v * 9, 34, .9f * m);
          }
          drive(w, 2.1f);
          add(w, .8f);
        }
        break;
      case SX_CASH: {
        Wave w = len(1.2f);
        hardware(w,0,.7f,1.f,1.f);
        looseParts(w,.05f,.24f,1.45f,3);
        // Receipt roller and a spring latch.
        whoosh(w,.046f,.13f,660,1740,.52f);
        particle(w,.174f,2450,.82f,3.7f);
        burst(w,.19f,325,.66f,68,.93f);
        hardware(w,.199f,.48f,.78f,.9f);
        add(w,.63f);
      } break;
      case SX_STAR: {
        Wave w = len(1.3f);
        burst(w, 0, 2100, .5f, 28, .5f, .002f);
        static const float n[] = {58.27f, 116.54f, 138.59f, 174.61f, 277.18f};
        Svf s;
        s.set(1500, .8f);
        std::vector<float> p(5, 0.f);
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, x = 0;
          for (int k = 0; k < 5; k++) {
            p[k] += n[k] / SR;
            p[k] -= floorf(p[k]);
            x += (p[k] - .5f) * (k ? .5f : 1);
          }
          w[i] += s.lp(tanhf(x)) * expf(-t * 3.1f) * std::min(1.f, t * 500);
        }
        sweep(w, .02f, .22f, 620, 1240, 1, .20f);
        sweep(w, .24f, .24f, 1240, 620, 1, .18f);
        room(w, .2f);
        add(w, .7f);
      } break;  // a low stab under one turn of a siren
      case SX_RICO:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.62f);
          burst(w, 0, 5200, .8f, 300, .8f, .0002f);
          particle(w,0,1520+v*310,.7f,3.6f);
          if (v < 3) {
            burst(w, .001f, 1300 + v * 350, .6f, 75, 1.2f, .0003f);
            mode(w, 0, 210 + v * 40, 60, .5f);
            for(int k=0;k<8;++k)particle(w,.03f+r.r(0,.3f),r.r(1450,3800),r.r(.04f,.16f),r.r(1.4f,4.2f));
            add(w, .6f);
            continue;
          }
          whoosh(w,.004f,.15f+v*.018f,1130,2450,.34f);
          shards(w,.03f,.25f,8,.17f);
          add(w,.56f);
        }
        break;
      case SX_RELOAD: {
        Wave w = len(.8f);
        burst(w, 0, 2600, .8f, 200, .7f);
        mode(w, 0, 900, 110, .3f);
        burst(w, .24f, 1200, .7f, 120, .9f);
        mode(w, .24f, 210, 50, .6f);
        mode(w, .24f, 1450, 130, .3f);
        whoosh(w, .42f, .10f, 1800, 3200, .35f);
        burst(w, .53f, 3000, .8f, 190, 1);
        mode(w, .53f, 640, 90, .4f);
        mode(w, .53f, 2150, 120, .25f);
        add(w, .75f);
      } break;
      case SX_BELL: {
        Wave w = len(1.2f);
        for (float a : {0.f, .11f}) {
          bell(w, a, 2480, 5, .5f);
          burst(w, a, 5200, 1, 300, .15f);
        }
        add(w, .6f);
      } break;
      case SX_CLICK: {
        Wave w = len(.10f);
        burst(w, 0, 3100, .9f, 260, 1);
        mode(w, .001f, 1250, 170, .4f);
        burst(w, .022f, 2100, .9f, 300, .4f);
        add(w, .6f);
      } break;
      case SX_SCREAM:
        for (int v = 0; v < 8; v++) {
          bool hi = v >= 4;
          float h = hi ? 1.75f : 1, z = hi ? 1.18f : .97f, f = (270 + v % 4 * 24) * h;
          Wave w = len(1.35f);
          switch (v % 4) {
            case 0:
              voice(w, 0, .95f, f * 1.25f, f * .8f, {V_AE, V_A, V_A}, z, 1, .10f);
              break;
            case 1:
              voice(w, 0, .32f, f * .9f, f * 1.5f, {V_A, V_AE}, z, 1, .08f);
              voice(w, .26f, .72f, f * 1.55f, f * .7f, {V_AE, V_E, V_U}, z, 1, .08f);
              break;
            case 2:
              for (int k = 0; k < 3; k++) voice(w, k * .27f, .30f, f * (1.35f - .1f * k), f * (1.05f - .1f * k), {V_A, V_AE}, z, 1 - .15f * k, .10f);
              break;
            default:
              voice(w, 0, 1.1f, f * 1.1f, f * 1.35f, {V_I, V_I, V_E}, z, 1, .07f);
          }
          room(w, .16f);
          add(w, .8f);
        }
        break;  // "aaah!", "wa-hoo-ow!", "ah! ah! ah!", "eeee!"
      case SX_SHOUT: {
        out = make(SX_SHOUT);
        static const char *S[] = {"h'ei w'aC It", "y'ou, kUm'an", "lUk 'aut", "w'Uts rO:N wIT y'u", "m'uv It", "'ou mai g'aS"};
        std::vector<Wave> lo(out.begin(), out.begin() + 4), hi(out.begin() + 4, out.end());
        for (int g = 0; g < 2; g++)
          for (int k = 0; k < VOX - 4; k++) {
            Wave w = len(1.25f);
            sing(w, 0, S[k], (g ? 285 : 172) + r.r(-14, 14), g ? 1.17f : .99f, 1, 1.22f, 1.5f);
            room(w, .12f);
            level(w, .8f);
            (g ? hi : lo).push_back(std::move(w));
          }
        out = std::move(lo);
        for (auto &w : hi) out.push_back(std::move(w));
      } break;
      case SX_TAXI:
        for (int g = 0; g < 2; g++) {
          Wave w = len(.95f);
          sing(w, 0, "t'A:ksi:", g ? 330 : 205, g ? 1.17f : 1, 1, 1, 1.7f);
          room(w, .16f);
          add(w, .8f);
        }
        break;
      case SX_WHISTLE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.05f);
          auto fweet = [&](float at, float d, float a, float b, float c) {
            float ph = 0;
            Svf s;
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              float u = i / (d * SR), f = lerpM(lerpM(a, b, smooth(0, .4f, u)), c, smooth(.55f, 1, u));
              ph += f / SR;
              if (i % 32 == 0) s.set(f, 5);
              w[(size_t)(at * SR) + i] += (osc(ph) + .16f * osc(ph * 2) + .5f * s.bp(nz())) * smooth(0, .06f, u) * smooth(1, .85f, u);
            }
          };
          fweet(0, .22f, 1900, 2750, 2650);
          fweet(.27f, .50f, 2100, 3050 + v * 200, 1950);
          room(w, .22f);
          add(w, .6f);
        }
        break;
      case SX_STEP:
        for (int v = 0; v < 6; v++) {
          Wave w = len(.13f);
          burst(w, 0, 1050 + v * 110, .7f, 150, .9f, .0007f);
          burst(w, .004f, 2700, .8f, 260, .35f);
          mode(w, 0, 112 + v * 8, 62, .5f);
          burst(w, .035f + v * .004f, 1700, .8f, 170, .38f, .004f);
          add(w, .7f);
        }
        break;  // heel, then the ball of the foot
      case SX_STEP_SOFT:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.20f);
          burst(w, 0, 420 + v * 50, .6f, 60, .8f, .006f);
          for (int k = 0; k < 9; k++) burst(w, r.r(0, .10f), r.r(1800, 4600), 1.2f, 260, r.r(.1f, .4f));
          mode(w, 0, 80, 50, .4f);
          add(w, .6f);
        }
        break;
      case SX_STEP_METAL:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.34f);
          burst(w, 0, 1600, .7f, 200, .6f);
          burst(w,0,240+18*v,.65f,23,1.3f);
          hardware(w,.002f,.45f,.92f+.03f*v,1.f);
          add(w, .65f);
        }
        break;
      case SX_STEP_WOOD:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.18f);
          burst(w, 0, 900, .7f, 170, .5f);
          mode(w, 0, 148 + v * 11, 42, .8f);
          mode(w, 0, 286 + v * 15, 66, .45f);
          mode(w, .001f, 540, 100, .2f);
          add(w, .7f);
        }
        break;
      case SX_STEP_WET:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.30f);
          burst(w, 0, 1500, .5f, 60, .6f, .004f);
          burst(w, .02f, 4200, .7f, 34, .5f, .01f);
          for (int k = 0; k < 6; k++) drop(w, r.r(.03f, .2f), r.r(700, 2200), r.r(.08f, .2f));
          add(w, .65f);
        }
        break;
      case SX_STROKE:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.95f);
          whoosh(w, 0, .75f, 380, 1100 + v * 160, .8f);
          whoosh(w, .12f, .5f, 1900, 3600, .24f);
          for (int k = 0; k < 16; k++) drop(w, r.r(.1f, .8f), r.r(330, 1300), r.r(.04f, .14f));
          add(w, .7f);
        }
        break;
      case SX_AIRBRAKE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.1f);
          Svf a, b;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = smooth(0, .012f, t) * expf(-t * 2.2f) * smooth(.80f + .15f * v, .74f + .15f * v, t);
            if (i % 32 == 0) {
              a.set(3900 - 1500 * sat(t * 1.4f), .7f);
              b.set(7600, .8f);
            }
            float x = nz();
            w[i] = (a.bp(x) + .6f * b.bp(x)) * e;
          }
          burst(w, 0, 900, .7f, 60, .5f);
          burst(w, .78f + .15f * v, 1400, .8f, 90, .35f);
          add(w, .7f);
        }
        break;
      case SX_GULL:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.9f);
          int n = 2 + v;
          float at = 0, f = 1020 + v * 60;
          for (int k = 0; k < n; k++) {
            float d = k == 0 ? .42f : .24f, ph = 0;
            Svf s;
            s.set(2600, 1.2f);
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              float u = i / (d * SR), q = f * (.72f + .55f * smooth(0, .25f, u) - .42f * smooth(.35f, 1, u));
              ph += q / SR;
              float x = tanhf(2.4f * osc(ph) + 1.1f * osc(ph * 2 + .2f) + .5f * nz());
              w[(size_t)(at * SR) + i] += (s.bp(x) + .25f * x) * smooth(0, .08f, u) * smooth(1, .6f, u) * (1 - k * .10f);
            }
            at += d + .055f;
          }
          room(w, .14f);
          add(w, .5f);
        }
        break;
      case SX_PIGEON:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.6f);
          auto coo = [&](float at, float d, float f0, float f1, float roll) {
            float ph = 0;
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              float u = i / (d * SR), t = i / SR, m = 1 - roll * (.5f + .5f * osc(t * 21));
              ph += lerpM(f0, f1, u) * (1 + .02f * osc(t * 21)) / SR;
              w[(size_t)(at * SR) + i] += (osc(ph) + .18f * osc(ph * 2) + .05f * nz()) * m * smooth(0, .15f, u) * smooth(1, .7f, u);
            }
          };
          float f = 330 + v * 26;
          coo(0, .20f, f, f * 1.1f, .2f);
          coo(.24f, .62f, f * 1.18f, f * 1.02f, .75f);
          coo(.94f, .34f, f * 1.06f, f * .86f, .4f);
          add(w, .5f);
        }
        break;
      case SX_BIRD:
        for (int v = 0; v < 6; v++) {
          Wave w = len(1.5f);
          float t = 0;
          int n = v < 3 ? 2 + r.i(4) : 5 + r.i(5);
          for (int k = 0; k < n; k++) {
            float d = v < 3 ? r.r(.05f, .09f) : r.r(.07f, .13f), a = r.r(3300, 5200), b = a * (v < 3 ? r.r(.68f, .85f) : r.r(.8f, 1.35f));
            if (t + d > 1.4f) break;
            sweep(w, t, d, a, b, .8f, r.r(.5f, 1));
            sweep(w, t, d, a * 2, b * 2, .8f, .08f);
            t += d + (v < 3 ? r.r(.06f, .16f) : r.r(.02f, .07f));
          }
          room(w, .12f);
          add(w, .5f);
        }
        break;  // sparrows, then a robin
      case SX_FERRY: {
        Wave w = len(4.6f);
        static const float f[] = {103.8f, 155.6f, 207.6f, 261.6f};
        Svf s;
        s.set(760, .8f);
        float p[4] = {};
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = smooth(0, .25f, t) * smooth(3.4f, 2.9f, t), x = 0;
          for (int k = 0; k < 4; k++) {
            p[k] += f[k] * (1 - .03f * expf(-t * 6)) / SR;
            x += tanhf(3 * osc(p[k])) * (k == 0 ? .8f : .4f);
          }
          w[i] = s.lp(x + .1f * nz()) * e;
        }
        for (int k = 0; k < 3; k++) room(w, .26f);
        add(w, .8f);
      } break;
      case SX_JACKHAMMER:
        for (int v = 0; v < 2; v++) {
          Wave w = len(2.6f);
          float t = .02f;
          while (t < 2.35f) {
            mode(w, t, 126 + v * 12, 60, .8f);
            burst(w, t, 1250, .8f, 110, 1);
            hardware(w, t, .16f, .9f + .1f * v, .25f);
            burst(w, t + .012f, 3300, .8f, 180, .3f);
            t += (1 / 17.f) * r.r(.95f, 1.05f);
          }
          drive(w, 1.4f);
          room(w, .14f);
          add(w, .8f);
        }
        break;
      case SX_HAMMER:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.8f);
          int n = 3 + v;
          for (int k = 0; k < n; k++) {
            float a = k * (.34f + .02f * v), g = r.r(.7f, 1);
            burst(w, a, 2400, .8f, 220, .8f * g);
            mode(w, a, 640 + v * 170 + k * 14, 26, .6f * g);
            mode(w, a, 1710 + v * 210, 34, .4f * g);
            mode(w, a, 170, 50, .4f * g);
          }
          room(w, .2f);
          add(w, .7f);
        }
        break;
      case SX_SAW: {
        Wave w = len(2.9f);
        Svf s;
        float a = 0, b = 0;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, up = smooth(0, .5f, t) * smooth(2.8f, 2.1f, t), cut = smooth(.8f, .95f, t) * smooth(1.9f, 1.8f, t), f = 60 + 620 * up - 130 * cut;
          a += f / SR;
          b += f * 6.03f / SR;
          if (i % 32 == 0) s.set(1200 + 3000 * up, .8f);
          w[i] = ((a - floorf(a) - .5f) * .3f + .3f * osc(b) + s.bp(nz()) * (.15f + 1.1f * cut)) * up;
        }
        room(w, .15f);
        add(w, .6f);
      } break;
      case SX_THUNDER:
        for (int v = 0; v < 2; v++) {
          Wave w = len(6);
          for (int k = 0; k < 7; k++) roar(w, .05f + r.r(0, 1.9f), r.r(300, 900), 60, 1.6f, r.r(.9f, 1.8f), r.r(.5f, 1.2f), .7f);
          if (v) burst(w, 0, 1200, .5f, 9, .8f, .01f);
          drive(w, 1.3f);
          add(w, .8f);
        }
        break;
      case SX_BARK:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.95f);
          for (int k = 0; k < 2 + v; k++) {
            float a = k * .29f;
            voice(w, a, .19f, 330 - v * 90, 190 - v * 40, {V_E, V_A, V_U}, 1.25f - v * .3f, 1, .30f);
            burst(w, a, 900, .6f, 50, .3f, .004f);
          }
          room(w, .15f);
          add(w, .7f);
        }
        break;
      case SX_PAGER: {
        Wave w = len(.95f);
        for (int k = 0; k < 6; k++)
          for (size_t i = 0; i < (size_t)(.075f * SR); i++)
            w[(size_t)((k * .105f + (k > 2 ? .16f : 0)) * SR) + i] +=
                tanhf(4 * osc(i * 2730 / SR)) * smooth(0, 60, (float)i) * smooth(.075f * SR, .07f * SR, (float)i);
        add(w, .4f);
      } break;
      case SX_SPRAY: {
        Wave w = len(1.9f);
        for (int k = 0; k < 3; k++) {
          Svf a;
          a.set(4200 + k * 500, .6f);
          size_t i0 = (size_t)(k * .56f * SR);
          for (size_t i = 0; i < (size_t)(.48f * SR); i++) {
            float t = i / SR;
            w[i0 + i] += a.bp(nz()) * smooth(0, .03f, t) * smooth(.48f, .40f, t) * (1 - .3f * osc(t * 1.1f));
          }
        }
        for (int k = 0; k < 5; k++) mode(w, 1.55f + k * .05f, 1300 + k * 90, 80, .2f);
        add(w, .6f);
      } break;
      case SX_BLOWER: {
        Wave w = len(2.2f);
        Svf s;
        float ph = 0;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = smooth(0, .5f, t) * smooth(2.1f, 1.5f, t);
          ph += (90 + 120 * e) / SR;
          if (i % 32 == 0) s.set(500 + 900 * e, .7f);
          w[i] = (s.bp(nz()) + .2f * (ph - floorf(ph) - .5f)) * e;
        }
        add(w, .5f);
      } break;
      case SX_CHECKPOINT: {
        Wave w = len(.7f);
        bell(w, 0, 1174.7f, 9, .6f);
        bell(w, .09f, 1760, 7, .6f);
        add(w, .5f);
      } break;
      case SX_PASSED:
      case SX_FAILED:
        jingle(out, kind == SX_PASSED);
        break;
      case SX_BLOWOUT:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.1f);
          burst(w, 0, 900 + v * 150, .5f, 60, 1.6f, .0002f);
          burst(w, .001f, 3800, .5f, 34, .8f, .0003f);
          mode(w, 0, 96, 28, 1.1f);
          roar(w, .01f, 6800, 1500, 5, 7, .55f);
          float at = .16f, gap = .062f;
          for (int k = 0; k < 9; k++) {
            mode(w, at, 128 + r.r(-9, 9), 52, .42f * powf(.84f, (float)k));
            burst(w, at, 520, .7f, 80, .40f * powf(.84f, (float)k), .001f);
            at += gap;
            gap *= 1.07f;
          }
          drive(w, 1.5f);
          room(w, .14f);
          add(w, .9f);
        }
        break;  // the bang, the air, then rubber slapping round
      case SX_ROCKET:  // the charge that throws it out, then the motor
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.9f);
          burst(w, 0, 900, .4f, 30, 2.6f, .0002f);
          burst(w, .001f, 3600, .5f, 60, 1.5f, .0002f);
          sweep(w, 0, .16f, 190, 48, .6f, 1.3f);
          roar(w, .012f, 6200, 380, 7, 4.2f, 1.7f, .5f);
          roar(w, .06f, 3400, 700, 2.0f, 2.6f, 1.2f, .8f);
          drive(w, 1.9f);
          room(w, .16f);
          add(w, 1);
        }
        break;
      case SX_RUBBLE:  // brickwork on its way down, and the small stuff after it
        for (int v = 0; v < 3; v++) {
          Wave w = len(3.4f);
          roar(w, .02f, 900, 120, 2.2f, 1.7f, .9f, .6f);
          for (int k = 0; k < 46; k++) {
            const float u = r.f(), t = .03f + 2.3f * u * u, a = (1 - u * .8f) * r.r(.25f, 1), p = r.r(.6f, 1.5f);
            burst(w, t, 520 * p, .8f, r.r(40, 90), a * .85f, .0008f);
            particle(w,t,670*p,a*.86f,5.6f);
            if(k&1)particle(w,t,1870*p,a*.48f,3.9f);
          }
          looseParts(w, .5f, .12f, 1.2f, 7);
          for(int k=0;k<60;k++)particle(w,.6f+2.4f*r.f(),r.r(1100,3800),.12f*r.f(),r.r(2.1f,5.6f));
          drive(w, 1.3f);
          room(w, .14f);
          add(w, .95f);
        }
        break;
      case SX_GROAN:  // beams under more than they were cut for
        for (int v = 0; v < 2; v++) {
          Wave w = len(2.6f);
          Svf a, b;
          float ph = 0, f = 52, k = 0;
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR, e = smooth(0, .25f, t) * smooth(2.55f, 1.7f, t);
            if (i % 64 == 0) {
              f = 46 + 16 * osc(t * .55f + v * .3f) + 7 * osc(t * 2.3f);
              a.set(330 + 130 * osc(t * .8f), 7);
              b.set(870 + 260 * osc(t * .6f + .3f), 9);
            }
            ph += f / SR;
            if (ph >= 1) ph -= 1, k = .4f + r.f();
            const float x = (ph < .05f ? 1.f : 0.f) * k + nz() * .02f;
            w[i] = (a.bp(x) * 5 + b.bp(x) * 3.4f) * e;
          }
          for (int k_ = 0; k_ < 9; k_++) burst(w, r.r(.1f, 2.1f), r.r(700, 2100), 1.4f, r.r(60, 140), r.r(.2f, .7f), .0004f);
          drive(w, 1.5f);
          room(w, .2f);
          add(w, .8f);
        }
        break;
      case SX_PULL: {  // the cord, twice, and it catches
        Wave w = len(1.05f);
        for (int k = 0; k < 2; k++) {
          const float at = .10f + k * .36f;
          for (int i = 0; i < 11; i++) {
            const float t = at + .20f * powf(i / 11.f, .8f);
            burst(w, t, 1500 + 90 * i, 1.2f, 190, .5f, .0004f);
            mode(w, t, 82 + 4 * i, 60, .35f);
          }
          burst(w, at + .22f, 3200, .8f, 160, .35f);
        }
        for (int i = 0; i < 9; i++) burst(w, .64f + i * .036f, 420 + 40 * i, .8f, 90, .6f + .05f * i, .0006f), mode(w, .64f + i * .036f, 120, 60, .4f);
        drive(w, 1.4f);
        add(w, .75f);
        break;
      }
      case SX_CHIP:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.42f);
          burst(w, 0, 2500 + v * 330, .6f, 130, 1.2f, .0002f);
          burst(w, .001f, 760 + v * 60, .8f, 80, .8f, .0004f);
          for(int k=0;k<7;k++)particle(w,.05f+.28f*r.f(),r.r(1540,4200),r.r(.07f,.31f),r.r(1.6f,4.75f));
          add(w, .7f);
        }
        break;
      case SX_SPLINTER:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.1f);
          for (int k = 0; k < 16; k++) {
            const float t = .5f * powf(r.f(), 2);
            particle(w,t,r.r(720,2310),r.r(.36f,1.f),r.r(3.4f,5.9f));
            burst(w,t,r.r(260,620),.63f,r.r(76,144),r.r(.1f,.6f));
          }
          burst(w, 0, 1300, .6f, 45, 1.2f, .0003f);
          drive(w, 1.3f);
          room(w, .08f);
          add(w, .85f);
        }
        break;
      case SX_PHONE: {
        Wave w = len(1.9f);
        for (int k = 0; k < 26; k++) {
          const float t = .01f + k * .047f;
          for (int j = 0; j < 4; j++) {
            static const float f[] = {1, 2.41f, 3.93f, 5.2f}, a[] = {.5f, .34f, .2f, .1f};
            mode(w, t, (k & 1 ? 1420 : 1130) * f[j], 9 + j * 5, a[j] * r.r(.85f, 1));
          }
          burst(w, t, 3400, .9f, 260, .12f);
        }
        room(w, .12f);
        add(w, .6f);
      } break;  // a payphone: one clapper between two gongs
      case SX_CHATTER:
        for (int v = 0; v < 6; v++) {  // the radio in a patrol car: key click, somebody reading numbers through a tin can, squelch
          static const char *said[] = {"s'EnTRi f'OR, t'EnfO",  "'EIt'Ad'Am, k'opi", "n'AIntin, n'O, Et f'if",
                                       "D'EsEs k'Ar t'U s'iks", "r'OdZER, E'n r'ut", "O'l j'unIts, st'Anb'AI"};
          Wave w = len(2.6f);
          float e = Mouth(300 + v * 7).say(w, .12f, said[v], {v % 2 ? 205.f : 118.f, v % 2 ? 1.14f : .97f, 1.25f, .05f, .7f}, 1), m = 1e-6f;
          e = std::min(e, 2.3f);
          for (float q : w) m = std::max(m, fabsf(q));
          Svf a, b, c;
          a.set(620, .8f);
          b.set(1500, .9f);
          c.set(2500, .7f);
          float hold = 0;
          const size_t n0 = (size_t)(.05f * SR), n1 = (size_t)((e + .06f) * SR), n2 = (size_t)((e + .17f) * SR);
          for (size_t i = 0; i < w.size(); i++) {
            float x = tanhf(w[i] / m * 5) * .5f, h = nz();
            if (i % 5 == 0) hold = x;
            x = i > n0 && i < n1 ? hold + h * .06f : i >= n1 && i < n2 ? h * .5f : 0;
            a.bp(x);
            w[i] = c.lp(b.bp(x) * 1.2f + (x - a.s2) * .5f);
          }
          burst(w, .045f, 2000, .8f, 300, .5f);
          burst(w, e + .17f, 1700, .8f, 300, .4f);
          w.resize((size_t)((e + .25f) * SR));
          add(w, .6f);
        }
        break;
      case SX_SHUTTER: {
        Wave w = len(1.15f);
        float at = .02f;
        for (int k = 0; k < 22; k++) {
          float a = .5f + .3f * r.f();
          hardware(w,at,a,.79f+.014f*k,.88f);
          burst(w,at,325+r.r(-44,55),.64f,80,a*.76f);
          at += .031f + .004f * r.f();
        }
        mode(w, at, 78, 20, 1.2f);
        burst(w, at, 700, .6f, 42, 1.1f, .001f);
        looseParts(w, at + .02f, .22f, .8f, 3);
        Svf s;
        s.set(240, 1.2f);
        float ph = 0;
        for (size_t i = 0; i < (size_t)(at * SR); i++) {
          ph += 96 / SR;
          w[i] += s.bp(ph - floorf(ph) - .5f) * .35f;
        }
        room(w, .2f);
        add(w, .8f);
      } break;  // slats running down on a chain drive, then the bottom bar
    }
    return out;
  }
  // The end of a job, played by a small brass section: up and proud, or down and out. Original tunes.
  void jingle(std::vector<Wave> &out, bool won) {
    struct N {
      float t, d;
      int m[3];
    };
    static const N good[] = {{0, .16f, {57, 64, 69}},    {.24f, .10f, {57, 64, 69}},  {.36f, .24f, {60, 67, 72}},
                             {.72f, .24f, {62, 69, 74}}, {1.08f, .16f, {60, 67, 76}}, {1.32f, 1.7f, {62, 69, 78}}},
                   bad[] = {{0, .34f, {58, 61, 66}}, {.42f, .34f, {57, 60, 65}}, {.84f, .34f, {56, 59, 64}}, {1.26f, 1.7f, {55, 58, 61}}};
    Wave w = len(3.9f);
    const N *s = won ? good : bad;
    int n = won ? 6 : 4;
    for (int i = 0; i < n; i++)
      for (int k = 0; k < 3; k++)
        for (float d : {-.004f, .005f}) {
          Svf f;
          float p = r.f(), hz = noteHz(s[i].m[k]) * (1 + d);
          size_t i0 = (size_t)((s[i].t + r.r(0, .008f)) * SR), N_ = (size_t)((s[i].d + .12f) * SR);
          for (size_t j = 0; j < N_ && i0 + j < w.size(); j++) {
            float t = j / SR, e = smooth(0, .03f, t) * smooth(s[i].d + .12f, s[i].d, t);
            if (j % 32 == 0) f.set(500 + 2600 * e * (.5f + .5f * expf(-t * 3)), .9f);
            p += hz *
                 (1 - (won ? .02f : .015f) * expf(-t * 30) +
                  (s[i].d > 1 ? .006f * osc(t * 5.2f) * smooth(.3f, .8f, t) - (won ? 0 : .05f * smooth(.9f, 1.7f, t)) : 0)) /
                 SR;
            p -= floorf(p);
            w[i0 + j] += f.lp(p * 2 - 1) * e * .16f;
          }
        }
    for (int i = 0; i < n; i++) {
      mode(w, s[i].t, 62, 11, won ? .5f : .7f);
      burst(w, s[i].t, 1900, .6f, i == n - 1 ? 7 : 30, .28f, .001f);
    }
    drive(w, 1.2f);
    room(w, .18f);
    level(w, .75f);
    out.push_back(std::move(w));
  }
  static float noteHz(int m) { return 440 * powf(2, (m - 69) / 12.f); }
  std::vector<Wave> get(int kind) {
    std::vector<Wave> o = city(kind);
    return o.empty() ? make(kind) : o;
  }
};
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

// ---- the noises of a fight, rendered once --------------------------------------
// Every one is stacked the way a sound designer does it: the crack, the body under it, the machine that made it, and the small things that fall afterwards.
// How much room is around it is left to the reverb. This also holds the second, better take of the city's guns, crashes, steps and blows.
static constexpr float BRAKE_T = 5.4f;
struct Smith : Noises {
  std::vector<Wave> out;
  void put(Wave w, float peak) {
    hipass(w, 26);
    level(w, peak);
    out.push_back(std::move(w));
  }
  static void hipass(Wave &w, float f, float q = .7f) {
    Svf s;
    s.set(f, q);
    for (float &v : w) v = s.hp(v);
  }
  static void lopass(Wave &w, float f, float q = .7f) {
    Svf s;
    s.set(f, q);
    for (float &v : w) v = s.lp(v);
  }
  static void bump(Wave &w, float f, float q, float g) {  // a bell in the equaliser. g: 1 doubles, -.5 halves
    Svf s;
    s.set(f, q);
    for (float &v : w) v += g * s.bp(v);
  }
  static void lay(Wave &w, float at, const Wave &x, float g = 1) {
    const size_t i0 = (size_t)(at * SR);
    for (size_t i = 0; i < x.size() && i0 + i < w.size(); i++) w[i0 + i] += x[i] * g;
  }
  static void squash(Wave &w, float g, float skew = .12f) {  // drives it into a soft wall that is a little lopsided, as a speaker cone or an ear is
    for (float &v : w) v = tanhf(v * g + skew * v * v * g);
  }
  // A mode that has been struck: a dying sine, two multiplications a sample.
  void ping(Wave &w, float at, float f, float decay, float amp) {
    if (f > 19000) return;
    const float a = TAU * f / SR, k = expf(-decay / SR), c = 2 * k * cosf(a), d = k * k;
    float y1 = -sinf(a) / k, y2 = -sinf(2 * a) / d;
    size_t i0 = (size_t)(at * SR), n = std::min(w.size(), i0 + (size_t)(6.9f / decay * SR));
    for (size_t i = i0; i < n; i++) {
      const float y = c * y1 - d * y2;
      y2 = y1;
      y1 = y;
      w[i] += y * amp;
    }
  }
  // A band of noise that dies away.
  void puff(Wave &w, float at, float f, float q, float decay, float amp, float attack = .0002f) {
    Svf s;
    s.set(f, q);
    const float k = expf(-decay / SR), up = 1 / std::max(1.f, attack * SR), g = amp * sqrtf(q + .5f) * 1.6f;
    float e = 1, a = 0;
    size_t i0 = (size_t)(at * SR), n = std::min(w.size(), i0 + (size_t)((6.9f / decay + attack) * SR));
    for (size_t i = i0; i < n; i++) {
      if (a < 1)
        a = std::min(1.f, a + up);
      else
        e *= k;
      w[i] += s.bp(nz()) * e * a * g;
    }
  }
  // The pressure of an explosion: up at once, down through nothing into a longer pull. T: seconds of the push.
  void shock(Wave &w, float at, float T, float amp, float b = 1.2f) {
    const size_t i0 = (size_t)(at * SR), n = (size_t)(T * 9 * SR) + 2;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float x = i / SR / T;
      w[i0 + i] += amp * (1 - x) * expf(-b * x);
    }
  }
  // A drum skin, a chest, a car body: a sine that falls from f0 to f1.
  void thump(Wave &w, float at, float f0, float f1, float drop_, float decay, float amp) {
    float ph = 0, e = 1, g = 1;
    const float ke = expf(-decay / SR), kg = expf(-drop_ / SR);
    for (size_t i = (size_t)(at * SR); i < w.size() && e > .001f; i++) {
      ph += (f1 + (f0 - f1) * g) / SR;
      ph -= floorf(ph);
      g *= kg;
      e *= ke;
      w[i] += osc(ph) * e * amp;
    }
  }
  // What hangs in the air after a bang: four bands of noise, the high ones gone first.
  void air(Wave &w, float at, float T, float amp, float bright = 1) {
    static const float f[] = {170, 640, 2100, 5600}, d[] = {1, .8f, .5f, .3f}, a[] = {1.1f, .9f, .6f, .34f};
    for (int k = 0; k < 4; k++) puff(w, at, f[k], .5f, 4.6f / (T * d[k]), amp * a[k] * (k > 1 ? bright : 1), .003f);
  }
  // Something metal and stiff knocks against something like it.
  void clack(Wave &w,float at,float p,float amp,float ring_=1){
    hardware(w,at,amp,p,ring_);
    particle(w,at+.0002f,3880*p,amp*.38f,2.1f);
  }
  // Two parts sliding on each other.
  void rub(Wave &w, float at, float d, float f0, float f1, float amp, float rough = .5f) {
    Svf a, b;
    size_t i0 = (size_t)(at * SR), n = (size_t)(d * SR);
    float g = 1;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float u = (float)i / n;
      if (i % 32 == 0) {
        a.set(lerpM(f0, f1, u), 1.6f);
        b.set(lerpM(f0, f1, u) * 2.3f, 1.2f);
        g += (r.r(1 - rough, 1 + rough) - g) * .4f;
      }
      const float x = nz();
      w[i0 + i] += (a.bp(x) + .5f * b.bp(x)) * g * amp * smooth(0, .12f, u) * smooth(1, .8f, u);
    }
  }
  // Wet things: bubbles that open and close in a slap of low noise.
  void wet(Wave &w, float at, float T, int n, float amp, float f0 = 260, float f1 = 1500) {
    for (int k = 0; k < n; k++) {
      const float u = r.f(), t = at + T * u * u, f = f0 * powf(f1 / f0, r.f()), a = amp * r.r(.2f, 1) * (1 - .7f * u), up = r.r(-7, 7), dc = r.r(75, 210);
      float ph = 0, e = 1;
      const float ke = expf(-dc / SR);
      const size_t i0 = (size_t)(t * SR);
      for (size_t i = i0; i < w.size() && e > .004f; i++) {
        const float q = (i - i0) / SR;
        ph += f * std::max(.3f, 1 + q * up) / SR;
        ph -= floorf(ph);
        e *= ke;
        w[i] += (osc(ph) * .8f + nz() * .5f) * e * a * 1.5f * std::min(1.f, q * 1400);
      }
    }
  }
  void squelch(Wave &w, float at, float T, float amp, float f0 = 1500, float f1 = 320) {  // noise through a mouth that closes, with lumps in it
    Svf a, b;
    size_t i0 = (size_t)(at * SR), n = (size_t)(T * SR);
    float g = .5f, tg = 1;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float u = (float)i / n;
      if (i % 32 == 0) {
        const float f = f1 + (f0 - f1) * (1 - u) * (1 - u);
        a.set(f * (1 + .25f * g), 3.2f);
        b.set(f * 2.7f, 2.2f);
        if (r.chance(.10f)) tg = r.r(.05f, 1.6f);
        g += (tg - g) * .35f;
      }
      const float x = nz();
      w[i0 + i] += (a.bp(x) * 1.3f + b.bp(x) * .5f) * g * amp * smooth(0, .02f, u) * powf(1 - u, 1.3f);
    }
  }
  void snap(Wave &w, float at, float amp, float p = 1, int n = 5, float T = .03f) {  // bone: a few dry cracks, very close together
    for (int k = 0; k < n; k++) {
      const float t = at + (k ? T * r.f() : 0), a = amp * (k ? r.r(.3f, .9f) : 1), f = r.r(800, 1500) * p;
      particle(w,t,f*1.7f,a,r.r(1.5f,3.4f));
      particle(w,t+.00045f,f*.69f,a*.88f,r.r(3.4f,5.9f));
    }
  }
  void ceramicChip(Wave &w,float t,float f,float amp){
    particle(w,t,f*.82f,amp*1.25f,r.r(1.45f,3.6f));
    if(r.chance(.32f))particle(w,t+.002f,f*.39f,amp*.45f,4.5f);
  }
  void crackle(Wave &w, float at, float T, float rate, float amp, float hum = 120) {  // electricity: snaps that crowd where the mains wave is high
    const size_t i0 = (size_t)(at * SR), n = (size_t)(T * SR);
    Svf a, b;
    a.set(3600, .6f);
    b.set(900, .8f);
    float e = 0;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float t = i / SR, u = t / T, m = fabsf(osc(t * hum * .5f));
      if (.5f + .5f * nz() < rate / SR * 3 * m * m) e = r.r(.3f, 1.3f);
      e *= .985f;
      const float x = nz() * e;
      w[i0 + i] += (a.bp(x) * 2.4f + b.bp(x) * 1.2f + e * .15f * (m - .5f)) * amp * (1 - u * u) * std::min(1.f, t * 2000);
    }
  }

  // Air that is torn once: a pressure wave no longer than a hair, and a scrap of noise behind it. bright: how near it is.
  void snapAir(Wave &w, float at, float amp, float bright = 1) {
    const float T = r.r(.00006f, .00030f) / bright, f = r.r(1900, 7600) * bright, d = r.r(500, 1700);
    shock(w, at, T, amp);
    puff(w, at, f, .5f, d, amp * r.r(.3f, .9f), .00005f);
  }
  // An arc fed by the mains: it dies at every zero of the current and strikes again as soon as the voltage has climbed high enough, 120 times a second and never
  // twice at the same moment. The channel gets longer and shorter; now and then it breaks off for a few beats and comes back with a bang.
  void arc(Wave &w, float at, float T, float amp, float fall, float miss = .06f) {
    float reach = 1, back = 1;
    int out_ = 0, half = 0;
    for (float t = 0; t < T; t += 1 / 120.f, half++) {
      reach += (r.r(.15f, 1.7f) - reach) * .4f;
      if (out_ > 0) {
        if (--out_ == 0) back = 1.9f;
        continue;
      }
      if (r.chance(miss)) {
        out_ = 1 + r.i(5);
        continue;
      }
      const float a = amp * reach * back * expf(-t * fall) * (half & 1 ? .62f : 1);
      back = 1;
      float q = at + t + r.r(0, .0016f);
      for (int k = 0, n = 1 + r.i(4); k < n; k++) {
        const float g = k ? r.r(.15f, .7f) : 1;
        snapAir(w, q, a * g);
        q += r.r(.0003f, .0021f);
      }
    }
  }
  // Corona: small snaps that come when they like, only that the voltage has to be up, and it is 120 times a second. rate: how many a second at the start and at the end.
  void corona(Wave &w, float at, float T, float rate0, float rate1, float amp0, float amp1) {
    for (float t = 0; t < T;) {
      const float u = t / T, q = r.f(), m = fabsf(osc((at + t) * 60)), a = lerpM(amp0, amp1, u) * (.10f + .9f * q * q * q);  // many small ones, few big ones
      if (r.f() < m * m * m) snapAir(w, at + t, a, r.r(1, 1.8f));
      t += -logf(1 - .999f * r.f()) / lerpM(rate0, rate1, u * u) * .42f;
    }
  }
  // A pack of steel sheets in the field of a coil: 60 Hz pull them together 120 times a second, and they are not screwed tight. load: how much current at t.
  template <class F> void iron(Wave &w, float at, float T, float amp, F load) {
    static const float A[] = {.30f, 1, .34f, .80f, .30f, .62f, .26f, .46f, .20f, .32f, .14f, .24f};  // multiples of 60 Hz: the even ones lead
    static const float H[] = {587, 1043, 1710, 2590, 3870}, G[] = {1.5f, 1.2f, 1.0f, .8f, .5f};
    Svf s[5];
    for (int k = 0; k < 5; k++) s[k].set(H[k] * r.r(.94f, 1.06f), 7);
    float g[12], ph = r.f(), hit = 0, rub_ = 1, next = 0, L = 0;
    for (float &q : g) q = r.r(.6f, 1.2f);
    const size_t i0 = (size_t)(at * SR), n = (size_t)(T * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float t = i / SR;
      if (i % 64 == 0) {
        L = load(t);
        for (float &q : g) q = clampf(q + .16f * nz(), .25f, 1.6f);
      }
      ph += 60 / SR;
      ph -= floorf(ph);
      float x = 0;
      for (int k = 0; k < 12; k++) x += A[k] * g[k] * osc(ph * (k + 1) + .17f * k * k);
      if ((next -= 1 / SR) < 0) next = 1 / 120.f * r.r(.90f, 1.10f), hit = 1, rub_ = r.r(.2f, 1.5f);
      hit *= .990f;
      const float y = tanhf(x * (.7f + 1.1f * L)), e = nz() * hit * rub_ * L;
      float z = 0;
      for (int k = 0; k < 5; k++) z += s[k].bp(e + .10f * (y - .4f * x)) * G[k];
      w[i0 + i] += (y * .42f + z * 3.2f * (.3f + L)) * L * amp;
    }
  }

  // ---- the dead: a throat that is not looked after any more. Pulses that limp, folds that flap, breath and liquid in the way
  struct Throat {
    float dur, f0, f1, f2;  // pitch at the start, in the middle, at the end
    int a, b, c;            // vowels: 0 ah 1 eh 2 ee 3 oh 4 oo 5 ae 6 closed
    float size = .9f, rasp = .5f, sub = .5f, breath = .25f, wetness = .3f, drive_ = 2, flapHz = 23;  // flapHz: 60 and more is what makes a scream alarming
  };
  void throat(Wave &w, float at, const Throat &q, float amp) {
    static const float V[7][3] = {{760, 1180, 2500}, {560, 1750, 2480}, {330, 2150, 2950}, {500, 880, 2400}, {330, 800, 2250}, {710, 1600, 2420}, {260, 1000, 2150}};
    Svf F[4], B;
    const size_t i0 = (size_t)(at * SR), n = (size_t)(q.dur * SR);
    float ph = r.f(), prev = 0, hit = 1, stretch = 1, flap = r.f(), gate = 1, gateTo = 1, jit = 0, e = 0, push = 1, pushTo = 1, lift = 1;
    int beat = 0;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float u = (float)i / n, t = i / SR;
      if (i % 32 == 0) {
        const float x = u * 2;
        const float *A = V[x < 1 ? q.a : q.b], *C = V[x < 1 ? q.b : q.c], k = smooth(0, 1, x < 1 ? x : x - 1), wob = 1 + .05f * osc(t * 3.1f + flap);
        F[0].set(lerpM(A[0], C[0], k) * q.size * wob, 5);
        F[1].set(lerpM(A[1], C[1], k) * q.size / wob, 7);
        F[2].set(lerpM(A[2], C[2], k) * q.size, 8);
        F[3].set(3400 * q.size, 6);
        B.set(1500 * q.size, .6f);
        jit = .95f * jit + .02f * nz();
        if (r.chance(.05f)) gateTo = r.r(1 - q.wetness * 1.5f, 1.15f);
        gate += (gateTo - gate) * .25f;
        if (r.chance(.012f)) pushTo = r.r(.45f, 1.25f), lift = r.chance(.3f) ? r.r(.82f, 1.22f) : 1;
        push += (pushTo - push) * .035f;
        e = powf(smooth(0, .16f, u), .7f) * smooth(1, .55f, u) * push;
      }
      const float f = (u < .5f ? lerpM(q.f0, q.f1, smooth(0, .5f, u)) : lerpM(q.f1, q.f2, smooth(.5f, 1, u))) * (1 + jit) * stretch * (.80f + .20f * push) * lerpM(1, lift, q.rasp);
      ph += f / SR;
      if (ph >= 1) {
        ph -= 1;
        beat++;
        hit = 1 - q.rasp * .8f * r.f() - (beat & 1 ? q.sub * .7f : 0);
        stretch = 1 + q.rasp * .16f * nz() + (beat & 1 ? .05f * q.sub : 0);
      }
      flap += (q.flapHz * (1 + 4 * jit)) / SR;
      const float g = ph < .40f ? .5f - .5f * cosf(PI * ph / .40f) : ph < .54f ? cosf(PI * .5f * (ph - .40f) / .14f) : 0;
      const float fold = 1 - q.rasp * .55f * (.5f + .5f * osc(flap)), x = nz();
      float s = (g - prev) * SR / std::max(50.f, f) * .17f * hit;
      prev = g;
      s = tanhf((s * fold + x * q.breath * (.25f + .9f * g)) * q.drive_);
      const float y = F[0].bp(s) + .75f * F[1].bp(s) + .5f * F[2].bp(s) + .34f * F[3].bp(s) + B.bp(x) * q.breath * .22f;
      w[i0 + i] += tanhf(y * 1.6f) * e * std::max(0.f, gate) * amp;
    }
    if (q.wetness > 0) wet(w, at + q.dur * .1f, q.dur * .85f, (int)(q.dur * 26 * q.wetness), amp * .20f * q.wetness, 190, 900);
  }
  // ---- a throat, built instead of drawn. Two vocal folds, each a heavy lower and a light upper lump on springs, that the breath throws apart and that slap shut again (after Steinecke
  // and Herzel); one of them is slack, so they quarrel about the beat, double it, lose it and fall silent by themselves when the air gives out. Above them the false folds, which
  // flap at about half the pace: that is the growl. Then a tube of some two dozen rings, 8 mm each, up to the lips: voice, breath and slime all have to go through it, so jaw and
  // tongue move every resonance at once.
  struct Soul {
    int rings;                       // from the folds to the lips: 22 a man, 27 a giant, 19 a woman
    float slack;                     // tension of one fold against the other: 1 healthy, under .6 they no longer agree
    float growl, beat;               // how far the false folds close, how often in a turn of the pitch
    float air, rasp;                 // breath at the folds, and what the root of the tongue scrapes off it
    float phlegm, ragged, dark;      // bubbles; how much one turn differs from the next; 1 a bright voice, .1 a buried one
    bool sucks = false;              // the air goes in: it hisses between tongue and teeth instead
  };
  struct Moan {
    float dur, hz[5], push[5];  // pitch, and the pressure of the lungs, at five even moments: 1 talks, 2 shouts, under .3 the folds stand still and only air comes
    int say[4];                 // the shapes the mouth goes through: 0 ah, 1 uh, 2 oh, 3 oo, 4 eh, 5 ih with the teeth bared, 6 shut, 7 the jaw hangs
    float sip = 0;              // seconds of breath drawn before it
  };
  void gullet(Wave &w, float at, const Soul &q, const Moan &m, float amp) {
    static const float V[8][10] = {{.35f, .32f, .9f, .40f, .35f, 1.2f, 2.9f, 6.0f, 5.0f, 4.8f}, {.30f, .30f, 1.1f, .8f, .8f, 1.3f, 2.4f, 3.0f, 2.2f, 1.9f},  // square centimetres, ten places from the folds to the lips
                                   {.40f, .35f, 1.0f, .5f, .55f, 1.6f, 3.6f, 5.2f, 2.8f, 1.1f}, {.40f, .50f, 2.6f, 4.4f, 3.4f, 1.1f, .8f, 2.6f, 3.0f, .35f},
                                   {.30f, .32f, 1.5f, 1.5f, 1.6f, 1.9f, 2.2f, 2.9f, 3.6f, 4.2f}, {.33f, .40f, 2.6f, 3.2f, 2.9f, 1.7f, 1.1f, 1.2f, 1.7f, 2.2f},
                                   {.35f, .32f, 1.2f, .9f, .9f, 1.5f, 2.6f, 2.8f, 1.4f, .10f}, {.33f, .32f, .7f, .30f, .32f, 1.3f, 3.2f, 6.5f, 7.0f, 8.0f}};
    enum { MOST = 28 };
    const int N = std::min(q.rings, (int)MOST), back = N * (q.sucks ? 16 : 11) / 20;
    const size_t i0 = (size_t)(at * SR), n = (size_t)(m.dur * SR);
    float shape[4][MOST], bend[MOST] = {}, wob[10] = {}, up[2][MOST] = {}, down[2][MOST] = {};
    for (int s = 0; s < 4; s++)
      for (int j = 0; j < N; j++) {
        const float x = 9.f * j / (N - 1);
        const int c = std::min(8, (int)x);
        shape[s][j] = sqrtf(lerpM(V[m.say[s]][c], V[m.say[s]][c + 1], x - c));
      }
    const float kick = .01f + .05f * m.push[0], turn[3] = {r.r(.8f, 1.25f), r.r(.8f, 1.25f), r.r(.8f, 1.25f)}, turns = turn[0] + turn[1] + turn[2];
    float x[4] = {kick, 0, kick * 1.2f, 0}, v[4] = {};  // left below, left above, right below, right above
    float slack = q.slack, slackTo = slack, crack = 1, crackTo = 1, crackT = 0, shake = 0, lung = 0, hz = 0, pace = 0, ajar = .78f, blow = 0, mouth = 1;
    float tight = 1, gust = 1, stuck = 0, flap = r.f(), flapHz = 1, flapBy = 0, film = 1, filmTo = 1, tilt = 0, was = 0, hiss = 0, hush = 0, lip = 0, pop = 0, popHz = 0, popK = 0, popPh = 0;
    bool shut = true;
    Svf chest;
    chest.set(170, .8f);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float u = (float)i / n;
      if (i % 32 == 0) {
        const int c = std::min(3, (int)(u * 4));
        const float y = u * 4 - c;
        if ((crackT -= 32 / SR) < 0) {  // his voice gives way, or finds itself again
          crackT = r.r(.05f, .5f) / (.3f + q.ragged);
          crackTo = r.chance(.3f * q.ragged) ? r.r(.62f, 1.30f) : r.r(1 - .10f * q.ragged, 1 + .06f * q.ragged);
          slackTo = q.slack * r.r(1 - .2f * q.ragged, 1 + .2f * q.ragged);
        }
        crack += (crackTo - crack) * .10f, slack += (slackTo - slack) * .05f, shake = .93f * shake + .10f * nz();
        lung = std::max(0.f, lerpM(m.push[c], m.push[c + 1], smooth(0, 1, y))) * std::max(.2f, 1 + q.ragged * shake);
        hz = lerpM(m.hz[c], m.hz[c + 1], y) * crack * (1 + .10f * q.ragged * shake) * (.82f + .18f * std::min(1.4f, lung));
        pace = hz / (147 * powf(slack, 1.15f)) * 1000 / SR;  // these folds beat 147 times a second when time runs as usual
        ajar = .78f - .55f * smooth(.45f, .15f, lung), blow = smooth(0, .2f, lung);  // a throat that only breathes stands open, and nothing rings in it
        float z = u * turns, area[MOST];
        int s = 0;
        while (s < 2 && z > turn[s]) z -= turn[s++];
        z = smooth(.05f, .95f, z / turn[s]);
        for (float &b : wob) b = .985f * b + .03f * nz();
        for (int j = 0; j < N; j++) {
          const float g = 9.f * j / (N - 1);
          const int e = std::min(8, (int)g);
          const float d = lerpM(shape[s][j], shape[s + 1][j], z) * (1 + lerpM(wob[e], wob[e + 1], g - e));
          area[j] = d * d + .01f;
          if (j) bend[j] = (area[j - 1] - area[j]) / (area[j - 1] + area[j]);
        }
        mouth = sqrtf(sqrtf(area[N - 1]));
      }
      // the folds, in centimetres, grams and thousandths of a second
      const float P = .0085f * lung * gust, rest = .06f * smooth(.55f, .15f, lung) - .01f, a = rest + 1.4f * (x[0] + x[2]), b = rest + 1.4f * (x[1] + x[3]), open = std::max(0.f, std::min(a, b));
      if (stuck > 0)
        stuck -= 1 / SR;
      else {
        const float dt = pace * tight, lift = a > 0 ? .35f * P * (1 - (open / a) * (open / a)) : 0;
        for (int s = 0; s < 4; s += 2) {
          const float t = s ? slack : 1, c = t * .025f * (x[s] - x[s + 1]);
          v[s] += dt * t * 8 * (lift - .02f * v[s] - t * .08f * x[s] - c - (a < 0 ? t * .0857f * a : 0));
          v[s + 1] += dt * t * 40 * (-.02f * v[s + 1] - t * .008f * x[s + 1] + c - (b < 0 ? t * .00857f * b : 0));
        }
        for (int j = 0; j < 4; j++) x[j] += dt * v[j];
      }
      if (open > 0)
        shut = false;
      else if (!shut) {  // they meet. No turn is like the last, and sometimes they stick
        shut = true;
        tight = 1 + .11f * q.ragged * nz(), gust = 1 + .32f * q.ragged * nz();
        if (r.chance(q.phlegm * .25f)) stuck = r.r(.002f, .02f) * q.phlegm;
      }
      if ((flap += hz * q.beat * flapHz / SR) >= 1) flap -= 1, flapHz = r.r(.75f, 1.3f), flapBy = q.growl * r.r(.45f, 1.1f);
      const float f = flap < .62f ? sinf(PI * flap / .62f) : 0, gate = std::max(.03f, 1 - flapBy * f * f);
      if (r.chance(q.phlegm * 30 / SR * lung)) popHz = r.r(240, 900), pop = r.r(.3f, 1) * std::min(1.f, .3f + lung), popK = expf(-r.r(70, 190) / SR), popPh = 0, filmTo = r.r(0, .6f);  // slime closes the way, then a bubble goes up in it
      filmTo += (1 - filmTo) * .003f, film += (filmTo - film) * .02f;
      const float flow = sqrtf(P * 1770) * open * gate * film;
      tilt += (flow - tilt) * q.dark;
      hiss += ((flow + sqrtf(lung) * .06f * gate) * blow * nz() - hiss) * .30f, hush += (hiss - hush) * .30f;
      const float in = (tilt - was) * 9 + hush * q.air * .30f, scrape = hiss * q.rasp * .22f * gate;
      was = tilt;
      // one ring further, up and down
      const float *U = up[i & 1], *D = down[i & 1];
      float *Un = up[~i & 1], *Dn = down[~i & 1];
      Un[0] = in + D[0] * (ajar - 1.2f * std::min(.4f, open));
      for (int j = 1; j < N; j++) {
        const float d = bend[j] * (U[j - 1] + D[j]);
        Un[j] = (U[j - 1] - d) * .9945f;
        Dn[j - 1] = (D[j] + d) * .9945f;
      }
      lip += (U[N - 1] - lip) * .55f;
      Dn[N - 1] = -.88f * lip;
      Un[back] += scrape, Dn[back] += scrape;
      if (pop > .01f) {
        popPh += popHz / SR, popHz *= 1.0002f, popPh -= floorf(popPh), pop *= popK;
        const float y = osc(popPh) * pop * q.phlegm * .022f;
        Un[N / 4] += y, Dn[N / 4] += y;
      }
      w[i0 + i] += (U[N - 1] * mouth * .5f + chest.lp(in) * .4f) * amp * std::min(1.f, std::min(i * .003f, (n - i) * .0005f));
    }
  }
  // A throat as wide as a sewer. No engine: the folds are too heavy to keep time, so every beat has its own length and weight, some do not come at all, and what one hears most is
  // the wind over them. up, top, down: pitch when it starts, at its height, at the end. The mouth opens and shuts over it
  void maw(Wave &w, float at, float dur, float up, float top, float down, float size, float amp) {
    static const float O[3][5] = {{300, 640, 1500, 2350, 3300}, {720, 1130, 2150, 2900, 3700}, {420, 820, 1750, 2500, 3400}}, Q[] = {4.2f, 6, 7, 7, 7}, A[] = {1.0f, 1.25f, 1.0f, .7f, .45f};
    Svf F[5], chest[2], low, wind;
    chest[0].set(78, 2.2f), chest[1].set(151, 2.0f);
    const size_t i0 = (size_t)(at * SR), n = (size_t)(dur * SR);
    float ph = 0, T = 1 / up, hit = 1, side = -1, e = 0, push = 1, pushTo = 1, open = 0, wander = 0, storm = 0, stormTo = 0, br = 0, was = 0, flap = 0, fph = 0;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      const float u = (float)i / n;
      if (i % 32 == 0) {
        open = smooth(.02f, .19f, u) * smooth(1.02f, .60f, u);
        const float k = clampf(open * 1.15f, 0, 1);
        for (int q = 0; q < 5; q++) {
          const float a = lerpM(O[u < .4f ? 0 : 2][q], O[1][q], k);
          F[q].set(a * size * (1 + .03f * wander), Q[q]);
        }
        low.set(600 + 5200 * open, .6f), wind.set((900 + 900 * open) * size, .6f);
        wander = clampf(wander + .07f * nz(), -1, 1) * .995f;
        if (r.chance(.030f)) pushTo = r.r(.35f, 1.3f);
        push += (pushTo - push) * .07f;
        if (r.chance(.010f)) stormTo = r.chance(.5f) ? r.r(.5f, 1) : r.r(0, .3f);  // now and then the folds lose each other altogether
        storm += (stormTo - storm) * .06f;
        e = powf(smooth(0, .07f, u), .7f) * powf(smooth(1, .50f, u), 1.2f) * push;
      }
      ph += 1 / (T * SR);
      if (ph >= 1) {
        ph -= 1;
        const float f = (u < .30f ? lerpM(up, top, smooth(0, .30f, u)) : lerpM(top, down, smooth(.30f, .95f, u))) * (1 + .05f * wander) * (.85f + .15f * push);
        T = 1 / f * (1 + (.03f + .17f * storm) * nz() + .05f * side);
        side = -side;
        hit = std::max(0.f, 1 + (.16f + .50f * storm) * nz() + .28f * side);
        if (r.chance(.05f + .10f * storm)) hit *= .15f;
      }
      const float o = ph < .46f ? .5f - .5f * cosf(PI * ph / .46f) : ph < .62f ? cosf(PI * .5f * (ph - .46f) / .16f) : 0, x = nz();
      br = br * .82f + x * .18f;
      fph += (.37f / T) * (1 + .5f * wander) / SR;  // the flaps above the folds beat against them, a little slower than every other time
      fph -= floorf(fph);
      flap = osc(fph);
      const float d = ((o - was) * SR * T * .20f - .35f * o) * hit * (1 - .55f * flap * flap);
      was = o;
      const float s = tanhf((d + x * (.10f + .75f * o * hit) * (.35f + .55f * storm) + br * .3f) * (1.1f + 1.4f * open));
      float y = 0;
      for (int q = 0; q < 5; q++) y += F[q].bp(s) * A[q];
      y += (chest[0].bp(s + br * 2) * .9f + chest[1].bp(s) * .45f) + wind.bp(x) * .30f * (.3f + o);
      w[i0 + i] += low.lp(tanhf(y * 1.1f)) * e * amp;
    }
  }
  // The dead talk. The machine that says the words only shows the mouth what to do; the voice is a groan out of the throat above. In eighteen bands: what the words do there, the groan does.
  // under: how much of the bare groan runs beneath
  void mutter(Wave &w, float at, const Wave &words, const Wave &groan, float under) {
    float m = 1e-6f, g = 1e-6f;
    for (float v : words) m = std::max(m, fabsf(v));
    for (float v : groan) g = std::max(g, fabsf(v));
    const size_t i0 = (size_t)(at * SR), n = std::min(std::min(words.size(), groan.size()), w.size() - i0);
    const float fast = 1 - expf(-1 / (.007f * SR)), slow = 1 - expf(-1 / (.055f * SR));
    Wave air(n);
    for (float &v : air) v = nz() * .035f;
    for (int b = 0; b < 18; b++) {
      const float f = 150 * powf(6200 / 150.f, b / 17.f), hiss = smooth(1800, 5000, f), soft = 1 - .3f * smooth(3000, 4800, f);
      Svf s0, s1, v0, v1;
      s0.set(f, 3.6f), s1.set(f, 3.6f), v0.set(f, 3.6f), v1.set(f, 3.6f);
      float es = 0, ev = 0;
      for (size_t i = 0; i < n; i++) {
        const float a = s1.bp(s0.bp(words[i] / m)), c = v1.bp(v0.bp(groan[i] / g + air[i] * (1 + 2 * hiss)));
        es += (fabsf(a) - es) * fast, ev += (fabsf(c) - ev) * slow;
        w[i0 + i] += c / (ev + .0015f) * es * soft;
      }
    }
    for (size_t i = 0; i < n; i++) w[i0 + i] += groan[i] / g * under;
  }
  void moan(Wave &w, float at, const Soul &q, Moan m, float k = 1) {  // the same person never does it twice the same way
    for (float &f : m.hz) f *= k * r.r(.96f, 1.04f);
    if (m.sip > 0) {
      Soul b = q;
      b.rings -= 1, b.slack = 1, b.growl = .5f, b.beat = .45f, b.air = 4, b.rasp = 3, b.phlegm *= .5f, b.ragged = .8f, b.dark = .3f, b.sucks = true;
      gullet(w, at, b, {m.sip, {60, 70, 80, 90, 70}, {0, .11f, .19f, .27f, .1f}, {6, 1, 4, 2}}, .5f);
      m.push[0] *= .5f;  // the chest turns round while the last of it still goes in, and the folds need a moment to find each other
    }
    gullet(w, at + m.sip * .9f, q, m, 1);
  }
  void utter(Wave w, float press, float peak, float edge = 0, float echo = 0) {  // edge: what carries down a tunnel
    bump(w, 2900, .8f, edge), level(w, 1), squash(w, press), lopass(w, 5600, .6f);  // nothing that comes out of a chest hisses like a tyre
    if (echo > 0) room(w, echo);
    put(std::move(w), peak);
  }

  // The brass rim and the lighter plastic end reach the ground separately.
  void cartridge(Wave &w,float at,float f,float amp,int hops,bool brass) {
    float gap=brass?r.r(.091f,.147f):r.r(.083f,.129f);
    for(int k=0;k<hops&&at<w.size()/SR;++k){
      const float a=amp*r.r(.74f,1.f);
      particle(w,at,f*r.r(.80f,1.09f),a,brass?2.45f:4.15f);
      particle(w,at+.0003f,brass?1190:690,a*.92f,5.3f);
      if(!brass||r.chance(.47f))
        particle(w,at+std::min(.65f*gap,r.r(.005f,.023f)),brass?2070:970,a*.55f,brass?2.7f:4.9f);
      at+=gap; gap*=r.r(.54f,.72f); amp*=r.r(.54f,.71f); f*=.95f;
    }
    for(int k=0;k<9&&at<w.size()/SR;++k){
      particle(w,at,r.r(1240,2600),amp*.46f,r.r(1.2f,2.4f));
      at+=r.r(.006f,.020f);amp*=.78f;
    }
  }
  // Sparse contact tracks let a slide catch on a rough surface.
  void tap(Wave &x, float at, float T, float amp) {  // a push of T seconds: the harder the two are, the shorter, and the brighter what it wakes
    const int n = std::max(2, (int)(T * SR));
    const size_t i0 = (size_t)(at * SR);
    for (int i = 0; i < n && i0 + i < x.size(); i++) x[i0 + i] += amp * sinf(PI * (i + .5f) / n) * (1 + .8f * nz()) * 1.57f / n;
  }
  void chatter(Wave &x, float at, float T, float amp, int n, float spread) {  // one blow, and the handful of small ones that belong to it
    tap(x, at, T, amp);
    for (int k = 0; k < n; k++) {
      const float u = r.f();
      tap(x, at + .0006f + spread * u, T * r.r(.4f, .9f), amp * r.r(.15f, .65f) * (1 - .6f * u));
    }
  }
  void drag(Wave &x, float at, float d, float rate0, float rate1, float T, float amp) {  // two parts slide on each other: a crowd of small catches, thicker and thinner
    float g = 1;
    for (float t = at; t < at + d;) {
      const float u = (t - at) / d;
      g += (r.r(0, 1.9f) - g) * .12f;
      tap(x, t, T * r.r(.5f, 1.6f), amp * g * r.r(.1f, 1) * std::min(1.f, u * 6) * std::min(1.f, (1 - u) * 8));
      t -= logf(1 - .999f * r.f()) / lerpM(rate0, rate1, u);
    }
  }
  void contacts(Wave &w,const Wave &x,float colour,float amp){
    // Integrate the short pressure impulses written by chatter/drag. Each
    // discrete contact makes its own dry, unpitched impact.
    for(size_t i=0;i<x.size();){
      if(x[i]<=0){++i;continue;}
      float energy=0;
      const float t=float(i)/SR;
      do {energy+=x[i++];} while(i<x.size()&&x[i]>0);
      particle(w,t,colour*r.r(.74f,1.28f),amp*std::min(energy,2.f),r.r(2.0f,4.8f));
    }
  }
  void clash(Wave &w, float at, float T, int n, float lo, float hi, float decay, float amp) {  // not one blow but a scuffle: corners meet one after the other, each with a colour of its own
    for (int k = 0; k < n; k++) {
      const float u = k ? r.f() : 0, f = lo * powf(hi / lo, k ? r.f() : .6f);
      particle(w,at+T*u*u,f,amp*(k?r.r(.25f,.8f)*(1-.5f*u):1),1300.f/decay*r.r(.77f,1.12f));
    }
  }
  void grit(Wave &w, float at, float T, int n, float amp, float lo = 2200, float hi = 7500) {  // crumbs of glaze and mortar: ticks without a note, most of them early
    for (int k = 0; k < n; k++) {
      const float u = r.f();
      particle(w,at+T*u*u,r.r(lo,hi)*.81f,amp*r.r(.1f,1)*r.r(.3f,1)*(1-.6f*u),r.r(1.24f,3.75f));
    }
  }

  void gun(Wave &w, float T, float crack, float body, float bodyHz, float bodyDecay, float lowHz, float low, float g) {
    shock(w, 0, T, 2.3f);
    shock(w, .0013f, T * .8f, -.6f);  // off the floor
    shock(w, .0037f, T * 1.3f, .35f);
    puff(w, 0, 3600 * r.r(.92f, 1.08f), .35f, 260, 2.3f * crack);
    puff(w, 0, 8200, .5f, 340, 1.5f * crack);
    puff(w, .0004f, bodyHz * r.r(.93f, 1.07f), .45f, bodyDecay, 2.4f * body, .0003f);
    puff(w, .0007f, bodyHz * .42f, .55f, bodyDecay * .62f, 2.1f * body, .0006f);
    puff(w, .001f, lowHz * 1.7f, .7f, bodyDecay * .42f, 1.5f * low, .001f);
    thump(w, 0, lowHz * 3.1f, lowHz, 85, bodyDecay * .85f, low);
    squash(w, g);
  }
  void pa(Wave &w, float from);
  std::vector<Wave> below(int kind);
  void voices(int kind);  // the dead
  void things(int kind);  // trains, water, signals
  void kit();             // what the band below plays on
  void street(int kind);  // the city's own guns, crashes, glass, steps, blows and weather, taken again
  std::vector<Wave> get(int kind) {
    std::vector<Wave> o = below(kind);
    if (o.empty()) street(kind), o = std::move(out);
    return o.empty() ? Noises::get(kind) : o;
  }
};

// What the voice on the platform says. The words as they are written, and as the speech machine wants them.
static const char *const PA_LINES[][2] = {
    {"Attention riders: the downtown local is delayed due to a minor disagreement on the platform.",
     "Et'enSEn R'aIdrz, DE d'auntaun l'okEl Iz dIl'eId, d'u tu E m'aInr dIsEgR'imEnt, On DE pl'AtfORm"},
    {"Good evening. Metro Transit reminds you that biting fellow passengers violates Rule 14.",
     "gUd 'ivnIN, m'etRo tR'AnzIt RIm'aIndz yu, DEt b'aItIN f'elo p'AsEnjrz, v'aIEleIts R'ul f'ORt'in"},
    {"Stand clear of the closing doors, please. And the open doors. Honestly, stand clear of all doors.",
     "stAnd kl'iR Uv DE kl'ozIN d'ORz pl'iz, And Di 'opEn d'ORz, 'anEstli, stAnd kl'iR Uv 'O:l d'ORz"},
    {"The fare remains $1.50 for all living passengers.", "DE f'eR Rim'einz w'Un f'Ifti, fOR 'Ol l'IvIN p'AsEnjrz"},
    {"An express train is bypassing this stop because the driver did not like the look of it.",
     "An EkspR'es tR'eIn Iz b'aIpAsIN DIs st'ap, bIk'Oz DE dR'aIvr dId n'at laIk DE l'uk Uv It"},
    {"Unauthorized rocket use on the mezzanine will be reported to your supervisor.",
     "Un'OTERaIzd R'akIt y'us, On DE m'ezEnin, wIl bi RIp'ORtId, tu yOR s'uprvaIzr"},
    {"Please do not touch the third rail or each other.", "pl'iz du n'at t'UC DE T'rd R'eIl, OR 'iC 'UDr"},
    {"Thank you for riding Metro Transit. Please exit through the hole in the north wall.",
     "T'ANk yu fOR R'aIdIN m'etRo tR'AnzIt, pl'iz 'egzIt TRu DE h'ol, In DE n'ORT w'Ol"}};
// Dispatch, over the radio on his belt. The order is Marcy's in 10_under_api.inc.
static const char *const MARCY_LINES[] = {
    "n'ekst tR'eIn ER'aIvIN, gEt 'On It fOR h'ARdr w'rk And b'etr p'eI, OR t'eIk DE st'eRz, And DE m'UnI",  // Next train arriving. Get on it for harder work and better pay, or take the stairs and the money.
    "n'ekst tR'eIn ER'aIvIN",
    "l'Ast k'Ol, DE tR'eIn wIl n'at w'eIt, huevr Iz On DeR w'eI d'aun, wIl n'at 'iDr",  // Last call. The train will not wait. Whoever is on their way down will not either.
    "C'ipt w'Ol t'aIl, hIst'ORIk, 'aI Am st'Il k'auntIN",  // Chipped wall tile, historic. I am still counting.
    "DE s'Iti s'endz Its RIg'ARdz, And E m'An wIT E kl'ipbORd",  // The city sends its regards and a man with a clipboard.
    "DAt wUz l'odb'eRIN, yu p'eI E sl'aIs Uv It, 'aI p'eI En Et'rni",  // That was load-bearing. You pay a slice of it, I pay an attorney.
    "yOR tR'eIn Iz w'eItIN, gEt 'On It fOR h'ARdr w'rk And b'etr p'eI, OR t'eIk DE st'eRz, And DE m'UnI",  // Your train is waiting, and the rest as above.
    "yOR tR'eIn Iz w'eItIN"};
void Smith::pa(Wave &w, float from) {  // a horn speaker under a ceiling, and three more of them further down the platform
  Svf a, b, c, d;
  a.set(560, .7f);
  b.set(3300, .8f);
  c.set(1150, 2.2f);
  d.set(2350, 3);
  float m = 1e-6f, hold = 0;
  for (float v : w) m = std::max(m, fabsf(v));
  const size_t i0 = (size_t)(from * SR);
  for (size_t i = 0; i < w.size(); i++) {
    float x = tanhf(w[i] / m * 4.2f) * .6f;
    if (i > i0) x += nz() * .012f;
    if (i % 3 == 0) hold = x;
    x = b.lp(a.hp(lerpM(x, hold, .5f)));
    w[i] = tanhf((x + c.bp(x) * 1.1f + d.bp(x) * 1.3f) * 1.7f);
  }
  Wave dry = w;
  static const float at[] = {.043f, .097f, .171f, .262f}, g[] = {.36f, .22f, .12f, .06f};
  for (int k = 0; k < 4; k++) {
    Wave e = dry;
    lopass(e, 2400 - 420 * k);
    lay(w, at[k], e, g[k]);
  }
}
std::vector<Wave> Smith::below(int kind) {
  out.clear();
  switch (kind) {
    // ---- guns
    case SX_PISTOL9:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.62f);
        static const float T[] = {.00057f, .00048f, .00064f, .00054f}, B[] = {980, 1120, 860, 1030}, C[] = {1.20f, 1.34f, 1.10f, 1.26f}, L[] = {92, 101, 86, 96};  // no two loads burn alike
        gun(w, T[v], C[v], 1, B[v], 35 + 3 * v, L[v], 1.04f, 2.3f);
        Wave m = len(.62f);
        thump(m, .003f, 150, L[v] * .62f, 40, 26, .46f);
        roar(m, .003f, 5200, 420, 15, 8.2f, 1.08f, .85f);  // the hall answers in lumps
        puff(m, .004f, 170, .5f, 14, .30f, .003f), puff(m, .004f, 640, .5f, 18, .24f, .003f);
        clash(m, .036f + .008f * r.f(), .030f, 6, 1500, 6500, 420, .03f);  // the slide: hardly to be heard behind the bang, and it must not ring
        lay(w, 0, m);
        put(std::move(w), .97f);
      }
      break;
    case SX_SMG9:
      for (int v = 0; v < 6; v++) {
        Wave w = len(.40f);
        gun(w, .00036f, 1.15f, .9f, 1240, 84, 124, .70f, 1.8f);
        Wave m = len(.40f);
        air(m, .003f, .18f, .24f, .7f);
        clack(m, .026f + .002f * (v % 3), 1.3f, .15f, .8f);
        clack(m, .050f + .002f * (v % 3), 1.02f, .19f, .8f);
        lay(w, 0, m);
        put(std::move(w), .95f);
      }
      break;
    case SX_PUMP:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.35f);
        gun(w, .0011f, 1.05f, 1.5f, 640, 25, 52, 1.25f, 2.0f);
        thump(w, .004f, 120, 43, 26, 13, .55f);
        Wave m = len(1.35f);
        air(m, .006f, .85f, .55f, .9f);
        roar(m, .01f, 3800, 260, 9, 6, .5f, .5f);
        lay(w, 0, m);
        squash(w, 1.35f, .05f);
        put(std::move(w), 1);
      }
      break;
    case SX_RACK: {

      for (int v = 0; v < 3; v++) {  // the times are those of the hand on the pump: back at .14, home at .36
        Wave w = len(.62f), x = len(.62f);
        const float b = .128f + .008f * v, g = b + r.r(.072f, .088f), h = .345f + .010f * v;
        chatter(x, .002f, .0002f, .20f, 4, .014f);
        drag(x, .030f, b - .032f, 200, 1100, .00012f, .054f);
        chatter(x, b, .00015f, 1, 5, .009f), chatter(x, b + r.r(.016f, .024f), .00012f, .34f, 3, .010f);
        tap(x, b + r.r(.034f, .050f), .0002f, .12f);
        contacts(w,x,2540,.69f);
        std::fill(x.begin(), x.end(), 0.f);
        chatter(x, g, .0002f, .10f, 2, .008f);
        drag(x, g + .012f, h - g - .016f, 250, 1300, .00015f, .058f);
        chatter(x, g + r.r(.050f, .066f), .00015f, .26f, 3, .009f);  // the next shell is lifted
        chatter(x, h, .0002f, 1.35f, 6, .008f), chatter(x, h + r.r(.012f, .018f), .00015f, .65f, 4, .008f);  // shut, and the lock behind it
        for (int k = 0; k < 5; k++) tap(x, h + .034f + .11f * r.f(), .0002f, r.r(.03f, .12f));
        contacts(w,x,1780,.74f);
        rub(w, .020f, b - .024f, 1500, 3400, .05f, .98f), rub(w, b - .064f, .060f, 2100, 4600, .09f, .98f);  // the hand gets faster on the way
        rub(w, g + .008f, h - g - .014f, 3400, 1700, .05f, .98f), rub(w, h - .070f, .064f, 2900, 1900, .10f, .98f);
        clash(w, b, .016f, 8, 700, 6500, 260, 1.45f), puff(w, b, 420, .5f, 120, 1, .0004f), puff(w, b, 210, .8f, 75, 1.2f, .0006f);
        clash(w, h, .024f, 11, 520, 5200, 210, 1.7f), puff(w, h, 230, .6f, 80, 2.1f, .0006f), puff(w, h, 150, .8f, 60, 2.4f, .0008f);  // three kilos of gun behind it
        squash(w, 1.1f);
        put(std::move(w), .85f);
      }
    } break;
    case SX_SHELLIN:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.30f);
        puff(w, .004f, 1500 + 90 * v, 1.2f, 260, .5f);
        rub(w, .012f, .07f, 600 + 50 * v, 1500, .34f);
        for(int k=0;k<6;k++)particle(w,.02f+k*.009f,1650+190*k,.19f,2.3f);
        clack(w, .098f, .95f + .05f * v, .75f, .8f);
        particle(w,.098f,480+22*v,1.05f,5.8f);
        put(std::move(w), .7f);
      }
      break;
    case SX_MAGOUT:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.42f);
        clack(w, .004f, 1.5f, .5f, .6f);
        rub(w, .022f, .11f, 1300, 700, .5f, .7f);
        for(int k=0;k<5;k++)particle(w,.04f+.02f*k,r.r(2200,3700),.18f,2.6f);
        clack(w, .14f, 1.15f, .3f);
        puff(w, .20f, 480, .8f, 60, .35f, .004f);
        put(std::move(w), .65f);
      }
      break;
    case SX_MAGIN:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.40f);
        rub(w, .002f, .085f, 700, 1500, .45f, .7f);
        clack(w, .09f, .78f, 1.1f, 1.1f);
        ping(w, .09f, 188, 46, .9f);
        ping(w, .09f, 402, 62, .4f);
        clack(w, .104f, 1.4f, .4f);
        for(int k=0;k<4;k++)particle(w,.11f+.016f*k,r.r(1730,3250),.18f,2.9f);
        squash(w, 1.4f);
        put(std::move(w), .8f);
      }
      break;
    case SX_SLIDE:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.36f);
        rub(w, 0, .045f, 1800, 2900, .4f);
        clack(w, .05f, 1.15f, .55f);
        clack(w, .098f, .85f, 1.2f, 1.4f);
        ping(w, .098f, 290, 52, .6f);
        for(int k=0;k<7;k++)particle(w,.1f+k*.007f,2100+230*k,.13f/(1+.3f*k),2.6f);
        squash(w, 1.4f);
        put(std::move(w), .8f);
      }
      break;
    case SX_DRYFIRE: {

      for (int v = 0; v < 2; v++) {  // the trigger gives, the hammer falls, and everything on the gun that is loose says so
        Wave w = len(.16f), x = len(.16f);
        const float h = .009f + .003f * v;
        chatter(x, .001f, .0001f, .34f, 2, .003f);
        chatter(x, h, .0001f, 1, 6, .007f);
        for (int k = 0; k < 4; k++) tap(x, h + .010f + .045f * r.f(), .0001f, r.r(.04f, .18f));
        contacts(w,x,2930-120*v,.19f);
        clash(w, .001f, .003f, 2, 3000, 8000, 1300, .3f), clash(w, h, .008f, 6, 2200, 9000, 400, 1), puff(w, h, 800, .6f, 380, .5f, .0002f);
        squash(w, 1.1f);
        put(std::move(w), .55f);
      }
    } break;
    case SX_LAUNCH:
      for (int v = 0; v < 2; v++) {
        Wave w = len(2.1f);
        shock(w, 0, .0035f, 1.8f);
        puff(w, 0, 1300, .4f, 32, 2.2f);
        puff(w, .001f, 4600, .5f, 60, 1.2f);
        thump(w, 0, 200, 48, 24, 10, 1.2f);
        roar(w, .008f, 7000, 520, 5, 4.0f, 2.8f, .5f);
        squash(w, 1.8f);
        Wave m = len(2.1f);
        roar(m, .05f, 5200, 900, 1.9f, 2.4f, 1.3f, .9f);
        rub(m, .02f, .5f, 2600, 700, .5f, .9f);
        for (int k = 0; k < 50; k++) puff(m, .05f + 1.2f * r.f(), r.r(1500, 5000), .9f, 240, .25f * r.f());
        lay(w, 0, m, .7f);
        put(std::move(w), .97f);
      }
      break;
    case SX_ROCKETBANG:
      for (int v = 0; v < 3; v++) {
        Wave w = len(3.9f);
        shock(w, 0, .0085f, 2.4f, .9f);
        puff(w, 0, 2500, .35f, 46, 2.6f);
        puff(w, .0008f, 6800, .5f, 90, 1.3f);
        thump(w, 0, 190, 34, 13, 3.0f, 1.5f);
        thump(w, .05f, 98, 46, 5, 4.4f, .7f);
        puff(w, 0, 420, .4f, 14, 2.4f, .001f);
        roar(w, 0, 6800, 210, 3.3f, 1.9f, 4.4f, .6f);
        roar(w, .11f, 2600, 160, 1.7f, 1.6f, 2.4f, .9f);
        for (int k = 0; k < 40; k++) puff(w, .02f + .7f * r.f() * r.f(), r.r(300, 1700), .7f, r.r(30, 90), r.r(.2f, .8f), .001f);
        squash(w, 2.1f, .2f);
        Wave m = len(3.9f);
        for (int k = 0; k < 70; k++) {  // what went up comes down
          const float t = .45f + 2.7f * powf(r.f(), 1.5f), a = .5f * (1 - t / 4) * r.f();
          particle(m,t,r.r(610,2900),a*1.25f,r.r(3.4f,5.9f));
          if(k%3==0)ceramicChip(m,t+.01f,r.r(2100,4600),a*.46f);
          if(k%5==0)burst(m,t,r.r(180,420),.58f,68,a*1.44f);
        }
        lay(w, 0, m, .55f);
        squash(w, 1.25f, 0);
        put(std::move(w), 1);
      }
      break;
    // Six contactors in a row put the third rail's current on a coil. The pitch of the mains does not rise, whatever is done to it: there is more of it, it gets
    // rougher, and what holds it begins to leak. The shot comes at .72 s, and the mixer ends this one there (Cave::volt)
    case SX_RAILCHARGE:
      for (int v = 0; v < 2; v++) {
        Wave w = len(1.3f), m = len(1.3f);
        static const float on[2][6] = {{.0007f, .148f, .287f, .391f, .528f, .612f}, {.0007f, .183f, .269f, .402f, .479f, .633f}};
        auto load = [&](float t) {
          float L = 0;
          for (float q : on[v])
            if (t > q) L += (1 - expf(-(t - q) * 30)) / 6 + .30f * expf(-(t - q) * 26) * std::min(1.f, (t - q) * 300);  // each one takes a gulp first
          return L * smooth(1.28f, 1.19f, t);
        };
        iron(w, 0, 1.3f, 1, [&](float t) { return .12f * smooth(1.27f, 1.18f, t) + .88f * load(t); });
        // the insulation sings: narrow bands of noise close together, a little higher as it heats up
        static const float F[] = {1510, 1735, 2140, 2390, 3180};
        Svf s[5];
        float j[5] = {}, a = 0;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          if (i % 32 == 0) {
            a = load(t), a = .55f * a * a * smooth(.12f, .6f, t);
            for (int k = 0; k < 5; k++) j[k] = clampf(j[k] * .98f + .1f * nz(), -1, 1), s[k].set(F[k] * (1 + .06f * std::min(1.f, t) + .008f * j[k]), 26);
          }
          const float x = nz() * (.35f + .65f * fabsf(osc(t * 60)));
          for (int k = 0; k < 5; k++) m[i] += s[k].bp(x) * (.6f + .6f * j[(k + 2) % 5]) * a;
        }
        lay(w, 0, m, 1.6f);
        corona(w, .06f, .66f, 24, 520, .8f, 2.6f);
        corona(w, .72f, .54f, 520, 380, 2.6f, 2.2f);
        arc(w, .40f, .80f, .55f, -1.1f, .22f);
        for (int k = 0; k < 6; k++) {  // the contactors themselves, a fist of copper each
          const float t = on[v][k], g = r.r(.8f, 1.2f), p = r.r(.62f, .86f);
          clack(w, t, p, 1.5f * g, .7f);
          clack(w, t + r.r(.008f, .014f), p * 1.3f, .7f * g, .5f);  // it bounces
          puff(w, t, 210, .7f, 60, 1.6f * g, .0006f);
          ping(w, t, r.r(118, 140), 62, .9f * g);
          snapAir(w, t + .002f, 1.3f * g);
        }
        squash(w, 1.1f);
        put(std::move(w), .75f);
      }
      break;
    case SX_RAILSHOT:  // a lightning that is two metres away
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.7f);
        shock(w, 0, .0011f, 2.6f), shock(w, 0, .00022f, 1.8f);
        for (int k = 0; k < 30; k++) {  // the channel is crooked: every bend of it arrives by itself
          const float q = r.f(), t = .0006f + .034f * q * q, a = r.r(.3f, 1.5f) * (1 - .65f * q);
          shock(w, t, r.r(.0001f, .0009f), a);
        }
        puff(w, 0, 6400, .35f, 95, 2.0f), puff(w, 0, 2300, .4f, 48, 1.9f), puff(w, .0006f, 640, .45f, 14, 2.4f, .0006f), puff(w, .002f, 112, .6f, 9.5f, 3.0f, .003f);
        thump(w, .001f, 172, 47 + 3.f * v, 40, 15, 1.0f);
        squash(w, 1.2f);
        for (size_t i = 0; i < w.size(); i++) w[i] *= .72f + .28f * expf(-(float)i / (.009f * SR));  // the front stands out, the rest of the bang comes behind it
        Wave m = len(1.7f);
        for (int b = 0; b < 7; b++) {  // branches: each one tears off with a crack and runs out in crumbs
          const float t = .03f + .55f * powf(r.f(), 1.4f), a = 1.5f * expf(-t * 2.4f) * r.r(.5f, 1), f = r.r(900, 2400);
          shock(m, t, r.r(.0003f, .0008f), a);
          puff(m, t, f, .5f, r.r(60, 130), a * 1.1f, .0001f);
          corona(m, t, r.r(.03f, .12f), 700, 90, a, a * .4f);
        }
        corona(m, .02f, 1.45f, 420, 9, 1.3f, .16f);
        Wave c = len(1.7f);
        arc(c, .022f, 1.3f, 1.4f, 1.9f, .09f);
        Wave d = c;
        lopass(d, 340, .9f), lopass(d, 520);  // the belly of it: the same strikes as the walls and the ribs get them
        lay(m, 0, c, .8f), lay(m, .0013f, d, 3.4f);
        // The rail takes the weight. The contactors release below.
        burst(m,.0004f,242,.6f,19,.78f);
        hardware(m,.0016f,.63f,.85f,1.f);
        Svf o;
        o.set(7600, .8f);
        float g = 1;
        for (size_t i = 0; i < m.size(); i++) {  // burnt air
          const float t = i / SR;
          if (i % 48 == 0) g += (r.r(0, 1.7f) - g) * .4f;
          m[i] += o.bp(nz()) * g * .34f * smooth(.01f, .09f, t) * expf(-t * 2.7f);
        }
        const float t = r.r(.19f, .26f);  // and the contactors fall off
        clack(m, t, .7f, .5f, .7f), clack(m, t + .031f, .84f, .34f, .6f), puff(m, t, 220, .7f, 60, .6f);
        lay(w, 0, m, 1);
        squash(w, .72f, .05f);
        put(std::move(w), 1);
      }
      break;
    case SX_ARC:  // where it goes in: a crack with a fist behind it, then the mains hangs on for a moment, and the metal spits
      for (int v = 0; v < 5; v++) {
        Wave w = len(.40f + .05f * v), m = w;
        shock(w, 0, .0008f, 2.0f), shock(w, 0, .0002f, 1.3f);
        for (int k = 0; k < 9; k++) {
          const float q = r.f(), a = r.r(.3f, 1.1f) * (1 - .6f * q);
          shock(w, .0005f + .013f * q * q, r.r(.0001f, .0006f), a);
        }
        puff(w, 0, 3100 + 260 * v, .4f, 95, 1.5f), puff(w, .0003f, 760 + 45 * v, .5f, 46, 1.7f, .0005f), puff(w, .001f, 190, .6f, 34, 1.3f, .001f);
        thump(w, .001f, 165, 68 + 4 * v, 70, 40, .5f);
        squash(w, 1.4f);
        for (size_t i = 0; i < w.size(); i++) w[i] *= .6f + .4f * expf(-(float)i / (.006f * SR));
        arc(m, .014f + .003f * v, .27f + .05f * v, 1.9f, 2.6f, .05f);
        Wave d = m;
        lopass(d, 520, .9f);
        lay(w, 0, m, 1.1f), lay(w, .0009f, d, 2.4f);
        corona(w, .01f, .37f + .05f * v, 420, 60, 1.3f, .5f);
        hardware(w,.0003f,.62f,.72f,.95f);
        squash(w, 1.9f, .06f);
        put(std::move(w), .8f);
      }
      break;
    // ---- the saw and the bat
    case SX_SAWBITE:  // the chain in meat. There is no note in it: it grabs, shreds, slaps, meets a bone, and throws what it has torn off at the wall
      for (int v = 0; v < 4; v++) {
        Wave w = len(.62f);
        float grab[14];
        for (float &g : grab) g = r.chance(.22f) ? r.r(.25f, .5f) : r.r(.7f, 1.25f);
        auto pull = [&](float t) {
          const float q = std::min(t / .046f, 12.99f), u = q - floorf(q);
          return lerpM(grab[(int)q], grab[(int)q + 1], smooth(.55f, 1, u)) * smooth(.62f, .40f, t);
        };
        puff(w, 0, 1300, .5f, 90, .6f, .0003f);
        puff(w, 0, 420, .6f, 45, .7f, .0006f);
        thump(w, .001f, 165, 62, 60, 26, .42f);
        for (float t = .004f; t < .55f; t += r.r(.0018f, .0070f)) {  // shreds
          const float f = 380 * powf(9, r.f()), a = r.f();
          puff(w, t, f, r.r(.6f, 1.5f), r.r(120, 420), pull(t) * (.17f + 1.35f * a * a), r.r(.0003f, .002f));
        }
        for (float t = .020f; t < .52f; t += r.r(.022f, .062f)) {  // what is left of him slaps against the bar
          const float a = pull(t) * r.r(.35f, 1);
          thump(w, t, r.r(110, 190), r.r(50, 82), 70, r.r(40, 72), r.r(.19f, .43f) * a);  // mostly noise: a clean falling sine by itself would be a drum
          puff(w, t, r.r(140, 460), .7f, r.r(50, 90), 1.05f * a, .001f);
        }
        const float bone = r.r(.07f, .30f), T = r.r(.05f, .10f);
        for (float t = 0; t < T; t += r.r(.003f, .008f)) {
          const float f = r.r(1100, 2100), a = r.r(.2f, .7f);
          puff(w, bone + t, f * 1.8f, 1.1f, 330, a, .0001f), ping(w, bone + t, f, 190, .28f * a), ping(w, bone + t, f * .41f, 120, .4f * a);
        }
        snap(w, bone + T, .6f, r.r(.75f, 1.15f), 5, .02f);
        squash(w, 1.35f);
        squelch(w, .03f, .50f, 1.0f, 1900, 420);
        wet(w, .05f, .50f, 22, .30f, 240, 1500);
        for (int k = 0; k < 7; k++) puff(w, .22f + .34f * r.f(), r.r(1500, 4200), .9f, r.r(160, 420), .30f * r.f(), .0006f);  // drops, on tile
        squash(w, .9f);
        lopass(w, 5600, .6f);
        put(std::move(w), .85f);
      }
      break;
    case SX_SAWSTONE:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.55f);
        Svf a, b, c, d;
        float p = 1, g = 1, tg = 1, hit = 1, hz = 0;
        const float wear = expf(-600 / SR);
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR, u = t / .54f;
          if (i % 32 == 0) {
            if (r.chance(.10f)) tg = r.chance(.2f) ? .22f : r.r(.55f, 1.4f);
            g += (tg - g) * .25f;
            a.set(2360+420*g,.74f), b.set(4700+480*g,.69f), c.set(1320+86*v+240*g,.65f), d.set(820,.62f);
          }
          p += hz / SR;
          if (p >= 1) p = 0, hz = r.r(150, 330), hit = r.r(.30f, 1.3f);  // no two teeth are equally long or equally sharp, and some of them skip
          const float x = nz() * (.30f + (hit *= wear));
          w[i] = (a.bp(x) * 1.2f + b.bp(x) * 1.0f + c.bp(x) * 1.5f + d.bp(x) * .8f) * g * smooth(0, .012f, u) * smooth(1, .7f, u);
        }
        for (int k = 0; k < 30; k++) ceramicChip(w, .02f + .50f * r.f(), r.r(2200, 6400), .16f * r.f());
        for (int k = 0; k < 18; k++) puff(w, .01f + .5f * r.f(), r.r(400, 1500), .8f, 140, .6f * r.f());
        squash(w, 1.5f);
        put(std::move(w),.51f);  // Sustained contact stays behind the initial collision.
      }
      break;
    case SX_SAWSTART:  // one pull at the cord: it coughs, coughs again, catches, stumbles, and then it is there
      for (int v = 0; v < 2; v++) {
        Wave w = len(2.0f);
        // the cord comes out over its guide and the pawls take the wheel along, then the spring winds it back in and the handle knocks against the housing
        rub(w, 0, .17f, 1300, 3400, .55f, .8f);
        rub(w, .21f, .25f + .04f * v, 2700, 1300, .20f, .9f);
        for (float t = .001f, gap = .021f; t < .17f; t += gap * r.r(.7f, 1.3f), gap *= .92f) clack(w, t, r.r(.9f, 1.25f), r.r(.16f, .34f), .7f), puff(w, t, 420, .9f, 90, .35f);
        for (float t = .22f, gap = .015f; t < .46f + .04f * v; t += gap * r.r(.6f, 1.4f), gap *= 1.09f) puff(w, t, r.r(3200, 4800), 1.4f, 520, r.r(.04f, .15f), .00005f);
        clack(w, .47f + .04f * v, .62f, .34f, .5f), puff(w, .47f + .04f * v, 310, .8f, 70, .6f);
        TwoStroke e;
        const float cough[] = {.100f + .025f * v, .232f - .02f * v}, on = .37f + .04f * v;  // on: from here it runs by itself
        float hz = 9, x[32];
        for (size_t i = 0; i + 32 <= w.size(); i += 32) {
          const float t = i / SR, u = t - on, was_ = e.full;
          // the throttle is latched half open: it bogs once in its own fuel before it clears its throat, and stumbles once more on the way up
          const float rev = u < .17f ? .03f : u < .25f ? .40f - .08f * v : u < .35f + .03f * v ? 0 : u < .48f + .04f * v ? 1 : u < .55f + .04f * v ? .30f : u < .72f ? 1 : u < .77f ? .55f : u < .84f ? .75f : .115f;
          e.crank = t < .16f ? 9 + 17 * smooth(0, .1f, t) : u < .17f ? std::max(8.f, hz) : 0;
          e.spark = u < 0 ? 0 : u < .33f ? .74f : u < .5f ? .86f : 1;
          for (float c : cough)
            if (t >= c && t < c + 32 / SR) {
              e.spark = 1, e.left = 1;
              puff(w, c, 210, .7f, 38, .9f, .0008f), puff(w, c, 900, .5f, 75, .7f, .0004f);  // and a good part of it comes back through the carburettor
            }
          e.play(x, 32, rev, .45f * smooth(.30f, .38f, u) * smooth(.66f, .56f, u), 1, nz);
          hz = t < .16f ? e.crank : (hz + (e.full != was_ && e.full > .5f ? 4.5f * e.full : 0)) * expf(-32 / SR * 3.6f);  // each bang that takes throws the flywheel on
          const float k = u < .05f ? .95f : lerpM(.40f, .80f, sat((e.hz - 45) / 120)) + .30f * smooth(.35f, .05f, u);
          for (int j = 0; j < 32; j++) w[i + j] += x[j] * k;
        }
        for (size_t i = (size_t)(1.40f * SR); i < w.size(); i++) w[i] *= smooth(1.98f, 1.40f, i / SR);  // hands over to the engine in the mixer, see noiseScene
        squash(w, 1.3f);
        put(std::move(w), .85f);
      }
      break;
    case SX_BATFLESH:
      for (int v = 0; v < 5; v++) {
        Wave w = len(.42f);
        thump(w, 0, 230, 74 + 5 * v, 70, 38, 1.15f);
        puff(w, 0, 560 + 70 * v, .5f, 52, 2.1f, .0003f);
        puff(w, 0, 1500, .5f, 95, 1.3f);
        puff(w, .0012f, 3400, .6f, 150, 1.0f);
        ping(w, 0, 398 + 20 * v, 60, .45f);
        ping(w, 0, 942 + 30 * v, 85, .4f);
        ping(w, 0, 1610, 120, .25f);
        squash(w, 2);
        squelch(w, .008f, .16f, .55f, 1900, 420);
        if (v & 1) snap(w, .006f, .5f, r.r(.8f, 1.1f), 5, .04f);
        wet(w, .03f, .22f, 9, .18f);
        put(std::move(w), .95f);
      }
      break;
    case SX_BATSTONE:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.62f), x = len(.62f);

        chatter(x, 0, .00018f, 1, 3, .003f);
        chatter(x, r.r(.019f, .034f), .0003f, .48f, 3, .009f);  // it springs back and slaps the wall again
        contacts(w,x,1140,1.4f);
        puff(w, 0, 3400, .4f, 420, 1.9f, .00005f), puff(w, .0003f, 8000, .5f, 600, .9f, .00005f);
        puff(w, 0, 1400, .5f, 260, .8f, .0001f), puff(w, .001f, 240, .6f, 90, .5f, .0008f), puff(w, .002f, 95, .8f, 45, .3f, .002f);
        squash(w, .75f);
        roar(w, .006f, 4800, 1800, 9, 16, .10f, .8f);
        grit(w, .012f, .54f, 44, .55f);  // the glaze goes, not all at once
        put(std::move(w), .85f);
      }
      break;
    // ---- what guns throw out
    case SX_CASING1:
    case SX_CASING2:
    case SX_CASING3:
      for (int v = 0; v < 3; v++) {
        Wave w = len(.62f);
        cartridge(w,.002f,(3190.f+290.f*(kind-SX_CASING1))*(1+.04f*v),1,5+v,true);
        squash(w,1.36f);
        put(std::move(w),.40f);
      }
      break;
    case SX_SHELLCASE:
      for(int v=0;v<4;v++){
        Wave w=len(.55f);
        cartridge(w,.002f,1780.f+130*v,1,4,false);
        squash(w,1.42f);
        put(std::move(w),.42f);
      }
      break;
    // ---- the station comes apart
    case SX_TILE1:
    case SX_TILE2:
    case SX_TILE3:
    case SX_TILE4: {
      const int g = kind - SX_TILE1;
      for (int v = 0; v < 3; v++) {
        Wave w = len(.85f);
        const float p = 1 - .09f * g + .05f * v;
        particle(w,0,2950*p,1.9f,3.8f);
        particle(w,.0007f,1380*p,1.33f,5.2f);
        burst(w,.0009f,510*p,.58f,76,1.30f);
        for(int k=0;k<2+g;++k)ceramicChip(w,.004f+.03f*r.f(),r.r(1850,4400),r.r(.36f,.84f));
        const int n = 6 + 3 * g;
        for (int k = 0; k < n; k++) {  // the pieces reach the floor
          float t = .20f + .30f * r.f(), a = r.r(.08f, .34f), gap = r.r(.03f, .08f);
          const float q = r.r(2000, 5800);
          for (int b = 0; b < 3; b++, t += gap, gap *= .6f, a *= .45f) ceramicChip(w, t, q, a);
        }
        roar(w, .02f, 2600, 900, 6, 9, .12f);
        put(std::move(w), .85f);
      }
    } break;
    case SX_TILES:
      for (int v = 0; v < 3; v++) {
        Wave w = len(2.5f);
        puff(w, 0, 1500, .5f, 40, 1.2f);
        thump(w, .05f, 120, 52, 20, 11, .9f);
        for (int k = 0; k < 64; k++) {
          const float u = r.f(), t = .02f + 1.35f * powf(u, .8f), a = r.r(.2f, .9f) * (1 - .5f * u), q = r.r(1900, 5200);
          particle(w,t,r.r(1200,3050),a*1.25f,r.r(2.4f,5.8f));
          ceramicChip(w,t+.002f,q,a*.53f);
          if(k%3==0)burst(w,t,560,.62f,92,a*1.42f);
        }
        for (int k = 0; k < 40; k++) ceramicChip(w, .9f + 1.3f * r.f() * r.f(), r.r(2300, 6800), .16f * r.f());
        roar(w, .1f, 1700, 300, 1.6f, 1.9f, .55f, .6f);
        squash(w, 1.6f);
        put(std::move(w), .95f);
      }
      break;
    case SX_GLASSPANE:
      for (int v = 0; v < 3; v++) {
        Wave w = len(2.3f);
        pane(w,.75f,v);
        // Long panes let go in sections. The last large slab lands flat.
        for(int k=0;k<6;k++){
          const float t=.19f+.62f*r.f();
          burst(w,t,545+86*v,.55f,69,.80f);
          particle(w,t,1880,.63f,5.6f);
          shards(w,t,.088f,8,.35f);
        }
        shards(w,.62f,.70f,30,.14f);
        squash(w,1.25f);
        put(std::move(w),.82f);
      }
      break;
    case SX_LAMPPOP:
      for (int v = 0; v < 4; v++) {
        Wave w = len(1.0f);
        shock(w, 0, .0012f, -1.6f);
        thump(w, 0, 420, 170, 60, 40, .9f);
        particle(w,0,2490,2.1f,4.1f);
        shards(w, .004f, .25f, 16, .30f);
        crackle(w, .02f, .5f, 90, .9f);
        shards(w, .42f, .4f, 14, .16f);
        put(std::move(w), .85f);
      }
      break;
    case SX_METALHIT1:  // a riveted column
    case SX_METALHIT2:  // a locker
      for (int v = 0; v < 3; v++) {
        const bool sheet = kind == SX_METALHIT2;
        Wave w = len(sheet ? .5f : .9f), x = len(sheet ? .5f : .9f);

        chatter(x, 0, .0001f, 1, 5, .004f);
        if (sheet) {

          float t = r.r(.012f, .018f), g = .54f;  // the door knocks in its frame, the lock in its hole
          for (int k = 0; k < 10; k++) chatter(x, t, .0002f, g * r.r(.3f, 1), 2, .004f), t += r.r(.010f, .034f), g *= .86f;
          contacts(w,x,1210,.67f);
          puff(w, 0, 3600, .4f, 380, 1.9f, .00005f), puff(w, 0, 700, .5f, 130, 1.0f, .0002f), puff(w, .0005f, 180, .8f, 36, 3.4f, .001f);
        } else {

          drag(x, .001f, .035f, 2600, 700, .0001f, .10f);  // the lead goes to pieces on it
          contacts(w,x,2030,.78f);
          puff(w, 0, 4600, .4f, 380, 2.2f, .00005f), puff(w, 0, 1500, .5f, 200, 1.2f), puff(w, .0005f, 420, .5f, 110, 1.4f, .0004f), puff(w, .0005f, 140, .8f, 38, 5.6f, .001f);
        }
        squash(w, sheet ? 1.1f : 1.3f);
        roar(w, .002f, 7000, 2600, 14, 26, .16f, .8f);
        bump(w, 2900, .7f, -.28f);  // where the ear is thinnest: it comes with every bullet, and must not hurt
        grit(w, .06f, sheet ? .3f : .6f, sheet ? 8 : 16, .14f, 3000, 9000);
        put(std::move(w), .8f);
      }
      break;
    case SX_METALHIT3:  // a handrail, a turnstile: hollow steel
      for (int v = 0; v < 3; v++) {
        Wave w = len(.8f), x = len(.8f);

        chatter(x, 0, .0001f, 1, 4, .003f);

        float t = r.r(.016f, .024f), g = .42f;  // it shakes in its sockets
        for (int k = 0; k < 7; k++) chatter(x, t, .0002f, g * r.r(.3f, 1), 2, .004f), t += r.r(.012f, .040f), g *= .80f;
        contacts(w,x,1570,.69f);
        puff(w, 0, 4200, .4f, 400, 2.0f, .00005f), puff(w, 0, 1100, .5f, 170, 1.3f, .0001f), puff(w, .0005f, 300, .7f, 70, 2.2f, .0006f), puff(w, .0005f, 150, .8f, 40, 3.6f, .001f);
        squash(w, 1.2f);
        roar(w, .002f, 6500, 2400, 14, 24, .15f, .8f);
        bump(w, 2900, .7f, -.28f);
        grit(w, .06f, .45f, 11, .14f, 3000, 9000);
        put(std::move(w), .8f);
      }
      break;
    case SX_RICO1:
    case SX_RICO2:
    case SX_RICO3:
      for (int v = 0; v < 2; v++) {  // it hits, and what is left of it leaves: a torn lump that tumbles so fast that the tumbling is the note, and nothing about it is even
        const int g = kind - SX_RICO1;
        static const float F0[] = {3050, 2850, 2350}, F1[] = {980, 880, 720}, S0[] = {165, 140, 112}, S1[] = {84, 68, 58};
        Wave w = len(.85f), y = len(.85f);
        const float d = (g == 2 ? .48f : .62f) + .14f * v, up = r.r(.93f, 1.08f), pass = r.r(.09f, .20f), side = r.r(.3f, .7f);
        float turn = r.f(), ph = 0, wob = 0, wobTo = 0, lump = 1, lumpTo = 1, f = F0[g], jit = 0;
        Svf a, b;
        const size_t n0 = (size_t)(.004f * SR), n = (size_t)(d * SR);
        for (size_t i = 0; i < n; i++) {
          const float u = (float)i / n, t = i / SR;
          if (i % 32 == 0) {
            if (r.chance(.035f)) wobTo = r.r(-.09f, .09f);
            if (r.chance(.05f)) lumpTo = r.r(.35f, 1.3f);
            wob += (wobTo - wob) * .06f, lump += (lumpTo - lump) * .08f;
            f = up * lerpM(F1[g], F0[g], .8f * expf(-3.8f * u) + .2f * (1 - u) * (1 - u)) * (1.12f - .24f * smooth(pass - .07f, pass + .07f, t)) * (1 + wob);
            a.set(f, 11), b.set(f * 2.03f, 5);
          }
          const float h = nz();
          jit += (h - jit) * .09f;  // the air tears off it: the note is as wide as a hand
          turn += lerpM(S1[g], S0[g], expf(-2.2f * u)) * (1 + .5f * wob) / SR, turn -= floorf(turn);
          const float edge = turn < side ? turn / side : (1 - turn) / (1 - side), cut = .30f + .70f * edge * edge;
          ph += f * (.95f + .10f * edge + 1.5f * jit) / SR, ph -= floorf(ph);
          y[n0 + i] += (osc(ph) * .30f + osc(2 * ph + .3f) * .12f + a.bp(h) * 2.0f + b.bp(h) * .9f * lump) * cut * lump * smooth(0, .08f, u) * powf(1 - u, 1.3f) / (1 + 1.6f * u);
        }
        puff(w, 0, 4300, .4f, 650, 2.0f, .00005f), puff(w, 0, 1700, .5f, 380, 1.3f, .0001f), puff(w, .001f, 260, .6f, 140, .6f, .0008f);
        for (int k = 0; k < 4; k++) puff(w, .002f + .02f * r.f(), r.r(2200, 6000), .7f, r.r(600, 1200), r.r(.2f, .6f), .00005f);
        squash(w, 1.3f);
        roar(w, .003f, 6000, 1300, 12, 18, .14f, .8f);
        lay(w, 0, y, 2);
        grit(w, .08f, .5f, 14, .14f);
        squash(w, 1.7f), put(std::move(w), .6f);
      }
      break;
    // ---- flesh
    case SX_FLESH1:
    case SX_FLESH2:
    case SX_FLESH3:
      for (int v = 0; v < 3; v++) {
        const int g = kind - SX_FLESH1;
        Wave w = len(.36f);
        thump(w, 0, 260 - 24 * g, 96 - 8 * g, 90, 52, .95f);
        puff(w, 0, 640 + 150 * v - 80 * g, .5f, 70, 1.9f, .0002f);
        puff(w, 0, 2500 - 300 * g, .55f, 150, 1.5f);
        shock(w, 0, .0006f, .8f);
        squash(w, 1.7f);
        squelch(w, .006f, .13f + .03f * g, .8f, 2300 - 300 * g, 420);
        wet(w, .015f, .25f, 9 + 3 * g, .30f, 240, 1400);
        if (g == 1) snap(w, .002f, .35f, 1.2f, 3);
        put(std::move(w), .85f);
      }
      break;
    case SX_HEADPOP:
      for (int v = 0; v < 5; v++) {
        Wave w = len(.95f);
        snap(w, 0, 1.3f, .85f + .06f * v, 7, .022f);
        thump(w, .002f, 520, 96, 80, 36, 1.3f);
        puff(w, .002f, 900, .5f, 48, 1.7f);
        puff(w, .004f, 3000, .5f, 60, 1.0f);
        squash(w, 2.1f);
        squelch(w, .012f, .30f, 1.0f, 2600, 300);
        wet(w, .02f, .42f, 30, .42f, 200, 1300);
        for (int k = 0; k < 16; k++) puff(w, .16f + .6f * r.f(), r.r(700, 2600), 1, 150, .34f * r.f());
        wet(w, .22f, .6f, 9, .22f, 300, 900);
        put(std::move(w), .97f);
      }
      break;
    case SX_SPLAT:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.62f);
        puff(w, 0, 1250 + 150 * v, .45f, 60, 1.7f, .0006f);
        puff(w, .002f, 380, .7f, 45, 1.2f, .001f);
        thump(w, 0, 130, 62, 40, 30, .9f);
        squash(w, 1.7f);
        squelch(w, .01f, .28f, .9f, 1700, 340);
        wet(w, .02f, .45f, 26, .34f, 230, 1500);
        put(std::move(w), .85f);
      }
      break;
    case SX_GIB:
      for (int v = 0; v < 4; v++) {
        Wave w = len(1.25f);
        thump(w, 0, 260, 54, 44, 21, 1.35f);
        puff(w, 0, 700, .45f, 28, 2.4f);
        puff(w, .001f, 2500, .5f, 50, 1.1f);
        snap(w, .004f, 1.0f, .75f, 12, .09f);
        for (int k = 0; k < 14; k++) puff(w, .02f + .16f * k / 14, 900 + 60 * k, 1.4f, 260, .7f * r.f());  // it tears
        squash(w, 2.2f);
        squelch(w, .02f, .5f, 1.2f, 2200, 260);
        wet(w, .03f, .8f, 60, .45f, 170, 1300);
        for (int k = 0; k < 6; k++) {  // pieces land
          const float t = .35f + .7f * r.f(), a = r.r(.2f, .5f);
          puff(w, t, r.r(500, 1100), .6f, 70, a), thump(w, t, 150, 70, 50, 50, a * .8f);
        }
        put(std::move(w), .97f);
      }
      break;
    case SX_BONE:
      for (int v = 0; v < 5; v++) {
        Wave w = len(.34f);
        snap(w, 0, 1.2f, .75f + .13f * v, 8, .05f);
        snap(w, .05f + .02f * v, .6f, 1.1f, 4, .03f);
        thump(w, 0, 180, 90, 60, 60, .5f);
        squash(w, 1.5f);
        wet(w, .02f, .2f, 6, .14f);
        put(std::move(w), .8f);
      }
      break;
    default:
      voices(kind);
      if (out.empty()) things(kind);
  }
  return std::move(out);
}
void Smith::voices(int kind) {
  switch (kind) {
    case SX_GROAN1:
    case SX_GROAN2:
    case SX_GROAN3:
    case SX_GROAN4:
    case SX_GROAN5:
    case SX_GROAN6: {
      const int g = kind - SX_GROAN1;
      static const Soul S[6] = {{27, .62f, .5f, .5f, .8f, .3f, .2f, .7f, .16f},     // a heavy man
                                {22, .80f, .3f, .5f, 1.0f, .5f, .25f, 1.0f, .10f},  // an old one, thin, whose voice shakes
                                {23, .70f, .4f, .5f, .5f, .3f, .1f, .8f, .16f},     // a young one who strains
                                {19, .70f, .5f, .5f, 1.2f, .2f, .2f, 1.1f, .14f},   // a woman
                                {26, .50f, .8f, .5f, .9f, .4f, 1.0f, 1.0f, .14f},   // the throat is torn: he rattles more than he groans
                                {23, .60f, .6f, .5f, 1.5f, .6f, .6f, .9f, .12f}};   // drowned: more breath than voice
      // The third of each still mumbles the last thing they said up there: not my stop, hold the door, move in, excuse me, why is it delayed, next stop
      static const Moan M[6][3] = {
          {{1.8f, {70, 92, 98, 80, 55}, {.6f, 1.1f, 1.2f, .9f, 0}, {6, 1, 0, 1}}, {1.7f, {84, 104, 78, 72, 56}, {.8f, 1.2f, .8f, .9f, 0}, {1, 0, 2, 3}, .38f}, {1.9f, {78, 96, 70, 92, 54}, {.6f, 1.2f, .5f, 1.1f, 0}, {0, 5, 0, 6}}},
          {{2.0f, {118, 132, 126, 104, 84}, {.3f, .7f, .75f, .6f, 0}, {1, 4, 1, 3}}, {1.7f, {140, 124, 130, 96, 80}, {.6f, .7f, .8f, .5f, 0}, {4, 1, 4, 1}, .42f}, {2.1f, {122, 116, 138, 108, 86}, {.6f, .35f, .8f, .6f, 0}, {2, 1, 2, 3}}},
          {{1.5f, {118, 150, 166, 140, 92}, {.5f, 1.3f, 1.4f, 1.1f, 0}, {4, 0, 7, 1}}, {1.4f, {150, 172, 128, 120, 90}, {.9f, 1.4f, .9f, 1.1f, 0}, {0, 4, 7, 2}, .30f}, {1.6f, {126, 160, 112, 150, 96}, {.8f, 1.3f, .4f, 1.3f, 0}, {2, 1, 5, 4}}},
          {{1.9f, {196, 236, 228, 184, 140}, {.4f, .9f, 1.0f, .8f, 0}, {4, 3, 1, 2}}, {1.8f, {236, 214, 226, 170, 138}, {.7f, .9f, 1.0f, .7f, 0}, {1, 0, 4, 1}, .40f}, {2.0f, {206, 232, 190, 224, 142}, {.6f, .9f, .4f, 1.0f, 0}, {4, 3, 5, 4}}},
          {{1.8f, {58, 50, 55, 46, 34}, {.5f, 1.0f, .9f, .8f, 0}, {1, 2, 1, 3}}, {1.6f, {48, 56, 60, 48, 36}, {.8f, 1.1f, 1.0f, .8f, 0}, {4, 1, 2, 1}, .40f}, {1.9f, {60, 54, 40, 58, 36}, {.7f, 1.0f, .4f, 1.1f, 0}, {3, 0, 5, 4}}},
          {{1.8f, {100, 95, 92, 84, 64}, {.5f, .8f, .9f, .6f, 0}, {0, 1, 2, 3}}, {1.6f, {88, 112, 98, 90, 66}, {.5f, .9f, .8f, .6f, 0}, {5, 4, 1, 3}, .45f}, {1.9f, {104, 90, 110, 88, 70}, {.7f, .4f, 1.0f, .6f, 0}, {4, 5, 0, 6}}}};
      // the fifth is too far gone for words
      static const char *const SAY[6] = {"n'O:t m'ai: st'a:p", "h'o:ld DE d'O:", "t'eIk DE b'Us", "Uh skj'u:z m'i:", nullptr, "n'eks: st'a:p"};
      static const float SAY_HZ[6] = {104, 88, 162, 228, 71, 94}, SAY_SIZE[6] = {.92f, .86f, 1.02f, 1.14f, .82f, .95f};
      for (int v = 0; v < 3; v++) {
        Moan m = M[g][v];
        m.dur *= r.r(.92f, 1.10f);
        const float press = g == 4 ? 3.3f : g == 0 || g == 5 ? 2.6f : g == 3 ? 2.7f : 1.7f;
        if (v < 2 || !SAY[g]) {
          Wave w = len(m.sip * .9f + m.dur + .22f);
          moan(w, .01f, S[g], m, r.r(.95f, 1.05f));
          utter(std::move(w), press, .82f, .5f);
          continue;
        }
        Wave x = len(4), y;  // and what is left of the words
        sing(x, .02f, SAY[g], SAY_HZ[g] * r.r(.93f, 1.07f), SAY_SIZE[g], 1, .58f, .8f);
        size_t end = x.size();
        while (end > 1 && fabsf(x[end - 1]) < 1e-3f) end--;
        m.dur = end / SR + .30f, m.push[0] = 1.0f, m.push[1] = 1.3f, m.push[2] = 1.2f, m.push[3] = 1.0f;
        for (int &k : m.say) k = 1;
        y = len(m.dur + .2f);
        moan(y, 0, S[g], m, r.r(.95f, 1.05f));
        Wave w = len(m.dur + .22f);
        mutter(w, .005f, x, y, .12f);
        utter(std::move(w), press, .82f, .5f);
      }
    } break;
    case SX_SNARL1:
    case SX_SNARL2:
    case SX_SNARL3:
    case SX_SNARL4: {  // it starts at once, and the last quarter is only what is left of the breath
      const int g = kind - SX_SNARL1;
      if (g == 1) {  // the choked one, drawn as before: in a blind test it beat its successor
        for (int v = 0; v < 3; v++) {
          Throat q{.62f, 118, 176, 92, 0, 0, 3, .90f, .9f, .7f, .5f, .4f, 4.5f};
          const float k = r.r(.88f, 1.12f);
          q.dur *= r.r(.9f, 1.15f), q.f0 *= k, q.f1 *= k * r.r(.9f, 1.15f), q.f2 *= k;
          Wave w = len(q.dur + .2f);
          throat(w, .01f, q, 1);
          Throat low = q;
          low.f0 *= .5f, low.f1 *= .5f, low.f2 *= .5f, low.size *= .9f;
          throat(w, .02f, low, .5f);
          rub(w, .02f, q.dur * .8f, 2300, 3900, .10f, .9f);  // teeth
          squash(w, 1.5f);
          put(std::move(w), .88f);
        }
        break;
      }
      static const Soul S[4] = {{23, .62f, .85f, .42f, 1.2f, 1.2f, .2f, 1.1f, .26f}, {26, .58f, .8f, .45f, 1.3f, 1.5f, .3f, 1.2f, .25f}, {20, .70f, .7f, .36f, 1.0f, 1.0f, .1f, 1.1f, .28f}, {25, .66f, .9f, .30f, 1.6f, 2.0f, .3f, 1.2f, .32f}};
      static const Moan M[4] = {{.75f, {150, 215, 240, 170, 100}, {1.8f, 2.2f, 2.0f, .7f, 0}, {5, 4, 0, 1}},
                                {.62f, {140, 200, 184, 130, 86}, {2.0f, 2.4f, 1.8f, .8f, 0}, {4, 7, 0, 5}},
                                {.90f, {230, 320, 300, 220, 130}, {1.6f, 2.0f, 2.2f, .9f, 0}, {5, 4, 7, 4}},
                                {.55f, {170, 235, 210, 140, 90}, {2.2f, 2.4f, 1.8f, .5f, 0}, {5, 4, 7, 5}}};
      for (int k = 0; k < 3; k++) {
        Moan m = M[g];
        m.dur *= r.r(.92f, 1.12f);
        Wave w = len(m.dur + .2f);
        moan(w, .004f, S[g], m, r.r(.9f, 1.1f));
        utter(std::move(w), 2.2f, .88f, 1);
      }
    } break;
    case SX_SCREECH: {  // six of them, and none goes up and down like a siren: a rip, two barks, one that breaks, a rattle that finds its voice, a long fall, a yelp
      static const Soul S = {22, .55f, .68f, .15f, 1.1f, .8f, .1f, 1.3f, .9f};
      static const Moan M[6] = {{.62f, {495, 735, 790, 640, 340}, {2.0f, 2.2f, 2.2f, 1.8f, 0}, {5, 4, 7, 0}}, {1.2f, {390, 575, 490, 620, 250}, {2.2f, 2.2f, .4f, 2.2f, 0}, {4, 0, 7, 4}},
                                {1.0f, {345, 550, 735, 300, 170}, {2, 2, 2.3f, 1.6f, 0}, {4, 7, 0, 1}}, {1.2f, {105, 135, 495, 460, 260}, {1.4f, 1.6f, 2.4f, 2.0f, 0}, {2, 0, 7, 0}},
                                {1.4f, {760, 640, 495, 380, 190}, {2.2f, 2.2f, 2.0f, 1.4f, 0}, {5, 7, 0, 2}}, {.66f, {575, 700, 490, 300, 170}, {2.2f, 2.3f, 1.7f, .7f, 0}, {4, 7, 1, 1}}};
      for (const Moan &m : M) {
        Wave w = len(m.dur + .22f);
        moan(w, .005f, S, m);
        if (&m == &M[3]) gullet(w, .005f, {24, .50f, .8f, .5f, 1.2f, 1.0f, .8f, 1.1f, .4f}, {.55f, {96, 118, 140, 170, 230}, {1.4f, 1.7f, 1.9f, 1.5f, 0}, {2, 0, 7, 7}}, 2.2f);  // low down it is weaker by nature: the rattle gets a throat of its own
        utter(std::move(w), 3.6f, .9f, 1.8f);
      }
    } break;
    case SX_YELL: {  // it has seen him, and wants the others to know. The last one takes a breath and does it again
      static const Soul S = {24, .60f, .8f, .42f, .8f, .6f, .15f, 1.0f, .26f};
      static const Moan M[4] = {{1.75f, {130, 210, 262, 220, 96}, {1.7f, 2.0f, 2.2f, 1.8f, 0}, {1, 0, 7, 2}}, {1.2f, {226, 236, 205, 150, 84}, {2.2f, 2.2f, 2.0f, 1.4f, 0}, {0, 7, 0, 1}},
                                {2.1f, {116, 142, 178, 255, 190}, {2.0f, 1.8f, 2.0f, 2.3f, 0}, {2, 4, 0, 7}}, {2.0f, {160, 220, 120, 225, 96}, {2.0f, 2.0f, .1f, 2.2f, 0}, {2, 0, 7, 1}}};
      for (const Moan &m : M) {
        Wave w = len(m.dur + .35f);
        moan(w, .005f, S, m);
        utter(std::move(w), 2.2f, .95f, 1, .10f);
      }
    } break;
    case SX_BITE:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.62f);
        throat(w, 0, {.34f, 170 + 20.f * v, 210, 120, 1, 0, 6, .95f, .9f, .6f, .6f, .3f, 4}, .8f);
        snap(w, .14f, .8f, 1.5f, 3, .012f);  // teeth meet
        squelch(w, .15f, .22f, 1.0f, 2400, 420);
        puff(w, .145f, 900, .6f, 80, .9f);
        wet(w, .17f, .34f, 18, .34f, 260, 1500);
        squash(w, 1.4f);
        put(std::move(w), .85f);
      }
      break;
    case SX_SPIT:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.05f);
        throat(w, 0, {.50f, 88, 120, 150, 3, 4, 6, .85f, .95f, .8f, .8f, .9f, 3}, .7f);
        squelch(w, .05f, .42f, .7f, 700, 1500);
        const float t = .50f;
        puff(w, t, 1500, .5f, 34, 1.7f, .004f);
        whoosh(w, t, .35f, 3400, 1100, .8f);
        thump(w, t, 260, 110, 40, 40, .7f);
        wet(w, t, .3f, 14, .3f, 300, 1700);
        squash(w, 1.4f);
        put(std::move(w), .85f);
      }
      break;
    case SX_ACID:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.9f);
        puff(w, 0, 1500, .5f, 60, 1.1f);
        squelch(w, 0, .25f, .8f, 2000, 500);
        Svf a, b;
        a.set(6200, .5f), b.set(3100, .7f);
        float g = 1, tg = 1;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          if (i % 64 == 0) {
            if (r.chance(.2f)) tg = r.r(.4f, 1.3f);
            g += (tg - g) * .3f;
          }
          const float x = nz();
          w[i] += (a.bp(x) * .5f + b.bp(x) * .22f) * g * smooth(0, .08f, t) * expf(-t * 1.7f);
        }
        wet(w, .05f, 1.6f, 60, .16f, 700, 3200);
        put(std::move(w), .6f);
      }
      break;
    case SX_SWELL:
      for (int v = 0; v < 2; v++) {  // the fat one fills up
        Wave w = len(1.7f);
        throat(w, .02f, {1.6f, 58, 96, 210, 4, 3, 0, .78f, .8f, .7f, .7f, 1, 3}, .9f);
        for (int k = 0; k < 40; k++) {
          const float u = sqrtf(r.f());
          drop(w, 1.5f * u, 120 + 420 * u * r.f(), .4f * u);
        }
        rub(w, .2f, 1.4f, 260, 1500, .5f, .9f);  // skin that has no more give
        squash(w, 1.6f);
        put(std::move(w), .85f);
      }
      break;
    case SX_BOSS:  // it fills its chest, then everything that is in there comes out
      for (int v = 0; v < 2; v++) {
        Wave w = len(3.5f);
        const float k = v ? .88f : 1;
        Svf a, b;
        for (size_t i = 0; i < (size_t)(.30f * SR); i++) {  // the breath before it, through a wet pipe
          const float u = i / (.30f * SR);
          if (i % 32 == 0) a.set(260 + 380 * u, 2.5f), b.set(980 + 900 * u, 2.5f);
          const float x = nz() * (.65f + .35f * osc(i / SR * 31 + .4f * osc(i / SR * 7)));
          w[i] += (a.bp(x) * 1.0f + b.bp(x) * .6f) * u * smooth(1, .86f, u) * .6f;
        }
        maw(w, .20f, 2.55f, 88 * k, 187 * k, 66 * k, .72f, 1);
        maw(w, .235f, 2.35f, 131 * k, 274 * k, 93 * k, .84f, .55f);
        wet(w, .5f, 2.1f, 44, .30f, 130, 620);
        puff(w, .22f, 62, .8f, 2.0f, .7f, .10f);  // the floor under it
        squash(w, 1.7f, .22f);
        Wave e = len(3.5f);  // what is left in the lungs, and the slime in front of it
        rub(e, 1.9f, 1.4f, 700 * k, 300 * k, .55f, 1), wet(e, 2.2f, 1.0f, 24, .30f, 110, 420);
        for (size_t i = (size_t)(1.9f * SR); i < e.size(); i++) e[i] *= smooth(1.9f, 2.5f, i / SR) * smooth(3.4f, 2.6f, i / SR);
        lay(w, 0, e, .60f);
        room(w, .13f);
        put(std::move(w), 1);
      }
      break;
    case SX_GASP: {  // he himself is hit: at once a grunt he would rather have kept, high, because it hurts; then the air goes back in between his teeth. No vowel that could be a word
      static const Soul grunt = {21, 1, 0, .4f, 5, 1.5f, 0, .4f, .35f}, gulp = {21, .97f, 0, .3f, 4, 6.5f, 0, .4f, .3f, true};  // he is alive: no growl, no slime
      static const Moan O[3] = {{.24f, {250, 330, 305, 240, 170}, {1.6f, 2.1f, 1.8f, .8f, 0}, {4, 0, 1, 1}}, {.25f, {280, 360, 330, 250, 180}, {1.7f, 2.1f, 1.8f, .7f, 0}, {4, 0, 0, 1}}, {.26f, {238, 312, 296, 220, 160}, {1.6f, 2.0f, 1.8f, .8f, 0}, {4, 0, 0, 1}}},
                        I[3] = {{.22f, {260, 330, 400, 430, 420}, {.15f, .45f, .4f, .15f, 0}, {3, 1, 0, 0}}, {.24f, {300, 340, 390, 380, 340}, {.15f, .40f, .45f, .2f, 0}, {5, 1, 0, 0}}, {.19f, {230, 300, 350, 370, 330}, {.15f, .45f, .4f, .15f, 0}, {1, 1, 4, 0}}};
      for (int k = 0; k < 3; k++) {
        Wave w = len(O[k].dur + I[k].dur + .06f);
        gullet(w, .001f, grunt, O[k], 1);
        gullet(w, O[k].dur - .035f, gulp, I[k], 1.9f);
        utter(std::move(w), 1.35f, .7f);
      }
    } break;
    case SX_MARCY:
      for (auto &q : MARCY_LINES) {  // a tired woman, a bad microphone, thirty metres of concrete
        Wave w = len(9);
        const float e = Mouth(77).say(w, .13f, q, {181, 1.10f, 1.10f, .07f, .55f}, 1), e1 = e + .05f;
        w.resize(std::min(w.size(), (size_t)((e + .34f) * SR)));
        float m = 1e-6f, hold = 0;
        for (float v : w) m = std::max(m, fabsf(v));
        Svf a, b, c;
        a.set(520, .8f), b.set(3700, .8f), c.set(2400, 1.1f);
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR, h = nz();
          float x = tanhf(w[i] / m * 3.2f) * .7f;
          if (i % 3 == 0) hold = x;
          x = t > .03f && t < e1 ? lerpM(x, hold, .35f) + h * .022f : t >= e1 && t < e1 + .09f ? h * .28f : 0;
          x = a.hp(b.lp(x));
          w[i] = x + c.bp(x) * 1.5f;
        }
        clack(w, .004f, 2.1f, .22f, .5f), puff(w, .026f, 1900, .9f, 280, .5f), puff(w, e1 + .09f, 1700, .9f, 260, .5f), clack(w, e1 + .13f, 1.8f, .2f, .5f);
        put(std::move(w), .75f);
      }
      break;
    case SX_PA:
      for (auto &q : PA_LINES) {
        Wave w = len(11.5f);
        static const float hz[] = {196, 118};
        const int v = (int)(&q - PA_LINES);
        const float e = Mouth(410 + v * 13).say(w, .10f, q[1], {hz[v & 1], v & 1 ? .98f : 1.15f, .98f, .05f, 1.1f}, 1);
        w.resize(std::min(w.size(), (size_t)((e + .75f) * SR)));
        pa(w, .05f);
        puff(w, .03f, 1900, .8f, 300, .3f);
        for (size_t i = (size_t)((e + .12f) * SR), n = 0; i < w.size() && n < SR * .3f; i++, n++) w[i] *= 1;
        hipass(w, 240);
        put(std::move(w), .75f);
      }
      break;
  }
}
void Smith::things(int kind) {
  switch (kind) {
    case SX_CHIME: {
      Wave w = len(2.4f);
      static const float at[] = {.0f, .52f}, hz[] = {783.99f, 622.25f};
      for (int k = 0; k < 2; k++) {
        static const float q[] = {1, 2, 3.01f, 4.17f, 5.4f}, a[] = {1, .30f, .22f, .10f, .05f};
        for (int m = 0; m < 5; m++) ping(w, at[k], hz[k] * q[m], 3.2f * (1 + m * .8f), a[m] * .5f);
        puff(w, at[k], 2600, 1, 180, .10f);
      }
      Wave e = w;
      lopass(e, 2500);
      lay(w, .061f, e, .3f), lay(w, .133f, e, .2f);
      put(std::move(w), .55f);
    } break;
    case SX_DOORS:
      for (int v = 0; v < 2; v++) {
        Wave w = len(1.9f);
        puff(w, 0, 3300, .5f, 9, .9f, .01f);
        puff(w, .02f, 900, .7f, 60, .6f);
        Svf a;
        for (size_t i = 0; i < (size_t)(1.0f * SR); i++) {
          const float t = i / SR;
          if (i % 32 == 0) a.set(420 + 160 * osc(t * 1.3f), 1.1f);
          w[i] += a.bp(nz()) * .8f * smooth(.04f, .15f, t) * smooth(1.0f, .9f, t);
        }
        for (int k = 0; k < 10; k++) clack(w, .1f + .085f * k * r.r(.96f, 1.04f), .8f, .06f);
        for (float t : {1.0f, 1.045f}) thump(w, t, 120, 62, 40, 24, 1.4f), puff(w, t, 520, .6f, 60, .9f), clack(w, t + .004f, .7f, .35f, 1.2f);
        puff(w, 1.1f, 4600, .5f, 8, .35f, .02f);
        squash(w, 1.3f);
        put(std::move(w), .85f);
      }
      break;
    // BRAKE_T seconds from the first touch of the shoes to the stop: the rails roar and sink, the joints come slower and slower, iron sings on iron, but only where a
    // wheel has a hard spot, and at the end there is a jolt
    case SX_BRAKES:
      for (int v = 0; v < 2; v++) {
        Wave w = len(BRAKE_T + .85f), m = w;
        const float V = 14, full = V * BRAKE_T * .5f;  // metres a second, metres
        auto speed = [&](float t) { return std::max(0.f, 1 - t / BRAKE_T); };
        // the roll: three bands that sink and thin out with the speed, and the notes of the rail itself, which do not
        Svf a, b, c, d, R[4];
        for (int k = 0; k < 4; k++) R[k].set((k == 0 ? 385 : k == 1 ? 560 : k == 2 ? 870 : 1190) * (1 + .03f * v), 9);
        float g = 1, h = 1, br = 0;
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR, s = speed(t);
          if (i % 64 == 0) {
            a.set(52 + 26 * s, 1.1f), b.set(110 + 95 * s, .9f), c.set(260 + 420 * s, .7f), d.set(1500 + 1500 * s, .5f);
            g += (r.r(.5f, 1.5f) - g) * .08f, h += (r.r(.4f, 1.6f) - h) * .25f;
          }
          br = br * .5f + nz() * .5f;
          const float k = smooth(-.2f, .5f, t) * powf(s, .8f), turn = .6f + .4f * osc(V * (t - t * t * .5f / BRAKE_T) / 2.7f);
          w[i] = (a.bp(br) * .52f * g + b.bp(br) * .8f * g + c.bp(br) * .34f * h) * k;  // little of it: the game lays its own rumble under every train
          const float rail = nz() * (.6f + .4f * h) * k;
          w[i] += (R[0].bp(rail) + R[1].bp(rail) * .9f + R[2].bp(rail) * .7f + R[3].bp(rail) * .5f) * 1.2f;
          w[i] += d.bp(nz()) * .22f * h * turn * smooth(0, .5f, t) * powf(s, .45f);  // the shoes, dry
        }
        // wheels go over a joint near him: two axles, two more under the next car, and so on
        static const float X[] = {1.2f, 3.3f, 8.6f, 10.7f, 23.6f, 25.7f, 31.0f, 33.1f, 37.05f};
        for (float x : X) {
          const float t = BRAKE_T * (1 - sqrtf(std::max(0.f, 1 - (x + .4f * v) / full))), s = speed(t), q = (.22f + .60f * s) * r.r(.8f, 1.2f);
          thump(w, t, 150, 82, 80, 58, .9f * q), puff(w, t, 390, .7f, 75, 1.7f * q, .001f), puff(w, t, 1500, .7f, 170, 1.1f * q * s);
          hardware(w,t,.56f*q,.77f,.94f);
          clack(w, t + r.r(.012f, .03f), .55f, .22f * q);
        }
        // the song. A wheel is a bell held by its shoe: each of its notes either dies at once or feeds itself from the friction until it can grow no more. Which one,
        // changes with the turn of the wheel and with every speck of dirt; three wheels are near enough to be heard one by one
        static const float F[] = {806, 1241, 1712, 2330, 3055, 3910}, A[] = {.72f, 1.0f, .78f, .46f, .26f, .13f};
        for (int q = 0; q < 3; q++) {
          float x[6] = {}, y[6] = {}, cs[6] = {}, sn[6] = {}, tell[6] = {}, slide[6] = {}, shake[6] = {}, amp = 0, dirt = 0, loud = 1;
          const float size = r.r(.93f, 1.07f), away = q ? .55f : 1, spot = r.f(), slot_ = r.r(.2f, .8f);
          for (size_t i = 0; i < w.size(); i++) {
            const float t = i / SR;
            if (i % 32 == 0) {
              const float s = speed(t), roll = V * (t - t * t * .5f / BRAKE_T) / 2.7f + spot, hard = osc(roll) + .5f * osc(roll * 2 + slot_);  // the wheel's own turn: 5 a second, then 4 ..
              float sum = 0;
              dirt = .010f * smooth(0, .05f, s), loud = .75f + .45f * smooth(.55f, .93f, 1 - s);  // the slower, the better the shoe bites
              for (int k = 0; k < 6; k++) sum += x[k] * x[k] + y[k] * y[k];
              for (int k = 0; k < 6; k++) {
                if (r.chance(.004f)) tell[k] = r.chance(.36f) ? r.r(.4f, 1.3f) : r.r(-1.6f, -.3f);  // a note is on or off for a tenth of a second or so
                const float want = smooth(.05f, .30f, 1 - s) * smooth(.002f, .02f, s), own = x[k] * x[k] + y[k] * y[k];
                const float grow = s > .01f ? 130 * (tell[k] + hard - .55f + .5f * want) * want - 40 * (1 - want) - 95 * own - 30 * (sum - own) : -45;
                slide[k] = slide[k] * .997f + .05f * nz(), shake[k] = shake[k] * .8f + .3f * nz();  // no note is held: it drifts, shivers, and sags the harder it sings and the slower the wheel
                const float f = F[k] * size * (1 + .010f * slide[k] + .009f * shake[k] - .014f * sqrtf(own) - .022f * (1 - s) * (1 - s)), an = TAU * f / SR, e = expf(clampf(grow, -160, 130) / SR);
                cs[k] = cosf(an) * e, sn[k] = sinf(an) * e;
              }
            }
            const float n1 = nz() * dirt, n2 = nz() * dirt;
            float o = 0;
            for (int k = 0; k < 6; k++) {
              const float p = x[k] * cs[k] - y[k] * sn[k] + n1, u = x[k] * sn[k] + y[k] * cs[k] + n2;
              x[k] = p, y[k] = u, o += p * A[k];
            }
            amp = amp * .987f + .013f * nz();
            m[i] += o * std::max(.1f, 1 + 3 * amp) * away * loud;  // it scratches as much as it sings
          }
        }
        lay(w, 0, m, .40f);
        // the last metre: the shoes let go and grab again, in jerks one can count
        {
          float t = BRAKE_T - .74f;
          Wave k = len(BRAKE_T + .85f);
          while (t < BRAKE_T) {
            const float s = speed(t) / .137f, a = r.r(.4f, 1.1f) * (.5f + .5f * s) * smooth(1, .7f, s);
            shock(k, t, r.r(.0007f, .0016f), a), puff(k, t, r.r(500, 1100), .8f, 240, a * .8f);
            t += r.r(.75f, 1.3f) / (16 + 95 * s);
          }
          Wave o = k;
          Svf s[4];
          static const float B[] = {92, 187, 318, 655};
          for (int j = 0; j < 4; j++) s[j].set(B[j], 5);
          for (size_t i = (size_t)((BRAKE_T - .8f) * SR); i < k.size(); i++) {
            const float q = k[i];
            o[i] = q * .25f + s[0].bp(q) * 3.0f + s[1].bp(q) * 3.2f + s[2].bp(q) * 2.4f + s[3].bp(q) * 1.4f;
          }
          lay(w, 0, o, .6f);
        }
        // and stands: the car swings on its springs, the couplings run out one after the other, air
        const float t = BRAKE_T - .02f;
        thump(w, t, 92, 51, 30, 21, .6f), puff(w, t, 128, .8f, 21, .7f, .003f), puff(w, t, 330, .7f, 34, .75f, .002f), clack(w, t + .004f, .42f, .75f, 1.6f), clack(w, t + .019f, .58f, .4f, 1.3f);
        for (float q : {.071f, .118f, .203f, .262f}) clack(w, t + q * r.r(.93f, 1.07f), r.r(.4f, .6f), .75f * expf(-q * 6)), thump(w, t + q, 105, 62, 40, 30, .7f * expf(-q * 6));
        puff(w, t + .13f, 3900, .5f, 6.5f, .42f, .06f), puff(w, t + .13f, 1500, .6f, 10, .21f, .04f);
        rub(w, t + .20f, .34f, 330, 240, .30f, 1);  // a spring
        room(w, .18f);  // it happens in a tube
        squash(w, .75f);
        for (size_t i = 0, n = w.size(), f = (size_t)(.25f * SR); i < f; i++) w[n - 1 - i] *= (float)i / f;
        put(std::move(w), .7f);
      }
      break;
    case SX_TRAINHIT:
      for (int v = 0; v < 3; v++) {
        Wave w = len(1.5f);
        shock(w, 0, .005f, 1.6f);
        thump(w, 0, 180, 52, 28, 13, 1.3f);
        puff(w, 0, 700, .45f, 28, 1.9f);
        puff(w, 0, 2600, .5f, 70, 1.0f);
        burst(w,0,235+v*20,.56f,17,1.26f);
        snap(w, .002f, 1.2f, .7f, 14, .10f);
        squash(w, 2.2f);
        squelch(w, .01f, .4f, 1.1f, 2200, 280);
        wet(w, .03f, .7f, 40, .4f);
        put(std::move(w), 1);
      }
      break;
    // Three trumpets on one valve that has not been looked after since 1964: first only air, then the plates begin to swing, flat, and pull themselves up to their
    // notes. No two of them agree
    case SX_TRAINHORN:
      for (int v = 0; v < 2; v++) {
        Wave w = len(2.75f);
        static const float F[] = {309.6f, 372.9f, 491.2f}, late[] = {.018f, .047f, .031f}, B[] = {930, 1130, 1480}, C[] = {1880, 2350, 2790};
        float p[3] = {}, hit[3] = {1, 1, 1}, off[3] = {}, P[3] = {}, air_ = 0, fl = 0, flT = 0, wob[3] = {};
        Svf a[3], b[3], c[3], h, l;
        for (int k = 0; k < 3; k++) a[k].set(F[k] * 1.6f, .8f), b[k].set(B[k], 2.4f), c[k].set(C[k], 2.0f);
        h.set(3400, .5f), l.set(5200, .6f);
        for (size_t i = 0; i < w.size(); i++) {
          const float t = i / SR;
          if (i % 32 == 0) {
            const bool open = v ? t < .36f || (t > .56f && t < 1.76f) : t < 1.72f;
            air_ += ((open ? 1.f : 0.f) - air_) * (open ? .040f : .020f);  // the pipe fills in 20 ms and runs empty in 40
            if (r.chance(.05f)) flT = r.r(-1, 1);
            fl += (flT - fl) * .05f;
            for (int k = 0; k < 3; k++) {
              const float q = air_ * (1 + .10f * fl) * (1 + .08f * wob[k]);
              wob[k] = clampf(wob[k] + .10f * nz(), -1, 1) * .99f;
              const float to = q > .5f ? q : 0;  // below that the plate stays on its seat
              P[k] += (to - P[k]) * (to > P[k] ? .010f + .003f * k : .040f) * (t > late[k] ? 1 : 0);
              off[k] = 1 - .10f * expf(-P[k] * 4.2f) + .006f * fl * P[k] + .003f * wob[k];
            }
          }
          float x = 0;
          const float n = nz();
          for (int k = 0; k < 3; k++) {
            p[k] += F[k] * off[k] / SR;
            if (p[k] >= 1) p[k] -= 1, hit[k] = 1 + .15f * nz(), p[k] += .013f * nz();
            const float q = P[k], s = osc(p[k]), y = tanhf((.9f + 6.5f * q * q) * (s + .28f * osc(2 * p[k] + .1f) - .30f)) + .30f * q;  // the plate is shut longer than it is open
            const float z = (y * q * hit[k] + n * q * .34f * std::max(0.f, s));
            x += a[k].bp(z) * .45f + b[k].bp(z) * 1.8f + c[k].bp(z) * 2.2f + z * .22f;
          }
          w[i] = l.lp(x) * .8f + h.bp(nz()) * .22f * air_ * (1.15f - .8f * std::min(1.f, P[0]));  // breath, most of it before the note
        }
        squash(w, .7f);
        // the tunnel answers: its mouth, the far wall, the bend, each one duller than the last
        Wave e = w;
        static const float at[] = {.047f, .113f, .171f, .246f, .331f, .437f, .561f, .702f}, G[] = {.30f, .27f, .24f, .22f, .19f, .15f, .11f, .07f};
        for (int k = 0; k < 8; k++) {
          if (k == 1 || k == 3 || k == 5) lopass(e, 2300 - 330.f * k);
          lay(w, at[k], e, G[k]);
        }
        for (size_t i = 0, n = w.size(), f = (size_t)(.3f * SR); i < f; i++) w[n - 1 - i] *= (float)i / f;
        put(std::move(w), .8f);
      }
      break;
    case SX_RAILJOINT:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.42f);
        for (float t : {0.f, .0f}) (void)t;
        thump(w, 0, 170, 74 + 5 * v, 55, 36, .85f);
        puff(w, 0, 700, .5f, 70, 1.5f), puff(w, 0, 2200, .6f, 130, .8f);
        hardware(w,0,.68f,.84f+.04f*v,1.f);
        squash(w, 1.6f);
        put(std::move(w), .85f);
      }
      break;
    // A motor with a lopsided weight, in a plastic box, against a thigh. The box jumps and comes down when it likes, on cloth, on the leg, on the keys next to it
    case SX_BUZZ: {  // a motor with a lopsided weight, against a thigh
      Wave w = len(1.5f);
      float p = 0;
      Svf a, b;
      a.set(310, 1.2f), b.set(1500, 1.2f);
      for (size_t i = 0; i < w.size(); i++) {
        const float t = i / SR, on = smooth(0, .05f, t) * smooth(.42f, .36f, t) + smooth(.62f, .67f, t) * smooth(1.06f, .98f, t);
        p += (120 + 48 * on) / SR;
        p -= floorf(p);
        const float x = (p < .2f ? 1.f : -.25f) + .25f * nz();
        w[i] = (a.bp(x) * 1.5f + b.bp(x) * .5f + .5f * osc(p)) * on;
      }
      squash(w, 1.4f);
      put(std::move(w), .55f);
    } break;
    case SX_BUY: {
      Wave w = len(1.3f);
      clack(w, 0, .9f, .7f), clack(w, .055f, 1.15f, .5f);
      rub(w, .06f, .10f, 900, 1700, .3f);
      thump(w, .17f, 160, 88, 50, 34, .9f), clack(w, .17f, .7f, .7f);
      hardware(w,.194f,.49f,1.38f,.76f);
      looseParts(w,.245f,.29f,1.6f,4);
      put(std::move(w), .7f);
    } break;
    case SX_NOPE: {
      Wave w = len(.5f);
      for (int k = 0; k < 2; k++) {
        float p = 0;
        Svf s;
        s.set(1100, .8f);
        const size_t i0 = (size_t)(k * .17f * SR), n = (size_t)((k ? .24f : .12f) * SR);
        for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
          p += (k ? 98.f : 116.5f) / SR;
          p -= floorf(p);
          w[i0 + i] += s.lp(tanhf(3 * (p < .5f ? 1.f : -1.f) + .4f * osc(p * 5))) * smooth(0, 200, (float)i) * smooth((float)n, n - 500.f, (float)i);
        }
      }
      put(std::move(w), .5f);
    } break;
    case SX_WAVE: {  // here they come: a breath in, a slab of iron, and low brass that bends the wrong way
      Wave w = len(4.2f);
      Svf s;
      for (size_t i = 0; i < (size_t)(.72f * SR); i++) {
        const float u = i / (.72f * SR);
        if (i % 32 == 0) s.set(300 + 4200 * u * u, 1.1f);
        w[i] += s.bp(nz()) * u * u * u * 1.3f;
      }
      const float t0 = .74f;
      shock(w, t0, .004f, 1.3f);
      thump(w, t0, 130, 36, 16, 2.2f, 1.8f);
      puff(w, t0, 1700, .4f, 24, 1.3f);
      for (float f : {97.f, 163.f, 271.f, 438.f, 717.f, 1193.f, 1871.f}) ping(w, t0, f * r.r(.99f, 1.01f), 2.0f + f * .004f, .42f);
      static const float n[] = {41.2f, 61.7f, 82.4f, 87.3f, 123.5f};
      float p[10] = {};
      Svf l;
      for (size_t i = (size_t)(t0 * SR); i < w.size(); i++) {
        const float t = i / SR - t0, bend = 1 - .058f * smooth(.9f, 2.6f, t), e = smooth(0, .05f, t) * expf(-t * .95f);
        if (i % 32 == 0) l.set(260 + 1700 * expf(-t * 1.9f) + 300 * osc(t * 5.5f) * e, .9f);
        float x = 0;
        for (int k = 0; k < 10; k++) {
          p[k] += n[k / 2] * (k & 1 ? 1.006f : .995f) * bend / SR;
          p[k] -= floorf(p[k]);
          x += p[k] - .5f;
        }
        w[i] += l.lp(tanhf(x * .8f)) * e * 1.1f;
      }
      squash(w, 1.5f);
      room(w, .16f);
      put(std::move(w), .95f);
    } break;
    case SX_CLEAR: {  // silence, and a tune that is nearly friendly
      Wave w = len(4.2f);
      thump(w, 0, 90, 41, 14, 3, 1.1f);
      puff(w, 0, 900, .5f, 22, .7f);
      static const int m[] = {52, 59, 64, 68, 71, 76};
      for (int k = 0; k < 6; k++) {
        const float t = .02f + (k > 2 ? .10f * (k - 2) : .008f * k), f = noteHz(m[k]);
        for (int h = 1; h < 7; h++) ping(w, t, f * h * (1 + .0007f * h * h), 1.1f + .8f * h, .42f / powf((float)h, 1.25f));
      }
      static const float hz[] = {1318.5f, 1661.2f};
      for (int k = 0; k < 2; k++) bell(w, .62f + .20f * k, hz[k], 3.2f, .22f);
      Svf l;
      float p[6] = {};
      static const float pd[] = {82.4f, 123.5f, 207.65f};
      for (size_t i = 0; i < w.size(); i++) {
        const float t = i / SR, e = smooth(0, .8f, t) * smooth(4.1f, 2.2f, t);
        if (i % 32 == 0) l.set(420 + 500 * e, .8f);
        float x = 0;
        for (int k = 0; k < 6; k++) p[k] += pd[k / 2] * (k & 1 ? 1.004f : .997f) / SR, p[k] -= floorf(p[k]), x += p[k] - .5f;
        w[i] += l.lp(x) * e * .28f;
      }
      room(w, .2f);
      put(std::move(w), .75f);
    } break;
    case SX_HEART:
      for (int v = 0; v < 2; v++) {
        Wave w = len(.60f);
        thump(w, .002f, 88, 43, 30, 22, 1.3f);
        puff(w, .002f, 150, .8f, 40, .5f, .006f);
        thump(w, .215f, 110, 54, 34, 30, .85f);
        puff(w, .215f, 210, .8f, 55, .3f, .005f);
        squash(w, 1.6f);
        put(std::move(w), .9f);
      }
      break;
    case SX_DEATH: {
      Wave w = len(5.0f);
      shock(w, 0, .006f, 1.2f);
      thump(w, 0, 120, 23, 3.5f, 1.0f, 1.9f);
      thump(w, .55f, 88, 40, 22, 9, .8f), thump(w, .78f, 100, 50, 22, 12, .5f), thump(w, 1.75f, 80, 36, 18, 7, .7f);  // two more beats, the second one alone
      static const float n[] = {73.4f, 87.3f, 110, 146.8f, 155.6f};
      float p[10] = {};
      Svf l;
      for (size_t i = 0; i < w.size(); i++) {
        const float t = i / SR, stop = 1 - .55f * smooth(.3f, 4.2f, t), e = smooth(0, .02f, t) * smooth(5, 1.2f, t);
        if (i % 32 == 0) l.set(200 + 1500 * expf(-t * .9f), .9f);
        float x = 0;
        for (int k = 0; k < 10; k++) p[k] += n[k / 2] * (k & 1 ? 1.005f : .996f) * stop / SR, p[k] -= floorf(p[k]), x += p[k] - .5f;
        w[i] += l.lp(tanhf(x * .7f)) * e * .75f;
      }
      squelch(w, .02f, .5f, .5f, 900, 200);
      for (float a : {1.05f, 1.6f}) bell(w, a, a > 1.5f ? 311.1f : 370, 1.6f, .2f);
      squash(w, 1.4f);
      room(w, .2f);
      for (int i = 0; i < 180; i++) w[i] *= i / 180.f;  // from the deep, not off a switch
      put(std::move(w), .95f);
    } break;
    // ---- small life of the place
    case SX_DRIP:
      for (int v = 0; v < 6; v++) {
        Wave w = len(.30f);
        const float f = 760 + 230 * v;
        drop(w, .002f, f, 1);
        drop(w, .018f + .004f * v, f * 1.7f, .45f);
        puff(w, 0, 4200, .8f, 420, .25f);
        put(std::move(w), .5f);
      }
      break;
    case SX_RAT:
      for (int v = 0; v < 5; v++) {
        Wave w = len(.8f);
        float t = .01f;
        for (int k = 0; k < 2 + v; k++) {
          const float f = r.r(3300, 5200), d = r.r(.04f, .09f);
          sweep(w, t, d, f, f * r.r(1.1f, 1.5f), .7f, r.r(.5f, 1), .3f);
          t += d + r.r(.03f, .1f);
        }
        for (int k = 0; k < 14; k++) puff(w, .1f + .6f * r.f(), r.r(2500, 5000), 1.2f, 420, .22f * r.f());  // claws
        put(std::move(w), .4f);
      }
      break;
    case SX_SHUFFLE:
      for (int v = 0; v < 6; v++) {  // a shoe that is not lifted
        Wave w = len(.55f);
        const float d = .24f + .03f * v;
        rub(w, 0, d, 700 + 80 * v, 1500, .8f, .9f);
        for (int k = 0; k < 10; k++) puff(w, d * r.f(), r.r(1800, 4600), 1.1f, 320, .3f * r.f());
        thump(w, d, 130, 78, 50, 50, .8f), puff(w, d, 600, .6f, 100, .7f);
        put(std::move(w), .6f);
      }
      break;
    case SX_STEP_TILE:
      for (int v = 0; v < 8; v++) {  // boots on tile: heel, sole, grit
        Wave w = len(.26f);
        const float s = .046f + .005f * (v % 4), p = r.r(.92f, 1.1f);
        thump(w, 0, 190 * p, 98, 90, 80, .62f);
        puff(w, 0, 1350 * p, .6f, 165, 1.0f);
        puff(w, 0, 3900 * p, .7f, 330, .4f);
        particle(w,0,610*p,.31f,5.2f);
        puff(w, s, 900 * p, .6f, 130, .55f, .002f);
        grit(w,s*.6f,.08f,7,.28f,1600,4300);
        put(std::move(w), .75f);
      }
      break;
    case SX_LANDTILE:
      for (int v = 0; v < 6; v++) {  // two feet or a knee, whichever comes first
        static const float P[6] = {1, .84f, 1.14f, .93f, 1.24f, .77f};
        Wave w = len(.42f);
        const float p = P[v], g = .012f + .006f * ((v * 5) % 6);
        thump(w, 0, 170 * p, 76 * p, 60, 42, .85f), puff(w, 0, 620 * p, .5f, 60, 1.2f + .16f * ((v * 7) % 5)), puff(w, g, 1500 * p, .6f, 120, .7f), thump(w, g * 1.2f, 130 * p, 66 * p, 50, 40, .3f + .13f * (v % 4));
        grit(w,.02f,.16f,9,.31f,1770,5100);
        squash(w, 1.4f);
        put(std::move(w), .85f);
      }
      break;
    case SX_LIMB:
      for (int v = 0; v < 8; v++) {  // somebody who does not catch himself: cloth, meat, then whatever was loose in him
        static const float P[8] = {1, .80f, 1.22f, .90f, 1.35f, .72f, 1.10f, .97f};
        Wave w = len(.46f);
        const float p = P[v];
        puff(w, 0, 330 * p, .55f, 40, 1.4f, .004f), thump(w, .001f, 128 * p, 58 * p, 46, 30, .9f), puff(w, .003f, 950 * p, .6f, 75, .55f, .002f);
        if (v % 3 == 1) puff(w, .055f + .01f * v, 420 * p, .6f, 60, .7f, .002f), thump(w, .055f + .01f * v, 118 * p, 64, 50, 44, .5f);  // the other half of him
        rub(w, .01f, .12f, 500, 1100, .12f, .9f);
        squash(w, 1.5f);
        squelch(w, .01f, .16f + .03f * (v & 3), .34f, 1200, 300);
        if (v & 1) wet(w, .03f, .22f, 8, .16f, 200, 900);
        if (v == 4 || v == 7) snap(w, .004f, .16f, .8f, 3, .02f);
        put(std::move(w), .8f);
      }
      break;
    // Hit feedback uses one, two or three dry contacts. A distinct spacing
    // remains legible even when the bright top is masked by automatic fire.
    case SX_HIT:
    case SX_KILL:
    case SX_HEADSHOT: {
      Wave w=len(kind==SX_HIT?.055f:kind==SX_KILL?.11f:.26f);
      hardware(w,0,1.05f,1.13f,.92f);
      if(kind!=SX_HIT)hardware(w,.046f,.92f,.67f,1.07f);
      if(kind==SX_HEADSHOT)hardware(w,.092f,.84f,1.49f,.65f);
      put(std::move(w),.65f);
    } break;
    case SX_RADIO:
      for (int v = 0; v < 3; v++) {  // dispatch is on the line: the key, her breath in the carrier, the key again
        Wave w = len(.34f);
        Svf a;
        a.set(1900 + 150 * v, .9f);
        const float d = .20f + .03f * v;
        clack(w, .001f, 2.1f, .35f, .5f), puff(w, .001f, 1700, 1, 260, .7f);
        for (size_t i = (size_t)(.012f * SR); i < (size_t)(d * SR); i++) {
          const float t = i / SR;
          w[i] += a.bp(nz()) * (.30f + .16f * osc(t * 31) * osc(t * 7.3f)) * smooth(.012f, .02f, t);
        }
        puff(w, d, 2300, .8f, 90, 1.1f), clack(w, d + .035f, 1.8f, .3f, .5f);
        hipass(w, 700), lopass(w, 3400);
        put(std::move(w), .6f);
      }
      break;
    case SX_KIT:
      kit();
      break;
  }
}
// What the band below plays on. Machines, a break that was sampled once too often, and a guitar through something broken.
enum KitHit { KT_KICK, KT_KICK2, KT_SNARE, KT_SNARE2, KT_GHOST, KT_HAT, KT_OPEN, KT_CRASH, KT_ANVIL, KT_PIPE, KT_TOM, KT_CHUG, KT_CHUG5, KT_RING, KT_CHOIR, KT_RISE, KT_SUB, KT_SIREN, KT_STAB, KT_N };
void Smith::kit() {
  auto crushed = [&](Wave &w, int hold, float bits) {
    float h = 0;
    for (size_t i = 0; i < w.size(); i++) {
      if (i % hold == 0) h = roundf(w[i] * bits) / bits;
      w[i] = w[i] * .35f + h * .65f;
    }
  };
  {
    Wave w = len(.42f);  // kick: click, knock, floor
    thump(w, 0, 280, 53, 48, 15, 1.35f), puff(w, 0, 3400, .6f, 220, 1.3f), puff(w, 0, 420, .6f, 60, .9f), puff(w, 0, 1300, .7f, 130, .7f);
    squash(w, 2.4f), put(std::move(w), .98f);
  }
  {
    Wave w = len(.60f);  // the big one
    thump(w, 0, 230, 46, 36, 9, 1.5f), puff(w, 0, 2600, .5f, 140, 1.6f), puff(w, 0, 900, .5f, 36, 1.1f), shock(w, 0, .002f, .8f);
    squash(w, 3), put(std::move(w), 1);
  }
  for (int v = 0; v < 2; v++) {
    Wave w = len(.36f);  // snare
    thump(w, 0, 330, 186 + 14 * v, 60, 26, 1.0f), puff(w, 0, 2300 + 500 * v, .45f, 26, 1.5f), puff(w, 0, 6500, .5f, 34, .9f), ping(w, 0, 331, 24, .4f);
    squash(w, 2.3f), crushed(w, 2, 90), put(std::move(w), .95f);
  }
  {
    Wave w = len(.16f);
    puff(w, 0, 1900, .5f, 60, .8f), thump(w, 0, 260, 190, 50, 50, .4f);
    crushed(w, 3, 40), put(std::move(w), .5f);
  }
  for (int v = 0; v < 2; v++) {
    Wave w = len(v ? .42f : .09f);
    for (float f : {3140.f, 4270.f, 5310.f, 6430.f, 8210.f, 9630.f}) ping(w, 0, f, v ? 14 : 70, .16f);
    puff(w, 0, 8800, .6f, v ? 14 : 80, 1.1f);
    crushed(w, 2, 60), hipass(w, 3200), put(std::move(w), .6f);
  }
  {
    Wave w = len(2.2f);
    for (int k = 0; k < 16; k++) ping(w, 0, 900 * powf(1.19f, (float)k) * r.r(.97f, 1.03f), 2.4f + .2f * k, .11f);
    puff(w, 0, 5200, .4f, 3.2f, 1.1f), puff(w, 0, 1800, .5f, 9, .8f);
    squash(w, 1.8f), put(std::move(w), .8f);
  }
  {
    Wave w = len(.9f);  // a hammer on rail
    for (float f : {417.f, 1093.f, 1980.f, 3140.f, 4630.f}) ping(w, 0, f, 6 + f * .004f, .5f);
    puff(w, 0, 3000, .5f, 200, 1.4f), squash(w, 2.6f), crushed(w, 2, 60), put(std::move(w), .8f);
  }
  {
    Wave w = len(.5f);
    for (float f : {733.f, 1871.f, 3390.f, 5210.f}) ping(w, 0, f, 13 + f * .005f, .5f);
    puff(w, 0, 2400, .6f, 240, .9f), squash(w, 2), put(std::move(w), .7f);
  }
  {
    Wave w = len(.6f);
    thump(w, 0, 170, 72, 20, 9, 1.4f), puff(w, 0, 900, .6f, 60, .8f), squash(w, 2.6f), put(std::move(w), .9f);
  }
  // guitar: strings struck and stopped, through a fuzz, into a box. E, and E with its fifth and octave
  auto guitar = [&](float T, float stop, std::initializer_list<float> hz, float bend = 0) {
    Wave w = len(T);
    for (float f0 : hz)
      for (float dt : {0.f, .0031f}) {
        const int N = std::max(8, (int)(SR / f0 - .5f));
        std::vector<float> d((size_t)N);
        float lp = 0;
        for (float &x : d) lp += (nz() - lp) * .55f, x = lp;
        float prev = 0;
        size_t i0 = (size_t)((dt + .001f) * SR);
        for (size_t i = i0; i < w.size(); i++) {
          const size_t k = (i - i0) % N;
          const float y = d[k], t = (i - i0) / SR;
          d[k] = (y * .52f + prev * .48f) * (t > stop ? .955f : .9975f);
          prev = y;
          w[i] += y;
        }
      }
    Svf a, b, c, e;
    a.set(110, .7f), b.set(780, .8f), c.set(4300, .7f), e.set(2400, 1.2f);
    float ph = 0;
    for (float &x : w) {
      ph += bend / SR;
      float y = a.hp(x);
      y = tanhf((y + .9f * b.bp(y)) * 9 + .15f);
      y = tanhf(y * 2.2f);
      x = c.lp(y + .5f * e.bp(y)) * (1 + (bend > 0 ? .3f * osc(ph) : 0));
    }
    return w;
  };
  put(guitar(.20f, .055f, {41.2f, 82.4f}), .7f);
  put(guitar(.24f, .085f, {41.2f, 61.74f, 82.4f}), .7f);
  put(guitar(2.0f, 1.3f, {41.2f, 61.74f, 82.4f, 87.3f}, 5.5f), .7f);
  {
    Wave w = len(2.6f);  // people who should not be singing: a minor second in it
    static const float tune[] = {40, 40}, up[] = {47, 47}, hi[] = {52, 52}, off[] = {53, 53};
    for (const float *t : {tune, up, hi, off})
      for (int k = 0; k < 2; k++) Mouth(620 + k * 17 + (int)t[0]).say(w, .02f + .03f * k, "'a:::::::::::::::::::::o::", {110, k ? .96f : 1.12f, 1, .09f, 1}, t == off ? .5f : 1, t);
    for (size_t i = 0; i < w.size(); i++) w[i] *= smooth(0, .12f, i / SR) * smooth(2.6f, 1.6f, i / SR);
    room(w, .3f), room(w, .2f), put(std::move(w), .75f);
  }
  {
    Wave w = len(3.48f);  // two bars of something coming
    Svf s;
    float p = 0;
    for (size_t i = 0; i < w.size(); i++) {
      const float u = (float)i / w.size(), f = 180 * powf(9, u * u);
      if (i % 32 == 0) s.set(400 + 6500 * u * u, 2.2f);
      p += f / SR;
      p -= floorf(p);
      w[i] = (s.bp(nz()) + (p - .5f) * .35f) * u * u * (.75f + .25f * osc(i / SR * (4 + 14 * u)));
    }
    squash(w, 1.5f), put(std::move(w), .7f);
  }
  {
    Wave w = len(2.4f);
    thump(w, 0, 82, 30, 2.2f, 1.7f, 1.6f), squash(w, 1.7f), put(std::move(w), .95f);
  }
  {
    Wave w = len(1.74f);  // a siren that turns once a bar
    float p = 0;
    Svf s;
    s.set(1500, .8f);
    for (size_t i = 0; i < w.size(); i++) {
      const float u = (float)i / w.size();
      p += (440 + 220 * sinf(PI * u)) / SR;
      p -= floorf(p);
      w[i] = s.lp(tanhf(3 * (p - .5f))) * smooth(0, .1f, u) * smooth(1, .8f, u);
    }
    room(w, .3f), put(std::move(w), .5f);
  }
  {
    Wave w = len(.55f);
    float p[6] = {};
    Svf s;
    static const float n[] = {164.8f, 174.6f, 246.9f};
    for (size_t i = 0; i < w.size(); i++) {
      const float t = i / SR;
      if (i % 32 == 0) s.set(500 + 4200 * expf(-t * 9), 2.2f);
      float x = 0;
      for (int k = 0; k < 6; k++) p[k] += n[k / 2] * (k & 1 ? 1.007f : .994f) / SR, p[k] -= floorf(p[k]), x += p[k] - .5f;
      w[i] = s.lp(tanhf(x * 1.4f)) * expf(-t * 7);
    }
    squash(w, 1.8f), crushed(w, 2, 60), put(std::move(w), .75f);
  }
}
void Smith::street(int kind) {
  switch (kind) {
    case SX_SHOT:
      for (int v = 0; v < 5; v++) {  // out of doors: a crack, a push, and the block answers
        Wave w = len(.95f);
        gun(w, .0005f, 1.1f, 1.05f, 900, 48, 88, .85f, 1.8f);
        Wave m = len(.95f);
        air(m, .004f, .42f, .34f, .9f);
        for (int k = 0; k < 4; k++) puff(m, .028f + .031f * k * r.r(.8f, 1.2f), 1500 - 210 * k, .5f, 60, .26f / (1 + .6f * k), .002f);  // the nearest walls
        clack(m, .043f + .003f * v, 1.1f, .10f), clack(m, .072f + .004f * v, .92f, .13f);
        cartridge(m,.45f+.05f*v,2920+240*v,.065f,3,true);
        lay(w, 0, m);
        put(std::move(w), .96f);
      }
      break;
    case SX_SMG:
      for (int v = 0; v < 6; v++) {
        Wave w = len(.46f);
        gun(w, .0004f, 1.15f, .95f, 1180, 74, 112, .72f, 1.9f);
        Wave m = len(.46f);
        air(m, .003f, .22f, .28f, .8f);
        for (int k = 0; k < 2; k++) puff(m, .026f + .03f * k, 1400 - 300 * k, .5f, 80, .20f, .002f);
        clack(m, .027f + .002f * (v % 3), 1.25f, .12f, .8f), clack(m, .052f + .002f * (v % 3), 1, .15f, .8f);
        lay(w, 0, m);
        put(std::move(w), .92f);
      }
      break;
    case SX_BOOM:
      for (int v = 0; v < 3; v++) {
        Wave w = len(4.6f);
        shock(w, 0, .011f, 2.2f, .9f);
        puff(w, 0, 2100, .35f, 34, 2.7f), puff(w, .0008f, 6400, .5f, 80, 1.2f);
        thump(w, 0, 180, 34, 11, 2.4f, 1.5f), thump(w, .07f, 84, 40, 4, 3.2f, .7f);
        puff(w, 0, 380, .4f, 11, 2.4f, .001f);
        roar(w, 0, 6000, 170, 2.8f - v * .3f, 1.5f, 4.2f, .6f);
        roar(w, .17f, 1700, 90, 1.8f, 1.15f, 1.7f, .9f);
        for (int k = 0; k < 44; k++) puff(w, .02f + .9f * r.f() * r.f(), r.r(260, 1500), .7f, r.r(26, 80), r.r(.2f, .8f), .001f);  // it burns in lumps
        crumple(w, .01f, .5f, 22, .6f, .8f);
        squash(w, 2, .2f);
        Wave m = len(4.6f);
        for (int k = 0; k < 4; k++) looseParts(m, .7f + k * .4f + v * .1f, .22f, .8f + .3f * k, 6);
        for (int k = 0; k < 46; k++) {
          const float t = .5f + 3 * powf(r.f(), 1.4f), a = .30f * (1 - t / 4.4f) * r.f();
          particle(m,t,r.r(560,2820),a*1.30f,r.r(2.45f,5.9f));
          if(k%3==0)ceramicChip(m,t+.002f,r.r(2100,4500),a*.54f);
        }
        lay(w, 0, m, .7f);
        room(w, .16f);
        put(std::move(w), 1);
      }
      break;
    case SX_CRASH:
      for (int v = 0; v < 6; v++) {  // 0-1 fender benders, 2-3 proper crashes, 4-5 wrecks
        const int z = v / 2;
        const float p = 1.06f - z * .09f + v % 2 * .08f;
        Wave w = len(.95f + z * .65f);
        shock(w, 0, .0016f + .0016f * z, 1.1f + .3f * z);
        thump(w, 0, 190, 62 - z * 6, 46 - 8 * z, 17 - z * 3, 1.0f + .2f * z);
        puff(w, 0, 430, .5f, 34 - z * 6, 1.4f, .0008f), puff(w, 0, 1700, .45f, 60 - z * 13, 1.5f);
        // Weight under the folded body and the first hard bite of the frame.
        burst(w,0,174*p,.62f,19-z*2,1.7f,.0011f);
        hardware(w,.003f,.85f,p,.95f);
        crumple(w, .003f, .11f + .22f * z, 12 + z * 14, .9f, p);
        rub(w, .02f, .10f + .20f * z, 1400 * p, 520, .5f + .2f * z, 1);  // steel folding over steel
        for (int k = 0; k < 5 + 7 * z; k++) snap(w, .01f + (.1f + .3f * z) * r.f(), .25f, r.r(1.2f, 2), 2, .01f);  // clips and lamps
        squash(w, 1.7f + .25f * z);
        if (z) {
          Wave m = len(.95f + z * .65f);
          shards(m, .05f, .4f + z * .3f, 12 + z * 12, .16f);
          looseParts(m, .20f + .06f * (v % 2), .26f, 1.15f + v % 2 * .3f, 6 + z);
          roar(m, .03f, 2600, 500, 6, 6 - z, .22f, .7f);
          lay(w, 0, m);
        }
        room(w, .11f + .04f * z);
        put(std::move(w), .97f);
      }
      break;
    case SX_GLASS:
      for (int v = 0; v < 4; v++) {
        Wave w = len(1.5f);
        pane(w,1.f,v);
        squash(w,1.19f);
        put(std::move(w),.77f);
      }
      break;
    case SX_PUNCH:
      for (int v = 0; v < 6; v++) {  // cloth, meat, bone, breath
        Wave w = len(.32f);
        thump(w, 0, 240, 98 + 6 * v, 75, 52, .75f);
        puff(w, 0, 640 + 90 * v, .5f, 66, 1.9f, .0004f), puff(w, .001f, 1900, .55f, 130, 1.1f), puff(w, 0, 4200, .7f, 300, .4f);
        if (v % 3 == 2) snap(w, .002f, .4f, .9f, 3, .01f);
        squash(w, 1.9f);
        rub(w, .02f, .10f, 1200, 2400, .10f, .8f);
        put(std::move(w), .92f);
      }
      break;
    case SX_STEP:
      for (int v = 0; v < 8; v++) {  // rubber on pavement: heel, roll, ball, grit
        Wave w = len(.20f);
        const float p = r.r(.9f, 1.12f), s = .040f + .005f * (v % 4);
        thump(w, 0, 180 * p, 92, 80, 85, .5f);
        puff(w, 0, 1000 * p, .6f, 170, 1.0f, .0005f), puff(w, .001f, 2900 * p, .7f, 330, .35f);
        rub(w, .008f, s, 1500 * p, 2300, .10f, .8f);
        puff(w, s, 1500 * p, .7f, 170, .46f, .003f);
        for (int k = 0; k < 8; k++) puff(w, s * .5f + .09f * r.f(), r.r(2800, 6400), 1.4f, 420, .20f * r.f());
        put(std::move(w), .7f);
      }
      break;
    case SX_STEP_SOFT:
      for (int v = 0; v < 6; v++) {  // it gives, and the grass comes with it
        Wave w = len(.28f);
        puff(w, 0, 330 + 40 * v, .6f, 55, .9f, .006f), thump(w, 0, 110, 70, 40, 60, .35f);
        rub(w, .01f, .13f, 2300, 3800, .28f, 1);
        for (int k = 0; k < 14; k++) puff(w, .15f * r.f(), r.r(1600, 5200), 1.3f, 300, .34f * r.f());
        put(std::move(w), .6f);
      }
      break;
    case SX_STEP_METAL:
      for (int v = 0; v < 6; v++) {  // a plate over nothing
        Wave w = len(.50f);
        puff(w,0,174+v*9,.66f,23,1.5f,.0006f);
        puff(w,0,740,.62f,91,.76f);
        hardware(w,.0006f,.63f,.78f,.98f);
        looseParts(w,.02f,.16f,.69f,4);
        put(std::move(w), .65f);
      }
      break;
    case SX_STEP_WOOD:
      for (int v = 0; v < 6; v++) {
        Wave w = len(.26f);
        puff(w, 0, 900, .6f, 170, .7f), puff(w, .034f + .003f * v, 1300, .7f, 190, .3f, .002f);
        ping(w, 0, 131 + v * 9, 40, .7f), ping(w, 0, 262 + v * 14, 55, .5f), ping(w, .001f, 498 + 18 * v, 85, .3f), ping(w, .001f, 870, 130, .16f);
        if (v % 3 == 1) rub(w, .05f, .09f, 700, 420, .12f, 1);
        put(std::move(w), .7f);
      }
      break;
    case SX_THUNDER:
      for (int v = 0; v < 3; v++) {  // the near end of the bolt tears, the far end rolls in from the other side of town
        Wave w = len(7.5f);
        if (v)
          for (int k = 0; k < 9; k++) puff(w, .28f * r.f(), r.r(900, 3400), .45f, r.r(8, 26), r.r(.4f, 1.1f) * (v == 1 ? 1 : .5f), .002f);
        Wave low = len(2.5f);  // it has no highs, so a third of the samples will do: everything three times as quick, then stretched
        for (int k = 0; k < 11; k++) {
          const float t = .05f + 3.6f * powf(r.f(), 1.3f);
          roar(low, t / 3, 3 * r.r(420, 1500) / (1 + t), 3 * 62.f, 5.1f, 3 * r.r(.8f, 1.7f), .58f * r.r(.6f, 1.4f) / (1 + t * .25f), .8f);
        }
        for (size_t i = 0; i + 3 < w.size(); i++) w[i] += lerpM(low[i / 3], low[i / 3 + 1], i % 3 / 3.f);
        for (int k = 0; k < 16; k++) {  // the lumps in it that even a small speaker can say
          const float t = .1f + 3.8f * powf(r.f(), 1.2f);
          puff(w, t, r.r(240, 620), .5f, r.r(3, 7), r.r(.25f, .6f) / (1 + .3f * t), .03f);
        }
        thump(w, .02f, 62, 33, 3, 1.1f, .8f);
        squash(w, 1.5f, .2f);
        put(std::move(w), .85f);
      }
      break;
    case SX_RUBBLE:
      for (int v = 0; v < 3; v++) {
        Wave w = len(3.8f);
        roar(w, .01f, 1100, 110, 2, 1.5f, 1.3f, .8f);
        thump(w, .03f, 95, 38, 7, 3, 1.1f);
        for (int k = 0; k < 54; k++) {
          const float u = r.f(), t = .02f + 2.5f * u * u, a = (1 - u * .8f) * r.r(.25f, 1), p = r.r(.6f, 1.5f);
          puff(w, t, 480 * p, .7f, r.r(36, 85), a * 1.1f, .0008f);
          thump(w, t, 210 * p, 80 * p, 50, r.r(36, 60), a * .5f);
          if(k&1)particle(w,t,1980*p,a*.62f,4.4f),ceramicChip(w,t+.004f,r.r(1500,3300),a*.20f);
        }
        squash(w, 1.5f);
        grit(w,.5f,3.f,80,.18f,1290,4240);
        room(w, .13f);
        put(std::move(w), .96f);
      }
      break;
    case SX_CLANK:
      for (int v = 0; v < 4; v++) {
        Wave w = len(.80f);
        puff(w,0,900,.5f,110,.94f);
        thump(w,0,190,105,60,45,.64f);
        hardware(w,0,1.17f,1+v*.046f,.97f);
        hardware(w,.024f+.007f*v,.66f,.92f+v*.05f,.84f);
        looseParts(w,.056f,.22f,.81f,3);
        squash(w, 1.35f);
        put(std::move(w), .9f);
      }
      break;
  }
}
// ---- engines -----------------------------------------------------------------
// An engine is a train of explosions blown down a pipe. Each cylinder fires at its own place in the two turns of the crank, a little stronger or weaker than
// its neighbours; the pulse is rounded by the valve (sharper with the throttle open), rings in the exhaust, and leaves through the silencer. Uneven firing
// gives a V8 its burble and a V-twin its limp.
struct MotorSpec {
  int cyl;
  float at[8];
  int bank;
  float uneven, idle, red;  // at: when each cylinder fires, 0..1 over two turns. bank: bit set = second exhaust pipe. uneven: how much the cylinders differ
  float pipe, back, shut, open, silOff, silOn;  // pipe: length in milliseconds there and back, and how much returns. shut, open: corner of the pulse in Hz off
                                                // and on the throttle. sil: corner of the silencer
  float body, bodyG, intake, intakeG, knock, knockF, whine, teeth, lope, rasp, gain;
  float cam = 0, camG = 0;  // resonance of the box, roar of the air filter, rattle and its pitch, gear whine and its order, wandering idle, distortion. cam: revs at which
     // the valves change to their wilder cam, camG: how much the intake shouts then
};
static const MotorSpec MOTOR[VK_N] = {
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .13f,
     720,   5400,
     7.4f,  .46f,
     170,   640,
     620,   1700,
     118,   .8f,
     260,   .34f,
     .05f,  1900,
     .010f, 9.2f,
     .010f, 1.1f,
     1.00f},  // cab: a tired six
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .06f,
     700,   5600,
     6.6f,  .40f,
     170,   700,
     640,   1900,
     132,   .6f,
     290,   .30f,
     .02f,  2100,
     .008f, 9.2f,
     .005f, 1.0f,
     .85f},
    {4, {0, .25f, .5f, .75f}, 0, .15f, 820, 6400, 5.2f, .50f, 230, 1100, 900, 2700, 176, .7f, 380, .50f, .05f, 2600, .014f, 11.3f, .008f, 1.5f, .92f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0x2A,  .12f,
     900,   8000,
     4.1f,  .56f,
     300,   2300,
     1300,  5600,
     205,   .6f,
     520,   .95f,
     .02f,  3000,
     .022f, 13.7f,
     .006f, 2.4f,
     .95f},  // sport: a flat six with a howl
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .24f,
     760,   6200,
     9.6f,  .62f,
     210,   1050,
     760,   2900,
     82,    1.2f,
     210,   .55f,
     .03f,  1700,
     .008f, 8.1f,
     .030f, 2.0f,
     1.18f},  // muscle: left and right pipes fire out of step
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .13f,
     650,   5400,
     8.2f,  .46f,
     160,   720,
     560,   1700,
     88,    1.0f,
     190,   .42f,
     .03f,  1700,
     .010f, 8.6f,
     .008f, 1.3f,
     .95f},
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .06f,
     620,   5600,
     8.0f,  .36f,
     140,   560,
     480,   1300,
     96,    .8f,
     210,   .25f,
     .01f,  1700,
     .006f, 8.6f,
     .004f, 1.0f,
     .72f},
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .15f,
     700,   6000,
     7.4f,  .52f,
     180,   960,
     680,   2300,
     104,   1.0f,
     240,   .50f,
     .03f,  1900,
     .012f, 9.2f,
     .010f, 1.6f,
     1.02f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .18f,
     720,   4800,
     7.8f,  .44f,
     180,   640,
     640,   1700,
     108,   .9f,
     240,   .36f,
     .22f,  1700,
     .016f, 9.9f,
     .012f, 1.2f,
     1.00f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .20f,
     620,   3400,
     11.5f, .50f,
     130,   520,
     420,   1300,
     66,    1.3f,
     150,   .38f,
     .85f,  1350,
     .024f, 14.1f,
     .010f, 1.5f,
     1.15f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .14f,
     580,   2700,
     13.5f, .48f,
     115,   430,
     360,   1050,
     58,    1.5f,
     130,   .34f,
     .60f,  1150,
     .030f, 17.3f,
     .008f, 1.4f,
     1.40f},
    {4,    {0, .25f, .5f, .75f}, 0, .10f, 900, 8400, 4.4f, .55f, 260, 1700, 1150, 3900, 190, .55f, 470, .62f, .03f, 2900, .014f, 10.6f, .010f, 1.9f, .90f,
     5800, .75f},  // Type R: a small four that wakes up at 5800
    {4,    {0, .25f, .5f, .75f}, 0, .08f, 880, 9000, 4.0f, .58f, 270, 1900, 1200, 4600, 172, .60f, 500, .62f, .03f, 3100, .022f, 12.4f, .008f, 2.0f, .90f,
     5850, .75f},  // S2000: the same trick, up to nine thousand
    {6,    {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0x2A, .08f, 820, 8000, 4.6f, .58f, 270, 1900, 1150, 4700, 158, .65f, 430, .75f, .02f, 2700, .018f, 11.8f,
     .006f, 2.1f, .92f, 5800, .60f},  // NSX: a V6 right behind your head
    {4,    {0, .25f, .5f, .75f}, 0, .11f, 800, 7400, 5.0f, .52f, 210, 1250, 900, 3000, 150, .65f, 390, .70f, .03f, 2500, .010f, 10.2f, .008f, 1.7f, .90f,
     5200, 1.0f},
    {4,    {0, .25f, .5f, .75f}, 0, .15f, 1000, 8200, 5.6f, .64f, 250, 1900, 1150, 5000, 118, .95f, 420, .68f, .03f, 2600, .012f, 10.2f, .022f, 2.4f, .92f,
     5400, .70f},  // tuned: a wide pipe and no patience
    {4,   {0, .25f, .5f, .75f}, 0, .17f, 1250, 11500, 3.1f, .60f, 420, 3400, 1500, 7800, 250, .4f, 640, 1.0f, .03f, 3600, .030f, 7.9f, .010f, 2.8f,
     .92f},  // sport bike
    {2,  {0, .4375f}, 0,   .20f, 820,  5600, 8.8f,  .66f,  240,   1250, 900,  3100,
     74, 1.2f,        180, .40f, .16f, 2300, .006f, 11.2f, .045f, 2.6f, 1.45f},  // chopper: potato, potato
    {2, {0, .5f}, 0, .05f, 1300, 8200, 2.7f, .70f, 520, 2300, 1700, 4600, 310, .5f, 540, .50f, .30f, 3100, .040f, 5.3f, .020f, 2.6f, 1.00f},
    {0, {}, 0, 0, 0, 1, 1, 0, 100, 100, 100, 100, 100, 0, 100, 0, 0, 100, 0, 1, 0, 1, 0}};
struct Motor {
  enum { CAP = 1024 };
  float ph = 0, carry[2] = {}, p1[2] = {}, p2[2] = {}, ret[2] = {}, line[2][CAP] = {}, tilt[8] = {}, env = 0, kn = 0, s1 = 0, s2 = 0, dc = 0, walk = 0, wob = 0;
  int w = 0, k = 0;
  Svf box, air, tap, shell;
  Hiss nz{4711};
  void reset(uint32_t seed) {
    *this = Motor();
    nz = Hiss(seed * 2654435761u | 1);
    Rng r(seed);
    for (float &t : tilt) t = r.r(-1, 1);
    ph = r.f();
  }
  // Adds n samples to o. r0..r1: revs per minute across the block, load: 0..1, g0..g1: loudness.
  void run(const MotorSpec &m, float *o, int n, float r0, float r1, float load, float g0, float g1, float dop) {
    if (!m.cyl) return;
    const float SR = 44100, inv = 1.f / n;
    const float rev = clampf((r1 - m.idle) / (m.red - m.idle), 0, 1.15f), calm = sat(1 - rev * 4);
    walk = walk * .996f + nz() * .05f;
    wob += n / SR * (r1 / 120) * .5f;
    float shake = 1 + (walk * .5f + .35f * osc(wob)) * m.lope * (.25f + .75f * calm);
    const float hot = m.cam > 0 ? smooth(m.cam - 180, m.cam + 220, r1) * sat(load * 1.6f - .3f) : 0;  // on the big cam
    const float a = 1 - expf(-TAU * lerpM(m.shut, m.open, load) * (.75f + .5f * rev) * (1 + .45f * hot) / SR),
                sil = 1 - expf(-TAU * lerpM(m.silOff, m.silOn, load * (.55f + .45f * rev)) * (1 + .55f * hot) / SR), kd = 1 - .0009f * (m.knockF / 1000),
                push = (.30f + .70f * load) * 34;
    const int len_ = std::min(CAP - 2, std::max(8, (int)(m.pipe * .001f * SR))), len2 = std::min(CAP - 2, (int)(len_ * 1.13f));
    box.set(m.body, 1.6f);
    air.set(m.intake * (1 + .5f * rev), 1.5f);
    tap.set(m.knockF, 1.1f);
    shell.set(m.knockF * 2.3f, 1.4f);
    const float inG = m.intakeG * load * load * (.3f + .7f * rev) * 1.4f * (1 + m.camG * hot), bg = m.bodyG * .55f, wh = m.whine * (.25f + .75f * load) * sat(rev * 2.5f),
                rs = m.rasp * (1 + .22f * hot), irs = 1 / (.4f + .6f * rs), two = m.bank ? 1.f : 0.f, breath = (.05f + .13f * load) * (.4f + rev),
                kg = m.knock * (.65f + .35f * calm + .3f * load);
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, d = (r0 + (r1 - r0) * u) * shake * dop / 120 / SR;
      float x[2] = {carry[0], carry[1]};
      carry[0] = carry[1] = 0;
      ph += d;
      while (k < m.cyl ? ph >= m.at[k] : ph >= 1) {
        if (k >= m.cyl) {
          ph -= 1;
          k = 0;
          continue;
        }
        float late = d > 0 ? sat((ph - m.at[k]) / d) : 0, amp = push * (1 + m.uneven * tilt[k] + (.05f + .10f * calm) * nz());
        int b = m.bank >> k & 1;
        x[b] += amp * late;
        carry[b] += amp * (1 - late);
        env += amp * .03f;
        kn = std::min(4.f, kn + (.55f + .6f * fabsf(nz())));
        k++;
      }
      float y = 0, raw = 0;
      for (int b = 0; b <= (int)two; b++) {
        p1[b] += (x[b] - p1[b]) * a;
        p2[b] += (p1[b] - p2[b]) * a;
        float back = line[b][(w - (b ? len2 : len_)) & (CAP - 1)];
        ret[b] += (back - ret[b]) * .30f;
        float q = p2[b] - m.back * ret[b];
        line[b][w] = q;
        y += q;
        raw += p2[b];
      }
      w = (w + 1) & (CAP - 1);
      float noise = nz();
      env *= .9955f;
      y += noise * env * breath;
      dc += (y - dc) * .0045f;
      y -= dc;
      y = tanhf(y * rs) * irs;
      s1 += (y - s1) * sil;
      s2 += (s1 - s2) * sil;
      float z = s2 + box.bp(y) * bg + air.bp(raw - dc) * inG;
      if (kg > 0) {
        kn *= kd;
        float q = noise * kn;
        z += (tap.bp(q) + .5f * shell.bp(q)) * kg * .16f;
      }
      if (wh > 0) z += (osc(ph * m.teeth * 2) + .4f * osc(ph * m.teeth * 3.02f)) * wh;
      o[i] += z * (g0 + (g1 - g0) * u) * m.gain;
    }
  }
};

// ---- horns, one chord per kind of vehicle: up to four reeds, brightness, and how quickly it speaks ----
struct HornSpec {
  float f[4];
  float cut, attack, level;
};
static const HornSpec HORN[VK_N] = {{{404, 511, 0, 0}, 2300, 90, .9f},       {{349, 440, 0, 0}, 2100, 90, .85f},  {{494, 0, 0, 0}, 2600, 110, .7f},
                                    {{440, 554, 659, 0}, 2600, 110, .85f},   {{311, 392, 0, 0}, 2300, 90, 1},     {{330, 415, 0, 0}, 2000, 90, .95f},
                                    {{294, 370, 440, 0}, 1900, 60, .9f},     {{392, 494, 0, 0}, 2400, 100, .95f}, {{370, 466, 0, 0}, 2000, 90, .85f},
                                    {{147, 185, 220, 294}, 1500, 16, 1.25f}, {{233, 294, 0, 0}, 1500, 30, 1.1f},  {{440, 523, 0, 0}, 2600, 110, .8f},
                                    {{415, 523, 0, 0}, 2600, 110, .85f},     {{392, 494, 587, 0}, 2600, 100, .9f}, {{370, 466, 0, 0}, 2400, 100, .9f},
                                    {{370, 466, 0, 0}, 2400, 100, .9f},      {{523, 0, 0, 0}, 3000, 130, .6f},
                                    {{415, 0, 0, 0}, 2200, 100, .8f},        {{622, 0, 0, 0}, 3400, 140, .5f},    {{2480, 0, 0, 0}, 9000, 400, 0}};

// What the audio thread is told about one vehicle, every frame.
struct RideIn {
  uint32_t key = 0;
  int kind = 0;
  bool own = false, engine = false;
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, pedal = 0, spray = 0, soft = 0, deck = 0;
  bool horn = false, beep = false;
  float gain = 0, pan = 0, dop = 1, dull = 0;
};  // key: which vehicle, 0 = none. soft: wheels on grass or earth, deck: on the steel of the bridge. dull: 0 clear .. 1 behind walls
// One vehicle as heard. Everything is smoothed here, since news arrives once a picture and the ear hears every step.
struct Ride {
  RideIn in;
  uint32_t key = 0;
  Motor motor;
  Svf t1, t2, wd, sk, sn, hf, sc[3], tw, judder, sheet[3];
  Hiss nz{9};
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, gain = 0, pan = 0, dop = 1, dull = 0, run = 0, hornE = 0, hornT = 0, boost = 0, whis = 0,
        sq[3] = {}, wob = 0, hp[4] = {}, beepT = 0, beepP = 0, tick = 0, tock = 0, seam = 0, chain = 0, lp1 = 0, lp2 = 0, popT = 0, wasLoad = 0, grain = 0,
        soft = 0, deck = 0, spray = 0, last = 0, held = 0, per[2] = {1, 1}, amp[2] = {1, 1}, flutA = 0, flutB = 0, chat = 0, chatP = 0;
  int pops = 0;
  bool stopped = true;
  struct Cue {
    int sfx;
    float vol, pitch;
  };  // one-shots it wants played: shifts, backfires, air brakes
  // Renders n samples into o (mono, before distance) and returns whether anything sounded.
  template <class F>
  bool run_(float *o, int n, F &&cue) {
    const float SR = 44100, dt = n / SR;
    if (in.key != key) {
      gain *= expf(-90 * dt);
      if (gain < .002f) {
        key = in.key;
        float p = in.pan;
        RideIn q = in;
        Hiss z = nz;
        *this = Ride();
        in = q;
        key = q.key;
        nz = z;
        pan = p;
        dop = q.dop;
        dull = q.dull;
        rpm = q.rpm;
        load = q.load;
        speed = q.speed;
        soft = q.soft;
        deck = q.deck;
        spray = q.spray;
        run = q.engine;
        stopped = q.speed < 1;
        motor.reset(q.key);
      }
    }
    if (!key) return false;
    auto e = [&](float &v, float t, float r) {
      float a = v;
      v += (t - v) * (1 - expf(-r * dt));
      return a;
    };
    const RideIn t = in.key == key ? in : RideIn{key, in.kind};
    const int kind = std::max(0, std::min((int)VK_N - 1, t.kind));
    const MotorSpec &m = MOTOR[kind];
    const bool two = VEH[kind].cls != VC_CAR, heavy = kind == VK_TRUCK || kind == VK_BUS;
    e(gain, in.key == key ? t.gain : 0, 14);
    e(dop, t.dop, 12);
    float r0 = e(rpm, t.engine ? std::max(t.rpm, m.idle * .92f) : 0, t.own ? 26 : 12), run0 = e(run, t.engine ? 1.f : 0.f, 9),
          h0 = e(hornE, t.horn ? 1.f : 0.f, t.horn ? HORN[kind].attack : 60);
    e(load, t.engine ? t.load : 0, t.own ? 22 : 7);
    e(speed, t.speed, 12);
    e(slip, t.slip, t.slip > slip ? 26 : 13);
    e(scrape, t.scrape, t.scrape > scrape ? 40 : 12);
    e(pan, t.pan, 14);
    e(dull, t.dull, 9);
    e(soft, t.soft, 9);
    e(deck, t.deck, 6);
    e(spray, t.spray, 3);
    if (gain < .0008f && t.gain < .0008f) return false;
    memset(o, 0, sizeof(float) * n);
    if (m.cyl && run > .002f)
      motor.run(m, o, n, std::max(200.f, r0), std::max(200.f, rpm), load, run0 * .34f * (1 + 1.3f * (1 - sat(load * 1.3f))),
                run * .34f * (1 + 1.3f * (1 - sat(load * 1.3f))), dop);
    const float rev = m.cyl ? sat((rpm - m.idle) / (m.red - m.idle)) : 0;
    // lifting off at high revs: unburnt fuel goes bang in the pipe. Lorries sigh instead.
    if (t.engine && wasLoad > .72f && load < .5f && rev > .5f) {
      wasLoad = 0;
      if (quick(kind) || kind == VK_SPORTBIKE || kind == VK_CHOPPER) {
        pops = 1 + (int)(3 * fabsf(nz()));
        popT = .07f;
      } else if (heavy)
        cue(Cue{SX_AIRBRAKE, .10f, 1.7f});
    } else if (load > .8f)
      wasLoad = load;
    if (pops > 0 && (popT -= dt) < 0) {
      pops--;
      popT = .06f + .16f * fabsf(nz());
      cue(Cue{SX_BACKFIRE, (.18f + .22f * fabsf(nz())) * (t.own ? 1.f : .8f), .9f + .3f * fabsf(nz())});
    }
    if (speed > 5)
      stopped = false;
    else if (!stopped && speed < .5f) {
      stopped = true;
      if (heavy) cue(Cue{SX_AIRBRAKE, .34f, kind == VK_BUS ? .92f : 1.08f});
    }
    // turbo
    if (heavy) {
      e(boost, load * smooth(.1f, .7f, rev), load > boost ? 1.6f : 4);
      const float f = (1400 + 5200 * boost) * dop;
      tw.set(f, 7);
      if (boost > .02f)
        for (int i = 0; i < n; i++) {
          whis += f / SR;
          whis -= floorf(whis);
          o[i] += (osc(whis) * .020f + tw.bp(nz()) * .05f) * boost;
        }
    }
    // tyres on the road, water thrown up by them, air around the body
    const float sp = speed * dop, tr = powf(sat(speed / 38), 1.25f) * (heavy ? 1.5f : two ? .6f : 1), wn = powf(sat(speed / 50), 2) * (two ? 1.7f : 1);
    if (tr > .0005f) {
      t1.set((heavy ? 260 : 420) + sp * 9 - soft * 160, .9f);
      t2.set(1300 + sp * 34 - soft * 700, .7f);
      wd.set(500 + sp * 22, .5f);
      const float a = tr * (.46f + soft * .5f), b = tr * (.20f + .55f * spray + soft * .12f), c = wn * .20f, dk = deck * tr * .20f, dp = 38.f + speed * 7.1f;
      for (int i = 0; i < n; i++) {
        float x = nz(), y = nz();
        chain += dp / SR;
        chain -= floorf(chain);
        o[i] += t1.bp(x) * a + t2.bp(y) * b + wd.bp(x) * c + (osc(chain) + .6f * osc(chain * 2) + .3f * osc(chain * 5)) * dk * (.8f + .2f * y);
      }
    }
    // tyres sliding: the rubber of two of them sticks and lets go, no two times alike, and the body judders with it. In the wet they only hiss.
    if (slip > .004f) {
      const float dry = (1 - .8f * spray) * (1 - soft),
                  base = (heavy                ? 470
                          : two                ? 930
                          : kind == VK_COMPACT ? 860
                          : honda(kind)        ? 810
                                               : 730) *
                         (.92f + .16f * slip) * dop,
                  lv = slip * (.4f + .6f * sat(speed / 9 + .3f)), hiss = .17f + .22f * spray + .3f * soft;
      wob = wob * .97f + nz() * .12f;
      sk.set(base * 1.55f, 1.1f);
      sn.set(2100 + 900 * slip - 900 * soft, .6f);
      judder.set(150 + 6 * speed, 1.6f);
      const float f = base * (1 + .05f * wob) / SR;
      for (int i = 0; i < n; i++) {
        const float x = nz();
        flutA += (x - flutA) * .006f;
        flutB += (flutA - flutB) * .006f;
        float s = 0;
        for (int j = 0; j < 2; j++) {
          float &q = sq[j];
          q += f * per[j] * (j ? 1.09f : 1.f);
          if (q >= 1) {
            q -= floorf(q);
            per[j] = 1 + .075f * nz();
            amp[j] = .72f + .4f * fabsf(nz());
          }
          s += (q < .8f ? q * 2.5f - 1 : 1 - (q - .8f) * 10) * amp[j] * (j ? .65f : 1.f);
        }
        const float rough = std::max(.25f, std::min(1.5f, .85f + 22 * flutB));
        o[i] += ((sk.bp(s + .5f * x) * .41f + s * .04f + judder.bp(x) * .27f) * rough * dry + sn.bp(x * (.6f + .4f * s * dry)) * hiss * 1.3f) * lv;
      }
    }
    // metal along a wall or the road: grit, the chatter of the panel as it catches, and three notes of the sheet itself
    if (scrape > .004f) {
      sc[0].set(560, 3);
      sc[1].set(1480 + 500 * scrape, 4);
      sc[2].set(3350, 3);
      const float big = (heavy ? .72f : two ? 1.5f : 1.f) * (1 + .04f * scrape);
      sheet[0].set(318 * big, 14);
      sheet[1].set(887 * big, 22);
      sheet[2].set(2140 * big, 26);
      for (int i = 0; i < n; i++) {
        const float x = nz(), u = nz();
        chatP += (17 + 40 * scrape) * (1 + .5f * u) / SR;
        if (chatP >= 1) {
          chatP -= 1;
          chat = .5f + fabsf(nz());
        }
        chat *= .9988f;
        if (u > .985f) grain = nz() * 2.4f;
        grain *= .90f;
        const float y = (x * .40f + grain) * (.45f + .75f * chat);
        o[i] += (sc[0].bp(y) * .55f + sc[1].bp(y) * .65f + sc[2].bp(x * .5f + grain) * .4f + sheet[0].bp(y) * .8f + sheet[1].bp(y) * .7f + sheet[2].bp(y) * .5f) *
                scrape * .71f;
      }
    }
    // seams between the plates of the bridge go by under both axles
    if (deck > .5f && speed > 3) {
      seam += speed * dt;
      float wb = VEH[kind].axF - VEH[kind].axR;
      if (last < 15 && seam >= 15) cue(Cue{SX_JOINT, .10f + .012f * speed, .55f});
      if (seam >= 15 + wb) {
        cue(Cue{SX_JOINT, .09f + .011f * speed, .52f});
        seam -= 15;
      }
      last = seam;
    }
    if (hornE > .001f || h0 > .001f) {  // a cab always taps twice before it leans on it
      const HornSpec &q = HORN[kind];
      if (hornT == 0)
        for (float &p : hp) p = 0;
      hornT += dt;
      float tap = kind == VK_CAB ? smooth(.13f, .11f, hornT) + smooth(.20f, .22f, hornT) : 1;
      hf.set(q.cut * dop, .8f);
      int c = 0;
      for (float f : q.f) c += f > 0;
      for (int i = 0; i < n; i++) {
        float x = 0, u = (float)i / n, ev = (h0 + (hornE - h0) * u) * tap;
        for (int k = 0; k < c; k++) {
          hp[k] += q.f[k] * dop * (1 - .04f * (1 - ev)) / SR;
          hp[k] -= floorf(hp[k]);
          x += tanhf(2.7f * osc(hp[k]) + 1.1f * osc(hp[k] * 2 + .13f));
        }
        o[i] += (hf.lp(x) + .10f * x) * ev * q.level * .16f / sqrtf((float)c);
      }
    } else
      hornT = 0;
    if (t.beep && kind >= VK_VAN && kind <= VK_BUS) {
      beepT += dt;
      if (beepT > 1) beepT -= 1;
      float on = beepT < .5f ? .10f : 0;
      for (int i = 0; i < n; i++) {
        held += (on - held) * .004f;
        beepP += 1080 * dop / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    } else if (held > 1e-5f)
      for (int i = 0; i < n; i++) {
        held *= .995f;
        beepP += 1080 / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    if (kind == VK_BMX && speed > .4f) {
      float hz = t.pedal > .1f ? 5 + speed * 3.3f : speed * 17;
      tick += hz * dt;
      if (tick > 1) {
        tick -= floorf(tick);
        tock = 1;
      }
      float a = t.pedal > .1f ? .45f : .90f;
      hf.set(t.pedal > .1f ? 2400 : 4300, 3);
      sk.set(1500, 4);
      for (int i = 0; i < n; i++) {
        tock *= t.pedal > .1f ? .985f : .93f;
        float x = nz() * tock;
        o[i] += (hf.bp(x) + .5f * sk.bp(x)) * a;
      }
    }  // freewheel ticking, or the chain taking the strain
    return true;
  }
};

// ---- sirens ------------------------------------------------------------------
struct SirenIn {
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  bool near = false;
};  // near: the driver is close to somebody and switches from the slow wail to the yelp
struct Siren {
  SirenIn in;
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0, t = 0, ph = 0, mixN = 0, hold = 0, blip = 0, lp1 = 0;
  Svf a, b;
  bool yelp = false;
  Hiss nz{77};
  bool run(float *o, int n) {
    const float SR = 44100, dt = n / SR;
    auto e = [&](float &v, float g, float r) { v += (g - v) * (1 - expf(-r * dt)); };
    float g0 = gain;
    if (in.key != key) {
      e(gain, 0, 40);
      if (gain < .002f) {
        key = in.key;
        gain = 0;
        pan = in.pan;
        dop = in.dop;
        dull = in.dull;
        t = (key % 17) * .31f;
      }
    } else
      e(gain, in.key ? in.gain : 0, 6);
    if (!key || (gain < .0004f && in.gain < .0004f)) return false;
    e(pan, in.pan, 10);
    e(dop, in.dop, 12);
    e(dull, in.dull, 8);
    hold -= dt;
    if (in.near != yelp && hold < 0) {
      yelp = in.near;
      hold = 2.6f;
      t = 0;
    }
    blip -= dt;
    if (blip < -14 - (int)(key % 9)) blip = .34f;
    a.set(1250 * dop, .7f);
    b.set(2700 * dop, 1.1f);
    for (int i = 0; i < n; i++) {
      float u = (float)i / n;
      t += 1 / SR;
      float per = yelp ? .34f : 4.8f, x = t / per;
      x -= floorf(x);
      float s = yelp ? (x < .55f ? smooth(0, .55f, x) : 1 - smooth(.55f, 1, x)) : (x < .38f ? smooth(-.1f, .38f, x) : 1 - smooth(.38f, 1.05f, x)),
            f = (blip > 0 ? 390 : 620 + 860 * s) * dop;
      ph += f / SR;
      ph -= floorf(ph);
      float w = tanhf(3.2f * osc(ph) + (blip > 0 ? 2.f : .8f) * osc(ph * 2 + .1f));
      o[i] = (a.bp(w) * .9f + b.bp(w) * .35f + w * .12f) * (g0 + (gain - g0) * u);
    }
    return true;
  }
};
// ---- the studio --------------------------------------------------------------
// Instruments, effects and a mixing desk for the radio stations. It runs on the radio's own thread and is asked for one bar at a time: players put notes on six
// tracks, the desk treats and mixes them, and whatever still rings carries over into the next bar.
static float saw(float &p, float inc) {  // saw wave whose corner is rounded off, so high notes stay clean
  p += inc;
  if (p >= 1) p -= 1;
  float y = 2 * p - 1;
  if (p < inc) {
    float t = p / inc;
    y -= t + t - t * t - 1;
  } else if (p > 1 - inc) {
    float t = (p - 1) / inc;
    y -= t * t + t + t + 1;
  }
  return y;
}
static float hzOf(float midi) { return 440 * powf(2, (midi - 69) / 12); }
struct Verb {  // eight crossing delay lines
  float line[8][4096] = {}, lp[8] = {};
  int at = 0;
  float len = 1, keep = .8f, damp = .4f;
  void set(float size, float k, float d) {
    len = size;
    keep = k;
    damp = d;
  }
  void run(float in, float &l, float &r) {
    static const int D[8] = {1123, 1327, 1559, 1801, 2053, 2311, 2617, 2903};
    float y[8], s = 0;
    for (int i = 0; i < 8; i++) {
      y[i] = line[i][(at - (int)(D[i] * len)) & 4095];
      lp[i] += (y[i] - lp[i]) * (1 - damp);
      s += lp[i];
    }
    s *= .25f;
    for (int i = 0; i < 8; i++) line[i][at] = (lp[i] - s) * keep + in * (i & 1 ? .35f : -.35f) + 1e-18f;
    at = (at + 1) & 4095;
    l += (y[0] + y[2] - y[5] + y[7]) * .5f;
    r += (y[1] - y[3] + y[4] + y[6]) * .5f;
  }
};
struct Tap {
  std::vector<float> b;
  int at = 0;
  Tap() : b(65536, 0.f) {}
  float get(float d) const {
    float p = at - d;
    int i = (int)floorf(p);
    float f = p - i;
    return b[i & 65535] + (b[(i + 1) & 65535] - b[i & 65535]) * f;
  }
  void put(float x) {
    b[at & 65535] = x;
    at++;
    if (at >= 65536 * 16) at -= 65536 * 16;
  }
};
struct Amp {  // a hot valve amplifier and its loudspeaker
  Svf hp, c1, c2, pk, dip;
  float last = 0, dc = 0;
  bool on = false;
  float run(float x, float g) {
    if (!on) {
      on = true;
      hp.set(110, .7f);
      c1.set(3500, .7f);
      c2.set(4400, .8f);
      pk.set(2100, 1.1f);
      dip.set(430, .9f);
    }
    x = hp.hp(x) * g;
    float y = 0;
    for (int k = 0; k < 2; k++) {
      float q = k ? x : (x + last) * .5f;
      q = tanhf(q + .18f) - .178f;
      y += tanhf(q * 3.2f);
    }
    last = x;
    y *= .5f;
    dc += (y - dc) * .002f;
    y -= dc;
    y = c2.lp(c1.lp(y));
    return y + pk.bp(y) * .25f - dip.bp(y) * .35f;
  }
};
enum Drum {
  D_KICK,
  D_SNARE,
  D_GHOST,
  D_HAT,
  D_OPEN,
  D_RIDE,
  D_CRASH,
  D_TOM1,
  D_TOM2,
  D_TOM3,
  D_CLAP,
  D_RIM,
  D_SHAKER,
  D_TAMB,
  D_CONGA,
  D_TUMBA,
  D_SLAP,
  D_MUTE,
  D_BELL,
  D_BELL2,
  D_CLAVE,
  D_GUIRO,
  D_TIMB1,
  D_TIMB2,
  D_SHELL,
  D_TAP,
  D_SWISH,
  DRUMS
};
enum Track { TR_DRUM, TR_BASS, TR_KEYS, TR_GTR, TR_LEAD, TR_VOX, TRACKS };
enum Kitty { KIT_FUNK, KIT_CLUB, KIT_ROCK, KIT_LATIN, KIT_JAZZ, KIT_DEM };

struct Studio {
  static constexpr float SR = 44100;
  enum { CAP = 44100 * 9 };
  std::vector<float> L[TRACKS], R[TRACKS];
  Hiss nz{5};
  Rng r{1};
  Wave kit[DRUMS];
  Mouth mouth{3};
  float S = .1f, sw = 0;
  int kitNow = -1, hot = CAP;  // S: length of a sixteenth, sw: how late the off-beats come. hot: how much of the tracks may hold sound
  Verb verb;
  Tap echoL, echoR, cho;
  Amp ampL, ampR;
  Svf f1, f2, f3, f4, f5, f6;
  float duck = 1, lfo = 0, agc = 1, rms = .1f, lim = 1, ap[2][4] = {};
  Svf tilt[4];
  Studio() {
    for (auto &v : L) v.assign(CAP, 0.f);
    for (auto &v : R) v.assign(CAP, 0.f);
  }
  void wipe() {
    for (int k = 0; k < TRACKS; k++) {
      std::fill(L[k].begin(), L[k].end(), 0.f);
      std::fill(R[k].begin(), R[k].end(), 0.f);
    }
    verb = Verb();
    echoL = Tap();
    echoR = Tap();
    cho = Tap();
    ampL = Amp();
    ampR = Amp();
    duck = 1;
    agc = 1;
    rms = .1f;
    lim = 1;
  }
  void shift(int n) {
    for (int k = 0; k < TRACKS; k++)
      for (auto *v : {&L[k], &R[k]}) {
        memmove(v->data(), v->data() + n, (CAP - n) * sizeof(float));
        std::fill(v->end() - n, v->end(), 0.f);
      }
  }
  float T(float step) const {
    int s = (int)floorf(step);
    return (step + ((s & 1) ? sw : 0)) * S;
  }  // when a sixteenth falls, in seconds from the start of the bar
  struct Out {
    float *l, *r;
    int n;
    float a, b;
  };
  Out out(int tr, float t, float dur, float v, float pan) {
    int i = std::max(0, std::min(CAP - 1, (int)(t * SR))), n = std::max(0, std::min(CAP - i, (int)(dur * SR)));
    float p = (pan + 1) * PI / 4;
    return {&L[tr][i], &R[tr][i], n, v * cosf(p) * 1.4142f, v * sinf(p) * 1.4142f};
  }

  // ---- drums ----
  void metal(Wave &w, float f, float d, float hp, float mixN) {
    static const float q[] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
    Svf a, b;
    a.set(hp, .7f);
    b.set(hp * 1.1f, .7f);
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, m = 0;
      for (float k : q) m += osc(t * f * k) > 0 ? 1.f : -1.f;
      w[i] += b.hp(a.hp(m * .17f * (1 - mixN) + nz() * mixN)) * expf(-t * d) * std::min(1.f, t * 2500);
    }
  }
  void skin(Wave &w, float f, float bend, float d, float a, float bd = 40) {
    float ph = 0;
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR;
      ph += f * (1 + bend * expf(-t * bd)) / SR;
      w[i] += osc(ph) * expf(-t * d) * a * std::min(1.f, t * 1500);
    }
  }
  void fizz(Wave &w, float f, float q, float d, float a, float att = 3000, bool hp = false) {
    Svf s;
    s.set(f, q);
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, x = nz();
      w[i] += (hp ? s.hp(x) : s.bp(x)) * expf(-t * d) * a * std::min(1.f, t * att);
    }
  }
  void drums(int style) {
    if (kitNow == style) return;
    kitNow = style;
    nz = Hiss(900 + style);
    static const float LEN[DRUMS] = {.45f, .42f, .2f,  .10f, .45f, 1.3f, 2.4f, .5f,  .55f, .65f, .35f, .14f, .13f, .22f,
                                     .38f, .45f, .22f, .16f, .30f, .24f, .12f, .42f, .4f,  .4f,  .11f, .22f, .5f};
    const bool club = style == KIT_CLUB || style == KIT_DEM, rock = style == KIT_ROCK, jazz = style == KIT_JAZZ;
    for (int k = 0; k < DRUMS; k++) {
      Wave w((size_t)(LEN[k] * SR), 0.f);
      switch (k) {
        case D_KICK:
          skin(w, club ? 48 : jazz ? 66 : rock ? 58 : 55, club ? 3.4f : 1.8f, club ? 7.5f : jazz ? 13 : rock ? 11 : 13, 1, club ? 48 : 42);
          fizz(w, rock ? 3300 : club ? 2600 : 1900, .7f, 210, rock ? 1.1f : jazz ? .15f : .6f);
          if (!club) skin(w, 118, .4f, 26, .35f);
          for (float &x : w) x = tanhf(x * (jazz ? 1.2f : 2));
          break;
        case D_SNARE:
        case D_GHOST: {
          bool g = k == D_GHOST;
          skin(w, rock ? 188 : club ? 210 : 197, .6f, g ? 40 : 24, .7f, 90);
          skin(w, 331, .3f, 36, .35f);
          fizz(w, rock ? 2300 : 2700, .5f, g ? 38 : rock ? 15 : 19, 1.0f);
          fizz(w, 5200, .6f, g ? 50 : 24, .7f, 3000, true);
          fizz(w, 950, .7f, 30, .35f);
          for (float &x : w) x = tanhf(x * (g ? 1 : 1.7f));
        } break;
        case D_HAT:
          metal(w, 540, rock ? 48 : 70, 7600, .55f);
          break;
        case D_OPEN:
          metal(w, 540, rock ? 7 : 11, 7000, .55f);
          break;
        case D_RIDE:
          metal(w, 410, 3.4f, 5200, .22f);
          skin(w, 3150, 0, 9, .16f);
          skin(w, 4720, 0, 12, .10f);
          fizz(w, 6900, 1, 90, .5f);
          break;
        case D_CRASH:
          metal(w, 460, 2.0f, 4300, .72f);
          break;
        case D_TOM1:
          skin(w, 176, .5f, 9, 1, 26);
          fizz(w, 1600, .7f, 90, .4f);
          break;
        case D_TOM2:
          skin(w, 128, .5f, 8, 1, 24);
          fizz(w, 1400, .7f, 90, .4f);
          break;
        case D_TOM3:
          skin(w, 88, .5f, 7, 1, 22);
          fizz(w, 1100, .7f, 80, .4f);
          break;
        case D_CLAP: {
          Svf s, h;
          s.set(1350, 1.1f);
          h.set(2700, .8f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = expf(-t * 17) * .35f;
            for (float d : {0.f, .011f, .023f})
              if (t >= d) e += expf(-(t - d) * 190) * .8f;
            float x = nz();
            w[i] = (s.bp(x) * 1.6f + h.bp(x) * .7f) * e;
          }
        } break;
        case D_RIM:
          skin(w, 1690, 0, 90, .7f);
          skin(w, 540, .1f, 60, .5f);
          fizz(w, 3300, .8f, 300, .6f);
          break;
        case D_SHAKER:
          fizz(w, 6500, 1.1f, 34, 1, 55);
          break;
        case D_TAMB:
          metal(w, 890, 24, 7800, .4f);
          fizz(w, 9000, 1, 30, .4f, 200);
          break;
        case D_CONGA:
          skin(w, 221, .10f, 12, 1);
          skin(w, 548, 0, 30, .22f);
          fizz(w, 1300, .8f, 130, .3f);
          break;
        case D_TUMBA:
          skin(w, 158, .10f, 10, 1);
          skin(w, 402, 0, 26, .22f);
          fizz(w, 1000, .8f, 120, .25f);
          break;
        case D_SLAP:
          skin(w, 262, .15f, 34, .6f);
          fizz(w, 2300, .8f, 80, 1.2f);
          skin(w, 910, 0, 60, .4f);
          break;
        case D_MUTE:
          skin(w, 205, .12f, 60, .8f);
          fizz(w, 900, .8f, 140, .5f);
          break;
        case D_BELL:
        case D_BELL2: {
          float f = k == D_BELL ? 545 : 738;
          Svf s;
          s.set(f * 3, .7f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = expf(-t * 15) * .6f + expf(-t * 70);
            w[i] = (tanhf(3 * osc(t * f)) + tanhf(3 * osc(t * f * 1.483f))) * .3f * e;
            w[i] += s.bp(w[i]);
          }
        } break;
        case D_CLAVE:
          skin(w, 2480, 0, 44, 1);
          skin(w, 5010, 0, 80, .15f);
          break;
        case D_GUIRO: {
          Svf s;
          s.set(3700, 1.4f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, u = t / .36f, rate = 46 + 60 * u, g = t * rate;
            g -= floorf(g);
            w[i] = s.bp(nz()) * expf(-g * 5) * sinf(PI * std::min(1.f, u)) * (.5f + u);
          }
        } break;
        case D_TIMB1:
          skin(w, 392, .08f, 13, .8f);
          skin(w, 951, 0, 18, .5f);
          fizz(w, 3200, .8f, 60, .5f);
          break;
        case D_TIMB2:
          skin(w, 294, .08f, 12, .8f);
          skin(w, 716, 0, 17, .5f);
          fizz(w, 2600, .8f, 60, .5f);
          break;
        case D_SHELL:
          skin(w, 1230, 0, 75, .5f);
          skin(w, 2270, 0, 95, .4f);
          fizz(w, 4200, 1, 200, .5f);
          break;
        case D_TAP:
          fizz(w, 2600, .5f, 40, .8f, 700);
          skin(w, 205, .1f, 45, .25f);
          break;
        case D_SWISH: {
          Svf s;
          for (size_t i = 0; i < w.size(); i++) {
            float u = i / (float)w.size();
            if (i % 32 == 0) s.set(2300 + 1900 * sinf(PI * u), .6f);
            w[i] = s.bp(nz()) * powf(sinf(PI * u), 1.4f);
          }
        } break;
      }
      float m = 1e-6f;
      for (float x : w) m = std::max(m, fabsf(x));
      for (float &x : w) x /= m;
      size_t f = std::min<size_t>(w.size() / 4, 700);
      for (size_t i = 0; i < f; i++) w[w.size() - 1 - i] *= (float)i / f;
      kit[k] = std::move(w);
    }
  }
  void hit(int d, float t, float v, float pan = 0, float pitch = 1, float cut = 9) {
    const Wave &w = kit[d];
    Out o = out(TR_DRUM, t, std::min(cut, w.size() / SR / pitch), v, pan);
    float p = 0;
    for (int i = 0; i < o.n; i++, p += pitch) {
      int k = (int)p;
      if (k + 1 >= (int)w.size()) break;
      float x = w[k] + (w[k + 1] - w[k]) * (p - k), e = std::min(1.f, (o.n - i) / 120.f);
      o.l[i] += x * o.a * e;
      o.r[i] += x * o.b * e;
    }
  }
  // A line of sixteenths: x hit, X accent, g ghost, o the open version, any other character rests.
  void line(const char *s, int d, float v, float pan = 0, int open = -1, int from = 0, float human = .004f) {
    for (int i = 0; s[i]; i++)
      if (strchr("xXgo", s[i]))
        hit(s[i] == 'o' && open >= 0 ? open : d, T((float)(i + from)) + .004f + r.r(-human, human),
            v *
                (s[i] == 'X'   ? 1.25f
                 : s[i] == 'g' ? .28f
                               : 1) *
                r.r(.88f, 1.06f),
            pan, r.r(.985f, 1.015f));
  }

  // ---- strings ----
  // A plucked string: a burst of noise runs round a delay line and loses its edge on every lap. T60: seconds to fade, bright 0..1, pos: where it is picked.
  template <class F>
  void string_(float t, float dur, float m, float v, float T60, float bright, float pos, F &&sink) {
    float f = hzOf(m), damp_ = .5f * (1 - .85f * bright), P = SR / f - damp_, g = powf(10, -3 * P / SR / T60);
    int N = (int)P;
    float fr = P - N;
    float buf[2048] = {};
    if (N < 4 || N > 2000) return;
    float lp = 0, k = .15f + .8f * bright * (.5f + .5f * v), pr = 0;
    std::vector<float> e(N + 1);
    for (float &x : e) {
      lp += (nz() - lp) * k;
      x = lp;
    }
    int d = std::max(1, (int)(N * pos));
    for (int i = 0; i <= N; i++) buf[i] = (e[i] - (i >= d ? e[i - d] : 0) * .8f) * v / sqrtf(k);
    int w = N + 1, n = (int)(dur * SR), rel = 900;
    int i0 = std::max(0, (int)(t * SR));
    for (int i = 0; i < n + rel && i0 + i < CAP; i++) {
      float a = buf[(w - N) & 2047], b = buf[(w - N - 1) & 2047], x = a + (b - a) * fr, y = (x * (1 - damp_) + pr * damp_) * (i < n ? g : g * .985f);
      pr = x;
      buf[w & 2047] = y;
      w++;
      sink(i0 + i, y * (i < n ? 1 : (float)(n + rel - i) / rel) * std::min(1.f, i / 24.f));
    }
  }
  void guitar(float t, float dur, float m, float v, float pan, float bright = .75f, float T60 = 1.6f) {
    float p = (pan + 1) * PI / 4, a = cosf(p) * 1.41f, b = sinf(p) * 1.41f;
    string_(t, dur, m, v, T60, bright, .17f, [&](int i, float x) {
      L[TR_GTR][i] += x * a;
      R[TR_GTR][i] += x * b;
    });
  }
  void strum(float t, float dur, std::initializer_list<float> ms, float v, float pan, float bright, float T60, bool up = false, float gap = .006f) {
    int n = (int)ms.size(), k = 0;
    for (float m : ms) {
      guitar(t + (up ? n - 1 - k : k) * gap, dur, m, v * r.r(.85f, 1.05f), pan, bright, T60);
      k++;
    }
  }
  // Fifths into both amplifiers, played twice for width. mute: the heel of the hand on the strings.
  void power(float t, float dur, float root, float v, bool mute = false, bool third = false) {
    for (int side = 0; side < 2; side++) {
      float tt = t + (side ? r.r(.002f, .010f) : 0), det = side ? .05f : -.04f;
      std::vector<float> &b = side ? R[TR_GTR] : L[TR_GTR];
      for (float iv : {0.f, 7.f, 12.f, 16.f}) {
        if (iv == 16 && !third) continue;
        string_(tt + iv * .0003f, dur, root + iv + det, v * (iv == 0 ? 1 : .8f), mute ? .22f : 4.5f, mute ? .35f : .85f, .13f,
                [&](int i, float x) { b[i] += x; });
      }
    }
  }

  // ---- basses ----
  enum BassKind { B_FINGER, B_PICK, B_DISCO, B_UPRIGHT, B_SYNTH };
  void bass(int kind, float t, float dur, float m, float v) {
    if (kind == B_UPRIGHT || kind == B_FINGER || kind == B_PICK) {
      const float T60 = kind == B_UPRIGHT ? 1.5f : 3.2f, br = kind == B_PICK ? .8f : kind == B_FINGER ? .42f : .22f;
      Svf s;
      s.set(kind == B_PICK ? 2600 : kind == B_FINGER ? 1100 : 760, .8f);
      string_(t, dur, m, v * 1.5f, T60, br, kind == B_UPRIGHT ? .32f : .2f, [&](int i, float x) {
        x = s.lp(x);
        L[TR_BASS][i] += x;
        R[TR_BASS][i] += x;
      });
    }
    Out o = out(TR_BASS, t, dur + .03f, v, 0);
    float ph = 0, p2 = r.f(), f = hzOf(m) / SR;
    Svf s;
    for (int i = 0; i < o.n; i++) {
      float q = i / SR, rel = smooth(dur + .03f, dur, q) * std::min(1.f, q * 350), x = 0;
      ph += f * (kind == B_UPRIGHT ? 1 - .02f * expf(-q * 30) : 1);
      if (ph > 1e4f) ph -= 1e4f;
      if (kind == B_DISCO || kind == B_SYNTH) {
        if (i % 16 == 0) s.set(kind == B_DISCO ? 260 + 1900 * v * expf(-q * 13) : 150 + 1100 * expf(-q * 6), kind == B_DISCO ? 1.1f : 1.4f);
        float w = saw(p2, f);
        x = tanhf(s.lp(w + .4f * osc(ph)) * 1.4f) * .62f + osc(ph) * .34f;
        if (kind == B_DISCO && q < .012f) x += nz() * .10f * (1 - q / .012f);
      } else
        x = (osc(ph) * .60f + .22f * osc(ph * 2) * expf(-q * 4)) * expf(-q * (kind == B_UPRIGHT ? 2.2f : 1.0f)) * (kind == B_UPRIGHT ? 1.05f : .8f);
      o.l[i] += x * rel * o.a;
      o.r[i] += x * rel * o.b;
    }
  }

  // ---- keys ----
  void partial(const Out &o, float f, float decay, float a, float rel, float dur) {
    if (f > 17000) return;
    const float w = TAU * f / SR, q = expf(-decay / SR), c = 2 * q * cosf(w), q2 = q * q;
    float y1 = 0, y2 = -sinf(w) * a / q, end = dur * SR;
    for (int i = 0; i < o.n; i++) {
      float y = c * y1 - q2 * y2;
      y2 = y1;
      y1 = y;
      float e = i < end ? 1 : std::max(0.f, 1 - (i - end) / (rel * SR));
      o.l[i] += y * e * o.a;
      o.r[i] += y * e * o.b;
    }
  }
  void piano(float t, float dur, float m, float v, float pan = 0) {
    Out o = out(TR_KEYS, t, dur + .09f, v, pan);
    float f = hzOf(m), B = .00035f * powf(2, (m - 60) / 14), d0 = .7f + powf(2, (m - 60) / 16) * .55f;
    for (int k = 1; k <= 9; k++) {
      float a = powf(k, -1.15f) * expf(-(k - 1) * .20f * (1.35f - v)) * (k == 7 ? .4f : 1);
      partial(o, f * k * sqrtf(1 + B * k * k), d0 * (1 + .35f * k), a * .36f, .09f, dur);
    }
    Svf s;
    s.set(1900, .8f);
    for (int i = 0; i < std::min(o.n, 1400); i++) {
      float x = s.bp(nz()) * expf(-i * .0045f) * .16f * v;
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }
  void rhodes(float t, float dur, float m, float v, float pan = 0, int tr = TR_KEYS) {
    Out o = out(tr, t, dur + .12f, v, pan);
    float f = hzOf(m) / SR, a = r.f(), c = 0, e = 1, et = 1;
    const float de = expf(-(1.1f + (m - 48) * .02f) / SR), dt = expf(-14 / SR);
    for (int i = 0; i < o.n; i++) {
      a += f;
      c += f * 14;
      if (a > 1e4f) a -= 1e4f;
      if (c > 1e4f) c -= 1e4f;
      e *= de;
      et *= dt;
      float q = i / SR, x = osc(a + (.10f + .22f * v) * e * osc(a) + .06f * v * et * osc(c)) * e * std::min(1.f, q * 300) * smooth(dur + .12f, dur, q) * .5f;
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }
  void vibes(float t, float dur, float m, float v, float pan = 0) {
    Out o = out(TR_LEAD, t, dur + .4f, v, pan);
    float f = hzOf(m);
    partial(o, f, 1.7f, .55f, .4f, dur);
    partial(o, f * 4, 5, .16f * v, .4f, dur);
    partial(o, f * 10.1f, 24, .07f * v, .2f, dur);
  }
  void organ(float t, float dur, float m, float v, float pan = 0) {
    Out o = out(TR_KEYS, t, dur + .012f, v, pan);
    float f = hzOf(m) / SR, p = r.f();
    for (int i = 0; i < o.n; i++) {
      float q = i / SR;
      p += f * (1 + .0035f * osc(q * 6.6f));
      if (p > 1e4f) p -= 1e4f;
      float x = (osc(p) + .8f * osc(p * 1.5f) + .6f * osc(p * 2) + .35f * osc(p * 3) + .3f * osc(p * 4) + .14f * osc(p * 8)) * .20f * std::min(1.f, q * 500) *
                smooth(dur + .012f, dur, q);
      if (q < .006f) x += nz() * .12f * (1 - q / .006f);
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }

  // ---- bowed, blown and sung ----
  struct Syn {
    float a = .01f, rel = .1f, cut0 = 400, cut1 = 3000, fall = 4, q = .8f, det = .006f, vib = 0, scoop = 0, drop = 0;
    int n = 3;
  };  // attack, release, filter at the start and at its height, how fast it closes again, detune, vibrato, slide in from below and off at the end
  void synth(int tr, float t, float dur, float m, float v, float pan, const Syn &s) {
    Out o = out(tr, t, dur + s.rel, v, pan);
    float f = hzOf(m) / SR, p[5];
    for (float &x : p) x = r.f();
    Svf F, G;
    const float g = .5f / sqrtf((float)s.n), wide = s.n > 1 ? .5f : 0;
    float bend = 1;
    for (int i = 0; i < o.n; i++) {
      float q = i / SR;
      if (i % 32 == 0) {
        float e = smooth(0, s.a, q), k = expf(-std::max(0.f, q - s.a) * s.fall);
        F.set(s.cut0 + (s.cut1 - s.cut0) * e * (.35f + .65f * k), s.q);
        G.set(s.cut0 + (s.cut1 - s.cut0) * e * (.35f + .65f * k), s.q);
        bend = 1 - s.scoop * expf(-q * 26) - s.drop * smooth(dur * .7f, dur + s.rel, q) + (s.vib > 0 ? s.vib * smooth(.15f, .5f, q) * osc(q * 5.5f) : 0);
      }
      float x = 0, y = 0;
      for (int k = 0; k < s.n; k++) {
        float w = saw(p[k], f * bend * (1 + s.det * (k - (s.n - 1) * .5f)));
        (k & 1 ? y : x) += w;
      }
      float e = smooth(0, s.a, q) * smooth(dur + s.rel, dur, q) * g, l = F.lp(x + y * (1 - wide)), h = G.lp(y + x * (1 - wide));
      o.l[i] += l * e * o.a;
      o.r[i] += h * e * o.b;
    }
  }
  void brass(float t, float dur, std::initializer_list<float> ms, float v, float drop = 0) {
    int k = 0;
    for (float m : ms) {
      synth(TR_LEAD, t + r.r(0, .010f), dur, m, v, -.35f + .35f * k,
            {.028f, .07f, 420, 1700 + 2600 * v, 3.2f, .9f, .005f, dur > .5f ? .005f : 0, .035f, drop, 2});
      k++;
    }
  }
  void strings(float t, float dur, std::initializer_list<float> ms, float v, float a = .18f) {
    int k = 0;
    for (float m : ms) {
      synth(TR_KEYS, t, dur, m, v, -.5f + k * .33f, {a, .28f, 700, 3400, .2f, .7f, .009f, .003f, 0, 0, 3});
      k++;
    }
  }
  // A single horn: buzz through a narrow bell with breath in it. kind 0: muted trumpet, 1: tenor saxophone, 2: open trumpet, 3: flute.
  void wind(int kind, float t, float dur, float m, float v, float pan = 0, float slide = 0) {
    static const float F1[] = {1650, 560, 1350, 900}, F2[] = {2700, 1450, 2600, 2700}, Q1[] = {3.2f, 1.6f, 1.2f, .8f}, BR[] = {.10f, .22f, .06f, .30f};
    Out o = out(TR_LEAD, t, dur + .07f, v, pan);
    float f = hzOf(m) / SR, p = r.f(), p2 = 0, vr = r.r(4.8f, 5.6f), nl = 0;
    Svf a, b, c, n;
    a.set(F1[kind] * powf(2, (m - 66) / 40), Q1[kind]);
    b.set(F2[kind], 2);
    n.set(kind == 3 ? 3200 : 2300, .8f);
    for (int i = 0; i < o.n; i++) {
      float q = i / SR, e = smooth(0, kind == 1 ? .045f : .03f, q) * smooth(dur + .07f, dur - .01f, q) * (.82f + .18f * smooth(.08f, .4f, q));
      if (i % 32 == 0) c.set(1100 + (kind == 0 ? 3400 : 2700) * e * v, .8f);
      float g = f * (1 + (.0065f * smooth(.22f, .55f, q)) * osc(q * vr) - .045f * expf(-q * 34) + slide * expf(-q * 14));
      nl = nl * .9f + nz() * .1f;
      float x;
      if (kind == 3) {
        p += g;
        if (p > 1e4f) p -= 1e4f;
        x = osc(p) * .8f + .16f * osc(p * 2) + .06f * osc(p * 3);
      } else {
        float w = saw(p, g);
        p2 += g;
        if (p2 > 1e4f) p2 -= 1e4f;
        w = tanhf(1.6f * w + (kind == 1 ? .5f * osc(p2 * .5f) * v * .3f : 0));
        x = c.lp(a.bp(w) * 1.5f + b.bp(w) * .5f + w * (kind == 0 ? .10f : .42f));
      }
      x += n.bp(nz()) * BR[kind] * (.35f + .9f * expf(-q * 16));
      o.l[i] += x * e * o.a * .55f;
      o.r[i] += x * e * o.b * .55f;
    }
  }
  // A sung vowel gliding into another, or a consonant opening into it. size: 1 a man, 1.17 a woman.
  void vox(float t, float dur, float m, float v, const char *vow, float size, float pan = 0, float breath = .05f, int tr = TR_VOX) {
    const Mouth::Ph *a = Mouth::find(vow[0]), *b = Mouth::find(vow[1] ? vow[1] : vow[0]);
    if (!a || !b) return;
    Out o = out(tr, t, dur + .06f, v, pan);
    if (a->f1 <= 0) a = b;
    const bool glide = a->v < 1;
    const float puff = a->v == 0 || vow[0] == 'h' ? 1.f : 0;
    Svf F[4];
    float f = hzOf(m) * (1 + r.r(-.004f, .004f)), ph = r.f(), prev = 0, vr = r.r(4.9f, 6), vp = r.f(), jit = 0;
    for (int i = 0; i < o.n; i++) {
      float q = i / SR, u = glide ? smooth(.015f, .10f, q) : smooth(.15f, .75f, q / dur);
      if (i % 64 == 0) {
        F[0].set(lerpM(a->f1, b->f1, u) * size, 6);
        F[1].set(lerpM(a->f2, b->f2, u) * size, 9);
        F[2].set(lerpM(a->f3, b->f3, u) * size, 10);
        F[3].set(3500 * size, 8);
        jit = .95f * jit + .004f * nz();
      }
      ph += f * (1 + .010f * smooth(.12f, .45f, q) * osc(vp + q * vr) - .06f * expf(-q * 24) + jit * .4f) / SR;
      ph -= floorf(ph);
      float g = ph < .42f   ? .5f - .5f * cosf(PI * ph / .42f)
                : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f)
                            : 0,
            s = (g - prev) * SR / f * .16f + nz() * (breath * (.4f + .6f * g) + puff * .8f * expf(-q * 70));
      prev = g;
      float x = (glide ? lerpM(std::max(.25f, a->v), 1, u) : 1) * (F[0].bp(s) + .62f * F[1].bp(s) + .34f * F[2].bp(s) + .2f * F[3].bp(s)) * smooth(0, .03f, q) *
                smooth(dur + .06f, dur - .02f, q);
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }
  void gang(float t, float dur, float m, float v, const char *vow, int n = 5) {
    for (int i = 0; i < n; i++)
      vox(t + r.r(0, .022f), dur * r.r(.9f, 1.05f),
          m +
              (i == 3   ? 12
               : i == 4 ? -12
                        : 0) +
              r.r(-.18f, .18f),
          v * r.r(.7f, 1) / sqrtf((float)n), vow, r.r(.92f, 1.08f) * (i == 3 ? 1.15f : 1), -.7f + 1.4f * i / std::max(1, n - 1), .10f);
  }
  void say(float t, const char *s, const Mouth::Voice &q, float v, const float *tune = nullptr) {
    Wave w((size_t)(8.6f * SR), 0.f);
    float e = mouth.say(w, 0, s, q, v, tune);
    size_t i0 = (size_t)(std::max(0.f, t) * SR), n = std::min((size_t)((e + .1f) * SR), w.size());
    for (size_t i = 0; i < n && i0 + i < CAP; i++) {
      L[TR_VOX][i0 + i] += w[i];
      R[TR_VOX][i0 + i] += w[i];
    }
  }
  // Noise and a buzz swept back and forth under the hand of a DJ.
  void scratch(float t, float dur, float v, int strokes, float base = 240) {
    Out o = out(TR_LEAD, t, dur, v, .15f);
    float ph = 0;
    Svf s, h;
    for (int i = 0; i < o.n; i++) {
      float u = (float)i / o.n * strokes, k = u - floorf(u), w = sinf(PI * k), dir = (int)u & 1 ? .8f : 1.15f, f = base + 1500 * w * dir;
      ph += f / SR;
      ph -= floorf(ph);
      if (i % 32 == 0) {
        s.set(600 + 3000 * w * dir, 2.2f);
        h.set(3800 * dir, 1);
      }
      float x = nz(), e = smooth(0, .08f, k) * smooth(1, .86f, k);
      x = s.bp(x * .8f + (ph - .5f) * 1.3f) + .3f * h.bp(x) * w;
      o.l[i] += x * e * o.a;
      o.r[i] += x * e * o.b;
    }
  }
  void riser(float t, float dur, float v, bool down = false) {
    Out o = out(TR_LEAD, t, dur, v, 0);
    Svf s, q;
    for (int i = 0; i < o.n; i++) {
      float u = (float)i / o.n;
      if (down) u = 1 - u;
      if (i % 32 == 0) {
        s.set(500 + 7500 * u * u, 1.5f);
        q.set(560 + 7900 * u * u, 1.5f);
      }
      float e = u * u * smooth(1, .985f, down ? 0 : u) * std::min(1.f, i / 200.f);
      o.l[i] += s.bp(nz()) * e * o.a;
      o.r[i] += q.bp(nz()) * e * o.b;
    }
  }
};
// ---- the stations ------------------------------------------------------------
// Every station plays its own band live: a full arrangement of about two minutes, then the announcer, then the next version in another key with other riffs.
// All tunes are original.
enum Station { ST_OFF, ST_CRATE, ST_MIRROR, ST_GUTTER, ST_CANDELA, ST_BLUE, ST_CHATTER, ST_TAPE, ST_N };
static const char *ST_NAME[ST_N] = {"RADIO OFF",       "CRATE 93.7",     "MIRRORBALL 99.1", "GUTTER RADIO 101",
                                    "LA CANDELA 97.3", "BLUE HOUR 88.5", "CHATTER 770 AM",  "SKATE TAPE"};
static const char *ST_STYLE[ST_N] = {"",        "OLD-SCHOOL HIP-HOP", "FUNK AND DISCO HOUSE", "PUNK AND SKA", "SALSA AND REGGAETON", "LATE-NIGHT JAZZ", "TALK",
                                     "BOOM BAP"};

struct Band : Studio {
  struct Form {
    float bpm;
    int bars, brk;
  };  // tempo, length of the tune and of the break after it
  static Form form(int st, int v) {
    switch (st) {
      case ST_CRATE:
        return {v & 1 ? 91.f : 96.f, 48, 4};
      case ST_MIRROR:
        return {v & 1 ? 121.f : 124.f, 64, 4};
      case ST_GUTTER:
        return {v & 1 ? 176.f : 184.f, 96, 6};
      case ST_CANDELA:
        return v & 1 ? Form{94, 44, 4} : Form{190, 88, 6};
      case ST_BLUE:
        return {v & 1 ? 84.f : 76.f, 32, 3};
      default:
        return {75, 30, 2};
    }
  }
  static float barLen(int st, int v) { return 240 / form(st, v).bpm; }
  struct Nt {
    float s, len;
    float n;
  };  // step, length in steps, pitch
  typedef std::vector<Nt> Riff;
  int K = 0;
  float kickT[8] = {};
  int kicks = 0;
  void kick(float t, float v) {
    hit(D_KICK, t, v);
    if (kicks < 8) kickT[kicks++] = t;
  }
  // A tune written over one harmony may meet another: a note a semitone above something in the chord moves to the nearest chord note that is not. strict: nor a
  // semitone below.
  static float safe(float n, const float *h, int c, bool strict = false) {
    auto rub = [&](float x) {
      for (int i = 0; i < c; i++) {
        int k = ((int)(x - h[i]) % 12 + 12) % 12;
        if (k == 1 || (strict && k == 11)) return true;
      }
      return false;
    };
    if (!rub(n)) return n;
    for (int d : {-1, 1, -2, 2, -3, 3, -4, 4})
      for (int i = 0; i < c; i++)
        if (((int)(n + d - h[i]) % 12 + 12) % 12 == 0 && !rub(n + d)) return n + d;
    return n;
  }
  static bool in(int b, int a, int e) { return b >= a && b < e; }
  void fill(int d1, int d2, int d3, int from, float v) {
    static const int o[] = {0, 0, 1, 1, 2, 2};
    int n = 16 - from;
    const int d[] = {d1, d2, d3};
    for (int i = 0; i < n; i++)
      if (i % 3 != 2 || n < 6) hit(d[o[std::min(5, i * 6 / n)]], T((float)(from + i)), v * (.75f + .25f * i / n), -.4f + .8f * i / n);
  }

  // ---- CRATE: breaks, a lazy bass, horns, a DJ and somebody who rhymes ----
  void crate(int v, int b) {
    const bool alt = v & 1;
    K = (int[]){38, 36, 40, 33}[v % 4];
    sw = .20f;
    const int c = b % 2, q = b % 4;
    const bool verse = in(b, 4, 16) || in(b, 24, 36), hook = in(b, 16, 24) || in(b, 40, 48), brk = in(b, 36, 40), last = b == 47;
    lift = hook ? 1.06f : brk || b < 4 ? .85f : .96f;
    // drums
    static const char *KP[2][2] = {{"x..x...x..x...x.", "x..x..x...x..x.."}, {"x..x...x..x.....", "x..x..x.x.....x."}},
                      *SP[2] = {"....x..g.g..x..g", "....x.gg.g..x.gx"}, *HP[2] = {"x.x.x.x.x.x.x.o.", "xxx.x.xxx.x.xxo."};
    const char *k = KP[alt][c];
    const bool stop = b == 15 || b == 35;
    if (stop) k = "x..x..x.........";
    {
      for (int i = 0; i < 16; i++)
        if (k[i] == 'x') kick(T((float)i) + .002f, i ? .84f : 1);
      line(stop ? "....x...x.x.xxxx" : SP[q == 3], D_SNARE, .80f, 0, -1);
      line(HP[b / 8 & 1], D_HAT, .40f, .18f, D_OPEN);
    }
    if (b == 0 || b == 4 || b == 16 || b == 24 || b == 40) hit(D_CRASH, 0, .45f, -.2f);
    if (hook) line("....x.......x...", D_CLAP, .42f, .1f);
    if (hook || brk) line("..x...x...x...x.", D_TAMB, .22f, -.4f);
    if (brk) {
      line("x..x..x...x.x...", D_CONGA, .5f, -.4f);
      line("..x..x..xx...x.x", D_SLAP, .34f, -.35f);
      line("......xx......x.", D_TUMBA, .5f, -.45f);
    }
    // bass
    static const Riff BA[2][2] = {{{{0, 2, 0}, {3, 1, 0}, {6, 1, 3}, {7, 2, 5}, {10, 1, 7}, {11, 2, 10}, {14, 1, 12}},
                                   {{0, 2, -7}, {3, 1, -7}, {6, 2, -3}, {8, 1, 0}, {10, 2, 3}, {13, 1, 2}, {14, 2, -1}}},
                                  {{{0, 3, 0}, {3, 1, 0}, {7, 2, 3}, {10, 3, 0}, {14, 2, -2}}, {{0, 3, -4}, {6, 2, -4}, {8, 3, -5}, {12, 1, -5}, {14, 2, -1}}}};
    if (b >= 2 && !stop)
      for (auto &n : BA[alt][c]) bass(B_FINGER, T(n.s), n.len * S * .9f, K + n.n, .8f);
    if (stop) bass(B_FINGER, 0, S * 5, K - 5, .9f);
    // electric piano: the ninth chord and its answer
    static const float CH[2][2][4] = {{{15, 19, 22, 26}, {15, 19, 21, 26}}, {{15, 19, 22, 26}, {15, 19, 22, 24}}};
    const float *h = CH[alt][c];
    auto comp = [&](float s, float len_, float g) {
      for (int i = 0; i < 4; i++) rhodes(T(s) + i * .005f, len_ * S, K + h[i], g, -.25f + i * .15f);
    };
    if (b >= 2 && !stop) {
      comp(0, 5, .36f);
      comp(6, 2, .26f);
      if (c && alt)
        for (int i = 0; i < 4; i++) rhodes(T(8), 5 * S, K + (int[]){11, 17, 19, 22}[i], .30f, -.25f + i * .15f);
      else
        comp(c ? 10 : 11, 3, .30f);
    }
    if (stop)
      for (int i = 0; i < 4; i++) rhodes(0, S * 6, K + 14 + (int[]){0, 5, 9, 12}[i], .34f, 0);
    // guitar: the pick hardly leaves the strings
    if (hook || (verse && b % 8 > 3)) {
      const char *g = "..x..xx...x.xx.x";
      for (int i = 0; i < 16; i++)
        if (g[i] == 'x')
          strum(T((float)i), .055f, {K + h[1] + 12, K + h[2] + 12, K + h[3] + 12}, i == 6 || i == 12 ? .55f : .30f, .55f, .95f, i == 6 || i == 12 ? .5f : .09f,
                i & 1, .003f);
    }
    // horns answer in the hook
    static const Riff HA[2][4] = {{{{0, 1, 7}, {2, 1, 7}, {3, 3, 10}, {8, 1, 12}, {10, 1, 10}, {11, 3, 7}},
                                   {{0, 1, 5}, {2, 1, 7}, {3, 2, 9}, {6, 5, 5}},
                                   {{0, 1, 7}, {2, 1, 7}, {3, 3, 10}, {8, 1, 12}, {10, 1, 14}, {11, 3, 15}},
                                   {{0, 1, 14}, {2, 1, 12}, {3, 2, 9}, {6, 6, 12}}},
                                  {{{0, 3, 12}, {4, 1, 10}, {6, 2, 7}, {10, 1, 3}, {11, 3, 5}},
                                   {{0, 6, 3}, {8, 2, 7}, {11, 3, 5}},
                                   {{0, 3, 12}, {4, 1, 10}, {6, 2, 7}, {10, 1, 10}, {11, 3, 12}},
                                   {{0, 4, 15}, {6, 2, 12}, {8, 6, 14}}}};
    if (hook)
      for (auto &n : HA[alt][q]) {
        float m = n.len > 1 ? safe(n.n, h, 4) : n.n;
        brass(T(n.s), n.len * S * .85f, {K + 24 + m, K + 12 + m}, .50f, n.len > 4 ? .05f : 0);
      }
    if (hook)
      for (int i : {4, 12}) gang(T((float)i), .22f, K + 24 + safe(i == 4 ? 0.f : -2.f, h, 4), .85f, i == 4 ? "ei" : "ou");
    if ((verse && b % 4 == 3) || brk) {
      static const Riff FL = {{0, 2, 19}, {3, 1, 17}, {4, 3, 15}, {8, 1, 12}, {10, 2, 15}, {13, 3, 14}};
      for (auto &n : FL) wind(3, T(n.s), n.len * S * .9f, K + 24 + safe(n.n, h, 4), .34f, .3f);
    }
    // the DJ
    if (b == 1 || b == 3 || b == 38) {
      scratch(T(8), S * 3, .5f, 3);
      scratch(T(12), S * 3.6f, .55f, 4, 330);
    }
    if (b == 39 || b == 15 || b == 35) scratch(T(10), S * 5.5f, .5f, 6, 280);
    if (brk) {
      scratch(T(2), S * 2, .4f, 2);
      scratch(T(6), S * 2, .42f, 3, 300);
    }
    // the rhymes: a line a bar, squeezed to fit
    static const char *RAP[] = {
        "w'Ok DU bl'ak wIT DU m'Ap In mai p'akIt",   "b'its In mai h'edfonz, n'obUdi st'apIt",     "st'im frUm DU str'it, En DU k'Abz Ar y'elo",
        "kr'eit In DU tr'UNk, En DU b'eis so m'elo", "'eit ou kl'ak En DU s'Un gouz d'aun",        "l'audIst r'eidio 'Ol UkR'os t'aun",
        "k'ikflIp, k'Rbsaid, w'aC mi r'oul",         "l'ait hUz C'einjd, let DU g'ud taimz r'oul", "fr'eS p'eint dr'aiIN, 'on DU r'oul daun g'eit",
        "b'Akspin, h'edspin, DU fl'or kant w'eit",   "tu d'alUr sl'ais, En U s'oudU tu g'ou",      "s'aund sIstUm h'evi, En DU b'eis lain l'ou",
        "r'uftap s'UmUr, w'OtUr t'auUr vy'u",        "D'Is b'it Iz m'ain, En It bil'ONz tu y'u",   "n'ou h'Uri, n'ou w'Uri, let DU r'ekUrd sp'In",
        "n'ak 'on DU w'Indou, let DU m'yuzIk 'In"};
    if (verse && !stop) {
      const char *s = RAP[(b - 4 + v * 3) % 16];
      fit(T(.5f), 14.5f * S, s, {v % 3 == 1 ? 205.f : 122.f, v % 3 == 1 ? 1.15f : .98f, 1, .06f, 1.5f}, .62f);
    }
    if (last) {
      gang(T(12), .5f, K + 24, .9f, "ou", 6);
    }
  }
  void fit(float t, float dur, const char *s, Mouth::Voice q, float v) {
    float d = 0;
    bool st = false;
    for (const char *p = s; *p; p++) {
      if (*p == '\'')
        st = true;
      else if (*p == ' ')
        d += .028f;
      else if (*p == ',')
        d += .20f;
      else if (*p == ':')
        d += .09f;
      else if (*p == 'C' || *p == 'j')
        d += .1f;
      else if (const Mouth::Ph *h = Mouth::find(*p)) {
        d += h->d * (st ? 1.35f : 1);
        if (h->v == 1) st = false;
      }
    }
    q.rate = clampf(d / dur, .6f, 1.9f);
    say(t, s, q, v);
  }

  // ---- MIRRORBALL: four on the floor ----
  float sweepTo = 9000, lift = 1;  // lift: how loud the broadcast compressor lets this bar be; without it every break is pulled up and no chorus ever lands
  void mirror(int v, int b) {
    static const float P[3][4][5] = {{{-4, 12, 15, 19, 22}, {-5, 10, 14, 17, 19}, {-7, 8, 12, 15, 19}, {0, 10, 14, 15, 19}},
                                     {{0, 10, 14, 15, 19}, {-4, 12, 15, 19, 22}, {5, 8, 12, 15, 19}, {7, 11, 15, 17, 20}},
                                     {{0, 10, 15, 17, 19}, {5, 8, 12, 15, 19}, {-4, 12, 15, 19, 22}, {-2, 12, 14, 17, 20}}};
    K = (int[]){45, 38, 43, 40}[v % 4];
    sw = .10f;
    const float *h = P[v % 3][b % 4], *nx = P[v % 3][(b + 1) % 4];
    const int q = b % 8;
    const bool intro = b < 8, brk = in(b, 24, 32), full = in(b, 32, 48) || b >= 56, thin = in(b, 48, 56), groove = in(b, 8, 24) || full || thin;
    const bool noKick = in(b, 24, 28) || b == 31;
    if (!noKick)
      for (int i = 0; i < 16; i += 4) kick(T((float)i), 1);
    if (b >= 4 && !in(b, 24, 28)) line("..x...x...x...x.", D_OPEN, .34f, .1f);
    if (groove) {
      line("....x.......x...", D_CLAP, .62f);
      line("xxxxxxxxxxxxxxxx", D_SHAKER, .16f, -.35f);
    }
    if (full) {
      line("x.xxx.xxx.xxx.xx", D_HAT, .20f, .3f);
      line("x..x..x...x..x..", D_CONGA, .22f, -.5f);
      line(".....x.x.....x.x", D_SLAP, .16f, -.5f);
    }
    if (b % 8 == 0 && b) hit(D_CRASH, 0, .4f);
    if (b == 30 || b == 31) {
      for (int i = 0; i < 16; i += b == 30 ? 2 : 1) hit(D_SNARE, T((float)i), .25f + .022f * i + (b == 31) * .15f);
    }
    if (q == 7 && groove) line("..............xx", D_SNARE, .5f);
    if (groove || in(b, 28, 31)) {
      const float rt = low(K + h[0]), to = low(K + nx[0]);
      const char *g = full && b & 2 ? "x..xx.o.x..xxoo." : thin ? "..o...o...o...o." : "x.o.x.o.x.oxx.o.";
      for (int i = 0; i < 14; i++)
        if (g[i] != '.') bass(B_DISCO, T((float)i), S * (g[i + 1] == '.' ? 1.5f : .85f), rt + (g[i] == 'o' ? 12 : 0), i % 4 == 0 ? .8f : .7f);
      bass(B_DISCO, T(14), S * .9f, rt + (b & 1 ? 7 : 10), .7f);
      bass(B_DISCO, T(15), S * .9f, to + (to > rt ? -1 : 1), .7f);
    }
    // guitar: sixteen strokes a bar, most of them muffled
    if (!in(b, 0, 2)) {
      const char *g = b & 1 ? "X.gx.gXg.xgX.gxg" : "X.gx.gX.gx.gXgxg";
      for (int i = 0; i < 16; i++)
        if (g[i] != '.')
          strum(T((float)i), g[i] == 'g' ? .035f : .07f, {K + h[2] + 12, K + h[3] + 12, K + h[4] + 12},
                g[i] == 'X'   ? .62f
                : g[i] == 'x' ? .46f
                              : .20f,
                -.5f, .98f, g[i] == 'g' ? .05f : .4f, i & 1, .0025f);
    }
    // electric piano and strings
    if (b >= 2) {
      for (int i = 1; i < 5; i++) {
        rhodes(T(0), S * 3, K + h[i], .28f, .3f - i * .1f);
        rhodes(T(3), S * 2, K + h[i], .20f, .3f - i * .1f);
        rhodes(T(10), S * 4, K + h[i], .25f, .3f - i * .1f);
      }
    }
    static const float TOP[3][4][2] = {
        {{31, 27}, {29, 26}, {27, 29}, {31, 26}}, {{26, 31}, {27, 24}, {29, 34}, {32, 35}}, {{31, 34}, {36, 34}, {31, 27}, {29, 26}}};
    if (brk) {
      const float *t = TOP[v % 3][b % 4];
      strings(T(0), S * 8, {K + t[0], K + t[0] + 12}, .42f, .25f);
      strings(T(8), S * 8, {K + t[1], K + t[1] + 12}, .42f, .05f);
    }
    if (brk || full)
      for (int i = 1; i < 5; i++) {
        bool rub = false;
        for (int j = 1; j < 5; j++) rub |= h[i] + 12 - h[j] == 1 || h[j] - h[i] == 1;
        if (!rub) strings(T(0), S * (b & 1 ? 13.5f : 16), {K + h[i] + 12}, .16f);
      }
    // the robot sings the hook
    static const Riff RO[2][4] = {{{{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 6, 19}},
                                   {{0, 3, 17}, {3, 3, 15}, {6, 6, 12}},
                                   {{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 4, 20}, {13, 3, 19}},
                                   {{0, 3, 17}, {3, 3, 15}, {6, 3, 10}, {9, 6, 12}}},
                                  {{{2, 2, 19}, {4, 4, 19}, {10, 2, 17}, {12, 3, 15}},
                                   {{0, 4, 15}, {6, 2, 12}, {8, 5, 15}},
                                   {{2, 2, 20}, {4, 4, 19}, {10, 2, 17}, {12, 3, 15}},
                                   {{0, 3, 14}, {4, 3, 15}, {8, 7, 14}}}};
    static const char *VW[] = {"wo", "la", "ye", "du", "wa", "li"};
    if (full) {
      int k = b;
      for (auto &n : RO[v & 1][b % 4]) {
        float m = K + 12 + (n.len > 2 ? safe(n.n, h, 5, true) : n.n);
        robot(T(n.s), n.len * S * .92f, m, .75f, VW[k++ % 6]);
      }
    }
    if (in(b, 40, 48) || b >= 56) {
      static const Riff HB[2] = {{{3, 1, 0}, {6, 1, 0}, {11, 2, 0}}, {{3, 1, 0}, {6, 1, 0}, {10, 1, 0}, {12, 1, 0}, {14, 2, 1}}};
      for (auto &n : HB[b & 1]) {
        const float *c = n.n > 0 ? nx : h;
        brass(T(n.s), n.len * S * .8f, {K + c[2] + 12, K + c[4] + 12}, .42f, n.len > 1 ? .04f : 0);
      }
    }
    if (b == 30) riser(0, S * 32, .55f);
    if (b == 24 || b == 48) riser(0, S * 24, .35f, true);
    if (b == 63) {
      hit(D_CRASH, T(12), .4f);
    }
    lift = in(b, 24, 28) ? .55f : brk ? .62f : intro || thin ? .82f : full ? 1.06f : 1;
    sweepTo = intro ? 350 * powf(24, b / 8.f) : brk ? lerpM(1200, 9000, (b - 24) / 7.f) : thin ? 9000 * powf(.12f, (b - 47) / 9.f) : 9000;
  }
  void robot(float t, float dur, float m, float v, const char *vow) {
    for (float d : {0.f, 12.f, -12.f}) {
      vox(t, dur, m + d, v * (d == 0 ? .7f : .26f), vow, 1.05f, d == 0 ? 0 : d > 0 ? .4f : -.4f, .02f);
      synth(TR_VOX, t, dur, m + d, v * .10f, 0, {.008f, .03f, 500, 2600, 1, 2, .004f, 0, 0, 0, 2});
    }
  }

  // ---- GUTTER: up-strokes in the verse, everything in the chorus ----
  void gutter(int v, int b) {
    const bool alt = v & 1;
    K = alt ? 40 : 45;
    sw = 0;
    static const float VS[2][4] = {{0, 0, 5, 7}, {0, -3, 5, 7}}, CS[2][4] = {{0, -5, -3, 5}, {0, 5, -3, 7}}, BR[4] = {-3, 5, 0, -5};
    const int q = b % 4;
    const bool intro = b < 8, verse = in(b, 8, 24) || in(b, 52, 60), pre = in(b, 24, 28) || in(b, 60, 64), chorus = in(b, 28, 44) || in(b, 64, 80) || b >= 88,
               brass_ = in(b, 44, 52), solo = in(b, 80, 88), last = b == 95;
    float rt = verse ? VS[alt][q] : pre ? (float)(int[]){-3, -3, 5, 7}[q] : solo ? BR[q] : CS[alt][q];
    const bool minor = rt == -3;
    const float root = K + rt, th = minor ? 3 : 4;
    auto wide_ = [](float r0) { return r0 > 51 ? r0 - 12 : r0 < 40 ? r0 + 12 : r0; };
    if (verse) {
      for (int i = 0; i < 4; i++) {
        float t = T(i * 4 + 2.f);
        strum(t, .052f, {root + 12 + (rt > 3 ? -12.f : 0) + 7, root + 12 + th, root + 24 + (rt > 3 ? -5.f : 0)}, .85f, .45f, .97f, .30f, true, .002f);
        for (float n : {0.f, th, 7.f}) organ(t, .075f, root + 12 + n + (rt > 3 ? -12 : 0), .30f, -.45f);
      }
      static const float W[2][4] = {{0, 4, 7, 9}, {0, 7, 4, 2}};
      for (int i = 0; i < 4; i++) {
        float n = W[b & 1][i];
        if (minor && (n == 4 || n == 9)) n -= 1;
        float m = wide_(root) - 12 + n;
        if (i == 3 && VS[alt][(b + 1) % 4] != rt) {
          float to = wide_(K + VS[alt][(b + 1) % 4]) - 12;
          m = to + (to > wide_(root) - 12 ? -1 : 1);
        }
        bass(B_PICK, T(i * 4.f), S * 3.6f, m, .75f);
      }
      line("x.......x.......", D_KICK, .9f);
      line("....x.......x...", b % 16 >= 8 || b > 50 ? D_SNARE : D_RIM, .75f);
      line("x.o.x.o.x.o.x.o.", D_HAT, .30f, .2f, D_OPEN);
      if (q == 3) line("............xxxx", D_SNARE, .5f);
      // a snotty voice with two lines to sing, answered by the horns
      static const Riff VO[2][4] = {
          {{{0, 3, 4}, {4, 3, 4}, {8, 2, 2}, {10, 5, 4}},
           {{0, 3, 7}, {4, 3, 4}, {8, 6, 2}},
           {{0, 3, 5}, {4, 3, 5}, {8, 2, 4}, {10, 5, 2}},
           {{0, 3, 2}, {4, 3, -1}, {8, 6, 2}}},
          {{{2, 3, 7}, {6, 3, 7}, {10, 5, 4}}, {{2, 3, 4}, {6, 3, 2}, {10, 5, 0}}, {{2, 3, 5}, {6, 3, 5}, {10, 5, 9}}, {{0, 4, 7}, {6, 8, 2}}}};
      static const char *VW[] = {"ya", "na", "we", "lo", "ni", "da", "wU", "ye"};
      if (b % 16 < 8 || b > 50) {
        int k = b * 3;
        for (auto &n : VO[alt][q]) vox(T(n.s), n.len * S * .95f, K + 12 + n.n, .95f, VW[k++ % 8], 1.05f, 0, .09f);
      } else if (q < 3) {
        static const Riff HO[3] = {
            {{2, 1, 12}, {4, 1, 16}, {6, 3, 19}, {12, 2, 16}}, {{2, 1, 12}, {4, 1, 16}, {6, 6, 19}}, {{0, 2, 17}, {4, 2, 21}, {8, 6, 17}}};
        for (auto &n : HO[q])
          brass(T(n.s), n.len * S * .8f, {K + 12 + n.n - (alt && q == 1 ? n.n == 16 ? 4 : 3 : 0), K + n.n - (alt && q == 1 ? n.n == 16 ? 4 : 3 : 0)}, .55f);
      }
    } else if (pre) {
      for (int i = 0; i < 8; i++) {
        power(T(i * 2.f), S * 1.7f, wide_(root), i == 0 || i == 3 || i == 6 ? 1 : .8f, !(i == 0 || i == 6));
        bass(B_PICK, T(i * 2.f), S * 1.8f, wide_(root) - 12, .8f);
      }
      line("x...x...x...x...", D_KICK, .9f);
      line(q == 3 ? "xxxxxxxxxxxxxxxx" : "....x.......x...", D_SNARE, .7f);
      if (q == 3)
        riser(0, S * 16, .3f);
      else
        line("x.x.x.x.x.x.x.x.", D_HAT, .4f, .2f);
      if (q >= 2) gang(T(0), S * 14, K + 12 + (q == 2 ? 9 : 11), .7f, "ae");
    } else {
      const bool half = solo;
      if (half) {
        power(0, S * 15.5f, wide_(root), 1, false, !minor);
        bass(B_PICK, 0, S * 15, wide_(root) - 12, .85f);
        line("x.........x.....", D_KICK, 1);
        line("........x.......", D_SNARE, 1);
        line("x...x...x...x...", D_RIDE, .5f, .3f);
        if (q == 3) fill(D_TOM1, D_TOM2, D_TOM3, 8, .8f);
      } else {
        static const char *PG[2] = {"x.x.x.xxx.x.x.x.", "x.xxx.x.x.xxx.x."};
        const char *g = PG[b & 1];
        const int e = last ? 8 : 16;
        for (int i = 0; i < e; i++)
          if (g[i] == 'x') power(T((float)i), S * (g[i + 1] == '.' ? 1.95f : .95f), wide_(root), i % 4 == 0 ? 1 : .85f);
        for (int i = 0; i < e; i += 2) bass(B_PICK, T((float)i), S * 1.9f, wide_(root) - 12 + (i == 14 && b & 1 ? 7 : 0), .85f);
        line(q == 3 ? "x.....x.x.x....." : "x.......x.x.....", D_KICK, 1);
        line("....x.......x...", D_SNARE, 1);
        line("x.x.x.x.x.x.x.x.", chorus ? D_RIDE : D_HAT, chorus ? .55f : .45f, .25f);
        if (chorus) line("x...x...x...x...", D_OPEN, .34f, .25f);
        if (b % 8 == 7) fill(D_SNARE, D_TOM1, D_TOM3, 10, .8f);
      }
      if (b % 8 == 0) hit(D_CRASH, 0, .7f, -.3f);
      if (chorus && q == 2) hit(D_CRASH, 0, .4f, .4f);
      // everybody sings
      static const Riff WH[2][4] = {
          {{{0, 7, 16}, {8, 3, 14}, {12, 3, 12}}, {{0, 11, 14}, {12, 3, 11}}, {{0, 7, 12}, {8, 7, 16}}, {{0, 7, 17}, {8, 3, 16}, {12, 3, 14}}},
          {{{0, 3, 12}, {4, 3, 14}, {8, 7, 16}}, {{0, 7, 17}, {8, 7, 14}}, {{0, 3, 16}, {4, 3, 14}, {8, 7, 12}}, {{0, 7, 14}, {8, 7, 11}}}};
      if (chorus)
        for (auto &n : WH[alt][q])
          if (!last || n.s < 8) gang(T(n.s), n.len * S, K + n.n, 1.15f, "wo");
      static const Riff HR[4] = {{{0, 1.6f, 12}, {2, 1.6f, 16}, {4, 3, 19}, {8, 1.6f, 19}, {10, 1.6f, 17}, {12, 3, 16}},
                                 {{0, 3, 14}, {4, 1.6f, 11}, {6, 6, 14}},
                                 {{0, 1.6f, 12}, {2, 1.6f, 15.f}, {4, 3, 21}, {8, 1.6f, 19}, {10, 1.6f, 16}, {12, 3, 12}},
                                 {{0, 3, 17}, {4, 1.6f, 14}, {6, 6, 17}, {14, 1.6f, 14}}};
      if (intro || brass_)
        for (auto &n : HR[q]) {
          float m = K + 12 + n.n + (n.n == 15 ? 1 : 0);
          if (alt && q == 1) m += n.n == 11 ? 1 : 3;
          if (alt && q == 3) m += n.n == 17 ? 2 : 0;
          brass(T(n.s), n.len * S * .85f, {m, m - 12}, .8f);
        }
      if (solo) {
        static const Riff SO[4] = {{{0, 3, 21}, {3, 1, 19}, {4, 4, 16}, {8, 2, 14}, {10, 2, 16}, {12, 4, 9}},
                                   {{0, 2, 9}, {2, 2, 12}, {4, 4, 14}, {8, 2, 17}, {10, 2, 16}, {12, 4, 14}},
                                   {{0, 1, 16}, {1, 1, 19}, {2, 2, 21}, {4, 4, 24}, {8, 2, 21}, {10, 2, 19}, {12, 4, 16}},
                                   {{0, 2, 11}, {2, 2, 14}, {4, 2, 16}, {6, 2, 19}, {8, 7, 23}}};
        for (auto &n : SO[q])
          for (int s = 0; s < 2; s++) {
            std::vector<float> &t = s ? R[TR_GTR] : L[TR_GTR];
            string_(T(n.s), n.len * S * .98f, K + 12 + n.n, 1.5f, 5, .9f, .12f, [&](int i, float x) { t[i] += x; });
          }
      }
    }
    if (last) {
      power(T(8), S * 26, K, 1.2f, false, true);
      bass(B_PICK, T(8), S * 24, K - 12, .9f);
      hit(D_CRASH, T(8), .9f);
      hit(D_KICK, T(8), 1);
      gang(T(8), S * 8, K + 12, 1, "ei");
    }
  }

  // ---- LA CANDELA: a salsa band, and on the other side of the record a dembow ----
  void salsa(int v, int b) {
    const bool alt = v % 4 == 2;
    K = alt ? 48 : 45;
    sw = 0;
    static const float A[2][4][4] = {{{0, 3, 7, 12}, {-2, 2, 5, 10}, {-4, 0, 3, 8}, {-5, -1, 2, 7}},
                                     {{0, 4, 7, 12}, {-3, 0, 4, 9}, {2, 5, 9, 14}, {-5, -1, 5, 7}}},
                       B[2][4][4] = {{{0, 3, 7, 12}, {5, 8, 12, 17}, {-5, -1, 2, 7}, {-5, -1, 5, 7}},
                                     {{0, 4, 7, 12}, {5, 9, 12, 17}, {7, 11, 14, 17}, {5, 9, 12, 17}}};
    const int q = b % 4;
    const bool three = b & 1, theme = in(b, 8, 16), song = in(b, 16, 32), coro = in(b, 32, 48) || in(b, 64, 72) || in(b, 76, 84),
               mambo = in(b, 48, 56) || in(b, 72, 84), solo = in(b, 56, 64), out_ = b >= 84, hot_ = coro || mambo || solo;
    const auto &P = theme || song ? A[alt] : B[alt];
    const float *h = P[q], *nx = P[(q + 1) % 4];
    auto e = [&](int i) { return T(i * 2.f); };
    // hand drums, bells and sticks; the clave decides everything
    if (b >= 4 && !out_) {
      static const float cg[8] = {.28f, .16f, .75f, .16f, .28f, .16f, .85f, .75f};
      static const int cd[8] = {D_MUTE, D_MUTE, D_SLAP, D_MUTE, D_MUTE, D_MUTE, D_CONGA, D_CONGA};
      for (int i = 0; i < 8; i++) hit(cd[i], e(i) + r.r(-.003f, .003f), cg[i] * .75f * r.r(.9f, 1.05f), -.35f);
      if (three && b % 4 == 3) {
        hit(D_TUMBA, e(3), .6f, -.45f);
        hit(D_TUMBA, e(4), .45f, -.45f);
      }
      line("x.x.x.x.x.x.x.x.", D_SHAKER, .20f, .5f);
      if (q == 0 || q == 2) hit(D_GUIRO, e(0), .24f, .6f);
      hit(D_GUIRO, e(4), .20f, .6f);
      hit(D_GUIRO, e(2), .14f, .6f, 1.7f);
      hit(D_GUIRO, e(3), .14f, .6f, 1.7f);
    }
    line(three ? "x.....x.....x..." : "....x...x.......", D_CLAVE, .22f, .25f);
    if (b >= 4) {
      if (!hot_ && !out_)
        line(three ? "x...x.x...x...x." : "x...x...x.x...x.", D_SHELL, .34f, .3f);
      else if (!out_) {
        line("x.......x.......", D_BELL, .42f, .3f);
        line("....x.x.....x.x.", D_BELL2, .24f, .3f);
        if (mambo) line(three ? "..x...x...x.x..." : "x...x.x...x...x.", D_BELL2, .20f, -.2f);
      }
    }
    if (b % 8 == 7 || b == 47) {
      for (int i = 0; i < 8; i++) hit(i < 4 ? D_TIMB1 : D_TIMB2, T(8 + i + 0.f), .35f + .05f * i, .35f);
    }
    if (b == 8 || b == 48 || b == 72 || b == 32) {
      hit(D_CRASH, 0, .5f, .3f);
      hit(D_TIMB2, 0, .7f, .35f);
    }
    // bass: waits for the 'and' of two and is always early for the next chord
    if (b >= 4 && !out_) {
      bass(B_UPRIGHT, e(3), S * 5.6f, fold(K + h[2]), .95f);
      bass(B_UPRIGHT, e(6), S * 9.4f, fold(K + nx[0]), 1);
      if (b == 4 || b % 8 == 0) bass(B_UPRIGHT, 0, S * 5, fold(K + h[0]), .9f);
    }
    // piano: the same broken chords all night, both hands in octaves
    if (!out_) {
      static const int8_t G2[] = {0, 2, 3, 5, 7}, G3[] = {1, 3, 5, 7}, TN[2][5] = {{2, 1, 2, 3, 1}, {2, 3, 2, 1, 0}};
      const int8_t *g = three ? G3 : G2;
      for (int i = 0; i < (three ? 4 : 5); i++) {
        const float *c = g[i] == 7 ? nx : h;
        float m = K + 12 + c[TN[three][i]], vel = (solo ? .55f : theme || mambo ? .50f : .62f) * r.r(.9f, 1.05f);
        piano(e(g[i]), S * 1.7f, m, vel, .15f);
        piano(e(g[i]), S * 1.7f, m + 12, vel, .25f);
        if (g[i] == 0 || g[i] == 7) piano(e(g[i]), S * 1.7f, K + 12 + c[1], vel * .7f, .2f);
      }
    }
    if (solo) {
      Rng z(v * 77 + b);
      float m = K + 24 + h[z.i(4)];
      static const float SC[2][7] = {{0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 5, 7, 9, 11}};
      int deg = z.i(7) + 7;
      for (int i = (int)z.i(2); i < 8; i += z.chance(.72f) ? 1 : 2) {
        deg = std::max(3, std::min(17, deg + (z.chance(.5f) ? 1 : -1) * (1 + z.i(2))));
        m = K + 12 + SC[alt][deg % 7] + 12 * (deg / 7);
        piano(e(i), S * 1.6f, m, .75f, .2f);
        if (q == 3) piano(e(i), S * 1.6f, m + 12, .7f, .3f);
      }
    }
    // the horns
    static const Riff TH[2][4] = {{{{0, 5, 12}, {6, 2, 15}, {8, 5, 19}, {14, 5, 17}},
                                   {{4, 2, 14}, {6, 2, 15}, {8, 6, 17}, {14, 6, 15}},
                                   {{6, 2, 12}, {8, 3, 15}, {12, 2, 14}, {14, 4, 11}},
                                   {{4, 2, 11}, {6, 2, 14}, {8, 7, 19}}},
                                  {{{0, 4, 16}, {6, 2, 19}, {8, 5, 24}, {14, 5, 21}},
                                   {{4, 2, 19}, {6, 2, 16}, {8, 6, 21}, {14, 5, 21}},
                                   {{4, 2, 17}, {6, 2, 14}, {8, 5, 17}, {14, 4, 19}},
                                   {{4, 2, 17}, {6, 2, 14}, {8, 7, 11}}}},
                      MB_[2][4] = {{{{2, 1, 12}, {4, 1, 15}, {6, 3, 19}, {10, 1, 19}, {12, 1, 17}, {14, 4, 20}},
                                    {{6, 1, 17}, {8, 1, 20}, {10, 3, 24}, {14, 4, 23}},
                                    {{4, 1, 19}, {6, 1, 17}, {8, 1, 14}, {10, 4, 11}},
                                    {{0, 1.5f, 14}, {2, 1.5f, 17}, {6, 3, 14}, {12, 1, 11}, {14, 2, 12}}},
                                   {{{2, 1, 12}, {4, 1, 16}, {6, 3, 19}, {10, 1, 21}, {12, 1, 19}, {14, 4, 21}},
                                    {{6, 1, 21}, {8, 1, 24}, {10, 3, 21}, {14, 4, 23}},
                                    {{4, 1, 23}, {6, 1, 19}, {8, 1, 17}, {10, 4, 14}},
                                    {{0, 1.5f, 12}, {2, 1.5f, 17}, {6, 3, 21}, {12, 1, 19}, {14, 2, 16}}}};
    auto under = [&](float n, float at = 0) {
      const float *c = at >= 14 ? nx : h;
      float best = n - 12;
      for (int k = 0; k < 4; k++)
        for (int o = -1; o < 3; o++) {
          float x = c[k] + 12 * o;
          if (x <= n - 3 && x > best) best = x;
        }
      return best;
    };
    if (theme || mambo)
      for (auto &n : (theme ? TH : MB_)[alt][q]) brass(T(n.s), n.len * S * .82f, {K + 12 + n.n, K + 12 + under(n.n, n.s), K + n.n}, theme ? .55f : .72f, 0);
    // the singer and the choir: "can-de-la!"
    static const Riff LD[2][4] = {{{{4, 2, 12}, {6, 2, 12}, {8, 2, 15}, {10, 5, 14}},
                                   {{2, 2, 10}, {4, 2, 14}, {6, 6, 10}},
                                   {{4, 2, 8}, {6, 2, 12}, {8, 2, 15}, {10, 5, 12}},
                                   {{2, 2, 11}, {4, 2, 14}, {6, 8, 11}}},
                                  {{{4, 2, 7}, {6, 2, 12}, {8, 2, 16}, {10, 5, 14}},
                                   {{2, 2, 12}, {4, 2, 9}, {6, 6, 12}},
                                   {{4, 2, 9}, {6, 2, 14}, {8, 2, 17}, {10, 5, 14}},
                                   {{2, 2, 11}, {4, 2, 14}, {6, 8, 7}}}};
    static const char *LV[] = {"da", "le", "ro", "mi", "ya", "ko", "ne", "la"};
    if (song) {
      int k = b * 3 + v;
      for (auto &n : LD[alt][q]) vox(T(n.s), n.len * S * 1.02f, K + 12 + n.n, 1.05f, LV[k++ % 8], 1.02f, 0, .05f);
    }
    if (coro && q < 2) {
      static const Riff CO[2][2] = {{{{4, 2, 12}, {6, 2, 12}, {8, 6, 15}}, {{2, 2, 12}, {4, 2, 17}, {6, 8, 15}}},
                                    {{{4, 2, 12}, {6, 2, 12}, {8, 6, 16}}, {{2, 2, 17}, {4, 2, 21}, {6, 8, 17}}}};
      int k = 0;
      static const char *CV[] = {"ka", "de", "la"};
      for (auto &n : CO[alt][q]) {
        gang(T(n.s), n.len * S * .95f, K + n.n, 1.0f, CV[k], 4);
        gang(T(n.s), n.len * S * .95f, K + under(n.n), .7f, CV[k++], 3);
      }
    } else if (coro && !mambo && in(b, 32, 48)) {
      static const Riff AD[2] = {{{0, 2, 19}, {2, 2, 23}, {4, 4, 26}, {10, 2, 23}, {12, 3, 20}}, {{2, 2, 19}, {4, 2, 17}, {6, 2, 14}, {8, 6, 11}}};
      for (auto &n : AD[q - 2]) wind(2, T(n.s), n.len * S * .9f, K + 12 + n.n + (alt && (n.n == 20 || n.n == 11)), .75f, -.2f);
    }
    if (out_) {
      static const Riff EN[4] = {{{0, 1, 12}, {2, 1, 12}, {6, 1, 15}, {8, 1, 14}, {12, 1, 12}},
                                 {{0, 1, 11}, {4, 1, 14}, {6, 1, 17}, {8, 1, 19}},
                                 {{0, 1, 12}, {2, 1, 12}, {6, 1, 15}, {8, 1, 14}, {12, 1, 12}},
                                 {{0, 1.5f, 19}, {4, 3, 24}}};
      for (auto &n : EN[q]) {
        float m = n.n + (alt && n.n == 15 ? 1 : 0);
        brass(T(n.s), n.len * S, {K + 12 + m, K + m}, .8f);
        piano(T(n.s), S * 1.5f, K + 12 + m, .8f);
        piano(T(n.s), S * 1.5f, K + m, .8f);
        bass(B_UPRIGHT, T(n.s), S * 1.6f, fold(K + m), 1);
        hit(D_TIMB2, T(n.s), .5f, .3f);
      }
      if (q == 3) {
        hit(D_CRASH, T(4), .8f);
        gang(T(4), .3f, K + 12, 1, "ei");
      }
    }
  }
  static float fold(float m) {
    while (m > 40) m -= 12;
    while (m < 29) m += 12;
    return m;
  }
  void dembow(int v, int b) {
    K = v % 4 == 1 ? 45 : 42;
    sw = 0;
    static const float P[2][4][4] = {{{0, 3, 7, 12}, {-4, 0, 3, 8}, {3, 7, 10, 15}, {-2, 2, 5, 10}},
                                     {{0, 3, 7, 12}, {5, 8, 12, 17}, {-4, 0, 3, 8}, {-5, -1, 2, 7}}};
    const auto &pr = P[v / 2 & 1];
    const float *h = pr[b % 4];
    const bool intro = b < 4, verse = in(b, 4, 12) || in(b, 20, 28), hook = in(b, 12, 20) || in(b, 32, 44), brk = in(b, 28, 32);
    const int q = b % 4;
    if (!intro && !(brk && b < 30)) {
      for (int i = 0; i < 16; i += 4) kick(T((float)i), .95f);
      line("...x..x....x..x.", D_SNARE, .55f);
      line("...x..x....x..x.", D_TIMB1, .30f, .2f);
    }
    if (b >= 2) line("x.x.x.x.x.x.x.x.", D_HAT, .26f, .2f);
    if (hook) line("..x...x...x...x.", D_SHAKER, .3f, -.3f);
    if (b % 8 == 7) line("..........xxxxxx", D_TIMB2, .5f, .3f);
    if (b >= 36 && hook)
      for (int s : {2, 5, 13}) brass(T((float)s), S * .8f, {K + 12 + h[1], K + 12 + h[2]}, .40f);
    if (b == 4 || b == 12 || b == 20 || b == 32) hit(D_CRASH, 0, .45f);
    if (!intro && !brk)
      for (auto &n : Riff{{0, 2.6f, 0}, {3, 2.6f, 0}, {6, 1.6f, 0}, {8, 2.6f, 0}, {11, 2.6f, 7}, {14, 1.6f, 12}}) {
        float m = h[0] + (n.n == 7 ? h[2] - h[0] : n.n);
        bass(B_SYNTH, T(n.s), n.len * S, K - 12 + m + (K - 12 + m < 28 ? 12 : 0), .95f);
      }
    for (int i = 0; i < 16; i += 2) {
      static const int8_t o[8] = {0, 2, 1, 2, 3, 2, 1, 2};
      float m = K + 24 + h[o[i / 2]];
      if (!(i & 1))
        synth(TR_KEYS, T((float)i), S * .8f, m, (hook ? .26f : .36f) * (i % 8 == 0 ? 1.2f : 1), i & 4 ? .4f : -.4f,
              {.003f, .16f, 500, 3600, 9, 1.4f, .008f, 0, 0, 0, 2});
    }
    if (hook || brk) strings(0, S * 16, {K + 12 + h[0], K + 12 + h[1], K + 12 + h[2]}, .26f, .10f);
    static const Riff ME[4] = {{{0, 3, 12}, {3, 3, 15}, {6, 2, 14}, {8, 3, 12}, {11, 4, 10}},
                               {{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 7, 15}},
                               {{0, 3, 19}, {3, 3, 17}, {6, 2, 15}, {8, 3, 17}, {11, 4, 15}},
                               {{0, 3, 14}, {3, 3, 12}, {6, 2, 10}, {8, 7, 14}}};
    if (hook) {
      int k = b;
      static const char *VW[] = {"da", "le", "ma", "ya", "mu"};
      for (auto &n : ME[q]) {
        float m = n.n;
        if (q == 3 && (v / 2 & 1)) m = m == 12 ? 11 : m == 10 ? 7 : m;
        vox(T(n.s), n.len * S * .95f, K + 12 + m, .85f, VW[k++ % 5], 1.02f);
        synth(TR_LEAD, T(n.s), n.len * S * .9f, K + 24 + m, .30f, .2f, {.01f, .08f, 700, 3900, 2, 1.2f, .010f, .004f, 0, 0, 3});
      }
    }
    static const char *RP[] = {"d'ale k'on la k'aye mami, s'ube el v'olumen", "la n'oCe es l'arga, i la l'una nos m'ira",
                               "n'ueva y'ork no d'uerme, el b'ajo ret'umba",  "kand'ela en la r'adio, k'andela en la r'umba",
                               "m'ueve los p'ies, k'e la s'ala se pr'ende",   "d'esde el pu'ente se 've la siud'ad enSend'ida",
                               "s'uave, s'uave, ke n'adie se v'aya",          "b'aila komig'o, asta k'e salga el s'ol"};
    if (verse) fit(T(.5f), 14.5f * S, RP[(b + v) % 8], {v % 4 == 1 ? 138.f : 215.f, v % 4 == 1 ? 1 : 1.15f, 1, .05f, 1.4f}, .66f);
    if (hook && q == 3)
      for (int i : {8, 11, 14}) gang(T((float)i), .16f, K + 7, .7f, "ei", 4);
    if (brk && b == 31) riser(0, S * 16, .4f);
    if (b == 43) gang(T(8), .5f, K + 12 + h[0], .9f, "ei");
  }

  // ---- BLUE HOUR: brushes, a walking bass and a horn with a sock in it ----
  void blue(int v, int b) {
    struct C {
      float root;
      int8_t t[4];
    };
    static const C DM = {0, {15, 19, 22, 26}}, BM = {-3, {15, 19, 21, 24}}, BB = {-4, {12, 15, 19, 26}}, A7 = {-5, {17, 23, 27, 32}},
                   FM = {3, {18, 22, 25, 29}}, B13 = {-4, {18, 22, 24, 29}}, EB = {1, {17, 20, 24, 27}}, A9 = {-5, {17, 20, 23, 26}},
                   GM = {5, {20, 24, 27, 31}}, C13 = {-2, {20, 24, 26, 31}}, FJ = {3, {19, 22, 26, 29}}, EM = {2, {17, 20, 24, 26}};
    static const C *CH[2][8][2] = {{{&DM, &DM}, {&BM, &BM}, {&BB, &BB}, {&A7, &A7}, {&DM, &DM}, {&FM, &B13}, {&EB, &EB}, {&A9, &A9}},
                                   {{&GM, &GM}, {&C13, &C13}, {&FJ, &FJ}, {&DM, &DM}, {&EM, &EM}, {&A9, &A9}, {&DM, &DM}, {&A7, &A7}}};
    K = (int[]){38, 36, 41, 39}[v % 4];
    const int part = b / 8, q = b % 8, B_ = part == 2;
    const bool end = b == 31;
    const C *c0 = end ? &DM : CH[B_][q][0], *c1 = end ? &DM : CH[B_][q][1], *n0 = CH[(b + 1) / 8 % 4 == 2][(b + 1) % 8][0];
    const float beat = S * 4;
    auto W = [&](float x) {
      float i = floorf(x), f = x - i;
      return (i + (f < .5f ? f * 1.333f : .667f + (f - .5f) * .667f)) * beat + r.r(-.006f, .006f);
    };
    for (int i = 0; i < 4; i++) {
      hit(D_SWISH, W((float)i) - .03f, i & 1 ? .34f : .22f, i & 1 ? .35f : -.35f, 1, beat);
      hit(D_RIDE, W((float)i), i & 1 ? .20f : .15f, .4f);
      if (i & 1) {
        hit(D_RIDE, W(i + .5f), .12f, .4f);
        hit(D_HAT, W((float)i), .16f, -.2f);
        hit(D_TAP, W((float)i), .28f);
      } else if (r.chance(.25f))
        hit(D_TAP, W(i + .5f), .14f);
      hit(D_KICK, W((float)i), i ? .10f : .20f);
    }
    if (q == 7) {
      hit(D_TAP, W(3.5f), .35f);
      hit(D_TAP, W(3), .3f);
    }
    if (b % 16 == 0) hit(D_CRASH, 0, .16f, .5f);
    // bass: two to the bar at first, then it goes for a walk
    const bool walk = part >= 1;
    if (!walk) {
      bass(B_UPRIGHT, W(0), beat * 1.9f, low(K + c0->root), .9f);
      bass(B_UPRIGHT, W(2), beat * 1.5f, low(K + (c1 != c0 ? c1->root : c0->root + 7)), .8f);
      if (q & 1) bass(B_UPRIGHT, W(3.5f), beat * .4f, low(K + n0->root) - 1, .55f);
    } else {
      float a = low(K + c0->root), z = low(K + n0->root), t3 = (float)c0->t[0] - c0->root - 12, f5 = 7;
      if (c0 == &BM || c0 == &EM) f5 = 6, t3 = 3;
      float w[4] = {a, a + t3, a + f5, z + (z > a ? -1 : 1)};
      if (c1 != c0) {
        w[2] = low(K + c1->root);
        w[1] = a + f5;
      }
      if (b & 1 && c1 == c0) std::swap(w[1], w[2]);
      for (int i = 0; i < 4; i++) bass(B_UPRIGHT, W((float)i), beat * .93f, w[i], i ? .82f : .95f);
      if (r.chance(.3f)) bass(B_UPRIGHT, W(1.5f), beat * .3f, w[1], .4f);
    }
    // the tune, relative to D
    static const Riff AT[8] = {{{0, 1.5f, 31}, {1.5f, .5f, 34}, {2, 1.9f, 38}},
                               {{0, 1, 36}, {1, .5f, 34}, {1.5f, .5f, 31}, {2, 1.9f, 33}},
                               {{0, 1.5f, 31}, {1.5f, .5f, 27}, {2, 1.8f, 26}},
                               {{1, .5f, 27}, {1.5f, .5f, 29}, {2, 1, 32}, {3, .9f, 31}},
                               {{0, 1.5f, 27}, {1.5f, .5f, 31}, {2, 1.9f, 36}},
                               {{0, 1, 34}, {1, .5f, 37}, {1.5f, .5f, 34}, {2, 1, 32}, {3, .9f, 29}},
                               {{0, .5f, 32}, {.5f, 2.9f, 36}},
                               {{0, 2, 31}, {3, .5f, 29}, {3.5f, .5f, 26}}},
                      BT[8] = {{{0, 1.5f, 32}, {1.5f, .5f, 36}, {2, 1.9f, 39}},
                               {{0, 1, 38}, {1, .5f, 36}, {1.5f, .5f, 34}, {2, 1.9f, 31}},
                               {{0, 1.5f, 34}, {1.5f, .5f, 38}, {2, 1.9f, 41}},
                               {{0, 1, 39}, {1, .5f, 38}, {1.5f, .5f, 36}, {2, 1.8f, 31}},
                               {{0, 1.5f, 32}, {1.5f, .5f, 36}, {2, 1.9f, 41}},
                               {{0, 1, 39}, {1, .5f, 38}, {1.5f, .5f, 35}, {2, 1, 32}, {3, .9f, 31}},
                               {{0, 3.2f, 36}},
                               {{2, .9f, 31}, {3, .9f, 35}}};
    // electric piano, never on the beat for long
    const int who = v & 1 ? (B_ ? 0 : 1) : (B_ ? 1 : 0);
    const bool solo = v % 3 == 2 && part < 2;
    const Riff &tune = B_ ? BT[q] : AT[q];
    auto rub = [&](float m) {
      if (!solo)
        for (auto &n : tune) {
          float d = fabsf(m - n.n + (who == 1 ? 12 : 0));
          if (d == 1 || d == 13) return true;
        }
      return false;
    };
    auto comp = [&](float x, float len_, const C *c, float g) {
      if (c == c0 && c1 != c0 && x < 2) len_ = std::min(len_, 1.95f - x);
      for (int i = 0; i < 4; i++)
        if (!rub(c->t[i])) rhodes(W(x) + i * .009f, len_ * beat, K + c->t[i], g, -.4f + i * .2f);
    };
    switch ((b * 5 + v) % 4) {
      case 0:
        comp(0, 1.4f, c0, .34f);
        comp(1.5f, c1 != c0 ? .4f : 2.2f, c0, .26f);
        break;
      case 1:
        comp(.5f, 1.4f, c0, .30f);
        comp(2.5f, 1.3f, c1, .28f);
        break;
      case 2:
        comp(0, 3.6f, c0, .30f);
        break;
      default:
        comp(1, .4f, c0, .24f);
        comp(1.5f, 1, c0, .28f);
        comp(3.5f, .9f, n0, .25f);
    }
    if (c1 != c0) comp(2, 1.6f, c1, .28f);
    if (!solo) {
      if (!(q == 7 && b == 31))
        for (auto &n : tune) {
          const float m = K + n.n - (who == 1 ? 12 : 0), late = part && n.len >= 1 && r.chance(.4f) ? .16f * beat : 0;
          if (late > 0 || (n.s > 0 && n.len > 1.6f && r.chance(.5f))) wind(who, W(n.s) + late - .085f, .08f, m - 1, .5f, who ? .15f : -.12f);
          wind(who, W(n.s) + .015f + late, n.len * beat * .96f - late, m, .80f * (n.s == floorf(n.s) ? 1 : .88f), who ? .15f : -.12f);
        }
      else
        wind(who, W(0), beat * 3.6f, K + 24 + (who ? -12 : 0) + 12, .7f);
    }
    // the vibraphone fills the gaps, or takes a chorus
    if (solo) {
      Rng z(v * 131 + b);
      int k = z.i(4);
      for (float x = z.chance(.3f) ? .5f : 0; x < 4; x += z.chance(.75f) ? .5f : 1) {
        const C *c = x < 2 ? c0 : c1;
        k = std::max(0, std::min(7, k + (z.chance(.55f) ? 1 : -1) * (1 + (z.chance(.2f) ? 1 : 0))));
        float m = K + 12 + c->t[k % 4] + 12 * (k / 4);
        vibes(W(x), beat * .8f, m, .5f * z.r(.7f, 1), .2f);
      }
    } else if (q == 3 || q == 7) {
      for (int i = 0; i < 4; i++) vibes(W(2 + i * .5f), beat, K + 24 + c1->t[i], .26f, .35f);
    }
  }
  static float low(float m) {
    while (m > 46) m -= 12;
    while (m < 31) m += 12;
    return m;
  }

  // ---- CHATTER: a host who knows everything, callers who know better ----
  void chatter(int v, int b) {
    static const char *HOST[] = {"y'ou ar 'on DU 'Er, 'ei Em s'evUn s'evUnti",
                                 "l'et mi t'el yu s'UmTIN UbaUt p'IjUnz",
                                 "n'obUdi p'arks In DIs t'aun, DeI jUst g'iv Up",
                                 "aI h'Ad U b'eigUl t'udei, 'End aI w'ept",
                                 "DU br'IJ Iz k'lozd, DU t'UnUl Iz k'lozd, st'ei h'oum",
                                 "w'Uts yOr p'oint, k'OlUr, w'i hAv ten s'ekUndz",
                                 "DU r'ent Iz t'u h'ai, 'End so Iz mai s'IstUr",
                                 "aI sei: m'or hidrUnts, l'es bUroukrUsi",
                                 "k'Olz! aI w'ont k'Olz! nU wUn Iz l'IsUnIN"},
                      *CALL[] = {"h'ai, l'oN taim l'IsUnUr, f'Rst taim k'OlUr",
                                 "D'e tuk mai k'ar, 'End D'en Dei tuk mai sp'at",
                                 "d'id yu s'i DU g'ai 'on DU skeitbOrd, UnbEl'ivUbUl",
                                 "D'er Iz st'im k'UmIN 'aut Ov mai str'it",
                                 "aI w'Ont mai m'UNi b'Ak frUm DU h'at d'Og m'An",
                                 "'Its DU sk'eitUrz, 'Its Olweiz DU sk'eitUrz",
                                 "'ei, aI d'raiv U k'Ab, d'ont t'Ok t'u mi UbaUt tr'AfIk",
                                 "h'Elou? 'Am aI 'on? h'Elou?"};
    const float L_ = 3.2f;
    const int n = b + v * 30;
    const bool caller = b % 3 == 1;
    if (b == 0) {
      jingle(ST_CHATTER, .1f);
      say(2.1f, "C'AtUr s'evUn s'evUnti", {118, .96f, 1, .03f, 1.4f}, .9f);
      return;
    }
    if (caller) {
      Rng z(n * 7 + 1);
      float f = z.chance(.5f) ? z.r(190, 260) : z.r(105, 160);
      hit(D_RIM, .05f, .25f);
      say(.25f, CALL[(n / 3) % 8], {f, f > 180 ? 1.16f : .97f + z.r(-.05f, .08f), 1.08f, .08f, 1.7f}, .72f);
    } else
      say(.1f, HOST[(n * 5 + b / 3) % 9], {112, .94f, 1.12f, .03f, 1.6f}, .95f);
    if (b % 6 == 5)
      for (int i = 0; i < 5; i++) vox(L_ - 1.3f + i * .17f, .10f, 48 - i, .5f, "ha", .95f);  // he laughs at his own jokes
  }

  // ---- between the tunes ----
  // The station's four notes, sung in three parts.
  void jingle(int st, float t) {
    static const float N[ST_N][5] = {{}, {0, 3, 5, 7, 12}, {0, 7, 5, 9, 12}, {0, 4, 7, 4, 12}, {0, 3, 8, 7, 12}, {0, 2, 7, 11, 14}, {0, 5, 4, 7, 5}, {}};
    static const char *V[5] = {"da", "la", "wi", "du", "ya"};
    const float *n = N[st], g = st == ST_BLUE ? .34f : .20f;
    for (int i = 0; i < 5; i++) {
      float d = i == 4 ? g * 4 : g * .95f, b = (st == ST_BLUE ? 53 : 57) + n[i];
      for (float iv : {0.f, i & 1 ? 3.f : 4.f, 7.f}) vox(t + i * g, d, b + iv, .55f, V[i], iv > 0 ? 1.12f : 1, -.4f + iv * .11f, .06f);
      bell_(t + i * g, b + 24, .16f);
    }
  }
  void bell_(float t, float m, float v) {
    Out o = out(TR_LEAD, t, 1.1f, v, .1f);
    partial(o, hzOf(m), 4, .6f, .2f, .9f);
    partial(o, hzOf(m) * 2.76f, 9, .3f, .2f, .9f);
    partial(o, hzOf(m) * 5.4f, 16, .16f, .2f, .9f);
  }
  void talk(int st, int v, int b) {
    static const char *W1[ST_N][3] = {
        {},
        {"y'ou, D'Is Iz kr'eit n'ainti TR'i", "kr'eit d'IgIN, Ol n'ait l'ON, 'ou y'e:", "n'ainti TR'i s'evUn, k'ip It sp'InIN"},
        {"m'IrUrb'Ol! n'ainti n'ain w'Un!", "DU l'aits Ar 'on, 'End yu Ar d'AnsIN", "st'ei 'on DU fl'or, wIT m'IrUrb'Ol"},
        {"g'UtUr r'eidio! t'Rn It 'Up!", "l'aud, f'Ast, 'End 'aut Ov t'un, g'UtUr r'eidio", "w'an 'ou w'Un, kOl y'or m'Um"},
        {"l'a k'ande:la! n'ob'enta i s'iete tr'es!", "k'e k'alor, k'e s'abor, l'a k'ande:la", "p'ara t'oda la s'iud'ad, l'a k'ande:la"},
        {"D'Is Iz DU bl'u 'aur", "It Iz l'eit, 'End yu Ar st'Il Uw'eik", "'eiti 'eit f'aiv, bl'u 'aur"},
        {"w'i Ar b'Ak In U m'omUnt", "DU w'eDUr, r'ein, m'eibi", "s'evUn s'evUnti, C'AtUr"},
        {}};
    static const Mouth::Voice VO[ST_N] = {{},
                                          {112, .95f, 1.05f, .05f, 1.7f},
                                          {248, 1.17f, 1.12f, .05f, 1.9f},
                                          {168, 1.02f, 1.3f, .14f, 2.0f},
                                          {128, .96f, 1.18f, .04f, 2.0f},
                                          {164, 1.12f, .76f, .16f, .8f},
                                          {112, .94f, 1.12f, .03f, 1.6f},
                                          {}};
    const int n = form(st, v).brk;
    const float bl = barLen(st, v);
    static const float LEAD[ST_N] = {0, .3f, .3f, .2f, .2f, .9f, .1f, 0};
    // a bed of drums and bass under the voice
    if (st == ST_CRATE) {
      K = 38;
      sw = .2f;
      line("x..x...x..x.....", D_KICK, .8f);
      line("....x.......x...", D_SNARE, .6f);
      line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
      for (auto &q : Riff{{0, 3, 0}, {3, 2, 0}, {7, 2, -2}, {10, 3, 3}}) bass(B_FINGER, T(q.s), q.len * S * .9f, K + q.n, .6f);
    }
    if (st == ST_MIRROR) {
      K = 45;
      for (int i = 0; i < 16; i += 4) kick(T((float)i), .8f);
      line("..x...x...x...x.", D_OPEN, .3f);
      for (int i = 0; i < 16; i += 2) bass(B_DISCO, T((float)i), S * 1.4f, K - 12 + (i & 2 ? 12 : 0) + (b & 1 ? 3 : 0), .6f);
    }
    if (st == ST_GUTTER) {
      K = 45;
      line("x.....x.x.x.....", D_KICK, .7f);
      line("....x.......x...", D_SNARE, .6f);
      line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
      for (int i = 0; i < 16; i += 2) power(T((float)i), S * 1.6f, K - (b & 1 ? 5 : 0), .5f, true);
    }
    if (st == ST_CANDELA) {
      K = 45;
      sw = 0;
      if (v & 1) {
        for (int i = 0; i < 16; i += 4) kick(T((float)i), .7f);
        line("...x..x....x..x.", D_SNARE, .45f);
      } else {
        line("....x.......x.x.", D_CONGA, .6f, -.3f);
        line("..x.x...x.x.x...", D_SHELL, .3f, .3f);
        bass(B_UPRIGHT, T(6), S * 5, 40, .8f);
        bass(B_UPRIGHT, T(12), S * 8, 33, .8f);
      }
    }
    if (st == ST_BLUE) {
      K = 38;
      const float beat = S * 4;
      for (int i = 0; i < 4; i++) hit(D_SWISH, i * beat, .25f, i & 1 ? .3f : -.3f, 1, beat);
      for (int i = 0; i < 4; i++)
        rhodes(i * .02f, beat * 3.6f, K + (float)(b & 1 ? (int[]){17, 20, 23, 26} : (int[]){15, 19, 22, 26})[i], .28f, -.3f + i * .2f);
      bass(B_UPRIGHT, 0, beat * 3, b & 1 ? 33 : 38, .7f);
    }
    const float d = n * bl;
    if (b == 0) {
      say(LEAD[st], W1[st][v % 3], VO[st], .95f);
      if (st != ST_BLUE) riser(0, std::min(1.4f, bl), .35f, true);
    }
    float jt = d - (st == ST_BLUE ? 3.4f : 2.3f), mid = st == ST_BLUE ? 99 : d * .42f;
    int jb = std::min(n - 1, (int)(jt / bl)), mb_ = (int)(mid / bl);
    if (b == jb) jingle(st, jt - jb * bl);
    if (b == mb_ && st != ST_CHATTER) say(mid - mb_ * bl, W1[st][(v + 1) % 3], VO[st], .8f);
  }

  // Writes bar b of version v and mixes it. Returns the number of stereo frames put into o.
  int bar(int st, int v, int b, std::vector<float> &o) {
    const Form f = form(st, v);
    const bool brk = b >= f.bars;
    const float bl = barLen(st, v);
    S = bl / 16;
    r = Rng((uint32_t)(st * 100003 + v * 1009 + b));
    nz = Hiss(r.next() | 1);
    kicks = 0;
    sweepTo = 9000;
    lift = 1;
    sw = 0;
    drums(st == ST_CRATE ? KIT_FUNK : st == ST_MIRROR ? KIT_CLUB : st == ST_GUTTER ? KIT_ROCK : st == ST_CANDELA ? (v & 1 ? KIT_DEM : KIT_LATIN) : KIT_JAZZ);
    if (brk)
      talk(st, v, b - f.bars);
    else
      switch (st) {
        case ST_CRATE:
          crate(v, b);
          break;
        case ST_MIRROR:
          mirror(v, b);
          break;
        case ST_GUTTER:
          gutter(v, b);
          break;
        case ST_CANDELA:
          if (v & 1)
            dembow(v, b);
          else
            salsa(v, b);
          break;
        case ST_BLUE:
          blue(v, b);
          break;
        default:
          chatter(v, b);
      }
    int n = (int)((b + 1) * (double)bl * SR) - (int)(b * (double)bl * SR);
    o.resize(n * 2);
    desk(st, v, brk, o.data(), n);
    shift(n);
    return n;
  }
  // The mixing desk: levels, effects and the broadcast compressor of each station.
  void desk(int st, int v, bool brk, float *o, int n) {
    struct Lv {
      float t[TRACKS], room, size, keep, damp, trim, wide;
    };  // trim: so that every station seems equally loud (measured, -15.5 LUFS). wide: how much is added to the difference between left and right
    static const Lv LV[ST_N] = {{},
                                {{.62f, .62f, .60f, .50f, .55f, .62f}, .16f, .5f, .55f, .5f, 1.0f, 1.6f},
                                {{.60f, .52f, .52f, .42f, .60f, .62f}, .24f, .8f, .72f, .4f, 1.09f, 1.3f},
                                {{.66f, .60f, .55f, .52f, .55f, .62f}, .14f, .6f, .62f, .45f, .78f, 0},
                                {{.62f, .72f, .60f, .5f, .55f, .62f}, .20f, .8f, .72f, .35f, 1.04f, 1.1f},
                                {{.60f, .66f, .62f, .5f, .74f, .55f}, .30f, 1, .80f, .45f, .96f, 1.3f},
                                {{.5f, .5f, .5f, .5f, .4f, 1.0f}, .05f, .4f, .4f, .6f, .93f, 0},
                                {}};
    const Lv &q = LV[st];
    verb.set(q.size, q.keep, q.damp);
    const float dl = 3 * S * SR;
    f3.set(11000, .7f);
    f4.set(11000, .7f);
    tilt[0].set(3400, .6f);
    tilt[1].set(3400, .6f);
    tilt[2].set(75, .7f);
    tilt[3].set(75, .7f);
    const bool swept = st == ST_MIRROR;
    float cut = swept ? sweepTo : 9000;
    int kk = 0;
    float kt = 99;
    for (int i = 0; i < n; i++) {
      float dr = L[TR_DRUM][i], dR = R[TR_DRUM][i], bs = (L[TR_BASS][i] + R[TR_BASS][i]) * .5f, kl = L[TR_KEYS][i], kr = R[TR_KEYS][i], gl = L[TR_GTR][i],
            gr = R[TR_GTR][i], ll = L[TR_LEAD][i], lr = R[TR_LEAD][i], vl = L[TR_VOX][i], vr = R[TR_VOX][i];
      float t = i / SR;
      kt += 1 / SR;
      while (kk < kicks && t >= kickT[kk]) {
        kt = 0;
        kk++;
      }
      float pump = 1 - (swept                       ? .62f
                        : st == ST_CRATE            ? .22f
                        : st == ST_CANDELA && v & 1 ? .35f
                                                    : 0) *
                           expf(-kt * (swept ? 7.5f : 12)) * std::min(1.f, kt * 300);
      lfo += 1 / SR;
      if (lfo > 1000) lfo -= 1000;
      if (st == ST_CRATE) {
        if (i % 32 == 0) {
          float w = .5f + .5f * osc(t / (S * 8));
          f1.set(520 + 1700 * w, 2.6f);
          f2.set(520 + 1700 * w, 2.6f);
        }
        gl = f1.bp(gl) * 2.2f + gl * .25f;
        gr = f2.bp(gr) * 2.2f + gr * .25f;
        dr = tanhf(dr * 1.7f) * .8f;
        dR = tanhf(dR * 1.7f) * .8f;
      }
      if (st == ST_GUTTER) {
        gl = ampL.run(gl, 15) * .52f;
        gr = ampR.run(gr, 15) * .52f;
      }
      if (swept || st == ST_BLUE) {
        float g = .35f + .45f * (.5f + .5f * osc(lfo * (st == ST_BLUE ? .11f : .31f)));
        for (int c = 0; c < 2; c++) {
          float &x = c ? kr : kl, y = x;
          for (float &a : ap[c]) {
            float z = y - g * a;
            float w = a + g * z;
            a = z;
            y = w;
          }
          x = x * .7f + y * .6f;
        }
      }  // a slow phaser on the electric piano
      dr *= q.t[TR_DRUM];
      dR *= q.t[TR_DRUM];
      bs *= q.t[TR_BASS];
      kl *= q.t[TR_KEYS];
      kr *= q.t[TR_KEYS];
      gl *= q.t[TR_GTR];
      gr *= q.t[TR_GTR];
      ll *= q.t[TR_LEAD];
      lr *= q.t[TR_LEAD];
      vl *= q.t[TR_VOX];
      vr *= q.t[TR_VOX];
      if (st == ST_CHATTER) {
        float x = tanhf((vl + vr) * .8f);
        if (i == 0) {
          f1.set(320, .8f);
          f2.set(3100, .8f);
        }
        x = f2.lp(f1.hp(x)) + .004f * nz() + .0012f * osc(lfo * 120);
        vl = vr = x;
      }
      float under = brk && st != ST_CHATTER ? .42f : 1, mu = pump * under, bl_ = bs * mu + kl * mu + gl * mu + ll * mu,
            br_ = bs * mu + kr * mu + gr * mu + lr * mu;
      if (swept) {
        if (i % 32 == 0) {
          f5.set(cut, 1.3f);
          f6.set(cut, 1.3f);
        }
        if (cut < 8800) {
          bl_ = f5.lp(bl_);
          br_ = f6.lp(br_);
        }
      }
      float send = (kl + kr + ll + lr) * .5f * mu + (vl + vr) * .6f + (dr + dR) * .16f + (gl + gr) * .12f * (st != ST_GUTTER), eL = echoL.get(dl),
            eR = echoR.get(dl);
      echoL.put((ll + vl) * .30f + eR * .34f);
      echoR.put((lr + vr) * .30f + eL * .34f);
      float ek = st == ST_GUTTER || st == ST_CHATTER ? .12f : .38f, wl = 0, wr = 0;
      verb.run(send * q.room, wl, wr);
      float x = dr + bl_ + vl + eL * ek + wl, y = dR + br_ + vr + eR * ek + wr;
      const float side = (x - y) * .5f * q.wide;
      x += side;
      y -= side;
      // broadcast sound: everything ridden to the same loudness, then a soft ceiling
      float e2 = (x * x + y * y) * .5f;
      rms += (e2 - rms) * (e2 > rms ? .00012f : .00003f);
      if (i % 32 == 0) {
        float want = clampf(.20f * lift / sqrtf(rms + 1e-5f), .30f, 3.2f);
        agc += (want - agc) * .004f;
      }
      x *= agc;
      y *= agc;
      x += .55f * tilt[0].hp(x) - .28f * tilt[2].lp(x);
      y += .55f * tilt[1].hp(y) - .28f * tilt[3].lp(y);
      float pk = std::max(fabsf(x), fabsf(y)) * lim;
      if (pk > .82f)
        lim *= 1 - .05f * std::min(1.f, pk - .82f);
      else
        lim += (1 - lim) * .0001f;
      o[i * 2] = tanhf(f3.lp(x * lim) * 1.05f) * .90f * q.trim;
      o[i * 2 + 1] = tanhf(f4.lp(y * lim) * 1.05f) * .90f * q.trim;
    }
  }
  // Where station st is at time t (seconds since the world began): which version of the tune, which bar and how far into it.
  static void tune(int st, double t, int &v, int &b, double &into) {
    double all = 0;
    for (int i = 0; i < 4; i++) {
      Form f = form(st, i);
      all += (f.bars + f.brk) * (double)barLen(st, i);
    }
    t = fmod(t, all * 3);
    if (t < 0) t += all * 3;
    v = 0;
    for (;;) {
      Form f = form(st, v);
      double d = (f.bars + f.brk) * (double)barLen(st, v);
      if (t < d) {
        b = (int)(t / barLen(st, v));
        into = t - b * (double)barLen(st, v);
        return;
      }
      t -= d;
      v++;
    }
  }
};
// ---- on the air --------------------------------------------------------------
// The studio works on its own thread and hands finished blocks over through a ring that needs no lock. Stations keep to the clock whether anybody listens or
// not, so coming back finds the tune further on.
struct Radio {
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
  bool pump() {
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
// ---- everything the ear needs to know ----------------------------------------
// ---- sound under the street ----------------------------------------------------
// What the ear knows about the place (filled in by 65_noise.inc once a picture), and the machinery on the audio thread that makes it: a long tiled echo, fans,
// lamps, a train with its rails, the state of his own head, and a band that watches the fight.
struct Cave {
  float on = 0, car = 0, tunnel = 0;  // on: the ears are down there. car: 1 in a shut train, small and dry. tunnel: how far into the hole he stands
  float vent = 0, ventPan = 0, lamp = 0, lampPan = 0, lampBad = 0;  // the nearest fan and tube; lampBad: how badly it flickers
  float train = 0, trainPan = 0, trainV = 0, trainDull = 0, wind = 0, windPan = 0;  // rolling stock: loudness, side, m/s; the air it pushes ahead of it
  float ride = 0;  // the car he stands in moves: loudness of the floor under him
  float heart = 0, muffle = 0;  // beats a second, 0 none. muffle: 1 just after a blast went off next to him
  float dread = 0, drip = 0, rats = 0;  // the dark end of the room tone; drops and squeaks a second
  int score = 0;                // 0 silence, 1 calm, 2 tension, 3 fight, 4 boss, 5 dead
  float heat = 0;               // 0..1 inside a score
  float volt = 0;               // 1 while the rail gun in his hands winds up
  float talk = 0;               // the loudspeaker is saying something: everything that hums steps back
};

struct Cellar {
  static constexpr float SR = 44100;
  enum { CH = 32, LN = 12, HALL = 8192, DELAY = 32768, VOX = 28, AP = 1024 };
  Hiss nz{4711};
  float uni() { return .5f + .5f * nz(); }
  float on = 0, car = 0;
  // ---- the room: twelve lines that feed each other. Tiles give back nearly everything, so it is long, but the highs die in the wet air
  float line[LN][HALL] = {}, lp[LN] = {}, at[LN] = {}, ap[4][AP] = {}, turn = 0, dc[2] = {};
  int w = 0, aw = 0;
  Svf mode[3], lowcut;
  void room(const float *send, float *l, float *r, int n, float tunnel) {
    static const float D[LN] = {1021, 1361, 1733, 2063, 2411, 2801, 3203, 3607, 4019, 4441, 4871, 5303};
    static const int A[4] = {113, 337, 199, 467};
    const float dry = car, t60 = lerpM(2.0f + 1.2f * tunnel, .20f, dry), size = lerpM(1, .22f, dry), damp_ = lerpM(.52f - .10f * tunnel, .40f, dry), gain = lerpM(1.05f + .35f * tunnel, .42f, dry);
    float keep[LN], step[LN];
    turn += n / SR * .17f;
    turn -= floorf(turn);
    for (int k = 0; k < LN; k++) {
      const float d = D[k] * size + 9 * osc(turn * (1 + (k & 3)) + k * .19f);
      if (at[k] == 0) at[k] = d;
      step[k] = clampf((d - at[k]) / n, -.25f, .25f);  // the room changes size when the doors close: glide, as a jump would click
      keep[k] = powf(10, -3 * D[k] * size / SR / t60);
    }
    mode[0].set(61, 7), mode[1].set(94, 6), mode[2].set(147, 5);
    lowcut.set(170, .6f);
    for (int i = 0; i < n; i++) {
      float x = send[i], y[LN], sum = 0;
      const float res = (mode[0].bp(x) + .8f * mode[1].bp(x) + .5f * mode[2].bp(x)) * (1 - dry);
      x = lowcut.hp(x) + x * .12f;
      for (int k = 0; k < 4; k++) {  // smear the start, so that a shot does not come back as twelve clicks
        const float d = ap[k][(aw - A[k]) & (AP - 1)], v = x - .62f * d;
        ap[k][aw & (AP - 1)] = v + 1e-18f;
        x = d + .62f * v;
      }
      aw++;
      for (int k = 0; k < LN; k++) {
        at[k] += step[k];
        const float p = w + HALL - at[k];
        const int a = (int)p;
        const float f = p - a, *h = line[k];
        y[k] = h[a & (HALL - 1)] + (h[(a + 1) & (HALL - 1)] - h[a & (HALL - 1)]) * f;
        lp[k] += (y[k] - lp[k]) * damp_;
        sum += lp[k];
      }
      sum *= 2.f / LN;
      for (int k = 0; k < LN; k++) line[k][w] = (lp[k] - sum) * keep[k] + x * (k % 3 == 1 ? -.3f : .3f) + 1e-18f;
      w = (w + 1) & (HALL - 1);
      l[i] += (y[0] - y[2] + y[4] - y[6] + y[8] + y[10]) * .5f * gain + res * .5f;
      r[i] += (y[1] - y[3] + y[5] + y[7] - y[9] + y[11]) * .5f * gain + res * .5f;
    }
  }

  // ---- what never stops
  Svf fv[6], fl[2], ft[7], fwi[3], fd[2];
  float vG = 0, vP = 0, lG = 0, lP = 0, lB = 0, tG = 0, tP = 0, tV = 0, tD = 0, wG = 0, wP = 0, rG = 0, dG = 0, mains = 0, blade = 0, gear = 0, gear2 = 0, flick = 1, flickT = 0, flow = 1, pinkL = 0, pinkR = 0,
        lfo[4] = {}, wheel = 0, sway = 0, tlp = 0, farT = 9, farE = 0, farP = 0, farD = 9, dripT = 1, ratT = 8, beatT = 0, joint[4] = {}, talk = 0;
  static float side(float p, bool left) { return left ? 1 - .75f * std::max(0.f, p) : 1 + .75f * std::min(0.f, p); }
  template <class M, class E>
  void beds(M &m, const Cave &b, int n, E &ease, float slow) {
    const float dt = n / SR, inv = 1.f / n;
    for (int k = 0; k < 4; k++) {
      static const float q[] = {.041f, .093f, .27f, .61f};
      lfo[k] += q[k] * dt;
      lfo[k] -= floorf(lfo[k]);
    }
    const float v0 = ease(vG, b.vent, 2), l0 = ease(lG, b.lamp, 9), t0 = ease(tG, b.train, 5), w0 = ease(wG, b.wind, 3), r0 = ease(rG, b.ride, 3), d0 = ease(dG, b.dread, .8f);
    ease(vP, b.ventPan, 5), ease(lP, b.lampPan, 9), ease(lB, b.lampBad, 5), ease(tP, b.trainPan, 7), ease(tV, b.trainV, 5), ease(tD, b.trainDull, 5), ease(wP, b.windPan, 3);
    const float k0 = 1 - .58f * ease(talk, b.talk, b.talk > talk ? 9 : 2.5f), k1 = 1 - .58f * talk;
    fv[0].set(118, 1.4f), fv[1].set(290, .7f), fv[2].set(820, .6f), fv[3].set(126, 1.4f), fv[4].set(310, .7f), fv[5].set(790, .6f);
    fl[0].set(5200, 1.1f), fl[1].set(2380, 6);
    const float sp = tV, whine = 38 * sp + 30;
    ft[0].set(52 + sp * .9f, 1.6f), ft[1].set(130 + 3 * sp, 1), ft[2].set(420 + 14 * sp, .7f), ft[3].set(1500 + 40 * sp, .7f), ft[4].set(3900, 5), ft[5].set(75 + sp, 1.4f), ft[6].set(480 + 12 * sp, .6f);
    fwi[0].set(330 + 160 * osc(lfo[2]) + 260 * wG, 1.3f), fwi[1].set(760 + 260 * osc(lfo[1] + .3f) + 300 * wG, 3), fwi[2].set(180, .8f);
    fd[0].set(47 + 5 * osc(lfo[0]), 6), fd[1].set(70 + 9 * osc(lfo[1]), 7);
    // another line somewhere behind the wall
    farT -= dt;
    if (farT < 0) farT = 24 + 30 * uni(), farE = 1e-3f, farP = nz() * .7f, farD = 7 + 5 * uni();
    if (farE > 0 && (farE += dt / farD) >= 1) farE = 0;
    const float fg = farE > 0 ? powf(sinf(PI * farE), 1.5f) * .30f * (1 - car) : 0;
    // a tube that is dying: it goes out for moments and strikes again
    flickT -= dt;
    if (flickT < 0) flick = uni() < lB ? .06f + .5f * uni() : 1, flickT = .02f + .22f * uni() * uni();
    const float cut = 1 - .93f * sqrtf(sat(tD));
    for (int i = 0; i < n; i++) {
      const float u = (i + 1) * inv, a = nz(), c = nz();
      pinkL += (a - pinkL) * .10f, pinkR += (c - pinkR) * .10f;
      float L = 0, R = 0, S = 0;
      if (vG > 0) {
        blade += 29.1f / SR;
        blade -= floorf(blade);
        const float g = (v0 + (vG - v0) * u) * .42f, tone = (osc(blade * 2) * .5f + osc(blade * 4 + .2f) * .22f + osc(blade * 6) * .1f) * .10f, wob = .86f + .14f * osc(blade);
        const float x = (fv[0].bp(pinkL) * 2.6f + fv[1].bp(pinkL) * 1.9f + fv[2].bp(a) * .15f) * wob + tone, y = (fv[3].bp(pinkR) * 2.6f + fv[4].bp(pinkR) * 1.9f + fv[5].bp(c) * .15f) * wob + tone;
        L += x * g * side(vP * .6f, true), R += y * g * side(vP * .6f, false);
      }
      if (lG > 0) {
        mains += 60 / SR;
        mains -= floorf(mains);
        const float q = osc(mains * 2), x = (q * .28f + osc(mains * 4 + .1f) * .20f + osc(mains * 6 + .3f) * .16f + osc(mains * 14) * .07f + (fl[0].bp(c) * .5f + fl[1].bp(c) * .4f) * (q > 0 ? q : 0)) * (flow += (flick - flow) * .006f) * (l0 + (lG - l0) * u);
        L += x * side(lP, true), R += x * side(lP, false), S += x * .12f;
      }
      if (dG > 0) {  // the building breathes
        const float x = (fd[0].bp(pinkL) * 5 + fd[1].bp(pinkR) * 4) * (d0 + (dG - d0) * u) * .5f;
        L += x, R += x * .92f;
      }
      if (fg > 0) {
        const float x = (fv[2].s1 * .0f + ft[5].bp(pinkL + pinkR) * 3) * fg;
        L += x * side(farP, true), R += x * side(farP, false), S += x * .5f;
      }
      if (tG > 0) {
        gear += whine / SR, gear2 += whine * 2.37f / SR;
        gear -= floorf(gear), gear2 -= floorf(gear2);
        wheel += sp / 2.7f / SR;
        wheel -= floorf(wheel);
        const float am = 1 + .25f * osc(wheel) + .2f * osc(wheel * 2.f + .3f);
        float x = (ft[0].bp(pinkL) * 7 + ft[1].bp(pinkL) * 4.4f) * am + ft[2].bp(a) * .55f * am + ft[3].bp(c) * .25f * sat(sp / 14) + (osc(gear * 4 + .1f * osc(gear2)) * .5f + osc(gear2 * 7) * .3f) * .13f * sat(sp / 6) +
                  ft[4].bp(a) * .20f * sat(sp / 20) * (.5f + .5f * osc(lfo[3] * 3));
        x = tanhf(x * 1.3f) * (t0 + (tG - t0) * u) * .40f;
        tlp += (x - tlp) * cut;
        L += tlp * side(tP, true), R += tlp * side(tP, false), S += tlp * .35f;
      }
      if (rG > 0) {  // the floor of the car
        const float g = (r0 + (rG - r0) * u) * .75f, x = (ft[0].bp(pinkL) * (tG > 0 ? 0 : 1) + ft[5].bp(pinkR)) * 6 + ft[6].bp(a) * .30f;
        gear += whine / SR * (tG > 0 ? 0 : 1), gear -= floorf(gear);
        const float z = (osc(gear * 4) * .5f + osc(gear * 9 + .2f) * .2f) * .05f * sat(sp / 5);
        L += (x + z + ft[3].bp(c) * .10f) * g, R += (x * .94f + z + ft[2].bp(c) * .16f) * g;
      }
      if (wG > 0) {
        const float x = (fwi[0].bp(a) * 1.1f + fwi[1].bp(c) * .55f + fwi[2].bp(pinkL) * 2.4f) * (w0 + (wG - w0) * u);
        L += x * side(wP * .6f, true), R += x * side(wP * .6f, false), S += x * .2f;
      }
      const float hush_ = k0 + (k1 - k0) * u;
      m.wl[i] += L * hush_, m.wr[i] += R * hush_, m.send[i] += S * hush_;
    }
    // things that happen now and then
    dripT -= dt * b.drip;
    if (dripT < 0) dripT = -logf(std::max(1e-3f, uni())) + .15f, m.spawn(SX_DRIP, .05f + .16f * uni() * uni(), nz() * .8f, (.75f + .5f * uni()) * slow, 0, -1, .25f * uni(), false, .8f);
    ratT -= dt * b.rats;
    if (ratT < 0) ratT = 1 + 2 * uni(), m.spawn(SX_RAT, .06f + .10f * uni(), nz() * .8f, (.9f + .25f * uni()) * slow, 0, -1, .2f, false, .35f);
    if (b.heart > 0) {
      beatT -= dt * b.heart;
      if (beatT < 0) beatT += 1, m.spawn(SX_HEART, .30f + .35f * sat(b.heart - 1), 0, slow, 0, -1, 0, true, 0);
    } else
      beatT = .2f;
    // rails come in lengths of 12 m; a car has a truck at each end, so they knock in pairs
    if (sp > .4f && std::max(tG, rG) > .02f)
      for (int k = 0; k < 4; k++) {
        joint[k] += sp * dt;
        if (joint[k] > 11.9f) {
          joint[k] -= 11.9f;
          const float g = rG > .05f ? rG * 1.15f : tG * .75f;
          m.spawn(SX_RAILJOINT, g * (k & 1 ? .8f : 1) * (k > 1 ? .55f : 1) * (.45f + .55f * sat(sp / 16)), rG > .05f ? (k > 1 ? .3f : -.2f) : tP, (.92f + .1f * uni()) * slow, 0, -1, rG > .05f ? .12f : tD, false, .3f);
        }
      }
    else
      joint[0] = 11, joint[1] = 8.9f, joint[2] = 4, joint[3] = 1.9f;
  }

  // ---- the band. It counts in sixteenths and changes its mind on the bar line
  struct Hitv {
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, l = 0, r = 0, send = 0;
  } hv[VOX];
  std::vector<float> dl = std::vector<float>(DELAY, 0.f);
  uint32_t dwr = 0;
  int bar = 0, tick = 0, score = 0, want = 0, held = 0, soft = 0;
  float left = 0, gD = 0, gB = 0, gP = 0, gM = 0, cutD = 1, dlpL = 0, dlpR = 0, bassPh = 0, bassPh2 = 0, subPh = 0, bassHz = 41.2f, bassTo = 41.2f, bassE = 0, bassA = 0, acc = 0, padPh[8] = {}, pump = 0, fb = 0, fbLp = 0,
        slowT = 1, heat = 0, padAt = 1, padTo = 1;
  Svf fb1, fb2, fp[2], fdL, fdR;
  void strike(const std::vector<Wave> &kit, int k, float vol, float pan = 0, float pitch = 1, float send = 0, int wait = 0) {
    if (k >= (int)kit.size() || vol < .004f) return;
    Hitv *b = &hv[0];
    float best = 1e9f;
    for (auto &v : hv) {
      const float q = v.d ? v.n - v.pos : -1;
      if (q < best) best = q, b = &v;
    }
    *b = {kit[k].data(), (int)kit[k].size() - 1, wait, 0, pitch, vol * (pan > 0 ? 1 - .7f * pan : 1), vol * (pan < 0 ? 1 + .7f * pan : 1), send};
  }
  static float semi(float n) { return powf(2, n / 12); }
  void sixteenth(const std::vector<Wave> &kit) {
    static const int ROOT[8] = {0, 0, 0, 1, 0, 0, 3, 1};  // E for two bars and a bar that leans
    const int s = tick, b8 = bar & 7, root = score == 4 ? (bar & 2 ? 1 : 0) : ROOT[b8];
    const bool turn4 = (bar & 3) == 3;
    const float hum = .92f + .12f * uni();
    auto in = [&](const char *p) { return p[s] == '.' ? 0.f : p[s] == 'o' ? .45f : p[s] == 'x' ? .75f : 1.f; };
    if (score == 1) {
      if (s == 0 && !(bar & 1)) strike(kit, KT_SUB, .20f, 0, semi((float)root), .1f);
      if (s == 0 || s == 11) strike(kit, KT_KICK, s ? .10f : .17f, 0, .8f, .2f);
      if (uni() < .05f) strike(kit, uni() < .5f ? KT_PIPE : KT_ANVIL, .05f + .05f * uni(), nz() * .8f, .5f + .5f * uni(), .9f);
      if (s == 6 && bar % 4 == 2) strike(kit, KT_STAB, .11f, -.4f, .5f, 1);
      if (s == 8 && uni() < .6f) strike(kit, KT_GHOST, .10f, .3f, .7f, .7f);
      if (s % 4 == 2) strike(kit, KT_HAT, .035f * hum, .25f, .8f, .4f);
    } else if (score == 2) {
      strike(kit, KT_HAT, (s % 4 == 0 ? .11f : s % 2 ? .055f : .08f) * hum, .2f * nz(), 1 + .05f * nz());
      if (in(turn4 ? "K.....K...K...K." : "K.........K.....") > 0) strike(kit, KT_KICK, .42f);
      if (in("......o..o.....o") > 0) strike(kit, KT_GHOST, .16f * hum, -.2f, 1, .3f);
      if (s == 12 && bar & 1) strike(kit, KT_PIPE, .16f, .5f, .8f, .8f);
      if (s == 4 && b8 == 5) strike(kit, KT_ANVIL, .14f, -.6f, .7f, .9f);
      if (s == 0 && b8 == 0) strike(kit, KT_CHOIR, .10f, 0, .5f, .8f);
      if (s == 0 && b8 == 6) strike(kit, KT_RISE, .10f + .10f * heat, 0, 1, .3f);
    } else if (score == 3) {
      static const char *KK[5] = {"K..x..K...x.K...", "K.x...K..K....x.", "K..K..x...K.x...", "K.x..xK...K..x.K", "K..K..K...x....."}, *SS[5] = {"....S..o.o..S..o", "....S..o.o..S.o.", "....S..o....S.oS", "..o.S..o.o..S.o.", "....S.oSo.SoSxSS"};
      const int p = turn4 ? 4 : (bar * 5 + bar / 4) % 4;
      const float k = in(KK[p]), q = in(SS[p]);
      if (k > 0) strike(kit, KT_KICK, .40f * k), pump = std::max(pump, k);
      if (q > .5f) strike(kit, KT_SNARE + (bar & 1), .58f * q * hum, .05f, 1, .12f);
      if (q > 0 && q < .5f) strike(kit, KT_GHOST, .26f * hum, -.1f, 1.05f, .1f);
      strike(kit, KT_HAT, (s % 2 ? .13f : .21f) * hum, .3f, 1.05f + .04f * nz());
      if (s % 8 == 6) strike(kit, KT_OPEN, .24f, .3f);
      if (s == 0 && (bar & 7) == 0) strike(kit, KT_CRASH, .34f, -.2f, 1, .2f);
      if (heat > .45f || b8 > 3) {
        const float g = in(bar & 1 ? "x..x..x...x.x.xx" : "K..x..x..x..x...");
        if (g > 0) strike(kit, s % 6 ? KT_CHUG : KT_CHUG5, .44f * g, s & 4 ? .45f : -.45f, semi((float)(root + (s > 11 && turn4 ? 6 : 0))));
      }
      if (s == 0 && b8 == 6) strike(kit, KT_RING, .28f, -.3f, semi((float)root), .2f);
      if (s == 10 && (bar & 3) == 1) strike(kit, KT_STAB, .22f, .4f, 1, .8f);
      if (heat > .7f && s % 8 == 4) strike(kit, KT_ANVIL, .20f, s > 8 ? .6f : -.6f, .9f, .4f);
      if (s == 0 && b8 == 7) strike(kit, KT_SIREN, .12f + .08f * heat, .2f, 1, .3f);
    } else if (score == 4) {
      const float k = in(turn4 ? "K..K..K.K.K.K.K." : "K.....K..KK....."), t = in(turn4 ? "........o.o.xxKK" : "...o........o..o");
      if (k > 0) strike(kit, KT_KICK2, .46f * k), pump = 1;
      if (s == 8) strike(kit, KT_SNARE, .60f, 0, .74f, .5f), strike(kit, KT_ANVIL, .34f, .2f, .62f, .5f);
      if (t > 0) strike(kit, KT_TOM, .42f * t, s & 1 ? .5f : -.5f, .8f + .03f * s, .2f);
      strike(kit, KT_HAT, (s % 4 == 2 ? .16f : .07f) * hum, .3f, .9f);
      const float g = in(bar & 1 ? "K..xx..x..K.x.x." : "K.xx..x.K.xx..x.");
      if (g > 0) strike(kit, s % 8 ? KT_CHUG : KT_CHUG5, .42f * g, -.5f, semi(root - 5.f)), strike(kit, KT_CHUG, .34f * g, .5f, semi(root - 4.95f), 0, 300);
      if (s == 0 && !(bar & 1)) strike(kit, KT_CHOIR, .24f, 0, semi((float)root), .6f), strike(kit, KT_CRASH, .30f, .2f, .8f, .2f), strike(kit, KT_SUB, .30f, 0, semi((float)root));
      if (s == 0 && (bar & 3) == 2) strike(kit, KT_SIREN, .2f, -.3f, .75f, .4f);
    } else if (score == 5) {
      if (s == 0 && !(bar & 1)) strike(kit, KT_SUB, .30f, 0, .84f, .2f);
      if (s == 0 && (bar & 3) == 1) strike(kit, KT_CHOIR, .11f, .1f, .42f, 1);
    }
    // the bass: a dirty saw with a sub under it
    static const char *BP[6] = {"", "................", "0.0.0.0.0.0.0.0.", "00.0.03.00.0.6.5", "0..0..0...1.1.1.", ""};
    const int bs = score < 6 ? score : 0;
    if (bs >= 2 && bs <= 4) {
      const char c = BP[bs][s];
      if (c != '.') {
        const bool up = bs == 3 && (bar & 3) == 2 && s >= 8;
        bassTo = 41.2f * semi((float)(root + (c - '0') + (up ? 12 : 0))) * (bs == 4 ? .749f : 1);
        if (uni() < .75f) bassHz = bassTo;  // the others slide
        bassE = 1, acc = s % 4 == 0 ? 1.f : .7f;
      }
    }
    if (++tick >= 16) {
      tick = 0;
      bar++;
    }
  }
  void play(const std::vector<Wave> *kit, const Cave &b, bool allowed, int n, float duck, float slow, float *l, float *r, float *send) {
    const float dt = n / SR;
    const int now = allowed && kit ? b.score : 0;
    if (now != want) want = now, held = 0;
    const bool rush = want >= 4 || (want == 3 && score < 3) || (want && !score) || !want;  // some news cannot wait for the bar line
    if (want != score && (rush || tick == 0)) {
      if (want > score && want >= 3 && kit) strike(*kit, KT_CRASH, .4f, 0, want == 4 ? .7f : 1, .3f), strike(*kit, KT_SUB, .5f);
      if (rush && want) tick = 0, left = 0, bar = 0;
      score = want;
    }
    heat += (b.heat - heat) * (1 - expf(-dt * .8f));
    static const float D[6] = {0, 1, 1, 1, 1, .8f}, B[6] = {0, 0, .30f, .55f, .60f, 0}, P[6] = {0, .16f, .15f, .05f, .10f, .16f};
    const float kd = 1 - expf(-dt * (score ? 7.f : 1.6f)), kb = 1 - expf(-dt * (score ? 4.f : 1.6f));
    const float d0 = gD, b0 = gB, p0 = gP;
    gD += (D[score] - gD) * kd, gB += (B[score] - gB) * kb, gP += (P[score] - gP) * (1 - expf(-dt * 1.2f));
    if (gD < 1e-4f && gB < 1e-4f && gP < 1e-4f) return;
    slowT += (slow * (score == 5 ? .8f : 1) - slowT) * (1 - expf(-dt * 5));
    if (score && kit) {
      left -= n * slowT;
      while (left <= 0) left += SR * 60 / 138 / 4 * (tick & 1 ? .94f : 1.06f), sixteenth(*kit);  // a little swing
    }
    pump *= expf(-dt * 9);
    // calm and dead hear the drums through a wall
    const float open = score == 1 ? .10f : score == 2 ? .35f + .3f * heat : score == 5 ? .06f : 1;
    cutD += (open - cutD) * (1 - expf(-dt * 2.5f));
    const float a = cutD > .97f ? 1 : 1 - expf(-TAU * 13000 * cutD * cutD / SR - .02f), bright = score == 4 ? 1.f : .45f + .55f * heat;
    fb1.set(clampf((score == 2 ? 300 : 620) + (420 + 2600 * bright) * bassE * bassE * acc, 60, 9000), 2.6f);
    fb2.set(170, .8f);
    fp[0].set(420 + 260 * osc(lfo[1]) + 500 * heat, 1.1f), fp[1].set(460 + 260 * osc(lfo[1] + .3f) + 500 * heat, 1.1f);
    static const float PN[8] = {82.4f, 82.9f, 123.5f, 123.1f, 87.3f, 87.0f, 164.8f, 165.5f};
    const float back = .75f * SR * 60 / 138, mg = duck * duck * .56f * (1 - .62f * talk);  // guns first, and words
    static const float LEAN[8] = {0, 0, -2, 1, 0, 0, 3, 1};
    padTo = score == 5 ? .75f : semi(score == 4 ? (bar & 2 ? 1.f : 0.f) : LEAN[bar >> 1 & 7]);
    padAt += (padTo - padAt) * (1 - expf(-dt * 3));
    for (int i = 0; i < n; i++) {
      const float u = (i + 1.f) / n;
      float L = 0, R = 0, S = 0;
      for (auto &q : hv)
        if (q.d) {
          if (q.wait > 0) {
            q.wait--;
            continue;
          }
          const int p = (int)q.pos;
          if (p >= q.n) {
            q.d = nullptr;
            continue;
          }
          const float f = q.pos - p, x = q.d[p] + (q.d[p + 1] - q.d[p]) * f;
          q.pos += q.step * slowT;
          L += x * q.l, R += x * q.r, S += x * (q.l + q.r) * .5f * q.send;
        }
      const float gd = d0 + (gD - d0) * u;
      L *= gd, R *= gd;
      dlpL += (L - dlpL) * a, dlpR += (R - dlpR) * a;
      L = dlpL, R = dlpR;
      if (gB > 1e-4f) {
        bassHz += (bassTo - bassHz) * .0011f;
        bassE *= .99990f;
        bassPh += bassHz * slowT / SR, bassPh2 += bassHz * 1.007f * slowT / SR, subPh += bassHz * slowT / SR;
        bassPh -= floorf(bassPh), bassPh2 -= floorf(bassPh2), subPh -= floorf(subPh);
        const float saw = (bassPh + bassPh2 - 1), x = tanhf((fb1.lp(tanhf(saw * 1.6f)) * 2.4f)) * .74f + osc(subPh) * .30f;
        const float y = x * bassE * (1 - .55f * pump) * (b0 + (gB - b0) * u) * acc;
        L += y, R += y;
      }
      if (gP > 1e-4f) {
        float x = 0, y = 0;
        for (int k = 0; k < 8; k++) {
          padPh[k] += PN[k] * padAt * slowT / SR;
          padPh[k] -= floorf(padPh[k]);
          (k & 1 ? y : x) += padPh[k] - .5f;
        }
        const float g = (p0 + (gP - p0) * u) * (1 - .5f * pump);
        L += fp[0].lp(x) * g, R += fp[1].lp(y) * g;
      }
      const uint32_t rd = dwr - (uint32_t)back;
      const float e = dl[rd & (DELAY - 1)], e2 = dl[(rd - 5273) & (DELAY - 1)];
      fbLp += (e - fbLp) * .28f;
      dl[dwr++ & (DELAY - 1)] = S + fbLp * .52f + 1e-18f;
      L += e * .8f + e2 * .3f, R += e2 * .7f + e * .3f;
      L = tanhf(L * 1.25f), R = tanhf(R * 1.25f);
      l[i] += L * mg * .56f, r[i] += R * mg * .56f;
      send[i] += (L + R) * .5f * mg * .03f;
    }
  }
  // Keep the brief loss of clarity after a blast. Let the room return naturally.
  float mu = 0, ml[4] = {};
  void head(const Cave &b, float *l, float *r, int n) {
    const float dt = n / SR;
    mu += (b.muffle - mu) * (1 - expf(-dt * (b.muffle > mu ? 60 : 3)));
    if (mu < .004f) return;
    const float a = 1 - expf(-TAU * 16000 * powf(.035f, sqrtf(mu)) / SR), g = 1 - .35f * mu;
    for (int i = 0; i < n; i++) {
      ml[0] += (l[i] - ml[0]) * a, ml[1] += (ml[0] - ml[1]) * a, ml[2] += (r[i] - ml[2]) * a, ml[3] += (ml[2] - ml[3]) * a;
      const float k = std::min(1.f, mu * 5);
      l[i] = lerpM(l[i], ml[1], k) * g;
      r[i] = lerpM(r[i], ml[3], k) * g;
    }
  }
};
// Filled once a picture from the Snap on screen (45g_ears) and handed to the audio thread whole.
struct Scene {
  // on the board: speed over the ground, which ground, grinding, flying
  float roll = 0, grind = 0, grindMetal = 1, air = 0;
  int under = 0;
  // things that stand somewhere: loudness and side
  float hydrant = 0, hydrantPan = 0, fountain = 0, fountainPan = 0, steam = 0, steamPan = 0, boom = 0, boomPan = 0, works = 0, worksPan = 0, subway = 0,
        crowdPan = 0;
  struct Chat {
    uint32_t key = 0;
    bool high = false;
    float gain = 0, pan = 0;
  } chat[2];
  // the air: traffic hum, murmur, park, river, weather
  float hum = 1, crowd = 0, birds = 0, pigeons = 0, gulls = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, wet = 0, day = 1,
        core = 1;
  RideIn ride[7];
  SirenIn siren[3];
  float saw = 0, sawPan = 0, sawRev = 0, sawLoad = 0, jet = 0, jetPan = 0, jetDop = 1;  // the chain saw: loudness, side, throttle, how hard it cuts; the nearest rocket
  float rotor = 0, rotorPan = 0, rotorDop = 1, rotorNear = 0, fire = 0,
        firePan = 0;  // the police helicopter: loudness, side, doppler, 1 when it hangs right overhead; the nearest burning car
  float wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f;  // metres to the facades around the listener; how much of the sky line is closed
  float inside = 0, radio = 0, radioPan = 0, radioDull = 0,
        theme = 0;  // inside: 1 in a shut car. radio: how loud the car's set is from here. theme: the tape as music of the title, from no place at all
  float slow = 1, tape = 1, master = .85f;  // pitch of the world in slow motion, speed of the music
  Cave below;                              // and everything under the street
};
struct Post {
  Scene s[3];
  std::atomic<int> mid{1};
  int back = 0, front = 2;
  Scene &put() { return s[back]; }
  void send() { back = mid.exchange(back | 4, std::memory_order_acq_rel) & 3; }
  void silence() {  // A minimized window skips the frame that would normally mute the mixer.
    put() = Scene();
    put().master = 0;
    send();
  }
  const Scene &get() {
    if (mid.load(std::memory_order_relaxed) & 4) front = mid.exchange(front, std::memory_order_acq_rel) & 3;
    return s[front];
  }
};  // three copies: the writer and the reader each own one, the freshest waits in the middle

// ---- IFONE. The same 720 by 840 OS and 44.1 kHz drum machine as the standalone browser edition. ----
namespace IFone { static std::atomic<bool> audioReady{false}; }
static std::atomic<float> gLoud{1};  // the volume from the options, behind everything else
namespace IFone {
typedef double num;
typedef std::string Str;
typedef std::function<void()> Fn;
template <class T> using Vec = std::vector<T>;
template <class T> static inline int len(const Vec<T> &v) { return (int)v.size(); }
static inline int len(const Str &s) { return (int)s.size(); }
template <class T> static inline T cp(const T &v) { return v; }
template <class T> static inline void cut(Vec<T> &v, int i) { v.erase(v.begin() + i); }
template <class T> static inline void front(Vec<T> &v, const T &x) { v.insert(v.begin(), x); }
template <class T> static inline T &last(Vec<T> &v) { return v.back(); }
template <class T> static inline const T &last(const Vec<T> &v) { return v.back(); }
template <class T, class F> static inline void sortBy(Vec<T> &v, F key) {
  std::stable_sort(v.begin(), v.end(), [&](const T &a, const T &b) { return key(a) < key(b); });
}
static inline int idiv(int a, int b) { return a / b; }
static inline int imin(int a, int b) { return a < b ? a : b; }
static inline int imax(int a, int b) { return a > b ? a : b; }
static inline int ord(const Str &s, int i) { return (uint8_t)s[(size_t)i]; }
static inline Str chr(int c) { return Str(1, (char)c); }
static inline Str sub(const Str &s, int a, int n = 1 << 30) { return a >= (int)s.size() ? Str() : s.substr((size_t)a, (size_t)n); }
static inline int find(const Str &s, const Str &q, int from = 0) {
  size_t p = s.find(q, (size_t)from);
  return p == Str::npos ? -1 : (int)p;
}
static inline Str str(int n) { return std::to_string(n); }
static inline Str fix(num v, int d) {
  char b[64];
  snprintf(b, sizeof b, "%.*f", d, v);
  return b;
}
static inline Str lower(Str s) {
  for (char &c : s)
    if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
  return s;
}
static inline num numOf(const Str &s) { return strtod(s.c_str(), nullptr); }
// Phone saves also carry numbers as text inside Strip items. Validate them before clamps, casts or tempo scaling.
static inline num savedNumber(const Str &s) {
  // IFONE1 stores decimal numbers. Reject alternate bases accepted by just one host.
  if (s.find_first_not_of("0123456789+-.eE") != Str::npos) return 0;
  char *end = nullptr;
  const num value = strtod(s.c_str(), &end);
  return end == s.c_str() + s.size() && std::isfinite(value) ? value : 0;
}
static inline Str general(num v, int digits) {
  char b[64];
  snprintf(b, sizeof b, "%.*g", digits, v);
  return b;
}
static uint32_t gSeed = 0x2002;
static inline uint32_t bits(uint32_t a) {
  a = (a ^ (a >> 15)) * (a | 1u);
  a ^= a + (a ^ (a >> 7)) * (a | 61u);
  return a ^ (a >> 14);
}
static inline num rnd() { return bits(gSeed += 0x6D2B79F5u) / 4294967296.0; }
static inline num hash(int a, int b = 0, int c = 0) { return bits((uint32_t)a * 374761393u + (uint32_t)b * 668265263u + (uint32_t)c * 2246822519u + 0x6D2B79F5u) / 4294967296.0; }
static inline void seed(int s) { gSeed = (uint32_t)s; }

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
  int year = 2002, mon = 10, day = 1, wday = 2, hour = 12, min = 0, sec = 0;  // mon 1..12, wday 0 Sunday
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
};  // 0 avenue 1 street 2 Broadway 3 bridge 4 Jersey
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
// ============================================================================
//  SUBLEVEL's engine: eight analogue-style voices, a ping-pong echo, a room, a
//  pump, a DJ filter and a limiter, one sample at a time at 44100 Hz. Nothing is
//  sampled and nothing is allocated while it runs.
// ============================================================================
const num SR = 44100, DT = 1 / 44100.0;
enum { V_KICK = 0, V_SNARE, V_CLAP, V_HAT, V_OPEN, V_PERC, V_ACID, V_STAB };
const int ECHO_N = 65536, ROOM_N = 4096;
const int ROOM_LEN[] = {1559, 2063, 2539, 3181};  // echo-free lengths, primes
const int CHORD[] = {0, 3, 7, 10};
const num METAL[] = {205.3, 304.4, 369.6, 522.7, 540.0, 800.0};

const num TAU_ = 6.283185307179586, CEIL = .5;
static inline num clamp_(num v, num a, num b) { return v < a ? a : v > b ? b : v; }

struct Voice {
  num t = 9, vel = 0, a = 0, b = 0, z0 = 0, z1 = 0, z2 = 0, z3 = 0, f = 110, to = 110;
  num p[8] = {};
  bool on = false;
};
struct Blip {
  int id = -1;
  num t = 0, gain = 0;
};
struct Synth {
  Voice v[8];
  Blip blip[6];
  int step = -1, pat = 0, link = 0, left = 0, wp = 0;
  num seed = 1;
  int rp[4] = {};
  num duckT = 9, echoLen = 16000, limit = 1, lvl = 0, rpm = 0, rpmTo = 0, eng = 0, engTo = 0, engP = 0, engZ = 0, duck = 0, cut = .5, vol = .8, hpX = 0, hpY = 0, hqX = 0, hqY = 0;
  num fl0 = 0, fl1 = 0, fr0 = 0, fr1 = 0, dl = 0, dr = 0, g0 = 0, g1 = 0, g2 = 0, g3 = 0;
  num meter[8] = {};
  num gain[8] = {};
  float el[65536] = {}, er[65536] = {};
  float room[4][4096] = {};
  bool run = false;
};

static inline num hz(num midi) { return 440 * pow(2, (midi - 69) / 12); }
static inline num noise(Synth &y) {  // white, -1..1
  y.seed = fmod(y.seed * 16807, 2147483647);
  return y.seed / 1073741823.5 - 1;
}
static inline num saw(num p, num d) {  // p 0..1, d per sample; corners rounded off so that it does not ring
  num s = 2 * p - 1;
  if (p < d) {
    const num t = p / d;
    s -= t + t - t * t - 1;
  } else if (p > 1 - d) {
    const num t = (p - 1) / d;
    s -= t * t + t + t + 1;
  }
  return s;
}
static inline num sqr(num p) { return p < .5 ? 1 : -1; }
void synTrig(Synth &y, int t, num vel, num note, bool slide) {
  Voice &v = y.v[t];
  const bool tie = slide && v.on && v.t < .4;
  v.vel = vel;
  v.on = true;
  v.to = note;
  if (tie && t == V_ACID) return;  // a slide keeps the envelope and bends the pitch
  v.f = note;
  v.t = 0;
  if (t == V_KICK) {
    v.a = 0;
    y.duckT = 0;
  }
  if (t == V_SNARE) v.a = v.b = 0;
  if (t == V_HAT) y.v[V_OPEN].on = false;
}
// One sample of one voice.
num synVoice(Synth &y, int i, const Trk &k, num reso) {
  Voice &v = y.v[i];
  if (!v.on) return 0;
  const num t = v.t, up = pow(2, k.tune / 12);
  num o = 0;
  v.t += DT;
  if (i == V_KICK) {
    if (k.kit == 0) {
      const num f = 49 * up * (1 + 2.6 * exp(-t * 95) + .35 * exp(-t * 16)), e = exp(-t / (.07 + .62 * k.decay * k.decay + .1 * k.decay));
      v.a += f * DT;
      o = tanh(sin(v.a * TAU_) * (1.15 + k.tone * .9)) * e + (exp(-t * 700) * .5 + noise(y) * exp(-t * 420) * .25) * k.tone;
      if (e < .0005) v.on = false;
    } else {
      const num f = 50 * up * (1 + 4.4 * exp(-t * 48) + 3 * exp(-t * 240)), e = t < .022 ? 1 : exp(-(t - .022) / (.045 + .30 * k.decay));
      v.a += f * DT;
      o = tanh(sin(v.a * TAU_) * (1.5 + 2.4 * k.tone)) * e * .95 + noise(y) * exp(-t * 520) * (.15 + .5 * k.tone);
      if (e < .0005) v.on = false;
    }
  } else if (i == V_SNARE) {
    const num n = noise(y), hp = n - v.z0;
    v.z0 += (n - v.z0) * .22;
    if (k.kit == 0) {
      v.a += 178 * up * (1 + .35 * exp(-t * 70)) * DT;
      v.b += 331 * up * (1 + .2 * exp(-t * 70)) * DT;
      o = (sin(v.a * TAU_) * .62 + sin(v.b * TAU_) * .36) * exp(-t / .062) + hp * (.35 + .75 * k.tone) * exp(-t / (.03 + .20 * k.decay));
    } else {
      v.a += 192 * up * (1 + .9 * exp(-t * 62)) * DT;
      v.b += 286 * up * (1 + .5 * exp(-t * 80)) * DT;
      v.z1 += (hp - v.z1) * .62;
      o = tanh((sin(v.a * TAU_) * .85 + sin(v.b * TAU_) * .40) * 1.6) * .62 * exp(-t / .055) + v.z1 * (.55 + .75 * k.tone) * (exp(-t / (.045 + .18 * k.decay)) + .35 * exp(-t * 160));
    }
    if (t > .1 + 1.6 * k.decay) v.on = false;
  } else if (i == V_CLAP) {
    const num n = noise(y), f = 2 * sin(3.14159265 * fmin(.24, (k.kit == 0 ? 1050 : 1420) * up / SR)), q = .42;
    v.z0 += f * v.z1;
    const num h = n - v.z0 - q * v.z1;
    v.z1 += f * h;
    const num e = t < .034 ? exp(-fmod(t, .0113) * 260) : exp(-(t - .034) / (.03 + .24 * k.decay)) * .9;
    o = (v.z1 * 1.5 + h * .32 * k.tone) * e;
    if (t > .15 + 1.4 * k.decay) v.on = false;
  } else if (i == V_HAT || i == V_OPEN) {
    num m = 0;
    if (k.kit == 0)
      for (int j = 0; j < 6; j++) {
        v.p[j] += METAL[j] * up * DT;
        v.p[j] -= floor(v.p[j]);
        m += sqr(v.p[j]);
      }
    else {
      for (int j = 0; j < 6; j++) {
        v.p[j] += METAL[j] * 1.92 * up * DT;
        v.p[j] -= floor(v.p[j]);
      }
      m = sqr(v.p[0]) * sqr(v.p[3]) * 1.7 + sqr(v.p[1]) * sqr(v.p[4]) * 1.7 + sqr(v.p[5]) + noise(y) * 2.6;
    }
    // two high-passes in a row
    const num a = .30 + .32 * k.tone, h0 = m - v.z0;
    v.z0 += h0 * a;
    const num h1 = h0 - v.z1;
    v.z1 += h1 * a;
    const num d = i == V_HAT ? .010 + .075 * k.decay : .05 + .52 * k.decay, e = exp(-t / d);
    o = h1 * .38 * e;
    if (e < .0008) v.on = false;
  } else if (i == V_PERC) {
    if (k.kit == 0) {
      v.p[0] += 541 * up * DT;
      v.p[1] += 804 * up * DT;
      v.p[0] -= floor(v.p[0]);
      v.p[1] -= floor(v.p[1]);
      const num m = sqr(v.p[0]) + sqr(v.p[1]), f = 2 * sin(3.14159265 * 1700 * (.6 + .8 * k.tone) / SR);
      v.z0 += f * v.z1;
      v.z1 += f * (m - v.z0 - .7 * v.z1);
      const num e = .55 * exp(-t * 60) + .45 * exp(-t / (.03 + .32 * k.decay));
      o = v.z1 * .62 * e;
      if (e < .0008) v.on = false;
    } else {
      v.p[0] += 455 * up * DT;
      v.p[1] += 1667 * up * DT;
      const num e = exp(-t / (.006 + .05 * k.decay));
      o = tanh((sin(v.p[0] * TAU_) + sin(v.p[1] * TAU_) * (.6 + k.tone)) * 2.6) * e * .7;
      if (e < .0008) v.on = false;
    }
  } else if (i == V_ACID) {
    v.f += (v.to - v.f) * .0011;
    const num f = hz(v.f + k.tune), d = f * DT, acc = v.vel > 1.05 ? 1 : 0;
    v.a += d;
    v.a -= floor(v.a);
    num q = v.a + .5;
    q -= floor(q);
    const num x = k.kit == 0 ? saw(v.a, d) : (saw(v.a, d) - saw(q, d)) * .8;
    const num e = exp(-t / (.035 + .38 * k.decay * (acc > 0 ? .55 : 1))), c = 90 * pow(2, k.tone * 5.4 + e * (1.5 + 2.3 * k.tone + acc * 1.1)), g = 1 - exp(-6.2831853 * fmin(c, 11000) * DT);
    const num fb = tanh((x * .9 - v.z3 * (.4 + 3.5 * reso)) * 1.15);
    v.z0 += (fb - v.z0) * g;
    v.z1 += (v.z0 - v.z1) * g;
    v.z2 += (v.z1 - v.z2) * g;
    v.z3 += (v.z2 - v.z3) * g;
    const num attack = .004;
    const num gate = t < attack ? t / attack : exp(-fmax(0, t - .07) / (.05 + .35 * k.decay));
    o = tanh(v.z3 * (2.2 + 2.2 * reso + acc)) * gate * .85;
    if (t >= attack && gate < .0006) v.on = false;  // the first sample of the attack is silent too
  } else {
    num x = 0;
    for (int j = 0; j < 8; j++) {
      const num f = hz(v.to + k.tune + CHORD[j >> 1] + (j & 1 ? .07 : -.07)), d = f * DT;
      v.p[j] += d;
      v.p[j] -= floor(v.p[j]);
      x += k.kit == 0 ? saw(v.p[j], d) : sin(TAU_ * v.p[j] + sin(TAU_ * 2 * v.p[j]) * 2.2 * exp(-t * 9)) * .9;
    }
    x *= .16;
    const num e = exp(-t / (.03 + .55 * k.decay)), c = 180 * pow(2, k.tone * 4.4 + e * 2.1), g = 2 * sin(3.14159265 * fmin(c, 7000) / SR);
    v.z0 += g * v.z1;
    v.z1 += g * (x - v.z0 - .55 * v.z1);
    o = (v.z0 * .75 + v.z1 * .55) * (t < .003 ? t / .003 : e) * 1.9;
    if (e < .0006) v.on = false;
  }
  return o * v.vel;
}
// Interface and game sounds: each is a formula of the time since it began.
num synBlip(Synth &y, int id, num t) {
  const num n = noise(y);
  if (id == BL_TAP) return sin(TAU_ * 1250 * t) * exp(-t * 210) * .30;
  if (id == BL_BACK) return sin(TAU_ * (760 - 1700 * t) * t) * exp(-t * 90) * .28;
  if (id == BL_OPEN) return (sin(TAU_ * 523.25 * t) * exp(-t * 26) + sin(TAU_ * 783.99 * t) * exp(-t * 18) * (t > .045 ? 1 : 0)) * .18;
  if (id == BL_KEY) return (sin(TAU_ * 1900 * t) * .5 + n * .5) * exp(-t * 420) * .22;
  if (id == BL_SHUTTER) return n * (exp(-t * 190) + (t > .075 ? exp(-(t - .075) * 130) * .8 : 0)) * .5 + sin(TAU_ * 210 * t) * exp(-t * 80) * .3;
  if (id == BL_SENT) return (n * .22 + sin(TAU_ * (420 + 1500 * t) * t) * .3) * sin(fmin(1, t * 5) * 3.14159265) * .7;
  if (id == BL_MAIL) return (sin(TAU_ * 659.26 * t) * exp(-t * 13) + (t > .11 ? sin(TAU_ * 987.77 * (t - .11)) * exp(-(t - .11) * 9) : 0)) * .24;
  if (id == BL_EAT) return sin(TAU_ * (420 + 2600 * t) * t) * exp(-t * 26) * .4 + n * exp(-t * 160) * .2;
  if (id == BL_BITE) return (sin(TAU_ * 440 * t) + sin(TAU_ * 554.37 * t) * (t > .06 ? 1 : 0) + sin(TAU_ * 659.26 * t) * (t > .12 ? 1 : 0)) * exp(-t * 7) * .2 + n * exp(-t * 90) * .4;
  if (id == BL_DEAD) return (sin(TAU_ * (330 - 210 * t) * t) + sqr(fmod((165 - 90 * t) * t, 1)) * .3) * exp(-t * 4.5) * .38;
  if (id == BL_COIN) return (t < .07 ? sin(TAU_ * 987.77 * t) : sin(TAU_ * 1318.5 * t) * exp(-(t - .07) * 11)) * .22;
  if (id == BL_HIT) return n * exp(-t * 95) * .7 + sin(TAU_ * (140 - 260 * t) * t) * exp(-t * 28) * .6;
  if (id == BL_CRASH) return n * exp(-t * 16) * .55 * (.6 + .4 * sqr(fmod(t * 61, 1))) + sin(TAU_ * (95 - 60 * t) * t) * exp(-t * 14) * .7;
  if (id == BL_HORN) return tanh((sqr(fmod(t * 392, 1)) + sqr(fmod(t * 494, 1))) * .8) * (t < .3 ? fmin(1, t * 90) : exp(-(t - .3) * 60)) * .16;
  if (id == BL_THROW) return n * sin(fmin(1, t * 7) * 3.14159265) * exp(-t * 12) * .32;
  if (id == BL_WIN) {
    const int s = int(t / .105), q = s > 5 ? 5 : s;
    const num f = 392 * pow(2, (q == 0 ? 0 : q == 1 ? 4 : q == 2 ? 7 : q == 3 ? 12 : q == 4 ? 11 : 16) / 12.0), u = t - q * .105;
    return (sin(TAU_ * f * t) + sin(TAU_ * f * 2 * t) * .35) * exp(-u * (q == 5 ? 3.2 : 9)) * .24;
  }
  if (id == BL_FAIL) return (sin(TAU_ * (t < .18 ? 311.1 : 233.1) * t) + sin(TAU_ * (t < .18 ? 155.6 : 116.5) * t)) * exp(-(t < .18 ? t : t - .18) * 6) * .26;
  if (id == BL_BOOM) return tanh((n * exp(-t * 5.5) * 1.2 + sin(TAU_ * (62 - 22 * t) * t) * exp(-t * 4.5) * 1.6)) * .75;
  if (id == BL_UNLOCK) {
    num o = 0;
    for (int j = 0; j < 5; j++) {
      const num u = t - j * .05;
      if (u > 0) o += sin(TAU_ * 293.66 * pow(2, (j == 0 ? 0 : j == 1 ? 7 : j == 2 ? 12 : j == 3 ? 16 : 19) / 12.0) * u) * exp(-u * 3.4) * fmin(1, u * 200);
    }
    return o * .13;
  }
  if (id == BL_STRIP) return (sin(TAU_ * (520 + 240 * sin(t * 21)) * t) * .5 + sin(TAU_ * (780 - 240 * sin(t * 21)) * t) * .5) * exp(-t * 7) * .26;
  if (id == BL_SIREN) return tanh(sin(TAU_ * 760 * t + 34 * sin(t * 9.4)) * 1.6) * fmin(1, t * 14) * fmax(0, 1 - t * 1.25) * .10;
  return 0;
}
void synRender(Synth &y, const Song &s, float *l, float *r, int n) {
  if (s.playing && !y.run) {
    y.run = true;
    y.step = -1;
    y.left = 0;
    y.link = -1;
  }
  if (!s.playing && y.run) {
    y.run = false;
    y.step = -1;
  }
  const num beat = SR * 60 / clamp_(s.bpm, 40, 240) / 4;
  for (int i = 0; i < 8; i++) y.meter[i] *= .90;
  num peak = 0;
  for (int q = 0; q < n; q++) {
    if (y.run) {
      if (y.left <= 0) {
        y.step++;
        if (y.step >= STEPS || y.link < 0) {
          y.step = 0;
          y.link = y.link < 0 ? 0 : (y.link + 1) % imax(1, s.chainN);
          y.pat = s.follow ? s.chain[y.link] : s.cue;
        }
        y.left += int(beat * (y.step & 1 ? 1 - s.swing * .34 : 1 + s.swing * .34));
        for (int t = 0; t < TRACKS; t++) {
          const Step &c = s.pat[y.pat][t][y.step];
          if (c.vel > 0 && !s.trk[t].mute) synTrig(y, t, c.vel == 1 ? .48 : c.vel == 2 ? .82 : 1.12, t == V_ACID ? s.root + c.note : t == V_STAB ? s.root + 24 + c.note : 0, c.slide);
        }
      }
      y.left--;
    }
    const num duck = 1 - s.pump * .92 * (y.duckT < .012 ? y.duckT / .012 : exp(-(y.duckT - .012) / .085));
    y.duckT += DT;
    num L = 0, R = 0, S = 0;
    for (int i = 0; i < TRACKS; i++) {
      const Trk &k = s.trk[i];
      y.gain[i] += ((k.mute ? 0 : k.level * k.level * 1.15) - y.gain[i]) * .004;
      if (!y.v[i].on) continue;
      num o = synVoice(y, i, k, s.reso) * y.gain[i];
      if (i > V_CLAP) o *= duck;
      const num a = fabs(o);
      if (a > y.meter[i]) y.meter[i] = a;
      const num p = (k.pan + 1) * .7853981634;
      L += o * cos(p) * 1.4142;
      R += o * sin(p) * 1.4142;
      S += o * k.send;
    }
    // echo: three steps long, bouncing from side to side and getting darker
    y.echoLen += (clamp_(beat * 3, 400, 65000) - y.echoLen) * .0006;
    const int w = y.wp, d0 = int(y.echoLen);
    const num fr = y.echoLen - d0, a0 = y.el[(w - d0 + ECHO_N) & (ECHO_N - 1)], a1 = y.el[(w - d0 - 1 + ECHO_N) & (ECHO_N - 1)], b0 = y.er[(w - d0 + ECHO_N) & (ECHO_N - 1)], b1 = y.er[(w - d0 - 1 + ECHO_N) & (ECHO_N - 1)];
    const num eL = a0 + (a1 - a0) * fr, eR = b0 + (b1 - b0) * fr;
    y.dl += (eL - y.dl) * .36;
    y.dr += (eR - y.dr) * .36;
    y.g2 += (y.dl - y.g2) * .02;
    y.g3 += (y.dr - y.g3) * .02;
    y.el[w] = tanh(S + (y.dr - y.g3) * .68) + 1e-15;
    y.er[w] = tanh((y.dl - y.g2) * .68) + 1e-15;
    y.wp = (w + 1) & (ECHO_N - 1);
    // room: four lines feeding each other
    const num in_ = (S + (eL + eR) * .25) * .5;
    num z[4] = {0, 0, 0, 0};
    for (int i = 0; i < 4; i++) z[i] = y.room[i][y.rp[i]];
    const num h = (z[0] + z[1] + z[2] + z[3]) * .5;
    y.g0 += (z[0] - h - y.g0) * .45;
    y.g1 += (z[1] - h - y.g1) * .45;
    y.room[0][y.rp[0]] = in_ + y.g0 * .83 + 1e-15;
    y.room[1][y.rp[1]] = in_ + y.g1 * .83 + 1e-15;
    y.room[2][y.rp[2]] = in_ * .7 + (z[2] - h) * .74;
    y.room[3][y.rp[3]] = -in_ * .7 + (z[3] - h) * .74;
    for (int i = 0; i < 4; i++) y.rp[i] = y.rp[i] + 1 >= ROOM_LEN[i] ? 0 : y.rp[i] + 1;
    const num wet = duck * .5 + .5;
    L += (eL * s.echo * .95 + (z[0] + z[2] * .7) * s.room * .75) * wet;
    R += (eR * s.echo * .95 + (z[1] + z[3] * .7) * s.room * .75) * wet;
    // drive, then the DJ filter: turned left it takes the treble away, turned right the bass
    const num g = 1 + s.drive * 3.4, back = 1 / (1 + s.drive * 1.15);
    L = tanh(L * g * .62) * back * 1.15;
    R = tanh(R * g * .62) * back * 1.15;
    y.cut += (s.cut - y.cut) * .0012;
    if (y.cut < .485 || y.cut > .515) {
      const bool hi = y.cut > .5;
      const num c = hi ? 25 * pow(2, (y.cut - .515) * 14.5) : 15000 * pow(2, (y.cut - .485) * 15.5), f = 2 * sin(3.14159265 * fmin(c, 9000) / SR), k = .62;
      const num mixIn = fmin(1, (fabs(y.cut - .5) - .015) * 40);
      y.fl0 += f * y.fl1;
      const num hl = L - y.fl0 - k * y.fl1;
      y.fl1 += f * hl;
      y.fr0 += f * y.fr1;
      const num hr = R - y.fr0 - k * y.fr1;
      y.fr1 += f * hr;
      L += ((hi ? hl : y.fl0) - L) * mixIn;
      R += ((hi ? hr : y.fr0) - R) * mixIn;
    }
    y.vol += (s.volume - y.vol) * .002;
    L *= y.vol * .68;  // the music stays about 6 dB under full scale: blips, the car and the host's own sound go on top
    R *= y.vol * .68;
    // limiter
    const num pk = fmax(fabs(L), fabs(R)), want = pk > CEIL ? CEIL / pk : 1;
    y.limit += (want - y.limit) * (want < y.limit ? .25 : .00012);
    L *= y.limit;
    R *= y.limit;
    if (pk * y.limit > peak) peak = pk * y.limit;
    // the interface and the little car
    num u = 0;
    for (int i = 0; i < 6; i++) {
      Blip &b = y.blip[i];
      if (b.id < 0) continue;
      u += synBlip(y, b.id, b.t) * b.gain;
      b.t += DT;
      if (b.t > 1.8) b.id = -1;
    }
    y.eng += (y.engTo - y.eng) * .0005;
    if (y.eng > .0005) {
      y.rpm += (y.rpmTo - y.rpm) * .0009;
      y.engP += (34 + 96 * y.rpm) * DT;
      if (y.engP >= 4) y.engP -= 4;
      const num p = y.engP - floor(y.engP), x = (2 * p - 1) + .55 * sin(TAU_ * y.engP * .5) + .35 * sin(TAU_ * y.engP * 2) + noise(y) * .10;
      y.engZ += (x - y.engZ) * (.03 + .10 * y.rpm);
      u += tanh(y.engZ * 1.6) * y.eng * .16;
    }
    // no direct current
    const num ol = L + u, orr = R + u;
    y.hpY = ol - y.hpX + .9992 * y.hpY;
    y.hpX = ol;
    y.hqY = orr - y.hqX + .9992 * y.hqY;
    y.hqX = orr;
    l[q] += clamp_(y.hpY, -1, 1);
    r[q] += clamp_(y.hqY, -1, 1);
  }
  y.lvl = fmax(peak / CEIL, y.lvl * .86);
  y.duck += ((y.run ? 1 : 0) - y.duck) * fmin(1, n * DT * 5);
}
void synBegin(Synth &y, int id, num gain, int root) {
  if (id >= BL_N) {  // a pad under the finger: ids from BL_N on are the eight tracks. gain 1.05 is five semitones up
    const int t = id - BL_N;
    if (t < TRACKS) synTrig(y, t, .95, t == V_ACID ? root + int((gain - 1) * 100 + .5) : t == V_STAB ? root + 24 + int((gain - 1) * 100 + .5) : 0, false);
    return;
  }
  int k = 0;
  for (int i = 0; i < 6; i++) {
    if (y.blip[i].id < 0) {
      k = i;
      break;
    }
    if (y.blip[i].t > y.blip[k].t) k = i;
  }
  y.blip[k].id = id;
  y.blip[k].t = 0;
  y.blip[k].gain = gain;
}
//#native
// The port to the host. The UI thread writes whole songs into one of three slots and passes its number on; the audio thread takes the newest. No locks.
struct SynthBox : SynthPort {
  Synth y;
  Song slot[3];
  std::atomic<int> mid{1};  // slot waiting between the threads; +4 when it is news
  int back = 0, at = 2;
  std::atomic<unsigned> qw{0};
  unsigned qr = 0;
  std::atomic<int> qid[16];
  std::atomic<float> qg[16];
  std::atomic<float> rpm{0}, eng{0}, lv{0}, dk{0}, mt[TRACKS];
  std::atomic<int> st{-1};
  std::atomic<bool> pl{false};
  SynthBox() {
    for (auto &q : qid) q = 0;
    for (auto &q : qg) q = 0;
    for (auto &q : mt) q = 0;
  }
  void post(const Song &s) override {
    slot[back] = s;
    back = mid.exchange(back | 4, std::memory_order_acq_rel) & 3;
  }
  void blip(int id, num gain) override {
    const unsigned w = qw.load(std::memory_order_relaxed);
    qid[w & 15].store(id, std::memory_order_relaxed);
    qg[w & 15].store((float)gain, std::memory_order_relaxed);
    qw.store(w + 1, std::memory_order_release);
  }
  void engine(num a, num g) override {
    rpm = (float)a;
    eng = (float)g;
  }
  void render(float *l, float *r, int n) override {
    if (mid.load(std::memory_order_acquire) & 4) at = mid.exchange(at, std::memory_order_acq_rel) & 3;
    const unsigned w = qw.load(std::memory_order_acquire);
    if (w - qr > 16) qr = w - 16;
    for (; qr != w; qr++) synBegin(y, qid[qr & 15], qg[qr & 15], slot[at].root);
    y.rpmTo = rpm;
    y.engTo = eng;
    while (n > 0) {
      const int k = n < 256 ? n : 256;
      synRender(y, slot[at], l, r, k);
      l += k;
      r += k;
      n -= k;
    }
    st = y.run ? y.pat * STEPS + (y.step < 0 ? 0 : y.step) : -1;
    pl = y.run;
    lv = (float)y.lvl;
    dk = (float)y.duck;
    for (int i = 0; i < TRACKS; i++) mt[i] = (float)y.meter[i];
  }
  int step() const override { return st; }
  bool playing() const override { return pl; }
  num level() const override { return lv; }
  num meter(int t) const override { return mt[t]; }
  num duck() const override { return dk; }
};
SynthPort &synth() {
  static SynthBox box;
  return box;
}
//#end
}  // namespace IFone

// ---- recorded voices: WAV files beside the game, played at their own moments ----
struct Wav {
  std::vector<float> d;  // mono mixdown at 44.1 kHz
  int rate = 0;
  bool ok = false;
  static uint32_t le32(const unsigned char *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
  static uint16_t le16(const unsigned char *p) { return p[0] | (uint16_t)p[1] << 8; }
  bool load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return false;
    static std::vector<unsigned char> b;
    b.resize((size_t)8 << 20);
    const size_t n = fread(b.data(), 1, b.size(), f);
    fclose(f);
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
struct Mixer {
  float handsetDuck = 0;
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
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, gl = 0, gr = 0, last = 0, a = 1, lp = 0, lp2 = 0, echo = 0, rank = 0, wet = .20f, slow = 1;
    bool near = false, tied = false, ends = false;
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
  // ---- recorded voices: four clips beside the exe, triggered by gameplay and mixed near the listener ----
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
  void loadWavs() {
    wav[0].load("Gasp.wav");
    wav[1].load("Stop.wav");
    wav[2].load("StopItHurts.wav");
    wav[3].load("PleaseJustFinish.wav");
    wavReady = true;
  }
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
        ferryT = 30, thunT = 20, farT = 12, farE = 0, farP = 0, inL[2] = {}, inR[2] = {}, tuneE = 0, tuneP = 0, rl1[2] = {}, rr1[2] = {}, mGain = 0,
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
    const Trait tr = trait(t);
    if (t == SX_PA)  // one loudspeaker, one voice: whoever has the button cuts off the one before him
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
    b->tied = t == SX_RAILCHARGE;
    b->echo = tr.echo;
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

  void render(float *L, float *Rr, int n) {
    in = post.get();
    uint32_t tl = tail.load(std::memory_order_relaxed), hd = head.load(std::memory_order_acquire);
    for (; tl != hd; tl++) {
      const Ev &e = ring[tl % QN];
      spawn(e.sfx, e.vol, e.pan, e.pitch, e.wait, e.var, e.dull, e.near, e.wet);
    }
    tail.store(tl, std::memory_order_release);
    uint32_t wt = wtail.load(std::memory_order_relaxed), wh = whead.load(std::memory_order_acquire);
    for (; wt != wh; wt++) {
      const WEv &e = wring[wt % 64];
      spawnWav(e.w, e.vol, e.pan, e.pitch);
    }
    wtail.store(wt, std::memory_order_release);
    for (int i = 0; i < n; i += CH) chunk(L + i, Rr + i, std::min<int>(CH, n - i));
    radio.clock.store(radio.clock.load(std::memory_order_relaxed) + n / (double)SR, std::memory_order_relaxed);
  }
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
  void chunk(float *L, float *Rr, int n) {
    const float dt = n / SR, inv = 1.f / n;
    auto ease = [&](float &v, float t, float rate) {
      float o = v;
      v += (t - v) * (1 - expf(-rate * dt));
      if (fabsf(v) < 1e-5f && t == 0) v = 0;
      return o;
    };
    memset(wl, 0, sizeof wl);
    memset(wr, 0, sizeof wr);
    memset(nl, 0, sizeof nl);
    memset(nr, 0, sizeof nr);
    memset(send, 0, sizeof send);
    memset(ech, 0, sizeof ech);
    for (int i = 0; i < 6; i++) {
      static const float q[] = {.031f, .083f, .21f, .57f, .047f, .13f};
      lfo[i] += q[i] * dt;
      lfo[i] -= floorf(lfo[i]);
    }
    punch = std::max(0.f, punch - dt * .75f);
    duck0 = duck;
    duck += (1 - .55f * punch - duck) * (1 - expf(-(1 - .55f * punch < duck ? 60 : 6) * dt));
    air(n, ease);
    ease(cel.on, in.below.on, in.below.on > 0 ? 9 : 3);
    ease(cel.car, in.below.car, 2.2f);
    if (cel.on > .001f) cel.beds(*this, in.below, n, ease, in.slow);
    for (int i = 0; i < n; i++) {
      const float u = duck0 + (duck - duck0) * (i + 1) * inv;
      wl[i] *= u;
      wr[i] *= u;
    }
    board(n, ease);
    places(n, ease);
    chance(dt);
    vehicles(n);
    tunes(n, ease);
    if (cel.on > .001f) cel.play(up[SX_KIT].load(std::memory_order_acquire) ? &bank[SX_KIT] : nullptr, in.below, music, n, duck, in.slow, nl, nr, send);
    shots(n);
    wavVoices(n);

    // the car around the listener keeps the world out
    ease(am.inside, in.inside, 7);
    if (am.inside > .002f) {
      const float a = 1 - expf(-TAU * lerpM(15000, 1500, sqrtf(am.inside)) / SR), k = 1 - .38f * am.inside;
      for (int i = 0; i < n; i++) {
        inL[0] += (wl[i] - inL[0]) * a;
        inL[1] += (inL[0] - inL[1]) * a;
        inR[0] += (wr[i] - inR[0]) * a;
        inR[1] += (inR[0] - inR[1]) * a;
        wl[i] = lerpM(wl[i], inL[1], std::min(1.f, am.inside * 8)) * k;
        wr[i] = lerpM(wr[i], inR[1], std::min(1.f, am.inside * 8)) * k;
      }
    }
    // echo off real facades: one tap each for the walls around, at the time sound takes there and back
    ease(am.street, in.street, 3);
    float te[6], ge[6];
    for (int k = 0; k < 6; k++) {
      float d = in.wall[k];
      te[k] = clampf(d * 2 / 340 * SR * (1.0f + .07f * k), 900, ECHO - 600);
      ge[k] = d < 85 ? lerpM(.55f, .20f, cel.on) * smooth(85, 60, d) / (1 + d * .035f) : 0;
      if (fabsf(te[k] - eTap[k]) > 500) {
        eGain[k] = std::max(0.f, eGain[k] - 6 * dt);
        if (eGain[k] <= 0) eTap[k] = te[k];
      } else {
        eGain[k] += (ge[k] - eGain[k]) * (1 - expf(-3 * dt));
        eTap[k] += (te[k] - eTap[k]) * .02f;
      }
    }  // a wall that jumps away fades out first
    float eSum = 0;
    for (float q : eGain) eSum += q;
    const float fb_ = .32f / std::max(1.f, eSum * 1.45f), mv0 = g[7], mv1 = (ease(g[7], in.master, 12), g[7]);
    float wetL[CH], wetR[CH];
    for (int i = 0; i < n; i++) {
      float el = 0, er = 0;
      for (int k = 0; k < 6; k++) {
        float p = (float)(ew & (ECHO - 1)) - eTap[k] + ECHO;
        int a = (int)p;
        float f = p - a, y = echo[a & (ECHO - 1)] + (echo[(a + 1) & (ECHO - 1)] - echo[a & (ECHO - 1)]) * f;
        y *= eGain[k];
        (k & 1 ? er : el) += y;
        (k & 1 ? el : er) += y * .45f;
      }
      eLp += (ech[i] + (el + er) * fb_ - eLp) * .55f;
      echo[ew++ & (ECHO - 1)] = eLp + 1e-18f;
      wetL[i] = el;
      wetR[i] = er;
    }
    // street reverb: eight damped lines bouncing between the facades. Their lengths breathe a little, so that no note of a horn or a siren finds a line that
    // sings along with it
    static const float D[LINES] = {1187, 1559, 1949, 2381, 2833, 3319, 3907, 4447};
    const float t60 = .45f + .65f * am.street, wetG = (.30f + .30f * am.street) * (1 - cel.on);
    float keep[LINES], step[LINES];
    hallT += dt * .21f;
    hallT -= floorf(hallT);
    for (int k = 0; k < LINES; k++) {
      keep[k] = powf(10, -3 * D[k] / SR / t60);
      step[k] = (D[k] + 14 * osc(hallT * (1 + (k & 3)) + k * .27f) - hallAt[k]) * inv;
      if (hallAt[k] == 0) {
        hallAt[k] = D[k];
        step[k] = 0;
      }
    }
    for (int i = 0; i < n; i++) {
      float y[LINES], sum = 0;
      const float x = (send[i] + (wetL[i] + wetR[i]) * .25f) * .354f;
      for (int k = 0; k < LINES; k++) {
        hallAt[k] += step[k];
        const float p = hallW + HALL - hallAt[k];
        const int a = (int)p;
        const float f = p - a, *h = hall[k];
        y[k] = h[a & (HALL - 1)] + (h[(a + 1) & (HALL - 1)] - h[a & (HALL - 1)]) * f;
        hallLp[k] += (y[k] - hallLp[k]) * .55f;
        sum += hallLp[k];
      }
      sum *= .25f;
      static const int8_t sg[LINES] = {1, -1, 1, 1, -1, 1, -1, -1};
      for (int k = 0; k < LINES; k++) hall[k][hallW] = (hallLp[k] - sum) * keep[k] + x * sg[k] + 1e-18f;
      hallW = (hallW + 1) & (HALL - 1);
      wetL[i] += (y[0] - y[2] + y[4] + y[6]) * wetG;
      wetR[i] += (y[1] + y[3] - y[5] + y[7]) * wetG;
    }
    if (cel.on > .001f) {
      float feed[CH], l[CH] = {}, r[CH] = {};
      for (int i = 0; i < n; i++) feed[i] = send[i] * cel.on + (wetL[i] + wetR[i]) * .12f;
      cel.room(feed, l, r, n, in.below.tunnel);
      for (int i = 0; i < n; i++) wetL[i] += l[i], wetR[i] += r[i];
    }
    for (int i = 0; i < n; i++) {
      wl[i] += wetL[i];
      wr[i] += wetR[i];
    }
    // A sequencer clocked by the audio device keeps playing when the phone is folded away.
    // Bring the city down gently under it, before the game's master volume and limiter.
    if (IFone::audioReady.load(std::memory_order_acquire)) {
      float left[CH] = {}, right[CH] = {};
      auto &beat = IFone::synth();
      beat.render(left, right, n);
      float wanted = .84f * sat((float)beat.duck());
      for (int i = 0; i < n; i++) {
        handsetDuck += (wanted - handsetDuck) * (wanted > handsetDuck ? .0017f : .00022f);
        if (handsetDuck < .000001f) handsetDuck = 0;
        nl[i] = (1 - handsetDuck) * (wl[i] + nl[i]) + left[i];
        nr[i] = (1 - handsetDuck) * (wr[i] + nr[i]) + right[i];
        wl[i] = wr[i] = 0;
      }
    }
    if (cel.on > .001f) {
      for (int i = 0; i < n; i++) nl[i] += wl[i], nr[i] += wr[i], wl[i] = wr[i] = 0;
      cel.head(in.below, nl, nr, n);
    }
    for (Svf &q : rumble) q.set(34, .75f);
    // master: a ceiling at -1 dB that looks 1.4 ms ahead, so that a bang keeps its front. It lets go quickly after a short peak and slowly when it has been
    // busy for a while, so that nothing breathes in and out. Peaks between the samples count too
    const float soon = 1 - expf(-1 / (SR * lerpM(.05f, .34f, sat(limLong * 5)))), late_ = 1 - expf(-dt * 1.6f), loudTo = gLoud.load(std::memory_order_relaxed);
    for (int i = 0; i < n; i++) {
      const float u = (i + 1) * inv, m = (mv0 + (mv1 - mv0) * u) * 1.25f;
      auto fold = [](float x) {  // what is far over the top bends first
        const float a = fabsf(x);
        return a < .8f ? x : (x < 0 ? -1.f : 1.f) * (.8f + 1.1f * tanhf((a - .8f) / 1.1f));
      };
      const float l = fold(rumble[0].hp(wl[i] + nl[i]) * m), r = fold(rumble[1].hp(wr[i] + nr[i]) * m);  // nothing below 34 Hz: no speaker plays it, it only makes the limiter work
      auto peak = [](float *h, float x) {
        h[0] = h[1], h[1] = h[2], h[2] = h[3], h[3] = x;
        return std::max(fabsf(x), 1.04f * std::max(fabsf(.5625f * (h[1] + h[2]) - .0625f * (h[0] + h[3])), std::max(fabsf(.8672f * h[1] + .2266f * h[2] - .0703f * h[0] - .0234f * h[3]), fabsf(.8672f * h[2] + .2266f * h[1] - .0703f * h[3] - .0234f * h[0]))));
      };
      const float need = std::min(1.f, .885f / std::max(1e-6f, std::max(peak(lh[0], l), peak(lh[1], r))));
      if (need <= lim)
        lim = need, limHold = AHEAD + 4;
      else if (limHold > 0)
        limHold--;
      else
        lim += (1 - lim) * soon;
      limSum += lim - limG[limAt];
      limG[limAt] = lim;
      const float g_ = std::min(1.f, limSum / AHEAD);
      limL[limW & 127] = l, limR[limW & 127] = r;
      const float x = limL[(limW - 63) & 127], y = limR[(limW - 63) & 127];
      limW++;
      if (++limAt == AHEAD) {
        limAt = 0, limSum = 0;
        for (float q : limG) limSum += q;  // no drift
      }
      loud += (loudTo - loud) * .001f;
      L[i] = clampf(x * g_, -.94f, .94f) * loud;
      Rr[i] = clampf(y * g_, -.94f, .94f) * loud;
    }
    limLong += (1 - lim - limLong) * late_;
  }
  enum { AHEAD = 60 };
  float lh[2][4] = {}, limG[AHEAD] = {}, limL[128] = {}, limR[128] = {}, limSum = 0, limLong = 0, loud = 1;
  uint32_t limW = 0;
  int limAt = 0, limHold = 0;

  // ---- the skateboard ----
  template <class E>
  void board(int n, E &ease) {
    const float dt = n / SR, inv = 1.f / n, gate = in.roll > .05f ? 1.f : 0.f;
    if (gate > 0) ease(sSpeed, in.roll, 26);
    float v = sSpeed;
    const int id = in.under;
    Ground6 G{};
    for (int i = 0; i < 6; i++) {
      ease(surf[i], i == id ? 1 : 0, 34);
      const Ground6 &q = under(i);
      float w = surf[i];
      G.f0 += q.f0 * w;
      G.a0 += q.a0 * w;
      G.f1 += q.f1 * w;
      G.a1 += q.a1 * w;
      G.f2 += q.f2 * w;
      G.a2 += q.a2 * w;
      G.grit += q.grit * w;
    }
    const Ground6 &now = under(id);
    float o[4], tg[4] = {gate * powf(sat(v / 9), .85f), in.grind * in.grindMetal, in.grind * (1 - in.grindMetal), in.air};
    static const float rt[4] = {30, 45, 45, 14};
    for (int i = 0; i < 4; i++) o[i] = ease(g[i], tg[i], rt[i]);
    if (g[0] + g[1] + g[2] + g[3] <= 0) return;
    if (g[0] > 0) {
      float k = .78f + .035f * v;
      fr[0].set(G.f0 * (.9f + .02f * v), 1.5f);
      fr[1].set(G.f1 * k, .85f);
      fr[2].set(G.f2 * k, .75f);
      fr[3].set(1850 * k, 2.6f);
      fr[4].set(3300 * k, 2.2f);
      fr[5].set(5600, 3);
    }
    if (g[1] > 0) {
      static const float f[] = {587, 1162, 1931, 2874, 4210, 6350}, q[] = {9, 17, 21, 19, 13, 9};
      for (int i = 0; i < 6; i++) {
        drift[i] = clampf(drift[i] * .992f + nz() * .10f, -1, 1);
        chat[i] = damp(chat[i], .35f + .65f * uni(), 40, dt);
        fg[i].set(f[i] * (1 + .035f * drift[i]) * (.93f + .09f * in.grind), q[i]);
      }
    }
    if (g[2] > 0) {
      fg[6].set(480 + 260 * in.grind, .9f);
      fg[7].set(1350 + 300 * in.grind, 1.1f);
      fg[8].set(3100, .8f);
    }
    fair.set(300 + 620 * g[3], .8f);
    // seams under the front and back trucks: ka-clack, at the spacing drawn on the ground
    if (g[0] > .01f)
      for (int k = 0; k < 2; k++) {
        dist[k] = now.seam > 0 ? dist[k] + v * dt : 0;
        if (now.seam > 0 && dist[k] > next[k]) {
          dist[k] = std::min(dist[k] - next[k], .1f);
          float jt = id == 2 || id == 5 ? .5f : .04f;
          next[k] = now.seam * (1 + jt * nz());
          if (k == 0 && id != 2 && id != 5) dist[1] = next[1] - .43f;
          float am_ = now.hit * (.16f + .84f * sat(v / 8)) * (k ? .8f : 1) * (.8f + .2f * nz());
          spawn(SX_JOINT, am_ * .46f, 0, now.tone * (.94f + .10f * uni()) * in.slow, (int)(uni() * n), -1, 0, true);
        }
      }
    const float rot = v / .173f / SR;
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, w = nz(), w2 = nz(), mono = 0;
      auto G2 = [&](int k) { return o[k] + (g[k] - o[k]) * u; };
      pink += (w - pink) * .22f;
      if (g[0] > 0) {
        float a = G2(0);
        wheel += rot;
        if (wheel > 1) wheel -= 1;
        if (uni() < .0045f + .0030f * v) grit[0] = nz();
        if (nz() > .985f) grit[1] = nz() * .6f;
        float gx = grit[0] + grit[1];
        grit[0] *= .55f;
        grit[1] *= .5f;
        float am_ = 1 + .16f * osc(wheel) + .07f * osc(wheel * 3 + .3f);
        float x = (fr[0].bp(w) * G.a0 * 1.9f + fr[1].bp(w2) * G.a1 + fr[2].bp(w) * G.a2 * .8f + (fr[3].bp(gx) * 1.5f + fr[4].bp(gx)) * G.grit * 1.7f) * am_;
        float hs = fr[5].bp(w2) * .035f * a;
        mono += (x * .46f + hs) * a;
      }
      if (g[1] > 0) {
        slip = .985f * slip + .015f * w2;
        float x = (w * .55f + (nz() > .97f ? nz() * 2.2f : 0)) * (1 + 5 * slip), y = 0;
        static const float a[] = {.62f, .85f, .95f, .80f, .60f, .45f};
        for (int k = 0; k < 6; k++) y += fg[k].bp(x) * a[k] * chat[k];
        mono += (y * 1.15f + (w - pink) * .05f) * G2(1) * 1.0f;
      }
      if (g[2] > 0) {
        slip = .985f * slip + .015f * w2;
        if (nz() > .93f) grit[1] = nz() * 1.4f;
        grit[1] *= .72f;
        float x = (w * .6f + grit[1] * 1.3f) * (1 + 6 * slip);
        mono += (fg[6].bp(x) * 1.25f + fg[7].bp(x) * .75f + fg[8].bp(x) * .22f) * G2(2) * .30f;
      }
      if (g[3] > 0) mono += fair.bp(w2) * G2(3) * .05f;
      send[i] += mono * .22f;
      nl[i] += mono;
      nr[i] += mono;
    }
  }

  // ---- water, steam and people that stand somewhere ----
  template <class E>
  void places(int n, E &ease) {
    const float dt = n / SR, inv = 1.f / n;
    float h0 = ease(g[4], in.hydrant, 8), f0 = ease(g[5], in.fountain, 8), s0 = ease(am.steam, in.steam, 6);
    ease(am.hydPan, in.hydrantPan, 8);
    ease(am.founPan, in.fountainPan, 8);
    ease(am.steamPan, in.steamPan, 8);
    if (uni() < (g[4] * 85 + g[5] * 120) * dt) {
      bool h = uni() * (g[4] + g[5]) < g[4];
      spawn(SX_DROP, (h ? .10f * g[4] : .17f * g[5]) * uni(), clampf(nz() * .5f + (h ? am.hydPan : am.founPan), -1, 1), .6f + 1.1f * uni());
    }
    if (g[4] + g[5] > .004f) {
      fw[0].set(1250, .5f);
      fw[1].set(1500, .5f);
      fw[2].set(3900, .6f);
      fw[3].set(4300, .6f);
      fw[4].set(230, .8f);
      fw[5].set(720, .7f);
      const float k5 = .8f + .2f * osc(lfo[0]), hl = 1 - .6f * std::max(0.f, am.hydPan), hr = 1 + .6f * std::min(0.f, am.hydPan),
                  fl = 1 - .6f * std::max(0.f, am.founPan), fr_ = 1 + .6f * std::min(0.f, am.founPan);
      for (int i = 0; i < n; i++) {
        float u = (i + 1) * inv, w = nz(), w2 = nz(), h = h0 + (g[4] - h0) * u, f = (f0 + (g[5] - f0) * u) * k5, a = fw[0].bp(w), b = fw[1].bp(w2),
              c = fw[2].bp(w2), d = fw[3].bp(w), lo = fw[4].bp(w), md = fw[5].bp(w2);
        wl[i] += (a * .34f + c * .26f + lo * .32f) * h * .55f * hl + (md * .20f + a * .16f + c * .05f) * f * .5f * fl;
        wr[i] += (b * .34f + d * .26f + lo * .32f) * h * .55f * hr + (md * .20f + b * .16f + d * .05f) * f * .5f * fr_;
      }
    }
    if (am.steam > .002f) {
      fa[0].set(3300, .6f);
      fa[1].set(6900, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        float w = nz();
        x[i] = fa[0].bp(w) + .6f * fa[1].bp(w);
      }
      add(x, n, s0 * .10f, am.steam * .10f, am.steamPan, .1f, wl, wr);
    }
    // a burning car: flames fluttering, and seams and tyres that pop
    const float fg0 = ease(fireG, in.fire, 5);
    ease(fireP, in.firePan, 8);
    if (fireG > .002f) {
      ff[0].set(210, .8f);
      ff[1].set(2300 + 1400 * uni(), 1.2f);
      ff[2].set(780, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        const float w = nz();
        if (uni() < .0011f) spark = .5f + 1.5f * uni() * uni();
        spark *= .984f;
        pink += (w - pink) * .22f;
        x[i] = ff[0].bp(pink) * (1.0f + .7f * osc(lfo[3] * 7 + osc(lfo[2] * 5) * .4f)) + ff[2].bp(w) * .10f + ff[1].bp(w * spark) * 1.1f;
      }
      add(x, n, fg0 * .42f, fireG * .42f, fireP, .15f, wl, wr);
    }
    // the chain saw. It is started from cold each time
    const float sg0 = ease(sawG, in.saw, 14);
    ease(sawP, in.sawPan, 10);
    ease(sawR, in.sawRev, 22);
    ease(sawL, in.sawLoad, 18);
    if (sawG > .002f) {
      float x[CH];
      saw_.play(x, n, sawR, sawL, in.slow, nz);
      add(x, n, sg0 * .30f, sawG * .30f, sawP, .10f, wl, wr);
    } else if (saw_.hz > 0)
      saw_ = TwoStroke();
    // a rocket on its motor
    const float jg0 = ease(jetG, in.jet, 20);
    ease(jetP, in.jetPan, 16);
    ease(jetD, in.jetDop, 16);
    if (jetG > .002f) {
      fj[0].set(260 * jetD, .7f);
      fj[1].set(1150 * jetD, .8f);
      fj[2].set(5200 * jetD, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        const float w = nz();
        jetLp += (w - jetLp) * .12f;
        x[i] = tanhf(fj[0].bp(jetLp) * 3.f + fj[1].bp(w) * (.8f + .3f * osc(lfo[2] * 40)) + fj[2].bp(w) * .45f);
      }
      add(x, n, jg0 * .6f, jetG * .6f, jetP, .22f, wl, wr);
    }
    // two people talking nearby: the same babble, each from another place in it
    for (int k = 0; k < 2; k++) {
      const auto &c = in.chat[k];
      bool same = c.key == talkKey[k];
      float a = ease(talk[k], same ? c.gain : 0, same ? 8 : 25);
      if (!same && talk[k] < .002f) {
        talkKey[k] = c.key;
        talkPan[k] = c.pan;
        talkPos[k] = (c.key * 7919 % 44100) * 4.0;
      }
      ease(talkPan[k], c.pan, 8);
      const Wave &b = babble[2 + (c.high ? 1 : 0)];
      if (talk[k] > .001f && talkUp.load(std::memory_order_acquire) && b.size() > 9) {
        float x[CH];
        for (int i = 0; i < n; i++) {
          int p = (int)talkPos[k];
          float f = (float)(talkPos[k] - p);
          x[i] = b[p % b.size()] + (b[(p + 1) % b.size()] - b[p % b.size()]) * f;
          talkPos[k] += in.slow;
          if (talkPos[k] >= b.size()) talkPos[k] -= b.size();
        }
        add(x, n, a, talk[k], talkPan[k], .15f, wl, wr);
      }
    }
  }

  // ---- the city, the weather, the park, the river ----
  template <class E>
  void air(int n, E &ease) {
    const float inv = 1.f / n, dt = n / SR;
    Amb &a = am;
    const float hum0 = ease(a.hum, in.hum, .8f), cr0 = ease(a.crowd, in.crowd, 2.5f), lv0 = ease(a.leaves, in.leaves, 1.2f),
                wa0 = ease(a.water, in.water, 1.2f), ck0 = ease(a.crickets, in.crickets, .8f), wi0 = ease(a.wind, in.wind, 2), fa0 = ease(a.fall, in.fall, 7),
                ra0 = ease(a.rain, in.rain, 1), ro0 = ease(a.roof, in.roof, 5);
    ease(a.crowdPan, in.crowdPan, 3);
    gustT -= dt;
    if (gustT < 0) {
      gustT = 1.5f + 5 * uni();
      gust = uni();
    }
    roll2 += (gust - roll2) * (1 - expf(-.9f * dt));
    const float wash = (.45f + .55f * in.day) * (.7f + .3f * osc(lfo[1]) * osc(lfo[2] * .5f)), swl = .5f + .5f * osc(lfo[4]),
                swr = .5f + .5f * osc(lfo[5] + .3f), gs = .35f + .9f * roll2;
    fc[0].set(105, .7f);
    fc[1].set(430, .6f);
    fc[2].set(900, .8f);
    fc[3].set(170, .7f);
    fc[4].set(720, .6f);
    fc[5].set(300 + 240 * swl, .9f);
    const float bed = (.085f + .020f * in.rain) * (.55f + .45f * in.core);
    const float whole = am.sub;
    ease(am.sub, subE * in.subway, 3);
    fa[2].set(72, 1.4f);
    fa[3].set(190, .8f);
    const bool sub = whole + am.sub > .002f, rn = a.rain > .002f, rf = a.roof > .002f, lf = a.leaves > .002f, wt = a.water > .002f,
               wd = a.wind + a.fall > .002f, ck = a.crickets > .002f;
    if (rn) {
      fa[4].set(1300, .5f);
      fa[5].set(6200, .5f);
      fa[6].set(6900, .5f);
    }
    if (rf) {
      fa[7].set(310, .9f);
      fa[8].set(980, 1.2f);
    }
    if (lf) {
      fa[9].set(3900 + 900 * roll2, .7f);
      fa[10].set(5200, .7f);
    }
    if (wt) {
      fa[11].set(240 + 160 * roll2, .8f);
      fa[12].set(900, .6f);
    }
    if (wd) {
      fa[13].set(230 + 260 * roll2 + 700 * a.fall, .9f);
      fa[14].set(420 + 200 * roll2 + 1500 * a.fall, .8f);
    }
    if (ck) {
      for (int k = 0; k < 3; k++) {
        static const float rate[] = {1.7f, 2.35f, 1.12f};
        bugT[k] += dt * rate[k] * (1 + .10f * osc(lfo[k]));
        bugT[k] -= floorf(bugT[k]);
        bugG[k] += ((osc(lfo[4 - k] * (1.3f + k) + k * .4f) > -.35f ? 1.f : 0.f) - bugG[k]) * (1 - expf(-3 * dt));
      }
    }
    const float lap = powf(.5f + .5f * osc(lfo[2]), 2) * .7f + powf(.5f + .5f * osc(lfo[3] * .6f + .2f), 3) * .6f;
    if (wt && uni() < a.water * 5 * lap * dt) spawn(SX_DROP, .12f * a.water * uni(), nz() * .8f, .28f + .3f * uni());
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, w = nz(), w2 = nz(), l = 0, r = 0;
      auto R2 = [&](float p, float q) { return p + (q - p) * u; };
      pink += (w - pink) * .22f;
      brown = brown * .991f + w * .05f;
      // the hum: a low rumble, a wash of far traffic, cars going by on the avenues
      float h = R2(hum0, a.hum), lo = fc[0].lp(brown) * bed * h, f1 = fc[1].bp(pink) * .020f * wash * h, f2 = fc[2].bp(w2) * .0035f * wash * h,
            cx = fc[5].bp(pink) * (.012f + .020f * in.day) * h;
      l += lo + f1 + f2 + cx * swl;
      r += lo + f1 - f2 + cx * swr;
      if (sub) {
        float s = (fa[2].bp(brown) * .40f + fa[3].bp(brown) * .16f) * R2(whole, am.sub);
        l += s;
        r += s;
      }
      if (rn) {
        float q = R2(ra0, a.rain), m = fa[4].bp(pink) * .16f;
        l += (m + fa[5].bp(w) * .085f) * q;
        r += (m + fa[6].bp(w2) * .085f) * q;
      }
      if (rf) {
        if (uni() < .010f * a.roof) roofHit = nz() * 2;
        roofHit *= .86f;
        float x = (fa[7].bp(roofHit + w * .12f) * .62f + fa[8].bp(roofHit + w * .06f) * .25f) * R2(ro0, a.roof);
        nl[i] += x;
        nr[i] += x * .92f;
      }
      if (lf) {
        float q = R2(lv0, a.leaves) * gs * .036f;
        l += fa[9].bp(w) * q;
        r += fa[10].bp(w2) * q;
      }
      if (wt) {
        float q = R2(wa0, a.water) * (.4f + lap);
        float x = fa[11].bp(brown * 2 + w * .2f) * .075f * q, y = fa[12].bp(w2) * .034f * q;
        l += x + y;
        r += x - y;
      }
      if (wd) {
        float q = (R2(wi0, a.wind) * gs * .16f + R2(fa0, a.fall) * .36f);
        l += fa[13].bp(w) * q;
        r += fa[14].bp(w2) * q * .9f;
      }
      if (ck) {
        static const float hz[] = {4350, 3870, 4790}, side[] = {-.5f, .6f, .1f};
        const float q = R2(ck0, a.crickets) * .030f;
        for (int k = 0; k < 3; k++) {
          bug[k] += hz[k] / SR;
          bug[k] -= floorf(bug[k]);
          const float c = bugT[k] * 9, e = bugT[k] < .34f ? sinf(PI * (c - floorf(c))) : 0, s = osc(bug[k]) * e * e * bugG[k] * q * (k == 2 ? .6f : 1);
          l += s * (1 - side[k]);
          r += s * (1 + side[k]);
        }
      }  // three of them, each with a pulse and rests of his own
      wl[i] += l;
      wr[i] += r;
    }
    // the crowd's murmur, wide
    if (a.crowd > .002f && talkUp.load(std::memory_order_acquire) && babble[0].size() > 9) {
      const Wave &p = babble[0], &q = babble[1];
      const size_t N = std::min(p.size(), q.size());
      const float pl = 1 - .5f * std::max(0.f, a.crowdPan), pr = 1 + .5f * std::min(0.f, a.crowdPan);
      for (int i = 0; i < n; i++) {
        size_t k = (size_t)babPos;
        float f = (float)(babPos - k), v = (cr0 + (a.crowd - cr0) * (i + 1) * inv), x = p[k] + (p[(k + 1) % N] - p[k]) * f,
              y = q[k] + (q[(k + 1) % N] - q[k]) * f;
        wl[i] += x * v * pl;
        wr[i] += y * v * pr;
        send[i] += (x + y) * v * .10f;
        babPos += in.slow;
        if (babPos >= N) babPos -= N;
      }
    }
    // a helicopter crosses now and then; the one of the police stays
    if (heliE > 0) heliE -= dt;
    const float hu = heliE / 22, by = heliE > 0 ? powf(sinf(PI * sat(hu)), 2) * .055f * in.core : 0, rg0 = rotG;
    const bool law = in.rotor > by;
    rotG += ((law ? in.rotor : by) - rotG) * (1 - expf(-5 * dt));
    if (rotG > .0008f) {
      ease(rotP, law ? in.rotorPan : clampf((hu - .5f) * 1.6f * heliP, -.9f, .9f), 5);
      ease(rotD, law ? in.rotorDop : in.slow, 5);
      ease(rotN, law ? in.rotorNear : .1f, 3);
      float x[CH];
      copter(x, n);
      add(x, n, rg0, rotG, rotP, .16f, wl, wr);
    }
    // and a siren somewhere across town
    if (farE > 0) {
      farE -= dt;
      float u = farE / 17, s = powf(sinf(PI * sat(u)), 2) * .012f * in.core;
      float x[CH];
      for (int i = 0; i < n; i++) {
        farP += (780 + 330 * osc(farE * .17f)) * in.slow / SR;
        farP -= floorf(farP);
        x[i] = osc(farP) + .25f * osc(farP * 2);
      }
      add(x, n, s, s, -.35f, 2.2f, wl, wr);
    }
  }
  float roofHit = 0;
  // Two blades slapping the air a dozen times a second, a tail rotor that buzzes and a turbine that whines. Far away only the slap is left.
  void copter(float *x, int n) {
    const float d = rotD, near = rotN;
    fh[0].set(290 * d, .9f);
    fh[1].set(850 * d, .7f);
    fh[2].set(700 * d, .8f);
    for (int i = 0; i < n; i++) {
      blade += 12.4f * d / SR;
      blade -= floorf(blade);
      tailR += 87 * d / SR;
      tailR -= floorf(tailR);
      turb += 2140 * d / SR;
      turb -= floorf(turb);
      const float w = nz(), e = expf(-blade * 8.5f) * sat(blade * 40), a = expf(-(blade < .5f ? blade + .5f : blade - .5f) * 7);
      x[i] = (osc(blade * 6.2f) * .85f + fh[0].bp(w) * 1.5f) * e + fh[1].bp(w) * (.06f + .55f * e + .20f * a) * (.35f + .65f * near) +
             fh[2].bp(tailR < .5f ? tailR : tailR - 1) * .20f * (.3f + .7f * near) + (osc(turb) + .5f * osc(turb * 2.01f)) * .012f * near;
    }
  }

  // ---- things that happen by chance: distant horns, birds, trains, trouble ----
  void chance(float dt) {
    const float c = in.core * in.master;
    auto far = [&](int s, float v, float p, float dull, float spread = .9f) { spawn(s, v, nz() * spread, p * in.slow, 0, -1, dull); };
    if ((hornT -= dt * (.4f + in.hum) * (.4f + .7f * in.day)) < 0) {
      hornT = 11 + 21 * uni();
      if (c > .1f) {
        float v = (.020f + .035f * uni()) * c * 1.3f;
        far(SX_HORN, v, .78f + .3f * uni(), .25f);
        if (uni() < .25f) spawn(SX_HORN, v * .8f, nz() * .9f, .8f + .3f * uni(), (int)(SR * (.5f + uni())), -1, .3f);
      }
    }
    if ((farT -= dt * (1.8f - in.day)) < 0) {
      farT = 50 + 70 * uni();
      farE = 17;
    }
    if ((heliT -= dt) < 0) {
      heliT = 130 + 160 * uni();
      if (in.day > .3f && in.rain < .3f) {
        heliE = 22;
        heliP = nz() > 0 ? 1 : -1;
      }
    }
    if (in.birds > .01f && (birdT[0] -= dt * in.birds) < 0) {
      birdT[0] = .5f + 3.2f * uni();
      far(SX_BIRD, (.05f + .09f * uni()) * sqrtf(in.birds), .85f + .3f * uni(), .1f);
    }
    if (in.pigeons > .01f && (birdT[1] -= dt * in.pigeons) < 0) {
      birdT[1] = 1.5f + 5 * uni();
      far(SX_PIGEON, .10f * sqrtf(in.pigeons), .9f + .2f * uni(), 0, .6f);
    }
    if (in.gulls > .01f && (birdT[2] -= dt * in.gulls) < 0) {
      birdT[2] = 2 + 7 * uni();
      far(SX_GULL, (.05f + .10f * uni()) * sqrtf(in.gulls), .9f + .22f * uni(), .15f);
    }
    if (in.gulls > .15f && (ferryT -= dt) < 0) {
      ferryT = 70 + 90 * uni();
      spawn(SX_FERRY, .16f * sqrtf(in.gulls), -.3f, (.94f + .1f * uni()) * in.slow, 0, -1, .3f);
    }
    if (in.day < .5f && in.core < .7f && (barkT -= dt) < 0) {
      barkT = 14 + 30 * uni();
      far(SX_BARK, .07f, .8f + .4f * uni(), .5f);
    }
    if (in.rain > .55f && (thunT -= dt) < 0) {
      thunT = 25 + 45 * uni();
      far(SX_THUNDER, (.25f + .35f * uni()) * in.rain, .8f + .3f * uni(), .2f, .4f);
    }
    if (in.works > .01f && (workT -= dt) < 0) {
      if (uni() < .35f) workKind = (int)(uni() * 2.99f);
      workT = workKind == 0 ? 2.7f + 2 * uni() * (uni() < .4f ? 4 : 0) : 2.2f + 3 * uni();
      spawn(workKind == 0   ? SX_JACKHAMMER
            : workKind == 1 ? SX_HAMMER
                            : SX_SAW,
            .30f * in.works, clampf(in.worksPan + nz() * .1f, -1, 1), (.94f + .1f * uni()) * in.slow, 0, -1, .55f - .4f * in.works);
    }
    // a train under the pavement: it swells, clatters over the joints and is gone
    if ((subT -= dt) < 0) {
      subT = 38 + 50 * uni();
    }
    float k = 13 - (subT > 13 ? 13 : subT);
    subE = subT < 13 ? sinf(PI * k / 13) * sinf(PI * k / 13) : 0;
    if (subE * in.subway > .05f && (rail -= dt) < 0) {
      float v = .22f * subE * in.subway;
      rail = .92f;
      for (float t : {0.f, .10f, .34f, .44f}) spawn(SX_JOINT, v * (t > .3f ? .7f : 1), 0, .55f * in.slow, (int)(t * SR), -1, .6f);
    }
  }

  // ---- traffic, sirens ----
  void vehicles(int n) {
    for (int k = 0; k < RIDES; k++) {
      Ride &q = ride[k];
      q.in = in.ride[k];
      float g0 = q.gain, x[CH];
      const bool own = q.in.own;
      const float slow = in.slow, pan = own ? 0 : q.pan, gain = q.gain;
      if (!q.run_(x, n, [&](const Ride::Cue &c) {
            if (c.sfx == SX_JOINT && !own && gain < .30f) return;
            spawn(c.sfx, c.vol * std::min(1.f, gain * 1.2f), pan, c.pitch * slow, 0, -1, q.dull, own);
          }))
        continue;
      const float a = 1 - .955f * sqrtf(sat(q.dull));
      if (q.dull > .004f)
        for (int i = 0; i < n; i++) {
          q.lp1 += (x[i] - q.lp1) * a;
          q.lp2 += (q.lp1 - q.lp2) * a;
          x[i] = q.lp2;
        }
      else {
        q.lp1 = q.lp2 = x[n - 1];
      }
      add(x, n, g0, q.gain, pan, own ? .08f : .20f, own ? nl : wl, own ? nr : wr);
      if (q.hornE > .01f)
        for (int i = 0; i < n; i++) ech[i] += x[i] * q.gain * .25f * q.hornE;
    }
    for (int k = 0; k < 3; k++) {
      Siren &s = siren[k];
      s.in = in.siren[k];
      float x[CH];
      if (!s.run(x, n)) continue;
      const float a = 1 - .955f * sqrtf(sat(s.dull));
      for (int i = 0; i < n; i++) {
        s.lp1 += (x[i] - s.lp1) * a;
        x[i] = s.lp1;
        ech[i] += x[i] * .30f;
      }
      add(x, n, 1, 1, s.pan, .30f, wl, wr);
    }
  }

  // ---- boom box and car radio ----
  template <class E>
  void tunes(int n, E &ease) {
    const float inv = 1.f / n;
    ease(sPan, in.boomPan, 9);
    ease(sTape, in.tape, 7);
    ease(sCut, lerpM(.16f, .72f, sat(in.boom)), 6);
    const int SN = songUp.load(std::memory_order_acquire) ? (int)song.size() : 0, st = station.load(std::memory_order_relaxed);
    const float dk = 1.9f * (1 - .7f * (1 - duck));
    const float b0 = ease(g[6], music ? in.boom : 0.f, 5);
    const float th0 = ease(themeG, in.theme, 1.6f);
    const bool box = (g[6] > 0 || themeG > .001f) && SN > 4;
    // turning the dial: a burst of static and a whistle that slides away
    if (st != heard) {
      heard = st;
      if (in.radio > .02f) tuneE = 1;
      mGain = 0;
      gone[0] += was[0];
      gone[1] += was[1];
    }
    const float r0 = ease(am.radio, st == ST_OFF ? 0 : in.radio, 7), t0 = tuneE;
    tuneE = std::max(0.f, tuneE - n / SR / .6f);
    ease(am.radioPan, in.radioPan, 8);
    ease(am.radioDull, in.radioDull, 6);
    const bool set = am.radio > .001f || r0 > .001f;
    float bl[CH], br[CH];
    if (box || (set && st == ST_TAPE)) {
      fm[0].set((themeG > .01f || (st == ST_TAPE && set) ? .72f : sCut) * 14000 + 700, .6f);
      fm[1].set(95, .7f);
      fm[2].set(2600, .8f);
      for (int i = 0; i < n; i++) {
        int p = (int)pos;
        float f = (float)(pos - p), a = song[p], b = song[(p + 1) % SN];
        pos += Tape::SR / SR * sTape;
        if (pos >= SN) pos -= SN;
        float m = fm[1].hp(fm[0].lp(a + (b - a) * f));
        bl[i] = m + fm[2].bp(m) * .30f;
      }
    }
    if (box)
      for (int i = 0; i < n; i++) {
        float m = bl[i] * (b0 + (g[6] - b0) * (i + 1) * inv) * .225f * dk;
        wl[i] += m * (1 - .6f * std::max(0.f, sPan));
        wr[i] += m * (1 + .6f * std::min(0.f, sPan));
        send[i] += m * .16f;
      }
    if (box && themeG > .001f)
      for (int i = 0; i < n; i++) {
        const float m = bl[i] * (th0 + (themeG - th0) * (i + 1) * inv) * .36f * dk;
        nl[i] += m;
        nr[i] += m;
        send[i] += m * .10f;
      }
    if (!set) {
      if (st == ST_OFF) am.radio = 0;
      was[0] = was[1] = 0;
      return;
    }
    if (st == ST_TAPE) {
      if (!SN) return;
      memcpy(br, bl, sizeof(float) * n);
    } else
      radio.read(bl, br, n, sTape);
    const float a = 1 - expf(-TAU * 16000 * powf(.018f, am.radioDull) / SR), pl = 1 - .7f * std::max(0.f, am.radioPan),
                pr = 1 + .7f * std::min(0.f, am.radioPan), wide = 1 - sat(am.radioDull * 3);
    fb[1].set(75, .7f);
    fb[2].set(75, .7f);
    fb[3].set(3400, .7f);
    const bool out = in.radioDull > .01f;
    for (int i = 0; i < n; i++) {
      mGain += (1 - mGain) * .0004f;
      float v = (r0 + (am.radio - r0) * (i + 1) * inv) * (st == ST_TAPE ? .42f : .50f) * dk, l = was[0] = bl[i] * mGain, r = was[1] = br[i] * mGain;
      l += gone[0];
      r += gone[1];
      gone[0] *= .985f;
      gone[1] *= .985f;
      if (t0 > 0) {
        float e = t0 + (tuneE - t0) * (i + 1) * inv;
        e = sinf(PI * sat(e));
        tuneP += (400 + 2600 * e * e) / SR;
        tuneP -= floorf(tuneP);
        float s = (fb[3].bp(nz()) * .5f + .10f * osc(tuneP)) * e;
        l = l * (1 - e) + s;
        r = r * (1 - e) + s;
      }
      l = fb[1].hp(l);
      r = fb[2].hp(r);
      if (wide < 1) {
        float m = (l + r) * .5f;
        l = m + (l - m) * wide;
        r = m + (r - m) * wide;
      }
      rl1[0] += (l - rl1[0]) * a;
      rl1[1] += (rl1[0] - rl1[1]) * a;
      rr1[0] += (r - rr1[0]) * a;
      rr1[1] += (rr1[0] - rr1[1]) * a;
      l = rl1[1] * v * pl;
      r = rr1[1] * v * pr;
      if (out) {
        wl[i] += l;
        wr[i] += r;
        send[i] += (l + r) * .1f;
      } else {
        nl[i] += l;
        nr[i] += r;
      }
    }
  }

  // ---- one-shots ----
  void shots(int n) {
    float dl[CH], dr[CH], ol[CH] = {}, orr[CH] = {}, ec[CH] = {}, sd[CH] = {};
    for (int i = 0; i < n; i++) {
      dl[i] = popL, dr[i] = popR;
      popL *= .985f;
      popR *= .985f;
    }
    for (auto &q : vs) {
      if (!q.d) continue;
      if (q.tied && in.below.volt <= 0 && q.pos > 2000) q.ends = true;  // the rail gun has gone off, or he has let go of it
      if (q.ends) {
        q.gl *= .97f, q.gr *= .97f;
        if (q.gl + q.gr < .002f) {
          q.d = nullptr;
          continue;
        }
      }
      int i = std::min(q.wait, n);
      q.wait -= i;
      const float step = q.step * clampf(in.slow / q.slow, .2f, 4), a = q.a, b = sat(q.a * 2.2f), gl = q.gl * .62f, gr = q.gr * .62f, eg = (gl + gr) * q.echo, sg = (gl + gr) * q.wet;
      float *l = q.near ? dl : ol, *r = q.near ? dr : orr;
      const float g = q.near ? 1 / .62f : 1;
      for (; i < n; i++) {
        const int p = (int)q.pos;
        if (p >= q.n) {
          q.d = nullptr;
          break;
        }
        const float f = q.pos - p, s = q.d[p] + (q.d[p + 1] - q.d[p]) * f;
        q.lp += (s - q.lp) * a;  // far off or behind something: two gentle slopes
        q.lp2 += (q.lp - q.lp2) * b;
        const float y = q.lp2;
        q.last = y;
        q.pos += step;
        l[i] += y * gl * g, r[i] += y * gr * g;
        ec[i] += y * eg, sd[i] += y * sg;
      }
    }
    for (int i = 0; i < n; i++) {
      nl[i] += dl[i] * .62f;
      nr[i] += dr[i] * .62f;
      wl[i] += ol[i];
      wr[i] += orr[i];
      ech[i] += ec[i];
      send[i] += sd[i];
    }
  }
};
// ---- the game's side of the sound --------------------------------------------
// Runs on the main thread. Every sound the simulation asks for is written into a diary with its time and place; once a picture the new entries are placed
// around the camera and handed to the mixer (45h_ears). A replay reads the same entries again at its own pace.
struct Audio : Mixer {
  enum Where { AT_HERO, AT_PLACE, AT_SCREEN };
  struct Note {
    float t = 0;
    vec3 p;
    float vol = 0, pan = 0, pitch = 1;
    int16_t sfx = 0;
    int8_t where = 0;
  };
  enum { NOTES = 2048 };  // AT_SCREEN: menus and money, no place in the world and not part of a replay
  std::vector<Note> note = std::vector<Note>(NOTES);
  long notes = 0, told = 0;
  std::vector<std::thread> crew;
  std::atomic<int> job{0}, left{1};
  bool begun = false, below = false;  // below: the ears are in the subway, its places have nothing to do with the city's
  int serial = 0;
  float tuned = -99, genMs = 0;  // tuned: when the dial was last touched

  // Sounds the player makes himself, or that belong to the screen. Volume 1 is loud.
  void play(int sfx, float vol = 1, float pan = 0, float pitch = 1) {
    bool ui = sfx == SX_BANK || sfx == SX_CASH || sfx == SX_STAR || sfx == SX_TAPE || (sfx >= SX_PAGER && sfx <= SX_CHECKPOINT);
    jot({gTime, hero.p, vol, pan, pitch, (int16_t)sfx, (int8_t)(ui ? AT_SCREEN : AT_HERO)});
  }
  // Sounds that happen somewhere. vol is how loud it is from a few steps away; distance, direction, walls and the time sound takes to arrive are worked out
  // here.
  void at(int sfx, vec3 p, float vol = 1, float pitch = 1) {
    if (vol > .01f && (below || dot(p - hero.p, p - hero.p) < 700 * 700)) jot({gTime, p, vol, 0, pitch, (int16_t)sfx, AT_PLACE});
  }
  // A footfall at speed v on a kind of ground.
  void step(int surf, bool wet, float v) { play(stepSfx(surf, wet), .21f + .045f * v, 0, .94f + .012f * v); }
  static int stepSfx(int surf, bool wet) {
    return wet ? SX_STEP_WET : surf == SF_METAL ? SX_STEP_METAL : surf == SF_WOOD ? SX_STEP_WOOD : surf == SF_GRASS || surf == SF_DIRT ? SX_STEP_SOFT : SX_STEP;
  }
  void jot(const Note &q) { note[notes++ % NOTES] = q; }
  void push(const Ev &e) {
    uint32_t h = head.load(std::memory_order_relaxed);
    if (h - tail.load(std::memory_order_acquire) >= QN) return;
    ring[h % QN] = e;
    head.store(h + 1, std::memory_order_release);
  }

  // The dial. Station 0 is off, the last one is the skate tape.
  const char *stationName() const { return ST_NAME[station]; }
  const char *stationStyle() const { return ST_STYLE[station]; }
  void tune(int st) {
    station = st;
    tuned = gTime;
    radio.want.store(++serial << 8 | st, std::memory_order_release);
  }
  // The B key: the next station at the wheel, the tape on or off anywhere else.
  void button() {
    if (hero.riding() && hero.veh >= 0 && cars.v[hero.veh].s().cls != VC_BICYCLE) {
      tune((station + 1) % ST_N);
      play(SX_CLICK, .25f, 0, 1.3f);
    } else
      music = !music;
  }

  // Hands the work of making every sound to a few threads and returns at once; each kind can be heard as soon as it is done. What is only heard below the
  // streets comes last, and one thread is enough for it: the others are needed for the city he starts in.
  void prepare() {
    if (begun) return;
    begun = true;
    born = std::chrono::steady_clock::now();
    left = SX_N + 3;
    int n = std::max(3, std::min(8, (int)std::thread::hardware_concurrency() - 2));
    for (int i = 0; i < n; i++)
      crew.emplace_back([this, i] {
        quickFloats();
        for (;;) {
          int k = job.load();
          if (k >= (i ? SX_PISTOL9 : SX_N) + 3) break;
          if (!job.compare_exchange_strong(k, k + 1)) continue;
          make(k);
          if (--left == 0) genMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - born).count();
        }
      });
  }
  void make(int k) {
    if (k == 0) {
      Tape t;
      t.build();
      song = std::move(t.out);
      songUp.store(true, std::memory_order_release);
    } else if (k < 3) {
      murmur(k - 1);
      if (++halves == 2) talkUp.store(true, std::memory_order_release);
    } else {
      k -= 3;
      auto t0 = std::chrono::steady_clock::now();
      Smith f;
      f.nz = Hiss(777 + k * 131);
      f.r = Rng(31 + k);
      bank[k] = f.get(k);
      up[k].store(true, std::memory_order_release);
      cost[k] = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
  }
  std::atomic<int> halves{0};
  float cost[SX_N] = {};
  std::chrono::steady_clock::time_point born;
  // Many people talking at once (two loops, one for each ear) and one person talking to another (a low and a high voice). The words are nonsense.
  void murmur(int half) {
    static const char *B[] = {"b'a", "d'e", "g'o", "m'I", "n'U", "s'o", "t'e", "k'a", "l'u", "r'i",
                              "w'e", "y'a", "f'o", "T'I", "v'e", "h'A", "S'u", "z'O", "p'E", "C'i"};
    static const char *E[] = {"", "n", "s", "m", "t", "l", "N", "r", "", ""};
    Rng r(71 + half);
    auto line = [&](int n) {
      std::string s;
      for (int i = 0; i < n; i++) {
        const char *b = B[r.i(20)];
        s += r.chance(.35f) ? b : std::string(1, b[0]) + b[2];
        s += E[r.i(10)];
        if (r.chance(.4f)) s += ' ';
      }
      return s;
    };
    auto lay = [&](Wave &w, float at, const Wave &x) {
      size_t i0 = (size_t)(at * SR);
      for (size_t i = 0; i < x.size(); i++) w[(i0 + i) % w.size()] += x[i];
    };  // loops: what runs over the end begins again at the start
    for (int k = 0; k < 2; k++) {
      Mouth m(900 + half * 10 + k);
      Wave w((size_t)((k ? 13.f : 7.3f - half * .6f) * SR), 0.f);
      const float D = w.size() / SR;
      const int crowd = k ? 1 : 11;
      for (int c = 0; c < crowd; c++) {
        bool hi = k ? half == 1 : r.chance(.5f);
        Mouth::Voice q{hi ? r.r(185, 255) : r.r(95, 145), hi ? r.r(1.12f, 1.2f) : r.r(.92f, 1.04f), r.r(.95f, 1.35f), .05f, 1.5f};
        float t = k ? .1f : r.r(0, 1.5f);
        while (t < D - (k ? 1.7f : 0)) {
          Wave x((size_t)(4 * SR), 0.f);
          float e = m.say(x, 0, line(3 + r.i(9)).c_str(), q, r.r(.5f, 1));
          lay(w, t, x);
          t += e + r.r(.25f, k ? 1.6f : .9f);
        }
      }
      float s = 0;
      for (float x : w) s += x * x;
      s = .11f / sqrtf(s / w.size() + 1e-9f);
      for (float &x : w) x = tanhf(x * s * .9f);
      babble[k * 2 + half] = std::move(w);
    }
  }
  bool settled() const { return left <= 0; }
  void join() {
    for (auto &t : crew) t.join();
    crew.clear();
  }
  void render(float *L, float *Rr, int n) {
    while (!unit && !settled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    Mixer::render(L, Rr, n);
  }  // offline: waits for the sounds to be made
#ifdef __APPLE__
  static OSStatus cb(void *self, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32, UInt32 n, AudioBufferList *io) {
    if (io->mNumberBuffers < 2) {
      for (UInt32 i = 0; i < io->mNumberBuffers; i++) memset(io->mBuffers[i].mData, 0, io->mBuffers[i].mDataByteSize);
      return noErr;
    }
    ((Audio *)self)->Mixer::render((float *)io->mBuffers[0].mData, (float *)io->mBuffers[1].mData, (int)n);
    return noErr;
  }
  // Tells an output unit where the samples come from and what they look like. The unit converts them to whatever the device runs at, also when the player plugs
  // in something else.
  bool wire(AudioUnit u) {
    AURenderCallbackStruct rc = {cb, this};
    AudioStreamBasicDescription f = {
        SR, kAudioFormatLinearPCM, (UInt32)kAudioFormatFlagsNativeFloatPacked | (UInt32)kAudioFormatFlagIsNonInterleaved, 4, 1, 4, 2, 32, 0};
    return !AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &rc, sizeof rc) &&
           !AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
  }
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(nullptr, &d);
    if (!c || AudioComponentInstanceNew(c, &unit)) {
      unit = nullptr;
      return;
    }
    if (!wire(unit) || AudioUnitInitialize(unit) || AudioOutputUnitStart(unit)) {
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
  }
  void stop() {
    if (unit) {
      AudioOutputUnitStop(unit);
      AudioUnitUninitialize(unit);
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
    job = SX_N + 3;
    join();
    radio.stop();
  }
#elif defined(_WIN32)
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    unit = plat::soundStart([](void *self, float *l, float *r, int n) { ((Audio *)self)->Mixer::render(l, r, n); }, this, (int)SR);
  }
  void stop() {
    if (unit) plat::soundStop(unit);
    unit = nullptr;
    job = SX_N + 3;
    join();
    radio.stop();
  }
#elif defined(__linux__)
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    if (snd_pcm_open(&unit, "default", SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK) < 0) {
      fprintf(stderr, "Audio disabled: could not open ALSA default device.\n");
      unit = nullptr;
      return;
    }
    unsigned int rate = (unsigned int)SR;
    if (snd_pcm_set_params(unit, SND_PCM_FORMAT_S16, SND_PCM_ACCESS_RW_INTERLEAVED, 2, rate, 1, 50000) < 0) {
      fprintf(stderr, "Audio disabled: could not configure ALSA PCM.\n");
      snd_pcm_close(unit);
      unit = nullptr;
      return;
    }
    audioRun = true;
    audioThread = std::thread([this]() {
      quickFloats();
      constexpr int N = 512;
      float L[N], Rr[N];
      int16_t out[N * 2];
      using Clock = std::chrono::steady_clock;
      const auto period = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(N / (double)SR));
      auto due = Clock::now();
      while (audioRun.load(std::memory_order_relaxed)) {
        Mixer::render(L, Rr, N);
        for (int i = 0; i < N; i++) {
          float l = std::max(-1.f, std::min(1.f, L[i]));
          float r = std::max(-1.f, std::min(1.f, Rr[i]));
          out[i * 2] = (int16_t)(l * 32767.f);
          out[i * 2 + 1] = (int16_t)(r * 32767.f);
        }
        const int16_t *p = out;
        snd_pcm_uframes_t left = N;
        while (left && audioRun.load(std::memory_order_relaxed)) {
          snd_pcm_sframes_t written = snd_pcm_writei(unit, p, left);
          if (written == -EAGAIN || written == 0) {
            // Keep the wait bounded even when the device is suspended or unplugged.
            written = snd_pcm_wait(unit, 20);
            if (written >= 0) continue;
          }
          if (written < 0) {
            if (written == -EINTR) continue;
            if ((written == -EPIPE || written == -ESTRPIPE) && snd_pcm_prepare(unit) >= 0) continue;
            fprintf(stderr, "Audio output stopped: %s\n", snd_strerror((int)written));
            return;
          }
          p += written * 2;
          left -= (snd_pcm_uframes_t)written;
        }
        // Some virtual outputs accept samples as fast as the mixer can make them.
        // Allow a 3-period lead, so a real device can still fill its buffer.
        due = std::max(due + period, Clock::now());
        std::this_thread::sleep_until(due - 3 * period);
      }
    });
  }
  void stop() {
    audioRun = false;
    if (audioThread.joinable()) audioThread.join();
    if (unit) {
      snd_pcm_drop(unit);
      snd_pcm_close(unit);
      unit = nullptr;
    }
    job = SX_N + 3;
    join();
    radio.stop();
  }
#endif
  ~Audio() { stop(); }
};
static Audio snd;
// ---- the ears ----------------------------------------------------------------
// Once a picture this looks at the Snap on screen and writes down what can be heard from the camera: which engines, how far, behind which walls, what the place
// sounds like. It reads the live world only for things that do not move, so a replay sounds as it looks.
struct Ears {
  struct Track {
    uint32_t gen = 0;
    vec3 p, v;
    float acc = 0, load = 0, rpm = 0, crank = 0, pedal = 0, skid = 0, scrape = 0, wall = 0, score = 0, d = 0, sp = 0, still = 0, lean = 0;
    int gear = 0, horn = 0;
    bool seen = false, shift = false;
  };  // skid, scrape: fed by the diary, they die away by themselves. wall: 1 when something solid stands between. horn: 1 heard, -1 left out, 0 silent. still:
      // seconds at rest, lean: seconds of this honk, a long one is a stuck horn and always heard
  struct Person {
    int id = -1, pose = 0;
    float ph = 0, quiet = 0, cry = -1;
  };  // cry: seconds until a frightened person finds his voice, so a crowd does not scream as one
  Track tr[VEH_MAX];
  Person who[NPC_N];
  float lastT = -1, wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f, strokeT = 0, screamT = 0, dive = 0;
  int tick = 0, look_ = 0, ground = 0, radioCar = -1, wasIn = -1;
  uint32_t radioGen = 0;
  int dial[VEH_MAX] = {};
  uint32_t dialGen[VEH_MAX] = {};
  bool mute = false, rode = false, wasReplay = false;
  vec3 eye, right{0, 0, 1}, lastPos;
  Rng r{606};
  // Some sounds are rationed. A few horns, voices and wings are a city; forty a minute from the same six samples are a machine. rate: per second; urgent ones
  // may run into debt.
  struct Ration {
    float n, most, rate;
    void fill(float dt) { n = std::min(most, n + rate * dt); }
    bool take(float urgent = 0) {
      if (n < 1 - urgent) return false;
      n -= 1;
      return true;
    }
  } horns{2, 2, .28f}, voices{3, 3, .55f}, wings{1, 1, .35f}, sparks{2, 2, 5}, bangs{4, 4, 9};
  Audio::Note lately[8];
  int late = 0;
  float busy = 0, airWall = 0, copT = 4;
  bool title = false, away = false;
  vec3 airP, airV;  // busy: how much has just gone off; the more, the less each new bang adds
  struct Spot {
    float g = 0, pan = 0;
  } near_[3], works;
  float grate = 0, water = 0, height = 0;
  int site = -1;

  static float fall(float d, float ref) { return 1 / (1 + (d / ref) * (d / ref)); }
  float pan(vec3 p, float soft = 3) const {
    vec3 d = p - eye;
    return clampf(dot(d, right) / (len(d) + soft), -.85f, .85f);
  }
  float hidden(vec3 p) const {
    vec3 d = p - eye;
    float L = len(d);
    return L < 3 ? 0.f : W.ray(eye, d / L, L - 1.6f) < L - 1.7f ? 1.f : 0.f;
  }
  // How far a one-shot carries, in metres to half its loudness.
  static float reach(int s) {
    switch (s) {
      case SX_ROCKETBANG:
        return 65;
      case SX_PISTOL9:
        return 38;
      case SX_SMG9:
        return 34;
      case SX_PUMP:
        return 46;
      case SX_LAUNCH:
      case SX_RAILSHOT:
        return 42;
      case SX_BOSS:
      case SX_TRAINHORN:
        return 48;
      case SX_YELL:
      case SX_SCREECH:
      case SX_TILES:
      case SX_TRAINHIT:
      case SX_BRAKES:
      case SX_GLASSPANE:
        return 24;
      case SX_TILE1:
      case SX_TILE2:
      case SX_TILE3:
      case SX_TILE4:
      case SX_PA:
      case SX_CHIME:
      case SX_DOORS:
      case SX_SAWSTART:
      case SX_RAILCHARGE:
        return 18;
      case SX_GROAN1:
      case SX_GROAN2:
      case SX_GROAN3:
      case SX_GROAN4:
      case SX_GROAN5:
      case SX_GROAN6:
        return 7;
      case SX_CASING1:
      case SX_CASING2:
      case SX_CASING3:
      case SX_SHELLCASE:
      case SX_STEP_TILE:
      case SX_SHUFFLE:
      case SX_DRIP:
      case SX_RAT:
      case SX_DRYFIRE:
      case SX_SHELLIN:
        return 4;
      case SX_BOOM:
        return 65;
      case SX_SHOT:
        return 38;
      case SX_SMG:
        return 32;
      case SX_CRASH:
        return 22;
      case SX_GLASS:
      case SX_SCREAM:
      case SX_WHISTLE:
        return 15;
      case SX_BACKFIRE:
        return 18;
      case SX_HORN:
        return 30;
      case SX_STEP:
      case SX_STEP_SOFT:
      case SX_STEP_METAL:
      case SX_STEP_WOOD:
      case SX_STEP_WET:
        return 3.2f;
      case SX_CLICK:
      case SX_RELOAD:
      case SX_SWING:
        return 5;
      case SX_BLOWOUT:
        return 20;
      case SX_CHATTER:
        return 7;
      case SX_PHONE:
        return 14;
      case SX_ROCKET:
        return 42;
      case SX_RUBBLE:
        return 34;
      case SX_GROAN:
        return 26;
      case SX_SPLINTER:
        return 16;
      case SX_CHIP:
        return 9;
      default:
        return 11;
    }
  }

  // Turns one entry of the diary into something to play.
  void tell(const Audio::Note &q, const Snap &s, float slow, bool rp) {
    if (q.sfx != SX_SHOT && q.sfx != SX_SMG && q.where != Audio::AT_SCREEN) {
      for (Audio::Note &o : lately)
        if (o.sfx == q.sfx && fabsf(q.t - o.t) < .07f && dot(o.p - q.p, o.p - q.p) < 4) {
          if (q.vol < o.vol * 1.4f) {
            o.t = q.t;
            return;
          }
          o.t = -9;
        }
      lately[late++ & 7] = q;
    }  // the same thing knocking again at once is one knock
    float vol = q.vol, pn = q.pan, dull = 0, wait = 0, pitch = q.pitch;
    int sfx = q.sfx, var = -1;
    const bool world = q.where == Audio::AT_PLACE || (rp && q.where == Audio::AT_HERO);
    if (world && (sfx == SX_SHOT || sfx == SX_SMG)) vol *= .8f;
    if (world) {
      float d = std::max(0.f, len(q.p - eye) - (rp ? 2.f : 4.f)), rf = reach(sfx);
      vol *= fall(d, rf);
      if (vol < .004f) return;
      pn = pan(q.p) * smooth(1, 8, d + 2);
      dull = sat((d - 12) / 260) * .8f;
      if (d > 5 && hidden(q.p + vec3{0, .6f, 0}) > 0) {
        dull += .30f;
        vol *= .72f;
      }
      if (d > 12) wait = d / 340;
    }
    if (sfx == SX_SKID || sfx == SX_SCRAPE_CAR || sfx == SX_SCRAPE) {
      int b = -1;
      float bd = 6;
      for (int i = 0; i < VEH_MAX; i++)
        if (tr[i].seen) {
          float d = len(s.veh_[i].p - q.p);
          if (d < bd) {
            bd = d;
            b = i;
          }
        }
      if (sfx != SX_SCRAPE || (b >= 0 && q.where == Audio::AT_PLACE)) {
        if (b >= 0) {
          float &e = sfx == SX_SKID ? tr[b].skid : tr[b].scrape;
          e = std::max(e, sat(q.vol * (sfx == SX_SKID ? 1.7f : 1.5f)));
        }
        return;
      }
    }  // sliding and scraping are kept up by the vehicle itself
    if (world && (sfx == SX_HORN || sfx == SX_SHOUT || sfx == SX_SCREAM || sfx == SX_FLUTTER)) {
      if (sfx == SX_HORN)
        for (const Track &t : tr)
          if (t.seen && t.d < 60 && dot(t.p - q.p, t.p - q.p) < 30) return;  // this near the car blows its own
      if (sfx == SX_SCREAM)
        for (int i = 0; i < NPC_N; i++)
          if (who[i].id >= 0 && dot(s.npc[i].p - q.p, s.npc[i].p - q.p) < 2) {
            who[i].cry = -1;
            who[i].quiet = 5;
            screamT = .6f;
          }  // and does not cry out a second time by himself
      if (!(sfx == SX_HORN ? horns : sfx == SX_FLUTTER ? wings : voices).take(vol > .28f ? 1.5f : 0)) return;
    } else if (world && (sfx == SX_CRASH || sfx == SX_THUD || sfx == SX_GLASS) && !bangs.take(vol > .4f ? 3.f : 0))
      return;
    else if (sfx == SX_RICO && !sparks.take())
      return;
    const float lp = slow * pitch;
    auto go = [&](int f, float v, float pa, float pi, float w, int k) {
      if (world) {
        v /= sqrtf(1 + busy);
        busy += v * v * 1.6f;
      }
      snd.push({f, k, v, pa, pi, dull, (int)((wait + w) / slow * Audio::SR), !world});
    };
    switch (sfx) {
      case SX_CHEER:
      case SX_OOH:
        go(sfx, vol, clampf(pn - .7f, -1, 1), lp, 0, 0);
        go(sfx, vol, clampf(pn + .7f, -1, 1), lp * .97f, .011f, 1);
        return;
      case SX_SHOUT:
      case SX_SCREAM: {
        const bool hi = pitch > 1.2f;
        const int n = sfx == SX_SHOUT ? Noises::VOX : 4;
        var = (hi ? n : 0) + r.i(n);
        go(sfx, vol, pn, (hi ? pitch / 1.6f : pitch) * slow * r.r(.95f, 1.06f), 0, var);
        return;
      }
      case SX_CRASH: {
        const int c = q.vol < .5f ? 0 : q.vol < .85f ? 2 : 4;
        go(sfx, vol * (c == 0 ? .75f : c == 2 ? 1.f : 1.25f), pn, lp, 0, c + r.i(2));
        if(c==4)go(SX_DEBRIS,vol*.18f,pn,r.r(.88f,1.03f)*slow,.17f,-1);
        return;
      }
      case SX_RICO:
        go(sfx, vol, pn, lp, 0, r.chance(.22f) ? 3 + r.i(2) : r.i(3));
        return;  // wall chips, with an occasional passing rush
      case SX_BOOM:
        go(sfx, vol, pn, lp, 0, -1);
        go(SX_DEBRIS,vol*.22f,pn,.84f*slow,.57f,-1);
        return;
      default:
        go(sfx, vol, pn, lp, 0, var);
    }
  }

  // A vehicle's state from two pictures of it. Cars on rails have no engine of their own, so they get a gearbox here.
  void drive(Track &t, const VehS &v, float dt) {
    const VehSpec &q = VEH[v.kind];
    const MotorSpec &m = MOTOR[v.kind];
    if (t.gen != v.gen || !t.seen) {
      t = Track();
      t.gen = v.gen;
      t.p = v.p;
      t.rpm = m.idle;
    }
    t.seen = true;
    if (dt > 1e-4f) {
      vec3 nv = (v.p - t.p) / dt;
      if (len(nv) > 120) nv = t.v;
      const float k = 1 - expf(-14 * dt), o = t.sp;
      t.v = lerpM(t.v, nv, k);
      t.sp = len(flat(t.v));
      t.still = t.sp < 1.5f ? t.still + dt : 0;
      t.lean = v.lights & VL_HORN ? t.lean + dt : 0;
      t.acc = damp(t.acc, (t.sp - o) / dt, 5, dt);
      t.p = v.p;
      t.pedal = damp(t.pedal, fabsf(v.ex[BX_CRANK] - t.crank) / dt, 6, dt);
      t.crank = v.ex[BX_CRANK];
      t.skid = std::max(0.f, t.skid - dt * 3);
      t.scrape = std::max(0.f, t.scrape - dt * 3.5f);
    }
    if (v.gear >= 0) {
      t.shift = t.gear != v.gear && t.gear > 0 && v.gear > 1;
      t.gear = v.gear;
      t.rpm = v.rpm;
      t.load = v.engine ? sat(fabsf(v.thr)) : 0;
      return;
    }
    const float want = t.acc > .25f ? .34f + t.acc * .20f : t.acc < -.6f ? 0 : .13f + .22f * sat(t.sp / q.vmax);
    t.load = damp(t.load, sat(want), 5, dt);
    static const float G[6] = {.15f, .28f, .44f, .63f, .82f, 1.05f};
    auto at = [&](int g) { return m.red * t.sp / (q.vmax * G[g]); };
    if (t.gear < 5 && at(t.gear) > m.red * lerpM(.44f, .74f, t.load))
      t.gear++;
    else if (t.gear > 0 && at(t.gear - 1) < m.red * lerpM(.34f, .52f, t.load))
      t.gear--;
    t.rpm = damp(t.rpm, std::max(m.idle * (1 + .5f * t.load * (t.sp < 2)), at(t.gear)), 9, dt);
  }

  void hear(const Snap &s, vec3 from, vec3 look, bool rp, bool paused, float rate, const std::function<bool(int)> &woman) {
    Scene &o = snd.post.put();
    o = Scene();
    snd.below = false;
    eye = from;
    vec3 f = norm(flat(look));
    right = {-f.z, 0, f.x};
    float dt = s.t - lastT;
    const float t0 = lastT;
    if (dt < 0 || dt > .25f) dt = 0;
    lastT = s.t;
    tick++;
    for (Ration *q : {&horns, &voices, &wings, &bangs, &sparks}) q->fill(dt);
    busy *= expf(-2.2f * dt);
    const float slow = rp ? clampf(powf(rate, .62f), .34f, 1) : 1, cold = paused ? 0.f : 1.f;
    o.slow = slow;
    o.tape = rp ? .72f : paused ? .5f : 1;
    o.master = away ? 0 : paused ? .36f : .85f;
    const bool own = (s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0 && s.veh_[s.veh].kind >= 0, brd = s.mode == PM_BOARD;
    const float sp = len(s.vel);

    // vehicles
    for (int i = 0; i < VEH_MAX; i++) {
      const VehS &c = s.veh_[i];
      if (c.kind < 0 || len(c.p - eye) > 480) {
        tr[i].seen = false;
        continue;
      }
      drive(tr[i], c, dt);
    }
    if (rp != wasReplay) {
      wasReplay = rp;
      snd.told = rp ? snd.told : snd.notes;
    }
    if (!rp) {
      for (long i = std::max(snd.told, snd.notes - Audio::NOTES); i < snd.notes; i++) tell(snd.note[i % Audio::NOTES], s, slow, false);
      snd.told = snd.notes;
    } else {
      for (long i = std::max(snd.told, snd.notes - Audio::NOTES); i < snd.notes; i++)
        if (snd.note[i % Audio::NOTES].where == Audio::AT_SCREEN) tell(snd.note[i % Audio::NOTES], s, 1, false);
      snd.told = snd.notes;
      if (dt > 0)
        for (long i = std::max(0L, snd.notes - Audio::NOTES); i < snd.notes; i++) {
          const Audio::Note &q = snd.note[i % Audio::NOTES];
          if (q.t > t0 && q.t <= s.t && q.where != Audio::AT_SCREEN) tell(q, s, slow, true);
        }
    }
    rides(o, s, own, rp, slow, cold);
    people(o, s, dt, slow, own, woman);
    place(o, s, brd, cold);
    wireless(o, s, own, rp);
    overhead(o, s, dt, slow, own && !rp, cold);
    if (own) {
      o.hum *= .55f;
      o.crowd *= .40f;
      o.subway = 0;
      for (float *q : {&o.birds, &o.leaves, &o.pigeons, &o.gulls, &o.crickets}) *q *= .6f;
    }
    if (title) {
      o.theme = 1;
      o.boom = 0;
      o.hum *= .6f;
      o.crowd *= .5f;
    }  // at the wheel the engine and the radio come first

    // the board, as it always sounded: speed, ground and grinding
    if (brd && !paused) {
      const bool gr = s.flags & SNF_GROUND;
      o.roll = gr ? sp * slow : 0;
      const Ground g = W.ground(s.pos.x, s.pos.z, s.pos.y + .1f);
      const bool plaza = fabsf(s.pos.x) < 44 && s.pos.z > 11 && s.pos.z < 45.5f;
      if (gr)
        ground = g.surf == SF_WOOD                                                      ? 3
                 : g.surf == SF_METAL                                                   ? 4
                 : g.surf == SF_BRICK                                                   ? 5
                 : g.surf != SF_CONCRETE && g.surf != SF_ASPHALT                        ? 0
                 : plaza                                                                ? s.pos.x < 0 ? 2 : 0
                 : s.pos.y > terrainY(s.pos.x, s.pos.z) + .05f || g.surf == SF_CONCRETE ? 1
                                                                                        : 0;
      o.under = ground;
      o.grind = s.flags & SNF_GRIND ? sat(sp / 6) * slow + .2f : 0;
      o.grindMetal = s.flags & SNF_METAL ? 1.f : 0.f;
      o.air = !(s.flags & (SNF_GROUND | SNF_GRIND | SNF_BAIL)) ? sat(sp / 8) : 0;
    }
    // wind in the ears: falling, flying off a ramp, or a motorcycle at speed
    dive = damp(dive, s.mode == PM_FOOT || s.mode == PM_RAGDOLL || (own && s.mode == PM_BIKE) ? sat((-s.vel.y - 5) / 22) : 0, 6, dt);
    o.fall = (dive + (own && s.mode == PM_BIKE ? .35f * sat((sp - 9) / 40) * sat((sp - 9) / 40) : 0)) * cold;
    if (s.mode == PM_SWIM && !paused) {
      strokeT -= dt * (.55f + sp * .5f);
      if (strokeT < 0) {
        strokeT = .80f;
        snd.push({SX_STROKE, -1, .20f + .10f * sat(sp / 2), r.r(-.3f, .3f), r.r(.9f, 1.12f) * slow, 0, 0, true});
      }
    }
    snd.post.send();
  }

  void rides(Scene &o, const Snap &s, bool own, bool rp, float slow, float cold) {
    for (int i = 0; i < VEH_MAX; i++) {
      Track &t = tr[i];
      if (!t.seen) {
        t.score = 0;
        continue;
      }
      const VehS &c = s.veh_[i];
      const bool big = c.kind == VK_TRUCK || c.kind == VK_BUS;
      t.d = len(c.p + vec3{0, .8f, 0} - eye);
      const float d = std::max(0.f, t.d - VEH[c.kind].half.x), a = fall(d, big                                           ? 11.f
                                                                           : c.kind == VK_MUSCLE || c.kind == VK_CHOPPER ? 10.f
                                                                                                                         : 7.5f) *
                                                                   smooth(170, 110, d);
      if ((i + tick) % 7 == 0) t.wall = t.d < 180 ? hidden(c.p + vec3{0, 1, 0}) : 1;
      const bool lit = c.lights & VL_HORN;
      if (!lit)
        t.horn = 0;
      else if (t.lean > 1.2f && t.d < 60)
        t.horn = 1;
      else if (!t.horn)
        t.horn = (own && i == s.veh) || (t.d < 60 && (!c.engine || (c.lights & VL_LEFT && c.lights & VL_RIGHT) || horns.take(t.d < 16 ? 1.5f : 0))) ? 1 : -1;
      t.score = a * (1 - .45f * t.wall) *
                ((c.engine ? .35f + .65f * std::max(t.load, sat(t.sp / 14)) : .15f * sat(t.sp / 3)) + (t.horn > 0 ? 2.f : 0) + t.skid + t.scrape);
      t.p = c.p;
    }
    static uint32_t slot[Audio::RIDES] = {};
    const int me = own ? s.veh : -1;
    slot[0] = me >= 0 ? s.veh_[me].gen : 0;
    auto idx = [&](uint32_t g) {
      if (g)
        for (int i = 0; i < VEH_MAX; i++)
          if (tr[i].seen && tr[i].gen == g) return i;
      return -1;
    };
    int best[Audio::RIDES - 1];
    int nb = 0;
    for (int k = 1; k < Audio::RIDES; k++)
      if (int i = idx(slot[k]); i >= 0) tr[i].score *= 1.4f;
    for (int n = 0; n < Audio::RIDES - 1; n++) {
      int b = -1;
      for (int i = 0; i < VEH_MAX; i++) {
        if (!tr[i].seen || i == me || tr[i].score < .0012f || (b >= 0 && tr[i].score <= tr[b].score)) continue;
        bool had = false;
        for (int j = 0; j < nb; j++) had |= best[j] == i;
        if (!had) b = i;
      }
      if (b < 0) break;
      best[nb++] = b;
    }
    for (int k = 1; k < Audio::RIDES; k++) {
      bool keep = false;
      for (int j = 0; j < nb; j++) keep |= slot[k] == tr[best[j]].gen;
      if (!keep) slot[k] = 0;
    }
    for (int j = 0; j < nb; j++) {
      bool in = false;
      for (int k = 1; k < Audio::RIDES; k++) in |= slot[k] == tr[best[j]].gen;
      for (int k = 1; !in && k < Audio::RIDES; k++)
        if (!slot[k]) {
          slot[k] = tr[best[j]].gen;
          in = true;
        }
    }
    const float wet = gEnv.wet;
    for (int k = 0; k < Audio::RIDES; k++) {
      const int i = idx(slot[k]);
      if (i < 0) continue;
      const Track &t = tr[i];
      const VehS &c = s.veh_[i];
      const bool mine = k == 0;
      RideIn &q = o.ride[k];
      q.key = t.gen;
      q.kind = c.kind;
      q.own = mine && !rp;
      q.engine = c.engine && waterY(c.p.x, c.p.z) < c.p.y + .5f;
      q.rpm = t.rpm;
      q.load = t.load;
      q.speed = t.sp;
      q.slip = std::max(t.skid, smooth(.30f, 1.0f, c.slide) * sat(t.sp / 4 + sat((t.rpm - 2500) / 3000)) * (VEH[c.kind].cls == VC_CAR));
      q.scrape = t.scrape;
      q.pedal = t.pedal;
      q.spray = wet;
      q.horn = t.horn > 0;
      q.beep = c.lights & VL_REVERSE;
      if (mine && !rp) {
        q.gain = c.kind == VK_SPORTBIKE ? .44f : c.kind == VK_SPORT ? .50f : c.kind == VK_MUSCLE || honda(c.kind) ? .60f : .85f;
        q.dull = 0;
        if (tr[i].shift && VEH[c.kind].cls == VC_CAR && cold > 0) snd.push({SX_SHIFT, -1, .10f + .10f * t.load, r.r(-.15f, .15f), r.r(.8f, .95f), 0, 0, true});
      } else {
        float d = std::max(0.f, t.d - VEH[c.kind].half.x), big = c.kind == VK_TRUCK || c.kind == VK_BUS        ? 11.f
                                                                 : c.kind == VK_MUSCLE || c.kind == VK_CHOPPER ? 10.f
                                                                                                               : 7.5f;
        q.gain = .85f * fall(d, q.horn ? 16.f : big) * smooth(170, 110, d);
        q.pan = pan(c.p);
        q.dull = sat(sat((d - 10) / 200) * .7f + .28f * t.wall);
      }
      q.gain *= cold * (mine && !rp ? .72f + .28f * powf(cold, 2) : 1);
      vec3 u = norm(c.p - eye);
      const float away = q.own ? 0 : dot(t.v - (own && !rp ? s.vel : vec3{}), u);
      q.dop = clampf(340 / (340 + away), .75f, 1.35f) * slow;
      if (mine || t.d < 25) {
        Ground g = W.ground(c.p.x, c.p.z, c.p.y + .4f);
        q.soft = g.surf == SF_GRASS || g.surf == SF_DIRT ? 1.f : 0.f;
      }
      q.deck = onBridge(c.p) ? 1.f : 0.f;
    }
    {
      float sum = 0;
      for (int k = 1; k < Audio::RIDES; k++) sum += o.ride[k].gain * o.ride[k].gain;
      if (const float most = me >= 0 && !rp ? .78f : 1.2f; (sum = sqrtf(sum)) > most)
        for (int k = 1; k < Audio::RIDES; k++) o.ride[k].gain *= most / sum;
    }  // a pack of cars at his bumper never covers his own engine
    int sb[3] = {-1, -1, -1};
    for (int n = 0; n < 3; n++)
      for (int i = 0; i < VEH_MAX; i++)
        if (tr[i].seen && s.veh_[i].lights & VL_SIREN && i != sb[0] && i != sb[1] && (sb[n] < 0 || tr[i].d < tr[sb[n]].d)) sb[n] = i;
    static uint32_t wail[3] = {};
    for (uint32_t &w : wail) {
      bool in = false;
      for (int n = 0; n < 3; n++)
        if (sb[n] >= 0 && tr[sb[n]].gen == w) {
          in = true;
          sb[n] = -1;
        }
      if (!in) w = 0;
    }
    for (int n = 0; n < 3; n++)
      if (sb[n] >= 0)
        for (uint32_t &w : wail)
          if (!w) {
            w = tr[sb[n]].gen;
            break;
          }
    float all = 0;
    for (int k = 0; k < 3; k++)
      if (int i = idx(wail[k]); i >= 0) {
        const Track &t = tr[i];
        SirenIn &q = o.siren[k];
        const bool mine = i == me && !rp;
        q.key = t.gen;
        q.gain = (mine ? .075f : .085f * powf(fall(t.d, 30), .6f)) * (1 - .8f * smooth(2, 5, t.still)) * cold;
        all += q.gain * q.gain;
        q.pan = mine ? 0 : pan(t.p);
        q.near = mine ? s.veh_[i].lights & VL_HORN : t.d < 42 && t.still < 1;
        q.dull = mine ? .12f : sat(sat(t.d / 420) * .7f + .30f * t.wall);
        q.dop = clampf(340 / (340 + (mine ? 0 : dot(t.v - (own ? s.vel : vec3{}), norm(t.p - eye)))), .75f, 1.35f) * slow;
      }
    if (all = sqrtf(all) / .075f; all > 1)
      for (SirenIn &q : o.siren) q.gain /= all;  // three of them wail together, not three times as loud
  }
  static bool onBridge(vec3 p) { return p.x < BR_X0 - 60 && p.x > BR_X2 && fabsf(p.z - BR_Z) < BR_OUT && p.y > 6; }

  // Feet, voices and the murmur of everybody around.
  void people(Scene &o, const Snap &s, float dt, float slow, bool own, const std::function<bool(int)> &woman) {
    float sum = 0, side = 0;
    int steps = 0, a = -1, b = -1;
    screamT -= dt;
    const bool deaf = own || len(s.vel) > 4.5f;
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &n = s.npc[i];
      Person &w = who[i];
      if (n.id < 0) {
        w.id = -1;
        continue;
      }
      const vec3 h = n.p + vec3{0, 1.5f, 0};
      const float d = len(h - eye);
      w.quiet -= dt;
      if (w.id != n.id) {
        w = {n.id, n.pose == PK_RAGDOLL ? 2 : 0, n.phase, r.r(0, 4), -1};
        continue;
      }
      const float k = 1 / (1 + (d / 13) * (d / 13));
      sum += k * (1 + .8f * n.talk + n.cheer);
      side += k * pan(h);
      if (n.talk > .3f && d < 16 && n.pose == PK_NONE) {
        if (a < 0 || d < len(s.npc[a].p - eye)) {
          b = a;
          a = i;
        } else if (b < 0 || d < len(s.npc[b].p - eye))
          b = i;
      }
      const bool fear = (n.pose == PK_RUN && n.b > .05f) || n.pose == PK_COWER;
      const int state = n.pose == PK_RAGDOLL ? 2 : fear ? 1 : 0;
      if (state != w.pose) {
        if (n.pose == PK_RAGDOLL && d < 60) snd.push({SX_THUD, -1, .5f * fall(d, 9), pan(h), r.r(1, 1.2f) * slow, 0, (int)(.28f * Audio::SR), false});
        if (fear || n.pose == PK_RAGDOLL) w.cry = n.pose == PK_RAGDOLL ? .05f : r.r(.1f, 1.6f);
        w.pose = state;
      }
      if (fear && w.cry < 0 && w.quiet < 0 && r.chance(dt * .3f)) w.cry = 0;
      if (w.cry >= 0 && (w.cry -= dt) < 0) {
        if (w.quiet < 0 && screamT < 0 && d < 60 && state && voices.take(d < 10 ? 1.f : 0)) {
          const bool hi = woman(i), loud = fear && r.chance(hi ? .75f : .35f);
          const int n4 = loud ? 4 : Noises::VOX;
          snd.push({loud ? SX_SCREAM : SX_SHOUT, (hi ? n4 : 0) + r.i(n4), (loud ? .85f : .6f) * fall(d, 24), pan(h), r.r(.94f, 1.08f) * slow, sat(d / 200),
                    (int)(d / 340 * Audio::SR), false});
          w.quiet = r.r(3, 8);
          screamT = r.r(.15f, .7f);
        }
      }
      const float step = PI;
      if (!deaf && d < 9 && n.speed > .4f && steps < 3 && n.pose != PK_RAGDOLL && floorf(n.phase / step) != floorf(w.ph / step) && fabsf(n.phase - w.ph) < 2) {
        steps++;
        const bool heel = woman(i) && n.id % 3 == 0 && n.speed < 2.5f;
        const Ground g = W.ground(n.p.x, n.p.z, n.p.y + .3f);
        snd.push({Audio::stepSfx(g.surf, gEnv.wet > .6f), -1, (.15f + .05f * n.speed) * fall(d, 3) * (heel ? 1.2f : 1), pan(n.p, 1),
                  (heel ? 1.45f : r.r(.92f, 1.1f)) * slow, 0, 0, false});
      }
      w.ph = n.phase;
    }
    o.crowd = .30f * sum / (sum + 11);
    o.crowdPan = sum > .01f ? clampf(side / sum, -.6f, .6f) * smooth(6, 1, sum) : 0;
    const int c[2] = {a, b};
    for (int k = 0; k < 2; k++)
      if (c[k] >= 0 && !own) {
        const NpcS &n = s.npc[c[k]];
        float d = len(n.p + vec3{0, 1.5f, 0} - eye);
        o.chat[k] = {(uint32_t)n.id + 1, woman(c[k]), .75f * fall(d, 2.6f) * sat(n.talk * 1.5f), pan(n.p, 1)};
      }
  }

  // The helicopter of the police, a car on fire, and the voices in a patrol car's radio.
  void overhead(Scene &o, const Snap &s, float dt, float slow, bool own, float cold) {
    if (s.law.heli) {
      if (dt > 1e-4f) {
        const vec3 v = (s.law.p - airP) / dt;
        airV = len(v) < 90 ? damp(airV, v, 6, dt) : vec3{};
        airP = s.law.p;
      }
      if (tick % 7 == 0) airWall = hidden(s.law.p);
      const vec3 d = s.law.p - eye;
      const float L = len(d);
      o.rotor = .30f * fall(L, 62) * (1 - .45f * airWall) * cold;
      o.rotorPan = pan(s.law.p) * .8f;
      o.rotorNear = sat(fall(L, 70) * (1 - .6f * airWall) * 1.4f);
      o.rotorDop = clampf(340 / (340 + dot(airV - (own ? s.vel : vec3{}), norm(d))), .8f, 1.25f) * slow;
    } else
      airP = eye;
    if (s.saw > .01f) {
      const vec3 p = s.sk.j[J_HAR];
      o.saw = s.saw * (.62f + .38f * s.rev) * fall(std::max(0.f, len(p - eye) - 3), 16) * cold;
      o.sawPan = pan(p) * .7f;
      o.sawRev = s.rev;
      o.sawLoad = s.load;
    }
    for (const auto &q : s.rocket)
      if (q.t >= 0) {
        const vec3 d = q.p - eye;
        const float g = fall(len(d), 24) * (q.t < 1.7f ? 1.f : .3f) * cold;
        if (g < o.jet) continue;
        o.jet = g;
        o.jetPan = pan(q.p);
        o.jetDop = clampf(340 / (340 + dot(q.d, norm(d)) * 105), .7f, 1.5f) * slow;
      }
    int cop = -1;
    for (int i = 0; i < VEH_MAX; i++)
      if (const Track &t = tr[i]; t.seen) {
        const VehS &c = s.veh_[i];
        if (c.lights & VL_FIRE) {
          const float a = fall(t.d, 9) * cold;
          if (a > o.fire) {
            o.fire = a;
            o.firePan = pan(c.p);
          }
        }
        if (c.kind == VK_POLICE && c.burn < .3f && t.d < 26 && (cop < 0 || t.d < tr[cop].d)) cop = i;
      }
    if (cop >= 0 && cold > 0 && (copT -= dt) < 0) {
      const bool mine = own && cop == s.veh;
      const float d = tr[cop].d;
      copT = r.r(5, 13);
      snd.push({SX_CHATTER, r.i(6), mine ? .30f : .34f * fall(std::max(0.f, d - 4), 7), mine ? .1f : pan(s.veh_[cop].p), r.r(.95f, 1.05f) * slow,
                mine ? 0 : .12f, 0, mine});
    }
  }

  // What the place itself sounds like.
  void place(Scene &o, const Snap &s, bool brd, float cold) {
    const vec3 p = eye;
    if (tick % 3 == 0 || tick < 8) {
      const int k = look_++ % 6;
      const float a = k * TAU / 6 + .35f;
      const float d = W.ray(p + vec3{0, 1.4f, 0}, yawDir(a), 120);
      wall[k] = d > 119 ? 200 : d;
      int in = 0;
      for (float w : wall) in += w < 45;
      street += (in / 6.f - street) * .2f;
    }
    for (int k = 0; k < 6; k++) o.wall[k] = wall[k];
    o.street = street;
    if (tick % 5 == 1) survey(p);
    const int ds = districtAt(s.pos);
    static const float CORE[] = {.80f, 1.0f, .90f, .95f, .82f, .75f, .72f, .55f, .30f, .32f, .45f, .35f},
                       FOLK[] = {.04f, .22f, .10f, .11f, .07f, .04f, .04f, .02f, .02f, 0, 0, 0};
    const float h = gEnv.hour, night = gEnv.night(), day = 1 - night, late = h > 12 ? 0 : smooth(.2f, 2.2f, h) * smooth(6.5f, 5, h);
    int moving = 0;
    for (const Track &t : tr) moving += t.seen && t.sp > 1.5f && t.d < 130;
    o.day = day;
    o.core = CORE[ds];
    o.hum = CORE[ds] * (1.12f - .22f * night - .32f * late) * (.80f + .030f * std::min(moving, 18)) * (1 + .35f * gEnv.wet) * lerpM(1, .8f, smooth(8, 60, p.y)) *
            cold;
    o.crowd = (o.crowd + FOLK[ds] * (1 - .30f * night) * (1 - .8f * late) * (1 - .8f * gEnv.rain)) * cold;
    const float north = smooth(PARK_Z1 + 30, PARK_Z1 - 60, p.z) * smooth(PARK_X0 - 30, PARK_X0 + 40, p.x) * smooth(PARK_X1 + 30, PARK_X1 - 40, p.x),
                jersey = ds == DS_JERSEY ? smooth(NJ_SHORE, NJ_TOP - 80, p.x) : 0,
                dw = std::min(std::min(fabsf(p.x - SHORE_W), fabsf(p.x - SHORE_E)), fabsf(p.x - NJ_SHORE)), over = inRiver(p.x) ? 1.f : 0.f,
                shore = std::max(over, smooth(170, 15, dw));
    const bool bridge = onBridge(p);
    const float dry = 1 - gEnv.rain, dawn = 1 + .8f * smooth(4.5f, 5.8f, h) * smooth(9.5f, 7, h);
    o.birds = std::min(2.2f, 1.6f * (north * 1.0f + jersey * .7f + .07f) * std::max(day, smooth(4.3f, 5.2f, h) * smooth(12, 11, h)) * dawn * dry);
    o.leaves = (.10f + north * 1.05f + jersey * .75f) * (.6f + .4f * day) * (1 + .8f * gEnv.rain);
    o.gulls = shore * day * dry;
    o.water =
        std::max(1.4f * shore * smooth(75, 8, over > 0 ? 0 : dw) * smooth(26, 4, p.y), north * smooth(POND_R + 25, POND_R, len(vec2{p.x, p.z} - POND)) * .5f);
    o.crickets = (north + jersey * .9f) * smooth(.6f, 1, night) * dry;
    o.wind = .05f + .30f * over + (bridge ? .35f * smooth(5, 40, p.y) : 0) + .35f * smooth(12, 60, p.y) + .22f * gEnv.rain;
    o.rain = gEnv.rain;
    o.wet = gEnv.wet;
    int pg = 0;
    for (const BirdS &b : s.bird) pg += dot(b.p - p, b.p - p) < 30 * 30 && b.p.y > -50 && len(b.p) > .1f;
    o.pigeons = sat(pg / 7.f) * day * cold;
    o.hydrant = near_[0].g;
    o.hydrantPan = near_[0].pan;
    o.fountain = near_[1].g;
    o.fountainPan = near_[1].pan;
    o.steam = near_[2].g;
    o.steamPan = near_[2].pan;
    o.subway = grate;
    const bool shift = h > 7.2f && h < 17.8f;
    o.works = shift ? works.g * cold : 0;
    o.worksPan = works.pan;
    const vec3 bb{-10, 1, 22.8f};
    const float d = len(bb - eye), box = fall(d, 9);
    o.boom = brd ? std::max(.02f + .98f * box, .55f * smooth(6, 26, d)) : .85f * box * smooth(75, 30, d);
    vec3 q = bb - eye;
    o.boomPan =
        clampf(dot(q, right) / (len(q) + 4), -.7f, .7f) * (brd ? smooth(60, 26, d) : 1);  // the tape: the boom box in the plaza, and a walkman further away
  }
  // The slower questions: grates, hydrants, building sites. A few times a second is enough.
  void survey(vec3 p) {
    float g[3] = {};
    vec3 at[3];
    for (const Emitter &e : W.emit) {
      int k = e.kind == 0 ? 0 : e.kind == 1 || e.kind == 4 ? 1 : e.kind == 2 ? 2 : -1;
      if (k < 0) continue;
      vec3 d = e.p - p;
      if (fabsf(d.x) + fabsf(d.z) > 90) continue;
      float a = fall(len(d), k == 2 ? 3.2f : e.kind == 4 ? 4.f : 6.f);
      if (a > g[k]) {
        g[k] = a;
        at[k] = e.p;
      }
    }
    for (int k = 0; k < 3; k++) near_[k] = {g[k] < .004f ? 0 : g[k], g[k] > 0 ? pan(at[k]) : 0};
    float b = 0;
    vec3 w;
    for (const Prop &q : W.props)
      if (q.kind == PR_SHED || q.kind == PR_SAWHORSE) {
        vec3 d = q.p - p;
        if (fabsf(d.x) + fabsf(d.z) > 170) continue;
        const uint32_t h = (uint32_t)(int)(q.p.x * .02f) * 73856093u ^ (uint32_t)(int)(q.p.z * .02f) * 19349663u;
        if (h % 5 > 1) continue;
        float a = fall(len(d), 20);
        if (a > b) {
          b = a;
          w = q.p;
        }
      }
    works = {b < .03f ? 0 : b, b > 0 ? pan(w) : 0};  // two sheds in five have somebody at work behind them
    float dx = 99;
    if (p.x > SHORE_W && p.x < SHORE_E && p.z > PARK_Z1 && p.y < 12)
      dx = std::min(std::min(fabsf(p.x - avX(A8)), fabsf(p.x - avX(A6))), std::min(fabsf(p.x - avX(ALEX)), fabsf(p.x - bwayX(p.z))));
    grate = smooth(24, 7, dx);
  }

  // The set in the player's car: loud at the wheel, muffled through the doors when he has got out.
  void wireless(Scene &o, const Snap &s, bool own, bool rp) {
    if (!rp) {
      const int in = own && VEH[s.veh_[s.veh].kind].cls != VC_BICYCLE ? s.veh : -1;
      if (in >= 0 && in == wasIn && dialGen[in] == s.veh_[in].gen) {
        if (dial[in] != snd.station) {
          dial[in] = snd.station;
          mute = snd.station == ST_OFF;
        }
      }
      if (in >= 0 && (in != wasIn || s.veh_[in].gen != radioGen)) {
        const VehS &c = s.veh_[in];
        radioCar = in;
        radioGen = c.gen;
        if (dialGen[in] != c.gen) {
          static const int8_t TASTE[VK_N][3] = {{ST_CANDELA, ST_CHATTER, ST_CRATE},  {ST_CHATTER, ST_BLUE, ST_MIRROR},    {ST_MIRROR, ST_GUTTER, ST_CANDELA},
                                                {ST_MIRROR, ST_CRATE, ST_MIRROR},    {ST_GUTTER, ST_CRATE, ST_GUTTER},    {ST_CRATE, ST_CANDELA, ST_CHATTER},
                                                {ST_BLUE, ST_MIRROR, ST_BLUE},       {ST_CHATTER, ST_BLUE, ST_CRATE},     {ST_CANDELA, ST_GUTTER, ST_CHATTER},
                                                {ST_CHATTER, ST_CANDELA, ST_GUTTER}, {ST_BLUE, ST_CHATTER, ST_CANDELA},   {ST_MIRROR, ST_CRATE, ST_GUTTER},
                                                {ST_MIRROR, ST_CANDELA, ST_MIRROR},  {ST_BLUE, ST_MIRROR, ST_BLUE},        {ST_GUTTER, ST_MIRROR, ST_CHATTER},
                                                {ST_CRATE, ST_MIRROR, ST_CRATE},     {ST_MIRROR, ST_GUTTER, ST_CRATE},
                                                {ST_GUTTER, ST_GUTTER, ST_BLUE},     {ST_CANDELA, ST_MIRROR, ST_CANDELA}, {}};
          dialGen[in] = c.gen;
          dial[in] = mute ? (int)ST_OFF : rode ? TASTE[c.kind][c.gen % 3] : (int)ST_MIRROR;
          rode = true;
        }
        snd.tune(dial[in]);
      }
      wasIn = in;
    }
    if (radioCar < 0 || !tr[radioCar].seen || tr[radioCar].gen != radioGen) return;
    const VehS &c = s.veh_[radioCar];
    if (c.burn > .5f || waterY(c.p.x, c.p.z) > c.p.y + .9f) return;
    const bool closed = VEH[c.kind].cls == VC_CAR;
    int holes = 0;
    for (int g : {VP_GLASS_F, VP_GLASS_R, VP_GLASS_L, VP_GLASS_RT, VP_DOOR_FL, VP_DOOR_FR}) holes += c.broken >> g & 1;
    const float open = std::min(1.f, holes * .25f + sat(fabsf(c.door)) * .7f);
    if (own && s.veh == radioCar) {
      const bool hood = !rp && tr[radioCar].d < VEH[c.kind].half.x + .4f;  // the camera on the bonnet hears what the driver hears
      o.radio = closed ? hood ? 1.f : .85f : .62f;
      o.radioDull = closed ? rp ? .16f : 0 : .10f;
      if (closed) {
        o.inside = (hood ? .72f : .24f) * (1 - .8f * open);
        o.roof = gEnv.rain * (hood ? 1.f : .5f);
      }
      if (rp) o.radio *= .45f;
    } else {
      const float d = std::max(0.f, len(c.p + vec3{0, 1, 0} - eye) - 2);
      o.radio = d > 60 ? 0 : (.50f + .3f * open) * fall(d, 7) * smooth(60, 40, d);
      o.radioPan = pan(c.p) * smooth(1, 6, d);
      o.radioDull = sat((closed ? .62f : .25f) - .38f * open + d * .004f + .15f * tr[radioCar].wall);
    }
  }
};
static Ears ears;

// ---- below the streets: what its parts agree on --------------------------------
// The subway is a place of its own. While it is on, the city is neither simulated nor drawn. x runs along the platform (trains go towards +x), y is up with the
// platform at 0, z runs across. It is lit only by its own lamps: R.indoor is on.
namespace under {
static phys::Space space;  // cleared for every station
// The shape of every station. The platform runs from its back wall (z = -5.2) to the edge; behind the edge come the near track, a row of columns, the far track and
// the far wall. Tunnels go on past both ends. A train on the near track stops with its middle at x = 0 and its floor level with the platform.
static const float PLAT_X = 48, BACK_Z = -5.2f, EDGE_Z = 3.4f, TRACK_Z = 5.0f, MID_Z = 7.0f, FAR_TRACK_Z = 9.0f, FAR_Z = 10.7f, BED_Y = -1.1f, CEIL_Y = 4.3f, TUNNEL_X = 95;
static const float CAR_L = 15.6f, CAR_W = 2.9f, CAR_H = 3.0f, CAR_GAP = .5f;  // five cars; CAR_H from the floor to the roof outside
static const int CARS = 5;
static const float RAIL3_Z = 6.35f, RAIL3_FAR_Z = 7.65f, RAIL3_Y = -.86f;  // the live rail beside each track and the height of its top. Whoever touches it below that height gets it
enum Phase { OFF, DOWN, READY, FIGHT, CLEAR, BOARD, RIDE, DEAD, UP };
// DOWN: walking down from the street (a second or two of black). READY: a short count before a wave. CLEAR: nobody left, the train is called, shop and exit are open.
// BOARD: he stands in the car and the doors close. RIDE: between stations. DEAD: the pay slip. UP: going back to the street.
enum Arm { AR_BAT, AR_PISTOL, AR_SMG, AR_SHOTGUN, AR_SAW, AR_RPG, AR_RAIL, AR_N };  // RAIL: the last thing to unlock, a gun built from the third rail that throws lightning
enum Kind { Z_SHAMBLER, Z_RUNNER, Z_BRUTE, Z_SPITTER, Z_CRAWLER, Z_BURSTER, Z_ARMOR, Z_BOSS, Z_N };
enum Part { ZP_HEAD, ZP_CHEST, ZP_BELLY, ZP_ARML, ZP_ARMR, ZP_LEGL, ZP_LEGR, ZP_N };
enum User { U_NONE, U_STATION, U_TRAIN, U_PROP, U_SHARD, U_ZED, U_GIB, U_ME, U_CASING };  // phys::Spec::user of whoever made the body; sub is the owner's own index

struct Stats {  // what the upgrades change; 1 is a new cleaner
  float damage = 1, rate = 1, mag = 1, reload = 1, recoil = 1, hp = 100, armor = 0, regen = 0, speed = 1, fuel = 1, saw = 1, rocketR = 1, pay = 1, crit = .05f;
  int rockets = 3, revive = 0;
};
struct Me {
  vec3 p, v;                 // the feet
  float yaw = 0, pitch = 0;  // pitch > 0 looks down, as in ModeCam
  float hp = 100, armor = 0, hurtT = 9, hurtYaw = 0, shake = 0, eyeH = 1.66f, stepPh = 0, landed = 0, fov = 1.22f;
  float kickP = 0, kickY = 0, kickR = 0;  // what recoil adds to the view, radians
  bool ground = true, crouch = false, sprint = false, frozen = false;  // frozen: a screen is open or a scene plays
  uint32_t body = 0;                                                   // phys walker
  float stamina = 1;                                                   // 0..1, for sprinting
  float grab = 0;  // 0 free, up to 1: how tightly one of them holds him. Shaking the mouse, firing and hitting loosen it
  vec3 eye() const { return p + vec3{0, eyeH, 0}; }
  vec3 look() const {
    const float y = yaw + kickY, q = pitch - kickP;
    return norm(yawDir(y) * cosf(q) + vec3{0, -sinf(q), 0});
  }
};
struct Run {  // one descent
  Phase phase = OFF;
  float t = 0;  // seconds in this phase
  int station = 0, wave = 0, stop = 0;  // station: index into the list of stations. wave counts from 1, stop: how many trains he has taken
  int kills = 0, heads = 0, combo = 0, best = 0;
  float comboT = 0;
  long pay = 0, bill = 0;  // earned and not yet banked; what he has broken
  uint32_t seed = 1;
  int left = 0, total = 0;  // of this wave: who still stands or is still to come, and how many it was at the start
  float slow = 1;           // speed of the world below 1 while a wave's last one falls. Everybody's dt has it in already
  long lost = 0;            // what dying or running has cost him
  bool on() const { return phase != OFF; }
};
struct Career {  // what outlives a descent; saved with the game
  int level[24] = {};  // of each upgrade
  unsigned arms = 1u << AR_BAT | 1u << AR_PISTOL;
  int shifts = 0, best = 0, deaths = 0;  // best: the furthest wave
  long kills = 0, earned = 0;
  float stars = 4.2f;  // what Marcy thinks of him
  long slain[Z_N] = {};  // kills of each kind, for the field guide
  unsigned told = 0;     // which hints he has had, a bit each
};
struct Job {  // what HEADHUNT has for him, up in the city
  enum State { NONE, OFFERED, TAKEN } state = NONE;
  int station = 0, note = 0;  // note: which text goes with it
  long pay = 0;               // paid on top once the first wave is cleared
  float left = 0;             // seconds until the offer lapses
  int danger = 2;             // 1..5, what the card promised: a higher one starts with more of them
};
struct ZHit {
  int z = -1;  // index, -1 nobody
  Part part = ZP_CHEST;
  float t = 1e9f;
  vec3 p, n;
};
static Stats st;
static Me me;
static Run run;
static Run lastRun;  // the descent that ended last, as it stood on the stairs; its phase is OFF once Marcy has read it
static Career career;
static Job job;
static Rng rnd{2002};
static float bodyMix = 1;  // while drawing: the mix for space.get(), the same that every draw() is handed

// the app on his phone. In gridlock.cpp next to the other apps
void jobTick(float dt);  // every tick up in the city: after dark offers come in
bool jobTake();
void jobDrop();

// flow: phases, moving about, waves, money, saving. 30_flow.inc
void begin(int station, int seed = 0);        // go down
void tick(const Input &in, float dt);         // instead of the city's tick, 120 Hz. in.mx, my are 0 here, see look()
void look(float turn, float tilt);            // once a picture: how far the mouse turns his head, in radians
View view(float dt, float mix);               // the picture he sees; mix between the last two ticks
void draw(const View &v, float mix, Mesh &m);  // fills R.statics, R.insts, R.lights and the moving mesh
void hurtMe(float dmg, vec3 from, int kind);  // called by zombies, blasts and trains
void scored(int kind, int arm, Part part, vec3 p, bool gibbed);  // called once for each kill. arm -1: a train, the third rail, fire or one of their own did it
void broke(long dollars, vec3 p);             // called for damage to the station or the train
int stationCount();
vec3 entrance(int station, vec3 from, float &yaw);  // the stairs of that station nearest to from, in the city: the point in front of them and the way they go down
int entranceNear(vec3 p, float r);                  // the station whose stairs he stands at, or -1
void cityTick(const Input &in, float dt);           // up in the city: the prompt at the stairs, the marker of a job he has taken
const char *stationName(int i);
bool goingDown();                            // he has pushed the gate open and is on the stairs: the phone stays in his pocket
int firstWave(int danger);                   // the wave a descent begins with: from his record and, with a job, from its danger. 0: no job
int waveHeads(int wave);                     // about how many come in that wave
bool gatesOpen();                            // dark enough for the gates to be open and for offers to come in
void cityDraw(MB &b, const View &v);         // up in the city: the green light over the stairs at night
struct Mark {                                // what the counters should point at: the last few of a wave, the train's door, the stairs, his way back up from the tracks
  vec3 p;
  const char *text;
  unsigned col;
};
int marks(Mark *out, int most);
struct SlipLine {  // the pay slip, complete when run.phase becomes DEAD or UP
  const char *text;
  long sum;
};
static SlipLine slip[16];
static int slipN = 0;
static const char *slipNote = "";  // one of HEADHUNT's last words, at the foot of it

// station: walls, tiles, columns, lamps, things that stand about. 31_station.inc
void stationOpen(int i, uint32_t seed);  // builds meshes and bodies, needs the GL context
void stationTick(float dt);
void stationDraw(MB &b, const View &v, float mix);
void stationShot(const phys::Hit &h, vec3 d, int arm, float power);  // a bullet (power 1 is a pistol) hit something of user U_STATION or U_PROP or U_SHARD
void stationBlast(vec3 p, float r, float power);                     // power 1 is a rocket
bool stationSaw(const phys::Hit &h, vec3 d, float dt);               // the chain bites; false when it only skates over
vec3 stationStart(float &yaw);                                       // where he comes down the stairs
vec3 stationExit();                                                  // the stairs up; he leaves within 1.6 m of it
vec3 spawnAt(int kind, vec3 away, float &yaw);                       // a place out of his sight for one of them to come from
vec3 flow(vec3 from, vec3 to, float r);                              // unit direction to walk, round whatever stands in the way
float floorAt(vec3 p);                                               // height of the ground under p
bool walkable(vec3 p, float r);
int stationWeak(vec3 &out);           // a whole piece of the back wall that he can see from where he stands, best in front of him, and the floor before it. -1: none left
float stationHole(vec3 p);            // x of the middle of the nearest hole that has been broken through the back wall
void stationKnock(int i, float k);    // something large is behind it: cracks and dust; with k = 1 it comes through

// train. 32_train.inc
enum TrainState { TR_NONE, TR_COMING, TR_OPEN, TR_CLOSING, TR_GOING };
void trainOpen(uint32_t seed);  // after stationOpen: a clean slate. The dead train on the other track is made here too
void trainCall();               // comes in, brakes, opens its doors
void trainClose();              // doors shut, then it pulls out. While run.phase is RIDE the tunnel goes by outside and the player walks about in the car
void trainTick(float dt);
void trainDraw(MB &b, const View &v, float mix);
void trainShot(const phys::Hit &h, vec3 d, int arm, float power);
void trainBlast(vec3 p, float r, float power);
bool trainSaw(const phys::Hit &h, vec3 d, float dt);
TrainState trainState();
bool aboard(vec3 p);   // inside a car, clear of the doors
vec3 trainDoor();      // the open door nearest to him, for the marker
vec3 trainWayOut(vec3 from);  // the door on the platform side nearest to somebody who stands in a car
void trainKeep();      // the next station is being built: the car he rides in stays, with him in it
// A ride, step by step, for flow. trainClose() with him aboard: doors shut, the train really moves through the station and out of it. Go on drawing the station until
// trainTunnel() is true; from then on the car stands still round x = 0 and the tunnel runs by. Now build the next station (space cleared or not) and call trainKeep(),
// which makes the bodies of the train again. Then trainCall() whenever the ride has lasted long enough: trainTunnel() turns false, the station must be drawn again, the
// train rolls in with him, stops and opens (TR_OPEN). If nobody calls it, the train comes in by itself 30 s after trainKeep().
bool trainHold();      // the doors have begun to close: open them again, somebody has changed his mind. false when it is too late
bool trainTunnel();    // between two stations: nothing of a station is to be seen
vec3 trainLeap();      // how far the train and all in it, me.p too, were moved at once during the last trainTick(), mostly 0. Add it to places kept from the tick before
float trainSpeed();    // m/s, past the tunnel walls
void trainAct();       // he pressed ACT with nothing better to do: perhaps the handle of the emergency brake hangs by him
vec3 trainNoise();     // where most of its noise comes from
int deadDoors();       // the dead train on the far track: doors jammed half open, a place for them to come from
vec3 deadDoor(int i);  // stands on the sill of door i; the track bed is to the -z of it

// the dead. 40_zed_body.inc draws and moves the bodies, 41_zed_mind.inc runs them
static const int ZMAX = 48;
struct Zed {
  bool on = false, dead = false, awake = true;
  int kind = Z_SHAMBLER;
  uint32_t seed = 1, id = 0;  // id: a new number for each one
  vec3 p, v, knock;
  float yaw = 0, hp = 100, maxHp = 100, scale = 1, speed = 1;
  enum Act { RISE, IDLE, WALK, RUN_, CRAWL, CLIMB, SWIPE, BITE, SPIT, SLAM, YELL, FLINCH, STAGGER, FALL, LIMP, GETUP } act = WALK;
  float actT = 0, actD = 1, phase = 0, flinch = 0, look = 0, burn = 0, fuse = -1;  // actT: seconds into act, actD how long it takes
  vec3 flinchD;
  uint8_t gone = 0;  // bit per Part that has come off
  float cut[ZP_N] = {};  // damage each part has taken, 1 is off
  Skel sk, was;  // this tick's body and the last one's
  uint32_t body = 0;  // phys walker while he is up
  int rag = -1;       // index of his ragdoll once he is limp
  float deadT = 0;
  uint8_t plate = 0;  // bit per Part still under steel (hard hat, vest, shin guards); shot off piece by piece
  uint8_t side = 0;   // the arm that strikes: 0 left, 1 right, 2 both
  uint8_t stage = 0;  // the conductor's phases 0, 1, 2; for others 1 is furious
  float swell = 0;    // a burster fills up, 0..1, and then goes off
};
// How the minds use Act: in RISE, CLIMB, FALL and GETUP p already moves along, so the body only poses round it. CLIMB starts with the feet on the track bed under the edge
// and ends with them on the platform. FALL holds its last picture until GETUP. LIMP: a ragdoll has him. SWIPE, BITE, SPIT, SLAM: the blow lands at half of actD.
static Zed zed[ZMAX];
void stop();                                           // body: the game is about to quit, the helpers in the background put their tools down
void zedLook(Zed &z);                                  // body: picks face and clothes for kind and seed
void zedPose(Zed &z, float dt);                        // body: fills z.sk from act, phase and speed
void zedDraw(MB &b, const View &v, float mix);         // body: everybody, limp ones and loose limbs too
void zedGib(Zed &z, Part part, vec3 dir, float power);  // body: that part comes off now; pieces fly
void zedBurst(Zed &z, vec3 dir, float power);          // body: nothing is left of him but pieces
void hordeOpen();                                      // mind: nobody
int hordeSpawn(int kind, float hp, float speed);       // mind: hp and speed multiply. Returns the slot or -1
void hordeKeep();                                      // mind: nobody but those who ride along with him; the space has been emptied
void hordeShift(int i, vec3 d);                        // mind: the train and all in it are somewhere else at once, he too
int hordeGuest(int kind, vec3 from, vec3 to);           // mind: one who climbs in from one place to the other, through a window say
void hordeTick(float dt);
int hordeAlive();
bool hordeRay(vec3 o, vec3 d, float far_, ZHit &h);
void hordeHurt(const ZHit &h, float dmg, vec3 push, int arm);
void hordeBlast(vec3 p, float r, float dmg, float push, int arm);
int hordeSaw(vec3 o, vec3 d, float reach, float dmg);  // the chain along d: hurts and cuts whoever is in it, returns how many
int hordeArc(vec3 o, vec3 d, float reach, float dmg, vec3 *chain, int most);  // lightning that jumps on; the points it passes through
void ragOpen(Zed &z, vec3 push, vec3 at);              // mind: he goes limp (space bodies and joints)
void zedWound(Zed &z, vec3 p, vec3 d, float dmg, int arm);  // body: called for each hit that lands on him, at p going in direction d; leaves a mark that stays
void zedTick(float dt);  // body: called once a tick from hordeTick: pieces, and bodies that have come to rest. A dead Zed in LIMP turns off (on = false) by itself when he lies still

// guns. 50_guns.inc
struct Held {
  int arm = AR_PISTOL, mag = 12, spare = 0, want = -1;
  float t = 0, reloadT = -1, swapT = 0, heat = 0, aim = 0, fuel = 1;
  float rev = 0, bite = 0, charge = 0;  // the saw's throttle and how hard it cuts, the rail gun's charge, all 0..1
  bool running = false;                 // the saw's engine
  bool hums = false;                    // the rail gun is winding up and can be heard
};
static Held held;
void gunsOpen();                  // a new descent
void gunsGive(int arm);           // now he has it
bool gunsHas(int arm);
void gunsRefill(float share);     // ammunition bought or picked up, 0..1 of a full load
void gunsTick(const Input &in, float dt);
void gunsDraw(MB &b, const View &v, float mix);
const char *gunName(int arm);
int gunMag(int arm);   // rounds a magazine holds, with upgrades; for the saw, percent of the tank
int gunSpare(int arm);
static bool flashOn = true;  // his torch. While it is on it is the first of R.lights
float gunZoom();             // what is left of the angle of view when he aims, for the gun in his hands
float gunSpread();           // how far shots stray, radians, for the cross hairs
void gunsPaint();            // lettering for the atlas, at start-up

// marks and particles. 55_fx.inc
void fxOpen();
void fxTick(float dt);
void fxDraw(MB &b, const View &v, float mix);
void fxBlood(vec3 p, vec3 d, float k);                 // k 1: a pistol wound, 4: an arm comes off
void fxTile(vec3 p, vec3 n, vec3 col, float k);        // chips and dust off tile, stone or concrete
void fxSparks(vec3 p, vec3 n, float k);
void fxGlass(vec3 p, vec3 n, float k);
void fxMuzzle(vec3 p, vec3 d, int arm);
void fxTracer(vec3 a, vec3 b, int arm);
void fxMuzzleNow(vec3 p);  // while drawing: the muzzle has kicked up since the shot, and the flash goes with it
void fxCasing(vec3 p, vec3 v, int arm);
void fxBlast(vec3 p, float r);
void fxArc(const vec3 *p, int n);
void fxAcid(vec3 p, vec3 d, float k);
void fxSteam(vec3 p, vec3 d, float k);
enum Decal { DC_HOLE, DC_CRACK, DC_BLOOD, DC_POOL, DC_SCORCH, DC_ACID };
void fxDecal(int what, vec3 p, vec3 n, float size, vec3 col = {1, 1, 1});
// size of a decal: its radius in metres; .05 for the hole of a pistol, .3 .. .8 for blood, 1.5 for a rocket. It finds its own surface within 12 cm and rides along on trains and props.
void fxTrail(vec3 p, vec3 v);              // behind a rocket that flies with v, every tick: fire, smoke, light
void fxFire(vec3 p, float size);           // something burns there, every tick: flames about size metres high, embers, smoke, light
void fxWater(vec3 p, vec3 d, float k);     // a leaking pipe, every tick. k 0: it only drips
void fxSpurt(int z, int joint, float k);   // zed[z] bleeds in pulses from that joint of his skeleton for a while
void fxDust(vec3 p, vec3 v, vec3 col, float size, float life);  // one cloud, for anything that falls over
void fxWipe(vec3 p, float r);              // the surface there has gone: so do its marks
float fxLens();                            // 0..1: how much blood he has in his face

// the shop, the counters, the pay slip. 60_hud.inc
struct Upgrade {
  const char *key, *name, *blurb;
  int level, most;
  long price;
  long list = 0;  // what the label says, also while price is -1
};
// The list: guns (key "arm_2".."arm_6", the number is the Arm; most 1; only the next one in line has a price, the others and what is complete -1), then the
// upgrades (key is the effect as in copy.json), then "refill" (most 0). upgradeBuy() makes the noise and does everything else.
int upgradeCount();
Upgrade upgradeAt(int i);
bool upgradeBuy(int i);  // flow: takes the money, false when there is not enough
long bank();             // flow: what he has put away
long takeaway();         // flow: what of it is his if he stops this minute: leaving a wave costs a fifth, whichever way he leaves
const char *const *waveSay(int w);  // flow: name and small print of a wave
void hudTick(const Input &in, float dt);
void hudDraw(const View &v, GLuint fb, int pw, int ph);
void say(const char *title, const char *sub, float secs = 3);  // a line across the middle
void callout(const char *text, vec3 at, unsigned col);         // a number or a word that floats up from a place
bool shopOpen();
// How the glass and the flow fit together. The shop opens and shuts by itself on E or TAB while run.phase is CLEAR or RIDE (E is left alone within 2.6 m of the stairs, where it
// means leaving) and sets me.frozen meanwhile. Keys of the list may read "arm_N" for a gun and "refill" for ammunition too. In DEAD and UP the pay slip is printed; the flow goes on
// once slipDone(). The combo, the count and hit marks need no calls, they follow run and zed. Titles that start with WAVE get the big sign with the number in its bullet.
bool slipDone();                                          // the slip has been read and put away
bool hudMouse(float mx, float my);                        // an open screen takes the mouse for a pointer of its own, in units of the canvas; false: none is open
void caption(int who, const char *text, float secs = 5);  // a subtitle. who: 0 the loudspeaker, 1 Marcy, 2 Dex himself
bool captionOn();                                         // somebody is being quoted: wait before you say the next thing
void walkOff();                                           // from the pause menu: up the stairs, whatever that costs
const char *walkOffNote();                                // what it costs him right now
void breakCard(float x, float y, float w);                // how the shift goes, beside the pause menu
void hudOpen();                                           // a new descent: nothing on the glass. Called by the glass itself when a run begins

// sound. 65_noise.inc
void noiseOpen();
void noiseTick(float dt);
void noiseScene(Scene &s);  // called instead of the city's ears
enum MarcySays { MARCY_TRAIN, MARCY_TRAIN_AGAIN, MARCY_LAST, MARCY_TILE, MARCY_REGARDS, MARCY_LOAD, MARCY_WAITS, MARCY_WAITS_AGAIN };
void noiseMarcy(int line);  // one of the lines she has a voice for, over his radio. The caption is somebody else's business
const char *paText();       // what the loudspeaker is saying just now, for a subtitle, or nullptr
// Who makes which sound. Call snd.play(SX_, vol, pan, pitch) for what he does himself, noiseAt(SX_, place, vol, pitch) or snd.at for what happens somewhere; distance,
// walls, echo and variants are added here. Yours: shots, reloads, dry fire, bat and saw blows, hits on flesh, tile, metal and glass, heads and limbs that burst, things that
// break, blasts (SX_ROCKETBANG also shakes tiles loose and muffles his hearing), buying. Made in 65_noise.inc by watching zed[], me, run, the train and space.knocks(),
// so do not call them: voices, steps and swings of the dead (from Zed::act, phase, swell, stage), his gasps, cases and pieces that hit the floor
// (U_CASING with Arm in sub, U_GIB, U_SHARD, U_PROP), the rumble, wind, rails and brakes of the train, loudspeaker, stings at each phase, heart, music. The running saw: Scene::saw, see noiseSaw.
void noiseSaw(float throttle, float load);  // guns: every tick while he holds the saw and it runs; load 0..1: how hard it cuts

// Work that nobody should have to wait for at the first descent.
void gunsWarm();               // 50_guns: starts helpers, no GL
void gunsReady();              // and this makes all of them, which takes the GL context and a moment: before the game begins
void trainReady();             // 32_train: the same for the cars
void stationAhead();           // 31_station: once a picture while nothing of the next station can be seen yet: makes a part of what will be
void fxWarm(const View *v);    // 55_fx: the shaders of marks, sprites and dust; with a view the next pictures draw one of each. nullptr: that will do
}  // namespace under
