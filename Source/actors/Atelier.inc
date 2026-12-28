// The Halcyon street atelier. Each pattern is fitted to live pelvis, clavicles
// and extremities. A sleeve, leg or head can be requested on a separate worker
// (or as a detached part) without touching geometry from the trunk job.
namespace Atelier {
enum Cut { Peak, Duster, Ballistic, Parade, Stage, Blouson, Shell, Apron, Foundry,
           PitJersey, College, Quilt, Clinic, Smock, Oilskin, Pressure, Tux, Motor,
           Slipstream, Orison, Patch, Forge, Scrub, Pullover };
enum Trousers { Crease, Uniform, Denim, Cargo, Drape, Soft, Race, Latch, Wader, Guard, Baggy, Trek };
enum Sleeve { Shirt, Stripe, Badge, Cuff, Bare, Vent, Brace, Rib, Patchwork, Armoured, Surgeon, Rolled, Waterproof, Drive };
struct Pattern { Cut cut; Trousers leg; Sleeve arm; };

// Order mirrors StreetCast::Job, which lives downstream of the actor pipeline.
// This layer never samples the simulation RNG or mutates a wardrobe entry.
static constexpr Pattern districts[] = {
  {Shell,Denim,Cuff},
  {Peak,Crease,Shirt},{Duster,Crease,Cuff},{Tux,Crease,Stripe},{Ballistic,Uniform,Badge},
  {Stage,Race,Bare},{Tux,Crease,Cuff},{Motor,Uniform,Armoured},{Blouson,Drape,Patchwork},
  {Quilt,Baggy,Rib},{Slipstream,Trek,Brace},{Apron,Soft,Rolled},{Smock,Cargo,Bare},
  {Forge,Guard,Armoured},{Foundry,Cargo,Rolled},{PitJersey,Race,Bare},{Pressure,Guard,Vent},
  {College,Baggy,Stripe},{Pullover,Denim,Rib},{Scrub,Soft,Surgeon},{Duster,Drape,Cuff},
  {Clinic,Soft,Surgeon},{Peak,Race,Stripe},{Duster,Crease,Surgeon},{Slipstream,Trek,Cuff},
  {Apron,Cargo,Brace},{Clinic,Drape,Surgeon},{Smock,Denim,Rolled},{Shell,Trek,Badge},
  {Foundry,Cargo,Armoured},{Parade,Wader,Waterproof},{Ballistic,Crease,Badge},{Forge,Latch,Brace},
  {Pressure,Wader,Waterproof},{Apron,Soft,Surgeon},{Quilt,Wader,Waterproof},{Oilskin,Trek,Cuff},
  {Shell,Denim,Rolled},{Foundry,Latch,Brace},{Parade,Uniform,Badge},{Peak,Crease,Shirt},
  {Forge,Guard,Vent},{Smock,Uniform,Badge},{Oilskin,Uniform,Waterproof},{Pressure,Guard,Armoured},
  {Pressure,Wader,Waterproof},{Oilskin,Wader,Rolled},{Forge,Cargo,Brace},{Pullover,Baggy,Patchwork},
  {Parade,Crease,Cuff},{Apron,Drape,Shirt},{Duster,Crease,Cuff},{Peak,Uniform,Badge},{Smock,Denim,Vent},{Quilt,Trek,Shirt},
  {Foundry,Latch,Armoured},{Smock,Cargo,Patchwork},{PitJersey,Guard,Rolled},{Apron,Cargo,Cuff},{Quilt,Latch,Vent},{Slipstream,Denim,Brace}
};
static constexpr Pattern services[] = {
  {Shell,Denim,Cuff},{Ballistic,Uniform,Badge},{Foundry,Guard,Brace},{Blouson,Trek,Bare},
  {Apron,Soft,Rolled},{Scrub,Soft,Surgeon},{Parade,Crease,Cuff},{Slipstream,Trek,Brace},
  {Tux,Crease,Shirt},{Ballistic,Guard,Armoured},{Motor,Race,Drive},{College,Baggy,Patchwork},
  {Patch,Denim,Rib},{Forge,Latch,Armoured}
};
static constexpr Pattern privateWear[][3] = {
  {{PitJersey,Denim,Bare},{Blouson,Baggy,Rolled},{Stage,Race,Stripe}},
  {{College,Denim,Patchwork},{Pullover,Baggy,Rib},{Patch,Cargo,Stripe}},
  {{Shell,Cargo,Badge},{Motor,Denim,Drive},{Blouson,Uniform,Cuff}},
  {{Duster,Drape,Cuff},{Oilskin,Trek,Waterproof},{Parade,Crease,Shirt}},
  {{Peak,Crease,Shirt},{Tux,Drape,Cuff},{Clinic,Uniform,Stripe}},
  {{Quilt,Baggy,Rib},{Pullover,Soft,Patchwork},{Smock,Denim,Rolled}},
  {{Slipstream,Trek,Brace},{PitJersey,Race,Bare},{College,Soft,Stripe}}
};
static constexpr Pattern crews[][3] = {
  {{Motor,Denim,Drive},{PitJersey,Race,Bare},{Motor,Guard,Armoured}},
  {{Peak,Crease,Stripe},{Tux,Race,Drive},{Blouson,Uniform,Cuff}},
  {{Slipstream,Trek,Brace},{Shell,Race,Stripe},{Slipstream,Latch,Drive}},
  {{Orison,Drape,Cuff},{Duster,Uniform,Armoured},{Orison,Crease,Waterproof}},
  {{Patch,Baggy,Patchwork},{College,Denim,Rib},{Patch,Guard,Bare}},
  {{Forge,Cargo,Vent},{Foundry,Latch,Rolled},{Forge,Guard,Armoured}}
};
static Pattern pattern(const Look &l) {
  if(l.skinID>=18&&l.skinID<=20)return {Ballistic,Guard,Armoured};
  if(watchLook(l)){
    static constexpr Pattern patrol[]={
      {Ballistic,Uniform,Armoured},{Duster,Crease,Cuff},{Ballistic,Guard,Brace},
      {Smock,Crease,Rolled},{Ballistic,Guard,Armoured},{Parade,Guard,Cuff},{Parade,Crease,Shirt},
      {Shell,Uniform,Shirt},{Ballistic,Cargo,Brace},{Motor,Race,Drive},{Duster,Denim,Cuff},
      {Ballistic,Uniform,Cuff},{Peak,Guard,Armoured},{Duster,Crease,Shirt},{Tux,Crease,Cuff},{Parade,Crease,Cuff}
    };
    return patrol[l.style-160];
  }
  if(paddockLook(l)){
    static constexpr Pattern club[]={
      {Motor,Race,Drive},{Patch,Latch,Patchwork},{Slipstream,Race,Surgeon},{Parade,Drape,Cuff},
      {Motor,Crease,Brace},{PitJersey,Guard,Drive},{Stage,Race,Bare},{Motor,Latch,Drive},
      {Quilt,Cargo,Rib},{Peak,Drape,Shirt},{Shell,Uniform,Armoured},{College,Denim,Stripe},
      {Pullover,Trek,Brace},{PitJersey,Baggy,Stripe},{Oilskin,Guard,Rolled},
      {Foundry,Cargo,Rolled},{Blouson,Crease,Brace},{Forge,Denim,Vent}
    };
    return club[l.style-128];
  }
  const int v=l.style%3;
  if(l.ndCrew>=0&&l.ndCrew<6) {
    Pattern a=crews[l.ndCrew][v];
    if(l.skinID==15) a.leg=l.ndCrew==1?Crease:l.ndCrew==3?Drape:Cargo;
    if(l.skinID==16) a.arm=l.ndCrew==0?Stripe:l.ndCrew==3?Cuff:l.ndCrew==5?Vent:Patchwork;
    return a;
  }
  if(l.streetRole>0&&l.streetRole<sizeof(districts)/sizeof(*districts)) return districts[l.streetRole];
  if(l.skinID>0&&l.skinID<sizeof(services)/sizeof(*services))return services[l.skinID];
  Pattern a=privateWear[std::max(0,std::min(l.topT,6))][v];
  if(l.skirt) a.leg=Drape;
  return a;
}
static Finish fabric(vec3 c,int weave=7) { return S(c,M_GARB,.81f,0,(weave+.5f)/16.f); }
static vec3 perpendicular(vec3 guide,vec3 axis) {
  vec3 t=projPlane(guide,axis);
  if(len2(t)<1e-6f)t=cross(axis,fabsf(axis.y)<.8f?vec3{0,1,0}:vec3{0,0,1});
  return norm(t);
}
struct Tailor {
  MB &m;
  Skin &sk;
  const vec3 *j;
  const Look &l;
  const Outfit &kit;
  const Mood &mood;
  const Pattern a=pattern(l);
  const Cut t=a.cut;
  const int crew=l.ndCrew<6?l.ndCrew:-1, id=l.skinID, job=l.streetRole, v=l.style%3;
  const bool gang=crew>=0, chrome=npcHeavy(l), expert=kit.lod==0&&kit.detail==2,
    closeUp=kit.lod==0, distant=kit.lod>1, glass=id>=18&&id<=20, law=id==1||id==9||glass, vest=t==Ballistic,
    racer=crew==0||crew==1||crew==2||t==Motor||t==Slipstream,
    suit=t==Peak||t==Duster||t==Tux||t==Parade, longCut=t==Duster||t==Parade||t==Orison||t==Oilskin||t==Clinic,
    forge=t==Forge||t==Foundry, plump=t==Quilt||t==College||t==Patch||t==Pullover,
    work=forge||t==Pressure||t==Oilskin, med=t==Scrub||t==Clinic,
    field=work||t==Smock||t==Shell||vest,
    harness=field||t==Slipstream||l.bag==1||id==15||l.bag==4,
    paired=chrome&&(job==29||job==55||crew==5||id==9), blade=chrome&&(crew==2||job==15||job==20||id==7||job==38||job==10),
    brass=job>=49&&job<=54, crossBody=l.bag==4||id==15||t==Patch;
  const int seg=expert?32:closeUp?20:distant?7:10,
    fab=t==Motor||t==PitJersey||t==Orison?4:suit?5:plump?2:t==Slipstream||t==Stage?3:t==Smock?1:7;
  const float size=l.bulk, armScale=(l.fem?.93f:1)*(.46f+.54f*size), legScale=.47f+.53f*size;
  const vec3 pv=j[J_PELVIS], ch=j[J_CHEST], nk=j[J_NECK], up=norm(ch-pv), nu=norm(nk-ch),
    hr=norm(j[J_HIPR]-j[J_HIPL]), sr=norm(j[J_SHR]-j[J_SHL]), sf=norm(cross(nu,sr)), hf=norm(cross(up,hr));
  const vec3 accent=glass?rgb(id==20?0xffead8:0xff2542):gang?rgb(GANG_COL[crew]):law?rgb(0x51b5ff):job||paddockLook(l)||watchLook(l)?l.trim:
    id==2||id==13?rgb(0xff9827):id==5?rgb(0x41ffe9):id==6?rgb(0xe4c683):
    id==8||id==4?l.trim:rgb(ndColour(npcKey(l)>>4));
  const vec3 ink=rgb(0x1d1d27), chalk=rgb(0xd0cec1), shade=rgb(0x353544),
    base=gang?lerpM(crew==1&&v==1?rgb(0xb7c7da):crew==5?rgb(0x48382a):ink,accent,
                (crew==3?.084f:crew==4?.44f:crew==0?.33f:.27f)*(id==15?.42f:id==16?1.27f:1.f)):
        glass?rgb(0x12131a):law?rgb(id==9?0x1d2c44:0x1b3153):lerpM(l.top,ink,id==13?.40f:.09f),
    tape=lerpM(base,accent,gang?.90f:.68f), shell=lerpM(ink,base,.31f),
    contrast=crew==1||med||t==Tux||t==Peak?chalk:crew==4?rgb(0xbb3b67):crew==5?rgb(0xd09c48):crew==0?rgb(0xdbbaa0):tape,
    legCol=gang?lerpM(l.pants,base,v==2?.10f:.37f):l.pants, flesh=kit.face?kit.face->f.skin:l.skin;
  const Finish led=S(accent,M_GLOW,.31f,.095f), fibre=S(tape,M_GLOW,.28f,.047f),
    edge=S(0x666671,M_METAL,.32f,0,.62f), steel=S(0xb7c3c4,M_METAL,.255f,0,.78f),
    black=S(0x16161e,M_RUBBER,.63f), enamel=S(0x252731,M_PLAIN,.29f),
    metal=brass||crew==3||t==Parade?S(0xbd8b50,M_METAL,.24f,0,.79f):
      forge?S(0x9d7159,M_STEEL,.42f,0,.50f):med||crew==1?S(0xbbced8,M_PLAIN,.31f):S(lerpM(rgb(0x696b74),accent,.18f),M_METAL,.3f,0,.72f);
  void band(vec3 p,vec3 end,float r,float r2,Finish f,int n=0,bool cap=true) {
    m.st=f;m.cyl(p,end,r,r2,n?n:expert?14:closeUp?9:6,cap);
  }
  void rect(vec3 p,vec3 r,Finish f,float bevel=.005f) {
    m.st=f;
    if(closeUp&&bevel>0)m.roundBox(p,r,std::min(bevel,std::min({r.x,r.y,r.z})*.91f));
    else m.box(p,r);
  }
  void crossPin(vec3 c,vec3 out,float r,bool lamp) {
    band(c-out*.006f,c+out*.005f,r,r*.96f,metal);
    if(closeUp){
      band(c+out*.004f,c+out*.009f,r*.78f,r*.74f,enamel);
      band(c+out*.009f,c+out*.010f,r*.42f,r*.42f,lamp?led:steel);
    }
  }
  // A single curved last links the sprung toe, instep, sole and raised
  // counter. The eyestays follow this surface even as the heel turns.
  void boot(int q) {
    const vec3 an=j[q?J_ANR:J_ANL], f=norm(j[q?J_TOER:J_TOEL]-an),
      u=perpendicular(an-j[q?J_SOR:J_SOL],f), r=cross(f,u);
    const bool ox=a.leg==Crease||a.leg==Drape, tall=work||a.leg==Guard||a.leg==Latch||a.leg==Wader||a.leg==Uniform;
    const float h=tall?.030f:ox?.017f:.024f, w=(l.fem?.94f:1.f)*(tall?1.09f:ox?.91f:1.f);
    const vec3 colour=gang?lerpM(ink,base,v?.4f:.11f):l.shoe, dark=lerpM(ink,colour,.33f),
      stripe=gang?lerpM(tape,dark,.24f):lerpM(l.sole,ink,.25f);
    const int count=expert?28:closeUp?20:distant?7:10;
    m.X=frame(f,u,r,an-u*ANKLE);
    auto last=[&](float t0,float turn,float rise=0.f){
      const float c=cosf(turn*TAU),s=sinf(turn*TAU), heel=smooth(.12f,-.5f,c);
      const float toe=lerpM(.201f,.054f,smooth(.055f,.87f,t0));
      const float back=lerpM(-.078f,-.045f,smooth(.13f,1.f,t0));
      float x=lerpM(back,toe,.5f+.5f*c);
      float y=h+t0*(ox?.088f:tall?.101f:.096f)
             +.010f*smooth(.115f,.21f,x)+rise-.008f*heel*t0;
      float width=lerpM(.0565f-.009f*heel,.046f,smooth(.0f,.88f,t0));
      float z=width*s*(1.38f-.38f*s*s)*w;
      return vec3{x,y,z};
    };
    auto sole=[&](float t0,float turn){
      vec3 p=last(0.f,turn);
      float bevel=1.f+.055f*sinf(t0*PI);
      p.z*=bevel;p.x=.06f+(p.x-.06f)*(1.f+.027f*sinf(t0*PI));
      p.y-=(1.f-t0)*(h-(ox?.009f:.003f)*smooth(-.038f,.00f,p.x)*smooth(.084f,.033f,p.x));
      return p;
    };
    const Finish shellS=ox?S(colour,M_PLAIN,.29f):fabric(colour,tall?4:3);
    lcPanel(m,expert?10:closeUp?8:distant?2:4,count,[&](float h0,float turn){return last(h0,turn);},shellS,1,{.64f,.18f});
    lcPanel(m,closeUp?4:distant?1:2,count,sole,black,1,{.63f,h});
    if(!distant){
      lcPanel(m,1,count,[&](float t0,float turn){
        return lerpM(sole(.0f,turn),vec3{.055f,.002f,0},t0);},black,-1,{.63f,.068f});
      lcPanel(m,1,count,[&](float t0,float turn){
        return lerpM(last(1.f,turn),vec3{0,.098f,0},t0);},black,1,{.37f,.037f});
      if(!ox)lcPanel(m,2,count,[&](float t0,float turn){
        vec3 p=sole(.36f+t0*.34f,turn);p.x+=.0015f*cosf(TAU*turn);p.z*=1.028f;return p;
      },S(stripe,M_RUBBER,.53f),1,{.63f,.01f});
    }
    if(closeUp){
      // Reinforced cap with a return seam and arched, crossed laces.
      auto cap=[&](float y,float turn){
        float a0=(turn-.5f)*.38f;
        vec3 p=last(y*(.296f+.065f*cosf(TAU*a0*2)),a0,.0014f);
        p.x+=.0018f;p.z*=1.035f;return p;
      };
      lcPanel(m,4,expert?14:8,cap,ox?S(colour*.92f,M_PLAIN,.24f):S(dark,M_RUBBER,.5f),1,{.22f,.054f});
      lcCord(m,expert?12:8,[&](float a0){return cap(1.f,a0);},.0016f,ox?black:S(dark,M_PLAIN),4);
      const int laces=expert?5:3;
      for(int k=0;k<laces;++k){
        float y=.426f+.32f*k/(laces-1);
        lcCord(m,expert?6:4,[&](float t0){
          return last(y+(t0-.5f)*(k&1?-.06f:.06f),(t0-.5f)*.135f,.0032f)+vec3{.0026f,0,0};
        },ox?.0019f:.0025f,S(ox?dark:lerpM(stripe,chalk,.18f),M_CLOTH),5);
      }
      if(!ox)for(float o:{-1.f,1.f}){
        lcPanel(m,5,4,[&](float t0,float a0){
          vec3 p=last(.33f+t0*.51f,o*(.067f+.053f*a0),.002f);
          p.z+=o*.0016f;return p;
        },fabric(lerpM(dark,colour,.57f),4),o,{.034f,.069f});
        auto inset=[&](float h0,float t0){
          vec3 p=last(.213f+.18f*t0+.107f*h0,o*(.143f+.199f*t0+.037f*h0),.0014f);
          p.z+=o*.0028f;return p;
        };
        lcPanel(m,3,7,inset,fabric(lerpM(colour,tape,.37f),4),o,{.12f,.017f});
        lcCord(m,8,[&](float t0){return inset(.08f,t0);},.0022f,racer?fibre:S(dark,M_PLAIN),5);
      }
    }
    m.X=mat4();
    if(tall&&!distant){
      const vec3 y=norm(j[q?J_KNR:J_KNL]-an);
      const float rad=.061f*legScale;
      band(an-y*.024f,an+y*.109f,rad*.84f,rad,S(dark,M_PLAIN,.45f));
      if(closeUp){
        band(an+y*.085f,an+y*.113f,rad*1.03f,rad*1.04f,black,16);
        band(an+y*.09f,an+y*.097f,rad*1.055f,rad*1.055f,S(tape,M_PLAIN),16,false);
      }
    }
  }

