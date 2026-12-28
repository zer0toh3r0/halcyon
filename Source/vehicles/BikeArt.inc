#include "vehicles/RiderWorks.inc"

struct BikeArt {
  GpuMesh part[BIKE_N][BP_N][3];
  GpuMesh kit[4][BP_N][3];
  int verts[BIKE_N][3] = {};
  static void make(int b, int q, Mesh *m) {
    std::vector<BikeKit> k;
    k.reserve(BP_N);
    for (int i=0;i<BP_N;i++) k.emplace_back(m+i,q);
    if (b >= 4) {
      RiderWorks(k.data(),b).build();
      return;
    }
    if (b == 0) sport(k.data());
    else if (b == 1) chopper(k.data());
    else if (b == 2) scooter(k.data());
    else bmx(k.data());
    bikeFinish(b,q,m,false);
  }
  void init() {
    for (int b = 0; b < BIKE_N; b++)
      for (int q = 0; q < 3; q++) {
        Mesh m[BP_N];
        make(b,q,m);
        if(b<4 && b!=2 && q){
          Mesh alt[BP_N];
          bikeFinish(b,q,alt,true);
          for(int i=0;i<BP_N;i++)if(!alt[i].i.empty())kit[b][i][q].upload(alt[i]);
        }
        for (int i = 0; i < BP_N; i++)
          if (!m[i].i.empty()) {
            part[b][i][q].upload(m[i]);
            verts[b][q] += (int)m[i].v.size() * (i == BP_PEDAL ? 2 : 1);
          }
      }
  }

