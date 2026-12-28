// NIGHT LOOP / The last train home
// Art direction indexed by the existing forty ZCast seats, never by a live slot.
// Only the figure changes. Dose, armour, stride, joint frames and wound masks
// are still owned by Combat. Garments are cut in the Zed bind pose and weathered
// there so the tears, exposed fittings and streaks travel with the cloth.
enum ZCoat { ZC_SUIT, ZC_SCRUB, ZC_WELD, ZC_UNIFORM, ZC_TRAVEL, ZC_IVORY, ZC_APRON, ZC_PUFF, ZC_LONGCOAT, ZC_FUR, ZC_RACE, ZC_BOARD, ZC_HARNESS, ZC_RAIL, ZC_GUARD, ZC_SLICKER };
enum ZMod { ZM_JACK, ZM_LENS, ZM_CABLE, ZM_CAGE, ZM_RAM };
struct ZPattern { ZCoat cut; ZMod mod; Cut hair; unsigned dye, tape, legs; };
static const ZPattern zpatterns[ZCAST] = {
  {ZC_SUIT, ZM_JACK, CT_SLICK, 0x526475,0xdaa476,0x323642}, // Credit clerk | Worn copper pin, split lapels and an oxidised temple jack
  {ZC_SCRUB,ZM_LENS, CT_PIXIE, 0x63acaf,0xe3e0c9,0x376b79}, // Night nurse | Torn scrubs, trauma cross and a broken surgical optic
  {ZC_WELD,ZM_CAGE, CT_BUZZ, 0xa86831,0xffcb43,0x4c4947}, // Track fitter | Safety webbing, failed wrist motor and split jaw brace
  {ZC_UNIFORM,ZM_LENS,CT_CREW,0x394d72,0xc0cfeb,0x292f40}, // Transit patrol | Radio, cuff tape and a cracked recorder lens
  {ZC_TRAVEL,ZM_JACK,CT_BALDING,0x4c929a,0xe9a64a,0x9b8e76}, // Day visitor | Smashed camera and an old optic jack
  {ZC_IVORY,ZM_CABLE,CT_BUN,0xefe1c9,0xd8ad6b,0xdcd2c2}, // Last wedding | Frayed veil, gold seams and copper hair leads
  {ZC_APRON,ZM_JACK,CT_CROP,0x993c36,0xeace9d,0x4a4244}, // Platform vendor | Oilcloth apron, broken ear coupler
  {ZC_PUFF,ZM_LENS,CT_BOB,0x73456b,0xa0d4c7,0x373c54}, // Fare dodger | Baffled jacket, mismatched lens
  {ZC_LONGCOAT,ZM_CABLE,CT_CROP,0x86715f,0x82c4ca,0x383c46}, // Rain commuter | Torn duster, hanging signal braid
  {ZC_FUR,ZM_JACK,CT_BUZZ,0x907259,0xf6b377,0x766452}, // Ricky | Ruptured mascot hood, service jack
  {ZC_SUIT,ZM_LENS,CT_PART,0x68585d,0x8bc4d8,0x4c4251}, // Adjuster | Double lapel and a shattered appraisal optic
  {ZC_SLICKER,ZM_CAGE,CT_SPIKES,0x356474,0xd3ca43,0x2d3f51}, // Storm watch | Split visor harness, rubber shell and damaged wrist
  {ZC_BOARD,ZM_CABLE,CT_TWISTS,0x973b58,0x59dce3,0x3e354e}, // Night student | Tangled head wires and board jacket
  {ZC_HARNESS,ZM_RAM,CT_BALD,0x60544b,0xe5864f,0x5c584a}, // Motor porter | Exposed forearm actuator, salvaged work harness
  {ZC_RACE,ZM_LENS,CT_BUZZ,0x397aa9,0xcbf67f,0x303944}, // Pace setter | Split pace optic and reflective piping
  {ZC_BOARD,ZM_JACK,CT_CROP,0xa03640,0xf0cd88,0x537490}, // Southbound skater | Patched pads and a loose ear socket
  {ZC_RACE,ZM_CABLE,CT_MOHAWK,0x963554,0xfa9673,0x40415e}, // Relay runner | Dead timing leads and a torn sprint shell
  {ZC_PUFF,ZM_CAGE,CT_TWISTS,0x72669c,0x5cd1ce,0x483a4d}, // Parcel thief | Shredded down, jaw repair and a cracked bracer
  {ZC_BOARD,ZM_RAM,CT_CREW,0x546d46,0xf6cf4e,0x545e76}, // Rail jumper | Stripped skate arm and cuff lights
  {ZC_SLICKER,ZM_LENS,CT_PIXIE,0x456f7b,0xf98e84,0x51485e}, // Club runner | Cut rain shell and a broken projection lens
  {ZC_WELD,ZM_RAM,CT_BUZZ,0xb7682f,0xe9c455,0x4b4c53}, // Linebreaker | Heat harness with a seized hydraulic forearm
  {ZC_HARNESS,ZM_CAGE,CT_BALD,0x56352e,0xc7976c,0x40547a}, // Pit muscle | Torso webbing, burst forearm and jaw plates
  {ZC_APRON,ZM_RAM,CT_BALDING,0x794445,0xe2c194,0x4e3d3c}, // Heavy butcher | Torn bib and a damaged cutting arm
  {ZC_SCRUB,ZM_CABLE,CT_BOB,0x588381,0xd6e8ac,0x515778}, // Fever orderly | Frayed med leads above a swollen crop
  {ZC_SLICKER,ZM_LENS,CT_CROP,0x68843f,0xcecd8e,0x484534}, // Drain inspector | Corroded optic and burst throat seal
  {ZC_LONGCOAT,ZM_JACK,CT_PART,0x53476a,0x97c079,0x383c4a}, // Sick passenger | Faded formalwear, ear jack and exposed crop
  {ZC_HARNESS,ZM_CAGE,CT_BUZZ,0x7d7145,0xc7d85c,0x484e45}, // Filter tender | Broken airway brace and a leaking crop
  {ZC_SUIT,ZM_LENS,CT_SLICK,0x535f77,0xe0b989,0x2a2f3e}, // Auditor | Broken retina reader and trailing spine
  {ZC_TRAVEL,ZM_CABLE,CT_CROP,0xc3753d,0xefe29d,0x675844}, // Return visitor | Dangling leads and a crushed travel camera
  {ZC_SUIT,ZM_JACK,CT_PIXIE,0x75626a,0x76ccd4,0x423e45}, // Shift cashier | Old head port and shredded lapels
  {ZC_TRAVEL,ZM_RAM,CT_BUZZ,0x408899,0xed9356,0x706454}, // Stranded passenger | Damaged travel rig and mechanical pulling arm
  {ZC_WELD,ZM_CABLE,CT_CREW,0x9e5e37,0xf4dd81,0x4e4648}, // Boiler crew | Burned cabling above a ruptured pressure harness
  {ZC_PUFF,ZM_JACK,CT_TWISTS,0x4b6269,0xeeae75,0x33394c}, // Late arrival | Blown baffles and a fused socket
  {ZC_SLICKER,ZM_LENS,CT_BALDING,0x8c7043,0xeeb15d,0x4b5155}, // Fuel inspector | Scorched lens and swollen abdomen
  {ZC_HARNESS,ZM_CAGE,CT_BUZZ,0x68444a,0xf2905e,0x534551}, // Tank cleaner | Split steel jaw with an overloaded harness
  {ZC_GUARD,ZM_LENS,CT_BUZZ,0x2f4055,0x6698d6,0x29354a}, // Shield detail | Damaged visor, layered ceramic plate and riot optic
  {ZC_GUARD,ZM_CAGE,CT_BALD,0x47546a,0xd1bb93,0x333a48}, // Breach detail | Broken jaw cage, scarred shield and plate
  {ZC_GUARD,ZM_RAM,CT_BUZZ,0x3c4659,0x9d3039,0x2a303f}, // Recovery detail | Torn actuator seals and a ballistic shield
  {ZC_RAIL,ZM_CAGE,CT_CREW,0x304163,0xe6b566,0x282e42}, // Chief conductor | Wrecked jaw assembly, rail braid and peaked cap
  {ZC_RAIL,ZM_RAM,CT_BALDING,0x4a3749,0xe9ae62,0x393744}, // Relief conductor | Piston arm, brass facings and split cap
};

