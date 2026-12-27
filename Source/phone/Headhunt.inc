struct Gig {  // one offer, or the job he has taken
  int station = 0, note = 0, danger = 2;
  long pay = 0;
  num left = 0, full = 1, age = 0;
};
struct Said {  // a message in Marcy's thread
  bool mine = false;
  Str text, when;
  num age = 9;
};
struct Later {
  num t = 0;
  Str text;
  bool quiet = false;  // no banner for this one
};
struct Ping {  // a banner that slides in from the top
  Str title, text;
  num t = 0, dur = 8;
  bool offer = false;
};
struct Hunt {
  int page = HP_JOBS, was = HP_JOBS, sel = 0, unread = 0, asked = 0;
  bool agreed = false, mute = false, greeted = false, loaded = false, dusk = false;
  num pageT = 0, slide = 0, slideX = 0, stamp = -1, wiggle = 0, hold = 0, agreeT = -1, look = 0;
  bool sliding = false, runs = false, atEnd = false;
  Vec<Gig> gig;     // open offers, the best one first
  Gig taken;
  Vec<Said> talk;   // oldest first
  Vec<Later> later;
  Vec<Ping> ping;
  bool liked[12] = {};
  num pill = 99;  // seconds since a card came in while he was busy: a small sign says so, and nothing else
};
Hunt hunt;
Scroll huntRoll, talkRoll;
bool huntDark = false;  // portraits as silhouettes

// ---- the copy ----
struct Note {
  Str title, body;
};
const Note HH_NOTES[] = {{"Night Shift Open", "{station} is thick with non-paying riders. {pay} base, minus wear on the stairs."},
                         {"Priority Sweep", "Commuters at {station} are biting the turnstiles again. {pay} on completion."},
                         {"Booth Lock-In", "Night clerk locked himself in the token booth at {station}. Clear it for {pay}."},
                         {"Surge Rate Active", "Rain drove the slow ones underground at {station}. {pay} if you move fast."},
                         {"Platform Obstruction", "Approx. 40 loiterers at {station}. None have valid tokens. {pay} flat."},
                         {"Late Express Held", "Train stuck outside {station} because the crowd is chewing on a bench. {pay}."},
                         {"Quiet Cleanup", "City Hall wants {station} spotless by 5 AM. No witnesses, no receipts. {pay}."},
                         {"High Demand Near You", "Three contractors quit {station} tonight. One left his boots. Payout now {pay}."},
                         {"Marcy (Dispatch)", "Take {station} for {pay}. I have cold lo mein and no patience for negotiations."},
                         {"Turnstile Jam", "Something with three arms is wedged in gate four at {station}. {pay}."},
                         {"Track Level Alert", "{station} smells like August. Go down, thin the crowd, collect {pay}."},
                         {"Bonus Available", "Clear {station} without cracking a single mosaic tile and keep the full {pay}."},
                         {"Contract Offered", "Unsanctioned congregation on the harbour side of {station}. {pay} pre-tax."},
                         {"Contractor Ghosted", "Literally, we think. {station} is still open at {pay}. Bring extra shells."},
                         {"Mezzanine Spill", "Crowd moved upstairs near the newsstand at {station}. {pay}, bring boots."},
                         {"Marcy (Dispatch)", "Someone at {station} tried to eat a payphone. {pay} to end the call."},
                         {"Midnight Overtime", "{station} needs sweeping before the early bakers show up. {pay} on exit."},
                         {"Customer Complaint", "A rat filed a noise complaint at {station}. Go handle the crowd for {pay}."},
                         {"Express Bypass", "Trains are skipping {station} until the screaming drops below 80 dB. {pay}."},
                         {"Fresh Arrival", "Local train just dumped a full car at {station}. None bought transfers. {pay}."},
                         {"Marcy (Dispatch)", "{station}. {pay}. Do not use rockets near the tile sign, the mayor likes it."},
                         {"Bio-Logistics Gig", "Short-term crowd reduction at {station}. {pay}. Towels not provided."},
                         {"Standby Cleared", "You are 2 blocks from {station}. Go earn {pay} before rent clears Friday."},
                         {"Final Call Tonight", "{station} is still red on my screen. {pay}, and I will waive the app login fee."}};
const int HH_NOTE_N = 24;
const Str HH_NAGS[] = {"You have been idle 20 minutes. Your Contractor Readiness Score is now C-minus.", "Marcy here. I can see you doing donuts on the Ring. The subway is not clearing itself.",
                       "Ignoring a shift lowers your rating. So does dying, so try to thread the needle.", "Reminder: unaccepted gigs trigger a $3.50 Missed Opportunity Convenience Fee.",
                       "Another guy passed because he only has one arm left. What is your excuse?", "The zombies at Nest Court just figured out the stairs. Just letting you know.",
                       "We spent $400 on your promotional windbreaker. Least you can do is check in.", "Your rent is due in four days and the undead are offering overtime.",
                       "No pressure. If nobody goes down there, we just blame a signal malfunction.", "Still there, Dex? Tap Accept before I have to call the guy with the leaf blower."};
const Str HH_TERMS[] = {"1. You are an independent contractor, not an employee, victim, or municipal liability.", "2. All teeth marks sustained on platform property are classified as minor wardrobe wear.",
                        "3. Contractor supplies own shotgun, boots, tetanus shot, and reasonable sense of closure.", "4. Being eaten alive constitutes voluntary shift abandonment and forfeits bonus pay.",
                        "5. Subway tiles are historic property; rocket damage is billed at $140 per square foot.", "6. Any zombie still twitching after sign-off is considered an incomplete deliverable.",
                        "7. Disputes are settled by binding arbitration in a basement nobody wants to enter.", "8. Do not discuss underground staffing with reporters, cops, or your mother.",
                        "9. A 12% platform fee funds server uptime, dispatch coffee, and one leather sofa.", "10. By unfolding this phone, you waive your right to a pulse, pension, or parking spot."};
struct Review {
  int stars;
  Str user, text;
};
const Review HH_REVIEWS[] = {{5, "sal_from_queens", "Paid my rent in one night. Lost a shoe to a guy in a trenchcoat, still came out $180 ahead."},
                             {1, "ron_cpa_77", "Thought this was an accounting temp agency. Now I owe $400 for a cracked column at Silk Steps."},
                             {3, "tina_w46", "Decent payout once you buy the shotgun. App keeps charging me $4 to log in on my own phone."},
                             {2, "danny_blades", "Chain saw ran dry halfway through a conductor. Support told me to file a ticket by fax."},
                             {5, "mikey_2am", "Better than driving a cab. Nobody tells me which avenue to take, they just groan and explode."},
                             {1, "carol_upper_e", "I was waiting for the local and a man in sneakers fired a rocket past my umbrella. Unacceptable."},
                             {4, "vinnie_b_02", "Great cardio. Deducted one star because Marcy billed me $22 for blood on a vending machine."},
                             {2, "artie_fixit", "Showed up with a bat like the FAQ said. FAQ was written by somebody who never met a brute."},
                             {5, "kendra_night", "Cash hits fast, hours are flexible, and my landlord stopped asking where the money comes from."},
                             {1, "pete_no_signal", "App crashed while three track workers chewed my jacket. Got a 2-star rating for poor attitude."},
                             {4, "eddie_bronx", "The train between stations is cleaner than the daytime local. Only smells faintly of fuel."},
                             {1, "herb_53rd", "THOUGHT THIS WAS CROSSWORDS. WENT DOWN TO THE WEIR IN SLIPPERS. KEEPING THE BAT THOUGH."}};
const Note HH_KINDS[] = {{"Straphanger", "Still clutching a folded tabloid. Walks at exact Lowmarket sidewalk speed."},
                         {"Door Catcher", "Heard the chimes from half a block away and will not miss this train."},
                         {"Three-Seater", "Takes up three seats and most of a stairway. Slow, stubborn, hits like a cab."},
                         {"Tunnel Spitter", "Clears his throat from forty feet out. Worse than the ceiling drip at Nest Court."},
                         {"Fare Crawler", "Lost both legs, still refuses to pay $1.50. Check the floor before reloading."},
                         {"Gasbag", "Ate a questionable midnight hot dog in 2081 and never forgave anybody. Keep back."},
                         {"Union Hardhat", "Steel cap, bright vest, forty years of seniority. Body shots just annoy him."},
                         {"The Conductor", "Still pointing at the zebra board with one hand and throwing punches with the other."}};
const Note HH_ASK[] = {{"Is this legal", "It is independent contracting. See line 1."},
                       {"What are they", "Riders. Some of them since 1978."},
                       {"Is there dental", "Yours or theirs."},
                       {"I want a raise", "You want a token. We reimburse neither."},
                       {"Who had this job before me", "Kevin. We do not discuss Kevin."},
                       {"Sorry about the tiles", "Sorry is not a grout color."},
                       {"Are you at the office", "I am at a folding table with four monitors and a fax machine. So, yes."},
                       {"Can I bring a friend", "You can bring him. I pay per head, and I count carefully."}};
const int HH_ASK_N = 8;

Str huntFill(const Str &s, int station, long pay) {
  Str o = s;
  const Str a = "{station}", b = "{pay}", q = under::stationName(station), p = "$" + ::HAL::commas(pay);
  for (int i = find(o, a); i >= 0; i = find(o, a, i + len(q))) o = sub(o, 0, i) + q + sub(o, i + len(a));
  for (int i = find(o, b); i >= 0; i = find(o, b, i + len(p))) o = sub(o, 0, i) + p + sub(o, i + len(b));
  return o;
}
Str nightTime() {  // the clock of the city, not the one of the phone
  const int h = int(::HAL::gEnv.hour) % 24, m = int(::fmodf(::HAL::gEnv.hour, 1) * 60) % 60;
  return str((h + 11) % 12 + 1) + ":" + two(m) + (h < 12 ? " AM" : " PM");
}
Str clockText(num sec) {
  const int s = imax(0, int(ceil(sec)));
  return str(s / 60) + ":" + two(s % 60);
}
struct Place {  // moves and scales what is drawn until the end of the block
  num x, y, s;
  Place(num px, num py, num k) : x(tX), y(tY), s(tS) {
    tX += px * tS;
    tY += py * tS;
    tS *= k;
  }
  ~Place() {
    tX = x;
    tY = y;
    tS = s;
  }
};
struct Stop_ {  // a station as he would find it now
  num x = 0, z = 0, d = 0;
  bool open = false;  // it has stairs of its own
};
Vec<Stop_> stops, plan;  // plan: x and z on the drawing of the line, which does not care where he is
num stopsT = 0;
static constexpr int halLoop[][2] = {
  {356,425}, {246,425}, {137,425}, {82,370}, {82,199}, {184,199},
  {286,199}, {388,199}, {490,199}, {580,199}, {641,260}, {524,260},
  {407,260}, {284,260}, {366,342}, {563,342}, {480,425}
};
static_assert(sizeof(halLoop)/sizeof(*halLoop) == H_STOP_N, "one dot per surveyed station");
void huntStops() {
  stopsT -= dtNow;
  const int n = under::stationCount();
  if (stopsT > 0 && len(stops) == n) return;
  stopsT = .5;
  stops.resize(size_t(n));
  const bool redraw = len(plan) != n;
  if (redraw) plan.resize(size_t(n));
  for (int i = 0; i < n; i++) {
    float yaw = 0;
    const ::HAL::vec3 e = under::entrance(i, ::HAL::hero.p, yaw);
    stops[i].x = e.x;
    stops[i].z = e.z;
    stops[i].d = ::hypotf(e.x - ::HAL::hero.p.x, e.z - ::HAL::hero.p.z);
    stops[i].open = under::entranceNear(e, 2) == i;
    if (!redraw) continue;
    plan[i].x = halLoop[i][0];
    plan[i].z = halLoop[i][1];
  }
}
Str farText(num m) {
  return m < 40 ? Str("right here") : str(int(m / 5 + .5)*5) + " m";
}

