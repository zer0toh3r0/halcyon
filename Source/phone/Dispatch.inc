// ---- HEADHUNT, the other half: who offers what, when, and what Marcy has to say about it ----
#define HEADHUNT_APP
namespace IFone {
static const Str HH_EXIT[] = {"Back on the street. Cold air never smelled so good.", "Cash banked. Do not spend it all on bad coffee.", "Marcy sent a thumbs-up and a $6 logout fee.", "Rent is covered. Nobody upstairs needs to know.", "Five stars from Dispatch. Zero stars from the tiles."};
static const Str HH_DEATH[] = {"Shift terminated early. Unbanked pay adjusted.", "Marcy marked you as a no-show for the back half.", "You woke up on the curb with lighter pockets.", "Ambulance fee deducted. Nobody called one.", "Platform still open. Try dodging next time.",
                               "Lost your nerve and half your take.", "Dragged upstairs by a guy who kept your change.", "Note from HR: dying voids your surge bonus.", "The express did not wait for you."};
struct Dispatch {
  num next = 9, nag = 90, acc = 0, buzz = 9, night = 0;
  int deaths = 0, best = 0, lapsed = 0, nagAt = 3, last = -1, told = 0, offers = 0;
  uint32_t used = 0;  // notes he has seen lately, a bit each
  Rng r{77};
  bool dark = false, peeked = false, owed = false;  // owed: a card came in while he was busy, and he has not been told
  num calm = 0;  // seconds since he was busy
  int cold = 0;  // cards sent since he last had anything to do with HEADHUNT: the more of them, the longer the pause and the lower the voice
  bool scolded = false;  // once a night is enough
};
static Dispatch dispatch;
static bool huntLooking(int page) { return phone.raised && S.app == A_HEAD && !S.closing && hunt.page == page; }
static void huntBuzz() {  // twice against the leg
  dispatch.buzz = 0;
  if (!phone.raised) snd.play(SX_BUZZ, .5f), snd.play(SX_PAGER, .4f);
  else blip(BL_MAIL);
}
// The setting for the banners has to be known before the phone has been opened for the first time.
static void huntPeek() {
  if (dispatch.peeked) return;
  dispatch.peeked = true;
  if (phone.started || saves.off || saves.dir.empty()) return;
  bool missing = false;
  const Str d = Gallery::Picture::read(saves.dir + "/ifone.txt", 1024 * 1024, &missing);
  const int a = find(d, " HEADHUNT 1 ");
  if (missing || a < 0) return;
  words.clear();
  wordAt = 0;
  int i = a + 1;
  const int end = imax(i, find(d, "\n", i));
  while (i < end) {
    int b = find(d, " ", i);
    if (b < 0 || b > end) b = end;
    if (b > i) words.push_back(sub(d, i, b - i));
    i = b + 1;
  }
  huntLoad();
}
static bool huntPolite() {  // he is busy: cards still come in, but nothing buzzes and nothing slides in
  return LC::mission || missions.cur >= 0 || missions.race.gate.size() || missions.talking() || hero.heat >= 1 || hero.dead || hero.busted || hero.mode == PM_RAGDOLL || sk8.st == SK_BAIL;
}
static void huntTell() {  // about the card in front
  dispatch.owed = false;
  if (hunt.mute || !len(hunt.gig)) return;
  const Gig &g = hunt.gig[0];
  if (!huntLooking(HP_JOBS)) huntNote(HH_NOTES[g.note].title, huntFill(HH_NOTES[g.note].body, g.station, g.pay), true, 10);
  huntBuzz();
}
static bool huntOfferNew() {  // one of the nearest stations that has no card yet
  const int n = under::stationCount();
  if (n <= 0) return false;
  Vec<int> near_;
  Vec<num> d;
  for (int i = 0; i < n; i++) {
    float yaw = 0;
    const ::HAL::vec3 e = under::entrance(i, hero.p, yaw);
    d.push_back(::hypotf(e.x - hero.p.x, e.z - hero.p.z));
    if (huntGigAt(i) < 0 && under::entranceNear(e, 2) == i && i != dispatch.last) near_.push_back(i);
  }
  if (!len(near_)) return false;
  sortBy(near_, [&](int i) { return d[i]; });
  const int s = near_[dispatch.offers ? dispatch.r.i(imin(4, len(near_))) : 0];
  Gig g;
  g.station = s;
  g.danger = 1 + dispatch.r.i(3 + imin(2, under::career.shifts / 3));  // easy ones stay on the list, harder ones join them
  g.pay = 60 + 60 * g.danger + 35 * (under::firstWave(g.danger) - 1) + 10 * dispatch.r.i(5);
  if (!dispatch.offers) g.pay = 180, g.danger = 2;
  g.full = g.left = dispatch.r.r(150, 220);
  const float h = gEnv.hour;
  int note = 0;
  for (int k = 0; k < 40; k++) {
    note = dispatch.r.i(HH_NOTE_N);
    const bool fits = note == 3 ? gEnv.rain > .25f : note == 7 ? d[s] < 500 : note == 16 ? h < 5 : note == 22 ? d[s] > 115 && d[s] < 190 : note == 23 ? h > 2.5f && h < 5 : note == 11 ? g.danger < 4 : note == 4 ? under::waveHeads(under::firstWave(g.danger)) > 24 : true;
    if (fits && !(dispatch.used >> note & 1)) break;
  }
  if (!dispatch.offers) note = 0;
  dispatch.used |= 1u << note;
  int seen = 0;
  for (int k = 0; k < HH_NOTE_N; k++) seen += dispatch.used >> k & 1;
  if (seen > 14) dispatch.used = 1u << note;
  g.note = note;
  dispatch.offers++;
  front(hunt.gig, g);  // the newest call is the card in front, unless he is just reading another
  if (len(hunt.gig) > 1 && huntLooking(HP_JOBS)) std::swap(hunt.gig[0], hunt.gig[1]);
  const bool hush = ++dispatch.cold > 2;  // two have gone unanswered: from now on only the small sign, without a sound
  if (hush && !huntPolite()) {
    if (!hunt.mute && !phone.raised) hunt.pill = 0;
  } else if (huntPolite()) {
    dispatch.owed = !hush;
    if (!hunt.mute && !phone.raised) hunt.pill = 0;
  }
  else huntTell();
  return true;
}
static void huntAfter() {  // he is back on the street
  const under::Career &c = under::career;
  const under::Run &was = under::lastRun;
  const Str st = under::stationName(was.station);
  const long bill = was.bill;
  const int wave = was.wave, kills = was.kills;
  const bool died = c.deaths > dispatch.deaths;
  marcy(died ? HH_DEATH[dispatch.r.i(9)] : HH_EXIT[dispatch.r.i(5)], 3);
  marcy(fmt("%s, for the file: wave %d, %d %s, $%s of broken station.", st.c_str(), wave, kills, kills == 1 ? "head" : "heads", ::HAL::commas(bill).c_str()), 3.4f, true);
  if (bill > 900) marcy("That mosaic was from 1904. It survived two wars and a flood. It did not survive you.", 4);
  else if (!died && kills > 5 && bill < 60) marcy("Not one cracked tile. I had to sit down for a minute.", 4);
  else if (wave > dispatch.best && dispatch.best > 0) marcy(fmt("Wave %d is your best so far. There is no plaque.", wave), 4);
  else if (was.heads > 12 && was.heads * 2 > kills) marcy("Mostly headshots. The coroner says thank you, he is paid by the hour.", 4);
  if (died && c.deaths == 1) marcy("Line 4 covers this. You agreed to line 4.", 4);
  const int g = huntGigAt(was.station);
  if (g >= 0) cut(hunt.gig, g);
  dispatch.last = was.station;
  dispatch.next = clamp(dispatch.next, 14, 25);  // he is warm, and the platforms are not getting cleaner
  dispatch.nag = 240;
  dispatch.lapsed = dispatch.cold = 0;
}
static void huntStep(num dt) {
  huntPeek();
  const under::Career &c = under::career;
  if (under::lastRun.phase != under::OFF) {
    if (under::lastRun.kills > 0 || c.deaths > dispatch.deaths) huntAfter();
    under::lastRun.phase = under::OFF;
  }
  dispatch.deaths = c.deaths;
  dispatch.best = c.best;
  // Marcy types one message at a time
  if (len(hunt.later)) {
    hunt.later[0].t -= dt;
    if (hunt.later[0].t <= 0) {
      const Str s = hunt.later[0].text;
      const bool quiet = hunt.later[0].quiet;
      cut(hunt.later, 0);
      huntSaid(false, s);
      if (huntLooking(HP_TALK)) blip(BL_KEY);
      else {
        hunt.unread++;
        if (!hunt.mute && !quiet && !huntPolite()) {
          huntNote("Marcy Klein", s, false, 7);
          huntBuzz();
        }
      }
    }
  }
  const bool dark = gEnv.hour >= 20 || gEnv.hour < 5, taken = under::job.state == under::Job::TAKEN, polite = huntPolite();
  if (dark != dispatch.dark) {
    dispatch.dark = dark;
    dispatch.next = std::min(dispatch.next, num(9));
    dispatch.nag = 120;
    dispatch.night = 0;
    dispatch.cold = dispatch.lapsed = 0;
    dispatch.scolded = false;
    if (!dark) {
      hunt.gig.clear();
      if (taken) {
        under::job.state = under::Job::NONE;
        marcy(huntFill("It is five. {station} belongs to the bakers now. No star lost, no pay either.", under::job.station, 0));
      }
    }
  }
  if (dark) hunt.dusk = true, dispatch.night += dt;
  for (int i = len(hunt.gig) - 1; i >= 0; i--) {
    Gig &g = hunt.gig[i];
    g.age += dt;
    if ((g.left -= dt) > 0) continue;
    cut(hunt.gig, i);
    if (!taken) dispatch.lapsed++;
  }
  dispatch.calm = polite ? 0 : dispatch.calm + dt;
  if (phone.raised && S.app == A_HEAD && !S.closing) {  // he is asking: there is something for him soon
    dispatch.cold = dispatch.lapsed = 0;
    if (!len(hunt.gig)) dispatch.next = std::min(dispatch.next, num(4));
  }
  if (dispatch.owed && dispatch.calm > 5 && !taken && !len(hunt.ping)) huntTell();
  if (dark && !taken) {
    dispatch.next -= dt;
    if (dispatch.next <= 0) {
      if (len(hunt.gig) >= (polite ? 1 : 3) || under::entranceNear(hero.p, 6) >= 0) dispatch.next = 5;
      else dispatch.next = huntOfferNew() ? std::min(num(480), num(dispatch.r.r(85, 140) * ::powf(1.6f, float(dispatch.cold - 1)))) : num(20);
    }
    dispatch.nag -= dt;
    if (dispatch.nag <= 0) {
      dispatch.nag = 30;
      if (!polite && !dispatch.scolded && dispatch.lapsed > 0 && !hunt.mute && !len(hunt.ping) && !phone.raised) {
        int k = dispatch.nagAt;
        for (int i = 0; i < 10; i++, k = (k + 1) % 10)
          if ((k == 1 ? hero.riding() : k == 9 ? len(hunt.gig) > 0 : true)) break;
        dispatch.nagAt = (k + 1) % 10;
        dispatch.scolded = true;
        huntSaid(false, HH_NAGS[k]);
        hunt.unread++;
        huntNote("Marcy Klein", HH_NAGS[k], false, 8);
        huntBuzz();
      }
    }
  }
  if (!taken) {  // the job the rest of the game knows about is the card in front
    under::Job &j = under::job;
    if (len(hunt.gig)) {
      const Gig &g = hunt.gig[0];
      j.state = under::Job::OFFERED;
      j.station = g.station;
      j.note = g.note;
      j.pay = g.pay;
      j.left = float(g.left);
      j.danger = g.danger;
    } else
      j.state = under::Job::NONE;
  }
}
// He is in the middle of something: a small sign at the top for a few seconds, without a sound.
static void huntPill(GLuint fb, int pw, int ph) {
  const float t = (float)hunt.pill, u = ::HAL::sat((float)std::min(easeOut(t / .4), easeOut((4.5 - t) / .35)));
  if (u <= 0) return;
  ::HAL::Ink &k = ink;
  auto C = [](int c, float a = 1) { return ::HAL::Ink::C((unsigned)c, a); };
  k.begin(fb, pw, ph);
  const float w = 232, h = 38, x = (k.W - w) * .5f, y = 12 - (h + 24) * (1 - u);
  k.shade(x, y + 4, w, h, 19, 12, C(0, .45f * u));
  k.box(x, y, w, h, 19, C(0x211b18, .92f), C(0x100d0c, .92f), 1.4f, C(HC_LIME, .55f));
  k.icon(IC_SKULL, x + 23, y + 19, 25, C(0xfbf3df));
  k.text(FN_BODY, 17, x + 42, y + 19.5f, C(0xfbf6ea), "1 job is waiting");
  k.key(x + w - 15 - k.keyW("F2", 15), y + 19, "F2", 15);
  k.flush();
}
// In the city, with the phone in the pocket: a banner along the top.
static void huntBanner(GLuint fb, int pw, int ph) {
  if (phone.active() || hero.dead || hero.busted) return;
  if (!len(hunt.ping) && hunt.pill < 4.5) return huntPill(fb, pw, ph);
  if (!len(hunt.ping) || missions.talking()) return;
  const Ping &p = hunt.ping[0];
  const float u = ::HAL::sat((float)std::min(easeOut(p.t / .38), easeOut((p.dur - p.t) / .3)));
  if (u <= 0) return;
  ::HAL::Ink &k = ink;
  auto C = [](int c, float a = 1) { return ::HAL::Ink::C((unsigned)c, a); };
  k.begin(fb, pw, ph);
  const float w = 640, b = (float)dispatch.buzz, shake = b < .22f || (b > .36f && b < .60f) ? 2.6f * sinf(b * 150) : 0, h = 92, x = (k.W - w) * .5f + shake, y = 12 - (h + 30) * (1 - u);
  k.shade(x, y + 8, w, h, 20, 20, C(0, .55f * u));
  k.box(x, y, w, h, 18, C(0x211b18, .97f), C(0x100d0c, .97f), 1.6f, C(HC_LIME, .75f));
  // the skull in its tie
  k.box(x + 13, y + 12, 68, 68, 17, C(0x46590f), C(0x161d07));
  k.poly({{x + 43, y + 58}, {x + 51, y + 58}, {x + 54, y + 78}, {x + 47, y + 80}, {x + 40, y + 78}}, C(HC_RED));
  k.icon(IC_SKULL, x + 47, y + 41, 50, C(0xfbf3df));
  k.ring(x + 55.5f, y + 38, 6.4f, 2.2f, C(HC_LIME));
  k.disc(x + 55.5f, y + 38, 1.8f, C(HC_LIME));
  ::HAL::Ink::Fx f;
  f.track = .06f;
  const float a = k.text(FN_CAPS, 17, x + 96, y + 21, C(HC_LIME), "HEADHUNT", -1, f);
  k.fit(FN_BODY, 16, x + 96 + a + 14, y + 21, C(0xb7ad9f), p.title, 300);
  auto l = k.wrap(FN_BODY, 18.5f, p.text, w - 96 - 104);
  float z = 18.5f;
  if (l.size() > 2) l = k.wrap(FN_BODY, z = 16.5f, p.text, w - 96 - 100);
  for (size_t i = 0; i < l.size() && i < 3; i++) k.text(FN_BODY, z, x + 96, y + (l.size() < 2 ? 54 : l.size() < 3 ? 46 : 42) + i * (l.size() > 2 ? 18 : 23), C(0xfbf6ea), l[i]);
  k.key(x + w - 50 - k.keyW("F2", 19) * .5f, y + 37, "F2", 19);
  k.text(FN_BODY, 16, x + w - 50, y + 67, C(HC_LIME), "Open", 0);
  k.box(x + 20, y + h - 5, (w - 40) * (float)sat(1 - p.t / p.dur), 2.4f, 1.2f, C(HC_LIME, .8f));
  k.flush();
}
}  // namespace IFone
namespace under {
void jobTick(float dt) {
  if(LCLine::mission)return;
  using namespace IFone;
  dispatch.buzz += dt;
  if (hunt.pill < 99) hunt.pill += dt;
  if (len(hunt.ping) && (hunt.ping[0].t += dt) >= hunt.ping[0].dur) cut(hunt.ping, 0);
  if ((dispatch.acc += dt) < .1) return;
  huntStep(dispatch.acc);
  dispatch.acc = 0;
}
bool jobTake() {
  if(LCLine::mission)return false;
  if (job.state != Job::OFFERED) return false;
  using namespace IFone;
  const int g = huntGigAt(job.station);
  if (g >= 0) cut(hunt.gig, g);
  job.state = Job::TAKEN;
  hunt.ping.clear();
  hunt.pill = 99;
  dispatch.cold = 0;
  static const char *say_[] = {"{station} is yours. The stairs are lit in green. The mosaic is not yours.", "Booked. {station}. Wear shoes you do not love.", "{station}, confirmed. If you hear breathing, that is the shift.",
                               "Good. {station}. I told the clerk somebody was coming. He laughed, then he stopped."};
  marcy(huntFill(say_[dispatch.told++ % 4], job.station, job.pay), 2.8);
  gDash.hint(fmt("HEADHUNT: get to the %s stairs", stationName(job.station)), 6);
  return true;
}
void jobDrop() {
  if (job.state != Job::TAKEN) return;
  using namespace IFone;
  job.state = Job::NONE;
  career.stars = std::max(1.f, career.stars - 1);
  hunt.stamp = -1;
  dispatch.next = std::max(dispatch.next, num(45));
  dispatch.nag = std::max(dispatch.nag, num(150));
  dispatch.cold = 0;
  dispatch.last = job.station;
  marcy(huntFill("You dropped {station}. That is a star. I gave it to the guy with the leaf blower.", job.station, 0), 2.2);
}
}  // namespace under

