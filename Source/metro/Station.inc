// ---- stations ------------------------------------------------------------------
// Built by code: tiled walls, columns, ceilings, lamps and everything that stands about. Whatever is tiled is a panel of cells that come off one by one and show
// the mortar, the bricks and the hole behind. The meshes are kept in slabs of 4.8 m, and only a damaged slab is made again.
namespace under {
static int stClamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
enum Theme { TH_WHITE, TH_VAULT, TH_FLOOD, TH_WORKS, TH_DARK, TH_GRAND, TH_N };
struct StationArt {
  const char *name, *mosaic;
  int theme;
  unsigned main_, trim, field, steel;
};
// In the order of the flow's list of stops
static const StationArt stationArt[] = {
    {"Lowmarket","LOWMARKET",TH_GRAND, 0x123f86, 0x29ecff, 0x566284, 0x212d54},
    {"Silk Steps","SILK STEPS",TH_WHITE, 0x8e2257, 0xffad4c, 0x73607c, 0x362140},
    {"Blackwater","BLACKWATER",TH_FLOOD, 0x10607f, 0x13ffca, 0x436979, 0x132c42},
    {"Rustline","RUSTLINE",TH_WORKS, 0x9c3040, 0xff893c, 0x686080, 0x303556},
    {"Cinderfields","CINDERFIELDS",TH_WORKS, 0x4630a1, 0x6efff9, 0x6e658d, 0x252153},
    {"The Span","THE SPAN",TH_VAULT, 0x531b61, 0xf72498, 0x3e395a, 0x201735},
    {"The Current","THE CURRENT",TH_FLOOD, 0x13417b, 0xffd36a, 0x62779b, 0x152a54},
    {"Greenhollow","GREENHOLLOW",TH_WHITE, 0x9f244f, 0xff558c, 0x746582, 0x28224c},
    {"Glassworks","GLASSWORKS",TH_VAULT, 0x582b96, 0x56ffe7, 0x6b598a, 0x241e4a},
    {"Afterglow","AFTERGLOW",TH_DARK, 0x8c3d21, 0x4dfbff, 0x675977, 0x332852},
    {"Lantern Row","LANTERN ROW",TH_GRAND, 0x28545b, 0x62ffad, 0x414c69, 0x151c37},
    {"The Exchange","THE EXCHANGE",TH_VAULT, 0x234b93, 0x39ddff, 0x556c86, 0x192542},
    {"Spire Core","SPIRE CORE",TH_GRAND, 0x272881, 0xf981ea, 0x766996, 0x2f234a},
    {"The Stacks","THE STACKS",TH_DARK, 0x007681, 0x6ffff4, 0x546886, 0x252145},
    {"Nest Court","NEST COURT",TH_WHITE, 0x8d1d64, 0x55deff, 0x755b83, 0x322850},
    {"Drowned Quarter","DROWNED QUARTER",TH_FLOOD, 0x4727aa, 0xff6738, 0x65628b, 0x29234a},
    {"Last Ferry","LAST FERRY",TH_FLOOD, 0x632332, 0xff4e62, 0x41384d, 0x262036}};
static const int STATIONS = sizeof stationArt / sizeof *stationArt;
namespace stn {  // everything of its own; what the others may call is handed out at the end

// ---- what is painted: mosaics, posters, scrawl. Goes into the sign atlas when the game starts ----
static vec4 upName[STATIONS], upFrieze[TH_N], upSign[STATIONS], upPoster[12], upScrawl[14], upTape, upTactile, upSoda, upSnack, upExit, upDanger, upWet, upPhone, upBooth,
    upFront, upTrack[2], upGrime[3], upBlood[3], upMap;
static void tesserae(Paint &p, float s, uint32_t seed, unsigned grout) {  // breaks a picture up into little stones
  Rng r(seed);
  for (float y = 0; y < p.h; y += s)
    for (float x = 0; x < p.w; x += s) {
      const float k = r.f();
      p.fill(k < .5f ? 0x000000 : 0xffffff, x, y, s, s, fabsf(k - .5f) * .42f);
    }
  for (float x = 0; x < p.w; x += s) p.fill(grout, x, 0, 1.1f, p.h, .62f);
  for (float y = 0; y < p.h; y += s) p.fill(grout, 0, y, p.w, 1.1f, .62f);
}
static void grimeOver(Paint &p, uint32_t seed, float k) {  // dirt that has run down
  Rng r(seed);
  for (int i = 0; i < (int)(p.w * k * .12f); i++) {
    const float x = r.r(0, p.w), w = r.r(1, 6), h = r.r(.1f, .7f) * p.h;
    p.fill(r.chance(.7f) ? 0x1c1610 : 0x5a3a1c, x, p.h - h, w, h, r.r(.03f, .13f));
  }
}
void stationPaint(Atlas &A) {
  for (int i = 0; i < STATIONS; i++)
    upName[i] = A.add(480, 160, [&](Paint &p) {
      const StationArt &a = stationArt[i];
      p.all(0x070b22);
      p.fill(a.main_,0,0,480,112);
      p.fill(a.trim,0,0,12,160);
      p.fill(a.trim,0,108,480,4);
      p.text("HALCYON   /   LOOP",F_HELV,22,32,136,a.trim,315,-1);
      p.text(a.mosaic,F_COND,66,34,54,0xeafcff,424,-1);
      for(int k=0;k<8;++k) p.fill(a.trim,352+13*k,128,6,16,(k+i)%3?.85f:.28f);
      for(int k=0;k<160;k+=5) p.fill(0x020416,0,k,480,1,.25f);











    });
  for (int i = 0; i < STATIONS; i++)
    upSign[i] = A.add(330, 84, [&](Paint &p) {
      p.all(0x070b20);
      p.fill(stationArt[i].trim,0,77,330,7);
      p.disc(stationArt[i].trim,45,38,27);
      p.text("9",F_IMPACT,40,45,38,0x101031);
      p.text(stationArt[i].name,F_HELV,44,86,38,0xeafaff,230,-1);



    });
  for (int t = 0; t < TH_N; t++)
    upFrieze[t] = A.add(384, 128, [&](Paint &p) {
      const StationArt &a = stationArt[t == TH_WHITE ? 0 : t == TH_GRAND ? 1 : t == TH_FLOOD ? 2 : t == TH_WORKS ? 3 : t == TH_VAULT ? 4 : 5];
      p.all(a.field);
      p.fill(a.main_, 0, 0, 384, 24);
      p.fill(a.main_, 0, 104, 384, 24);
      p.fill(a.trim, 0, 24, 384, 8);
      p.fill(a.trim, 0, 96, 384, 8);
      if (t == TH_WHITE || t == TH_DARK)  // a Greek key
        for (int i = 0; i < 6; i++) {
          const float x = i * 64.f;
          p.fill(a.main_, x, 40, 8, 48);
          p.fill(a.main_, x, 80, 48, 8);
          p.fill(a.main_, x + 40, 48, 8, 32);
          p.fill(a.main_, x + 24, 48, 16, 8);
          p.fill(a.trim, x + 24, 56, 8, 8);
          p.fill(a.main_, x, 40, 64, 0);
        }
      else if (t == TH_VAULT || t == TH_WORKS)  // diamonds
        for (int i = 0; i < 6; i++) {
          const float x = 32 + i * 64.f;
          p.poly(a.main_, {{x - 28, 64}, {x, 92}, {x + 28, 64}, {x, 36}});
          p.poly(a.trim, {{x - 14, 64}, {x, 78}, {x + 14, 64}, {x, 50}});
        }
      else  // waves, or a garland
        for (int i = 0; i < 6; i++) {
          const float x = 32 + i * 64.f;
          p.ring(a.main_, x, 60, 22, 8);
          p.fill(a.field, x - 32, 34, 64, 18);
          p.disc(a.trim, x, 60, 8);
          p.fill(a.main_, x - 32, 40, 64, 6);
        }
      tesserae(p, 8, 7 + t, 0x3a342a);
      grimeOver(p, 30 + t, 1);
    });
  struct Ad {
    unsigned bg, fg, hot;
    const char *big, *mid, *foot;
    int font, pic;
  };
  static const Ad ad[12] = {{0x173a88, 0xf6ffff, 0x33fdf7, "VOLT ICE", "CHARGE BY THE SIP", "COLD AT 03 AM", 0, 0},
       {0x190d3c, 0x36faff, 0xff478f, "RETINA X", "YOUR EYES ARE OUT OF DATE", "FREE INSTALL", 1, 1},
       {0x942059, 0xfffccb, 0x79ffff, "SKIN LAB", "SECOND SKIN IN SIX MINUTES", "LEVEL 02", 2, 2},
       {0x0d1e40, 0xb5ff44, 0xff4c76, "GHOST CALL", "HER CHIP STILL ANSWERS", "MIDNIGHT SHOW", 0, 3},
       {0x173a88, 0xf6ffff, 0x33fdf7, "BITTEN?", "MEMORY INSURANCE", "NO PULSE, NO FEE", 1, 4},
       {0x190d3c, 0x36faff, 0xff478f, "ECHO CLUB", "SLEEP IS A BUG", "DOORS AT 02", 2, 5},
       {0x942059, 0xfffccb, 0x79ffff, "LEARN ROBOTICS", "REPAIR YOUR OWN HANDS", "NIGHT CLASSES", 0, 6},
       {0x0d1e40, 0xb5ff44, 0xff4c76, "NUTRI-8", "ONE CUBE A DAY", "EIGHT FLAVOURS", 1, 7},
       {0x173a88, 0xf6ffff, 0x33fdf7, "SIGNAL LOST", "STAY BEHIND THE LINE", "NIGHTLINE 09", 2, 8},
       {0x190d3c, 0x36faff, 0xff478f, "DREAM RENTAL", "TAKE A NIGHT OFF", "NO REFUNDS", 0, 9},
       {0x942059, 0xfffccb, 0x79ffff, "CLONE CO.", "SAME FACE, FRESH START", "WALK IN TODAY", 1, 10},
       {0x0d1e40, 0xb5ff44, 0xff4c76, "AFTERLIFE", "ONE LAST DANCE", "LIVE AT THE ARC", 2, 11}};
  static const char *face[] = {F_COND, F_FUTURA, F_IMPACT, F_ROCK, F_BRUSH, F_COPPER};
  for (int i = 0; i < 12; i++)
    upPoster[i] = A.add(240, 320, [&](Paint &p) {
      const Ad &a = ad[i];
      p.all(a.bg);
      const float x = 120, y = 150;
      switch (a.pic) {
        case 0:  // a glass of nothing
          p.poly(0xcfe8f8, {{88, 90}, {152, 90}, {164, 220}, {76, 220}}, .75f);
          p.disc(0xffffff, 104, 150, 6), p.disc(0xffffff, 130, 180, 5), p.disc(0xffffff, 120, 120, 4), p.disc(a.hot, 158, 226, 16);
          break;
        case 1:
          p.fill(0x6a727a, 72, 84, 96, 140), p.fill(0xa8c090, 82, 122, 76, 92), p.disc(0x303840, 120, 102, 10);
          for (int k = 0; k < 4; k++) p.fill(0x30402a, 90, 196 - k * 16.f, 30 + k * 11.f, 5);
          break;
        case 2:
          p.disc(0x9aa078, x, y, 54, 66), p.disc(0x20201c, 100, 164, 9), p.disc(0x20201c, 142, 164, 9), p.disc(0xc21d1d, 140, 118, 9), p.disc(0x7a8058, 88, 128, 7);
          p.fill(0x20201c, 100, 112, 34, 5), p.fill(0xffffff, 84, 70, 72, 14);
          break;
        case 3:
          p.fill(0xb8b0a0, 70, 90, 100, 26), p.disc(0xd8d0c0, 78, 128, 20), p.disc(0xd8d0c0, 162, 128, 20), p.fill(0xd8d0c0, 78, 124, 84, 18);
          p.line(0xd8301f, 120, 90, 60, 40, 4), p.disc(0xf0f0f0, 106, 200, 8), p.disc(0xf0f0f0, 136, 200, 8), p.disc(0x000000, 107, 199, 4), p.disc(0x000000, 135, 199, 4);
          break;
        case 4:
          p.disc(0xe8b890, 96, y, 34, 40), p.disc(0xe8b890, 150, 142, 30, 36), p.fill(0x1a1a22, 62, 84, 120, 34), p.disc(0x2a1a10, 96, 184, 34, 16), p.disc(0x8a5a20, 150, 172, 32, 15);
          for (int k = 0; k < 5; k++) p.disc(0x5a0a0a, 176 + (k % 3) * 9.f, 214 + k * 5.f, 4, 6);
          break;
        case 5:
          p.fill(0xd0d4d8, 66, 92, 108, 108), p.disc(0x303338, x, 150, 36), p.disc(0xd0d4d8, x, 150, 12), p.fill(a.hot, 78, 96, 40, 8);
          break;
        case 6:
          p.fill(0x202024, 60, 104, 120, 70), p.disc(0xf0f0f0, 92, 140, 17), p.disc(0xf0f0f0, 148, 140, 17), p.fill(0x605848, 104, 128, 32, 24), p.line(a.hot, 60, 90, 180, 210, 6);
          break;
        case 7:
          p.poly(0xd8301f, {{74, 86}, {166, 86}, {172, 220}, {68, 220}});
          p.ring(0xf5c518, 104, 160, 18, 9), p.ring(0xf5c518, 138, 142, 18, 9), p.ring(0xf5c518, 118, 118, 16, 8);
          break;
        case 8:
          p.disc(0xe0b090, x, 140, 16, 40), p.disc(0x101010, 112, 108, 5, 7), p.disc(0x101010, 128, 108, 5, 7);
          for (int k = 0; k < 3; k++) p.line(0x7aa040, 70 + k * 50.f, 190, 82 + k * 50.f, 236, 6);
          break;
        case 9:
          p.fill(0xf4f0e4, 40, 96, 160, 36), p.fill(0x8aa0c8, 40, 120, 160, 18), p.disc(0xe8c8a0, 66, 146, 17), p.fill(0x6a80b0, 84, 132, 112, 22);
          p.text("Z", F_IMPACT, 40, 110, 196, a.hot), p.text("Z", F_IMPACT, 26, 140, 216, a.hot);
          break;
        case 10:
          p.ring(0xc88a40, x, 166, 30, 22), p.fill(0xf0f0ea, 76, 82, 88, 50), p.fill(0x9098a0, 70, 76, 100, 14);
          for (int k = 0; k < 3; k++) p.fill(0x404048, 84, 98 + k * 10.f, 60, 3);
          break;
        default:
          p.disc(0xf5c518, x, 150, 74), p.poly(0x5a1a6a, {{100, 84}, {118, 150}, {96, 196}, {126, 178}, {160, 200}, {138, 150}, {150, 90}, {126, 126}}), p.disc(0x5a1a6a, 122, 208, 13);
      }
      p.text(a.big, face[a.font], 42, x, 276, a.fg, 222);
      p.text(a.mid, F_HELV, 21, x, 56, a.hot, 222);
      p.text(a.foot, F_HELV, 14, x, 26, a.fg, 220);
      p.frame(0xd8d4c8, 1, 3);
      Rng r(i + 5);
      if (i % 3 == 0) {  // somebody has been at it
        p.line(0x101010, 60, 180 + r.r(-9, 9), 180, 150, 5);
        p.text("DEAD", F_MARK, 34, r.r(80, 160), r.r(180, 240), 0x101010, 200, 0, 0, 0, r.r(-.4f, .4f));
      }
      if (i % 4 == 1) p.poly(0xcfc8b4, {{240, 320}, {240, 250}, {214, 268}, {196, 296}, {170, 320}});
      grimeOver(p, 60 + i, 1.4f);
      for (int k = 0; k < 9; k++) p.fill(0xffffff, r.r(0, 230), r.r(0, 320), r.r(4, 40), 1.4f, .35f);
    });
  static const char *said[14] = {"FARE $1.50 - BITING FREE", "DON'T TAKE THE LOCAL", "STILL FASTER THAN THE BUS", "MY LANDLORD LIVES DOWN HERE", "AIM HIGH, SAVE YOUR SHELLS", "THIRD RAIL STILL WORKS",
                                 "MARCY OWES ME $80", "NO TRAINS? NO PROBLEM", "NEED A LAWYER? TOO LATE", "THEY EAT TOURISTS FIRST", "ZOMBIES DON'T TIP", "FREE SOFA - TRACK 3", "RENT CONTROLLED SINCE 1978",
                                 "IT WAS JUST A SIGNAL DELAY"};
  for (int i = 0; i < 14; i++)
    upScrawl[i] = A.add(480, 96, [&](Paint &p) {
      static const unsigned c[] = {0x101014, 0x8a1010, 0x1a3a9a, 0x101014, 0xd8d8d0, 0x9a1414, 0x0f5a2a};
      p.text(said[i], F_MARK, 60, 240, 54, c[i % 7], 462, 0, 0, 0, i % 2 ? .035f : -.03f);
      Rng r(i + 400);
      for (int k = 0; k < 7; k++) p.fill(c[i % 7], r.r(20, 460), 6, 2.5f, r.r(10, 44));
    });
  upTape = A.add(1000, 24, [](Paint &p) {
    p.all(0xf0c414);
    for (int i = 0; i < 3; i++) p.text("POLICE LINE   DO NOT CROSS", F_HELV, 17, 170 + i * 333.f, 12, 0x101010, 320);
  });
  upTactile = A.add(128, 128, [](Paint &p) {
    p.all(0x186f94);
    for (int j = 0; j < 8; j++)
      for (int i = 0; i < 8; i++) {
        const float x = 8 + i * 16.f, y = 8 + j * 16.f;
        p.disc(0x112569, x + 1, y - 1.5f, 5.4f), p.disc(0x279cd3, x, y, 5), p.disc(0x49f6ff, x - 1.2f, y + 1.4f, 2.4f);
      }
    p.frame(0x4a3a14, 0, 2);
    grimeOver(p, 3, 3);
  });
  upSoda = A.add(200, 390, [](Paint &p) {
    p.all(0xef0e5a);
    p.fill(0xf4f0e4, 0, 120, 200, 200);
    p.text("VOLT", F_BRUSH, 84, 100, 232, 0xef0e5a, 180, 0, 0xffffff, 3);
    p.text("ICE COLD", F_FUTURA, 26, 100, 160, 0x1f2c8a, 180);
    p.text("ENJOY WHILE YOU CAN", F_HELV, 15, 100, 350, 0xffffff, 184);
    for (int i = 0; i < 5; i++) p.fill(0xd8dcde, 160, 88 - i * 15.f, 26, 10);
    p.fill(0x1a1a1a, 24, 18, 110, 46);
    p.fill(0x1a1a1a, 156, 84, 0, 0);
  });
  upSnack = A.add(200, 390, [](Paint &p) {
    p.all(0x202430);
    p.fill(0x0c0e14, 12, 70, 140, 306);
    static const unsigned c[] = {0xd8301f, 0x37e9ff, 0x1f7a3c, 0xe5186f, 0x2f8fd0, 0xf28a30, 0xf4f0e4};
    for (int j = 0; j < 6; j++) {
      p.fill(0x8a8e92, 12, 84 + j * 48.f, 140, 4);
      for (int i = 0; i < 5; i++)
        if ((i * 7 + j * 5) % 6) p.fill(c[(i * 3 + j) % 7], 18 + i * 27.f, 88 + j * 48.f, 21, 32), p.fill(0xffffff, 20 + i * 27.f, 100 + j * 48.f, 17, 6, .7f);
    }
    p.text("SNAX", F_IMPACT, 40, 176, 220, 0x37e9ff, 200, 0, 0, 0, PI / 2);
    p.fill(0x0c0e14, 20, 14, 130, 40);
    p.fill(0x60ff90, 160, 110, 32, 14);
  });
  upExit = A.add(230, 84, [](Paint &p) {
    p.all(0x9a1410);
    p.text("EXIT", F_HELV, 58, 90, 42, 0xffffff, 150);
    p.poly(0xffffff, {{178, 18}, {178, 46}, {164, 46}, {190, 72}, {216, 46}, {202, 46}, {202, 18}});
  });
  upDanger = A.add(230, 84, [](Paint &p) {
    p.all(0xf4f0e4);
    p.fill(0xc21d1d, 0, 50, 230, 34);
    p.text("DANGER", F_IMPACT, 30, 115, 67, 0xffffff, 200);
    p.text("LIVE RAIL * NO BATHROOM", F_HELV, 15, 115, 25, 0x101010, 210);
    p.frame(0x101010, 1, 3);
  });
  upWet = A.add(120, 84, [](Paint &p) {
    p.all(0x37e9ff);
    p.text("WET", F_IMPACT, 34, 60, 58, 0x101010);
    p.text("PROBABLY WATER", F_HELV, 13, 60, 24, 0x101010, 112);
  });
  upPhone = A.add(130, 180, [](Paint &p) {
    p.all(0x23262c);
    p.fill(0x1f5fae, 0, 144, 130, 36);
    p.text("PHONE", F_HELV, 26, 65, 162, 0xffffff, 120);
    p.fill(0xb8bcc0, 44, 20, 74, 116);
    for (int j = 0; j < 4; j++)
      for (int i = 0; i < 3; i++) p.fill(0x40444a, 54 + i * 20.f, 36 + j * 16.f, 14, 11);
    p.fill(0x101214, 54, 106, 54, 20);
    p.text("25c", F_HELV, 14, 81, 116, 0x90e090);
  });
  upBooth = A.add(420, 70, [](Paint &p) {
    p.all(0x2a3f2e);
    p.text("RIDE ID", F_COPPER, 44, 130, 35, 0x25ffff, 230);
    p.text("$1.50  LIVING RIDERS ONLY", F_HELV, 17, 330, 35, 0xf4f0e4, 160);
    p.frame(0xc8a050, 2, 3);
  });
  upFront = A.add(170, 230, [](Paint &p) {
    p.all(0xe4e0d2);
    p.text("DISTRICT FEED", F_COPPER, 18, 85, 212, 0x141414, 160);
    p.fill(0x141414, 6, 200, 158, 2);
    p.text("DEAD TIRED", F_IMPACT, 40, 85, 172, 0x141414, 158);
    p.text("RIDERS BLAME WEEKEND SERVICE", F_HELV, 10, 85, 146, 0x141414, 156);
    p.fill(0x605c54, 8, 74, 90, 62), p.disc(0xa8a498, 50, 104, 18, 22);
    for (int i = 0; i < 13; i++) p.fill(0x8a867c, 104, 130 - i * 9.f, 56, 3), i > 6 ? p.fill(0x8a867c, 8, 130 - i * 9.f, 88, 3) : void();
  });
  for (int k = 0; k < 2; k++)
    upTrack[k] = A.add(330, 84, [k](Paint &p) {
      p.all(0x121212);
      p.fill(0xf4f4f0, 0, 72, 330, 3);
      p.disc(k ? 0x3a8a3c : 0xc21d1d, 40, 36, 26);
      p.text(k ? "6" : "1", F_HELV, 38, 40, 36, 0xffffff);
      p.text(k ? "To the Needle" : "To the sea", F_HELV, 26, 78, 48, 0xf4f4f0, 240, -1);
      p.text(k ? "not on your life" : "late nights: never", F_HELV, 15, 78, 18, 0xf4f4f0, 240, -1);
      grimeOver(p, 71 + k, .8f);
    });
  for (int k = 0; k < 3; k++)
    upGrime[k] = A.add(300, 300, [k](Paint &p) {  // seepage: rust and lime that ran down from a joint
      Rng r(k + 900);
      for (int i = 0; i < 46; i++) {
        const float x = 150 + (r.f() + r.f() + r.f() - 1.5f) * 95, h = r.r(60, 296), w = r.r(3, 11);
        for (int s = 0; s < 6; s++) p.fill(i % 5 == 0 ? 0xb8ac90 : i % 3 ? 0x2a1c10 : 0x6a3a18, x + r.r(-1, 1), 300 - h * (s + 1) / 6, w * (1 - s * .1f), h / 6 + 1, .34f - .04f * s);
      }
    });
  for (int k = 0; k < 3; k++)
    upBlood[k] = A.add(300, 300, [k](Paint &p) {
      Rng r(k + 700);
      if (k == 2) {  // a hand that slid down
        for (int f = 0; f < 5; f++) {
          const float x = 96 + f * 24.f, t = 210 + (f == 0 ? -34.f : f == 4 ? -14.f : f == 2 ? 14.f : 6.f);
          p.disc(0x5a0606, x, t, 9, 26);
          for (int s = 0; s < 9; s++) p.fill(0x5a0606, x - 7 + r.r(-1, 1), t - 30 - s * 20.f, 13 - s, 21, .8f - s * .08f);
        }
        p.disc(0x5a0606, 142, 160, 42, 34);
        return;
      }
      const float cx = 150, cy = k ? 190.f : 150.f;
      for (int i = 0; i < 26; i++) p.disc(0x5e0808, cx + (r.f() + r.f() - 1) * 70, cy + (r.f() + r.f() - 1) * 60, r.r(8, 34), r.r(8, 30), .9f);
      for (int i = 0; i < 90; i++) {
        const float a = r.r(0, TAU), d = r.r(50, 145), s = r.r(1, 7) * (1.2f - d / 150);
        p.disc(0x5e0808, cx + cosf(a) * d, cy + sinf(a) * d, s + 1);
      }
      if (k)
        for (int i = 0; i < 12; i++) p.fill(0x5e0808, r.r(90, 210), 10 + r.r(0, 60), r.r(2, 5), 160, .85f);
    });
  upMap = A.add(240, 300, [](Paint &p) {
    p.all(0xe8e2cc);
    p.fill(0x9cc4d8, 0, 0, 60, 300), p.fill(0x9cc4d8, 190, 0, 24, 300);
    static const unsigned c[] = {0xc21d1d, 0x1f5fae, 0x3a8a3c, 0xf28a30, 0x7a3a9a};
    for (int i = 0; i < 5; i++) {
      p.line(c[i], 78 + i * 22.f, 14, 82 + i * 20.f, 190, 6), p.line(c[i], 82 + i * 20.f, 190, 70 + i * 34.f, 286, 6);
      for (int k = 0; k < 6; k++) p.disc(0xffffff, 79 + i * 21.6f, 26 + k * 28.f, 3.4f);
    }
    p.text("YOU ARE HERE", F_HELV, 17, 118, 150, 0xc21d1d, 140, 0, 0xffffff, 4);
    p.text("SORRY", F_HELV, 14, 118, 132, 0xc21d1d, 140, 0, 0xffffff, 4);
    p.frame(0x202020, 1, 4);
  });
}

// ---- meshes that are made again while playing ----
static void stSend(GpuMesh &g, const Mesh &m) {  // cook() without the coarser levels and the search for walls: a tenth of the time
  static Cooked o;
  static std::vector<uint8_t> fam;
  const size_t nt = m.i.size() / 3;
  o.v.resize(m.v.size());
  o.i.resize(nt * 3);
  o.ch.clear();
  o.wall.clear();
  fam.resize(nt);
  for (size_t k = 0; k < m.v.size(); k++) {
    const Vtx &a = m.v[k];
    auto q = [](float f) { return (uint32_t)((int)lrintf(clampf(f, -1, 1) * 511) & 1023); };
    GVtx &w = o.v[k];
    w.p = a.p;
    w.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    w.uv = a.uv;
    memcpy(w.c, a.c, 4);
    memcpy(w.m, a.m, 4);
  }
  uint32_t n[FM_N] = {}, at[FM_N] = {};
  for (size_t t = 0; t < nt; t++) n[fam[t] = famOf(m.v[m.i[t * 3]].m[0])]++;
  for (int f = 1; f < FM_N; f++) at[f] = at[f - 1] + n[f - 1];
  vec3 lo[FM_N], hi[FM_N];
  for (int f = 0; f < FM_N; f++) lo[f] = {1e9f, 1e9f, 1e9f}, hi[f] = {-1e9f, -1e9f, -1e9f};
  o.lo = {1e9f, 1e9f, 1e9f};
  o.hi = {-1e9f, -1e9f, -1e9f};
  uint32_t to[FM_N];
  for (int f = 0; f < FM_N; f++) to[f] = at[f];
  for (size_t t = 0; t < nt; t++) {
    const uint32_t *w = &m.i[t * 3], f = fam[t], k = to[f]++ * 3;
    const Vtx &a = m.v[w[0]], &b = m.v[w[1]], &c = m.v[w[2]];
    const bool rev = dot(cross(b.p - a.p, c.p - a.p), a.n + b.n + c.n) < 0;
    o.i[k] = w[rev ? 2 : 0], o.i[k + 1] = w[1], o.i[k + 2] = w[rev ? 0 : 2];
    for (vec3 p : {a.p, b.p, c.p})
      lo[f] = {std::min(lo[f].x, p.x), std::min(lo[f].y, p.y), std::min(lo[f].z, p.z)}, hi[f] = {std::max(hi[f].x, p.x), std::max(hi[f].y, p.y), std::max(hi[f].z, p.z)};
  }
  for (int f = 0; f < FM_N; f++) {
    if (!n[f]) continue;
    Chunk c{};
    c.c = (lo[f] + hi[f]) * .5f;
    c.h = (hi[f] - lo[f]) * .5f;
    c.fam = (Fam)f;
    for (int l = 0; l < LODS; l++) c.first[l] = at[f] * 3, c.n[l] = n[f] * 3;
    o.ch.push_back(c);
    o.lo = {std::min(lo[f].x, o.lo.x), std::min(lo[f].y, o.lo.y), std::min(lo[f].z, o.lo.z)};
    o.hi = {std::max(hi[f].x, o.hi.x), std::max(hi[f].y, o.hi.y), std::max(hi[f].z, o.hi.z)};
  }
  g.commit(o);
}

// ---- panels ----
enum Look : uint8_t { LK_WALL, LK_FAR, LK_CEIL, LK_FLOOR, LK_PILLAR };
enum Cell : uint8_t { CE_OK, CE_CRACK, CE_BED, CE_CORE, CE_HOLE, CE_GONE };  // whole; cracked; the tile is off; the mortar too; a hole with iron in it; open right through
struct Panel {
  vec3 o, u, v, n;  // lower left corner of its face, then along, up and out of the wall. Bent ones: o is the middle of the circle, v and n as they are at the crown
  float tw = .15f, th = .075f, R = 0, a0 = 0;  // size of a cell; R > 0: a vault of that radius, which starts at angle a0
  int nu = 32, nv = 57, at = 0, slab = 0, lost = 0, skip = 0;  // at: first cell; skip: rows at the bottom that are not there
  Look look = LK_WALL;
  bool bond = true;
  vec3 pos(float x, float y, float d) const {
    if (R <= 0) return o + u * x + v * y + n * d;
    const float a = a0 + y / R;
    return o + u * x + (v * sinf(a) - n * cosf(a)) * (R - d);
  }
  vec3 out(float y) const {
    if (R <= 0) return n;
    const float a = a0 + y / R;
    return n * cosf(a) - v * sinf(a);
  }
  // Where p is on it: along, up, and how far in front
  bool find(vec3 p, float &x, float &y, float &d) const {
    const vec3 e = p - o;
    x = dot(e, u);
    if (R <= 0)
      y = dot(e, v), d = dot(e, n);
    else {
      const float s = dot(e, v), c = -dot(e, n);
      y = (atan2f(s, c) - a0) * R;
      d = R - sqrtf(s * s + c * c);
    }
    return x > -.02f && x < nu * tw + .02f && y >= skip * th - .02f && y < nv * th + .02f;
  }
};
struct Pic {  // a picture on a panel: lies over the tiles or stands for them, and goes with them
  int panel, c0, r0, c1, r1;  // in half cells and rows
  vec4 uv;
  bool over;
  float emis;
  vec3 tint;
};
struct Slab {
  GpuMesh g;
  std::vector<int> panel;
  bool dirty = true;
  float since = 0;
};
static std::vector<Panel> panels;
static std::vector<Pic> pics;
static std::vector<Slab> slabs;
static std::vector<uint8_t> cells;
static StationArt art;
static bool vaulted, stReady = false;
static int stId = 0;
static float crownY = CEIL_Y;
static const float SLAB = 4.8f;
static const int SLABS = 20;
static const float HALL_Z = -11, HALL_H = 2.7f, STAIR_Z = -18, STAIR_H = 4.2f;
static int HALL0 = 4, HALL1 = 5;  // the fare hall lies behind these two slabs, another pair in another station; the stairs are not always in its middle
static float HALL_X0 = -28.8f, HALL_X1 = -19.2f, STAIR_X0 = -25.8f, STAIR_X1 = -22.2f;
static void hallAt(int slab, float aside) {
  HALL0 = slab, HALL1 = slab + 1;
  HALL_X0 = -PLAT_X + SLAB * HALL0, HALL_X1 = HALL_X0 + SLAB * 2;
  STAIR_X0 = HALL_X0 + 3 + aside, STAIR_X1 = STAIR_X0 + 3.6f;
}

static float ceilAt(float z) {
  if (!vaulted || z > EDGE_Z || z < BACK_Z) return CEIL_Y;
  const float up = crownY - 3.15f, half = (EDGE_Z - BACK_Z) * .5f, R = (half * half + up * up) / (2 * up), q = z - (EDGE_Z + BACK_Z) * .5f;
  return crownY - R + sqrtf(R * R - q * q);
}
// What the tile of row r, column c (in half cells) looks like. The same number is the same finish.
static int tileLook(const Panel &p, int r, int h) {
  const int c = p.bond && (r & 1) ? (h + 1) / 2 : h / 2;
  switch (p.look) {
    case LK_WALL: {
      const float y = r * p.th;
      if (y < .30f) return 1;
      if (r == 4 || r == 33 || r == 42) return 2;
      const bool side = c < 2 || c >= p.nu - (p.bond && (r & 1) ? 1 : 2);
      if (side && y < 3.2f) return r % 8 == 3 ? 2 : 3;
      return 0;
    }
    case LK_FAR: {
      const float y = r * p.th + BED_Y;
      if (y < .22f) return 4;
      if (r == 18 || r == 45 || r == 56) return 2;
      if ((c < 2 || c >= p.nu - 2) && y < 3.2f) return 3;
      return 0;
    }
    case LK_CEIL:
      if (vaulted) return h < 2 || h >= p.nu * 2 - 2 ? 6 : (c + r) % 7 == 0 ? 7 : 5;
      return 8;
    case LK_FLOOR:
      return r < 2 ? 10 : r == 2 ? 11 : 9;
    case LK_PILLAR:
      if (r < 5) return 1;
      if (r == 5 || r == 30 || r == 36) return 2;
      return r > 30 && r < 36 ? 3 : r > 36 ? 0 : 0;
  }
  return 0;
}
static Finish lookOf(int k) {
  const vec3 grime = art.theme == TH_DARK ? vec3{.62f, .60f, .55f} : art.theme == TH_FLOOD ? vec3{.80f, .86f, .82f} : vec3{1, 1, 1};
  switch (k) {
    case 1: return S(art.theme == TH_GRAND ? 0x3a2420 : 0x4a4640, M_STONE, .4f, 0, .4f);
    case 2: return S(rgb(art.trim) * grime, M_TILE, .22f, 0, 0);
    case 3: return S(rgb(art.main_) * grime, M_TILE, .2f, 0, 0);
    case 4: return S(0x6a655a, M_CONCRETE, .85f, 0, .8f);
    case 5: return S(rgb(art.field) * vec3{.94f, .92f, .88f}, M_TILE, .28f, 0, .75f);
    case 6: return S(rgb(art.main_) * grime, M_TILE, .25f, 0, .25f);
    case 7: return S(rgb(art.trim) * grime, M_TILE, .28f, 0, .75f);
    case 8: return S(art.theme == TH_DARK ? 0x373751 : art.theme == TH_FLOOD ? 0x3e536d : 0x515e76, M_CONCRETE, .85f, 0, art.theme == TH_FLOOD ? .9f : .45f);
    case 9: return S(art.theme == TH_GRAND ? 0x424a69 : art.theme == TH_DARK ? 0x24243a : 0x353c54, M_TERRAZZO, art.theme == TH_FLOOD ? .12f : .21f, 0, .6f);
    case 10: return S(0x25c1cf, M_TERRAZZO, .6f);
    case 11: return S(0x13182f, M_TERRAZZO, .5f, 0, .7f);
    default: return S(rgb(art.field) * grime, M_TILE, .2f, 0, 0);
  }
}
static vec3 shardCol(int k) { return k == 1 ? vec3{.24f, .22f, .2f} : k == 2 || k == 7 ? rgb(art.trim) : k == 3 || k == 6 ? rgb(art.main_) : k == 8 || k == 4 ? vec3{.6f, .57f, .5f} : k == 9 || k == 11 ? vec3{.46f, .44f, .4f} : k == 10 ? rgb(0xc79a1c) : rgb(art.field); }
static float cellDepth(int s) { return s <= CE_CRACK ? 0 : s == CE_BED ? -.013f : s == CE_CORE ? -.062f : -.30f; }
static int ownerOf(const Panel &p, int r, int h) { return p.at + r * (p.nu + 1) + (p.bond && (r & 1) ? (h + 1) / 2 : h / 2); }

static void panelMesh(Mesh &m, const Panel &p, int id) {
  MB b(&m);
  const int W = p.nu * 2;
  const float hw = p.tw * .5f;
  static std::vector<uint8_t> g, pic;  // half cells: state, and whether a picture stands for the tiles
  g.assign((size_t)W * p.nv, CE_OK);
  pic.assign((size_t)W * p.nv, 0);
  static std::vector<uint8_t> hurt;
  hurt.assign(p.nv, 0);
  bool any = false;
  for (int r = p.skip; r < p.nv; r++)
    for (int h = 0; h < W; h++) {
      const uint8_t s = cells[ownerOf(p, r, h)];
      g[r * W + h] = s;
      if (s) hurt[r] = 1, any = true;
    }
  for (const Pic &q : pics)
    if (q.panel == id && !q.over)
      for (int r = q.r0; r < q.r1; r++)
        for (int h = q.c0; h < q.c1; h++) pic[r * W + h] = 1;
  // The shader's pattern has its own size for each kind of tile: stretch it to the cells
  const float su = p.look == LK_CEIL ? (vaulted ? 1.0f : 1.f) * .305f / p.tw : p.look == LK_FLOOR ? 1 : .1524f / p.tw, sv = p.look == LK_CEIL ? .305f / p.th : p.look == LK_FLOOR ? 1 : .0762f / p.th;
  const vec2 uv0{p.look == LK_FLOOR ? p.o.x : id % 7 * W * hw * su, 0};  // a floor is one piece from end to end, or its stains stop dead at every seam
  auto face = [&](float x0, float x1, float y0, float y1, float d, const vec4 *uv = nullptr) {
    const vec3 n0 = p.out(y0), n1 = p.out(y1);
    const vec4 t = uv ? *uv : vec4{uv0.x + x0 * su, y0 * sv, uv0.x + x1 * su, y1 * sv};
    const uint32_t i = b.vert(p.pos(x0, y0, d), n0, {t.x, t.y});
    b.vert(p.pos(x1, y0, d), n0, {t.z, t.y});
    b.vert(p.pos(x1, y1, d), n1, {t.z, t.w});
    b.vert(p.pos(x0, y1, d), n1, {t.x, t.w});
    b.tri(i, i + 1, i + 2);
    b.tri(i, i + 2, i + 3);
  };
  static std::vector<uint8_t> lk;
  lk.resize(W);
  // Whole tiles: runs of one finish. Rows that are untouched and look the same are drawn as one piece.
  for (int r = p.skip; r < p.nv;) {
    int e = r + 1;
    for (int h = 0; h < W; h++) lk[h] = pic[r * W + h] ? 255 : (uint8_t)tileLook(p, r, h);
    if (!hurt[r] && p.R <= 0)
      while (e < p.nv && !hurt[e]) {
        bool same = true;
        for (int h = 0; h < W && same; h++) same = lk[h] == (pic[e * W + h] ? 255 : (uint8_t)tileLook(p, e, h));
        if (!same) break;
        e++;
      }
    for (int h = 0; h < W;) {
      const bool on = g[r * W + h] <= CE_CRACK && lk[h] != 255;
      int k = h + 1;
      while (k < W && (g[r * W + k] <= CE_CRACK && lk[k] != 255) == on && (!on || lk[k] == lk[h])) k++;
      if (on) {
        b.st = lookOf(lk[h]);
        if (lk[h] == 10)
          for (int c = h; c + 3 < k + 3; c += 4) {  // the yellow strip: one plate for two by two cells
            const vec4 q{upTactile.x + (upTactile.z - upTactile.x) * (c % 4) * .25f, lerpM(upTactile.y, upTactile.w, (r % 2) * .5f), upTactile.x + (upTactile.z - upTactile.x) * std::min(1.f, (c % 4 + std::min(4, k - c)) * .25f),
                         lerpM(upTactile.y, upTactile.w, (r % 2 + std::min(e - r, 2)) * .5f)};
            b.st = S(vec3{.86f, .84f, .8f}, M_SIGN, .55f, 0);
            face(c * hw, std::min(k, c + 4) * hw, r * p.th, e * p.th, 0, &q);
          }
        else
          face(h * hw, k * hw, r * p.th, e * p.th, 0);
      }
      h = k;
    }
    r = e;
  }
  // Pictures, whole or by rows of what is left of them
  for (const Pic &q : pics) {
    if (q.panel != id) continue;
    b.st = S(q.tint, M_SIGN, q.over ? .5f : .3f, q.emis);
    const float d = q.over ? .003f : 0;
    bool whole = true;
    for (int r = q.r0; r < q.r1 && whole; r++)
      if (hurt[r])
        for (int h = q.c0; h < q.c1 && whole; h++) whole = g[r * W + h] <= CE_CRACK;
    auto part = [&](int h0, int h1, int r0, int r1) {
      const float w = (float)(q.c1 - q.c0), t = (float)(q.r1 - q.r0);
      const vec4 uv{lerpM(q.uv.x, q.uv.z, (h0 - q.c0) / w), lerpM(q.uv.y, q.uv.w, (r0 - q.r0) / t), lerpM(q.uv.x, q.uv.z, (h1 - q.c0) / w), lerpM(q.uv.y, q.uv.w, (r1 - q.r0) / t)};
      face(h0 * hw, h1 * hw, r0 * p.th, r1 * p.th, d, &uv);
    };
    if (whole && p.R <= 0)
      part(q.c0, q.c1, q.r0, q.r1);
    else
      for (int r = q.r0; r < q.r1; r++)
        for (int h = q.c0; h < q.c1;) {
          if (g[r * W + h] > CE_CRACK) {
            h++;
            continue;
          }
          int k = h + 1;
          while (k < q.c1 && g[r * W + k] <= CE_CRACK) k++;
          part(h, k, r, r + 1);
          h = k;
        }
  }
  if (!any) return;
  const bool stone = p.look == LK_CEIL || p.look == LK_FLOOR || p.look == LK_PILLAR;
  const Finish bed = S(p.look == LK_FLOOR ? 0x6a6457 : 0xb4a88e, M_CONCRETE, .95f, 0, .3f), core = stone ? S(0x5f5b52, M_CONCRETE, .95f, 0, .6f) : S(0xae5638, M_BRICK, .95f), dark = S(0x33291f, M_ROCK, 1),
               edge = p.look == LK_WALL || p.look == LK_FAR ? S(0xb7a486, M_PLAIN, .9f) : S(0x57534a, M_CONCRETE, .95f, 0, .6f);
  for (int r = p.skip; r < p.nv; r++) {
    if (!hurt[r] && !(r + 1 < p.nv && hurt[r + 1]) && !(r > p.skip && hurt[r - 1])) continue;
    const float y0 = r * p.th, y1 = y0 + p.th;
    for (int h = 0; h < W;) {  // what is behind the lost ones
      const uint8_t s = g[r * W + h];
      int k = h + 1;
      if (s <= CE_CRACK) {
        h++;
        continue;
      }
      while (k < W && g[r * W + k] == s) k++;
      if (s != CE_GONE) {
        b.st = s == CE_BED ? bed : s == CE_CORE ? core : dark;
        const vec4 uv{p.o.x + h * hw, y0, p.o.x + k * hw, y1};
        face(h * hw, k * hw, y0, y1, cellDepth(s), &uv);
      }
      h = k;
    }
    for (int h = 0; h < W; h++) {  // cut edges, upright
      const uint8_t s = g[r * W + h], q = h + 1 < W ? g[r * W + h + 1] : s;
      const float a = cellDepth(s), c = cellDepth(q);
      if (a != c) {
        const float x = (h + 1) * hw, top = std::max(a, c), low = std::min(a, c);
        const vec3 n = p.u * (a > c ? 1.f : -1.f);
        b.st = low < -.2f ? core : low < -.03f ? bed : edge;
        const uint32_t i = b.vert(p.pos(x, y0, low), n, {0, y0});
        b.vert(p.pos(x, y0, top), n, {top - low, y0});
        b.vert(p.pos(x, y1, top), n, {top - low, y1});
        b.vert(p.pos(x, y1, low), n, {0, y1});
        b.tri(i, i + 1, i + 2);
        b.tri(i, i + 2, i + 3);
      }
      if (s == CE_CRACK && (h == 0 || (p.bond && (r & 1) ? h & 1 : !(h & 1)))) {  // lines from where it was hit
        Rng q(ownerOf(p, r, h) * 31u);
        const float cx = (h + q.r(.4f, 1.6f)) * hw, cy = y0 + p.th * q.r(.25f, .75f), x0 = h * hw, x1 = std::min(W, h + 2) * hw;
        b.st = S(0x16120e, M_PLAIN, .9f);
        for (int l = 0; l < 3; l++) {
          const float a = q.r(-.5f, .5f) + l * 2.1f, ex = clampf(cx + cosf(a) * p.tw, x0, x1), ey = clampf(cy + sinf(a) * p.tw, y0, y1), w = .0011f + p.tw * .004f;
          const vec3 A = p.pos(cx, cy, .0015f), B = p.pos(ex, ey, .0015f), t = norm(cross(B - A + p.u * 1e-5f, p.out(cy))) * w;
          const uint32_t i = b.vert(A - t, p.out(cy), {0, 0});
          b.vert(B - t * .3f, p.out(cy), {p.tw, 0});
          b.vert(B + t * .3f, p.out(cy), {p.tw, .01f});
          b.vert(A + t, p.out(cy), {0, .01f});
          b.tri(i, i + 1, i + 2);
          b.tri(i, i + 2, i + 3);
        }
      }
    }
    if (r + 1 < p.nv)
      for (int h = 0; h < W;) {  // cut edges, level
        const uint8_t s = g[r * W + h], q = g[(r + 1) * W + h];
        int k = h + 1;
        while (k < W && g[r * W + k] == s && g[(r + 1) * W + k] == q) k++;
        const float a = cellDepth(s), c = cellDepth(q);
        if (a != c) {
          const float top = std::max(a, c), low = std::min(a, c);
          const vec3 n = p.v * (a > c ? 1.f : -1.f);
          b.st = low < -.2f ? core : low < -.03f ? bed : edge;
          const uint32_t i = b.vert(p.pos(h * hw, y1, low), n, {h * hw, 0});
          b.vert(p.pos(k * hw, y1, low), n, {k * hw, 0});
          b.vert(p.pos(k * hw, y1, top), n, {k * hw, top - low});
          b.vert(p.pos(h * hw, y1, top), n, {h * hw, top - low});
          b.tri(i, i + 1, i + 2);
          b.tri(i, i + 2, i + 3);
        }
        h = k;
      }
  }
  // Iron in the holes, bent where it was cut
  b.st = S(0x5a3420, M_STEEL, .8f, 0, .5f);
  const float bay = stone ? .30f : .45f;
  for (float x = bay * .5f; x < p.nu * p.tw; x += bay) {
    const int h = stClamp((int)(x / hw), 0, W - 1);
    for (int r = p.skip; r < p.nv; r++) {
      if (g[r * W + h] != CE_HOLE) continue;
      int k = r;
      while (k < p.nv && g[k * W + h] == CE_HOLE) k++;
      const float bow = .05f * sinf(x * 41);
      const vec3 A = p.pos(x, r * p.th - .02f, -.15f), M = p.pos(x + bow, (r + k) * .5f * p.th, -.12f + fabsf(bow)), B = p.pos(x, k * p.th + .02f, -.15f);
      b.cyl(A, M, .009f, .009f, 5, false);
      b.cyl(M, B, .009f, .009f, 5, false);
      r = k;
    }
  }
}
static int stCookN = 0;
static float stCookMs = 0;
static void slabMesh(Slab &s) {
  static Mesh m;
  const auto t0 = std::chrono::steady_clock::now();
  m.clear();
  for (int i : s.panel) panelMesh(m, panels[i], i);
  stSend(s.g, m);
  s.dirty = false;
  stCookN++;
  stCookMs = std::max(stCookMs, std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count());
}
static int addPanel(int slab, vec3 o, vec3 u, vec3 v, vec3 n, float tw, float th, int nu, int nv, Look look, bool bond) {
  Panel p;
  p.o = o, p.u = u, p.v = v, p.n = n, p.tw = tw, p.th = th, p.nu = nu, p.nv = nv, p.look = look, p.bond = bond, p.slab = slab;
  p.at = (int)cells.size();
  cells.resize(cells.size() + (size_t)(nu + 1) * nv, CE_OK);
  panels.push_back(p);
  slabs[slab].panel.push_back((int)panels.size() - 1);
  return (int)panels.size() - 1;
}

// ---- loose pieces: shards, bricks, lumps, planks, cans ----
enum BitKind { BT_TILE, BT_TILE_N = BT_TILE + 16, BT_BRICK = BT_TILE_N, BT_LUMP, BT_LUMP2, BT_LUMP3, BT_SLAB, BT_PLANK, BT_SLAT, BT_SHEET, BT_CAN, BT_GLASS, BT_TUBE, BT_PIPE, BT_NEWS, BT_BEAM, BT_HANDSET, BT_IRON, BT_N };
struct BitArt {
  GpuMesh g;
  vec3 half{.05f, .03f, .01f};
  float mass = .2f;
  bool heavy = false;
  float rub = .7f, hop = .1f;  // friction and bounce
};
static BitArt bitArt[BT_N];
struct Bit {
  uint32_t body = 0;
  int kind = 0;
  float t = 0, scale = 1;
  bool said = false, hit = false;
};
static const int BITS = 380, CHIPS = 6000;
static Bit bits[BITS];
static int bitAt = 0, bitNew = 0;
struct Chip {  // a light shard with a small flight of its own: only the floor stops it
  vec3 p, v, w;
  quat q;
  float s = 1;
  uint8_t kind = 0;
  bool on = false, rest = false;
};
static Chip chips[CHIPS];
static int chipAt = 0;
static const float HEAP_C = .25f;
static const int HEAP_X = 392, HEAP_Z = 65;
static float heap[HEAP_X * HEAP_Z];  // how high the shards lie, so that they make a heap and not a carpet
static int heapAt(vec3 p) {
  const int x = (int)((p.x + 49) / HEAP_C), z = (int)((p.z - BACK_Z) / HEAP_C);
  return x < 1 || z < 0 || x >= HEAP_X - 1 || z >= HEAP_Z ? -1 : z * HEAP_X + x;
}

static void shardMesh(GpuMesh &g, vec3 col, int shape, float w, float h, float t, Mat mat, float rough) {  // a broken plate: glaze on top, the body of the clay round it
  Mesh m;
  MB b(&m);
  Rng r(shape * 77 + 5);
  const int n = shape % 2 ? 4 : 5;
  vec2 q[6];
  for (int i = 0; i < n; i++) {
    const float a = TAU * (i + r.r(-.22f, .22f)) / n + .6f;
    q[i] = {clampf(cosf(a) * w * 1.35f, -w, w), clampf(sinf(a) * h * 1.35f, -h, h)};
  }
  for (int s = 0; s < 2; s++) {
    b.st = s ? S(0xb09a7c, M_PLAIN, .95f) : S(col, mat, rough);
    const vec3 nn{0, 0, s ? -1.f : 1.f};
    uint32_t o = 0;
    for (int i = 0; i < n; i++) {
      const uint32_t k = b.vert({q[i].x, q[i].y, s ? -t : t}, nn, {.076f + q[i].x * .5f, .038f + q[i].y * .5f});
      if (!i) o = k;
    }
    for (int i = 1; i + 1 < n; i++) b.tri(o, o + i, o + i + 1);
  }
  b.st = S(0xb7a486, M_PLAIN, .9f);
  for (int i = 0; i < n; i++) {
    const vec2 A = q[i], B = q[(i + 1) % n];
    b.quad({A.x, A.y, -t}, {B.x, B.y, -t}, {B.x, B.y, t}, {A.x, A.y, t});
  }
  g.upload(m);
}
static void lumpMesh(GpuMesh &g, vec3 h, int seed, bool iron, unsigned col) {
  Mesh m;
  MB b(&m);
  Rng r(seed);
  b.st = S(col, M_CONCRETE, .95f, 0, .5f);
  vec3 c[8];
  for (int i = 0; i < 8; i++) c[i] = vec3{(i & 1 ? 1.f : -1.f) * h.x * r.r(.62f, 1.05f), (i & 2 ? 1.f : -1.f) * h.y * r.r(.62f, 1.05f), (i & 4 ? 1.f : -1.f) * h.z * r.r(.62f, 1.05f)};
  static const int f[6][4] = {{4, 5, 7, 6}, {1, 0, 2, 3}, {5, 1, 3, 7}, {0, 4, 6, 2}, {6, 7, 3, 2}, {0, 1, 5, 4}};
  for (auto &q : f) b.quad(c[q[0]], c[q[1]], c[q[2]], c[q[3]]);
  if (iron) {
    b.st = S(0x6a3a22, M_STEEL, .8f, 0, .5f);
    for (int i = 0; i < 3; i++) {
      const vec3 a{-h.x * .5f + h.x * .5f * i, r.r(-.3f, .3f) * h.y, 0};
      b.cyl(a, a + vec3{r.r(-.05f, .05f), r.r(-.05f, .05f), h.z * 1.6f}, .009f, .009f, 5);
      b.cyl(a, a - vec3{r.r(-.05f, .05f), r.r(-.05f, .05f), h.z * 1.5f}, .009f, .009f, 5);
    }
  }
  g.upload(m);
}
static void bitsBuild() {
  auto set = [](int k, vec3 h, float mass, bool heavy) { bitArt[k].half = h, bitArt[k].mass = mass, bitArt[k].heavy = heavy; };
  auto boxy = [](int k, const std::function<void(MB &)> &f) {
    Mesh m;
    MB b(&m);
    f(b);
    bitArt[k].g.upload(m);
  };
  const vec3 col[8] = {rgb(art.field), rgb(art.trim), rgb(art.main_), {.24f, .22f, .2f}, {.6f, .57f, .5f}, {.46f, .44f, .4f}, {.49f, .25f, .19f}, rgb(0xc79a1c)};
  for (int i = 0; i < 16; i++) {
    const bool plate = i / 2 >= 3 && i / 2 != 6;
    const float w = plate ? .095f : i & 1 ? .038f : .066f, h = plate ? .075f : .034f;
    shardMesh(bitArt[i].g, col[i / 2], i, w, h, plate ? .014f : .0055f, plate ? M_CONCRETE : M_PLAIN, plate ? .9f : .22f);
    set(i, {w * .8f, h * .8f, plate ? .016f : .008f}, plate ? .35f : .09f, false);
  }
  boxy(BT_BRICK, [](MB &b) { b.st = S(0x83422f, M_CONCRETE, .95f, 0, .2f), b.box({0, 0, 0}, {.1f, .032f, .048f}), b.st = S(0x9a9080, M_CONCRETE, .95f), b.box({-.02f, .034f, 0}, {.07f, .004f, .044f}); });
  set(BT_BRICK, {.1f, .034f, .048f}, 2.2f, false);
  lumpMesh(bitArt[BT_LUMP].g, {.09f, .06f, .07f}, 3, false, 0x6f6a60), set(BT_LUMP, {.075f, .05f, .06f}, 2.5f, false);
  lumpMesh(bitArt[BT_LUMP2].g, {.2f, .13f, .16f}, 9, true, 0x6a655b), set(BT_LUMP2, {.17f, .11f, .13f}, 22, true);
  lumpMesh(bitArt[BT_LUMP3].g, {.36f, .3f, .34f}, 21, true, 0x645f56), set(BT_LUMP3, {.31f, .26f, .29f}, 130, true);
  boxy(BT_SLAB, [](MB &b) {
    b.st = S(art.theme == TH_GRAND || art.theme == TH_VAULT ? art.field : 0xa39c88, M_CONCRETE, .9f, 0, .4f), b.box({0, -.035f, 0}, {.44f, .008f, .36f});
    b.st = S(0x5f5b52, M_CONCRETE, .95f, 0, .7f), b.box({.02f, .01f, -.01f}, {.4f, .036f, .33f});
    b.st = S(0x6a3a22, M_STEEL, .8f, 0, .5f);
    for (int i = 0; i < 4; i++) b.cyl({-.55f, .01f, -.25f + i * .17f}, {.52f + .04f * i, .02f, -.24f + i * .16f}, .008f, .008f, 5);
  });
  set(BT_SLAB, {.43f, .045f, .35f}, 34, true);
  boxy(BT_PLANK, [](MB &b) { b.st = S(0x9a7448, M_WOOD, .85f), b.box({0, 0, 0}, {.6f, .018f, .09f}); }), set(BT_PLANK, {.6f, .02f, .09f}, 5, true);
  boxy(BT_SLAT, [](MB &b) { b.st = S(0x6a4424, M_WOOD, .7f), b.box({0, 0, 0}, {.42f, .014f, .035f}); }), set(BT_SLAT, {.42f, .016f, .035f}, 1.2f, false);
  boxy(BT_SHEET, [](MB &b) { b.st = S(0x8c8f8c, M_STEEL, .6f, 0, .4f), b.quad({-.3f, -.01f, .2f}, {.02f, .03f, .24f}, {0, .02f, -.2f}, {-.3f, -.02f, -.2f}), b.quad({.02f, .03f, .24f}, {.3f, -.03f, .2f}, {.28f, 0, -.22f}, {0, .02f, -.2f}),
                          b.box({0, -.012f, 0}, {.29f, .006f, .2f}); });
  set(BT_SHEET, {.29f, .02f, .2f}, 2.4f, false);
  boxy(BT_CAN, [](MB &b) { b.st = S(0xb3141b, M_METAL, .3f, 0, .6f), b.cyl({0, -.056f, 0}, {0, .056f, 0}, .033f, .033f, 9, false), b.st = S(0xc8ccd0, M_METAL, .25f, 0, .9f), b.cyl({0, .056f, 0}, {0, .061f, 0}, .031f, .026f, 9), b.cyl({0, -.061f, 0}, {0, -.056f, 0}, .026f, .031f, 9),
                        b.st = S(0xf4f0e4, M_PLAIN, .3f), b.cyl({0, -.012f, 0}, {0, .018f, 0}, .0335f, .0335f, 9, false); });
  set(BT_CAN, {.033f, .06f, .033f}, .35f, false);
  boxy(BT_GLASS, [](MB &b) {
    b.st = S(0x9ab8b0, M_PLAIN, .08f);
    const uint32_t i = b.vert({-.09f, 0, -.05f}, {0, 1, 0}, {0, 0});
    b.vert({.1f, 0, -.02f}, {0, 1, 0}, {.2f, 0}), b.vert({-.02f, 0, .11f}, {0, 1, 0}, {.1f, .2f}), b.tri(i, i + 1, i + 2);
    const uint32_t k = b.vert({-.09f, -.004f, -.05f}, {0, -1, 0}, {0, 0});
    b.vert({.1f, -.004f, -.02f}, {0, -1, 0}, {.2f, 0}), b.vert({-.02f, -.004f, .11f}, {0, -1, 0}, {.1f, .2f}), b.tri(k, k + 1, k + 2);
  });
  set(BT_GLASS, {.07f, .008f, .06f}, .15f, false);
  boxy(BT_TUBE, [](MB &b) { b.st = S(0xd8dcd4, M_PLAIN, .3f), b.cyl({-.26f, 0, 0}, {.22f, 0, 0}, .016f, .016f, 7), b.st = S(0x9a9ea2, M_METAL, .4f), b.cyl({-.29f, 0, 0}, {-.26f, 0, 0}, .018f, .018f, 7); });
  set(BT_TUBE, {.27f, .018f, .018f}, .2f, false);
  boxy(BT_PIPE, [](MB &b) { b.st = S(0x6a4a34, M_STEEL, .7f, 0, .5f), b.cyl({-.5f, 0, 0}, {.5f, 0, 0}, .045f, .045f, 9), b.cyl({.3f, 0, 0}, {.38f, 0, 0}, .062f, .062f, 9); });
  set(BT_PIPE, {.5f, .045f, .045f}, 11, true);
  boxy(BT_NEWS, [](MB &b) { b.st = S(0xd8d2c0, M_PLAIN, .95f), b.box({0, 0, 0}, {.16f, .014f, .2f}), Kit::decal(b, {-.15f, .0155f, .19f}, {.3f, 0, 0}, {0, 0, -.38f}, upFront); });
  set(BT_NEWS, {.16f, .016f, .2f}, .3f, false);
  boxy(BT_BEAM, [](MB &b) { b.st = S(art.steel, M_STEEL, .6f, 0, .3f), b.box({0, .1f, 0}, {.7f, .012f, .1f}), b.box({0, -.1f, 0}, {.7f, .012f, .1f}), b.box({0, 0, 0}, {.7f, .09f, .01f}); });
  set(BT_BEAM, {.7f, .11f, .1f}, 95, true);
  boxy(BT_HANDSET, [](MB &b) { b.st = S(0x16181a, M_PLAIN, .35f), b.cyl({-.09f, .01f, 0}, {.09f, .01f, 0}, .014f, .014f, 7), b.cyl({-.09f, -.018f, 0}, {-.09f, .02f, 0}, .028f, .024f, 9), b.cyl({.09f, -.018f, 0}, {.09f, .02f, 0}, .028f, .024f, 9); });
  set(BT_HANDSET, {.11f, .025f, .025f}, .4f, false);
  boxy(BT_IRON, [](MB &b) { b.st = S(0x6a3a22, M_STEEL, .8f, 0, .5f), b.cyl({-.3f, 0, 0}, {0, .03f, 0}, .01f, .01f, 5), b.cyl({0, .03f, 0}, {.3f, -.02f, .04f}, .01f, .01f, 5); });
  set(BT_IRON, {.3f, .02f, .02f}, 1.4f, false);
  for (int i = 0; i < BT_N; i++) {  // what rubs and what bounces: the table in 05_phys_api.inc
    BitArt &a = bitArt[i];
    if (i < BT_BRICK) a.rub = .55f, a.hop = .12f;
    else if (i == BT_GLASS || i == BT_TUBE) a.rub = .4f, a.hop = .1f;
    else if (i == BT_SHEET || i == BT_CAN || i == BT_PIPE || i == BT_BEAM || i == BT_IRON) a.rub = .45f, a.hop = .2f;
    else if (i == BT_PLANK || i == BT_SLAT) a.rub = .6f, a.hop = .15f;
    else if (i == BT_NEWS) a.rub = .8f, a.hop = 0;
    else a.rub = .75f, a.hop = .05f;
  }
}
static Chip &chipFree();
static float chipRise(const Chip &c);
static void bitSettle(Bit &b) {  // a loose piece gives its body back. What is left is only drawn, where it lies
  if (!b.body) return;
  const phys::Body s = space.get(b.body);
  space.remove(b.body);
  b.body = 0;
  if (!s.on || b.kind == BT_HANDSET || s.p.y < BED_Y - .5f) return;
  Chip &c = chipFree();
  c = Chip();
  c.on = true, c.rest = !s.awake || len(s.v) < .1f, c.kind = (uint8_t)b.kind, c.p = s.p, c.q = s.q, c.v = s.v, c.w = s.w;
}
static int shardKind(int k) { return (k == 1 ? 3 : k == 2 || k == 7 ? 1 : k == 3 || k == 6 ? 2 : k == 4 || k == 8 ? 4 : k == 9 || k == 11 ? 5 : k == 10 ? 7 : 0) * 2 + rnd.i(2); }
static uint32_t addBit(int kind, vec3 p, quat q, vec3 v, vec3 w) {
  Bit &b = bits[bitAt];
  bitAt = (bitAt + 1) % BITS;
  bitSettle(b);
  const BitArt &a = bitArt[kind];
  phys::Spec s;
  s.layer = a.heavy ? phys::PROP : phys::DEBRIS;
  s.mass = a.mass, s.user = U_SHARD, s.sub = (int)(&b - bits), s.v = v, s.w = w, s.friction = a.rub, s.bounce = a.hop;
  b = Bit();
  b.kind = kind;
  b.body = kind == BT_CAN || kind == BT_TUBE || kind == BT_PIPE ? space.box(a.half, p, q, s) : space.box(a.half, p, q, s);
  bitNew++;
  return b.body;
}
static float chipRise(const Chip &c) { return (c.kind < BT_BRICK ? .0035f : .012f) * c.s; }
static Chip &chipFree() {  // a place for one more. When there is none, whatever lies behind his back or a long way off goes first
  const vec3 look = me.look();
  for (int t = 0; t < 90; t++) {
    Chip &c = chips[chipAt];
    chipAt = (chipAt + 1) % CHIPS;
    if (c.on) {
      const vec3 e = c.p - me.p;
      const float d = dot(e, e);
      if (!c.rest || d < 4 || (d < 625 && dot(e, look) > 0)) continue;
      if (const int h = heapAt(c.p); h >= 0) heap[h] = std::max(0.f, heap[h] - chipRise(c));
    }
    return c;
  }
  return chips[chipAt];
}
static void addChip(int kind, vec3 p, vec3 v, float s = 1) {
  Chip &c = chipFree();
  c.on = true, c.rest = false, c.kind = (uint8_t)kind, c.p = p, c.v = v, c.s = s;
  c.w = rnd.dir() * rnd.r(4, 18);
  c.q = qaxis(rnd.dir(), rnd.r(0, TAU));
}
static void chipsFly(vec3 p, float r, float k) {  // a blast throws up what lies about
  int n = 0;
  for (Chip &c : chips) {
    if (!c.on) continue;
    const vec3 e = c.p - p;
    const float d = len(e);
    if (d > r || n++ > 900) continue;
    if (c.rest)
      if (const int h = heapAt(c.p); h >= 0) heap[h] = std::max(0.f, heap[h] - chipRise(c));
    const float f = k * (1 - d / r) * rnd.r(.5f, 1.2f);
    c.rest = false;
    c.v = norm(e + vec3{0, .5f, 0} + rnd.dir() * .3f) * (9 * f) + vec3{0, 2.5f * f, 0};
    c.w = rnd.dir() * rnd.r(4, 22);
  }
}
static quat anyTurn() { return qaxis(rnd.dir(), rnd.r(0, TAU)); }
static vec3 scatter(vec3 n, float spread) { return norm(n + rnd.dir() * spread); }

// ---- damage to tiles ----
struct Shaky {  // a tile that has lost its neighbours and will fall in a moment
  int panel = -1, cell = 0;
  float t = 0;
};
static Shaky shaky[320];
static int shakyAt = 0;
static float owed = 0;  // dollars since the last report
static vec3 owedAt;
static int popNow = 0;  // tiles that came off in this tick, for the noise and to keep the number of bodies down

static vec3 cellAt(const Panel &p, int cell, float d, int *row = nullptr, int *half = nullptr) {
  const int k = cell - p.at, r = k / (p.nu + 1), c = k % (p.nu + 1), h = p.bond && (r & 1) ? c * 2 - 1 : c * 2;
  if (row) *row = r;
  if (half) *half = stClamp(h, 0, p.nu * 2 - 1);
  return p.pos(clampf((h + 1) * p.tw * .5f, 0, p.nu * p.tw), (r + .5f) * p.th, d);
}
static bool popTile(int pi, int cell, vec3 push, float force, bool quiet = false) {
  Panel &p = panels[pi];
  uint8_t &s = cells[cell];
  if (s >= CE_BED) return false;
  s = CE_BED;
  p.lost++;
  slabs[p.slab].dirty = true;
  int r, h;
  const vec3 at = cellAt(p, cell, .02f, &r, &h);
  if (quiet) return true;
  const int look = tileLook(p, r, h), kind = shardKind(look);
  const vec3 n = p.out((r + .5f) * p.th);
  popNow++;
  owed += look == 1 ? 24 : 17;
  owedAt = at;
  const vec3 v = push + n * rnd.r(.3f, 1.2f + force * 1.6f) + rnd.dir() * (.4f + force * .9f) + vec3{0, p.look == LK_FLOOR ? rnd.r(.8f, 2.4f) : 0.f, 0};
  if (popNow <= 14 && bitNew < 26)
    addBit(kind, at + n * .03f, qmul(qbasis(p.u, p.v), qaxis(rnd.dir(), rnd.r(0, .8f))), v, rnd.dir() * rnd.r(2, 14));
  else
    addChip(kind, at + n * .03f, v);
  if (popNow < 220 && rnd.chance(.5f)) addChip(kind, at + n * .03f, v * .7f + rnd.dir() * .8f, rnd.r(.3f, .6f));
  const int W = p.nu + 1;
  for (int k : {cell - 1, cell + 1, cell - W, cell + W, cell + W + 1, cell + W - 1}) {  // its neighbours, more so those above
    if (k < p.at + p.skip * W || k >= p.at + W * p.nv || abs((k - p.at) % W - (cell - p.at) % W) > 1 || cells[k] >= CE_BED) continue;
    if (rnd.chance(k > cell + 1 ? .16f : .08f)) shaky[shakyAt] = {pi, k, rnd.r(.12f, 2.2f)}, shakyAt = (shakyAt + 1) % 320;
    if (rnd.chance(.22f) && cells[k] == CE_OK) cells[k] = CE_CRACK;
  }
  return true;
}
// Something strikes panel pi at x, y. r: how far tiles come off for certain; deep: how likely it goes further into the wall
static int strike(int pi, float x, float y, float r, float deep, vec3 push, float force) {
  Panel &p = panels[pi];
  int got = 0;
  const float far_ = r * 1.9f + p.tw * .6f;
  const int r0 = std::max(p.skip, (int)((y - far_) / p.th)), r1 = std::min(p.nv - 1, (int)((y + far_) / p.th));
  const bool stone = p.look == LK_FLOOR;
  for (int q = r0; q <= r1; q++) {
    const float sh = p.bond && (q & 1) ? -.5f : 0;
    const int c0 = std::max(0, (int)((x - far_) / p.tw)), c1 = std::min(p.nu - (p.bond && (q & 1) ? 0 : 1), (int)((x + far_) / p.tw) + 1);
    for (int c = c0; c <= c1; c++) {
      const float dx = std::max(0.f, fabsf((c + sh + .5f) * p.tw - x) - p.tw * .5f), dy = std::max(0.f, fabsf((q + .5f) * p.th - y) - p.th * .5f), d = sqrtf(dx * dx + dy * dy);
      const int cell = p.at + q * (p.nu + 1) + c;
      uint8_t &s = cells[cell];
      if (s == CE_GONE) continue;
      const float k = d / std::max(r, .001f) * rnd.r(.82f, 1.25f);
      if (d == 0 || k < 1) {
        if (s < CE_BED) {
          if (popTile(pi, cell, push * rnd.r(.4f, 1.1f), force)) got++;
          if (rnd.chance(deep * (1 - k) - .25f)) s = CE_CORE;
        } else if (s == CE_BED && rnd.chance(.12f + deep * (1.1f - k)))
          s = CE_CORE, slabs[p.slab].dirty = true, owed += 9;
        if (!stone && s == CE_CORE && rnd.chance(deep * .8f - .30f - k * .5f)) s = CE_HOLE, slabs[p.slab].dirty = true, owed += 30;
        if (s >= CE_CORE && force > .8f && bitNew < 30 && rnd.chance(.10f)) {
          const vec3 at = p.pos(clampf(x + (c + sh + .5f) * p.tw - x, 0, p.nu * p.tw), (q + .5f) * p.th, .06f);
          addBit(p.look == LK_WALL || p.look == LK_FAR ? (rnd.chance(.7f) ? BT_BRICK : BT_LUMP) : BT_LUMP, at, anyTurn(), push + scatter(p.out(y), .7f) * rnd.r(1, 3 + force * 2), rnd.dir() * 8.f);
        }
      } else if (k < 1.9f && s == CE_OK && rnd.chance(.62f - .28f * k))
        s = CE_CRACK, slabs[p.slab].dirty = true;
    }
  }
  return got;
}
// A blast bites a piece out: one ragged edge for all of it, deepest in the middle, and nothing is left floating in it. quiet: it happened before he came
static int crater(int pi, float x, float y, float r, float deep, vec3 push, float force, bool quiet = false) {
  Panel &p = panels[pi];
  const float a1 = rnd.r(0, TAU), a2 = rnd.r(0, TAU), a3 = rnd.r(0, TAU), W = p.nu * p.tw, reach = r * 1.9f;
  const bool stone = p.look == LK_FLOOR || p.look == LK_PILLAR;
  const float hole = stone ? 0 : .46f * std::min(1.f, deep), core = .70f * std::min(1.f, .4f + deep * .6f);
  const int r0 = std::max(p.skip, (int)((y - reach) / p.th)), r1 = std::min(p.nv - 1, (int)((y + reach) / p.th)), c0 = std::max(0, (int)((x - reach) / p.tw)), c1 = std::min(p.nu, (int)((x + reach) / p.tw) + 1), row = p.nu + 1;
  int got = 0;
  slabs[p.slab].dirty = true;
  for (int q = r0; q <= r1; q++)
    for (int c = c0; c <= c1; c++) {
      if (!(p.bond && (q & 1)) && c >= p.nu) continue;
      const float cx = clampf((c + .5f - (p.bond && (q & 1) ? .5f : 0)) * p.tw, 0, W), cy = (q + .5f) * p.th, dx = cx - x, dy = cy - y, a = atan2f(dy, dx);
      const float e = r * (1 + .17f * sinf(3 * a + a1) + .11f * sinf(5 * a + a2) + .07f * sinf(11 * a + a3)), k = sqrtf(dx * dx + dy * dy) / e + rnd.r(-.05f, .05f);
      const int cell = p.at + q * row + c;
      uint8_t &s = cells[cell];
      if (s == CE_GONE) continue;
      if (k >= 1) {
        if (s == CE_OK && k < 1.8f && rnd.chance(1.15f - k * .55f)) s = CE_CRACK;
        continue;
      }
      const uint8_t want = k < hole ? CE_HOLE : k < core ? CE_CORE : CE_BED;
      if (s >= want) continue;
      const vec3 out = p.u * (dx / r) + p.v * (dy / r);
      if (s < CE_BED && popTile(pi, cell, push * rnd.r(.4f, 1.1f) + out * (1.6f * force), force, quiet)) got++;
      if (want > CE_BED && s < want && !quiet) {
        owed += want == CE_HOLE ? 30 : 9;
        const vec3 at = p.pos(cx, cy, .06f), v = push * rnd.r(.4f, 1) + scatter(p.out(y), .7f) * rnd.r(.6f, 2.5f) + out * force;
        const bool wall = p.look == LK_WALL || p.look == LK_FAR;
        if (rnd.chance(want == CE_HOLE ? .34f : .10f)) {
          if (bitNew < 34 && rnd.chance(.5f))
            addBit(wall && rnd.chance(.75f) ? BT_BRICK : rnd.chance(.15f) ? BT_LUMP2 : BT_LUMP, at, anyTurn(), v, rnd.dir() * 8.f);
          else
            addChip(wall && rnd.chance(.75f) ? BT_BRICK : BT_LUMP, at, v, rnd.r(.6f, 1));
        }
      }
      s = std::max(s, want);
    }
  static std::vector<uint8_t> was;
  was.assign(cells.begin() + p.at, cells.begin() + p.at + row * p.nv);
  for (int q = std::max(r0, p.skip + 1); q < std::min(r1, p.nv - 1); q++)
    for (int c = std::max(1, c0); c < std::min(c1, p.nu - 1); c++) {  // what still stands alone goes the way of its neighbours
      const int k = q * row + c;
      if (was[k] >= CE_HOLE) continue;
      uint8_t n[4] = {was[k - 1], was[k + 1], was[k - row], was[k + row]};
      std::sort(n, n + 4);
      if (n[1] > was[k] && n[1] >= CE_BED && n[1] <= CE_HOLE) cells[p.at + k] = n[1];
    }
  return got;
}
static int panelAt(vec3 p, vec3 n, float &x, float &y) {
  int best = -1;
  float bd = .4f;
  for (int i = 0; i < (int)panels.size(); i++) {
    float a, c, d;
    if (!panels[i].find(p, a, c, d) || dot(panels[i].out(c), n) < .35f) continue;
    if (fabsf(d) < bd) bd = fabsf(d), best = i, x = a, y = c;
  }
  return best;
}

// ---- things that stand and hang about ----
enum PropKind { P_BENCH, P_BIN, P_PHONE, P_SODA, P_SNACK, P_NEWS, P_CART, P_CASE, P_HORSE, P_CONE, P_TURN, P_BOOTH, P_DRUM, P_TANK, P_TUBE, P_GLOBE, P_WORK, P_BULB, P_RED, P_SIGN, P_SCAF, P_MAP, P_BOARD, P_GRATE, P_DUCT, P_N };
static const int BATTERY = 7;  // aux of a red lamp that only comes on when all is dark round it
struct PropArt {
  GpuMesh g, g2;  // g2: a lamp that is out, a booth without glass
  vec3 half{.3f, .3f, .3f};
  float mass = 10, hp = 20;
  int cost = 50;
};
static PropArt propArt[P_N];
struct Prop {
  bool on = false, fixed = false, lit = false;  // fixed: part of the building until it is hit hard
  int kind = 0, aux = 0;
  uint32_t body = 0, rope[2] = {}, hand = 0;
  vec3 at, hang[2], tie[2];  // where it began; the hooks in the ceiling and, on it, where the chains go
  quat q;
  float hp = 1, t = 0, flick = 0, bright = 1, ring = 0;  // flick: 0 steady, 1 hardly ever on
};
static const int PROPS = 220;
static Prop props[PROPS];
static int propN = 0;
struct Column {
  vec3 p;  // foot
  float top = CEIL_Y, hp = 260, half = .15f, bend = 0;
  vec3 lean;
  uint32_t body = 0;
  bool up = true, tiled = false, bent = false;
  int slab = -1;
  GpuMesh g;  // its own once it is bent
};
static const int COLS = 64;
static Column cols[COLS];
static int colN = 0;
static GpuMesh colMesh, colMidMesh;
struct Jet {  // a pipe that was hit
  vec3 p, d;
  float t = 0, k = 1;
  int kind = 0;  // 0 steam, 1 water, 2 sparks
  bool on = false;
};
static Jet jets[24];
static int jetAt = 0;
struct Pipe {
  vec3 a, b;
  float r;
  int kind;
};
static std::vector<Pipe> pipes;
struct Breach {  // a place in the back wall that they come through
  int panel;
  float x;
  bool open = false, wide = false;  // wide: a brute came through
};
static std::vector<Breach> breaches;
static std::vector<uint32_t> wallBody;  // of each slab of the back wall
static std::vector<vec3> vents;
static bool stFlowOld = true;
static GpuMesh stShell;  // everything that stays as it is
static std::future<Cooked> stShellJob;  // being sorted for the GPU by a helper, while the train is still in the tunnel
static float stClock = 0;
static vec3 stFlash;     // a burst of light from a blast or a spark
static float stFlashT = 0;

static void addJet(vec3 p, vec3 d, int kind, float t) {
  Jet &j = jets[jetAt];
  jetAt = (jetAt + 1) % 24;
  j.p = p, j.d = d, j.kind = kind, j.t = t, j.on = true, j.k = 1;
}
static mat4 placed(vec3 p, quat q) { return mTrans(p) * mQuat(q); }
static quat turned(float yaw) { return qaxis({0, 1, 0}, -yaw); }
static int addProp(int kind, vec3 p, float yaw, bool fixed = false) {  // p: where it stands (its lowest point)
  if (propN >= PROPS) return -1;
  Prop &q = props[propN];
  q = Prop();
  const PropArt &a = propArt[kind];
  q.on = true, q.kind = kind, q.fixed = fixed, q.hp = a.hp, q.at = p + vec3{0, a.half.y, 0}, q.q = turned(yaw);
  phys::Spec s;
  s.layer = fixed ? phys::STATIC : phys::PROP;
  s.mass = a.mass, s.user = U_PROP, s.sub = propN, s.asleep = true, s.friction = .7f;
  q.body = kind == P_BIN || kind == P_DRUM || kind == P_TANK || kind == P_GLOBE ? space.cylinder(a.half.x, a.half.y, q.at, q.q, s) : space.box(a.half, q.at, q.q, s);
  return propN++;
}
static int hangProp(int kind, vec3 p, float yaw, float chain, float apart, bool one = false) {  // p: its middle
  const int i = addProp(kind, p - vec3{0, propArt[kind].half.y, 0}, yaw);
  if (i < 0) return i;
  Prop &q = props[i];
  for (int k = 0; k < 2; k++) {
    q.tie[k] = {apart * (k ? 1.f : -1.f), propArt[kind].half.y, 0};
    const vec3 on = q.at + qrot(q.q, q.tie[k]);
    q.hang[k] = on + vec3{0, chain, 0};
    if (one && k) continue;
    q.rope[k] = space.rope(q.body, 0, on, q.hang[k], chain * 1.01f, 5200);
  }
  if (one) space.wake(q.body);
  return i;
}
static bool isLamp(int k) { return k >= P_TUBE && k <= P_RED; }
static void lampOut(Prop &q, bool loud = true) {
  if (!q.lit) return;
  q.lit = false;
  const phys::Body b = space.get(q.body);
  fxSparks(b.p, {0, -1, 0}, 2.5f);
  fxGlass(b.p, {0, -1, 0}, q.kind == P_GLOBE ? 2.f : 1.f);
  stFlash = b.p, stFlashT = .12f;
  if (loud) snd.at(SX_GLASS, b.p, .8f, rnd.r(1.1f, 1.35f)), snd.at(SX_POP, b.p, .7f, .8f);
  for (int i = 0; i < 5; i++) addBit(i == 0 && q.kind == P_TUBE ? BT_TUBE : BT_GLASS, b.p + rnd.dir() * .2f - vec3{0, .1f, 0}, anyTurn(), b.v + rnd.dir() * 1.2f, rnd.dir() * 9.f);
  if (rnd.chance(.6f)) addJet(b.p, {0, -1, 0}, 2, rnd.r(1.5f, 7));
  owed += 60, owedAt = b.p;
}
static void ratOut(vec3 p);
static void breakProp(int i, vec3 push);
static void breakOpen(Breach &h, bool big, bool quiet = false);
void stationBlast(vec3 p, float r, float power);
static void boom(vec3 p, float r, float power) {  // a drum or a gas bottle goes up
  stationBlast(p, r, power);
  trainBlast(p, r, power);
  hordeBlast(p, r, 240 * power, 14, -1);
  space.blast(p, r * 1.3f, 420 * power, .45f);
  fxBlast(p, r);
  snd.at(SX_BOOM, p, 1.6f, rnd.r(.9f, 1.1f));
  const float d = len(me.p + vec3{0, 1, 0} - p);
  if (d < r) hurtMe(70 * power * (1 - d / r), p, -1);
  me.shake = std::max(me.shake, sat(1.4f - d / (r * 3)));
}
static void trimCut(vec3 p, float R);
static const int STAINS = 24;
struct Stain {
  vec3 p, u, w;
  int art;
};
static Stain stains[STAINS];  // blood on the floor. Not part of the shell: it goes with the slabs it lies on
static int stainN = 0, tapes[4], tapeN = 0;  // tapes: the column at the left end of each
struct Blaze {  // something burns, for a while
  vec3 p;
  float t = 0, size = 1;
};
static Blaze blazes[6];
static void addBlaze(vec3 p, float t, float size) {
  p.y = (p.z > EDGE_Z ? BED_Y : floorAt({p.x, 0, p.z})) + .02f;
  Blaze *o = &blazes[0];
  for (Blaze &b : blazes) {
    if (b.t > 0 && len(b.p - p) < 1.2f) {
      b.t = std::max(b.t, t), b.size = std::min(1.5f, b.size + .2f);
      return;
    }
    if (b.t < o->t) o = &b;
  }
  *o = {p, t, size};
}
static void puddlesGone(vec3 p, float r) {
  auto &q = R.pudIn;
  for (size_t i = 0; i < q.size();)
    if (len(vec3{q[i].x - p.x, 0, q[i].z - p.z}) < r)
      q[i] = q.back(), q.pop_back();
    else
      i++;
}
static struct { vec3 p; float t, r, power; } fuses[8];
static int fuseN = 0;
static void hurtProp(int i, vec3 at, vec3 push, float dmg) {
  Prop &q = props[i];
  if (!q.on || (q.kind == P_RED && q.aux == BATTERY && dmg < 130)) return;
  q.hp -= dmg;
  const phys::Body b = space.get(q.body);
  if (isLamp(q.kind) && dmg > 2) {
    if (q.lit && dmg < 112 && len(push) > 3 && len(at - b.p) < .01f && rnd.chance(dmg < 60 ? .75f : .45f))  // only shaken, by a blast: it swings and stutters and still gives light
      q.flick = std::max(q.flick, rnd.r(.25f, .6f)), fxSparks(b.p, {0, -1, 0}, 1.5f);
    else
      lampOut(q);
  }
  if (q.kind == P_BOOTH && !q.aux && dmg > 4) {
    q.aux = 1;
    snd.at(SX_GLASS, at, 1.2f, .8f);
    fxGlass(at, -norm(push), 3);
    for (int k = 0; k < 16; k++) addBit(BT_GLASS, q.at + vec3{rnd.r(-1, 1), rnd.r(0, .8f), .85f}, anyTurn(), vec3{0, 0, 1.5f} + rnd.dir() * 1.5f, rnd.dir() * 9.f);
    owed += 420, owedAt = at;
  }
  if ((q.kind == P_SODA || q.kind == P_SNACK) && q.aux < 12 && dmg > 3)
    for (int k = 0; k < 1 + (int)(dmg / 25) && q.aux < 12; k++, q.aux++) addBit(q.kind == P_SODA ? BT_CAN : BT_NEWS, b.p + qrot(b.q, {rnd.r(-.2f, .2f), -.5f, .55f}), anyTurn(), qrot(b.q, {rnd.r(-.4f, .4f), .4f, rnd.r(.8f, 2.2f)}), rnd.dir() * 8.f);
  if (q.kind == P_PHONE && !q.hand && dmg > 3) {  // the receiver falls off and hangs by its cord
    const vec3 h = b.p + qrot(b.q, {-.12f, .1f, .24f});
    q.hand = addBit(BT_HANDSET, h, b.q, push * .02f + vec3{0, 0, .8f}, rnd.dir() * 4.f);
    q.rope[0] = space.rope(q.hand, 0, h, b.p + qrot(b.q, {-.1f, -.3f, .2f}), .75f);
    q.ring = std::max(q.ring, 3.f);
    snd.at(SX_CLANK, at, .6f, 1.3f);
  }
  if (q.hp <= 0) {
    breakProp(i, push);
    return;
  }
  if (q.fixed && q.kind != P_BOOTH && q.kind != P_TURN && dmg > 30) space.loosen(q.body, propArt[q.kind].mass, push * .02f, rnd.dir()), q.fixed = false, stFlowOld = true;
  for (int k = 0; k < 2; k++)
    if (q.rope[k] && q.kind != P_PHONE && dmg > 6 && rnd.chance(q.kind == P_DUCT && dmg < 40 ? .22f : .5f)) space.cut(q.rope[k]), q.rope[k] = 0, snd.at(SX_CLANK, at, .5f, 1.5f);
  if (!q.fixed) space.push(q.body, push, at);
}
static void breakProp(int i, vec3 push) {
  Prop &q = props[i];
  if (!q.on) return;
  q.on = false;
  stFlowOld = true;
  const phys::Body b = space.get(q.body);
  const vec3 h = propArt[q.kind].half;
  owed += (float)propArt[q.kind].cost, owedAt = b.p;
  if (isLamp(q.kind)) lampOut(q);
  for (uint32_t r : q.rope)
    if (r) space.cut(r);
  space.remove(q.body);
  auto toss = [&](int kind, int n, float up = 1) {
    for (int k = 0; k < n; k++)
      addBit(kind, b.p + qrot(b.q, {rnd.r(-.8f, .8f) * h.x, rnd.r(-.8f, .8f) * h.y, rnd.r(-.8f, .8f) * h.z}), rnd.chance(.5f) ? b.q : anyTurn(), b.v + push * .03f + rnd.dir() * 2.f + vec3{0, up * rnd.r(.5f, 2), 0}, rnd.dir() * 7.f);
  };
  const float m = 1;
  switch (q.kind) {
    case P_BENCH: toss(BT_SLAT, 9), toss(BT_PLANK, 2), snd.at(SX_SPLINTER, b.p, m); break;
    case P_BIN: toss(BT_SHEET, 2), toss(BT_CAN, 5), toss(BT_NEWS, 4), snd.at(SX_CLANK, b.p, m, .8f); break;
    case P_PHONE: toss(BT_SHEET, 3), toss(BT_GLASS, 2), snd.at(SX_CLANK, b.p, m, .7f), snd.at(SX_CASH, b.p, .5f), fxSparks(b.p, {0, 0, 1}, 1.5f); break;
    case P_SODA: toss(BT_SHEET, 6), toss(BT_CAN, 18, 2), toss(BT_GLASS, 3), snd.at(SX_CRASH, b.p, m), snd.at(SX_CASH, b.p, .6f), fxSparks(b.p, {0, 1, 0}, 3), addJet(b.p - vec3{0, h.y * .6f, 0}, {0, 1, .4f}, 1, 5); break;
    case P_SNACK: toss(BT_SHEET, 6), toss(BT_GLASS, 9), toss(BT_NEWS, 5), snd.at(SX_GLASS, b.p, m), snd.at(SX_CRASH, b.p, .8f), fxSparks(b.p, {0, 1, 0}, 3); break;
    case P_NEWS: toss(BT_NEWS, 9, 2.5f), snd.at(SX_FLUTTER, b.p, .8f); break;
    case P_CART: toss(BT_SHEET, 3), toss(BT_SLAT, 3), toss(BT_CAN, 2), snd.at(SX_CLANK, b.p, m), addJet(b.p, {0, 1, 0}, 1, 1.5f); break;
    case P_CASE: toss(BT_NEWS, 3, 2), toss(BT_SHEET, 1), snd.at(SX_THUD, b.p, .8f); break;
    case P_HORSE: toss(BT_PLANK, 2), toss(BT_SLAT, 4), snd.at(SX_SPLINTER, b.p, m); break;
    case P_CONE: break;
    case P_TURN: toss(BT_SHEET, 5), toss(BT_PIPE, 1), snd.at(SX_CRASH, b.p, m, 1.1f), snd.at(SX_CASH, b.p, .6f), fxSparks(b.p, {0, 1, 0}, 2); break;
    case P_DUCT: toss(BT_SHEET, 11), toss(BT_IRON, 3), snd.at(SX_CRASH, b.p, .9f, 1.4f), snd.at(SX_CLANK, b.p, 1.2f, .6f), fxDust(b.p, {0, -.6f, 0}, {.32f, .30f, .27f}, 1.6f, 3), ratOut(b.p); break;
    case P_BOOTH: addBlaze(b.p, rnd.r(30, 45), 1.1f), toss(BT_SHEET, 9), toss(BT_PLANK, 9), toss(BT_GLASS, 12), toss(BT_NEWS, 6), snd.at(SX_CRASH, b.p, 1.4f), snd.at(SX_GLASS, b.p, 1.2f), fxDust(b.p, {0, .4f, 0}, {.5f, .47f, .4f}, 1.6f, 3); break;
    case P_DRUM:
    case P_TANK:
      toss(BT_SHEET, 5, 3);
      addBlaze(b.p, rnd.r(28, 45), rnd.r(.9f, 1.3f));
      if (fuseN < 8) fuses[fuseN++] = {b.p, rnd.r(.03f, .22f), q.kind == P_DRUM ? 4.6f : 3.8f, q.kind == P_DRUM ? 1.15f : .9f};
      break;
    case P_TUBE: case P_WORK: toss(BT_SHEET, 2), snd.at(SX_CLANK, b.p, .8f, 1.1f); break;
    case P_GLOBE: toss(BT_GLASS, 12), toss(BT_PIPE, 2), toss(BT_IRON, 3), snd.at(SX_GLASS, b.p, 1.3f, .8f); break;
    case P_SIGN: case P_MAP: toss(BT_SHEET, 2), snd.at(SX_CLANK, b.p, .8f); break;
    case P_SCAF: toss(BT_PIPE, 10), toss(BT_PLANK, 7), snd.at(SX_CRASH, b.p, 1.3f, .9f); break;
    case P_BOARD: toss(BT_PLANK, 4), snd.at(SX_SPLINTER, b.p, m); break;
    case P_GRATE: toss(BT_SHEET, 2), snd.at(SX_CLANK, b.p, 1, .7f); break;
  }
}

// ---- columns ----
static void ibeam(MB &b, float H, float half, unsigned paint) {  // riveted plates, painted every ten years since 1904
  const float f = .012f, w = half, d = half * 1.1f;
  b.st = S(paint, M_STEEL, .42f, 0, .06f);
  b.box({0, H * .5f, d}, {w, H * .5f, f});
  b.box({0, H * .5f, -d}, {w, H * .5f, f});
  b.box({0, H * .5f, 0}, {.011f, H * .5f, d});
  for (float s : {-1.f, 1.f})
    for (float t : {-1.f, 1.f}) b.box({s * .035f, H * .5f, t * (d - .04f)}, {.024f, H * .5f, .028f});
  b.box({0, .012f, 0}, {w * 1.9f, .012f, d * 1.8f});
  for (float s : {-1.f, 1.f}) {  // gussets at the foot and brackets at the head
    b.box({0, .2f, s * (d + .018f)}, {w * 1.25f, .2f, .008f});
    b.box({0, H - .22f, s * (d + .018f)}, {w * 1.35f, .22f, .008f});
  }
  b.box({0, H - .02f, 0}, {w * 1.9f, .02f, d * 1.8f});
  for(float side:{-1.f,1.f}){
    b.st=S(0x0f1226,M_METAL,.28f);
    b.box({side*.063f,H*.5f,0},{.012f,H*.41f,d*.62f});
    b.st=S(art.trim,M_GLOW,.38f,.46f);
    b.box({side*.079f,H*.51f,0},{.006f,H*.35f,.012f});
    b.box({0,H-.57f,side*(d+.018f)},{w*.68f,.18f,.008f});
    for(int k=0;k<3;++k)b.box({0,.48f+.066f*k,side*(d+.019f)},{w*.72f,.018f,.008f});
    b.st=S(art.main_,M_GLOW,.4f,.78f);
    b.box({0,H*.5f,side*(d+.016f)},{.013f,H*.26f,.006f});
  }
  b.st = S(paint, M_PLAIN, .82f);  // rivets keep the paint dull: small bright points would sparkle from the other end of the platform
  for (float s : {-1.f, 1.f})
    for (float x : {-.72f, .72f})
      for (float y = .08f; y < H; y += y < .4f || y > H - .5f ? .075f : .15f) {
        const bool foot = y < .4f || y > H - .44f;
        const float z = s * (d + (foot ? .026f : f));
        const uint32_t o = b.vert({x * w, y, z + s * .012f}, {0, 0, s}, {x * w, y});
        for (int k = 0; k < 6; k++) b.vert({x * w + cosf(k * TAU / 6) * .017f, y + sinf(k * TAU / 6) * .017f, z}, norm(vec3{cosf(k * TAU / 6), sinf(k * TAU / 6), s * .8f}), {x * w + cosf(k * TAU / 6) * .017f, y + sinf(k * TAU / 6) * .017f});
        for (int k = 0; k < 6; k++) b.tri(o, o + 1 + k, o + 1 + (k + 1) % 6);
      }
}
static void columnBent(Column &c) {  // the same column with a kink where it was hit
  Mesh m;
  MB b(&m);
  ibeam(b, c.top, c.half, art.steel);
  // finer rings so that it can bow: only the long plates matter, they are cut into slices
  Mesh f;
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    Vtx v[3] = {m.v[m.i[t]], m.v[m.i[t + 1]], m.v[m.i[t + 2]]};
    const float lo = std::min(v[0].p.y, std::min(v[1].p.y, v[2].p.y)), hi = std::max(v[0].p.y, std::max(v[1].p.y, v[2].p.y));
    const int n = hi - lo > 1 ? 14 : 1;
    if (n == 1) {
      for (auto &q : v) f.i.push_back((uint32_t)f.v.size()), f.v.push_back(q);
      continue;
    }
    for (int s = 0; s < n; s++) {  // clip the triangle to a slice
      const float a = lo + (hi - lo) * s / n, e = lo + (hi - lo) * (s + 1) / n;
      std::vector<Vtx> p(v, v + 3), q;
      for (int side = 0; side < 2; side++) {
        q.clear();
        for (size_t i = 0; i < p.size(); i++) {
          const Vtx &A = p[i], &B = p[(i + 1) % p.size()];
          const float da = side ? e - A.p.y : A.p.y - a, db = side ? e - B.p.y : B.p.y - a;
          if (da >= 0) q.push_back(A);
          if ((da < 0) != (db < 0)) {
            Vtx M = A;
            const float k = da / (da - db);
            M.p = lerpM(A.p, B.p, k);
            M.uv = {lerpM(A.uv.x, B.uv.x, k), lerpM(A.uv.y, B.uv.y, k)};
            q.push_back(M);
          }
        }
        p = q;
      }
      for (size_t i = 1; i + 1 < p.size(); i++)
        for (size_t j : {(size_t)0, i, i + 1}) f.i.push_back((uint32_t)f.v.size()), f.v.push_back(p[j]);
    }
  }
  for (Vtx &v : f.v) {
    const float k = sinf(PI * sat(v.p.y / c.top));
    v.p += c.lean * (k * k) + c.p;
  }
  stSend(c.g, f);
  c.bent = true;
}
static void crushUnder(vec3 p, float r, float dmg) {  // something heavy comes down there
  hordeBlast(p, r, dmg, 3, -1);
  const vec3 e = me.p - p;
  if (len(flat(e)) < r * .8f && fabsf(e.y) < 2.2f) hurtMe(34, p + vec3{0, 3, 0}, -1);
}
static void ceilingDown(vec3 p, float r, float force);
static void dropColumn(Column &c, vec3 push) {
  if (!c.up) return;
  c.up = false;
  stFlowOld = true;
  space.remove(c.body);
  c.body = 0;
  if (c.tiled)
    for (int i : slabs[c.slab].panel) {
      Panel &p = panels[i];
      for (int r = 0; r < p.nv; r++)
        if (r > 3 + rnd.i(4))
          for (int k = 0; k <= p.nu; k++) {
            uint8_t &s = cells[p.at + r * (p.nu + 1) + k];
            if (s < CE_BED && rnd.chance(.25f)) addChip(shardKind(tileLook(p, r, std::min(k * 2, p.nu * 2 - 1))), cellAt(p, p.at + r * (p.nu + 1) + k, .05f), push * .02f + scatter(p.n, .8f) * 2.f);
            s = CE_GONE;
          }
      slabs[c.slab].dirty = true;
    }
  for (float y = .5f; y < c.top; y += c.tiled ? .42f : 1.1f) {
    const vec3 q = c.p + vec3{rnd.r(-.1f, .1f), y, rnd.r(-.1f, .1f)};
    addBit(c.tiled ? (rnd.chance(.6f) ? BT_LUMP3 : BT_LUMP2) : BT_BEAM, q, c.tiled ? anyTurn() : qbasis({0, 1, 0}, {1, 0, 0}), push * .012f + rnd.dir() * .8f, rnd.dir() * 1.5f);
    if (c.tiled) addBit(BT_IRON, q, anyTurn(), rnd.dir() * 2.f, rnd.dir() * 5.f);
  }
  owed += c.tiled ? 6400 : 8800, owedAt = c.p + vec3{0, 1.5f, 0};
  snd.at(SX_RUBBLE, c.p, 1.6f, .9f), snd.at(SX_CRASH, c.p, 1.2f, .7f);
  fxDust(c.p + vec3{0, 1, 0}, {0, .5f, 0}, {.52f, .49f, .43f}, 2.6f, 5);
  ceilingDown({c.p.x, c.top, c.p.z - (c.p.z < MID_Z - .5f ? .9f : 0)}, 1.7f, 1);
  me.shake = std::max(me.shake, sat(1.2f - len(me.p - c.p) / 14));
}
static void hurtColumn(int i, float dmg, vec3 push, vec3 at) {
  Column &c = cols[i];
  if (!c.up) return;
  c.hp -= dmg;
  if (c.hp <= 0) {
    dropColumn(c, push);
  } else if (!c.tiled && dmg > 45) {
    vec3 d = flat(push);
    c.lean += norm(len(d) > .01f ? d : vec3{1, 0, 0}) * std::min(.34f, dmg * .0016f);
    if (len(c.lean) > .6f) c.lean = norm(c.lean) * .6f;
    columnBent(c);
    snd.at(SX_CLANK, at, 1.4f, .45f), snd.at(SX_GROAN, at, .8f, .6f);
  }
}
static void ceilingDown(vec3 p, float r, float force) {  // slabs, lamps and pipes above p come down
  bool some = false;
  for (int i = 0; i < (int)panels.size(); i++) {
    if (panels[i].look != LK_CEIL) continue;
    float x, y, d;
    if (!panels[i].find(p, x, y, d) && (x < -r || x > panels[i].nu * panels[i].tw + r || y < 0 || y > panels[i].nv * panels[i].th)) continue;
    if (fabsf(d) > 1.6f) continue;
    if ((r > .5f ? crater(i, x, y, r * rnd.r(.75f, 1.05f), .8f, {0, -1, 0}, .5f) : strike(i, x, y, r, .9f, {0, -1, 0}, .5f)) > 3) some = true;
  }
  for (int k = 0; k < (some ? 4 : 1); k++) {
    const vec3 q = p + vec3{rnd.r(-.7f, .7f) * r, -.25f - k * .12f, rnd.r(-.7f, .7f) * r};
    addBit(k % 2 ? BT_LUMP2 : BT_SLAB, {q.x, std::min(q.y, ceilAt(q.z) - .2f), q.z}, qaxis(rnd.dir(), rnd.r(0, .5f)), {rnd.r(-.4f, .4f), -1.5f, rnd.r(-.4f, .4f)}, rnd.dir() * 2.f);
  }
  if (some) {
    owed += 900, owedAt = p;
    snd.at(SX_RUBBLE, p, 1.2f, 1.1f);
    for (int k = 0; k < 3; k++) fxDust(p + vec3{rnd.r(-1, 1), -.4f - k, rnd.r(-1, 1)}, {0, -1.6f, 0}, {.55f, .52f, .46f}, 1.5f, 3.5f);
    crushUnder({p.x, floorAt(p - vec3{0, 3, 0}), p.z}, r, 130 * force);
  }
  for (int i = 0; i < propN; i++) {
    Prop &q = props[i];
    if (q.on && (q.rope[0] || q.rope[1]) && q.kind != P_PHONE)
      for (int k = 0; k < 2; k++)
        if (uint32_t &j = q.rope[k]; j && len(flat(q.hang[k] - p)) < r + .3f && rnd.chance(.75f)) space.cut(j), j = 0;
  }
}

// ---- the regulars ----
struct Rat {
  vec3 p;
  float yaw = 0, v = 0, t = 0, ph = 0;  // v: how fast it runs, t: until it makes up its mind again
  int lane = 0;
  bool on = false;
};
static Rat rats[9];
static GpuMesh ratMesh;
static float ratZ(int lane) { return lane == 0 ? BACK_Z + .13f : lane == 1 ? EDGE_Z + .25f : lane == 2 ? MID_Z - .32f : lane == 3 ? TRACK_Z : EDGE_Z - .85f; }
static float ratY(int lane) { return lane == 0 || lane == 4 ? 0 : BED_Y + .02f; }
static void ratsOpen(Rng &r) {
  if (!ratMesh.n) {
    Mesh m;
    MB b(&m);
    b.st = S(0x3a3029, M_CLOTH, .9f);
    b.ball({0, .045f, 0}, {.085f, .042f, .038f}, 10, 6), b.ball({-.05f, .05f, 0}, {.055f, .046f, .045f}, 9, 6), b.ball({.095f, .05f, 0}, {.042f, .028f, .025f}, 8, 5);
    b.st = S(0x8a6a60, M_PLAIN, .7f);
    b.ball({.137f, .046f, 0}, {.012f, .01f, .01f}, 5, 4);
    for (float s : {-1.f, 1.f}) b.ball({.075f, .078f, s * .022f}, {.006f, .014f, .013f}, 6, 4);
    b.cyl({-.095f, .04f, 0}, {-.18f, .014f, .02f}, .007f, .005f, 5, false), b.cyl({-.18f, .014f, .02f}, {-.29f, .008f, -.02f}, .005f, .002f, 5, false);
    b.st = S(0x050505, M_PLAIN, .1f);
    for (float s : {-1.f, 1.f}) b.ball({.112f, .06f, s * .019f}, {.005f, .005f, .004f}, 5, 4);
    ratMesh.upload(m);
  }
  for (int i = 0; i < 9; i++) {
    Rat &q = rats[i];
    q = Rat();
    static const int LANE[9] = {0, 4, 1, 0, 2, 0, 3, 4, 0};  // most of them where one sees them
    q.on = i < 8, q.lane = LANE[i], q.p = {r.r(-44, 44), ratY(q.lane), ratZ(q.lane)}, q.yaw = r.chance(.5f) ? 0 : PI, q.t = r.r(0, 3);
  }
}
static void ratOut(vec3 p) {  // one that lived in there
  for (Rat &q : rats)
    if (!q.on) {
      q = Rat();
      q.on = true, q.lane = 0, q.p = p, q.v = 3.4f, q.t = 2, q.yaw = rnd.chance(.5f) ? 0 : PI;
      snd.at(SX_RAT, p, .9f);
      return;
    }
}
static void ratDies(Rat &q, vec3 d) {
  q.on = false;
  fxBlood(q.p + vec3{0, .05f, 0}, norm(vec3{d.x, 0, d.z} * .4f + vec3{0, .3f, 0}), .7f);
  snd.at(SX_RAT, q.p, 1.2f, 1.25f);
}
static void ratsScared(vec3 p, float r) {
  for (Rat &q : rats)
    if (q.on && len(q.p - p) < r) q.v = rnd.r(3, 4.4f), q.t = rnd.r(1.2f, 3), q.yaw = q.p.x > p.x ? 0 : PI;
}
static void ratsShot(vec3 a, vec3 b) {  // a bullet went from a to b
  const vec3 e = b - a;
  const float L = std::max(.01f, dot(e, e));
  for (Rat &q : rats)
    if (q.on)
      if (const vec3 c = q.p + vec3{0, .05f, 0}; len(a + e * sat(dot(c - a, e) / L) - c) < .11f) ratDies(q, e);
  ratsScared(b, 5);
}
static void ratsTick(float dt) {
  for (Rat &q : rats) {
    if (!q.on) continue;
    const float far_ = len(q.p - me.p);
    if (far_ < 3.2f && q.v < 2.5f) q.v = rnd.r(2.8f, 4), q.t = rnd.r(1, 2.5f), q.yaw = q.p.x > me.p.x ? 0 : PI, snd.at(SX_RAT, q.p, .5f, rnd.r(.9f, 1.2f));
    if ((q.t -= dt) < 0) {
      q.v = rnd.chance(.55f) ? 0 : rnd.r(.8f, 2.4f), q.t = q.v > 0 ? rnd.r(.5f, 3) : rnd.r(.6f, 5);
      if (rnd.chance(.25f)) q.yaw = q.yaw > 1 ? 0 : PI;
    }
    const float s = q.yaw > 1 ? -1.f : 1.f;
    q.p.x += s * q.v * dt, q.ph += q.v * dt * 24;
    if (fabsf(q.p.x) > 46) q.yaw = q.p.x > 0 ? PI : 0;
    const float z = ratZ(q.lane), y = ratY(q.lane);
    q.p.z += clampf(z - q.p.z, -2 * dt, 2 * dt), q.p.y = std::max(y, q.p.y - 5 * dt);
    if (q.lane == 3 && trainState() != TR_NONE) q.lane = 2;  // the train is coming
  }
}
static void ratsDraw(vec3 eye) {
  for (const Rat &q : rats)
    if (q.on && len(q.p - eye) < 28) {
      const bool sits = q.v <= 0;
      R.inst(&ratMesh, mTrans(q.p + vec3{0, sits ? .004f * sinf(stClock * 9 + q.p.x) : .012f * fabsf(sinf(q.ph)), 0}) * mQuat(qmul(turned(q.yaw), qaxis({0, 0, 1}, sits ? .12f + .1f * sinf(stClock * 1.3f + q.p.x) : .08f * sinf(q.ph)))));
    }
}

// ---- what the guns call ----
static void pipeHit(vec3 p, vec3 d) {
  for (const Pipe &q : pipes) {
    const vec3 e = q.b - q.a;
    const float t = sat(dot(p - q.a, e) / dot(e, e));
    const vec3 on = q.a + e * t;
    if (len(p - on) > q.r + .14f) continue;
    addJet(on - d * (q.r + .02f), norm(-d + vec3{0, -.3f, 0} + rnd.dir() * .3f), q.kind, rnd.r(9, 26));
    snd.at(SX_CLANK, on, .8f, 1.4f), snd.at(SX_SPRAY, on, .9f, q.kind ? .7f : 1.2f);
    owed += 140, owedAt = on;
    return;
  }
}
void stationShot(const phys::Hit &h, vec3 d, int arm, float power) {
  if (arm != AR_BAT) ratsShot(me.eye(), h.p);
  const float r = arm == AR_SHOTGUN ? .085f : arm == AR_RAIL ? .42f : arm == AR_BAT ? .16f : .012f + .05f * power;
  if (h.user == U_SHARD) {
    space.push(h.id, d * (power * 2.2f), h.p);
    fxTile(h.p, h.n, {.6f, .56f, .5f}, .4f);
    return;
  }
  if (h.user == U_PROP) {
    if (h.sub < 0 || h.sub >= propN || !props[h.sub].on) return;
    const int k = props[h.sub].kind;
    const bool wood = k == P_BENCH || k == P_HORSE || k == P_BOARD || k == P_NEWS || k == P_CASE;
    if (wood)
      fxTile(h.p, h.n, {.45f, .31f, .18f}, .8f), snd.at(SX_SPLINTER, h.p, .5f, rnd.r(1.1f, 1.4f));
    else
      fxSparks(h.p, h.n, .8f), snd.at(SX_CLANK, h.p, .5f, rnd.r(1.1f, 1.6f));
    fxDecal(DC_HOLE, h.p, h.n, .045f);
    hurtProp(h.sub, h.p, d * (power * 26), arm == AR_BAT ? 26 : arm == AR_RAIL ? 120 : 11 * power);
    return;
  }
  if (h.sub >= 1000 && h.sub < 1000 + colN && !cols[h.sub - 1000].tiled) {
    fxSparks(h.p, h.n, 1.1f);
    fxDecal(DC_HOLE, h.p, h.n, .05f);
    if (rnd.chance(.6f)) snd.at(SX_RICO, h.p, .6f, rnd.r(.8f, 1.2f));
    snd.at(SX_CLANK, h.p, .45f, rnd.r(.9f, 1.3f));
    if (arm == AR_RAIL) hurtColumn(h.sub - 1000, 70, d * 80.f, h.p);
    return;
  }
  float x, y;
  const int i = panelAt(h.p, h.n, x, y);
  pipeHit(h.p, d);
  if (i < 0) {
    fxTile(h.p, h.n, {.42f, .4f, .36f}, .8f);
    fxDecal(DC_HOLE, h.p, h.n, .05f);
    if (rnd.chance(.35f)) snd.at(SX_RICO, h.p, .5f, rnd.r(.8f, 1.2f));
    return;
  }
  const Panel &p = panels[i];
  int row = stClamp((int)(y / p.th), 0, p.nv - 1);
  const int look = tileLook(p, row, stClamp((int)(x / p.tw * 2), 0, p.nu * 2 - 1));
  const int got = strike(i, x, y, r, arm == AR_RAIL ? 1.1f : arm == AR_SHOTGUN ? .45f : .30f * power, h.n * 1.4f + (d - h.n * (2 * dot(d, h.n))) * 1.2f, std::min(1.f, .28f * power));
  fxTile(h.p, h.n, got ? shardCol(look) : p.look == LK_WALL || p.look == LK_FAR ? vec3{.52f, .33f, .26f} : vec3{.5f, .47f, .42f}, got ? 1 + .3f * got : .8f);
  if (got)
    fxWipe(h.p, r + .05f);
  else if (p.look != LK_CEIL)
    fxDecal(DC_HOLE, h.p - h.n * .012f, h.n, .04f);
  snd.at(got ? SX_CHIP : SX_DEBRIS, h.p, got ? .75f : .3f, rnd.r(.85f, 1.25f));
  if (p.look == LK_PILLAR)
    for (int c = 0; c < colN; c++)
      if (cols[c].slab == p.slab) hurtColumn(c, got * .9f + 2 * power, d * 30.f, h.p);
}
void stationBlast(vec3 p, float r, float power) {
  const float R = std::min(2.6f, r * .36f * sqrtf(std::max(.1f, power)));
  stFlash = p, stFlashT = .3f;
  for (Rat &q : rats)
    if (q.on && len(q.p - p) < r * .7f) ratDies(q, q.p - p);
  ratsScared(p, 16);
  for (int i = 0; i < (int)panels.size(); i++) {
    float x, y, d;
    const bool in = panels[i].find(p, x, y, d);
    const float w = panels[i].nu * panels[i].tw, h = panels[i].nv * panels[i].th;
    if (d < -.6f || d > R * 1.5f || (!in && (x < -R || x > w + R || y < -R || y > h + R))) continue;
    const float k = 1 - std::max(0.f, d) / (R * 1.5f), q = R * sqrtf(std::max(0.f, k));
    const vec3 n = panels[i].out(clampf(y, 0, h));
    const Look what = panels[i].look;
    if (q > .4f)
      crater(i, x, y, what == LK_PILLAR ? std::min(q, .95f) : what == LK_FLOOR ? q * .8f : q, power * (.35f + .75f * k), n * (2.6f * power * k) + vec3{0, 1.2f * k, 0}, 1.1f * k);
    else if (q > .05f)
      strike(i, x, y, q, 1.25f * power * k, n * (2.6f * power * k) + vec3{0, 1.2f * k, 0}, 1.1f * k);
    for (int s = 0; s < 14; s++) {  // fragments that hit far off
      const float a = rnd.r(0, TAU), f = rnd.r(1, 2.4f) * R;
      const float sx = x + cosf(a) * f, sy = y + sinf(a) * f;
      if (sx > 0 && sx < w && sy > 0 && sy < h) strike(i, sx, sy, .02f, 0, n * 1.6f, .3f);
    }
    if (q > .2f) fxDust(panels[i].pos(clampf(x, 0, w), clampf(y, 0, h), .2f), n * 1.4f, {.58f, .55f, .49f}, q * 1.3f, 3.2f), fxWipe(panels[i].pos(clampf(x, 0, w), clampf(y, 0, h), 0), q);
  }
  for (int i = 0; i < colN; i++) {
    const vec3 on = {cols[i].p.x, clampf(p.y, cols[i].p.y, cols[i].p.y + cols[i].top), cols[i].p.z};
    const float d = std::max(0.f, len(on - p) - cols[i].half);
    if (cols[i].up && d < r * .7f) hurtColumn(i, 190 * power * (1 - d / (r * .7f)), (on - p) * 40.f, on);
  }
  for (int i = 0; i < propN; i++) {
    if (!props[i].on) continue;
    const phys::Body b = space.get(props[i].body);
    const float d = std::max(0.f, len(b.p - p) - propArt[props[i].kind].half.x * .6f);
    if (d < r) hurtProp(i, b.p, norm(b.p - p + vec3{0, .4f, 0}) * (160 * power * (1 - d / r)), 150 * power * (1 - d / r));
  }
  if (p.y > 2 && p.z < EDGE_Z) ceilingDown({p.x, ceilAt(p.z), p.z}, R, power);
  for (const Pipe &q : pipes) {
    const vec3 e = q.b - q.a, on = q.a + e * sat(dot(p - q.a, e) / dot(e, e));
    if (len(on - p) < R * 1.1f && rnd.chance(.7f)) pipeHit(on, norm(on - p + vec3{0, 0, 1e-3f})), addBit(BT_PIPE, on + rnd.dir() * .1f, anyTurn(), norm(p - on) * 2.f, rnd.dir() * 3.f);
  }
  trimCut(p, R);
  if (p.y < 1.1f) {  // what lay on the floor goes with the floor
    for (int i = 0; i < stainN; i++)
      if (len(flat(stains[i].p - p)) < R * .9f) stains[i--] = stains[--stainN];
    if (p.z < EDGE_Z) puddlesGone(p, R * .8f);
  }
  if (power > .7f) {
    for (Breach &h : breaches)  // the wall is thin there: a rocket goes right through
      if (!h.open && p.z < BACK_Z + 1 && p.y < 3 && fabsf(panels[h.panel].o.x + h.x - p.x) < 1.1f) breakOpen(h, true);
    if (rnd.chance(.35f)) addBlaze({p.x + rnd.r(-.5f, .5f), 0, clampf(p.z + rnd.r(-.3f, .6f), BACK_Z + .5f, FAR_Z - .5f)}, rnd.r(25, 40), rnd.r(.6f, 1.05f));
  }
  chipsFly(p, r * .8f, power);
  snd.at(SX_DEBRIS, p, 1.3f, .8f), snd.at(SX_CHIP, p, 1.2f, .7f);
}
bool stationSaw(const phys::Hit &h, vec3 d, float dt) {
  static float grind = 0;
  if ((grind += dt) < .03f) return true;
  grind = 0;
  if (h.user == U_PROP) {
    if (h.sub >= 0 && h.sub < propN && props[h.sub].on) {
      fxSparks(h.p, h.n, .5f);
      hurtProp(h.sub, h.p, d * 6.f, 5);
    }
    return true;
  }
  if (h.user == U_SHARD) {
    space.push(h.id, rnd.dir() * 3.f, h.p);
    return true;
  }
  if (rnd.chance(.5f)) fxSparks(h.p, h.n, 1);
  if (h.sub >= 1000 && h.sub < 1000 + colN && !cols[h.sub - 1000].tiled) {
    Column &c = cols[h.sub - 1000];
    const float was = c.hp;
    static int cut = 0;
    if (++cut % 4 == 0) fxDecal(DC_HOLE, h.p + rnd.dir() * .02f, h.n, .05f, {.8f, .5f, .3f});  // a bright slot that grows
    hurtColumn(h.sub - 1000, 1.7f, d * 60.f, h.p);
    for (float at : {150.f, 60.f})
      if (c.up && was > at && c.hp <= at) c.lean += norm(flat(d) + vec3{1e-4f, 0, 0}) * .13f, columnBent(c), snd.at(SX_GROAN, h.p, 1.1f, .7f), me.shake = std::max(me.shake, .3f);  // fair warning
    return false;
  }
  float x, y;
  const int i = panelAt(h.p, h.n, x, y);
  if (i < 0) return false;
  const int got = strike(i, x, y, .05f, .55f, h.n * 2.f + rnd.dir() * 1.4f, .5f);
  if (got || rnd.chance(.25f)) fxTile(h.p, h.n, {.6f, .55f, .47f}, got ? .9f : .3f);  // he must still see what he cuts
  if (got) snd.at(SX_CHIP, h.p, .5f, rnd.r(1.1f, 1.5f));
  if (panels[i].look == LK_PILLAR)
    for (int c = 0; c < colN; c++)
      if (cols[c].slab == panels[i].slab) hurtColumn(c, got * .9f + 1.2f, d * 30.f, h.p);
  return true;
}

// ---- what they look like ----
static void propsBuild() {
  auto make = [](int k, vec3 half, float mass, float hp, int cost, const std::function<void(MB &, bool)> &f) {
    PropArt &a = propArt[k];
    a.half = half, a.mass = mass, a.hp = hp, a.cost = cost;
    for (int v = 0; v < 2; v++) {
      const bool two = isLamp(k) || k == P_BOOTH;
      if (v && !two) break;
      Mesh m;
      MB b(&m);
      b.X = mTrans({0, -half.y, 0});  // drawn standing on the ground, kept by the middle
      f(b, v);
      (v ? a.g2 : a.g).upload(m);
    }
  };
  const vec3 steel = rgb(art.steel);
  make(P_BENCH, {1.0f, .43f, .3f}, 48, 42, 380, [](MB &b, bool) {
    b.st = S(0x6b4322, M_WOOD, .5f);
    for (int i = 0; i < 4; i++) b.roundBox({0, .43f, -.12f + i * .115f}, {.98f, .016f, .048f}, .008f);
    for (int i = 0; i < 3; i++) b.roundBox({0, .55f + i * .12f, -.21f - i * .02f}, {.98f, .046f, .014f}, .007f);
    b.st = S(0x23282a, M_STEEL, .5f, 0, .1f);
    for (float x : {-.86f, 0.f, .86f}) {
      b.box({x, .2f, .2f}, {.025f, .2f, .03f}), b.box({x, .2f, -.18f}, {.025f, .2f, .03f}), b.box({x, .40f, .01f}, {.025f, .018f, .24f}), b.box({x, .62f, -.25f}, {.02f, .23f, .018f});
      b.box({x, .6f, .02f}, {.022f, .015f, .24f}), b.box({x, .5f, .24f}, {.02f, .1f, .015f});
    }
  });
  make(P_BIN, {.27f, .42f, .27f}, 13, 20, 60, [](MB &b, bool) {
    b.st = S(0x2f4a3a, M_STEEL, .5f, 0, .15f);
    for (int i = 0; i < 18; i++) {
      const float a = TAU * i / 18;
      b.cyl({cosf(a) * .2f, .02f, sinf(a) * .2f}, {cosf(a) * .265f, .82f, sinf(a) * .265f}, .007f, .007f, 4, false);
    }
    for (float y : {.03f, .3f, .58f, .83f})
      for (int i = 0; i < 14; i++) {
        const float a = TAU * i / 14, c = TAU * (i + 1) / 14, r = lerpM(.2f, .267f, y / .84f);
        b.cyl({cosf(a) * r, y, sinf(a) * r}, {cosf(c) * r, y, sinf(c) * r}, .009f, .009f, 4, false);
      }
    b.st = S(0x15171a, M_PLAIN, .35f);
    b.cyl({0, .03f, 0}, {0, .7f, 0}, .185f, .235f, 12);
    Rng r(5);
    static const unsigned c[] = {0xd8d2c0, 0xb3141b, 0xf0ece0, 0x6a8ab0, 0xc8a878};
    for (int i = 0; i < 11; i++) b.st = S(c[i % 5], M_PLAIN, .8f), b.roundBox({r.r(-.15f, .15f), .72f + r.r(0, .12f), r.r(-.15f, .15f)}, {r.r(.03f, .08f), r.r(.02f, .06f), r.r(.03f, .08f)}, .012f);
  });
  make(P_PHONE, {.29f, .46f, .2f}, 32, 30, 650, [](MB &b, bool) {
    b.st = S(0x9a9ea2, M_STEEL, .35f, 0, .9f);
    b.box({-.28f, .46f, 0}, {.01f, .46f, .2f}), b.box({.28f, .46f, 0}, {.01f, .46f, .2f}), b.box({0, .91f, 0}, {.29f, .012f, .2f}), b.box({0, .46f, -.19f}, {.28f, .46f, .01f}), b.box({0, .06f, -.02f}, {.28f, .012f, .16f});
    b.st = S(0x1c1e22, M_METAL, .4f, 0, .4f);
    b.roundBox({.02f, .5f, -.1f}, {.17f, .28f, .08f}, .015f);
    Kit::decal(b, {-.145f, .235f, -.018f}, {.33f, 0, 0}, {0, .53f, 0}, upPhone, .03f);
    Kit::decal(b, {-.27f, .8f, .202f}, {.54f, 0, 0}, {0, .11f, 0}, upTape, .02f);
  });
  auto vending = [](MB &b, vec4 uv, unsigned col, float glow) {
    b.st = S(col, M_METAL, .4f, 0, .2f);
    b.roundBox({0, .94f, -.02f}, {.46f, .9f, .36f}, .03f);
    b.st = S(0x101214, M_PLAIN, .6f);
    b.box({0, .03f, -.02f}, {.42f, .03f, .32f});
    Kit::decal(b, {-.44f, .08f, .345f}, {.88f, 0, 0}, {0, 1.72f, 0}, uv, glow);
  };
  make(P_SODA, {.46f, .92f, .38f}, 260, 95, 1900, [&](MB &b, bool) { vending(b, upSoda, 0xa01218, .16f); });
  make(P_SNACK, {.46f, .92f, .38f}, 240, 95, 1700, [&](MB &b, bool) { vending(b, upSnack, 0x2a2e38, .14f); });
  make(P_NEWS, {.2f, .17f, .26f}, 22, 12, 12, [](MB &b, bool) {
    Rng r(4);
    for (int i = 0; i < 9; i++) b.st = S(i % 3 ? 0xcfc9b6 : 0xb8b2a0, M_PLAIN, .95f), b.box({r.r(-.012f, .012f), .018f + i * .037f, r.r(-.012f, .012f)}, {.18f, .017f, .235f});
    Kit::decal(b, {-.17f, .334f, .225f}, {.34f, 0, 0}, {0, 0, -.45f}, upFront);
    b.st = S(0x3a62a0, M_PLAIN, .5f), b.box({0, .17f, 0}, {.184f, .172f, .008f});
  });
  make(P_CART, {.58f, .52f, .3f}, 26, 32, 140, [](MB &b, bool) {
    b.st = S(0xd8b020, M_PLAIN, .5f), b.roundBox({.24f, .34f, 0}, {.27f, .2f, .2f}, .04f);
    b.st = S(0x2a3a34, M_PLAIN, .2f), b.box({.24f, .5f, 0}, {.22f, .01f, .16f});
    b.st = S(0x3a3e42, M_PLAIN, .6f), b.box({0, .1f, 0}, {.56f, .02f, .24f});
    b.st = S(0x9a9ea2, M_METAL, .4f), b.cyl({-.54f, .1f, -.22f}, {-.54f, .98f, -.22f}, .014f, .014f, 6), b.cyl({-.54f, .1f, .22f}, {-.54f, .98f, .22f}, .014f, .014f, 6), b.cyl({-.54f, .98f, -.22f}, {-.54f, .98f, .22f}, .014f, .014f, 6);
    b.st = S(0x24508a, M_CLOTH, .9f), b.box({-.3f, .5f, 0}, {.17f, .34f, .18f});
    b.st = S(0x8a6a40, M_WOOD, .7f), b.cyl({.3f, .3f, .05f}, {.02f, 1.5f, -.1f}, .013f, .013f, 6);
    b.st = S(0xb8b4a4, M_CLOTH, .95f), b.ball({.3f, .47f, .05f}, {.12f, .06f, .1f}, 8, 5);
    b.st = S(0x17191b, M_RUBBER, .8f);
    for (float x : {-.46f, .46f})
      for (float z : {-.2f, .2f}) b.cyl({x, .05f, z - .02f}, {x, .05f, z + .02f}, .05f, .05f, 9);
    b.X = b.X * mAt({.24f, .56f, .21f}, 0);
    Kit::decal(b, {-.13f, -.26f, 0}, {.26f, 0, 0}, {0, .18f, 0}, upWet);
  });
  make(P_CASE, {.33f, .23f, .11f}, 11, 14, 40, [](MB &b, bool) {
    b.st = S(0x5a3420, M_CLOTH, .7f), b.roundBox({0, .21f, 0}, {.32f, .2f, .1f}, .03f);
    b.st = S(0xb09a60, M_METAL, .3f, 0, .8f);
    for (float x : {-.2f, .2f}) b.box({x, .3f, .1f}, {.02f, .03f, .012f});
    b.st = S(0x2a1a10, M_PLAIN, .5f), b.box({0, .44f, 0}, {.08f, .012f, .012f}), b.box({-.07f, .425f, 0}, {.01f, .02f, .012f}), b.box({.07f, .425f, 0}, {.01f, .02f, .012f});
    b.st = S(0x3a2214, M_PLAIN, .6f), b.box({0, .21f, 0}, {.03f, .203f, .103f});
  });
  make(P_HORSE, {.95f, .5f, .26f}, 19, 18, 90, [](MB &b, bool) {
    b.st = S(0x2a4a8a, M_WOOD, .6f), b.box({0, .84f, 0}, {.94f, .085f, .025f});
    b.st = S(0xd8d4c8, M_WOOD, .7f);
    for (float x : {-.72f, .72f})
      for (float z : {-1.f, 1.f}) b.cyl({x, 0, z * .25f}, {x, .95f, z * .02f}, .024f, .024f, 4);
    Kit::decal(b, {-.9f, .77f, .028f}, {1.8f, 0, 0}, {0, .14f, 0}, upTape);
    Kit::decal(b, {.9f, .77f, -.028f}, {-1.8f, 0, 0}, {0, .14f, 0}, upTape);
  });
  make(P_CONE, {.17f, .34f, .17f}, 3, 30, 10, [](MB &b, bool) {
    b.st = S(0xd8501a, M_PLAIN, .6f), b.box({0, .012f, 0}, {.17f, .012f, .17f}), b.cyl({0, .02f, 0}, {0, .68f, 0}, .125f, .025f, 12);
    b.st = S(0xf0f0ea, M_PLAIN, .4f), b.cyl({0, .33f, 0}, {0, .47f, 0}, .0785f, .0585f, 12, false);
  });
  make(P_TURN, {.14f, .5f, .55f}, 130, 70, 2100, [](MB &b, bool) {
    b.st = S(0x334577, M_STEEL, .3f, 0, .95f), b.roundBox({0, .48f, 0}, {.13f, .48f, .52f}, .05f);
    b.st = S(0x2a2c2e, M_METAL, .5f), b.box({0, .965f, .2f}, {.1f, .012f, .2f});
    b.st = S(0xc8a040, M_METAL, .3f, 0, .9f), b.box({.0f, .98f, .3f}, {.012f, .004f, .03f});
    for(float side:{-1.f,1.f}){
      b.st=S(0x111931,M_METAL,.25f);
      b.box({0,.69f,side*.525f},{.104f,.22f,.012f});
      b.st=S(0x18faff,M_GLOW,.28f,.8f);
      b.box({0,.895f,side*.54f},{.090f,.012f,.004f});
      for(int i=-1;i<=1;i++) b.box({i*.034f,.8f-.024f*abs(i),side*.54f},{.017f,.012f,.004f});
      b.box({side*.105f,.96f,-.21f},{.008f,.009f,.22f});
    }
    b.st = S(0xb8bcc0, M_METAL, .2f, 0, .95f);
    for (int k = 0; k < 3; k++) {
      const float a = TAU * k / 3 + .5f;
      b.cyl({.14f, .8f, 0}, {.3f + (k == 0 ? .26f : 0), .8f + sinf(a) * .32f, cosf(a) * .32f}, .016f, .016f, 7);
    }
    b.st = S(0x60ff90, M_GLOW, .4f, .3f), b.ball({0, .9f, .53f}, {.02f, .02f, .008f}, 7, 4);
  });
  make(P_BOOTH, {1.05f, 1.25f, .85f}, 700, 150, 5200, [](MB &b, bool broke_) {
    b.st = S(0x121934, M_METAL, .55f), b.box({0, .5f, 0}, {1.05f, .5f, .85f}), b.box({0, 2.2f, 0}, {1.08f, .06f, .88f}), b.box({0, 2.36f, 0}, {1.0f, .12f, .8f});
    b.st = S(0x604cb2, M_METAL, .35f, 0, .8f), b.box({0, 1.02f, .06f}, {1.09f, .02f, .86f});
    for (float x : {-1.02f, -.34f, .34f, 1.02f})
      for (float z : {-.82f, .82f}) b.st = S(0x263068, M_METAL, .5f), b.box({x, 1.6f, z}, {.03f, .58f, .03f});
    for (float x : {-1.02f, 1.02f}) b.box({x, 1.6f, 0}, {.03f, .58f, .03f});
    for (int i = -2; i < 3; i++) b.st = S(0x9a7a40, M_METAL, .35f, 0, .8f), b.cyl({i * .12f, 1.04f, .83f}, {i * .12f, 1.5f, .83f}, .008f, .008f, 5, false);
    if (!broke_) {
      b.st = S(0x5ca4de, M_PANE, .06f);
      for (float z : {-.82f, .82f}) b.quad({-1.0f, 1.03f, z}, {1.0f, 1.03f, z}, {1.0f, 2.14f, z}, {-1.0f, 2.14f, z});
      for (float x : {-1.02f, 1.02f}) b.quad({x, 1.03f, -.8f}, {x, 1.03f, .8f}, {x, 2.14f, .8f}, {x, 2.14f, -.8f});
    }
    for(float side:{-1.f,1.f}){
      b.st=S(broke_?0x321848:0xff147b,M_GLOW,.25f,broke_?.06f:.72f);
      b.box({0,2.19f,side*.885f},{1.09f,.018f,.012f});
      b.box({side*1.085f,2.19f,0},{.013f,.018f,.876f});
      b.st=S(0x16e9ff,M_GLOW,.25f,broke_?.05f:.36f);
      b.box({0,.17f,side*.854f},{1.06f,.016f,.007f});
      b.box({side*1.06f,.17f,0},{.007f,.016f,.859f});
    }
    Kit::decal(b, {-.98f, 2.25f, .805f}, {1.96f, 0, 0}, {0, .24f, 0}, upBooth, .10f);
    b.st = S(0x4a4238, M_CLOTH, .9f), b.box({.1f, 1.2f, -.2f}, {.24f, .3f, .05f});  // the clerk's chair
    b.st = S(0x46f6ff, M_GLOW, .4f, .35f), b.box({0, 2.12f, 0}, {.3f, .012f, .06f});
    Kit::decal(b, {.2f, .15f, .853f}, {.55f, 0, 0}, {0, .74f, 0}, upPoster[8]);
  });
  make(P_DRUM, {.3f, .45f, .3f}, 45, 18, 240, [](MB &b, bool) {
    b.st = S(0xa8281a, M_STEEL, .45f, 0, .2f), b.cyl({0, 0, 0}, {0, .9f, 0}, .29f, .29f, 18);
    for (float y : {.02f, .31f, .6f, .88f}) b.cyl({0, y - .012f, 0}, {0, y + .012f, 0}, .302f, .302f, 18);
    b.st = S(0xf0c414, M_PLAIN, .5f), b.cyl({0, .38f, 0}, {0, .53f, 0}, .2935f, .2935f, 18, false);
    b.st = S(0x101010, M_PLAIN, .6f);
    for (int i = 0; i < 8; i++) b.box({cosf(i * TAU / 8) * .294f, .455f, sinf(i * TAU / 8) * .294f}, {.03f, .05f, .03f});
  });
  make(P_TANK, {.16f, .42f, .16f}, 24, 14, 160, [](MB &b, bool) {
    b.st = S(0xc8ccc4, M_STEEL, .4f, 0, .1f), b.cyl({0, .05f, 0}, {0, .6f, 0}, .155f, .155f, 14, false), b.ball({0, .6f, 0}, {.155f, .1f, .155f}, 14, 8), b.ball({0, .07f, 0}, {.155f, .07f, .155f}, 14, 6);
    b.st = S(0xb3141b, M_PLAIN, .4f), b.cyl({0, .3f, 0}, {0, .42f, 0}, .157f, .157f, 14, false);
    b.st = S(0xb08a40, M_METAL, .3f, 0, .8f), b.cyl({0, .68f, 0}, {0, .8f, 0}, .03f, .03f, 8), b.cyl({-.05f, .8f, 0}, {.05f, .8f, 0}, .014f, .014f, 6);
  });
  make(P_TUBE, {.78f, .07f, .12f}, 9, 6, 90, [](MB &b, bool out) {
    b.st = S(0xb8bab0, M_STEEL, .5f, 0, .2f), b.box({0, .1f, 0}, {.78f, .035f, .11f}), b.box({0, .07f, .12f}, {.78f, .03f, .006f}), b.box({0, .07f, -.12f}, {.78f, .03f, .006f}), b.box({-.77f, .07f, 0}, {.012f, .05f, .12f}), b.box({.77f, .07f, 0}, {.012f, .05f, .12f});
    for (float z : {-.055f, .055f}) b.st = out ? S(0x6a6e68, M_PLAIN, .3f) : S(0x49eaff, M_GLOW, .4f, .85f), b.cyl({-.74f, .035f, z}, {.74f, .035f, z}, .017f, .017f, 8, false);
    if (!out) b.st = S(0x70bfff, M_GLOW, .6f, .22f), b.quad({-.75f, .063f, .1f}, {-.75f, .063f, -.1f}, {.75f, .063f, -.1f}, {.75f, .063f, .1f});
  });
  make(P_GLOBE, {.55f, .4f, .55f}, 34, 20, 1400, [](MB &b, bool out) {
    b.st = S(0xb08a3c, M_METAL, .3f, 0, .9f), b.cyl({0, .3f, 0}, {0, .8f, 0}, .03f, .03f, 9), b.ball({0, .32f, 0}, {.09f, .07f, .09f}, 12, 7), b.ball({0, .2f, 0}, {.05f, .08f, .05f}, 10, 7);
    for (int i = 0; i < 18; i++) {
      const float a = TAU * i / 18, c = TAU * (i + 1) / 18;
      b.cyl({cosf(a) * .44f, .4f, sinf(a) * .44f}, {cosf(c) * .44f, .4f, sinf(c) * .44f}, .018f, .018f, 6, false);
    }
    for (int i = 0; i < 6; i++) {
      const float a = TAU * i / 6;
      const vec3 e{cosf(a) * .44f, .4f, sinf(a) * .44f};
      b.st = S(0xb08a3c, M_METAL, .3f, 0, .9f), b.cyl({0, .34f, 0}, e, .014f, .014f, 6, false), b.cyl(e, e + vec3{0, .1f, 0}, .035f, .05f, 8), b.cyl(e + vec3{0, .3f, 0}, vec3{0, .78f, 0}, .006f, .006f, 4, false);
      b.st = out ? S(0x8a8478, M_PLAIN, .4f) : S(0xff68ba, M_GLOW, .4f, .55f), b.ball(e + vec3{0, .2f, 0}, {.095f, .11f, .095f}, 12, 8);
    }
  });
  make(P_WORK, {.3f, .85f, .3f}, 9, 12, 180, [](MB &b, bool out) {
    b.st = S(0xd8a818, M_STEEL, .5f, 0, .1f);
    for (int k = 0; k < 3; k++) b.cyl({cosf(k * TAU / 3) * .3f, 0, sinf(k * TAU / 3) * .3f}, {0, .7f, 0}, .013f, .013f, 5);
    b.cyl({0, .6f, 0}, {0, 1.5f, 0}, .015f, .015f, 6), b.box({0, 1.5f, 0}, {.26f, .012f, .012f});
    for (float x : {-.15f, .15f}) b.st = S(0xd8a818, M_METAL, .5f), b.box({x, 1.58f, -.02f}, {.12f, .085f, .05f}), b.st = out ? S(0x3a3c38, M_PLAIN, .3f) : S(0xfff0c8, M_GLOW, .4f, 1), b.box({x, 1.58f, .034f}, {.1f, .065f, .004f});
  });
  make(P_BULB, {.09f, .12f, .09f}, 1.5f, 3, 25, [](MB &b, bool out) {
    b.st = S(0x2a2c2c, M_STEEL, .5f, 0, .3f), b.cyl({0, .15f, 0}, {0, .24f, 0}, .035f, .03f, 9);
    b.st = out ? S(0x55524a, M_PLAIN, .3f) : S(0x46f6ff, M_GLOW, .4f, .9f), b.ball({0, .1f, 0}, {.042f, .055f, .042f}, 10, 7);
    b.st = S(0x3a3c3c, M_STEEL, .5f, 0, .4f);
    for (int k = 0; k < 5; k++) b.cyl({cosf(k * TAU / 5) * .065f, .17f, sinf(k * TAU / 5) * .065f}, {cosf(k * TAU / 5) * .05f, .02f, sinf(k * TAU / 5) * .05f}, .004f, .004f, 4, false);
  });
  make(P_RED, {.1f, .11f, .1f}, 2, 3, 45, [](MB &b, bool out) {
    b.st = S(0x2a2c2c, M_STEEL, .5f, 0, .3f), b.cyl({0, .16f, 0}, {0, .22f, 0}, .1f, .1f, 12);
    b.st = out ? S(0x3a1210, M_PLAIN, .3f) : S(0xff2a14, M_GLOW, .4f, .8f), b.ball({0, .1f, 0}, {.075f, .09f, .075f}, 12, 8);
  });
  make(P_SIGN, {.72f, .185f, .025f}, 11, 26, 160, [](MB &b, bool) {
    b.st = S(0x1a1a1a, M_METAL, .5f), b.box({0, .185f, 0}, {.72f, .185f, .022f});
    for (float s : {-1.f, 1.f}) Kit::decal(b, {-.71f * s, .01f, .0235f * s}, {1.42f * s, 0, 0}, {0, .35f, 0}, upSign[stId], .37f);
  });
  make(P_SCAF, {1.0f, 1.45f, .55f}, 90, 60, 700, [](MB &b, bool) {
    b.st = S(0xb8bcb8, M_STEEL, .4f, 0, .4f);
    for (float x : {-.95f, .95f})
      for (float z : {-.5f, .5f}) b.cyl({x, 0, z}, {x, 2.9f, z}, .024f, .024f, 7);
    for (float y : {.25f, 1.4f, 2.86f}) {
      for (float z : {-.5f, .5f}) b.cyl({-.95f, y, z}, {.95f, y, z}, .018f, .018f, 6, false);
      for (float x : {-.95f, .95f}) b.cyl({x, y, -.5f}, {x, y, .5f}, .018f, .018f, 6, false);
    }
    for (float z : {-.5f, .5f}) b.cyl({-.95f, .25f, z}, {.95f, 1.4f, z}, .014f, .014f, 5, false), b.cyl({.95f, 1.4f, z}, {-.95f, 2.86f, z}, .014f, .014f, 5, false);
    b.st = S(0x9a7448, M_WOOD, .85f);
    for (int k = 0; k < 4; k++) b.box({0, 1.44f, -.36f + k * .24f}, {1.05f, .02f, .11f}), b.box({0, 2.89f, -.36f + k * .24f}, {1.05f - k * .05f, .02f, .11f});
    b.st = S(0xb04a20, M_CLOTH, .9f), b.box({.4f, 1.52f, .1f}, {.16f, .07f, .12f});
    b.st = S(0x9a9a92, M_PLAIN, .8f), b.cyl({-.4f, 1.46f, 0}, {-.4f, 1.74f, 0}, .12f, .14f, 10);
  });
  make(P_DUCT, {2.37f, .19f, .33f}, 46, 62, 480, [](MB &b, bool) {
    b.st = S(0x9a9c98, M_STEEL, .5f, 0, .5f);
    for (float x : {-1.19f, 1.19f}) b.roundBox({x, .19f, 0}, {1.17f, .165f, .3f}, .02f);
    for (float x : {-2.34f, 0.f, 2.34f}) b.box({x, .19f, 0}, {.025f, .19f, .33f});
    b.st = S(0x8a8c88, M_STEEL, .6f, 0, .7f);
    for (float x : {-1.7f, 1.7f}) b.box({x, .19f, 0}, {.02f, .187f, .318f});
    b.st = S(0x141414, M_PLAIN, .9f), b.box({1.1f, .022f, 0}, {.34f, .004f, .2f});
    b.st = S(0x7a7c78, M_STEEL, .5f, 0, .4f);
    for (int k = 0; k < 7; k++) b.box({.80f + k * .1f, .015f, 0}, {.012f, .008f, .2f});
  });
  make(P_MAP, {.52f, .66f, .03f}, 14, 16, 120, [](MB &b, bool) {
    b.st = S(0x8a8e92, M_STEEL, .35f, 0, .9f), b.box({0, .66f, 0}, {.52f, .66f, .022f});
    Kit::decal(b, {-.48f, .06f, .025f}, {.96f, 0, 0}, {0, 1.2f, 0}, upMap, .03f);
  });
  make(P_BOARD, {.6f, .75f, .04f}, 16, 22, 40, [](MB &b, bool) {  // boards nailed over something
    b.st = S(0x8a6a42, M_WOOD, .85f);
    Rng r(8);
    for (int i = 0; i < 5; i++) b.X = mTrans({0, -.75f + .16f + i * .29f, .01f * (i & 1)}) * mQuat(qaxis({0, 0, 1}, r.r(-.07f, .07f))), b.box({0, 0, 0}, {.6f, .1f, .012f});
  });
  make(P_GRATE, {.45f, .03f, .45f}, 18, 40, 80, [](MB &b, bool) {
    b.st = S(0x3a3e3e, M_STEEL, .6f, 0, .5f);
    for (int i = 0; i < 9; i++) b.box({-.42f + i * .105f, .03f, 0}, {.012f, .025f, .44f});
    for (float z : {-.43f, .43f}) b.box({0, .03f, z}, {.45f, .03f, .02f});
  });
  (void)steel;
}

// ---- the parts of a station that stay as they are ----
static uint32_t solid(vec3 lo, vec3 hi, int sub = 0) {
  phys::Spec s;
  s.user = U_STATION, s.sub = sub, s.friction = .8f;
  return space.box((hi - lo) * .5f, (lo + hi) * .5f, quat(), s);
}
static uint32_t endWall[2];  // across the tunnel at -TUNNEL_X and TUNNEL_X
void stationEnd(int side, bool open) {
  uint32_t &w = endWall[side];
  if (open == !w) return;
  const float a = side ? TUNNEL_X : -TUNNEL_X - .5f;
  if (open)
    space.remove(w), w = 0;
  else
    w = solid({a, BED_Y, 2}, {a + .5f, 5, 11});
}
static void pipeRun(MB &b, vec3 a, vec3 e, float r, unsigned col, float rust, int kind) {  // with flanges and brackets
  b.st = S(col, M_STEEL, .5f, 0, rust);
  b.cyl(a, e, r, r, 9, false);
  const vec3 d = norm(e - a);
  const float L = len(e - a);
  for (float t = 1.2f; t < L; t += 2.4f) b.cyl(a + d * (t - .03f), a + d * (t + .03f), r * 1.35f, r * 1.35f, 9);
  if (r > .035f) pipes.push_back({a, e, r, kind});
}
static void rubbish(MB &b, vec3 p, Rng &r) {
  static const unsigned c[] = {0xd8d2c0, 0xb3141b, 0xc8a878, 0x8a8478, 0x2f5a8a, 0xf0ece0};
  const int k = r.i(5);
  b.X = mAt(p, r.r(0, TAU));
  b.st = S(rgb(c[r.i(6)]) * r.r(.5f, .9f), M_PLAIN, .9f);
  if (k == 0)
    b.box({0, .006f, 0}, {.12f, .003f, .16f});
  else if (k == 1)
    b.cyl({-.055f, .033f, 0}, {.055f, .033f, 0}, .033f, .033f, 8);
  else if (k == 2)
    b.cyl({0, .04f, 0}, {.1f, .045f, 0}, .03f, .042f, 8);
  else
    b.roundBox({0, .02f, 0}, {r.r(.03f, .09f), .02f, r.r(.03f, .07f)}, .01f);
  b.X = mat4();
}
static void looseDraw(MB &b, vec3 eye) {
  for (int i = 0; i < stainN; i++) {
    const Stain &q = stains[i];
    if (len(q.p - eye) < 45) b.st = S(vec3{.8f, .8f, .8f}, M_SIGN, .3f), b.quadUV(q.p - q.u + q.w, q.p + q.u + q.w, q.p + q.u - q.w, q.p - q.u - q.w, upBlood[q.art]);
  }
  auto strip = [&](vec3 p0, vec3 p1, float t0, float t1) {
    const vec4 uv{lerpM(upTape.x, upTape.z, t0), upTape.y, lerpM(upTape.x, upTape.z, t1), upTape.w};
    const vec3 o{0, 0, -.004f}, h{0, .07f, 0};
    b.st = S(vec3{1, 1, 1}, M_SIGN, .5f, .02f), b.quadUV(p0, p1, p1 + h, p0 + h, uv), b.quadUV(p1 + o, p0 + o, p0 + o + h, p1 + o + h, uv);
  };
  for (int i = 0; i < tapeN; i++) {
    const Column &L = cols[tapes[i]], &Q = cols[tapes[i] + 1];
    if (len(L.p - eye) > 60) continue;
    const vec3 A = L.p + vec3{L.half, 1.05f, 0}, B = Q.p + vec3{-Q.half, 1.0f, 0};
    if (L.up && Q.up && !L.bent && !Q.bent)
      for (int k = 0; k < 6; k++) {
        const float t0 = k / 6.f, t1 = (k + 1) / 6.f;
        strip(lerpM(A, B, t0) - vec3{0, .16f * sinf(PI * t0), 0}, lerpM(A, B, t1) - vec3{0, .16f * sinf(PI * t1), 0}, t0, t1);
      }
    else  // torn: from each column that still stands an end trails to the floor
      for (int e = 0; e < 2; e++) {
        const Column &c = e ? Q : L;
        if (!c.up || c.bent) continue;
        const vec3 at = e ? B : A;
        const float s = e ? -1.f : 1.f, fly = .05f * sinf(stClock * 1.3f + i * 2);
        vec3 last = at;
        for (int k = 1; k <= 5; k++) {
          const vec3 p = k < 4 ? at + vec3{s * (.16f * k + .02f * k * k), -.33f * k, fly * k * .5f} : vec3{at.x + s * (.66f + .45f * (k - 3)), .008f, at.z + .1f * (k - 3) + fly};
          strip(e ? p : last, e ? last : p, (e ? 5 - k : k - 1) / 10.f + e * .5f, (e ? 6 - k : k) / 10.f + e * .5f);
          last = p;
        }
      }
  }
}
// What runs along the top of the back wall, a piece for each bay, so that it breaks with the wall behind it
struct Trim {
  GpuMesh g;
  float lo = 1, hi = 0;  // torn out from lo to hi
};
static Trim trims[SLABS];
static void trimMesh(int i) {
  Trim &t = trims[i];
  Mesh m;
  MB b(&m);
  const int th = art.theme;
  const float x0 = -PLAT_X + i * SLAB, x1 = x0 + SLAB;
  const bool cut = t.hi > t.lo;
  auto run_ = [&](const std::function<void(float, float)> &f) {
    if (!cut) return f(x0, x1);
    if (t.lo > x0 + .05f) f(x0, t.lo);
    if (t.hi < x1 - .05f) f(t.hi, x1);
  };
  if (vaulted) {
    b.st = S(th == TH_GRAND ? 0xb08a3c : 0x8a8270, M_STONE, .5f);
    run_([&](float a, float c) {
      b.bbox({a, 3.08f, BACK_Z}, {c, 3.2f, BACK_Z + .16f}), b.bbox({a, 3.2f, BACK_Z}, {c, 3.26f, BACK_Z + .22f});
      for (float x = x0 + .3f; x < x1; x += .6f)
        if (x > a && x < c) b.box({x, 3.05f, BACK_Z + .08f}, {.07f, .05f, .07f});
    });
  } else {
    b.st = S(0x8a8270, M_PLAIN, .6f);
    run_([&](float a, float c) {
      b.bbox({a, 3.24f, BACK_Z}, {c, 3.33f, BACK_Z + .07f});
      for (float x = x0 + .16f; x < x1; x += .32f)
        if (x > a && x < c) b.box({x, 3.21f, BACK_Z + .025f}, {.05f, .03f, .025f});
    });
    auto pipe = [&](float y, float z, float r, unsigned col, float rust, float more) {
      b.st = S(col, M_STEEL, .5f, 0, rust);
      const float lo = t.lo + more, hi = t.hi - more;
      auto seg = [&](float a, float c) {
        b.cyl({a, y, z}, {c, y, z}, r, r, 9, false);
        for (float x : {x0 + 1.2f, x0 + 3.6f})
          if (x > a && x < c) b.cyl({x - .03f, y, z}, {x + .03f, y, z}, r * 1.35f, r * 1.35f, 9);
      };
      if (!cut) return seg(x0, x1);
      if (lo > x0 + .05f) seg(x0, lo), b.cyl({lo, y, z}, {lo + .16f, y - .10f, z + .05f}, r, r, 9, false), b.cyl({lo + .16f, y - .1f, z + .05f}, {lo + .26f, y - .36f, z + .12f}, r, r * .8f, 9, false);
      if (hi < x1 - .05f) seg(hi, x1), b.cyl({hi - .2f, y - .16f, z + .09f}, {hi, y, z}, r * .9f, r, 9, false);
    };
    pipe(3.78f, BACK_Z + .16f, .085f, th == TH_DARK ? 0x4a4640 : 0x8a4a34, .3f, .12f), pipe(3.58f, BACK_Z + .13f, .05f, 0x7a7668, .5f, 0);
    for (int k = 0; k < 4; k++) pipe(3.98f + (k & 1) * .06f, BACK_Z + .1f + k * .055f, .02f, 0x5a5850, .2f, .3f - k * .14f);
  }
  stSend(t.g, m);
}
static void trimCut(vec3 p, float R) {  // a blast tears a length out of it
  if (p.z > BACK_Z + R || p.y + R < 3.3f) return;
  const float w = R * sqrtf(std::max(.1f, 1 - (3.5f - p.y) * (3.5f - p.y) / (R * R * 1.4f))) * .85f;
  for (int i = 0; i < SLABS; i++) {
    const float x0 = -PLAT_X + i * SLAB, lo = std::max(x0, p.x - w), hi = std::min(x0 + SLAB, p.x + w);
    if (hi - lo < .1f) continue;
    Trim &t = trims[i];
    const bool cut = t.hi > t.lo;
    t.lo = cut ? std::min(t.lo, lo) : lo, t.hi = cut ? std::max(t.hi, hi) : hi;
    trimMesh(i);
    for (int k = 0; k < 3; k++) addBit(vaulted ? BT_LUMP : k ? BT_PIPE : BT_IRON, {rnd.r(lo, hi), 3.4f + k * .15f, BACK_Z + .35f}, qaxis(rnd.dir(), rnd.r(0, .7f)), {rnd.r(-1, 1), rnd.r(-.5f, 1), rnd.r(1, 3)}, rnd.dir() * 4.f);
  }
}
static vec3 nicheAt(const Breach &h) { return panels[h.panel].pos(h.x, 0, -.9f); }
static void shellBuild(Rng &r) {
  Mesh m;
  m.v.reserve(120000), m.i.reserve(200000);
  MB b(&m);
  const int th = art.theme;
  const float F = 51.2f;
  const vec3 wet = th == TH_FLOOD ? vec3{.62f, .68f, .64f} : vec3{1, 1, 1};
  auto conc = [&](unsigned c, float dirt) { b.st = S(rgb(c) * wet, M_CONCRETE, .9f, 0, dirt); };
  // The face of the platform and the pit
  // Luminous platform threshold and recess lighting along the overhead ducts.
  for(int n=0;n<SLABS;++n) {
    float x0=-PLAT_X+n*SLAB,x1=x0+SLAB;
    b.st=S(n%6==0?0xff3b73:0x18eeff,M_GLOW,.5f,.14f);
    b.bbox({x0+.025f,-.215f,EDGE_Z+.006f},{x1-.025f,-.154f,EDGE_Z+.02f});
    b.st=S(th==TH_DARK?0x1f1954:0x8739e9,M_GLOW,.5f,.12f);
    b.bbox({x0+.018f,3.54f,BACK_Z+.21f},{x1-.018f,3.595f,BACK_Z+.258f});
  }
  conc(0x6e695e, .7f);
  for (int i = 0; i < SLABS; i++) {
    const float x0 = -PLAT_X + i * SLAB;
    b.quad({x0, BED_Y, EDGE_Z}, {x0 + SLAB, BED_Y, EDGE_Z}, {x0 + SLAB, -.13f, EDGE_Z}, {x0, -.13f, EDGE_Z});
    b.box({x0 + .1f, -.6f, EDGE_Z + .02f}, {.1f, .5f, .02f});
  }
  conc(0x3a4562, .4f), b.bbox({-PLAT_X, -.13f, EDGE_Z - .02f}, {PLAT_X, -.004f, EDGE_Z + .05f});
  for (int i = 0; i < 9; i++) {  // drains and hatches in it
    const float x = r.r(-46, 46);
    b.st = S(0x0c0c0c, M_PLAIN, 1), b.quad({x, -.95f, EDGE_Z + .003f}, {x + .5f, -.95f, EDGE_Z + .003f}, {x + .5f, -.55f, EDGE_Z + .003f}, {x, -.55f, EDGE_Z + .003f});
  }
  for (float x = -TUNNEL_X; x < TUNNEL_X; x += 9.5f) {
    b.st = S(rgb(0x2c2823) * wet, M_ROCK, 1);
    b.quad({x, BED_Y, FAR_Z}, {x + 9.5f, BED_Y, FAR_Z}, {x + 9.5f, BED_Y, EDGE_Z - .3f}, {x, BED_Y, EDGE_Z - .3f});
  }
  for (float x = -TUNNEL_X + .3f; x < TUNNEL_X; x += .62f)
    for (float z : {TRACK_Z, FAR_TRACK_Z}) {
      const float j = r.r(-.03f, .03f);
      b.st = S(rgb(0x3e3024) * r.r(.6f, 1.1f), M_WOOD, .95f), b.box({x + j, BED_Y + .06f, z}, {.11f, .07f, 1.2f}, 4);
    }
  for (int i = 0; i < 900; i++) {  // stones of the ballast that lie proud
    const float x = r.r(-62, 62), z = r.r(EDGE_Z + .2f, FAR_Z - .2f), s = r.r(.03f, .075f);
    b.st = S(rgb(0x5a554c) * r.r(.4f, 1), M_CONCRETE, 1), b.X = mTrans({x, BED_Y + s * .4f, z}) * mQuat(qaxis(r.dir(), r.r(0, 3))), b.box({0, 0, 0}, {s, s * .7f, s * .85f});
  }
  b.X = mat4();
  for (float z : {TRACK_Z, FAR_TRACK_Z})
    for (float s : {-.72f, .72f})
      for (float x = -TUNNEL_X; x < TUNNEL_X; x += 19) {
        b.st = S(0x5a4438, M_STEEL, .6f, 0, .5f), b.bbox({x, BED_Y + .13f, z + s - .07f}, {x + 19, BED_Y + .145f, z + s + .07f}, 4), b.bbox({x, BED_Y + .14f, z + s - .012f}, {x + 19, BED_Y + .25f, z + s + .012f}, 12);
        b.st = S(0xb8bcc0, M_STEEL, .22f, 0, 1), b.bbox({x, BED_Y + .245f, z + s - .036f}, {x + 19, BED_Y + .285f, z + s + .036f});
      }
  for (float z : {RAIL3_Z, RAIL3_FAR_Z}) {  // the live rails under their boards
    const float s = z < MID_Z ? 1.f : -1.f;
    for (float x = -TUNNEL_X; x < TUNNEL_X; x += 19) {
      b.st = S(0x6a625a, M_STEEL, .4f, 0, .7f), b.bbox({x, RAIL3_Y - .1f, z - .035f}, {x + 19, RAIL3_Y, z + .035f});
      b.st = S(0x503934, M_WOOD, .5f), b.bbox({x, RAIL3_Y + .09f, z - .07f}, {x + 18.8f, RAIL3_Y + .125f, z + .11f});
    }
    for (float x = -TUNNEL_X + 1; x < TUNNEL_X; x += 2.8f)
      b.st = S(0x8a3a24, M_PLAIN, .5f), b.box({x, BED_Y + .07f, z}, {.05f, .08f, .06f}), b.st = S(0x3a3632, M_STEEL, .6f, 0, .5f), b.box({x, BED_Y + .17f, z + s * .1f}, {.02f, .18f, .012f});
  }
  // Above the tracks, and the tunnels
  const unsigned over = th == TH_DARK ? 0x26263d : 0x394263;
  for (int i = 0; i < 22; i++) {
    const float x0 = -F + i * (2 * F / 22), x1 = x0 + 2 * F / 22;
    conc(over, .7f), b.quad({x0, CEIL_Y, EDGE_Z}, {x1, CEIL_Y, EDGE_Z}, {x1, CEIL_Y, FAR_Z}, {x0, CEIL_Y, FAR_Z});
  }
  const unsigned paint = art.steel;
  for (int i = 0; i <= SLABS; i++) {  // cross beams
    const float x = -PLAT_X + i * SLAB, z0 = vaulted ? EDGE_Z - .2f : BACK_Z;
    // Two recessed light bars on each transverse beam, interrupted in the vaulted halls.
    float hi=CEIL_Y-.41f;
    if(!vaulted){
      b.st=S(art.trim,M_GLOW,.35f,th==TH_DARK?.14f:.55f);
      b.box({x,hi,-3.75f},{.045f,.021f,1.08f});
      b.st=S(0xff267f,M_GLOW,.35f,.48f);
      b.box({x,hi,1.64f},{.044f,.021f,1.4f});
    }
    b.st=S(art.trim,M_GLOW,.35f,.45f);
    b.box({x,hi,7.01f},{.045f,.021f,2.8f});
    b.st = S(paint, M_STEEL, .5f, 0, th == TH_FLOOD ? .5f : .2f);
    b.bbox({x - .012f, CEIL_Y - .36f, z0}, {x + .012f, CEIL_Y, FAR_Z}, 8);
    b.bbox({x - .11f, CEIL_Y - .385f, z0}, {x + .11f, CEIL_Y - .36f, FAR_Z});
    for (float z = z0 + .6f; z < FAR_Z; z += 1.2f)
      for (float s : {-1.f, 1.f}) b.box({x + s * .03f, CEIL_Y - .18f, z}, {.02f, .18f, .035f}, 12);
  }
  for (float z : {EDGE_Z - .1f, MID_Z}) {  // and those that lie on the columns
    b.st = S(paint, M_STEEL, .5f, 0, .25f);
    b.bbox({-F, CEIL_Y - .62f, z - .012f}, {F, CEIL_Y - .34f, z + .012f}), b.bbox({-F, CEIL_Y - .645f, z - .13f}, {F, CEIL_Y - .62f, z + .13f}), b.bbox({-F, CEIL_Y - .36f, z - .13f}, {F, CEIL_Y - .335f, z + .13f});
  }
  if (vaulted) {  // the wall over the columns that carries the vault
    b.st = lookOf(3), b.quad({-PLAT_X, 3.05f, EDGE_Z}, {PLAT_X, 3.05f, EDGE_Z}, {PLAT_X, CEIL_Y, EDGE_Z}, {-PLAT_X, CEIL_Y, EDGE_Z});
    b.st = lookOf(2), b.quad({-PLAT_X, 3.05f, EDGE_Z - .75f}, {PLAT_X, 3.05f, EDGE_Z - .75f}, {PLAT_X, 3.05f, EDGE_Z}, {-PLAT_X, 3.05f, EDGE_Z});
    b.quad({PLAT_X, 3.05f, EDGE_Z - .75f}, {-PLAT_X, 3.05f, EDGE_Z - .75f}, {-PLAT_X, 3.4f, EDGE_Z - .75f}, {PLAT_X, 3.4f, EDGE_Z - .75f});
    b.st = S(th == TH_GRAND ? 0xb08a3c : 0x8a8270, M_STONE, .5f);
    for (int i = 0; i <= SLABS; i++) {  // ribs
      const float x = -PLAT_X + i * SLAB;
      b.st = th == TH_GRAND ? S(0xb08a3c, M_STONE, .45f) : lookOf(3);
      for (int k = 0; k < 18; k++) {
        const float z0 = lerpM(BACK_Z, EDGE_Z, k / 18.f), z1 = lerpM(BACK_Z, EDGE_Z, (k + 1) / 18.f), y0 = ceilAt(z0 + .001f), y1 = ceilAt(z1 - .001f);
        b.quad({x - .2f, y0 - .1f, z0}, {x + .2f, y0 - .1f, z0}, {x + .2f, y1 - .1f, z1}, {x - .2f, y1 - .1f, z1});
        for (float s : {-1.f, 1.f}) b.quad({x + s * .2f, y0 - .1f, z0}, {x + s * .2f, y0, z0}, {x + s * .2f, y1, z1}, {x + s * .2f, y1 - .1f, z1});
      }
    }
  } else {
    b.st = S(paint, M_STEEL, .5f, 0, .2f), b.bbox({-PLAT_X, CEIL_Y - .62f, 1.6f}, {PLAT_X, CEIL_Y - .34f, 1.8f});
  }
  for (float s : {-1.f, 1.f}) {  // tunnels: portal, walls, roof, a walkway, cables, the end in the dark
    const float X0 = s * F, X1 = s * TUNNEL_X;
    conc(0x6a6458, .8f);
    b.bbox({std::min(X0, X0 + s * .5f), 3.5f, EDGE_Z - 1.2f}, {std::max(X0, X0 + s * .5f), CEIL_Y, FAR_Z});
    b.st = lookOf(3), b.bbox({X0 - .03f, 3.5f, EDGE_Z - .2f}, {X0 + .03f, 3.66f, FAR_Z});
    for (float x = F; x < TUNNEL_X; x += 7.3f) {
      const float e = std::min(TUNNEL_X, x + 7.3f), p = s * x, q = s * e;
      conc(0x4e4a42, .9f);
      b.quad({p, BED_Y, 3.2f}, {q, BED_Y, 3.2f}, {q, 3.5f, 3.2f}, {p, 3.5f, 3.2f});
      b.st = S(0, M_PLAIN), conc(0x4e4a42, .9f);
      const uint32_t o = (uint32_t)m.v.size();
      b.quad({p, 3.5f, 3.2f}, {q, 3.5f, 3.2f}, {q, 3.5f, FAR_Z}, {p, 3.5f, FAR_Z});
      for (uint32_t k = o; k < m.v.size(); k++) m.v[k].n = {0, -1, 0};
      b.quad({q, BED_Y, FAR_Z}, {p, BED_Y, FAR_Z}, {p, 3.5f, FAR_Z}, {q, 3.5f, FAR_Z});
      conc(0x5a554a, .9f), b.box({s * (x + .3f), 1.2f, 3.27f}, {.16f, 2.3f, .1f}), b.box({s * (x + .3f), 1.2f, FAR_Z - .07f}, {.16f, 2.3f, .1f}), b.box({s * (x + .3f), 3.42f, 7}, {.16f, .1f, 3.8f});
      b.st = S(paint, M_STEEL, .6f, 0, .5f);
      for (float mx = x + 1.2f; mx < e; mx += 2.4f) b.box({s * mx, 1.2f, MID_Z}, {.1f, 2.3f, .11f});
    }
    for (int k = 0; k < 5; k++) b.st = S(k % 2 ? 0x1c1c1c : 0x3a2a20, M_RUBBER, .8f), b.cyl({X0, .8f + k * .22f, 3.27f}, {X1, .8f + k * .22f, 3.27f}, .028f, .028f, 6, false);
    b.st = S(0x000000, M_PLAIN, 1), b.quad({X1, BED_Y, 3}, {X1, BED_Y, 11}, {X1, 3.6f, 11}, {X1, 3.6f, 3});
    // steps from the platform's end down to the track bed
    conc(0x6a655a, .6f);
    for (int k = 0; k < 6; k++) b.bbox({std::min(s * (PLAT_X + k * .53f), s * (PLAT_X + (k + 1) * .53f)), BED_Y, 2.2f}, {std::max(s * (PLAT_X + k * .53f), s * (PLAT_X + (k + 1) * .53f)), -.183f * (k + 1) + .183f * .99f - (k ? 0 : .002f), EDGE_Z});
    b.quad({s * PLAT_X, BED_Y, 2.2f}, {s * F, BED_Y, 2.2f}, {s * F, CEIL_Y, 2.2f}, {s * PLAT_X, CEIL_Y, 2.2f});
    b.quad({s * F, BED_Y, 2.2f}, {s * F, BED_Y, 3.2f}, {s * F, CEIL_Y, 3.2f}, {s * F, CEIL_Y, 2.2f});
    const uint32_t o = (uint32_t)m.v.size();
    b.quad({s * PLAT_X, CEIL_Y, 2.2f}, {s * F, CEIL_Y, 2.2f}, {s * F, CEIL_Y, EDGE_Z}, {s * PLAT_X, CEIL_Y, EDGE_Z});
    for (uint32_t k = o; k < m.v.size(); k++) m.v[k].n = {0, -1, 0};
    b.st = S(0xd8b020, M_STEEL, .5f, 0, .1f);
    for (float x : {.05f, 1.6f, 3.1f}) b.cyl({s * (PLAT_X + x), -.35f * x, EDGE_Z - .06f}, {s * (PLAT_X + x), 1.0f - .35f * x, EDGE_Z - .06f}, .02f, .02f, 6);
    b.cyl({s * (PLAT_X + .05f), .98f, EDGE_Z - .06f}, {s * (PLAT_X + 3.1f), -.08f, EDGE_Z - .06f}, .02f, .02f, 6);
    Kit::decal(b, {s * PLAT_X - s * .012f, 1.45f, s > 0 ? .9f : 2.0f}, {0, 0, s > 0 ? 1.1f : -1.1f}, {0, .4f, 0}, upDanger, .03f);
    for (float z : {EDGE_Z + .14f, FAR_Z - .3f}) {  // signals
      b.st = S(0x17191a, M_METAL, .6f), b.box({X0 - s * .12f, 2.5f, z}, {.08f, .36f, .12f});
      for (int k = 0; k < 2; k++) b.st = (k == 0) == (z < 6) ? S(k ? 0x30ff80 : 0xff2a18, M_GLOW, .4f, .9f) : S(0x101010, M_PLAIN, .3f), b.ball({X0 - s * .2f, 2.66f - k * .3f, z}, {.03f, .075f, .075f}, 10, 7);
    }
  }
  // Pipes and conduits
  for (int j=0;j<SLABS;++j) {
    float x=-PLAT_X+(j+.5f)*SLAB;
    b.st=S(0x101832,M_METAL,.25f);
    b.box({x,3.39f,2.52f},{SLAB*.5f,.043f,.064f});
    b.st=S(art.trim,M_GLOW,.3f,th==TH_DARK?.12f:.52f);
    b.box({x,3.36f,2.51f},{SLAB*.49f,.026f,.073f});
    b.box({x,3.11f,FAR_Z-.104f},{SLAB*.493f,.019f,.04f});
    for(int p=0;p<4;++p) {
      b.st=S(p==0?0xff135b:art.trim,M_GLOW,.35f,.48f);
      b.box({x+(p-1.5f)*SLAB*.25f,.011f,EDGE_Z-.065f},{SLAB*.11f,.003f,.025f});
    }
  }
  const int hot = th == TH_FLOOD ? 1 : 0;
  if (!vaulted) {
    pipes.push_back({{-PLAT_X, 3.78f, BACK_Z + .16f}, {PLAT_X, 3.78f, BACK_Z + .16f}, .085f, 1}), pipes.push_back({{-PLAT_X, 3.58f, BACK_Z + .13f}, {PLAT_X, 3.58f, BACK_Z + .13f}, .05f, hot});  // drawn bay by bay, see trimMesh()
    pipeRun(b, {-F, 3.82f, .5f}, {F, 3.82f, .5f}, .11f, 0x6a665c, .4f, 0);
  }
  pipeRun(b, {-F, 3.5f, FAR_Z - .12f}, {F, 3.5f, FAR_Z - .12f}, .06f, 0x6a3a2a, .5f, 0);
  pipeRun(b, {-F, 3.3f, FAR_Z - .1f}, {F, 3.3f, FAR_Z - .1f}, .036f, 0x4a4a48, .4f, 1);
  for (int k = 0; k < 4; k++) {  // down pipes between the bays
    const int i = (k * 5 + 2) % SLABS;
    if (i == HALL0 || i == HALL1 || i == HALL1 + 1) continue;
    pipeRun(b, {-PLAT_X + i * SLAB, 0, BACK_Z + .07f}, {-PLAT_X + i * SLAB, 3.6f, BACK_Z + .07f}, .055f, 0x8a4a34, .4f, k & 1);
  }
  // The fare hall and the stairs up to the street
  const float D = HALL_Z, H = HALL_H;
  b.st = lookOf(9), b.quad({HALL_X0, 0, BACK_Z}, {HALL_X1, 0, BACK_Z}, {HALL_X1, 0, D}, {HALL_X0, 0, D});
  conc(0x3a4562, .5f);
  {
    const uint32_t o = (uint32_t)m.v.size();
    b.quad({HALL_X0, H + .2f, BACK_Z}, {HALL_X1, H + .2f, BACK_Z}, {HALL_X1, H + .2f, D}, {HALL_X0, H + .2f, D});
    for (uint32_t k = o; k < m.v.size(); k++) m.v[k].n = {0, -1, 0};
  }
  b.st = lookOf(3), b.bbox({HALL_X0, H - .02f, BACK_Z - .35f}, {HALL_X1, H + .22f, BACK_Z}, 8);
  b.st = S(paint, M_STEEL, .5f, 0, .15f), b.bbox({HALL_X0 - .02f, 0, BACK_Z - .14f}, {HALL_X0 + .1f, H, BACK_Z + .02f}), b.bbox({HALL_X1 - .1f, 0, BACK_Z - .14f}, {HALL_X1 + .02f, H, BACK_Z + .02f});
  b.st = lookOf(0);
  b.quad({STAIR_X0 - .01f, H - .2f, D + .001f}, {STAIR_X1 + .01f, H - .2f, D + .001f}, {STAIR_X1 + .01f, H + .2f, D + .001f}, {STAIR_X0 - .01f, H + .2f, D + .001f});
  const int steps = 24;
  for (int i = 0; i < steps; i++) {
    const float z = D - i * (D - STAIR_Z) / steps, y = (i + 1) * STAIR_H / steps, dz = (D - STAIR_Z) / steps;
    conc(0x263049, .6f), b.bbox({STAIR_X0, y - STAIR_H / steps, z - dz}, {STAIR_X1, y, z});
    b.st = S(0xa7936b, M_STEEL, .5f, 0, .85f), b.bbox({STAIR_X0, y - .012f, z - .03f}, {STAIR_X1, y + .004f, z + .012f});
  }
  b.st = lookOf(0);
  b.quad({STAIR_X0, 0, D}, {STAIR_X0, 0, STAIR_Z}, {STAIR_X0, 8, STAIR_Z}, {STAIR_X0, 8, D});
  b.quad({STAIR_X1, 0, STAIR_Z}, {STAIR_X1, 0, D}, {STAIR_X1, 8, D}, {STAIR_X1, 8, STAIR_Z});
  conc(0x353959, .5f);
  {
    const uint32_t o = (uint32_t)m.v.size();
    b.quad({STAIR_X0, H, D}, {STAIR_X1, H, D}, {STAIR_X1, H + STAIR_H * .8f, STAIR_Z + 1.2f}, {STAIR_X0, H + STAIR_H * .8f, STAIR_Z + 1.2f});
    for (uint32_t k = o; k < m.v.size(); k++) m.v[k].n = norm(vec3{0, -1, .5f});
  }
  // The night outside: a piece of blue sky, a wet kerb, a lit window across the street
  b.st = S(0x372179, M_GLOW, 1, .10f), b.quad({STAIR_X0 - 3, STAIR_H - .4f, STAIR_Z - 2.5f}, {STAIR_X1 + 3, STAIR_H - .4f, STAIR_Z - 2.5f}, {STAIR_X1 + 3, 9.5f, STAIR_Z - 2.5f}, {STAIR_X0 - 3, 9.5f, STAIR_Z - 2.5f});
  b.st = S(0x0a0d14, M_PLAIN, 1), b.bbox({STAIR_X0 - 1, STAIR_H, STAIR_Z - 2.4f}, {STAIR_X0 + 1.5f, 8, STAIR_Z - 2.3f});
  for (int k = 0; k < 7; k++) b.st = S(k % 3 ? 0xf5368b : 0x1beaff, M_GLOW, 1, .28f), b.box({STAIR_X0 + .1f + (k % 3) * .45f, STAIR_H + .7f + (k / 3) * .65f, STAIR_Z - 2.28f}, {.13f, .2f, .01f});
  b.st = S(0x2a3038, M_STONE, .4f), b.bbox({STAIR_X0 - 1, STAIR_H - .5f, STAIR_Z - 2.5f}, {STAIR_X1 + 1, STAIR_H, STAIR_Z});
  for (float x : {STAIR_X0 + .1f, (STAIR_X0 + STAIR_X1) * .5f, STAIR_X1 - .1f}) {
    b.st = S(0xa88a44, M_METAL, .3f, 0, .85f), b.cyl({x, .95f, D + .3f}, {x, .95f + STAIR_H, STAIR_Z}, .024f, .024f, 8);
    for (int k = 0; k < 7; k++) b.cyl({x, k * .6f + .02f, D - k + .15f}, {x, .98f + k * .6f, D - k + .15f}, .016f, .016f, 6, false);
  }
  Kit::decal(b, {STAIR_X0 + .5f, H - .17f, D + .02f}, {.95f, 0, 0}, {0, .34f, 0}, upExit, .30f);
  // Blood, seepage, scrawl on the floors; signs on the columns come with the props
  stainN = 0;
  for (int i = 0; i < std::min(STAINS, 9 + 2 * std::max(0, run.wave - 1)); i++) {
    const vec3 p{r.r(-44, 44), .004f + i * .0002f, r.r(-4.4f, 2.4f)};
    const float a = r.r(0, TAU), s = r.r(.5f, 1.1f);
    stains[stainN++] = {p, yawDir(a) * s, yawDir(a + PI / 2) * s, i & 1};
  }
  for (int i = 0; i < 150; i++) rubbish(b, {r.r(-47, 47), .001f, r.chance(.5f) ? BACK_Z + r.r(.1f, .8f) : r.r(-5, 3.2f)}, r);
  for (int i = 0; i < 260; i++) rubbish(b, {r.r(-52, 52), BED_Y + .02f, r.r(EDGE_Z + .1f, FAR_Z - .1f)}, r);
  for (int i = 0; i < 26; i++) rubbish(b, {r.r(HALL_X0 + .3f, HALL_X1 - .3f), .001f, r.r(HALL_Z + .3f, BACK_Z)}, r);
  // Rooms behind the places where the wall gives way
  for (const Breach &h : breaches) {
    const vec3 c = nicheAt(h);
    b.st = S(0x2a221b, M_ROCK, 1);
    const float x0 = c.x - .95f, x1 = c.x + .95f, z0 = BACK_Z - 2.2f, z1 = BACK_Z - .30f, y1 = 2.55f;
    b.quad({x0, 0, z0}, {x1, 0, z0}, {x1, y1, z0}, {x0, y1, z0}), b.quad({x0, 0, z1}, {x0, 0, z0}, {x0, y1, z0}, {x0, y1, z1}), b.quad({x1, 0, z0}, {x1, 0, z1}, {x1, y1, z1}, {x1, y1, z0});
    b.quad({x0, .002f, z1}, {x1, .002f, z1}, {x1, .002f, z0}, {x0, .002f, z0}), b.quad({x0, y1, z0}, {x1, y1, z0}, {x1, y1, z1}, {x0, y1, z1});
    b.st = S(0x6a3a22, M_STEEL, .8f, 0, .5f), b.cyl({x0 + .3f, 0, z0 + .2f}, {x0 + .3f, y1, z0 + .2f}, .05f, .05f, 7);
  }
  for (vec3 p : vents) b.st = S(0x050505, M_PLAIN, 1), b.quad({p.x - .42f, p.y - .004f, p.z - .42f}, {p.x + .42f, p.y - .004f, p.z - .42f}, {p.x + .42f, p.y - .004f, p.z + .42f}, {p.x - .42f, p.y - .004f, p.z + .42f});
  // Water
  if (th == TH_FLOOD)
    for (float x = -TUNNEL_X; x < TUNNEL_X; x += 19) b.st = S(0x1a241f, M_PLAIN, .06f), b.quad({x, BED_Y + .22f, FAR_Z}, {x + 19, BED_Y + .22f, FAR_Z}, {x + 19, BED_Y + .22f, EDGE_Z}, {x, BED_Y + .22f, EDGE_Z});
  R.pudIn.clear();
  for (int i = 0; i < (th == TH_FLOOD ? 26 : 9); i++) {
    const bool pit = i & 1 && th != TH_FLOOD;
    const vec3 p{r.r(-44, 44), pit ? BED_Y + .015f : .0025f, pit ? 7.f + r.r(-1, 1) : r.r(-4.2f, 2)};
    const float s = r.r(.4f, th == TH_FLOOD ? 2.1f : 1);
    if (!pit) {  // the floor itself does these
      R.pudIn.push_back({p.x, p.z, s * 1.15f, .8f});
      continue;
    }
    b.st = S(rgb(0x192139), M_PLAIN, .045f);
    const uint32_t o = b.vert(p, {0, 1, 0}, {p.x, p.z});
    float ph[3] = {r.r(0, 6), r.r(0, 6), r.r(0, 6)};
    for (int k = 0; k < 20; k++) {
      const float a = k * TAU / 20, q = s * (1 + .22f * sinf(a * 2 + ph[0]) + .14f * sinf(a * 3 + ph[1]) + .08f * sinf(a * 5 + ph[2]));
      b.vert(p + vec3{cosf(a) * q * 1.4f, 0, sinf(a) * q * .8f}, {0, 1, 0}, {p.x + cosf(a) * q * 1.4f, p.z + sinf(a) * q * .8f});
    }
    for (int k = 0; k < 20; k++) b.tri(o, o + 1 + (k + 1) % 20, o + 1 + k);
  }
  tapeN = 0;
  for (int i = 0; i < 4; i++) {  // tape between some columns
    const int a = 2 + r.i(14);
    bool ok = a + 1 < colN && cols[a + 1].p.x - cols[a].p.x < SLAB * 1.1f && cols[a + 1].p.x > cols[a].p.x && fabsf(cols[a].p.x + cols[a + 1].p.x) > 6;
    for (int k = 0; k < tapeN; k++) ok &= tapes[k] != a;
    if (ok) tapes[tapeN++] = a;
  }
  for (int i = 0; i < SLABS; i++) trims[i].lo = 1, trims[i].hi = 0, trimMesh(i);
  if (stShellJob.valid()) stShellJob.wait();
  stShellJob = std::async(std::launch::async, [m = std::move(m)] { return cook(m, 14); });
}

// ---- the ground they walk on, and the way to him ----
static const int FX_ = 380, FZ = 58;
static const float FL_X = -95, FL_Z = -18.3f, FC = .5f;
enum Ground : uint8_t { G_NO, G_HIGH, G_LOW, G_STEP };  // nothing; platform, hall and stairs; track bed; the steps between them
static uint8_t flBase[FX_ * FZ], flNow[FX_ * FZ];
static uint16_t flDist[2][FX_ * FZ];
static float flH[FX_ * FZ];
static int flCur = 0, flHead = 0;
static float flWait = 0, flOld = 0;
static bool flBusy = false, flTrain = false;
static std::vector<int> flQ[32];
static vec3 flTo;
static int flCell(vec3 p) {
  const int x = (int)floorf((p.x - FL_X) / FC), z = (int)floorf((p.z - FL_Z) / FC);
  return x < 0 || z < 0 || x >= FX_ || z >= FZ ? -1 : z * FX_ + x;
}
static vec3 flMid(int c) { return {FL_X + (c % FX_ + .5f) * FC, 0, FL_Z + (c / FX_ + .5f) * FC}; }
static bool trainHere() { return trainState() != TR_NONE; }
float floorAt(vec3 p) {
  if (aboard(p)) return 0;
  const float ax = fabsf(p.x);
  if (p.z >= EDGE_Z || ax > PLAT_X) {
    if (p.z < EDGE_Z && ax < PLAT_X + 3.2f) return std::max(BED_Y, -.183f * (floorf((ax - PLAT_X) / .53f) + 1));
    return BED_Y;
  }
  if (p.z < HALL_Z && p.x > STAIR_X0 - .1f && p.x < STAIR_X1 + .1f) return std::min(STAIR_H, (floorf((HALL_Z - p.z) / ((HALL_Z - STAIR_Z) / 24)) + 1) * STAIR_H / 24);
  return 0;
}
bool walkable(vec3 p, float r) {
  for (int i = 0; i < 5; i++) {
    const int c = flCell(p + vec3{i == 1 ? r : i == 2 ? -r : 0.f, 0, i == 3 ? r : i == 4 ? -r : 0.f});
    if (c < 0 || flNow[c] == G_NO) return false;
  }
  return true;
}
static void flowBase() {
  for (int c = 0; c < FX_ * FZ; c++) {
    const vec3 p = flMid(c);
    const float ax = fabsf(p.x);
    uint8_t g = G_NO;
    if (p.z > EDGE_Z && p.z < FAR_Z - .3f && ax < TUNNEL_X - 1)
      g = G_LOW;
    else if (ax < PLAT_X - .2f && p.z > BACK_Z + .3f)
      g = G_HIGH;
    else if (ax >= PLAT_X - .2f && ax < PLAT_X + 3.1f && p.z > 2.4f && p.z <= EDGE_Z)
      g = G_STEP;
    else if (p.x > HALL_X0 + .3f && p.x < HALL_X1 - .3f && p.z > HALL_Z + .3f && p.z <= BACK_Z + .3f)
      g = G_HIGH;
    else if (p.x > STAIR_X0 + .2f && p.x < STAIR_X1 - .2f && p.z <= HALL_Z + .3f && p.z > STAIR_Z)
      g = G_STEP;
    flBase[c] = g;
  }
}
static void flowNiche(const Breach &h) {  // the room behind the wall joins in once it is open, and not before: nobody is to be put behind whole tiles
  const vec3 q = nicheAt(h);
  for (float z = BACK_Z - 1.9f; z < BACK_Z + .5f; z += .25f)
    for (float x = -.35f; x <= .36f; x += .35f)
      if (const int c = flCell({q.x + x, 0, z}); c >= 0) flBase[c] = G_HIGH;
}
static void flowBlocks() {
  memcpy(flNow, flBase, sizeof flNow);
  auto block = [&](vec3 p, float hx, float hz) {
    for (float z = p.z - hz; z <= p.z + hz + .01f; z += .25f)
      for (float x = p.x - hx; x <= p.x + hx + .01f; x += .25f)
        if (const int c = flCell({x, 0, z}); c >= 0 && flNow[c] != G_NO) {
          const vec3 m = flMid(c);
          if (fabsf(m.x - p.x) < hx + .1f && fabsf(m.z - p.z) < hz + .1f) flNow[c] = G_NO;
        }
  };
  for (int i = 0; i < colN; i++)
    if (cols[i].up) block(cols[i].p, cols[i].half + .12f, cols[i].half + .12f);
  for (int i = 0; i < propN; i++) {
    const Prop &q = props[i];
    if (!q.on || q.kind == P_CONE || q.kind == P_CASE || q.kind == P_NEWS || q.kind == P_BIN || q.kind == P_WORK || q.kind == P_TANK || q.kind == P_GRATE || (q.kind >= P_TUBE && q.kind <= P_SIGN) || q.kind == P_MAP || q.kind == P_BOARD || q.kind == P_PHONE || q.kind == P_DUCT) continue;
    const phys::Body b = space.get(q.body);
    if (b.p.y > 2) continue;
    const vec3 h = propArt[q.kind].half, a = qrot(b.q, {h.x, 0, 0}), c = qrot(b.q, {0, 0, h.z});
    block(b.p, fabsf(a.x) + fabsf(c.x) + .1f, fabsf(a.z) + fabsf(c.z) + .1f);
  }
  for (int c = 0; c < FX_ * FZ; c++)  // the train that never left
    if (flNow[c] == G_LOW) {
      const vec3 m = flMid(c);
      if (fabsf(m.z - FAR_TRACK_Z) < CAR_W * .5f + .15f && fabsf(m.x) < (CAR_L * CARS + CAR_GAP * (CARS - 1)) * .5f + .2f) flNow[c] = G_NO;
    }
  flTrain = trainHere();
  if (flTrain)
    for (int c = 0; c < FX_ * FZ; c++)
      if (flNow[c] == G_LOW) {
        const vec3 m = flMid(c);
        if (m.z < TRACK_Z + CAR_W * .5f + .2f && fabsf(m.x) < 42) flNow[c] = G_NO;
      }
  for (int c = 0; c < FX_ * FZ; c++) {
    const vec3 m = flMid(c);
    flH[c] = flNow[c] == G_LOW ? BED_Y : flNow[c] == G_STEP ? floorAt(m) : 0;
  }
}
// Spreads out from the player over the grid, a slice every tick. Climbing costs a few steps' worth, so they do it where it is worth it.
static void flowTick(float dt) {
  flWait -= dt;
  flOld += dt;
  if (!flBusy) {
    if (flWait > 0) return;
    flWait = .16f;
    if (stFlowOld || flTrain != trainHere() || flOld > 3) flowBlocks(), stFlowOld = false, flOld = 0;
    vec3 t = me.p;
    if (aboard(t)) t = trainDoor(), t.z = EDGE_Z - .4f;
    int c = flCell(t);
    if (c < 0) return;
    if (flNow[c] == G_NO)  // he stands on or against something: take the nearest free place
      for (int r = 1, found = 0; r < 5 && !found; r++)
        for (int dz = -r; dz <= r && !found; dz++)
          for (int dx = -r; dx <= r && !found; dx++)
            if (const int q = flCell(t + vec3{dx * FC, 0, dz * FC}); q >= 0 && flNow[q] != G_NO && fabsf(flH[q] - t.y) < .8f) c = q, found = 1;
    uint16_t *d = flDist[1 - flCur];
    memset(d, 0xff, sizeof flDist[0]);
    for (auto &q : flQ) q.clear();
    d[c] = 0;
    flQ[0].push_back(c);
    flHead = 0;
    flTo = t;
    flBusy = true;
  }
  uint16_t *d = flDist[1 - flCur];
  int left = 5200, empty = 0;
  while (left > 0 && empty < 32) {
    auto &q = flQ[flHead & 31];
    if (q.empty()) {
      flHead++, empty++;
      continue;
    }
    empty = 0;
    const int c = q.back();
    q.pop_back();
    left--;
    if (d[c] != flHead) continue;
    const int cx = c % FX_, cz = c / FX_;
    for (int k = 0; k < 8; k++) {
      static const int DX[8] = {1, -1, 0, 0, 1, 1, -1, -1}, DZ[8] = {0, 0, 1, -1, 1, -1, 1, -1};
      const int x = cx + DX[k], z = cz + DZ[k];
      if (x < 0 || z < 0 || x >= FX_ || z >= FZ) continue;
      const int n = z * FX_ + x;
      if (flNow[n] == G_NO || (k > 3 && (flNow[cz * FX_ + x] == G_NO || flNow[z * FX_ + cx] == G_NO))) continue;
      const float up = flH[c] - flH[n];  // he comes from n and goes to c
      int w = k > 3 ? 3 : 2;
      if (fabsf(up) > .45f) {
        if (k > 3) continue;
        w += up > 0 ? 14 : 5;
      }
      const int to = flHead + w;
      if (to < d[n]) d[n] = (uint16_t)to, flQ[to & 31].push_back(n);
    }
  }
  if (empty >= 32) flCur = 1 - flCur, flBusy = false;
}
vec3 flow(vec3 from, vec3 to, float r) {
  const vec3 straight = flat(to - from);
  const float L = len(straight);
  if (L < .05f) return {};
  const vec3 dir = straight / L;
  if (run.phase == RIDE || aboard(from)) return dir;
  if (L < 1.4f && fabsf(to.y - from.y) < .6f) return dir;
  if (aboard(to) && L < 2.6f) return dir;
  if (len(flat(to - flTo)) > 4 && !aboard(to)) return dir;
  if (L < 9 && fabsf(to.y - from.y) < .5f) {  // nothing between them: go straight at him
    bool free_ = true;
    for (float t = .4f; t < L && free_; t += .4f) {
      const vec3 q = from + dir * t;
      free_ = walkable(q, r + .05f) && fabsf(floorAt(q) - from.y) < .7f;
    }
    if (free_) return dir;
  }
  const int c = flCell(from);
  const uint16_t *d = flDist[flCur];
  if (c < 0 || c % FX_ < 1 || c % FX_ >= FX_ - 1 || c / FX_ < 1 || c / FX_ >= FZ - 1) return dir;
  vec3 sum;
  int best = d[c] == 0xffff ? 70000 : d[c];
  vec3 to_;
  for (int dz = -2; dz <= 2; dz++)
    for (int dx = -2; dx <= 2; dx++) {
      const int x = c % FX_ + dx, z = c / FX_ + dz;
      if ((!dx && !dz) || x < 0 || z < 0 || x >= FX_ || z >= FZ) continue;
      const int n = z * FX_ + x;
      if (d[n] == 0xffff || (abs(dx) > 1 || abs(dz) > 1) != (d[c] == 0xffff)) continue;
      const vec3 e = flat(flMid(n) - from);
      if (d[n] < best) best = d[n], to_ = e;
      if (d[c] != 0xffff && d[n] < d[c]) sum += norm(e) * (float)(d[c] - d[n]);
    }
  if (len(sum) > .01f) return norm(sum + norm(to_) * 2.f);
  return len(to_) > .01f ? norm(to_) : dir;
}

// ---- where they come from ----
static void breakOpen(Breach &h, bool big, bool quiet) {  // big: a brute does not look for the thin place, he makes it
  if (h.open) return;
  struct Theirs {  // what the dead break is not on his bill
    float was = owed;
    ~Theirs() { owed = was; }
  } theirs;
  h.open = true, h.wide = big;
  Panel &p = panels[h.panel];
  const vec3 c = p.pos(h.x, 0, 0);
  space.remove(wallBody[p.slab]);
  const float x0 = p.o.x, x1 = x0 + SLAB, w = big ? .88f : .62f, high = big ? 2.5f : 2.1f;
  solid({x0, 0, BACK_Z - .3f}, {c.x - w, CEIL_Y, BACK_Z}), solid({c.x + w, 0, BACK_Z - .3f}, {x1, CEIL_Y, BACK_Z}), solid({c.x - w, high, BACK_Z - .3f}, {c.x + w, CEIL_Y, BACK_Z});
  solid({c.x - 1.25f, 0, BACK_Z - 2.5f}, {c.x + 1.25f, 2.8f, BACK_Z - 2.2f}), solid({c.x - 1.25f, 2.55f, BACK_Z - 2.5f}, {c.x + 1.25f, 2.85f, BACK_Z - .3f});  // the room behind it is closed all round
  for (float s : {-1.f, 1.f}) solid({c.x + std::min(s * .95f, s * 1.25f), 0, BACK_Z - 2.5f}, {c.x + std::max(s * .95f, s * 1.25f), 2.8f, BACK_Z - .3f});
  for (int r = 0; r < p.nv; r++)
    for (int k = 0; k <= p.nu; k++) {
      const float x = (k + .5f - (r & 1) * .5f) * p.tw - h.x, y = (r + .5f) * p.th, top = high - .05f + .1f * sinf(x * 7 + h.panel);
      const float q = std::max(fabsf(x) / (w + .02f + .05f * sinf(y * 9)), y / top);
      uint8_t &s = cells[p.at + r * (p.nu + 1) + k];
      if (q < 1) {
        if (s < CE_BED && rnd.chance(.28f)) addChip(shardKind(tileLook(p, r, std::min(k * 2, p.nu * 2 - 1))), p.pos(h.x + x, y, .05f), vec3{x * 2 + rnd.r(-1, 1), rnd.r(0, 2.5f), rnd.r(2, 7)});
        s = CE_GONE;
      } else if (q < 1.45f && s < CE_CORE && rnd.chance(1.9f - q * 1.15f))
        s = q < 1.2f ? CE_CORE : CE_BED;
      else if (q < 1.8f && !s && rnd.chance(.4f))
        s = CE_CRACK;
    }
  slabs[p.slab].dirty = true;
  const float K = big ? 1.6f : 1;
  for (int i = 0; i < (big ? 46 : 22); i++)
    addBit(i % 3 == 0 ? BT_LUMP : i % (big ? 5 : 11) == 0 ? BT_LUMP2 : BT_BRICK, c + vec3{rnd.r(-.5f, .5f) * K, rnd.r(.2f, high - .2f), .1f}, anyTurn(), vec3{rnd.r(-1.8f, 1.8f), rnd.r(0, 2.6f), rnd.r(2, 6)} * K, rnd.dir() * 9.f);
  if (big && !quiet) {
    for (int i = 0; i < 5; i++) addBit(BT_IRON, c + vec3{rnd.r(-.7f, .7f), rnd.r(.4f, 2.2f), .15f}, anyTurn(), {rnd.r(-2, 2), rnd.r(1, 4), rnd.r(3, 7)}, rnd.dir() * 9.f);
    crushUnder(c + vec3{0, .5f, 1.1f}, 1.6f, 90);
    ceilingDown({c.x, ceilAt(BACK_Z + .9f), BACK_Z + .9f}, .9f, .5f);
  }
  if (quiet) return;
  flowNiche(h);
  stFlowOld = true;
  for (int i = 0; i < 4; i++) fxDust(c + vec3{rnd.r(-.4f, .4f), .4f + i * .5f, .3f}, {rnd.r(-.4f, .4f), .2f, rnd.r(1, 2.6f)}, {.56f, .5f, .43f}, 1.5f, 3.5f);
  fxTile(c + vec3{0, 1, .1f}, p.n, shardCol(0), 4);
  snd.at(SX_CRASH, c, 1.5f, .8f), snd.at(SX_RUBBLE, c, 1.5f, 1), snd.at(SX_CHIP, c, 1, .8f);
  me.shake = std::max(me.shake, sat(1 - len(me.p - c) / 16));
}
static bool inSight(vec3 p) {  // could he see somebody standing there?
  const vec3 e = me.eye();
  for (float h : {.4f, 1.6f}) {
    const vec3 q = p + vec3{0, h, 0}, d = q - e;
    const float L = len(d);
    phys::Hit k;
    if (L < .5f || !space.ray(e, d / L, L - .3f, phys::ON_STATIC | phys::ON_MOVER, k, me.body)) return true;
  }
  return false;
}
vec3 spawnAt(int kind, vec3 away, float &yaw) {
  const bool big = kind == Z_BRUTE || kind == Z_BOSS;
  vec3 best{44, 0, 0};
  float bs = -1e9f;
  int hole = -1, vent = -1;
  bool door = false;
  for (int i = 0; i < 26; i++) {
    const int way = big ? rnd.i(5) : rnd.i(7);  // no edge and no vent for the big ones
    if (big && (way == 1 || way == 2)) continue;
    vec3 p;
    float score = rnd.r(0, 7);
    int b = -1, g = -1;
    if (way == 0 || way == 6) {  // out of a tunnel
      p = {rnd.chance(.5f) ? rnd.r(-60, -52) : rnd.r(52, 60), BED_Y, trainHere() || rnd.chance(.5f) ? rnd.r(8.6f, 9.4f) : rnd.r(4.4f, 5.6f)};
    } else if (way == 1 || way == 2) {  // from below the edge: he climbs up
      if (trainHere()) continue;
      p = {clampf(away.x + rnd.r(-26, 26), -45, 45), BED_Y, EDGE_Z + .42f};
      score += 3;
    } else if (way == 3) {  // through the wall
      if (breaches.empty()) continue;
      b = rnd.i((int)breaches.size());
      if (big && breaches[b].open && !breaches[b].wide) continue;
      p = nicheAt(breaches[b]);
      p.z = BACK_Z - 1.0f;
      score += breaches[b].open ? 2 : big ? 9 : 6;
      if (len(p - away) > 26) score -= 5;
    } else if (way == 4 && !big && deadDoors() > 0) {  // out of the train that never left
      p = deadDoor(rnd.i(deadDoors()));
      p.y = std::max(p.y, BED_Y);
      score += 2;
    } else if (way == 5 && !big && !vents.empty()) {
      g = rnd.i((int)vents.size());
      p = vents[g] - vec3{0, 2.0f, 0};
      score += len(p - away) < 22 ? 4 : -3;
    } else {  // down the stairs from the street
      if (big) continue;           // he does not fit between the turnstiles
      p = {rnd.r(STAIR_X0 + .6f, STAIR_X1 - .6f), 0, rnd.r(STAIR_Z + .8f, STAIR_Z + 2)};
      p.y = floorAt(p);
      if (run.wave < 3) score -= 4;
    }
    const float d = len(p - away);
    if (d < 5) continue;
    if (d < 9) score -= 20;
    if (d < 9 && b < 0 && inSight(p)) continue;
    if (d > 9 && d < 30 && b < 0 && g < 0 && inSight(p)) score -= 9;
    score -= std::max(0.f, d - 34) * .25f;
    bool full = false;
    for (const Zed &z : zed) full |= z.on && !z.dead && len(z.p - p) < .8f;
    if (full) continue;
    if (score > bs) bs = score, best = p, hole = b, vent = g, door = way == 4 && !big && deadDoors() > 0;
  }
  if (bs < -1e8f) best = {away.x > 0 ? -56.f : 56.f, BED_Y, FAR_TRACK_Z};
  if (hole >= 0) breakOpen(breaches[hole], big);
  if (vent >= 0) {
    for (int i = 0; i < propN; i++)
      if (props[i].on && props[i].kind == P_GRATE && props[i].aux == vent) space.loosen(props[i].body, 18, {rnd.r(-1, 1), -2, rnd.r(-1, 1)}, rnd.dir() * 3.f), props[i].fixed = false, props[i].aux = -1, snd.at(SX_CLANK, vents[vent], 1.3f, .7f);
    fxDust(vents[vent] - vec3{0, .3f, 0}, {0, -1, 0}, {.3f, .28f, .25f}, .9f, 2);
  }
  const vec3 f = flat(away - best);
  yaw = hole >= 0 ? PI / 2 : door ? -PI / 2 : best.z > EDGE_Z && best.z < EDGE_Z + 1 && fabsf(best.x) < PLAT_X ? -PI / 2 : atan2f(f.z, f.x);
  return best;
}
int stationWeak(vec3 &out) {
  int best = -1;
  float bs = -1e9f;
  for (int i = 0; i < (int)breaches.size(); i++) {
    const Breach &h = breaches[i];
    const vec3 p = panels[h.panel].pos(h.x, 0, 0), e = flat(p - me.p);
    const float d = len(e);
    if (h.open || d < 4 || d > 32) continue;
    const float s = 7 * dot(e / d, me.look()) - .35f * fabsf(d - 10) + (inSight({p.x, 0, BACK_Z + .5f}) ? 3 : 0);
    if (s > bs) bs = s, best = i, out = {p.x, 0, BACK_Z + 1.0f};
  }
  if (best >= 0) out.y = floorAt(out);
  return best;
}
float stationHole(vec3 p) {
  float x = p.x, best = 3;
  for (const Breach &h : breaches)
    if (const float c = panels[h.panel].pos(h.x, 0, 0).x; h.open && fabsf(c - p.x) < best) best = fabsf(c - p.x), x = c;
  return x;
}
void stationKnock(int i, float k) {
  if (i < 0 || i >= (int)breaches.size()) return;
  Breach &h = breaches[i];
  if (k >= 1) return breakOpen(h, true);
  Panel &p = panels[h.panel];
  const vec3 c = p.pos(h.x, 0, 0);
  for (int r = 0; r < p.nv; r++)
    for (int q = 0; q <= p.nu; q++) {
      const float x = (q + .5f - (r & 1) * .5f) * p.tw - h.x, y = (r + .5f) * p.th - 1.35f, d = sqrtf(x * x + y * y) / (.5f + 1.1f * k);
      uint8_t &s = cells[p.at + r * (p.nu + 1) + q];
      if (d > 1 || s >= CE_BED) continue;
      if (rnd.chance(.45f * (1.2f - d))) {
        addChip(shardKind(tileLook(p, r, std::min(q * 2, p.nu * 2 - 1))), p.pos(h.x + x, y + 1.35f, .05f), vec3{rnd.r(-1, 1), rnd.r(0, 2), rnd.r(1, 4)});
        s = CE_BED;
      } else if (rnd.chance(.6f)) s = CE_CRACK;
    }
  slabs[p.slab].dirty = true;
  for (int n = 0; n < 3; n++) fxDust(c + vec3{rnd.r(-.7f, .7f), rnd.r(.6f, 2.2f), .1f}, {rnd.r(-.3f, .3f), .1f, rnd.r(1.2f, 2.4f)}, {.56f, .5f, .43f}, .9f, 2.4f);
  fxDust({c.x, ceilAt(BACK_Z + .5f) - .1f, BACK_Z + .5f}, {0, -.6f, 0}, {.4f, .37f, .33f}, 1, 2.5f);
  snd.at(SX_CRASH, c, .55f + .4f * k, .55f), snd.at(SX_CHIP, c, .9f, .8f);
}
vec3 stationStart(float &yaw) {
  yaw = PI / 2;
  return {(STAIR_X0 + STAIR_X1) * .5f, .02f, HALL_Z + 1.7f};
}
vec3 stationExit() { return {(STAIR_X0 + STAIR_X1) * .5f, .7f, HALL_Z - 1.4f}; }

// ---- opening one ----
static void wound(int pi, float x, float y, float r, float deep, Rng &q) {  // damage from before he came
  Panel &p = panels[pi];
  for (int row = std::max(p.skip, (int)((y - r * 1.4f) / p.th)); row <= std::min(p.nv - 1, (int)((y + r * 1.4f) / p.th)); row++)
    for (int c = std::max(0, (int)((x - r * 1.4f) / p.tw)); c <= std::min(p.nu, (int)((x + r * 1.4f) / p.tw)); c++) {
      const float dx = (c + .5f - (p.bond && (row & 1) ? .5f : 0)) * p.tw - x, dy = (row + .5f) * p.th - y, d = sqrtf(dx * dx + dy * dy) / r * q.r(.75f, 1.3f);
      uint8_t &s = cells[p.at + row * (p.nu + 1) + c];
      if (d < deep * .6f && p.look != LK_FLOOR)
        s = std::max<uint8_t>(s, CE_CORE);
      else if (d < 1)
        s = std::max<uint8_t>(s, CE_BED);
      else if (d < 1.4f && q.chance(.4f))
        s = std::max<uint8_t>(s, CE_CRACK);
      if (d < 1 && q.chance(.16f)) {
        const vec3 at = p.pos(clampf(x + dx, 0, p.nu * p.tw), y + dy, .15f + q.f() * .8f);
        Chip &k = chips[chipAt];
        chipAt = (chipAt + 1) % CHIPS;
        k = Chip();
        k.on = k.rest = true, k.kind = (uint8_t)(shardKind(tileLook(p, row, stClamp(c * 2, 0, p.nu * 2 - 1)))), k.s = q.r(.6f, 1), k.q = qmul(qaxis({0, 1, 0}, q.r(0, TAU)), qaxis({1, 0, 0}, -PI / 2 + q.r(-.15f, .15f)));
        k.p = {at.x, floorAt(at) + .012f, clampf(at.z, BACK_Z + .05f, FAR_Z - .05f)};
      }
    }
}
void stationOpen(int si, uint32_t seed) {
  Rng r(seed * 31 + si);
  art = stationArt[((si % STATIONS) + STATIONS) % STATIONS];
  const int th = art.theme, id = ((si % STATIONS) + STATIONS) % STATIONS;
  stId = id;
  vaulted = th == TH_VAULT || th == TH_GRAND;
  crownY = th == TH_GRAND ? 5.1f : CEIL_Y;
  static const int WHERE[3] = {4, 14, 9};
  hallAt(WHERE[id % 3], id ? 1.5f * (r.i(3) - 1) : 0.f);
  const int past = std::max(0, run.wave - 1);  // how far the night has gone: later stations have seen more of it
  const bool tiled = vaulted || th == TH_DARK;
  panels.clear(), pics.clear(), cells.clear(), pipes.clear(), breaches.clear(), wallBody.clear(), vents.clear();
  for (Slab &s : slabs) s.g.free();
  slabs.clear();
  slabs.resize(83);
  cells.reserve(200000);
  propN = colN = 0;
  for (Bit &b : bits) b = Bit();
  for (Chip &c : chips) c = Chip();
  std::fill(heap, heap + HEAP_X * HEAP_Z, 0.f);
  for (Jet &j : jets) j = Jet();
  for (Shaky &s : shaky) s = Shaky();
  for (Blaze &b : blazes) b = Blaze();
  fuseN = 0, owed = 0, stClock = 0, chipAt = 0, bitAt = 0, stFlashT = 0;
  bitsBuild();
  propsBuild();
  auto pic = [&](int panel, int c0, int r0, int c1, int r1, vec4 uv, bool over, float em = 0, vec3 tint = {1, 1, 1}) { pics.push_back({panel, c0, r0, c1, r1, uv, over, em, tint}); };
  // The tiled walls. What hangs on a bay goes round in turns
  int content[SLABS];
  for (int i = 0; i < SLABS; i++) {
    const float x0 = -PLAT_X + i * SLAB;
    const bool hall = i == HALL0 || i == HALL1;
    const int w = addPanel(i, {x0, 0, BACK_Z}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, .15f, .075f, 32, 57, LK_WALL, true);
    if (hall) panels[w].skip = 39;
    wallBody.push_back(hall ? solid({x0, HALL_H, BACK_Z - .3f}, {x0 + SLAB, CEIL_Y, BACK_Z}) : solid({x0, 0, BACK_Z - .3f}, {x0 + SLAB, CEIL_Y, BACK_Z}));
    const bool name = i % 3 == 1;
    if (!hall) {
      if (name)
        pic(w, 21, 32, 43, 43, upName[id], false, .25f);
      if (!name || true)
        for (int k = 0; k < 4; k++)
          if (!name || k == 0 || k == 3) pic(w, name ? (k ? 48 : 0) : k * 16, 34, name ? (k ? 64 : 16) : (k + 1) * 16, 42, upFrieze[th], false);
    } else
      for (int k = 0; k < 4; k++) pic(w, k * 16, 43, (k + 1) * 16, 51, upFrieze[th], false);
    content[i] = hall ? -1 : name ? 0 : 1 + r.i(5);
    const int f = addPanel(20 + i, {x0 + SLAB, BED_Y, FAR_Z}, {-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, .15f, .075f, 32, 72, LK_FAR, true);
    if (i % 3 == 0)
      pic(f, 18, 46, 46, 56, upName[id], false, .25f);
    else {
      const int n = r.i(12);
      for (int k = 0; k < 2; k++) pic(f, 9 + k * 25, 22, 9 + k * 25 + 20, 22 + 27 - 5, upPoster[(n + k * 5) % 12], false, .36f, vec3{.92f, .9f, .86f});
    }
    if (r.chance(.4f)) pic(f, 8, 19, 40, 24, upScrawl[r.i(14)], true);
    if (r.chance(th == TH_FLOOD ? .9f : .35f)) pic(f, 10 + r.i(20), 40, 40 + r.i(20), 71, upGrime[r.i(3)], true);
    // ceiling and floor
    if (vaulted) {
      const float up = crownY - 3.15f, half = (EDGE_Z - BACK_Z) * .5f, R_ = (half * half + up * up) / (2 * up), a = asinf(half / R_), arc = 2 * a * R_;
      const int nv = (int)(arc / .3f);
      const int c = addPanel(40 + i, {x0, crownY - R_, (EDGE_Z + BACK_Z) * .5f}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, .3f, arc / nv, 16, nv, LK_CEIL, false);
      panels[c].R = R_, panels[c].a0 = -a;
    } else
      addPanel(40 + i, {x0, CEIL_Y, BACK_Z}, {1, 0, 0}, {0, 0, 1}, {0, -1, 0}, .3f, (EDGE_Z - BACK_Z) / 28, 16, 28, LK_CEIL, false);
    addPanel(40 + i, {x0, 0, EDGE_Z}, {1, 0, 0}, {0, 0, -1}, {0, 1, 0}, .3f, (EDGE_Z - BACK_Z) / 28, 16, 28, LK_FLOOR, false);
  }
  // The fare hall and the ends of the platform
  const int hl = addPanel(80, {HALL_X0, 0, BACK_Z - .1f}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0}, .15f, .075f, 38, 38, LK_WALL, true), hr = addPanel(80, {HALL_X1, 0, HALL_Z}, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, .15f, .075f, 38, 38, LK_WALL, true);
  const int nl = (int)((STAIR_X0 - HALL_X0) / .15f + .5f), nr = (int)((HALL_X1 - STAIR_X1) / .15f + .5f);
  const int ha = addPanel(80, {HALL_X0, 0, HALL_Z}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, .15f, .075f, nl, 38, LK_WALL, true), hc = addPanel(80, {STAIR_X1, 0, HALL_Z}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, .15f, .075f, nr, 38, LK_WALL, true), hb = nr >= nl ? hc : ha;
  pic(hr, 12, 9, 28, 31, upPoster[r.i(12)], false, .36f), pic(hr, 44, 9, 60, 31, upPoster[r.i(12)], false, .36f), pic(hl, 40, 9, 56, 31, upPoster[r.i(12)], false, .36f), pic(hb, 12, 10, 28, 30, upMap, false, .36f);
  pic(hl, 8, 10, 38, 16, upScrawl[r.i(14)], true);
  addPanel(81, {-PLAT_X, 0, 2.2f}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0}, .15f, .075f, 49, 57, LK_WALL, true);
  addPanel(82, {PLAT_X, 0, BACK_Z}, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, .15f, .075f, 49, 57, LK_WALL, true);
  // Columns
  auto column = [&](vec3 p, float top, bool til, float half) {
    Column &c = cols[colN];
    c.g.free();
    c = Column();
    c.p = p, c.top = top, c.tiled = til, c.half = half, c.hp = til ? 230.f : 260.f;
    phys::Spec s;
    s.user = U_STATION, s.sub = 1000 + colN;
    c.body = space.box({half, top * .5f, half}, p + vec3{0, top * .5f, 0}, quat(), s);
    if (til) {
      c.slab = (int)slabs.size();
      slabs.emplace_back();
      const float h = half;
      const int nv = (int)(top / .075f);
      const int a = addPanel(c.slab, p + vec3{-h, 0, h}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, h * .4f, .075f, 5, nv, LK_PILLAR, true);
      addPanel(c.slab, p + vec3{h, 0, -h}, {-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, h * .4f, .075f, 5, nv, LK_PILLAR, true);
      addPanel(c.slab, p + vec3{h, 0, h}, {0, 0, -1}, {0, 1, 0}, {1, 0, 0}, h * .4f, .075f, 5, nv, LK_PILLAR, true);
      addPanel(c.slab, p + vec3{-h, 0, -h}, {0, 0, 1}, {0, 1, 0}, {-1, 0, 0}, h * .4f, .075f, 5, nv, LK_PILLAR, true);
      if (colN % 3 == 1) pic(a, 0, 22, 10, 26, upSign[id], false, .28f), pic(a + 1, 0, 22, 10, 26, upSign[id], false, .28f);
    }
    colN++;
  };
  slabs.reserve(slabs.size() + SLABS);
  const float cz = vaulted ? EDGE_Z - .38f : 1.7f;
  const bool wide = th == TH_VAULT || id == 6;  // wide bays
  // Under a vault they stand at the edge. The three in the middle would stand right before the doors of the middle car, so two between the doors do their work.
  for (int i = 1; i < SLABS; i++) {
    const int mid = i - SLABS / 2;
    if (vaulted && (!mid || (wide && i % 2 && abs(mid) != 1))) continue;
    column({vaulted && abs(mid) == 1 ? mid * 2.55f : -PLAT_X + i * SLAB, 0, cz}, vaulted ? 3.05f : CEIL_Y - .62f, tiled, tiled ? .37f : .14f);
  }
  const int firstMid = colN;
  for (int i = 0; i <= SLABS * 2; i++) column({-PLAT_X + i * SLAB * .5f, BED_Y, MID_Z}, CEIL_Y - .64f - BED_Y, false, .13f);
  auto beam = [&](GpuMesh &g, float H, float half) {
    Mesh m;
    MB b(&m);
    ibeam(b, H, half, art.steel);
    g.commit(cook(m, 0));
  };
  beam(colMesh, CEIL_Y - .62f, .14f), beam(colMidMesh, CEIL_Y - .64f - BED_Y, .13f);
  // The solid world
  const float F = 51.2f;
  solid({-PLAT_X, -1.5f, BACK_Z - 2.4f}, {PLAT_X, 0, EDGE_Z});
  solid({HALL_X0, -1.5f, HALL_Z - .2f}, {HALL_X1, 0, BACK_Z - 2.4f});
  solid({-TUNNEL_X, BED_Y - .5f, 2}, {TUNNEL_X, BED_Y, FAR_Z + .3f});
  solid({-TUNNEL_X, BED_Y, FAR_Z}, {TUNNEL_X, 5.4f, FAR_Z + .3f});
  solid({-F, CEIL_Y, EDGE_Z}, {F, CEIL_Y + .3f, FAR_Z});
  if (vaulted)
    for (int k = 0; k < 10; k++) {
      const float z0 = lerpM(BACK_Z, EDGE_Z, k / 10.f), z1 = lerpM(BACK_Z, EDGE_Z, (k + 1) / 10.f), y0 = ceilAt(z0 + .001f), y1 = ceilAt(z1 - .001f), a = atan2f(y1 - y0, z1 - z0), l = sqrtf((y1 - y0) * (y1 - y0) + (z1 - z0) * (z1 - z0));
      phys::Spec s;
      s.user = U_STATION;
      const vec3 n{0, cosf(a), -sinf(a)};
      space.box({PLAT_X, .15f, l * .5f + .05f}, vec3{0, (y0 + y1) * .5f, (z0 + z1) * .5f} + n * .15f, qaxis({1, 0, 0}, -a), s);
    }
  else
    solid({-PLAT_X, CEIL_Y, BACK_Z - .3f}, {PLAT_X, CEIL_Y + .3f, EDGE_Z});
  solid({HALL_X0 - .3f, 0, HALL_Z - .3f}, {HALL_X0, HALL_H + .2f, BACK_Z}), solid({HALL_X1, 0, HALL_Z - .3f}, {HALL_X1 + .3f, HALL_H + .2f, BACK_Z}), solid({HALL_X0, HALL_H + .2f, HALL_Z}, {HALL_X1, HALL_H + .5f, BACK_Z - .3f});
  solid({HALL_X0, 0, HALL_Z - .3f}, {STAIR_X0, HALL_H + .2f, HALL_Z}), solid({STAIR_X1, 0, HALL_Z - .3f}, {HALL_X1, HALL_H + .2f, HALL_Z});
  solid({STAIR_X0 - .3f, 0, STAIR_Z}, {STAIR_X0, 8, HALL_Z - .3f}), solid({STAIR_X1, 0, STAIR_Z}, {STAIR_X1 + .3f, 8, HALL_Z - .3f}), solid({STAIR_X0, STAIR_H - .4f, STAIR_Z - .6f}, {STAIR_X1, 8, STAIR_Z - .3f});
  for (int i = 0; i < 24; i++) {
    const float dz = (HALL_Z - STAIR_Z) / 24, z = HALL_Z - i * dz, y = (i + 1) * STAIR_H / 24;
    solid({STAIR_X0, std::max(0.f, y - .5f), z - dz - .3f}, {STAIR_X1, y, z});
  }
  for (float s : {-1.f, 1.f}) {
    auto box = [&](float x0, float x1, float y0, float y1, float z0, float z1) { solid({std::min(s * x0, s * x1), y0, z0}, {std::max(s * x0, s * x1), y1, z1}); };
    box(PLAT_X, PLAT_X + .4f, 0, CEIL_Y + 1, BACK_Z - .3f, 2.2f), box(PLAT_X, F + .3f, BED_Y, CEIL_Y, 1.8f, 2.2f), box(F, TUNNEL_X, BED_Y, 5, 2.2f, 3.2f), box(PLAT_X, F, CEIL_Y, CEIL_Y + .3f, 2.2f, EDGE_Z), box(F, TUNNEL_X, 3.5f, 5, 3.2f, FAR_Z);
    endWall[s > 0] = 0, stationEnd(s > 0, false);
    for (int k = 0; k < 6; k++) box(PLAT_X + k * .53f, PLAT_X + (k + 1) * .53f, BED_Y - .1f, -.183f * (k + 1), 2.2f, EDGE_Z);
  }
  // What hangs and stands about
  for (int i = 0; i < SLABS; i++) {
    const float x = -PLAT_X + (i + .5f) * SLAB, wz = BACK_Z;
    const int w = panels.empty() ? 0 : i * 4;  // each bay adds four panels
    if (i == HALL0 || i == HALL1) continue;
    switch (content[i]) {
      case 0:
        if (r.chance(.8f)) addProp(P_BENCH, {x, .002f, wz + .42f}, 0);
        if (r.chance(.5f)) addProp(P_BIN, {x + 1.6f, .002f, wz + .4f}, 0);
        break;
      case 1:
        for (int k = 0; k < 2; k++) pic(w, 10 + k * 26, 9, 10 + k * 26 + 17, 31, upPoster[r.i(12)], false, .36f);
        break;
      case 2:
        addProp(P_SODA, {x - .9f, .002f, wz + .45f}, 0), addProp(P_SNACK, {x + .15f, .002f, wz + .45f}, 0);
        if (r.chance(.6f)) addProp(P_BIN, {x + 1.3f, .002f, wz + .4f}, 0);
        break;
      case 3:
        for (int k = 0; k < 2; k++) addProp(P_PHONE, {x - 1.1f + k * .8f, .95f, wz + .21f}, 0, true);
        pic(w, 40, 9, 57, 31, upPoster[r.i(12)], false, .36f);
        break;
      default:
        breaches.push_back({w, r.r(1.6f, 3.2f), false});
        if (r.chance(.7f)) pic(w, 14, 15, 52, 23, upScrawl[r.i(14)], true);
        break;
    }
    if (content[i] != 1 && r.chance(.55f)) pic(w, 8, 26, 46, 33, upScrawl[r.i(14)], true);
    if (r.chance(th == TH_FLOOD ? .95f : th == TH_DARK ? .7f : .3f)) pic(w, 4 + r.i(24), 14, 36 + r.i(26), 56, upGrime[r.i(3)], true);
    if (r.chance(.3f)) {
      const int c = 6 + r.i(34);
      pic(w, c, 4 + r.i(6), c + 14, 20 + r.i(6), upBlood[r.i(3)], true);
    }
  }
  if (breaches.size() < 3)
    for (int i : {1, 13, 16, 19})
      if (content[i] == 0 && breaches.size() < 4) breaches.push_back({i * 4, .95f, false});
  // The booth, the turnstiles, a gate that somebody has already lifted off
  const bool mirror = id && (seed / 3 + id) & 1;  // which side the booth is on
  addProp(P_BOOTH, {mirror ? HALL_X1 - 1.25f : HALL_X0 + 1.25f, .002f, BACK_Z - 1.2f}, 0, true);
  float gate = mirror ? HALL_X1 - 3.1f : HALL_X0 + 3.1f;
  const float lead = ((STAIR_X0 + STAIR_X1) * .5f - gate) / .98f - .5f;
  gate += (lead - roundf(lead)) * .98f;  // straight in front of the stairs there is a way through, not a post
  for (int k = 0; k < 5; k++) addProp(P_TURN, {gate + (mirror ? -.98f : .98f) * k, .002f, BACK_Z - 1.1f}, 0, true);
  if(LCLine::ride==2 && LCLine::mission==13 && id==LCLine::to(13)){
    LCLine::recorder={HALL_X0+.68f,1.25f,HALL_Z+.59f};
    solid({HALL_X0+.1f,0,HALL_Z+.04f},{HALL_X0+1.26f,2.34f,HALL_Z+1.03f});
  }else addProp(P_NEWS, {HALL_X0 + .6f, .002f, HALL_Z + .5f}, .3f);
  addProp(P_SODA, {HALL_X1 - .55f, .002f, HALL_Z + .5f}, 0);
  addProp(P_BIN, {HALL_X1 - .4f, .002f, HALL_Z + 1.5f}, 0);
  auto spot = [&](float z0, float z1) {
    vec3 p;
    for (int t = 0; t < 30; t++) {
      p = {r.r(-45, 45), .002f, r.r(z0, z1)};
      bool ok = true;
      for (int i = 0; i < propN; i++) ok &= len(flat(props[i].at - p)) > 1.5f;
      for (int i = 0; i < colN; i++) ok &= len(flat(cols[i].p - p)) > 1.1f;
      if (ok) break;
    }
    return p;
  };
  for (int i = 0; i < 9; i++) addProp(P_CASE, spot(-4.4f, 2), r.r(0, TAU));
  for (int i = 0; i < 7; i++) addProp(P_NEWS, spot(-4.6f, 1), r.r(0, TAU));
  for (int i = 0; i < 5; i++) addProp(P_BIN, spot(-4.6f, 1), 0);
  for (int i = 0; i < 5; i++) addProp(P_HORSE, spot(-3, 2), r.r(-.5f, .5f) + (r.chance(.5f) ? PI / 2 : 0));
  addProp(P_CART, spot(-4, 0), r.r(0, TAU)), addProp(P_CART, spot(-4, 0), r.r(0, TAU));
  for (int i = 0; i < 4; i++) addProp(P_BENCH, spot(-2, -.5f), r.chance(.5f) ? 0 : PI);
  for (int i = 0; i < (th == TH_WORKS ? 14 : 5); i++) addProp(P_CONE, spot(-4, 2.6f), 0);
  for (int i = 0; i < std::min(11, (th == TH_WORKS ? 7 : 4) + past / 2);) {  // where one goes up the next is not far
    vec3 p = spot(-4.4f, 1);
    if (r.chance(.45f)) p = cols[r.i(firstMid)].p + vec3{r.r(-.3f, .3f), .002f, -.75f};
    addProp(i & 1 ? P_TANK : P_DRUM, p, r.r(0, TAU)), i++;
    if (r.chance(.5f)) addProp(i & 1 ? P_TANK : P_DRUM, p + vec3{r.chance(.5f) ? .68f : -.68f, 0, r.r(-.35f, 0)}, r.r(0, TAU)), i++;
  }
  if (th == TH_WORKS)
    for (int i = 0; i < 5; i++) addProp(P_SCAF, spot(-3.9f, -2.6f), r.r(-.1f, .1f));
  for (int i = 2; i < SLABS; i += 4) hangProp(P_SIGN, {-PLAT_X + i * SLAB + 2.4f, vaulted ? 2.65f : 2.95f, .55f}, PI / 2, .7f, .55f, r.chance(.2f));
  if (!vaulted)
    for (int k = 0; k < 4; k++) {
      const vec3 p{-38 + k * 24.f + r.r(-1, 1), CEIL_Y, -1.1f - 1.4f * (k & 1)};
      vents.push_back(p);
      const int g = addProp(P_GRATE, p - vec3{0, .07f, 0}, 0, true);
      if (g >= 0) props[g].aux = k;
    }
  if (!vaulted) {  // the air duct, with a hole where a length has come down
    const int gap = r.i(SLABS);
    for (int i = 0; i < SLABS; i++)
      if (i != gap) hangProp(P_DUCT, {-PLAT_X + (i + .5f) * SLAB, 3.72f, -3.5f}, 0, CEIL_Y - 3.92f, 1.7f, r.chance(.06f));
  }
  // Lamps
  auto lamp = [&](int i, float bright, float flick, bool on) {
    if (i < 0) return;
    props[i].lit = on, props[i].bright = bright, props[i].flick = flick;
  };
  bool dark = false;
  for (int i = 0; i < SLABS; i++) {
    const float x = -PLAT_X + (i + .5f) * SLAB;
    const float bad = th == TH_DARK ? .72f : th == TH_FLOOD ? .30f : th == TH_WORKS ? .45f : .16f;
    const float fl = r.chance(.22f) ? r.r(.25f, .85f) : 0;
    if (th == TH_GRAND) {
      if (i & 1 || i == 10) lamp(hangProp(P_GLOBE, {x + (i == 10 ? 2.4f : 0), 3.35f, -.9f}, 0, crownY - 3.8f, .06f), 1, r.chance(.12f) ? .4f : 0, !r.chance(.12f));
    } else if (th == TH_WORKS && i % 3 == 2)
      lamp(addProp(P_WORK, {x, .002f, r.r(-4.4f, -3)}, r.r(-.6f, .6f)), 1, 0, true);
    else {
      const float y = vaulted ? 3.5f : 3.25f, chain = ceilAt(-1.2f) - y - .08f;
      const bool one = r.chance(th == TH_DARK ? .4f : .13f);
      dark = r.chance(bad) && (!dark || th == TH_DARK);
      lamp(hangProp(P_TUBE, {x, y, -1.2f}, 0, chain, .62f, one), 1, fl, !dark);
    }
    if (th == TH_DARK && i % 3 == 1) lamp(hangProp(P_RED, {x, 2.9f, BACK_Z + .22f}, 0, .05f, .02f), 1, .02f, true);
    if (i % 2 == 0) lamp(hangProp(P_BULB, {x, 3.0f, FAR_Z - .25f}, 0, .3f, .01f), 1, r.chance(.2f) ? .5f : 0, th != TH_DARK || i % 4 == 0);
  }
  for (float s : {-2.6f, 2.6f}) lamp(hangProp(P_TUBE, {(HALL_X0 + HALL_X1) * .5f + s, 2.62f, -8.2f}, PI / 2, .2f, .62f), .8f, s < 0 ? .3f : 0, true);
  for (float x : {-86.f, -72.f, -58.f, 58.f, 72.f, 86.f}) lamp(hangProp(P_BULB, {x, 2.9f, x > 0 ? FAR_Z - .25f : 3.5f}, 0, .3f, .01f), .8f, r.chance(.4f) ? .6f : 0, r.chance(.8f));
  // What has happened here already
  const int marks_ = (th == TH_WHITE || th == TH_GRAND ? 26 : th == TH_VAULT ? 32 : th == TH_WORKS ? 50 : 64) + 5 * std::min(past, 12);
  for (int k = 0; k < marks_; k++) {
    const int i = r.i((int)panels.size());
    const Panel &p = panels[i];
    if (p.look == LK_FLOOR && r.chance(.5f)) continue;
    const float big = p.look == LK_CEIL ? r.r(.3f, 1.1f) : p.look == LK_PILLAR ? r.r(.1f, .3f) : r.r(.06f, th == TH_WORKS ? .8f : .45f);
    wound(i, r.r(0, p.nu * p.tw), r.r(p.skip * p.th, p.nv * p.th), big, r.r(-.5f, 1.1f), r);
  }
  if (th == TH_WORKS)  // whole bays stripped for new tiles that never came
    for (int i : {2, 9, 10, 15}) {
      Panel &p = panels[i * 4];
      for (int row = 5; row < 33; row++)
        for (int c = 2; c < p.nu - 1; c++)
          if (row < 29 + 3 * sinf(c * .7f)) cells[p.at + row * (p.nu + 1) + c] = (uint8_t)(row + c * 2 > 38 + 6 * sinf(row * .5f) ? CE_BED : CE_CORE);
    }
  shellBuild(r);
  auto heapUp = [&](vec3 p, int n, float wide_, bool wall) {  // what fell when it happened
    for (int k = 0; k < n; k++) {
      const float a = r.r(0, TAU), d = wide_ * sqrtf(r.f()) * r.r(.5f, 1.3f);
      const vec3 at{clampf(p.x + cosf(a) * d, -47, 47), 0, clampf(p.z + sinf(a) * d, BACK_Z + .06f, EDGE_Z - .1f)};
      if (at.z < BACK_Z + .1f && at.x > HALL_X0 && at.x < HALL_X1) continue;
      const bool brick = k % 4 == 0;
      addChip(brick ? (wall && r.chance(.7f) ? BT_BRICK : BT_LUMP) : shardKind(wall ? 0 : 8), at + vec3{0, .3f + r.f(), 0}, {}, brick ? r.r(.6f, 1) : 1);
    }
  };
  for (int k = 0; k < std::min(6, (past - 1) / 2 + (past > 2)); k++) {  // somebody has been here with bigger things than a mop
    int i;
    do i = r.i(SLABS);
    while (i == HALL0 || i == HALL1);
    const float x = r.r(.8f, 4.f), x0 = -PLAT_X + i * SLAB;
    switch (k % 4) {
      case 0: crater(i * 4, x, r.r(1, 2.2f), r.r(.8f, 1.5f), 1, {}, 0, true), heapUp({x0 + x, 0, BACK_Z + .5f}, 150, 1.4f, true); break;
      case 1: crater(i * 4 + 2, x, r.r(2, 6), r.r(.7f, 1.3f), .9f, {}, 0, true), heapUp({x0 + x, 0, -1}, 90, 1.6f, false); break;
      case 2:
        if (!tiled) {
          Column &c = cols[r.i(firstMid)];
          c.lean = norm(vec3{r.r(-1, 1), 0, r.r(-1, .3f)}) * r.r(.2f, .45f), c.hp = 130;
          columnBent(c);
        }
        crater(i * 4 + 3, x, r.r(2, 7), r.r(.6f, 1), .7f, {}, 0, true), heapUp({x0 + x, 0, 0}, 60, 1.8f, false);
        break;
      case 3:
        if (!breaches.empty()) breakOpen(breaches[r.i((int)breaches.size())], r.chance(.5f), true);
        break;
    }
  }
  for (int k = 0; k < std::min(3, past / 3); k++) addBlaze(spot(-4, 2), r.r(60, 200), r.r(.5f, .9f));
  for (Slab &s : slabs) {
    s.dirty = true;
    if (!trainTunnel()) slabMesh(s);  // else stationAhead() does it, a few a picture
  }
  flowBase();
  for (const Breach &h : breaches)
    if (h.open) flowNiche(h);
  flowBlocks();
  memset(flDist, 0xff, sizeof flDist);
  flBusy = false, flWait = 0, stFlowOld = false, flTo = {1e6f, 0, 0};
  stCookN = 0, stCookMs = 0;
  if (th != TH_DARK)
    for (int i = 1; i < SLABS; i += 2) {
      if (i == HALL0 || i == HALL1) continue;
      const int k = hangProp(P_RED, {-PLAT_X + i * SLAB + .3f, 2.86f, BACK_Z + .22f}, 0, .05f, .02f);
      if (k >= 0) props[k].aux = BATTERY, props[k].flick = .02f, props[k].bright = .8f;
    }
  if (th == TH_FLOOD)
    for (int k = 0; k < 5; k++) addJet({r.r(-40, 40), k & 1 ? 3.6f : CEIL_Y - .1f, k & 1 ? BACK_Z + .22f : r.r(-3, 1)}, {0, -1, k & 1 ? .5f : 0.f}, 1, 1e9f);
  if (th != TH_GRAND)
    for (int k = 0; k < 3; k++) addJet({r.r(-40, 40), k ? 3.7f : BED_Y + .2f, k ? BACK_Z + .26f : 7.2f}, {0, k ? .2f : 1.f, k ? .8f : 0.f}, 0, 1e9f);
  for (Jet &j : jets)
    if (j.on) j.k = .35f;
  owed = 0;
  ratsOpen(r);
  stReady = true;
}

// ---- every tick ----
static float sag = 0;  // seconds for which the lamps still dip
static void liveRail(float dt) {  // 625 volts do not care who it is. Most of them step over it, some do not, and whoever is thrown onto it stays there
  static float wait[ZMAX];
  sag -= dt;
  for (int i = 0; i < ZMAX; i++) {
    Zed &z = zed[i];
    wait[i] = std::max(0.f, wait[i] - dt);
    if (!z.on || z.dead || wait[i] > 0 || z.p.y > RAIL3_Y || z.p.y < BED_Y - .3f || fabsf(z.p.x) > TUNNEL_X) continue;
    const float r = z.p.z < MID_Z ? RAIL3_Z : RAIL3_FAR_Z;
    if (fabsf(z.p.z - r) > .17f) continue;
    const bool thrown = len(flat(z.knock)) > 1.5f || z.act == Zed::STAGGER || z.act == Zed::FALL || z.act == Zed::CRAWL;
    if (!thrown && !rnd.chance(dt * .55f)) continue;
    wait[i] = .8f;
    const vec3 foot{z.p.x, RAIL3_Y, r};
    const vec3 a[4] = {foot, z.p + vec3{rnd.r(-.2f, .2f), .5f, rnd.r(-.2f, .2f)}, z.p + vec3{rnd.r(-.25f, .25f), 1.1f, rnd.r(-.2f, .2f)}, z.p + vec3{rnd.r(-.4f, .4f), 1.7f, rnd.r(-.4f, .4f)}};
    fxArc(a, 4), fxSparks(foot, {0, 1, 0}, 5), fxDust(z.p + vec3{0, 1, 0}, {0, .7f, 0}, {.16f, .15f, .14f}, .7f, 2.4f);
    snd.at(SX_RICO, foot, 1.2f, .5f), snd.at(SX_BOOM, foot, .3f, 1.8f);
    sag = .45f;
    ZHit h;
    h.z = i, h.part = ZP_CHEST, h.p = z.p + vec3{0, .9f, 0}, h.n = {0, 1, 0};
    hordeHurt(h, z.kind == Z_BOSS ? 90.f : 420.f, vec3{rnd.r(-2, 2), 4, z.p.z < r ? -5.f : 5.f}, -1);
  }
}
void stationTick(float dt) {
  if (!stReady) return;
  static bool odd = false;
  odd = !odd;
  stClock += dt;
  popNow = 0, bitNew = 0;
  stFlashT = std::max(0.f, stFlashT - dt);
  for (int i = 0; i < fuseN; i++)
    if ((fuses[i].t -= dt) <= 0) {
      const auto f = fuses[i];
      fuses[i--] = fuses[--fuseN];
      boom(f.p, f.r, f.power);
    }
  for (Shaky &s : shaky)
    if (s.panel >= 0 && (s.t -= dt) <= 0) {
      const int p = s.panel;
      s.panel = -1;
      if (popTile(p, s.cell, {0, 0, 0}, .1f)) {
        const vec3 at = cellAt(panels[p], s.cell, .05f);
        fxTile(at, panels[p].n, shardCol(0), .3f);
        if (rnd.chance(.5f)) snd.at(SX_CHIP, at, .35f, rnd.r(1.1f, 1.5f));
      }
    }
  if (odd)  // the light shards
    for (Chip &c : chips) {
      if (!c.on || c.rest) continue;
      const float h = dt * 2;
      c.v.y -= 9.8f * h;
      c.p += c.v * h;
      const float w = len(c.w) * h;
      if (w > 1e-4f) c.q = qnorm(qmul(qaxis(norm(c.w), w), c.q));
      if (c.p.z < BACK_Z + .03f && c.v.z < 0 && c.p.y > 0 && !(c.p.x > HALL_X0 && c.p.x < HALL_X1)) c.p.z = BACK_Z + .03f, c.v.z *= -.3f;
      if (c.p.z > FAR_Z - .03f && c.v.z > 0) c.p.z = FAR_Z - .03f, c.v.z *= -.3f;
      if (c.v.y < 0) {
        const int hp = heapAt(c.p);
        const float g = floorAt(c.p) + (c.kind < BT_BRICK ? .012f : bitArt[c.kind].half.y * .8f) + (hp >= 0 ? heap[hp] : 0);
        if (c.p.y < g) {
          if (c.p.y < g - .35f && c.p.z < EDGE_Z + .5f && c.p.z > EDGE_Z - .3f) {
            c.p.z = EDGE_Z + .1f, c.v.z = fabsf(c.v.z);
            continue;
          }
          c.p.y = g;
          if (c.v.y > -1.1f) {
            c.rest = true;
            if (hp >= 0) {  // it slides down to where the heap is lower
              int to = hp;
              for (int q : {hp - 1, hp + 1, hp - HEAP_X, hp + HEAP_X})
                if (q >= 0 && q < HEAP_X * HEAP_Z && heap[q] + .012f < heap[to] && fabsf(floorAt(c.p + vec3{(float)(q == hp + 1) - (float)(q == hp - 1), 0, (float)(q == hp + HEAP_X) - (float)(q == hp - HEAP_X)} * HEAP_C) - floorAt(c.p)) < .05f) to = q;
              if (to != hp) c.p += vec3{(float)(to == hp + 1) - (float)(to == hp - 1), 0, (float)(to == hp + HEAP_X) - (float)(to == hp - HEAP_X)} * HEAP_C, c.p.z = std::max(c.p.z, BACK_Z + .04f), c.p.y -= heap[hp] - heap[to];
              heap[to] = std::min(.2f, heap[to] + chipRise(c));
            }
            const float yaw = rnd.r(0, TAU);
            if (c.kind >= BT_BRICK) {
              c.q = qmul(qaxis({0, 1, 0}, yaw), qaxis({1, 0, 0}, rnd.r(-.3f, .3f)));
              continue;
            }
            c.q = qmul(qaxis({0, 1, 0}, yaw), qaxis({1, 0, 0}, (rnd.chance(.6f) ? -1.f : 1.f) * PI / 2 + rnd.r(-.12f, .12f)));
          } else
            c.v = {c.v.x * .55f, -c.v.y * .28f, c.v.z * .55f}, c.w = rnd.dir() * rnd.r(3, 12);
        }
      }
    }
  for (Jet &j : jets) {
    if (!j.on) continue;
    if ((j.t -= dt) <= 0) {
      if (j.kind == 1 && j.k > .2f)
        j.k *= .3f, j.t = 30;  // it goes on dripping
      else
        j.on = false;
      continue;
    }
    if (j.kind == 0) {
      if (odd) fxSteam(j.p, j.d, j.k);
    } else if (j.kind == 1)
      fxWater(j.p, j.d, j.k > .9f ? 1.f : j.k > .3f ? .25f : 0.f);
    else if (rnd.chance(dt * 1.6f)) {
      fxSparks(j.p, {0, -1, 0}, rnd.r(.8f, 2.4f));
      stFlash = j.p, stFlashT = .08f;
      snd.at(SX_POP, j.p, .4f, 1.6f);
    }
  }
  // Things that fell on something
  for (const phys::Knock &k : space.knocks()) {
    if (k.speed < 2.2f) break;
    for (int s = 0; s < 2; s++) {
      const int user = s ? k.userB : k.userA, sub = s ? k.subB : k.subA;
      if (user == U_PROP && sub >= 0 && sub < propN && props[sub].on) {
        Prop &q = props[sub];
        const float was = owed;
        const bool notHis = stClock < 3 || (q.kind == P_GRATE && q.aux < 0);  // what hung by one end from the start, and what the dead pushed out of the ceiling
        if (isLamp(q.kind) && k.speed > 2.6f && q.lit) lampOut(q);
        if (q.kind == P_DUCT && k.speed > 3 && !(q.rope[0] && q.rope[1])) {  // thin sheet: it does not survive the floor, and does not lie across his way
          hordeBlast(k.p, 1.3f, 120, 2, -1);
          breakProp(sub, {0, 0, 0});
          if (notHis) owed = was;
          continue;
        }
        if (k.speed > 6 && !q.fixed) hurtProp(sub, k.p, {0, 0, 0}, (k.speed - 5) * 3);
        if (notHis) owed = was;
        if (k.speed > 3.4f && propArt[q.kind].mass > 8 && !q.fixed) hordeBlast(k.p, .8f, std::min(170.f, propArt[q.kind].mass * k.speed * .4f), 2, -1);  // whoever it lands on
      } else if (user == U_SHARD && sub >= 0 && sub < BITS) {
        Bit &b = bits[sub];
        if (b.said || !b.body) continue;
        b.said = true;
        const bool heavy = bitArt[b.kind].heavy;
        if (heavy && k.speed > 3 && b.kind != BT_PLANK) fxDust(k.p, {0, .4f, 0}, {.55f, .52f, .46f}, .5f, 1.6f), hordeBlast(k.p, .75f, 60, 1.5f, -1);  // its thud comes from the noise
      }
    }
  }
  static float slow = 0;
  if ((slow += dt) > .1f) {
    slow = 0;
    for (Bit &q : bits)  // something heavy on his own head
      if (q.body && !q.hit && bitArt[q.kind].heavy) {
        const phys::Body s = space.get(q.body);
        const vec3 e = s.p - me.eye();
        if (s.awake && s.v.y < -3 && fabsf(e.y) < .7f && len(flat(e)) < .55f) q.hit = true, hurtMe(bitArt[q.kind].mass > 60 ? 28.f : 12.f, s.p, -1);
      }
    int loose = 0;
    for (const Bit &q : bits) loose += q.body != 0;
    for (int i = 0, n = 0; i < BITS && loose > 230 && n < 10; i++) {  // the oldest that lie still. The big ones keep their bodies: one can stand on them
      Bit &q = bits[(bitAt + i) % BITS];
      if (!q.body || q.kind == BT_LUMP3 || q.kind == BT_SLAB || q.kind == BT_BEAM || q.kind == BT_HANDSET || space.get(q.body).awake) continue;
      bitSettle(q), loose--, n++;
    }
    const bool rolls = trainState() == TR_COMING || trainState() == TR_GOING || trainState() == TR_CLOSING;
    for (int i = 0; i < propN; i++) {
      Prop &q = props[i];
      if (!q.on) continue;
      if (q.kind == P_PHONE) {
        const float d = len(q.at - me.p);
        if (q.ring > 0) {
          if (rnd.chance(.06f)) snd.at(SX_PHONE, q.at, .9f), q.ring -= 1;
        } else if (!q.hand && d < 12 && rnd.chance(.0015f))
          q.ring = 5;
      }
      if (q.kind == P_RED && q.aux == BATTERY && !q.lit) {
        bool dark = true;
        for (int k = 0; k < propN && dark; k++) dark = !(props[k].on && props[k].lit && props[k].kind != P_RED && props[k].at.z < EDGE_Z && fabsf(props[k].at.x - q.at.x) < 7);
        if (dark) q.lit = true, snd.at(SX_CLICK, q.at, .5f, .5f);
      }
      if (rolls && (q.rope[0] || q.rope[1]) && q.kind != P_PHONE && q.kind != P_DUCT && rnd.chance(.12f) && trainSpeed() > 2) space.push(q.body, vec3{rnd.r(.2f, 1), 0, rnd.r(-.5f, .5f)} * (propArt[q.kind].mass * .35f), space.get(q.body).p);
      if (q.lit && q.flick > .3f && rnd.chance(.004f)) snd.at(SX_CLICK, q.at, .3f, .6f);
    }
    if (owed > 0) broke((long)owed, owedAt), owed = 0;
  }
  static float lick = 0;
  const bool bite = (lick += dt) > .4f;
  if (bite) lick = 0;
  for (Blaze &b : blazes) {
    if (b.t <= 0) continue;
    b.t -= dt;
    fxFire(b.p, b.size * sat(b.t * .25f + .15f));
    if (!bite) continue;
    if (rnd.chance(.4f)) snd.at(SX_SPLINTER, b.p, .16f, rnd.r(1.6f, 2.2f));
    for (Zed &z : zed)
      if (z.on && !z.dead && len(flat(z.p - b.p)) < .3f + b.size * .35f && fabsf(z.p.y - b.p.y) < .8f) z.burn = std::max(z.burn, 3.f);
    if (len(flat(me.p - b.p)) < .25f + b.size * .3f && fabsf(me.p.y - b.p.y) < .8f) hurtMe(3, b.p, -1);
  }
  ratsTick(dt);
  liveRail(dt);
  flowTick(dt);
}

// ---- every picture ----
static float lampNow(const Prop &q, int i) {  // 0..1
  if (!q.lit) return 0;
  if (sag > 0 && q.kind != P_RED) return q.bright * (.33f + .12f * sinf(stClock * 7 + i * 1.7f) + .07f * sinf(stClock * 17 + i * 3.1f));  // somebody is lying on the live rail: they sag and swim, all of them, so no strobe
  if (q.flick <= 0) return q.bright;
  if (!front.flicker) return q.bright * (1 - .5f * q.flick);
  const float t = stClock * 13 + i * 7.31f, n = sinf(t) * sinf(t * 2.37f + 1) * sinf(t * .31f + i);
  const float slow = sinf(stClock * .7f + i * 1.9f);
  if (slow < q.flick * 2 - 1.15f) return n > .1f ? q.bright * .7f : 0;
  return n > .42f - q.flick * .3f ? q.bright * .35f : q.bright;
}
static Cooked stShellNext;
static size_t stShellSent = 0;
static bool shellArrives(size_t most) {  // the building's own mesh, by the megabyte: a portion a picture as long as nobody sees it
  if (stShellJob.valid()) {
    if (most != SIZE_MAX && stShellJob.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return false;
    stShellNext = stShellJob.get();
    stShellSent = 0;
  }
  if (stShellNext.v.empty()) return true;
  if (!stShell.trickle(stShellNext, stShellSent, most)) return false;
  stShellNext = Cooked();
  return true;
}
void stationAhead() {  // in the tunnel, a little in every picture
  if (!stReady) return;
  int k = 0;
  for (Slab &s : slabs)
    if (s.dirty && k++ < 4) slabMesh(s);
  if (!k) shellArrives(512 * 1024);
}
void stationDraw(MB &b, const View &v, float mix) {
  if (!stReady) return;
  for (Slab &s : slabs)
    if (s.dirty && !s.g.n) slabMesh(s);
  for (int k = 0; k < 2; k++) {  // damaged walls are made again, two in a picture: those that have waited longest
    Slab *w = nullptr;
    for (Slab &s : slabs)
      if (s.dirty && (!w || s.since > w->since)) w = &s;
    if (!w) break;
    slabMesh(*w);
    w->since = 0;
  }
  for (Slab &s : slabs) {
    if (s.dirty) s.since += 1;
    if (s.g.n) R.statics.push_back(&s.g);
  }
  if (!stShell.n || !stShellJob.valid() || stShellJob.wait_for(std::chrono::seconds(0)) == std::future_status::ready) shellArrives(SIZE_MAX);
  R.statics.push_back(&stShell);
  for (Trim &t : trims)
    if (t.g.n) R.statics.push_back(&t.g);
  looseDraw(b, v.eye);
  ratsDraw(v.eye);
  for (int i = 0; i < colN; i++) {
    const Column &c = cols[i];
    if (!c.up || c.tiled) continue;
    if (c.bent)
      R.statics.push_back(&c.g);
    else
      R.inst(c.p.z > MID_Z - .1f ? &colMidMesh : &colMesh, mTrans(c.p));
  }
  for (const Bit &q : bits)
    if (q.body) {
      const phys::Body s = space.get(q.body, mix);
      if (s.on) R.inst(&bitArt[q.kind].g, placed(s.p, s.q));
    }
  const vec3 look = norm(v.at - v.eye);
  static std::vector<const Chip *> seen[BT_N];
  for (const Chip &c : chips) {
    if (!c.on) continue;
    const vec3 e = c.p - v.eye;
    const float d = dot(e, e);
    if (d > (c.kind >= BT_BRICK ? 2500 : c.s < .7f ? 200 : 900) || (d > 9 && dot(e, look) < .4f * sqrtf(d))) continue;
    seen[c.kind].push_back(&c);
  }
  for (int k = 0; k < BT_N; k++) {  // kind by kind, so that the renderer has nothing left to sort
    for (const Chip *c : seen[k]) R.inst(&bitArt[k].g, placed(c->p, c->q) * mScale(c->s));
    seen[k].clear();
  }
  const vec3 fwd = look;
  for (int i = 0; i < propN; i++) {
    const Prop &q = props[i];
    if (!q.on) continue;
    const phys::Body s = space.get(q.body, mix);
    const float k = isLamp(q.kind) ? lampNow(q, i) : 0;
    const PropArt &a = propArt[q.kind];
    R.inst(isLamp(q.kind) ? (k > .3f ? &a.g : &a.g2) : q.kind == P_BOOTH && q.aux ? &a.g2 : &a.g, placed(s.p, s.q));
    const float away = len(s.p - v.eye);
    if (q.kind != P_PHONE && away < 34)
      for (int c = 0; c < 2; c++) {  // chains
        if (!q.rope[c]) continue;
        const vec3 A = s.p + qrot(s.q, q.tie[c]), B = q.hang[c];
        b.st = S(0x2a2c2c, M_METAL, .6f, 0, .5f);
        b.cyl(A, B, .007f, .007f, 4, false);
        if (away < 9)
          for (float t = .05f; t < 1; t += .12f) b.box(lerpM(A, B, t), {.012f, .02f, .005f});
      }
    if (q.kind == P_PHONE && q.hand && space.has(q.hand) && away < 20) {  // the cord
      const phys::Body h = space.get(q.hand, mix);
      const vec3 A = s.p + qrot(s.q, {-.1f, -.3f, .2f}), B = h.p;
      vec3 last = A;
      const float slack = std::max(0.f, .75f - len(B - A)) * .5f;
      b.st = S(0x9a9ea0, M_METAL, .4f, 0, .8f);
      for (int t = 1; t <= 6; t++) {
        const vec3 p = lerpM(A, B, t / 6.f) - vec3{0, slack * sinf(PI * t / 6), 0};
        b.cyl(last, p, .008f, .008f, 5, false);
        last = p;
      }
    }
    if (k <= 0 || (away > 45 && dot(s.p - v.eye, fwd) < 0)) continue;
    switch (q.kind) {
      case P_TUBE: R.light(s.p - qrot(s.q, {0, .12f, 0}), ((int)floorf(s.p.x/SLAB)&1 ? vec3{.20f,1.22f,2.35f} : vec3{1.52f,.25f,1.35f}) * k, 9.5f).tube = qrot(s.q, {.74f, 0, 0}); break;
      case P_GLOBE: R.light(s.p - vec3{0, .25f, 0}, vec3{.48f,1.83f,3.0f} * k, 11.5f); break;
      case P_WORK: R.light(s.p + qrot(s.q, {0, .72f, .25f}), vec3{3.15f,.49f,1.22f} * k, 11, norm(qrot(s.q, {0, .12f, 1})), .25f); break;
      case P_BULB: R.light(s.p - vec3{0, .1f, 0}, vec3{1.4f,.24f,.62f} * k, 7.5f); break;
      case P_RED: R.light(s.p + vec3{0, -.05f, .15f}, vec3{1.7f, .13f, .06f} * (k * (.75f + .25f * sinf(stClock * 2.2f))), 8.5f); break;
    }
  }
  const float sx = (STAIR_X0 + STAIR_X1) * .5f;
  if (v.eye.z < 8 && fabsf(v.eye.x - sx) < 40) {
    R.light({sx, STAIR_H + 1.6f, STAIR_Z + .8f}, {.42f, .66f, 1.35f}, 12);
    R.light({sx + 1, STAIR_H + 2.6f, STAIR_Z - 1.2f}, {1.6f,.13f,.64f}, 6);
    for (int i = 0; i < propN; i++)
      if (props[i].on && props[i].kind == P_BOOTH) R.light(props[i].at + vec3{0, .75f, .2f}, {.2f,.96f,1.7f}, 3.4f);
  }
  // Moving pools of light from the overhead service rail, throttled in the unpowered stations.
  for(int j=-2;j<=2;++j){
    const float x=(floorf(v.eye.x/9.f)+j+.5f)*9.f;
    if(fabsf(x)>PLAT_X) continue;
    const bool pink=(int)floorf(x/9.f)&1;
    const float watt=(art.theme==TH_DARK?.21f:1.f)*(.92f+.08f*sinf(stClock*1.8f+x));
    R.light({x,2.9f,2.54f},(pink?vec3{1.22f,.33f,.127f}:vec3{.135f,.71f,1.22f})*watt,6.f).tube={1.66f,0,0};
    R.light({x,2.82f,BACK_Z+.73f},(pink?vec3{.055f,.72f,1.42f}:vec3{1.09f,.32f,.15f})*watt,5.f).tube={1.4f,0,0};
  }
  for (float s : {-1.f, 1.f}) R.light({s * 50.6f, 2.5f, EDGE_Z + .2f}, s < 0 ? vec3{1.1f, .1f, .05f} : vec3{1.1f, .1f, .05f}, 5), R.light({s * 50.6f, 2.3f, FAR_Z - .4f}, {.08f, .9f, .4f}, 5);
  for (int i = 0; i < propN; i++)
    if (props[i].on && (props[i].kind == P_SODA || props[i].kind == P_SNACK) && len(props[i].at - v.eye) < 25) {
      const Prop &q = props[i];
      const phys::Body s = space.get(q.body, mix);
      R.light(s.p + qrot(s.q, {0, .1f, .9f}), q.kind == P_SODA ? vec3{.75f, .22f, .2f} : vec3{.3f, .45f, .55f}, 2.6f);
    }
  if (stFlashT > 0) R.light(stFlash, vec3{2.2f, 1.9f, 1.6f} * std::min(1.f, stFlashT * 8), 7);
}
}  // namespace stn
void stationPaint(Atlas &a) { stn::stationPaint(a); }
void stationOpen(int i, uint32_t seed) { stn::stationOpen(i, seed); }
void stationEnd(int side, bool open) { stn::stationEnd(side, open); }
void stationTick(float dt) { stn::stationTick(dt); }
void stationDraw(MB &b, const View &v, float mix) { stn::stationDraw(b, v, mix); }
void stationAhead() { stn::stationAhead(); }
void stationShot(const phys::Hit &h, vec3 d, int arm, float power) { stn::stationShot(h, d, arm, power); }
void stationBlast(vec3 p, float r, float power) { stn::stationBlast(p, r, power); }
bool stationSaw(const phys::Hit &h, vec3 d, float dt) { return stn::stationSaw(h, d, dt); }
vec3 stationStart(float &yaw) { return stn::stationStart(yaw); }
vec3 stationExit() { return stn::stationExit(); }
vec3 spawnAt(int kind, vec3 away, float &yaw) { return stn::spawnAt(kind, away, yaw); }
vec3 flow(vec3 from, vec3 to, float r) { return stn::flow(from, to, r); }
float floorAt(vec3 p) { return stn::floorAt(p); }
bool walkable(vec3 p, float r) { return stn::walkable(p, r); }
int stationWeak(vec3 &out) { return stn::stationWeak(out); }
float stationHole(vec3 p) { return stn::stationHole(p); }
void stationKnock(int i, float k) { stn::stationKnock(i, k); }
}  // namespace under
