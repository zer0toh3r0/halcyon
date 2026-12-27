#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::streetMetal() {
  struct Pressing { float front,back,sill,kick,cut,tip; int blade,split; };
  static const Pressing dies[] = {
    {.020f,.030f,.033f,.016f,.38f,1.02f,0,3}, // fleet taxi
    {.021f,.037f,.024f,.026f,.22f,1.04f,0,1},
    {.022f,.028f,.029f,.048f,.55f,1.10f,0,2},
    {.030f,.045f,.050f,.049f,.27f,1.16f,4,3},
    {.029f,.042f,.048f,-.020f,.18f,1.03f,6,1},
    {.037f,.044f,.054f,.065f,.52f,1.12f,0,3},
    {.014f,.026f,.024f,.004f,.10f,.98f,0,1},
    {.043f,.057f,.042f,.012f,.28f,1.13f,0,2},
    {.026f,.020f,.022f,.034f,.60f,1.07f,0,2},
    {.036f,.013f,.024f,.025f,.54f,.98f,0,3},
    {.015f,.015f,.012f,.060f,.48f,1.05f,0,4},
    {.051f,.059f,.060f,.036f,.56f,1.17f,0,3},
    {.038f,.066f,.041f,.051f,.39f,1.08f,0,2},
    {.065f,.087f,.060f,.031f,.43f,1.23f,0,4},
    {.036f,.052f,.044f,.023f,.35f,1.06f,0,2},
    {.061f,.079f,.066f,.063f,.16f,1.13f,5,3}
  };
  const Pressing &die=dies[kind];
  const Finish gun=S(0x282e30,M_METAL,.31f,0,.61f), edge=S(0x72787a,M_METAL,.23f,0,.84f),
               ceramic=S(0x121619,M_RUBBER,.53f), bronze=S(0xb68d54,M_METAL,.27f,0,.72f);
  const bool work=kind==VK_TRUCK||kind==VK_BUS, race=quick(kind);
  // Blades parallel to the backlight, supported by two thin side rails.
  if(kind==VK_MUSCLE) {
    MB b(&o.body);
    for(int j=0;j<7;j++) {
      float h=.16f+.76f*j/7.f;
      int nseg=hi?16:6;
      auto point=[&](int i,float u){
        float z=1.84f*i/nseg-.92f;
        return sh.screen(true,z,h)+vec3{-.014f-u*(.065f+.025f*(1-z*z)),.009f+.012f*u,0};
      };
      for(int i=0;i<nseg;i++){
        vec3 a=point(i,0),d=point(i+1,0),e=point(i+1,1),c=point(i,1);
        b.st=gun; b.quad(a,c,e,d); b.st=ceramic; b.quad(d,e,c,a);
        b.st=trim; b.cyl(c,e,.004f,.004f,5,false);
      }
    }
    for(float z:{-.91f,.91f}){
      b.st=gun;
      for(int k=0;k<8;k++){
        auto r=[&](int i){return sh.screen(true,z,.055f+.113f*i)+vec3{-.009f,.009f,0};};
        b.cyl(r(k),r(k+1),.012f,.012f,6,false);
      }
    }
  }
  // Rolled rocker with a bright machined return and a rising air channel ahead of the rear tyre.
  if(!work) for(float side:{-1.f,1.f}){
    float a=sh.d.axR+sh.d.ra_(true)+.055f, f=sh.d.axF-sh.d.ra_(false)-.055f;
    if(f-a<.25f)continue;
    MB b(&o.body);
    int sections=hi?54:16;
    auto skirt=[&](int j,int ring) {
      float t=float(j)/sections, fade=smooth(0,.14f,t)*smooth(1,.86f,t);
      float kick=(race?.042f:.026f)*smooth(.28f,0,t);
      float off=die.sill*(.42f+.58f*fade);
      const vec2 section[]={{.068f+kick,-.009f},{.058f+kick,.010f},{.015f,off},{.006f,off+.003f},{-.017f,off},{-.025f,-.025f}};
      vec2 e=section[ring];
      vec3 p=sh.skin(sh.uOf(lerpM(a,f,t)),sh.d.y0+e.x,e.y);p.z*=side;return p;
    };
    for(int j=0;j<sections;j++)for(int k=0;k<5;k++){
      b.st=k==0?paint:k==2?(kind==VK_MUSCLE||kind==VK_LIMO?bronze:edge):k==1?gun:ceramic;
      vec3 p=skirt(j,k),q=skirt(j+1,k),r=skirt(j+1,k+1),u=skirt(j,k+1);
      if(side>0)b.quad(u,r,q,p);else b.quad(p,q,r,u);
    }
  }
  // A continuous offset field widens each shoulder and tucks in the waist.
  // Transform normals by the inverse transpose of the local deformation.
  auto offset=[&](vec3 p){
    float r=p.x-sh.d.axR,f=p.x-sh.d.axF,z=fabsf(p.z)/s.half.z;
    float c=smooth(.49f,.95f,z)*smooth(sh.d.y0-.05f,.43f,p.y)*smooth(1.09f,.69f,p.y);
    float delta=die.back*expf(-r*r*2.7f)+die.front*expf(-f*f*3.2f);
    float dz=c*(delta-.015f*smooth(.28f,.55f,p.y)*smooth(.75f,.54f,p.y));
    if(sh.d.formed){
      float dy=std::max(0.f,p.y-sh.d.wy), e=sqrtf(std::min(r*r,f*f)+dy*dy)-sh.d.ra;
      float uniform=(fabsf(r)<fabsf(f)?die.back:die.front)*smooth(.53f,.93f,z);
      dz=lerpM(dz,uniform,1-smooth(.014f,.19f,e));
    }
    return (p.z>0?1.f:-1.f)*dz;
  };
  auto form=[&](Mesh &m){
    for(auto &v:m.v){
      vec3 p=v.p;if(p.y>=1.09f||fabsf(p.z)<s.half.z*.48f)continue;
      float f=offset(p);
      vec3 g=vec3{offset(p+vec3{.002f,0,0})-f,offset(p+vec3{0,.002f,0})-f,offset(p+vec3{0,0,.002f})-f}*500.f;
      v.n=norm(v.n-g*(v.n.z/(1+g.z)));
      v.p.z+=f;
    }
  };
  form(o.body); form(o.guts); for(auto &m:o.club)form(m);
  for(auto &m:o.part)form(m);
  for(auto &m:o.pane)form(m);
  for(auto &m:o.dpane)form(m);
  for(auto &m:o.lit)form(m);
  o.head.z+=offset(o.head);o.tail.z+=offset(o.tail);
  for(auto &p:o.pivot)p.z+=offset(p);
}

