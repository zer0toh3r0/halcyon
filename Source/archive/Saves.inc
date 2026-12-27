// ============================================================================
//  22. SAVED PROGRESS
//      What a player would hate to lose, in one small text file a person can
//      read. The text is put together between two pictures, which takes
//      microseconds, and a thread of its own takes it to the disk: first
//      under another name, then moved into place, so that there is always a
//      whole one. Whatever a file says, every number is brought back into its
//      range on the way in, and what makes no sense is left out.
// ============================================================================

struct SaveData {
  // Owned by the current world only. The other chapter stays opaque on disk.
  static constexpr int ARSENAL = 8, CARDS = 3;
  static_assert(WP_N <= ARSENAL, "extend the profile for a new weapon");
  int city = transitHome, arrival = 0;  // 0 ordinary, 1 crossing, 2 fresh Halcyon
  std::string otherCity;
  float skyNow[3] = {-1,-1,-1};
  int conflict[3] = {-1,-1,-1};  // attacker, defender, corner
  Gangs::Roster roster;
  float warClock[4] = {12,30,0,60};  // next action, income, current fight, limit
  int cards = 0, stop[CARDS] = {}, note[CARDS] = {}, danger[CARDS] = {};
  long fee[CARDS] = {};
  float remains[CARDS] = {}, duration[CARDS] = {}, nextOffer = 9;
  int lastStop = -1;
  uint64_t jobs = 0, guns = 1, tapes = 0, jumps = 0, races = 0, spots = 0, list = 0, known = 0;
  long cash = 40;
  long long earned = 0, score = 0, combo = 0;  // sets of small numbers, a bit for each. list: what Lorraine still wants; known: lessons he needs no more
  int weapon = 0, ammo[ARSENAL] = {}, pick = 0, bought = 0, stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0, told[Hud::L_N] = {}, coach[3] = {};
  std::vector<Breach> ruins;  // what he has knocked down
  std::vector<std::pair<int, unsigned>> rides;
  std::vector<std::string>
      skated;  // rides: kind and colour of what is his; skated: rails and ledges that have counted as new; coach: how far the first steps on the board are
  float armor = 0, hour = 17.1f, lap = 0, air = 0, top = 0, pin[2] = {};
  double secs = 0, way[4] = {};
  bool gone = false, asked = false, pinned = false;  // gone: the Vesper at the barricade has been taken; asked: Murray has rung about his cars
  bool music = true, shake = true, invert = false, mute = false, hdr = true, streaks = true, film = true;
  int graphics = Renderer::ADAPTIVE;
  under::Career night;  // what he is and has below the streets
  int gang = -1, gangTurf[GANG_TURF] = {5, 1, 0, 2, 1, 3, 0, 3, 2, 4, 5, 4};  // the crew he rides with and who holds each corner
  DrugState drug;  // the lab, the stash, the buyers, the rank and the Night Market
  int gain = 2, sky = 0, view[2] = {}, volume = 10;
  float mouse = MouseSpeed::USUAL;
  bool flicker = true;  // the options, which outlive a game. flicker: lamps may stutter. mute: car radios stay off; view: the cameras
  bool begun() const { return jobs || secs >= 1; }
  // Every line of the file: written, read and compared through this one list, what matters most first.
  template <class V>
  void each(V &v) {
    v.set("jobs", jobs, DEF_N);
    v.num("cash", cash, 0, CASH_LIMIT);
    v.num("seconds", secs, 0, 1e9);
    v.cars("rides", rides);
    v.num("ride", pick, 0, 31);
    v.num("murray", bought, 0, STOCK_N);
    v.num("vesper_gone", gone, 0, 1);
    v.num("murray_rang", asked, 0, 1);
    v.set("guns", guns, ARSENAL);
    v.row("ammo", ammo, ARSENAL, 0, 999);
    v.num("weapon", weapon, 0, ARSENAL - 1);
    v.num("armor", armor, 0, 1);
    v.set("tapes", tapes, TAPE_N);
    v.set("jumps", jumps, JUMP_N);
    v.set("races", races, RACE_N);
    v.set("spots", spots, SPOT_N);
    v.num("lap", lap, 0, 3600);
    v.kinds("wanted", list);
    v.num("hour", hour, 0, 23.999);
    v.num("score", score, 0, SCORE_LIMIT);
    v.num("combo", combo, 0, SCORE_LIMIT);
    v.num("earned", earned, 0, SCORE_LIMIT);
    v.row("meters", way, 4, 0, 1e10);
    v.num("air", air, 0, 999);
    v.num("top", top, 0, 999);
    v.num("stolen", stolen, 0, 9999999);
    v.num("crashes", crashes, 0, 9999999);
    v.num("wrecks", wrecks, 0, 9999999);
    v.num("busted", busts, 0, 9999999);
    v.num("wiped_out", wipes, 0, 9999999);
    v.names("skated", skated);
    v.holes("ruin", ruins);
    v.set("lessons", known, Hud::L_N);
    v.row("told", told, Hud::L_N, 0, 9);
    v.row("coach", coach, 3, 0, 99);
    v.num("pinned", pinned, 0, 1);
    v.row("pin", pin, 2, -9999, 9999);
    v.num("volume", volume, 0, 10);
    v.num("flicker", flicker, 0, 1);
    v.num("music", music, 0, 1);
    v.num("shake", shake, 0, 1);
    v.num("invert", invert, 0, 1);
    v.num("mouse", gain, 0, 4);  // for older versions, as they left it
    v.num("mouse_speed", mouse, MouseSpeed::LEAST, MouseSpeed::MOST);
    v.num("weather", sky, 0, 3);
    v.num("graphics", graphics, 0, 2);
    v.num("hdr", hdr, 0, 1);
    v.num("motion_blur", streaks, 0, 1);
    v.num("film", film, 0, 1);
    v.num("radio_off", mute, 0, 1);
    v.row("camera", view, 2, 0, 2);
    v.row("night_level", night.level, 24, 0, 5);
    v.num("night_guns", night.arms, 1, (1u << under::AR_N) - 1);
    v.num("night_shifts", night.shifts, 0, 9999999);
    v.num("night_best", night.best, 0, 9999);
    v.num("night_deaths", night.deaths, 0, 9999999);
    v.num("night_kills", night.kills, 0, 999999999);
    v.num("night_earned", night.earned, 0, CASH_LIMIT);
    v.num("night_stars", night.stars, 0, 5);
    v.num("night_told", night.told, 0, 65535);
    v.num("gang", gang, -1, GANG_N - 1);
    v.row("gang_turf", gangTurf, GANG_TURF, -1, GANG_N - 1);
    v.row("night_slain", night.slain, under::Z_N, 0, 999999999);
    v.row("sky_now", skyNow, 3, -1, 1);
    v.row("turf_fight", conflict, 3, -1, GANG_TURF-1);
    v.row("turf_time", warClock, 4, 0, 3600);
    v.num("turf_roster", roster.saved, 0, 1);
    v.row("turf_hp", roster.hp, 16, 0, 1);
    v.row("turf_arms", roster.arm, 16, WP_FISTS, WP_SMG);
    v.row("turf_en_route", roster.backup, 2, 0, 4);
    v.num("dispatch_count", cards, 0, CARDS);
    v.row("dispatch_station", stop, CARDS, 0, 16);
    v.row("dispatch_note", note, CARDS, 0, 255);
    v.row("dispatch_danger", danger, CARDS, 0, 5);
    v.row("dispatch_fee", fee, CARDS, 0, CASH_LIMIT);
    v.row("dispatch_left", remains, CARDS, 0, 3600);
    v.row("dispatch_full", duration, CARDS, 0, 3600);
    v.num("dispatch_next", nextOffer, 0, 3600);
    v.num("dispatch_last", lastStop, -1, 16);
    drug.each(v);
  }
  // What fits by itself but not together.
  void mend() {
    if (!(mouse > 0)) mouse = MouseSpeed::ofStep(gain);
    night.arms |= 1u << under::AR_BAT | 1u << under::AR_PISTOL;
    guns |= 1;
    for (int i = 0; i < ARSENAL; i++)
      if (!(guns >> i & 1)) ammo[i] = 0;
    if (!(guns >> weapon & 1)) weapon = WP_FISTS;
    if (pick >= (int)rides.size()) pick = 0;
    drug.mend();
  }
};
static_assert(TAPE_N <= 64 && JUMP_N <= 64, "a set has 64 places");
static void transitStoreHunt(SaveData &d);
static void transitRecallHunt(const SaveData &d);