struct ZTailor {
  const ZCast &c;
  const ZPattern &a;
  const Look &l;
  const vec3 *j;
  int quality, seg;
  bool fineCut, mid, boss, wide, vest, shortLeg, longCut, apron, sporty;
  float bulk, build;
  Finish coat, trim, trouser, hide, tread, alloy, rim, enamel, lens, filament;
  ZTailor(const ZCast &cast, int level) : c(cast), a(zpatterns[&c-zcast]), l(c.look), j(c.sk.j), quality(level) {
    fineCut=level==0; mid=level<2; seg=fineCut?14:mid?9:6; boss=c.kind==Z_BOSS;
    wide=boss||c.kind==Z_BRUTE;
    vest=a.cut==ZC_WELD||a.cut==ZC_HARNESS; apron=a.cut==ZC_APRON;
    shortLeg=(a.cut==ZC_TRAVEL||a.cut==ZC_RACE)&&c.kind!=Z_CRAWLER;
    longCut=(a.cut==ZC_LONGCOAT||a.cut==ZC_IVORY||boss);
    sporty=a.cut==ZC_RACE||a.cut==ZC_BOARD;
    bulk=l.bulk; build=lerpM(1.f,bulk,.72f);
    coat=S(a.dye,M_GARB,a.cut==ZC_SLICKER?.29f:.73f,0,(a.cut==ZC_SUIT||boss?5.5f:a.cut==ZC_SLICKER?3.5f:7.5f)/16);
    trouser=S(a.legs,M_GARB,.72f,0,(a.cut==ZC_BOARD?1.5f:7.5f)/16);
    trim=S(a.tape,M_GARB,.54f,0,.53f);
    hide=S(0x302a31,M_PLAIN,.40f);
    tread=S(0x191b21,M_RUBBER,.78f);
    alloy=S(0x857867,M_STEEL,.43f,0,.68f);
    rim=S(boss?0xc19456:0xb0a38c,M_METAL,.31f,0,.69f);
    enamel=S(a.tape,M_STEEL,.43f,0,.35f);
    lens=S(0x1d1922,M_METAL,.1f,0,.77f);
    filament=S(a.tape,M_GLOW,.38f,.051f);
  }
  void sculpt(Bust &b, int q) const {
    b.q=q;
    b.key=c.seed*6827u;
    b.f=whoIs(l);
    FaceSpec &f=b.f;
    f.cut=a.hair;
    if (f.beard>2) f.beard=2;
    f.lopsided+=.54f;
    f.crook+=.36f*(c.seed&1?1:-1);
    // Preserve the person's underlying cheek and chin measurements.
    // Previously every normal passenger collapsed to the same hollow skull.
    float trait=float((c.seed>>3)%11)*.1f;
    f.s.k[FD_FAT]=clampf(.55f*f.s.k[FD_FAT]+(wide?.76f:c.kind==Z_BURSTER?.95f:-.51f-trait*.79f),-1.82f,1.65f);
    f.s.k[FD_CHINX]+=(trait-.45f)*1.45f;
    f.s.k[FD_BROW]+=boss?.6f:wide?.36f:-.06f;
    f.s.k[FD_NLEN]+=(float((c.seed>>1)%7)-3)*.14f;
    f.s.k[FD_NTIP]+=(float((c.seed>>6)%5)-2)*.21f;
    f.s.k[FD_EYE]+=a.mod==ZM_LENS?.38f:-.13f;
    f.part=0;
    f.s.k[FD_ZYGO]+=.46f;
    f.s.k[FD_MWID]+=.46f;
    f.s.k[FD_LIPS]-=.43f;
    f.s.k[FD_JAW]+=wide?.61f:-.31f;
    f.s.k[FD_AGE]+=c.kind==Z_RUNNER?.08f:.37f;
    f.open[c.seed&1]=.69f;
    f.lift[!(c.seed&1)]+=.21f;
    f.browSet-=.18f;
    f.hair=lerpM(f.hair,rgb(a.dye),sporty?.34f:.09f);
    BustMaker maker(b,l,q);
    maker.shape(); maker.skin(); maker.ears(); maker.brows(); maker.lashes();
    // Same head grid as the cast. Thin strand density for the 16-bit wound mesh.
    maker.q=0;
    maker.hair(); maker.beard();
  }

