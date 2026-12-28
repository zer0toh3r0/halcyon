// Four shop builds, all dimensions in the unladen BikeRig frame. Drive parts
// and brake discs live with the spinning wheels, calipers with the suspension.
struct RiderWorks {
  BikeKit *k;
  const BikeGeo &g;
  const VehSpec &s;
  int q, type;
  vec3 front, back, axis;
  vec4 script;
  static constexpr vec3 X{1,0,0}, Y{0,1,0}, Z{0,0,1};
  RiderWorks(BikeKit *kit, int b)
    : k(kit), g(BIKE[b]), s(VEH[bikeKind(b)]), q(kit->q), type(b-4),
      front{s.axF,s.wheelR,0}, back{s.axR,s.wheelR,0}, axis{-sinf(g.rake),cosf(g.rake),0},
      script(CarSigns::pack[bikeKind(b)-VK_PEBBLE]) {}

  static vec3 lamp(int model, bool stop) {
    static const vec3 head[] = {{.824f,.823f,0},{.736f,.845f,0},{.493f,.957f,0},{}};
    static const vec3 tail[] = {{-.891f,.931f,0},{-1.11f,.622f,0},{-.907f,.641f,0},{}};
    return (stop ? tail : head)[model-4];
  }
  static vec3 standPin(int model) {
    static const vec3 pin[] = {{-.114f,.291f,-.137f},{-.071f,.195f,-.138f},
                               {-.078f,.199f,-.135f},{-.135f,.285f,-.041f}};
    return pin[model-4];
  }

