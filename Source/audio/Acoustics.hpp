#pragma once
#include "audio/Engines.hpp"
namespace HAL {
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
  int clinic=0, clinicSample=0;  // 0 is the normal city mix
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


} // namespace HAL