  // Sample a curved panel in metres, then recover the normals from the actual
  // surface (including the darts, compression folds and turned-under edges).
  template<class Surface>
  static void panel(MB &m, Finish mat, int u, int v, vec2 repeat, const Surface &point, bool wrap=false, bool flip=false) {
    Mesh &M=*m.out;
    uint32_t first=(uint32_t)M.v.size();
    auto at=[&](int i,int k)->Vtx& {return M.v[first+k*(u+1)+i];};
    m.st=mat;
    for(int k=0;k<=v;k++)for(int i=0;i<=u;i++){
      float s=float(i)/u,t=float(k)/v;
      m.vert(point(s,t),{1,0,0},{repeat.x*s,repeat.y*t});
    }
    for(int k=0;k<=v;k++)for(int i=0;i<=u;i++){
      vec3 x=at(i<u?i+1:wrap?1:u,k).p-at(i?i-1:wrap?u-1:0,k).p;
      vec3 y=at(i,std::min(k+1,v)).p-at(i,std::max(k-1,0)).p;
      vec3 n=flip?cross(x,y):cross(y,x);
      at(i,k).n=dot(n,n)>1e-14f?norm(n):vec3{0,1,0};
    }
    size_t i0=M.i.size();
    m.grid(first,v,u);
    if(flip) for(size_t i=i0;i<M.i.size();i+=3) std::swap(M.i[i+1],M.i[i+2]);
  }
  static float bump(float t,float at,float r) { return expf(-sq((t-at)/r)); }
  // The cut follows the silhouette of the underlying cavities. The turned-in
  // collar and yoke close it at the top even on a deeply hunched pose.
  vec3 jacket(float theta,float y,float extra=0) const {
    float x=cosf(theta),z=sinf(theta),front=std::max(0.f,x);
    float taper=smooth(1.37f,1.465f,y),waist=bump(y,1.084f,.082f);
    float loose=(a.cut==ZC_PUFF?.031f:a.cut==ZC_FUR?.020f:longCut||a.cut==ZC_BOARD?.014f:0);
    float cargo=std::max(0.f,l.belly)*.085f*bump(y,1.08f,.129f);
    float flare=smooth(1.01f,.77f,y);
    float dart=bump(y+.06f*z,1.171f,.116f);
    float drape=(a.cut==ZC_PUFF?.009f*cosf((y-.90f)*78):
      .0049f*sinf(y*80+z*4+x*6)*waist+.0043f*dart*sinf(y*59+5*x+8*z));
    drape+=.0023f*sinf(theta*16+6*y)*bump(y,1.31f,.135f);
    float chest=bump(y,1.283f,.108f);
    float rx=(.117f+.010f*chest-.010f*waist+.017f*flare)*bulk+(l.fem?.012f*chest*front:0);
    float rz=(.152f+.013f*chest-.015f*waist+.030f*flare)*bulk;
    float shelf=c.shW*bump(y,1.369f,.085f);
    rz=(rz+shelf+sqrtf(sq(rz-shelf)+.00049f))*.5f;
    rx=lerpM(rx+loose,.061f*build,taper)+extra+drape;
    rz=lerpM(rz+loose,.076f*build,taper)+extra+drape;
    return {x*rx+cargo*front*front-.014f*taper,y,z*rz};
  }
  void outerwear(MB &m) const {
    int col=fineCut?36:mid?20:11, rows=fineCut?35:mid?18:9;
    float hem=longCut?.77f:sporty?.988f:apron?.905f:.93f;
    auto edge=[&](float t,float y) {return y-(.018f+.010f*sinf(9*t+c.seed)+.016f*sinf(4*t))*smooth(hem+.065f,hem,y);};
    auto base=[&](float u,float v) {
      float t=u*TAU,y=lerpM(hem,1.46f,v);
      return jacket(t,edge(t,y),.0025f*sinf(t*13.f+.9f*y)*smooth(1.3f,.93f,y));
    };
    panel(m,coat,col,rows,{1.f,.55f},base,true);
    // Gathered neckline. Scrubs are turned down, rain shells stand up and
    // windproof coats fold outward into a different silhouette.
    if(a.cut!=ZC_HARNESS && a.cut!=ZC_GUARD && c.kind!=Z_SPITTER) {
      bool flared=longCut||a.cut==ZC_SLICKER||a.cut==ZC_PUFF;
      float rise=flared?.067f:a.cut==ZC_SCRUB||sporty?.024f:.043f;
      panel(m,a.cut==ZC_SUIT?trim:coat,col,fineCut?7:3,{.55f,.08f},[&](float u,float v){
        float t=TAU*u,g=smooth(-.23f,.84f,cosf(t)),rad=(flared?.016f:.010f)*v-.007f*smooth(.84f,1,v);
        vec3 p=jacket(t,1.452f,.004f+rad);
        p.y+=rise*v*(1-.65f*g)-.014f;
        p.x-=.012f*v;
        return p;
      },true);
    }
    bool tailored=a.cut==ZC_SUIT||longCut;
    // Curved front bib and undercollar. Keep these in the tearable stream.
    if(tailored){
      panel(m,S(boss?0x343542:0xc2bbad,M_GARB,.69f,0,.37f),mid?10:4,mid?14:6,{.12f,.33f},[&](float u,float v){
        return jacket((u-.5f)*(.14f+1.41f*v),1.134f+v*.301f,.006f);
      });
    }
    if(mid && (a.cut==ZC_SCRUB||sporty||a.cut==ZC_WELD||a.cut==ZC_UNIFORM||a.cut==ZC_TRAVEL||a.cut==ZC_PUFF)){
      // Sewn shoulder yoke, split at the zipper and piped around its lower edge.
      for(float side:{-1.f,1.f})for(int stripe=0;stripe<2;++stripe){
        panel(m,stripe?trim:S(lerpM(coat.col,hide.col,.51f),M_GARB,.65f,0,.36f),fineCut?18:10,stripe?2:6,{.33f,stripe?.009f:.075f},[&](float u,float v){
          float t=.082f+u*2.99f;
          float y=1.338f+.027f*cosf(t*2)+.010f*side;
          return jacket(t*side,stripe?y+.006f*v:lerpM(y,1.442f,v),stripe?.009f:.005f);
        },false,side<0);
      }
    }
    for(float side:{-1.f,1.f}) {
      auto band=[&](Finish f,float a0,float a1,float y0,float y1,float dz,int n=5) {
        panel(m,f,n,fineCut?4:1,{(a1-a0)*.155f,y1-y0},[&](float u,float v){
          return jacket(side*lerpM(a0,a1,u),lerpM(y0,y1,v),dz+.0015f*sinf(PI*v));
        },false,side<0);
      };
      if(tailored) {
        panel(m,boss?trim:S(lerpM(coat.col,trim.col,.39f),M_GARB,.42f,0,.33f),mid?5:3,mid?12:5,{.07f,.31f},[&](float u,float v){
          float t=side*(.04f+.75f*v+(u-.5f)*(.06f+.32f*v+.08f*bump(v,.78f,.10f)));
          return jacket(t,lerpM(1.129f,1.444f,v)-u*.025f,.010f+.007f*sinf(u*PI));
        },false,side<0);
        if(mid) for(int i=0;i<(boss?5:3);i++){
          m.st=boss?rim:hide;
          m.cyl(jacket(.34f*side,1.09f+i*.049f,.002f),jacket(.34f*side,1.09f+i*.049f,.013f),.006f,.006f,7);
        }
      }
      if(vest||apron||a.cut==ZC_GUARD||a.cut==ZC_SCRUB||a.cut==ZC_TRAVEL||a.cut==ZC_BOARD) {
        Finish f=vest||a.cut==ZC_SCRUB?trim:apron?S(a.tape,M_GARB,.74f,0,.53f):hide;
        if(!mid&&a.cut==ZC_GUARD) continue;
        for(int rear=0;rear<(mid?2:1);rear++) {
          panel(m,f,fineCut?5:2,fineCut?18:mid?10:5,{.04f,.47f},[&](float u,float v){
            float wa=.23f+(vest?.08f:.0f);
            float t=lerpM(a.cut==ZC_TRAVEL?.12f:apron?.73f:vest?.37f:.57f,.96f,v*v)+(u-.5f)*wa;
            return jacket(side*(rear?PI-t:t),lerpM(1.01f,1.444f,v),.011f+.0035f*sinf(u*PI));
          },false,rear?(side>0):(side<0));
        }
        if(mid&&vest){
          band(trim,.14f,1.81f,1.108f,1.156f,.008f,9);
          band(hide,.23f,1.35f,1.121f,1.136f,.012f,6);
        }
      }
      if(mid && !apron&&a.cut!=ZC_IVORY && c.kind!=Z_BURSTER) {
        float ht=a.cut==ZC_SUIT?.989f:a.cut==ZC_UNIFORM?1.203f:1.168f;
        if(c.kind!=Z_ARMOR) {
          band(coat,.41f,1.03f,ht,ht+.078f,.008f);
          band(side<0&&a.cut==ZC_UNIFORM?trim:hide,.39f,1.045f,ht+.063f,ht+.084f,.011f);
          m.st=alloy;
          vec3 b=jacket(.70f*side,ht+.069f,.014f);
          m.cyl(b,b+vec3{.004f,0,.004f*side},.004f,.004f,6);
        }
      }
      if(sporty||a.cut==ZC_SCRUB||a.cut==ZC_SLICKER){
        panel(m,trim,2,mid?12:6,{.026f,.42f},[&](float u,float v){
          return jacket(side*(1.22f+.125f*u-.84f*v*v),1.005f+.436f*v,.007f);
        },false,side<0);
      }
    }
    if(apron||a.cut==ZC_IVORY) {
      auto pinny=[&](float u,float v){
        float t=(u-.5f)*(apron?lerpM(2.51f,1.20f,v*v):5.64f);
        float y=lerpM(apron?.755f:.66f,apron?1.313f:1.09f,v)-.028f*sinf(t*11)*sq(1-v);
        return jacket(t,y,.015f+(.04f+.011f*sinf(t*15))*smooth(1.03f,.67f,y));
      };
      panel(m,apron?trim:coat,col,mid?15:7,{.58f,.52f},pinny);
    }
    if(a.cut==ZC_SUIT){
      panel(m,trim,4,mid?15:6,{.068f,.32f},[&](float u,float v){
        return jacket((u-.5f)*(.19f+.24f*(1-v)+.23f*bump(v,.92f,.065f))+.045f*sinf(v*6),1.127f+.30f*v+.022f*fabsf(u-.5f),.014f);
      });
    }
    if(!apron&&c.kind!=Z_BURSTER&&a.cut!=ZC_TRAVEL){
      panel(m,hide,col,mid?3:1,{1.f,.04f},[&](float u,float v){return jacket(u*TAU,.988f+.040f*v,.016f);},true);
      m.st=rim;
      vec3 p=jacket(-.08f,1.008f,.019f);
      m.box(p,{.007f,.019f,.029f});
      if(mid){m.st=tread;m.box(p+vec3{.006f,0,0},{.002f,.011f,.021f});}
    }
    if(mid&&!tailored&&!apron) {
      panel(m,hide,2,17,{.015f,.37f},[&](float u,float v){return jacket((u-.5f)*.10f,1.018f+.396f*v,.007f);});
      if(fineCut)for(int k=0;k<23;k++){
        m.st=alloy;
        m.box(jacket(0,1.073f+k*.014f,.009f),{.002f,.0016f,.004f});
      }
    }
  }

