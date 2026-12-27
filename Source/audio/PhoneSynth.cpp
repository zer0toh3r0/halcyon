#include "audio/PhoneSynth.hpp"
namespace HAL {
namespace IFone {
// ============================================================================
//  SUBLEVEL's engine: eight analogue-style voices, a ping-pong echo, a room, a
//  pump, a DJ filter and a limiter, one sample at a time at 44100 Hz. Nothing is
//  sampled and nothing is allocated while it runs.
// ============================================================================
const num SR = 44100, DT = 1 / 44100.0;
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


} // namespace HAL
