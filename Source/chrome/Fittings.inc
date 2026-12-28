// The installer and the character use one mesh generator. Local coordinates
// stay in metres. Only the actuator travel and the socket frame change.
namespace Chrome {
struct Socket {vec3 anchor,normal,axis;};
static Socket mountAt(const vec3 *j,int part,bool right=true){
  vec3 up=norm(j[J_CHEST]-j[J_PELVIS]);
  vec3 across=norm(projPlane(j[J_SHR]-j[J_SHL],up)),front=norm(cross(up,across));
  if(part==CLOCK){
    vec3 hd=j[J_HEAD]+norm(j[J_NECK]-j[J_CHEST])*HEAD_UP;
    vec3 f=norm(j[J_LOOK]-j[J_HEAD]),u=norm(projPlane(hd-j[J_NECK],f)),n=norm(cross(f,u));
    return {hd-f*.016f+u*.007f+n*.100f,n,f};
  }
  if(part==TENDON){
    int a=right?J_ANR:J_ANL;
    vec3 shin=norm(j[a-1]-j[a]),toe=j[right?J_TOER:J_TOEL]-j[a];
    vec3 foot=projPlane(toe,shin);
    if(len2(foot)<.00025f)foot=projPlane(front,shin);
    vec3 outer=cross(norm(foot),shin)*(right?1.f:-1.f);
    vec3 n=norm(outer+norm(foot)*.58f);
    return {lerpM(j[a],j[a-1],.49f)+n*.083f,n,shin};
  }
  if(part==WEAVE){
    return {j[J_CHEST]+front*.157f-up*.021f,front,across};
  }
  return {j[J_CHEST]-front*.174f-up*.046f,-front,up};
}

struct Fitting {
  int k;
  float t,attach,wake,release,test;
  vec3 anchor,normal,axis;
  bool powered;
  unsigned light,col=stock[k].color;
  vec3 up{0,1,0};
  Finish black=S(0x101822,M_METAL,.33f,0,.61f),alloy=S(0x8fa0a9,M_METAL,.245f,0,.72f),
    steel=S(0xcedfe4,M_METAL,.169f,0,.83f),brass=S(0xe4a769,M_METAL,.236f,0,.72f),
    shell=S(0x344653,M_METAL,.29f,0,.66f),rubber=S(0x202129,M_RUBBER,.64f),
    lamp=S(light,M_GLOW,.31f,1.08f),hot=powered?S(col,M_GLOW,.23f,.25f+1.23f*wake):S(0x263645,M_METAL,.31f,0,.61f),
    whiteLamp=S(0xe6f8ff,M_GLOW,.31f,1.93f);
  #include "chrome/Temple.inc"
  #include "chrome/Greaves.inc"
  #include "chrome/Spine.inc"
  void implant(MB m)const{
    // Local XZ is the implant face. The driver moves along the normal. Its
    // fingers release the cassette before the carriage retracts.
    mat4 frame=mTrans(anchor)*mQuat(qbasis(axis,normal));
    float size=k==CLOCK?.50f:1.f;
    auto rim=[&](float y,float h,float rad,Finish s){
      m.st=s;m.cyl({0,y,0},{0,y+h,0},rad,rad,28);
    };
    m.X=frame;
    if(k==EDGE){
      m.X=frame*mTrans({.065f,-.069f,0});
      ChromeArt::housing(m,test,wake,false,.16f*(1.f-attach));
      mat4 pivot=frame*mTrans({.065f,0,0});
      float slide=smooth(3.21f,3.54f,t);
      if(slide>.01f){
        for(int a=0;a<3;a++)pivot.m[a]*=slide;
        m.X=pivot*mQuat(qaxis({0,0,1},.168f));ChromeArt::steelLeaf(m,.28f,0);
      }
    }else if(k==CLOCK)relay(m,frame);
    else if(k==TENDON)greave(m,frame);
    else if(k==SINK)spine(m,frame);
    // WEAVE is drawn directly on the solved coat by the torso job.
    const float h=.16f*(1-attach)+(k==CLOCK?.002f:k==WEAVE?.001f:.016f);
    if(release<1){
      // A twin-jaw tool on a hinged, telescoping boom, parked off the optical axis.
      float open=smooth(2.27f,2.57f,t);
      vec3 side=k==SINK||k==WEAVE?vec3{0,0,-1}:vec3{-1,0,0};
      vec3 grip=anchor+normal*(h+.074f*size+.105f*release)+up*(.44f*release)+side*(.42f*release);
      m.X=mTrans(grip)*mQuat(qbasis(axis,normal))*mScale(size);
      for(float d:{-1.f,1.f}){
        float x=d*((k==CLOCK?.036f:k==EDGE?.066f:k==WEAVE?.074f:.103f)+open*.046f);
        m.st=steel;m.roundBox({x,-.021f,0},{.007f,.042f,.013f},.004f);
        m.st=brass;m.cyl({x,-.015f,-.017f},{x,-.015f,.017f},.012f,.012f,10);
        m.st=black;m.roundBox({x,-.061f,0},{.0077f,.009f,.016f},.004f);
      }
      m.st=alloy;m.roundBox({0,.013f,0},{.124f,.009f,.01f},.006f);
      rim(-.003f,.026f,.027f,black);rim(.023f,.005f,.028f,lamp);rim(.028f,.018f,.024f,steel);
      rim(.046f,.002f,.021f,black);rim(.048f,.002f,.013f,brass);rim(.05f,.001f,.009f,black);
      m.X=mat4();
      vec3 joint=grip+up*.251f+side*.41f+normal*.04f,root={-.64f,2.86f,.91f};
      for(vec3 end:{root,grip+normal*(.034f*size)}){
        m.st=steel;m.cyl(joint,end,.027f,.014f,14);
        m.st=shell;m.cyl(lerpM(joint,end,.07f),lerpM(joint,end,.62f),.061f,.047f,14);
        m.st=brass;m.cyl(lerpM(joint,end,.62f),lerpM(joint,end,.66f),.049f,.048f,14);
      }
      m.st=black;m.ball(joint,{.084f,.084f,.084f},18,12);
      m.st=lamp;m.ball(grip-normal*.031f,{.006f,.006f,.006f},8,5);
    }
  }
};
// Called by outfitFor before dispatching pose jobs. A fitting owns its own
// socket until release. The other installed parts remain on the patient.
static WearState wardrobe(){
  const uint8_t installing=panel.operating()?1<<panel.row:0;
  const uint8_t parts=rig.owned&~installing;
  return {parts,uint8_t(rig.crash?0:rig.enabled&parts),installing,
          rig.spring,rig.shield,rig.slow,panel.surgery};
}
static void wear(MB m,const Skel &pose,const Look &l,const Outfit &kit){
  const WearState &s=kit.hardware;
  auto part=[&](int k,bool right=true){
    if(!(s.parts&(1<<k)))return;
    const bool lit=s.power&(1<<k);
    const auto at=mountAt(pose.j,k,right);
    if(len2(at.normal)<.9f||len2(at.axis)<.9f)return;
    const float clock=lit?l.lcClock:0;
    float lift=k==TENDON?smooth(0,.27f,s.spring):k==CLOCK&&s.reflex>0?1.f:0.f;
    Fitting fit{k,k==SINK?2+clock:3,1,1,1,lift,
                at.anchor,at.normal,at.axis,lit,stock[k].color};
    if(lit){
      float glow=k==TENDON?.58f+.83f*lift:k==WEAVE?.46f+smooth(0,.43f,s.shield):
                 k==CLOCK?(s.reflex>0?1.35f:.66f):.60f;
      fit.hot=S(stock[k].color,M_GLOW,.23f,glow);
    }
    fit.implant(m);
  };
  if(!kit.only||kit.only==2)part(SINK);
  if((!kit.only||kit.only==5)&&!(kit.cut&GB_HEAD))part(CLOCK);
  if(!kit.only||kit.only==1){
    if(!(kit.cut&GB_LEGL))part(TENDON,false);
    if(!(kit.cut&GB_LEGR))part(TENDON,true);
  }
}
}