// ---- drawings: small parts ----
void star5(num x, num y, num r, int c, num full, int off, num a = 1) {  // full 0..1 from the left
  for (int i = 0; i < 10; i++) {
    const num t0 = -PI * .5 + i * PI / 5, t1 = t0 + PI / 5, r0 = i & 1 ? r * .46 : r, r1 = i & 1 ? r : r * .46, ax = cos(t0) * r0, ay = sin(t0) * r0, bx = cos(t1) * r1, by = sin(t1) * r1;
    const num at = ((ax + bx) * .33 / r + 1) * .5;
    tri(x, y, x + ax, y + ay, x + bx, y + by, at <= full ? c : off, a);
    ln(x + ax, y + ay, x + bx, y + by, r * .12, at <= full ? c : off, a);
  }
}
void starRow(num x, num y, num r, num v, int c, int off) {
  for (int i = 0; i < 5; i++) star5(x + i * r * 2.5, y, r, c, sat(v - i), off);
}
void skullet(num x, num y, num r, int c, int hole, num a = 1) {
  disc(x, y - r * .16, r * .84, c, a);
  rr(x - r * .48, y + r * .28, r * .96, r * .66, r * .2, c, a);
  disc(x - r * .36, y - r * .06, r * .25, hole, a);
  disc(x + r * .36, y - r * .06, r * .25, hole, a);
  tri(x, y + r * .16, x - r * .12, y + r * .38, x + r * .12, y + r * .38, hole, a);
  for (int i = -1; i < 2; i++) ln(x + i * r * .25, y + r * .66, x + i * r * .25, y + r * .92, r * .09, hole, a);
}
// The mark of the house: a skull in a tie, with a sight in one eye. Units of a 92 square.
void huntMark(num t) {
  glow(46, 38, 46, HC_LIME, .30);
  // tie and collar
  const Vec<num> l = {22, 92, 30, 69, 46, 76, 46, 92}, r = {70, 92, 62, 69, 46, 76, 46, 92};
  poly(l, 0xd9d2c0, 1, 1);
  poly(r, 0xf4eedf, 1, 1);
  const Vec<num> knot = {40, 71, 52, 71, 49.5, 79, 42.5, 79}, tail = {42.8, 79, 49.2, 79, 53, 92, 39, 92};
  poly(tail, 0xd9341f, 1, 1);
  poly(knot, HC_RED, 1, 1.4);
  ln(43, 84, 51, 88, 1.8, 0xf7b51c);
  // the skull
  grad(18, 9, 56, 49, 27, 0xfffaec, 0xe3d7b8);
  grad(29, 44, 34, 25, 8, 0xefe4c8, 0xcbbd98);
  disc(20.5, 40, 4, 0xe3d7b8);
  disc(71.5, 40, 4, 0xe3d7b8);
  disc(33, 37, 9.4, 0x1c1512);
  disc(33, 37, 9.4, HC_RED, .10);
  disc(59.5, 37, 10.4, 0x1c1512);
  const num z = 1 + .06 * sin(t * 3);
  ring(59.5, 37, 6.8 * z, 1.9, HC_LIME);
  for (int i = 0; i < 4; i++) ln(59.5 + cos(i * PI * .5) * 5 * z, 37 + sin(i * PI * .5) * 5 * z, 59.5 + cos(i * PI * .5) * 11 * z, 37 + sin(i * PI * .5) * 11 * z, 1.7, HC_LIME);
  disc(59.5, 37, 1.5, HC_LIME);
  disc(34.5, 37.5, 2.6, HC_RED);
  glow(34.5, 37.5, 9, HC_RED, .6);
  tri(46, 46, 42.6, 53, 49.4, 53, 0x2a201a);
  for (int i = 0; i < 5; i++) ln(35.2 + i * 5.4, 59, 35.2 + i * 5.4, 66, 1.5, 0x4a3b2c);
  ln(33, 61.8, 59, 61.8, 1.2, 0x4a3b2c, .8);
  ln(27, 17, 33, 24, 1.3, 0xa8987a);
  ln(33, 24, 31, 28, 1.3, 0xa8987a);
}
int zc(int c) { return huntDark ? 0x0b0908 : c; }
void zEye(num x, num y, num r, int c, num lid = .3) {
  disc(x, y, r * 1.55, zc(0x241a18));
  if (huntDark) {
    disc(x, y, r * .55, c, .30);
    return;
  }
  disc(x, y, r, 0xefe9c9);
  disc(x + r * .1, y + r * .1, r * .62, c);
  disc(x + r * .1, y + r * .1, r * .24, 0x120b08);
  disc(x - r * .28, y - r * .34, r * .2, WHITE);
  ln(x - r * 1.2, y - r * (1.0 - lid), x + r * 1.2, y - r * (1.0 - lid * .6), r * .62, zc(0x3b2f28));
}
void zMouth(num x, num y, num w, num h, int teeth, int gum = 0x4a1210) {
  rr(x - w * .5, y - h * .5, w, h, h * .42, zc(gum));
  if (huntDark) return;
  for (int i = 0; i < teeth; i++) {
    const num u = (i + .5) / teeth, tx = x - w * .5 + w * u, q = w / teeth;
    if (i % 4 != 2) rr(tx - q * .38, y - h * .5, q * .76, h * (.30 + .10 * (i % 3)), q * .2, 0xe8dcae);
    if (i % 3 != 1) rr(tx - q * .34, y + h * (.18 - .06 * (i & 1)), q * .68, h * .30, q * .2, 0xd6c795);
  }
}
void zHead(num x, num y, num w, num h, int c) {
  grad(x - w * .5, y - h * .5, w, h * .78, w * .46, zc(lit(c, 1.18)), zc(lit(c, .92)));
  grad(x - w * .38, y - h * .04, w * .76, h * .54, w * .26, zc(lit(c, 1.0)), zc(lit(c, .70)));
  if (huntDark) return;
  disc(x - w * .27, y + h * .10, w * .12, lit(c, .72), .7);
  disc(x + w * .27, y + h * .10, w * .12, lit(c, .66), .7);
}
void zScar(num x, num y, num L, num a) {
  if (huntDark) return;
  const num c = cos(a), s = sin(a);
  ln(x - c * L, y - s * L, x + c * L, y + s * L, 1.5, 0x7a1f18);
  for (int i = -1; i < 2; i++) ln(x + c * i * L * .55 - s * 2, y + s * i * L * .55 + c * 2, x + c * i * L * .55 + s * 2, y + s * i * L * .55 - c * 2, .9, 0x2a1210);
}
void zHand(num x, num y, num r, num a, int c) {  // fingers along a
  const num s = sin(a), k = cos(a);
  for (int i = 0; i < 4; i++) {
    const num o = (i - 1.5) * r * .46, bx = x - s * o, by = y + k * o, L = r * (1.35 + (i == 1 || i == 2 ? .25 : 0));
    ln(bx, by, bx + k * L, by + s * L, r * .42, zc(lit(c, .92 - .05 * i)));
    if (!huntDark) ln(bx + k * L * .95, by + s * L * .95, bx + k * L * 1.1, by + s * L * 1.1, r * .22, 0x4a3a2a);
  }
  disc(x, y, r * .95, zc(c));
}
// One of the eight, in a frame from -50 to 50 each way. The caller cuts off what sticks out.
void mugshot(int kind, num t) {
  const num sway = sin(t * 1.3 + kind * 2.1) * 1.6, jaw = 1 + .16 * sin(t * 2.7 + kind);
  const int wall_[] = {0x31574f, 0x6e3a2c, 0x4a4a5c, 0x2d4a22, 0x5a4a34, 0x5c5a20, 0x37475c, 0x5a1f1c};
  grad(-50, -50, 100, 100, 0, huntDark ? 0x3a332d : lit(wall_[kind], 1.25), huntDark ? 0x231e1b : lit(wall_[kind], .55));
  for (int i = 1; i < 6; i++) ln(-50, -50 + i * 17, 50, -50 + i * 17, .8, BLACK, .16);
  for (int i = 0; i < 6; i++)
    for (int j = 0; j < 4; j++) ln(-50 + j * 30 + (i & 1) * 15, -49 + i * 17, -50 + j * 30 + (i & 1) * 15, -34 + i * 17, .8, BLACK, .16);
  if (kind == 0) {  // a commuter on his strap, with the paper
    ln(33, -52, 33, -36, 2.4, zc(0x9a968c));
    ring(33, -30, 7, 2.6, zc(0xd8d4c8));
    ln(24, 34, 37, 2, 11, zc(0x4c5560));
    ln(37, 2, 34, -20, 9, zc(0x4c5560));
    zHand(33.5, -25, 5.4, -PI * .5, 0x9db08a);
    const Vec<num> coat = {-42, 52, -32, 24, -8, 17, 12, 17, 32, 24, 40, 52};
    poly(coat, zc(0x4c5560), 1, 1);
    const Vec<num> shirt = {-9, 17, 13, 17, 2, 44};
    poly(shirt, zc(0xd8d2be), 1, 1);
    ln(2, 22, 4, 44, 5, zc(0xb3352a));
    zHead(sway, -7, 40, 50, 0x9db08a);
    grad(-21 + sway, -34, 42, 15, 9, zc(0x4a3c30), zc(0x33281f));
    ln(-20 + sway, -25, -21 + sway, -8, 4, zc(0x3a2e24));
    zEye(-8 + sway, -9, 4.4, 0xd8c23a, .7);
    zEye(9 + sway, -9, 4.4, 0xd8c23a, .5);
    ln(sway + 1, -5, sway + 2, 1, 2, zc(0x7a8a68));
    zMouth(1 + sway, 8, 17, 6 * jaw, 6);
    zScar(-11 + sway, 3, 5, .9);
    Place p(-22, 34, 1);
    quad(-20, -10, 14, -15, 18, 12, -17, 17, zc(0xe9e2cc));
    if (!huntDark) {
      ln(-15, -5, 9, -8.5, 3.6, 0x2a2622);
      for (int i = 0; i < 4; i++) ln(-14.5 + i * .5, 1 + i * 3.6, -3 + i * .5, -.6 + i * 3.6, 1.1, 0x7d7668), ln(1 + i * .5, -1 + i * 3.6, 12 + i * .5, -2.6 + i * 3.6, 1.1, 0x7d7668);
      rr(1, -2.4, 10, 7, 0, 0xa8a08c);
    }
    zHand(-17, 6, 5, .2, 0x9db08a);
  } else if (kind == 1) {  // fingers in the closing door
    for (int i = 0; i < 6; i++) ln(-50, -38 + i * 14, -30 + 8 * sin(t * 9 + i * 2), -38 + i * 14, 2, zc(0xf3b98a), .5);
    const Vec<num> hood = {-40, 52, -30, 18, -8, 6, 20, 10, 32, 28, 34, 52};
    poly(hood, zc(0xb23a2c), 1, 1);
    disc(-1 + sway, -10, 27, zc(0x8f2c20));
    zHead(4 + sway, -9, 37, 48, 0xa9b59a);
    grad(-15 + sway, -33, 38, 13, 8, zc(0x2a211c), zc(0x1c1512));
    rr(-15 + sway, -24, 38, 7, 2, zc(0xf1ead6));
    ln(-15 + sway, -20.5, 23 + sway, -20.5, 1.6, zc(0x2f6fe8));
    zEye(-3 + sway, -10, 5, 0xff5a2a, .1);
    zEye(13 + sway, -10, 5, 0xff5a2a, .1);
    zMouth(6 + sway, 8, 20, 13 * jaw, 7);
    ln(10, 40, 30, 24, 11, zc(0x9c3224));
    grad(38, -52, 14, 104, 0, zc(0xb9bec4), zc(0x7c828a));
    rr(35, -52, 4, 104, 0, zc(0x1a191c));
    zHand(33, 22, 5.6, -.2, 0xa9b59a);
    zHand(34, -20, 5.2, .15, 0xa9b59a);
  } else if (kind == 2) {  // three seats wide
    grad(-58, 2, 116, 70, 34, zc(0x9aa48e), zc(0x6e7a66));
    grad(-34, 12, 68, 60, 12, zc(0xe3dcc6), zc(0xb0a68c));
    ln(-28, 16, -22, 2, 8, zc(0xd8d0b8));
    ln(28, 16, 22, 2, 8, zc(0xd8d0b8));
    if (!huntDark) disc(8, 34, 9, 0x8a2a1c, .7), disc(14, 41, 5, 0x8a2a1c, .7), disc(-14, 28, 4, 0xb58a2a, .6);
    ln(-46, 20, -40, 10, 1.6, zc(0x5a6a58));
    ln(46, 24, 41, 12, 1.6, zc(0x5a6a58));
    rr(-17, -8, 34, 20, 9, zc(0x7f8c76));
    zHead(sway * .6, -17, 30, 36, 0x9aa48e);
    ln(-12 + sway * .6, -25, 12 + sway * .6, -23, 4, zc(0x5c6a54));
    zEye(-6 + sway * .6, -19, 3, 0xe0b02a, .7);
    zEye(6.5 + sway * .6, -19, 3, 0xe0b02a, .7);
    zMouth(sway * .6, -6, 17, 7 * jaw, 5);
    if (!huntDark) rr(-7 + sway * .6, -10, 3, 7, 1, 0xf0e6bc), rr(4.4 + sway * .6, -10, 3, 7, 1, 0xf0e6bc);
    zHand(-38, 44, 9, -.9, 0x8f9a82);
    zHand(38, 44, 9, -2.2, 0x8f9a82);
  } else if (kind == 3) {  // about to clear his throat
    const num gulp = 1 + .10 * sin(t * 3.1);
    const Vec<num> coat = {-38, 52, -28, 28, 0, 20, 28, 28, 38, 52};
    poly(coat, zc(0x6a6048), 1, 1);
    if (!huntDark) glow(0, 22, 30, 0xb8ff3a, .55);
    disc(0, 21, 15 * gulp, zc(0xa8c25a));
    disc(-5, 16, 4, zc(0xd8f08a), .7);
    zHead(sway, -12, 38, 50, 0x93a66e);
    disc(-10 + sway, -34, 4, zc(0x7c9058));
    disc(6 + sway, -36, 5, zc(0x869a60));
    disc(14 + sway, -28, 3, zc(0x7c9058));
    zEye(-9 + sway, -16, 4.6, 0x8fd62a, .4);
    zEye(9 + sway, -16, 4.6, 0x8fd62a, .4);
    rr(-11 + sway, -4, 22, 19 * jaw, 9, zc(0x35140f));
    if (!huntDark) {
      rr(-8 + sway, 2, 16, 12 * jaw, 6, 0x9ae02a);
      for (int i = 0; i < 5; i++) rr(-9 + i * 3.9 + sway, -3.5, 2.8, 4 + (i & 1) * 1.6, 1, 0xe8dcae);
      for (int i = 0; i < 4; i++) {
        const num u = fmod(t * .55 + i * .27, 1), dx = -8 + i * 5.2 + sway;
        ln(dx, 12, dx, 13 + 16 * u, 2.6, 0xb6f03a);
        disc(dx, 14 + 34 * u, 2.4 * (1 - u * .5), 0xc8ff4a);
      }
    }
  } else if (kind == 4) {  // under the turnstile
    grad(-52, -40, 26, 92, 4, zc(0xa9adb2), zc(0x5c6066));
    rr(-46, -32, 14, 9, 2, zc(0x1d1c20));
    if (!huntDark) disc(-39, -27.5, 2.4, HC_RED), glow(-39, -27.5, 8, HC_RED, .5 + .4 * sin(t * 5));
    ln(-28, -20, 48, -26, 6, zc(0xd6d9dc));
    ln(-28, -21.5, 48, -27.5, 1.6, zc(0xffffff), .7);
    ln(-28, -18, -2, 6, 6, zc(0xb4b8bc));
    ln(-14, 26, -30, 44, 11, zc(0x5a4a6a));
    ln(30, 26, 38, 44, 11, zc(0x5a4a6a));
    grad(-14, 12, 46, 40, 14, zc(0x6a5a7a), zc(0x46395a));
    zHead(9 + sway, 10, 37, 44, 0xa5ad98);
    for (int i = 0; i < 7; i++) ln(-8 + i * 5.6 + sway, -10 + fabs(i - 3.0) * 1.4, -11 + i * 6.6 + sway + 1.5 * sin(t * 1.7 + i), 5 + (i == 0 || i == 6 ? 18 : -2 + (i & 1) * 4), 5, zc(0x3a2c22));
    zEye(1 + sway, 9, 4.4, 0xe8d24a, .1);
    zEye(17 + sway, 9, 4.4, 0xe8d24a, .1);
    zMouth(9 + sway, 24, 16, 8 * jaw, 5);
    zHand(-32, 43 + 2 * sin(t * 2), 7, PI * .62, 0x9aa38c);
    zHand(40, 43 + 2 * cos(t * 2), 7, PI * .42, 0x9aa38c);
  } else if (kind == 5) {  // full of gas
    const num puff = 1 + .035 * sin(t * 2.4);
    for (int i = 0; i < 6; i++) glow(-40 + i * 16 + 5 * sin(t * .7 + i), -34 + 9 * sin(i * 2.3 + t * .5), 20, 0xd2d83a, huntDark ? .12 : .34);
    grad(-46, 14, 92, 60, 34, zc(0x5a7aa0), zc(0x34507a));
    for (int i = 0; i < 3; i++) disc(0, 27 + i * 10, 1.8, zc(0xf0ead8));
    if (!huntDark) quad(-4, 28, 4, 28, 7, 38, -7, 38, 0xc2c088);
    disc(0, -6, 33 * puff, zc(0xb9bb66));
    disc(-8, -14, 21 * puff, zc(0xc9cb78), .8);
    if (!huntDark) {
      disc(-24, 2, 8, 0xa0a050, .8);
      disc(24, 2, 8, 0x98984a, .8);
      for (int i = 0; i < 5; i++) disc(-20 + i * 9.7, -26 + fabs(i - 2.0) * 3, 2.1 + (i % 2), 0x9a9c42);
    }
    zEye(-10, -9, 3.6, 0xd86a2a, .5);
    zEye(11, -9, 3.6, 0xd86a2a, .5);
    zMouth(1, 8, 15, 6 * jaw, 4);
    zHand(31, 39, 6, -2.6, 0xb4b660);
    ln(18, 33, 40, 27, 9, zc(0xd9a35a));
    ln(17, 31.5, 41, 25, 5, zc(0xb5452e));
    if (!huntDark)
      for (int i = 0; i < 5; i++) ln(20 + i * 4, 31 - i * 1.2 + (i & 1) * 1.6, 22 + i * 4, 31 - i * 1.2 - (i & 1) * 1.6 + .8, 1.4, 0xf7c51c);
  } else if (kind == 6) {  // forty years of seniority
    const Vec<num> vest = {-46, 52, -36, 24, -10, 16, 12, 16, 36, 24, 46, 52};
    poly(vest, zc(0xff7a1c), 1, 1);
    ln(-24, 20, -22, 52, 7, zc(0xe8f06a));
    ln(24, 20, 22, 52, 7, zc(0xe8f06a));
    ln(-40, 40, 40, 40, 6, zc(0xe8f06a));
    const Vec<num> sh = {-8, 16, 10, 16, 1, 34};
    poly(sh, zc(0x3a4250), 1, 1);
    zHead(sway, -2, 40, 48, 0x9aa79a);
    grad(-17 + sway, 6, 34, 17, 10, zc(0x8a8880), zc(0x5e5c56));
    zEye(-9 + sway, -5, 4.4, 0xe86a2a, .6);
    zEye(9 + sway, -5, 4.4, 0xe86a2a, .6);
    zMouth(sway, 11, 15, 6 * jaw, 5);
    grad(-24 + sway, -42, 48, 32, 20, zc(0xffd23a), zc(0xe09a12));
    rr(-29 + sway, -18, 58, 7, 3.5, zc(0xd98f10));
    rr(-4 + sway, -43, 8, 26, 4, zc(0xffe27a));
    disc(sway, -24, 6, zc(0x4a4a50));
    disc(sway, -24, 4.2, 0xfff6c8, huntDark ? .25 : 1);
    if (!huntDark) glow(sway, -24, 22, 0xfff0a8, .7), ln(-15 + sway, -36, -10 + sway, -29, 1.2, 0x8a5a08);
  } else {  // the boss of the line
    for (int i = 0; i < 9; i++) quad(-50 + i * 12, -50, -44 + i * 12, -50, -50 + i * 12, -34, -56 + i * 12, -34, zc(0xf3eedd));
    rr(-50, -34, 100, 2, 0, zc(0x15120f));
    if (!huntDark) glow(0, -8, 46, HC_RED, .35 + .15 * sin(t * 2));
    const Vec<num> coat = {-50, 52, -42, 22, -12, 13, 12, 13, 42, 22, 50, 52};
    poly(coat, zc(0x1d2a4c), 1, 1);
    for (int i = 0; i < 3; i++) disc(-7, 28 + i * 9, 2.2, zc(0xf3c54a)), disc(7, 28 + i * 9, 2.2, zc(0xf3c54a));
    ln(-40, 25, -26, 19, 5, zc(0xf3c54a));
    ln(40, 25, 26, 19, 5, zc(0xf3c54a));
    zHead(sway, -3, 40, 50, 0xb4b4a6);
    zEye(-9 + sway, -5, 5, 0xff2a14, .5);
    zEye(9 + sway, -5, 5, 0xff2a14, .5);
    if (!huntDark) glow(-9 + sway, -5, 15, 0xff2a14, .7), glow(9 + sway, -5, 15, 0xff2a14, .7);
    zMouth(sway, 12, 20, 9 * jaw, 7);
    ln(-13 + sway, 5, 13 + sway, 5, 3.4, zc(0x5a564c));
    const Vec<num> cap = {-26 + sway, -30, -20 + sway, -41, 20 + sway, -41, 26 + sway, -30, 21 + sway, -20, -21 + sway, -20};
    poly(cap, zc(0x24345c), 1, 1.5);
    rr(-22 + sway, -24, 44, 7, 1, zc(0x121a30));
    ln(-20 + sway, -16, 20 + sway, -16, 5, zc(0x0c1020));
    disc(sway, -31, 5.6, zc(0xf3c54a));
    if (!huntDark) txt("H", sway, -31, 7.5, 15, 0x24345c, 0);
    ln(46, 48, 38, 18, 10, zc(0x1d2a4c));
    disc(37, 10, 6, zc(0xf1ead8));
    ln(37, 8, 35, -14, 4.6, zc(0xf1ead8));
  }
}
void mugPhoto(int kind, num x, num y, num s, bool known) {  // cut to a square
  huntDark = !known;
  clip(x, y, s, s);
  {
    Place p(x + s * .5, y + s * .5, s / 100);
    mugshot(kind, S.t);
  }
  unclip();
  huntDark = false;
}
void marcyFace(num x, num y, num r, bool talks) {  // in a disc
  grad(x - r, y - r, r * 2, r * 2, r, 0x3b5a4a, 0x16241d);
  const num shut = fmod(S.t + 1.2, 4.3) < .12 ? 1 : 0, m = talks ? .5 + .5 * fabs(sin(S.t * 9)) : 0;
  Place p(x, y, r / 50);
  grad(-31, 27, 62, 21, 14, 0x6d2436, 0x4a1526);
  rr(-7, 18, 14, 16, 5, 0xd9a888);
  grad(-27, -35, 54, 56, 25, 0x2a2026, 0x171115);
  rr(-27, -8, 11, 29, 4, 0x1d161a);
  rr(16, -8, 11, 29, 4, 0x1d161a);
  grad(-17, -22, 34, 44, 16, 0xf0c4a2, 0xd9a182);
  grad(-18, -29, 36, 15, 6, 0x2e242a, 0x211a1f);
  ln(9, -28, 15, -16, 2.6, 0xb9b0b4);
  for (int i = -1; i < 2; i += 2) {
    rr(i * 8.4 - 7, -8, 14, 9.6, 4.6, 0xf6f1e4, .92);
    if (shut > 0) ln(i * 8.4 - 3.4, -3, i * 8.4 + 3.4, -3, 1.5, 0x3a2a22);
    else disc(i * 8.4 + .6, -2.6, 2.5, 0x3a2a22);
    ln(i * 8.4 - 4.6, -5, i * 8.4 + 4.6, -5, 2.6, 0xc99a7c);
    edge(i * 8.4 - 7.6, -8.6, 15.2, 10.8, 5, 1.9, 0xb0202c);
    ln(i * 14.6, -7, i * 18.6, -11, 2.4, 0xb0202c);
  }
  ln(-1.4, -4, 1.4, -4, 1.7, 0xb0202c);
  ln(1, 0, 2, 6, 1.6, 0xb98264);
  if (m > 0) rr(-4.5, 11 - m * 2, 9, 2.6 + m * 4, 2, 0x5a1014);
  else ln(-5, 12.6, 5.4, 11.4, 2.6, 0xb0202c);
  arc(0, -8, 27, 3, PI * 1.08, PI * 1.92, 0x8b9094);
  rr(-31, -9, 8, 16, 4, 0x3a3e42);
  ln(-27, 6, -15, 17, 1.8, 0x3a3e42);
  disc(-13, 17.5, 2.6, 0x15171a);
}