void CarBuild::coachQuarter(float tail,const Edge &e) {
  const CarDef &c=sh.d;
  const float cut=c.axR+.349f*c.ra;
  const float limit=acosf(.349f), level=low(cut);
  const float start=(c.yb-c.wy)/c.ra;
  const float a0=start<0?start:asinf(std::min(start,.99f));
  both(o.body,[&](Pen &k){
    k.m.st=paint;
    const auto H=rows(),U=lin(0,1,hi?10:4);
    // Terminate the ordinary arch columns before they reach the door.
    // No horizontal shift is applied at the tyre tangent.
    k.grid(cols(tail,cut),H,[&](float x,float v){
      float u=sh.uOf(x);
      return sh.tub(u,row(u,low(x),v));
    },8);
    // This part has a circular left edge and a swept right edge.
    auto V=lin(std::max(a0,0.f),limit,hi?31:13);
    if(a0<0.f){V.insert(V.begin(),a0*.5f);V.insert(V.begin(),a0);}
    k.grid(U,V,[&](float u,float a){
      float y=c.wy+c.ra*(a<0?a:sinf(a));
      float lip=c.axR+c.ra*cosf(std::max(0.f,a));
      return sh.side(lerpM(lip,e(y),u),y);
    },2,nullptr,.015f);
    // Continue up to the shoulder. The entire bottom row coincides
    // with the last row of the previous patch, including both ends.
    k.grid(U,H,[&](float t,float v){
      vec2 p=coachShut([&](float y){return lerpM(cut,e(y),t);},v,level);
      return sh.tub(p.x,p.y);
    },2|8,nullptr,.015f);
  });
}

