// Ambient portraits. Share the cast's skull lattice, animation weights and
// cache with a different set of portrait sculpts, scalp cuts and socketry.
// All work in this file happens on a Shelf miss, never on a frame tick.
namespace NeonPortrait {

// The same headwear and accents feed the far outline and local-space mesh.
// Street job numbers follow StreetCast::Job, which is declared after the rig.
struct Design {
  unsigned key;
  int crew, variant, hat, job, aug, role;
  bool wheel, industrial, luxury, clinical, mask, visor, optics, headset;
  vec3 accent, alloy;
  explicit Design(const Look &l) :
    key(npcKey(l)), crew(l.ndCrew>=0 && l.ndCrew<6?l.ndCrew:-1), variant(l.style%3),
    hat(l.hatT), job(l.streetRole), aug(npcAug(l)), role(l.skinID) {
    wheel=crew>=0 && role==14;
    industrial=crew==5 || role==2 || (job>=13 && job<=16) || (job>=41 && job<=48) || job>=55;
    luxury=crew==1 || (job>=1 && job<=4) || (job>=49 && job<=54);
    clinical=role==5 || (job>=21 && job<=24) || job==19;
    mask=job==13 || job==44 || job==45 || job==16 || role==9 ||
         (crew==3 && variant==0) || (crew==5 && (wheel || variant==2));
    visor=role==9 || job==13 || job==44 || job==45 || job==16 ||
          (crew==1 && variant!=2) || (crew==2 && variant==1) || (crew==5 && wheel);
    optics= !visor && (crew>=0 ? (crew==0 && variant==1) || (crew==2 && variant==0)
                      : job==31 || job==39 || job==4 || job==23 || role==1 || role==5 || (aug && key%8==0));
    headset=role==1 || role==9 || job==7 || job==30 || job==32 || l.phones ||
            (crew==1 && variant==1) || crew==2 || (crew==4 && variant==2);
    if(paddockLook(l)){
      int id=l.style-128;
      luxury=id==3||id==4||id==9;clinical=id==2;
      industrial=id==1||id==15||id==17;
      optics=id==1||id==8||id==12;visor=id==0;
      headset=l.phones;mask=false;
    }
    // Distinct silhouettes between crew variants. 9 is a composite shell.
    if(crew>=0) {
      static constexpr int h[6][3]={{0,0,2},{0,0,0},{9,0,0},{0,5,0},{0,2,1},{7,0,1}};
      hat=h[crew][variant];
      if(role==15 && !variant && crew!=5 && crew!=2)hat=5;
      if(role==16 && variant==2)hat=0;
    }
    if(role==9 || job==45)hat=9;
    if(role==4 && !hat)hat=8;
    // Let everyday cuts through. Keep every uniform and protective shell.
    if(crew<0 && (role==SK_LOCAL || role==SK_DISTRICT || role==SK_ROAD) &&
       (hat==1 || hat==2) && !industrial && !visor && ((key>>8)%5)<2)hat=0;
    if(role==10 && hat==5)hat=0;
    if(l.cut==CT_BUZZ && l.hairT==3 && (role==SK_ROAD || crew>=0)){
      hat=0; headset=mask=visor=optics=false;
    }
    static constexpr unsigned hues[]={0x56dfca,0x63acff,0xe87f41,0xa28cf1,0x75dbc0,0xff9078,0xf7b752,0xd86093};
    accent=crew>=0?rgb(GANG_COL[crew]):job||paddockLook(l)?l.trim:role==1||role==9?rgb(0x5ca7ff):
           clinical?rgb(0x71edda):rgb(hues[(key>>16)&7]);
    alloy=industrial?rgb(0x9a7960):luxury&&crew<0?rgb(0xc9a86c):clinical?rgb(0xd0dbdc):
          crew==3?rgb(0x9692a6):crew==1?rgb(0xb9c7d7):rgb(0x818b93);
  }
};

static int fittedCut(int cut,const Look &l,const Design &d) {
  if(l.cut==CT_BUZZ && l.hairT==3 && (d.role==SK_ROAD || d.crew>=0))return CT_BUZZ;
  if(d.crew>=0) {
    static constexpr int cuts[6][3]={{CT_MOHAWK,CT_ROWS,CT_QUIFF},{CT_SLICK,CT_PART,CT_TWISTS},
      {CT_CREW,CT_ROWS,CT_PONY},{CT_BALD,CT_CREW,CT_SHAG},{CT_SPIKES,CT_TWISTS,CT_CROP},{CT_CROP,CT_MOHAWK,CT_BUZZ}};
    static constexpr int alt[6][3]={{CT_PIXIE,CT_BOB,CT_PONY},{CT_BUN,CT_SLICK,CT_BOB},
      {CT_ROWS,CT_TWISTS,CT_PONY},{CT_SHAG,CT_BUN,CT_WAVY},{CT_MOHAWK,CT_BOB,CT_PONY},{CT_PIXIE,CT_DREADS,CT_BUN}};
    cut=(l.fem?alt:cuts)[d.crew][d.variant];
  }
  if(d.job==5 || d.job==8)cut=d.variant==0?CT_ROWS:d.variant==1?CT_MOHAWK:CT_BOB;
  if(d.hat && cut!=CT_BALD && cut!=CT_BUZZ)cut=l.fem && d.hat!=9 && d.hat!=7 && d.hat!=8?CT_CROP:CT_CREW;
  return cut;
}

static void sculpt(FaceSpec &f,const Look &l,const Design &d) {
  // Temple span, gonial angle, malar projection, sub-cheek hollow, chin
  // width, chin length, nose bridge, lid slant, mouth width, brow depth.
  static constexpr float bone[][10]={
    { .24f, .84f, .38f, .38f, .73f,-.21f,-.15f,-.06f, .47f, .60f}, // compact
    {-.37f,-.59f, .79f, .51f,-.24f, .28f, .37f, .48f,-.09f,-.32f}, // kite
    {-.48f, .22f,-.23f, .43f, .38f, .71f, .62f,-.36f,-.20f, .32f},
    { .59f,-.13f, .26f,-.33f, .13f,-.46f, .14f, .33f, .55f,-.34f},
    {-.11f,-.48f, .47f,-.13f,-.45f, .03f,-.27f, .67f, .03f, .33f},
    { .35f, .91f,-.34f, .16f, .39f, .18f,-.46f,-.29f,-.17f,-.41f},
    {-.31f,-.23f, .17f,-.07f,-.25f, .65f, .18f,-.26f, .46f,-.11f},
    { .32f, .02f, .54f, .24f,-.11f,-.17f, .44f, .55f, .26f, .61f},
    {-.50f, .30f, .22f, .50f, .49f,-.04f, .19f, .28f,-.32f, .31f},
    { .24f,-.33f,-.20f,-.14f,-.36f,-.22f,-.33f,-.43f,-.32f,-.29f},
    { .28f, .41f,-.19f, .13f, .14f, .48f, .62f, .26f,-.18f,-.45f},
    {-.05f,-.62f, .42f, .12f,-.49f, .04f, .24f,-.07f, .55f, .42f},
    { .60f, .52f, .47f, .33f, .28f,-.12f, .68f,-.22f, .23f,-.16f},
    {-.44f, .25f, .24f,-.09f, .08f,-.31f,-.39f, .21f, .36f, .52f},
    { .25f,-.12f, .57f, .55f,-.08f, .36f, .36f, .17f, .03f, .25f},
    {-.28f,-.05f,-.34f, .31f, .22f, .31f, .27f,-.23f,-.47f, .27f}
  };
  const float *p=bone[((d.key>>7)^d.key^(d.key>>21))&15];
  float *k=f.s.k;
  k[FD_WIDE]=.70f*k[FD_WIDE]+p[0]; k[FD_JAW]=.72f*k[FD_JAW]+p[1];
  k[FD_ZYGO]=.78f*k[FD_ZYGO]+p[2]; k[FD_NLEN]=.72f*k[FD_NLEN]+p[6];
  k[FD_TILT]=.67f*k[FD_TILT]+p[7]; k[FD_MWID]=.77f*k[FD_MWID]+p[8];
  k[FD_BROW]=.76f*k[FD_BROW]+p[9];
  f.m.hollow=.65f*f.m.hollow+p[3]; f.m.chinw=.57f*f.m.chinw+p[4]; f.m.tall=.62f*f.m.tall+p[5];
  f.m.corner=.64f*f.m.corner+.43f*p[1]; f.m.round=.72f*f.m.round-.31f*p[3]; f.m.tilt+=p[7]*.45f;
  f.brow=clampf(f.brow+.19f*p[9],.64f,1.36f);
  f.freckle=std::max(f.freckle,(d.key%7==3?.62f:.0f));
  if(d.role==11) {
    f.m.round+=.45f; f.m.hollow-=.34f; f.m.tall-=.55f; k[FD_NLEN]-=.41f;
    k[FD_BROW]-=.25f; k[FD_EYE]+=.35f; f.beard=BD_NONE;
  }
  if(d.crew>=0) {
    f.brow*=1.08f;
    f.lift[0]-=.30f; f.lift[1]-=.14f;
    if(!l.fem && !d.mask && d.crew==0 && f.beard==BD_NONE)f.beard=BD_STUBBLE;
  }
  f.cut=fittedCut(f.cut,l,d);
  if(d.aug==2 || d.mask)f.beard=std::min(f.beard,(int)BD_STUBBLE);
  if(d.aug>0 && (d.crew>=0 || d.optics || d.aug==2))f.iris=lerpM(f.iris,d.accent,.44f);
  if(d.job==5 || d.job==8 || (l.fem && d.crew>=0)) {
    f.lip=lerpM(f.lip,rgb(d.crew==3?0x572a46:d.crew==1?0x882942:0x9e3149),.77f); f.paint=.93f;
  }
  if(d.crew>=0 || d.role==1 || d.role==9 || d.job==4) {
    f.part=0;
    for(int i=0;i<2;++i) {
      f.rest[i]=f.rest[i]*.32f-.12f;
      f.open[i]=.93f*f.open[i]+.024f;
    }
    f.mood=.5f*(f.rest[0]+f.rest[1]);
  }
  // The head morphs add together. Compress their extreme combinations
  // before fitting the jaw, eyelids and hardware to the shared lattice.
  k[FD_JAW]=clampf(k[FD_JAW]*.84f-.17f,-1.30f,1.10f);
  k[FD_FAT]=clampf(k[FD_FAT]*.81f-.13f,-1.28f,1.18f);
  k[FD_ZYGO]=clampf(k[FD_ZYGO],-.94f,1.17f);
  k[FD_NLEN]=clampf(k[FD_NLEN]*.87f-.08f,-1.15f,1.33f);
  k[FD_NTIP]=clampf(k[FD_NTIP],-1.10f,1.16f);
  k[FD_NOUT]=clampf(k[FD_NOUT]*.86f,-1.32f,1.31f);
  k[FD_NWID]=clampf(k[FD_NWID]*.94f,-1.10f,1.56f);
  k[FD_LID]=clampf(k[FD_LID]*.81f,-.40f,1.08f);
  k[FD_BROW]=clampf(k[FD_BROW]*.92f,-1.11f,1.14f);
  f.m.tall=clampf(f.m.tall,-.90f,.91f);
  f.m.hollow=clampf(f.m.hollow,-.53f,.95f);
  f.m.bulb*=.58f; f.m.round*=.76f; f.m.jowl*=.84f;
  f.m.chinw=clampf(f.m.chinw*.79f,-1.f,.85f);
  f.brow=clampf(f.brow*.88f,.64f,1.16f);
  f.lip=f.lip*(f.paint>.68f?vec3{.99f,.94f,.99f}:vec3{.94f,.80f,.85f});
  f.iris=f.iris*(d.aug?.84f:.76f);
  f.freckle=std::max(f.freckle,(d.key%9==2?.90f:.17f));
  for(float &v:f.open)v=clampf(v+.041f,.83f,1.10f);
  if(d.crew>=0){
    // Different responses in the same crew, from a set jaw to a half smile.
    int s=(d.key>>27)&1;
    if(d.variant==0){f.lift[s]+=.42f; f.rest[s]+=.37f;}
    if(d.variant==2){f.lift[s]-=.10f; f.rest[s]-=.10f;}
    f.mood=.5f*(f.rest[0]+f.rest[1]);
  }
}

// The receiver already follows the palm through the call animation. Clear
// the earpiece by shifting that same target out to the fitted headset.
static float receiverOffset(const Look &l) {
  int cut=l.cut>=0?l.cut:whoIs(l).cut;
  float hardware=0;
  if(!npcBenchmark(l)) {
    const Design d(l);
    if(d.headset || d.hat==9)return .154f;
    if(d.hat==5)return .148f;
    cut=fittedCut(cut,l,d);
    if(d.aug>0)hardware=.134f;
  }
  const bool longCut=cut==CT_BOB || cut==CT_WAVY || cut==CT_LONG || cut==CT_SHAG || cut==CT_DREADS;
  return std::max(hardware,cut==CT_AFRO || l.phones?.154f:longCut?.142f:.125f);
}

// All overlays are part of the lattice, including the hinges. Lip sync,
// eyelid closure and neck flex move the hardware with the skin.
struct Studio : BustMaker {
  Design d;
  Studio(Bust &b,const Look &l,Design info) : BustMaker(b,l,b.q), d(info) {}
  // Smooth the high curvature transitions around the alar wings, chin and
  // philtrum. Preserve the waterline and lip seam even in a full blink.
  void soften() {
    const auto normal=N;
    for(int r=R_JAW;r<R_HAIR;r++)for(int c=-C_EAR;c<=C_EAR;c++) {
      int ac=abs(c), k=gid(r,c);
      if((ac<=C_OUT+1 && ac>=C_IN-1 && r>=R_LL-1 && r<=R_UL+1) ||
         (ac<=C_PUP && r>=R_ML-1 && r<=R_MU+1))continue;
      vec3 sum=normal[k]*2.f;
      for(int off:{-HW,HW,-1,1}) {
        const vec3 other=normal[k+off];
        sum+=other*smooth(-.1f,.40f,dot(other,normal[k]));
      }
      N[k]=norm(sum);
    }
  }
  // Paint in metres on the neutral skin. Each landmark keeps its colour
  // through a blink or jaw movement, irrespective of street light colour.
  void complexion() {
    auto bell=[](float x,float span){float t=x/span; return expf(-t*t);};
    const float age=sat(f.age),amount=.38f+.39f*f.blush;
    for(size_t i=0;i<o.v.size();++i) {
      Vtx &v=o.v[i];
      const int at=o.at[i],r=at/HW,c=abs(at%HW-C_BACK);
      const bool lip=r>=R_LIPB && r<=R_LIPT && c<=C_PUP;
      const bool lid=r>=R_LL && r<=R_UL && c>=C_IN && c<=C_OUT;
      if(!lid){
        const float mat=lip?(f.paint>.6f?.048f:.10f):.115f+.032f*age;
        v.m[1]=MB::b8(v.m[1]/255.f+mat);
      }
      if(c>C_EAR || r<R_JAW || r>R_HAIR || lid)continue;
      const vec3 p=B.base.p[r][c];
      const float y=p.y,z=p.z;
      const float eye=bell(z-.0315f,.018f),cheek=bell(y+.015f,.018f)*bell(z-.042f,.020f);
      const float flush=(cheek+.68f*bell(y+.024f,.014f)*bell(z,.017f))*amount;
      const float socket=eye*bell(y-.021f,.014f),orbital=eye*bell(y-.002f,.0047f);
      const float temple=bell(y-.027f,.032f)*bell(z-.065f,.011f);
      const float hollow=bell(y+.039f-.5f*(z-.044f),.014f)*bell(z-.044f,.017f);
      const float nostril=bell(y+.033f,.0036f)*bell(z-.009f,.0042f);
      const float chin=bell(y+.073f,.0050f)*bell(z,.017f);
      const float shade=1.f-.13f*hollow-.10f*temple-.12f*chin-.33f*nostril;
      vec3 col{v.c[0]/255.f,v.c[1]/255.f,v.c[2]/255.f};
      col=col*vec3{1.f+.044f*flush,1.f-.142f*flush,1.f-.103f*flush}*shade;
      col=col*lerpM(vec3{1,1,1},vec3{.66f,.55f,.61f},
                    socket*(.33f+.31f*f.paint)+orbital*(.30f+.52f*age));
      if(lip && r>=R_ML && r<=R_MU)col=col*(r==R_MLI || r==R_MUI?.60f:.84f);
      if(d.hat && d.hat!=5)col=col*(1.f-.14f*smooth(.018f,.050f,y));
      v.c[0]=MB::b8(col.x);v.c[1]=MB::b8(col.y);v.c[2]=MB::b8(col.z);
    }
  }
  void strip(std::initializer_list<vec2> coords,int side,float width,float rise,Finish material) {
    const vec2 *p=coords.begin();
    uint32_t last=0;
    for(int i=1;i<(int)coords.size();i++) {
      const float dx=p[i].x-p[i-1].x, dy=side*(p[i].y-p[i-1].y);
      const int steps=std::max(2,(int)ceilf(std::max(fabsf(dx),fabsf(dy))*(q?1.f:.46f)));
      for(int j=i==1?0:1;j<=steps;j++) {
        const float u=float(j)/steps, r=p[i-1].x+dx*u, c=side*p[i-1].y+dy*u;
        vec3 n; int at;
        vec3 center=on(r,c,&n,&at);
        vec3 tangent=on(r+dx*.012f,c+dy*.012f)-on(r-dx*.012f,c-dy*.012f);
        vec3 lat=norm(cross(n,tangent));
        uint32_t cur=(uint32_t)o.v.size();
        for(int s=-1;s<=1;s++) {
          const float w=width*((i==1 && !j)||(i+1==(int)coords.size() && j==steps)?.62f:1.f);
          put(center+lat*(s*w)+n*(rise+(s?.0f:.18f*w)),norm(n+lat*(.19f*s)),{},material.col,1,
              material.mat,material.rough,at,material.emis,material.param);
        }
        if(last)for(int a=0;a<2;a++) {
          tri(last+a,cur+a,cur+a+1); tri(last+a,cur+a+1,last+a+1);
        }
        last=cur;
      }
    }
  }
  // Curved cheek and jaw shields. Corner relief is milled into the profile,
  // then the centre is raised so a chamfer catches strip lights in motion.
  void plate(int side,vec2 a,vec2 b,vec2 c,vec2 e,Finish metal) {
    int w=q?12:5,h=q?13:6;
    uint32_t start=(uint32_t)o.v.size();
    for(int j=0;j<=h;j++)for(int i=0;i<=w;i++) {
      const float x=float(i)/w,y=float(j)/h;
      const float edge=std::min(std::min(x,1-x),std::min(y,1-y));
      const float xx=.5f+(x-.5f)*(1-.11f*smooth(.17f,0,std::min(y,1-y)));
      float r=lerpM(lerpM(a.x,b.x,xx),lerpM(c.x,e.x,xx),y);
      float col=side*lerpM(lerpM(a.y,b.y,xx),lerpM(c.y,e.y,xx),y);
      int at; vec3 n;
      vec3 p=on(r,col,&n,&at);
      vec3 bevel=norm(n+norm(p-on(r+.4f*(.5f-y),col+side*.4f*(.5f-x)))*(.48f*(1-smooth(0,.14f,edge))));
      const float edgeLight=1.f+.26f*smooth(.17f,.07f,edge);
      put(p+n*(.0011f+.0033f*smooth(0,.17f,edge)),bevel,{p.y,p.z},!i || !j || i==w || j==h?metal.col*.12f:metal.col*edgeLight,
          1,metal.mat,metal.rough,at,0,metal.param);
    }
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
      const uint32_t t=start+j*(w+1)+i;
      tri(t,t+w+1,t+w+2);tri(t,t+w+2,t+1);
    }
    if(q) {
      // Recesses reference an actual shield vertex and inherit its exact
      // deformer. No rigid studs floating over the jaw as it opens.
      for(int x:{3,w-3}) {
        const int idx=start+(x==3?h-3:3)*(w+1)+x, at=o.at[idx];
        const vec3 p=o.v[idx].p,n=o.v[idx].n;
        const vec3 a=norm(projPlane(o.v[idx+1].p-p,n)),b=cross(n,a);
        const uint32_t first=(uint32_t)o.v.size();
        const float radius=d.industrial?.00149f:.00107f;
        for(int rim=0;rim<3;rim++)for(int k=0;k<8;k++){
          const float t=TAU*k/8, r=radius*(rim==0?1.f:rim==1?.76f:.43f);
          const vec3 radial=a*cosf(t)+b*sinf(t);
          vec3 pos=p+n*(rim==0?.00027f:.0006f)+radial*r;
          put(pos,norm(n+radial*(rim==0?.41f:rim==1?.11f:-.31f)),{},
              rim==0?metal.col*.16f:rim==1?d.alloy:d.alloy*.06f,1,M_METAL,.31f,at,0,.68f);
        }
        for(int k=0;k<8;k++) {
          for(int ring=0;ring<2;ring++){
            uint32_t a=first+ring*8+k,b=first+ring*8+(k+1)%8;
            tri(a,b,b+8);tri(a,b+8,a+8);
          }
          if(k>0 && k<7)tri(first+16,first+16+k,first+17+k);
        }
      }
    }
  }
  void implants() {
    const Finish gun=S(0x282731,M_METAL,.34f,0,.54f), titanium=S(d.alloy,M_METAL,d.industrial?.40f:.25f,0,.79f),
      tinted=S(lerpM(d.alloy*.14f,d.accent,.09f),M_METAL,.35f,0,.52f),
      led=S(d.accent,M_GLOW,.31f,.059f), scar=S(f.skin*vec3{.95f,.61f,.52f},M_SKIN,.58f);
    if(d.job==5 || d.job==8 || d.crew==4 || (d.crew==1 && d.variant==2)) {
      for(int s:{-1,1}) {
        strip({{57,10},{58,17},{58,20},{60,24}},s,.0011f,.00075f,S(0x211c28,M_PLAIN,.58f));
        strip({{51,17},{52,19},{55,22}},s,.00086f,.00092f,S(d.accent*.53f,M_METAL,.36f,0,.42f));
        if(d.crew==4)for(int i=0;i<3;i++)
          strip({{48.f-i,20.f+i*1.6f},{45.f-i,21.f+i*1.6f}},s,.0012f,.0010f,i==1?led:gun);
      }
    }
    if(d.role!=11 && (d.industrial || d.crew==0 || d.key%12==1)) {
      strip({{69,22},{64,20},{60,20}},-1,.0013f,.00093f,scar);
      strip({{51,18},{44,21},{41,21},{36,22}},-1,.00105f,.00084f,scar);
      if(q)for(float t:{0.f,3.f})strip({{46-t,19.5f},{45-t,22}},-1,.00038f,.00133f,titanium);
    }
    if(!d.aug)return;
    const int s0=(d.key>>17)%3==0?-1:1;
    if(d.aug==2) {
      // Mandibular yoke with separate hinge cover, staggered zygoma and
      // insulated power rail. The mouth opening is deliberately clear.
      const bool fine=d.luxury || d.clinical || d.variant==1;
      const bool split=d.crew==3 || d.industrial || (!fine && d.variant==2);
      for(int s:{-1,1}) {
        const bool front=s==s0 || d.industrial || d.crew==3;
        const float reach=split?.1f:fine?12.f:5.f;
        plate(s,{18,reach},{19,21},{23,reach+1.f},{25,19},front?titanium:tinted);
        plate(s,{19,21},{22,32},{25,20},{40,31},front?titanium:gun);
        strip({{20,reach},{21,14},{23,21},{28,26},{33,29}},s,.00164f,.0057f,gun);
        strip({{23,20},{28,26},{33,29}},s,.00065f,.0064f,led);
        if(front) {
          if(!fine)plate(s,{27,21},{40,31},{40,21},{48,31},tinted);
          if(split)plate(s,{44,22},{47,32},{50,16},{54,31},titanium);
          else if(fine)plate(s,{44,26},{48,32},{51,23},{54,31},titanium);
          else plate(s,{46,22},{49,30},{51,20},{55,30},tinted);
          strip({{47,18},{47,22},{50,27},{50,30}},s,.00085f,split?.0057f:.0016f,gun);
          if(q)for(int i=0;i<3;i++){
            const float dx=1.6f*i;
            strip({{36+dx,25},{37+dx,28}},s,.00088f,.00515f,gun);
          }
        }
      }
    }
    if(d.aug==2 || d.crew==0 || d.job==23 || d.job==31 || d.role==1 || d.role==9 || d.optics) {
      plate(s0,{54,22},{52,31},{61,23},{62,31},tinted);
      strip({{57,23},{57,26},{59,28},{59,31}},s0,.0016f,.0056f,titanium);
      strip({{57,23},{57,26}},s0,.00088f,.0064f,led);
      strip({{65,29},{68,27},{71,27}},s0,.00089f,.0012f,gun);
      if(d.aug==2)return;
    }
    if(d.luxury || d.clinical) {
      for(int s:{-1,1}){
        strip({{52,31},{48,27},{48,22},{45,20}},s,.0015f,.0012f,titanium);
        strip({{49,27},{49,24}},s,.00055f,.0018f,led);
        if(q)strip({{46,29},{45,26},{45,24}},s,.00059f,.0011f,gun);
      }
    } else if(d.industrial || d.crew==3 || d.crew==2 || d.variant==1) {
      plate(s0,{41,27},{42,31},{51,23},{50,32},tinted);
      strip({{48,24},{45,25},{43,25},{37,28},{34,28}},s0,.0014f,.0047f,titanium);
      strip({{47,28},{47,30}},s0,.00086f,.00545f,led);
      strip({{51,21},{49,19},{49,16}},s0,.00090f,.0012f,gun);
    } else if(d.variant==0) {
      strip({{64,24},{67,25},{67,31}},s0,.0011f,.00105f,titanium);
      strip({{49,31},{49,27},{43,24},{43,19},{41,17}},-s0,.0012f,.0013f,gun);
      strip({{49,27},{43,24},{43,20}},-s0,.00053f,.0019f,led);
    } else {
      for(int s:{-1,1}) {
        strip({{53,26},{49,24},{47,24},{45,23}},s,.0015f,.00117f,gun);
        strip({{51,24.8f},{49,24},{47,24}},s,.00060f,.00184f,led);
        if(q)strip({{50,18},{48,18}},s,.00095f,.00072f,titanium);
      }
    }
  }
  // Alternate a tight side fade, a swept blade and longer exposed fibre
  // tails. Every strand shares the skull anchor at its root.
  void colourwork(size_t start) {
    if(d.hat || f.cut==CT_BALD || f.cut==CT_BALDING || f.cut==CT_BUZZ)return;
    const bool dyed=d.crew>=0 || d.job==5 || d.job==8 || d.job==17 || (!d.luxury && f.age<.42f && d.key%6==0);
    const int side=(d.key&1)?1:-1;
    const vec3 colour=d.accent*(d.crew==1?.37f:.55f)+rgb(0x1e1b21);
    for(size_t i=start;i<o.v.size();++i) {
      Vtx &v=o.v[i];
      const vec3 root=o.grid[o.at[i]];
      const float sweep=smooth(.064f,.132f,v.p.y);
      if(!d.luxury && !d.clinical && f.cut!=CT_ROWS) {
        v.p.z+=side*.009f*sweep*sweep;
        v.p.x-=.004f*sweep;
        v.p.y+=.0048f*sweep*smooth(.023f,.057f,fabsf(root.z));
      }
      // Low lights on the roots and on the inside of a part. Break up
      // dyed tips without introducing a hard change at the parting.
      vec3 before{v.c[0]/255.f,v.c[1]/255.f,v.c[2]/255.f};
      const float rootBlend=1.f-smooth(.002f,.031f,len(v.p-root));
      const float streak=.5f+.5f*sinf(root.z*547.f+root.x*128.f+root.y*79.f);
      before=before*(1.09f-.30f*rootBlend+.17f*(streak-.5f))+
             vec3{.015f,.013f,.014f}*((1.f-rootBlend)*(.42f+.58f*streak));
      float w=smooth(.045f,.025f,fabsf(root.z*side-.036f))*smooth(.044f,.122f,v.p.y);
      if(f.cut==CT_ROWS)w=.62f*smooth(.019f,.004f,fabsf(root.z*side-.028f));
      if(f.cut==CT_MOHAWK)w=.72f*smooth(.09f,.16f,v.p.y)+.08f;
      if(f.cut==CT_PONY || f.cut==CT_DREADS || f.cut==CT_WAVY || f.cut==CT_BOB) w+=.43f*smooth(-.04f,-.163f,v.p.y);
      vec3 after=dyed?lerpM(before,colour,sat(w)*(.50f+.26f*streak)*(1-.55f*rootBlend)):before;
      v.c[0]=MB::b8(after.x); v.c[1]=MB::b8(after.y); v.c[2]=MB::b8(after.z);
    }
    if(!(f.cut==CT_ROWS || f.cut==CT_MOHAWK || d.crew==2 || d.job==5 || d.crew==4))return;
    const bool raised=f.cut==CT_MOHAWK;
    const int count=q?19:7;
    for(int k=0;k<count;k++) {
      const float bias=k/(count-1.f)-.5f, fl=rn.r(.88f,1.14f);
      const int s=k%2?-1:1, steps=q?16:7;
      int at; vec3 n;
      vec3 base=on(raised?74+bias*5:70+bias*4,s*(raised?5+6*bias:25+5*bias),&n,&at);
      vec3 a=base+n*.003f;
      vec3 b=raised?a+vec3{.036f,.128f*fl,s*.022f}:
                    a+vec3{.008f,.061f*fl,s*.042f};
      vec3 c=raised?vec3{-.058f,.21f*fl,bias*.051f}:
                    vec3{-.105f,.080f*fl,s*(.092f+.034f*bias)};
      vec3 e=raised?vec3{-.16f*fl,.112f*fl,bias*.044f}:
                    vec3{-.130f*fl,-.098f+bias*.15f,s*(.058f+.045f*bias)};
      const uint32_t first=(uint32_t)o.v.size();
      for(int j=0;j<=steps;j++) {
        const float u=float(j)/steps,v=1-u;
        vec3 p=a*(v*v*v)+b*(3*u*v*v)+c*(3*u*u*v)+e*(u*u*u);
        vec3 tangent=norm((b-a)*(v*v)+(c-b)*(2*u*v)+(e-c)*(u*u));
        vec3 side_=norm(cross(tangent,raised?vec3{0,0,1}:vec3{0,.23f,1})),up=cross(side_,tangent);
        float w=(raised?.0024f:.0018f)*(q?1.f:1.55f)*lerpM(1.f,.11f,u*u*u);
        for(int i=0;i<=4;i++) {
          const float t=TAU*i/4;
          vec3 normal=side_*cosf(t)+up*sinf(t);
          put(p+normal*w,normal,{i*.25f,u},lerpM(f.hair*.7f,colour,(k%3==0?.93f:.32f)*u),1,
              M_PLAIN,.34f,at);
          if(i&&j) {
            uint32_t h=first+5*j+i;
            tri(h-6,h-1,h); tri(h-6,h,h-5);
          }
        }
      }
    }
  }
  // Pulled styles expose the edge of the hairline, where the normal
  // area-weighted growth leaves gaps. Plant a row of short swept locks
  // where the forehead meets the scalp, following this head's contour.
  void hairlineLocks() {
    if(d.hat || (f.cut!=CT_PONY && f.cut!=CT_BUN && f.cut!=CT_SLICK && f.cut!=CT_PART))return;
    const int count=q?81:25,n=q?8:5;
    const float back=.35f*sat(f.age);
    Rng rng(d.key^0x94227eadu);
    for(int i=0;i<count;i++){
      const float c=lerpM(-25.f,25.f,(i+rng.f())/count), side=c<0?-1.f:1.f;
      float low=56.f,high=81.f;
      for(int k=0;k<8;k++){
        const float row=(low+high)*.5f;
        const vec3 p=on(row,c);
        (p.y>hairline(azimuth(p),L.fem,back)?high:low)=row;
      }
      const float base=low+rng.r(-.52f,.45f)-.74f*smooth(5.f,.0f,fabsf(c));
      const float rake=(f.cut==CT_PART?5.f:2.6f)*side+rng.r(-.9f,.9f);
      vec3 point[8],normal[8];
      int at=gid(R_HAIR,0);
      for(int k=0;k<n;k++){
        float u=k/float(n-1);
        vec3 p=on(lerpM(base,82.f,u),c+u*rake,&normal[k],k?nullptr:&at);
        point[k]=p+normal[k]*(.00082f+.0042f*sinf(PI*u));
      }
      vec3 col=f.hair*rng.r(.68f,1.27f)+vec3{.008f,.006f,.006f};
      const float width=q?.0043f:.0107f;
      ribbon(point,normal,n,width,width*.45f,col,col*1.14f,float(i),at,false,.66f);
    }
  }
  // Soft fringe in front of the temple, grown in clumps from the hairline.
  // Each lock sits on the measured forehead until it peels away at the tip.
  // Hat styles get short sideburns below the band instead of a bare edge.
  void forelocks() {
    if(f.cut==CT_BUZZ || f.cut==CT_BALD || f.cut==CT_BALDING || f.cut==CT_AFRO ||
       f.cut==CT_SPIKES || f.cut==CT_MOHAWK || f.cut==CT_ROWS || f.cut==CT_TWISTS ||
       f.cut==CT_DREADS || f.cut==CT_CURLS || d.visor || d.hat==7 || d.hat==9)return;
    const bool loose=f.cut==CT_BOB || f.cut==CT_WAVY || f.cut==CT_LONG || f.cut==CT_SHAG;
    const bool sculpted=f.cut==CT_PART || f.cut==CT_PIXIE || f.cut==CT_CROP || f.cut==CT_QUIFF;
    const bool strand=d.hat || (!loose && !sculpted);
    if(strand && !L.fem && !d.hat)return;
    const float sweep=d.key&1?1.f:-1.f;
    const bool accent=d.crew>=0 || d.job==5 || d.job==8 || d.job==17;
    const int steps=q?11:6;
    Rng gust(d.key^24510961u);
    for(int s:{-1,1}) {
      const bool part=s==sweep;
      int groups=strand?2:part?5:3;
      for(int clump=0;clump<groups;clump++){
        const float u=clump/float(groups-1), offset=gust.r(-.65f,.65f);
        const bool front=!strand && part && clump<=2;
        const float start=strand?25.5f+2.6f*u:front?-6+14*u:13.f+8*u;
        const float reach=strand?27.f+1.6f*u:front?19.f+11*u:25.f+3*u;
        const float bottom=strand?53.f:front?64.f-5*u:loose?46.f:56.f;
        const float len_=bottom+gust.r(-1.25f,1.25f)-(loose && front?1.8f:0.f);
        const vec3 base=f.hair+vec3{.006f,.005f,.006f};
        const vec3 dye=accent && part && !d.hat?lerpM(base,d.accent,front?.28f:.16f):base;
        const int strands=q?(strand?4:8):2;
        for(int k=0;k<strands;k++){
          const float r=gust.r(-1.f,1.f),twist=gust.r(-.6f,.6f);
          const float lift=(strand?.0027f:front?.012f:.007f)*gust.r(.74f,1.34f);
          vec3 point[12],normal[12];
          int anchor=gid(R_HAIR,0);
          for(int j=0;j<=steps;j++){
            float t=float(j)/steps,arc=sinf(PI*t);
            float row=lerpM(strand?65.f:75.f,len_+2.0f*r,t)-arc*(front?2.f:.5f);
            float col=s*(lerpM(start,reach,t)+offset+.84f*r+arc*(twist+(front?2.3f:.6f)));
            vec3 p=on(row,col,&normal[j],j?nullptr:&anchor);
            const float swept=arc*lift+smooth(0,.27f,t)*(.0033f+.0013f*r);
            point[j]=p+normal[j]*swept;
          }
          const bool under=k==0;
          const float w=under?(strand?.0039f:.0052f):gust.r(.00045f,.00135f);
          ribbon(point,normal,steps+1,w,.000085f,base*(.81f+.25f*r),dye*gust.r(.75f,1.20f),
                float(7*clump+k),anchor,!under && q,.76f);
        }
      }
    }
  }
  void assemble() {
    const vec3 saved=o.f.hair;
    const float satHair=std::max({saved.x,saved.y,saved.z})-std::min({saved.x,saved.y,saved.z});
    if(satHair>.14f && (saved.x<saved.y || saved.x<saved.z || saved.y>.44f))
      o.f.hair=lerpM(saved,rgb(0x392c25),.94f);
    // Keep beard, stubble and brow pigment consistent with the skin mask.
    const vec3 natural=o.f.hair;
    shape(); soften(); skin(); complexion(); ears(); brows(); lashes();
    implants();
    o.f.hair=saved;
    size_t start=o.v.size();
    hair(); colourwork(start); hairlineLocks(); forelocks();
    o.f.hair=natural;
    beard();
    o.f.hair=saved;
  }
};
static void author(Bust &b,const Look &l) {
  Design d(l);
  Look fitting=l;
  fitting.hatT=d.hat;
  sculpt(b.f,l,d);
  Studio(b,fitting,d).assemble();
}
} // namespace NeonPortrait
