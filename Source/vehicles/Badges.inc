void CarSigns::paint() {
  Rng r(2002);
  auto &A = gAtlas;
  for (int i = 0; i < 4; i++)
    truck[i] = A.add(800, 360, [&](Paint &p) {  // box truck sides
      static const char *names[]={"FROSTLINE","VECTOR NINE","SOUTHPORT","ORBITAL"};
      static const char *service[]={"COLD CHAIN   /   MEDICAL","AUTONOMOUS FREIGHT","BULK ENERGY   /   HCA","OFFWORLD TRANSFER"};
      static const unsigned tint[]={0x55ffdb,0xff9229,0xc0ff46,0xff5555};
      static const unsigned bg[]={0x082329,0x211c1d,0x232824,0x241629};
      const unsigned ink=tint[i];
      p.all(bg[i]);
      for(int x=0;x<800;x+=28)p.fill(0x12161a,x,0,2,360);
      p.poly(ink,{{0,0},{800,0},{800,40},{578,40},{533,83},{0,83}});
      p.text("MHT   /   DEPOT 04     +     INTERBOROUGH LINE",F_COND,25,258,55,0x15171b,486);
      for(float x=614;x<780;x+=23)p.poly(ink,{{x,291},{x+12,291},{x+33,335},{x+21,335}});
      p.text(names[i],F_IMPACT,120,400,213,0xf6f5ee,733);
      p.text(service[i],F_COND,39,399,123,ink,704);
      p.text("HCA   +   087   /   CONTROLLED CARGO",F_HELV,21,258,311,ink,440);

































      if (i != 1) {
        unsigned tc[] = {0x18181a, 0x2a58c0, 0xb02a86, 0x1f8a4a};
        for (int k = 0; k < 2; k++)
          if (r.chance(.75f))
            p.text(r.chance(.5f)   ? "KROM"
                   : r.chance(.5f) ? "DUSK 5"
                                   : "ZEN2",
                   F_MARK, r.r(34, 64), r.r(110, 690), r.r(26, 60), tc[r.i(4)], 200, 0, 0, 0, r.r(-.15f, .15f));
      }
    });  // no box truck in this city stays clean for long
  for (int i = 0; i < 4; i++)
    busAd[i] = A.add(900, 190, [&](Paint &p) {
      static const char *brand[]={"PROXY","NITE ICE","ZENO","AFTERHOURS"};
      static const char *copy[]={"BACK UP YOUR MIND","SLEEP IS OPTIONAL","OPTICAL IMPLANTS","HARP   /   LIVE"};
      static const unsigned tint[]={0x65ffe1,0xffb138,0xfe4683,0xcb99ff};
      p.all(0x0d1523);
      p.poly(tint[i],{{558,0},{900,0},{900,190},{632,190}});
      p.text(brand[i],F_IMPACT,125,287,100,tint[i],508);
      p.text(copy[i],F_COND,48,744,96,0x11151e,264);





















    });
  for (int i = 0; i < 4; i++)
    van[i] = A.add(500, 196, [&](Paint &p) {  // lettering only: the paint shows through
      static const char *fleet[]={"FLUX","HELIX","RUSH","RELAY"};
      static const char *call[]={"UNIT 07  /  AIR CARGO","BIO TRANSIT   +   19","NIGHT EXPRESS   21","DISPATCH   /   03"};
      static const unsigned tint[]={0xb9ff53,0xff557d,0xffa327,0x4bf3fe};
      p.all(0x101821);
      const unsigned c=tint[i];
      for(int k=0;k<3;++k){
        float x=13+k*32;
        p.poly(c,{{x,124},{x+26,124},{x+65,91},{x+28,44},{x+3,44},{x+36,91}});
      }
      p.fill(c,0,176,500,6);
      p.fill(c,0,14,500,6);
      p.text(fleet[i], F_IMPACT,107,315,114,0xe7fff9,304);
      p.text(call[i], F_COND,26,317,44,c,301);




















    });
  for (int i = 0; i < PLATES; i++)
    plate[i] = A.add(192, 96, [&](Paint &p) {  // Cinderfields freight, city service and regulated passenger plates.
      bool nj = i == 5 || i == 10 || i == 13, taxi = i >= 14, old = i % 3 == 0;
      if (nj) {
        for (int k = 0; k < 96; k++) {
          vec3 c = lerpM(rgb(0xf2d868), rgb(0xf6f2dc), k / 95.f);
          p.col(c);
          CGContextFillRect(p.g, CGRectMake(0, k, 192, 1));
        }
        p.text("CINDERFIELDS", F_HELV, 17, 96, 84, 0x18181a, 150);
        p.text("Ash Coast", F_HELV, 13, 96, 10, 0x18181a, 150);
        p.text(serial(r, "AAA00A").c_str(), F_COND, 54, 96, 47, 0x18181a, 170);
      } else if (taxi) {
        p.all(0xf2b41c);
        p.text("HALCYON", F_HELV, 17, 96, 84, 0x18181a, 150);
        p.text("H C A", F_HELV, 13, 96, 10, 0x18181a, 150);
        p.text(serial(r, "0A00A").c_str(), F_COND, 54, 96, 47, 0x18181a, 170);
      } else if (old) {
        p.all(0xf4f2ec);
        p.text("HALCYON", F_HELV, 18, 96, 84, 0xb01c24, 160);
        p.text(serial(r, "A0A 000").c_str(), F_COND, 52, 96, 40, 0x14285a, 172);
        p.poly(0xb01c24, {{92, 54}, {100, 54}, {96, 66}});
      } else {
        p.all(0xf2f2ee);
        p.fill(0x1c3a7a, 0, 72, 192, 24);
        p.fill(0x1c3a7a, 0, 0, 192, 18);
        p.fill(0xe0a828, 0, 69, 192, 3);
        p.text("HALCYON", F_HELV, 18, 96, 84, 0xffffff, 160);
        p.text("TIDAL BAY", F_HELV, 11, 96, 9, 0xffffff, 170);
        p.text(serial(r, "AAA 0000").c_str(), F_COND, 48, 96, 44, 0x14285a, 176);
      }
      p.frame(nj ? 0x6a6040 : 0x8a8a88, 1, 2);
      for (float x : {26.f, 166.f}) p.disc(0x3a3a3a, x, 86, 4);
    });
  crack = A.add(400, 256, [&](Paint &p) {
    CGContextClearRect(p.g, CGRectMake(0, 0, p.w, p.h));
    for (int c = 0; c < 2; c++) {
      vec2 o = c ? vec2{270, 150} : vec2{130, 110};
      for (int k = 0; k < 22; k++) {
        float a = TAU * k / 22 + r.r(-.1f, .1f), x = o.x, y = o.y, w = 2.6f;
        for (int s = 0; s < 9; s++) {
          float L = r.r(12, 30), nx = x + cosf(a) * L, ny = y + sinf(a) * L;
          p.line(0xe4ecec, x, y, nx, ny, w);
          x = nx;
          y = ny;
          a += r.r(-.25f, .25f);
          w *= .84f;
        }
      }
      for (int q = 1; q < 6; q++)
        for (int k = 0; k < 22; k++) {
          float a = TAU * k / 22, b = TAU * (k + 1) / 22, R = q * q * 4.2f + 8 + r.r(-3, 3);
          if (r.chance(.85f)) p.line(0xd4dede, o.x + cosf(a) * R, o.y + sinf(a) * R, o.x + cosf(b) * R, o.y + sinf(b) * R, 1.6f);
        }
      p.disc(0xf2f6f6, o.x, o.y, 11, 9, .9f);
    }
  });
  shard = A.add(400, 256, [&](Paint &p) {  // what stays in the frame when a window is gone
    CGContextClearRect(p.g, CGRectMake(0, 0, p.w, p.h));
    for (int e = 0; e < 4; e++) {
      bool h = e < 2;
      float L = h ? 400.f : 256.f;
      for (float a = 0; a < L;) {
        float w = r.r(12, 46), d = r.chance(.35f) ? r.r(3, 8) : r.r(10, 42);
        auto P = [&](float t, float q) { return h ? vec2{t, e ? 256 - q : q} : vec2{e == 3 ? 400 - q : q, t}; };
        vec2 x = P(a, 0), y = P(a + w, 0), z = P(a + w * r.r(.2f, .8f), d);
        p.poly(r.chance(.5f) ? 0x5f7a72 : 0x8aa49c, {{x.x, x.y}, {y.x, y.y}, {z.x, z.y}});
        a += w * r.r(.6f, 1.f);
      }
    }
  });
  dials = A.add(320, 110, [&](Paint &p) {
    p.all(0x0c0d0e);
    auto dial = [&](float x, float y, float R, int n, float a0, const char *u) {
      p.disc(0x151719, x, y, R);
      for (int i = 0; i <= n; i++) {
        float a = lerpM(3.9f, -.76f, (float)i / n);
        p.line(i % 2 ? 0x8a9298 : 0xe8ecec, x + cosf(a) * R * .80f, y + sinf(a) * R * .80f, x + cosf(a) * R * .94f, y + sinf(a) * R * .94f,
               i % 2 ? 1.f : 2.2f);
      }
      p.line(0xe8501c, x, y, x + cosf(a0) * R * .78f, y + sinf(a0) * R * .78f, 2.6f);
      p.disc(0x2a2c2e, x, y, R * .14f);
      p.text(u, F_HELV, R * .22f, x, y - R * .45f, 0xb8c0c4);
    };
    dial(98, 54, 48, 14, 3.9f, "MPH");
    dial(214, 54, 48, 8, 3.7f, "RPM");
    dial(292, 80, 24, 4, 1.6f, "F");
    dial(292, 28, 24, 4, 2.2f, "C");
    dial(24, 28, 22, 4, 2.0f, "V");
    dial(24, 80, 22, 4, 1.2f, "OIL");
  });
  radio = A.add(160, 110, [&](Paint &p) {
    p.all(0x151618);
    p.fill(0x0a0b0c, 8, 62, 144, 40);
    p.fill(0x123a30, 40, 72, 80, 22);
    p.text("97.1", F_VCR, 18, 80, 83, 0x46f0b0);
    p.disc(0x2c2e30, 22, 82, 11);
    p.disc(0x2c2e30, 138, 82, 11);
    for (int i = 0; i < 6; i++) p.fill(0x34373a, 12 + i * 23.5f, 42, 19, 11);
    p.fill(0x0a0b0c, 8, 6, 144, 28);
    for (int i = 0; i < 3; i++) {
      p.disc(0x34373a, 34 + i * 46, 20, 11);
      p.line(0xd0d4d8, 34 + i * 46, 20, 34 + i * 46 + (i - 1) * 6, 29, 2);
    }
  });
  for(int j=0;j<3;j++){
    unsigned col=j==0?0xffbe47:j==1?0x77deed:0xf9a347;
    streetBadge[j]=A.add(256,54,[&](Paint &p){
      p.all(0x171b21);
      p.fill(col,0,0,6,54);
      for(int i=0;i<4;i++)p.fill(col,219+i*9,8,5,38);
      p.text(j==0?"CHIP   1.4 E":j==1?"V E C T O R    GT":"VANDAL    V8",F_COND,40,114,27,0xf6f3eb,186);
    });
    crewVinyl[j]=A.add(360,124,[&](Paint &p){
      const unsigned accent=j==0?0xff8e15:j==1?0x4feaff:0xff2647;
      p.poly(0x101419,{{0,2},{40,122},{360,122},{320,2}});
      p.poly(accent,{{13,10},{47,115},{139,115},{104,10}});
      p.text(j==0?"13":j==1?"02":"66",F_IMPACT,88,77,64,0x141920,80);
      p.text(j==0?"SCRAPPERS":j==1?"BLUE SHIFT":"REDLINE",F_IMPACT,49,232,82,0xfffaeb,195);
      p.text(j==0?"SALVAGE   /   HC":j==1?"FACTORY   RACING":"RUSTLINE   DRAG",F_HELV,17,221,41,accent,175);
      for(int i=0;i<14;i++) p.fill(i<6?accent:0xe9e9da,117+13*i,13,9,7);
    });
  }
  cabDoor = A.add(420, 108, [&](Paint &p) {
    constexpr unsigned ivory = 0xfff0d2, amber = 0xffb82e, coal = 0x14191c;
    p.disc(amber, 53, 54, 46);
    // A folded M inside the transit roundel.
    p.poly(coal, {{15,37},{32,76},{47,76},{51,56},{67,76},{82,76},{73,37},{60,37},
                  {65,56},{51,41},{43,41},{40,55},{32,37}});
    p.fill(coal, 30, 29, 42, 4);
    auto letter = [&](std::vector<vec2> v, unsigned col = 0xfff0d2) {
      for (auto &t : v) t.x += .095f * (t.y - 36);
      p.poly(col, v);
    };
    letter({{115,36},{115,96},{135,96},{149,68},{163,96},{183,96},{183,36},{166,36},
            {166,70},{154,48},{144,48},{132,70},{132,36}});
    letter({{191,36},{191,96},{241,96},{241,82},{209,82},{209,73},
            {236,73},{236,60},{209,60},{209,50},{241,50},{241,36}});
    letter({{247,96},{298,96},{298,81},{281,81},{281,36},{264,36},{264,81},{247,81}});
    letter({{304,36},{304,96},{347,96},{358,85},{358,67},{348,57},{361,36},
            {341,36},{329,55},{321,55},{321,36}});
    letter({{321,69},{321,82},{338,82},{341,79},{341,72},{338,69}},coal);
    letter({{365,46},{365,86},{375,96},{399,96},{409,86},{409,46},{399,36},{375,36}});
    letter({{380,53},{380,79},{383,82},{391,82},{394,79},{394,53},{391,50},{383,50}},coal);
    p.text("N E W   Y O R K     /     T A X I", F_HELV, 19, 215, 18, ivory, 199);
    for (int j=0; j<2; ++j) for (int i=0; i<10; ++i)
      if ((i+j)%2==0) p.fill(amber, 322+i*8.6f, 9+j*8.6f, 8.6f, 8.6f);
  });
  cabMedal = A.add(200, 105, [&](Paint &p) {
    auto id = [&](std::vector<vec2> v, unsigned col = 0xffedcd) {
      for (auto &t : v) t.x += .135f * (t.y - 52);
      p.poly(col, v);
    };
    id({{13,22},{13,82},{30,99},{69,99},{82,85},{82,22},{67,7},{28,7}});
    id({{34,29},{34,76},{40,81},{55,81},{61,76},{61,29},{55,24},{40,24}},0x14191c);
    id({{93,55},{93,83},{108,99},{147,99},{162,84},{162,22},{146,7},{96,7},{96,25},
        {136,25},{141,30},{141,41},{107,41}});
    id({{114,63},{114,76},{119,81},{136,81},{141,76},{141,59},{119,59}},0x14191c);
    id({{173,7},{173,99},{187,99},{187,7}},0xffb323);
  });
  for (int i = 0; i < 2; ++i)
    cabRoof[i] = A.add(270, 80, [&](Paint &p) {
      const unsigned ink = i ? 0xffe6aa : 0xe7a344, black = 0x080c10;
      p.all(black);
      // Wide-horizon stencilled TAXI. No counters smaller than a few pixels.
      p.poly(ink, {{24,70},{82,70},{82,55},{62,55},{62,10},{44,10},{44,55},{24,55}});
      p.poly(ink, {{75,10},{96,70},{121,70},{143,10},{124,10},{120,20},{97,20},{94,10}});
      p.poly(black, {{101,34},{108,55},{116,34}});
      p.poly(ink, {{144,70},{165,70},{177,51},{190,70},{210,70},{189,41},
                   {211,10},{190,10},{177,29},{164,10},{143,10},{165,41}});
      p.fill(ink,220,10,20,60);
      for (float x : {6.f,254.f}) for (int j=0; j<3; ++j)
        p.fill(i ? 0x5cffe7 : 0x443222, x, 12+j*20, 10, 15);
      for (int j=0; j<17; ++j) p.fill(black, 0, 7+4*j, 270, .8f, .20f);
    });

















  for (int i = 0; i < 3; i++)
    cabAd[i] = A.add(330, 100, [&](Paint &p) {
      if (i == 0) {
        p.all(0x8a1424);
        p.text("CLUB VELOUR", F_FUTURA, 50, 165, 62, 0xf6d88a, 310);
        p.text("THE MARQUEE / FREE ENTRY", F_COND, 26, 165, 22, 0xffffff, 310);
      } else if (i == 1) {
        p.all(0x18181c);
        p.text("THE UNDERSTUDY", F_COPPER, 40, 165, 62, 0xf2c21c, 310);
        p.text("NOW IN PREVIEWS", F_COND, 28, 165, 24, 0xffffff, 310);
      } else {
        p.all(0xf2f2ee);
        p.text("zip cola", F_FUTURA, 72, 165, 52, 0xb0141c, 310);
      }
    });
  copDoor=A.add(560,200,[&](Paint &p){
    constexpr unsigned ice=0xe6edf2, salt=0x141d2e, yellow=0xf5c245;
    p.poly(ice,{{7,162},{71,192},{136,162},{129,81},{71,11},{14,81}});
    p.poly(salt,{{17,155},{71,181},{126,155},{119,85},{71,26},{24,85}});
    p.poly(yellow,{{28,124},{71,146},{114,124},{114,111},{71,131},{28,111}});
    p.poly(ice,{{31,99},{71,119},{112,99},{109,86},{71,104},{34,86}});
    p.fill(ice,61,58,20,36);
    p.text("POLICE",F_COND,122,349,127,ice,388,0,ice,2);
    p.text("H C A    /    P A T R O L",F_HELV,32,347,40,ice,380);
    p.fill(yellow,159,70,382,5);
  });
  copRear=A.add(400,72,[&](Paint &p){
    p.text("P O L I C E",F_COND,66,200,36,0xe7ebef,398);
  });
  copRoof=A.add(260,110,[&](Paint &p){p.text("418",F_COND,119,130,55,0xdbe4ec,254);});
  regentMark=A.add(350,48,[&](Paint &p){p.text("R E G E N T",F_COPPER,45,175,24,0xffddb4,343);});
  crownMark=A.add(284,55,[&](Paint &p){
    p.text("CROWN",F_HELV,44,98,27,0xd0d5da,191);
    p.fill(0xd25a23,198,4,82,47);
    p.text("N6",F_COND,44,238,27,0xffeed9,73);
  });










  for(int i=0;i<3;i++)busDest[i]=A.add(520,74,[&](Paint &p){
    static const char *dest[]={"H12   /   CRANE ROW","H08   /   WEIR","H04 LOWMARKET"};
    p.all(0x100b09);
    p.text(dest[i],F_VCR,50,260,37,0xffab29,493);
    for(int y=1;y<74;y+=5)p.fill(0x361a0c,0,y,520,1);
  });











  busNum = A.add(330, 74, [&](Paint &p) {
    p.all(0x0f232b);
    p.text("METROLINK  /  5127",F_COND,41,165,36,0x72ffeb,312);

  });
  truckRear = A.add(300, 100, [&](Paint &p) {
    p.all(0x14181a);
    p.text("ATLAS HD",F_IMPACT,52,150,62,0xffb52c,264);
    p.text("HCA  /  FREIGHT 27",F_HELV,18,150,21,0xe1e7e8,255);

  });
  static const char *bn[] = {"REGAL", "Senator", "pico 1.6", "VESPER", "BANDIT", "TAMARACK", "Regent", "WORKHORSE"};
  static const char *bf[] = {F_COPPER, F_BRUSH, F_HELV, F_FUTURA, F_IMPACT, F_FUTURA, F_BRUSH, F_IMPACT};
  for (int i = 0; i < 8; i++) badge[i] = A.add(190, 40, [&](Paint &p) { p.text(bn[i], bf[i], i == 1 || i == 6 ? 40 : 30, 95, 20, 0xdfe3e6, 182); });
  honda[0] = A.add(420, 88, [&](Paint &p) { p.text("FATHOM", F_FUTURA, 69, 210, 44, 0xe7f5fa, 413); });






  honda[1] = A.add(260, 55, [&](Paint &p) { p.text("SH-X", F_FUTURA, 43, 130, 27, 0xe7f5fa, 253); });



  honda[2] = A.add(260, 55, [&](Paint &p) { p.text("IX", F_FUTURA, 43, 130, 27, 0xe7f5fa, 253); });



  honda[3] = A.add(300, 63, [&](Paint &p) { p.text("LARK / ARC", F_FUTURA, 49, 150, 31, 0xe7f5fa, 293); });
  honda[4] = A.add(240, 50, [&](Paint &p) { p.text("IO PHASE", F_FUTURA, 39, 120, 25, 0xe7f5fa, 233); });
  honda[5] = A.add(420, 88, [&](Paint &p) { p.text("TERN R-X", F_FUTURA, 69, 210, 44, 0xe7f5fa, 413); });



  honda[6] = A.add(200, 42, [&](Paint &p) { p.text("PHASE", F_FUTURA, 33, 100, 21, 0xe7f5fa, 193); });
  honda[7] = A.add(300, 63, [&](Paint &p) { p.text("TURBO", F_FUTURA, 49, 150, 31, 0xe7f5fa, 293); });
  carbon = A.add(144, 144, [&](Paint &p) {  // two by two twill, eight threads each way
    p.all(0x08090a);
    for (int y = 0; y < 12; y++)
      for (int x = 0; x < 12; x++) {
        const bool warp = ((x + y) & 3) < 2;
        for (int k = 0; k < 4; k++) {
          const unsigned c[2][4] = {{0x0b0c0e, 0x131518, 0x15171a, 0x0c0d0f}, {0x1f2226, 0x30343a, 0x2b2f34, 0x1a1c20}};
          if (warp)
            p.fill(c[1][k], x * 12 + k * 3, y * 12, 3, 12);
          else
            p.fill(c[0][k], x * 12, y * 12 + k * 3, 12, 3);
        }
      }
  });
  {  // the outer threads only keep the neighbours in the atlas away
    const vec4 c = carbon;
    carbon = {lerpM(c.x, c.z, 1 / 6.f), lerpM(c.y, c.w, 1 / 6.f), lerpM(c.x, c.z, 5 / 6.f), lerpM(c.y, c.w, 5 / 6.f)};
  }
}

