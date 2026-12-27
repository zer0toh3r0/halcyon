// ---- what he sees on the glass --------------------------------------------------
// Black enamel signs, line bullets and mosaic frames for what the station says, cheap plastic, paper and brass for what he carries. Everything is drawn with
// struct Ink on a canvas 720 high. State moves on in the 120 Hz tick, drawing only reads it.
namespace under {
struct Glass {
  typedef Ink::Fx Fx;
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static Fx ol(float w, unsigned c = Ink::NIGHT, float drop = 0) { return Hud::ol(w, c, drop); }
  static const unsigned WHITE = 0xf6f3ea, GOLD = 0xf7b51e, BLUE = 0x173a8f, LED = 0xff5a1c, ACID = 0xc6f03a, RED = 0xee352e, BRASS = 0xd9a441;
  static int clampi(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
  static unsigned lineCol(int i) {
    static const unsigned c[] = {0xee352e, 0x00933c, 0xb933ad, 0x2850ad, 0xff6319, 0x6cbe45, 0xfccc0a, 0x996633, 0x00a1de, 0x808183};
    return c[((i % 10) + 10) % 10];
  }

  // ---- what the game says, from the desk of Marcy Klein ----
  struct Two {
    const char *a, *b;
  };
  static const Two &who(int kind) {
    static const Two Z[Z_N] = {{"Straphanger", "Still clutching a folded tabloid. Walks at exact Midtown sidewalk speed."},
                               {"Door Catcher", "Heard the chimes from half a block away and will not miss this train."},
                               {"Three-Seater", "Takes up three seats and most of a stairway. Slow, stubborn, hits like a cab."},
                               {"Tunnel Spitter", "Clears his throat from forty feet out. Worse than the ceiling drip at 42nd."},
                               {"Fare Crawler", "Lost both legs, still refuses to pay $1.50. Check the floor before reloading."},
                               {"Gasbag", "Ate a questionable midnight hot dog in 1998 and never forgave anybody. Keep back."},
                               {"Union Hardhat", "Steel cap, bright vest, forty years of seniority. Body shots just annoy him."},
                               {"The Conductor", "Still pointing at the zebra board with one hand and throwing punches with the other."}};
    return Z[clampi(kind, 0, Z_N - 1)];
  }
  static const char *pa(int i) {
    static const char *P[] = {"Attention riders: the downtown local is delayed due to a minor disagreement on the platform.",
                              "Please step back from the yellow strip. Also from the gentleman eating the yellow strip.",
                              "Good evening. Metro Transit reminds you that biting fellow passengers violates Rule 14.",
                              "Service is running with minor delays while we investigate a loud chain saw near the token booth.",
                              "Stand clear of the closing doors, please. And the open doors. Honestly, stand clear of all doors.",
                              "This station is closed for routine night cleaning. Loud explosions are part of the polish.",
                              "Please offer priority seating to seniors, expectant mothers, and anyone missing a jaw.",
                              "Metro Transit thanks you for your patience. The fare remains $1.50 for all living passengers.",
                              "Please hold the handrail on the stairs. Some steps may be slippery due to unscheduled maintenance.",
                              "An express train is bypassing this stop because the driver did not like the look of it.",
                              "Lost and found is closed until 8 AM. Please stop throwing detached limbs into the booth slot.",
                              "Attention: unauthorized rocket use on the mezzanine will be reported to your supervisor.",
                              "We are experiencing brief power fluctuations. Please do not touch the third rail or each other.",
                              "For your comfort, the air conditioning is broken and the exits are temporarily locked.",
                              "A reminder: solicitation, panhandling, and consuming track workers are prohibited on the system.",
                              "Thank you for riding Metro Transit. Please exit through the hole in the north wall."};
    return P[i & 15];
  }
  static const char *bark(int i) {
    static const char *B[] = {"Back up, buddy.",                        "Not the new sneakers.",
                              "Buy a token next time.",                 "That one's coming out of my pay.",
                              "Whoa, personal space.",                  "I am not paid enough for this.",
                              "Watch the jacket, pal.",                 "Keep it moving.",
                              "Shoulda stayed upstairs.",               "That's rent. That's electric.",
                              "Who spits like that?",                   "Reloading, hold your horses.",
                              "Okay, that tile was already cracked.",   "Smells like August down here.",
                              "Yeah, yeah, take a number.",             "Four bucks a head, unbelievable.",
                              "Leave the hat, I like the hat.",         "Chain saw was a smart buy.",
                              "Oh, Marcy is gonna bill me for that.",   "Stand clear, pal.",
                              "Why are they always faster at 2 AM?",    "You got a transfer for that?",
                              "Tell the mayor I want a raise.",         "Check the floor, Dex.",
                              "Nice vest. Didn't help.",                "Next stop, nowhere.",
                              "Too close. Way too close.",              "Take the bus next time.",
                              "I need a bagel after this.",             "That better count as overtime."};
    return B[i % 30];
  }
  static const char *ride(int i) {
    static const char *T[] = {"Fluorescents flicker. A lone newspaper rolls down the aisle. Next stop is worse.",
                              "Doors shut with a sigh. You wipe grease off the shotgun and check the fare map.",
                              "No conductor in the cab, yet the train still hits every bump right on schedule.",
                              "Your IFONE buzzes in the tunnel: one bar of signal and a fresh bill for tile grout.",
                              "You sit on the orange plastic bench. Your sneakers stick to something you hope is soda.",
                              "Sparks flash past the scratched glass. Somebody wrote \"GET OUT\" in the window grime.",
                              "The car smells like wet steel and spent shells. Still the quietest ride in Midtown.",
                              "Brakes shriek in the dark. The doors are about to open and they already hear you."};
    return T[i & 7];
  }
  static const char *died(int i) {
    static const char *D[] = {"Shift terminated early. Unbanked pay adjusted.",  "Marcy marked you as a no-show for the back half.",
                              "You woke up on the curb with lighter pockets.",   "Ambulance fee deducted. Nobody called one.",
                              "Platform still open. Try dodging next time.",     "Lost your nerve and half your take.",
                              "Dragged upstairs by a guy who kept your change.", "Note from HR: dying voids your surge bonus.",
                              "The express did not wait for you."};
    return D[i % 9];
  }
  static const char *left(int i) {
    static const char *D[] = {"Back on the street. Cold air never smelled so good.",  "Cash banked. Do not spend it all on bad coffee.",
                              "You lock the gate behind you. Tomorrow's problem.",    "Marcy sent a thumbs-up and a $6 logout fee.",
                              "Pockets heavy, shoes ruined. Decent Tuesday.",         "Rent is covered. Nobody upstairs needs to know.",
                              "Five stars from Dispatch. Zero stars from the tiles.", "Up the stairs, into the neon. Still got all ten fingers."};
    return D[i & 7];
  }
  static const char *term(int i) {
    static const char *D[] = {"Subway tiles are historic property; rocket damage is billed at $140 per square foot.",
                              "All teeth marks sustained on platform property are classified as minor wardrobe wear.",
                              "Being eaten alive constitutes voluntary shift abandonment and forfeits bonus pay.",
                              "Any zombie still twitching after sign-off is considered an incomplete deliverable.",
                              "A 12% platform fee funds server uptime, dispatch coffee, and one leather sofa."};
    return D[i % 5];
  }
  static const char *comboName(int n) {
    static const std::pair<int, const char *> N[] = {{80, "TOTAL GRIDLOCK"},   {64, "ACT OF GOD"},       {52, "CLASS ACTION"},    {42, "EMINENT DOMAIN"},
                                                     {34, "HOSTILE TAKEOVER"}, {28, "MASS TRANSIT"},     {23, "URBAN RENEWAL"},   {19, "TRACK WORK"},
                                                     {16, "SIGNAL FAILURE"},   {13, "SERVICE CHANGE"},   {10, "EXPRESS SERVICE"}, {8, "STAND CLEAR"},
                                                     {6, "RUSH HOUR"},         {4, "TRIPLE TRANSFER"},   {2, "DOUBLE FARE"}};
    for (auto &q : N)
      if (n >= q.first) return q.second;
    return "";
  }
  static const char *wentBy(int a, int i) {
    static const char *W[AR_N + 1][2] = {{"benched", "sent to the bleachers"},     {"ticketed", "retired"},           {"perforated", "punched, all zones"}, {"redistributed", "asked to step back"},
                                         {"halved", "split between two boroughs"}, {"demolished", "closed for repairs"}, {"electrified", "put on the grid"},    {"caught his train", "met the third rail"}};
    return W[a < 0 ? (int)AR_N : clampi(a, 0, AR_N - 1)][i & 1];
  }
  static const char *multiName(int n) {
    return n >= 12 ? "FIRE CODE VIOLATION" : n >= 9 ? "CAPACITY EXCEEDED" : n >= 7 ? "STANDING ROOM ONLY" : n >= 5 ? "CHARTER BUS" : n == 4 ? "FAMILY PACK" : "GROUP DISCOUNT";
  }

  // ---- state ----
  float t = 0;
  uint32_t seed = 0;
  bool open = false;
  Rng rn{77};
  // health, armour, money
  float hpA = 1, armA = 0, hpWas = 100, armWas = 0, jolt = 0, beat = 0, beatPh = 0, low = 0, armGone = 9;
  double pay = 0, cashA = 0;
  long payWas = 0, billWas = 0;
  float payT = 9, billT = 9;
  long billRun = 0;  // what the last few seconds of breaking things have come to
  int billSaid = 0;
  // gun
  int arm = -1, mag = 0;
  float armT = 9, spread = 0, fireT = 9, emptyT = 9, loadA = -1, rise = 0;
  struct Spent {
    float t = 9, vx = 0, vy = 0, w = 0;
    int arm = 0;
  } spent[12];
  int spentN = 0;
  // hits
  struct Seen {
    uint32_t id = 0;
    int kind = 0;
    float hp = 0, head = 0;
    bool live = false;
  } seen[ZMAX];
  float hitT = 9, headT = 9, killT = 9, goreT = 9;
  int killsWas = 0, headsWas = 0, byKind[Z_N] = {}, multi = 0, multiBest = 0, rockets = 0;
  float multiT = 9, multiShow = 9, sawT = 0;
  unsigned met = 0;
  int metNow = -1;
  float metT = 99;
  // combo
  int combo = 0, comboBest = 0;
  float comboT = 9, comboLeft = 0, comboMost = 1, comboEnd = 9;
  // where it hurts
  struct Hurt {
    float yaw = 0, t = 9, k = 1;
  } hurt[6];
  int hurtN = 0;
  float hurtWas = 9;
  struct Splat {
    float x = 0, y = 0, r = 0, seed = 0, t = 99, life = 6, rot = 0;
    bool mine = false;
  } splat[16];
  int splatN = 0;
  // the service log: who went, and how
  struct Log {
    int kind = 0, arm = 0, n = 1;
    bool head = false;
    float t = 99;
  } log_[5];
  // words that float up from bodies
  struct Call {
    char s[28] = "";
    vec3 at;
    unsigned col = 0;
    float t = 9, side = 0;
    long sum = 0;
  } call[40];
  int callN = 0;
  // cards and lines
  std::string cardA, cardB, saidWho;
  float cardT = 99, cardD = 3.6f;
  int cardWave = 0;
  bool cardDone = false, cardTile = false;
  struct Sum {  // what the wave paid, one sum after the other on its sign
    std::string much, what;
    bool loss = false;
  } sums[4];
  int sumN = 0;
  std::string nextA, nextB;  // a sign that waits until the one with the money has been read
  float nextD = 0, toastA = 0;
  Phase nextIn = OFF;
  int waveWas = 0, rideFrom = 0;
  Phase phaseWas = OFF;
  struct Quote {
    int who = 0;
    std::string s;
    float d = 4;
    int voice = -1;  // the line of Marcy's that goes with it, once it shows
  } quote[5];
  int quotes = 0;
  float quoteT = 0, quietT = 0;
  float outside[3] = {};  // for so long the parts that really speak have the word
  int lineN = 0;
  // learning
  unsigned knows = 0;
  int tip = -1;
  float tipT = 0, tipOut = 0, walked = 0;
  // the shop
  float shopT = 9, shopA = 0, holdT = 0, buyT = 9, noT = 9;
  int holdK = -1;
  int sel = 0, bought = -1, scroll = 0;
  float curX = 640, curY = 360, curT = 9;
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;
  // the slip
  struct Row {
    std::string l, r;
    int style = 0;  // 0 a line, 1 big and centred, 2 small and centred, 3 a dashed rule, 4 the total, 5 a loss
  };
  std::vector<Row> rows;
  float slipT = 0;
  int slipShown = 0;
  bool done = false, slipOn = false;
  float starsWas = 0;
  int bestWas = 0;
  std::string slipLine;

  void reset() {
    const unsigned k = knows, m = met;
    const Rng r = rn;
    *this = Glass();
    knows = k;
    met = m;
    rn = r;
    hpA = 1;
    waveWas = 0;
    seed = run.seed;
    starsWas = career.stars;
    bestWas = career.best;
  }

  // ---- once a tick ----
  void card(const std::string &a, const std::string &b, float secs) {
    for (int i = 0; i < Z_N; i++)
      if (a == who(i).a) {  // somebody new: that is for the app to tell
        met |= 1u << i;
        metNow = i;
        metT = 0;
        return;
      }
    if (a.find("Marcy") != std::string::npos) return say_(1, b.c_str(), std::max(4.f, secs));
    if (a.size() > 34) return say_(0, (a + " " + b).c_str(), std::max(4.f, secs));  // whole sentences come from the loudspeaker
    if (!a.compare(0, 9, "NEXT STOP") && (run.phase == RIDE || run.phase == BOARD)) {  // the strip map says so already
      if (!b.empty()) say_(2, b.c_str(), 7);
      return;
    }
    if (cardDone && cardT < cardD - .3f) {
      nextA = a, nextB = b, nextD = secs, nextIn = run.phase;
      return;
    }
    cardWave = sumN = 0;
    cardDone = false;
    cardTile = a == stationName(run.station);
    cardA = a;
    cardB = b;
    cardT = 0;
    cardD = std::min(secs, 3.4f);
    if (!a.compare(0, 5, "WAVE ")) {
      cardWave = std::max(1, atoi(a.c_str() + 5));
      const size_t c = a.find(": ");
      cardDone = c == std::string::npos;
      cardA = cardDone ? "Platform Clear" : a.substr(c + 2);
      cardD = 3;
      waveWas = cardWave;
      if (cardDone) {  // "+$115 for the wave. +$180 from HEADHUNT, as agreed. -$40 for the tiles."
        for (size_t i = 0; i < b.size() && sumN < 4;) {
          size_t e = b.find(". ", i), g;
          if (e == std::string::npos) e = b.size() - (b.back() == '.');
          const std::string q = b.substr(i, e - i);
          const size_t d = q.find('$');
          if (d != std::string::npos && d > 1 && (g = q.find(':', d)) != std::string::npos)  // "Shift bonus $350: the stairs pay it, dying does not."
            sums[sumN++] = {q.substr(d, g - d), "shift bonus" + q.substr(g), false};
          else if ((g = q.find(' ')) != std::string::npos)
            sums[sumN++] = {q.substr(0, g), q.substr(g + 1), q[0] == '-'};
          i = e + 2;
        }
        cardD = 3.1f + .35f * sumN;
      }
    }
  }
  float hang() const { return cardT > cardD ? 0.f : sat(cardT * 2.6f) * sat((cardD - cardT) * 3); }  // 0..1: how much of a sign hangs there
  static float sumAt(int i) { return .45f + .35f * i; }
  void say_(int who, const char *s, float secs) {
    if (!s || !*s) return;
    if (quotes >= 5) quotes = 4;
    if (who == 1) snd.play(SX_RADIO, .35f);
    quote[quotes].who = who;
    quote[quotes].s = s;
    quote[quotes].voice = -1;
    quote[quotes++].d = secs;
  }
  void own(int who, const char *s, float secs = 5) {  // a line of the glass's own, unless the flow or the loudspeakers do the talking
    if (outside[clampi(who, 0, 2)] <= 0 && !quotes) say_(who, s, secs), quietT = 0;
  }
  void splash(float x, float y, float r, float life, bool mine) {
    Splat &s = splat[splatN++ % 16];
    s.x = x;
    s.y = y;
    s.r = r;
    s.seed = rn.r(0, 9);
    s.rot = rn.r(-.3f, .3f);
    s.t = 0;
    s.life = life;
    s.mine = mine;
  }
  void tick(const Input &in, float dt) {
    if (!open) reset(), open = true;
    t += dt;
    const float full = std::max(1.f, st.hp);
    // health: the card gets shorter, what hits him jolts the whole glass
    if (me.hp < hpWas - .01f) {
      const float d = hpWas - me.hp;
      jolt = std::min(1.f, jolt + .25f + d / full * 2.5f);
      const float a = wrapPi(me.hurtYaw - me.yaw);
      for (int i = 0; i < 1 + (int)(d > 9) + (int)(d > 24); i++) {
        const float q = -PI / 2 + a + rn.r(-.6f, .6f), rad = rn.r(.66f, .98f);
        splash(.5f + .5f * rad * cosf(q), .5f + .5f * rad * sinf(q), rn.r(70, 120) + std::min(110.f, d * 3), rn.r(5, 9), true);
      }
    }
    hpWas = me.hp;
    if (me.armor < armWas - .01f) armGone = 0;
    armWas = me.armor;
    armGone += dt;
    hpA = damp(hpA, sat(me.hp / full), 9, dt);
    armA = damp(armA, sat(me.armor / std::max(50.f, st.armor)), 9, dt);
    jolt = damp(jolt, 0, 6, dt);
    const bool alive = run.phase != DEAD && run.phase != UP && run.phase != DOWN;
    low = damp(low, alive ? sat((.42f - me.hp / full) / .34f) : 0, 3, dt);
    beatPh += dt * (1.05f + 1.05f * low);
    if (beatPh > 1) beatPh -= 1;
    beat = low * (expf(-beatPh * 9) + .6f * (beatPh > .24f ? expf(-(beatPh - .24f) * 10) : 0));
    // where it came from
    if (me.hurtT < hurtWas - .001f) {
      Hurt &h = hurt[hurtN++ % 6];
      h.yaw = me.hurtYaw;
      h.t = 0;
    }
    hurtWas = me.hurtT;
    for (auto &h : hurt) h.t += dt;
    for (auto &s : splat) s.t += dt;
    for (auto &c : call) c.t += dt;
    for (auto &l : log_) l.t += dt;
    slow = damp(slow, run.slow < .9f ? 1.f : 0.f, 9, dt);
    // who was hit, and who went down
    const long payD = run.pay - payWas;
    int hits = 0, heads = 0, down = 0, kinds[Z_N] = {}, near_ = 0;
    for (int i = 0; i < ZMAX; i++) {
      Seen &s = seen[i];
      const Zed &z = zed[i];
      if (s.live) {
        if (!z.on || z.id != s.id || z.dead) {
          kinds[s.kind]++, down++;
          if (len(z.p - me.p) < 2.4f) near_++;
        } else if (z.hp < s.hp - .5f) {
          hits++;
          if (z.cut[ZP_HEAD] > s.head) heads++;
        }
      }
      s.live = z.on && !z.dead;
      s.id = z.id;
      s.kind = clampi(z.kind, 0, Z_N - 1);
      s.hp = z.hp;
      s.head = z.cut[ZP_HEAD];
    }
    hitT += dt, headT += dt, killT += dt, goreT += dt, multiT += dt, multiShow += dt;
    if (metT > 0 || cardT > cardD - .2f) metT += dt;
    const int k = run.kills - killsWas;
    if (k > 0) {
      killT = 0;
      if (multiT > .45f) multi = 0;
      multi += k;
      multiT = 0;
      if (multi >= 3) {
        multiShow = 0;
        multiBest = std::max(multiBest, multi);
      }
      int left_ = k;
      for (int i = 0; i < Z_N; i++) {
        const int n = std::min(left_, kinds[i]);
        byKind[i] += n;
        left_ -= n;
      }
      byKind[0] += left_;
      const int by = run.combo > combo || !run.combo ? held.arm : -1;
      for (int i = 0; i < Z_N; i++)
        if (kinds[i]) {
          if (log_[0].kind == i && log_[0].arm == by && log_[0].t < .5f)
            log_[0].n += kinds[i], log_[0].t = 0;
          else {
            for (int q = 4; q > 0; q--) log_[q] = log_[q - 1];
            log_[0] = Log{i, by, kinds[i], run.heads > headsWas, 0};
          }
        }
      const float up_ = powf(2, clampf((float)run.combo - 1, 0, 9) / 12);  // a streak climbs, half a tone for each
      if (run.heads > headsWas)
        headT = 0, snd.play(SX_HEADSHOT, .48f, 0, up_);
      else
        snd.play(SX_KILL, .46f, 0, up_);
      if (near_ && goreT > .3f) {
        goreT = 0;
        for (int i = 0; i < 2; i++) splash(rn.f() < .5f ? rn.r(.02f, .3f) : rn.r(.7f, .98f), rn.r(.08f, .9f), rn.r(60, 150), rn.r(3.5f, 6), false);
      }
    } else if (hits && fireT < .5f && hitT > .04f) {
      hitT = 0;
      if (heads) headT = std::min(headT, .12f);
      snd.play(SX_HIT, .62f);
    }
    killsWas = run.kills;
    headsWas = run.heads;
    // the streak
    if (run.combo > combo) {
      comboT = 0;
      comboMost = std::max(.1f, run.comboT);
      comboBest = std::max(comboBest, run.combo);
    }
    if (run.combo < combo && combo >= 4) comboEnd = 0;
    combo = run.combo;
    comboT += dt;
    comboEnd += dt;
    comboMost = std::max(comboMost, run.comboT);
    comboLeft = sat(run.comboT / comboMost);
    // money
    if (payD) payT = 0;
    if (run.bill != billWas) {
      const long d = run.bill - billWas;
      billRun = billT > 2.2f ? d : billRun + d;
      billT = 0;
      if (run.bill / 1500 != billWas / 1500) {
        static const char *const S[] = {"Chipped wall tile, historic. You are at $%s and I am still counting.", "$%s in damages. The city sends its regards and a man with a clipboard.",
                                        "That was load-bearing. $%s so far. You pay a slice of it, I pay an attorney."};
        const bool hers = outside[1] <= 0 && !quotes;
        own(1, S[billSaid % 3]);
        if (hers) quote[0].voice = MARCY_TILE + billSaid % 3;  // she says it without the sum
        billSaid++;
      }
    }
    payWas = run.pay;
    billWas = run.bill;
    payT += dt, billT += dt;
    pay = Hud::chase(pay, (double)run.pay, dt, 40);
    cashA = Hud::chase(cashA, (double)bank(), dt, 260);
    // the gun
    if (held.arm != arm) arm = held.arm, mag = held.mag, armT = 0, rise = 0;
    armT += dt, fireT += dt, emptyT += dt;
    if (held.mag < mag && arm != AR_SAW && arm != AR_BAT) {
      fireT = 0;
      for (int i = held.mag; i < std::min(mag, held.mag + 3); i++) {
        Spent &s = spent[spentN++ % 12];
        s.t = 0;
        s.vx = rn.r(120, 220);
        s.vy = rn.r(-300, -200);
        s.w = rn.r(-14, 14);
        s.arm = arm;
      }
      rise = 1;
      if (arm == AR_RPG) rockets += mag - held.mag;
    }
    if (in.down[K_FIRE] && (arm == AR_SAW || arm == AR_BAT)) fireT = 0;
    if (arm == AR_SAW && in.down[K_FIRE]) sawT += dt;
    if (in.hit[K_FIRE] && arm != AR_SAW && arm != AR_BAT && held.mag <= 0 && !me.frozen) emptyT = 0;
    mag = held.mag;
    rise = damp(rise, 0, 22, dt);
    for (auto &s : spent) s.t += dt;
    loadA = held.reloadT < 0 ? -1.f : held.reloadT > 1 ? held.reloadT - floorf(held.reloadT) : held.reloadT;  // a shotgun counts its shells
    const float sp = len(flat(me.v));
    static const float base[AR_N] = {14, 7, 9, 26, 18, 16, 6};
    const float want = (base[clampi(arm, 0, AR_N - 1)] + held.heat * 22 + (fabsf(me.kickP) + fabsf(me.kickY)) * 260 + sp * 1.7f + (me.ground ? 0 : 14) - (me.crouch ? 3 : 0)) * (1 - .62f * held.aim);
    spread = damp(spread, want, spread < want ? 40.f : 13.f, dt);
    cards(in, dt);
    learn(in, dt);
    shop(in, dt);
    receipt(in, dt);
  }
  void cards(const Input &in, float dt) {
    if (cardT < cardD)
      for (int i = 0; i < sumN; i++)
        if (cardT < sumAt(i) && cardT + dt >= sumAt(i)) snd.play(sums[i].loss ? SX_CLANK : SX_CASH, .32f, 0, sums[i].loss ? 1.3f : 1 + .12f * i);
    cardT += dt;
    if (!nextA.empty() && cardT >= cardD) {
      const std::string a = nextA, b = nextB;
      nextA.clear();
      if (run.phase == nextIn) card(a, b, nextD);
    }
    if (run.phase == FIGHT && cardT > .5f && (in.down[K_FIRE] || jolt > .2f)) cardT = std::max(cardT, cardD - .3f);  // there is work to do
    const bool fresh = run.phase != phaseWas;
    if (run.wave != waveWas && run.phase == FIGHT) card(fmt("WAVE %d: ", run.wave) + waveSay(run.wave)[0], waveSay(run.wave)[1], 4);
    if (fresh && run.phase == CLEAR && run.t < 1) {
      if (run.wave == 1) own(1, term(4), 6);
      else if (rn.f() < .4f) own(1, term(rn.i(4)), 6);
    }
    if (fresh && (run.phase == BOARD || (run.phase == RIDE && phaseWas != BOARD))) rideFrom = run.station;
    phaseWas = run.phase;
    for (auto &o : outside) o -= dt;
    const bool hangs = cardT < cardD - .2f || !nextA.empty();  // Marcy lets him read what hangs from the ceiling before she speaks up
    toastA = damp(toastA, (quotes && quote[0].who == 1 && quoteT > 0) || (metNow >= 0 && metT > 0 && metT < 6.5f) ? 1.f : 0.f, 9, dt);
    if (quotes) {
      if (quote[0].who != 1 || quoteT > 0 || !hangs) {
        if (quoteT <= 0) {
          const size_t at = quote[0].s.find("%s");  // the damage as it stands when she says it
          if (at != std::string::npos) quote[0].s.replace(at, 2, commas(run.bill));
          if (quote[0].voice >= 0) noiseMarcy(quote[0].voice);
        }
        quoteT += dt;
      }
      if (quoteT > quote[0].d) {
        quoteT = 0;
        for (int i = 1; i < quotes; i++) quote[i - 1] = quote[i];
        quotes--;
      }
    } else {
      quoteT = 0;
      quietT += dt;
      if (run.phase == READY || run.phase == FIGHT || run.phase == CLEAR) {
        if (quietT > 26 && outside[0] <= 0 && !quotes) snd.play(SX_CHIME, .22f), own(0, pa(rn.i(16)), 6.5f);  // in a fight nobody gets more of it than the bell
        if (quietT > 11 && outside[2] <= 0) {
          if (combo >= 6 && comboT < .1f) own(2, bark(rn.i(30)), 2.6f);
          else if (jolt > .8f) own(2, bark(rn.f() < .5f ? 4 : 26), 2.4f);
        }
      }
    }
  }
  // What he has not done yet is explained once, one thing at a time.
  enum Tip { TIP_WALK, TIP_FIRE, TIP_LOAD, TIP_GUNS, TIP_HEAD, TIP_RAIL, TIP_SHOP, TIP_GO, TIP_LIGHT, TIP_SLIDE, TIP_N };
  static const char *tipText(int i) {
    static const char *T[TIP_N] = {"[W] [A] [S] [D] Walk   [SHIFT] Run   [SPACE] Jump",
                                   "[CLICK] Fire   [RIGHT CLICK] Aim",
                                   "[R] Reload before they notice",
                                   "[1] to [7] or the wheel: change tools. Bats never run dry",
                                   "Go for the head. It is in the name",
                                   "Watch the third rail. It bites harder than they do",
                                   "[E] Supply. Marcy gives no discounts",
                                   "Board the train for more money, or take the stairs and keep what you have",
                                   "[V] Flashlight. The bulbs down here are not on your side",
                                   "Run and press [X] to slide. Works on wet tile and on ankles"};
    return T[i];
  }
  void learn(const Input &in, float dt) {
    walked += len(flat(me.v)) * dt;
    knows |= career.told;
    auto know = [&](int i) { knows |= 1u << i, career.told |= 1u << i; };
    if (walked > 2.5f) know(TIP_WALK);
    if (fireT < .1f) know(TIP_FIRE);
    if (held.reloadT > 0) know(TIP_LOAD);
    for (int k = K_1; k <= K_6; k++)
      if (in.hit[k]) know(TIP_GUNS);
    if (held.want >= 0) know(TIP_GUNS);
    if (run.heads >= 3) know(TIP_HEAD);
    if (shopA > .5f) know(TIP_SHOP);
    if (in.hit[K_V]) know(TIP_LIGHT);
    if (in.hit[K_X]) know(TIP_SLIDE);
    if (run.phase == BOARD || run.phase == RIDE) know(TIP_GO);
    int want = -1;
    auto ask = [&](int i, bool when) {
      if (want < 0 && when && !(knows >> i & 1)) want = i;
    };
    const bool fight = run.phase == FIGHT, calm = run.phase == CLEAR && !open_();
    ask(TIP_RAIL, me.p.y < -.6f && run.phase != RIDE);
    ask(TIP_LOAD, fight && gunMag(arm) > 1 && arm != AR_SAW && arm != AR_BAT && held.mag * 4 <= gunMag(arm));
    ask(TIP_FIRE, fight && run.t > .5f);
    ask(TIP_WALK, (run.phase == READY && run.t > .3f) || (fight && run.t > 3 && !run.kills && fireT > 2));
    ask(TIP_SHOP, calm && upgradeCount() > 0 && run.t > 1);
    ask(TIP_GO, calm && run.t > 1);
    ask(TIP_GUNS, fight && run.t > 9);
    ask(TIP_HEAD, fight && run.kills > 5 && run.t > 5);
    ask(TIP_LIGHT, run.phase == READY && run.wave > 1 && run.t > 1);
    ask(TIP_SLIDE, fight && run.wave > 1 && run.t > 6);
    if (tip >= 0) {
      tipT += dt;
      const bool over = ((knows >> tip & 1) && tipT > .6f) || tipT > (tip == TIP_GO ? 12.f : 7.f) || (want != tip && (tipT > 2 || (tip == TIP_WALK && fight)));  // whoever is being bitten does not read about walking
      if (over) {
        if (tipT > 4) know(tip);
        tipOut += dt * 4;
        if (tipOut > 1) tip = -1;
      }
    } else if (want >= 0)
      tip = want, tipT = tipOut = 0;
  }

  // ---- the supply page ----
  bool shopping = false;
  bool open_() const { return shopping; }
  static int gunOf(const Upgrade &u) { return u.key && !strncmp(u.key, "arm", 3) && (u.key[3] == '_' || isdigit((unsigned char)u.key[3])) ? clampi(atoi(u.key + 3 + (u.key[3] == '_')), 0, AR_N - 1) : -1; }
  static bool ammo(const Upgrade &u) { return u.key && (!strcmp(u.key, "refill") || !strcmp(u.key, "ammo")); }
  static bool medic(const Upgrade &u) { return u.key && !strcmp(u.key, "medic"); }
  static bool single(const Upgrade &u) { return gunOf(u) >= 0 || ammo(u) || medic(u) || u.most <= 1; }
  static bool locked(const Upgrade &u) { return u.price < 0 && !sold(u); }
  static bool sold(const Upgrade &u) { return u.most > 0 && u.level >= u.most; }
  static bool idle(const Upgrade &u) { return medic(u) && u.price < 0; }  // nothing hurts
  static int forGun(const Upgrade &u) {  // a part for a tool he does not have yet: that tool, else -1
    const int a = !u.key ? -1 : !strncmp(u.key, "saw", 3) ? AR_SAW : !strncmp(u.key, "rocket", 6) ? AR_RPG : -1;
    return a >= 0 && !(career.arms >> a & 1) ? a : -1;
  }
  int pickOf() const {  // what a sensible man would buy now
    int best = -1;
    float bs = -1;
    const long c = bank();
    const int g = held.arm == AR_SAW ? 2 : gunMag(held.arm), load = g > 0 ? (gunSpare(held.arm) + held.mag) : 999;
    for (int i = 0; i < upgradeCount(); i++) {
      const Upgrade u = upgradeAt(i);
      if (sold(u) || locked(u) || u.price > c || forGun(u) >= 0) continue;
      float s = 3 - .5f * u.level - (float)u.price / std::max(1.f, (float)c) * .8f;
      if (ammo(u)) s = held.arm != AR_BAT && load < g * 2 ? 9 : .1f;
      if (gunOf(u) >= 0) s = 6 + .1f * gunOf(u);
      if (u.key && !strcmp(u.key, "damage")) s += 1;
      if (u.key && !strcmp(u.key, "max health")) s += .8f;
      if (medic(u)) s = me.hp < st.hp * .5f ? 8 : .1f;
      if (s > bs) bs = s, best = i;
    }
    return best;
  }
  int goalOf() const {  // what he is saving for: the next gun, or the cheapest thing there is
    int best = -1;
    for (int i = 0; i < upgradeCount(); i++) {
      const Upgrade u = upgradeAt(i);
      if (sold(u) || locked(u) || ammo(u) || medic(u) || forGun(u) >= 0) continue;
      if (gunOf(u) >= 0) return i;
      if (best < 0 || u.price < upgradeAt(best).price) best = i;
    }
    return best;
  }
  int cols() const { return 6; }
  // What the next punch changes, tried out on the numbers themselves.
  std::string gain, gainB;
  int gainOf = -1, gainLevel = -1;
  void weigh() {
    if (sel == gainOf && sel < upgradeCount() && upgradeAt(sel).level == gainLevel) return;
    gain.clear();
    gainB.clear();
    gainOf = sel;
    if (sel < 0 || sel >= upgradeCount()) return;
    const Upgrade u = upgradeAt(sel);
    gainLevel = u.level;
    const int k = sel - (AR_N - AR_SMG);
    if (single(u) && !(u.key && !strncmp(u.key, "revive", 6))) return;
    if (k < 0 || k >= 24 || sold(u)) return;
    const Stats a = st;
    career.level[k]++;
    outfit();
    const Stats b = st;
    career.level[k]--;
    outfit();
    st = a;
    auto pct = [&](const char *n, float p, float q) {
      if (fabsf(p - q) > 1e-4f) gain = fmt("%s %d%%", n, (int)roundf(p * 100)), gainB = fmt("%d%%", (int)roundf(q * 100));
    };
    auto num = [&](const char *n, float p, float q, const char *f, const char *g) {
      if (fabsf(p - q) > 1e-4f) gain = std::string(n) + " " + fmt(f, p), gainB = fmt(g, q);
    };
    pct("Damage", a.damage, b.damage), pct("Fire rate", a.rate, b.rate), pct("Rounds", a.mag, b.mag), pct("Reload speed", a.reload, b.reload), pct("Kick", a.recoil, b.recoil);
    num("Health", a.hp, b.hp, "%.0f", "%.0f"), num("Armor", a.armor, b.armor, "%.0f", "%.0f"), num("Healing", a.regen, b.regen, "%.1f", "%.1f a second"), pct("Speed", a.speed, b.speed);
    pct("Fuel", a.fuel, b.fuel), pct("Saw damage", a.saw, b.saw), num("Rockets", (float)a.rockets, (float)b.rockets, "%.0f", "%.0f"), pct("Blast", a.rocketR, b.rocketR), pct("Pay", a.pay, b.pay);
    pct("Lucky shots", a.crit, b.crit), num("Second chances", (float)a.revive, (float)b.revive, "%.0f", "%.0f");
  }
  void shut() {
    if (!shopping) return;
    shopping = false;
    me.frozen = false;
    shopT = 0;
    snd.play(SX_DOOR, .3f, 0, 1.5f);
  }
  void buy() {
    const int n = upgradeCount();
    if (sel < 0 || sel >= n) return;
    const Upgrade u = upgradeAt(sel);
    if (!sold(u) && !locked(u) && upgradeBuy(sel)) {
      buyT = 0;
      bought = sel;
    } else {
      noT = 0;
      snd.play(SX_NOPE, .5f);
    }
  }
  void shop(const Input &in, float dt) {
    const bool may = run.phase == CLEAR || run.phase == BOARD || run.phase == RIDE;
    shopT += dt, buyT += dt, noT += dt, curT += dt;
    shopA = damp(shopA, shopping ? 1.f : 0.f, 17, dt);
    if (shopping && !may) shut();
    if (!shopping) {
      if (!may || me.frozen || shopT < .15f) return;
      const bool busy = run.phase == CLEAR && (atStairs() || len(flat(stationExit() - me.p)) < 2.6f);
      if (!in.hit[K_HELP] && !(in.hit[K_ACT] && !busy)) return;
      shopping = true;
      me.frozen = true;
      shopT = 0;
      holdT = 0;
      cashA = (double)bank();
      holdK = -1;
      sel = pickOf();
      if (sel < 0 || ammo(upgradeAt(sel))) sel = std::max(0, std::max(sel, goalOf()));
      curT = 9;
      snd.play(SX_START, .25f, 0, 1.8f);
      snd.play(SX_DOOR, .35f, 0, 1.2f);
      return;
    }
    me.frozen = true;
    weigh();
    if (shopT < .08f) return;
    const int n = upgradeCount(), c = cols();
    if (in.hit[K_ACT] || in.hit[K_HELP] || in.hit[K_PAUSE] || in.hit[K_AIM]) return shut();
    if (!n) return;
    // a step for each press, and a run along the shelf for as long as the key stays down
    int step = -1;
    for (int k : {K_UP, K_DOWN, K_LEFT, K_RIGHT})
      if (in.hit[k]) step = holdK = k, holdT = 0;
    if (holdK >= 0 && !in.down[holdK]) holdK = -1;
    if (holdK >= 0 && step < 0 && (holdT += dt) > .35f) holdT -= .11f, step = holdK;
    int s = sel;
    if (step == K_RIGHT) s = std::min(n - 1, s + 1);
    if (step == K_LEFT) s = std::max(0, s - 1);
    if (step == K_DOWN) s = s + c < n ? s + c : s / c < (n - 1) / c ? n - 1 : s;
    if (step == K_UP) s = s - c >= 0 ? s - c : s;
    int at = -1;
    if (curT < 3)
      for (auto &q : spots)
        if (curX >= q.x && curX < q.x + q.w && curY >= q.y && curY < q.y + q.h) at = q.id;
    if (at >= 0 && at < n && curT < .05f) s = at;
    if (s != sel) sel = s, snd.play(SX_CLICK, .25f, 0, 1.7f);
    if (in.hit[K_FIRE] && at == 999) return shut();
    if (in.hit[K_OLLIE] || in.hit[K_OK] || (in.hit[K_FIRE] && ((at >= 0 && at <= n) || at == 1000))) buy();
    if (in.hit[K_RESET])
      for (int i = 0; i < n; i++)
        if (ammo(upgradeAt(i))) {
          sel = i;
          buy();
          break;
        }
  }

  // ---- the slip ----
  void receipt(const Input &in, float dt) {
    const bool on = run.phase == DEAD || run.phase == UP;
    if (!on) {
      slipOn = done = false;
      return;
    }
    if (!slipOn) {
      slipOn = true;
      done = false;
      slipT = 0;
      slipShown = 0;
      write();
    }
    slipT += dt;
    const int want = clampi((int)((slipT - .7f) / .11f), 0, (int)rows.size());
    if (want > slipShown) {
      slipShown = want;
      const int k = rows[want - 1].style;
      snd.play(k == 4 ? SX_CASH : SX_TAPE, k == 4 ? .8f : .22f, .3f, k == 4 ? 1 : rn.r(1.7f, 2));
    }
    const bool key = in.hit[K_OLLIE] || in.hit[K_OK] || in.hit[K_ACT] || in.hit[K_FIRE] || in.hit[K_PAUSE];
    if (key && slipT > .5f) {
      if (slipShown < (int)rows.size())
        slipT = .7f + .11f * rows.size(), slipShown = (int)rows.size() - 1;
      else
        done = true;
    }
  }
  static std::string usd(long v) { return (v < 0 ? "-$" : "$") + commas(labs(v)); }
  static bool tiles(int i) { return slip[i].sum < 0 && strstr(slip[i].text, "the tiles"); }
  void write() {
    rows.clear();
    auto add = [&](const std::string &l, const std::string &r, int s = 0) {
      if (s != 3 || rows.back().style != 3) rows.push_back({l, r, s});
    };
    const bool dead = run.phase == DEAD;
    slipLine = slipNote && *slipNote ? slipNote : dead ? died(rn.i(9)) : left(rn.i(8));
    add("HEADHUNT", "", 1);
    add("TEMP WORK FOR PEOPLE WITH SHOTGUNS", "", 2);
    add(fmt("NIGHT DISPATCH  37 ST   SHIFT %04d", career.shifts + career.deaths + 1), "", 2);
    add("", "", 3);
    add("CONTRACTOR", "DEX");
    add("STATION", up(stationName(run.station)));
    add("WAVES / STOPS", fmt("%d / %d", run.wave, run.stop));
    add("", "", 3);
    for (int i = 0; i < Z_N; i++)
      if (byKind[i]) add(up(who(i).a), fmt("x%d", byKind[i]));
    if (comboBest > 1) add("BEST STREAK", fmt("%d IN A ROW", comboBest));
    if (multiBest > 2) add(up(multiName(multiBest)), fmt("%d AT ONCE", multiBest));
    if (rockets) add("UNAUTHORIZED ROCKET BLAST", fmt("x%d", rockets));
    if (sawT > 6) add("EXCESSIVE CHAINSAW IDLING", fmt("%.0f SEC", sawT));
    bool billed = false;  // the whole damage and his share of it belong together
    for (int i = 0; i < slipN; i++) billed |= tiles(i);
    if (run.bill && !billed) add("DAMAGE " + usd(run.bill), "BLAMED ON WEATHER");
    if (slipN) add("", "", 3);
    for (int i = 0; i < slipN; i++) {
      add(tiles(i) ? "DAMAGE ON FILE " + usd(run.bill) + ", YOUR SHARE" : up(slip[i].text), usd(slip[i].sum), slip[i].sum < 0 ? 5 : 0);
    }
    add("", "", 3);
    add("TAKE HOME", usd(run.pay), 4);
    add("", "", 3);
    add("THANK YOU. DO NOT CALL US.", "", 2);
  }
  static std::string up(std::string s) {
    for (auto &c : s) c = (char)toupper((unsigned char)c);
    return s;
  }
  // ---- signs ----
  static void enamel(float x, float y, float w, float h, float a = 1) {  // a black enamel plate with the white line along its top
    ink.shade(x - 3, y, w + 6, h + 5, 6, 8, C(0, .5f * a));
    ink.box(x, y, w, h, 4, C(0x1b1b1f, .97f * a), C(0x0a0a0c, .97f * a), 1, C(0x34343a));
    ink.box(x + 7, y + 6, w - 14, 1.7f, 0, C(WHITE, .92f * a));
    ink.poly({{x + w * .62f, y + 1}, {x + w * .74f, y + 1}, {x + w * .74f - h * .7f, y + h - 1}, {x + w * .62f - h * .7f, y + h - 1}}, C(0xffffff, .035f * a));
  }
  static void bullet(float x, float y, float r, const std::string &s, unsigned col, float a = 1) {
    ink.disc(x, y, r, C(col, a));
    const float w = ink.width(FN_BODY, r * 1.5f, s);
    ink.text(FN_BODY, w > r * 1.5f ? r * 1.5f * r * 1.5f / w : r * 1.5f, x, y + r * .02f, C(col == 0xfccc0a ? 0x111111 : 0xffffff, a), s, 0);
  }
  static void mosaic(float x, float y, float w, float h, float cell, unsigned a, unsigned b, int pattern, float al = 1) {
    ink.local(12, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0, w * .5f * ink.tf.k, h * .5f * ink.tf.k, 1, cell * ink.tf.k, (float)pattern, C(a, al), C(a, al), C(b));
  }
  static void bitten(float x, float y, float w, float h, float at, vec4 top, vec4 foot, unsigned core, float s = 0) {  // a card that ends in tooth marks at x + at
    ink.local(10, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0, w * .5f * ink.tf.k, h * .5f * ink.tf.k, 8 * ink.tf.k, at >= w - 1 ? 9999 : (at - w * .5f) * ink.tf.k, s, top,
              foot, C(core));
  }
  static void paper(float x, float y, float w, float h, vec4 c, bool both) {
    ink.local(11, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0, w * .5f * ink.tf.k, h * .5f * ink.tf.k, 0, 9 * ink.tf.k, both ? 1 : 0, c, c, c);
  }
  static std::string feet(float m) { return fmt("%d ft", (int)(m * 3.2808f + .5f)); }

  // ---- on the lens ----
  void lens() {
    const float W = ink.W, H = ink.H;
    for (auto &s : splat) {
      const float a = sat(s.t * 16) * sat((s.life - s.t) / 1.8f);
      if (a < .01f) continue;
      const float r = s.r * (1 + .10f * sat(s.t * 9));
      Ink::Turn q(ink, s.x * W, s.y * H, s.rot);
      ink.local(9, s.x * W, s.y * H, r, r * 1.6f, 0, r, 0, 0, .10f + .55f * (1 - expf(-s.t * .45f)), s.seed, C(s.mine ? 0x8a0f0a : 0x4d1210, a), C(s.mine ? 0x8a0f0a : 0x4d1210, a),
                C(s.mine ? 0x3a0303 : 0x1c0605));
    }
    const float k = std::max(low * (.55f + .4f * beat), jolt * .55f);
    if (k > .01f) ink.local(8, W * .5f, H * .5f, W * .5f, H * .5f, 0, W * .5f, H * .5f, k, 0, .37f, C(0x7c0705, sat(k * 2.2f) * .85f), C(0x7c0705, sat(k * 2.2f) * .85f), C(0x2a0101));
  }
  mat4 VP;
  bool place(vec3 p, float &x, float &y) const {  // false: out of the picture, x and y are then on its rim
    const float *m = VP.m, w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    const vec3 c = xform(VP, p);
    const float d = std::max(.02f, fabsf(w));
    vec2 q{c.x / d, -c.y / d};
    const bool in = w > .1f && fabsf(q.x) < .88f && fabsf(q.y) < .72f;
    if (!in) {
      if (w <= .1f) q.y = fabsf(q.y) + .3f;
      const float g = std::max(fabsf(q.x) / .86f, fabsf(q.y) / .66f);
      q = q * (1 / std::max(g, .01f));
    }
    x = (q.x * .5f + .5f) * ink.W;
    y = (q.y * .5f + .5f) * ink.H;
    if (!in) y = clampf(y, ink.H * .34f, ink.H * (fabsf(q.x) > .5f ? .66f : .72f));  // clear of the corners
    return in;
  }
  void words(vec3 eye) {  // pay at the bodies
    struct {
      float x, y, z;
    } had[40];
    int hadN = 0;
    for (auto &c : call) {
      if (c.t > 1.5f) continue;
      const float *m = VP.m;
      const vec3 p = c.at + vec3{0, .25f + .75f * (1 - expf(-c.t * 2.6f)), 0};
      if (m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15] < .3f) continue;
      float x, y;
      if (!place(p, x, y)) continue;  // a sum for somebody out of the picture is on the meter anyway
      const float d = len(p - eye), z = clampf(110 / std::max(d, 1.f), 14, 25) * (1 + .55f * sat(1 - c.t * 8)), a = sat((1.5f - c.t) * 3);
      if (c.sum) x += c.side * 16 * sat(c.t * 3);
      else y -= z * .6f;
      for (int k = 0; k < hadN; k++)  // never one on top of the other
        if (fabsf(x - had[k].x) < (z + had[k].z) * 1.6f && fabsf(y - had[k].y) < (z + had[k].z) * .55f) y = had[k].y - (z + had[k].z) * .56f, k = -1;
      had[hadN++] = {x, y, z};
      Ink::Turn r(ink, x, y, c.side * .10f);
      ink.text(FN_STEN, z, x, y, C(c.col, a), c.s, 0, ol(z * .11f, Ink::NIGHT, z * .05f));
    }
  }
  void marker(const Mark &k) {
    float x, y;
    const bool in = place(k.p, x, y), foe = !*k.text || k.col == 0xff5a4a;
    const float d = len(flat(k.p - me.p)), cx = ink.W * .5f, cy = ink.H * .5f;
    if (foe) {  // the last ones hide well
      const float g = in ? PI : atan2f(y - cy, x - cx) + PI / 2;
      ink.icon(IC_ARROW, x, y + sinf(t * 6) * 4 * in, 22, C(k.col), ol(2.6f), g);
      if (*k.text) ink.text(FN_BODY, 16, x, y - 24, C(0xffffff), k.text, 0, ol(2.2f));
      return;
    }
    if (in) y += sinf(t * 3.2f) * 3;
    std::string s = k.text, key;
    if (s.size() > 3 && s[0] == '[' && s[2] == ']') key = s.substr(1, 1), s = s.substr(4);
    const std::string f = feet(d);
    const float kw = key.empty() ? 0 : ink.keyW(key, 14) + 7, w = kw + std::max(ink.width(FN_BODY, 20, s), 40.f) + 54 + (key.empty() ? ink.width(FN_BODY, 15, f) + 10 : 0);
    x = clampf(x, w * .5f + 20, ink.W - w * .5f - 20);
    const float l = x - w * .5f, yWas = y, H = ink.H;
    auto off = [&](float wide, float y0, float y1, float to) {  // Marcy, the streak and the name of the tool in his hand have the right rim for themselves
      if (l + w > ink.W - wide && y + 24 > y0 && y - 24 < y1) y = to;
    };
    if (toastA > .05f) off(360, 110, 236, 264);
    if (combo >= 2 || comboEnd < .5f || multiShow < 1.6f) off(310, H * .345f - 50, H * .345f + 92, H * .345f + 122);
    if (armT < 2.4f) off(230, H - 250, H - 214, H - 280);
    if (hang() > .1f && y < 270 && l < ink.W - 260 && l + w > 260) y = 270;  // nor behind a sign
    const bool moved = fabsf(y - yWas) > 1;
    enamel(l, y - 19, w, 38);
    ink.disc(l + 21, y + 2, 12, C(k.col));
    if (in && !moved)
      ink.icon(s == "BOARD" ? IC_ARROW : IC_WALK, l + 21, y + 2, 16, C(0x111111));
    else
      ink.icon(IC_ARROW, l + 21, y + 2, 16, C(0x111111), Fx(), in ? atan2f(yWas - y, 0) + PI / 2 : atan2f(yWas - cy, x - cx) + PI / 2);
    if (kw > 0) ink.key(l + 42, y + 2.5f, key, 14);
    ink.text(FN_BODY, 20, l + 41 + kw, y + 2.5f, C(WHITE), s);
    if (key.empty()) ink.text(FN_BODY, 15, l + w - 12, y + 3, C(0xb9b6ad), f, 1);
    if (in && !moved) ink.poly({{x - 6, y + 19}, {x + 6, y + 19}, {x, y + 28}}, C(0x0a0a0c));
  }

