// ============================================================================
//  4. THE MAP
// Halcyon. Street, land and traffic data share the tidal city survey.


//     holds the numbers everything else agrees on: where roads, lanes, signals,
//     blocks, land and water are. No geometry is made here.
// ============================================================================

// Halcyon tide table. Street IDs are stable for dispatch, racing and travel.
static const int AV_N=23, ST_LO=33, ST_HI=51;
static const float AV_P=139, ST_P=108, AV_X0=-1700, CURB=.14f, WALK_AV=8, WALK_ST=8;
static const float WATER_Y=-2.2f, SHORE_W=-850, SHORE_E=1670, NJ_SHORE=-1290, NJ_TOP=-1375, NJ_Y=0, NJ_LOW=0, RIVERBED=-9;
static const float MAP_X0=-1860, MAP_X1=1990, MAP_Z0=-1410, MAP_Z1=1120;
enum Av { A12, A11, A10, A9, A8, A7, A6, A5, AMAD, APARK, ALEX, A3, A2, A1 };
static const char *AV_NAME[AV_N]={"SLAG ROAD","CHIMNEY WAY","OLD CINDER","WEST TOLL","EAST TOLL","THE RING","DERRICK WAY","FOUNDRY","WEIR LANE",
 "COPPERGATE","MERCURY","THE CURVE","ARCADE","SPIRE AXIS","NEEDLE WAY","ARCLIGHT","LANTERN","CIRCUIT","INVERTER","GLASSWAY","BELFRY","SALT ROAD","THE RING"};
static const char *HAL_ST[ST_HI-ST_LO+1]={"THE RING","BREAKWATER","MOORING","SUNKEN WAY","TIDELOCK","BAZAAR","ORE ROAD","THE COMB","TIDAL ARTERY",
 "AFTERGLOW","MIRROR QUAY","SIPHON","FUSE","MEMORY","SLATE","CANOPY","POLLEN","AERIE","THE RING"};
static inline float avX(int i) {
  static const float X[]={-1700,-1540,-1370,-1110,-1020,-780,-625,-488,-381,-209,-68,109,211,320,460,579,690,860,975,1110,1285,1460,1610};
  return X[std::max(0,std::min(i,AV_N-1))];
}
static inline float stZ(int n) {
  static const float Z[]={850,735,645,521,395,312,212,119,0,-110,-214,-335,-428,-537,-650,-737,-862,-981,-1098};
  return Z[std::max(0,std::min(n-ST_LO,ST_HI-ST_LO))];
}
static inline float avHW(int i) {return i==13 ? 13 : i==5||i==22 ? 11 : 8;}
static inline float stHW(int n) {return n==41 ? 13 : n==33||n==51 ? 11 : 7;}
static inline int avDir(int) {return 0;}
static inline int stDir(int) {return 0;}
struct HalRect {float x0,x1,z0,z1;};
static constexpr HalRect halLandmass[]={
  {-1770,-1290,-470,450},{-1158,-976,-154,162},
  {-850,1670,-1180,-298},{170,1670,-298,-254},{-850,1670,-254,432},{-850,790,432,486},{-850,1670,486,920},
  {-1040,-976,162,414},{-976,-850,100,414},{300,710,920,1096}
};
static inline bool halLand(float x,float z) {
  if((x>=-1040 && x< -850 && z>=(x< -976?162:100) && z<=414) ||
     (x>=300 && x<=710 && z>920 && z<=1096))return true;
  if(x>=-850 && x<=1670 && z>=-1180 && z<=920)
    return !(x<170 && z>-298 && z<-254) && !(x>790 && z>432 && z<486);
  return x>=-1770 && x<=-1290 && z>=-470 && z<=450 || x>=-1158 && x<=-976 && z>=-154 && z<=162;
}
static constexpr float HAL_CHUNK=160;


static const vec2 BWAY_A{264, -912}, BWAY_B{616, 988};
static const float BWAY_HW = 7, BWAY_WALK = 4.5f;
static inline float bwayX(float z) { return BWAY_A.x + (BWAY_B.x - BWAY_A.x) * (z - BWAY_A.y) / (BWAY_B.y - BWAY_A.y); }
static const vec2 BWAY_D = norm(BWAY_B - BWAY_A);  // heading downtown


static const float PARK_X0 = 277, PARK_X1 = 779, PARK_Z0 = -1420, PARK_Z1 = -926;
static const vec2 POND{655, -1010};
static const float POND_R = 46, POND_Y = -.35f;
static inline bool inPark(float,float) { return false; }
static inline bool inRiver(float x) { return x < -1770 || x > 1670 || (x < -850 && x > -1290 && (x < -1158 || x > -976)); }
static const float BR_Z=0, BR_HW=13, BR_OUT=21, BR_X0=-780, BR_X1=-850, BR_X2=-1370, BR_Y1=0, BR_YM=0,
                   BR_TOWER_E=-916, BR_TOWER_W=-1220, BR_TOWER_H=118;
static inline float bridgeY(float) { return 0; }
static inline bool underDeck(vec3,float) {return false;}