// ---- what happens to jobs and messages ----
void marcy(const Str &text, num wait = 1.6, bool quiet = false) {
  Later l;
  l.t = wait;
  l.quiet = quiet;
  l.text = text;
  hunt.later.push_back(l);
}
void huntSaid(bool mine, const Str &text) {
  Said s;
  s.mine = mine;
  s.text = text;
  s.when = nightTime();
  s.age = 0;
  if (len(hunt.talk) >= 40) cut(hunt.talk, 0);
  hunt.talk.push_back(s);
  hunt.atEnd = true;
}
void huntGo(int page) {
  if (page == hunt.page) return;
  hunt.page = page;
  hunt.pageT = hunt.slide = hunt.hold = 0;
  hunt.sliding = hunt.runs = false;
  huntRoll = Scroll();
  if (page == HP_TALK) hunt.atEnd = true;
}
bool huntTaken() { return under::job.state == under::Job::TAKEN; }
void huntAccept(int i) {
  if (i < 0 || i >= len(hunt.gig)) return;
  const Gig g = hunt.gig[i];
  under::job.state = under::Job::OFFERED;
  under::job.station = g.station;
  under::job.note = g.note;
  under::job.pay = g.pay;
  under::job.left = float(g.left);
  hunt.taken = g;
  if (!under::jobTake()) return;
  hunt.stamp = hunt.slide = 0;
  hunt.runs = hunt.sliding = false;
  blip(BL_COIN);
}
void huntNote(const Str &title, const Str &text, bool offer, num dur = 9) {
  Ping p;
  p.title = title;
  p.text = text;
  p.offer = offer;
  p.dur = dur;
  if (len(hunt.ping) > 2) cut(hunt.ping, 1);
  hunt.ping.push_back(p);
}

// ---- pieces of the pages ----
void huntWall() {  // white tile that has not been white for years
  rr(0, 0, 720, 840, 0, HC_WALL);
  for (int j = 0; j < 17; j++)
    for (int i = -1; i < 8; i++) {
      const num x = i * 98 + (j & 1) * 49, y = 48 + j * 46, k = hash(i + 9, j, 5);
      grad(x + 1.5, y + 1.5, 95, 43, 3, lit(HC_TILE, .92 + .22 * k), lit(HC_TILE, .78 + .18 * k));
    }
  grad(0, 44, 720, 260, 0, HC_WALL, HC_WALL, .35);
  glow(360, 60, 420, HC_LIME, .07);
  for (int i = 0; i < 3; i++) {  // something ran down
    const num x = 96 + i * 268, L = 60 + 70 * hash(i, 3, 1);
    ln(x, 640, x, 640 + L, 5, 0x4a130c, .5);
    disc(x, 640 + L, 4.5, 0x4a130c, .5);
  }
}
void huntCard(num x, num y, num w, num h, int c0 = HC_CARD, int c1 = HC_CARD2) {  // a time card
  shade(x, y + 6, w, h, 10, 16, BLACK, .55);
  grad(x, y, w, h, 10, c0, c1);
  edge(x, y, w, h, 10, 1.2, WHITE, .35);
}
void huntSign(num x, num y, num w, num h, const Str &s, bool hot = true) {  // enamel, as on the platform
  shade(x, y + 3, w, h, 5, 7, BLACK, .5);
  grad(x, y, w, h, 5, 0x24242a, 0x0e0e12);
  rr(x, y + h * .12, w, fmax(2, h * .035), 0, WHITE, .92);
  num z = h * .56;
  const int cutAt = find(s, "-");
  const Str a = cutAt > 0 ? sub(s, 0, cutAt) : s, b = cutAt > 0 ? sub(s, cutAt + 1) : Str();
  const num room = w - h * 1.25, need = tw(a, z) + (len(b) ? z * .34 + tw(b, z * .62) : 0);
  if (need > room) z *= room / need;
  const num wa = txt(a, x + h * .28, y + h * .58, z, 14.5, WHITE);
  if (len(b)) txt(b, x + h * .28 + wa + z * .34, y + h * .58 + z * .13, z * .62, 12.5, 0xc9c6c0);
  const num r = h * .25, cx = x + w - h * .52, cy = y + h * .57;
  disc(cx, cy, r, hot ? HC_RED : 0x5b5b62);
  skullet(cx, cy - r * .06, r * .66, WHITE, hot ? HC_RED : 0x5b5b62);
  for (int i = 0; i < 4; i++) disc(x + (i & 1 ? w - 6 : 6), y + (i > 1 ? h - 6 : 6 + h * .16), 1.7, 0x6a6a72);
}
void huntDanger(num x, num y, int n, num r = 10) {
  for (int i = 0; i < 5; i++) skullet(x + r + i * r * 2.25, y, r, i < n ? HC_RED : 0xcbbb98, i < n ? HC_CARD : 0xe9dcbe);
}
void huntLabel(const Str &s, num x, num y, int align = -1) { txt(s, x, y, 12, 12, HC_FADE, align, 1, .08); }
void huntClock(num x, num y, num r, num u, int c, int back) {
  ring(x, y, r, 3.4, back, .5);
  arc(x, y, r, 3.4, -PI * .5, -PI * .5 + TAU * sat(u), c);
}
void huntBell(num x, num y, bool off, int c) {
  grad(x - 8, y - 10, 16, 16, 8, c, c);
  rr(x - 8, y - 3, 16, 9, 2, c);
  rr(x - 11, y + 5, 22, 3.4, 1.7, c);
  disc(x, y + 11, 3, c);
  if (off) {
    ln(x - 12, y - 11, x + 12, y + 13, 6, HC_WALL);
    ln(x - 12, y - 11, x + 12, y + 13, 2.8, HC_RED);
  }
}
void huntMute() {
  hunt.mute = !hunt.mute;
  say(hunt.mute ? "Muted. Marcy knows." : "Notifications are back on");
  if (hunt.mute) marcy("You muted me. I have a landline, a fax and your home address.", 5);
}
void huntHead() {
  grad(0, 0, 720, 112, 0, 0x0c0a09, 0x16120f, .97);
  ln(0, 112, 720, 112, 1.6, HC_LIME, .55);
  {
    Place p(16, 53, .58);
    huntMark(S.t);
  }
  const num buzz = fmod(S.t, 7.3) < .10 || fmod(S.t + 1.7, 11) < .06 ? .45 : 1;  // the tube is on its way out
  for (int i = 0; i < 4; i++) glow(108 + i * 46, 72, 44, HC_LIME, .20 * buzz);
  txt("HEADHUNT", 80, 72, 31, 20, HC_LIME, -1, .30 * buzz, .05, 3);
  txt("HEADHUNT", 80, 72, 31, 16, mix(0x5c7020, 0xe2ff86, buzz), -1, 1, .05);
  txt("Temp work for people with shotguns.", 81, 97, 13.5, 10.5, HC_DIM);
  const num v = under::career.stars;
  starRow(506, 71, 9.5, v, HC_GOLD, 0x4a4038);
  txt(fix(v, 1), 632, 71, 19, 14, PAPER);
  txt("contractor rating", 497, 97, 12.5, 10.5, HC_DIM);
  const bool h = ::HAL::IFone::held(660, 52, 52, 52);
  if (h) disc(686, 79, 23, WHITE, .10);
  huntBell(686, 78, hunt.mute, hunt.mute ? HC_DIM : PAPER);
  if (tap(660, 52, 52, 52)) {
    blip(BL_TAP);
    huntMute();
  }
}
void huntTabs() {
  grad(0, 750, 720, 90, 0, 0x14100e, 0x0a0807);
  ln(0, 750, 720, 750, 1, WHITE, .12);
  const num w = 720 / 7.0;
  hunt.look = damp(hunt.look, hunt.page, 16, dtNow);
  rr(hunt.look * w + 18, 749, w - 36, 4, 2, HC_LIME);
  glow(hunt.look * w + w * .5, 752, 46, HC_LIME, .30);
  for (int i = 0; i < HP_N; i++) {
    const num x = (i + .5) * w, y = 775;
    const bool on = hunt.page == i, d = ::HAL::IFone::held(i * w, 752, w, 60);
    const int c = on ? HC_LIME : d ? PAPER : HC_DIM, bg = 0x110d0c;
    if (i == HP_JOBS) {
      rr(x - 13, y - 9, 26, 18, 3, c);
      disc(x - 13, y, 3.6, bg);
      disc(x + 13, y, 3.6, bg);
      ln(x - 5, y - 3, x + 6, y - 3, 2, bg);
      ln(x - 5, y + 3, x + 3, y + 3, 2, bg);
    } else if (i == HP_LINE) {
      ln(x - 13, y + 5, x - 3, y - 4, 3.4, c);
      ln(x - 3, y - 4, x + 13, y - 4, 3.4, c);
      for (int k = 0; k < 3; k++) disc(x - 13 + k * 13, y + (k ? -4 : 5), 4.6, c), disc(x - 13 + k * 13, y + (k ? -4 : 5), 2, bg);
    } else if (i == HP_KINDS) skullet(x, y, 11, c, bg);
    else if (i == HP_ME) {
      rr(x - 11, y - 10, 22, 20, 3, c);
      disc(x - 4, y - 3, 3.4, bg);
      rr(x - 8, y + 2, 8, 4.6, 2.3, bg);
      ln(x + 3, y - 3, x + 7, y - 3, 1.8, bg);
      ln(x + 3, y + 2, x + 7, y + 2, 1.8, bg);
    } else if (i == HP_TALK) {
      rr(x - 13, y - 10, 26, 17, 6, c);
      tri(x - 7, y + 5, x + 1, y + 5, x - 7, y + 12, c);
      for (int k = -1; k < 2; k++) disc(x + k * 6, y - 1.5, 1.9, bg);
    } else if (i == HP_STARS) star5(x, y + 1, 12, c, 1, c);
    else {
      rr(x - 9, y - 11, 18, 22, 2, c);
      for (int k = 0; k < 4; k++) ln(x - 5, y - 6 + k * 4, x + (k == 3 ? 1 : 5), y - 6 + k * 4, 1.4, bg);
    }
    txt(HP_NAME[i], x, 801, 13.5, on ? 13.5 : 11, c, 0);
    const int n = i == HP_JOBS ? (huntTaken() ? 0 : len(hunt.gig)) : i == HP_TALK ? hunt.unread : 0;
    if (n > 0 && !on) {
      disc(x + 17, y - 10, 9, HC_RED);
      txt(str(n), x + 17, y - 10, 12, 14, WHITE, 0);
    }
    if (tap(i * w, 752, w, 60)) {
      blip(BL_TAP);
      huntGo(i);
    }
  }
}

