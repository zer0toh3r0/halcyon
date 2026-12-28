struct Ev {
  int phase = 0;
  num x = 0, y = 0;
};
struct Ptr {
  bool down = false, hit = false, up = false, drag = false;
  num x = 0, y = 0, sx = 0, sy = 0, dx = 0, dy = 0, t = 0, vy = 0;
};
// Something on The Strip: sixteen numbers that any app can read, and what it was to begin with.
struct Item {
  int kind = 0, tint = 0xf7b51c, a = 0;
  Str name, data;
  num loop[16] = {};
  num x = 0, z = 0;
};
enum { IT_PHOTO = 0, IT_BEAT, IT_PLACE, IT_NUMBER, IT_MAIL, IT_RUN, IT_SLITHER, IT_WALL };
const Str ITEM_NAME[] = {"photo", "beat", "place", "number", "letter", "drive", "slither", "wallpaper"};
struct Sys {
  int app = -1, wall = 0, pal = 0, act = -1;
  num open = 0, fold = 0, bootT = 0, unlock = 0, t = 0, wallT = 0, speed = 1, drawer = 0, sayT = 0, energy = 0, homeT = 0, shake = 0, grab = -1;
  bool ready = false, react = true, closing = false, drawerOn = false, clockHour = true;
  Str say;
  Clock clk;
  num askClock = 0;
};
Sys S;
Ptr P;
Vec<Ev> events;
Vec<int> pressed;  // keys since the last frame, oldest first
bool keyOn[16] = {};
Str typed;
bool uiOn = true, wantClose = false;
num wheelY = 0, dtNow = 1 / 60.0;
Vec<Item> strip;
//#native
static Host *H = nullptr;
//#end

// ---- what the apps provide ----
bool editingText();
void miniTick(num dt);
void miniDraw();
void miniEnter();
bool miniGive(Item &it);
Str miniTake(const Item &it);
void snakeTick(num dt);
void snakeDraw();
bool snakeGive(Item &it);
Str snakeTake(const Item &it);
void camDraw();
void camTick(num dt);
bool camGive(Item &it);
void mapsDraw();
void mapsWidget(num x, num y, num w, num h);
bool mapsGive(Item &it);
Str mapsTake(const Item &it);
void mailTick(num dt);
void mailDraw();
int mailUnread();
bool mailGive(Item &it);
Str mailTake(const Item &it);
void calcDraw();
bool calcGive(Item &it);
Str calcTake(const Item &it);
void subDraw();
void subWidget(num x, num y, num w, num h);
bool subGive(Item &it);
Str subTake(const Item &it);
void subPost();
void wallsDraw();
void stripDraw();
void guideDraw();
//#native
void huntDraw();
void huntMark(num t);
void huntWidget(num x, num y, num w, num h);
void huntPing();
void huntPost();
void huntLoad();
Str huntSave();
int huntBadge();
bool huntGive(Item &it);
Str huntTake(const Item &it);
void marcyFace(num x, num y, num r, bool talks = false);
//#end

void blip(int id, num gain = 1) { synth().blip(id, gain); }
void say(const Str &s) {
  S.say = s;
  S.sayT = 2.6;
}
bool hasKey(int k) {  // takes a key press if there is one
  for (int i = 0; i < len(pressed); i++)
    if (pressed[i] == k) {
      cut(pressed, i);
      return true;
    }
  return false;
}

// ---- touch -----------------------------------------------------------------
bool within(num px, num py, num x, num y, num w, num h) { return px >= x && py >= y && px < x + w && py < y + h; }
bool gestureInside(num x, num y, num w, num h) {
  return within(P.sx, P.sy, x, y, w, h) && within(P.x, P.y, x, y, w, h);
}
bool tap(num x, num y, num w, num h) {
  if (!uiOn || !P.up || P.drag || !gestureInside(x, y, w, h)) return false;
  P.up = false;
  return true;
}
bool held(num x, num y, num w, num h) { return uiOn && P.down && within(P.sx, P.sy, x, y, w, h); }
bool struck(num x, num y, num w, num h) { return uiOn && P.hit && within(P.x, P.y, x, y, w, h); }
bool button(num x, num y, num w, num h, const Str &s, int c, int ink, num size = 19, num r = 14) {
  const bool d = held(x, y, w, h) && within(P.x, P.y, x, y, w, h);
  grad(x, y, w, h, r, lit(c, d ? .82 : 1.08), lit(c, d ? .78 : .94));
  edge(x, y, w, h, r, 1, WHITE, .12);
  txt(s, x + w * .5, y + h * .5, size, 13, ink, 0);
  if (!tap(x, y, w, h)) return false;
  blip(BL_TAP);
  return true;
}
bool chip(num x, num y, num w, num h, const Str &s, bool on, int c = 0xf7b51c, num size = 16) {
  const bool d = held(x, y, w, h);
  rr(x, y, w, h, h * .5, on ? c : WHITE, on ? 1 : d ? .18 : .09);
  txt(s, x + w * .5, y + h * .5, size, 12, on ? INK : PAPER, 0, on ? 1 : .86);
  if (!tap(x, y, w, h)) return false;
  blip(BL_TAP);
  return true;
}
num slider(num v, num x, num y, num w, int c) {  // 0..1
  if (held(x - 12, y - 18, w + 24, 36)) v = sat((P.x - x) / w);
  rr(x, y - 3, w, 6, 3, WHITE, .14);
  rr(x, y - 3, fmax(6, w * v), 6, 3, c);
  shade(x + w * v - 11, y - 9, 22, 22, 11, 5, BLACK, .5);
  disc(x + w * v, y, 11, PAPER);
  return v;
}
num knob(num v, num x, num y, num r, const Str &label, int c, num rest = .5) {  // 0..1, drag up and down
  const bool h = held(x - r - 6, y - r - 6, r * 2 + 12, r * 2 + 26);
  if (h && !P.hit) v = sat(v - P.dy * .0055 + P.dx * .0025);
  if (h) S.grab = 1;
  const num a = PI * .75 + v * PI * 1.5, z = PI * .75 + rest * PI * 1.5;
  shade(x - r + 2, y - r + 5, r * 2 - 4, r * 2 - 4, r, 7, BLACK, .55);
  grad(x - r + 5, y - r + 5, r * 2 - 10, r * 2 - 10, r, 0x4a4656, 0x23212c);
  disc(x, y - 1, r - 9, 0x34313e);
  arc(x, y, r, 3.4, PI * .75, PI * 2.25, WHITE, .12);
  arc(x, y, r, 3.4, fmin(a, z), fmax(a, z) + .01, c, h ? 1 : .92);
  ln(x + cos(a) * (r - 17), y + sin(a) * (r - 17), x + cos(a) * (r - 9), y + sin(a) * (r - 9), 3.2, PAPER);
  txt(label, x, y + r + 9, 12.5, 11, h ? c : MUTE, 0);
  return v;
}
struct Scroll {
  num y = 0, v = 0;
  bool on = false;
};
void scroll(Scroll &s, num x, num y, num w, num h, num total) {  // call before drawing the list
  const num top = fmax(0, total - h);
  if (uiOn && P.hit && within(P.x, P.y, x, y, w, h)) {
    s.on = true;
    s.v = 0;
  }
  if (!P.down) s.on = false;
  if (s.on && P.drag) {
    s.y -= P.dy * (s.y < 0 || s.y > top ? .4 : 1);
    s.v = -P.vy;
  } else if (!s.on) {
    s.y += s.v * dtNow;
    s.v *= exp(-3.2 * dtNow);
    if (s.y < 0) s.y = damp(s.y, 0, 14, dtNow);
    if (s.y > top) s.y = damp(s.y, top, 14, dtNow);
  }
  if (uiOn && wheelY != 0 && within(P.x, P.y, x, y, w, h)) {
    s.y = clamp(s.y + wheelY, 0, top);
    wheelY = 0;
  }
}
void scrollBar(const Scroll &s, num x, num y, num h, num total) {
  if (total > h + 1) rr(x, y + h * clamp(s.y / total, 0, 1), 4, h * h / total, 2, WHITE, .22);
}
// A keyboard for the finger. Letters go where typed ones go.
int kbMode = 0;
Str padTyped;  // from the glass; read with the next frame, like any other key
Vec<int> padPressed;
void keyboard(num y) {
  // Four rows end at y + 220, clear of the Home gesture below.
  const num keyH = 48, pitch = 54;
  const Str rows[] = {"qwertyuiop", "asdfghjkl", "zxcvbnm", "1234567890", "@#$%&*()-", "!?'\":;/"};
  rr(0, y, 720, 840 - y, 0, 0x17151f, .97);
  ln(0, y, 720, y, 1, WHITE, .10);
  for (int r = 0; r < 3; r++) {
    const Str q = rows[r + (kbMode == 2 ? 3 : 0)];
    const int n = len(q);
    const num kw = 66, x0 = 360 - n * kw * .5 - .0;
    for (int i = 0; i < n; i++) {
      Str c = sub(q, i, 1);
      if (kbMode == 1) c = chr(ord(c, 0) - 32);
      const num x = x0 + i * kw + 3, ky = y + 10 + r * pitch;
      const bool d = held(x, ky, kw - 6, keyH);
      rr(x, ky + 2, kw - 6, keyH, 9, BLACK, .5);
      rr(x, ky, kw - 6, keyH, 9, d ? PINE : 0x3a3745);
      txt(c, x + kw * .5 - 3, ky + keyH * .5, 23, 9.5, d ? INK : PAPER, 0);
      if (tap(x, ky, kw - 6, keyH)) {
        padTyped += c;
        blip(BL_KEY);
        if (kbMode == 1) kbMode = 0;
      }
    }
  }
  const num b = y + 10 + 2 * pitch;
  if (button(12, b, 100, keyH, kbMode == 1 ? "SHIFT" : "Shift", kbMode == 1 ? PINE : 0x2a2833, kbMode == 1 ? INK : PAPER, 15, 9)) kbMode = kbMode == 1 ? 0 : 1;
  if (button(608, b, 100, keyH, "\222", 0x2a2833, PAPER, 24, 9)) padPressed.push_back(KEY_BKSP);
  const num l = y + 10 + 3 * pitch;
  if (button(12, l, 100, keyH, kbMode == 2 ? "abc" : "123", 0x2a2833, PAPER, 16, 9)) kbMode = kbMode == 2 ? 0 : 2;
  if (button(118, l, 60, keyH, ",", 0x3a3745, PAPER, 22, 9)) padTyped += ",";
  if (button(184, l, 352, keyH, "space", 0x3a3745, PAPER, 16, 9)) padTyped += " ";
  if (button(542, l, 60, keyH, ".", 0x3a3745, PAPER, 22, 9)) padTyped += ".";
  if (button(608, l, 100, keyH, "return", PINE, INK, 16, 9)) padPressed.push_back(KEY_ENTER);
}

