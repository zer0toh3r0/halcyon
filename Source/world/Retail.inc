  // ---- the department store that fills a whole block, and the little square in front of it ----
  void herald(const Block &b, bool nr) {
    wStreet(b, nr);
    Poly p = wLine(b.pad[0]);
    float xm = 512;
    Finish brick = wStyle(7, 0x8c6450), lime = wStyle(1, 0xc4bcaa);
    Poly corner = wCut(p, 588, 640, b.z1 - 20, b.z1), front = wCut(p, xm, 640, 0, 2000), back = wCut(p, 400, xm, 0, 2000);
    Poly f1 = wCut(front, 0, 587.6f, 0, 2000), f2 = wCut(front, 587.6f, 640, 0, b.z1 - 20.4f);
    wMass(f1, 0, 51, brick, 31, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
    wMass(f2, 0, 51, brick, 32, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
    wMass(back, 0, 71.4f, lime, 33, nr, WM_CORNICE | WM_PIERS, 0xd0c0a0);
    wMass(wIn(back, 7), 71.4f, 92, lime, 34, nr, WM_CORNICE, 0xd0c0a0);
    wRoof(wIn(back, 9), 92, 35, nr);
    wRoof(f1, 51, 36, nr, true);
    // the hold-out: a five-storey corner nobody would sell, wrapped in a picture of a shopping bag
    wMass(corner, nr ? 4.3f : 0, 19, S(0x745044, M_BRICK, .9f, 0, .5f), 37, nr, WM_NOSOLID);
    if (nr) solidPoly(corner, 0, CURB + 19, SF_CONCRETE);  // the shops below bring their own fronts and rooms
    for (auto &w : wWalls(corner))
      if (w.n.x > .5f || w.n.z > .5f) {
        wShops(w, 0, w.w, w.n.x > .5f ? 15 : 2, nr, w.n.x > .5f ? 1 : 2);
        wBoard(w, .5f, 5, w.w - 1, 15.5f, twBag, .06f, nr, .4f);
      }
    Finish stone = S(0xc4b490, M_STONE, .8f, 0, .8f);
    int k = 0;
    for (Poly *q : {&f1, &f2, &back})
      for (auto &w : wWalls(*q)) {
        bool inner = fabsf(w.n.x) > .9f && fabsf(w.o.x - xm) < 1;
        if (inner || (fabsf(w.o.x - 587.6f) < .6f && fabsf(w.n.x) > .9f && w.o.z > b.z1 - 21 - w.w)) continue;
        if (w.n.z > .5f && w.o.z < b.z1 - 12) continue;
        MB m = wAt(w);
        m.st = stone;
        m.quad({0, 0, .05f}, {w.w, 0, .05f}, {w.w, 8.4f, .05f}, {0, 8.4f, .05f});
        wBelt(w, 8.4f, .8f, .5f, stone);
        wBelt(w, 15.3f, .4f, .3f, stone);
        int n = std::max(1, (int)roundf(w.w / 7.6f));
        for (int i = 0; i < n; i++) {  // show windows under awnings
          float a = w.w * i / n + .7f, c = w.w * (i + 1) / n - .7f;
          decal(m, {a, .7f, .08f}, {c - a, 0, 0}, {0, 3.1f, 0}, twWin[(i + k) & 3], .09f);
          m.st = S(0x7a1218, M_CLOTH, .9f);
          m.quad({a - .2f, 3.9f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {c + .2f, 5.1f, .06f}, {a - .2f, 5.1f, .06f});
          m.quad({a - .2f, 3.6f, 1.7f}, {c + .2f, 3.6f, 1.7f}, {c + .2f, 3.9f, 1.7f}, {a - .2f, 3.9f, 1.7f});
          if (!nr) continue;
          m.st = S(0x2a2420, M_STONE, .4f, 0, 1);
          m.bbox({a - .7f, 0, 0}, {c + .7f, .6f, .2f}, 16);
          m.st = S(0xb08a40, M_METAL, .3f, 0, .85f);
          for (float q : {a, (a + c) * .5f, c}) m.bbox({q - .05f, .6f, 0}, {q + .05f, 3.85f, .16f}, 16);
          m.bbox({a, 3.8f, 0}, {c, 3.95f, .16f}, 16);
          m.st = stone;
          m.bbox({a - .7f, .6f, 0}, {a - .1f, 8.4f, .3f}, 16);
          m.st = S(0xffffff, M_WINDOW, .1f);
          m.quadUV({a + .3f, 5.6f, .09f}, {c - .3f, 5.6f, .09f}, {c - .3f, 7.8f, .09f}, {a + .3f, 7.8f, .09f},
                   {(float)k * 9 + i * 6.2f, 5.6f, (float)k * 9 + i * 6.2f + c - a, 7.8f});
        }
        k++;
      }
    // grand entrance and the signs
    WWall e = wFace(f2, {1, 0});
    {
      MB m = wAt(e);
      float c = e.w * .5f;
      m.st = stone;
      m.bbox({c - 7, 0, 0}, {c + 7, 17, .7f}, 16);
      m.st = S(0xffe0a8, M_GLOW, .5f, .05f);
      m.quad({c - 4.8f, .1f, .74f}, {c + 4.8f, .1f, .74f}, {c + 4.8f, 5.5f, .74f}, {c - 4.8f, 5.5f, .74f});
      decal(m, {c - 4.6f, 0, .78f}, {9.2f, 0, 0}, {0, 4, 0}, twDoor[0], .08f);
      wBoard(e, c - 11, 5.8f, 22, 2.8f, twName[0], .14f, nr, 1.1f);
      if (nr) {
        for (float s : {-1.f, 1.f}) {
          wColumn(m, {c + s * 5.6f, 0, 1.4f}, .55f, 9, S(0xd4c6a4, M_STONE, .7f, 0, .6f));
          solid(SOL_CYL, wPt(e, c + s * 5.6f, 0, 1.4f), {.6f, 0, .6f}, 0, 0, 9, 9, SF_CONCRETE);
        }
        m.st = stone;
        m.bbox({c - 7, 9, 0}, {c + 7, 10.4f, 2.2f}, 16);
        decal(m, {c - 2, 11.4f, .74f}, {4, 0, 0}, {0, 4, 0}, twClock, .06f);
        wLamp(wPt(e, c, 5, 4), {1.8f, 1.4f, .9f}, 18);
      }
      for (int i = 0; i < 6; i++) {
        float x = e.w * (.06f + i * .176f);
        MB q = wAt(e);
        if (nr) {
          q.st = S(0xd8b050, M_METAL, .3f, 0, .8f);
          q.cyl({x, 27.6f, 0}, {x, 27.6f, 3.1f}, .06f, .05f, 6);
          q.ball({x, 27.6f, 3.15f}, {.12f, .12f, .12f}, 7, 5);
        }
        for (float s : {-1.f, 1.f}) decal(q, {x + s * .01f, 17.2f, s < 0 ? .35f : 2.95f}, {0, 0, s < 0 ? 2.6f : -2.6f}, {0, 10.2f, 0}, twFlag);
      }
    }
    WWall s = wFace(f1, {0, 1}), n = wFace(f1, {0, -1});
    wBoard(s, s.w * .5f - 26, 54, 52, 6.6f, twName[0], .16f, nr, .5f);
    wBoard(e, e.w * .5f - 15, 53.5f, 30, 3.9f, twName[5], .16f, nr, .5f);
    wBoard(n, n.w * .5f - 20, 54, 40, 5.1f, twName[5], .14f, nr, .5f);
    {
      MB m = wAt(s);
      decal(m, {s.w * .5f - 34, 46.3f, .3f}, {68, 0, 0}, {0, 2, 0}, twCarve[2]);
    }
    WWall bw = wFace(wIn(back, 7), {1, 0});
    wName(bw, bw.w * .5f, 80, 4.6f, twName[0], .15f);
    if (!nr) return;
    for (float q : {.2f, .5f, .8f}) {
      wLamp(wPt(s, s.w * q, 4, 3), {1.3f, 1, .65f}, 15);
      wLamp(wPt(n, n.w * q, 4, 3), {1.3f, 1, .65f}, 15);
    }
    manhole(530, 984, true);
    
    MB m = mb();
    Finish gr = S(0x6a5c54, M_STONE, .5f, 0, 1), cap = S(0x82746a, M_STONE, .35f, 0, 1), bz = S(0x4a5a48, M_METAL, .5f, 0, .5f);
    vec3 c{603.4f, CURB, 858};
    m.st = gr;
    m.bbox({c.x - 1.6f, CURB, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, 4);
    m.bbox({c.x - 1.1f, CURB + .5f, c.z - .9f}, {c.x + 1.1f, CURB + 4.6f, c.z + .9f}, 4);
    m.st = cap;
    m.bbox({c.x - 1.3f, CURB + 4.6f, c.z - 1.1f}, {c.x + 1.3f, CURB + 5, c.z + 1.1f});
    for (float q : {-1.f, 1.f}) decal(m, {c.x - q * .85f, CURB + 2.5f, c.z + q * .92f}, {q * 1.7f, 0, 0}, {0, 1.7f, 0}, twClock, .06f);
    m.st = bz;
    lathe(m, {c.x, CURB + 5.2f, c.z}, {0, 1, 0}, {{.62f, 0}, {.55f, .15f}, {.42f, .6f}, {.3f, .95f}, {.05f, 1.05f}}, 14);
    wFigure(m, {c.x - .95f, CURB + 5, c.z}, 0, 1.7f, bz, 1);
    wFigure(m, {c.x + .95f, CURB + 5, c.z}, PI, 1.7f, bz, 1);
    m.X = mat4();
    m.st = gr;
    m.bbox({c.x - .35f, CURB + 6.4f, c.z - .35f}, {c.x + .35f, CURB + 6.7f, c.z + .35f});
    wFigure(m, {c.x, CURB + 6.7f, c.z}, PI / 2, 2.4f, bz);
    solidBox({c.x - 1.6f, 0, c.z - 1.6f}, {c.x + 1.6f, CURB + .5f, c.z + 1.6f}, SF_CONCRETE);
    solidBox({c.x - 1.2f, 0, c.z - 1}, {c.x + 1.2f, CURB + 5, c.z + 1}, SF_CONCRETE);
    std::vector<vec3> r;
    for (vec2 q : {vec2{-1, -1}, vec2{1, -1}, vec2{1, 1}, vec2{-1, 1}}) r.push_back({c.x + q.x * 1.6f, CURB + .505f, c.z + q.y * 1.6f});
    rail(r, SF_CONCRETE, "Clock Ledge", true);
    ledge({602.6f, CURB, 866}, {603.6f, CURB + .45f, 876}, gr, SF_CONCRETE, "Herald Ledge", cap);
    bench(605.6f, 870, PI / 2);
    prop(PR_TREE_A, {602.6f, CURB, 847});
    prop(PR_TREE_B, {604.6f, CURB, 880});
    wLamp({603, 5, 860}, {1.1f, .95f, .7f}, 12);
  }

  // ---- the round arena behind its office slab ----
  void wOvalSolid(float x, float z, float a, float b, float y0, float y1) {
    const int N = 10;
    for (int i = 0; i < N; i++) {
      float t0 = PI * i / N, t1 = PI * (i + 1) / N, xa = x - cosf(t0) * a, xb = x - cosf(t1) * a, za = std::max(.4f, sinf(t0) * b),
            zb = std::max(.4f, sinf(t1) * b);
      solidPoly({{xa, z - za}, {xb, z - zb}, {xb, z + zb}, {xa, z + za}}, y0, y1, SF_CONCRETE);
    }
  }
  void arena(const Block &b, bool nr) {
    wStreet(b, nr);
    const float x = 327, z = 1027.5f, A = 44, B = 27.5f, H = 27;
    int seg = nr ? 64 : 32;
    Finish pan = S(0xc6b08c, M_STONE, .85f, 0, .7f), rib = S(0xd2be9c, M_STONE, .8f, 0, .4f);
    MB m = mb();
    auto ring = [&](float a, float bb, float y0, float y1, Finish f, float a2 = -1, float b2 = -1) {
      m.st = f;
      if (a2 < 0) {
        a2 = a;
        b2 = bb;
      }
      patch(m, seg, 1,
            [&](float u, float v) {
              float t = -u * TAU;
              return vec3{x + cosf(t) * lerpM(a, a2, v), CURB + lerpM(y0, y1, v), z + sinf(t) * lerpM(bb, b2, v)};
            },
            {0, y0, (A + B) * PI, y1});
    };
    ring(A - 4, B - 4, 0, 6.5f, S(0x3a2a1c, M_CURTAIN, .1f, 0, 1 / 8.f));
    ring(A, B, 6.5f, 8.2f, S(0x5a5048, M_STONE, .6f, 0, 1), A + .5f, B + .5f);
    ring(A + .5f, B + .5f, 8.2f, 22.5f, pan);
    ring(A + .9f, B + .9f, 22.5f, 24.3f, S(0x4a3a2c, M_METAL, .5f, 0, .3f));
    ring(A + .5f, B + .5f, 24.3f, H, pan);
    m.st = S(0x8a8478, M_ROOF, .9f);
    patch(m, seg, 2, [&](float u, float v) {
      float t = -u * TAU, r = 1 - v;
      return vec3{x + cosf(t) * (A + .5f) * r, CURB + H - 3.4f * (1 - r * r), z + sinf(t) * (B + .5f) * r};
    });
    m.st = S(0x8a7a64, M_STONE, .8f, 0, 1);
    patch(m, seg, 1, [&](float u, float v) {
      float t = u * TAU, r = lerpM(1, .905f, v);
      return vec3{x + cosf(t) * A * r, CURB + 6.5f, z + sinf(t) * B * (r - .05f * v)};
    });
    if (nr) {
      wOvalSolid(x, z, A - 4, B - 4, 0, CURB + 6.5f);
      wOvalSolid(x, z, A, B, CURB + 6.5f, CURB + H);
      m.st = rib;
      for (int i = 0; i < 56; i++) {
        float t = TAU * i / 56;
        vec3 d = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), s{-d.z * .3f, 0, d.x * .3f}, o{x + cosf(t) * (A + .45f), CURB, z + sinf(t) * (B + .45f)};
        vec3 y0{0, 8.2f, 0}, y1{0, H + .4f, 0}, q = o + d * .55f;
        m.quad(q + s + y0, q - s + y0, q - s + y1, q + s + y1);
        m.quad(o + s + y0, q + s + y0, q + s + y1, o + s + y1);
        m.quad(q - s + y0, o - s + y0, o - s + y1, q - s + y1);
        m.quad(q + s + y1, q - s + y1, o - s + y1, o + s + y1);
      }
      for (int i = 0; i < 28; i++) {
        float t = TAU * (i + .5f) / 28;
        vec3 c{x + cosf(t) * (A - 1.4f), CURB, z + sinf(t) * (B - 1.4f)};
        m.st = S(0xa89a80, M_STONE, .8f, 0, .5f);
        m.cyl(c, c + vec3{0, 6.5f, 0}, .42f, .42f, 10, false);
        solid(SOL_CYL, c, {.45f, 0, .45f}, 0, 0, CURB + 6.5f, CURB + 6.5f, SF_CONCRETE);
        if (i % 2 == 0) {
          m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
          vec3 l{x + cosf(t + .11f) * (A - 2.6f), CURB + 6.42f, z + sinf(t + .11f) * (B - 2.6f)};
          m.box(l, {.5f, .04f, .5f});
        }
      }
    }
    // screens on the drum toward both avenues, the marquee and the slab
    auto screen = [&](float t, float w, float y, float h, int ch, vec4 *uv) {
      vec3 n = norm(vec3{cosf(t) / A, 0, sinf(t) / B}), o{x + cosf(t) * (A + 1.2f), CURB, z + sinf(t) * (B + 1.2f)}, r = cross(vec3{0, 1, 0}, n);
      wBoard(wSide({o.x - r.x * w * .5f, o.z - r.z * w * .5f}, {o.x + r.x * w * .5f, o.z + r.z * w * .5f}), 0, y, w, h, uv ? *uv : twWide[0], .16f, nr, .9f,
             uv ? -1 : ch);
    };
    screen(0, 20, 13, 9, 4, nullptr);
    screen(PI, 20, 12, 9.5f, 8, nullptr);
    vec4 g = twName[1];
    screen(0, 22, 9.4f, 2.9f, 0, &g);
    screen(PI, 22, 8.6f, 2.9f, 0, &g);
    screen(PI * .5f, 26, 12, 3.4f, 0, &g);
    screen(-PI * .5f, 26, 12, 3.4f, 0, &g);
    vec4 t10 = twTall[10];
    screen(PI * .36f, 6.5f, 9, 13, 0, &t10);
    screen(-PI * .64f, 6.5f, 9, 13, 0, &t10);
    screen(PI * .64f, 6.5f, 9, 13, 0, &t10);
    screen(-PI * .36f, 6.5f, 9, 13, 0, &t10);
    Poly slab_ = wRect(400, 426, b.z0 + WALK_ST, b.z1 - WALK_ST);
    wMass(slab_, 6.8f, 126, wStyle(11, 0x5a4a3a), 51, nr, WM_PIERS);
    wMass(wRect(400, 426, b.z0 + 5.5f, b.z1 - 5.5f), 126, 131, S(0x3a342c, M_METAL, .5f), 52, nr, WM_PLAINTOP);
    Poly lob = wIn(slab_, 3);
    for (auto &w : wWalls(lob)) wGlass(w, 0, w.w, 5, nr, 6.8f, 0x4a4038, true);
    if (nr) {
      solidPoly(lob, 0, CURB + 7, SF_CONCRETE);
      for (auto &w : wWalls(slab_))
        for (int i = 0; i < 6; i++) {
          vec3 c = wPt(w, w.w * i / 6 + .5f, 0, -.5f);
          m.st = S(0xc8b898, M_STONE, .6f, 0, 1);
          m.bbox({c.x - .5f, CURB, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f});
          solidBox({c.x - .5f, 0, c.z - .5f}, {c.x + .5f, CURB + 6.8f, c.z + .5f}, SF_CONCRETE);
        }
    }
    m.st = S(0xd8d0c0, M_PLAIN, .8f, .05f);
    m.quad({400, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z0 + 5.5f}, {426, CURB + 6.79f, b.z1 - 5.5f}, {400, CURB + 6.79f, b.z1 - 5.5f});
    WWall av = wFace(slab_, {1, 0});
    wBoard(av, av.w * .5f - 13, 7.4f, 26, 3.4f, twName[1], .16f, nr, 2.2f);
    wBoard(av, av.w * .5f - 10, 11.4f, 20, 11, twWide[0], .2f, nr, 1.6f, 6);
    if (!nr) return;
    // the plaza between them: a terrace with stairs, ledges and bars, and a covered way at first-floor height
    const float T = CURB + .96f;
    Finish gt = S(0x9a9288, M_STONE, .7f, 0, 1), dk = S(0x55504c, M_STONE, .5f, 0, 1), dc = S(0x6a6560, M_STONE, .35f, 0, 1),
           ch = S(0xb8bcc0, M_METAL, .3f, 0, .9f);
    padPoly(wRect(368, 399.5f, b.z0 + 6, b.z1 - 6), CURB + .012f, S(0x8a8478, M_PAVER, .85f), Finish(), 0);
    slab({376, 0, 1016}, {394, T, 1039}, gt, SF_CONCRETE);
    padPoly(wRect(376, 394, 1016, 1039), T + .008f, S(0x86807a, M_PAVER, .85f), Finish(), 0);
    wSteps({385, CURB, 1041.1f}, -PI / 2, 6, .16f, .35f, 5, gt);
    wSteps({385, CURB, 1013.9f}, PI / 2, 6, .16f, .35f, 5, gt);
    for (float s : {-1.f, 1.f}) {
      float zf = 1027.5f + s * 13.9f, zh = 1027.5f + s * 11.3f;
      for (float q : {379.6f, 390.4f}) wHubba({q, CURB, zf}, {q, T, zh}, .3f, .42f, dk);
      rail({{385, T + .8f, zh - s * .3f}, {385, T + .8f, 1027.5f + s * 11.5f}, {385, CURB + .78f, zf}}, SF_METAL, "Garden Handrail");
      m.st = ch;
      m.cyl({385, T + .77f, zh - s * .3f}, {385, T + .77f, 1027.5f + s * 11.5f}, .035f, .035f, 8);
      m.cyl({385, T + .77f, 1027.5f + s * 11.5f}, {385, CURB + .75f, zf}, .035f, .035f, 8);
      m.cyl({385, T, zh - s * .2f}, {385, T + .77f, zh - s * .2f}, .03f, .03f, 6, false);
      m.cyl({385, CURB, zf - s * .1f}, {385, CURB + .75f, zf - s * .1f}, .03f, .03f, 6, false);
    }
    wSlope({370.5f, CURB, 1027.5f}, {376, T, 1027.5f}, 5, S(0x9a9288, M_SIDEWALK, .9f), gt, SF_CONCRETE, nr);
    ledge({378, T, 1021}, {379, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
    ledge({391, T, 1021}, {392, T + .42f, 1034}, dk, SF_CONCRETE, "Garden Ledge", dc);
    pipeRail({385, T + .4f, 1022}, {385, T + .4f, 1033}, .036f, S(0xd8301f, M_METAL, .35f), "Garden Bar", 3, true);
    planter({372, CURB, 1044}, {382, CURB + .5f, 1046}, "Planter Ledge", 11);
    planter({388, CURB, 1009}, {398, CURB + .5f, 1011}, "Planter Ledge", 12);
    m.st = S(0x5a5048, M_METAL, .5f, 0, .3f);
    m.bbox({370.4f, CURB + 6.9f, 1022.5f}, {400, CURB + 7.4f, 1032.5f});
    m.st = S(0x9ab0b4, M_CURTAIN, .1f, 0, 2 / 8.f);
    m.bbox({370.4f, CURB + 7.4f, 1023}, {400, CURB + 10.6f, 1032}, 7);
    solidBox({370, CURB + 6.9f, 1022.5f}, {400, CURB + 10.7f, 1032.5f}, SF_CONCRETE);
    m.st = S(0xffe8c0, M_GLOW, .5f, .12f);
    for (float q = 373; q < 399; q += 4) m.bbox({q, CURB + 6.84f, 1027}, {q + 2, CURB + 6.89f, 1028});
    wLamp({385, 6, 1027}, {1.7f, 1.4f, 1}, 22);
    wLamp({433, 8, 1027}, {1.2f, 1.2f, 1.6f}, 24);
    wLamp({276, 8, 1027}, {1.2f, 1.1f, 1.5f}, 24);
    wLamp({385, 5, 1010}, {1.1f, 1, .8f}, 14);
    wLamp({385, 5, 1045}, {1.1f, 1, .8f}, 14);
  }

  // ---- the post office: twenty columns' worth of granite over a full-width flight of steps, and a truck run straight through the mail hall ----
  void postOffice(const Block &b, bool nr) {
    wStreet(b, nr);
    const float x0 = 101, xb = 229, z0 = b.z0 + 5.5f, z1 = b.z1 - 5.5f, zc = 1027.5f, F = 3.4f, H = 23, xs = 239.2f, gap = 4.9f, ceil = 9.4f;
    Finish gr = S(0xc8bca4, M_STONE, .85f, 0, .9f), lt = S(0xd6ccb6, M_STONE, .8f, 0, .7f), wall = S(0xc0b49c, M_STONE, .85f, 0, .6f);
    MB m = mb();
    Poly full = wRect(x0, xb, z0, z1);
    for (auto &w : wWalls(full)) {
      bool east = w.n.x > .9f, west = w.n.x < -.9f;
      MB q = wAt(w);
      q.st = wall;
      float c = w.w * .5f, g = gap + .1f, y0 = east ? F : 0;
      if (east || west) {
        q.quad({0, 0, 0}, {c - g, 0, 0}, {c - g, H, 0}, {0, H, 0});
        q.quad({c + g, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {c + g, H, 0});
        q.quad({c - g, y0 + (east ? 6 : 5.2f), 0}, {c + g, y0 + (east ? 6 : 5.2f), 0}, {c + g, H, 0}, {c - g, H, 0});
      } else
        q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
      wBelt(w, H - 3.6f, .5f, .4f, lt);
      wBelt(w, H - 1, 1, 1, lt);
      if (west) {
        q.st = gr;
        q.bbox({-.3f, 0, 0}, {c - g, 1.2f, .3f}, 16);
        q.bbox({c + g, 0, 0}, {w.w + .3f, 1.2f, .3f}, 16);
      } else
        wBelt(w, 0, 1.2f, .3f, gr);
      if (nr && !east) {
        int nd = (int)(w.w / 1.1f);
        q.st = lt;
        for (int i = 0; i <= nd; i++) {
          float a = lerpM(.4f, w.w - .4f, (float)i / nd);
          q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
        }
      }
      if (east) continue;
      int n = west ? 9 : 22;
      float bw = w.w / n;
      for (int i = 0; i < n; i++) {
        float a = (i + .5f) * bw;
        if (west && fabsf(a - c) < g + 1.4f) continue;
        Finish glass = S(0xffffff, M_WINDOW, .1f);
        if (nr) {
          wArch(q, a, 7.6f, bw * .5f, 9.8f, glass, lt, .3f, i * 9.3f, 2);
          q.st = lt;
          q.bbox({a - bw * .5f - .45f, 1.2f, 0}, {a - bw * .5f + .45f, H - 3.6f, .36f}, 16);
          q.bbox({a - bw * .5f - .6f, H - 4.6f, 0}, {a - bw * .5f + .6f, H - 3.6f, .5f}, 16);
          if (west)
            rollGate(q, a - 1.9f, 0, 3.8f, 4.2f, twGate, i);
          else
            barWindow(q, a - 1.1f, 2.2f, 2.2f, 2.6f, i);
        } else {
          q.st = lt;
          q.quad({a - bw * .33f, 7.4f, .02f}, {a + bw * .33f, 7.4f, .02f}, {a + bw * .33f, 17.6f, .02f}, {a - bw * .33f, 17.6f, .02f});
          q.st = glass;
          q.quadUV({a - bw * .25f, 7.6f, .06f}, {a + bw * .25f, 7.6f, .06f}, {a + bw * .25f, 17, .06f}, {a - bw * .25f, 17, .06f},
                   {i * 9.3f, 7.6f, i * 9.3f + bw * .5f, 17});
        }
      }
    }
    padPoly(full, CURB + H, S(0x6a655c, M_ROOF, .9f), Finish(), 0);
    wMass(wRect(120, 205, z0 + 9, z1 - 9), H, H + 7, wStyle(1, 0xb8ac94), 5, nr);
    if (nr) {
      wBalustrade({x0, CURB + H, z0 - .2f}, {xb, CURB + H, z0 - .2f}, lt, 1.1f, false);
      wBalustrade({x0, CURB + H, z1 + .2f}, {xb, CURB + H, z1 + .2f}, lt, 1.1f, false);
    }
    // portico: pavilions at the ends, five pairs of columns, a wide middle bay
    m.st = gr;
    m.quad({xb, CURB + F, z1}, {xs, CURB + F, z1}, {xs, CURB + F, z0}, {xb, CURB + F, z0});
    m.quad({xb, 0, z1}, {xs, 0, z1}, {xs, CURB + F, z1}, {xb, CURB + F, z1});
    m.quad({xs, 0, z0}, {xb, 0, z0}, {xb, CURB + F, z0}, {xs, CURB + F, z0});
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? z0 : z1 - 6, c = a + 6;
      Poly pv = wRect(xb, xs - .6f, a, c);
      for (auto &w : wWalls(pv)) {
        MB q = wAt(w);
        q.st = wall;
        q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, H, 0}, {0, H, 0});
        wBelt(w, H - 1, 1, 1, lt);
        wBelt(w, H - 3.6f, .5f, .4f, lt);
        if (nr && w.n.x > .9f) {
          wArch(q, w.w * .5f, F + 1, 2.4f, 8.5f, S(0x4a443a, M_STONE, .8f, 0, 1), lt, .35f, 0, 0);
          wFigure(q, {w.w * .5f, F + 1, .45f}, -PI / 2, 3.4f, S(0xd8d0bc, M_RUBBER, .8f));
        }
      }
      if (nr) solidBox({xb, 0, a}, {xs - .6f, CURB + H, c}, SF_CONCRETE);
    }
    m.st = lt;
    m.bbox({xb, CURB + 17.4f, z0 + 6}, {xs - .7f, CURB + H - .02f, z1 - 6}, 1);
    {
      WWall w = wSide({xs - .7f, z1 - 6}, {xs - .7f, z0 + 6});
      wBelt(w, H - 1, 1, 1, lt);
      wBelt(w, 17.4f, .4f, .25f, lt);
      MB q = wAt(w);
      decal(q, {.6f, 18.8f, .06f}, {w.w - 1.2f, 0, 0}, {0, 1.25f, 0}, twCarve[0]);
      if (nr) {
        int nd = (int)(w.w / 1.1f);
        q.st = lt;
        for (int i = 0; i <= nd; i++) {
          float a = w.w * i / nd;
          q.bbox({a - .2f, H - 1.6f, 0}, {a + .2f, H - 1, .8f}, 24);
        }
        wBalustrade({xs - 1, CURB + H, z0}, {xs - 1, CURB + H, z1}, lt, 1.1f, false);
      }
      wName(w, w.w * .5f, 20.4f, 1.3f, twName[3], .02f, .1f);
    }
    for (int i = 0; i < 5; i++)
      for (float s : {-1.f, 1.f}) {
        vec3 c{xs - 2, CURB + F, zc + s * (gap + 1 + i * 3.35f)};
        if (c.z < z0 + 6.4f || c.z > z1 - 6.4f) continue;
        if (nr) {
          wColumn(m, c, .74f, 14, lt, 16);
          solid(SOL_CYL, c, {.8f, 0, .8f}, 0, 0, CURB + 17.4f, CURB + 17.4f, SF_CONCRETE);
        } else {
          m.st = lt;
          m.cyl(c, c + vec3{0, 14, 0}, .8f, .72f, 8, false);
        }
      }
    if (nr) {
      MB q = wAt(wSide({xb, z1}, {xb, z0}));
      for (int i = 0; i < 4; i++)
        for (float s : {-1.f, 1.f}) {
          float a = (z1 - z0) * .5f + s * (gap + 2.8f + i * 3.35f);
          if (fabsf(a - 25) > 18) continue;
          wArch(q, a, F, 1.9f, 6.4f, S(0xffffff, M_WINDOW, .1f), lt, .2f, i * 12.4f, 1);
          m.st = S(0xffe0a8, M_GLOW, .5f, .16f);
          vec3 l{xb + 4.5f, CURB + 14.5f, zc + s * (gap + 2.8f + i * 3.35f)};
          m.ball(l, {.32f, .42f, .32f}, 10, 7);
          m.st = S(0x6a5a3a, M_METAL, .4f, 0, .7f);
          m.cyl(l, l + vec3{0, 2.9f, 0}, .03f, .03f, 5, false);
        }
    }
    // two flights with a landing between, cheek walls and bronze rails
    const int N = 10;
    const float rs = .17f, tr = .36f, land = 2.6f, xf = xs + 2 * N * tr + land;
    if (nr) {
      float w2 = (z1 - z0) * .5f;
      solidBox({xb, 0, z0}, {xs, CURB + F, z1}, SF_CONCRETE);
      solidBox({xs + N * tr, 0, z0}, {xs + N * tr + land, CURB + N * rs, z1}, SF_CONCRETE);
      m.st = gr;
      m.quad({xs + N * tr, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z1}, {xs + N * tr + land, CURB + N * rs, z0},
             {xs + N * tr, CURB + N * rs, z0});
      wSteps({xf, CURB, zc}, PI, N, rs, tr, w2 - .8f, gr);
      wSteps({xs + N * tr, CURB + N * rs, zc}, PI, N, rs, tr, w2 - .8f, gr);
      for (float s : {-1.f, 1.f}) {
        float zq = zc + s * (w2 - .4f);
        wHubba({xf, CURB, zq}, {xs + N * tr + land, CURB + N * rs, zq}, .4f, .5f, lt);
        wHubba({xs + N * tr, CURB + N * rs, zq}, {xs, CURB + F, zq}, .4f, .5f, lt);
        ledge({xs + N * tr, CURB + N * rs, zq - .4f}, {xs + N * tr + land, CURB + N * rs + .5f, zq + .4f}, lt, SF_CONCRETE, "Post Office Ledge", lt, false);
        float zr = zc + s * 12.5f;
        for (int f = 0; f < 2; f++) {
          vec3 a = f ? vec3{xs + N * tr, CURB + N * rs + .82f, zr} : vec3{xf, CURB + .82f, zr}, d{a.x - N * tr, a.y + N * rs, zr}, e{d.x - .5f, d.y, zr};
          m.st = S(0x8a6a34, M_METAL, .35f, 0, .8f);
          m.cyl(a - vec3{0, .035f, 0}, d - vec3{0, .035f, 0}, .036f, .036f, 8);
          m.cyl(d - vec3{0, .035f, 0}, e - vec3{0, .035f, 0}, .036f, .036f, 8);
          for (vec3 p : {a, lerpM(a, d, .5f), d}) m.cyl({p.x, p.y - .95f, p.z}, {p.x, p.y - .04f, p.z}, .028f, .028f, 6, false);
          rail({e, d, a}, SF_METAL, "Post Office Handrail");
        }
      }
    } else {
      m.st = gr;
      float hy = N * rs, xa = xs + N * tr, xc = xa + land;
      m.quad({xf, CURB, z1}, {xf, CURB, z0}, {xc, CURB + hy, z0}, {xc, CURB + hy, z1});
      m.quad({xc, CURB + hy, z1}, {xc, CURB + hy, z0}, {xa, CURB + hy, z0}, {xa, CURB + hy, z1});
      m.quad({xa, CURB + hy, z1}, {xa, CURB + hy, z0}, {xs, CURB + F, z0}, {xs, CURB + F, z1});
      return;
    }
    // the mail run: in from 9th Avenue at street level, up a ramp through the sorting hall and out between the columns
    for (float s : {-1.f, 1.f}) {
      float a = s < 0 ? z0 : zc + gap, c = s < 0 ? zc - gap : z1;
      solidBox({x0, 0, a}, {xb, CURB + H, c}, SF_CONCRETE);
    }
    solidBox({x0, CURB + ceil, zc - gap}, {xb, CURB + H, zc + gap}, SF_CONCRETE);
    const float r0 = 150, r1 = 192;
    m.st = S(0x8a8680, M_SIDEWALK, .9f);
    m.quad({x0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc + gap}, {r0, CURB + .006f, zc - gap}, {x0, CURB + .006f, zc - gap});
    wSlope({r0, CURB, zc}, {r1, CURB + F, zc}, gap, S(0x7a766e, M_ASPHALT, .9f), gr, SF_ASPHALT, true);
    m.st = S(0x9a948a, M_SIDEWALK, .9f);
    m.quad({r1, CURB + F, zc + gap}, {xb, CURB + F, zc + gap}, {xb, CURB + F, zc - gap}, {r1, CURB + F, zc - gap});
    solidBox({r1, 0, zc - gap}, {xb, CURB + F, zc + gap}, SF_CONCRETE);
    for (float s : {-1.f, 1.f}) {
      float zq = zc + s * gap;
      WWall w = s < 0 ? wSide({x0, zq}, {xb, zq}) : wSide({xb, zq}, {x0, zq});
      MB q = wAt(w);
      q.st = S(0xa8b0a4, M_BRICK, .7f, 0, .5f);
      q.quad({0, 0, 0}, {w.w, 0, 0}, {w.w, ceil, 0}, {0, ceil, 0});
      Rng r(s > 0 ? 5 : 6);
      for (float x = 4; x < w.w - 4; x += 8) {
        float wx = s < 0 ? x0 + x : xb - x, fy = wx < r0 ? 0 : wx > r1 ? F : F * (wx - r0) / (r1 - r0);
        q.st = S(0x6a706a, M_METAL, .5f, 0, .3f);
        q.bbox({x - .2f, 0, 0}, {x + .2f, ceil, .3f}, 16);
        if (wx > r0 - 6 && wx < r1 + 4) continue;
        float hx = 2.9f;
        for (int j = 0; j < 4; j++) {
          q.st = S(0x7a8286, M_METAL, .5f, 0, .5f);
          q.bbox({x + .7f, fy + .3f + j * .65f, 0}, {x + .7f + hx * 1.9f, fy + .35f + j * .65f, .32f}, 16);
          for (int c = 0; c < 9; c++)
            if (r.chance(.8f)) {
              static const unsigned mc[] = {0xc8a468, 0xe8e4d8, 0xa87c44, 0x6a86a8, 0xd8c8a0};
              float e = x + .8f + c * .6f, h = r.r(.2f, .5f);
              q.st = S(mc[r.i(5)], M_PLAIN, .8f);
              q.bbox({e, fy + .35f + j * .65f, .04f}, {e + r.r(.3f, .52f), fy + .35f + j * .65f + h, .28f}, 20);
            }
        }
      }
      if (s > 0) {
        q.st = S(0x3a3e40, M_METAL, .5f, 0, .5f);
        q.cyl({3, 7.4f, .8f}, {w.w - 3, 7.4f, .8f}, .16f, .16f, 8, false);
        q.cyl({3, 7, .5f}, {w.w - 3, 7, .5f}, .09f, .09f, 6, false);
      }
    }
    m.st = S(0x8a8c88, M_PLAIN, .8f, .02f);
    m.quad({x0, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc - gap}, {xb, CURB + ceil, zc + gap}, {x0, CURB + ceil, zc + gap});
    for (float x = x0 + 6; x < xb; x += 9) {
      m.st = S(0xf4fff0, M_GLOW, .5f, .26f);
      m.bbox({x, CURB + ceil - .5f, zc - .14f}, {x + 3, CURB + ceil - .42f, zc + .14f});
      m.st = S(0x5a5e60, M_METAL, .5f);
      m.bbox({x - .1f, CURB + ceil - .42f, zc - .3f}, {x + 3.1f, CURB + ceil - .3f, zc + .3f});
    }
    for (float x = x0 + 10; x < xb; x += 22) wLamp({x, CURB + ceil - 1.2f, zc}, {1.1f, 1.2f, 1}, 15);
    WWall w = wFace(full, {-1, 0});
    wBoard(w, w.w * .5f - 6, 5.6f, 12, 1.55f, twName[9], .06f, nr, .3f);
    wBoard(w, w.w * .5f - gap - 4.4f, 5.4f, 3, 1.5f, twWork[2], .05f, nr, .2f);
    {
      MB q = wAt(w);
      for (float s : {-1.f, 1.f}) {
        q.st = S(0xf5c518, M_METAL, .5f);
        q.cyl({w.w * .5f + s * (gap - .3f), 0, .4f}, {w.w * .5f + s * (gap - .3f), 1.1f, .4f}, .13f, .13f, 10);
      }
    }
    for (float s : {-1.f, 1.f}) solid(SOL_CYL, {x0 - .4f, 0, zc + s * (gap - .3f)}, {.15f, 0, .15f}, 0, 0, 1.2f, 1.2f, SF_METAL, true);
    wLamp({x0 - 4, 6, zc}, {1.3f, 1, .6f}, 14);
    for (float s : {-15.f, 0.f, 15.f}) wLamp({xb + 6, CURB + 13, zc + s}, {1.6f, 1.25f, .8f}, 20);
    prop(PR_MAILBOX, {253, CURB, z0 + 4}, 0);
    prop(PR_MAILBOX, {253, CURB, z0 + 5}, 0);
    prop(PR_MAILBOX, {253, CURB, z1 - 4}, 0);
    wFlag({252.4f, CURB, z0 + 1}, 15, 4);
    wFlag({252.4f, CURB, z1 - 1}, 15, 5);
  }

  
  void wTruss(const WWall &w, float x0, float x1, float y0, float y1, float bay, bool nr, float out = .9f) {
    MB m = wAt(w);
    m.st = S(0x6a4a34, M_METAL, .55f, 0, .15f);
    int n = std::max(1, (int)roundf((x1 - x0) / bay));
    float bw = (x1 - x0) / n;
    for (float y : {y0, y1}) m.bbox({x0 - .3f, y - .4f, out - .35f}, {x1 + .3f, y + .4f, out + .35f});
    for (int i = 0; i < n; i++) {
      float a = x0 + i * bw;
      wBeam(m, {a + .2f, y0, out}, {a + bw - .2f, y1, out}, .26f, .34f);
      wBeam(m, {a + bw - .2f, y0, out + .02f}, {a + .2f, y1, out + .02f}, .26f, .34f);
    }
    for (int i = 0; i <= n; i++) {
      float a = x0 + i * bw;
      m.bbox({a - .28f, y0, out - .3f}, {a + .28f, y1, out + .3f}, 12);
      if (nr)
        for (float y : {y0, y1}) m.bbox({a - .7f, y - .75f, out + .34f}, {a + .7f, y + .75f, out + .42f}, 16);
    }
    if (nr)
      for (int i = 0; i < n; i++) {
        float a = x0 + (i + .5f) * bw, y = (y0 + y1) * .5f;
        m.bbox({a - .6f, y - .6f, out + .34f}, {a + .6f, y + .6f, out + .44f}, 16);
      }
  }
  void wCoach(vec3 p, float yaw, unsigned stripe) {  // a motor coach laid up for the night, nose along +x
    MB m = mb();
    m.X = mAt(p, yaw);
    m.st = S(0xd8dadc, M_CARPAINT, .35f);
    m.bbox({-5.9f, .42f, -1.27f}, {5.9f, 3.05f, 1.27f}, 0);
    m.st = S(0xc8cacc, M_CARPAINT, .4f);
    m.bbox({-5.7f, 3.05f, -1.12f}, {5.6f, 3.28f, 1.12f});
    m.st = S(stripe, M_CARPAINT, .4f);
    for (float s : {-1.f, 1.f}) {
      m.bbox({-5.92f, .95f, s * 1.28f - .01f}, {5.92f, 1.32f, s * 1.28f + .01f});
      m.st = S(0x1a2024, M_CARPAINT, .1f);
      m.bbox({-5.3f, 1.55f, s * 1.285f - .01f}, {5.5f, 2.75f, s * 1.285f + .01f});
      m.st = S(0x9a9ea0, M_METAL, .4f, 0, .7f);
      for (int i = 0; i < 7; i++) m.bbox({-5.3f + i * 1.8f - .03f, 1.55f, s * 1.3f - .012f}, {-5.3f + i * 1.8f + .03f, 2.75f, s * 1.3f + .012f});
      m.st = S(stripe, M_CARPAINT, .4f);
    }
    m.st = S(0x1a2024, M_CARPAINT, .1f);
    m.bbox({5.88f, 1.35f, -1.15f}, {5.93f, 2.8f, 1.15f});
    m.bbox({-5.93f, 1.9f, -.9f}, {-5.88f, 2.7f, .9f});
    m.st = S(0x202224, M_RUBBER, .9f);
    for (float x : {-3.6f, -2.5f, 3.9f})
      for (float s : {-1.f, 1.f}) m.cyl({x, .5f, s * 1.0f}, {x, .5f, s * 1.29f}, .5f, .5f, 14);
    for (float s : {-.95f, .95f}) {
      m.st = S(0xfff4d8, M_GLOW, .3f, .02f);
      m.bbox({5.9f, .8f, s - .18f}, {5.94f, 1.02f, s + .18f});
      m.st = S(0xb01810, M_PLAIN, .4f);
      m.bbox({-5.94f, .9f, s - .14f}, {-5.9f, 1.3f, s + .14f});
    }
    decal(m, {5.95f, 2.82f, .9f}, {0, 0, -1.8f}, {0, .2f, 0}, twBus[2], .1f);
    solid(SOL_BOX, p, {5.9f, 0, 1.27f}, yaw, p.y, p.y + 3.28f, p.y + 3.28f, SF_METAL);
  }
  // Each facade uses metres in the same frame as the shop glass. Ornament
  // inside a bay is skipped entirely by an address with a public entrance.
  void hTenantFront(MB m,int d,int code,float x,float width){
    float r=width*.47f;
    if(r<1.6f)return;
    const auto steel=S(0x263344,M_METAL,.31f,0,.62f),iron=S(0x24212a,M_METAL,.52f),
               gold=S(0xc89752,M_METAL,.26f,0,.77f),lamp=S(hKey[d],M_GLOW,.3f,.49f),
               fill=S(hFill[d],M_GLOW,.41f,.42f);
    m.X=m.X*mTrans({x,0,0});
    switch(d){
    case DS_SPIRE_CORE:{
      // Bronze portals, stone end piers and a backlit bank ceiling.
      m.st=steel;m.box({0,4.27f,1.26f},{r,.09f,1.17f},16);
      m.st=gold;m.box({0,4.26f,2.44f},{r,.043f,.037f});
      for(float z:{.76f,1.64f}){
        m.st=fill;m.box({0,4.167f,z},{r*.72f,.015f,.083f});
      }
      for(float s:{-1.f,1.f}){
        m.st=S(0xa6a7a5,M_STONE,.26f,0,.66f);
        m.box({s*(r-.11f),2.16f,.31f},{.16f,2.13f,.23f},16);
        m.st=gold;m.box({s*(r-.11f),2.19f,.56f},{.05f,2.10f,.026f});
      }
      break;
    }
    case DS_LANTERN_ROW:{
      // Broad scalloped theatre marquee and a double row of chasing trim.
      float k=code%2?1.f:.77f;
      vec3 prevTop,prevBottom;
      for(int j=0;j<=12;j++){
        float a=PI*j/12,z=1.27f+k*1.41f*sinf(a),u=-r*cosf(a);
        vec3 A{u,3,z},B{u,2.78f,z};
        if(j){
          m.st=S(code%2?0x8c1f46:0x471446,M_METAL,.29f,0,.39f);
          m.quad(prevBottom,B,A,prevTop);
          m.st=S(0x520d31,M_CLOTH,.68f);
          m.quad({prevTop.x,3,.18f},{A.x,3,.18f},A,prevTop);
          m.st=j%3?lamp:fill;
          m.cyl(prevTop,A,.044f,.044f,5,false);
          m.st=S(0xffab7e,M_GLOW,.41f,.71f);
          m.ball((prevBottom+B)*.5f+vec3{0,.072f,.033f},{.062f,.062f,.062f},5,3);
        }
        prevTop=A;prevBottom=B;
      }
      for(float t:{-1.f,1.f}){
        m.st=iron;m.box({r*t,1.54f,.26f},{.115f,1.39f,.19f});
        m.st=lamp;m.box({r*t,1.62f,.47f},{.062f,1.15f,.033f});
      }
      break;
    }
    case DS_LOWMARKET:{
      // Short printed cloth strips suspended from the edge of each awning.
      float X=(code%2?1.f:-1.f)*(r-1.11f);
      m.st=iron;m.cyl({X-.94f,2.71f,2.17f},{X+.94f,2.71f,2.17f},.037f,.037f,6);
      for(int j=0;j<4;j++){
        float a=X-.83f+j*.421f;
        m.st=S(code%3?0x89242c:0x1e495d,M_CLOTH,.82f);
        m.quad({a,2.12f,2.21f},{a+.405f,2.11f,2.22f},{a+.4f,2.71f,2.17f},{a,2.71f,2.17f});
        m.st=S(0xffefbd,M_PLAIN,.4f,.12f);
        m.box({a+.204f,2.25f,2.226f},{.14f,.014f,.014f},16);
      }
      break;
    }
    case DS_STACKS:{
      if(code%3==0){
        // Parcel lockers just to the side of the lobby.
        float a=(code%2?1.f:-1.f)*r*.62f;
        m.st=iron;m.box({a,1.11f,.226f},{.92f,1.f,.133f},16);
        for(int j=-2;j<=2;j++)for(int k=0;k<4;k++){
          m.st=S((j+k)%3?0x8e7263:0x586977,M_METAL,.46f);
          m.box({a+j*.35f,.415f+k*.456f,.371f},{.16f,.215f,.02f},16);
        }
        m.st=fill;m.box({a,2.12f,.292f},{.91f,.023f,.12f});
      }
      break;
    }
    case DS_GLASSWORKS:{
      m.st=S(0xd0e0df,M_STEEL,.27f,0,.41f);
      m.roundBox({0,4.35f,1.02f},{r,.14f,1.02f},.107f);
      for(float t:{-1.f,1.f}){
        m.st=fill;m.box({t*r*.87f,2.31f,.401f},{.042f,1.82f,.031f});
        if(code%3==1){
          m.st=lamp;m.box({t*r*.69f,1.81f,.366f},{.35f,.106f,.03f});
          m.box({t*r*.69f,1.81f,.366f},{.106f,.35f,.03f});
        }
      }
      break;
    }
    case DS_GREENHOLLOW:{
      float a=code%2?-1.f:1.f;
      m.st=S(0x8a6743,M_WOOD,.67f);m.box({r*a*.61f,.41f,.29f},{r*.34f,.384f,.28f});
      for(int j=0;j<4;j++){
        m.st=S(j%2?0x629840:0x295a3c,M_LEAF,.68f);
        m.ball({a*r*(.39f+j*.15f),.88f,.32f},{r*.112f,.34f+.12f*(j%3),.37f},6,4);
      }
      for(int j=0;j<=7;j++){
        m.st=S(0x835639,M_WOOD,.65f);
        m.box({(j/3.5f-1)*r,4.29f,.92f},{.059f,.082f,.91f});
      }
      break;
    }
    case DS_RUSTLINE: case DS_BLACKWATER: case DS_CINDERFIELDS:{
      // Dock numbering and louvered vents differ from the striped forge bays.
      for(float s:{-1.f,1.f}){
        float u=s*(r-.26f);
        m.st=steel;m.box({u,1.61f,.219f},{.23f,1.6f,.14f},16);
        m.st=lamp;m.box({u,2.49f,.376f},{.129f,.25f,.046f});
        m.st=S(0xecaf31,M_METAL,.6f);
        for(int j=0;j<4;j++)wBeam(m,{u-.19f,.17f+j*.375f,.38f},{u+.19f,.42f+j*.375f,.38f},.012f,.064f);
      }
      if(d==7)decal(m,{r*.5f,1.06f,.178f},{1.15f,0,0},{0,1.15f,0},hUnit[code%4],.17f);
      break;
    }
    case DS_CURRENT: case DS_DROWNED_QUARTER:{
      m.st=S(d==8?0x328577:0x646474,M_CORRUGATE,.67f);
      m.box({0,.255f,.16f},{r,.219f,.19f},16);
      if(d==11){
        for(float t:{-1.f,1.f}){
          m.st=iron;m.box({r*t,1.54f,.36f},{.23f,1.52f,.12f},16);
          for(int k=0;k<9;k++){
            m.st=k>5?fill:lamp;m.box({r*t,.27f+.265f*k,.49f},{k%3?.07f:.17f,.024f,.02f},16);
          }
        }
      }else{
        m.st=lamp;m.box({0,2.67f,.41f},{r*.93f,.042f,.055f});
      }
      break;
    }
    }
  }

  // Distinct engineering for the exposed plinth above each arcade. The top
  // of the four-metre shop window stays clear, even on the smallest plots.
  void hBoroughFace(const WWall &w,int d,int k,float H,bool nr){
    float W=w.w,mid=W*.5f,lo=5.23f,hi=H-.55f,span=hi-lo;
    if(W<7 || span<1.08f)return;
    auto m=wAt(w);
    auto trim=S(0x213044,M_METAL,.34f,0,.67f),chalk=S(0xcacbcc,M_METAL,.32f,0,.38f),
         shade=S(0x0e1c2a,M_METAL,.41f), key=S(hKey[d],M_GLOW,.36f,.42f),
         fill=S(hFill[d],M_GLOW,.36f,.41f), brass=S(0xc49456,M_METAL,.29f,0,.74f);
    auto fascia=[&](vec4 art,float y,float maxW,float depth,float em){
      float a=std::min(W*.73f,maxW),b=std::min(a*.19f,span*.7f);
      if(b<.87f||a<4.f || y+b>H+.1f)return;
      if(nr){m.st=shade;m.box({mid,y+b*.5f,depth*.5f},{a*.5f+.094f,b*.5f+.091f,depth*.5f},16);}
      decal(m,{mid-.5f*a,y,depth+.017f},{a,0,0},{0,b,0},art,em);
    };
    float Y=lo+span*.5f;
    bool address=k%4==0;
    if(d==0){
      int n=std::max(2,int(W/5.3f));
      for(int j=0;j<=n;j++){
        float x=.31f+(W-.62f)*j/n;
        m.st=trim;m.box({x,Y,.32f},{.226f,.5f*span,.34f},16);
        if(nr){m.st=brass;m.box({x,Y,.689f},{.102f,.497f*span,.029f},16);}
      }
      m.st=trim; m.box({mid,hi,.42f},{mid,.33f,.54f},16);
      m.st=fill; m.box({mid,hi-.22f,.97f},{mid,.034f,.037f},16);
      if(k%3==0&&span>3.1f){
        float y=lo+.51f;
        m.st=shade;m.box({mid,y+.48f,.473f},{mid,.616f,.486f},16);
        decal(m,{.01f,y,.97f},{W-.02f,0,0},{0,.96f,0},hFutures,.46f);
      }else if(span>4)fascia(k%3==1?hZone[0]:hTenant[k&1],lo+span*.27f,21,1,.34f);
      return;
    }
    if(d==1){
      // Embossed horizontal bands, illuminated fins and red lightboxes.
      int n=std::max(1,int(W/9.f));
      for(int i=0;i<n;i++){
        float q=W/n,x=(i+.5f)*q;
        m.st=S(i%2?0x40102a:0x531832,M_METAL,.37f,.065f);
        m.box({x,Y,.194f},{.43f*q,span*.49f,.184f},16);
        m.st=i%2?key:fill;
        for(float s:{-1.f,1.f})m.box({x+s*.43f*q,Y,.413f},{.087f,span*.48f,.069f},16);
        if(nr&&q>4){
          int bars=std::min(16,(int)(span/.51f));
          for(int j=0;j<bars;j++){
            m.st=S(0xfc2144,M_GLOW,.36f,.26f);
            m.box({x,lo+span*(j+.5f)/bars,.394f},{q*.415f,.036f,.02f},16);
          }
        }
      }
      if(k%3==0&&span>3.8f)wBoard(w,.15f*W,lo+.37f,.7f*W,span-.74f,{},.4f,nr,.87f,(k/5)%16);
      else fascia(address?hZone[1]:hTenant[2+(k%2)],lo+.27f*span,23,.88f,.47f);
      return;
    }
    if(d==4){
      int n=std::min(3,int(span/3.35f));
      for(int j=0;j<n;j++){
        float y=lo+.15f+j*3.35f;
        m.st=S(0x705855,M_STONE,.68f); m.box({mid,y,.85f},{mid,.131f,.93f},16);
        m.st=trim;m.box({mid,y+1.23f,1.72f},{mid,.056f,.056f},16);
        if(nr){
          m.st=S(0x456372,M_METAL,.27f,.054f,.64f);m.box({mid,y+.64f,1.68f},{mid,.435f,.032f},16);
          m.st=chalk;for(float x=.31f;x<W-.17f;x+=2.61f)m.box({x,y+.71f,1.75f},{.031f,.55f,.041f},16);
          for(float x=3.5f;x<W-1.6f;x+=10.f){
            m.st=S(0xe4b187,M_GLOW,.4f,.26f);m.box({x,y-.135f,.93f},{.88f,.025f,.055f});
          }
        }
      }
      if(W>10 &&span>3.5f){
        float x=k%2?2.f:W-5.f;
        m.st=shade;m.box({x+1.5f,lo+1.75f,1.79f},{1.6f,1.6f,.081f});
        decal(m,{x,lo+.25f,1.89f},{3,0,0},{0,3,0},hUnit[(k/5)%4],.31f);
      }
      return;
    }
    if(d==5){
      m.st=chalk;
      for(float z:{lo+.3f,hi-.19f})m.box({mid,z,.42f},{mid,.24f,.55f},16);
      if(nr){
        for(float x=1;x<W-.9f;x+=2.73f) {
          m.st=trim;m.box({x,Y,.315f},{.047f,.49f*span,.33f});
        }
        m.st=key;m.box({mid,lo+.26f,1.f},{mid,.054f,.042f});
      }
      if(W>12 && span>3.8f && k%3)fascia(address?hZone[d]:hTenant[10+(k&1)],lo+.26f*span,19,1.08f,.27f);
      return;
    }
    if(d==6){
      m.st=S(0x5d4934,M_WOOD,.61f);
      m.box({mid,lo+.47f,.71f},{mid,.31f,.78f},16);
      int n=std::max(2,int(W/3));
      for(int j=0;j<n;j++){
        float x=W*(j+.5f)/n;
        m.st=S((j+k)%2?0x43894c:0x466e35,M_LEAF,.67f,.014f);
        if(nr)m.ball({x,lo+.97f,1.06f},{.56f*W/n,.94f+.41f*sinf(j*7+k),.75f},7,4);
        else m.box({x,lo+.94f,.87f},{.48f*W/n,.61f,.79f},16);
      }
      if(nr && span>4.f){
        for(float x=1.2f;x<W-1;x+=3.8f){
          m.st=trim;m.cyl({x,hi,.08f},{x,lo+1.09f,1.21f},.083f,.083f,6,false);
          m.st=fill;m.box({x,lo+.034f,1.22f},{.57f,.061f,.063f});
        }
      }
      if(k%4==2)fascia(hZone[d],lo+2.2f,20,.86f,.29f);
      return;
    }
    if(d==10){
      // A sealed steam main, valves and pipe hangers high above the sidewalk.
      m.st=S(0x293848,M_CORRUGATE,.66f);
      m.box({mid,Y,.14f},{mid,span*.5f,.19f},16);
      int n=std::max(1,int(W/8.5f));
      for(int i=0;i<n;i++){
        float x=(i+.5f)*W/n;
        m.st=trim;m.box({x,Y,.41f},{.32f,span*.5f,.25f},16);
        m.st=brass;
        m.cyl({x,lo,.82f},{x,hi,.82f},.39f,.39f,nr?14:7);
        if(nr)for(float t:{.11f,.88f}){
          m.st=chalk;
          m.cyl({x,lo+t*span,.82f},{x,lo+t*span+.13f,.82f},.45f,.45f,10);
        }
      }
      for(int j=0;j<2;j++){
        float y=hi-.45f-.69f*j;
        if(j&&span<2)continue;
        m.st=S(j?0xb73520:0xebb033,M_STEEL,.32f,0,.49f);
        m.cyl({.06f,y,1.51f},{W-.06f,y,1.51f},.26f,.26f,nr?14:8);
        if(nr)for(float x=.6f;x<W-.7f;x+=2.9f){
          m.st=trim;m.box({x,y,.89f},{.066f,.10f,.45f});
          m.cyl({x-.072f,y,1.51f},{x+.072f,y,1.51f},.31f,.31f,10);
        }
      }
      m.st=key;m.box({mid,lo+.19f,.45f},{mid,.048f,.07f});
      if(span>4)fascia(k%3?hTenant[2*d+(k&1)]:hZone[d],lo+.36f,std::min(19.f,(span-2)*5.f),1.49f,.31f);
      return;
    }

    if(d==3||d==7||d==8||d==11){
      int n=std::max(1,int(W/(d==7?9.f:13.f)));
      for(int j=0;j<n;j++){
        float x=W*j/n,l=W/n; m.st=trim;
        if(d==7||d==3){
          if(d==7)m.st=S((k+j)%2?0x294a60:0x93492b,M_CORRUGATE,.59f,0,.5f);
          if(d==7)m.box({x+l*.5f,Y,.21f},{l*.49f,.466f*span,.26f},16);
          m.st=d==7?chalk:trim;
          wBeam(m,{x+.27f,lo,.57f},{x+l-.27f,hi,.57f},.13f,.125f);
          if(nr)wBeam(m,{x+.27f,hi,.545f},{x+l-.27f,lo,.545f},.12f,.131f);
          m.box({x+.18f,Y,.38f},{.18f,span*.51f,.28f},16);
        }else{
          m.st=S(d==8?0x31747a:d==11?0x806752:0x743c2e,M_METAL,.47f,0,.64f);
          m.cyl({x+.73f,lo,.51f},{x+.73f,hi,.51f},.39f,.39f,nr?9:5);
          if(nr)for(float t:{.1f,.9f}){
            m.st=t>.2f?fill:trim;
            m.cyl({x+.73f,lo+span*t,.51f},{x+.73f,lo+span*t+.17f,.51f},.46f,.46f,8);
          }
        }
      }
      m.st=trim; m.box({mid,hi,.65f},{mid,.18f,.69f},16);
      m.st=key; m.box({mid,hi-.09f,1.36f},{mid*.96f,.044f,.026f},16);
      if(k%3)fascia(address?hZone[d]:hTenant[2*d+(k&1)],lo+.21f*span,20,1.23f,.27f);
      return;
    }
    if(k%4==0)fascia(hZone[d],lo+.23f*span,22,1.15f,.39f);
    else if(k%4==1&&span>4.5f)wBoard(w,.18f*W,lo+.45f,.64f*W,span-.8f,hHoard[(k/3)%6],.36f,nr,1.17f);
    else if(k%3)fascia(hTenant[d*2+(k&1)],lo+.2f*span,18,1.11f,.31f);
  }
  // The same mass and floor heights are used in each streaming tier. Outer
  // bracing, roof equipment and the language of the crowns change by zone.
  void hFrame(const WWall &w,int d,int seed,float y,float top,bool nr,bool last){
    float W=w.w,H=top-y,c=W*.5f,mid=y+H*.5f;
    if(W<5||H<4)return;
    auto f=wAt(w);
    const auto steel=S(0x263344,M_METAL,.31f,0,.62f),alloy=S(0xc0caca,M_METAL,.29f,0,.7f),
               gold=S(0xc89752,M_METAL,.26f,0,.77f),key=S(hKey[d],M_GLOW,.3f,.49f),
               fill=S(hFill[d],M_GLOW,.41f,.42f);
    if(d==0){
      int n=std::max(1,int(W/14));
      float a=W/n;
      for(int j=0;j<n;j++){
        float x=j*a,cap=.53f;
        f.st=steel;
        f.box({x+cap,mid,.39f},{.32f,H*.5f,.45f},16);
        f.st=gold;f.box({x+cap,mid,.863f},{.096f,H*.495f,.046f},16);
        if(seed%4<2 && H>10 && a>8){
          float l=x+cap,b=x+a-cap;
          for(int k=0;k<2;k++){
            float v=y+H*k*.5f,h=v+H*.5f;
            f.st=k?steel:gold;
            wBeam(f,{k?b:l,v,.58f},{k?l:b,h,.58f},.23f,.23f);
            if(nr){f.st=fill;wBeam(f,{k?b:l,v,.831f},{k?l:b,h,.831f},.035f,.055f);}
          }
        }
      }
      f.st=gold;f.box({W-.36f,mid,.421f},{.209f,H*.5f,.28f},16);
      if(last&&H>12){
        for(int i=0;i<3;i++){
          f.st=i==0?steel:gold;
          f.box({c,top+.51f+i*.91f,.04f},{c-.1f,i==0?.56f:.14f,.57f},16);
        }
        f.st=fill;f.box({c,top+1.32f,.619f},{c-.15f,.046f,.024f},16);
      }
    }else if(d==1){
      // Alternating cinema blades, scarlet crown piping and giant arched
      // light troughs, sunk into dark enamel panels.
      for(float x:{.36f,W-.36f}){
        f.st=steel;f.box({x,mid,.19f},{.36f,H*.5f,.46f},16);
        f.st=key;f.box({x,mid,.67f},{.158f,H*.491f,.045f},16);
      }
      if(H>12&&W>11&&seed%3!=2){
        float width=std::min(W*.26f,H*.265f),x=seed%2?W-width-1.42f:1.42f;
        if(seed%3==0)wBoard(w,x,y+.8f,width,H-2.27f,{},.35f,nr,.83f,seed%14);
        else wBoard(w,x,y+.8f,width,H-2.27f,ndBlade[seed%2?1:13],.5f,nr,.83f);
      }
      if(last){
        f.st=steel;f.box({c,top+.52f,.16f},{c,.55f,.49f});
        for(int i=0;i<3;i++){
          f.st=i==0?fill:key;
          f.box({c,top+.13f+i*.34f,.666f},{c,.076f,.027f},16);
        }
      }
    }else if(d==5){
      // Broad ceramic sunshades with deep dark undersides.
      for(float level=y+4.4f;level<top-.6f;level+=nr?4.7f:9.4f){
        f.st=alloy;f.box({c,level,.31f},{c+.12f,.29f,.56f},16);
      }
      for(float x:{.45f,W-.45f}){
        f.st=alloy;f.box({x,mid,.47f},{.47f,H*.5f,.45f},16);
        f.st=key;f.box({x,mid,.931f},{.152f,H*.49f,.048f},16);
      }
      if(last&&W>13&&H>11&&seed%3!=2){
        float r=std::min({W*.14f,H*.14f,5.f});
        f.st=steel;f.box({c,top-1.71f*r,1.04f},{r*1.27f,r*1.27f,.25f},16);
        f.st=key;f.box({c,top-1.71f*r,1.36f},{r,r*.303f,.084f},16);
        f.box({c,top-1.71f*r,1.375f},{r*.302f,r,.093f},16);
      }
    }else if(d==6){
      for(int j=0;j<3;j++){
        float u=j*.5f*(W-.67f);
        f.st=S(0x846441,M_WOOD,.59f);
        f.box({u+.32f,mid,.19f},{.172f,H*.5f,.35f},16);
      }
      if(last&&H>12){
        f.st=steel;
        for(float x:{.57f,W-.57f})f.cyl({x,top,.09f},{x,top+3.45f,.12f},.1f,.073f,6,false);
        f.st=S(0x346744,M_CLOTH,.65f,.036f);
        f.quad({.41f,top+3.45f,.24f},{W-.41f,top+3.45f,.24f},{W-.41f,top+4.48f,-2.f},{.41f,top+4.48f,-2.f});
        f.st=key;f.box({c,top+3.46f,.28f},{c-.29f,.062f,.069f});
      }
    }else if(d==4 && W>8 &&H>7){
      // Exterior lift shafts with contrasting neighbourhood numbers.
      float x=(seed%3+1)*W*.25f;
      f.st=S(0x6a493c,M_CONCRETE,.68f,0,.4f);
      f.box({x,mid,1.02f},{1.65f,H*.5f,1.19f},16);
      f.st=steel;f.box({x,mid,2.24f},{.68f,H*.5f,.055f},16);
      for(float t:{-1.f,1.f}){
        f.st=fill;f.box({x+t*.61f,mid,2.326f},{.059f,H*.49f,.037f},16);
      }
      if(last){
        decal(f,{x-1.48f,top-4.1f,2.43f},{2.96f,0,0},{0,2.96f,0},hUnit[seed%4],.24f);
        f.st=steel;f.box({x,top+1.1f,.53f},{1.84f,1.19f,1.87f});
      }
    }
  }

  void hWaterTower(MB &m,vec3 p,float r,int d,bool nr){
    // A flared base, inspection band and enclosed cap.
    m.st=S(d==8?0x305467:0x5c514c,M_STEEL,.51f,0,.38f);
    m.cyl(p,p+vec3{0,3.8f,0},r*.71f,r*.93f,10);
    vec3 a=p+vec3{0,3.8f,0},b=p+vec3{0,9.3f,0};
    m.st=S(d==8?0x65909a:0x904737,M_STEEL,.46f,0,.42f);
    m.cyl(a,b,r,r,14);
    m.st=S(0x304350,M_METAL,.32f);m.cyl(b,b+vec3{0,2,0},r*1.09f,.12f,14);
    for(float y:{4.1f,8.64f}){
      m.st=S(hKey[d],M_GLOW,.4f,.33f);
      m.cyl(p+vec3{0,y,0},p+vec3{0,y+.23f,0},r*1.037f,r*1.037f,14,false);
    }
    if(nr){
      m.st=S(0xa6a198,M_METAL,.42f,0,.5f);
      for(float t:{-.45f,.45f})m.cyl(p+vec3{t,0,r},b+vec3{t,.35f,r},.06f,.06f,6);
      for(float v=.57f;v<9.5f;v+=.49f)m.box(p+vec3{0,v,r},{.51f,.042f,.047f});
    }
  }
  void hRoofIdentity(MB &m,vec3 c,float y,int d,int seed,bool nr){
    // Restrict silhouette details to broad roofs. Existing plant rooms
    // retain the same footprint and remain clear of the street below.
    if(d==8||d==11 || (d==4&&seed%4<2)){
      hWaterTower(m,c+vec3{0,2.8f,0},2.68f,d,nr);
    }else if(d==1&&seed%3==0){
      for(int k=0;k<2;k++){
        m.st=S(k?0xff1a35:0xff53a5,M_GLOW,.32f,.58f);
        hRing(m,c+vec3{0,2.2f+1.6f*k,0},6.9f-.95f*k,.16f,nr?24:12);
      }
      m.st=S(0x4c2633,M_STEEL,.5f);
      for(int k=0;k<4;k++){
        auto p=c+vec3{5.91f*cosf(k*PI*.5f),0,5.91f*sinf(k*PI*.5f)};
        m.cyl(p,p+vec3{0,3.8f,0},.17f,.11f,5);
      }
    }else if(d==0&&seed%3){
      m.st=S(0x293d54,M_METAL,.32f,0,.76f);
      for(float t:{-1.f,1.f})for(float s:{-1.f,1.f}){
        vec3 a=c+vec3{t*4.66f,0,s*4.66f},b=c+vec3{t*1.25f,6+y*.045f,s*1.25f};
        m.st=S(0xb58a5d,M_METAL,.27f,0,.7f);wBeam(m,a,b,.37f,.54f);
        m.st=S(0x8beef5,M_GLOW,.32f,.44f);wBeam(m,b+vec3{0,.48f,0},c+vec3{t*3.2f,1.5f,s*3.2f},.126f,.126f);
      }
    }
  }
  void hIndustryRoof(MB &m,vec3 c,int d,int id,bool nr){
    const auto metal=S(0x44464a,M_METAL,.41f,0,.55f),warm=S(0xff9548,M_GLOW,.44f,.34f);
    if(d==3){
      // North-light sawtooth roofs with individual steel teeth.
      for(int j=-2;j<=2;j++){
        float x=j*5.25f;
        auto at=[&](float a,float b,float z){return c+vec3{x+a,b,z};};
        m.st=S(0x6e3c2a,M_CORRUGATE,.67f);
        m.quad(at(-2.61f,0,10),at(1.7f,3.75f,10),at(1.7f,3.75f,-10),at(-2.61f,0,-10));
        m.st=S(0xe8874c,M_WINDOW,.22f,.13f);
        m.quad(at(1.7f,3.75f,10),at(2.61f,0,10),at(2.61f,0,-10),at(1.7f,3.75f,-10));
        for(float z:{-10.f,10.f}){
          m.st=metal;wBeam(m,at(-2.61f,0,z),at(1.7f,3.75f,z),.14f,.14f);
          m.st=warm;wBeam(m,at(1.7f,3.75f,z),at(2.61f,0,z),.085f,.085f);
        }
      }
    }else if(d==7){
      // Paired travelling rails, hoist trolley and suspended cargo.
      const float y=9.f+id%4;
      for(float z:{-7.f,7.f}){
        m.st=S(0xb3592c,M_STEEL,.53f,0,.45f);
        for(float x:{-11.f,11.f})wBeam(m,c+vec3{x,0,z},c+vec3{x*.79f,y,z},.37f,.43f);
        m.box(c+vec3{0,y,z},{13,.67f,.46f});
        m.st=warm; m.box(c+vec3{0,y-.44f,z},{12.3f,.081f,.49f});
      }
      m.st=metal;m.box(c+vec3{0,y+.6f,0},{1.8f,.42f,8});
      if(nr)for(float t:{-1.f,1.f})m.cyl(c+vec3{0,y,t*3},c+vec3{0,y-3,t*3},.047f,.047f,5);
      m.st=S(id%3?0x486778:0x963c26,M_CORRUGATE,.52f);
      m.box(c+vec3{0,y-4,0},{1.18f,1.18f,5.3f});
    }else if(d==10){
      for(float x:{-6.f,6.f})hWaterTower(m,c+vec3{x,0,0},4.75f,d,nr);
      m.st=metal;wBeam(m,c+vec3{-6,6,0},c+vec3{6,6,0},.45f,.39f);
      m.st=warm;m.box(c+vec3{0,6.42f,0},{6,.056f,.29f});
      if(nr)emit.push_back({2,c+vec3{6,11.38f,0}});
    }
  }
  // A glazed arcade is set into the lowest four metres of each podium.
  // Build its relief only for the nearest streaming tier.
  struct ShopBay {vec3 center,normal;float half;vec4 art;unsigned hue;int style;};
  std::vector<ShopBay> baysBehind;
  const ShopBay *shopBehind(vec3 p)const{
    const ShopBay *best=nullptr;
    float cost=1e6f;
    for(const ShopBay &b:baysBehind){
      vec3 offset=flat(p-b.center);
      float depth=-dot(b.normal,offset);
      if(depth<-.07f||depth>6.9f)continue;
      float w=fabsf(dot(cross(b.normal,vec3{0,1,0}),offset));
      if(w>b.half+.14f)continue;
      float k=depth+.23f*w;
      if(k<cost){best=&b;cost=k;}
    }
    return best;
  }
  inline static vec4 vArt[10];