// ---- Jobs ----
void huntSlide(num x, num y, num w, num h) {  // Enter does it too
  const num kw = 206, room = w - kw - 12;
  if (struck(x + 6 + hunt.slide * room, y, kw, h)) {
    hunt.sliding = true;
    hunt.slideX = P.x - hunt.slide * room;
  }
  if (hunt.sliding) {
    if (P.down) hunt.slide = sat((P.x - hunt.slideX) / room);
    else {
      hunt.sliding = false;
      if (!P.drag) hunt.wiggle = 1;
      if (hunt.slide > .8) hunt.runs = true;
      P.up = false;
    }
  }
  if (uiOn && (hasKey(KEY_ENTER) || hasKey(KEY_A))) hunt.runs = true;
  if (hunt.runs) hunt.slide = fmin(1, hunt.slide + dtNow * 3.4);
  else if (!hunt.sliding) hunt.slide = damp(hunt.slide, 0, 12, dtNow);
  hunt.wiggle = fmax(0, hunt.wiggle - dtNow * 1.6);
  const num s = sat(hunt.slide + .10 * hunt.wiggle * fabs(sin(hunt.wiggle * 9))), kx = x + 6 + s * room;
  rr(x, y, w, h, h * .5, 0x1b1512);
  rr(x, y, kx + kw * .5 - x, h, h * .5, 0x5d7a12, .75);
  edge(x, y, w, h, h * .5, 1.5, BLACK, .5);
  const num a = sat(1 - s * 2.2);
  for (int i = 0; i < 3; i++) {
    const num q = .35 + .65 * sat(sin(S.t * 4.4 - i * .9)), cx = x + kw + 30 + i * 17 + s * room;
    ln(cx, y + h * .5 - 9, cx + 9, y + h * .5, 4, HC_LIME, q * a);
    ln(cx + 9, y + h * .5, cx, y + h * .5 + 9, 4, HC_LIME, q * a);
  }
  txt("slide to accept", x + w - 30, y + h * .5 - 8, 19, 11.5, PAPER, 1, .92 * a);
  txt("or press Enter", x + w - 30, y + h * .5 + 15, 13, 10.5, HC_DIM, 1, .9 * a);
  glow(kx + kw * .5, y + h * .5, kw * .62, HC_LIME, .16 + .10 * sin(S.t * 3.2));
  shade(kx, y + 9, kw, h - 12, h * .5, 8, BLACK, .5);
  grad(kx, y + 6, kw, h - 12, h * .5, hunt.sliding ? 0xe6ff8c : 0xdcfc62, 0xa8d420);
  edge(kx, y + 6, kw, h - 12, h * .5, 1.5, WHITE, .5);
  txt("ACCEPT", kx + kw * .5, y + h * .5, 31, 17, HC_TYPE, 0, 1, .03);
  if (hunt.runs && hunt.slide >= 1) huntAccept(0);
}
void huntMarcyCard(num x, num y, num w, num h) {
  rr(x, y, w, h, 14, 0x0d0b0a, .72);
  edge(x, y, w, h, 14, 1, WHITE, .10);
  marcyFace(x + 42, y + h * .5, 29, false);
  const Str s = len(hunt.talk) ? last(hunt.talk).text : Str("Take a shift or do not. I get paid either way.");
  txt("Marcy, night dispatch", x + 86, y + 21, 14, 13, HC_LIME);
  const Vec<Str> l = wrapTxt(s, 15.5, w - 112);
  for (int i = 0; i < imin(len(l), int((h - 34) / 21)); i++) txt(l[i], x + 86, y + 44 + i * 21, 15.5, 10.4, PAPER);
  if (tap(x, y, w, h)) {
    blip(BL_TAP);
    huntGo(HP_TALK);
  }
}
void huntOffer(const Gig &g, num x, num y, num w) {  // the big card
  huntCard(x, y, w, 420);
  // the head of the card, with its countdown
  grad(x, y, w, 52, 10, 0x2a211b, 0x1d1612);
  rr(x, y + 30, w, 22, 0, 0x1d1612);
  const Note &q = HH_NOTES[g.note % HH_NOTE_N];
  txt(q.title, x + 22, y + 27, 21, 14, HC_CARD);
  const bool soon = g.left < 30;
  const int cc = soon ? HC_RED : HC_LIME;
  txt(clockText(g.left), x + w - 56, y + 27, 20, 14, soon && fmod(S.t, .6) < .3 ? WHITE : cc, 1);
  huntClock(x + w - 32, y + 27, 12, g.left / fmax(1, g.full), cc, 0x6a5a4c);
  for (int i = 0; i < 17; i++) disc(x + 20 + i * 39.5, y + 62, 3.6, 0x1a1512, .85);  // punched
  huntSign(x + 22, y + 80, 400, 92, under::stationName(g.station));
  const Str p = "$" + ::HAL::commas(g.pay);
  txt(p, x + w - 24, y + 114, 62, 15.5, HC_TYPE, 1);
  huntLabel("BASE PAY", x + w - 26, y + 158, 1);
  // three boxes to fill in
  const num by = y + 188, bw = (w - 44) / 3;
  for (int i = 0; i < 3; i++) {
    edge(x + 22 + i * bw, by, bw + (i < 2 ? 1 : 0), 64, 0, 1.2, 0x9c8a68, .9);
    huntLabel(i == 0 ? Str("WALK") : i == 1 ? fmt("DANGER, WAVE %d", under::firstWave(g.danger)) : Str("HEADS, APPROX."), x + 34 + i * bw, by + 15);
  }
  huntStops();
  const num d = g.station < len(stops) ? stops[g.station].d : 0;
  txt(farText(d), x + 34, by + 42, 24, 13, HC_TYPE);
  huntDanger(x + 34 + bw, by + 42, g.danger, 10.5);
  txt(str(under::waveHeads(under::firstWave(g.danger))), x + 34 + bw * 2, by + 42, 24, 13, HC_TYPE);
  para(huntFill(q.body, g.station, g.pay), x + 24, by + 74, 18.5, 11, HC_TYPE, w - 48, 25);
  huntSlide(x + 14, y + 338, w - 28, 70);
}
void huntShort(const Gig &g, num x, num y, num w, num h) {  // a small card that comes to the front when touched
  const bool d = ::HAL::IFone::held(x, y, w, h);
  huntCard(x, y, w, h, d ? WHITE : HC_CARD, HC_CARD2);
  huntSign(x + 12, y + 12, 196, h - 24, under::stationName(g.station));
  txt("$" + ::HAL::commas(g.pay), x + 226, y + h * .5 - 9, 31, 15, HC_TYPE);
  txt(g.station < len(stops) ? farText(stops[g.station].d) : Str(""), x + 226, y + h * .5 + 19, 14, 11, HC_FADE);
  huntDanger(x + 372, y + h * .5, g.danger, 9);
  txt(clockText(g.left), x + w - 52, y + h * .5, 18, 13, g.left < 30 ? HC_RED : HC_TYPE, 1);
  huntClock(x + w - 30, y + h * .5, 11, g.left / fmax(1, g.full), g.left < 30 ? HC_RED : 0x5d7a12, 0xb8a684);
}
void huntStampDraw(num x, num y, const Str &s, num t, int c, num size) {  // rubber, slightly crooked
  if (t < 0) return;
  const num u = sat(t / .16), z = size * (2.6 - 1.6 * u * u), a = u * .86, tn = -.17, w = tw(s, z) * .5 + z * .34, h = z * .66, cs = cos(tn), sn = sin(tn);
  for (int k = 0; k < 2; k++) {
    const num W = w - k * z * .13, Q = h - k * z * .13, th = z * (k ? .035 : .075);
    const num px[] = {-W, W, W, -W}, py[] = {-Q, -Q, Q, Q};
    for (int i = 0; i < 4; i++) {
      const int j = (i + 1) & 3;
      ln(x + px[i] * cs - py[i] * sn, y + px[i] * sn + py[i] * cs, x + px[j] * cs - py[j] * sn, y + px[j] * sn + py[j] * cs, th, c, a);
    }
  }
  txtTurned(s, x, y + z * .02, z, 17, c, tn, a);
}
void huntOnShift(num x, num y, num w) {  // the job he has
  const under::Job &j = under::job;
  huntCard(x, y, w, 470);
  grad(x, y, w, 52, 10, 0x4d650f, 0x3c500a);
  rr(x, y + 30, w, 22, 0, 0x3c500a);
  disc(x + 26, y + 27, 6 + sin(S.t * 5), HC_LIME);
  txt("On shift", x + 44, y + 27, 21, 14, WHITE);
  txt(HH_NOTES[j.note % HH_NOTE_N].title, x + w - 22, y + 27, 16, 11.5, 0xe4f3b4, 1);
  for (int i = 0; i < 17; i++) disc(x + 20 + i * 39.5, y + 62, 3.6, 0x1a1512, .85);
  huntSign(x + 22, y + 80, 400, 92, under::stationName(j.station));
  txt("$" + ::HAL::commas(j.pay), x + w - 24, y + 114, 62, 15.5, HC_TYPE, 1);
  huntLabel("BASE PAY", x + w - 26, y + 158, 1);
  huntStops();
  Stop_ q;
  if (j.station < len(stops)) q = stops[j.station];
  // a needle that points at the stairs, up is where he looks
  const num cx = x + 104, cy = y + 266, a = ::atan2f(float(q.z) - ::HAL::hero.p.z, float(q.x) - ::HAL::hero.p.x) - ::HAL::mcam.yaw - PI * .5;
  disc(cx, cy, 70, 0x2a211b);
  ring(cx, cy, 70, 4, 0x9c8a68);
  for (int i = 0; i < 24; i++) ln(cx + cos(i * TAU / 24) * 62, cy + sin(i * TAU / 24) * 62, cx + cos(i * TAU / 24) * (i % 6 ? 57 : 51), cy + sin(i * TAU / 24) * (i % 6 ? 57 : 51), i % 6 ? 1.4 : 3, HC_CARD, .8);
  {
    const num c = cos(a), s = sin(a), p = 46 + 2 * sin(S.t * 4);
    tri(cx + c * p, cy + s * p, cx - c * 22 - s * 22, cy - s * 22 + c * 22, cx - c * 10, cy - s * 10, HC_LIME);
    tri(cx + c * p, cy + s * p, cx - c * 22 + s * 22, cy - s * 22 - c * 22, cx - c * 10, cy - s * 10, lit(HC_LIME, .72));
  }
  txt(farText(q.d), x + 200, y + 212, 27, 14, HC_TYPE);
  txt("to the stairs", x + 200 + tw(farText(q.d), 27) + 12, y + 213, 17, 10.5, HC_FADE);
  const Str step[] = {"Go to the green light at the stairs", "Clear the first wave: base pay is yours", "Come back up. Dead men are paid by fax"};
  for (int i = 0; i < 3; i++) {
    disc(x + 211, y + 248 + i * 32, 11, i ? 0xd2c09a : 0x5d7a12);
    txt(str(i + 1), x + 211, y + 248 + i * 32, 14, 15, i ? HC_TYPE : WHITE, 0);
    txt(step[i], x + 232, y + 248 + i * 32, 17.5, i ? 10.5 : 13, HC_TYPE);
  }
  if (button(x + 22, y + 356, 372, 52, "Show the way on OOrwell Maps", 0x2a211b, HC_CARD, 18, 12)) {
    goTo(Str(under::stationName(j.station)) + " stairs", q.x, q.z);
    S.act = A_MAPS;
  }
  // held for a moment, so that nobody loses a star by accident
  const num bx = x + 408, bw = w - 430;
  const bool h = ::HAL::IFone::held(bx, y + 356, bw, 52) && within(P.x, P.y, bx, y + 356, bw, 52);
  if (P.up && gestureInside(bx, y + 356, bw, 52)) {
    if (hunt.hold < .9) say("Hold it down to drop the shift");
    P.up = false;
  }
  hunt.hold = h ? hunt.hold + dtNow : 0;
  rr(bx, y + 356, bw, 52, 12, 0xd8c8a4);
  rr(bx, y + 356, bw * sat(hunt.hold / .9), 52, 12, HC_RED, h ? .9 : 0);
  edge(bx, y + 356, bw, 52, 12, 2, 0xb0301c);
  txt("Drop it", bx + bw * .5 - 34, y + 382, 18, 13.5, h ? WHITE : 0xb0301c, 0);
  txt("-1", bx + bw * .5 + 28, y + 382, 18, 14, h ? WHITE : 0xb0301c, 0);
  star5(bx + bw * .5 + 53, y + 382, 9, h ? WHITE : 0xb0301c, 1, HC_RED);
  if (h && hunt.hold >= .9) {
    hunt.hold = 0;
    blip(BL_FAIL);
    P.down = false;
    under::jobDrop();
    return;
  }
  para("Hold Drop to walk away. It costs a star, and Marcy remembers.", x + 24, y + 424, 15, 10.5, HC_FADE, w - 48, 22);
  if (hunt.stamp >= 0) hunt.stamp += dtNow;
  huntStampDraw(x + 574, y + 432, "HIRED", hunt.stamp, 0xc22a18, 34);
}
void huntJobs() {
  const num in_ = easeOut(hunt.pageT / .35), y = 128 + (1 - in_) * 26;
  if (huntTaken()) {
    huntOnShift(24, y, 672);
    huntMarcyCard(24, 616, 672, 118);
    return;
  }
  if (len(hunt.gig)) {
    huntOffer(hunt.gig[0], 24, y, 672);
    if (huntTaken()) return;
    const int n = imin(2, len(hunt.gig) - 1);
    for (int i = 0; i < n; i++) {
      const num yy = 562 + i * 92 + (1 - in_) * (40 + i * 20);
      huntShort(hunt.gig[i + 1], 24, yy, 672, 82);
      if (tap(24, yy, 672, 82)) {
        blip(BL_TAP);
        const Gig q = hunt.gig[i + 1];
        hunt.gig[i + 1] = hunt.gig[0];
        hunt.gig[0] = q;
        hunt.pageT = .12;
        hunt.slide = 0;
        break;
      }
    }
    if (n < 2) huntMarcyCard(24, n ? 654 : 562, 672, n ? 82 : 118);
    return;
  }
  // nothing on: the board is empty, or it is day
  const num hour = ::HAL::gEnv.hour;
  const bool night = hour >= 20 || hour < 5;
  huntCard(24, y, 672, 420);
  {
    Place p(360, y + 128, 1.9);
    const num b = sin(S.t * 1.4) * 1.5;
    skullet(0, b, 40, 0xd9caa4, HC_CARD);
    ln(-20, -3 + b, -9, -3 + b, 3, 0x8a7a58);  // asleep
    ln(9, -3 + b, 20, -3 + b, 3, 0x8a7a58);
    for (int i = 0; i < 3; i++) {
      const num u = fmod(S.t * .35 + i * .33, 1);
      txt("z", 36 + u * 22 + i * 3, -20 - u * 30, 12 + u * 8, 13, HC_FADE, 0, sin(u * PI));
    }
  }
  txt(night ? "Marcy is on the phone with a station" : "The dead ride after dark", 360, y + 244, 27, 14, HC_TYPE, 0);
  txt(night ? "The next shift is a minute or two away. You will hear a buzz." : "Shifts are posted between 8 PM and 5 AM.", 360, y + 280, 17.5, 10.5, HC_FADE, 0);
  if (!night) {
    const num u = sat((hour - 5) / 15);
    rr(72, y + 326, 576, 12, 6, 0xcbbb98);
    grad(72, y + 326, 576 * u, 12, 6, 0xf3b32a, 0xd98a14);
    disc(72 + 576 * u, y + 332, 15, HC_GOLD);
    for (int i = 0; i < 8; i++) ln(72 + 576 * u + cos(i * PI / 4) * 19, y + 332 + sin(i * PI / 4) * 19, 72 + 576 * u + cos(i * PI / 4) * 24, y + 332 + sin(i * PI / 4) * 24, 3, HC_GOLD);
    txt("5 AM", 72, y + 364, 14, 11, HC_FADE);
    txt("now " + nightTime(), 360, y + 364, 14, 12, HC_TYPE, 0);
    txt("8 PM", 648, y + 364, 14, 11, HC_FADE, 1);
  } else
    for (int i = 0; i < 5; i++) disc(312 + i * 24, y + 336, 5 + 2.5 * sat(sin(S.t * 4 - i * .7)), 0x5d7a12);
  huntMarcyCard(24, 562, 672, 118);
}