  // A tensioned cable and opposing hydraulic ram bridge an actual gap in the
  // forearm/shin. All dimensions below are local to the two moving end joints.
  void mechanism(vec3 joint,vec3 distal,vec3 outside,bool lower) {
    const vec3 d=norm(distal-joint), x=perpendicular(outside,d), y=cross(d,x);
    const float r=lower?.068f*legScale:(paired||work||crew==0?.069f:.055f)*armScale;
    const bool worn=forge||crew==0||job>=55, airy=crew==2||job==25||job==26||job==27;
    const float slim=lower?.64f:.58f;
    auto p=[&](float t0,float offset=0,float side=0){return lerpM(joint,distal,t0)+(x*offset+y*side)*r;};
    band(p(-.04f),p(1),r*.52f,r*.34f,black);
    band(p(.02f),p(.18f),r*.86f,r,metal);
    band(p(.81f),p(.98f),r*.67f,r*slim,metal);
    if(distant)return;
    band(p(.13f),p(.18f),r*1.03f,r*1.07f,enamel);
    band(p(.815f),p(.85f),r*.69f,r*.71f,led);
    const int count=airy?5:worn?4:3;
    for(int k=0;k<count;k++){
      float angle=k*TAU/count+(airy?.34f:0), c=cosf(angle),s=sinf(angle);
      vec3 start=p(.14f,c*.73f,s*.73f), end=p(.86f,c*.48f,s*.48f);
      vec3 split=lerpM(start,end,k==1?.69f:.55f);
      band(start,split,r*.197f,r*.173f,worn&&k==1?S(0xa34b2a,M_STEEL,.37f,0,.4f):edge);
      band(split,end,r*.124f,r*.128f,steel,closeUp?8:4);
      if(closeUp){
        band(lerpM(start,end,.12f),lerpM(start,end,.18f),r*.213f,r*.213f,k%2?fibre:black);
        band(split,split+d*.006f,r*.174f,r*.174f,metal);
      }
    }
    crossPin(joint+x*r*.88f,x,r*.60f,true);
    if(!closeUp)return;
    // Open ceramic fairing, widening near the head of the piston.
    auto arc=[&](float h,float u){
      float theta=(u-.5f)*(airy?1.05f:worn?1.38f:2.6f)+.22f*h;
      float radius=(1.03f-h*.35f)+.10f*sinf(h*PI);
      return p(.175f+h*((airy?.39f:.54f)-.14f*fabsf(u-.5f)),radius*cosf(theta),radius*sinf(theta));
    };
    lcPanel(m,5,expert?11:6,arc,worn?S(lerpM(tape,ink,.44f),M_STEEL,.33f,0,.22f):metal,-1,{.10f,.19f},&black);
    lcCord(m,8,[&](float h){return arc(h,.24f)+x*.001f;},.0024f,led);
    for(int k=0;k<(airy?4:2);++k) {
      lcCord(m,expert?14:7,[&](float u){
        float a0=(k+1.f)*TAU/(airy?4.f:2.f)+u*(airy?PI:.91f);
        float rad=.81f-u*.28f+.24f*sinf(u*PI);
        return p(.08f+u*.82f,rad*cosf(a0),rad*sinf(a0));
      },airy?.0035f:.0046f,k&1?black:fibre,5);
    }
    if(job==33||t==Pressure||job==26)crossPin(p(.34f,1.04f),x,.021f,true);
  }
  void pad(vec3 centre,vec3 normal,vec3 along,float halfX,float halfY,Finish f) {
    const vec3 y=perpendicular(along,normal),z=cross(normal,y);
    m.X=frame(normal,y,z,centre);
    // Cushioned articulated guard. A pair of cantilevered shells overlap
    // above the joint, leaving a dark break between the hard edges.
    m.st=black;
    m.ball({-.007f,0,0},{.023f,halfY,halfX},expert?13:closeUp?9:6,expert?8:closeUp?6:4);
    for(int k=0;k<2;k++){
      auto cap=[&](float h,float u){
        float s=2.f*u-1.f, lobe=k?(.04f+.91f*h):(-.89f+.89f*h);
        float w=1-.19f*lobe*lobe+.035f*k, taper=s*s;
        return vec3{.017f+.005f*k+.005f*sinf(h*PI)-.021f*taper-.012f*lobe*lobe,
                    halfY*(lobe+.17f*taper*(1-lobe)),s*halfX*w};
      };
      lcPanel(m,closeUp?5:2,closeUp?9:5,cap,k?f:S(shell,M_PLAIN,.39f),1,{halfX*2,halfY},&black);
      if(closeUp){
        lcCord(m,9,[&](float u){return cap(.07f,u);},.0028f,black,4);
        if(k){
          lcCord(m,6,[&](float u){return cap(.73f,u*.6f+.2f);},.0028f,fibre,5);
          for(float u:{.104f,.896f}){
            vec3 c=cap(.38f,u);
            band(c,c+vec3{.003f,0,0},.004f,.0038f,steel,7);
          }
        }
      }
    }
    m.X=mat4();
  }
  void pauldron(vec3 shoulder,vec3 elbow,vec3 outside,float scale) {
    // The top rolls back over the deltoid and the sides follow the sleeve.
    // The entire lower rim is laced to a darker, recessed backing.
    const vec3 axis=norm(shoulder-elbow),across=cross(outside,axis);
    auto shellPoint=[&](float h,float u,float add=0.f) {
      float az=(u-.5f)*(2.18f+.36f*sinf(h*PI)), curve=cosf(az);
      float fall=.153f-.038f*curve-(.154f+.012f*curve)*h;
      float radius=(.070f+.012f*sinf(PI*h)-.019f*curve*curve*smooth(.72f,1.f,h))*scale+add;
      return shoulder-axis*fall+(outside*curve+across*sinf(az))*radius;
    };
    const int nu_=expert?12:closeUp?8:5,nh=expert?9:closeUp?6:3;
    const Finish plate=id==9||crew==5?metal:S(shell,M_PLAIN,.40f);
    lcPanel(m,nh,nu_,[&](float h,float u){return shellPoint(h,u);},plate,1,{.17f,.14f},&black);
    if(!closeUp)return;
    for(float side:{0.f,1.f}){
      lcCord(m,nh,[&](float h){return shellPoint(h,side);},.0038f,black,5);
      lcPanel(m,nh,2,[&](float h,float u){return shellPoint(h,side,-.023f*u);},
              black,side?1.f:-1.f,{.023f,.14f});
    }
    for(float h:{0.f,.22f,.72f,1.f}){
      lcCord(m,nu_,[&](float u){return shellPoint(h,u,.001f);},
         h==.72f?.0037f:.003f,h==.72f?fibre:black,6);
      if(h==0||h==1)lcPanel(m,2,nu_,[&](float y,float u){return shellPoint(h,u,-.032f*y);},
           black,h?1.f:-1.f,{.17f,.03f});
    }
    if(expert)for(float side:{.15f,.85f}){
      float az=(side-.5f)*2.21f;
      vec3 n=outside*cosf(az)+across*sinf(az),p=shellPoint(.34f,side);
      band(p,p+n*.004f,.005f,.004f,steel,7);
    }
  }
  // Sample the *finished* tube. Buckles, bindings and appliques follow folds,
  // rolling forearms and bent elbows, rather than clipping a straight cylinder.
  vec3 fitted(const LSec *s,int count,float h,float turn,float rise) const {
    int i=0;
    while(i+2<count&&s[i+1].t<h)++i;
    float j0=(i+sat((h-s[i].t)/(s[i+1].t-s[i].t)))*sk.sub_;
    int k=std::min(int(j0),sk.n-2);
    vec3 n0,n1,p0=sk.row(k,turn,n0),p1=sk.row(k+1,turn,n1);
    return lerpM(p0+n0*rise,p1+n1*rise,j0-k);
  }
  void binding(const LSec *s,int count,float h0,float h1,Finish finish,float lift=.0027f){
    lcPanel(m,closeUp?3:1,sk.sg,[&](float h,float u){
      return fitted(s,count,lerpM(h0,h1,h),u,lift+.001f*sinf(h*PI));
    },finish,1,{.35f,.35f*(h1-h0)});
  }
  void hips() {
    Sec g[6];int n=0;
    for(float y:{-.161f,-.131f,-.070f,-.019f,.035f,.09f}) {
      if(distant&&((n==1&&y<-.08f)||(y>-.01f&&y<.07f)))continue;
      vec3 z=torso(y,l.fem);
      g[n++]={pv+up*y,hr*(z.x*size*.984f),hf,z.y*size,z.z*size,legCol,M_CLOTH};
    }
    sk.fab=distant?-1:a.leg==Denim?1:7;sk.fine=1;
    sk.tube(g,n,seg);
  }
  void leg(int q) {
    const int h=q?J_HIPR:J_HIPL;
    const vec3 hip=j[h], knee=j[h+1], an=j[h+2], bootDir=norm(j[q?J_TOER:J_TOEL]-an),
      u=norm(knee-an), r=perpendicular(hr,u), out=hr*(q?1.f:-1.f),
      high=norm(hip-knee), outThigh=perpendicular(out,high), front=norm(cross(high,perpendicular(hr,high)));
    const bool servo=blade&&q, braced=servo||a.leg==Latch||a.leg==Guard,
      pocket=a.leg==Cargo||a.leg==Uniform||a.leg==Baggy||a.leg==Guard||a.leg==Latch,
      slim=a.leg==Race||a.leg==Trek||a.leg==Drape, shorts=(l.wear&WR_SHORTS)&&!gang&&!servo,
      line=gang||a.leg==Uniform||a.leg==Trek||a.leg==Race;
    const float widen=a.leg==Baggy?1.42f:slim?1.f:a.leg==Crease?1.18f:a.leg==Soft?1.22f:
      a.leg==Cargo||a.leg==Wader?1.33f:1.16f;
    const bool gaiter=work||a.leg==Guard||a.leg==Latch||a.leg==Wader||a.leg==Uniform;
    const float extra=legScale*(widen-1.f);
    LSec ls[30];int n=0;
    auto slice=[&](float h0,float radius,float ff,float kk,vec3 col,float loose,float folds=.24f, Mat mat=M_CLOTH){
      float fit=gaiter?smooth(1.59f,1.76f,h0):0.f;
      ls[n++]={h0,lerpM(radius*legScale+extra*loose,.043f*legScale,fit),ff,kk,col,mat,folds*(1.f-.78f*fit)};
    };
    sk.fab=distant?-1:a.leg==Denim||a.leg==Baggy?1:a.leg==Crease?5:a.leg==Race?3:7;
    sk.seed=(npcKey(l)%31)*.39f+q*2.35f;
    slice(.0f,.076f,1,1.12f,legCol,.002f);
    if(!distant){
      slice(.19f,.080f,1.08f,1.09f,legCol,.012f);
      slice(.37f,.076f,1.115f,1.025f,legCol,.027f);
    }
    slice(.55f,.071f,1.08f,1,legCol,.050f,.47f);
    if(shorts) {
      slice(.67f,.073f,1.03f,1.02f,legCol*.8f,.048f);
      slice(.68f,.058f,1,1,flesh,0,0,M_SKIN);
    } else if(!distant) slice(.74f,.065f,1.02f,.97f,legCol,.067f,.59f);
    if(servo) {
      slice(.83f,.064f,1.01f,1,shell,.052f);
      slice(.93f,.062f,1.02f,1,ink,.046f);
    } else if(shorts) {
      if(closeUp)slice(.83f,.056f,1.13f,1.05f,flesh,0,0,M_SKIN);
      slice(.97f,.051f,1.12f,.96f,flesh,0,0,M_SKIN);
      if(closeUp)slice(1.09f,.047f,1.03f,1.02f,flesh,0,0,M_SKIN);
      slice(1.32f,.052f,.90f,1.29f,flesh,0,0,M_SKIN);
      if(closeUp)slice(1.48f,.046f,.92f,1.25f,flesh,0,0,M_SKIN);
      slice(1.70f,.038f,1,1,flesh,0,0,M_SKIN);
      slice(1.71f,.041f,1,1,contrast,0);
      slice(2.f,.036f,1,1,shade,0);
    } else {
      if(closeUp){
        slice(.818f,.064f,1.11f,1.03f,legCol,.081f,.67f);
        slice(.864f,.061f,1.08f,.92f,legCol*.84f,.077f,.86f);
        slice(.911f,.059f,1.11f,1.01f,legCol,.086f,.69f);
      }
      slice(.984f,.057f,1.15f,.93f,legCol*1.08f,.086f,.52f);
      if(closeUp)slice(1.048f,.056f,1.09f,.88f,legCol*.94f,.078f,.73f);
      if(!distant){
        slice(1.085f,.056f,1.03f,.95f,legCol,.083f,.89f);
        if(closeUp)slice(1.127f,.054f,.96f,.97f,legCol*.78f,.081f,.81f);
        slice(1.18f,.056f,.94f,1.06f,legCol,.082f,.58f);
      }
      slice(1.38f,.055f,.94f,1.19f,legCol,.076f,.35f);
      if(!distant){
        slice(1.61f,.049f,.96f,1.10f,legCol,.09f,.49f);
        slice(1.73f,.043f,1,1.02f,legCol,.105f,.76f);
        if(closeUp)slice(1.779f,.041f,1,.96f,legCol*.82f,.101f,.87f);
        slice(1.821f,.046f,1.1f,1.04f,legCol,.106f,.75f);
        if(closeUp)slice(1.867f,.043f,.99f,1.01f,legCol*.87f,.095f,.88f);
        slice(1.92f,.045f,1,1.04f,legCol*.86f,.092f,.68f);
      }
      slice(2.01f,.041f,1,1,legCol*.78f,.104f);
    }
    sk.fine=expert?2:1;
    limb(sk,hip,knee,an,hr,cross(bootDir,perpendicular(u,bootDir)),ls,n,expert?20:closeUp?12:distant?5:7,1,1);
    sk.fine=1;
    if((line||closeUp)&&!shorts){
      float sign=q?0.f:.5f;
      sk.ribbon(1,n-1,sign,sign,line?.013f:.002f,line?.006f:.002f,line?tape:legCol*.63f,.003f);
      if(closeUp&&line)sk.ribbon(1,n-1,sign+.04f,sign+.04f,.002f,.003f,contrast,.004f);
    }
    if(closeUp&&!shorts&&!servo){
      if(a.leg==Denim||a.leg==Baggy||a.leg==Trek||a.leg==Race){
        // Reinforced knee arcs and an outer denim or elastomer saddle.
        const float side=q?1.f:-1.f;
        auto yoke=[&](float h,float u){
          float z=2.f*u-1.f;
          return fitted(ls,n,.809f+.364f*h+(.063f-.104f*h)*z*z,.25f+z*.195f,.0038f);
        };
        lcPanel(m,expert?12:7,expert?10:6,yoke,fabric(lerpM(legCol,ink,racer?.35f:.16f),racer?4:1),1,{.156f,.149f});
        for(float h:{.02f,.98f})lcCord(m,10,[&](float u){return yoke(h,u);},.0016f,
           S(lerpM(legCol,racer?tape:chalk,racer?.49f:.24f),M_CLOTH),4);
        if(expert&&a.leg==Denim)sk.ribbon(1,n-1,(q?0.f:.5f)+side*.013f,(q?0.f:.5f)+side*.013f,.001f,.001f,rgb(0x9a7850),.0025f);
      }
      if(a.leg==Crease)sk.ribbon(2,n-1,.25f,.25f,.0017f,.0016f,legCol*1.24f,.002f);
      if(a.leg==Baggy||a.leg==Denim||a.leg==Trek)
        binding(ls,n,1.91f,1.987f,fabric(lerpM(legCol,shade,.36f),1));
    }
    if(servo){
      m.st=enamel;m.ball(knee,{.066f,.065f,.067f},closeUp?13:6,closeUp?8:4);
      mechanism(knee,an,out,true);
    }
    if(!distant&&pocket&&(v||q||work||vest)){
      const vec3 y=norm(cross(outThigh,high));
      m.X=frame(outThigh,high,y,lerpM(hip,knee,.54f)+outThigh*(.068f*legScale+extra*.047f));
      rect({.01f,0,0},{.019f,.067f,.056f},S(lerpM(legCol,shade,.21f),M_CLOTH),.011f);
      if(closeUp){
        rect({.029f,.038f,0},{.007f,.022f,.055f},S(shell,M_CLOTH));
        for(float o:{-.032f,.032f})rect({.037f,.031f,o},{.003f,.025f,.009f},o>0?metal:black,0);
        rect({.030f,-.031f,-.021f},{.002f,.009f,.026f},S(tape,M_PLAIN),0);
      }
      m.X=mat4();
    }
    if(braced&&!distant){
      vec3 nrm=norm(front+norm(cross(u,r)));
      pad(knee+nrm*(.065f*legScale),nrm,high,.055f,.076f,padFinish());
      vec3 point=knee+out*(.08f*legScale);
      if(!servo)crossPin(point,out,.036f,false);
      for(int k=0;k<2;k++){
        if(servo&&k)break;
        const vec3 next=k?an:hip, ax=norm(next-knee), x=perpendicular(out,ax), mid=lerpM(knee,next,.36f);
        const float rad=(k?.071f:.083f)*legScale;
        band(mid-ax*.018f,mid+ax*.018f,rad,rad,black);
        const vec3 mount=mid+x*rad;
        band(point,mount,.014f,.012f,metal);
        if(closeUp)band(point+front*.023f,mount+front*.01f,.005f,.006f,steel);
      }
    }
    boot(q);
  }
  Finish padFinish() const {
    return crew==4?S(tape,M_PLAIN,.29f):forge?metal:S(shell,M_PLAIN,.47f);
  }

