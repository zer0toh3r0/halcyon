// Both the pose pass and the accessory pass use the snapshot clock. No live
// actor pointers, RNG, lights or mutable state are touched by render workers.
namespace WalkActs {
static float phase(const NpcS &n,const Snap &s){
  return s.t+(n.id%71)*.279f;
}
struct Guard {
  float hit[2],pulse[2],sway,dip;
  explicit Guard(float t){
    // Double jab, cross, slip, then return to the mitts.
    float p=fmodf(t,3.56f);
    auto strike=[=](float end){return smooth(end-.175f,end,p)*smooth(end+.25f,end+.03f,p);};
    auto impact=[=](float end){return smooth(end-.046f,end,p)*smooth(end+.30f,end+.03f,p);};
    hit[0]=strike(.45f)+strike(.92f)+strike(2.77f);
    hit[1]=strike(1.38f)+strike(3.13f);
    pulse[0]=impact(.45f)+impact(.92f)+impact(2.77f);
    pulse[1]=impact(1.38f)+impact(3.13f);
    dip=smooth(1.63f,2.01f,p)*smooth(2.52f,2.01f,p);
    sway=.047f*sinf(t*5.45f)+.078f*dip;
  }
};
static vec3 sweep(vec3 f,vec3 r,float z,float t){
  float beat=4.64f*t+.59f*sinf(t*1.6f)+(z<0?1.32f:0);
  return f*(.29f+.059f*cosf(beat)) + r*(z*(.367f+.161f*cosf(beat)))
      + vec3{0,.23f*sinf(beat)+.096f*sinf(t*2.7f)-.025f,0};
}
template<class Reach>
static void motion(const NpcS &n,const Snap &s,const Look &l,vec3 *j,vec3 &lk,float w,Reach &&reach){
  vec3 f=yawDir(n.yaw),u{0,1,0},r=cross(f,u);
  float t=phase(n,s),sc=l.scale;
  if(n.hold==HD_CHART) {
    // The left palm is a platform. Trace a meridian with the right fingertip.
    float tap=smooth(-.23f,.94f,sinf(t*2.82f));
    StreetHands::lean(j,f,r,sc,.025f*sinf(t)*w,.12f*w,.018f*w);
    vec3 hand=j[J_CHEST]+(f*.322f-r*.096f-u*(.14f+.026f*sinf(t*2)))*sc;
    reach(0,hand,w,-r-u,u*.079f);
    reach(1,hand+(r*(.31f-.084f*tap)+u*(.235f+.077f*sinf(t*2.48f))-f*.035f)*sc,w,r-u,-r*.081f);
    lk=norm(lerpM(lk,norm(f-r*.135f-u*(.47f+.12f*tap)),w));
  } else if(n.hold==HD_MITTS) {
    Guard a(t);
    float punch=a.hit[0]+a.hit[1],turn=a.hit[1]-a.hit[0];
    StreetHands::lean(j,f,r,sc,a.sway*w,(.10f+.19f*a.dip+.059f*punch)*w,(.085f+.09f*a.dip+.022f*sinf(t*10.4f))*w);
    for(int q=0;q<2;q++){
      const float z=q?1.f:-1.f;
      int sh=q?J_SHR:J_SHL;
      j[sh]+=f*(.084f*turn*z*w*sc);
      vec3 guard=j[J_HEAD]+(f*.194f+r*(z*.13f)-u*.135f)*sc;
      vec3 target=j[sh]+(f*.524f+u*.026f-r*(.061f*z))*sc;
      reach(q,lerpM(guard,target,a.hit[q]),w,r*(.44f*z)-u,norm(u-r*z)*.109f);
    }
    lk=norm(lerpM(lk,f+u*.066f,w));
  } else {
    bool fans=n.hold==HD_FAN;
    float beat=t*(fans?3.29f:2.32f),sway=sinf(beat),step=cosf(beat);
    StreetHands::lean(j,f,r,sc,.078f*sway*w,.073f*w,(.057f+.041f*step*step)*w);
    for(int q=0;q<2;q++){
      float z=q?1.f:-1.f;
      if(fans){
        // Pick up the unweighted foot and place it back on the same spot.
        int h=q?J_HIPR:J_HIPL;
        float lift=smooth(.08f,.96f,-sway*z)*w;
        vec3 move=(u*.126f+f*.092f+r*(.086f*z))*lift*sc;
        j[h+2]+=move;j[q?J_TOER:J_TOEL]+=move;j[q?J_SOR:J_SOL]+=move;
        j[h+1]=ik2(j[h],j[h+2],THIGH*sc,SHIN*sc,f+r*(.25f*z));
      }
      vec3 p=sweep(f,r,z,t);
      if(fans)p=f*(.188f+.099f*step*z)+r*(z*(.31f+.207f*step*step))+u*(.36f*z*sway+.103f);
      reach(q,j[J_CHEST]+p*sc,w,r*(.79f*z)-u*.7f,-r*(.102f*z),fans);
    }
    lk=norm(lerpM(lk,f+r*(.41f*sway)+u*(fans?.088f:.057f*step),w));
  }
}
static void props(MB &b,const NpcS &n,const Look &l,const Skel &k,const Snap &s,bool fine) {
  vec3 f=yawDir(n.yaw),u{0,1,0},r=cross(f,u);
  const vec3 *j=k.j;
  float t=phase(n,s),sc=l.scale,w=smooth(.50f,.89f,n.phone);
  unsigned warm=n.id%3==0?0xffbc47:0xff528c,cold=n.id%3==1?0x87ff9b:0x42ebff;
  auto ring=[&](vec3 c,vec3 a,vec3 d,float rad,float width,float start,float span){
    int steps=fine?24:12;
    vec3 old=c+(a*cosf(start)+d*sinf(start))*rad;
    for(int p=1;p<=steps;p++){
      float h=start+span*p/steps;
      vec3 at=c+(a*cosf(h)+d*sinf(h))*rad;
      b.cyl(old,at,width,width,fine?5:3,false);
      old=at;
    }
  };
  if(n.hold==HD_CHART) {
    vec3 cuff=StreetHands::grip(j,0,l,.027f);
    vec3 centre=cuff+u*((.192f+.016f*sinf(t*2.4f))*sc*w);
    b.st=S(0x142434,M_METAL,.24f,0,.7f);
    b.cyl(cuff-u*.011f,cuff+u*.008f,.061f,.052f,12);
    b.st=S(cold,M_GLOW,.31f,1.42f);
    b.cyl(cuff+u*.009f,cuff+u*.011f,.039f,.038f,12);
    if(w<.03f)return;
    vec3 north=norm(u+r*.305f);
    vec3 east=cross(f,north);
    float radius=.14f*sc*w;
    ring(centre,east,f,radius,.004f,0,TAU);
    for(int i=0;i<(fine?3:1);++i){
      float a=t+i*PI/3;
      ring(centre,north,east*cosf(a)+f*sinf(a),radius,.0031f,0,TAU);
    }
    b.st=S(warm,M_GLOW,.3f,1.65f);
    vec3 track=norm(f+north*.54f);
    ring(centre,east,track,radius*1.31f,.0047f,t*2.f,4.35f);
    vec3 mark=centre+(east*cosf(t*2.f)+track*sinf(t*2.f))*radius*1.31f;
    b.ball(mark,{.017f,.017f,.017f},7,5);
    return;
  }
  for(int q=0;q<2;q++){
    float z=q?1.f:-1.f;
    vec3 h=StreetHands::grip(j,q,l,.028f);
    unsigned color=q?warm:cold;
    if(n.hold==HD_MITTS) {
      Guard a(t);
      float pulse=a.pulse[q];
      vec3 c=n.p+(f*(.727f+.095f*pulse)+r*(z*.13f)+u*(1.343f-.056f*a.dip))*sc;
      vec3 inside=j[q?J_HAR:J_HAL],back=norm(j[q?J_ELR:J_ELL]-inside);
      b.st=S(color,M_GLOW,.31f,1.24f);
      b.cyl(inside+back*.016f,inside+back*.036f,.055f,.054f,10,false);
      if(w<.03f)continue;
      b.st=S(pulse>.45f?0xeaffff:color,M_GLOW,.26f,1.06f+1.26f*pulse);
      ring(c,r,u,(.112f+.045f*pulse)*w,.009f,z*t,5.48f);
      if(fine)ring(c,r,u,.071f*w,.004f,-z*t,4.33f);
      b.ball(c,{.015f,.015f,.015f},6,4);
      continue;
    }
    b.st=S(0x272d43,M_METAL,.25f,0,.78f);
    b.cyl(h-u*.082f,h+u*.064f,.021f,.017f,8);
    b.st=S(color,M_GLOW,.26f,1.45f);
    if(n.hold==HD_FAN) {
      // Folding ribs, two illuminated rails. The trailing edge closes first.
      float angle=.39f+z*.91f*sinf(t*3.29f-.26f);
      float open=(.37f+.54f*smooth(-.88f,.16f,z*sinf(t*3.29f+.77f)))*w;
      vec3 last{},inner{};
      int count=fine?10:6;
      for(int p=0;p<=count;p++){
        float theta=angle+open*(2.f*p/count-1);
        vec3 axis=(r*(z*cosf(theta))+u*sinf(theta))*sc;
        vec3 tip=h+axis*.314f,base=h+axis*.232f;
        b.st=S(0x9ca8c4,M_METAL,.31f,0,.62f);
        b.cyl(h,tip,.0047f,.0033f,4,false);
        b.st=S(color,M_GLOW,.33f,1.61f);
        if(p&&open>.001f){
          b.cyl(last,tip,.012f,.012f,5,false);
          b.cyl(inner,base,.004f,.004f,4,false);
        }
        last=tip;inner=base;
      }
    } else {
      vec3 tip=h+u*.064f;
      b.ball(tip,{.037f,.037f,.037f},fine?9:6,5);
      int count=fine?18:10;
      vec3 start=sweep(f,r,z,t),last=tip;
      for(int p=1;p<=count;p++){
        float a=float(p)/count;
        vec3 point=tip+(sweep(f,r,z,t-.61f*a)-start+r*(z*.27f*a)+f*(.093f*a)-u*(.094f*a*a))*(sc*w);
        b.st=S(color,M_GLOW,.32f,1.84f-1.29f*a);
        if(w>.02f)b.cyl(last,point,.023f-.019f*a,.022f-.019f*a,fine?6:4,false);
        last=point;
      }
    }
  }
}
}
