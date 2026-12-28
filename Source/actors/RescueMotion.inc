// Recorded as ordinary NPC poses. The worker's clock (a), body position,
// tool target and posture all interpolate in the existing snapshot. These
// puppets have no pet so their spare tracked point can hold the world target.
namespace RescueMotion {
enum { CLINIC=110, HOSE=111, WINCH=112 };
static bool service(int id){return id>=CLINIC && id<=WINCH;}
static constexpr float duration(int pose) {
  return pose==HOSE?4.1f:pose==WINCH?3.9f:6.25f;
}
static float pressure(float t){
  return smooth(.43f,.69f,t)*smooth(3.83f,3.54f,t);
}
static Skel pose(const NpcS &n,const Look &l,float tm){
  const vec3 U{0,1,0},F=yawDir(n.yaw),R=cross(F,U),P=n.p;
  const bool hose=n.pose==HOSE, hook=n.pose==WINCH;
  const float t=n.a, end=duration(n.pose), remaining=end-t;
  const float set=smooth(0,hose?.38f:.75f,t)*smooth(0,hose?.36f:.66f,remaining);
  const float reach=smooth(.19f,hose?.42f:.91f,t)*smooth(.21f,hose?.42f:.83f,remaining);
  const float stride=smooth(.01f,.51f,t)*smooth(.03f,.45f,remaining);
  const vec3 target=P+(n.pet-P)/std::max(.6f,l.scale);
  BodyIn b=moveBody(P,n.yaw,Move{},l,tm+n.id);
  b.girth=l.bulk;
  auto leg=[&](int side,vec3 foot,vec3 axis,vec3 knee,float tilt){
    vec3 &a=side?b.anR:b.anL, &toe=side?b.toeR:b.toeL;
    vec3 &up=side?b.upR:b.upL, &pole=side?b.kneeR:b.kneeL;
    float w=side?set:stride;
    vec3 d=norm(lerpM(norm(toe-a),axis,w));
    up=U*cosf(w*tilt)+d*sinf(w*tilt);
    vec3 sole=lerpM(a-U*ANKLE,foot,w)+U*(.05f*sinf(w*PI));
    a=sole+up*ANKLE+d*(.13f*(1-cosf(w*tilt)))+U*(.13f*sinf(w*tilt));
    toe=a+(d*cosf(w*tilt)-U*sinf(w*tilt))*.15f;
    pole=norm(lerpM(pole,knee,w));
  };
  if(hose){
    // Left boot forward under the pressure line. Shoulders absorb the start
    // of the jet, hips stay behind them and the trigger stays below the barrel.
    const float sweep=dot(norm(flat(target-P)),R), impulse=pressure(t);
    const float kick=impulse*(.014f+.018f*sinf(9*t)*expf(-2*std::max(0.f,t-.54f)));
    leg(0,P+F*.255f-R*.19f,F-R*.12f,F-R*.13f,0);
    leg(1,P-F*.28f+R*.184f,F+R*.39f,F+R*.33f,0);
    b.pelvis+=(F*(-.052f-kick)+U*(-.115f+.008f*sinf(t*3))+R*(sweep*.12f))*set;
    b.spine=norm(b.spine+(F*(.27f+impulse*.063f)+R*(sweep*.31f))*set);
    b.shR=norm(projPlane(R-F*(.27f+sweep),b.spine));
    vec3 grip=b.pelvis+F*(.306f-kick)+U*(.181f+.031f*sinf(4*t))+R*.087f;
    vec3 dir=norm(target-grip+U*.52f);
    b.look=norm(lerpM(b.look,dir,set));
    reachTo(b,1,grip-R*.01f-U*.058f,R*.7f-U,reach,-R*.101f);
    reachTo(b,0,grip+dir*.196f-R*.094f+U*.036f,-R*.75f-U,reach,U*.102f);
  }else{
    // One-knee stance. The toe stays planted while the rear boot rolls up.
    // The weight transfer and palm targets are solved before the limbs.
    const float upright=hook?0.f:smooth(.57f,1.08f,target.y-P.y);
    const float down=1-upright, kneel=set*down;
    const float fasten=smooth(.86f,1.63f,t)*smooth(3.24f,2.50f,t);
    const float pump=!hook && n.b>0?smooth(1.37f,1.9f,t)*smooth(4.84f,4.37f,t)*down:0;
    const float beat=pump*(.5f+.5f*cosf((t-1.94f)*TAU*1.67f));
    const float lean=hook?.73f+.12f*fasten:.81f+.126f*pump+.048f*beat;
    leg(0,P+F*.162f-R*(.16f+.096f*down),F-R*.57f,F-R*.81f,0);
    leg(1,P-F*(.113f+.429f*down)+R*.122f,F+R*.082f,F+R*.05f,1.27f*down);
    b.pelvis+=U*(set*(-.075f-.376f*down-.023f*beat))+F*(kneel*.061f)+R*(.018f*kneel);
    b.spine=norm(F*sinf(.039f+kneel*lean+set*.13f*upright)+U*cosf(.039f+kneel*lean+set*.13f*upright)
                 +R*(set*.04f*sinf(t*3.1f)));
    b.up=norm(U+F*(.199f*kneel));
    b.shR=norm(projPlane(R+F*(.068f*sinf(t*2.6f)*set),b.spine));
    b.look=norm(lerpM(b.look,norm(target-P+U*(-.91f-.52f*upright)),set));
    if(hook){
      vec3 grip=target-F*(.13f-.101f*fasten)+U*(.12f-.09f*fasten);
      vec3 ratchet=U*(.088f*sinf(10*t)*fasten);
      reachTo(b,0,grip-R*.072f,-R-F*.21f,reach,R*.102f);
      reachTo(b,1,grip+R*.069f+ratchet+U*.039f,R-F*.41f,reach,-R*.101f);
    }else{
      // Diagnostic sweep, palms together, then a second scan. A standing
      // casualty gets a contact check at chest height instead of compressions.
      vec3 aim=target+U*(.088f-.045f*beat)-F*.044f;
      vec3 sw=R*(.097f*sinf(t*3.13f))+U*(.076f+.026f*sinf(t*7.f));
      vec3 left=lerpM(aim-R*.16f+U*.026f,aim-R*.042f,pump);
      vec3 right=lerpM(aim+R*.104f+sw,aim+R*.026f+U*.045f,pump);
      reachTo(b,0,left,-R-F*.48f,reach,-U*.056f);
      reachTo(b,1,right,R-F*.42f,reach,-U*.059f);
    }
  }
  return sized(solveBody(b),P,l.scale);
}
} // namespace RescueMotion
