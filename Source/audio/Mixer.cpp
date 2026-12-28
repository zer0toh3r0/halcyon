#include "audio/Mixer.hpp"
namespace HAL {
// ---- the skateboard ----
template <class E>
void Mixer::board(int n, E &ease) {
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
void Mixer::places(int n, E &ease) {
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
void Mixer::air(int n, E &ease) {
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
// Two blades slapping the air a dozen times a second, a tail rotor that buzzes and a turbine that whines. Far away only the slap is left.
void Mixer::copter(float *x, int n) {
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
void Mixer::chance(float dt) {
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
void Mixer::vehicles(int n) {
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
    const float cabin=own?.74f:.91f;
    add(x,n,g0*cabin,q.gain*cabin,pan,own?.06f:.16f,own?nl:wl,own?nr:wr);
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
void Mixer::tunes(int n, E &ease) {
  const float inv = 1.f / n;
  ease(sPan, in.boomPan, 9);
  ease(sTape, in.tape, 7);
  ease(sCut, lerpM(.16f, .72f, sat(in.boom)), 6);
  const int SN = songUp.load(std::memory_order_acquire) ? (int)song.size() : 0, st = station.load(std::memory_order_relaxed);
  const float dk = 1.9f * (1 - .7f * (1 - duck));
  const float b0 = ease(g[6], music ? in.boom : 0.f, 5);
  const float th0 = ease(themeG, in.theme, 1.6f);
  const bool box = (g[6] > 0 || themeG > .001f) && SN > 4;
  // Brief low-Q receiver static on a station change. No pitch sweep.
  if (st != heard) {
    heard = st;
    tuneE = in.radio > .02f && st != ST_OFF ? 1.f : 0.f;
    mGain = 0;
    gone[0] += was[0];
    gone[1] += was[1];
  }
  const float r0 = ease(am.radio, st == ST_OFF ? 0 : in.radio, 7), t0 = tuneE;
  tuneE = std::max(0.f, tuneE - n / SR / .115f);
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
      pos += tapeRate / SR * sTape;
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
  fb[3].set(1360, .58f);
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
      const float s = fb[3].bp(nz()) * (.16f * e);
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
void Mixer::shots(int n) {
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
    const float step = q.broadcast?1.f:q.step * clampf(in.slow / q.slow, .2f, 4), a = q.a, b = sat(q.a * 2.2f), gl = q.gl * .62f, gr = q.gr * .62f, eg = (gl + gr) * q.echo * (q.report?(q.automatic?.22f:.30f):1.f), sg = (gl + gr) * q.wet;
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
      const float bed=lerpM(priorityStart,priorityGain,(i+1.f)/n);
      const float speech=q.report ? 1.f-.88f*dialogue.duck : 1.f;
      const float y=speech*q.lp2*(q.notice?1.f:q.broadcast?1.f-std::max(0.f,bed-.19f):1.f-bed);
      q.last = y;
      q.pos += step;
      l[i] += y * gl * g, r[i] += y * gr * g;
      if(q.width>0 && p>570) {
        float tap=q.d[p-339]-q.d[p-569];
        q.edge+=.36f*(tap-q.edge);
        float side=q.edge*q.width*(1-bed)*speech*g*sat((q.n-p)/620.f);
        l[i]+=side*gl;
        r[i]-=side*gr;
      }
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
const char* clinicPCM(int k);
// Follow the fitting clock, independent of world slow motion and music.
// Ramp out on a skip or a stalled renderer. Reacquire on the next picture
// without emitting the abandoned tail under dialogue or a subsequent fitting.
void Mixer::clinicRoom(int n){
  constexpr int length=208152, lead=4410;
  if(in.clinic==0&&fittingId==0)return;
  bool active=in.clinic&&in.clinicSample<length;
  bool catchUp=fittingId!=in.clinic||fittingPos+lead<in.clinicSample;
  if(fittingGain<=0){
    if(active&&fittingId==in.clinic&&fittingPos>=in.clinicSample+lead)return;
    fittingId=active?in.clinic:0;
    fittingPos=in.clinicSample;
    catchUp=false;
  }
  const char* audio=clinicPCM(fittingId);
  if(!audio)return;
  const bool play=active&&!catchUp&&fittingPos<in.clinicSample+lead;
  for(int i=0;i<n;++i){
    fittingGain=clampf(fittingGain+(play?.0038f:-.0038f),0.f,1.f);
    if(fittingGain<=0||fittingPos>=length){
      if(!active||catchUp)fittingId=0;
      fittingGain=0;break;
    }
    int16_t pair[2];
    memcpy(pair,audio+4*fittingPos++,4);
    float gain=.86f*fittingGain/32768.f;
    nl[i]+=pair[0]*gain;nr[i]+=pair[1]*gain;
  }
}
void Mixer::render(float *L, float *Rr, int n) {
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
void Mixer::chunk(float *L, float *Rr, int n) {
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
  protectSpeech(n);
  if(priorityGain>.0001f || priorityStart>.0001f)for(int i=0;i<n;++i){
    const float level=1.f-.67f*lerpM(priorityStart,priorityGain,(i+1)*inv);
    wl[i]*=level; wr[i]*=level; nl[i]*=level; nr[i]*=level; send[i]*=level;
  }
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
  openingTrack.render(wl,wr,nl,nr,n,music.load());
  dialogue.mix(wl, wr, nl, nr, n);
  // Add police below dialogue, before the master and limiter. This bed
  // never controls dialogue.duck or lowers the rest of the city.
  patrol.mix(nl,nr,n,priorityGain>.02f||handsetDuck>.01f,wl,wr);
  clinicRoom(n);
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

} // namespace HAL