  // ---- the middle ----
  static void dash(float x, float y, float w, float h, vec4 c) {
    ink.box(x - 1.2f, y - 1.2f, w + 2.4f, h + 2.4f, 1.6f, C(0, .55f * c.w));
    ink.box(x, y, w, h, .8f, c);
  }
  void cross() {
    const float X = ink.W * .5f, Y = ink.H * .5f, s = spread;
    const bool loading = held.reloadT >= 0, dry = gunMag(arm) > 0 && held.mag <= 0 && arm != AR_BAT;
    const vec4 c = C(dry ? RED : WHITE, loading ? .35f : .95f);
    switch (arm) {
      case AR_BAT:
        ink.arc(X, Y, 15, 4.6f, .18f * PI, .82f * PI, C(0, .5f * c.w));
        ink.arc(X, Y, 15, 2.2f, .19f * PI, .81f * PI, c);
        break;
      case AR_SMG:
        dash(X - s - 11, Y - 1, 11, 2, c), dash(X + s, Y - 1, 11, 2, c), dash(X - 1, Y + s, 2, 11, c);
        break;
      case AR_SHOTGUN:
        for (int i = 0; i < 4; i++) {
          const float a = PI / 4 + i * PI / 2;
          ink.arc(X, Y, s, 4.8f, a - .38f, a + .38f, C(0, .5f * c.w));
          ink.arc(X, Y, s, 2.4f, a - .36f, a + .36f, c);
        }
        break;
      case AR_SAW:
        for (int i = 0; i < 9; i++) {
          const float a = PI * (1.12f + .095f * i) + fmodf(fireT < .1f ? t * 9 : 0, .095f) * PI;
          const vec2 d{cosf(a), sinf(a)}, o{X, Y + 9};
          ink.line(o + d * 19.f, o + d * 25.f, 2.4f, c);
        }
        ink.arc(X, Y + 9, 19, 2, PI * 1.1f, PI * 1.9f, c);
        break;
      case AR_RPG:
        for (float q : {-1.f, 1.f}) dash(X + q * (s + 8) - 1, Y - 12, 2, 24, c), dash(X + (q > 0 ? s + 1 : -s - 8), Y - 12, 7, 2, c), dash(X + (q > 0 ? s + 1 : -s - 8), Y + 10, 7, 2, c);
        for (int i = 1; i < 4; i++) dash(X - 7 + i * 1.5f, Y + i * 13, 14 - i * 3, 1.6f, c);
        break;
      case AR_RAIL:
        for (int i = 0; i < 3; i++) {
          const float a = -PI / 2 + i * TAU / 3, q = s + 7 + 2 * sinf(t * 21 + i);
          const vec2 d{cosf(a), sinf(a)}, n{-d.y, d.x}, o{X, Y};
          ink.poly({o + d * q, o + d * (q + 11) + n * 5.f, o + d * (q + 11) - n * 5.f}, dry ? c : C(0x7fe6ff, c.w));
        }
        break;
      default:
        dash(X - s - 8, Y - 1, 8, 2, c), dash(X + s, Y - 1, 8, 2, c), dash(X - 1, Y - s - 8, 2, 8, c), dash(X - 1, Y + s, 2, 8, c);
    }
    if (arm != AR_BAT && arm != AR_SAW) ink.disc(X, Y, 2.6f, C(0, .5f * c.w)), ink.disc(X, Y, 1.5f, c);
    if (loading) {
      const float u = sat(loadA);
      ink.ring(X, Y, 25, 5, C(0, .5f));
      ink.arc(X, Y, 25, 3, -PI / 2, -PI / 2 + TAU * u, C(GOLD));
    } else if (arm == AR_RAIL && held.charge > .02f) {
      ink.arc(X, Y, 27, 5, -PI / 2, -PI / 2 + TAU * sat(held.charge), C(0, .5f));
      ink.arc(X, Y, 27, 3, -PI / 2, -PI / 2 + TAU * sat(held.charge), C(held.charge > .98f ? 0xffffff : 0x7fe6ff));
    } else if (dry && fmodf(t, .5f) < .34f) {
      const bool none = gunSpare(arm) <= 0;
      const std::string s_ = none ? (arm == AR_SAW ? "OUT OF GAS" : "EMPTY. TRY THE BAT") : "RELOAD";
      const float w = ink.width(FN_BODY, 17, s_) + (none ? 0 : 30);
      if (!none) ink.key(X - w * .5f, Y + 48, "R", 12);
      ink.text(FN_BODY, 17, X - w * .5f + (none ? 0 : 30), Y + 48, C(none ? RED : WHITE), s_, -1, ol(2));
    }
    // it landed
    const float a = sat(1 - hitT * 5), b = sat(1 - killT * 2.6f), hd = sat(1 - headT * 2.2f);
    auto ticks = [&](float r0, float r1, float w, vec4 q) {
      for (int i = 0; i < 4; i++) {
        const float g = PI / 4 + i * PI / 2;
        const vec2 d{cosf(g), sinf(g)}, o{X, Y};
        ink.line(o + d * (r0 - 1), o + d * (r1 + 1), w + 2.4f, C(0, q.w * .55f));
        ink.line(o + d * r0, o + d * r1, w, q);
      }
    };
    if (b > 0)
      ticks(9 + 9 * (1 - b), 23 + 13 * (1 - b), 4, C(RED, sat(b * 2)));
    else if (a > 0)
      ticks(8 + 3 * (1 - a), 16 + 3 * (1 - a), 2.2f, C(0xffffff, a));
    if (hd > 0 && b > 0) {  // the skull gives way
      const float q = 1 - hd;
      for (int i = 0; i < 9; i++) {
        const float g = i * TAU / 9 + .3f, r = 30 + 46 * (1 - expf(-q * 5)), z = 7 * hd;
        const vec2 d{cosf(g), sinf(g)}, n{-d.y, d.x}, o{X, Y};
        ink.poly({o + d * (r + z * 1.8f), o + d * r + n * z * .55f, o + d * (r - z * .6f), o + d * r - n * z * .55f}, C(i % 3 ? 0xffffff : RED, hd));
      }
      const float z = 21 * (1 + .6f * sat(1 - headT * 9));
      Ink::Turn r(ink, X, Y - 46, .16f * sinf(headT * 40) * sat(1 - headT * 4));
      ink.icon(IC_SKULL, X, Y - 46 - 8 * q, z, C(0xffffff, sat(hd * 2)), ol(3, 0x7c0705));
    }
    for (auto &h : hurt)
      if (h.t < 1.3f) {
        const float g = -PI / 2 + wrapPi(h.yaw - me.yaw), q = sat((1.3f - h.t) * 1.6f), r = 148 + 14 * sat(1 - h.t * 6);
        for (int i = 0; i < 4; i++) ink.arc(X, Y, r + i * 4, 5.4f, g - .46f + .09f * i, g + .46f - .09f * i, C(i ? 0xd3160c : 0xff5a3c, q * (.95f - .16f * i)));
        const vec2 d{cosf(g), sinf(g)}, n{-d.y, d.x}, o{X, Y};
        ink.poly({o + d * (r + 34), o + d * (r + 17) + n * 14.f, o + d * (r + 17) - n * 14.f}, C(0xff5a3c, q));
      }
    if (me.grab > .02f) {
      const float w = 230, y = Y + 104, sh = sinf(t * 46) * 3;
      Ink::Turn r(ink, X, y, .02f * sinf(t * 31));
      enamel(X - w * .5f, y - 25, w, 56);
      ink.icon(IC_MOUSE, X - w * .5f + 28 + sh * 2, y + 4, 32, C(GOLD));
      ink.text(FN_BODY, 21, X - w * .5f + 54, y - 3, C(WHITE), "SHAKE HIM OFF");
      ink.box(X - w * .5f + 54, y + 13, w - 70, 8, 2, C(0x3a3a40));
      ink.box(X - w * .5f + 54, y + 13, (w - 70) * sat(me.grab), 8, 2, C(RED));
    }
  }

