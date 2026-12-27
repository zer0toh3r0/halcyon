// ============================================================================
//  23. FRONT END
//      The title over a flight through the city, the pause menu with its
//      pages, the options and the count of what the player has been up to.
//      Everything works from the keyboard and with the mouse.
// ============================================================================

struct Tally {  // since the game was started
  double way[4] = {};
  int stolen = 0, crashes = 0, wrecks = 0, busts = 0, wipes = 0;
  float air = 0, top = 0;
  long long earned = 0;
  long cashWas = 40;
  double secs = 0;
  float airT = 0;
  vec3 last;
  bool seeded = false;
  float hitT = 9;
  int takenVeh = -1;
  uint32_t takenGen = 0;  // way: metres on foot, on the board, at the wheel, on two wheels
  void step(float dt) {
    secs += dt;
    hitT += dt;
    float d = len(flat(hero.p - last));
    if (seeded && d < 3) way[hero.mode == PM_BOARD ? 1 : hero.mode == PM_CAR ? 2 : hero.mode == PM_BIKE ? 3 : 0] += d;
    last = hero.p;
    seeded = true;
    if (hero.cash > cashWas) earned += hero.cash - cashWas;
    cashWas = hero.cash;
    if (hero.riding()) top = std::max(top, len(hero.v) * 2.237f);
    for (auto &e : gEvents.last) {
      if (e.type == EV_ENTER && e.by == 0 && e.who >= 0 && (e.who != takenVeh || cars.v[e.who].gen != takenGen)) {
        stolen++;
        takenVeh = e.who;
        takenGen = cars.v[e.who].gen;
      }
      if (e.type == EV_CRASH && hero.riding() && e.who == hero.veh && e.mag > 4 && hitT > .8f) {
        crashes++;
        hitT = 0;
      }
      if (e.type == EV_WRECKED && e.by == 0) wrecks++;
      if (e.type == EV_WASTED) wipes++;
      if (e.type == EV_BUSTED) busts++;
    }
    bool up = false;
    if (hero.mode == PM_BOARD)
      up = sk8.st == SK_AIR;
    else if (hero.riding() && hero.veh >= 0) {
      const Vehicle &c = cars.v[hero.veh];
      up = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]) && len(c.v) > 3;
    }
    if (up) {
      airT += dt;
      if (airT > .35f) air = std::max(air, airT);
    } else
      airT = 0;
  }
};

// Read elapsed time before the display pacer rounds it to simulation steps.
// Keep the slow frames in the window, including missed refreshes.
struct FrameMeter {
  static constexpr int N = 120;
  bool on = false;
  float ms[N] = {}, fps = 0, p99 = 0, elapsed = 0;
  int at = 0, count = 0;
  void sample(double dt) {
    if (!on || dt <= 0) return;
    if (R.dozing) {
      at = count = 0;
      elapsed = fps = p99 = 0;
      return;
    }
    const float t = (float)(1000 * dt);
    ms[at] = t;
    at = (at + 1) % N;
    count = std::min(N, count + 1);
    elapsed += t;
    if (elapsed < 250 && count > 1) return;
    elapsed = 0;
    float sorted[N], sum = 0;
    for (int i = 0; i < count; ++i) sum += sorted[i] = ms[i];
    std::sort(sorted, sorted + count);
    fps = count * 1000.f / sum;
    p99 = sorted[count - count / 100 - 1];
  }
  void paint() const {
    if (!on || !count) return;
    const float x = ink.W * .5f - 185, y = 16;
    ink.box(x, y, 370, 51, 5, Ink::C(0x101419, .90f));
    ink.text(FN_CAPS, 17, x + 10, y + 14, Ink::C(Ink::CAB), fmt("%.1f FPS", fps));
    ink.text(FN_TAPE, 14, x + 10, y + 35, Ink::C(Ink::PAPER), fmt("P99 %.1f ms", p99));
    ink.text(FN_TAPE, 14, x + 114, y + 13, Ink::C(Ink::PAPER), fmt("%dx%d", R.W, R.H));
    const char *mode = R.outputMode == 2 ? "HDR10" : R.outputMode == 1 ? "scRGB" : "SDR";
    ink.text(FN_TAPE, 14, x + 360, y + 13, Ink::C(Ink::PAPER),
             R.gpuMs > 0 ? fmt("%s   GPU %.1f ms", mode, R.gpuMs) : mode, 1);
    for (int i = 0; i < count; i++) {
      const float t = ms[(at + N - 1 - i) % N], h = clampf(t * .60f, 1.f, 22.f);
      ink.box(x + 358 - i * 2, y + 44 - h, 2, h, 0, Ink::C(t > 17.f ? 0xf98c48 : 0x55cda2));
    }
    ink.box(x + 120, y + 34, 240, 1, 0, Ink::C(0xffffff, .75f));  // 16.67 ms
  }
};
static FrameMeter meter;

struct Front {
  enum Page { HOME, KEYS, OPTIONS, STATS, CHART, GANG, HUSTLE } page = HOME;
  enum HTab { HT_LAB, HT_SUPPLY, HT_SELL, HT_RAID, HT_MARKET, HT_GUIDE, HT_N };
  int sel = 0, opt = 0, tab = GU_FOOT, gangSel = 0;
  int hustleTab = 0, hustleSel = 0, hustleQty = 1, hustleGuidePage = 0;
  std::string hustleNote;
  float hustleNoteT = 0;
  float t = 0, pageT = 0;
  bool quit = false, title = true, direct = false, asked = false;
  Tally tally;  // asked: QUIT in the middle of a game wants a second press. direct: the map was opened from the game and closes back into it
  bool shake = true, invert = false, flicker = true;  // flicker off: broken lamps and the train after a blast glow dimly instead of flashing
  int gain = 2, sky = 0, volume = 10;
  float startHour = 17.1f, speed = MouseSpeed::USUAL;  // options. speed: of the mouse. gain: what older versions had for it, only kept for them
  vec2 mouse{-1, -1};
  bool moved = false, press = false, click = false;
  float wheel = 0;  // from the window, in canvas units
  void tick_(float p = 1.6f) { snd.play(SX_CLICK, .30f, 0, p); }
  void point(float x, float y) {
    vec2 q{x * ink.H * ink.pw / std::max(1, ink.ph), y * ink.H};
    if (len(q - mouse) > .3f) {
      mouse = q;
      moved = true;
    }
  }  // x and y as shares of the picture

  // ---- a flight over the city ----
  struct Leg {
    vec3 e0, e1, a0, a1;
    float fov, hour, len;
  };
  int leg = -1;
  float legT = 0;
  vec3 focus{-33, 0, -1};
  static const std::vector<Leg> &legs() {
    static const std::vector<Leg> L = {
        {{-812, 21, 420}, {-742, 33, -150}, {-330, 74, 90}, {-140, 92, -420}, .92f, 18.75f, 13},  // up the Hudson, past the ship and the piers
        {{bwayX(330) + 6, 9, 372}, {bwayX(60), 26, 96}, {bwayX(60) - 2, 32, 60}, {bwayX(-160) - 8, 34, -170}, 1.05f, 21.3f, 12},  // Times Square after dark
        {{-452, 60, -694}, {-905, 80, -728}, {-900, 58, -775}, {-1500, 72, -772}, .95f, 18.95f, 13},                              // the bridge, into the sunset
        {{505, 74, -1290}, {600, 112, -960}, {620, 66, -700}, {700, 84, 100}, .90f, 18.4f, 12},  // the park and the wall of towers behind it
        {{1120, 34, 384}, {700, 11, 381}, {500, 26, 380}, {-300, 34, 376}, .82f, 18.9f, 12}};    // 42nd Street, straight into the sun
    return L;
  }
  // Called once per frame on the title. Cuts happen in the dark, where a moment's wait for the new surroundings does not show.
  View fly(float dt) {
    const auto &L = legs();
    legT += dt;
    const bool cut = leg < 0 || legT >= L[leg].len;
    if (cut) {
      leg = (leg + 1) % (int)L.size();
      legT = 0;
    }
    const Leg &l = L[leg];
    auto ease = [&](float time) {
      const float u = time / l.len;
      return u + .06f * sinf(u * TAU);
    };
    auto ahead = [](vec3 eye, vec3 at) {
      vec3 d = flat(at - eye);
      return flat(eye) + norm(d) * std::min(70.f, len(d) * .5f);
    };
    const float w = ease(legT);
    View v;
    v.eye = lerpM(l.e0, l.e1, w);
    v.at = lerpM(l.a0, l.a1, w) + vec3{0, 1.2f * sinf(t * .5f), 0};
    v.fov = l.fov;
    v.shot = 1800 + leg;
    v.roll = .012f * sinf(t * .37f);
    v.fade = sat(legT * 1.5f) * sat((l.len - legT) * 1.8f);
    focus = ahead(v.eye, v.at);
    gEnv.hour = l.hour;
    if (cut) {
      const float next = ease(World::SWAP);
      const vec3 after = ahead(lerpM(l.e0, l.e1, next), lerpM(l.a0, l.a1, next));
      W.stream(flat((v.eye + v.at) * .5f), {}, true, &after);
    }
    return v;
  }
  void leave() {
    title = false;
    leg = -1;
    gEnv.hour = startHour;
    W.stream(hero.p, {0, 0, 0}, true);
    hud.t = hud.playT = 0;
    hud.guideWas = -1;
  }  // from the title into the game

  // ---- what the options do ----
  void apply(float dt) {
    t += dt;
    gLoud.store(powf(volume * .1f, 1.7f), std::memory_order_relaxed);
    if (!sky) return;
    auto to = [&](float &v, float w, float k) { v = v < w ? std::min(w, v + k * dt) : std::max(w, v - k * dt); };
    to(gEnv.rain, sky == 2 ? .85f : 0, .25f);
    to(gEnv.wet, sky == 2 ? 1.f : 0, sky == 2 ? .10f : .03f);
    to(gEnv.fog, sky == 3 ? .75f : 0, .15f);
  }
  static int dayPart(float h) {
    h = fmodf(h + 24, 24.f);
    return h < 5 ? 6 : h < 7.5f ? 0 : h < 11 ? 1 : h < 14 ? 2 : h < 17.6f ? 3 : h < 19.6f ? 4 : h < 23 ? 5 : 6;
  }
  void option(int i, int d) {
    static const float H[] = {6.2f, 9, 12.5f, 16, 18.4f, 21.3f, .5f};
    if (!d) d = 1;
    tick_(d > 0 ? 1.8f : 1.5f);
    switch (i) {
      case 0:
        volume = std::max(0, std::min(10, volume + d));
        break;
      case 1:
        snd.music = !snd.music;
        break;
      case 2:
        shake = !shake;
        break;
      case 3:
        flicker = !flicker;
        break;
      case 4:
        invert = !invert;
        break;
      case 5:
        for (int k = abs(d); k > 0; k--) speed = MouseSpeed::step(speed, d > 0 ? 1 : -1);
        break;
      case 6: {
        float &h = title ? startHour : gEnv.hour;
        h = H[(dayPart(h) + d + 7) % 7];
      } break;
      case 7:
        sky = (sky + d + 4) % 4;
        break;
      case 8:
        R.quality = (R.quality + d + 3) % 3;
        break;
      case 9:
        R.streaks = !R.streaks;
        break;
      case 10:
        R.film = !R.film;
        break;
      case 11:
        R.allowHDR = !R.allowHDR;
        break;
    }
  }
#if defined(_WIN32) || (defined(__linux__) && defined(GRIDLOCK_VULKAN_HDR))
  static const int OPT_N = 12;
#else
  static const int OPT_N = 11;
#endif
  static constexpr float OPT_H = OPT_N == 12 ? 31 : 34;
  enum { O_VOLUME = 0, O_MOUSE = 5 };  // the two that are sliders
  static bool slides(int i) { return i == O_VOLUME || i == O_MOUSE; }
  float share(int i) const { return i == O_VOLUME ? volume * .1f : MouseSpeed::place(speed); }
  void slide(int i, float u) {
    const float was = share(i);
    if (i == O_VOLUME)
      volume = (int)roundf(sat(u) * 10);
    else
      speed = MouseSpeed::at(sat(u));
    if (share(i) != was) ratchet(1.3f + .6f * share(i));
  }
  // The clicks of a slider on the move, however fast that is.
  void ratchet(float p) {
    if (fabsf(t - clickT) < .05f) return;
    clickT = t;
    tick_(p);
  }
  int drag = -1;  // the slider in the hand
  float grip = 0, held = 0, run = 0, turned = 0, clickT = -1, trackX = 0, trackW = 1;  // grip: how far beside its middle the knob was taken. held: for how long
                                                                                       // a key has been down, run: where it has got to. turned: the wheel,
                                                                                       // until it makes a step
  int from = -1;  // where the button went down
  bool pressWas = false;
  std::string optValue(int i) const {
    static const char *D[] = {"DAWN", "MORNING", "NOON", "AFTERNOON", "GOLDEN HOUR", "NIGHT", "MIDNIGHT"}, *S[] = {"AS IT COMES", "CLEAR", "RAIN", "FOG"};
    return i == 0   ? volume ? fmt("%d%%", volume * 10) : "SILENT"
           : i == 1 ? snd.music ? "ON" : "OFF"
           : i == 2 ? shake ? "ON" : "OFF"
           : i == 3 ? flicker ? "ON" : "OFF"
           : i == 4 ? invert ? "ON" : "OFF"
           : i == 5 ? fmt("%.2f", speed)
           : i == 6 ? D[dayPart(title ? startHour : gEnv.hour)]
           : i == 7 ? S[sky]
           : i == 8 ? R.quality == Renderer::NATIVE ? "NATIVE" : R.quality == Renderer::PERFORMANCE ? "PERFORMANCE" : "ADAPTIVE"
           : i == 9 ? R.streaks ? "ON" : "OFF"
           : i == 10 ? R.film ? "ON" : "OFF"
                    : !R.allowHDR ? "OFF" : R.outputMode == 2 ? "AUTO / HDR10" : R.outputMode == 1 ? "AUTO / scRGB" : "AUTO / SDR";
  }