void CarSigns::paintPack() {
  packFreight[0]=gAtlas.add(384,96,[](Paint &p){
    p.all(0x10232f);
    for(float x:{14.f,37.f,60.f})p.poly(0x60edcb,{{x,72},{x+23,24},{x+39,24},{x+16,72}});
    p.text("JETTY",F_IMPACT,62,185,46,0xf6f1e4,152);
    p.text("EXPRESS",F_COND,28,315,56,0x6fe4d2,106);
    p.fill(0x6fe4d2,269,23,94,5);
  });
  packFreight[1]=gAtlas.add(384,96,[](Paint &p){
    p.all(0x1e262b);
    p.poly(0xf7a63c,{{8,48},{45,10},{82,48},{45,86}});
    p.poly(0x21252b,{{28,59},{47,24},{59,47},{57,59},{47,65},{36,65}});
    p.text("PORT",F_IMPACT,54,151,47,0xf7a63c,119);
    p.text("FUELS",F_COND,53,291,47,0xe9e9e3,139);
  });
  packFreight[2]=gAtlas.add(384,96,[](Paint &p){
    p.all(0x1b1028);
    for(int j=0;j<4;j++)p.fill(j%2?0x71ffff:0xef538b,14+j*11,18+j*5,6,63-j*9);
    p.text("REVUE",F_IMPACT,62,154,47,0xfff2fb,178);
    p.text("AFTER",F_COND,32,311,31,0xec6fbc,103);
    p.text("HOURS",F_COND,32,311,65,0x6cebe8,103);
  });
  for(int k=VK_PEBBLE;k<VK_N;k++)pack[k-VK_PEBBLE]=gAtlas.add(224,56,[&](Paint &p){
    const unsigned color=workTruck(k)?0xffc15c:coachBus(k)?0xef83f3:k>=VK_KITE && k<=VK_CIRRUS?0xf6965a:0x7cdfcf;
    p.all(0x151b20);p.fill(0x697276,0,0,224,3);p.fill(0x536064,0,53,224,3);
    for(float x:{8.f,18.f})p.poly(color,{{x,40},{x+8,15},{x+15,15},{x+7,40}});
    p.text(VEH[k].name,F_COND,35,125,28,0xeeeeea,167);
  });
}
