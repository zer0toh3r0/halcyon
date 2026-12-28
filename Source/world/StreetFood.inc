  // Two rolling kitchens. A local +z counter at COIL, -z at Drift. A route
  // ends on the customer's side, not inside a collider. The first three
  // addresses are existing fixtures and still build in their original order.
  struct Counter {
    int kind;
    vec3 pos;
    float yaw;
    vec3 face() const { return yawDir(yaw + (kind==PR_HOTDOG ? PI*.5f : -PI*.5f)); }
    vec3 apron() const { return pos + face()*(kind==PR_HOTDOG ? 1.33f : 1.55f); }
    // Positions are measured from the actual counter, not the overhanging
    // awning. Both customer positions leave the payment reader approachable.
    vec3 cook() const {
      return pos + yawDir(yaw)*(kind==PR_HOTDOG ? .03f : .07f)
                 - face()*(kind==PR_HOTDOG ? .91f : 1.13f);
    }
    vec3 queue(float end) const {
      return pos + face()*(kind==PR_HOTDOG ? 1.13f : 1.34f)
                 + yawDir(yaw)*(end*(kind==PR_HOTDOG ? .93f : 1.02f));
    }
  };
  inline static const Counter counters[] = {
    {PR_HOTDOG,{40,CURB,243},0},
    {PR_CART,{-44,CURB,241},PI},
    {PR_CART,{-6,CURB,241},0},
    {PR_CART,{69.8f,CURB,303.12f},0}, {PR_HOTDOG,{154,CURB,322},0},
    {PR_CART,{359,CURB,16},PI}, {PR_HOTDOG,{659,CURB,-224},PI},
    {PR_CART,{829,CURB,-418},PI}, {PR_HOTDOG,{-519,CURB,202},PI},
    {PR_HOTDOG,{1149,CURB,129},0}, {PR_CART,{1149,CURB,-640},PI},
    {PR_CART,{154,CURB,-747},0}, {PR_HOTDOG,{-449,CURB,655},0},
    {PR_CART,{-350,CURB,-325},PI}, {PR_CART,{-1079,CURB,16},PI},
    {PR_HOTDOG,{-1501,CURB,16},0}, {PR_HOTDOG,{1254,CURB,635},PI},
    {PR_CART,{-917,CURB,285},0}, {PR_HOTDOG,{531,CURB,976},PI},
    {PR_CART,{-37,CURB,-100},PI}, {PR_HOTDOG,{-457,CURB,-640},0},
    {PR_CART,{1411,CURB,-852},PI}, {PR_CART,{610,CURB,-640},PI},
    {PR_HOTDOG,{-1509,CURB,222},0}, {PR_CART,{-1509,CURB,-204},PI},
    {PR_HOTDOG,{-594,CURB,405},0}, {PR_CART,{351,CURB,655},PI},
    {PR_HOTDOG,{1006,CURB,531},0}, {PR_HOTDOG,{242,CURB,-325},0},
    {PR_CART,{610,CURB,129},PI}, {PR_HOTDOG,{1316,CURB,-100},0}
  };
  // Each object is instanced, including the stock, taps, decals and tube
  // lights. Only the pool on the pavement and steam are dynamic.
  static void counterCup(MB &m,vec3 p,unsigned c,float h=.145f,vec3 straw={.015f,.094f,0}) {
    vec3 y{0,1,0};
    m.st=S(0xf6e8d0,M_PLAIN,.48f);
    m.cyl(p,p+y*h,.035f,.048f,12);
    m.st=S(c,M_PLAIN,.37f);
    m.cyl(p+y*.024f,p+y*.087f,.039f,.046f,12,false);
    m.st=S(0x152635,M_RUBBER,.53f);
    m.cyl(p+y*h,p+y*(h+.013f),.052f,.05f,12);
    m.st=S(0x9fe0ca,M_PLAIN,.44f);
    m.cyl(p+y*h,p+y*h+straw,.005f,.005f,6);
  }
  static void counterPay(MB &m,vec3 p,float s) {
    const auto dark=S(0x14202b,M_METAL,.31f,0,.61f);
    m.st=dark;
    m.roundBox(p+vec3{0,.023f,0},{.093f,.023f,.087f},.011f);
    m.cyl(p+vec3{0,0,-s*.014f},p+vec3{0,.155f,-s*.014f},.027f,.019f,8);
    m.roundBox(p+vec3{0,.17f,0},{.095f,.106f,.021f},.016f);
    m.st=S(0x14313b,M_GLOW,.31f,.21f);
    m.box(p+vec3{0,.19f,s*.021f},{.079f,.062f,.002f});
    // Contactless mark and an amber status rail on the reader.
    m.st=S(0x65efde,M_GLOW,.33f,.49f);
    for(float r:{.019f,.032f,.045f}){
      auto point=[&](int i){
        return p+vec3{s*(r*cosf(i*.307f)-.025f),.201f+r*sinf(i*.307f),s*.024f};
      };
      for(int i=-3;i<3;i++)m.cyl(point(i),point(i+1),.0025f,.0025f,6,false);
    }
    m.st=S(0xff9834,M_GLOW,.48f,.55f);
    m.box(p+vec3{0,.146f,s*.024f},{.05f,.003f,.001f});
    m.st=S(0x6fffba,M_GLOW,.32f,.92f);
    m.box(p+vec3{0,.097f,s*.021f},{.037f,.006f,.002f});
  }
  void hotdog(float x,float z,float yaw) {
    MB m=mb();
    m.X=mAt({x,CURB,z},yaw);
    const auto enamel=S(0x551b21,M_METAL,.34f,0,.51f),nickel=S(0xa6abad,M_METAL,.26f,0,.84f),
               metal=S(0x22232c,M_METAL,.47f,0,.63f),heat=S(0xff6430,M_GLOW,.31f,.85f);
    m.st=metal;
    m.roundBox({0,.69f,0},{.858f,.34f,.424f},.065f);
    m.st=enamel;
    m.roundBox({0,.74f,0},{.869f,.288f,.436f},.045f);
    m.st=nickel;
    m.roundBox({0,1.04f,0},{.932f,.038f,.497f},.018f);
    for(float a:{-1.f,1.f}){
      for(float q:{-1.f,1.f}){
        m.st=S(0x141619,M_RUBBER,.83f);
        m.cyl({a*.52f,.253f,q*.384f},{a*.52f,.253f,q*.474f},.253f,.253f,20);
        cartWheel(m,{a*.52f,.253f,q*.474f},q);
      }
      m.st=heat;
      m.box({0,.969f,.438f*a},{.808f,.008f,.006f});
      decal(m,{-.755f*a,.499f,.442f*a},{1.51f*a,0,0},{0,.433f,0},tHot,.42f);
      decal(m,{.875f*a,.474f,.25f*a},{0,0,-.50f*a},{0,.5f,0},tMenu,.37f);
      // The pole screws through the side of the counter. Both hands have a
      // clear line to the grate and the vendor is outside the solid.
      m.st=nickel;
      m.cyl({a*.827f,1.065f,0},{a*.827f,2.4f,0},.028f,.023f,10);
      m.st=metal;
      m.cyl({a*.827f,1.07f,0},{a*.827f,1.259f,0},.044f,.039f,10);
      m.cyl({a*.827f,2.33f,0},{a*.827f,2.33f,a*.665f},.016f,.016f,8);
      m.cyl({a*.827f,2.33f,a*.617f},{a*.827f,2.12f,a*.617f},.008f,.008f,6);
      m.st=S(0xff4a21,M_GLOW,.62f,.59f);
      m.ball({a*.827f,2.045f,a*.617f},{.102f,.147f,.102f},14,9);
      for(int j=-3;j<=3;j++){
        m.st=j==0?heat:metal;
        float r=.107f*sqrtf(1.f-j*j*.1f);
        m.cyl({a*.827f,2.04f+j*.044f,a*.617f},{a*.827f,2.05f+j*.044f,a*.617f},r,r,12,false);
      }
    }
    // Rolled fabric awning with a stitched hem, parallel underside strips
    // and a lightly curved translucent sign band.
    auto edge=[](float x,float theta){return vec3{x,2.216f+.356f*cosf(theta),.91f*sinf(theta)};};
    for(int j=0;j<20;j++){
      float a=PI*(j/20.f-.5f),b=a+PI/20;
      m.st=S(j%4==0?0xc33819:0x99231e,M_CLOTH,.65f);
      vec3 p=edge(-1.146f,a),q=edge(-1.146f,b),r=edge(1.146f,b),s=edge(1.146f,a);
      m.quad(p,q,r,s);
      m.st=S(0x411a1c,M_CLOTH,.75f);
      m.quad(s,r,q,p);
      m.st=nickel;
      for(float h:{-1.144f,1.144f})m.cyl(edge(h,a),edge(h,b),.016f,.016f,6,false);
    }
    for(float a:{-1.f,1.f}){
      m.st=metal;
      m.roundBox({0,2.192f,a*.907f},{1.158f,.137f,.027f},.02f);
      m.st=heat;
      m.box({0,2.061f,a*.93f},{1.139f,.008f,.006f});
      decal(m,{-.41f*a,2.092f,.94f*a},{.82f*a,0,0},{0,.222f,0},tHot,.68f);
      m.st=S(0xffd5a4,M_GLOW,.36f,.79f);
      m.cyl({-.83f,2.318f,a*.47f},{.83f,2.318f,a*.47f},.016f,.016f,9);
    }
    m.st=metal;
    m.roundBox({-.119f,1.113f,-.076f},{.364f,.05f,.245f},.022f);
    m.st=heat;
    m.box({-.119f,1.162f,-.076f},{.336f,.004f,.207f});
    m.st=nickel;
    for(int j=0;j<11;j++)m.cyl({-.46f,1.174f,j*.04f-.276f},{.22f,1.174f,j*.04f-.276f},.009f,.009f,6);
    for(int i=0;i<7;i++){
      float x=-.394f+i*.086f;
      vec3 a{x,1.207f,-.208f-(i%3)*.008f},b{x+.022f+.009f*(i%3),1.207f,.048f+(i%2)*.018f};
      auto casing=S(i%2?0x933e23:i%3?0x8b321e:0x69251e,M_PLAIN,.39f);
      m.st=casing;
      for(vec3 end:{a,b})m.ball(end,{.025f,.025f,.025f},10,6);
      vec3 tail=a;
      for(int j=0;j<4;j++){
        vec3 start=lerpM(a,b,.12f+j*.225f+.016f*(i%3)),finish=start+(b-a)*.024f;
        m.st=casing;
        m.cyl(tail,start,.025f,.025f,10,false);
        m.st=S(j==2?0x542414:0x431d11,M_PLAIN,.57f);
        m.cyl(start,finish,.025f,.025f,10,false);
        tail=finish;
      }
      m.st=casing;m.cyl(tail,b,.025f,.025f,10,false);
    }
    for(int i=0;i<3;i++){
      float a=.414f+i*.097f;
      m.st=S(i==0?0xbd3031:i==1?0xf9ae24:0xefe9d4,M_PLAIN,.42f);
      m.cyl({a,1.078f,-.244f},{a,1.25f,-.244f},.041f,.039f,10);
      m.cyl({a,1.25f,-.244f},{a,1.305f,-.244f},.024f,.005f,8);
      m.st=S(0xefe9d4,M_PLAIN,.56f);
      m.cyl({a,1.127f,-.244f},{a,1.186f,-.244f},.042f,.041f,10,false);
      m.st=metal;
      m.cyl({a,1.235f,-.244f},{a,1.25f,-.244f},.043f,.043f,10,false);
      counterCup(m,{a-.105f,1.08f,.245f},0xbc3826);
    }
    counterPay(m,{-.673f,1.078f,.257f},1.f);
    solid(SOL_BOX,{x,0,z},{.93f,0,.49f},yaw,CURB,CURB+1.12f,CURB+1.12f,SF_METAL,true);
    // The short puffs over the grate follow the cook in AC_VEND.
  }