// ---- Line ----
int huntGigAt(int station) {
  for (int i = 0; i < len(hunt.gig); i++)
    if (hunt.gig[i].station == station) return i;
  return -1;
}
// Night loop schematic. The nearest gate follows the player's physical position.
void planLeg(num x0, num y0, num x1, num y1, num w, int c, num a, num part) {  // along first, then across
  const num dx = x1 - x0, dy = y1 - y0, m = fmin(fabs(dx), fabs(dy)), sx = dx < 0 ? -1 : 1, sy = dy < 0 ? -1 : 1;
  const num mx = x1 - sx * m, my = y1 - sy * m, L0 = hypot(mx - x0, my - y0), L1 = hypot(x1 - mx, y1 - my), at = part * (L0 + L1);
  if (L0 > .5) ln(x0, y0, lerpM(x0, mx, sat(at / L0)), lerpM(y0, my, sat(at / L0)), w, c, a);
  if (at > L0 && L1 > .5) ln(mx, my, lerpM(mx, x1, sat((at - L0) / L1)), lerpM(my, y1, sat((at - L0) / L1)), w, c, a);
}
void huntLine() {
  huntStops();
  const int n = len(stops);
  const num in_ = easeOut(hunt.pageT / .9);
  shade(24, 134, 672, 352, 12, 16, BLACK, .6);
  grad(24, 128, 672, 352, 12, 0x1d1d23, 0x0c0c10);  // the sign above the doors of a car
  edge(24, 128, 672, 352, 12, 3, 0x7b8088, .8);
  for (int i = 0; i < 4; i++) disc(i & 1 ? 684 : 36, i > 1 ? 468 : 140, 3.4, 0x7b8088);
  if (!n) return;
  hunt.sel = int(clamp(hunt.sel, 0, n - 1));
  if (uiOn && hasKey(KEY_DOWN)) hunt.sel = (hunt.sel + 1) % n, blip(BL_KEY, .6);
  if (uiOn && hasKey(KEY_UP)) hunt.sel = (hunt.sel + n - 1) % n, blip(BL_KEY, .6);
  clip(27,131,666,346);
  int nearStop=0;
  for (int i=1;i<n;i++) if (stops[i].d < stops[nearStop].d) nearStop=i;
  txt("HALCYON  /  NIGHT LOOP",54,150,13,14,0x88f4eb);
  txt(Str("Nearest   /   ")+under::stationName(nearStop),665,150,13,13,0x92beff,1);
  ln(54,165,666,165,1,0x88f4eb,.24);
  for (int k = 0; k < 2; k++)
    for (int i = 0; i < n; i++) {
      const int j = (i + 1) % n;
      if (n < 2) break;
      planLeg(plan[i].x, plan[i].z, plan[j].x, plan[j].z, k ? 9 : 14, k ? HC_GOLD : 0x0c0c10, 1, sat(in_ * n - i));
    }
  if (n > 1 && in_ >= 1) {  // the train that never comes when he waits for it
    const num u = fmod(S.t * .35, n);
    const int i = int(u), j = (i + 1) % n;
    const num x0 = plan[i].x, y0 = plan[i].z, x1 = plan[j].x, y1 = plan[j].z, dx = x1 - x0, dy = y1 - y0, m = fmin(fabs(dx), fabs(dy));
    const num mx = x1 - (dx < 0 ? -m : m), my = y1 - (dy < 0 ? -m : m), L0 = hypot(mx - x0, my - y0), L1 = hypot(x1 - mx, y1 - my), at = ease(u - i) * (L0 + L1), q = at < L0 ? at / fmax(L0, .01) : (at - L0) / fmax(L1, .01);
    const num px = at < L0 ? lerpM(x0, mx, q) : lerpM(mx, x1, q), py = at < L0 ? lerpM(y0, my, q) : lerpM(my, y1, q), a = at < L0 ? atan2(my - y0, mx - x0) : atan2(y1 - my, x1 - mx);
    ln(px - cos(a) * 9, py - sin(a) * 9, px + cos(a) * 9, py + sin(a) * 9, 8, WHITE);
    ln(px - cos(a) * 7, py - sin(a) * 7, px + cos(a) * 7, py + sin(a) * 7, 3, 0x30363c);
  }
  int hit = -1;
  num hd = 30;
  for (int i = 0; i < n; i++) {
    const int g = huntGigAt(i);
    const bool mine = huntTaken() && under::job.station == i, hot = g >= 0 || mine, on = hunt.sel == i;
    const num x = plan[i].x, y = plan[i].z, pop = spring((hunt.pageT - .15 - i * .04) / .5), beat = .5 + .5 * sin(S.t * 4 + i);
    if (pop <= 0) continue;
    if (hot) glow(x, y, 42 + 10 * beat, mine ? HC_LIME : HC_RED, .6 + .35 * beat);
    if (on) ring(x, y, 16, 2.6, PAPER, .6 + .4 * beat);
    const num r = (hot ? 11 : 7) * pop;
    disc(x, y, r + 2.4, 0x0c0c10);
    disc(x, y, r, hot ? (mine ? HC_LIME : HC_RED) : PAPER);
    if (!stops[i].open) disc(x, y, r - 2.6, 0x0c0c10);
    if (hot) skullet(x, y - .5, 7.6 * pop, mine ? HC_TYPE : WHITE, mine ? HC_LIME : HC_RED);
    const Str a = under::stationName(i);
    const int c = hot ? (mine ? HC_LIME : 0xffa090) : on ? WHITE : i==nearStop ? 0x92beff : 0xd6d3cc;
    const num z = fmin(on || hot ? 16 : 14, (i==15 ? 125 : 91)/fmax(1.,tw(a,1)));
    const num lx = clamp(x, 32+tw(a,z)*.5, 688-tw(a,z)*.5), ly = y+(i>=4 && i<=9 ? -19 : 21);
    txt(a,lx,ly,z,27,0x0c0c10,0,.92*sat(pop),0,1);
    txt(a,lx,ly,z,on||hot?14.5:12,c,0,sat(pop));
    if (uiOn && P.up && !P.drag && hypot(P.x - x, P.y - y) < hd) {
      hd = hypot(P.x - x, P.y - y);
      hit = i;
    }
  }
  if (hit >= 0) {
    P.up = false;
    hunt.sel = hit;
    blip(BL_TAP);
  }
  const num pulse=.5+.5*sin(S.t*3.4);
  ring(plan[nearStop].x,plan[nearStop].z,20+3*pulse,2,0x6daaff,.6+.4*pulse);
  unclip();
  // the station he touched
  const int s = hunt.sel, g = huntGigAt(s);
  const bool mine = huntTaken() && under::job.station == s;
  huntCard(24, 496, 672, 238);
  huntSign(44, 516, 360, 84, under::stationName(s), g >= 0 || mine);
  txt(g >= 0 ? "Infested" : mine ? "Your shift" : stops[s].open ? "Quiet tonight" : "No way in", 426, 536, 25, 14, g >= 0 ? 0xc22a18 : mine ? 0x4d650f : HC_TYPE);
  txt(!stops[s].open ? Str("Only by train") : farText(stops[s].d) + (stops[s].d < 40 ? "" : " away"), 426, 568, 17, 10.5, HC_FADE);
  if (g >= 0) {
    txt("$" + ::HAL::commas(hunt.gig[g].pay), 676, 536, 25, 15, HC_TYPE, 1);
    huntDanger(426, 592, hunt.gig[g].danger, 8.5);
  } else
    txt(mine ? "The stairs are lit in green" : stops[s].open ? "Only the usual smell" : "They built over the stairs in 2073", 426, 592, 15, 10.5, HC_FADE);
  para(g >= 0 ? huntFill(HH_NOTES[hunt.gig[g].note % HH_NOTE_N].body, s, hunt.gig[g].pay) : mine ? Str("Clear the first wave and the base pay is yours. Everything after that is per head.") : Str("No complaint on file. You can go down anyway, and be paid per head, but nobody will thank you."), 46, 612, 16.5, 10.5, HC_TYPE, 628, 23);
  if (g >= 0 && !huntTaken()) {
    if (button(44, 670, 310, 50, "Look at the job", HC_LIME, HC_TYPE, 19, 25)) {
      const Gig q = hunt.gig[g];
      hunt.gig[g] = hunt.gig[0];
      hunt.gig[0] = q;
      huntGo(HP_JOBS);
      return;
    }
  }
  const bool two_ = g >= 0 && !huntTaken();
  if (stops[s].open && button(two_ ? 366 : 44, 670, two_ ? 310 : 632, 50, "Show it on OOrwell Maps", 0x2a211b, HC_CARD, 18, 25)) {
    goTo(Str(under::stationName(s)) + " stairs", stops[s].x, stops[s].z);
    S.act = A_MAPS;
  }
}