void CarBuild::jamb(const Edge &e) {
  both(o.body, [&](Pen &k) {
    if(separateCoachQuarter() && fabsf(e(.34f)-sh.d.axR)<.60f){
      k.m.st=S(0x12171a,M_PLAIN,.63f);
      auto H=rows();H.back()=.97f;
      k.grid({-.013f,0,.013f},H,[&](float t,float v){
        vec2 q=coachShut([&](float y){return e(y)+t;},v,sh.d.yb);
        return sh.skin(q.x,q.y,-.014f);
      });
      return;
    }
    k.m.st = S(paint.col * .22f, M_CARPAINT, .5f);
    k.grid({-.05f, .05f}, hi ? Cuts{0, .3f, .6f, .75f, .97f} : Cuts{0, .7f, .97f}, [&](float a, float v) {
      vec2 q = shut([&](float w) { return e(w) + a; }, v, 0);
      return sh.skin(q.x, q.y, -.024f);
    });
  });
}

void CarBuild::wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi) {
  both(d, [&](Pen &k) {
    k.m.st = paint;
    float xe = e(.9f), far = .35f;
    k.grid(
        cols(x0, x1), rows(),
        [&](float x, float v) {
          float f = sat(1 - (atHi ? x1 - x : x - x0) / far);
          vec2 q = shut([&](float w) { return x + (e(w) - xe) * f; }, v, 0);
          return sh.tub(q.x, q.y);
        },
        (atHi ? 2 : 1) | 8);
  });
}

void CarBuild::lipAndWell(Mesh &d, bool rear) {  // rolled edge of the arch and the liner behind it
  const CarDef &c = sh.d;
  float ax = rear ? c.axR : c.axF, zi = s.track - s.wheelW * .5f - .13f;
  both(d, [&](Pen &k) {
    float span=c.wy-c.y0;
    Cuts arc=lin(0,PI,hi?72:22);
    arc.insert(arc.begin(),{-1.f,-.66f,-.33f});
    arc.insert(arc.end(),{PI+.33f,PI+.66f,PI+1.f});
    auto P=[&](float a,float t){
      float theta=clampf(a,0,PI), dy=fabsf(theta-a);
      float rad=c.ra+(c.formed?-.003f:-.001f);
      float x=ax+cosf(theta)*rad, y=c.wy+sinf(theta)*rad-dy*span;
      float z=sh.side(x,y).z;
      vec3 p={x,y,lerpM(z-.002f,zi,t)};
      if (kind==VK_SPORT&&!rear) p.y=std::min(p.y,sh.topY(p.x,p.z)-.013f);
      return p;
    };
    k.m.st=S(0x0b0c0f,M_PLAIN,.93f);
    // The well faces inward around the tire, the back plate faces out.
    k.hy=c.wy+1.6f;
    k.grid(arc,hi?Cuts{0,.052f,.13f,.61f,1}:Cuts{0,1},P);
    k.hy=c.wy;
    k.grid(arc,{0,1},[&](float a,float t){
      vec3 p=P(a,1);
      p.x=lerpM(p.x,ax,t);p.y=lerpM(p.y,c.y0,t);
      return p;
    });
  });
}

void CarBuild::rocker(Mesh &d, Finish f) {
  const CarDef &c = sh.d;
  both(d, [&](Pen &k) {
    k.m.st = f;
    k.grid(
        cuts(c.axR + c.ra, c.axF - c.ra, step), hi ? Cuts{0, .5f, 1} : Cuts{0, 1}, [&](float x, float v) { return sh.side(x, lerpM(c.y0, c.yb - .004f, v)); },
        4 | 8, nullptr, .05f);
  });
}