  // ---- handling. Returns what the game should do ----
  enum Act { NOTHING, RESUME };
  struct Spot {
    float x, y, w, h;
    int id;
  };
  std::vector<Spot> spots;  // spots: what the mouse can hit, as drawn last
  std::vector<std::pair<const char *,int>> items() const {
    if(title)return {{"NEW GAME",7},{"LOAD GAME",6},{"CONTROLS",2},{"OPTIONS",4},{"QUIT",5}};
    std::vector<std::pair<const char *,int>> rows;
    auto confirm=[&](){return asked&&sel==(int)rows.size();};
    if(under::run.on()){
      rows={{"RESUME",0},{"CONTROLS",2},{"OPTIONS",4}};
      rows.push_back({confirm()?"CONFIRM EXIT":"WALK OFF THE JOB",8});
    }else{
      rows={{"RESUME",0},{"MAP",1},{"GANGS",9},{"HUSTLE",10},{"CONTROLS",2},{"STATS",3},{"OPTIONS",4}};
      if(false)rows.push_back({confirm()?"CONFIRM EXIT":"LEAVE JOB",11});
    }
    rows.push_back({confirm()?"RETURN TO MENU?":"MAIN MENU",12});
    rows.push_back({confirm()?saves.lost?"QUIT UNSAVED?":false?"QUIT GAME?":"SAVE AND QUIT?":"QUIT",5});
    return rows;
  }
  std::string note(int id)const{
    if(page!=HOME)return "";
    if(title){
      
      return "";
    }
    if(!asked||sel<0||sel>=(int)items().size()||id!=items()[sel].second)return "";
    if(id==8)return under::walkOffNote();
    if(id==11)return "Return to the contact to try again.";
    if(id!=12&&id!=5)return "";
    if(saves.lost&&id==12&&Gamepad::connected)return "Save failed. Check free space and retry, or press B to stay.";
    if(saves.lost)return id==12?"Save failed. Check free space and retry, or press Esc to stay.":"Save failed. Quitting may lose unsaved progress.";
    if(false)return "Leave this job and keep the last free roam save.";
    if(under::run.on()){
      long cost=under::bank()-under::takeaway();
      return cost>0?fmt("Return to the street next time. Leaving costs $%s.",commas(cost).c_str()):"Your pay is saved. Next time you start on the street.";
    }
    if(missions.cur>=0)return "Save progress. This job restarts next time.";
    return fmt("Save to slot %02d. Next time you start at home.",Campaign::active);
  }
  void go(Page p) {
    page = p;
    pageT = 0;
    drag = from = -1;
    turned = held = 0;
    opt = 0;
    asked = false;
    if (p == GANG) gangSel = gangs.member >= 0 ? gangs.member : 0;
    if (p == HUSTLE) {
      hustleTab = HT_LAB;
      hustleSel = 0;
      hustleQty = 1;
      hustleGuidePage = 0;
      hustleNote.clear();
      hustleNoteT = 0;
    }
    if (p == KEYS) tab = title ? GU_FOOT : under::run.on() ? GU_UNDER : hud.guide(hero.mode, hero.veh) % GU_N;
  }
  void openPause() {
    title = false;
    direct = false;
    sel = 0;
    go(HOME);
    hud.help = false;
  }
  void openMap(bool fromGame) {
    hud.book[Hud::L_MAP].done = true;
    title = false;
    direct = fromGame;
    go(CHART);
    chart.open(hero.p);
    mouse = {-1, -1};
  }
  int over() const {
    for (auto &s : spots)
      if (mouse.x >= s.x && mouse.x < s.x + s.w && mouse.y >= s.y && mouse.y < s.y + s.h) return s.id;
    return -1;
  }
  Act steer(Input &in, float dt) {
    pageT += dt;
    const bool mv = moved, ck = click, taken = !pressWas && (press || click);  // taken: the button has gone down, and may be up again already
    const float wh = wheel;
    moved = click = false;
    pressWas = press;
    wheel = 0;
    bool ok = in.hit[K_OK] || (in.hit[K_OLLIE] && page != CHART) || in.hit[K_ACT] * (page != CHART),
         esc = in.hit[K_PAUSE] || (page != HOME && page != CHART && in.hit[K_HELP]);
    int dy = in.hit[K_DOWN] - in.hit[K_UP], dx = in.hit[K_RIGHT] - in.hit[K_LEFT];
    Act act = NOTHING;
    if (in.hit[K_MUSIC]) option(1, 1);
    int at = over();
    if (taken) from = at;
    const bool tap = ck && at == from && drag < 0;  // a click that ends where it began. Letting go of a slider is none
    if (page == CHART) {
      if (esc || in.hit[K_METHOD] || in.hit[K_HELP]) {
        tick_(1.3f);
        if (direct) return RESUME;
        go(HOME);
        return NOTHING;
      }
      if (in.hit[K_RESET]) {
        chart.look = {hero.p.x, hero.p.z};
        chart.cur = {ink.W * .5f, ink.H * .5f};
      }
      vec2 m{(float)(in.down[K_RIGHT] - in.down[K_LEFT]), (float)(in.down[K_DOWN] - in.down[K_UP])};
      int s = chart.steer(dt, m, (float)(in.down[K_ACT] - in.down[K_Q]), wh, mouse, mv, press, ck, in.hit[K_OK] || in.hit[K_OLLIE]);
      if (s) snd.play(SX_CLICK, .5f, 0, s == 1 ? 1.2f : .8f);
      return NOTHING;
    }
    if(title)return NOTHING;
    if (page == HOME) {
      auto it = items();
      int n = (int)it.size();
      if (dy) {
        sel = (sel + dy + n) % n;
        asked = false;
        tick_();
      }
      if (mv && at >= 0 && at < n && at != sel) {
        sel = at;
        asked = false;
        tick_();
      }
      sel = std::min(sel, n - 1);
      if (tap && at >= 0 && at < n) {
        asked = asked && at == sel;
        sel = at;
        ok = true;
      }
      if(esc&&asked){asked=false;tick_();return NOTHING;}
      if (esc && !title) return RESUME;
      if (esc) asked = false;
      if (ok) {
        in.down[K_OLLIE] = false;
        snd.play(SX_TAPE, .35f, 0, 1.5f);
        switch (it[sel].second) {
          case 0:

            act = RESUME;
            break;
          case 1:
            openMap(false);
            break;
          case 2:
            go(KEYS);
            break;
          case 3:
            go(STATS);
            break;
          case 4:
            go(OPTIONS);
            break;
          case 9:
            go(GANG);
            break;
          case 10:
            go(HUSTLE);
            break;
          case 12:
            if(!asked)asked=true;
            else if(!saves.toTitle())saves.lost=true;
            break;
          case 8:
            if (asked) {
              under::walkOff();
              asked = false;
              act = RESUME;
            } else
              asked = true;
            break;
          default:
            quit = title || asked;
            asked = true;
        }
      }
      return act;
    }
    if (page == KEYS) {
      if (dx) {
        tab = (tab + dx + GU_N) % GU_N;
        tick_();
      }
      if (tap && at >= 100 && at < 100 + GU_N) {
        tab = at - 100;
        tick_();
      }
    }
    if (page == OPTIONS) {
      const int was = opt;
      if (dy) {
        opt = (opt + dy + OPT_N) % OPT_N;
        tick_();
      }
      const int row = at >= 200 && at < 200 + OPT_N ? at - 200 : -1, way = in.down[K_RIGHT] - in.down[K_LEFT];
      if (mv && row >= 0 && drag < 0) opt = row;
      // A slider stays with the pointer until the button is let go, wherever that is.
      if (taken && row >= 0 && slides(row) && mouse.x > trackX - 14 && mouse.x < trackX + trackW + 14) {
        opt = drag = row;
        grip = mouse.x - (trackX + trackW * share(row));
        if (fabsf(grip) > 10) grip = 0;
      }
      if (opt != was) turned = 0, held = -1e6f;  // a key that is still down belongs to the row before
      turned = slides(opt) && drag < 0 ? turned * wh >= 0 ? turned + wh : wh : 0;
      held = way && slides(opt) ? held + dt : 0;
      bool runs = false;
      if (drag >= 0) {
        slide(drag, (mouse.x - grip - trackX) / trackW);
        if (!press) drag = -1;
      } else if (dx)
        option(opt, dx);
      else if (fabsf(turned) >= 1) {
        option(opt, (int)turned);
        turned -= truncf(turned);
      } else if (held > .4f) {  // the knob runs along the track
        runs = true;
        run = sat(run + way * dt * (opt == O_MOUSE ? .15f : .5f));
        slide(opt, run);
      } else if (ok)
        option(opt, 1);
      else if (tap && row >= 0) {
        opt = row;
        option(opt, mouse.x < valueX ? -1 : 1);
      }
      if (!runs) run = share(opt);
    }
    if (page == GANG) {
      if (dy) {
        gangSel = (gangSel + dy + GANG_N + 1) % (GANG_N + 1);
        tick_();
      }
      if (tap && at >= 300 && at < 300 + GANG_N + 1) {
        gangSel = at - 300;
        tick_();
      }
      if (tap && at == 320) ok = true;
      if (ok) {
        if (gangSel == GANG_N || gangSel == gangs.member) {
          if (gangs.member >= 0) {
            gangs.leave();
            snd.play(SX_TAPE, .35f, 0, 1.5f);
            saves.due = .2f;
          }
        } else if (gangSel >= 0 && gangSel < GANG_N) {
          gangs.join(gangSel);
          snd.play(SX_TAPE, .35f, 0, 1.5f);
          saves.due = .2f;
        }
        ok = false;
      }
    }
    if (page == HUSTLE && pageT > .08f) {
      hustleNoteT = std::max(0.f, hustleNoteT - dt);
      const int td = (in.hit[K_X] ? 1 : 0) - (in.hit[K_Q] ? 1 : 0);
      if (td) {
        hustleTabTo((hustleTab + td + HT_N) % HT_N);
        tick_();
      }
      const int rows = hustleRows();
      if (dy && rows > 0) {
        hustleSel = (hustleSel + dy + rows) % rows;
        tick_();
      }
      if (dx && (hustleTab == HT_LAB || hustleTab == HT_SUPPLY || hustleTab == HT_SELL)) {
        const int m = std::max(1, hustleQtyMax());
        const int nq = std::max(1, std::min(m, hustleQty + dx));
        if (nq != hustleQty) {
          hustleQty = nq;
          tick_();
        }
      }
      if (tap) {
        if (at >= 400 && at < 400 + HT_N) {
          hustleTabTo(at - 400);
          tick_();
        } else if (rows > 0 && at >= 500 && at < 500 + rows) {
          hustleSel = at - 500;
          tick_();
        } else if (at == 600) {
          hustleDo(0);
        } else if (at == 601) {
          hustleDo(1);
        } else if (at == 700) {
          hustleDo(2);
        } else if (at == 701) {
          hustleDo(3);
        } else if (at == 702) {
          hustleDo(4);
        }
      }
      if (ok) {
        hustleDo(2);
        ok = false;
      }
    }
    if (esc || (tap && at == 99) || (page != OPTIONS && ok)) {
      go(HOME);
      tick_(1.3f);
    }
    return NOTHING;
  }
  float valueX = 0;

