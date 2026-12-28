// Included once in HAL, after the actor and metro rigs are available.
namespace ChromeArt {
static Look surgeon(int i){
  const auto &site=sites[i];
  constexpr int cuts[]={CT_PIXIE,CT_TWISTS,CT_BUZZ,CT_SLICK,CT_BOB};
  constexpr unsigned skins[]={0xbe876d,0x71412e,0x965934,0xc28b6d,0x925941};
  Look l;
  l.fem=i==0||i==1||i==4;l.face=0x875930u+151*i;
  l.cut=cuts[i];l.mane=i==2?BD_GOATEE:i==3?BD_STUBBLE:BD_NONE;
  l.age=i==3?.62f:i==2?.29f:.13f;
  l.scale=l.fem?.984f:1.027f;l.bulk=i==2?1.06f:.98f;
  l.hair=rgb(site.hair);l.skin=rgb(skins[i]);l.eyes=site.light;
  l.shoe=rgb(0x161624);l.sole=rgb(0x414759);l.pants=rgb(0x11202d);
  l.topT=3;l.top=rgb(i==1||i==2?0x202c40:0xc2cacc);
  l.top2=rgb(site.shell);l.longS=true;l.open=true;
  l.skinID=RL_NURSE;l.trim=rgb(site.light);l.wear=WR_PATCH;l.style=uint8_t(i*43+4);
  return l;
}

static void surgeryLive(MB &b,int i,const Snap &s,float d){
  const auto &site=sites[i];
  const vec3 o=site.base,p=o+vec3{.095f,.147f,.019f};
  const float time=s.t+i*11.7f;
  const vec3 delta=s.pos-p;
  const float client=smooth(7,2,len(delta))*smooth(.5f,1.3f,delta.z);
  // A technician opens a chart. The stylus and the datapad are driven by
  // separate IK chains. At the counter they glance up from their work.
  Look l=surgeon(i);
  Skel sk=walkSkel(p,PI*.501f,0,0,0,0,false,l,i+116);
  vec3 *j=sk.j;
  const auto led=S(site.light,M_GLOW,.28f,.51f), dark=S(0x192331,M_METAL,.37f,0,.61f),
    steel=S(0x96a6b0,M_METAL,.23f,0,.81f), ivory=S(0xcfdce1,M_METAL,.27f,0,.35f);
  vec3 target=norm(lerpM(vec3{.096f+.09f*sinf(time*1.41f),-.68f,1},
    vec3{clampf(delta.x*.39f,-.7f,.7f),-.093f,1},client));
  j[J_LOOK]=j[J_HEAD]+target*.2f;
  const float flick=sinf(time*1.83f), beat=cosf(time*4.4f);
  vec3 chart=p+vec3{.037f,1.175f+.013f*flick-.042f*client,.336f};
  // Angle the screen toward the operator. Stylus point, cradle and both
  // wrists then follow the tablet rather than drifting across the fingers.
  const auto pad=mTrans(chart)*mQuat(qaxis({1,0,0},.49f+.13f*client));
  vec3 tip=xform(pad,{-.042f+.036f*flick,.017f+.016f*beat,-.011f-.025f*client});
  vec3 grasp{};
  for(int q=0;q<2;q++){
    int h=q?J_HAR:J_HAL;
    vec3 &hand=j[h];
    hand=q ? tip+vec3{-.116f,.083f,-.079f}:xform(pad,{.125f,-.093f,-.019f});
    j[h-1]=ik2(j[h-2],hand,UARM*l.scale,FARM*l.scale,{q?-1.f:1.f,-1.f,-.62f});
    const vec3 fore=norm(hand-j[h-1]);
    vec3 pm=norm(projPlane(q?vec3{.69f,-.84f,0}:vec3{-.21f,.82f,-.64f},fore));
    j[q?J_PMR:J_PML]=hand+pm*(q?.110f:.071f);
    if(q)grasp=hand+(fore*.063f+pm*.025f)*(l.fem?.92f:1.03f);
  }
  drawPerson(b,sk,l,d<17?0:1);
  MB m=b;m.X=pad;
  m.st=dark;m.roundBox({},{.132f,.079f,.009f},.008f);
  m.st=led;m.box({.066f,0,.011f},{.034f,.003f,.002f});
  m.st=steel;m.cyl({.092f,-.069f,-.003f},{.092f,-.079f,.029f},.012f,.011f,9);
  m.st=dark;m.cyl({.057f,-.079f,.029f},{.124f,-.079f,.029f},.011f,.011f,9);
  m.X=mat4();
  vec3 end=grasp+norm(grasp-tip)*.085f;
  m.st=steel;m.cyl(tip,end,.0016f,.005f,7);
  m.st=led;m.cyl(end,end+norm(grasp-tip)*.009f,.0047f,.0046f,7);
  m.st=led;m.ball(tip,{.003f,.003f,.003f},7,4);
  if(d<15){
    // Offset ocular loupe with telescoping bezel and split ring aperture.
    vec3 h=j[J_HEAD]+norm(j[J_NECK]-j[J_CHEST])*HEAD_UP;
    m.X=mTrans(h)*mQuat(qbasis(target,h-j[J_NECK]))*mScale(l.fem?.95f:1.f);
    m.st=dark;m.cyl({.058f,.009f,.077f},{.106f,.009f,.045f},.009f,.012f,9);
    m.cyl({.080f,.009f,.041f},{.108f,.009f,.041f},.029f,.024f,16);
    m.st=steel;m.cyl({.109f,.009f,.041f},{.116f,.009f,.041f},.021f,.020f,16);
    m.st=led;m.cyl({.116f,.009f,.041f},{.117f,.009f,.041f},.016f,.016f,16);
    m.st=dark;m.cyl({.117f,.009f,.041f},{.118f,.009f,.041f},.010f,.010f,16);
  }
  m.X=mTrans(o);
  const float sweep=fmodf(time*.40f,1.f);
  m.st=led;m.box({1.322f+.44f*sweep,1.691f,.671f},{.0018f,.106f,.0018f});
  // Two independently moving joints, short hose loop and a focusing nozzle.
  const vec3 pivot{-.685f,2.255f,.62f},elbow{-.644f+.081f*flick,1.876f+.031f*beat,.55f},
    head{-.94f+.04f*cosf(time*1.21f),1.652f+.11f*flick,.234f+.094f*sinf(.61f*time)};
  auto arm=[&](vec3 a,vec3 z){
    m.st=dark;m.cyl(a,z,.042f,.032f,10);
    m.st=ivory;m.cyl(lerpM(a,z,.17f),lerpM(a,z,.78f),.058f,.047f,12);
    m.st=steel;m.cyl(lerpM(a,z,.65f),lerpM(a,z,.7f),.054f,.054f,12);
    m.st=dark;m.ball(z,{.062f,.059f,.059f},12,7);
    m.st=led;m.cyl(z+vec3{0,0,.049f},z+vec3{0,0,.061f},.028f,.022f,12);
    m.st=steel;m.cyl(z+vec3{0,0,.061f},z+vec3{0,0,.065f},.014f,.014f,8);
  };
  arm(pivot,elbow);arm(elbow,head);
  vec3 last=pivot;
  for(int k=1;k<=8;k++){
    float a=k*.125f,w=sinf(a*PI);
    vec3 next=lerpM(pivot,head,a)+vec3{-.139f,.083f,-.19f}*w;
    m.st=dark;m.cyl(last,next,.009f,.009f,7,false);last=next;
  }
  vec3 nozzle=head+vec3{-.16f,-.075f,0};
  m.st=steel;m.cyl(head,nozzle,.035f,.023f,12);
  m.st=led;m.cyl(nozzle,nozzle+vec3{-.014f,-.007f,0},.021f,.011f,10);
}

static void draw(MB &b,const Snap &s,const View &v){
  for(int i=0;i<count;i++){
    const vec3 delta=sites[i].base-v.eye;
    const float d2=len2(delta);
    if(d2>42*42 || (d2>9&&dot(delta,norm(v.at-v.eye))< -3))continue;
    surgeryLive(b,i,s,sqrtf(d2));
  }
}

#include "chrome/Blades.inc"
} // namespace ChromeArt