void CarBuild::door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY) {
  const float g = .0035f;
  jamb(e0);
  jamb(e1);
  pair(o.part[f ? VP_DOOR_RL : VP_DOOR_FL], o.part[f ? VP_DOOR_RR : VP_DOOR_FR], [&](Pen &k) {
    auto at = [&](float a, float v, float off) {
      auto edge=[&](float w){return lerpM(e0(w)+g,e1(w)-g,a);};
      vec2 q=(f&&separateCoachQuarter())?coachShut(edge,v,sh.d.yb+.003f):shut(edge,v,.003f);
      return off ? sh.skin(q.x, q.y, off) : sh.tub(q.x, q.y);
    };
    float L = e1(.6f) - e0(.6f);
    k.m.st = paint;
    k.grid(lin(0, 1, std::max(2, (int)(L / step + .5f))), rows(), [&](float a, float v) { return at(a, v, 0); }, hi ? 15 : 0);
    if (!hi) return;
    k.in = true;
    k.m.st = inner;
    auto card = [&](float a, float v) {
      vec3 p = at(a, v * .84f, 0);
      p.z -= .055f + .02f * smooth(.45f, .50f, v) - .035f * smooth(.52f, .56f, v) * smooth(.66f, .62f, v);
      return p;
    };
    k.grid(lin(.02f, .98f, 7), {0, .2f, .44f, .5f, .53f, .57f, .61f, .65f, .8f, 1}, card);
    k.in = false;
    {
      vec3 a = card(.05f, 0), b = card(.05f, 1);
      (void)a;
      vec3 b2 = card(.95f, 1);
      k.m.st = trim;
      k.m.quad(b, b2, at(.95f, .985f, 0), at(.05f, .985f, 0));
    }
    k.m.st = alu;
    vec3 h = card(.78f, .72f);
    k.m.box(h - vec3{0, 0, .012f}, {.045f, .012f, .010f});
    k.m.st = trim;
    k.m.box(card(.35f, .55f) - vec3{0, 0, .03f}, {L * .22f, .02f, .03f});
    handle(k, handleX, handleY);
  });
}

void CarBuild::handle(Pen &k, float x, float y) {
  mat4 K = k.m.X;
  k.m.X = on(sh.uOf(x), y);
  k.m.st = S(0x0a0a0b, M_PLAIN, .8f);
  k.m.box({0, 0, .001f}, {.085f, .026f, .002f});
  k.m.st = handleF;
  k.m.roundBox({-.004f, .008f, .014f}, {.078f, .011f, .009f}, .006f);
  k.m.st = chrome;
  k.m.cyl({.105f, .006f, 0}, {.105f, .006f, .005f}, .010f, .009f, 8);
  k.m.X = K;
}

void CarBuild::strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f) {
  k.m.st = f;
  if (!hi) {
    k.grid({xa, xb}, {y - h * .5f, y + h * .5f}, [&](float x, float w) { return sh.side(x, w, off); });
    return;
  }
  k.grid(cuts(xa, xb, .22f), {0, 1, 2, 3}, [&](float x, float t) {
    static const float yy[] = {-.5f, -.36f, .36f, .5f}, oo[] = {.001f, 1, 1, .001f};
    float a = clampf(t, 0, 3);
    int i = std::min(2, (int)a);
    a -= i;
    return sh.side(x, y + h * lerpM(yy[i], yy[i + 1], a), off * lerpM(oo[i], oo[i + 1], a));
  });
}

void CarBuild::chin(bool rear, float y0, float y1, Finish f) {  // dark valance under a bumper
  float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .02f;
  both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
    k.m.st = f;
    k.grid(cuts(0, te, step), {y0, y1}, [&](float t, float w) {
      float in = .004f + .05f * (y1 - w) / (y1 - y0);
      return rear ? B(t, w, in) : this->F(t, w, in);
    });
  });
}

