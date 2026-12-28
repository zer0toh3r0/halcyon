// ============================================================================
//  5. THE WORLD
//     The city is cut into tiles. Worker threads build a tile's mesh, solids,
//     grindable edges and props with a Kit; the World keeps the tiles around
//     the player loaded and answers every question about the ground and walls.
// ============================================================================

enum Surf { SF_ASPHALT, SF_CONCRETE, SF_WOOD, SF_METAL, SF_BRICK, SF_GRASS, SF_DIRT, SF_WATER };
enum SolidType { SOL_BOX, SOL_WEDGE, SOL_QUARTER, SOL_CYL, SOL_POLY };
// Quay 87 deck register. The tile workers only need the permanent moorings.
struct JetStand {vec3 pos; float yaw; int kind;};
static JetStand jetBerth(int i){
  return i<4 ? JetStand{{-735.5f+24*i,15,955},2.76f,i&1}
             : JetStand{{-732.5f+23*(i-4),15,986},-2.7f,i&1};
}
static int jetAway=-1;
enum StreetFixture { ST_NONE,ST_QUAY,ST_SIGNAL,ST_CARGO,ST_MARKET,ST_COLUMN,ST_POST,ST_PLANTER,ST_DOME };
struct FixtureScar {
  vec3 p;
  int kind;
  float wear=0;
  bool match(vec3 at,int k)const{return k==kind && len2(p-at)<.00001f;}
};
struct Solid {
  SolidType t;
  float cx, cz, hx, hz, cs, sn, y0, ya, yb, R;
  int surf;
  bool thin;
  signed char berth=-1;  // dynamic carrier airframes use the existing deck collision grid
  bool vacant() const { return berth>=0 && berth==jetAway; }
  int prop = -1, np = 0;
  vec2 pt[6];  // wedge/quarter rise along local +x from ya to yb. poly: convex outline pt[0..np) around (cx, cz), wound so the inside is on the left of each
               // edge in (x, z). prop: index into World::prop, or -1
  int tile = -1, src = -1;
  float G = 0, F = 0;  // tile: whose it is. src: a piece of a wrecked house, counted as Breach::src. G: top of the lowest storey, F: height of the others, both 0
                       // when nobody said; G below 0: this one does not give way
  vec3 streetKey{};
  int streetKind=ST_NONE;
  float edge(float u, float v,
             vec2 *n = nullptr) const {  // poly only: signed distance to the outline, negative inside, and the outward normal of the nearest side
    float d = -1e9f;
    for (int i = 0; i < np; i++) {
      vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), o{e.y, -e.x};
      float q = (u - a.x) * o.x + (v - a.y) * o.y;
      if (q > d) {
        d = q;
        if (n) *n = o;
      }
    }
    return d;
  }
  bool local(float x, float z, float &u, float &v, float pad = 0) const {
    float dx = x - cx, dz = z - cz;
    if (t == SOL_POLY) {
      u = dx;
      v = dz;
      return fabsf(dx) <= hx + pad && fabsf(dz) <= hz + pad && edge(u, v) <= pad;
    }
    u = dx * cs + dz * sn;
    v = -dx * sn + dz * cs;
    if (t == SOL_CYL) return u * u + v * v <= (hx + pad) * (hx + pad);
    return fabsf(u) <= hx + pad && fabsf(v) <= hz + pad;
  }
  float top(float u, float *slope = nullptr) const {
    if (t == SOL_BOX || t == SOL_CYL || t == SOL_POLY) {
      if (slope) *slope = 0;
      return yb;
    }
    float s = clampf(u + hx, 0, 2 * hx), H = yb - ya;
    if (t == SOL_WEDGE) {
      if (slope) *slope = H / (2 * hx);
      return ya + H * s / (2 * hx);
    }
    float q = sqrtf(std::max(R * R - s * s, 1e-4f));
    if (slope) *slope = s / q;
    return ya + R - q;
  }
  vec2 reach() const {
    return t == SOL_CYL ? vec2{hx, hx} : t == SOL_POLY ? vec2{hx, hz} : vec2{fabsf(cs) * hx + fabsf(sn) * hz, fabsf(sn) * hx + fabsf(cs) * hz};
  }  // half extents on the map
  // Pushes a circle at (x, z) out of the footprint. Returns false when it does not touch.
  bool push(float x, float z, float r, vec2 &w) const {
    float u, v;
    if (!local(x, z, u, v, r)) return false;
    vec2 p{0, 0};
    if (t == SOL_POLY) {
      vec2 n;
      float d = edge(u, v, &n);
      w = n * (r - d);
      return true;
    }
    if (t == SOL_CYL) {
      float l = sqrtf(u * u + v * v);
      if (l < 1e-4f)
        p = {r + hx, 0};
      else {
        float k = (hx + r - l) / l;
        p = {u * k, v * k};
      }
    } else {
      float cu = clampf(u, -hx, hx), cv = clampf(v, -hz, hz), du = u - cu, dv = v - cv, l = sqrtf(du * du + dv * dv);
      if (l > 1e-5f) {
        if (l >= r) return false;
        float k = (r - l) / l;
        p = {du * k, dv * k};
      } else {
        float px = hx - fabsf(u), pz = hz - fabsf(v);
        if (t != SOL_BOX) px = u > 0 ? px : 1e9f;
        if (px < pz)
          p = {sgn(u) * (px + r), 0};
        else
          p = {0, sgn(v) * (pz + r)};
      }  // centre is inside: leave through the nearest face
    }
    w = {p.x * cs - p.y * sn, p.x * sn + p.y * cs};
    return true;
  }
  // Entry distance of a ray, or best when it misses.
  float hit(vec3 o, vec3 d, float best) const {
    float ox = o.x - cx, oz = o.z - cz, t0 = 0, t1 = best;
    auto slab = [&](float p, float q, float a, float b) {
      if (fabsf(q) < 1e-6f) {
        if (p < a || p > b) t1 = -1;
        return;
      }
      float x = (a - p) / q, y = (b - p) / q;
      if (x > y) std::swap(x, y);
      t0 = std::max(t0, x);
      t1 = std::min(t1, y);
    };
    slab(o.y, d.y, y0, std::max(ya, yb));
    if (t == SOL_POLY) {
      for (int i = 0; i < np && t0 <= t1; i++) {
        vec2 a = pt[i], e = norm(pt[(i + 1) % np] - a), n{e.y, -e.x};
        float p = (ox - a.x) * n.x + (oz - a.y) * n.y, q = d.x * n.x + d.z * n.y;
        if (fabsf(q) < 1e-7f) {
          if (p > 0) return best;
        } else if (q < 0)
          t0 = std::max(t0, -p / q);
        else
          t1 = std::min(t1, -p / q);
      }
      return t0 <= t1 && t0 < best ? t0 : best;
    }
    float u = ox * cs + oz * sn, v = -ox * sn + oz * cs, du = d.x * cs + d.z * sn, dv = -d.x * sn + d.z * cs, h = t == SOL_CYL ? hx : hz;
    slab(u, du, -hx, hx);
    slab(v, dv, -h, h);
    if (t0 > t1 || t0 >= best) return best;
    if (t == SOL_WEDGE || t == SOL_QUARTER) {
      for (int i = 0; i <= 12; i++) {
        float q = lerpM(t0, t1, i / 12.f);
        if (o.y + d.y * q < top(u + du * q) - .02f) return std::min(best, q);
      }
      return best;
    }
    return t0;
  }
};
struct Rail {
  std::vector<vec3> p;
  std::vector<float> d;
  bool closed = false;
  int surf = SF_METAL;
  const char *name = nullptr;
  float total = 0;
  int side = 0;
  float in = .3f;  // side: which side (+1 right of p0->p1) has a top surface; in: how far onto it the edge still catches a board
  void finish() {
    if (closed) p.push_back(p[0]);
    d.assign(p.size(), 0);
    for (size_t i = 1; i < p.size(); i++) d[i] = d[i - 1] + len(p[i] - p[i - 1]);
    total = d.back();
  }
  vec3 at(float s, vec3 *dir = nullptr) const {
    if (closed) {
      s = fmodf(s, total);
      if (s < 0) s += total;
    } else
      s = clampf(s, 0, total);
    size_t i = 1;
    while (i + 1 < p.size() && d[i] < s) i++;
    vec3 v = p[i] - p[i - 1];
    float L = d[i] - d[i - 1];
    if (dir) *dir = norm(v);
    return p[i - 1] + v * (L > 0 ? (s - d[i - 1]) / L : 0);
  }
};
struct Ground {
  float y;
  vec3 n;
  int surf;
  int id;
};  // id: solid index, or -1 for the land itself
struct Emitter {
  int kind;
  vec3 p;
};  // 0 hydrant, 1 fountain, 2 steam, 3 food cart smoke, 4 plain fountain plume, 5 lantern, 6 street lamp bulb
struct Shop {
  const char *name, *sub;
  unsigned bg, fg, trim;
  const char *font;
  int awning;
  const char *neon;
  unsigned neonCol;
};

