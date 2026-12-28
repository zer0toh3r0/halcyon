// Secondary paint on a continuous pressed upper shell, preserving all the
// existing frame, headliner and glazing materials.
void roofPaint(size_t start,unsigned rgb){
  for(size_t j=start;j<o.body.v.size();j++){
    Vtx &v=o.body.v[j];
    if(v.m[0]!=M_CARPAINT)continue;
    v.m[0]=M_METAL;v.m[1]=MB::b8(.247f);v.m[3]=MB::b8(.496f);
    v.c[0]=rgb>>16;v.c[1]=(rgb>>8)&255;v.c[2]=rgb&255;
  }
}
void mica(){
  const auto &c=sh.d;
  inner=S(0x4f5654,M_PLAIN,.604f);seatF=S(0x785145,M_CLOTH,.77f);
  setHelm(.408f,.303f);o.helmR=.154f;
  bonnet(1.412f,1.08f,.137f);
  flanks(-.463f,.861f,-1.34f,1.336f,.813f,gun,.044f);
  size_t top=o.body.v.size();
  glasshouse({{{0,.086f,0},{2,-.424f,-.5f},0},{{2,-.502f,-.586f},{1,.27f,0},-1}},.811f,.899f,trim,ink,false);
  roofPaint(top,0x243139);
  fascia(o.body,false,0,sh.uOf(1.336f),c.yF+.005f,{{.421f,.804f,.519f,.772f}},paint);
  headlamp(.421f,.804f,.519f,.772f,.074f,{{.55f,.644f,.091f}},.707f,.804f,gun);
  surround(o.body,false,.421f,.804f,.519f,.772f,.016f,ink,.011f);
  hvBand(o.body,HF_NOSE,ink,0,.406f,.597f,.728f,.007f);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.163f,.418f,.686f,.707f,.018f);
  hatch(.391f,-1.34f,.532f,.866f,.705f,.801f,.604f,ink);
  seats({s.seat},0);shelf(-.37f,.846f,.573f);
  cockpit(.982f,-.351f,.968f,.611f,inner,.311f,false);
  mirrors(.711f,1.043f,ink,{.057f,.065f,.083f});
  underside(.181f,1.32f,-1.33f,.549f);
  noExhaust(1.137f,1.346f,.734f,.201f);
  bumper(false,c.y0,c.yF,0,0,0,paint,.022f);
  bumper(true,c.y0,c.yR,0,0,0,gun);
  for(bool aft:{true,false})bumperStrip(aft,.226f,.028f,.018f,cast);
  plates(.345f,.361f,VP_BUMP_R,.036f,.041f);
  both(o.body,[&](Pen &k){
    coachArch(k,false);coachArch(k,true);
    hvBead(k,HF_NOSE,gun,.302f,.701f,.271f,.386f,.034f,.021f,.029f,.026f);
    if(hi)hvBead(k,HF_NOSE,mint,.352f,.676f,.327f,.348f,.059f,.002f,.006f,.009f);
  });
  // Magnetic charge coupling set into the centre of the mask.
  Pen k(&o.body);
  vec3 port=F(0,.655f,-.022f);
  k.m.st=ink;k.turn(port,{1,0,0},{{.107f,-.033f},{.104f,.011f},{.084f,.018f},{.001f,.02f}},n(36));
  k.m.st=steel;k.turn(port,{1,0,0},{{.088f,.017f},{.083f,.028f},{.063f,.03f},{.001f,.03f}},n(36));
  k.m.st=gun;k.turn(port,{1,0,0},{{.06f,.031f},{.056f,.036f},{.001f,.037f}},n(34));
  if(!hi)return;
  k.m.st=mint;
  for(int j=-1;j<=1;j++)k.m.roundBox(port+vec3{.04f,j*.021f,0},{.002f,.004f,.029f-fabsf(float(j))*.004f},.002f);
  signDoors(.472f,.786f,.237f);
  pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
    hvBead(k,HF_SIDE,cast,-.435f,.705f,.331f,.441f,.007f,.015f,.033f,.072f);
    for(int j=0;j<3;j++)hvBead(k,HF_SIDE,ink,-.384f+j*.059f,-.35f+j*.059f,.351f,.417f,.024f,.005f,.012f,.04f);
  });
  antenna(sh.roof(.78f,0),.141f,{-.53f,1,0});
}
void expeditionFrame(bool security){
  auto &c=sh.d;
  const float a=security?1.073f:.994f, b=security?-.051f:.053f, d=security?-1.064f:-.903f;
  seatF=security?S(0x523e32,M_CLOTH,.667f):S(0x975031,M_CLOTH,.766f);
  inner=security?S(0x1e2228,M_PLAIN,.42f):S(0x443832,M_PLAIN,.573f);
  handleF=security?cast:gun;
  if(security&&hi)pane=S(0x141d2a,M_PANE,.047f,0,.377f);
  setHelm(.458f,.31f);
  bonnet(security?2.611f:2.324f,c.A[0].x+.079f,c.bowF*.854f);
  side4(line(a-.028f,a),line(b-.013f,b),line(b-.022f,b-.009f),line(d-.011f,d),
       security?2.39f:2.115f,security?-2.402f:-2.167f,gun);
  size_t top=o.body.v.size();
  glasshouse({{{0,.089f,0},{2,b+.025f,b-.025f},0},{{2,b-.083f,b-.138f},{2,d+.022f,d+.01f},1},
        {{2,d-.108f,d-.099f},{1,security?.347f:.203f,0},-1}},security?.753f:.83f,.901f,gun,trim,false);
  if(!security)roofPaint(top,0xb7af97);
  seats({s.seat,{d+.144f,s.seat.y-.017f,0}},s.half.z-.218f);
  shelf(d-.274f,c.C[0].y-.236f,s.half.z-.157f);
  cockpit(c.A[0].x-.024f,d-.31f,c.A[0].y-.031f,s.half.z-.168f,inner,.451f);
  mirrors(a-.143f,c.A[0].y+.086f,gun,{.064f,.09f,.12f});
  underside(.318f,s.half.x-.281f,-s.half.x+.234f,s.half.z-.212f);
  engineBay(c.A[0].x+.118f,s.half.x-.331f,s.half.z-.241f,.431f,c.A[0].y-.153f,security?8:6,security?0x343b46:0x9b4424);
  exhaust(-s.half.x+.019f,.347f,.526f,.054f,.273f,security);
  bumper(false,c.y0,c.yF,.42f,.335f,.448f,gun,.021f);
  bumper(true,c.y0,c.yR,0,0,0,gun,.023f);
  for(bool aft:{true,false})bumperStrip(aft,.477f,.047f,.039f,cast);
  plates(.547f,.531f,VP_BUMP_R,.071f,.066f);
  for(bool rear:{false,true})hvArch(rear,security?.064f:.052f,.03f,security);
  signDoors(a-.281f,c.A[0].y-.174f,.298f);
  if(hi)both(o.body,[&](Pen &k){
    float z=s.half.z-.012f;
    k.m.st=gun;k.m.roundBox({(a+d)*.5f,.363f,z},{(a-d)*.486f,.042f,.109f},.036f);
    k.m.st=cast;
    for(int j=0;j<22;j++)k.m.box({lerpM(d+.103f,a-.103f,j/21.f),.406f,z},{.017f,.004f,.067f});
  });
}
void bastion(){
  auto &c=sh.d;
  expeditionFrame(true);
  fascia(o.body,false,0,sh.uOf(2.39f),c.yF+.005f,{{0,.511f,.721f,1.041f},{.549f,1.115f,.844f,1.036f}},paint);
  grille(0,.511f,.721f,1.041f,2,18,cast,.082f);
  surround(o.body,false,0,.511f,.721f,1.041f,.018f,gun,.011f);
  headlamp(.549f,1.115f,.844f,1.036f,.067f,{{.641f,.927f,.065f},{.775f,.927f,.062f},{.918f,.927f,.064f}},1.016f,1.115f,gun);
  surround(o.body,false,.549f,1.115f,.844f,1.036f,.013f,gun);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.551f,1.057f,1.058f,1.079f,.013f);
  hatch(.553f,-2.402f,.769f,1.093f,1.067f,1.043f,.841f,gun);
  // Overlapping ceramic shutters follow each moving door individually.
  auto armor=[&](int left,int right,float a,float b){
    pair(o.part[left],o.part[right],[&](Pen &k){
      hvBead(k,HF_SIDE,gun,a,b,.495f,.933f,.009f,.034f,.052f,.028f);
      hvBead(k,HF_SIDE,cast,a+.061f,b-.043f,.759f,.886f,.046f,.008f,.023f,.015f);
      hvBead(k,HF_SIDE,ink,a+.044f,b-.042f,.602f,.649f,.045f,.004f,.012f,.011f);
      if(hi)for(float x:{a+.074f,b-.051f}){
        vec3 p=sh.side(x,.545f,.036f);
        k.m.st=steel;k.m.cyl(p,p+vec3{0,0,.016f},.014f,.013f,6);
      }
    });
  };
  armor(VP_DOOR_FL,VP_DOOR_FR,-.033f,1.008f);
  armor(VP_DOOR_RL,VP_DOOR_RR,-1.042f,-.115f);
  both(o.body,[&](Pen &k){
    hvFrame(k,gun,0,.986f,.816f,.958f,.049f,.026f);
    hvFrame(k,cast,.121f,.914f,.838f,.857f,.052f,.051f);
    // Ballistic vents over rear-quarter glazing.
    for(int j=0;j<3;j++){
      k.m.st=gun;
      k.grid(lin(0,1,n(18)),{0,1},[&](float x,float t){
        float h=.172f+j*.194f+.101f*t;
        vec3 p=sh.G(lerpM(sh.sX(-1.14f,-1.12f,h),sh.sC(.259f,h),x),h);
        p.z+=.059f-.041f*t;return p;
      },15,nullptr,.021f);
    }
    vec3 p=sh.roof(.29f,.776f);
    k.m.st=gun;k.m.roundBox(p+vec3{0,.028f,0},{.286f,.055f,.128f},.041f);
    k.m.st=hvAmber;k.m.roundBox(p+vec3{.283f,.034f,0},{.009f,.018f,.094f},.008f);
  });
  if(hi)for(float z:{-.741f,.741f})antenna(sh.roof(.781f,z),.267f,{-.21f,1,0});
}
void wayfarer(){
  auto &c=sh.d;
  expeditionFrame(false);
  fascia(o.body,false,0,sh.uOf(2.115f),c.yF+.005f,{{0,.417f,.704f,.936f},{.463f,1.019f,.701f,.941f}},paint);
  grille(0,.417f,.704f,.936f,1,10,cast,.062f);
  surround(o.body,false,0,.417f,.704f,.936f,.014f,gun);
  headlamp(.463f,1.019f,.701f,.941f,.074f,{{.592f,.818f,.097f},{.791f,.818f,.087f}},.911f,1.019f,gun);
  surround(o.body,false,.463f,1.019f,.701f,.941f,.017f,cast);
  hatch(.577f,-2.167f,.711f,1.057f,.927f,.978f,.78f,cast);
  // Tubular roof basket, navigation lamps, spare cells and canvas kit roll.
  MB m(&o.body);
  for(float x:{-1.955f,-1.07f,-.166f,.468f}){
    m.st=gun;
    m.cyl({x,1.969f,-.811f},{x,1.969f,.811f},.024f,.024f,n(12));
    for(float z:{-.692f,.692f})m.roundBox({x,1.917f,z},{.069f,.069f,.041f},.024f);
  }
  for(float z:{-.761f,.761f}){
    m.st=cast;
    for(float y:{1.981f,2.104f})m.cyl({-2.013f,y,z},{.527f,y,z},.023f,.023f,n(12));
    for(float x:{-1.941f,-.735f,.451f})m.cyl({x,1.972f,z},{x,2.112f,z},.021f,.021f,n(10));
    for(int j=0;j<2;j++){
      float t=z*(j?.267f:.698f);
      m.st=gun;m.cyl({.373f,2.062f,t},{.597f,2.062f,t},.129f,.115f,n(22));
      m.st=steel;m.cyl({.597f,2.062f,t},{.608f,2.062f,t},.097f,.096f,n(19));
      if(hi){
        MB light(&o.lit[z>0?LT_HEAD_R:LT_HEAD_L]);light.st=S(0xffcd7e,M_GLOW,.16f,.291f);
        light.cyl({.608f,2.062f,t},{.614f,2.062f,t},.088f,.086f,19);
      }
    }
  }
  m.st=S(0x655643,M_CLOTH,.739f);
  m.roundBox({-.693f,2.098f,0},{.596f,.117f,.613f},.09f);
  for(float x:{-1.009f,-.343f}){
    m.st=tyre;m.roundBox({x,2.099f,0},{.036f,.124f,.624f},.031f);
  }
  for(float z:{-.443f,0.f,.443f})cell(m,{-1.693f,1.968f,z},.246f,.152f,cast);
  if(hi){
    m.st=gun;
    for(float z:{.333f,.628f})m.cyl({-2.423f,.674f,z},{-2.423f,1.916f,z},.021f,.021f,10);
    m.st=cast;
    for(int j=0;j<6;j++)m.cyl({-2.423f,.706f+j*.223f,.33f},{-2.423f,.706f+j*.223f,.628f},.016f,.016f,10);
    antenna({-1.95f,2.104f,-.761f},.451f,{-.124f,1,0});
  }
}

