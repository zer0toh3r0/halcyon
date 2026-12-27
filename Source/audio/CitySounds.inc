// ---- the noises of the city, rendered once -----------------------------------
struct Noises : Foley {
  enum { VOX = voicesPerSet };  // shouts per kind of voice: low ones first, then high ones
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
          particle(w,0,1310+v*90,.37f,4.3f);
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
          particle(w,0,1660,.43f,4.1f);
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
        hardware(w,0,.50f,1.08f,.86f);
        burst(w, .24f, 1200, .7f, 120, .9f);
        mode(w, .24f, 210, 50, .6f);
        particle(w,.24f,1370,.56f,4.6f);
        whoosh(w, .42f, .10f, 1800, 3200, .35f);
        burst(w, .53f, 3000, .8f, 190, 1);
        burst(w,.53f,530,.60f,85,.93f);
        hardware(w,.53f,.62f,.91f,1.05f);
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
      case SX_SHOUT:
      case SX_TAXI: {
        const int offset=kind==SX_SCREAM?DistrictAudio::Alarm:kind==SX_SHOUT?DistrictAudio::Street:DistrictAudio::Hail;
        const int count=kind==SX_SCREAM?8:kind==SX_SHOUT?2*VOX:2;
        for(int k=0;k<count;++k){
          Wave w=DistrictAudio::sound(offset+k);
          room(w,.058f);
          add(std::move(w),kind==SX_SCREAM?.66f:.72f);
        }
      } break;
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
        for(int v=0;v<8;v++)add(boot(kind,v),0.7f);
        break;
      case SX_STEP_SOFT:
        for(int v=0;v<6;v++)add(boot(kind,v),0.6f);
        break;
      case SX_STEP_METAL:
        for(int v=0;v<6;v++)add(boot(kind,v),0.65f);
        break;
      case SX_STEP_WOOD:
        for(int v=0;v<6;v++)add(boot(kind,v),0.7f);
        break;
      case SX_STEP_WET:
        for(int v=0;v<10;v++)add(boot(kind,v),0.65f);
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
            burst(w,a,325+v*33,.63f,33,1.74f*g,.0003f);
            burst(w,a+.001f,158,.64f,37,1.36f*g,.0008f);
            particle(w,a,1360+v*162,1.05f*g,5.1f);
            particle(w,a+r.r(.006f,.013f),865+v*107,.41f*g,4.2f);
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
        for(int v=0;v<2;++v)add(DistrictAudio::sound(DistrictAudio::Bark+v),.64f);
        break;
      case SX_PAGER: {
        Wave w = len(.95f);
        for (int k = 0; k < 6; k++)
          for (size_t i = 0; i < (size_t)(.075f * SR); i++)
            w[(size_t)((k * .105f + (k > 2 ? .16f : 0)) * SR) + i] +=
                (.38f * osc(i * 960 / SR)) * smooth(0, 330, (float)i) * smooth(.075f * SR, .07f * SR, (float)i);
        add(w, .23f);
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
        // The valve snaps shut, then the mixing ball settles inside the can.
        for(int k=0;k<5;++k){
          const float t=1.592f+.059f*k-.005f*k*k;
          particle(w,t,r.r(1200,2210),.48f/(1+.40f*k),r.r(2.4f,4.6f));
        }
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
        Wave w=len(1.32f);
        for(float t:{0.f,.21f,.66f,.87f}){
          int j=int(t*SR);
          for(int i=0;i<int(.18f*SR);++i){
            float u=i/SR;
            w[j+i]+=osc(740*u)*smooth(0,.012f,u)*smooth(.18f,.09f,u);
          }
        }
        add(std::move(w),.34f);
      } break;
      case SX_CHATTER:
        for(int v=0;v<6;++v)add(DistrictAudio::sound(DistrictAudio::Patrol+v),.56f);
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