// and the way onto it (under the deck, round a loop and in from the north).
static const vec3 RAMP_FOOT{-440, 0, -380}, RAMP_FORK{-496, 20.4f, -612}, BR_JOIN{-560, 0, BR_Z};
static const float RAMP_HW = 5.4f, SPUR_HW = 3.9f, TOLL_HW = 18, TOLL_X = -1490;
// Points every step metres along straight runs and arcs; pitch(s) gives the slope at each distance, and heights are scaled so the path ends at y1.
struct Tracer {
  std::vector<vec3> p;
  vec2 at;
  float dir;  // dir: heading, 0 = +x, turning right increases it
  Tracer(vec2 o, float d) : at(o), dir(d) { p.push_back({o.x, 0, o.y}); }
  Tracer &run(float L, float step = 4) {
    int n = std::max(1, (int)(L / step));
    for (int i = 0; i < n; i++) {
      at = at + vec2{cosf(dir), sinf(dir)} * (L / n);
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  Tracer &turn(float ang, float r, float step = 3) {
    int n = std::max(2, (int)(fabsf(ang) * r / step));
    for (int i = 0; i < n; i++) {
      float a = ang / n;
      dir += a * .5f;
      at = at + vec2{cosf(dir), sinf(dir)} * (2 * r * sinf(fabsf(a) * .5f));
      dir += a * .5f;
      p.push_back({at.x, 0, at.y});
    }
    return *this;
  }
  std::vector<vec3> climb(float y0, float y1, const std::function<float(vec3, float)> &pitch) {
    std::vector<float> h(p.size(), 0);
    float s = 0;
    for (size_t i = 1; i < p.size(); i++) {
      float L = len(p[i] - p[i - 1]);
      s += L;
      h[i] = h[i - 1] + L * pitch((p[i] + p[i - 1]) * .5f, s);
    }
    for (size_t i = 0; i < p.size(); i++) p[i].y = y0 + (y1 - y0) * h[i] / h.back();
    return p;
  }
};

static const std::vector<vec3> &cliffRoad() {
  static const std::vector<vec3> p = [] {
    Tracer t({-1420, 200}, 0);
    t.run(30).turn(-PI / 2, 24).run(124).turn(PI, 12, 2).run(98).turn(-PI, 12, 2).run(172).turn(PI / 2, 18);
    t.p.back() = {-1300, 0, -40};
    return t.climb(NJ_Y, NJ_LOW, [](vec3 q, float) {
      bool hair = q.z < 54 && q.x < -1341, hair2 = q.z > 148 && q.x > -1343 && q.x < -1317;
      return q.x < -1376 ? 0.f : hair || hair2 ? .040f : q.x < -1330 ? .104f * smooth(200, 180, q.z) + .02f : q.z > 10 ? .070f : q.z > -10 ? .03f : 0.f;
    });
  }();
  return p;
}
static const std::vector<vec3> &rampUp() {  
  static const std::vector<vec3> p = [] {
    Tracer t({RAMP_FOOT.x, RAMP_FOOT.z}, PI);
    t.run(30).turn(PI / 2, 26).run(RAMP_FOOT.z - 26 - RAMP_FORK.z);
    return t.climb(0, RAMP_FORK.y, [](vec3 q, float s) { return smooth(26, 50, s) * smooth(RAMP_FORK.z + 12, RAMP_FORK.z + 38, q.z); });
  }();
  return p;
}
static std::vector<vec3> bend(vec2 a, vec2 ta, vec2 tb, vec2 b) {
  std::vector<vec3> o;
  for (int i = 0; i <= 34; i++) {
    float t = i / 34.f, u = 1 - t;
    vec2 q = a * (u * u * u) + ta * (3 * u * u * t) + tb * (3 * u * t * t) + b * (t * t * t);
    o.push_back({q.x, 0, q.y});
  }
  return o;
}  // a smooth curve between two headings
// Gives a ramp its heights: it lies on the deck while within the bridge's width, and climbs evenly from there to height y, which it keeps for the last `level`
// metres.
static std::vector<vec3> hang(std::vector<vec3> v, float y, float level) {
  const float R_ = BR_HW + 4;
  bool front = fabsf(v[0].z - BR_Z) < R_;
  if (!front) std::reverse(v.begin(), v.end());
  std::vector<float> d(v.size(), 0);
  size_t k = 0;
  for (size_t i = 1; i < v.size(); i++) {
    d[i] = d[i - 1] + len(flat(v[i] - v[i - 1]));
    if (!k && fabsf(v[i].z - BR_Z) > R_) k = i;
  }
  float y0 = bridgeY(v[k].x), L = d.back() - d[k] - level;
  for (size_t i = 0; i < v.size(); i++) {
    float t = sat((d[i] - d[k]) / L), e = .10f;
    float s = 1 / (1 - e), c = t < e ? s * t * t / (2 * e) : t > 1 - e ? 1 - s * (1 - t) * (1 - t) / (2 * e) : s * (t - e * .5f);
    v[i].y = i <= k ? bridgeY(v[i].x) : lerpM(y0, y, c);
  }
  if (!front) std::reverse(v.begin(), v.end());
  return v;
}
static const std::vector<vec3> &rampOff() {
  static const std::vector<vec3> p = hang(bend({BR_JOIN.x, BR_JOIN.z}, {-532, -735}, {-506, -680}, {-499, RAMP_FORK.z}), RAMP_FORK.y, 24);
  return p;
}                                           // deck to fork: leaves the eastbound side
static const std::vector<vec3> &rampOn() {  // fork to deck: under it, round, and into the westbound side
  static const std::vector<vec3> p = [] {
    std::vector<vec3> v;
    const float r = 30, z = -782;
    v.push_back({-493, 0, -776});
    for (int i = 0; i < 16; i++) {
      float a = PI / 2 * i / 16;
      v.push_back({-493 - r + r * cosf(a), 0, z - r * sinf(a)});
    }
    auto w = bend({-493 - r, z - r}, {-568, z - r}, {-564, -784}, {BR_JOIN.x, BR_JOIN.z});
    v.insert(v.end(), w.begin(), w.end());
    v = hang(v, RAMP_FORK.y, 0);
    std::vector<vec3> o;
    for (int i = 0; i < 28; i++) o.push_back({-493, RAMP_FORK.y, lerpM(RAMP_FORK.z, -776, i / 28.f)});
    o.insert(o.end(), v.begin(), v.end());
    return o;
  }();
  return p;
}
static const float NJ_AV[3] = {-1420, -1560, -1740};
static const char *NJ_AV_NAME[3] = {"ASH COAST", "FOUNDRY RD", "ASH WAY"};
static const float NJ_ST[10] = {-1060, -900, BR_Z, -600, -440, -280, -120, 40, 200, 400};
static const float NJ_HW = 6.5f, RIVER_RD = -1300;
static const float YARD_X = -1150, YARD_Z0 = 470, YARD_Z1 = 700, PIT_X0 = -1812, PIT_X1 = -1580, PIT_Z0 = 452, PIT_Z1 = 760, PIT_Y = 26, EDR_X = 1895,
                   EDR_HW = 7.4f;               
static const vec3 NJ_YARD{-1212, NJ_LOW, 612};  // stolen cars are delivered here
static inline bool onFill(float x, float z) { return x >= NJ_SHORE && x < YARD_X && z > YARD_Z0 && z < YARD_Z1; }
static inline bool inPit(float x, float z) { return x > PIT_X0 && x < PIT_X1 && z > PIT_Z0 && z < PIT_Z1; }

static float landNoise(float x, float z) {  // smooth value noise, one bump per unit, 0..1
  int i = (int)floorf(x), j = (int)floorf(z);
  float u = x - i, v = z - j;
  u = u * u * (3 - 2 * u);
  v = v * v * (3 - 2 * v);
  auto h = [](int a, int b) {
    uint32_t q = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u;
    q = (q ^ (q >> 13)) * 1274126177u;
    return ((q ^ (q >> 16)) & 0xffff) / 65535.f;
  };
  return lerpM(lerpM(h(i, j), h(i + 1, j), u), lerpM(h(i, j + 1), h(i + 1, j + 1), u), v);
}
// The brink of the cliff: x of the edge of the plateau. Straight where the bridge lands and where the road runs below.
static float brink(float z) {
  if (fabsf(z - BR_Z) < 17) return NJ_TOP + 4;
  float k = smooth(215, 250, z) + smooth(25, -10, z) - (1 - smooth(18, 50, fabsf(z - BR_Z)));
  return NJ_TOP + (k > 0 ? sat(k) * (9 * (landNoise(z * .021f, 3.3f) - .5f) + 4 * (landNoise(z * .083f, 7.1f) - .5f)) : 0);
}
static float talusTop(float z) { return 16 + 9 * landNoise(z * .017f, 11.7f); }  // where the bare columns end and the fallen rock begins

// The motocross course on the quarry floor: a closed line with the height of the dirt above the floor at every half metre.
struct Course {
  std::vector<vec3> p;
  std::vector<vec2> gate;
  float len = 0;
};
static const Course &njCourse() {
  static const Course c = [] {
    Course c;
    Tracer t({-1770, 700}, 0);  // start straight along the south wall, then switchbacks north and home down the west side
    t.run(120, .5f)
        .turn(-PI, 17, .5f)
        .run(96, .5f)
        .turn(PI, 16, .5f)
        .run(112, .5f)
        .turn(-PI, 17, .5f)
        .run(92, .5f)
        .turn(PI, 16, .5f)
        .run(96, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(16, .5f)
        .turn(-PI / 2, 15, .5f)
        .run(137, .5f)
        .turn(-PI / 2, 15, .5f);
    float gap = t.at.y;
    t.run(std::max(1.f, 685 - gap), .5f).turn(-PI / 2, 15, .5f);
    c.p = t.p;
    c.len = c.p.size() * .5f;
    auto bump = [&](float s0, float up, float top, float down, float h, float dy = 0) {
      for (size_t i = 0; i < c.p.size(); i++) {
        float s = i * .5f - s0;
        if (s < 0 || s > up + top + down) continue;
        c.p[i].y += (s < up ? h * powf(s / up, 1.35f) : s < up + top ? h : h * (1 - smooth(0, 1, (s - up - top) / down))) + (s > up && s < up + top ? dy : 0);
      }
    };
    bump(34, 11, 9, 13, 2.6f);
    bump(74, 9, .5f, 6, 2.2f);
    bump(92, 6, .5f, 11, 2.0f);                                       // tabletop, then a double
    for (int k = 0; k < 11; k++) bump(196 + k * 6.f, 3, 0, 3, .75f);  // whoops
    bump(322, 12, 14, 14, 3.4f);
    bump(372, 8, .5f, 6, 1.9f);
    for (int k = 0; k < 3; k++) bump(492 + k * 19.f, 7, 1, 8, 1.6f);
    bump(640, 13, 10, 15, 3.8f);
    bump(700, 8, .5f, 7, 1.7f);
    bump(800, 9, .5f, 7, 2.4f);
    bump(819, 7, .5f, 12, 2.2f);
    for (int k = 0; k < 7; k++) bump(852 + k * 6.f, 3, 0, 3, .7f);
    for (float g = 6; g < c.len; g += 62) {
      vec3 q = c.p[(size_t)(g * 2)];
      c.gate.push_back({q.x, q.z});
    }
    return c;
  }();
  return c;
}
static const std::vector<vec3> NJ_TRACK = [] {
  std::vector<vec3> o;
  for (vec2 g : njCourse().gate) {
    float y = 0, d = 1e9f;
    for (auto &q : njCourse().p) {
      float e = len(vec2{q.x, q.z} - g);
      if (e < d) {
        d = e;
        y = q.y;
      }
    }
    o.push_back({g.x, PIT_Y + .1f + y, g.y});
  }
  return o;
}();  // gates of the motocross course, in order, start line first; it is a closed lap

// meet what the eye sees.
struct NjLand {
  static constexpr float CX0 = -1386, CZ0 = -1500;
  static const int CX = 41, CZ = 1351, PX = 233, PZ = 309;
  std::vector<float> cliff, pit, rut;  // rut: distance from the middle of the dirt track
  static float tri(const std::vector<float> &g, int nx, int nz, float u, float v) {
    int i = std::max(0, std::min(nx - 2, (int)floorf(u))), j = std::max(0, std::min(nz - 2, (int)floorf(v)));
    u = sat(u - i);
    v = sat(v - j);
    float a = g[j * nx + i], b = g[j * nx + i + 1], c = g[(j + 1) * nx + i], d = g[(j + 1) * nx + i + 1];
    return u > v ? a + (b - a) * u + (d - b) * v : a + (d - c) * u + (c - a) * v;
  }
  float cliffY(float x, float z) const { return tri(cliff, CX, CZ, (x - CX0) * .5f, (z - CZ0) * .5f); }
  float pitY(float x, float z) const { return tri(pit, PX, PZ, x - PIT_X0, z - PIT_Z0); }
  static float talus(float x, float z) {
    float t = x - brink(z);
    if (t <= 0) return NJ_Y;
    float T = talusTop(z);
    if (t < 3) return lerpM(NJ_Y, T, t / 3);
    float q = sat((t - 3) / (T * 1.35f));
    return NJ_LOW + (T - NJ_LOW) * powf(1 - q, 1.25f) + (1 - q) * sat(q * 8) * 2.2f * (landNoise(x * .22f, z * .22f) - .4f);
  }
  NjLand() {
    const auto &r = cliffRoad();
    size_t n = r.size(), h1 = 0, h2 = 0;
    for (size_t i = 0; i < n; i++) {
      if (r[i].x < -1340 && r[i].z < r[h1].z) h1 = i;
      if (r[i].x > -1343 && r[i].x < -1317 && r[i].z > r[h2].z - (r[h2].x < -1343 ? 1e4f : 0)) h2 = i;
    }
    const float S0 = NJ_HW + 1.7f;  // the level shelf the road needs
    cliff.resize(CX * CZ);
    for (int j = 0; j < CZ; j++)
      for (int i = 0; i < CX; i++) {
        float x = CX0 + i * 2, z = CZ0 + j * 2, y = talus(x, z);
        if (z > -80 && z < 230 && x > brink(z)) {
          float W = 1 / 36.f, H = y * W;
          size_t cut[4] = {0, h1, h2, n - 1};
          for (int k = 0; k < 3; k++) {
            float bd = 1e9f, by = 0;
            for (size_t q = cut[k]; q < cut[k + 1]; q++) {
              vec3 a = r[q], e = r[q + 1] - a;
              float L2 = e.x * e.x + e.z * e.z;
              if (L2 < 1e-6f) continue;
              float t = sat(((x - a.x) * e.x + (z - a.z) * e.z) / L2), dx = x - a.x - e.x * t, dz = z - a.z - e.z * t, d = dx * dx + dz * dz;
              if (d < bd) {
                bd = d;
                by = a.y + e.y * t;
              }
            }
            float d = std::max(0.f, sqrtf(bd) - S0), w = sat(1.4f - d / 40) / (d * d + .0004f);
            W += w;
            H += w * by;
          }
          y = H / W;
        }
        if (x > -1308) y = NJ_LOW;
        cliff[j * CX + i] = y;
      }
    pit.resize(PX * PZ);
    rut.resize(PX * PZ);
    std::vector<float> bd(PX * PZ, 1e9f), by(PX * PZ, 0);
    const auto &c = njCourse();
    for (auto &q : c.p) {
      int a = (int)(q.x - PIT_X0), b = (int)(q.z - PIT_Z0);
      for (int j = std::max(0, b - 9); j <= std::min(PZ - 1, b + 10); j++)
        for (int i = std::max(0, a - 9); i <= std::min(PX - 1, a + 10); i++) {
          float dx = PIT_X0 + i - q.x, dz = PIT_Z0 + j - q.z, d = dx * dx + dz * dz;
          if (d < bd[j * PX + i]) {
            bd[j * PX + i] = d;
            by[j * PX + i] = q.y;
          }
        }
    }
    for (int j = 0; j < PZ; j++)
      for (int i = 0; i < PX; i++) {
        float x = PIT_X0 + i, z = PIT_Z0 + j, w = 5 * landNoise(x * .05f, z * .05f),
              e = std::min(std::min(x - PIT_X0, PIT_X1 - x), std::min(z - PIT_Z0, PIT_Z1 - z)) - w;
        auto face = [](float a) { return smooth(0, 2.2f, a); };  // two benches cut into the rock, then the floor
        float d0 = sqrtf(bd[j * PX + i]);
        rut[j * PX + i] = d0;
        float y = NJ_Y - 7 * face(e - 3) - 7 * face(e - 14);
        float rx = x - (PIT_X0 + 12);
        if (fabsf(rx) < 9 && z < PIT_Z0 + 106)
          y = lerpM(NJ_Y - 14 * smooth(4, 104, z - PIT_Z0), y, smooth(6, 9, fabsf(rx)));  // the haul road down from the north
        if (e > 17) y += .8f * (landNoise(x * .09f, z * .09f) - .5f) * sat((e - 17) / 6);
        float d = d0;
        if (d < 9) {
          float t = PIT_Y + .1f + by[j * PX + i];
          y = lerpM(t, y, smooth(4.6f, 8.6f, d));
        }
        pit[j * PX + i] = y;
      }
    for (size_t k = 0; k + 12 < c.p.size(); k += 2) {  // banked walls on the outside of the bends
      vec3 a = c.p[k + 6] - c.p[k], b = c.p[k + 12] - c.p[k + 6];
      float t = cross(flat(a), flat(b)).y;
      if (fabsf(t) < .5f) continue;
      vec3 q = c.p[k + 6], o = norm(vec3{-a.z, 0, a.x}) * (t > 0 ? 1.f : -1.f);
      for (float s = 2; s < 8.5f; s += .5f)
        for (float f = -1; f <= 1; f += .5f) {
          vec3 g = q + o * s + norm(flat(a)) * f;
          int i = (int)roundf(g.x - PIT_X0), j = (int)roundf(g.z - PIT_Z0);
          if (i < 0 || j < 0 || i >= PX || j >= PZ) continue;
          float h = PIT_Y + .1f + q.y + 2.3f * powf(sat((s - 1.6f) / 4.4f), 1.7f) * smooth(8.5f, 7, s);
          pit[j * PX + i] = std::max(pit[j * PX + i], h);
        }
    }
  }
};
static const NjLand &njLand() {
  static const NjLand l;
  return l;
}
static float njY(float x, float z) {
  if (x > NJ_SHORE) return onFill(x, z) ? NJ_LOW : RIVERBED;
  if (x > -1308) return NJ_LOW;
  if (x > NjLand::CX0) return njLand().cliffY(x, z);
  return inPit(x, z) ? njLand().pitY(x, z) : NJ_Y;
}

static float parkHill(float x, float z) {
  float e = std::min(std::min(x - PARK_X0, PARK_X1 - x), std::min(PARK_Z1 - z, z - PARK_Z0 + 60));
  if (e <= 0) return 0;
  float f = smooth(0, 42, e), h = 2.3f + 2.0f * sinf(x * .023f + 1.1f) * sinf(z * .027f) + 1.2f * sinf(x * .049f + z * .033f) + .5f * sinf(x * .11f - z * .09f);
  float d = len(vec2{x, z} - POND);
  return lerpM(CURB, h, f) * smooth(POND_R * .8f, POND_R + 26, d) - 1.6f * smooth(POND_R + 2, POND_R - 14, d);
}
// Height of the land itself (no kerbs, decks or buildings).
static float terrainY(float x,float z) { return halLand(x,z) ? 0 : RIVERBED; }
static inline bool terrainFlat(float,float) { return true; }
static vec3 terrainN(float,float) { return {0,1,0}; }
static inline float waterY(float x,float z) { return halLand(x,z) ? -1e9f : WATER_Y; }

// ---- blocks ----------------------------------------------------------------
// Block (i, n) lies between avenues i and i+1 and between street n+1 (north) and street n (south).
enum Special {
  BK_CITY,
  BK_SKATE,
  BK_TIMES,
  BK_EMPIRE,
  BK_HERALD,
  BK_GARDEN,
  BK_POST,
  BK_BRYANT,
  BK_ROCK,
  BK_MOMA,
  BK_PATRICK,
  BK_CENTRAL,
  BK_CHRYSLER,
  BK_CITICORP,
  BK_PLAZA,
  BK_CARNEGIE,
  BK_PORTAUTH,
  BK_JAVITS,
  BK_LEVER,
  BK_CIRCLE,
  BK_PARK,
  BK_HELMSLEY,
  BK_OLD_TOWN, BK_ROOKERY
};
enum District {DS_SPIRE_CORE=0,DS_LANTERN_ROW=1,DS_LOWMARKET=2,DS_RUSTLINE=3,DS_STACKS=4,DS_GLASSWORKS=5,DS_GREENHOLLOW=6,DS_BLACKWATER=7,DS_CURRENT=8,DS_SPAN=9,DS_CINDERFIELDS=10,DS_DROWNED_QUARTER=11,DS_OLD_TOWN,DS_ROOKERY,DS_COUNT};
static const char *DS_NAME[] = {"SPIRE CORE","LANTERN ROW","LOWMARKET","RUSTLINE","THE STACKS","GLASSWORKS","GREENHOLLOW","BLACKWATER","THE CURRENT","THE SPAN","CINDERFIELDS","DROWNED QUARTER","OLD TOWN","THE ROOKERY"};
static const vec2 hHub[]={{320,0},{690,-214},{109,312},{-488,212},{1110,119},{1110,-650},{109,-737},{-488,645},{-381,-335},{-1065,0},{-1540,0},{1285,645},{-900,262},{520,963}};
static const char *hLandmark[]={"THE NEEDLE","THE MARQUEE","THE CURVE","THE FURNACE","THE COMB","THE SLATE","THE CANOPY","CRANE ROW","THE WEIR","THE HARP","THE CHIMNEYS","THE BELFRY","THE CLOCKHOUSE","THE ROOK"};
static constexpr unsigned hKey[]={0x68e6ff,0xff194b,0xffa42f,0xff6327,0xffab7a,0x65fff2,0xa4eb50,0xffa128,0x25f4d0,0xff4539,0xf96624,0x9983ff,0xf5bd6b,0x68baff};
static constexpr unsigned hFill[]={0xffe6b1,0xff55ad,0x35f5df,0xffc270,0xffdba5,0xaedfff,0x88ffb6,0x35cfff,0x76ceff,0xfff4da,0xffcb66,0x66edff,0x5ed3b3,0xff884e};
// Public entrances are anchors on real storefront bays. Offsets point
// outward from the party wall. Arrival and exit use the same clear apron.
static const char *cityUse[]={"Financial district","Red light district","Night markets","Foundries & garages",
  "Residential towers","Science & design","Garden district","Freight docks","Canal works","Bridge & customs",
  "Refinery belt","Flooded waterfront","Heritage quarter","Rail cut markets"};
static_assert(std::size(DS_NAME)==DS_COUNT && std::size(hHub)==DS_COUNT && std::size(hLandmark)==DS_COUNT &&
              std::size(hKey)==DS_COUNT && std::size(hFill)==DS_COUNT && std::size(cityUse)==DS_COUNT);
static vec3 districtArrival(int d);
static const char *vName[]={"PULSE","VELVET","AURUM","NEST","EXTRA LIFE","NIGHT OWL","IRONWORKS","PRISM","REDLINE","EDEN"};
static const char *vType[]={"Dance club","Nightclub","Financial exchange","Residents' lounge","Arcade","Diner","Gym","Art gallery","Garage","Conservatory"};
static const unsigned vTone[]={0x51fff3,0xff4278,0xffcb58,0xff9261,0x68daff,0xff843b,0xff5937,0x93caff,0xffb03e,0x93ff8c};
struct PublicDoor {
  int type;float x,z,nx,nz;
  vec3 wall()const{return {x,CURB,z};}
  vec3 normal()const{return {nx,0,nz};}
  vec3 foot(float a=2.1f)const{return wall()+normal()*a;}
  float facing()const{return atan2f(-nz,-nx);}
};
static const PublicDoor venues[]={
  {0,674,-234.494f,1,0}, {1,844,-407.75f,1,0},
  {2,299,25.9f,1,0}, {3,1094,139.25f,1,0},
  {4,92,291.8f,1,0}, {5,-365,-354.286f,-1,0},
  {6,-504,190.7f,1,0}, {7,1094,-630.006f,1,0},
  {8,-1517.1f,-21,0,1}, {9,93,-716.6f,1,0},
  {5,-472,623.286f,-1,0},{0,1277.212f,660,0,-1}
};
static constexpr int venueCount=sizeof venues/sizeof *venues;
// Activities are simulations in the room, using the same clock, controls and save as the city.
// Nothing from a pending invitation is charged until the player starts.
struct ClubGame {
 const char *house,*name,*station,*goal,*guide,*action;
 unsigned accent;
 int cost,pay,mat,qty;
};
static const ClubGame clubList[venueCount]={
 {"PULSE","PHASE LOCK","DJ BOOTH","Mix three tracks. Line up the four channels with the gold targets.","Select with left / right. Trim with up / down. Tune left to right, then lock the mix.","Lock mix",0x58ffe0,0,85,1,1},
 {"VELVET","VELVET STEPS","DANCE FLOOR","Follow three dance sets. Hit two moves per set to win the crowd.","Tap the matching direction as each arrow crosses the gold stripe.","",0xff649e,0,105,3,1},
 {"AURUM","CLOSING BELL","TRADING DESK","Flip a contract for 36 credits before the final bell.","Read the forecast. Buy low and sell high. Waiting also advances the market one tick.","Trade",0xf5c969,15,130,-1,0},
 {"NEST","ROOMMATES","LOUNGE TABLE","Turn over tiles and reunite all six matching pairs.","Memorize the opening reveal. Use the directions to pick two tiles. Finish in 15 turns.","Flip",0xffb98a,0,40,4,2},
 {"EXTRA LIFE","GHOST RUNNER","BLUE CABINET","Break the blockade. Shoot down twelve drones.","Move in four directions. Hold fire to cut through the swarm and dodge incoming shots.","Fire",0x55dfff,5,90,0,2},
 {"NIGHT OWL","RUSH HOUR","SERVICE HATCH","Serve four orders before the kitchen closes.","Select each item in ticket order. A mistake costs two seconds. Complete a plate to serve.","Plate item",0xff9a53,0,75,4,1},
 {"IRONWORKS","IRON CIRCUIT","RINGSIDE","Watch Hammer's gloves. Slip the attack, then counter.","Dodge toward the indicated side. Down guards. Time your jabs and manage your stamina.","Jab",0xff725b,0,125,2,1},
 {"PRISM","SPLIT LIGHT","MIRROR ISLAND","Bounce the light into the receiver on the right, twice.","Choose a mirror and flip its angle to redirect the beam. Both installations share 16 flips.","Rotate",0xaf9aff,0,50,3,2},
 {"REDLINE","HOT WIRE","LIFT CONTROLS","Restore the garage switchboard. Light all nine cells.","A relay flips its own power and its neighbors above, below, left and right. You have ten repairs.","Toggle",0xffc859,10,75,2,3},
 {"EDEN","BLUE HOUR","GROW BEDS","Grow three night blooms without flooding the beds.","Move between pots. Water in short bursts and keep the reservoir within the green band.","Water",0xbaff84,0,40,4,3},
 {"NIGHT OWL   /   DOCK","LAST ORDERS","DOCKSIDE BAR","Catch eight ripe citrus fruits for the night shift.","Move your tray left and right. Catch the yellow fruit and avoid red bottles. Three spills end the run.","",0xffb944,0,85,1,2},
 {"PULSE   /   TIDE","UNDERTOW","HOLO STAGE","Surf through eight light gates before your board breaks.","Hold lift to climb, release to dive. Follow the open channel between the pylons. Three lives.","Lift",0x54f0ff,5,110,0,2}
};
static const vec3 clubSpot[]={{0,0,-7.95f},{0,0,1.9f},{0,0,-7.95f},{-4.65f,0,2.33f},{-3.25f,0,7.92f},{0,0,-7.95f},
 {-1.6f,0,-1.24f},{3.4f,0,4.406f},{3,0,-.45f},{-2,0,4.69f},{5.55f,0,0},{0,0,-7.95f}};

struct VenueScores{int best[venueCount]={},wins[venueCount]={};};
static VenueScores venueScores;

static const vec3 hDoorstep{77,CURB,302.6f};
#include "chrome/Sites.inc"
#include "underline/Leases.inc"
#include "hcpd/Sites.hpp"
typedef std::vector<vec2> Poly;  // convex, counter-clockwise seen from above with x right and z down the page (interior on the left of each edge in x,-z)
struct HStop {int av,n;const char *name;};
static constexpr HStop hStations[]={
  {11,38,"Lowmarket"},
  {12,37,"Silk Steps"},
  {7,35,"Blackwater"},
  {7,39,"Rustline"},
  {1,41,"Cinderfields"},
  {3,41,"The Span"},
  {8,44,"The Current"},
  {11,48,"Greenhollow"},
  {19,47,"Glassworks"},
  {17,45,"Afterglow"},
  {16,43,"Lantern Row"},
  {14,42,"The Exchange"},
  {13,41,"Spire Core"},
  {19,40,"The Stacks"},
  {18,39,"Nest Court"},
  {20,35,"Drowned Quarter"},
  {21,34,"Last Ferry"}};
static constexpr int H_STOP_N=sizeof hStations/sizeof hStations[0];
static vec3 hStopPoint(int j){
  auto s=hStations[j];
  return {avX(s.av)+(s.av==8?-29.f:29.f), CURB, stZ(s.n)+((s.av==8||s.av==3)?-1:1)*(stHW(s.n)+4.f)};
}
// Legacy district arrivals use the original stop numbering.
static vec3 districtArrival(int d){
  constexpr int stop[]={12,10,0,3,13,8,7,2,6,5,4,15};
  static_assert(std::size(stop)==DS_OLD_TOWN);
  if(d==DS_OLD_TOWN)return {-900,CURB,298};
  if(d==DS_ROOKERY)return {520,CURB,988};
  return hStopPoint(stop[d])-vec3{3.2f,0,0};
}
static bool halNearStop(float x,float z,float r){
  for(int i=0;i<H_STOP_N;i++){
    auto p=hStopPoint(i);
    if(fabsf(x-p.x)<7+r && fabsf(z-p.z)<3+r) return true;
  }
  return false;
}
struct Block {
  int id, i, n;
  float x0, x1, z0, z1;
  std::vector<Poly> pad;
  int special;
};  

static float polyArea(const Poly &p) {
  float a = 0;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 q = p[k], r = p[(k + 1) % p.size()];
    a += q.x * r.y - r.x * q.y;
  }
  return a * .5f;
}
static Poly clipPoly(const Poly &p, vec2 o, vec2 n) {  // keeps the side where dot(q - o, n) >= 0
  Poly r;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], b = p[(k + 1) % p.size()];
    float da = dot(a - o, n), db = dot(b - o, n);
    if (da >= 0) r.push_back(a);
    if (da * db < 0) r.push_back(a + (b - a) * (da / (da - db)));
  }
  return r;
}
// Moves every edge inwards by its own distance d(edge outward normal).
static Poly insetPoly(const Poly &p, const std::function<float(vec2)> &d) {
  float s = polyArea(p) > 0 ? 1.f : -1.f;
  Poly r = p;
  for (size_t k = 0; k < p.size(); k++) {
    vec2 a = p[k], e = norm(p[(k + 1) % p.size()] - a), in{-e.y * s, e.x * s};
    r = clipPoly(r, a + in * d(in * -1.f), in);
    if (r.size() < 3) return {};
  }
  return r;
}
static int specialAt(int,int) { return BK_CITY; }
static int districtAt(vec3 p) {
  // The new quarters use surveyed edges. Leave the established Voronoi catchments intact.
  if(p.x>=-1040 && p.x<=-791 && p.z>=(p.x< -976?126:100) && p.z<=414)return DS_OLD_TOWN;
  if(p.x>=300 && p.x<=710 && p.z>=861 && p.z<=1096)return DS_ROOKERY;
  if(p.x < -1260) return 10;
  if(p.x < -850 || (p.x < -789 && fabsf(p.z)<70))return 9;
  float best=1.e20f;int area=0;
  for(int j=0;j<DS_OLD_TOWN;j++) if(j!=DS_SPAN && j!=DS_CINDERFIELDS){
    float x=p.x-hHub[j].x,z=p.z-hHub[j].y,d=x*x+z*z;
    if(d<best){best=d;area=j;}
  }
  return area;
}