  // ---- what he carries ----
  void vitals() {
    const float w = 232, h = 78, x = 28 + sinf(t * 61) * jolt * 7, y = ink.H - 28 - h + cosf(t * 53) * jolt * 5, k = 1 + .045f * beat;
    const float full = std::max(1.f, st.hp);
    Ink::Turn r(ink, x + 60, y + h * .5f, -.012f + .03f * jolt * sinf(t * 40), k);
    ink.shade(x - 2, y + 2, w + 4, h + 4, 9, 9, C(0, .5f));
    ink.box(x, y, w, h, 8, C(0x121115, .72f), C(0x121115, .72f), 1.4f, C(0x57535c, .9f));  // where the rest of the card was
    const bool bad = low > .3f;
    const unsigned ca = bad ? 0xff8f2e : 0xffcf3a, cb = bad ? 0xd9381e : 0xf0a21a;
    if (hpA > .004f) {
      const float at = std::max(12.f, w * hpA + 6);
      if (hpA < .985f && hpA < 1) bitten(x, y, w, h, at + 1.5f, C(0x000000, .35f), C(0x000000, .35f), 0x000000, .4f);
      bitten(x, y, w, h, hpA > .985f ? w : at, C(ca), C(cb), 0xfff3d2, .4f);
      const float e = hpA > .985f ? w : std::max(0.f, at - 17);
      if (e > 8) ink.box(x, y + h - 21, e, 12, 0, C(0x17130f));  // the magnetic stripe
      for (float q = 0; q + 10 < e; q += 13) ink.box(x + 7 + q, y + h - 16, 6, 2, 0, C(0x4a443a));
      const float tx = x + 126, room = e - 134;
      if (room > 40) {
        ink.text(FN_CAPS, 12.5f, tx, y + 16, C(BLUE), room > 80 ? "HEADHUNT" : "HEAD");
        if (room > 80) ink.text(FN_BODY, 10.5f, tx, y + 31, C(BLUE, .85f), "NOT TRANSFERABLE"), ink.text(FN_BODY, 10.5f, tx, y + 43, C(BLUE, .85f), "NOT EDIBLE");
      }
    }
    const int hp = std::max(me.hp > 0 ? 1 : 0, (int)(me.hp + .5f));
    ink.text(FN_STEN, 45, x + 12, y + 29, C(bad && fmodf(t, .4f) < .16f ? 0xffffff : BLUE), fmt("%d", hp), -1, ol(2.6f, 0xfff6dc));
    ink.icon(IC_HEART, x + 24 + ink.width(FN_STEN, 45, fmt("%d", hp)), y + 26, 19 * (1 + .3f * beat), C(RED), ol(2, 0xfff6dc));
    (void)full;
    if (armA > .01f || armGone < 1.2f) {  // phone books, as thick as they still are
      const float by = y - 34, bw = 26 + (w - 26) * armA, bh = 27, fall = armGone < .3f ? sinf(armGone * 60) * 3 : 0;
      ink.shade(x, by + 2, bw + 2, bh + 3, 3, 6, C(0, .5f));
      ink.box(x, by + fall, bw, bh, 2, C(0xf3cf52), C(0xc99b22));
      for (float q = 27; q < bw - 2; q += 4.2f) ink.box(x + q, by + 2 + fall + 1.2f * sinf(q * 2.3f), 1, bh - 4, 0, C(0x7d5d12, .55f));
      ink.box(x, by + fall, 24, bh, 2, C(0x1d4fa8), C(0x12347a));
      ink.box(x + 3, by + 4 + fall, 18, 2, 0, C(0xf3cf52));
      ink.icon(IC_SHIELD, x + 12, by + 16 + fall, 15, C(0xffffff));
      ink.text(FN_STEN, 19, x + bw + 9, by + bh * .5f + fall, C(0xf3cf52), fmt("%d", (int)(me.armor + .5f)), -1, ol(2.2f));
    }
  }
  static void round(int a, float x, float y, float l, float h, float k = 1, float al = 1) {  // one cartridge, its base at x, pointing to the right
    if (a == AR_SHOTGUN) {
      ink.box(x, y - h * .5f, l * .26f, h, 1, C(0xe2b04c, al), C(0x8d6420, al));
      ink.box(x + l * .22f, y - h * .46f, l * .78f, h * .92f, 1.6f, C(Ink::NIGHT, al));
      ink.box(x + l * .24f, y - h * .42f, l * .74f, h * .84f, 1.4f, C(0xe23b2a, al), C(0x8b150d, al));
      return;
    }
    const float b = l * .60f;
    ink.box(x + b * .92f, y - h * .40f, l - b * .92f, h * .80f, h * .4f, C(k > .5f ? 0xc77b45 : 0x7fe6ff, al), C(0x74401d, al));
    ink.box(x + 1.4f, y - h * .46f, b, h * .92f, 1, C(0xecc263, al), C(0x99691d, al));
    ink.box(x, y - h * .5f, 2.2f, h, .6f, C(0xf6d98c, al), C(0x8a5c18, al));
  }
  void ammo_() {
    const float xr = ink.W - 28, yb = ink.H - 28 - 46;
    const int n = gunMag(arm), have = held.mag, spare = gunSpare(arm);
    const float in = 1 - sat(armT * 6), kick = sat(1 - fireT * 9) * 4;
    float left_ = xr;
    const bool few = n > 1 && have * 4 <= n && arm != AR_BAT;
    if (arm == AR_SAW) {  // the can
      const float w = 74, h = 92, x = xr - w + in * 60, y = yb - h, f = sat(held.fuel), sl_ = fireT < .1f ? 2.4f * sinf(t * 37) : .7f * sinf(t * 2);
      ink.shade(x - 2, y + 2, w + 4, h + 4, 8, 8, C(0, .5f));
      ink.box(x + 20, y - 13, 34, 20, 6, C(0x8d120b), C(0x8d120b), 5, C(0xc32217));
      ink.poly({{x + 4, y - 14}, {x + 15, y - 14}, {x + 15, y + 6}, {x + 4, y + 6}}, C(0x26262a));
      ink.box(x, y, w, h, 9, C(0xdf2c1e), C(0x8d120b), 2, C(0x5e0a06));
      ink.box(x + 11, y + 14, w - 22, h - 28, 4, C(0x2a0a07));
      const float ih = (h - 32) * f, ty = y + h - 16 - ih;
      if (ih > 1) {
        ink.poly({{x + 13, ty - sl_}, {x + w - 13, ty + sl_}, {x + w - 13, y + h - 16}, {x + 13, y + h - 16}}, C(0xffc23a, .92f));
        ink.box(x + 17, ty + 4, 4, std::max(0.f, ih - 8), 2, C(0xffffff, .35f));
      }
      for (int i = 1; i < 4; i++) ink.box(x + w - 22, y + 14 + (h - 28) * i / 4.f, 9, 1.4f, 0, C(0xffffff, .6f));
      left_ = x - 14;
      if (spare > 0 && spare < 900) ink.text(FN_BODY, 16, left_, yb - 8, C(0xd8d3c4), spare == 1 ? "1 SPARE CAN" : fmt("%d SPARE CANS", spare), 1, ol(2));
      ink.text(FN_STEN, 46, left_, yb - 40, C(f < .2f && fmodf(t, .4f) < .2f ? RED : WHITE), fmt("%d%%", (int)ceilf(f * 100)), 1, ol(3, Ink::NIGHT, 2));
    } else if (arm == AR_BAT || n <= 0) {
      const float x = xr - 40;
      Ink::Turn r(ink, x, yb - 44, .3f * sat(1 - fireT * 5));
      ink.icon(IC_BAT, x, yb - 44, 78, C(0xcf9a5c), ol(3), 0);
      left_ = xr - 92;
      ink.text(FN_BODY, 15, left_, yb - 24, C(0xd8d3c4), "NO REFILLS NEEDED", 1, ol(2));
    } else if (arm == AR_RPG || arm == AR_RAIL) {
      const int m = arm == AR_RPG ? clampi(std::max(st.rockets, have + spare), 1, 10) : std::min(n, 12), lit_ = arm == AR_RPG ? have + spare : have;
      const float w = arm == AR_RPG ? 24.f : 17.f;
      for (int i = 0; i < m; i++) {
        const float x = xr - w * (i + .5f) + in * 60, y = yb - 40 - (arm == AR_RPG && i < have ? 5 : 0), on = i < lit_;
        if (arm == AR_RPG) {
          const vec4 a = C(on ? 0x6f7a45 : 0x26262a, on ? 1 : .6f), b = C(on ? 0xc9552b : 0x36363c, on ? 1 : .6f);
          ink.poly({{x, y - 36}, {x + 8, y - 19}, {x - 8, y - 19}}, b);
          ink.box(x - 8, y - 20, 16, 13, 2, a);
          ink.box(x - 4, y - 8, 8, 34, 1, a);
          ink.poly({{x - 4, y + 13}, {x + 4, y + 13}, {x + 10, y + 29}, {x - 10, y + 29}}, a);
        } else {
          ink.box(x - 6, y - 32, 12, 60, 3, C(0x1a1d22, .95f), C(0x0c0d10, .95f), 1.2f, C(0x4c5662));
          if (on) ink.shade(x - 6, y - 32, 12, 60, 4, 6, C(0x49cfff, .5f + .2f * sinf(t * 9 + i))), ink.box(x - 3, y - 28, 6, 52, 2, C(0xc8f6ff), C(0x2fa6e8));
        }
      }
      left_ = xr - w * m - 14;
    } else if (arm == AR_SHOTGUN) {  // shells stand in the tube
      const int m = std::min(n, 16);
      const float w = m > 10 ? 12.f : 15.f;
      ink.box(xr - w * m - 8, yb - 54, w * m + 8, 48, 6, C(0x17171b, .85f), C(0x0b0b0d, .85f), 1.4f, C(0x4a4a52));
      for (int i = 0; i < m; i++) {
        const float x = xr - 4 - w * (m - i - .5f), y = yb - 12 + (i == have - 1 ? kick : 0);
        if (i < have) {
          Ink::Turn r(ink, x, y, -PI / 2);
          round(AR_SHOTGUN, x, y, 37, w - 2.4f);
        } else
          ink.box(x - 2, yb - 13, 4, 2, 1, C(0x4a4a52));
      }
      left_ = xr - w * m - 20;
    } else {  // a magazine with its side cut open: rounds on a spring
      const int nc = n > 46 ? 3 : n > 18 ? 2 : 1, rowsN = (n + nc - 1) / nc;
      const float ph = std::min(nc == 1 ? 10.5f : 8.f, 124.f / rowsN), l = nc == 1 ? 33.f : 25.f, w = nc * (l + 2) + 10, h = rowsN * ph + 15, x = xr - w - 5 + in * 70, y = yb - h - 2,
                  drop = held.reloadT >= 0 ? 46 * sinf(PI * sat(loadA)) : 0;
      Ink::Dim dm(ink, held.reloadT >= 0 ? .75f : 1.f);
      Ink::Turn r(ink, x + w * .5f, y + h, -.055f + drop * .003f);
      const float oy = drop;
      ink.shade(x - 2, y + oy + 2, w + 4, h + 4, 4, 8, C(0, .5f));
      ink.box(x, y + oy, w, h, 3, C(0x2c2e34, .96f), C(0x131417, .96f), 1.6f, few && fmodf(t, .5f) < .25f ? C(RED) : C(0x6a6f7a));
      ink.box(x - 3, y + oy + h - 5, w + 6, 8, 2, C(0x4b4f58), C(0x23252a));
      const int full = (have + nc - 1) / nc;
      const float sy = y + oy + 5 + full * ph + rise * ph, sb = y + oy + h - 7;
      if (sb - sy > 5) {  // follower and spring
        ink.box(x + 5, sy, w - 10, 3, 1, C(0x9aa0ab));
        const int z = 5;
        for (int i = 0; i < z; i++) {
          const float a = sy + 3 + (sb - sy - 3) * i / z, b = sy + 3 + (sb - sy - 3) * (i + 1) / z;
          ink.line({i & 1 ? x + w - 9 : x + 9, a}, {i & 1 ? x + 9 : x + w - 9, b}, 1.3f, C(0x7d838f, .8f));
        }
      }
      for (int i = 0; i < have; i++) {
        const int c = i % nc, q = i / nc;
        const float yy = y + oy + 5 + (q + .5f) * ph + rise * ph * .6f + (c & 1 ? ph * .0f : 0);
        round(arm, x + 5 + c * (l + 2), yy, l, ph * .84f, 1);
      }
      left_ = x - 12;
      for (auto &s : spent)
        if (s.t < .8f && s.arm == arm) {
          const float sx = x + w * .5f - s.vx * s.t, yy = y + s.vy * s.t + 520 * s.t * s.t;
          Ink::Turn e(ink, sx, yy, s.w * s.t);
          ink.box(sx - 9, yy - 3.4f, 18, 6.8f, 1, C(0xecc263, sat((.8f - s.t) * 4)), C(0x99691d, sat((.8f - s.t) * 4)));
        }
    }
    if (arm != AR_SAW && arm != AR_BAT && n > 0) {
      const std::string a = fmt("%d", arm == AR_RPG ? have + spare : have), b = arm == AR_RPG ? have ? "LOADED" : "LOAD IT" : fmt("%d", spare);
      const float z = 54 * (1 + .12f * sat(1 - fireT * 10));
      if (spare >= 900)  // for ever
        for (int i = 0; i < 4; i++) ink.ring(left_ - 16 + (i & 1 ? 5.4f : -5.4f), yb - 16, 5.4f, i < 2 ? 6.4f : 2.8f, C(i < 2 ? Ink::NIGHT : 0xd8d3c4));
      else {
        const bool none = spare <= 0 && !(arm == AR_RPG && have);
        if (arm != AR_RPG) ink.icon(arm == AR_RAIL ? IC_BOLT : IC_JOB, left_ - 7, yb - 16, 13, C(none ? RED : 0xb9b6ad), ol(1.6f));
        ink.text(arm == AR_RPG ? FN_BODY : FN_STEN, arm == AR_RPG ? 16 : 22, left_ - (arm == AR_RPG ? 0 : 18), yb - 16, C(none ? RED : 0xd8d3c4), b, 1, ol(2.4f, Ink::NIGHT, 1));
      }
      ink.text(FN_STEN, z, left_, yb - 52, C(a == "0" || (few && fmodf(t, .5f) < .25f) ? RED : WHITE), a, 1, ol(3.2f, Ink::NIGHT, 2));
    }
    // the belt: one line for each tool
    static const int IC[AR_N] = {IC_BAT, IC_PISTOL, IC_SMG, IC_SHOTGUN, IC_SAW, IC_RPG, IC_BOLT};
    const float cw = 46, w = cw * AR_N + 12, x = xr - w, y = ink.H - 28 - 36;
    enamel(x, y, w, 38);
    for (int i = 0; i < AR_N; i++) {
      const float cx = x + 6 + cw * (i + .5f), cy = y + 22;
      const bool has = gunsHas(i), now = i == arm;
      if (now) ink.box(cx - cw * .5f + 1, y + 9, cw - 2, 27, 3, C(lineCol(i)));
      ink.icon(IC[i], cx + 6, cy + 1, has ? 21 : 17, C(has ? now && lineCol(i) == 0xfccc0a ? 0x111111 : 0xffffff : 0x4a4a50));
      ink.text(FN_BODY, 13, cx - 15, cy, C(has ? now && lineCol(i) == 0xfccc0a ? 0x111111 : 0xffffff : 0x4a4a50, now ? 1 : .8f), keyOf(i), 0);
      if (has && !now) ink.box(cx - 20, y + 32, 10, 2.4f, 1, C(lineCol(i)));
    }
    if (armT < 2.4f) {
      const float a = sat(armT * 8) * sat((2.4f - armT) * 2);
      std::string s = gunName(arm);
      ink.text(FN_BODY, 24, xr - 2, yb - 156 + 10 * (1 - sat(armT * 8)), C(WHITE, a), up(s), 1, ol(2.6f, Ink::NIGHT, 1));
    }
  }
  static std::string keyOf(int a) { return fmt("%d", a + 1); }

