// Public head and hand hooks for the ambient body kit. Input joint positions
// are post-animation, including the small eye-line correction in drawPerson.
namespace NeonPortrait {
// The junior rig has shorter limbs but the skull grows on its own curve.
// Use the very same scale on the separate rigid instance as on the jaw.
static float headSize(const Look &l) {
  if(l.skinID==SK_JUNIOR && !npcBenchmark(l))return clampf(.62f+.34f*l.scale,.80f,.89f);
  return l.fem?.95f:1.f;
}
static void distant(MB &m,const Look &l,const Design &d) {
  // Very small heads must not stall on face generation. Preserve the crown,
  // hair silhouette, respirator, reflective lenses and gang colours.
  const vec3 skin=l.skin*.84f;
  bool curly=!d.hat && l.hairT==2, hood=d.hat==5, tall=d.hat==8 || d.hat==4;
  bool clip=!d.hat && ((d.crew==0&&d.variant==0) || (d.crew==5&&d.variant==1) || d.job==5);
  bool thick=d.hat==7 || d.hat==9;
  vec3 colour=d.hat?d.hat==9?lerpM(l.top,rgb(0x12141c),.46f):l.hat:l.hair;
  if(!d.hat && d.crew>=0)colour=lerpM(colour,d.accent,.087f);
  vec3 jaw=d.mask?rgb(0x252327):d.aug==2?d.alloy*.60f:l.beard?lerpM(skin,l.hair,.34f):skin;
  vec3 eyes=(d.visor||l.glasses)?rgb(0x191b1f):skin*.93f;
  const float crown=tall?.161f:hood?.17f:curly?.187f:d.hat?.157f:.137f;
  const float width=curly?.112f:hood?.105f:thick?.098f:d.hat?.093f:.082f;
  const float depth=curly?.13f:hood?.131f:d.hat?.118f:.105f;
  const Ring head[]={
    {{.027f,-.104f,0},{.049f,0,0},{0,0,.043f},jaw,M_SKIN},
    {{-.005f,-.046f,0},{d.mask?.111f:.085f,0,0},{0,0,.071f},jaw,M_SKIN},
    {{-.011f,.008f,0},{.102f,0,0},{0,0,.077f},eyes,M_SKIN},
    {{-.015f,.040f,0},{depth*.97f,0,0},{0,0,width},colour},
    {{-.016f,.105f,0},{depth*.94f,0,0},{0,0,width*.96f},colour},
    {{-.020f,crown,0},{depth*.52f,0,0},{0,0,width*.51f},colour}};
  m.st=S(colour,M_CLOTH); m.loft(head,6,7);
  if(d.hat==2 || d.hat==3 || d.hat==4 || d.hat==6 || d.hat==7){
    const float sign=d.hat==2&&l.capBack?-1.f:1.f;
    m.st=S(l.hat*.67f,M_PLAIN);
    m.cyl({.092f*sign,.040f,0},{.092f*sign,.046f,0},.072f,.071f,7);
  } else if(hood || (l.hairT==1 && !d.hat)){
    m.st=S(colour,M_CLOTH);m.cyl({-.067f,-.118f,0},{-.056f,.077f,0},.063f,.091f,6);
  } else if(clip || (!d.hat && l.hairT==4)) {
    m.st=S(clip?lerpM(colour,d.accent,.35f):colour,M_CLOTH);
    if(clip)m.ball({-.016f,.139f,0},{.085f,.044f,.024f},6,3);
    else m.cyl({-.12f,-.116f,0},{-.10f,.067f,0},.020f,.037f,6);
  }
  if(d.visor || d.optics){
    m.st=S(d.accent,M_GLOW,.31f,.066f);
    if(d.visor)m.cyl({.092f,.018f,-.049f},{.092f,.018f,.049f},.005f,.005f,4,false);
    else m.cyl({.087f,.015f,.031f},{.098f,.015f,.031f},.013f,.009f,5);
  }
}
static void head(MB &m,const vec3 *j,const Look &l,const Outfit &kit,const Mood &mood,mat4 *later) {
  const vec3 hd=j[J_HEAD],fw=norm(j[J_LOOK]-hd),hu=norm(projPlane(hd-j[J_NECK],fw));
  const float size=headSize(l);
  const mat4 anchor=frame(fw,hu,cross(fw,hu),hd,size);
  if(kit.lod>=2 || !kit.face){
    const Finish keep=m.st;
    m.X=anchor;
    distant(m,l,Design(l));
    m.X=mat4();m.st=keep;
    return;
  }
  const vec3 nu=norm(j[J_NECK]-j[J_CHEST]),sr=norm(j[J_SHR]-j[J_SHL]),cf=norm(cross(nu,sr));
  const bool loose=kit.loose || len(hd-j[J_NECK])>.40f;
  const float lift=l.skinID==SK_JUNIOR?.140f*size:.140f;
  const mat4 neck=loose?anchor:frame(cf,nu,sr,j[J_NECK]+nu*(lift+HEAD_UP)+cf*.004f,size);
  const bool watchFace=(l.lcRole>=C_WREN&&l.lcRole<C_ROLES)||(l.lcRole==C_DEX&&kit.assignment>0);
  drawBust(m,*kit.face,anchor,neck,mood,int(faceHash(l)&1023),later,true,watchFace);
}

// Skeleton hand landmarks are the shared fit standard for every tool, weapon
// and phone. Local lofts follow the same 14 phalanges, with independent
// bridges across the joints and compliant fingertip pads. Three grip poses
// times three materials and three resolutions fit in one shared static kit.
enum HandFinish { Back,Pad,Nail,Web,Knuckle,Flex,Indicator,Edge,FinishCount };
struct GripKit {
  Mesh shape[3][3][3];
  static Ring section(vec3 p,vec3 a,vec3 b,int material,float tint=1.f) {
    return {p,a,b,slot(material,tint),M_PLAIN,.54f};
  }
  static void make(Mesh &mesh,int grip,int type,int level) {
    MB p(&mesh);
    const bool mech=type==2, glove=type==1, detail=level==2;
    const int seg=detail?10:level?6:4;
    const float swell=glove?1.06f:1.f;
    auto palm=[&](float x,float y,float a,float b,float shade,int tint){
      return section({x,y,0},{0,a*swell,0},{0,0,b*swell},tint,shade);
    };
    const Ring heel[]={palm(-.014f,0,.018f,.025f,.81f,Web),palm(.010f,0,.0187f,.028f,.93f,Back),
       palm(.036f,-.003f,.0199f,.034f,1.f,Back),palm(.068f,-.001f,.0153f,.0395f,1.f,Back),
       palm(.077f,-.001f,.0123f,.039f,1.f,Back),palm(.085f,-.002f,.0091f,.036f,.88f,Pad)};
    p.loft(heel,6,detail?14:level?8:6,true,mech?.60f:.73f);
    const HandSculpt ref(grip);
    const HandSculpt::Bone *bones[5][3]={};
    int used[5]={};
    for(const auto &bone:ref.bone)if(bone.part>0 && bone.part<=5 && used[bone.part-1]<3)
      bones[bone.part-1][used[bone.part-1]++]=&bone;
    auto part=[&](int mat,float shade=1.f){p.st=S(slot(mat,shade));};
    for(int finger=0;finger<5;++finger){
      const bool thumb=finger==4;
      if(!used[finger])continue;
      vec3 f0=bones[finger][0]->a;
      if(!thumb && level) {
        const vec3 a{.021f,.013f,f0.z*.62f}, b=f0+vec3{-.003f,.008f,0};
        part(mech?Flex:Back,.89f);
        p.cyl(a,b,mech?.0025f:.0033f,mech?.0036f:.0046f,seg,false);
        if(detail || mech) {
          part(glove||mech?Knuckle:Back);
          p.ball(f0+vec3{-.005f,.0054f,0},{.011f,.0077f,.0089f},seg,detail?6:4);
        }
      }
      if(thumb) {
        part(Web); p.ball({.034f,-.008f,.025f},{.027f,.014f,.014f},seg,detail?6:3);
        p.cyl({.021f,-.008f,.022f},f0,.015f,.0118f,seg,false);
        p.ball(f0,{.0118f,.0118f,.0118f},seg,detail?5:3);
      }
      Ring rings[24]; int n=0;
      // HandSculpt assigns the first thumb bone to the palm. Only its
      // proximal and distal phalanges extend beyond the thumb pad.
      for(int k=0;k<used[finger];k++){
        const auto &bone=*bones[finger][k];
        vec3 dir=norm(bone.b-bone.a),side=norm(cross(dir,thumb?vec3{0,.92f,.40f}:vec3{0,0,1}));
        vec3 out=cross(dir,side);
        const float ra=bone.ra*swell,rb=bone.rb*swell;
        const int base=mech?Knuckle:Back;
        auto at=[&](float t,float scale,int mat,float shade) {
          const float r=lerpM(ra,rb,sat(t))*scale;
          rings[n++]=section(lerpM(bone.a,bone.b,t),side*r,out*(r*.94f),mat,shade);
        };
        if(k==0) at(-.13f,1.08f,base,.86f);
        if(k>0)at(.0f,1.02f,mech?Flex:base,.92f);
        if(level){
          at(.14f,1.05f,base,.97f);
          if(detail)at(.43f,1.00f,base,1.01f);
        }
        const bool tip=k+1==used[finger];
        at(.79f,tip?1.f:.95f,base,.98f);
        if(tip) {
          at(1.f,.84f,Pad,.97f);
          at(1.16f,.31f,Pad,.96f);
        } else if(level){
          at(.93f,1.01f,mech?Flex:base,.94f);
        }
        if(mech && k>0 && detail) {
          part(Flex);
          p.cyl(bone.a-out*ra,bone.a+out*ra,ra*.69f,ra*.69f,8);
          part(Edge);
          p.cyl(bone.a-out*(ra*1.04f),bone.a+out*(ra*1.04f),ra*.35f,ra*.35f,6);
        }
      }
      p.loft(rings,n,seg,true,mech?.66f:.91f);
      if(detail) {
        const vec3 along=ref.nailD[finger],up=ref.nailN[finger],side=cross(along,up);
        const float w=ref.nailR[finger];
        p.X=frame(along,up,side,ref.nail[finger]-up*.0015f);
        part(Nail);p.ball({-.0005f,0,0},{.008f,.0019f,w*.84f},10,4);
        p.X=mat4();
      }
    }
    if(type && level) {
      // Recessed knuckle shell and service contacts on the back of the hand.
      const Ring dorsal[]={palm(.014f,.015f,.004f,.016f,.8f,Flex),
        palm(.023f,.015f,.006f,.025f,.95f,Knuckle),palm(.050f,.014f,.007f,.031f,1,Knuckle),
        palm(.063f,.014f,.004f,.032f,.87f,Knuckle)};
      p.loft(dorsal,4,seg,true,.59f);
      if(detail)for(int k=0;k<3;k++){
        float x=.029f+k*.009f,w=.010f+.003f*k;
        part(k==0?Indicator:Flex);
        p.cyl({x,.021f,-w},{x,.021f,w},.0016f,.0016f,5);
      }
    }
  }
  GripKit() {
    for(int g=0;g<3;g++)for(int t=0;t<3;t++)for(int l=0;l<3;l++)
      make(shape[g][t][l],g,t,l);
  }
};
static void imprint(MB &m,const Mesh &mesh,const mat4 &anchor,const Finish *materials) {
  const uint32_t first=(uint32_t)m.out->v.size();
  m.out->v.resize(first+mesh.v.size());
  Vtx *out=m.out->v.data()+first;
  for(const Vtx &v:mesh.v) {
    const Finish &f=materials[v.c[0]];
    const float s=v.c[1]/180.f;
    *out++={xform(anchor,v.p),norm(xdir(anchor,v.n)),v.uv,
            {MB::b8(f.col.x*s),MB::b8(f.col.y*s),MB::b8(f.col.z*s),255},
            {f.mat,MB::b8(f.rough),MB::b8(f.emis),MB::b8(f.param)}};
  }
  const size_t j=m.out->i.size();
  m.out->i.resize(j+mesh.i.size());
  for(size_t k=0;k<mesh.i.size();k++)m.out->i[j+k]=first+mesh.i[k];
}
static void hand(MB &m,const vec3 *j,const Look &l,const Outfit &kit,const Mood &mood,int q,bool metal,bool gloved) {
  const vec3 ha=j[q?J_HAR:J_HAL],fd=norm(ha-j[q?J_ELR:J_ELL]),nu=norm(j[J_NECK]-j[J_CHEST]),
             sf=norm(cross(nu,j[J_SHR]-j[J_SHL]));
  vec3 pm=j[q?J_PMR:J_PML]-ha;
  float pl=len(pm);
  int grip=pl>=.095f && pl<=.135f;
  if(pl<.05f || pl>.135f)pm=restPalm(fd,sf,nu,q);
  else pm=pm/pl;
  const float limit=grip?.90f:.50f,bend=dot(fd,pm);
  if(fabsf(bend)>limit) {
    const vec3 diff=projPlane(pm,fd);
    const float w=smooth(.10f,.30f,len(diff));
    const vec3 u=norm(projPlane(diff*w+restPalm(fd,sf,nu,q)*((1-w)*.20f),fd));
    pm=norm(u*sqrtf(1-limit*limit)+fd*(limit*sgn(bend)));
  }
  // Match Atelier::hold. A supplier's stock is slung across the torso.
  // Keep the hand signal from running, combat and steering in those poses.
  if(!kit.loose && l.skinID!=SK_SUPPLIER &&
     ((l.bag>1 && l.bag<4 && q) || (l.hold && !q)))grip=1;
  if(mood.callHand==q)grip=2;
  vec3 f=projPlane(fd,pm);
  if(len(f)<.15f)f=projPlane(-nu,pm);
  f=norm(f);
  const Design d(l);
  const vec3 skin=kit.face?kit.face->f.skin:l.skin;
  const float size=l.fem?.92f:1.03f;
  const vec3 back=-pm,across=q?cross(back,f):cross(f,back);
  const bool clinical=d.clinical && gloved;
  const Finish black=S(0x17181e,M_RUBBER,.59f),
               metalBase=S(lerpM(d.alloy,rgb(0x292a30),.57f),M_METAL,.37f,0,.69f),
               leather=S(clinical?0x9cadbe:0x28272d,M_PLAIN,.51f),
               natural=S(skin,M_SKIN,.51f),
               upper=metal?metalBase:gloved?leather:natural;
  const Finish keep=m.st;
  if(kit.lod>=2){
    m.st=upper;
    m.cyl(ha-fd*.023f,ha+f*(.081f*size),.023f,.039f,5,false);
    m.cyl(ha+f*(.080f*size),ha+f*((grip?.107f:.144f)*size)-back*.017f,.039f,.020f,5);
    m.st=keep;
    return;
  }
  const int level=kit.lod?0:kit.detail==2?2:1;
  const Finish polished=S(d.alloy,M_METAL,.26f,0,.76f);
  const bool lacquer=!metal && !gloved && (d.job==5 || d.job==8 || (l.fem && d.crew>=0));
  const Finish nails=lacquer?S(d.accent*.43f,M_PLAIN,.25f):S(lerpM(skin,rgb(0xe4c3b4),.25f),M_SKIN,.34f);
  const Finish palette[FinishCount]={upper,metal?black:gloved?leather:S(skin*vec3{1.05f,.89f,.87f},M_SKIN,.58f),
    metal?polished:gloved?upper:nails,metal?black:upper,metal?polished:upper,black,
    S(d.accent,M_GLOW,.34f,.09f),polished};
  static const GripKit hands;
  const mat4 anchor=frame(f,back*(l.fem?.90f:1.f),across*(l.fem?.88f:1.f),ha,size);
  imprint(m,hands.shape[grip][metal?2:gloved?1:0][level],anchor,palette);
  // Round forearm meets a thin palm. Follow the actual palm bend in three
  // cross sections so the wrist closes even around a steering wheel.
  m.st=upper;
  const vec3 end=norm(projPlane(across,fd)), heel=norm(cross(end,fd));
  const Ring wrist[]={
    {ha-fd*.048f,end*(.029f*size),heel*(.028f*size),upper.col,upper.mat,upper.rough},
    {ha-fd*.016f,end*(.026f*size),heel*(.022f*size),upper.col,upper.mat,upper.rough},
    {ha,across*(.026f*size),back*((q?-1.f:1.f)*.018f*size),upper.col,upper.mat,upper.rough},
    {ha+f*.016f,across*(.025f*size),back*((q?-1.f:1.f)*.016f*size),upper.col,upper.mat,upper.rough}};
  m.loft(wrist,4,level==2?16:level?10:6,false);
  if(metal && level){
    m.st=black;m.cyl(ha-fd*.027f,ha-fd*.009f,.030f*size,.028f*size,12,false);
    m.st=polished;m.cyl(ha-fd*.024f,ha-fd*.020f,.0305f*size,.0305f*size,12,false);
  }
  m.st=keep;
}
} // namespace NeonPortrait