  static void brass(BikeKit &p) { p.st(0xc28850,M_METAL,.275f,.80f); }
  static void beam(BikeKit &p, unsigned c, float E) { p.m.st=S(c,M_GLOW,.21f,E); }
  static void ring(BikeKit &p, vec3 c, float r, float w, float z) {
    for(float side:{-1.f,1.f}) {
      float d=z*side;
      p.rev(c,{{r-w,d},{r,d},{r,d-.0025f*side},{r-w,d-.0025f*side},{r-w,d}},p.n(44));
    }
  }
  // Arched tyre cover with a cut-back valance and a rolled edge.
  void fender(BikeKit &p, vec3 c, float w, float a, float b, float clear, float skirt) {
    auto panel = [&](float u,float v) {
      float t=v*2-1, h=t*t;
      float r=s.wheelR+clear-skirt*h*h;
      float f=lerpM(a,b,u)+(.5f-u)*.27f*h;
      return c+vec3{r*cosf(f),r*sinf(f),w*t*(1-.12f*h)};
    };
    p.paint();
    p.skin(24,12,panel);
    if(q==2) for(float side:{0.f,1.f}) {
      std::vector<vec3> edge;
      for(int j=0;j<=16;j++)edge.push_back(panel(j/16.f,side));
      p.dark(); p.pipe(edge,.004f,.004f,5,1);
    }
  }
  // Five curved turbine vanes for the track machine, swept in the direction
  // of rotation. The scooter uses the same forging process with three solid ribs.
  void turbine(BikeKit &p,vec3 c,float rim,float width,int blades) {
    p.st(0x303743,M_METAL,.23f,.58f);
    p.rimRing(c,rim,width);
    p.bar(c-Z*width,c+Z*width,.042f,20);
    for(int i=0;i<blades;i++) {
      Ring r[6];
      for(int j=0;j<6;j++) {
        float t=j*.2f, h=TAU*i/blades+t*t*(type?.34f:.57f);
        vec3 radial{cosf(h),sinf(h),0}, tan{-sinf(h),cosf(h),0};
        r[j]={c+radial*lerpM(.028f,rim-.005f,t),tan*((type?.024f:.017f)*(1.12f-.53f*sinf(PI*t))),
              Z*(width*(.36f+.2f*t)),rgb(type?0xacb9bc:0x586371),M_METAL,.23f};
      }
      p.m.loft(r,6,p.n(10),false,.55f);
    }
    if(!q)return;
    p.st(type?0xe4cfa4:0xadcedf,M_METAL,.26f,.64f);
    ring(p,c,rim+.003f,.006f,width*.916f);
    if(!type){
      beam(p,0x68d8f6,.119f);
      ring(p,c,rim-.006f,.003f,width*.885f);
    }
  }
  void runningGear() {
    struct Size { float rim, tyre, fork, tube, arm, rotor; };
    static const Size sizes[] = {{.223f,.065f,.101f,.027f,.139f,.148f},
                                 {.236f,.066f,.108f,.026f,.154f,.145f},
                                 {.151f,.056f,.083f,.019f,.093f,.097f},
                                 {.203f,.029f,.053f,.013f,.058f,0}};
    const auto &d=sizes[type];
    BikeKit &b=k[BP_BODY], &h=k[BP_BARS], &lower=k[BP_LEGS], &arm=k[BP_ARM];
    for(int r=0;r<2;r++) {
      vec3 c=r?back:front;
      float hw=r?s.wheelW*.5f:d.tyre, rim=type==1&&r?.193f:d.rim;
      BikeKit &w=k[r?BP_WHEEL_R:BP_WHEEL_F];
      w.tyre(c,s.wheelR,hw,rim,type==3);
      if(!q) {
        w.dark(); w.bar(c-Z*(hw*.42f),c+Z*(hw*.42f),rim+.004f,44);
      } else if(type==3 || (type==1&&!r)) {
        w.wire(c,rim,hw,type==3?28:40,type==3?.020f:.032f,type==3?.032f:.043f);
        brass(w); ring(w,c,rim,.004f,hw*.918f);
      } else if(type==1) {
        w.cast(c,rim,hw,0x262525,8);
        brass(w); ring(w,c,rim+.004f,.008f,hw*.915f);
      } else turbine(w,c,rim,hw,type?3:5);

      float span=r?d.arm:d.fork, shaft=type==3?.009f:.018f;
      BikeKit &leg=r?arm:lower;
      leg.steel(); leg.bar(c-Z*span,c+Z*span,shaft,14);
      for(float z:{-1.f,1.f}) {
        vec3 end=c+Z*(z*span);
        leg.dark(); leg.bar(end-Z*(z*.012f),end+Z*(z*.012f),d.tube*1.19f,14);
        if(!q) continue;
        leg.bolt(end+Z*(z*.012f),z,shaft*.74f);
        if(type==3) {
          // Stepped, hollow grind pegs with steel washers.
          vec3 a=end+Z*(z*.015f), e=a+Z*(z*.077f);
          leg.dark();leg.bar(end,e,.017f,12);
          leg.steel();leg.bar(a-Z*(z*.005f),a,.019f,14);
          leg.st(0x0d1013);leg.bar(e,e+Z*(z*.0008f),.012f,12);
          continue;
        }
        if((r||type!=0)&&z<0)continue;
        float rad=d.rotor*(r?.78f:1), rz=(span-.034f)*z;
        vec3 dc=c+Z*rz;
        w.disc(dc,rad,rad*.66f,0x493729);
        if(q<2) w.bar(dc-Z*.002f,dc+Z*.002f,rad*.67f,12);
        vec3 clamp=dc+vec3{r?.82f:-.91f,r?.45f:.32f,0}*rad;
        leg.dark();leg.bar(end,clamp,.013f);
        leg.st(type==0?0xc44a32:0x494447,M_METAL,.32f,.45f);
        leg.rbox(clamp,{rad*.153f,rad*.28f,.020f},.011f,r?.53f:-.40f);
        if(q==2) leg.bolt(clamp+Z*(z*.020f),z);
      }
    }

    // Opposed sliders share an axis with the virtual steering pivot but
    // have an offset to maintain mechanical trail. The upper tubes steer,
    // the lowers also translate with wheel compression.
    float length=(g.head.y-front.y)/axis.y;
    vec3 crown=front+axis*length;
    b.dark(); b.bar(g.head-axis*.106f,g.head+axis*.033f,d.tube*1.44f,14);
    h.dark(); h.bar(g.head,crown,.031f,14);
    for(float z:{-1.f,1.f}) {
      vec3 offset=Z*(d.fork*z), start=front+offset, end=crown+offset;
      if(type==3) {
        lower.paint();
        lower.pipe({start,start+axis*.065f-X*.022f,end-axis*.155f-X*.036f,end-axis*.096f-X*.038f},
                   .0125f,.019f,lower.n(12),q?4:1);
        h.dark();h.bar(end-X*.038f-axis*.142f,end-X*.038f,.013f,10);
        h.paint();h.bar(end-X*.038f,crown-X*.038f,.024f);
      } else {
        lower.dark(); lower.bar(start,start+axis*(length*.52f),d.tube*1.11f,14);
        h.chrome(); h.bar(start+axis*(length*.38f),end,d.tube*.76f,14);
        if(type==0)brass(h);else h.dark();
        h.bar(start+axis*(length*.71f),end+axis*.018f,d.tube,14);
        h.dark();
        for(float t:{0.f,.097f}) h.bar(g.head-axis*t,end-axis*t,.021f,12);
        if(q) {
          for(float t:{.085f,length*.51f}) {
            if(type==1) brass(lower); else lower.steel();
            lower.bar(start+axis*(t-.006f),start+axis*(t+.006f),d.tube*1.16f,14);
          }
          h.chrome(); h.bar(end+axis*.018f,end+axis*.025f,d.tube*.66f,8);
        }
      }

      vec3 grip=g.grip; grip.z*=z;
      vec3 inner=grip-Z*(z*.085f), tip=grip+Z*(z*.066f);
      if(type==3) {
        h.paint(); h.pipe({g.head+Y*.062f,g.head+vec3{0,.070f,z*.063f},inner+vec3{.015f,-.030f,-.017f*z},inner},
                         .014f,.011f,h.n(12),q?5:1);
      } else {
        if(type==1)h.chrome();else h.dark();
        h.pipe({type==0?end:g.head,lerpM(type==0?end:g.head,inner,.40f)+Y*(type==1?.087f:.017f),inner,grip},
               type==1?.017f:.013f,.011f,h.n(12),q?4:1);
      }
      h.rubber(); h.bar(inner,tip,.017f,14);
      if(q) {
        if(type==0||type==1) brass(h);else h.steel();
        h.bar(tip,tip+Z*(z*.009f),.0175f,14);
        if(type!=3||z>0) h.lever(grip,z,.013f);
        if(q==2) {
          h.st(0x28272b,M_RUBBER,.75f);
          for(int i=0;i<7;i++) {
            vec3 c=grip+Z*(z*(i-3)*.016f);
            h.bar(c,c+Z*(z*.003f),.0177f,12);
          }
          if(type!=3||z>0) {
            h.rubber();h.pipe({inner,inner+vec3{.079f,-.008f,-.036f*z},g.head+vec3{.055f,.054f,.034f*z},g.head-axis*.089f},
                             .003f,.004f,5,6);
          }
        }
      }
      if(type<=1) {
        vec3 peg=g.foot;peg.z*=z;
        b.steel(); b.bar(peg-Z*(z*.114f),peg+Z*(z*.049f),.012f);
        b.rubber();b.bar(peg-Z*(z*.035f),peg+Z*(z*.046f),.017f,12);
      }
    }
    if(!q)return;
    BikeKit &t=k[BP_STAND];
    vec3 pin=standPin(type+4), sole={pin.x-.074f,type==3?.032f:.051f,type==3?-.144f:-.252f};
    t.dark(); t.bar(pin,sole,type==3?.0065f:.011f);
    t.rbox(sole,{.026f,.005f,.016f},.004f);
    t.steel(); t.bar(pin-Z*.01f,pin+Z*.01f,.014f);
    if(type==3)b.bar(g.bb,pin,.011f);
    else b.bar({pin.x,pin.y,0},pin,.016f);
  }

  // A shock body and piston, with a wound spring at showroom distance.
  void shock(BikeKit &p, vec3 a, vec3 b, float r, unsigned color) {
    vec3 n=norm(b-a), u=norm(cross(n,Z));
    p.chrome(); p.bar(a,b,r*.44f,12);
    p.dark(); p.bar(lerpM(a,b,.52f),b,r,14);
    if(!q)return;
    for(float t:{.17f,.83f}) {
      vec3 c=lerpM(a,b,t);
      p.steel(); p.bar(c-n*.005f,c+n*.005f,r*1.5f,14);
    }
    p.st(color,M_METAL,.31f,.48f);
    if(q==2){
      std::vector<vec3> coil;
      for(int i=0;i<=72;i++) {
        float t=i/72.f, h=t*TAU*8;
        coil.push_back(lerpM(a,b,.18f+.64f*t)+(u*cosf(h)+Z*sinf(h))*(r*1.25f));
      }
      p.pipe(coil,.0037f,.0037f,5,1,false);
    }else p.bar(lerpM(a,b,.18f),lerpM(a,b,.82f),r*1.18f);
  }
  void clocks(vec3 c, float w, unsigned color) {
    if(!q)return;
    auto &h=k[BP_BARS];
    h.dark(); h.rbox(c,{.038f,.014f,w},.009f,.54f);
    h.st(0x0d1520,M_PLAIN,.17f);
    vec3 p=c+vec3{-.008f,.013f,0}, f{.857f,.514f,0};
    h.rbox(p,{.029f,.002f,w*.90f},.002f,.54f);
    if(q==2) {
      beam(h,color,.27f);
      for(int i=0;i<10;i++) {
        float x=(i-4.5f)*w*.15f;
        h.rbox(p+f*.009f+Z*x+Y*.0025f,{.006f+.00044f*i,.00038f,w*.042f},.0003f,.54f);
      }
      beam(h,0xc0e6ff,.19f);h.bar(p-f*.014f+Y*.003f-Z*(w*.64f),p-f*.014f+Y*.003f+Z*(w*.23f),.0014f);
    }
  }