// Street furniture that repeats is drawn as instances and can be knocked flying. The prototypes are built at the origin, facing +x, once at start-up.
enum PropKind {
  PR_LAMP,
  PR_SIGNAL,
  PR_HYDRANT,
  PR_MAILBOX,
  PR_NEWSBOX,
  PR_TRASH,
  PR_PHONE,
  PR_METER,
  PR_CONE,
  PR_SAWHORSE,
  PR_BENCH,
  PR_TREE_A,
  PR_TREE_B,
  PR_TREE_C,
  PR_SHELTER,
  PR_DUMPSTER,
  PR_JERSEY,
  PR_BIKERACK,
  PR_HOTDOG,
  PR_AFRAME,
  PR_GARBAGE,
  PR_SIGNPOST,
  PR_SIGNAL_B,
  PR_SIGPOLE,
  PR_NEWS2,
  PR_NEWS3,
  PR_NEWS4,
  PR_SHED,
  PR_NEWSSTAND,
  PR_CART,
  PR_PLANTER,
  PR_TOLLARM,
  PR_COUNT
};
struct Prop {
  int kind;
  vec3 p;
  float yaw;
  bool broken = false;
  float brokenAt = 0;
  int sol0 = 0, nsol = 0, rail0 = 0, nrail = 0;
};
struct PropDef {
  const char *name;
  float mass, r, h;
  bool solid;
};  // mass in kg; 0 = will not move. r, h: rough radius and height
static const PropDef PROPS[PR_COUNT] = {{"LAMP POST", 90, .12f, 7.2f, true}, {"SIGNAL", 120, .14f, 5, true},     {"HYDRANT", 80, .2f, .8f, true},
                                        {"MAILBOX", 70, .3f, 1.3f, true},    {"NEWS BOX", 28, .28f, 1.1f, true}, {"TRASH CAN", 18, .33f, .95f, true},
                                        {"PAY PHONE", 60, .4f, 2.1f, true},  {"METER", 14, .08f, 1.4f, true},    {"CONE", 3, .18f, .7f, true},
                                        {"BARRICADE", 12, .6f, 1.1f, true},  {"BENCH", 55, .9f, .9f, true},      {"TREE", 0, .2f, 7, true},
                                        {"TREE", 0, .2f, 7, true},           {"TREE", 0, .2f, 7, true},          {"BUS SHELTER", 0, 1.8f, 2.6f, true},
                                        {"DUMPSTER", 400, 1.2f, 1.4f, true}, {"BARRIER", 0, 2, .85f, true},      {"BIKE RACK", 40, 1, .9f, true},
                                        {"FOOD CART", 180, 1, 2.2f, true},   {"SIGN BOARD", 9, .4f, 1, true},    {"GARBAGE", 20, .6f, .6f, false},
                                        {"SIGN POST", 16, .06f, 2.6f, true}, {"SIGNAL", 120, .14f, 5, true},     {"SIGNAL", 70, .1f, 3.6f, true},
                                        {"NEWS BOX", 28, .28f, 1.1f, true},  {"NEWS BOX", 28, .28f, 1.1f, true}, {"NEWS BOX", 28, .28f, 1.1f, true},
                                        {"SCAFFOLD", 160, 1.6f, 3.5f, true}, {"NEWSSTAND", 0, 2, 2.6f, true},    {"FOOD CART", 260, 1.2f, 2.3f, true},
                                        {"PLANTER", 90, .5f, 1.1f, true},    {"TOLL ARM", 9, 1.6f, 1.2f, true}};

// Fixed parking spaces borrow the traffic meshes. Tile workers only record their placement.
struct LotCar {
  vec3 p;
  float yaw;
  unsigned tint;
  bool van;
  inline static GpuMesh distant[2];
  static void init();
  void draw(vec3 eye, float zoom) const;
  void cast() const;  // its shadow
};
// Halcyon. Fixed palettes keep signs, light pools and distant LODs in register.
static constexpr unsigned ND_INK[] = {0x13edff,0xff2074,0xa460ff,0xff6935,0x268bff,0x00ffbb,0xff36ca,0xffbf22};
static unsigned ndColour(unsigned code) { return ND_INK[code & 7]; }
static unsigned ndDrive(int k) {
  static constexpr unsigned lamp[]={0xffae19,0x459cff,0x29ffe1,0x14efff,0xff1868,0xaa54ff,0xe741ff,0x3086ff,0xf78229,0xff9d20,
                                    0x24e6ff,0x9fff24,0xfb3d9b,0x09ffd0,0x488bff,0x9c6aff,0x1afaff,0xcd6bff,0xff7632,0xa2ff11};
  return lamp[unsigned(k)%20];
}
// The Archive Line. World ids persist in the save, never in the map.
static constexpr int transitHome = 1;
static vec3 transitPoint() { return {-1086.f, CURB, 17.f}; }
static const char *transitCity() { return transitHome ? "HALCYON  /  2087" : "THE ARCHIVE  /  2002"; }
static const char *transitLabel() { return transitHome ? "ARCHIVE LINE  /  THE ARCHIVE" : "ARCHIVE LINE  /  HALCYON"; }
static bool transitReboot = false;
static float transitFade = 0, transitArrival = 0;