  static void bikeFinish(int b,int q,Mesh *m,bool special) {
    const auto &s=VEH[VK_SPORTBIKE+b];
    BikeKit frame(&m[BP_BODY],q),fork(&m[BP_LEGS],q),bar(&m[BP_BARS],q);
    const Finish gun=S(0x30363c,M_METAL,.24f,0,.60f),casing=S(0x0d1116,M_METAL,.34f,0,.31f),
      alloy=S(0xb3bdc2,M_METAL,.22f,0,.84f), red=S(0xff3519,M_GLOW,.16f,.32f),
      accent=S(b==3?0xcbff2a:b==2?0xffba39:b==1?0xc559ff:0x39eeff,M_GLOW,.17f,.203f);
    if(!special){
      if(b==0){
        frame.m.st=casing;
        frame.hull({{.526f,.953f,.11f,.039f},{.621f,.897f,.132f,.021f},{.715f,.839f,.097f,.015f},{.772f,.788f,.024f,.019f}},18,.79f);
        for(float sign:{-1.f,1.f}){

          frame.m.st=S(0xc0eaff,M_GLOW,.21f,.165f);frame.bar({.754f,.800f,.059f*sign},{.60f,.881f,.162f*sign},.0045f);
        }
      } else if(b==1){
        // Ventilated left and right engine covers in machined aluminium.
        for(int i:{-1,1}){
          float z=i*.232f;
          Pen p(&m[BP_BODY]); vec3 a{.046f,.425f,z},axis{0,0,float(i)};
          p.m.st=gun;p.turn(a,axis,{{.072f,-.137f},{.105f,-.055f},{.108f,-.013f},{.098f,.006f},{.076f,.002f},{.068f,-.006f},{.001f,-.006f}},q?32:10);
          p.m.st=alloy;p.turn(a,axis,{{.101f,.0f},{.097f,.009f},{.093f,.011f},{.085f,.011f},{.079f,.006f},{.072f,-.002f}},q?36:10);
          if(q)for(int j=-2;j<=2;j++) {
            float y=.426f+j*.022f;
            float l=sqrtf(.00456f-(y-.425f)*(y-.425f));
            frame.m.st=alloy;frame.bar({.046f-l,y,z+.001f*i},{.046f+l,y,z+.001f*i},.0037f);
            if(q==2){
              float t=(j+2)*TAU/5.f;
              vec3 c=a+vec3{.09f*cosf(t),.09f*sinf(t),i*.011f};
              frame.m.st=gun;frame.bar(c,c+axis*.002f,.0035f,6);
            }
          }
        }
      } else if(b==2){
        // Ciao Ion. A moulded parcel case, latch, brake lens and cooling slots.
        for(float z:{-.126f,.126f}){
          frame.m.st=alloy;frame.bar({-.47f,.585f,z},{-.714f,.723f,z},.014f);
          frame.m.st=gun;frame.bar({-.74f,.679f,z},{-.43f,.677f,z},.018f);
        }
        auto parcel=[&](float t,float y,float a,float w){
          const float cs=cosf(t),sn=sinf(t);
          return vec3{-.693f+a*sgn(cs)*powf(fabsf(cs),.526f),y,w*sgn(sn)*powf(fabsf(sn),.526f)};
        };
        std::vector<Ring> layers;
        auto belt=[&](float y0,float a0,float w0,float y1,float a1,float w1){
          const Finish& paint=frame.m.st;
          auto ring=[&](float y,float a,float w){
            layers.push_back({{-.693f,y,0},{a,0,0},{0,0,-w},paint.col,paint.mat,paint.rough});
          };
          if(layers.empty())ring(y0,a0,w0);
          ring(y1,a1,w1);
        };
        auto mould=[&](){
          frame.m.loft(layers.data(),(int)layers.size(),frame.n(44),false,.526f);
          layers.clear();
        };
        frame.m.st=casing;
        belt(.677f,.0002f,.0002f,.68f,.112f,.151f);mould();
        frame.m.st=gun;
        belt(.68f,.112f,.151f,.689f,.142f,.181f);
        belt(.689f,.142f,.181f,.709f,.155f,.197f);
        belt(.709f,.155f,.197f,.757f,.162f,.205f);
        belt(.757f,.162f,.205f,.822f,.166f,.209f);
        belt(.822f,.166f,.209f,.835f,.164f,.207f);mould();
        frame.m.st=casing;belt(.835f,.164f,.207f,.843f,.164f,.207f);mould();
        frame.paint();
        belt(.843f,.164f,.207f,.851f,.168f,.211f);
        belt(.851f,.168f,.211f,.866f,.164f,.208f);
        belt(.866f,.164f,.208f,.88f,.153f,.196f);
        belt(.88f,.153f,.196f,.894f,.128f,.166f);
        belt(.894f,.128f,.166f,.905f,.083f,.102f);
        belt(.905f,.083f,.102f,.908f,.0001f,.0001f);mould();
        auto rail=[&](float a,float c,float y0,float y1,float d){
          frame.skin(16,2,[&](float u,float v){
            float y=lerpM(y0,y1,v),w=(y-.757f)/.065f;
            return parcel(lerpM(c,a,u),y,.162f+.004f*w+d,.205f+.004f*w+d);
          },false);
        };
        frame.m.st=casing;rail(PI-.51f,PI+.51f,.769f,.819f,.0015f);
        frame.m.st=red;rail(PI-.463f,PI+.463f,.787f,.807f,.003f);
        frame.m.st=alloy;frame.rbox({-.858f,.747f,0},{.006f,.017f,.021f},.005f);
        frame.m.st=casing;frame.rbox({-.865f,.747f,0},{.002f,.003f,.009f},.002f);
        if(q)for(float sign:{-1.f,1.f})for(int j=0;j<4;j++){
          frame.m.st=j==3?accent:casing;
          float x=-.059f+.024f*j;
          auto P=[&](float t){
            float y=.729f+.074f*t, side=.201f+.008f*t;
            float w=x+.024f*t;
            return vec3{-.693f+w,y,sign*(side+.002f-.001f*fabsf(w)*20.f)};
          };
          frame.pipe({P(0),P(.415f),P(1)},.0046f,.0046f,8,2);
        }
      } else {
        frame.m.st=gun;frame.bar({.295f,.684f,0},{.241f,.511f,0},.0095f);
        for(float z:{-.010f,.010f}){
          frame.m.st=alloy;frame.bar({.295f,.684f,z},{.241f,.511f,z},.0032f);
        }
      }
      return;
    }
    // Special components use the same local coordinate systems as the normal moving parts.
    for(int j=0;j<2;j++){
      vec3 a{j?s.axR:s.axF,s.wheelR,0};
      Pen p(&m[j?BP_WHEEL_R:BP_WHEEL_F]);
      const float r=b==0?.217f:b==1?(j?.23f:.257f):.202f;
      for(float z:{-1.f,1.f}){
        vec3 axis{0,0,z};
        float h=b==3?.024f:b==0?(j?.08f:.057f):(j?.082f:.041f);
        p.m.st=accent;p.turn(a,axis,{{r,h},{r*.975f,h+.001f}},q==2?54:24);
        if((b==3&&j)||(b==0&&j)){
          p.m.st=casing;
          p.turn(a,axis,{{r*.98f,h},{r*.90f,h+.0015f},{r*.72f,h+.004f},{r*.34f,h+.009f},{r*.238f,h}},q==2?54:24);
          p.m.st=gun;p.turn(a,axis,{{r*.395f,h+.0085f},{r*.355f,h+.012f},{r*.31f,h+.012f},{r*.27f,h+.006f}},q==2?44:22);
          if(q==2){
            p.m.st=alloy;
            p.turn(a,axis,{{r*.353f,h+.0126f},{r*.34f,h+.013f}},44);
          }
          for(int i=0;i<6;i++) {
            auto pt=[&](float t,float v){
              float rad=.391f+.505f*t;
              float f=TAU*(i+.025f+.182f*t+.135f*t*t+v*(.048f+.384f*t*(2.f-t)))/6.f;
              return a+vec3{r*rad*cosf(f),r*rad*sinf(f),z*(h+.0105f-.0065f*t+.0013f*sinf(PI*v))};
            };
            auto line=[&](float u,float v,Finish mat){
              p.m.st=mat;
              int N=q==2?9:4;
              for(int l=0;l<N;l++){
                float s=float(l)/N,e=float(l+1)/N;
                vec3 A=pt(s,u),B=pt(e,u),C=pt(e,v),D=pt(s,v);
                if(z>0)p.m.quad(A,B,C,D);else p.m.quad(D,C,B,A);
              }
            };
            line(0,.14f,alloy);line(.14f,.56f,accent);line(.56f,1,gun);
          }
        }
      }
    }
    if(b==0)for(float z:{-1.f,1.f}){
      // Twin cartridge panniers behind the rider and split blades below the fairing.
      frame.m.st=gun;
      const std::vector<vec4> pod={{-.992f,.719f,.048f,.061f},{-.951f,.732f,.073f,.091f},
                 {-.88f,.741f,.094f,.114f},{-.711f,.729f,.098f,.109f},{-.638f,.719f,.096f,.098f},
                 {-.563f,.71f,.074f,.081f},{-.54f,.708f,.047f,.060f}};
      frame.hull(pod,22,.58f,z*.203f);
      auto mount=[&](float u,float v,float off){
        float x=-.913f+.304f*u;
        auto p=BikeKit::bikeAt(pod,x);
        float w=powf(1-powf(fabsf(v),2.f/.58f),.29f)*p.z;
        return vec3{x,p.y+p.w*v,z*(.203f+w+off)};
      };
      frame.m.st=casing;frame.skin(14,8,[&](float x,float y){
        float t=z>0?x:1-x,h=2*y-1;
        return mount(t+.032f*(1.f-2*t)*powf(h,6.f),h*.562f,.003f);
      },false);
      frame.m.st=accent;
      frame.pipe({mount(.054f,.333f,.005f),mount(.35f,.333f,.005f),mount(.7f,.333f,.005f),mount(.938f,.333f,.005f)},.004f,.003f,8,3);
      for(int i=0;i<4;i++)frame.bar(mount(.2f+i*.092f,-.345f,.005f),mount(.244f+i*.092f,.066f,.005f),.004f);
      frame.m.st=red;frame.bar({-.995f,.707f,z*.163f},{-.995f,.716f,z*.243f},.006f);
      frame.paint();frame.hull({{.361f,.772f,.106f,.052f},{.462f,.725f,.095f,.041f},{.687f,.752f,.052f,.033f},{.755f,.77f,.012f,.014f}},20,.72f,z*.179f);
      frame.m.st=accent;frame.pipe({{.459f,.721f,z*.274f},{.56f,.728f,z*.263f},{.687f,.752f,z*.231f},{.723f,.762f,z*.214f}},.0048f,.0036f,8,4);
      fork.m.st=accent;
      vec3 stem{s.axF-.012f,s.wheelR+.02f,z*.119f}, tilt{-sinf(BIKE[0].rake),cosf(BIKE[0].rake),0};
      fork.bar(stem+tilt*.023f,stem+tilt*.235f,.0035f);
    }
    if(b==1){
      Pen halo(&m[BP_BARS]);
      const vec3 h{.747f,.80f,0};
      halo.m.st=gun;halo.turn(h,{1,0,0},{{.089f,-.107f},{.105f,-.026f},{.104f,.01f},{.093f,.019f},{.079f,.014f}},44);
      halo.m.st=accent;halo.turn(h,{1,0,0},{{.099f,.017f},{.094f,.020f},{.09f,.019f}},44);
      for(float z:{-1.f,1.f}){
        frame.m.st=alloy;
        frame.pipe({{.197f,.539f,.173f*z},{.316f,.39f,.225f*z},{.297f,.228f,.243f*z},{.091f,.193f,.251f*z},
                    {-.398f,.23f,.27f*z},{-.603f,.331f,.27f*z},{-.752f,.402f,.27f*z}},.027f,.042f,16,5);
        Pen exhaust(&m[BP_BODY]); vec3 lip{-.959f,.504f,.27f*z}, axis=norm(vec3{-1,.492f,0});
        exhaust.m.st=gun;exhaust.turn(lip,axis,{{.038f,-.32f},{.048f,-.28f},{.051f,-.24f},{.05f,-.045f},{.044f,0}},22);
        exhaust.m.st=alloy;
        exhaust.turn(lip,axis,{{.047f,-.296f},{.051f,-.276f},{.051f,-.257f},{.05f,-.25f}},22);
        exhaust.turn(lip,axis,{{.05f,-.043f},{.052f,-.026f},{.05f,-.006f},{.047f,.002f},{.038f,.003f},{.036f,-.004f}},26);
        exhaust.m.st=casing;exhaust.turn(lip,axis,{{.036f,-.004f},{.034f,-.059f},{.0001f,-.066f}},22);
        frame.m.st=accent;
        frame.bar(lip-axis*.059f+vec3{.015f,.033f,.036f*z},lip-axis*.241f+vec3{.015f,.033f,.036f*z},.0038f,10);
      }
    }
    if(b==3)for(float z:{-1.f,1.f}){
      vec3 p{s.axF,s.wheelR,.056f*z};
      vec3 ax{-sinf(BIKE[3].rake),cosf(BIKE[3].rake),0};
      vec3 knee=BIKE[3].head-ax*.085f+vec3{.016f,-.022f,.052f*z};
      auto cap=[&](float h){return lerpM(p+vec3{-.006f,.1f,0},knee,h);};
      bar.m.st=gun;
      bar.pipe({p,cap(0),cap(.55f),cap(.948f)},.014f,.019f,12,5);
      for(int j=0;j<3;j++){
        float f=.19f+.244f*j;
        bar.m.st=accent;bar.bar(cap(f),cap(f+.041f),.0195f,14);
      }
      vec3 top=BIKE[3].head+ax*.055f, seat{-.195f,.535f,0};
      frame.m.st=gun;
      frame.bar(lerpM(seat,top,.114f)+vec3{0,0,.009f*z},lerpM(seat,top,.928f)+vec3{0,0,.009f*z},.017f,14);
      frame.m.st=accent;
      frame.bar(lerpM(seat,top,.171f)+vec3{0,0,.026f*z},lerpM(seat,top,.893f)+vec3{0,0,.026f*z},.0035f,10);
    }
  }
  // A 900 cc sports machine: alloy twin-spar frame, full fairing, upside-down fork, underslung four-into-one with a can on the right.
  static void sport(BikeKit *k) {
    const VehSpec &s = VEH[VK_SPORTBIKE];
    const BikeGeo &g = BIKE[0];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    {
      BikeKit &w = k[BP_WHEEL_F];
      w.tyre(af, s.wheelR, .060f, .222f);
      w.cast(af, .218f, .050f, 0x8e979c, 7);
      for (float z : {-.072f, .072f}) w.disc(af + vec3{0, 0, z}, .155f, .105f, 0xc9a24a);
    }
    {
      BikeKit &w = k[BP_WHEEL_R];
      w.tyre(ar, s.wheelR, .092f, .222f);
      w.cast(ar, .218f, .078f, 0x8e979c, 7);
      w.disc(ar + vec3{0, 0, .098f}, .110f, .072f, 0x9a9ea2);
      w.sprocket(ar + vec3{0, 0, -.108f}, .098f, 42, 0xb8a05a);
    }
    {
      BikeKit &f = k[BP_LEGS];
      for (float z : {-.098f, .098f}) {
        vec3 b = af + vec3{-.012f, .02f, z}, t = b + ax * .36f;
        f.chrome();
        f.bar(b, t, .021f, 12);
        f.dark();
        f.rbox(af + vec3{0, .0f, z}, {.030f, .042f, .017f}, .010f, g.rake);
        vec3 c = af + vec3{-.110f, .085f, z * .92f};
        f.st(0xc9a24a, M_METAL, .3f, .8f);
        f.rbox(c, {.024f, .050f, .022f}, .010f, .5f);
        f.bolt(c + vec3{0, .02f, z > 0 ? .022f : -.022f}, sgn(z));
        f.bolt(c + vec3{0, -.02f, z > 0 ? .022f : -.022f}, sgn(z));
      }
      f.dark();
      f.bar(af - vec3{0, 0, .115f}, af + vec3{0, 0, .115f}, .012f);
      f.paint();
      f.skin(16, 10, [&](float u, float v) {
        float a = lerpM(.10f, 2.35f, u), t = (v - .5f) * 2, w = .074f * smooth(-.02f, .16f, std::min(u, 1.05f - u));
        float r = .326f - .030f * powf(fabsf(t), 2.6f);
        return af + vec3{cosf(a) * r, sinf(a) * r, t * w};
      });
      f.plastic();
      for (float z : {-.082f, .082f}) f.bar(af + vec3{.02f, .10f, z}, af + vec3{.04f, .31f, z * .85f}, .008f, 6);
    }
    {
      BikeKit &f = k[BP_BARS];
      for (float z : {-.098f, .098f}) {
        vec3 b = af + vec3{-.012f, .02f, z};
        f.st(0xd6a53a, M_METAL, .26f, .85f);
        f.bar(b + ax * .30f, b + ax * .635f, .027f, 14);
        f.chrome();
        f.bar(b + ax * .635f, b + ax * .650f, .020f, 10);
      }
      f.dark();
      f.rbox(g.head + ax * -.10f + vec3{.045f, 0, 0}, {.050f, .016f, .128f}, .008f, g.rake);
      f.rbox(g.head + ax * .055f + vec3{.045f, 0, 0}, {.045f, .011f, .126f}, .006f, g.rake);
      f.steel();
      f.bar(g.head - ax * .13f, g.head + ax * .075f, .020f, 10);
      for (float z : {-1.f, 1.f}) {
        vec3 gp{g.grip.x, g.grip.y, g.grip.z * z}, in = gp + vec3{.055f, .012f, -z * .165f}, d = norm(gp - in);
        f.dark();
        f.bar(in, gp + d * .05f, .011f, 8);
        f.rubber();
        f.m.cyl(gp - d * .062f, gp + d * .062f, .0165f, .0165f, f.n(12));
        f.steel();
        f.m.cyl(gp + d * .062f, gp + d * .080f, .0165f, .013f, f.n(10));
        f.lever(gp, z, .013f);
        if (q) {
          f.st(0x5a4a20, M_PLAIN, .3f);
          if (z > 0) f.m.cyl(in + vec3{.03f, .03f, 0}, in + vec3{.03f, .07f, 0}, .018f, .018f, f.n(10));
          f.plastic();
          f.rbox(gp - d * .088f + vec3{0, .006f, 0}, {.016f, .020f, .018f}, .005f);
          f.pipe(
              {gp - d * .09f + vec3{.02f, 0, 0}, gp + vec3{.12f, -.02f, -z * .10f}, g.head + vec3{.10f, -.10f, z * .06f}, g.head + vec3{.02f, -.26f, z * .06f}},
              .0036f, .0036f, 5, 5, false);
        }
      }
    }
    {
      BikeKit &a = k[BP_ARM];
      a.st(0xb2b7bb, M_METAL, .34f, .7f);
      for (float z : {-1.f, 1.f}) {
        Ring gg[4];
        vec3 P[] = {g.pivot + vec3{0, 0, z * .070f}, g.pivot + vec3{-.12f, .0f, z * .105f}, ar + vec3{.13f, .012f, z * .128f}, ar + vec3{-.055f, 0, z * .126f}};
        float h[] = {.030f, .040f, .032f, .024f};
        for (int i = 0; i < 4; i++) gg[i] = {P[i], {0, h[i], 0}, {0, 0, .016f}, a.m.st.col, M_METAL, .34f};
        a.m.loft(gg, 4, a.n(12), true, .45f);
        a.m.st.param = .7f;
        if (q) {
          a.dark();
          a.rbox(ar + vec3{-.02f, 0, z * .144f}, {.030f, .014f, .004f}, .003f);
          a.steel();
          a.m.cyl(ar + vec3{0, 0, z * .142f}, ar + vec3{0, 0, z * .156f}, .015f, .013f, 6);
          a.st(0xb2b7bb, M_METAL, .34f, .7f);
        }
      }
      a.rbox(g.pivot + vec3{-.115f, 0, 0}, {.030f, .032f, .100f}, .010f);
      a.chain({.0f + g.pivot.x + .10f, g.pivot.y - .005f, 0}, .036f, ar, .098f, -.108f);
      a.plastic();
      a.skin(9, 6, [&](float u, float v) {
        float t = lerpM(.55f, 2.0f, u), z = (v - .5f) * .196f;
        return ar + vec3{cosf(t) * .328f, sinf(t) * .328f - .012f * fabsf(z) * 8, z};
      });
      a.rbox({(g.pivot.x + ar.x) * .5f + .03f, g.pivot.y + .068f, -.112f}, {.20f, .010f, .014f}, .006f, .17f);
      if (q) {
        a.dark();
        a.rbox(ar + vec3{.10f, .105f, .095f}, {.034f, .026f, .020f}, .008f, .4f);
      }
    }
    BikeKit &b = k[BP_BODY];
    // frame, engine and plumbing
    b.st(0xc3c7ca, M_METAL, .32f, .75f);
    for (float z : {-1.f, 1.f}) {
      Ring r[5];
      vec3 P[] = {{.375f, .845f, z * .055f}, {.250f, .775f, z * .125f}, {.040f, .640f, z * .150f}, {-.150f, .520f, z * .140f}, {-.235f, .385f, z * .118f}};
      float h[] = {.050f, .046f, .044f, .046f, .060f};
      for (int i = 0; i < 5; i++) {
        vec3 d = norm(P[std::min(4, i + 1)] - P[std::max(0, i - 1)]);
        r[i] = {P[i], norm(vec3{-d.y, d.x, 0}) * h[i], {0, 0, .016f}, b.m.st.col, M_METAL, .32f};
      }
      b.m.loft(r, 5, b.n(12), true, .40f);
      b.m.st.param = .75f;
      b.bolt({-.235f, .425f, z * .134f}, z, .017f);
    }
    b.dark();
    b.rbox({-.02f, .400f, 0}, {.215f, .105f, .115f}, .035f);
    b.rbox({.105f, .565f, 0}, {.095f, .125f, .145f}, .020f, -.38f);
    b.rbox({.150f, .680f, 0}, {.080f, .030f, .150f}, .015f, -.38f);
    b.rbox({.04f, .262f, 0}, {.150f, .050f, .078f}, .025f);
    if (q) {
      b.steel();
      for (float z : {-1.f, 1.f}) {
        b.rev({z > 0 ? -.085f : .070f, .405f, z * .118f},
              z > 0 ? std::vector<vec2>{{0, .040f}, {.060f, .038f}, {.085f, .022f}, {.092f, 0}}
                    : std::vector<vec2>{{.074f, 0}, {.068f, -.020f}, {.048f, -.032f}, {0, -.034f}},
              b.n(24));
        for (int i = 0; i < 7; i++) {
          float t = TAU * i / 7;
          b.bolt({(z > 0 ? -.085f : .070f) + cosf(t) * .078f, .405f + sinf(t) * .078f, z * .130f}, z, .006f);
        }
      }
    }
    if (q) {
      b.st(0x1a1b1e, M_METAL, .6f, .2f);
      for (int i = 0; i < 7; i++) b.rbox({.100f + .012f * i - .010f, .500f + .030f * i, 0}, {.092f, .005f, .152f}, .003f, -.38f);
    }
    b.st(0x232428, M_PLAIN, .7f);
    b.rbox({.325f, .570f, 0}, {.022f, .150f, .104f}, .008f, -.12f);
    if (q == 2) {
      b.st(0x3a3c40, M_METAL, .5f, .4f);
      for (int i = 0; i < 14; i++) b.m.box({.350f - .012f * (i - 7) * .1f, .430f + i * .021f, 0}, {.0035f, .003f, .098f});
    }
    b.st(0x9a8c74, M_METAL, .30f, .85f);
    if (q)
      for (float z : {-.108f, -.036f, .036f, .108f})
        b.pipe({{.190f, .610f, z}, {.265f, .565f, z}, {.290f, .420f, z * .9f}, {.250f, .270f, z * .6f}, {.130f, .200f, z * .35f + .02f}, {.0f, .192f, .030f}},
               .019f, .020f, b.n(10), 4, false);
    b.pipe({{.02f, .192f, .030f}, {-.16f, .200f, .060f}, {-.330f, .285f, .118f}, {-.450f, .375f, .150f}}, .026f, .026f, b.n(12), 5);
    {
      vec3 a{-.440f, .368f, .150f}, e{-.880f, .600f, .178f};
      b.st(0x34363a, M_METAL, .28f, .6f);
      Ring r[5];
      vec3 d = norm(e - a), v = norm(vec3{-d.y, d.x, 0});
      float t[] = {0, .06f, .10f, .92f, 1}, w[] = {.028f, .040f, .056f, .056f, .046f};
      for (int i = 0; i < 5; i++)
        r[i] = {lerpM(a, e, t[i]), v * w[i] * 1.12f, {0, 0, w[i] * .92f}, i < 2 || i > 3 ? rgb(0xb0b4b8) : rgb(0x26282c), M_METAL, .3f};
      b.m.loft(r, 5, b.n(18));
      b.m.st = S(0x08080a, M_PLAIN, .9f);
      b.m.cyl(e + d * .001f, e + d * .004f, .030f, .030f, b.n(12));
      if (q) {
        b.steel();
        vec3 c = lerpM(a, e, .62f);
        b.m.cyl(c - d * .012f, c + d * .012f, .0605f, .0605f, b.n(18), false);
        b.bar(c + v * .05f, {-.42f, .70f, .125f}, .008f, 6);
      }
    }
    // tank, seat and tail
    b.paint();
    b.hull({{-.150f, .800f, .070f, .040f},
            {-.120f, .822f, .098f, .066f},
            {-.040f, .848f, .128f, .092f},
            {.060f, .868f, .150f, .106f},
            {.160f, .872f, .156f, .104f},
            {.250f, .862f, .138f, .090f},
            {.320f, .846f, .100f, .066f},
            {.360f, .832f, .050f, .040f}},
           24, .78f);
    if (q) {
      b.steel();
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.130f, .977f, 0}) * mQuat(qaxis({1, 0, 0}, PI / 2));
      b.rev({0, 0, 0}, {{0, .0f}, {.030f, .0f}, {.036f, .008f}}, b.n(20));
      b.dark();
      b.rev({0, 0, 0}, {{.036f, .008f}, {.040f, .012f}}, b.n(20));
      b.m.X = X;
    }
    b.st(0x1b1b1e, M_CLOTH, .7f);
    b.hull({{-.460f, .842f, .110f, .020f},
            {-.420f, .822f, .128f, .030f},
            {-.330f, .804f, .134f, .032f},
            {-.220f, .798f, .120f, .032f},
            {-.130f, .806f, .080f, .030f}},
           18, .7f);
    b.hull({{-.790f, .952f, .060f, .016f},
            {-.740f, .950f, .086f, .026f},
            {-.600f, .922f, .098f, .030f},
            {-.500f, .896f, .096f, .028f},
            {-.465f, .880f, .080f, .018f}},
           16, .7f);
    b.paint();
    {
      const std::vector<vec4> tail = {{-1.000f, .925f, .030f, .020f}, {-.960f, .918f, .066f, .034f}, {-.860f, .895f, .098f, .054f},
                                      {-.700f, .855f, .122f, .066f},  {-.520f, .800f, .132f, .066f}, {-.360f, .748f, .126f, .054f},
                                      {-.220f, .712f, .105f, .040f}};
      b.hull(tail, 20, .72f);
      b.decal(tail, .72f, {-.80f, .880f}, {-.56f, .812f}, .028f, BikeKit::t900);
    }
    b.plastic();
    b.hull({{-.90f, .815f, .040f, .020f}, {-.70f, .770f, .080f, .034f}, {-.45f, .715f, .090f, .040f}, {-.30f, .670f, .090f, .040f}}, 10, .6f);
    b.pipe({{-.86f, .820f, 0}, {-.94f, .770f, 0}, {-1.000f, .690f, 0}}, .018f, .012f, b.n(6), 3);
    b.plate({-1.012f, .665f, 0}, -.30f);
    for (float z : {-1.f, 1.f}) b.blinker({-.93f, .800f, 0}, {-.95f, .790f, z * .115f});
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.hull({{-1.008f, .922f, .034f, .013f}, {-.985f, .921f, .060f, .017f}, {-.955f, .919f, .072f, .012f}}, 12, .6f);
    // fairing: nose, windscreen, side panels with a dark vent, belly pan
    b.paint();
    b.hull({{.300f, .850f, .150f, .060f},
            {.400f, .858f, .182f, .082f},
            {.500f, .852f, .184f, .098f},
            {.600f, .826f, .156f, .096f},
            {.690f, .792f, .104f, .072f},
            {.745f, .768f, .048f, .038f},
            {.758f, .762f, .012f, .012f}},
           32, .80f);
    b.plastic();
    b.hull({{.290f, .850f, .138f, .050f}, {.302f, .850f, .149f, .059f}}, 26, .80f);
    b.hull({{.22f, .790f, .120f, .040f}, {.44f, .800f, .150f, .050f}}, 14, .7f);
    b.m.st = S(0x1b2633, M_METAL, .082f, 0, .34f);
    b.skin(
        18, 19,
        [&](float u, float v) {
          float a = (u - .5f) * 2.5f, w = lerpM(.150f, .098f, v * v), x = lerpM(.610f, .350f, v), y = lerpM(.918f, 1.082f, sinf(v * 1.45f));
          return vec3{x - .085f * (1 - cosf(a)) * lerpM(1.2f, .8f, v), y - .02f * (1 - cosf(a)), w * sinf(a) * 1.02f};
        },
        false);
    for (float z : {-1.f, 1.f}) {
      b.m.st = S(0xdfe8ee, M_PLAIN, .06f, .05f);
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.700f, .812f, z * .068f}) * mQuat(qmul(qaxis({0, 1, 0}, -z * .62f), qaxis({0, 0, 1}, .52f)));
      b.m.ball({0, 0, 0}, {.022f, .026f, .050f}, b.n(14), b.n(8));
      if (q) {
        b.plastic();
        b.m.ball({-.007f, 0, 0}, {.022f, .034f, .060f}, b.n(14), b.n(8));
      }
      b.m.X = X;
      auto side = [&](float u, float v) {
        static const vec2 zp[] = {{0, .146f}, {.14f, .176f}, {.42f, .200f}, {.60f, .176f}, {.85f, .166f}, {1, .136f}};
        int k = 0;
        while (k < 4 && v > zp[k + 1].x) k++;
        float w = lerpM(zp[k].y, zp[k + 1].y, sat((v - zp[k].x) / (zp[k + 1].x - zp[k].x))), xf = .672f - .52f * v + .205f * v * v,
              xr = .075f - .09f * v - .25f * v * v + .030f * sinf(v * PI * 3) * v;
        return vec3{lerpM(xf, xr, u), .812f - .555f * v + .018f * sinf(u * PI) * v, z * w * (1 - .34f * (1 - u) * (1 - u)) - z * .012f * u * u};
      };
      b.paint();
      if (z > 0)
        b.skin(21, 21, side);
      else
        b.skin(21, 21, [&](float u, float v) { return side(1 - u, v); });
      if (q) {
        auto on = [&](float u, float v, float h) {
          vec3 p = side(u, v);
          p.z += z * h;
          return p;
        };
        auto patch = [&](float u0, float u1, float v0, float v1, float sk, float h) {
          b.skin(
              12, 6,
              [&](float u, float v) {
                float uu = z > 0 ? u : 1 - u, vv = lerpM(v0, v1, v);
                return on(lerpM(u0, u1, uu) + sk * (vv - v0), vv, h);
              },
              false);
        };
        b.st(0x25292e,M_METAL,.31f,.44f);
        patch(.0f,1.f,.714f,1.f,0,.0036f);
        b.st(0xc2c9c9,M_METAL,.24f,.7f);
        patch(.0f,1.f,.701f,.716f,0,.0048f);
        auto scoop=[&](float s,float t,float lift){
          float v=.454f+t*.396f, u=.093f+.173f*t+(.339f-.047f*t)*s;
          const float rim=smooth(.0f,.154f,s)*smooth(1,.80f,s)*smooth(0,.188f,t)*smooth(1,.819f,t);
          return on(u,v,lift+.002f+rim*(.018f+.027f*t));
        };
        auto vent=[&](float x,float y,float a,float c,float h){
          b.skin(10,12,[&](float s,float t){return scoop(lerpM(x,y,z>0?s:1-s),lerpM(a,c,t),h);},false);
        };
        b.st(0x303940,M_METAL,.237f,.68f);vent(0,1,0,1,0);
        b.st(0x11161c,M_PLAIN,.48f);vent(.147f,.79f,.181f,.815f,.002f);
        for(int i=0;i<4;i++){
          float x=.215f+.147f*i;
          b.st(i==0?0xb7c0c3:0x7f888e,M_METAL,.27f,.76f);
          b.skin(3,6,[&](float s,float t){
            return scoop(x+.041f*(z>0?s:1-s)+.057f*t,.267f+t*.475f,.004f+.0035f*sinf(PI*s));
          },false);
        }
        for(int i=0;i<3;i++){
          float u=.533f+.123f*i,v=.586f-.017f*i;
          b.st(0x212831,M_METAL,.31f,.51f);
          patch(u,u+.064f,.456f,v,.55f,.003f);
          b.st(0x495056,M_METAL,.28f,.61f);
          patch(u,u+.014f,.46f,v-.004f,.55f,.005f);
        }





        b.m.st = S(0xffffff, M_SIGN, .4f);
        uint32_t base = (uint32_t)b.m.out->v.size();
        const int N = 16;
        for (int i = 0; i <= N; i++)
          for (int j = 0; j < 2; j++) {
            float f = (float)i / N, u = z > 0 ? lerpM(.88f, .24f, f) : lerpM(.24f, .88f, f), v = j ? .174f : .302f;
            vec4 t = BikeKit::tShuriken;
            b.m.vert(on(u + .12f * (v - .2f), v, .0055f), {0, 0, z}, {lerpM(t.x, t.z, f), j ? t.w : t.y});
          }
        for (int i = 0; i < N; i++) {
          uint32_t v = base + i * 2;
          b.m.tri(v, v + 2, v + 3);
          b.m.tri(v, v + 3, v + 1);
        }
      }
      b.mirror({.500f, .930f, z * .150f}, {.440f, 1.010f, z * .300f}, .066f, .034f, false);
      b.blinker({.56f, .800f, z * .165f}, {.555f, .800f, z * .205f});
      // rear-set peg, heel plate and pedal
      b.steel();
      b.rbox({-.285f, .450f, z * .140f}, {.030f, .055f, .005f}, .004f, .5f);
      b.rubber();
      b.bar({-.300f, .400f, z * .140f}, {-.300f, .400f, z * .225f}, .010f, 8);
      if (q) {
        b.steel();
        b.pipe({{-.29f, .43f, z * .15f}, {-.22f, .405f, z * .155f}, {-.165f, .400f, z * .165f}}, .006f, .005f, 6, 3);
        b.rubber();
        b.bar({-.165f, .400f, z * .150f}, {-.165f, .400f, z * .195f}, .008f, 6);
      }
    }
    b.paint(.12f);
    b.hull(
        {{-.200f, .235f, .115f, .040f}, {-.02f, .190f, .125f, .055f}, {.180f, .195f, .110f, .060f}, {.300f, .245f, .070f, .045f}, {.360f, .280f, .030f, .020f}},
        14, .7f);
    if (q) {
      b.plastic();
      b.rbox({.420f, .945f, 0}, {.022f, .035f, .085f}, .010f, .55f);
      b.m.st = S(0xe9ede6, M_PLAIN, .3f, .12f);
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.408f, .962f, 0}) * mQuat(qaxis({0, 0, 1}, .55f + PI));
      for (float z : {-.038f, .038f}) b.m.cyl({.010f, 0, z}, {.012f, 0, z}, .028f, .028f, b.n(16));
      b.m.X = X;
      b.steel();
      b.bar({-.10f, .52f, 0}, {-.32f, .66f, 0}, .012f, 8);
      b.st(0xd8b01a, M_METAL, .3f, .5f);
      if (q == 2)
        for (int i = 0; i < 9; i++) {
          vec3 a = lerpM(vec3{-.13f, .54f, 0}, vec3{-.29f, .642f, 0}, i / 9.f);
          b.m.cyl(a, a + vec3{-.010f, .0065f, 0}, .026f, .026f, 12);
        }
    }
    {
      BikeKit &t = k[BP_STAND];
      t.dark();
      t.pipe({{0, .30f, -.110f}, {.02f, .15f, -.150f}, {.035f, .020f, -.215f}}, .010f, .009f, t.n(8), 3);
      t.rbox({.05f, .010f, -.222f}, {.030f, .007f, .016f}, .003f);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xb6edff, M_GLOW, .5f, .55f);
      for (float z : {-1.f, 1.f}) {
        t.m.X = mTrans({.705f, .813f, z * .069f}) * mQuat(qmul(qaxis({0, 1, 0}, -z * .62f), qaxis({0, 0, 1}, .52f)));
        t.m.ball({0, 0, 0}, {.021f, .024f, .046f}, t.n(12), t.n(8));
      }
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.hull({{-1.012f, .922f, .036f, .014f}, {-.985f, .921f, .062f, .018f}, {-.955f, .919f, .073f, .013f}}, 12, .6f);
    }
  }

  // A long, low custom: raked fork, wire wheels, finned V-twin, shotgun pipes and a sissy bar.
  static void chopper(BikeKit *k) {
    const VehSpec &s = VEH[VK_CHOPPER];
    const BikeGeo &g = BIKE[1];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    {
      BikeKit &w = k[BP_WHEEL_F];
      w.tyre(af, s.wheelR, .046f, .262f);
      w.wire(af, .258f, .038f, 40, .040f, .045f);
      w.disc(af + vec3{0, 0, -.062f}, .130f, .085f, 0xc8ccd0);
    }
    {
      BikeKit &w = k[BP_WHEEL_R];
      w.tyre(ar, s.wheelR, .094f, .235f);
      w.wire(ar, .231f, .082f, 40, .055f, .070f);
      w.disc(ar + vec3{0, 0, .090f}, .130f, .085f, 0xc8ccd0);
      w.sprocket(ar + vec3{0, 0, -.104f}, .130f, 60, 0x2a2c30);
    }
    {
      BikeKit &f = k[BP_LEGS];
      for (float z : {-.090f, .090f}) {
        vec3 b = af + vec3{-.030f, -.005f, z};
        f.chrome();
        f.bar(b, b + ax * .34f, .029f, 14);
        f.m.ball(b, {.029f, .029f, .029f}, f.n(12), f.n(8));
        f.bar(b + ax * .34f, b + ax * .355f, .032f, 14);
      }
      f.steel();
      f.bar(af - vec3{0, 0, .110f}, af + vec3{0, 0, .110f}, .011f);
      f.chrome();
      if (q) f.rbox(af + vec3{-.105f, .088f, -.066f}, {.024f, .045f, .024f}, .010f, .7f);
      f.paint();
      f.skin(14, 8, [&](float u, float v) {
        float a = lerpM(.55f, 2.45f, u), t = (v - .5f) * 2;
        return af + vec3{cosf(a) * (.350f - .024f * t * t), sinf(a) * (.350f - .024f * t * t), t * .066f * smooth(-.04f, .12f, std::min(u, 1.02f - u))};
      });
      f.chrome();
      if (q)
        for (float z : {-.068f, .068f}) f.bar(af + vec3{-.02f, .10f, z * 1.15f}, af + vec3{-.05f, .335f, z * .9f}, .006f, 6);
    }
    {
      BikeKit &f = k[BP_BARS];
      for (float z : {-.090f, .090f}) {
        vec3 b = af + vec3{-.030f, -.005f, z};
        f.chrome();
        f.bar(b + ax * .30f, b + ax * .735f, .0215f, 14);
      }
      for (float t : {-.075f, .070f}) {
        f.chrome();
        f.rbox(g.head + ax * t + vec3{.032f, 0, 0}, {.050f, .013f, .118f}, .010f, g.rake);
      }
      f.steel();
      f.bar(g.head - ax * .10f, g.head + ax * .09f, .022f, 12);
      vec3 rs = g.head + ax * .085f + vec3{.030f, 0, 0};
      f.chrome();
      for (float z : {-.045f, .045f}) f.pipe({rs + vec3{0, 0, z}, rs + vec3{-.030f, .060f, z}, rs + vec3{-.070f, .105f, z}}, .013f, .013f, f.n(10), 3);
      vec3 c = rs + vec3{-.070f, .108f, 0}, gr = g.grip;
      for (float z : {-1.f, 1.f}) {
        std::vector<vec3> a = {c,
                               c + vec3{.006f, .004f, z * .10f},
                               c + vec3{-.02f, .060f, z * .215f},
                               {gr.x + .115f, gr.y + .012f, z * (gr.z - .075f)},
                               {gr.x + .045f, gr.y + .004f, z * (gr.z - .020f)},
                               {gr.x - .045f, gr.y - .012f, z * (gr.z + .018f)}};
        f.chrome();
        f.pipe(a, .0125f, .0125f, f.n(12), 5);
        vec3 e = a[5], d = norm(a[5] - a[4]);
        f.rubber();
        f.m.cyl(vec3{gr.x, gr.y, z * gr.z} - d * .062f, vec3{gr.x, gr.y, z * gr.z} + d * .066f, .0185f, .0185f, f.n(14));
        f.chrome();
        f.m.cyl(e + d * .010f, e + d * .022f, .020f, .017f, f.n(12));
        if (q) {
          vec3 gp{gr.x, gr.y, z * gr.z}, o = norm(cross(vec3{0, 1, 0}, d)) * -z;
          if (dot(o, vec3{1, 0, 0}) < 0) o = -o;
          f.pipe({gp - d * .085f + o * .02f, gp - d * .05f + o * .058f, gp + d * .03f + o * .060f, gp + d * .07f + o * .052f}, .006f, .0045f, 6, 4);
          f.m.cyl(gp - d * .100f, gp - d * .068f, .024f, .024f, f.n(12));
          f.plastic();
          f.pipe({gp - d * .09f + vec3{.01f, -.015f, 0}, c + vec3{.05f, .02f, z * .12f}, g.head + vec3{.07f, -.06f, z * .05f},
                  g.head + vec3{-.04f, -.20f, z * .05f}},
                 .0045f, .0045f, 5, 5, false);
          f.mirror(gp - d * .08f + vec3{0, .02f, 0}, gp + vec3{.035f, .125f, z * .035f}, .050f, .034f, true);
        }
      }
      f.chrome();
      vec3 L{.690f, .800f, 0};
      f.m.X = mTrans(L) * mQuat(qaxis({0, 1, 0}, PI / 2));
      f.rev({0, 0, 0}, {{.080f, .055f}, {.086f, .045f}, {.082f, .010f}, {.060f, -.040f}, {.025f, -.068f}, {0, -.074f}}, f.n(26));
      f.m.st = S(0xdfe8ee, M_PLAIN, .05f, .05f);
      f.rev({0, 0, 0}, {{0, .070f}, {.045f, .066f}, {.080f, .054f}}, f.n(38));
      f.m.X = mat4();
      f.chrome();
      f.bar({.640f, .800f, 0}, g.head + vec3{.07f, -.03f, 0}, .012f, 8);
      if (q)
        for (float z : {-1.f, 1.f}) f.blinker({.615f, .800f, z * .07f}, {.615f, .800f, z * .155f});
    }
    {
      BikeKit &a = k[BP_ARM];
      a.st(0x141416, M_PLAIN, .22f);
      for (float z : {-1.f, 1.f}) {
        a.pipe({g.pivot + vec3{.02f, .0f, z * .090f}, g.pivot + vec3{-.14f, .01f, z * .118f}, ar + vec3{.02f, 0, z * .126f}}, .019f, .017f, a.n(10), 4);
        a.pipe({g.pivot + vec3{.0f, .235f, z * .080f}, g.pivot + vec3{-.13f, .190f, z * .116f}, ar + vec3{.02f, .02f, z * .126f}}, .016f, .015f, a.n(10), 4);
        a.chrome();
        a.m.cyl(ar + vec3{0, 0, z * .118f}, ar + vec3{0, 0, z * .150f}, .022f, .018f, a.n(12));
        a.st(0x141416, M_PLAIN, .22f);
      }
      a.st(0x18181a, M_RUBBER, .7f);
      vec3 c0{-.10f, .335f, -.104f};
      a.chain(c0, .072f, ar, .132f, -.104f);
    }
    BikeKit &b = k[BP_BODY];
    b.st(0x141416, M_PLAIN, .22f);
    b.pipe({{.500f, .800f, 0}, {.300f, .800f, 0}, {.020f, .735f, 0}, {-.200f, .600f, 0}, {-.290f, .500f, 0}}, .021f, .021f, b.n(12), 5);
    for (float z : {-1.f, 1.f}) {
      b.pipe({{.512f, .755f, z * .012f},
              {.440f, .560f, z * .070f},
              {.370f, .280f, z * .110f},
              {.300f, .205f, z * .118f},
              {.0f, .200f, z * .118f},
              {-.240f, .205f, z * .112f},
              {-.300f, .270f, z * .100f},
              {-.290f, .500f, z * .060f}},
             .0165f, .0165f, b.n(10), 5);
    }
    // the engine: cases, two finned barrels, covers and a round air cleaner
    const vec3 cc{.080f, .345f, 0};
    b.m.st = S(0x9ea3a7, M_METAL, .30f, 0, .8f);
    b.rev(cc, {{0, .098f}, {.090f, .098f}, {.112f, .082f}, {.118f, .060f}, {.118f, -.060f}, {.112f, -.082f}, {.090f, -.098f}, {0, -.098f}}, b.n(26));
    b.rbox({-.150f, .360f, 0}, {.090f, .085f, .085f}, .030f);
    for (float t : {-.42f, .40f}) {
      vec3 d{sinf(t), cosf(t), 0}, o = cc + d * .095f;
      b.dark();
      b.m.cyl(o, o + d * .185f, .055f, .055f, b.n(16));
      if (q) {
        b.st(0x55595d, M_METAL, .34f, .7f);
        int N = q == 2 ? 11 : 6;
        for (int i = 0; i < N; i++) {
          vec3 p = o + d * (.012f + .185f * i / N);
          mat4 X = b.m.X;
          b.m.X = X * mTrans(p) * mQuat(qaxis({0, 0, 1}, -t));
          b.m.st.col = rgb(i & 1 ? 0x55595d : 0x7c8084);
          float w = .082f + (i > N * 2 / 3 ? .006f : 0);
          Ring r[] = {{{0, 0, 0}, {w, 0, 0}, {0, 0, w * .95f}, b.m.st.col, M_METAL, .34f},
                      {{0, .0068f * 11 / N, 0}, {w, 0, 0}, {0, 0, w * .95f}, b.m.st.col, M_METAL, .34f}};
          b.m.loft(r, 2, b.n(20), true, .72f);
          b.m.X = X;
          b.m.st.param = .7f;
        }
      }
      b.chrome();
      mat4 X = b.m.X;
      b.m.X = X * mTrans(o + d * .215f) * mQuat(qaxis({0, 0, 1}, -t));
      if (q == 2)
        b.m.roundBox({0, 0, 0}, {.074f, .026f, .066f}, .018f);
      else
        b.m.box({0, 0, 0}, {.074f, .026f, .066f});
      b.m.X = X;
      if (q) {
        for (float x : {-.016f, .016f}) b.bar(cc + vec3{sinf(t * .4f) * .06f + x, .07f, .088f}, o + d * .20f + vec3{x * .6f, 0, .070f}, .0075f, 8);
      }
    }
    if (q) {
      b.chrome();
      b.rev({.075f, .560f, .100f}, {{0, .062f}, {.052f, .062f}, {.074f, .050f}, {.078f, .020f}, {.066f, 0}}, b.n(28));
      b.paint();
      b.rev({.075f, .560f, .100f}, {{0, .064f}, {.040f, .064f}, {.046f, .062f}}, b.n(20));
      b.chrome();
      b.rev(cc + vec3{.010f, -.02f, .096f}, {{0, .022f}, {.048f, .020f}, {.064f, .008f}, {.066f, 0}}, b.n(22));
      for (int i = 0; i < 5; i++) {
        float t = TAU * i / 5;
        b.bolt(cc + vec3{.010f + cosf(t) * .054f, -.02f + sinf(t) * .054f, .108f}, 1, .005f);
      }
    }
    b.chrome();
    {
      b.hull({{-.215f, .338f, .020f, .040f},
              {-.190f, .338f, .034f, .068f},
              {-.100f, .338f, .037f, .082f},
              {.060f, .342f, .037f, .072f},
              {.150f, .345f, .034f, .058f},
              {.180f, .345f, .018f, .036f}},
             20, .72f, -.128f);
      b.m.st.param = 1;
      for (float x : {-.10f, .09f}) b.rev({x, .340f, -.162f}, {{.050f, 0}, {.046f, -.007f}, {0, -.009f}}, b.n(20));
    }
    // shotgun pipes on the right
    b.chrome();
    b.pipe({{.200f, .530f, .060f},
            {.270f, .520f, .110f},
            {.300f, .420f, .140f},
            {.210f, .300f, .160f},
            {.020f, .255f, .166f},
            {-.450f, .250f, .172f},
            {-.940f, .262f, .178f}},
           .0225f, .0265f, b.n(14), 6);
    b.pipe({{-.040f, .530f, .060f}, {.010f, .500f, .120f}, {-.030f, .400f, .152f}, {-.170f, .335f, .168f}, {-.480f, .325f, .174f}, {-.860f, .338f, .180f}},
           .0225f, .0265f, b.n(14), 6);
    b.m.st = S(0x0a0a0c, M_PLAIN, .9f);
    b.m.cyl({-.9405f, .262f, .178f}, {-.9415f, .262f, .178f}, .021f, .021f, b.n(12));
    b.m.cyl({-.8605f, .338f, .180f}, {-.8615f, .338f, .180f}, .021f, .021f, b.n(12));
    if (q) {
      b.st(0xc4c8cc, M_METAL, .2f, 1);
      for (int i = 0; i < 6; i++) {
        b.m.box({-.16f - i * .026f, .256f, .196f}, {.008f, .010f, .003f});
        b.m.box({-.27f - i * .026f, .332f, .200f}, {.008f, .010f, .003f});
      }
    }
    // tank, seat, fender, sissy bar
    b.paint();
    {
      const std::vector<vec4> tank = {{-.060f, .790f, .030f, .024f}, {-.030f, .800f, .058f, .044f}, {.050f, .824f, .096f, .070f}, {.160f, .846f, .126f, .084f},
                                      {.270f, .856f, .132f, .084f},  {.370f, .850f, .108f, .072f},  {.440f, .838f, .068f, .050f}, {.480f, .828f, .026f, .024f}};
      b.hull(tank, 34, .92f);
      b.decal(tank, .92f, {.067f, .827f}, {.429f, .843f}, .047f, BikeKit::tFlame, true);
    }
    b.chrome();
    b.hull(
        {{.020f, .884f, .016f, .012f}, {.100f, .918f, .026f, .012f}, {.250f, .936f, .032f, .012f}, {.360f, .922f, .024f, .012f}, {.410f, .905f, .012f, .010f}},
        10, .8f);
    if (q) {
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.250f, .946f, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2));
      b.chrome();
      b.rev({0, 0, 0}, {{.030f, .012f}, {.040f, .008f}, {.042f, 0}}, b.n(20));
      b.m.st = S(0xece6d2, M_PLAIN, .3f, .06f);
      b.rev({0, 0, 0}, {{0, .010f}, {.032f, .010f}}, b.n(20));
      b.m.X = X;
    }
    b.st(0x241712, M_CLOTH, .6f);
    b.hull({{-.500f, .668f, .090f, .020f},
            {-.470f, .672f, .140f, .034f},
            {-.380f, .654f, .162f, .036f},
            {-.270f, .642f, .150f, .034f},
            {-.170f, .654f, .110f, .032f},
            {-.070f, .690f, .058f, .026f},
            {-.030f, .706f, .024f, .014f}},
           22, .75f);
    b.hull({{-.790f, .728f, .070f, .012f},
            {-.760f, .730f, .100f, .026f},
            {-.650f, .726f, .112f, .030f},
            {-.550f, .712f, .100f, .026f},
            {-.520f, .704f, .070f, .014f}},
           16, .7f);
    if (q == 2) {
      b.chrome();
      for (int i = 0; i < 12; i++)
        for (float z : {-1.f, 1.f}) {
          float x = lerpM(-.460f, -.180f, i / 11.f), w = .158f - fabsf(x + .37f) * .22f;
          b.m.ball({x, .660f, z * w}, {.005f, .005f, .005f}, 6, 4);
        }
    }
    b.paint();
    b.skin(22, 10, [&](float u, float v) {
      float a = lerpM(.62f, 3.02f, u), t = (v - .5f) * 2, w = .122f * smooth(-.03f, .10f, std::min(u, 1.02f - u)), r = .388f - .036f * powf(fabsf(t), 3.f);
      return ar + vec3{cosf(a) * r, sinf(a) * r, t * w};
    });
    b.chrome();
    for (float z : {-1.f, 1.f}) b.bar({-.42f, .52f, z * .118f}, {-.78f, .60f, z * .128f}, .010f, 8);
    b.pipe({{-.700f, .470f, -.135f},
            {-.780f, .800f, -.115f},
            {-.850f, 1.050f, -.080f},
            {-.868f, 1.110f, 0},
            {-.850f, 1.050f, .080f},
            {-.780f, .800f, .115f},
            {-.700f, .470f, .135f}},
           .0085f, .0085f, b.n(8), 5);
    b.st(0x241712, M_CLOTH, .6f);
    b.rbox({-.812f, .930f, 0}, {.016f, .078f, .072f}, .012f, .26f);
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.m.ball({-1.095f, .455f, 0}, {.018f, .022f, .044f}, b.n(12), b.n(8));
    b.chrome();
    if (q) b.m.ball({-1.082f, .456f, 0}, {.020f, .030f, .052f}, b.n(12), b.n(8));
    b.plate({-1.120f, .375f, 0}, -.18f);
    for (float z : {-1.f, 1.f}) b.blinker({-1.00f, .56f, z * .10f}, {-1.00f, .56f, z * .175f});
    // forward controls, oil tank, coils
    for (float z : {-1.f, 1.f}) {
      b.chrome();
      b.bar({.385f, .300f, z * .105f}, {.420f, .322f, z * .180f}, .009f, 8);
      b.rubber();
      b.bar({.420f, .322f, z * .180f}, {.420f, .322f, z * .285f}, .015f, 10);
      if (q) {
        b.chrome();
        b.pipe({{.40f, .31f, z * .15f}, {.455f, .365f, z * .165f}, {.505f, .425f, z * .185f}}, .007f, .006f, 6, 3);
        b.rubber();
        b.bar({.505f, .425f, z * .170f}, {.505f, .425f, z * .240f}, .009f, 8);
        b.steel();
        b.rbox({.375f, .300f, z * .112f}, {.022f, .028f, .006f}, .004f);
      }
    }
    b.paint();
    {
      const std::vector<vec4> oil = {{-.300f, .500f, .060f, .040f},
                                     {-.270f, .500f, .112f, .072f},
                                     {-.180f, .500f, .118f, .078f},
                                     {-.110f, .500f, .108f, .066f},
                                     {-.090f, .500f, .060f, .036f}};
      b.hull(oil, 18, .6f);
      b.decal(oil, .6f, {-.275f, .500f}, {-.105f, .500f}, .028f, BikeKit::tNight);
    }
    if (q) {
      b.dark();
      b.rbox({.170f, .710f, 0}, {.030f, .050f, .040f}, .010f);
    }
    {
      BikeKit &t = k[BP_STAND];
      t.chrome();
      t.pipe({{.120f, .210f, -.125f}, {.150f, .110f, -.175f}, {.165f, .018f, -.245f}}, .010f, .009f, t.n(8), 3);
      t.rbox({.180f, .010f, -.252f}, {.030f, .007f, .015f}, .003f);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .26f, .363f);
      t.m.X = mTrans({.690f, .800f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      t.rev({0, 0, 0}, {{0, .072f}, {.045f, .068f}, {.078f, .056f}}, t.n(36));
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.m.ball({-1.098f, .455f, 0}, {.018f, .023f, .045f}, t.n(12), t.n(8));
    }
  }

  // An Italian-style step-through: steel legshield, round headset lamp, bulbous engine cowls, long saddle and a chrome rack.
  static void scooter(BikeKit *k) {
    const VehSpec &s = VEH[VK_SCOOTER];
    const BikeGeo &g = BIKE[2];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    for (int f = 0; f < 2; f++) {
      BikeKit &w = k[f ? BP_WHEEL_F : BP_WHEEL_R];
      vec3 c = f ? af : ar;
      w.tyre(c, s.wheelR, .055f, .140f, false);
      w.st(0xc9cdd0, M_METAL, .32f, .7f);
      w.rimRing(c, .138f, .046f);
      w.rev(c, {{0, .030f}, {.030f, .030f}, {.045f, .016f}, {.085f, .020f}, {.128f, .030f}, {.130f, .022f}, {.085f, .010f}, {0, .008f}}, w.n(28));
      w.rev(c, {{0, -.008f}, {.085f, -.010f}, {.130f, -.022f}, {.128f, -.030f}, {.085f, -.020f}, {.045f, -.016f}, {.030f, -.030f}, {0, -.030f}}, w.n(28));
      if (q) {
        w.dark();
        for (int i = 0; i < 5; i++) {
          float a = TAU * i / 5;
          vec3 o = c + vec3{cosf(a) * .100f, sinf(a) * .100f, 0};
          w.m.cyl(o - vec3{0, 0, .0285f}, o + vec3{0, 0, .0285f}, .013f, .013f, w.n(10));
          w.bolt(c + vec3{cosf(a + .6f) * .062f, sinf(a + .6f) * .062f, .020f}, 1);
          w.bolt(c + vec3{cosf(a + .6f) * .062f, sinf(a + .6f) * .062f, -.020f}, -1);
        }
      }
    }
    {
      BikeKit &f = k[BP_LEGS];
      f.steel();
      f.pipe({af + vec3{-.02f, .0f, .085f}, af + vec3{-.05f, .09f, .095f}, af + vec3{-.115f, .24f, .060f}, af + vec3{-.150f, .32f, 0}}, .018f, .022f, f.n(12),
             5);
      f.dark();
      f.bar(af - vec3{0, 0, .040f}, af + vec3{0, 0, .100f}, .012f, 8);
      f.paint();
      f.skin(18, 14, [&](float u, float v) {
        float a = lerpM(.12f, 2.75f, u), t = (v - .5f) * 2, w = .112f * powf(smooth(-.06f, .30f, u) * smooth(1.14f, .72f, u), .6f),
              r = .268f + .012f * sinf(u * PI) - .075f * powf(fabsf(t), 2.8f);
        return af + vec3{cosf(a) * r - .012f, sinf(a) * r, t * w};
      });
      if (q) {
        f.chrome();
        f.hull({{.735f, .425f, .004f, .006f}, {.700f, .465f, .008f, .010f}, {.640f, .500f, .009f, .010f}, {.570f, .512f, .006f, .008f}}, 8);
      }
    }
    {
      BikeKit &f = k[BP_BARS];
      f.steel();
      f.bar(af + vec3{-.150f, .32f, 0}, g.head + ax * .09f, .021f, 12);
      f.paint();
      f.hull({{.205f, .985f, .050f, .024f},
              {.235f, .980f, .092f, .046f},
              {.290f, .975f, .104f, .062f},
              {.340f, .972f, .090f, .068f},
              {.368f, .970f, .074f, .064f}},
             20, .85f);
      f.pipe({{.27f, .965f, -.02f}, {.262f, .978f, -.10f}, {.245f, .985f, -.18f}, {.228f, .985f, -.232f}}, .034f, .020f, f.n(12), 4);
      f.pipe({{.27f, .965f, .02f}, {.262f, .978f, .10f}, {.245f, .985f, .18f}, {.228f, .985f, .232f}}, .034f, .020f, f.n(12), 4);
      f.chrome();
      f.m.X = mTrans({.372f, .970f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      f.rev({0, 0, 0}, {{.062f, .016f}, {.070f, .012f}, {.074f, 0}, {.072f, -.012f}}, f.n(26));
      f.m.st = S(0xdfe8ee, M_PLAIN, .05f, .05f);
      f.rev({0, 0, 0}, {{0, .028f}, {.036f, .024f}, {.063f, .014f}}, f.n(36));
      f.m.X = mat4();
      for (float z : {-1.f, 1.f}) {
        vec3 gp{g.grip.x, g.grip.y, z * g.grip.z}, d = norm(vec3{-.10f, 0, z});
        f.rubber();
        f.m.cyl(gp - d * .055f, gp + d * .055f, .0175f, .0175f, f.n(12));
        f.chrome();
        f.m.cyl(gp + d * .055f, gp + d * .066f, .0185f, .015f, f.n(10));
        f.lever(gp, z, .016f);
        f.chrome();
        f.mirror({.265f, 1.010f, z * .120f}, {.262f, 1.165f, z * .270f}, .052f, .034f, true);
      }
      if (q) {
        f.m.st = S(0xefeadb, M_PLAIN, .3f, .08f);
        mat4 X = f.m.X;
        f.m.X = X * mTrans({.238f, 1.022f, 0}) * mQuat(qaxis({0, 0, 1}, .55f));
        f.m.cyl({0, 0, 0}, {0, .010f, 0}, .036f, .036f, f.n(18));
        f.st(0x202024);
        f.m.box({0, .0115f, .010f}, {.002f, .001f, .018f});
        f.m.X = X;
      }
    }
    BikeKit &b = k[BP_BODY];
    // legshield: a curved sheet from the headset down to the floor
    b.paint();
    auto shield = [&](float u, float v) {
      float t = (u - .5f) * 2, w = lerpM(lerpM(.105f, .205f, smooth(0, .55f, v)), .188f, smooth(.6f, 1.f, v));
      float x = lerpM(.318f, .352f, sinf(v * PI) * .9f) + .040f * smooth(.75f, 1, v) - .055f * t * t;
      return vec3{x, lerpM(.925f, .250f, v), -t * w};
    };
    b.skin(18, 16, shield, false);
    b.paint(.92f);
    b.skin(
        18, 16,
        [&](float u, float v) {
          vec3 p = shield(1 - u, v);
          p.x -= .012f;
          return p;
        },
        false);
    if (q) {
      b.chrome();
      std::vector<vec3> e;
      for (float z : {0.f, 1.f}) {
        e.clear();
        for (int i = 0; i <= 8; i++) {
          vec3 p = shield(z, i / 8.f);
          p.x -= .006f;
          e.push_back(p);
        }
        b.pipe(e, .0055f, .0055f, 6, 3);
      }
      e.clear();
      for (int i = 0; i <= 8; i++) {
        vec3 p = shield(i / 8.f, 0);
        p.x -= .006f;
        e.push_back(p);
      }
      b.pipe(e, .0055f, .0055f, 6, 3);
    }
    {
      b.paint();
      Ring c[6];
      const float t[] = {.075f, .02f, -.08f, -.19f, -.30f, -.345f}, w[] = {.050f, .058f, .066f, .070f, .056f, .030f},
                  d[] = {.034f, .042f, .050f, .054f, .046f, .026f};
      for (int i = 0; i < 6; i++) c[i] = {g.head + ax * t[i], {0, 0, w[i]}, norm(vec3{ax.y, -ax.x, 0}) * d[i], b.m.st.col, M_CARPAINT, .28f};
      b.m.loft(c, 6, b.n(20), true, .8f);
      if (q) {
        b.chrome();
        vec3 o = g.head - ax * .235f + vec3{ax.y, -ax.x, 0} * .054f;
        b.rbox(o, {.006f, .030f, .024f}, .004f, g.rake);
        b.dark();
        for (int i = -2; i < 3; i++) {
          b.m.X = mTrans(o + ax * (i * .010f)) * mQuat(qaxis({0, 0, 1}, g.rake));
          b.m.box({.0055f, 0, 0}, {.002f, .003f, .018f});
        }
        b.m.X = mat4();
        vec3 e = g.head - ax * .115f + vec3{ax.y, -ax.x, 0} * .0535f;
        b.sticker(e + vec3{.002f, 0, .052f} - ax * .021f, {0, 0, -.104f}, ax * .043f, BikeKit::tCiao);
      };
    }
    // floor with rubber runners, tunnel, and the body behind it
    b.paint();
    b.rbox({.140f, .236f, 0}, {.225f, .016f, .178f}, .010f);
    b.rubber();
    if (q)
      for (float z : {-.150f, -.110f, -.070f, .070f, .110f, .150f}) b.rbox({.140f, .256f, z}, {.200f, .005f, .009f}, .003f);
    b.paint();
    b.hull({{-.080f, .275f, .055f, .050f}, {.100f, .262f, .040f, .030f}, {.300f, .270f, .040f, .034f}}, 10, .7f);
    b.hull({{-.030f, .415f, .020f, .050f},
            {-.040f, .420f, .070f, .160f},
            {-.080f, .470f, .120f, .200f},
            {-.160f, .510f, .140f, .190f},
            {-.300f, .545f, .140f, .165f},
            {-.480f, .560f, .132f, .140f},
            {-.640f, .550f, .112f, .120f},
            {-.780f, .510f, .078f, .100f},
            {-.850f, .470f, .036f, .060f}},
           26, .82f);
    for (float z : {-1.f, 1.f}) {
      b.paint();
      const std::vector<vec4> pod={{-.140f, .430f, .020f, .050f},
              {-.180f, .432f, .054f, .100f},
              {-.280f, .440f, .082f, .128f},
              {-.420f, .446f, .094f, .134f},
              {-.560f, .444f, .090f, .124f},
              {-.700f, .432f, .066f, .096f},
              {-.790f, .418f, .026f, .046f}};
      b.hull(pod,32,.90f,z*.125f);
      if (q) {
        b.chrome();
        b.pipe({{-.170f, .335f, z * .165f}, {-.300f, .305f, z * .195f}, {-.480f, .305f, z * .202f}, {-.660f, .335f, z * .180f}}, .0055f, .0055f, 6, 5);
        b.dark();
        for(int i=0;i<6;i++) {
          b.st(0x303239,M_METAL,.31f,.55f);
          auto louver=[&](float u,float v){
            float s=z>0?u:1-u;
            float width=.012f*(.57f+.43f*smooth(0,.15f,v)*smooth(1,.85f,v));
            float x=-.64f+i*.023f+.017f*v+width*(s-.5f);
            float y=.421f+(.071f+.0035f*i)*v;
            auto p=BikeKit::bikeAt(pod,x);
            float r=sat(fabsf((y-p.y)/p.w)), w=p.z*powf(1-powf(r,2.f/.9f),.45f);
            return vec3{x,y,z*(.125f+w+(q==2?.002f:.005f)+.0017f*sinf(PI*s))};
          };
          b.skin(3,8,louver,false);
        }
      }
    }
    b.st(0x5a3420, M_CLOTH, .6f);
    b.hull({{-.700f, .742f, .060f, .016f},
            {-.670f, .742f, .110f, .034f},
            {-.560f, .748f, .136f, .042f},
            {-.420f, .744f, .140f, .042f},
            {-.300f, .732f, .138f, .042f},
            {-.170f, .728f, .122f, .040f},
            {-.070f, .722f, .086f, .032f},
            {-.030f, .712f, .040f, .018f}},
           24, .72f);
    if (q) {
      b.chrome();
      b.pipe({{-.050f, .700f, .085f},
              {-.20f, .698f, .130f},
              {-.42f, .706f, .146f},
              {-.62f, .708f, .126f},
              {-.705f, .712f, .060f},
              {-.715f, .712f, 0},
              {-.705f, .712f, -.060f},
              {-.62f, .708f, -.126f},
              {-.42f, .706f, -.146f},
              {-.20f, .698f, -.130f},
              {-.050f, .700f, -.085f}},
             .006f, .006f, 6, 4);
    }
    // chrome rack, lamp, plate, engine and silencer
    b.chrome();
    if (q) {
      for (float z : {-1.f, 1.f})
        b.pipe({{-.640f, .640f, z * .080f}, {-.760f, .720f, z * .095f}, {-.880f, .735f, z * .090f}, {-.905f, .735f, z * .040f}}, .0065f, .0065f, 7, 4);
      for (float x : {-.780f, -.830f, -.880f}) b.bar({x, .735f, -.090f}, {x, .735f, .090f}, .005f, 6);
      b.bar({-.905f, .735f, -.042f}, {-.905f, .735f, .042f}, .0065f, 7);
    }
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.m.ball({-.850f, .560f, 0}, {.024f, .034f, .050f}, b.n(14), b.n(9));
    b.chrome();
    if (q) b.m.ball({-.838f, .560f, 0}, {.026f, .042f, .058f}, b.n(14), b.n(9));
    b.plate({-.885f, .440f, 0}, -.20f);
    for (float z : {-1.f, 1.f}) {
      b.blinker({-.700f, .555f, z * .10f}, {-.780f, .540f, z * .150f});
      b.blinker({.33f, .800f, z * .13f}, {.350f, .805f, z * .150f});
    }
    {
      BikeKit &a = k[BP_ARM];
      a.dark();
      a.rbox({-.380f, .270f, -.020f}, {.170f, .060f, .070f}, .030f);
      a.rbox(ar + vec3{.030f, 0, .085f}, {.080f, .050f, .030f}, .020f);
      a.steel();
      if (q) a.rev({-.340f, .275f, .055f}, {{0, .040f}, {.055f, .038f}, {.072f, .020f}, {.074f, 0}}, a.n(22));
      a.pipe({{-.330f, .230f, .060f}, {-.380f, .170f, .090f}, {-.440f, .160f, .105f}}, .014f, .016f, a.n(8), 4);
      a.st(0x3a3c40, M_METAL, .4f, .5f);
      {
        std::vector<vec4> r = {{-.420f, .165f, .030f, .030f}, {-.460f, .165f, .044f, .044f}, {-.660f, .175f, .046f, .046f}, {-.710f, .178f, .032f, .032f}};
        a.hull(r, 14, 1, .125f);
      }
      a.chrome();
      a.bar({-.700f, .172f, .125f}, {-.790f, .160f, .125f}, .011f, 8);
      if (q) {
        a.pipe({{-.300f, .270f, .100f}, {-.330f, .330f, .150f}, {-.400f, .350f, .195f}}, .007f, .006f, 6, 3);
        a.rubber();
        a.bar({-.400f, .350f, .190f}, {-.400f, .350f, .230f}, .009f, 7);
      }
    }
    {
      BikeKit &t = k[BP_STAND];
      t.steel();
      for (float z : {-1.f, 1.f}) t.pipe({{-.080f, .215f, z * .080f}, {-.090f, .110f, z * .120f}, {-.080f, .014f, z * .165f}}, .010f, .009f, t.n(8), 3);
      t.bar({-.088f, .130f, -.110f}, {-.088f, .130f, .110f}, .008f, 6);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .26f, .355f);
      t.m.X = mTrans({.374f, .970f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      t.rev({0, 0, 0}, {{0, .029f}, {.036f, .026f}, {.062f, .016f}}, t.n(36));
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.m.ball({-.853f, .560f, 0}, {.024f, .035f, .051f}, t.n(14), t.n(9));
    }
  }

  // Twenty-inch freestyle bike: chromoly tubes, high-rise bars, rotor and brakes, four pegs, 48-spoke wheels.
  static void bmx(BikeKit *k) {
    const VehSpec &s = VEH[VK_BMX];
    const BikeGeo &g = BIKE[3];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0}, bb = g.bb;
    const int q = k[0].q;
    for (int f = 0; f < 2; f++) {
      BikeKit &w = k[f ? BP_WHEEL_F : BP_WHEEL_R];
      vec3 c = f ? af : ar;
      w.tyre(c, s.wheelR, .0245f, .205f, true);
      w.wire(c, .203f, .019f, 48, .026f, .032f);
      if (q == 2) {
        w.rubber();
        for (int i = 0; i < 40; i++) {
          float a = TAU * i / 40;
          vec3 d{cosf(a), sinf(a), 0};
          mat4 X = w.m.X;
          w.m.X = X * mTrans(c + d * (s.wheelR - .001f)) * mQuat(qaxis({0, 0, 1}, a));
          w.m.box({0, 0, (i & 1 ? .008f : -.008f)}, {.0028f, .011f, .0065f});
          w.m.X = X;
        }
        w.steel();
        vec3 v = c + vec3{.196f, 0, 0};
        w.m.cyl(v, v - vec3{.028f, 0, 0}, .0025f, .002f, 5);
      }
      if (!f) {
        w.sprocket(c + vec3{0, 0, .040f}, .034f, 16, 0x8a8e92);
      }
    }
    {
      BikeKit &f = k[BP_BARS];
      vec3 cr = g.head - ax * .085f + vec3{.004f, 0, 0};
      f.paint();
      f.bar(g.head - ax * .080f, g.head - ax * .110f, .019f, 12);
      for (float z : {-1.f, 1.f}) {
        f.pipe({cr + vec3{0, -.004f, z * .012f}, cr + vec3{.012f, -.022f, z * .052f}, af + vec3{-.006f, .10f, z * .058f}, af + vec3{0, 0, z * .056f}}, .0145f,
               .0100f, f.n(10), 5);
        f.dark();
        f.rbox(af + vec3{0, 0, z * .056f}, {.014f, .018f, .004f}, .003f);
        f.steel();
        f.bar(af + vec3{0, 0, z * .058f}, af + vec3{0, 0, z * .070f}, .010f, 6);
        f.st(0xc4c8cc, M_METAL, .3f, .9f);
        f.m.cyl(af + vec3{0, 0, z * .068f}, af + vec3{0, 0, z * .172f}, .0185f, .0185f, f.n(12));
        if (q == 2) {
          f.dark();
          for (int i = 0; i < 5; i++) f.m.cyl(af + vec3{0, 0, z * (.088f + i * .016f)}, af + vec3{0, 0, z * (.091f + i * .016f)}, .0192f, .0192f, 12, false);
        }
        f.paint();
      }
      vec3 st = g.head + ax * .085f, cl = st + vec3{.050f, .010f, 0};
      f.dark();
      f.bar(g.head + ax * .070f, st + ax * .022f, .021f, 12);
      f.rbox(lerpM(st, cl, .55f), {.034f, .019f, .024f}, .007f, .1f);
      f.rbox(cl + vec3{.012f, 0, 0}, {.010f, .024f, .026f}, .005f, .1f);
      if (q == 2)
        for (float y : {-.013f, .013f})
          for (float z : {-.015f, .015f}) {
            f.steel();
            f.m.cyl(cl + vec3{.020f, y, z}, cl + vec3{.027f, y, z}, .004f, .004f, 6);
          }
      f.chrome();
      const vec3 gr = g.grip;
      for (float z : {-1.f, 1.f}) {
        f.pipe({cl,
                cl + vec3{0, .000f, z * .040f},
                cl + vec3{-.004f, .012f, z * .062f},
                cl + vec3{-.018f, .110f, z * .115f},
                {gr.x + .038f, gr.y - .035f, z * .172f},
                {gr.x + .030f, gr.y - .006f, z * .198f},
                {gr.x + .012f, gr.y, z * .245f},
                {gr.x - .010f, gr.y - .004f, z * .375f}},
               .0112f, .0112f, f.n(10), 5);
        vec3 d = norm(vec3{-.09f, -.012f, z}), gp{gr.x, gr.y, z * gr.z};
        f.st(0x1a1a1c, M_RUBBER, .8f);
        f.m.cyl(gp - d * .066f, gp + d * .066f, .0165f, .0165f, f.n(12));
        if (q == 2)
          for (int i = 0; i < 9; i++) f.m.cyl(gp + d * (-.060f + i * .0145f), gp + d * (-.055f + i * .0145f), .0185f, .0185f, 12, false);
        f.m.cyl(gp - d * .070f, gp - d * .066f, .024f, .024f, f.n(12));
        f.chrome();
      }
      f.pipe({cl + vec3{-.014f, .085f, -.103f}, cl + vec3{-.016f, .088f, 0}, cl + vec3{-.014f, .085f, .103f}}, .0085f, .0085f, f.n(8), 3);
      f.lever({gr.x, gr.y - .004f, gr.z - .010f}, 1, .012f);
      if (q) {
        f.plastic();
        f.pipe({{gr.x + .045f, gr.y - .012f, .225f}, {gr.x + .11f, gr.y - .03f, .14f}, {gr.x + .10f, gr.y - .20f, .05f}, st + vec3{.02f, -.02f, .025f}}, .0032f,
               .0032f, 5, 5, false);
        f.steel();
        mat4 X = f.m.X;
        f.m.X = X * mTrans(g.head + ax * .062f) * mQuat(qmul(qaxis({0, 0, 1}, g.rake), qaxis({1, 0, 0}, PI / 2)));
        f.rev({0, 0, 0}, {{.020f, .004f}, {.036f, .004f}, {.036f, -.004f}, {.020f, -.004f}}, f.n(20));
        f.m.X = X;
      }
      if (q) {
        mat4 X = f.m.X;
        f.m.X = X * mTrans(cl + vec3{.030f, .075f, 0}) * mQuat(qaxis({0, 0, 1}, .16f));
        f.plastic();
        f.rbox({-.0025f,0,0},{.0025f,.088f,.082f},.002f);
        f.m.st = S(0xffffff, M_SIGN, .4f);
        f.m.quadUV({.001f, -.084f, .078f}, {.001f, -.084f, -.078f}, {.001f, .084f, -.078f}, {.001f, .084f, .078f}, BikeKit::tRace);
        if(q==2){
          f.st(0x56595d,M_METAL,.33f,.73f);
          for(float z:{-.071f,.071f})for(float y:{-.076f,.076f})f.bar({.001f,y,z},{.0028f,y,z},.0031f,7);
        }
        f.m.X = X;
      }
    }
    BikeKit &b = k[BP_BODY];
    const vec3 sc{-.205f, .555f, 0}, ht = g.head + ax * .055f, hb = g.head - ax * .055f;
    b.paint();
    b.bar(g.head - ax * .075f, g.head + ax * .062f, .0225f, 16);
    b.pipe({ht, sc + vec3{.01f, -.020f, 0}}, .0165f, .0165f, b.n(18));
    b.pipe({hb, bb + vec3{.012f, .012f, 0}}, .0190f, .0190f, b.n(18));
    b.pipe({sc + vec3{-.004f, .015f, 0}, bb}, .0155f, .0155f, b.n(12));
    for (float z : {-1.f, 1.f}) {
      b.pipe({sc + vec3{.0f, -.018f, z * .012f}, sc + vec3{-.075f, -.090f, z * .046f}, ar + vec3{.012f, .010f, z * .058f}}, .0085f, .0080f, b.n(8), 4);
      b.pipe({bb + vec3{-.018f, 0, z * .020f}, bb + vec3{-.090f, -.006f, z * .042f}, ar + vec3{.014f, 0, z * .058f}}, .0100f, .0085f, b.n(8), 4);
      b.rbox(ar + vec3{.004f, .003f, z * .058f}, {.028f, .016f, .0035f}, .003f, .05f);
      b.steel();
      b.bar(ar + vec3{0, 0, z * .060f}, ar + vec3{0, 0, z * .072f}, .010f, 6);
      b.st(0xc4c8cc, M_METAL, .3f, .9f);
      b.m.cyl(ar + vec3{0, 0, z * .070f}, ar + vec3{0, 0, z * .174f}, .0185f, .0185f, b.n(12));
      if (q == 2) {
        b.dark();
        for (int i = 0; i < 5; i++) b.m.cyl(ar + vec3{0, 0, z * (.090f + i * .016f)}, ar + vec3{0, 0, z * (.093f + i * .016f)}, .0192f, .0192f, 12, false);
      }
      b.paint();
      if (q) {
        b.pipe({ht + vec3{-.02f, -.03f, z * .018f}, hb + vec3{-.03f, .005f, z * .018f}, ht + vec3{-.09f, -.055f, z * .016f}}, .003f, .003f, 4, 1);
      }
    }
    b.m.cyl(bb - vec3{0, 0, .036f}, bb + vec3{0, 0, .036f}, .0245f, .0245f, b.n(16));
    b.bar(ar + vec3{.300f, -.004f, -.040f}, ar + vec3{.300f, -.004f, .040f}, .008f, 6);
    b.chrome();
    b.pipe({sc + vec3{0, .010f, 0}, sc + vec3{-.022f, .088f, 0}}, .0135f, .0135f, b.n(10));
    b.dark();
    b.bar(sc + vec3{-.002f, .004f, 0}, sc + vec3{-.006f, .020f, 0}, .0195f, 10);
    b.st(0x1c1c1f, M_CLOTH, .6f);
    {
      vec3 o = sc + vec3{-.030f, .105f, 0};
      b.hull({{o.x - .125f, o.y + .008f, .040f, .010f},
              {o.x - .105f, o.y + .009f, .062f, .017f},
              {o.x - .050f, o.y + .005f, .060f, .018f},
              {o.x + .020f, o.y + .004f, .036f, .016f},
              {o.x + .090f, o.y + .008f, .021f, .013f},
              {o.x + .115f, o.y + .008f, .008f, .006f}},
             18, .8f);
      b.st(0xc42a1c, M_CLOTH, .6f);
      if (q) b.hull({{o.x - .060f, o.y + .021f, .020f, .003f}, {o.x + .030f, o.y + .019f, .012f, .003f}}, 8);
    }
    if (q) {
      b.dark();
      vec3 ub = lerpM(sc, ar, .60f) + vec3{.012f, .030f, 0};
      for (float z : {-1.f, 1.f}) {
        b.pipe({ub + vec3{.0f, -.010f, z * .056f}, ub + vec3{-.004f, .030f, z * .050f}, ub + vec3{.012f, .055f, 0}}, .0065f, .006f, 6, 4);
        b.rubber();
        b.rbox(ub + vec3{-.012f, -.016f, z * .030f}, {.020f, .006f, .008f}, .002f, .8f);
        b.dark();
      }
      b.plastic();
      b.pipe({g.head + ax * .062f + vec3{-.03f, 0, .012f}, ht + vec3{-.10f, .010f, .016f}, sc + vec3{.08f, .012f, .016f}, sc + vec3{-.01f, -.010f, .022f},
              ub + vec3{.02f, .075f, 0}},
             .0030f, .0030f, 5, 5, false);
      vec3 d0=hb,d1=bb+vec3{.012f,.012f,0},dd=norm(d1-d0),up=norm(vec3{dd.y,-dd.x,0.f});
      for(float z:{-1.f,1.f}){
        b.m.st=S(0xffffff,M_SIGN,.3f);
        auto p=[&](float u,float v){
          float angle=lerpM(-.788f,.788f,v);
          return lerpM(d0,d1,lerpM(.31f,.675f,z>0?1-u:u))+
                 (up*sinf(angle)+vec3{0,0,z*cosf(angle)})*.0197f;
        };
        const vec4 uv=BikeKit::tBmx;
        for(int i=0;i<7;i++){
          float t=i/7.f,u=(i+1)/7.f;
          b.m.quadUV(p(0,t),p(1,t),p(1,u),p(0,u),{uv.x,lerpM(uv.y,uv.w,t),uv.z,lerpM(uv.y,uv.w,u)});
        }
      }





    }
    b.chain(bb, .072f, ar, .034f, .040f);
    {
      BikeKit &c = k[BP_CRANK];
      c.sprocket(bb + vec3{0, 0, .040f}, .072f, 40, 0x8e3026);
      c.st(0xb9bdc1, M_METAL, .25f, .95f);
      for (float z : {-1.f, 1.f}) {
        vec3 a = bb + vec3{0, 0, z * .056f}, e = bb + vec3{z * g.crankR, 0, z * .070f};
        c.pipe({a, lerpM(a, e, .5f), e}, .0125f, .0095f, c.n(10), 2);
        c.m.cyl(a - vec3{0, 0, .010f}, a + vec3{0, 0, .010f}, .019f, .019f, c.n(14));
        c.m.cyl(e - vec3{0, 0, .008f}, e + vec3{0, 0, .008f}, .0145f, .0145f, c.n(12));
      }
      c.dark();
      c.bar(bb - vec3{0, 0, .062f}, bb + vec3{0, 0, .062f}, .010f, 8);
    }
    {
      BikeKit &p = k[BP_PEDAL];
      p.st(0x9ea3a7, M_METAL, .35f, .8f);
      for (float x : {-.043f, .043f}) p.rbox({x, 0, 0}, {.0055f, .010f, .046f}, .003f);
      for (float z : {-.040f, .040f}) p.rbox({0, 0, z}, {.043f, .010f, .0055f}, .003f);
      p.dark();
      p.bar({0, 0, -.052f}, {0, 0, .052f}, .010f, 8);
      if (q == 2)
        for (float x : {-.043f, .043f})
          for (float z : {-.034f, 0.f, .034f}) p.m.box({x, .012f, z}, {.002f, .003f, .002f});
    }
    {
      BikeKit &t = k[BP_STAND];
      t.steel();
      t.pipe({bb + vec3{-.045f, -.010f, -.030f}, bb + vec3{-.030f, -.140f, -.095f}, {bb.x - .010f, .012f, -.165f}}, .0065f, .006f, t.n(8), 3);
    }
  }

  void draw(const VehS &o, const View &v, float dist) {
    int model=bikeIdx(o.kind), b=model%4, q = dist < 11 * std::min(1.f, 1.05f / v.fov) ? 2 : dist < 55 ? 1 : 0;
    BikeRig g(o);
    const vec4 tint{o.col.x, o.col.y, o.col.z, 1};
    bool special = model<4 && q && b!=2 && signatureRide(o);
    auto put = [&](int part_, const mat4 &X) {
      const GpuMesh &m = part[model][part_][q];
      if(m.n){
        if(part_==BP_HEADLAMP&&o.tune.lamps)R.inst(&m,X,UL::colour(UL::optics(o.tune)*UL::lumens(o.tune),-1));
        else R.inst(&m,X,tint,-1,{},UL::coatOf(o.tune,true));
      }
      if(special && kit[b][part_][q].n)R.inst(&kit[b][part_][q],X,tint);
    };
    put(BP_BODY, g.body.mat());
    put(BP_BARS, g.bars.mat());
    put(BP_LEGS, g.legs.mat());
    put(BP_ARM, g.arm.mat());
    const auto &t=o.tune;
    const mat4 front=g.wheelF.mat()*UL::tread(t),rear=g.wheelR.mat()*UL::tread(t);
    put(BP_WHEEL_F,front);
    put(BP_WHEEL_R,rear);
    if(q&&t.active()&&o.burn<.49f){
      auto kit=[&](UL::Fit fit,int v,const mat4 &x,vec4 paint,uint32_t coat=0u){
        if(v)R.inst(UL::fitting(o.kind,fit,v,q==2),x,paint,-1,{},coat);
      };
      vec4 accent=UL::colour(rgb(UL::inkOf(t)));
      kit(UL::Fit::Apron,t.kit,g.body.mat(),tint,UL::coatOf(t,true));
      kit(UL::Fit::Spoiler,t.wing,g.body.mat(),tint,UL::coatOf(t,true));
      kit(UL::Fit::Stay,t.wide,g.arm.mat(),accent);
      kit(UL::Fit::Motor,t.motor?t.motor:t.boost,g.body.mat(),accent);
      kit(UL::Fit::Caliper,t.brakes,g.legs.mat(),accent);
      kit(UL::Fit::Fork,t.stance,g.legs.mat(),accent);
      kit(UL::Fit::FrontRim,t.rims,front,accent);
      kit(UL::Fit::RearRim,t.rims,rear,accent);
      if(t.lamps&&(o.lights&VL_HEAD)){
        kit(UL::Fit::Lamp,t.lamps,g.bars.mat(),UL::colour(UL::optics(t)*UL::lumens(t),-1));
        if(!part[model][BP_HEADLAMP][q].n&&dist<40)
          R.light(g.bars.at(g.g->head+vec3{.14f,.09f,0}),UL::optics(t)*UL::lumens(t)*3.1f,18,norm(g.bars.dir({1,-.12f,0})),UL::beam(t));
      }
      UL::groundLight(o,g.body.mat(),dist,gTime);
    }
    if (b == 3) {
      put(BP_CRANK, g.crank.mat());
      for (int s = 0; s < 2 && q; s++)
        put(BP_PEDAL, mTrans(g.crank.at(g.g->bb + vec3{s ? g.g->crankR : -g.g->crankR, 0, s ? .128f : -.128f})) * mQuat(g.body.q));
    }
    if (q) {
      float up = 1 - o.ex[BX_KICK];
      BikeFrame st = g.body.turn(model>=4 ? RiderWorks::standPin(model) : b == 0   ? vec3{0, .30f, -.11f}
                                 : b == 1 ? vec3{.12f, .21f, -.125f}
                                 : b == 2 ? vec3{-.08f, .215f, 0}
                                          : vec3{-.14f, .275f, -.03f},
                                 qaxis({0, 0, 1}, -1.45f * up));
      put(BP_STAND, st.mat());
    }
    if ((o.lights & VL_HEAD) && part[model][BP_HEADLAMP][q].n) {
      put(BP_HEADLAMP, (b ? g.bars : g.body).mat());
      vec3 h = model>=4 ? RiderWorks::lamp(model,false) : b == 1 ? vec3{.78f, .80f, 0} : b == 2 ? vec3{.42f, .97f, 0} : vec3{.74f, .80f, 0};
      const BikeFrame &f = b ? g.bars : g.body;
      if (dist < 90 && gEnv.night() > .15f && !(o.broken & 1u << VP_LAMP_L))
        R.light(f.at(h),(o.tune.lamps?UL::optics(t)*UL::lumens(t)*5.5f:vec3{2.3f,4.35f,5.9f})*gEnv.night(),26,norm(f.dir({1,-.10f,0})),t.lamps?UL::beam(t):.86f);
    }
    if ((o.lights & VL_BRAKE) && part[model][BP_TAILLAMP][q].n) put(BP_TAILLAMP, g.body.mat());
    if (o.lights & VL_BRAKE && part[model][BP_TAILLAMP][q].n && dist < 40) R.light(g.body.at(model>=4 ? RiderWorks::lamp(model,true) : vec3{b == 1 ? -1.18f : -1.05f, .6f, 0}), {1.4f, .12f, .06f}, 3.2f);
  }
};
static BikeArt bikeArt;
static void drawBike(const VehS &o, const View &v, float dist) { bikeArt.draw(o, v, dist); }
