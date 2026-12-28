// The scene light and diversions are mechanical fittings on the light bar.
// Nothing is added to the road, collision world, minimap or police state.
namespace ServiceMast {
static vec3 anchor(int kind){
  // Match RescueRig::Rig::build. Centre of the raised metal bridge.
  return (kind==RescueRig::MED?vec3{1.006f,2.092f,0}:
          kind==RescueRig::FIRE?vec3{2.49f,2.822f,0}:vec3{.302f,2.063f,0})+vec3{0,.109f,0};
}
static const Finish steel=S(0x7d969c,M_METAL,.31f,0,.78f), carbon=S(0x15222e,M_METAL,.41f,0,.49f),
  rubber=S(0x10151c,M_RUBBER,.64f), brass=S(0xc2874d,M_METAL,.35f,0,.65f);
static unsigned tint(int k){
  return k==RescueRig::MED?0x5efce6:k==RescueRig::FIRE?0xff5322:0xffc634;
}
static void draw(MB &b,const VehS &c,int kind,float cycle,float extension,float direction,vec3 aim,vec3 camera){
  vec3 p=c.p+qrot(c.q,anchor(kind));
  float dist=len(p-camera);
  if(dist>82 || extension<=0)return;
  bool fine=dist<27;
  vec3 up=qrot(c.q,{0,1,0}), lateral=qrot(c.q,{0,0,1}), forward=qrot(c.q,{1,0,0});
  mat4 base=b.X;
  b.X=mTrans(p)*mQuat(c.q);
  // Telescoping three-stage hydraulic ram. The plate slides sideways once
  // it clears the roof, with the vanes travelling inside the frame.
  float h=.071f+.73f*smooth(0,.66f,extension);
  float span=smooth(.41f,1,extension);
  b.st=carbon;b.cyl({0,-.045f,0},{0,h*.46f,0},.081f,.066f,10);
  b.st=steel;b.cyl({0,h*.46f,0},{0,h,0},.044f,.042f,10);
  if(fine){
    b.st=brass;b.cyl({0,h*.41f,0},{0,h*.46f,0},.072f,.071f,10);
    b.st=rubber;b.cyl({0,h*.5f,0},{0,h*.8f,0},.052f,.05f,10);
  }
  float half=.106f+.716f*span, high=.057f+.132f*span;
  b.st=carbon;b.roundBox({0,h,0},{.068f,high,half},.045f);
  if(span>.05f) {
    for(float side:{-1.f,1.f}){
      if(fine){
        b.st=steel;b.cyl({0,h-high+.018f,0},{0,h-high+.018f,half*side},.021f,.021f,7);
        b.st=brass;b.cyl({0,h-high+.018f,half*side},{0,h+high-.018f,half*side},.025f,.024f,8);
      }
      b.st=S(tint(kind),M_GLOW,.31f,.65f);
      b.cyl({0,h+high,side*.075f},{0,h+high,side*half*.91f},.011f,.011f,5);
    }
    // A soft travelling wave points to the clear side of the response.
    // The arrows face both traffic directions, never the player camera.
    for(float face:{-1.f,1.f}){
      if(dot(camera-p,forward)*face<-.08f)continue;
      if(fine){b.st=rubber;b.roundBox({face*.066f,h,0},{.009f,high*.83f,half*.96f},.008f);}
      for(int i=0;i<5;i++){
        float k=.5f+.5f*cosf(TAU*(i*.143f-cycle*.84f));
        vec3 tip={face*.083f,h,((i-2)*.288f+.067f)*span*direction};
        b.st=S(0xffaf29,M_GLOW,.29f,(.13f+.86f*k*k)*span);
        for(float s:{-1.f,1.f})
          b.cyl(tip,tip+vec3{0,s*.105f*span,-.113f*span*direction},.022f*span,.021f*span,6);
      }
    }
  }
  // Motorised gimbal, sealed reflector and recessed lenses. The light is
  // aimed at the task, with softer falloff than the headlights.
  vec3 point=p+up*(h+high+.137f);
  b.st=carbon;b.cyl({0,h+high-.03f,0},{0,h+high+.091f,0},.067f,.059f,10);
  vec3 d=norm(aim-point), pole=fabsf(dot(d,up))>.965f?lateral:up;
  b.X=mTrans(point)*mQuat(qbasis(d,pole));
  b.st=carbon;b.cyl({-.105f,0,0},{.065f,0,0},.081f,.106f,12);
  if(fine){
    b.st=steel;b.cyl({.065f,0,0},{.092f,0,0},.108f,.102f,14);
    b.st=rubber;b.cyl({.092f,0,0},{.098f,0,0},.094f,.093f,14);
    for(int i=0;i<3;i++){
      float x=-.09f+.031f*i;
      b.st=steel;b.cyl({x,0,0},{x+.011f,0,0},.096f,.097f,10);
    }
  }
  b.st=S(0xe1f8ff,M_GLOW,.18f,.12f+.85f*span);
  b.cyl({.061f,0,0},{.104f,0,0},.08f,.082f,12);
  b.X=base;
  if(span>.01f && dist<46){
    vec3 beam=kind==RescueRig::MED?vec3{.61f,.94f,1}:kind==RescueRig::FIRE?vec3{1,.89f,.76f}:vec3{1,.79f,.50f};
    float reach=clampf(len(point-aim),3,18);
    auto &l=R.light(point+d*.15f,beam*(span*(2.3f+reach*.49f)),reach*2.35f,d,clampf(.78f+.018f*reach,.81f,.964f));
    l.air=.59f;
  }
}

// High-visibility arm bands with an illuminated service code. Sample the
// worker's actual pose so the patches follow a bent arm or kneeling medic.
static void bands(MB &b,int kind,const Skel &body,vec3 camera){
  if(len2(body.j[J_CHEST]-camera)>25*25)return;
  for(int joint:{J_SHL,J_SHR}){
    vec3 a=body.j[joint],d=body.j[joint+1]-a;
    auto band=[&](float start,float end,float radius,Finish mat){
      b.st=mat;b.cyl(a+d*start,a+d*end,radius,radius*.98f,12);
    };
    float r=clampf(len(d)*.298f,.073f,.091f);
    band(.414f,.765f,r,carbon);
    band(.453f,.495f,r+.002f,steel);
    band(.545f,.634f,r+.003f,S(tint(kind),M_GLOW,.31f,.54f));
    band(.68f,.716f,r+.002f,steel);
  }
}
} // namespace ServiceMast
