  // ---- printed art of the west side: billboards, theatre boards, names in stone and neon. Every brand and show is made up ----
  inline static vec4 twWide[16], twTall[12], twShow[16], twBlade[8], twTick[2], twName[10], twCarve[3], twWin[4], twDoor[2], twWork[4], twGate, twClock, twYear,
      twBus[3], twBag, twPort, twCup, twFlag, twPosh[8];
  static void wGrad(Paint &p, unsigned lo, unsigned hi, float x, float y, float w, float h, int n = 48) {
    for (int i = 0; i < n; i++) p.fill(hex(mix3(lo, hi, (i + .5f) / n)), x, y + h * i / n, w, h / n + 1);
  }
  static void wCity(Paint &p, unsigned c, unsigned lit, float y, float h, int seed) {
    Rng r(seed);
    for (float x = 0; x < p.w;) {
      float w = r.r(12, 34), q = h * r.r(.35f, 1);
      p.fill(c, x, y, w - 1, q);
      if (r.chance(.3f)) p.fill(c, x + w * .45f, y + q, 2, h * .18f);
      for (float a = x + 3; a < x + w - 4; a += 5)
        for (float b = y + 4; b < y + q - 5; b += 7)
          if (r.chance(.35f)) p.fill(lit, a, b, 2.4f, 3.6f);
      x += w;
    }
  }
  static void wBottle(Paint &p, float x, float y, float s, unsigned c, unsigned lab) {
    p.poly(c, {{x - 20 * s, y},
               {x + 20 * s, y},
               {x + 21 * s, y + 60 * s},
               {x + 17 * s, y + 74 * s},
               {x + 21 * s, y + 92 * s},
               {x + 9 * s, y + 122 * s},
               {x + 8 * s, y + 150 * s},
               {x - 8 * s, y + 150 * s},
               {x - 9 * s, y + 122 * s},
               {x - 21 * s, y + 92 * s},
               {x - 17 * s, y + 74 * s},
               {x - 21 * s, y + 60 * s}});
    p.fill(lab, x - 20.5f * s, y + 24 * s, 41 * s, 32 * s);
    p.fill(0xe8e0d0, x - 9 * s, y + 150 * s, 18 * s, 9 * s);
    p.fill(0xffffff, x - 14 * s, y + 6 * s, 4 * s, 84 * s, .35f);
  }
  static void wShoe(Paint &p, float x, float y, float s, unsigned a, unsigned b) {
    p.poly(b, {{x - 100 * s, y}, {x + 96 * s, y}, {x + 108 * s, y + 14 * s}, {x + 100 * s, y + 24 * s}, {x - 102 * s, y + 24 * s}});
    p.poly(a, {{x - 100 * s, y + 24 * s},
               {x + 102 * s, y + 24 * s},
               {x + 94 * s, y + 44 * s},
               {x + 50 * s, y + 56 * s},
               {x + 2 * s, y + 92 * s},
               {x - 14 * s, y + 118 * s},
               {x - 66 * s, y + 112 * s},
               {x - 84 * s, y + 104 * s},
               {x - 98 * s, y + 64 * s}});
    p.poly(b, {{x - 90 * s, y + 40 * s}, {x - 20 * s, y + 34 * s}, {x + 40 * s, y + 60 * s}, {x - 22 * s, y + 48 * s}, {x - 88 * s, y + 58 * s}});
    for (int i = 0; i < 5; i++) p.line(0xffffff, x - (18 - i * 14) * s, y + (92 - i * 9) * s, x + (6 + i * 14) * s, y + (100 - i * 10) * s, 4 * s);
  }
  static void wFace(Paint &p, float x, float y, float s, unsigned skin, unsigned hair, unsigned lip) {
    p.disc(hair, x, y + 14 * s, 66 * s, 78 * s);
    p.disc(skin, x, y, 50 * s, 64 * s);
    p.poly(hair, {{x - 54 * s, y + 20 * s}, {x - 10 * s, y + 66 * s}, {x + 54 * s, y + 24 * s}, {x + 50 * s, y + 76 * s}, {x - 50 * s, y + 78 * s}});
    for (float q : {-20.f, 20.f}) {
      p.disc(0xffffff, x + q * s, y + 8 * s, 11 * s, 6 * s);
      p.disc(0x2a3a4a, x + q * s, y + 8 * s, 5 * s);
      p.line(hair, x + (q - 13) * s, y + 20 * s, x + (q + 13) * s, y + 23 * s, 4 * s);
    }
    p.line(hex(rgb(skin) * .8f), x, y, x + 5 * s, y - 14 * s, 3 * s);
    p.disc(lip, x, y - 29 * s, 21 * s, 12 * s);
    p.disc(0xfffaf0, x, y - 27 * s, 16 * s, 6.5f * s);
    p.fill(skin, x - 22 * s, y - 24 * s, 44 * s, 9 * s);
    p.line(lip, x - 20 * s, y - 24 * s, x + 20 * s, y - 24 * s, 3 * s);
    for (float q : {-32.f, 32.f}) p.disc(lip, x + q * s, y - 14 * s, 9 * s, 7 * s, .22f);
  }
  void paintWest() {
    const char *F = F_FUTURA;
    int k = 0;
    const char *titles[]={"NEXUS","VEIL","HYPER","MUSE","CTRL","ORACLE","IX","VOLT","LUCID","ORBIT","SPLICE","NOVA"};
    const char *tag[]={"LIFE AFTER SLEEP","SECOND SKIN","RUN THE ROOFS","VIRTUAL IDOL","MOTOR SYSTEMS","RETINA OS","EVOLVE","NO SLEEP","DREAM HOTEL","HIGHER STILL","CHOOSE A FACE","TILL DAWN"};
    for (int i=0;i<12;++i)twTall[i]=gAtlas.add(246,500,[&](Paint &p){
      unsigned c=ndColour(i+3),d=ndColour(i+6),bg=0x060921;
      p.all(bg); p.frame(c,3,3);
      for(int j=0;j<24;++j)p.line(c,8,105+j*13,238,105+j*13,1.2f);
      p.disc(bg,123,266,114);
      if (i%4==3 || i==1) {
        // A masked synthetic pop star. Flat cel colours preserve the face at a few pixels.
        p.disc(d,123,289,102);
        p.poly(bg,{{15,106},{22,159},{89,214},{156,214},{220,154},{238,106}});
        p.poly(0x504989,{{84,168},{112,296},{165,242},{153,126}});
        p.poly(0xffa5cb,{{48,328},{125,375},{199,326},{193,247},{134,187},{107,193},{57,243}});
        p.poly(0x8c4088,{{172,319},{200,287},{190,239},{134,187},{114,194},{148,219}});
        p.poly(bg,{{20,182},{37,370},{89,411},{161,402},{208,361},{226,159},{179,247},{154,340},{55,307},{69,233}});
        p.poly(c,{{33,328},{81,395},{148,411},{195,363},{112,371},{76,335}});
        p.poly(bg,{{45,310},{199,319},{182,261},{66,260}});
        p.line(0x15feff,55,285,188,292,11);
        p.line(0xffffff,71,286,180,292,4);
        p.poly(0x7d1749,{{101,225},{120,229},{146,225},{123,218}});
        for (float x:{40.f,206.f}) { p.disc(c,x,271,17);p.ring(bg,x,271,12,5);p.line(c,x,238,x,193,5); }
        p.line(c,34,150,131,105,7);p.line(c,205,153,131,105,7);
      }else if (i%4==0){
        for(int j=0;j<8;++j)p.ring(j%2?c:d,123,266,98-j*10,j==2?7:2);
        p.poly(bg,{{9,266},{120,318},{241,266},{120,201}});
        p.disc(c,123,266,47);p.disc(bg,123,266,29);p.disc(0xffffff,143,289,10);
        p.line(c,12,267,57,303,7);p.line(c,233,267,177,308,7);
      }else{
        p.disc(c,123,277,100);
        for(int j=0;j<8;++j)p.fill(bg,20,182+j*15,204,12-j);
        p.poly(bg,{{8,135},{80,195},{101,180},{159,243},{233,140}});
        for(int j=0;j<4;++j)p.line(d,62+j*32,160,103+j*14,183,2);
        p.line(d,33,378,113,412,3);
      }
      p.fill(bg,8,9,230,92); p.text(titles[i],F_IMPACT,82,123,63,c,216);
      p.text(tag[i],F_COND,24,123,19,0xeafcff,212);
      p.text("M A N H A T T A N",F_COND,23,123,463,0xdcf8ff,214);
    } );
















































































































































    static const char *BL[8] = {"ORPHEON", "BELVOIR", "MAJESTA", "HALCYON", "HOTEL", "PARKING", "VANDERLYN", "STEAKS"};
    static const unsigned BC[8][2] = {{0x8a1a1a, 0xffe8a0}, {0x14305a, 0xffffff}, {0x2a0a3a, 0xf5c8f0}, {0x0c3a2a, 0xffe04a},
                                      {0x101014, 0xff5040}, {0x1f4fae, 0xffffff}, {0x3a2408, 0xf5c050}, {0x7a1008, 0xfff0d0}};
    for (int i = 0; i < 8; i++)
      twBlade[i] = gAtlas.add(118, 500, [&](Paint &p) {
        p.all(0x05091f);
        p.frame(ndColour(i), 6, 4);
        int n = (int)strlen(BL[i]);
        for (int c = 0; c < n; c++) {
          char s[2] = {BL[i][c], 0};
          p.text(s, i == 4 ? F_IMPACT : F_ROCK, std::min(66.f, 440.f / n), 59, 500 - 34 - (c + .5f) * 432 / n, ndColour(i), 92);
        }
      });
    k = 0;
    auto Wd = [&](const std::function<void(Paint &)> &f) { twWide[k++] = gAtlas.add(500, 250, f); };
    Wd([&](Paint &p) {
      p.all(0xc8101c);
      p.poly(0xffffff, {{0, 40}, {500, 96}, {500, 74}, {0, 12}});
      wBottle(p, 62, 22, 1.3f, 0x3a1008, 0xffffff);
      p.text("Fizzwell", F_BRUSH, 128, 300, 156, 0xffffff, 360);
      p.text("SYNTH   *   SINCE 2031", F_COND, 28, 300, 66, 0x3a0408, 330);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0xe8d8b0, 0x2a7ac8, 0, 0, 500, 250);
      p.poly(0xffffff, {{70, 118}, {330, 134}, {366, 126}, {330, 112}, {70, 102}});
      p.poly(0xd8dce0, {{190, 122}, {130, 40}, {158, 40}, {246, 120}});
      p.poly(0xffffff, {{90, 116}, {50, 176}, {76, 176}, {126, 118}});
      p.disc(0x8a9298, 186, 92, 18, 8);
      for (int i = 0; i < 16; i++) p.disc(0x2a4a6a, 120 + i * 13, 122 + i * .5f, 2.6f);
      p.text("ORBITAL AIR", F_HELV, 52, 480, 212, 0xffffff, 330, 1);
      p.text("LUNA $299", F_IMPACT, 56, 484, 62, 0xd8301f, 300, 1);
    });
    Wd([&](Paint &p) {
      p.all(0xf5c21a);
      p.fill(0xd8201a, 0, 0, 500, 58);
      p.poly(0xffffff, {{60, 30}, {170, 30}, {188, 176}, {42, 176}});
      p.poly(0xd8201a, {{52, 90}, {178, 90}, {183, 134}, {47, 134}});
      p.text("NOODLES", F_IMPACT, 30, 115, 112, 0xffffff, 116);
      p.disc(0xf4e0a0, 115, 178, 74, 15);
      for (int i = 0; i < 7; i++) p.line(0xd8a850, 60 + i * 18, 178, 70 + i * 16, 184, 4);
      for (int i = 0; i < 3; i++) p.line(0xffffff, 80 + i * 34, 198, 90 + i * 34, 236, 7);
      p.text("STEAMY'S", F_IMPACT, 84, 340, 178, 0xd8201a, 290);
      p.text("3 MINUTES TO HAPPY", F_COND, 30, 340, 104, 0x3a1408, 290);
      p.text("JUST ADD WATER", F_COND, 36, 340, 30, 0xffffff, 280);
    });
    Wd([&](Paint &p) {
      p.all(0x1a7a3c);
      p.disc(0xe0a050, 126, 150, 96, 60);
      p.fill(0x1a7a3c, 20, 60, 220, 84);
      p.fill(0x4a8a2a, 28, 128, 196, 18);
      p.fill(0xf5c518, 36, 116, 180, 14);
      p.fill(0x5a2a14, 30, 88, 192, 30);
      p.fill(0xd8301f, 34, 76, 184, 13);
      p.poly(0xe0a050, {{30, 76}, {222, 76}, {206, 42}, {46, 42}});
      for (int i = 0; i < 16; i++) p.disc(0xf4e6c0, 60 + (i * 37) % 132, 168 + (i * 13) % 34, 3.4f, 2);
      p.text("BIG STACK", F, 72, 366, 172, 0xffffff, 250, 0, 0x0a3a1a, 8);
      p.text("BURGERS", F, 48, 366, 112, 0xf5c518, 240);
      p.text("OPEN ALL NIGHT", F_COND, 32, 366, 56, 0xffffff, 230);
    });
    Wd([&](Paint &p) {
      static const unsigned c[] = {0xd8201a, 0xf0641a, 0xf5c518, 0x1a9a4a, 0x1f5fd8, 0x6a2a9a};
      p.all(0x101014);
      for (int i = 0; i < 6; i++) p.poly(c[i], {{(float)i * 26, 0}, {(float)i * 26 + 26, 0}, {(float)i * 26 + 146, 250}, {(float)i * 26 + 120, 250}});
      p.text("LUX", F_IMPACT, 118, 372, 160, 0xffffff, 230);
      p.text("MEM * 400", F_COND, 40, 372, 78, 0xf5c518, 220);
      p.text("COLOR YOU CAN HEAR", F_COND, 26, 372, 36, 0xffffff, 220);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0x0a1a2a, 0x2a6a8a, 0, 0, 500, 250);
      wCity(p, 0x060c14, 0x9ae0f0, 40, 150, 21);
      p.fill(0x060c14, 0, 0, 500, 42);
      for (float x : {118.f, 176.f}) p.ring(0xffffff, x, 42, 22, 4);
      p.line(0xffffff, 118, 42, 140, 74, 4);
      p.line(0xffffff, 140, 74, 176, 42, 4);
      p.line(0xffffff, 140, 74, 164, 78, 4);
      p.line(0xf5c518, 140, 82, 158, 112, 13);
      p.line(0xf5c518, 156, 110, 172, 84, 7);
      p.disc(0xf4d0b0, 164, 126, 10);
      p.text("NIGHT COURIER", F_IMPACT, 66, 340, 176, 0xffffff, 300, 0, 0x060c14, 8);
      p.text("HE NEVER BRAKES.", F_COND, 32, 340, 122, 0xf5c518, 290);
      p.text("IN VR / NOVEMBER 15", F_COND, 26, 340, 24, 0xffffff, 300);
    });
    Wd([&](Paint &p) {
      p.all(0x1f4fd8);
      p.disc(0x3a6af0, 410, 125, 170);
      p.disc(0x5a8aff, 410, 125, 110);
      p.fill(0x20242a, 374, 36, 74, 160);
      p.fill(0x20242a, 432, 196, 12, 40);
      p.fill(0xb8e0a0, 384, 124, 54, 56);
      for (int i = 0; i < 12; i++) p.fill(0xc8ccd0, 384 + (i % 3) * 19, 48 + (i / 3) * 17, 15, 11);
      p.text("AETHER", F_HELV, 60, 176, 168, 0xffffff, 320);
      p.text("CAN EVERYBODY HEAR ME?", F_COND, 30, 176, 108, 0xf5e018, 320);
      p.text("NEURAL DATA * $29.99", F_COND, 28, 176, 58, 0xffffff, 310);
    });
    Wd([&](Paint &p) {
      p.all(0xf0186a);
      for (int i = 0; i < 9; i++) p.ring(0xffffff, 400, 125, 14 + i * 16, i & 1 ? 2 : 6);
      p.text("THE BEAT", F_IMPACT, 96, 186, 162, 0xffffff, 330, 0, 0x101014, 10);
      p.text("88.3", F_IMPACT, 90, 186, 66, 0x101014, 300);
    });
    Wd([&](Paint &p) {
      p.all(0x0a1a18);
      p.disc(0xc8a050, 120, 125, 104);
      p.disc(0xf4f0e4, 120, 125, 88);
      for (int i = 0; i < 12; i++) {
        float a = TAU * i / 12;
        p.line(0x101014, 120 + cosf(a) * 70, 125 + sinf(a) * 70, 120 + cosf(a) * 82, 125 + sinf(a) * 82, i % 3 ? 3 : 7);
      }
      p.line(0x101014, 120, 125, 160, 160, 7);
      p.line(0x101014, 120, 125, 90, 178, 5);
      p.line(0xc8102a, 120, 125, 120, 52, 2);
      p.text("MERIDIAN", F_COPPER, 56, 360, 158, 0xe8c878, 250);
      p.text("SPIRE * LANTERN * GLASS", F_COPPER, 20, 360, 108, 0xe8c878, 250);
    });
    Wd([&](Paint &p) {
      p.all(0x0c6a9a);
      star(p, 0x38b8e8, 390, 130, 190, 14, .6f);
      wBottle(p, 390, 20, 1.35f, 0x40e0a0, 0xffffff);
      p.text("SLAPSHOT", F_IMPACT, 84, 176, 166, 0xffffff, 320, 0, 0x06304a, 9);
      p.text("THE THIRST-AID DRINK", F_COND, 32, 176, 96, 0xf5e018, 310);
    });
    Wd([&](Paint &p) {
      p.all(0x3a1a5a);
      wGrad(p, 0x7a2a6a, 0x2a1040, 0, 0, 500, 250);
      wFace(p, 398, 118, 1.15f, 0xe8b890, 0x5a4a3a, 0xa04040);
      p.poly(0x14141c, {{320, 0}, {476, 0}, {448, 52}, {348, 52}});
      p.text("UP TOO LATE", F, 62, 166, 184, 0xffe04a, 300);
      p.text("TALK * MUSIC * MONKEYS", F_COND, 26, 166, 128, 0xffffff, 300);
      p.text("WITH BUDDY MALONE", F_COND, 30, 166, 76, 0xffe04a, 300);
      p.text("WEEKNIGHTS 1:35", F_COND, 28, 166, 38, 0xffffff, 290);
    });
    Wd([&](Paint &p) {
      p.all(0x103a2a);
      p.frame(0xd8b050, 10, 5);
      p.poly(0xd8b050, {{40, 70}, {180, 70}, {180, 84}, {40, 84}});
      for (int i = 0; i < 5; i++) p.fill(0xd8b050, 50 + i * 27.f, 84, 13, 74);
      p.poly(0xd8b050, {{34, 160}, {186, 160}, {110, 204}});
      p.text("KNICKERBOCKER", F_COPPER, 40, 336, 156, 0xf0e0b0, 270);
      p.text("TRUST", F_COPPER, 52, 336, 104, 0xf0e0b0, 250);
      p.text("YOUR MONEY. OUR VAULT.", F_HELV, 18, 336, 60, 0xf0e0b0, 260);
    });
    static const char *SH[16][2] = {{"RIVETS!", "THE HIGH STEEL MUSICAL * 6TH YEAR"},    {"MIDNIGHT ON MERCER", "\"SMOKY AND SPLENDID\""},
                                    {"THE PAPER HEIRESS", "WINNER * 4 GOLDEN CURTAINS"}, {"HELLO, HARBOUR!", "A NEW OLD-FASHIONED MUSICAL"},
                                    {"COPPER & LACE", "A DRAMA IN THREE ACTS"},          {"LAST CALL AT LUIGI'S", "THE LONG-RUNNING COMEDY"},
                                    {"SIDEWALK SERENADE", "MATINEES WED SAT SUN"},       {"THE GREAT GASKET", "OPENS NOVEMBER 14"},
                                    {"TWO-DOLLAR TANGO", "STANDING ROOM ONLY"},          {"HOUSE OF CARDIGANS", "FINAL WEEKS"},
                                    {"NIGHT COURIER", "NOW SHOWING ON 8 SCREENS"},       {"THE UNDERSTUDY", "TONIGHT AT 8"},
                                    {"WAX HALL OF FAME", "OVER 200 LIFELIKE LEGENDS"},   {"THE DOME", "TONIGHT 7:30 * CITY FIVE vs CINDER"},
                                    {"GRAND ARCADE", "GAMES * PRIZES * OPEN LATE"},      {"JAZZ CELLAR", "SETS AT 9 AND 11"}};
    for (int i = 0; i < 16; i++)
      twShow[i] = gAtlas.add(500, 110, [&](Paint &p) {
        static const unsigned bg[] = {0xfaf4e0, 0x14142a, 0xfaf4e0, 0xc81a24}, fg[] = {0xc01420, 0xffe04a, 0x14142a, 0xffffff};
        int c = i == 13 ? 1 : i % 4;
        p.all(bg[c]);
        p.text(SH[i][0], i % 3 == 0 ? F_IMPACT : i % 3 == 1 ? F : F_ROCK, 62, 250, 68, fg[c], 470);
        p.text(SH[i][1], F_COND, 24, 250, 20, c == 1 || c == 3 ? 0xffffff : 0x202024, 460);
      });
    twTick[0] = gAtlas.add(2040, 44, [&](Paint &p) {
      p.all(0x080604);
      p.text("* SKATER GRINDS NINE-STAIR ON SILK STEPS, CROWD GOES WILD * THE SPAN: HEAVY WESTBOUND, 25 MINUTES * PIGEONS DECLINE TO COMMENT *", F_COND,
             38, 1020, 22, 0xffa820, 2020);
    });
    twTick[1] = gAtlas.add(2040, 44, [&](Paint &p) {
      p.all(0x080604);
      p.text("* CABS SCARCE IN RAIN, SAYS EVERYONE * FIZZWELL UP 1 1/4 * AETHER DOWN 3/8 * CITY FIVE 98, CINDER 97 IN OVERTIME * TOMORROW: SUNNY, HIGH 58 *",
             F_COND, 38, 1020, 22, 0xffa820, 2020);
    });
    auto carve = [&](const char *s, unsigned bg, unsigned hi) {
      return gAtlas.add(2040, 60, [&](Paint &p) {
        p.all(bg);
        p.text(s, F_COPPER, 44, 1021, 28, hi, 1980);
        p.text(s, F_COPPER, 44, 1020, 30, 0x3a342a, 1980);
      });
    };
    twCarve[0] =
        carve("NEITHER SNOW NOR RAIN NOR HEAT NOR GLOOM OF NIGHT STAYS THESE COURIERS FROM THE SWIFT COMPLETION OF THEIR APPOINTED ROUNDS", 0xc4b9a2, 0xe0d6c0);
    twCarve[1] = carve("THE CITY LIBRARY * MMLXXXI * FOR ALL WHO WISH TO READ * FREE TO THE PEOPLE", 0xd2ccbe, 0xeae4d6);
    twCarve[2] = carve("HALLORAN & CO. * DRY GOODS * SINCE 1902 * EVERYTHING FOR EVERYBODY * HALLORAN & CO.", 0xa89878, 0xc8b898);
    auto name = [&](int i, const char *s, const char *f, unsigned bg, unsigned fg, bool clear) {
      twName[i] = gAtlas.add(1016, 130, [&](Paint &p) {
        if (!clear) {
          p.all(bg);
          p.frame(fg, 7, 4);
        }
        p.text(s, f, 104, 508, 65, fg, 960, 0, bg, clear ? 10 : 0);
      });
    };
    name(0, "HALLORAN'S", F_ROCK, 0x5a1418, 0xf5d890, false);
    name(1, "THE DOME", F_IMPACT, 0x14203a, 0xffffff, false);
    name(2, "BUS TERMINAL", F_HELV, 0x14305a, 0xffffff, false);
    name(3, "UNITED STATES POST OFFICE", F_COPPER, 0x3a3020, 0xc8a050, true);
    name(4, "CONVENTION CENTER", F_HELV, 0x101418, 0xe8f0f4, true);
    name(5, "THE BIGGEST STORE ON EARTH", F, 0x8a1a20, 0xfff0d0, false);
    name(6, "TICKETS", F_IMPACT, 0xd8101c, 0xffffff, false);
    name(7, "EMPIRE", F_COPPER, 0x2a2620, 0xe8d8a8, true);
    name(8, "MEGASTORE", F_IMPACT, 0xd8101c, 0xffffff, false);
    name(9, "MAIL TRUCKS ONLY", F_COND, 0xf5c518, 0x141414, false);
    for (int i = 0; i < 4; i++)
      twWin[i] = gAtlas.add(500, 250, [&](Paint &p) {
        static const unsigned a[] = {0x6a1a2a, 0x1a3a5a, 0x3a5a2a, 0x5a3a6a}, b[] = {0xf5d0a0, 0xe0f0ff, 0xf5e8a0, 0xffd8e8};
        wGrad(p, a[i], b[i], 0, 0, 500, 250);
        p.fill(0x3a2a1c, 0, 0, 500, 22);
        for (int m = 0; m < 4; m++) {
          float x = 70 + m * 118;
          unsigned c = hex(rgb(a[(i + m) & 3]) * (m & 1 ? 1.6f : 1.1f));
          p.fill(0xe8d8c0, x - 5, 22, 10, 60);
          p.poly(c, {{x - 34, 40}, {x + 34, 40}, {x + 18, 126}, {x + 26, 176}, {x - 26, 176}, {x - 18, 126}});
          p.line(c, x - 24, 168, x - 38, 118, 11);
          p.line(c, x + 24, 168, x + 42, 130, 11);
          p.disc(0xf0dcc0, x, 200, 13, 17);
          p.fill(0xf0dcc0, x - 5, 172, 10, 16);
        }
        p.text(i == 0 ? "FALL 2087" : i == 1 ? "COATS" : i == 2 ? "SALE 30% OFF" : "EVENING", F_COPPER, 24, 250, 234, 0xffffff, 300);
        for (int s = 0; s < 6; s++) p.disc(0xffffff, 40 + s * 84, 246, 26, 10, .5f);
      });
    for (int i = 0; i < 2; i++)
      twDoor[i] = gAtlas.add(500, 250, [&](Paint &p) {
        wGrad(p, i ? 0x7a4a1a : 0x8a3a1a, 0xffe0a0, 0, 0, 500, 250);
        for (int q = 0; q < 5; q++) {
          p.disc(0xfff4d0, 50 + q * 100, 214, 16);
          p.fill(0x5a1a14, q * 100.f, 0, 100, 44);
        }
        for (int d = 0; d < 6; d++) {
          float x = d * 83.3f;
          p.fill(0xb8862a, x, 0, 9, 250);
          p.fill(0xb8862a, x + 74, 0, 9, 250);
          p.fill(0xb8862a, x, 0, 83, 20);
          p.fill(0xb8862a, x, 192, 83, 10);
          p.fill(0xb8862a, x, 240, 83, 10);
          p.fill(0xf5d890, x + (d & 1 ? 14 : 62), 78, 7, 66);
        }
      });
    twWork[0] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0xf0641a);
      p.frame(0x141414, 6, 4);
      p.text("RAMP CLOSED", F_COND, 42, 123, 78, 0x141414, 220);
      p.text("NO STUNTS", F_COND, 36, 123, 36, 0x141414, 210);
    });
    twWork[1] = gAtlas.add(246, 120, [&](Paint &p) {
      for (int i = -2; i < 9; i++) p.poly(i & 1 ? 0xf5c518 : 0x141414, {{i * 40.f, 0}, {i * 40.f + 40, 0}, {i * 40.f + 100, 120}, {i * 40.f + 60, 120}});
    });
    twWork[2] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0xf5c518);
      p.frame(0x141414, 6, 4);
      p.text("CLEARANCE", F_COND, 40, 123, 82, 0x141414, 220);
      p.text("14 FT 0 IN", F_COND, 44, 123, 38, 0x141414, 220);
    });
    twWork[3] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x146a3a);
      p.text("ROOF PARKING", F_HELV, 30, 123, 84, 0xffffff, 226);
      p.poly(0xffffff, {{60, 30}, {150, 30}, {150, 16}, {190, 40}, {150, 64}, {150, 50}, {60, 50}});
    });
    twBus[0] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x14305a);
      p.text("GATES 1-34", F_HELV, 38, 123, 80, 0xffffff, 220);
      p.text("SUBURBS & POINTS WEST", F_HELV, 17, 123, 36, 0xf5c518, 226);
    });
    twBus[1] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x14305a);
      p.text("GATES 200-425", F_HELV, 32, 123, 80, 0xffffff, 226);
      p.text("MAINLAND VIA SPAN", F_HELV, 17, 123, 36, 0xf5c518, 226);
    });
    twBus[2] = gAtlas.add(246, 120, [&](Paint &p) {
      p.all(0x1a1a1e);
      for (int i = 0; i < 5; i++) {
        static const char *t[] = {"PARAMUS     5:15", "HACKENSACK  5:20", "WEEHAWKEN   5:25", "PASSAIC     5:40", "TEANECK     5:45"};
        p.text(t[i], F_VCR, 17, 10, 102 - i * 21, 0xffa820, 226, -1);
      }
    });
    twYear = gAtlas.add(500, 200, [&](Paint &p) { p.text("2088", F_IMPACT, 210, 250, 100, 0xffe8b0, 480, 0, 0x5a3a10, 22); });
    twClock = gAtlas.add(246, 246, [&](Paint &p) {
      p.disc(0x3a3020, 123, 123, 122);
      p.disc(0xf6f0dc, 123, 123, 110);
      static const char *n[] = {"XII", "I", "II", "III", "IIII", "V", "VI", "VII", "VIII", "IX", "X", "XI"};
      for (int i = 0; i < 12; i++) {
        float a = PI / 2 - TAU * i / 12;
        p.text(n[i], F_COPPER, 26, 123 + cosf(a) * 88, 123 + sinf(a) * 88, 0x1a1410, 60, 0, 0, 0, a - PI / 2);
      }
      p.line(0x1a1410, 123, 123, 123 + 46, 123 - 18, 9);
      p.line(0x1a1410, 123, 123, 123 + 66, 123 + 38, 6);
      p.disc(0x1a1410, 123, 123, 9);
    });
    twGate = gAtlas.add(246, 246, [&](Paint &p) {
      for (int i = 0; i < 16; i++) {
        p.fill(i & 1 ? 0x7a7e80 : 0x8e9294, 0, i * 15.4f, 246, 15.4f);
        p.fill(0x5a5e60, 0, i * 15.4f, 246, 2.5f);
      }
      p.text("NO PARKING", F_COND, 34, 123, 170, 0xc21d1d, 210);
      p.text("ACTIVE DRIVEWAY 24 HRS", F_COND, 20, 123, 136, 0xc21d1d, 220);
      for (int i = -1; i < 9; i++) p.poly(i & 1 ? 0xf5c518 : 0x1a1a1a, {{i * 34.f, 0}, {i * 34.f + 34, 0}, {i * 34.f + 54, 20}, {i * 34.f + 20, 20}});
    });
    twBag = gAtlas.add(500, 610, [&](Paint &p) {
      p.all(0x8a1a20);
      wGrad(p, 0x6a1016, 0xb0242c, 0, 0, 500, 610);
      p.ring(0xe8d8a8, 250, 560, 90, 12);
      p.fill(0xa01c24, 60, 0, 380, 540);
      p.poly(0x7a1218, {{440, 0}, {500, 30}, {500, 560}, {440, 540}});
      p.text("Halloran's", F_BRUSH, 110, 250, 330, 0xf5d890, 360);
      p.line(0xf5d890, 90, 262, 410, 262, 4);
      p.text("34TH STREET", F_COPPER, 38, 250, 220, 0xf5d890, 340);
      p.text("SHOP TILL 9", F_COPPER, 30, 250, 90, 0xf5d890, 320);
    });
    twFlag = gAtlas.add(120, 470, [&](Paint &p) {
      p.all(0x8a1a20);
      p.frame(0xe8d8a8, 5, 5);
      p.text("Halloran's", F_BRUSH, 76, 60, 235, 0xf5d890, 400, 0, 0, 0, PI / 2);
    });
    k = 12;
    Wd([&](Paint &p) {
      p.all(0xb8e02a);
      for (int i = 0; i < 40; i++) p.disc(0xa4cc1c, (i * 137) % 500, (i * 71) % 250, 16);
      p.text("GIZMO-BARN.COM", F, 62, 250, 176, 0x14142a, 470, 0, 0xffffff, 8);
      p.fill(0x14142a, 60, 56, 380, 62);
      p.text("STILL IN BUSINESS!", F_IMPACT, 46, 250, 86, 0xb8e02a, 350);
      p.text("SOMEHOW", F_COND, 24, 250, 30, 0x14142a, 300);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0x0a1a4a, 0x2a5ac8, 0, 0, 500, 250);
      wCity(p, 0x081236, 0x9ab8ff, 0, 120, 33);
      wFace(p, 76, 120, .84f, 0xf0c8a8, 0xd8b060, 0xc02030);
      wFace(p, 424, 120, .84f, 0xa87048, 0x1a1210, 0x8a3030);
      p.poly(0xc02030, {{30, 0}, {124, 0}, {106, 56}, {46, 56}});
      p.poly(0x3a3f4a, {{376, 0}, {472, 0}, {452, 56}, {396, 56}});
      p.text("NEWS", F_HELV, 62, 250, 206, 0xffffff, 230);
      p.ring(0xffffff, 250, 126, 40, 7);
      p.text("9", F_IMPACT, 66, 250, 126, 0xffe04a, 60);
      p.text("FIRST. MOSTLY.", F_COND, 28, 250, 50, 0xffffff, 200);
    });
    Wd([&](Paint &p) {
      p.all(0xf58a1a);
      p.fill(0xffd84a, 0, 0, 500, 74);
      for (int i = 0; i < 2; i++) {
        float x = 96, y = 96 + i * 74;
        p.disc(0xe0a050, x, y, 84, 25);
        p.disc(0xb8381c, x, y + 11, 92, 15);
        for (int q = 0; q < 8; q++) p.line(0xf5e018, x - 72 + q * 19, y + 8, x - 62 + q * 19, y + 19, 5);
      }
      p.poly(0xf4f0e8, {{206, 40}, {250, 40}, {260, 150}, {196, 150}});
      p.poly(0xff9a50, {{204, 60}, {252, 60}, {258, 136}, {198, 136}});
      p.line(0xd8201a, 232, 140, 252, 206, 7);
      p.text("PAPAYA", F_ROCK, 60, 380, 186, 0x1a5a2a, 220);
      p.text("PALACE", F_ROCK, 60, 380, 126, 0x1a5a2a, 220);
      p.text("2 FRANKS + DRINK $1.95", F_COND, 32, 380, 38, 0x8a1a10, 230);
    });
    Wd([&](Paint &p) {
      wGrad(p, 0x20242a, 0x5a626c, 0, 0, 500, 250);
      p.fill(0xc0c4c8, 34, 66, 210, 46);
      p.fill(0x14181c, 60, 84, 100, 10);
      p.fill(0x30e060, 186, 82, 44, 14);
      p.disc(0xe8ecf0, 140, 172, 60);
      p.disc(0x9ab0d8, 140, 172, 46, -1, .7f);
      p.disc(0x5a626c, 140, 172, 11);
      p.text("IRIS", F_HELV, 44, 370, 196, 0xf5c518, 240);
      p.text("XR 900", F_IMPACT, 74, 370, 120, 0xffffff, 240);
      p.text("THROW OUT YOUR TAPES", F_COND, 26, 370, 50, 0xf5c518, 236);
    });
    twPort = gAtlas.add(500, 250, [&](Paint &p) {
      p.all(0xe8ecee);
      for (int i = 0; i < 5; i++) p.fill(0x2a5a8a, 0, 26 + i * 7.f, 500, 3);
      p.text("SKATE EXPO '02", F_IMPACT, 74, 250, 176, 0x14305a, 470);
      p.text("BOARDS * BIKES * BOOTHS 1-900", F_COND, 32, 250, 110, 0xd8301f, 470);
      p.text("OCT 18 - 27  HALLS A B C", F_COND, 28, 250, 76, 0x14305a, 470);
    });
    twCup = gAtlas.add(500, 250, [&](Paint &p) {
      p.all(0xfaf6ea);
      p.fill(0xd8201a, 0, 0, 500, 40);
      p.fill(0xd8201a, 0, 214, 500, 36);
      for (int i = 0; i < 2; i++) {
        p.text("STEAMY'S", F_IMPACT, 62, 125 + i * 250, 146, 0xd8201a, 230);
        p.text("NOODLES", F_IMPACT, 40, 125 + i * 250, 82, 0x2a1408, 220);
      }
    });
    static const char *PO[8] = {"KNICKERBOCKER TRUST",  "ZEPHYR AIR LINES", "MERIDIAN JEWELERS", "THE COFFEE EXCHANGE",
                                "HALSTED & SONS SHOES", "CORTLAND CAMERA",  "BARTLEBY BOOKS",    "PENNINGTON'S OYSTER BAR"};
    for (int i = 0; i < 8; i++)
      twPosh[i] = gAtlas.add(500, 57, [&](Paint &p) { p.text(PO[i], i & 1 ? F_HELV : F_COPPER, 40, 250, 28, i % 3 ? 0xf0dca0 : 0xf4f0e8, 486); });
    Mesh g;
    MB m(&g);
    wCrown(m, true);
    wGlowMesh.upload(g);
  }
  
  enum WLotKind { WL_SIGN, WL_OLD, WL_OFFICE, WL_THEATER_N, WL_THEATER_S, WL_HOTEL, WL_CLOCK, WL_FINS, WL_CORNER };
  struct WLot {
    float x0, x1, f0, f1, ph, h, in;
    int st;
    unsigned col;
    int k;
  };  // f0..f1: share of the block's depth, north to south; ph: podium height, in: how far the tower stands back from it; st: see wStyle
  static const std::vector<WLot> &timesLots(int i, int n) {
    static const std::vector<WLot> a[10] = {{{392, 427, 0, 1, 31, 142, 4, 10, 0x9fb0b0, WL_SIGN},
                                             {364, 392, .45f, 1, 0, 21, 0, 0, 0, WL_THEATER_S},
                                             {340, 364, .45f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                             {314, 340, .45f, 1, 0, 22, 0, 0, 0, WL_THEATER_S},
                                             {298, 314, .45f, 1, 0, 34, 0, 1, 0xa89878, WL_OLD},
                                             {277, 298, 0, 1, 0, 62, 0, 0, 0x745044, WL_OLD},
                                             {350, 392, 0, .45f, 0, 48, 0, 7, 0x6a4a40, WL_OLD},
                                             {324, 350, 0, .45f, 0, 20, 0, 0, 1, WL_THEATER_N},
                                             {298, 324, 0, .45f, 0, 30, 0, 2, 0xc8c4b8, WL_OLD}},  
                                            {{378, 427, 0, 1, 0, 118, 0, 1, 0xb8a888, WL_CLOCK},
                                             {348, 378, .5f, 1, 0, 20, 0, 0, 1, WL_THEATER_S},
                                             {318, 348, .5f, 1, 0, 22, 0, 0, 0, WL_THEATER_S},
                                             {292, 318, .5f, 1, 0, 58, 0, 0, 0x846454, WL_OLD},
                                             {346, 378, 0, .5f, 0, 21, 0, 0, 0, WL_THEATER_N},
                                             {314, 346, 0, .5f, 0, 19, 0, 0, 1, WL_THEATER_N},
                                             {292, 314, 0, .5f, 0, 26, 0, 7, 0x5a3a34, WL_OLD},
                                             {277, 292, 0, 1, 0, 40, 0, 0, 0x9a6a50, WL_OLD}},
                                            {{376, 427, 0, 1, 24, 176, 7, 13, 0x6a6e72, WL_FINS},
                                             {344, 370, .5f, 1, 0, 21, 0, 0, 0, WL_THEATER_S},
                                             {316, 344, .5f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                             {342, 370, 0, .5f, 0, 20, 0, 0, 1, WL_THEATER_N},
                                             {316, 342, 0, .5f, 0, 22, 0, 0, 0, WL_THEATER_N},
                                             {296, 316, 0, 1, 0, 86, 0, 3, 0xa89a80, WL_OLD},
                                             {277, 296, 0, 1, 0, 32, 0, 0, 0x7c5446, WL_OLD}},
                                            {{366, 427, 0, 1, 40, 152, 9, 4, 0xb4aca0, WL_HOTEL},
                                             {338, 366, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                             {310, 338, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {334, 366, 0, .5f, 0, 22, 0, 0, 0, WL_THEATER_N},
                                             {310, 334, 0, .5f, 0, 46, 0, 1, 0xa8967a, WL_OLD},
                                             {277, 310, 0, 1, 0, 72, 0, 0, 0x68483e, WL_OLD}},
                                            {{384, 427, 0, 1, 30, 168, 5, 15, 0x9ab4c0, WL_SIGN},
                                             {354, 384, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {354, 384, 0, .5f, 0, 21, 0, 0, 1, WL_THEATER_N},
                                             {322, 354, 0, 1, 0, 78, 0, 2, 0xd0ccc0, WL_OLD},
                                             {296, 322, .5f, 1, 0, 19, 0, 0, 1, WL_THEATER_S},
                                             {296, 322, 0, .5f, 0, 28, 0, 0, 0x80594a, WL_OLD},
                                             {277, 296, 0, 1, 0, 44, 0, 7, 0x5e4038, WL_OLD}},
                                            {{440, 545, 0, 1, 34, 226, 8, 11, 0x8a7a60, WL_CORNER},
                                             {545, 572, .5f, 1, 0, 52, 0, 1, 0xb4a48a, WL_OLD},
                                             {545, 572, 0, .5f, 0, 21, 0, 0, 0, WL_THEATER_N},
                                             {572, 592, 0, 1, 0, 148, 0, 12, 0x9aa4a8, WL_OFFICE}},
                                            {{440, 530, 0, 1, 30, 196, 7, 15, 0x9ab4c0, WL_SIGN},
                                             {530, 560, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {530, 560, 0, .5f, 0, 40, 0, 0, 0x765244, WL_OLD},
                                             {560, 590, 0, 1, 0, 128, 0, 3, 0xa8a090, WL_OFFICE}},
                                            {{440, 514, 0, 1, 27, 172, 6, 14, 0x7a9a88, WL_SIGN},
                                             {514, 546, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                             {514, 546, 0, .5f, 0, 20, 0, 0, 0, WL_THEATER_N},
                                             {550, 589, 0, 1, 0, 168, 0, 5, 0xb0aca4, WL_OFFICE}},
                                            {{440, 506, 0, 1, 35, 182, 6, 10, 0x8aa4a4, WL_SIGN},
                                             {506, 536, .5f, 1, 0, 20, 0, 0, 0, WL_THEATER_S},
                                             {506, 536, 0, .5f, 0, 36, 0, 7, 0x6a463c, WL_OLD},
                                             {546, 588, 0, 1, 0, 198, 0, 13, 0x5a5e62, WL_OFFICE}},
                                            {{440, 500, 0, 1, 29, 150, 6, 12, 0xa8b0b4, WL_SIGN},
                                             {500, 530, .5f, 1, 0, 21, 0, 0, 1, WL_THEATER_S},
                                             {500, 530, 0, .5f, 0, 20, 0, 0, 0, WL_THEATER_N},
                                             {530, 548, 0, 1, 0, 56, 0, 0, 0x80584a, WL_OLD},
                                             {552, 590, 0, 1, 0, 184, 0, 3, 0xb4aa98, WL_OFFICE}}};
    return a[(i == A7 ? 5 : 0) + n - 42];
  }
  void theatre(const Poly &p, float side, float H, int show, int seed, bool stone, bool nr) {
    WWall w = wFace(p, {0, side});
    float W = w.w, c = W * .5f;
    Finish wall = stone ? S(0xc4b294, M_STONE, .8f, 0, .25f) : S(0x7c4c3e, M_BRICK, .9f, 0, .5f),
           trim = stone ? S(0xd8caa8, M_STONE, .7f, 0, .6f) : S(0xcabc9c, M_STONE, .8f, 0, .6f), back = S(0x5e463c, M_BRICK, .9f, 0, .5f);
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) {
      lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)};
      hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    }
    float mid = side > 0 ? lerpM(lo.y, hi.y, .45f) : lerpM(lo.y, hi.y, .55f);
    wMass(side > 0 ? wCut(p, lo.x, hi.x, mid, hi.y) : wCut(p, lo.x, hi.x, lo.y, mid), 0, H, wall, seed, nr);
    wMass(side > 0 ? wCut(p, lo.x, hi.x, lo.y, mid) : wCut(p, lo.x, hi.x, mid, hi.y), 0, H + 9, back, seed, nr);  // the fly tower stands behind the house
    wBelt(w, H - 1.6f, .5f, .35f, trim);
    wBelt(w, H - .5f, .5f, .8f, trim);
    wBelt(w, 6.9f, .45f, .3f, trim);
    MB m = wAt(w);
    Finish glass = S(0xffffff, M_WINDOW, .1f);
    float bay = W / 5, aw = bay * .62f, ah = H - 11.2f;
    for (int i = 0; i < 3; i++) {
      float x = c + (i - 1) * bay;
      if (nr)
        wArch(m, x, 8.2f, aw, ah, glass, trim, .28f, seed * 3.1f + i * 6.2f);
      else {
        m.st = trim;
        m.quad({x - aw * .6f, 8.2f, .02f}, {x + aw * .6f, 8.2f, .02f}, {x + aw * .6f, 8.2f + ah, .02f}, {x - aw * .6f, 8.2f + ah, .02f});
        m.st = glass;
        m.quadUV({x - aw * .5f, 8.2f, .06f}, {x + aw * .5f, 8.2f, .06f}, {x + aw * .5f, 8 + ah, .06f}, {x - aw * .5f, 8 + ah, .06f},
                 {seed * 3.1f, 8.2f, seed * 3.1f + aw, 8 + ah});
      }
    }
    if (nr) {
      m.st = trim;
      for (float x : {.45f, c - bay * 1.5f, c - bay * .5f, c + bay * .5f, c + bay * 1.5f, W - .45f}) {
        m.bbox({x - .42f, 7.3f, 0}, {x + .42f, 8.1f, .38f}, 16);
        m.bbox({x - .32f, 8.1f, 0}, {x + .32f, H - 2.4f, .26f}, 16);
        m.bbox({x - .45f, H - 2.4f, 0}, {x + .45f, H - 1.6f, .42f}, 16);
        m.ball({x, H - 2, .42f}, {.22f, .26f, .12f}, 8, 6);
      }
      int nd = (int)(W / .8f);
      for (int i = 0; i <= nd; i++) {
        float x = lerpM(.3f, W - .3f, (float)i / nd);
        m.bbox({x - .13f, H - 1.05f, 0}, {x + .13f, H - .5f, .55f}, 16);
      }
      m.st = S(0xe8dcb8, M_STONE, .7f, 0, .8f);
      for (float x : {c - bay, c, c + bay}) {
        m.ball({x, 7.6f, .3f}, {.5f, .3f, .14f}, 10, 6);
      }
      for (float x : {W * .06f, W * .94f}) {
        m.st = S(0x2a2e30, M_METAL, .5f);
        m.bbox({x - .9f, 0, 0}, {x + .9f, 2.4f, .06f}, 16);
        m.st = S(0xffe0b0, M_GLOW, .5f, .12f);
        m.bbox({x - .16f, 2.75f, .05f}, {x + .16f, 3.05f, .25f}, 16);
      }
    }
    wMarquee(w, c, std::min(W * .62f, 17.f), show, nr);
    wBlade(w, (show & 1) ? W * .11f : W * .89f, 7.6f, H - 8.6f, 1.9f, twBlade[show % 7 == 4 ? 6 : show % 7], nr);
  }
  // A mid-block or avenue building without signs: windows, cornice, shops on the avenue side and a plain base with doors on the street.
  void oldBlock(const Poly &p, const WLot &l, int seed, float ave, bool nr) {
    wMass(p, 0, l.h, wStyle(l.st, l.col), seed, nr, WM_CORNICE | (l.h > 50 ? WM_PIERS : 0), 0xb8a888, {ave, 0, 0});
    wRoof(p, l.h, seed, nr, l.h < 64);
    Rng r(seed);
    bool shops = false;
    for (auto &w : wWalls(p)) {
      bool av = fabsf(w.n.x) > .9f;
      if (av && w.n.x * ave > 0 && ave != 0) {
        wShops(w, 0, w.w, seed, nr);
        wBelt(w, 4.3f, .4f, .3f, S(0xa89a80, M_STONE, .8f, 0, 1));
        shops = true;
      }
      if (av) continue;
      MB m = wAt(w);
      m.st = S(0x9a8c74, M_STONE, .8f, 0, .7f);
      m.quad({0, 0, .05f}, {w.w, 0, .05f}, {w.w, 4.1f, .05f}, {0, 4.1f, .05f});
      if (nr) {
        m.bbox({-.06f, 4.1f, 0}, {w.w + .06f, 4.5f, .26f}, 16);
        int n = std::max(2, (int)(w.w / 6));
        for (int i = 0; i < n; i++) {
          float x = (i + .5f) * w.w / n;
          int k = r.i(4);
          if (k == 0)
            rollGate(m, x - 1.7f, 0, 3.4f, 3.3f, twGate, r.i(8));
          else if (k == 1) {
            m.st = S(0x5a3a1c, M_WOOD, .6f);
            m.bbox({x - .75f, 0, .05f}, {x + .75f, 2.5f, .1f}, 16);
            m.st = S(0x2a5a3a, M_CLOTH, .9f);
            m.quad({x - 1.2f, 2.7f, 2.4f}, {x + 1.2f, 2.7f, 2.4f}, {x + 1.2f, 3.5f, .06f}, {x - 1.2f, 3.5f, .06f});
            m.quad({x - 1.2f, 2.4f, 2.4f}, {x + 1.2f, 2.4f, 2.4f}, {x + 1.2f, 2.7f, 2.4f}, {x - 1.2f, 2.7f, 2.4f});
          } else if (k == 2)
            steelDoor(m, x - .5f, 0);
          else
            barWindow(m, x - 1.1f, 1.1f, 2.2f, 1.9f, seed + i);
        }
      }
    }
    if (l.h < 90 && seed & 1) {
      WWall w = wFace(p, {ave * 1.2f, seed & 2 ? 1.f : -1.f});
      float W = std::min(w.w - 2, 16.f), H = W * .5f;
      w.o += w.n * -2.4f;
      if (W > 9) {
        MB m = wAt(w);
        m.st = S(0x3a3632, M_METAL, .6f, 0, .1f);
        int n = nr ? 5 : 2;
        for (int i = 0; i < n; i++) {
          float x = (w.w - W) * .5f + W * i / (n - 1);
          m.bbox({x - .12f, l.h, -.12f}, {x + .12f, l.h + 2.4f + H, .1f}, 8);
          if (nr) wBeam(m, {x, l.h, -4}, {x, l.h + H * .8f, 0}, .08f, .08f);
        }
        wBoard(w, (w.w - W) * .5f, l.h + 2.4f, W, H, twWide[seed & 15], .09f, nr, .5f, seed % 5 == 1 ? seed : -1);
      }
    }
    if (!shops && nr)
      for (auto &w : wWalls(p))
        if (fabsf(w.n.z) > .9f && w.w > 12 && r.chance(.5f)) wBlade(w, w.w * .8f, 6, std::min(13.f, l.h - 10), 1.7f, twBlade[4 + (seed & 1)], nr, 0x202024);
  }
  // Granite ledges, planters and a bar on the paving in front of a slab.
  void wPlaza(float x0, float x1, float z0, float z1, int seed) {
    padPoly(wRect(x0, x1, z0, z1), CURB + .012f, S(0x8a8680, M_PAVER, .85f), Finish(), 0);
    Finish gr = S(0x55504c, M_STONE, .5f, 0, 1), cap = S(0x6a6560, M_STONE, .35f, 0, 1);
    float L = z1 - z0;
    Rng r(seed);
    bool wide = x1 - x0 > 9;
    for (int i = 0; i < 3; i++) {
      float z = z0 + L * (.12f + i * .3f);
      if (i == 1) {
        ledge({x0 + 2, CURB, z}, {x0 + 3.2f, CURB + .45f, z + 9}, gr, SF_CONCRETE, "Plaza Ledge", cap, false);
        if (wide) {
          slab({x1 - 5.5f, CURB, z + 1}, {x1 - 2.5f, CURB + .2f, z + 8}, S(0xa39c92, M_STONE, .7f, 0, 1), SF_CONCRETE);
          for (float x : {x1 - 5.5f, x1 - 2.5f}) rail({{x, CURB + .2f, z + 1}, {x, CURB + .2f, z + 8}}, SF_CONCRETE, "Manual Pad");
        }
      } else {
        planter({x0 + 1.6f, CURB, z}, {x0 + 3.6f, CURB + .55f, z + 7}, "Planter Ledge", seed + i);
        tree(x0 + 2.6f, z + 2, 6, 0xc8941e, seed + i, false);
        if (wide) pipeRail({x1 - 3, CURB + .42f, z + .5f}, {x1 - 3, CURB + .42f, z + 6.5f}, .034f, S(0xb8bcc0, M_METAL, .3f, 0, .9f), "Plaza Bar", 3);
      }
    }
    bench(x0 + 1.2f, z0 + L * .36f, -PI / 2);
  }
  void timesLot(const Block &b, const Poly &in, const WLot &l, int seed, float ave, float sq, bool nr) {
    float D = b.z1 - b.z0 - 2 * WALK_ST, za = b.z0 + WALK_ST;
    Poly p = wCut(in, l.x0, l.x1, za + D * l.f0, za + D * l.f1);
    if (p.size() < 3) return;
    if (l.k == WL_THEATER_N || l.k == WL_THEATER_S) {
      theatre(p, l.k == WL_THEATER_S ? 1 : -1, l.h, seed, seed, l.col, nr);
      return;
    }
    if (l.k == WL_OLD) {
      oldBlock(p, l, seed, l.x0 < 300 || l.x1 > 600 ? ave : 0, nr);
      return;
    }
    if (l.k == WL_OFFICE) {  // avenue slab on a plaza
      Finish f = wStyle(l.st, l.col);
      wMass(p, 5.6f, l.h, f, seed, nr, WM_PIERS);
      Poly q = wIn(p, 2.2f);
      for (auto &w : wWalls(q)) {
        wGlass(w, 0, w.w, seed & 7, nr, 5.6f, 0x3a3e42, true);
      }
      if (nr) {
        solidPoly(q, 0, CURB + 5.7f, SF_CONCRETE);
        padPoly(p, CURB + 5.6f, S(0xd8d4c8, M_PLAIN, .8f, .04f), Finish(), 0);
        MB m = mb();
        for (auto &w : wWalls(p)) {
          int n = std::max(2, (int)(w.w / 6.4f));
          for (int i = 0; i < n; i++) {
            vec3 c = wPt(w, w.w * i / n + .4f, 0, -.4f);
            m.st = S(0x8a8c8e, M_METAL, .35f, 0, .6f);
            m.bbox({c.x - .35f, CURB, c.z - .35f}, {c.x + .35f, CURB + 5.6f, c.z + .35f});
            solidBox({c.x - .35f, 0, c.z - .35f}, {c.x + .35f, CURB + 5.6f, c.z + .35f}, SF_METAL);
          }
        }
        if (l.x1 < 600) wPlaza(l.x1 + .3f, 602.8f, za + 1, za + D - 1, seed);
      }
      wRoof(p, l.h, seed, nr);
      return;
    }
    // everything below looks onto the square: a podium wrapped in signs with a tower behind it
    Finish body = wStyle(l.st, l.col), base = l.st >= 10 ? S(0x4a4e52, M_STONE, .6f, 0, 1) : body;
    WWall f = wFace(p, {sq, 0}), nw = wFace(p, {0, -1}), sw = wFace(p, {0, 1});
    bool e = sq > 0;
    float gx = std::min(26.f, nw.w * .5f), top = l.ph;
    auto corner = [&](float y0, float y1, float len, int s) {
      wSigns(nw, e ? 0 : nw.w - len, e ? len : nw.w, y0, y1, s + 1, nr);
      wSigns(sw, e ? sw.w - len : 0, e ? sw.w : len, y0, y1, s + 2, nr);
    };                      // signs carry on around both corners
    if (l.k == WL_CLOCK) {  // the old theatre tower: a stepped pyramid with four clocks and a glass globe
      Finish st = S(0xb8a888, M_FACADE, .9f, 0, 1 / 8.f);
      vec2 c{402.5f, (b.z0 + b.z1) * .5f};
      wMass(p, 0, 44, st, seed, nr, WM_CORNICE | WM_PIERS, 0xb0a894, f.n);
      float hw[] = {21, 17.5f, 14, 10.5f, 7.5f, 5}, y[] = {44, 60, 72, 82, 91, 99, 106};
      for (int i = 0; i < 6; i++)
        wMass(wRect(c.x - hw[i], c.x + hw[i], c.y - hw[i], c.y + hw[i]), y[i], y[i + 1], st, seed + i, nr, WM_NOSOLID | (i < 5 ? WM_CORNICE : 0));
      MB m = mb();
      for (vec2 d : {vec2{1, 0}, vec2{-1, 0}, vec2{0, 1}, vec2{0, -1}}) {
        vec3 n{d.x, 0, d.y}, r = cross(vec3{0, 1, 0}, n), o = vec3{c.x, CURB + 91.6f, c.y} + n * 7.8f;
        decal(m, o - r * 3.3f, r * 6.6f, {0, 6.6f, 0}, twClock, .12f);
      }
      m.st = S(0xb09a60, M_METAL, .4f, 0, .7f);
      m.cyl({c.x, CURB + 106, c.y}, {c.x, CURB + 110, c.y}, 3.4f, 1.2f, 12);
      m.st = S(0xf5d8a0, M_GLOW, .3f, .14f);
      m.ball({c.x, CURB + 113, c.y}, {3, 3, 3}, 16, 10);
      m.st = S(0xb09a60, M_METAL, .4f, 0, .7f);
      if (nr)
        for (int i = 0; i < 6; i++) {
          std::vector<vec3> g;
          for (int k = 0; k <= 12; k++) {
            float a = PI * k / 12 - PI / 2, t = PI * i / 6;
            g.push_back({c.x + cosf(a) * cosf(t) * 3.05f, CURB + 113 + sinf(a) * 3.05f, c.y + cosf(a) * sinf(t) * 3.05f});
          }
          for (int k = 0; k < 12; k++)
            for (float s : {-1.f, 1.f})
              m.cyl({c.x + (g[k].x - c.x) * s, g[k].y, c.y + (g[k].z - c.y) * s}, {c.x + (g[k + 1].x - c.x) * s, g[k + 1].y, c.y + (g[k + 1].z - c.y) * s},
                    .07f, .07f, 4, false);
        }
      m.cyl({c.x, CURB + 116, c.y}, {c.x, CURB + 122, c.y}, .12f, .05f, 6);
      wShops(f, 0, f.w, seed, nr);
      wMarquee(f, f.w * .5f, 16, 14, nr);
      wSigns(f, 0, f.w, 7.5f, 30, seed, nr, 18);
      corner(7.5f, 26, 17, seed);
      for (const WWall *w : {&nw, &sw}) wGlass(*w, 0, w->w, seed & 7, nr);
      return;
    }
    wMass(p, 0, top, base, seed, nr, 0, 0xb0a894, seed & 1 ? f.n : vec3{0, 0, 0});
    Poly q = wIn(p, l.in);
    wMass(q, top, l.h, body, seed + 1, nr, WM_PIERS);
    wRoof(q, l.h, seed, nr);
    if (nr)
      for (auto &w : wWalls(p))
        if (fabsf(w.n.z) > .9f) wPiers(w, 4.3f, top, 6, .3f, .18f, S(0x3a3e42, M_METAL, .5f, 0, .5f));
    for (WWall w : {nw, sw}) {
      wGlass(w, 0, w.w, seed & 7, nr);
      w.o += w.n * .06f;
      bool l0 = e == (w.n.z < 0);
      wSkin(w, 5, top - 1, wStyle(5, 0x8a8c8e), seed + 3, l0 ? gx : 0, l0 ? w.w : w.w - gx);
    }
    if (seed & 1)
      wShops(f, 0, f.w, seed, nr);
    else
      wGlass(f, .3f, f.w - .3f, seed & 7, nr);
    if (l.k == WL_HOTEL) {  // one screen across the whole front, glass lifts running up the slab
      wBoard(f, 2, 7, f.w - 4, 17, twWide[0], .1f, nr, 1.2f, 3);
      wSigns(f, 1, f.w - 1, 25, top + 3, seed, nr, 18);
      corner(7, top, 22, seed);
      WWall t = wFace(q, {sq, 0});
      MB m = wAt(t);
      m.st = S(0x3a5a6a, M_CURTAIN, .1f, 0, 0);
      m.bbox({t.w * .5f - 4, top, 0}, {t.w * .5f + 4, l.h + 6, 2.4f}, 20);
      m.st = S(0xffe8c0, M_GLOW, .4f, .18f);
      for (int i = 0; i < 4; i++) m.bbox({t.w * .5f - 3.4f + i * 1.8f, top + 14 + i * 23.f, 2.4f}, {t.w * .5f - 2 + i * 1.8f, top + 17 + i * 23.f, 2.6f}, 16);
      wName(t, t.w * .5f, l.h - 12, 7, twName[7], .1f, 2.7f);
      wMarquee(f, f.w * .5f, 18, 3, nr);
      return;
    }
    if (l.k == WL_FINS) {
      MB m = mb();
      m.st = S(0xb8b4a8, M_STONE, .7f, 0, 1);
      for (auto &w : wWalls(q)) {
        MB g = wAt(w);
        g.st = m.st;
        for (float x : {0.f, w.w}) {
          float s = x > 0 ? -1.f : 1.f;
          g.bbox({std::min(x, x + s * 2.2f), top, 0}, {std::max(x, x + s * 2.2f), l.h, .7f}, 16);
          uint32_t v = g.vert({x, l.h, .7f}, {0, 0, 1}, {0, 0});
          g.vert({x + s * 7, l.h, .7f}, {0, 0, 1}, {7, 0});
          g.vert({x, l.h + 17, .7f}, {0, 0, 1}, {0, 17});
          if (s > 0)
            g.tri(v, v + 1, v + 2);
          else
            g.tri(v + 1, v, v + 2);
        }
      }
    }                        // four crown fins
    if (l.k == WL_CORNER) {  
      vec2 c{p[0].x, p[0].y};
      for (vec2 v : p)
        if (v.y < c.y + .1f && v.x < c.x) c = v;
      vec3 o{c.x + 5.5f, CURB, c.y + 4.5f};
      float R0 = 7.2f;
      if (nr) solid(SOL_CYL, o, {R0, 0, R0}, 0, 0, CURB + top + 6, CURB + top + 6, SF_CONCRETE);
      MB m = mb();
      m.st = S(0x2a2e32, M_METAL, .5f, 0, .3f);
      m.cyl({o.x, CURB, o.z}, {o.x, CURB + top + 6, o.z}, R0, R0, 28);
      m.st = wVideo(7, .34f);
      float a0 = PI * .62f, a1 = PI * 1.78f;
      patch(m, 26, 1, [&](float u, float v) {
        float a = lerpM(a0, a1, u);
        return vec3{o.x + cosf(a) * (R0 + .15f), CURB + lerpM(8, top + 5, v), o.z + sinf(a) * (R0 + .15f)};
      });
      m.st = S(0x40c0ff, M_GLOW, .4f, .15f);
      for (float y : {7.6f, top + 5.2f})
        patch(m, 26, 1, [&](float u, float v) {
          float a = lerpM(a0, a1, u);
          return vec3{o.x + cosf(a) * (R0 + .2f), CURB + y + v * .3f, o.z + sinf(a) * (R0 + .2f)};
        });
      if (nr) wLamp(o + vec3{-11, 9, -9}, {.5f, .9f, 1.6f}, 26);
      wSigns(f, 6, f.w - 8, 7, top + 4, seed, nr);
      wSigns(sw, 0, 40, 6.5f, top, seed + 2, nr);
      wSigns(nw, nw.w - 40, nw.w - 13, 6.5f, top, seed + 1, nr);
      m.st = S(0xb0b4b8, M_METAL, .4f, 0, .7f);
      vec2 g{0, 0};
      for (vec2 v : q) g = g + v * (1.f / q.size());
      m.cyl({g.x, CURB + l.h, g.y}, {g.x, CURB + l.h + 62, g.y}, 1.1f, .2f, 8);
      for (int i = 0; i < 4; i++) m.cyl({g.x, CURB + l.h + 12 + i * 11.f, g.y}, {g.x, CURB + l.h + 13 + i * 11.f, g.y}, 1.7f - i * .3f, 1.7f - i * .3f, 8);
      m.st = S(0xff3020, M_GLOW, .4f, .3f);
      m.ball({g.x, CURB + l.h + 62.4f, g.y}, {.5f, .5f, .5f}, 8, 6);
      return;
    }
    int fk = 0;
    for (auto &w : wWalls(p))
      if (w.n.x * sq > .5f) {
        wSigns(w, 0, w.w, 6.6f, top + 5, seed + 40 * fk, nr, 16);
        if (w.w > 4 && w.w != f.w) wGlass(w, 0, w.w, (seed + (fk ? 2 : 4)) & 7, nr);
        fk++;
      }
    corner(6.6f, top, gx, seed);
    {
      static const unsigned nc[] = {0x30c0ff, 0xff3a90, 0xffb030, 0x60ff90};
      for (auto &w : wWalls(p))
        if (w.n.x * sq > .5f) {
          MB m = wAt(w);
          m.st = S(nc[(b.n + b.i) & 3], M_GLOW, .4f, .12f);
          for (float y : {4.55f, top + 5.4f}) m.bbox({0, y, 1.36f}, {w.w, y + .16f, 1.5f}, 16);
        }
    }
    if (nr)
      for (int i = 0; i < 4; i++) {
        static const vec3 lc[] = {{2.7f, 2.0f, 1.7f}, {1.2f, 1.8f, 3.0f}, {2.8f, 1.2f, 1.9f}, {2.7f, 2.3f, 1.2f}};
        wLamp(wPt(f, f.w * (.12f + .25f * i), 9.5f, 13), lc[(i + b.n) & 3], 34);
      }
    if (b.i == A7 && b.n == 44)
      for (auto &w : wWalls(p)) {
        MB z = wAt(w);
        z.st = S(0x0a0806, M_METAL, .5f, 0, .1f);
        z.bbox({-.5f, 4.7f, 0}, {w.w + .5f, 6.6f, .5f}, 16);
      }  // carries the second headline band
    if (b.n == (b.i == A8 ? 46 : 43)) wBoard(f, f.w * .5f - 9, 4.8f, 18, 2.3f, twName[8], .16f, nr, 1.9f);
    if (b.i == A7 && b.n == 45) {  // a giant paper cup of noodles steaming over the avenue
      vec3 c = wPt(f, f.w * .5f, top + 6.2f, -1.5f);
      MB m = mb();
      m.st = S(0x3a3e42, M_METAL, .5f);
      m.bbox({c.x - 4, CURB + top, c.z - 4}, {c.x + 4, c.y, c.z + 4}, 4);
      m.st = S(0xffffff, M_SIGN, .5f, .07f, 0);
      vec4 u = twCup;
      patch(
          m, 28, 1,
          [&](float a, float v) {
            float t = -a * TAU, R1 = lerpM(3.3f, 4.5f, v);
            return vec3{c.x + cosf(t) * R1, c.y + v * 9, c.z + sinf(t) * R1};
          },
          u);
      m.st = S(0xf4e8d0, M_PLAIN, .6f, .03f);
      m.cyl({c.x, c.y + 8.9f, c.z}, {c.x, c.y + 9.3f, c.z}, 4.7f, 4.7f, 28);
      m.st = S(0xe0a850, M_PLAIN, .6f, .05f);
      m.cyl({c.x, c.y + 9.3f, c.z}, {c.x, c.y + 9.4f, c.z}, 4.1f, 4.1f, 24);
      if (nr)
        for (float x : {-1.6f, 1.6f}) emit.push_back({2, {c.x + x, c.y + 9.5f, c.z}});
    }
  }
  
  static Poly tickerPoly() {
    for (auto &b : gMap.block)
      if (b.i == A7 && b.n == 42) return wCut(wLine(b.pad[0]), 458.5f, 520, 326, 380);
    return {};
  }
  void tickerTower(bool nr) {
    const float H = 108;
    Poly p = tickerPoly();
    Finish wall = S(0xcac8c0, M_STONE, .6f, 0, 1);
    wMass(p, 0, H, wall, 3, nr, WM_PLAINTOP);
    WWall n = wFace(p, {0, -1}), e = wFace(p, {1, 0}), s = wFace(p, {0, 1}), w = wFace(p, {-1, 0});
    MB m = wAt(n);
    float W = n.w;
    Finish rib = S(0x9aa0a4, M_METAL, .4f, 0, .7f);
    for (auto &q : wWalls(p)) {
      wGlass(q, .3f, q.w - .3f, (int)(q.w) & 7, nr, 5.6f, 0x9a9ea0);
      MB z = wAt(q);
      z.st = S(0x0a0806, M_METAL, .5f, 0, .1f);
      z.bbox({-.5f, 9.6f, 0}, {q.w + .5f, 12.2f, .5f}, 16);
      z.st = S(0xffc060, M_GLOW, .4f, .10f);
      for (float y : {9.45f, 12.2f}) z.bbox({-.55f, y, 0}, {q.w + .55f, y + .15f, .56f}, 16);
      if (!nr) {
        float L = 1.7f * 2040 / 44, t = std::min(1.f, q.w / L);
        vec4 u = twTick[0];
        u.z = lerpM(u.x, u.z, t);
        decal(z, {0, 10, .52f}, {q.w, 0, 0}, {0, 1.7f, 0}, u, .3f);
      }
    }  // the running headlines: drawn live over the band when close (westLive), a still strip from afar
    float y = 14;
    int ch[] = {0, 5, 9, 12};
    float hh[] = {15, 13, 12.5f, 11.5f};
    for (int i = 0; i < 4; i++) {
      wBoard(n, .6f, y, W - 1.2f, hh[i], twWide[0], 0, nr, 1.f, ch[i]);
      y += hh[i] + .6f;
      if (i < 3) {
        wBoard(n, .6f, y, W - 1.2f, i == 1 ? 9 : 7, twWide[i == 0 ? 0 : i == 1 ? 6 : 10], .09f, nr, .8f);
        y += (i == 1 ? 9 : 7) + .6f;
      }
    }  // the stack on the prow
    for (const WWall *q : {&e, &w}) {
      wSigns(*q, 1, q->w - 1, 14, 58, 41 + (q == &w), nr, 14);
      wBoard(*q, q->w * .25f, 62, q->w * .5f, q->w * .5f, twTall[4 + (q == &w)], .08f, nr);
    }
    wSigns(s, 1, s.w - 1, 14, 50, 44, nr);
    if (nr)
      for (auto &q : wWalls(p)) wPiers(q, 12.4f, H, 5.5f, .22f, .25f, rib);
    for (auto &q : wWalls(p)) wBelt(q, H - 1, 2, .5f, S(0xe0dcd0, M_STONE, .6f, 0, 1));
    // roof: the year in lights, the pole and the ball waiting for midnight
    decal(m, {W * .5f - 9, H + 1.2f, -.6f}, {18, 0, 0}, {0, 7.2f, 0}, twYear, .22f);
    vec2 c{0, 0};
    for (vec2 v : p) c = c + v * (1.f / p.size());
    float zc = c.y - 8, Y = CURB + H;
    MB r = mb();
    r.st = S(0x6a6e70, M_METAL, .5f, 0, .5f);
    r.bbox({c.x - 6, Y, zc - 5}, {c.x + 6, Y + 5, zc + 6}, 4);
    r.st = S(0xd8dade, M_METAL, .3f, 0, .8f);
    r.cyl({c.x, Y + 5, zc}, {c.x, Y + 32, zc}, .34f, .16f, 10);
    if (nr)
      for (int i = 0; i < 4; i++) {
        float a = PI / 4 + i * PI / 2;
        vec3 o{c.x + cosf(a) * 4.6f, Y + 5, zc + sinf(a) * 4.6f};
        r.cyl(o, {c.x, Y + 22, zc}, .05f, .05f, 5, false);
      }
    r.st = S(0xfff4dc, M_GLOW, .25f, .22f);
    vec3 bc{c.x, Y + 28.5f, zc};
    r.ball(bc, {1.7f, 1.7f, 1.7f}, 14, 9);
    if (nr) {
      r.st = S(0xc8d8f0, M_METAL, .08f, .10f, 1);
      Rng g(9);
      for (int i = 0; i < 90; i++) {
        vec3 d = g.dir(), u = norm(cross(d, vec3{.2f, 1, .1f})), v = cross(d, u);
        vec3 o = bc + d * 1.78f;
        r.quad(o - u * .22f, o - v * .22f, o + u * .22f, o + v * .22f);
      }
    }
    if (nr) {
      for (float x : {-9.f, 0.f, 9.f}) wLamp(wPt(n, W * .5f + x, 8, 9), {1.5f, 1.3f, 1.35f}, 30);
      wLamp(wPt(e, e.w * .4f, 9, 8), {1.3f, .9f, .6f}, 28);
      wLamp(wPt(w, w.w * .5f, 9, 8), {.8f, 1, 1.5f}, 28);
    }
  }
  void timesIsland(const Poly &pad, int n, bool nr) {
    if (fabsf(polyArea(pad)) < 100) return;
    Poly in = wIn(pad, 1.3f);
    padPoly(in, CURB + .012f, S(0x86807a, M_PAVER, .85f), Finish(), 0);
    MB m = mb();
    Finish gr = S(0x55504c, M_STONE, .5f, 0, 1), cap = S(0x6a6560, M_STONE, .35f, 0, 1), pipe = S(0xe8eaec, M_METAL, .35f, 0, .3f);
    if (n == 43) {  // the half-price ticket booth: a white cabin inside a frame of pipes hung with banners
      float x0 = 453, x1 = 466, z0 = 262, z1 = 271, T = CURB + 8.4f;
      m.st = S(0xe4e2dc, M_CARPAINT, .4f);
      m.bbox({x0 + 1.5f, CURB, z0 + 2}, {x1 - 1.5f, CURB + 3.1f, z1 - 2}, 4);
      m.st = S(0x26282c, M_METAL, .5f);
      m.bbox({x0 + 1.2f, CURB + 3.1f, z0 + 1.6f}, {x1 - 1.2f, CURB + 3.3f, z1 - 1.6f});
      vec4 tk = twName[6], a4 = twWide[5];
      for (float s : {-1.f, 1.f}) {
        float z = s > 0 ? z1 : z0;
        vec3 r{s, 0, 0};
        decal(m, {s > 0 ? x0 : x1, T - 2.6f, z + s * .12f}, r * (x1 - x0), {0, 2.4f, 0}, tk, .10f);
        decal(m, {(x0 + x1) * .5f - s * 6, T - 5, z + s * .1f}, r * 3.8f, {0, 1.9f, 0}, a4, .05f);
        decal(m, {(x0 + x1) * .5f + s * 2.2f, T - 5, z + s * .1f}, r * 3.8f, {0, 1.9f, 0}, twWide[10], .05f);
      }
      for (float s : {-1.f, 1.f}) {
        float x = s > 0 ? x1 : x0;
        decal(m, {x + s * .1f, T - 6.4f, s > 0 ? z1 - 2.6f : z0 + 2.6f}, {0, 0, -s * 3.8f}, {0, 6.2f, 0}, twTall[s > 0 ? 4 : 6], .06f);
      }
      if (!nr) return;
      m.st = pipe;
      for (float x = x0; x <= x1 + .1f; x += (x1 - x0) / 4)
        for (float z : {z0, z1}) m.cyl({x, CURB, z}, {x, T, z}, .07f, .07f, 7, false);
      for (float y : {CURB + 3.6f, T - 2.7f, T}) {
        for (float z : {z0, z1}) m.cyl({x0, y, z}, {x1, y, z}, .06f, .06f, 6, false);
        for (float x : {x0, x1}) m.cyl({x, y, z0}, {x, y, z1}, .06f, .06f, 6, false);
      }
      for (int i = 0; i < 4; i++)
        for (float z : {z0, z1}) {
          float a = lerpM(x0, x1, i / 4.f), b = lerpM(x0, x1, (i + 1) / 4.f);
          m.cyl({a, CURB + (i & 1 ? 3.6f : .1f), z}, {b, CURB + (i & 1 ? .1f : 3.6f), z}, .045f, .045f, 5, false);
        }
      for (float x = x0; x <= x1 + .1f; x += (x1 - x0) / 4) m.cyl({x, T, z0}, {x, T, z1}, .05f, .05f, 5, false);
      solidBox({x0 + 1.4f, 0, z0 + 1.9f}, {x1 - 1.4f, CURB + 3.3f, z1 - 1.9f}, SF_METAL);
      for (float x : {x0, x1})
        for (float z : {z0, z1}) solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, 0, T, T, SF_METAL, true);
      for (int i = 0; i < 6; i++) {
        float x = x0 + 2.3f + i * 1.7f;
        m.st = S(0xffe8b8, M_GLOW, .4f, .07f);
        m.bbox({x, CURB + 1.15f, z0 + 1.96f}, {x + 1.1f, CURB + 2.1f, z0 + 1.99f});
        m.st = S(0xb0b4b8, M_METAL, .3f, 0, .9f);
        m.bbox({x - .1f, CURB + 1.02f, z0 + 1.6f}, {x + 1.2f, CURB + 1.08f, z0 + 2.02f});
        m.st = S(0xd8101c, M_PLAIN, .5f);
        m.bbox({x - .05f, CURB + 2.2f, z0 + 1.93f}, {x + 1.15f, CURB + 2.6f, z0 + 2});
      }
      for (int i = 0; i < 3; i++)
        pipeRail({454.5f, CURB + .85f, 252.6f + i * 2.4f}, {463.5f, CURB + .85f, 252.6f + i * 2.4f}, .035f, S(0xc8ccd0, M_METAL, .25f, 0, .95f),
                 "Ticket Line Rail", 2.2f);
      for (vec3 q : {vec3{459, 6, 259}, vec3{459, 5, 274}}) wLamp(q, {1.6f, 1.25f, 1}, 15);
      ledge({452, CURB, 238}, {453.1f, CURB + .45f, 249}, gr, SF_CONCRETE, "Square Ledge", cap);
      ledge({457, CURB, 239.5f}, {464, CURB + .4f, 240.7f}, gr, SF_CONCRETE, "Square Ledge", cap, false);
      wSteps({462, CURB, 276.4f}, PI / 2, 3, .16f, .42f, 7, S(0xa49a8c, M_STONE, .7f, 0, 1));
      slab({455, CURB, 277.66f}, {469, CURB + .48f, 288}, S(0x9a9288, M_STONE, .7f, 0, 1), SF_CONCRETE);
      for (float x : {455.f, 469.f}) rail({{x, CURB + .485f, 277.7f}, {x, CURB + .485f, 288}}, SF_CONCRETE, "Square Stage");
      rail({{455, CURB + .485f, 288}, {469, CURB + .485f, 288}}, SF_CONCRETE, "Square Stage");
      ledge({459, CURB + .48f, 281}, {465, CURB + .9f, 282}, gr, SF_CONCRETE, "Stage Ledge", cap);
      planter({452, CURB, 278}, {453.6f, CURB + .5f, 287}, "Planter Ledge", 8);
      wFlag({462, CURB + .9f, 285.6f}, 13, 2);
      slab({461, CURB + .48f, 284.6f}, {463, CURB + .95f, 286.6f}, gr, SF_CONCRETE);
      bench(456.5f, 291.5f, 0);
      bench(466, 291.5f, 0);
      prop(PR_HOTDOG, {473.5f, CURB, 293}, PI / 2);
      prop(PR_NEWSBOX, {451, CURB, 293}, PI);
      prop(PR_PHONE, {451, CURB, 274}, PI);
    } else if (n == 44) {  // the Showman in bronze, ledges round his feet
      vec3 c{457, CURB, 207};
      Finish bz = S(0x7a6844, M_METAL, .5f, .012f, .35f);
      m.st = gr;
      m.bbox({c.x - 2.4f, CURB, c.z - 2.4f}, {c.x + 2.4f, CURB + .45f, c.z + 2.4f}, 4);
      m.st = S(0x8a7a70, M_STONE, .5f, 0, 1);
      m.bbox({c.x - 1.1f, CURB + .45f, c.z - 1.1f}, {c.x + 1.1f, CURB + 3, c.z + 1.1f}, 4);
      m.bbox({c.x - 1.3f, CURB + 3, c.z - 1.3f}, {c.x + 1.3f, CURB + 3.25f, c.z + 1.3f});
      if (!nr) return;
      wFigure(m, {c.x, CURB + 3.25f, c.z}, -PI / 2, 3.2f, bz, 1);
      m.cyl({c.x, CURB + 6.4f, c.z}, {c.x, CURB + 6.46f, c.z}, .36f, .36f, 14);
      m.cyl({c.x, CURB + 6.4f, c.z}, {c.x, CURB + 6.9f, c.z}, .22f, .24f, 12);
      m.st = S(0xe8d8a8, M_METAL, .4f, 0, .8f);
      m.bbox({c.x - .7f, CURB + 1.4f, c.z - 1.13f}, {c.x + .7f, CURB + 2.1f, c.z - 1.1f});
      solidBox({c.x - 2.4f, 0, c.z - 2.4f}, {c.x + 2.4f, CURB + .45f, c.z + 2.4f}, SF_CONCRETE);
      solidBox({c.x - 1.2f, 0, c.z - 1.2f}, {c.x + 1.2f, CURB + 3.2f, c.z + 1.2f}, SF_CONCRETE);
      std::vector<vec3> r;
      for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}}) r.push_back({c.x + q.x * 2.4f, CURB + .455f, c.z + q.y * 2.4f});
      rail(r, SF_CONCRETE, "Showman Ledge", true);
      subway(451, 456.4f, 181, 183.2f);
      ledge({451.5f, CURB, 190}, {452.5f, CURB + .45f, 200}, gr, SF_CONCRETE, "Island Ledge", cap);
      pipeRail({456.5f, CURB + .4f, 192}, {456.5f, CURB + .4f, 199}, .034f, S(0xf2c21a, M_METAL, .35f), "Island Bar", 3, true);
      bench(456, 216, 0);
      bench(460, 188, PI / 2);
      prop(PR_NEWSBOX, {450, CURB, 219}, PI);
      wLamp({457, 5.6f, 201.5f}, {2.6f, 2.1f, 1.5f}, 13);
    }
  }
  void timesBlock(const Block &b, bool nr) {
    wStreet(b, nr);
    bool west = b.i == A8;
    float ave = west ? -1 : 1, sq = -ave;
    int k = 0;
    for (auto &pad : b.pad) {
      vec2 c{0, 0};
      for (vec2 v : pad) c = c + v * (1.f / pad.size());
      if (!west && c.x < bwayX(c.y)) {
        if (b.n == 42)
          tickerTower(nr);
        else
          timesIsland(pad, b.n, nr);
        continue;
      }
      Poly in = wLine(pad);
      if (in.size() < 3 || fabsf(polyArea(in)) < 200) continue;
      for (auto &l : timesLots(b.i, b.n)) timesLot(b, in, l, b.n * 9 + b.i * 5 + k++, ave, sq, nr);
    }
    if (nr && !west && b.n == 42) {
      planter({460, CURB, 318}, {468, CURB + .5f, 319.6f}, "Planter Ledge", 5);
      ledge({471, CURB, 318.2f}, {479, CURB + .45f, 319.4f}, S(0x55504c, M_STONE, .5f, 0, 1), SF_CONCRETE, "Tower Ledge", S(0x6a6560, M_STONE, .35f, 0, 1));
    }
    if (nr)
      for (float x : {b.x0 + 30, b.x0 + 104}) manhole(x, b.z1 + 2.6f, (b.n & 1) != 0);
  }
  
  static void ndSkyline(MB &b,vec3 eye,float seconds) {
    if(eye.y < -2 || eye.y>210)return;
    const auto old=b.X; const auto was=b.st;
    auto shuttle=[&](vec3 at,float yaw,unsigned id){
      float distance=len(at-eye);
      if(distance>258)return;
      at.y+=.24f*sinf(seconds*1.35f+id);
      b.X=mAt(at,yaw);
      unsigned col=ndColour(id*7+1);
      b.st=S(0x151b34,M_METAL,.26f,0,.68f);
      b.box({0,0,0},{1.78f,.28f,.83f});
      b.st=S(0x14162b,M_METAL,.1f,0,.95f);
      b.box({-.22f,.33f,0},{1.14f,.22f,.70f});
      b.st=S(0xa6eaff,M_GLOW,.3f,.33f); b.box({1.79f,.06f,0},{.03f,.05f,.71f});
      b.st=S(0xff1453,M_GLOW,.3f,.52f); b.box({-1.79f,.06f,0},{.03f,.05f,.67f});
      for(float z:{-1.f,1.f}) {
        b.st=S(col,M_GLOW,.31f,.43f);
        b.box({-.14f,0,z*.84f},{1.36f,.063f,.026f});
        if(distance>118)continue;
        b.st=S(0x29354b,M_METAL,.3f,0,.82f);
        for(float x:{-1.14f,1.14f}) {
          vec3 q{x,-.11f,z*.91f};
          b.st=S(0x263552,M_METAL,.32f,0,.74f);
          b.cyl(q-vec3{0,.21f,0},q+vec3{0,.20f,0},.36f,.44f,10);
          b.st=S(col,M_GLOW,.32f,.54f);
          b.cyl(q-vec3{0,.245f,0},q-vec3{0,.205f,0},.27f,.27f,10);
        }
      }
    };
    for(int lane=0;lane<AV_N;lane++) {
      if(fabsf(avX(lane)-eye.x)>265)continue;
      float dir=lane%2?1.f:-1.f;
      for(int i=0;i<10;i++) {
        float z=fmodf(seconds*(17+lane%4)+lane*157.f+i*215,2150.f)-1075;
        shuttle({avX(lane)+dir*2.7f,25.f+lane%3*3,dir*z},dir*PI*.5f,lane*31+i);
      }
    }
    for(int street:{34,36,39,41,43,45,47,50}) {
      float z=stZ(street),dir=street%2?-1.f:1.f;
      if(fabsf(z-eye.z)>265)continue;
      for(int i=0;i<12;i++){
        float x=fmodf(seconds*(15+street%4)+i*202.f+street*124.f,2424.f)-1212.f;
        shuttle({720+dir*x,16.f+street%3*1.7f,z+dir*1.9f},dir<0?PI:0,street*27+i);
      }
    }
    b.X=old; b.st=was;
  }
  static void westLive(MB &b, vec3 eye) {
    // Live data bands on The Marquee and The Curve.
    auto band = [&](const Poly &p, float y, float h, float out, vec4 uv, float speed) {
      float L = h * 2040 / 44, s = fmodf(gTime * speed, L);
      for (auto &w : wWalls(p)) {
        MB m = b;
        m.X = mat4();
        vec3 o = w.o + w.n * out + vec3{0, y, 0};
        const int strips=1+int(ceilf(w.w/L));
        for(int j=0;j<strips;j++){
          const float begin=j*L-s, x=std::max(0.f,begin);
          const float end=std::min(w.w,(j+1)*L-s);
          if(end-x<.0001f)continue;
          float u0=sat((x-begin)/L),u1=sat((end-begin)/L);
          decal(m,o+w.r*x,w.r*(end-x),{0,h,0},{lerpM(uv.x,uv.z,u0),uv.y,lerpM(uv.x,uv.z,u1),uv.w},.34f);
        }
        s = fmodf(s + w.w, L);
      }
    };
    if(eye.x>-195&&eye.x<1180&&eye.z>-680&&eye.z<715)
      for(const auto &lot:gMap.block){
        int tape=lot.i==13&&lot.n==41?2:lot.i==16&&lot.n==43?0:lot.i==11&&lot.n==38?1:-1;
        if(tape<0||len(flat(eye-vec3{(lot.x0+lot.x1)*.5f,0,(lot.z0+lot.z1)*.5f}))>325)continue;
        for(auto &pad:lot.pad){
          auto face=wIn(pad,8);
          if(face.size()==4)band(face,tape==1?11.23f:13.21f,tape==1?.99f:1.28f,1.3f,tape==2?hFutures:twTick[tape],tape==2?4.f:2.9f);
        }
      }
    // Opposed electric shuttles on the bazaar deck. Emerge from light-tight
    // service portals and coast through the gap between the market roofs.
    if(fabsf(eye.z-312)>290||eye.x<-450||eye.x>780)return;
    for(float side:{-1.f,1.f}){
      float t=fmodf(gTime*14.5f+(side>0?251:31),660.f);
      for(int k=0;k<4;k++){
        float x=148+side*(t-319-k*14);
        if(x<-156||x>452||fabsf(eye.x-x)>315)continue;
        MB m=b; m.X=mTrans({x,14.46f,312+side*2.35f});
        m.st=S(0x243849,M_METAL,.24f,0,.61f);
        m.box({0,0,0},{6.84f,1.14f,1.49f});
        m.st=S(0xb9c4c0,M_METAL,.24f,0,.72f);
        m.box({0,1.12f,0},{6.65f,.14f,1.5f});
        m.box({0,-.71f,0},{6.8f,.3f,1.53f});
        m.st=S(side>0?0xffb662:0x42ffdf,M_GLOW,.31f,.42f);
        m.box({0,-.85f,0},{6.83f,.05f,1.55f});
        for(int j=-3;j<=3;j++){
          m.st=S((j+k)%3?0xffd69a:0xc2e9ff,M_GLOW,.3f,.21f);
          m.box({j*1.83f,.31f,0},{.77f,.52f,1.51f});
        }
        m.st=S(k?0xff202b:0x92ffff,M_GLOW,.2f,.74f);
        m.box({side*(k?-6.86f:6.86f),-.45f,0},{.035f,.09f,1.33f});
      }
    }
  }
  
  static constexpr float WE_X = 718, WE_Z = 1027.5f;  
  // Stages of the tower: half width east-west, half depth, foot and head above the pavement.
  struct WStage {
    float hx, hz, y0, y1;
  };
  static const std::vector<WStage> &empireStages() {
    static const std::vector<WStage> s = {
        {61, 25, 0, 23.8f},         {51, 20.5f, 23.8f, 78.2f}, {44, 20.5f, 78.2f, 91.8f}, {36.5f, 20.5f, 91.8f, 112.2f}, {28.5f, 17.5f, 112.2f, 265.2f},
        {20, 20.5f, 112.2f, 278.8f}};
    return s;
  }
  
  static void wCrown(MB &m, bool glow) {
    float g = glow ? .9f : 0;
    auto stone = [&](float e) { return glow ? S(0xf4e8cc, M_STONE, .8f, e, 1) : S(0xc6bca6, M_STONE, .85f, 0, 1); };
    auto metal = [&](float e) { return glow ? S(0xf8f0dc, M_METAL, .4f, e, .2f) : S(0xb8bcc0, M_METAL, .35f, 0, .8f); };
    auto tier = [&](float hx, float hz, float y0, float y1, float e) {
      m.st = stone(e);
      m.bbox({-hx - g, y0, -hz - g}, {hx + g, y1, hz + g}, 4);
      m.st = glow ? S(0xffd890, M_GLOW, .5f, .03f) : S(0x3a3e40, M_METAL, .4f, 0, .5f);
      for (int s = 0; s < 4; s++) {
        bool x = s & 1;
        float w = (x ? hz : hx) - 1.2f, o = (x ? hx : hz) + g + .04f, q = s & 2 ? -1.f : 1.f;
        int n = (int)(w * 2 / 2.4f);
        for (int i = 0; i < n; i++) {
          float c = -w + (i + .5f) * 2 * w / n;
          vec3 r = x ? vec3{0, 0, -q * .55f} : vec3{q * .55f, 0, 0}, p = x ? vec3{q * o, 0, c} : vec3{c, 0, q * o};
          m.quad(p - r + vec3{0, y0 + .8f, 0}, p + r + vec3{0, y0 + .8f, 0}, p + r + vec3{0, y1 - 1.6f, 0}, p - r + vec3{0, y1 - 1.6f, 0});
        }
      }
    };
    tier(25, 14.5f, 265.2f, 295.8f, .10f);
    tier(21, 17.5f, 278.8f, 303, .11f);
    tier(19, 11.5f, 295.8f, 317, .14f);
    tier(16, 14, 303, 317, .14f);
    m.st = metal(.12f);
    m.bbox({-20 - g, 317, -15 - g}, {20 + g, 318.6f, 15 + g});
    tier(9, 9, 318.6f, 329, .17f);  
    m.st = metal(.16f);
    m.cyl({0, 329, 0}, {0, 366, 0}, 5.3f + g * .4f, 4.7f + g * .4f, 16, false);
    for (int i = 0; i < 4; i++) {
      float a = PI / 4 + i * PI / 2;
      vec3 d{cosf(a), 0, sinf(a)}, s{-d.z * .8f, 0, d.x * .8f};
      vec3 a0 = d * 9.4f + vec3{0, 329, 0}, a1 = d * 9 + vec3{0, 341, 0}, a2 = d * 6.4f + vec3{0, 353, 0}, b0 = d * 4 + vec3{0, 329, 0},
           b2 = d * 4 + vec3{0, 353, 0};
      for (float q : {-1.f, 1.f}) {
        m.quad(q > 0 ? b0 + s : a0 - s, q > 0 ? a0 + s : b0 - s, q > 0 ? a2 + s : b2 - s, q > 0 ? b2 + s : a2 - s);
      }
      m.quad(a0 + s, a0 - s, a1 - s, a1 + s);
      m.quad(a1 + s, a1 - s, a2 - s, a2 + s);
    }
    m.st = glow ? S(0xfff0c0, M_GLOW, .4f, .10f) : S(0x4a5458, M_WINDOW, .15f);
    for (int i = 0; i < 8; i++) {
      float a = TAU * (i + .5f) / 8;
      vec3 d{cosf(a), 0, sinf(a)}, s{-d.z * .7f, 0, d.x * .7f}, o = d * (5.35f + g * .4f);
      m.quad(o + s + vec3{0, 331, 0}, o - s + vec3{0, 331, 0}, d * (4.85f + g * .4f) - s + vec3{0, 362, 0}, d * (4.85f + g * .4f) + s + vec3{0, 362, 0});
    }
    m.st = metal(.2f);
    lathe(m, {0, 366, 0}, {0, 1, 0},
          {{5.6f + g * .4f, 0}, {5.6f + g * .4f, 2.2f}, {5.6f + g * .4f, 2.2f}, {4.6f, 3}, {4.6f, 6}, {4.6f, 6}, {3.7f, 7.4f}, {2.4f, 11}, {1.7f, 15}}, 16);
    if (glow) {
      m.st = S(0xff3020, M_GLOW, .4f, .5f);
      for (float y : {405.f, 443.4f}) m.ball({0, y, 0}, {.9f, .9f, .9f}, 8, 5);
      return;
    }
    m.st = S(0x9a9ea2, M_METAL, .45f, 0, .6f);
    m.cyl({0, 381, 0}, {0, 405, 0}, 1.35f, 1.1f, 10);
    m.cyl({0, 405, 0}, {0, 427, 0}, .75f, .55f, 8);
    m.cyl({0, 427, 0}, {0, 443, 0}, .28f, .1f, 6);
    for (float y : {386.f, 392.f, 399.f, 410.f, 418.f}) {
      float r = y < 404 ? 2.1f : 1.2f;
      m.cyl({0, y, 0}, {0, y + 1.2f, 0}, r, r, 10);
    }
  }
  inline static GpuMesh wGlowMesh;
  void empire(const Block &b, bool nr) {
    wStreet(b, nr);
    Poly in = wLine(b.pad[0]);
    Finish wall = wStyle(3, 0xc6bca6), stone = S(0xccc2ac, M_STONE, .85f, 0, 1);
    const float x = WE_X, z = WE_Z;
    int k = 0;
    for (auto &s : empireStages()) {
      Poly p = wRect(x - s.hx, x + s.hx, z - s.hz, z + s.hz);
      wMass(p, s.y0, s.y1, wall, 20 + k, nr, WM_PLAINTOP);
      if (nr) {
        for (auto &w : wWalls(p)) {
          wPiers(w, s.y0 ? s.y0 : 8, s.y1 - 1, 3.2f, .34f, .32f, stone);
          wBelt(w, s.y1 - 1.2f, 2.2f, .36f, stone);
        }
        if (k < 5)
          for (auto &w : wWalls(p)) {
            MB m = wAt(w);
            m.st = S(0xb0b6ba, M_METAL, .3f, 0, .9f);
            int n = (int)(w.w / 3.2f);
            for (int i = 0; i < n; i++) {
              float q = (i + .5f) * w.w / n;
              for (float d : {-.8f, .8f}) m.bbox({q + d - .05f, s.y0 ? s.y0 : 8, 0}, {q + d + .05f, s.y1 - 2, .12f}, 28);
            }
          }
      } else
        for (auto &w : wWalls(p)) wBelt(w, s.y1 - 1.2f, 2.2f, .36f, stone);
      k++;
    }
    {
      MB m = mb();
      m.X = mTrans({x, CURB, z});
      wCrown(m, false);
    }
    if (nr) solidBox({x - 25, 200, z - 14.5f}, {x + 25, CURB + 317, z + 14.5f}, SF_CONCRETE);
    
    Poly base = wRect(x - 61, x + 61, z - 25, z + 25);
    for (auto &w : wWalls(base)) {
      bool fifth = w.n.x > .9f;
      MB m = wAt(w);
      m.st = S(0x2a2624, M_STONE, .35f, 0, 1);
      m.bbox({-.06f, 0, 0}, {w.w + .06f, .8f, .12f}, 16);
      if (fifth) {
        float c = w.w * .5f;
        wGlass(w, .4f, c - 9, 0, nr, 5, 0x4a4640, true);
        wGlass(w, c + 9, w.w - .4f, 5, nr, 5, 0x4a4640, true);
        m.st = stone;
        for (float q : {-8.2f, 8.2f}) m.bbox({c + q - .8f, 0, 0}, {c + q + .8f, 22, .7f}, 16);
        m.bbox({c - 9, 18, 0}, {c + 9, 23.6f, .55f}, 16);
        m.st = S(0x20262a, M_CURTAIN, .1f, 0, 1 / 8.f);
        m.quadUV({c - 7.4f, 0, .1f}, {c + 7.4f, 0, .1f}, {c + 7.4f, 18, .1f}, {c - 7.4f, 18, .1f}, {64, 0, 64 + 14.4f, 18});
        m.st = S(0xb8bcc0, M_METAL, .25f, 0, .95f);
        for (float q : {-4.4f, -1.5f, 1.5f, 4.4f}) m.bbox({c + q - .16f, 0, .1f}, {c + q + .16f, 18, .34f}, 16);
        wName(w, c, 19.2f, 2.6f, twName[7], .1f, .6f);
        m.st = S(0xffe0a8, M_GLOW, .4f, .12f);
        m.bbox({c - 6.5f, 3.6f, .12f}, {c + 6.5f, 3.9f, .5f}, 16);
        if (nr) wLamp(wPt(w, c, 4, 4), {1.7f, 1.3f, .8f}, 16);
      } else
        wGlass(w, .4f, w.w - .4f, (int)w.o.z & 7, nr, 5, 0x4a4640, true);
      wBelt(w, 5, .5f, .3f, stone);
      if (nr && !fifth && w.w > 60) {
        float c = w.w * .5f;
        m.st = S(0xb8bcc0, M_METAL, .25f, 0, .95f);
        m.bbox({c - 5, 4, 0}, {c + 5, 4.5f, 3.4f}, 16);
        m.st = S(0xffe8c0, M_GLOW, .4f, .10f);
        m.bbox({c - 4.6f, 3.94f, .3f}, {c + 4.6f, 3.99f, 3.1f});
        wLamp(wPt(w, c, 3.4f, 2), {1.4f, 1.1f, .7f}, 12);
      }
    }
    if (nr) {
      wFlag({779.9f, CURB, z - 12}, 14, 1);
      wFlag({779.9f, CURB, z + 12}, 14, 3);
      for (float q : {x - 40, x - 14, x + 14, x + 40})
        for (float s : {-1.f, 1.f}) wLamp({q, 30, z + s * 24}, {1.5f, 1.25f, .85f}, 34);
    }
    WLot l{0, 0, 0, 1, 0, 44, 0, 0, 0x745044, WL_OLD};
    oldBlock(wCut(in, 600, 643, 0, 2000), l, 71, -1, nr);
    l.h = 58;
    l.st = 1;
    l.col = 0xa89a80;
    oldBlock(wCut(in, 643.2f, 656.6f, 0, 2000), l, 72, 0, nr);
  }

