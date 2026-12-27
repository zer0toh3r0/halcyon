#include "vehicles/Builder.hpp"
namespace HAL {
void CarBuild::roofLamp(vec3 p) {
  MB m(&o.body);
  m.st = trim;
  m.box(p + vec3{0, .008f, 0}, {.07f, .016f, .22f});
  m.st = S(0xf4f0e0, M_PLAIN, .4f);
  m.roundBox(p + vec3{0, .085f, 0}, {.055f, .068f, .19f}, .02f);
  for (int q_ : {1, -1})
    for (int e = 0; e < 2; e++) {
      mat4 X = mTrans(p + vec3{q_ * (e ? .0585f : .0565f), .085f, 0}) * mQuat(qbasis({0, 0, (float)-q_}, {0, 1, 0}));
      if (e) {
        MB l(&o.lit[LT_ROOF]);
        flag(l, X, .36f, .115f, CarSigns::cabRoof[0], .32f);
      } else
        flag(m, X, .36f, .115f, CarSigns::cabRoof[0], .02f);
    }
}

void CarBuild::police() {
  if(hi) pane=S(0x1b2b3c,M_PANE,.047f,0,.28f);
  seatF = S(0x22262e, M_CLOTH, .7f);
  bigSedan(paint, trim, true);
  mirrors(.805f,1.04f,trim,{.064f,.063f,.11f},true);
  saloonCoach();
  patrolEquipment();


































































}

void CarBuild::limo() {
  seatF = S(0x48322b, M_PLAIN, .5f);
  inner = S(0x412c24, M_CLOTH, .85f);
  bigSedan(paint, trim, false);
  const Edge a = line(2.475f, 2.485f), b = line(1.30f, 1.28f), c = line(-1.46f, -1.48f), d = line(-2.315f, -2.52f, .3f, .95f, .02f);
  side4(a, b, c, d, 3.65f, -3.71f, trim);
  both(o.body, [&](Pen &k) {
    k.m.st = paint;
    k.grid(
        cuts(-1.455f, 1.285f, step), rows(),
        [&](float x, float v) {
          float u = sh.uOf(x);
          return sh.tub(u, row(u, sh.d.yb, v));
        },
        3 | 8);
  });
  Finish keep = pane;
  if (hi) pane = S(0x171b23, M_PANE, .048f, 0, .56f);
  glasshouse({{{0, .055f, 0}, {2, 1.325f, 1.225f}, 0},
              {{2, 1.20f, 1.13f}, {2, .02f, .01f}, -1},
              {{2, -.05f, -.06f}, {2, -1.42f, -1.40f}, -1},
              {{2, -1.52f, -1.50f}, {1, .46f, 0}, 1}},
             .865f, .925f, S(0xc9b089,M_METAL,.245f,0,.82f), trim);
  pane = keep;
  seats({s.seat, {-2.16f, .60f, 0}}, .62f);
  shelf(-2.46f, 1.005f, .80f);
  cockpit(2.54f, -2.48f, .985f, .84f, inner);
  underside(.20f, 3.8f, -3.85f, .80f);

  engineBay(2.60f, 3.76f, .72f, .34f, .86f, 8, 0x8a8c90);
  boot(-3.80f, -3.10f, .70f, .42f, .93f);
  mirrors(2.336f,1.044f,S(0x93806a,M_METAL,.245f,0,.70f),{.062f,.042f,.106f},true);
  saloonCoach();



  if (!hi) return;
  for (float x : {-.4f, .3f}) bench(o.body, {x, .56f, x < 0 ? .52f : -.52f}, .24f, seatF);
  MB m(&o.body);
  m.st = S(0x3a2416, M_WOOD, .4f);
  m.roundBox({.10f, .52f, .62f}, {.62f, .20f, .13f}, .03f);
  m.st = S(0xffce84, M_GLOW, .4f, .19f);
  m.box({.10f, .735f, .55f}, {.60f, .006f, .006f});
  m.st = trim;
  m.bbox({1.05f, .27f, -.80f}, {1.10f, 1.02f, .80f});
  // Reading lights set into the headliner.
  m.st=S(0xffcc89,M_GLOW,.31f,.157f);
  for(float side:{-1.f,1.f})m.roundBox({-.51f,1.37f,side*.463f},{1.17f,.008f,.012f},.005f);








}

void CarBuild::sedan() {
  const CarDef &c = sh.d;
  seatF = S(0x4a413b, M_CLOTH, .88f);
  inner = S(0x534c42, M_CLOTH, .9f);
  handleF=S(0x2a2a27,M_PLAIN,.50f);
  if(hi)pane=S(0x34433f,M_PANE,.071f,0,.19f);
  setHelm();
  hood(2.40f, 1.24f, c.bowF * .8f);
  trunk(-2.40f, -2.02f, c.bowR * .9f, .46f, c.yR + .012f);
  saloonFront();
  saloonTail();
















  side4(line(1.03f, 1.045f), line(-.12f, -.15f), line(-.13f, -.16f), line(-.985f, -1.19f, .3f, .95f, .03f), 2.22f, -2.26f, trim);
  glasshouse({{{0, .055f, 0}, {2, -.105f, -.175f}, 0}, {{2, -.195f, -.245f}, {1, .422f, 0}, 1}}, .865f, .925f, trim, trim);
  seats({s.seat, {-.82f, .60f, 0}}, .62f);
  shelf(-1.14f, .955f, .80f);
  cockpit(1.12f, -1.16f, .965f, .84f, inner);
  underside(.20f, 2.4f, -2.45f, .80f);
  exhaust(-2.60f, .23f, .42f, .030f);
  engineBay(1.16f, 2.32f, .72f, .34f, .82f, 6, 0x8a8c90);
  boot(-2.40f, -1.80f, .70f, .42f, .95f);
  const size_t mirrorStart=o.part[VP_DOOR_FR].v.size();
  mirrors(.89f,.979f,paint,{.065f,.052f,.103f});
  auto &right=o.part[VP_DOOR_FR].v;
  for(size_t i=mirrorStart;i<right.size();++i)if(right[i].m[0]==M_CARPAINT){
    right[i].m[0]=M_PLAIN;right[i].m[1]=MB::b8(.56f);
    right[i].c[0]=44;right[i].c[1]=49;right[i].c[2]=51;
  }
  saloonCoach();
  // Contrasting replacement mirror and a small stamped service panel.
  if(hi){
    Pen patch(&o.part[VP_DOOR_FR]);
    patch.m.st=S(0x686760,M_PLAIN,.68f);
    patch.grid(lin(.422f,.723f,6),{.327f,.386f},[&](float x,float y){return sh.side(x,y,.021f);});
    for(float x:{.442f,.701f}){
      vec3 p=sh.side(x,.355f,.021f);patch.m.st=alu;patch.m.cyl(p,p+vec3{0,0,.004f},.006f,.005f,6);
    }
    // A faded clear coat on the panel faces only. Reflections through glass stay sharp.
    auto fade=[&](Mesh &m){
      for(Vtx &v:m.v)if(v.m[0]==M_CARPAINT)v.m[1]=MB::b8(.384f+.046f*smooth(.28f,.91f,v.p.y));
    };
    fade(o.body);
    for(int p:{VP_DOOR_FL,VP_DOOR_FR,VP_DOOR_RL,VP_DOOR_RR,VP_HOOD,VP_TRUNK})fade(o.part[p]);
  }








}

} // namespace HAL