// ---- Field guide ----
void huntKinds() {
  int met = 0;
  for (int i = 0; i < 8; i++) met += under::career.slain[i] > 0;
  txt("Field guide", 28, 140, 25, 14, PAPER);
  txt(str(met) + " of 8 met", 692, 141, 16, 12, HC_LIME, 1);
  for (int i = 0; i < 8; i++) {
    const num pop = easeOut((hunt.pageT - i * .035) / .35), x = 20 + (i % 2) * 344, y = 162 + idiv(i, 2) * 146 + (1 - pop) * 24;
    const long k = under::career.slain[i];
    const bool known = k > 0;
    const num was = gA;
    gA *= pop;
    huntCard(x, y, 336, 138, known ? HC_CARD : 0x3a332c, known ? HC_CARD2 : 0x2a241f);
    mugPhoto(i, x + 9, y + 9, 120, known);
    edge(x + 9, y + 9, 120, 120, 2, 3, known ? WHITE : 0x5a5046, .9);
    if (known) {
      txt(HH_KINDS[i].title, x + 142, y + 23, 19, 14.5, HC_TYPE);
      const Vec<Str> l = wrapTxt(HH_KINDS[i].body, 13.2, 186);
      for (int j = 0; j < imin(4, len(l)); j++) txt(l[j], x + 142, y + 45 + j * 17, 13.2, 10.6, 0x4a4034);
      skullet(x + 151, y + 121, 8, 0xc22a18, HC_CARD2);
      txt(::HAL::commas(k), x + 166, y + 121, 17, 15, 0xc22a18);
      txt(k == 1 ? "paid for" : "paid for", x + 170 + tw(::HAL::commas(k), 17), y + 121.5, 12.5, 10.6, HC_FADE);
    } else {
      txt("Not met yet", x + 142, y + 34, 19, 13.5, 0xb8aa94);
      para(i == 7 ? "Every six waves, somebody asks for your ticket." : "Bring back a head and we will fill in the card.", x + 142, y + 54, 14, 10.5, 0x94877a, 180, 19);
      txt("0", x + 142, y + 121, 17, 14, 0x6a5f54);
    }
    gA = was;
  }
}

// ---- Career ----
void dexPhoto(num x, num y, num s) {
  clip(x, y, s, s);
  {
    Place p(x + s * .5, y + s * .5, s / 100);
    grad(-50, -50, 100, 100, 0, 0x9fc4cf, 0x5b8794);
    const Vec<num> tee = {-44, 52, -34, 28, -10, 19, 10, 19, 34, 28, 44, 52};
    poly(tee, 0x1e7f86, 1, 1);
    txt("02", 2, 42, 17, 15, 0xf7c51c, 0);
    rr(-8, 8, 16, 18, 6, 0xc78d68);
    grad(-19, -26, 38, 46, 17, 0xe3aa82, 0xcc8f68);
    rr(-20, -12, 5, 18, 2, 0x3a2618);
    rr(15, -12, 5, 18, 2, 0x3a2618);
    grad(-23, -40, 46, 28, 16, 0xe8412c, 0xb82a1a);
    rr(-24, -20, 48, 9, 4, 0xc9301e);
    for (int i = 0; i < 9; i++) ln(-20 + i * 5, -18, -20 + i * 5, -13.6, 1.4, 0x9c2214, .8);
    for (int i = -1; i < 2; i += 2) disc(i * 7.6, -3, 2.5, 0x20140e), ln(i * 7.6 - 4, -9 - i * .8, i * 7.6 + 4, -9 + i * .8, 2.2, 0x3a2618);
    ln(0, -1, 1.6, 5, 1.7, 0xb0744e);
    ln(-5, 11.5, 6, 10, 2, 0x8a4a38);
    ln(-14, -30, -9, -34, 2, WHITE, .5);
  }
  unclip();
}
void huntMe() {
  const under::Career &c = under::career;
  Vec<under::Upgrade> own_;
  for (int i = 0; i < under::upgradeCount(); i++) {
    const under::Upgrade u = under::upgradeAt(i);
    if (u.most > 0) own_.push_back(u);
  }
  const int n = len(own_);
  const num total = 208 + 184 + 48 + n * 74 + 112;
  if (uiOn && hasKey(KEY_DOWN)) huntRoll.y += 90;
  if (uiOn && hasKey(KEY_UP)) huntRoll.y = fmax(0, huntRoll.y - 90);
  scroll(huntRoll, 0, 114, 720, 634, total);
  clip(0, 114, 720, 635);
  num y = 128 - huntRoll.y;
  huntCard(24, y, 672, 194);  // his badge
  rr(24, y, 672, 40, 10, 0x2a211b);
  rr(24, y + 20, 672, 20, 0, 0x2a211b);
  rr(330, y + 9, 60, 11, 5.5, HC_WALL);
  txt("INDEPENDENT CONTRACTOR", 44, y + 21, 14, 13.5, HC_LIME, -1, 1, .06);
  txt(c.shifts ? "No. " + two(c.shifts % 100) + "-2087" : Str("TRIAL"), 676, y + 21, 14, 13, HC_DIM, 1);
  // unclip() opens the whole glass, so the photo waits until the list is cut again
  const num py = y + 54;
  txt("Dex", 186, y + 74, 37, 15, HC_TYPE);
  txt("Not an employee, a victim or a municipal liability", 188, y + 104, 14.5, 10.6, HC_FADE);
  starRow(200, y + 138, 14, c.stars, 0xe0920e, 0xcbbb98);
  txt(fix(c.stars, 1), 374, y + 138, 28, 15, HC_TYPE);
  for (int i = 0; i < 34; i++) rr(500 + i * 5.1, y + 124, 1.2 + 2.6 * hash(i, 2, 8), 46, 0, HC_TYPE);
  y += 208;
  const Str lab[] = {"SHIFTS", "BEST WAVE", "HEADS", "EARNED", "SENT HOME DEAD", "PER HEAD"};
  const Str val[] = {str(c.shifts), str(c.best), ::HAL::commas(c.kills), "$" + ::HAL::commas(c.earned), str(c.deaths), c.kills ? "$" + fix(num(c.earned) / num(c.kills), 2) : Str("-")};
  for (int i = 0; i < 6; i++) {
    const num x = 24 + (i % 3) * 226, yy = y + idiv(i, 3) * 90;
    rr(x, yy, 220, 82, 10, 0x0d0b0a, .74);
    edge(x, yy, 220, 82, 10, 1, WHITE, .10);
    txt(lab[i], x + 16, yy + 20, 12, 12.5, HC_DIM, -1, 1, .07);
    const num z = fmin(34, 34 * 188 / fmax(1, tw(val[i], 34)));
    txt(val[i], x + 16, yy + 53, z, 14, i == 4 && c.deaths ? HC_RED : i == 3 ? HC_LIME : PAPER);
  }
  y += 184;
  txt("Company property on you", 28, y + 22, 21, 13.5, PAPER);
  txt("sold on the platform, between waves", 692, y + 23, 14, 10.5, HC_DIM, 1);
  y += 48;
  for (int i = 0; i < n; i++, y += 74) {
    if (y < 30 || y > 770) continue;
    const under::Upgrade &u = own_[i];
    const bool own = u.level > 0;
    rr(24, y, 672, 68, 10, own ? 0x2b3312 : 0x0d0b0a, own ? .95 : .66);
    edge(24, y, 672, 68, 10, 1, own ? HC_LIME : WHITE, own ? .45 : .08);
    txt(u.name ? u.name : "", 42, y + 22, 18, 13.5, own ? HC_LIME : 0xb8ada0);
    const bool full = u.level >= u.most;
    txt(fitTxt(u.blurb ? u.blurb : "", 13.5, 540), 42, y + 47, 13.5, 10.4, own ? PAPER : 0x8c8278);
    txt(full ? Str("yours") : u.price > 0 ? "$" + ::HAL::commas(u.price) : Str("later"), 676, y + 47, 14, 12.5, full ? HC_LIME : u.price > 0 ? HC_GOLD : 0x6a5f54, 1);
    const int m = imin(8, u.most);
    for (int k = 0; k < m; k++) rr(676 - (m - k) * 21, y + 16, 16, 12, 3, k < u.level ? HC_LIME : 0x453c35);
  }
  y += 14;
  rr(24, y, 672, 78, 14, 0x0d0b0a, .74);
  edge(24, y, 672, 78, 14, 1, WHITE, .10);
  huntBell(58, y + 38, hunt.mute, hunt.mute ? HC_DIM : HC_LIME);
  txt("Mute (Marcy will know)", 92, y + 30, 19, 13, PAPER);
  txt("No buzz and no banner. The offers still wait here.", 92, y + 54, 14, 10.4, HC_DIM);
  rr(606, y + 22, 66, 34, 17, hunt.mute ? HC_RED : 0x4a4038);
  disc(hunt.mute ? 655 : 623, y + 39, 13, PAPER);
  if (gestureInside(0, 114, 720, 634) && tap(24, y, 672, 78)) {
    blip(BL_TAP);
    huntMute();
  }
  unclip();
  // the photo, cut by hand where the list ends
  if (py > 114 - 118 && py < 748) {
    const num top = fmax(114, py);
    clip(44, top, 124, py + 124 - top);
    Place p(106, py + 62, 1.24);
    const int cx = cX, cy = cY, cw = cW, ch = cH;
    dexPhoto(-50, -50, 100);
    (void)cx, (void)cy, (void)cw, (void)ch;
    unclip();
  }
  scrollBar(huntRoll, 710, 118, 626, total);
}

// ---- Marcy ----
void huntTalk() {
  hunt.unread = 0;
  rr(0, 113, 720, 78, 0, 0x0d0b0a, .92);
  marcyFace(50, 152, 30, len(hunt.later) > 0);
  disc(73, 173, 7.5, 0x0d0b0a);
  disc(73, 173, 5.2, LEAF);
  txt("Marcy Klein", 96, 140, 23, 14, PAPER);
  txt(len(hunt.later) && hunt.later[0].t < 2.6 ? "typing\217" : "Night dispatch. The Stacks, sublet, damp", 96, 168, 14.5, 10.5, len(hunt.later) ? HC_LIME : HC_DIM);
  ln(0, 191, 720, 191, 1, WHITE, .10);
  const num room = 420, size = 17, lead = 23;
  const Str bio = "Former VP of Urban Fulfillment at a collapsed 2079 noodle-delivery startup. Now runs night dispatch from a damp The Stacks sublet with four CRT monitors, a fax machine, and zero sympathy.";
  const Vec<Str> bl = wrapTxt(bio, 14, 480);
  num total = 40 + len(bl) * 20 + 28;
  Vec<num> hs;
  for (const Said &s : hunt.talk) {
    const num h = len(wrapTxt(s.text, size, room)) * lead + 22;
    hs.push_back(h);
    total += h + 30;
  }
  const bool typing = len(hunt.later) && hunt.later[0].t < 2.6;
  if (typing) total += 56;
  const num top = 192, vh = 494;
  if (hunt.atEnd) {
    huntRoll.y = hunt.pageT < .05 ? fmax(0, total - vh) : damp(huntRoll.y, fmax(0, total - vh), 12, dtNow);
    huntRoll.v = 0;
    if (P.drag && P.down) hunt.atEnd = false;
  }
  if (wheelY != 0) hunt.atEnd = false;
  if (uiOn && hasKey(KEY_UP)) huntRoll.y = fmax(0, huntRoll.y - 90), hunt.atEnd = false;
  if (uiOn && hasKey(KEY_DOWN)) huntRoll.y = fmin(fmax(0, total - vh), huntRoll.y + 90);
  scroll(huntRoll, 0, top, 720, vh, total);
  clip(0, top, 720, vh);
  num y = top + 20 - huntRoll.y;
  for (int i = 0; i < len(bl); i++) txt(bl[i], 360, y + i * 20 + 8, 14, 10.4, HC_DIM, 0);
  y += len(bl) * 20 + 40;
  for (int i = 0; i < len(hunt.talk); i++) {
    Said &s = hunt.talk[i];
    if (y < 760 && y + hs[i] > 150) {
      const Vec<Str> l = wrapTxt(s.text, size, room);
      num w = 0;
      for (const Str &q : l) w = fmax(w, tw(q, size));
      w += 34;
      const num pop = spring(s.age / .5), x = s.mine ? 700 - w : 66;
      const num was = gA;
      gA *= sat(s.age * 6);
      const num oy = (1 - pop) * 16;
      if (!s.mine) marcyFace(36, y + hs[i] - 20 + oy, 20);
      grad(x, y + oy, w, hs[i], 18, s.mine ? 0xd2f654 : 0x3a322c, s.mine ? 0xb2dc2e : 0x2f2823);
      if (s.mine) tri(x + w - 20, y + hs[i] - 14 + oy, x + w + 7, y + hs[i] + oy, x + w - 26, y + hs[i] + oy, 0xb2dc2e);
      else tri(x + 20, y + hs[i] - 14 + oy, x - 7, y + hs[i] + oy, x + 26, y + hs[i] + oy, 0x2f2823);
      for (int k = 0; k < len(l); k++) txt(l[k], x + 17, y + 11 + lead * (k + .5) + oy, size, 10.8, s.mine ? HC_TYPE : PAPER);
      txt(s.when, s.mine ? 698 : 68, y + hs[i] + 13 + oy, 11.5, 10.4, 0x8a7f74, s.mine ? 1 : -1);
      gA = was;
    }
    y += hs[i] + 30;
  }
  if (typing) {
    marcyFace(36, y + 20, 20, true);
    rr(66, y, 84, 40, 20, 0x342c27);
    for (int i = 0; i < 3; i++) disc(88 + i * 20, y + 20 - 4 * sat(sin(S.t * 7 - i * .9)), 5, HC_DIM);
  }
  unclip();
  scrollBar(huntRoll, 712, top + 4, vh - 8, total);
  rr(0, 686, 720, 64, 0, 0x0d0b0a, .95);
  ln(0, 686, 720, 686, 1, WHITE, .10);
  num x = 16;
  for (int i = 0; i < 3; i++) {  // what he could say
    const Note &q = HH_ASK[(hunt.asked + i) % HH_ASK_N];
    const num w = tw(q.title, 15.5) + 34;
    if (x + w > 706) break;
    const bool d = ::HAL::IFone::held(x, 698, w, 40);
    rr(x, 698, w, 40, 20, HC_LIME, d ? .30 : .10);
    edge(x, 698, w, 40, 20, 1.5, HC_LIME, .75);
    txt(q.title, x + w * .5, 718, 15.5, 12, 0xe4f3b4, 0);
    if (tap(x, 698, w, 40)) {
      blip(BL_SENT, .7);
      huntSaid(true, q.title);
      marcy(q.body, 2.4);
      hunt.asked = (hunt.asked + i + 1) % HH_ASK_N;
      break;
    }
    x += w + 10;
  }
}

