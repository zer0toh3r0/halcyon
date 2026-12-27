struct Tape {
  Str sum, res;
};
struct Calc {
  Str in, note;
  num ans = 0, mem = 0;
  bool fresh = true, deg = true, bad = false, full = false;
};
Calc C;
Vec<Tape> tape;
Scroll tapeRoll;
// The parser works its way along `src` from `pos`.
Str src;
int pos = 0;
bool wrong = false, share = false;  // share: the last thing read was a percentage
num parseSum();
num near0(num v) { return fabs(v) < 1e-15 ? 0 : v; }
num sum2(num a, num b) { return fabs(a + b) < 4e-16 * fmax(fabs(a), fabs(b)) * 4 ? 0 : a + b; }  // .1 + .2 - .3 is nothing
int peek() {
  while (pos < len(src) && ord(src, pos) == 32) pos++;
  return pos < len(src) ? ord(src, pos) : 0;
}
bool eat(const Str &w) {
  peek();
  if (find(src, w, pos) != pos) return false;
  pos += len(w);
  return true;
}
num factorial(num v) {
  if (v < 0 || v != floor(v) || v > 170) {
    wrong = true;
    return 0;
  }
  num r = 1;
  for (int i = 2; i <= v; i++) r *= i;
  return r;
}
num parseAtom() {
  const num k = C.deg ? PI / 180 : 1;
  const int c = peek();
  if ((c >= 48 && c <= 57) || c == 46) {
    const int a = pos;
    while (pos < len(src) && ord(src, pos) >= 48 && ord(src, pos) <= 57) pos++;
    if (pos < len(src) && ord(src, pos) == 46) {
      pos++;
      while (pos < len(src) && ord(src, pos) >= 48 && ord(src, pos) <= 57) pos++;
    }
    if (c == 46 && pos == a + 1) wrong = true;
    if (pos < len(src) && ord(src, pos) == 69) {  // E is an exponent, e is Euler's number
      pos++;
      if (pos < len(src) && (ord(src, pos) == 43 || ord(src, pos) == 45)) pos++;
      if (pos >= len(src) || ord(src, pos) < 48 || ord(src, pos) > 57) wrong = true;
      while (pos < len(src) && ord(src, pos) >= 48 && ord(src, pos) <= 57) pos++;
    }
    return numOf(sub(src, a, pos - a));
  }
  if (eat("(")) {
    const num v = parseSum();
    eat(")");  // a missing last bracket is forgiven
    return v;
  }
  const Str fn[] = {"sin", "cos", "tan", "ln", "log", "\213", "abs", "sqrt"};
  for (int i = 0; i < 8; i++)
    if (eat(fn[i])) {
      if (i != 5 && peek() != 40) {  // named functions take parentheses, the square root key need not
        wrong = true;
        return 0;
      }
      const num v = parseAtom();
      if (i == 0) return near0(sin(v * k));
      if (i == 1) return near0(cos(v * k));
      if (i == 2 && fabs(cos(v * k)) < 1e-15) {
        wrong = true;
        C.note = "No such tangent";
        return 0;
      }
      if (i == 2) return near0(tan(v * k));
      if ((i == 3 || i == 4) && v <= 0) wrong = true;
      if ((i == 5 || i == 7) && v < 0) wrong = true;
      if (wrong) return 0;
      return i == 3 ? log(v) : i == 4 ? log(v) / log(10) : i == 6 ? fabs(v) : sqrt(v);
    }
  if (eat("\214") || eat("pi")) return PI;
  if (eat("e")) return exp(1);
  if (eat("Ans") || eat("ans")) return C.ans;
  wrong = true;
  return 0;
}
num parsePow() {
  num v = parseAtom();
  share = false;
  while (!wrong) {
    if (eat("!")) v = factorial(v);
    else if (eat("%")) {
      v = v / 100;
      share = true;
    }
    else break;
  }
  if (eat("^")) {
    const bool minus = eat("-");
    const num p = parsePow();
    v = pow(v, minus ? -p : p);
    share = false;
  }
  return v;
}
num parseSign() {
  if (eat("-")) return -parseSign();
  if (eat("+")) return parseSign();
  return parsePow();
}
num parseMul() {
  num v = parseSign();
  while (!wrong) {
    if (eat("*")) {
      v *= parseSign();
      share = false;
    }
    else if (eat("/")) {
      const num d = parseSign();
      if (d == 0) {
        wrong = true;
        C.note = "Nobody can divide by zero";
        return 0;
      }
      v /= d;
      share = false;
    } else {
      const int c = peek();  // 2(3), 2pi, 3sin(30): times is understood
      if (c == 40 || c == 0x8c || c == 0x8b || c == 115 || c == 99 || c == 116 || c == 108 || c == 97 || c == 65 || c == 101 || c == 112) {
        v *= parsePow();
        share = false;
      }
      else break;
    }
  }
  return v;
}
num parseSum() {
  num v = parseMul();
  while (!wrong) {
    const bool less_ = eat("-");
    if (!less_ && !eat("+")) break;
    num w = parseMul();
    if (share) w *= v;  // 80 + 25% is 100, as on a shop counter
    share = false;
    v = sum2(v, less_ ? -w : w);
  }
  return v;
}
bool calcInRange(num v) { return fabs(v) < 1e300; }
// A comma is the point, as in most of Europe. Ahead of three digits it may mean thousands: there it stays, and the sum is refused, not guessed.
Str points(Str s) {
  for (int i = 0; i < len(s); i++) {
    if (ord(s, i) != ',') continue;
    int n = i + 1;
    while (n < len(s) && ord(s, n) >= '0' && ord(s, n) <= '9') n++;
    if (n != i + 4) s = sub(s, 0, i) + "." + sub(s, i + 1);
  }
  return s;
}
num work(const Str &s) {  // sets wrong
  src = points(s);
  pos = 0;
  wrong = false;
  C.note = "";
  const num v = parseSum();
  peek();
  if (pos < len(src) || !calcInRange(v)) wrong = true;
  return v;
}
Str tidy(num v) {  // twelve digits: 0.1 + 0.2 is 0.3 here. The E of a power of ten is large, e is Euler's
  const Str s = general(v, 12);
  const int i = find(s, "e");
  return i < 0 ? s : sub(s, 0, i) + "E" + sub(s, i + 1);
}
Str pretty(const Str &s) {
  Str o;
  for (int i = 0; i < len(s); i++) {
    const int c = ord(s, i);
    o += c == 42 ? Str("\204") : c == 47 ? Str("\205") : c == 45 ? Str("\206") : sub(s, i, 1);
  }
  return o;
}
bool calcAppend(const Str &s) {
  if (C.full || len(C.in) + len(s) > 60) {
    C.bad = C.full = true;
    C.note = "Line full. Delete or clear";
    return false;
  }
  C.in += s;
  return true;
}
void calcKey(const Str &k) {
  if (C.full && k != "DEL" && k != "AC") return;  // never evaluate a truncated expression
  C.full = false;
  const bool op = k == "+" || k == "-" || k == "*" || k == "/" || k == "^" || k == "!" || k == "%";
  C.bad = false;
  if (k == "=") {
    if (!len(C.in)) return;
    const num v = work(C.in);
    if (wrong) {
      C.bad = true;
      if (!len(C.note)) C.note = "That does not add up";
      blip(BL_FAIL, .5);
      return;
    }
    Tape t;
    t.sum = C.in;
    t.res = tidy(v);
    tape.push_back(t);
    if (len(tape) > 60) cut(tape, 0);
    C.ans = v;
    C.in = t.res;
    C.fresh = true;
    tapeRoll.y = 1e6;
    return;
  }
  if (k == "AC") {
    C.in = "";
    C.note = "";
    C.fresh = true;
    return;
  }
  if (k == "DEL") {
    if (C.fresh) C.in = "";
    int n = 1;
    const Str w[] = {"sin(", "cos(", "tan(", "log(", "abs(", "ln(", "Ans", "ans", "sqrt(", "pi"};
    for (int i = 0; i < 10; i++)
      if (len(C.in) >= len(w[i]) && sub(C.in, len(C.in) - len(w[i])) == w[i]) n = len(w[i]);
    if (len(C.in)) C.in = sub(C.in, 0, len(C.in) - n);
    C.fresh = false;
    return;
  }
  if (C.fresh && !op) C.in = "";
  C.fresh = false;
  if (op && k != "-" && !len(C.in)) C.in = "0";
  if (op && k != "!" && k != "%" && len(C.in)) {  // a second sign takes the place of the first
    const Str e = sub(C.in, len(C.in) - 1);
    if ((e == "+" || e == "-" || e == "*" || e == "/") && !(k == "-" && (e == "*" || e == "/"))) C.in = sub(C.in, 0, len(C.in) - 1);
  }
  if (k == ".") {
    int i = len(C.in) - 1;
    while (i >= 0 && ord(C.in, i) >= 48 && ord(C.in, i) <= 57) i--;
    if (i >= 0 && ord(C.in, i) == 46) return;
  }
  calcAppend(k);
}
void calcDraw() {
  // Let the parser see the whole expression, including incomplete names and unknown characters.
  for (int i = 0; i < len(typed); i++) {
    const Str c = sub(typed, i, 1);
    if (C.fresh && c == " ") continue;  // a space before an operator keeps the last result
    calcKey(c == "x" || c == "X" ? Str("*") : c == "E" ? c : lower(c));
  }
  typed = "";
  if (hasKey(KEY_ENTER)) calcKey("=");
  if (hasKey(KEY_BKSP)) calcKey("DEL");
  grad(0, 0, 720, 840, 0, 0x2a2733, 0x15131a);
  // the tape
  rr(20, 56, 680, 170, 16, 0xf3ecd8);
  for (int i = 0; i < 6; i++) rr(20, 70 + i * 26, 680, 13, 0, 0xe4ecd6, .55);
  const num th = len(tape) * 28.0 + 12;
  scroll(tapeRoll, 20, 56, 680, 170, th);
  tapeRoll.y = clamp(tapeRoll.y, -40, fmax(0, th - 170) + 40);
  clip(20, 58, 680, 166);
  for (int i = 0; i < len(tape); i++) {
    const num y = (th < 170 ? 214 - (len(tape) - i) * 28.0 + 14 : 56 + 20 + i * 28 - tapeRoll.y);
    if (y < 40 || y > 240) continue;
    txt(fitTxt(pretty(tape[i].sum), 17, 400), 44, y, 17, 10, 0x6a6452);
    txt("= " + pretty(tape[i].res), 676, y, 18, 13, 0x2a2620, 1);
    if (gestureInside(20, 58, 680, 166) && tap(20, y - 14, 680, 28)) {
      calcKey("AC");
      C.in = tape[i].res;
      C.fresh = false;
      blip(BL_TAP);
    }
  }
  unclip();
  if (!len(tape)) txt("Finished sums land here. Tap one to use it again.", 360, 140, 16, 10, 0x9a9480, 0);
  // the line
  grad(20, 238, 680, 104, 16, 0x9fc08c, 0xb9d6a4);
  edge(20, 238, 680, 104, 16, 3, 0x0e0d12, .6);
  const Str line = pretty(C.in);
  num size = 46;
  while (size > 21 && tw(line, size) > 632) size -= 1;
  Str fit_ = line;
  while (tw(fit_, size) > 632) fit_ = sub(fit_, 1);
  txt(len(line) ? fit_ : Str("0"), 672 + 2, 280 + 2, size, 11, 0x5a7a50, 1, .5);
  txt(len(line) ? fit_ : Str("0"), 672, 280, size, 11, 0x1a2616, 1);
  txt(C.deg ? "DEG" : "RAD", 44, 324, 13, 13, 0x2c3f26);
  if (C.mem != 0) txt("M " + tidy(C.mem), 92, 324, 13, 13, 0x2c3f26);
  if (C.bad) txt(C.note, 672, 324, 15, 12, 0x8a2010, 1);
  else if (!C.fresh && len(C.in)) {  // the answer so far
    const num v = work(C.in);
    if (!wrong) txt("= " + pretty(tidy(v)), 672, 324, 17, 11, 0x3a5232, 1);
  }
  const Str K[] = {"sin(", "cos(", "tan(", "MC", "M+", "MR", "ln(", "log(", "^", "(", ")", "AC", "\213", "7", "8", "9", "/", "DEL", "\214", "4", "5", "6", "*", "%", "e", "1", "2", "3", "-", "!", "D", "0", ".", "Ans", "+", "="};
  for (int i = 0; i < 36; i++) {
    const int r = idiv(i, 6), c = i % 6;
    const Str k = K[i];
    const num x = 20 + c * 114.4, y = 356 + r * 75, w = 108, h = 68;
    const bool digit = r > 1 && c > 0 && c < 4 && k != "Ans", op = c == 4 && r > 1, eq = k == "=";
    const int col = eq ? 0xe8412c : op ? 0xf59a1f : digit ? 0x5b5768 : k == "AC" || k == "DEL" ? 0x8a3a30 : 0x3a3745;
    const bool d = held(x, y, w, h);
    rr(x, y + 4, w, h, 16, BLACK, .5);
    grad(x, y + (d ? 3 : 0), w, h, 16, lit(col, d ? .9 : 1.14), lit(col, d ? .82 : .92));
    edge(x, y + (d ? 3 : 0), w, h, 16, 1, WHITE, .12);
    Str s = k == "D" ? (C.deg ? Str("deg") : Str("rad")) : k == "^" ? Str("x^y") : k == "DEL" ? Str("\222") : pretty(k);
    if (len(s) > 2 && ord(s, len(s) - 1) == 40) s = sub(s, 0, len(s) - 1);
    txt(s, x + w * .5, y + h * .5 + (d ? 3 : 0), digit || op || eq ? 30 : 21, digit ? 10 : 11.5, op ? INK : PAPER, 0);
    if (tap(x, y, w, h)) {
      blip(BL_KEY);
      if (k == "D") C.deg = !C.deg;
      else if (k == "MC") C.mem = 0;
      else if (k == "MR") calcKey(tidy(C.mem));
      else if (k == "M+" && !C.full) {
        const num next = C.mem + work(C.in);
        if (wrong || !calcInRange(next)) {
          C.bad = true;
          if (!len(C.note)) C.note = wrong ? "That does not add up" : "Memory out of range";
          blip(BL_FAIL, .5);
        } else {
          C.mem = next;
          C.fresh = true;
          C.bad = false;
        }
      } else
        calcKey(k);
    }
  }
}
bool calcGive(Item &it) {
  if (!len(tape)) return false;
  const Str r = last(tape).res;
  it.kind = IT_NUMBER;
  it.tint = 0xb9e08c;
  it.name = pretty(r);
  it.data = r;
  Vec<num> d;
  for (int i = 0; i < len(r); i++)
    if (ord(r, i) >= 48 && ord(r, i) <= 57) d.push_back((ord(r, i) - 48) / 9.0);
  for (int i = 0; i < 16; i++) it.loop[i] = fmax(.06, d[i % len(d)]);
  return true;
}
Str calcTake(const Item &it) {
  Str v = it.data;
  if (it.kind == IT_RUN || it.kind == IT_SLITHER) v = str(it.a);
  else if (it.kind != IT_NUMBER) {
    num s = 0;
    for (int i = 0; i < 16; i++) s += it.loop[i];
    v = tidy(int(s * 100) / 100.0);
  }
  if (C.fresh) C.in = "";
  if (!calcAppend(v)) return C.note;
  C.fresh = false;
  C.bad = false;
  return it.kind == IT_NUMBER ? "Number: " + it.name : "Its sixteen steps add up to " + v;
}
// ============================================================================
//  SUBLEVEL: the desk. Eight tracks, sixteen steps, eight patterns, a chain to
//  make a piece of them, and everything playable while it runs.
// ============================================================================
Song Q;
