// ---- the loaded city ---------------------------------------------------------
static void paintBikes();
static void paintPlaces();
namespace under {
void trainPaint();  // signs, ads and the map in the train. 32_train.inc
}
enum TileKind { TK_BLOCK, TK_SHORE, TK_EAST, TK_PARK, TK_EDGE_N, TK_EDGE_S, TK_BRIDGE, TK_JERSEY, TK_WATER };
// The surface of a loaded tile without its small parts, kept so that a bullet can ask what it has hit.
struct Rind {
  struct Tri {
    vec3 a, b, c;
    uint8_t col[3], mat;
  };
  struct Box {
    vec3 c, h;
    int from, n;
  };
  std::vector<Tri> tri;
  std::vector<Box> box;
  void take(const Cooked &m, int lod) {
    for (const Chunk &q : m.ch) {
      box.push_back({q.c, q.h, (int)tri.size(), (int)q.n[lod] / 3});
      for (uint32_t k = q.first[lod], e = k + q.n[lod]; k < e; k += 3) {
        const GVtx &a = m.v[m.i[k]];
        tri.push_back({a.p, m.v[m.i[k + 1]].p, m.v[m.i[k + 2]].p, {a.c[0], a.c[1], a.c[2]}, a.m[0]});
      }
    }
  }
  // The first triangle on the way from o along d, within best metres.
  const Tri *hit(vec3 o, vec3 d, float &best) const {
    const Tri *f = nullptr;
    const vec3 m = o + d * (best * .5f), e = vec3{fabsf(d.x), fabsf(d.y), fabsf(d.z)} * (best * .5f);
    for (const Box &q : box) {
      if (fabsf(q.c.x - m.x) > q.h.x + e.x + .01f || fabsf(q.c.y - m.y) > q.h.y + e.y + .01f || fabsf(q.c.z - m.z) > q.h.z + e.z + .01f) continue;
      for (int k = q.from; k < q.from + q.n; k++) {
        const Tri &t = tri[k];
        const vec3 u = t.b - t.a, v = t.c - t.a, h = cross(d, v);
        const float a = dot(u, h);
        if (fabsf(a) < 1e-9f) continue;
        const vec3 s = o - t.a;
        const float x = dot(s, h) / a;
        if (x < 0 || x > 1) continue;
        const vec3 w = cross(s, u);
        const float y = dot(d, w) / a, z = dot(v, w) / a;
        if (y < 0 || x + y > 1 || z < 0 || z >= best) continue;
        best = z;
        f = &t;
      }
    }
    return f;
  }
};
// The coarse height probes, tyre contacts, and drawable floor share this one
// profile. Store impacts in world space so streaming a district cannot heal it.
struct StreetScar {
  vec3 p;
  float r,t;
  uint32_t seed;
  bool shot() const { return r<.46f; }
  float reach() const { return 1.53f*r; }
  float shape(float x,float z) const {
    float u=(x-p.x)/r,v=(z-p.z)/r;
    float d=u*u+v*v;
    if(d>1.54f)return 0;
    // Lobed perimeters and fractured aggregate. The rim comes up outside
    // the depression. A second blast cannot leave a ridge across a deeper one.
    float a=(seed&127)*.049f;
    float wave=.052f*sinf(9*u+3*v+a)+.041f*sinf(4*u-8*v+a*2)+.034f*cosf(15*u+12*v+a*3);
    float q=sqrtf(d)*(1.f+wave);
    float grit=cosf(17*u+13*v+a)*sinf(25*v-5*u-a);
    float depth=shot()?std::min(.062f,r*.265f):std::min(.184f,r*.09f);
    float bowl=(1-smooth(.10f,.85f,q))*.61f+(1-smooth(.54f,.80f,q))*.39f;
    float rim=smooth(.63f,.82f,q)*(1-smooth(.82f,1.065f,q));
    return depth*(rim*(.17f+.096f*grit)-bowl*(.98f+.045f*grit));
  }
};
static constexpr int STREET_CAP=64;
static std::vector<StreetScar> gStreetScars;
static std::array<uint64_t,128*96> streetIndex{};
static uint32_t streetRevision=1;
static inline int streetIX(float x){return (int)clampf((x+2048.f)/32,0,127);}
static inline int streetIZ(float z){return (int)clampf((z+1536.f)/32,0,95);}
static void indexStreetScars(){
  streetIndex.fill(0);
  for(size_t i=0;i<gStreetScars.size();i++){
    const auto &h=gStreetScars[i];
    for(int z=streetIZ(h.p.z-h.reach());z<=streetIZ(h.p.z+h.reach());++z)
      for(int x=streetIX(h.p.x-h.reach());x<=streetIX(h.p.x+h.reach());++x)
        streetIndex[z*128+x]|=1ull<<i;
  }
  ++streetRevision;
}
static void resetStreetScars(std::vector<StreetScar> v){
  if(v.size()>STREET_CAP)v.resize(STREET_CAP);
  gStreetScars=std::move(v);
  indexStreetScars();
}
static inline float streetBend(float x,float z){
  if(gStreetScars.empty()) return 0;
  uint64_t bits=streetIndex[streetIZ(z)*128+streetIX(x)];
  float y=0;
  for(;bits;bits&=bits-1){
    const auto &h=gStreetScars[__builtin_ctzll(bits)];
    if(gTime<h.t||fabsf(x-h.p.x)>h.reach()||fabsf(z-h.p.z)>h.reach())continue;
    float k=h.shape(x,z);
    if(k<0? k<y : (y>=0&&k>y))y=k;
  }
  return y;
}

