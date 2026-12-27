struct Turn {
  num at = 0;  // metres along the way
  int kind = 0;  // -1 left 0 on 1 right 2 there
  Str road;
};
struct Atlas_ {
  bool loaded = false, follow = true, going = false, search = false, headUp = false, have = false, panFromMap = false;
  num x = 0, z = 0, k = .9, a = 0, ask = 0, tox = 0, toz = 0, total = 0, done = 0, dt = 0, pinT = 0;
  int cat = -1, leg = 0, pressLayout = 0;
  Str toName, query;
  Fix me;
};
Atlas_ G;
City CT;
Vec<Vec<num>> areaTri;  // corners of triangles, x z
Vec<num> areaBox, wayBox;
Vec<Pt> route_;
Vec<Turn> turns;
Scroll placeRoll;
const int AREA_C[] = {0xa9d6ee, 0xc6e6b2, 0xe7e3da, 0xf3dcb8, 0xefece4};
const Str SPOT_KIND[] = {"Sight", "Place", "Hospital", "Police"};
const int SPOT_C[] = {0xe8412c, 0x7a5cff, 0xe0406a, 0x2f6fe8};

num area2(const Vec<Pt> &p) {
  num s = 0;
  for (int i = 0; i < len(p); i++) {
    const Pt &a = p[i];
    const Pt &b = p[(i + 1) % len(p)];
    s += a.x * b.z - b.x * a.z;
  }
  return s;
}
Vec<num> earcut(const Vec<Pt> &p) {
  Vec<num> out;
  Vec<int> v;
  const int n = len(p);
  const bool ccw = area2(p) > 0;
  for (int i = 0; i < n; i++) v.push_back(ccw ? i : n - 1 - i);
  int guard = 0;
  while (len(v) > 2 && guard < 4000) {
    bool cutOne = false;
    for (int i = 0; i < len(v); i++) {
      guard++;
      const Pt &a = p[v[(i + len(v) - 1) % len(v)]];
      const Pt &b = p[v[i]];
      const Pt &c = p[v[(i + 1) % len(v)]];
      if ((b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z) <= 1e-9 && len(v) > 3) {
        if (fabs((b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z)) > 1e-9) continue;
        cut(v, i);  // three in a line
        cutOne = true;
        break;
      }
      bool ear = true;
      for (int j = 0; j < len(v) && ear; j++) {
        const Pt &q = p[v[j]];
        if ((q.x == a.x && q.z == a.z) || (q.x == b.x && q.z == b.z) || (q.x == c.x && q.z == c.z)) continue;
        const num d0 = (b.x - a.x) * (q.z - a.z) - (q.x - a.x) * (b.z - a.z), d1 = (c.x - b.x) * (q.z - b.z) - (q.x - b.x) * (c.z - b.z), d2 = (a.x - c.x) * (q.z - c.z) - (q.x - c.x) * (a.z - c.z);
        if (d0 >= 0 && d1 >= 0 && d2 >= 0) ear = false;
      }
      if (!ear) continue;
      const num t[] = {a.x, a.z, b.x, b.z, c.x, c.z};
      for (int j = 0; j < 6; j++) out.push_back(t[j]);
      cut(v, i);
      cutOne = true;
      break;
    }
    if (!cutOne) break;
  }
  return out;
}
void boxOf(const Vec<Pt> &p, Vec<num> &out, num grow) {
  num a = 1e9, b = 1e9, c = -1e9, d = -1e9;
  for (const Pt &q : p) {
    a = fmin(a, q.x);
    b = fmin(b, q.z);
    c = fmax(c, q.x);
    d = fmax(d, q.z);
  }
  out.push_back(a - grow);
  out.push_back(b - grow);
  out.push_back(c + grow);
  out.push_back(d + grow);
}
void mapsLoad() {
  if (G.loaded) return;
  G.loaded = true;
  H->city(CT);
  for (const Area &a : CT.area) {
    areaTri.push_back(earcut(a.p));
    boxOf(a.p, areaBox, 0);
  }
  for (const Way &w : CT.way) boxOf(w.p, wayBox, w.hw);
  H->where(G.me);
  G.x = G.me.x;
  G.z = G.me.z;
}
Str roadAt(num x, num z, int skip = -1) {  // the nearest street's name
  num best = 1e9;
  int at = -1;
  for (int i = 0; i < len(CT.way); i++) {
    if (i == skip || x < wayBox[i * 4] - 60 || x > wayBox[i * 4 + 2] + 60 || z < wayBox[i * 4 + 1] - 60 || z > wayBox[i * 4 + 3] + 60) continue;
    const Way &w = CT.way[i];
    for (int k = 0; k + 1 < len(w.p); k++) {
      const num ex = w.p[k + 1].x - w.p[k].x, ez = w.p[k + 1].z - w.p[k].z, L = ex * ex + ez * ez, t = L > 0 ? clamp(((x - w.p[k].x) * ex + (z - w.p[k].z) * ez) / L, 0, 1) : 0, d = hypot(x - w.p[k].x - ex * t, z - w.p[k].z - ez * t);
      if (d < best) {
        best = d;
        at = i;
      }
    }
  }
  return at < 0 ? Str("") : CT.way[at].name;
}
Str cornerAt(num x, num z) {  // "8 AV & 47 ST"
  const Str a = roadAt(x, z);
  num best = 1e9;
  Str b;
  for (int i = 0; i < len(CT.way); i++) {
    const Way &w = CT.way[i];
    if (w.name == a || x < wayBox[i * 4] - 120 || x > wayBox[i * 4 + 2] + 120 || z < wayBox[i * 4 + 1] - 120 || z > wayBox[i * 4 + 3] + 120) continue;
    for (const Pt &p : w.p) {
      const num d = hypot(p.x - x, p.z - z);
      if (d < best) {
        best = d;
        b = w.name;
      }
    }
  }
  return !len(a) ? Str("Out of town") : len(b) ? a + " & " + b : a;
}
void readTurns() {  // where the way bends, and onto what
  turns.clear();
  const int n = len(route_);
  num s = 0, lastAt = -99;
  Vec<num> d;
  d.push_back(0);
  for (int i = 1; i < n; i++) {
    s += hypot(route_[i].x - route_[i - 1].x, route_[i].z - route_[i - 1].z);
    d.push_back(s);
  }
  G.total = s;
  for (int i = 1; i + 1 < n; i++) {
    int a = i, b = i;
    while (a > 0 && d[i] - d[a] < 16) a--;
    while (b < n - 1 && d[b] - d[i] < 16) b++;
    const num h0 = atan2(route_[i].z - route_[a].z, route_[i].x - route_[a].x), h1 = atan2(route_[b].z - route_[i].z, route_[b].x - route_[i].x), w = wrapA(h1 - h0);
    if (fabs(w) < .62 || d[i] - lastAt < 34) continue;
    lastAt = d[i];
    int c = b;
    while (c < n - 1 && d[c] - d[i] < 45) c++;
    Turn t;
    t.at = d[i];
    t.kind = w > 0 ? 1 : -1;
    t.road = roadAt(route_[c].x, route_[c].z);
    turns.push_back(t);
  }
  Turn e;
  e.at = s;
  e.kind = 2;
  e.road = G.toName;
  turns.push_back(e);
}
void goTo(const Str &name, num x, num z) {
  G.toName = name;
  G.tox = x;
  G.toz = z;
  G.have = true;
  G.going = false;
  G.ask = 0;
  G.search = false;
  G.pinT = 0;
  route_.clear();
  turns.clear();
  G.follow = false;
  G.x = (x + G.me.x) * .5;
  G.z = (z + G.me.z) * .5;
  G.k = clamp(420 / fmax(120, fmax(fabs(x - G.me.x), fabs(z - G.me.z))), .16, 2.2);
}
num mCX = 360, mCY = 420;
void toMap(num x, num z) {
  const num dx = (x - G.x) * G.k, dz = (z - G.z) * G.k, c = cos(G.a), s = sin(G.a);
  sX = mCX + dx * c - dz * s;
  sY = mCY + dx * s + dz * c;
}
void mapLine(const Vec<Pt> &p, num w, int c, num a = 1, int from = 0) {
  for (int i = from; i + 1 < len(p); i++) {
    toMap(p[i].x, p[i].z);
    const num x = sX, y = sY;
    toMap(p[i + 1].x, p[i + 1].z);
    ln(x, y, sX, sY, w, c, a);
  }
}
void mapPaint(num x, num y, num w, num h, bool labels) {
  mCX = x + w * .5;
  mCY = y + h * .5;
  const num R = hypot(w, h) * .5 / G.k, x0 = G.x - R, x1 = G.x + R, z0 = G.z - R, z1 = G.z + R;
  rr(x, y, w, h, 0, 0xefece4);
  for (int i = 0; i < len(CT.area); i++) {
    if (areaBox[i * 4] > x1 || areaBox[i * 4 + 2] < x0 || areaBox[i * 4 + 1] > z1 || areaBox[i * 4 + 3] < z0) continue;
    const int k = CT.area[i].kind;
    if (k == 2 && G.k < .20) continue;
    const Vec<num> &t = areaTri[i];
    const int c = AREA_C[k > 4 || k < 0 ? 4 : k];
    for (int q = 0; q + 5 < len(t); q += 6) {
      toMap(t[q], t[q + 1]);
      const num ax = sX, ay = sY;
      toMap(t[q + 2], t[q + 3]);
      const num bx = sX, by = sY;
      toMap(t[q + 4], t[q + 5]);
      tri(ax, ay, bx, by, sX, sY, c);
    }
  }
  for (int pass = 0; pass < 4; pass++)  // casing and road, then the bridges over them
    for (int i = 0; i < len(CT.way); i++) {
      const Way &q = CT.way[i];
      if ((q.kind == 3) != (pass > 1) || wayBox[i * 4] > x1 || wayBox[i * 4 + 2] < x0 || wayBox[i * 4 + 1] > z1 || wayBox[i * 4 + 3] < z0) continue;
      const bool big = q.kind == 0 || q.kind == 2 || q.kind == 3;
      const num wd = fmax(big ? 2.6 : 1.1, q.hw * 1.7 * G.k);
      if (pass % 2 == 0) mapLine(q.p, wd + 2.2, q.kind == 2 ? 0xe0b04a : q.kind == 3 ? 0x8f9bb0 : 0xc9cbd3);
      else mapLine(q.p, wd, q.kind == 2 ? 0xffdf8a : q.kind == 3 ? 0xf6f0ff : WHITE);
    }
  if (!labels) return;
  // street names, each once every so often
  if (G.k > .45) {
    Vec<num> put;
    for (int i = 0; i < len(CT.way) && len(put) < 90; i++) {
      const Way &q = CT.way[i];
      if (wayBox[i * 4] > x1 || wayBox[i * 4 + 2] < x0 || wayBox[i * 4 + 1] > z1 || wayBox[i * 4 + 3] < z0) continue;
      const bool big = q.kind == 0 || q.kind == 2 || q.kind == 3;
      if (!big && G.k < .8) continue;
      const int m = idiv(len(q.p) - 1, 2);
      toMap(q.p[m].x, q.p[m].z);
      const num ax = sX, ay = sY;
      toMap(q.p[m + 1].x, q.p[m + 1].z);
      const num bx = sX, by = sY, mx = (ax + bx) * .5, my = (ay + by) * .5, size = big ? 13.5 : 12;
      if (mx < x + 20 || mx > x + w - 20 || my < y + 10 || my > y + h - 10 || hypot(bx - ax, by - ay) < tw(q.name, size) * .8) continue;
      bool near_ = false;
      for (int k = 0; k < len(put); k += 3)
        if (fabs(put[k] - mx) + fabs(put[k + 1] - my) < (int(put[k + 2]) == ord(q.name, 0) + len(q.name) * 256 ? 230 : 34)) near_ = true;
      if (near_) continue;
      put.push_back(mx);
      put.push_back(my);
      put.push_back(ord(q.name, 0) + len(q.name) * 256);
      num a = atan2(by - ay, bx - ax);
      if (a > PI * .5 + .01) a -= PI;
      if (a < -PI * .5 + .01) a += PI;
      txtTurned(q.name, mx, my, size, 20, WHITE, a, .9);
      txtTurned(q.name, mx, my, size, 11, 0x5a5f70, a);
    }
  }
}
void meDot(num s) {
  toMap(G.me.x, G.me.z);
  const num x = sX, y = sY, a = G.me.yaw + G.a;
  disc(x, y, 30 * s, 0x1f6fff, .16);
  shade(x - 13 * s, y - 11 * s, 26 * s, 26 * s, 13 * s, 5, BLACK, .4);
  disc(x, y, 13 * s, WHITE);
  tri(x + cos(a) * 11 * s, y + sin(a) * 11 * s, x + cos(a + 2.4) * 9 * s, y + sin(a + 2.4) * 9 * s, x - cos(a) * 3 * s, y - sin(a) * 3 * s, 0x1f6fff);
  tri(x + cos(a) * 11 * s, y + sin(a) * 11 * s, x + cos(a - 2.4) * 9 * s, y + sin(a - 2.4) * 9 * s, x - cos(a) * 3 * s, y - sin(a) * 3 * s, 0x1558d8);
}
void marker(num x, num y, num s, int c) {
  const Vec<num> t = {x - 11 * s, y - 24 * s, x + 11 * s, y - 24 * s, x, y};
  disc(x, y, 5 * s, BLACK, .25);
  poly(t, c);
  disc(x, y - 29 * s, 13.5 * s, c);
  disc(x, y - 29 * s, 5.4 * s, WHITE);
}
void mapsTrack(num dt) {  // where we are, how far along
  H->where(G.me);
  if (!G.have) return;
  G.ask -= dt;
  if (G.ask <= 0) {
    G.ask = len(route_) && !G.going ? 3 : .8;
    Vec<Pt> got;
    if (H->route(G.tox, G.toz, got) && len(got) > 1) {
      route_ = got;
      readTurns();
    }
  }
  num best = 1e9, s = 0;
  int leg = 0;
  for (int i = 0; i + 1 < len(route_); i++) {
    const num ex = route_[i + 1].x - route_[i].x, ez = route_[i + 1].z - route_[i].z, l = hypot(ex, ez), t = l > 0 ? clamp(((G.me.x - route_[i].x) * ex + (G.me.z - route_[i].z) * ez) / l / l, 0, 1) : 0, d = hypot(G.me.x - route_[i].x - ex * t, G.me.z - route_[i].z - ez * t);
    if (d < best - .5) {
      best = d;
      G.done = s + l * t;
      leg = i;
    }
    s += l;
  }
  G.leg = leg;
  if (G.going && (hypot(G.me.x - G.tox, G.me.z - G.toz) < 16 || (len(route_) && hypot(G.me.x - last(route_).x, G.me.z - last(route_).z) < 16))) {
    G.going = G.have = false;
    H->pin(false, 0, 0);
    route_.clear();
    say("You are there: " + G.toName);
    blip(BL_WIN, .7);
  }
}
Str metres(num m) { return m < 950 ? str(imax(0, int(m / 10 + .5) * 10)) + " m" : fix(m / 1000, 1) + " km"; }
void turnArrow(num x, num y, int k, int c) {
  if (k == 2) {
    marker(x, y + 20, .95, STOP);
    return;
  }
  if (k == 0) {
    ln(x, y + 18, x, y - 14, 6, c);
    ln(x - 10, y - 5, x, y - 16, 6, c);
    ln(x + 10, y - 5, x, y - 16, 6, c);
    return;
  }
  ln(x - 9 * k, y + 18, x - 9 * k, y - 4, 6, c);
  ln(x - 9 * k, y - 6, x + 12 * k, y - 6, 6, c);
  ln(x + 3 * k, y - 16, x + 14 * k, y - 6, 6, c);
  ln(x + 3 * k, y + 4, x + 14 * k, y - 6, 6, c);
}
void mapsWidget(num x, num y, num w, num h) {
  mapsLoad();
  const num kx = G.x, kz = G.z, kk = G.k, ka = G.a;
  mapsTrack(dtNow);
  G.x = G.me.x;
  G.z = G.me.z;
  G.k = .62;
  G.a = 0;
  shade(x, y + 6, w, h, 26, 22, BLACK, .30);
  clip(x + 1, y + 1, w - 2, h - 2);
  mapPaint(x, y, w, h, false);
  if (len(route_)) {
    mapLine(route_, 8, WHITE, 1, G.leg);
    mapLine(route_, 5, 0x1f6fff, 1, G.leg);
  }
  meDot(.8);
  grad(x, y + h - 58, w, 58, 0, 0x14121b, 0x14121b, .82);
  unclip();
  // round the corners off with the wallpaper that lies behind
  const num r = 26;
  for (int i = 0; i < 4; i++) {
    const num cx = i & 1 ? x + w - r : x + r, cy = i > 1 ? y + h - r : y + r, a0 = i == 0 ? PI : i == 1 ? PI * 1.5 : i == 2 ? PI * .5 : 0;
    kind(8, S.wall, S.wallT, S.wall == 5 ? hourNow() : S.react ? S.energy : 0);
    tint(PAL_A[S.pal], 1);
    DC = PAL_B[S.pal];
    DA = 1;
    const num ox = i & 1 ? x + w : x, oy = i > 1 ? y + h : y;
    for (int k = 0; k < 8; k++) {
      const num a = a0 + PI * .5 * k / 8, b = a0 + PI * .5 * (k + 1) / 8, ax = cx + cos(a) * r, ay = cy + sin(a) * r, bx = cx + cos(b) * r, by = cy + sin(b) * r;
      vput(ox * tS + tX, oy * tS + tY, 0, ox, oy);
      vput(ax * tS + tX, ay * tS + tY, 0, ax, ay);
      vput(bx * tS + tX, by * tS + tY, 0, bx, by);
    }
  }
  edge(x, y, w, h, 26, 1.2, WHITE, .35);
  txt("OOrwell Maps", x + 18, y + h - 36, 16, 12, PAPER);
  txt(fitTxt(G.going ? "to " + G.toName : roadAt(G.me.x, G.me.z), 13.5, w - 34), x + 18, y + h - 16, 13.5, 10, 0xc9c5d2);
  G.x = kx;
  G.z = kz;
  G.k = kk;
  G.a = ka;
  if (tap(x, y, w, h)) {
    blip(BL_OPEN);
    S.act = A_MAPS;
  }
}
num mapZoomY() { return (G.have ? 640 : 780) - 214; }
int mapLayout() { return G.search ? 3 : G.going ? 2 : G.have ? 1 : 0; }
bool mapSurface(num x, num y) {
  const num top = G.going ? 150 : 112, low = G.have ? 658 : 800;
  // A near miss beside Zoom should not replace a route with a dropped marker.
  return within(x, y, 0, top, 720, low - top) && !within(x, y, 640, mapZoomY(), 80, 210);
}
void mapsDraw() {
  mapsLoad();
  // Arrival and Escape can move the toolbar while a finger is still down.
  if (P.hit) {
    G.pressLayout = mapLayout();
    G.panFromMap = uiOn && !G.search && mapSurface(P.sx, P.sy);
  }
  mapsTrack(dtNow);
  const bool was = uiOn, modal = G.search;
  if (hasKey(KEY_BACK)) {
    if (G.search) {
      G.search = false;
    } else if (G.have) {
      G.have = G.going = false;
      H->pin(false, 0, 0);
      route_.clear();
    } else
      pressed.push_back(KEY_BACK);
  }
  // A release may not tap a newly exposed control. A pan keeps its starting surface.
  uiOn = was && !modal && (!P.up || G.pressLayout == mapLayout());
  const num by = mapZoomY();
  const bool onMap = G.panFromMap && mapSurface(P.x, P.y);
  if (uiOn && G.panFromMap && P.down && P.drag) {
    G.follow = false;
    const num c = cos(-G.a), s = sin(-G.a), dx = P.dx / G.k, dy = P.dy / G.k;
    G.x -= dx * c - dy * s;
    G.z -= dx * s + dy * c;
  }
  if (uiOn && wheelY != 0) {
    G.k = clamp(G.k * exp(-wheelY * .0016), .12, 5);
    wheelY = 0;
  }
  const num kx = (keyOn[KEY_RIGHT] ? 1 : 0) - (keyOn[KEY_LEFT] ? 1 : 0), ky = (keyOn[KEY_DOWN] ? 1 : 0) - (keyOn[KEY_UP] ? 1 : 0);
  if (uiOn && (kx != 0 || ky != 0)) {
    G.follow = false;
    G.x += kx * 420 / G.k * dtNow;
    G.z += ky * 420 / G.k * dtNow;
  }
  if (G.follow) {
    G.x = damp(G.x, G.me.x + (G.headUp ? cos(G.me.yaw) * 90 / G.k : 0), 7, dtNow);
    G.z = damp(G.z, G.me.z + (G.headUp ? sin(G.me.yaw) * 90 / G.k : 0), 7, dtNow);
  }
  const num wantA = G.headUp && G.follow ? -PI * .5 - G.me.yaw : 0;
  G.a = wrapA(G.a + wrapA(wantA - G.a) * (1 - exp(-6 * dtNow)));
  G.x = clamp(G.x, CT.x0, CT.x1);
  G.z = clamp(G.z, CT.z0, CT.z1);
  clip(0, 0, 720, 840);
  mapPaint(0, 0, 720, 840, true);
  if (len(route_)) {
    mapLine(route_, 13, WHITE);
    mapLine(route_, 9, G.going ? 0x9db6e8 : 0x1f6fff);
    if (G.going) mapLine(route_, 9, 0x1f6fff, 1, G.leg);
  }
  // places
  for (const Spot &q : CT.spot) {
    if (G.k < .30 && q.kind != 0) continue;
    if (G.k < .55 && q.kind == 1) continue;
    toMap(q.x, q.z);
    const num x = sX, y = sY;
    if (x < -40 || x > 760 || y < 40 || y > 840) continue;
    const bool pick = G.have && fabs(q.x - G.tox) + fabs(q.z - G.toz) < 1;
    if (pick) continue;
    disc(x, y, 10.5, WHITE);
    disc(x, y, 8.6, SPOT_C[q.kind & 3]);
    if (q.kind == 2) {
      ln(x - 4, y, x + 4, y, 2.6, WHITE);
      ln(x, y - 4, x, y + 4, 2.6, WHITE);
    } else if (q.kind == 3) txt("P", x, y, 11, 15, WHITE, 0);
    else disc(x, y, 3, WHITE);
    if (G.k > .42 || q.kind == 0) {
      txt(q.name, x + 15, y, 13.5, 21, WHITE, -1, .92);
      txt(q.name, x + 15, y, 13.5, 12, 0x3a3f50);
    }
    if (onMap && tap(x - 16, y - 16, 32 + (G.k > .42 ? tw(q.name, 13.5) : 0), 32)) {
      blip(BL_TAP);
      goTo(q.name, q.x, q.z);
    }
  }
  meDot(1);
  if (G.have) {
    toMap(G.tox, G.toz);
    G.pinT += dtNow;
    marker(sX, sY - 60 * (1 - spring(G.pinT * 2.2)), 1.15, STOP);
  }
  // a tap on the open map drops a marker there
  if (onMap && uiOn && P.up && !P.drag) {
    P.up = false;
    const num c = cos(-G.a), s = sin(-G.a), dx = (P.x - mCX) / G.k, dy = (P.y - mCY) / G.k, wx = G.x + dx * c - dy * s, wz = G.z + dx * s + dy * c;
    blip(BL_TAP);
    const num k = G.k, ox = G.x, oz = G.z;
    goTo(cornerAt(wx, wz), wx, wz);
    G.k = k;
    G.x = ox;
    G.z = oz;
  }
  unclip();
  grad(0, 0, 720, 44, 0, 0x2a3350, 0x2a3350, .92);
  if (G.going && len(turns)) {  // the next turn, large
    int n = 0;
    while (n < len(turns) - 1 && turns[n].at < G.done + 4) n++;
    const Turn &t = turns[n];
    shade(16, 58, 688, 92, 22, 14, BLACK, .35);
    grad(16, 52, 688, 92, 22, 0x17805a, 0x0c5b40);
    turnArrow(66, 96, t.kind, WHITE);
    txt(metres(t.at - G.done), 116, 82, 32, 13, WHITE);
    txt(fitTxt(t.kind == 2 ? "Arrive at " + t.road : t.kind > 0 ? "Turn right onto " + t.road : "Turn left onto " + t.road, 19, 430), 116, 116, 19, 11, 0xd8f0e4);
    if (n + 1 < len(turns)) {
      txt("then", 612, 72, 13, 10, 0xb8dccb, 0);
      tX += 612 * tS * .3;
      tY += 108 * tS * .3;
      tS *= .7;
      turnArrow(612, 108, turns[n + 1].kind, WHITE);
      tS /= .7;
      tX -= 612 * tS * .3;
      tY -= 108 * tS * .3;
    }
  } else {
    shade(16, 58, 688, 50, 25, 14, BLACK, .30);
    rr(16, 54, 688, 50, 25, WHITE);
    ring(46, 78, 8, 3, 0x6a6f80);
    ln(52, 84, 58, 90, 3.4, 0x6a6f80);
    txt(Str("Search OOrwell Maps   /   ") + transitCity(), 74, 79, 19, 10, 0x6a6f80);
    pineapple(676, 78, 32);
    if (tap(16, 54, 688, 50)) {
      G.search = true;
      G.query = "";
      placeRoll.y = 0;
      blip(BL_TAP);
    }
  }
  // the column of buttons
  for (int i = 0; i < 4; i++) {
    const num x = 652, y = by + i * 54;
    const bool on = i == 2 ? G.headUp : i == 3 ? G.follow : false;
    shade(x, y + 3, 48, 48, 24, 8, BLACK, .28);
    disc(x + 24, y + 24, 24, held(x, y, 48, 48) ? 0xdfe6f5 : WHITE);
    const int c = on ? 0x1f6fff : 0x4a5064;
    if (i == 0) {
      ln(x + 15, y + 24, x + 33, y + 24, 3.6, c);
      ln(x + 24, y + 15, x + 24, y + 33, 3.6, c);
    } else if (i == 1) ln(x + 15, y + 24, x + 33, y + 24, 3.6, c);
    else if (i == 2) {
      const num q = G.a - PI * .5;
      tri(x + 24 + cos(q) * 15, y + 24 + sin(q) * 15, x + 24 + cos(q + 1.57) * 6, y + 24 + sin(q + 1.57) * 6, x + 24 + cos(q - 1.57) * 6, y + 24 + sin(q - 1.57) * 6, STOP);
      tri(x + 24 - cos(q) * 15, y + 24 - sin(q) * 15, x + 24 + cos(q + 1.57) * 6, y + 24 + sin(q + 1.57) * 6, x + 24 + cos(q - 1.57) * 6, y + 24 + sin(q - 1.57) * 6, on ? 0x1f6fff : 0xa8aebe);
    } else {
      ring(x + 24, y + 24, 9, 3, c);
      disc(x + 24, y + 24, 3.6, c);
      for (int k = 0; k < 4; k++) ln(x + 24 + cos(k * PI * .5) * 11, y + 24 + sin(k * PI * .5) * 11, x + 24 + cos(k * PI * .5) * 15, y + 24 + sin(k * PI * .5) * 15, 3, c);
    }
    if (tap(x, y, 48, 48)) {
      blip(BL_TAP);
      if (i == 0) G.k = fmin(5, G.k * 1.5);
      if (i == 1) G.k = fmax(.12, G.k / 1.5);
      if (i == 2) {
        G.headUp = !G.headUp;
        G.follow = true;
      }
      if (i == 3) {
        G.follow = true;
        G.k = fmax(G.k, .9);
      }
    }
  }
  // scale bar
  num m = 1000;
  while (m * G.k > 130) m = m / 2;
  const num sy = G.have ? 640 : 790;
  ln(24, sy, 24 + m * G.k, sy, 3, 0x3a3f50);
  ln(24, sy - 6, 24, sy, 3, 0x3a3f50);
  ln(24 + m * G.k, sy - 6, 24 + m * G.k, sy, 3, 0x3a3f50);
  txt(m >= 1000 ? "1 km" : fix(m, m < 100 && m != floor(m) ? 1 : 0) + " m", 30, sy - 12, 13, 12, 0x3a3f50);
  if (G.have) {
    shade(16, 662, 688, 142, 26, 18, BLACK, .32);
    rr(16, 658, 688, 146, 26, WHITE);
    txt(fitTxt(G.toName, 24, 440), 40, 688, 24, 13, INK);
    if (len(route_)) {
      const num leftM = fmax(0, G.total - (G.going ? G.done : 0)), sec = leftM / 10.5 + len(turns) * 4;
      txt(sec < 60 ? str(int(sec)) + " sec" : str(int(sec / 60)) + " min " + str(int(fmod(sec, 60))) + " s", 40, 720, 20, 12, 0x17805a);
      const int count = imax(0, len(turns) - 1);
      txt(metres(leftM) + "  \203  " + str(count) + (count == 1 ? " turn" : " turns") + "  \203  from " + fitTxt(roadAt(G.me.x, G.me.z), 15, 150), 160, 720, 15, 10, 0x6a6f80);
      num x = 40;
      for (int i = 0; i < len(turns) && x < 470; i++) {  // the streets, in order
        const Str r = fitTxt(turns[i].road, 14, 120);
        const num w = tw(r, 14) + 20;
        if (x + w > 480) {
          txt("\217", x, 760, 15, 12, MUTE);
          break;
        }
        rr(x, 746, w, 28, 14, i == len(turns) - 1 ? 0xffe0d8 : 0xe8edf8);
        txt(r, x + w * .5, 760, 14, 11, i == len(turns) - 1 ? 0xb03018 : 0x33508a, 0);
        x += w + 6;
      }
    } else
      txt("Finding the way\217", 40, 720, 17, 10, 0x6a6f80);
    if (button(500, 676, 184, 54, G.going ? "End" : "Go", G.going ? STOP : 0x1f6fff, WHITE, 22, 27)) {
      G.going = !G.going;
      H->pin(G.going, G.tox, G.toz);
      if (G.going) {
        G.follow = G.headUp = true;
        G.k = 1.5;
      } else {
        G.have = G.headUp = false;
        route_.clear();
      }
    }
    if (button(500, 740, 184, 44, "Put on The Strip", 0xf0ede4, INK, 15, 22)) {
      Item it;
      mapsGive(it);
      putOnStrip(it);
      say("On The Strip: " + it.name);
    }
  }
  if (!modal) {
    grad(0, 806, 720, 34, 0, 0x2a3350, 0x2a3350, .92);
    uiOn = was;
    return;
  }
  // search
  uiOn = was;
  if (len(typed)) G.query = sub(G.query + typed, 0, 96);
  typed = "";
  if (hasKey(KEY_BKSP) && len(G.query)) G.query = sub(G.query, 0, len(G.query) - 1);
  rr(0, 44, 720, 796, 0, 0xf6f4ee, .98);
  rr(16, 54, 688, 50, 25, WHITE);
  edge(16, 54, 688, 50, 25, 2, 0x1f6fff);
  const num queryWidth = tw(G.query, 19), queryX = fmin(40, 596 - queryWidth);
  clip(40, 55, 564, 48);
  txt(len(G.query) ? G.query : Str("Where to?"), queryX, 79, 19, 11, len(G.query) ? INK : 0x9a9fae);
  if (fmod(S.t, 1) < .55) rr(queryX + queryWidth + 2, 66, 2, 26, 1, 0x1f6fff);
  unclip();
  if (button(612, 60, 82, 38, "Cancel", 0xe8e5dc, INK, 15, 19)) {
    G.search = false;
  }
  for (int i = -1; i < 4; i++) {
    const num x = 24 + (i + 1) * 134;
    const bool on = G.cat == i;
    rr(x, 116, 126, 34, 17, on ? (i < 0 ? 0x1f6fff : SPOT_C[i]) : 0xe8e5dc);
    txt(i < 0 ? Str("All") : SPOT_KIND[i] + (i == 3 ? "" : "s"), x + 63, 133, 15, 12, on ? WHITE : 0x4a5064, 0);
    if (tap(x, 116, 126, 34)) G.cat = i;
  }
  Vec<int> hit;
  for (int i = 0; i < len(CT.spot); i++)
    if ((G.cat < 0 || CT.spot[i].kind == G.cat) && (!len(G.query) || find(lower(CT.spot[i].name), lower(G.query)) >= 0)) hit.push_back(i);
  sortBy(hit, [&](int i) { return hypot(CT.spot[i].x - G.me.x, CT.spot[i].z - G.me.z); });
  const num lh = 408;
  scroll(placeRoll, 0, 160, 720, lh, len(hit) * 58.0);
  clip(0, 160, 720, lh);
  for (int i = 0; i < len(hit); i++) {
    const Spot q = cp(CT.spot[hit[i]]);
    const num y = 160 + i * 58 - placeRoll.y;
    if (y < 90 || y > 570) continue;
    if (held(0, y, 720, 58)) rr(8, y + 2, 704, 54, 14, 0x1f6fff, .10);
    disc(44, y + 29, 17, SPOT_C[q.kind & 3]);
    disc(44, y + 27, 5, WHITE);
    txt(q.name, 76, y + 20, 18, 12, INK);
    txt(SPOT_KIND[q.kind & 3] + "  \203  " + cornerAt(q.x, q.z), 76, y + 41, 14, 10, 0x7a7f90);
    txt(metres(hypot(q.x - G.me.x, q.z - G.me.z)), 690, y + 29, 15, 11, 0x4a5064, 1);
    ln(76, y + 57.5, 700, y + 57.5, 1, 0xd8d5cc);
    if (gestureInside(0, 160, 720, lh) && tap(0, y, 720, 58)) {
      blip(BL_TAP);
      goTo(q.name, q.x, q.z);
    }
  }
  unclip();
  scrollBar(placeRoll, 712, 164, lh - 8, len(hit) * 58.0);
  if (!len(hit)) txt("Nobody has heard of it", 360, 300, 19, 11, 0x7a7f90, 0);
  if (G.search) keyboard(568);
}
bool mapsGive(Item &it) {
  if (!G.have) return false;
  it.kind = IT_PLACE;
  it.a = transitHome;  // city of this place card
  it.tint = 0x4f8fff;
  it.name = G.toName;
  it.x = G.tox;
  it.z = G.toz;
  const int n = len(route_);
  for (int i = 0; i < 16; i++) {  // how far off the straight line the way is, step by step
    if (n > 2) {
      const Pt &p = route_[int((n - 1) * i / 15.0)];
      const num ex = G.tox - route_[0].x, ez = G.toz - route_[0].z, l = fmax(1, hypot(ex, ez));
      it.loop[i] = clamp(.5 + ((p.x - route_[0].x) * ez - (p.z - route_[0].z) * ex) / l / l * 1.1, .05, 1);
    } else
      it.loop[i] = .15 + .8 * hash(int(G.tox), int(G.toz), i);
  }
  return true;
}
Str mapsTake(const Item &it) {
  mapsLoad();
  if (it.kind == IT_PLACE && it.a != transitHome) return "Take the Archive Line to use this pin.";
  if (it.kind == IT_PLACE) goTo(it.name, clamp(it.x, CT.x0, CT.x1), clamp(it.z, CT.z0, CT.z1));
  else {  // the numbers choose a place
    num s = 0;
    for (int i = 0; i < 16; i++) s += it.loop[i] * (i + 1) * 7.3;
    if (!len(CT.spot)) return "No places here";
    const Spot q = cp(CT.spot[int(s * 10) % len(CT.spot)]);
    goTo(q.name, q.x, q.z);
  }
  return "Next stop: " + G.toName;
}
// ============================================================================
//  MAIL: a real mailbox that never leaves the phone. Letters can be read,
//  written, answered, thrown away. People write back, in their own manner.
// ============================================================================
