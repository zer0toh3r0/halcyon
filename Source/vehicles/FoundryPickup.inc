// Pickup rear stampings. Arch opening follows the rear axle, while the
// shoulder rolls over into a separate cargo liner and hinged tailgate.
void bedRails(float start,float deck,float top,bool rough){
  const float end=-s.half.x+.043f,w=s.half.z-.032f,mid=(start+end)*.5f,half=(start-end)*.5f;
  float wy=s.wheelR,r=wy+(rough?.072f:.056f);
  chassis(start,deck,rough?gun:paint,rough?.083f:.055f);
  auto shoulderY=[&](float x){
    float u=sat((x-end)/(start-end));
    return top+(rough?.126f:.054f)*u*u-.041f*sinf(PI*u);
  };
  auto base=[&](float x){
    float dx=fabsf(x-s.axR);
    return wy+.013f+sqrtf(std::max(0.f,r*r-dx*dx));
  };
  auto shape=[&](float x,float a){
    float y=lerpM(base(x),shoulderY(x),a);
    float belly=(rough?.051f:.032f)*smooth(r+.27f,.231f,fabsf(x-s.axR));
    float b=belly+.017f*sinf(PI*a)-.04f*smooth(.84f,1,a)-.044f*smooth(.14f,0,a);
    float pinch=.028f*smooth(start-.135f,start,x)+.04f*smooth(end+.161f,end,x);
    return vec3{x,y,w+b-pinch};
  };
  both(o.body,[&](Pen &k){
    auto U=lin(end,start,hi?62:21);
    for(int j=0;j<=n(40);j++)U.push_back(s.axR+r*cosf(j*PI/n(40)));
    std::sort(U.begin(),U.end());
    k.m.st=paint;k.grid(U,lin(0,1,n(18)),shape,15,nullptr,.067f);
    k.m.st=tyre;
    k.grid(U,{0,.17f,.51f,1},[&](float x,float t){
      vec3 p=shape(x,1);p.y+=.014f*sinf(PI*t);p.z-=.121f*t;return p;
    });
    k.in=true;
    k.grid(U,{0,1},[&](float x,float t){
      vec3 p=shape(x,1);p.y=lerpM(deck-.088f,p.y,t);p.z-=.12f;return p;
    });
    k.in=false;
    k.m.st=gun;
    k.grid(U,{.107f,.078f},[&](float x,float down){
      float a=1-down/(shoulderY(x)-base(x));
      return shape(x,a)+vec3{0,0,.008f};
    },15,nullptr,.013f);
    k.m.st=rough?ochre:steel;
    for(float a:{.141f,.817f}){
      float x=lerpM(start,end,a);
      vec3 p=shape(x,1);p.z-=.057f;
      k.m.roundBox(p,{.082f,.024f,.046f},.018f);
    }
    if(hi){
      k.m.st=cast;
      for(float x:{start-.074f,end+.131f}){
        vec3 p=shape(x,.731f);
        k.m.roundBox(p,{.031f,.05f,.012f},.009f);
        k.m.st=hvAmber;k.m.roundBox(p+vec3{0,0,.013f},{.021f,.034f,.006f},.004f);
      }
    }
  });
  MB m(&o.body);
  m.st=tyre;m.roundBox({mid,deck,0},{half-.012f,.026f,w-.111f},.016f);
  m.st=cast;m.roundBox({start-.024f,(top+deck)*.5f,0},{.032f,(top-deck)*.53f,w-.087f},.022f);
  if(hi)for(int j=-5;j<=5;j++){
    m.st=gun;m.roundBox({mid,deck+.031f,j*w*.139f},{half-.073f,.009f,.025f},.007f);
  }
  o.pivot[VP_TRUNK]={end,deck-.059f,0};
  const float y=wy+.258f;
  m.st=gun;m.roundBox({end+.036f,.5f*(y+deck),0},{.042f,.5f*(deck-y),w-.102f},.019f);
  if(hi){
    m.st=cast;
    for(int j=0;j<(rough?5:3);j++)m.roundBox({end-.012f,y+.023f+j*.059f,0},{.012f,.014f,.686f*w},.009f);
  }
  MB gate(&o.part[VP_TRUNK]);
  float high=top-deck;
  gate.st=paint;gate.roundBox({end,(deck+top)*.5f-.023f,0},{.048f,.5f*high+.018f,w-.081f},.044f);
  gate.st=gun;gate.roundBox({end,top-.015f,0},{.051f,.029f,w-.084f},.022f);
  gate.st=ink;gate.roundBox({end-.051f,top-.156f,0},{.014f,.085f,w*.69f},.011f);
  if(hi)flag(gate,mTrans({end-.071f,top-.156f,0})*mQuat(qbasis({0,0,1},{0,1,0})),.563f,.141f,CarSigns::pack[kind-VK_PEBBLE],.036f);
  for(float lr:{-1.f,1.f}){
    gate.st=steel;gate.roundBox({end-.046f,deck-.009f,.618f*w*lr},{.027f,.032f,.097f},.014f);
    m.st=gun;m.roundBox({end+.016f,(deck+top)*.5f-.038f,(w-.044f)*lr},{.061f,.5f*high+.039f,.046f},.028f);
    m.st=hvRed;m.roundBox({end-.049f,(deck+top)*.5f-.022f,(w-.044f)*lr},{.008f,.5f*high-.022f,.036f},.006f);
    if(hi){
      MB light(&o.lit[LT_TAIL]);light.st=S(0xff291c,M_GLOW,.16f,.19f);
      light.roundBox({end-.061f,(deck+top)*.5f-.022f,(w-.044f)*lr},{.005f,.5f*high-.036f,.011f},.004f);
    }
  }
}
// Rounded high-pressure cells in split mounting straps.
void cell(MB &m,vec3 p,float height,float r,Finish enamel){
  float w=height*.5f;
  m.st=enamel;m.cyl(p,p+vec3{0,height,0},r,r,n(23));
  m.ball(p+vec3{0,height,0},{r,r*.418f,r},n(19),n(10));
  m.st=gun;for(float y:{w*.42f,w*1.59f})m.cyl(p+vec3{0,y-.023f,0},p+vec3{0,y+.023f,0},r+.008f,r+.008f,n(18),false);
  m.st=steel;m.cyl(p+vec3{0,height+.019f,0},p+vec3{0,height+.09f,0},r*.412f,r*.417f,n(14));
  if(hi){
    m.st=ochre;m.roundBox(p+vec3{0,height+.094f,0},{r*.562f,.014f,r*.123f},.011f);
  }
}
void dray(){
  auto &c=sh.d;
  inner=gun;seatF=S(0x75462f,M_CLOTH,.643f);handleF=gun;
  setHelm(.447f,.31f);bonnet(2.223f,1.29f,.117f);
  flanks(-.128f,1.048f,-.176f,2.105f,.963f,gun);
  glasshouse({{{0,.083f,0},{1,.103f,0},0}},.829f,.917f,gun,trim);
  seats({s.seat},0);cockpit(1.167f,-.074f,1.094f,.769f,inner,.321f);
  mirrors(.945f,1.21f,cast,{.064f,.081f,.127f});
  engineBay(1.315f,2.069f,.702f,.398f,.958f,4,0x354149);
  fascia(o.body,false,0,sh.uOf(2.105f),c.yF+.006f,{{0,.402f,.622f,.865f},{.443f,.959f,.698f,.859f}},paint);
  grille(0,.402f,.622f,.865f,0,6,gun,.075f);
  surround(o.body,false,0,.402f,.622f,.865f,.015f,cast);
  headlamp(.443f,.959f,.698f,.859f,.061f,{{.526f,.776f,.057f},{.698f,.776f,.059f}},.803f,.959f,gun);
  surround(o.body,false,.443f,.959f,.698f,.859f,.012f,ink);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.461f,.94f,.881f,.897f,.009f);
  bumper(false,c.y0,c.yF,.365f,.274f,.358f,gun,.024f);
  bumperStrip(false,.411f,.056f,.039f,cast);
  o.plate[0]=on(0,.458f,.062f);
  hvArch(false,.046f,.024f,false);
  signDoors(.762f,.951f,.281f);
  bedRails(-.284f,.904f,1.221f,false);
  MB m(&o.body);
  // A fold-down ladder rack and a strapped toolbox.
  for(float lr:{-1.f,1.f}){
    m.st=gun;m.cyl({-.465f,1.218f,.789f*lr},{-.465f,1.776f,.691f*lr},.042f,.042f,n(16));
    m.cyl({-.465f,1.668f,.71f*lr},{-.934f,1.213f,.771f*lr},.023f,.023f,n(12));
  }
  m.st=cast;m.cyl({-.465f,1.758f,-.815f},{-.465f,1.758f,.815f},.036f,.036f,n(16));
  for(float y:{1.312f,1.463f})m.cyl({-.465f,y,-.747f},{-.465f,y,.747f},.018f,.018f,n(10));
  m.st=gun;m.roundBox({-.693f,1.102f,0},{.288f,.167f,.651f},.045f);
  m.st=cast;m.roundBox({-.693f,1.292f,0},{.298f,.044f,.658f},.029f);
  if(hi){
    for(float z:{-.39f,.39f}){
      m.st=ochre;m.roundBox({-.693f,1.331f,z},{.307f,.011f,.027f},.008f);
      m.roundBox({-.989f,1.148f,z},{.011f,.178f,.027f},.008f);
      m.st=steel;m.roundBox({-1.003f,1.181f,z},{.018f,.061f,.034f},.012f);
    }
    antenna(sh.roof(.849f,-.854f),.275f,{-.502f,1,0});
  }
}
void manticore(){
  auto &c=sh.d;
  inner=gun;handleF=cast;seatF=S(0x944c2d,M_CLOTH,.734f);
  setHelm(.469f,.305f);bonnet(2.465f,1.356f,.141f);
  flanks(-.282f,1.108f,-.34f,2.384f,1.131f,gun);
  glasshouse({{{0,.094f,0},{1,.147f,0},0}},.765f,.866f,gun,trim);
  seats({s.seat},0);cockpit(1.23f,-.211f,1.279f,.839f,inner,.511f);
  mirrors(.928f,1.409f,gun,{.083f,.076f,.131f});
  engineBay(1.413f,2.351f,.794f,.422f,1.084f,8,0x98442b);
  fascia(o.body,false,0,sh.uOf(2.384f),c.yF+.006f,{{0,.443f,.764f,.977f},{.497f,1.141f,.803f,.996f}},paint);
  grille(0,.443f,.764f,.977f,3,12,gun,.081f);
  surround(o.body,false,0,.443f,.764f,.977f,.019f,cast);
  headlamp(.497f,1.141f,.803f,.996f,.065f,{{.598f,.895f,.073f},{.761f,.895f,.078f},{.918f,.895f,.071f}},1.021f,1.141f,gun);
  surround(o.body,false,.497f,1.141f,.803f,.996f,.016f,gun);
  bumper(false,c.y0,c.yF,0,0,0,gun,.03f);
  bumperStrip(false,.55f,.071f,.058f,cast);
  o.plate[0]=on(.694f,.574f,.073f);
  hvArch(false,.078f,.044f,true);
  signDoors(.743f,1.159f,.34f);
  bedRails(-.51f,1.141f,1.379f,true);
  MB guard(&o.part[VP_BUMP_F]);
  guard.st=gun;guard.roundBox({2.656f,.578f,0},{.116f,.112f,.35f},.038f);
  guard.st=cast;guard.cyl({2.775f,.578f,-.287f},{2.775f,.578f,.287f},.076f,.076f,n(17));
  guard.st=gun;guard.cyl({2.69f,.962f,-.509f},{2.69f,.962f,.509f},.047f,.047f,n(17));
  for(float z:{-.478f,.478f}){
    guard.cyl({2.735f,.514f,z},{2.69f,.963f,z},.046f,.046f,n(14));
  }
  MB m(&o.body);
  m.st=gun;
  m.cyl({-.443f,2.031f,-.948f},{-.443f,2.031f,.948f},.057f,.057f,n(18));
  for(float lr:{-1.f,1.f}){
    m.st=gun;
    m.cyl({-.628f,1.36f,.924f*lr},{-.443f,2.03f,.886f*lr},.057f,.057f,n(16));
    m.cyl({-.443f,2.031f,.886f*lr},{-2.27f,1.394f,.976f*lr},.057f,.057f,n(16));
    m.cyl({-.438f,2.03f,.884f*lr},{-1.177f,1.16f,-.85f*lr},.031f,.031f,n(12));
    m.st=cast;
    m.cyl({-.444f,.449f,1.044f*lr},{1.125f,.449f,1.044f*lr},.051f,.051f,n(12));
    m.cyl({-.421f,.449f,1.044f*lr},{-.421f,.449f,.766f*lr},.051f,.049f,n(12));
    m.cyl({1.064f,.449f,1.044f*lr},{1.064f,.449f,.771f*lr},.051f,.049f,n(12));
    cell(m,{-.946f,1.161f,.66f*lr},.461f,.137f,S(0x963622,M_METAL,.37f,0,.44f));
    cell(m,{-1.311f,1.161f,.674f*lr},.412f,.144f,cast);
    // Protective row of dust lamps facing forwards.
    for(int j=0;j<3;j++){
      float z=lr*(.135f+j*.269f);
      m.st=gun;m.cyl({-.522f,2.107f,z},{-.327f,2.107f,z},.128f,.117f,n(23));
      m.st=ochre;m.cyl({-.324f,2.107f,z},{-.306f,2.107f,z},.093f,.092f,n(24));
      if(hi){
        MB light(&o.lit[lr>0?LT_HEAD_R:LT_HEAD_L]);
        light.st=S(0xffc475,M_GLOW,.197f,.314f);
        light.cyl({-.306f,2.107f,z},{-.297f,2.107f,z},.087f,.084f,24);
      }
    }
  }
  // Recoverable spare tyre with a pressed five-bolt dish.
  Pen spare(&o.body);vec3 p{-2.041f,1.276f,0};
  spare.m.st=tyre;
  spare.turn(p,{0,1,0},{{.222f,-.106f},{.384f,-.105f},{.431f,-.076f},{.431f,.081f},{.39f,.126f},{.235f,.132f}},hi?46:17);
  spare.m.st=cast;
  spare.turn(p,{0,1,0},{{.233f,.131f},{.222f,.132f},{.208f,.081f},{.156f,.026f},{.069f,.063f},{.001f,.063f}},hi?34:12);
  if(hi){
    m.st=steel;
    for(int j=0;j<5;j++){
      vec3 b=p+vec3{.115f*cosf(j*PI*.4f),.038f,.115f*sinf(j*PI*.4f)};
      m.cyl(b,b+vec3{0,.032f,0},.016f,.015f,6);
    }
    m.st=gun;
    for(int j=0;j<38;j++){
      float t=2*PI*j/38;
      vec3 n{cosf(t),0,sinf(t)},a=p+n*.43f;
      m.cyl(a-vec3{0,.077f,0},a+vec3{0,.067f,0},.019f,.019f,6);
    }
    antenna({-1.701f,1.402f,-.985f},1.117f,{-.119f,1,.04f});
  }
}