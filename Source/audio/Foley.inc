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
        for(int v=0;v<3;v++)add(boot(kind,v),.95f);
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
        for(int g=0;g<2;++g)for(int i=0;i<4;++i)
          add(DistrictAudio::sound(DistrictAudio::Street+10*g+i),.74f);
        break;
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
  // Water hits as a low, damp slap and a much softer spray. No pitched
  // oscillators on the pavement, in the pool, or at the station drains.
  void drop(Wave &w, float at, float f, float amp) {
    particle(w, at, .49f*f+230, amp*.61f, 5.85f);
    particle(w, at+.0017f, 410+.8f*f, amp*.29f, 3.8f);
    particle(w, at+.0043f, 820+.62f*f, amp*.13f, 2.45f);
  }

  // Heel compresses, sole rolls forward, tread separates. Keep all layers
  // in a single variant so spatial playback and stride speed stay locked.
  Wave boot(int surface, int variant) {
    const bool wet=surface==SX_STEP_WET, dirt=surface==SX_STEP_SOFT;
    const bool wood=surface==SX_STEP_WOOD, plate=surface==SX_STEP_METAL;
    const bool tile=surface==SX_STEP_TILE || surface==SX_LANDTILE;
    const bool land=surface==SX_LAND || surface==SX_LANDTILE;
    Wave w=len(land?.37f:plate?.31f:.245f);
    const float p=r.r(.9f,1.09f), heel=(variant%2 ? .91f:1.06f);
    const float toe=land?r.r(.02f,.039f):r.r(.054f,.079f);
    const float body=land?94.f:plate?167.f:wood?181.f:dirt?113.f:tile?155.f:134.f;
    const float sole=dirt?.45f:wet?.74f:wood?.88f:tile?1.13f:1.f;
    // One finite pressure pulse with a longer, weaker return. The floor
    // flexes under the heel. Low-passed noise fills out each contact.
    auto press=[&](float at,float hz,float g) {
      const int i0=int(at*SR),n=int(SR/hz);
      for(int i=0;i<n;++i){
        const float u=float(i)/n;
        const float x=u<.37f?u/.37f:(u-.37f)/.63f;
        const float shape=4.f*x*(1.f-x);
        w[i+i0]+=g*(u<.37f?1.f:-.37f/.63f)*shape*shape;
      }
    };
    press(.009f,p*body,heel*(wet?.54f:.71f));
    burst(w,.005f,p*body,.8f,land?27.f:49.f,1.85f*heel,.006f);
    burst(w,.009f,410*p,.62f,86,sole*.69f,.002f);
    press(toe,body*1.12f,land?.48f:.25f);
    burst(w,toe,(land?172:245)*p,.62f,land?33.f:70.f,land?1.75f:.74f,.002f);
    Svf cushion;
    cushion.set(plate?970.f:wood?760.f:575.f,.63f);
    for(float &v:w)v=cushion.lp(v);
    // Rustle on approach followed by heel, then a smaller toe slap.
    burst(w,0,810*p,.57f,46,.115f,.008f);
    burst(w,.008f,1240*p,.61f,167,sole*.32f,.0014f);
    particle(w,.008f,940*p,sole*.2f,5.1f);
    burst(w,toe,850*p,.55f,98,sole*(land?.53f:.29f),.0025f);
    burst(w,toe+.008f,720*p,.55f,28,.106f,.016f);
    if(wet) {
      // Water squeezed out under the sole, then breaking away at the toe.
      burst(w,.009f,1170*p,.51f,45,.25f,.011f);
      burst(w,toe-.012f,2180*p,.56f,32,.20f,.016f);
      // Small, intermittent rivulets break away a little after the foot.
      // Keep them unpitched, even on a faster replay for a running NPC.
      for(int i=0;i<74;i++){
        float u=r.f();
        drop(w,(i%3?.014f:toe)+u*.106f,r.r(740,3280),r.r(.064f,.194f)*(1-u*.4f));
      }
      for(int i=0;i<12;i++)
        particle(w,toe+r.r(.042f,.123f),r.r(1280,3630),r.r(.023f,.098f),r.r(2.4f,5.75f));
    }else if(dirt){
      burst(w,.006f,720*p,.56f,21,.27f,.019f);
      for(int i=0;i<44;i++)particle(w,r.r(.004f,.135f),r.r(830,2460),r.r(.02f,.13f),r.r(2.4f,5.9f));
    }else if(wood || plate){
      burst(w,.01f,(wood?272:207)*p,wood?1.08f:.81f,wood?44.f:23.f,1.13f,.002f);
      burst(w,.011f,(wood?580:870)*p,.78f,wood?88.f:45.f,.35f);
      if(plate)hardware(w,.009f,.28f,p,.86f);
    }else{
      particle(w,.009f,(tile?2130.f:1510.f)*p,sole*.18f,4.7f);
      for(int i=0;i<(land?21:15);i++)
        particle(w,toe+r.r(-.012f,.058f),r.r(780,2390),r.r(.022f,.098f),r.r(2.1f,5.8f));
    }
    if(land){
      burst(w,.013f,180*p,.66f,23,1.4f,.004f);
      burst(w,toe+.016f,440*p,.55f,28,.31f,.012f);
    }
    // Soften the bright edges even on hard heels pitched up by the crowd.
    Svf damp,dc;
    damp.set(wood?2800.f:dirt?3200.f:wet?4400.f:4900.f,.63f);
    dc.set(48,.62f);
    for(float &v:w)v=dc.hp(damp.lp(tanhf(v*1.14f)));
    if(wet) {
      // The sampled sole supplies the tread and scuff, the surface model supplies the weight.
      const Wave &tread=DistrictAudio::sound(DistrictAudio::Sole+variant%10);
      level(w,.42f);
      w.resize(std::max(w.size(),tread.size()));
      for(size_t i=0;i<tread.size();++i)w[i]=.74f*w[i]+.90f*tread[i];
    }
    return w;
  }
  void crowd(std::vector<Wave> &out,int v,bool happy) {
    auto w=DistrictAudio::sound(DistrictAudio::Crowd+(happy?0:2)+v);
    level(w,happy?.68f:.61f);
    out.push_back(std::move(w));
  }
};

