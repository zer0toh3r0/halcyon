#include "vehicles/Models.hpp"
namespace HAL {
// Centred on the hub, outer face towards +z. lod 0 near, 1 middle, 2 near but spinning too fast to see the spokes.
static void aeroWheel(MB &m,float r,float h,int style,int lod) {
  if(style==WS_TRUCK || style==WS_BUS || style==WS_LIMO)return;
  Finish old=m.st;
  int sectors=style==WS_MUSCLE?10:style==WS_EXOTIC?15:style==WS_NA1?14:style==WS_BRONZE?12:style==WS_AP1?10:18;
  bool deep=style==WS_AERO||style==WS_EXOTIC||style==WS_NA1||style==WS_POLICE||style==WS_BRONZE;
  float inner=deep?.705f:.88f;
  auto edge=S(style==WS_BRONZE?0xc2a275:0xbab9b2,M_METAL,.24f,0,.82f),
       dark=S(0x282e31,M_METAL,.37f,0,.68f),
       satin=S(style==WS_BRONZE?0x7d664c:style==WS_MUSCLE?0x777771:0x50565c,M_METAL,.30f,0,.72f);
  vec3 axis{0,0,1};
  m.st=edge;
  wheelLathe(m,{},axis,{{r*.996f,h*.89f},{r*1.014f,h*.969f},{r*.994f,h+.004f},{r*.961f,h+.006f}},lod==1?24:60);
  m.st=dark;
  wheelLathe(m,{},axis,{{r*.965f,h+.005f},{r*.935f,h+.004f},{r*inner,h+.004f},{r*(inner-.02f),h*.90f}},lod==1?24:60);
  if(lod!=2)for(int j=0;j<sectors;j++){
    auto p=[&](float t,float rr,float height){
      float a=TAU*(j+t)/sectors;
      return vec3{cosf(a)*r*rr,sinf(a)*r*rr,h+height};
    };
    float length=deep?.65f:.47f;
    m.st=satin;
    m.quad(p(.0f,inner,.005f),p(.21f,.945f,.010f),p(.21f+length,.945f,.006f),p(length,inner,.005f));
    if(!lod) {
      m.st=edge;
      m.quad(p(-.061f,inner,.004f),p(.15f,.945f,.005f),p(.21f,.945f,.010f),p(0,inner,.005f));
      if(deep&&!(j&1)){
        vec3 a=p(.47f,.88f,.009f);
        m.st=dark;m.cyl(a,a+axis*.002f,.0047f,.004f,6);
      }
    }
  }
  m.st=old;
}
// The tyre and axle path stays shared. Dish, split, sweep, recess and milling
// are fitted to the bead, with three geometric levels including a rolling disc.
struct Forging {
  int blades; float rim,hub,sweep,width,fork; unsigned face,band;
};
static constexpr Forging castings[]={
  {13,.694f,.50f,.32f,.71f,0,0xbec5ba,0x569687}, // Pebble ducted fan
  {6,.673f,.36f,-.21f,.54f,0,0xeee7d4,0xd78f32},
  {6,.662f,.38f,.06f,.46f,.19f,0x92908c,0x505054},
  {9,.647f,.53f,.03f,.64f,0,0x858d93,0xd4c19b},
  {12,.684f,.58f,.13f,.64f,0,0x616668,0x959b99},
  {7,.608f,.40f,-.06f,.46f,.16f,0xbbaa8f,0x795b41},
  {8,.599f,.41f,.09f,.47f,0,0x918a7f,0xd99844},
  {22,.714f,.69f,-.16f,.55f,0,0xbbada4,0xbba180},
  {8,.624f,.54f,.01f,.55f,0,0x7d848a,0x616464},
  {10,.614f,.61f,.07f,.53f,0,0x767976,0xbc944b},
  {18,.681f,.64f,.35f,.80f,0,0xb8b8b9,0xc45c99},
  {5,.775f,.29f,-.14f,.38f,.18f,0xc4c6c8,0xc48141},
  {9,.788f,.39f,.39f,.73f,0,0x98b4bd,0x56b1ab},
  {6,.751f,.27f,.16f,.31f,0,0xbf9968,0xe5ca9b},
  {14,.733f,.33f,-.26f,.35f,.14f,0xbbbdbb,0x806352},
  {7,.806f,.26f,.27f,.29f,.19f,0xc4c9d6,0x427daa},
  {5,.798f,.30f,-.32f,.34f,.23f,0xa9a3bb,0xb894ce},
  {24,.725f,.65f,.14f,.65f,0,0xbdb7ae,0xad8753}
};
static_assert(std::size(castings)==VK_OBERON-VK_PEBBLE+1);
static void forge(Pen &p,float r,float h,const Forging &f,int lod){
  MB &m=p.m;const vec3 axis{0,0,1};const int n=lod==1?28:72;
  auto dark=S(0x171b21,M_METAL,.45f,0,.57f),steel=S(0x474b53,M_METAL,.31f,0,.73f),
       edge=S(0xd2d4d7,M_METAL,.19f,0,.88f),satin=S(f.face,M_METAL,.27f,0,.81f),band=S(f.band,M_METAL,.26f,0,.73f);
  auto lathe=[&](Finish mat,Tab profile){m.st=mat;p.turn({},axis,profile,n);};
  lathe(dark,{{.002f,-h*.83f},{r,-h*.87f},{r,h*.8f},{r*.887f,h*.8f},{r*.88f,-h*.67f},{.002f,-h*.68f}});
  lathe(edge,{{r*1.012f,h*.88f},{r,1.015f*h},{r*.968f,1.046f*h},{r*.95f,1.041f*h}});
  lathe(steel,{{r*.952f,h*1.04f},{r*.92f,h*1.036f},{r*.881f,h*.99f},{r*.872f,h*.63f}});
  lathe(band,{{r*.955f,h*1.048f},{r*.934f,h*1.05f}});
  float c=f.hub*r;
  lathe(f.hub>.5f?satin:steel,{{c*1.04f,.6f*h},{c,.94f*h},{c*.92f,h},{r*.195f,1.04f*h},{r*.13f,1.14f*h},{.001f,1.14f*h}});
  lathe(dark,{{r*.202f,h*1.047f},{r*.17f,h*1.14f},{.001f,h*1.15f}});
  lathe(band,{{r*.138f,1.155f*h},{r*.108f,1.156f*h}});
  if(lod==2)lathe(steel,{{r*.885f,h*.835f},{c*.98f,h*.83f}});
  else for(int j=0;j<f.blades;j++)for(int branch=0;branch<(f.fork?2:1);branch++){
    // The edges roll into the spoke web and follow the concavity of the hub.
    auto surf=[&](float t,float v){
      float d=(f.fork?(branch?1:-1)*f.fork*smooth(.0f,1.f,t):0);
      float a=TAU*(j+d+f.sweep*t*t+clampf(v,-1,1)*f.width*(f.fork?.235f:.5f)*(1.14f-.27f*t))/f.blades;
      float radius=lerpM(c*.915f,r*.912f,t);
      float depth=.886f+.134f*t+.093f*sinf(t*PI)-.050f*v*v-.20f*std::max(0.f,fabsf(v)-1);
      return vec3{cosf(a)*radius,sinf(a)*radius,h*depth};
    };
    m.st=satin;
    if(lod==1)p.grid({0,.5f,1},{-1,1},surf);
    else {
      auto arc=lin(0,1,7);
      p.grid(arc,{-1,-.5f,0,.5f,.88f},surf);
      m.st=edge;p.grid(arc,{.88f,1},surf);
      m.st=steel;p.grid(arc,{-1.58f,-1},surf);p.grid(arc,{1,1.58f},surf);
    }
  }
  if(!lod)for(int j=0;j<(f.hub>.48f?8:5);j++){
    float a=TAU*j/(f.hub>.48f?8:5);vec3 b{cosf(a)*r*.226f,sinf(a)*r*.226f,h*1.015f};
    m.st=dark;m.cyl(b,b+axis*.006f,.0095f,.009f,10);
    m.st=edge;m.cyl(b+axis*.005f,b+axis*.010f,.006f,.005f,6);
  }
}
static void buildWheel(Mesh &o, float R_, float W, int st, int lod, bool metro = false, int model=-1) {
  static const float ra[WS_N] = {.665f, .69f, .731f, .742f, .695f, .705f, .798f, .686f, .596f, .709f, .65f, .645f, .655f, .680f, .670f, .655f};
  const float rr = R_ * (model>=0?castings[model].rim:metro ? .736f : ra[st]), h = W * .5f;
  Pen k(&o);
  k.hy = 0;
  MB &m = k.m;
  if (!metro && (st==WS_FIVE || st==WS_MULTI || st==WS_SIX || st==WS_COVER)) aeroWheel(m,rr,h,st,lod);
  const bool mid = lod == 1;
  const Finish alloy = S(0xb6bbc0, M_METAL, .26f, 0, .88f), chr = S(0xd2d6da, M_METAL, .12f, 0, .97f), dk = S(0x0b0c0d, M_PLAIN, .95f);
  m.st = S(0x18181a, M_RUBBER, .9f);
  static const vec2 full[] = {{0, -.86f},     {.35f, -1.02f}, {.86f, -.98f}, {.975f, -.86f}, {1, -.66f},    {1, -.36f}, {.955f, -.33f},
                              {.955f, -.27f}, {1, -.24f},     {1, .24f},     {.955f, .27f},  {.955f, .33f}, {1, .36f},  {1, .66f},
                              {.975f, .86f},  {.86f, .98f},   {.35f, 1.02f}, {.06f, .95f},   {0, .86f}},
                    few[] = {{0, -.86f}, {.9f, -.95f}, {1, -.6f}, {1, .6f}, {.9f, .95f}, {.3f, 1}, {0, .86f}};
  const vec2 *pr = mid ? few : full;
  int np = mid ? 7 : 19, seg = mid ? 22 : 80;
  std::vector<vec2> pv(pr, pr + np);
  auto tyre = [&](float a, float j) {
    int i = std::max(0, std::min(np - 2, (int)j));
    float f = j - i;
    vec2 p = pv[i] + (pv[i + 1] - pv[i]) * f;
    float r = lerpM(rr, R_, p.x);
    if (!mid && fabsf(p.y) > .5f && fabsf(p.y) < .9f && p.x > .9f) r -= ((int)(a / TAU * seg + .5f) & 1) ? R_ * .002f : 0;
    return vec3{cosf(a) * r, sinf(a) * r, p.y * h};
  };
  Cuts V;
  for (int i = 0; i < np; i++) V.push_back((float)i);
  k.grid(lin(0, TAU, seg), V, tyre);
  if(model>=0){forge(k,rr,h,castings[model],lod);return;}
  // Ventilated forged artillery rims and turbine centre caps. Hubs stay on the original bearings.
  if (!metro && (st==WS_POLICE || st==WS_LIMO || st==WS_AERO || st==WS_MUSCLE || st==WS_EXOTIC)) {
    const bool shield=st==WS_POLICE, lux=st==WS_LIMO, hot=st==WS_MUSCLE, turbine=st==WS_EXOTIC;
    const Finish gun=S(shield?0x343b47:0x454947,M_METAL,.33f,0,.62f),
       dish=S(hot?0xbc9361:lux?0xc1b48e:shield?0x737b81:turbine?0xabbaC7:0x989d9e,M_METAL,.279f,0,.68f),
       lip=S(hot?0xe4c887:shield?0x939caa:0xc9cecb,M_METAL,.227f,0,.79f);
    const int count=shield?12:hot?5:lux?24:turbine?10:15, seg=mid?24:60;
    const float root=shield?.616f:hot?.328f:lux?.682f:turbine?.426f:.547f;
    const vec3 axis{0,0,1};
    auto rim=[&](Finish f,const Tab &p){m.st=f;k.turn({},axis,p,seg);};
    rim(dk,{{.001f,-h*.84f},{rr,-h*.91f},{rr,h*.68f},{rr*.887f,h*.63f},{rr*.81f,h*.63f},{.001f,h*.772f}});
    rim(lip,{{rr*1.013f,h*.886f},{rr,h*1.021f},{rr*.966f,h*1.058f},{rr*.93f,h*1.053f},{rr*.915f,h*.952f}});
    rim(gun,{{rr*.936f,h*1.028f},{rr*.893f,h*1.047f},{rr*.854f,h*.975f},{rr*.81f,h*.741f}});
    rim(lux?dish:gun,{{rr*(root+.047f),h*.804f},{rr*root,h*1.004f},{rr*root*.9f,h*1.082f},{rr*.262f,h*1.112f},{.001f,h*1.119f}});
    rim(lip,{{rr*.259f,h*1.10f},{rr*.24f,h*1.164f},{rr*.206f,h*1.178f},{rr*.184f,h*1.17f}});
    rim(dk,{{rr*.19f,h*1.169f},{rr*.154f,h*1.203f},{.001f,h*1.215f}});
    if(hot||shield)rim(dish,{{rr*.851f,h*.983f},{rr*.835f,h*.99f}});
    if(lod!=2)for(int j=0;j<count;j++){
      auto p=[&](float x,float a,float z){
        float t=TAU*(j+a)/count;return vec3{cosf(t)*rr*x,sinf(t)*rr*x,h*z};
      };
      float shift=hot?.04f:turbine?.374f:lux?.157f:.238f, span=hot?.13f:turbine?.286f:lux?.346f:.319f;
      vec3 a=p(root*.84f,-span,1.087f),b=p(.895f,-span*.73f+shift,1.065f),
           c=p(.895f,span*.77f+shift,1.059f),d=p(root*.84f,span,1.087f);
      m.st=shield?gun:dish;m.quad(a,b,c,d);
      m.st=lip;m.quad(a,p(root*.85f,-span-.051f,1.048f),p(.866f,-span*.73f+shift-.046f,1.015f),b);
      if(mid)continue;
      m.st=gun;m.quad(c,p(.866f,shift+span*.85f,.72f),p(root,span*.965f,.72f),d);
      if(hot||turbine){
        m.st=gun;m.quad(p(.43f,-.044f,1.092f),p(.795f,shift-.031f,1.083f),p(.795f,shift+.035f,1.083f),p(.43f,.037f,1.092f));
      }
    }
    if(!mid){
      int nuts=shield?6:5;
      for(int j=0;j<nuts;j++){
        float a=TAU*j/nuts;vec3 p{cosf(a)*rr*.319f,sinf(a)*rr*.319f,h*1.108f};
        m.st=dk;m.cyl(p,p+axis*.003f,.014f,.014f,10);
        m.st=lip;m.cyl(p+axis*.003f,p+axis*.009f,.009f,.008f,6);
      }
      m.st=dish;
      for(int j=-1;j<=1;j++){float x=j*.013f;m.quad({x-.01f,-.015f,h*1.22f},{x-.003f,-.015f,h*1.22f},{x+.011f,.015f,h*1.22f},{x+.004f,.015f,h*1.22f});}
    }
    return;
  }
  if (metro) {
    // Dish with radial windows, turned outer lip and replaceable turbine ring.
    const vec3 axis{0,0,1};
    const Finish gun=S(0x373d40,M_METAL,.285f,0,.68f), shell=S(0x999c99,M_METAL,.255f,0,.78f),
                 gold=S(0xffb335,M_METAL,.29f,0,.27f), black=S(0x12171a,M_METAL,.48f,0,.32f);
    const int steps=mid?24:60;
    auto spin=[&](Finish f,const Tab &profile){
      m.st=f; k.turn({},axis,profile,steps);
    };
    spin(black,{{.001f,-h*.83f},{rr,-h*.88f},{rr,h*.69f},{rr*.80f,h*.63f},{rr*.34f,h*.73f},{.001f,h}});
    spin(alloy,{{rr*1.013f,h*.864f},{rr*1.006f,h*.959f},{rr*.98f,h*1.026f},{rr*.942f,h*1.041f},{rr*.908f,h*.97f}});
    spin(gun,{{rr*.944f,h*1.02f},{rr*.90f,h*1.055f},{rr*.84f,h*1.04f},{rr*.80f,h*.80f}});
    spin(st==WS_COVER?shell:gun,{{rr*.722f,h*.8f},{rr*.69f,h*1.045f},{rr*.665f,h*1.065f},{rr*.49f,h*1.110f},{rr*.368f,h*.99f}});
    spin(black,{{rr*.388f,h*1.002f},{rr*.34f,h*1.015f},{rr*.284f,h*1.04f},{rr*.239f,h*1.135f},{.0001f,h*1.145f}});
    spin(gold,{{rr*.89f,h*1.055f},{rr*.864f,h*1.059f}});
    spin(alloy,{{rr*.27f,h*1.094f},{rr*.247f,h*1.152f},{rr*.216f,h*1.177f},{rr*.186f,h*1.17f}});
    if(!mid)spin(gun,{{rr*.185f,h*1.161f},{rr*.165f,h*1.19f},{.0001f,h*1.195f}});
    const int count=st==WS_POLICE?15:20;
    if(lod!=2)for(int j=0;j<count;j++){
      auto v=[&](float x,float a,float z){
        const float ang=TAU*(j+a)/count;
        return vec3{cosf(ang)*rr*x,sinf(ang)*rr*x,h*z};
      };
      m.st=st==WS_COVER?gun:shell;
      m.quad(v(.661f,0,1.074f),v(.858f,.41f,1.063f),v(.858f,.965f,1.063f),v(.661f,.55f,1.074f));
      if(mid)continue;
      m.st=alloy;
      m.quad(v(.661f,-.05f,1.06f),v(.858f,.36f,1.05f),v(.858f,.41f,1.063f),v(.661f,0,1.074f));
      m.st=black;
      m.quad(v(.661f,.55f,1.074f),v(.858f,.965f,1.063f),v(.84f,1,.85f),v(.68f,.61f,.85f));
      if(j% (count/5)==0){
        vec3 p=v(.326f,.25f,1.01f);
        m.st=dk; m.cyl(p,p+axis*.002f,.015f,.014f,10);
        m.st=alloy; m.cyl(p+axis*.002f,p+axis*.008f,.0095f,.008f,6);
      }
    }
    if(!lod) {
      m.st=gold;
      for(float x:{-.014f,0.f,.014f})
        m.quad({x-.009f,-.019f,h*1.2f},{x,.0f-.019f,h*1.2f},{x+.011f,.019f,h*1.2f},{x+.002f,.019f,h*1.2f});
      m.st=S(0x313236,M_RUBBER,.85f);
      k.turn({},axis,{{rr+.016f,h*1.02f},{rr+.018f,h*1.035f},{rr+.021f,h*1.027f}},steps);
    }
    return;
  }
  if (st == WS_LIMO) {
    m.st = S(0xe6e4dc, M_PLAIN, .8f);
    k.turn({0, 0, 0}, {0, 0, 1}, {{lerpM(rr, R_, .62f), h * 1.012f}, {lerpM(rr, R_, .28f), h * 1.03f}}, seg);
  }
  if (st == WS_MUSCLE && !mid) {
    m.st = S(0xd8d6ce, M_PLAIN, .8f);
    for (int e = 0; e < 2; e++)
      for (int i = 0; i < 7; i++) {
        float a = e * PI + .7f + i * .15f, r = lerpM(rr, R_, .55f);
        mat4 X = m.X;
        m.X = mTrans({cosf(a) * r, sinf(a) * r, h * 1.025f}) * mQuat(qaxis({0, 0, 1}, a));
        m.box({0, 0, 0}, {.013f, i % 3 == 1 ? .005f : .008f, .001f});
        if (i % 2) m.box({.009f, .003f, 0}, {.004f, .011f, .001f});
        m.X = X;
      }
  }
  auto turn = [&](Tab p, int s_) { k.turn({0, 0, 0}, {0, 0, 1}, p, lod==0 && s_>=24 ? std::max(s_,52) : s_); };
  Finish face = st == WS_POLICE                    ? S(0x1a1b1d, M_METAL, .5f, 0, .2f)
                : st == WS_TRUCK                   ? S(0xd8d8d2, M_PLAIN, .5f)
                : st == WS_LIMO || st == WS_MUSCLE ? chr
                                                   : alloy;
  if (mid) {
    bool sp = st == WS_FIVE || st == WS_EXOTIC || st == WS_SIX || st == WS_MUSCLE || st == WS_MULTI;
    m.st = face;
    turn({{rr, h * .86f}, {rr * .88f, h * .62f}, {rr * .30f, h * .62f}, {.0005f, h * .70f}}, 14);
    if (sp) {
      m.st = dk;
      int c = st == WS_SIX ? 6 : 5;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, w = .42f;
        vec3 a0{cosf(a - w) * rr * .84f, sinf(a - w) * rr * .84f, h * .66f}, a1{cosf(a + w) * rr * .84f, sinf(a + w) * rr * .84f, h * .66f},
            b{cosf(a) * rr * .36f, sinf(a) * rr * .36f, h * .66f};
        vec3 nz{0, 0, 1};
        uint32_t v = m.vert(a0, nz, {0, 0});
        m.vert(a1, nz, {0, 0});
        m.vert(b, nz, {0, 0});
        m.tri(v, v + 1, v + 2);
      }
    }
    return;
  }
  m.st = face;
  turn({{rr, h * .86f}, {rr + .004f, h * .92f}, {rr - .004f, h * .93f}, {rr - .014f, h * .84f}, {rr - .02f, h * .3f}, {rr - .02f, -h * .5f}}, 32);
  m.st = dk;
  turn({{rr - .02f, -h * .15f}, {.001f, -h * .15f}}, 16);
  auto spoke = [&](float a, float r0, float r1, float w0, float w1, float z0, float z1, float th, float bend = 0) {
    k.grid({0, .35f, .7f, 1}, {-1, -.62f, .62f, 1}, [&](float t, float c) {
      float r = lerpM(r0, r1, t), w = lerpM(w0, w1, t) * c, z = lerpM(z0, z1, t * t) - (fabsf(c) > .63f ? th * (fabsf(c) - .62f) / .38f : 0);
      float b = a + bend * t;
      vec3 e{cosf(b), sinf(b), 0}, f{-sinf(b), cosf(b), 0};
      return e * r + f * w + vec3{0, 0, z};
    });
  };
  auto lugs = [&](int c, float r, float z, float s_) {
    m.st = chr;
    for (int i = 0; i < c; i++) {
      float a = TAU * (i + .5f) / c;
      vec3 p{cosf(a) * r, sinf(a) * r, z};
      m.cyl(p, p + vec3{0, 0, .014f}, s_, s_ * .8f, 6);
    }
  };
  auto hub = [&](float r, float z, Finish f) {
    m.st = f;
    turn({{r, z - .05f}, {r, z - .004f}, {r * .92f, z}, {r * .5f, z + .004f}, {.001f, z + .005f}}, 16);
  };
  auto rotor = [&] {
    m.st = S(0x8a8c8e, M_METAL, .35f, 0, .8f);
    turn({{rr * .80f, h * .02f}, {rr * .80f, h * .10f}, {rr * .35f, h * .10f}}, 24);
  };
  if (lod == 2) {
    m.st = S(face.col * .55f, face.mat, .5f, 0, face.param * .7f);
    turn({{rr - .016f, h * .55f}, {rr * .8f, h * .50f}, {rr * .34f, h * .52f}}, 24);
    hub(rr * .34f, h * .60f, face);
    return;
  }
  switch (st) {
    case WS_COVER:
      m.st = alloy;
      turn({{rr - .008f, h * .84f},
            {rr * .90f, h * .90f},
            {rr * .80f, h * .80f},
            {rr * .46f, h * .86f},
            {rr * .40f, h * .98f},
            {rr * .30f, h * 1.02f},
            {.001f, h * 1.04f}},
           32);
      m.st = S(0x2a2c2f, M_PLAIN, .7f);
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16;
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, a));
        m.quad({rr * .52f, -.010f, h * .862f}, {rr * .74f, -.015f, h * .828f}, {rr * .74f, .015f, h * .828f}, {rr * .52f, .010f, h * .862f});
        m.X = X;
      }
      break;
    case WS_AERO:
      m.st = S(0x9ea4a9, M_METAL, .34f, 0, .7f);
      turn({{rr - .008f, h * .84f}, {rr * .92f, h * .92f}, {rr * .5f, h * .98f}, {.001f, h * 1.04f}}, 32);
      m.st = S(0x222427, M_PLAIN, .7f);
      for (int i = 0; i < 8; i++) {
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, TAU * i / 8));
        m.quad({rr * .42f, -.018f, h * .995f}, {rr * .86f, .012f, h * .942f}, {rr * .84f, .046f, h * .945f}, {rr * .44f, .004f, h * .995f});
        m.X = X;
      }
      break;
    case WS_POLICE:
    case WS_TRUCK:
    case WS_BUS: {
      bool big = st != WS_POLICE;
      float zc = big ? h * .20f : h * .62f;
      m.st = st == WS_BUS ? S(0xb8bcc0, M_METAL, .34f, 0, .8f) : face;
      turn({{rr - .018f, h * .55f}, {rr * .84f, big ? h * .10f : h * .42f}, {rr * .66f, zc}, {rr * .30f, zc}, {rr * .28f, zc + .01f}}, 32);
      m.st = dk;
      int c = big ? 8 : 10;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, r = rr * .75f;
        vec3 p{cosf(a) * r, sinf(a) * r, (big ? h * .10f : h * .42f) * .5f + zc * .5f + .003f};
        m.cyl(p, p + vec3{0, 0, .003f}, rr * .075f, rr * .075f, 8);
      }
      if (big) {
        lugs(8, rr * .47f, zc, .013f);
        hub(rr * .26f, zc + .09f, S(st == WS_BUS ? 0x9aa0a4 : 0x5a3a2a, M_METAL, .4f, 0, .6f));
      } else {
        m.st = chr;
        turn({{rr * .46f, zc}, {rr * .42f, zc + .022f}, {rr * .25f, zc + .035f}, {.001f, zc + .038f}}, 20);
      }
      break;
    }
    case WS_FIVE:
    case WS_SIX:
      rotor();
      m.st = face;
      for (int i = 0; i < (st == WS_SIX ? 6 : 5); i++)
        spoke(TAU * i / (st == WS_SIX ? 6 : 5), rr * .18f, rr - .012f, rr * (st == WS_SIX ? .15f : .17f), rr * (st == WS_SIX ? .17f : .20f), h * .78f, h * .82f,
              .035f);
      lugs(5, rr * .30f, h * .76f, .011f);
      hub(rr * .20f, h * .84f, S(0x6d7276, M_METAL, .4f, 0, .7f));
      break;
    case WS_MULTI:
    case WS_LIMO:
      rotor();
      m.st = face;
      for (int i = 0; i < 14; i++) spoke(TAU * i / 14, rr * .22f, rr - .012f, rr * .05f, rr * .07f, h * .74f, h * .82f, .03f);
      hub(rr * .27f, h * .84f, face);
      break;
    case WS_MUSCLE:
      rotor();
      m.st = S(0x55595d, M_METAL, .4f, 0, .6f);
      for (int i = 0; i < 5; i++) spoke(TAU * i / 5, rr * .16f, rr * .86f, rr * .12f, rr * .21f, h * .56f, h * .38f, .04f);
      lugs(5, rr * .27f, h * .54f, .012f);
      hub(rr * .17f, h * .70f, chr);
      break;
    case WS_EXOTIC:
      rotor();
      m.st = S(0x9a9ea3, M_METAL, .22f, 0, .92f);
      for (int i = 0; i < 10; i++)
        spoke(TAU * (i / 2) / 5 + (i & 1 ? .17f : -.17f), rr * .20f, rr - .010f, rr * .055f, rr * .065f, h * .52f, h * .84f, .03f, i & 1 ? .06f : -.06f);
      lugs(5, rr * .24f, h * .52f, .010f);
      hub(rr * .15f, h * .60f, S(0x1c1d20, M_METAL, .3f, 0, .5f));
      break;
    default:
      break;
  }
}