  // ---- along the top ----
  void station() {
    const float x = 28, y = 24;
    const std::string s = stationName(run.station);
    const float z = 29, w = std::max(228.f, ink.width(FN_BODY, z, s) + 74), a = 1;
    enamel(x, y, w, 50, a);
    bullet(x + w - 26, y + 29, 16.5f, fmt("%d", std::max(1, run.wave)), lineCol(run.wave - 1));
    ink.text(FN_BODY, z, x + 14, y + 29, C(WHITE), s);
    const int n = run.total > 0 ? run.left : hordeAlive();
    if (run.phase == FIGHT || run.phase == READY) {
      const std::string q = run.phase == READY ? "They are coming down the stairs" : n < 1 ? "Nobody left standing" : n == 1 ? "1 rider left" : fmt("%d riders left", n);
      const float qw = ink.width(FN_BODY, 17, q) + 44;
      ink.shade(x, y + 54, qw, 27, 4, 7, C(0, .4f));
      ink.box(x, y + 53, qw, 26, 3, C(n && n <= 3 ? 0x8c1a12 : 0x0c6b45));
      ink.icon(IC_SKULL, x + 17, y + 66, 17, C(0xffffff));
      ink.text(FN_BODY, 17, x + 32, y + 66.5f, C(0xffffff), q);
      // one head for each of them, so that the crowd can be read without reading
      for (int i = 0; i < std::min(n, 24); i++) ink.disc(x + 5 + (i % 12) * 9.5f, y + 90 + (i / 12) * 9.5f, 3.2f, C(n <= 3 ? RED : 0xe9e4d4, .95f), 1, C(0x1a1a1e));
    }
  }
  void service() {
    static const int IC[AR_N] = {IC_BAT, IC_PISTOL, IC_SMG, IC_SHOTGUN, IC_SAW, IC_RPG, IC_BOLT};
    float y = 142;
    Ink::Dim d(ink, 1 - hang());  // a sign may be as wide as this
    for (auto &l : log_) {
      if (l.t > 4.5f) continue;
      const float a = sat(l.t * 9) * sat((4.5f - l.t) * 1.6f), x = 30 - 24 * (1 - sat(l.t * 9));
      const std::string n = (l.n > 1 ? fmt("%d x ", l.n) : "") + who(l.kind).a, how = std::string(" ") + wentBy(l.arm, l.kind + l.n) + (l.head ? ", by the head" : "");
      ink.icon(l.arm < 0 ? IC_SKULL : IC[clampi(l.arm, 0, AR_N - 1)], x + 8, y, 17, C(l.head ? GOLD : 0xffffff, a), ol(2));
      const float w = ink.text(FN_BODY, 16, x + 24, y, C(WHITE, a), n, -1, ol(2));
      ink.text(FN_BODY, 16, x + 24 + w, y, C(l.head ? GOLD : 0xc9c5b8, a), how, -1, ol(2));
      y += 21;
    }
  }
  void behind() {  // cold breath: whoever is close and out of the picture
    for (auto &z : zed) {
      if (!z.on || z.dead) continue;
      const vec3 d = flat(z.p - me.p);
      const float L = len(d), g = wrapPi(atan2f(d.z, d.x) - me.yaw);
      if (L > 5.5f || fabsf(g) < me.fov * .5f * ink.W / ink.H * .8f || fabsf(z.p.y - me.p.y) > 1.6f) continue;
      const float q = sat((5.5f - L) / 3.5f), r = 212, a = -PI / 2 + g;
      const vec2 n{cosf(a), sinf(a)}, o{ink.W * .5f, ink.H * .5f}, s{-n.y, n.x};
      for (int i = -1; i < 2; i++) {  // three claw marks
        const vec2 c = o + n * (r - 5.f * abs(i)) + s * (13.f * i);
        ink.poly({c + n * 22.f, c + s * 3.4f, c - n * 16.f, c - s * 3.4f}, C(0xb0120a, q * .9f));
      }
    }
  }
  void meter() {  // his pay, on the meter of a cab that never made it out of the garage
    const float w = 216, h = 58, x = ink.W - 28 - w, y = 24, hot = sat(1 - payT * 1.6f);
    ink.shade(x - 2, y + 2, w + 4, h + 4, 7, 8, C(0, .5f));
    ink.box(x, y, w, h, 7, C(0x3a3a40), C(0x1a1a1d), 1.4f, C(0x6b6b74));
    ink.box(x + 7, y + 7, w - 14, h - 24, 3, C(0x140705));
    const std::string s = commas((long long)(pay + .5)) + (pay < 1e6 ? ".00" : "");  // nobody who has millions counts cents
    ink.shade(x + 14, y + 12, w - 28, 24, 6, 10, C(LED, .12f + .22f * hot));
    ink.text(FN_TAPE, 27, x + 15, y + 24.5f, C(LED), "$");
    ink.text(FN_TAPE, 27, x + w - 15, y + 24.5f, C(LED, .10f), "88888.88", 1);
    ink.text(FN_TAPE, 27, x + w - 15, y + 24.5f, C(hot > .3f ? 0xffd9a0 : LED), s, 1);
    ink.text(FN_BODY, 11.5f, x + 10, y + h - 9, C(0xb9b6ad), "THIS SHIFT");
    const bool jump = billT < .5f;
    if (run.bill > 0) ink.text(FN_BODY, 11.5f, x + w - 10, y + h - 9, C(jump ? 0xffffff : 0xffb46a), "DAMAGE " + usd(run.bill), 1);
    if (billT < 2.2f && billRun >= 40) {  // a score, not a loss: what he pays of it stands on the sign after the wave
      const float a = sat((2.2f - billT) * 2) * (1 - toastA), z = 21 * (1 + .25f * sat(1 - billT * 7));
      const float q = ink.text(FN_STEN, z, x + w - 2, y + h + 17, C(0xffb46a, a), usd(billRun), 1, ol(2.4f, Ink::NIGHT, 1));
      ink.text(FN_MARK, 14, x + w - 10 - q, y + h + 18, C(0xffffff, a), billRun < 400 ? "WEAR AND TEAR" : billRun < 1500 ? "REMODELING" : billRun < 5000 ? "GUT RENOVATION" : "HISTORIC LOSS", 1, ol(2.6f));
    }
  }
  void streak() {
    const bool on = combo >= 2;
    const float e = sat(1 - comboEnd * 2.2f);
    if (!on && e <= 0 && multiShow > 1.6f) return;
    const float X = ink.W - 40, Y = ink.H * .345f, band = multiShow < 1.6f && multi >= 3 ? sat(multiShow * 14) * sat((1.6f - multiShow) * 3) : 0;
    float foot = Y + 10;
    if (on) {
      const float pop = expf(-comboT * 7), big = std::min(1.f, combo / 30.f), z = 44 + 26 * big, sh = (1.6f + 6 * big) * (pop + .25f * big);
      const float ox = sh * sinf(t * 71), oy = sh * cosf(t * 57);
      Ink::Turn r(ink, X, Y, -.055f + .05f * pop * sinf(t * 44), 1 + .38f * pop);
      const unsigned c = combo >= 42 ? ACID : combo >= 19 ? 0xff5a1c : combo >= 8 ? 0xffa51e : 0xffd23e;
      if (big > .2f) ink.spray(X - 60, Y, 84 + 60 * big, C(combo >= 42 ? 0x7a1fbf : RED, .5f * big + .25f * pop), .35f);
      Fx f = ol(4, Ink::NIGHT, 4);
      f.slant = .16f;
      const std::string n = fmt("%d", combo);
      ink.text(FN_STEN, z, X + ox, Y + oy, C(c), n, 1, f);
      ink.text(FN_MARK, 20, X - ink.width(FN_STEN, z, n) - 6 + ox, Y + z * .16f + oy, C(0xffffff), "x", 1, ol(3));
      const char *name = comboName(combo);
      foot = Y + z * .52f + 22;
      Ink::Dim d(ink, 1 - band);
      ink.text(FN_MARK, 18 + 6 * big, X, Y + z * .52f + 14, C(0xffffff), name, 1, ol(3.4f, Ink::NIGHT, 2));
      const float bw = 100 + 40 * big, by = Y + z * .52f + 31;
      ink.box(X - bw, by, bw, 6, 3, C(Ink::NIGHT, .8f));
      ink.box(X - bw * comboLeft + 1, by + 1, std::max(0.f, bw * comboLeft - 2), 4, 2, C(comboLeft < .3f && fmodf(t, .2f) < .1f ? 0xffffff : c));
    } else if (e > 0)
      ink.text(FN_MARK, 24, X, Y + 20 * (1 - e), C(0xb9b6ad, e), "TRANSFER EXPIRED", 1, ol(3));
    if (band > 0) {  // several at once: well to the right of the sights
      const float a = band, pop = expf(-multiShow * 8), y = foot, most = ink.W * .29f;
      const std::string s = multiName(multi), num_ = fmt("%d", multi);
      float z = std::min(23.f + multi * .6f, 30.f);
      z *= std::min(1.f, most / (ink.width(FN_MARK, z, s) + ink.width(FN_STEN, z, num_) + 14));
      const float w = ink.width(FN_MARK, z, s), nw = ink.width(FN_STEN, z, num_) + 14;
      Ink::Turn r(ink, X, y, -.045f, 1 + .15f * pop);
      ink.brush(X - w - nw - 26, y - z * .74f, w + nw + 44, z * 1.48f, C(RED, .92f * a), .58f, .99f * smooth(0, .12f, multiShow));
      ink.text(FN_MARK, z, X - 4, y, C(0xffffff, a), s, 1, ol(2.4f, Ink::NIGHT, 2));
      ink.text(FN_STEN, z, X - 4 - w - 10, y, C(GOLD, a), num_, 1, ol(2.4f, Ink::NIGHT, 1));
    }
  }
  void boss() {
    const Zed *b = nullptr;
    for (auto &z : zed)
      if (z.on && !z.dead && z.kind == Z_BOSS) b = &z;
    if (!b) return;
    const float w = std::min(560.f, ink.W - 540), x = (ink.W - w) * .5f, y = 24, f = sat(b->hp / std::max(1.f, b->maxHp));
    topBar = true;
    bossA = bossA > f ? std::max(f, bossA - .006f) : f;
    enamel(x, y, w, 62);
    ink.disc(x + 32, y + 34, 20, C(RED));
    ink.icon(IC_SKULL, x + 32, y + 34, 25, C(0xffffff));
    ink.text(FN_BODY, 25, x + 64, y + 24, C(WHITE), "The Conductor");
    static const char *S[] = {"Tickets, please", "He has seen your ticket", "End of the line"};
    ink.text(FN_BODY, 14, x + w - 14, y + 25, C(0xb9b6ad), S[clampi(b->stage, 0, 2)], 1);
    // his health as the line he runs on: every stop he loses goes dark
    const float lx = x + 72, lw = w - 96, ly = y + 47;
    ink.box(lx, ly - 4, lw, 8, 4, C(0x3a3a40));
    ink.box(lx, ly - 4, lw * bossA, 8, 4, C(0xffffff));
    ink.box(lx, ly - 4, lw * f, 8, 4, C(RED));
    for (int i = 0; i <= 9; i++) {
      const bool on = i <= f * 9 + .001f, big = i % 3 == 0;
      ink.disc(lx + lw * i / 9.f, ly, big ? 7.f : 4.6f, C(on ? WHITE : 0x56565e), 2, C(0x0a0a0c));
    }
  }
  float bossA = 1, slow = 0;
  bool topBar = false;  // something long hangs at the top of the glass
  void line() {  // the strip map over the doors
    const int n = stationCount();
    if (n < 1) return;
    const float w = std::min(760.f, ink.W - 520), x = (ink.W - w) * .5f, y = 24, a = sat(run.t * 2);
    Ink::Dim d(ink, a);
    enamel(x, y, w, 78);
    const std::string s = stationName(rideFrom + 1);
    ink.text(FN_BODY, 14, x + 16, y + 21, C(0xb9b6ad), "NEXT STOP");
    ink.text(FN_BODY, 25, x + 88, y + 21.5f, C(WHITE), s);
    bullet(x + w - 27, y + 24, 12.5f, fmt("%d", run.wave + 1), lineCol(run.wave));
    const int show = clampi(n, 2, 7);
    const float lx = x + 44, lw = w - 88, ly = y + 48;
    ink.box(lx, ly - 3, lw, 6, 3, C(lineCol(run.wave)));
    for (int i = 0; i < show; i++) {
      const float cx = lx + lw * i / (show - 1.f);
      const int q = rideFrom + i;
      const bool next = i == 1, past = i == 0;
      ink.disc(cx, ly, next ? 8.f : 6.f, C(past ? 0x56565e : next && fmodf(t, .8f) < .4f ? 0xffd23e : WHITE), 2.4f, C(0x0a0a0c));
      ink.fit(FN_BODY, 12.5f, cx, y + 66, C(next ? 0xffd23e : 0xd8d3c4, past ? .5f : 1), stationName(q), lw / show * 1.1f, 0);
    }
    const float u = run.phase == RIDE ? sat((run.t + 3) / 20) : 0;
    ink.disc(lx + lw * (.96f * u) / (show - 1.f), ly, 4, C(RED));
  }

