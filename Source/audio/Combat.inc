// ---- the noises of a fight, rendered once --------------------------------------
// Every one is stacked the way a sound designer does it: the crack, the body under it, the machine that made it, and the small things that fall afterwards.
// How much room is around it is left to the reverb. This also holds the second, better take of the city's guns, crashes, steps and blows.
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

