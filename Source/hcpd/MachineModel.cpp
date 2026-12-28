#include "hcpd/MachineModel.hpp"

namespace HAL::HCM {
namespace {
constexpr vec3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr vec3 O{};
struct Section {float x,y,h,w,z=0;};
struct Rim {float radius,h;};

struct Foundry {
  MB m;
  bool full,nearby;
  int seg;
  const Finish navy=S(0x243750,M_CARPAINT,.315f), ink=S(0x172334,M_CARPAINT,.318f),
       blue=S(0x1350aa,M_CARPAINT,.26f), ceramic=S(0xd0d9da,M_CARPAINT,.284f),
       frost=S(0x8eabbc,M_CARPAINT,.334f), iron=S(0x252930,M_METAL,.46f,0,.49f),
       steel=S(0x647483,M_METAL,.29f,0,.69f), brushed=S(0xa6b2b2,M_METAL,.225f,0,.81f),
       silver=S(0xcfdbdf,M_METAL,.165f,0,.81f), hose=S(0x151920,M_RUBBER,.64f),
       glass=S(0x172c40,M_METAL,.088f,0,.935f), violet=S(0x382a56,M_METAL,.135f,0,.83f),
       brass=S(0xc78241,M_METAL,.30f,0,.70f), rescue=S(0xf19c20,M_CARPAINT,.32f),
       red=S(0xff4029,M_GLOW,.20f,.68f), hot=S(0xff9118,M_GLOW,.22f,.52f),
       strobe=S(0x1e85ff,M_GLOW,.22f,.84f), cold=S(0x76ecff,M_GLOW,.18f,.69f),
       white=S(0xd3f4ff,M_GLOW,.19f,.86f), graphite=S(0x343b47,M_STEEL,.46f,0,.35f);
  Foundry(Mesh &mesh,int lod):m(&mesh),full(lod==0),nearby(lod<2),seg(full?32:nearby?18:10){}
  void axle(Finish f,vec3 p,vec3 axis,float a,float b,float r,float end=-1,int n=0,bool caps=true){
    m.st=f;m.cyl(p+axis*a,p+axis*b,r,end<0?r:end,n?n:seg,caps);
  }
  void rod(Finish f,vec3 a,vec3 b,float r,float end=-1,int n=0){
    m.st=f;m.cyl(a,b,r,end<0?r:end,n?n:full?12:nearby?8:5);
  }
  void clip(Finish f,vec3 c,vec3 h,float bevel=.012f){
    m.st=f;
    if(nearby && bevel>0)m.roundBox(c,h,std::min(bevel,.86f*std::min(h.x,std::min(h.y,h.z))));
    else m.box(c,h);
  }
  void ball(Finish f,vec3 p,vec3 h){m.st=f;m.ball(p,h,full?22:nearby?12:8,full?14:nearby?8:5);}
  void cable(Finish f,std::initializer_list<vec3> path,float r){
    if(nearby){m.st=f;m.tube(path,r,full?8:5);}
  }
  void bolt(vec3 p,vec3 n,float r=.014f){
    if(!full)return;
    axle(iron,p,n,-.30f*r,.18f*r,r*1.35f,r*1.24f,10);
    axle(brushed,p,n,.16f*r,.49f*r,r,r*.87f,6);
    axle(hose,p,n,.48f*r,.51f*r,r*.37f,-1,6);
  }
  // Loft cross-sections along an arbitrary axis, including radiused ends.
  void fair(Finish f,std::initializer_list<Section> sections,float power=.57f,vec3 along=X,vec3 high=Y){
    Ring ring[32];int n=0;vec3 across=cross(along,high);
    for(auto s:sections)ring[n++]={along*s.x+high*s.y+across*s.z,high*s.h,-across*s.w,f.col,f.mat,f.rough};
    int N=full?32:nearby?16:8;
    m.st=f;m.loft(ring,n,N,true,power);
    auto &I=m.out->i;
    for(size_t i=I.size()-3*N;i<I.size();i+=3)std::swap(I[i+1],I[i+2]);
  }
  // An extruded, edge-broken stamping. Points follow the perimeter of
  // the plate in the plane of the mounting face.
  void plate(Finish f,vec3 c,vec3 a,vec3 b,std::initializer_list<vec2> shape,float thick,float bevel){
    vec3 n=norm(cross(a,b));int k=0;
    vec3 p[24],mid{};
    float area=0;vec2 prev=*(shape.end()-1);
    for(auto q:shape){area+=prev.x*q.y-q.x*prev.y;mid+=p[k++]=c+a*q.x+b*q.y;prev=q;}
    mid=mid/float(k);
    if(area<0)std::reverse(p,p+k);
    m.st=f;
    for(int j=0;j<k;j++){
      int i=(j+k-1)%k;
      vec3 u=p[i],v=p[j],U=u-n*bevel,V=v-n*bevel;
      vec3 da=mid-u,db=mid-v;
      vec3 A=u+norm(da)*bevel*1.38f,B=v+norm(db)*bevel*1.38f;
      if(bevel>0)m.quad(U,V,B,A);
      if(thick>bevel)m.quad(u-n*thick,v-n*thick,V,U);
      auto start=m.vert(mid,n,{.5f,.5f});
      m.vert(A,n,{0,0});m.vert(B,n,{1,0});m.tri(start,start+1,start+2);
      if(thick>0){
        auto back=m.vert(mid-n*thick,-n,{.5f,.5f});
        m.vert(v-n*thick,-n,{0,0});m.vert(u-n*thick,-n,{1,0});m.tri(back,back+1,back+2);
      }
    }
  }
  // Stencilled civil shield and four-letter ribbon, extruded rather than
  // atlas backed so they stay readable on the smallest camera body.
  void shield(vec3 c,vec3 a,vec3 b,float h){
    if(!nearby)return;
    vec3 n=norm(cross(a,b));a=a*h;b=b*h;
    auto layer=[&](Finish f,float offset,float scale){
      plate(f,c+n*(offset*h),a*scale,b*scale,{{-.44f,.36f},{0,.50f},{.44f,.36f},{.39f,-.22f},{0,-.55f},{-.39f,-.22f}},0,0);};
    layer(ceramic,.009f,1);layer(blue,.017f,.85f);layer(ink,.024f,.73f);
    m.st=cold;
    for(float t:{-.03f,.16f}){
      auto pt=[&](float x,float y){return c+a*x+b*(t+y)+n*(.033f*h);};
      m.quad(pt(-.23f,-.108f),pt(0,0),pt(0,.088f),pt(-.23f,-.014f));
      m.quad(pt(0,0),pt(.23f,-.108f),pt(.23f,-.014f),pt(0,.088f));
    }
  }
  void letters(vec3 c,vec3 a,vec3 b,float h,Finish f){
    if(!nearby)return;
    m.st=f;
    auto bar=[&](float x,float y,float w,float u){
      vec3 q=c+a*((x-1.715f)*h)+b*((y-.50f)*h);
      m.quad(q,q+a*(w*h),q+a*(w*h)+b*(u*h),q+b*(u*h));};
    bar(0,0,.19f,1);bar(.56f,0,.19f,1);bar(.19f,.40f,.37f,.19f);
    bar(.90f,.06f,.19f,.88f);
    for(float y:{0.f,.80f})bar(.96f,y,.64f,.20f);
    bar(1.75f,0,.19f,1);bar(1.94f,.82f,.47f,.18f);bar(1.94f,.36f,.47f,.18f);bar(2.31f,.42f,.18f,.52f);
    bar(2.64f,0,.19f,1);bar(3.21f,.09f,.19f,.82f);
    for(float y:{0.f,.82f})bar(2.83f,y,.49f,.18f);
  }
  void slot(vec3 c,vec3 a,vec3 b,int count,float pitch,float width,float height){
    if(!nearby)return;
    vec3 normal=norm(cross(a,b));
    for(int i=0;i<count;i++){
      vec3 q=c+a*((i-(count-1)*.5f)*pitch);
      m.st=hose;
      m.quad(q-a*width-b*height,q+a*width-b*height,q+a*width+b*height,q-a*width+b*height);
      if(full){m.st=steel;
        vec3 lip=q+a*width,tip=lip-a*width*.52f+normal*(width*.52f);
        m.quad(tip-b*height,lip-b*height,lip+b*height,tip+b*height);}
    }
  }
  // A rolled, hollow annulus, including the duct throat seen from below.
  void lathe(Finish f,vec3 c,vec3 n,std::initializer_list<Rim> line,int N=0){
    m.st=f;
    if(!N)N=full?48:nearby?26:14;
    vec3 a=fabsf(n.y)>.9f?X:Y,b=cross(n,a);
    for(auto it=line.begin()+1;it!=line.end();++it){
      auto A=it[-1],B=*it;
      float dh=B.h-A.h,dr=B.radius-A.radius;
      auto base=(uint32_t)m.out->v.size();
      for(auto cut:{A,B})for(int i=0;i<=N;i++){
        vec2 q=MB::circle(N,i);
        vec3 r=a*q.x+b*q.y;
        m.vert(c+r*cut.radius+n*cut.h,norm(r*dh-n*dr),{TAU*i*cut.radius/N,cut.h});
      }
      for(int i=0;i<N;i++){auto j=base+i;m.tri(j,j+1,j+N+1);m.tri(j+1,j+N+2,j+N+1);}
    }
  }
  // Recessed heat-treated bearing and outer locking ring.
  void joint(vec3 c,float r,float span){
    axle(iron,c,Z,-span,span,r);
    for(float s:{-1.f,1.f}){
      vec3 n=Z*s;pivot(c+n*span,n,r);
    }
  }
  void pivot(vec3 c,vec3 n,float r){
    axle(steel,c,n,0,.12f*r,.94f*r,.88f*r);
    axle(ink,c,n,.12f*r,.21f*r,.78f*r);
    axle(brushed,c,n,.21f*r,.30f*r,.53f*r,.46f*r);
    if(nearby){
      axle(iron,c,n,.30f*r,.34f*r,.35f*r,-1,10);
      axle(graphite,c,n,.34f*r,.38f*r,.21f*r,-1,6);
      if(full)for(int i=0;i<8;i++){
        float t=TAU*i/8;vec3 u=fabsf(n.y)>.5f?X:Y;
        axle(brushed,c+(u*cosf(t)+cross(n,u)*sinf(t))*r*.645f,n,.20f*r,.233f*r,.056f*r,-1,6);
      }
    }
  }
  void body();void pelvis();void visor();void coxa();void tibia();void shoe();void arm();void gatling();
  void watcher();void gimbal(bool big);void fan(bool big,bool reverse);void duct(bool big);
  void vtol();void gate();
};


// Warden / M-17. All upper hard points sit on the traversing plate.
// Leg joints and the gyro base stay with the chassis when it is looking
// over a shoulder. The rear heat exchanger is the exposed weak point.
void Foundry::pelvis(){
  fair(iron,{{-.42f,0,.108f,.17f},{-.33f,0,.184f,.29f},{.16f,0,.184f,.27f},{.29f,-.04f,.092f,.18f}},.61f);
  joint(O,.176f,.39f);
  axle(iron,O,Y,.12f,.325f,.305f,.323f);
  axle(steel,O,Y,.169f,.207f,.334f,.329f);
  axle(brushed,O,Y,.262f,.289f,.336f);
  if(nearby)for(int j=0;j<20;j++){
    m.X=mYaw(j*TAU/20);
    clip(graphite,{.317f,.234f,0},{.016f,.026f,.036f},.004f);
  }
  m.X={};
  plate(ink,{.335f,0,0},-Z,Y,{{-.264f,.143f},{.264f,.143f},{.22f,-.067f},{.112f,-.185f},{-.112f,-.185f},{-.22f,-.067f}},.153f,.029f);
  for(float s:{-1.f,1.f}){
    vec3 side=Z*s;
    for(int k=0;k<2;k++){
      vec3 a{-.15f,.01f,s*(.265f+.052f*k)};
      cable(k?hose:brass,{a,a-X*.25f-Y*.063f,a-X*.382f+Y*.037f,a-X*.36f+Y*.216f,a-X*.12f+Y*.324f},.025f);
    }
    bolt({.337f,.066f,.175f*s},X,.022f);
  }
  clip(steel,{.34f,.084f,0},{.009f,.019f,.084f},.005f);
  clip(cold,{.351f,.09f,0},{.003f,.006f,.069f},0);
}
void Foundry::body(){
  // Longitudinal keel and the overlapping ceramic rain shield.
  fair(ink,{{-.59f,.732f,.24f,.27f},{-.53f,.703f,.377f,.442f},{-.27f,.685f,.423f,.488f},
     {.17f,.714f,.442f,.502f},{.379f,.765f,.349f,.465f},{.497f,.818f,.198f,.315f}},.51f);
  fair(navy,{{-.47f,.92f,.236f,.477f},{-.319f,.93f,.281f,.552f},{.092f,.91f,.27f,.571f},
    {.337f,.88f,.232f,.492f},{.515f,.815f,.155f,.343f},{.536f,.81f,.128f,.298f}},.46f);
  axle(steel,O,Y,1.121f,1.235f,.225f,.234f);
  axle(hose,O,Y,1.215f,1.314f,.217f);
  // Splayed chest plates give the optical block an undercut.
  for(float s:{-1.f,1.f}){
    vec3 outward=Z*s;
    vec3 h=norm(X*.409f-Z*s)*s, n=cross(h,Y);
    vec3 sternum{.542f,.796f,.362f*s};
    plate(frost,sternum,h,Y,{{-.222f,.142f},{.219f,.142f},{.192f,-.121f},{.078f,-.233f},{-.155f,-.18f}},.123f,.019f);
    plate(ceramic,sternum+n*.023f,h,Y,{{-.221f,.148f},{.226f,.148f},{.183f,-.113f},{.053f,-.205f},{-.137f,-.16f}},.034f,.019f);
    slot(sternum+n*.025f+Y*.046f,h,Y,6,.044f,.017f,.045f);
    if(nearby){
      slot(sternum+n*.026f-Y*.033f,h,Y,5,.048f,.018f,.015f);
      for(float x:{-.094f,.101f})bolt(sternum+n*.024f+h*x-Y*.099f,n,.012f);
      vec3 brow=sternum+Y*.213f-X*.084f;
      plate(steel,brow,h,Y,{{-.193f,-.062f},{.192f,-.062f},{.126f,.068f},{-.106f,.104f}},.139f,.016f);
      plate(navy,brow+n*.019f,h,Y,{{-.185f,-.057f},{.184f,-.057f},{.118f,.063f},{-.081f,.094f}},.043f,.015f);
      plate(strobe,brow+n*.021f,h,Y,{{-.097f,-.008f},{.097f,-.008f},{.084f,.018f},{-.117f,.018f}},.004f,.003f);
    }
    vec3 l{.167f,.956f,s*.713f};
    // Arm trunnions, exposed cables and recoil supports under a ceramic spaulder.
    if(s>0)joint({-.016f,.805f,0},.17f,.769f);
    rod(iron,l-X*.2f,l-X*.229f+outward*.275f-Y*.451f,.133f,.141f);
    rod(brushed,l,l-X*.055f+outward*.224f-Y*.412f,.068f,.047f);
    if(nearby){
      vec3 yoke{.187f,.802f,s*.892f};
      vec3 tilt=norm(Y-outward*.476f);
      plate(iron,yoke,-Z,tilt,{{-.116f,.129f},{.116f,.129f},{.083f,-.144f},{-.089f,-.133f}},.138f,.019f);
      for(int j=0;j<4;j++)clip(steel,yoke+tilt*(.075f-.046f*j),{.012f,.012f,.073f},.005f);
      for(float z:{-.122f,.122f}){
        vec3 a=l+Z*z,b=l-X*.055f+outward*.224f-Y*.412f+Z*z;
        rod(brushed,a,b,.027f);
        rod(ink,a,lerpM(a,b,.475f),.041f);
        rod(brass,lerpM(a,b,.395f),lerpM(a,b,.457f),.044f);
      }
    }
    rod(steel,l-X*.18f,l+outward*.222f-Y*.387f,.064f,.085f);
    plate(navy,{0,1.078f,s*.938f},X*s,Y,
      {{-.414f,-.105f},{-.40f,.091f},{-.256f,.195f},{.193f,.222f},{.41f,.112f},{.39f,-.037f},{.21f,-.151f},{-.24f,-.162f}},.225f,.038f);
    fair(ceramic,{{-.476f,1.121f,.094f,.20f,.789f*s},{-.308f,1.154f,.137f,.282f,.832f*s},
      {.139f,1.16f,.178f,.296f,.827f*s},{.326f,1.127f,.159f,.285f,.801f*s},
      {.481f,1.049f,.112f,.171f,.75f*s}},.49f);
    // Stencilled end cap, eyebrow and recessed cold matrix arrays.
    vec3 emblem{-.041f,1.15f,s*1.135f};
    plate(blue,emblem,X*s,Y,{{-.25f,.095f},{.22f,.095f},{.266f,-.028f},{.195f,-.091f},{-.233f,-.091f}},.08f,.013f);
    letters(emblem+outward*.0025f,X*s,Y,.101f,ceramic);
    vec3 lamp{.485f,1.048f,s*.752f};
    plate(ink,lamp,-Z,Y,{{-.16f,.094f},{.16f,.094f},{.174f,-.052f},{.089f,-.093f},{-.154f,-.088f}},.077f,.013f);
    if(nearby){
      for(int k=0;k<3;k++){
        vec3 p=lamp+Z*((k-1)*.088f)+Y*.011f;
        axle(brushed,p,X,-.001f,.012f,.04f,.034f,12);
        axle(k==1?white:cold,p,X,.012f,.019f,.028f,.026f,12);
      }
    }else clip(white,lamp+X*.005f,{.012f,.025f,.116f});
    if(nearby){
      vec3 rear{-.481f,1.121f,.788f*s};
      plate(graphite,rear,Z,Y,{{-.158f,-.074f},{.159f,-.074f},{.165f,.062f},{-.154f,.068f}},.068f,.011f);
      slot(rear-X*.004f,Z,Y,8,.032f,.012f,.036f);
      rod(red,rear+Z*.117f-Y*.056f-X*.007f,rear-Z*.119f-Y*.056f-X*.007f,.007f);
      vec3 cheek{.308f,1.163f,s*1.068f};
      rod(blue,cheek-X*.029f+Y*.118f,cheek-X*.126f-Y*.087f,.024f);
      rod(steel,cheek-X*.001f+Y*.103f,cheek-X*.092f-Y*.092f,.013f);
    }
    vec3 pack{-.471f,.859f,s*.476f};
    fair(graphite,{{-.648f,.829f,.249f,.104f,s*.395f},{-.589f,.827f,.316f,.126f,s*.407f},
       {-.339f,.881f,.367f,.162f,s*.428f},{-.158f,.931f,.21f,.134f,s*.467f}},.48f);
    // Radio fin, joint reservoirs, quick disconnects, links and access bolts.
    if(!nearby)continue;
    rod(hose,pack+Y*.17f,pack-X*.008f+Y*.37f,.034f,.028f);
    rod(steel,pack+Y*.367f,pack-X*.032f+Y*(s<0?.823f:.681f),.012f,.006f);
    rod(iron,pack+Y*.327f,pack-X*.018f+Y*.425f,.02f,.017f);
    slot({-.65f,.899f,s*.397f},Y,-Z,7,.046f,.015f,.075f);
    for(int k=0;k<2;k++){
      vec3 p{-.408f,.801f,s*(.46f+.089f*k)};
      cable(k?brass:hose,{p,p-X*.19f-Y*.193f,p-X*.07f-Y*.416f,p+X*.25f-Y*.458f,p+X*.411f-Y*.242f},.03f);
    }
    for(float t:{-1.f,1.f}){
      bolt(emblem+outward*.004f+X*(t*.196f),outward,.014f);
      bolt(lamp+Z*(t*.13f)-Y*.051f,X,.009f);
    }
    for(int i=0;i<5;i++){
      vec3 p{.38f,.345f+.036f*i,s*.159f};
      clip(steel,p,{.021f,.013f,.10f},.006f);
    }
  }
  m.X=mTrans({.661f,.755f,0})*mQuat(qaxis(Z,-.123f));
  plate(ink,O,-Z,Y,{{-.202f,.252f},{.202f,.252f},{.188f,-.018f},{.091f,-.263f},{-.091f,-.263f},{-.188f,-.018f}},.14f,.024f);
  shield({.002f,.056f,0},-Z,Y,.278f);
  letters({.003f,-.148f,0},-Z,Y,.050f,ceramic);
  m.X={};
  // Armoured battery. The orange ribs are the back heat sink.
  plate(iron,{-.643f,.808f,0},Z,Y,{{-.274f,.316f},{.274f,.316f},{.248f,-.34f},{-.248f,-.34f}},.152f,.032f);
  plate(hose,{-.684f,.802f,0},Z,Y,{{-.183f,.237f},{.183f,.237f},{.167f,-.251f},{-.167f,-.251f}},.054f,.014f);
  for(int j=0;j<(nearby?8:4);j++){
    float y=(nearby?.603f+j*.056f:.643f+j*.098f);
    clip(j%3==0?hot:brass,{-.689f,y,0},{.006f,.012f,.137f},.003f);
    if(nearby)clip(steel,{-.702f,y+.023f,0},{.017f,.008f,.173f},.005f);
  }
  for(float s:{-1.f,1.f}){
    rod(brushed,{-.67f,.534f,s*.231f},{-.67f,1.067f,s*.231f},.024f);
    for(float y:{.534f,1.067f})rod(iron,{-.62f,y,s*.231f},{-.683f,y,s*.231f},.041f);
  }
}
void Foundry::visor(){
  fair(iron,{{-.279f,.01f,.114f,.172f},{-.179f,.022f,.183f,.235f},{.095f,.014f,.203f,.253f},
     {.248f,-.034f,.129f,.217f},{.317f,-.063f,.083f,.136f}},.50f);
  fair(glass,{{.131f,.011f,.105f,.244f},{.226f,-.01f,.114f,.266f},
     {.309f,-.022f,.094f,.23f},{.354f,-.021f,.071f,.171f}},.54f);
  fair(navy,{{-.284f,.121f,.071f,.169f},{-.198f,.156f,.094f,.217f},
    {.065f,.171f,.127f,.272f},{.249f,.139f,.099f,.278f},{.372f,.085f,.029f,.177f}},.56f);
  // Three-piece forehead with a raised navigation ridge and a lower
  // armoured jaw. The aperture and rangefinders rotate with the eye.
  plate(steel,{.35f,.131f,0},-Z,Y,{{-.176f,-.042f},{.182f,-.042f},{.114f,.085f},{-.118f,.085f}},.108f,.016f);
  plate(ink,{.364f,.131f,0},-Z,Y,{{-.165f,-.036f},{.171f,-.036f},{.097f,.076f},{-.106f,.076f}},.041f,.012f);
  slot({.367f,.15f,0},-Z,Y,5,.032f,.012f,.022f);
  clip(brushed,{.012f,.292f,0},{.091f,.016f,.105f},.01f);
  clip(iron,{.012f,.31f,0},{.08f,.013f,.064f},.008f);
  axle(blue,{.02f,.317f,0},Y,-.004f,.034f,.046f,.031f);
  axle(strobe,{.02f,.317f,0},Y,.034f,.043f,.032f,.03f);
  plate(ink,{.319f,-.131f,0},-Z,Y,{{-.151f,.041f},{.151f,.041f},{.086f,-.064f},{-.086f,-.064f}},.198f,.015f);
  slot({.322f,-.133f,0},-Z,Y,4,.038f,.011f,.027f);
  joint({-.051f,.029f,0},.14f,.241f);
  clip(cold,{.354f,.002f,0},{.009f,.009f,.152f},.006f);
  for(float s:{-1.f,1.f}){
    rod(strobe,{.351f,.001f,.144f*s},{.269f,-.017f,.249f*s},.009f);
    rod(blue,{.242f,-.119f,.113f*s},{.285f,-.119f,.100f*s},.044f);
    bolt({.291f,-.118f,.1f*s},X,.015f);
    if(nearby){
      slot({-.052f,.055f,.283f*s},X*s,Y,4,.034f,.012f,.025f);
      cable(hose,{{-.113f,-.035f,s*.202f},{-.22f,-.087f,s*.182f},{-.216f,-.232f,s*.147f},{-.07f,-.32f,s*.102f}},.019f);
    }
  }
  vec3 scope{.342f,-.015f,0};
  axle(iron,scope,X,-.021f,.025f,.074f,.067f);
  axle(steel,scope,X,.025f,.036f,.062f,.054f);
  axle(violet,scope,X,.036f,.04f,.049f);
  axle(white,scope,X,.040f,.041f,.029f);
  if(full)for(int j=0;j<4;j++)axle(cold,scope+vec3{0,.008f+.013f*j,.036f-.003f*j},X,.04f,.045f,.004f,-1,6);
}


// Leg parts are rigged from proximal to distal along their local -Y axis.
// Replaceable toe plates and tread lugs keep both heels planted at idle.
void Foundry::coxa(){
  joint(O,.192f,.17f);
  fair(graphite,{{.013f,0,.127f,.166f},{.16f,.02f,.173f,.189f},{.46f,.013f,.122f,.166f},
      {.667f,.044f,.122f,.127f},{.752f,.043f,.088f,.112f}},.51f,-Y,X);
  plate(navy,{0,0,.216f},X,Y,{{-.193f,-.159f},{.101f,-.12f},{.189f,-.225f},{.156f,-.498f},
    {.079f,-.569f},{-.081f,-.54f},{-.164f,-.364f}},.108f,.025f);
  plate(frost,{0,0,.23f},X,Y,{{-.146f,-.21f},{.095f,-.174f},{.137f,-.222f},{.112f,-.307f},{-.129f,-.342f}},.043f,.015f);
  slot({0,-.415f,.218f},X,Y,5,.038f,.012f,.056f);
  plate(ink,{.206f,-.318f,0},-Z,Y,{{-.127f,.206f},{.128f,.206f},{.148f,.017f},{.084f,-.213f},{-.071f,-.213f},{-.131f,-.068f}},.119f,.023f);
  plate(navy,{.221f,-.318f,0},-Z,Y,{{-.102f,.179f},{.105f,.179f},{.119f,.011f},{.076f,-.176f},{-.066f,-.174f},{-.104f,-.014f}},.044f,.017f);
  if(nearby){
    slot({.224f,-.291f,0},Y,Z,6,.035f,.011f,.073f);
    for(float z:{-.05f,.05f})bolt({.223f,-.437f,z},X,.011f);
    cable(hose,{{.102f,-.126f,-.102f},{.196f,-.211f,-.142f},{.141f,-.43f,-.172f},{.074f,-.62f,-.112f}},.02f);
  }
  for(float z:{-.106f,.106f}){
    vec3 u{-.151f,-.115f,z},v{-.101f,-.711f,z};
    vec3 d=norm(v-u);
    rod(brushed,u,v,.033f);
    rod(navy,u,u+d*.32f,.055f,.062f);
    rod(steel,u+d*.27f,u+d*.329f,.063f,.057f);
    if(full)rod(brass,u+d*.185f,u+d*.216f,.065f);
  }
  cable(hose,{{.027f,-.176f,.15f},{-.207f,-.102f,.172f},{-.267f,-.294f,.17f},{-.244f,-.478f,.13f},{-.119f,-.649f,.076f}},.024f);
  bolt({.104f,-.236f,.232f},Z);
  bolt({-.109f,-.282f,.232f},Z);
}
void Foundry::tibia(){
  // Knee wheel, brake caliper and knuckle.
  joint(O,.212f,.209f);
  fair(ceramic,{{-.056f,.025f,.193f,.163f},{.024f,.062f,.195f,.191f},{.179f,.073f,.172f,.19f},
     {.289f,.069f,.15f,.158f},{.352f,.064f,.118f,.116f}},.52f,-Y,X);
  fair(ink,{{.188f,.006f,.143f,.136f},{.307f,0,.193f,.17f},{.549f,.011f,.159f,.15f},
     {.731f,.004f,.103f,.116f},{.813f,.001f,.088f,.091f}},.56f,-Y,X);
  plate(navy,{0,0,.176f},X,Y,{{-.107f,-.24f},{.17f,-.234f},{.174f,-.428f},{.133f,-.59f},
      {.046f,-.749f},{-.096f,-.625f},{-.151f,-.37f}},.094f,.020f);
  plate(frost,{0,0,.192f},X,Y,{{.155f,-.33f},{.144f,-.47f},{.06f,-.652f},{.023f,-.593f},{.057f,-.415f}},.039f,.014f);
  plate(blue,{0,0,.199f},X,Y,{{.127f,-.416f},{.114f,-.485f},{.058f,-.599f},{.043f,-.572f}},.019f,.007f);
  // A hard, replaceable brake shell wraps over the top of the joint.
  plate(ink,{.219f,.012f,0},-Z,Y,{{-.181f,.124f},{-.102f,.183f},{.116f,.183f},{.186f,.102f},
    {.158f,-.174f},{.046f,-.246f},{-.127f,-.189f}},.168f,.031f);
  plate(navy,{.256f,.018f,0},-Z,Y,{{-.167f,.109f},{-.101f,.154f},{.098f,.154f},{.168f,.099f},
    {.14f,-.141f},{.043f,-.201f},{-.118f,-.164f}},.073f,.018f);
  clip(blue,{.256f,-.038f,0},{.014f,.039f,.131f},.008f);
  clip(steel,{.266f,-.012f,0},{.008f,.009f,.131f},.005f);
  if(nearby){
    slot({.258f,.089f,0},-Z,Y,7,.034f,.012f,.031f);
    for(float z:{-.099f,.099f})bolt({.258f,.028f,z},X,.012f);
    shield({.26f,-.101f,0},-Z,Y,.092f);
  }
  // Mid-shin protected flex boot.
  vec3 c{.208f,-.417f,0};
  m.X=mTrans(c)*mQuat(qaxis(Z,-.123f));
  plate(graphite,O,-Z,Y,{{-.161f,.169f},{.161f,.169f},{.121f,-.144f},{0,-.255f},{-.121f,-.144f}},.068f,.012f);
  if(nearby)for(int j=0;j<5;j++)clip(steel,{.008f,.101f-j*.046f,0},{.013f,.011f,.111f-j*.006f},.005f);
  clip(strobe,{.015f,-.132f,0},{.009f,.009f,.066f},.004f);
  m.X={};
  if(!nearby)return;
  cable(hose,{{-.091f,-.145f,.077f},{-.206f,-.239f,.144f},{-.208f,-.437f,.157f},{-.133f,-.568f,.092f}},.018f);
  for(int j=0;j<7;j++){
    float y=-.255f-.051f*j;
    clip(steel,{-.061f,y,.182f},{.036f,.009f,.012f},.005f);
  }
  // Protected valve assembly and redundant return lines behind the shin.
  for(float z:{-.071f,.071f}){
    vec3 start{-.133f,-.181f,z},end{-.138f,-.794f,z};
    rod(brushed,start,end,.031f);
    rod(ink,start,start-Y*.331f,.054f);
    for(float h:{.04f,.092f,.279f,.338f})rod(h<.2f?brass:steel,start-Y*h,start-Y*(h+.018f),.055f);
  }
  bolt({.129f,-.269f,.177f},Z);
  bolt({.024f,-.654f,.177f},Z);
}
void Foundry::shoe(){
  joint({0,.221f,0},.128f,.131f);
  fair(iron,{{-.351f,.065f,.052f,.114f},{-.306f,.112f,.106f,.173f},{-.165f,.142f,.123f,.185f},
    {.069f,.142f,.129f,.19f},{.218f,.097f,.074f,.203f},{.392f,.068f,.050f,.173f}},.47f);
  for(float s:{-1.f,1.f}){
    float z=s*.116f;
    fair(navy,{{.032f,.143f,.096f,.062f,z*.51f},{.134f,.142f,.098f,.088f,z*.82f},
      {.264f,.099f,.086f,.093f,z},{.413f,.071f,.065f,.077f,z},{.466f,.061f,.037f,.06f,z}},.46f);
    clip(steel,{.449f,.063f,z},{.027f,.037f,.065f});
    rod(brushed,{.212f,.143f,z+s*.082f},{.212f,.143f,z+s*.101f},.031f,-1,10);
    if(nearby){
      clip(rescue,{.471f,.075f,z},{.008f,.011f,.046f},.004f);
      for(int j=0;j<3;j++)
        clip(iron,{.361f-j*.034f,.151f+j*.013f,z},{.011f,.013f,.075f},.004f);
    }
    for(int i=0;i<8;i++){
      float x=-.282f+i*.095f;
      clip(hose,{x,.023f,z*.862f},{.043f,.023f,.082f},full?.009f:0);
    }
  }
  if(nearby){
    vec3 heel{-.351f,.128f,0};
    plate(steel,heel,Z,Y,{{-.132f,-.071f},{.134f,-.071f},{.126f,.064f},{-.122f,.064f}},.072f,.016f);
    slot(heel-X*.004f,Z,Y,6,.033f,.01f,.033f);
    rod(red,heel-Z*.087f+Y*.051f-X*.01f,heel+Z*.087f+Y*.051f-X*.01f,.006f);
  }
  plate(steel,{-.11f,.144f,.183f},X,Y,{{-.195f,-.068f},{-.124f,.076f},{.069f,.053f},{.142f,-.056f}},.035f,.009f);
  bolt({-.196f,.132f,.184f},Z);
}
void Foundry::arm(){
  // Swing mount and drum magazine. The complete gun elevates at this pivot.
  joint({-.071f,.018f,0},.201f,.238f);
  axle(iron,O,X,-.504f,.436f,.234f,.218f);
  axle(steel,O,X,-.539f,-.411f,.184f,.257f);
  axle(ink,O,X,-.558f,-.528f,.175f,.182f);
  axle(iron,O,X,-.566f,-.552f,.139f);
  fair(navy,{{-.461f,.088f,.128f,.183f},{-.338f,.077f,.224f,.24f},
    {.322f,.049f,.223f,.236f},{.443f,.059f,.213f,.221f},{.538f,.015f,.186f,.203f}},.52f);
  // Armoured water jacket, with crown rails and ceramic forward sleeve.
  axle(graphite,O,X,.414f,.658f,.239f,.216f);
  axle(brushed,O,X,.537f,.591f,.233f,.24f);
  axle(steel,O,X,.658f,.696f,.218f,.20f);
  axle(hose,O,X,.697f,.709f,.19f);
  plate(ceramic,{0,0,.261f},X,Y,{{-.346f,.163f},{-.26f,.257f},{.285f,.242f},{.455f,.126f},
    {.447f,-.058f},{.329f,-.111f},{.064f,-.107f},{-.159f,-.036f},{-.323f,.026f}},.111f,.023f);
  plate(blue,{0,0,.267f},X,Y,{{-.286f,.16f},{.264f,.16f},{.39f,.104f},{.341f,.054f},{-.263f,.061f}},.023f,.008f);
  plate(ink,{0,0,.274f},X,Y,{{-.26f,.047f},{.056f,.032f},{.155f,-.053f},{.065f,-.06f}},.021f,.005f);
  slot({.270f,-.019f,.264f},X,Y,5,.036f,.012f,.044f);
  for(float z:{-.205f,.205f}){
    rod(steel,{-.38f,-.131f,z},{.353f,-.137f,z},.038f);
    rod(ink,{-.39f,-.131f,z},{-.046f,-.131f,z},.063f,.055f);
    rod(brass,{-.056f,-.131f,z},{-.019f,-.131f,z},.059f);
  }
  vec3 drum{-.229f,-.228f,.023f};
  axle(ink,drum,Z,-.227f,.227f,.211f);
  pivot(drum+Z*.22f,Z,.211f);
  if(!nearby)return;
  for(int j=0;j<6;j++){
    float t=.69f+j*.269f;
    vec3 p=drum+vec3{.191f*cosf(t),-.191f*sinf(t),0};
    axle(brass,p,Z,-.135f,.135f,.032f,-1,8);
  }
  for(int j=0;j<6;j++){
    for(float s:{-1.f,1.f}){
      vec3 p{.191f-j*.077f,.241f,s*.154f};
      clip(steel,p,{.021f,.042f,.048f},.008f);
    }
  }
  // Optic, receiver harness and ejection chute.
  vec3 sight{.288f,.259f,.09f};
  axle(iron,sight,X,-.139f,.176f,.043f,.062f);
  axle(brushed,sight,X,.173f,.18f,.048f);
  axle(red,sight,X,.181f,.185f,.037f);
  clip(iron,{.126f,-.133f,.225f},{.119f,.042f,.06f},.012f);
  clip(hose,{.126f,-.133f,.289f},{.097f,.026f,.009f},.005f);
  for(int i=0;i<2;i++){
    float z=-.116f+i*.071f;
    cable(i?brass:hose,{{-.283f,.164f,z},{-.542f,.172f,z},{-.661f,.109f,z},{-.689f,-.139f,z},{-.527f,-.344f,z},{-.334f,-.322f,z}},.021f);
  }
  for(float x:{-.235f,.25f})bolt({x,.199f,.263f},Z);
}
void Foundry::gatling(){
  // Six individual rifled liners. Large gaps and three pierced support
  // collars keep the rotary motion readable even on the silhouette.
  axle(graphite,O,X,.613f,1.677f,.061f,.05f);
  for(float x:{.73f,1.109f,1.481f,1.589f}){
    axle(x<1.4f?iron:steel,O,X,x,x+.045f,.189f,.187f);
    if(nearby)axle(x<1.4f?steel:ink,O,X,x+.013f,x+.026f,.193f);
  }
  for(int j=0;j<6;j++){
    float t=TAU*j/6;
    vec3 u{0,cosf(t),sinf(t)},c=u*.119f;
    axle(steel,c,X,.673f,1.707f,.041f,.038f,full?16:9);
    axle(iron,c,X,1.631f,1.725f,.053f,.049f,full?16:9);
    axle(brushed,c,X,1.714f,1.733f,.05f,.046f,full?16:9);
    axle(hose,c,X,1.733f,1.735f,.034f,-1,full?14:8);
    if(!nearby)continue;
    for(float x:{.783f,.866f,1.229f,1.293f,1.351f})
      axle(x<1.f?brass:iron,c,X,x,x+.026f,.046f,.044f,10);
    vec3 v{0,cosf(t+PI/6),sinf(t+PI/6)};
    bolt(v*.156f+X*1.635f,X,.013f);
    for(float x:{.803f,1.191f,1.512f})
      axle(iron,v*.074f,X,x-.046f,x+.117f,.011f,-1,6);
    if(full)for(float x:{1.652f,1.676f,1.704f})rod(hose,c+X*x+u*.049f,c+X*x+u*.054f,.008f,-1,6);
  }
}


// Two families of shrouded propulsors. A continuous flared intake lip and
// matched guide vanes below the impeller keep the duct hollow. All blade
// roots turn around the hub rather than revolving the complete nacelle.
void Foundry::duct(bool big){
  mat4 base=m.X;
  float r=big?1.524f:.249f;
  m.X=base*mScale(r);
  lathe(ink,O,Y,{{.859f,.166f},{.83f,.114f},{.824f,-.099f},{.848f,-.202f},
                   {.92f,-.202f},{.957f,-.149f},{1,.037f},{1,.102f},
                   {.967f,.177f},{.93f,.199f},{.884f,.196f},{.859f,.166f}});
  lathe(steel,O,Y,{{.833f,.121f},{.817f,.077f},{.817f,-.103f},{.841f,-.193f}});
  lathe(brushed,O,Y,{{.99f,.102f},{.972f,.182f},{.936f,.204f},{.878f,.201f},{.847f,.165f}});
  lathe(blue,O,Y,{{.973f,-.084f},{.997f,.034f},{1.002f,.084f},{.984f,.107f}});
  lathe(cold,O,Y,{{.847f,-.235f},{.911f,-.239f},{.927f,-.227f}});
  lathe(iron,O,Y,{{.84f,-.185f},{.836f,-.211f},{.87f,-.233f},{.927f,-.227f},{.941f,-.184f}});
  axle(iron,O,Y,-.233f,.113f,.124f,.172f);
  axle(steel,O,Y,-.267f,-.198f,.088f,.131f);
  axle(blue,O,Y,-.28f,-.261f,.083f);
  axle(cold,O,Y,-.284f,-.28f,.041f);
  int vanes=big?9:5;
  mat4 local=m.X;
  if(nearby)for(int j=0;j<vanes;j++){
    m.X=local*mYaw(j*TAU/vanes);
    plate(graphite,{0,-.183f,0},X,Z,{{.066f,-.05f},{.81f,-.136f},{.844f,-.056f},{.115f,.042f}},.034f,.009f);
    if(full)rod(brushed,{.148f,-.181f,.02f},{.811f,-.181f,-.076f},.008f);
  }
  for(int j=0;j<(big?8:4);j++){
    m.X=local*mYaw(j*TAU/(big?8:4));
    // Arc segments are separated at bolted joints rather than a solid ring.
    auto stripe=[&](Finish f,float radius,float height,float rise,float begin,float end,float dr){
      int n=full?16:nearby?12:6;
      auto p=[&](float t,int k){return yawDir(t)*(radius+dr*k)+Y*(height+rise*k);};
      m.st=f;
      for(int k=0;k<n;k++){
        float a=lerpM(begin,end,float(k)/n),b=lerpM(begin,end,float(k+1)/n);
        m.quad(p(a,0),p(a,1),p(b,1),p(b,0));
      }
    };
    float zone=big?.378f:.72f;
    stripe((big&&j%4==0)?navy:ceramic,.985f,-.117f,.199f,-zone,zone,.049f);
    stripe((big&&j%4==0)?ink:frost,.945f,-.188f,.071f,-zone,zone,.04f);
    stripe((big&&j%4==0)?blue:ceramic,1.034f,.082f,.112f,-zone,zone,-.065f);
    stripe((j&1)?cold:strobe,.937f,-.224f,.021f,-.208f,.208f,.014f);
    if(!nearby)continue;
    stripe((j&1)?ink:blue,1.011f,-.064f,.049f,-zone,zone,.013f);
    for(float a:{-zone*.80f,zone*.80f}){
      vec3 u=yawDir(a);
      rod(brushed,u*.993f+Y*.11f,u*1.014f+Y*.11f,.014f,-1,7);
    }
    if(full && big){
      for(int k=0;k<7;k++){
        float a=-.114f+.033f*k;
        stripe(iron,1.026f,-.014f,.069f,a,a+.019f,.017f);
      }
    }
  }
  m.X=base;
}
void Foundry::fan(bool big,bool reverse){
  m.X=mScale(big?1.524f:.249f);
  int blades=big?14:7;
  mat4 base=m.X;
  float s=reverse?-1.f:1.f;
  for(int i=0;i<blades;i++){
    m.X=base*mYaw(i*TAU/blades)*mQuat(qaxis(X,.172f*s));
    // A broad root curves into a narrow swept tip with a contrasting leading edge.
    plate(big?graphite:steel,Y*.039f,Z,X,{{-.048f*s,.066f},{-.109f*s,.475f},
      {-.155f*s,.752f},{-.143f*s,.801f},{-.054f*s,.807f},{.059f*s,.529f},{.069f*s,.128f}},.069f,.013f);
    if(nearby)plate(i%3==0?rescue:brushed,Y*.044f,Z,X,{{-.138f*s,.748f},{-.118f*s,.78f},{-.06f*s,.78f},{-.037f*s,.748f}},.004f,.001f);
  }
  m.X=base;
  axle(steel,O,Y,.028f,.19f,.203f,.177f);
  axle(ink,O,Y,.168f,.286f,.186f,.095f);
  axle(brushed,O,Y,.285f,.317f,.095f,.053f);
  if(nearby)for(int i=0;i<6;i++)bolt(yawDir(i*TAU/6)*.141f+Y*.214f,Y,.014f);
  m.X={};
}
void Foundry::gimbal(bool big){
  m.X=mScale(big?.316f:.123f);
  ball(graphite,O,{.924f,.947f,.965f});
  axle(navy,O,X,.216f,.676f,.94f,.845f);
  axle(steel,O,X,.625f,.838f,.855f,.713f);
  axle(ink,O,X,.839f,.939f,.711f,.635f);
  axle(glass,O,X,.934f,.98f,.619f);
  lathe(cold,O,X,{{.507f,.979f},{.556f,1.015f},{.612f,1.015f},{.626f,.976f}});
  axle(violet,O,X,.984f,1.013f,.424f,.385f);
  axle(big?white:cold,O,X,1.013f,1.021f,.34f,.313f);
  if(nearby){
    for(int i=0;i<8;i++){
      float t=i*TAU/8;
      vec3 p{.976f,.457f*cosf(t),.457f*sinf(t)};
      axle(steel,p,X,0,.03f,.056f,.048f,9);
      axle((i==2||i==6)?strobe:white,p,X,.03f,.051f,.033f,.03f,8);
    }
    for(float z:{-1.f,1.f})pivot({0,0,z*.91f},Z*z,.379f);
  }
  m.X={};
}
void Foundry::watcher(){
  fair(iron,{{-.55f,.015f,.063f,.077f},{-.471f,.01f,.116f,.145f},{-.221f,-.022f,.134f,.173f},
      {.139f,-.029f,.141f,.177f},{.332f,-.006f,.111f,.153f},{.459f,.008f,.063f,.127f}},.54f);
  fair(navy,{{-.562f,.078f,.031f,.094f},{-.376f,.099f,.101f,.191f},{-.086f,.095f,.125f,.216f},
     {.239f,.081f,.132f,.194f},{.478f,.041f,.097f,.147f},{.531f,.054f,.041f,.108f}},.59f);
  fair(ceramic,{{-.368f,.172f,.019f,.121f},{-.166f,.185f,.062f,.172f},{.031f,.183f,.078f,.181f},
      {.268f,.163f,.055f,.138f},{.431f,.129f,.015f,.084f}},.58f);
  vec3 bow{.53f,.051f,0};
  clip(glass,bow,{.01f,.034f,.098f},.008f);
  // Isolated telemetry fins and a weatherproof front rangefinder pair.
  if(nearby){
    for(int k=0;k<4;k++){
      float x=-.32f-.034f*k;
      clip(steel,{x,.207f-.012f*k,0},{.011f,.023f,.097f},.005f);
    }
    vec3 chin{.466f,-.062f,0};
    plate(frost,chin,-Z,Y,{{-.113f,.054f},{.119f,.054f},{.074f,-.052f},{-.077f,-.052f}},.074f,.011f);
    slot(chin+X*.002f,-Z,Y,5,.029f,.01f,.031f);
    plate(iron,{.459f,.134f,0},-Z,Y,{{-.108f,-.024f},{.102f,-.023f},{.091f,.016f},{-.086f,.021f}},.087f,.006f);
    for(float side:{-1.f,1.f}){
      vec3 p{.166f,.224f,.096f*side};
      rod(blue,p-X*.105f+Y*.018f,p+X*.169f-Y*.037f,.017f);
      rod(brushed,p-X*.159f+Z*(.032f*side),p+X*.148f-Y*.052f+Z*(.036f*side),.011f);
      p={.468f,.058f,.132f*side};
      axle(iron,p,X,-.072f,.033f,.039f,.034f,12);
      axle(steel,p,X,.033f,.048f,.031f,.029f,12);
      axle(glass,p,X,.048f,.054f,.022f,.019f,12);
      axle(white,p,X,.054f,.058f,.012f,-1,10);
    }
  }
  for(float s:{-1.f,1.f}){
    vec3 n=Z*s;
    rod(strobe,bow+X*.014f+n*.019f,bow+X*.014f+n*.077f,.011f);
    for(int k=0;k<2;k++){
      auto d=watchMotor(s,k);float t=k?-1.f:1.f;
      vec3 socket{t*.151f,.049f,s*.129f},outer=d-vec3{t*.067f,.018f,s*.187f};
      rod(graphite,socket,outer,.079f,.058f);
      if(nearby){
        vec3 axis=norm(outer-socket);
        float L=len(outer-socket);
        axle(frost,socket,axis,.037f,L*.49f,.081f,.078f,12);
        axle(steel,socket,axis,L*.48f,L*.54f,.084f,.082f,12);
        axle(blue,socket,axis,L*.54f,L*.83f,.074f,.066f,12);
        axle(brass,socket,axis,L*.776f,L*.86f,.07f,.069f,12);
        bolt(outer+Y*.042f+axis*.029f,Y,.01f);
      }
      rod(brushed,socket+X*.072f,outer+X*.067f,.023f,.017f);
      rod(blue,socket-X*.058f-Y*.015f,outer-X*.044f-Y*.012f,.026f,.024f);
      if(nearby)cable(hose,{socket-Y*.05f,socket+n*.088f-Y*.102f,outer-n*.041f-Y*.103f,outer-Y*.044f},.016f);
      m.X=mTrans(d);duct(false);m.X={};
      bolt(outer+Y*.06f,Y,.012f);
    }
    vec3 face{.023f,.066f,.219f*s};
    plate(blue,face,X*s,Y,{{-.207f,-.053f},{-.186f,.095f},{.148f,.096f},{.179f,-.057f},{0,-.085f}},.062f,.017f);
    letters(face+n*.002f,X*s,Y,.072f,ceramic);
    rod(graphite,{.319f,-.04f,s*.143f},{.346f,-.17f,s*.139f},.026f,.028f);
    rod(brushed,{.346f,-.17f,s*.139f},{.346f,-.17f,s*.107f},.042f);
    if(!nearby)continue;
    slot({-.043f,-.087f,.168f*s},X*s,Y,6,.037f,.012f,.033f);
    // Shock skids, side echo transducers and a pair of fluted aerials.
    cable(steel,{{.13f,-.09f,s*.142f},{.178f,-.202f,s*.228f},{.186f,-.327f,s*.255f},{-.231f,-.327f,s*.255f},
         {-.293f,-.296f,s*.231f},{-.264f,-.139f,s*.197f},{-.217f,-.087f,s*.147f}},.014f);
    rod(hose,{.143f,-.327f,s*.255f},{-.182f,-.327f,s*.255f},.022f);
    vec3 tip{-.513f,.369f+s*.033f,s*.176f};
    rod(steel,{-.398f,.161f,s*.108f},tip,.009f,.006f);
    rod(hose,tip,tip+vec3{-.02f,.04f,0},.011f,.01f);
    axle(steel,{-.332f,.159f,s*.083f},Y,0,.061f,.029f,.021f);
    axle(red,{-.332f,.219f,s*.083f},Y,0,.01f,.023f,.017f);
  }
  if(nearby){
    for(float s:{-1.f,1.f}){
      vec3 p{-.209f,-.116f,s*.127f};
      rod(brushed,p,p-X*.215f,.038f,.025f);
      rod(ink,p-X*.097f,p-X*.179f,.048f,.038f);
      rod(red,p-X*.175f,p-X*.193f,.036f);
      rod(steel,{.152f,-.249f,.235f*s},{-.213f,-.249f,.235f*s},.011f);
      for(float x:{-.211f,.156f})rod(steel,{x,-.249f,.235f*s},{x,-.327f,.255f*s},.012f);
    }
    shield({0,.263f,0},Z,X,.214f);
    slot({-.557f,.032f,0},Z,Y,6,.029f,.01f,.039f);
    clip(red,{-.567f,.072f,0},{.008f,.007f,.071f},.004f);
    clip(ink,{-.054f,-.158f,0},{.18f,.034f,.121f},.014f);
    letters({-.052f,-.194f,0},-Z,X,.075f,frost);
  }
}


// Pennant / VT-8. Four counter-rotating lift wells sit above the insertion
// rails. The centre fuselage is deliberately hollow from sill to sill.
void Foundry::vtol(){
  fair(navy,{{-5.3f,.37f,.20f,.475f},{-5.07f,.38f,.46f,.762f},{-4.19f,.301f,.641f,.91f},
    {-3.025f,.174f,.883f,1.173f},{-2.13f,.069f,1.163f,1.357f},{-1.446f,.059f,1.229f,1.399f},
    {-1.311f,.061f,1.176f,1.333f}},.49f);
  fair(navy,{{1.311f,.052f,1.14f,1.333f},{1.476f,.071f,1.225f,1.401f},{2.094f,.063f,1.171f,1.373f},
     {3.171f,-.062f,1.013f,1.194f},{4.156f,-.197f,.757f,.943f},{4.911f,-.297f,.478f,.664f},
     {5.224f,-.336f,.287f,.478f},{5.293f,-.349f,.163f,.369f}},.62f);
  // Composite belly, isolated centre cabin and dorsal mechanical spine.
  fair(ink,{{-3.27f,-.6f,.107f,.73f},{-2.129f,-.947f,.251f,1.059f},{-1.29f,-1.051f,.244f,1.347f},
    {1.356f,-1.051f,.244f,1.347f},{2.227f,-.98f,.214f,1.211f},{3.015f,-.90f,.142f,.832f}},.46f);
  fair(ink,{{-3.077f,1.022f,.163f,.91f},{-2.281f,1.149f,.202f,1.277f},{-1.54f,1.157f,.242f,1.324f},
    {1.546f,1.157f,.242f,1.324f},{2.251f,1.077f,.237f,1.227f},{2.588f,1.019f,.147f,.904f}},.49f);
  fair(frost,{{-3.42f,1.11f,.08f,.48f},{-2.84f,1.291f,.196f,.616f},{-1.03f,1.418f,.24f,.627f},
    {.815f,1.41f,.234f,.586f},{1.83f,1.343f,.178f,.53f},{2.83f,1.117f,.084f,.409f}},.61f);
  // Cantilevered canopy. The offset split mullions and window lips follow
  // the change in angle down the nose to the chin sensor.
  fair(glass,{{2.231f,.636f,.492f,1.123f},{2.552f,.569f,.604f,1.316f},
    {3.179f,.457f,.602f,1.263f},{3.824f,.334f,.517f,1.167f},{4.477f,.139f,.378f,.954f},
    {4.981f,-.065f,.22f,.706f},{5.087f,-.142f,.132f,.512f}},.706f);
  fair(ink,{{1.931f,1.073f,.144f,.952f},{2.311f,1.123f,.113f,1.122f},
    {2.931f,1.045f,.105f,1.032f},{3.458f,.968f,.063f,.755f}},.62f);
  fair(ink,{{3.382f,-.491f,.314f,1.091f},{3.648f,-.431f,.356f,1.141f},{4.221f,-.394f,.312f,1.029f},
     {4.757f,-.421f,.286f,.864f},{5.167f,-.383f,.242f,.632f},{5.379f,-.349f,.169f,.463f}},.568f);
  fair(frost,{{4.236f,-.258f,.068f,.919f},{4.402f,-.259f,.09f,.993f},
     {4.893f,-.278f,.094f,.835f},{5.216f,-.282f,.093f,.658f},{5.386f,-.281f,.079f,.456f}},.421f);
  cable(ink,{{2.969f,1.132f,0},{3.175f,1.091f,0},{3.829f,.889f,0},{4.475f,.55f,0},{4.971f,.185f,0},{5.103f,-.01f,0},{5.145f,-.193f,0}},.051f);
  clip(ink,{5.343f,-.349f,0},{.071f,.081f,.31f},.036f);
  // Central sensors, retractable landing pad and the ventral light yoke.
  rod(iron,{3.274f,-.72f,0},liftEye,.233f,.207f);
  rod(steel,liftEye-Z*.357f,liftEye+Z*.357f,.113f);
  letters({-.047f,-1.306f,0},X,Z,.575f,ceramic);
  // Radar skin secured on the dorsal hatch. Underneath, two offset
  // thermal packs keep the deck equipment clear of either search beam.
  clip(graphite,{-.38f,1.622f,0},{.885f,.065f,.481f},.057f);
  clip(navy,{-.38f,1.692f,0},{.838f,.021f,.428f},.016f);
  shield({-.355f,1.718f,0},Z,X,.798f);
  if(nearby){
    for(float x:{-1.955f,1.005f}){
      vec3 a{x,1.604f,0};
      clip(steel,a,{.395f,.057f,.396f},.029f);
      slot(a+Y*.061f,X,-Z,9,.074f,.029f,.334f);
    }
    for(float s:{-1.f,1.f}){
      vec3 a{-1.784f,-1.262f,s*.609f};
      clip(iron,a,{.504f,.079f,.389f},.041f);
      slot(a-Y*.082f,X,Z,8,.112f,.035f,.289f);
      clip(strobe,a-Y*.08f+Z*(s*.339f),{.302f,.025f,.021f},.011f);
      a={1.657f,-1.267f,s*.06f};
      if(s>0)clip(graphite,a,{.418f,.074f,.564f},.028f);
      if(s>0)slot(a-Y*.08f,X,Z,7,.096f,.028f,.475f);
    }
    vec3 belly{-3.402f,-.642f,0};
    m.X=mTrans(belly)*mQuat(qaxis(Z,-.292f));
    plate(iron,-Y*.034f,X,Z,{{-.81f,-.416f},{.858f,-.506f},{.82f,.551f},{-.819f,.414f}},.37f,.061f);
    slot(-Y*.045f,X,Z,13,.113f,.045f,.385f);
    for(float z:{-.462f,.462f})rod(brushed,{-.58f,-.058f,.846f*z},{.704f,-.073f,z},.03f);
    m.X={};
  }
  for(float s:{-1.f,1.f}){
    vec3 n=Z*s;
    // Tail fins with an inlaid two-tone flight flash and a recessed rudder.
    vec3 root{-4.238f,.6f,.79f*s},slope=norm(Y+n*.229f);
    vec3 out=norm(cross(X*s,slope));root+=out*.113f;
    plate(navy,root,X*s,slope,{{-1.031f*s,-.179f},{-1.177f*s,1.267f},{-.98f*s,1.36f},
      {-.492f*s,1.284f},{.762f*s,.071f},{.83f*s,-.212f}},.213f,.052f);
    plate(frost,root+out*.019f,X*s,slope,{{-1.121f*s,1.176f},{-.527f*s,1.17f},
      {-.155f*s,.82f},{-1.073f*s,.839f}},.041f,.017f);
    plate(blue,root+out*.027f,X*s,slope,{{-1.034f*s,.807f},{-.103f*s,.785f},
      {.016f*s,.662f},{-1.048f*s,.694f}},.052f,.012f);
    shield(root+out*.009f+slope*.359f-X*.443f,X*s,slope,.462f);
    rod(strobe,root+slope*1.374f-X*.929f-out*.068f,root+slope*1.345f-X*.627f-out*.068f,.028f);
    // Outer wing spars stop before the mouths of the fans.
    for(int k=0;k<2;k++){
      vec3 center=liftMotor(s,k);float t=k?-1.f:1.f;
      vec3 a{center.x-.33f*t,1.174f,s*.806f};
      vec3 b=center-n*1.468f+Y*.138f;
      if(k)a.y+=.16f;
      vec3 u=norm(b-a),w=norm(cross(X,u));
      vec3 normal=w*s;
      float length=len(b-a);
      vec3 p=a+normal*.118f;
      plate(navy,p,X*s,u,{{-1.037f*s,-.179f},{.963f*s,-.121f},{.668f*s,length},{-.297f*s,length+.072f}},.278f,.049f);
      plate(ceramic,p+normal*.04f,X*s,u,{{-.587f*s,.08f},{.917f*s,.09f},
         {.624f*s,length-.048f},{-.204f*s,length-.052f}},.072f,.032f);
      rod(iron,b-X*.451f,b+X*.435f,.134f);
      rod(steel,b-X*.33f,b+X*.314f,.153f);
      for(float x:{-.24f,.24f})rod(brushed,a+X*x-Y*.191f,b+X*x-Y*.156f,.063f);
      vec3 rail=center+n*1.489f;
      rod(iron,rail-X*.252f,rail+X*.252f,.081f);
      rod(k?red:strobe,rail-X*.186f+n*.054f,rail+X*.171f+n*.054f,.052f);
      if(nearby){
        // Tubular aft bleed lines turn down under the nacelle.
        for(int i=0;i<2;i++){
          vec3 from=a-X*(.74f-i*.141f);
          cable(i?brass:hose,{from,from+n*.263f+Y*.027f,lerpM(from,b,.61f)-X*.18f+Y*.034f,b-X*.349f+Y*.062f},.036f);
        }
        for(float x:{-.184f,.395f})for(float y:{.22f,length-.179f})bolt(p+normal*.04f+X*x+u*y,normal,.033f);
      }
    }
    // Side door rails, travel stops, pressure lip and hoist.
    clip(iron,{-.68f,1.019f,s*1.421f},{2.25f,.088f,.063f},.024f);
    clip(steel,{-.68f,1.026f,s*1.487f},{2.23f,.027f,.026f},.013f);
    clip(graphite,{.016f,-.907f,s*1.384f},{1.549f,.086f,.114f},.034f);
    clip(brushed,{.016f,-.833f,s*1.468f},{1.436f,.031f,.05f},.011f);
    for(float t:{-1.f,1.f}){
      vec3 frame{1.405f*t,.023f,s*1.299f};
      rod(iron,frame-Y*.939f,frame+Y*.888f,.129f);
      rod(steel,frame-Y*.686f,frame+Y*.624f,.145f);
      rod(brushed,frame-Y*.569f,frame+Y*.132f,.151f);
      // Folding oleo struts with outboard wheel guards.
      float x=t*2.013f;
      vec3 under{x,-1.221f,s*1.109f};
      rod(ink,{x,-.55f,s*.744f},under,.115f);
      rod(brushed,{x+.304f,-.683f,s*.997f},under,.066f);
      axle(hose,under,n,-.114f,.113f,.229f);
      pivot(under+n*.114f,n,.145f);
      plate(ink,under+n*.155f,X*s,Y,{{-.423f,.164f},{-.181f,.329f},{.356f,.283f},{.289f,.069f},{-.31f,.066f}},.289f,.021f);
    }
    rod(iron,{0,1.164f,s*1.172f},{0,1.164f,s*1.698f},.095f);
    axle(steel,{0,1.135f,s*1.69f},X,-.197f,.197f,.143f);
    axle(hose,{0,1.135f,s*1.69f},X,-.131f,.131f,.157f);
    for(float x:{-.145f,.145f})axle(rescue,{x,1.135f,s*1.69f},X,-.02f,.02f,.166f);
    // Exhaust vane module nests behind the fin.
    vec3 outlet{-5.211f,.357f,.416f*s};
    axle(steel,outlet,-X,-.414f,.159f,.271f,.236f);
    axle(iron,outlet,-X,.137f,.231f,.239f,.211f);
    axle(hose,outlet,-X,.231f,.238f,.177f);
    if(nearby){
      slot(outlet-X*.24f,Y,-Z,6,.044f,.017f,.124f);
      // Ladder handles and ribs inside the deployment bay.
      vec3 rib{1.291f*s,-.004f,0};
      plate(graphite,rib,Z*s,Y,{{-1.175f,-.759f},{1.175f,-.759f},{1.175f,.914f},{-1.175f,.914f}},.104f,.03f);
      for(int j=0;j<6;j++){
        vec3 p=rib+Z*((j-2.5f)*.39f);
        clip(steel,p,{.049f,.8f,.027f});
        rod(rescue,p-X*(.097f*s),p-X*(.097f*s)+Y*.42f,.021f);
        clip(ink,p-X*(.081f*s)-Y*.428f,{.169f,.192f,.125f},.045f);
      }
      clip(white,{0,.903f,s*.71f},{.974f,.018f,.049f},.009f);
      for(int j=0;j<12;j++){
        float x=(j-5.5f)*.218f;
        clip(graphite,{x,-.795f,s*.738f},{.083f,.028f,.578f},.011f);
        clip(rescue,{x,-.885f,s*1.504f},{.051f,.032f,.009f},.006f);
      }
      cable(steel,{{-.6f,.96f,s*1.218f},{-.546f,.78f,s*1.219f},{.546f,.78f,s*1.219f},{.6f,.96f,s*1.218f}},.023f);
      // Translucent-looking layered panes with inset frames and heated seals.
      cable(ink,{{2.267f,1.134f,s*.889f},{2.393f,.885f,s*1.203f},{2.576f,.566f,s*1.319f},{2.661f,.057f,s*1.308f},{2.85f,-.145f,s*1.232f}},.061f);
      cable(navy,{{3.347f,1.019f,s*.439f},{3.444f,.87f,s*.864f},{3.502f,.583f,s*1.163f},{3.473f,.326f,s*1.254f},{3.529f,-.118f,s*1.136f}},.055f);
      cable(steel,{{3.344f,1.005f,s*.477f},{3.454f,.868f,s*.895f},{3.513f,.577f,s*1.183f},{3.496f,.324f,s*1.257f},{3.541f,-.118f,s*1.145f}},.016f);
      cable(ink,{{2.632f,-.067f,s*1.267f},{3.179f,-.061f,s*1.25f},{3.829f,-.115f,s*1.091f},{4.509f,-.191f,s*.875f},{5.079f,-.192f,s*.561f}},.043f);
      // Reflective shoulder, tail light banks and slatted cooling cassettes.
      vec3 cheek{2.025f,.053f,s*1.396f};
      plate(ink,cheek,X*s,Y,{{-.443f*s,.771f},{.151f*s,.739f},{.528f*s,.149f},{.497f*s,-.486f},{-.42f*s,-.588f}},.265f,.055f);
      shield(cheek+n*.007f+Y*.324f-X*.078f,X*s,Y,.539f);
      slot(cheek+n*.006f-Y*.203f,X*s,Y,8,.084f,.031f,.134f);
      plate(frost,{3.216f,-.353f,s*1.246f},X*s,Y,{{-.621f*s,.159f},{.067f*s,.171f},{.484f*s,.011f},{.299f*s,-.141f},{-.49f*s,-.187f}},.231f,.036f);
      letters({3.119f,-.354f,s*1.251f},X*s,Y,.174f,ink);
      vec3 tail{-2.739f,.396f,s*1.29f};
      plate(iron,tail,X*s,Y,{{-.721f,.346f},{.589f,.396f},{.673f,-.244f},{.421f,-.311f},{-.639f,-.255f}},.477f,.041f);
      slot(tail+n*.006f+Y*.091f,X*s,Y,10,.106f,.035f,.163f);
      clip(red,tail+n*.018f-Y*.166f,{.388f,.025f,.018f},.009f);
      // Link cables and serrated fairing underneath.
      for(int j=0;j<2;j++) {
        float z=s*(.807f+j*.106f);
        cable(j?steel:hose,{{-3.88f,-.225f,z*.72f},{-3.5f,-.486f,z*.82f},{-2.872f,-.858f,z},{-2.067f,-1.123f,z},{-1.242f,-1.216f,z}},.037f);
      }
      for(int j=0;j<12;j++)clip(steel,{-.156f*j+.888f,-1.252f,s*1.109f},{.055f,.076f,.119f},.024f);
      // Forward floodlights.
      vec3 eye{4.741f,-.582f,s*.675f};
      plate(blue,{3.276f,-.555f,s*1.194f},X*s,Y,{{-.671f,-.024f},{.462f,-.032f},{.491f,.036f},{-.586f,.042f}},.239f,.013f);
      vec3 frame{2.1f,-.491f,s*1.416f};
      plate(graphite,frame,X*s,Y,{{-.436f,-.148f},{.366f,-.156f},{.405f,.041f},{-.435f,.032f}},.193f,.02f);
      clip(strobe,frame-Y*.058f+n*.015f,{.261f,.023f,.026f},.01f);
      cable(steel,{{2.174f,-.822f,s*1.026f},{2.921f,-.868f,s*.973f},{3.641f,-.761f,s*.944f},{4.341f,-.648f,s*.723f}},.047f);
      rod(iron,eye-X*.353f,eye+X*.283f,.156f,.119f);
      axle(brushed,eye,X,.282f,.309f,.123f,.11f);
      axle(white,eye,X,.304f,.324f,.092f);
    }
    rod(brushed,{5.05f,-.353f,s*.174f},{5.411f,-.353f,s*.174f},.052f);
    axle(strobe,{5.411f,-.353f,s*.174f},X,0,.014f,.043f);
  }
  if(full)for(int j=0;j<7;j++){
    float x=(j-3)*.33f;
    for(float s:{-1.f,1.f})bolt({x,-1.297f,s*.794f},-Y,.03f);
  }
}
void Foundry::gate(){
  // Monolithic sliding pressure door. Each side is wound to read from the
  // street. Windows, seals, recession and ribs move together on the rail.
  plate(navy,O,X,Y,{{-1.402f,-.693f},{-1.249f,-.838f},{1.233f,-.838f},{1.405f,-.697f},
     {1.405f,.769f},{1.297f,.953f},{-1.285f,.953f},{-1.402f,.768f}},.141f,.049f);
  plate(ceramic,Z*.031f,X,Y,{{-1.221f,-.511f},{1.217f,-.511f},{1.335f,-.299f},
    {1.247f,.093f},{-1.25f,.096f},{-1.336f,-.286f}},.055f,.035f);
  letters({0,-.211f,.036f},X,Y,.41f,ink);
  for(float s:{-1.f,1.f}){
    vec3 p{.58f*s,.499f,.018f};
    auto frame=[&](Finish f,float h,float z){
      plate(f,p+Z*z,X*h,Y*h,{{-.499f,-.189f},{-.324f,-.287f},{.421f,-.287f},{.488f,-.166f},
        {.488f,.169f},{.367f,.275f},{-.384f,.275f},{-.499f,.161f}},.028f,.013f);
    };
    frame(steel,1.085f,0);frame(hose,1,.022f);frame(glass,.901f,.036f);
    if(nearby){
      clip(cold,p+vec3{0,.239f,.04f},{.299f,.009f,.009f},.004f);
      for(float u:{-.403f,.401f})bolt(p+vec3{u,.258f,.011f},Z,.019f);
      for(int j=0;j<8;j++)bolt(p+vec3{(j-3.5f)*.147f,-1.123f,0},Z,.015f);
      vec3 pull{1.213f*s,.388f,.029f};
      cable(brushed,{pull,pull+Z*.058f,pull+Z*.058f+Y*.231f,pull+Y*.231f},.022f);
      rod(rescue,pull+Z*.058f+Y*.031f,pull+Z*.058f+Y*.203f,.025f);
    }
  }
  clip(blue,{0,-.57f,.017f},{1.178f,.034f,.015f},.006f);
  clip(strobe,{0,-.679f,.005f},{.43f,.013f,.009f},.004f);
}
} // namespace
void make(Mesh &mesh,Piece part,int lod,bool port){
  mesh.clear();Foundry f(mesh,lod);
  switch(part){
    case DRIVER:f.pelvis();break;
    case TURRET:f.body();break;
    case TRACKER:f.visor();break;
    case COXA:f.coxa();break;
    case TIBIA:f.tibia();break;
    case SOLE:f.shoe();break;
    case RECEIVER:f.arm();break;
    case ROTARY:f.gatling();break;
    case ORBIT:f.watcher();break;
    case IRIS:f.gimbal(false);break;
    case IMPELLER:case IMPELLER_R:f.fan(false,part==IMPELLER_R);break;
    case LIFTER:f.vtol();break;
    case GATE:f.gate();break;
    case PROJECTOR:f.gimbal(true);break;
    case STATOR:f.duct(true);break;
    case TURBINE:case TURBINE_R:f.fan(true,part==TURBINE_R);break;
    default:break;
  }
  if(port){
    for(auto &v:mesh.v){v.p.z=-v.p.z;v.n.z=-v.n.z;}
    for(size_t i=0;i<mesh.i.size();i+=3)std::swap(mesh.i[i+1],mesh.i[i+2]);
  }
}
} // namespace HAL::HCM