  // ---- cards and lines ----
  void sign() {
    if (cardT > cardD || (cardA.empty() && cardB.empty())) return;
    const float in = sat(cardT * 2.6f), out = sat((cardD - cardT) * 3), e = 1 - (1 - in) * (1 - in) * (1 - in), sw = sinf(cardT * 13) * expf(-cardT * 3.4f) * .05f;
    const bool big = cardWave > 0;
    const unsigned col = cardDone ? 0x00933c : lineCol(cardWave - 1);
    const float z = big ? 46.f : 38.f, tw = std::max(ink.width(FN_BODY, z, cardA), ink.width(FN_BODY, 20, cardB)), h = sumN ? 142.f : big ? 112.f : 92.f;
    float sw_[4] = {}, sumW = 0;
    for (int i = 0; i < sumN; i++) sumW += sw_[i] = std::max(ink.width(FN_STEN, 34, sums[i].much), ink.width(FN_BODY, 16, sums[i].what)) + 30;
    const float w = std::min(ink.W - 120, (sumN ? std::max(sumW, ink.width(FN_BODY, z, cardA)) : tw) + (big ? 168 : 70));
    // to the left of Marcy if she is still speaking
    const float X = lerpM(ink.W * .5f, std::min(ink.W * .5f, ink.W - 28 - 318 - 34 - w * .5f), toastA), y = 122 - 190 * (1 - e) - 190 * (1 - out) * (1 - out);
    Ink::Turn r(ink, X, y - 90, sw);
    // it hangs from the ceiling
    const float roof = topBar ? 84.f : -40.f;
    if (y > roof)
      for (float q : {-.36f, .36f}) ink.box(X + w * q - 2, roof, 4, y - roof + 2, 0, C(0x8a8f98), C(0x4c5058));
    if (big) {
      ink.shade(X - w * .5f - 14, y - 12, w + 28, h + 32, 4, 14, C(0, .55f));
      mosaic(X - w * .5f - 13, y - 13, w + 26, h + 26, 8.66f, col, 0xe8e2cf, 2);
    }
    if (cardTile) {  // the name as it stands on the wall
      const float tz = 62, nw = ink.width(FN_CAPS, tz, cardA), bw = std::max(nw + 90, ink.width(FN_BODY, 20, cardB) + 60), bh = 104, bx = X - bw * .5f;
      const unsigned c0 = lineCol(run.station + 3);
      ink.shade(bx - 16, y - 14, bw + 32, bh + 36, 4, 16, C(0, .6f));
      mosaic(bx - 15, y - 14, bw + 30, bh + 28, 7.5f, 0x1b2430, c0, 2);
      mosaic(bx, y, bw, bh, 7.5f, 0x22407c, 0x2c56a4, 0);
      ink.fit(FN_CAPS, tz, X, y + (cardB.empty() ? bh * .5f : bh * .40f), C(0xf4efdf), up(cardA), bw - 40, 0, ol(3, 0x101a30));
      if (!cardB.empty()) {
        const float qw = ink.width(FN_BODY, 20, cardB);
        ink.box(X - qw * .5f - 14, y + bh * .70f, qw + 28, 25, 2, C(0x0c0d10, .9f));
        ink.text(FN_BODY, 20, X, y + bh * .70f + 13, C(WHITE), cardB, 0);
      }
      return;
    }
    enamel(X - w * .5f, y, w, h);
    float tx = X - w * .5f + (big ? 122 : 35);
    if (big) {
      const float br = 37 * (1 + .5f * expf(-cardT * 6));
      bullet(X - w * .5f + 63, y + h * .53f, br, fmt("%d", cardWave), col);
    } else if (cardB.empty())
      tx = X - ink.width(FN_BODY, z, cardA) * .5f;
    if (sumN) {  // the money comes in one sum at a time
      ink.fit(FN_BODY, z, tx, y + 42, C(WHITE), cardA, w - 150);
      for (int i = 0; i < sumN; i++) {
        const float q = cardT - sumAt(i), a = sat(q * 9), k = 1 + .35f * expf(-std::max(0.f, q) * 11);
        if (a > 0) {
          const unsigned c = sums[i].loss ? 0xff7a66 : i ? GOLD : 0x7fe08a;
          ink.text(FN_STEN, 34 * k, tx, y + 87, C(c, a), sums[i].much, -1, ol(2.4f));
          ink.text(FN_BODY, 16, tx, y + 117, C(0xd8d3c4, a), sums[i].what);
        }
        tx += sw_[i];
      }
      return;
    }
    ink.fit(FN_BODY, z, tx, y + (cardB.empty() ? h * .54f : h * .41f), C(WHITE), cardA, w - (big ? 150 : 50));
    if (!cardB.empty()) ink.fit(FN_BODY, 20, tx, y + h * .75f, C(0xc9c5b8, sat(cardT * 3 - .8f)), cardB, w - (big ? 150 : 50));
  }
  void quotes_() {
    if (quotes && quoteT > 0) {
      const Quote &q = quote[0];
      const float a = sat(quoteT * 6) * sat((q.d - quoteT) * 4), X = ink.W * .5f;
      if (q.who == 1)
        toast("Marcy Klein", "HEADHUNT  now", q.s, quoteT, q.d, IC_PHONE, 0x3a302a);
      else {
        const auto l = ink.even(FN_BODY, 21, q.s, std::min(620.f, ink.W - 560));
        const float lh = 26, h = l.size() * lh + 14, y = ink.H - 78 - h;
        float w = 0;
        for (auto &s : l) w = std::max(w, ink.width(FN_BODY, 21, s));
        Ink::Dim d(ink, a);
        if (q.who == 0) {
          enamel(X - w * .5f - 58, y - 4, w + 78, h + 6);
          ink.icon(IC_HORN, X - w * .5f - 33, y + h * .5f + 1, 25, C(GOLD));
        } else
          ink.shade(X - w * .5f - 14, y + 2, w + 28, h - 4, 8, 16, C(0, .55f));
        for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 21, X, y + 22 + lh * i, C(q.who ? 0xffe9b0 : WHITE), l[i], 0, q.who ? ol(2) : Fx());
      }
    }
    if (metNow >= 0 && metT > 0 && metT < 6.5f && !(quotes && quote[0].who == 1)) toast(who(metNow).a, "NEW ON THE PLATFORM", who(metNow).b, metT, 6.5f, IC_SKULL, 0xb0261a);
  }
  void toast(const char *name, const char *over, const std::string &s, float at, float d, int icon, unsigned col) {  // the app speaks up
    const float w = 318, in = 1 - sat(at * 4.5f), out = sat(1 - (d - at) * 4), x = ink.W - 28 - w + (in * in + out * out) * (w + 60), y = 116;
    const auto l = ink.wrap(FN_BODY, 17, s, w - 78);
    const float h = std::max(72.f, 40 + l.size() * 20.f), bz = at < .5f ? sinf(at * 90) * 3 * (1 - at * 2) : 0;
    ink.shade(x - 2, y + 3, w + 4, h + 4, 12, 10, C(0, .5f));
    ink.box(x + bz, y, w, h, 11, C(0xf4f2ee), C(0xdedad2), 1.4f, C(0xffffff));
    ink.box(x + bz + 11, y + 12, 44, 44, 9, C(col), C(Ink::NIGHT));
    ink.icon(icon, x + bz + 33, y + 34, 29, C(ACID));
    ink.text(FN_CAPS, 16, x + bz + 66, y + 19, C(0x1a1720), name);
    ink.text(FN_BODY, 11, x + bz + w - 12, y + 18, C(0x8a8578), over, 1);
    for (size_t i = 0; i < l.size(); i++) ink.text(FN_BODY, 17, x + bz + 66, y + 40 + 20 * i, C(0x2d2a33), l[i]);
  }
  void hints() {
    const float X = ink.W * .5f;
    if (run.phase == CLEAR || run.phase == BOARD || run.phase == RIDE) {
      const std::string s = run.phase != RIDE ? "[E] Supply" : "[E] Supply. Doors open when you are ready to regret it";
      if (tip < 0 && !quotes) {
        const auto l = Hud::set(19, s, 900);
        const float w = Hud::lineW(l[0], 19), y = ink.H - 60;
        ink.plate(X - w * .5f - 16, y - 18, w + 32, 36, .8f, 6);
        Hud::lay(l[0], X - w * .5f, y, 19, C(WHITE));
      }
    }
    if (tip < 0) return;
    const float a = sat(tipT * 5) * (1 - sat(tipOut));
    std::string s = tipText(tip);
    if(Gamepad::connected){
      if(s.find("[W] [A]")==0)s="[@LS] Move    [@LS] Click to run    [@A] Jump";
      if(s.find("[1] to")==0)s="[@LB] [@RB] Change tools. Bats never run dry";
    }
    // keycaps want one word
    std::vector<std::pair<std::string, bool>> part;
    std::string w_;
    for (char c : s + " ") {
      if (c == '[') {
        if (!w_.empty()) part.push_back({w_, false}), w_.clear();
      } else if (c == ']')
        part.push_back({w_, true}), w_.clear();
      else
        w_ += c;
    }
    if (!w_.empty()) part.push_back({w_, false});
    float w = 0;
    for (auto &p : part) w += p.second ? ink.keyW(p.first, 13) + 3 : ink.width(FN_BODY, 18, p.first);
    const float xr = ink.W - 28 - 334 - 16, y = ink.H - 47, k = std::min(1.f, (xr - 300) / (w + 58));  // beside the belt, out of the way of the sights
    Ink::Dim d(ink, a);
    Ink::Turn small(ink, xr, y, 0, k * (1 + .04f * sat(1 - tipT * 5)));
    const float x0 = xr - w - 58;
    ink.shade(x0, y - 17, w + 58, 38, 7, 8, C(0, .45f));
    ink.box(x0, y - 18, w + 58, 36, 5, C(GOLD), C(0xe39a10));
    ink.stripes(x0, y - 18, 30, 36, 5, 13, C(Ink::NIGHT), C(GOLD));
    float x = x0 + 42;
    for (auto &p : part)
      if (p.second)
        x += ink.key(x, y, p.first, 13) + 3;
      else
        x += ink.text(FN_BODY, 18, x, y, C(0x17130a), p.first);
  }