void requiem(){
  auto &c=sh.d;
  inner=S(0x482b28,M_WOOD,.378f);handleF=brass;
  seatF=S(0x561f2c,M_CLOTH,.67f);
  setHelm(.445f,.308f);bonnet(2.714f,1.228f,.119f);
  flanks(-.225f,.999f,-2.548f,2.472f,.871f,gun);
  size_t top=o.body.v.size();
  glasshouse({{{0,.062f,0},{2,-.192f,-.179f},0},{{2,-.342f,-.346f},{1,.437f,0},-1}},.843f,.926f,brass,ink,false);
  roofPaint(top,0x15141a);
  fascia(o.body,false,0,sh.uOf(2.472f),c.yF+.006f,{{0,.396f,.543f,.766f},{.441f,.958f,.586f,.761f}},paint);
  grille(0,.396f,.543f,.766f,2,21,brass,.086f);
  surround(o.body,false,0,.396f,.543f,.766f,.019f,brass,.009f);
  headlamp(.441f,.958f,.586f,.761f,.072f,{{.537f,.668f,.061f},{.671f,.668f,.057f},{.793f,.668f,.052f}},.877f,.958f,gun);
  surround(o.body,false,.441f,.958f,.586f,.761f,.013f,brass);
  hatch(.583f,-2.548f,.598f,.947f,.884f,.893f,.666f,brass);
  seats({s.seat},0);cockpit(1.122f,-.204f,.991f,.77f,inner,.291f);
  shelf(-.276f,.791f,.783f);
  mirrors(.85f,1.077f,ink,{.058f,.061f,.109f});
  underside(.226f,2.555f,-2.62f,.748f);
  engineBay(1.266f,2.493f,.729f,.336f,.897f,8,0x503931);
  exhaust(-2.828f,.225f,.649f,.038f,.216f,true);
  bumper(false,c.y0,c.yF,.416f,.221f,.293f,paint,.011f);
  bumper(true,c.y0,c.yR,0,0,0,paint);
  for(bool aft:{true,false}){
    bumperStrip(aft,.357f,.063f,.021f,gun);
    bumperStrip(aft,.38f,.016f,.028f,brass);
  }
  plates(.403f,.423f,VP_BUMP_R,.05f,.046f);
  signDoors(.645f,.84f,.307f);
  both(o.body,[&](Pen &k){
    coachArch(k,false);coachArch(k,true);
    hvBead(k,HF_SIDE,brass,-2.439f,-.251f,.966f,.983f,.007f,.004f,.007f);
    // Gathered velvet drapes cropped to the actual curve of the long glazing.
    if(!hi)return;
    const Finish velvet=S(0x512436,M_CLOTH,.84f);
    for(float side:{-1.f,1.f}){
      k.m.st=velvet;k.hy=1.28f;
      k.grid(lin(0,1,55),lin(0,1,21),[&](float a,float h){
        float width=.406f-.173f*sinf(h*PI)+.086f*h;
        float u=side>0?1-a*width:a*width;
        vec3 p=sh.G(lerpM(sh.sX(-.342f,-.346f,h),sh.sC(.437f,h),u),h*.84f);
        p.z-=.067f+.022f*sinf(40*a);return p;
      });
    }
    // A landau hinge pinned to the broad rear sail.
    auto hinge=[&](float t){
      float h=.16f+.538f*t;
       vec3 p=sh.G(sh.sC(.064f+.258f*t+.047f*sinf(2*PI*t),h),h);
      p.z+=.021f;return p;
    };
    k.m.st=brass;
    for(int j=0;j<20;j++)k.m.cyl(hinge(j/20.f),hinge((j+1)/20.f),.013f,.013f,8,false);
    for(float t:{0.f,.5f,1.f}){
      vec3 p=hinge(t);k.m.cyl(p-vec3{0,0,.027f},p+vec3{0,0,.013f},.036f,.029f,16);
    }
  });
  if(hi){
    MB m(&o.body);
    m.st=inner;m.roundBox({-1.42f,.963f,0},{.989f,.171f,.371f},.096f);
    m.st=brass;m.roundBox({-1.42f,1.053f,0},{.992f,.014f,.372f},.014f);
    for(float z:{-.466f,.466f}){
      m.st=steel;m.cyl({-2.438f,.814f,z},{-.358f,.814f,z},.023f,.023f,10);
    }
  }
}