  // Surface coordinate x counts turns measured from centre front, positive
  // towards the wearer's right. Heights are metres above the pelvis. Tailoring
  // details project onto the actual folded shell, including over a bent waist.
  float station[40]{};
  int rows=0;
  vec3 at(float x,float y,float inset=0,vec3 *normal=nullptr) const {
    int i=0;
    while(i+2<rows&&station[i+1]<y)++i;
    float row=(i+sat((y-station[i])/(station[i+1]-station[i])))*sk.sub_;
    int k=std::min(int(row),sk.n-2);
    vec3 n0,n1,p=sk.row(k,.25f-x,n0),q=sk.row(k+1,.25f-x,n1);
    vec3 nn=norm(lerpM(n0,n1,row-k));
    if(normal)*normal=nn;
    return lerpM(p,q,row-k)+nn*inset;
  }
  void stripe(float x0,float x1,float y0,float y1,float w0,float w1,float lift,Finish f,float slope=0) {
    auto piece=[&](float h,float u){
      float a0=lerpM(x0,x1,h), b=lerpM(y0,y1,h);
      return at(a0+(u-.5f)*lerpM(w0,w1,h),b+(u-.5f)*slope,lift+.001f*sinf(u*PI));
    };
    float w=std::max(w0,w1);
    int nh=std::min(20,std::max(1,int((fabsf(y0-y1)+fabsf(x0-x1))*(expert?43:closeUp?26:distant?6:15))));
    int nw=std::min(32,std::max(1,int(w*(expert?48:closeUp?30:distant?8:17))));
    lcPanel(m,nh,nw,piece,f,1,{w,y1-y0});
  }
  void pin(float x,float h,float r,Finish f,float lift=.008f) {
    vec3 n;vec3 p=at(x,h,lift,&n);band(p-n*.004f,p+n*.004f,r,r*.94f,f,expert?10:7);
  }
  void belt(float h,float width,Finish f,float lift) {
    auto band_=[&](float a_,float b) {return at(b-.5f,h+width*(a_-.5f),lift+.002f*sinf(a_*PI));};
    lcPanel(m,closeUp?3:1,seg,band_,f,1,{1,width});
  }
  void coat() {
    if(l.lcSeated)return; // long panels are tucked into the seat
    // A convex envelope of the two thighs keeps the lining on the outside of
    // the stride. Fronts split to clear the raised knee. Seated cuts turn back.
    const bool bib=t==Apron, skirt=a.leg==Drape||l.skirt, tail=t==Orison;
    if(!longCut&&!bib&&!skirt&&t!=Peak&&t!=Tux&&t!=Smock&&t!=Stage)return;
    const float fall=tail?.485f:t==Oilskin?.397f:t==Duster?.432f:bib?.339f:skirt?.373f:
      t==Parade?.281f:t==Clinic?.251f:t==Stage?.196f:.167f;
    vec3 lp=j[J_HIPL],rp=j[J_HIPR], left=j[J_KNL]-lp, right=j[J_KNR]-rp;
    // Do not chase a removed or detached leg.
    if((kit.cut&GB_LEGL)||len2(left)>.32f) lp=pv-hr*.095f,left=-up*.43f;
    if((kit.cut&GB_LEGR)||len2(right)>.32f) rp=pv+hr*.095f,right=-up*.43f;
    const float lift=smooth(.18f,.98f,1+dot(up,norm(left+right)));
    const float open=bib?.129f:tail?.397f:t==Stage?.318f:skirt?.5f:t==Tux?.466f:.472f;
    const float half=fall/.43f;
    auto edgeAt=[&](float h,float u) {
      float d=1-h;
      float x=(u-.5f)*2*open;
      if(!bib)x=.5f+x*(1-(.06f+lift*.12f)*d);
      float ang=x*TAU;
      float sway=tail?.045f*cosf((u-.5f)*3.2f):0.f;
      if(skirt&&!longCut&&!bib&&(a.leg==Guard||a.leg==Latch||blade))sway-=.13f;
      float ride=(1-lift*(bib?.34f:.28f)*std::max(0.f,cosf(ang)));
      float v0=d*half*ride+sway*d;
      vec3 l0=lp+left*v0,r0=rp+right*v0;
      vec3 axis=norm(lerpM(-up,norm(left+right),smooth(.05f,.52f,d)*.90f));
      vec3 side=perpendicular(hr,axis), front=norm(cross(side,axis)), span=r0-l0;
      float len0=(.115f+(.019f+(.021f*tail))*v0)*legScale;
      float w=len0+fabsf(dot(span,side))*.51f, z=len0+fabsf(dot(span,front))*.58f;
      if(l.lcRole==C_NAND)z+=.024f*smooth(.0f,.65f,-cosf(ang));
      float flute=1+d*((tail?.054f:skirt?.049f:.034f)*sinf(8*ang+.9f*v+.52f*d)+.019f*sinf(12*ang+.91f*d));
      float ripple=d*d*(.006f*sinf(5*ang+v*.63f)+.003f*sinf(9*ang+1.01f));
      auto boxy=[](float f){return f*(1.34f-.34f*f*f);};
      vec3 rim=(l0+r0)*.5f+up*ripple+(side*(boxy(sinf(ang))*w)+front*(boxy(cosf(ang))*z))*flute;
      vec3 anchor=at(x,.045f,bib?.014f:.006f);
      return lerpM(anchor-up*(d*fall),rim,smooth(0,.39f,d));
    };
    const vec3 c=bib?lerpM(shell,tape,job==49?.8f:.44f):skirt&&!longCut?legCol:base;
    const int count=bib?seg/2:closeUp?32:seg;
    const Finish liner=fabric(lerpM(ink,tape,.23f),5);
    lcPanel(m,expert?12:closeUp?7:distant?2:4,count,edgeAt,fabric(c,bib?1:fab),1,{open*2.f,fall},distant?nullptr:&liner);
    if(!distant){
      lcCord(m,count,[&](float x){return edgeAt(.011f,x);},.004f,gang?fibre:S(c*.58f,M_CLOTH),5);
      if(closeUp&&(open<.5f))for(float x:{0.f,1.f})
        lcCord(m,10,[&](float h){return edgeAt(h,x);},.0038f,tail?led:S(tape,M_CLOTH),5);
    }
    if(closeUp&&!bib){
      // A laid-on guard at the hem, side vents and slanted welt pockets.
      auto sewn=[&](float h,float u,float rise){
        vec3 p=edgeAt(h,u);
        return p+norm(projPlane(p-pv,up))*rise;
      };
      auto guard=[&](float h,float u){
        float width=tail?.079f:skirt?.112f:.128f;
        return sewn(.016f+width*h,u,.005f);
      };
      lcPanel(m,3,count,guard,fabric(lerpM(c,shell,.49f),tail?4:5),1,{open*2.f,fall*.1f});
      if(expert)lcCord(m,count,[&](float u){return guard(1,u);},.0016f,S(lerpM(c,contrast,.33f),M_CLOTH),4);
      for(float o:{-1.f,1.f}){
        float t0=.5f+o*.263f;
        lcCord(m,11,[&](float h){return sewn(h,t0+o*.016f*h,.0031f);},.002f,S(c*.55f,M_CLOTH),4);
        if(fall>.235f){
          auto welt=[&](float h,float x){
            float v0=.5f+o*(.31f+x*.121f);
            return sewn(.603f+.164f*x+.055f*h,v0,.008f+.003f*sinf(h*PI));
          };
          lcPanel(m,3,7,welt,fabric(lerpM(c,shell,.6f),fab),o,{.15f,.022f});
          lcCord(m,8,[&](float x){return welt(1.f,x);},.0022f,gang?metal:black,5);
        }
      }
    }
    if(closeUp&&bib){
      auto pocket=[&](float h,float w){return edgeAt(h*.32f+.46f,.19f+.62f*w)+hf*(.010f+.007f*sinf(w*PI));};
      lcPanel(m,5,8,pocket,fabric(c*.74f,1),1,{.169f,.111f});
      lcCord(m,8,[&](float u){return pocket(1,u);},.004f,S(contrast,M_CLOTH));
    }
  }
  void lapels() {
    const bool tie=(l.wear&WR_TIE)||t==Peak, warm=t==Duster||t==Parade||crew==3;
    float lo=t==Tux?.117f:warm?.254f:.183f;
    stripe(0,0,lo,.506f,.012f,.167f,.004f,fabric(warm?shell:chalk,0));
    if(tie){
      stripe(0,0,lo+.018f,.459f,.04f,.018f,.009f,fabric(tape,5));
      if(closeUp){
        for(int k=0;k<5;k++) {
          float h=.354f+k*.018f;
          stripe(0,0,h,h+.003f,.023f,.023f,.012f,fabric(lerpM(tape,chalk,.4f),5),.012f);
        }
        // The shirt band wraps the neck itself. It cannot end at two points
        // on the torso directly under the jaw.
        const vec3 side=norm(cross(sf,nu));
        auto shirt=[&](float h,float u){
          float r=(l.fem?.067f:.073f)+.005f*(1.f-h);
          vec3 tip=nk+nu*.011f+(sf*cosf(u*TAU)+side*sinf(u*TAU))*r;
          // Tuck the shirt under the collar stand on the sides and back.
          // Otherwise it crosses the shoulder above the notch of the lapel.
          float front=smooth(.68f,.938f,cosf(u*TAU));
          vec3 foot=at(u,.448f,lerpM(-.035f,.005f,front));
          vec3 neck=nk+nu*.007f;
          return lerpM(foot,lerpM(neck,tip,.925f+.075f*front),h);
        };
        lcPanel(m,5,24,shirt,fabric(warm?shell:chalk,5),1,{.43f,.080f},&black);
        auto knot=[&](float h,float u){
          float x=(u-.5f)*lerpM(.021f,.047f,h);
          // Lap the knot over the blade below the folded stand, including
          // when the suit bends at the chest.
          float y=.432f+.002f*fabsf(2*u-1);
          return lerpM(at(x,y,.017f),shirt(.945f,x)+sf*.005f,h)+sf*(.009f*sinf(PI*u)+.004f*sinf(h*PI));
        };
        lcPanel(m,7,9,knot,fabric(accent,5),1,{.047f,.053f},&black);
        lcCord(m,9,[&](float u){return knot(1.f,u);},.0021f,fabric(tape,5),5);
      }else stripe(0,0,.446f,.482f,.016f,.040f,.012f,fabric(accent,4));
      if(closeUp)stripe(0,0,.334f,.340f,.032f,.032f,.012f,metal,.005f);
    }
    for(float side:{-1.f,1.f}){
      auto leaf=[&](float h,float u) {
        float notch=.048f*smooth(.0f,.65f,h)-.032f*smooth(.66f,.689f,h)+.016f*smooth(.70f,.74f,h);
        float w=.023f+notch;
        float x=.003f+.08f*h+w*u;
        float highest=.505f-.017f*u;
        return at(side*x,lerpM(lo-.04f,highest,h)+.006f*sinf(PI*h),.009f+.012f*sinf(u*PI)+.008f*sinf(h*PI));
      };
      lcPanel(m,expert?20:closeUp?11:4,closeUp?5:2,leaf,fabric(warm?base*1.27f:shell,4),side,{.063f,.30f},closeUp?&black:nullptr);
      if(closeUp){
        lcCord(m,18,[&](float h){return leaf(h,.01f);},.0023f,gang?fibre:S(tape,M_CLOTH),5);
        lcCord(m,20,[&](float h){return leaf(h,.987f);},.0019f,S(lerpM(base,shell,.69f),M_CLOTH),4);
        if(expert)lcCord(m,16,[&](float h){return leaf(.12f+h*.83f,.84f);},.00095f,
                        S(lerpM(base,contrast,.37f),M_CLOTH),4);
        // A softly turned shirt collar closes over the shoulder line.
        if(tie){
          auto point=[&](float h,float u){
            float angle=side*(.024f+.128f*u)*TAU;
            vec3 tip=nk+nu*.012f+(sf*cosf(angle)+norm(cross(sf,nu))*sinf(angle))*(l.fem?.070f:.076f);
            vec3 corner=at(side*(.042f+.021f*u),.414f+.040f*u,.021f);
            return lerpM(corner,tip,h)+sf*(.01f*sinf(h*PI));
          };
          lcPanel(m,7,7,point,fabric(warm?base:chalk,5),side,{.063f,.086f},&black);
        }
      }
      if(t==Parade&&closeUp)for(int k=0;k<4;k++)pin(side*(.049f+k*.004f),.088f+k*.057f,.008f,metal);
    }
    if(closeUp){
      stripe(.118f,.118f,.337f,.356f,.068f,.070f,.007f,fabric(shell),.011f);
      stripe(.135f,.135f,.355f,.368f,.031f,.029f,.009f,fabric(contrast),-.003f);
      pin(-.091f,.384f,.009f,metal,.027f);
    }
  }
  void collar() {
    bool halo=t==Orison||crew==3, hood=plump||l.hatT==5||t==Oilskin, rib=t==PitJersey||t==Scrub,
      flare=halo||t==Stage||t==Motor||crew==1||t==Duster, high=hood||flare||work||t==Slipstream||id==9;
    int count=expert?30:closeUp?18:distant?7:10;
    float extent=halo?.385f:hood?.406f:suit?.376f:rib?.5f:t==Pressure?.48f:.439f;
    const vec3 side=norm(cross(sf,nu));
    auto lip=[&](float a0,float b,float extra=0.f) {
      float turn=lerpM(.5f-extent,.5f+extent,b);
      float angle=turn*TAU;
      float delta=a0;
      float ca=cosf(angle),sa=sinf(angle), rear=(1-ca)*.5f;
      float open=hood?.084f:halo?.066f:flare?.049f:rib?.013f:.024f;
      float rad=(l.fem?.061f:.070f)+open*delta*(hood?.38f+.85f*rear:.68f+.32f*rear)
                  +.006f*sinf(a0*PI)+extra;
      float y=halo?.018f+.087f*rear:hood?-.031f+.081f*rear:
             high?.008f+.054f*rear:suit?.006f+.029f*rear:rib?-.016f+.027f*rear:.014f+.026f*rear;
      vec3 tip=nk+sf*(rad*ca-.013f)+side*(rad*sa*1.06f)+nu*y;
      if(hood)tip-=sf*(rear*.05f);
      return lerpM(at(turn,rib?.478f:.447f,.004f),tip,delta)+nu*(.008f*sinf(a0*PI));
    };
    const Finish fold=fabric(hood?lerpM(base,tape,.22f):rib?shell:base,halo?4:fab);
    lcPanel(m,closeUp?5:2,count,[&](float h,float u){return lip(h,u);},fold,1,{.70f,.10f},distant?nullptr:&black);
    if(distant)return;
    const Finish rimFinish=halo||crew==1?metal:S(hood?base:tape,M_CLOTH);
    const float radius=hood?.011f:halo?.007f:.004f;
    const bool lit=halo||crew==1||t==Stage||t==Pressure||crew==2||t==Motor||t==Slipstream;
    if(closeUp){
      // A continuous rolled rim avoids the little wedge gaps between short
      // pipe segments in profile. The light is inlaid along its outer wall.
      vec3 core[33],radial[33],across[33],tangent[33];
      for(int k=0;k<=count;k++)core[k]=lip(1,k/(float)count);
      for(int k=0;k<=count;k++){
        vec3 d=norm(core[std::min(count,k+1)]-core[std::max(0,k-1)]);
        tangent[k]=d;
        radial[k]=perpendicular(projPlane(core[k]-nk,nu),d);
        across[k]=norm(cross(radial[k],d));
      }
      auto hem=[&](float h,float u,float rise){
        int i=std::min(count,int(h*count+.5f));
        return core[i]+(radial[i]*cosf(TAU*u)+across[i]*sinf(TAU*u))*(radius+rise);
      };
      lcPanel(m,count,expert?10:7,[&](float h,float u){return hem(h,u,0.f);},rimFinish,1,{.061f,.65f});
      if(!rib)for(int k:{0,count}){
        vec3 d=tangent[k]*(k?.0016f:-.0016f);
        band(core[k],core[k]+d,radius,radius*.92f,black,10);
      }
      if(lit)lcPanel(m,count,3,[&](float h,float u){
        return hem(h,lerpM(-.035f,hood?.051f:.12f,u),.0008f);
      },led,1,{.006f,.65f});
    }else{
      lcCord(m,count,[&](float u){return lip(1,u);},radius,rimFinish,4);
      if(lit)lcCord(m,count,[&](float u){return lip(hood?.77f:.84f,u,hood?.010f:.006f);},.0033f,led);
    }
    if(closeUp){
      if((l.wear&WR_SCARF)&&!halo&&!law&&!vest&&!gang){
        // A double-wrapped stole. Two unequal drapes meet the stand collar.
        for(int k=0;k<2;k++){
          auto foldAt=[&](float h,float u){
            float x=(u-.5f)*.222f;
            float y=.413f-.018f*k+.047f*h+.043f*(2*u-1)*(2*u-1);
            return at(x,y,.030f+.009f*k+.006f*sinf(h*PI));
          };
          lcPanel(m,5,14,foldAt,fabric(lerpM(base,tape,k?.55f:.38f),2),1,{.213f,.051f},&black);
          if(k)lcCord(m,14,[&](float u){return foldAt(.14f,u);},.0017f,S(tape,M_CLOTH),5);
        }
      }
      if(halo) {
        // Decades-old induction pickup above the broad shoulder mantle.
        lcCord(m,24,[&](float u){return lip(1,.17f+u*.66f,.019f)+nu*.014f;},.0055f,metal);
        for(float u:{.17f,.27f,.73f,.83f}){
          vec3 b=lip(1,u,.019f)+nu*.014f;
          band(lip(.71f,u),b,.008f,.005f,black);
          m.st=led;m.ball(b,{.008f,.007f,.008f},6,4);
        }
      }
      for(float o:{0.f,1.f}){
        if(!rib)lcCord(m,6,[&](float h){return lip(h,o);},.003f,flare?steel:black,5);
        if(hood&&(t==Pullover||t==College||t==Patch)){
          auto cord=[&](float h) {
            float x=(o?-.1f:.1f)*(1.02f+.15f*sinf(h*PI));
            vec3 end=at(x,lerpM(.462f,o?.268f:.223f,h),.024f);
            return lerpM(lip(.37f,o,.006f),end,smooth(0,.15f,h));
          };
          lcCord(m,15,cord,.0029f,S(contrast,M_CLOTH),5);
          band(cord(.93f),cord(1.f),.0042f,.0045f,metal,6);
        }
      }
    }
  }
  void pocket(float side,float h,bool tag) {
    const float centre=side*.088f;
    auto sidePocket=[&](float t0,float u) {
      float b=(u-.5f)*.099f*(1.f-.09f*smooth(.29f,.01f,t0));
      return at(centre+b,h+t0*.087f+.01f*b*10.f*side,.011f+.007f*sinf(PI*t0)*sinf(PI*u));
    };
    lcPanel(m,closeUp?5:2,closeUp?6:2,sidePocket,fabric(base*.79f,fab),1,{.092f,.084f});
    if(!closeUp)return;
    stripe(centre,centre,h+.068f,h+.094f,.092f,.10f,.017f,fabric(shell,4),side*.009f);
    if(tag){
      auto label=[&](float h0,float u){
        float x=.35f+.54f*u;
        vec3 n;
        at(centre+(x-.5f)*.099f,h+.033f,0,&n);
        return sidePocket(.27f+.22f*h0,x)+n*.0032f;
      };
      lcPanel(m,3,6,label,fabric(tape,1),1,{.057f,.02f});
      if(expert)for(int i=0;i<4;i++){
        float x=.12f+.092f*i;
        vec3 n;
        at(centre,h+.033f,0,&n);
        band(label(.19f,x)+n*.001f,label(i==3?.6f:.83f,x)+n*.001f,.0011f,.0011f,black,4,false);
      }
    }
    for(float s:{-.033f,.033f})pin(centre+s,h+.081f,.0044f,metal,.021f);
  }