// The wheels of the Hondas: a face carved out of one disc, so that every spoke has a rounded edge and a flank to look down on, in a rim with a lip, over a
// tyre with a real shoulder. stopped: the brakes behind it, which do not turn.
static float beadRadius(float tyreR, int style) {
  
  const int inches = style == WS_BRONZE ? 17 : style == WS_EK9 || (style == WS_NA1 && tyreR < .30f) ? 15 : 16;
  return std::min(tyreR*.807f, inches * .0127f + (style==WS_EK9?.048f:style==WS_AP1?.043f:style==WS_NA1?.045f:.035f));  // the rubber profile starts 2 mm inboard
}
static void fineWheel(Mesh &o, float R_, float W, int st, int lod) {
  const int i0 = st - WS_EK9;
  const float rr = beadRadius(R_, st), h = W * .5f;
  Pen k(&o);
  k.hy = 0;
  MB &m = k.m;
  aeroWheel(m,rr,h,st,lod);
  const Finish face = i0 == 0   ? S(0x939fa7, M_METAL, .226f,0,.76f)
                      : i0 == 4 ? S(0x29211b, M_PLAIN, .36f)
                      : i0 == 1 ? S(0xabb4b6, M_METAL, .251f,0,.68f)
                                : S(0xaeb4b6, M_METAL, .242f,0,.62f),
               dk = S(0x070708, M_PLAIN, .95f), chr = S(0x9a9fa3, M_METAL, .42f, 0, .8f), barrel = S(face.col * .45f, face.mat, .55f, 0, face.param * .8f);
  auto turn = [&](const Tab &p, int s_) { k.turn({0, 0, 0}, {0, 0, 1}, p, lod==0 && s_>=24 ? std::max(s_,52) : s_); };
  // tyre
  m.st = S(0x151517, M_RUBBER, .86f);
  const float f = R_ - rr;
  if (lod == 1)
    turn({{rr, -h * .8f}, {rr + f * .5f, -h}, {R_, -h * .72f}, {R_, h * .72f}, {rr + f * .5f, h}, {rr, h * .8f}}, 18);
  else {
    const Tab side{{rr - .002f, h * .84f},        {rr + f * .06f, h * .955f}, {rr + f * .14f, h * .985f}, {rr + f * .17f, h * .972f}, {rr + f * .20f, h * .995f},
                   {rr + f * .50f, h},            {rr + f * .53f, h * .989f},  {rr + f * .56f, h * .995f}, {rr + f * .76f, h * .975f}, {R_ - f * .10f, h * .900f},
                   {R_ - f * .025f, h * .820f},   {R_, h * .72f}};
    turn(Tab(side.rbegin(), side.rend()), 56);
    Tab back;
    for (auto &p : side) back.push_back({p.x, -p.y});
    turn(back, 28);
    m.st = S(0x121214, M_RUBBER, .92f);  // tread: ribs and grooves
    Tab tr;
    const float g[] = {.72f, .50f, .43f, .18f, .11f, -.11f, -.18f, -.43f, -.50f, -.72f};
    for (int i = 0; i < 10; i++) {
      if (i && i % 2) tr.push_back({R_, h * g[i]});
      if (i % 2 && i < 9) tr.push_back({R_ - .007f, h * (g[i] - .012f)});
      if (i && i % 2 == 0) tr.push_back({R_ - .007f, h * (g[i] + .012f)});
      if (i % 2 == 0) tr.push_back({R_, h * g[i]});
    }
    for (size_t i = 0; i + 1 < tr.size(); i++) turn({tr[i], tr[i + 1]}, 40);
    m.st = S(0x0c0c0d, M_RUBBER, .95f);
    for (int i = 0; i < 60; i++)
      for (float q : {-1.f, 1.f}) {  // cuts across the shoulders
        const float a = TAU * (i + (q > 0 ? .5f : 0)) / 60, c = cosf(a), s_ = sinf(a), w = .0030f;
        const vec3 e{c, s_, 0}, t{-s_, c, 0};
        const vec3 p0 = e * (R_ + .0004f) + vec3{0, 0, q * h * .52f}, p1 = e * (R_ + .0004f) + vec3{0, 0, q * h * .72f}, p2 = e * (R_ - f * .10f + .0008f) + vec3{0, 0, q * h * .905f};
        const vec3 x = t * w, y = t * .008f;
        if (q > 0) {
          m.quad(p0 - x, p0 + x, p1 + x + y, p1 - x + y);
          m.quad(p1 - x + y, p1 + x + y, p2 + x + y, p2 - x + y);
        } else {
          m.quad(p0 + x, p0 - x, p1 - x + y, p1 + x + y);
          m.quad(p1 + x + y, p1 - x + y, p2 - x + y, p2 + x + y);
        }
      }
  }
  // rim
  m.st = face;
  const float lip = h * .90f, in_ = rr - .013f;
  if (lod == 1)
    turn({{rr + .004f, lip}, {in_, lip - .012f}, {in_ - .006f, h * .2f}}, 18);
  else {
    turn({{rr + .006f, lip - .010f}, {rr + .0065f, lip - .003f}, {rr + .004f, lip}, {rr - .001f, lip}, {rr - .004f, lip - .003f}, {in_, lip - .016f}}, 56);
    m.st = barrel;
    turn({{in_, lip - .016f}, {in_ - .003f, h * .35f}, {in_ - .012f, h * .20f}, {in_ - .014f, -h * .80f}}, 40);
    m.st = dk;
    turn({{in_ - .014f, -h * .62f}, {.001f, -h * .62f}}, 20);
  }
  // face: height over the radius, and the windows cut out of it
  const int n = i0 == 0 ? 10 : i0 == 2 ? 7 : i0 == 4 ? 6 : 5;
  const float hubR = rr * (i0 == 0 ? .17f : i0 == 2 ? .20f : i0 == 4 ? .215f : .205f), zr = lip - (i0 == 4 ? .022f : .010f), zc = lip - (i0 == 0 ? .014f : i0 == 1 ? .020f : i0 == 2 ? .012f : i0 == 3 ? .016f : .044f);
  auto high = [&](float r) {
    const float t = sat((r - hubR) / (in_ - hubR));
    return i0 == 4 ? lerpM(zc, zr, t * t * (1.6f - .6f * t)) : lerpM(zc, zr, t) + .007f * sinf(t * PI);
  };
  const float ro = in_ - (i0 == 4 ? .010f : i0 == 2 ? .012f : .006f);
  auto gap = [&](float a, float r) {  // depth inside a window, metres; the windows lie between the spokes
    const float seg = TAU / n, b = fabsf(wrapPi(a - seg * (floorf(a / seg) + .5f)));
    const vec2 p{r * cosf(b), r * sinf(b)};
    const float ha = seg * .5f;
    // half widths of a spoke at the hub and at the rim
    static const float w0[] = {.067f, .128f, .068f, .118f, .100f}, w1[] = {.049f, .110f, .104f, .170f, .118f};
    const float r0 = rr * (i0 == 4 ? .36f : i0 == 0 ? .30f : i0 == 2 ? .34f : .37f), wa = rr * w0[i0], wb = rr * w1[i0];
    auto edge = [&](float r_, float w) {
      const vec2 d{cosf(ha), sinf(ha)};
      return d * r_ + vec2{d.y, -d.x} * w;
    };
    const vec2 A = edge(r0, wa), B_ = edge(ro * 1.06f, wb), v = norm(B_ - A);
    float s_ = -(v.x * (p.y - A.y) - v.y * (p.x - A.x));  // inside of the straight edge
    const float rq = rr * (i0 == 4 ? .075f : i0 == 3 ? .070f : .050f), q[3] = {s_, ro - r, r - r0};
    float e2 = 0, d = 1e9f;
    for (float x : q) {
      d = std::min(d, x);
      if (x < rq) e2 += (rq - x) * (rq - x);
    }
    return e2 > 0 ? rq - sqrtf(e2) : d;
  };
  auto P = [&](float a, float r) {
    const float g = std::max(0.f, .014f + gap(a, r));  // the face rolls off towards its edges
    const float hollow = i0 == 4 ? 0 : i0 == 3 ? .0035f * smooth(-.016f, -.030f, gap(a, r)) : 0;
    return vec3{cosf(a) * r, sinf(a) * r, high(r) - (i0 == 4 ? 26.f : 16.f) * g * g - hollow};
  };
  if (lod == 1) {
    m.st = face;
    turn({{in_, lip - .012f}, {rr * .60f, high(rr * .6f) - .004f}, {.0005f, zc}}, 14);
    m.st = dk;
    for (int i = 0; i < n; i++) {
      const float a = TAU * (i + .5f) / n, w = TAU / n * .33f;
      const vec3 nz{0, 0, 1};
      const float r1 = ro * .97f, r0 = rr * .36f;
      const uint32_t v = m.vert({cosf(a - w) * r1, sinf(a - w) * r1, lip - .004f}, nz, {0, 0});
      m.vert({cosf(a + w) * r1, sinf(a + w) * r1, lip - .004f}, nz, {0, 0});
      m.vert({cosf(a) * r0, sinf(a) * r0, lip - .004f}, nz, {0, 0});
      m.tri(v, v + 1, v + 2);
    }
    return;
  }
  if (lod == 2) {  // a blur: the eye mixes spokes and shadow
    m.st = S(face.col * .42f, face.mat, .5f, 0, face.param * .6f);
    turn({{in_ - .001f, lip - .014f}, {rr * .7f, high(rr * .7f) - .004f}, {rr * .36f, high(rr * .36f) - .002f}}, 40);
    m.st = face;
    turn({{rr * .36f, high(rr * .36f)}, {rr * .2f, zc + .001f}, {.0005f, zc + .003f}}, 24);
    for(int j=0;j<3;j++){
      float r=rr*(.45f+.135f*j);
      m.st=S(face.col*(j==2?.59f:.29f),M_METAL,.37f,0,.62f);
      turn({{r+.008f,high(r+.008f)+.001f},{r,high(r)+.002f}},40);
    }
    m.st=dk;turn({{rr*.239f,zc+.005f},{rr*.21f,zc+.007f},{.001f,zc+.008f}},28);
    m.st=chr;turn({{rr*.151f,zc+.009f},{rr*.131f,zc+.0095f}},24);
    return;
  }
  m.st = face;
  Pen::Carve c;
  c.depth = i0 == 4 ? .034f : .028f;
  c.roll = true;
  c.fold = S(face.col * .66f, face.mat, .5f, 0, face.param);
  k.carve(lin(0, TAU, n * 14), lin(rr * .135f, in_ + .001f, 13), P, [&](float a, float r) { return -gap(a, r); }, c);
  // nuts and the cap
  const float pr = rr * (i0 == 4 ? .285f : i0 == 2 ? .265f : .275f);
  const int nuts = 5;
  for (int i = 0; i < nuts; i++) {
    const float a = TAU * (i + (n == 5 ? 0.f : .25f)) / nuts;
    const vec3 p{cosf(a) * pr, sinf(a) * pr, high(pr)};
    m.st = dk;
    k.turn(p + vec3{0, 0, .0008f}, {0, 0, 1}, {{.0125f, .0004f}, {.0001f, .0004f}}, 14);
    m.st = i0 == 4 ? S(0x1c1d20, M_METAL, .3f, 0, .7f) : chr;
    m.cyl(p, p + vec3{0, 0, .011f}, .0088f, .0080f, 6);
  }
  const float cr = rr * .148f;
  m.st = i0 == 4 ? S(0x17181a, M_PLAIN, .3f) : i0 == 0 ? face : S(face.col * .92f, face.mat, .3f, 0, face.param);
  turn({{cr * 1.06f, zc - .010f}, {cr * 1.04f, zc + .001f}, {cr * .96f, zc + .0035f}, {cr * .80f, zc + .0040f}, {.0005f, zc + .0045f}}, 28);
  if (i0 != 4) {  // an H on it, red on the hot ones
    m.st = i0 == 0 || i0 == 3 ? S(0xb3121a, M_PLAIN, .25f) : S(0x2a2d31, M_PLAIN, .3f);
    const float z = zc + .0056f, w = cr * .50f, b = cr * .46f, t = cr * .15f;
    auto q4 = [&](vec2 a, vec2 b_, vec2 c_, vec2 d) { m.quad({a.x, a.y, z}, {b_.x, b_.y, z}, {c_.x, c_.y, z}, {d.x, d.y, z}); };
    for (float s_ : {-1.f, 1.f}) {
      const float x0 = s_ * w * .62f - t, x1 = s_ * w * .62f + t, d = s_ * w * .26f;
      q4({x0, -b}, {x1, -b}, {x1 + d, b}, {x0 + d, b});
    }
    q4({-w * .6f, -t}, {w * .6f, -t}, {w * .6f, t * .8f}, {-w * .6f, t * .8f});
  }
  m.st = dk;  // valve
  const float av = TAU * .5f / n;
  m.cyl({cosf(av) * (ro - .006f), sinf(av) * (ro - .006f), zr - .022f}, {cosf(av) * (ro - .012f), sinf(av) * (ro - .012f), zr + .002f}, .0038f, .0032f, 6);
}
static void brakes(Mesh &o, float R_, float W, int st, bool rear) {  // disc and caliper; +z outwards, the caliper on the far side of the axle from +x
  const float rr = beadRadius(R_, st), h = W * .5f, rd = rr * (rear ? .74f : .80f), z = h * .12f;
  Pen k(&o);
  k.hy = 0;
  MB &m = k.m;
  m.st = S(0x7d8083, M_METAL, .52f, 0, .75f);
  k.turn({0, 0, 0}, {0, 0, 1}, {{rd, z - .020f}, {rd, z}, {rd * .60f, z}, {rd * .56f, z - .004f}}, 40);
  m.st = S(0x55585a, M_METAL, .5f, 0, .6f);
  k.turn({0, 0, 0}, {0, 0, 1}, {{rd * .57f, z - .002f}, {rd * .50f, z + .020f}, {rd * .2f, z + .024f}}, 28);
  m.st = S(0x0a0a0b, M_PLAIN, .9f);
  for (int i = 0; i < 24; i++) {  // drillings
    const float a = TAU * i / 24, r = rd * (.68f + .09f * (i % 3));
    m.cyl({cosf(a) * r, sinf(a) * r, z}, {cosf(a) * r, sinf(a) * r, z + .0006f}, .0036f, .0036f, 6);
  }
  const bool loud = st == WS_EK9 || st == WS_BRONZE;
  m.st = loud && st == WS_EK9 ? S(0xb0141a, M_PLAIN, .3f) : st == WS_BRONZE ? S(0x2b2e33, M_METAL, .4f, 0, .5f) : S(0x8b8f92, M_METAL, .45f, 0, .7f);
  k.grid(lin(PI - .46f, PI + .46f, 10), {0, 1, 2, 3, 4, 5}, [&](float a, float v) {
    static const vec2 q[] = {{1.06f, -.030f}, {1.06f, .018f}, {1.02f, .034f}, {.80f, .036f}, {.70f, .028f}, {.70f, .002f}};
    const int i = std::min(4, (int)v);
    const vec2 p = q[i] + (q[i + 1] - q[i]) * (v - i);
    return vec3{cosf(a) * rd * p.x, sinf(a) * rd * p.x, z + p.y};
  });
}