  // Quill RS. One continuous tank and airbox, twin raised fairing cheeks,
  // splayed shark-gill intakes, and a narrow cantilever tail over the tyre.
  void quill() {
    auto &b=k[BP_BODY], &h=k[BP_BARS], &a=k[BP_ARM], &lo=k[BP_LEGS];
    auto &head=k[BP_HEADLAMP], &tail=k[BP_TAILLAMP];
    fender(lo,front,.086f,.76f,2.52f,.039f,.055f);
    fender(a,back,.112f,.96f,2.01f,.029f,.038f);
    for(float z:{-1.f,1.f}) {
      a.dark();
      a.pipe({{-.442f,.397f,.137f*z},{-.496f,.531f,.115f*z},{-.579f,.588f,.095f*z}},
             .017f,.012f,a.n(10),q?4:1);
      if(q) {
        a.bar({-.563f,.580f,.098f*z},{-.670f,.614f,.099f*z},.009f);
        a.steel();a.bolt({-.512f,.548f,.122f*z},z,.006f);
      }
    }
    b.st(0x20232b,M_METAL,.33f,.53f);
    b.hull({{-.351f,.428f,.039f,.067f},{-.229f,.504f,.141f,.205f},{-.074f,.486f,.167f,.215f},
            {.261f,.472f,.153f,.223f},{.387f,.492f,.093f,.122f}},18,.69f);
    b.paint();
    b.hull({{-.403f,.282f,.065f,.010f},{-.309f,.260f,.111f,.047f},{-.182f,.240f,.152f,.067f},
            {.268f,.259f,.159f,.099f},{.365f,.342f,.124f,.074f},{.401f,.449f,.063f,.026f}},20,.58f);
    b.st(0x18202a,M_METAL,.34f,.48f);
    b.hull({{-.876f,.924f,.024f,.019f},{-.7f,.872f,.086f,.053f},{-.39f,.761f,.104f,.069f},
            {-.184f,.691f,.114f,.085f},{.019f,.633f,.123f,.075f}},18,.66f);
    b.paint();
    b.hull({{-.894f,.938f,.061f,.012f},{-.84f,.943f,.106f,.034f},{-.703f,.907f,.131f,.060f},
            {-.56f,.850f,.127f,.054f},{-.411f,.792f,.116f,.022f},{-.306f,.756f,.081f,.010f}},20,.63f);
    b.rubber();
    b.hull({{-.55f,.855f,.084f,.019f},{-.432f,.828f,.141f,.044f},{-.291f,.787f,.143f,.042f},
            {-.163f,.781f,.107f,.044f},{-.038f,.795f,.082f,.025f}},20,.66f);
    b.paint(.94f);
    b.hull({{-.108f,.795f,.063f,.029f},{-.016f,.824f,.121f,.087f},{.136f,.842f,.176f,.134f},
            {.233f,.847f,.167f,.134f},{.344f,.853f,.130f,.099f},{.407f,.826f,.066f,.047f}},24,.83f);
    if(q) {
      b.steel(); b.bar({.199f,.973f,0},{.199f,.984f,0},.046f,22);
      b.dark(); b.bar({.199f,.984f,0},{.199f,.986f,0},.034f,22);
    }
    std::vector<vec4> cheek={{.008f,.574f,.168f,.023f},{.095f,.589f,.185f,.115f},{.220f,.601f,.198f,.206f},
        {.326f,.622f,.203f,.209f},{.388f,.663f,.207f,.184f},{.465f,.748f,.197f,.121f},
        {.551f,.807f,.175f,.091f},{.703f,.825f,.157f,.073f},{.792f,.821f,.117f,.049f},{.823f,.818f,.068f,.021f}};
    // Keep the fork tunnel open around the front tyre; bridge over its crown.
    for(float z:{-1.f,1.f}) {
      std::vector<vec4> wing=cheek;
      for(auto &c:wing)c.z-=.130f;
      wing[7].z=.044f;wing[8].z=.028f;wing[9].z=.010f;
      b.paint(); b.hull(wing,24,.65f,.130f*z);
    }
    // Unwrap on the split mould before moving each side to the cheek.
    for(auto &c:cheek)c.z-=.130f;
    size_t i0=b.m.out->v.size();
    b.decal(cheek,.65f,{.127f,.608f},{.350f,.635f},.029f,script);
    for(size_t i=i0;i<b.m.out->v.size();i++) {
      auto &z=b.m.out->v[i].p.z; z+=sgn(z)*.130f;
    }
    b.dark(); b.hull({{.526f,.856f,.154f,.038f},{.613f,.849f,.16f,.064f},{.739f,.812f,.139f,.052f},
                      {.810f,.805f,.124f,.039f},{.831f,.798f,.071f,.020f}},20,.56f);
    b.st(0x213341,M_METAL,.105f,.58f);
    auto screen=[](float u,float v) {
      float t=v*2-1;
      return vec3{.745f-u*.307f-.044f*t*t,.863f+.254f*u-.087f*u*u-.073f*t*t,.133f*t*(1+.097f*u)};
    };
    b.skin(18,16,screen);
    for(float z:{-1.f,1.f}) {
      vec3 pivot=g.pivot+Z*(.125f*z);
      a.st(0x5d6570,M_METAL,.35f,.83f);
      a.hull({{-.766f,.320f,.022f,.027f},{-.635f,.326f,.024f,.038f},{-.423f,.378f,.029f,.072f},
              {-.306f,.405f,.031f,.072f},{-.207f,.398f,.032f,.037f}},12,.61f,.132f*z);
      a.bar(pivot,pivot+Z*(.038f*z),.036f,16);
      b.dark(); b.bar(g.pivot,pivot,.055f);
      b.pipe({pivot,{-.08f,.654f,.131f*z},{.357f,.826f,.115f*z}},.048f,.029f,b.n(12),q?4:1);
      b.steel(); b.bar(pivot,g.foot*vec3{1,1,z},.014f);
      if(!q) continue;
      b.dark(); b.bar({-.164f,.453f,.123f*z},{-.164f,.453f,.179f*z},.096f,24);
      b.st(0x8c7654,M_METAL,.27f,.64f); b.bar({-.164f,.453f,.178f*z},{-.164f,.453f,.185f*z},.078f,22);
      b.dark(); b.bar({-.164f,.453f,.185f*z},{-.164f,.453f,.188f*z},.046f,22);
      b.mirror({.559f,.876f,z*.155f},{.447f,1.006f,z*.309f},.068f,.031f,false);
      b.blinker({.523f,.930f,z*.220f},{.474f,1.005f,z*.309f});
      b.st(0x11151c,M_METAL,.3f,.43f);
      for(int j=0;j<3;j++) {
        float x=.171f+.052f*j;
        b.hull({{x-.014f,.504f,.009f,.004f},{x+.018f,.530f,.019f,.013f},{x+.068f,.569f,.007f,.005f}},
               12,.66f,z*(.190f+.0035f*j));
      }
      b.dark();b.pipe({screen(0,z>0?1:0),screen(.5f,z>0?1:0),screen(1,z>0?1:0)},.006f,.004f,6);
      b.st(0x202634,M_METAL,.27f,.57f);
      b.hull({{.464f,.761f,.019f,.004f},{.560f,.743f,.082f,.016f},{.682f,.776f,.023f,.005f}},12,.58f,.211f*z);
      beam(b,0x9fe5ff,.22f);
      b.pipe({{.818f,.823f,.111f*z},{.794f,.839f,.158f*z},{.719f,.854f,.171f*z},{.612f,.869f,.175f*z}},.006f,.003f,7);
      if(q==2) for(int j=0;j<7;j++) {
        float t=j*TAU/7;
        b.bolt({-.164f+.065f*cosf(t),.453f+.065f*sinf(t),.185f*z},z,.005f);
      }
    }
    for(float z:{-1.f,1.f}){
      beam(head,0xb6efff,.62f);head.bar({.828f,.802f,z*.035f},{.809f,.813f,z*.114f},.012f);
      beam(tail,0xff1a0e,.48f);tail.bar({-.898f,.935f,z*.013f},{-.882f,.943f,z*.096f},.009f);
      beam(b,0xd8191c,.17f);b.bar({-.897f,.934f,z*.012f},{-.880f,.942f,z*.097f},.007f);
    }
    h.dark(); h.bar(g.head,g.head+vec3{.059f,.077f,0},.020f);
    clocks({.485f,.951f,0},.069f,0x50cfff);
    b.dark();b.pipe({{.14f,.34f,.062f},{-.20f,.251f,.142f},{-.508f,.305f,.178f}},.034f,.060f,b.n(16),q?4:1);
    b.st(0x97795a,M_METAL,.23f,.69f);
    vec3 outlet{-.521f,.307f,.181f}, dir{-.98f,.17f,.05f};
    b.bar(outlet-dir*.192f,outlet,.062f,20);
    b.dark();b.bar(outlet,outlet+dir*.009f,.050f,20);
    if(q){
      shock(b,{-.369f,.427f,0},{-.119f,.712f,0},.030f,0xe29d3a);
      k[BP_WHEEL_R].sprocket(back-Z*.108f,.101f,28,0x8d734d);
      a.chain(g.pivot,.048f,back,.101f,-.108f);
      a.dark();
      a.pipe({back-Z*.153f,{-.931f,.401f,-.139f},{-1.071f,.464f,-.103f},{-1.083f,.503f,0}},
             .013f,.009f,a.n(10),3);
      a.plate({-1.09f,.519f,0},-.27f);
    }
  }