  // ---- the supply page: a machine behind scratched glass ----
  static int iconOf(const Upgrade &u) {
    static const int G[AR_N] = {IC_BAT, IC_PISTOL, IC_SMG, IC_SHOTGUN, IC_SAW, IC_RPG, IC_BOLT};
    if (gunOf(u) >= 0) return G[gunOf(u)];
    static const std::pair<const char *, int> K[] = {{"refill", IC_JOB},       {"ammo", IC_JOB},         {"medic", IC_CROSS},        {"damage", IC_FLAME},     {"fire rate", IC_CHEV},
                                                     {"magazine", IC_TAPE},    {"reload", IC_FIST},      {"recoil", IC_WRENCH},      {"max health", IC_HEART}, {"armour", IC_SHIELD},
                                                     {"regen", IC_SUN},        {"move", IC_WALK},        {"saw fuel", IC_FLAME},     {"saw damage", IC_SAW},   {"rocket count", IC_RPG},
                                                     {"rocket radius", IC_DOT}, {"pay", IC_CASH},        {"crit", IC_SKULL},         {"revive", IC_BOLT}};
    for (auto &q : K)
      if (u.key && !strncmp(u.key, q.first, strlen(q.first))) return q.second;
    return IC_STAR;
  }
  static unsigned colOf(const Upgrade &u) {  // guns red, what is used up green, him blue, his tools orange, money purple
    static const char *HIM[] = {"max", "arm", "reg", "mov", "rev"};
    if (gunOf(u) >= 0) return 0xd9281f;
    if (ammo(u) || medic(u)) return 0x00873a;
    if (u.key && !strncmp(u.key, "pay", 3)) return 0x8c2f9e;
    for (auto h : HIM)
      if (u.key && !strncmp(u.key, h, 3)) return 0x2850ad;
    return 0xe0560f;
  }
  static void holes(float x, float y, float r, float gap, int level, int most, unsigned ground, bool next, float t_) {
    for (int i = 0; i < std::min(most, 10); i++) {
      const float cx = x + i * gap;
      if (i < level)
        ink.disc(cx, y, r, C(0x0c0b0e), r * .34f, C(0x5b4a1c)), ink.arc(cx, y, r * .92f, r * .22f, .1f * PI, .9f * PI, C(0xffffff, .5f));
      else if (i == level && next)
        ink.ring(cx, y, r * .86f, r * .34f, C(fmodf(t_, .7f) < .35f ? 0xffffff : ground));
      else
        ink.ring(cx, y, r * .86f, r * .22f, C(ground, .55f));
    }
  }
  static void padlock(float x, float y, float z, vec4 c) {
    ink.arc(x, y - z * .22f, z * .33f, z * .17f, -PI, 0, c);
    ink.box(x - z * .5f, y - z * .22f, z, z * .72f, z * .12f, c);
  }
  // What a gun does, beside the one he holds: his own is the notch.
  void figures(int g, float x, float y, float w) const {
    auto punch = [](int a) { return a == AR_SAW ? IRON[a].dmg / IRON[a].gap * .5f * st.saw : IRON[a].dmg * IRON[a].shots * st.damage; };
    auto pace = [](int a) { return a == AR_SAW ? 20.f : 1 / IRON[a].gap * st.rate; };
    auto load = [](int a) { return a == AR_BAT ? 0.f : (float)IRON[a].mag; };
    const float v[3] = {punch(g), pace(g), load(g)}, now[3] = {punch(arm), pace(arm), load(arm)}, top[3] = {260 * st.damage, 21 * st.rate, 40};
    const std::string say_[3] = {fmt("%.0f", v[0]), g == AR_SAW ? "nonstop" : v[1] < 3 ? fmt("%.1f a second", v[1]) : fmt("%.0f a second", v[1]), g == AR_SAW ? "one can" : fmt("%.0f", v[2])};
    static const char *const N[3] = {"Damage", "Pace", "Loaded"};
    for (int i = 0; i < 3; i++) {
      const float yy = y + 17 * i, bx = x + 66, bw = w - 66 - 88;
      ink.text(FN_BODY, 15, x, yy, C(BLUE), N[i]);
      ink.box(bx, yy - 4.5f, bw, 9, 3, C(0x7a5208, .45f));
      ink.box(bx, yy - 4.5f, std::max(4.f, bw * sat(sqrtf(v[i] / top[i]))), 9, 3, C(0xd9281f));
      if (arm != g && now[i] > 0) ink.box(bx + bw * sat(sqrtf(now[i] / top[i])) - 1.5f, yy - 7, 3, 14, 1, C(0x17130f));
      ink.text(FN_BODY, 15, x + w, yy, C(BLUE), say_[i], 1);
    }
  }
  void supply() {
    const float W = ink.W, H = ink.H, a = sat(shopA * 2.5f);
    if (a < .01f) return;
    spots.clear();
    ink.box(0, 0, W, H, 0, C(0x08070b, .66f * a));
    const float w = std::min(W - 60, 1190.f), h = 640, x = (W - w) * .5f, y = (H - h) * .5f + (1 - shopA) * 130;
    Ink::Dim dm(ink, a);
    ink.shade(x - 6, y, w + 12, h + 12, 14, 22, C(0, .7f));
    ink.box(x, y, w, h, 14, C(0x54585f), C(0x26282d), 2, C(0x8c929c));
    for (float q : {0.f, 1.f})
      for (float p : {0.f, 1.f}) ink.disc(x + 13 + q * (w - 26), y + 13 + p * (h - 26), 4, C(0x9aa0ab), 1, C(0x33363c));
    // the lit head of the machine
    ink.box(x + 26, y + 14, w - 52, 62, 6, C(0x2b2420), C(0x120e0c), 1.5f, C(0x6f8a1c));
    ink.shade(x + 40, y + 24, 330, 42, 10, 22, C(ACID, .16f + .03f * sinf(t * 47) * sinf(t * 3.1f)));
    ink.icon(IC_SKULL, x + 58, y + 45, 34, C(ACID));
    ink.text(FN_STEN, 35, x + 84, y + 46, C(ACID), "HEADHUNT");
    const float nx = x + 84 + ink.width(FN_STEN, 35, "HEADHUNT") + 14;
    ink.text(FN_BODY, 25, nx, y + 38, C(0xffffff), "Supply");
    ink.text(FN_BODY, 12.5f, nx, y + 58, C(0xb8ad9f), "All sales final. So are most shifts.");
    // the money
    const float mw = 236, mx = x + w - 26 - 12 - mw;
    ink.box(mx, y + 23, mw, 44, 4, C(0x140705), C(0x140705), 1.2f, C(0x5b5b64));
    const float gone = sat(1 - buyT * 1.5f);
    ink.text(FN_TAPE, 30, mx + 12, y + 45.5f, C(LED), "$");
    ink.text(FN_TAPE, 30, mx + mw - 12, y + 45.5f, C(gone > 0 ? 0xffe0b0 : LED), commas((long long)(cashA + .5)), 1);
    ink.text(FN_BODY, 12, mx - 10, y + 45, C(0xb8ad9f), "YOURS", 1);
    // the shelves
    const int n = upgradeCount(), c = cols(), rowsN = std::max(1, (n + c - 1) / c), rec = pickOf(), goal = goalOf();
    const float dw = 356, gx = x + 26, gy = y + 90, gw = w - 52 - dw - 18, gh = h - 90 - 62, cw = gw / c, ch = std::min(gh / rowsN, 148.f);
    ink.box(gx - 6, gy - 6, gw + 12, gh + 12, 6, C(0x0c0c0f), C(0x17171b), 2, C(0x3a3d44));
    const long money = bank();
    for (int i = 0; i < n; i++) {
      const Upgrade u = upgradeAt(i);
      const float cx = gx + (i % c) * cw, cy = gy + (i / c) * ch;
      const bool on = i == sel, full = sold(u) || idle(u), lock = locked(u) && !idle(u), poor = (lock || u.price > money) && !full;
      const unsigned col = colOf(u);
      const float drop = bought == i ? sat(1 - buyT * 2.4f) : 0;
      ink.box(cx + 3, cy + 3, cw - 6, ch - 6, 5, C(on ? 0x34343d : 0x1f1f25), C(on ? 0x23232a : 0x131317), on ? 2.6f : 1, on ? C(0xffffff) : C(0x34343c));
      const float ky = cy + 10 + drop * 26, kh = ch - 47, kx = cx + 11, kw = cw - 22;  // the card on its hook
      Ink::Turn tr(ink, cx + cw * .5f, cy + 8, on ? .02f * sinf(t * 4) : 0);
      Ink::Dim fd(ink, 1 - .6f * drop);
      ink.shade(kx, ky + 2, kw, kh, 5, 5, C(0, .6f));  // what he cannot pay yet is duller, but he can read what he is saving for
      ink.box(kx, ky, kw, kh, 6, C(poor ? 0xc9b88c : full ? 0xb7b2a4 : 0xffcf3a), C(poor ? 0xa8976c : full ? 0x99948a : 0xeba11c));
      ink.box(kx, ky, kw, std::min(26.f, kh * .42f), 6, C(col));
      if (poor || full) ink.box(kx, ky, kw, std::min(26.f, kh * .42f), 6, C(0x131317, .38f));
      ink.disc(cx + cw * .5f, ky + 5, 2.6f, C(0x131317));
      ink.icon(iconOf(u), kx + 16, ky + std::min(26.f, kh * .42f) * .5f, 17, C(0xffffff));
      ink.text(FN_BODY, 12, kx + kw - 6, ky + std::min(26.f, kh * .42f) * .5f, C(0xffffff, .9f), fmt("%c%d", 'A' + i / c, i % c + 1), 1);
      const float ty = ky + std::min(26.f, kh * .42f);
      const auto l = ink.wrap(FN_BODY, 14.5f, u.name ? u.name : "", kw - 8);
      const bool tight = kh < 66;
      for (size_t q = 0; q < l.size() && q < (tight ? 1u : 2u); q++) ink.fit(FN_BODY, 14.5f, cx + cw * .5f, ty + (l.size() > 1 && !tight ? 10 : 13) + 14 * q, C(BLUE), tight ? u.name : l[q], kw - 8, 0);
      if (!single(u)) {
        const float hg = std::min(13.f, (kw - 14) / u.most);
        holes(cx + cw * .5f - hg * (std::min(u.most, 10) - 1) * .5f, ky + kh - 9, std::min(4.4f, hg * .42f), hg, u.level, u.most, BLUE, false, t);
      }
      const std::string pr = idle(u) ? "NOT HURT" : full ? (gunOf(u) >= 0 ? "OWNED" : "SOLD OUT") : usd(u.list);
      const float lx = cx + 11, ly = cy + ch - 31, lw = cw - 22;
      ink.box(lx, ly, lw, 21, 3, C(full || lock ? 0x2b2b31 : poor ? 0x35191a : 0xf6f3ea));
      if (poor && !lock) ink.box(lx, ly, std::max(4.f, lw * sat((float)money / std::max(1L, u.price))), 21, 3, C(0x7d5a10));  // so much of it he has
      if (lock) padlock(lx + lw * .5f - ink.width(FN_BODY, 16, pr) * .5f - 9, ly + 11, 9, C(0xd8c48a));
      ink.text(FN_BODY, 16, cx + cw * .5f + (lock ? 6 : 0), ly + 10.5f, C(full ? 0xa9a9b2 : lock ? 0xd8c48a : poor ? 0xfff0d0 : 0x111111), pr, 0);
      spots.push_back({cx, cy, cw, ch, i});
    }
    auto tag = [&](int i, const char *s_, unsigned a_, unsigned b_) {
      const float cx = gx + (i % c) * cw + cw - 38, cy = gy + (i / c) * ch + 9;
      Ink::Turn rr(ink, cx, cy, .10f + .02f * sinf(t * 5));
      const float tw = ink.width(FN_BODY, 14, s_) + 14;
      ink.shade(cx - tw * .5f, cy - 8, tw, 22, 3, 4, C(0, .6f));
      ink.box(cx - tw * .5f, cy - 10, tw, 20, 3, C(a_), C(b_));
      ink.text(FN_BODY, 14, cx, cy, C(0x111111), s_, 0);
    };
    if (rec >= 0) tag(rec, "MARCY'S PICK", ACID, 0x8fd01f);
    if (goal >= 0 && goal != rec && gunOf(upgradeAt(goal)) >= 0) tag(goal, "NEXT GUN", 0xffe07a, GOLD);
    ink.side(gx, gy, gw * .4f, gh, C(0xffffff, .045f), C(0xffffff, 0));
    ink.poly({{gx + gw * .55f, gy}, {gx + gw * .66f, gy}, {gx + gw * .42f, gy + gh}, {gx + gw * .31f, gy + gh}}, C(0xffffff, .035f));
    // the card in his hand
    const float dx = x + w - 26 - dw, dy = gy - 6;
    if (n && sel < n) {
      const Upgrade u = upgradeAt(sel);
      const bool full = sold(u) || idle(u), lock = locked(u) && !idle(u), poor = (lock || u.price > money) && !full;
      const unsigned col = colOf(u);
      const float cy = dy, chh = 214, sh = noT < .35f ? sinf(noT * 70) * 7 * (1 - noT / .35f) : 0, px_ = dx + sh;
      ink.shade(px_, cy + 4, dw, chh, 14, 10, C(0, .6f));
      ink.box(px_, cy, dw, chh, 14, C(0xffd447), C(0xf0a51c));
      ink.box(px_, cy, dw, 58, 14, C(col));
      ink.box(px_, cy + 40, dw, 18, 0, C(col));
      ink.icon(iconOf(u), px_ + 36, cy + 29, 38, C(0xffffff));
      ink.fit(FN_BODY, 29, px_ + 66, cy + 30, C(0xffffff), u.name ? u.name : "", dw - 84);
      const int g = gunOf(u);
      const auto l = ink.wrap(FN_BODY, 18, u.blurb ? u.blurb : "", dw - 40);
      for (size_t q = 0; q < l.size() && q < 3; q++) ink.text(FN_BODY, 18, px_ + 20, cy + (g >= 0 ? 76 : 82) + (g >= 0 ? 20 : 22) * q, C(BLUE), l[q]);
      if (g >= 0) figures(g, px_ + 20, cy + 124, dw - 40);
      if (!single(u)) {
        const float hg = std::min(34.f, (dw - 48) / u.most);
        const float pop = bought == sel ? sat(1 - buyT * 3) : 0;
        holes(px_ + 32, cy + 137, std::min(9.5f, hg * .4f) * (1 + .25f * pop), std::min(hg, 27.f), u.level, u.most, BLUE, !full, t);
      }
      if (!gain.empty()) {
        float ax = px_ + 20 + ink.text(FN_BODY, 18, px_ + 20, cy + 159, C(0x5a3a05), gain);
        ink.icon(IC_ARROW, ax + 15, cy + 159, 11, C(0x5a3a05), Fx(), PI / 2);
        ink.text(FN_BODY, 21, ax + 29, cy + 158.5f, C(0x0b6b2f), gainB);
      } else if (single(u) && g < 0)
        ink.text(FN_BODY, 16, px_ + 20, cy + 152, C(BLUE), ammo(u) ? "Every tool you own, topped up" : medic(u) ? "Back on your feet before the next bell" : full ? "Already in your pouch" : "Yours for good, or for as long as you last");
      ink.box(px_, cy + chh - 40, dw, 22, 0, C(0x17130f));
      // the button
      const float by = cy + chh + 16, bh = 74, press = buyT < .14f ? 3.f : 0.f;
      const std::string say_ = full ? (idle(u) ? "YOU ARE FINE" : g >= 0 ? "YOU HAVE IT" : "ALL PUNCHED OUT") : lock ? usd(u.list) : poor ? "SHORT " + usd(u.price - money) : "BUY  " + usd(u.price);
      const Upgrade first = upgradeAt(std::max(0, goal));  // what has to come before a gun that is locked
      const unsigned b0 = full ? 0x3a3a42 : poor ? 0x7c1a12 : 0x19b35a, b1 = full ? 0x26262c : poor ? 0x4d0d08 : 0x0b7a39;
      ink.box(px_, by + 6, dw, bh, 9, C(0x0a0a0c));
      ink.box(px_, by + press, dw, bh, 9, C(b0), C(b1), 1.6f, C(0xffffff, .35f));
      ink.text(FN_CAPS, 32, px_ + dw * .5f + (full || poor ? 0 : 34), by + bh * (poor ? .38f : .5f) + press, C(0xffffff, full ? .7f : 1), say_, 0);
      if (lock)
        ink.fit(FN_BODY, 18, px_ + dw * .5f, by + bh * .76f, C(0xffd9a0), fmt("after the %s", g >= 0 ? upgradeAt(sel - 1).name : upgradeAt(AR_RAIL - AR_SMG).name), dw - 40, 0);
      else if (poor) {  // saved so far
        ink.box(px_ + 20, by + bh - 24, dw - 40, 12, 4, C(0x1c0605), C(0x1c0605), 1, C(0xffffff, .3f));
        ink.box(px_ + 21, by + bh - 23, std::max(6.f, (dw - 42) * sat((float)money / std::max(1L, u.price))), 10, 4, C(0xffd447), C(GOLD));
      }
      if (!full && !poor) ink.key(px_ + 20, by + bh * .5f + press, "SPACE", 15);
      spots.push_back({px_, by, dw, bh, 1000});
      const float ny = by + bh + 24;
      const float nh = y + h - 62 - ny;
      ink.box(dx, ny, dw, nh, 4, C(0xf7f0b8), C(0xe9dd94));  // a note taped to the machine
      ink.box(dx + dw * .5f - 34, ny - 8, 68, 17, 1, C(0xffffff, .35f));
      ink.text(FN_MARK, 20, dx + 18, ny + 24, C(0x2a2320), "Marcy says:");
      const int more = std::max(1, (int)ceilf((u.price - money) / (17.f * (1 + .10f * (run.wave - 1)) * st.pay)));
      const std::string m = idle(u)                               ? "You are fine. Walk it off."
                            : g >= 0 && full                        ? "That one is yours. It does not love you back."
                            : lock && g < 0                         ? "Buy every tool first. Then we talk overtime."
                            : lock                                    ? fmt("Walk before you run. The %s first, that one is %s.", first.name, usd(first.list).c_str())
                            : poor                                    ? more > 400 ? "Kill more. Bring a lunch." : fmt("Kill more. Come back. I make it %d head%s.", more, more == 1 ? "" : "s")
                            : full                                  ? "You bought them all. I am moved."
                            : forGun(u) >= 0                        ? fmt("That goes on the %s, which you do not have. I admire the optimism.", upgradeAt(forGun(u) - AR_SMG).name)
                            : ammo(u)                               ? "Shells are not a personality, but buy some."
                            : sel == rec                            ? "This one. You have two seconds, I have a phone ringing."
                            : gunOf(u) >= 0                         ? "Aim it at the riders, not the mosaics."
                                                                    : "Fine. It is your funeral, and I mean that administratively.";
      const auto ml = ink.wrap(FN_BODY, 18, m, dw - 36);
      for (size_t q = 0; q < ml.size() && q < 4; q++) ink.text(FN_BODY, 18, dx + 18, ny + 52 + 22 * q, C(0x2a2320), ml[q]);
    } else
      ink.text(FN_BODY, 20, dx, dy + 30, C(0xffffff), "Sold out. Try the street.");
    // the foot
    float fx_ = x + 34;
    const float fy = y + h - 28;
    static const KeyRow F[] = {{"W A S D", "Choose"}, {"SPACE", "Buy"}, {"R", "Refill"}, {"E", ""}, {"ESC", "Close"}};
    for (auto &e : F) {
      fx_ += ink.keys(fx_, fy, e.k, 13) + 7;
      if (*e.d) fx_ += ink.text(FN_BODY, 17, fx_, fy, C(WHITE), e.d) + 22;
    }
    const float ex = x + w - 26 - 92;
    ink.box(ex, fy - 15, 92, 30, 5, C(0x3a3d44), C(0x26282d), 1, C(0x8c929c));
    ink.text(FN_BODY, 16, ex + 46, fy, C(WHITE), "CLOSE", 0);
    spots.push_back({ex, fy - 17, 92, 34, 999});
    if (curT < 3) {  // the pointer
      Ink::Turn r(ink, curX, curY, -.35f);
      const float cx = curX, cy = curY;
      ink.poly({{cx, cy}, {cx + 12, cy + 24}, {cx, cy + 18}}, C(0x111111));
      ink.poly({{cx, cy}, {cx, cy + 18}, {cx - 12, cy + 24}}, C(0x111111));
      ink.poly({{cx, cy + 4}, {cx + 8.4f, cy + 20}, {cx, cy + 15.6f}}, C(0xffffff));
      ink.poly({{cx, cy + 4}, {cx, cy + 15.6f}, {cx - 8.4f, cy + 20}}, C(0xffffff));
    }
  }

