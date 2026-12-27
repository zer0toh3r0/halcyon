struct Snap {
  Shot s;
  int look = 0;
};
struct Lens {
  num zoom = 1, flash = 0, ask = 0, busy = 0, t = 0, kick = 0;
  int look = 0, view = 0, at = 0, state = 1;  // view 0 finder 1 gallery 2 one picture
  bool grid = true, sure = false;
  Str why;
};
Lens L;
Vec<Snap> shots;
Scroll shotRoll;
const Str LOOKS[] = {"Plain", "Mono", "Dusk", "2087", "Neon"};

int freeSlot() {
  for (int i = 0; i < PHOTOS; i++) {
    bool used = false;
    for (const Snap &s : shots)
      if (s.s.slot == i) used = true;
    if (!used) return i;
  }
  return -1;
}
void addShot(const Shot &s, int how) {
  for (int i = 0; i < len(shots); i++)
    if (shots[i].s.slot == s.slot) {
      cut(shots, i);
      break;
    }
  Snap q;
  q.s = cp(s);
  q.look = how;
  shots.push_back(q);
}
void shoot() {
  if (L.busy > 0 || L.state == 0) return;
  const int k = freeSlot();
  if (k < 0) {
    say("Twelve pictures is all there is room for. Delete one first");
    blip(BL_FAIL, .6);
    return;
  }
  H->camShoot(k);
  L.busy = 4;
  L.flash = 1;
  L.kick = 1;
  blip(BL_SHUTTER);
}
void camPoll() {
  Shot s;
  while (H->camDone(s)) {
    L.busy = 0;
    L.why = H->storage();
    if (!s.ok) {
      say("That picture did not come out");
      continue;
    }
    addShot(s, L.look);
    say(s.saved ? "Saved" + (len(s.where) ? ": " + ascii(s.where) : Str("")) : "Kept for now only: " + (len(L.why) ? ascii(L.why) : Str("it could not be saved")));
  }
}
void camTick(num dt) {
  L.t += dt;
  L.flash = fmax(0, L.flash - dt * 4.5);
  L.kick = damp(L.kick, 0, 9, dt);
  L.busy = fmax(0, L.busy - dt);
  L.ask -= dt;
  if (L.ask <= 0) {
    L.ask = .5;
    L.state = H->camState();
    L.why = H->storage();
  }
  camPoll();
  if (L.view == 0) {
    if (hasKey(KEY_A) || hasKey(KEY_ENTER)) shoot();
    const num kx = (keyOn[KEY_RIGHT] ? 1 : 0) - (keyOn[KEY_LEFT] ? 1 : 0), ky = (keyOn[KEY_DOWN] ? 1 : 0) - (keyOn[KEY_UP] ? 1 : 0);
    if (kx != 0 || ky != 0) H->camAim(kx * 55 * dt / L.zoom, ky * 40 * dt / L.zoom, L.zoom);
  } else if (L.view > 0) {
    if (hasKey(KEY_BACK)) L.view--;
    if (L.view == 2 && hasKey(KEY_RIGHT)) L.at = imin(len(shots) - 1, L.at + 1);
    if (L.view == 2 && hasKey(KEY_LEFT)) L.at = imax(0, L.at - 1);
  }
}
void warnBar(num y) {  // pictures that will be lost are never a secret
  if (!len(L.why)) return;
  const Str s = "TEMPORARY PICTURES: they will be gone after a restart. " + ascii(L.why);
  const Vec<Str> l = wrapTxt(s, 15, 620);
  const num h = 14 + len(l) * 20;
  rr(24, y, 672, h, 12, 0xffc23c, .96);
  txt("!", 46, y + h * .5, 22, 16, INK, 0);
  for (int i = 0; i < len(l); i++) txt(l[i], 66, y + 17 + i * 20, 15, 12, INK);
}
void camDraw() {
  rr(0, 0, 720, 840, 0, 0x08080b);
  const num asp = H->camAspect();
  if (L.view == 0) {
    const num x = 0, y = 44, w = 720, h = 600;
    if (L.state == 0) {
      txt("Waking the camera", 360, 330, 20, 11, MUTE, 0);
      arc(360, 380, 16, 4, S.t * 5, S.t * 5 + 4, PINE);
    } else
      cover(TX_CAM, x, y, w, h, 0, asp, 1, L.look, 1);
    if (L.grid && L.state != 0)
      for (int i = 1; i < 3; i++) {
        ln(x + w * i / 3, y, x + w * i / 3, y + h, 1, WHITE, .26);
        ln(x, y + h * i / 3, x + w, y + h * i / 3, 1, WHITE, .26);
      }
    const num c = 44 - 8 * L.kick;  // brackets
    for (int i = 0; i < 4; i++) {
      const num cx = 360 + (i & 1 ? c : -c), cy = 344 + (i > 1 ? c : -c), dx = i & 1 ? -14 : 14, dy = i > 1 ? -14 : 14;
      ln(cx, cy, cx + dx, cy, 2.4, PINE, .9);
      ln(cx, cy, cx, cy + dy, 2.4, PINE, .9);
    }
    if (held(x, y, w, h - 60)) H->camAim(-P.dx * .11 / L.zoom, -P.dy * .11 / L.zoom, L.zoom);
    if (wheelY != 0 && uiOn) {
      L.zoom = clamp(L.zoom * exp(-wheelY * .0018), 1, 8);
      H->camAim(0, 0, L.zoom);
      wheelY = 0;
    }
    rr(20, 58, 88, 32, 16, BLACK, .55);
    disc(40, 74, 5, fmod(S.t, 1) < .6 ? STOP : 0x6a2018);
    txt("LIVE", 54, 74, 14, 13, PAPER);
    if (chip(622, 58, 78, 32, "Grid", L.grid)) L.grid = !L.grid;
    if (L.state == 2 || L.state == 3) {
      rr(120, 58, 480, 32, 16, 0x5a1a14, .94);
      txt(L.state == 2 ? "Camera permission refused. This is the street cam" : "No camera found. This is the street cam", 360, 74, 15, 11, PAPER, 0);
    }
    warnBar(100);
    // zoom
    rr(236, 596, 248, 34, 17, BLACK, .55);
    const Str zs = fix(L.zoom, 1) + "\204";
    txt(zs, 262, 613, 14, 12, PINE, 0);
    const num z0 = log(L.zoom) / log(8), z1 = slider(z0, 300, 613, 164, PINE);
    if (fabs(z1 - z0) > .001) {
      L.zoom = exp(z1 * log(8));
      H->camAim(0, 0, L.zoom);
    }
    for (int i = 0; i < 5; i++)
      if (chip(54 + i * 124, 656, 114, 32, LOOKS[i], L.look == i)) L.look = i;
    // shutter, gallery, count
    const bool d = held(306, 698, 108, 108);
    ring(360, 752, 45, 5, PAPER);
    disc(360, 752, d ? 33 : 37, L.busy > 0 ? MUTE : PAPER);
    pineapple(360, 750, 40, 0xe9e2d2, 0xd8cfba, 0xd8cfba);
    if (tap(300, 696, 120, 112)) shoot();
    rr(60, 716, 72, 72, 16, WHITE, .10);
    if (len(shots)) {
      const Snap &q = last(shots);
      cover(TX_PHOTO + q.s.slot, 60, 716, 72, 72, 16, asp, 1, q.look);
    }
    edge(60, 716, 72, 72, 16, 2, WHITE, .5);
    if (tap(50, 706, 92, 92)) {
      L.view = 1;
      blip(BL_OPEN);
    }
    txt(str(len(shots)) + "/" + str(PHOTOS), 624, 742, 22, 11, PAPER, 0);
    txt(len(L.why) ? "TEMPORARY" : "SAVED", 624, 768, 13, 13, len(L.why) ? 0xffc23c : LEAF, 0);
    if (L.flash > 0) rr(0, 44, 720, 600, 0, WHITE, L.flash * .85);
    return;
  }
  if (L.view == 1) {
    txt("Pictures", 34, 82, 32, 12, PAPER);
    if (button(588, 62, 104, 40, "Camera", 0x2f2c38, PAPER, 16, 20)) L.view = 0;
    warnBar(116);
    const num y0 = len(L.why) ? 190 : 124;
    if (!len(shots)) {
      txt("Nothing here yet", 360, 420, 22, 11, MUTE, 0);
      return;
    }
    const num rows = ceil(len(shots) / 3.0), tot = rows * 226 + 10;
    const num height = 806 - y0;
    scroll(shotRoll, 0, y0, 720, height, tot);
    clip(0, y0, 720, height);
    const bool inGallery = gestureInside(0, y0, 720, height);
    for (int i = 0; i < len(shots); i++) {
      const int k = len(shots) - 1 - i;
      const Snap &q = shots[k];
      const num x = 24 + (i % 3) * 228, y = y0 + 4 + idiv(i, 3) * 226 - shotRoll.y;
      cover(TX_PHOTO + q.s.slot, x, y, 216, 216, 18, asp, 1, q.look);
      if (!q.s.saved) {
        rr(x + 8, y + 184, 104, 24, 12, 0xffc23c);
        txt("TEMPORARY", x + 60, y + 196, 12, 14, INK, 0);
      }
      if (inGallery && tap(x, y, 216, 216)) {
        L.view = 2;
        L.at = k;
        L.sure = false;
        blip(BL_TAP);
      }
    }
    unclip();
    return;
  }
  if (!len(shots)) {
    L.view = 1;
    return;
  }
  L.at = int(clamp(L.at, 0, len(shots) - 1));
  Snap &q = shots[L.at];
  const num pw = asp > 720 / 540.0 ? 720 : 540 * asp, ph = pw / asp;
  image(TX_PHOTO + q.s.slot, 360 - pw * .5, 330 - ph * .5, pw, ph, 6, 0, 0, 1, 1, q.look);
  if (P.up && P.drag && within(P.sx, P.sy, 0, 60, 720, 540) && fabs(P.x - P.sx) > 60) {
    L.at = int(clamp(L.at + (P.x < P.sx ? 1 : -1), 0, len(shots) - 1));
    P.up = false;
  }
  txt(len(q.s.where) ? ascii(q.s.where) : Str("Somewhere in the city"), 34, 632, 20, 12, PAPER);
  txt(len(q.s.when) ? ascii(q.s.when) : Str(""), 34, 658, 15, 10, MUTE);
  txt(q.s.saved ? "Saved on this machine" : "TEMPORARY: gone after a restart", 686, 632, 15, 12, q.s.saved ? LEAF : 0xffc23c, 1);
  for (int i = 0; i < 5; i++)
    if (chip(54 + i * 124, 686, 114, 34, LOOKS[i], q.look == i)) q.look = i;
  if (button(34, 744, 130, 48, "All", 0x2f2c38, PAPER, 17, 24)) L.view = 1;
  if (button(196, 744, 328, 48, "Put on The Strip", PINE, INK, 17, 24)) {
    Item it;
    if (camGive(it)) {
      putOnStrip(it);
      say("On The Strip: " + it.name);
    }
  }
  if (button(556, 744, 130, 48, L.sure ? "Sure?" : "Delete", L.sure ? STOP : 0x2f2c38, PAPER, 17, 24)) {
    if (L.sure) {
      H->photoDrop(q.s.slot);
      cut(shots, L.at);
      L.sure = false;
      if (!len(shots)) L.view = 1;
    } else
      L.sure = true;
  }
}
bool camGive(Item &it) {
  if (!len(shots)) return false;
  const Snap &q = L.view == 2 ? shots[int(clamp(L.at, 0, len(shots) - 1))] : last(shots);
  it.kind = IT_PHOTO;
  it.tint = mix(q.s.tint, WHITE, .35);
  it.a = q.s.slot;
  it.name = len(q.s.where) ? ascii(q.s.where) : "Picture " + str(q.s.slot + 1);
  num lo = 1, hi = 0;
  for (int i = 0; i < 16; i++) {
    lo = fmin(lo, q.s.loop[i]);
    hi = fmax(hi, q.s.loop[i]);
  }
  for (int i = 0; i < 16; i++) it.loop[i] = .06 + .94 * (q.s.loop[i] - lo) / fmax(.02, hi - lo);
  return true;
}
// ============================================================================
//  OOrwell Maps: the real streets, from the host. World metres, x east, z south.
// ============================================================================
