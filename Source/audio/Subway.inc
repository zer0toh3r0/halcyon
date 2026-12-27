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
          particle(w,bone+t,f*1.52f,.96f*a,3.8f);
          particle(w,bone+t+.0007f,f*.55f,1.02f*a,5.4f);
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
        puff(w,0,390+20*v,.68f,60,1.05f);
        particle(w,.0008f,1050+30*v,.82f,5.6f);
        particle(w,.0024f,1580,.44f,3.4f);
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
      for(int v=0;v<2;++v){
        const int g=kind-SX_RICO1;
        Wave w=len(.85f);
        const float tone=1.08f-.105f*g+.036f*v;
        particle(w,0,3400*tone,1.6f,3.1f);
        particle(w,.00045f,1270*tone,1.22f,5.4f);
        puff(w,.001f,315*tone,.62f,98,.94f,.00044f);
        for(int k=0;k<4;++k)
          particle(w,r.r(.002f,.021f),r.r(1690,3820)*tone,r.r(.25f,.53f),r.r(1.7f,4.3f));
        squash(w,1.3f);
        // Low-Q air rush and an irregular skip off the next surface.
        const float pass=.015f+.009f*g+.005f*v;
        puff(w,.004f,1470*tone,.55f,20,.29f,.009f);
        puff(w,pass,810*tone,.59f,12+2*g,.48f,.017f);
        const float skip=pass+r.r(.039f,.083f);
        particle(w,skip,1760*tone,.35f,4.7f);
        particle(w,skip+.003f,960*tone,.22f,5.4f);
        grit(w,.08f,.5f,14,.14f);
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