void revue(){
  auto &c=sh.d;
  const Finish opal=S(0xee397a,M_GLOW,.22f,.196f),smoke=S(0x171728,M_METAL,.233f,0,.438f),
     textile=S(0x612447,M_CLOTH,.642f);
  inner=smoke;seatF=textile;handleF=steel;
  if(hi)pane=S(0x13182c,M_PANE,.047f,0,.314f);
  setHelm(.37f,.29f);o.helmTilt=.541f;o.helmR=.183f;
  cowl();
  flanks(3.087f,4.213f,-4.216f,4.359f,1.238f,gun,.014f);
  size_t top=o.body.v.size();
  glasshouse({{{0,.079f,0},{2,3.126f,3.137f},0},{{2,3.007f,3.013f},{2,1.76f,1.55f},-1},
      {{2,1.684f,1.471f},{2,.106f,-.103f},-1},{{2,.028f,-.177f},{2,-1.532f,-1.746f},-1},
      {{2,-1.612f,-1.829f},{2,-3.123f,-3.33f},-1},{{2,-3.208f,-3.41f},{1,.264f,0},-1}},
      .84f,.916f,ink,smoke,false);
  roofPaint(top,0x181724);
  fascia(o.body,false,0,sh.uOf(4.359f),c.yF+.006f,{{0,.493f,.844f,1.049f},{.557f,1.297f,.866f,1.122f}},paint);
  grille(0,.493f,.844f,1.049f,0,7,cast,.058f);
  surround(o.body,false,0,.493f,.844f,1.049f,.018f,smoke);
  headlamp(.557f,1.297f,.866f,1.122f,.076f,{{.681f,.994f,.091f},{.889f,.994f,.089f},{1.062f,.994f,.066f}},1.166f,1.297f,gun);
  surround(o.body,false,.557f,1.297f,.866f,1.122f,.018f,smoke);
  hatch(.723f,-4.216f,.857f,1.43f,1.211f,1.337f,.983f,ink);
  seats({s.seat},0);cockpit(4.303f,3.124f,1.383f,1.029f,inner,.784f,false);
  mirrors(4.097f,1.787f,smoke,{.064f,.163f,.109f},true);
  underside(.329f,4.267f,-4.32f,.92f);
  exhaust(-4.608f,.345f,.851f,.061f);
  bumper(false,c.y0,c.yF,.354f,.381f,.474f,smoke,.023f);
  bumper(true,c.y0,c.yR,0,0,0,smoke,.019f);
  for(bool aft:{true,false}){
    bumperStrip(aft,.54f,.087f,.039f,gun);
    bumperStrip(aft,.574f,.019f,.044f,opal);
  }
  plates(.634f,.631f,VP_BUMP_R,.063f,.056f);
  hvArch(true,.064f,.02f,false);
  hvArch(false,.053f,.023f,false);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.063f,1.226f,1.154f,1.182f,.012f,0,0xe8edff);
  hvBand(o.body,HF_SIDE,smoke,-2.231f,2.674f,.391f,.643f,.017f);
  hvBand(o.body,HF_SIDE,opal,-2.224f,2.673f,.54f,.562f,.022f);
  both(o.body,[&](Pen&k){
    hvFrame(k,ink,0,.971f,.807f,.95f,.045f,.058f);
    hvFrame(k,opal,.481f,.961f,.842f,.872f,.054f,.055f);
    hvFrame(k,mint,.134f,.486f,.842f,.872f,.054f,.055f);
    // Sound-wave livery printed directly across both flanks.
    k.m.st=smoke;
    auto ribbon=[&](float x,float a){
      float wave=.106f*sinf(x*1.169f)+.013f*x*x+.126f*smooth(.966f,.167f,fabsf(x-s.axR));
      return sh.side(x,.848f+wave+.361f*a,.011f);
    };
    k.grid(lin(-3.83f,3.035f,n(83)),lin(0,1,n(10)),ribbon);
    for(int j=0;j<2;j++){
      k.m.st=j?opal:mint;
      k.grid(lin(-3.829f,3.036f,n(81)),{0,.052f},[&](float x,float a){return ribbon(x,a+j*.947f)+vec3{0,0,.007f};});
    }
    if(!hi)return;
    for(int j=0;j<28;j++){
      float x=-3.784f+j*.094f;
      float amp=.073f+.333f*fabsf(sinf(1.213f*j)*cosf(.61f*j));
      k.m.st=j%5==1?mint:opal;
      k.grid({x,x+.043f},{.5f-amp,.5f+amp},[&](float x,float a){return ribbon(x,a)+vec3{0,0,.008f};});
    }
  });
  if(!hi)return;
  for(int lr:{-1,1})decal(o.body,sh.uOf(.25f),1.054f,1.309f,.328f,CarSigns::packFreight[2],lr,.186f,{1,1,1},.029f);
  MB m(&o.body);
  m.st=smoke;m.roundBox({-.517f,.801f,0},{3.611f,.137f,1.069f},.112f);
  // Limousine lounge, low light rails and the roof evaporator.
  for(float lr:{-1.f,1.f}){
    for(int j=0;j<7;j++){
      float x=2.541f-j*.937f;
      m.st=textile;m.roundBox({x,1.153f,.731f*lr},{.459f,.147f,.281f},.072f);
      m.roundBox({x,1.414f,.964f*lr},{.456f,.319f,.084f},.074f);
      m.st=opal;m.roundBox({x,1.09f,.452f*lr},{.403f,.011f,.008f},.006f);
    }
    m.st=mint;m.cyl({-3.937f,2.627f,.783f*lr},{3.01f,2.627f,.783f*lr},.015f,.015f,12);
  }
  m.st=smoke;m.roundBox({-1.981f,2.853f,0},{1.223f,.106f,.692f},.101f);
  for(float x:{-2.56f,-1.438f}){
    m.st=cast;m.cyl({x,2.936f,0},{x,2.968f,0},.453f,.448f,38);
    m.st=gun;m.cyl({x,2.967f,0},{x,2.976f,0},.411f,.41f,38);
    m.st=cast;for(int j=0;j<7;j++){
      float z=(j-3)*.103f,h=sqrtf(.414f*.414f-z*z);
      m.box({x,2.978f,z},{h,.007f,.011f});
    }
  }
}