  // Coffin 12. Low double cradle, narrow laced front and fat rear alloy.
  // Exposed V cylinder banks carry fins, pushrod tubes and rocker caps.
  void coffin() {
    auto &b=k[BP_BODY], &h=k[BP_BARS], &a=k[BP_ARM], &lo=k[BP_LEGS];
    auto &head=k[BP_HEADLAMP], &tail=k[BP_TAILLAMP];
    fender(lo,front,.083f,1.22f,2.52f,.032f,.037f);
    fender(b,back,.142f,.40f,2.51f,.078f,.095f);
    b.st(0x171719,M_METAL,.31f,.62f);
    b.bar(g.head,{-.273f,.586f,0},.046f,14);
    b.hull({{-.536f,.556f,.086f,.045f},{-.419f,.506f,.116f,.111f},{-.269f,.464f,.129f,.136f},
            {-.185f,.469f,.095f,.133f}},16,.62f);
    b.st(0x4d3025,M_PLAIN,.71f);
    b.hull({{-.846f,.758f,.094f,.019f},{-.758f,.768f,.144f,.040f},{-.604f,.747f,.150f,.052f},
            {-.534f,.688f,.146f,.059f},{-.402f,.640f,.161f,.052f},{-.311f,.636f,.145f,.054f},
            {-.158f,.668f,.101f,.049f},{-.092f,.682f,.073f,.032f}},20,.80f);
    std::vector<vec4> tank={{-.181f,.702f,.054f,.019f},{-.093f,.737f,.105f,.062f},
         {.131f,.817f,.173f,.128f},{.258f,.850f,.177f,.138f},{.345f,.870f,.155f,.119f},
         {.425f,.881f,.108f,.070f},{.451f,.879f,.036f,.029f}};
    b.paint(); b.hull(tank,26,.88f);
    b.decal(tank,.88f,{.025f,.764f},{.340f,.855f},.036f,script);
    if(q) {
      brass(b); b.bar({.261f,.975f,0},{.261f,.997f,0},.036f,24);
      b.chrome(); b.bar({.261f,.997f,0},{.261f,1.003f,0},.026f,18);
    }
    vec3 sump{.074f,.346f,0};
    b.dark(); b.bar(sump-Z*.155f,sump+Z*.155f,.158f,28);
    for(float z:{-1.f,1.f}) {
      vec3 p=Z*z;
      // Triple-rail cradle and a half-loop luggage hoop behind the pillion.
      b.st(0x313336,M_METAL,.26f,.70f);
      b.pipe({g.head-axis*.044f,{.451f,.664f,z*.079f},{.408f,.303f,z*.098f},{.313f,.196f,z*.102f},
              {-.159f,.193f,z*.112f},g.pivot+p*.130f,{-.396f,.590f,z*.106f},{-.874f,.713f,z*.121f}},
             .028f,.018f,b.n(13),q?4:1);
      b.bar({-.437f,.594f,z*.087f},{.266f,.796f,z*.083f},.022f,12);
      b.chrome();
      b.pipe({{-.743f,.685f,z*.135f},{-.906f,.756f,z*.145f},{-.935f,.847f,z*.110f},{-.935f,.853f,0}},
             .012f,.012f,b.n(10),q?4:1);
      a.dark();a.bar(back+p*.154f,g.pivot+p*.135f,.032f,14);
      a.steel();a.bar(g.pivot,g.pivot+p*.151f,.041f,14);
      b.steel(); b.bar({.365f,.253f,z*.09f},g.foot*vec3{1,1,z},.016f);
      b.bar({-.393f,.428f,z*.110f},{-.36f,.36f,z*.24f},.012f);
      b.rubber();b.bar({-.36f,.36f,z*.195f},{-.36f,.36f,z*.260f},.016f);
      shock(b,{-.805f,.354f,.163f*z},{-.668f,.710f,.154f*z},.023f,0xb47c48);
      if(q) {
        b.chrome();b.bar(sump+p*.149f,sump+p*.178f,.132f,26);
        b.dark();b.bar(sump+p*.178f,sump+p*.194f,.118f,28);
        brass(b);b.bar(sump+p*.194f,sump+p*.203f,.067f,24);
        b.dark();b.bar(sump+p*.203f,sump+p*.204f,.061f,24);
        for(int i=0;i<8;i++){
          float theta=TAU*i/8.f;
          b.steel();b.bolt(sump+p*.194f+vec3{.099f*cosf(theta),.099f*sinf(theta),0},z,.006f);
        }
        // Thin copper teardrop pinstripe follows the top shoulder of the tank.
        std::vector<vec3> trim;
        for(int i=0;i<20;i++) {
          float x=-.129f+i*.029f;
          vec4 r=BikeKit::bikeAt(tank,x);
          trim.push_back({x,r.y+r.w*.73f,z*r.z*.754f});
        }
        brass(b); b.pipe(trim,.003f,.002f,5,1);
        vec3 grip=g.grip*vec3{1,1,z};
        h.mirror(grip-p*.082f,grip+vec3{.043f,.117f,.031f*z},.054f,.054f,true);
        h.blinker(g.head-axis*.087f+p*.085f,{.625f,.785f,z*.176f});
        b.blinker({-1.026f,.669f,z*.090f},{-1.045f,.667f,z*.157f});
      }
    }
    for(float bank:{-1.f,1.f}){
      vec3 c=sump+vec3{.045f*bank,.036f,.027f*bank}, d{.466f*bank,.885f,0};
      vec3 top=c+d*(bank>0?.340f:.297f);
      b.st(0x191a1d,M_METAL,.42f,.52f);b.bar(c,top,.103f,22);
      if(q){
        int count=q==2?10:4;
        for(int j=0;j<count;j++){
          float t=j/float(count);
          vec3 start=lerpM(c,top,.28f+t*.68f);
          b.st(j%4==0?0xba8553:0x9ea0a2,M_METAL,.34f,.74f);
          b.bar(start,start+d*.006f,.111f+.006f*t,16);
        }
        for(float z:{-1.f,1.f}){
          b.chrome();
          b.bar(c+vec3{.072f*bank,0,.115f*z},top+vec3{.048f*bank,0,.115f*z},.0095f,10);
        }
      }
      brass(b); b.bar(top-d*.032f,top,.120f,18);
      b.dark(); b.m.cyl(top,top+d*.041f,.119f,.094f,b.n(16));
    }
    if(q) {
      // Braided plug leads sit behind the copper intake bell.
      b.rubber();
      for(float z:{-1.f,1.f}) b.pipe({{-.113f,.625f,.113f*z},{.010f,.674f,.132f*z},
          {.138f,.673f,.132f*z},{.247f,.648f,.129f*z}},.007f,.007f,7,5);
      vec3 inlet{.060f,.570f,0};
      b.dark();b.bar(inlet-Z*.153f,inlet+Z*.153f,.059f,18);
      for(float z:{-1.f,1.f}) {
        brass(b);b.bar(inlet+Z*(.136f*z),inlet+Z*(.160f*z),.059f,22);
        b.dark();b.bar(inlet+Z*(.160f*z),inlet+Z*(.163f*z),.050f,20);
        for(int i=-2;i<=2;i++) {
          b.steel();b.bar(inlet+vec3{-.038f,.014f*i,z*.165f},inlet+vec3{.038f,.014f*i,z*.165f},.002f,6);
        }
      }
    }
    // Two hot collectors on the right, with brushed heat shields and dark bores.
    for(int i=0;i<2;i++){
      float y=.214f+i*.086f;
      std::vector<vec3> bend=i?std::vector<vec3>{{-.103f,.564f,.081f},{-.156f,.536f,.181f},
                      {-.178f,.352f,.201f},{-.241f,y,.211f},{-.469f,y,.214f}}
                 :std::vector<vec3>{{.277f,.598f,.094f},{.353f,.481f,.168f},{.298f,.261f,.203f},
                      {.045f,y,.212f},{-.469f,y,.214f}};
      b.st(0x95745e,M_METAL,.30f,.82f);b.pipe(bend,.029f,.034f,b.n(15),q?6:1);
      vec3 start{-.422f,y,.214f}, end{-.981f-.078f*i,y+.069f,.219f}, d=norm(end-start);
      b.chrome(); b.m.cyl(start,end,.034f,.046f,b.n(18));
      b.dark();b.bar(start+d*.035f,end-d*.024f,.0465f,16);
      brass(b);b.bar(end-d*.027f,end-d*.019f,.048f,16);
      b.st(0x111215,M_PLAIN,.65f);b.bar(end,end+d*.001f,.038f,18);
    }
    if(q) {
      k[BP_WHEEL_R].sprocket(back-Z*.128f,.135f,36,0xab8257);
      a.chain(g.pivot,.059f,back,.135f,-.128f);
      a.dark();a.bar(back+vec3{0,.146f,-.124f},g.pivot+vec3{0,.072f,-.124f},.012f);
      b.plate({-1.162f,.525f,0},-.48f);
      b.dark();b.bar({-1.099f,.628f,0},{-1.159f,.529f,0},.019f);
    }
    // Big projector with a ribbed heat sink and a smaller handlebar instrument.
    vec3 lens{.712f,.851f,0};
    h.dark(); h.m.cyl(g.head,lens,.048f,.104f,h.n(28));
    brass(h);h.bar(lens-X*.014f,lens+X*.014f,.101f,28);
    h.st(0x294150,M_METAL,.15f,.52f);h.bar(lens+X*.014f,lens+X*.020f,.089f,28);
    beam(head,0xffd898,.45f);head.bar(lens+X*.021f,lens+X*.027f,.078f,26);
    if(q) for(int j=-1;j<2;j++) {
      h.dark(); h.bar(lens+vec3{.029f,.038f*j,-.086f},lens+vec3{.029f,.038f*j,.086f},.005f,8);
    }
    h.dark();h.bar(g.head,g.head+vec3{-.036f,.129f,0},.020f);
    clocks({.457f,1.005f,0},.069f,0xff9140);
    vec3 light{-1.118f,.620f,0};
    b.dark();b.rbox(light,{.034f,.030f,.089f},.017f,-.55f);
    beam(b,0xa8170c,.15f);b.rbox(light+vec3{-.032f,.019f,0},{.010f,.021f,.076f},.008f,-.55f);
    beam(tail,0xff3120,.43f);tail.rbox(light+vec3{-.036f,.022f,0},{.010f,.014f,.072f},.008f,-.55f);
  }