void CarBuild::wipers() {  // Cut the rubber to fit the pane and bake its travel while the car is being built.
  const float hand = -driverSide(kind);  // Build in driver-local coordinates, including the pane's actual triangle diagonals.
  Mesh w;
  Pen k(&w);
  const Mesh &g = o.pane[VP_GLASS_F];
  const vec3 up = norm(sh.screen(false, 0, .24f) - sh.screen(false, 0, 0)), out{up.y, -up.x, 0};
  const Finish frame = S(0x1d2023, M_PLAIN, .47f), arm = S(0x131518, M_PLAIN, .48f);
  const float span = kind == VK_TRUCK ? .62f : kind == VK_S2000 ? .50f : kind == VK_NSX ? .54f : .52f;
  o.sweep.resize((sweepSteps + 1) * (LN + 1));
  std::vector<vec3> path;
  path.reserve(192);
  auto point = [&](size_t i) {
    vec3 p = g.v[g.i[i]].p;
    p.z *= hand;
    return p;
  };
  auto cut = [&](vec3 a, vec3 b) {
    path.clear();
    const float slope = dot(b - a, up) / (b.z - a.z);
    auto side = [&](vec3 p) { return dot(p - a, up) - (p.z - a.z) * slope; };
    for (size_t i = 0; i < g.i.size(); i += 3) {
      vec3 p = point(i + 2);
      for (int j = 0; j < 3; j++) {
        const vec3 q = point(i + j);
        const float d = side(p), e = side(q);
        if ((d < 0) != (e < 0)) path.push_back(lerpM(p, q, d / (d - e)));
        p = q;
      }
    }
    std::sort(path.begin(), path.end(), [](vec3 p, vec3 q) { return p.z < q.z; });
  };
  auto glass = [&](float u) {
    for (size_t i = 1; i < path.size(); i++)
      if (path[i].z >= u && path[i].z > path[i - 1].z)
        return lerpM(path[i - 1], path[i], sat((u - path[i - 1].z) / (path[i].z - path[i - 1].z)));
    return path.back();
  };
  for (int side : {0, 1}) {
    const float z = side ? .066f : .020f - span;
    auto onPane = [&](float t, float h) { return sh.screen(false, (z + t * span) / sh.G(0, h).z, h); };
    const vec3 a = onPane(0, .080f), b = onPane(1, .120f);
    cut(a, b);
    if (path.size() < 2) continue;
    auto at_ = [&](float t) { return glass(z + t * span); };
    std::vector<Ring> blade;
    blade.reserve(LN);
    auto section = [&](vec3 p) {
      // Keep the parked contour. Subdivide long, straight facets so the lip can flex over other facets as it turns.
      vec3 c = p + out * .0049f, prev = blade.empty() ? c : blade.back().c;
      int n = honda(kind) ? 1 : std::max(1, (int)ceilf((c.z - prev.z) / (kind == VK_TRUCK ? .009f : .014f)));
      for (int i = 1; i <= n; i++)
        blade.push_back({i == n ? c : lerpM(prev, c, (float)i / n), out * .0046f, up * .0032f, rubber.col, rubber.mat, rubber.rough});
    };
    section(at_(0));
    for (vec3 p : path)
      if (p.z > blade.back().c.z + .00008f && p.z < z + span - .00008f) section(p);
    section(at_(1));
    const size_t first = w.v.size();
    k.m.st = rubber;
    k.m.loft(blade.data(), (int)blade.size(), 6);
    // Two pressure bridges, hinged at the saddle of the arm.
    k.m.st = frame;
    const vec3 saddle = at_(.5f) + out * .025f;
    for (float sign : {-1.f, 1.f}) {
      const float t = .5f + sign * .255f;
      const vec3 hinge = at_(t) + out * .017f;
      for (float u : {t - .16f, t + .16f}) k.bar(at_(u) + out * .008f, hinge, .0045f, .0024f, out);
      k.bar(hinge, saddle, .0055f, .003f, out);
      k.m.cyl(hinge - up * .007f, hinge + up * .007f, .0045f, .0045f, 6);
    }
    k.m.st = arm;
    const vec3 pivot = onPane(-.065f / span, .018f), elbow = at_(.185f) + out * .029f - up * .032f;
    k.bar(pivot + out * .023f, elbow, .009f, .0048f, out);
    k.bar(elbow, saddle + out * .005f, .0056f, .0032f, out);
    k.m.cyl(saddle - up * .009f, saddle + up * .009f, .0065f, .0065f, 8);
    // Columns 0,1 describe the spindles. Column 2 rotates the arm root without lift. Each subsequent column follows a rubber section.
    if (blade.size() + 3 <= LN + 1) {
      o.sweep[side] = {up.x, up.y, hand * pivot.z, dot(pivot, up) - drop() * up.y};
      bool valid = true;
      for (int j = 0; j <= sweepSteps; j++) {
        const float angle = (70.f * PI / 180.f) * j / sweepSteps, sn = sinf(angle), cs = cosf(angle);
        auto turn = [&](vec3 p) {
          const float x = p.z - pivot.z, y = dot(p - pivot, up);
          return pivot + vec3{0, 0, cs * x - sn * y} + up * (sn * x + cs * y);
        };
        cut(turn(a), turn(b));
        if (path.size() < 2 || path.front().z > turn(a).z || path.back().z < turn(b).z) {
          valid = false;
          break;
        }
        vec4 *row = &o.sweep[j * (LN + 1)];
        row[2] = {0, 0, hand * sn, cs};
        for (size_t i = 0; i < blade.size(); i++) {
          vec4 &v = row[3 + i];
          const vec3 p = blade[i].c - out * .0049f;
          (side ? v.y : v.x) = j ? dot(glass(turn(p).z) - p, out) + .00010f : 0;  // 0.1 mm for interpolation across facets
          v.z = hand * sn;
          v.w = cs;
        }
      }
      // Unused colour alpha identifies the left/right mechanism. UV addresses the shared table, including the pressure frame and arm.
      for (size_t i = first; valid && i < w.v.size(); i++) {
        Vtx &v = w.v[i];
        size_t t = 1;
        while (t + 1 < blade.size() && blade[t].c.z < v.p.z) ++t;
        float col = 2 + t + sat((v.p.z - blade[t - 1].c.z) / (blade[t].c.z - blade[t - 1].c.z));
        v.c[3] = (uint8_t)side;
        v.uv = {v.p.z < z - .03f ? 2.f : col, (float)vehicleSweepRow(kind)};
      }
    }
    k.m.cyl(pivot - out * .020f, pivot + out * .026f, .017f, .012f, 10);
    k.m.st = frame;
    k.m.cyl(pivot + out * .026f, pivot + out * .029f, .0085f, .008f, 6);
  }
  addMesh(o.body, w, hand < 0);
}