void wheelsFor(int k, std::vector<int> &w) {
  static const std::vector<int> t[] = {{WS_COVER, WS_POLICE},
                                       {WS_FIVE, WS_AERO, WS_MULTI},
                                       {WS_AERO, WS_COVER},
                                       {WS_EXOTIC},
                                       {WS_MUSCLE},
                                       {WS_SIX, WS_FIVE},
                                       {WS_LIMO},
                                       {WS_POLICE},
                                       {WS_POLICE, WS_COVER},
                                       {WS_TRUCK},
                                       {WS_BUS},
                                       {WS_EK9},
                                       {WS_AP1},
                                       {WS_NA1},
                                       {WS_SH},
                                       {WS_BRONZE},
                                       {WS_LIMO},
                                       {WS_POLICE,WS_COVER}};
  static_assert(sizeof(t)/sizeof(*t)==VK_SPORTBIKE);
  if(packCar(k)){w={WS_LIMO};return;} // a single model-specific casting
  w = t[k];
}
void makeWheels(int k, VehicleMeshes &q) {
  std::vector<int> ws;
  wheelsFor(k, ws);
  if(packCar(k)){
    auto &s=VEH[k];int model=k-VK_PEBBLE;
    for(int l=0;l<3;l++)buildWheel(q.w[0][l],s.wheelR,s.wheelW,WS_LIMO,l,false,model);
    for(int end=0;end<2;end++){
      int st=k>=VK_KITE&&k<=VK_VANTA?WS_EK9:WS_BRONZE;
      brakes(q.stop[end],s.wheelR,s.wheelW,st,end!=0);
      float ratio=castings[model].rim*s.wheelR/beadRadius(s.wheelR,st);
      for(auto &v:q.stop[end].v){v.p.x*=ratio;v.p.y*=ratio;}
    }
    return;
  }
  if (!ws.empty() && ws[0] >= WS_EK9) {
    for (int e = 0; e < 2; e++) {
      const Axle a = axleOf(k, e);
      for (int l = 0; l < 3; l++) fineWheel(q.w[e][l], a.R, a.W, ws[0], l);  // [0] front, [1] back
      brakes(q.stop[e], a.R, a.W, ws[0], e);
      static const float outward[][2]={{.061f,.063f},{.045f,.065f},{.050f,.077f},{.030f,.038f},{.045f,.058f}};
      const float dz=outward[k-VK_CIVIC][e];
      for(auto &wheel:q.w[e])for(auto &v:wheel.v)v.p.z+=dz;
      for(auto &v:q.stop[e].v)v.p.z+=dz;
    }
  } else {
    for (size_t i = 0; i < ws.size(); i++)
      for (int l = 0; l < 3; l++) buildWheel(q.w[i][l], VEH[k].wheelR, VEH[k].wheelW, ws[i], l, k == VK_CAB);
    if(k==VK_BROUGHAM)for(int l=0;l<2;l++){
      // Ivory sidewall insert, brass pinstripe. Profiles follow the tyre carcass.
      Pen ring(&q.w[0][l]);
      ring.m.st=S(0xdacda9,M_RUBBER,.64f);
      ring.turn({0,0,0},{0,0,1},{{.319f,.107f},{.305f,.109f},{.291f,.110f}},l?24:72);
      ring.m.st=S(0xb78a58,M_METAL,.24f,0,.80f);
      ring.turn({0,0,0},{0,0,1},{{.285f,.109f},{.282f,.110f}},l?24:72);
    }
    if(k==VK_SPORT||k==VK_COMPACT||k==VK_MUSCLE){
      float dz=k==VK_SPORT?.040f:k==VK_COMPACT?.034f:.054f;
      for(size_t i=0;i<ws.size();++i)for(auto &wheel:q.w[i])for(auto &v:wheel.v)v.p.z+=dz;
    }
    if(k==VK_VAN||k==VK_TRUCK){
      float dz=k==VK_VAN?.026f:-.014f;
      for(size_t i=0;i<ws.size();++i)for(int l=0;l<3;l++)for(auto &v:q.w[i][l].v)v.p.z+=dz;
    }
  }
}

} // namespace HAL