  // Skip 55. Stamped apron, flat step-through deck and an upswept twin saddle.
  // The lens and instruments rotate with the bar pod, the legshield stays fixed.
  void skip() {
    auto &b=k[BP_BODY], &h=k[BP_BARS], &a=k[BP_ARM], &lo=k[BP_LEGS];
    auto &head=k[BP_HEADLAMP], &tail=k[BP_TAILLAMP];
    fender(lo,front,.086f,.64f,2.60f,.036f,.056f);
    for(float z:{-1.f,1.f}) {
      lo.dark(); lo.bar(front+axis*.174f+Z*(.083f*z),front+axis*.254f+Z*(.069f*z),.009f);
    }
    fender(a,back,.085f,1.25f,2.84f,.036f,.028f);
    b.paint();
    b.hull({{-.341f,.292f,.102f,.063f},{-.197f,.236f,.135f,.073f},{-.054f,.204f,.165f,.049f},
            {.174f,.200f,.171f,.041f},{.259f,.225f,.156f,.063f},{.322f,.292f,.135f,.058f},{.346f,.381f,.104f,.021f}},
            18,.61f);
    b.rubber();
    b.hull({{-.142f,.261f,.115f,.006f},{-.047f,.254f,.159f,.012f},{.179f,.249f,.165f,.011f},{.246f,.268f,.135f,.009f}},12,.51f);
    if(q)for(float z:{-1.f,1.f})for(int i=1;i<=5;i++){
      b.st(0x333335,M_RUBBER,.85f); b.bar({-.072f,.264f,.027f*i*z},{.206f,.258f,.027f*i*z},.003f,6);
    }

    // Sweep the skirt from the floor into the steering column, with a folded
    // perimeter seam and a recessed black glovebox on the rider side.
    auto shield=[](float u,float v) {
      float t=v*2-1;
      float w=.153f+.036f*sinf(u*PI)-.033f*u*u;
      return vec3{.267f+.090f*sinf(u*2.83f)+.041f*u-t*t*.089f,.233f+u*.653f-.052f*u*t*t,w*t};
    };
    b.paint(); b.skin(26,18,shield);
    b.paint(.84f);
    b.hull({{-.235f,.484f,.160f,.174f},{-.152f,.484f,.156f,.196f},{-.097f,.472f,.153f,.185f},
            {-.061f,.438f,.127f,.164f},{-.042f,.381f,.088f,.131f},{-.033f,.374f,.041f,.076f}},20,.70f);
    b.paint(.89f); b.hull({{.23f,.311f,.061f,.063f},{.279f,.401f,.087f,.158f},{.305f,.517f,.097f,.224f},
                            {.345f,.623f,.111f,.257f},{.39f,.749f,.093f,.122f},{.419f,.782f,.052f,.052f}},16,.77f);
    if(q) {
      b.plastic();b.rbox({.251f,.670f,0},{.041f,.076f,.109f},.031f,-.076f);
      b.chrome(); b.bar({.208f,.692f,-.030f},{.208f,.692f,.030f},.006f);
      b.dark(); b.rbox({.425f,.759f,0},{.012f,.070f,.046f},.010f,-.16f);
      for(int j=0;j<5;j++){
        b.steel();b.bar({.432f+.0035f*j,.715f+.021f*j,-.040f},{.432f+.0035f*j,.715f+.021f*j,.040f},.004f);
      }
    }
    for(float z:{-1.f,1.f}){
      std::vector<vec3> edge;
      for(int i=0;i<18;i++)edge.push_back(shield(i/17.f,z>0?1:0));
      b.chrome();b.pipe(edge,.009f,.006f,b.n(9),1);
      if(q){
        std::vector<vec3> turn;
        for(int i=5;i<13;i++)turn.push_back(shield(i/17.f,z>0?.934f:.066f)+X*.006f);
        beam(b,0xffa43d,.18f);b.pipe(turn,.0075f,.0075f,7,1);
      }
    }

    std::vector<vec4> pod={{-.913f,.641f,.070f,.031f},{-.867f,.617f,.133f,.086f},
         {-.746f,.586f,.187f,.125f},{-.527f,.536f,.201f,.163f},{-.341f,.499f,.192f,.192f},
         {-.223f,.512f,.166f,.186f},{-.137f,.498f,.134f,.160f},{-.090f,.490f,.129f,.114f}};
    // The central undertray arches over the tyre. Each side pressing has
    // enough clearance for the engine and CVT to move beneath it.
    b.dark(); b.hull({{-.911f,.634f,.061f,.028f},{-.664f,.635f,.163f,.067f},{-.467f,.594f,.167f,.109f},
          {-.351f,.511f,.152f,.171f},{-.185f,.482f,.133f,.204f},{-.092f,.445f,.103f,.137f},
          {-.050f,.317f,.095f,.071f}},16,.64f);
    for(auto &c:pod)c.z=std::max(.011f,c.z-.1295f);
    for(float z:{-1.f,1.f}){
      // Roll the stamping back into the tail and the front leg recess.
      size_t first=b.m.out->v.size();
      b.paint();b.hull(pod,24,.75f,.1335f*z);
      for(size_t i=first;i<b.m.out->v.size();i++) {
        auto &p=b.m.out->v[i].p;
        p.z-=z*(.066f*sat((-.809f-p.x)/.100f)+.037f*sat((p.x+.218f)/.130f));
      }
      b.chrome();
      b.pipe({{-.812f,.703f,.103f*z},{-.816f,.768f,.143f*z},{-.890f,.807f,.138f*z},{-.923f,.810f,0}},
             .010f,.012f,b.n(12),q?4:1);
      b.steel();b.bar({-.243f,.304f,.125f*z},{-.135f,.283f,.188f*z},.015f);
      b.rubber();b.bar({-.187f,.287f,.187f*z},{-.105f,.280f,.189f*z},.016f);
      if(q) {
        b.st(0xdac6a0,M_METAL,.24f,.40f);
        b.pipe({{-.884f,.605f,.13f*z},{-.739f,.516f,.187f*z},{-.553f,.451f,.196f*z},
                {-.337f,.378f,.178f*z},{-.178f,.378f,.133f*z}},.006f,.009f,7,5);
        for(int i=0;i<3;i++) {
          b.dark();
          b.bar({-.373f+.034f*i,.460f,(.197f-.006f*i)*z},{-.337f+.034f*i,.550f,(.196f-.006f*i)*z},.009f);
        }
        b.blinker({-.846f,.594f,z*.115f},{-.890f,.590f,z*.131f});
      }
    }
    size_t i0=b.m.out->v.size();
    b.decal(pod,.75f,{-.744f,.609f},{-.464f,.556f},.036f,script);
    for(size_t i=i0;i<b.m.out->v.size();i++) {
      auto &z=b.m.out->v[i].p.z;z+=sgn(z)*.1335f;
    }
    b.rubber();
    b.hull({{-.863f,.712f,.075f,.038f},{-.731f,.742f,.164f,.076f},{-.491f,.736f,.167f,.066f},
            {-.309f,.711f,.148f,.061f},{-.173f,.705f,.118f,.063f},{-.091f,.668f,.083f,.043f}},20,.70f);
    b.st(0x393133,M_PLAIN,.75f);b.hull({{-.459f,.729f,.167f,.067f},{-.445f,.728f,.168f,.067f},{-.424f,.725f,.166f,.065f}},18,.68f);
    a.dark();a.bar(back,g.pivot,.059f,18);
    a.st(0x504f52,M_METAL,.35f,.48f);
    a.hull({{-.716f,.245f,.018f,.062f},{-.643f,.246f,.040f,.081f},{-.477f,.256f,.039f,.058f},
            {-.288f,.275f,.044f,.100f},{-.205f,.282f,.040f,.079f},{-.177f,.287f,.022f,.049f}},15,.81f,-.102f);
    a.dark();a.bar(g.pivot-Z*.112f,g.pivot-Z*.145f,.071f,18);
    a.steel();a.bar(g.pivot-Z*.145f,g.pivot-Z*.148f,.048f,16);
    shock(b,{-.632f,.282f,-.125f},{-.558f,.509f,-.134f},.016f,0xa66636);
    a.steel();a.pipe({g.pivot,{-.372f,.196f,.132f},{-.478f,.222f,.132f},{-.759f,.300f,.134f}},.017f,.028f,a.n(10),q?4:1);
    a.dark();a.bar({-.465f,.208f,.128f},{-.801f,.319f,.128f},.054f,18);
    a.chrome();a.bar({-.801f,.319f,.128f},{-.819f,.325f,.128f},.035f,16);
    a.st(0x0b0c0d);a.bar({-.818f,.325f,.128f},{-.825f,.327f,.128f},.027f,14);
    if(q) {
      a.steel();a.rbox({-.624f,.265f,.174f},{.116f,.030f,.012f},.011f,-.304f);
      for(float x:{-.095f,.095f})a.bolt({-.624f+x,.265f-x*.315f,.185f},1.f);
      b.dark(); b.bar({-.870f,.597f,0},{-.937f,.467f,0},.023f);
      b.plate({-.946f,.471f,0},-.41f);
    }
    h.paint();
    h.hull({{.226f,.972f,.057f,.031f},{.271f,.971f,.152f,.064f},{.319f,.957f,.188f,.079f},
            {.386f,.960f,.151f,.081f},{.434f,.951f,.118f,.072f},{.458f,.951f,.098f,.063f}},22,.64f);
    h.dark();h.bar(g.head,{.318f,.923f,0},.043f,16);
    for(float z:{-1.f,1.f}){
      h.paint();h.bar({.294f,.968f,.120f*z},{.228f,.992f,.194f*z},.037f,14);
      h.mirror({.260f,1.002f,z*.164f},{.251f,1.124f,z*.269f},.048f,.048f,true);
    }
    clocks({.268f,1.022f,0},.079f,0xa3f48f);
    h.chrome();h.rbox({.453f,.951f,0},{.022f,.061f,.109f},.021f);
    h.dark();h.rbox({.474f,.951f,0},{.011f,.052f,.100f},.010f);
    beam(head,0xfff6dc,.48f);head.rbox({.484f,.951f,0},{.006f,.038f,.084f},.006f);
    if(q)for(int j=-1;j<2;j++) {
      h.steel();h.bar({.491f,.908f,j*.042f},{.491f,.993f,j*.042f},.003f);
    }
    beam(b,0x961520,.20f);b.rbox({-.907f,.644f,0},{.020f,.038f,.092f},.018f);
    beam(tail,0xff3020,.51f);tail.rbox({-.928f,.644f,0},{.007f,.024f,.081f},.007f);
  }