void CarBuild::bench(Mesh &d, vec3 hip, float w, Finish f) {
  if (w > .4f)
    rearBench(d, hip, w, f, .38f, .43f, true);
  else
    seat(d, hip, w, f, .30f, .29f, true);
}

void CarBuild::underside(float yp, float xh, float xt, float w) {  // pan, sills, axles, exhaust
  MB m(&o.body);
  m.st = pan;
  const CarDef &c = sh.d;
  float xa = c.axF - c.ra - .02f, xb = c.axR + c.ra + .02f, zi = s.track - s.wheelW * .5f - .13f;
  m.bbox({xb, yp, -w}, {xa, yp + .04f, w});
  m.bbox({xa, yp + .02f, -zi}, {xh, yp + .06f, zi});
  m.bbox({xt, yp + .06f, -zi}, {xb, yp + .10f, zi});
  m.box({(xt + c.axR - c.ra) * .5f, yp + .12f, 0}, {(c.axR - c.ra - xt) * .5f, .10f, w * .85f});
  if (!hi) return;
  m.st = S(0x2a2826, M_METAL, .6f, 0, .3f);
  m.cyl({c.axR, c.wy, -s.track + .1f}, {c.axR, c.wy, s.track - .1f}, .045f, .045f, 8);
  m.ball({c.axR, c.wy, 0}, {.13f, .12f, .15f}, 10, 6);
  m.cyl({c.axF, c.wy, -s.track + .1f}, {c.axF, c.wy, s.track - .1f}, .035f, .035f, 8);
  m.cyl({c.axR + .1f, c.wy + .02f, 0}, {c.axF - .3f, yp + .08f, 0}, .04f, .04f, 8);
  m.st = S(0x4a4238, M_METAL, .55f, 0, .35f);
  // Route the low cars' pipes in the floor tunnel, above their specified ground clearance.
  const float gap = kind == VK_S2000 ? .130f : kind == VK_PRELUDE || kind == VK_PRELUDE_R ? .145f : .135f;
  const float hs = c.fine ? .032f : .055f, ye = c.fine ? gap + hs : yp - .01f;
  m.cyl({c.axF - .4f, ye, .22f}, {c.axR + .5f, ye, .22f}, .028f, .028f, 8);
  m.roundBox({c.axR + .75f, ye, .25f}, {.30f, hs, .11f}, .03f);
}