  // ---- the slip ----
  void slip_() {
    const float W = ink.W, H = ink.H, a = sat(slipT * 2.2f);
    const bool dead = run.phase == DEAD;
    ink.box(0, 0, W, H, 0, C(dead ? 0x0c0203 : 0x05070c, .80f * a));
    if (dead) ink.local(8, W * .5f, H * .5f, W * .5f, H * .5f, 0, W * .5f, H * .5f, .5f, 0, .37f, C(0x5a0403, .8f * a), C(0x5a0403, .8f * a), C(0x1c0101));
    const float pw = 372, rh = 20.5f, cx = W * .5f + std::min(300.f, W * .22f), px_ = cx - pw * .5f;
    float full = 0;
    auto high = [&](const Row &r) { return r.style == 1 ? 40.f : r.style == 3 ? 13.f : r.style == 4 ? 36.f : rh; };
    int i = 0;
    for (auto &r : rows)
      if (i++ < slipShown) full += high(r);
    const bool fin = slipShown >= (int)rows.size();
    full += 30 + (fin ? 46 : 0);
    // it comes out of a slot at the top and hangs there
    const float slot = 34, foot = std::min(H - 30, slot + full), top = foot - full;
    ink.y0 = slot;
    ink.shade(px_ + 4, slot, pw, foot - slot + 4, 2, 16, C(0, .7f * a));
    if (slipShown) paper(px_, std::max(slot, top), pw, foot - std::max(slot, top), C(0xf5f1e6, a), false);
    float y = top + 14;
    i = 0;
    const vec4 inkc = C(0x24202c, .92f);
    for (auto &r : rows) {
      if (i++ >= slipShown) break;
      const float h = high(r), m = y + h * .5f;
      y += h;
      if (m < slot + 4) continue;
      const float x0 = px_ + 22, x1 = px_ + pw - 22, z = 16.5f;
      if (r.style == 1)
        ink.text(FN_STEN, 37, cx, m, inkc, r.l, 0);
      else if (r.style == 2)
        ink.fit(FN_TAPE, 13, cx, m, inkc, r.l, pw - 40, 0);
      else if (r.style == 3)
        for (float q = x0; q < x1 - 4; q += 9) ink.box(q, m - .7f, 5, 1.4f, 0, inkc);
      else if (r.style == 4)
        ink.text(FN_CAPS, 26, x0, m, inkc, r.l), ink.text(FN_CAPS, 28, x1, m, inkc, r.r, 1);
      else {
        const vec4 c = r.style == 5 ? C(0xb0261a) : inkc;
        const float rw = ink.width(FN_TAPE, z, r.r);
        ink.fit(FN_TAPE, z, x0, m, c, r.l, x1 - x0 - rw - 12);
        ink.text(FN_TAPE, z, x1, m, c, r.r, 1);
      }
    }
    if (fin) {
      Rng b(seed + 5);
      for (float q = px_ + 60; q < px_ + pw - 62;) {
        const float bw = b.r(1.2f, 4.6f);
        ink.box(q, y + 5, bw, 30, 0, inkc);
        q += bw + b.r(1.4f, 3.8f);
      }
    }
    ink.y0 = -1e9f;
    ink.box(px_ - 22, slot - 16, pw + 44, 18, 5, C(0x3a3d44, a), C(0x15161a, a), 1.2f, C(0x6b7079, a));  // the printer's mouth
    ink.box(px_ - 6, slot - 3, pw + 12, 4, 2, C(0, a));
    // and what it means
    const float lx = std::max(44.f, W * .5f - 560), room = px_ - lx - 40;
    const float in = 1 - (1 - sat(slipT * 1.8f)) * (1 - sat(slipT * 1.8f));
    {
      Ink::Turn r(ink, lx, H * .30f, -.03f);
      Fx f = ol(5, Ink::NIGHT, 5);
      f.wear = dead ? .9f : 0;
      ink.fit(FN_STEN, 92, lx - 60 * (1 - in), H * .27f, C(dead ? RED : ACID, in), dead ? "SHIFT OVER" : "CLOCKED OUT", room, -1, f);
    }
    const auto l = ink.wrap(FN_BODY, 27, slipLine, room);
    for (size_t q = 0; q < l.size(); q++) ink.text(FN_BODY, 27, lx, H * .27f + 82 + 33 * q, C(WHITE, sat(slipT * 2 - .8f)), l[q], -1, ol(2));
    const float sy = H * .27f + 82 + 33 * l.size() + 34, sa = sat(slipT * 2 - 1.6f);
    const float is = roundf(career.stars * 10) * .1f, gave = is - roundf(starsWas * 10) * .1f, now = is - gave * (1 - smooth(1.6f, 2.8f, slipT));
    ink.text(FN_BODY, 15, lx, sy, C(0xb9b6ad, sa), "WHAT DISPATCH THINKS OF YOU");
    for (int q = 0; q < 5; q++) {
      const float u = sat(now - q), sx = lx + 20 + q * 44;
      ink.icon(IC_STAR, sx, sy + 36, 40, C(0x3a3740, sa));
      if (u > .02f) ink.icon(IC_STAR, sx, sy + 36, 40 * (.35f + .65f * u), C(GOLD, sa), ol(1.5f));
    }
    ink.text(FN_STEN, 34, lx + 236, sy + 36, C(WHITE, sa), fmt("%.1f", now), -1, ol(2.4f));
    if (fabsf(gave) > .04f)
      ink.text(FN_BODY, 22, lx + 302, sy + 36, C(gave < 0 ? 0xff7a66 : 0x5bd07a, sa), fmt("%+.1f", gave), -1, ol(2));
    const float ky = sy + 106;
    ink.text(FN_BODY, 15, lx, ky, C(0xb9b6ad, sa), "TONIGHT");
    const std::pair<std::string, const char *> K[] = {{fmt("%d", run.wave), "wave"}, {fmt("%d", run.kills), "put to bed"}, {fmt("%d", run.heads), "by the head"}, {fmt("x%d", comboBest), "best streak"}};
    float kx = lx;
    for (auto &q : K) {
      ink.text(FN_STEN, 40, kx, ky + 34, C(WHITE, sa), q.first, -1, ol(2.6f));
      ink.text(FN_BODY, 16, kx, ky + 66, C(0xb9b6ad, sa), q.second);
      kx += std::max(ink.width(FN_STEN, 40, q.first), ink.width(FN_BODY, 16, q.second)) + 34;
    }
    if (career.best > bestWas) {  // stamped on, a little crooked
      const float q = slipT - 2.4f, k = 1 + 1.2f * expf(-std::max(0.f, q) * 12);
      if (q > 0) {
        const std::string s = fmt("BEST YET: WAVE %d", career.best);
        const float x = lx + 250, yy = ky;
        Ink::Turn r(ink, x, yy, -.07f);
        ink.text(FN_STEN, 20 * k, x, yy, C(ACID, sat(q * 8)), s, -1, ol(2.4f));
      }
    }
    // and why he will be back
    const float na = sat(slipT * 2 - 3), ny = ky + 103;
    const int g = goalOf();
    ink.text(FN_BODY, 15, lx, ny, C(0xb9b6ad, na), "NEXT SHIFT");
    ink.text(FN_BODY, 21, lx, ny + 25, C(WHITE, na), career.best >= 2 ? fmt("Starts at wave %d. The company respects experience.", 1 + career.best / 2) : "Starts at wave 1. Clear two and you start further on.", -1, ol(2));
    if (g >= 0) {
      const Upgrade u = upgradeAt(g);
      const long have = bank(), miss = std::max(0L, u.price - have);
      const float bw = 190, by = ny + 54;
      ink.icon(iconOf(u), lx + 12, by, 24, C(GOLD, na), ol(1.8f));
      const float nw = ink.text(FN_BODY, 21, lx + 34, by, C(WHITE, na), u.name, -1, ol(2)), bx = lx + 34 + nw + 14;
      ink.box(bx, by - 7, bw, 14, 4, C(0x1c1a20, na), C(0x1c1a20, na), 1.2f, C(0x6b7079, na));
      ink.box(bx + 1, by - 6, std::max(6.f, (bw - 2) * sat((float)have / std::max(1L, u.price)) * smooth(1.6f, 2.8f, slipT)), 12, 3, C(miss ? GOLD : 0x5bd07a, na));
      ink.text(FN_BODY, 21, bx + bw + 12, by, C(miss ? 0xffe9b0 : 0x7fe08a, na), miss ? usd(miss) + " to go" : "you can pay for it", -1, ol(2));
    }
    if (fin && fmodf(slipT, 1.1f) < .8f) {
      ink.key(lx, H - 44, "SPACE", 15);
      ink.text(FN_BODY, 21, lx + ink.keyW("SPACE", 15) + 12, H - 44, C(WHITE), dead ? "Crawl up to the street" : "Up to the street", -1, ol(2));
    }
  }