  // Piston. Hydroformed spine, split stays, gyro detangler and hollow pegs.
  // The actual crank centre drives the sprocket, pedal pins, feet and chain.
  void piston() {
    auto &b=k[BP_BODY], &h=k[BP_BARS], &a=k[BP_ARM], &c=k[BP_CRANK], &ped=k[BP_PEDAL];
    vec3 bb=g.bb, collar{-.157f,.535f,0}, nose=g.head-axis*.074f;
    std::vector<vec4> spine={{-.159f,.524f,.016f,.020f},{-.091f,.530f,.022f,.032f},
        {.047f,.548f,.028f,.037f},{.175f,.581f,.028f,.037f},{.275f,.596f,.025f,.042f},
        {.343f,.593f,.022f,.046f},{.367f,.589f,.018f,.035f}};
    b.paint();
    b.hull(spine,18,.66f);
    b.decal(spine,.66f,{-.046f,.529f},{.220f,.584f},.018f,script);
    b.st(0x252a30,M_METAL,.24f,.56f); b.bar(bb,collar,.018f,16);
    b.pipe({bb,bb+vec3{.095f,.023f,0},{.175f,.401f,0},nose},.027f,.021f,b.n(18),q?6:1);
    b.bar(nose-axis*.016f,g.head+axis*.012f,.026f,18);
    b.dark();b.bar(bb-Z*.052f,bb+Z*.052f,.025f,18);
    brass(b); b.bar(collar-Y*.009f,collar+Y*.018f,.022f,16);
    b.st(0x282e36,M_METAL,.24f,.56f);
    vec3 seat{-.187f,.652f,0};
    b.bar(collar,seat,.0135f,14);
    b.rubber();
    b.hull({{-.322f,.671f,.040f,.016f},{-.290f,.674f,.073f,.032f},{-.212f,.668f,.064f,.028f},
            {-.141f,.663f,.036f,.024f},{-.055f,.670f,.024f,.019f},{-.043f,.675f,.019f,.011f}},18,.79f);
    beam(b,0xdc3525,.13f);
    b.bar({-.308f,.643f,-.027f},{-.308f,.643f,.027f},.008f,10);
    b.dark(); b.bar({-.309f,.643f,0},{-.262f,.66f,0},.006f);
    h.dark(); h.bar(g.head,g.head+Y*.064f,.016f,16);
    brass(h);h.bar(g.head+Y*.049f,g.head+Y*.071f,.023f,14);
    h.paint();h.bar({.337f,.835f,-.148f},{.337f,.835f,.148f},.010f,12);
    h.rubber();h.bar({.331f,.835f,-.093f},{.331f,.835f,.093f},.027f,16);
    if(q){
      h.steel();h.bar(g.head+axis*.007f,g.head+axis*.017f,.037f,20);
      h.dark();h.bar(g.head+axis*.017f,g.head+axis*.026f,.034f,20);
      h.steel();h.bar(g.head+axis*.026f,g.head+axis*.033f,.037f,20);
      h.rubber();h.pipe({g.grip-Z*.069f,{.386f,.899f,.114f},{.439f,.768f,.051f},g.head+vec3{.030f,.031f,0}},
                       .0024f,.0028f,6,6);
      b.rubber();b.pipe({g.head+vec3{.018f,.013f,-.021f},{.220f,.528f,-.013f},{-.094f,.478f,-.021f},
                         {-.234f,.474f,-.034f}},.0028f,.0024f,6,6);
      h.chrome();h.bar({.312f,.924f,-.179f},{.312f,.975f,-.179f},.010f);
      h.m.ball({.312f,.966f,-.179f},{.025f,.019f,.025f},h.n(16),h.n(10));
      h.st(0xe4eeed,M_PLAIN,.23f,.16f);h.rbox({.355f,.837f,0},{.006f,.015f,.034f},.005f);
      for(float z:{-1.f,1.f}){
        b.steel();b.bar(seat-Z*(.021f*z),{-.283f,.654f,-.020f*z},.004f);
        b.steel();b.bar(seat-Z*(.021f*z),{-.088f,.659f,-.016f*z},.004f);
        h.st(0x8febbb,M_PLAIN,.31f);h.bar({.331f,.835f,z*.079f},{.331f,.835f,z*.088f},.0273f,16);
        // Spoke reflectors follow each independent wheel.
        for(int i=0;i<2;i++){
          auto &w=k[i?BP_WHEEL_R:BP_WHEEL_F];
          w.st(0xdc903c,M_PLAIN,.24f,.10f);
          w.rbox((i?back:front)+X*(z*.166f),{.012f,.027f,.005f},.005f);
        }
      }
    }

    a.paint();
    for(float z:{-1.f,1.f}){
      vec3 axle=back+Z*(z*.058f);
      a.paint();
      a.pipe({axle,{-.331f,.266f,.052f*z},{-.195f,.274f,.040f*z},bb+Z*(.023f*z)},.011f,.0135f,a.n(12),q?4:1);
      a.pipe({axle,{-.399f,.353f,.052f*z},{-.239f,.485f,.032f*z},collar},.010f,.012f,a.n(12),q?4:1);
      if(q) {
        brass(a);a.bar(axle-Z*.004f,axle+Z*.004f,.020f,12);
        a.dark();a.bar({-.242f,.477f,.032f*z},{-.278f,.452f,.028f*z},.007f,10);
        a.rubber();a.rbox({-.275f,.440f,.027f*z},{.022f,.006f,.006f},.004f,-.765f);
        a.steel();a.bolt({-.244f,.478f,.041f*z},z,.006f);
      }
    }
    a.dark();a.bar({-.237f,.488f,-.034f},{-.237f,.488f,.034f},.007f);
    a.chain(bb,.063f,back,.027f,.047f);
    c.sprocket(bb+Z*.047f,.063f,26,0xcca166);
    k[BP_WHEEL_R].sprocket(back+Z*.047f,.027f,10,0xa6a6a7);
    c.steel();c.bar(bb-Z*.076f,bb+Z*.076f,.016f,16);
    for(float z:{-1.f,1.f}){
      vec3 pin=bb+X*(z*g.crankR)+Z*(.069f*z);
      c.st(0x31343b,M_METAL,.24f,.66f);
      c.m.cyl(bb+Z*(.069f*z),pin,.016f,.011f,c.n(12));
      brass(c);c.bar(pin-Z*(.009f*z),pin+Z*(.019f*z),.013f,10);
      c.steel();c.bolt(bb+Z*(.078f*z),z,.009f);
    }
    if(!q)return;
    ped.dark();ped.bar(-Z*.052f,Z*.052f,.009f);
    for(float z:{-1.f,1.f}){
      ped.st(0xb6783b,M_METAL,.34f,.65f);
      ped.rbox({.041f*z,0,0},{.008f,.009f,.048f},.005f);
      ped.rbox({0,0,.043f*z},{.043f,.008f,.006f},.004f);
      if(q==2)for(int j=-2;j<=2;j++){
        ped.steel();ped.bar({.041f*z,-.012f,.018f*j},{.041f*z,.012f,.018f*j},.002f,6);
      }
    }
  }

  void build() {
    runningGear();
    switch(type){
      case 0: quill(); break;
      case 1: coffin(); break;
      case 2: skip(); break;
      case 3: piston(); break;
    }
  }
};