struct SaveOut {
  std::string s;
  void put(const char *k, const std::string &v) {
    s += k;
    s += v;
    s += '\n';
  }
  static std::string say(double v) { return fmt(v == floor(v) && fabs(v) < 1e15 ? "%.0f" : "%.7g", v); }
  static std::string say(float v) { return fmt("%.6g", v); }
  static std::string say(long long v) { return std::to_string(v); }
  static std::string say(long v) { return std::to_string(v); }
  static std::string say(int v) { return std::to_string(v); }
  static std::string say(unsigned v) { return std::to_string(v); }
  static std::string say(bool v) { return v ? "1" : "0"; }
  void set(const char *k, uint64_t &v, int n) {
    std::string o;
    for (int i = 0; i < n; i++)
      if (v >> i & 1) o += " " + std::to_string(i);
    put(k, o);
  }
  void kinds(const char *k, uint64_t &v) {
    std::string o;
    for (int c = 0; c < VK_N; c++)
      if (v >> kindOf(c) & 1) o += " " + std::to_string(c);
    put(k, o);
  }
  template <class T>
  void num(const char *k, T &v, double, double) {
    put(k, " " + say(v));
  }
  template <class T>
  void row(const char *k, T *v, int n, double, double) {
    std::string o;
    for (int i = 0; i < n; i++) o += " " + say(v[i]);
    put(k, o);
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    std::string o;
    for (auto &q : v) o += fmt(" %d 0x%06x", codeOf(q.first), q.second);
    put(k, o);
  }
  void names(const char *k, std::vector<std::string> &v) {
    for (auto &q : v) put(k, " " + q);
  }
  void holes(const char *k, std::vector<Breach> &v) {
    for (const Breach &b : v)
      put(k, fmt(" %d %d %d %u %d %d %d %.3f %.3f %.3f %.4f %.4f %.4f %.3f %.3f %.3f %.3f %.3f %.3f %.3f %.3f", b.tile, b.src, b.kind, b.seed, (int)b.mat, (int)b.in, (int)b.foot, b.c.x, b.c.y, b.c.z,
                 b.n.x, b.n.y, b.n.z, b.r, b.lf, b.rt, b.dn, b.up, b.col.x, b.col.y, b.col.z));
  }
};
// One line of the file. Only the field with its name looks at it.
struct SaveIn {
  std::string key;
  const char *p;
  bool hit = false;
  bool mine(const char *k) { return key == k && (hit = true); }
  bool next(double &v) {
    char *e;
    v = strtod(p, &e);
    if (e == p || (*e && !isspace((unsigned char)*e)) || !(fabs(v) < 1e300)) return false;
    p = e;
    return true;
  }
  void set(const char *k, uint64_t &v, int n) {
    if (!mine(k)) return;
    v = 0;
    for (double q; next(q);)
      if (q >= 0 && q < n && q == floor(q)) v |= 1ull << (int)q;
  }
  void kinds(const char *k, uint64_t &v) {
    if (!mine(k)) return;
    v = 0;
    for (double q; next(q);)
      if (q >= 0 && q < VK_N && q == floor(q)) v |= 1ull << kindOf((int)q);
  }
  template <class T>
  void num(const char *k, T &v, double lo, double hi) {
    double q;
    if (mine(k) && next(q)) v = (T)std::max(lo, std::min(hi, q));
  }
  template <class T>
  void row(const char *k, T *v, int n, double lo, double hi) {
    if (!mine(k)) return;
    double q;
    for (int i = 0; i < n && next(q); i++) v[i] = (T)std::max(lo, std::min(hi, q));
  }
  void cars(const char *k, std::vector<std::pair<int, unsigned>> &v) {
    if (!mine(k)) return;
    v.clear();
    for (double a, b; v.size() < 32 && next(a) && next(b);)
      if (a >= 0 && a < VK_N && b >= 0 && b <= 0xffffff) {
        const int k = kindOf((int)a);
        v.push_back({k, restrictedPaint(k, rgb((unsigned)b)) ? GARAGE_BLUE : (unsigned)b});
      }
  }
  void names(const char *k, std::vector<std::string> &v) {
    if (!mine(k)) return;
    std::string o;
    while (*p && (*p <= 32 || *p == 127)) p++;
    for (; *p && o.size() < 48; p++)
      if (*p >= 32 && *p < 127) o += *p;
    if (!o.empty() && v.size() < 200 && std::find(v.begin(), v.end(), o) == v.end()) v.push_back(o);
  }
  void holes(const char *k, std::vector<Breach> &v) {
    if (!mine(k)) return;
    double q[21];
    for (double &x : q)
      if (!next(x)) return;
    auto lim = [&](int i, double lo, double hi) { return std::max(lo, std::min(hi, q[i])); };
    Breach b;
    b.tile = (int)lim(0, -1, 1e6);
    b.src = (int)lim(1, -1, 1e6);
    b.kind = (int)lim(2, 0, HK_FELL);
    b.seed = (uint32_t)lim(3, 1, 4294967295.);
    b.mat = (uint8_t)lim(4, 0, M_SCREEN);
    b.in = q[5] > .5;
    b.foot = q[6] > .5;
    b.c = {(float)lim(7, -9999, 9999), (float)lim(8, -50, 500), (float)lim(9, -9999, 9999)};
    b.n = {(float)lim(10, -1, 1), (float)lim(11, -1, 1), (float)lim(12, -1, 1)};
    if (len(b.n) < .9f) return;
    b.n = norm(b.n);
    b.r = (float)lim(13, .3, 7);
    b.lf = (float)lim(14, .05, 1e3);
    b.rt = (float)lim(15, .05, 1e3);
    b.dn = (float)lim(16, .01, 1e3);
    b.up = (float)lim(17, .05, 1e3);
    b.col = {(float)lim(18, 0, 1), (float)lim(19, 0, 1), (float)lim(20, 0, 1)};
    b.t = -1e9f;
    if (b.tile >= 0 && b.src >= 0 && v.size() < (size_t)World::HURT_MAX) v.push_back(b);
  }
};