  // ---- how it looks ----
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static void foot(const std::vector<KeyRow> &r) {
    float x = 60, y = ink.H - 36;
    for (auto &e : r) {
      x += ink.keys(x, y, e.k, 13) + 8;
      ink.text(FN_BODY, 16, x, y, C(Ink::PAPER), e.d, -1, Hud::ol(1.6f));
      x += ink.width(FN_BODY, 16, e.d) + 22;
    }
  }
  void logo(float x, float y, float z, float in) {  // the name of the game
    Ink::Turn r(ink, x, y, -.045f);
    const float w = ink.width(FN_STEN, z, "GRIDLOCK"), a = sat(in * 2);
    ink.spray(x + w + z * .72f, y - z * .02f, z * 1.30f, C(Ink::STOP, a), .35f);
    ink.spray(x + w + z * 1.5f, y + z * .34f, z * .62f, C(Ink::STOP, .9f * a), .8f);
    ink.brush(x - z * .28f, y - z * .60f, w + z * .62f, z * 1.16f, C(Ink::NIGHT, .88f * a), .58f, .99f * smooth(0, .45f, in));
    Ink::Fx f;
    f.ol = z * .052f;
    f.oc = C(Ink::NIGHT);
    f.drop = z * .055f;
    f.wear = z * .011f;
    f.low = C(0xf08c12);
    ink.text(FN_STEN, z, x, y, C(0xffd23e, smooth(.12f, .5f, in)), "GRIDLOCK", -1, f);
    {
      Ink::Turn q(ink, x + w, y, -.09f, lerpM(1.5f, 1, smooth(.4f, .7f, in)));
      Ink::Fx g;
      g.ol = z * .055f;
      g.oc = C(Ink::NIGHT);
      g.drop = z * .05f;
      ink.text(FN_MARK, z * .90f, x + w * 1.03f, y + z * .10f, C(0xffffff, smooth(.4f, .6f, in)), "'02", -1, g);
    }
    float cw = (w + z * .1f) * smooth(.3f, .9f, in);
    ink.checkRow(x - 2, y + z * .60f, std::max(2.f, cw), z * .058f, a);
  }
  void column(float x, float y, float a) {
    Ink::Dim d(ink, a);
    auto it = items();
    const float row=title?50.f:std::min(49.f,(ink.H-y-119.f)/(it.size()-1));
    const float font=std::min(36.f,row*.73f);
    float yy = y;
    for (int i = 0; i < (int)it.size(); i++) {
      const std::string small = note(it[i].second);
      bool on = i == sel && page == HOME, here = i == sel && page != HOME;
      float w = ink.width(FN_STEN, font, it[i].first), in = smooth(.03f * i, .18f + .03f * i, title ? t - .7f : pageT + (page == HOME ? 0 : 9)),
            xx = x - 36 * (1 - in);
      Ink::Dim q(ink, in);
      if (on) {
        ink.brush(xx - 88, yy - row*.5f, w + 186, row, C(Ink::CAB), .13f + i * .17f, .98f);
        ink.text(FN_STEN, font+2, xx, yy, C(Ink::NIGHT), it[i].first);
      } else
        ink.text(FN_STEN, font, xx, yy, C(here ? Ink::CAB : Ink::PAPER, page == HOME || here ? 1 : .55f), it[i].first, -1, Hud::ol(2.6f, Ink::NIGHT, 2));
      if (page == HOME) spots.push_back({x - 26, yy - row*.5f, std::max(290.f,w+60), row, i});
      if (!small.empty()) {
        ink.fit(FN_BODY, 17, xx, yy + row*.5f+13, C(Ink::PAPER, .92f), small, ink.W - x - 20, -1, Hud::ol(2));
        yy += 26;
      }
      yy += row;
    }
  }
  void header(const char *s, float x, float y) {
    Ink::Turn r(ink, x, y, -.03f);
    float w = ink.width(FN_STEN, 58, s);
    ink.brush(x - 96, y - 43, w + 226, 86, C(Ink::CAB), .37f, .98f * smooth(0, .16f, pageT + .06f));
    ink.text(FN_STEN, 58, x, y, C(Ink::NIGHT), s);
  }
  void drawGangs(float x, float y, float w) {
    const float rw = std::min(410.f, w - 44.f);
    const bool hasCrew = gangs.member >= 0;
    ink.text(FN_CAPS, 17, x + 28, y + 40, C(Ink::PAPER), "STREET CREWS", -1, Hud::ol(1.8f));
    std::string who = hasCrew ? std::string("YOU RIDE WITH  ") + GANG_NAME[gangs.member] : "YOU RIDE WITH NOBODY";
    ink.text(FN_TAPE, 14, x + w - 190, y + 40, C(hasCrew ? GANG_COL[gangs.member] : 0xb0aca4), who, 1, Hud::ol(1.5f));
    ink.fit(FN_TAPE, 13, x + 28, y + 66, C(Ink::PAPER, .68f), "CORNERS PAY WHILE YOU RIDE. RIVALS DO NOT FORGIVE.", w - 56, -1, Hud::ol(1.2f));
    float ry = y + 114;
    for (int i = 0; i <= GANG_N; i++) {
      const bool sel = gangSel == i, me = i == gangs.member && i < GANG_N;
      const unsigned col = i < GANG_N ? GANG_COL[i] : 0x9a9a94;
      if (sel) ink.box(x + 16, ry - 21, rw - 32, 38, 7, C(col, .24f));
      if (i < GANG_N) {
        ink.box(x + 28, ry - 16, 15, 15, 3, C(col));
        ink.text(FN_STEN, 23, x + 54, ry, C(Ink::PAPER), GANG_NAME[i], -1, Hud::ol(1.8f));
        std::string st = me ? fmt("YOU  -  %d CORNERS", gangs.countOwned(i)) : fmt("%d CORNERS", gangs.countOwned(i));
        ink.text(FN_TAPE, 12.5f, x + rw - 24, ry, C(me ? col : Ink::PAPER, me ? 1.f : .62f), st, 1, Hud::ol(1.3f));
      } else
        ink.text(FN_STEN, 21, x + 54, ry, C(hasCrew ? Ink::PAPER : 0x77746d), hasCrew ? "LEAVE THIS CREW" : "NO CREW TO LEAVE", -1, Hud::ol(1.6f));
      spots.push_back({x + 16, ry - 21, rw - 32, 38, 300 + i});
      ry += 42;
    }
    const bool leave = gangSel == GANG_N || (gangSel >= 0 && gangSel < GANG_N && gangs.member == gangSel);
    const bool can = leave ? hasCrew : gangSel >= 0 && gangSel < GANG_N;
    const char *label = leave ? (hasCrew ? "LEAVE CREW" : "NO CREW") : hasCrew ? "SWITCH CREW" : "JOIN CREW";
    const unsigned bc = !can ? 0x38383a : leave ? 0x6a2222 : GANG_COL[gangSel];
    ink.box(x + 24, y + 408, 230, 40, 8, C(bc, can ? .94f : .55f));
    ink.fit(FN_STEN, 19, x + 139, y + 434, C(can ? 0xffffff : 0x8a8780), label, 210, 0, Hud::ol(1.8f, Ink::NIGHT, 2));
    spots.push_back({x + 24, y + 406, 230, 44, 320});
    if (w < 700) return;
    const float dx = x + 448, dw = w - 474;
    if (gangSel == GANG_N) {
      ink.text(FN_STEN, 25, dx, y + 104, C(Ink::PAPER), "LEAVE THE CREW", -1, Hud::ol(1.8f));
      const auto d = ink.wrap(FN_BODY, 16, "Your corners stay with the crew. Other crews stop hunting you. The next crew you join will remember the old colours.", dw - 6);
      for (size_t q = 0; q < d.size() && q < 4; q++) ink.fit(FN_BODY, 16, dx, y + 140 + (float)q * 21, C(Ink::PAPER, .86f), d[q], dw - 6);
    } else {
      const int g = gangSel;
      ink.box(dx, y + 94, 15, 15, 3, C(GANG_COL[g]));
      ink.text(FN_STEN, 27, dx + 22, y + 108, C(GANG_COL[g]), GANG_NAME[g], -1, Hud::ol(2));
      ink.text(FN_TAPE, 14, dx, y + 132, C(Ink::PAPER, .8f), GANG_RIDE[g], -1, Hud::ol(1.3f));
      const auto d = ink.wrap(FN_BODY, 16, GANG_DESC[g], dw - 6);
      for (size_t q = 0; q < d.size() && q < 4; q++) ink.fit(FN_BODY, 16, dx, y + 162 + (float)q * 21, C(Ink::PAPER, .9f), d[q], dw - 6);
      float yy = y + 270;
      ink.text(FN_TAPE, 14, dx, yy, C(Ink::PAPER, .82f), fmt("%d / %d corners  -  $%ld every 45s", gangs.countOwned(g), GANG_TURF, gangs.incomeOf(g)), -1, Hud::ol(1.3f));
      yy += 24;
      if (hasCrew) ink.text(FN_TAPE, 14, dx, yy, C(gangs.member == g ? GANG_COL[g] : 0xff5a4a), gangs.member == g ? "YOUR CREW" : "RIVAL OF YOUR CREW", -1, Hud::ol(1.3f));
      else ink.text(FN_TAPE, 14, dx, yy, C(Ink::PAPER, .6f), "NO CREW", -1, Hud::ol(1.3f));
      yy += 30;
      ink.text(FN_CAPS, 12.5f, dx, yy, C(Ink::PAPER, .6f), "CORNERS", -1, Hud::ol(1.2f));
      yy += 20;
      int shown = 0;
      for (int i = 0; i < GANG_TURF && shown < 4; i++)
        if (gangs.turf[i].owner == g) {
          ink.text(FN_TAPE, 13, dx, yy, C(Ink::PAPER, .86f), fmt("%s  -  %s", GANG_TURF_NAME[i], GANG_TURF_KIND[i]), -1, Hud::ol(1.2f));
          yy += 18;
          shown++;
        }
      if (!shown) ink.text(FN_TAPE, 13, dx, yy, C(Ink::PAPER, .6f), "No corners yet.", -1, Hud::ol(1.2f));
      else if (shown < gangs.countOwned(g)) ink.text(FN_TAPE, 13, dx, yy, C(Ink::PAPER, .6f), fmt("and %d more", gangs.countOwned(g) - shown), -1, Hud::ol(1.2f));
      if (gangs.war.on) {
        const Gangs::War &v = gangs.war;
        ink.fit(FN_TAPE, 13, dx, y + 466, C(0xff7a5a), fmt("WAR NOW: %s vs %s for %s", GANG_NAME[v.atk], GANG_NAME[v.def], GANG_TURF_NAME[v.turf]), dw - 6, -1, Hud::ol(1.2f));
      }
    }
  }
  // ---- the HUSTLE board: lab, supply, sales, raids, and the Night Market ----
  int hustleRows() const {
    static const int R[HT_N] = {DRUG_PROD, DRUG_COMP, DRUG_PROD, 0, 0, 0};
    return R[hustleTab];
  }
  void hustleTabTo(int t) {
    hustleTab = (t % HT_N + HT_N) % HT_N;
    hustleSel = 0;
    hustleQty = 1;
    hustleGuidePage = 0;
    hustleNote.clear();
    hustleNoteT = 0;
  }
  int hustleQtyMax() const {
    if (hustleTab == HT_LAB) return DRUG_BATCH_MAX;
    if (hustleTab == HT_SUPPLY) return 10;
    if (hustleTab == HT_SELL) return std::max(1, drugs.st.stock[std::max(0, std::min(DRUG_PROD - 1, hustleSel))]);
    return 1;
  }
  void hustleNoteSet(const std::string &s, float t = 2.8f) {
    hustleNote = s;
    hustleNoteT = t;
  }
  std::string hustleHint() const {
    switch (hustleTab) {
      case HT_LAB:
        if (drugs.st.cookRecipe >= 0)
          return fmt("LAB BUSY  %dx %s  -  %s", drugs.st.cookQty, DRUG_PROD_NAME[drugs.st.cookRecipe], drugs.timeText(drugs.st.cookLeft).c_str());
        return "Set the batch with the stepper. The lab keeps cooking while you are out.";
      case HT_SUPPLY:
        return "A beeper number and a kid on a bike. Components hit your stash, no questions.";
      case HT_SELL: {
        const int r = std::max(0, std::min(DRUG_PROD - 1, hustleSel));
        return fmt("%s - stock %d - $%d each. Buyer pins pay better than walk-ups.", DRUG_PROD_NAME[r], drugs.st.stock[r], drugs.sellPrice(r));
      }
      case HT_RAID:
        return (Gamepad::connected?"Scout a rival stash, drive to the pin, press X, clear the guards and grab the stash.":"Scout a rival stash, drive to the pin, press E, clear the guards and grab the stash.");
      case HT_MARKET:
        return std::string(DRUG_MARKET_ADDR) + "  -  " + drugs.marketWhen();
      case HT_GUIDE:
        return hustleGuidePage == 0 ? "Page 1 of 2  -  where the mats come from, and what they cook into."
                                    : "Page 2 of 2  -  cooking, selling, rank, raids and the Night Market.";
    }
    return "";
  }
  void hustleDo(int a) {
    const int sel = std::max(0, std::min(std::max(1, hustleRows()) - 1, hustleSel));
    if (hustleTab == HT_LAB) {
      if (a == 0) hustleQty = std::max(1, hustleQty - 1);
      else if (a == 1) hustleQty = std::min(DRUG_BATCH_MAX, hustleQty + 1);
      else if (a == 4) hustleQty = std::max(1, drugs.maxBatch(sel));
      else if (a == 2) {
        const bool ok = drugs.startCook(sel, hustleQty);
        hustleNoteSet(drugs.lastMsg);
        snd.play(ok ? SX_TAPE : SX_NOPE, .45f, 0, ok ? 1.25f : .9f);
        if (ok) saves.due = .2f;
      }
      if (a == 0 || a == 1 || a == 4) tick_();
      hustleQty = std::max(1, std::min(DRUG_BATCH_MAX, hustleQty));
    } else if (hustleTab == HT_SUPPLY) {
      if (a == 0) hustleQty = std::max(1, hustleQty - 1);
      else if (a == 1) hustleQty = std::min(10, hustleQty + 1);
      else if (a == 4) hustleQty = 10;
      else if (a == 2) {
        const bool ok = drugs.buyComp(sel, hustleQty);
        hustleNoteSet(drugs.lastMsg);
        snd.play(ok ? SX_CASH : SX_NOPE, .5f, 0, ok ? 1.1f : .9f);
        if (ok) saves.due = .2f;
      }
      if (a == 0 || a == 1 || a == 4) tick_();
      hustleQty = std::max(1, std::min(10, hustleQty));
    } else if (hustleTab == HT_SELL) {
      const int stk = std::max(0, drugs.st.stock[sel]);
      if (a == 0) hustleQty = std::max(1, hustleQty - 1);
      else if (a == 1) hustleQty = std::min(std::max(1, stk), hustleQty + 1);
      else if (a == 4) hustleQty = std::max(1, stk);
      else if (a == 2) {
        const int sold = drugs.sellWalk(sel, std::min(hustleQty, std::max(1, stk)));
        if (sold > 0) {
          snd.play(SX_CASH, .6f, 0, 1.1f);
          saves.due = .2f;
        } else
          snd.play(SX_NOPE, .5f);
        hustleNoteSet(drugs.lastMsg);
      }
      if (a == 0 || a == 1 || a == 4) tick_();
      hustleQty = std::max(1, std::min(std::max(1, stk), hustleQty));
    } else if (hustleTab == HT_RAID) {
      if (a == 2) {
        const bool ok = drugs.scoutRaid();
        hustleNoteSet(drugs.lastMsg);
        snd.play(ok ? SX_TAPE : SX_NOPE, .45f, 0, ok ? 1.2f : .9f);
        if (ok) saves.due = .2f;
      }
    } else if (hustleTab == HT_MARKET) {
      if (drugs.openNow() && drugs.marketHere()) {
        if (a == 2) {
          hustleTabTo(HT_SUPPLY);
          tick_();
        } else if (a == 3) {
          hustleTabTo(HT_SELL);
          tick_();
        }
      } else if (a == 2) {
        if (drugs.canWait()) {
          const bool ok = drugs.waitForMarket();
          if (ok) saves.due = .2f;
          hustleNoteSet(drugs.lastMsg);
          snd.play(ok ? SX_TAPE : SX_NOPE, .45f, 0, ok ? 1.1f : .9f);
        } else {
          hustleNoteSet(drugs.st.rank < 2 ? "The Night Market opens at crime rank 2."
                                           : drugs.openNow() ? "The Night Market is open in Times Square." : "Finish the stash before you lay low.");
          snd.play(SX_NOPE, .5f);
        }
      }
    } else if (hustleTab == HT_GUIDE) {
      if (a == 2) {
        hustleGuidePage ^= 1;
        tick_();
      }
    }
  }
  void drawHustle(float x, float y, float w, float h) {
    static const char *TN[HT_N] = {"LAB", "SUPPLY", "SELL", "RAID", "MARKET", "GUIDE"};
    static const unsigned PC[DRUG_PROD] = {0xffd23e, 0xff7ad0, 0xff5a4a, 0x6aa8ff, 0x9cff6a};
    const float ay = y + h - 78;
    if (hustleTab < 0 || hustleTab >= HT_N) hustleTab = 0;
    const int rows = hustleRows();
    if (rows > 0) hustleSel = std::max(0, std::min(rows - 1, hustleSel));
    if (hustleTab == HT_LAB)
      hustleQty = std::max(1, std::min(DRUG_BATCH_MAX, hustleQty));
    else if (hustleTab == HT_SUPPLY)
      hustleQty = std::max(1, std::min(10, hustleQty));
    else if (hustleTab == HT_SELL)
      hustleQty = std::max(1, std::min(std::max(1, drugs.st.stock[hustleSel]), hustleQty));

    // tabs
    for (int i = 0; i < HT_N; i++) {
      const float tx = x + 28 + i * 94, ty = y + 22;
      const bool on = i == hustleTab;
      ink.box(tx, ty, 88, 38, 9, on ? C(Ink::CAB) : C(0x25232b));
      ink.fit(FN_STEN, 18, tx + 44, ty + 20, on ? C(Ink::NIGHT) : C(Ink::PAPER, .82f), TN[i], 76, 0, Hud::Fx());
      spots.push_back({tx, ty - 2, 88, 42, 400 + i});
    }
    ink.checkRow(x + 22, y + 66, w - 44, 3.0f, .85f);

    // the header strip: cash, rank, XP and nerve
    ink.text(FN_STEN, 22, x + 28, y + 94, C(Ink::CAB), "$" + commas(hero.cash));
    ink.fit(FN_TAPE, 13, x + 160, y + 94, C(Ink::PAPER, .88f), fmt("RANK %d  %s", drugs.st.rank, DRUG_RANK_NAME[drugs.st.rank]), 122);
    const float xx = x + 300, nx = x + w - 28 - 130;
    ink.text(FN_CAPS, 10.5f, xx, y + 84, C(Ink::PAPER, .60f), "XP");
    ink.text(FN_TAPE, 11.5f, xx + 130, y + 84, C(Ink::PAPER, .86f), fmt("%d/%d", drugs.st.xp, drugs.nextXp()), 1);
    Hud::segments(xx, y + 91, 130, 8, drugs.xpFrac(), 8, C(Ink::CAB), C(0x3a3642));
    ink.text(FN_CAPS, 10.5f, nx, y + 84, C(Ink::PAPER, .60f), "NERVE");
    ink.text(FN_TAPE, 11.5f, nx + 130, y + 84, C(Ink::PAPER, .86f), fmt("%d", (int)std::lround(drugs.st.nerve)), 1);
    Hud::segments(nx, y + 91, 130, 8, drugs.st.nerve / DRUG_NERVE_MAX, 8, C(Ink::STOP), C(0x3a3642));

    auto row = [&](float rx, float ry, float rw, bool on, const std::string &nm, const std::string &rt, unsigned col, int id) {
      if (on) ink.box(rx - 8, ry - 21, rw + 16, 38, 7, C(col, .22f));
      ink.box(rx - 8, ry - 9, 4, 18, 2, C(col, .92f));
      ink.fit(FN_STEN, 20, rx + 8, ry, on ? C(Ink::CAB) : C(Ink::PAPER), nm, rw - 112);
      ink.text(FN_TAPE, 13, rx + rw - 6, ry, C(Ink::PAPER, .86f), rt, 1);
      spots.push_back({rx - 8, ry - 21, rw + 16, 38, 500 + id});
    };
    auto btn = [&](float bx, float by, float bw, float bh, const std::string &label, int id, bool on, float fs = 20) {
      ink.box(bx, by, bw, bh, 8, on ? C(Ink::CAB) : C(0x38383a));
      ink.fit(FN_STEN, fs, bx + bw * .5f, by + bh * .5f, on ? C(Ink::NIGHT) : C(0xb0aca4), label, bw - 14, 0, Hud::Fx());
      if (on) spots.push_back({bx, by - 2, bw, bh + 4, id});
    };
    const float dx = x + 448, dw = w - 476;

    if (hustleTab == HT_LAB) {
      const int r = hustleSel;
      ink.text(FN_CAPS, 11.5f, x + 28, y + 130, C(Ink::PAPER, .60f), "RECIPES");
      ink.text(FN_CAPS, 11.5f, dx, y + 130, C(Ink::PAPER, .60f), "BATCH");
      for (int i = 0; i < DRUG_PROD; i++) {
        const bool locked = DRUG_PROD_RANK[i] > drugs.st.rank;
        row(x + 24, y + 164 + i * 42, 370, i == r, DRUG_PROD_NAME[i], locked ? "LOCKED" : fmt("x%d", drugs.st.stock[i]), PC[i], i);
      }
      const bool locked = DRUG_PROD_RANK[r] > drugs.st.rank;
      ink.text(FN_STEN, 26, dx, y + 138, C(Ink::CAB), DRUG_PROD_NAME[r]);
      ink.text(FN_TAPE, 13, x + w - 28, y + 138, C(Ink::PAPER, .86f), fmt("STOCK %d", drugs.st.stock[r]), 1);
      auto dl = ink.wrap(FN_BODY, 15.5f, DRUG_PROD_DESC[r], dw - 6);
      for (size_t i = 0; i < dl.size() && i < 3; i++) ink.fit(FN_BODY, 15.5f, dx, y + 162 + i * 18, C(Ink::PAPER, .86f), dl[i], dw - 6);
      ink.text(FN_CAPS, 11.5f, dx, y + 224, C(Ink::PAPER, .60f), fmt("NEEDS FOR x%d", hustleQty));
      for (int c = 0, k = 0; c < DRUG_COMP; c++) {
        if (DRUG_ING[r][c] <= 0) continue;
        const int need = DRUG_ING[r][c] * hustleQty, have = drugs.st.comp[c];
        ink.fit(FN_TAPE, 13, dx, y + 246 + k * 19, have >= need ? C(0x8ee66a) : C(Ink::STOP),
                fmt("%s  %d/%d", DRUG_COMP_SHORT[c], have, need), dw - 6);
        k++;
      }
      ink.fit(FN_TAPE, 12.5f, dx, y + 324, C(Ink::PAPER, .82f),
              fmt("TIME %s  NERVE %d  XP %d", drugs.timeText(drugs.cookTime(r, hustleQty)).c_str(), DRUG_NERVE_COST[r] * hustleQty, DRUG_XP[r] * hustleQty), dw - 6);
      if (locked)
        ink.fit(FN_CAPS, 12.5f, dx, y + 350, C(Ink::STOP), fmt("LOCKED - RANK %d  %s", DRUG_PROD_RANK[r], DRUG_RANK_NAME[DRUG_PROD_RANK[r]]), dw - 6);
      else if (drugs.st.cookRecipe >= 0) {
        ink.fit(FN_CAPS, 12.5f, dx, y + 350, C(Ink::CAB), fmt("LAB BUSY  %dx %s  -  %s", drugs.st.cookQty, DRUG_PROD_NAME[drugs.st.cookRecipe], drugs.timeText(drugs.st.cookLeft).c_str()), dw - 6);
        ink.box(dx, y + 360, dw, 7, 3, C(0x24222a));
        const float fr = sat(1.f - drugs.st.cookLeft / std::max(.01f, drugs.st.cookTotal));
        ink.box(dx, y + 360, dw * fr, 7, 3, C(Ink::CAB));
      } else if (drugs.maxBatch(r) < hustleQty)
        ink.fit(FN_CAPS, 12.5f, dx, y + 350, C(Ink::STOP), "NOT ENOUGH STOCK OR NERVE", dw - 6);
      else
        ink.fit(FN_CAPS, 12.5f, dx, y + 350, C(0x8ee66a), "READY", dw - 6);
    } else if (hustleTab == HT_SUPPLY) {
      ink.text(FN_CAPS, 11.5f, x + 28, y + 130, C(Ink::PAPER, .60f), "BURNER SUPPLY");
      ink.text(FN_TAPE, 12.5f, x + w - 28, y + 130, C(drugs.marketHere() ? 0x8ee66a : 0xffd23e), drugs.marketHere() ? "NIGHT MARKET RATES" : "DELIVERED TO STASH", 1);
      for (int i = 0; i < DRUG_COMP; i++)
        row(x + 24, y + 164 + i * 42, w - 56, i == hustleSel, DRUG_COMP_NAME[i], fmt("OWN %d   $%d", drugs.st.comp[i], drugs.buyPrice(i)), 0x8ee66a, i);
      const int c = hustleSel;
      auto dl = ink.wrap(FN_BODY, 15.5f, DRUG_COMP_DESC[c], w - 56);
      for (size_t i = 0; i < dl.size() && i < 2; i++) ink.fit(FN_BODY, 15.5f, x + 28, y + 376 + i * 19, C(Ink::PAPER, .82f), dl[i], w - 56);
    } else if (hustleTab == HT_SELL) {
      ink.text(FN_CAPS, 11.5f, x + 28, y + 130, C(Ink::PAPER, .60f), "STOCK TO MOVE");
      ink.text(FN_CAPS, 11.5f, dx, y + 130, C(Ink::PAPER, .60f), "BUYER PINS");
      for (int i = 0; i < DRUG_PROD; i++)
        row(x + 24, y + 164 + i * 42, 370, i == hustleSel, DRUG_PROD_NAME[i], fmt("x%d  $%s", drugs.st.stock[i], commas(drugs.sellPrice(i)).c_str()), PC[i], i);
      int np = 0;
      for (int i = 0; i < DRUG_DEALS; i++) {
        if (!drugs.st.dealOn[i]) continue;
        const float yy = y + 162 + np * 52;
        ink.text(FN_STEN, 18, dx, yy, C(0xffd23e), fmt("%dx %s", drugs.st.dealQty[i], DRUG_PROD_NAME[drugs.st.dealProd[i]]));
        ink.text(FN_TAPE, 13, x + w - 28, yy, C(Ink::CAB), "$" + commas((long)std::lround(drugs.st.dealPay[i])), 1);
        ink.text(FN_TAPE, 12, dx, yy + 21, C(Ink::PAPER, .78f),
                fmt("%s  -  %d:%02d", drugs.turfName(drugs.st.dealTurf[i]), (int)drugs.st.dealLeft[i] / 60, (int)drugs.st.dealLeft[i] % 60));
        np++;
      }
      if (!np) {
        auto dl = ink.wrap(FN_BODY, 15, "No buyers on the line. New pins drop every minute or so.", dw - 4);
        for (size_t i = 0; i < dl.size(); i++) ink.fit(FN_BODY, 15, dx, y + 164 + i * 18, C(Ink::PAPER, .72f), dl[i], dw - 4);
      }
      ink.text(FN_CAPS, 11.5f, dx, y + 286, C(Ink::PAPER, .60f), "STASH");
      if (drugs.st.raidOn) {
        ink.fit(FN_STEN, 17, dx, y + 312, C(Ink::STOP), fmt("%s - %s", GANG_NAME[drugs.st.raidGang], GANG_TURF_NAME[drugs.st.raidTurf]), dw - 4);
        ink.fit(FN_TAPE, 12, dx, y + 334, C(Ink::PAPER, .78f), fmt("$%s + LOOT  -  %d:%02d", commas((long)std::lround(drugs.st.raidCash)).c_str(), (int)drugs.st.raidLeft / 60, (int)drugs.st.raidLeft % 60), dw - 4);
      } else
        ink.fit(FN_BODY, 14.5f, dx, y + 312, C(Ink::PAPER, .66f), "No stash scouted. See RAID.", dw - 4);
    } else if (hustleTab == HT_RAID) {
      ink.text(FN_CAPS, 11.5f, x + 28, y + 130, C(Ink::PAPER, .60f), "STASH RAID");
      if (!drugs.st.raidOn) {
        ink.text(FN_STEN, 28, x + 28, y + 170, C(Ink::PAPER), "NO STASH ON THE BOARD");
        auto dl = ink.wrap(FN_BODY, 16, (Gamepad::connected?"Scout a rival corner, drive to the pin and press X. Clear the guards, then grab the stash. Cash, product and precursors are inside.":"Scout a rival corner, drive to the pin and press E. Clear the guards, then grab the stash. Cash, product and precursors are inside."), w - 80);
        for (size_t i = 0; i < dl.size(); i++) ink.fit(FN_BODY, 16, x + 28, y + 200 + i * 20, C(Ink::PAPER, .84f), dl[i], w - 80);
        ink.fit(FN_TAPE, 13, x + 28, y + 286, C(Ink::PAPER, .66f), fmt("NEXT AUTO-SCOUT  %d:%02d   -   NERVE COST %d", (int)drugs.st.raidT / 60, (int)drugs.st.raidT % 60, DRUG_RAID_NERVE), w - 80);
      } else {
        ink.text(FN_STEN, 28, x + 28, y + 170, C(Ink::STOP), fmt("%s  -  %s", GANG_NAME[drugs.st.raidGang], GANG_TURF_NAME[drugs.st.raidTurf]));
        std::string rew = fmt("$%s", commas((long)std::lround(drugs.st.raidCash)).c_str());
        for (int c = 0; c < DRUG_COMP; c++)
          if (drugs.st.raidComp[c] > 0) rew += fmt(" + %dx %s", drugs.st.raidComp[c], DRUG_COMP_SHORT[c]);
        rew += fmt(" + %dx %s", drugs.st.raidProdQty, DRUG_PROD_NAME[drugs.st.raidProd]);
        auto dl = ink.wrap(FN_BODY, 16, "Reward: " + rew, w - 80);
        for (size_t i = 0; i < dl.size() && i < 2; i++) ink.fit(FN_BODY, 16, x + 28, y + 204 + i * 20, C(Ink::PAPER, .84f), dl[i], w - 80);
        const char *state = drugs.st.raidStage == 0 ? "PIN SET - DRIVE TO THE STASH AND PRESS E"
                            : drugs.st.raidStage == 1 ? "FIGHT - CLEAR THE GUARDS AT THE STASH"
                                                      : "CLEAR - GRAB THE STASH (E AT THE PIN)";
        ink.fit(FN_CAPS, 13, x + 28, y + 262, drugs.st.raidStage == 2 ? C(0x8ee66a) : C(Ink::CAB), state, w - 80);
        ink.fit(FN_TAPE, 13, x + 28, y + 290, C(Ink::PAPER, .68f), fmt("TIME LEFT %d:%02d   -   IF YOU LEAVE, THE RAID IS BLOWN", (int)drugs.st.raidLeft / 60, (int)drugs.st.raidLeft % 60), w - 80);
        if (drugs.st.raidStage == 1)
          ink.fit(FN_TAPE, 13, x + 28, y + 316, C(Ink::STOP), fmt("%d GUARDS STILL STANDING", drugs.raidAlive()), w - 80);
      }
    } else if (hustleTab == HT_MARKET) {
      ink.text(FN_CAPS, 11.5f, x + 28, y + 130, C(Ink::PAPER, .60f), "NIGHT MARKET");
      const bool op = drugs.openNow(), here = op && drugs.marketHere();
      ink.text(FN_STEN, 30, x + 28, y + 170, op ? C(0xffd23e) : C(Ink::PAPER), drugs.marketWhen());
      ink.text(FN_STEN, 20, x + 28, y + 206, C(Ink::PAPER), DRUG_MARKET_NAME);
      ink.fit(FN_TAPE, 13, x + 28, y + 228, C(Ink::PAPER, .72f), DRUG_MARKET_ADDR, w - 80);
      auto dl = ink.wrap(FN_BODY, 16,
                         op ? (here ? "You are at the market. Components are 25% off and product sells for 35% over street right now. Use SUPPLY and SELL."
                                    : (Gamepad::connected?"The market is open in Times Square. Follow the map pin to the Broadway plaza and press X to trade.":"The market is open in Times Square. Follow the map pin to the Broadway plaza and press E to trade."))
                            : "Every third night, when the city stops watching, the Times Square plaza opens for business: raw chemistry at a quarter off, and buyers who pay over the odds.",
                         w - 80);
      for (size_t i = 0; i < dl.size() && i < 4; i++) ink.fit(FN_BODY, 16, x + 28, y + 266 + i * 20, C(Ink::PAPER, .84f), dl[i], w - 80);
      if (drugs.st.rank < 2)
        ink.fit(FN_CAPS, 12.5f, x + 28, y + 360, C(Ink::STOP), "CRIME RANK 2  -  DEALER  -  REQUIRED", w - 80);
      else
        ink.fit(FN_TAPE, 13, x + 28, y + 360, C(Ink::PAPER, .66f), fmt("NEXT MARKET  %s   -   RANK %d", drugs.marketWhen().c_str(), drugs.st.rank), w - 80);
    } else if (hustleTab == HT_GUIDE) {
      const float colw = (w - 56 - 18) * .5f, lx = x + 28, rx = lx + colw + 18;
      auto sect = [&](float cx, float &cy, const char *head, const char *body) {
        ink.text(FN_CAPS, 11.5f, cx, cy, C(Ink::CAB), head);
        cy += 18;
        auto v = ink.wrap(FN_BODY, 14, body, colw - 2);
        for (size_t i = 0; i < v.size(); i++) {
          ink.fit(FN_BODY, 14, cx, cy, C(Ink::PAPER, .84f), v[i], colw - 2);
          cy += 17;
        }
        cy += 9;
      };
      ink.fit(FN_STEN, 22, x + 28, y + 130, C(Ink::PAPER), hustleGuidePage == 0 ? "WHERE THE MATS COME FROM" : "COOK, SELL, RANK & RUN", colw * 1.15f);
      ink.fit(FN_TAPE, 12.5f, x + w - 28, y + 130, C(Ink::PAPER, .62f), fmt("PAGE %d / 2", hustleGuidePage + 1), 90, 1);
      if (hustleGuidePage == 0) {
        float ly = y + 158;
        sect(lx, ly, "SUPPLY", "Buy ION $12, FLUX $6, TAR $14, LUX $10 and GEL $5 from the burner on the SUPPLY tab. Beeper delivery to your stash; at the Night Market in Times Square everything is 25% off.");
        sect(lx, ly, "STASH RAIDS", (Gamepad::connected?"On the RAID tab, scout a rival corner. Drive to the red pin, press X, clear the guards and press X again to grab the stash: cash, product and free mats.":"On the RAID tab, scout a rival corner. Drive to the red pin, press E, clear the guards and press E again to grab the stash: cash, product and free mats."));
        sect(lx, ly, "SELL", "Walk-ups and green buyer pins turn product into cash for more mats. Buyer pins pay more than walk-ups.");
        ink.text(FN_CAPS, 11.5f, rx, y + 132, C(Ink::CAB), "THE MENU");
        float ry = y + 160;
        for (int i = 0; i < DRUG_PROD; i++) {
          ink.text(FN_STEN, 17, rx, ry, C(PC[i]), DRUG_PROD_NAME[i]);
          std::string need;
          for (int c = 0; c < DRUG_COMP; c++)
            if (DRUG_ING[i][c] > 0) need += fmt("%s%d %s", need.empty() ? "" : " + ", DRUG_ING[i][c], DRUG_COMP_SHORT[c]);
          ink.fit(FN_TAPE, 12.5f, rx + 96, ry, C(Ink::PAPER, .86f), need, colw - 152);
          ink.text(FN_TAPE, 12.5f, rx + colw, ry, C(Ink::PAPER, .64f), fmt("R%d", DRUG_PROD_RANK[i]), 1);
          ry += 24;
        }
        ry += 6;
        sect(rx, ry, "NERVE", "Cooking and raids burn nerve. It creeps back on its own; a stash raid costs 8, a batch 1-3 per unit.");
        ink.fit(FN_TAPE, 12.5f, rx, y + 380, C(Ink::PAPER, .64f), "UP TO 10 UNITS A BATCH - ONE BATCH AT A TIME", colw);
      } else {
        float ly = y + 158;
        sect(lx, ly, "LAB", "Pick a recipe, set the amount, COOK. Mats and nerve are spent up front. Only one batch runs at a time; it keeps cooking while you are out. Up to 10 units.");
        sect(lx, ly, "SELL", (Gamepad::connected?"Walk-ups pay base plus rank. Green buyer pins pay better: drive to the pin and press X. Night Market buyers pay 35% over street.":"Walk-ups pay base plus rank. Green buyer pins pay better: drive to the pin and press E. Night Market buyers pay 35% over street."));
        sect(lx, ly, "RANK", "XP comes from cooking, walk-ups, delivered pins and raids. Rank 1 opens HALO and VEIL; rank 2 opens PRISM, the Night Market and better rates.");
        float ry = y + 158;
        sect(rx, ry, "STASH RAID", (Gamepad::connected?"Scout on RAID, drive to the red pin and press X. Clear the guards, then press X to grab the stash. Leave and the raid is blown. Nerve cost 8.":"Scout on RAID, drive to the red pin and press E. Clear the guards, then press E to grab the stash. Leave and the raid is blown. Nerve cost 8."));
        sect(rx, ry, "NIGHT MARKET", (Gamepad::connected?"Every third night, 20:00-04:00, in Times Square at the Broadway plaza. Rank 2 needed. Follow the yellow pin; press X to open the board. SUPPLY and SELL use night rates. The MARKET tab has the clock and a wait button.":"Every third night, 20:00-04:00, in Times Square at the Broadway plaza. Rank 2 needed. Follow the yellow pin; press E to open the board. SUPPLY and SELL use night rates. The MARKET tab has the clock and a wait button."));
        sect(rx, ry, "PINS & KEYS", (Gamepad::connected?"Green marks a buyer, red a stash and yellow the Night Market. LB and RB change tabs. Use the D-pad to select and adjust amounts. A confirms, B goes back and X works the pins.":"Green cash = buyer, red = stash, yellow = Night Market. The footer shows your tab, choose and amount keys; ENTER acts, ESC backs out. In the street, E works the pins."));
      }
    }

    // the guide reads best over the whole panel: the footer's ENTER turns the page
    if (hustleTab == HT_GUIDE) {
      std::string note = hustleNoteT > 0 ? hustleNote : hustleHint();
      ink.fit(FN_TAPE, 13, x + 28, y + h - 16, C(Ink::PAPER, .70f), note, w - 56, -1, Hud::ol(1.2f));
      return;
    }
    // action bar: a quantity stepper and one or two buttons
    const bool qtyTab = hustleTab == HT_LAB || hustleTab == HT_SUPPLY || hustleTab == HT_SELL;
    std::string pLabel = "ACT";
    bool pOn = false;
    if (hustleTab == HT_LAB) {
      pLabel = fmt("COOK x%d", hustleQty);
      pOn = drugs.st.cookRecipe < 0 && DRUG_PROD_RANK[hustleSel] <= drugs.st.rank && drugs.maxBatch(hustleSel) >= hustleQty;
    } else if (hustleTab == HT_SUPPLY) {
      pLabel = fmt("BUY x%d  -  $%s", hustleQty, commas((long)drugs.buyPrice(hustleSel) * hustleQty).c_str());
      pOn = hero.cash >= (long)drugs.buyPrice(hustleSel) * hustleQty;
    } else if (hustleTab == HT_SELL) {
      pLabel = fmt("SELL x%d", hustleQty);
      pOn = drugs.st.stock[hustleSel] > 0;
    } else if (hustleTab == HT_RAID) {
      pLabel = drugs.st.raidOn ? (drugs.st.raidStage == 0 ? "STASH MARKED" : drugs.st.raidStage == 1 ? "FIGHT IN PROGRESS" : "STASH CLEAR") : "SCOUT A STASH";
      pOn = !drugs.st.raidOn;
    } else if (hustleTab == HT_MARKET) {
      const bool op = drugs.openNow(), here = op && drugs.marketHere();
      if (drugs.st.rank < 2) {
        pLabel = "LOCKED";
        pOn = false;
      } else if (op) {
        pLabel = here ? "BUY SUPPLIES" : "MARKET OPEN";
        pOn = here;
      } else {
        pLabel = "WAIT FOR MARKET";
        pOn = drugs.canWait();
      }
    } else if (hustleTab == HT_GUIDE) {
      pLabel = hustleGuidePage == 0 ? "NEXT: COOK & SELL" : "BACK: GET THE MATS";
      pOn = true;
    }
    btn(x + 24, ay, 230, 40, pLabel, 700, pOn, 20);
    if (qtyTab) {
      ink.box(x + 270, ay, 36, 40, 8, C(0x25232b));
      ink.text(FN_STEN, 22, x + 288, ay + 21, C(Ink::PAPER), "-", 0);
      spots.push_back({x + 268, ay - 2, 40, 44, 600});
      ink.box(x + 360, ay, 36, 40, 8, C(0x25232b));
      ink.text(FN_STEN, 22, x + 378, ay + 21, C(Ink::PAPER), "+", 0);
      spots.push_back({x + 358, ay - 2, 40, 44, 601});
      ink.fit(FN_STEN, 22, x + 332, ay + 21, C(Ink::CAB), fmt("x%d", hustleQty), 44, 0);
      ink.fit(FN_TAPE, 12, x + 412, ay + 21, C(Ink::PAPER, .55f), "AMOUNT", std::max(40.f, x + w - 190 - (x + 412)));
      // the same corner: MAX for the stock / amount tabs
      btn(x + w - 176, ay, 152, 40, "MAX", 702, true, 18);
    } else if (hustleTab == HT_MARKET && drugs.openNow() && drugs.marketHere()) {
      btn(x + w - 176, ay, 152, 40, "SELL STOCK", 701, true, 17);
    }
    std::string note = hustleNoteT > 0 ? hustleNote : hustleHint();
    ink.fit(FN_TAPE, 13, x + 28, y + h - 16, C(Ink::PAPER, .70f), note, w - 56, -1, Hud::ol(1.2f));
  }

