#include "Watch.inc"
struct Outfit;
namespace Chrome {
struct WearState {
  uint8_t parts=0,power=0,installing=0;
  float spring=0,shield=0,reflex=0,surgery=-1;
};
static WearState wardrobe();
static void wear(MB,const Skel&,const Look&,const Outfit&);
}
struct Outfit {
  int lod, detail;
  bool nearHead;
  const Bust *face;
  const Mesh *shoes = nullptr, *hand[2] = {}, *hat = nullptr, *glasses = nullptr;
  int only = 0;  // 1 legs, 2 trunk and what is worn on it, 3 and 4 an arm each, 5 head: so that several helpers can work on one person. 0: all of him
  uint8_t cut = 0;  // GB_ bits of the groups that have been torn off and must not be built into this body
  Chrome::WearState hardware{};
  int assignment=0; // Snapshot of the issued kit before a draw job is handed off.
  bool loose = false;  // a severed arm is drawn at its own shoulder, not welded back through the empty chest
};
static Outfit outfitFor(const Skel &s, const Look &L, int lod) {
  const vec3 head = s.j[J_HEAD] + norm(s.j[J_NECK] - s.j[J_CHEST]) * HEAD_UP;
  // A full speaking portrait keeps movable lips and eyelids during a wide
  // dialogue shot. Preserve the lower-cost face for distant crowd work.
  const bool castClose=lod==0&&(watchLook(L)||(L.lcRole==C_DEX&&NW::active()));
  const bool close_ = lod < 2 && len(head - gLens) * gLensZoom < (castClose?7.4f:npcBenchmark(L)||lod!=0 ? 3.4f : 4.65f);
  const int Q = L.hero || close_ ? 2 : lod ? 0 : 1;
  const Bust *face = nullptr;
  if (lod == 1 && !gFacesNow && len(head - gLens) * gLensZoom > 10) {  // in the middle distance he goes without a face for the few pictures until a helper has made it
    face = gShelf.find(L, 0, false, 99);
    if (!face) lod = 2;
  }
  if (lod < 2 && !face) face = &bustOf(L, close_);
  if (lod == 0 && !close_ && len(head - gLens) * gLensZoom < (npcBenchmark(L)?6.5f:8.f)) expectFace(L, 1);
  if (lod == 2 && len(head - gLens) * gLensZoom < 46) expectFace(L, 0);  // on foot, at a wheel or on a saddle: soon his head will be wanted
  // Keep the normal face requests above. A sudden camera turn must find the same heads ready.
  if (lod < 2 && gActorView.active) {
    if (gActorView.off(s, false))
      lod = 2;  // still pose a caster for the cached far shadow and the static city reflected in car paint
    else if (face->q && gActorView.off(s, true)) {
      if (const Bust *mid = gShelf.find(L, 0, gFacesNow)) face = mid;
    }
  }
  // The distant street head has its own silhouette mesh. A body downgraded
  // above must not also enqueue a cached portrait into the reflection pass.
  if (lod >= 2 && !npcBenchmark(L)) face = nullptr;
  Outfit kit{lod, Q, close_, face};
  if(L.lcRole==C_DEX && NW::active())kit.assignment=NW::uniform();
  if(L.lcRole==C_TRASK && NW::active())kit.assignment=NW::rank();
  if(L.lcRole==C_DEX && !kit.assignment && lod<2)kit.hardware=Chrome::wardrobe();
  if (lod < 2 && npcBenchmark(L)) {
    kit.shoes = &shoeMesh(L.shoeT, Q);
    if (!close_) for (int i = 0; i < 2; i++) kit.hand[i] = &handMesh(i, std::min(Q, 1));
    if (L.hatT) kit.hat = &hatMesh(L.hatT, Q);
    if (Q && L.glasses) kit.glasses = &glassesMesh(L.age > .5f || (L.age < -1 && face->f.age > .6f) ? 2 : (int)(faceHash(L) >> 5) % 3, close_);
  }
  return kit;
}
// While the city's people are gathered, whoever goes into the mesh of the picture is left to helpers: see Cast.
// A curved panel, with physically separate face and lining. Meter-space UVs
// keep leather grain, weave and cloth sheen in scale with the game's jackets.
// All geometry belongs to the current draw job, including the fingers.
template<class Point>
static void lcPanel(MB &m,int n,int k,const Point &point,Finish outside,float sense,vec2 span,const Finish *inside=nullptr) {
  // Both subdivisions may reach 32 for close-up piping. Bound the fixed
  // scratch pad on both axes irrespective of the selected garment.
  n = std::max(1, std::min(n, 32));
  k = std::max(1, std::min(k, 32));
  vec3 p[33][33];
  for(int i=0;i<=n;++i)for(int j=0;j<=k;++j)
    p[i][j]=point(i/(float)n,j/(float)k);
  for(int lining=0;lining<=(inside?1:0);++lining){
    const float sign=lining?-sense:sense;
    m.st=lining?*inside:outside;
    const auto base=(uint32_t)m.out->v.size();
    for(int i=0;i<=n;++i) for(int j=0;j<=k;++j){
      const vec3 d=p[std::min(n,i+1)][j]-p[std::max(0,i-1)][j],
                 e=p[i][std::min(k,j+1)]-p[i][std::max(0,j-1)];
      const vec3 normal=norm(cross(d,e))*sign;
      m.vert(p[i][j]+normal*(lining?.0028f:0.f),normal,{span.x*j/k,span.y*i/n});
      if(m.st.mat==M_GARB) m.out->v.back().c[3]=72;
    }
    if(sign>0)m.grid(base,n,k);
    else for(int i=0;i<n;++i)for(int j=0;j<k;++j){
      const uint32_t a=base+i*(k+1)+j;
      m.tri(a,a+k+2,a+k+1);m.tri(a,a+1,a+k+2);
    }
  }
}

template<class Point>
static void lcCord(MB &m,int n,const Point &point,float r,Finish fin,int sides=6) {
  vec3 a=point(0.f);
  m.st=fin;
  for(int i=1;i<=n;i++) {
    vec3 b=point(i/(float)n);
    if(len2(a-b)>1e-10f)m.cyl(a,b,r,r,sides,false);
    a=b;
  }
}