// ---- roads, lanes and signals ----------------------------------------------
enum RoadKind { RK_AVENUE, RK_STREET, RK_RADIAL, RK_BRIDGE, RK_MAINLAND };
struct Road {
  const char *name;
  RoadKind kind;
  std::vector<vec3> p;
  float hw;
  std::vector<float> fwd, back;
  float spd;
  int n0, n1;
  float stop[2]={}; // measured along the road from each junction
};  // one stretch between two junctions. fwd/back: lane offsets from the centre line, measured to the right of each lane's own heading, inner lane first
struct Lane {
  std::vector<vec3> p;
  std::vector<float> d;
  float len = 0, spd = 12;
  int road = -1, idx = 0, n0 = -1, n1 = -1, phase = 0, left = -1, right = -1, turn = 0;
  bool link = false;
  std::vector<int> next;
};  // link: a path across a junction. turn: -1 left, 0 straight, 1 right, 2 U
struct Junction {
  vec3 p;
  float rx = 8, rz = 6, off = 0;
  bool signal=false, radial=false, split=false;
  std::vector<int> in, out;
};
enum Signal { SG_GREEN, SG_YELLOW, SG_RED };

struct RoadMap {
  std::vector<Junction> node;
  std::vector<Road> road;
  std::vector<Lane> lane;
  std::vector<Block> block;
  int grid[AV_N][ST_HI + 1], join = -1;  // join: where the ramps meet the bridge
  std::vector<std::vector<int>> bin;
  static constexpr float BIN = 48;
  static const int BX = 82, BZ = 54;  // lanes hashed by where they pass