  void draw(const Snap &s, float dt) {
    const float W_ = ink.W, H = ink.H;
    spots.clear();
    if (page == CHART) {
      chart.big(s, dt);
      return;
    }
    if (title) {
      float a = smooth(0, .8f, t);
      ink.side(0, 0, W_ * .62f, H, C(Ink::NIGHT, .66f * a), C(Ink::NIGHT, 0));
      ink.grad(0, H - 150, W_, 150, C(Ink::NIGHT, 0), C(Ink::NIGHT, .7f * a));
    } else {
      ink.box(0, 0, W_, H, 0, C(Ink::NIGHT, .40f));
      ink.side(0, 0, W_ * .75f, H, C(Ink::NIGHT, .72f), C(Ink::NIGHT, 0));
    }
    const float bx = 392, bw = std::min(W_ - bx - 44, 900.f), by = !title ? 160 : page == OPTIONS ? 186 : 262,
                bh = std::min(H - by - 74, page == OPTIONS ? 78 + OPT_N * OPT_H
                                           : page == STATS ? 404.f
                                                           : 999.f);
    if (title) {
      float z = std::min(142.f, W_ * .105f);
      if (page == HOME) {
        logo(66, 152, z, t * .8f);
        Hud::Fx f = Hud::ol(2);
        f.track = .06f;
        ink.text(FN_CAPS, 19, 70, 152 + z * .60f + 42, C(Ink::PAPER, smooth(.9f, 1.3f, t)), "MIDTOWN MANHATTAN.  ANY SET OF WHEELS.", -1, f);
      } else
        logo(66, 104, z * .72f, 9);
      column(74, page == HOME ? 356 : 300, 1);
    } else {
      header(page == HOME ? under::run.on() ? "ON BREAK" : "PAUSED" : page == KEYS ? "CONTROLS" : page == STATS ? "STATS" : page == GANG ? "GANGS" : page == HUSTLE ? "HUSTLE" : "OPTIONS", 66, 88);
      if(page==HOME)ink.text(FN_CAPS,16,74,151,C(0x75edff),fmt("SAVE SLOT   /   %02d",Campaign::active),-1,Hud::ol(2));
      column(74, 201, 1);
    }
    if (page == HOME) {
      if(Gamepad::connected&&title&&!asked)foot({{"@LS","Navigate"},{"@D-PAD","Choose"},{"@A","Select"}});
      else if(Gamepad::connected)foot({{"@D-PAD","Choose"},{"@A","Select"},{"@B",asked?"Cancel":"Resume"}});
      else foot({{"W S", "Choose"}, {"ENTER", "Select"}, title ? KeyRow{"MOUSE", "Works too"} : KeyRow{"ESC", asked ? "Cancel" : under::run.on() ? "Back to work" : "Back to the street"}});
      if (W_ < 660) return;
      if (under::run.on())
        under::breakCard(W_ - 340, 200, 296);
      else if (!title)
        summary(W_ - 340, 200, 296);
      else {
        Hud::Fx f = Hud::ol(2, 0x101010, 1);
        ink.text(FN_TAPE, 19, W_ - 44, H - 36, C(0xf4f4ee, .8f * smooth(1, 1.5f, t)), "OCT 12 2002", 1, f);
      }
      return;
    }
    Ink::Dim in(ink, smooth(0, .12f, pageT));
    ink.plate(bx, by, bw, bh, .88f, 12);
    if (page == KEYS) keys(bx, by, bw, bh);
    if (page == OPTIONS) options(bx, by, bw);
#ifdef _WIN32
    if (page == OPTIONS && opt == O_MOUSE && !Gamepad::connected) {  // here the counts are the mouse's own, so it can be said in centimetres
      const float inch = 2.54f * 360 / (.022f * speed);
      ink.fit(FN_BODY, 16, bx + 28, by + bh + 20, C(Ink::PAPER, .9f),
              fmt("A full turn takes %.1f cm of desk at 800 DPI, %.1f cm at 1600 DPI.", inch / 800, inch / 1600), bw - 56, -1, Hud::ol(1.6f));
    }
#endif
    if (page == STATS) stats(bx, by, bw);
    if (page == GANG) drawGangs(bx, by, bw);
    if (page == HUSTLE) drawHustle(bx, by, bw, bh);
    const float ex = bx + bw - 96;
    ink.text(FN_BODY, 15, ex + 40, by + 24, C(Ink::PAPER, .8f), "Back");
    ink.key(ex, by + 24, "ESC", 11.5f);
    spots.push_back({ex - 8, by + 6, 84, 36, 99});
    if (page == KEYS)
      foot({{Gamepad::connected?"@LB @RB":"A D", "Other vehicles"}, {"ESC", "Back"}});
    else if (page == OPTIONS)
      foot(slides(opt)&&!Gamepad::connected ? std::vector<KeyRow>{{"W S", "Choose"}, {"A D", "Change"}, {"MOUSE", "Drag, or turn the wheel"}, {"ESC", "Back"}}
                       : std::vector<KeyRow>{{"W S", "Choose"}, {"A D", "Change"}, {"ESC", "Back"}});
    else if (page == GANG)
      foot({{"W S", "Choose"}, {"ENTER", "Join / leave"}, {"ESC", "Back"}});
    else if (page == HUSTLE) {
      if (hustleTab == HT_GUIDE)
        foot({{"Q X", "Tabs"}, {"ENTER", "Next page"}, {"ESC", "Back"}});
      else
        foot({{"Q X", "Tabs"}, {"W S", "Choose"}, {"A D", "Amount"}, {"ENTER", "Act"}, {"ESC", "Back"}});
    }
    else
      foot({{"ESC", "Back"}});
  }
  void keys(float x, float y, float w, float h) {
    const KeySheet &k = keySheet(tab);
    float q = x + 22;
    for (int i = 0; i < GU_N; i++) {
      bool on = i == tab;
      ink.box(q, y + 12, 46, 40, 8, C(on ? Ink::CAB : 0x34313b));
      ink.icon(keySheet(i).icon, q + 23, y + 32, 27, C(on ? Ink::NIGHT : Ink::PAPER));
      spots.push_back({q, y + 10, 50, 44, 100 + i});
      q += 52;
    }
    ink.fit(FN_STEN, 25, q + 14, y + 33, C(Ink::PAPER), Gamepad::connected?std::string("XBOX   /   ")+k.name:k.name, x + w - 122 - q);
    ink.checkRow(x + 22, y + 62, w - 44, 3.6f, .85f);
    float z = 16.5f;
    while (z > 11 && Hud::list(tab, 0, 0, w - 50, h - 92, z, false) > h - 92) z -= .5f;
    Hud::list(tab, x + 26, y + 84, w - 50, h - 92, z);
  }
  void options(float x, float y, float w) {
    static const char *N[] = {"Volume", "Music", "Camera shake", "Flickering lamps", "Invert look", "Mouse speed", "Time of day", "Weather", "Graphics", "Motion blur", "Glow and film grain", "HDR output"};
    static const int I[] = {IC_HORN, IC_RADIO, IC_TAPE, IC_FLAME, IC_CHEV, IC_ARROW, IC_SUN, IC_RAIN, IC_STAR, IC_ARROW, IC_TAPE, IC_MOON};
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "HOW YOU LIKE IT");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    const float vw = 236, vx = x + w - vw - 30;
    valueX = vx + vw * .5f;
    trackX = x + 226;  // the sliders run between the names and the values
    trackW = vx - 20 - trackX;
    for (int i = 0; i < OPT_N; i++) {
      float yy = y + 68 + (i + .5f) * OPT_H;
      bool on = i == opt;
      if (on) ink.box(x + 18, yy - OPT_H * .5f + .5f, w - 36, OPT_H - 1, 8, C(0x34313b));
      ink.icon(I[i], x + 46, yy, 23, C(on ? Ink::CAB : Ink::PAPER));
      ink.text(FN_BODY, 21, x + 74, yy, C(Ink::PAPER), (Gamepad::connected&&i==O_MOUSE)?"Look speed":N[i]);
      ink.box(vx, yy - 14, vw, 28, 6, C(on ? Ink::CAB : 0x24222a));
      if (slides(i)) {
        const float at = trackW * share(i), k = drag == i ? 1.15f : 1;
        ink.box(trackX, yy - 2, trackW, 4, 1.5f, C(Ink::DUST, .35f));
        ink.box(trackX, yy - 2, at, 4, 1.5f, C(Ink::CAB));
        if (i == O_MOUSE) ink.box(trackX + trackW * MouseSpeed::place(MouseSpeed::USUAL) - 1, yy - 7, 2, 14, 1, C(Ink::DUST, .6f));  // the usual speed
        ink.box(trackX + at - 5 * k, yy - 10 * k, 10 * k, 20 * k, 3, C(on ? Ink::PAPER : Ink::DUST));
      }
      ink.text(FN_CAPS, 17, vx + vw * .5f, yy + .5f, C(on ? Ink::NIGHT : Ink::PAPER), optValue(i), 0);
      for (float s : {-1.f, 1.f}) ink.icon(IC_CHEV, vx + vw * .5f + s * (vw * .5f - 15), yy, 12, C(on ? Ink::NIGHT : Ink::DUST), Ink::Fx(), s * PI / 2);
      spots.push_back({x + 18, yy - OPT_H * .5f, w - 36, OPT_H, 200 + i});
    }
  }
  static std::string miles(double m) { return m * 6.2137e-4 < 10 ? fmt("%.2f mi", m * 6.2137e-4) : fmt("%.1f mi", m * 6.2137e-4); }
  std::vector<std::pair<const char *, std::string>> figures() const {
    const Tally &q = tally;
    int sec = (int)q.secs;
    return {{"Time on the street", sec >= 3600 ? fmt("%d:%02d:%02d", sec / 3600, sec / 60 % 60, sec % 60) : fmt("%d:%02d", sec / 60, sec % 60)},
            {"Cash", "$" + commas(hero.cash)},
            {"Money made", "$" + commas(q.earned)},
            {"Best combo", commas(sk8.best)},
            {"Biggest jump", fmt("%.1f s", q.air)},
            {"Top speed", fmt("%.0f mph", q.top)},
            {"Rides taken", fmt("%d", q.stolen)},
            {"Crashes", fmt("%d", q.crashes)},
            {"Wrecks", fmt("%d", q.wrecks)},
            {"Busted", fmt("%d", q.busts)},
            {"Wiped out", fmt("%d", q.wipes)},
            {"Trick score", commas(sk8.score)}};
  }
  void summary(float x, float y, float w) {
    auto f = figures();
    const int pick[] = {0, 1, 3, 4, 6, 7};
    float h = 58 + 6 * 29.f;
    ink.plate(x, y - 28, w, h, .80f, 10);
    ink.text(FN_STEN, 20, x + 18, y - 6, C(Ink::CAB), "SO FAR");
    ink.checkRow(x + 16, y + 10, w - 32, 3, .8f);
    for (int i = 0; i < 6; i++) {
      float yy = y + 34 + i * 29;
      ink.text(FN_BODY, 17, x + 18, yy, C(Ink::PAPER), f[pick[i]].first);
      ink.text(FN_STEN, 20, x + w - 18, yy, C(0xffffff), f[pick[i]].second, 1);
    }
    if (!gDash.task.empty()) {
      auto l = Hud::set(18, gDash.task, w - 60);
      float yy = y - 28 + h + 12, hh = 16 + l.size() * 22.f;
      ink.plate(x, yy, w, hh, .80f, 7);
      ink.stripes(x, yy, 9, hh, 0, 11, C(Ink::CAB), C(Ink::NIGHT));
      for (size_t i = 0; i < l.size(); i++) Hud::lay(l[i], x + 24, yy + 19 + i * 22, 18, C(Ink::PAPER));
    }
  }
  void stats(float x, float y, float w) {
    auto f = figures();
    ink.text(FN_STEN, 25, x + 28, y + 32, C(Ink::CAB), "THE STORY SO FAR");
    ink.checkRow(x + 22, y + 56, w - 44, 3.6f, .85f);
    float cw = (w - 56) / 2;
    for (size_t i = 0; i < f.size(); i++) {
      float xx = x + 28 + (i % 2) * cw, yy = y + 92 + (i / 2) * 37;
      ink.fit(FN_BODY, 18, xx, yy, C(Ink::PAPER), f[i].first, cw * .56f);
      ink.text(FN_STEN, 24, xx + cw - 26, yy, C(0xffffff), f[i].second, 1);
      ink.box(xx, yy + 17, cw - 26, 1.2f, 0, C(Ink::DUST, .35f));
    }
    float yy = y + 92 + 6 * 37 + 18;
    double all = 1;
    for (double q : tally.way) all += q;
    static const char *N[4] = {"On foot", "On the board", "At the wheel", "On two wheels"};
    static const unsigned K[4] = {0x86c8ff, Ink::GO, Ink::CAB, 0xff7a4a};
    static const int I[4] = {IC_WALK, IC_BOARD, IC_CAR, IC_MOTO};
    float xx = x + 28, bw = w - 56;
    ink.box(xx, yy, bw, 12, 6, C(0x34313b));
    for (int i = 0; i < 4; i++) {
      float q = (float)(tally.way[i] / all) * bw;
      if (q > 1) ink.box(xx, yy, q, 12, 3, C(K[i]));
      xx += q;
    }
    float qw = bw / 4;
    for (int i = 0; i < 4; i++) {
      float px = x + 28 + i * qw;
      ink.icon(I[i], px + 11, yy + 40, 22, C(K[i]));
      ink.fit(FN_BODY, 15, px + 28, yy + 32, C(Ink::PAPER, .85f), N[i], qw - 34);
      ink.text(FN_STEN, 18, px + 28, yy + 50, C(0xffffff), miles(tally.way[i]));
    }
  }

  // ---- the end of the story: names, numbers and what is left, rolling past on the right while the game goes on ----
  void credits(float t) {
    struct Row {
      int kind;
      std::string a, b;
    };
    std::vector<Row> l;
    auto big = [&](const char *s) { l.push_back({0, s, ""}); };
    auto row = [&](const std::string &a, const std::string &b) { l.push_back({1, a, b}); };
    auto one = [&](const char *s) { l.push_back({2, s, ""}); };
    auto gap = [&] { l.push_back({3, "", ""}); };
    big("THE BLOCK STAYS");
    one("Four parking spaces. One half pipe.");
    one("No bulldozers.");
    gap();
    big("WITH");
    row("Dex", "as the driver");
    row("Mina", "was right");
    row("Murray", "cried nine times");
    row("Mo", "still short two guys");
    row("Lorraine", "adopted a ferry");
    row("Vic Lazlo", "is editing. Do not call");
    row("Bea, Dot & Fay", "banned from bridge");
    row("Chip", "is learning to push");
    row("Preston Lott", "is looking for a space");
    gap();
    big("THE BILL");
    auto f = figures();
    for (int i : {0, 2, 4, 5, 6, 7, 8, 9, 10, 3}) row(f[i].first, f[i].second);
    gap();
    big("STILL OUT THERE");
    auto left = [&](const char *n, int a, int b) { row(n, a >= b ? "all of them!" : fmt("%d of %d", a, b)); };
    left("Lost tapes", places.tapes, TAPE_N);
    left("Stunt jumps", places.jumps, JUMP_N);
    left("Skate spots", __builtin_popcount(missions.beaten), SPOT_N);
    left("Street races", __builtin_popcount(missions.raced), RACE_N);
    left("Murray's Motors", missions.bought, STOCK_N);
    if (!missions.wanted.empty()) left("Adoption list", LIST_N - (int)missions.wanted.size(), LIST_N);
    gap();
    one("No quarters were harmed.");
    one("Several were spent.");
    gap();
    big("THANK YOU FOR PLAYING");
    one("The city is yours now.");
    one("Somebody has to skate it.");
    const float w = 390, x = ink.W - w - 26, y0 = 168, y1 = ink.H - 250;
    float y = y1 + 20 - t * 40, a = sat(t * .8f), end = y;
    for (auto &r : l) end += r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28;
    a *= sat((end - y0) / 60);
    if (a <= 0) {
      missions.roll = -1;
      return;
    }
    ink.plate(x, y0 - 10, w, y1 - y0 + 20, .62f * a, 9);
    for (auto &r : l) {
      float h = r.kind == 0 ? 46 : r.kind == 3 ? 34 : 28, m = y + h * .5f, k = a * sat((m - y0 - 8) / 34) * sat((y1 - 8 - m) / 34);
      y += h;
      if (k <= .01f || r.kind == 3) continue;
      if (r.kind == 0)
        ink.fit(FN_STEN, 29, x + w * .5f, m, C(Ink::CAB, k), r.a, w - 40, 0);
      else if (r.kind == 2)
        ink.fit(FN_BODY, 18, x + w * .5f, m, C(Ink::PAPER, k), r.a, w - 40, 0);
      else {
        ink.text(FN_BODY, 17, x + 22, m, C(Ink::PAPER, .8f * k), r.a);
        ink.fit(FN_STEN, 18, x + w - 22, m, C(0xffffff, k), r.b, w - 60 - ink.width(FN_BODY, 17, r.a), 1);
      }
    }
  }

  // The picture that stands while the city is being put up; k: how much of it is done. The name is where the title will have it.
  void loading(float k, GLuint fb, int pw, int ph) {
    Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);
    ink.begin(fb, pw, ph);
    if (saves.held.arrival == 1) {
      transitScreen(1,transitCity(),.12f+.88f*sat(k));
      ink.flush();
      return;
    }
    const float z = std::min(142.f, ink.W * .105f);
    ink.box(0, 0, ink.W, ink.H, 0, C(0x14131a), C(0x2a2430));
    ink.box(0, ink.H - 86, ink.W, 86, 0, C(0x0d0c11));
    logo(66, 152, z, 1);
    Hud::Fx f;
    f.track = .06f;
    ink.text(FN_CAPS, 19, 70, ink.H - 112, C(Ink::PAPER),
             k < .55f   ? "MIXING PAINT"
             : k < .76f ? "POURING ASPHALT"
             : k < .92f ? "WAXING CARS"
                        : "WAKING EVERYBODY UP",
             -1, f);
    const int n = 24;
    const float w = (ink.W - 140) / n;
    for (int i = 0; i < n; i++) {
      const float a = sat(k * n - i);
      ink.box(70 + i * w, ink.H - 50, w * .56f, 14, 2, C(Ink::CAB, .16f + .84f * a));
    }
    ink.flush();  // the dashes of a road
  }

  // ---- everything flat, once per frame ----
  void paint(bool play, bool tape, const Snap &s, const View &v, float dt, GLuint fb, int pw, int ph) {
    ink.begin(fb, pw, ph);
    if (play) {
      ui.begin(pw, ph);
      player.sight(v);
      ui.flush(fb, pw, ph);
      hud.live(sk8, s, v, dt);
      hud.take(20, ink.H - 206, 184, 206);
      Ink::Dim d(ink, (hero.dead || hero.busted ? sat(1 - hero.deadT * 2.5f) : 1.f) * (1 - hud.sceneA));
      chart.radar(s, v, dt, 28 + 84, ink.H - 28 - 84, 84, ink.dim);
    }
    if (play && places.dark() > 0) ink.box(0, 0, ink.W, ink.H, 0, Ink::C(0x000000, places.dark()));
    if (play && missions.roll > 5 && !missions.talking()) credits(missions.roll - 5);
    if (play) {
      saves.mark();
      hud.ending();
    }
    if (tape) hud.tape(replay, dt);
    if (!play && !tape) draw(s, dt);
    if (play || tape) meter.paint();
    transitHUD(play);
    ink.flush();
  }
};
static Front front;
// ---- between the running game and the file ------------------------------------
// take() reads everything SaveData knows out of the modules, apply() puts it back: he stands outside home, healthy and unknown to the police, and the phone is
// about to ring. What a job was in the middle of is not kept.
void Saves::keep(SaveData &d) const {
  d.music = snd.music;
  d.shake = front.shake;
  d.volume = front.volume;
  d.flicker = front.flicker;
  d.invert = front.invert;
  d.gain = front.gain;
  d.mouse = front.speed;
  d.sky = front.sky;
  d.graphics = R.quality;
  d.hdr = R.allowHDR;
  d.streaks = R.streaks;
  d.film = R.film;
  d.mute = ears.mute;
  d.view[0] = cam.mode;
  d.view[1] = mcam.mode;
}
void Saves::options() const {
  const SaveData &d = held;
  snd.music = d.music;
  front.shake = d.shake;
  front.volume = d.volume;
  front.flicker = d.flicker;
  front.invert = d.invert;
  front.gain = d.gain;
  front.speed = d.mouse;
  front.sky = d.sky;
  R.quality = d.graphics;
  R.allowHDR = d.hdr;
  R.streaks = d.streaks;
  R.film = d.film;
  ears.mute = d.mute;
  cam.mode = d.view[0];
  mcam.mode = d.view[1];
  front.startHour = d.hour;
  hud.seeded = false;
}
void Saves::anew() {
  resetDamage({});
  if (front.startHour == held.hour) front.startHour = SaveData().hour;
  gangs.reset(-1, GANG_TURF_INIT);
  drugs.reset();
  start(false);
}
std::array<long, 10> Saves::marks() const {
  long w = 0;
  for (int k : missions.wanted) w |= 1L << k;
  w += (long)(under::career.arms * 4099 + under::career.shifts * 131 + under::career.best * 17);
  for (int l : under::career.level) w += l * 7;
  return {(long)missions.done,
          missions.bought,
          (long)missions.owns.size(),
          (long)missions.beaten,
          (long)missions.raced,
          (long)(missions.best * 100),
          w,
          places.tapes,
          places.jumps,
          places.spent};
}
SaveData Saves::take() const {
  SaveData d;
  if (ours) d.otherCity = held.otherCity;
  keep(d);
  const Missions &M = missions;
  const Tally &q = front.tally;
  d.jobs = M.done;
  d.cash = std::min(CASH_LIMIT, under::takeaway());  // what he has earned below and not yet carried upstairs is his too when he stops for the day
  d.weapon = hero.weapon;
  d.armor = hero.armor;
  d.guns = 0;
  for (int i = 0; i < WP_N; i++) {
    d.guns |= (uint64_t)hero.has[i] << i;
    d.ammo[i] = hero.ammo[i];
  }
  // Weapons unavailable in one era stay in inventory, including spare ammunition.
  if (ours) {
    for (int i = WP_N; i < SaveData::ARSENAL; ++i) {
      d.guns |= held.guns & (1ull << i);
      d.ammo[i] = held.ammo[i];
    }
    if (held.weapon >= WP_N && d.weapon == WP_FISTS) d.weapon = held.weapon;
  }
  d.skyNow[0] = gEnv.rain;
  d.skyNow[1] = gEnv.wet;
  d.skyNow[2] = gEnv.fog;
  d.warClock[0] = std::max(0.f, gangs.warT);
  d.warClock[1] = std::max(0.f, gangs.incomeT);
  if (gangs.war.on) {
    d.conflict[0] = gangs.war.atk;
    d.conflict[1] = gangs.war.def;
    d.conflict[2] = gangs.war.turf;
    d.warClock[2] = gangs.war.t;
    d.warClock[3] = gangs.war.limit;
    d.roster.saved = true;
    for (int s = 0; s < 2; ++s) for (int j = 0; j < gangs.war.n[s]; ++j) {
      const auto &r = gangs.war.side[s][j];
      if (!gangs.alive(r)) continue;
      const Actor &n = police.a[r.who - NPC_N];
      d.roster.hp[s*8+j] = n.hp;
      d.roster.arm[s*8+j] = n.weapon;
    }
    for (const Squad &m : police.u) {
      if (m.on && !m.law && m.task == Squad::DEPLOY && m.zone == gangs.war.turf &&
          m.side >= 0 && m.side <= 1 && m.gang == d.conflict[m.side])
        d.roster.backup[m.side] = m.crew;
    }
  }
  transitStoreHunt(d);
  d.rides = M.owns;
  d.pick = (int)M.pick;
  d.bought = M.bought;
  d.gone = M.giftGone;
  d.asked = M.pitched;
  for (int k : M.wanted) d.list |= 1ull << k;
  d.races = M.raced;
  d.spots = M.beaten;
  d.lap = M.best;
  for (int i = 0; i < TAPE_N; i++) d.tapes |= (uint64_t)places.tape[i] << i;
  for (int i = 0; i < JUMP_N; i++) d.jumps |= (uint64_t)places.jump[i] << i;
  d.score = sk8.score;
  d.combo = sk8.best;
  d.skated = sk8.spots;
  d.ruins = W.hurt;
  d.hour = replay.on && hour >= 0 ? hour : gEnv.hour;
  d.secs = q.secs;
  std::copy(q.way, q.way + 4, d.way);
  d.earned = q.earned;
  d.stolen = q.stolen;
  d.crashes = q.crashes;
  d.wrecks = q.wrecks;
  d.busts = q.busts;
  d.wipes = q.wipes;
  d.night = under::career;
  d.gang = gangs.member;
  for (int i = 0; i < GANG_TURF; i++) d.gangTurf[i] = gangs.turf[i].owner;
  d.drug = drugs.st;
  d.air = q.air;
  d.top = q.top;
  for (int i = 0; i < Hud::L_N; i++) {
    d.known |= (uint64_t)hud.book[i].done << i;
    d.told[i] = hud.book[i].told;
  }
  d.coach[0] = hud.hint;
  d.coach[1] = (int)hud.did;
  d.coach[2] = (int)std::min(99.f, hud.prompts);
  d.pinned = gDash.pinOn;
  d.pin[0] = gDash.pin.x;
  d.pin[1] = gDash.pin.z;
  d.mend();
  return d;
}
void Saves::apply(const SaveData &d) {
  Missions &M = missions;
  if (hero.mode == PM_ENTER) player.stopEnter();
  if (hero.veh >= 0) {
    cars.v[hero.veh].driver = DR_NONE;
    cars.v[hero.veh].in = VehCtl();
  }
  M.clean();
  M.cur = -1;
  M.story = M.rerun = M.face = M.fresh = M.enter = false;
  M.after = nullptr;
  M.failed = M.save.m = -1;
  M.failT = M.restT = 0;
  M.call.clear();
  M.callT = 2.5f;
  M.awake = 0;
  M.roll = -1;
  M.dawn = 24;
  for (auto &a : M.act) a.on = false;
  for (auto &a : M.host) a.on = false;
  M.race = Race();
  M.done = M.told = (uint32_t)d.jobs;
  M.bought = d.bought;
  M.pitched = d.asked;
  M.raced = (uint32_t)d.races;
  M.beaten = (uint32_t)d.spots;
  M.best = d.lap;
  M.wanted.clear();
  for (auto &q : LIST)
    if (d.list >> q.kind & 1) M.wanted.push_back(q.kind);
  if (M.gift.i >= 0 && cars.v[M.gift.i].on && cars.v[M.gift.i].gen == M.gift.gen) cars.remove(M.gift.i);
  M.gift = Missions::Slot();
  M.owns = d.rides;
  M.pick = d.rides.empty() ? 0 : (size_t)d.pick;
  M.garage = d.rides.empty() ? (int)VK_SPORT : d.rides[M.pick].first;
  M.garageCol = d.rides.empty() ? GARAGE_BLUE : d.rides[M.pick].second;
  M.giftGone = d.gone && d.rides.empty();
  places.tapes = places.jumps = places.rage = 0;
  for (int i = 0; i < TAPE_N; i++) places.tapes += places.tape[i] = d.tapes >> i & 1;
  for (int i = 0; i < JUMP_N; i++) places.jumps += places.jump[i] = d.jumps >> i & 1;
  for (float &b : places.back) b = 0;
  places.coins.clear();
  places.spray = places.fly = -1;
  places.dipT = places.landT = -1;
  places.dipDo = nullptr;
  places.freebie = places.camOn = places.wasUp = false;
  places.rageT = 0;
  places.rageSum = 0;
  police.clear();
  hero.dead = hero.busted = false;
  hero.deadT = hero.heat = hero.aim = 0;
  hero.hp = hero.stamina = 1;
  hero.cash = d.cash;
  hero.armor = d.armor;
  hero.weapon = d.weapon < WP_N ? d.weapon : WP_FISTS;
  for (int i = 0; i < WP_N; i++) {
    hero.has[i] = d.guns >> i & 1;
    hero.ammo[i] = d.ammo[i];
  }
  sk8.cb = Combo();
  sk8.score = d.score;
  sk8.best = d.combo;
  sk8.spots = d.skated;
  sk8.recent.clear();
  resetDamage(d.ruins);
  // The first launcher comes loaded. An owned, empty tube must wait
  // for another pickup before it can reload.
  player.loaded = !hero.has[WP_RPG] || hero.ammo[WP_RPG] > 0;
  player.loadT = -1;
  gEnv.hour = d.hour;
  Tally &q = front.tally;
  q = Tally();
  q.secs = d.secs;
  std::copy(d.way, d.way + 4, q.way);
  q.earned = d.earned;
  q.cashWas = d.cash;
  q.stolen = d.stolen;
  q.crashes = d.crashes;
  q.wrecks = d.wrecks;
  q.busts = d.busts;
  q.wipes = d.wipes;
  under::career = d.night;
  under::job = under::Job();  // whatever he had taken belongs to the evening that is gone, and costs no star
  q.air = d.air;
  q.top = d.top;
  gDash.big.clear();
  gDash.line.clear();
  gDash.bigT = gDash.lineT = gDash.tipT = 0;
  gDash.pinOn = d.pinned;
  gDash.pin = {d.pin[0], 0, d.pin[1]};
  for (int i = 0; i < Hud::L_N; i++) {
    hud.book[i].done = d.known >> i & 1;
    hud.book[i].told = d.told[i];
    hud.book[i].at = -999;
  }
  hud.lesson = -1;
  hud.hint = d.coach[0];
  hud.did = (unsigned)d.coach[1];
  hud.prompts = d.coach[2];
  hud.hintT = hud.hintDone = 0;
  hud.cash = hud.cashFrom = (double)d.cash;
  hud.gain = 0;
  hud.shown = (double)d.score;
  hud.weapWas = hero.weapon;
  hud.starsWas = 0;
  hud.seeded = false;
  const vec3 p = d.arrival == 1 ? transitPoint() + vec3{0, 0, -1.2f} : SAFE.p + yawDir(SAFE.yaw) * 2.6f;
  W.stream(p, {0, 0, 0}, true);
  player.fadeT = 0;
  player.toFoot(Player::freeNear(onLand(p), p.y + .5f), d.arrival == 1 ? PI*.5f : 0.f);
  gangs.reset(d.gang, d.gangTurf);
  drugs.load(d.drug);
  if (d.skyNow[0] >= 0 && d.skyNow[1] >= 0 && d.skyNow[2] >= 0) {
    gEnv.rain = d.skyNow[0];
    gEnv.wet = d.skyNow[1];
    gEnv.fog = d.skyNow[2];
  }
  gangs.warT = d.warClock[0];
  gangs.incomeT = d.warClock[1];
  const int a = d.conflict[0], b = d.conflict[1], k = d.conflict[2];
  // Rebuild fighters in this world's pools. Never restore actor or vehicle handles.
  if (a >= 0 && a < GANG_N && b >= 0 && b < GANG_N && a != b &&
      k >= 0 && k < GANG_TURF && gangs.turf[k].owner == b && d.warClock[3] > 0) {
    gangs.ensure();
    gangs.startWar(a,b,k,d.roster.saved ? &d.roster : nullptr);
    if (gangs.war.on) {
      gangs.war.t = d.warClock[2];
      gangs.war.limit = d.warClock[3];
    }
  }
  transitRecallHunt(d);
  player.board = true;
  mcam.yaw = cam.yaw = hero.yaw;
}