void CarBuild::antenna(vec3 p, float L, vec3 lean) {
  if (!hi) return;
  MB m(&o.body);
  m.st = rubber;
  m.cyl(p, p + vec3{0, .02f, 0}, .012f, .008f, 8);
  m.st = chrome;
  m.cyl(p, p + norm(lean) * L, .0025f, .0015f, 5);
}

void CarBuild::engineBay(float x0, float x1, float w, float y0, float yt, int cyl, unsigned cover) {
  if (!hi) return;
  MB m(&o.guts);
  m.st = pan;
  m.bbox({x0, y0, -w}, {x1, y0 + .02f, w});
  m.bbox({x0 - .01f, y0, -w}, {x0 + .01f, yt, w});
  m.st = S(paint.col * .35f, M_PLAIN, .7f);
  for (float q_ : {-1.f, 1.f}) {
    m.bbox({x0, y0, q_ * w - .01f}, {x1, yt - .03f, q_ * w + .01f});
    m.cyl({(x0 + x1) * .5f, y0, q_ * (w - .08f)}, {(x0 + x1) * .5f - .03f, yt - .05f, q_ * (w - .11f)}, .09f, .07f, 12);
  }
  float xc = lerpM(x0, x1, .45f), L = std::min(.62f, (x1 - x0) * .62f);
  m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
  m.roundBox({xc, y0 + .20f, 0}, {L * .5f, .18f, .26f}, .04f);
  m.st = S(cover, M_METAL, .35f, 0, .2f);
  for (float q_ : {-1.f, 1.f}) {
    m.roundBox({xc, y0 + .42f, q_ * .19f}, {L * .48f, .045f, .075f}, .02f);
    for (int i = 0; i < cyl / 2; i++) {
      float x = lerpM(xc - L * .4f, xc + L * .4f, (i + .5f) / (cyl / 2));
      m.st = S(0x9a5a22, M_PLAIN, .6f);
      m.cyl({x, y0 + .44f, q_ * .27f}, {x + .02f, y0 + .52f, q_ * .10f}, .008f, .008f, 6);
      m.st = S(0x5a4a3c, M_METAL, .6f, 0, .4f);
      m.cyl({x, y0 + .30f, q_ * .27f}, {x, y0 + .20f, q_ * .36f}, .022f, .026f, 8);
    }
    m.st = S(cover, M_METAL, .35f, 0, .2f);
  }
  m.st = S(0x141516, M_PLAIN, .5f);
  m.cyl({xc, y0 + .47f, 0}, {xc, std::min(yt - .02f, y0 + .55f), 0}, .17f, .17f, 20);
  m.st = chrome;
  m.cyl({xc, std::min(yt - .02f, y0 + .55f), 0}, {xc, std::min(yt - .015f, y0 + .56f), 0}, .13f, .02f, 16);
  m.st = S(0x1a1a1c, M_PLAIN, .6f);
  m.roundBox({x0 + .28f, y0 + .40f, w - .2f}, {.12f, .10f, .09f}, .015f);
  m.st = S(0xb02018, M_PLAIN, .5f);
  m.box({x0 + .22f, y0 + .515f, w - .2f}, {.02f, .012f, .02f});
  m.st = S(0xd8dcd0, M_PLAIN, .4f);
  m.roundBox({x0 + .22f, y0 + .42f, -w + .18f}, {.10f, .09f, .08f}, .02f);
  m.st = S(0x1c1d1e, M_PLAIN, .7f);
  m.box({x1 - .10f, y0 + .24f, 0}, {.03f, .22f, w * .8f});
  m.st = S(0x0c0c0d, M_PLAIN, .7f);
  m.tube({{x1 - .12f, y0 + .42f, .2f}, {xc + L * .55f, y0 + .46f, .16f}, {xc + L * .4f, y0 + .44f, .08f}}, .025f, 8);
  m.tube({{x1 - .12f, y0 + .12f, -.22f}, {xc + L * .55f, y0 + .15f, -.18f}}, .025f, 8);
  m.cyl({xc + L * .5f + .06f, y0 + .25f, 0}, {xc + L * .5f + .07f, y0 + .25f, 0}, .17f, .17f, 16);
}