  void limbs(MB &m, int sd, bool arm) const {
    float side=sd?1.f:-1.f;
    int J=arm?(sd?J_SHR:J_SHL):(sd?J_HIPR:J_HIPL);
    vec3 A=j[J],B=j[J+1],C=j[J+2];
    vec3 d=norm(B-A),e=norm(C-B);
    bool sleeve=arm&&(a.cut==ZC_RACE||a.cut==ZC_HARNESS||a.cut==ZC_SCRUB||apron);
    bool shortCut=arm?sleeve:shortLeg;
    bool mech=arm&&sd&&a.mod==ZM_RAM;
    float end=mech?1.00f:shortCut?arm?.53f:.89f:arm?1.93f:1.901f;
    float start=arm?-.158f:-.06f;
    auto width=[&](float t) {
      if(arm){
        float cap=sqrtf(std::max(.08f,1-sq(sat((.063f-t)/.23f))));
        float r=.054f+.006f*bump(t,.10f,.43f)+.0075f*bump(t,.55f,.26f)-.005f*bump(t,1,.14f);
        if(t>1) r=lerpM(.051f,.035f,(t-1))+.008f*bump(t,1.32f,.28f);
        return build*(r+(a.cut==ZC_PUFF?.013f:a.cut==ZC_BOARD?.005f:sporty?-.005f:0))*(.055f+.945f*cap);
      }
      float r=lerpM(.096f,.061f,smooth(.16f,1,t))+.010f*bump(t,1.36f,.25f)-.012f*smooth(1.31f,1.85f,t);
      return build*r*(a.cut==ZC_BOARD?1.18f:sporty?.95f:1.f);
    };
    auto point=[&](float phi,float t,float extra) {
      float k=smooth(.82f,1.13f,t);
      vec3 axis=norm(lerpM(d,e,k)),f=norm(projPlane({1,0,0},axis)),v=cross(f,axis);
      vec3 centre=t<1?lerpM(A,B,t):lerpM(B,C,t-1);
      float r=width(t);
      float fold=sinf(phi*2+37*t)*(.0045f*bump(t,.90f,.20f)+.0032f*bump(t,1.78f,.25f));
      if(a.cut==ZC_PUFF&&arm) fold+=.006f*cosf(t*24);
      return centre+(f*cosf(phi)*(arm?1.f:1.075f)+v*sinf(phi))*(r+extra+fold);
    };
    int cols=fineCut?18:mid?11:7, rows=fineCut?28:mid?16:9;
    panel(m,arm?coat:trouser,cols,rows,{.38f,arm?.54f:.84f},[&](float u,float v){
      float p=u*TAU;
      return point(p,lerpM(arm?.062f:start,end,v)+.021f*sinf(p*6+c.seed)*sq(v),0);
    },true);
    auto cuff=[&](float t0,float t1,float dt,Finish f){
      panel(m,f,cols,mid?3:1,{.42f,.036f},[&](float u,float v){return point(u*TAU,lerpM(t0,t1,v),dt+.003f*sinf(PI*v));},true);
    };
    if(arm) {
      // Sweep a continuous set-in sleeve cap back inside the yoke instead of
      // planting a separate sphere over the moving shoulder.
      panel(m,coat,cols,mid?6:3,{.35f,.078f},[&](float u,float v){
        float phi=u*TAU;
        vec3 q=point(phi,.065f,.002f);
        vec3 dst=A+vec3{.048f*cosf(phi),.012f-.044f*side*sinf(phi),-.056f*side}*build;
        return lerpM(dst,q,v)+vec3{.006f*cosf(phi),.014f,.004f*side}*sinf(PI*v);
      },true);
      if(mid) {
        if(vest||a.cut==ZC_UNIFORM||a.cut==ZC_BOARD||a.cut==ZC_GUARD)cuff(.152f,.184f,.0035f,S(lerpM(coat.col,hide.col,.59f),M_GARB,.61f,0,.33f));
        if(vest||boss||a.cut==ZC_UNIFORM||a.cut==ZC_SCRUB||a.cut==ZC_GUARD) {
          auto patch=[&](float u,float v,float inset){
            return point(side*(-.73f+(u-.5f)*(1.08f-.22f*v)),.31f+.22f*v,inset);
          };
          panel(m,hide,6,6,{.067f,.059f},[&](float u,float v){return patch(u,v,.006f);},false,side<0);
          for(int k=0;k<3;k++){
            m.st=k==0?rim:enamel;
            float t=.25f+.2f*k;
            m.cyl(patch(.18f,t,.008f),patch(.50f,t+.11f,.011f),.003f,.002f,5,false);
            m.cyl(patch(.50f,t+.11f,.011f),patch(.82f,t,.008f),.002f,.003f,5,false);
          }
        }
      }
    }
    if(arm||!shortCut)cuff(end-.107f,end,.004f,vest||a.cut==ZC_UNIFORM||boss?trim:hide);
    if(mid&&(a.cut==ZC_WELD||a.cut==ZC_UNIFORM||a.cut==ZC_SCRUB||a.cut==ZC_RAIL||a.cut==ZC_BOARD)) {
      float t=arm?.24f:1.62f;
      cuff(t,t+.078f,.004f,trim);
      if(fineCut)cuff(t-.038f,t-.019f,.003f,trim);
    }
    if(sporty||mid) {
      panel(m,sporty?trim:hide,2,rows,{.012f,arm?.45f:.70f},[&](float u,float v){
        return point(-side*PI*.50f+(u-.5f)*(sporty?.22f:.068f),lerpM(.15f,end-.08f,v),.0045f);
      });
    }
    if(!arm&&mid&&!shortCut&&(vest||sporty||a.cut==ZC_GUARD||a.cut==ZC_SLICKER)){
      panel(m,hide,8,7,{.16f,.14f},[&](float u,float v){
        return point((u-.5f)*1.84f,(v-.5f)*.33f+1,.008f+.011f*sinf(PI*u)*sinf(PI*v));
      });
      if(fineCut)for(int i=0;i<3;i++){
        float t=.89f+i*.075f;
        panel(m,i==2?alloy:tread,7,2,{.09f,.024f},[&](float u,float v){return point((u-.5f)*1.33f,t+.049f*v,.020f);});
      }
    }
  }
  size_t base(MB &m,const Bust &b) const {
    outerwear(m);
    // The trouser yoke sits inside the jacket and bridges the hip roots.
    m.st=trouser;
    m.ball(j[J_PELVIS],{.118f*bulk,.127f,.166f*bulk},seg+4,mid?10:5);
    for(int sd=0;sd<2;sd++){ limbs(m,sd,true); limbs(m,sd,false); }
    Mood mood;
    mood.still=true; mood.brow=-.83f;
    mat4 head=zmat(c.at[ZB_HEAD],l.fem?.95f:1);
    size_t first=m.out->v.size();
    drawBust(m,b,head,head,mood,(int)(c.seed&1023),nullptr);
    return first;
  }

