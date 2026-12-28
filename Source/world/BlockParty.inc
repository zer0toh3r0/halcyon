  // ---- the block party's own block: what surrounds the old street, and how it looks from far away ----
  // Buildings of 33_block as lots, so that the far version has the same outlines and colours.
  static std::vector<Lot> skateOld(int n) {
    std::vector<Lot> o;
    int k = 0;
    auto add = [&](float x0, float x1, float z0, float z1, unsigned wall, unsigned trim, int floors, int style, bool north) {
      if (north != (n == 47)) return;
      Lot l;
      l.p = {{x0, z1}, {x1, z1}, {x1, z0}, {x0, z0}};
      l.face = {(uint8_t)(z1 < 60 && z1 > 50  ? FC_REAR
                          : z0 > 0 && z1 < 46 ? FC_PARTY
                                              : FC_STREET),
                FC_PARTY, (uint8_t)(z0 > 0 ? FC_STREET : FC_REAR), FC_PARTY};
      l.use = US_RETAIL;
      l.floors = floors;
      l.seed = 7 + k++;
      l.style = style;
      l.G = 4.3f;
      l.F = 3.3f;
      l.H = 4.3f + floors * 3.3f;
      l.wall = wall;
      l.trim = trim;
      l.mat = M_FACADE;
      l.corner = false;
      l.main = false;
      Tier t;
      t.p = l.p;
      t.face = l.face;
      t.y0 = 0;
      t.y1 = l.H;
      l.tier.push_back(t);
      o.push_back(l);
    };
    struct R {
      float w;
      unsigned c, t;
      int f, s;
    };
    float x = -75;
    for (R r : {R{14, 0x8a4632, 0xb8a88c, 4, 0}, R{12, 0x5a3a30, 0xc8bca4, 5, 0}, R{16, 0xb9ae98, 0xd4cab4, 5, 1}, R{15, 0x3f5a58, 0x7a9a94, 4, 6},
                R{13, 0x9c5238, 0xcabfa4, 5, 0}, R{14, 0xc7a27a, 0xe0d2b4, 4, 0}, R{14, 0x74382c, 0xb0a08a, 6, 0}, R{13, 0xcfc8b8, 0xe8e2d2, 4, 6},
                R{14, 0x6a4438, 0x8c7c6a, 4, 6}, R{13, 0x935040, 0xc4b69c, 5, 0}, R{12, 0xa89a84, 0xcabea6, 6, 1}}) {
      add(x, x + r.w, -27.5f, -11.5f, r.c, r.t, r.f, r.s, true);
      x += r.w;
    }
    x = 44;
    for (R r : {R{15, 0x7c4030, 0xb0a08a, 2, 0}, R{14, 0xb09a7c, 0xd0c4a8, 3, 0}, R{15, 0x5c3830, 0x9a8a76, 2, 6}, R{14, 0x94543c, 0xc4b69c, 3, 0},
                R{16, 0x8a8276, 0xb4ac9c, 2, 1}, R{14, 0x6e3a2e, 0xb0a08a, 3, 0}}) {
      add(x - r.w, x, 45, 59, r.c, r.t, r.f, r.s, false);
      x -= r.w;
    }
    add(-60, -44, 11, 45, 0x8a4a36, 0xc4b69c, 3, 0, false);
    add(-75, -60, 11, 45, 0xb4a68c, 0xd8ccb0, 4, 1, false);
    add(60, 75, 11, 45, 0x6a3c30, 0xb8a88c, 3, 0, false);
    add(44, 60, 11, 45, 0x9c8a70, 0xc8bca4, 3, 0, false);
    return o;
  }
  
  static std::vector<Lot> skateLots(int n) {
    std::vector<Lot> o;
    Rng r(n * 11 + 3);
    Poly all = {{-75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -64.5f : 11.f}, {75, n == 47 ? -11.5f : 64.5f}, {-75, n == 47 ? -11.5f : 64.5f}};
    std::vector<Side> yard;
    for (auto &s : sides(all))
      if (!(s.st >= 0 && s.st == 47) && !(n == 47 && s.n.y > .9f) && !(n == 46 && s.n.y < -.9f)) yard.push_back(s);
    auto put = [&](float x0, float x1, float z0, float z1, int use) { o.push_back(makeLot({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, use, yard, r)); };
    auto row = [&](float x0, float x1, float z0, float z1, const char *mix) {
      float x = x0;
      while (x < x1 - .1f) {
        int u = useOf(mix[r.i((int)strlen(mix))]);
        float w = usual(u) * r.r(.9f, 1.15f), e = x + w;
        if (x1 - e < 6) e = x1;
        put(x, e, z0, z1, u);
        x = e;
      }
    };
    if (n == 47) {
      for (float s : {-1.f, 1.f}) {
        float a = s < 0 ? -75.f : 51.f;
        put(a, a + 24, -40.6f, -27.6f, US_TENEMENT);
        put(a, a + 24, -48.6f, -40.6f, US_TENEMENT);
        put(a, a + 24, -64.5f, -48.6f, s < 0 ? US_LOFT : US_TENEMENT);
      }
      row(-51, 51, -64.5f, -47.5f, "TTTTWTL");
    } else {
      row(-44, 44, 59.1f, 64.5f, "T");
      for (float s : {-1.f, 1.f}) {
        float a = s < 0 ? -75.f : 44.f;
        put(a, a + 31, 45.1f, 54, US_TENEMENT);
        put(a, a + 31, 54, 64.5f, US_TENEMENT);
      }
    }
    expose(o);
    return o;
  }
  static std::vector<Spot> skateCars() {
    std::vector<Spot> o;
    for (float x : {-60.f, -50.f, -39.f, -32.5f, 27.f, 35.f, 56.f}) o.push_back({{x, 0, -4.85f}, PI, x == -50 || x == 35 ? 2 : 0});
    for (float x : {-64.f, -54.f, 49.f, 57.f, 64.f}) o.push_back({{x, 0, 4.85f}, 0, x == -64 ? 2 : 0});
    return o;
  }  // both kerbs of the closed street
  // Shops and windows for the walls of the old corner buildings that now stand on an avenue.
  void dress(vec3 o, vec3 r, float w, float H, unsigned wall, unsigned trim, int style, int seed) {
    Lot l;
    l.wall = wall;
    l.trim = trim;
    l.style = style;
    l.mat = M_FACADE;
    l.G = 4.3f;
    l.F = 3.3f;
    l.H = H;
    l.seed = seed;
    l.floors = (int)((H - 4.3f) / 3.3f);
    l.use = US_TENEMENT;
    l.corner = false;
    l.main = true;
    vec3 n = cross(r, vec3{0, 1, 0});
    vec3 a = o + n * .04f, b = a + r * w;
    l.p = {{a.x, a.z}, {b.x, b.z}, {b.x - n.x * 4, b.z - n.z * 4}, {a.x - n.x * 4, a.z - n.z * 4}};
    l.face = {FC_AVENUE, FC_PARTY, FC_PARTY, FC_PARTY};
    MB m = facade(a, r, n);
    if (farView) {
      m.st = wallOf(l);
      flatWall(m, 0, w, 0, l.G);
    }
    auto mods = modules(l, 0, seed);
    for (size_t k = 0; k < mods.size(); k++) module(m, l, mods[k], seed * 31 + (int)k, WALK_AV);
    windows(m, l, w * 1.5f, 0, w, l.G, H);
    if (farView) return;
    m.st = S(trim, M_STONE, .7f, 0, 1);
    m.bbox({0, l.G - .08f, 0}, {w, l.G + .16f, .2f}, 16);
    if (w > 12) escapeLite(m, w * .5f - 2, 4, l.G, l.floors, l.F, seed);
  }
  void skateEdges(int n) {
    const vec3 W_{0, 0, 1}, E_{0, 0, -1};
    if (n == 47) {
      dress({-75, CURB, -27.5f}, W_, 16, 17.5f, 0x8a4632, 0xb8a88c, 0, 3);
      dress({75, CURB, -11.5f}, E_, 16, 24.1f, 0xa89a84, 0xcabea6, 1, 5);
    } else {
      dress({-75, CURB, 11}, W_, 34, 17.5f, 0xb4a68c, 0xd8ccb0, 1, 8);
      dress({75, CURB, 45}, E_, 34, 14.2f, 0x6a3c30, 0xb8a88c, 0, 12);
    }
    MB m = mb();
    m.st = S(0xd8d6cc, M_PAINT, .7f);
    if (n == 46)
      for (float s : {-1.f, 1.f})
        for (int i = 0; i < 10; i++) {
          float z = lerpM(-5.4f, 5.4f, (i + .5f) / 10), y = farView ? .045f : .012f;
          m.quad({s * 77.6f - 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z + .28f}, {s * 77.6f + 1.4f, y, z - .28f}, {s * 77.6f - 1.4f, y, z - .28f});
        }
  }
  
  void keepHalf(bool north) {
    for (Mesh *q : {&mesh, &glass}) {
      std::vector<uint32_t> idx, map(q->v.size(), ~0u);
      // A building owns ranges in both index arrays and in the collision
      // list. Move the ends of those ranges with the triangles we keep.
      std::vector<uint32_t> offsets(q->i.size() / 3 + 1);
      std::vector<Vtx> v;
      for (size_t i = 0; i + 2 < q->i.size(); i += 3) {
        offsets[i / 3] = (uint32_t)idx.size();
        float z = (q->v[q->i[i]].p.z + q->v[q->i[i + 1]].p.z + q->v[q->i[i + 2]].p.z) / 3;
        if ((z < 0) != north || (fabsf(q->v[q->i[i]].p.x) > 74.7f && fabsf(q->v[q->i[i]].p.x) < 75.35f &&
                                 fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 1]].p.x) + fabsf(q->v[q->i[i]].p.x - q->v[q->i[i + 2]].p.x) < .01f &&
                                 q->v[q->i[i]].p.y > .1f && fabsf(z) > 9))
          continue;
        for (int k = 0; k < 3; k++) {
          uint32_t a = q->i[i + k];
          if (map[a] == ~0u) {
            map[a] = (uint32_t)v.size();
            v.push_back(q->v[a]);
          }
          idx.push_back(map[a]);
        }
      }
      offsets.back() = (uint32_t)idx.size();
      for (Part &p : parts) {
        size_t &first = q == &mesh ? p.i0 : p.g0;
        size_t &last = q == &mesh ? p.i1 : p.g1;
        first = offsets[first / 3];
        last = offsets[last / 3];
      }
      q->v = std::move(v);
      q->i = std::move(idx);
    }
    auto drop = [&](auto &v, auto z) { v.erase(std::remove_if(v.begin(), v.end(), [&](const auto &e) { return (z(e) < 0) != north; }), v.end()); };
    std::vector<int> kept(sol.size() + 1);
    for (size_t i = 0; i < sol.size(); i++) kept[i + 1] = kept[i] + ((sol[i].cz < 0) == north);
    for (Part &p : parts) {
      p.s0 = kept[p.s0];
      p.s1 = kept[p.s1];
    }
    parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part &p) { return p.s0 == p.s1; }), parts.end());
    drop(sol, [](const Solid &s) { return s.cz; });
    drop(rails, [](const Rail &r) { return (r.p[0].z + r.p.back().z) * .5f; });
    drop(emit, [](const Emitter &e) { return e.p.z; });
    drop(props, [](const Prop &p) { return p.p.z; });
  }
  void skateNear(const Block &b) {
    ground_();
    plaza();
    park();
    street();
    city();
    keepHalf(b.n == 47);
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    skateEdges(b.n);
    for (auto &l : skateLots(b.n)) raise(l, b.id);
    sidewalkLife(b, skateLots(b.n));
  }
  void skateFar(const Block &b) {
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    for (auto &p : b.pad) pavement(p, {}, 0, false);
    skateEdges(b.n);
    for (auto &l : skateLots(b.n)) raise(l, b.id);
    for (auto &l : skateOld(b.n)) {
      raise(l, b.id);
    }
    if (b.n == 47) return;
    MB m = mb();
    const float y = CURB + .03f;
    m.st = S(0x8a8078, M_PAVER, .85f);
    m.quad({-44, y, 45}, {0, y, 45}, {0, y, 11}, {-44, y, 11});
    m.st = S(0x3a3a3c, M_ASPHALT);
    m.quad({0, y, 45}, {44, y, 45}, {44, y, 11}, {0, y, 11});
    m.st = S(0x7d7a74, M_PAVER, .85f);
    m.bbox({-44, CURB, 31}, {-6, 1.4f, 45}, 4);
    m.st = S(0x8a3f2c, M_BRICK, .9f);
    m.quad({-27, CURB, 27.4f}, {-10, CURB, 27.4f}, {-10, 1.42f, 31}, {-27, 1.42f, 31});
    m.st = S(0xb08a5a, M_PLY, .5f);
    m.bbox({15.4f, CURB, 22.4f}, {28.4f, 1, 27.6f}, 4);
    m.st = S(0x9d978e, M_STONE, .8f, 0, .6f);
    m.cyl({fountain.x, CURB, fountain.z}, {fountain.x, CURB + .46f, fountain.z}, fountainR, fountainR, 14);
    m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
    m.cyl({fountain.x, CURB + .46f, fountain.z}, {fountain.x, CURB + .47f, fountain.z}, fountainR - .4f, fountainR - .4f, 14);
    static const unsigned lf[] = {0xd99a1e, 0xc8761c, 0xb7a52a, 0xa8451c};
    int k = 0;
    for (vec2 t : {vec2{-41.6f, 12.8f}, vec2{-38, 12.8f}, vec2{-7.8f, 12.8f}, vec2{-4.4f, 12.8f}, vec2{-42, 42.8f}, vec2{-33, 43}, vec2{-24, 42.8f},
                   vec2{-16, 43}, vec2{-9, 42.6f}, vec2{12, 41.5f}, vec2{18, 41.8f}, vec2{37, 41.8f}})
      farTree({t.x, t.y > 40 && t.x < 0 ? 1.4f : CURB, t.y}, lf[k++ % 4]);
  }
  void protoProp(int k) {  // prototypes stand on y = 0 and face +x
    const float y0 = CURB;
    bool shift = true;
    switch (k) {  // the old block's fixtures were drawn standing on its sidewalk
      case PR_LAMP:
        lamp(0, 0, 0);
        break;
      case PR_HYDRANT:
        hydrant(0, 0, 0);
        break;
      case PR_MAILBOX:
        mailbox(0, 0, 0);
        break;
      case PR_NEWSBOX:
        newsbox(0, 0, 0, 1);
        break;
      case PR_NEWS2:
      case PR_NEWS3:
      case PR_NEWS4:
        newsbox(0, 0, 0, k == PR_NEWS2 ? 0 : k - PR_NEWS2 + 1);
        break;
      case PR_TRASH:
        trash(0, 0);
        break;
      case PR_PHONE:
        payphone(0, 0, 0);
        break;
      case PR_METER:
        meter(0, 0, 0);
        break;
      case PR_SHELTER:
        busShelter(0, 0, 0);
        break;
      case PR_BIKERACK:
        bikeRack(0, 0, 0, 2);
        break;
      case PR_HOTDOG:
        hotdog(0, 0, 0);
        break;
      case PR_AFRAME:
        aFrame(0, 0, 0, tPosters[5]);
        break;
      default:
        shift = false;
        break;
    }
    if (shift) {
      for (auto &v : mesh.v) v.p.y -= y0;
      for (auto &v : glass.v) v.p.y -= y0;
      for (auto &s : sol) {
        s.y0 -= y0;
        s.ya -= y0;
        s.yb -= y0;
      }
      for (auto &r : rails)
        for (auto &p : r.p) p.y -= y0;
      for (auto &e : emit) e.p.y -= y0;
      return;
    }
    switch (k) {
      case PR_SIGNAL:
        mastArm(false);
        break;
      case PR_SIGNAL_B:
        mastArm(true);
        break;
      case PR_SIGPOLE:
        shortSignal();
        break;
      case PR_CONE:
        cone(0, 0);
        solid(SOL_CYL, {0, 0, 0}, {.13f, 0, .13f}, 0, 0, .62f, .62f, SF_WOOD, true);
        break;
      case PR_SAWHORSE:
        sawhorse(0, 0, 0);
        break;
      case PR_BENCH:
        bench(0, 0, 0);
        break;
      case PR_TREE_A:
        tree(0, 0, 7.5f, 0xb7a52a, 31, true, 430);
        break;
      case PR_TREE_B:
        tree(0, 0, 7, 0xd99a1e, 32, true, 430);
        break;
      case PR_TREE_C:
        tree(0, 0, 8.2f, 0xc8761c, 33, true, 430);
        break;
      case PR_DUMPSTER:
        dumpster(0, 0, 0, 0x24553a, 1);
        break;
      case PR_JERSEY:
        jersey(0, 0, 0, 4, 0xb8b2a6, 0);
        break;
      case PR_GARBAGE:
        garbage(0, 0, 8, 4);
        break;
      case PR_SIGNPOST:
        signPost();
        break;
      case PR_SHED:
        shedBay();
        break;
      case PR_NEWSSTAND:
        newsstand();
        break;
      case PR_CART:
        foodCart();
        break;
      case PR_PLANTER:
        roundPlanter();
        break;
      case PR_TOLLARM:
        tollArm();
        break;
      default:
        break;
    }
  }
  void farTree(vec3 p, unsigned leaf) {
    MB m = mb();
    m.st = S(0x4a3a2c, M_WOOD, .9f, 0, 1);
    m.cyl(p, p + vec3{0, 4.6f, 0}, .13f, .08f, 3, false);
    m.crown(p + vec3{0, 5.4f, 0}, {1.75f, 2.0f, 1.75f}, rgb(leaf), p.x + p.z);
  }
  // Posts, props and people magnets along the kerbs of a block; from afar only the trees.
  void sidewalkLife(const Block &b, const std::vector<Lot> &lots) {
    Street st = furnish(b, lots);
    static const unsigned lf[] = {0xb7a52a, 0xd99a1e, 0xc8761c};
    if (farView) {
      for (auto &i : st.item)
        if (i.kind >= PR_TREE_A && i.kind <= PR_TREE_C) farTree(i.p, lf[i.kind - PR_TREE_A]);
      return;
    }
    if (b.special == BK_CITY) {
      size_t k = 0;
      for (auto &p : b.pad) {
        pavement(p, st.cut, k, true);
        k += sides(p).size();
      }
    }
    for (auto &i : st.item) {
      if (i.kind < PR_COUNT)
        prop(i.kind, i.p, i.yaw);
      else if (i.kind == IT_SUBWAY)
        station(i.p, i.yaw);
      else if (i.kind == IT_VENT)
        vent(i.p, i.yaw);
      else if (i.kind == IT_STEAM)
        steamStack(i.p.x, i.p.z);
    }
    posts(b);
  }
  void posts(const Block &b) {
    for (auto &c : corners(b)) {
      if (b.special == BK_BRYANT && (c.p.z < stZ(b.n + 1) || c.p.z > stZ(b.n))) continue; /* its other half does that corner */
      if (c.kind >= 1 && c.kind <= 3)
        prop(c.kind == 1 ? PR_SIGNAL : c.kind == 2 ? PR_SIGNAL_B : PR_SIGPOLE, c.p, c.yaw);
      else if (c.kind == 4)
        cornerLamp(c);
    }
  }
  void openGround(const Lot &l, int salt) {
    if (l.use == US_PARKING)
      parkingLot(l, salt);
    else if (l.use == US_POCKET)
      pocket(l);
    else if (l.use == US_SITE)
      site(l);
  }
  void cityBlock(const Block &b) {
    roads(avX(b.i), avX(b.i + 1), stZ(b.n + 1), stZ(b.n));
    auto lots = plan(b);
    if (farView)
      for (auto &p : b.pad) pavement(p, {}, 0, false);
    sidewalkLife(b, lots);
    for (auto &l : lots) {
      if (l.tier.empty())
        openGround(l, b.id);
      else
        raise(l, b.id);
    }
    if (!farView) yards(b, lots);
  }
  // Courtyards between the rows: board fences, a tree, laundry lines.
  void yards(const Block &b, const std::vector<Lot> &lots) {
    Rng r(b.id + 7);
    for (auto &p : b.pad) {
      Poly in = insetPoly(p, [](vec2 n) { return walkDepth(n) + .5f; });
      if (in.size() >= 3) padPoly(in, CURB + .006f, S(0x7c766c, M_STONE, .95f, 0, .5f), Finish(), 0);
    }
    int hung = 0;
    for (auto &l : lots)
      for (size_t i = 0; i < l.p.size(); i++)
        if (l.face[i] == FC_REAR && (l.use == US_TENEMENT || l.use == US_BROWNSTONE) && r.chance(.8f)) {
          vec2 a = l.p[i], e = l.p[(i + 1) % l.p.size()], d = norm(e - a), n{-d.y, d.x};
          vec2 q = a + n * 6.f;
          bool hit = false;
          for (auto &o : lots)
            if (inside(o.p, q) || inside(o.p, a + n * 3.f)) hit = true;
          if (hit || fabsf(d.x) < .9f) continue;
          MB m = mb();
          m.st = S(0x6a5a46, M_WOOD, .9f);
          vec3 A{a.x, CURB, a.y}, B{q.x, CURB, q.y};
          float yf = atan2f(B.z - A.z, B.x - A.x);
          m.X = mAt((A + B) * .5f, yf);
          m.box({0, .95f, 0}, {len(B - A) * .5f, .95f, .03f}, 4);
          m.X = mat4();
          solid(SOL_BOX, (A + B) * .5f, {len(B - A) * .5f, 0, .05f}, yf, 0, CURB + 1.9f, CURB + 1.9f, SF_WOOD, true);
          if (r.chance(.25f)) {
            vec2 t = (a + e) * .5f + n * 4.f;
            prop(PR_TREE_A + r.i(3), {t.x, CURB, t.y}, r.r(0, 6));
          }
          if (hung < 3 && len(e - a) > 6 && r.chance(.3f)) {
            hung++;
            vec2 f = e - d * .5f, g = f + n * 7.f;
            laundry({f.x, 9, f.y}, {g.x, 9.2f, g.y}, r.i(99));
          }
        }
  }
  // Survey pillars share their exact coordinates with the dynamic signal art.
  static void signalHeads(int nd,std::vector<SignalHead>& out){
    out.clear();
    auto &j=gMap.node[nd];
    for(int id:gMap.hCross[nd]){
      auto &s=gMap.hStep[id];
      auto &r=gMap.road[s.rd];
      vec3 a=gMap.hFoot[s.a],b=gMap.hFoot[s.b];
      vec3 d=norm(r.p[nd==r.n0?1:0]-j.p),side{-d.z,0,d.x};
      // Put the shaft inside the largest clear sector at this corner. On a
      // skew approach the kerb bisector alone can run through the crossing.
      const auto &arr=gMap.hCross[nd];
      size_t idx=(std::find(arr.begin(),arr.end(),id)-arr.begin());
      const auto &t=gMap.hStep[arr[(idx+arr.size()-1)%arr.size()]];
      const auto &prev=gMap.road[t.rd];
      vec3 A=norm(flat(b-a)),B=norm(flat(gMap.hFoot[t.a]-a)),C=norm(prev.p[nd==prev.n0?1:0]-j.p);
      vec3 to=norm(flat(j.p-a)),foot=a;
      float best=10;
      for(int k=0;k<16;k++){
        vec3 u=yawDir(k*TAU/16.f);
        float score=std::max({dot(u,A),dot(u,B),dot(u,C),dot(u,d)})-.12f*dot(u,to);
        if(score<best){best=score;foot=a+u*2.52f;}
      }
      const float laneCentre=.5f*(r.fwd.front()+r.fwd.back());
      vec3 head=a+side*(r.hw+2.9f-laneCentre)-d*1.8f;
      head.y=5.42f;
      out.push_back({head,d,s.phase,false,foot});
      vec3 w=norm(flat(b-a));
      out.push_back({foot+w*.135f+vec3{0,2.38f,0},w,s.phase==0?1:0,true,foot});
    }
  }
  static void halParking(const Block &b,std::vector<Spot>& spot,std::vector<vec3>& stops,
                         std::vector<Item>& rack,Kit *self=nullptr){
    if(b.special==BK_OLD_TOWN||b.special==BK_ROOKERY)return;
    if(RoadMap::canalPlot(b.i,b.n)||RoadMap::reservedPlot(b.i,b.n)||b.i==3)return;
    int sideId=0;
    for(const Poly &p:b.pad)for(const auto &s:sides(p)){
      int key=b.id*977+sideId++*61;
      if(s.L<58||s.bway)continue;
      vec2 m=(s.a+s.b)*.5f;
      int near=gMap.nearest({m.x,0,m.y});
      if(near<0)continue;
      const auto &r=gMap.road[gMap.lane[near].road];
      if(r.hw>=11||r.kind==RK_BRIDGE)continue;
      vec3 base{s.a.x,0,s.a.y},d{s.d.x,0,s.d.y},n{s.n.x,0,s.n.y};
      vec3 f=d*-1.f;
      auto clear=[](vec3 pt,float rad){
        return halJobClear(pt.x,pt.z,rad)&&!halNearStop(pt.x,pt.z,rad)
         &&!(pt.x>49&&pt.x<106&&pt.z>290&&pt.z<315)
         &&!(pt.x>-54&&pt.x<40&&pt.z>201&&pt.z<211);
      };
      vec3 mid=base+d*(s.L*.5f)-n*1.43f+vec3{0,CURB,0};
      bool bus=key%8==0&&s.L>78&&clear(mid,6);
      if(bus) {
        stops.push_back(mid);
        if(self)self->prop(PR_SHELTER,mid,atan2f(n.z,n.x));
      }else if(key%5==1&&clear(mid,3)){
        rack.push_back({PR_BIKERACK,mid,atan2f(f.z,f.x)});
        if(self)self->prop(PR_BIKERACK,mid,rack.back().yaw);
      }
      if(self)continue;
      for(float t=17+key%7;t<s.L-16;t+=key%31==1?10.3f:6.8f){
        vec3 q=base+d*t+n*1.28f;
        if((bus&&fabsf(t-s.L*.5f)<14)||!clear(q,4))continue;
        float station;
        int k=gMap.nearest(q,&station,f,false,7);
        if(k<0||station<10||gMap.lane[k].len-station<10)continue;
        spot.push_back({q,atan2f(f.z,f.x),key%23==1?1:key%31==1?2:0});
      }
    }
  }
  void halPaint(vec3 a,vec3 b,float w,Finish f,float h=.009f){
    if(len(flat(a-b))<.04f)return;
    MB m=mb();m.st=f;
    vec3 d=norm(flat(b-a)),n=vec3{-d.z,0,d.x}*(w*.5f);
    a.y=b.y=h;
    m.quad(a+n,b+n,b-n,a-n);
  }
  void halRoad(const Road &r,bool nearDetail){
    bool wide=r.hw>=11;
    auto a=r.p.front(),b=r.p.back();
    vec3 d=norm(b-a),n{-d.z,0,d.x};
    a+=d*r.stop[0];b=b-d*r.stop[1];
    float L=dot(d,b-a);if(L<3)return;
    // Inlaid gutters stop before the raised crossings. Keep all tyre paths on asphalt.
    if(r.hw<6 && nearDetail){
      bool old=districtAt((a+b)*.5f)==DS_OLD_TOWN;
      for(float s:{-1.f,1.f}){
        vec3 u=n*(s*(r.hw-.53f));
        halPaint(a+u,b+u,1.02f,old?S(0x756653,M_PAVER,.71f):S(0x454954,M_CONCRETE,.76f,0,.81f),.006f);
        halPaint(a+u-n*(s*.48f),b+u-n*(s*.48f),.065f,S(old?0xb08d56:0x887563,M_STEEL,.45f,0,.67f),.012f);
      }
    }
    Finish amber=S(0xe4ac4b,M_PAINT,.6f,.016f),white=S(0xcfd8d9,M_PAINT,.6f,.008f);
    for(float side:{-1.f,1.f}){
      vec3 u=n*side;
      halPaint(a+u*.14f,b+u*.14f,.104f,amber);
      if(wide)halPaint(a+u*(r.hw-.69f),b+u*(r.hw-.69f),.16f,white);
      if(!nearDetail)continue;
      float offset=wide?(r.fwd[0]+r.fwd[1])*.5f:r.hw-2.67f;
      for(float t=2;t<L-3;t+=wide?8:9.5f)
        halPaint(a+d*t+u*offset,a+d*(t+(wide?3.2f:1.55f))+u*offset,.13f,white);
      vec3 p=side>0?b:a;
      halPaint(p+u*.32f,p+u*(wide?r.hw-1.f:offset),.36f,white);
      if(!wide||L<33)continue;
      auto &j=gMap.node[side>0?r.n1:r.n0];
      vec3 f=d*side;
      for(int id:j.in){
        auto &lane=gMap.lane[id];
        if(&gMap.road[lane.road]!=&r)continue;
        bool straight=false;int turn=0;
        for(int k:lane.next){
          auto &link=gMap.lane[k];
          if(link.turn==0)straight=true;else turn=link.turn;
        }
        vec3 c=p+u*r.fwd[lane.idx]-f*8.6f;
        auto tip=[&](vec3 at,vec3 axis,float stroke){
          for(int i=0;i<7;i++){
            float z=i/7.f;
            halPaint(at+axis*(stroke*z),at+axis*(stroke*(i+1)/7.f),(.95f-.84f*z)*stroke,white);
          }
        };
        halPaint(c-f*2.35f,c+f*(straight?1.14f:.05f),.205f,white);
        if(straight)tip(c+f*1.14f,f,1.19f);
        if(turn){
          vec3 b=u*float(turn);
          halPaint(c-f*.24f,c+b*.77f+f*.08f,.207f,white);
          tip(c+b*.68f+f*.075f,b,.72f);
        }
      }
    }
  }
  void halJunction(int nd){
    auto &j=gMap.node[nd];
    MB m=mb();
    auto paint=S(0xd3dadb,M_PAINT,.62f,.006f);
    if(j.radial)for(int id:j.in){
      auto &src=gMap.lane[id];
      if(src.idx!=0||src.right<0)continue;
      for(int k:src.next){
        auto &lk=gMap.lane[k];
        if(lk.turn||strcmp(gMap.road[lk.road].name,"THE RING"))continue;
        // The dashed divider follows the bend, clear of the zebra bars.
        auto dash=[&](float t){
          vec3 a=gMap.at(k,t-.42f),b=gMap.at(k,t+.42f);
          vec3 f=norm(b-a);
          return gMap.at(k,t)+vec3{-f.z,0,f.x}*2.f;
        };
        for(float t=5.8f;t<lk.len-6.9f;t+=4.2f)
          halPaint(dash(t),dash(t+1.36f),.145f,paint,.010f);
      }
    }
    for(int k:gMap.hCross[nd]){
      auto &s=gMap.hStep[k];
      auto &r=gMap.road[s.rd];
      vec3 a=gMap.hFoot[s.a],b=gMap.hFoot[s.b], across=norm(flat(b-a));
      float dist=len(a-b);
      for(float t=3.65f;t<dist-3.1f;t+=1.17f) {
        vec3 c=a+across*t,u{-across.z*1.33f,0,across.x*1.33f};
        halPaint(c-u,c+u,.46f,paint,.011f);
      }
    }
    std::vector<SignalHead> heads;
    signalHeads(nd,heads);
    for(auto &h:heads){
      float hh=h.walk?.18f:.48f;
      streetTag(solid(SOL_BOX,h.p,{.18f,0,.18f},0,h.p.y-hh,h.p.y+hh,h.p.y+hh,SF_METAL,true),h.post,ST_SIGNAL,true);
      if(!h.walk){
        vec3 a=h.post+vec3{0,5.88f,0},b=h.p+vec3{0,.60f,0};
        streetTag(solid(SOL_BOX,(a+b)*.5f,{len(flat(b-a))*.5f,0,.085f},atan2f(b.z-a.z,b.x-a.x),
                        std::min(a.y,b.y)-.09f,std::max(a.y,b.y)+.09f,std::max(a.y,b.y)+.09f,SF_METAL,true),h.post,ST_SIGNAL,true);
        streetTag(solid(SOL_CYL,h.post,{.125f,0,.125f},0,0,5.95f,5.95f,SF_METAL,true),h.post,ST_SIGNAL);
      }
      if(streetDown(h.post,ST_SIGNAL)){
        if(!h.walk)streetRemnant(h.post,h.n,.23f,false);
        continue;
      }
      if(!h.walk){
        vec3 cap=h.post+vec3{0,5.88f,0},elb=h.p+vec3{0,.60f,0};
        m.st=S(0x414d5d,M_PLAIN,.29f);
        m.cyl(h.post,cap,.112f,.073f,7);
        m.cyl(cap,elb,.076f,.063f,6);
        m.cyl(elb,h.p,.046f,.046f,5);
        m.cyl(h.post,h.post+vec3{0,.59f,0},.205f,.159f,7);
        m.st=S(0x76ecfa,M_PLAIN,.27f,.73f);
        m.cyl(h.post+vec3{0,.60f,0},h.post+vec3{0,.65f,0},.115f,.115f,7,false);

      }
      housing(m,h.p,atan2f(h.n.z,h.n.x),h.walk);
    }
  }

  void halPad(const Block &b,bool nearDetail){
    if(b.special==BK_OLD_TOWN||b.special==BK_ROOKERY){quayBlock(b,nearDetail);return;}
    int i=b.i,n=b.n,ix=0;
    bool yard=RoadMap::reservedPlot(i,n),canal=RoadMap::canalPlot(i,n);
    bool garage=(i==6&&n==38)||(i==19&&n==46)||(i==0&&n==40);
    for(const Poly &p:b.pad){
      std::vector<std::vector<Cut>> cc;
      if(nearDetail)for(const auto &s:sides(p)){
        cc.emplace_back();
        auto &v=cc.back();
        if(s.L>14){
          v.push_back({1.5f,5.1f});v.push_back({s.L-5.1f,s.L-1.5f});
          if(garage&&s.n.y<-.9f){
            float x=i==6?-530.5f:i==19?1170.5f:-1584.5f;
            float t=(x-s.a.x)*s.d.x;
            v.push_back({t-5.5f,t+5.5f});
          }
          if(yard&&s.L>31)v.push_back({s.L*.5f-5.8f,s.L*.5f+5.8f});
        }
      }
      pavement(p,cc,0,nearDetail);
      if(!yard&&!canal){
        Poly parcel=insetPoly(p,[&](vec2 e){return garage&&e.y<-.9f?18.f:8.f;});
        if(parcel.size()>=3 && fabsf(polyArea(parcel))>200)halParcel(b,parcel,ix,nearDetail);
      }
      ++ix;
    }
    if(nearDetail){
      std::vector<Spot> spots;
      std::vector<vec3> stops;
      std::vector<Item> racks;
      halParking(b,spots,stops,racks,this);
    }
  }
  void halChunk(int cx,int cz,bool nearDetail){
    farView=!nearDetail;
    float x0=MAP_X0+cx*HAL_CHUNK,z0=MAP_Z0+cz*HAL_CHUNK,x1=x0+HAL_CHUNK,z1=z0+HAL_CHUNK;
    auto here=[&](float x,float z){return x>=x0&&x<x1&&z>=z0&&z<z1;};
    MB m=mb();
    auto curb=S(0x78838f,M_STONE,.68f),paver=S(0x868c95,M_SIDEWALK,.77f),tar=S(0x454451,M_ASPHALT,.79f,0,.24f);
    auto clipped=[&](float a,float b,float c,float d,int kind){
      a=std::max(a,x0);b=std::min(b,x1);c=std::max(c,z0);d=std::min(d,z1);
      if(a>=b||c>=d)return;
      if(kind<3){
        bool foot=kind==1;
        float y=foot?CURB:0;
        padPoly({{a,c},{b,c},{b,d},{a,d}},y,foot?paver:tar,curb,foot?CURB:kind==2?.91f:0.f);
        if(nearDetail&&kind)solidBox({a,foot?0.f:-.91f,c},{b,y,d},foot?SF_CONCRETE:SF_ASPHALT,true);
      }else{
        if(kind==3){streetQuay(a,b,c,d,nearDetail,curb);return;}
        float y=kind==4?-.02f:kind==5?CURB:.94f;
        vec3 o{(a+b)*.5f,0,(c+d)*.5f},h{(b-a)*.5f,0,(d-c)*.5f};
        m.st=curb;
        m.box(o+vec3{0,(y-4.1f)*.5f,0},h+vec3{0,(y+4.1f)*.5f,0});
        if(kind==4)return;
        if(nearDetail)solidBox({a,-4.1f,c},{b,y,d},SF_CONCRETE);
        if(kind==5){
          // Flush rescue bay. The swimmer can vault directly onto the walk.
          vec3 d=h.x>h.z?vec3{1,0,0}:vec3{0,0,1};
          vec3 u{d.z,0,d.x};
          m.st=S(0xf5c073,M_PLAIN,.36f,.25f);
          m.box(o+vec3{0,y-.024f,0},h+vec3{.012f,.026f,.012f});
          if(!nearDetail)return;
          for(float sign:{-1.f,1.f}){
            m.st=S(0xd5994b,M_METAL,.42f,0,.62f);
            m.box(o+d*(sign*.54f)+vec3{0,-1.34f,0},d*.042f+u*.318f+vec3{0,1.46f,0});
            m.st=S(0x69ffd6,M_GLOW,.38f,1.55f);
            m.box(o+d*(sign*1.35f)+vec3{0,-.08f,0},d*.095f+u*.26f+vec3{0,.23f,0});
          }
          m.st=S(0x9ca7a6,M_METAL,.29f,0,.71f);
          for(int k=0;k<8;k++)m.box(o+vec3{0,-.19f-k*.34f,0},d*.55f+u*.312f+vec3{0,.031f,0});
          return;
        }
        m.st=S(0x253342,M_PLAIN,.29f);
        m.box(o+vec3{0,y-.038f,0},h+vec3{.036f,.06f,.036f});
        m.st=S(0xef9648,M_PLAIN,.40f,.38f);
        m.box(o+vec3{0,y-.136f,0},h+vec3{.014f,.028f,.014f});
      }
    };
    auto walk=[&](float a,float b,float c,float d){clipped(a,b,c,d,1);};
    auto wall=[&](bool vertical,float axis,float a,float b,bool lip){
      if(vertical?(axis+.24f<x0||axis-.24f>x1||b<=z0||a>=z1):(axis+.24f<z0||axis-.24f>z1||b<=x0||a>=x1))return;
      auto part=[&](float lo,float hi,int kind){
        if(vertical)clipped(axis-.24f,axis+.24f,lo,hi,kind);
        else clipped(lo,hi,axis-.24f,axis+.24f,kind);
      };
      if(!lip||b-a<26.f){part(a,b,lip?3:4);return;}
      int count=std::max(1,(int)ceilf((b-a)/71.f));
      float step=(b-a)/count,prev=a;
      for(int k=0;k<count;k++){
        float at=a+(k+.5f)*step;
        // Put both sides of each 3.6 m ladder in the same streaming chunk.
        float edge=(vertical?MAP_Z0:MAP_X0)+roundf((at-(vertical?MAP_Z0:MAP_X0))/HAL_CHUNK)*HAL_CHUNK;
        if(fabsf(at-edge)<2.f)at=edge+2.2f;
        part(prev,at-1.8f,3);
        part(at-1.8f,at+1.8f,5);
        prev=at+1.8f;
      }
      part(prev,b,3);
    };
    auto wallX=[&](float x,float a,float b,bool lip=true){wall(true,x,a,b,lip);};
    auto wallZ=[&](float z,float a,float b,bool lip=true){wall(false,z,a,b,lip);};
    for(auto &land:halLandmass)clipped(land.x0,land.x1,land.z0,land.z1,0);
    // Outer shore promenades. Three service slipways are kept open to the water.
    walk(-1770,-1708,-470,450);walk(-1708,-1362,-470,-342);
    walk(-1708,-1553,402,450);walk(-1527,-1362,402,450);
    walk(-1362,-1290,-470,-13);walk(-1362,-1290,13,450);
    wallX(-1770,-470,450);wallX(-1290,-470,-21);wallX(-1290,21,450);wallZ(-470,-1770,-1290);
    wallZ(450,-1770,-1553);wallZ(450,-1553,-1527,false);wallZ(450,-1527,-1290);
    walk(-1158,-1118,-154,-13);walk(-1158,-1118,13,162);
    walk(-1118,-1012,-154,-117);walk(-1118,-1040,126,162);walk(-1040,-1025.4f,124.4f,162);
    walk(-1012,-976,-154,-13);walk(-1012,-976,13,113.6f);
    wallX(-1158,-154,-21);wallX(-1158,21,162);wallX(-976,-154,-21);wallX(-976,21,24);
    wallX(-976,24,44,false);wallX(-976,44,100);wallZ(-154,-1158,-976);wallZ(162,-1158,-1040);
    wallZ(100,-976,-850);wallX(-1040,162,414);wallZ(414,-1040,-850);
    walk(-976,-850,100,113.6f);walk(-1040,-1025.4f,162,414);walk(-1025.4f,-791,400.4f,414);
    walk(-850,-791,100,113.6f);
    for(float a:{-1290.f,-976.f}){
      float b=a==-1290?-1158.f:-850.f;
      clipped(a,b,-21,21,2);
      walk(a,b,-21,-13);walk(a,b,13,21);
      wallZ(-21,a,b);wallZ(21,a,b);
    }
    walk(-850,-791,-981,-298);walk(-850,-791,-254,-13);walk(-850,-791,13,100);walk(-850,-791,414,735);
    walk(1621,1670,-981,432);walk(1621,1670,486,735);
    walk(-625,1460,-1180,-1109);walk(-612,300,861,920);walk(710,1460,861,920);
    walk(300,314.6f,861,1096);walk(695.4f,710,861,1096);walk(314.6f,695.4f,1081.4f,1096);
    // Mitred outer shoulders continue around the Ring's four corner cuts.
    for(const auto &c:RoadMap::cuts)if(c.ring){
      vec2 a,b;RoadMap::rayEnds(c,a,b);
      float xa=c.i==5?-850.f:a.x,xb=c.i==5?b.x:1670.f;
      float za=c.n==33?735.f:-1180.f,zb=c.n==33?920.f:-981.f;
      xa=std::max(xa,x0);xb=std::min(xb,x1);za=std::max(za,z0);zb=std::min(zb,z1);
      if(xa>=xb||za>=zb)continue;
      vec2 e=norm(b-a),u=vec2{-e.y,e.x}*(c.n==33?1.f:-1.f);
      auto p=clipPoly({{xa,za},{xb,za},{xb,zb},{xa,zb}},a+u*11.f,u);
      if(p.size()<3||polyArea(p)<.1f)continue;
      padPoly(p,CURB,paver,curb,CURB);
      if(nearDetail)solidPoly(p,0,CURB,SF_CONCRETE,true);
    }
    wallX(-850,-1180,-298);wallX(-850,-254,-21);wallX(-850,21,24);wallX(-850,24,44,false);
    wallX(-850,44,100);wallX(-850,414,920);wallX(1670,-1180,432);wallX(1670,486,920);
    wallZ(-1180,-850,1670);wallZ(920,-850,-638);wallZ(920,-638,-612,false);wallZ(920,-612,300);wallZ(920,710,1670);
    wallX(300,920,1096);wallX(710,920,1096);wallZ(1096,300,710);
    wallX(170,-298,-254);wallX(790,432,486);
    // Independent tidal gates. Each bridge has an actual deck, sides and
    // uninterrupted footways. Streets that stop here end at a protected quay.
    for(int n:{43,36}){
      float a=n==43?-298.f:432.f,b=n==43?-254.f:486.f,prev=n==43?-850.f:790.f;
      for(int i=n==43?5:17;i<=(n==43?11:22);i++){
        float x=avX(i),w=avHW(i);
        if(RoadMap::tidalGap(i,n)){
          walk(x-w,x+w,stZ(n+1)+stHW(n+1),a);
          walk(x-w,x+w,b,stZ(n)-stHW(n));
          continue;
        }
        float l=x-w-8,r=x+w+8;
        wallZ(a,prev,l);wallZ(b,prev,l);
        clipped(l,r,a,b,2);walk(l,x-w,a,b);walk(x+w,r,a,b);
        wallX(l,a,b);wallX(r,a,b);
        prev=r;
      }
      float last=n==43?170.f:1670.f;
      wallZ(a,prev,last);wallZ(b,prev,last);
    }
    for(const auto &b:gMap.block)if(here((b.x0+b.x1)*.5f,(b.z0+b.z1)*.5f))halPad(b,nearDetail);
    for(const Road &r:gMap.road){
      vec3 p=(r.p.front()+r.p.back())*.5f;
      if(here(p.x,p.z))halRoad(r,nearDetail);
    }
    if(nearDetail)for(int nd=0;nd<(int)gMap.node.size();nd++){
      auto p=gMap.node[nd].p;
      if(here(p.x,p.z))halJunction(nd);
    }
    if(here(fountain.x,fountain.z)){
      if(nearDetail){
        Finish stone=S(0x27323d,M_STONE,.68f),cap=S(0x697981,M_METAL,.27f,.01f,.75f);
    // fountain
    {
      vec3 c = fountain;
      float r0 = fountainR;
      const int N = 20;
      std::vector<vec3> ring;
      for (int i = 0; i < N; i++) {
        float a = TAU * i / N, b = TAU * (i + 1) / N, y = CURB + .46f;
        vec3 o0{c.x + cosf(a) * r0, 0, c.z + sinf(a) * r0}, o1{c.x + cosf(b) * r0, 0, c.z + sinf(b) * r0}, i0 = lerpM(c, o0, 1 - .5f / r0),
                                                                                                           i1 = lerpM(c, o1, 1 - .5f / r0);
        auto up = [](vec3 p, float y) { return vec3{p.x, y, p.z}; };
        m.st = stone;
        m.quad(up(o1, CURB), up(o0, CURB), up(o0, y - .07f), up(o1, y - .07f));
        m.quad(up(i0, CURB), up(i1, CURB), up(i1, y), up(i0, y));
        m.st = cap;
        vec3 e0 = lerpM(c, o0, 1 + .04f / r0), e1 = lerpM(c, o1, 1 + .04f / r0);
        m.quad(up(e1, y - .07f), up(e0, y - .07f), up(e0, y), up(e1, y));
        m.quad(up(e1, y), up(e0, y), up(i0, y), up(i1, y));
        vec3 md = (o0 + o1 + i0 + i1) * .25f;
        solid(SOL_BOX, md, {len(o1 - o0) * .5f, 0, .26f}, atan2f(o1.z - o0.z, o1.x - o0.x), 0, y, y, SF_CONCRETE, true);
        ring.push_back(up(o0, y));
      }
      rail(ring, SF_CONCRETE, "Tide Clock", true);
      m.st = S(0x2a6a70, M_WATER, .05f, 0, .3f);
      m.cyl({c.x, fountainY - .01f, c.z}, {c.x, fountainY, c.z}, r0 - .48f, r0 - .48f, 40);
      m.st = stone;
      m.cyl({c.x, CURB, c.z}, {c.x, 1.05f, c.z}, .34f, .24f, 18);
      m.cyl({c.x, 1.05f, c.z}, {c.x, 1.3f, c.z}, .3f, 1.25f, 28, false);
      m.st = cap;
      m.cyl({c.x, 1.3f, c.z}, {c.x, 1.36f, c.z}, 1.28f, 1.28f, 28, false);
      m.st = S(0x2a6a70, M_WATER, .05f, 0, .6f);
      m.cyl({c.x, 1.31f, c.z}, {c.x, 1.33f, c.z}, 1.2f, 1.2f, 28);
      m.st = stone;
      m.cyl({c.x, 1.33f, c.z}, {c.x, 1.7f, c.z}, .16f, .1f, 14);
      solid(SOL_CYL, {c.x, 0, c.z}, {1.0f, 0, 1.0f}, 0, 0, 1.36f, 1.36f, SF_CONCRETE, true);
      emit.push_back({1, {c.x, 1.72f, c.z}});
    }
        m.st=S(0x42f6db,M_GLOW,.35f,1.25f);
        m.cyl({fountain.x,1.295f,fountain.z},{fountain.x,1.322f,fountain.z},1.295f,1.295f,28,false);
        for(int i=0;i<20;i++){
          float a=i*TAU/20,b=(i+.93f)*TAU/20;
          auto rim=[&](float t,float y){return fountain+vec3{3.71f*cosf(t),y,3.71f*sinf(t)};};
          m.st=S(i%5==0?0xff9632:0x42f6db,M_GLOW,.32f,.84f);
          m.quad(rim(b,.415f),rim(a,.415f),rim(a,.457f),rim(b,.457f));
        }
        lights.push_back({fountain+vec3{0,.92f,0},rgb(0x35dbe5)*4.2f,7.f,{},0});
      }else{
        m.st=curb;
        m.cyl({fountain.x,0,fountain.z},{fountain.x,.59f,fountain.z},3.7f,3.7f,12);
      }
    }
    halLocal(x0,x1,z0,z1,nearDetail);
    halActivities(x0,x1,z0,z1,nearDetail);
    sol.insert(sol.end(),streetExtras.begin(),streetExtras.end());
    streetExtras.clear();
  }
  void blockNear(const Block &b) {
    if (b.special == BK_SKATE) {
      skateNear(b);
      return;
    }
    if (specialNear(b)) {
      posts(b);
      return;
    }
    cityBlock(b);
  }
  void blockFar(const Block &b) {
    farView = true;
    if (b.special == BK_SKATE) {
      skateFar(b);
      return;
    }
    if (specialFar(b)) return;
    cityBlock(b);
  }

  
  static Block beyond(bool north, int i) {
    Block b;
    b.id = 900 + (north ? 40 : 0) + i;
    b.i = i;
    b.n = north ? ST_HI : ST_LO - 1;
    b.special = BK_CITY;
    b.x0 = avX(i) + avHW(i);
    b.x1 = avX(i + 1) - avHW(i + 1);
    b.z0 = stZ(b.n + 1) + 6;
    b.z1 = stZ(b.n) - 6;
    b.pad = {{{b.x0, b.z0}, {b.x1, b.z0}, {b.x1, b.z1}, {b.x0, b.z1}}};
    return b;
  }
  // Between the last avenue and the water at both ends of the map: a strip of park with a path and a railing on the quay.
  void riverEnd(bool west, float x0, float x1, float z0, float z1) {
    const float a = west ? x0 : avX(A1) + 8, b = west ? avX(A12) - 13 : x1, q = west ? x0 : x1, s = west ? 1.f : -1.f;
    MB m = mb();
    Rng r((int)(x0 + z0));
    padPoly({{a, z0}, {b, z0}, {b, z1}, {a, z1}}, CURB, S(0xb4aca0, M_SIDEWALK, .9f), S(0xa09a92, M_STONE, .8f, 0, 1), CURB);
    if (!farView) solidBox({a, -.5f, z0}, {b, CURB, z1}, SF_CONCRETE);
    lawn(std::min(q + s * 5, west ? b - 3.4f : a + 3.4f), std::max(q + s * 5, west ? b - 3.4f : a + 3.4f), z0, z1, CURB + .02f);
    m.st = S(0x7c766a, M_STONE, .95f, 0, .6f);
    if (west)
      m.quad({q, RIVERBED, z0}, {q, RIVERBED, z1}, {q, CURB, z1}, {q, CURB, z0});
    else
      m.quad({q, RIVERBED, z1}, {q, RIVERBED, z0}, {q, CURB, z0}, {q, CURB, z1});
    for (float z = z0 + 6; z < z1 - 4; z += 9)
      grove(r.r(std::min(q + s * 8, west ? b - 6 : a + 6), std::max(q + s * 8, west ? b - 6 : a + 6)), CURB, z + r.r(-2, 2), r.r(7, 11), fall(r),
            (int)(z + x0) & 1023, !farView);
    const float x = q + s * .4f;
    m.st = S(0x3c4a4a, M_METAL, .5f, 0, .3f);
    for (float y : {.4f, .72f, 1.03f}) strut(m, {x, CURB + y, z0}, {x, CURB + y, z1}, .08f, .06f);
    if (farView) return;
    for (float z = z0; z < z1; z += 2.5f) m.box({x, CURB + .5f, z}, {.04f, .5f, .04f}, 12);
    solidBox({x - .05f, 0, z0}, {x + .05f, CURB + 1.06f, z1}, SF_METAL, true);
    for (float z = z0 + 12; z < z1 - 24; z += 26) {
      prop(PR_LAMP, {q + s * 4.4f, CURB, z}, west ? PI : 0);
      prop(PR_BENCH, {q + s * 1.7f, CURB, z + 8}, west ? -PI / 2 : PI / 2);
    }
  }
  void edge(bool north, int i, float x0, float x1, float z0, float z1) {
    roads(x0, x1, z0, z1);
    const float road = north ? stZ(ST_HI) : stZ(ST_LO);
    MB m = mb();
    Block b = beyond(north, i);
    if (i < 0 || i + 1 >= AV_N)
      riverEnd(i < 0, x0, x1, z0, z1);
    else {
      auto lots = plan(b);
      if (farView) pavement(b.pad[0], {}, 0, false);
      sidewalkLife(b, lots);
      for (auto &l : lots) {
        if (l.tier.empty())
          openGround(l, b.id);
        else
          raise(l, b.id);
      }
    }
    Rng r(b.id * 3);
    float zb = north ? z0 : z1 - 22;
    const float sw = (x1 - x0) / roundf((x1 - x0) / 22), bw = sw - 1;
    for (float x = x0; x < x1 - 1; x += sw) {
      float h = 14 + r.r(0, 24) + centre(x, road) * 70;
      m.st = S(rgb(0x8a7c6a) * r.r(.7f, 1.2f), M_FACADE, .9f, 0, r.i(5) / 8.f);
      for (float q : {zb, zb + 22}) {
        MB w = facade({q > zb ? x : x + bw, 0, q}, {q > zb ? 1.f : -1.f, 0, 0}, {0, 0, q > zb ? 1.f : -1.f});
        w.st = m.st;
        float u = r.i(60) * 64.f;
        w.quadUV({0, 0, 0}, {bw, 0, 0}, {bw, h, 0}, {0, h, 0}, {u, 3.4f, u + bw + 1.4f, h + 3.4f});
      }
      m.bbox({x, 0, zb}, {x + bw, h, zb + 22}, 48 | 4 | 8);
      m.st = S(0x5e5850, M_ROOF, .95f);
      m.quad({x, h, zb + 22}, {x + bw, h, zb + 22}, {x + bw, h, zb}, {x, h, zb});
    }
    if (!farView) solidBox({x0, 0, north ? z0 : z1 - 22}, {x1, 60, north ? z0 + 22 : z1}, SF_CONCRETE);
  }
  void edgeNear(bool north, int i, float x0, float x1, float z0, float z1) { edge(north, i, x0, x1, z0, z1); }
  void edgeFar(bool north, int i, float x0, float x1, float z0, float z1) {
    farView = true;
    edge(north, i, x0, x1, z0, z1);
  }
