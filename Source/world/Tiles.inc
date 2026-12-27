struct Touch {
  vec3 p, n, col{.6f, .57f, .52f};
  uint8_t mat = M_STONE;
};  // what a bullet, a blade or a rocket has run into
struct Tile {
  std::vector<FixtureScar> streetScars,streetWear;
  std::set<int> lostProps;
  std::map<int,vec3> streetMute;
  enum State { EMPTY, QUEUED, BUILT, LIVE };
  int id = 0;
  TileKind kind = TK_BLOCK;
  int a = 0, b = 0;
  float x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  std::atomic<int> state{EMPTY};  // a, b: which block, street or cell of its kind
  GpuMesh mesh, glass, far;
  std::vector<LotCar> lotCars, farCars;
  Kit *kit = nullptr;
  Cooked cm, cg;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0, prop0 = 0, nprop = 0;
  std::vector<int> solidCells;  // collision cells to unlink once each on drop, even if a solid has since changed shape
  std::vector<Emitter> emit;
  BakedBounce bake, bakeN;
  std::vector<Light> lights;
  vec4 fountain{0, 0, 0, 0};
  float d = 0, swap = -9;
  bool going = false;  // swap: when its near and far looks last changed places; going: on the way back to the far one
  // What has been done to it. rev counts the blows; made and farMade say which of them the two pictures show already.
  struct Run {
    int src, a, n;
  };
  struct Old {
    GpuMesh mesh, glass;
    float until;
  };
  std::vector<Run> bits;       // where the solids of its wrecked houses are
  std::map<int, Solid> whole;  // and what those were before
  std::set<int> felled;        // which of them lie flat
  struct LostRail {
    float height;
    std::set<int> houses;  // neighbouring collapses can cover the same point
  };
  std::map<std::pair<int, int>, LostRail> lostRails;  // local rail, point on it
  std::vector<Old> old;        // how it looked before a blow, for the replay
  int rev = 0, made = 0, farMade = 0, got = 0, gotFar = 0;
  std::atomic<int> redo{0};  // 1: a worker is at it, 2: done
  bool redoNear = false, obsolete = false;  // obsolete: an outstanding remake predates a load or new game
  float since = -9, due = -9;  // since: the first blow the near picture does not show; due: not to be shown before
  Cooked cf;
  Rind skin, skinN;
  StreetBed bed;
  std::vector<Kit::Part> parts;
  std::vector<Doom> doom;  // at most one: the house that is coming down
  std::vector<Slab> slabs;
  std::vector<Light> lightsN;
  std::vector<Emitter> emitN;
  // Megabytes go to the GPU a portion a picture. coming: its solids are in the world, its near look is still on the way, so the far one stays. The other three are the
  // look after a blow, sent ahead of the moment at which it is shown. sent: bytes of mesh, glass and far; laid: how many of its slabs are there.
  bool coming = false;
  GpuMesh meshN, glassN, farN;
  size_t sent[3] = {}, laid = 0;
  bool there[3] = {};
  // Rays, lamps and people already know of the blow, and the workers may go on with the next one. What will be seen of it is here until the last of it has gone out.
  bool showing = false, showNear = false;
  float struck = -9;  // when that blow fell, for the replay
  Cooked showM, showG, showF;
  void unsent() {
    for (int k = 0; k < 3; k++) sent[k] = 0, there[k] = false;
    laid = 0;
  }
  float dist(vec3 p) const {
    float dx = std::max({x0 - p.x, 0.f, p.x - x1}), dz = std::max({z0 - p.z, 0.f, p.z - z1});
    return sqrtf(dx * dx + dz * dz);
  }
};
// Hands out runs of consecutive slots, so indices into the shared arrays stay valid while a tile is loaded.
struct Slots {
  std::vector<std::pair<int, int>> gap;
  int top = 0;
  int take(int n) {
    if (n <= 0) return 0;
    for (auto &g : gap)
      if (g.second >= n) {
        int a = g.first;
        g.first += n;
        g.second -= n;
        return a;
      }
    int a = top;
    top += n;
    return a;
  }
  void give(int a, int n) {
    if (n <= 0) return;
    gap.push_back({a, n});
    std::sort(gap.begin(), gap.end());
    std::vector<std::pair<int, int>> o;
    for (auto &g : gap) {
      if (!g.second) continue;
      if (!o.empty() && o.back().first + o.back().second == g.first)
        o.back().second += g.second;
      else
        o.push_back(g);
    }
    if (!o.empty() && o.back().first + o.back().second == top) {
      top = o.back().first;
      o.pop_back();
    }
    gap.swap(o);
  }
};

// Street lamps go out for a while where a signal box has been torn off its cables. Kept by time, so a replay sees the same.
struct Outage {
  vec3 p;
  float r, t0, t1;
};
static std::vector<Outage> gOutages;
static bool lampOut(vec3 p) {
  for (const Outage &o : gOutages) {
    if (gTime < o.t0 || gTime > o.t1 || fabsf(p.x - o.p.x) > o.r || fabsf(p.z - o.p.z) > o.r) continue;
    const float in = gTime - o.t0, left = o.t1 - gTime, k = sinf(gTime * 41 + p.x) + sinf(gTime * 67 + p.z);  // it flickers, dies, and comes back the same way
    if (in < 1.1f ? k > .5f - in * 1.6f : left < 1.6f ? k > 1.4f - left : true) return true;
  }
  return false;
}