  void armour() {
    // Radially fitted segmented plate carrier; the sidewalls follow the wearer
    // instead of intersecting the arm when the weapon comes up.
    auto panel=[&](float h,float u){
      float z=2*u-1.f, x=z*(.154f-.048f*smooth(.5f,1.f,h));
      float y=.137f+.277f*h+fabsf(z)*(.041f-.048f*h);
      return at(x,y,.014f+.018f*(1.f-z*z));
    };
    lcPanel(m,closeUp?10:4,closeUp?12:5,panel,S(lerpM(base,ink,.40f),M_PLAIN,.49f),1,{.315f,.286f},closeUp?&black:nullptr);
    if(distant)return;
    // Watch plate rows are fitted by watchTorso. Keep the underlying
    // carrier and webbing, avoiding two sets of rigid plates in one volume.
    if(!watchPost())for(int k=0;k<3;k++){
      auto plate=[&](float h,float u){
        float z=u*2-1;
        float h0=.028f+.216f*k+h*.186f;
        return panel(h0,u*.91f+.045f)+sf*(.014f-.006f*z*z)-nu*(.010f*z*z);
      };
      lcPanel(m,closeUp?4:2,closeUp?10:5,plate,S(lerpM(base,ink,.28f),M_PLAIN,.41f),1,{.25f,.062f},closeUp?&black:nullptr);
      if(closeUp)lcCord(m,10,[&](float u){return plate(.12f,u);},.003f,black,4);
    }
    for(float side:{-1.f,1.f}){
      stripe(.155f*side,.110f*side,.126f,.444f,.052f,.047f,.029f,S(shell,M_PLAIN,.37f),-.022f*side);
      stripe(.142f*side,.121f*side,.275f,.398f,.012f,.008f,.034f,fibre,-.01f*side);
    }
    if(law){
      const Finish ceramic=S(glass?0x14151d:id==9?0x30445e:0x192a42,M_METAL,.31f,0,.49f);
      for(float o:{-1.f,1.f}){
        auto half=[&](float h,float u){
          float z=(.026f+u*.88f)*o;
          float y=.105f+h*.819f+fabsf(z)*(.14f-.173f*h);
          return panel(y,z*.5f+.5f)+sf*(.019f-.009f*z*z+.008f*sinf(PI*h));
        };
        lcPanel(m,closeUp?8:3,closeUp?9:4,half,ceramic,o,{.16f,.24f},&black);
        for(int i=0;i<3;i++){
          auto rib=[&](float u){return half(.10f+i*.182f+.08f*u,u);};
          lcCord(m,closeUp?8:3,rib,.0046f,i==2&&glass?led:edge,5);
          if(closeUp)lcCord(m,8,[&](float u){return rib(u)-nu*.007f;},.003f,black,4);
        }
        if(closeUp)for(float t:{.09f,.89f})crossPin(half(.73f,t),sf,.0047f,false);
      }
    }
    if(!closeUp)return;
    vec3 n;vec3 p=at(-.053f,.371f,watchPost()?.061f:.038f,&n);
    vec3 y=perpendicular(nu,n);
    m.X=frame(n,y,cross(n,y),p);
    // Offset body camera with a shutter surround and recording lamp.
    rect({0,0,0},{.017f,.037f,.029f},enamel);
    band({.015f,.009f,0},{.025f,.009f,0},.016f,.013f,steel);
    band({.025f,.009f,0},{.026f,.009f,0},.011f,.011f,S(0x191b2e,M_METAL,.12f,0,.8f));
    rect({.018f,-.020f,.010f},{.002f,.003f,.009f},led,0);
    if(watchPost()){
      // Lens shroud, optical aperture, vent grille and tally indicator.
      band({.026f,.009f,0},{.027f,.009f,0},.0083f,.008f,black,14);
      band({.027f,.009f,0},{.028f,.009f,0},.0063f,.0057f,S(0x13457a,M_METAL,.092f,0,.91f),14);
      band({.017f,-.020f,-.013f},{.019f,-.020f,-.013f},.0031f,.0031f,S(0xff5246,M_GLOW,.21f,.4f),9);
      for(int i=0;i<5;i++)rect({.017f,-.028f,(i-2)*.007f},{.0009f,.0014f,.002f},edge,0);
      if(expert)for(float s0:{-1.f,1.f})for(float s1:{-1.f,1.f})
        band({.016f,.028f*s0,.021f*s1},{.018f,.028f*s0,.021f*s1},.0016f,.0016f,steel,6);
    }
    m.X=mat4();
    if(watchPost())return;
    p=at(.054f,.367f,.038f,&n);y=perpendicular(nu,n);
    m.X=frame(n,y,cross(n,y),p);
    if(law){
      auto crestLayer=[&](float x,float a,Finish f){
        m.st=f;
        vec3 u{x,.028f*a,.024f*a},v{x,-.009f*a,.019f*a},tip{x,-.032f*a,0};
        m.quad({x,u.y,-u.z},{x,v.y,-v.z},v,u);
        m.quad({x,v.y,-v.z},tip,tip+vec3{0,0,.0001f},v);
      };
      crestLayer(.009f,1,steel);crestLayer(.010f,.82f,enamel);
      for(float s:{-1.f,1.f})for(float y:{.013f,.001f})
        band({.012f,y,0},{.012f,y-.008f,s*.014f},.0026f,.002f,led);
      m.X=mat4();return;
    }
    m.st=S(0xd0a250,M_METAL,.27f,0,.73f);
    m.ball({},{.008f,.031f,.024f},9,6);
    band({.005f,0,0},{.009f,0,0},.014f,.014f,black);
    for(int i=0;i<3;i++)rect({.010f,.008f*(i-1),0},{.001f,.002f,.004f+.003f*i},i?steel:led,0);
    m.X=mat4();
  }
  void crest() {
    // Crew emblems in edge piping; paired strokes distinguish them even
    // under lighting which washes out the base dye. Repeated on the back.
    const bool rear=crew!=2&&crew!=5&&id!=15;
    auto stroke=[&](float x,float y,float a_,float b,float w,Finish f){
      stripe(x,a_,y,b,w,w,.016f,f);
      if(rear&&!distant)stripe(.5f-x,.5f-a_,y,b,w,w,.013f,f);
    };
    switch(crew){
      case 0:
        // Heat-pressed racing chevrons, no. of bars denotes the cut.
        for(int i=0;i<1+v;++i)for(float s:{-1.f,1.f})
          stroke(s*.009f,.258f+i*.039f,s*.154f,.342f+i*.039f,i?.029f:.054f,i==0?led:S(i==2?contrast:tape,M_PLAIN,.33f));
        break;
      case 1:
        for(int k=0;k<3;k++) {
          const float p=.045f+k*.024f;
          stroke(-p,.282f+k*.018f,.018f-k*.044f,.397f,.014f,k==0?led:metal);
        }
        break;
      case 2:
        for(int k=0;k<2;k++){
          float dx=k*.051f-.039f;
          stroke(-.116f+dx,.285f,.06f+dx,.411f,k?.025f:.044f,k?fibre:led);
        }
        break;
      case 3:{
        int n=distant?7:closeUp?24:12;
        auto arc=[&](float h,float u){
          float theta=h*PI*1.73f+.425f;
          return at(.5f+(.087f+u*.010f)*cosf(theta),.309f+(.078f+u*.010f)*sinf(theta),.013f);
        };
        lcPanel(m,n,1,arc,led,1,{.009f,.45f},&black);
        stroke(0,.229f,0,.389f,.012f,metal);
        for(float s:{-1.f,1.f})stroke(.027f*s,.25f,.038f*s,.357f,.009f,fibre);
        break;
      }
      case 4:
        for(int k=0;k<3;k++) {
          float x=.040f*k-.084f;
          stroke(x,.237f-.013f*k,x+.086f,.341f+.025f*k,.027f,k==1?led:S(k?contrast:chalk,M_PLAIN));
        }
        break;
      case 5:
        for(float s:{-1.f,1.f}){
          stroke(.09f*s,.205f,.045f*s,.397f,.032f,metal);
          stroke(.026f*s,.253f,.017f*s,.366f,.013f,led);
        }
        break;
    }
  }
  void pack() {
    if(l.lcSeated)return; // no cargo through a bucket seat
    // Retain a socket behind the new shell for the district props assembled
    // by StreetCast::props (rolled tarp, air pack, batteries, herb rack...).
    const bool jet=crew==2||id==7, tank=crew==5||job==55, sling=id==15||l.bag==4,
      load=jet||tank||l.bag==1||sling||id==5||id==11||(crew==4&&v==1);
    if(!load)return;
    const float h=tank?.164f:jet?.141f:sling?.089f:.159f,
       width=tank?.114f:jet?.144f:sling?.119f:.127f, d=sling?.047f:.067f;
    const vec3 side=cross(sf,nu);
    const vec3 axis=sling?norm(nu+side*.49f):nu;
    const vec3 centre=ch-sf*(.109f*size+(plump?.033f:.017f)+d*.74f)-nu*(sling?.163f:.071f);
    const vec3 trim=gang||tank?shell:med?chalk:l.bagC;
    m.X=frame(sf,axis,cross(sf,axis),centre);
    if(distant){
      rect({},{d,h,width},S(trim,M_PLAIN));
      m.X=mat4();return;
    }
    // A soft-sided bulb with different end caps rather than a hard cubic bag.
    HAL::Ring sections[7];int count=0;
    for(vec3 s: {vec3{-1,.48f,.64f},vec3{-.94f,.84f,.87f},vec3{-.77f,1,1},
                vec3{.34f,1,1},vec3{.78f,.89f,.97f},vec3{.94f,.64f,.82f},vec3{1,.24f,.56f}}){
      sections[count++]={{s.x*.012f,h*s.x,0},{d*s.y,0,0},{0,0,width*s.z},trim*(s.x<-.8f?.7f:1),tank?M_PLAIN:M_CLOTH};
    }
    m.st={};m.loft(sections,count,expert?16:closeUp?11:7,true,.66f);
    if(tank||jet){
      // Heat exchanger blades, or individual memory cylinders with twist locks.
      for(int k=-1;k<=1;k++){
        vec3 p={-d,-.032f,k*.060f};
        band(p-vec3{0,h*.54f,0},p+vec3{0,h*.74f,0},.032f,.032f,tank?metal:enamel);
        band(p+vec3{0,h*.72f,0},p+vec3{0,h*.97f,0},.032f,.023f,edge);
        band(p+vec3{0,h*.38f,0},p+vec3{0,h*.45f,0},.033f,.033f,led);
        if(closeUp)for(int i=0;i<(tank?5:1);i++){
          float y=i*.016f-h*.42f;
          band(p+vec3{0,y,0},p+vec3{0,y+.008f,0},.034f,.036f,black);
        }
      }
    } else{
      rect({-d,-h*.23f,0},{d*.36f,h*.48f,width*.76f},S(trim*.76f,M_CLOTH),.016f);
      rect({-d*1.33f,h*.074f,0},{.004f,.007f,width*.64f},gang||id==5?led:S(tape,M_PLAIN),0);
      if(closeUp)for(float z:{-.82f,.82f}){
        rect({-d*.81f,0,z*width},{.007f,h*.79f,.012f},black);
        rect({-d*.88f,-.031f,z*width},{.007f,.019f,.017f},metal);
      }
    }
    m.X=mat4();
  }
  void fittings() {
    if(harness||id==5||id==11||l.wear&WR_CAMERA||job==55){
      const bool single=crossBody||id==5, camera=(l.wear&WR_CAMERA)!=0;
      const float w=camera?.013f:forge?.045f:single?.040f:.028f;
      for(float o:{-1.f,1.f}){
        if(single&&o>0)continue;
        float foot=single?-.201f:camera?.029f:.178f, top=.129f;
        auto harnessAt=[&](float h,float x){
          float start=camera?.194f:single?.04f:.126f;
          float y=lerpM(start,.472f,h);
          float drift=lerpM(foot,top,single?h:smooth(.12f,1.f,h));
          return at(o*drift+(x-.5f)*w,y,vest?.044f:(single?.029f:.017f)+.002f*sinf(x*PI));
        };
        lcPanel(m,closeUp?16:distant?4:7,closeUp?4:2,harnessAt,fabric(forge?ink:shell,4),1,{w,.41f});
        if(closeUp){
          if(!camera){
            // Lower webbing turns around the ribs to the backplate.
            float dir=single?-o:o;
            auto web=[&](float h,float u){
              float x=dir*lerpM(fabsf(foot),.427f,h);
              float y=lerpM(single?.04f:.126f,.153f,h)+(u-.5f)*w*dir;
              vec3 end=at(x,y,lerpM(vest?.044f:single?.029f:.017f,.012f,h));
              return lerpM(harnessAt(0,u),end,smooth(0.f,.22f,h));
            };
            lcPanel(m,14,3,web,fabric(forge?ink:shell,4),-1.f,{w,.26f});
          }
          for(float edge0:{0.f,1.f}){
            lcPanel(m,16,1,[&](float h,float u){
              return harnessAt(h,edge0)-norm(harnessAt(h,edge0)-lerpM(pv,ch,h))*(u*.012f);
            },black,edge0?1.f:-1.f,{.012f,.38f});
            lcCord(m,16,[&](float h){return harnessAt(h,edge0);},.0018f,edge0?black:S(tape,M_PLAIN),4);
          }
          if(expert&&!camera)lcCord(m,16,[&](float h){return harnessAt(h,.85f);},
             .0012f,S(lerpM(base,contrast,.48f),M_CLOTH),4);
          if(!camera) {
            vec3 c=harnessAt(.68f,.50f);
            vec3 y=norm(harnessAt(.73f,.5f)-harnessAt(.61f,.5f));
            vec3 z=perpendicular(harnessAt(.68f,1)-harnessAt(.68f,0),y);
            m.X=frame(cross(y,z),y,z,c);
            rect({.003f,0,0},{.006f,.023f,w*.61f},metal,.004f);
            rect({.009f,0,0},{.003f,.013f,w*.48f},black,0);
            rect({.013f,0,0},{.001f,.004f,w*.42f},fibre,0);
            m.X=mat4();
          }
        }
      }
      if(camera&&!distant){
        m.X=frame(sf,nu,cross(sf,nu),at(0,.205f,.036f));
        rect({},{.029f,.038f,.067f},enamel,.009f);
        band({.024f,0,0},{.068f,0,0},.030f,.033f,metal);
        band({.067f,0,0},{.072f,0,0},.028f,.027f,S(0x27425d,M_METAL,.11f,0,.71f));
        rect({.029f,.022f,.046f},{.002f,.005f,.011f},led,0);
        m.X=mat4();
      }
    }
    if(!distant&&(field||id==15||chrome||l.wear&(WR_BELT|WR_POUCH))){
      belt(.065f,vest?.054f:.038f,black,.012f);
      if(closeUp){
        for(int i=-2;i<=2;++i){
          float x=i*.091f;
          vec3 n,p=at(x,.064f,.021f,&n);
          vec3 y=perpendicular(up,n);
          m.X=frame(n,y,cross(n,y),p);
          if(i&&((std::abs(i)==2)||id==15||law||l.wear&WR_POUCH)){
            rect({.012f,-.026f,0},{.022f,.058f,.034f},S(shell,M_CLOTH),.011f);
            rect({.033f,.006f,0},{.007f,.027f,.035f},enamel);
            rect({.041f,.005f,0},{.003f,.011f,.007f},i==1?fibre:metal,0);
          } else {
            rect({},{.006f,.023f,i?.010f:.032f},i?S(base,M_CLOTH):metal,.003f);
            if(!i)rect({.006f,0,0},{.002f,.013f,.024f},enamel,0);
          }
          m.X=mat4();
        }
      }
    }
    if(med&&!distant){
      // Split porcelain triage unit and a turquoise pulse rail.
      vec3 n,p=at(.083f,.348f,.025f,&n),y=perpendicular(nu,n);
      m.X=frame(n,y,cross(n,y),p);
      rect({},{.014f,.051f,.047f},S(chalk,M_PLAIN,.34f),.010f);
      rect({.015f,0,0},{.002f,.039f,.034f},S(0x194243,M_PLAIN,.28f),0);
      for(int i=0;i<6;i++)rect({.018f,0,.009f*(i-2.5f)},{.001f,i==2?.025f:i==3?.014f:.006f,.002f},led,0);
      m.X=mat4();
    }
    if(work&&!distant)for(float o:{-1.f,1.f}){
      stripe(o*.12f,o*.104f,.369f,.435f,.053f,.057f,.026f,S(tape,M_PLAIN,.41f),.015f*o);
      stripe(o*.12f,o*.11f,.393f,.410f,.053f,.058f,.030f,steel,.016f*o);
    }
    if(id==15&&!distant)for(int n=0;n<3;n++) {
      vec3 p=at(.085f-.026f*n,.16f+n*.035f,.032f);
      vec3 d=norm(up+hr);
      band(p-d*.036f,p+d*.030f,.012f,.012f,enamel);
      band(p+d*.030f,p+d*.039f,.012f,.010f,led);
    }
    if(id==16&&closeUp){
      for(int k=0;k<2;k++)lcCord(m,12,[&](float h){
        return at(.105f*(2*h-1),.473f-(.086f+.024f*k)*sinf(h*PI),.032f);
      },k?.002f:.003f,k?fibre:steel,5);
    }
    if(closeUp&&(id==5||job==26||job==42||t==Clinic)){
      float offset=med?-.109f:.094f;
      stripe(offset,offset,.277f,.354f,.052f,.052f,.020f,S(chalk,M_PLAIN));
      for(int k=0;k<4;k++){
        float y=.283f+.009f*k;
        stripe(offset,offset,y,y+.003f,.033f,.033f,.023f,black);
      }
      stripe(offset,offset,.318f,.344f,.04f,.04f,.024f,S(tape,M_PLAIN));
    }
  }

#include "underline/Clubwear.inc"
#include "WatchTailor.inc"
  void torsoPiece() {
    // All fittings below share one copy of this surface, including its folds.
    // It is rebuilt from the pelvis every pose. Separate arm jobs do not
    // require pre-populated trunk data left behind by a previous person.
    sk.fab=distant?-1:fab;sk.seed=(npcKey(l)%63)*.17f;sk.fine=expert?2:1;
    Sec g[40];
    const float spineScale=clampf(len(ch-pv)/.36f,.81f,1.20f),neckScale=clampf(len(nk-ch)/.145f,.81f,1.20f);
    float volume=plump?.031f:forge?.024f:t==Blouson||vest?.021f:work?.017f:suit?.013f:
       t==Stage||t==PitJersey||t==Slipstream?.008f:.015f;
    float waist=suit?.92f:t==Stage?.81f:t==Smock?1.12f:t==Blouson?.96f:.99f;
    auto row=[&](float h,float add,float gain){
      const float mix=smooth(0,.35f,h), top=smooth(.41f,.510f,h);
      vec3 r=norm(lerpM(hr,sr,mix)), f=norm(lerpM(hf,sf,mix)), w=torso(h,l.fem);
      float dy=slopeUp(h), extra=(volume+add)*(1.f-.79f*top);
      vec3 p=h<.36f?pv+up*(h*spineScale):ch+nu*((dy-.36f)*neckScale)-f*neckBack(dy);
      float thickness=size+(1-size)*top*.74f;
      float shape=1+(waist-1.f)*sinf(PI*sat(h/.34f));
      float width=w.x*shape*thickness+extra;
      if(h<.08f)width=std::max(width,.165f*size+.006f);
      if(h>.3f)width+=smooth(.3f,.428f,h)*(1-top)*(suit?.018f:work?.012f:.006f);
      float belly=l.belly*.084f*expf(-65*(h-.128f)*(h-.128f));
      Sec b={p,r*width,f-nu*neckTilt(dy),w.y*thickness+extra+belly,w.z*thickness+extra,base*gain,M_CLOTH};
      b.fold=(work?.20f:plump?.39f:.28f)*(.66f+1.25f*smooth(.28f,.040f,h));
      b.two=(l.fem?(suit?.018f:.021f):.008f)*expf(-194*(h-.324f)*(h-.324f));
      b.sq=(vest||forge?.34f:plump?.22f:suit?.07f:.12f)*(1-top);
      station[rows]=h;g[rows++]=b;
    };
    float hem=(t==Blouson||t==Motor||t==PitJersey)?.005f:t==Stage?.009f:plump?-.047f:longCut?-.014f:-.028f;
    row(hem,-.005f,.76f);
    if(!distant)row(hem+.017f,-.004f,.87f);
    if(t==Quilt&&!distant){
      for(int k=0;k<6;k++){
        float p=.005f+.072f*k;
        row(p,-.007f,.74f);row(p+.029f,.007f,1.04f);row(p+.057f,.003f,.91f);
      }
    }else{
      if(!distant)row(.055f,plump?.009f:.001f,1);
      if(closeUp){
        row(.083f,plump?.004f:-.002f,.89f);
        row(.106f,plump?.013f:t==Blouson?.014f:.003f,.98f);
      }
      row(.145f,plump?.010f:t==Blouson?.015f:0,1.0f);
      if(closeUp)row(.177f,plump?.009f:t==Blouson?.011f:.002f,.97f);
      if(!distant)row(.216f,plump?.009f:0,1);
      if(closeUp)row(.26f,plump?.006f:.001f,1.014f);
      row(.308f,.002f,1.06f);
      if(closeUp)row(.355f,0,1.02f);
      row(.402f,0,1);
    }
    if(!distant)row(.44f,0,.98f);
    row(.464f,-.002f,.96f);
    if(!distant)row(.484f,.001f,1);
    row(.514f,.001f,.57f);
    sk.lap=closeUp?3:0;sk.ll=.19f;sk.lr=.097f*legScale;
    for(int q=0;q<2;q++){
      sk.la[q]=j[q?J_HIPR:J_HIPL];sk.ld[q]=norm(j[q?J_KNR:J_KNL]-sk.la[q]);
      if(kit.cut&(q?GB_LEGR:GB_LEGL))sk.ld[q]=-up;
    }
    sk.tube(g,rows,seg,1,1);
    sk.lap=0;sk.fine=1;
    coat();
    if(suit)lapels();
    if(vest)armour();
    if(t==Apron) {
      auto bib=[&](float h,float u){
        float w=lerpM(.151f,.091f,h),x=(u*2-1)*w;
        return at(x,.012f+h*.360f-.025f*h*fabsf(u-.5f),.010f+.003f*sinf(u*PI*3));
      };
      vec3 dye=lerpM(shell,tape,.44f);
      lcPanel(m,closeUp?15:6,closeUp?13:5,bib,fabric(dye,1),1,{.25f,.36f});
      if(!distant){
        for(float o:{-1.f,1.f}){
          stripe(o*.078f,o*.141f,.344f,.480f,.026f,.024f,.014f,fabric(dye,1));
          if(closeUp)pin(o*.079f,.354f,.009f,metal,.018f);
        }
        stripe(0,0,.27f,.321f,.103f,.103f,.018f,fabric(shell));
        for(int k=0;k<3;k++)stripe(-.029f+k*.024f,-.021f+.024f*k,.281f,.315f,.009f,.009f,.022f,k==0?led:steel);
      }
    }
    if(t==Stage||t==PitJersey||t==Slipstream||t==Motor||t==College||t==Blouson){
      for(float o:{-1.f,1.f}){
        float off=t==Stage?.040f:t==PitJersey?.102f:.129f;
        float dest=t==Motor?.056f:t==Slipstream?.085f:.185f;
        stripe(o*off,o*dest,.064f,.440f,.049f,.077f,.006f,fabric(t==Blouson?contrast:shell,4),-.021f*o);
        stripe(o*(off-.021f),o*(dest-.036f),.061f,.444f,.008f,.009f,.010f,gang||t==Stage?led:S(tape,M_PLAIN));
      }
      if(t==Stage)for(int k=0;k<5;k++) {
        float y=.146f+.046f*k;
        stripe(0,0,y,y+.009f,.108f,.13f,.010f,k&1?steel:led,.022f);
      }
    }
    if(t==Patch||t==Pullover||t==Smock||t==Shell||t==College){
      if(!distant){
        pocket(v?1.f:-1.f,.102f,true);
        if(t!=Patch)pocket(v?-1.f:1.f,.110f,false);
      }
      if(t!=Smock&&t!=Shell)stripe(.026f,-.009f,.247f,.419f,.161f,.212f,.006f,fabric(shell,2),.019f);
    }
    if(!gang&&!suit&&!vest&&t!=Apron&&t!=Stage&&t!=Scrub){
      if(!distant)pocket(v?-.98f:.98f,.290f,true);
      if(expert&&(field||id==10))pocket(v?.98f:-.98f,.286f,false);
    }
    if(!distant){
      if(closeUp&&!vest&&t!=Apron){
        for(float o:{-1.f,1.f}){
          // Dart shaping follows the side seam and continues across the back.
          float x=suit?.152f:.181f;
          stripe(o*x,o*.212f,.001f,.361f,.008f,.016f,.003f,fabric(lerpM(base,shell,.5f),fab));
          stripe(.5f+o*.14f,.5f+o*.095f,.04f,.424f,.013f,.008f,.003f,fabric(lerpM(base,shell,.42f),fab));
          if(expert)stripe(o*(x-.006f),o*.202f,.03f,.335f,.002f,.002f,.004f,fabric(lerpM(base,tape,.48f),5));
        }
      }
      if(!vest&&t!=Apron){
        float x=t==Motor||t==Shell||t==Pressure||t==Orison?.044f:0.f;
        float y=suit?(t==Tux?.08f:.143f):.484f;
        stripe(0,x,.020f,y,.018f,.022f,.005f,fabric(shell,4));
        if(closeUp){
          stripe(0,x,.03f,y,.003f,.004f,.009f,metal);
          pin(x,y-.025f,.006f,steel,.016f);
          if(expert&&!suit)for(int i=1;i<30;i++){
            float z=i/31.f;
            stripe(z*x,z*x,.031f+.40f*z,.033f+.40f*z,.008f,.008f,.010f,edge);
          }
        }
      }
      if((l.wear&WR_VEST)||t==Foundry||t==Pressure){
        belt(.178f,.044f,S(shell,M_PLAIN),.007f);
        belt(.178f,.023f,S(accent,M_PLAIN,.45f),.011f);
      }
      if(plump||t==PitJersey||t==Motor)belt(.033f,.031f,fabric(shell,8),.007f);
    }
    if(paddockLook(l))clubwear();
    if(watchPost())watchTorso();
    if(gang)crest();
    fittings();
    pack();
    collar();
    const vec3 axis=norm(j[J_HEAD]-nk);
    const bool lost=(kit.cut&GB_HEAD)||len2(j[J_HEAD]-nk)>.16f;
    const vec3 y=lost?nu:axis;
    const float radius=l.fem?.051f:.057f;
    const bool coupler=chrome||crew==3;
    const Finish neckFinish=coupler?enamel:S(flesh,M_SKIN,.58f);
    // The full cast portrait has a fitted, sculpted throat. Its animated
    // neck liner should sit inside the skin, never project through the chin.
    const bool portraitNeck=watchPost()&&closeUp&&!lost&&kit.face;
    band(nk-nu*.033f,nk+y*(lost?.035f:.089f),radius*(portraitNeck?.978f:1.14f),radius*(portraitNeck?.76f:.92f),
       neckFinish,portraitNeck?32:closeUp?18:7);
    if(portraitNeck&&suit){
      const vec3 tip=nk+y*.027f;
      band(nk-nu*.042f,tip,radius*1.37f,radius*1.108f,fabric(shell,4),32,false);
      band(tip-y*.005f,tip,radius*1.143f,radius*1.127f,fabric(tape,4),32,false);
    }
    // Knit gasket, seated over the neck opening; narrow at the larynx.
    const bool sealed=vest||work||gang||t==Motor||t==Slipstream||chrome;
    if(sealed) {
      const vec3 bottom=nk-nu*.031f,tip=nk+y*(lost?.022f:.029f);
      band(bottom,tip,radius*1.46f,radius*1.081f,S(shell,M_PLAIN,.56f),closeUp?20:8,false);
      if(closeUp){
        const vec3 axis=norm(tip-bottom);
        band(tip-axis*.012f,tip,radius*1.24f,radius*1.17f,coupler?metal:black,20,true);
        band(tip-axis*.010f,tip-axis*.007f,radius*1.257f,radius*1.239f,coupler||gang?fibre:edge,20,false);
      }
    }
    if(!lost&&closeUp&&(npcAug(l)>0||gang)){
      for(int i=0;i<(coupler?3:1);i++){
        const vec3 p=nk+y*(.031f+.012f*i);
        const float r=radius*(1.09f-.035f*i);
        band(p,p+y*.008f,r,r,coupler?(i==1?edge:metal):enamel,18,false);
      }
    }
  }
  void hold(int q) {
    if((!q&&!l.hold)||(q&&l.bag!=2&&l.bag!=3)||id==15||kit.loose)return;
    const vec3 w=j[q?J_HAR:J_HAL],d=norm(w-j[q?J_ELR:J_ELL]);
    vec3 pm=norm(j[q?J_PMR:J_PML]-w);
    if(fabsf(dot(d,pm))>.96f)pm=restPalm(d,sf,nu,q);
    vec3 x=perpendicular(d,pm);
    if(!q){
      if(distant)return;
      if(l.hold==1){
        m.X=frame(x,-pm,cross(x,-pm),w);
        rect({.070f,-.036f,.009f},{.061f,.008f,.026f},enamel);
        rect({.070f,-.045f,.009f},{.052f,.002f,.021f},S(0x073a45,M_PLAIN,.21f),0);
        if(closeUp)for(int k=0;k<4;k++)rect({.092f-.012f*k,-.047f,.006f},{.002f,.001f,.013f-(k%2)*.005f},led,0);
      }else if(l.hold==3 && l.lcRole==C_SOREL){
        vec3 a0=w+x*.062f+pm*.047f,tip=a0+sf*.025f;
        tip.y=std::min(j[J_SOL].y,j[J_SOR].y);
        vec3 pos=norm(a0-tip);
        band(a0,tip,.014f,.0095f,enamel);
        band(tip,tip+pos*.033f,.017f,.012f,black);
        for(float t0:{.022f,.062f,.681f})band(a0-pos*t0,a0-pos*(t0+.012f),.015f,.015f,insignia());
        band(a0-sf*.059f,a0+sf*.063f,.016f,.020f,insignia());
      }else if(l.hold==2){
        vec3 p=w+x*.062f+pm*.042f,y{0,1,0};
        band(p-y*.057f,p+y*.054f,.028f,.037f,l.lcRole==C_WREN?black:S(chalk,M_PLAIN));
        band(p-y*.036f,p+y*.021f,.031f,.036f,S(tape,M_PLAIN));
        band(p+y*.053f,p+y*.063f,.041f,.039f,black);
      }
    }else{
      const bool case_=l.bag==3;
      const vec3 p=w+x*.077f+pm*.025f;
      vec3 y{0,1,0},f=perpendicular(hf,y);
      m.X=frame(f,y,cross(f,y),p);
      if(!case_&&closeUp){
        // A soft-sided market tote. The wide bottom gathers into a narrower
        // mouth with a folded binding. Preserve the executive hard case.
        HAL::Ring body[8];int index=0;
        for(vec3 slice:{vec3{-.322f,.098f,.045f},vec3{-.315f,.124f,.059f},vec3{-.298f,.135f,.065f},
                        vec3{-.211f,.131f,.061f},vec3{-.148f,.127f,.054f},vec3{-.098f,.132f,.041f},
                        vec3{-.081f,.136f,.039f},vec3{-.074f,.131f,.035f}})
          body[index++]={{0,slice.x,0},{slice.y,0,0},{0,0,slice.z},slice.x>-.09f?shell:l.bagC,M_CLOTH,.76f};
        m.st={};m.loft(body,8,expert?24:16,true,.54f);
        const Finish strap=fabric(lerpM(l.bagC,ink,.61f),4);
        for(float o:{-1.f,1.f})for(float s0:{-1.f,1.f}){
          auto web=[&](float h,float u){
            float x=.072f-.016f*h+(u-.5f)*.018f;
            float y=lerpM(-.31f,-.004f,h);
            float z=.065f-.030f*h*h-.035f*smooth(.747f,1.f,h);
            return vec3{o*x,y,s0*z};
          };
          lcPanel(m,12,3,web,strap,-s0*o,{.018f,.31f},&black);
          vec3 a0=web(.68f,.5f);
          band(a0,a0+vec3{0,0,.005f*s0},.005f,.004f,metal,7);
        }
        band({-.059f,0,0},{.059f,0,0},.010f,.010f,black);
        rect({0,-.193f,0},{.046f,.024f,.063f},S(shell,M_PLAIN),.005f);
        for(float o:{-1.f,1.f})for(int i=0;i<3;i++)
          rect({0,-.18f-.01f*i,o*.064f},{.028f-.006f*i,.002f,.002f},i?metal:fibre,0);
      }else rect({0,-.196f,0},case_?vec3{.191f,.121f,.044f}:vec3{.133f,.126f,.060f},S(l.bagC,case_?M_PLAIN:M_CLOTH,.52f),.019f);
      if(!distant&&(case_||!closeUp)){
        band({-.059f,0,0},{.059f,0,0},.011f,.011f,black);
        for(float o:{-1.f,1.f}){
          band({o*.058f,0,0},{o*.061f,-.091f,0},.007f,.008f,metal);
          if(closeUp)rect({o*.085f,-.193f,0},{.013f,.123f,case_?.046f:.062f},enamel);
        }
        rect({0,-.15f,0},{.063f,.017f,case_?.046f:.062f},case_?metal:S(tape,M_PLAIN));
        if(closeUp&&case_){
          for(float o:{-1.f,1.f}){
            rect({o*.086f,-.089f,0},{.018f,.018f,.046f},metal,.004f);
            rect({o*.086f,-.089f,0},{.009f,.009f,.048f},black,.003f);
          }
          rect({0,-.15f,0},{.048f,.009f,.047f},enamel,.003f);
          rect({.026f,-.15f,0},{.011f,.002f,.048f},fibre,0);
        }
      }
    }
    m.X=mat4();
  }