// ---- Reviews ----
void huntReviews() {
  num total = 170, sum = 0;
  int count[6] = {};
  Vec<num> hs;
  for (const Review &r : HH_REVIEWS) {
    const num h = 58 + len(wrapTxt(r.text, 16.5, 552)) * 23;
    hs.push_back(h);
    total += h + 12;
    count[r.stars]++;
    sum += r.stars;
  }
  total += 20;
  if (uiOn && hasKey(KEY_DOWN)) huntRoll.y += 90;
  if (uiOn && hasKey(KEY_UP)) huntRoll.y = fmax(0, huntRoll.y - 90);
  scroll(huntRoll, 0, 114, 720, 634, total);
  clip(0, 114, 720, 635);
  num y = 128 - huntRoll.y;
  rr(24, y, 672, 142, 14, 0x0d0b0a, .78);
  edge(24, y, 672, 142, 14, 1, WHITE, .10);
  txt(fix(sum / 12, 1), 50, y + 56, 74, 15, PAPER);
  starRow(62, y + 112, 12, sum / 12, HC_GOLD, 0x4a4038);
  txt("12 survivors", 200, y + 112, 14, 10.5, HC_DIM);
  for (int i = 0; i < 5; i++) {
    const num by = y + 24 + i * 23, u = count[5 - i] / 5.0 * easeOut((hunt.pageT - i * .06) / .5);
    txt(str(5 - i), 330, by, 14, 13, HC_DIM, 1);
    star5(344, by, 6, HC_GOLD, 1, HC_GOLD);
    rr(360, by - 5, 280, 10, 5, 0x3a322c);
    if (u > 0) rr(360, by - 5, fmax(10, 280 * u), 10, 5, i > 3 ? HC_RED : HC_GOLD);
    txt(str(count[5 - i]), 672, by, 14, 12, PAPER, 1);
  }
  y += 156;
  const int tintOf[] = {0x3f7dff, 0xe8467c, 0x1a9a8a, 0xe0a010, 0x7a5cff, 0xc2501c};
  for (int i = 0; i < 12; i++) {
    const Review &r = HH_REVIEWS[i];
    if (y < 760 && y + hs[i] > 100) {
      huntCard(24, y, 672, hs[i]);
      const int c = tintOf[i % 6];
      grad(40, y + 14, 44, 44, 22, lit(c, 1.15), lit(c, .8));
      txt(chr(ord(r.user, 0) - 32), 62, y + 36, 23, 14, WHITE, 0);
      txt(r.user, 98, y + 24, 16.5, 13.5, HC_TYPE);
      for (int k = 0; k < 5; k++) star5(530 + k * 21, y + 23, 8.4, k < r.stars ? (r.stars < 2 ? 0xc22a18 : 0xe0920e) : 0xcbbb98, 1, 0);
      const bool on = hunt.liked[i];
      skullet(662, y + 24, 9, on ? 0xc22a18 : 0xb8a684, HC_CARD);
      if (gestureInside(0, 114, 720, 634) && tap(642, y, 48, 48)) {
        hunt.liked[i] = !on;
        blip(on ? BL_BACK : BL_COIN, .6);
        if (!on) say(r.user + " will hear about it");
      }
      para(r.text, 98, y + 41, 16.5, 10.6, 0x3a3026, 552, 23);
    }
    y += hs[i] + 12;
  }
  unclip();
  scrollBar(huntRoll, 710, 118, 626, total);
}

// ---- Terms ----
void huntTerms() {
  const num h = hunt.agreed ? 612 : 640, th = 214;
  huntCard(24, 128, 672, h, 0xfaf4e4, 0xebdfc2);
  txt("Terms of Service", 48, 160, 25, 14, HC_TYPE);
  txt("please read carefully", 672, 161, 13.5, 10.5, HC_FADE, 1);
  num total = 14;
  for (const Str &s : HH_TERMS) total += len(wrapTxt(s, 13, 590)) * 18 + 9;
  if (uiOn && hasKey(KEY_DOWN)) huntRoll.y += 40;
  if (uiOn && hasKey(KEY_UP)) huntRoll.y = fmax(0, huntRoll.y - 40);
  rr(48, 184, 624, th, 4, WHITE, .75);
  edge(48, 184, 624, th, 4, 1.2, 0x9c8a68);
  scroll(huntRoll, 48, 184, 624, th, total);
  clip(49, 185, 622, th - 2);
  num y = 193 - huntRoll.y;
  for (const Str &s : HH_TERMS) y += para(s, 60, y, 13, 9.8, 0x4a4034, 590, 18) + 9;
  unclip();
  if (total > th) {
    rr(662, 188, 6, th - 8, 3, 0xd8c8a4);
    rr(662, 188 + (th - 8) * clamp(huntRoll.y / total, 0, 1), 6, (th - 8) * th / total, 3, 0x857760);
  }
  // the part everybody reads
  const num by = 414, bh = h - 312, beat = .5 + .5 * sin(S.t * 3.4);
  const bool d = ::HAL::IFone::held(48, by, 624, bh);
  const num in_ = d ? 5 : 0;
  glow(360, by + bh * .5, 380, HC_LIME, .20 + .14 * beat);
  shade(48, by + 9, 624, bh, 34, 16, BLACK, .5);
  rr(48, by + 12, 624, bh - 3, 34, 0x5d7a12);
  grad(48 + in_, by + in_, 624 - in_ * 2, bh - in_, 34, 0xe0fc6c, 0xa6d21e);
  edge(48 + in_, by + in_, 624 - in_ * 2, bh - in_, 34, 3, WHITE, .55);
  rr(74 + in_, by + 14 + in_, 572 - in_ * 2, bh * .30, 24, WHITE, .20);
  if (hunt.agreed) {
    txt("I STILL AGREE", 360, by + bh * .42 + in_, 70, 18, HC_TYPE, 0, 1, .04);
    txt("You already did. It cannot be undone, see line 7.", 360, by + bh * .76, 17, 11.5, 0x3c500a, 0);
  } else {
    txt("I AGREE", 360, by + bh * .43 + in_, 128, 18, HC_TYPE, 0, 1, .05);
    txt("to all of it, including what I did not read", 360, by + bh * .82, 19, 12, 0x3c500a, 0);
  }
  if (tap(48, by, 624, bh) || (uiOn && (hasKey(KEY_ENTER) || hasKey(KEY_A)))) {
    blip(hunt.agreed ? BL_TAP : BL_WIN, .8);
    if (hunt.agreed) say("Noted again. Thank you, contractor.");
    else {
      hunt.agreed = true;
      hunt.agreeT = 0;
      marcy("Welcome aboard. Nobody reads those. Line 4 is the important one.", 3);
    }
  }
  if (hunt.agreeT >= 0) {
    hunt.agreeT += dtNow;
    if (hunt.agreeT < 1.6) huntStampDraw(360, 292, "SIGNED", hunt.agreeT, 0xc22a18, 84);
    if (hunt.agreeT > 1.05) {
      hunt.agreeT = -1;
      huntGo(HP_JOBS);
    }
  }
}

// ---- the app ----
void huntTurn(int by) {
  if (!hunt.agreed) return;
  huntGo((hunt.page + by + HP_N) % HP_N);
  blip(BL_KEY, .7);
}
void huntDraw() {
  hunt.pageT += dtNow;
  if (!hunt.agreed && hunt.page != HP_TERMS) huntGo(HP_TERMS);
  if (uiOn && hasKey(KEY_LEFT)) huntTurn(-1);
  if (uiOn && hasKey(KEY_RIGHT)) huntTurn(1);
  if (uiOn && hasKey(KEY_BACK)) {
    if (hunt.page != HP_JOBS && hunt.agreed) huntGo(HP_JOBS);
    else pressed.push_back(KEY_BACK);
  }
  for (Said &s : hunt.talk) s.age += dtNow;
  huntWall();
  if (hunt.page == HP_JOBS) huntJobs();
  else if (hunt.page == HP_LINE) huntLine();
  else if (hunt.page == HP_KINDS) huntKinds();
  else if (hunt.page == HP_ME) huntMe();
  else if (hunt.page == HP_TALK) huntTalk();
  else if (hunt.page == HP_STARS) huntReviews();
  else huntTerms();
  huntHead();
  if (hunt.agreed) huntTabs();
  else grad(0, 784, 720, 56, 0, 0x0c0a09, 0x0c0a09);
}
int huntBadge() { return (huntTaken() ? 0 : len(hunt.gig)) + hunt.unread; }
void huntWidget(num x, num y, num w, num h) {  // beside the clock on the home screen
  glassPanel(x, y, w, h, 26);
  const bool on = huntTaken(), open = len(hunt.gig) > 0;
  if (on || open) glow(x + w * .5, y + h * .4, w * .62, on ? HC_LIME : HC_RED, .20 + .10 * sin(S.t * 3));
  {
    Place p(x + 14, y + 13, .37);
    huntMark(S.t);
  }
  txt("HEADHUNT", x + 56, y + 30, 16.5, 16, 0xe2ff86, -1, 1, .03);
  if (on || open) {
    const int s = on ? under::job.station : hunt.gig[0].station;
    huntStops();
    huntSign(x + 14, y + 58, w - 28, 46, under::stationName(s));
    txt(on ? (s < len(stops) ? farText(stops[s].d) : Str("on shift")) : "$" + ::HAL::commas(hunt.gig[0].pay), x + 18, y + h - 18, 17, 13.5, on ? HC_LIME : PAPER);
    txt(on ? Str("on shift") : clockText(hunt.gig[0].left), x + w - 18, y + h - 18, 14.5, 12, on ? PAPER : hunt.gig[0].left < 30 ? HC_RED : MUTE, 1);
  } else {
    const bool night = ::HAL::gEnv.hour >= 20 || ::HAL::gEnv.hour < 5;
    txt(night ? "Between shifts" : "Opens at 8 PM", x + 18, y + 80, 16.5, 12, PAPER);
    txt(night ? "Marcy is dialling" : "The dead ride late", x + 18, y + 104, 13.5, 10, MUTE);
  }
  if (tap(x, y, w, h)) {
    blip(BL_OPEN);
    S.act = A_HEAD;
  }
}
void huntPing() {  // on the glass, over whatever app is open
  if (!len(hunt.ping) || S.app == A_HEAD) return;
  const Ping &p = hunt.ping[0];
  const num u = fmin(easeOut(p.t / .35), easeOut((p.dur - p.t) / .3));
  if (u <= 0) return;
  const num y = -92 + 144 * u;
  shade(20, y + 8, 680, 92, 22, 24, BLACK, .6);
  grad(20, y, 680, 92, 22, 0x24201c, 0x12100e, .97);
  edge(20, y, 680, 92, 22, 1.5, HC_LIME, .6);
  {
    Place q(34, y + 14, .70);
    plate(0, 0, 92, 0x3c500a, 0x151c06);
    huntMark(S.t);
  }
  txt("HEADHUNT", 112, y + 22, 13.5, 15, HC_LIME, -1, 1, .06);
  txt(p.title, 206, y + 22, 15, 13, PAPER);
  const Vec<Str> l = wrapTxt(p.text, 15.5, 460);
  for (int i = 0; i < imin(2, len(l)); i++) txt(i == 1 && len(l) > 2 ? fitTxt(l[i] + " " + l[2], 15.5, 455) : l[i], 112, y + 47 + i * 21, 15.5, 10.6, PAPER);
  rr(594, y + 26, 88, 40, 20, HC_LIME);
  txt("Open", 638, y + 46, 16, 14, HC_TYPE, 0);
  if (P.up && uiOn && !P.drag && gestureInside(20, y, 680, 92)) {
    P.up = false;
    blip(BL_OPEN);
    if (hunt.agreed) huntGo(p.offer ? HP_JOBS : HP_TALK);
    hunt.ping.clear();
    S.act = A_HEAD;
  }
}
bool huntGive(Item &it) {  // a place, with the danger as its sixteen steps
  huntStops();
  const int s = huntTaken() ? under::job.station : hunt.page == HP_LINE && len(stops) ? imin(hunt.sel, len(stops) - 1) : len(hunt.gig) ? hunt.gig[0].station : -1;
  if (s < 0 || s >= len(stops)) return false;
  it.kind = IT_PLACE;
  it.a = transitHome;  // city of this place card
  it.tint = 0xb8e02e;
  it.name = Str(under::stationName(s)) + " stairs";
  it.x = stops[s].x;
  it.z = stops[s].z;
  for (int i = 0; i < 16; i++) it.loop[i] = clamp(i % 4 == 0 ? .95 : .18 + .7 * hash(s, i, 7), .05, 1);  // boom, and what comes after
  return true;
}
Str huntTake(const Item &it) {
  huntSaid(true, "For you: " + it.name);
  marcy(it.kind == IT_PHOTO ? "I have a wall for those. It is behind the fax." : it.kind == IT_BEAT ? "I put it on hold music. Callers have started to hold." : it.kind == IT_PLACE ? "I know where that is. Somebody was eaten there." : it.kind == IT_NUMBER ? "If that is an invoice, the answer is no." : "Received. Filed under Contractors, Sentimental.", 2.6);
  huntGo(hunt.agreed ? HP_TALK : HP_TERMS);
  return "Sent to Marcy: " + it.name;
}
Str huntSave() {
  Str o = " HEADHUNT 1 " + str(hunt.agreed) + " " + str(hunt.mute) + " " + str(hunt.greeted) + " " + str(hunt.unread) + " " + str(hunt.asked);
  int liked = 0;
  for (int i = 0; i < 12; i++) liked |= int(hunt.liked[i]) << i;
  o += " " + str(liked) + " " + str(len(hunt.talk));
  for (const Said &s : hunt.talk) o += Str(" ") + (s.mine ? "1 " : "0 ") + esc(s.text) + " " + esc(s.when);
  return o;
}
void huntLoad() {  // from the words after the letters; what was said since the game began stays
  if (nextWord() != "HEADHUNT" || nextWord() != "1") return;
  const bool a = nextInt(0, 1) > 0, m = nextInt(0, 1) > 0, g = nextInt(0, 1) > 0;
  const int u = nextInt(0, 40), q = nextInt(0, HH_ASK_N - 1), k = nextInt(0, 4095), n = nextInt(0, 40);
  if (hunt.loaded) return;
  hunt.loaded = true;
  hunt.agreed = hunt.agreed || a;
  hunt.mute = m;
  hunt.greeted = g;
  hunt.unread += u;
  hunt.asked = q;
  for (int i = 0; i < 12; i++) hunt.liked[i] = (k >> i) & 1;
  Vec<Said> old;
  for (int i = 0; i < n; i++) {
    Said s;
    s.mine = nextInt(0, 1) > 0;
    s.text = sub(unesc(nextWord()), 0, 300);
    s.when = sub(unesc(nextWord()), 0, 12);
    old.push_back(s);
  }
  for (const Said &s : hunt.talk) old.push_back(s);
  while (len(old) > 40) cut(old, 0);
  hunt.talk = old;
}
void huntPost() {  // the letter of the first evening
  if (hunt.greeted || !hunt.dusk) return;
  hunt.greeted = true;
  post(8, "Your application has been accepted", "Dear contractor,\n\ncongratulations. You did not apply, but your landlord gave us your number.\n\nHEADHUNT is temp work for people with shotguns. After dark the subway fills up with riders who have not paid, or lived, in some time. You go down. You thin the crowd. You are paid per head, minus tiles.\n\nBring a bat. The rest you can buy on the platform, at platform prices.\n\nThe app is on your home screen. It has a skull on it. The tie is so you know it is a business.\n\nDo not reply to this letter. If you do, I will answer, and neither of us will enjoy it.\n\nMarcy Klein\nNight dispatch", timeText());
  blip(BL_MAIL);
  if (S.app != A_HEAD) say("Marcy Klein: Your application has been accepted");
}
//#end