  void coffee(float x, float y, float w) {  // beside the pause menu
    const std::pair<const char *, std::string> F[] = {{"Station", stationName(run.station)}, {"Wave", fmt("%d", run.wave)},          {"Put to bed", fmt("%d", run.kills)},
                                                      {"By the head", fmt("%d", run.heads)}, {"Best streak", fmt("x%d", run.best)}, {"Pay so far", usd(run.pay)},
                                                      {"Damage on file", usd(run.bill)},          {"Dispatch thinks", fmt("%.1f stars", career.stars)}};
    const float h = 62 + 8 * 28.f;
    enamel(x, y - 28, w, h);
    ink.text(FN_BODY, 23, x + 18, y - 1, C(WHITE), "This shift");
    bullet(x + w - 30, y - 1, 14, fmt("%d", run.wave), lineCol(run.wave - 1));
    int i = 0;
    for (auto &q : F) {
      const float yy = y + 34 + 28 * i++;
      if (i > 1) ink.box(x + 16, yy - 14, w - 32, 1, 0, C(0x3a3a40));
      ink.text(FN_BODY, 17, x + 18, yy, C(0xb9b6ad), q.first);
      ink.text(FN_BODY, 19, x + w - 18, yy, C(i == 7 && run.bill ? 0xffb46a : WHITE), q.second, 1);
    }
  }

  // ---- everything, once a picture ----
  void draw(const View &v, GLuint fb, int pw, int ph) {
    ink.begin(fb, pw, ph);
    const float W = ink.W, H = ink.H;
    const vec3 f = norm(v.at - v.eye);
    VP = mPersp(v.fov, W / H, R.nearZ, R.farZ) * mLook(v.eye, v.at, qrot(qaxis(f, v.roll), v.up));
    if (run.phase == DOWN || !open) {
      ink.flush();
      return;
    }
    if (slipOn) {
      slip_();
      ink.flush();
      return;
    }
    lens();
    if (slow > .01f) {
      const float h = 74 * slow;
      ink.box(0, 0, W, h, 0, C(0x050506));
      ink.box(0, H - h, W, h, 0, C(0x050506));
      Fx f;
      f.track = .32f;
      ink.text(FN_BODY, 19, W * .5f, H - h * .5f, C(WHITE, sat(slow * 2 - 1)), "THAT WAS THE LAST OF THEM", 0, f);
    }
    {
      Ink::Dim d(ink, sat(1 - shopA * 1.6f) * (1 - slow));
      const bool free_ = !shopping && !me.frozen;
      words(v.eye);
      if (free_) {
        Mark m[8];
        const int n = marks(m, 8);
        for (int i = 0; i < n; i++) marker(m[i]);
      }
      if (free_ && slow < .5f) behind();
      if (free_ || shopA > .01f) cross();
      vitals();
      ammo_();
      station();
      if (run.phase == FIGHT || run.phase == CLEAR) service();
      meter();
      topBar = run.phase == RIDE || run.phase == BOARD;
      if (topBar) line();
      boss();
      streak();
      sign();
      quotes_();
      if (!shopping) hints();
    }
    supply();
    ink.flush();
  }
};
static Glass glass;
void hudOpen() {
  glass.open = false;
  glass.shopping = false;
}
void hudTick(const Input &in, float dt) { glass.tick(in, dt); }
void hudDraw(const View &v, GLuint fb, int pw, int ph) { glass.draw(v, fb, pw, ph); }
void say(const char *title, const char *sub, float secs) { glass.card(title ? title : "", sub ? sub : "", secs); }
void callout(const char *text, vec3 at, unsigned col) {
  if (text && text[0] == '-' && text[1] == '$') return;  // damage is summed up under the meter
  if (!text || !*text) return;
  const bool named = isalpha((unsigned char)text[0]);  // DOUBLE, TRIPLE ...: the higher name takes the place of the lower one
  const long sum = text[0] == '$' ? atol(text + 1) : 0;
  int heap = 0;
  for (auto &o : glass.call) {
    if (o.t > .7f || dot(o.at - at, o.at - at) > 100) continue;
    if (sum && o.sum && o.t < .35f) {  // what one blow earns is one figure
      snprintf(o.s, sizeof o.s, "+$%ld", o.sum += sum);
      if (col == 0xffd23a) o.col = col;  // a head among them
      o.t = 0;
      return;
    }
    if (named && isalpha((unsigned char)o.s[0])) {
      snprintf(o.s, sizeof o.s, "%s", text);
      o.col = col;
      o.t = 0;
      return;
    }
    heap += dot(o.at - at, o.at - at) < 9;
  }
  at.y += .2f * std::min(heap, 5);  // sums of one blast stand above each other
  auto &c = glass.call[glass.callN++ % 40];
  snprintf(c.s, sizeof c.s, "%s", text);
  c.at = at;
  c.col = col;
  c.t = 0;
  c.sum = sum;
  c.side = glass.rn.r(-1, 1);
}
void walkOff() {
  if (!run.on() || run.phase == DEAD || run.phase == UP || run.phase == DOWN) return;
  glass.shopping = false;
  leave();
}
const char *walkOffNote() {
  static std::string s;
  s = run.phase == FIGHT ? fmt("Leaving with %d of them still about costs a fifth: $%s of $%s.", std::max(run.left, hordeAlive()), commas(run.pay / 5).c_str(), commas(run.pay).c_str())
                         : fmt("The platform is quiet. $%s goes up the stairs with you.", commas(run.pay).c_str());
  return s.c_str();
}
void breakCard(float x, float y, float w) { glass.coffee(x, y, w); }
bool shopOpen() { return glass.shopping; }
bool slipDone() { return glass.done; }
bool hudMouse(float mx, float my) {
  if (!glass.shopping) return false;
  if (mx || my) {
    glass.curX = clampf(glass.curX + mx, 0, ink.W - 4);
    glass.curY = clampf(glass.curY + my, 0, ink.H - 4);
    glass.curT = 0;
  }
  return true;
}
void caption(int who, const char *text, float secs) {
  glass.outside[Glass::clampi(who, 0, 2)] = 40;
  glass.say_(who, text, secs);
}
bool captionOn() { return glass.quotes > 0; }
}  // namespace under
