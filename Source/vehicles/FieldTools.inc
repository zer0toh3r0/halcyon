// The same sampled body used by the skin drives each tool and both ends of a
// flexible line. The line touches down before it takes up load.
namespace FieldTools {
static const Finish metal=S(0x879ea5,M_METAL,.27f,0,.81f), graphite=S(0x1e2b34,M_METAL,.33f,0,.48f),
  rubber=S(0x141820,M_RUBBER,.58f),amber=S(0xec8c19,M_METAL,.32f,0,.44f),
  diode=S(0x55ffe5,M_GLOW,.28f,.61f),tape=S(0xffad39,M_GLOW,.32f,.46f);
static const vec3 U{0,1,0};
static void line(MB &b,vec3 p,vec3 q,float sag,float radius,Finish shell){
  if(len2(q-p)<.013f)return;
  vec3 last=p;
  b.st=shell;
  const float floor=std::min(p.y,q.y)-std::max(.08f,sag*.83f);
  for(int i=1;i<=16;i++){
    float a=i/16.f;
    vec3 n=lerpM(p,q,a);
    n.y=std::max(floor,n.y-sag*4*a*(1-a));
    b.cyl(last,n,radius,radius,8);
    last=n;
  }
}
static void cable(MB &b,vec3 mount,vec3 eye,float slack){
  float sag=clampf(len(eye-mount)*.15f,.087f,1.1f)*slack;
  vec3 d=norm(mount-eye);
  line(b,mount,eye+d*.137f,sag,.016f,S(0xa38858,M_METAL,.37f,0,.76f));
  b.st=graphite;b.cyl(eye,eye+d*.09f,.047f,.036f,10);
  b.st=amber;b.cyl(eye+d*.095f,eye+d*.203f,.038f,.032f,10);
  b.st=metal;
  for(float f:{.108f,.136f,.169f})b.cyl(eye+d*f,eye+d*(f+.01f),.041f,.041f,9);
  b.st=tape;b.cyl(eye+d*.176f,eye+d*.196f,.039f,.034f,9);
  b.st=metal;
  vec3 r=norm(cross(d,U))*.033f;
  b.cyl(eye-r,eye+r,.021f,.021f,12);
}
static void nozzle(MB &b,vec3 mount,vec3 grip,vec3 brace,vec3 aim,const NpcS &n){
  float t=n.pose==RescueMotion::HOSE?n.a:0;
  float force=RescueMotion::pressure(t);
  float hold=smooth(.19f,.42f,t)*smooth(3.89f,3.68f,t);
  vec3 f=yawDir(n.yaw),rest=norm(f-U*.65f);
  vec3 d=norm(lerpM(rest,norm(aim-grip+U*.5f),hold)),q=grip+U*.068f;
  vec3 side=norm(cross(d,U));
  q-=side*.031f;
  vec3 coupling=q-d*.116f;
  // Drop the supply hose to the street, then swing to the outside of the
  // operator's right hip. Slack follows the handler's motion at the valve.
  vec3 elbow=n.p+side*.43f-d*.21f+U*.15f;
  elbow.y=n.p.y+.085f;
  vec3 out=norm(flat(elbow-mount)), drop=mount+out*.56f;
  drop.y=n.p.y+.076f;
  auto jacket=S(0x355e66,M_RUBBER,.62f);
  line(b,mount,drop,.142f,.034f,jacket);
  line(b,drop,elbow,.022f,.034f,jacket);
  vec3 last=elbow;
  for(int i=1;i<=10;i++){
    float a=i*.1f;
    vec3 mid=elbow+U*.61f-d*.12f;
    vec3 pos=lerpM(lerpM(elbow,mid,a),lerpM(mid,coupling,a),a);
    b.st=jacket;b.cyl(last,pos,.034f,.034f,8);last=pos;
  }
  auto turn=[&](float x,float y,float a,float z,Finish f){
    b.st=f;b.cyl(q+d*x,q+d*y,a,z,12);
  };
  turn(-.145f,-.084f,.042f,.044f,metal);
  turn(-.084f,.262f,.041f,.041f,graphite);
  turn(.236f,.301f,.052f,.047f,amber);
  turn(.301f,.356f,.053f,.033f,rubber);
  for(float z:{-.122f,-.079f,.241f,.287f})turn(z,z+.012f,.056f,.056f,metal);
  b.st=rubber;b.cyl(q,grip-U*.1f,.024f,.027f,10);
  b.st=metal;b.cyl(q+d*.202f,lerpM(q+d*.202f-side*.08f,brace,hold),.022f,.024f,10);
  b.st=amber;
  for(int h:{-1,1}){
    vec3 bar=q+side*(.053f*h)+d*.069f;
    b.cyl(bar,bar+U*.116f-d*(.079f*force),.009f,.009f,7);
  }
  vec3 clamp=q+U*.116f+d*(.069f-.079f*force);
  b.cyl(clamp-side*.053f,clamp+side*.053f,.014f,.014f,8);
  vec3 lead=q+d*.355f;
  if(force<=0 || !W.clear(lead,aim))return;
  // Solve the ballistic arc back from the target. During valve ramp-up
  // the front of the stream moves down this same arc toward the hot spot.
  vec3 delta=aim-lead;
  float flight=clampf(len(delta)/21.f,.08f,.48f);
  fx.nozzleSpray={lead,delta/flight + U*(4.9f*flight),flight*force};
}
static void kit(MB &b,vec3 p,vec3 f,float open,float t) {
  mat4 old=b.X;
  // Latch faces the paramedic. The hinged monitor unfolds and runs the
  // trace only once the case is on the pavement.
  b.X=mTrans(p)*mQuat(qbasis(f,U));
  b.st=S(0x165461,M_METAL,.32f,0,.42f);
  b.roundBox({},{.153f,.084f,.204f},.036f);
  b.st=rubber;b.roundBox({0,-.045f,0},{.157f,.021f,.207f},.016f);
  b.st=metal;
  for(float z:{-.128f,.128f})b.roundBox({-.153f,.043f,z},{.007f,.021f,.029f},.005f);
  b.st=graphite;
  for(float z:{-.068f,.068f})b.cyl({-.154f,.007f,z},{-.185f,.007f,z},.008f,.008f,8);
  b.cyl({-.185f,.007f,-.076f},{-.185f,.007f,.076f},.011f,.011f,9);
  if(open>.48f){
    b.st=rubber;b.roundBox({0,.086f,0},{.098f,.006f,.169f},.005f);
    for(int i=0;i<4;i++){
      float z=i*.042f-.14f;
      b.st=metal;b.cyl({-.068f,.093f,z},{.071f,.093f,z},.014f,.014f,10);
      b.st=i%2?tape:diode;b.cyl({-.072f,.093f,z},{-.041f,.093f,z},.015f,.015f,10);
    }
    b.st=metal;
    for(float z:{.05f,.121f})b.roundBox({0,.098f,z},{.069f,.011f,.032f},.009f);
    b.st=graphite;
  }
  b.cyl({.116f,.102f,-.18f},{.116f,.102f,.18f},.022f,.022f,10);
  b.X=b.X*mTrans({.116f,.102f,0})*mQuat(qaxis({0,0,1},-open*1.35f));
  b.roundBox({-.123f,0,0},{.135f,.021f,.193f},.016f);
  b.st=diode;
  b.box({-.124f,.023f,0},{.072f,.003f,.021f});
  b.box({-.124f,.024f,0},{.021f,.003f,.074f});
  // A folding grip on the lid keeps the closed case attached to the palm
  // throughout the carry. Fold it flush before swinging the display out.
  float handle=.064f*(1-smooth(0,.37f,open));
  for(float x:{-.082f,.082f}){
    b.st=metal;b.cyl({x,.018f,-.09f},{x,.031f+handle,-.09f},.009f,.009f,10);
  }
  b.st=rubber;b.cyl({-.086f,.031f+handle,-.09f},{.086f,.031f+handle,-.09f},.015f,.015f,12);
  if(open>.12f){
    b.st=S(0x082533,M_METAL,.25f,0,.41f);
    b.roundBox({-.123f,-.021f,0},{.115f,.004f,.161f},.004f);
    b.st=diode;
    b.box({-.196f,-.027f,0},{.005f,.002f,.134f});
    vec3 last;
    for(int i=0;i<=28;++i){
      float a=fmodf(i/28.f+8-t*1.03f,1.f);
      float y=.049f*expf(-820*(a-.55f)*(a-.55f))-.028f*expf(-730*(a-.62f)*(a-.62f));
      vec3 v={-.11f-y,-.029f,.01f*i-.14f};
      if(i)b.cyl(last,v,.003f,.003f,5);
      last=v;
    }
  }
  b.X=old;
}
static void medic(MB &b,const NpcS &n,const Skel &k,vec3 foot,float t){
  vec3 f=yawDir(n.yaw),r=cross(f,U);
  vec3 grip=k.j[J_HAR], elbow=k.j[J_ELR], a=norm(grip-elbow);
  b.st=graphite;b.cyl(grip-a*.163f,grip-a*.044f,.054f,.05f,11);
  b.st=diode;
  for(float x:{.149f,.069f})b.cyl(grip-a*x,grip-a*(x-.013f),.058f,.057f,11);
  float lower=smooth(0,.66f,t)*smooth(6.23f,5.51f,t);
  vec3 carry=grip+r*.090f-U*.197f+f*.024f;
  vec3 p=lerpM(carry,foot+f*.132f+r*.408f+U*.091f,lower);
  kit(b,p,f,smooth(.69f,1.11f,t)*smooth(5.52f,5.13f,t),t);
  if(lower>.91f){
    float scan=.5f+.5f*cosf(t*6);
    R.light(p+U*.18f,{.04f,.59f,.57f},1.42f);
    R.light(grip,{.03f,.42f+scan*.38f,.47f+scan*.4f},.71f);
  }
}
} // namespace FieldTools