// ============================================================================
//  Keeping things: one line of text for the host to store.
// ============================================================================
Str esc(const Str &s) {  // letters, digits and a few signs stay; the rest becomes %xx
  const Str hex = "0123456789abcdef";
  Str o;
  for (int i = 0; i < len(s); i++) {
    const int c = ord(s, i) & 255;
    if ((c >= 48 && c <= 57) || (c >= 65 && c <= 90) || (c >= 97 && c <= 122) || c == 46 || c == 45 || c == 95) o += sub(s, i, 1);
    else o += "%" + sub(hex, c >> 4, 1) + sub(hex, c & 15, 1);
  }
  return len(o) ? o : Str("%");
}
Str unesc(const Str &s) {
  const Str hex = "0123456789abcdef";
  Str o;
  for (int i = 0; i < len(s); i++) {
    if (ord(s, i) != 37) o += sub(s, i, 1);
    else if (i + 2 < len(s)) {
      o += chr(imax(0, find(hex, sub(s, i + 1, 1))) * 16 + imax(0, find(hex, sub(s, i + 2, 1))));
      i += 2;
    }
  }
  return o;
}
Vec<Str> words;
int wordAt = 0;
Str nextWord() {
  wordAt++;
  return wordAt <= len(words) ? words[wordAt - 1] : Str("0");
}
num nextNum() { return savedNumber(nextWord()); }
int nextInt(int lo, int hi) { return int(clamp(nextNum(), lo, hi)); }
Str itemText(const Item &it) {
  Str o = str(it.kind) + " " + str(it.tint) + " " + str(it.a) + " " + esc(it.name) + " " + esc(it.data) + " " + fix(it.x, 1) + " " + fix(it.z, 1);
  for (int i = 0; i < 16; i++) o += " " + fix(it.loop[i], 3);
  return o;
}
Item itemRead() {
  Item it;
  it.kind = nextInt(0, 7);
  it.tint = nextInt(0, 0xffffff);
  it.a = nextInt(-1000000000, 1000000000);
  it.name = sub(unesc(nextWord()), 0, 60);
  it.data = sub(unesc(nextWord()), 0, 1200);
  it.x = nextNum();
  it.z = nextNum();
  for (int i = 0; i < 16; i++) it.loop[i] = clamp(nextNum(), 0, 1);
  return it;
}
Str sysSave() {
  subMake();
  mailMake();
  Str o = "IFONE1 " + str(S.wall) + " " + str(S.pal) + " " + fix(S.speed, 2) + " " + (S.react ? "1" : "0");
  o += " " + str(M.cash) + " " + str(M.done) + " " + str(M.best) + " " + str(N.best) + " " + general(C.mem, 12) + " " + (C.deg ? "1" : "0");
  // the song
  o += " " + str(D.tune) + " " + esc(D.title) + " " + fix(Q.bpm, 2) + " " + fix(Q.swing, 3) + " " + fix(Q.drive, 3) + " " + fix(Q.reso, 3) + " " + fix(Q.pump, 3) + " " + fix(Q.echo, 3) + " " + fix(Q.room, 3) + " " + fix(Q.volume, 3) + " " + str(Q.root) + " " + str(Q.cue) + " " + (Q.follow ? "1" : "0") + " " + str(Q.chainN);
  for (int i = 0; i < CHAIN; i++) o += " " + str(Q.chain[i]);
  for (int t = 0; t < TRACKS; t++) {
    const Trk &k = Q.trk[t];
    o += " " + fix(k.level, 3) + " " + fix(k.tune, 2) + " " + fix(k.decay, 3) + " " + fix(k.tone, 3) + " " + fix(k.pan, 3) + " " + fix(k.send, 3) + " " + str(k.kit) + " " + (k.mute ? "1" : "0");
  }
  for (int p = 0; p < PATTERNS; p++) {
    Str q;
    for (int t = 0; t < TRACKS; t++)
      for (int i = 0; i < STEPS; i++) {
        const Step &s = Q.pat[p][t][i];
        q += chr(65 + s.vel * 2 + (s.slide ? 1 : 0)) + chr(97 + s.note);
      }
    o += " " + q;
  }
  o += " " + str(len(strip));
  for (const Item &it : strip) o += " " + itemText(it);
  const int n = imin(60, len(letters));
  o += " " + str(n);
  for (int i = 0; i < n; i++) {
    const Letter &l = letters[i];
    o += " " + str(l.box) + " " + str(l.who) + " " + (l.read ? "1" : "0") + " " + esc(l.subject) + " " + esc(l.text) + " " + esc(l.when) + " " + (l.has ? "1" : "0");
    if (l.has) o += " " + itemText(l.it);
  }
//#native
  o += huntSave();
//#end
  return o + " END";
}
void sysLoad(const Str &s) {
  words.clear();
  wordAt = 0;
  int a = 0;
  while (a < len(s)) {
    int b = find(s, " ", a);
    if (b < 0) b = len(s);
    if (b > a) words.push_back(sub(s, a, b - a));
    a = b + 1;
  }
  if (nextWord() != "IFONE1" || last(words) != "END") return;  // cut short or somebody else's: start fresh
  subMake();
  mailMake();
  S.wall = nextInt(0, 5);
  S.pal = nextInt(0, 5);
  S.speed = clamp(nextNum(), 0, 3);
  S.react = nextInt(0, 1) > 0;
  M.cash = nextInt(0, 99999999);
  M.done = nextInt(0, JOB_N);
  M.best = nextInt(0, 99999999);
  N.best = nextInt(0, 999999);
  C.mem = nextNum();
  C.deg = nextInt(0, 1) > 0;
  D.tune = nextInt(0, 3);
  D.title = sub(unesc(nextWord()), 0, 40);
  Q.bpm = clamp(nextNum(), 60, 200);
  Q.swing = sat(nextNum());
  Q.drive = sat(nextNum());
  Q.reso = sat(nextNum());
  Q.pump = sat(nextNum());
  Q.echo = sat(nextNum());
  Q.room = sat(nextNum());
  Q.volume = sat(nextNum());
  Q.root = nextInt(24, 45);
  Q.cue = nextInt(0, PATTERNS - 1);
  Q.follow = nextInt(0, 1) > 0;
  Q.chainN = nextInt(1, CHAIN);
  for (int i = 0; i < CHAIN; i++) Q.chain[i] = nextInt(0, PATTERNS - 1);
  for (int t = 0; t < TRACKS; t++) {
    Trk &k = Q.trk[t];
    k.level = sat(nextNum());
    k.tune = clamp(nextNum(), -12, 12);
    k.decay = sat(nextNum());
    k.tone = sat(nextNum());
    k.pan = clamp(nextNum(), -1, 1);
    k.send = sat(nextNum());
    k.kit = nextInt(0, 1);
    k.mute = nextInt(0, 1) > 0;
  }
  for (int p = 0; p < PATTERNS; p++) {
    const Str q = nextWord();
    if (len(q) != TRACKS * STEPS * 2) continue;
    for (int t = 0; t < TRACKS; t++)
      for (int i = 0; i < STEPS; i++) {
        Step &c = Q.pat[p][t][i];
        const int v = int(clamp(ord(q, (t * STEPS + i) * 2) - 65, 0, 7));
        c.vel = v >> 1;
        c.slide = (v & 1) > 0;
        c.note = int(clamp(ord(q, (t * STEPS + i) * 2 + 1) - 97, 0, 24));
      }
  }
  strip.clear();
  const int ns = nextInt(0, 8);
  for (int i = 0; i < ns; i++) strip.push_back(itemRead());
  letters.clear();
  const int nl = nextInt(0, 60);
  for (int i = 0; i < nl; i++) {
    Letter l;
    l.box = nextInt(0, 3);
    l.who = nextInt(0, int(sizeof FRIENDS / sizeof FRIENDS[0]) - 1);
    l.read = nextInt(0, 1) > 0;
    l.subject = sub(unesc(nextWord()), 0, 80);
    l.text = sub(unesc(nextWord()), 0, 1200);
    l.when = sub(unesc(nextWord()), 0, 12);
    l.has = nextInt(0, 1) > 0;
    if (l.has) l.it = itemRead();
    letters.push_back(l);
  }
//#native
  huntLoad();
//#end
  subPost();
}
void sysBoot(int s) {
  seed(s);
  bakeFont();
  if (!len(dotZ)) bootMake();
  subPost();
}
void sysOpen(const Str &id) {
  if (!len(id)) {
    goHome();
    return;
  }
  for (int i = 0; i < A_N; i++)
    if (APP_ID[i] == id) openApp(i);
}
void sysPointer(int phase, num x, num y) {
  if (phase == 3) {  // the window lost the focus, or the phone was taken away: nothing half done may land later
    P.down = P.hit = P.up = P.drag = false;
    events.clear();
    clearKeys();
    wheelY = 0;
    return;
  }
  Ev e;
  e.phase = phase;
  e.x = x;
  e.y = y;
  if (len(events) < 200) events.push_back(e);
}
void sysKey(int code, bool down) {
  if (S.closing || code < 1 || code > 15) return;
  if (down && len(pressed) < 40) pressed.push_back(code);
  keyOn[code] = down;
}
// A character that was typed, as a Unicode code point. The typeface has plain letters and signs only.
void sysText(int c) {
  static const int ALIKE[][2] = {{0xa0, ' '},     {0x202f, ' '}, {0xb4, '\''},   {0x2018, '\''}, {0x2019, '\''}, {0xab, '"'},   {0xbb, '"'},
                                 {0x201c, '"'}, {0x201d, '"'}, {0x201e, '"'}, {0x2013, '-'},  {0x2014, '-'},  {0x2212, '-'},
                                 {0x218, 'S'},  {0x219, 's'},  {0x21a, 'T'},    {0x21b, 't'},    {0x2c6, '^'},    {0x2dc, '~'}};
  for (auto &a : ALIKE)
    if (a[0] == c) c = a[1];
  if (S.closing || c < 32 || c == 127 || len(typed) >= 200) return;
  if (c < 127) typed += chr(c);
  else if (S.app == A_CALC) {
    // Convert familiar operators to keypad glyphs.
    // Keep an invalid token for unknown characters so two numbers cannot silently join.
    if (c == 0xd7 || c == 0xb7) typed += "*";
    else if (c == 0xf7) typed += "/";
    else if (c == 0xb2) typed += "^2";
    else if (c == 0x3c0) typed += chr(0x8c);
    else if (c == 0x221a) typed += chr(0x8b);
    else typed += "?";
  } else if (c < 0x800) typed += ascii(chr(0xC0 | c >> 6) + chr(128 | (c & 63)));  // letters go without their accents
}
// Closing apps still draw. Only the active editor can claim the keyboard.
bool editingText() { return (S.app == A_MAIL && B.writing) || (S.app == A_MAPS && G.search); }
bool sysWantsText() { return S.ready && !S.closing && (S.app == A_CALC || editingText()); }
bool sysWantsKeys() { return S.ready && S.app >= 0; }
// ---- the face it shows to the host -----------------------------------------
const Atlas &atlas() {
  bakeFont();
  return ATLAS;
}
const Str &shaderVS() { return VS; }
const Str &shaderFS() { return FS; }
void OS::boot(Host *h, int s) {
  H = h;
  sysBoot(s);
}
void OS::power(num u) { S.fold = clamp(u, 0, 1); }
void OS::pointer(int phase, num x, num y) { sysPointer(phase, x, y); }
void OS::wheel(num dy) { wheelY += dy; }
void OS::key(int code, bool down) { sysKey(code, down); }
void OS::text(int c) { sysText(c); }
void OS::tick(num dt) {
  sysTick(dt);
  if (wantClose) closeRequested = true;
  wantClose = false;
}
bool OS::ready() const { return S.ready; }
bool OS::wantsText() const { return sysWantsText(); }
bool OS::wantsKeys() const { return sysWantsKeys(); }
const Frame &OS::draw() {
  sysDraw();
  return F;
}
void OS::restore(const Shot &s) {
  if (s.slot >= 0 && s.slot < PHOTOS) addShot(s, 0);
}
void OS::open(const Str &app) { sysOpen(app); }
Str OS::save() const { return sysSave(); }
void OS::load(const Str &s) { sysLoad(s); }
}  // namespace IFone

