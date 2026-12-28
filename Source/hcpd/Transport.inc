// Field reinforcement package only for deployed law vehicles. Mesh vertices
// use the car's local coordinates so the shared dent lattice bends the armor.
namespace WatchFleet {
static void kit(Mesh &mesh,int kind,bool close){
  WatchKit::Bench t(mesh);t.tool(WatchKit::Entry);
  const auto &sp=VEH[kind];
  bool van=kind==VK_VAN,car=kind==VK_POLICE;
  auto dark=S(0x101827,M_METAL,.31f,0,.61f),steel=S(0x495567,M_METAL,.29f,0,.61f),coat=S(0x223653,M_PAINT,.34f);
  float nose=sp.half.x,roof=sp.cy+sp.half.y-(van?.07f:.05f),w=sp.half.z;
  // Tubular front bridge, sprung vertical mounts and pair of recessed strobes.
  for(float z:{-1.f,1.f}){
    float h=car?.745f:van?1.048f:.94f;
    auto tube=[&](std::vector<vec3> path,float radius,Finish f){t.m.st=f;t.m.tube(path,radius,close?12:6);};
    tube({{nose-.19f,.32f,z*.36f},{nose+.037f,.381f,z*.36f},{nose+.075f,h-.07f,z*.36f},{nose+.035f,h,z*.36f},{nose-.185f,h+.01f,z*.36f}},.038f,steel);
    t.block(t.gasket,{nose+.076f,(h+.31f)*.5f,.36f*z},{.028f,(h-.44f)*.5f,.049f},.018f);
    tube({{nose+.052f,h-.063f,z*.354f},{nose+.02f,h-.077f,z*.607f},{nose-.094f,h-.115f,z*.791f},{nose-.26f,h-.145f,z*.842f}},.022f,dark);
    t.block(dark,{nose+.024f,h-.141f,z*.216f},{.053f,.043f,.114f},.016f);
    for(int j=0;j<4;j++)t.block(j==0?t.pearl:t.led,{nose+.078f,h-.14f,z*(.135f+j*.054f)},{.006f,.020f,.020f});
    if(close)for(int j=0;j<3;j++)
      t.rod(t.metal,{nose+.10f,.415f+j*.126f,z*.36f},{nose+.108f,.415f+j*.126f,z*.36f},.008f,0,8);
    if(car)continue;
    // Reinforced rear window louvres and load rails. Keep the driver's view open.
    float hi=van?1.91f:1.64f,lo=van?1.41f:1.204f;
    float x0=van?-2.34f:-2.09f,x1=van?.352f:-.23f;
    float middle=.5f*(x0+x1),half=(x1-x0)*.5f;
    for(int j=0;j<2;j++){
      float x=middle+half*(j?1:-1)*.92f;
      t.block(steel,{x,.5f*(hi+lo),z*(w-.027f)},{.036f,.55f*(hi-lo),.038f});
    }
    for(int j=0;j<5;j++){
      float y=lerpM(lo,hi,j*.25f);
      t.block(j%4==0?steel:dark,{middle,y,z*(w+.006f-.007f*j)},{half,.023f,.038f},.012f);
      if(close)for(float e:{-1.f,1.f}){
        vec3 p={middle+half*.92f*e,y,z*(w+.041f-.007f*j)};
        t.rod(t.metal,p,p+vec3{0,0,.008f*z},.010f,0,6);
      }
    }
    for(float a:{-.88f,.84f})t.block(steel,{a,roof-.008f,z*.574f},{.082f,.094f,.045f});
    tube({{1.01f,roof-.10f,.57f*z},{.88f,roof+.069f,.57f*z},{-1.42f,roof+.069f,.57f*z},{-1.63f,roof-.038f,.57f*z}},.032f,steel);
    float ax=van?1.155f:.91f;
    tube({{-ax,.412f,w*z},{-ax+.14f,.335f,(w+.063f)*z},{ax-.14f,.335f,(w+.063f)*z},{ax,.412f,w*z}},.039f,steel);
    t.block(dark,{.01f,.358f,(w+.012f)*z},{ax-.17f,.019f,.062f});
    if(close)for(int j=0;j<18;j++)t.block(steel,{-.75f+.088f*j,.38f,(w+.033f)*z},{.022f,.003f,.036f});
    for(int j=0;j<3;j++){
      float x=-1.52f+.28f*j;
      t.block(coat,{x,roof+.055f,z*.262f},{.13f,.069f,.16f},.035f);
      t.block(steel,{x,roof+.123f,z*.262f},{.023f,.007f,.155f});
    }
    t.rod(dark,{-1.18f,roof+.098f,z*.51f},{-1.26f,roof+.41f,z*.51f},.014f,.004f);
  }
  t.rod(steel,{nose+.036f,.39f,-.36f},{nose+.036f,.39f,.36f},.027f);
  if(!car){
    float x=van?.35f:0.f;
    t.block(dark,{x,roof+.083f,0},{.153f,.052f,.705f},.046f);
    for(float z:{-1.f,1.f})for(int j=0;j<6;j++){
      float v=.077f+j*.109f;
      t.block(t.lens,{x,roof+.136f,z*v},{.128f,.027f,.051f},.014f);
      t.block(j==5?t.pearl:steel,{x+.123f,roof+.141f,z*v},{.013f,.018f,.036f});
    }
  }
}
static void unit(const VehS &o,const View &v){
  static GpuMesh mesh[3][2];
  float d=len(o.p-v.eye);if(d>135||o.burn>.45f||(o.broken&(1u<<VP_BUMP_F)))return;
  int i=o.kind==VK_POLICE?0:o.kind==VK_SUV?1:2;
  auto &g=mesh[i][d<30];if(!g.n){Mesh geo;kit(geo,o.kind,d<30);g.upload(geo);}
  auto &sp=VEH[o.kind];
  R.inst(&g,mTrans(o.p)*mQuat(o.q),{1,1,1,0},o.dent>=0&&d<90?R.defRow(sp.half,sp.cy,gDents.d[o.dent].d):-1);
}
}