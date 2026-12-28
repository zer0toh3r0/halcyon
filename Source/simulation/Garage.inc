static Skel driverSkel(const VehS &o) {
  Skel k = CarArt::sit(carArt.info[o.kind], VEH[o.kind].seat, o.steer * 3, false);
  vec3 push{0, 0, 0};
  if (o.dent >= 0) push = latticeAt(VEH[o.kind], gDents.d[o.dent].d, VEH[o.kind].seat);
  for (auto &j : k.j) j = o.p + qrot(o.q, j + push);
  return k;
}

// Keep earlier garage saves drivable. Only replace red paint, never lights,
// graphics, warm browns or the orange Vesper. Check hue before lighting.
static bool restrictedPaint(int kind, vec3 c) {
  float d = c.x - std::min(c.y, c.z);
  return !honda(kind) && c.x > std::max(c.y, c.z) && d >= c.x * .2f && fabsf(c.y - c.z) <= .25f * d;
}
static constexpr unsigned GARAGE_BLUE = 0x2257b8;

#include "vehicles/StreetFleet.inc"
struct Snap;
struct Garage {
  Vehicle v[VEH_MAX];
  Rng r{808};
  uint32_t gens = 0;
  void init() {
    gDents.init();
    for (int i = 0; i < VEH_MAX; i++) v[i].id = i;
    carArt.init();
    LotCar::init();
  }
  int spawn(int kind, vec3 p, float yaw, VehMode m = VM_PARKED, vec3 col = {-1, 0, 0}, bool entrant = false) {  // returns the index, or -1 when the pool is full
    // Only registered builds may share the Vanta chassis. Street spawns
    // must still pass the original single-example test, even near a race.
    if(!entrant && kind==VK_VANTA)for(auto &u:v)if(u.on && u.kind==VK_VANTA)return -1;
    for (int i = 0; i < VEH_MAX; i++)
      if (!v[i].on) {
        Vehicle n;
        n.on = true;
        n.id = i;
        n.kind = kind;
        n.gen = ++gens;
        n.p = p;
        n.q = qaxis({0, 1, 0}, -yaw);
        n.mode = m;
        n.mission = entrant;
        n.col = col.x < 0 ? paintFor(kind) : !entrant && restrictedPaint(kind, col) ? rgb(GARAGE_BLUE) : col;
        n.engine = m != VM_PARKED;
        v[i] = n;
        return i;
      }
    return -1;
  }
  void remove(int i) {
    if (i >= 0) v[i].on = false;
  }
  vec3 paintFor(int kind) {
    if(kind>=VK_PEBBLE)return rgb(StreetFleet::of(kind).paint[r.i(5)]);
    static const unsigned c[] = {0x23402f, 0xa9aeb2, 0x1b2436, 0xd8d6cc, 0x15161a, 0x5a6470, 0x3c5a7a, 0x8a7a5a, 0x34325c, 0x2a5a6a},
                          hot[] = {0x0f8a96, 0xf2b01a, 0x1a4fd8, 0x101214, 0xf0f0ec, 0xf0641a, 0x1a9a4a};
    if (kind == VK_BROUGHAM) {
      static constexpr unsigned enamel[]={0x194439,0x613454,0x18283a,0x161b22,0x6a5942,0x375955};
      return rgb(enamel[r.i(6)]);
    }
    if (kind == VK_KEI) {
      static constexpr unsigned salvage[]={0xd5ccab,0x966147,0x426b91,0xdee2df,0x279194,0xb98934};
      return rgb(salvage[r.i(6)]);
    }
    if (kind == VK_CAB) return rgb(0xf2b21a);
    if (kind == VK_POLICE || kind == VK_BUS) return rgb(0xeef0f2);
    if (kind == VK_LIMO) return rgb(0x0c0d10);
    if (honda(kind)) {  
      static const unsigned h[5][5] = {{0xececdc, 0xececdc, 0x101216, 0xb4b9be, 0xe9b70c},
                                       {0xa4aaaf, 0xececec, 0x0d0f12, 0x173f9c, 0xf0bc0e},
                                       {0xb2b7bb, 0x0c0d0f, 0xeceeec, 0xf0b60a, 0x1c2f5e},
                                       {0xa9b4bf, 0xece8e4, 0x0e1013, 0x1a4a94, 0xa9b4bf},
                                       {0x586e96, 0x586e96, 0x586e96, 0x26374c, 0x8e9eb8}};
      const int c1 = r.i(10);
      return rgb(c1 < 5 ? HONDA_RED : h[kind - VK_CIVIC][c1 - 5]);
    }
    if (kind == VK_SPORT || kind == VK_MUSCLE || twoWheeler(kind)) return rgb(hot[r.i(7)]);
    return rgb(c[r.i(10)]);
  }
  int nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok = nullptr) const {  // by the distance to the body box
    int b = -1;
    float bd = maxD;
    for (auto &c : v)
      if (c.on && (!ok || ok(c))) {
        vec3 l = c.local(p), h = c.s().half;
        float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
        if (d < bd) {
          bd = d;
          b = c.id;
        }
      }
    return b;
  }
  void step(float dt);
  void write(Snap &s) const;
  void solve(float dt);
  void people(float dt);
  void explode(int i, int by = -1);
  void blast(vec3 at, float reach, float power, int by, int self);  // shoves, bends and lights everything around; self: the one that went off, or -1
  float links = 0, linkT = 0;  // how many cars have lately been set on fire by the one next to them
  void lift(int i);                                                  // onto whatever has come to lie where it stands
  void hurt(int i, vec3 p, vec3 dir, float amount, int by = -1);
  void draw(const Snap &s, const View &v);  // below, once Snap is known
};
static Garage cars;
