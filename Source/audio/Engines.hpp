#pragma once
#include "audio/Signal.hpp"
#include "vehicles/Specs.hpp"
namespace HAL {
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
inline const MotorSpec MOTOR[VK_N] = {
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
     5850, .75f},  
    {6,    {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0x2A, .08f, 820, 8000, 4.6f, .58f, 270, 1900, 1150, 4700, 158, .65f, 430, .75f, .02f, 2700, .018f, 11.8f,
     .006f, 2.1f, .92f, 5800, .60f},  
    {4,    {0, .25f, .5f, .75f}, 0, .11f, 800, 7400, 5.0f, .52f, 210, 1250, 900, 3000, 150, .65f, 390, .70f, .03f, 2500, .010f, 10.2f, .008f, 1.7f, .90f,
     5200, 1.0f},
    {4,    {0, .25f, .5f, .75f}, 0, .15f, 1000, 8200, 5.6f, .64f, 250, 1900, 1150, 5000, 118, .95f, 420, .68f, .03f, 2600, .012f, 10.2f, .022f, 2.4f, .92f,
     5400, .70f},  // tuned: a wide pipe and no patience
    {1, {0}, 0, 0, 740, 7200, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, .65f},  // dedicated electric drive below
    {3, {0,.333f,.666f}, 0,.116f,850,6500, 4.7f,.37f,172,981,752,2130,173,.61f,336,.43f,.044f,1840,.010f,8.2f,.011f,1.27f,.87f},
    {4,   {0, .25f, .5f, .75f}, 0, .17f, 1250, 11500, 3.1f, .60f, 420, 3400, 1500, 7800, 250, .4f, 640, 1.0f, .03f, 3600, .030f, 7.9f, .010f, 2.8f,
     .92f},  // sport bike
    {2,  {0, .4375f}, 0,   .20f, 820,  5600, 8.8f,  .66f,  240,   1250, 900,  3100,
     74, 1.2f,        180, .40f, .16f, 2300, .006f, 11.2f, .045f, 2.6f, 1.45f},  // chopper: potato, potato
    {2, {0, .5f}, 0, .05f, 1300, 8200, 2.7f, .70f, 520, 2300, 1700, 4600, 310, .5f, 540, .50f, .30f, 3100, .040f, 5.3f, .020f, 2.6f, 1.00f},
    {0, {}, 0, 0, 0, 1, 1, 0, 100, 100, 100, 100, 100, 0, 100, 0, 0, 100, 0, 1, 0, 1, 0},
    {1, {0}, 0, 0, 740, 7600, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.68f}, // PEBBLE
    {1, {0}, 0, 0, 740, 6800, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.64f}, // MICA
    {4, {0, .25f, .5f, .75f}, 0, .15f, 820, 6450, 6.23f, .50f, 230, 1100, 900, 2700, 143, .7f, 363, .50f, .05f, 2600, .014f, 10.28f, .008f, 1.5f, 0.93f}, // DRAY
    {3, {0,.333f,.666f}, 0, .116f, 850, 5950, 5.25f, .37f, 172, 981, 752, 2130, 163, .61f, 333, .43f, .044f, 1840, .010f, 7.46f, .011f, 1.27f, 0.86f}, // TILLER
    {8, {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f}, 0x96, .24f, 760, 5100, 9.2f, .62f, 210, 1050, 760, 2900, 87, 1.2f, 216, .55f, .03f, 1700, .008f, 7.37f, .030f, 2.0f, 0.91f}, // BASTION
    {8, {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f}, 0x96, .13f, 650, 5250, 7.85f, .46f, 160, 720, 560, 1700, 105, 1.0f, 202, .42f, .03f, 1700, .010f, 7.83f, .008f, 1.3f, 1.0f}, // WAYFARER
    {8, {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f}, 0x96, .24f, 760, 6200, 6.14f, .62f, 210, 1050, 760, 2900, 98, 1.2f, 231, .55f, .03f, 1700, .008f, 7.37f, .030f, 2.0f, 1.03f}, // MANTICORE
    {6, {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0, .06f, 700, 4950, 9.88f, .40f, 170, 700, 640, 1900, 90, .6f, 255, .30f, .02f, 2100, .008f, 8.37f, .005f, 1.0f, 0.8f}, // REQUIEM
    {6, {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0, .20f, 620, 3800, 10.43f, .50f, 130, 520, 420, 1300, 76, 1.3f, 138, .38f, .85f, 1350, .024f, 12.83f, .010f, 1.5f, 1.17f}, // BARGE
    {6, {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0, .14f, 580, 3150, 12.88f, .48f, 115, 430, 360, 1050, 65, 1.5f, 124, .34f, .60f, 1150, .030f, 15.74f, .008f, 1.4f, 1.22f}, // CISTERN
    {6, {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0, .14f, 580, 3050, 11.96f, .48f, 115, 430, 360, 1050, 68, 1.5f, 129, .34f, .60f, 1150, .030f, 15.74f, .008f, 1.4f, 1.13f}, // REVUE
    {4, {0, .25f, .5f, .75f}, 0, .10f, 900, 8100, 4.12f, .55f, 260, 1700, 1150, 3900, 181, .55f, 483, .62f, .03f, 2900, .014f, 9.65f, .010f, 1.9f, 0.83f, 5800, .75f}, // KITE
    {1, {0}, 0, 0, 740, 9800, 0.0f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.83f}, // SONORA
    {6, {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0x2A, .08f, 820, 7850, 4.93f, .58f, 270, 1900, 1150, 4700, 139, .65f, 474, .75f, .02f, 2700, .018f, 10.74f, .006f, 2.1f, 0.84f, 5800, .60f}, // SPLICE
    {8, {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f}, 0x96, .24f, 760, 6650, 7.12f, .62f, 210, 1050, 760, 2900, 104, 1.2f, 185, .55f, .03f, 1700, .008f, 7.37f, .030f, 2.0f, 0.87f}, // MERIDIAN
    {6, {0, .1667f, .3333f, .5f, .6667f, .8333f}, 0x2A, .12f, 900, 9200, 3.98f, .56f, 300, 2300, 1300, 5600, 166, .6f, 477, .95f, .02f, 3000, .022f, 12.47f, .006f, 2.4f, 0.82f}, // CIRRUS
    {2, {0, .5f}, 0, .08f, 880, 9350, 3.47f, .58f, 270, 1900, 1520, 4030, 211, .60f, 477, .62f, .03f, 3100, .042f, 11.28f, .008f, 2.0f, 0.81f, 5850, .75f}, // VANTA
    {8, {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f}, 0x96, .24f, 760, 5500, 9.26f, .62f, 210, 1050, 760, 2900, 90, 1.2f, 208, .55f, .03f, 1700, .008f, 7.37f, .030f, 2.0f, 0.77f}, // OBERON
    {4, {0, .25f, .5f, .75f}, 0, .17f, 1250, 11500, 2.88f, .60f, 420, 3400, 1500, 7800, 265, .4f, 658, 1.0f, .03f, 3600, .030f, 7.19f, .010f, 2.8f, 0.84f}, // NEEDLE
    {2, {0, .4375f}, 0, .20f, 820, 5600, 9.76f, .66f, 240, 1250, 900, 3100, 67, 1.2f, 192, .40f, .16f, 2300, .006f, 10.19f, .045f, 2.6f, 1.14f}, // COFFIN
    {2, {0, .5f}, 0, .05f, 1300, 8000, 3.23f, .70f, 520, 2300, 1700, 4600, 286, .5f, 595, .50f, .30f, 3100, .040f, 4.82f, .020f, 2.6f, 0.88f}, // SKIP
    {0, {}, 0, 0, 0, 1, 1.0f, 0, 100, 100, 100, 100, 100, 0, 100, 0, 0, 100, 0, 1, 0, 1, 0.0f}, // PISTON
};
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
    if (&m == &MOTOR[VK_BROUGHAM] || &m == &MOTOR[VK_PEBBLE] || &m == &MOTOR[VK_MICA] || &m == &MOTOR[VK_SONORA]) {
      const float reduction=&m==&MOTOR[VK_PEBBLE]?.029f:&m==&MOTOR[VK_MICA]?.033f:&m==&MOTOR[VK_SONORA]?.022f:.026f;
      // Motor rotation and reduction gear under a low-passed ventilation bed. No exhaust impulses.
      for (int i=0; i<n; ++i) {
        const float u=i*inv, rpm=lerpM(r0,r1,u), rev=sat(rpm/m.red);
        ph+=(31.f+rpm*reduction)/SR;
        ph-=floorf(ph);
        s1+=.051f*(nz()-s1);
        s2+=.081f*(s1-s2);
        float drive=(osc(ph)+.39f*osc(2*ph)+.10f*osc(4*ph))*(.012f+.024f*rev+.045f*load);
        o[i]+=lerpM(g0,g1,u)*m.gain*(drive+s2*(.07f+.12f*rev));
      }
      return;
    }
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
inline const HornSpec HORN[VK_N] = {{{404, 511, 0, 0}, 2300, 90, .9f},       {{349, 440, 0, 0}, 2100, 90, .85f},  {{494, 0, 0, 0}, 2600, 110, .7f},
                                    {{440, 554, 659, 0}, 2600, 110, .85f},   {{311, 392, 0, 0}, 2300, 90, 1},     {{330, 415, 0, 0}, 2000, 90, .95f},
                                    {{294, 370, 440, 0}, 1900, 60, .9f},     {{392, 494, 0, 0}, 2400, 100, .95f}, {{370, 466, 0, 0}, 2000, 90, .85f},
                                    {{147, 185, 220, 294}, 1500, 16, 1.25f}, {{233, 294, 0, 0}, 1500, 30, 1.1f},  {{440, 523, 0, 0}, 2600, 110, .8f},
                                    {{415, 523, 0, 0}, 2600, 110, .85f},     {{392, 494, 587, 0}, 2600, 100, .9f}, {{370, 466, 0, 0}, 2400, 100, .9f},
                                    {{370, 466, 0, 0}, 2400, 100, .9f},      {{292, 369, 0, 0}, 1640, 62, .83f},   {{523, 0, 0, 0}, 1960, 90, .77f},
                                    {{523, 0, 0, 0}, 3000, 130, .6f},
                                    {{415, 0, 0, 0}, 2200, 100, .8f},        {{622, 0, 0, 0}, 3400, 140, .5f},    {{2480, 0, 0, 0}, 9000, 400, 0},
    {{457,571,0,0},1800,88,0.79f},
    {{568,0,0,0},1968,90,0.79f},
    {{362,452,0,0},2136,92,0.79f},
    {{464,580,0,0},2304,94,0.79f},
    {{315,394,0,0},2472,96,0.79f},
    {{369,461,0,0},2640,98,0.79f},
    {{298,372,0,0},1800,100,0.79f},
    {{325,406,0,0},1968,102,0.79f},
    {{255,319,0,0},2136,104,0.96f},
    {{214,268,0,0},2304,106,0.96f},
    {{268,335,0,0},2472,108,0.96f},
    {{405,506,0,0},2640,110,0.79f},
    {{436,545,0,0},1800,112,0.79f},
    {{421,526,0,0},1968,114,0.79f},
    {{350,438,0,0},2136,116,0.79f},
    {{468,585,0,0},2304,118,0.79f},
    {{478,598,0,0},2472,120,0.79f},
    {{327,409,0,0},2640,122,0.79f},
    {{554,0,0,0},1800,124,0.54f},
    {{391,0,0,0},1968,126,0.54f},
    {{641,0,0,0},2136,128,0.54f},
    {{2480,0,0,0},2304,130,0.00f},
};

// What the audio thread is told about one vehicle, every frame.
struct RideIn {
  uint32_t key = 0;
  int kind = 0;
  bool own = false, engine = false;
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, pedal = 0, spray = 0, soft = 0, deck = 0;
  bool horn = false, beep = false;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  uint8_t motor=0,induction=0;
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
    // The donor only supplies the engine. A swap never changes the
    // road sound, horn, shift events or damage feedback of the chassis.
    const bool electric=kind==VK_PEBBLE||kind==VK_MICA||kind==VK_BROUGHAM||kind==VK_SONORA||kind==VK_CIRRUS||pedalBike(kind)||bikeFamily(kind)==VK_SCOOTER;
    int donor=kind;
    if(t.motor){
      if(electric)donor=t.motor==1?VK_MICA:VK_SONORA;
      else if(twoWheeler(kind))donor=t.motor==1?VK_NEEDLE:VK_COFFIN;
      else if(workTruck(kind)||coachBus(kind))donor=t.motor==1?VK_MANTICORE:VK_CISTERN;
      else donor=t.motor==1?VK_S2000:VK_MUSCLE;
    }
    const MotorSpec &m = MOTOR[donor];
    const bool two = VEH[kind].cls != VC_CAR, heavy = workTruck(kind) || coachBus(kind);
    e(gain, in.key == key ? t.gain : 0, 14);
    e(dop, t.dop, 12);
    float motorPitch=t.motor==1?1.11f:t.motor==2?.901f:1.f;
    float r0 = e(rpm, t.engine ? std::max(t.rpm*motorPitch, m.idle * .92f) : 0, t.own ? 26 : 12), run0 = e(run, t.engine ? 1.f : 0.f, 9),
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
      if (quick(kind) || bikeFamily(kind) == VK_SPORTBIKE || bikeFamily(kind) == VK_CHOPPER || kind==VK_KITE || kind==VK_SPLICE || kind==VK_CIRRUS) {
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
      if (heavy) cue(Cue{SX_AIRBRAKE, .34f, coachBus(kind) ? .92f : 1.08f});
    }
    // A broad intake rush follows load with a modest spool-down.
    if(t.induction){
      e(boost,load*smooth(.06f,.68f,rev),load>boost?3.5f:5.8f);
      tw.set((520.f+830.f*boost)*dop,.76f);
      if(boost>.02f)for(int i=0;i<n;++i)o[i]+=tw.bp(nz())*boost*(t.induction==2?.062f:.04f);
    }else if (heavy) {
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
    if (t.beep && (kind == VK_VAN || heavy || kind==VK_TILLER)) {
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
    if (pedalBike(kind) && speed > .4f) {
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

} // namespace HAL