// Keep a small, independent copy of the ground, its kerbs and paint. A
// burst only recooks this layer, never the buildings or surrounding blocks.
struct StreetBed {
  using Tri=std::array<Vtx,3>;
  struct Batch {
    std::vector<Tri> tri;
    float x0=1e6f,x1=-1e6f,z0=1e6f,z1=-1e6f;
    void add(const Vtx &v){
      x0=std::min(x0,v.p.x); x1=std::max(x1,v.p.x);
      z0=std::min(z0,v.p.z); z1=std::max(z1,v.p.z);
    }
  } src,pending;
  GpuMesh gpu;
  Rind skin;
  uint64_t last=0;
  bool dirty=true;
  // Only the tile worker writes pending. It is handed off with skinN.
  void separate(Mesh &m){
    pending=Batch{};
    size_t kept=0;
    for(size_t k=0;k+2<m.i.size();k+=3){
      const Vtx &a=m.v[m.i[k]],&b=m.v[m.i[k+1]],&c=m.v[m.i[k+2]];
      uint8_t mat=a.m[0];
      if((famOf(mat)==FM_GROUND || mat==M_STONE || mat==M_GRASS) &&
         std::min({a.p.y,b.p.y,c.p.y})>=-.022f &&
         std::max({a.p.y,b.p.y,c.p.y})<=.18f){
        pending.add(a);pending.add(b);pending.add(c);
        pending.tri.push_back(dot(cross(b.p-a.p,c.p-a.p),a.n+b.n+c.n)<0?Tri{a,c,b}:Tri{a,b,c});
      }else{
        for(int j=0;j<3;j++)m.i[kept++]=m.i[k+j];
      }
    }
    m.i.resize(kept);
  }
  void take(){
    src=std::move(pending);
    dirty=true;
    skin=Rind{};
  }
  void clear(){
    gpu.free();skin=Rind{};src=Batch{};pending=Batch{};dirty=true;
  }
  struct Face {
    Vtx v[10];
    int n=0;
    void add(const Vtx &a){
      if(n<10)v[n++]=a;
    }
  };
  static Vtx interpolate(const Vtx &a,const Vtx &b,float f){
    auto v=a;
    v.p=lerpM(a.p,b.p,f);
    v.n=lerpM(a.n,b.n,f);
    v.uv=a.uv+(b.uv-a.uv)*f;
    for(int i=0;i<3;i++)v.c[i]=uint8_t(lerpM(a.c[i],b.c[i],f)+.5f);
    return v;
  }
  static void shard(Mesh &m,vec3 p,float w,uint32_t seed,bool concrete){
    Rng s(seed);
    const float spin=s.r(0,TAU);
    // Chipped flakes of the top course. Dark sides, a narrow exposed
    // aggregate bevel, and a planar face canted towards one raised edge.
    float width=s.r(.41f,.84f),tilt=s.chance(.18f)?s.r(.22f,.53f):s.r(-.08f,.13f);
    vec3 a{cosf(spin)*w,0,sinf(spin)*w},b{-a.z*width,0,a.x*width};
    int sides=4+s.i(4);
    float lift=w*(s.r(.095f,.225f)+.52f*fabsf(tilt));
    vec3 top[7],lip[7],foot[7],root[7];
    for(int i=0;i<sides;i++){
      float t=TAU*(i+s.r(-.17f,.17f))/sides;
      float u=cosf(t)*s.r(.71f,1.34f),v=sinf(t)*s.r(.66f,1.24f);
      vec3 e=a*u-b*v;
      float k=s.r(.83f,.97f);
      top[i]=p+e*k+vec3{0,lift+tilt*w*u*k,0};
      lip[i]=p+e+vec3{0,lift+w*(tilt*u-s.r(.035f,.12f)),0};
      foot[i]=p+e*s.r(.90f,1.04f)+vec3{0,w*.036f,0};
      root[i]=p+e*1.14f-vec3{0,w*.14f,0};
    }
    MB mb(&m);
    vec3 col=(concrete?rgb(0x99938c):rgb(0x585457))*s.r(.71f,1.20f);
    auto face=[&](vec3 u,vec3 v,vec3 t,float light){
      vec3 n=norm(cross(v-u,t-u));
      mb.st=S(col*light,M_STONE,.85f);
      auto k=mb.vert(u,n,{0,0});mb.vert(v,n,{w,0});mb.vert(t,n,{0,w});
      mb.tri(k,k+1,k+2);
    };
    for(int i=1;i+1<sides;++i)face(top[0],top[i],top[i+1],1.f);
    for(int i=0;i<sides;i++){
      int j=(i+1)%sides;
      float edge=s.r(1.05f,1.36f);
      face(top[i],lip[i],lip[j],edge);face(top[i],lip[j],top[j],edge);
      face(lip[i],foot[i],foot[j],.62f);face(lip[i],foot[j],lip[j],.65f);
      face(foot[i],root[i],root[j],.24f);face(foot[i],root[j],foot[j],.26f);
    }
  }
  // Recursively cut only cells touched by a blast. World-aligned binary
  // planes give both triangles on a common edge the very same split points,
  // including when the ground and its zebra stripes belong to different tiles.
  static int span(float lo,float hi,float inv){
    return (int)ceilf(hi*inv)-(int)floorf(lo*inv);
  }
  static float plane(float lo,float hi,float inv){
    while(span(lo,hi,inv*.5f)>1 && inv>.002f) inv*=.5f;
    return (floorf(lo*inv)+1.f)/inv;
  }
  static void clip(Mesh &m,const Face &f,uint64_t hits,int depth=0){
    if(f.n<3)return;
    float a=f.v[0].p.x,b=a,c=f.v[0].p.z,d=c;
    for(int i=1;i<f.n;i++){
      vec3 p=f.v[i].p;
      a=std::min(a,p.x);b=std::max(b,p.x);c=std::min(c,p.z);d=std::max(d,p.z);
    }
    uint64_t local=0;
    float nearD=1e9f,inv=0;
    const StreetScar *focus=nullptr;
    for(;hits;hits&=hits-1){
      int idx=__builtin_ctzll(hits);
      const auto &h=gStreetScars[idx];
      const float x=h.p.x,z=h.p.z,r=h.reach();
      float u=x-clampf(x,a,b),v=z-clampf(z,c,d);
      if(u*u+v*v>r*r)continue;
      local|=1ull<<idx;
      inv=std::max(inv,h.shot()?(h.r<.21f?32.f:16.f):(h.r<1.6f?8.f:4.f));
      u=((a+b)*.5f-x)/h.r; v=((c+d)*.5f-z)/h.r;
      if(u*u+v*v<nearD)focus=&h,nearD=u*u+v*v;
    }
    if(local && depth<40){
      int nx=span(a,b,inv),nz=span(c,d,inv);
      if(nx>1||nz>1){
        bool splitX=nx>=nz;
        float mid=splitX?plane(a,b,inv):plane(c,d,inv);
        auto off=[&](const Vtx &w){return (splitX?w.p.x:w.p.z)-mid;};
        Face l,r;
        for(int i=0;i<f.n;i++){
          auto &u=f.v[i];auto &v=f.v[(i+1)%f.n];
          float p=off(u),q=off(v);
          if(p<=0)l.add(u);
          if(p>=0)r.add(u);
          if((p<0&&q>0)||(p>0&&q<0)){
            Vtx vtx=p<0?interpolate(u,v,p/(p-q)):interpolate(v,u,q/(q-p));
            if(splitX)vtx.p.x=mid;else vtx.p.z=mid;
            l.add(vtx);r.add(vtx);
          }
        }
        clip(m,l,local,depth+1);
        clip(m,r,local,depth+1);
        return;
      }
    }
    uint32_t start=(uint32_t)m.v.size();
    for(int i=0;i<f.n;i++){
      Vtx v=f.v[i];
      if(focus){
        const auto &h=*focus;
        float x=v.p.x,z=v.p.z;
        float bend=streetBend(x,z);
        v.p.y+=bend;
        if(famOf(v.m[0])==FM_GROUND){
          v.uv={(x-h.p.x)/h.r,(z-h.p.z)/h.r};
          v.m[3]=h.shot()?252:253;
        }else{
          float k=.32f+.68f*smooth(.20f,1.26f,len(vec2{x-h.p.x,z-h.p.z})/h.r);
          for(int j=0;j<3;j++)v.c[j]=(uint8_t)(v.c[j]*k);
        }
      }
      m.v.push_back(v);
    }
    vec3 N{};
    for(int j=1;j+1<f.n;j++){
      vec3 n=cross(m.v[start+j].p-m.v[start].p,m.v[start+j+1].p-m.v[start].p);
      if(dot(n,n)<1e-16f)continue;
      N+=n;
      m.i.push_back(start);m.i.push_back(start+j);m.i.push_back(start+j+1);
    }
    if(!focus||dot(N,N)<1e-16f)return;
    N=norm(N);
    for(int i=0;i<f.n;i++)m.v[start+i].n=norm(m.v[start+i].n*.20f+N*.80f);
    if(N.y<.56f||nearD<.23f||nearD>1.38f||f.v[0].m[0]==M_PAINT)return;
    vec3 hub{};
    for(int i=0;i<f.n;i++)hub+=m.v[start+i].p;
    hub*=1.f/f.n;
    uint32_t hash=focus->seed^((uint32_t)(int)floorf(hub.x*117)*2654435761u)^((uint32_t)(int)floorf(hub.z*117)*2246822519u);
    Rng s(hash);
    if(s.chance(focus->shot()?.107f:.205f))
      shard(m,hub,std::min(.165f,1.f/inv)*s.r(.29f,1.15f),hash,f.v[0].m[0]!=M_ASPHALT);
  }
  bool refresh(){
    uint64_t active=0,stamp=0;
    for(size_t i=0;i<gStreetScars.size();++i){
      const auto &h=gStreetScars[i];
      float r=h.reach();
      if(gTime<h.t || h.p.x+r<src.x0 || h.p.x-r>src.x1 || h.p.z+r<src.z0 || h.p.z-r>src.z1)continue;
      active|=1ull<<i;
      stamp=(stamp^(uint64_t(h.seed)+1))*1099511628211ull;
    }
    if(!dirty && stamp==last)return false;
    last=stamp;dirty=false;
    skin=Rind{};
    if(src.tri.empty()){gpu.free();return true;}
    Mesh m;
    m.v.reserve(src.tri.size()*3);m.i.reserve(src.tri.size()*3);
    for(auto &t:src.tri){
      Face f;
      for(const auto &v:t)f.add(v);
      clip(m,f,active);
    }
    Cooked out=cook(m,16,false);
    gpu.commit(out);
    skin.take(out,0);
    return true;
  }
};
