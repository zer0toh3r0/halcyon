struct World {
  static constexpr float GC = 8, PAD = 1.3f, NEAR_R = 150, DROP_R = 230, SWAP = .7f;
  static const int GX = 512, GZ = 340;  // collision cells; NEAR_R: tiles closer than this are built in full, and dropped beyond DROP_R; SWAP: seconds in which
                                        // one look melts into the other
  std::vector<Solid> sol;
  std::vector<Rail> rails;
  std::vector<Prop> props;
  std::vector<Emitter> emit;
  Slots sSol, sRail, sProp;
  std::vector<std::vector<int>> cell, rcell;
  mutable std::vector<uint32_t> mark;
  mutable uint32_t stamp = 0;
  std::vector<std::unique_ptr<Tile>> tile;
  vec3 fountain{-28,0,281};
  float fountainR = 3.7f, fountainY = .42f;
  int version = 0;
  GpuMesh propMesh[PR_COUNT], propGlass[PR_COUNT], felled[3], pit[3];  // a tree that lies down leaves its square of earth behind
  Kit proto[PR_COUNT];
  int live = 0;  // version changes whenever the loaded set does
  int looks = 0;  // and this one whenever what is drawn of it does

  // ---- queries. Indices into sol, rails and props stay valid while their tile is loaded ----
  static int cx(float x) { return std::max(0, std::min(GX - 1, (int)floorf((x + 2060) / GC))); }
  static int cz(float z) { return std::max(0, std::min(GZ - 1, (int)floorf((z + 1480) / GC))); }
  // Calls fn(index, solid) for every solid whose footprint may come within r of (x, z); fn returns true to stop.
  template <class F>
  void near(float x, float z, float r, F &&fn) const {
    if (r <= PAD) {
      for (int i : cell[cz(z) * GX + cx(x)])
        if (!sol[i].vacant() && fn(i, sol[i])) return;
      return;
    }
    stamp++;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : cell[b * GX + a])
          if (mark[i] != stamp) {
            mark[i] = stamp;
            if (!sol[i].vacant() && fn(i, sol[i])) return;
          }
  }
  template <class F>
  void railsNear(float x, float z, float r, F &&fn) const {  // fn(index, rail)
    std::vector<int> seen;
    int a0 = cx(x - r), a1 = cx(x + r), b0 = cz(z - r), b1 = cz(z + r);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++)
        for (int i : rcell[b * GX + a])
          if (std::find(seen.begin(), seen.end(), i) == seen.end()) {
            seen.push_back(i);
            fn(i, rails[i]);
          }
  }
  std::vector<int> list(vec3 p, float r) const {
    std::vector<int> o;
    near(p.x, p.z, r, [&](int i, const Solid &) {
      o.push_back(i);
      return false;
    });
    return o;
  }
  std::vector<int> railList(vec3 p, float r) const {
    std::vector<int> o;
    railsNear(p.x, p.z, r, [&](int i, const Rail &) { o.push_back(i); });
    return o;
  }
  // The highest surface at (x, z) that is not above yMax; the land itself when nothing stands there.
  Ground ground(float x, float z, float yMax) const {
    Ground g{terrainY(x, z), terrainN(x, z), inPark(x, z) ? Kit::parkSurf(x, z) : terrainFlat(x, z) ? SF_ASPHALT : SF_DIRT, -1};
    const float bend=streetBend(x,z);
    if(g.y==0) g.y+=bend;
    for (int i : cell[cz(z) * GX + cx(x)]) {
      const Solid &s = sol[i];
      float u, v;
      if (!s.local(x, z, u, v)) continue;
      float sl, y = s.top(u, &sl);
      if(y>=-.022f && y<=.18f && s.prop<0 && (s.surf==SF_CONCRETE || s.surf==SF_ASPHALT)) y+=bend;
      if (y <= yMax && y > g.y && !cone(s)) {
        g.y = y;
        g.surf = s.surf;
        g.id = i;
        g.n = sl != 0 ? norm(vec3{-sl * s.cs, 1, -sl * s.sn}) : vec3{0, 1, 0};
      }
    }
    if(bend && fabsf(g.y-bend)<.181f){
      float dx=streetBend(x+.035f,z)-streetBend(x-.035f,z);
      float dz=streetBend(x,z+.035f)-streetBend(x,z-.035f);
      g.n=norm(g.n-vec3{clampf(dx/.07f,-.30f,.30f),0,clampf(dz/.07f,-.30f,.30f)});
    }
    return g;
  }
  bool cone(const Solid &s) const {
    return s.prop >= 0 && props[s.prop].kind == PR_CONE;
  }  // only cars feel traffic cones; whoever walks or rolls into one kicks it over
  // Push a vertical capsule out of anything taller than a step. Returns the summed push direction. r up to 1.3 m.
  bool collide(vec3 &p, float r, float step, float height, vec3 &nOut, int ignore = -1, int *who = nullptr) const {
    bool hit = false;
    nOut = {0, 0, 0};
    for (int i : cell[cz(p.z) * GX + cx(p.x)]) {
      const Solid &s = sol[i];
      if (i == ignore || s.y0 > p.y + height || s.vacant() || cone(s)) continue;
      float u, v;
      if (!s.local(p.x, p.z, u, v, r)) continue;
      float stand=s.top(clampf(u,-s.hx,s.hx));
      if(stand>=-.022f && stand<=.18f && s.prop<0 && (s.surf==SF_CONCRETE||s.surf==SF_ASPHALT)) stand+=streetBend(p.x,p.z);
      if(stand<=p.y+step) continue;
      vec2 w;
      if (!s.push(p.x, p.z, r, w)) continue;
      vec3 q{w.x, 0, w.y};
      p += q;
      nOut += q;
      hit = true;
      if (who) *who = i;
    }
    if (hit) nOut = norm(nOut);
    return hit;
  }
  // Thin solids count when all is set. Rockets pass through chain link, but need the first crossing for sparks.
  float ray(vec3 o, vec3 d, float maxT, bool all = false, int *who = nullptr, float *wireT = nullptr) const {
    float best = maxT;
    if (wireT) *wireT = maxT;
    stamp++;
    float hx = fabsf(d.x) > 1e-6f ? GC / fabsf(d.x) : 1e9f, hz = fabsf(d.z) > 1e-6f ? GC / fabsf(d.z) : 1e9f;
    int a = cx(o.x), b = cz(o.z);
    float gx = (o.x + 2060) / GC, gz = (o.z + 1480) / GC, tx = d.x > 0 ? (floorf(gx) + 1 - gx) * hx : (gx - floorf(gx)) * hx,
          tz = d.z > 0 ? (floorf(gz) + 1 - gz) * hz : (gz - floorf(gz)) * hz, t = 0;
    for (int guard = 0; guard < 1200; guard++) {
      for (int i : cell[b * GX + a])
        if (mark[i] != stamp) {
          mark[i] = stamp;
          const Solid &s = sol[i];
          if ((s.thin && !all) || s.yb < s.y0 || s.vacant()) continue;
          float h = s.hit(o, d, best);
          if (h < best) {
            if (wireT && s.thin && s.surf == SF_METAL && s.prop < 0 && std::min(s.hx, s.hz) < .06f && std::max(s.hx, s.hz) > 1) {
              *wireT = std::min(*wireT, h);
              continue;  // keep testing this cell, including posts touching the fence
            }
            best = h;
            if (who) *who = i;
          }
        }
      t = std::min(tx, tz);
      if (t > best) break;
      if (tx < tz) {
        a += d.x > 0 ? 1 : -1;
        tx += hx;
      } else {
        b += d.z > 0 ? 1 : -1;
        tz += hz;
      }
      if (a < 0 || b < 0 || a >= GX || b >= GZ) break;
    }
    return best;
  }
  // As ray, but the land counts too.
  float sight(vec3 o, vec3 d, float maxT, bool all = false) const {
    float t = ray(o, d, maxT, all);
    if (d.y > -.02f && terrainFlat(o.x, o.z) && terrainFlat(o.x + d.x * t, o.z + d.z * t)) return t;
    const float step = std::max(.5f, t / 40);
    auto under = [&](float s) { return o.y + d.y * s < terrainY(o.x + d.x * s, o.z + d.z * s); };
    for (float s = 0; s < t; s += step)
      if (under(s)) {
        float a = std::max(0.f, s - step);
        for (int i = 0; i < 8; i++) {  // the place itself, to a centimetre
          const float m = (a + s) * .5f;
          (under(m) ? s : a) = m;
        }
        return s;
      }
    return t;
  }
  bool clear(vec3 a, vec3 b) const {
    vec3 e = b - a;
    float L = len(e);
    return L < .01f || ray(a, e / L, L) >= L - .02f;
  }

  // Geometry authored into each tile is regenerated on a worker. Break its
  // collision immediately, including cached Jolt bodies (which compare y0).
  // Keep the address of every solid stable through the entire edit.
  std::map<std::pair<int,int>,float> deadSignals;
  static std::pair<int,int> signalAddress(vec3 p) {
    return {int(roundf(p.x*32.f)),int(roundf(p.z*32.f))};
  }
  bool darkPost(vec3 p) const {
    auto it=deadSignals.find(signalAddress(p));
    return it!=deadSignals.end() && it->second<=gTime;
  }
  static void streetMute(Tile &t,int local,Solid &s) {
    t.streetMute.emplace(local,vec3{s.y0,s.ya,s.yb});
    s.y0=1.e6f;
    s.ya=s.yb=-1.e6f;
  }
  bool breakStreet(int index) {
    const Solid &hit=sol[index];
    if(!hit.streetKind || hit.tile<0 || hit.y0>1.e5f)return false;
    Tile &t=*tile[hit.tile];
    if(t.state!=Tile::LIVE)return false;
    const FixtureScar scar{hit.streetKey,hit.streetKind};
    {
      std::lock_guard<std::mutex> l(hurtMx);
      t.streetScars.push_back(scar);
    }
    if(scar.kind==ST_SIGNAL)deadSignals[signalAddress(scar.p)]=gTime;
    for(int j=0;j<t.nsol;j++){
      Solid &s=sol[t.sol0+j];
      if(scar.match(s.streetKey,s.streetKind))streetMute(t,j,s);
    }
    stale(t);
    ++looks;
    ++version;
    return true;
  }
  // Recover the session's fixtures when a chunk streams back in. The tile
  // generator always emits the original solids, even for broken art.
  void streetReturn(Tile &t) {
    if(!t.streetScars.empty())for(int j=0;j<t.nsol;j++){
      Solid &s=sol[t.sol0+j];
      if(!s.streetKind)continue;
      for(const auto &q:t.streetScars)if(q.match(s.streetKey,s.streetKind)){
        streetMute(t,j,s);
        break;
      }
    }
    for(int i:t.lostProps)if(i>=0&&i<t.nprop)breakProp(t.prop0+i,false);
  }
  // On load or restart, rebuild only fixtures, without touching saved ruin
  // slots. A partial set of hits is never allowed to leak into another run.
  void streetRepair(Tile &t) {
    if(t.state==Tile::LIVE){
      for(const auto &st:t.streetMute){
        Solid &s=sol[t.sol0+st.first];
        s.y0=st.second.x; s.ya=st.second.y; s.yb=st.second.z;
      }
      for(int i:t.lostProps)if(i>=0&&i<t.nprop){
        Prop &p=props[t.prop0+i];
        if(!p.broken)continue;
        std::vector<Solid> so;
        std::vector<Rail> ra;
        place(proto[p.kind],p,so,ra,nullptr);
        if(int(so.size())!=p.nsol || int(ra.size())!=p.nrail)continue;
        for(int j=0;j<p.nsol;j++){
          Solid &s=sol[p.sol0+j];
          s.y0=so[j].y0;s.ya=so[j].ya;s.yb=so[j].yb;
        }
        for(int j=0;j<p.nrail;j++){
          Rail &a=rails[p.rail0+j];
          if(a.p.size()==ra[j].p.size())for(size_t k=0;k<a.p.size();k++)a.p[k].y=ra[j].p[k].y;
        }
        p.broken=false;
        p.brokenAt=0;
      }
    }
    t.streetMute.clear();
    t.lostProps.clear();
    t.streetWear.clear();
    if(!t.streetScars.empty()){
      {
        std::lock_guard<std::mutex> l(hurtMx);
        t.streetScars.clear();
      }
      stale(t);
    }
  }
  // ---- props ----
  // Takes a broken prop out of the world; whoever knocked it down spawns the flying piece.
  void breakProp(int i,bool record=true) {
    Prop &q = props[i];
    if (q.broken) return;
    q.broken = true;
    q.brokenAt = gTime;
    if(record && q.nsol && sol[q.sol0].tile>=0){
      Tile &owner=*tile[sol[q.sol0].tile];
      if(i>=owner.prop0 && i<owner.prop0+owner.nprop)owner.lostProps.insert(i-owner.prop0);
    }
    for (int k = 0; k < q.nsol; k++) {
      Solid &s = sol[q.sol0 + k];
      s.y0 = 1e6f;
      s.ya = s.yb = -1e6f;
    }
    for (int k = 0; k < q.nrail; k++)
      for (auto &p : rails[q.rail0 + k].p) p.y = -1e6f;
  }
  static void place(const Kit &k, const Prop &q, std::vector<Solid> &so, std::vector<Rail> &ra,
                    std::vector<Emitter> *em) {  // a prototype's solids and edges, moved into place
    float c = cosf(q.yaw), s = sinf(q.yaw);
    for (Solid o : k.sol) {
      float x = o.cx * c - o.cz * s, z = o.cx * s + o.cz * c, cs = o.cs * c - o.sn * s, sn = o.sn * c + o.cs * s;
      o.cx = x + q.p.x;
      o.cz = z + q.p.z;
      o.cs = cs;
      o.sn = sn;
      o.y0 += q.p.y;
      o.ya += q.p.y;
      o.yb += q.p.y;
      so.push_back(o);
    }
    for (Rail r : k.rails) {
      for (auto &p : r.p) p = q.p + vec3{p.x * c - p.z * s, p.y, p.x * s + p.z * c};
      ra.push_back(r);
    }
    if (em)
      for (Emitter e : k.emit) {
        e.p = q.p + vec3{e.p.x * c - e.p.z * s, e.p.y, e.p.x * s + e.p.z * c};
        em->push_back(e);
      }
  }

  // ---- tiles ----
  void addTile(TileKind k, int a, int b, float x0, float x1, float z0, float z1) {
    auto t = std::make_unique<Tile>();
    t->id = (int)tile.size();
    t->kind = k;
    t->a = a;
    t->b = b;
    t->x0 = x0;
    t->x1 = x1;
    t->z0 = z0;
    t->z1 = z1;
    tile.push_back(std::move(t));
  }
  void listTiles(){
    for(int cx=0;cx<25;cx++)for(int cz=0;cz<16;cz++){
      float x=MAP_X0+cx*HAL_CHUNK,z=MAP_Z0+cz*HAL_CHUNK;
      float left=x-36,right=x+HAL_CHUNK+36,top=z-36,bottom=z+HAL_CHUNK+36;
      auto include=[&](float a,float b,float c,float d){
        if((a+b)*.5f>=x&&(a+b)*.5f<x+HAL_CHUNK&&(c+d)*.5f>=z&&(c+d)*.5f<z+HAL_CHUNK){
          left=std::min(left,a-2);right=std::max(right,b+2);top=std::min(top,c-2);bottom=std::max(bottom,d+2);
        }
      };
      for(auto &b:gMap.block)include(b.x0,b.x1,b.z0,b.z1);
      for(auto &r:gMap.road){
        vec3 a=r.p.front(),b=r.p.back();
        include(std::min(a.x,b.x)-14,std::max(a.x,b.x)+14,std::min(a.z,b.z)-14,std::max(a.z,b.z)+14);
      }
      // Large fixtures can extend into a neighbouring chunk.
      auto span=[&](float a,float b,float l,float r,float u,float d){
        if(a<x||a>=x+HAL_CHUNK||b<z||b>=z+HAL_CHUNK)return;
        left=std::min(left,l);right=std::max(right,r);
        top=std::min(top,u);bottom=std::max(bottom,d);
      };
      span(-1666,-305,-1680,-1380,-329,-220);
      span(-807,34,-978,-780,22,47);
      span(-625,943,-785,-553,855,1002);
      addTile(TK_BLOCK,cx,cz,left,right,top,bottom);
    }
    addTile(TK_WATER,0,0,MAP_X0-1500,MAP_X1+1500,MAP_Z0-1500,MAP_Z1+1500);
  }
  void buildNear(const Tile &t,Kit &k) const {
    {std::lock_guard<std::mutex> l(hurtMx); k.streetScars=t.streetScars;}
    if(t.kind==TK_BLOCK)k.halChunk(t.a,t.b,true);
    k.edges();k.settle();
  }
  void buildFar(const Tile &t,Kit &k) const {
    {std::lock_guard<std::mutex> l(hurtMx); k.streetScars=t.streetScars;}
    k.farView=true;
    if(t.kind==TK_BLOCK)k.halChunk(t.a,t.b,false);
    if(t.kind==TK_WATER)k.waterFar();
  }
  // A finished tile with the solids and edges of its props.
  Kit *assemble(const Tile &t) const {
    Kit *k = new Kit;
    buildNear(t, *k);
    for (auto &q : k->props) {
      q.sol0 = (int)k->sol.size();
      q.rail0 = (int)k->rails.size();
      place(proto[q.kind], q, k->sol, k->rails, &k->emit);
      q.nsol = (int)k->sol.size() - q.sol0;
      q.nrail = (int)k->rails.size() - q.rail0;
      for (int i = 0; i < q.nrail; i++) k->rails[q.rail0 + i].finish();
      int id = (int)(&q - k->props.data());
      for (int i = 0; i < q.nsol; i++) k->sol[q.sol0 + i].prop = id;
    }
    return k;
  }
  // Everything a worker can do for a tile without touching the World.
  void prepare(Tile &t, const std::vector<Breach> &bad, const Doom *doom = nullptr) const {
    Kit *k = assemble(t);
    t.slabs.clear();
    ravage(*k, bad, false, doom, &t.slabs);
    t.bakeN.bake(k->mesh,k->lights);
    t.bed.separate(k->mesh);
    t.cm = cook(k->mesh, 16);
    t.cg = cook(k->glass, 32);
    t.skinN = Rind();
    t.skinN.take(t.cm, 2);
    t.skinN.take(t.cg, 1);
    k->mesh = Mesh();
    k->glass = Mesh();
    t.kit = k;
  }
  // The same for a tile that has been hit since it was built: new pictures of it, near and far. Its solids were seen to at once.
  void remake(Tile &t) const {
    Doom doom;
    const std::vector<Breach> bad = hurtOf(t, t.gotFar, &doom);
    if (t.redoNear) {
      prepare(t, bad, doom.b.src < 0 ? nullptr : &doom);
      t.lightsN = t.kit->lights;
      t.emitN = t.kit->emit;
      delete t.kit;
      t.kit = nullptr;
    }
    Kit k;
    buildFar(t, k);
    ravage(k, bad, true);
    t.cf = cook(k.mesh, 128);
    t.redo = 2;
  }
  void commit(Tile &t, bool whole = true) {  // whole: with its near look, else that follows by and by
    Kit &k = *t.kit;
    t.nsol = (int)k.sol.size();
    t.sol0 = sSol.take(t.nsol);
    if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
    mark.resize(sol.size(), 0);
    t.nrail = (int)k.rails.size();
    t.rail0 = sRail.take(t.nrail);
    if (sRail.top > (int)rails.size()) rails.resize(sRail.top);
    t.nprop = (int)k.props.size();
    t.prop0 = sProp.take(t.nprop);
    if (sProp.top > (int)props.size()) props.resize(sProp.top);
    for (int i = 0; i < t.nsol; i++) {
      Solid &s = sol[t.sol0 + i] = k.sol[i];
      if (s.prop >= 0) s.prop += t.prop0;
      s.tile = t.id;
      vec2 r = s.reach();
      int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) {
          const int id = b * GX + a;
          auto &c = cell[id];
          // A whole tile is inserted together. Its first entry in this cell follows another tile, or starts an empty list.
          if (c.empty() || c.back() < t.sol0 || c.back() >= t.sol0 + t.nsol) t.solidCells.push_back(id);
          c.push_back(t.sol0 + i);
        }
    }
    for (int i = 0; i < t.nrail; i++) {
      Rail &r = rails[t.rail0 + i] = k.rails[i];
      eachCell(r, [&](std::vector<int> &c) {
        if (c.empty() || c.back() != t.rail0 + i) c.push_back(t.rail0 + i);
      });
    }
    for (int i = 0; i < t.nprop; i++) {
      Prop &q = props[t.prop0 + i] = k.props[i];
      q.sol0 += t.sol0;
      q.rail0 += t.rail0;
    }
    streetReturn(t);
    t.lotCars = std::move(k.lotCars);
    t.emit = k.emit;
    t.bake=std::move(t.bakeN);
    t.lights = k.lights;
    std::vector<Kit::Part> parts = std::move(k.parts);
    t.unsent();
    t.coming = true;
    discard(std::shared_ptr<Kit>(t.kit));
    t.kit = nullptr;
    if (whole) {
      size_t all = SIZE_MAX;
      arrive(t, all);
    }
    t.skin = std::move(t.skinN); t.bed.take();
    t.parts = std::move(parts);
    t.state = Tile::LIVE;
    t.going = false;
    t.swap = -9;
    t.made = t.got;
    std::vector<int> seen;
    for (const Breach &b : hurt)
      if (b.tile == t.id && std::find(seen.begin(), seen.end(), b.src) == seen.end()) {
        seen.push_back(b.src);
        refit(t, b.src);
      }
    live++;
    relist();
    version++;
  }
  // Memory by the megabyte takes a while to give back, too: a worker does it.
  std::vector<std::shared_ptr<void>> trash;
  void discard(std::shared_ptr<void> p) {
    if (pool.empty()) return;
    {
      std::lock_guard<std::mutex> l(mx);
      trash.push_back(std::move(p));
    }
    cv.notify_one();
  }
  void discard(Cooked &m) {
    if (!m.v.empty()) discard(std::make_shared<Cooked>(std::move(m)));
    m = Cooked();
  }
  static constexpr size_t PORTION = 768 * 1024;  // so many bytes of tiles go to the GPU in one picture
  // Sends more of a tile's near look and says whether it is complete.
  bool arrive(Tile &t, size_t &most) {
    if (!t.there[0]) t.there[0] = t.mesh.trickle(t.cm, t.sent[0], most);
    if (t.there[0] && !t.there[1]) t.there[1] = t.glass.trickle(t.cg, t.sent[1], most);
    if (!t.there[0] || !t.there[1]) return false;
    t.coming = false;
    discard(t.cm);
    discard(t.cg);
    t.unsent();
    looks++;
    return true;
  }
  void deliver(size_t most) {  // the nearest first
    while (most) {
      Tile *t = nullptr;
      for (auto &q : tile)
        if (q->coming && !q->going && (!t || q->d < t->d)) t = q.get();
      if (!t || !arrive(*t, most)) return;
      t->swap = gTime;
    }
  }
  // The same for what a worker has made of a tile after a blow. It is shown when its moment has come.
  bool ahead(Tile &t, const Cooked &m, const Cooked &g, const Cooked &f, bool full, size_t &most) {
    if (!t.there[2]) t.there[2] = t.farN.trickle(f, t.sent[2], most);
    if (!full) return t.there[2];
    if (t.there[2] && !t.there[0]) t.there[0] = t.meshN.trickle(m, t.sent[0], most);
    if (t.there[0] && !t.there[1]) t.there[1] = t.glassN.trickle(g, t.sent[1], most);
    if (!t.there[1]) return false;
    for (; t.laid < t.slabs.size() && most; t.laid++) {
      Slab &s = t.slabs[t.laid];
      const size_t bytes = s.m.v.size() * sizeof(GVtx) + s.m.i.size() * 4 + 16384;  // the last for the making of three names
      s.g.commit(s.m);
      s.m = Cooked();
      most -= std::min(most, bytes);
    }
    return t.laid >= t.slabs.size();
  }
  void show(Tile &t, size_t &most) {
    if (!ahead(t, t.showM, t.showG, t.showF, t.showNear, most)) return;
    t.far.free();
    t.far = std::move(t.farN);
    t.farN = GpuMesh();
    if (t.showNear) {
      t.old.push_back({t.mesh, t.glass, t.struck});
      t.mesh = std::move(t.meshN);
      t.glass = std::move(t.glassN);
      t.meshN = GpuMesh();
      t.glassN = GpuMesh();
    }
    hidden(t);
    looks++;
  }
  void hidden(Tile &t) {
    t.showing = false;
    discard(t.showF);
    discard(t.showM);
    discard(t.showG);
    t.unsent();
  }
  void recall(Tile &t) {  // what was sent ahead is not wanted any more
    t.meshN.free();
    t.glassN.free();
    t.farN.free();
    for (Slab &s : t.slabs) s.g.free();
    t.unsent();
  }
  void enlist(int i) {  // into the cells it reaches
    const Solid &s = sol[i];
    vec2 r = s.reach();
    int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
    for (int b = b0; b <= b1; b++)
      for (int a = a0; a <= a1; a++) cell[b * GX + a].push_back(i);
  }
  template <class F>
  static void eachCellOf(const Rail &r, std::vector<std::vector<int>> &g, F &&f) {
    int last = -1;
    for (float s = 0;; s += GC * .45f) {
      vec3 p = r.at(std::min(s, r.total));
      int c = cz(p.z) * GX + cx(p.x);
      if (c != last) f(g[c]);
      last = c;
      if (s >= r.total) break;
    }
  }
  template <class F>
  void eachCell(const Rail &r, F &&f) {
    eachCellOf(r, rcell, f);
  }
  void drop(Tile &t) {
    t.streetMute.clear();
    if (t.showing) {  // the far look must know of the blow as well
      size_t all = SIZE_MAX;
      show(t, all);
    }
    for (const Tile::Run &q : t.bits) scrap(q);
    t.bits.clear();
    t.whole.clear();
    t.felled.clear();
    t.lostRails.clear();
    t.parts.clear();
    for (Tile::Old &o : t.old) {
      o.mesh.free();
      o.glass.free();
    }
    t.old.clear();
    discard(std::make_shared<Rind>(std::move(t.skin)));
    t.skin = Rind();
    t.bed.clear();
    if (t.coming) {
      t.coming = false;
      t.cm = t.cg = Cooked();
      t.unsent();
    }
    if (t.redo == 2) recall(t);
    if (t.redo == 2 && t.redoNear) {
      t.redoNear = false;
      t.cm = t.cg = Cooked();
      t.skinN = Rind();
      t.slabs.clear();
    }
    for (int id : t.solidCells) {
      auto &c = cell[id];
      c.erase(std::remove_if(c.begin(), c.end(), [&](int q) { return q >= t.sol0 && q < t.sol0 + t.nsol; }), c.end());
    }
    t.solidCells.clear();
    for (int i = t.rail0; i < t.rail0 + t.nrail; i++) {
      eachCell(rails[i], [&](std::vector<int> &c) { c.erase(std::remove(c.begin(), c.end(), i), c.end()); });
      rails[i] = Rail();
    }
    sSol.give(t.sol0, t.nsol);
    sRail.give(t.rail0, t.nrail);
    sProp.give(t.prop0, t.nprop);
    t.nsol = t.nrail = t.nprop = 0;
    t.mesh.free();
    t.glass.free();
    t.emit.clear();
    t.bake.patches.clear();
    t.lights.clear();
    t.lotCars.clear();
    t.state = Tile::EMPTY;
    live--;
    relist();
    version++;
    looks++;
  }
  void relist() {
    emit.clear();
    for (auto &t : tile)
      if (t->state == Tile::LIVE) emit.insert(emit.end(), t->emit.begin(), t->emit.end());
  }

  // ---- wrecking ----
  std::vector<Breach> hurt;  // all that has been knocked down so far, oldest first. The workers read it too, so it is only touched under hurtMx
  mutable std::mutex hurtMx;
  static const int HURT_MAX = 160, HOUSE_MAX = 24;  // so many holes are remembered, so many in one house
  std::vector<Breach> hurtOf(Tile &t, int &got, Doom *doom = nullptr) const {
    std::lock_guard<std::mutex> l(hurtMx);
    std::vector<Breach> o;
    for (const Breach &b : hurt)
      if (b.tile == t.id && (t.doom.empty() || !sameHouse(t, b.src, t.doom[0].b.src))) o.push_back(b);
    if (!t.doom.empty()) {
      o.push_back(t.doom[0].b);  // drawn as it will be when it is down
      if (doom) *doom = t.doom[0];  // the worker owns its copy after unlocking
    }
    got = t.rev;
    return o;
  }
  static const Kit::Part *partOf(const Tile &t, int src) {
    for (const Kit::Part &q : t.parts)
      if (src >= q.s0 && src < q.s1) return &q;
    return nullptr;
  }
  static bool within(const Poly &p, vec2 q) {  // whichever way the outline runs
    int s = 0;
    for (size_t i = 0; i < p.size(); i++) {
      const vec2 e = p[(i + 1) % p.size()] - p[i], v = q - p[i];
      s += e.x * v.y - e.y * v.x > 0 ? 1 : -1;
    }
    return p.size() > 2 && abs(s) == (int)p.size();
  }
  static bool sameHouse(const Tile &t, int a, int b) {
    const Kit::Part *p = partOf(t, a);
    return p && p == partOf(t, b);
  }
  void scrap(const Tile::Run &q) {  // takes a run of pieces out of the world
    for (int i = q.a; i < q.a + q.n; i++) {
      Solid &s = sol[i];
      vec2 r = s.reach();
      int a0 = cx(s.cx - r.x - PAD), a1 = cx(s.cx + r.x + PAD), b0 = cz(s.cz - r.y - PAD), b1 = cz(s.cz + r.y + PAD);
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) {
          auto &c = cell[b * GX + a];
          c.erase(std::remove(c.begin(), c.end(), i), c.end());
        }
      s = Solid();
      s.t = SOL_BOX;
      s.cx = s.cz = s.hx = s.hz = s.sn = s.R = 0;
      s.cs = 1;
      s.y0 = 1e6f;
      s.ya = s.yb = -1e6f;
      s.surf = SF_CONCRETE;
      s.thin = true;
    }
    sSol.give(q.a, q.n);
  }
  // Works out anew what is left of a house to bump into.
  void refit(Tile &t, int src) {
    if (src < 0 || src >= t.nsol) return;
    bool down = false;
    for (const Breach &b : hurt) down |= b.tile == t.id && b.src == src && b.kind == HK_FELL;
    if (const Kit::Part *q = partOf(t, src); q && (down || t.felled.count(src))) {
      for (size_t i = t.bits.size(); i-- > 0;)
        if (t.bits[i].src >= q->s0 && t.bits[i].src < q->s1) {
          scrap(t.bits[i]);
          t.bits.erase(t.bits.begin() + i);
        }
      for (int k = q->s0; k < q->s1; k++) {
        Solid &o = sol[t.sol0 + k];
        if (down) {
          if (!t.whole.count(k)) t.whole[k] = o;
          o.y0 = 1e6f;
          o.ya = o.yb = -1e6f;
        } else if (t.whole.count(k)) {
          o = t.whole[k];
          t.whole.erase(k);
        }
      }
      if (!down) {
        t.felled.erase(src);
        for (auto it = t.lostRails.begin(); it != t.lostRails.end();) {
          auto &lost = it->second;
          lost.houses.erase(src);
          if (!lost.houses.empty()) {
            ++it;
            continue;
          }
          const int i = t.rail0 + it->first.first;
          bool broken = false;
          for (int j = t.prop0; j < t.prop0 + t.nprop; ++j) {
            const Prop &p = props[j];
            if (p.broken && i >= p.rail0 && i < p.rail0 + p.nrail) broken = true;
          }
          if (!broken) rails[i].p[it->first.second].y = lost.height;
          it = t.lostRails.erase(it);
        }
        return;
      }
      t.felled.insert(src);
      const Breach *b = nullptr;
      for (const Breach &o : hurt)
        if (o.tile == t.id && o.src == src && o.kind == HK_FELL) b = &o;
      const Wreckage w(*q, b->seed, b->col);
      // Lower only the affected points. Keep the original height until
      // the last building covering this rail has been restored.
      for (int i = 0; i < t.nrail; ++i) {
        auto &points = rails[t.rail0 + i].p;
        for (int k = 0; k < (int)points.size(); ++k) {
          vec3 &p = points[k];
          const auto key = std::make_pair(i, k);
          auto old = t.lostRails.find(key);
          const float y = old == t.lostRails.end() ? p.y : old->second.height;
          if (y <= w.base + 1.6f || w.inset({p.x, p.z}) <= -2.2f) continue;
          auto &lost = t.lostRails[key];
          lost.height = y;
          lost.houses.insert(src);
          p.y = -1e6f;
        }
      }
      build(t, src, w.solids());
      return;
    }
    Solid &s = sol[t.sol0 + src];
    if (!t.whole.count(src)) t.whole[src] = s;
    const Solid was = t.whole[src];
    for (size_t i = 0; i < t.bits.size(); i++)
      if (t.bits[i].src == src) {
        scrap(t.bits[i]);
        t.bits.erase(t.bits.begin() + i);
        break;
      }
    std::vector<Breach> br;
    for (const Breach &b : hurt)
      if (b.tile == t.id && b.src == src) br.push_back(b);
    if (br.empty()) {
      s = was;
      t.whole.erase(src);
      return;
    }
    s.y0 = 1e6f;
    s.ya = s.yb = -1e6f;
    Ruin u;
    u.lay(was, br[0].n, br[0].seed);
    for (const Breach &b : br) u.hit(b);
    build(t, src, u.solids(br));
  }
  void build(Tile &t, int src, const std::vector<Solid> &q) {
    Tile::Run r{src, sSol.take((int)q.size()), (int)q.size()};
    if (sSol.top > (int)sol.size()) sol.resize(sSol.top);
    mark.resize(sol.size(), 0);
    for (int i = 0; i < r.n; i++) {
      Solid &o = sol[r.a + i] = q[i];
      o.tile = t.id;
      o.src = src;
      enlist(r.a + i);
    }
    t.bits.push_back(r);
  }
  void stale(Tile &t) {  // its pictures no longer show what there is
    if (t.rev == t.made) t.since = gTime;
    std::lock_guard<std::mutex> l(hurtMx);
    t.rev++;
  }
  int srcOf(int i) const {
    if (i < 0 || i >= (int)sol.size() || sol[i].tile < 0 || sol[i].prop >= 0) return -1;
    return sol[i].src >= 0 ? sol[i].src : i - tile[sol[i].tile]->sol0;
  }
  static bool flattened(const Tile &t, int src) {
    if (t.felled.empty()) return false;
    const Kit::Part *q = partOf(t, src);
    if (!q) return false;
    auto down = t.felled.lower_bound(q->s0);
    return down != t.felled.end() && *down < q->s1;
  }
  // Within the walls of a house that has been opened up?
  bool gutted(vec3 e) const {
    for (const Breach &b : hurt)
      if (const Tile &t = *tile[b.tile]; t.state == Tile::LIVE)
        if (const Kit::Part *q = partOf(t, b.src); q && e.y < q->y1 && within(q->p, {e.x, e.z})) return true;
    return false;
  }
  // The house that solid i is, or was before it had holes in it.
  const Solid *house(int i) const {
    const int k = srcOf(i);
    if (k < 0) return nullptr;
    const Tile &t = *tile[sol[i].tile];
    if (t.state != Tile::LIVE || k >= t.nsol || flattened(t, k)) return nullptr;
    auto w = t.whole.find(k);
    const Solid *s = w != t.whole.end() ? &w->second : &sol[t.sol0 + k];
    return Ruin::fits(*s) ? s : nullptr;
  }
  // Where exactly a hole would come if one were made there now, or false when that is not possible. b says which kind and how large.
  bool measure(Breach &b, vec3 p, vec3 n, int i) const {
    const Solid *s = house(i);
    if (!s) return false;
    b.tile = sol[i].tile;
    b.src = srcOf(i);
    int had = 0;
    vec3 front{0, 0, 0};
    uint32_t sd = b.seed;
    for (const Breach &o : hurt)
      if (o.tile == b.tile && o.src == b.src && !had++) front = o.n, sd = o.seed;
    return had < HOUSE_MAX && site(b, *s, p, n, front, sd);
  }
  // Opens the wall, floor or roof that solid i shows at p, looking along n. Returns false when nothing gives way there.
  bool breach(vec3 p, vec3 n, int i, float r, int kind, vec3 col, uint8_t mat, uint32_t seed, Breach *made = nullptr) {
    Breach b;
    b.kind = kind;
    b.r = r;
    b.seed = seed ? seed : 1;
    b.col = col;
    b.mat = mat;
    b.t = gTime;
    if (!measure(b, p, n, i)) return false;
    Tile &t = *tile[b.tile];
    const int src = b.src;
    // Make room before adding the hit. Mending the wall we just struck would close the new opening too.
    while ((int)hurt.size() >= HURT_MAX) {
      auto old = std::find_if(hurt.begin(), hurt.end(), [&](const Breach &o) {
        if (o.tile == b.tile && (o.src == src || sameHouse(t, o.src, src))) return false;
        // A scheduled collapse replaces its holes with one ruin. Keep that space reserved.
        const Tile &u = *tile[o.tile];
        return u.doom.empty() || !sameHouse(u, o.src, u.doom.front().b.src);
      });
      if (old == hurt.end()) return false;
      mend(old->tile, old->src);
    }
    {
      std::lock_guard<std::mutex> l(hurtMx);
      hurt.push_back(b);
    }
    refit(t, src);
    stale(t);
    version++;
    looks++;
    if (made) *made = b;
    return true;
  }
  // How near a house is to coming down, 0..1: what has been blown out of it against what holds it up. The lowest storeys carry the rest.
  float strain(const Tile &t, int src) const {
    const Kit::Part *q = partOf(t, src);
    if (!q) return 0;
    const float A = fabsf(polyArea(q->p)), land = CURB;
    if(A<8 || q->p.size()<3)return 0;
    float s = 0;
    for (const Breach &b : hurt)
      if (b.tile == t.id && b.src >= q->s0 && b.src < q->s1 && b.kind != HK_FELL)
        s += b.kind == HK_SAWN ? .30f : b.r * b.r / 6.2f * (b.level() ? .4f : b.c.y < land + 5 ? 1.f : b.c.y < land + 9 ? .7f : .42f);
    // More frontage and more storeys mean more supports to take out.
    float load=1.28f+.031f*sqrtf(A)+.23f*sqrtf(std::max(0.f,q->y1-8.f));
    return s/clampf(load,1.9f,6.6f);
  }
  // Brings the house down at the moment `when`, or as soon after it as the workers have broken it up. from: where the last blow landed.
  bool fell(int id, int src, vec3 from, float when, uint32_t seed, int by = -1) {
    Tile &t = *tile[id];
    const Kit::Part *q = partOf(t, src);
    if (!q || t.state != Tile::LIVE || !t.doom.empty()) return false;
    if (flattened(t, src)) return false;
    Doom d;
    int big = src;
    float area = 0;
    for (int k = q->s0; k < q->s1; k++) {
      auto w = t.whole.find(k);
      const Solid &s = w != t.whole.end() ? w->second : sol[t.sol0 + k];
      if (Ruin::fits(s) && s.hx * s.hz > area) area = s.hx * s.hz, big = k;
    }
    for (const Breach &b : hurt)
      if (b.tile == id && b.src >= q->s0 && b.src < q->s1) d.holes.push_back(b), d.b.col = b.col;
    d.b.tile = id;
    d.b.src = big;
    d.b.kind = HK_FELL;
    d.b.seed = seed | 1;
    d.b.t = when;
    d.b.r = 6;
    d.b.c = {0, CURB, 0};
    for (vec2 v : q->p) d.b.c += vec3{v.x, 0, v.y} * (1.f / q->p.size());
    d.b.n = {1, 0, 0};
    d.from = from;
    d.by = by;
    {
      std::lock_guard<std::mutex> l(hurtMx);
      t.doom.push_back(d);
      t.rev++;
    }
    t.due = when;
    return true;
  }
  // Gameplay consumes each collapse once, even if several tiles finish on the same tick
  // or their slabs have already left the shorter replay history.
  struct Collapse {
    float t0, r, h;
    vec3 c, col;
    Poly p;
    int by;
  };
  std::vector<Collapse> pendingCollapses;
  struct Fall {
    float t0;
    std::vector<Slab> s;
    int id = 0, by = -1;  // id: given by Debris, which lets the slabs fall
    vec3 lo, hi;
  };
  std::vector<Fall> falls;  // the houses that came down lately, in pieces. Kept for the replay
  void down(Tile &t) {      // the moment has come, and the pictures are ready
    const Doom d = t.doom[0];
    const Kit::Part *q = partOf(t, d.b.src);
    {
      std::lock_guard<std::mutex> l(hurtMx);
      hurt.erase(std::remove_if(hurt.begin(), hurt.end(), [&](const Breach &b) { return b.tile == t.id && q && b.src >= q->s0 && b.src < q->s1; }), hurt.end());
      hurt.push_back(d.b);
      hurt.back().t = gTime;
      t.doom.clear();
    }
    refit(t, d.b.src);
    const float radius = q ? sqrtf(fabsf(polyArea(q->p)) / PI) : 6;
    pendingCollapses.push_back({gTime, radius, q ? q->y1 : 12.f, d.b.c, d.b.col, q ? q->p : Poly{}, d.by});
    Fall f;
    f.t0 = gTime;
    f.by = d.by;
    f.lo = f.hi = d.b.c;
    f.s = std::move(t.slabs);
    t.slabs.clear();
    for (Slab &s : f.s) {
      s.lie += 24;
      f.lo = {std::min(f.lo.x, s.c.x), std::min(f.lo.y, s.c.y), std::min(f.lo.z, s.c.z)};
      f.hi = {std::max(f.hi.x, s.c.x), std::max(f.hi.y, s.c.y), std::max(f.hi.z, s.c.z)};
    }
    falls.push_back(std::move(f));
    if (falls.size() > 3) freeFall(0);
  }
  void freeFall(size_t i) {
    for (Slab &s : falls[i].s) s.g.free();
    falls.erase(falls.begin() + i);
  }
  void mend(int id, int src) {  // the oldest ruin is built up again, whole
    {
      std::lock_guard<std::mutex> l(hurtMx);
      hurt.erase(std::remove_if(hurt.begin(), hurt.end(), [&](const Breach &b) { return b.tile == id && b.src == src; }), hurt.end());
    }
    Tile &t = *tile[id];
    if (t.state == Tile::LIVE) refit(t, src);
    stale(t);
    version++;
    looks++;
  }
  void restore(std::vector<Breach> all) {  // a saved game, or a new one: everything that was broken before is whole, and what the save knows of is broken
    resetStreetScars({});
    pendingCollapses.clear();
    while (!falls.empty()) freeFall(0);
    deadSignals.clear();
    for(auto &t:tile)streetRepair(*t);
    for (auto &p : tile) {
      Tile &t = *p;
      for (Tile::Old &o : t.old) {
        o.mesh.free();
        o.glass.free();
      }
      t.old.clear();
      t.due = -9;
      if (t.redo) t.obsolete = true;
      if (!t.doom.empty()) {
        std::lock_guard<std::mutex> l(hurtMx);
        t.doom.clear();
        t.rev++;
      }
    }
    std::vector<std::pair<int, int>> was;
    for (const Breach &b : hurt)
      if (std::find(was.begin(), was.end(), std::make_pair(b.tile, b.src)) == was.end()) was.push_back({b.tile, b.src});
    for (auto &q : was) mend(q.first, q.second);
    for (const Breach &b : all) {
      if (b.tile < 0 || b.tile >= (int)tile.size() || b.src < 0) continue;
      Tile &t = *tile[b.tile];
      {
        std::lock_guard<std::mutex> l(hurtMx);
        hurt.push_back(b);
      }
      if (t.state == Tile::LIVE) refit(t, b.src);
      stale(t);
    }
    version++;
    looks++;
  }
  // Fits a hole to the wall it is made in: straight onto it, clear of the corners, and ending at a floor or an inner wall where it nearly does so anyway.
  static bool site(Breach &b, const Solid &s, vec3 p, vec3 n, vec3 front, uint32_t seed) {
    const Poly q = Ruin::plan(s);
    const bool saw = b.kind == HK_SAWN;
    b.c = p;
    int edge = -1;
    if (fabsf(n.y) < .7f)
      for (size_t e = 0; e < q.size(); e++) {
        const vec2 d = norm(q[(e + 1) % q.size()] - q[e]), o{d.y, -d.x};
        if (dot(o, norm(vec2{n.x, n.z})) > .8f && fabsf(dot(vec2{p.x, p.z} - q[e], o)) < .6f) edge = (int)e;
      }
    if (edge >= 0) {
      const vec2 A = q[edge], d = norm(q[(edge + 1) % q.size()] - A), o{d.y, -d.x};
      const float off = dot(vec2{p.x, p.z} - A, o);
      b.n = {o.x, 0, o.y};
      b.c = p - b.n * off;
    }
    Ruin u;
    u.lay(s, dot(front, front) > 0 ? front : edge >= 0 ? b.n : n, seed);  // front: how the house was divided the first time
    const float want = saw ? .66f : b.r * 1.2f, low = u.lv[0], top = u.lv[u.ns];
    if (fabsf(n.y) > .7f) {
      if (saw) return false;
      int k = -1;
      for (int j = 1; j <= u.ns; j++)
        if (fabsf(p.y - (n.y > 0 ? u.lv[j] : u.lv[j] - (j < u.ns ? Ruin::DECK : Ruin::DECK))) < .8f) k = j;
      if (k < 1 || !u.inside({p.x, p.z}, 1.1f)) return false;
      b.n = {0, 1, 0};
      b.c.y = u.lv[k];
      b.r = std::min(b.r, 1.9f);
      const vec3 U = b.U(), V = b.V();
      auto room = [&](vec3 d) {
        float x = 0;
        while (x < b.r * 1.3f && u.inside({b.c.x + d.x * x, b.c.z + d.z * x}, .45f)) x += .1f;
        return std::max(.3f, x);
      };
      b.lf = room(-U);
      b.rt = room(U);
      b.dn = room(-V);
      b.up = room(V);
      return true;
    }
    const int k = u.storey(b.c.y);
    const float fl = u.lv[k], ce = u.lv[k + 1] - Ruin::DECK;
    if (edge < 0) {  // a wall inside: which one
      const float a = (dot(vec2{p.x, p.z}, u.u) - u.u0) / u.du, c = (dot(vec2{p.x, p.z}, u.w) - u.w0) / u.dw;
      const vec2 m = norm(vec2{n.x, n.z});
      const bool across = fabsf(dot(m, u.u)) > .7f;
      const float g = across ? a : c, w = across ? u.du : u.dw;
      if (fabsf(g - roundf(g)) * w > .4f || roundf(g) < 1 || roundf(g) > (across ? u.nu : u.nw) - 1) return false;
      const vec2 ax = across ? u.u : u.w;
      const float at = (across ? u.u0 : u.w0) + roundf(g) * w;
      b.in = true;
      b.n = vec3{ax.x, 0, ax.y} * (dot(m, ax) > 0 ? 1.f : -1.f);
      b.c = p + vec3{ax.x, 0, ax.y} * (at - dot(vec2{p.x, p.z}, ax));
      b.r = std::min(b.r, 1.7f);
    }
    if (saw) b.c.y = fl + 1.10f;
    const vec3 U = b.U();
    const vec2 U2{U.x, U.z}, c{b.c.x, b.c.z};
    // sideways: the corners of the house, then the inner walls
    float side[2];
    for (int e = 0; e < 2; e++) {
      const vec2 d = U2 * (e ? 1.f : -1.f);
      float lim = 1e9f;
      for (size_t j = 0; j < q.size(); j++) {
        const vec2 g = norm(q[(j + 1) % q.size()] - q[j]), o{g.y, -g.x};
        const float v = dot(d, o);
        if (v > .05f) lim = std::min(lim, dot(q[j] - c, o) / v);
      }
      lim -= Ruin::WALL + .06f;
      if (lim < (saw ? .3f : .5f)) return false;
      const bool across = fabsf(dot(d, u.u)) > .9f;
      if (across || fabsf(dot(d, u.w)) > .9f) {
        const vec2 ax = across ? u.u : u.w;
        const float w = across ? u.du : u.dw, o = dot(c, ax) - (across ? u.u0 : u.w0), sg = dot(d, ax);
        const int cnt = across ? u.nu : u.nw;
        for (int j = 1; j < cnt; j++) {
          const float x = (j * w - o) * sg;
          if (x > .45f && want - x > -.05f && (b.in || want - x < .85f)) lim = std::min(lim, x - .10f);
        }
      }
      side[e] = lim;
    }
    b.lf = side[0];
    b.rt = side[1];
    // down and up
    const float d = b.c.y - fl, over = b.r * 1.2f - d;
    if (saw || b.in || k == 0 || (over > -.35f && over < .9f)) {
      b.dn = std::max(.05f, d - .012f);
      b.foot = saw || over > -.35f;
    } else
      b.dn = b.c.y - low - .012f;
    const float head = ce - b.c.y, past = b.r * 1.2f - head;
    if (saw)
      b.up = std::min(1.12f, head - .05f);
    else if (b.in || k == u.ns - 1 || past < .9f)
      b.up = head - (k == u.ns - 1 && !b.in ? .25f : .02f);
    else
      b.up = top - .7f - b.c.y;
    return b.up > .2f;
  }
  // Sends hit tiles to the workers and takes their new pictures back. The old one is kept for as long as a replay may want it.
  void repaint(bool all) {
    bool any = false;
    size_t most = PORTION;
    for (size_t i = falls.size(); i-- > 0;)
      if (!hold && gTime - falls[i].t0 > 45) freeFall(i);
    for (auto &p : tile) {
      Tile &t = *p;
      while (!t.old.empty() && (t.old.size() > 4 || (!hold && gTime - t.old[0].until > 40))) {
        t.old[0].mesh.free();
        t.old[0].glass.free();
        t.old.erase(t.old.begin());
      }
      const bool ready = t.redo == 2;
      size_t rest = SIZE_MAX;
      if (t.showing && !hold) show(t, ready || all ? rest : most);
      if (ready && (t.obsolete || (!t.doom.empty() && t.redoNear && t.slabs.empty()))) {
        // A far-only worker owns cf. A concurrent streamed load owns cm and cg.
        t.obsolete = false;
        if (t.redoNear || !t.coming) recall(t);
        else t.farN.free(), t.sent[2] = 0, t.there[2] = false;
        t.cf = Cooked();
        if (t.redoNear) {
          t.cm = t.cg = Cooked();
          t.skinN = Rind();
          t.slabs.clear();
        }
        t.redo = 0;
      } else if (ready && !t.coming && !t.showing) {
        // Sent before its moment comes. A house that falls does so on time: the rest then goes at once.
        const bool full = t.redoNear && t.state == Tile::LIVE, crash = !t.doom.empty() && full, now = gTime >= t.due && !hold;
        if (crash && !now) {  // evenly over the pictures that are left until it falls
          size_t left = (t.cf.v.size() + t.cm.v.size() + t.cg.v.size()) * sizeof(GVtx) + (t.cf.i.size() + t.cm.i.size() + t.cg.i.size()) * 4 - t.sent[0] - t.sent[1] - t.sent[2];
          for (const Slab &s : t.slabs) left += s.m.v.size() * sizeof(GVtx) + s.m.i.size() * 4 + 16384;
          rest = std::max(most, left / (size_t)std::max(1.f, (t.due - gTime) * 50 - 1));
        }
        ahead(t, t.cm, t.cg, t.cf, full, crash || (now && all) ? rest : most);
        if (now) {
          t.farMade = t.gotFar;
          if (crash) down(t), t.since = gTime;
          if (full) {
            t.skin = std::move(t.skinN); t.bed.take();
            t.bake=std::move(t.bakeN);
            t.lights = t.lightsN;
            t.emit = t.emitN;
            relist();
            t.made = t.gotFar;
            t.struck = t.since;
            t.since = gTime;
            version++;
          }
          t.showing = true;
          t.showNear = full;
          t.showF = std::move(t.cf);
          t.cf = Cooked();
          if (t.redoNear) {
            t.showM = std::move(t.cm);
            t.showG = std::move(t.cg);
            t.cm = t.cg = Cooked();
          }
          t.redo = 0;
          show(t, most);
        }
      }
      const int s = t.state;
      if (t.redo == 0 && !t.coming && (s == Tile::LIVE || s == Tile::EMPTY) && t.rev != (s == Tile::LIVE ? std::min(t.made, t.farMade) : t.farMade)) {
        t.redoNear = s == Tile::LIVE;
        t.redo = 1;
        std::lock_guard<std::mutex> l(mx);
        jobs.push_front({&t, true});
        any = true;
      }
    }
    if (any) cv.notify_all();
  }
  // What a ray runs into between here and best metres on: the very surface that is drawn there.
  bool touch(vec3 o, vec3 d, float best, Touch &q) const {
    const Rind::Tri *f = nullptr;
    const vec3 e = o + d * best;
    for (auto &t : tile) {
      if (t->state != Tile::LIVE) continue;
      const float m = 4;
      if (std::max(o.x, e.x) < t->x0 - m || std::min(o.x, e.x) > t->x1 + m || std::max(o.z, e.z) < t->z0 - m || std::min(o.z, e.z) > t->z1 + m) continue;
      if (const Rind::Tri *h = t->skin.hit(o, d, best)) f = h;
      if (const Rind::Tri *h = t->bed.skin.hit(o, d, best)) f = h;
    }
    if (!f) return false;
    q.p = o + d * best;
    q.n = norm(cross(f->b - f->a, f->c - f->a));
    if (dot(q.n, d) > 0) q.n = -q.n;
    q.mat = f->mat;
    q.col = {f->col[0] / 255.f, f->col[1] / 255.f, f->col[2] / 255.f};
    return true;
  }

  // ---- workers ----
  bool hold = false;
  std::vector<std::thread> pool;
  std::mutex mx;
  std::condition_variable cv;
  std::deque<std::pair<Tile *, bool>> jobs;  // true: only new pictures of it
  bool stop = false;
  int workers = 1;
  void run() {
    for (;;) {
      Tile *t;
      bool again;
      std::vector<std::shared_ptr<void>> old;
      {
        std::unique_lock<std::mutex> l(mx);
        cv.wait(l, [&] { return stop || !jobs.empty() || !trash.empty(); });
        if (stop) return;
        if (jobs.empty() || trash.size() > 24) {
          old.swap(trash);
          continue;
        }
        t = jobs.front().first;
        again = jobs.front().second;
        jobs.pop_front();
      }
      if (again)
        remake(*t);
      else {
        prepare(*t, hurtOf(*t, t->got));
        t->state = Tile::BUILT;
      }
    }
  }
  void shut() {
    {
      std::lock_guard<std::mutex> l(mx);
      stop = true;
    }
    cv.notify_all();
    for (auto &t : pool) t.join();
    pool.clear();
  }
  ~World() { shut(); }  // whichever way the program ends
  template <class F>
  static void parallel(int n, F &&f) {
    int k = std::max(1, (int)std::thread::hardware_concurrency());
    std::atomic<int> at{0};
    std::vector<std::thread> v;
    for (int i = 0; i < k; i++)
      v.emplace_back([&] {
        for (int j; (j = at++) < n;) f(j);
      });
    for (auto &t : v) t.join();
  }

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come
    gMap.build();
    gAtlas.begin();
    {
      Kit k;
      k.paintProps();
      k.paintShops();
      k.paintCity();
      k.paintWest();
      k.paintEast();
      k.paintJersey();
    }
    CarSigns::paint();
    LawSigns::paint();
    paintBikes();
    paintPlaces();
    under::stationPaint(gAtlas);
    under::trainPaint();
    Kit::nightPrint();
    CarSigns::paintPack();
    gAtlas.finish();
    show(.56f);
    cell.resize(GX * GZ);
    rcell.resize(GX * GZ);
    for (int i = 0; i < PR_COUNT; i++) {
      proto[i].protoProp(i);
      proto[i].edges();
      if (!proto[i].mesh.i.empty()) propMesh[i].upload(proto[i].mesh);
      if (!proto[i].glass.i.empty()) propGlass[i].upload(proto[i].glass);
      if (i < PR_TREE_A || i > PR_TREE_C) continue;
      Mesh part[2];
      const Mesh &m = proto[i].mesh;
      for (size_t k = 0; k + 2 < m.i.size(); k += 3) {
        float top = -1;
        for (int e = 0; e < 3; e++) top = std::max(top, m.v[m.i[k + e]].p.y);
        Mesh &o = part[top < .06f];
        for (int e = 0; e < 3; e++) {
          Vtx v = m.v[m.i[k + e]];
          if (top > .06f && v.p.y < .06f) v.p.y = .58f;  // the cut
          o.i.push_back((uint32_t)o.v.size());
          o.v.push_back(v);
        }
      }
      MB b(&part[0]);
      b.st = S(0xc79a5c, M_WOOD, .8f);
      b.cyl({0, .575f, 0}, {0, .60f, 0}, .128f, .128f, 9);
      felled[i - PR_TREE_A].upload(part[0]);
      if (!part[1].i.empty()) pit[i - PR_TREE_A].upload(part[1]);
    }
    listTiles();
    const int n = (int)tile.size(), PART = 90;  // a part at a time, so that the next one finds the memory of the last
    for (int a = 0; a < n; a += PART) {
      std::vector<Cooked> far(std::min(PART, n - a));
      parallel((int)far.size(), [&](int i) {
        Kit k;
        buildFar(*tile[a + i], k);
        tile[a + i]->farCars = std::move(k.lotCars);
        far[i] = cook(k.mesh, 128);
      });
      for (size_t i = 0; i < far.size(); i++)
        if (!far[i].i.empty()) tile[a + i]->far.commit(far[i]);
      show(.56f + .16f * std::min(n, a + PART) / n);
    }
    workers = std::max(2, std::min(6, (int)std::thread::hardware_concurrency() - 3));
    for (int i = 0; i < workers; i++) pool.emplace_back([this] { run(); });
  }
  // Keeps the right tiles loaded around p; v lets it look ahead. Call once per frame. With block set it finishes everything in range before returning.
  void stream(vec3 p, vec3 v, bool block = false, const vec3 *afterCut = nullptr) {
    // At a title cut, skip distant tiles which would fade straight back out before the shot has settled.
    auto wanted = [&](const Tile &t) { return t.d < NEAR_R && (!afterCut || t.dist(*afterCut) <= DROP_R); };
    std::vector<Tile *> want, ready;
    const vec3 q = p + v * 1.6f;
    const bool ahead = p.x != q.x || p.z != q.z;
    for (;;) {
      want.clear();
      ready.clear();
      int busy = 0;
      for (auto &t : tile) {
        if (t->kind == TK_WATER) continue;
        t->d = t->dist(p);
        if (ahead) t->d = std::min(t->d, t->dist(q));
        int s = t->state;
        if (s == Tile::QUEUED) busy++;
        if (s == Tile::LIVE) {
          const bool out = t->d > DROP_R && !hold && t->redo != 1 && t->doom.empty();
          if (out != t->going) {
            t->going = out;
            t->swap = gTime - std::max(0.f, SWAP - (gTime - t->swap));
          }
          if (out && (block || gTime - t->swap >= SWAP)) drop(*t);
        }
        if (s == Tile::EMPTY && wanted(*t)) want.push_back(t.get());
      }
      const int count = block ? (int)want.size() : std::min((int)want.size(), workers + 1 - busy);
      if (count > 0) {
        std::sort(want.begin(), want.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
        {
          std::lock_guard<std::mutex> l(mx);
          for (int i = 0; i < count; i++) {
            want[i]->state = Tile::QUEUED;
            jobs.push_back({want[i], false});
          }
        }
        if (count == 1) cv.notify_one();
        else cv.notify_all();
      }
      int done = 0;
      bool gap = false;
      for (auto &t : tile)
        if (t->state == Tile::BUILT) ready.push_back(t.get());
      std::sort(ready.begin(), ready.end(), [](Tile *a, Tile *b) { return a->d < b->d; });
      for (Tile *t : ready) {
        if (!block && done && t->d > 12) break;
        commit(*t, block || t->d < 24);
        if (!block) t->swap = gTime;
        done++;
      }
      for (auto &t : tile)
        if (t->state != Tile::LIVE && t->kind != TK_WATER) gap |= block ? wanted(*t) : t->d < 1;
      if (!gap) {
        deliver(block ? SIZE_MAX : PORTION);
        repaint(block);
        return;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(1));  // the ground under the player must exist before the next step
    }
  }
  // Hands this frame's static geometry and props to the renderer.
  void draw(vec3 eye, vec3 fwd, float zoom = 1) {
    R.pavement.begin(eye,looks);
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    uint32_t gone = 2166136261u;
    for (auto &t : tile) {
      const bool full = t->state == Tile::LIVE && !t->coming;
      if (full) {
        const GpuMesh *mesh = &t->mesh, *glass = &t->glass;
        for (const Tile::Old &o : t->old)
          if (gTime < o.until) {  // a replay of the time before the blow
            mesh = &o.mesh;
            glass = &o.glass;
            break;
          }
        // Preserve the kerb, lines and tyre track as one connected cross-section.
        if (t->bed.refresh()) ++looks;
        if (t->bed.gpu.n) R.statics.push_back(&t->bed.gpu);
        R.statics.push_back(mesh);
        if (float k = (gTime - t->swap) / SWAP; k < 1 && t->far.n) {
          k = t->going ? 1 - sat(k) : sat(k);
          R.fades.push_back({mesh, k, false});
          if (t->bed.gpu.n) R.fades.push_back({&t->bed.gpu, k, false});
          R.fades.push_back({&t->far, k, true});
        }
        if (glass->n) R.glassy.push_back(glass);
      } else if (t->far.n)
        R.statics.push_back(&t->far);
      R.show = Renderer::EYE | Renderer::LAMP;
      for (const LotCar &car : full ? t->lotCars : t->farCars) car.draw(eye, zoom);
      R.show = Renderer::SEEN;
      if (!full) continue;
      R.pavement.add(t->bake);
      if (gEnv.lamps())
        for (auto &l : t->lights)
          if (len(l.p - eye) < l.r + 160) R.light(l.p, l.c * (gEnv.night() * .5f), l.r, l.d, l.cone);
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
        const Prop &q = props[i];
        if (q.broken && gTime >= q.brokenAt) {
          gone = (gone ^ (uint32_t)i) * 16777619u;
          continue;
        }
        vec3 d = q.p - eye;
        float L = len(d);
        if (L > 210 || (PROPS[q.kind].h < 1.6f && L > 110) || (dot(d, fwd) < -30)) continue;
        mat4 X = mAt(q.p, q.yaw);
        R.show = Renderer::EYE | Renderer::LAMP | (tree(q.kind) ? Renderer::SUN0 : 0);  // the sun's other maps have them from standing()
        if (propMesh[q.kind].n) R.inst(&propMesh[q.kind], X);
        if (propGlass[q.kind].n) R.inst(&propGlass[q.kind], X);
        R.show = Renderer::SEEN;
        if ((q.kind == PR_HOTDOG || q.kind == PR_CART) && L < 38) {
          const bool tea=q.kind==PR_CART;
          R.light(xform(X,{0,1.91f,tea?-.68f:.49f}),rgb(tea?0xb7ffe9:0xffba70)*(2.65f*smooth(38,30,L)),4.9f);
        }
        if (q.kind == PR_LAMP && gEnv.lamps() && !lampOut(q.p)) R.lamp(xform(X, {2.32f, 7.7f, 0}));
      }
    }
    for (const Fall &f : falls)
      if (gTime >= f.t0 && gTime < f.t0 + 36)
        for (const Slab &s : f.s) {
          mat4 X;
          if (s.g.n && s.pose(gTime - f.t0, X)) R.inst(&s.g, X);
        }
    if (gEnv.lamps())
      for (auto &e : emit)
        if (e.kind == 6 && !lampOut(e.p)) R.lamp(e.p);
    R.statVer = looks;
    R.restVer = (int)gone;
  }
  static bool tree(int kind) { return kind >= PR_TREE_A && kind <= PR_TREE_C; }
  // The props and the parked cars again, for the sun's kept maps. Leaves close to the player stir, so cascade 0 has the trees from draw().
  void standing(vec3 eye, const Cull *map, int maps) {
    auto off = [&](vec3 p, float r) {
      for (int k = 0; k < maps; k++)
        if (!map[k].out(p, r)) return false;
      return true;
    };
    for (auto &t : tile) {
      const bool full = t->state == Tile::LIVE && !t->coming;
      for (const LotCar &car : full ? t->lotCars : t->farCars)
        if (!off(car.p, 6)) car.cast();
      if (!full) continue;
      for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
        const Prop &q = props[i];
        const GpuMesh &m = propMesh[q.kind];
        if ((q.broken && gTime >= q.brokenAt) || !m.n || off(q.p, len(m.c) + len(m.h))) continue;
        const float L = len(q.p - eye);
        if (L > 240 || (PROPS[q.kind].h < 1.6f && L > 130)) continue;
        R.show = tree(q.kind) ? Renderer::SUN1 | Renderer::SUN2 : Renderer::SEEN;
        R.inst(&m, mAt(q.p, q.yaw));
      }
    }
    R.show = Renderer::SEEN;
  }
};
static World W;
static void fractureGround(vec3 p,float blastRadius=0.f){
  if(!(fabsf(p.x)<2048 && fabsf(p.z)<1500 && fabsf(p.y)<8))return;
  const bool shot=blastRadius<=0;
  const float y=W.ground(p.x,p.z,.23f).y;
  const float base=y-streetBend(p.x,p.z);
  if(base<-.03f||base>.18f)return; // open water
  const float dy=fabsf(p.y-y);
  if(dy>(shot?.33f:blastRadius*1.18f+.13f)) return;
  p.y=base;
  uint32_t seed=uint32_t(int(p.x*1223))*2246822519u^uint32_t(int(p.z*1223))*2654435761u^streetRevision*3266489917u;
  Rng r(seed);
  float radius=shot?r.r(.109f,.149f):clampf(blastRadius*(1-.80f*smooth(.28f,1.22f,dy/std::max(.01f,blastRadius))),.55f,3.8f);
  // Concentrated fire breaks the edges back progressively. Keep separate
  // budgets so a long burst cannot heal every car blast in the district.
  int count=0,old=-1;
  for(int i=0;i<(int)gStreetScars.size();i++){
    const auto &h=gStreetScars[i];
    if(h.shot()!=shot)continue;
    float d=len(flat(h.p-p));
    if(d<(shot?h.r*.82f:std::max(h.r,radius)*.33f)){
      radius=std::min(shot?.41f:3.8f,std::max(h.r,radius)*(shot?1.26f:1.13f));
      p=lerpM(h.p,p,.34f);
      gStreetScars.erase(gStreetScars.begin()+i);
      old=-1;count=0;
      break;
    }
    if(old<0)old=i;
    ++count;
  }
  if(count>=(shot?40:24)&&old>=0)gStreetScars.erase(gStreetScars.begin()+old);
  if(gStreetScars.size()>=STREET_CAP)gStreetScars.erase(gStreetScars.begin());
  gStreetScars.push_back({p,radius,gTime,seed});
  indexStreetScars();
}