void CarBuild::boot(float x0, float x1, float w, float y0, float yt) {
  if (!hi) return;
  MB m(&o.guts);
  m.st = S(0x25272a, M_CLOTH, .95f);
  m.bbox({x0, y0, -w}, {x1, y0 + .02f, w});
  for (float q_ : {-1.f, 1.f}) m.bbox({x0, y0, q_ * w - .01f}, {x1, yt - .03f, q_ * w + .01f});
  m.bbox({x1 - .02f, y0, -w}, {x1, yt, w});
  m.bbox({x0, y0, -w}, {x0 + .02f, yt - .2f, w});
  m.st = rubber;
  m.cyl({lerpM(x0, x1, .5f), y0 + .02f, .3f}, {lerpM(x0, x1, .5f), y0 + .16f, .3f}, .30f, .30f, 20);
  m.st = S(0x8f959a, M_METAL, .3f, 0, .8f);
  m.cyl({lerpM(x0, x1, .5f), y0 + .16f, .3f}, {lerpM(x0, x1, .5f), y0 + .165f, .3f}, .19f, .19f, 16);
  m.st = S(0xa02018, M_PLAIN, .5f);
  m.roundBox({lerpM(x0, x1, .4f), y0 + .1f, -.4f}, {.12f, .08f, .16f}, .02f);
}

void CarBuild::silhouette(Mesh &d) {
  const CarDef &c = sh.d;
  both(d, [&](Pen &k) {
    k.m.st = paint;
    k.grid(lin(0, sh.L, 16), {0, 1, 2},
           [&](float u, float v) { return sh.tub(u, v < 1 ? lerpM(c.y0 + .06f, sh.sh(u) - c.rs, v) : lerpM(sh.sh(u) - c.rs, sh.wTop(u), v - 1)); });
    k.m.st = S(0x12171a, M_METAL, .08f, 0, .5f);
    if (kind != VK_S2000) k.grid({.03f, .5f, .97f}, {0, .9f}, [&](float a, float h) { return sh.G(a, h); });
    k.m.st = dark;
    for (float x : {c.axF, c.axR}) k.m.box({x, c.wy, s.track + .02f}, {s.wheelR * .82f, s.wheelR * .9f, s.wheelW * .5f}, 1 | 2 | 16);
  });
  Pen k(&d);
  k.hy = 0;
  k.m.st = paint;
  if (kind == VK_NSX) k.m.st = S(0x08090a, M_PLAIN, .2f);
  if (kind == VK_S2000) {
    k.m.st = S(0x141415, M_CLOTH, .9f);
    k.grid({.50f, -1.18f}, {-.72f, .72f}, [&](float x, float z) { return vec3{x, .80f, z}; });
  } else
    k.grid({0, .5f, 1}, {-1, 0, 1}, [&](float a, float b) { return sh.roof(a, b); });
  for (int r = 0; r < 2; r++) {
    k.m.st = S(0x12171a, M_METAL, .08f, 0, .5f);
    if (!r || kind != VK_S2000) k.grid({-1, 0, 1}, {0, 1}, [&](float b, float h) { return sh.screen(r, b, h); });
    if (!hasLid[r]) continue;
    k.m.st = paint;
    auto f = lid(r, r ? -s.half.x + .3f : s.half.x - .34f, r ? c.C[0].x : c.A[0].x, r ? -c.bowR : c.bowF, 0);
    k.grid({0, 1}, {-1, 0, 1}, f);
  }
  extras(d);
  if (drop() > 0)
    for (Vtx &v : d.v) v.p.y -= drop();
}

} // namespace HAL