  // Hand frame is the same one as the claw and bite clips. +X runs down
  // the metacarpals and +Y is the palm normal, independent of arm twist.
  void hand(MB &m,int sd) const {
    bool motor=a.mod==ZM_RAM&&sd;
    bool glove=vest||a.cut==ZC_GUARD||boss||a.cut==ZC_SCRUB;
    float sign=sd?1.f:-1.f;
    Finish skin=S(c.tone*.85f,M_FLESH,.45f,0,.37f), red=S(0x651e23,M_GORE,.24f,0,.61f);
    Finish gloveMat=a.cut==ZC_SCRUB?S(0x498caa,M_PLAIN,.39f):hide;
    Finish f=motor?alloy:glove?gloveMat:skin;
    float h=wide?1.14f:l.fem?.94f:1;
    auto palm=[&](float t,float w,float y) {return vec3{t,y,sign*w}*h;};
    m.st=f;
    m.ball({.035f*h,0,0},{.056f*h,.023f*h,.043f*h},seg,mid?7:4);
    if(mid){
      m.ball(palm(.041f,-.024f,.008f),{.032f,.018f,.024f},seg,5);
      if(motor||glove){
        m.st=motor?enamel:tread;
        m.roundBox(palm(.043f,0,-.015f),{.032f,.009f,.034f},.009f);
        if(fineCut){
          m.st=alloy;
          for(int k=0;k<4;k++)m.cyl(palm(.024f,k*.015f-.022f,-.024f),palm(.062f,k*.016f-.024f,-.022f),.0025f,.003f,5,false);
        }
      }
    }
    for(int digit=-1;digit<4;digit++) {
      if(!mid&&digit==2)continue;
      bool thumb=digit<0;
      float z=thumb?-.035f:(digit-1.5f)*.019f;
      float len0=thumb?.061f:digit==3?.068f:digit==1?.094f:.086f;
      if(digit==2&&((c.seed/3+sd)%6==0))len0*=.58f;
      float curl=.59f+.31f*sinf(digit*2.7f+float(c.seed)+sd*3);
      vec3 p[4]={palm(thumb?.025f:.071f,z,thumb?.007f:-.002f)};
      for(int k=0;k<3;k++){
        float angle=thumb?.23f+.45f*k:curl*(k==0?.12f:k==1?.79f:1.55f);
        vec3 d=norm(vec3{cosf(angle),sinf(angle),sign*(thumb?-.6f+.42f*k:z*4.4f)});
        p[k+1]=p[k]+d*(len0*h*(k==0?.45f:k==1?.31f:.24f));
      }
      float r=(thumb?.0123f:digit==3?.0086f:.0101f)*h;
      int count=fineCut?3:mid?2:1;
      for(int k=0;k<count;k++){
        int i=k,jj=k+1==count?3:k+1;
        float rad=r*(1-.12f*k);
        m.st=motor?(k==1?alloy:enamel):k==0?f:glove?gloveMat:lerpBloody(skin,red,k==1?.48f:.72f);
        m.cyl(p[i],p[jj],rad,rad*(motor?.77f:.81f),fineCut?7:mid?5:4,false);
        if(fineCut||i==0){
          m.st=motor?tread:m.st;
          m.ball(p[i],{rad,rad,rad},fineCut?7:4,fineCut?4:3);
        }
      }
      if(mid){
        m.st=motor?rim:glove?gloveMat:red;
        m.ball(p[3],{r*.65f,r*.67f,r*.62f},fineCut?7:4,fineCut?4:3);
        if(fineCut&&!glove){
          vec3 n=norm(cross(norm(p[3]-p[2]),{0,0,1}));
          m.st=motor?rim:S(0xba9e80,M_PLAIN,.44f);
          m.cyl(p[2]+n*r*.62f,p[3]+n*r*.60f,.0038f,.0026f,6);
        }
      }
    }
  }
  static Finish lerpBloody(Finish a,Finish b,float w) {
    return S(lerpM(a.col,b.col,w),M_FLESH,lerpM(a.rough,b.rough,w),0,w);
  }
  void boot(MB &m,int sd) const {
    // Separate outsole, rand, welt, raised heel, reinforced vamp and ankle.
    float w=(wide?1.13f:1)*(l.fem?.95f:1), side=sd?1.f:-1.f;
    bool tall=vest||a.cut==ZC_GUARD||boss||longCut;
    Finish upper=sporty?S(a.legs,M_PLAIN,.48f):a.cut==ZC_IVORY?S(0xba9c85,M_PLAIN,.41f):hide;
    int n=fineCut?22:mid?12:8;
    auto section=[&](float y,float heel,float toe,float r,Finish f,float k=1.f) {
      return Ring{{(toe+heel)*.5f,y,0},{(toe-heel)*.5f,0,0},{0,0,r*w},f.col*k,f.mat,f.rough};
    };
    float rise=tall?.122f:sporty?.033f:.058f;
    Ring shaft[]={
      section(-ANKLE,-.063f,.178f,.052f,tread),section(-.073f,-.072f,.190f,.057f,tread),
      section(-.055f,-.070f,.192f,.057f,sporty?trim:tread),section(-.049f,-.067f,.185f,.056f,upper),
      section(-.032f,-.065f,.178f,.055f,upper),section(-.019f,-.064f,.162f,.053f,upper,1.31f),
      section(-.005f,-.061f,.099f,.05f,upper),section(.019f,-.064f,.066f,.049f,upper,.72f),
      section(rise*.86f,-.060f,.061f,.049f,upper),section(rise,-.064f,.064f,.052f,tall?alloy:upper)};
    m.st=upper;
    m.loft(shaft,10,n,true,.69f);
    if(!mid)return;
    for(int i=0;i<(fineCut?5:2);i++){
      float x=.056f+i*.014f,y=.032f-i*.013f;
      m.st=tall?tread:sporty?trim:alloy;
      m.cyl({x,y,-.035f*w},{x+.011f,y-.007f,.035f*w},.004f,.003f,5,false);
    }
    if(tall){
      m.st=alloy;
      m.cyl({0,.057f,side*.039f*w},{0,.057f,side*.056f*w},.022f,.019f,seg);
      m.st=enamel;
      m.cyl({0,.057f,side*.056f*w},{0,.057f,side*.059f*w},.011f,.010f,seg);
    }
  }
  void wire(MB &m, Finish mat, vec3 a0, vec3 a1, vec3 a2, float r0,float r1,int steps=7) const {
    int n=fineCut?steps:mid?4:2;
    vec3 last=a0;
    for(int k=1;k<=n;k++){
      float t=float(k)/n;
      vec3 p=lerpM(lerpM(a0,a1,t),lerpM(a1,a2,t),t);
      m.st=mat;
      m.cyl(last,p,lerpM(r0,r1,t-1.f/n),lerpM(r0,r1,t),fineCut?6:4,false);
      last=p;
    }
  }
  void forearm(MB &m,int sd) const {
    bool piston=sd&&a.mod==ZM_RAM;
    int bone=sd?ZB_FAR:ZB_FAL;
    vec3 axis=norm(zin(c.at[bone],j[sd?J_HAR:J_HAL]));
    vec3 f=norm(projPlane({1,0,0},axis)),v=cross(f,axis);
    auto pt=[&](float t,float phi=0,float r=0){return axis*(FARM*t)+(f*cosf(phi)+v*sinf(phi))*r*build;};
    auto sleeve=[&](Finish mat,float a0,float a1,float r0,float r1){
      m.st=mat;m.cyl(pt(a0),pt(a1),r0*build,r1*build,seg);
    };
    if(piston){
      sleeve(tread,-.02f,.21f,.052f,.047f);
      sleeve(alloy,.118f,.25f,.054f,.055f);
      sleeve(tread,.24f,.88f,.030f,.021f);
      sleeve(hide,.71f,.998f,.041f,.029f);
      sleeve(enamel,.73f,.80f,.045f,.043f);
      sleeve(rim,.935f,.985f,.036f,.033f);
      for(int k=0;k<4;k++){
        float phi=k*PI*.50f-.30f;
        m.st=k==1?enamel:alloy;
        m.cyl(pt(.19f,phi,.041f),pt(.48f,phi,.038f),.014f,.012f,seg,false);
        m.st=rim;
        m.cyl(pt(.48f,phi,.038f),pt(.84f,phi,.030f),.007f,.007f,mid?9:5,false);
        if(mid){
          m.st=tread;m.cyl(pt(.436f,phi,.038f),pt(.479f,phi,.038f),.013f,.013f,8);
          wire(m,k%2?hide:S(0x823e2b,M_RUBBER,.64f),pt(.16f,phi+.6f,.044f),pt(.55f,phi+.93f,.077f),pt(.81f,phi+.33f,.032f),.005f,.004f);
        }
      }
      m.st=tread;m.ball({0,0,0},{.061f,.061f,.061f},seg,mid?8:4);
    } else if(a.mod==ZM_CAGE||(!sd&&(a.cut==ZC_RACE||a.cut==ZC_SCRUB||a.cut==ZC_BOARD))){
      float rr=a.mod==ZM_CAGE?.045f:.036f;
      sleeve(hide,.71f,.91f,rr+.007f,rr);
      sleeve(alloy,.74f,.79f,rr+.009f,rr+.008f);
      if(mid){
        vec3 n=f;
        m.st=tread;
        m.cyl(pt(.805f)+n*(rr-.011f),pt(.805f)+n*(rr+.017f),.031f,.025f,seg);
        m.st=lens;
        m.cyl(pt(.805f)+n*(rr+.017f),pt(.805f)+n*(rr+.020f),.021f,.020f,seg);
        m.st=filament;
        m.cyl(pt(.805f)+n*(rr+.021f)-v*.012f,pt(.805f)+n*(rr+.021f)+v*.008f,.0024f,.0024f,6);
      }
    }
  }

