// The performer and the prop pass both sample the snapshot clock. Airborne
// balls have a fixed throwing plane even while the body leans into a catch.
struct StreetShow {
  float t,beat,flight,cycle;
  vec3 plane,forward,right;
  float size;
  StreetShow(float time,const NpcS &n,const Look &l)
    :t(time+n.id*.141f),beat(.361f+(n.id%4)*.009f),flight(2.31f*beat),cycle(3*beat),
     plane(n.p+vec3{0,1.30f*l.scale,0}),forward(yawDir(n.yaw)),
     right(cross(forward,vec3{0,1,0})),size(l.scale){}
  vec3 point(float side,float x,float y)const {
    return plane+(forward*.331f+right*(side*x)+vec3{0,y,0})*size;
  }
  vec3 wrist(float now,float side)const {
    float u=fmodf(now+(side>0?0:beat),2*beat);
    if(u<0)u+=2*beat;
    float between=flight-beat;
    float in=smooth(between,2*beat,u),out=smooth(0,between,u);
    return point(side,.115f+.238f*(out-in),
      -.033f-.132f*(out-in)-.113f*sinf(PI*in)+.05f*sinf(PI*out));
  }
  vec3 centre(vec3 palm)const{return palm+(forward*.058f+vec3{0,.052f,0})*size;}
  vec3 ball(int i)const{
    float u=t-i*beat;
    int count=int(floorf(u/cycle));
    float side=(i+count)%2?-1.f:1.f;
    float phase=u-count*cycle;
    if(phase>=flight)return centre(wrist(t,-side));
    float alpha=phase/flight;
    vec3 a=point(side,.115f,-.033f);
    vec3 b=point(-side,.353f,-.165f);
    return centre(lerpM(a,b,alpha))+vec3{0,4.905f*phase*(flight-phase),0};
  }
};

// Grip space matches the rendered hand. The centre of a held object must
// follow both the forearm and the palm as the wrist turns.
namespace StreetHands {
static vec3 grip(const vec3 *j,int q,const Look &l,float radius) {
  vec3 wrist=j[q?J_HAR:J_HAL],palm=norm(j[q?J_PMR:J_PML]-wrist);
  vec3 along=norm(projPlane(wrist-j[q?J_ELR:J_ELL],palm));
  return wrist+along*(l.fem?.057f:.064f)+palm*radius;
}
static float sip(float time,int id) {
  float t=fmodf(time*.226f+id*.387f,1.f);
  return smooth(0,.15f,t)*smooth(.49f,.31f,t);
}
constexpr float duration=1.38f;
static float offer(float left){
  return smooth(duration,.96f,left)*smooth(.025f,.55f,left);
}
// Shift the weight over planted feet. Rotate the spine around the pelvis
// and carry both shoulders with it so the arm solver keeps its reach.
static void lean(vec3 *j,vec3 f,vec3 r,float sc,float weight,float bend,float dip) {
  vec3 u{0,1,0};
  vec3 step=(r*weight-u*dip)*sc;
  for(int q:{J_PELVIS,J_HIPL,J_HIPR})j[q]+=step;
  for(int h:{J_HIPL,J_HIPR}){
    vec3 ankle=j[h+2];
    j[h+1]=ik2(j[h],ankle,THIGH*sc,SHIN*sc,f+r*(h==J_HIPL?-.16f:.16f));
  }
  quat turn=qaxis(r,-bend);
  for(int q:{J_CHEST,J_NECK,J_HEAD,J_SHL,J_SHR,J_ELL,J_ELR,J_HAL,J_HAR,J_PML,J_PMR})
    j[q]=j[J_PELVIS]+qrot(turn,j[q]+step-j[J_PELVIS]);
}
}

// Pairs trade two short, connected lines. A new locale or weather change
// influences the next conversation, never the reply to an existing one.
struct Overheard {
  const char *ask,*answer;
};
static const Overheard localTalk[]={
  {"See my desk up there?","Which one? They're all still lit."},
  {"Pulse or Velvet?","Whichever lets me in wearing these."},
  {"Did you eat?","Coil still owes me a chilli dog."},
  {"Did the furnace go quiet?","Give it five. Night crew's clocking in."},
  {"Lift's out again.","We'll sleep in the lobby."},
  {"Do those windows ever go dark?","Only when the test works."},
  {"You smell that?","Real soil. Don't tell the landlord."},
  {"Which one's our ship?","The empty one. We missed it."},
  {"Are the locks open?","You swim. I'll time you."},
  {"ID?","Got six. Which year?"},
  {"You left the plant early.","Still hear that whistle, though."},
  {"Tide's coming in.","So's the rent. Keep walking."},
  {"Clockhouse says we're late.","It's been late since the blackout."},
  {"What's for supper?","Whatever we can swap for this cable."}
};
static_assert(std::size(localTalk)==DS_COUNT);
static const Overheard offDuty[]={
  {"Your lenses are flickering.","I can still see the bill."},
  {"Heard from your brother?","He came off shift. Finally."},
  {"Want to take the train?","After the noises down there?"},
  {"Your tab's still open.","And my wallet's still empty."},
  {"You keeping that old motor?","Until one of us gives out."},
  {"Chrome's running hot.","Get the iced coffee. Trust me."},
  {"Hey, you still there?","Sorry. Signal's fine. I'm tired."},
  {"You think we can make last call?","If you pick up the pace."},
  {"How long till payday?","About six hundred credits."},
  {"Your hand's shaking.","Bought the cheap one. I'll be fine."}
};
static const Overheard wetTalk[]={
  {"Nice night for a walk.","You're paying for my new shoes."},
  {"Can that arm get wet?","Let's find out."},
  {"Left your coat on the train?","No. They took the whole train."},
  {"Think it'll clear?","Soon as we get inside."}
};
