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
      for (int v = 0; v < 3; v++) {
        Moan m = M[g][v];
        m.dur *= r.r(.92f, 1.10f);
        const float press = g == 4 ? 3.3f : g == 0 || g == 5 ? 2.6f : g == 3 ? 2.7f : 1.7f;
        if (v < 2 || g==4) {
          Wave w = len(m.sip * .9f + m.dur + .22f);
          moan(w, .01f, S[g], m, r.r(.95f, 1.05f));
          utter(std::move(w), press, .82f, .5f);
          continue;
        }
        // Keep a trace of a commuter beneath the creature. No vocoder.
        Wave w=DistrictAudio::sound(DistrictAudio::Infected+(g==5?4:g));
        m.dur=w.size()/SR;
        Wave throat=len(m.dur+.35f);
        moan(throat,0,S[g],m,r.r(.95f,1.05f));
        level(throat,.18f);
        w.resize(throat.size());
        for(size_t i=0;i<w.size();++i)w[i]+=throat[i];
        utter(std::move(w),1.2f,.74f,.06f,.08f);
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
      for(int k=0;k<8;++k)put(DistrictAudio::sound(DistrictAudio::Dispatch+k),.73f);
      break;
    case SX_PA:
      for(int k=0;k<DistrictAudio::Dispatch;++k)put(DistrictAudio::sound(DistrictAudio::Platform+k),.79f);
      break;
  }
}
void Smith::things(int kind) {
  switch (kind) {
    case SX_CHIME: {
      Wave w=len(1.05f);
      for(int k=0;k<2;++k){
        int at=int(SR*.313f*k);
        for(int i=0;i<int(SR*.48f);++i){
          const float t=i/SR,e=smooth(0,.022f,t)*smooth(.48f,.068f,t);
          w[at+i]+=e*osc((k?523.25f:659.25f)*t)*(.92f-.12f*k);
        }
      }
      put(std::move(w),.29f);
    } break;
    case SX_DOORS:
      for (int v = 0; v < 2; v++) {
        Wave w = len(1.9f);
        puff(w, 0, 2150, .53f, 10, .59f, .017f);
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
        lopass(w,4300,.64f);
        put(std::move(w), .65f);
      }
      break;
    // BRAKE_T seconds from the first touch of the shoes to the stop: the rails roar and sink, the joints come slower and slower, iron sings on iron, but only where a
    // wheel has a hard spot, and at the end there is a jolt
    case SX_BRAKES:
      for (int v = 0; v < 2; v++) {
        Wave w = len(BRAKE_T + .85f);
        const float V = 14, full = V * BRAKE_T * .5f;  // metres a second, metres
        auto speed = [&](float t) { return std::max(0.f, 1 - t / BRAKE_T); };
        // the roll: three bands that sink and thin out with the speed, and the notes of the rail itself, which do not
        Svf a, b, c, d, R[4];
        for (int k = 0; k < 4; k++) R[k].set((k == 0 ? 385 : k == 1 ? 560 : k == 2 ? 870 : 1190) * (1 + .03f * v), 2.8f);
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
        // A broad band of friction rises under load, then breaks up at low speed.
        Svf pad, shoe;
        for(int i=0;i<int(SR*BRAKE_T);++i){
          const float t=i/SR,s=speed(t);
          if(!(i%64)){pad.set(570+370*s,1.3f); shoe.set(1250+530*s,.83f);}
          const float load=smooth(.12f,1.2f,t)*smooth(.0f,.19f,s);
          const float pressure=.72f+.19f*osc(t*2.7f)+.09f*osc(t*6.13f);
          w[i]+=load*pressure*(.43f*pad.bp(nz())+.14f*shoe.bp(nz()));
        }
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
      for(int v=0;v<6;v++){
        Wave w=len(.54f);
        const float d=.21f+.028f*v;
        rub(w,0,d,540+33*v,920,.58f,.57f);
        for(int k=0;k<12;k++)particle(w,d*r.f(),r.r(670,1930),.10f*r.f(),r.r(2,5.8f));
        puff(w,d,153,.65f,46,1.45f,.002f);
        puff(w,d,492,.57f,93,.59f);
        lopass(w,3300,.61f);
        put(std::move(w),.6f);
      }
      break;
    case SX_STEP_TILE:
      for(int v=0;v<8;v++)put(boot(kind,v),0.75f);
      break;
    case SX_LANDTILE:
      for(int v=0;v<6;v++)put(boot(kind,v),0.85f);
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
    // A swelled guitar chord, filtered as it rolls down the tunnel.
    Wave w = guitar(2.6f, 1.94f, {82.407f, 123.471f, 164.814f});
    const Wave shadow = guitar(2.6f, 1.78f, {174.614f});
    Svf cabinet;
    cabinet.set(1220, .68f);
    for (size_t i = 0; i < w.size(); i++)
      w[i] = cabinet.lp(w[i] + .32f * shadow[i]);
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
      for(int v=0;v<8;v++)put(boot(kind,v),0.7f);
      break;
    case SX_STEP_SOFT:
      for(int v=0;v<6;v++)put(boot(kind,v),0.6f);
      break;
    case SX_STEP_METAL:
      for(int v=0;v<6;v++)put(boot(kind,v),0.65f);
      break;
    case SX_STEP_WOOD:
      for(int v=0;v<6;v++)put(boot(kind,v),0.7f);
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