  void arm(int q) {
    const int root=q?J_SHR:J_SHL;
    const float sign=q?1.f:-1.f;
    const vec3 shoulder=j[root], elbow=j[root+1], wrist=j[root+2];
    const vec3 side=sr*sign, high=norm(shoulder-elbow), lower=norm(elbow-wrist),
       outer=perpendicular(side+sf*.19f,high), outside=perpendicular(side+sf*.19f,lower);
    const bool servo=(l.lcRole==C_WREN&&!q)||(chrome&&!blade&&(paired||q==(job==55||job==57||crew==5?1:int((npcKey(l)>>5)&1)))),
       bare=a.arm==Bare||a.arm==Rolled, short_=bare||servo, padArm=vest||a.arm==Armoured||forge||crew==0||a.arm==Drive,
       glove=vest||work||crew==2||a.arm==Drive||a.arm==Brace||a.arm==Surgeon,
       signal=gang||a.arm==Stripe||a.arm==Patchwork||a.arm==Surgeon||a.arm==Drive;
    const float width=armScale*(plump?1.31f:forge?1.25f:bare?1.13f:work||padArm?1.17f:1.04f);
    const vec3 colour=(a.arm==Patchwork&&q==(v&1))?contrast:t==College?lerpM(chalk,base,.38f):base;
    LSec ls[30];int n=0;
    auto sec=[&](float x,float r,vec3 c,float fold=.23f){
      ls[n++]={x,r*width,1.02f,1,c,M_CLOTH,fold};
    };
    sk.rooted=!kit.loose;
    sk.root=ch+nu*.05f+side*.082f;
    sk.side=q;sk.elbow=.18f;sk.seed=(npcKey(l)%63)*.21f+q*1.17f;
    sk.fab=distant?-1:fab;
    if(sk.rooted){
      sec(-1,.035f,colour);
      if(!distant)sec(-.64f,.054f,colour);
      if(closeUp){
        sec(-.40f,.061f,colour,.08f);
        sec(-.17f,.064f,colour,.09f);
      }
    }
    sec(0,.064f,colour,.08f);
    if(closeUp)sec(.12f,.064f,colour,.14f);
    if(!distant)sec(.24f,.062f,colour);
    sec(.46f,.057f,colour,.38f);
    if(short_){
      const float nearElbow=a.arm==Rolled?.825f:servo?.735f:.67f;
      if(!distant)sec(nearElbow-.11f,.058f,colour,.52f);
      sec(nearElbow-.077f,.060f,shell);sec(nearElbow,.057f,shell);
    }else{
      if(closeUp)sec(.618f,.053f,colour,.32f);
      if(!distant)sec(.74f,.052f,colour,.52f);
      if(closeUp){
        sec(.814f,.050f,colour*.88f,.72f);
        sec(.878f,.053f,colour,.82f);
      }
      sec(.98f,.049f,colour,.79f);
      if(closeUp)sec(1.064f,.047f,colour*.86f,.79f);
      if(!distant)sec(1.13f,.051f,colour,.74f);
      if(closeUp)sec(1.20f,.048f,colour*.95f,.64f);
      sec(1.33f,.049f,colour,.42f);
      if(!distant){
        if(t==Quilt)for(int k=0;k<3;k++){
          sec(1.39f+.121f*k,.043f,colour*.78f,.24f);sec(1.441f+.121f*k,.051f,colour,.41f);
        }
        sec(1.705f,.041f,colour,.53f);
        sec(1.786f,.042f,colour,.79f);
        sec(1.804f,.037f,shell,.21f);
      }
      sec(1.91f,.033f,shell,.08f);
    }
    sk.fine=expert?2:1;
    // The shoulder cap emerges smoothly from a buried root, with the
    // underarm knitted over the clavicle. A loose arm starts at the socket.
    const vec3 start=kit.loose?shoulder:shoulder-nu*.010f;
    limb(sk,start,elbow,wrist,sk.rooted?nu:outer,outside,ls,n,expert?20:closeUp?12:distant?5:7,1,1);
    sk.fine=1;sk.elbow=0;sk.rooted=false;
    if(signal&&(closeUp||!short_||gang)){
      sk.ribbon(kit.loose?0:1,n-1,.018f,.018f,.012f,.007f,tape,.004f);
      if(closeUp)sk.ribbon(kit.loose?0:1,n-1,-.027f,-.027f,.003f,.002f,contrast,.004f);
    }
    const bool rank=a.arm==Badge||t==Forge||id==13||a.arm==Patchwork||a.arm==Stripe||crew==0;
    if(!distant){
      if(rank){
        binding(ls,n,.401f,.554f,fabric(tape,4),.0042f);
        if(closeUp)binding(ls,n,.513f,.532f,gang?led:steel,.0066f);
      }
      if(closeUp&&!short_){
        binding(ls,n,1.764f,1.905f,a.arm==Surgeon?S(chalk,M_PLAIN):a.arm==Shirt?fabric(contrast,0):black,.0048f);
        binding(ls,n,1.855f,1.873f,npcAug(l)>0||gang?led:metal,.007f);
      }
      if(closeUp&&!padArm&&!kit.loose){
        // Offset sleeve-head construction and a narrow piped seam.
        binding(ls,n,-.30f,-.265f,fabric(lerpM(colour,shell,.46f),fab),.0014f);
        if(expert&&signal)binding(ls,n,.278f,.301f,fabric(contrast),.0024f);
      }
    }
    if(servo){
      band(lerpM(shoulder,elbow,.67f),elbow,.052f*width,.047f*width,enamel);
      band(lerpM(shoulder,elbow,.744f),lerpM(shoulder,elbow,.804f),.058f*width,.058f*width,metal);
      m.st=edge;m.ball(elbow,{.054f,.054f,.054f},closeUp?13:7,closeUp?8:4);
      mechanism(elbow,wrist,outside,false);
    }else if(bare){
      const LSec skin[]={
        {.49f,.048f*armScale,1,1,flesh,M_SKIN},{.74f,.044f*armScale,1,1,flesh,M_SKIN},
        {.98f,.040f*armScale,1,1,flesh,M_SKIN},{1.24f,.044f*armScale,1,.97f,flesh,M_SKIN},
        {1.46f,.039f*armScale,1.04f,1,flesh,M_SKIN},{1.82f,.030f*armScale,1,1,flesh,M_SKIN},
        {1.97f,.026f*armScale,1,1,flesh,M_SKIN}};
      sk.fab=-1;
      limb(sk,shoulder,elbow,wrist,outer,outside,skin,7,expert?16:closeUp?10:distant?5:7,0,1);
    }
    if(!distant&&padArm)pauldron(start,elbow,outer,width);
    if(!distant){
      // Service rank, sponsor appliques and locker-coded cloth bands.
      vec3 p=lerpM(shoulder,elbow,.50f);
      float r=.060f*width;
      if(rank&&closeUp&&(a.arm==Badge||crew==0)){
        vec3 c=p+outer*(r+.004f);
        m.X=frame(outer,high,cross(outer,high),c);
        m.st=enamel;m.ball({},{.009f,.039f,.030f},10,6);
        for(int k=0;k<3;k++)rect({.009f,.013f*(k-1),0},{.002f,.003f,.017f-.004f*k},k==2?led:metal,0);
        m.X=mat4();
      }
      if(!servo&&(a.arm==Vent||a.arm==Brace||a.arm==Waterproof||a.arm==Armoured||crew==2||id==7)){
        const vec3 lo=lerpM(wrist,elbow,.29f), hi=lerpM(wrist,elbow,.707f);
        float rad=.046f*width;
        band(lo-lower*.015f,lo+lower*.015f,rad,rad*1.07f,enamel);
        band(hi-lower*.011f,hi+lower*.011f,rad*1.17f,rad*1.20f,enamel);
        for(int i=-1;i<=1;i++){
          vec3 loft=outside*cosf(i*.65f)+cross(lower,outside)*sinf(i*.65f);
          band(lo+loft*rad,hi+loft*(rad*1.16f),.007f,.009f,i?metal:fibre);
        }
        if(a.arm==Vent||a.arm==Armoured){
          pad(lerpM(lo,hi,.57f)+outside*rad*1.18f,outside,lower,.039f,.069f,metal);
        }
      }
      if(!servo&&(closeUp||gang||chrome)){
        vec3 p0=wrist+lower*.054f;
        const float radius=bare?.034f*armScale:.040f*width;
        if(bare||!closeUp)band(p0-lower*.017f,p0+lower*.018f,radius*1.04f,radius*1.15f,black);
        if(closeUp){
          if(bare)band(p0-lower*.012f,p0-lower*.007f,radius*1.1f,radius*1.11f,npcAug(l)>0||gang?led:metal,14,false);
          if(!q&&(npcAug(l)>0||id==7||gang||job==22)){
            m.X=frame(outside,lower,cross(outside,lower),p0+outside*radius);
            rect({.001f,0,0},{.009f,.031f,.024f},metal);
            rect({.010f,0,0},{.003f,.026f,.020f},enamel);
            for(int k=0;k<4;k++){
              rect({.014f,-.017f+.009f*k,-.004f},{.001f,.0025f,.007f+.002f*k},k?led:steel,0);
            }
            m.X=mat4();
          }
        }
      }
    }
    if(watchPost())watchSleeve(q,shoulder,elbow,wrist,outer,outside,high,lower,width,padArm);
    NeonPortrait::hand(m,j,l,kit,mood,q,servo,glove);
    hold(q);
  }
  void dress(mat4 *later,const vec3 *headLandmarks=nullptr,float uniformScale=1.f) {
    const uint8_t cut=kit.cut;
    const int part=kit.only;
    const mat4 was=m.X;
    const Finish prev=m.st;
    const size_t first=m.out->v.size();
    m.X=mat4();
    if(part==0||part==1){
      hips();
      if(!(cut&GB_LEGL))leg(0);
      if(!(cut&GB_LEGR))leg(1);
    }
    if(part==0||part==2)torsoPiece();
    if((part==0||part==3)&&!(cut&GB_ARML))arm(0);
    if((part==0||part==4)&&!(cut&GB_ARMR))arm(1);
    if(uniformScale!=1.f)for(size_t i=first;i<m.out->v.size();i++){
      auto &p=m.out->v[i].p;
      p=pv+(p-pv)*uniformScale;
    }
    if((part==0||part==5)&&!(cut&GB_HEAD))
      NeonPortrait::head(m,headLandmarks?headLandmarks:j,l,kit,mood,later);
    if(watchPost()&&(part==0||part==5)&&!(cut&GB_HEAD))watchHead();
    m.X=was;m.st=prev;
  }
};
static void dress(MB &m,Skin &sk,const vec3 *j,const Look &l,const Outfit &kit,const Mood &mood,mat4 *later) {
  // The junior rig has shorter bones. Fit it in garment space before turning
  // it back to world coordinates, leaving the cached head and eye line fixed.
  if(l.skinID==SK_JUNIOR&&l.scale>.4f&&l.scale<.86f) {
    vec3 local[J_N];
    for(int i=0;i<J_N;i++)local[i]=j[J_PELVIS]+(j[i]-j[J_PELVIS])/l.scale;
    Tailor{m,sk,local,l,kit,mood}.dress(later,j,l.scale);
  }else Tailor{m,sk,j,l,kit,mood}.dress(later);
}
} // Atelier