  static void seal(Lane &l) {
    l.d.assign(l.p.size(), 0);
    for (size_t k = 1; k < l.p.size(); k++) l.d[k] = l.d[k - 1] + len(l.p[k] - l.p[k - 1]);
    l.len = l.d.back();
  }
  vec3 at(int id, float s, vec3 *dir = nullptr) const {
    const Lane &l = lane[id];
    s = clampf(s, 0, l.len);
    size_t k = 1;
    while (k + 1 < l.p.size() && l.d[k] < s) k++;
    vec3 e = l.p[k] - l.p[k - 1];
    float L = l.d[k] - l.d[k - 1];
    if (dir) *dir = norm(e);
    return l.p[k - 1] + e * (L > 1e-4f ? (s - l.d[k - 1]) / L : 0);
  }
  static int binOf(float x, float z) {
    int a = (int)floorf((x - MAP_X0) / BIN), b = (int)floorf((z - MAP_Z0) / BIN);
    return a < 0 || b < 0 || a >= BX || b >= BZ ? -1 : b * BX + a;
  }
  // Nearest lane to a point; dir (optional) prefers lanes heading that way. Links are skipped unless asked for.
  int nearest(vec3 p, float *s = nullptr, vec3 dir = {0, 0, 0}, bool links = false, float maxD = 30) const {
    int best = -1;
    float bd = maxD, bs = 0;
    for (int dz = -1; dz <= 1; dz++)
      for (int dx = -1; dx <= 1; dx++) {
        int b = binOf(p.x + dx * BIN, p.z + dz * BIN);
        if (b < 0) continue;
        for (int id : bin[b]) {
          const Lane &l = lane[id];
          if (l.link && !links) continue;
          for (size_t k = 1; k < l.p.size(); k++) {
            vec3 e = l.p[k] - l.p[k - 1];
            float L2 = dot(e, e);
            if (L2 < 1e-6f) continue;
            float t = sat(dot(p - l.p[k - 1], e) / L2);
            float d = len(p - (l.p[k - 1] + e * t));
            if (dot(dir, dir) > 0 && dot(norm(e), dir) < .2f) d += 14;
            if (d < bd) {
              bd = d;
              best = id;
              bs = l.d[k - 1] + sqrtf(L2) * t;
            }
          }
        }
      }
    if (s) *s = bs;
    return best;
  }
  // Lanes passing within r of a point.
  void around(vec3 p, float r, std::vector<int> &out, bool links = false) const {
    static std::vector<uint32_t> seen;
    static uint32_t stamp = 0;
    seen.resize(lane.size(), 0);
    stamp++;
    out.clear();
    int a0 = (int)floorf((p.x - r - MAP_X0) / BIN), a1 = (int)floorf((p.x + r - MAP_X0) / BIN), b0 = (int)floorf((p.z - r - MAP_Z0) / BIN),
        b1 = (int)floorf((p.z + r - MAP_Z0) / BIN);
    for (int b = std::max(0, b0); b <= std::min(BZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(BX - 1, a1); a++)
        for (int id : bin[b * BX + a])
          if (seen[id] != stamp && (links || !lane[id].link)) {
            seen[id] = stamp;
            out.push_back(id);
          }
  }

  // ---- signals: a 44 s cycle, avenues first, set off along each avenue the way it runs, so a platoon can ride the greens ----
  static constexpr float CYCLE = 44, G_AV = 22, G_ST = 14, YEL = 3, ALLRED = 1;
  Signal light(int nd, int phase, float t) const {
    const Junction &j = node[nd];
    if (!j.signal) return SG_GREEN;
    float cycle=CYCLE+(j.radial?15.f:0)+(j.split?15.f:0);
    float q=fmodf(t+j.off,cycle);
    if(q<0)q+=cycle;
    if(phase>=2){
      q-=CYCLE+15.f*(phase-2);
      return q<0?SG_RED:q<11?SG_GREEN:q<14?SG_YELLOW:SG_RED;
    }
    if (phase == 1) q -= G_AV + YEL + ALLRED;
    if (q < 0) return SG_RED;
    float g = phase ? G_ST : G_AV;
    return q < g ? SG_GREEN : q < g + YEL ? SG_YELLOW : SG_RED;
  }
  // May people cross in front of traffic of this phase, and will they make it? (the other phase has the green)
  bool walk(int nd, int phase, float t, float need = 7) const {
    int green=phase==0?1:0;
    return light(nd,phase,t)==SG_RED&&light(nd,green,t)==SG_GREEN&&light(nd,green,t+need)!=SG_RED;
  }

  int addNode(vec3 p, float rx, float rz, bool sig) {
    Junction j;
    j.p = p;
    j.rx = rx;
    j.rz = rz;
    j.signal = sig;
    j.off = p.z / 13.f + (fabsf(p.x) > 1200 ? 9 : 0);
    node.push_back(j);
    return (int)node.size() - 1;
  }
  // Lays a stretch of road between two junctions and its lanes, trimmed back to the stop lines.
  void addRoad(const char *name, RoadKind k, std::vector<vec3> p, float hw, std::vector<float> fwd, std::vector<float> back, float spd, int a, int b) {
    Road r{name, k, std::move(p), hw, std::move(fwd), std::move(back), spd, a, b};
    int id = (int)road.size();
    road.push_back(r);
    const Road &q = road.back();
    // Trim once the fan of adjacent sidewalk corners is known.
    for (int s = 0; s < 2; s++) {
      const auto &of = s ? q.back : q.fwd;
      std::vector<vec3> c = q.p;
      int na = a, nb = b;
      if (s) {
        std::reverse(c.begin(), c.end());
        std::swap(na, nb);
      }
      int first = (int)lane.size();
      for (size_t k2 = 0; k2 < of.size(); k2++) {
        Lane l;
        l.road = id;
        l.idx = (int)k2;
        l.n0 = na;
        l.n1 = nb;
        l.spd = spd;
        std::vector<vec3> v = c;
        for (size_t m = 0; m < c.size(); m++) {
          vec3 d = norm(flat(c[std::min(m + 1, c.size() - 1)] - c[m ? m - 1 : 0]));
          v[m] = c[m] + vec3{-d.z, 0, d.x} * of[k2];
        }
        l.p=std::move(v);
        if (k2) {
          l.left = first + (int)k2 - 1;
          lane[first + k2 - 1].right = first + (int)k2;
        }
        node[na].out.push_back((int)lane.size());
        node[nb].in.push_back((int)lane.size());
        lane.push_back(l);
      }
    }
  }
  // Fastest way by car from a to b as points along the lanes, ends included. A few milliseconds: ask when the goal changes or every second or so, not every
  // tick. Empty when there is none.
  std::vector<vec3> route(vec3 a, vec3 b, vec3 heading = {0, 0, 0}) const {
    float sa = 0, sb = 0;
    int la = nearest(a, &sa, heading, true, 60), lb = nearest(b, &sb, {0, 0, 0}, false, 60);
    std::vector<vec3> out;
    if (la < 0) la = nearest(a, &sa, {0, 0, 0}, true, 90);
    if (la < 0 || lb < 0) return out;
    std::vector<float> best(lane.size(), 1e9f);
    std::vector<int> from(lane.size(), -1);
    typedef std::pair<float, int> Q;
    std::vector<Q> h;
    auto push = [&](float c, int id) {
      h.push_back({-c, id});
      std::push_heap(h.begin(), h.end());
    };
    auto cost = [&](int id) {
      const Lane &l = lane[id];
      return l.len / std::max(4.f, l.spd) + (l.link ? 1.f + (l.turn == 2 ? 9 : l.turn != 0) : 0);
    };
    bool direct = la == lb && sb >= sa;
    if (!direct) {
      best[la] = 0;
      push(0, la);
      while (!h.empty()) {
        std::pop_heap(h.begin(), h.end());
        float c = h.back().first;
        int id = h.back().second;
        h.pop_back();
        if (-c > best[id]) continue;
        if (id == lb && id != la) break;
        auto relax = [&](int n, float w) {
          if (n < 0) return;
          float d = -c + w;
          if (d < best[n] || (n == lb && n == la && from[n] < 0 && d > 0)) {
            best[n] = n == la ? best[n] : d;
            from[n] = id;
            if (n != la) push(d, n);
          }
        };
        for (int n : lane[id].next) relax(n, cost(id));
        if (!lane[id].link) {
          relax(lane[id].left, 1.5f);
          relax(lane[id].right, 1.5f);
        }
      }
      if (from[lb] < 0) return out;
    }
    std::vector<int> ids{lb};
    if (!direct)
      for (int id = from[lb]; id >= 0 && ids.size() < 4000; id = from[id]) {
        ids.push_back(id);
        if (id == la) break;
      }
    std::reverse(ids.begin(), ids.end());
    out.push_back(a);
    for (size_t k = 0; k < ids.size(); k++) {
      const Lane &l = lane[ids[k]];
      bool side = k + 1 < ids.size() && (ids[k + 1] == l.left || ids[k + 1] == l.right);
      float s0 = k ? 0 : sa, s1 = ids[k] == lb && k + 1 == ids.size() ? sb : l.len;
      if (side) s1 = std::max(s0, l.len * .4f);
      for (size_t j = 0; j < l.p.size(); j++)
        if (l.d[j] >= s0 && l.d[j] <= s1) out.push_back(l.p[j]);
    }
    out.push_back(b);
    return out;
  }
  // A through route follows its own stripe, including both lanes of each
  // chamfer of the Ring. A short bend is tangent to the two lane centrelines.
  void link(int a,int b,int nd,int turn) {
    const auto &in=lane[a],&out=lane[b];
    Lane l;
    l.link=true;l.turn=turn;l.n0=l.n1=nd;l.road=out.road;l.phase=in.phase;l.idx=out.idx;
    l.spd=turn==0?std::min(in.spd,out.spd):6.5f;
    const vec3 p=in.p.back(),q=out.p.front();
    const vec3 d=norm(p-in.p.front()),e=norm(out.p.back()-q);
    const auto det=[](vec3 x,vec3 y){return x.x*y.z-x.z*y.x;};
    const float sn=det(d,e),cs=clampf(dot(d,e),-1.f,1.f);
    auto point=[&](vec3 r){
      if(l.p.empty()){l.p.push_back(r);return;}
      vec3 start=l.p.back();float distance=len(r-start);
      if(distance<.025f)return;
      int count=std::max(1,int(ceilf(distance/6.f)));
      for(int k=1;k<=count;k++)l.p.push_back(start+(r-start)*(float(k)/count));
    };
    point(p);
    if(fabsf(sn)>.01f) {
      float u=det(q-p,e)/sn,v=det(d,q-p)/sn;
      const float sign=sn>0?1.f:-1.f;
      // The centre of a two-lane bend stays fixed as the radius changes.
      const float offset=road[in.road].fwd[in.idx];
      float R=turn==0?23.f-sign*offset:turn<0?13.5f:8.25f;
      const float tanHalf=fabsf(sn)/(1.f+cs);
      R=std::min(R,(std::min(u,v)-.35f)/tanHalf);
      if(R<4.8f)return;
      const vec3 begin=p+d*(u-R*tanHalf),side{-d.z,0,d.x};
      point(begin);
      const float sweep=acosf(cs);
      int steps=std::max(6,int(ceilf(sweep*R/1.35f)));
      for(int k=1;k<=steps;k++){
        float t=sweep*k/steps;
        point(begin+d*(R*sinf(t))+side*(sign*R*(1-cosf(t))));
      }
    }
    point(q);
    seal(l);
    l.next={b};
    lane[a].next.push_back(int(lane.size()));
    lane.push_back(std::move(l));
  }
  void connect(){
    for(int nd=0;nd<(int)node.size();++nd){
      const auto &j=node[nd];
      for(int a:j.in){
        const int from=lane[a].road;
        const vec3 d=norm(lane[a].p.back()-lane[a].p.front());
        for(int b:j.out){
          const int to=lane[b].road;
          if(from==to)continue;
          const vec3 e=norm(lane[b].p.back()-lane[b].p.front());
          const float cs=dot(d,e);
          if(cs<-.36f)continue; // take the block instead of a hairpin across a queue
          const bool through=cs>.999f || (cs>.35f&&!strcmp(road[from].name,road[to].name));
          const int turn=through?0:(d.x*e.z-d.z*e.x>0?1:-1);
          if(through ? lane[a].idx!=lane[b].idx :
             turn<0 ? (lane[a].left>=0||lane[b].left>=0) :
                      (lane[a].right>=0||lane[b].right>=0)) continue;
          link(a,b,nd,turn);
        }
      }
    }
  }
  // Survey lines in integer junction space. The corner chamfers and four rays
  // cut real block polygons. Consolidated lots remove the intervening road.
  struct Ray {int i,n,d; const char *name; bool ring;};
  inline static constexpr Ray cuts[]={
    {5,33,-1,"THE RING",true},{5,50,1,"THE RING",true},{21,33,1,"THE RING",true},{21,50,-1,"THE RING",true},
    {9,47,-1,"GARDEN RISE",false},{10,46,-1,"GARDEN RISE",false},{11,45,-1,"GARDEN RISE",false},{12,44,-1,"GARDEN RISE",false},
    {14,44,1,"SUNDIAL",false},{15,45,1,"SUNDIAL",false},{16,46,1,"SUNDIAL",false},{17,47,1,"SUNDIAL",false},{18,48,1,"SUNDIAL",false},
    {14,40,-1,"LUMEN",false},{15,39,-1,"LUMEN",false},{16,38,-1,"LUMEN",false},{17,37,-1,"LUMEN",false},
    {8,35,1,"KILN ROAD",false},{9,36,1,"KILN ROAD",false},{10,37,1,"KILN ROAD",false},
    {19,42,1,"SINTER",false},{20,43,1,"SINTER",false},{21,44,1,"SINTER",false},
    {7,46,1,"ORCHID",false},{8,47,1,"ORCHID",false},{9,48,1,"ORCHID",false}
  };
  struct Fold {int i,n;bool wide;};
  inline static constexpr Fold folds[]={
    {7,33,true},{10,34,true},{13,33,false},{14,35,true},{18,33,false},{19,34,true},
    {6,36,true},{11,35,false},{13,37,true},{20,37,true},
    {9,39,true},{20,39,false},{5,41,false},{8,41,false},{10,41,true},{17,41,true},
    {11,42,true},{15,41,false},{20,41,true},{5,44,true},{7,44,false},{10,44,true},
    {13,45,true},{18,44,false},{19,45,true},{6,46,false},{12,47,false},{19,48,false},
    {14,48,true},{16,48,false},{20,47,true},{7,49,true},{10,49,true},{13,50,true},{17,50,true},{20,49,true}
  };
  static bool reservedPlot(int i,int n) {
    return (i==0 && (n==38||n==39)) || (i<2 && n==43) || (i==10 && n==38)
        || (i==6 && n==34) || (i==17 && n==46) || (i==8 && n==38) || (i==14 && n==39);
  }
  static bool canalPlot(int i,int n) {return (n==43 && i>=5 && i<=11) || (n==36 && i>=16);}
  static bool tidalGap(int i,int n) { return (n==43 && (i==6||i==8||i==10)) || (n==36 && (i==18||i==20)); }
  static bool waterLink(int i,int n) {return (n==43 && i>=5 && i<=11)||(n==36 && i>=17);}
  static bool exists(int i,int n) {
    if (i<0||i>=AV_N||n<ST_LO||n>ST_HI) return false;
    if (i<3) return n>=37 && n<=45;
    if (i<5) return n>=40 && n<=42;
    return !((i==5||i==22)&&(n==33||n==51));
  }
  static void rayEnds(const Ray &c,vec2 &a,vec2 &b) {
    a={avX(c.i),stZ(c.n+(c.d<0))}; b={avX(c.i+1),stZ(c.n+(c.d>0))};
  }
  struct HStep {int a,b,nd,phase,rd;};
  std::vector<vec3> hFoot;
  std::vector<HStep> hStep;
  std::vector<std::vector<int>> hCross;
  int hPhase(int nd,vec3 d)const {
    if(fabsf(d.x*d.z)>.001f)return node[nd].split&&d.x*d.z<0?3:2;
    return fabsf(d.x)>.5f?1:0;
  }
  void hWalk() {
    struct Arm {int r,s,a=-1,b=-1; vec2 d; float h,theta;};
    std::vector<std::vector<Arm>> fan(node.size());
    std::vector<std::vector<int>> ends(road.size(),std::vector<int>(4,-1));
    for(int r=0;r<(int)road.size();r++){
      const Road &w=road[r];
      for(int s=0;s<2;s++){
        vec3 u=norm(w.p[1-s]-w.p[s]);
        fan[s?w.n1:w.n0].push_back({r,s,-1,-1,{u.x,u.z},w.hw+2.9f,atan2f(u.z,u.x)});
      }
    }
    hCross.resize(node.size());
    for(int nd=0;nd<(int)node.size();nd++){
      auto &arms=fan[nd];
      int axes=0;
      for(auto &a:arms)if(fabsf(a.d.x*a.d.y)>.001f)axes|=a.d.x*a.d.y>0?1:2;
      node[nd].split=axes==3;
      std::sort(arms.begin(),arms.end(),[](const Arm&a,const Arm&b){return a.theta<b.theta;});
      for(size_t j=0;j<arms.size();j++){
        Arm &a=arms[j],&b=arms[(j+1)%arms.size()];
        vec2 q{-a.d.y*a.h,a.d.x*a.h}, t{b.d.y,-b.d.x};
        float k=dot(t,a.d);
        if(fabsf(k)>.003f) q=q+a.d*((b.h-dot(t,q))/k);
        a.b=b.a=(int)hFoot.size();
        hFoot.push_back(node[nd].p+vec3{q.x,CURB,q.y});
      }
      // Cross at right angles, beyond the furthest sidewalk corner. Extend
      // the shorter walk to the landing, never diagonally across live lanes.
      for(const auto &a:arms){
        auto &r=road[a.r];
        const vec3 origin=node[nd].p+vec3{0,CURB,0};
        const vec3 f{a.d.x,0,a.d.y},right{-a.d.y,0,a.d.x};
        const float u=dot(hFoot[a.a]-origin,f),v=dot(hFoot[a.b]-origin,f);
        float at=std::max(7.7f,std::max(u,v));
        auto landing=[&](int corner,float side){
          vec3 pos=origin+f*at+right*(side*a.h);
          if(len(pos-hFoot[corner])<.75f)return corner;
          int id=(int)hFoot.size();
          hFoot.push_back(pos);
          hStep.push_back({corner,id,-1,0,a.r});
          return id;
        };
        int left=landing(a.a,-1),rightEnd=landing(a.b,1);
        r.stop[a.s]=at+2.55f;
        const int phase=hPhase(nd,f);
        ends[a.r][2*a.s]=left; ends[a.r][2*a.s+1]=rightEnd;
        hCross[nd].push_back((int)hStep.size());
        hStep.push_back({left,rightEnd,nd,phase,a.r});
      }
    }
    for(int r=0;r<(int)road.size();r++) {
      auto &e=ends[r];
      hStep.push_back({e[0],e[3],-1,0,r});
      hStep.push_back({e[1],e[2],-1,0,r});
    }
    // A public lane threads the night market. Split the real sidewalk links
    // instead of dropping separate, unreachable nodes on the plaza floor.
    auto splice=[&](vec3 p){
      for(size_t k=0;k<hStep.size();k++){
        HStep s=hStep[k];if(s.nd!=-1)continue;
        vec3 a=hFoot[s.a],b=hFoot[s.b],d=norm(b-a);
        float t=dot(p-a,d);
        if(t<=1||t>=len(b-a)-1||len(a+d*t-p)>.05f)continue;
        int n=(int)hFoot.size();
        hFoot.push_back(p);hStep[k].b=n;
        s.a=n;hStep.push_back(s);
        return n;
      }
      return -1;
    };
    for(auto c:{vec3{-907,220.3f,303.7f},vec3{508,933.3f,993.7f}}){
      int a=splice({c.x,CURB,c.y}),b=splice({c.x,CURB,c.z});
      if(a>=0&&b>=0)hStep.push_back({a,b,-2,0,-1});
    }
    int west=splice({-57.1f,CURB,249.6f}),north=splice({-2,CURB,221.9f}),south=splice({-2,CURB,302.1f});
    if(west>=0&&north>=0&&south>=0){
      int hub=(int)hFoot.size();
      hFoot.push_back({-2,CURB,249.6f});
      for(int v:{west,north,south})hStep.push_back({v,hub,-2,0,-1});
    }
  }
  // Strong connectivity for lanes (including legal merges), pedestrian graph
  // and dispatch network. Run after constructing these tables, before workers.
  static int hReach(const std::vector<std::vector<int>> &adj){
    std::vector<unsigned char> seen(adj.size());
    if(seen.empty())return 0;
    seen[0]=1;std::vector<int> q{0};
    for(size_t k=0;k<q.size();k++)
      for(int v:adj[q[k]])if(!seen[v]){seen[v]=1;q.push_back(v);}
    return (int)q.size();
  }
  bool halAudit(bool report=false) const {
    std::vector<std::vector<int>> walk(hFoot.size()),cars(lane.size()),back(lane.size()),streets(node.size());
    int dead=0;
    for(const HStep &e:hStep){walk[e.a].push_back(e.b);walk[e.b].push_back(e.a);}
    for(const Road &w:road){streets[w.n0].push_back(w.n1);streets[w.n1].push_back(w.n0);}
    for(const auto &a:streets)if(a.size()<2)dead++;
    for(int i=0;i<(int)lane.size();i++){
      const Lane&l=lane[i];cars[i]=l.next;
      if(l.next.empty()||l.len<.5f||!std::isfinite(l.len)) dead++;
      if(l.left>=0)cars[i].push_back(l.left);
      if(l.right>=0)cars[i].push_back(l.right);
      for(int j:cars[i])back[j].push_back(i);
    }
    int w=hReach(walk),a=hReach(cars),b=hReach(back),r=hReach(streets);
    bool ok=dead==0&&w==(int)hFoot.size()&&r==(int)node.size()&&a==(int)lane.size()&&b==a;
    if(report||!ok)fprintf(stderr,"Halcyon topology: %d streets / %d blocks; junctions %d/%d, foot %d/%d, drive %d/%d reverse %d, dead %d\n",
      (int)road.size(),(int)block.size(),r,(int)node.size(),w,(int)hFoot.size(),a,(int)lane.size(),b,dead);
    return ok;
  }
  // Append roads and lots separately, so established road, junction and parcel indices stay stable.
  void quayGrid(bool old,bool lots){
    static constexpr float ox[]={-1020,-940,-860,-780},oz[]={119,212,312,395};
    static constexpr float rx[]={320,460,579,690},rz[]={850,925,1002,1076};
    static const char *oxName[]={"BRASS ARCADE","CLOCKHOUSE RISE","HOLLOW STEPS"},
        *ozName[]={"TANNERY LANE","OLD TRAMWAY","FOUNDERS' WALK","COPPER MEWS"},
        *rxName[]={"HANGER LANE","ROPE WALK","WATERLINE","SUMP STEPS"},
        *rzName[]={"TARP ROW","THE CUT","SPLICER WAY"};
    const float *x=old?ox:rx,*z=old?oz:rz;
    constexpr float hw=5.4f;
    if(lots){
      for(int i=0;i<3;i++)for(int j=0;j<3;j++){
        float l=x[i]+hw,r=x[i+1]-(old&&i==2?avHW(5):hw);
        float a=z[j]+(!old&&!j?stHW(33):hw),b=z[j+1]-hw;
        block.push_back({int(block.size()),i,j,l,r,a,b,{{{l,a},{r,a},{r,b},{l,b}}},old?BK_OLD_TOWN:BK_ROOKERY});
      }
      return;
    }
    int id[4][4];
    for(int i=0;i<4;i++)for(int j=0;j<4;j++){
      int at=old?(i==3?grid[5][40-j]:!i&&!j?grid[4][40]:-1):(!j?grid[13+i][33]:-1);
      id[i][j]=at>=0?at:addNode({x[i],0,z[j]},hw,hw,true);
    }
    auto span=[&](int a,int b,const char *label,RoadKind kind){
      addRoad(label,kind,{node[a].p,node[b].p},hw,{2.22f},{2.22f},old?7.2f:6.7f,a,b);
    };
    for(int i=0;i<4;i++)for(int j=0;j<4;j++){
      if(j<3&&(!old||i!=3))span(id[i][j+1],id[i][j],old?oxName[i]:rxName[i],RK_AVENUE);
      if(i<3&&(old||j))span(id[i][j],id[i+1][j],old?ozName[j]:rzName[j-1],RK_STREET);
    }
  }
  void build(){
    for(auto &g:grid)for(int &v:g)v=-1;
    for(int i=0;i<AV_N;i++)for(int n=ST_LO;n<=ST_HI;n++)if(exists(i,n))
      grid[i][n]=addNode({avX(i),0,stZ(n)},avHW(i),stHW(n),true);
    auto run=[&](int a,int b,const char *name,RoadKind kind,float hw,bool ring=false,bool diag=false){
      bool wide=hw>=11;
      if(diag)node[a].radial=node[b].radial=true;
      std::vector<float> of=wide?std::vector<float>{2.35f,6.35f}:std::vector<float>{2.4f};
      addRoad(name,kind,{node[a].p,node[b].p},hw,of,of,ring?18.f:wide?15.f:kind==RK_AVENUE?13.f:11.f,a,b);
    };
    for(int i=0;i<AV_N;i++)for(int n=ST_LO;n<=ST_HI;n++)if(exists(i,n)){
      int a=grid[i][n];
      bool north=exists(i,n+1)&&!tidalGap(i,n), east=exists(i+1,n)&&((i!=2&&i!=4)||n==41);
      for(const auto &f:folds){
        if(f.wide&&i==f.i+1&&n==f.n)north=false;
        if(!f.wide&&i==f.i&&n==f.n+1)east=false;
      }
      if(north)run(a,grid[i][n+1],AV_NAME[i],waterLink(i,n)?RK_BRIDGE:RK_AVENUE,avHW(i),i==5||i==22);
      if(east) {
        bool causeway=i>=2&&i<=4&&n==41;
        run(a,grid[i+1][n],causeway?"THE SPAN":HAL_ST[n-ST_LO],causeway?RK_BRIDGE:RK_STREET,stHW(n),n==33||n==51);
      }
    }
    for(const auto &c:cuts)run(grid[c.i][c.n+(c.d<0)],grid[c.i+1][c.n+(c.d>0)],c.name,RK_STREET,c.ring?11.f:6.5f,c.ring,true);
    quayGrid(true,false);quayGrid(false,false);
    hWalk();
    for(auto &l:lane){
      auto &r=road[l.road];
      const int s=l.n0==r.n0?0:1;
      const vec3 d=norm(l.p.back()-l.p.front());
      const vec3 a=l.p.front()+d*r.stop[s],b=l.p.back()-d*r.stop[1-s];
      int count=std::max(1,int(ceilf(len(b-a)/22.f)));
      l.p.clear();
      for(int q=0;q<=count;q++)l.p.push_back(a+(b-a)*(float(q)/count));
      l.phase=hPhase(l.n1,d);
      seal(l);
    }
    connect();
    bin.assign(BX * BZ, {});
    for (int id = 0; id < (int)lane.size(); id++) {
      int last = -1;
      const Lane &l = lane[id];
      for (float s = 0; s <= l.len + 6; s += 6) {
        vec3 p = at(id, s);
        int b = binOf(p.x, p.z);
        if (b >= 0 && b != last && std::find(bin[b].begin(), bin[b].end(), id) == bin[b].end()) bin[b].push_back(id);
        last = b;
      }
    }
    for(int i=0;i<AV_N-1;i++)for(int n=ST_LO;n<ST_HI;n++){
      if(i==2||i==4||(i<5&&(!exists(i,n)||!exists(i,n+1))))continue;
      int ie=i+1,ne=n+1;bool skip=false;
      for(const auto &f:folds){
        if(i==f.i&&n==f.n){if(f.wide)ie++;else ne++;}
        if(i==f.i+f.wide&&n==f.n+(!f.wide))skip=true;
      }
      if(skip)continue;
      Block b{(int)block.size(),i,n,avX(i)+avHW(i),avX(ie)-avHW(ie),stZ(ne)+stHW(ne),stZ(n)-stHW(n),{},BK_CITY};
      Poly p{{b.x0,b.z0},{b.x1,b.z0},{b.x1,b.z1},{b.x0,b.z1}};
      if(canalPlot(i,n)){
        float top=n==43?-298.f:432.f,bot=n==43?-254.f:486.f;
        b.pad.push_back(clipPoly(p,{0,top},{0,-1}));
        b.pad.push_back(clipPoly(p,{0,bot},{0,1}));
      } else {
        for(const auto &c:cuts)if(c.i==i&&c.n==n){
          vec2 a,d;rayEnds(c,a,d);
          vec2 ray=norm(d-a),nn{-ray.y,ray.x};
          const float w=c.ring?11.f:6.5f;
          for(float s:{-1.f,1.f}){
            if(c.ring&&s!=(n==33?-1.f:1.f))continue;
            Poly q=clipPoly(p,a+nn*(s*w),nn*s);
            if(q.size()>=3&&fabsf(polyArea(q))>40)b.pad.push_back(q);
          }
        }
        if(b.pad.empty())b.pad.push_back(p);
      }
      block.push_back(b);
    }
    quayGrid(true,true);quayGrid(false,true);
    halAudit();
  }
  const Block *blockAt(float x,float z) const {
    for(const auto &b:block)if(x>=b.x0&&x<=b.x1&&z>=b.z0&&z<=b.z1)return &b;
    return nullptr;
  }
  // Street name under a point, for the HUD.
  const char *nameAt(vec3 p) const {
    int l = nearest(p, nullptr, {0, 0, 0}, false, 26);
    return l < 0 ? "" : road[lane[l].road].name;
  }
};
static RoadMap gMap;

// ---- printing for vehicles ---------------------------------------------------
// Plates, liveries, badges, dials and cracked glass, painted once into the shared atlas before the meshes are built.
