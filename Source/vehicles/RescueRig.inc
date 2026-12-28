// Emergency conversions belong to three Motor Pool chassis. A dedicated paint per
// chassis travels through the existing damage, garage and replay records. Lighting
// the emergency strobes is independent of the audio siren, e.g. while parked.
namespace RescueRig {
enum Kind { MED, FIRE, TOW, N };
static constexpr int kinds[N] = {VK_TILLER, VK_CISTERN, VK_MANTICORE};
static constexpr unsigned coatings[N] = {0xdaece6,0xc84512,0xffb020};
static constexpr int BEACON = 1 << 9;
static int unit(int kind, vec3 col) {
  for (int i=0;i<N;++i) if (kind==kinds[i] && len(col-rgb(coatings[i]))<.005f) return i;
  return -1;
}

struct Rig {
  GpuMesh frame, flash[2];
  vec3 bar, lamp[2];
  // Continuous reflective lettering. These metal nameplates cover the original
  // freight badge and are offset from the old sheet metal, even on the near LOD.
  static void sign(MB &b, float side, vec3 anchor, const char *name, float height) {
    const vec3 h{side * height,0,0}, v{0,height,0};
    vec3 base=anchor-h*(strlen(name)*.455f-.115f)-v*.5f;
    auto stroke=[&](float x,float y,float end,float top){
      vec3 p=base+h*x+v*y,q=base+h*end+v*top,dir=norm(q-p);
      vec3 r=cross(dir,{0,0,side})*(.087f*height);
      p-=dir*(height*.078f);q+=dir*(height*.078f);
      b.quad(p+r,q+r,q-r,p-r);
    };
    for(;*name;name++,base+=h*.91f){
      auto left=[&](){stroke(0,0,0,1);};
      auto right=[&](){stroke(.62f,0,.62f,1);};
      auto roof=[&](){stroke(0,1,.62f,1);};
      auto deck=[&](){stroke(0,0,.62f,0);};
      auto belt=[&](){stroke(0,.5f,.5f,.5f);};
      switch(*name) {
        case 'M':left();right();stroke(0,1,.31f,.56f);stroke(.31f,.56f,.62f,1);break;
        case 'E':left();roof();belt();deck();break;
        case 'D':left();stroke(0,1,.43f,1);stroke(0,0,.43f,0);stroke(.43f,1,.62f,.81f);
                 stroke(.62f,.81f,.62f,.19f);stroke(.62f,.19f,.43f,0);break;
        case 'F':left();roof();belt();break;
        case 'I':roof();deck();stroke(.31f,0,.31f,1);break;
        case 'R':left();roof();belt();stroke(.62f,1,.62f,.5f);stroke(.29f,.5f,.62f,0);break;
        case 'T':roof();stroke(.31f,0,.31f,1);break;
        case 'O':left();right();deck();roof();break;
        case 'W':left();right();stroke(0,0,.31f,.43f);stroke(.31f,.43f,.62f,0);break;
      }
    }
  }
  void build(int k) {
    Mesh shell, strobe[2];
    MB b(&shell);
    const Finish liner=S(0x0c1820,M_METAL,.46f,0,.48f),gun=S(0x253342,M_METAL,.39f,0,.63f),
      alloy=S(0xa6b8bf,M_METAL,.26f,0,.82f),amber=S(0xed861c,M_METAL,.33f,0,.32f),
      vermilion=S(0xd73213,M_METAL,.28f,0,.48f),mint=S(0x18ddd5,M_GLOW,.31f,.42f),
      white=S(0xe4f6ed,M_GLOW,.35f,.25f),gold=S(0xffc42c,M_GLOW,.31f,.37f);
    const bool engine=k==FIRE, ambulance=k==MED;
    bar=engine?vec3{2.49f,2.822f,0}:ambulance?vec3{1.006f,2.092f,0}:vec3{.302f,2.063f,0};
    float span=engine?.872f:.679f;
    b.st=liner; b.roundBox(bar,{.144f,.058f,span},.041f);
    for(int j=0;j<2;j++){
      float side=j?1.f:-1.f;
      unsigned lens=engine?(j?0xffdcad:0xff2e0c):ambulance?(j?0xe4fbff:0x00d8ff):(j?0xffd645:0xff7c0e);
      lamp[j]=rgb(lens);
      MB live(&strobe[j]);
      live.st=S(lens,M_GLOW,.18f,.95f);
      b.st=gun; b.roundBox(bar+vec3{0,-.116f,side*.466f},{.104f,.105f,.068f},.023f);
      for(int n=0;n<4;n++){
        vec3 p=bar+vec3{0,.052f,side*(.06f+span*.23f*(n+.5f))};
        b.st=S(lens,M_METAL,.26f,0,.42f); b.roundBox(p,{.135f,.055f,span*.108f},.018f);
        live.roundBox(p,{.139f,.059f,span*.111f},.021f);
      }
      if(j==0){b.st=alloy;b.roundBox(bar+vec3{0,.072f,0},{.137f,.042f,.052f},.019f);}
      if(ambulance){
        // Insulated pod, two ECG stripes, a turquoise service cross and
        // four raised gills over the refrigeration unit.
        b.st=gun;b.roundBox({-.86f,1.42f,side*.796f},{.864f,.497f,.022f},.021f);
        b.st=liner;b.roundBox({-.86f,1.516f,side*.818f},{.831f,.346f,.015f},.014f);
        b.st=mint;
        b.roundBox({-.86f,1.058f,side*.819f},{.858f,.066f,.011f},.009f);
        b.box({-.86f,1.194f,side*.835f},{.825f,.013f,.004f});
        const float x=-.86f-.492f*side;
        b.roundBox({x,1.538f,side*.844f},{.212f,.064f,.014f},.011f);
        for(float d:{1.f,-1.f})b.roundBox({x,1.538f+d*.137f,side*.844f},{.064f,.074f,.014f},.01f);
        b.st=white; sign(b,side,{-.86f+side*.297f,1.54f,side*.838f},"MED",.303f);
        for(float e:{-1.6f,-.12f}){
          b.st=alloy;b.cyl({e,2.015f,side*.461f},{e,2.168f,side*.461f},.038f,.032f,10);
        }
        live.roundBox({-1.908f,1.97f,side*.637f},{.062f,.055f,.08f},.021f);
        live.roundBox({-.86f,1.88f,side*.824f},{.294f,.023f,.011f},.009f);
      }else if(engine){
        // Foam line, equipment shutters and overhead extension ladders.
        b.st=vermilion;b.roundBox({-1.801f,2.206f,.861f*side},{1.039f,.304f,.051f},.043f);
        b.st=white;sign(b,side,{-1.801f,2.202f,.919f*side},"FIRE",.431f);
        b.st=liner;b.roundBox({-1.246f,1.54f,side*.89f},{2.244f,.179f,.167f},.051f);
        for(int p=0;p<4;p++){
          float x=-2.911f+p*1.109f;
          b.st=gun;b.roundBox({x,1.54f,side*1.062f},{.526f,.156f,.026f},.019f);
          b.st=alloy;for(int z=-2;z<=2;z++)b.box({x,1.543f+z*.051f,side*1.09f},{.512f,.017f,.006f});
          b.st=amber;b.roundBox({x,1.525f,side*1.108f},{.094f,.027f,.013f},.009f);
        }
        b.st=gold;b.box({-1.246f,1.326f,side*1.079f},{2.209f,.024f,.012f});
        // Live pump outlet matches the field hose attachment on both flanks.
        vec3 valve={-.49f,.815f,side*1.13f},axis={0,0,side};
        b.st=gun;b.cyl(valve-axis*.246f,valve-axis*.052f,.085f,.085f,12);
        b.st=alloy;b.cyl(valve-axis*.055f,valve,.093f,.092f,12);
        b.st=amber;b.cyl(valve-axis*.036f,valve-axis*.014f,.095f,.095f,12);
        b.st=liner;b.cyl(valve,valve+axis*.006f,.049f,.047f,12);
        for(float x:{-3.23f,-.532f,.769f}){
          b.st=gun;b.cyl({x,2.54f,side*.5f},{x,3.027f,side*.694f},.048f,.048f,12);
        }
        b.st=alloy;
        for(float z:{.478f,.924f})b.roundBox({-1.346f,3.03f,side*z},{2.221f,.056f,.032f},.018f);
        for(int n=0;n<17;n++)b.cyl({-3.43f+n*.26f,3.033f,side*.48f},{-3.43f+n*.26f,3.033f,side*.924f},.018f,.018f,9);
        live.roundBox({-3.363f,1.535f,side*1.103f},{.083f,.076f,.019f},.017f);
        live.roundBox({.882f,1.535f,side*1.103f},{.083f,.076f,.019f},.017f);
      }else{
        // Twin hydraulic arms around the Manticore spare, fairlead and winch.
        const vec3 axis{0,0,side};
        vec3 heel{-1.453f,1.147f,side*.491f},end{-2.82f,1.935f,side*.156f};
        b.st=amber;b.cyl(heel,end,.116f,.087f,18);
        b.st=gun;b.cyl(heel+vec3{0,.035f,0},heel+vec3{-.033f,.247f,0},.142f,.154f,16);
        b.cyl({-2.401f,1.135f,side*.628f},{-2.129f,1.514f,side*.531f},.082f,.064f,16);
        b.st=alloy;b.cyl({-2.129f,1.514f,side*.531f},end,.036f,.036f,12);
        b.st=gun;b.cyl(end-axis*.102f,end+axis*.089f,.144f,.144f,22);
        b.st=alloy;b.cyl(end+axis*.09f,end+axis*.119f,.058f,.058f,14);
        b.st=liner;b.roundBox({-1.335f,1.585f,side*1.003f},{.497f,.166f,.046f},.036f);
        b.st=gold;sign(b,side,{-1.335f,1.584f,side*1.055f},"TOW",.198f);
        for(float x:{-1.11f,-1.79f}){
          b.st=gun;b.cyl({x,1.267f,.943f*side},{x,1.584f,1.006f*side},.029f,.029f,10);
        }
        live.roundBox({-1.335f,1.441f,side*1.053f},{.431f,.011f,.007f},.007f);
      }
    }
    if(ambulance){
      b.st=gun;b.roundBox({-.86f,2.151f,0},{.829f,.096f,.554f},.071f);
      b.st=alloy;b.roundBox({-.86f,2.229f,0},{.736f,.039f,.51f},.034f);
      b.st=liner;
      for(int j=0;j<6;j++)b.roundBox({-1.391f+j*.124f,2.27f,0},{.043f,.025f,.43f},.02f);
    }else if(!engine){
      b.st=gun;b.cyl({-2.817f,1.938f,-.181f},{-2.817f,1.938f,.181f},.083f,.083f,18);
      b.st=alloy;for(int j=0;j<8;j++){
        float z=j*.017f-.068f;
        b.cyl({-2.817f,1.938f,z},{-2.817f,1.938f,z+.015f},.102f,.102f,18);
      }
    }
    frame.upload(shell);
    for(int j=0;j<2;j++)flash[j].upload(strobe[j]);
  }
};
static void draw(const VehS &o,const mat4 &X,int row,float distance,float t) {
  if(distance>154 || o.burn>.59f)return;
  int i=unit(o.kind,o.col);
  if(i<0)return;
  static Rig rigs[N];
  Rig &r=rigs[i];
  if(!r.frame.n)r.build(i);
  R.inst(&r.frame,X,{1,1,1,0},row);
  if(!(o.lights & BEACON))return;
  float cycle=fmodf(t*(i==TOW?1.31f:1.75f)+(o.gen&7)*.115f,1.f);
  int s=cycle>.5f;
  if(fmodf(cycle*4,1.f)<.72f){
    R.inst(&r.flash[s],X,{1,1,1,0},row);
    if(distance<88)R.light(o.p+qrot(o.q,r.bar+vec3{0,.12f,s?.49f:-.49f}),r.lamp[s]*(i==TOW?1.4f:3.1f),i==TOW?9.f:14.f);
  }
}
} // namespace RescueRig