// The Halcyon activity registry. All measurements in metres.
struct HalActivity {
  enum Surface { Road, Paving, Platform, Ramp, Water };
  const char *name;
  vec3 p;
  float yaw;
  Surface surface;
  float clearance;
};
static const HalActivity
    HX_Turf1{"Turf1", {-453, 0.14f, 634}, PI / 2, HalActivity::Paving, 5},
    HX_Turf2{"Turf2", {355, 0.14f, -17}, PI / 2, HalActivity::Paving, 5},
    HX_Turf3{"Turf3", {-453, 0.14f, 201}, PI / 2, HalActivity::Paving, 5},
    HX_Turf4{"Turf4", {725, 0.14f, -225}, PI / 2, HalActivity::Paving, 5},
    HX_Turf5{"Turf5", {1145, 0.14f, -661}, PI / 2, HalActivity::Paving, 5},
    HX_Turf6{"Turf6", {1145, 0.14f, 108}, PI / 2, HalActivity::Paving, 5},
    HX_Turf7{"Turf7", {-1035, 0.14f, -17}, PI / 2, HalActivity::Paving, 5},
    HX_Turf8{"Turf8", {1320, 0.14f, 634}, PI / 2, HalActivity::Paving, 5},
    HX_Turf9{"Turf9", {144, 0.14f, 301}, PI / 2, HalActivity::Paving, 5},
    HX_Turf10{"Turf10", {144, 0.14f, -748}, PI / 2, HalActivity::Paving, 5},
    HX_Turf11{"Turf11", {-1505, 0.14f, -17}, PI / 2, HalActivity::Paving, 5},
    HX_Turf12{"Turf12", {-346, 0.14f, -346}, PI / 2, HalActivity::Paving, 5},
    HX_Host1{"Host1", {51, 0.14f, 300}, PI / 2, HalActivity::Paving, 4},
    HX_Host2{"Host2", {-523, 0.14f, 223}, -PI / 2, HalActivity::Paving, 4},
    HX_Host3{"Host3", {1075, 0.14f, -639}, -PI / 2, HalActivity::Paving, 4},
    HX_Host4{"Host4", {-416, 0.14f, -324}, -PI / 2, HalActivity::Paving, 4},
    HX_Host5{"Host5", {655, 0.14f, -203}, -PI / 2, HalActivity::Paving, 4},
    HX_Host6{"Host6", {-819, 0.14f, 17}, -PI / 2, HalActivity::Paving, 4},
    HX_Host7{"Host7", {-1575, 0.14f, 177}, PI, HalActivity::Paving, 4},
    HX_Host8{"Host8", {74, 0.14f, -726}, -PI / 2, HalActivity::Paving, 4},
    HX_Host9{"Host9", {285, 0.14f, 17}, -PI / 2, HalActivity::Paving, 4},
    HX_Host10{"Host10", {1075, 0.14f, 130}, -PI / 2, HalActivity::Paving, 4},
    HX_Host11{"Host11", {-600, 0.14f, 835}, PI / 2, HalActivity::Paving, 4},
    HX_Host12{"Host12", {1250, 0.14f, 656}, -PI / 2, HalActivity::Paving, 4},
    HX_Hospital1{"Hospital1", {74, 0.14f, -748}, PI / 2, HalActivity::Paving, 2},
    HX_Hospital2{"Hospital2", {1075, 0.14f, -661}, PI / 2, HalActivity::Paving, 2},
    HX_Hospital3{"Hospital3", {-523, 0.14f, 634}, PI / 2, HalActivity::Paving, 2},
    HX_Hospital4{"Hospital4", {-1575, 0.14f, -17}, PI / 2, HalActivity::Paving, 2},
    HX_Station1{"Station1", {285, 0.14f, -17}, PI / 2, HalActivity::Paving, 2},
    HX_Station2{"Station2", {159, 0.14f, 323}, PI / 2, HalActivity::Paving, 2},
    HX_Station3{"Station3", {1075, 0.14f, 108}, PI / 2, HalActivity::Paving, 2},
    HX_Station4{"Station4", {-1575, 0.14f, 17}, -PI / 2, HalActivity::Paving, 2},
    HX_Market{"Market", {-25, 0.14f, 253}, 0, HalActivity::Paving, 2},
    HX_Wreckers{"Wreckers", {47, 0.14f, 291}, PI / 2, HalActivity::Paving, 2},
    HX_Surplus{"Surplus", {45, 0.14f, 257}, 0, HalActivity::Paving, 2},
    HX_Safe{"Safe", {77, 0.14f, 300}, PI / 2, HalActivity::Paving, 2},
    HX_Wanted{"Wanted", {-1643, 0.14f, 240}, 0, HalActivity::Paving, 2},
    HX_Motors{"Motors", {-449, 0.14f, 223}, -PI / 2, HalActivity::Paving, 2},
    HX_Garage{"Garage", {88, 0, 307}, 0, HalActivity::Road, 9},
    HX_Paint1{"Paint1", {-531, 0.14f, 230}, -PI / 2, HalActivity::Paving, 6},
    HX_Paint2{"Paint2", {1170, 0.14f, -632}, -PI / 2, HalActivity::Paving, 6},
    HX_Paint3{"Paint3", {-1584, 0.14f, 24}, -PI / 2, HalActivity::Paving, 6},
    HX_Pickup1{"Pickup1", {39, 0.14f, 246}, 0, HalActivity::Paving, 2},
    HX_Pickup2{"Pickup2", {-475, 0.14f, 288}, 0, HalActivity::Paving, 2},
    HX_Pickup3{"Pickup3", {-179, 0.14f, 130}, 0, HalActivity::Paving, 2},
    HX_Pickup4{"Pickup4", {62, 0.14f, 300}, 0, HalActivity::Paving, 2},
    HX_Pickup5{"Pickup5", {-342, 0.14f, 201}, 0, HalActivity::Paving, 2},
    HX_Pickup6{"Pickup6", {-523, 0.14f, 656}, 0, HalActivity::Paving, 2},
    HX_Pickup7{"Pickup7", {-585, 0.14f, 634}, 0, HalActivity::Paving, 2},
    HX_Pickup8{"Pickup8", {-1646, 0.14f, 259}, 0, HalActivity::Paving, 2},
    HX_Pickup9{"Pickup9", {-1599, 0.14f, 279}, 0, HalActivity::Paving, 2},
    HX_Pickup10{"Pickup10", {-1407, 0.14f, -225}, 0, HalActivity::Paving, 2},
    HX_Pickup11{"Pickup11", {-1665, 0.14f, 17}, 0, HalActivity::Paving, 2},
    HX_Pickup12{"Pickup12", {-1665, 0.14f, 108}, 0, HalActivity::Paving, 2},
    HX_Pickup13{"Pickup13", {-1405, 0.14f, 223}, 0, HalActivity::Paving, 2},
    HX_Pickup14{"Pickup14", {-1500, 0.14f, -121}, 0, HalActivity::Paving, 2},
    HX_Pickup15{"Pickup15", {-1405, 0.14f, -99}, 0, HalActivity::Paving, 2},
    HX_Pickup16{"Pickup16", {182, 0.14f, -726}, 0, HalActivity::Paving, 2},
    HX_Pickup17{"Pickup17", {280, 0.14f, -639}, 0, HalActivity::Paving, 2},
    HX_Pickup18{"Pickup18", {141, 0.14f, -851}, 0, HalActivity::Paving, 2},
    HX_Pickup19{"Pickup19", {286, 0.14f, 384}, 0, HalActivity::Paving, 2},
    HX_Pickup20{"Pickup20", {70, 0.14f, 130}, 0, HalActivity::Paving, 2},
    HX_Pickup21{"Pickup21", {-101, 0.14f, -225}, 0, HalActivity::Paving, 2},
    HX_Pickup22{"Pickup22", {1011, 0.14f, 301}, 0, HalActivity::Paving, 2},
    HX_Pickup23{"Pickup23", {1245, 0.14f, -17}, 0, HalActivity::Paving, 2},
    HX_Pickup24{"Pickup24", {1245, 0.14f, 634}, 0, HalActivity::Paving, 2},
    HX_Pickup25{"Pickup25", {1490, 0.14f, -851}, 0, HalActivity::Paving, 2},
    HX_Pickup26{"Pickup26", {-1088, 0.14f, -17}, 0, HalActivity::Paving, 2},
    HX_Pickup27{"Pickup27", {357, 0.14f, 108}, 0, HalActivity::Paving, 2},
    HX_Cache1{"Cache1", {-1666, 0.14f, 384}, 0, HalActivity::Paving, 2},
    HX_Cache2{"Cache2", {-1410, 0.14f, -324}, 0, HalActivity::Paving, 2},
    HX_Tape1{"Tape1", {14, 0.14f, 266}, 0, HalActivity::Paving, 2},
    HX_Tape2{"Tape2", {-40, 0.14f, 293}, 0, HalActivity::Paving, 2},
    HX_Tape3{"Tape3", {-516, 0.14f, 683}, 0, HalActivity::Paving, 2},
    HX_Tape4{"Tape4", {-573, 0.14f, 695}, 0, HalActivity::Paving, 2},
    HX_Tape5{"Tape5", {-572, 0.14f, 301}, 0, HalActivity::Paving, 2},
    HX_Tape6{"Tape6", {-519, 0.14f, 384}, 0, HalActivity::Paving, 2},
    HX_Tape7{"Tape7", {-589, 0.14f, 532}, 0, HalActivity::Paving, 2},
    HX_Tape8{"Tape8", {-409, 0.14f, 634}, 0, HalActivity::Paving, 2},
    HX_Tape9{"Tape9", {-340, 0.14f, 724}, 0, HalActivity::Paving, 2},
    HX_Tape10{"Tape10", {-336, 0.14f, 835}, 0, HalActivity::Paving, 2},
    HX_Tape11{"Tape11", {-654, 0.14f, 724}, 0, HalActivity::Paving, 2},
    HX_Tape12{"Tape12", {-751, 0.14f, 656}, 0, HalActivity::Paving, 2},
    HX_Tape13{"Tape13", {-741, 0.14f, 201}, 0, HalActivity::Paving, 2},
    HX_Tape14{"Tape14", {-580, 0.14f, 17}, 0, HalActivity::Paving, 2},
    HX_Tape15{"Tape15", {-519, 0.14f, -121}, 0, HalActivity::Paving, 2},
    HX_Tape16{"Tape16", {-419, 0.14f, -346}, 0, HalActivity::Paving, 2},
    HX_Tape17{"Tape17", {-335, 0.14f, -417}, 0, HalActivity::Paving, 2},
    HX_Tape18{"Tape18", {-519, 0.14f, -548}, 0, HalActivity::Paving, 2},
    HX_Tape19{"Tape19", {-651, 0.14f, -639}, 0, HalActivity::Paving, 2},
    HX_Tape20{"Tape20", {-351, 0.14f, -748}, 0, HalActivity::Paving, 2},
    HX_Tape21{"Tape21", {-737, 0.14f, -851}, 0, HalActivity::Paving, 2},
    HX_Tape22{"Tape22", {-106, 0.14f, -970}, 0, HalActivity::Paving, 2},
    HX_Tape23{"Tape23", {-169, 0.14f, -417}, 0, HalActivity::Paving, 2},
    HX_Tape24{"Tape24", {143, 0.14f, -639}, 0, HalActivity::Paving, 2},
    HX_Tape25{"Tape25", {62, 0.14f, -548}, 0, HalActivity::Paving, 2},
    HX_Tape26{"Tape26", {187, 0.14f, -851}, 0, HalActivity::Paving, 2},
    HX_Tape27{"Tape27", {249, 0.14f, -970}, 0, HalActivity::Paving, 2},
    HX_Tape28{"Tape28", {363, 0.14f, -726}, 0, HalActivity::Paving, 2},
    HX_Tape29{"Tape29", {417, 0.14f, -548}, 0, HalActivity::Paving, 2},
    HX_Tape30{"Tape30", {544, 0.14f, -324}, 0, HalActivity::Paving, 2},
    HX_Tape31{"Tape31", {259, 0.14f, -203}, 0, HalActivity::Paving, 2},
    HX_Tape32{"Tape32", {361, 0.14f, -99}, 0, HalActivity::Paving, 2},
    HX_Tape33{"Tape33", {498, 0.14f, -17}, 0, HalActivity::Paving, 2},
    HX_Tape34{"Tape34", {620, 0.14f, 108}, 0, HalActivity::Paving, 2},
    HX_Tape35{"Tape35", {660, 0.14f, 223}, 0, HalActivity::Paving, 2},
    HX_Tape36{"Tape36", {531, 0.14f, 384}, 0, HalActivity::Paving, 2},
    HX_Tape37{"Tape37", {427, 0.14f, 532}, 0, HalActivity::Paving, 2},
    HX_Tape38{"Tape38", {281, 0.14f, 724}, 0, HalActivity::Paving, 2},
    HX_Tape39{"Tape39", {162, 0.14f, 835}, 0, HalActivity::Paving, 2},
    HX_Tape40{"Tape40", {-169, 0.14f, 634}, 0, HalActivity::Paving, 2},
    HX_Tape41{"Tape41", {-104, 0.14f, 223}, 0, HalActivity::Paving, 2},
    HX_Tape42{"Tape42", {731, 0.14f, 384}, 0, HalActivity::Paving, 2},
    HX_Tape43{"Tape43", {819, 0.14f, -203}, 0, HalActivity::Paving, 2},
    HX_Tape44{"Tape44", {1007, 0.14f, -99}, 0, HalActivity::Paving, 2},
    HX_Tape45{"Tape45", {938, 0.14f, -417}, 0, HalActivity::Paving, 2},
    HX_Tape46{"Tape46", {890, 0.14f, -609}, 0, HalActivity::Paving, 2},
    HX_Tape47{"Tape47", {1071, 0.14f, -970}, 0, HalActivity::Paving, 2},
    HX_Tape48{"Tape48", {1317, 0.14f, -851}, 0, HalActivity::Paving, 2},
    HX_Tape49{"Tape49", {1425, 0.14f, -639}, 0, HalActivity::Paving, 2},
    HX_Tape50{"Tape50", {1503, 0.14f, -417}, 0, HalActivity::Paving, 2},
    HX_Tape51{"Tape51", {1576, 0.14f, -17}, 0, HalActivity::Paving, 2},
    HX_Tape52{"Tape52", {1246, 0.14f, 130}, 0, HalActivity::Paving, 2},
    HX_Tape53{"Tape53", {1499, 0.14f, 301}, 0, HalActivity::Paving, 2},
    HX_Tape54{"Tape54", {1150, 0.14f, 532}, 0, HalActivity::Paving, 2},
    HX_Tape55{"Tape55", {1340, 0.14f, 656}, 0, HalActivity::Paving, 2},
    HX_Tape56{"Tape56", {923, 0.14f, 835}, 0, HalActivity::Paving, 2},
    HX_Tape57{"Tape57", {-1052, 0.14f, 130}, 0, HalActivity::Paving, 2},
    HX_Tape58{"Tape58", {-1415, 0.14f, 108}, 0, HalActivity::Paving, 2},
    HX_Tape59{"Tape59", {-1620, 0.14f, 259}, 0, HalActivity::Paving, 2},
    HX_Tape60{"Tape60", {-1588, 0.14f, 384}, 0, HalActivity::Paving, 2},
    HX_BikeStart{"BikeStart", {-807, 0.14f, 34}, PI, HalActivity::Paving, 6},
    HX_BikeCue{"BikeCue", {-832, 1.8f, 34}, PI, HalActivity::Platform, 2},
    HX_BikeLand{"BikeLand", {-909, 2.1f, 34}, PI, HalActivity::Platform, 2},
    HX_BikeLip{"BikeLip", {-878, 6.54f, 34}, PI, HalActivity::Platform, 3},
    HX_DeckLip{"DeckLip", {-780, 19, 970}, PI, HalActivity::Platform, 3},
    HX_Cliff{"Cliff", {-1540, 4, 447}, PI / 2, HalActivity::Platform, 3},
    HX_Launch0{"Launch0", {-433, 0.14f, 724}, 0, HalActivity::Ramp, 8},
    HX_Lip0{"Lip0", {-427.5f, 2.44f, 724}, 0, HalActivity::Platform, 3},
    HX_Launch1{"Launch1", {160, 0.14f, 724}, 0, HalActivity::Ramp, 8},
    HX_Lip1{"Lip1", {165.5f, 2.44f, 724}, 0, HalActivity::Platform, 3},
    HX_Launch2{"Launch2", {511, 0.14f, 724}, 0, HalActivity::Ramp, 8},
    HX_Lip2{"Lip2", {516.5f, 2.44f, 724}, 0, HalActivity::Platform, 3},
    HX_Launch3{"Launch3", {918, 0.14f, 724}, 0, HalActivity::Ramp, 8},
    HX_Lip3{"Lip3", {923.5f, 2.44f, 724}, 0, HalActivity::Platform, 3},
    HX_Launch4{"Launch4", {1350, 0.14f, 724}, 0, HalActivity::Ramp, 8},
    HX_Lip4{"Lip4", {1355.5f, 2.44f, 724}, 0, HalActivity::Platform, 3},
    HX_Launch5{"Launch5", {-433, 0.14f, -548}, 0, HalActivity::Ramp, 8},
    HX_Lip5{"Lip5", {-427.5f, 2.44f, -548}, 0, HalActivity::Platform, 3},
    HX_Launch6{"Launch6", {160, 0.14f, -548}, 0, HalActivity::Ramp, 8},
    HX_Lip6{"Lip6", {165.5f, 2.44f, -548}, 0, HalActivity::Platform, 3},
    HX_Launch7{"Launch7", {511, 0.14f, -548}, 0, HalActivity::Ramp, 8},
    HX_Lip7{"Lip7", {516.5f, 2.44f, -548}, 0, HalActivity::Platform, 3},
    HX_Launch8{"Launch8", {918, 0.14f, -548}, 0, HalActivity::Ramp, 8},
    HX_Lip8{"Lip8", {923.5f, 2.44f, -548}, 0, HalActivity::Platform, 3},
    HX_Launch9{"Launch9", {1350, 0.14f, -548}, 0, HalActivity::Ramp, 8},
    HX_Lip9{"Lip9", {1355.5f, 2.44f, -548}, 0, HalActivity::Platform, 3},
    HX_Launch10{"Launch10", {-433, 0.14f, -970}, 0, HalActivity::Ramp, 8},
    HX_Lip10{"Lip10", {-427.5f, 2.44f, -970}, 0, HalActivity::Platform, 3},
    HX_Launch11{"Launch11", {160, 0.14f, -970}, 0, HalActivity::Ramp, 8},
    HX_Lip11{"Lip11", {165.5f, 2.44f, -970}, 0, HalActivity::Platform, 3},
    HX_Launch12{"Launch12", {511, 0.14f, -970}, 0, HalActivity::Ramp, 8},
    HX_Lip12{"Lip12", {516.5f, 2.44f, -970}, 0, HalActivity::Platform, 3},
    HX_Launch13{"Launch13", {918, 0.14f, -970}, 0, HalActivity::Ramp, 8},
    HX_Lip13{"Lip13", {923.5f, 2.44f, -970}, 0, HalActivity::Platform, 3},
    HX_Launch14{"Launch14", {1350, 0.14f, -970}, 0, HalActivity::Ramp, 8},
    HX_Lip14{"Lip14", {1355.5f, 2.44f, -970}, 0, HalActivity::Platform, 3},
    HX_Funbox0{"Funbox0", {15, 0.92f, 288}, 0, HalActivity::Platform, 3},
    HX_Funbox1{"Funbox1", {-1609, 0.92f, 292}, 0, HalActivity::Platform, 3},
    HX_Block{"Block", {24, 0.14f, 278}, 0, HalActivity::Paving, 2},
    HX_BoardRetry{"BoardRetry", {5, 0.14f, 280}, 0, HalActivity::Paving, 2},
    HX_BlueRail{"BlueRail", {21, 0.14f, 282}, 0, HalActivity::Paving, 2},
    HX_Pound{"Pound", {-288, 0.14f, 238}, 0, HalActivity::Paving, 7},
    HX_Murray{"Murray", {-520, 0, 216}, 0, HalActivity::Road, 4},
    HX_GT{"GT", {1068, 0, -646}, 0, HalActivity::Road, 4},
    HX_Coins{"Coins", {-452, 0, 216}, 0, HalActivity::Road, 4},
    HX_Office{"Office", {1115, 0, -592}, -PI / 2, HalActivity::Road, 4},
    HX_Bingo{"Bingo", {154, 0, -733}, 0, HalActivity::Road, 4},
    HX_TeaCar{"TeaCar", {64, 0, -733}, 0, HalActivity::Road, 4},
    HX_Limo{"Limo", {487, 0.14f, 157}, PI / 2, HalActivity::Paving, 7},
    HX_Bus{"Bus", {-1580, 0.14f, 185}, PI, HalActivity::Paving, 8},
    HX_Derby{"Derby", {-1621, 0.14f, 158}, 0, HalActivity::Paving, 2},
    HX_Export{"Export", {-1634, 0.14f, 248}, 0, HalActivity::Paving, 8},
    HX_CoinVan{"CoinVan", {324, 0, 162}, -PI / 2, HalActivity::Road, 4},
    HX_BootCar{"BootCar", {464, 0, 134}, -PI / 2, HalActivity::Road, 4},
    HX_BootVan{"BootVan", {456, 0, 148}, -PI / 2, HalActivity::Road, 4},
    HX_Bridge{"Bridge", {-750, 0, -4}, PI, HalActivity::Road, 4},
    HX_Mainland{"Mainland", {-1322, 0, -4}, PI, HalActivity::Road, 4},
    HX_Tanker{"Tanker", {-981, 0, -3}, PI, HalActivity::Road, 4},
    HX_Turn{"Turn", {-1540, 0, 4}, PI / 2, HalActivity::Road, 4},
    HX_Water{"Water", {-1540, 0, 491}, PI / 2, HalActivity::Water, 2},
    HX_Blockade1{"Blockade1", {-863, 0, -9}, 1.2, HalActivity::Road, 4},
    HX_Blockade2{"Blockade2", {-866, 0, -3}, 1.9, HalActivity::Road, 4},
    HX_Blockade3{"Blockade3", {-1200, 0, 1}, 1.2, HalActivity::Road, 4},
    HX_Blockade4{"Blockade4", {-1204, 0, -9}, 1.9, HalActivity::Road, 4},
    HX_FilmCar{"FilmCar", {-629, 0, 820}, PI / 2, HalActivity::Road, 4},
    HX_FlightRamp{"FlightRamp", {-625, 14.7f, 943}, PI / 2, HalActivity::Platform, 3},
    HX_FlightTurn{"FlightTurn", {-625, 15, 970}, PI, HalActivity::Platform, 3},
    HX_FlightReset{"FlightReset", {-645, 15.3f, 970}, PI, HalActivity::Platform, 3},
    HX_Courier1{"Courier1", {-176, 0.14f, -324}, 0, HalActivity::Paving, 2},
    HX_Courier2{"Courier2", {146, 0.14f, -225}, 0, HalActivity::Paving, 2},
    HX_Courier3{"Courier3", {285, 0.14f, -99}, 0, HalActivity::Paving, 2},
    HX_Courier4{"Courier4", {543, 0.14f, -203}, 0, HalActivity::Paving, 2},
    HX_Courier5{"Courier5", {652, 0.14f, -324}, 0, HalActivity::Paving, 2},
    HX_Fleet1{"Fleet1", {-1605, 0.14f, 141}, PI / 2, HalActivity::Paving, 2},
    HX_Fleet2{"Fleet2", {-1621, 0.14f, 141}, PI / 2, HalActivity::Paving, 2},
    HX_Fleet3{"Fleet3", {-1637, 0.14f, 141}, PI / 2, HalActivity::Paving, 2},
    HX_Fleet4{"Fleet4", {-1605, 0.14f, 170}, -PI / 2, HalActivity::Paving, 2},
    HX_Fleet5{"Fleet5", {-1621, 0.14f, 170}, -PI / 2, HalActivity::Paving, 2},
    HX_Fleet6{"Fleet6", {-1645, 0.14f, 156}, PI, HalActivity::Paving, 2},
    HX_BikeGate1{"BikeGate1", {690, 0, -175}, PI / 2, HalActivity::Road, 4},
    HX_BikeGate2{"BikeGate2", {690, 0, -110}, 0, HalActivity::Road, 4},
    HX_BikeGate3{"BikeGate3", {690, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate4{"BikeGate4", {460, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate5{"BikeGate5", {320, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate6{"BikeGate6", {109, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate7{"BikeGate7", {-209, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate8{"BikeGate8", {-488, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate9{"BikeGate9", {-780, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate10{"BikeGate10", {-1020, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate11{"BikeGate11", {-1210, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate12{"BikeGate12", {-1370, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate13{"BikeGate13", {-1540, 0, 0}, 0, HalActivity::Road, 4},
    HX_BikeGate14{"BikeGate14", {-1540, 0, -110}, 0, HalActivity::Road, 4},
    HX_BikeGate15{"BikeGate15", {-1540, 0, -192}, 0, HalActivity::Road, 4},
    HX_CarGate1{"CarGate1", {1065, 0, 119}, PI, HalActivity::Road, 4},
    HX_CarGate2{"CarGate2", {860, 0, 119}, 0, HalActivity::Road, 4},
    HX_CarGate3{"CarGate3", {690, 0, 119}, 0, HalActivity::Road, 4},
    HX_CarGate4{"CarGate4", {579, 0, 119}, 0, HalActivity::Road, 4},
    HX_CarGate5{"CarGate5", {460, 0, 119}, 0, HalActivity::Road, 4},
    HX_CarGate6{"CarGate6", {320, 0, 119}, 0, HalActivity::Road, 4},
    HX_CarGate7{"CarGate7", {320, 0, 212}, 0, HalActivity::Road, 4},
    HX_CarGate8{"CarGate8", {320, 0, 312}, 0, HalActivity::Road, 4},
    HX_CarGate9{"CarGate9", {109, 0, 312}, 0, HalActivity::Road, 4},
    HX_CarGate10{"CarGate10", {-68, 0, 312}, 0, HalActivity::Road, 4},
    HX_CarGate11{"CarGate11", {-209, 0, 312}, 0, HalActivity::Road, 4},
    HX_CarGate12{"CarGate12", {-381, 0, 312}, 0, HalActivity::Road, 4},
    HX_CarGate13{"CarGate13", {-625, 0, 312}, 0, HalActivity::Road, 4},
    HX_CarGate14{"CarGate14", {-750, 0, 312}, 0, HalActivity::Road, 4},
    HX_Convoy1{"Convoy1", {324, 0, 119}, 0, HalActivity::Road, 4},
    HX_Convoy2{"Convoy2", {324, 0, 0}, 0, HalActivity::Road, 4},
    HX_Convoy3{"Convoy3", {324, 0, -214}, 0, HalActivity::Road, 4},
    HX_Convoy4{"Convoy4", {460, 0, -214}, 0, HalActivity::Road, 4},
    HX_Convoy5{"Convoy5", {460, 0, 0}, 0, HalActivity::Road, 4},
    HX_Convoy6{"Convoy6", {460, 0, 212}, 0, HalActivity::Road, 4},
    HX_Convoy7{"Convoy7", {320, 0, 212}, 0, HalActivity::Road, 4},
    HX_Race1_1{"Race1_1", {320, 0, 791}, -PI / 2, HalActivity::Road, 4},
    HX_Race1_2{"Race1_2", {320, 0, 521}, 0, HalActivity::Road, 4},
    HX_Race1_3{"Race1_3", {320, 0, 119}, 0, HalActivity::Road, 4},
    HX_Race1_4{"Race1_4", {320, 0, -214}, 0, HalActivity::Road, 4},
    HX_Race1_5{"Race1_5", {320, 0, -428}, 0, HalActivity::Road, 4},
    HX_Race2_1{"Race2_1", {690, 0, 180}, -PI / 2, HalActivity::Road, 4},
    HX_Race2_2{"Race2_2", {690, 0, -214}, 0, HalActivity::Road, 4},
    HX_Race2_3{"Race2_3", {690, 0, -537}, 0, HalActivity::Road, 4},
    HX_Race2_4{"Race2_4", {860, 0, -537}, 0, HalActivity::Road, 4},
    HX_Race2_5{"Race2_5", {860, 0, -214}, 0, HalActivity::Road, 4},
    HX_Race2_6{"Race2_6", {860, 0, 0}, 0, HalActivity::Road, 4},
    HX_Race2_7{"Race2_7", {860, 0, 212}, 0, HalActivity::Road, 4},
    HX_Race2_8{"Race2_8", {690, 0, 212}, 0, HalActivity::Road, 4},
    HX_Race3_1{"Race3_1", {-1370, 0, -271}, PI / 2, HalActivity::Road, 4},
    HX_Race3_2{"Race3_2", {-1370, 0, -110}, 0, HalActivity::Road, 4},
    HX_Race3_3{"Race3_3", {-1370, 0, 0}, 0, HalActivity::Road, 4},
    HX_Race3_4{"Race3_4", {-1370, 0, 312}, 0, HalActivity::Road, 4},
    HX_Race3_5{"Race3_5", {-1700, 0, 312}, 0, HalActivity::Road, 4},
    HX_Race3_6{"Race3_6", {-1700, 0, 0}, 0, HalActivity::Road, 4},
    HX_Race3_7{"Race3_7", {-1700, 0, -214}, 0, HalActivity::Road, 4},
    HX_Race4_1{"Race4_1", {1110, 0, -492}, PI / 2, HalActivity::Road, 4},
    HX_Race4_2{"Race4_2", {1110, 0, -214}, 0, HalActivity::Road, 4},
    HX_Race4_3{"Race4_3", {1110, 0, 0}, 0, HalActivity::Road, 4},
    HX_Race4_4{"Race4_4", {1110, 0, 119}, 0, HalActivity::Road, 4},
    HX_Race4_5{"Race4_5", {860, 0, 119}, 0, HalActivity::Road, 4},
    HX_Race4_6{"Race4_6", {860, 0, -110}, 0, HalActivity::Road, 4},
    HX_Race4_7{"Race4_7", {860, 0, -214}, 0, HalActivity::Road, 4},
    HX_Race4_8{"Race4_8", {1110, 0, -214}, 0, HalActivity::Road, 4},
    HX_Race4_9{"Race4_9", {1110, 0, 0}, 0, HalActivity::Road, 4},
    HX_Spot1{"Spot1", {-547, 0.14f, 685}, 0, HalActivity::Paving, 2},
    HX_Spot2{"Spot2", {902, 0.14f, -581}, 0, HalActivity::Paving, 2},
    HX_Spot3{"Spot3", {-1580, 0.14f, 281}, 0, HalActivity::Paving, 2},
    HX_Spot4{"Spot4", {940, 0.14f, -548}, 0, HalActivity::Paving, 2},
    HX_Spot5{"Spot5", {-474, 0.14f, 724}, 0, HalActivity::Paving, 2},
    HX_Spot6{"Spot6", {486, 0.14f, -970}, 0, HalActivity::Paving, 2},
    HX_Spot7{"Spot7", {1371, 0.14f, -548}, 0, HalActivity::Paving, 2},
    HX_Pit0{"Pit0", {-1666, 0.14f, -305}, 0, HalActivity::Paving, 2},
    HX_Pit1{"Pit1", {-1605, 0.14f, -305}, 0, HalActivity::Paving, 2},
    HX_Pit2{"Pit2", {-1540, 0, -305}, 0, HalActivity::Road, 4},
    HX_Pit3{"Pit3", {-1475, 0.14f, -305}, 0, HalActivity::Paving, 2},
    HX_Pit4{"Pit4", {-1402, 0.14f, -305}, 0, HalActivity::Paving, 2},
    HX_Pit5{"Pit5", {-1402, 0.14f, -271}, 0, HalActivity::Paving, 2},
    HX_Pit6{"Pit6", {-1471, 0.14f, -271}, 0, HalActivity::Paving, 2},
    HX_Pit7{"Pit7", {-1504, 0.14f, -271}, 0, HalActivity::Paving, 2},
    HX_Pit8{"Pit8", {-1504, 0.14f, -241}, 0, HalActivity::Paving, 2},
    HX_Pit9{"Pit9", {-1432, 0.14f, -241}, 0, HalActivity::Paving, 2},
    HX_Pit10{"Pit10", {-1432, 0.14f, -228}, 0, HalActivity::Paving, 2},
    HX_Pit11{"Pit11", {-1540, 0, -228}, 0, HalActivity::Road, 4},
    HX_Pit12{"Pit12", {-1610, 0.14f, -228}, 0, HalActivity::Paving, 2},
    HX_Pit13{"Pit13", {-1671, 0.14f, -228}, 0, HalActivity::Paving, 2},
    HX_Pit14{"Pit14", {-1671, 0.14f, -259}, 0, HalActivity::Paving, 2},
    HX_Pit15{"Pit15", {-1590, 0.14f, -259}, 0, HalActivity::Paving, 2},
    HX_Pit16{"Pit16", {-1590, 0.14f, -282}, 0, HalActivity::Paving, 2},
    HX_Pit17{"Pit17", {-1666, 0.14f, -282}, 0, HalActivity::Paving, 2};
static const HalActivity *const halActivitiesList[]={
    &HX_Turf1, &HX_Turf2, &HX_Turf3, &HX_Turf4, &HX_Turf5, &HX_Turf6, &HX_Turf7, &HX_Turf8, &HX_Turf9, &HX_Turf10, &HX_Turf11, &HX_Turf12, &HX_Host1, &HX_Host2, &HX_Host3, &HX_Host4, &HX_Host5, &HX_Host6, &HX_Host7, &HX_Host8, &HX_Host9, &HX_Host10, &HX_Host11, &HX_Host12, &HX_Hospital1, &HX_Hospital2, &HX_Hospital3, &HX_Hospital4, &HX_Station1, &HX_Station2, &HX_Station3, &HX_Station4, &HX_Market, &HX_Wreckers, &HX_Surplus, &HX_Safe, &HX_Wanted, &HX_Motors, &HX_Garage, &HX_Paint1, &HX_Paint2, &HX_Paint3, &HX_Pickup1, &HX_Pickup2, &HX_Pickup3, &HX_Pickup4, &HX_Pickup5, &HX_Pickup6, &HX_Pickup7, &HX_Pickup8, &HX_Pickup9, &HX_Pickup10, &HX_Pickup11, &HX_Pickup12, &HX_Pickup13, &HX_Pickup14, &HX_Pickup15, &HX_Pickup16, &HX_Pickup17, &HX_Pickup18, &HX_Pickup19, &HX_Pickup20, &HX_Pickup21, &HX_Pickup22, &HX_Pickup23, &HX_Pickup24, &HX_Pickup25, &HX_Pickup26, &HX_Pickup27, &HX_Cache1, &HX_Cache2, &HX_Tape1, &HX_Tape2, &HX_Tape3, &HX_Tape4, &HX_Tape5, &HX_Tape6, &HX_Tape7, &HX_Tape8, &HX_Tape9, &HX_Tape10, &HX_Tape11, &HX_Tape12, &HX_Tape13, &HX_Tape14, &HX_Tape15, &HX_Tape16, &HX_Tape17, &HX_Tape18, &HX_Tape19, &HX_Tape20, &HX_Tape21, &HX_Tape22, &HX_Tape23, &HX_Tape24, &HX_Tape25, &HX_Tape26, &HX_Tape27, &HX_Tape28, &HX_Tape29, &HX_Tape30, &HX_Tape31, &HX_Tape32, &HX_Tape33, &HX_Tape34, &HX_Tape35, &HX_Tape36, &HX_Tape37, &HX_Tape38, &HX_Tape39, &HX_Tape40, &HX_Tape41, &HX_Tape42, &HX_Tape43, &HX_Tape44, &HX_Tape45, &HX_Tape46, &HX_Tape47, &HX_Tape48, &HX_Tape49, &HX_Tape50, &HX_Tape51, &HX_Tape52, &HX_Tape53, &HX_Tape54, &HX_Tape55, &HX_Tape56, &HX_Tape57, &HX_Tape58, &HX_Tape59, &HX_Tape60, &HX_BikeStart, &HX_BikeCue, &HX_BikeLand, &HX_BikeLip, &HX_DeckLip, &HX_Cliff, &HX_Launch0, &HX_Lip0, &HX_Launch1, &HX_Lip1, &HX_Launch2, &HX_Lip2, &HX_Launch3, &HX_Lip3, &HX_Launch4, &HX_Lip4, &HX_Launch5, &HX_Lip5, &HX_Launch6, &HX_Lip6, &HX_Launch7, &HX_Lip7, &HX_Launch8, &HX_Lip8, &HX_Launch9, &HX_Lip9, &HX_Launch10, &HX_Lip10, &HX_Launch11, &HX_Lip11, &HX_Launch12, &HX_Lip12, &HX_Launch13, &HX_Lip13, &HX_Launch14, &HX_Lip14, &HX_Funbox0, &HX_Funbox1, &HX_Block, &HX_BoardRetry, &HX_BlueRail, &HX_Pound, &HX_Murray, &HX_GT, &HX_Coins, &HX_Office, &HX_Bingo, &HX_TeaCar, &HX_Limo, &HX_Bus, &HX_Derby, &HX_Export, &HX_CoinVan, &HX_BootCar, &HX_BootVan, &HX_Bridge, &HX_Mainland, &HX_Tanker, &HX_Turn, &HX_Water, &HX_Blockade1, &HX_Blockade2, &HX_Blockade3, &HX_Blockade4, &HX_FilmCar, &HX_FlightRamp, &HX_FlightTurn, &HX_FlightReset, &HX_Courier1, &HX_Courier2, &HX_Courier3, &HX_Courier4, &HX_Courier5, &HX_Fleet1, &HX_Fleet2, &HX_Fleet3, &HX_Fleet4, &HX_Fleet5, &HX_Fleet6, &HX_BikeGate1, &HX_BikeGate2, &HX_BikeGate3, &HX_BikeGate4, &HX_BikeGate5, &HX_BikeGate6, &HX_BikeGate7, &HX_BikeGate8, &HX_BikeGate9, &HX_BikeGate10, &HX_BikeGate11, &HX_BikeGate12, &HX_BikeGate13, &HX_BikeGate14, &HX_BikeGate15, &HX_CarGate1, &HX_CarGate2, &HX_CarGate3, &HX_CarGate4, &HX_CarGate5, &HX_CarGate6, &HX_CarGate7, &HX_CarGate8, &HX_CarGate9, &HX_CarGate10, &HX_CarGate11, &HX_CarGate12, &HX_CarGate13, &HX_CarGate14, &HX_Convoy1, &HX_Convoy2, &HX_Convoy3, &HX_Convoy4, &HX_Convoy5, &HX_Convoy6, &HX_Convoy7, &HX_Race1_1, &HX_Race1_2, &HX_Race1_3, &HX_Race1_4, &HX_Race1_5, &HX_Race2_1, &HX_Race2_2, &HX_Race2_3, &HX_Race2_4, &HX_Race2_5, &HX_Race2_6, &HX_Race2_7, &HX_Race2_8, &HX_Race3_1, &HX_Race3_2, &HX_Race3_3, &HX_Race3_4, &HX_Race3_5, &HX_Race3_6, &HX_Race3_7, &HX_Race4_1, &HX_Race4_2, &HX_Race4_3, &HX_Race4_4, &HX_Race4_5, &HX_Race4_6, &HX_Race4_7, &HX_Race4_8, &HX_Race4_9, &HX_Spot1, &HX_Spot2, &HX_Spot3, &HX_Spot4, &HX_Spot5, &HX_Spot6, &HX_Spot7, &HX_Pit0, &HX_Pit1, &HX_Pit2, &HX_Pit3, &HX_Pit4, &HX_Pit5, &HX_Pit6, &HX_Pit7, &HX_Pit8, &HX_Pit9, &HX_Pit10, &HX_Pit11, &HX_Pit12, &HX_Pit13, &HX_Pit14, &HX_Pit15, &HX_Pit16, &HX_Pit17
};
static bool halNearStop(float,float,float);
static bool halJobClear(float x,float z,float r=0) {
    if (halNearStop(x,z,r)||HCPD::serviceApron(x,z,r)) return false;
    for (const HalActivity *a:halActivitiesList) {
        float b=r+a->clearance;
        if (fabsf(a->p.x-x)<b && fabsf(a->p.z-z)<b) return false;
    }
    return true;
}

