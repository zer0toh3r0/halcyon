struct Desk {
  bool made = false, rec = false, paint = false;
  int sel = 0, tune = 0, copy = -1, brush = 0, lane = -1, chainAt = 0;
  num xy = 0, tapT = 0, pop[8] = {};
  Str title;
  int prev = -1;
};
Desk D;
const Str TRK_NAME[] = {"KICK", "SNARE", "CLAP", "HAT", "OPEN", "PERC", "ACID", "STAB"};
const int TRK_C[] = {0xff5a36, 0xff8a2f, 0xffb52e, 0xf7dc5a, 0x9fd65a, 0x35c9a2, 0x4f9cff, 0xb583ff};
const Str TUNE_NAME[] = {"Toll Plaza", "Rust Belt", "Night Shift Dub", "Broken Meter"};
const Str NOTE[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
struct Bar {  // one track of one pattern. hits: - soft x on X accent. notes: 0..9 a..o are 0..24 semitones. ties: s slides
  int pat = 0, trk = 0;
  Str hits, notes, ties;
};
// Toll Plaza, 133: straight and rolling. Rust Belt, 138: hard, few notes. Night Shift Dub, 122: chords in fog. Broken Meter, 128: electro.
const Bar TUNE_A[] = {
    {0, 0, "X...X...X...X...", "", ""}, {0, 3, "..x...x...x...x.", "", ""}, {0, 5, "......-..x....-.", "", ""},
    {1, 0, "X...X...X...X...", "", ""}, {1, 3, "-.x.-.x.-.x.-.x-", "", ""}, {1, 5, "...x..-..x....x.", "", ""}, {1, 6, "x.xX..x.xx.X..x.", "0000003000070050", "..s.....s......."},
    {2, 0, "X...X...X...X...", "", ""}, {2, 2, "....X.......X...", "", ""}, {2, 3, "x-.-x-.-x-.-x-.-", "", ""}, {2, 4, "..X...X...X...X.", "", ""}, {2, 5, "...x..-..x....x.", "", ""}, {2, 6, "x.xXx.x.xx.X.xx.", "0000c03000070a50", "..s.....s....s.."},
    {3, 3, "-.-.-.-.-.-.-.-.", "", ""}, {3, 6, "x..x..x..x..x.x.", "000300700a00c0f0", "...s.....s......"}, {3, 7, "X.....x...X.....", "0000003000500000", ""},
    {4, 0, "X...X...X...X..x", "", ""}, {4, 1, "...............-", "", ""}, {4, 2, "....X.......X..-", "", ""}, {4, 3, "x-x-x-x-x-x-x-x-", "", ""}, {4, 4, "..X...X...X...X.", "", ""}, {4, 5, "..xx..-x.x..x.x.", "", ""}, {4, 6, "xxxXx.xXxx.Xxxx.", "0c000030c0070a53", ".s.s....s....s.."}, {4, 7, "...X......X.....", "0003000000500000", ""},
    {5, 0, "X...X...X.X.XXXX", "", ""}, {5, 1, "....x..-x.x.xxXX", "", ""}, {5, 4, "..X...X...X...X.", "", ""}, {5, 6, "x.x.x.x.xxxxXXXX", "000030507070acfa", "............sss."}};
const Bar TUNE_B[] = {
    {0, 0, "X...X...X...X...", "", ""}, {0, 1, "................", "", ""}, {0, 3, "x.x.x.x.x.x.x.x.", "", ""},
    {1, 0, "X...X...X...X...", "", ""}, {1, 3, "xx-xxx-xxx-xxx-x", "", ""}, {1, 5, "x..x..x..x..x...", "", ""}, {1, 6, "xx.xx.xx.xx.xx.X", "0010010010010013", "...............s"},
    {2, 0, "X..xX...X..xX...", "", ""}, {2, 2, "....X.......X...", "", ""}, {2, 3, "xx-xxx-xxx-xxx-x", "", ""}, {2, 4, "..X...X...X...X.", "", ""}, {2, 5, "x..x..x..x..x...", "", ""}, {2, 6, "xx.xX.xx.xx.xX.X", "0010c10010010d13", "....s........s.s"},
    {3, 2, "................", "", ""}, {3, 5, "x..x..x..x..x...", "", ""}, {3, 6, "xx.xx.xx.xx.xx.X", "0010010010010013", "...............s"}, {3, 7, "X...............", "1000000000000000", ""},
    {4, 0, "X..xX...X..xX.x.", "", ""}, {4, 1, "....-..-....-.-x", "", ""}, {4, 2, "....X.......X...", "", ""}, {4, 3, "xxxxxxxxxxxxxxxx", "", ""}, {4, 4, "..X...X...X...X.", "", ""}, {4, 6, "xXxxXxxXxxXxXxXx", "0c100c1001c0d010", ".s...s....s.s.s."}, {4, 7, "......X.......X.", "0000001000000000", ""},
    {5, 0, "X.X.X.X.XXXXXXXX", "", ""}, {5, 1, "x.x.x.x.xxxxXXXX", "", ""}, {5, 6, "xxxxxxxxXXXXXXXX", "0000111133336666", "................"}};
const Bar TUNE_C[] = {
    {0, 0, "X...X...X...X...", "", ""}, {0, 3, "..-...-...-...-.", "", ""}, {0, 7, "...X......x.....", "0000000000000000", ""},
    {1, 0, "X...X...X...X...", "", ""}, {1, 3, "..x..-x...x..-x.", "", ""}, {1, 5, "..........-.....", "", ""}, {1, 6, "x.....x...x.....", "0000000000300000", ""}, {1, 7, "...X......x.....", "0000000000000000", ""},
    {2, 0, "X...X...X...X...", "", ""}, {2, 2, "....x.......x...", "", ""}, {2, 3, "-.x.-.x.-.x.-.xx", "", ""}, {2, 4, "......x.......x.", "", ""}, {2, 6, "x.....x...x..x..", "00000000003007a0", ""}, {2, 7, "...X......x..-..", "0003000000300300", ""},
    {3, 3, "....-.......-...", "", ""}, {3, 5, "......-.........", "", ""}, {3, 7, "X..x......X.....", "5005000000300000", ""},
    {4, 0, "X...X...X...X...", "", ""}, {4, 1, "..........-.....", "", ""}, {4, 2, "....x.......x...", "", ""}, {4, 3, "-xx.-xx.-xx.-xxx", "", ""}, {4, 4, "......x.......x.", "", ""}, {4, 5, "...-......-..-..", "", ""}, {4, 6, "x..x..x...x..x..", "00000000005003a0", ""}, {4, 7, "...X..-...x.....", "0005005000300000", ""},
    {5, 0, "X.......X.......", "", ""}, {5, 7, "X..x..X..x..X...", "0003005007000a00", ""}, {5, 4, "..............X.", "", ""}};
const Bar TUNE_D[] = {
    {0, 0, "X.....x...X.....", "", ""}, {0, 1, "....X.......X...", "", ""}, {0, 3, "x.xxx.xxx.xxx.xx", "", ""},
    {1, 0, "X..x..x...X.....", "", ""}, {1, 1, "....X.......X...", "", ""}, {1, 3, "x.xxx.xxx.xxx.xx", "", ""}, {1, 5, "..x..x..x...x...", "", ""}, {1, 6, "X.xx..X...xx..x.", "000c000000070050", ""},
    {2, 0, "X..x..x...X..x..", "", ""}, {2, 1, "....X..-....X...", "", ""}, {2, 2, "............X...", "", ""}, {2, 3, "x-xxx-xxx-xxx-xx", "", ""}, {2, 4, "..............x.", "", ""}, {2, 5, "..x..x..x...x...", "", ""}, {2, 6, "X.xxx.X..xxx.xx.", "000c0000003c0750", "...........s...."}, {2, 7, "x.....x.........", "0000003000000000", ""},
    {3, 1, "....X.......X...", "", ""}, {3, 5, "x.x..x..x.x..x..", "", ""}, {3, 7, "X.....X...X.....", "0000003000500000", ""},
    {4, 0, "X..x..x...X..x.x", "", ""}, {4, 1, "....X..-.-..X..-", "", ""}, {4, 2, "....X.......X...", "", ""}, {4, 3, "xxxxxxxxxxxxxxxx", "", ""}, {4, 4, "......x.......x.", "", ""}, {4, 5, "x.x..x..x.x..x..", "", ""}, {4, 6, "XxXx..XxX.xXx.Xx", "0c0c000c003c07a5", ".s.....s...s...."}, {4, 7, "x.....x...x.....", "0000003000500000", ""},
    {5, 0, "X..x..x.X.x.XXX.", "", ""}, {5, 1, "....X.....X.xxxX", "", ""}, {5, 6, "X.xx..X...XXXXXX", "000c0000000357ac", "..........sssss."}};

int tuneLen(int t) { return t == 0 ? 28 : t == 1 ? 27 : t == 2 ? 28 : 30; }
int noteOf(int c) { return c >= 97 ? c - 87 : c - 48; }
void subLoad(int t) {
  const bool on = Q.playing;
  const num vol = Q.volume;
  Song s;
  for (int k = 0; k < 40; k++) {
    Bar b;
    if (t == 0 && k < tuneLen(0)) b = TUNE_A[k];
    else if (t == 1 && k < tuneLen(1)) b = TUNE_B[k];
    else if (t == 2 && k < tuneLen(2)) b = TUNE_C[k];
    else if (t == 3 && k < tuneLen(3)) b = TUNE_D[k];
    else break;
    for (int i = 0; i < STEPS; i++) {
      Step &q = s.pat[b.pat][b.trk][i];
      const int c = ord(b.hits, i);
      q.vel = c == 45 ? 1 : c == 120 ? 2 : c == 88 ? 3 : 0;
      if (len(b.notes)) q.note = noteOf(ord(b.notes, i));
      if (len(b.ties)) q.slide = ord(b.ties, i) == 115;
    }
  }
  //                level tune decay tone pan send
  const num T[] = {.90, 0, .42, .45, 0, 0,     .62, 0, .40, .55, -.05, .12, .62, 0, .38, .50, .08, .22, .46, 0, .30, .55, .22, .04, .46, 0, .34, .50, -.18, .10, .50, 0, .45, .55, -.38, .30, .66, 0, .42, .40, 0, .16, .52, 0, .36, .42, .10, .55,
                   .90, -1, .50, .62, 0, .03,  .60, 0, .34, .70, 0, .10,    .62, 0, .30, .62, 0, .18,   .46, 0, .20, .74, .42, .03,  .48, 0, .28, .66, -.36, .10,  .52, 3, .40, .70, .4, .24,  .70, 0, .30, .46, 0, .10, .46, 0, .50, .46, 0, .5,
                   .82, 0, .52, .26, 0, 0,     .46, 0, .30, .40, .1, .3,    .54, 0, .40, .50, .14, .42,  .52, 0, .26, .66, .42, .16, .50, 0, .40, .60, -.42, .26,   .36, -2, .5, .4, -.5, .6,   .66, 0, .50, .16, 0, .04, .78, 0, .52, .46, 0, .74,
                   .84, 0, .54, .54, 0, .02,   .74, 0, .36, .68, 0, .18,    .56, 0, .34, .5, .1, .22,   .52, 0, .22, .70, .40, .04, .42, 0, .36, .5, -.2, .1,   .40, 0, .34, .5, .42, .26,  .76, 0, .36, .50, 0, .14, .56, 0, .3, .56, -.1, .46};
  const int kit[] = {1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1};
  //                bpm swing drive reso pump echo room root
  const num G_[] = {133, .10, .34, .46, .55, .30, .20, 33, 138, .0, .48, .56, .62, .22, .16, 31, 122, .16, .40, .20, .62, .55, .42, 29, 128, .06, .36, .42, .30, .28, .24, 32};
  for (int i = 0; i < TRACKS; i++) {
    Trk &k = s.trk[i];
    const int a = (t * TRACKS + i) * 6;
    k.level = T[a];
    k.tune = T[a + 1];
    k.decay = T[a + 2];
    k.tone = T[a + 3];
    k.pan = T[a + 4];
    k.send = T[a + 5];
    k.kit = kit[t * TRACKS + i];
  }
  s.bpm = G_[t * 8];
  s.swing = G_[t * 8 + 1];
  s.drive = G_[t * 8 + 2];
  s.reso = G_[t * 8 + 3];
  s.pump = G_[t * 8 + 4];
  s.echo = G_[t * 8 + 5];
  s.room = G_[t * 8 + 6];
  s.root = int(G_[t * 8 + 7]);
  const int chain[] = {0, 1, 1, 2, 2, 2, 4, 4, 3, 3, 1, 2, 4, 4, 4, 5};
  for (int i = 0; i < CHAIN; i++) s.chain[i] = chain[i];
  s.chainN = 16;
  s.follow = true;
  s.cue = 2;
  s.playing = on;
  s.volume = vol;
  Q = s;
  D.tune = t;
  D.title = TUNE_NAME[t];
}
void subMake() {
  if (D.made) return;
  D.made = true;
  subLoad(0);
}
void subPost() {
  subMake();
  synth().post(Q);
}
int patNow() { return synth().step() >= 0 && Q.follow ? idiv(synth().step(), STEPS) : Q.cue; }
void playStop() {
  Q.playing = !Q.playing;
  subPost();
}
void subWidget(num x, num y, num w, num h) {
  subMake();
  glassPanel(x, y, w, h, 26);
  const int st = synth().step();
  for (int t = 0; t < 8; t++)
    for (int i = 0; i < 16; i++) {
      const bool on = Q.pat[patNow()][t][i].vel > 0;
      const bool now = st >= 0 && st % STEPS == i;
      rr(x + 18 + i * 10.7, y + 18 + t * 10.7, 8, 8, 2.4, on ? TRK_C[t] : WHITE, on ? (now ? 1 : .80) : now ? .28 : .08);
    }
  disc(x + w - 36, y + h - 34, 21, PINE);
  if (Q.playing) {
    rr(x + w - 43, y + h - 43, 5, 18, 2, INK);
    rr(x + w - 34, y + h - 43, 5, 18, 2, INK);
  } else
    tri(x + w - 42, y + h - 44, x + w - 42, y + h - 24, x + w - 26, y + h - 34, INK);
  txt("Sublevel", x + 18, y + h - 42, 16, 12, PAPER);
  txt(fitTxt(D.title, 13.5, 112), x + 18, y + h - 22, 13.5, 10, MUTE);
  if (tap(x + w - 64, y + h - 62, 60, 60)) {
    playStop();
    blip(BL_TAP);
  } else if (tap(x, y, w, h)) {
    blip(BL_OPEN);
    S.act = A_SUB;
  }
}
void mutate() {  // a few notes change; the kick keeps its feet
  const int p = Q.cue;
  for (int k = 0; k < 7; k++) {
    const int t = 1 + int(rnd() * 7), i = int(rnd() * 16);
    Step &s = Q.pat[p][t][i];
    if (t >= V_ACID) {
      const int scale[] = {0, 0, 3, 5, 7, 10, 12, 15};
      s.note = scale[int(rnd() * 8)];
      if (rnd() < .5) s.vel = s.vel ? 0 : 1 + int(rnd() * 3);
      s.slide = t == V_ACID && rnd() < .25;
    } else if (t == V_CLAP || t == V_SNARE) {
      if (i % 4 != 0) s.vel = s.vel ? 0 : 1;
    } else
      s.vel = s.vel ? 0 : 1 + int(rnd() * 2);
  }
}
void padTile(num x, num y, num w, num h, int c, bool on, num glow_ = 0) {
  rr(x, y, w, h, 5, on ? c : 0x322f3b);
  if (on) grad(x, y, w, h * .5, 5, WHITE, WHITE, .14);
  if (glow_ > 0) rr(x, y, w, h, 5, WHITE, glow_);
}
void subDraw() {
  subMake();
  if (hasKey(KEY_A)) playStop();
  bool dirty = false;
  grad(0, 0, 720, 840, 0, 0x211f28, 0x121116);
  const int st = synth().step(), pat = Q.cue, playPat = st >= 0 ? idiv(st, STEPS) : -1, col = st >= 0 ? st % STEPS : -1;
  if (st != D.prev) {
    if (st >= 0)
      for (int t = 0; t < 8; t++)
        if (Q.pat[playPat][t][col].vel > 0 && !Q.trk[t].mute) D.pop[t] = 1;
    D.prev = st;
  }
  for (int t = 0; t < 8; t++) D.pop[t] = damp(D.pop[t], 0, 9, dtNow);
  // ---- transport
  {
    const bool d = held(16, 52, 60, 48);
    grad(16, 52, 60, 48, 12, Q.playing ? 0x62d884 : 0xffc23c, Q.playing ? 0x2f9c55 : 0xe08a14, d ? .8 : 1);
    if (Q.playing) rr(37, 67, 18, 18, 3, INK);
    else tri(38, 64, 38, 88, 60, 76, INK);
    if (tap(16, 52, 60, 48)) {
      Q.playing = !Q.playing;
      dirty = true;
    }
    rr(84, 52, 206, 48, 12, 0x0c0b10);
    txt(fitTxt(D.title, 18, 126), 187, 69, 18, 12, PINE, 0);
    txt(Q.follow ? "song" : "loop", 187, 89, 12.5, 11, MUTE, 0);
    txt("\210", 102, 76, 17, 14, PAPER, 0);
    txt("\207", 272, 76, 17, 14, PAPER, 0);
    const int go = tap(84, 52, 46, 48) ? 3 : tap(244, 52, 46, 48) ? 1 : 0;
    if (go) {
      subLoad((D.tune + go) % 4);
      dirty = true;
      blip(BL_TAP);
    }
    rr(298, 52, 124, 48, 12, 0x0c0b10);
    if (held(298, 52, 124, 48) && !P.hit && P.dy != 0) {
      Q.bpm = clamp(Q.bpm - P.dy * .3, 60, 200);
      dirty = true;
    }
    txt(str(int(Q.bpm + .5)), 360, 71, 26, 12, PAPER, 0);
    txt("BPM  drag", 360, 90, 11.5, 11, MUTE, 0);
    if (tap(298, 52, 32, 48)) {
      Q.bpm = fmax(60, floor(Q.bpm + .5) - 1);
      dirty = true;
    }
    if (tap(390, 52, 32, 48)) {
      Q.bpm = fmin(200, floor(Q.bpm + .5) + 1);
      dirty = true;
    }
    txt("\206", 312, 71, 18, 12, MUTE, 0);
    txt("+", 408, 71, 18, 12, MUTE, 0);
    if (button(430, 52, 74, 48, Q.follow ? "SONG" : "LOOP", Q.follow ? 0x4f9cff : 0x3a3745, Q.follow ? INK : PAPER, 14, 12)) {
      Q.follow = !Q.follow;
      dirty = true;
    }
    if (button(510, 52, 90, 48, "MUTATE", 0x5a3fb0, PAPER, 14, 12)) {
      mutate();
      dirty = true;
    }
    if (button(606, 52, 98, 48, "CLEAR " + sub("ABCDEFGH", pat, 1), 0x3a3745, PAPER, 14, 12)) {
      for (int t = 0; t < TRACKS; t++)
        for (int i = 0; i < STEPS; i++) Q.pat[pat][t][i] = Step();
      dirty = true;
    }
  }
  // ---- the song: sixteen links of the chain, over the steps
  const num gx = 130, gw = 36;
  txt("CHAIN", 24, 120, 12.5, 13, MUTE);
  for (int i = 0; i < CHAIN; i++) {
    const num x = gx + i * gw;
    const bool on = i < Q.chainN;
    rr(x, 108, gw - 4, 24, 6, on ? 0x3d3a48 : 0x1c1a22);
    if (on) txt(sub("ABCDEFGH", Q.chain[i], 1), x + 16, 120, 14, 13, Q.follow ? PAPER : MUTE, 0);
    if (tap(x, 106, gw - 4, 28)) {  // choose the pattern in hand; again on the same one ends the chain there
      if (i >= Q.chainN) {
        for (int k = Q.chainN; k <= i; k++) Q.chain[k] = pat;
        Q.chainN = i + 1;
      } else if (Q.chain[i] == pat && i > 0 && i == Q.chainN - 1) Q.chainN = i;
      else Q.chain[i] = pat;
      dirty = true;
      blip(BL_KEY);
    }
  }
  // ---- the grid
  const num gy = 140, gh = 36;
  if (!P.down) D.paint = false;
  for (int t = 0; t < TRACKS; t++) {
    const num y = gy + t * gh;
    const bool sel = D.sel == t;
    if (sel) rr(12, y - 1, 696, gh - 1, 8, WHITE, .07);
    rr(16, y + 3, 6, gh - 9, 3, TRK_C[t], Q.trk[t].mute ? .3 : 1);
    if (D.pop[t] > .02) glow(19, y + gh * .5, 24, TRK_C[t], D.pop[t]);
    txt(TRK_NAME[t], 30, y + 16, 13.5, sel ? 14 : 12, Q.trk[t].mute ? 0x6a6676 : PAPER);
    if (tap(12, y, 80, gh)) {
      D.sel = t;
      blip(BL_N + t);
    }
    rr(96, y + 7, 26, 20, 6, Q.trk[t].mute ? STOP : 0x322f3b);
    txt("M", 109, y + 17, 12, 14, Q.trk[t].mute ? WHITE : MUTE, 0);
    if (tap(94, y + 2, 32, gh - 4)) {
      Q.trk[t].mute = !Q.trk[t].mute;
      dirty = true;
    }
    for (int i = 0; i < STEPS; i++) {
      const num x = gx + i * gw;
      Step &s = Q.pat[pat][t][i];
      const bool now = i == col && playPat == pat;
      padTile(x, y + 2, gw - 4, gh - 6, s.vel == 1 ? mix(0x322f3b, TRK_C[t], .5) : TRK_C[t], s.vel > 0, now ? (s.vel ? .5 : .16) : 0);
      if (!s.vel && idiv(i, 4) % 2 == 0) rr(x, y + 2, gw - 4, gh - 6, 5, WHITE, .035);
      if (s.vel == 3) disc(x + gw - 10, y + 9, 2.4, WHITE);
      if (s.slide && s.vel) ln(x + 6, y + gh - 10, x + gw + 2, y + gh - 10, 3, WHITE, .8);
      if (uiOn && P.down && within(P.x, P.y, x, y, gw, gh) && within(P.sx, P.sy, gx, gy, gw * 16, gh * 8)) {
        if (!D.paint) {  // the first one decides what the rest of the stroke does
          D.paint = true;
          D.brush = s.vel ? 0 : i % 4 == 0 ? 3 : 2;
          D.lane = t;
        }
        if (t == D.lane && (s.vel > 0) != (D.brush > 0)) {
          s.vel = D.brush;
          D.sel = t;
          dirty = true;
          if (D.brush && !Q.playing) blip(BL_N + t);
        }
      }
    }
  }
  for (int i = 1; i < 4; i++) ln(gx + i * 4 * gw - 2, gy + 2, gx + i * 4 * gw - 2, gy + gh * 8 - 4, 1, WHITE, .16);
  // ---- patterns
  const num py = 434;
  for (int i = 0; i < PATTERNS; i++) {
    const num x = 16 + i * 60;
    const bool on = pat == i, live = playPat == i;
    if (button(x, py, 54, 36, sub("ABCDEFGH", i, 1), on ? PINE : 0x322f3b, on ? INK : PAPER, 18, 10)) {
      if (D.copy >= 0 && D.copy != i) {
        for (int t = 0; t < TRACKS; t++)
          for (int k = 0; k < STEPS; k++) Q.pat[i][t][k] = cp(Q.pat[D.copy][t][k]);
        say("Pattern copied");
      }
      D.copy = -1;
      Q.cue = i;
      dirty = true;
    }
    if (live) rr(x + 12, py + 30, 30, 3, 1.5, LEAF);
  }
  if (button(500, py, 92, 36, D.copy >= 0 ? "to\217" : "COPY", D.copy >= 0 ? LEAF : 0x3a3745, D.copy >= 0 ? INK : PAPER, 14, 10)) D.copy = D.copy >= 0 ? -1 : pat;
  if (button(598, py, 106, 36, "REC PADS", D.rec ? STOP : 0x3a3745, PAPER, 14, 10)) D.rec = !D.rec;
  // ---- the chosen track: loudness of each hit, or its notes
  const int t = D.sel;
  Trk &k = Q.trk[t];
  const bool notes = t >= V_ACID;
  const num ly = 480, lh = 84;
  txt(TRK_NAME[t], 24, ly + 14, 16, 14, TRK_C[t]);
  const Str kits = t == V_ACID ? (k.kit ? Str("SQUARE") : Str("SAW")) : t == V_STAB ? (k.kit ? Str("GLASS") : Str("ANALOG")) : k.kit ? Str("909") : Str("808");
  if (button(20, ly + 28, 98, 28, kits, 0x4a4656, PAPER, 15, 9)) {
    k.kit = 1 - k.kit;
    dirty = true;
    blip(BL_N + t);
  }
  txt(notes ? "drag notes" : "drag loudness", 24, ly + 70, 12, 10, MUTE);
  rr(gx - 4, ly, gw * 16 + 4, lh, 8, 0x0c0b10);
  if (notes)
    for (int i = 0; i < 3; i++) ln(gx, ly + lh - 6 - i * 36, gx + gw * 16 - 6, ly + lh - 6 - i * 36, 1, WHITE, .10);
  for (int i = 0; i < STEPS; i++) {
    Step &s = Q.pat[pat][t][i];
    const num x = gx + i * gw;
    if (uiOn && P.down && within(P.sx, P.sy, gx, ly, gw * 16, lh) && P.x >= x && P.x < x + gw) {
      const num v = sat((ly + lh - 6 - P.y) / (lh - 12));
      if (notes) {
        const int n = int(v * 24 + .5);
        if (n != s.note || !s.vel) {
          s.note = n;
          if (!s.vel) s.vel = 2;
          dirty = true;
          if (!Q.playing) blip(BL_N + t, 1 + n / 100.0);
        }
      } else {
        const int n = v < .08 ? 0 : v < .42 ? 1 : v < .76 ? 2 : 3;
        if (n != s.vel) {
          s.vel = n;
          dirty = true;
        }
      }
    }
    if (notes) {
      const num y = ly + lh - 9 - s.note * 3.0;
      if (s.vel) {
        rr(x, y - 4, gw - 4, 9, 4, TRK_C[t], s.vel == 1 ? .55 : 1);
        if (s.vel == 3) rr(x, y - 4, gw - 4, 9, 4, WHITE, .35);
        txt(NOTE[(Q.root + s.note) % 12], x + 16, s.note > 18 ? y + 13 : y - 12, 11.5, 12, PAPER, 0, .9);
      }
      if (s.slide && s.vel) ln(x + gw - 8, y, x + gw + 4, y, 3, WHITE);
    } else if (s.vel) rr(x, ly + lh - 6 - s.vel * 24, gw - 4, s.vel * 24, 4, TRK_C[t], .5 + s.vel * .16);
    if (i == col && playPat == pat) rr(x, ly, gw - 4, lh, 4, WHITE, .08);
  }
  // ---- its knobs, and the ones for everything
  const num ky = 602;
  const num a0 = k.level, a1 = k.tune, a2 = k.decay, a3 = k.tone, a4 = k.pan, a5 = k.send;
  k.level = knob(k.level, 48, ky, 23, "LEVEL", TRK_C[t], 0);
  k.tune = knob((k.tune + 12) / 24, 114, ky, 23, "TUNE", TRK_C[t]) * 24 - 12;
  if (fabs(k.tune) < .35) k.tune = 0;
  k.decay = knob(k.decay, 180, ky, 23, "DECAY", TRK_C[t], 0);
  k.tone = knob(k.tone, 246, ky, 23, "TONE", TRK_C[t], 0);
  k.pan = knob((k.pan + 1) * .5, 312, ky, 23, "PAN", TRK_C[t]) * 2 - 1;
  k.send = knob(k.send, 378, ky, 23, "SEND", TRK_C[t], 0);
  if (a0 != k.level || fabs(a1 - k.tune) > 1e-9 || a2 != k.decay || a3 != k.tone || fabs(a4 - k.pan) > 1e-9 || a5 != k.send) dirty = true;
  if (t == V_ACID) {
    const num r0 = Q.reso;
    Q.reso = knob(Q.reso, 444, ky, 23, "RESO", 0x9fe0ff, 0);
    if (r0 != Q.reso) dirty = true;
    if (button(484, ky - 18, 104, 36, "SLIDES", 0x34506e, PAPER, 14, 10)) {
      for (int i = 0; i < STEPS; i++) Q.pat[pat][t][i].slide = Q.pat[pat][t][i].vel > 0 && rnd() < .3;
      dirty = true;
    }
  } else
    for (int i = 0; i < 8; i++) {  // meters
      const num v = sat(synth().meter(i) * 1.1);
      rr(440 + i * 18, ky - 24, 12, 52, 4, 0x0c0b10);
      rr(440 + i * 18, ky + 28 - 52 * v, 12, fmax(3, 52 * v), 4, TRK_C[i]);
    }
  rr(608, ky - 27, 96, 32, 10, 0x322f3b);
  txt("ROOT " + NOTE[Q.root % 12], 656, ky - 11, 14.5, 13, PAPER, 0);
  if (tap(608, ky - 27, 48, 32)) {
    Q.root = imax(24, Q.root - 1);
    dirty = true;
  }
  if (tap(656, ky - 27, 48, 32)) {
    Q.root = imin(45, Q.root + 1);
    dirty = true;
  }
  if (button(608, ky + 10, 96, 28, "808 / 909", 0x4a4656, PAPER, 13, 9)) {  // the whole kit
    const int n = 1 - Q.trk[0].kit;
    for (int i = 0; i < V_ACID; i++) Q.trk[i].kit = n;
    dirty = true;
    say(n ? "The 909 side: snap and grit" : "The 808 side: boom and air");
  }
  // ---- the bottom row: filter pad, master, pads
  const num by = 656, bh = 150;
  rr(16, by, 190, bh, 14, 0x0c0b10);
  if (held(16, by, 190, bh)) {
    Q.cut = clamp((P.x - 24) / 174, 0, 1);
    D.xy = clamp((by + bh - 8 - P.y) / (bh - 16), 0, 1);
    Q.echo = D.xy;
    dirty = true;
  } else if (D.xy > 0 || fabs(Q.cut - .5) > .001) {
    if (P.up && within(P.sx, P.sy, 16, by, 190, bh)) {  // letting go brings it back
      Q.cut = .5;
      dirty = true;
      D.xy = 0;
    }
  }
  for (int i = 0; i < 9; i++)
    for (int j = 0; j < 7; j++) {
      const num x = 28 + i * 20.8, y = by + 14 + j * 20.3, d = hypot(x - (24 + Q.cut * 174), y - (by + bh - 8 - Q.echo * (bh - 16)));
      disc(x, y, 1.6 + 3.4 * exp(-d * d / 900) * (1 + S.energy), mix(0x4a4656, PINE, exp(-d * d / 2200)));
    }
  ring(24 + Q.cut * 174, by + bh - 8 - Q.echo * (bh - 16), 10, 3, PAPER);
  txt(Q.cut < .49 ? "LOW PASS" : Q.cut > .51 ? "HIGH PASS" : "FILTER", 111, by + bh - 13, 12, 13, PAPER, 0, .8);
  txt("ECHO", 28, by + 16, 11, 13, PAPER, -1, .6);
  const num m0 = Q.drive, m1 = Q.pump, m2 = Q.echo, m3 = Q.room, m4 = Q.swing, m5 = Q.volume;
  Q.drive = knob(Q.drive, 244, by + 28, 23, "DRIVE", PINE, 0);
  Q.pump = knob(Q.pump, 310, by + 28, 23, "PUMP", PINE, 0);
  Q.echo = knob(Q.echo, 376, by + 28, 23, "ECHO", PINE, 0);
  Q.room = knob(Q.room, 244, by + 104, 23, "ROOM", PINE, 0);
  Q.swing = knob(Q.swing, 310, by + 104, 23, "SWING", PINE, 0);
  Q.volume = knob(Q.volume, 376, by + 104, 23, "VOLUME", LEAF, 0);
  if (m0 != Q.drive || m1 != Q.pump || m2 != Q.echo || m3 != Q.room || m4 != Q.swing || m5 != Q.volume) dirty = true;
  for (int i = 0; i < 8; i++) {
    const num x = 420 + (i % 4) * 72, y = by + idiv(i, 4) * 77, h = 71;
    const bool d = held(x, y, 66, h);
    grad(x, y, 66, h, 12, mix(0x3a3745, TRK_C[i], d ? 1 : .30 + .7 * D.pop[i]), mix(0x24222b, TRK_C[i], d ? .9 : .14 + .6 * D.pop[i]));
    edge(x, y, 66, h, 12, 1, WHITE, .16);
    txt(TRK_NAME[i], x + 33, y + h - 14, 12, 13, PAPER, 0);
    if (struck(x, y, 66, h)) {
      blip(BL_N + i);
      D.pop[i] = 1;
      if (D.rec && col >= 0) {
        Step &s = Q.pat[playPat][i][col];
        s.vel = 2;
        dirty = true;
      }
    }
  }
  if (dirty) subPost();
}
bool subGive(Item &it) {
  subMake();
  it.kind = IT_BEAT;
  it.tint = 0xff8a4a;
  it.name = D.title + " " + sub("ABCDEFGH", Q.cue, 1);
  it.a = int(Q.bpm + .5);
  Str d;
  num top = 0;
  for (int i = 0; i < STEPS; i++) {
    num v = 0;
    for (int t = 0; t < TRACKS; t++) {
      const Step &s = Q.pat[Q.cue][t][i];
      v += s.vel * (t == 0 ? 1.5 : t > 5 ? 1 : .6);
      d += str(s.vel) + chr(97 + s.note) + (s.slide ? "s" : ".");
    }
    it.loop[i] = v;
    top = fmax(top, v);
  }
  for (int i = 0; i < 16; i++) it.loop[i] = fmax(.06, it.loop[i] / fmax(1, top));
  it.data = d;
  return top > 0;
}
Str subTake(const Item &it) {
  subMake();
  const int p = Q.cue;
  Str r;
  if (it.kind == IT_NUMBER) {
    num v = fabs(savedNumber(it.data));
    if (v < 1e-9) v = 120;
    while (v < 60) v *= 2;
    while (v > 200) v /= 2;
    Q.bpm = v;
    r = it.name + " makes " + fix(v, 1) + " BPM";
  } else if (it.kind == IT_BEAT && len(it.data) >= STEPS * TRACKS * 3) {
    for (int i = 0; i < STEPS; i++)
      for (int t = 0; t < TRACKS; t++) {
        const int k = (i * TRACKS + t) * 3;
        Step &s = Q.pat[p][t][i];
        s.vel = int(clamp(ord(it.data, k) - 48, 0, 3));
        s.note = int(clamp(ord(it.data, k + 1) - 97, 0, 24));
        s.slide = ord(it.data, k + 2) == 115;
      }
    r = "Pattern " + sub("ABCDEFGH", p, 1) + " is now " + it.name;
  } else {  // anything else is heard as a bassline in a minor scale
    const int scale[] = {0, 3, 5, 7, 10, 12, 15, 17, 19};
    num mean = 0;
    for (int i = 0; i < 16; i++) mean += it.loop[i] / 16;
    for (int i = 0; i < 16; i++) {
      const num v = it.loop[i];
      Step &s = Q.pat[p][V_ACID][i];
      s.note = scale[int(clamp(v * 8.99, 0, 8))];
      s.vel = v > mean * 1.35 ? 3 : v > mean * .62 || i % 4 == 2 ? 2 : 0;
      s.slide = i < 15 && fabs(it.loop[i + 1] - v) > .22 && s.vel > 0;
    }
    D.sel = V_ACID;
    r = "A bassline from " + it.name;
  }
  subPost();
  return r;
}
// ============================================================================
//  WALLS, the page of The Strip, and Read Me.
// ============================================================================
void wallsDraw() {
  wallpaper(0, 0, 720, 840);
  rr(0, 0, 720, 840, 0, 0x0a0910, .62);
  txt("Walls", 34, 84, 34, 12, PAPER);
  txt("Grown by the phone, never the same twice", 34, 116, 15, 10, PAPER, -1, .75);
  const num was = tS, wx = tX, wy = tY;
  for (int i = 0; i < 6; i++) {
    const num x = 34 + (i % 3) * 222, y = 140 + idiv(i, 3) * 232, w = 208, h = 176;
    const bool on = S.wall == i;
    shade(x, y + 6, w, h, 18, 14, BLACK, .5);
    tX = wx + (x + w * .5 - 360 * w / 720.0) * was;
    tY = wy + (y + h * .5 - 420 * w / 720.0) * was;
    tS = was * w / 720;
    const num v0 = (840 - h / (w / 720.0)) * .5;
    wall(i, S.wallT + i * 40, i == 5 ? hourNow() : S.react ? S.energy : 0, PAL_A[S.pal], PAL_B[S.pal], 0, v0, 720, 840 - 2 * v0);
    tS = was;
    tX = wx;
    tY = wy;
    edge(x, y, w, h, 4, on ? 4 : 1, on ? PINE : WHITE, on ? 1 : .3);
    if (on) {
      disc(x + w - 20, y + 20, 13, PINE);
      txt("\221", x + w - 20, y + 20, 17, 16, INK, 0);
    }
    txt(WALL_NAME[i], x + 2, y + h + 17, 16, 12.5, PAPER);
    txt(fitTxt(WALL_WHAT[i], 12.5, w), x + 2, y + h + 37, 12.5, 10, PAPER, -1, .65);
    if (tap(x, y, w, h + 44)) {
      S.wall = i;
      blip(BL_TAP);
    }
  }
  txt("Colours", 34, 628, 17, 12.5, PAPER);
  for (int i = 0; i < 6; i++) {
    const num x = 34 + i * 111, y = 646;
    grad(x, y, 98, 42, 21, PAL_A[i], PAL_B[i]);
    edge(x, y, 98, 42, 21, S.pal == i ? 3.5 : 1, S.pal == i ? WHITE : WHITE, S.pal == i ? 1 : .3);
    txt(PAL_NAME[i], x + 49, y + 21, 14, 13, INK, 0, .8);
    if (tap(x, y, 98, 42)) {
      S.pal = i;
      blip(BL_TAP);
    }
  }
  txt("Speed", 34, 728, 17, 12.5, PAPER);
  S.speed = slider(S.speed / 3, 110, 728, 250, PINE) * 3;
  if (chip(400, 710, 286, 36, S.react ? "Moves with the music" : "Keeps its own time", S.react)) S.react = !S.react;
  txt("Six drawings, six palettes. Take a loop from The Strip and it picks one for you.", 34, 780, 14, 10, PAPER, -1, .7);
}
Scroll stripRoll;
int stripSel = -1;
const Str PATHS[] = {"photo  \207  bassline, garden, race, tempo", "beat  \207  garden, race course, a letter", "place  \207  bassline, garden, a letter", "number  \207  tempo, a race, a place", "drive  \207  bassline, hedges, a sum", "slither  \207  drum line, a race, a letter"};
void stripDraw() {
  grad(0, 0, 720, 840, 0, 0x17131f, 0x07060a);
  glow(360, 230, 420, len(strip) ? last(strip).tint : 0x6a48d0, .28);
  if (stripSel >= len(strip)) stripSel = len(strip) - 1;
  if (stripSel < 0 && len(strip)) stripSel = len(strip) - 1;
  Item none;
  const bool any = stripSel >= 0;
  ribbon3(360, 226, 100, S.t * .7, any ? strip[stripSel] : none, any);
  txt("The Strip", 360, 66, 30, 13, PAPER, 0);
  txt(any ? strip[stripSel].name : Str("One side. No other app."), 360, 392, 22, 12, any ? strip[stripSel].tint : PAPER, 0);
  txt(any ? "a " + ITEM_NAME[strip[stripSel].kind] + ", as sixteen steps" : Str("Nothing on it yet"), 360, 418, 15, 10, MUTE, 0);
  for (int i = 0; i < 8; i++) {
    const num x = 24 + (i % 4) * 170, y = 444 + idiv(i, 4) * 92;
    const bool has = i < len(strip), on = has && i == stripSel;
    rr(x, y, 162, 84, 16, on ? strip[i].tint : WHITE, on ? .24 : .07);
    edge(x, y, 162, 84, 16, on ? 2 : 1, on ? strip[i].tint : WHITE, on ? 1 : .12);
    if (!has) {
      txt("free", x + 81, y + 42, 14, 10, 0x5a5664, 0);
      continue;
    }
    loopArt(strip[i], x + 12, y + 10, 138, 38);
    txt(fitTxt(strip[i].name, 14, 142), x + 81, y + 66, 14, 11, PAPER, 0);
    if (tap(x, y, 162, 84)) {
      stripSel = i;
      blip(BL_STRIP, .6);
    }
  }
  if (any) {
    // where to: open an app with this in hand
    const int to[] = {A_SUB, A_SNAKE, A_MINI, A_MAPS, A_MAIL, A_CALC, A_WALLS};
    txt("Give it to", 34, 652, 16, 12, PAPER);
    for (int i = 0; i < 7; i++) {
      const num x = 34 + i * 84;
      iconArt(to[i], x, 670, 64);
      if (tap(x - 6, 664, 78, 84)) {
        const Item it = cp(strip[stripSel]);
        openApp(to[i]);
        say(takeNow(it));
        return;
      }
    }
    if (button(622, 676, 78, 52, "Drop", 0x3a2430, 0xff9aa8, 15, 16)) cut(strip, stripSel);
  } else {
    for (int i = 0; i < 6; i++) txt(PATHS[i], 360, 650 + i * 21, 15, 10.5, PAPER, 0, .75);
  }
  txt("In any app, touch the turning band at the top to put things on or take them off", 360, 786, 13.5, 10, MUTE, 0);
}
const Str GUIDE[] = {
    "#The special feature: The Strip", "Phones are full of walls. A photo lives in one app, a beat in another, and between them there is a clipboard that remembers one thing and understands none of it.",
    "A Moebius strip has only one side. Start drawing a line on the front and you end up on the back without crossing an edge. The Strip works the same way: whatever one app makes, every other app can use, and there is no app that is \"the other side\".",
    "Everything on it is kept as sixteen numbers between 0 and 1, plus what it was to begin with. Sixteen is a bar of music, the columns of a photo, the legs of a drive, the words of a sentence. So every app needs to learn only one thing, and ten apps get along in every combination.",
    "#Try this", "1. Take a photo. Touch the band at the top, then \"Put it on\". Open Sublevel, touch the band, tap the photo: that skyline is now a bassline.",
    "2. Put the pattern on, open Snake Cubed, take it: the beat grows as hedges.", "3. Work out 7 \204 19 in the Calculator and give it to Sublevel: 133 beats a minute.", "4. Drive round the block in Gridlock Mini, then mail the drive to Vic. He will have opinions.",
    "#The apps", "Gridlock Mini: an island city from above. Six jobs, traffic, police, a paint shop that asks nothing. Arrows, Space, Shift, Enter. Or the stick and the buttons.",
    "Snake Cubed: a garden on six sides. Up is always up in the picture. A whole pineapple is worth ten.", "Camera: live, with twelve pictures. If they cannot be saved, a yellow bar says so and why.",
    "OOrwell Maps: every street, the way there, turn by turn. Tap anywhere to go there.", "Mail: offline. Letters stay here. People answer.", "Calculator: brackets, functions, memory and a paper tape.",
    "Sublevel: eight voices of the 808 and 909 family, an acid line and chords, made up sample by sample. Space starts and stops.", "Walls: six wallpapers that are formulas, not films.",
    "#How it is made", "One set of sources. In a browser it runs as JavaScript, in GRIDLOCK '02 as C++. Both hand the same triangles to the same shader. No libraries, no images, no fonts, no samples, no network.", "Ominous Industries OS\200"};
const int GUIDE_N = 21;
Scroll guideRoll;
void guideDraw() {
  grad(0, 0, 720, 840, 0, 0xfbf5e6, 0xf3e9d0);
  rr(0, 0, 720, 44, 0, 0x3a3020);
  num y = 64 - guideRoll.y, h = 200;
  clip(0, 44, 720, 796);
  pineapple(92, y + 74, 130);
  txt("Read Me", 176, y + 50, 46, 13, INK);
  txt("Ominous Industries OS\200 for IFONE", 178, y + 92, 18, 10.5, 0x7a6a48);
  y += 160;
  for (int i = 0; i < GUIDE_N; i++) {
    const Str s = GUIDE[i];
    if (ord(s, 0) == 35) {
      y += 14;
      txt(sub(s, 1), 40, y + 18, 24, 13.5, 0xc2501c);
      y += 44;
      h += 58;
    } else {
      const num d = para(s, 40, y, 17.5, 10.3, 0x2c2618, 640, 26) + 12;
      y += d;
      h += d;
    }
  }
  unclip();
  scroll(guideRoll, 0, 44, 720, 796, h + 90);
  if (hasKey(KEY_DOWN)) guideRoll.y = guideRoll.y + 80;
  if (hasKey(KEY_UP)) guideRoll.y = fmax(0, guideRoll.y - 80);
  scrollBar(guideRoll, 712, 50, 760, h + 90);
}

//#native
Str esc(const Str &s);
Str unesc(const Str &s);
Str nextWord();
int nextInt(int lo, int hi);
// ============================================================================
//  HEADHUNT: temp work for people with shotguns. After dark it knows which
//  stations are infested, what clearing them pays and how he did last time.
//  This half is what is on the glass; the offers are made in 26_jobs.inc.
// ============================================================================
const int HC_WALL = 0x171412, HC_TILE = 0x211c19, HC_LIME = 0xc6f03a, HC_RED = 0xff4b33, HC_CARD = 0xf2e8d0, HC_CARD2 = 0xe2d4b2, HC_TYPE = 0x221b16, HC_FADE = 0x857760, HC_DIM = 0xa0968a, HC_GOLD = 0xf3b32a;
enum { HP_JOBS = 0, HP_LINE, HP_KINDS, HP_ME, HP_TALK, HP_STARS, HP_TERMS, HP_N };
const Str HP_NAME[] = {"Jobs", "Line", "Guide", "Career", "Marcy", "Reviews", "Terms"};