// ---- time ------------------------------------------------------------------
const Str DAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
const Str MONTHS[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
Str two(int n) { return (n < 10 ? "0" : "") + str(n); }
Str timeText() { return S.clk.h24 ? two(S.clk.hour) + ":" + two(S.clk.min) : str((S.clk.hour + 11) % 12 + 1) + ":" + two(S.clk.min); }
Str dateText() { return len(S.clk.date) ? ascii(S.clk.date) : DAYS[S.clk.wday % 7] + ", " + MONTHS[(S.clk.mon + 11) % 12] + " " + str(S.clk.day); }

// ---- the emblem: a pineapple with a bite taken out -------------------------
void leaf(num x, num y, num a, num L, num w, int c, num k) {
  const num ux = sin(a), uy = -cos(a), bend = a * .35, tx = x + sin(a + bend) * L, ty = y - cos(a + bend) * L, mx = x + ux * L * .45, my = y + uy * L * .45;
  Vec<num> p = {x - uy * w * .30, y + ux * w * .30, mx - uy * w * .5, my + ux * w * .5, tx, ty, mx + uy * w * .5, my - ux * w * .5, x + uy * w * .30, y - ux * w * .30};
  poly(p, lit(c, k), 1, w * .06);
}
void pineapple(num x, num y, num s, int c0 = 0xffd23f, int c1 = 0xe8781c, int green = 0x46b562, num a = 1) {  // s: height with the crown
  const num was = gA, cy = y + s * .165, rx = s * .245, ry = s * .335;
  gA *= a;
  const num T[] = {-1.05, 1.05, -.68, .68, -.33, .33, 0}, G[] = {.20, .20, .28, .28, .34, .34, .39}, K[] = {.70, .74, .82, .88, .98, 1.04, 1.16};
  for (int i = 0; i < 7; i++) leaf(x, cy - ry * .84, T[i], s * G[i], s * .13, green, K[i]);
  const num d = s * .083;  // half a scale
  for (int j = -5; j <= 5; j++)
    for (int i = -4; i <= 4; i++) {
      if ((i + j) & 1) continue;
      const num mx = i * d, my = j * d * 1.08;
      if (mx * mx / (rx * rx * 1.25) + my * my / (ry * ry * 1.2) > 1) continue;
      if (hypot(mx - rx * 1.02, my + ry * .30) < s * .105 || hypot(mx - rx * 1.10, my - ry * .10) < s * .115) continue;
      Vec<num> p;
      for (int k = 0; k < 16; k++) {
        const num t = k / 4.0, q = t - int(t);
        const int e = int(t);
        num px = mx + (e == 0 ? q : e == 1 ? 1 - q : e == 2 ? -q : q - 1) * d * .93, py = my + (e == 0 ? q - 1 : e == 1 ? q : e == 2 ? 1 - q : -q) * d * 1.0;
        const num r = sqrt(px * px / (rx * rx) + py * py / (ry * ry));
        if (r > 1) {
          px /= r;
          py /= r;
        }
        for (int b = 0; b < 2; b++) {  // two teeth
          const num bx = b ? rx * 1.10 : rx * 1.02, by = b ? ry * .10 : -ry * .30, br = b ? s * .115 : s * .105, h = hypot(px - bx, py - by);
          if (h < br && h > 1e-6) {
            px = bx + (px - bx) * br / h;
            py = by + (py - by) * br / h;
          }
        }
        p.push_back(x + px);
        p.push_back(cy + py);
      }
      const num v = my / ry * .5 + .5, side = 1.06 - .30 * sat(mx / rx * .6 + .4);
      poly(p, lit(mix(c0, c1, v), side), 1, 0);
      if (s > 60) disc(x + mx, cy + my, d * .15, mix(c1, 0x7a3208, .5), .55);
    }
  gA = was;
}

// ---- the boot sequence: a Moebius strip in braille, 256 colours, shaded ----
const int DW = 240, DH = 280, BC = 120, BR = 70;  // dots, then cells of 2 x 4 dots
const int NU = 880, NV = 84;                      // points along the band and across it, at most
const num HALFW = .38;
// First points of the band are placed, as many as there are dots to fill, which is linear across the band and cheap. Then only what
// is in front is lit. What never moves is worked out once.
// The dots of a cell lie next to each other in memory: the band runs down through many rows, and this is twice as fast.
static inline int dotAt(int x, int y) { return ((y >> 2) * BC + (x >> 1)) * 8 + (y & 3) * 2 + (x & 1); }
Vec<float> dotZ, dotL, dotH, dotS;          // of each dot: how near, how light, hue, saturation
Vec<int> dotI;                              // the point of the band in it, or -1
Vec<num> floorS;                            // where the band's shadow falls
Vec<num> colF, colD, colC, colM, colN;      // of each slice: how far along, how fast it turns, cosine of its angle, step across, two directions
Vec<int> wordInk, colInk, rowInk;                 // which texel of the letters: along, on either side, and across
Vec<num> floorF, floorH;                    // the floor's dots
Vec<int> floorG, floorQ;
struct Ink {
  int q = 0, i = 0, at = 0;
  num v = 0;
  bool on = false;
};
Vec<Ink> inks;                              // the dots of the two lines of lettering, with their shadows
Vec<num> sweepL, hueC, hueS, darkL, riseL;
int cube(num v) {  // the steps of the terminal's 6 x 6 x 6 colours
  return v < .19 ? 0 : v < .45 ? 95 : v < .61 ? 135 : v < .765 ? 175 : v < .92 ? 215 : 255;
}
int term256(num h, num s, num v) {
  const int c = hsv(h, s, v);
  return (cube((c >> 16) / 255.0) << 16) | (cube(((c >> 8) & 255) / 255.0) << 8) | cube((c & 255) / 255.0);
}
num angleOf(num y, num x) {  // atan2 in turns, to a ten thousandth of a turn
  const num a = fabs(x), b = fabs(y), q = fmin(a, b) / fmax(fmax(a, b), 1e-9), s = q * q;
  num r = (((-.0464964749 * s + .15931422) * s - .327622764) * s * q + q) / TAU;
  if (b > a) r = .25 - r;
  if (x < 0) r = .5 - r;
  return y < 0 ? -r : r;
}
int inkCol(const Str &s, num u) {  // the column of the letters' picture that is u ems along the line, or -1
  const int n = len(s);
  num x = u;
  for (int i = 0; i < n; i++) {
    const GlyphAt &g = glyphs[glyphOf(ord(s, i))];
    if (x < g.adv) {
      const int px = int(GX + x * EM);
      return px < 0 || px >= CELL ? -1 : g.y * AW + g.x + px;
    }
    x -= g.adv;
  }
  return -1;
}
int inkRow(num v) {  // and the row: v 0..1 from the top of the capitals to the baseline
  const int py = int(GY - (.70 - v * .70) * EM);
  return py < 0 || py >= CELLH ? -1 : py * AW;
}
bool inkAt(const Str &s, num u, num v, num w) {  // is there a letter here?
  const int a = inkCol(s, u), b = inkRow(v);
  return a >= 0 && b >= 0 && ATLAS.px[a + b] / 255.0 * SPREAD < w;
}
const Str BANDTEXT = "OMINOUS INDUSTRIES \204 ";
num bandW = 1;
void moebius(num t, num scale, num cx, num cy, num bright) {  // into the dots
  // The half turn is not spread evenly: most of the band stands up and the twist is one clear fold that travels across the front.
  const num yaw = t * 1.15, pit = .46 + .12 * sin(t * .9), fold = PI * .5 - yaw + 1.35 - t * .80, h0 = 1.22 + .16 * sin(t * 1.3), ca = cos(yaw), sa = sin(yaw), cb = cos(pit), sb = sin(pit);
  const num W = bandW, la = t * 2.0, lx = -.55 * cos(la * .4), ly = .74, lz = .55 + .2 * sin(la * .4);
  const num ll = sqrt(lx * lx + ly * ly + lz * lz), sx = lx / ly, sz = lz / ly;
  num u = 0;
  int n = 0;
  while (u < TAU && n < NU) {
    const int i = n++;
    const num cu = cos(u), su = sin(u), f0 = (u - fold) / TAU + 40.5, f = f0 - floor(f0), q0 = sat((f - .27) / .46), h = h0 + PI * (.22 * f + .78 * q0 * q0 * (3 - 2 * q0)), ch = cos(h), sh = sin(h);
    colF[i] = f;
    colD[i] = .5 * (.22 + .78 * 6 * q0 * (1 - q0) / .46);
    colC[i] = ch;
    // the middle of the slice and the way across it, both already turned
    const num x0 = cu * ca - su * sa, z1 = cu * sa + su * ca, y0 = z1 * sb, z0 = z1 * cb;
    const num xv = ch * x0, zv1 = ch * z1, yv = sh * cb + zv1 * sb, zv = zv1 * cb - sh * sb;
    // The way along the middle and the way across are at right angles, so the normal is r * (a,b,c) - v * turn * (d,e,f), its length known
    colN[i * 6] = -sh * x0;
    colN[i * 6 + 1] = ch * cb - sh * z1 * sb;
    colN[i * 6 + 2] = -ch * sb - sh * z1 * cb;
    colN[i * 6 + 3] = -z1;
    colN[i * 6 + 4] = x0 * sb;
    colN[i * 6 + 5] = x0 * cb;
    // as many points across as there are dots to fill: fewer where it is far away or seen from its edge
    const num near_ = fmax(z0 + zv * HALFW, z0 - zv * HALFW), wide = sqrt(xv * xv + yv * yv) + fabs(zv) * .5;
    const num big = scale * 3.6 / (3.6 - near_);
    const int m = imax(3, imin(NV, int(wide * 2 * HALFW * big * 1.15) + 1));
    // and the next slice one dot further along, measured at the edge that moves most
    num most = 0;
    for (int e = -1; e <= 1; e += 2) {
      const num v = e * HALFW, a = 1 + v * ch, b = v * colD[i], dx = b * colN[i * 6] + a * colN[i * 6 + 3], dy = b * colN[i * 6 + 1] + a * colN[i * 6 + 4], dz = b * colN[i * 6 + 2] + a * colN[i * 6 + 5];
      most = fmax(most, sqrt(dx * dx + dy * dy) + fabs(dz) * .5);
    }
    u += clamp(.92 / (most * big), TAU / NU, .03);
    const num dv = 2 * HALFW / m;
    colM[i] = dv;
    // off the glass on one side altogether, as most of it is while it flies apart
    const num ka = scale * 3.6 / (3.6 - z0 + HALFW * zv), kb = scale * 3.6 / (3.6 - z0 - HALFW * zv), xa = (x0 - HALFW * xv) * ka, xb = (x0 + HALFW * xv) * kb, ya = (y0 - HALFW * yv) * ka, yb = (y0 + HALFW * yv) * kb;
    const bool gone = fmax(xa, xb) < -cx || fmin(xa, xb) > DW - cx || fmax(ya, yb) < cy - DH || fmin(ya, yb) > cy;
    for (int j = 0; j < m && !gone; j++) {
      const num v = (j + .5) * dv - HALFW, z = z0 + v * zv, k = scale * 3.6 / (3.6 - z);
      const int ix = int(cx + (x0 + v * xv) * k), iy = int(cy - (y0 + v * yv) * k);
      if (ix < 0 || iy < 0 || ix >= DW || iy >= DH) continue;
      const int q = dotAt(ix, iy);
      if (z <= dotZ[q]) continue;
      dotZ[q] = float(z);
      dotI[q] = i * 128 + j;
    }
    for (int j = 0; j < 24; j++) {  // its shadow on the floor, whose squares are much larger
      const num v = ((j + .5) / 12 - 1) * HALFW, s = y0 + v * yv + 1.02;
      const int gx = int((x0 + v * xv - sx * s + 2.4) * 20), gz = int((z0 + v * zv - sz * s + 2.4) * 20);
      if (gx >= 0 && gx < 96 && gz >= 0 && gz < 96) floorS[gz * 96 + gx] = 1;
    }
  }
  // One side: a second lap comes back on what looked like the other face. Colours and words need two laps to close.
  for (int i = 0; i < n; i++)
    for (int b = 0; b < 2; b++) {
      const num w = (colF[i] + b) * 1.5 + t * 1.2 / W;
      colInk[i * 2 + b] = wordInk[int((w - floor(w)) * len(wordInk))];
    }
  const num hn = 1 / sqrt((lx * lx + ly * ly) / ll / ll + (lz / ll + 1) * (lz / ll + 1)), l1 = lx / ll, l2 = ly / ll, l3 = lz / ll, inkMax = .075 / SPREAD * 255;
  for (int q = 0; q < DW * DH; q++) {
    const int who = dotI[q];
    if (who < 0) continue;
    const int i = who >> 7, j = who & 127;
    const num v = (j + .5) * colM[i] - HALFW, ro = 1 + v * colC[i], vh = v * colD[i], nl = 1 / sqrt(ro * ro + vh * vh), ra = ro * nl, va = vh * nl;
    const num mx = ra * colN[i * 6] - va * colN[i * 6 + 3], my = ra * colN[i * 6 + 1] - va * colN[i * 6 + 4], mz = ra * colN[i * 6 + 2] - va * colN[i * 6 + 5];
    const int back = mz < 0 ? 1 : 0;
    const num az2 = fabs(mz), l = (mx * l1 + my * l2 + mz * l3) * (back ? -1 : 1), g = fmax(0, (l + az2) * hn), g2 = g * g, g4 = g2 * g2, g8 = g4 * g4, g16 = g8 * g8, sp = g16 * g16 * g2, rim = 1 - az2;
    const int a = colInk[i * 2 + back], b = rowInk[int((v + HALFW) * (.5 / HALFW * NV)) * 2 + back];
    const bool letter = a >= 0 && b >= 0 && ATLAS.px[a + b] < inkMax;
    num lum = .10 + .70 * fmax(0, l) + rim * rim * rim * .30 + (fabs(v) > .92 * HALFW ? .42 : 0);
    lum *= letter ? .22 : 1;
    dotL[q] = (lum + sp * .9) * bright;
    dotH[q] = (colF[i] + back) * .5 + t * .12;
    dotS[q] = letter ? .3 : clamp(1 - sp * 1.2, .05, 1);
  }
}
void asciiLine(const Str &s, num x, num y, num size, num weight, int at) {  // lettering made of dots; x y in dots, size too
  const num w = tw(s, size);
  const int x0 = int(x - w * .5);
  for (int j = -3; j < size * .75 + 3; j++)
    for (int i = -2; i < w + 3; i++) {
      const int px = x0 + i, py = int(y) + j;
      if (px < 0 || px >= DW || py < 0 || py >= DH) continue;
      Ink k;
      k.q = dotAt(px, py);
      k.i = i;
      k.at = at + i + 2;
      k.v = j / (size * .70);
      k.on = k.v >= 0 && k.v <= 1.02 && i >= 0 && inkAt(s, (i + .5) / size, k.v, weight);
      if (k.on || inkAt(s, (i - 1.5) / size, (j - 1.7) / (size * .70), weight)) inks.push_back(k);
    }
}
void asciiLight(num w, int at, num hue, num t, num shown) {  // what of a line changes: a light runs along it
  const num run = fmod(t * .55, 1.5) - .25;
  for (int i = -2; i < w + 3; i++) {
    const num e = (i / w - run) * 9;
    sweepL[at + i + 2] = i > w * shown ? -1 : exp(-e * e);
    sweepL[at + i + 2 + 512] = hue + i / w * .55;
  }
}
const num BAYER[] = {.0625, .5625, .8125, .3125, .1875, .6875, .9375, .4375};
const Str BOOTLOG[] = {"hinge ............ moving", "glass ............ both halves", "one side ......... confirmed", "pineapple ........ bitten", "mail ............. sorted", "tempo ............ locked", "city ............. still there"};
void bootMake() {  // once
  dotZ = floats(DW * DH);
  dotL = floats(DW * DH);
  dotH = floats(DW * DH);
  dotS = floats(DW * DH);
  dotI.resize(DW * DH);
  floorS.resize(96 * 96);
  colF.resize(NU);
  colD.resize(NU);
  colC.resize(NU);
  colM.resize(NU);
  colN.resize(NU * 6);
  bandW = tw(BANDTEXT, 1);
  for (int i = 0; i < int(bandW * EM); i++) wordInk.push_back(inkCol(BANDTEXT, (i + .5) / EM));
  colInk.resize(NU * 2);
  sweepL.resize(1024);
  for (int j = 0; j < NV; j++) {
    const num v = ((j + .5) / NV * 2 - 1) * HALFW;
    for (int b = 0; b < 2; b++) rowInk.push_back(fabs(v) < .60 * HALFW ? inkRow(v * (b ? 1 : -1) / .23 * .5 + .5) : -1);
  }
  for (int py = 146; py < 206; py++)
    for (int px = 0; px < DW; px++) {
      const num z = 3.6 - 1.02 * 66 * 3.6 / (py - 98), x = (px - 120) * (3.6 - z) / (66 * 3.6);  // where this dot meets the floor
      const int gx = int((x + 2.4) * 20), gz = int((z + 2.4) * 20);
      const num lx = fabs(fmod(fabs(x) + .25, .5) - .25), lz = fabs(fmod(fabs(z) + .25, .5) - .25);
      floorF.push_back(exp(-(x * x + z * z) * .30) * (fmin(lx, lz * .8) < .026 ? .40 : .17));
      floorG.push_back(gx > 0 && gx < 95 && gz > 0 && gz < 95 ? gz * 96 + gx : -1);
      floorH.push_back(.74 + x * .10);
      floorQ.push_back(dotAt(px, py));
    }
  asciiLine("LOADING", 120, 209, 15, .062, 0);
  asciiLine("Ominous Industries", 120, 225, 24, .055, 256);
  for (int i = 0; i < 1024; i++) {
    hueC.push_back(cos((i + .5) / 1024 * TAU));
    hueS.push_back(sin((i + .5) / 1024 * TAU));
  }
  for (int i = 0; i < 720; i++) riseL.push_back(fmin(1, .36 + pow((i + .5) / 1024, .8) * .85));
  for (int i = 0; i < 8; i++) darkL.push_back(pow(BAYER[i] / 1.12, 1 / .75));
}
void bootDraw() {
  const num t = S.bootT, out = ease(S.unlock), a = gA;
  for (int i = 0; i < DW * DH; i++) {
    dotZ[i] = -9;
    dotL[i] = 0;
    dotI[i] = -1;
  }
  for (int i = 0; i < 96 * 96; i++) floorS[i] = 0;
  const num in_ = easeOut(t / .55), done = sat((t - .05) / 2.1);
  gA = a * (1 - out);
  rr(0, 0, 720, 840, 0, 0x05050a);
  glow(360, 330, 460, 0x3a1d6e, .34 * in_);
  glow(360, 330, 250, 0x0f6b6b, .30 * in_);
  moebius(t * 1.25, 70 * (.35 + .65 * in_) * (1 + out * 2.2), 120, 98, in_);
  for (int i = 0; i < 60 * DW; i++) {  // floor
    const int q = floorQ[i], g = floorG[i];
    if (dotI[q] >= 0) continue;
    const num sh = g >= 0 ? (floorS[g] + floorS[g + 1] + floorS[g + 96] + floorS[g - 96] + floorS[g - 1]) / 5 : 0;
    dotL[q] = floorF[i] * in_ * (1 - sh * .93);
    dotH[q] = floorH[i];
    dotS[q] = .75;
  }
  asciiLight(tw("LOADING", 15), 0, .10 + t * .1, t, ease(t / .35));
  asciiLight(tw("Ominous Industries", 24), 256, .48 + t * .1, t, ease((t - .1) / .5));
  for (const Ink &k : inks) {
    const num sweep = sweepL[k.at];
    if (sweep < 0 || (!k.on && dotZ[k.q] >= 9)) continue;
    dotL[k.q] = k.on ? .72 + .20 * (1 - k.v) + sweep : .15;
    dotH[k.q] = sweepL[k.at + 512];
    dotS[k.q] = k.on ? .80 - sweep * .7 : 1;
    dotZ[k.q] = k.on ? 9 : 8;
  }
  // the bar
  for (int j = 0; j < 5; j++)
    for (int i = 0; i < 188; i++) {
      const int q = dotAt(26 + i, 249 + j);
      const bool rim = j == 0 || j == 4 || i == 0 || i == 187, on = i < 188 * done;
      dotL[q] = rim ? .34 : on ? .60 + .4 * exp(-(188 * done - i) * .10) : (i + j) % 4 == 0 ? .13 : 0;
      dotH[q] = i / 188.0 * .8 + t * .15;
      dotS[q] = rim ? .25 : .85;
    }
  // dots to cells
  const num e = out * out * 260, w = 6 * tS, h = 12 * tS;
  for (int r = 0; r < BR; r++)
    for (int c = 0; c < BC; c++) {
      int bits = 0, n = 0;
      num L = 0, hs = 0, hc = 0, sa = 0, top = 0;
      for (int d = 0; d < 8; d++) {
        const int q = (r * BC + c) * 8 + d;
        const num l = dotL[q];
        if (l <= .004) continue;
        const int k = int(dotH[q] * 1024) & 1023;
        n++;
        L += l;
        hs += hueS[k];
        hc += hueC[k];
        sa += dotS[q];
        top = fmax(top, l);
        bits |= int(l > darkL[(d + (c & 1) * 3 + r * 5) & 7]) << d;
      }
      if (!bits) continue;
      const num m = fmax(L / n, top * .7);
      tint(term256(angleOf(hs, hc), sa / n, m > .7014 ? 1 : riseL[int(m * 1024)]), 1);
      kind(11, bits, .40, 3);
      const num x = c * 6, y = r * 12, X0 = (x + (x - 360) / 360 * e) * tS + tX, Y0 = (y + (y - 300) / 420 * e) * tS + tY;
      vcell(X0, Y0, X0 + w, Y0 + h);
    }
  txt("Ominous Industries OS\200", 360, 792, 23, 10, PAPER, 0, .94 * in_);
  txt(str(int(done * 100)) + "%", 642, 742, 0.1, 9, PAPER, 1, 0);
  const int k = imin(6, int(done * 7));
  txt(BOOTLOG[k], 360, 819, 13.5, 9.5, MUTE, 0, .8 * in_);
  gA = a;
}

// ---- icons, 92 across ------------------------------------------------------
void plate(num x, num y, num s, int c0, int c1) {
  shade(x + s * .04, y + s * .09, s * .92, s * .94, s * .25, s * .10, BLACK, .42);
  grad(x, y, s, s, s * .245, c0, c1);
}
void iconArt(int app, num x, num y, num s) {
  const num u = s / 92, was = tS, wx = tX, wy = tY;
  if (app == A_MINI) plate(x, y, s, 0x2b2147, 0x120d20);
  else if (app == A_SNAKE) plate(x, y, s, 0x2f8f4e, 0x0d4630);
  else if (app == A_CAM) plate(x, y, s, 0x4a4754, 0x1c1a22);
  else if (app == A_MAPS) plate(x, y, s, 0xffffff, 0xf2f1ec);
  else if (app == A_MAIL) plate(x, y, s, 0x5b8dff, 0x2450cf);
  else if (app == A_CALC) plate(x, y, s, 0x33303c, 0x131218);
  else if (app == A_SUB) plate(x, y, s, 0xe9e2cf, 0xcfc5ab);
  else if (app == A_WALLS) plate(x, y, s, 0x1b2a55, 0x0b1026);
  else if (app == A_STRIP) plate(x, y, s, 0x18161f, 0x060509);
//#native
  else if(app==A_GARAGE)plate(x,y,s,0x126476,0x081630);
  else if (app == A_HEAD) plate(x, y, s, 0x52690f, 0x131a05);
//#end
  else plate(x, y, s, 0xffd35a, 0xf09a1a);
  // the rest in units of a 92 square
  tX += x * tS;
  tY += y * tS;
  tS *= u;
  if (app == A_MINI) {  // a corner of the city from above, with a cab
    glow(46, 30, 44, 0xff5f8f, .5);
    const Vec<num> road = {46, 84, 84, 63, 46, 42, 8, 63};
    poly(road, 0x37333f, 1, 2);
    ln(27, 52.5, 65, 73.5, 1.6, PINE, .9);
    const num bx[] = {46, 66, 27, 46}, by[] = {32, 43, 43, 54}, hh[] = {25, 17, 30, 9}, bw = 14;
    const int bc[] = {0x7a5cff, 0xff7a4a, 0x35c9c2, 0xe8467c};
    for (int i = 0; i < 3; i++) {
      const num Xx = bx[i], Y = by[i] + 4, h = hh[i];
      quad(Xx - bw, Y - h, Xx, Y + 7.7 - h, Xx, Y + 7.7, Xx - bw, Y, lit(bc[i], .92));
      quad(Xx, Y + 7.7 - h, Xx + bw, Y - h, Xx + bw, Y, Xx, Y + 7.7, lit(bc[i], .58));
      quad(Xx - bw, Y - h, Xx, Y - 7.7 - h, Xx + bw, Y - h, Xx, Y + 7.7 - h, lit(bc[i], 1.25));
      for (int k = 0; k < idiv(int(h), 7); k++)
        for (int j = 0; j < 2; j++) quad(Xx - bw + 2.5 + j * 6, Y - h + 5 + k * 7 + j * 3.3, Xx - bw + 6 + j * 6, Y - h + 7 + k * 7 + j * 3.3, Xx - bw + 6 + j * 6, Y - h + 10 + k * 7 + j * 3.3, Xx - bw + 2.5 + j * 6, Y - h + 8 + k * 7 + j * 3.3, 0xffe6a0, .9);
    }
    ln(52, 68, 62, 62.5, 11, 0x15121a, .6);
    ln(50, 65, 61, 59, 11, PINE);
    ln(53, 61.5, 58, 58.8, 7, 0x2a2430);
    disc(65.5, 58.5, 1.7, WHITE);
  } else if (app == A_SNAKE) {  // round a cube
    const Vec<num> top = {46, 26, 74, 41, 46, 56, 18, 41}, le = {18, 41, 46, 56, 46, 84, 18, 69}, ri = {74, 41, 74, 69, 46, 84, 46, 56};
    poly(top, 0x9be36a, 1, 2);
    poly(le, 0xe2b45c, 1, 2);
    poly(ri, 0xb0543c, 1, 2);
    const num px[] = {30, 38, 48, 58, 58, 58}, py[] = {41, 46, 41, 46.5, 58, 68};
    for (int k = 0; k < 2; k++)
      for (int i = 0; i < 5; i++) ln(px[i], py[i] + (k ? -5 : -3.5), px[i + 1], py[i + 1] + (k ? -5 : -3.5), k ? 9 : 11.5, k ? (i & 1 ? 0xffc93c : 0xff7a2f) : 0x5a2410);
    disc(29, 34, 8.4, 0x5a2410);
    disc(29, 34, 7.2, 0xff7a2f);
    disc(26, 31.5, 2.5, WHITE);
    disc(32, 31.5, 2.5, WHITE);
    disc(26, 32, 1.3, INK);
    disc(32, 32, 1.3, INK);
    pineapple(66, 24, 25);
  } else if (app == A_CAM) {
    rr(12, 25, 68, 46, 11, 0xe9e6de);
    rr(12, 38, 68, 20, 0, 0xe8412c);
    rr(20, 19, 22, 10, 4, 0xe9e6de);
    disc(48, 48, 21, 0x24222b);
    disc(48, 48, 16.5, 0x0f1020);
    grad(35, 35, 26, 26, 13, 0x4b3fa8, 0x0b2f4a);
    disc(48, 48, 7, 0x0a0a16);
    disc(42.5, 42, 3.6, WHITE, .8);
    disc(53, 54, 1.8, 0x7fe0ff, .8);
    disc(71, 32, 2.6, PINE);
  } else if (app == A_MAPS) {  // white, with a crossing, the way through it and a marker
    rr(9, 9, 29, 25, 5, 0xe3e6df);
    rr(9, 58, 29, 25, 5, 0xe3e6df);
    rr(58, 9, 25, 25, 5, 0xcfe8c4);
    rr(58, 58, 25, 25, 5, 0xe3e6df);
    ln(48, 1.5, 48, 90.5, 12, 0xc9ccd4);
    ln(1.5, 46, 90.5, 46, 12, 0xc9ccd4);
    ln(48, 5, 48, 87, 9.4, 0xffffff);
    ln(5, 46, 87, 46, 9.4, 0xffffff);
    for (int i = 0; i < 4; i++) {
      ln(47.99, 8 + i * 8, 48, 11 + i * 8, 1.2, 0xc9ccd4);
      ln(57 + i * 8, 46, 60 + i * 8, 46, 1.2, 0xc9ccd4);
    }
    ln(10, 78, 82, 14, 5, 0xf7d774, .0);
    ln(48, 84, 48, 46, 6.4, 0x1f6fff);
    ln(48, 46, 68, 46, 6.4, 0x1f6fff);
    disc(48, 78, 8, WHITE);
    disc(48, 78, 5.6, 0x1f6fff);
    shade(63, 41, 14, 7, 3.5, 4, BLACK, .4);
    const Vec<num> tip = {60.5, 29, 81.5, 29, 71, 46.5};
    poly(tip, 0xe8412c, 1, 1);
    disc(71, 24.5, 12.5, 0xe8412c);
    disc(71, 24.5, 5, WHITE);
  } else if (app == A_MAIL) {
    shade(14, 27, 64, 44, 7, 7, 0x0a1f60, .6);
    grad(13, 23, 66, 46, 7, 0xffffff, 0xe4eafb);
    ln(17, 28, 46, 50, 3, 0x9fb4e8);
    ln(75, 28, 46, 50, 3, 0x9fb4e8);
    ln(17, 65, 36, 47, 2, 0xc5d2f2);
    ln(75, 65, 56, 47, 2, 0xc5d2f2);
    disc(46, 47, 8.5, 0xe8412c);
    pineapple(46, 46, 12, 0xffe9c0, 0xffd9a0, 0xffe9c0);
  } else if (app == A_CALC) {
    rr(14, 13, 64, 18, 5, 0xb9d3a6);
    txt("2087", 73, 22.5, 14, 12, 0x24301f, 1);
    for (int r = 0; r < 3; r++)
      for (int c = 0; c < 4; c++) grad(14 + c * 16.6, 37 + r * 14.6, 14.2, 12, 3.5, c == 3 ? 0xffb63a : 0x5d5968, c == 3 ? 0xf08a18 : 0x454250);
    txt("+", 71, 43.5, 11, 14, INK, 0);
    txt("\206", 71, 58, 11, 14, INK, 0);
    txt("=", 71, 72.6, 11, 14, INK, 0);
  } else if (app == A_SUB) {
    const int c[] = {0xe8412c, 0xf08a18, 0xf7d43a, 0xf6f1e6};
    rr(11, 12, 70, 27, 6, 0x211f27);
    for (int i = 0; i < 17; i++) {
      const num h = 3 + 16 * fabs(sin(i * 1.27) * sin(i * .19 + .1));
      ln(15.5 + i * 3.8, 25.5 - h * .5, 15.5 + i * 3.8, 25.5 + h * .5, 2, i < 9 ? 0xff7a2f : 0x6d6878);
    }
    for (int i = 0; i < 4; i++) {
      disc(20 + i * 17.4, 51, 6.4, 0x2b2932);
      ln(20 + i * 17.4, 51, 20 + i * 17.4 + cos(i * 1.4 + 3.4) * 4.6, 51 + sin(i * 1.4 + 3.4) * 4.6, 1.8, PAPER);
      grad(12.5 + i * 17.2, 63, 15.2, 17, 3, lit(c[i], 1.1), lit(c[i], .86));
      if (i == 0 || i == 2) disc(20 + i * 17.2, 67, 1.7, i ? 0x8a2010 : 0xffd9d0);
    }
  } else if (app == A_WALLS) {
    disc(60, 32, 11, 0xffc861);
    glow(60, 32, 32, 0xffa04a, .7);
    for (int i = 0; i < 4; i++) {
      Vec<num> q;
      const int col = mix(0xff5f8f, 0x3b2fb8, i / 3.0);
      for (int k = 0; k < 12; k++) {
        const num a = 7 + k * 6.5, b = a + 6.6, ya = 46 + i * 9 + sin(k * .55 + i * 1.7) * 6, yb = 46 + i * 9 + sin((k + 1) * .55 + i * 1.7) * 6, lo = i == 3 ? 83 : 62 + i * 9;
        quad(a, ya, b, yb, b, lo, a, lo, lit(col, 1 - .0 * k));
      }
      if (i == 3) rr(7, 76, 78, 9, 4, col);
    }
  } else if (app == A_STRIP) {
    for (int pass = 0; pass < 2; pass++)
      for (int i = 0; i < 48; i++) {
        const num a = TAU * i / 48, b = TAU * (i + 1) / 48, za = sin(a), h = 13;
        if ((za > 0) != (pass == 1)) continue;
        const num x0 = 46 + cos(a) * 29, y0 = 46 + za * 13, x1 = 46 + cos(b) * 29, y1 = 46 + sin(b) * 13, wa = a * .5 + .5, wb = b * .5 + .5;
        quad(x0 - sin(wa) * h * .35, y0 - cos(wa) * h, x1 - sin(wb) * h * .35, y1 - cos(wb) * h, x1 + sin(wb) * h * .35, y1 + cos(wb) * h, x0 + sin(wa) * h * .35, y0 + cos(wa) * h, hsv(i / 48.0 + .05, .72, .55 + .45 * fabs(cos(wa))));
      }
//#native
  } else if(app==A_GARAGE){
    rr(17,41,58,22,6,0x60ffe4);rr(24,28,44,21,6,0x60ffe4);rr(28,32,36,9,3,0x081630);
    rr(22,49,11,6,2,WHITE);rr(59,49,11,6,2,WHITE);
    for(int u:{23,58})rr(u,60,11,7,2,0x60ffe4);
  } else if (app == A_HEAD) {
    huntMark(S.t);
//#end
  } else {
    pineapple(46, 45, 72, 0xfff3d0, 0xffe2a0, 0x1c5a34);
  }
  tS = was;
  tX = wx;
  tY = wy;
  edge(x, y, s, s, s * .245, 1.2 * u, WHITE, app == A_MAPS ? .7 : .16);
}

// ---- wallpapers ------------------------------------------------------------
const Str WALL_NAME[] = {"One-Sided Silk", "Rush Hour", "Relief", "Wet Glass", "Pineapple Hide", "Skyline"};
const Str WALL_WHAT[] = {"Ribbons that fold and never end", "Head lights in, tail lights out", "A map of moving ground", "The city through rain", "Up close, very close", "Follows your clock, sun and moon"};
const Str PAL_NAME[] = {"Plasma", "Rose", "Lagoon", "Signal", "Violet", "Bone"};
const int PAL_A[] = {0x10edff, 0xff7d9c, 0x4fe3c9, 0xff5a36, 0xb79bff, 0xf3e7cf}, PAL_B[] = {0xf61688, 0x3a3fd0, 0x1546a0, 0x0c6b45, 0x2b1fa0, 0x7d6a58};
num hourNow() { return S.clk.hour + S.clk.min / 60.0; }
void wallpaper(num x, num y, num w, num h, num a = 1) { wall(S.wall, S.wallT, S.wall == 5 ? hourNow() : S.react ? S.energy : 0, PAL_A[S.pal], PAL_B[S.pal], x, y, w, h, a); }
void glassPanel(num x, num y, num w, num h, num r, num dark = .50) {
  shade(x, y + 6, w, h, r, 22, BLACK, .30);
  grad(x, y, w, h, r, 0x1a2146, 0x070b20, dark + .16);
  edge(x, y, w, h, r, 1, WHITE, .13);
}

// ---- the home screen -------------------------------------------------------
const int ICON_ROW = A_N > 10 ? 6 : 5;  // eleven do not fit five to a row
num iconX(int i) { return ICON_ROW > 5 ? 30 + (i % 6) * 113.6 : 42 + (i % 5) * 136; }
num iconY(int i) { return i < ICON_ROW ? 452 : 610; }
void loopArt(const Item &it, num x, num y, num w, num h, num a = 1) {  // sixteen bars round a middle line
  const num p = w / 16;
  for (int i = 0; i < 16; i++) {
    const num v = fmax(.06, it.loop[i]) * h;
    rr(x + i * p + p * .16, y + h * .5 - v * .5, p * .68, v, p * .34, it.tint, a * (.55 + .45 * it.loop[i]));
  }
}
void ribbon3(num cx, num cy, num s, num t, const Item &it, bool any, num a = 1) {  // The Strip as a small solid
  camFlat = false;
  camF = s * 3.2;
  camCX = cx;
  camCY = cy;
  look(v3(0, 1.55, 3.0), v3(0, 0, 0), v3(0, 1, 0));
  depthMode(true, true);
  kind(0, 0, 0, 0);
  const int N = 64;
  for (int i = 0; i < N; i++)
    for (int j = 0; j < 4; j++) {
      num px[4], py[4], pz[4];
      for (int k = 0; k < 4; k++) {
        const num u = TAU * (i + (k == 1 || k == 2 ? 1 : 0)) / N, q = (j + (k > 1 ? 1 : 0)) / 4.0 * 2 - 1, wv = any ? .20 + .28 * it.loop[(i >> 2) & 15] : .34, v = q * wv, h = u * .5 + t * .6, r = 1 + v * cos(h), A = u + t * .5;
        px[k] = r * cos(A);
        py[k] = v * sin(h);
        pz[k] = r * sin(A);
      }
      const V3 n = unit(cross(v3(px[1] - px[0], py[1] - py[0], pz[1] - pz[0]), v3(px[3] - px[0], py[3] - py[0], pz[3] - pz[0])));
      const num l = .35 + .75 * fabs(n.x * -.4 + n.y * .8 + n.z * .45);
      const int c = any ? mix(it.tint, WHITE, .12 * (i & 1)) : hsv(i / num(N) + t * .04, .62, 1);
      tint(lit(c, l), a);
      face(px[0], py[0], pz[0], px[1], py[1], pz[1], px[2], py[2], pz[2], px[3], py[3], pz[3]);
    }
  depthMode(false, false);
}
// Last Call / IFONE. A home widget and two native touch panels.
static Str lcToast;
static num lcUntil=0;
static void lcNotice(Str s){lcToast=s;lcUntil=S.t+2.6;blip(BL_OPEN);}
static void lcWidget(num x,num y){
  const auto &e=LC::ep[std::min(21,LC::progress+1)];
  auto &d=UL::data;
  for(int j=0;j<2;j++){
    num a=y+81*j;int hue=j?0x62f6dd:0xffcf6e;
    grad(x,a,418,75,17,j?0x103036:0x282133,0x0d1122,1);
    rr(x+14,a+16,4,43,2,hue);
    txt(j?"THE UNDERLINE":"LAST CALL",x+31,a+21,16,14,hue);
    txt(j?(d.invited?fmt("%02d / 06",d.chapter):"LOCKED"):fmt("%02d / 21",LC::progress),x+392,a+21,15,12,hue,1);
    txt(j?(d.invited?UL::chapter(d.chapter):"Spin   /   Racing"):LC::broker?"Broker of the Night":e.name,x+31,a+46,17,12,PAPER);
    bool unread=j?d.invited&&d.quietLine!=d.chapter+1:!LC::mission&&!LC::broker&&d.quietJob!=LC::progress+1;
    if(unread)disc(x+389,a+47,5,hue);
    int count=j?6:21;
    for(int k=0;k<count;k++)rr(x+31+k*(363./count),a+63,363./count-3,3,1,k<(j?d.chapter:LC::progress)?hue:0x394252);
    if(tap(x,a,418,75)){LC::page=j?3:1;lcUntil=0;blip(BL_OPEN);}
  }
}
static void ulPhone(){
  auto &d=UL::data;
  int c=d.chapter;
  bool seen=d.joined&&d.seen>c;
  const int ice=0x65f4dc,dim=0x9caec2,night=0x091725;
  txt("SPIN   /   UNDERLINE SMS",41,202,18,14,ice);
  txt(c==6?"CHAMPION":fmt("%02d / 06 WON",c),675,202,17,12,dim,1);
  txt(d.invited?UL::chapter(c):"After hours",40,248,32,14,PAPER);
  txt(!d.invited?"WAITING FOR SPIN":!d.joined?"NEW INVITATION":c==6?"THE LONG RUN   /   16 EVENTS":c?Str("CHALLENGE   /   ")+UL::racerName(c-1):"QUALIFIER   /   LOANER",41,287,17,13,ice);
  para(d.invited?UL::textMessage(c):"Finish your current job and return to the street. Spin will send the meeting point when the line opens.",42,331,18,11,PAPER,622,24);
  auto action=[&](int x,int y,int w,Str label,UL::Link link,bool accent,bool enabled){
    rr(x,y,w,52,10,!enabled?0x1d2636:accent?ice:0x253a4e);
    txt(label,x+w/2,y+26,16,13,!enabled?dim:accent?night:PAPER,0);
    if(tap(x,y,w,52)){
      if(!enabled){lcNotice("Wait for Spin's invitation");return;}
      if(link!=UL::MY_CARS&&(LC::mission||missions.cur>=0||UL::onTrial())){lcNotice("Finish your current job first");return;}
      if((link==UL::PIT_VISIT||link==UL::GRID_OPEN)&&hero.mode!=PM_FOOT){lcNotice("Get out and start on foot");return;}
      UL::link=link;blip(BL_OPEN);
    }
  };
  action(40,417,384,seen?(c==6?"OPEN RACE BOARD":"CHOOSE CAR AND RACE"):"TRAVEL TO PIT   /   START",seen?UL::GRID_OPEN:UL::PIT_VISIT,true,d.invited);
  action(436,417,244,d.joined?"PIN THE PIT":"ACCEPT + PIN",UL::PIT_PIN,false,d.invited);
  txt("THE FIVE",41,508,17,13,ice);
  for(int j=0;j<5;j++){
    bool won=c>j+1,active=c==j+1;
    int x=40+j*129;
    rr(x,532,122,87,9,active?0x1e494b:0x172639);
    rr(x+10,542,102,3,1,won||active?UL::colors[j]:0x33465a);
    txt(UL::racerName(j),x+61,568,17,13,won||active?PAPER:dim,0);
    txt(won?"WON":active?"NEXT":"LOCKED",x+61,598,13,12,won?ice:active?0xffd485:dim,0);
  }
  action(40,645,640,Str("GARAGE    /    ")+fmt("%d REGISTERED",int(d.fleet.size())),UL::MY_CARS,false,true);
  txt(c==6?"Read the stake on the entry card.":"Your own car is safe in all six story races.",41,730,16,11,dim);
}
static void lcPhone(){
  const int gold=0xffd582,quiet=0xa7b1c8,night=0x090f20;
  const int n=LC::progress>=21?21:LC::progress+1;
  const auto &e=LC::ep[n];
  grad(0,0,720,840,0,0x1d1b32,night,1);
  txt("IFONE   /   DISPATCH",40,73,18,13,quiet);
  txt(Gamepad::connected?"BACK   B":"CLOSE   X",675,73,16,13,PAPER,1);
  if(tap(535,40,154,60)){LC::page=0;return;}
  for(int i=1;i<=3;i++){
    int x=38+218*(i-1);bool on=i==LC::page;
    rr(x,110,207,52,10,on?(i==3?0x65f4dc:gold):0x282e44);
    txt(i==1?"LAST CALL":i==2?"NEIGHBORHOOD":"THE UNDERLINE",x+103,136,16,14,on?night:PAPER,0);
    if(tap(x,110,207,52)){LC::page=i;lcUntil=0;}
  }
  if(LC::page==3)ulPhone();
  else if(LC::page==2){
    for(int i=0;i<DEF_N;i++){
      const auto &job=DEF[i]; int y=201+45*i;bool paid=(missions.done>>i)&1,avail=missions.open(i)&&!paid;
      rr(39,y-16,642,38,7,avail?0x29344a:0x171f32);
      txt(fmt("%02d",i+1),54,y+3,15,12,quiet);
      txt(job.name,98,y+3,17,12,paid?quiet:PAPER);
      txt(paid?"PAID":avail?"SET PIN":"LOCKED",664,y+3,14,13,avail?gold:quiet,1);
      if(avail&&tap(39,y-16,642,38)){gDash.pin=job.at;gDash.pinOn=true;lcNotice("Neighborhood route pinned");}
    }
  }else{
    txt(LC::broker?"COMPLETE":fmt("ACT %d    /    %02d OF 21",1+(n-1)/7,n),41,203,17,13,gold);
    txt(LC::broker?"HOUSE ACCOUNT":"$"+commas(e.pay),676,203,19,12,gold,1);
    txt(LC::broker?"BROKER OF THE NIGHT":e.name,40,248,32,14,PAPER);
    txt(Str(e.giver)+"    /    "+e.where,41,287,18,11,quiet);
    Str note=LC::broker?"You own the night. Call in any marker and the crew will answer.":LC::mission?(Gamepad::connected&&LC::objective.size()>2&&LC::objective[0]=='['&&LC::objective[2]==']'?"["+Gamepad::label(LC::objective.substr(1,1))+"]"+LC::objective.substr(3):LC::objective):
       LC::offerText(n);
    para(note,42,330,19,10.5,PAPER,618,25);
    if(!LC::broker){
      if(LC::mission){
        rr(40,404,640,48,9,0x22423d);
        txt("LIVE ROUTE    /    ON THE JOB",360,428,17,14,PAPER,0);
      }else{
        rr(40,404,381,48,9,gold);rr(432,404,248,48,9,0x30374c);
        txt("TRAVEL + START JOB",231,428,17,14,night,0);
        txt("SET ROUTE",556,428,17,14,PAPER,0);
        if(tap(40,404,381,48)){
          if(hero.mode!=PM_FOOT)lcNotice("Get out and start on foot");
          else if(missions.cur>=0||UL::onTrial())lcNotice("Finish your current job first");
          else UL::link=UL::JOB_START;
        }
        if(tap(432,404,248,48)){LC::pinOffer();lcNotice("Route pinned on city map");}
      }
    }
    int cd=LC::secondsLeft();
    txt("CREW MARKERS",40,490,17,13,gold);
    txt(cd?fmt("COOLING   %d s",cd):"TAP TO CALL",675,490,15,12,quiet,1);
    for(int i=0;i<6;i++){
      bool yes=(LC::markers>>i)&1; int x=40+216*(i%3),y=516+64*(i/3);
      rr(x,y,205,54,10,yes?0x2a324a:0x1d2434);
      disc(x+23,y+27,8,yes?GANG_VEH_COL[i][0]:0x535a69);
      txt(GANG_NAME[i],x+43,y+27,16,12,yes?PAPER:quiet);
      if(tap(x,y,205,54))lcNotice(!yes?"Marker not earned":cd?"Wait for the crew to check in":LC::call(i)?"Backup dispatched":"Crew unavailable here");
    }
    txt("NIGHT DESK",40,675,15,13,gold);
    para(LC::broker?"Exchange has new owner. Sun still doesn't come up. Markets up.":n==21?"House announces all-city last call. Crews asked to bring ID.":n>14?"Pulse closed for plumbing. Pulse reopens as a nightclub.":n>7?"Aurum denies marker shortage. All withdrawals proceeding normally.":"Last sunrise memory fetches record price at Velvet. Buyer declines to be named, or alive.",40,708,16,10,quiet,625,22);
  }
  if(lcUntil>S.t){rr(39,747,642,46,12,gold);txt(lcToast,360,770,17,12,night,0);}
}

void homeDraw() {
  if(LC::page){lcPhone();return;}
  const num in_ = easeOut(S.homeT / .7), k = 1 - .0 * in_;
  wallpaper(0, 0, 720, 840, k);
  grad(0, 0, 720, 200, 0, BLACK, BLACK, .10);
  const num was = gA;
  gA *= in_;
  // the time
  lcWidget(40,62-(1-in_)*30);
  huntWidget(474, 62 - (1 - in_) * 30, 206, 156);
//#end
  // three live panels
  const num wy = 238 + (1 - in_) * 30;
  mapsWidget(40, wy, 206, 172);
  subWidget(257, wy, 206, 172);
  // The Strip remains in its regular app row. This panel is the precinct's recruiting tile.
  grad(474,wy,206,172,26,0x153664,0x071122,1);
  edge(474,wy,206,172,26,1,0x7edeff,.56);
  rr(491,wy+16,31,34,11,0x73ddff);
  txt("V",506,wy+34,22,13,0x09233b,0);
  txt("NIGHTWATCH",533,wy+32,15,13,0x91e2ff);
  txt("HCPD",492,wy+78,33,13,PAPER);
  txt("CAREERS",492,wy+109,24,13,PAPER);
  txt(NW::joining?"Intake pinned":"Join the Watch  >",492,wy+145,16,12,0xffcf78);
  if(tap(474,wy,206,172)){blip(BL_OPEN);NW::request=true;}
  for (int i = 0; i < A_N; i++) {
    const num pop = spring((S.homeT - .10 - i * .028) / .55), s = 92 * pop, x = iconX(i) + 46, y = iconY(i) + 46;
    if (s < 2) continue;
    const num tapW = ICON_ROW > 5 ? 112 : 124;
    const bool d = held(x - tapW * .5, y - 52, tapW, 134);
    const num z = d ? s * .93 : s;
    iconArt(i, x - z * .5, y - z * .5, z);
    if (d) rr(x - z * .5, y - z * .5, z, z, z * .245, BLACK, .25);
    const num label = ICON_ROW > 5 ? 14.5 : 15.5;
    txt(APP_NAME[i], x, y + 67, label, 11, BLACK, 0, .7 * pop, 0, 4);
    txt(APP_NAME[i], x, y + 65.5, label, 11, PAPER, 0, pop);
    if (i == A_MAIL && mailUnread() > 0) {
      disc(x + 42, y - 42, 15, STOP);
      txt(str(mailUnread()), x + 42, y - 42, 17, 13, WHITE, 0);
    }
    if (i == A_SUB && synth().playing()) disc(x + 42, y - 42, 7 + 3 * S.energy, LEAF);
//#native
    if(i==A_GARAGE && UL::data.invited&&!UL::data.joined)disc(x+42,y-42,10,STOP);
    if (i == A_HEAD && huntBadge() > 0) {
      disc(x + 42, y - 42, 15, STOP);
      txt(str(huntBadge()), x + 42, y - 42, 17, 13, WHITE, 0);
    }
//#end
    if (tap(x - tapW * .5, y - 52, tapW, 134)) {
      blip(BL_OPEN);
      S.act = i;
    }
  }
  gA = was;
}

// ---- The Strip: give and take ----------------------------------------------
bool giveNow(Item &it) {
  if (S.app == A_MINI) return miniGive(it);
  if (S.app == A_SNAKE) return snakeGive(it);
  if (S.app == A_CAM) return camGive(it);
  if (S.app == A_MAPS) return mapsGive(it);
  if (S.app == A_MAIL) return mailGive(it);
  if (S.app == A_CALC) return calcGive(it);
  if (S.app == A_SUB) return subGive(it);
//#native
  if (S.app == A_HEAD) return huntGive(it);
//#end
  it.kind = IT_WALL;
  it.name = WALL_NAME[S.wall];
  it.tint = PAL_A[S.pal];
  it.a = S.wall * 8 + S.pal;
  for (int i = 0; i < 16; i++) it.loop[i] = .5 + .42 * sin(i * TAU / 16 * (1 + S.wall % 3) + S.pal) * cos(i * .4 + S.wall);
  return true;
}
Str takeNow(const Item &it) {
  if (S.app == A_MINI) return miniTake(it);
  if (S.app == A_SNAKE) return snakeTake(it);
  if (S.app == A_MAPS) return mapsTake(it);
  if (S.app == A_MAIL) return mailTake(it);
  if (S.app == A_CALC) return calcTake(it);
  if (S.app == A_SUB) return subTake(it);
  if (S.app == A_CAM) return "The camera only gives";
//#native
  if (S.app == A_HEAD) return huntTake(it);
//#end
  if (it.kind == IT_WALL) {
    S.wall = int(clamp(idiv(it.a, 8), 0, 5));
    S.pal = int(clamp(it.a % 8, 0, 5));
    return "Wallpaper: " + it.name;
  }
  num best = 0, sum = 0;
  int at = 0;
  for (int i = 0; i < 16; i++) {
    sum += it.loop[i];
    if (it.loop[i] > best) {
      best = it.loop[i];
      at = i;
    }
  }
  S.wall = at % 6;
  S.pal = int(sum * 3) % 6;
  return "Wallpaper from a " + ITEM_NAME[it.kind] + ": " + WALL_NAME[S.wall] + ", " + PAL_NAME[S.pal];
}
void putOnStrip(const Item &it) {
  if (len(strip) >= 8) cut(strip, 0);
  strip.push_back(it);
  blip(BL_STRIP);
}
Str takes(int app) {  // what taking will do here
//#native
  if (app == A_HEAD) return "Tap one: Marcy gets it, and has an opinion";
//#end
  return app == A_MINI ? "Tap one: it becomes an eight-gate race" : app == A_SNAKE ? "Tap one: its shape becomes hedges" : app == A_MAPS ? "Tap one: go to its place" : app == A_MAIL ? "Tap one: attach it to a letter" : app == A_CALC ? "Tap one: use its number" : app == A_SUB ? "Tap one: a beat loads, anything else becomes a bassline" : app == A_CAM ? "The camera gives photos, it takes nothing" : "Tap one: it picks a wallpaper";
}
void drawerDraw() {
  const num d = easeOut(S.drawer), y = -236 * (1 - d);
  if (S.drawer <= 0) return;
  rr(0, 0, 720, 840, 0, BLACK, .45 * d);
  shade(0, y, 720, 240, 0, 30, BLACK, .6);
  grad(0, y, 720, 236, 0, 0x1b1824, 0x0d0c13);
  ln(0, y + 236, 720, y + 236, 2, PINE, .8);
  Item it;
  const bool can = giveNow(it), was = uiOn;
  uiOn = S.drawer > .95 && S.open >= 1;
  txt("THE STRIP", 24, y + 26, 17, 14, PINE, -1, 1, .06);
  txt(takes(S.app), 142, y + 26, 15.5, 10, PAPER, -1, .8);
  if (button(650, y + 8, 56, 36, "Close", 0x34313f, PAPER, 14, 12)) S.drawerOn = false;
  // what this app has to give
  rr(24, y + 54, 158, 162, 18, WHITE, .06);
  edge(24, y + 54, 158, 162, 18, 1.5, PINE, can ? .8 : .2);
  if (can) {
    loopArt(it, 38, y + 68, 130, 56);
    txt(fitTxt(it.name, 15, 134), 103, y + 142, 15, 11, PAPER, 0);
    if (button(38, y + 162, 130, 40, "Put it on", PINE, INK, 16, 12)) {
      putOnStrip(it);
      say("On The Strip: " + it.name);
    }
  } else
    para(S.app == A_CAM ? "Take or open a photo first" : S.app == A_MAPS ? "Pick a place first" : S.app == A_MAIL ? "Open a letter first" : S.app == A_CALC ? "Work something out first" : "Play a round first", 40, y + 96, 15, 10, MUTE, 126, 22);
  if (!len(strip)) para("Nothing here yet. Whatever one app makes, every other app can use. A Moebius strip has only one side.", 210, y + 86, 17, 10, MUTE, 440, 26);
  for (int i = 0; i < len(strip); i++) {
    const int k = len(strip) - 1 - i;
    const num x = 196 + (i % 4) * 128, yy = y + 54 + idiv(i, 4) * 84;
    const Item &q = strip[k];
    const bool hot = held(x, yy, 120, 76);
    rr(x, yy, 120, 76, 14, hot ? q.tint : WHITE, hot ? .35 : .09);
    loopArt(q, x + 10, yy + 9, 100, 32);
    txt(fitTxt(q.name, 13.5, 104), x + 60, yy + 53, 13.5, 11, PAPER, 0);
    txt(ITEM_NAME[q.kind], x + 60, yy + 67, 11, 10, MUTE, 0);
    if (tap(x, yy, 120, 76)) {
      const Item c = cp(q);
      blip(BL_STRIP);
      say(takeNow(c));
      if (S.app != A_CAM) S.drawerOn = false;
      break;
    }
  }
  if (P.up && uiOn && P.y > y + 240) {
    S.drawerOn = false;
    P.up = false;
  }
  uiOn = was;
}

// ---- the bars, top and bottom ----------------------------------------------
void bars() {
  const bool pale = false;
  const int c = pale ? INK : PAPER;
  if (S.app >= 0) txt(timeText(), 28, 22, 17, 13, c);
  else txt("IFONE", 28, 22, 15, 14, c, -1, .9, .12);
  // the strip handle
  const num on = S.app >= 0 ? 1 : 0;
  if (on > 0) {
    const bool h = held(290, 0, 140, 44);
    rr(296, 6, 128, 31, 15.5, BLACK, .82);
    edge(296, 6, 128, 31, 15.5, 1, h ? PINE : WHITE, h ? .9 : .18);
    for (int i = 0; i < 22; i++) {
      const num a = TAU * i / 22 + S.t * .8, w = a * .5;
      ln(318 + cos(a) * 11, 21.5 + sin(a) * 4 - cos(w) * 4, 318 + cos(a) * 11 + sin(w) * 1.5, 21.5 + sin(a) * 4 + cos(w) * 4, 2.2, hsv(i / 22.0 + S.t * .1, .65, 1));
    }
    txt("Strip", 340, 21.5, 14.5, 12, PAPER);
    if (len(strip)) txt(str(len(strip)), 404, 21.5, 14, 13, PINE, 0);
    if (tap(280, 0, 160, 46)) {
      blip(BL_STRIP, .7);
      S.drawerOn = !S.drawerOn;
    }
  }
  for (int i = 0; i < 4; i++) rr(610 + i * 6.5, 27 - i * 3.6, 4.4, 4 + i * 3.6, 1.6, c);
  edge(646, 14, 36, 16, 5, 1.6, c, .75);
  rr(649, 17, 25, 10, 2.6, c);
  rr(684, 19, 2.6, 6, 1.3, c, .75);
  // home
  if (S.app >= 0) {
    const bool h = held(200, 812, 320, 28);
    rr(268, 824, 184, 6, 3, c, h ? 1 : .62);
    if (uiOn && P.up && within(P.sx, P.sy, 200, 806, 320, 34) && (P.y < P.sy - 26 || !P.drag)) {
      P.up = false;
      S.act = -2;
      blip(BL_BACK);
    }
  }
}
void toast() {
  if (S.sayT <= 0) return;
  num low = 754;
//#native
  if (S.app == A_HEAD) low = 684;  // clear of its tabs
//#end
  const num a = fmin(1, fmin(S.sayT * 4, (2.6 - S.sayT) * 7)), w = fmin(640, tw(S.say, 17) + 44), y = low + (1 - a) * 14;
  shade(360 - w * .5, y + 5, w, 42, 21, 16, BLACK, .5 * a);
  rr(360 - w * .5, y, w, 42, 21, 0x24212d, .97 * a);
  edge(360 - w * .5, y, w, 42, 21, 1, WHITE, .16 * a);
  txt(fitTxt(S.say, 17, 600), 360, y + 21, 17, 11, PAPER, 0, a);
}
void appDraw() {
  if (S.app == A_MINI) miniDraw();
  if (S.app == A_SNAKE) snakeDraw();
  if (S.app == A_CAM) camDraw();
  if (S.app == A_MAPS) mapsDraw();
  if (S.app == A_MAIL) mailDraw();
  if (S.app == A_CALC) calcDraw();
  if (S.app == A_SUB) subDraw();
  if (S.app == A_WALLS) wallsDraw();
  if (S.app == A_STRIP) stripDraw();
  if (S.app == A_GUIDE) guideDraw();
//#native
  if (S.app == A_HEAD) huntDraw();
//#end
}
void camPower(bool on) { H->camOpen(on); }
void clearKeys() {
  if (H) H->resetKeys();
  pressed.clear();
  padPressed.clear();
  typed = "";
  padTyped = "";
  for (int i = 0; i < 16; i++) keyOn[i] = false;
}
static bool garageRequested=false;
void openApp(int a) {
  if(a==A_GARAGE){garageRequested=true;return;}
  clearKeys();
  S.app = a;
  S.open = 0;
  S.closing = false;
  S.drawerOn = false;
  P.down = P.hit = P.up = false;
  if (a == A_CAM) camPower(true);
  if (a == A_MINI) miniEnter();
}
void goHome() {
  if (S.app < 0) return;
  // Drawing continues through the close. Input belongs to neither app during that transition.
  clearKeys();
  S.closing = true;
  S.drawerOn = false;
  synth().engine(0, 0);
}
void sysTick(num dt) {
  dt = clamp(dt, 0, .05);
  dtNow = dt;
  S.t += dt;
  S.askClock -= dt;
  if (S.askClock <= 0) {
    H->clock(S.clk);
    S.askClock = .5;
  }
  // pointer: at most one press or release a frame, so that quick ones are not lost
  P.hit = P.up = false;
  P.dx = P.dy = 0;
  while (len(events)) {
    const Ev e = cp(events[0]);
    if (e.phase != 1 && (P.hit || P.up)) break;
    cut(events, 0);
    if (e.phase == 0) {
      P.down = P.hit = true;
      P.drag = false;
      P.sx = P.x = e.x;
      P.sy = P.y = e.y;
      P.t = 0;
      P.vy = 0;
    } else {
      P.dx += e.x - P.x;
      P.dy += e.y - P.y;
      P.x = e.x;
      P.y = e.y;
      if (P.down && hypot(P.x - P.sx, P.y - P.sy) > 11) P.drag = true;
      if (e.phase == 2 && P.down) {
        P.up = true;
        P.down = false;
      }
      if (e.phase == 3) P.down = false;
    }
  }
  if (P.down) {
    P.t += dt;
    if (dt > 0) P.vy = damp(P.vy, P.dy / dt, 18, dt);
  }
  // the hinge drives the boot; a phone that is shut starts over
  if (S.fold <= .001) {
    if (S.ready && S.app == A_CAM) camPower(false);
    if (S.ready) synth().engine(0, 0);
    S.ready = false;
    S.bootT = S.unlock = 0;
    S.homeT = 0;
    clearKeys();
    return;
  }
  if (!S.ready) {
    const num cap = S.fold >= .999 ? 9 : .12 + S.fold * 2.0;
    S.bootT = fmin(S.bootT + dt, fmax(S.bootT, cap));
    if (S.bootT > 2.2 && S.fold >= .999) {
      if (S.unlock <= 0) blip(BL_UNLOCK);
      S.unlock = sat(S.unlock + dt / .25);
      if (S.unlock >= 1) {
        S.ready = true;
        if (S.app == A_CAM) camPower(true);
      }
    }
  }
  S.energy = damp(S.energy, synth().level(), 12, dt);
  S.wallT += dt * S.speed * (1 + (S.react ? S.energy * .6 : 0));
  if (S.sayT > 0) S.sayT -= dt;
  S.drawer = clamp(S.drawer + (S.drawerOn ? dt : -dt) / .26, 0, 1);
  mailTick(dt);
//#native
  if (S.ready) huntPost();
//#end
  if (S.unlock > 0) S.homeT += dt;
  if (S.app >= 0) {
    if (S.closing) {
      S.open -= dt / .24;
      if (S.open <= 0) {
        if (S.app == A_CAM) camPower(false);
        S.app = -1;
        S.closing = false;
        S.open = 0;
      }
    } else
      S.open = fmin(1, S.open + dt / .32);
  }
  if (!S.ready) return;
  if (hasKey(KEY_HOME)){ LC::page=0;goHome(); }
  if (S.app >= 0 && !S.closing && !editingText() && hasKey(KEY_TAB)) S.drawerOn = !S.drawerOn;
  const bool back = hasKey(KEY_BACK);
  if (back) {
    if(LC::page){LC::page=0;return;}
    if (S.drawerOn) S.drawerOn = false;
    else if (S.app >= 0) pressed.push_back(KEY_BACK);  // the app may use it; otherwise it leads home, below
    else wantClose = true;
  }
  if (S.open >= 1 && !S.drawerOn && !S.closing) {
    if (S.app == A_MINI) miniTick(dt);
    if (S.app == A_SNAKE) snakeTick(dt);
    if (S.app == A_CAM) camTick(dt);
  } else if (S.app == A_MINI)
    synth().engine(0, 0);
}
void sysDraw() {
  frameBegin();
  tX = tY = 0;
  tS = gA = 1;
  unclip();
  uiOn = false;
  S.act = -1;
  S.grab = -1;
  if (S.fold > .001) {
    if (S.unlock < 1) {
      if (S.unlock > 0) {
        if (S.app < 0) homeDraw();
        else appDraw();
        bars();
        tX = tY = 0;
        tS = 1;
        unclip();
      }
      bootDraw();
    } else {
      const bool full = S.app >= 0 && S.open >= 1 && !S.closing;
      if (!full) {
        uiOn = S.app < 0;
        homeDraw();
        if (S.app < 0) bars();
      }
      if (S.app >= 0) {
        const num e = easeOut(S.open);
        if (!full) {  // out of the icon
          const num x = lerpM(iconX(S.app), 0, e), y = lerpM(iconY(S.app), 0, e), s = lerpM(92 / 720.0, 1, e);
          tX = x;
          tY = y;
          tS = s;
          gA = sat(S.open * 3);
          clip(0, 0, 720, 840);
        }
        uiOn = full && !S.drawerOn && S.drawer <= 0;
        appDraw();
        uiOn = full && !S.drawerOn;
        bars();
        gA = 1;
        tX = tY = 0;
        tS = 1;
        unclip();
        if (full) drawerDraw();
        if (S.open < 1) {
          uiOn = false;
          gA = 1 - sat(S.open * 3);
          if (gA > .01) iconArt(S.app, lerpM(iconX(S.app), 0, e), lerpM(iconY(S.app), 0, e), lerpM(92, 720, e));
          gA = 1;
        }
      }
//#native
      uiOn = !S.closing && !S.drawerOn;
      huntPing();
//#end
      toast();
    }
  }
  if (S.app >= 0 && hasKey(KEY_BACK)) goHome();
  if (S.act >= 0) openApp(S.act);
  if (S.act == -2) goHome();
  pressed = cp(padPressed);
  typed = padTyped;
  padPressed.clear();
  padTyped = "";
  wheelY = 0;
  frameEnd();
}
// ============================================================================
//  GRIDLOCK MINI: the city as a toy on a table. An island of nine by seven
//  blocks with its own streets, people, jobs and trouble. Own code, own map;
//  only the cast is borrowed, from the game this phone lives in.
//  x east, z south, metres. The camera looks north-west from above.
// ============================================================================
const int NX = 9, NZ = 7;  // blocks; streets are one more each way
const num PX = 64, PZ = 52, RW = 7, LANE = 3.3, WALKW = 3.2;
enum { BK_ROWS = 0, BK_TOWER, BK_PARKLAND, BK_PLAZA, BK_LOT, BK_DOCK, BK_ARENA, BK_SPRAY, BK_CLINIC, BK_COPS, BK_TOW, BK_PIZZA, BK_CABS };
const int PLAN[] = {5, 0, 1, 2, 2, 1, 0, 9, 0, 5, 7, 0, 2, 2, 0, 1, 0, 4, 5, 0, 4, 1, 1, 0, 8, 0, 0, 3, 0, 12, 1, 1, 1, 0, 0, 4, 3, 0, 0, 0, 1, 0, 6, 6, 0, 5, 11, 0, 4, 0, 1, 6, 6, 0, 5, 10, 0, 0, 1, 0, 0, 0, 4};
struct Bld {
  num x0 = 0, z0 = 0, x1 = 0, z1 = 0, h = 0, cut = 0, lit = .5, wx = 2.4, wy = 3.2;
  int c = 0, trim = 0, top = 0, seed = 0;
  Str sign;
};
struct CarDef {
  Str name;
  num l = 0, w = 0, h = 0, acc = 0, top = 0, grip = 0, hp = 0;
};
const CarDef CARS[] = {{"Cab", 4.7, 1.9, 1.5, 13, 27, 5.2, 100}, {"Senator", 5.0, 1.95, 1.45, 12, 26, 4.8, 110}, {"Vesper GT", 4.3, 1.9, 1.2, 20, 38, 6.4, 90}, {"Box van", 5.6, 2.2, 2.6, 9, 22, 4.4, 160}, {"Pickup", 5.0, 2.0, 1.6, 12, 26, 4.2, 130}, {"Patrol", 4.8, 1.95, 1.5, 17, 33, 5.8, 130}, {"Limousine", 7.4, 2.0, 1.45, 14, 29, 5.0, 260}};
const int PAINT[] = {0xc9c5bb, 0x3a3a8c, 0x24486e, 0x3c5a44, 0xd9d3c4, 0x2b2b33, 0x8a5a34, 0x5b6470, 0x7a4f9c, 0x2f7f86};
enum { CS_AI = 0, CS_PARKED, CS_HERO, CS_COP, CS_LOTT, CS_WRECK };
struct Car {
  num x = 0, z = 0, yaw = 0, vx = 0, vz = 0, spin = 0, hp = 100, tx = 0, tz = 0, wait = 0, stuck = 0, fire = 0, horn = 0, loose = 0, back = 0;
  int kind = 0, c = 0, st = 0, dir = 0, ni = 0, nj = 0, leg = 0, out = 0, id = 0;
};
struct Ped {
  num x = 0, z = 0, yaw = 0, ph = 0, t = 0, sp = 1.3, y = 0, vy = 0, vx = 0, vz = 0;
  int st = 0, c1 = 0, c2 = 0, skin = 0, bi = 0, bj = 0, side = 0, turn = 1;
};
struct Puff {
  num x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, t = 0, life = 1, r = .5;
  int c = 0, kind = 0;
};
struct Cone3 {
  num x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, t = 0, spin = 0;
};
struct Skid {
  num x0 = 0, z0 = 0, x1 = 0, z1 = 0, a = .5;
};
struct Tree {
  num x = 0, z = 0, r = 1.6;
  int c = 0;
};
struct Line {
  int who = 0;
  Str s;
};
enum { W_MINA = 0, W_MURRAY, W_MO, W_LORRAINE, W_VIC, W_LOTT, W_DEX };
const Str WHO[] = {"MINA", "MURRAY", "MO", "LORRAINE", "VIC LAZLO", "PRESTON LOTT", "DEX"};
const int WHO_C[] = {0xe8467c, 0xf2b21a, 0x1a9a8a, 0xb0407a, 0xc8b080, 0xe8e2d0, 0x5b8dff}, WHO_SKIN[] = {0xb07a54, 0xd8a888, 0x6a4430, 0xe0b494, 0xdcb090, 0xecc4a8, 0xc89878};
struct Job {
  Str name, brief, goal;
  int who = 0, bi = 0, bj = 0, pay = 0, time = 0;
};
const Job JOBS[] = {{"HOT SLICES", "Four pies, four doors, ninety seconds. If the cheese sets, we are finished.", "Deliver the pizzas", 0, 1, 5, 400, 95},
                    {"BRING HER HOME", "They towed Number Nine, kid. She is in the yard. She does not like it in the yard.", "Get Murray's cab out of the tow yard", 1, 2, 3, 700, 0},
                    {"SIX ENVELOPES", "Six envelopes blew off my rack. They are all over the Stacks. Do not read them. OK, read one.", "Collect the envelopes", 2, 4, 2, 600, 110},
                    {"GENTLY", "Take the Vesper round the island. Mother is in the back. Not one scratch, darling. Well. One.", "Drive the gates without wrecking the Vesper", 3, 6, 1, 900, 130},
                    {"ONE TAKE", "I want speed! I want smoke! I want hydrants! We have film for seventy seconds.", "Slide, race and smash for the camera", 4, 4, 5, 800, 70},
                    {"THE LOT IN LOTT", "He has the deed to our block in his limousine. Go and ask him for it. With a bumper.", "Stop Preston Lott's limousine", 0, 1, 4, 1500, 0}};
const int JOB_N = 6;
struct Mini {
  bool made = false, inCar = false, touch = false, over = false;
  num t = 0, day = .30, camX = 0, camZ = 0, zoom = 8, x = 0, z = 0, yaw = 0, sp = 0, ph = 0, hp = 100, heat = 0, seen = 0, busted = 0, msgT = 0, bigT = 0, throwT = 0, hurtT = 0, lineT = 0, jobT = 0, enterT = 0, stickX = 0, stickY = 0, recT = 0, spawnT = 0, copT = 0, score = 0, shake = 0, sirenT = 0, slide = 0, fade = 0, hitT = 0;
  int cash = 0, car = -1, job = -1, stage = 0, done = 0, best = 0, cones = 12, race = 0, got = 0, special = -1, races = 0, smashed = 0, nextId = 1;
  Str msg, big, big2;
  num rec[16] = {};
};
Mini M;
Vec<Bld> blds;
Vec<int> bldAt;  // where each block's buildings begin; one more at the end
Vec<Tree> trees;
Vec<Car> cars;
Vec<Ped> peds;
Vec<Puff> puffs;
Vec<Cone3> cones;
Vec<Skid> skids;
Vec<Pt> gates;
Vec<Pt> hydrants;
Vec<Pt> fallen;
Vec<Line> lines;
const num DXS[] = {1, 0, -1, 0}, DZS[] = {0, 1, 0, -1};
const num ISLE_X0 = -13, ISLE_Z0 = -13, ISLE_X1 = 589, ISLE_Z1 = 377;

int planAt(int i, int j) { return i < 0 || j < 0 || i >= NX || j >= NZ ? 0 : PLAN[j * NX + i]; }
void addBld(num x0, num z0, num x1, num z1, num h, int c, const Str &sign = "") {
  Bld b;
  b.x0 = x0;
  b.z0 = z0;
  b.x1 = x1;
  b.z1 = z1;
  b.h = h;
  b.seed = len(blds);
  b.c = c;
  b.trim = lit(c, .72);
  b.top = int(rnd() * 4);
  b.lit = .25 + .5 * rnd();
  b.wx = h > 40 ? 2.0 + rnd() : 2.6 + rnd() * .8;
  b.wy = h > 40 ? 3.4 : 3.1;
  b.sign = sign;
  blds.push_back(b);
}
void miniMake() {
  const int brick[] = {0x9a5540, 0xb06a4c, 0x7f4a40, 0xc49a6c, 0xb7a07c, 0x8d7f76, 0xa3483c, 0xcbb08a}, glass_[] = {0x6f8fa6, 0x8aa0a8, 0x5c7890, 0xa9b4b0, 0x7d8a9c, 0xb09a86};
  const Str names[] = {"DELI", "SHOES", "NAILS", "BAGELS", "TV", "FISH", "KEYS", "PAWN", "NOODLES", "DISCO", "BOOKS", "HATS"};
  const int keep = int(rnd() * 1000000);
  seed(4702);
  blds.clear();
  bldAt.clear();
  trees.clear();
  hydrants.clear();
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      bldAt.push_back(len(blds));
      const num x0 = i * PX + RW + WALKW, x1 = (i + 1) * PX - RW - WALKW, z0 = j * PZ + RW + WALKW, z1 = (j + 1) * PZ - RW - WALKW, w = x1 - x0, d = z1 - z0;
      const int k = planAt(i, j);
      if (k == BK_ROWS) {
        for (int side = 0; side < 2; side++) {
          num x = x0;
          while (x < x1 - 4) {
            num q = 8 + rnd() * 7;
            if (x + q > x1 - 5) q = x1 - x;
            const num h = 9 + floor(rnd() * 5) * 3.1, dd = d * (.36 + rnd() * .10);
            addBld(x, side ? z1 - dd : z0, x + q, side ? z1 : z0 + dd, h, brick[int(rnd() * 8)], rnd() < .62 ? names[int(rnd() * 12)] : Str(""));
            x += q + (rnd() < .2 ? 1.6 : 0);
          }
        }
      } else if (k == BK_TOWER) {
        const num g = 3 + rnd() * 4, h = 34 + rnd() * 44;
        const int c = glass_[int(rnd() * 6)];
        if (rnd() < .5) {
          addBld(x0 + g, z0 + g, x0 + w * .58, z1 - g, h, c);
          addBld(x0 + w * .64, z0 + 2, x1 - 1, z1 - 2, 14 + rnd() * 16, brick[int(rnd() * 8)], names[int(rnd() * 12)]);
        } else {
          addBld(x0 + 2, z0 + 2, x1 - 2, z1 - 2, 11, lit(c, .85));
          addBld(x0 + g + 5, z0 + g + 1, x1 - g - 5, z1 - g - 1, h, c);
        }
      } else if (k == BK_PARKLAND) {
        for (int n = 0; n < 15; n++) {
          Tree t;
          t.x = x0 + 1 + rnd() * (w - 2);
          t.z = z0 + 1 + rnd() * (d - 2);
          t.r = 1.7 + rnd() * 1.4;
          t.c = mix(0xc8682a, 0x4f8f3a, rnd());
          if (fabs(t.x - (x0 + x1) * .5) > 3 && fabs(t.z - (z0 + z1) * .5) > 3) trees.push_back(t);
        }
      } else if (k == BK_PLAZA) {
        addBld(x0 + 2, z0 + 1, x0 + 15, z0 + 11, 7, 0xd8c8a0, "SKATE");
        for (int n = 0; n < 6; n++) {
          Tree t;
          t.x = x0 + 4 + n * (w - 8) / 5;
          t.z = z1 - 1.5;
          t.c = 0xd08a2a;
          trees.push_back(t);
        }
      } else if (k == BK_DOCK) {
        addBld(x0 + 1, z0 + 1, x1 - 14, z0 + 14, 8, 0x8c8f8a, "PIER " + str(70 + j));
        for (int n = 0; n < 5; n++) addBld(x0 + 2 + n * 8, z1 - 4 - (n & 1) * 5, x0 + 9 + n * 8, z1 - 1.2 - (n & 1) * 5, 2.7 + (n % 3 == 0 ? 2.7 : 0), PAINT[(n * 3 + j) % 10]);
      } else if (k == BK_ARENA) {
        if (planAt(i - 1, j) != BK_ARENA && planAt(i, j - 1) != BK_ARENA) addBld(x0 + 3, z0 + 3, x1 - 1, z1 - 1, 15, 0xb8a890, "THE DOME");
        else if (planAt(i - 1, j) == BK_ARENA && planAt(i, j - 1) != BK_ARENA) addBld(x0 + 1, z0 + 3, x1 - 3, z1 - 1, 19, 0xa89880);
        else addBld(x0 + 2, z0 + 1, x1 - 3, z1 - 3, 12, 0xc4b49c);
      } else if (k == BK_SPRAY) {
        addBld(x0 + 2, z0 + 1, x0 + 22, z1 - 1, 7, 0x3f7f7a, "NO QUESTIONS");
        addBld(x0 + 25, z0 + 1, x1 - 1, z0 + 14, 13, brick[2]);
      } else if (k == BK_CLINIC) {
        addBld(x0 + 2, z0 + 2, x1 - 2, z1 - 8, 17, 0xe4e0d4, "GENERAL");
      } else if (k == BK_COPS) {
        addBld(x0 + 2, z0 + 2, x1 - 6, z1 - 9, 12, 0x8a9ab0, "PRECINCT");
      } else if (k == BK_TOW) {
        addBld(x0 + 1, z0 + 1, x0 + 11, z0 + 9, 4.5, 0xc8a020, "TOW YARD");
      } else if (k == BK_PIZZA) {
        addBld(x0 + 1, z0 + 1, x0 + 15, z0 + 13, 6.5, 0xc23a2a, "MINA'S PIES");
        addBld(x0 + 18, z0 + 1, x1 - 1, z0 + 14, 15, brick[5]);
        addBld(x0 + 1, z1 - 12, x1 - 1, z1, 12, brick[1], "RECORDS");
      } else if (k == BK_CABS) {
        addBld(x0 + 1, z0 + 1, x1 - 16, z0 + 13, 7.5, 0xe2a71a, "MURRAY'S CABS");
      }
      if (k != BK_PARKLAND && k != BK_DOCK)
        for (int n = 0; n < 3; n++)
          if (rnd() < .7) {
            Tree t;
            t.x = x0 + 6 + n * (w - 12) / 2;
            t.z = rnd() < .5 ? z0 - 2.1 : z1 + 2.1;
            t.r = 1.2 + rnd() * .5;
            t.c = mix(0xd08a2a, 0x5a8f3a, rnd());
            trees.push_back(t);
          }
      Pt h;
      h.x = x0 - 2.3;
      h.z = z0 + d * (.3 + rnd() * .4);
      hydrants.push_back(h);
    }
  bldAt.push_back(len(blds));
  seed(keep);
  M.made = true;
  M.x = 1 * PX + 14;
  M.z = 5 * PZ + 9;
  M.camX = M.x;
  M.camZ = M.z;
  for (int i = 0; i < 26; i++) {
    Ped p;
    peds.push_back(p);
    last(peds).st = 9;
  }
}
void miniLine(int who, const Str &s) {
  Line l;
  l.who = who;
  l.s = s;
  lines.push_back(l);
  if (len(lines) == 1) M.lineT = 1.6 + len(s) * .052;
}
void miniMsg(const Str &s) {
  M.msg = s;
  M.msgT = 3;
}
void miniBig(const Str &a, const Str &b) {
  M.big = a;
  M.big2 = b;
  M.bigT = 3.2;
}
void puff(num x, num y, num z, num vx, num vy, num vz, num life, num r, int c, int kindOf = 0) {
  if (len(puffs) > 160) cut(puffs, 0);
  Puff p;
  p.x = x;
  p.y = y;
  p.z = z;
  p.vx = vx;
  p.vy = vy;
  p.vz = vz;
  p.life = life;
  p.r = r;
  p.c = c;
  p.kind = kindOf;
  puffs.push_back(p);
}
void sparks(num x, num z, int n, int c) {
  for (int i = 0; i < n; i++) puff(x, .8, z, (rnd() - .5) * 12, 2 + rnd() * 6, (rnd() - .5) * 12, .4 + rnd() * .4, .10 + rnd() * .16, c, 1);
}
// Lights: the avenues (z) go first, then the streets (x). 0 red 1 amber 2 green
int lightFor(int i, int j, bool alongX) {
  num q = fmod(M.t + (i * 3 + j * 5) * 1.0, 18);
  if (alongX) q = fmod(q + 9, 18);
  return q < 7 ? 2 : q < 8.4 ? 1 : 0;
}
int addCar(int kindOf, num x, num z, num yaw, int st) {
  Car c;
  c.kind = kindOf;
  c.x = x;
  c.z = z;
  c.yaw = yaw;
  c.st = st;
  c.hp = CARS[kindOf].hp;
  c.id = M.nextId;
  M.nextId++;
  c.c = kindOf == 0 ? 0xf7b51c : kindOf == 2 ? (rnd() < .5 ? 0xd99a1e : 0x1f7f8f) : kindOf == 5 ? 0xe9ebf0 : kindOf == 6 ? 0xf4f0e4 : PAINT[int(rnd() * 10)];
  cars.push_back(c);
  return len(cars) - 1;
}
void aimAt(Car &c) {  // next corner to reach: leg 0 the stop line ahead, leg 1 out of the crossing
  const int d = c.leg ? c.out : c.dir;
  const num s = c.leg ? 11 : -11.5;
  c.tx = c.ni * PX + DXS[d] * s - DZS[d] * LANE;
  c.tz = c.nj * PZ + DZS[d] * s + DXS[d] * LANE;
}
bool nodeOk(int i, int j) { return i >= 0 && j >= 0 && i <= NX && j <= NZ; }
void laneFrom(Car &c) {  // take up the traffic rules again from wherever the car is
  const num a = wrapA(c.yaw);
  int d = a > -.785 && a <= .785 ? 0 : a > .785 && a <= 2.356 ? 1 : a <= -.785 && a > -2.356 ? 3 : 2;
  int i = int(floor(c.x / PX + .5)), j = int(floor(c.z / PZ + .5));
  if (DXS[d] > 0) i = int(floor(c.x / PX)) + 1;
  if (DXS[d] < 0) i = int(floor(c.x / PX));
  if (DZS[d] > 0) j = int(floor(c.z / PZ)) + 1;
  if (DZS[d] < 0) j = int(floor(c.z / PZ));
  c.ni = int(clamp(i, 0, NX));
  c.nj = int(clamp(j, 0, NZ));
  c.dir = d;
  c.leg = 0;
  aimAt(c);
}
void spawnTraffic(num near_) {
  for (int k = 0; k < 14; k++) {
    const int d = int(rnd() * 4), i = int(rnd() * (NX + 1)), j = int(rnd() * (NZ + 1));
    if (!nodeOk(i - int(DXS[d]), j - int(DZS[d]))) continue;
    const num back = 16 + rnd() * 20, x = i * PX - DXS[d] * back - DZS[d] * LANE, z = j * PZ - DZS[d] * back + DXS[d] * LANE, D = hypot(x - M.x, z - M.z);
    if (D < near_ || D > 150) continue;
    bool free_ = true;
    for (const Car &q : cars)
      if (hypot(q.x - x, q.z - z) < 11) free_ = false;
    if (!free_) continue;
    const num r = rnd();
    const int n = addCar(r < .34 ? 0 : r < .60 ? 1 : r < .68 ? 2 : r < .82 ? 3 : 4, x, z, atan2(DZS[d], DXS[d]), CS_AI);
    Car &c = cars[n];
    c.dir = d;
    c.ni = i;
    c.nj = j;
    c.vx = DXS[d] * 7;
    c.vz = DZS[d] * 7;
    aimAt(c);
    return;
  }
}
void placePed(Ped &p, num near_, num far_) {
  for (int k = 0; k < 12; k++) {
    const int i = int(rnd() * NX), j = int(rnd() * NZ);
    const num o = RW + WALKW * .5, u = rnd();
    const int s = int(rnd() * 4);
    const num x = s == 0 ? i * PX + o + u * (PX - 2 * o) : s == 1 ? (i + 1) * PX - o : s == 2 ? i * PX + o + u * (PX - 2 * o) : i * PX + o, z = s == 0 ? j * PZ + o : s == 1 ? j * PZ + o + u * (PZ - 2 * o) : s == 2 ? (j + 1) * PZ - o : j * PZ + o + u * (PZ - 2 * o);
    const num D = hypot(x - M.x, z - M.z);
    if (D < near_ || D > far_) continue;
    const int top[] = {0xe8467c, 0x3f7dff, 0xf7b51c, 0x46b562, 0xf6f1e6, 0x7a5cff, 0xe8781c, 0x2b2b33}, skin[] = {0xf0c8a8, 0xd8a888, 0xb07a54, 0x8a5a3c, 0x6a4430};
    p.x = x;
    p.z = z;
    p.bi = i;
    p.bj = j;
    p.side = s;
    p.turn = rnd() < .5 ? 1 : -1;
    p.st = 0;
    p.sp = 1.1 + rnd() * .6;
    p.c1 = top[int(rnd() * 8)];
    p.c2 = rnd() < .5 ? 0x2a3142 : 0x4a4238;
    p.skin = skin[int(rnd() * 5)];
    p.y = p.vy = p.vx = p.vz = p.t = 0;
    return;
  }
}
// Pushes a circle out of the buildings and off the edge of the island. Returns how hard it was stopped (0 not at all); sets hitNX, hitNZ.
num hitNX = 0, hitNZ = 0, outX = 0, outZ = 0;
bool pushOut(num x, num z, num r) {
  bool hit = false;
  hitNX = hitNZ = 0;
  const int i = int(floor(x / PX)), j = int(floor(z / PZ));
  if (i >= 0 && j >= 0 && i < NX && j < NZ)
    for (int k = bldAt[j * NX + i]; k < bldAt[j * NX + i + 1]; k++) {
      const Bld &b = blds[k];
      const num qx = clamp(x, b.x0, b.x1), qz = clamp(z, b.z0, b.z1), dx = x - qx, dz = z - qz, d = hypot(dx, dz);
      if (d >= r) continue;
      hit = true;
      if (d > 1e-6) {
        hitNX = dx / d;
        hitNZ = dz / d;
        x = qx + hitNX * r;
        z = qz + hitNZ * r;
      } else {
        const num a = x - b.x0, c = b.x1 - x, e = z - b.z0, f = b.z1 - z, m = fmin(fmin(a, c), fmin(e, f));
        hitNX = m == a ? -1 : m == c ? 1 : 0;
        hitNZ = hitNX != 0 ? 0 : m == e ? -1 : 1;
        if (m == a) x = b.x0 - r;
        else if (m == c) x = b.x1 + r;
        else if (m == e) z = b.z0 - r;
        else z = b.z1 + r;
      }
    }
  const num x0 = ISLE_X0 + 1.2 + r, x1 = ISLE_X1 - 1.2 - r, z0 = ISLE_Z0 + 1.2 + r, z1 = ISLE_Z1 - 1.2 - r;
  if (x < x0 || x > x1 || z < z0 || z > z1) {
    hit = true;
    hitNX = x < x0 ? 1 : x > x1 ? -1 : 0;
    hitNZ = z < z0 ? 1 : z > z1 ? -1 : 0;
    x = clamp(x, x0, x1);
    z = clamp(z, z0, z1);
  }
  outX = x;
  outZ = z;
  return hit;
}
void crime(num n) {
  M.heat = fmin(5, M.heat + n);
  M.seen = 0;
}
void wreck(Car &c) {
  if (c.st == CS_WRECK) return;
  c.st = CS_WRECK;
  c.fire = 0;
  blip(BL_BOOM, clamp(1.2 - hypot(c.x - M.x, c.z - M.z) / 70, .1, 1));
  M.shake = 1;
  for (int i = 0; i < 26; i++) puff(c.x, 1, c.z, (rnd() - .5) * 13, 3 + rnd() * 9, (rnd() - .5) * 13, .5 + rnd() * .8, .5 + rnd() * 1.1, i % 3 ? 0xff8a2a : 0x3a3438, i % 3 ? 2 : 0);
  for (Car &o : cars) {
    const num d = hypot(o.x - c.x, o.z - c.z);
    if (d < 9 && o.id != c.id) {
      o.hp -= 45;
      o.vx += (o.x - c.x) / fmax(1, d) * 9;
      o.vz += (o.z - c.z) / fmax(1, d) * 9;
      o.loose = 1.5;
    }
  }
  for (Ped &p : peds)
    if (p.st < 2 && hypot(p.x - c.x, p.z - c.z) < 8) {
      p.st = 2;
      p.t = 0;
      p.vy = 5;
      p.vx = (p.x - c.x) * .9;
      p.vz = (p.z - c.z) * .9;
    }
  if (!M.inCar && hypot(M.x - c.x, M.z - c.z) < 8) M.hp -= 40;
}
// One step of a car as a body: thr -1..1, steer -1..1 (right), hand the brake that lets it slide.
void drive(Car &c, num thr, num steer, bool hand, num dt, num boost = 1) {
  const CarDef &d = CARS[c.kind];
  const num ch = cos(c.yaw), sh = sin(c.yaw);
  num f = c.vx * ch + c.vz * sh, s = -c.vx * sh + c.vz * ch;
  if (thr > 0) f += d.acc * boost * thr * dt * (f < 0 ? 2.2 : fmax(0, 1 - f / (d.top * boost)));
  else if (thr < 0) f += thr * dt * (f > .5 ? 26 : 9 * fmax(0, 1 + f / 9));
  f *= exp(-(thr == 0 ? .7 : .12) * dt);
  if (hand) f *= exp(-1.1 * dt);
  const num g = hand ? 1.1 : fabs(steer) > .1 && fabs(f) > 18 ? d.grip * .55 : d.grip, before = s;
  s *= exp(-g * dt);
  f += fabs(before - s) * .25 * (f > 0 ? 1 : -1) * (hand ? 1 : .4);
  const num rate = steer * clamp(fabs(f) / 6, 0, 1) * (hand ? 3.3 : 2.5 - clamp(fabs(f) / 60, 0, 1) * 1.1) * (f < 0 ? -1 : 1);
  c.spin = damp(c.spin, rate, 10, dt);
  c.yaw = wrapA(c.yaw + c.spin * dt);
  c.vx = f * ch - s * sh;
  c.vz = f * sh + s * ch;
  c.x += c.vx * dt;
  c.z += c.vz * dt;
  const num L = d.l * .30;
  num hard = 0;
  for (int e = -1; e <= 1; e += 2) {
    const num px = c.x + cos(c.yaw) * L * e, pz = c.z + sin(c.yaw) * L * e;
    if (!pushOut(px, pz, d.w * .52)) continue;
    c.x += outX - px;
    c.z += outZ - pz;
    const num vn = c.vx * hitNX + c.vz * hitNZ;
    if (vn < 0) {
      c.vx -= hitNX * vn * 1.35;
      c.vz -= hitNZ * vn * 1.35;
      c.vx *= .94;
      c.vz *= .94;
      c.spin += (cos(c.yaw) * hitNZ - sin(c.yaw) * hitNX) * e * fmin(3, -vn * .14);
      hard = fmax(hard, -vn);
    }
  }
  if (hard > 4) {
    c.hp -= (hard - 3) * 1.5;
    if (hypot(c.x - M.x, c.z - M.z) < 60) {
      blip(BL_CRASH, clamp(hard / 22, .12, .8));
      sparks(c.x + cos(c.yaw) * L, c.z + sin(c.yaw) * L, int(hard * .6), 0xffc860);
    }
    if (c.st == CS_HERO) M.shake = fmax(M.shake, clamp(hard / 24, 0, 1));
  }
  if ((fabs(s) > 3.4 || (hand && fabs(f) > 6)) && fabs(f) > 4) {
    if (c.st == CS_HERO) M.slide = fabs(s);
    for (int e = -1; e <= 1; e += 2) {
      Skid k;
      const num rx = c.x - cos(c.yaw) * d.l * .32 - sin(c.yaw) * d.w * .40 * e, rz = c.z - sin(c.yaw) * d.l * .32 + cos(c.yaw) * d.w * .40 * e;
      k.x1 = rx;
      k.z1 = rz;
      k.x0 = rx - c.vx * dt * 1.15;
      k.z0 = rz - c.vz * dt * 1.15;
      k.a = clamp(fabs(s) / 14, .15, .6);
      if (len(skids) > 420) cut(skids, 0);
      skids.push_back(k);
      if (rnd() < .5) puff(rx, .2, rz, c.vx * .1, .8, c.vz * .1, .7, .5 + rnd() * .5, 0xd8d4cc);
    }
  }
}
void leaveCar() {
  Car &c = cars[M.car];
  c.st = CS_PARKED;
  c.wait = 0;
  M.inCar = false;
  for (int k = 0; k < 4; k++) {
    const num a = c.yaw + (k == 0 ? -1.57 : k == 1 ? 1.57 : k == 2 ? 3.14 : 0), r = k < 2 ? 1.9 : 3.6, x = c.x + cos(a) * r, z = c.z + sin(a) * r;
    M.x = x;
    M.z = z;
    if (!pushOut(x, z, .4)) break;
    M.x = outX;
    M.z = outZ;
  }
  M.car = -1;
  synth().engine(0, 0);
}
int nearCar(num r) {
  int best = -1;
  for (int i = 0; i < len(cars); i++) {
    if (cars[i].st == CS_WRECK || cars[i].st == CS_LOTT) continue;
    const num d = hypot(cars[i].x - M.x, cars[i].z - M.z);
    if (d < r) {
      r = d;
      best = i;
    }
  }
  return best;
}
void miniEnter() {
  if (!M.made) miniMake();
}
void respawn(const Str &a, const Str &b, bool jail) {
  if (M.inCar) leaveCar();
  const int fee = imin(M.cash, jail ? idiv(M.cash, 5) : 100);
  M.cash -= fee;
  miniBig(a, b + (fee ? "  -$" + str(fee) : Str("")));
  blip(BL_FAIL);
  const int want = jail ? BK_COPS : BK_CLINIC;
  for (int k = 0; k < NX * NZ; k++)
    if (PLAN[k] == want) {
      M.x = (k % NX) * PX + 30;
      M.z = (idiv(k, NX) + 1) * PZ - RW - WALKW * .5;
    }
  M.hp = 100;
  M.heat = 0;
  M.busted = 0;
  M.fade = 1;
  for (int i = len(cars) - 1; i >= 0; i--)
    if (cars[i].st == CS_COP) cut(cars, i);
  if (M.job >= 0) {
    M.job = -1;
    M.race = 0;
    gates.clear();
    M.special = -1;
  }
}
// ---- jobs ------------------------------------------------------------------
num jobX(int n) { return JOBS[n].bi * PX + (n == 5 ? 34 : 22); }
num jobZ(int n) { return (JOBS[n].bj + 1) * PZ - RW - WALKW * .5; }
void addGate(int i, int j, num ox, num oz) {
  Pt p;
  p.x = i * PX + ox;
  p.z = j * PZ + oz;
  gates.push_back(p);
}
int carById(int id) {
  for (int i = 0; i < len(cars); i++)
    if (cars[i].id == id) return i;
  return -1;
}
void startJob(int n) {
  M.job = n;
  M.stage = 0;
  M.got = 0;
  M.score = 0;
  M.jobT = JOBS[n].time;
  M.race = 0;
  gates.clear();
  lines.clear();
  miniBig(JOBS[n].name, "a job for " + WHO[JOBS[n].who]);
  miniLine(JOBS[n].who, JOBS[n].brief);
  blip(BL_BITE);
  if (n == 0) {
    addGate(3, 5, 0, 26);
    addGate(4, 3, 30, 0);
    addGate(6, 4, 0, 24);
    addGate(5, 6, 30, 0);
  } else if (n == 1) {
    const int k = addCar(0, 1 * PX + 38, 6 * PZ + 34, -1.57, CS_PARKED);
    M.special = cars[k].id;
    miniLine(W_MURRAY, "Ninth cab I ever bought. I call her Number Nine. I am not a creative man.");
  } else if (n == 2) {
    addGate(3, 1, 0, 25);
    addGate(5, 1, 32, 0);
    addGate(6, 2, 0, 26);
    addGate(6, 4, 32, 0);
    addGate(4, 4, 0, 26);
    addGate(3, 3, 30, 0);
  } else if (n == 3) {
    const int k = addCar(2, 6 * PX + 34, 2 * PZ - LANE, 3.14159, CS_PARKED);
    cars[k].c = 0x6a3fb0;
    M.special = cars[k].id;
    addGate(5, 1, 0, 0);
    addGate(1, 1, 0, 0);
    addGate(1, 4, 0, 0);
    addGate(4, 6, 0, 0);
    addGate(8, 6, 0, 0);
    addGate(8, 2, 0, 0);
    addGate(7, 2, -10, 0);
  } else if (n == 5) {
    const int k = addCar(6, 4 * PX + 30, 4 * PZ - LANE, 3.14159, CS_LOTT);
    laneFrom(cars[k]);
    M.special = cars[k].id;
    miniLine(W_LOTT, "You again! This limousine is parked legally in SIX places!");
  }
}
void endJob(bool won, const Str &why) {
  const int n = M.job;
  M.job = -1;
  gates.clear();
  M.special = -1;
  if (won) {
    M.cash += JOBS[n].pay;
    if (n == M.done) M.done++;
    miniBig("JOB DONE", "+$" + str(JOBS[n].pay));
    blip(BL_WIN);
    if (n == 0) miniLine(W_MINA, "Still bubbling! Dex, you beautiful maniac.");
    if (n == 1) miniLine(W_MURRAY, "Look at her. LOOK at her. Did you feed her premium?");
    if (n == 2) miniLine(W_MO, "All six! One of them was a birthday card. You just saved a marriage, or ended one.");
    if (n == 3) miniLine(W_LORRAINE, "Mother slept the whole way. From her, that is a standing ovation.");
    if (n == 4) miniLine(W_VIC, "CUT! Print it! Somebody call the hydrant's family!");
    if (n == 5) {
      miniLine(W_LOTT, "Fine! FINE! Take the deed! I never liked the curb there!");
      miniLine(W_MINA, "The block is ours again, Dex. Come home. There is pizza.");
    }
  } else {
    miniBig("JOB FAILED", why);
    blip(BL_FAIL);
  }
}
void tickJob(num dt) {
  if (M.race) {  // a race made on The Strip
    M.jobT += dt;
    if (len(gates) && hypot(gates[0].x - M.x, gates[0].z - M.z) < 9) {
      cut(gates, 0);
      blip(BL_COIN);
      if (!len(gates)) {
        const int pay = imax(50, 900 - int(M.jobT * 6));
        M.cash += pay;
        M.race = 0;
        M.races++;
        miniBig("STRIP RACE " + fix(M.jobT, 1) + " s", "+$" + str(pay));
        blip(BL_WIN);
      }
    }
    return;
  }
  if (M.job < 0) {
    if (M.done < JOB_N && hypot(jobX(M.done) - M.x, jobZ(M.done) - M.z) < 4 && M.heat < 1) startJob(M.done);
    return;
  }
  const int n = M.job;
  if (JOBS[n].time > 0) {
    M.jobT -= dt;
    if (M.jobT <= 0 && n != 4) {
      endJob(false, "Too slow");
      return;
    }
  }
  if (n == 0 || n == 2) {
    for (int i = 0; i < len(gates); i++)
      if (hypot(gates[i].x - M.x, gates[i].z - M.z) < 5.5) {
        if (n == 0 && i > 0) continue;
        cut(gates, i);
        M.got++;
        blip(BL_COIN);
        miniMsg(n == 0 ? str(M.got) + " of 4 delivered" : str(M.got) + " of 6 envelopes");
        break;
      }
    if (!len(gates)) endJob(true, "");
  } else if (n == 1) {
    const int k = carById(M.special);
    if (k < 0 || cars[k].st == CS_WRECK) {
      endJob(false, "Number Nine is no more");
      return;
    }
    if (M.stage == 0 && M.inCar && cars[M.car].id == M.special) {
      M.stage = 1;
      crime(1.6);
      miniLine(W_MURRAY, "You got her! Now lose the badges and bring her to Tenth. Mind the paint!");
    }
    if (M.stage == 1 && M.inCar && cars[M.car].id == M.special && hypot(jobX(1) - M.x, jobZ(1) - M.z) < 9) {
      if (M.heat >= 1) {
        if (M.msgT <= 0) miniMsg("Lose the police first");
      } else
        endJob(true, "");
    }
  } else if (n == 3) {
    const int k = carById(M.special);
    if (k < 0 || cars[k].hp < CARS[2].hp * .55) {
      endJob(false, "Mother felt that one");
      return;
    }
    if (M.inCar && cars[M.car].id == M.special && len(gates) && hypot(gates[0].x - M.x, gates[0].z - M.z) < 10) {
      cut(gates, 0);
      blip(BL_COIN);
      if (!len(gates)) endJob(true, "");
    }
  } else if (n == 4) {
    if (M.inCar) M.score += (M.slide > 3 ? M.slide * 14 : 0) * dt + fmax(0, hypot(cars[M.car].vx, cars[M.car].vz) - 20) * 5 * dt;
    if (M.score >= 2600) endJob(true, "");
    else if (M.jobT <= 0) endJob(false, "Out of film");
  } else if (n == 5) {
    const int k = carById(M.special);
    if (k < 0 || cars[k].st == CS_WRECK || cars[k].hp <= 0) endJob(true, "");
  }
}
// ---- one step --------------------------------------------------------------
void tickCars(num dt) {
  for (int i = 0; i < len(cars); i++) {
    Car &c = cars[i];
    const CarDef &d = CARS[c.kind];
    const num D = hypot(c.x - M.x, c.z - M.z), v = hypot(c.vx, c.vz);
    if (c.hp < d.hp * .35 && rnd() < dt * 9) puff(c.x + cos(c.yaw) * d.l * .36, d.h * .7, c.z + sin(c.yaw) * d.l * .36, 0, 2.2, 0, 1.2, .5 + rnd() * .5, c.hp < d.hp * .15 ? 0x2a262c : 0x8a8688);
    if (c.hp <= 0 && c.st != CS_WRECK) {
      c.fire += dt;
      if (rnd() < dt * 26) puff(c.x + (rnd() - .5) * 2, 1, c.z + (rnd() - .5) * 2, 0, 3, 0, .5, .6, 0xff8a2a, 2);
      if (c.fire > 2.6) wreck(c);
    }
    if (c.st == CS_HERO) continue;
    if (c.loose > 0 || c.st == CS_PARKED || c.st == CS_WRECK) {
      c.loose -= dt;
      if (v > .05 || c.loose > 0) drive(c, 0, 0, c.loose > 0, dt);
      c.vx *= exp(-1.6 * dt);
      c.vz *= exp(-1.6 * dt);
      if (c.loose <= 0 && c.st == CS_AI) laneFrom(c);
      continue;
    }
    if (c.st == CS_AI || c.st == CS_LOTT) {
      num want = c.st == CS_LOTT ? 17 : 9.5;
      const num dx = c.tx - c.x, dz = c.tz - c.z, T = hypot(dx, dz);
      if (T < 2.6 || (dx * cos(c.yaw) + dz * sin(c.yaw) < 0 && T < 9)) {
        if (c.leg == 0) {
          const int g = lightFor(c.ni, c.nj, c.dir % 2 == 0);
          if (g == 2 || c.st == CS_LOTT || c.wait > 14) {
            int pick = -1;
            const int o = int(rnd() * 4);
            for (int k = 0; k < 4; k++) {
              const int e = k == 0 && rnd() < .55 ? c.dir : (o + k) % 4;
              if (e == (c.dir + 2) % 4 || !nodeOk(c.ni + int(DXS[e]), c.nj + int(DZS[e]))) continue;
              pick = e;
              break;
            }
            if (pick < 0)
              for (int e = 0; e < 4; e++)
                if (e != (c.dir + 2) % 4 && nodeOk(c.ni + int(DXS[e]), c.nj + int(DZS[e]))) pick = e;
            c.out = pick < 0 ? (c.dir + 2) % 4 : pick;
            c.leg = 1;
            c.wait = 0;
          } else {
            want = 0;
            c.wait += dt;
          }
        } else {
          c.dir = c.out;
          c.ni += int(DXS[c.dir]);
          c.nj += int(DZS[c.dir]);
          c.leg = 0;
        }
        aimAt(c);
      } else if (c.leg == 0 && T < 14 && c.st == CS_AI && lightFor(c.ni, c.nj, c.dir % 2 == 0) != 2)
        want = fmin(want, fmax(0, T - 2) * .8);
      if (c.leg == 1) want = fmin(want, c.st == CS_LOTT ? 12 : c.out == c.dir ? 9 : 6);
      // mind what is ahead
      const num ch = cos(c.yaw), sh = sin(c.yaw);
      bool blocked = false;
      for (int k = 0; k < len(cars) && c.st == CS_AI; k++) {
        if (k == i) continue;
        const num ex = cars[k].x - c.x, ez = cars[k].z - c.z, f = ex * ch + ez * sh, s = -ex * sh + ez * ch;
        if (f > 0 && f < 6.5 + v * .9 && fabs(s) < 1.9) {
          want = fmin(want, fmax(0, f - 6.3) * .9);
          blocked = true;
        }
      }
      if (!M.inCar && c.st == CS_AI) {
        const num ex = M.x - c.x, ez = M.z - c.z, f = ex * ch + ez * sh, s = -ex * sh + ez * ch;
        if (f > 0 && f < 5 + v && fabs(s) < 1.6) {
          want = 0;
          blocked = true;
        }
      }
      if (blocked && v < .5) {
        c.stuck += dt;
        if (c.stuck > 3.5 && c.horn <= 0 && D < 30) {
          blip(BL_HORN, .35);
          c.horn = 3 + rnd() * 5;
        }
      } else
        c.stuck = fmax(0, c.stuck - dt);
      c.horn -= dt;
      const num a = wrapA(atan2(c.tz - c.z, c.tx - c.x) - c.yaw), nv = damp(v, want, want < v ? 5 : 1.5, dt);
      c.yaw = wrapA(c.yaw + clamp(a, -1, 1) * fmin(1, nv * .42) * 3.4 * dt);
      c.vx = cos(c.yaw) * nv;
      c.vz = sin(c.yaw) * nv;
      c.x += c.vx * dt;
      c.z += c.vz * dt;
      continue;
    }
    if (c.st == CS_COP) {
      const num gx = M.x - c.x, gz = M.z - c.z;
      num tx = M.x, tz = M.z;
      const int hi = int(floor(M.x / PX + .5)), hj = int(floor(M.z / PZ + .5)), ci = int(floor(c.x / PX + .5)), cj = int(floor(c.z / PZ + .5));
      const bool sameZ = fabs(gz) < RW + 2, sameX = fabs(gx) < RW + 2, onZ = fabs(c.x - ci * PX) < RW + 1, onX = fabs(c.z - cj * PZ) < RW + 1;
      if (D > 16 && !sameZ && !sameX) {  // by the streets: along one, then the other
        if (onX && fabs(c.x - hi * PX) > 5) {
          tx = hi * PX;
          tz = cj * PZ;
        } else if (onZ) {
          tx = ci * PX;
          tz = hj * PZ;
          if (fabs(c.z - tz) < 5) tx = M.x;
        }
      }
      const num a = wrapA(atan2(tz - c.z, tx - c.x) - c.yaw);
      if (c.back > 0) {
        c.back -= dt;
        drive(c, -1, a > 0 ? -1 : 1, false, dt);
      } else {
        const bool close_ = D < 9 && (!M.inCar || hypot(cars[M.car].vx, cars[M.car].vz) < 3);
        drive(c, close_ ? (v > 3 ? -1 : 0) : fabs(a) > 1.2 && v > 9 ? -.4 : 1, clamp(a * 1.9, -1, 1), fabs(a) > 1.1 && v > 12, dt, .82 + .07 * M.heat);
        c.stuck = v < 1.2 && !close_ ? c.stuck + dt : 0;
        if (c.stuck > 1.1) {
          c.back = .9;
          c.stuck = 0;
        }
      }
    }
  }
  // cars against cars: two circles each
  for (int i = 0; i < len(cars); i++)
    for (int j = i + 1; j < len(cars); j++) {
      Car &a = cars[i];
      Car &b = cars[j];
      if (fabs(a.x - b.x) > 9 || fabs(a.z - b.z) > 9) continue;
      const CarDef &da = CARS[a.kind];
      const CarDef &db = CARS[b.kind];
      for (int e = -1; e <= 1; e += 2)
        for (int f = -1; f <= 1; f += 2) {
          const num ax = a.x + cos(a.yaw) * da.l * .27 * e, az = a.z + sin(a.yaw) * da.l * .27 * e, bx = b.x + cos(b.yaw) * db.l * .27 * f, bz = b.z + sin(b.yaw) * db.l * .27 * f, dx = bx - ax, dz = bz - az, D = hypot(dx, dz), r = (da.w + db.w) * .54;
          if (D >= r || D < 1e-6) continue;
          const num nx = dx / D, nz = dz / D, p = (r - D) * .5, ma = da.hp, mb = db.hp, w = mb / (ma + mb);
          a.x -= nx * p * 2 * w;
          a.z -= nz * p * 2 * w;
          b.x += nx * p * 2 * (1 - w);
          b.z += nz * p * 2 * (1 - w);
          const num vn = (b.vx - a.vx) * nx + (b.vz - a.vz) * nz;
          if (vn >= 0) continue;
          const num k = -vn * 1.25;
          a.vx -= nx * k * w;
          a.vz -= nz * k * w;
          b.vx += nx * k * (1 - w);
          b.vz += nz * k * (1 - w);
          a.spin += (cos(a.yaw) * -nz + sin(a.yaw) * nx) * e * fmin(3, -vn * .12);
          b.spin += (cos(b.yaw) * nz - sin(b.yaw) * nx) * f * fmin(3, -vn * .12);
          if (vn < -3) {
            const num h = -vn;
            a.loose = fmax(a.loose, .9);
            b.loose = fmax(b.loose, .9);
            a.hp -= h * (b.st == CS_HERO ? 1.5 : .7);
            b.hp -= h * (a.st == CS_HERO ? 1.5 : .7);
            const bool mine = a.st == CS_HERO || b.st == CS_HERO, badge = a.st == CS_COP || b.st == CS_COP;
            if (hypot(a.x - M.x, a.z - M.z) < 50) {
              blip(BL_CRASH, clamp(h / 20, .1, .8));
              sparks((ax + bx) * .5, (az + bz) * .5, int(h * .8), 0xffc860);
            }
            if (mine) {
              M.shake = fmax(M.shake, clamp(h / 22, 0, 1));
              if (badge) crime(.35);
              else if (h > 9) crime(.12);
              if (M.job == 4) M.score += h * 9;
            }
          }
        }
    }
  // forget what is far away
  for (int i = len(cars) - 1; i >= 0; i--) {
    const Car &c = cars[i];
    if (c.st == CS_HERO || c.id == M.special) continue;
    const num D = hypot(c.x - M.x, c.z - M.z);
    if (D > 170 || (c.st == CS_WRECK && D > 70) || (c.st == CS_COP && M.heat < .5 && D > 60)) {
      cut(cars, i);
      if (M.car > i) M.car--;
    }
  }
}
void hitPed(Ped &p, num vx, num vz, bool mine) {
  p.st = 2;
  p.t = 0;
  p.vx = vx * .8;
  p.vz = vz * .8;
  p.vy = 3 + hypot(vx, vz) * .22;
  blip(BL_HIT, .7);
  if (mine) crime(.55);
}
void tickPeds(num dt) {
  for (Ped &p : peds) {
    const num D = hypot(p.x - M.x, p.z - M.z);
    if (p.st == 9 || D > 85) {
      placePed(p, p.st == 9 ? 6 : 45, 80);
      continue;
    }
    if (p.st == 2) {  // down, and up again
      p.t += dt;
      p.vy -= 20 * dt;
      p.y += p.vy * dt;
      if (p.y < 0) {
        p.y = 0;
        p.vy = -p.vy * .3;
        p.vx *= .6;
        p.vz *= .6;
      }
      p.x += p.vx * dt;
      p.z += p.vz * dt;
      if (pushOut(p.x, p.z, .4)) {
        p.x = outX;
        p.z = outZ;
      }
      if (p.t > 5) {
        p.st = 1;
        p.t = 0;
        p.yaw = rnd() * TAU;
      }
      continue;
    }
    if (p.st == 1) {
      p.t += dt;
      p.sp = 5;
      p.ph += dt * 15;
      p.x += cos(p.yaw) * p.sp * dt;
      p.z += sin(p.yaw) * p.sp * dt;
      if (pushOut(p.x, p.z, .4)) {
        p.x = outX;
        p.z = outZ;
        p.yaw += 1.9;
      }
      if (p.t > 6 && D > 30) placePed(p, 45, 80);
    } else {  // round the block
      const num o = RW + WALKW * .5;
      const num x0 = p.bi * PX + o, x1 = (p.bi + 1) * PX - o, z0 = p.bj * PZ + o, z1 = (p.bj + 1) * PZ - o;
      const num gx = p.turn > 0 ? (p.side == 0 || p.side == 1 ? x1 : x0) : (p.side == 0 || p.side == 3 ? x0 : x1), gz = p.turn > 0 ? (p.side == 0 || p.side == 3 ? z0 : z1) : (p.side == 0 || p.side == 1 ? z0 : z1);
      const num a = atan2(gz - p.z, gx - p.x);
      p.yaw = wrapA(p.yaw + wrapA(a - p.yaw) * fmin(1, dt * 6));
      p.x += cos(a) * p.sp * dt;
      p.z += sin(a) * p.sp * dt;
      p.ph += dt * p.sp * 4.2;
      if (hypot(gx - p.x, gz - p.z) < .6) p.side = (p.side + (p.turn > 0 ? 1 : 3)) % 4;
    }
    for (const Car &c : cars) {
      const num v = hypot(c.vx, c.vz);
      if (v < 2.5) continue;
      const num ex = p.x - c.x, ez = p.z - c.z, f = ex * cos(c.yaw) + ez * sin(c.yaw), s = -ex * sin(c.yaw) + ez * cos(c.yaw);
      if (fabs(f) < CARS[c.kind].l * .5 + .3 && fabs(s) < CARS[c.kind].w * .5 + .3) hitPed(p, c.vx, c.vz, c.st == CS_HERO);
      else if (p.st == 0 && f > 0 && f < 6 + v * .5 && fabs(s) < 2.6 && (c.st == CS_HERO || c.st == CS_COP || v > 11)) {
        p.st = 1;
        p.t = 0;
        p.yaw = c.yaw + (s > 0 ? 1.4 : -1.4);
      }
      if (p.st == 2) break;
    }
  }
}
void throwCone() {
  if (M.cones <= 0 || M.throwT > 0) return;
  M.throwT = .38;
  M.cones--;
  num a = M.yaw, best = 1.0;
  const num R = 24;  // a little help with the aim
  for (const Ped &p : peds) {
    const num d = hypot(p.x - M.x, p.z - M.z), e = fabs(wrapA(atan2(p.z - M.z, p.x - M.x) - M.yaw)) + d / 60;
    if (p.st != 2 && d < R && e < best * .8) {
      best = e;
      a = atan2(p.z - M.z, p.x - M.x);
    }
  }
  for (const Car &c : cars) {
    const num d = hypot(c.x - M.x, c.z - M.z), e = fabs(wrapA(atan2(c.z - M.z, c.x - M.x) - M.yaw)) + d / 60;
    if (d < R && e < best) {
      best = e;
      a = atan2(c.z + c.vz * d / 26 - M.z, c.x + c.vx * d / 26 - M.x);
    }
  }
  M.yaw = a;
  Cone3 c;
  c.x = M.x + cos(a) * .7;
  c.z = M.z + sin(a) * .7;
  c.y = 1.5;
  c.vx = cos(a) * 26;
  c.vz = sin(a) * 26;
  c.vy = 3.4;
  cones.push_back(c);
  blip(BL_THROW);
}
void miniTick(num dt) {
  M.t += dt;
  M.day = fmod(M.day + dt / 420, 1);
  M.throwT -= dt;
  M.msgT -= dt;
  M.bigT -= dt;
  M.hurtT -= dt;
  M.hitT -= dt;
  M.fade = fmax(0, M.fade - dt * 1.2);
  M.slide = damp(M.slide, 0, 6, dt);
  M.shake = damp(M.shake, 0, 6, dt);
  if (len(lines)) {
    M.lineT -= dt;
    if (M.lineT <= 0) {
      cut(lines, 0);
      if (len(lines)) M.lineT = 1.6 + len(lines[0].s) * .052;
    }
  }
  // keys and stick
  num kx = (keyOn[KEY_RIGHT] ? 1 : 0) - (keyOn[KEY_LEFT] ? 1 : 0), ky = (keyOn[KEY_DOWN] ? 1 : 0) - (keyOn[KEY_UP] ? 1 : 0);
  const num mag = hypot(M.stickX, M.stickY);
  if (hasKey(KEY_ENTER) || M.enterT > 0) {
    M.enterT = 0;
    if (M.inCar) {
      if (hypot(cars[M.car].vx, cars[M.car].vz) < 9) leaveCar();
      else miniMsg("Too fast to jump out");
    } else {
      const int k = nearCar(4.6);
      if (k >= 0) {
        Car &c = cars[k];
        if (c.st == CS_AI || c.st == CS_COP) {  // somebody was in there
          crime(c.st == CS_COP ? 1.6 : .7);
          Ped p;
          placePed(p, 0, 999);
          p.x = c.x - sin(c.yaw) * -2.0;
          p.z = c.z + cos(c.yaw) * -2.0;
          p.st = 1;
          p.yaw = c.yaw - 1.57;
          if (len(peds) > 34) cut(peds, 0);
          peds.push_back(p);
          miniMsg("You took a " + CARS[c.kind].name);
        }
        c.st = CS_HERO;
        c.loose = 0;
        M.car = k;
        M.inCar = true;
        blip(BL_TAP);
      }
    }
  }
  if (M.inCar) {
    Car &c = cars[M.car];
    num thr = -ky, steer = kx;
    if (mag > .25) {  // the stick points where to go
      const num a = atan2(M.stickY, M.stickX) - PI * .25, e = wrapA(a - c.yaw), f = c.vx * cos(c.yaw) + c.vz * sin(c.yaw);
      if (fabs(e) > 2.3 && f < 6) {
        thr = -1;
        steer = e > 0 ? -1 : 1;
      } else {
        thr = fabs(e) > 1.9 ? -.6 : mag;
        steer = clamp(e * 1.7, -1, 1);
      }
    }
    const bool hand = keyOn[KEY_A];
    drive(c, thr, steer, hand, dt, 1.08);
    M.x = c.x;
    M.z = c.z;
    M.yaw = c.yaw;
    const num v = hypot(c.vx, c.vz);
    M.sp = v;
    const num top = CARS[c.kind].top, gear = fmin(4, floor(v / top * 5)), part = v / top * 5 - gear;
    synth().engine(clamp(.18 + part * .55 + gear * .07 + (thr > 0 ? .08 : 0), 0, 1), .55 + .45 * fabs(thr));
    if (hasKey(KEY_B)) {
      blip(BL_HORN);
      for (Ped &p : peds)
        if (p.st == 0 && hypot(p.x - M.x, p.z - M.z) < 13) {
          p.st = 1;
          p.t = 0;
          p.yaw = atan2(p.z - M.z, p.x - M.x);
        }
    }
    if (c.hp <= 0 && c.fire > 1.8) {
      leaveCar();
      M.hp -= 25;
      miniMsg("Get clear of it!");
    }
  } else {
    num vx = 0, vz = 0;
    if (mag > .2) {
      const num a = atan2(M.stickY, M.stickX) - PI * .25;
      vx = cos(a) * mag;
      vz = sin(a) * mag;
    } else if (kx != 0 || ky != 0) {
      const num a = atan2(ky, kx) - PI * .25;
      vx = cos(a);
      vz = sin(a);
    }
    const num g = hypot(vx, vz), want = g > 0 ? (keyOn[KEY_B] || mag > .85 ? 7.6 : 4.8) * fmin(1, g) : 0;
    M.sp = damp(M.sp, want, 12, dt);
    if (g > 0) M.yaw = wrapA(M.yaw + wrapA(atan2(vz, vx) - M.yaw) * fmin(1, dt * 14));
    M.x += cos(M.yaw) * M.sp * dt;
    M.z += sin(M.yaw) * M.sp * dt;
    M.ph += M.sp * dt * 2.5;
    if (pushOut(M.x, M.z, .45)) {
      M.x = outX;
      M.z = outZ;
    }
    for (Car &c : cars) {
      const num ex = M.x - c.x, ez = M.z - c.z, ch = cos(c.yaw), sh = sin(c.yaw), f = ex * ch + ez * sh, s = -ex * sh + ez * ch, hl = CARS[c.kind].l * .5 + .4, hw = CARS[c.kind].w * .5 + .4;
      if (fabs(f) > hl || fabs(s) > hw) continue;
      const num v = hypot(c.vx, c.vz);
      if (v > 5 && M.hurtT <= 0) {
        M.hp -= v * 2.2;
        M.hurtT = .8;
        M.shake = 1;
        blip(BL_HIT);
      }
      const num push = hl - fabs(f) < hw - fabs(s) ? 1 : 0, sf = f > 0 ? 1 : -1, ss = s > 0 ? 1 : -1;
      if (push > 0) {
        M.x += ch * (hl - fabs(f)) * sf;
        M.z += sh * (hl - fabs(f)) * sf;
      } else {
        M.x += -sh * (hw - fabs(s)) * ss;
        M.z += ch * (hw - fabs(s)) * ss;
      }
    }
    if (hasKey(KEY_A)) throwCone();
    synth().engine(0, 0);
    if (M.hurtT < -4) M.hp = fmin(100, M.hp + dt * 5);
  }
  M.recT += dt;
  if (M.recT > 1.2) {
    M.recT = 0;
    for (int i = 0; i < 15; i++) M.rec[i] = M.rec[i + 1];
    M.rec[15] = clamp(M.sp / 32, .04, 1);
  }
  tickCars(dt);
  tickPeds(dt);
  // cones in the air
  for (int i = len(cones) - 1; i >= 0; i--) {
    Cone3 &c = cones[i];
    c.t += dt;
    c.vy -= 13 * dt;
    c.x += c.vx * dt;
    c.y += c.vy * dt;
    c.z += c.vz * dt;
    c.spin += dt * 13;
    bool gone = c.t > 3;
    if (c.y < 0) {
      c.y = 0;
      c.vy = fabs(c.vy) * .3;
      c.vx *= .5;
      c.vz *= .5;
    }
    if (c.t < 1.2 && pushOut(c.x, c.z, .3)) {
      c.vx *= -.3;
      c.vz *= -.3;
      c.x = outX;
      c.z = outZ;
    }
    if (hypot(c.vx, c.vz) > 8) {
      for (Ped &p : peds)
        if (p.st != 2 && hypot(p.x - c.x, p.z - c.z) < 1.1) {
          hitPed(p, c.vx * .35, c.vz * .35, true);
          c.vx *= -.2;
          c.vz *= -.2;
          break;
        }
      for (Car &q : cars)
        if (hypot(q.x - c.x, q.z - c.z) < 2.0) {
          q.vx += c.vx * .16;
          q.vz += c.vz * .16;
          q.spin += (rnd() - .5) * 3;
          q.loose = 1.3;
          q.hp -= 14;
          blip(BL_HIT, .7);
          sparks(c.x, c.z, 6, 0xff8a2a);
          if (q.st == CS_AI) crime(.15);
          if (q.st == CS_COP) crime(.3);
          c.vx *= -.2;
          c.vz *= -.2;
          break;
        }
    }
    if (gone) cut(cones, i);
  }
  for (int i = len(puffs) - 1; i >= 0; i--) {
    Puff &p = puffs[i];
    p.t += dt;
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.z += p.vz * dt;
    if (p.kind == 1) p.vy -= 16 * dt;
    if (p.y < .05) p.y = .05;
    if (p.t > p.life) cut(puffs, i);
  }
  // hydrants
  if (M.inCar && M.sp > 5)
    for (int i = len(hydrants) - 1; i >= 0; i--)
      if (hypot(hydrants[i].x - M.x, hydrants[i].z - M.z) < 2.1) {
        fallen.push_back(hydrants[i]);
        cut(hydrants, i);
        M.smashed++;
        M.cash += 5;
        blip(BL_HIT);
        if (M.job == 4) M.score += 220;
        miniMsg("+$5 in quarters");
        if (len(fallen) > 12) {
          hydrants.push_back(fallen[0]);
          cut(fallen, 0);
        }
      }
  for (const Pt &f : fallen)
    if (hypot(f.x - M.x, f.z - M.z) < 60 && rnd() < dt * 30) puff(f.x, .3, f.z, (rnd() - .5) * 2, 9 + rnd() * 3, (rnd() - .5) * 2, 1.1, .35, 0xbfe6ff, 1);
  // traffic and police
  M.spawnT -= dt;
  int n = 0, cops = 0;
  for (const Car &c : cars) {
    if (c.st == CS_AI) n++;
    if (c.st == CS_COP) cops++;
  }
  if (M.spawnT <= 0 && n < 17) {
    spawnTraffic(M.t < 1 ? 14 : 62);
    M.spawnT = M.t < 1 ? 0 : .35;
  }
  num nearest = 999;
  for (const Car &c : cars)
    if (c.st == CS_COP) nearest = fmin(nearest, hypot(c.x - M.x, c.z - M.z));
  if (M.heat >= 1) {
    M.copT -= dt;
    if (cops < int(M.heat) + 1 && M.copT <= 0) {
      M.copT = 2.2;
      for (int k = 0; k < 20; k++) {
        const int i = int(rnd() * (NX + 1)), j = int(rnd() * (NZ + 1));
        const num d = hypot(i * PX - M.x, j * PZ - M.z);
        if (d < 65 || d > 130) continue;
        addCar(5, i * PX, j * PZ, atan2(M.z - j * PZ, M.x - i * PX), CS_COP);
        break;
      }
    }
    M.seen += dt;
    if (nearest < 42) M.seen = fmin(M.seen, 2);
    if (M.seen > 5) M.heat -= dt * .32;
    M.sirenT -= dt;
    if (M.sirenT <= 0 && nearest < 90) {
      blip(BL_SIREN, clamp(1.2 - nearest / 80, .15, 1));
      M.sirenT = .8;
    }
    M.busted = nearest < 7 && M.sp < 2.2 ? M.busted + dt : fmax(0, M.busted - dt * 2);
    if (M.busted > 2.1) respawn("BOOKED", "The Spire Precinct thanks you", true);
  } else {
    M.heat = fmax(0, M.heat - dt * .06);
    M.busted = 0;
  }
  if (M.hp <= 0) respawn("FLATTENED", "Spire General patched you up", false);
  if (M.inCar && planAt(int(floor(M.x / PX)), int(floor(M.z / PZ))) == BK_SPRAY && M.sp < 4) {  // the paint shop
    Car &c = cars[M.car];
    if (M.cash >= 100 && (M.heat > 0 || c.hp < CARS[c.kind].hp)) {
      M.cash -= 100;
      M.heat = 0;
      c.hp = CARS[c.kind].hp;
      c.fire = 0;
      if (c.id != M.special) c.c = PAINT[int(rnd() * 10)];
      miniBig("NO QUESTIONS", "New paint, no police  -$100");
      blip(BL_COIN);
      for (int i = 0; i < 20; i++) puff(c.x + (rnd() - .5) * 4, 1, c.z + (rnd() - .5) * 4, 0, 1, 0, 1, .9, c.c);
    }
  }
  if (!M.inCar && M.cones < 12 && planAt(int(floor(M.x / PX)), int(floor(M.z / PZ))) == BK_LOT) {
    M.cones = 12;
    miniMsg("Pockets full of cones");
    blip(BL_COIN);
  }
  if (M.cash > M.best) M.best = M.cash;
  tickJob(dt);
  const num ahead = M.inCar ? .75 : .3;
  M.camX = damp(M.camX, M.x + cos(M.yaw) * M.sp * ahead, 3.4, dt);
  M.camZ = damp(M.camZ, M.z + sin(M.yaw) * M.sp * ahead, 3.4, dt);
  M.zoom = damp(M.zoom, M.inCar ? 10.4 - clamp(M.sp / 30, 0, 1) * 3.0 : 13, 1.6, dt);
}
// ---- drawing ---------------------------------------------------------------
num nightNow() { return sat((.24 - M.day) / .06) + sat((M.day - .74) / .06); }
bool shown(num x, num z, num r, num up) {  // near enough to the picture
  toScreen(x, 0, z);
  const num m = r * camF;
  return sX > tX - m && sX < 720 * tS + tX + m && sY > tY - m && sY - up * camF * .82 < 840 * tS + tY + m;
}
void drawCarAt(num x, num z, num yaw, int k, int c, num night, bool siren, num y = 0) {
  const CarDef &d = CARS[k];
  const num l = d.l, w = d.w, h = d.h, ch = cos(yaw), sh = sin(yaw);
  for (int e = -1; e <= 1; e += 2)
    for (int s = -1; s <= 1; s += 2) block3(x + ch * l * .31 * e - sh * w * .42 * s, z + sh * l * .31 * e + ch * w * .42 * s, yaw, .72, .28, y, y + .66, 0x17151b);
  const num b0 = y + .30, b1 = y + h * .56;
  block3(x, z, yaw, l, w, b0, b1, c, .96, .93);
  if (k == 3) block3(x - ch * .7, z - sh * .7, yaw, l * .72, w * .98, b1, y + h, lit(c, 1.05), .99, .97);
  if (k == 3) block3(x + ch * l * .36, z + sh * l * .36, yaw, l * .22, w * .9, b1, y + h * .82, 0x2b3a48, .7, .92, -.15);
  else {
    const num cl = k == 6 ? .62 : k == 4 ? .32 : k == 2 ? .42 : .50, at = k == 4 ? .08 : k == 2 ? -.06 : -.03;
    block3(x + ch * l * at, z + sh * l * at, yaw, l * cl, w * .88, b1, y + h - .06, 0x26323f, .74, .86, -.05, c);
    if (k == 4) {  // the bed
      for (int s = -1; s <= 1; s += 2) block3(x - ch * l * .28 - sh * w * .42 * s, z - sh * l * .28 + ch * w * .42 * s, yaw, l * .40, .14, b1, b1 + .32, c);
    }
  }
  if (k == 0) {
    block3(x - ch * .1, z - sh * .1, yaw, .5, .9, y + h - .06, y + h + .28, 0xfff0b0);
    block3(x, z, yaw, l * .9, w * .985, y + .62, y + .74, 0x1d1b20, 1, 1.0);
  }
  if (k == 5) {
    const bool f = fmod(M.t * 5, 1) < .5;
    block3(x - sh * .4, z + ch * .4, yaw, .4, .7, y + h - .06, y + h + .2, siren && f ? 0xff3020 : 0x8a2018);
    block3(x + sh * .4, z - ch * .4, yaw, .4, .7, y + h - .06, y + h + .2, siren && !f ? 0x4080ff : 0x204a9a);
    block3(x, z, yaw, l * .40, w * .99, y + .5, y + .78, 0x24408a);
  }
  if (k == 2) block3(x - ch * l * .43, z - sh * l * .43, yaw, .3, w * .86, b1 + .16, b1 + .26, lit(c, .8));
  for (int s = -1; s <= 1; s += 2) {
    block3(x + ch * l * .485 - sh * w * .32 * s, z + sh * l * .485 + ch * w * .32 * s, yaw, .16, .42, y + .56, y + .76, mix(0xe4dcc0, WHITE, night));
    block3(x - ch * l * .485 - sh * w * .33 * s, z - sh * l * .485 + ch * w * .33 * s, yaw, .16, .40, y + .56, y + .76, mix(0xb8241a, 0xff3a26, night));
  }
}
void drawPerson(num x, num y, num z, num yaw, num ph, num sp, int top, int leg, int skin, bool down, int hat = -1) {
  if (down) {
    block3(x, z, yaw, 1.5, .5, y, y + .32, top);
    block3(x + cos(yaw) * .9, z + sin(yaw) * .9, yaw, .36, .36, y, y + .34, skin);
    return;
  }
  const num s = sin(ph * 2) * fmin(.34, sp * .09), ch = cos(yaw), sh = sin(yaw), b = fabs(cos(ph * 2)) * fmin(.08, sp * .02);
  block3(x + ch * s - sh * .14, z + sh * s + ch * .14, yaw, .28, .24, y, y + .82, leg);
  block3(x - ch * s + sh * .14, z - sh * s - ch * .14, yaw, .28, .24, y, y + .82, leg);
  block3(x, z, yaw, .36, .62, y + .80 + b, y + 1.44 + b, top, .95, 1.06);
  block3(x - ch * s - sh * .40, z - sh * s + ch * .40, yaw, .22, .18, y + .82 + b, y + 1.40 + b, lit(top, .86));
  block3(x + ch * s + sh * .40, z + sh * s - ch * .40, yaw, .22, .18, y + .82 + b, y + 1.40 + b, lit(top, .86));
  block3(x, z, yaw, .34, .34, y + 1.46 + b, y + 1.84 + b, skin);
  block3(x - ch * .03, z - sh * .03, yaw, .40, .40, y + 1.74 + b, y + 1.94 + b, hat < 0 ? 0x2a1c14 : hat);
  if (hat >= 0) block3(x + ch * .28, z + sh * .28, yaw, .26, .34, y + 1.74 + b, y + 1.80 + b, hat);
}
void coneAt(num x, num y, num z, num yaw) {
  block3(x, z, yaw, .52, .52, y, y + .08, 0xe06018);
  block3(x, z, yaw, .36, .36, y + .08, y + .42, 0xff7a20, .66, .66);
  block3(x, z, yaw, .24, .24, y + .42, y + .56, 0xf6f1e6, .85, .85);
  block3(x, z, yaw, .20, .20, y + .56, y + .82, 0xff7a20, .3, .3);
}
void miniGround(num night) {
  // sea, table edge, asphalt
  kind(10, M.t, 0, 0);
  tint(mix(0x2c7f96, 0x17405e, night), 1);
  DC = 0xffffff;
  DA = 1;
  // only what is near: a corner past the far plane would tilt the depth of the whole sheet
  const num gx0 = fmax(ISLE_X0, M.camX - 150), gz0 = fmax(ISLE_Z0, M.camZ - 150), gx1 = fmin(ISLE_X1, M.camX + 150), gz1 = fmin(ISLE_Z1, M.camZ + 150);
  ground3(M.camX - 150, M.camZ - 150, M.camX + 150, M.camZ + 150, -3.4);
  plain(lit(0x8d7a66, .72));
  if (gx1 >= ISLE_X1) face(ISLE_X1, -5, gz0, ISLE_X1, -5, gz1, ISLE_X1, 0, gz1, ISLE_X1, 0, gz0);
  plain(lit(0x8d7a66, .95));
  if (gz1 >= ISLE_Z1) face(gx0, -5, ISLE_Z1, gx1, -5, ISLE_Z1, gx1, 0, ISLE_Z1, gx0, 0, ISLE_Z1);
  kind(12, 0, 0, 0);
  tint(0x4c4954, 1);
  ground3(gx0, gz0, gx1, gz1, 0);
  const int i0 = int(clamp(floor(M.camX / PX) - 2, 0, NX)), i1 = int(clamp(floor(M.camX / PX) + 3, 0, NX)), j0 = int(clamp(floor(M.camZ / PZ) - 2, 0, NZ)), j1 = int(clamp(floor(M.camZ / PZ) + 3, 0, NZ));
  // markings
  for (int i = i0; i <= i1; i++)
    for (int j = j0; j <= j1; j++) {
      const num x = i * PX, z = j * PZ;
      if (!shown(x, z, 60, 0)) continue;
      plain(0xf0c850, .9);
      if (j < NZ)
        for (int k = 0; k < 5; k++) flat3(x - .10, z + 12.5 + k * 6, x + .10, z + 15.5 + k * 6, .012);
      if (i < NX)
        for (int k = 0; k < 7; k++) flat3(x + 12.5 + k * 6, z - .10, x + 15.5 + k * 6, z + .10, .012);
      plain(0xe9e4d8, .82);
      for (int k = 0; k < 7; k++) {
        const num o = -5.4 + k * 1.8;
        if (j < NZ) flat3(x + o - .45, z + 7.6, x + o + .45, z + 10.0, .012);
        if (j > 0) flat3(x + o - .45, z - 10.0, x + o + .45, z - 7.6, .012);
        if (i < NX) flat3(x + 7.6, z + o - .45, x + 10.0, z + o + .45, .012);
        if (i > 0) flat3(x - 10.0, z + o - .45, x - 7.6, z + o + .45, .012);
      }
      // a manhole each
      kind(0, 0, 0, 0);
      tint(0x35323b, 1);
      disc3(x + 2.2, .012, z - 1.6, .6, 10);
    }
  // pavements and what grounds are made of
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      const num x0 = i * PX + RW, x1 = (i + 1) * PX - RW, z0 = j * PZ + RW, z1 = (j + 1) * PZ - RW;
      if (!shown((x0 + x1) * .5, (z0 + z1) * .5, 42, 0)) continue;
      const int k = planAt(i, j);
      plain(lit(0xb4aca0, .60));
      face(x1, 0, z0, x1, 0, z1, x1, .16, z1, x1, .16, z0);
      plain(lit(0xb4aca0, .80));
      face(x0, 0, z1, x1, 0, z1, x1, .16, z1, x0, .16, z1);
      kind(12, 0, 0, 0);
      tint(0xb9b1a5, 1);
      flat3(x0, z0, x1, z1, .16);
      const int inner = k == BK_PARKLAND ? 0x6f9a48 : k == BK_LOT || k == BK_TOW || k == BK_CABS || k == BK_SPRAY || k == BK_DOCK ? 0x67636c : k == BK_PLAZA ? 0xc7bca4 : 0x8f887f;
      tint(inner, 1);
      flat3(x0 + WALKW, z0 + WALKW, x1 - WALKW, z1 - WALKW, .17);
      const num cx = (x0 + x1) * .5, cz = (z0 + z1) * .5;
      if (k == BK_PARKLAND) {
        tint(0xc9b489, 1);
        flat3(cx - 1.6, z0, cx + 1.6, z1, .18);
        flat3(x0, cz - 1.6, x1, cz + 1.6, .18);
        if (i == 3 && j == 0) {
          kind(10, M.t, 0, 0);
          tint(0x3f94a8, 1);
          disc3(cx + 12, .19, cz + 9, 6.5, 18, .7);
        }
      } else if (k == BK_LOT || k == BK_CABS || k == BK_TOW) {
        plain(0xf0ece0, .75);
        for (int q = 0; q < 11; q++) flat3(x0 + 6 + q * 3.6, z1 - WALKW - 6, x0 + 6.14 + q * 3.6, z1 - WALKW - .8, .18);
      } else if (k == BK_PLAZA) {
        plain(0x9d927c, 1);
        for (int q = 0; q < 5; q++) flat3(x0 + 8 + q * 8, z0 + WALKW, x0 + 8.2 + q * 8, z1 - WALKW, .18);
        block3(cx + 6, cz, 0, 9, 1.0, .17, .62, 0xd8d0c0);
        block3(cx - 9, cz + 7, .5, 5, 2.4, .17, 1.0, 0xc28a50, .1, 1, -2.2);
      }
    }
}
void miniShadows(num night) {
  const num a = .30 * (1 - night * .6);
  num y = .32;
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      if (!shown((i + .5) * PX, (j + .5) * PZ, 62, 0)) continue;
      for (int k = bldAt[j * NX + i]; k < bldAt[j * NX + i + 1]; k++) {
        const Bld &b = blds[k];
        const num h = fmin(b.h, 30) * (1 - b.cut), sx = h * .52, sz = -h * .44;
        plain(0x14101e, a);
        y -= .0004;
        const num px[] = {b.x0, b.x0, b.x0 + sx, b.x1 + sx, b.x1 + sx, b.x1}, pz[] = {b.z1, b.z0, b.z0 + sz, b.z0 + sz, b.z1 + sz, b.z1};
        for (int q = 1; q < 5; q++) tri3(px[0], y, pz[0], px[q], y, pz[q], px[q + 1], y, pz[q + 1], 1, 0, 1, 0, 1, 0);
      }
    }
  for (const Tree &t : trees)
    if (shown(t.x, t.z, 5, 0)) {
      plain(0x14101e, a);
      y -= .0004;
      disc3(t.x + 1.7, y, t.z - 1.5, t.r * 1.05, 9);
    }
  for (const Car &c : cars)
    if (shown(c.x, c.z, 6, 0)) {
      const CarDef &d = CARS[c.kind];
      const num ch = cos(c.yaw), sh = sin(c.yaw), l = d.l * .52, w = d.w * .54, ox = d.h * .30, oz = -d.h * .26;
      plain(0x0c0914, .42);
      y -= .0004;
      const num f = y - .20;
      face(c.x + ch * l - sh * w + ox, f, c.z + sh * l + ch * w + oz, c.x - ch * l - sh * w + ox, f, c.z - sh * l + ch * w + oz, c.x - ch * l + sh * w + ox, f, c.z - sh * l - ch * w + oz, c.x + ch * l + sh * w + ox, f, c.z + sh * l - ch * w + oz);
    }
}
void drawBld(const Bld &b, num night) {
  const num h = lerpM(b.h, 2.6, b.cut), cx = (b.x0 + b.x1) * .5, cz = (b.z0 + b.z1) * .5, w = b.x1 - b.x0, d = b.z1 - b.z0;
  const int glow_ = b.seed % 5 == 0 ? 0xbfe0ff : 0xffd38a;
  const num on = night > .02 ? b.lit * night : .04, sd = fmod(b.seed * .0131, .9) + .01, g = b.h > 9 ? 3.6 : 0;
  for (int s = 0; s < 2; s++) {  // the two walls that face the camera
    const int c = lit(b.c, s ? .98 : .64);
    if (b.cut < .5 && b.h > 5) {
      kind(9 + sd, b.wx, b.wy, on);
      DC = glow_;
      DA = 1;
      tint(c, 1);
      if (s) face(b.x0, h, b.z1, b.x1, h, b.z1, b.x1, g, b.z1, b.x0, g, b.z1, w, h - g);
      else face(b.x1, h, b.z1, b.x1, h, b.z0, b.x1, g, b.z0, b.x1, g, b.z1, d, h - g);
    } else {
      plain(c);
      if (s) face(b.x0, h, b.z1, b.x1, h, b.z1, b.x1, g, b.z1, b.x0, g, b.z1);
      else face(b.x1, h, b.z1, b.x1, h, b.z0, b.x1, g, b.z0, b.x1, g, b.z1);
    }
    if (g > 0) {  // shops
      const num top = fmin(g, h);
      plain(lit(b.trim, s ? .80 : .55));
      if (s) face(b.x0, top, b.z1, b.x1, top, b.z1, b.x1, 0, b.z1, b.x0, 0, b.z1);
      else face(b.x1, top, b.z1, b.x1, top, b.z0, b.x1, 0, b.z0, b.x1, 0, b.z1);
      if (b.cut < .5) {
        kind(9 + sd * .7, 3.4, 3.4, .35 + .6 * night);
        DC = mix(0xffe0a0, 0xa8d8ff, hash(b.seed, s));
        tint(lit(b.trim, s ? .80 : .55), 1);
        if (s) face(b.x0 + .4, 3.2, b.z1 + .03, b.x1 - .4, 3.2, b.z1 + .03, b.x1 - .4, .3, b.z1 + .03, b.x0 + .4, .3, b.z1 + .03, w - .8, 3.4);
        else face(b.x1 + .03, 3.2, b.z1 - .4, b.x1 + .03, 3.2, b.z0 + .4, b.x1 + .03, .3, b.z0 + .4, b.x1 + .03, .3, b.z1 - .4, d - .8, 3.4);
      }
    }
  }
  if (b.cut < .5 && len(b.sign)) {  // an awning in stripes and the name over it
    const int c = hsv(hash(b.seed, 7), .62, .86);
    const int n = int(w / 1.1);
    for (int i = 0; i < n; i++) {
      plain(i & 1 ? 0xf6f1e6 : c);
      const num a = b.x0 + .3 + i * (w - .6) / n, e = b.x0 + .3 + (i + 1) * (w - .6) / n;
      face(a, 3.5, b.z1, e, 3.5, b.z1, e, 2.75, b.z1 + 1.35, a, 2.75, b.z1 + 1.35);
    }
    plain(0x1b1820);
    const num bw = fmin(w - .6, len(b.sign) * .92 + 1.2);
    face(cx - bw * .5, 5.2, b.z1 + .16, cx + bw * .5, 5.2, b.z1 + .16, cx + bw * .5, 3.7, b.z1 + .16, cx - bw * .5, 3.7, b.z1 + .16);
    // letters lie in the wall: each is set along x and stands in y
    const num z = fmin(1.15, (bw - .5) / tw(b.sign, 1));
    num x = cx - tw(b.sign, z) * .5;
    kind(1, SPREAD * z * camF * tS, .065 * z * camF * tS, 0);
    tint(mix(c, 0xfff0c0, .75), 1);
    for (int i = 0; i < len(b.sign); i++) {
      const GlyphAt &q = glyphs[glyphOf(ord(b.sign, i))];
      if (q.w > 0) {
        const num l = .08, r = q.adv + .08, up = .82, dn = .14, y0 = 4.05 + up * z, y1 = 4.05 - dn * z, xa = x - l * z, xb = x + r * z, zz = b.z1 + .2;
        const num u0 = (q.x + GX - l * EM) / AW, u1 = (q.x + GX + r * EM) / AW, v0 = (q.y + GY - up * EM) / ATLAS.h, v1 = (q.y + GY + dn * EM) / ATLAS.h;
        tri3(xa, y0, zz, xb, y0, zz, xb, y1, zz, u0, v0, u1, v0, u1, v1);
        tri3(xa, y0, zz, xb, y1, zz, xa, y1, zz, u0, v0, u1, v1, u0, v1);
      }
      x += q.adv * z;
    }
  }
  // the roof
  if (b.cut > .5) {
    plain(0x2a2630);
    flat3(b.x0, b.z0, b.x1, b.z1, h);
    plain(lit(b.c, 1.1));
    const num e = .35;
    flat3(b.x0, b.z0, b.x1, b.z0 + e, h + .02);
    flat3(b.x0, b.z1 - e, b.x1, b.z1, h + .02);
    flat3(b.x0, b.z0, b.x0 + e, b.z1, h + .02);
    flat3(b.x1 - e, b.z0, b.x1, b.z1, h + .02);
    return;
  }
  const int rc = mix(lit(b.c, .70), 0x77717a, .55);
  plain(lit(b.c, 1.12));
  flat3(b.x0, b.z0, b.x1, b.z1, h + .5);
  plain(rc);
  const num e = .5;
  flat3(b.x0 + e, b.z0 + e, b.x1 - e, b.z1 - e, h + .52);
  plain(lit(b.c, .98));
  face(b.x0, h + .5, b.z1, b.x1, h + .5, b.z1, b.x1, h, b.z1, b.x0, h, b.z1);
  plain(lit(b.c, .70));
  face(b.x1, h + .5, b.z1, b.x1, h + .5, b.z0, b.x1, h, b.z0, b.x1, h, b.z1);
  if (b.h < 5) return;
  if (b.top == 0 && w > 7) {  // a water tank on legs
    const num x = b.x0 + w * .34, z = b.z0 + d * .4;
    for (int s = 0; s < 4; s++) block3(x + (s & 1 ? .9 : -.9), z + (s > 1 ? .9 : -.9), 0, .2, .2, h + .5, h + 2.3, 0x4a4038);
    for (int s = 0; s < 8; s++) {
      const num a = TAU * s / 8 + .39, q = TAU * (s + 1) / 8 + .39;
      plain(lit(0x9a6a42, light(cos(a + .39), 0, sin(a + .39))));
      face(x + cos(a) * 1.4, h + 2.3, z + sin(a) * 1.4, x + cos(q) * 1.4, h + 2.3, z + sin(q) * 1.4, x + cos(q) * 1.3, h + 4.6, z + sin(q) * 1.3, x + cos(a) * 1.3, h + 4.6, z + sin(a) * 1.3);
      plain(lit(0x5c4636, light(cos(a) * .6, .7, sin(a) * .6)));
      tri3(x + cos(a) * 1.5, h + 4.6, z + sin(a) * 1.5, x + cos(q) * 1.5, h + 4.6, z + sin(q) * 1.5, x, h + 5.9, z, 1, 0, 1, 0, 1, 0);
    }
  } else if (b.top == 1) {
    block3(cx - w * .2, cz - d * .1, 0, 2.6, 2.0, h + .5, h + 1.8, 0xa9a7a4);
    block3(cx + w * .2, cz + d * .1, 0, 1.8, 1.8, h + .5, h + 1.5, 0x8f8d8c);
  } else if (b.top == 2) {
    block3(cx, cz - d * .2, 0, 3.2, 2.6, h + .5, h + 2.9, lit(b.c, .9));
    if (b.h > 30) block3(cx, cz, 0, .3, .3, h + 2.9, h + 11, 0xc8c4c0);
  } else {
    plain(0x6f9a48);
    flat3(b.x0 + 1.4, b.z0 + 1.4, cx, cz, h + .56);
  }
}
void miniWorld(num night) {
  for (int k = 0; k < len(skids); k++) {
    const Skid &s = skids[k];
    if (!shown(s.x0, s.z0, 2, 0)) continue;
    const num dx = s.x1 - s.x0, dz = s.z1 - s.z0, L = fmax(1e-4, hypot(dx, dz)), nx = -dz / L * .13, nz = dx / L * .13;
    plain(0x17141b, s.a * fmin(1, k / 60.0));
    face(s.x0 + nx, .02, s.z0 + nz, s.x1 + nx, .02, s.z1 + nz, s.x1 - nx, .02, s.z1 - nz, s.x0 - nx, .02, s.z0 - nz);
  }
  miniShadows(night);
  const num hx = -camD.x, hz = -camD.z, hl = hypot(hx, hz), ux = hx / hl, uz = hz / hl, slope = -camD.y / hl;
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      if (!shown((i + .5) * PX, (j + .5) * PZ, 46, 80)) continue;
      for (int k = bldAt[j * NX + i]; k < bldAt[j * NX + i + 1]; k++) {
        Bld &b = blds[k];
        // is it between the camera and the hero?
        num t0 = 0, t1 = b.h / slope;
        const num g = 1.6, ax = (b.x0 - g - M.x) / ux, bx = (b.x1 + g - M.x) / ux, az = (b.z0 - g - M.z) / uz, bz = (b.z1 + g - M.z) / uz;
        t0 = fmax(t0, fmax(fmin(ax, bx), fmin(az, bz)));
        t1 = fmin(t1, fmin(fmax(ax, bx), fmax(az, bz)));
        b.cut = damp(b.cut, t0 < t1 ? 1 : 0, 9, dtNow);
        if (b.cut < .01) b.cut = 0;
        if (b.cut > .99) b.cut = 1;
        drawBld(b, night);
      }
    }
  for (const Tree &t : trees) {
    if (!shown(t.x, t.z, 4, 6)) continue;
    block3(t.x, t.z, 0, .34, .34, .16, 2.3, 0x6a4a34);
    ball3(v3(t.x, 2.6 + t.r * .7, t.z), t.r, t.c, 8, .92);
    ball3(v3(t.x + t.r * .45, 3.2 + t.r, t.z - t.r * .2), t.r * .66, lit(t.c, 1.1), 6);
  }
  for (const Pt &h : hydrants)
    if (shown(h.x, h.z, 2, 1)) {
      block3(h.x, h.z, 0, .32, .32, .16, .84, 0xd8301e);
      block3(h.x, h.z, 0, .2, .62, .5, .66, 0xe8c020);
      block3(h.x, h.z, 0, .24, .24, .84, .98, 0xe8c020);
    }
  for (int i = 0; i <= NX; i++)
    for (int j = 0; j <= NZ; j++)
      for (int s = 0; s < 2; s++) {  // signals and lamps at two corners
        const num q = s ? 1 : -1, x = i * PX + 8.2 * q, z = j * PZ + 8.2 * q;
        if (!shown(x, z, 4, 7) || x < ISLE_X0 || x > ISLE_X1 || z < ISLE_Z0 || z > ISLE_Z1) continue;
        block3(x, z, 0, .2, .2, .1, 6.4, 0x3d4a44);
        block3(x - q * 1.5, z, 0, 3.2, .16, 6.2, 6.4, 0x3d4a44);
        block3(x - q * 2.9, z, 0, .7, .4, 6.0, 6.22, night > .3 ? 0xfff0c0 : 0x8a8f8a);
        const int g = lightFor(i, j, s > 0);
        block3(x, z - q * .3, 0, .4, .4, 3.7, 4.9, 0xd8a818);
        block3(x, z - q * .3, 0, .46, .3, 3.76 + (2 - g) * .38, 4.08 + (2 - g) * .38, g == 2 ? 0x40e070 : g == 1 ? 0xffc030 : 0xff3a24);
      }
  for (const Car &c : cars) {
    if (!shown(c.x, c.z, 7, 4)) continue;
    drawCarAt(c.x, c.z, c.yaw, c.kind, c.st == CS_WRECK ? 0x2a2628 : c.hp < CARS[c.kind].hp * .4 ? lit(c.c, .75) : c.c, night, c.st == CS_COP);
  }
  for (const Ped &p : peds)
    if (p.st != 9 && shown(p.x, p.z, 2, 2)) drawPerson(p.x, p.y + .16, p.z, p.yaw, p.ph, p.st == 1 ? 5 : p.sp, p.c1, p.c2, p.skin, p.st == 2);
  if (!M.inCar) drawPerson(M.x, .1, M.z, M.yaw, M.ph, M.sp, 0xf7b51c, 0x2a3450, 0xc89878, false, 0xe8412c);
  for (const Cone3 &c : cones) coneAt(c.x, c.y, c.z, c.spin);
  // Who has work
  if (M.job < 0 && !M.race && M.done < JOB_N) {
    const int w = JOBS[M.done].who;
    drawPerson(jobX(M.done), .16, jobZ(M.done), PI * .3, M.t * .6, .3, WHO_C[w], 0x2a2c38, WHO_SKIN[w], false, w == 1 || w == 0 ? 0xf2b21a : -1);
  }
}
void ringAt(num x, num z, num r, int c, num t) {  // a mark on the ground with a light over it
  const int n = 26;
  for (int i = 0; i < n; i++) {
    const num a = TAU * i / n, b = TAU * (i + 1) / n, h = 4.5;
    kind(0, 0, 0, 0);
    tint(c, .55);
    tri3(x + cos(a) * r, .2, z + sin(a) * r, x + cos(b) * r, .2, z + sin(b) * r, x + cos(b) * r, h, z + sin(b) * r, 1, 0, 1, 0, 0, 0);
    tri3(x + cos(a) * r, .2, z + sin(a) * r, x + cos(b) * r, h, z + sin(b) * r, x + cos(a) * r, h, z + sin(a) * r, 1, 0, 0, 0, 0, 0);
  }
  const num y = 6.4 + sin(t * 4) * .4;
  block3(x, z, t * 2, 1.3, 1.3, y, y + 1.6, c, 1, 1);
  block3(x, z, t * 2, .02, .02, y - 1.3, y, c, 65, 65);
}
num mapU(num x) { return 590 + (x - ISLE_X0) / (ISLE_X1 - ISLE_X0) * 114; }
num mapV(num z) { return 58 + (z - ISLE_Z0) / (ISLE_Z1 - ISLE_Z0) * 74; }
void miniHud() {
  // where: a small map
  rr(582, 50, 130, 90, 12, 0x100e16, .78);
  for (int j = 0; j < NZ; j++)
    for (int i = 0; i < NX; i++) {
      const int k = planAt(i, j);
      rr(mapU(i * PX + 8), mapV(j * PZ + 8), 48 * .19, 36 * .19, 1.5, k == BK_PARKLAND ? 0x5d8a44 : k == BK_SPRAY ? 0x35c9c2 : k == BK_CLINIC ? 0xf6f1e6 : k == BK_COPS ? 0x3f7dff : k == BK_LOT ? 0xe8781c : 0x5a5664);
    }
  for (const Pt &g : gates) disc(mapU(g.x), mapV(g.z), 3, PINE);
  if (M.job < 0 && !M.race && M.done < JOB_N) disc(mapU(jobX(M.done)), mapV(jobZ(M.done)), 3.6, WHO_C[JOBS[M.done].who]);
  if (M.special >= 0) {
    const int k = carById(M.special);
    if (k >= 0) disc(mapU(cars[k].x), mapV(cars[k].z), 3.6, ROSE);
  }
  if (M.job == 1 && M.stage == 1) disc(mapU(jobX(1)), mapV(jobZ(1)), 3.6, PINE);
  for (const Car &c : cars)
    if (c.st == CS_COP) disc(mapU(c.x), mapV(c.z), 2.6, fmod(M.t * 3, 1) < .5 ? 0xff4030 : 0x5090ff);
  const num mx = mapU(M.x), my = mapV(M.z);
  tri(mx + cos(M.yaw) * 6, my + sin(M.yaw) * 6, mx + cos(M.yaw + 2.5) * 5, my + sin(M.yaw + 2.5) * 5, mx + cos(M.yaw - 2.5) * 5, my + sin(M.yaw - 2.5) * 5, WHITE);
  edge(582, 50, 130, 90, 12, 1, WHITE, .2);
  // money, health, trouble
  txt("$" + str(M.cash), 22, 70, 30, 14, BLACK, -1, .5, 0, 3);
  txt("$" + str(M.cash), 22, 68, 30, 14, 0x8fe08a);
  rr(22, 90, 130, 9, 4.5, BLACK, .5);
  rr(22, 90, fmax(6, 130 * sat(M.hp / 100)), 9, 4.5, M.hp > 35 ? ROSE : STOP);
  for (int i = 0; i < 5; i++) {  // cones, not stars
    const num x = 34 + i * 25, on = sat(M.heat - i);
    const bool lit_ = on > 0 && (M.seen < 5 || fmod(M.t * 3, 1) < .5);
    tri(x, 107, x - 9, 128, x + 9, 128, lit_ ? 0xff7a20 : BLACK, lit_ ? 1 : .35);
    ln(x - 10, 129, x + 10, 129, 3.4, lit_ ? 0xff7a20 : BLACK, lit_ ? 1 : .35);
    if (lit_) ln(x - 4.6, 119, x + 4.6, 119, 3, PAPER);
  }
  if (!M.inCar) {
    tri(166, 109, 159, 126, 173, 126, 0xff7a20);
    ln(158, 127, 174, 127, 3, 0xff7a20);
    txt("\204" + str(M.cones), 198, 118, 16, 12, 0xffb070, 0);
  } else {
    const num v = M.sp * 2.8;
    txt(str(int(v)), 190, 68, 26, 13, PAPER, 1);
    txt("mph", 195, 71, 13, 11, MUTE);
    rr(162, 90, 60, 9, 4.5, BLACK, .5);
    const Car &c = cars[M.car];
    rr(162, 90, fmax(5, 60 * sat(c.hp / CARS[c.kind].hp)), 9, 4.5, 0x7fb8ff);
  }
  // the job
  if (M.job >= 0 || M.race) {
    const Str g = M.race ? "Strip race: " + str(len(gates)) + " gates left" : M.job == 1 && M.stage == 1 ? (M.heat >= 1 ? Str("Lose the police") : Str("Take the cab to Murray")) : JOBS[M.job].goal;
    const num w = tw(g, 16) + 34;
    rr(360 - w * .5, 50, w, 32, 16, 0x100e16, .80);
    txt(g, 360, 66, 16, 11.5, PINE, 0);
    if (M.race || JOBS[M.job].time > 0) txt(M.race ? fix(M.jobT, 1) : str(int(ceil(M.jobT))), 360, 106, 34, 13, !M.race && M.jobT < 10 ? 0xff6a4a : PAPER, 0);
    if (M.job == 4) {
      rr(280, 128, 160, 8, 4, BLACK, .5);
      rr(280, 128, fmax(6, 160 * sat(M.score / 2600)), 8, 4, PINE);
    }
    if (M.job == 3 && M.special >= 0) {
      const int k = carById(M.special);
      if (k >= 0) txt("Mother's mood " + str(int(sat((cars[k].hp / CARS[2].hp - .55) / .45) * 100)) + "%", 360, 136, 15, 11, PAPER, 0);
    }
  } else if (M.done < JOB_N && M.t < 25 && M.bigT <= 0) {
    rr(196, 50, 328, 32, 16, 0x100e16, .72);
    txt("Follow the arrow to " + WHO[JOBS[M.done].who], 360, 66, 16, 11, PAPER, 0);
  }
  if (M.busted > .2) {
    rr(260, 380, 200, 40, 20, STOP, .85);
    txt("HANDS UP", 360, 400, 20, 14, WHITE, 0);
    arc(360, 460, 20, 5, -PI * .5, -PI * .5 + TAU * sat(M.busted / 2.1), WHITE);
  }
  if (M.bigT > 0) {
    const num a = fmin(1, fmin(M.bigT * 2, (3.2 - M.bigT) * 5)), k = 1 + .25 * (1 - easeOut((3.2 - M.bigT) * 4));
    txt(M.big, 360, 246, 58 * k, 15, BLACK, 0, .55 * a, .01, 12);
    txt(M.big, 360, 242, 58 * k, 15, PINE, 0, a, .01);
    txt(M.big2, 360, 292, 22, 12, BLACK, 0, .6 * a, 0, 5);
    txt(M.big2, 360, 291, 22, 12, PAPER, 0, a);
  }
  if (M.msgT > 0) {
    const num a = fmin(1, M.msgT * 2);
    txt(M.msg, 360, 170, 19, 12, BLACK, 0, .7 * a, 0, 5);
    txt(M.msg, 360, 169, 19, 12, PAPER, 0, a);
  }
  if (len(lines)) {
    const Line &l = lines[0];
    const num y = 598 - (M.inCar ? 0 : 0);
    rr(150, y, 420, 88, 18, 0x100e16, .86);
    edge(150, y, 420, 88, 18, 1.2, WHO_C[l.who], .8);
    disc(196, y + 44, 30, WHO_C[l.who]);
    disc(196, y + 40, 16, WHO_SKIN[l.who]);
    rr(181, y + 56, 30, 17, 9, lit(WHO_C[l.who], .7));
    if (l.who < 2) rr(179, y + 22, 34, 10, 5, 0xf2b21a);
    else if (l.who != W_LOTT) rr(180, y + 23, 32, 11, 6, l.who == 3 ? 0xc8482a : l.who == 4 ? 0x3a2c24 : 0x1a1210);
    disc(190, y + 41, 2, INK);
    disc(202, y + 41, 2, INK);
    txt(WHO[l.who], 238, y + 18, 14, 14, WHO_C[l.who]);
    para(l.s, 238, y + 28, 15.5, 10, PAPER, 318, 19);
    if (tap(150, y, 420, 88)) M.lineT = 0;
  }
}
void miniTouch() {
  const num cx = 98, cy = 716, R = 62;
  num kx = 0, ky = 0;
  if (held(0, 560, 230, 260)) {
    kx = clamp((P.x - cx) / R, -1.2, 1.2);
    ky = clamp((P.y - cy) / R, -1.2, 1.2);
    const num m = hypot(kx, ky);
    if (m > 1) {
      kx /= m;
      ky /= m;
    }
    S.grab = 1;
  }
  M.stickX = kx;
  M.stickY = ky;
  ring(cx, cy, R, 3, WHITE, .28);
  disc(cx, cy, R, BLACK, .16);
  disc(cx + kx * R * .7, cy + ky * R * .7, 28, WHITE, held(0, 560, 230, 260) ? .55 : .32);
  const Str a = M.inCar ? "SLIDE" : "THROW", b = M.inCar ? "OUT" : "CAR", c = M.inCar ? "HORN" : "RUN";
  const bool ha = held(576, 660, 124, 124), any = M.inCar || nearCar(4.6) >= 0;
  disc(640, 724, 54, ha ? PINE : BLACK, ha ? .85 : .34);
  ring(640, 724, 54, 3, WHITE, .4);
  txt(a, 640, 724, 17, 14, ha ? INK : PAPER, 0);
  disc(530, 760, 36, BLACK, .34);
  ring(530, 760, 36, 3, any ? PINE : WHITE, any ? 1 : .22);
  txt(b, 530, 760, 14, 14, any ? PINE : PAPER, 0, any ? 1 : .5);
  disc(668, 622, 32, BLACK, .34);
  ring(668, 622, 32, 3, WHITE, .3);
  txt(c, 668, 622, 13, 13, PAPER, 0);
  if (M.inCar) {
    if (ha != M.touch) keyOn[KEY_A] = ha;
    M.touch = ha;
  } else {
    if (M.touch) {
      keyOn[KEY_A] = false;
      M.touch = false;
    }
    if (struck(576, 660, 124, 124)) throwCone();
  }
  if (struck(490, 720, 80, 80)) M.enterT = 1;
  if (struck(632, 586, 76, 74) && M.inCar) blip(BL_HORN);
}
void miniDraw() {
  if (!M.made) miniMake();
  const num night = nightNow(), dusk = exp(-pow((M.day - .76) / .05, 2)) + exp(-pow((M.day - .24) / .05, 2));
  rr(0, 0, 720, 840, 0, 0x17405e);
  clip(0, 0, 720, 840);
  camFlat = true;
  camF = M.zoom;
  camCX = 360 + sin(M.t * 61) * M.shake * 7;
  camCY = 420 + cos(M.t * 53) * M.shake * 7;
  camFar = 1024;  // the far corners of the sea have to fit, or its depth would tilt
  look(v3(M.camX + 100, 118, M.camZ + 100), v3(M.camX, 0, M.camZ), v3(0, 1, 0));
  depthMode(true, true);
  miniGround(night);
  miniWorld(night);
  for (const Puff &p : puffs)
    if (p.kind == 1) block3(p.x, p.z, p.t * 9, p.r, p.r, p.y, p.y + p.r, p.c);
  if (M.job < 0 && !M.race && M.done < JOB_N) ringAt(jobX(M.done), jobZ(M.done), 2.6, WHO_C[JOBS[M.done].who], M.t);
  for (int i = 0; i < len(gates); i++)
    if (i == 0 || M.job == 2) ringAt(gates[i].x, gates[i].z, M.race || M.job == 3 ? 7 : 4, PINE, M.t);
  if (M.job == 1 && M.stage == 1) ringAt(jobX(1), jobZ(1), 6, PINE, M.t);
  if (M.special >= 0) {
    const int k = carById(M.special);
    if (k >= 0 && !(M.inCar && M.car == k)) ringAt(cars[k].x, cars[k].z, 4, ROSE, M.t);
  }
  depthMode(false, false);
  // evening, then lights
  if (dusk > .02) grad(0, 0, 720, 840, 0, 0xff7a3a, 0x7a2f8f, .20 * sat(dusk));
  if (night > .01) rr(0, 0, 720, 840, 0, 0x0a0f38, .50 * night);
  for (const Puff &p : puffs) {
    if (p.kind == 1) continue;
    toScreen(p.x, p.y, p.z);
    const num k = p.t / p.life, r = p.r * camF * (1 + k * 1.8);
    glow((sX - tX) / tS, (sY - tY) / tS, r * 1.5, p.kind == 2 ? mix(0xfff0a0, p.c, k * 2) : p.c, (p.kind == 2 ? .95 : .55) * (1 - k), p.kind == 2 ? 1.2 : 1);
  }
  if (night > .05) {
    for (int i = 0; i <= NX; i++)
      for (int j = 0; j <= NZ; j++)
        for (int s = 0; s < 2; s++) {
          const num q = s ? 1 : -1, x = i * PX + 8.2 * q - q * 2.9, z = j * PZ + 8.2 * q;
          if (!shown(x, z, 12, 7)) continue;
          toScreen(x, .2, z);
          glow((sX - tX) / tS, (sY - tY) / tS, 7.5 * camF, 0xffd08a, .42 * night, 1.6);
          toScreen(x, 6.1, z);
          glow((sX - tX) / tS, (sY - tY) / tS, 1.6 * camF, 0xfff2cc, .9 * night, 1.4);
        }
    for (const Car &c : cars) {
      if (c.st == CS_WRECK || c.st == CS_PARKED || !shown(c.x, c.z, 14, 3)) continue;
      const num ch = cos(c.yaw), sh = sin(c.yaw), l = CARS[c.kind].l * .5;
      for (int k = 0; k < 3; k++) {
        toScreen(c.x + ch * (l + 2 + k * 3), .1, c.z + sh * (l + 2 + k * 3));
        glow((sX - tX) / tS, (sY - tY) / tS, (1.8 + k * .8) * camF, 0xfff0c8, (.44 - k * .11) * night, 1.5);
      }
      toScreen(c.x - ch * l, .7, c.z - sh * l);
      glow((sX - tX) / tS, (sY - tY) / tS, 1.5 * camF, 0xff3020, .6 * night, 1.6);
    }
  }
  for (const Car &c : cars)
    if (c.st == CS_COP && shown(c.x, c.z, 10, 3)) {
      const bool f = fmod(M.t * 5, 1) < .5;
      toScreen(c.x, 1.6, c.z);
      glow((sX - tX) / tS, (sY - tY) / tS, 5 * camF, f ? 0xff3020 : 0x4080ff, .35 + .3 * night, 1.6);
    }
  // an arrow at the hero's feet, towards the work
  num gx = 0, gz = 0;
  bool go = false;
  if (len(gates)) {
    num best = 1e9;
    for (int i = 0; i < len(gates); i++) {
      const num d = hypot(gates[i].x - M.x, gates[i].z - M.z);
      if ((i == 0 || M.job == 2) && d < best) {
        best = d;
        gx = gates[i].x;
        gz = gates[i].z;
        go = true;
      }
    }
  } else if (M.special >= 0 && !(M.inCar && cars[M.car].id == M.special)) {
    const int k = carById(M.special);
    if (k >= 0) {
      gx = cars[k].x;
      gz = cars[k].z;
      go = true;
    }
  } else if (M.job == 1 || (M.job < 0 && M.done < JOB_N)) {
    const int n = M.job == 1 ? 1 : M.done;
    gx = jobX(n);
    gz = jobZ(n);
    go = true;
  }
  if (go && hypot(gx - M.x, gz - M.z) > 9) {
    const num a = atan2(gz - M.z, gx - M.x), r = M.inCar ? 5.2 : 2.6, k = M.inCar ? 1.3 : .8;
    num px[3], py[3];
    for (int i = 0; i < 3; i++) {
      const num q = a + (i == 0 ? 0 : i == 1 ? 2.5 : -2.5);
      toScreen(M.x + cos(a) * r + cos(q) * k, .3, M.z + sin(a) * r + sin(q) * k);
      px[i] = (sX - tX) / tS;
      py[i] = (sY - tY) / tS;
    }
    for (int i = 0; i < 3; i++) ln(px[i], py[i], px[(i + 1) % 3], py[(i + 1) % 3], 5, INK, .7);
    tri(px[0], py[0], px[1], py[1], px[2], py[2], PINE);
    for (int i = 0; i < 3; i++) ln(px[i], py[i], px[(i + 1) % 3], py[(i + 1) % 3], 2, PINE);
  }
  if (M.hurtT > .3) edge(0, 0, 720, 840, 0, 26, STOP, (M.hurtT - .3) * .9);
  if (M.fade > 0) rr(0, 0, 720, 840, 0, BLACK, M.fade);
  grad(0, 0, 720, 150, 0, BLACK, BLACK, .10);
  miniHud();
  miniTouch();
}
bool miniGive(Item &it) {
  num sum = 0;
  for (int i = 0; i < 16; i++) {
    it.loop[i] = M.rec[i];
    sum += M.rec[i];
  }
  it.kind = IT_RUN;
  it.tint = 0xff7a4a;
  it.a = M.cash;
  it.name = M.sp > 0 && M.inCar ? CARS[cars[M.car].kind].name + " run" : Str("Last 20 seconds");
  return sum > 1.2;
}
Str miniTake(const Item &it) {
  if (!M.made) miniMake();
  if (M.job >= 0) return "Finish the job first";
  gates.clear();
  int i = int(clamp(floor(M.x / PX + .5), 0, NX)), j = int(clamp(floor(M.z / PZ + .5), 0, NZ)), d = 0;
  for (int k = 0; k < 8; k++) {
    const num v = (it.loop[k * 2] + it.loop[k * 2 + 1]) * .5;
    d = (d + (v > .62 ? 1 : v < .34 ? 3 : 0)) % 4;
    const int n = v > .5 ? 2 : 1;
    for (int q = 0; q < 4; q++) {  // the first way that stays on the island
      const int e = (d + q) % 4;
      if (nodeOk(i + int(DXS[e]) * n, j + int(DZS[e]) * n)) {
        d = e;
        break;
      }
    }
    i = int(clamp(i + DXS[d] * n, 0, NX));
    j = int(clamp(j + DZS[d] * n, 0, NZ));
    addGate(i, j, 0, 0);
  }
  M.race = 1;
  M.jobT = 0;
  miniBig("STRIP RACE", "drawn by " + it.name);
  return "A race from " + it.name;
}
// ============================================================================
//  SNAKE CUBED: a garden on all six sides of a cube. Walk off an edge and you
//  are on the next side, and the world turns with you. Steering follows the
//  picture: up is up, wherever you are.
// ============================================================================
const int SN = 9;  // cells along an edge