  // Sample the individual skull instead of balancing ornaments on a fixed
  // sphere. Split rows at the lip line so mandible repairs move with the jaw.
  static vec3 cheek(const Bust &b,float row,float column,float distance) {
    int r=int(row),k=int(floorf(column));
    auto p=[&](int i,int j){return b.grid[gid(i,j)];};
    float u=column-k,v=row-r;
    vec3 x=p(r,k+1)-p(r,k-1),y=p(r+1,k)-p(r-1,k);
    vec3 position=lerpM(lerpM(p(r,k),p(r,k+1),u),lerpM(p(r+1,k),p(r+1,k+1),u),v);
    return position+norm(cross(y,x))*distance;
  }
  void chassis(MB &m,const Bust &b,bool jaw) const {
    bool cage=a.mod==ZM_CAGE||boss;
    bool optic=a.mod==ZM_LENS||a.mod==ZM_RAM||boss;
    int side=int(c.seed&1);
    float s=side?1.f:-1.f;
    Finish rust=S(0x653a2c,M_STEEL,.51f,0,.39f),dry=S(0x5c1e24,M_GORE,.44f,0,.28f);
    if(jaw) {
      // The brace is mounted on the piece that actually comes off.
      for(float dir:{-1.f,1.f}){
        if(!cage&&dir!=s)continue;
        if(!cage&&a.mod!=ZM_RAM&&a.mod!=ZM_JACK)continue;
        auto at=[&](float t,float v,float d) {
          float h=(cage?16.5f:20.f)+3.6f*t+(cage?9.8f:5.5f)*v;
          return cheek(b,h,dir*lerpM(cage?.1f:11.f,29.f,t),d);
        };
        panel(m,cage?(boss?rim:S(0x554f4e,M_METAL,.37f,0,.57f)):rust,fineCut?15:mid?9:5,mid?6:2,{.09f,.033f},
             [&](float u,float v){return at(u,v,.0035f+.004f*sinf(v*PI));},false,dir<0);
        if(!mid)continue;
        for(int k=0;k<(cage?6:3);k++){
          float t=.08f+k*(cage?.16f:.32f);
          m.st=k==2?rust:tread;
          m.cyl(at(t,.1f,.005f),at(t,.9f,.009f),.0027f,.002f,5);
          if(fineCut){
            m.st=rim;
            m.cyl(at(t,.08f,.004f),at(t,.08f,.009f),.0021f,.0021f,6);
          }
        }
      }
      return;
    }
    const vec3 e=c.eye[side];
    if(optic){
      auto axial=[&](float x,float z=0,float y=0){return e+vec3{x,y,s*z};};
      m.st=tread;m.cyl(axial(-.009f),axial(.011f),.0275f,.0245f,seg+5);
      m.st=alloy;m.cyl(axial(.009f),axial(.015f),.0246f,.0229f,seg+5);
      m.st=tread;m.cyl(axial(.015f),axial(.016f),.0208f,.0205f,seg+5);
      m.st=lens;m.ball(axial(.015f),{.0049f,.015f,.015f},seg+2,mid?7:4);
      if(mid){
        for(int k=0;k<8;k++){
          float t=k*PI*.25f+.18f;
          m.st=k==5?dry:k==6?enamel:rim;
          m.cyl(axial(.015f,.0176f*cosf(t),.0176f*sinf(t)),axial(.017f,.0204f*cosf(t+.09f),.0204f*sinf(t+.09f)),.0015f,.0013f,5,false);
        }
        m.st=rust;
        for(int k=0;k<2;k++){
          vec3 q=axial(.019f,.0095f,.0029f),end=axial(.019f,-.0079f,k?-.0091f:.0093f);
          m.cyl(q,end,.0009f,.0005f,4,false);
        }
      }
    }
    if(mid){
      for(int k=0;k<2;k++){
        if(optic&&k==side)continue;
        vec3 iris=c.eye[k]+vec3{.01425f,0,0};
        m.st=lens;m.ball(iris,{.0006f,.00235f,.0015f},9,5);
        if(fineCut) {
          m.st=alloy;m.ball(iris+vec3{.00042f,.0011f,.00075f},{.00037f,.00059f,.00058f},6,4);
        }
      }
    }
    float port=a.mod==ZM_JACK?.020f:cage?.030f:.024f;
    vec3 p=cheek(b,54,30*s,.006f);
    vec3 n=norm(vec3{.31f,-.12f,s});
    auto disc=[&](Finish mat,float start,float end,float radius){
      m.st=mat;m.cyl(p+n*start,p+n*end,port*radius,port*radius*.96f,seg+4);
    };
    disc(tread,-.014f,.004f,1.10f);disc(rim,.003f,.006f,1.f);disc(alloy,.006f,.009f,.88f);
    disc(tread,.009f,.010f,.65f);
    if(mid) {
      disc(lens,.01f,.011f,.34f);
      // A broken temporal plate. One angled edge leaves the underlying wire exposed.
      auto temple=[&](float u,float v,float d){
        float r=lerpM(cage?33.f:40.f,67.f,v)+sinf(PI*u)*1.5f;
        float k=lerpM(cage?19.f:22.f,30.f,u)+2.4f*bump(r,54,8.f);
        return cheek(b,r,k*s,d);
      };
      if(optic||cage) {
        panel(m,boss?rim:alloy,fineCut?9:5,fineCut?17:8,{.053f,.09f},[&](float u,float v){
          return temple(u,v,.004f+.0035f*sinf(PI*u));
        },false,s<0);
        if(fineCut)for(int k=0;k<5;k++){
          float v=k*.069f+.083f;
          if(k==3)continue;
          m.st=k==2?rust:tread;
          m.cyl(temple(.11f,v,.006f),temple(.75f,v+.105f,.009f),.0018f,.0016f,6);
        }
      }
      // Anatomical chips, channels and suture staples on the untreated side.
      if(fineCut){
        float l0=35+(c.seed%4),k0=11+c.seed%3;
        vec3 prev=cheek(b,l0,-s*k0,.0021f);
        for(int k=1;k<=9;k++){
          float h=l0+k*1.6f+.85f*sinf(4.f*k),x=k0+k*1.85f;
          vec3 q=cheek(b,h,-s*x,.0014f);
          m.st=dry;m.cyl(prev,q,.00185f,.0014f,5,false);
          if(k%2){
            m.st=alloy;
            m.cyl(cheek(b,h-1.6f,-s*(x+.21f),.0026f),cheek(b,h+1.6f,-s*(x-.35f),.0026f),.0008f,.0009f,5,false);
          }
          prev=q;
        }
      }
    }
    if(mid&&(cage||optic||a.mod==ZM_CABLE)){
      // Crescent of patinated metal around the ear jack, with failed contacts.
      vec3 u=norm(cross(n,{0,1,0})),v=cross(n,u);
      auto bezel=[&](float t,float r,float h){return p+n*h+(u*cosf(t*s)+v*sinf(t*s))*r;};
      for(int q=0;q<11;++q){
        float phi=.14f+q*.5f;
        m.st=q==3||q==7?enamel:tread;
        m.cyl(bezel(phi,port*.87f,.010f),bezel(phi+.34f,port*.87f,.010f),.0020f,.0020f,5,false);
      }
      if(fineCut){
        for(int k=0;k<2;k++){
          vec3 q=cheek(b,64.f-3*k,(18.f+k)*s,.0019f);
          wire(m,k?rim:tread,bezel(2.1f+k*.25f,port,.009f),q+vec3{-.011f,.006f,s*.023f},q,.0023f,.00135f,7);
        }
      }
    }
    if(a.mod==ZM_CABLE||cage||a.cut==ZC_RACE){
      int count=a.mod==ZM_CABLE?5:2;
      for(int k=0;k<count;k++){
        if(!mid&&k>0)break;
        vec3 root=p+vec3{-.003f*k,.006f-.003f*k,.005f*s};
        vec3 tip={-.072f-.010f*k,-.045f-.021f*k,s*(.064f+.009f*k)};
        wire(m,k%2?tread:k==0?rim:rust,root,{-.031f,-.088f-.025f*k,s*(.116f+.005f*k)},tip,.004f,.003f,9);
        if(fineCut){
          m.st=k%2?enamel:rim;
          m.cyl(tip,tip+vec3{-.011f,-.003f,0},.005f,.004f,6);
        }
      }
    }
  }
  void eyes(MB &m) const {
    unsigned iris=c.kind==Z_SPITTER?0x9cff36:c.kind==Z_BRUTE||boss?0xff481c:c.kind==Z_BURSTER?0xffae1a:c.seed%3?0xff186a:0x21faff;
    for(int sd=0;sd<2;sd++){
      bool optic=sd==int(c.seed&1)&&(a.mod==ZM_LENS||a.mod==ZM_RAM||boss);
      vec3 p=c.eye[sd];
      // Aperture and pupil stay on the original light-up / extinguish binding.
      m.st=S(iris,M_GLOW,.29f,optic?.49f:.28f);
      if(optic){
        for(int k=0;k<(mid?6:1);k++){
          float t=k*TAU/6;
          if(k==4)continue;
          vec3 q=p+vec3{.0201f,.008f*sinf(t),.008f*cosf(t)};
          m.cyl(q,q+vec3{.0008f,.003f*cosf(t),-.003f*sinf(t)},.0013f,.0014f,5,false);
        }
        m.ball(p+vec3{.020f,0,0},{.0024f,.0048f,.0047f},mid?9:5,mid?5:3);
      } else {
        m.ball(p+vec3{.0122f,0,0},{.0021f,.0033f,.0035f},mid?12:5,mid?6:3);
      }
    }
  }
  // Caps and protective shells use their own group, not the skull. The same
  // crown therefore comes off on a helmet hit, a decapitation or a blast.
  void cap(MB &m) const {
    bool hard=a.cut==ZC_WELD,peaked=boss||a.cut==ZC_UNIFORM,reverse=a.cut==ZC_BOARD;
    bool flat=apron||a.cut==ZC_SCRUB;
    Finish nylon=hard?enamel:peaked?coat:flat?trim:S(lerpM(coat.col,trim.col,.32f),M_GARB,.69f,0,.21f);
    int n=fineCut?28:mid?16:9;
    auto crown=[&](float u,float v){
      float t=TAU*u,g=cosf(t);
      float turn=1.5705f*sat((v-.26f)/.74f);
      float r=(hard?.124f:.112f)*cosf(turn);
      float y=.052f+.024f*std::min(v/.26f,1.f)+(hard?.079f:.065f)*sinf(turn);
      if(peaked||flat) {
        float lip=smooth(.15f,.63f,v);
        r=(.112f+lip*(peaked?.019f:.006f))*(1-smooth(.62f,1,v));
        y=.052f+.087f*smooth(0,.76f,v)+.004f*v;
      }
      y+=(peaked?.021f:.011f)*g*r/.112f;
      return vec3{-.017f+g*r,y,(hard?.87f:.84f)*r*sinf(t)};
    };
    panel(m,nylon,n,mid?14:7,{.66f,.13f},crown,true);
    panel(m,peaked?hide:hard?alloy:coat,n,mid?4:1,{.66f,.029f},[&](float u,float v){
      return crown(u,.25f*v)+vec3{.003f*cosf(u*TAU),-.002f,.003f*sinf(u*TAU)};
    },true);
    if(!flat){
      for(int side=0;side<2;side++) {
        panel(m,hard?enamel:peaked?tread:nylon,mid?14:7,mid?4:1,{.24f,.08f},[&](float u,float v){
          float t=(u-.5f)*2.92f,g=reverse?-1.f:1.f;
          return vec3{-.012f+g*cosf(t)*(.095f+.068f*v),.069f-.022f*v-.009f*fabsf(t)+.004f*side,sinf(t)*(.090f+.013f*v)*g};
        },false,side==0);
      }
    }
    if(mid&&peaked){
      vec3 p{.107f,.114f,0};
      m.st=rim;
      m.cyl(p-vec3{.025f,0,0},p+vec3{.005f,0,0},.017f,.013f,seg);
      for(float s:{-1.f,1.f})for(int i=0;i<3;i++)
        m.cyl(p+vec3{.004f,i*.005f-.006f,s*.011f},p+vec3{-.004f,i*.008f-.001f,s*.032f},.002f,.0016f,5);
    }
    if(hard){
      for(float s:{-1.f,1.f}){
        vec3 prev=crown(s*.051f,.24f);
        for(int i=1;i<=9;i++){
          float t=PI*i/9;
          vec3 q={-.017f+.114f*cosf(t),.082f+.074f*sinf(t)+.010f*cosf(t),s*.031f};
          m.st=alloy;m.cyl(prev,q,.005f,.005f,6,false);prev=q;
        }
      }
    }
  }

