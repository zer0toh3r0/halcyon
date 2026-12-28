// The crossing of the centreline is the combat event. One curve is evaluated
// in shoulder space, in the viewmodel and at both trunnions. Feet stay
// planted through the follow-through. The third cut rises from the hip.
namespace Razor {
struct Arc {
  float side=0, wind=0, slice=0, through=0, load=0, rise=0;
  bool high=false;
  Arc(const Clip *clip,float t,float hit,float duration){
    if(!clip||clip==&CL_KICK||clip==&CL_BAT)return;
    side=clip==&CL_JAB?-1.f:1.f;
    high=clip==&CL_HOOK;
    float half=high?.133f:.104f;
    float out=smooth(duration*.86f,hit+half*.87f,t);
    float in=smooth(0,hit-half*.56f,t);
    float turn=smooth(hit-half,hit+half,t);
    wind=in*(1-turn)*out;
    through=turn*out;
    slice=4*turn*(1-turn)*out;
    load=in*out;
    rise=high?1.f:-1.f;
  }
  vec3 direction(float arm)const{
    if(side!=arm)return {1,0,0};
    return norm(vec3{1-.19f*load, rise*(.46f*(through-wind)+.12f*slice),
                    side*(.50f*wind-1.11f*through-.32f*slice)});
  }
  BodyIn body(vec3 p,float yaw,const Look &l)const{
    float twist=side*(-.54f*wind+.89f*through+.29f*slice);
    PoseKey key={{0,.024f-.063f*wind+.096f*slice+.046f*through,
      .878f-.045f*slice-(high?.102f:.028f)*wind+(high?.032f:-.058f)*through,
      .052f+.095f*slice,.064f+.081f*slice-.05f*rise*through,-.086f*side*(through-wind),
      .035f+.44f*twist,.06f+twist,
      .18f,0,.151f,0,  -.195f,0,.151f,-.09f-.29f*slice,
      .31f,-.209f,.102f,  .31f,-.209f,.102f,  -.03f}};
    BodyIn b=poseBody(p,yaw,key,l,1);
    const vec3 f=yawDir(yaw),u{0,1,0},r=cross(f,u);
    for(int q=0;q<2;q++){
      const float sign=q?1.f:-1.f;
      vec3 sh=shoulderAt(b,q),away=r*sign;
      vec3 target,elbow;
      if(sign==side){
        target=sh+f*(.31f-.20f*wind+.346f*slice-.064f*through)
          +u*(-.21f+(.15f-.255f*rise)*wind+(.177f+.369f*rise)*through+.069f*slice)
          +away*(.10f+.312f*wind-.53f*through-.051f*slice);
        elbow=away*(.67f+.48f*load)-f*.43f-u*(.95f+.37f*through);
      }else{
        target=sh+f*(.31f-.17f*load)+u*(-.21f-.173f*load)+away*(.1f+.11f*load);
        elbow=away*.91f-f*.95f-u*.5f;
      }
      (q?b.haR:b.haL)=target;
      (q?b.elbR:b.elbL)=elbow;
      (q?b.pmR:b.pmL)=norm(away+u*.36f)*.104f;
    }
    return b;
  }
};
}