namespace IFone { static void savePhone(); }
struct Saves {
  static const int VERSION = 1;
  bool off = true, on = false, ours = false, lost = false, told = false, loud = false;
  std::string dir, last, lastIdle;
  SaveData held;
  float hour = -1, t = 0, due = -1, markT = 9;
  std::array<long, 10> seen{};  // off: nothing is read or written, as in every test that does not ask for it. on: a game is running. held: the last game that
                                // is safe. ours: that is this one, or there was none. lost: the last try to write has failed
  std::thread pen;
  std::atomic<bool> busy{false};
  std::atomic<int> result{0};
  int writes = 0;
  ~Saves() {
    if (pen.joinable()) pen.join();
  }  // result: 1 written, 2 not

  static std::string folder() {
#ifdef _WIN32
    const std::string home = plat::home();
    return home.empty() ? "" : home + "/GRIDLOCK 02 Last Call";
#else
    const char *h = getenv("HOME");
    if (!h || *h != '/') {
      const passwd *w = getpwuid(getuid());
      h = w ? w->pw_dir : nullptr;
    }
#ifdef __linux__
    const char *x = getenv("XDG_DATA_HOME");
    if (x && *x == '/') return std::string(x) + "/GRIDLOCK 02 Last Call";
    return h && *h == '/' ? std::string(h) + "/.local/share/GRIDLOCK 02 Last Call" : "";
#else
    return h && *h == '/' ? std::string(h) + "/Library/Application Support/GRIDLOCK 02 Last Call" : "";
#endif
#endif
  }
  static bool replace(const std::string &from, const std::string &to) {
#ifdef _WIN32
    return plat::replaceFile(from.c_str(), to.c_str());
#else
    return !rename(from.c_str(), to.c_str());
#endif
  }
  // Version 1 key/value rows. Archive-specific legacy keys remain unprefixed.
  // Never deserialize a foreign coordinate, car id, contact or mesh breach here.
  static bool localKey(const std::string &key) {
    if(!key.compare(0,3,"lc."))return true;
    static const char *const local[] = {
      "jobs","rides","ride","murray","vesper_gone","murray_rang","tapes","jumps",
      "races","spots","lap","wanted","hour","skated","ruin","pinned","pin","weather",
      "gang_turf","drug_day","drug_market_day","sky_now","turf_fight","turf_time",
      "turf_roster","turf_hp","turf_arms","turf_en_route"
    };
    for (const auto *name : local) if (key == name) return true;
    return !key.compare(0,10,"drug_deal_") || !key.compare(0,10,"drug_raid_") ||
           !key.compare(0,9,"dispatch_");
  }
  static constexpr size_t PROFILE_BYTES = 1u << 20;
  // Read only. The actual engine owning the city does validation, recovery and writes.
  static std::string readBounded(const std::string &path) {
#ifdef _WIN32
    FILE *f = _wfopen(plat::utf16(path.c_str()).c_str(), L"rb");
#else
    FILE *f = fopen(path.c_str(), "rb");
#endif
    if (!f) return {};
    std::string data;
    char b[4096];
    for (size_t n; data.size()<PROFILE_BYTES && (n=fread(b,1,sizeof b,f));) data.append(b,n);
    if (ferror(f) || data.size()>=PROFILE_BYTES) data.clear();
    fclose(f);
    return data;
  }
  void rememberOptions()const{
    // Keep Halcyon's voice slider when the player is in the Archive.
    auto home=folder();
    if(home.empty())return;
    SaveData d;keep(d);
    const editions::Options opts{d.music,d.shake,d.invert,d.mute,d.hdr,d.streaks,d.film,
                                 d.flicker,d.graphics,d.gain,d.volume,d.mouse};
    write(home,"preferences.txt",editions::preferences(readBounded(home+"/preferences.txt"),opts));
  }
  void boot(){
    if(!Campaign::request)return;
    auto c=editions::inspect(Campaign::request);
    if(!c.used||c.city!=transitHome||!parse(c.data,held)){
      Campaign::request=0;transitReboot=true;return;
    }
    Campaign::active=c.id;dir=c.dir;off=false;ours=true;last=c.data;
    options();
  }
  static std::string text(SaveData d) {
    SaveOut o;
    o.s = fmt("GRIDLOCK 02 SAVE %d\n# Written by the game while it runs. Lines it does not know are skipped; without this file it starts from the beginning.\n",
              VERSION);
    o.s += fmt("city %d\narrival %d\n",d.city,d.arrival);
    SaveOut rows;
    d.each(rows);
    std::string local;
    for (size_t i=0; i<rows.s.size();) {
      const size_t j = rows.s.find('\n',i)+1;
      const std::string key = rows.s.substr(i,rows.s.find_first_of(" \n",i)-i);
      if (localKey(key)) {
        if (transitHome) local += "hal.";
        local.append(rows.s,i,j-i);
      } else o.s.append(rows.s,i,j-i);
      i = j;
    }
    o.s += transitHome ? d.otherCity : local;
    o.s += transitHome ? local : d.otherCity;
    return o.s + "end\n";
  }
  // False when this is no save at all.
  static bool parse(const std::string &s, SaveData &d) {
    int known = 0;
    bool end = false;
    bool tagged = false, arriving = false;
    d.city = d.arrival = 0;
    d.mouse = 0;  // a file of an older version does not have it
    for (size_t i = s.compare(0, 3, "\xef\xbb\xbf") ? 0 : 3; i < s.size() && !end;) {
      const size_t e = s.find_first_of("\r\n", i);
      const bool cut = e == std::string::npos;
      const std::string l = s.substr(i, cut ? e : e - i);
      i = cut ? s.size() : e + 1;
      const size_t a = l.find_first_not_of(" \t");
      if (a == std::string::npos || l[a] == '#') continue;
      const size_t b = std::min(l.size(), l.find_first_of(" \t", a));
      SaveIn in{l.substr(a, b - a), l.c_str() + b};
      if (in.key == "end")
        end = true;
      else if (!cut) {
        if (in.key == "city" || in.key == "arrival") {
          double val;
          const bool which = in.key == "city";
          if (!in.next(val) || val < 0 || val > (which ? 1 : 2) || val != floor(val) ||
              (which ? tagged : arriving)) return false;
          (which ? tagged : arriving) = true;
          (which ? d.city : d.arrival) = (int)val;
          continue;
        }
        const bool prefix = !in.key.compare(0,4,"hal.");
        if (prefix) in.key.erase(0,4);
        const bool local = localKey(in.key);
        if (prefix && !local) continue;
        if (local && int(prefix) != transitHome) {
          d.otherCity += l.substr(a) + '\n';
          continue;
        }
        d.each(in);
        known += in.hit;
      }
    }  // a last line without an end may be half a number
    d.mend();
    return known >= 3 && ((!tagged && !arriving) || (tagged && arriving && end));
  }
  static bool write(const std::string &dir, const char *name, const std::string &s) {
    if (dir.empty()) return false;
    const std::string to = dir + "/" + name, tmp = to + "." + std::to_string(getpid());
#ifdef _WIN32
    // Names are UTF-8 in the game and UTF-16 at the system boundary, regardless of the ANSI code page.
    _wmkdir(plat::utf16(dir.c_str()).c_str());
    const std::wstring tempName = plat::utf16(tmp.c_str());
    const int f = _wopen(tempName.c_str(), _O_WRONLY | _O_CREAT | _O_TRUNC | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
    for (size_t i = 1; i <= dir.size(); i++)
      if (i == dir.size() || dir[i] == '/') mkdir(dir.substr(0, i).c_str(), 0755);
    const int f = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
#endif
    if (f < 0) return false;
    size_t n = 0;
    while (n < s.size()) {
      const ssize_t k = ::write(f, s.data() + n, s.size() - n);
      if (k > 0)
        n += (size_t)k;
      else if (k == 0 || errno != EINTR)
        break;
    }
#ifdef _WIN32
    bool ok = n == s.size() && !_commit(f);
    ok = !_close(f) && ok && replace(tmp, to);
    if (!ok) _wunlink(tempName.c_str());
#else
    bool ok = n == s.size() && !fsync(f);
    ok = !close(f) && ok && replace(tmp, to);
    if (!ok) unlink(tmp.c_str());
#endif
    return ok;
  }

  // Committing the current chapter and the destination is one atomic rename.
  // Stop the asynchronous pen first. On any failure keep playing in this world.
  bool cross(bool fresh = false) {
    if (off || dir.empty() || transitReboot) return false;
    if (pen.joinable()) pen.join();
    if (result.exchange(0) == 2) last.clear();
    SaveData d;
    if (fresh) {
      keep(d);
      d.city = 1;
      d.arrival = 2;
    } else {
      d = take();
      d.secs = std::max(1.,d.secs);
      d.city = 1-transitHome;
      d.arrival = 1;
    }
    const std::string raw = text(d);
    if (raw.size() >= PROFILE_BYTES || !write(dir, "save.txt", raw)) {
      lost = true;
      return false;
    }
    // quit() still flushes IFONE, but cannot write the origin over this ticket.
    Campaign::next=Campaign::active;
    off = transitReboot = true;
    transitFade = 0;
    return true;
  }
  SaveData take() const;
  void keep(SaveData &d) const;
  void options() const;
  void apply(const SaveData &d);
  std::array<long, 10> marks() const;  // 83_progress.inc, once the menus are known
  // The city is already simulating behind the title screen.
  static void resetDamage(const std::vector<Breach> &ruins) {
    W.restore(ruins);
    havoc.clear();
    gEvents.now.clear();
    gEvents.last.clear();
    life.clearReports();
    police.calls.clear();
    police.answerT = 0;
    if (police.heli.down || police.heli.hp <= 0) police.heli = Chopper{};
    // Keep occupied slots and their driver clocks. Never explode an old car into the restored city.
    for (Vehicle &c : cars.v) {
      if (!c.on) continue;
      c.blame = c.fatalBy = DR_NONE;
      if (c.health > 0) continue;
      c.wreck();
      c.smoldering = false;
      c.boil = c.stuck = 0;
      c.lights &= ~(VL_FIRE | VL_SIREN | VL_HORN);
    }
  }
  void resume() {
    apply(held);
    start(true);
  }
  void anew();
  void start(bool o) {
    on = true;
    ours = o;
    seen = marks();
    hour = -1;
    due = -1;
    t = 0;
  }

  // Hands a new text to the pen unless nothing has changed; false while the pen is still busy. Time that passes is no change.
  bool put(bool loud_) {
    if (off||!on||busy) return false;
    SaveData d = take();d.secs=std::max(1.,d.secs);
    SaveData i = d;
    i.secs = 0;
    i.hour = 0;
    const std::string s = text(d), idle = text(i);
    if (s == last || (!loud_ && idle == lastIdle)) return true;
    if (pen.joinable()) pen.join();
    last = s;
    lastIdle = idle;
    loud = loud_;
    held = d;
    ours = busy = true;
    writes++;
    pen = std::thread([this, s, to = dir] {
      result = write(to, "save.txt", s) ? 1 : 2;
      busy = false;
    });
    return true;
  }
  // Once a picture while he plays: anything worth telling is written half a second later, the rest once a minute.
  void step(float dt) {
    if (off) return;
    if (!on) start(ours);
    if(transitReboot)return;
    markT += dt;
    if (const int r = result.exchange(0)) {
      lost = r == 2;
      if (!lost) {
        if (loud) markT = 0;
      } else {
        last.clear();
        lastIdle.clear();
        if (!told) gDash.say("NOT SAVED", "Your progress is not being kept.", 0xff5a4a, 6);
        told = true;
      }
    }
    const float h = hour < 0 ? 0 : fabsf(gEnv.hour - hour);
    hour = gEnv.hour;
    if (const auto m = marks(); m != seen || (h > .5f && h < 23.5f)) {
      seen = m;
      due = .5f;
    }
    if (due > 0) {
      if ((due -= dt) <= 0) due = put(true) ? -1 : .05f;
    } else if ((t += dt) > 60)
      t = put(false) ? 0 : 59;
  }
  // Wait for the background writer before switching worlds. An unfinished
  // story job must never replace its pre-mission free-roam checkpoint.
  bool flushGame(){
    if(off||!on)return true;
    if(pen.joinable())pen.join();
    if(result.exchange(0)==2)last.clear();
    SaveData d=held;
    if(!false)d=take();
    keep(d);
    d.secs=std::max(1.,d.secs);
    auto bytes=text(d);
    if(bytes.size()>=PROFILE_BYTES||(bytes!=last&&!write(dir,"save.txt",bytes))){
      last.clear();lastIdle.clear();lost=true;return false;
    }
    held=d;last=bytes;lost=false;return true;
  }
  bool toTitle(){
    if(transitReboot||off||!on||!flushGame())return false;
    Campaign::next=0;
    transitFade=0;
    transitReboot=true;
    off=true;
    return true;
  }
  void quit(){
    IFone::savePhone();
    if(!off)flushGame();
    if(Campaign::active||!transitReboot)rememberOptions();
    off=true;
  }

  // ---- what the player sees of it ----
  static std::string line(const SaveData &d) {
    int m = 0;
    while (m < DEF_N && d.jobs >> m & 1) m++;
    const int s = (int)d.secs, n = __builtin_popcountll(d.jobs);
    return (m == DEF_N ? std::string("All jobs done") : fmt("Job %d of %d: ", n + 1, DEF_N) + DEF[m].name) + ",  $" + commas(d.cash) +
           (s < 3600 ? fmt(",  %d min", std::max(1, s / 60)) : fmt(",  %d h %d min", s / 3600, s / 60 % 60));
  }
  void mark() const {  // a small tape under the bars at the upper right
    if (markT > 1.9f || missions.talking()) return;
    Ink::Dim d(ink, .85f * sat(markT * 6) * sat((1.9f - markT) * 2.5f));
    const float x = ink.W - 28, y = hud.cornerY + 14, w = ink.width(FN_CAPS, 12.5f, "SAVED", .06f);
    Ink::Fx f = Hud::ol(1.8f);
    f.track = .06f;
    ink.text(FN_CAPS, 12.5f, x, y, Ink::C(Ink::PAPER), "SAVED", 1, f);
    ink.icon(IC_TAPE, x - w - 14, y, 16, Ink::C(Ink::PAPER), Hud::ol(1.6f));
    hud.take(x - w - 24, y - 9, w + 24, 18);
  }
};
// The gate card and interaction use exactly the same eligibility checks.
static bool transitNear() {
  const vec3 d = hero.p-transitPoint();
  return fabsf(d.y)<2.2f && d.x*d.x+d.z*d.z < 4.2f*4.2f;
}
static const char *transitRestriction(bool job, bool race, bool hunt, bool pursuit, bool foot) {
  if (pursuit) return "Lose the police before boarding.";
  if (hunt) return "Finish or leave HEADHUNT before boarding.";
  if (race) return "Finish the race before boarding.";
  if (job) return "Finish your current job before boarding.";
  return foot ? nullptr : "Approach on foot. Vehicles stay in this city.";
}
static const char *transitBlock() {
  return transitRestriction(missions.cur >= 0 || missions.talking() || places.busy() ||
    (drugs.st.raidOn && drugs.st.raidStage != 0),
    !missions.race.gate.empty(),
    under::run.on() || under::goingDown() || under::job.state == under::Job::TAKEN,
    hero.heat > 0 || gDash.search, hero.mode == PM_FOOT && !hero.dead && !hero.busted);
}
static void transitScreen(float alpha, const char *name, float progress) {
  const float x=ink.W*.5f, y=ink.H*.5f, w=std::min(430.f,ink.W*.79f);
  Ink::Dim dim(ink, alpha);
  ink.box(0,0,ink.W,ink.H,0,Ink::C(0x060c18));
  ink.text(FN_CAPS,16,x,y-46,Ink::C(0x65efda),transitReboot&&!Campaign::next?"LAST CALL":"ARCHIVE LINE",0);
  ink.fit(FN_STEN,37,x,y,Ink::C(0xf5f2e7),name,w,0);
  ink.box(x-w*.5f,y+44,w,3,1,Ink::C(0x264452));
  ink.box(x-w*.5f,y+44,w*sat(progress),3,1,Ink::C(0x65efda));
  ink.disc(x-w*.5f+w*sat(progress),y+45.5f,5,Ink::C(0xffc531));
}
static void transitHUD(bool play) {
  if (transitReboot) {
    transitScreen(sat(transitFade*3.5f),!Campaign::next?"MAIN MENU":transitHome?"THE ARCHIVE  /  2002":"HALCYON  /  2087", .12f*sat(transitFade*2.f));
  } else if (transitArrival > 0) {
    transitScreen(sat(transitArrival*1.65f),transitCity(),1);
  } else if (play && !hero.dead && !hero.busted && transitNear()) {
    const char *lock = transitBlock();
    const float x=ink.W*.5f, y=ink.H*.77f, w=std::min(455.f,ink.W*.75f);
    ink.plate(x-w*.5f,y-35,w,70,.93f,6);
    ink.fit(FN_CAPS,18,x,y-12,Ink::C(transitHome ? 0x65efda : Ink::CAB),transitLabel(),w-28,0);
    ink.fit(FN_BODY,16,x,y+13,Ink::C(Ink::PAPER),
            lock ? lock : Gamepad::connected?"[X] Board the line. Vehicles stay in this city.":"[E] Board the line. Vehicles stay in this city.",w-24,0);
  }
}
static Saves saves;