  // Neutral coordinates, bound explicitly to the chest. Small hardware is
  // kept rigid instead of being mistaken for a sleeve by the tear solver.
  void equipment(MB &m) const {
    m.X=mat4();
    vec3 n{1,0,0};
    auto mount=[&](vec3 p,vec3 half,Finish f,float bevel) {
      m.st=f;
      if(mid)m.roundBox(p,half,bevel);else m.box(p,half);
    };
    if(a.cut==ZC_TRAVEL){
      vec3 p=jacket(0,1.248f,.038f);
      mount(p,{.029f,.038f,.066f},tread,.009f);
      mount(p+vec3{.003f,.031f,0},{.028f,.009f,.064f},alloy,.004f);
      m.st=alloy;m.cyl(p,p+n*.062f,.034f,.038f,seg);
      m.st=tread;m.cyl(p+n*.061f,p+n*.070f,.038f,.035f,seg);
      m.st=lens;m.cyl(p+n*.068f,p+n*.072f,.031f,.029f,seg);
      if(mid) {
        m.st=alloy;
        for(float s:{-1.f,1.f})m.cyl(p+n*.073f,p+vec3{.073f,.024f,s*.014f},.001f,.0006f,4);
        for(float s:{-1.f,1.f})
          wire(m,hide,p+vec3{0,.032f,s*.060f},jacket(s*.43f,1.315f,.039f),jacket(s*.97f,1.432f,.003f),.005f,.006f);
      }
    }
    if(a.cut==ZC_SCRUB||a.cut==ZC_UNIFORM||a.cut==ZC_SLICKER||a.cut==ZC_SUIT||apron) {
      vec3 p=jacket(.53f,1.311f,.026f);
      bool radio=a.cut==ZC_UNIFORM||a.cut==ZC_SLICKER;
      mount(p,{.019f,.035f,.033f},radio?tread:trim,.006f);
      if(a.cut==ZC_SCRUB){
        m.st=S(0xa4112b,M_PLAIN,.6f);
        m.box(p+n*.020f,{.002f,.021f,.007f});m.box(p+n*.020f,{.002f,.007f,.021f});
      } else if(radio){
        m.st=tread;
        m.cyl(p+vec3{0,.023f,-.020f},p+vec3{-.012f,.114f,-.027f},.005f,.003f,7);
        if(mid){
          m.st=alloy;
          for(int i=0;i<5;i++)m.box(p+vec3{.019f,i*.008f-.026f,0},{.002f,.0015f,.024f});
          m.st=filament;m.box(p+vec3{.021f,.022f,.005f},{.001f,.003f,.009f});
        }
      } else if(mid){
        m.st=hide;
        m.box(p+vec3{.020f,.010f,-.014f},{.001f,.014f,.011f});
        for(int i=0;i<4;i++)m.box(p+vec3{.020f,i*.009f-.022f,.014f},{.001f,.002f,.011f});
      }
    }
    if(boss){
      for(float s:{-1.f,1.f}){
        vec3 p={.012f,1.435f,s*c.shW*.69f};
        m.st=hide;
        m.ball(p,{.077f,.021f,.064f},seg,mid?6:3);
        for(int k=0;k<3;k++){
          m.st=rim;
          wire(m,rim,p+vec3{-.059f,.006f,s*(.043f-k*.014f)},p+vec3{0,.035f,s*(.043f-k*.014f)},p+vec3{.062f,.006f,s*(.043f-k*.014f)},.004f,.004f);
        }
      }
      for(int k=0;k<3;k++){
        vec3 a0=jacket(.72f,1.375f,.018f),a1=jacket(.26f,1.219f,.117f),a2=jacket(-.16f,1.337f,.016f);
        a1.y-=k*.029f;
        wire(m,k==2?alloy:rim,a0,a1,a2,.005f,.005f,10);
      }
    }
    if(a.cut==ZC_BOARD||vest||a.cut==ZC_PUFF||c.kind==Z_SPITTER||boss){
      vec3 p=jacket(PI,1.296f,.035f);
      bool rack=vest||boss||c.kind==Z_SPITTER;
      mount(p,{.060f,.116f,.099f},rack?tread:coat,.023f);
      for(float s:{-1.f,1.f}){
        m.st=rack?alloy:hide;
        vec3 u=p+vec3{-.046f,-.084f,s*.064f};
        m.cyl(u,u+vec3{0,.19f,0},.030f,.028f,seg);
        m.st=rack?enamel:trim;
        m.cyl(u+vec3{0,.154f,0},u+vec3{0,.187f,0},.032f,.032f,seg);
        if(mid)wire(m,rack?hide:trim,u+vec3{0,.187f,0},{p.x-.047f,1.489f,s*.109f},jacket(s*2.15f,1.39f,0),.008f,.009f);
      }
      if(mid){
        m.st=alloy;
        for(int k=0;k<6;k++)m.box(p+vec3{-.061f,.063f-k*.021f,0},{.006f,.004f,.035f});
      }
    }
  }
  void abrasion(Vtx &x,vec3 off) const {
    if(x.m[0]==M_GLOW||x.m[0]==M_FLESH||x.m[0]==M_GORE)return;
    const vec3 p=x.p;
    float oxid=znoise(p*19.f+off),chip=znoise(p*90.f-off);
    float dry=smooth(.64f,.78f,oxid+.08f*chip);
    float soil=lerpM(.70f,1.f,chip)*lerpM(.75f,1.f,smooth(.025f,.3f,p.y));
    vec3 col=vec3{x.c[0]/255.f,x.c[1]/255.f,x.c[2]/255.f}*soil;
    col=lerpM(col,rgb(0x61242a),dry*.73f);
    if(x.m[0]==M_STEEL&&chip>.87f)col=lerpM(col,rgb(0x926443),.53f);
    x.c[0]=MB::b8(col.x);x.c[1]=MB::b8(col.y);x.c[2]=MB::b8(col.z);
  }
  void armour(MB &m) const {
    // All facing pieces share the removable plate mask. The amber accents in
    // Last Call's finale are still applied separately by the mission draw.
    for(float side:{-1.f,1.f}){
      for(int shell=0;shell<3;shell++){
        float y0=.014f-.047f*shell;
        panel(m,shell==1?alloy:S(0x425269,M_STEEL,.48f,0,.32f),mid?10:4,mid?5:2,{.154f,.054f},[&](float u,float v){
          float z=lerpM(.009f,.158f,u),y=y0+.042f*v+.024f*u;
          return vec3{.157f-.030f*u*u+.005f*sinf(v*PI),y,z*side};
        },false,side<0);
      }
      m.st=enamel;
      vec3 p{.150f,.069f,side*.018f};
      m.cyl(p,p+vec3{-.007f,.023f,side*.088f},.007f,.006f,7);
      if(mid){
        for(int k=0;k<4;k++){
          vec3 q{.177f,-.118f+(k%2)*.012f,side*(.021f+k*.024f)};
          m.st=k==0?enamel:alloy;m.cyl(q-vec3{.013f,0,0},q,.005f,.005f,6);
        }
      }
    }
  }
};
