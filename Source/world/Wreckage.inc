struct Wrecker {
  Kit &k;
  std::vector<Breach> br;
  Ruin ru;
  static void clod(MB &m, vec3 h, float rag, Rng &r) {  // a block with its corners knocked off square
    vec3 p[8];
    for (int i = 0; i < 8; i++) p[i] = {(i & 1 ? h.x : -h.x) * r.r(1 - rag, 1), (i & 2 ? h.y : -h.y) * r.r(1 - rag, 1), (i & 4 ? h.z : -h.z) * r.r(1 - rag, 1)};
    static const int f[6][4] = {{4, 5, 7, 6}, {1, 0, 2, 3}, {5, 1, 3, 7}, {0, 4, 6, 2}, {6, 7, 3, 2}, {0, 1, 5, 4}};
    for (auto &q : f) m.quad(p[q[0]], p[q[1]], p[q[2]], p[q[3]]);
  }
  static void lump(MB &m, vec3 c, float s, Rng &r, const Breach &b) {  // one piece of rubble
    const mat4 keep = m.X;
    const float q = r.f(), dim = r.r(.55f, 1.f);
    m.X = m.X * mTrans(c) * mQuat(qmul(qaxis({0, 1, 0}, r.r(0, TAU)), qaxis(norm(vec3{r.r(-1, 1), .2f, r.r(-1, 1)}), r.r(0, q < .84f ? .8f : .12f))));  // long things lie flat
    const bool br_ = b.mat==M_BRICK;
    if(!br_ && q<.26f){
      int d=districtAt(b.c);
      m.st=S(r.chance(.5f)?0x324556:0x19232b,M_METAL,.265f,0,.68f);
      clod(m,{s*1.33f,s*.096f,s*.78f},.33f,r);
      m.st=S(0x585d64,M_STEEL,.28f,0,.62f);
      m.box({0,s*.14f,s*.45f},{s*1.29f,s*.085f,s*.07f});
      if(s>.145f && r.chance(.46f)){
        m.st=S(hKey[d],M_GLOW,.31f,.42f);
        m.box({-.14f*s,s*.24f,s*.45f},{s*.83f,s*.022f,s*.039f});
      }
    }else if (q < (br_ ? .56f : .16f)) {  // bricks, single or still stuck together
      m.st = S(lerpM(b.col, vec3{.46f, .24f, .17f}, .5f) * dim, M_BRICK, .95f, 0, .5f);
      if (s < .13f)
        m.box({0, 0, 0}, {.105f, .034f, .05f});
      else {
        const int rows = std::max(2, (int)(s / .06f));  // courses, each a little out of line with the last
        const float w = s * r.r(.5f, .8f);
        for (int i = 0; i < rows; i++) {
          m.st.col = lerpM(b.col, vec3{.46f, .24f, .17f}, r.r(.3f, .7f)) * dim;
          m.box({r.r(-.3f, .3f) * s * .5f, (i - rows * .5f) * .072f, r.r(-.05f, .05f)}, {s * r.r(.55f, 1.f), .033f, w * r.r(.7f, 1.f)});
        }
        m.st = S(vec3{.62f, .58f, .52f} * dim, M_STONE, .95f, 0, .4f);
        m.box({0, -.036f, 0}, {s * .6f, rows * .036f - .01f, w * .72f});
      }
    } else if (q < .84f) {  // concrete and plaster
      m.st = S(vec3{.60f, .58f, .54f} * dim, M_STONE, .95f, 0, .4f);
      clod(m, {s * r.r(.8f, 1.5f), s * r.r(.18f, .5f), s * r.r(.7f, 1.1f)}, .38f, r);
      if (s > .2f) {
        m.st = S(0x5a3a28, M_METAL, .8f, 0, .3f);
        for (int i = 0; i < 2; i++) m.tube({{s * .5f, 0, s * (i * .5f - .2f)}, {s * 1.5f, s * r.r(-.1f, .3f), s * (i * .5f - .2f)}, {s * 1.9f, s * r.r(.2f, .8f), s * r.r(-.4f, .4f)}}, .011f, 4);
      }
    } else if (q < .95f) {  // a joist
      m.st=S(vec3{.34f,.38f,.46f}*dim,M_STEEL,.47f,0,.6f);
      m.box({0, s * .2f, 0}, {s * 2.4f, .035f, .055f});
    } else {
      m.st = S(0x4a5054, M_METAL, .6f, 0, .5f);
      m.cyl({-s * 2, .03f, 0}, {s * 2, .03f, 0}, .035f, .035f, 7);
    }
    m.X = keep;
  }
  // The heap under a hole: fine stuff first, big pieces on top of it, thinning out into the street.
  static void heap(MB &m, const Breach &b, float y, float amount, bool indoors = false) {
    Rng r(b.seed * 5 + 1);
    const vec3 U = b.U(), o{b.c.x, y, b.c.z};
    const float R = b.r * 1.15f;
    // mounds of dust and mortar
    for (int i = 0; i < (int)(9 * amount); i++) {
      const float a = r.r(-1, 1) * R, d = b.in ? r.r(-1.2f, 1.2f) : indoors ? -r.r(.9f, 1.9f) : r.r(-1.7f, 1.9f), s = r.r(.35f, .85f) * (1 - .3f * fabsf(a) / R), t = r.r(0, TAU);
      m.st = S(lerpM(vec3{.60f, .57f, .51f}, b.col, r.r(.0f, .25f)) * r.r(.8f, 1.f), M_PLAIN, .98f);
      const vec3 c = o + U * a + b.n * d;
      const uint32_t v = m.vert(c + vec3{0, s * r.r(.10f, .17f), 0}, {0, 1, 0}, {c.x, c.z});
      for (int e = 0; e < 2; e++)
        for (int j = 0; j <= 13; j++) {
          const float g = t + TAU * j / 13, q = s * (e ? 1 : .52f) * (.85f + .22f * sinf(g * 3 + t) + .1f * sinf(g * 5));
          const vec3 d_{cosf(g) * q, e ? -.01f : s * .085f, sinf(g) * q};
          m.vert(c + d_, vec3{d_.x * .35f, s, d_.z * .35f}, {c.x + d_.x, c.z + d_.z});
        }
      for (int j = 0; j < 13; j++) {
        m.tri(v, v + 2 + j, v + 1 + j);
        m.tri(v + 1 + j, v + 2 + j, v + 16 + j);
        m.tri(v + 1 + j, v + 16 + j, v + 15 + j);
      }
    }
    for (int i = 0; i < (int)(74 * amount); i++) {
      const float q = r.f(), a = r.r(-1, 1) * R * (.6f + .7f * q), far_ = q * q, d = b.in ? r.r(-1.8f, 1.8f) : indoors ? -.5f - far_ * 2.2f : r.chance(.45f) ? -.1f - far_ * 2.2f : .2f + far_ * 3.4f;
      const float s = r.chance(.6f) ? .06f : r.r(.10f, .32f) * (1.1f - .5f * q);
      lump(m, o + U * a + b.n * d + vec3{0, s * .3f + (1 - q) * r.r(0, .16f), 0}, s, r, b);
    }
  }
  // The broken edge of the wall itself: its thickness, bricks that stick out of it, and the steel in it.
  void rim(Mesh &out, const Breach &b) const {
    MB m(&out);
    vec2 h[RAYS];
    outline(b, h);
    const vec3 U = b.U(), V = b.V();
    const bool brick = b.mat==M_BRICK && !b.level() && !b.in, saw = b.kind == HK_SAWN;
    const float z0 = b.in ? .085f : b.level() ? .01f : .012f, z1 = b.in ? -.085f : b.level() ? -Ruin::DECK - .02f : -Ruin::WALL - .02f;
    Rng r(b.seed + 3);
    auto at = [&](vec2 q, float z) { return b.c + U * q.x + V * q.y + b.n * z; };
    const vec3 core = b.in ? vec3{.60f, .55f, .47f} : brick ? lerpM(b.col, vec3{.46f, .24f, .17f}, .6f) : vec3{.52f, .50f, .47f};
    for (int i = 0; i < RAYS; i++) {
      const vec2 a = h[i], c = h[(i + 1) % RAYS], e = norm(c - a), in{-e.y, e.x};
      if (b.foot && a.y < -b.dn + .02f && c.y < -b.dn + .02f) {  // along the floor only the sill is left
        m.st = S(core * .7f, M_STONE, .95f, 0, .5f);
        m.quad(at({a.x, -b.dn + .004f}, z0 + .03f), at({c.x, -b.dn + .004f}, z0 + .03f), at({c.x, -b.dn + .004f}, z1 - .05f), at({a.x, -b.dn + .004f}, z1 - .05f));
        m.quad(at({a.x, -b.dn - .03f}, z0 + .03f), at({c.x, -b.dn - .03f}, z0 + .03f), at({c.x, -b.dn + .004f}, z0 + .03f), at({a.x, -b.dn + .004f}, z0 + .03f));
        continue;
      }
      const float t = saw ? 0 : r.r(-.03f, .10f), zm = lerpM(z0, z1, .45f);
      const vec2 a1 = a + in * t, c1 = c + in * t;
      const float sh = saw ? .9f : r.r(.42f, .75f);
      m.st = S(core * sh, brick ? M_BRICK : M_STONE, .95f, 0, .5f);
      m.quad(at(c, z0), at(c1, zm), at(a1, zm), at(a, z0));
      m.st = S(core * (sh * .8f), brick ? M_BRICK : M_STONE, .95f, 0, .5f);
      m.quad(at(c1, zm), at(c, z1), at(a, z1), at(a1, zm));
      if (saw || b.level()) continue;
      const float L = len(c - a);
      if (brick)
        for (float s = r.r(.02f, .2f); s < L - .05f; s += r.r(.12f, .30f)) {  // toothing: courses of brick lie level whatever the edge does
          const vec2 q = a + e * s;
          const float y = roundf((b.c.y + q.y) / .075f) * .075f - b.c.y, w = r.r(.05f, .16f);
          if (y < -b.dn + .05f) continue;
          m.st = S(lerpM(b.col, vec3{.48f, .25f, .17f}, r.r(.3f, .9f)) * r.r(.45f, .95f), M_BRICK, .95f, 0, .5f);
          const mat4 keep = m.X;
          m.X = mTrans(at({q.x, y}, r.r(z1 + .08f, z0 - .07f))) * mQuat(qbasis(U, V));
          m.box({in.x * w * .5f, 0, 0}, {.10f, .032f, .048f});
          m.X = keep;
        }
      if(!b.in && L>.16f && a.y>.10f && r.chance(.25f)){
        // Severed feeder pairs hang from the upper half of the breach.
        const vec2 root=(a+c)*.50f;
        const float reach=std::min(b.r*.33f,r.r(.18f,.66f));
        vec3 start=at(root-in*.14f,zm),end=at(root+in*.14f,zm+.27f)-vec3{0,reach,0};
        vec3 elbow=lerpM(start,end,.56f)+b.n*.069f;
        m.st=S(0x141920,M_PLAIN,.56f);m.tube({start,elbow,end},.022f,6);
        m.st=S(hFill[districtAt(b.c)],M_GLOW,.42f,.71f);
        m.cyl(end,end-vec3{0,.031f,0},.015f,.015f,6);
      }
      if (!b.in && r.chance(brick ? .18f : .55f)) {  // bars
        const vec2 q = a + e * (L * .5f);
        const float z = r.r(z1 + .06f, z0 - .06f), g = r.r(.25f, .7f);
        m.st = S(0x5c3a26, M_METAL, .8f, 0, .35f);
        m.tube({at(q - in * .1f, z), at(q + in * (g * .5f), z + r.r(-.03f, .08f)), at(q + in * g + vec2{0, r.r(-.2f, .02f)}, z + r.r(-.05f, .25f))}, .010f, 5);
      }
    }
  }
  // Fit the exposed rooms with the materials and signage of their own district.
  void room(Kit &o, const Ruin::Room &q) const {
    Rng r(ru.mark(q) + 9);
    MB m(&o.mesh);
    const int use = ru.use(q);
    const int ward=districtAt({ru.p.front().x,q.y0,ru.p.front().y});
    vec3 hub{};
    for(vec2 v:q.p)hub+=vec3{v.x,0,v.y}*(1.f/q.p.size());
    const Kit::ShopBay *shop=q.y0<1.f?k.shopBehind(hub):nullptr;
    const vec3 accent=rgb(shop?shop->hue:hKey[ward]), secondary=rgb(hFill[shop?shop->style:ward]);
    const bool yard=ward==3||ward==7||ward==10||use==6;
    const vec3 wall=lerpM(rgb(yard?0x51515a:ward==1?0x492c48:ward==4?0x76665f:0x526071),accent,.061f);
    bool out=r.chance(.21f);
    for(const Breach &hit:br)out|=hit.level()&&fabsf(hit.c.y-q.y1)<.45f;
    const vec3 trim=rgb(0x2d353d);
    const vec2 deepest = ru.w;
    const float f0 = ru.w0 + q.j * ru.dw;
    auto dim = [&](vec2 p) { return lerpM(1.f, .60f, sat((dot(p, deepest) - f0) / (ru.dw * 1.2f))); };
    const Poly in = insetPoly(q.p, [&](vec2 n) {
      for (size_t e = 0; e < q.p.size(); e++) {
        const vec2 A = q.p[e], B = q.p[(e + 1) % q.p.size()], d = norm(B - A), g{d.y, -d.x};
        if (dot(g, n) > .99f) return ru.beyond(q, (A + B) * .5f, g) < 0 ? Ruin::WALL : .08f;
      }
      return .08f;
    });
    if (in.size() < 3) return;
    const float y0 = q.y0 + .016f, y1 = q.y1;
    // floor
    const Finish fl=yard?S(0x555962,M_CONCRETE,.77f):S(ward==4?0x564133:0x343d49,ward==4?M_WOOD:M_STONE,.38f,0,.41f);
    auto sheet = [&](float y, bool up, Finish s) {
      const uint32_t b = (uint32_t)o.mesh.v.size();
      for (vec2 p : in) {
        m.st = s;
        m.st.col = s.col * dim(p);
        if (famOf(m.st.mat) == FM_GROUND) m.st.mat = M_STONE;
        m.vert({p.x, y, p.y}, {0, up ? 1.f : -1.f, 0}, {dot(p, ru.w), dot(p, ru.u)});
      }
      for (uint32_t i = 2; i < in.size(); i++) m.tri(b, b + i - 1, b + i);
    };
    sheet(y0, true, fl);
    sheet(y1,false,S(0x2d3540,M_STEEL,.45f));
    for (size_t e = 0; e < in.size(); e++) {
      const vec2 A = in[e], B = in[(e + 1) % in.size()], d = norm(B - A);
      const float L = len(B - A);
      if (L < .05f) continue;
      MB g = o.facade({A.x,y0,A.y},{d.x,0,d.y},{-d.y,0,d.x});  // seen from inside the room
      const float H = y1 - y0;
      auto panel = [&](float x0, float x1, float a, float b, float z, vec3 c, Mat mat, float rough) {
        const uint32_t v = (uint32_t)o.mesh.v.size();
        for (int i = 0; i < 4; i++) {
          const float x = i == 1 || i == 2 ? x1 : x0, y = i > 1 ? b : a;
          g.st = S(c * dim(A + d * x) * (y > H * .8f ? .86f : 1.f), mat, rough);
          g.vert({x, y, z}, {0, 0, 1}, {x, y});
        }
        g.tri(v, v + 1, v + 2);
        g.tri(v, v + 2, v + 3);
      };
      // The service raceway follows the interior outline. It is cut by
      // the same volume as the wall, including the edge of a second hit.
      panel(0,L,0,H,0,wall*.52f,M_STEEL,.63f);
      const int spans=std::max(1,(int)roundf(L/1.26f));
      const float step=L/spans;
      const float rail=std::min(H*.35f,1.08f);
      for(int j=0;j<spans;++j){
        float a=j*step+.014f,b=(j+1)*step-.014f;
        if(b-a<.025f)continue;
        panel(a,b,.14f,rail-.035f,.008f,trim,M_STEEL,.52f);
        panel(a,b,rail+.016f,H-.20f,.009f,wall*(j&1?.93f:1.f),yard?M_CORRUGATE:M_CONCRETE,.58f);
        if(step<.42f)continue;
        g.st=S(0x171d24,M_METAL,.42f,0,.62f);
        g.box({a+.032f,H*.5f,.024f},{.025f,H*.5f,.021f});
        if((j+e)%3==0){
          for(int k=0;k<4;k++)g.box({a+.22f,.24f+k*.049f,.019f},{.10f,.011f,.009f});
          g.st=S(secondary,M_GLOW,.4f,.42f);
          g.box({a+.22f,.48f,.024f},{.071f,.01f,.009f});
        }
      }
      g.st=S(0x161b22,M_STEEL,.47f);
      g.box({L*.5f,.07f,.033f},{L*.5f,.07f,.032f});
      g.box({L*.5f,H-.11f,.068f},{L*.5f,.11f,.07f});
      g.st=S(accent,M_GLOW,.3f,.62f);
      g.box({L*.5f,.144f,.054f},{L*.496f,.011f,.012f});
      if(L>1.1f){
        g.st=S(0x10151c,M_STEEL,.36f);
        g.box({L*.5f,H-.218f,.067f},{L*.5f,.034f,.07f});
        if(!out||e%2){
          g.st=S(secondary,M_GLOW,.28f,.91f);
          g.box({L*.50f,H-.227f,.14f},{L*.44f,.013f,.009f});
        }
        // Exposed conduit, saddles and a pair of steel trunk lines.
        if(yard||H>3.32f){
          for(int k=0;k<2;k++){
            float y=H-.32f-k*.12f;
            g.st=S(k?0x646873:0x242b31,M_STEEL,.34f,0,.55f);
            g.cyl({0,y,.09f},{L,y,.09f},.047f,.047f,8);
            for(float x=.31f;x<L-.07f;x+=1.1f){
              g.st=S(k?0x242932:0x94613c,M_METAL,.42f,0,.69f);
              g.cyl({x,y,.09f},{x+.042f,y,.09f},.061f,.061f,8,false);
            }
          }
        }
      }
      // Use the district signage atlas on the back of the room.
      if(L>2.65f && H>2.98f && dot(d,ru.u)>.75f){
        float length=std::min(3.0f,L-.35f);
        float y=H>3.6f?H-1.11f:2.19f;
        float offset=(L-length)*.5f;
        g.st=S(0x13181f,M_METAL,.46f,0,.58f);
        g.box({L*.5f,y+length*.094f,.052f},{.5f*length+.045f,length*.094f+.043f,.043f});
        Kit::decal(g,{offset,y,.096f},{length,0,0},{0,length*.188f,0},Kit::hZone[ward],.54f);
      }
    }
    // Suspended light rail with independent battery strips at the edges.
    vec2 c{0,0};
    for(vec2 v:in)c=c+v*(1.f/in.size());
    const vec3 lamp{c.x,y1-.175f,c.y};
    if(ru.inside(c,.82f)){
      m.X=mTrans({c.x,y1,c.y})*mQuat(qbasis({ru.u.x,0,ru.u.y},{0,1,0}));
      float w=std::min(.89f,.26f*ru.du);
      m.st=S(0x171b23,M_STEEL,.34f,0,.48f);
      for(float x:{-w*.68f,w*.68f})m.cyl({x,0,0},{x,-.15f,0},.016f,.016f,6);
      m.box({0,-.157f,0},{w,.046f,.185f});
      for(int k=-1;k<=1;k++){
        m.st=out&&k!=1?S(0x404550,M_PLAIN,.54f):S(k?secondary:vec3{.85f,.94f,1},M_GLOW,.33f,k?.67f:1.f);
        m.box({0,-.206f,.119f*k},{w-.042f,.006f,k?.016f:.04f});
      }
      m.X=mat4();
    }
    vec3 fill=lerpM(secondary,vec3{.78f,.86f,1.f},.44f);
    o.lights.push_back({lamp-vec3{0,.23f,0},fill*(out?.60f:2.2f),5.9f,{},0,{},false});
    if(!out && (use==0||use==5||yard)){
      vec3 back=lamp+vec3{deepest.x*ru.dw*.27f,-std::min(2.1f,(y1-y0)*.44f),deepest.y*ru.dw*.27f};
      o.lights.push_back({back,accent*1.63f,3.8f,{},0,{},false});
    }


    for (const Ruin::Item &t : ru.goods(q, br)) {
      m.X = mTrans({t.c.x, y0, t.c.z}) * mQuat(qmul(qbasis({ru.u.x, 0, ru.u.y}, {0, 1, 0}), qaxis({0, 1, 0}, t.turn * PI / 2)));
      Rng g(ru.mark(q) + t.kind * 3 + 1);
      Ruin::draw(m,t.kind,g,ward,true,shop);
    }
    m.X = mat4();
  }
  // Where a hole goes past a floor, the floor sticks out of the house in splinters.
  void ledges(Mesh &out, const Breach &b) const {
    if (b.level() || b.kind != HK_BLAST || b.in) return;
    MB m(&out);
    Rng r(b.seed + 21);
    const vec3 U = b.U();
    for (int k = 1; k < ru.ns; k++) {
      const float y = ru.lv[k] - b.c.y, a = std::min(b.lf, b.r * .92f), c = std::min(b.rt, b.r * .92f);
      if (y < -std::min(b.dn, b.r * .8f) || y > std::min(b.up, b.r * .8f)) continue;
      for (float x = -a; x < c - .1f;) {
        const float w = r.r(.14f, .42f), z = -Ruin::WALL + r.r(-.25f, .22f), g = std::min(w, c - x);
        const mat4 keep = m.X;
        m.X = mTrans(b.c + U * (x + g * .5f) + vec3{0, y, 0}) * mQuat(qmul(qbasis(U, {0, 1, 0}), qaxis({1, 0, 0}, r.r(-.05f, .16f))));
        m.st = S(vec3{.55f, .52f, .48f} * r.r(.5f, .85f), M_STONE, .95f, 0, .4f);
        m.bbox({-g * .5f, -Ruin::DECK, -Ruin::WALL - .75f}, {g * .5f, -.045f, z});
        m.st=S(0x313d4c,M_STEEL,.46f,0,.44f);
        m.bbox({-g * .48f, -.045f, -Ruin::WALL - .75f}, {g * .48f, .014f, z + r.r(-.12f, .16f)});
        if (r.chance(.6f)) {
          m.st = S(0x5c3a26, M_METAL, .8f, 0, .35f);
          m.tube({{0, -.15f, z - .1f}, {r.r(-.05f, .05f), -.16f, z + r.r(.1f, .3f)}, {r.r(-.1f, .1f), r.r(-.5f, -.2f), z + r.r(.25f, .5f)}}, .010f, 5);
        }
        if (r.chance(.4f)) {
          m.st=S(0x353b47,M_STEEL,.56f,0,.44f);
          m.bbox({-.045f, -Ruin::DECK - .17f, -Ruin::WALL - .8f}, {.045f, -Ruin::DECK, z + r.r(-.3f, .2f)});
        }
        m.X = keep;
        x += g;
      }
    }
  }
  // All the breaches of one house. sk: its solid as it was built.
  void open(const Solid &sk, float base) {
    ru.lay(sk, br[0].n, br[0].seed);
    for (const Breach &b : br) ru.hit(b);
    for (const Breach &b : br) {
      Cutter c(b, b.in ? .45f : b.level() ? .5f : 1.25f, b.in ? .45f : b.level() ? 1.2f : 4.15f);
      c.run(k.mesh);
      c.run(k.glass, true);
      if(!b.in && b.kind==HK_BLAST){
        k.lights.erase(std::remove_if(k.lights.begin(),k.lights.end(),[&](const Light &l){
          vec3 a=c.to(l.p);
          return a.z>-.95f && a.z<4.2f && a.x*a.x+a.y*a.y<(b.r+.58f)*(b.r+.58f);
        }),k.lights.end());
      }
    }
    Kit in;
    for (const Ruin::Room &q : ru.rooms()) {
      room(in, q);
      MB m(&in.mesh);
      m.st = S(0x434a55,M_CONCRETE,.92f,0,.3f);
      for (size_t e = 0; e < q.p.size(); e++) {  // the plaster and laths between two rooms, seen where the front has come off
        const vec2 A = q.p[e], B = q.p[(e + 1) % q.p.size()], d = norm(B - A), n{d.y, -d.x}, c = (A + B) * .5f;
        int o = 0;
        const int bey = ru.beyond(q, c, n, &o);
        if (bey < 0 || (bey == 1 && o < q.j * ru.nu + q.i)) continue;
        m.X = mAt({c.x, (q.y0 + q.y1) * .5f, c.y}, atan2f(d.y, d.x));
        m.box({0, 0, 0}, {std::max(.05f, len(B - A) * .5f - .2f), (q.y1 - q.y0) * .5f, .072f}, 32 | 16);
      }
    }
    for (const Breach &b : br) Cutter(b, b.level() ? .6f : .62f, b.level() ? .6f : .62f).run(in.mesh);
    for (size_t i = 0; i < br.size(); i++) {  // the edge of a hole ends where the next hole begins
      Mesh e;
      rim(e, br[i]);
      ledges(e, br[i]);
      for (size_t j = 0; j < br.size(); j++)
        if (j != i) Cutter(br[j], .7f, .7f).run(e);
      add(k.mesh, e);
      MB m(&k.mesh);
      if (br[i].kind == HK_SAWN)
        heap(m, br[i], br[i].c.y - br[i].dn + .01f, .22f);
      else if (!br[i].level()) {
        const int f = ru.storey(br[i].c.y - .3f);
        heap(m, br[i], base, br[i].in && f ? 0 : f ? .55f : .8f);
        if (f) heap(m, br[i], ru.lv[f] + .012f, .3f, true);
      } else
        heap(m, br[i], ru.lv[ru.storey(br[i].c.y - 1)] + .012f, .5f);
    }
    add(k.mesh, in.mesh);
    k.lights.insert(k.lights.end(), in.lights.begin(), in.lights.end());
  }
  // The same from afar: the hole and a dark place behind it.
  void openFar() {
    for (const Breach &b : br) {
      Cutter(b, 1.25f, b.in||b.level()?1.2f:4.15f).run(k.mesh);
      if (b.in || b.level()) continue;
      MB m(&k.mesh);
      vec2 h[RAYS];
      outline(b, h);
      const vec3 U = b.U(), V = b.V();
      auto at = [&](vec2 q, float z) { return b.c + U * q.x + V * q.y + b.n * z; };
      for (int i = 0; i < RAYS; i++) {
        const vec2 a = h[i], c = h[(i + 1) % RAYS];
        m.st = S(b.col * .4f, M_STONE, .95f);
        m.quad(at(c, .01f), at(c, -1.1f), at(a, -1.1f), at(a, .01f));
        m.st = S(vec3{.09f, .08f, .075f}, M_PLAIN, .95f);
        m.quad(at({0, 0}, -1.1f), at(a, -1.1f), at(c, -1.1f), at(c, -1.1f));
      }
    }
  }
  static void add(Mesh &a, const Mesh &b) {
    const uint32_t v = (uint32_t)a.v.size();
    a.v.insert(a.v.end(), b.v.begin(), b.v.end());
    a.i.reserve(a.i.size() + b.i.size());
    for (uint32_t i : b.i) a.i.push_back(v + i);
  }
};
// A house that has come down altogether: teeth of its outer walls, a hill of rubble between them, and the pieces it falls in.
struct Wreckage {
  Poly p;  // wound the way solids are
  float base, H;
  uint32_t seed;
  vec3 col;
  vec2 mid{0, 0};
  float half = 4, top = 1.5f;
  static constexpr float COL = .85f;
  Wreckage(const Kit::Part &q, uint32_t s, vec3 c) : p(q.p), base(CURB), H(q.y1), seed(s), col(c) {
    if (polyArea(p) < 0) std::reverse(p.begin(), p.end());
    for (vec2 v : p) mid = mid + v * (1.f / p.size());
    base = terrainY(mid.x, mid.y) + CURB;
    half = 1e9f;
    for (size_t e = 0; e < p.size(); e++) half = std::min(half, -off((int)e, mid));
    half = std::max(1.f, half);
    top=clampf(.55f+.119f*(H-base),1.1f,std::min(5.2f,1.3f+half*.27f));
  }
  vec2 dir(int e) const { return norm(p[(e + 1) % p.size()] - p[e]); }
  float off(int e, vec2 q) const {
    const vec2 d = dir(e);
    return dot(q - p[e], vec2{d.y, -d.x});
  }  // how far q lies outside edge e
  float inset(vec2 q) const {
    float o = 1e9f;
    for (size_t e = 0; e < p.size(); e++) o = std::min(o, -off((int)e, q));
    return o;
  }
  // Heights of what is left of the wall along edge e, one every COL metres or so.
  std::vector<float> teeth(int e) const {
    Rng r(seed + e * 57 + 5), a(seed + e * 91), b(seed + (e + 1) % (int)p.size() * 91);
    const float L = len(p[(e + 1) % p.size()] - p[e]), h0 = a.r(1.1f, 3.9f), h1 = b.r(1.1f, 3.9f);  // the corners hold best, and both walls agree on how high
    const int n = std::max(1, (int)roundf(L / COL));
    std::vector<float> o;
    float lone = r.r(.25f, .75f) * L, lh = r.r(.6f, 2.6f);
    for (int i = 0; i <= n; i++) {
      const float s = L * i / n;
      float h = h0 * expf(-s / 1.5f) + h1 * expf(-(L - s) / 1.5f) + lh * expf(-(s - lone) * (s - lone) / 1.1f) + .22f;
      if (i && i < n) h *= r.r(.65f, 1.35f);
      o.push_back(std::min(h, 4.3f));
    }
    return o;
  }
  float hill(vec2 q) const {
    const float d = inset(q), n = .5f + .5f * sinf(q.x * 1.9f + seed % 7) * cosf(q.y * 1.7f + seed % 11);
    return base + .03f + top * smooth(-.2f, half * .95f, d) * (.89f + .19f * n) + .16f * n * sat(d);
  }
  std::vector<Solid> solids() const {
    std::vector<Solid> o;
    Ruin::prism(o, p, base - CURB, base + .02f, SF_CONCRETE);
    for (float y = .30f; y < top * .92f; y += .32f) {
      float d = .3f;
      while (d < half * .96f && top * smooth(-.2f, half * .95f, d) < y) d += .1f;
      Ruin::prism(o, insetPoly(p, [&](vec2) { return d; }), base, base + y, SF_DIRT);
    }
    for (int e = 0; e < (int)p.size(); e++) {
      const std::vector<float> h = teeth(e);
      const vec2 A = p[e], d = dir(e), n{d.y, -d.x};
      const float w = len(p[(e + 1) % p.size()] - A) / (h.size() - 1);
      for (size_t i = 0; i + 1 < h.size(); i++) {
        const float y = (h[i] + h[i + 1]) * .5f;
        if (y < .42f) continue;
        const vec2 c = A + d * ((i + .5f) * w) - n * .15f;
        Kit k;
        k.solid(SOL_BOX, {c.x, 0, c.y}, {w * .5f, 0, .15f}, atan2f(d.y, d.x), base, base + y, base + y, SF_BRICK);
        o.push_back(k.sol[0]);
      }
    }
    return o;
  }
  Cutter::Frag frag(const Mesh &m, uint32_t k, int e) const {
    const vec2 A = p[e], d = dir(e), n{d.y, -d.x};
    Cutter::Frag f;
    f.n = 3;
    for (int i = 0; i < 3; i++) {
      f.v[i] = m.v[m.i[k + i]];
      const vec2 q = vec2{f.v[i].p.x, f.v[i].p.z} - A;
      f.q[i] = {dot(q, d), f.v[i].p.y - base, dot(q, n)};
    }
    return f;
  }
  int wall(vec3 q) const {  // the outer wall a point belongs to
    int b = 0;
    float best = 1e9f;
    for (int e = 0; e < (int)p.size(); e++) {
      const vec2 d = dir(e), v = vec2{q.x, q.z} - p[e];
      const float s = dot(v, d), L = len(p[(e + 1) % p.size()] - p[e]), g = fabsf(off(e, {q.x, q.z})) + std::max(0.f, std::max(-s, s - L)) * 2;
      if (g < best) best = g, b = e;
    }
    return b;
  }
  // What stays standing of the triangles from .. to, moved to o.
  void stump(const Mesh &m, size_t from, size_t to, Mesh &o) const {
    std::vector<std::vector<float>> h;
    for (int e = 0; e < (int)p.size(); e++) h.push_back(teeth(e));
    for (size_t k = from; k + 2 < to; k += 3) {
      const Vtx &A = m.v[m.i[k]], &B = m.v[m.i[k + 1]], &C = m.v[m.i[k + 2]];
      if (std::min({A.p.y, B.p.y, C.p.y}) > base + 4.4f || famOf(A.m[0]) == FM_GROUND) continue;
      const vec3 c = (A.p + B.p + C.p) / 3;
      const int e = wall(c);
      const float w = off(e, {c.x, c.z});
      if (w < -.45f || w > 1.2f) continue;
      Cutter::Frag f = frag(m, (uint32_t)k, e), a, b;
      const int n = (int)h[e].size() - 1;
      const float cw = len(p[(e + 1) % p.size()] - p[e]) / n;
      for (int i = 0; i < n; i++) {
        if (i) {
          Cutter::split(f, {1, 0, 0}, i * cw, &a, nullptr);
        } else
          a = f;
        if (a.n > 2 && i < n - 1) {
          Cutter::split(a, {1, 0, 0}, (i + 1) * cw, nullptr, &b);
          a = b;
        }
        if (a.n < 3) continue;
        const float sl = (h[e][i + 1] - h[e][i]) / cw;
        Cutter::split(a, {-sl, 1, 0}, h[e][i] - sl * i * cw, nullptr, &b);
        for (int j = 0; j < b.n; j++)
          for (int q = 0; q < 3; q++) b.v[j].c[q] = (uint8_t)(b.v[j].c[q] * lerpM(1, .45f, sat((b.q[j].y - h[e][i] + 1.1f) / 1.1f)));
        Cutter::put(o, b);
      }
    }
  }
  void draw(Mesh &o) const {
    MB m(&o);
    Rng r(seed + 40);
    const vec3 brick = lerpM(col,vec3{.27f,.30f,.35f},.66f);
    for (int e = 0; e < (int)p.size(); e++) {  // the inside and the broken top of the walls
      const std::vector<float> h = teeth(e);
      const vec2 A = p[e], d = dir(e), n{d.y, -d.x};
      const float w = len(p[(e + 1) % p.size()] - A) / (h.size() - 1);
      auto at = [&](float s, float y, float z) {
        const vec2 q = A + d * s + n * z;
        return vec3{q.x, base + y, q.y};
      };
      for (size_t i = 0; i + 1 < h.size(); i++) {
        const float a = i * w, b = a + w;
        m.st = S(vec3{.66f, .61f, .52f} * .8f, M_PLAIN, .95f);
        m.quad(at(b, 0, -.3f), at(a, 0, -.3f), at(a, h[i], -.3f), at(b, h[i + 1], -.3f));
        m.st = S(brick * .8f, M_BRICK, .95f, 0, .5f);
        m.quad(at(a, h[i], .01f), at(b, h[i + 1], .01f), at(b, h[i + 1], -.3f), at(a, h[i], -.3f));
        for (float s = a; s < b; s += .24f) {
          const float y = lerpM(h[i], h[i + 1], (s - a) / w);
          if (r.chance(.3f)) continue;
          m.X = mTrans(at(s, floorf(y / .075f) * .075f + .035f, r.r(-.24f, -.06f))) * mYaw(atan2f(d.y, d.x) + r.r(-.12f, .12f));
          m.st = S(brick * r.r(.6f, 1.1f), M_BRICK, .95f, 0, .5f);
          m.box({0, 0, 0}, {.105f, .034f, .05f}, 4);
          m.X = mat4();
        }
      }
    }
    // the hill
    const int R = 34, N = 9;
    const uint32_t v0 = (uint32_t)o.v.size();
    for (int j = 0; j <= N; j++)
      for (int i = 0; i <= R; i++) {
        const float a = TAU * (i % R) / R;
        const vec2 g{cosf(a), sinf(a)};
        float L = 1e9f;
        for (size_t e = 0; e < p.size(); e++) {
          const vec2 d = dir((int)e), n{d.y, -d.x};
          const float v = dot(g, n);
          if (v > 1e-3f) L = std::min(L, (-off((int)e, mid) - .28f) / v);
        }
        const vec2 q = mid + g * (L * j / N);
        const float e_ = .3f, y = hill(q);
        const vec3 n = norm(vec3{hill(q - vec2{e_, 0}) - hill(q + vec2{e_, 0}), 2 * e_, hill(q - vec2{0, e_}) - hill(q + vec2{0, e_})});
        const float t = .5f + .5f * sinf(q.x * 5.1f + q.y * 3.3f) * sinf(q.y * 4.7f - q.x * 2.1f);
        m.st = S(lerpM(vec3{.50f, .47f, .42f}, brick, .15f + .4f * t) * (.62f + .3f * t), M_STONE, .98f, 0, .4f);
        m.vert({q.x, y, q.y}, n, q);
      }
    for (int j = 0; j < N; j++)
      for (int i = 0; i < R; i++) {
        const uint32_t k = v0 + j * (R + 1) + i;
        m.tri(k, k + 1, k + R + 2);
        m.tri(k, k + R + 2, k + R + 1);
      }
    Breach b;
    b.col=col;b.mat=M_CONCRETE;b.c={mid.x,base,mid.y};
    b.seed=seed;
    vec2 lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
    for (vec2 q : p) lo = {std::min(lo.x, q.x), std::min(lo.y, q.y)}, hi = {std::max(hi.x, q.x), std::max(hi.y, q.y)};
    const int n=(int)clampf(fabsf(polyArea(p))*.67f,140,960);
    for (int i = 0; i < n; i++) {
      const vec2 q{r.r(lo.x - 2.4f, hi.x + 2.4f), r.r(lo.y - 2.4f, hi.y + 2.4f)};
      const float d = inset(q);
      if (d < -2.4f || (d < 0 && !r.chance(.5f + .2f * d))) continue;
      const float s = d < 0 ? r.r(.05f, .22f) : r.chance(.45f) ? r.r(.07f, .14f) : r.r(.16f, .62f);
      Wrecker::lump(m, {q.x, (d > 0 ? hill(q) : base) + s * .22f, q.y}, s, r, b);
    }
    auto lie = [&](float lift, float tilt) {  // a place on the hill
      for (int t = 0; t < 20; t++) {
        const vec2 q{r.r(lo.x, hi.x), r.r(lo.y, hi.y)};
        if (inset(q) < 1.3f) continue;
        m.X = mTrans({q.x, hill(q) + lift, q.y}) * mQuat(qmul(qaxis({0, 1, 0}, r.r(0, TAU)), qaxis(norm(vec3{r.r(-1, 1), 0, r.r(-1, 1)}), r.r(.1f, tilt))));
        return true;
      }
      return false;
    };
    for (int i = 0; i < 5 + n / 60; i++)  // floors that came down in one piece
      if (lie(.1f, .5f)) {
        const vec3 h{r.r(.7f, 1.7f), .10f, r.r(.6f, 1.2f)};
        m.st = S(vec3{.60f, .58f, .54f} * r.r(.6f, .95f), M_STONE, .95f, 0, .4f);
        Wrecker::clod(m, h, .3f, r);
        m.st=S(0x303743,M_STEEL,.53f,0,.42f);
        m.box({0, h.y + .012f, 0}, {h.x * .62f, .016f, h.z * .62f}, 4);
        for (int k = 0; k < 4; k++) {
          m.st = S(0x5c3a26, M_METAL, .8f, 0, .35f);
          const float z = lerpM(-.6f, .6f, k / 3.f) * h.z;
          m.tube({{h.x * .7f, 0, z}, {h.x * 1.15f, r.r(0, .15f), z}, {h.x * 1.35f, r.r(.1f, .55f), z + r.r(-.2f, .2f)}}, .012f, 4);
        }
      }
    // Torn curtain panels and their blackened steel window frames.
    for(int i=0;i<2+n/53;++i)if(lie(.075f,.57f)){
      float a=r.r(.65f,1.78f),b=r.r(.38f,.94f);
      m.st=S(0x282b30,M_STEEL,.41f,0,.68f);
      for(float k:{-1.f,1.f})m.box({0,.07f,k*b},{a,.047f,.043f});
      for(float k:{-1.f,0.f,1.f})m.box({a*k,.07f,0},{.035f,.055f,b+.04f});
      m.st=S(r.chance(.62f)?0x324650:0x454954,M_METAL,.24f,0,.73f);
      m.box({-.5f*a,.065f,0},{a*.48f,.012f,b*.96f});
      m.st=S(0x756455,M_METAL,.56f,0,.54f);
      m.tube({{a,.093f,-b},{a+.22f,.16f,-b},{a+.40f,.32f,-b+.08f}},.023f,5);
    }
    for (int i = 0; i < 4 + n / 90; i++)  // beams
      if (lie(.25f, .7f)) {
        const float L = r.r(1.4f, 2.8f);
        m.st = S(vec3{.36f, .20f, .13f} * r.r(.7f, 1.1f), M_METAL, .75f, 0, .3f);
        m.box({0, .10f, 0}, {L, .012f, .075f});
        m.box({0, -.10f, 0}, {L, .012f, .075f});
        m.box({0, 0, 0}, {L, .10f, .008f});
      }
    for (int i = 0; i < 7; i++)  // and what people had in there
      if (lie(-.18f, .9f)) {
        static const int k[] = {Ruin::IT_SOFA, Ruin::IT_FRIDGE, Ruin::IT_TUB, Ruin::IT_TV, Ruin::IT_TOILET, Ruin::IT_BED, Ruin::IT_STOVE, Ruin::IT_CHAIR, Ruin::IT_WARDROBE};
        Ruin::draw(m,k[(i+seed)%9],r,districtAt(b.c),false);
      }
    m.X = mat4();
  }
};
// One piece of a falling house. Where it is follows from the time alone, so that a replay finds it there too.
struct Slab {
  Cooked m;
  GpuMesh g;
  vec3 c, v, ax;
  float wait, spin, land, lie;
  struct Key {
    float t;
    vec3 p;
    quat q;
  };
  std::vector<Key> way;  // where it fell, in seconds since the house gave way: written by Debris as it happens. Empty: it just sinks, as below
  vec3 half{1.3f, 1.3f, .2f}, col;
  float yaw = 0, gone = 1e9f;  // half: along the wall, up and through it. gone: when it went to pieces
  bool pose(float t, mat4 &X) const {
    if (t < 0 || t > lie + 3 || t > gone) return false;
    if (!way.empty()) {
      size_t a = 0, b = way.size() - 1;
      while (b - a > 1 && b > a) {
        const size_t m_ = (a + b) / 2;
        (way[m_].t <= t ? a : b) = m_;
      }
      const float u = b > a ? sat((t - way[a].t) / std::max(1e-4f, way[b].t - way[a].t)) : 0;
      X = mTrans(lerpM(way[a].p, way[b].p, u) - vec3{0, 1.8f * smooth(lie, lie + 3, t), 0}) * mQuat(qlerp(way[a].q, way[b].q, u));
      return true;
    }
    const float s = std::max(0.f, t - wait);
    float y = c.y - 3.9f * s * s, k = 1;
    vec3 q = c + v * s;
    float a = spin * s;
    if (y < land) {
      const float f = sqrtf(std::max(0.f, c.y - land) / 3.9f), e = s - f;  // since it hit the ground
      y = land + std::max(0.f, sinf(std::min(PI, e * 6)) * .12f);
      q = c + v * (f + .35f * (1 - expf(-3 * e)));
      a = spin * (f + .2f * (1 - expf(-4 * e)));
      k = smooth(lie + 3, lie, t);
      y -= (1 - k) * 1.8f;
    }
    X = mTrans({q.x, y, q.z}) * mQuat(qaxis(ax, a));
    return true;
  }
};
// Breaks the triangles of a house into slabs of a few metres. m: only those, with the holes already in them.
static void shatter(const Wreckage &w, const Mesh &m, vec3 from, std::vector<Slab> &out) {
  if(m.i.empty())return;
  vec3 low{1e9f,1e9f,1e9f},high{-1e9f,-1e9f,-1e9f};
  for(auto idx:m.i){
    vec3 p=m.v[idx].p;
    low={std::min(low.x,p.x),std::min(low.y,p.y),std::min(low.z,p.z)};
    high={std::max(high.x,p.x),std::max(high.y,p.y),std::max(high.z,p.z)};
  }
  const vec3 span=high-low;
  int ny=Kit::clampi((int)roundf(.70f*sqrtf(span.y)),2,11);
  int cap=128/ny;
  int nx=Kit::clampi((int)roundf(sqrtf(cap*span.x/std::max(span.z,1.f))),2,cap/2);
  nx=std::min(nx,std::max(2,(int)(span.x/2.5f)));
  int nz=std::min(cap/nx,std::max(2,(int)(span.z/2.5f)));
  std::vector<Mesh> bin(nx*ny*nz);
  // Lower panels fracture more finely. Stagger the seams between floors.
  auto row=[&](int i){float t=float(i)/ny;return low.y+span.y*(.55f*t+.45f*t*t);};
  auto slice=[&](auto &self,const Cutter::Frag &f,int axis,int first,int end,int rowID,int cell)->void{
    if(f.n<3)return;
    if(first+1==end){
      if(axis==0)self(self,f,1,0,nx,first,first*nx*nz);
      else if(axis==1)self(self,f,2,0,nz,rowID,cell+first*nz);
      else Cutter::put(bin[cell+first],f);
      return;
    }
    int pivot=(first+end)/2;
    float shift=rowID%2?.17f:-.17f;
    float at=axis==0?row(pivot):axis==1?low.x+span.x*(pivot+shift)/nx:low.z+span.z*(pivot-shift)/nz;
    vec3 n=axis==0?vec3{0,1,0}:axis==1?vec3{1,0,0}:vec3{0,0,1};
    bool below=false,above=false;
    for(int k=0;k<f.n;k++){
      float d=dot(f.q[k],n)-at;
      below|=d<0; above|=d>0;
    }
    if(!above)self(self,f,axis,first,pivot,rowID,cell);
    else if(!below)self(self,f,axis,pivot,end,rowID,cell);
    else {
      Cutter::Frag plus,minus;
      Cutter::split(f,n,at,&plus,&minus);
      self(self,minus,axis,first,pivot,rowID,cell);
      self(self,plus,axis,pivot,end,rowID,cell);
    }
  };
  for(size_t k=0;k+2<m.i.size();k+=3){
    Cutter::Frag f; f.n=3;
    for(int i=0;i<3;i++){
      Vtx &v=f.v[i]=m.v[m.i[k+i]];
      f.q[i]=v.p;
      v.m[2]=0;
      if(v.m[0]==M_GLOW || v.m[0]==M_WINDOW)v.m[0]=M_METAL;
    }
    if(famOf(f.v[0].m[0])==FM_GROUND || std::max({f.q[0].y,f.q[1].y,f.q[2].y})<=w.base+.18f)continue;
    slice(slice,f,0,0,ny,0,0);
  }
  Rng r(w.seed+71);
  for(auto &b:bin){
    if(b.i.empty())continue;
    vec3 lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
    for(auto &v:b.v){
      lo={std::min(lo.x,v.p.x),std::min(lo.y,v.p.y),std::min(lo.z,v.p.z)};
      hi={std::max(hi.x,v.p.x),std::max(hi.y,v.p.y),std::max(hi.z,v.p.z)};
    }
    Slab s;
    s.c=(lo+hi)*.5f;
    s.col=w.col;
    vec3 ext=(hi-lo)*.5f;
    // Thin glass curtain walls have a torn backing of concrete and steel.
    if(ext.y>.48f && std::min(ext.x,ext.z)<1.9f && std::max(ext.x,ext.z)>.65f){
      MB rib(&b);
      vec3 n=ext.z<ext.x?vec3{0,0,s.c.z>w.mid.y?1.f:-1.f}:vec3{s.c.x>w.mid.x?1.f:-1.f,0,0};
      vec3 t{n.z,0,-n.x};
      float len=std::max(ext.z,ext.x),depth=std::min(ext.x,ext.z);
      rib.X=mTrans(s.c-n*(depth+.10f))*mYaw(atan2f(t.z,t.x));
      for(int strip=0;strip<4;++strip){
        float u=len*(-1.f+.5f*strip);
        rib.st=S(lerpM(w.col,vec3{.37f,.36f,.34f},.78f)*r.r(.66f,.96f),M_CONCRETE,.93f);
        rib.bbox({u,-ext.y*r.r(.82f,1.f),-.11f},{u+len*.5f,ext.y*r.r(.82f,1.f),.11f});
      }
    }
    // A broad roof bay can be tens of metres across. Bound the collision
    // proxy to keep fragments from launching traffic beyond the site.
    s.half={clampf(ext.x,.15f,6.f),clampf(ext.y,.14f,7.f),clampf(ext.z,.15f,6.f)};
    for (Vtx &v : b.v) v.p -= s.c;
    const float h = s.c.y - w.base;
    const vec2 o = vec2{s.c.x, s.c.z} - w.mid;
    const vec3 out_ = norm(vec3{o.x, 0, o.y});
    const float side = len(flat(s.c - from));  // it gives way where it was hit
    s.wait=.06f+std::min(1.45f,.023f*side)+.18f*sqrtf(std::max(0.f,h))+r.r(0,.23f);
    float size=std::max({s.half.x,s.half.y,s.half.z});
    s.v=out_*r.r(-.9f,.46f)+r.dir()*.35f;
    s.ax=norm(cross(vec3{0,1,0},out_)+r.dir()*.55f);
    s.spin=r.r(.22f,.95f)*(r.chance(.3f)?-1:1)*std::min(1.f,2.4f/size);
    s.land = w.base + .2f + r.r(0, w.top * .8f);
    s.lie = 5.5f + r.r(0, 2.5f);
    s.m = cook(b, 0);
    out.push_back(std::move(s));
  }
}
// A house about to come down: what the worker needs to know to break it up.
struct Doom {
  Breach b;
  vec3 from;
  int by = -1;  // the blow that brought it down
  std::vector<Breach> holes;
};
// Everything that has happened to a tile. k: fresh from the builder, with nobody's triangles moved yet.
static void ravage(Kit &k, const std::vector<Breach> &all, bool far, const Doom *doom = nullptr, std::vector<Slab> *slabs = nullptr) {
  std::vector<std::pair<size_t, const Breach *>> down;
  for (const Breach &b : all)
    if (b.kind == HK_FELL)
      for (size_t i = 0; i < k.parts.size(); i++) {
        Poly q = k.parts[i].p;
        if (polyArea(q) > 0) std::reverse(q.begin(), q.end());
        if (Kit::inside(q, {b.c.x, b.c.z})) {
          down.push_back({i, &b});
          break;
        }
      }
  std::sort(down.begin(), down.end(), [](auto &a, auto &b) { return a.first > b.first; });  // from the back, so that the runs in front stay where they are
  for (auto &d : down) {
    const Kit::Part &q = k.parts[d.first];
    const Wreckage w(q, d.second->seed, d.second->col);
    Mesh left;
    w.stump(k.mesh, q.i0, q.i1, left);
    for(Vtx &v:left.v){
      v.m[2]=0;
      if(v.m[0]==M_GLOW || v.m[0]==M_WINDOW)v.m[0]=M_METAL;
    }
    if (slabs && doom && doom->b.seed == d.second->seed && doom->b.src == d.second->src) {
      Mesh m;
      // A dense tile can contain a dozen towers. Copy only this one.
      auto first=k.mesh.i.begin()+q.i0,last=k.mesh.i.begin()+q.i1;
      if(first!=last){
        auto bounds=std::minmax_element(first,last);
        const uint32_t start=*bounds.first;
        m.v.assign(k.mesh.v.begin()+start,k.mesh.v.begin()+*bounds.second+1);
        m.i.assign(first,last);
        for(auto &idx:m.i)idx-=start;
      }
      for (const Breach &h : doom->holes)
        if (!h.level() && !h.in) Cutter(h, 1.25f, 4.15f).run(m);
      shatter(w, m, doom->from, *slabs);
    }
    k.mesh.i.erase(k.mesh.i.begin() + q.i0, k.mesh.i.begin() + q.i1);
    k.glass.i.erase(k.glass.i.begin() + q.g0, k.glass.i.begin() + q.g1);
    w.draw(left);
    if (far) {  // from afar the big pieces will do
      Mesh o;
      for (size_t i = 0; i + 2 < left.i.size(); i += 3) {
        const vec3 &a = left.v[left.i[i]].p, &b = left.v[left.i[i + 1]].p, &c = left.v[left.i[i + 2]].p;
        if (len(cross(b - a, c - a)) < .12f) continue;
        for (int j = 0; j < 3; j++) o.i.push_back((uint32_t)o.v.size()), o.v.push_back(left.v[left.i[i + j]]);
      }
      left = o;
    }
    Wrecker::add(k.mesh, left);
    if(q.light0<q.light1 && q.light1<=k.lights.size())
      k.lights.erase(k.lights.begin()+q.light0,k.lights.begin()+q.light1);
    if(q.emit0<q.emit1 && q.emit1<=k.emit.size())
      k.emit.erase(k.emit.begin()+q.emit0,k.emit.begin()+q.emit1);
  }
  std::vector<int> seen;
  for (const Breach &b : all) {
    if (b.kind == HK_FELL || b.src < 0 || std::find(seen.begin(), seen.end(), b.src) != seen.end()) continue;
    seen.push_back(b.src);
    Wrecker w{k, {}, {}};
    for (const Breach &o : all)
      if (o.src == b.src && o.kind != HK_FELL) w.br.push_back(o);
    if (far)
      w.openFar();
    else if (b.src < (int)k.sol.size()) {
      const Solid s = k.sol[b.src];
      const float land = terrainY(s.cx, s.cz) + CURB;
      w.open(s, s.y0 < land ? land + .012f : s.y0);
    }
  }
}