#include "chrome/Underweave.inc"
static void lcWear(MB &m,const vec3 *j,const Look &l,const Outfit &kit,bool crown,bool armL,bool armR,bool legL,bool legR) {
  const int role=l.lcRole,Q=kit.detail;
  const mat4 was=m.X;
  const Finish prev=m.st;
  const bool dex=role==C_DEX;
  const unsigned ac=role>=C_SLEDGE&&role<=C_WRENCH?GANG_COL[role-C_SLEDGE]:dex?0x4df9de:role==C_MINA?0x6eedcd:0xe9a954;
  const Finish carbon=S(0x191a21,M_PLAIN,.39f), edge=S(0x535360,M_METAL,.37f,0,.68f),
               steel=S(0xa6b6bd,M_METAL,.28f,0,.78f), ochre=S(0xd19a48,M_METAL,.27f,0,.72f),
               led=S(ac,M_GLOW,.31f,.075f), soft=S(ac,M_GLOW,.41f,.031f);
  const int sides=Q==2?16:Q?12:8;
  if(crown){
    const vec3 hd=j[J_HEAD], x=norm(j[J_LOOK]-hd), y=norm(projPlane(hd-j[J_NECK],x));
    m.X=frame(x,y,cross(x,y),hd,l.fem?.95f:1.f);
    auto rod=[&](vec3 a,vec3 b,float r,Finish f){m.st=f;m.cyl(a,b,r,r,Q?8:5);};
    auto button=[&](vec3 p,float o,float r,Finish f){
      m.st=f;m.cyl(p,p+vec3{0,0,o*.006f},r,r*.90f,sides);
    };
    if (dex || role==C_KILO || role==C_SABLE || role==C_BROKER || role==C_LORRAINE || role==C_MO || role==C_LOTT) {
      // Concentric comms jack, with its own retaining yoke and contacts.
      const float o=dex?-1.f:1.f;
      const bool fine=role==C_BROKER || role==C_LORRAINE;
      vec3 a{-.010f,-.004f,o*.075f};
      const float rad=fine?.012f:.017f;
      button(a,o,rad*1.12f,fine?ochre:carbon);
      a.z+=o*.005f;
      button(a,o,rad*.86f,fine?ochre:steel);
      a.z+=o*.005f;
      button(a,o,rad*.60f,carbon); a.z+=o*.005f;
      button(a,o,rad*.33f,fine?ochre:led);
      if(Q){
        lcCord(m,11,[&](float t){float w=t*3.2f+.31f;return vec3{-.010f+cosf(w)*.019f,-.007f+sinf(w)*.027f,o*(.076f+.007f*sinf(w))};},
               fine?.0021f:.0036f,fine?ochre:edge);
        rod({.007f,-.004f,o*.079f},{.021f,-.015f,o*.071f},.0028f,fine?ochre:carbon);
        if(fine){
          rod({-.012f,-.011f,.082f},{-.008f,-.043f,.085f},.0016f,ochre);
          m.st=ochre;m.ball({-.008f,-.045f,.085f},{.0038f,.010f,.0038f},9,5);
        } else {
          for(int i=0;i<3;i++)button({.015f+.0053f*i,.009f-.001f*i,o*(.075f-.002f*i)},o,.0017f,i==0?led:ochre);
        }
      }
    }
    if(role==C_VALE || role==C_LORRAINE) {
      const Finish rim=role==C_VALE?steel:ochre;
      for(float o:{-1.f,1.f}){
        lcCord(m,Q?28:12,[&](float t){
          const float c=cosf(TAU*t),d=sinf(TAU*t);
          const float u=sgn(c)*powf(fabsf(c),.66f),v=sgn(d)*powf(fabsf(d),.72f);
          return vec3{.084f-.006f*u,.014f+.013f*v+.002f*u,o*(.035f+.025f*u)};
        },.00115f,rim,5);
        rod({.078f,.021f,.058f*o},{.036f,.017f,.073f*o},.0017f,rim);
        rod({.036f,.017f,.073f*o},{-.021f,.011f,.078f*o},.0016f,edge);
        rod({.077f,.021f,.058f*o},{.069f,.020f,.061f*o},.0018f,soft);
      }
      rod({.091f,.016f,-.010f},{.091f,.016f,.010f},.0013f,rim);
    }
    if(role==C_MOTH || role==C_KILO || role==C_SLEDGE) {
      const bool raised=role!=C_SLEDGE;
      const float r=role==C_MOTH?.031f:raised?.025f:.017f;
      const float w=raised?.034f:.0315f;
      const float high=raised?.064f:.015f;
      const Finish glass=S(raised?0x18414c:0x431820,M_METAL,.12f,0,.57f);
      rod({.084f,high,-w},{.084f,high,w},raised?.0052f:.0035f,edge);
      for(float o:{-1.f,1.f}) {
        vec3 p{raised?.074f:.071f,high,w*o};
        vec3 d=norm(vec3{1.f,raised?.22f:0.f,.22f*o});
        m.st=carbon;m.cyl(p-d*.012f,p+d*.012f,r*1.13f,r,sides);
        m.st=role==C_MOTH?ochre:edge;m.cyl(p+d*.012f,p+d*.016f,r,r*.94f,sides);
        m.st=raised?soft:led;m.cyl(p+d*.016f,p+d*.017f,r*.84f,r*.82f,sides);
        m.st=glass;m.cyl(p+d*.017f,p+d*.018f,r*.70f,r*.70f,sides);
        if(!raised){
          m.st=led;m.cyl(p+d*.018f,p+d*.019f,.0047f,.0041f,sides);
          m.st=S(0xff9a73,M_GLOW,.21f,.134f);m.ball(p+d*.019f,{.0015f,.0016f,.0016f},8,4);
        }
        rod({.068f,high,o*(w+r*.82f)},{.013f,high*.64f,o*.076f},raised?.0065f:.0038f,carbon);
        if(raised) rod({.013f,high*.64f,o*.076f},{-.065f,.031f,o*.071f},.0072f,edge);
        if(Q)rod({.052f,high*.94f,o*(w+r*.98f)},{.037f,high*.83f,o*(w+r*1.18f)},.0024f,soft);
      }
    }
    if(role==C_WRENCH){
      auto curve=[](float v,float u){
        float a=(2*u-1)*1.34f;
        return vec3{.012f+.090f*cosf(a)-v*.006f,.049f-v*.073f+.0035f*cosf(4.f*a),sinf(a)*.091f};
      };
      lcPanel(m,5,Q?24:12,curve,S(0x964520,M_METAL,.14f,.041f,.62f),-1,{.25f,.073f},&carbon);
      for(float v:{0.f,1.f})lcCord(m,18,[&](float u){return curve(v,u);},v?.0028f:.0052f,v?led:carbon);
      for(float o:{-1.f,1.f}) {
        button({.006f,.015f,.075f*o},o,.032f,carbon);
        button({.006f,.015f,.080f*o},o,.022f,steel);
        button({.006f,.015f,.085f*o},o,.014f,edge);
        button({.006f,.015f,.090f*o},o,.005f,led);
      }
    }
    if(role==C_MINA)for(float o:{-1.f,1.f}) {
      button({-.008f,.002f,o*.101f},o,.017f,soft);
      button({-.008f,.002f,o*.106f},o,.011f,carbon);
    }
  }
  m.X=mat4();
  const vec3 across=norm(j[J_SHR]-j[J_SHL]), up=norm(j[J_CHEST]-j[J_PELVIS]), forward=norm(cross(up,across));
  auto band=[&](vec3 a,vec3 b,float ra,float rb,Finish fin){
    m.st=fin;m.cyl(a,b,ra,rb,sides);
  };
  if(legL && role==C_KILO){
    const vec3 hip=j[J_HIPL],knee=j[J_KNL],foot=j[J_HIPL+2],axis=norm(j[J_HIPL]-j[J_HIPR]);
    const vec3 pivot=knee+axis*.086f;
    for(int i=0;i<2;++i){
      vec3 t=norm((i?foot:hip)-knee), a=knee+t*.21f;
      const float rad=i?.076f:.091f;
      band(a-t*.026f,a+t*.026f,rad,rad,carbon);
      band(a-t*.022f,a-t*.015f,rad+.002f,rad+.002f,soft);
      for(float o:{-1.f,1.f}) {
        vec3 offset=forward*(o*.023f);
        band(pivot+offset*.8f,a+axis*rad+offset,.0085f,.007f,steel);
      }
    }
    band(pivot-axis*.030f,pivot+axis*.014f,.049f,.044f,edge);
    band(pivot+axis*.014f,pivot+axis*.017f,.032f,.032f,led);
    band(pivot+axis*.017f,pivot+axis*.022f,.023f,.019f,carbon);
  }
  if(dex && Q)for(int i=0;i<2;++i) {
    if(!(i?legR:legL))continue;
    int a=i?J_HIPR:J_HIPL;
    vec3 boot=j[a+2],t=norm(j[a+1]-boot);
    band(boot+t*.075f,boot+t*.153f,.061f,.067f,carbon);
    band(boot+t*.13f,boot+t*.144f,.068f,.069f,edge);
    if(i)band(boot+t*.132f,boot+t*.137f,.069f,.070f,soft);
  }
  for(int i=0;i<2;++i){
    if(!(i?armR:armL))continue;
    int a=i?J_SHR:J_SHL;
    vec3 shoulder=j[a],el=j[a+1],w=j[a+2],t=norm(el-w),upper=norm(shoulder-el);
    const float sign=i?1.f:-1.f;
    vec3 out=norm(projPlane(across*sign+t*.15f,t));
    if(role==C_WRENCH && i) {
      // Socket, split forearm armour, paired pistons, service rings.
      band(el,el+upper*.18f,.051f,.071f,steel);
      band(el+upper*.125f,el+upper*.155f,.071f,.072f,carbon);
      band(el+upper*.131f,el+upper*.138f,.072f,.073f,soft);
      m.st=edge;m.ball(el,{.061f,.061f,.061f},sides,8);
      band(el+out*.05f,el+out*.067f,.039f,.034f,steel);
      band(el+out*.067f,el+out*.072f,.024f,.024f,carbon);
      band(el+out*.072f,el+out*.074f,.013f,.013f,led);
      band(w,el,.031f,.056f,edge);
      band(w+t*.057f,w+t*.194f,.042f,.061f,steel);
      for(int k=0;k<4;k++){
        vec3 dir=cross(t,out)*sinf(k*PI*.5f)+out*cosf(k*PI*.5f);
        band(w+t*.043f+dir*.033f,w+t*.203f+dir*.054f,.006f,.009f,carbon);
        band(w+t*.022f+dir*.029f,w+t*.072f+dir*.036f,.004f,.005f,ochre);
      }
      band(w+t*.007f,w+t*.036f,.037f,.041f,carbon);
      band(w+t*.013f,w+t*.018f,.041f,.042f,led);
    } else if(role==C_SABLE && i) {
      // A miniature sealed cassette, clutched in the hand.
      vec3 palm=norm(j[J_PMR]-w), hx=norm(projPlane(-t,palm));
      m.X=frame(hx,palm,cross(hx,palm),w+hx*.078f+palm*.037f);
      m.st=carbon;m.roundBox({},{.048f,.008f,.031f},.0037f);
      for(float o:{-1.f,1.f}) {
        m.st=edge;m.box({0,.008f*o,0},{.042f,.001f,.019f});
        for(float u:{-.018f,.018f}){
          band({u,.009f*o,0},{u,.010f*o,0},.011f,.011f,steel);
          band({u,.010f*o,0},{u,.011f*o,0},.006f,.006f,carbon);
        }
        m.st=soft;m.box({0,.009f*o,.022f},{.034f,.001f,.0017f});
      }
      m.X=mat4();
    } else if(role==C_BROKER && !i) {
      band(w+t*.004f,w+t*.047f,.035f,.043f,ochre);
      for(float y:{.011f,.016f,.037f})band(w+t*y,w+t*(y+.0026f),.036f+y*.19f,.037f+y*.19f,carbon);
    } else if(dex || role==C_SLEDGE || role==C_MOTH || role==C_KILO || role==C_LORRAINE || role==C_VALE) {
      const float sz=l.bulk*(l.fem?.94f:1.f)*(role==C_MOTH?1.12f:1.f);
      band(w+t*.016f,w+t*.075f,.038f*sz,.050f*sz,carbon);
      band(w+t*.037f,w+t*.055f,.045f*sz,.048f*sz,role==C_LORRAINE?ochre:edge);
      if(i || role==C_VALE)band(w+t*.042f,w+t*.048f,.047f*sz,.048f*sz,soft);
      if(Q && !i && (dex || role==C_KILO || role==C_MOTH)){
        m.X=frame(out,t,cross(out,t),w+out*(.045f*sz)+t*.062f);
        m.st=edge;m.roundBox({0,0,0},{.009f,.042f,.025f},.006f);
        m.st=carbon;m.roundBox({.009f,0,0},{.003f,.035f,.021f},.0025f);
        for(int z=0;z<4;z++){
          m.st=z<3?soft:ochre;m.box({.012f,-.017f+.009f*z,0},{.001f,.002f,.015f-.003f*z});
        }
        m.X=mat4();
      }
      if(Q && (role==C_MOTH || role==C_SLEDGE || (dex&&i))) {
        const vec3 mid=el+upper*.104f;
        const float r=.061f*sz;
        band(mid,mid+upper*.045f,r,r*1.04f,role==C_SLEDGE?S(0x921e27,M_CLOTH):carbon);
        band(mid+upper*.008f,mid+upper*.014f,r*1.04f,r*1.06f,dex?ochre:soft);
      }
    }
  }
  m.X=was;m.st=prev;
}
#include "NeonPortrait.inc"
#include "Atelier.inc"
static bool (*gLend)(const MB &m, const Skel &s, const Look &L, int lod, const Mood &mood) = nullptr;
static void drawPerson(MB &m, const Skel &s, const Look &L, int lod, const Mood &mood = Mood(),
                       const Outfit *prepared = nullptr, mat4 *later = nullptr) {  // lod 0 near, 1 middle, 2 far
  if (!prepared && gLend && gLend(m, s, L, lod, mood)) return;
  vec3 j[J_N];
  memcpy(j, s.j, sizeof j);
  {  // the joints are those of the simulation; the head is carried a little higher than they say
    const vec3 rise = norm(j[J_NECK] - j[J_CHEST]) * HEAD_UP;
    j[J_HEAD] += rise, j[J_LOOK] += rise;
  }
  static thread_local auto scratch = std::make_unique<Skin>();
  Skin &sk = *scratch;
  sk.mb = &m;
  const Outfit kit = prepared ? *prepared : outfitFor(s, L, lod);
  // The last job of this helper may have been a part of somebody else, and that leaves things half way.
  sk.gather = 1, sk.elbow = 0, sk.lap = sk.upper = sk.side = sk.trunks = sk.disc = 0;
  sk.level0 = .10f, sk.level1 = .45f, sk.sink = .0030f, sk.dive0 = -1.02f, sk.dive1 = -.46f, sk.weld = .05f;
  sk.rooted = sk.keep = sk.stitch = sk.bent = false;
  if (watchLook(L)||(L.lcRole==C_DEX && kit.assignment>0)) {
    const Look issued=L.lcRole==C_DEX?watchIssue(L,kit.assignment):L;
    sk.seed=(npcKey(issued)%63)*.17f;sk.joins=0;sk.fine=1;
    Atelier::dress(m,sk,j,issued,kit,mood,later);
    return;
  }
  if (!npcBenchmark(L)||paddockLook(L)) {
    sk.seed=(npcKey(L)%63)*.17f;
    sk.joins = 0;
    sk.fine = 1;
    Atelier::dress(m, sk, j, L, kit, mood, later);
    return;
  }
  // Named cast only. Their original costume, face and silhouette remain intact.
  lod = kit.lod;
  const bool close_ = kit.nearHead;
  const int Q = kit.detail, sg = Q == 2 ? 40 : Q ? 18 : 8, tt = L.topT;
  const Bust *face = kit.face;
  const uint8_t cut = kit.cut;
  const bool legs = kit.only < 2, body = !kit.only || kit.only == 2, arms = !kit.only || kit.only == 3 || kit.only == 4,
             crown = (!kit.only || kit.only == 5) && !(cut & GB_HEAD);
  const bool legL = legs && !(cut & GB_LEGL), legR = legs && !(cut & GB_LEGR),
             armL = arms && kit.only != 4 && !(cut & GB_ARML), armR = arms && kit.only != 3 && !(cut & GB_ARMR);
  const vec3 flesh = face ? face->f.skin : L.skin;
  auto bluish = [](vec3 c) { return c.z > c.x * 1.45f && c.y > c.x * 1.05f; };
  const float lt = L.top.x + L.top.y + L.top.z;
  const int fabTop = tt == 0 ? 0 : tt == 1 ? 2 : tt == 3 ? 5 : tt == 4 ? 6 : tt == 5 ? 3 : tt == 6 ? 3 : bluish(L.top) && !L.wear ? 1 : L.wear & (WR_BADGE | WR_APRON) ? 7 : lt < .05f || (L.top.x > L.top.z * 2.2f && lt < .5f) ? 4 : 7,
            fabLeg = L.skirt ? 5 : tt == 4 ? 6 : tt == 6 ? 3 : bluish(L.pants) ? 1 : 7;
  sk.fab = lod < 2 ? fabLeg : -1;
  sk.fine = 1;
  sk.joins = 0;
  sk.seed = lod < 2 ? (float)(faceHash(L) & 63) * .37f : 0;
  const float bk = L.bulk;
  vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]),
       hf = norm(cross(up, hr)), sf = norm(cross(nu, sr)), pv = j[J_PELVIS], ch = j[J_CHEST], hd = j[J_HEAD];
  if (L.lcRole >= 0) {
    if (lod < 2) lcWear(m,j,L,kit,crown,armL,armR,legL,legR);
    if(L.lcRole==C_DEX && lod<2 && !kit.loose && kit.hardware.parts)
      Chrome::wear(m,s,L,kit);
  } else
  if (lod<2) {
    const unsigned key=faceHash(L);
    const bool unit=L.ndCrew>=0&&L.ndCrew<6;
    const unsigned accent=unit?GANG_COL[L.ndCrew]:L.hero?0x00edff:(L.wear&WR_BADGE)?0x388bff:ndColour(key>>4);
    const Finish led=S(L.streetRole?L.trim:rgb(accent),M_GLOW,.31f,.067f), shell=S(0x2a2b2c,M_METAL,.29f,0,.68f);
    mat4 was=m.X;
    if (crown&&(L.hero||unit||(L.glasses&&key%3==0))) {
      vec3 fx=norm(j[J_LOOK]-hd),uy=norm(projPlane(norm(hd-j[J_NECK]),fx));
      m.X=frame(fx,uy,cross(fx,uy),hd,L.fem?.95f:1);
      m.st=shell;
      m.ball({.084f,.008f,0},{.028f,.018f,.083f},12,6);
      for (float z:{-1.f,1.f}) {
        m.box({.045f,.006f,z*.073f},{.054f,.015f,.009f});
        m.cyl({-.008f,.002f,z*.076f},{-.008f,.002f,z*.093f},.028f,.023f,12);
      }
      m.st=led;
      m.box({.110f,.01f,0},{.002f,.004f,.069f});
      for(float z:{-1.f,1.f}) m.box({-.011f,.006f,z*.098f},{.013f,.004f,.003f});
    }
    if (body && !kit.loose && (unit||L.hero||(!L.streetRole&&key%4==0))) {
      m.X=frame(sf,nu,sr,ch);
      if (unit||L.hero||key%8==0) {
        float z0=-.137f*bk;
        m.st=shell;
        m.box({z0+.016f,-.015f,0},{.042f,.123f,.102f});
        m.box({z0-.015f,.069f,0},{.024f,.024f,.137f});
        m.st=led;
        m.box({z0-.040f,.071f,0},{.004f,.007f,.112f});
        // Six distinct back patches, using the same motifs as the crew selection screen.
        int pattern=unit?L.ndCrew:6;
        for(int i=0;i<3;i++){
          float dy=.031f-i*.033f, w=pattern==0?.069f-i*.020f:pattern==1?.022f+i*.022f:
                   pattern==2?(i==1?.067f:.032f):pattern==3?(i==1?.022f:.072f):pattern==4?.038f:.064f;
          float shift=pattern==4?(i-1)*.025f:pattern==5?(i==1?.017f:-.017f):0.f;
          m.box({z0-.031f,dy-.044f,shift},{.007f,.006f,w});
        }
        m.st=shell;
        for(float z:{-1.f,1.f})m.ball({-.02f,.064f,z*.155f*bk},{.084f,.039f,.055f},9,5);
        m.st=led;
        for(float z:{-1.f,1.f})m.box({-.022f,.079f,z*(.155f*bk+.046f)},{.029f,.003f,.004f});
      }
      m.st=shell;
      m.box({.105f*bk,.006f,-.076f},{.026f,.028f,.045f});
      m.st=led;
      m.box({.132f*bk,.013f,-.076f},{.004f,.007f,.034f});
    }
    if (Q && (unit||L.hero||(key&1))) for(int q=0;q<2;q++) {
      if (!(q?armR:armL))continue;
      m.X=was;
      vec3 el=j[q?J_ELR:J_ELL],hand=j[q?J_HAR:J_HAL],axis=norm(el-hand),p=lerpM(hand,el,.30f);
      m.st=shell; m.cyl(p-axis*.033f,p+axis*.033f,.056f,.062f,9);
      m.st=led; m.cyl(p,p+axis*.012f,.061f,.063f,9,false);
    }
    m.X=was;
  }
  auto ring = [&](float v, float lo, float ex, vec3 col, Mat mt = M_CLOTH) {  // body cross-section at height v, loosened by a factor plus a margin
    float t = smooth(0, .34f, v);
    const float v2 = slopeUp(v);
    vec3 r = norm(lerpM(hr, sr, t)), f = norm(lerpM(hf, sf, t)), w = torso(v2, L.fem);
    w.y += L.belly * .085f * expf(-(v - .13f) * (v - .13f) * 60);
    vec3 c = v < .36f ? pv + up * v : ch + nu * (v2 - .36f) - f * neckBack(v2);
    float b = v > .44f ? lerpM(1.f, bk, .4f) : bk;
    Sec o{c, r * (w.x * lo * b + ex), f, w.y * lo * b + ex, w.z * lo * b + ex, col, mt};
    if (lod < 2) {
      if (v < .30f && tt != 5) {  // a shirt hangs from the chest and does not follow the waist
        const float hang = L.skirt ? .3f : L.fem ? .34f : .95f, wx = L.fem ? .139f : .160f, wz = L.fem ? .092f : .103f, q = smooth(-.15f, -.05f, v) * hang;
        o.a = r * lerpM(len(o.a), std::max(len(o.a), wx * lo * b + ex), q);
        o.f = lerpM(o.f, std::max(o.f, wz * lo * b + ex), q), o.k = lerpM(o.k, std::max(o.k, wz * lo * b + ex), q);
      }
      o.b = o.b - nu * neckTilt(v2);  // a neckline is lower in front
      const float th = tt == 0 ? 1.f : tt == 5 ? .1f : .6f;
      auto g_ = [](float d, float w_) { return expf(-d * d / (w_ * w_)); };
      o.two = (L.fem ? .027f * g_(v - .315f, .062f) : .009f * g_(v - .345f, .050f) * bk) * th;
      o.rear = (L.fem ? .014f : .010f) * g_(v + .055f, .055f) * std::max(th, .5f) + .006f * g_(v - .36f, .06f) * th;
      o.fold = .20f + .55f * g_(v - .03f, .075f) + .25f * g_(v - .20f, .07f) * (L.belly < .3f) + .20f * g_(v - .42f, .05f);
      if (tt == 4) o.fold *= .5f;
      o.fold *= 1 - .62f * smooth(.24f, .38f, v);
    }
    return o;
  };
  float lift = .50f * sat(1 + dot(up, norm(j[J_KNL] + j[J_KNR] - j[J_HIPL] - j[J_HIPR])) - .15f);  // the front of a top rides up as the hips fold
  auto over = [&](Sec c, float v) {  // a hem below the hips hangs over the thighs instead of cutting into them
    if (tt == 3) return c;
    for (int q = 0; q < 2 && v < .03f; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], d = norm(j[q ? J_KNR : J_KNL] - hp),
           o = hp + d * std::min(.22f, std::max(0.f, -v + .01f) / std::max(.35f, -dot(d, up))) - c.c;
      float r = lerpM(.090f, .103f, sat((L.baggy - 1) / .55f)) * lerpM(1.f, bk, .7f) + .016f, fe = dot(o, hf) + r, w = len(c.a),
            we = std::min(fabsf(dot(o, hr)) + r, w + .05f);
      c.f = std::max(c.f, std::min(fe, c.f + .10f));
      if (we > w) c.a = c.a * (we / w);
    }
    c.sq = smooth(.06f, -.08f, v) * .9f;
    float up_ = lift * smooth(.10f, -.10f, v);
    c.b = c.b + up * up_;
    c.k *= 1 - .22f * up_;
    return c;
  };
  // a point on the pair of thighs and shins, for coats and skirts that hang around both
  auto drape = [&](float t, float r, vec3 col) {
    vec3 dl, dr, a = limbAt(j[J_HIPL], j[J_KNL], j[J_ANL], t, dl), b = limbAt(j[J_HIPR], j[J_KNR], j[J_ANR], t, dr), d = norm(dl + dr),
                 x = norm(projPlane(hr, d)), y = cross(x, d), q = b - a;
    float h = fabsf(dot(q, x)) * .5f + r, g = fabsf(dot(q, y)) * .5f + r * .92f;
    return Sec{(a + b) * .5f, x * h, y, g, g, col, M_CLOTH};
  };
  Sec g[34];
  LSec l[34];
  int n = 0;
  vec3 T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z))), dk = T * .82f;  // white cloth is kept below burning out in the sun
  sk.lr = lerpM(.088f, .100f, sat((L.baggy - 1) / .55f)) * lerpM(1.f, bk, .7f) + .019f;
  for (int q = 0; q < 2; q++) {
    sk.la[q] = j[q ? J_HIPR : J_HIPL];
    sk.ld[q] = norm(j[q ? J_KNR : J_KNL] - sk.la[q]);
  }

  if (lod > 1) {  // a small figure: six tubes, a head and whatever has a strong outline
    const bool bare_ = L.skirt || (L.wear & WR_SHORTS);
    vec3 torsoCol = L.wear & WR_VEST ? (L.streetRole ? L.trim : vec3{.80f, .30f, .04f}) : T;
    const float lo = tt == 0 ? 1.06f : tt == 5 ? 1.24f : 1.13f, hem = tt == 3 ? -.10f : tt == 4 ? -.16f : L.skirt ? -.02f : -.09f;
    if (legs) {
      g[n++] = ring(-.16f, .8f, 0, L.pants);
      g[n++] = ring(-.07f, 1.05f, .004f, L.pants);
      g[n++] = ring(.05f, 1, 0, L.pants);
      if (L.skirt) {
        g[0] = ring(.05f, 1.02f, .004f, L.pants);
        g[1] = drape(.45f, .10f, L.pants);
        g[2] = drape(1.05f, .11f, L.pants * .9f);
      }
      if (tt != 3) sk.tube(g, n, 6, 1, 0);
    }
    n = 0;
    if (body) {
      if (tt == 3) {
        g[n++] = drape(.95f, .115f, T * .85f);
        g[n++] = drape(.45f, .115f, T);
      }
      g[n++] = ring(hem, lo, .010f, torsoCol * .92f);
      g[n++] = ring(.14f, lo, .010f, torsoCol);
      g[n++] = ring(.33f, lo, .010f, torsoCol);
      g[n++] = ring(.44f, lo, .006f, T);
      g[n++] = ring(.515f, 1, .002f, T * .9f);
      sk.tube(g, n, 6, 0, 1);
    }
    for (int q = 0; q < 2; q++) {
      if (!(q ? legR : legL)) continue;
      vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], f = norm(j[q ? J_TOER : J_TOEL] - an),
           u = norm(projPlane(kn - an, f)), sd = cross(f, u);
      float w = sat((L.baggy - 1) / .55f), r = lerpM(1.f, bk, .7f);
      vec3 c = L.skirt ? L.trim : L.pants, c2 = bare_ ? (L.skirt ? L.trim : L.skin) : L.pants;
      const LSec e[] = {{0, .080f * r, 1, 1.2f, c, M_CLOTH},
                        {.5f, lerpM(.080f, .098f, w) * r, 1, 1, c, M_CLOTH},
                        {1, lerpM(.064f, .087f, w) * r * (bare_ ? .85f : 1), 1, 1, c2, M_CLOTH},
                        {1.95f, (bare_ ? .040f : lerpM(.057f, .100f, w)) * r, 1.1f, 1, c2, M_CLOTH}};
      limb(sk, hp, kn, an - u * .02f, hr, sd, e, 4, 5, 0, 0);
      vec3 so = an - u * .045f;
      Sec b[] = {{so - f * .07f, sd * .042f, u * .038f, 1, 1, L.shoe, M_CLOTH}, {so + f * .17f - u * .012f, sd * .044f, u * .022f, 1, 1, L.shoe, M_CLOTH}};
      sk.tube(b, 2, 4);
    }
    for (int q = 0; q < 2; q++) {
      if (!(q ? armR : armL)) continue;
      vec3 sh = j[q ? J_SHR : J_SHL] - nu * .02f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f);
      float r = (tt == 0 ? 1.05f : tt == 5 ? 1.4f : 1.2f) * (L.fem ? .88f : 1.f);
      vec3 c = tt == 0 ? (L.longS ? L.top2 : L.skin) : T;
      const LSec e[] = {{0, .050f * r, 1, 1, T, M_CLOTH},
                        {.6f, .054f * r, 1, 1, T, M_CLOTH},
                        {1, .044f * r, 1, 1, c, M_CLOTH},
                        {1.7f, .036f * r, 1, 1, c, M_CLOTH},
                        {1.76f, .034f, 1, 1, L.skin, M_SKIN}};
      limb(sk, sh + in * .03f, el, ha, nu, nu, e, 5, 4, 1, 0);
      vec3 d = norm(ha - el);
      Sec h[] = {{ha - d * .05f, nu * .030f, sf * .028f, 1, 1, L.skin, M_SKIN}, {ha + d * .11f, nu * .030f, sf * .022f, 1, 1, L.skin * .95f, M_SKIN}};
      for (Sec &x : h) {
        x.a = norm(projPlane(sf, d)) * .036f;
        x.b = norm(cross(d, x.a)) * .026f;
      }
      sk.tube(h, 2, 4, 0, 1);
    }
    if (crown) {
      vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw));
      m.X = frame(fw, hu, cross(fw, hu), hd, L.fem ? .95f : 1);
      m.st = S(L.skin, M_SKIN, .55f);
      m.ball({.004f, -.010f, 0}, {.090f, .125f, .074f}, 7, 4);
      m.cyl({-.02f, -.17f, 0}, {-.01f, -.07f, 0}, .055f, .050f, 5, false);
      const float th = L.hairT == 2 ? 1.35f : L.hairT == 3 ? .97f : 1.05f;
      if (L.hatT) {
        m.st = S(L.hat, M_CLOTH, .9f);
        m.ball({-.012f, .062f, 0}, {.110f, L.hatT == 8 ? .16f : .105f, .096f}, 6, 4);
        if (L.hatT > 1 && L.hatT != 5 && L.hatT != 8)
          m.box({L.capBack                    ? -.10f
                 : L.hatT == 4 || L.hatT == 3 ? 0
                                              : .10f,
                 .040f, 0},
                {L.hatT == 3 || L.hatT == 4 ? .15f : .07f, .006f, L.hatT == 3 || L.hatT == 4 ? .14f : .07f});
      }
      if (!L.hatT || L.fem) {
        m.st = S(L.hair, M_CLOTH, .9f);
        m.ball({-.026f, .030f, 0}, {.088f * th, .108f * th, .082f * th}, 6, 4);
        if (L.hairT == 1 || L.hairT == 5) m.ball({-.050f, -.09f, 0}, {.050f, .13f, .078f}, 5, 3);
      }
    }
    m.X = mat4();
    if (body && L.bag == 1) {
      m.X = frame(sf, nu, sr, ch);
      m.st = S(L.bagC, M_CLOTH, .9f);
      m.box({-.175f * bk, -.07f, 0}, {.065f, .185f, .135f});
      m.X = mat4();
    } else if (armR && L.bag > 1 && L.bag < 4) {
      m.X = mTrans(j[J_HAR]) * mQuat(qbasis(norm(flat(hf)), {0, 1, 0}));
      m.st = S(L.bagC, M_PLAIN, .6f);
      m.box({0, -.22f, 0}, {.17f, .14f, .045f});
      m.X = mat4();
    }
    return;
  }

  // ---- hips, legs and shoes
  sk.gather = .5f;
  bool bare = L.skirt;
  vec3 pc = tt == 3 ? T : L.pants;
  if (legs) {  // what a long coat hides has the coat's colour, so nothing dark shows through it in mid stride
    const float V[] = {-.182f, -.165f, -.135f, -.09f, -.03f, .04f, .10f};
    for (float v : V)
      g[n++] = ring(v, (1.02f + lift * (bare || tt == 3 ? 0 : 1.6f) * smooth(-.105f, -.16f, v)) * (v < -.17f ? .72f : 1) * (1 - .10f * smooth(-.03f, .05f, v)), .002f - .004f * smooth(-.03f, .05f, v), pc * (v < -.17f ? .7f : 1));
    for (int i = 0; i < n; i++) g[i].fold = .06f;
    sk.fine = 1;
    sk.tube(g, n, sg);
    if (!bare && L.topT != 3 && Q) {
      sk.ribbon(5, 6, 0, 0, .012f, .012f, pc * .7f);
    }
  }
  if (!legs && !bare && !(L.wear & WR_SHORTS)) sk.seed += 1.9f;  // the cloth falls as if they had been there
  for (int q = 0; q < 2 && legs; q++) {
    if (!(q ? legR : legL)) continue;
    vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], to = j[q ? J_TOER : J_TOEL], leg = norm(an - kn), f = norm(to - an),
         uf = an - j[q ? J_SOR : J_SOL];
    float ul = len(uf);
    uf = ul > .06f && ul < .105f ? uf / ul : -leg;
    uf = norm(projPlane(uf, f));
    vec3 sd = cross(f, uf);
    float b = L.baggy, w = sat((b - 1) / .55f), th = lerpM(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f);
    const bool own = L.trim.x == L.skin.x || (L.trim.x > L.trim.z * 1.25f && dot(L.trim, vec3{.3f, .55f, .15f}) > .8f * dot(flesh, vec3{.3f, .55f, .15f}));  // bare, or tights in the colour of skin: then of this skin
    vec3 c = bare ? (own ? flesh : L.trim) : L.pants;
    Mat mt = bare && own ? M_SKIN : M_CLOTH;
    float bend_ = 1 - dot(norm(kn - hp), leg);
    n = 0;
    auto sec = [&](float t, float r, float fr, float kr, float sh) { l[n++] = {t, r, fr, kr, (tt == 3 && t < .7f ? T : c) * sh, mt}; };
    vec3 a0 = hp - norm(kn - hp) * .05f + hf * -.004f, end = an - uf * (bare ? -.01f : lerpM(.030f, .046f, w)) + f * (bare ? 0 : .012f * w);
    auto lr = [&](float x, float y) { return lerpM(x, y, w) * th; };
    const bool sh_ = L.wear & WR_SHORTS;
    if (bare || sh_) {
      if (sh_) {
        c = flesh;
        mt = M_SKIN;
        end = an + uf * .01f;
      }
      const float mus = (L.fem ? .94f : 1.f) * lerpM(1.f, bk, .6f);
      sec(0, .078f * mus, 1, 1.05f, 1);
      sec(.35f, .076f * mus, 1.06f, 1.03f, 1);
      sec(.65f, .064f * mus, 1.10f, 1, 1);
      sec(.86f, .053f * mus, 1.10f, 1, 1);
      sec(.95f, .0500f * mus, 1.14f, .92f, 1);
      sec(1.02f, .0490f * mus, 1.20f, .86f, 1);
      sec(1.09f, .0465f * mus, 1.10f, .95f, 1);
      sec(1.20f, .0480f * mus, .98f, 1.22f, 1);
      sec(1.36f, .0510f * mus, .88f, 1.40f, 1);
      sec(1.52f, .0460f * mus, .88f, 1.32f, 1);
      sec(1.70f, .0360f * mus, .94f, 1.12f, 1);
      sec(1.86f, .0300f * mus, 1, 1.12f, 1);
      sec(1.94f, .0325f * mus, 1, 1.10f, 1);
      sec(2, .0315f * mus, 1.05f, 1.10f, 1);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, 1);
    }
    if (sh_) {
      n = 0;
      c = L.pants;
      mt = M_CLOTH;
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .084f * th, .95f, 1.38f, 1);
      sec(.3f, lr(.090f, .098f), 1, 1.17f, 1);
      sec(.65f, lr(.086f, .104f), 1.05f, 1, 1);
      sec(.95f, lr(.082f, .110f), 1.08f, 1, .98f);
      sec(1.02f, lr(.083f, .112f), 1.08f, 1, .88f);
      limb(sk, a0, kn, end, hr, sd, l, n, Q ? 14 : 8, 1, 2);
    } else if (!bare) {
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .083f * th, .95f, 1.38f, 1);
      sec(.26f, lr(.088f, .096f), 1.0f, 1.17f, 1);
      sec(.55f, lr(.080f, .098f), 1.05f, 1, 1);
      if (Q) sec(.80f, lr(.070f, .092f), 1.04f, 1, 1);
      sec(.92f, lr(.0635f, .086f), 1.08f + .06f * bend_, .98f - .1f * bend_, 1.02f);
      sec(1.0f, lr(.0610f, .084f), 1.13f + .12f * bend_, .93f - .2f * bend_, 1.05f);
      sec(1.08f, lr(.0600f, .084f), 1.08f + .06f * bend_, .97f - .12f * bend_, 1.0f);
      if (Q) sec(1.2f, lr(.062f, .088f), 1, 1.04f, .98f);
      sec(1.45f, lr(.059f, .092f), .96f, 1.1f, .98f);
      if (Q) {
        float z = w * .0035f + .0006f;
        sec(1.60f, lr(.057f, .095f), 1, 1.03f, 1);
        sec(1.70f, lr(.056f, .095f) + z * .6f, 1.02f, 1.05f, 1.02f);
        sec(1.745f, lr(.0555f, .094f) - z * .4f, 1.04f, 1.0f, .95f);
        sec(1.80f, lr(.055f, .097f) + z * .3f, 1.0f, 1.08f, 1.02f);
        sec(1.85f, lr(.055f, .098f) + z * .3f, 1.10f, 1.02f, 1);
        sec(1.89f, lr(.0555f, .098f) - z * .3f, 1.12f, 1.0f, .95f);
      }
      sec(1.95f, lr(.057f, .101f), 1.14f, 1.03f, 1);
      sec(2.0f, lr(.057f, .102f), 1.17f, 1.02f, .92f);
      sk.fine = Q == 2 ? 3 : Q ? 2 : 1;
      sk.seed += q * 1.9f;
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 24 : Q ? 14 : 8, 1, 2);
      if (Q == 2 && fabLeg == 1)
        for (float o : {.012f, -.012f}) sk.ribbon(1, n - 1, (q ? 0 : .5f) + o * .35f, (q ? 0 : .5f) + o * .35f, .0007f, .0007f, vec3{.42f, .30f, .15f}, .0012f);  // topstitching
      sk.fine = 1;
      if (L.stripes && Q)
        for (float o : {-.022f, .022f}) sk.ribbon(2, n - 1, (q ? 0 : .5f) + o, (q ? 0 : .5f) + o, .008f, .008f, L.trim);
    }
    Finish pal[C_N];
    pal[C_SHOE] = S(L.shoe, L.shoeT == 1 ? M_PLAIN : M_CLOTH, L.shoeT == 1 ? .35f : .8f);
    pal[C_SOLE] = S(L.sole, M_PLAIN, .7f);
    pal[C_TRIM] = S(L.trim, M_CLOTH, .8f);
    pal[C_LACE] = S(dot(L.shoe, vec3{.3f, .55f, .15f}) < .22f ? L.sole * .92f : L.shoe * .72f, M_CLOTH, .9f);
    pal[C_WHITE] = S(0xeee9dc, M_CLOTH, .9f);
    sk.fab = fabLeg;
    stamp(m, *kit.shoes, frame(f, uf, sd, an, L.fem ? .90f : 1), pal);
  }
  if (L.skirt && legs) {
    n = 0;
    const float in = tt == 0 ? 0 : .012f;  // under a jacket it lies close
    const float v0 = (tt == 0 ? -.02f : tt == 1 ? -.075f : tt == 2 || tt == 3 ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : -.055f) + .022f;
    g[n++] = ring(v0 + .05f, .86f, -.006f, L.pants * .8f);
    g[n++] = ring(v0, .97f, .002f - in, L.pants);
    if (v0 > -.03f) g[n++] = ring(-.06f, 1.0f, .006f - in, L.pants);
    for (int i = 0; i < n; i++) g[i].fold = .02f;
    for (float t : {.18f, .35f, .50f, .65f, .80f, .92f, 1.12f}) g[n] = drape(t, .085f + .022f * t, L.pants * (t > 1.1f ? .9f : 1)), g[n++].fold = .35f + .35f * t;
    sk.fine = Q == 2 ? 2 : 1;
    sk.lap = Q ? n : 0;
    sk.ll = .42f;
    sk.tube(g, n, sg + 2, 1, 2);
    sk.lap = 0;
    sk.fine = 1;
  }

  // ---- torso
  const bool tied = L.wear & WR_TIE, shirt = tied || (tt == 2 && (L.wear & WR_BADGE)), brass = L.wear & WR_BRASS, lapels = tt == 4 || (tt == 3 && !brass), tee = tt == 0 && !tied, standup = !shirt && !lapels && (tt == 2 || tt == 3 || tt == 6);
  const float sleeve = L.lcRole==C_MOTH?1.31f:tee ? 1.04f : tt == 0 ? 1.10f : tt == 5 ? 1.36f : tt == 1 ? 1.18f : tt == 6 ? 1.14f : tt == 4 ? 1.08f : 1.14f;
  float lo = 1, ex = .008f;
  const float *V;
  int nv;
  static const float VT[] = {-.125f, -.09f, -.04f, .03f, .10f, .18f, .26f, .33f, .39f, .425f, .443f, .458f, .474f, .490f},
                     VS[] = {-.13f, -.06f, .03f, .12f, .22f, .32f, .40f, .445f, .475f, .500f};
  V = Q ? VT : VS;
  nv = Q ? 14 : 10;
  const float vTee = L.fem ? .486f : .497f;  // the neckline of a tee
  n = 0;
  float sv[34];  // the height of every section, where something may be laid on it
  int jt = 0;
  float hem = tt == 0 ? (L.skirt ? -.02f : -.090f) : tt == 1 ? -.075f : tt == 2 || tt == 3 ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : tt == 6 ? -.055f : 0;
  lo = tt == 0 ? 1.03f : tt == 1 ? 1.07f : tt == 2 ? 1.07f : tt == 3 ? 1.07f : tt == 4 ? 1.05f : tt == 5 ? 1.12f : 1.06f;
  if(L.lcRole==C_MOTH)lo=1.19f;
  ex = tt == 5 ? .022f : tt == 0 ? .005f + .007f * (L.baggy > 1.3f) : .010f;
  const vec3 linen = (L.lcRole==C_BROKER || L.lcRole==C_HOUR)? L.top2:vec3{.56f, .555f, .54f}, under = tt == 4 ? linen : L.top2 * std::min(1.f, .55f / std::max(L.top2.x, std::max(L.top2.y, L.top2.z)));  // what shows between the lapels
  sk.fab = lod < 2 ? fabTop : -1;
  if (tt == 3) {
    for (float t : {.98f, .72f, .46f}) sv[n] = -9, g[n++] = drape(t, .108f * lerpM(1.f, bk, .8f) + .014f * t, T * (t > .9f ? .85f : 1));
  }
  if (tt == 5 && Q) {
    const int K = 8;
    for (int i = 0; i <= K; i++) {
      float v = lerpM(-.045f, .455f, (float)i / K);
      Sec c = ring(v, lo, i && i < K ? .012f : .004f, T * .74f);
      g[n++] = c;
      if (i < K) {
        for (float o : {.3f, .7f}) g[n++] = ring(v + .0625f * o, lo, ex, T * 1.03f);
      }
    }
    g[n++] = ring(.472f, 1.18f, .020f, T);
    g[n++] = ring(.500f, 1.22f, .026f, T);
    g[n++] = ring(.528f, 1.24f, .024f, T);
    jt = n - 1;
    g[n++] = ring(.533f, 1.05f, .012f, T * .7f);
    g[n++] = ring(.505f, 1.00f, .004f, T * .40f);
  } else {
    if ((tt == 1 || tt == 6) && Q) {
      sv[n] = hem - .012f, g[n++] = over(ring(hem - .012f, 1.03f, .004f, dk), hem);
      sv[n] = hem + .028f, g[n++] = over(ring(hem + .028f, 1.03f, .005f, dk), hem + .03f);
    }  // ribbed waistband
    for (int i = 0; i < nv; i++) {
      float v = std::max(V[i], hem + .012f * i * (V[i] < hem));
      if (i && V[i] < hem) continue;
      float r = ex;
      if (tt == 0) r += (.012f - .012f * lift) * (L.fem ? .30f : .65f) * smooth(.10f, -.06f, v) + (L.fem ? .021f : .014f) * expf(-(v - .12f) * (v - .12f) * 110);
      if (tt == 1 || tt == 6) r += .016f * expf(-(v - .02f) * (v - .02f) * 180);
      if (tt == 4) r += .014f * smooth(.02f, -.17f, v);
      if (L.skirt) r += .008f * smooth(.02f, -.05f, v);
      if (v > .47f) r *= .45f;
      if (tee && i == nv - 1) v = vTee;
      sv[n] = v;
      g[n++] = over(ring(v, v > .47f ? lerpM(lo, 1.f, .7f) : lo, r, (lapels && v > .485f ? under : T) * (v < hem + .01f && tt != 3 ? .88f : 1)), v);
    }
    if (!tee && V[nv - 1] < .5f) sv[n] = .505f, g[n++] = ring(.505f, 1.02f, .002f, lapels ? under : T);
    jt = n - 1;
    if (!tee && !standup && tt != 1) sv[n] = 9, g[n++] = ring(.500f, .985f, 0, (lapels ? under : T) * .60f);  // the neck comes out of something dark
    if (standup) {  // stand-up collar, and its lining
      g[n++] = ring(.516f, 1.08f, .007f, T);
      g[n++] = ring(.531f, 1.10f, .008f, T * .97f);
      jt = n - 1;
      g[n++] = ring(.534f, 1.06f, .006f, T * .9f);
      g[n++] = ring(.529f, 1.03f, .003f, T * .7f);
      g[n++] = ring(.506f, .98f, .000f, T * .5f);
    }
  }
  const int tops = tt == 5 ? 0 : jt - (standup ? 2 : 0);  // the last section things are laid on
  sk.lap = Q ? 6 : 0;
  sk.ll = tt == 3 ? .42f : .24f;
  if (L.skirt || tt == 3) sk.lr += .011f;  // over the skirt, not into it
  const float am = lerpM(1.f, bk, .6f) * (L.fem ? .90f : 1.f);
  const float tuck = L.fem ? .013f : .008f, drop = L.fem ? .030f : .027f;  // cloth sits a little inside the joint
  if (lod < 2) {  // shoulders and sleeves are one piece of cloth
    sk.fine = tt == 5 ? (Q == 2 ? 2 : 1) : Q == 2 ? 3 : Q ? 2 : 1;
    sk.weld = tt == 5 ? .036f : .046f;
    sk.level0 = tt == 5 ? .0f : .10f, sk.level1 = tt == 5 ? .30f : .45f, sk.sink = tt == 5 ? .0060f : .0030f;
    sk.dive0 = tt == 5 && Q < 2 ? -.62f : -1.02f, sk.dive1 = tt == 5 && Q < 2 ? -.14f : -.46f;
    static const float VK[] = {.08f, .20f, .30f, .36f, .40f, .425f, .443f, .458f, .474f, .490f, .505f};
    Sec c[11];
    for (int i = 0; i < 11; i++) c[i] = ring(VK[i], VK[i] > .47f ? lerpM(lo, 1.f, .7f) : lo, VK[i] > .47f ? ex * .45f : ex, T);
    sk.setTrunk(c, 11);
    for (int q = 0; q < 2; q++) {
      const vec3 sh = j[q ? J_SHR : J_SHL] - nu * drop + sr * ((q ? -1.f : 1.f) * tuck), el = j[q ? J_ELR : J_ELL], r0 = ch + nu * .040f + sr * (q ? .080f : -.080f), e = lerpM(sh, el, .25f), b = armBend(r0, sh, e);
      const float r = am * (tee ? 1.f : sleeve);
      sk.arm[q] = tee ? Skin::Arm{{r0, (r0 + b * 2 + e) * .25f, e, el}, {.034f * r, .0545f * r, .0585f * r, .066f * r}} : Skin::Arm{{r0, (r0 + b * 2 + e) * .25f, e, el}, {.032f * r, .0508f * r, .0525f * r, .0455f * r}};
    }
    sk.setArms();
    sk.joins = 1;
  }
  if (legs && !arms) return;
  sk.keep = true;
  if (body) sk.tube(g, n, sg + 2, tt == 1 || tt == 6 ? 1 : 2, tt == 1 ? 2 : 1);
  sk.joins = 0;
  sk.keep = false;
  sk.lap = 0;
  const int ts = sk.sub_;
  if ((L.wear & WR_APRON) && Q && body) {
    Sec c[] = {drape(.30f, .152f, L.trim), drape(.74f, .134f, L.trim)};
    sk.apron(7, c, 2, L.trim);
  }
  int bot = tt == 3 ? 2 : 0;
  auto lay = [&](float u, float v, float lift, bool bare_ = false, vec3 *out = nullptr) {  // a place on the coat as it hangs, u as for ribbons
    vec3 p, nn;
    const bool bare = tops <= bot || lod > 1;
    Sec c;
    vec3 rad;
    if (bare || v > .485f) {
      c = ring(v, v > .47f ? lerpM(lo, 1.f, .7f) : lo, v > .47f ? ex * .45f : ex, T);
      const float a = u * TAU, y = sinf(a);
      rad = c.a * cosf(a) + c.b * (y * (y > 0 ? c.f : c.k));
    }
    if (bare) {
      p = c.c + rad;
      nn = norm(rad);
    } else {
      int i = bot;
      while (i < tops - 1 && sv[i + 1] < v) i++;
      const float x = clampf((v - sv[i]) / std::max(1e-4f, sv[i + 1] - sv[i]), 0, 1) * ts, uu = (u - floorf(u)) * (sk.tw - 1);
      const int r = std::min((int)x, ts - 1), k = std::min((int)uu, sk.tw - 2);
      const float y2 = x - r, x2 = uu - k;
      const vec3 *A = sk.TP + (i * ts + r) * sk.tw + k, *B = sk.TN + (i * ts + r) * sk.tw + k;
      p = lerpM(lerpM(A[0], A[1], x2), lerpM(A[sk.tw], A[sk.tw + 1], x2), y2);
      nn = lerpM(lerpM(B[0], B[1], x2), lerpM(B[sk.tw], B[sk.tw + 1], x2), y2);
      if (v > sv[tops]) p += nu * (v - sv[tops]);
      nn = norm(nn);
      if (v > .485f) nn = norm(lerpM(nn, norm(rad), .8f * smooth(.485f, .505f, v)));
    }
    if (v > .25f && v < .51f && !bare_) sk.emerge(p, nn);
    if (out) *out = nn;
    return p + nn * lift;
  };
  float wideV = -99, wideW = 0;
  auto across = [&](float x, float v) {  // u of a place so many metres to the right of the buttons
    if (v != wideV) wideV = v, wideW = len(ring(v, lo, ex, T).a);
    const float w = wideW;
    return .25f - asinf(clampf(x / w, -.97f, .97f)) / TAU;
  };
  auto on_ = [&](float x, float v, float lift) { return lay(across(x, v), v, lift); };
  auto patch = [&](int len_, int K, auto &&P, vec3 col, float edge = .80f, float side_ = 1) {  // a piece of cloth over the unit square; the last column is its turned edge
    vec3 q[33 * 9];
    const int w = K + 1;
    for (int i = 0; i <= len_; i++)
      for (int k = 0; k <= K; k++) q[i * w + k] = P((float)i / len_, (float)k / K);
    const uint32_t b0 = (uint32_t)m.out->v.size();
    for (int i = 0; i <= len_; i++)
      for (int k = 0; k <= K; k++) {
        const vec3 p = q[i * w + k], o = p - ch;
        vec3 nn = cross(q[std::min(i + 1, len_) * w + k] - q[std::max(i - 1, 0) * w + k], q[i * w + std::min(K, k + 1)] - q[i * w + std::max(0, k - 1)]);
        nn = dot(nn, nn) < 1e-18f ? sf : norm(nn);
        if (dot(nn, o - nu * (dot(o, nu) - .02f)) * side_ < 0) nn = -nn;
        sk.put(p, nn, {.06f * k / K, .3f * i / len_}, col * (k == K ? edge : 1), M_CLOTH);
      }
    for (int i = 0; i < len_; i++)
      for (int k = 0; k < K; k++) {
        const uint32_t e = b0 + i * w + k;
        m.tri(e, e + 1, e + w + 1);
        m.tri(e, e + w + 1, e + w);
      }
  };
  auto piece = [&](int len_, auto &&P, vec3 col) {  // a strip four points wide
    patch(len_, 3, [&](float s, float f) { return P(s, (int)(f * 3 + .5f)); }, col);
  };
  auto seam = [&](float x0, float v0, float x1, float v1, float w, vec3 col, float lift = .003f, int len_ = 6) {  // a narrow band from one place on the front to another
    const float dx = v1 - v0, dv = x0 - x1, l = w / (sqrtf(dx * dx + dv * dv) + 1e-6f);
    patch(len_, 2, [&](float s, float f) { return on_(lerpM(x0, x1, s) + dx * l * (f * 2 - 1), lerpM(v0, v1, s) + dv * l * (f * 2 - 1), f > .3f && f < .7f ? lift : lift * .55f); }, col, 1.f);
  };
  auto button = [&](float x, float v, float r, vec3 col) {
    const vec3 p = on_(x, v, .0045f), o = norm(on_(x, v, .02f) - p), a = norm(projPlane(nu, o));
    m.X = frame(o, a, cross(o, a), p);
    m.st = S(col, M_PLAIN, .4f);
    m.ball({0, 0, 0}, {r * .45f, r, r}, 8, 4);
    m.X = mat4();
  };
  auto webbing = [&](std::initializer_list<vec3> p, float w, vec3 col) {  // a strap lying on the clothes: places as u, v and lift
    const int k0 = (int)p.size(), N_ = Q == 2 ? 30 : 14;
    const vec3 *q = p.begin();
    vec3 c[33], cn[33];
    float own[33], up_[33];
    for (int i = 0; i <= N_; i++) {
      const float x = (float)i / N_ * (k0 - 1);
      const int i1 = std::min((int)x, k0 - 2);
      const float t = x - i1;
      const vec3 a = q[std::max(0, i1 - 1)], b = q[i1], c_ = q[i1 + 1], d = q[std::min(k0 - 1, i1 + 2)], e = b + (c_ - a + (a * 2 - b * 5 + c_ * 4 - d + (b * 3 - c_ * 3 + d - a) * t) * t) * (.5f * t);
      c[i] = lay(e.x, e.y, 0, true, &cn[i]);
      up_[i] = e.z * (w > .015f ? .66f : .52f) + .9f * std::max(0.f, e.z - .014f) + (lapels ? .007f : 0.f) + (w < .008f && L.bag == 1 ? .0075f : 0.f);
      own[i] = sk.trunkAt(c[i], cn[i]);
      sk.ride(c[i], cn[i], own[i], up_[i]);
    }
    for (int it = 0; it < 8; it++) {  // it is stretched, so it takes no corners
      vec3 r[33];
      for (int i = 0; i <= N_; i++) r[i] = i && i < N_ ? c[i] * .5f + (c[i - 1] + c[i + 1]) * .25f : c[i];
      for (int i = 1; i < N_; i++) c[i] = r[i], sk.ride(c[i], cn[i], own[i], up_[i]);
    }
    patch(N_, 3, [&](float s, float f) {
      const int i = (int)(s * N_ + .5f), k = (int)(f * 3 + .5f);
      const vec3 d = norm(c[std::min(N_, i + 1)] - c[std::max(0, i - 1)]), o = norm(projPlane(cn[i], d));
      vec3 p = c[i] + cross(d, o) * (w * (k / 1.5f - 1)), pn;
      sk.ride(p, pn, own[i], up_[i] + (k == 1 || k == 2 ? .0016f : 0.f));
      return p;
    }, col);
  };
  const float fx = L.fem ? .88f : 1.f, gorge = .446f, deep = tt == 3 ? .30f : .15f;
  auto roll = [&](float v) { return (.004f + .054f * powf(sat((v - deep) / (.495f - deep)), .85f)) * fx; };  // where the lapel turns over
  auto shirtCollar = [&](vec3 col) {  // a band round the neck, and the two leaves folded over it
    auto top = [](float s) { return lerpM(.529f, .514f, smooth(.30f, 1.f, s)); };
    for (float o : {-1.f, 1.f}) {
      patch(12, 2, [&](float s, float f) { return lay(.25f - o * lerpM(.50f, .008f, s), lerpM(.492f, top(s), f), .0012f - .0036f * f); }, col * .92f, 1.f, -1.f);
      patch(18, 4, [&](float s, float f) {
        const float tip = powf(sat((s - .45f) / .55f), 1.7f), t0 = top(s), f1 = std::min(1.f, f * 1.334f), of = .25f - o * (lerpM(.50f, .010f, s) + .052f * tip * f1), a = .25f - o * lerpM(.50f, .010f, s);
        const vec3 hi = lay(a, t0, -.0020f), low = lay(of, t0 - lerpM(lerpM(.025f, .032f, smooth(.25f, .6f, s)), lapels ? .038f : .046f, tip), f == 1 ? .0032f : .0062f);
        return lerpM(hi, low, f1) + norm(low - ch - nu * dot(low - ch, nu)) * (.0045f * sinf(f1 * 2.7f));
      }, col, .74f);
    }
  };
  auto necktie = [&](float end, vec3 col) {
    const bool point = end < .10f;
    auto wide = [&](float s) {  // a tie under a jacket narrows with the opening, so its end stays beneath the lapels
      const float w = lerpM(.0110f, point ? .0370f : .0290f, powf(s, .75f)) * fx;
      return point ? w * (smooth(1.0f, .93f, s) * .96f + .04f) : std::min(w, roll(lerpM(.486f, end, s)) + .003f * fx);
    };
    auto blade = [&](float s, float f, float up_) {
      const float x = f * 2 - 1, v = lerpM(.486f, end, s);
      return on_(x * wide(s), v, .0045f + .0035f * (1 - x * x) - .0030f * expf(-x * x * 9) * smooth(.22f, 0, s) + up_);
    };
    patch(20, 6, [&](float s, float f) { return blade(s, f, 0); }, col, 1.f);
    if (Q == 2 && (faceHash(L) >> 7) % 3)  // stripes
      for (int i = 0; i < (point ? 9 : 8); i++) {
        const float s0 = .06f + .105f * i;
        patch(1, 6, [&](float s, float f) { return blade(clampf(s0 + s * .022f + (f - .5f) * (.05f + .12f * s0), 0, 1), f, .0019f); }, lerpM(col, vec3{.55f, .52f, .45f}, .55f), 1.f);
      }
    patch(6, 6, [&](float s, float f) {
      const float x = f * 2 - 1;
      return on_(x * lerpM(.0190f, .0115f, s) * fx, lerpM(.519f, .481f, s), .003f + (.0125f - .002f * s) * sqrtf(std::max(0.f, 1 - x * x)) * smooth(-.25f, .15f, s) * smooth(1.25f, .85f, s));
    }, col * 1.04f, 1.f);
  };
  if (!Q && lod < 2 && lapels && body) {  // from farther off: a wedge of shirt, and a tie on it
    patch(4, 2, [&](float s, float f) { const float v = lerpM(.495f, deep, s); return on_((f * 2 - 1) * roll(v), v, .005f); }, under, 1.f);
    if (tt == 4 && L.lcRole != C_BROKER) patch(4, 2, [&](float s, float f) { return on_((f * 2 - 1) * lerpM(.012f, .020f, s) * smooth(1.04f, .9f, s), lerpM(.485f, deep, s), .010f); }, L.trim, 1.f);
  }
  if (!Q && lod < 2 && tied && body) patch(6, 2, [&](float s, float f) { return on_((f * 2 - 1) * lerpM(.012f, .034f, s), lerpM(.490f, .05f, s), .009f); }, L.trim, 1.f);
  // Everything laid onto a torso must live in the torso job. The coat is
  // cut from the same waist ring as the jacket, then split down its back.
  if (body && L.lcRole>=0 && lod<2 && !kit.loose) {
    const mat4 was=m.X;
    const Finish prev=m.st;
    m.X=mat4();
    const int role=L.lcRole;
    const bool dex=role==C_DEX,sable=role==C_SABLE;
    const unsigned ac=role>=C_SLEDGE&&role<=C_WRENCH?GANG_COL[role-C_SLEDGE]:dex?0x4df9de:role==C_MINA?0x58fed9:0xefad50;
    const Finish leather=S(0x191d28,M_GARB,.42f,0,4.5f/16),
                 shell=S(L.top*1.13f,M_GARB,.46f,0,(sable?5.5f:4.5f)/16),
                 lining=S(dex?0x792937:0x4d2860,M_GARB,.37f,0,6.5f/16),
                 steel=S(0x849196,M_METAL,.31f,0,.72f), gold=S(0xd79d56,M_METAL,.28f,.01f,.69f),
                 trim=S(ac,M_GLOW,.31f,.062f), ink=S(0x18161e,M_PLAIN,.33f), graphite=S(0x343a44,M_METAL,.41f,0,.39f);
    const bool armored=dex&&((kit.hardware.parts|kit.hardware.installing)&(1<<Chrome::WEAVE));
    if(armored) Chrome::cuirass(m,lay,kit.hardware,norm(cross(up,sr)));
    if((dex||sable) && !L.lcSeated) {
      // Neither a static tube nor a simulation survivor. Wind and folds are
      // deterministic functions of the sampled pose and play back in replays.
      const float speed=L.lcMotion, clock=L.lcClock;
      const int bands=Q==2?16:Q?10:5, around=Q==2?24:Q?15:8;
      for(int q=0;q<2;++q) {
        const int a=q?J_HIPR:J_HIPL, other=q?J_HIPL:J_HIPR;
        const float side=q?1.f:-1.f;
        auto tailAt=[&](float t,float u){
          float rear=smooth(.52f,1.f,u);
          const float slit=smooth(.24f,1.f,t),drop=lerpM(dex?1.26f:1.39f,dex?1.47f:1.58f,smooth(0,.27f,u));
          const float hd0=smooth(0,.52f,t), travel=t*(drop-.16f)+.16f;
          const float ang=lerpM(.31f+(.1f+speed*.33f)*t,PI-.23f*slit,u);
          vec3 dir;
          const vec3 leg=limbAt(j[a],j[a+1],j[a+2],travel,dir),
                     mate=limbAt(j[other],j[other+1],j[other+2],travel,dir);
          const float flutter=sinf(t*7.f-clock*4.f+side*.82f);
          const float sweep=smooth(.30f,.81f,u), center=smooth(.65f,.99f,u);
          float drift=(.022f+.19f*speed+(.012f+.028f*speed)*flutter)*t*t;
          const float pleat=(cosf(ang*8.4f+1.6f*t+flutter*.32f)*.0065f+sinf(ang*14.f-1.6f*t)*.003f)*(.23f+.77f*t);
          const float width=.108f+.029f*t+pleat;
          const float reach=.128f+.023f*t+pleat;
          const float legF=dot(leg-pv,hf),mateF=dot(mate-pv,hf);
          vec3 hung=leg+hr*(side*(width*sinf(ang)+slit*.029f+speed*.036f*slit));
          hung-=hr*(dot(leg-pv,hr)*center*(1.f-slit*.36f));
          hung+=hf*(reach*cosf(ang)+sweep*(std::min(legF,mateF)-legF)*.95f-drift*(.19f+.81f*sweep));
          hung+=up*(rear*std::max(0.f,dot(mate-leg,up))*.30f+slit*speed*(.034f+.04f*sweep));
          const vec3 root=lay(.25f-side*(.047f+.453f*u),-.046f-.046f*smooth(0,.22f,t),.005f+t*.012f,true);
          return lerpM(root,hung,hd0);
        };
        lcPanel(m,bands,around,tailAt,shell,-side,{.54f,.61f},&lining);
        for(float u:{0.f,1.f})lcCord(m,bands,[&](float t){return tailAt(t,u);},.0043f,leather);
        lcCord(m,around,[&](float u){return tailAt(1,u);},.0041f,leather);
        if(Q){
          // Sweeping seam and reflective tabs at the vent and front edge.
          lcCord(m,bands,[&](float t){return tailAt(t,.53f-.11f*t);},.0028f,ink);
          lcCord(m,bands,[&](float t){return tailAt(t,.9f-.03f*t);},.0025f,graphite);
          for(float u:{0.f,1.f})lcCord(m,4,[&](float t){return tailAt(.77f+.18f*t,u);},.0045f,sable?trim:gold);
          lcCord(m,5,[&](float t){return tailAt(1,.70f+.16f*t);},.0045f,trim);
        }
      }
    }
    if(dex || sable) {
      // Flaring leather storm collar. Centre front folds open below the chin.
      const int k=Q==2?32:Q?22:14;
      auto collar=[&](float t,float u){
        const float along=.25f+lerpM(.081f+.040f*t,.919f-.040f*t,u);
        const float a=along*TAU, front=cosf((u-.5f)*PI);
        vec3 p=lay(along,.461f,.006f,true);
        const float h=.040f+(sable?.092f:.071f)*front;
        const vec3 top=j[J_NECK]+nu*h+sr*(cosf(a)*(sable?.135f:.117f))+sf*(sinf(a)*.121f-.006f);
        return lerpM(p,top,t)+norm(sr*cosf(a)+sf*sinf(a))*(.011f*sinf(t*PI));
      };
      lcPanel(m,6,k,collar,leather,-1,{.66f,.15f},&lining);
      lcCord(m,k,[&](float u){return collar(1,u);},.0051f,graphite);
      lcCord(m,k,[&](float u){return collar(.96f,u);},sable?.0058f:.0025f,sable?trim:gold);
      if(Q){
        for(int i=0;i<7;++i){
          const float x=i/7.f;
          lcCord(m,6,[&](float u){
            float f=x+.012f+u*.119f;
            return collar(.76f,f)+norm(collar(.76f,f)-j[J_NECK])*.004f;
          },sable?.0047f:.0033f,trim);
        }
      }
    }
    if (Q) {
      // Labels, quilted panels and insignia follow the final folded surface.
      // Coordinates are measured across each garment, u=.25 front, .75 back.
      auto strip=[&](float u,float v,float u2,float v2,float h,float r,Finish f,int steps=9) {
        lcCord(m,steps,[&](float x){ return lay(lerpM(u,u2,x),lerpM(v,v2,x),h);},r,f);
      };
      auto tile=[&](float u,float v,float w,float h,float tilt,float raise,Finish f){
        lcPanel(m,h>.1f?5:3,w>.14f?12:5,[&](float y,float x){
          return lay(u+w*(x-.5f),v+h*(y-.5f)+tilt*(x-.5f),raise+.002f*sinf(PI*y)*sinf(PI*x));
        },f,-1,{w,h});
      };
      if(dex||sable||role==C_SLEDGE) {
        tile(.75f,.392f,.351f,.098f,0,.006f,leather);
        for(float o:{-1.f,1.f}){
          strip(.75f,.327f,.75f+o*.168f,.366f,.011f,.0033f,dex?steel:trim);
          strip(.75f+o*.14f,.355f,.75f+o*.11f,.099f,.008f,.0027f,ink);
          strip(.25f+o*.069f,.46f,.25f+o*.045f,-.076f,.011f,.0026f,role==C_SLEDGE?steel:graphite,16);
          tile(.25f+o*.125f,.322f,.091f,.081f,o*.023f,.009f,leather);
          strip(.25f+o*.083f,.332f,.25f+o*.160f,.353f,.015f,.0031f,steel);
          strip(.25f+o*.159f,.353f,.25f+o*.159f,.330f,.016f,.0031f,gold,2);
          tile(.75f+o*.145f,.14f,.025f,.24f,o*.044f,.006f,leather);
        }
        // Waist cinch with die cast clasp and twin keepers.
        for(int i=0;i<4;i++)tile(.125f+.25f*i,.036f,.25f,.047f,0,.012f,leather);
        for(float u:{.152f,.344f,.623f,.873f})tile(u,.036f,.021f,.064f,0,.019f,graphite);
        tile(.25f,.036f,.075f,.043f,0,.018f,steel);
        tile(.25f,.036f,.061f,.029f,0,.022f,ink);
        tile(.25f,.036f,.023f,.009f,0,.026f,trim);
      }
      if(dex){
        const auto covered=kit.hardware.parts|kit.hardware.installing;
        if(!(covered&(1<<Chrome::WEAVE))){
          // Two steel tags on a foreshortened ball chain over the underlayer.
          for(float o:{-1.f,1.f}) {
            lcCord(m,14,[&](float t){
              float u=.25f+.051f*o*(1.f-t);
              return lay(u,.491f-.160f*t,.012f+.007f*sinf(t*PI));
            },.0019f,steel);
          }
          tile(.241f,.308f,.022f,.051f,.008f,.016f,graphite);
          tile(.257f,.303f,.022f,.054f,-.008f,.020f,steel);
          for(int z=0;z<3;z++)tile(.257f,.311f-z*.008f,.013f,.003f,-.004f,.024f,z==2?trim:ink);
        }
        // The cooling cassette replaces the embroidered dial on this panel.
        const bool coolant=covered&(1<<Chrome::SINK);
        // A broken speedometer embroidered between the shoulder blades.
        // The needle is offset from the crest so that it reads in the chase cam.
        tile(.75f,.258f,.207f,.192f,0,.005f,leather);
        for(float o:{-1.f,1.f}) {
          for(int z=0;z<3;z++){
            float r=.144f-.020f*z,y=.316f-.026f*z;
            strip(.75f+o*.059f,y-.025f,.75f+o*r,y,.012f,.0047f,z?steel:gold,5);
          }
          strip(.75f+o*.131f,.394f,.75f+o*.056f,.394f,.013f,.004f,trim);
        }
        if(!coolant){
          auto dial=[&](float t,float r){
            const float a=-.78f+(PI+1.56f)*t;
            return lay(.75f+r*cosf(a),.253f+r*sinf(a),.014f);
          };
          lcCord(m,24,[&](float t){return dial(t,.057f);},.0043f,steel);
          for(int i=0;i<=10;i++)lcCord(m,2,[&](float t){return dial(i*.1f,.041f+t*.010f);},.0019f,i<3?gold:trim);
          strip(.735f,.232f,.801f,.296f,.021f,.0033f,trim,5);
          strip(.73f,.185f,.77f,.185f,.016f,.0037f,gold,4);
        }
        for(int z=0;z<5;++z)tile(.15f+z*.008f,.302f,.005f,.016f,0,.015f,z<2?trim:steel);
        if(!armored){
        // Chest harness on the off shoulder.
        strip(.333f,.453f,.387f,.111f,.016f,.010f,leather,17);
        strip(.335f,.453f,.389f,.111f,.024f,.0018f,gold,17);
        tile(.36f,.279f,.037f,.041f,.005f,.028f,graphite);
        tile(.36f,.279f,.024f,.017f,.005f,.032f,trim);
        }
      }
      if(sable) {
        // Satin half-cape anchored below the violet neck ring.
        lcPanel(m,6,24,[&](float t,float u){
          float back=sinf(PI*u);
          return lay(.43f+.64f*u,lerpM(.46f,.388f-.15f*back,t),.008f+t*.012f);
        },S(0x463351,M_GARB,.51f,0,6.5f/16),-1,{.51f,.20f});
        lcCord(m,24,[&](float u){
          return lay(.43f+.64f*u,.388f-.15f*sinf(PI*u),.023f);
        },.0035f,steel);
        for(int k=0;k<3;k++){
          float y=.413f-.043f*k;
          strip(.20f,y,.30f,y,.017f,.0032f,steel,7);
          tile(.25f,y,.021f,.014f,0,.022f,trim);
        }
      }
      if(role==C_VALE || role==C_KILO || role==C_MINA || role==C_SLEDGE){
        for(float o:{-1.f,1.f}){
          const bool race=role==C_KILO || role==C_SLEDGE;
          const float cut=race?.138f:.094f;
          strip(.25f+o*cut,.407f,.25f+o*(cut+.044f),.209f,.015f,.0026f,trim);
          strip(.75f+o*.138f,.405f,.75f+o*.13f,.209f,.010f,.0024f,trim);
          strip(.75f+o*.13f,.209f,.75f+o*.042f,.086f,.010f,.0024f,trim);
          if(race){
            tile(.75f+o*.137f,.332f,.062f,.16f,-.12f*o,.006f,role==C_KILO?graphite:S(0x93262b,M_CLOTH));
            strip(.25f+o*.15f,.411f,.25f+o*.183f,.248f,.011f,.011f,role==C_KILO?ink:S(0x95222a,M_CLOTH));
          }
        }
        if(role==C_VALE){
          for(int i=0;i<3;i++)strip(.345f+i*.014f,.327f,.358f+i*.014f,.359f,.017f,.0027f,i==0?trim:steel,3);
        } else if(role==C_KILO) {
          // Padded diagonal courier harness and quick-release buckle.
          for(int k=0;k<3;++k){
            float u=.124f+.079f*k, v=.446f-.142f*k;
            strip(u,v,u+.079f,v-.142f,.010f,.019f,leather);
            strip(u+.007f,v,u+.086f,v-.142f,.028f,.0016f,trim);
          }
          tile(.247f,.233f,.060f,.054f,.028f,.032f,graphite);
          tile(.247f,.233f,.044f,.030f,.020f,.037f,ink);
          tile(.247f,.233f,.019f,.009f,.009f,.041f,trim);
          for(int i=0;i<3;i++)strip(.335f,.356f-i*.013f,.391f-i*.011f,.365f-i*.013f,.012f,.003f,ink,3);
          for(int i=0;i<3;i++)strip(.66f,.345f-i*.030f,.83f,.372f-i*.030f,.011f,.006f,i?ink:trim);
        }
      }
      if(role==C_BROKER || role==C_HOUR || role==C_LORRAINE) {
        const float u=.347f,v=.365f,w=role==C_BROKER?.012f:.016f;
        for(float o:{-1.f,1.f}){
          strip(u-w,v+o*.020f,u+w,v+o*.020f,.017f,.0029f,gold,3);
          strip(u-w,v+o*.019f,u+w,v-o*.019f,.017f,.0020f,gold,4);
        }
      } else if(role>=C_MINA && role<=C_FAY){
        tile(.133f,.32f,.068f,.043f,.007f,.014f,ink);
        strip(.109f,.329f,.154f,.328f,.020f,.003f,trim,4);
        tile(.142f,.312f,.026f,.004f,0,.020f,steel);
      }
      if(role==C_MOTH){
        // Hand-sewn horticulture patches. Each sprig has a stem and two leaves.
        const unsigned swatch[4]={0x43344c,0x24352f,0xb64561,0xecc168};
        for(int i=0;i<11;i++){
          float u=i<6?(i%2?.365f:.135f):.621f+(i-6)*.061f;
          float y=i<6?.363f-.101f*(i/2):.330f-.103f*(i%2);
          tile(u,y,.077f,.075f,(i%3-1)*.025f,.014f,S(swatch[i%4],M_CLOTH,.65f));
          strip(u-.010f,y-.020f,u+.009f,y+.023f,.021f,.002f,trim,3);
          strip(u,y,u+.018f,y+.005f,.020f,.006f,trim,3);
          strip(u+.003f,y+.009f,u-.012f,y+.018f,.020f,.005f,trim,3);
        }
      }
      if(role==C_WRENCH || role==C_MOTH) {
        const bool tool=role==C_WRENCH;
        if(tool){
          // Riveted welding bib, turned pocket lip, marker and awl.
          for(float o:{-1.f,1.f}) {
            strip(.25f+o*.083f,.458f,.25f+o*.066f,.300f,.015f,.012f,S(0x563323,M_CLOTH));
            tile(.25f+o*.064f,.321f,.023f,.024f,0,.024f,steel);
            tile(.25f+o*.064f,.321f,.010f,.011f,0,.028f,ink);
          }
          tile(.253f,.196f,.148f,.131f,.01f,.031f,S(0x42281e,M_GARB,.57f,0,4.5f/16));
          strip(.181f,.260f,.327f,.270f,.036f,.006f,graphite);
          for(int k=0;k<3;k++){
            float u=.214f+.018f*k;
            strip(u,.235f,u-.004f,.295f+.008f*k,.035f,.0047f,k?steel:trim,3);
          }
          for(int k=0;k<4;k++)strip(.273f+.009f*k,.184f,.280f+.009f*k,.219f,.036f,.0032f,trim,3);
        }
        for(int i=0;i<4;i++)tile(.125f+i*.25f,.036f,.25f,.072f,0,tool?.047f:.016f,leather);
        tile(.25f,.035f,.09f,.056f,0,tool?.054f:.024f,graphite);
        for(float o:{-1.f,1.f})for(int z=0;z<2;z++){
          const float u=.25f+o*(.107f+.051f*z);
          vec3 pt=lay(u,.047f,tool?.066f:.038f),axis=norm(up+hr*(o*.08f));
          if(tool){
            m.st=steel;m.cyl(pt-axis*.122f,pt+axis*.094f,.008f,.008f,8);
            m.st=z?trim:ink;m.cyl(pt+axis*.041f,pt+axis*.127f,.015f,.016f,9);
            m.st=graphite;m.cyl(pt-axis*.025f,pt+axis*.02f,.017f,.018f,10);
          } else {
            m.st=z?ink:graphite;m.cyl(pt-axis*.061f,pt+axis*.049f,.021f,.020f,12);
            m.st=z?trim:S(0xef9052,M_PLAIN);m.cyl(pt-axis*.016f,pt+axis*.021f,.022f,.022f,12);
            m.st=steel;m.cyl(pt+axis*.049f,pt+axis*.060f,.019f,.009f,10);
            m.st=ink;m.cyl(pt+axis*.060f,pt+axis*.071f,.007f,.007f,8);
          }
        }
      }
    }
    m.X=was;m.st=prev;
  }
  if (tee && L.hero && body) sk.print(6, 8, .75f - .115f, .75f + .115f, Kit::tBoard);
  if (Q && body) {
    if (!lapels && !shirt && tt != 0 && tt != 1 && !L.open) {  // a zip in its placket
      sk.ribbon(bot, jt, .25f, .25f, .0105f, .0105f, T * .84f, .0024f);
      sk.ribbon(bot, jt, .25f, .25f, .0030f, .0030f, tt == 3 ? T * .5f : vec3{.40f, .40f, .41f}, .0040f);
    }
    if (tt == 1) {
      sk.ribbon(2, 5, .165f, .20f, .004f, .004f, T * .68f);
      sk.ribbon(2, 5, .335f, .30f, .004f, .004f, T * .68f);
    }
    if (tt == 3)
      for (float o : {.13f, .37f}) sk.ribbon(4, 5, o, o, .055f, .055f, T * .8f, .006f);
    if (tt == 0 && !tied) {
      sk.fine = 1;
      Sec c[] = {ring(vTee - .011f, 1.03f, .0066f, dk), ring(vTee - .008f, 1.03f, .0088f, dk), ring(vTee + .004f, 1.01f, .0070f, dk), ring(vTee + .007f, 1.00f, .0036f, dk), ring(vTee + .001f, .97f, .0000f, dk * .8f)};
      for (Sec &x : c) x.fold = .02f;
      sk.tube(c, 5, sg, 0, 0);
    } else if (lapels) {
      const float o0 = tt == 3 ? .0025f : .0f;
      sk.fab = tt == 4 ? 0 : 5;
      patch(28, 8, [&](float s, float f) { const float v = lerpM(.500f, deep, s); return on_((f * 2 - 1) * (roll(v) + .012f), v, .0024f); }, under, 1.f);
      if (tt == 4) {
        shirtCollar(linen);
        sk.fab = 6;
        if (L.lcRole != C_BROKER) necktie(deep, L.trim);
      }
      sk.fab = fabTop;
      const vec3 lc = T * (tt == 4 ? 1.06f : .96f);
      for (float o : {-1.f, 1.f}) {
        patch(20, 5, [&](float s, float f) {  // lapel
          const float v0 = lerpM(gorge, deep, s), w = (.070f + .008f * (tt == 3)) * fx * powf(1 - s, .58f) + .001f, f1 = std::min(1.f, f * 1.25f), v = v0 + .016f * f1 * smooth(.32f, 0, s);
          return on_(o * (roll(v0) - .002f + w * f1), v, f == 1 ? .0030f : o0 + .0092f + .0030f * sinf(f1 * 3.1f));
        }, lc, .62f);
        const float ag = asinf(roll(gorge) / len(ring(gorge, lo, ex, T).a)) / TAU;
        patch(20, 5, [&](float s, float f) {  // and collar
          const float f1 = std::min(1.f, f * 1.25f), W = lerpM(.024f, .038f, smooth(.74f, .98f, s)) * f1, turn = smooth(.50f, .98f, s), vi = lerpM(.519f, gorge + .003f, smooth(.28f, 1, s)), of = lerpM(.50f, ag, s) + W * .92f * turn / .72f;
          return lay(.25f - o * of, vi + W * lerpM(-1.f, .52f, turn), f == 1 ? .0030f : o0 + lerpM(.0030f, .0080f, smooth(0, .4f, f1)) + .0032f * turn);
        }, lc * (tt == 3 ? .92f : 1.f), .62f);
      }
      // the front edge below them, buttons and pockets
      seam(.003f, deep + .012f, .006f, hem + .012f, .0022f, T * .45f, .0030f, 10);
      const vec3 horn = tt == 4 ? T * .45f + vec3{.012f, .010f, .008f} : vec3{.10f, .065f, .040f};
      if (tt == 4)
        for (float v : {.118f, .040f}) button(-.008f, v, .0078f, horn);
      else
        for (float v : {.255f, .150f, .045f})
          for (float o : {-1.f, 1.f}) button(o * .045f, v, .0105f, horn);
      for (float o : {-1.f, 1.f})
        patch(9, 4, [&](float s, float f) { return on_(o * lerpM(.050f, .128f, s) * fx, .012f + .006f * s - .040f * std::min(1.f, f * 1.334f), f == 1 ? .0012f : tt == 3 ? .0080f : .0052f); }, T * .97f, .58f);
      if (tt == 4) {
        seam(-.076f * fx, .318f, -.126f * fx, .328f, .0065f, T * 1.08f, .0044f, 4);
        if (!L.fem && (faceHash(L) >> 11) % 3 == 0) patch(4, 3, [&](float s, float f) { return on_(-lerpM(.083f, .119f, s) * fx, .325f + .007f * s + (f * .024f) * (.55f + .45f * fabsf(sinf(s * 6.3f))), .0052f); }, linen, .9f);
      }
    } else if (L.open && tt != 1) {
      sk.fab = 0;
      patch(32, 6, [&](float s, float f) { return lay(.25f + (f * 2 - 1) * lerpM(.075f, .046f, s), lerpM(.500f, hem + .01f, s), .0032f); }, L.top2, 1.f);
      sk.fab = fabTop;
      for (float o : {-1.f, 1.f})
        patch(32, 4, [&](float s, float f) { return lay(.25f + o * (lerpM(.066f, .040f, s) + std::min(1.f, f * 1.334f) * .024f), lerpM(.500f, hem, s), f == 1 ? .0015f : f == 0 ? .0035f : .0085f); }, T * .92f, .75f);
    }
    if (shirt) {  // collar, buttons, pockets and what goes with them
      const bool cop = !tied;
      const vec3 c = T * 1.05f;
      patch(20, 2, [&](float s, float f) {
        const float v = lerpM(hem + .006f, .488f, s), x = (f * 2 - 1) * .0125f;
        const Sec r = ring(v, lo, ex, T);
        const float want = fabsf(x) / len(r.a);
        float lo_ = 0, hi_ = want;
        for (int i = 0; i < 12; i++) {
          const float m_ = (lo_ + hi_) * .5f;
          (lerpM(m_, powf(m_, .58f), r.sq) < want ? lo_ : hi_) = m_;
        }
        return lay(.25f - sgn(x) * asinf(hi_) / TAU, v, f > .3f && f < .7f ? .0026f : .0014f);
      }, T, 1.f);
      for (int i = 0; i < 7; i++) button(0, .455f - .083f * i, .0052f, cop ? vec3{.30f, .24f, .10f} : vec3{.50f, .49f, .46f});
      for (float o : {-1.f, 1.f}) {
        if (o > 0 && !cop) break;
        patch(5, 4, [&](float s, float f) { return on_(o * lerpM(.048f, .108f, s) * fx, .372f - (cop ? .026f + .010f * (1 - fabsf(s * 2 - 1)) : .070f) * std::min(1.f, f * 1.334f), f == 1 ? .0010f : .0032f); }, c * .97f, .62f);
        if (cop) button(o * .078f * fx, .345f, .0050f, {.30f, .24f, .10f});
      }
      if (tied) necktie(.035f, L.trim);
      shirtCollar(T * 1.08f);
    } else if (standup && tt != 3) {
      for (float o : {-1.f, 1.f}) seam(o * .070f * fx, .085f, o * .102f * fx, -.015f, .0045f, T * .66f, .0030f, 5);
    }
    sk.fab = fabTop;
  }
  if (tt == 1 && L.hatT != 5 && body) {  // hood lying on the shoulders
    static const float H[][4] = {{.022f, .452f, .100f, .010f}, {.058f, .476f, .084f, .020f}, {.090f, .500f, .036f, .029f}, {.092f, .508f, -.028f, .036f}, {.056f, .502f, -.082f, .044f}, {0, .490f, -.106f, .050f}};
    const int NH = Q == 2 ? 25 : 13;
    auto key = [&](int k) {
      const int a = std::max(0, std::min(10, k)), e = a <= 5 ? a : 10 - a;
      return vec4{H[e][0] * (a <= 5 ? 1.f : -1.f), H[e][1], H[e][2], H[e][3]};
    };
    for (int i = 0; i < NH; i++) {
      const float x = 10.f * i / (NH - 1), t = x - floorf(x);
      const vec4 a = key((int)x - 1), b = key((int)x), c = key((int)x + 1), d = key((int)x + 2);
      auto cr = [&](float p, float q, float r, float s_) { return q + .5f * t * (r - p + t * (2 * p - 5 * q + 4 * r - s_ + t * (3 * (q - r) + s_ - p))); };
      g[i] = Sec{};
      g[i].c = ch + sr * (cr(a.x, b.x, c.x, d.x) * lerpM(1.f, bk, .5f)) + nu * (cr(a.y, b.y, c.y, d.y) - .36f) + sf * cr(a.z, b.z, c.z, d.z);
      g[i].col = T * .97f;
      g[i].a = {cr(a.w, b.w, c.w, d.w), 0, 0};
      g[i].fold = .55f;
    }
    for (int i = 0; i < NH; i++) {
      vec3 d = norm(g[std::min(NH - 1, i + 1)].c - g[std::max(0, i - 1)].c), o = norm(projPlane(nu + norm(g[i].c - ch - nu * .14f) * .5f, d));
      const float r = g[i].a.x;
      g[i].a = norm(cross(d, o)) * r;
      g[i].b = o * r * .80f;
    }
    sk.fine = 1;
    sk.tube(g, NH, Q == 2 ? 14 : 8);
    if (Q)
      for (float o : {-1.f, 1.f}) {
        vec3 nn = sf;
        m.st = S(0xdedace, M_CLOTH);
        m.cyl(ch + sr * (o * .034f) + nu * .10f + nn * .118f * bk, ch + sr * (o * .040f) - nu * .06f + nn * .150f * bk, .0035f, .0035f, 5);
      }
  }

  // ---- what is underneath, when there is nothing between
  if ((L.wear & WR_NUDITY) && lod < 2) {
    const vec3 gf = pv + hf * .085f - up * .045f;
    m.X = frame(hf, up, hr, gf);
    m.st = S(flesh, M_SKIN, .55f);
    if (L.fem) {
      m.roundBox({.010f, -.005f, 0}, {.018f, .014f, .026f}, .012f);
      m.st = S(flesh * .70f, M_SKIN, .6f);
      m.roundBox({.024f, -.006f, 0}, {.003f, .010f, .002f}, .002f);
    } else {
      m.roundBox({.010f, -.015f, 0}, {.020f, .017f, .024f}, .014f);
      m.cyl({.055f, -.020f, 0}, {.185f, .020f, 0}, .021f, .016f, 8);
      m.cyl({.185f, .020f, 0}, {.210f, .026f, 0}, .016f, .012f, 8);
      m.roundBox({.018f, -.060f, 0}, {.020f, .018f, .022f}, .016f);
    }
    m.X = mat4();
  }

  // ---- arms and hands
  sk.gather = 1;
  sk.fine = 1;
  vec3 slv = tee ? (L.longS ? L.top2 : flesh) : T;
  Mat sm = tee && !L.longS ? M_SKIN : M_CLOTH;
  float wide = tee && !L.longS ? .97f : tee ? 1.03f : sleeve;
  Finish pal[C_N];
  pal[C_SKIN] = S(flesh, M_SKIN, .55f);
  if (!arms) sk.seed += 2.6f;
  if (kit.only == 4) sk.seed += 1.3f;
  pal[C_TIP] = S(lerpM(flesh * vec3{1.10f, 1.02f, 1.0f}, vec3{.62f, .42f, .37f}, .30f * sat(dot(flesh, vec3{.8f, 1.2f, .8f}) - .10f)) * 1.10f, M_SKIN, .3f);
  for (int q = kit.only == 4; q < (kit.only == 3 ? 1 : 2) && arms; q++) {
    if (!(q ? armR : armL)) continue;
    const vec3 el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f), a0 = j[q ? J_SHR : J_SHL] - nu * drop + in * tuck;
    sk.rooted = !kit.loose;
    sk.root = ch + nu * .040f - in * .080f;
    sk.side = q;
    vec3 fd = norm(ha - el);
    n = 0;
    bool cuff = sm == M_CLOTH;
    auto sec = [&](float t, float r, float shd = 1, float x = 1) { l[n++] = {t, r * am * wide * x, 1, 1, slv * shd, sm}; };
    const bool nude = sm == M_SKIN;
    sec(-1, .032f);
    sec(-.72f, .0440f);
    sec(-.44f, .0502f);
    sec(-.18f, .0520f);
    sec(.10f, .0525f);
    if (Q) sec(.34f, nude ? .0505f : .0525f);
    sec(.55f, nude ? .0455f : .0495f);
    if (tt == 5 && Q) {
      for (float t : {.66f, .80f, .94f, 1.08f, 1.24f, 1.40f, 1.56f, 1.72f, 1.86f}) {
        sec(t - .05f, .044f, .76f, .93f);
        sec(t + .02f, .046f, 1.03f, 1.05f);
      }
      sec(1.95f, .034f, .8f);
    } else {
      if (Q) sec(.80f, nude ? .0420f : .0472f), sec(.91f, nude ? .0402f : .0460f);
      sec(1.0f, nude ? .0392f : .0452f, 1, 1.02f);
      if (Q) sec(1.09f, nude ? .0408f : .0450f), sec(1.2f, nude ? .0430f : .0444f);
      sec(1.45f, nude ? .0375f : .0415f);
      sec(1.75f, nude ? .0280f : .036f, 1, cuff ? 1.10f : 1);
      if (cuff && Q) {
        sec(1.88f, .0302f, 1, 1.14f);
        sec(1.90f, .0284f, .8f, 1.0f);
      }
      sec(1.985f, nude ? .0262f : cuff ? .0272f : .0290f, cuff ? .8f : 1, cuff ? 1.02f : .95f);
    }
    // the sleeve grows out of the body of the coat
    if (lod < 2) {
      sk.fine = tt == 5 ? (Q == 2 ? 2 : 1) : Q == 2 ? 3 : Q ? 2 : 1;
      sk.seed += 1.3f;
      sk.joins = tee ? 0 : 2;
    }
    sk.elbow = nude ? .10f : tt == 5 ? .12f : .24f;
    limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 22 : Q ? 12 : 7, 1, cuff ? 2 : 1);
    sk.elbow = 0;
    sk.joins = 0;
    if (L.stripes && Q && !tee)
      for (float o : {-.03f, .03f}) sk.ribbon(3, n - 2, o, o, .006f, .006f, L.trim, .0048f);
    if (tee) {
      n = 0;
      float z = L.baggy > 1.3f ? 1.f : .6f;
      for (vec2 v : {vec2{-1, .034f}, vec2{-.72f, .0480f}, vec2{-.44f, .0540f}, vec2{-.18f, .0568f}, vec2{.10f, .0575f}, vec2{.38f, .0585f + .005f * z}, vec2{.56f, .0590f + .008f * z},
                     vec2{.68f + .1f * z, .0595f + .009f * z}})
        l[n++] = {v.x, v.y * am, 1, 1, T * (v.x > .7f ? .88f : 1), M_CLOTH};
      sk.joins = lod < 2 ? 2 : 0;
      limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 22 : Q ? 12 : 8, 1, 2);
      sk.joins = 0;
    }
    sk.rooted = false;
    vec3 pm = j[q ? J_PMR : J_PML] - ha;
    float pl = len(pm), grip = sat((pl - .075f) / .04f);
    if (pl < .05f || pl > .135f) {
      pm = restPalm(fd, sf, nu, q);
      grip = 0;
    } else
      pm = pm / pl;
    {  // a loose wrist gives some thirty degrees, one that holds on to something twice as much; past that the palm turns instead
      const float lim = grip > .5f ? .90f : .50f, bent = dot(fd, pm);
      if (fabsf(bent) > lim) {
        vec3 o = projPlane(pm, fd);
        const vec3 r = restPalm(fd, sf, nu, q);
        const float w = smooth(.10f, .30f, len(o));
        o = norm(projPlane(o * w + r * ((1 - w) * .2f), fd));
        pm = norm(o * sqrtf(1 - lim * lim) + fd * (lim * sgn(bent)));
      }
    }
    if (L.bag > 1 && L.bag < 4 && q) grip = 1;
    if (L.hold && !q) grip = 1;
    vec3 hx = projPlane(fd, pm);
    if (len(hx) < .15f) hx = projPlane(-nu, pm);
    hx = norm(hx);
    faces();
    const float hs = L.fem ? .92f : 1.03f;
    const bool chrome = L.lcRole == C_WRENCH && q;
    const bool leather = L.lcRole == C_DEX || L.lcRole == C_VALE || L.lcRole == C_SABLE || L.lcRole == C_KILO;
    const Finish glove = chrome ? S(0x89949f,M_METAL,.23f,0,.8f) : leather ? S(0x28272d,M_PLAIN,.48f) : S(flesh,M_SKIN,.55f);
    pal[C_SKIN] = glove;
    if(chrome || (leather && L.lcRole!=C_KILO))pal[C_TIP]=glove;
    if (lod < 2) {  // the wrist, from the round forearm into the flat root of the hand
      const vec3 across_ = cross(hx, pm), u0 = ha - fd * .060f, u2 = ha + hx * (.024f * hs);
      Sec w[6];
      for (int i = 0; i < 6; i++) {
        const float t = i / 5.f, r0 = .0262f * am * (cuff ? .96f : .97f), k = smooth(.15f, .85f, t), slim = (1 - .10f * sinf(PI * std::min(1.f, t * 1.25f))) * (L.fem ? lerpM(1.f, .90f, k) : 1.f);
        const vec3 d = norm(lerpM(fd, hx, smooth(.2f, .8f, t))), a = norm(projPlane(across_, d)), c = lerpM(lerpM(u0, ha, t), lerpM(ha, u2, t), t);
        w[i] = {c, a * (lerpM(r0, .0262f * hs, k) * slim), cross(d, a) * (lerpM(r0, .0186f * hs, k) * slim), 1, 1, glove.col, glove.mat};
      }
      const int fab0 = sk.fab;
      sk.fab = -1, sk.fine = Q == 2 ? 2 : 1;
      sk.tube(w, 6, Q == 2 ? 20 : Q ? 12 : 7, 0, 0);
      sk.fab = fab0;
    }
    const size_t lcFinger = m.out->v.size();
    stamp(m, close_ ? gHands[mood.callHand == q ? 2 : grip > .5f] : *kit.hand[grip > .5f], frame(hx, pm * (L.fem ? -.90f : -1.f), (q ? cross(-pm, hx) : cross(hx, -pm)) * (L.fem ? .88f : 1.f), ha, hs), pal);
    if (chrome || L.lcRole == C_KILO) {
      for (size_t i=lcFinger; i<m.out->v.size(); ++i) {
        Vtx &v = m.out->v[i];
        if (chrome) v.m[3]=190;
        else if (dot(v.p-ha,hx)>.102f) {
          v.m[0]=M_SKIN;
          v.c[0]=MB::b8(flesh.x); v.c[1]=MB::b8(flesh.y); v.c[2]=MB::b8(flesh.z);
        }
      }
    }
    sk.fine = 1;
    if (L.hold == 1 && !q) {
      m.X = frame(hx, -pm, cross(hx, -pm), ha);
      m.st = S(0x2a2c34, M_PLAIN, .4f);
      m.roundBox({.075f, -.034f, .01f}, {.055f, .011f, .022f}, .006f);
      m.st = S(0x9fb8a0, M_PLAIN, .3f, .1f);
      m.box({.095f, -.046f, .01f}, {.018f, .002f, .015f});
      m.X = mat4();
    }
    if (L.hold == 2 && !q) {
      vec3 c = ha + hx * .06f + pm * .045f;
      m.st = S(0x2f5fa8, M_PLAIN, .6f);
      m.cyl(c - vec3{0, .05f, 0}, c + vec3{0, .055f, 0}, .028f, .037f, 12);
      m.st = S(0xf2efe6, M_PLAIN, .5f);
      m.cyl(c + vec3{0, .055f, 0}, c + vec3{0, .064f, 0}, .040f, .038f, 12);
    }
    if (q && (L.bag == 2 || L.bag == 3)) {
      vec3 h = ha + hx * .085f + pm * .02f, f = norm(flat(hf)), e = L.fem ? vec3{0, .05f, 0} : vec3{};
      m.X = mTrans(h) * mQuat(qbasis(f, {0, 1, 0}));
      if (L.bag == 2) {
        m.st = S(L.bagC, M_PLAIN, .7f);
        Ring b[] = {{{0, -.40f, 0}, {.125f, 0, 0}, {0, 0, .055f}, L.bagC * .85f, M_PLAIN},
                    {{0, -.30f, 0}, {.135f, 0, 0}, {0, 0, .062f}, L.bagC, M_PLAIN},
                    {{0, -.10f, 0}, {.150f, 0, 0}, {0, 0, .050f}, L.bagC, M_PLAIN}};
        for (auto &r : b) r.c += e;
        m.st = {};  // Keep the glow and metal finish off this bag.
        m.loft(b, 3, 16, true, .35f);
        m.st = S(0xe8e2d2, M_PLAIN);
        for (float o : {-1.f, 1.f}) {
          m.cyl({-.055f, -.10f, o * .03f}, {-.015f, 0, 0}, .003f, .003f, 4, false);
          m.cyl({.055f, -.10f, o * .03f}, {.015f, 0, 0}, .003f, .003f, 4, false);
          m.box(vec3{0, -.24f, o * .062f} + e, {.055f, .035f, .002f});
        }
      } else {
        m.st = S(L.bagC, M_PLAIN, .45f);
        m.roundBox({0, -.185f, 0}, {.205f, .140f, .042f}, .014f);
        m.st = S(0xc9a24a, M_METAL, .3f, 0, .9f);
        for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.012f, .012f, .044f});
        m.st = S(0x1a1a1c, M_PLAIN, .5f);
        m.box({0, -.012f, 0}, {.055f, .010f, .012f});
        for (float o : {-.048f, .048f}) m.box({o, -.03f, 0}, {.007f, .022f, .010f});
      }
      m.X = mat4();
    }
  }

  // ---- neck and head
  vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), rt = cross(fw, hu);
  mat4 X = frame(fw, hu, rt, hd, L.fem ? .95f : 1);
  pal[C_HAT] = S(L.hat, M_CLOTH, .92f);
  pal[C_HAT2] = L.hatT == 6 ? S({.022f, .022f, .026f}, M_PLAIN, .28f) : S(L.hat * (L.hatT == 4 ? .4f : .75f), M_CLOTH, .9f);
  pal[C_TRIM] = L.hatT == 6 ? S(0xc9a24a, M_METAL, .3f, 0, .9f) : S(L.hat, M_CLOTH, .9f);
  if (L.hatT == 7) pal[C_HAT] = S(L.hat, M_PLAIN, .35f);
  else {
    const float fab_ = ((L.hatT == 1 ? 8 : L.hatT == 4 || L.hatT == 6 ? 5 : L.hatT == 5 ? 2 : 7) + .5f) / 16;
    pal[C_HAT] = S(L.hat, M_GARB, .92f, 0, fab_);
    if (L.hatT == 2) pal[C_HAT2] = S(L.hat * .8f, M_GARB, .9f, 0, fab_);
  }
  if (crown) {
    const vec3 cf = norm(projPlane(sf, nu));
    const bool decap = len(hd - j[J_NECK]) > .40f;
    drawBust(m, *face, X, decap ? X : frame(cf, nu, sr, j[J_NECK] + nu * (.140f + HEAD_UP) + cf * .004f, L.fem ? .95f : 1), mood, (int)(faceHash(L) & 1023), later);
  }
  if (!crown) {
  } else if (L.hatT == 2 && L.capBack)
    stamp(m, *kit.hat, X * frame({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {.004f, .008f, 0}), pal);
  else if (L.hatT)
    stamp(m, *kit.hat, L.hatT == 6 ? X * frame(norm(vec3{1, .10f, 0}), norm(vec3{-.10f, 1, 0}), {0, 0, 1}, {-.004f, .009f, 0}) : X, pal);
  if (Q && crown) {
    m.X = X;
    if (L.glasses) {
      const Mesh &g_ = *kit.glasses;
      m.X = mat4();
      const uint32_t b0 = (uint32_t)m.out->v.size();
      for (Vtx x : g_.v) x.p = xform(X, x.p), x.n = xdir(X, x.n), m.out->v.push_back(x);
      for (uint32_t i : g_.i) m.out->i.push_back(b0 + i);
      m.X = X;
    }
    if (L.phones) {
      m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
      vec3 a{-.01f, .0f, .088f};
      for (int i = 0; i < 10; i++) {
        float t = PI * (i + 1) / 10;
        float r = L.hatT == 1 || L.hairT == 2 ? 1.12f : 1;
        vec3 b{-.01f, .152f * sinf(t) * r, .088f * cosf(t) + 0.f};
        m.cyl(a, b, .005f, .005f, 5, false);
        a = b;
      }
      for (float o : {-1.f, 1.f}) {
        m.st = S(0x17171a, M_PLAIN, .6f);
        m.cyl({-.008f, .002f, o * .076f}, {-.008f, .002f, o * .098f}, .034f, .030f, 12);
        m.st = S(L.trim, M_PLAIN, .4f);
        m.cyl({-.008f, .002f, o * .098f}, {-.008f, .002f, o * .101f}, .018f, .016f, 10);
      }
    }
    m.X = mat4();
  }

  if (!body) return;

  // ---- extras
  if (L.wear) {
    const int w = L.wear;
    auto front = [&](float v) {
      vec3 t = torso(v, L.fem);
      return t.y * lo * bk + ex + L.belly * .092f * lo * bk * expf(-(v - .13f) * (v - .13f) * 60);
    };
    auto on = [&](float x, float v, float z) { return pv + up * std::min(v, .36f) + nu * std::max(0.f, v - .36f) + sr * x + sf * (z * front(v)); };
    auto shell = [&](int q, vec3 p, vec3 d, vec3 &g_) {  // from inside a sleeve straight out to its surface
      float t = 0, k;
      for (int i = 0; i < 6; i++) t -= Skin::armAt(sk.arm[q], p + d * t, g_, k);
      return p + d * t;
    };
    auto around = [&](const float *v, const float *up_, int k, vec3 col) {  // rows of cloth right round the body at the heights v
      const uint32_t b0 = (uint32_t)m.out->v.size();
      const int W_ = sg + 2;
      for (int e = 0; e < k; e++)
        for (int i = 0; i <= W_; i++) {
          vec3 nn;
          const vec3 p = lay((float)(i % W_) / W_, v[e], up_[e], true, &nn);
          sk.put(p, nn, {.03f * i, v[e]}, col * (up_[e] < .003f ? .7f : 1), M_CLOTH);
        }
      for (int e = 0; e + 1 < k; e++)
        for (int i = 0; i < W_; i++) {
          const uint32_t q = b0 + e * (W_ + 1) + i;
          m.tri(q, q + 1, q + W_ + 2);
          m.tri(q, q + W_ + 2, q + W_ + 1);
        }
    };
    if (w & WR_VEST) {
      static const float VV[] = {-.070f, -.069f, -.055f, -.035f, -.015f, .005f, .03f, .06f, .10f, .14f, .18f, .22f, .26f, .30f, .34f, .38f, .41f, .44f, .4495f, .4505f};
      float up_[20];
      for (int i = 0; i < 20; i++) up_[i] = i == 0 || i == 19 ? .001f : .0065f;
      const vec3 safety = L.streetRole ? L.trim : vec3{.80f, .27f, .03f};
      if (Q) around(VV, up_, 20, safety);
      else {
        const float v[] = {-.07f, .03f, .18f, .32f, .45f}, u_[] = {.008f, .008f, .008f, .008f, .008f};
        around(v, u_, 5, safety);
      }
      const float bv[] = {.0245f, .025f, .042f, .059f, .0595f}, bu[] = {.0060f, .0112f, .0112f, .0112f, .0060f};
      around(bv, bu, 5, {.62f, .64f, .62f});
      if (Q) {
        for (float o : {-1.f, 1.f}) patch(24, 2, [&](float s, float f) { return lay(.25f + o * lerpM(.095f, .085f, s) + (f - .5f) * .05f * (1 - .3f * s), lerpM(-.066f, .447f, s), .0112f, true); }, {.62f, .64f, .62f}, 1.f);
        patch(24, 1, [&](float s, float f) { return lay(.25f + (f - .5f) * .012f, lerpM(-.066f, .447f, s), .0118f, true); }, {.12f, .12f, .10f}, 1.f);
      }
    }
    if ((w & (WR_BELT | WR_POUCH)) && Q) {
      {
        const float a = w & WR_BELT ? -.008f : .012f, b = w & WR_BELT ? .040f : .036f, v[] = {a, a + .001f, (a + b) * .5f, b - .001f, b}, u_[] = {.001f, .0065f, .0075f, .0065f, .001f};
        around(v, u_, 5, {.030f, .029f, .032f});
      }
      mat4 B = frame(hf, up, hr, pv);
      vec3 t = torso(.02f, L.fem) * bk;
      m.X = B;
      if (w & WR_BELT) {
        m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
        m.box({t.y * 1.1f + .022f, .016f, 0}, {.004f, .017f, .024f});
        m.st = S(0x17171a, M_PLAIN, .45f);
        m.roundBox({.010f, -.055f, t.x * 1.1f + .036f}, {.038f, .078f, .017f}, .008f);
        m.st = S(0x0f0f11, M_PLAIN, .5f);
        m.roundBox({-.018f, .034f, t.x * 1.1f + .038f}, {.018f, .034f, .013f}, .004f);
        m.st = S(0x1c1c20, M_PLAIN, .5f);
        m.roundBox({-.035f, .018f, -t.x * 1.1f - .030f}, {.022f, .056f, .015f}, .004f);
        m.cyl({-.045f, .07f, -t.x * 1.1f - .030f}, {-.045f, .14f, -t.x * 1.1f - .030f}, .005f, .004f, 6);
        for (float o : {-1.f, 1.f}) m.roundBox({t.y * .9f + .016f, .008f, o * t.x * .62f}, {.012f, .026f, .024f}, .005f);
        m.roundBox({-t.z * 1.1f - .020f, .010f, .05f}, {.014f, .028f, .030f}, .005f);
      } else {
        m.st = S(L.bagC, M_CLOTH, .85f);
        m.roundBox({t.y * 1.1f + .052f + L.belly * .05f, .005f, .02f}, {.036f, .052f, .092f}, .022f);
        m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
        m.box({t.y * 1.1f + .088f + L.belly * .05f, .030f, .02f}, {.002f, .002f, .070f});
      }
      m.X = mat4();
    }
    if ((w & WR_BADGE) && Q) {
      vec3 c = on_(tt == 2 ? -.078f : -.072f, tt == 2 ? .392f : .365f, .003f);
      m.X = frame(sf, nu, sr, c);
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      m.ball({0, 0, 0}, {.007f, .024f, .019f}, 8, 6);
      m.box({-.002f, -.002f, .144f}, {.004f, .006f, .026f});
      m.X = mat4();
    }
    if ((w & WR_PATCH) && Q)
      for (int q = 0; q < 2; q++) {
        vec3 a = j[q ? J_SHR : J_SHL], b = j[q ? J_ELR : J_ELL], d = norm(b - a), o = norm(projPlane(sr * (q ? 1.f : -1.f) + sf * .15f, d));
        vec3 e_;
        m.X = frame(o, -d, cross(o, -d), shell(q, lerpM(a, b, .36f) + o * .01f, o, e_) - o * .0015f);
        m.st = S(0x24427e, M_CLOTH, .8f);
        m.ball({0, 0, 0}, {.006f, .036f, .029f}, 8, 6);
        m.st = S(0xd2aa48, M_CLOTH, .7f);
        m.ball({.003f, .004f, 0}, {.005f, .018f, .014f}, 7, 5);
        m.X = mat4();
      }
    if ((w & WR_BRASS) && Q) {
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      for (float v : {.02f, .11f, .20f, .29f})
        for (float o : {-1.f, 1.f}) button(o * (.040f + .06f * v), v, .0095f, {.42f, .30f, .10f});
      for (float o : {-1.f, 1.f}) {
        vec3 a = j[o > 0 ? J_SHR : J_SHL];
        const vec3 e0 = a - nu * .024f - sr * (o * .040f);
        vec3 e1 = nu;
        const vec3 e2 = shell(o > 0, e0, nu, e1), e3 = norm(projPlane(sf, e1));
        m.X = frame(e3, e1, cross(e3, e1), e2 + e1 * .002f);
        m.roundBox({0, 0, 0}, {.035f, .006f, .052f}, .005f);
        m.X = mat4();
      }
    }
    if ((w & WR_SCARF) && Q) {
      vec3 sc = L.top2;
      sk.fab = 5;
      sk.fine = Q == 2 ? 3 : 1;
      Sec c[] = {ring(.476f, 1.12f, .010f, sc * .7f), ring(.492f, 1.36f, .017f, sc), ring(.510f, 1.44f, .020f, sc), ring(.524f, 1.34f, .016f, sc * .8f), ring(.536f, 1.40f, .019f, sc), ring(.550f, 1.20f, .012f, sc * .9f),
                 ring(.553f, 1.04f, .003f, sc * .5f)};
      for (Sec &x : c) x.fold = .85f;
      sk.tube(c, 7, sg, 0, 0);
      sk.fine = 1;
      for (int e = 0; e < 2; e++)
        piece(16, [&](float s, int k) {
          const float x = k / 1.5f - 1, w_ = lerpM(.034f, .052f, smooth(0, .5f, s));
          return lay(.25f - .030f + e * .050f + x * w_ + .006f * sinf(s * 5 + e), lerpM(.512f, e ? .20f : .11f, s), .013f + .009f * (1 - e) + .010f * smooth(.25f, 0, s) + .005f * cosf(x * 4.5f + e * 2 + s * 3));
        }, sc * (e ? .84f : .98f));
    }
    if ((w & WR_CAMERA) && Q) {
      vec3 c = on(0, .20f, 1) + sf * .040f, a = on(-.075f, .47f, .55f), b = on(.075f, .47f, .55f);
      for (float o : {-1.f, 1.f}) {
        (void)a, (void)b;
        webbing({{.25f - o * .070f, .208f, .032f}, {.25f - o * .080f, .30f, .014f}, {.25f - o * .098f, .40f, .010f}, {.25f - o * .135f, .465f, .011f}, {.25f - o * .20f, .492f, .012f}, {.25f - o * .33f, .505f, .010f}, {.25f - o * .52f, .502f, .009f}}, .0065f, {.03f, .03f, .035f});
      }
      m.X = frame(sf, nu, sr, c);
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.roundBox({0, 0, 0}, {.024f, .036f, .064f}, .007f);
      m.st = S(0xa8acb2, M_METAL, .35f, 0, .8f);
      m.box({0, .038f, 0}, {.020f, .006f, .050f});
      m.st = S(0x101014, M_PLAIN, .3f);
      m.cyl({.02f, -.004f, .008f}, {.062f, -.004f, .008f}, .028f, .026f, 14);
      m.st = S(0x3a4a68, M_PLAIN, .1f);
      m.cyl({.0615f, -.004f, .008f}, {.063f, -.004f, .008f}, .020f, .020f, 12);
      m.X = mat4();
    }
  }

  // ---- bags worn on the body
  auto P3 = [&](float x, float y, float z) { return ch + sr * x + nu * y + sf * z; };
  float dp = bk * (tt == 5 ? 1.22f : tt == 0 ? 1.02f : 1.10f);
  sk.fab = 7;
  sk.fine = 1;
  auto strap = [&](std::initializer_list<vec3> p, vec3 col, float w) {
    n = 0;
    for (auto &q : p) g[n++].c = q;
    for (int i = 0; i < n; i++) {
      vec3 d = norm(p.begin()[std::min(n - 1, i + 1)] - p.begin()[std::max(0, i - 1)]), o = norm(projPlane(p.begin()[i] - (ch - nu * .02f), d));
      g[i].a = cross(d, o) * w;
      g[i].b = o * .007f;
      g[i].f = g[i].k = 1;
      g[i].col = col;
      g[i].mat = M_CLOTH;
    }
    sk.tube(g, n, 6);
  };
  if (L.bag == 1) {
    m.X = frame(sf, nu, sr, ch);
    float b = -.110f * dp;
    Ring r[] = {{{b - .06f, -.275f, 0}, {.050f, 0, 0}, {0, 0, .115f}, L.bagC * .8f}, {{b - .068f, -.24f, 0}, {.078f, 0, 0}, {0, 0, .140f}, L.bagC},
                {{b - .070f, -.08f, 0}, {.082f, 0, 0}, {0, 0, .146f}, L.bagC},       {{b - .060f, .06f, 0}, {.072f, 0, 0}, {0, 0, .138f}, L.bagC},
                {{b - .045f, .115f, 0}, {.045f, 0, 0}, {0, 0, .110f}, L.bagC},       {{b - .035f, .13f, 0}, {.012f, 0, 0}, {0, 0, .06f}, L.bagC * .9f}};
    m.st = {};  // Keep the glow and metal finish off this bag.
    m.loft(r, 6, Q ? 18 : 10, true, .62f);
    if (Q) {
      Ring k[] = {{{b - .120f, -.235f, 0}, {.030f, 0, 0}, {0, 0, .100f}, L.bagC * .85f},
                  {{b - .128f, -.20f, 0}, {.044f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .128f, -.10f, 0}, {.042f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .120f, -.065f, 0}, {.020f, 0, 0}, {0, 0, .100f}, L.bagC * .7f}};
      m.loft(k, 4, 14, true, .6f);
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
      m.box({b - .170f, -.10f, .05f}, {.004f, .016f, .004f});
    }
    m.X = mat4();
    for (float o : {-1.f, 1.f})
      webbing({{.25f - o * .400f, .40f, .012f}, {.25f - o * .385f, .455f, .012f}, {.25f - o * .335f, .479f, .012f}, {.25f - o * .235f, .4860f, .012f}, {.25f - o * .150f, .470f, .011f}, {.25f - o * .108f, .42f, .010f}, {.25f - o * .098f, .35f, .011f}, {.25f - o * .115f, .28f, .010f}, {.25f - o * .175f, .215f, .009f}, {.25f - o * .270f, .19f, .008f}}, .0205f, L.bagC * .88f);
  }
  if (L.bag == 4) {
    vec3 b = pv - hr * (.215f * bk) - up * .02f - hf * .02f;
    for (float o : {-1.f, 1.f}) {
      if (Q) webbing({{.5f - o * .05f, .485f, .010f}, {.5f + o * .035f, .479f, .011f}, {.5f + o * .095f, .452f, .010f}, {.5f + o * .125f, .37f, .011f}, {.5f + o * .115f, .25f, .012f}, {.5f + o * .070f, .13f, .014f}, {.5f + o * .030f, .065f, .018f}}, .0115f, L.bagC * .7f);
      const vec3 e = Q ? lay(.5f + o * .030f, .067f, .018f) : P3(-.135f, -.05f, .115f * dp * o);
      strap({e, lerpM(e, b + hf * (o * .09f) + up * .08f, .5f), b + hf * (o * .09f) + up * .08f}, L.bagC * .7f, .011f);
    }
    m.X = frame(hf, up, hr, b);
    m.st = S(L.bagC, M_PLAIN, .5f);
    m.roundBox({0, 0, 0}, {.130f, .095f, .042f}, .022f);
    m.st = S(L.bagC * .75f, M_PLAIN, .5f);
    m.roundBox({0, .035f, -.036f}, {.120f, .050f, .012f}, .008f);
    m.X = mat4();
  }
}

