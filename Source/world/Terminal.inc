  void busTerminal(const Block &b, bool nr) {
    wStreet(b, nr);
    const float R1 = 13.4f, RN = 12.2f, L2 = 6.7f, zN0 = 394.5f, zN1 = 449.5f, zS0 = 462.5f, zS1 = 520.5f, x0 = 101, x1 = 251;
    MB m = mb();
    Finish conc = S(0x8e8a82, M_STONE, .85f, 0, 1), deck = S(0x7a7874, M_ASPHALT, .9f), louv = S(0x4a4640, M_CORRUGATE, .6f),
           side = S(0x7a756c, M_STONE, .85f, 0, .8f);
    auto parapet = [&](vec3 a, vec3 c) {
      vec3 d = norm(c - a), s = vec3{-d.z, 0, d.x} * .15f;
      m.st = conc;
      vec3 u{0, .95f, 0};
      m.quad(a + s, c + s, c + s + u, a + s + u);
      m.quad(c - s, a - s, a - s + u, c - s + u);
      m.quad(a + s + u, c + s + u, c - s + u, a - s + u);
      m.quad(a - s, a + s, a + s + u, a - s + u);
      m.quad(c + s, c - s, c - s + u, c + s + u);
      if (nr) {
        float L = len(flat(c - a));
        solid(SOL_BOX, (a + c) * .5f, {L * .5f, 0, .15f}, atan2f(d.z, d.x), std::min(a.y, c.y) - .3f, std::max(a.y, c.y) + .95f, std::max(a.y, c.y) + .95f,
              SF_CONCRETE, true);
        if (fabsf(a.y - c.y) < .1f) rail({a + u, c + u}, SF_CONCRETE, "Roof Parapet");
      }
    };
    auto stalls = [&](float xa, float xb, float z, float d, float y) {
      if (nr)
        for (float x = xa; x <= xb; x += 2.7f) line(x, z, x, z + d, .1f, 0xe8e4d8, y + .02f);
    };
    auto post = [&](float x, float z, float y) {
      if (!nr) return;
      m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
      m.cyl({x, y, z}, {x, y + 6, z}, .09f, .06f, 8);
      m.st = S(0xffe0a8, M_GLOW, .5f, .3f);
      m.bbox({x - .7f, y + 5.95f, z - .16f}, {x + .7f, y + 6.05f, z + .16f});
      solid(SOL_CYL, {x, 0, z}, {.12f, 0, .12f}, 0, y, y + 6, y + 6, SF_METAL, true);
      wLamp({x, y + 5.4f, z}, {1.5f, 1.2f, .8f}, 18);
    };
    if (b.n == 41) {  // north wing: concourse below, buses in the middle, parking on top
      Poly lo = wRect(x0, x1, zN0, 444.5f), up = wRect(x0, x1, zN0, zN1);
      wMass(up, L2 - .4f, RN, louv, 0, nr, WM_PLAINTOP | WM_NOSOLID);
      m.st = side;
      m.quad({x0, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, 444.5f}, {x1, CURB + L2 - .4f, zN1}, {x0, CURB + L2 - .4f, zN1});
      padPoly(up, CURB + RN + .01f, deck, Finish(), 0);
      if (nr) {
        solidPoly(lo, 0, CURB + RN, SF_ASPHALT);
        solidBox({x0, CURB + L2 - .4f, 444}, {x1, CURB + RN, zN1}, SF_ASPHALT);
      }
      for (auto &w : wWalls(lo)) {
        MB q = wAt(w);
        q.st = side;
        q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
        bool south = w.n.z > .5f;
        if (!south) wGlass(w, 1, w.w - 1, 2, nr, 4.4f);
        if (south && nr) {
          for (int i = 0; i < 12; i++) {
            float a = 5 + i * 12.f;
            if (i % 3 == 1)
              rollGate(q, a, 0, 7, 4.6f, twGate, i);
            else {
              q.st = S(0x0c0d0e, M_PLAIN, .9f);
              q.quad({a, 0, .04f}, {a + 7, 0, .04f}, {a + 7, 4.6f, .04f}, {a, 4.6f, .04f});
              q.st = S(0xf5c518, M_METAL, .5f);
              for (float e : {a - .15f, a + 7}) q.bbox({e, 0, 0}, {e + .15f, 4.7f, .2f}, 16);
              q.bbox({a - .15f, 4.6f, 0}, {a + 7.15f, 4.8f, .2f}, 16);
              float c = a + 3.5f;
              q.st = S(0xd4d6d8, M_CARPAINT, .35f);
              q.bbox({c - 1.27f, .4f, 0}, {c + 1.27f, 3.3f, .5f}, 16);
              q.st = S(0x161c20, M_CARPAINT, .1f);
              q.bbox({c - 1.15f, 1.3f, .5f}, {c + 1.15f, 2.72f, .53f}, 16);
              q.st = S(i & 1 ? 0x1f4fae : 0xb0301c, M_CARPAINT, .4f);
              q.bbox({c - 1.27f, .9f, .5f}, {c + 1.27f, 1.18f, .52f}, 16);
              decal(q, {c - .9f, 2.84f, .52f}, {1.8f, 0, 0}, {0, .36f, 0},
                    {twBus[2].x, lerpM(twBus[2].y, twBus[2].w, .08f + (i % 5) * .175f), twBus[2].z, lerpM(twBus[2].y, twBus[2].w, .24f + (i % 5) * .175f)}, .2f);
              q.st = S(0xfff0d0, M_GLOW, .4f, .3f);
              for (float e : {-.9f, .9f}) q.bbox({c + e - .17f, .62f, .5f}, {c + e + .17f, .82f, .53f}, 16);
            }
            decal(q, {a + 8.2f, 2.4f, .06f}, {2.4f, 0, 0}, {0, 1.17f, 0}, twBus[i % 3], .07f);
          }
        }
      }
      for (auto &w : wWalls(up)) {
        if (w.n.z > .5f)
          wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + .2f, 9.6f, nr, .35f);
        else {
          wTruss(w, .5f, w.w - .5f, L2 + .2f, RN + 6.8f, 9.6f, nr);
        }
      }
      WWall n = wFace(up, {0, -1}), e = wFace(up, {1, 0});
      wBoard(e, e.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
      wBoard(n, n.w - 46, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
      wBoard(n, 18, 8.4f, 18, 9, twWide[1], .08f, nr, 1.8f);
      wBoard(n, 60, 8.4f, 18, 9, twWide[0], .08f, nr, 1.8f, 10);
      wBoard(e, 4, 8.4f, 15, 7.5f, twWide[7], .08f, nr, 1.8f);
      Poly pent = wRect(108, 150, zN0 + 3, zN0 + 17);
      wMass(pent, RN, RN + 7, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 61, nr);
      wName(wFace(pent, {0, 1}), 21, RN + 4.4f, 2, twName[2], .1f);
      parapet({x0, CURB + RN, zN1}, {172, CURB + RN, zN1});
      parapet({196, CURB + RN, zN1}, {204, CURB + RN, zN1});
      parapet({218, CURB + RN, zN1}, {x1, CURB + RN, zN1});
      parapet({x0, CURB + RN, zN0}, {x0, CURB + RN, zN1});
      parapet({x1, CURB + RN, zN0}, {x1, CURB + RN, zN1});
      parapet({x0, CURB + RN, zN0}, {x1, CURB + RN, zN0});
      stalls(156, 200, zN0 + 1.5f, 5, CURB + RN);
      stalls(216, 248, zN0 + 1.5f, 5, CURB + RN);
      stalls(110, 160, 432, 5, CURB + RN);
      post(160, 420, CURB + RN);
      post(238, 420, CURB + RN);
      post(200, 404, CURB + RN);
      post(120, 440, CURB + RN);
      wSlope({211, CURB + RN, zN1 - .1f}, {211, CURB + R1, zS0 + .1f}, 7, deck, side, SF_ASPHALT, nr, .7f);
      for (float s : {-7.f, 7.f}) parapet({211 + s, CURB + RN, zN1}, {211 + s, CURB + R1, zS0});
      m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
      for (float s : {-7.3f, 7.3f})
        for (int i = 0; i < 2; i++) wBeam(m, {211 + s, CURB + RN - (i ? .4f : 5), zN1}, {211 + s, CURB + R1 - (i ? 5.6f : .6f), zS0}, .22f, .3f);
      if (nr) {
        for (float x : {125.f, 151.f, 176.f}) parapet({x, CURB + RN, 414}, {x, CURB + RN, 424});
        ledge({222, CURB + RN, 432}, {232, CURB + RN + .45f, 433.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
        wLamp({x1 + 6, 6, 420}, {1.1f, 1.2f, 1.7f}, 24);
        wLamp({210, 6, zN0 - 4}, {1.2f, 1.2f, 1.6f}, 22);
        for (float x : {120.f, 160.f, 200.f, 240.f}) wLamp({x, 5.6f, 453}, {1.1f, 1.2f, .9f}, 16);
        m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
        for (float x = 106; x < 250; x += 12) m.bbox({x, CURB + L2 - .55f, 446.6f}, {x + 3, CURB + L2 - .45f, 446.9f});
        prop(PR_CONE, {184, CURB + RN, 440}, 0);
        prop(PR_SHELTER, {120, CURB, 446.6f}, PI);
        prop(PR_SHELTER, {166, CURB, 446.6f}, PI);
      }
      return;
    }
    // south wing: ramps at the west end, the hall at the east
    const float xh = 172;
    Poly lo = wRect(xh, x1, 467.5f, zS1), up = wRect(xh, x1, zS0, zS1), arm = wRect(x0, xh, zS0, 485);
    padPoly(up, CURB + R1 + .01f, deck, Finish(), 0);
    padPoly(arm, CURB + R1 + .01f, deck, Finish(), 0);
    Poly hall = wRect(197, x1, 467.5f, zS1);
    for (auto &w : wWalls(hall)) {
      MB q = wAt(w);
      q.st = side;
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, L2, 0}, {0, L2, 0});
      q.st = louv;
      q.quad({0, L2, 0}, {w.w, L2, 0}, {w.w, R1, 0}, {0, R1, 0});
      if (w.n.x > .5f || w.n.z > .5f) wGlass(w, 1, w.w - 1, 5, nr, 4.4f);
    }
    m.st = side;
    m.quad({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, zS0}, {x1, CURB + R1 - .9f, 467.5f}, {x0, CURB + R1 - .9f, 467.5f});
    m.quad({x0, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 467.5f}, {197, CURB + R1 - .9f, 485}, {x0, CURB + R1 - .9f, 485});
    m.quad({xh, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, 485}, {197, CURB + R1 - .9f, zS1}, {xh, CURB + R1 - .9f, zS1});
    if (nr) {
      solidPoly(hall, 0, CURB + R1, SF_ASPHALT);
      solidBox({x0, CURB + R1 - .9f, zS0}, {x1, CURB + R1, 485}, SF_ASPHALT);
      solidBox({xh, CURB + R1 - .9f, 485}, {x1, CURB + R1, zS1}, SF_ASPHALT);
    }
    for (auto &w : wWalls(wRect(x0, x1, zS0, zS1))) {
      bool west = w.n.x < -.5f, south = w.n.z > .5f;
      if (west)
        wTruss(w, .5f, w.w - 36, L2 + .2f, R1 + .2f, 9.6f, nr, .5f);
      else if (south) {
        wTruss(w, .5f, 71, 7.4f, R1 + .2f, 9.6f, nr, .5f);
        wTruss(w, 71, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
      } else if (w.n.x > .5f)
        wTruss(w, .5f, w.w - .5f, L2 + .2f, R1 + 6.8f, 9.6f, nr);
      else
        wTruss(w, .5f, w.w - .5f, L2 + .8f, R1 + .2f, 9.6f, nr, .35f);
      if (w.n.x > .5f) {
        wBoard(w, w.w * .5f - 15, L2 - 1.6f, 30, 3.8f, twName[2], .16f, nr, 1.7f);
        wBoard(w, w.w * .5f - 12, 10.5f, 24, 9.5f, twWide[0], .1f, nr, 1.8f, 13);
      }
    }
    // way up: east along the south side, round on the middle level, back west, round again and onto the roof
    const float za = 511.7f, zb = 495.4f, hw = 7.6f;
    Finish rd = S(0x74726e, M_ASPHALT, .9f);
    wSlope({x0 + .3f, CURB, za}, {x0 + 67, CURB + L2, za}, hw, rd, side, SF_ASPHALT, nr);
    m.st = side;
    m.bbox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, 6);
    padPoly(wRect(x0 + 67, 197, 485, zS1), CURB + L2 + .01f, rd, Finish(), 0);
    if (nr) solidBox({x0 + 67, 0, 485}, {197, CURB + L2, zS1}, SF_ASPHALT);
    wSlope({xh, CURB + L2, zb}, {119, CURB + R1, zb}, hw, rd, side, SF_ASPHALT, nr);
    padPoly(wRect(x0, 119, 484.9f, 503.4f), CURB + R1 + .01f, deck, Finish(), 0);
    m.st = side;
    m.quad({119, 0, 503.4f}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
    m.quad({x0, 0, 485}, {x0, 0, 503.4f}, {x0, CURB + R1, 503.4f}, {x0, CURB + R1, 485});
    m.quad({x0, 0, 467.5f}, {x0, 0, 485}, {x0, CURB + R1, 485}, {x0, CURB + R1, 467.5f});
    m.quad({197, 0, 467.5f}, {x0, 0, 467.5f}, {x0, CURB + R1, 467.5f}, {197, CURB + R1, 467.5f});
    m.quad({x0, 0, 485}, {xh, 0, 485}, {xh, CURB + R1, 485}, {x0, CURB + R1, 485});
    if (nr) {
      solidBox({x0, 0, 484.9f}, {119, CURB + R1, 503.6f}, SF_ASPHALT);
      solidBox({x0, 0, 467.5f}, {197, CURB + R1, 485}, SF_ASPHALT);
    }
    parapet({x0 + 1, CURB + .1f, zS1 - .4f}, {x0 + 67, CURB + L2, zS1 - .4f});
    parapet({x0 + 67, CURB + L2, zS1 - .4f}, {197, CURB + L2, zS1 - .4f});
    parapet({x0, CURB + R1, 503.4f}, {119, CURB + R1, 503.4f});
    parapet({x0, CURB + R1, zS0}, {x0, CURB + R1, 503.4f});
    parapet({119, CURB + R1, 503.4f}, {166, CURB + L2 + .8f, 503.4f});
    parapet({xh, CURB + R1, 485.2f}, {121, CURB + R1, 485.2f});
    parapet({xh, CURB + R1, 485.2f}, {xh, CURB + R1, zS1});
    parapet({xh, CURB + R1, zS1 - .4f}, {x1, CURB + R1, zS1 - .4f});
    parapet({x1, CURB + R1, zS0}, {x1, CURB + R1, zS1});
    parapet({x0, CURB + R1, zS0}, {178, CURB + R1, zS0});
    parapet({190, CURB + R1, zS0}, {204, CURB + R1, zS0});
    parapet({218, CURB + R1, zS0}, {x1, CURB + R1, zS0});
    Poly pent = wRect(222, 246, 496, 512);
    wMass(pent, R1, R1 + 6, S(0x7a6a58, M_BRICK, .9f, 0, .5f), 62, nr);
    wBoard(wFace(pent, {0, -1}), 1, R1 + .8f, 12, 5, twWide[4], .08f, nr, .3f);
    stalls(196, 220, 514.8f, 5, CURB + R1);
    stalls(222, 248, 470, 5, CURB + R1);
    stalls(104, 166, 464.5f, 5, CURB + R1);
    
    Finish ply = S(0xb8905c, M_PLY, .55f), wd = S(0x7c5c38, M_WOOD, .8f);
    wSlope({184, CURB + R1, 471.6f}, {184, CURB + R1 + 1.15f, zS0 - .4f}, 3.2f, ply, wd, SF_WOOD, nr, 0);
    if (!nr) return;
    m.st = S(0xf0641a, M_METAL, .5f);
    for (float s : {-1.f, 1.f}) {
      for (float z : {463.f, 467.f}) m.cyl({184 + s * 3.4f, CURB + R1, z}, {184 + s * 3.4f, CURB + R1 + 2.4f, z}, .04f, .04f, 6);
      m.cyl({184 + s * 3.4f, CURB + R1 + 2.3f, 463}, {184 + s * 3.4f, CURB + R1 + 2.3f, 467}, .04f, .04f, 6);
    }
    for (float s : {-1.f, 1.f}) sign({184 + s * 5.4f - 1, CURB + R1 + 1.1f, 463.4f}, {2, 0, 0}, {0, .97f, 0}, twWork[s > 0 ? 0 : 1], .03f, {1, 1, 1}, true);
    for (int i = 0; i < 5; i++)
      for (float s : {-1.f, 1.f}) prop(PR_CONE, {184 + s * (4.2f - i * .1f), CURB + R1, 474 + i * 3.f}, 0);
    m.st = S(0x5a5e60, M_METAL, .5f, 0, .4f);
    for (float z : {484.f, zb + 7.9f, zS1 - 1.2f})
      for (float x = 124; x < xh; x += 12) {
        if (z > 484.5f && z < 504) continue;
        m.bbox({x - .25f, CURB + L2, z - .25f}, {x + .25f, CURB + R1 - .9f, z + .25f});
      }
    sign({x0 - .1f, CURB + 4.6f, za - 4}, {0, 0, 8}, {0, 1.6f, 0}, twWork[3], .1f, {1, 1, 1}, true);
    sign({x0 - .1f, CURB + 6.4f, za - 2}, {0, 0, 4}, {0, 1.5f, 0}, twWork[2], .05f, {1, 1, 1}, true);
    m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
    m.bbox({x0 - .06f, CURB + 4.3f, za - hw - .3f}, {x0 + .3f, CURB + 8.2f, za + hw + .3f});
    for (float s : {-1.f, 1.f}) {
      m.bbox({x0 - .2f, CURB, za + s * (hw + .1f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .1f) + .25f});
      solidBox({x0 - .2f, 0, za + s * (hw + .25f) - .25f}, {x0 + .3f, CURB + 8, za + s * (hw + .25f) + .25f}, SF_METAL);
    }
    solidBox({x0 - .1f, CURB + 4.3f, za - hw}, {x0 + .3f, CURB + 8.2f, za + hw}, SF_METAL);
    post(210, 480, CURB + R1);
    post(180, 508, CURB + R1);
    post(140, 473, CURB + R1);
    post(110, 494, CURB + R1);
    for (vec3 q : {vec3{186, L2 + 5, 500}, vec3{130, 6, 512}, vec3{x1 + 6, 6, 492}, vec3{84, 6.5f, 507}, vec3{100, 6, 511.7f}})
      wLamp(q, {1.8f, 1.7f, 1.4f}, 22);
    m.st = S(0xf4fff0, M_GLOW, .5f, .25f);
    for (float z = 488; z < 518; z += 6) m.bbox({180, CURB + R1 - 1.02f, z}, {190, CURB + R1 - .92f, z + .3f});
    ledge({226, CURB + R1, 488}, {238, CURB + R1 + .45f, 489.2f}, conc, SF_CONCRETE, "Roof Ledge", conc, false);
    pipeRail({200, CURB + R1 + .42f, 488}, {212, CURB + R1 + .42f, 488}, .036f, S(0xf2c21a, M_METAL, .35f), "Roof Bar", 3, true);
    for (int i = 0; i < 4; i++)
      if (i != 2) wCoach({205.f + i * 4.4f, CURB + R1, 510.6f}, i == 3 ? PI / 2 : -PI / 2, i & 1 ? 0x1f4fae : 0xb0301c);
    prop(PR_GARBAGE, {x1 - 2, CURB + R1, 466}, 1);
  }
  
  void wLion(vec3 p, float yaw, Finish f) {  // couchant, head up, paws out in front
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = f;
    auto rg = [&](float x, float y, float h, float w) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, f.col, f.mat, f.rough}; };
    Ring body[] = {rg(-1.72f, .50f, .22f, .26f), rg(-1.5f, .56f, .50f, .56f), rg(-1.05f, .60f, .58f, .64f), rg(-.5f, .58f, .50f, .52f),
                   rg(0, .62f, .52f, .50f),      rg(.5f, .74f, .66f, .54f),   rg(.95f, .86f, .78f, .52f),   rg(1.25f, .86f, .62f, .40f)};
    m.loft(body, 8, 14);
    m.ball({.94f, 1.52f, 0}, {.46f, .56f, .50f}, 14, 9);
    m.ball({1.0f, 1.08f, 0}, {.42f, .60f, .42f}, 12, 9);
    m.ball({1.34f, 1.72f, 0}, {.38f, .36f, .33f}, 14, 9);
    m.roundBox({1.66f, 1.61f, 0}, {.21f, .13f, .17f}, .09f);
    m.ball({1.58f, 1.44f, 0}, {.22f, .10f, .15f}, 10, 6);
    m.ball({1.46f, 1.92f, 0}, {.20f, .10f, .24f}, 10, 6);
    m.st = S(f.col * .62f, f.mat, .8f);
    m.ball({1.86f, 1.68f, 0}, {.05f, .05f, .08f}, 7, 5);
    for (float s : {-1.f, 1.f}) m.ball({1.62f, 1.80f, s * .15f}, {.05f, .035f, .05f}, 6, 4);
    m.box({1.72f, 1.49f, 0}, {.10f, .010f, .14f});
    m.st = f;
    for (int k = 0; k < 3; k++)
      for (int i = 0; i < 16; i++) {
        float a = TAU * (i + k * .5f) / 16;
        vec3 n{0, sinf(a), cosf(a)}, c{1.24f - k * .22f, 1.62f - k * .05f, 0};
        float r = .52f + k * .10f + (n.y < -.3f ? .16f : 0);
        m.cyl(c + n * .24f, c + n * r + vec3{-.12f, -.10f * (1 + fabsf(n.z)), 0}, .15f, .06f, 6);
      }
    for (int i = 0; i < 9; i++) {
      float z = (i % 3 - 1) * .2f, y = 1.12f - (i / 3) * .2f;
      m.cyl({1.24f, y + .1f, z}, {1.36f, y - .22f, z * 1.1f}, .15f, .05f, 6);
    }
    for (float s : {-1.f, 1.f}) {
      m.ball({1.24f, 2.03f, s * .28f}, {.06f, .10f, .10f}, 8, 6);
      m.cyl({.75f, .34f, s * .37f}, {2.0f, .17f, s * .40f}, .23f, .15f, 10);
      m.ball({2.1f, .15f, s * .40f}, {.26f, .15f, .19f}, 10, 6);
      for (float q : {-.09f, 0.f, .09f}) m.cyl({2.2f, .12f, s * .40f + q}, {2.38f, .07f, s * .40f + q}, .055f, .04f, 6);
      m.ball({-1.05f, .44f, s * .56f}, {.56f, .42f, .22f}, 12, 8);
      m.cyl({-1.0f, .16f, s * .74f}, {-.25f, .13f, s * .78f}, .15f, .12f, 8);
      m.ball({-.16f, .12f, s * .78f}, {.20f, .12f, .15f}, 8, 5);
    }
    vec3 t[] = {{-1.68f, .45f, .1f}, {-1.95f, .2f, .5f}, {-1.5f, .11f, .98f}, {-.75f, .11f, 1.06f}};
    for (int i = 0; i < 3; i++) m.cyl(t[i], t[i + 1], .08f, .07f, 7, false);
    m.ball(t[3], {.2f, .10f, .11f}, 8, 5);
  }
  static void wChair(MB &m, vec3 p, float yaw) {  // folding green bistro chair
    mat4 X = m.X;
    m.X = X * mAt(p, yaw);
    m.st = S(0x1f4a34, M_METAL, .5f, 0, .2f);
    for (int i = 0; i < 4; i++) m.box({-.17f + i * .11f, .45f, 0}, {.04f, .012f, .2f});
    for (float y : {.66f, .80f}) m.box({-.24f, y, 0}, {.012f, .045f, .2f});
    for (float s : {-.2f, .2f}) {
      m.quad({-.26f, .88f, s - .013f}, {-.26f, .88f, s + .013f}, {.2f, 0, s + .013f}, {.2f, 0, s - .013f});
      m.quad({.2f, 0, s - .013f}, {.2f, 0, s + .013f}, {-.26f, .88f, s + .013f}, {-.26f, .88f, s - .013f});
      m.quad({.18f, .46f, s - .013f}, {.18f, .46f, s + .013f}, {-.22f, 0, s + .013f}, {-.22f, 0, s - .013f});
      m.quad({-.22f, 0, s - .013f}, {-.22f, 0, s + .013f}, {.18f, .46f, s + .013f}, {.18f, .46f, s - .013f});
    }
    m.X = X;
  }
  void wTable(float x, float z, float y, int seed, bool open) {  // round table, three or four chairs, sometimes an umbrella
    MB m = mb();
    Rng r(seed);
    m.st = S(0x1f4a34, M_METAL, .5f, 0, .2f);
    m.cyl({x, y + .70f, z}, {x, y + .73f, z}, .42f, .42f, 14);
    m.cyl({x, y, z}, {x, y + .7f, z}, .03f, .03f, 6, false);
    m.cyl({x, y, z}, {x, y + .03f, z}, .24f, .24f, 10);
    solid(SOL_CYL, {x, 0, z}, {.42f, 0, .42f}, 0, y, y + .73f, y + .73f, SF_METAL, true);
    int n = 3 + r.i(2);
    float a0 = r.r(0, 6);
    for (int i = 0; i < n; i++) {
      float a = a0 + TAU * i / n;
      wChair(m, {x + cosf(a) * .82f, y, z + sinf(a) * .82f}, a + PI + r.r(-.4f, .4f));
    }
    if (!open) return;
    static const unsigned c[] = {0x1f6a3a, 0xd8d0b8, 0xb8302a};
    m.st = S(0xc8b894, M_WOOD, .6f);
    m.cyl({x, y + .7f, z}, {x, y + 2.6f, z}, .025f, .025f, 6, false);
    m.st = S(c[r.i(3)], M_CLOTH, .9f);
    m.cyl({x, y + 2.15f, z}, {x, y + 2.6f, z}, 1.35f, .03f, 8, false);
    m.cyl({x, y + 2.6f, z}, {x, y + 2.14f, z}, .02f, 1.33f, 8, false);
  }
  void wKiosk(float x, float z, float y, int k) {  // little pavilion with a copper roof
    MB m = mb();
    m.X = mTrans({x, y, z});
    m.st = S(0x24503c, M_WOOD, .6f);
    m.bbox({-1.7f, 0, -1.7f}, {1.7f, 2.7f, 1.7f}, 4);
    m.st = S(0x6a9a84, M_METAL, .6f, 0, .2f);
    for (int i = 0; i < 4; i++) {
      float a = i * PI / 2;
      vec3 d{cosf(a), 0, sinf(a)}, s{-d.z, 0, d.x};
      m.quad(d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0}, d * .5f - s * .5f + vec3{0, 3.7f, 0},
             d * .5f + s * .5f + vec3{0, 3.7f, 0});
      m.quad(d * 2.15f - s * 2.15f + vec3{0, 2.45f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0},
             d * 2.15f + s * 2.15f + vec3{0, 2.45f, 0});
      m.quad(d * 2.15f + s * 2.15f + vec3{0, 2.45f, 0}, d * 2.15f + s * 2.15f + vec3{0, 2.6f, 0}, d * 2.15f - s * 2.15f + vec3{0, 2.6f, 0},
             d * 2.15f - s * 2.15f + vec3{0, 2.45f, 0});
    }
    m.ball({0, 3.85f, 0}, {.3f, .42f, .3f}, 8, 6);
    m.X = mat4();
    for (int i = 0; i < 4; i++) {
      float a = i * PI / 2;
      vec3 n{cosf(a), 0, sinf(a)}, r = cross(vec3{0, 1, 0}, n), o = vec3{x, y, z} + n * 1.72f;
      m.st = S(0xffe8b8, M_GLOW, .5f, .07f);
      m.quad(o - r * 1.3f + vec3{0, 1.05f, 0}, o + r * 1.3f + vec3{0, 1.05f, 0}, o + r * 1.3f + vec3{0, 2.05f, 0}, o - r * 1.3f + vec3{0, 2.05f, 0});
      m.st = S(0xb0a890, M_WOOD, .6f);
      m.box(o + n * .12f + vec3{0, 1.02f, 0}, {fabsf(r.x) * 1.4f + .13f, .03f, fabsf(r.z) * 1.4f + .13f});
      decal(m, o - r * 1.4f + n * .02f + vec3{0, 2.1f, 0}, r * 2.8f, {0, .42f, 0}, tShop[(k * 5 + 1) % (int)tShop.size()], .06f);
    }
    solidBox({x - 1.7f, 0, z - 1.7f}, {x + 1.7f, y + 2.7f, z + 1.7f}, SF_WOOD);
    wLamp({x, y + 2.3f, z + 2.6f}, {1.2f, .95f, .6f}, 9);
  }
  void wCarousel(float x, float z, float y) {
    MB m = mb();
    m.X = mTrans({x, y, z});
    m.st = S(0x7a5030, M_WOOD, .6f);
    m.cyl({0, 0, 0}, {0, .28f, 0}, 5, 5, 28);
    m.st = S(0xe8dcc0, M_PLAIN, .5f);
    m.cyl({0, .28f, 0}, {0, 4, 0}, 1.1f, 1.1f, 12);
    m.st = S(0xd8b050, M_METAL, .3f, 0, .8f);
    m.cyl({0, 3.55f, 0}, {0, 4, 0}, 5.25f, 5.25f, 28);
    for (int i = 0; i < 14; i++) {
      float a = TAU * i / 14, b = TAU * (i + 1) / 14;
      m.st = S(i & 1 ? 0xf4ecd8 : 0xb8283a, M_CLOTH, .8f);
      m.quad({cosf(b) * 5.4f, 3.95f, sinf(b) * 5.4f}, {cosf(a) * 5.4f, 3.95f, sinf(a) * 5.4f}, {cosf(a) * .3f, 6, sinf(a) * .3f},
             {cosf(b) * .3f, 6, sinf(b) * .3f});
      m.st = S(0xffe0a0, M_GLOW, .5f, .2f);
      m.box({cosf(a) * 5.28f, 3.78f, sinf(a) * 5.28f}, {.07f, .07f, .07f});
    }
    static const unsigned hc[] = {0xf4f0e8, 0x6a4630, 0xd8c8a8, 0x3a2a22, 0xb88858};
    for (int i = 0; i < 12; i++) {
      float a = TAU * i / 12, r = i & 1 ? 2.7f : 4.1f, h = .95f + .28f * sinf(i * 2.4f);
      vec3 c{cosf(a) * r, h + .28f, sinf(a) * r};
      m.st = S(0xd8b050, M_METAL, .3f, 0, .9f);
      m.cyl({c.x, .28f, c.z}, {c.x, 3.6f, c.z}, .025f, .025f, 6, false);
      mat4 X = m.X;
      m.X = X * mAt(c, a + PI / 2);
      m.st = S(hc[i % 5], M_PLAIN, .45f);
      m.ball({0, 0, 0}, {.48f, .22f, .18f}, 10, 7);
      m.cyl({.32f, .1f, 0}, {.56f, .5f, 0}, .13f, .10f, 7);
      m.ball({.68f, .5f, 0}, {.19f, .11f, .09f}, 8, 6);
      for (float s : {-.09f, .09f}) {
        m.cyl({.32f, -.1f, s}, {.56f, -.34f, s}, .05f, .04f, 5);
        m.cyl({.56f, -.34f, s}, {.44f, -.58f, s}, .04f, .035f, 5);
        m.cyl({-.34f, -.1f, s}, {-.5f, -.36f, s}, .06f, .04f, 5);
        m.cyl({-.5f, -.36f, s}, {-.62f, -.6f, s}, .04f, .035f, 5);
      }
      m.st = S(i & 1 ? 0x2a4a9a : 0xb8283a, M_CLOTH, .7f);
      m.box({-.02f, .2f, 0}, {.19f, .05f, .16f});
      m.st = S(0x2a1c14, M_PLAIN, .8f);
      m.cyl({-.46f, .08f, 0}, {-.68f, -.26f, 0}, .05f, .02f, 5);
      m.box({.4f, .42f, 0}, {.05f, .2f, .03f});
      m.X = X;
    }
    solid(SOL_CYL, {x, 0, z}, {5, 0, 5}, 0, 0, y + .28f, y + .28f, SF_WOOD);
    solid(SOL_CYL, {x, 0, z}, {1.1f, 0, 1.1f}, 0, 0, y + 4, y + 4, SF_WOOD);
    solid(SOL_CYL, {x, 0, z}, {5.3f, 0, 5.3f}, 0, y + 3.5f, y + 5, y + 5, SF_WOOD, true);
    wLamp({x, y + 3.2f, z + 2.4f}, {1.7f, 1.2f, .7f}, 13);
  }
