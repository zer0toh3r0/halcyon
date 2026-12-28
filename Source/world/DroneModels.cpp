// Short-haul airframes for Halcyon. Geometry is generated in local metres,
// including the surfaces visible from directly underneath the flight lane.
#include "world/DroneModels.hpp"

namespace HAL::DroneModels {
namespace {
constexpr vec3 up{0,1,0}, fwd{1,0,0}, right{0,0,1};
constexpr unsigned topcoat[]={0xffac27,0xd3e0e4,0xb7bedb,0xe7dabe};
constexpr unsigned trim[]={0xff571c,0x0872b8,0x6837a5,0x097669};
constexpr unsigned light[]={0xffb94c,0x39e4ff,0xff357d,0x44ffb0};
constexpr unsigned chassis[]={0x454954,0x35485d,0x302248,0x2a4844};

struct Slice {float x,y,h,w,z=0;};
struct Profile {float r,y;};

struct Pen {
  MB &m;
  int type;
  bool cargo,fine,mid;
  int seg;
  Finish paint,stripe,led,frame;
  const Finish rubber=S(0x151821,M_RUBBER,.64f),
    steel=S(0x99a6ae,M_METAL,.24f,0,.81f), nickel=S(0xd0d5d4,M_METAL,.19f,0,.83f),
    gun=S(0x435166,M_METAL,.32f,0,.68f), basalt=S(0x242a34,M_METAL,.42f,0,.44f),
    copper=S(0xd58548,M_METAL,.31f,0,.71f), shade=S(0x152031,M_CARPAINT,.19f),
    glass=S(0x213a50,M_METAL,.105f,0,.94f), ice=S(0xc5efff,M_GLOW,.16f,.61f),
    red=S(0xff293a,M_GLOW,.19f,.60f), warm=S(0xff9421,M_GLOW,.26f,.58f),
    ivory=S(0xeae6d6,M_CARPAINT,.34f);
  Pen(MB &b,int kit,Detail tier):m(b),type(kit),cargo(!kit),fine(tier==STREET),
    mid(tier!=DISTANT),seg(fine?48:mid?24:12),
    paint(S(topcoat[type],M_CARPAINT,.27f)),stripe(S(trim[type],M_CARPAINT,.28f)),
    led(S(light[type],M_GLOW,.22f,.64f)),frame(S(chassis[type],M_CARPAINT,.335f)){}
  void shell(Finish f,std::initializer_list<Slice> sections,float exponent=.70f){
    Ring profile[24];int n=0;
    for(auto q:sections)profile[n++]={{q.x,q.y,q.z},up*q.h,-right*q.w,f.col,f.mat,f.rough};
    m.st=f;
    rings=n;around=fine?32:mid?16:8;base=uint32_t(m.out->v.size());
    m.loft(profile,n,around,true,exponent);
    // The local profile runs from roof to port. Reverse the end fan so
    // both caps face away from the hull, even on a single-sided pass.
    auto &idx=m.out->i;
    for(size_t i=idx.size()-3*around;i<idx.size();i+=3)std::swap(idx[i+1],idx[i+2]);
  }
  int around=0,rings=0;
  uint32_t base=0;
  // Conformal paint masks on the *actual* triangles of the last loft.
  // U is station number, V counts 32nds of a turn from the roof. Interpolate
  // on the same diagonal used by MB::grid so the ends of the stripes stay
  // bonded to their panels at the shoulder and at lower model resolutions.
  void inlay(Finish f,float a,float b,float q,float r,float taper=0,float lift=.002f){
    if(!mid)return;
    // Never bridge a station with a straight chord across a curved shell.
    // Split a mask at the ring first, including its lateral drift.
    float split=floorf(a)+1;
    if(split<b){
      float shift=taper*(split-a)/(b-a);
      inlay(f,a,split,q,r,shift,lift);
      inlay(f,split,b,q+shift,r+shift,taper-shift,lift);
      return;
    }
    const int rows=std::max(1,int(ceilf((b-a)*4)));
    const int cols=std::max(1,int(ceilf(fabsf(q-r)*3)));
    auto at=uint32_t(m.out->v.size());
    m.st=f;
    auto vertex=[&](int i,int j){return m.out->v[base+i*(around+1)+(j+around)%around];};
    for(int i=0;i<=rows;++i)for(int j=0;j<=cols;++j){
      float t=float(i)/rows,v=float(j)/cols;
      float u=lerpM(a,b,t),w=(lerpM(std::min(q,r),std::max(q,r),v)+taper*t)*around/32;
      int x=std::min(int(u),rings-2),y=int(floorf(w));
      float du=u-x,dv=w-y;
      auto p0=vertex(x,y),p1=vertex(x+1,y+1);
      auto p2=du>dv?vertex(x+1,y):vertex(x,y+1);
      float u0=1-std::max(du,dv),u1=std::min(du,dv),u2=fabsf(du-dv);
      vec3 normal=norm(p0.n*u0+p1.n*u1+p2.n*u2);
      Vtx out=m.surface();
      out.p=p0.p*u0+p1.p*u1+p2.p*u2+normal*lift;
      out.n=normal;out.uv={t,v};
      m.out->v.push_back(out);
    }
    m.grid(at,rows,cols);
  }
  void markings(){
    if(!mid)return;
    for(float s:{-1.f,1.f}){
      if(cargo){
        // Removable battery panels, reflective hazard bands and fastener wells.
        inlay(frame,2.38f,5.08f,s*4.28f,s*4.43f);
        inlay(stripe,2.32f,5.36f,s*4.52f,s*5.46f);
        if(fine){
          for(int i=0;i<4;i++){
            float u=3.12f+.063f*i;
            inlay(gun,u,u+.031f,s*4.49f,s*5.5f,-s*.01f,.0036f);
          }
          for(float u:{2.32f,4.76f})
            inlay(gun,u,u+.085f,s*3.47f,s*3.7f);
        }
        inlay(frame,5.78f,6.14f,s*2.7f,s*4.05f,-s*.4f);
        inlay(steel,5.91f,6.05f,s*3.04f,s*3.62f,-s*.13f,.0035f);
      }else{
        // Inboard speed line and segmented ceramic shoulder.
        inlay(stripe,2.28f,6.81f,s*4.25f,s*5.06f,-s*1.1f);
        inlay(frame,2.31f,6.81f,s*5.24f,s*5.42f,-s*1.1f);
        if(fine){
          for(int i=0;i<3;i++){
            float u=3.38f+.21f*i;
            inlay(steel,u,u+.106f,s*(3.92f-i*.049f),s*(4.84f-i*.049f),-s*.027f,.0036f);
          }
          inlay(frame,5.64f,6.38f,s*2.05f,s*2.37f,-s*.17f);
          inlay(led,5.75f,6.19f,s*2.12f,s*2.28f,-s*.104f,.0032f);
        }
      }
    }
    // A two-piece flight mark or the courier cross.
    if(cargo){
      inlay(ivory,5.52f,6.44f,-.35f,.35f);
      inlay(ivory,5.84f,6.091f,-1.23f,-.35f);
      inlay(ivory,5.84f,6.091f,.35f,1.23f);
    }else{
      for(float s:{-1.f,1.f}){
        inlay(frame,6.39f,6.93f,s*1.14f,s*1.62f,-s*1.13f);
        inlay(stripe,6.01f,6.43f,s*.934f,s*1.20f,-s*.916f);
      }
    }
  }
  void rod(Finish f,vec3 p,vec3 q,float a,float b,int n=0,bool cap=true){
    m.st=f;m.cyl(p,q,a,b,n?n:(fine?10:6),cap);
  }
  void orb(Finish f,vec3 p,vec3 size,int n=0){
    m.st=f;
    int k=n?n:(fine?14:mid?9:6);
    m.ball(p,size,k,k/2+1);
  }
  // Parallel transport for fairings, tubing, long curved DRLs and flex lines.
  template<class Path>
  void trace(Finish f,int n,float r0,float r1,Path path,int steps=6){
    auto start=uint32_t(m.out->v.size());
    vec3 last=path(0),p=last,w=up;
    m.st=f;
    for(int j=0;j<=n;++j){
      float a=float(j)/n;
      vec3 next=j==n?p:path((j+1.f)/n);
      vec3 tangent=norm(next-last);
      if(fabsf(dot(w,tangent))>.965f)w=fabsf(tangent.z)<.84f?right:fwd;
      vec3 v=norm(cross(w,tangent));w=cross(tangent,v);
      for(int i=0;i<=steps;i++){
        vec2 cs=MB::circle(steps,i);
        vec3 out=w*cs.x+v*cs.y;
        m.vert(p+out*lerpM(r0,r1,a),out,{a,r0*TAU*i/steps});
      }
      last=p;p=next;
    }
    m.grid(start,n,steps);
  }
  // The inlet and diffuser share the exact same radial contour. Roll
  // normals inside the lip and reverse them down the inner duct wall.
  void lathe(Finish f,std::initializer_list<Profile> path,float arc=TAU,float offset=0,int n=0){
    if(n==0)n=std::max(3,int(ceilf(seg*arc/TAU)));
    const Profile *p=path.begin();int last=int(path.size())-1;
    auto first=uint32_t(m.out->v.size());m.st=f;
    for(int i=0;i<=last;i++){
      Profile a=p[i?i-1:i],b=p[i<last?i+1:i];
      for(int j=0;j<=n;++j){
        vec3 v=yawDir(offset+arc*j/n);
        vec3 normal=norm(v*(b.y-a.y)-up*(b.r-a.r));
        m.vert(v*p[i].r+up*p[i].y,normal,{arc*j*p[i].r/n,p[i].y});
      }
    }
    m.grid(first,last,n);
  }
  // Canted ribs span the top of the bore. The rotating blade disk lives
  // below them and above the lower stator, never through the centre boss.
  void duct(vec3 center,float side,int pair){
    const mat4 save=m.X;
    m.X=save*mTrans(center);
    float r=radius(type),u=cargo?.83f:1.f;
    m.X=m.X*mScale(u);
    r/=u;
    float throat=r-.079f;
    if(!mid){
      lathe(frame,{{r-.022f,-.115f},{r,.012f},{r-.008f,.075f}});
      lathe(paint,{{r-.008f,.075f},{r-.028f,.119f},{throat,.107f}});
      lathe(led,{{throat,-.121f},{r-.022f,-.115f}});
      rod(gun,-up*.094f,up*.102f,throat,throat,12);
      m.X=save;return;
    }
    // A flush painted fairing, a recessed gasket, and a bare aluminium
    // bellmouth. Only the machined edge carries the continuous light.
    lathe(gun,{{r-.041f,-.122f},{r-.024f,-.118f},{r-.014f,-.101f},{r-.007f,-.055f}});
    lathe(frame,{{r-.007f,-.055f},{r-.002f,-.024f},{r,.023f},{r-.002f,.041f}});
    lathe(rubber,{{r-.002f,.041f},{r-.004f,.047f},{r-.003f,.052f}});
    lathe(paint,{{r-.003f,.052f},{r-.006f,.078f},{r-.013f,.10f},{r-.029f,.117f},{r-.046f,.121f},{r-.058f,.117f}});
    lathe(steel,{{r-.058f,.117f},{r-.071f,.110f},{throat,.092f},{throat-.002f,.072f}});
    lathe(basalt,{{throat-.002f,.072f},{throat-.009f,.023f},{throat-.009f,-.051f},{throat-.005f,-.084f}});
    lathe(nickel,{{throat-.005f,-.084f},{throat,-.111f},{throat+.009f,-.122f}});
    lathe(led,{{throat+.009f,-.122f},{r-.056f,-.125f},{r-.041f,-.122f}});
    // Injection moulded leading shoulders with a vent channel between them.
    const float outer=side*PI*.5f;
    for(int k=0;k<4;k++){
      float a=outer+k*PI*.5f;
      lathe(k==0?stripe:paint,{{r-.004f,-.064f},{r+.002f,-.035f},{r+.003f,.015f},{r-.001f,.039f}},.92f,a-.46f);
      if(mid)lathe(steel,{{r+.002f,-.038f},{r+.003f,-.034f}},.87f,a-.435f);
      if(fine){
        lathe(rubber,{{r+.0025f,-.027f},{r+.004f,.006f}},.67f,a-.335f);
        for(int j=0;j<9;j++){
          float q=a+(j-4)*.068f;
          lathe(steel,{{r+.005f,-.026f},{r+.010f,-.021f},{r+.009f,.004f}},.018f,q-.009f,2);
        }
        lathe(k==0?led:stripe,{{r-.031f,.1198f},{r-.049f,.123f}},.38f,a-.19f);
        vec3 bolt=yawDir(a+.48f)*(r-.041f);
        rod(gun,bolt+up*.118f,bolt+up*.123f,.011f,.010f,8);
      }
    }
    for(int k:{0,1}){
      float az=k*PI;
      lathe(k?red:ice,{{r+.003f,.011f},{r+.004f,.023f}},cargo?.31f:.49f,az-(cargo?.155f:.245f));
    }
    // Identification blocks on the top rim.
    for(int i=0;i<(cargo?pair+2:3);++i){
      float a=outer-.32f+i*.079f;
      lathe(stripe,{{r-.010f,.098f},{r-.028f,.118f},{r-.05f,.122f},{r-.064f,.116f}},.037f,a,2);
    }
    rod(gun,-up*.112f,up*.103f,.080f,.086f,fine?28:14);
    rod(steel,up*.074f,up*.109f,.102f,.087f,20);
    orb(paint,up*.108f,{.078f,.032f,.078f});
    rod(basalt,-up*.126f,-up*.086f,.083f,.102f,20);
    rod(led,-up*.13f,-up*.124f,.065f,.067f,18);
    rod(steel,-up*.139f,-up*.13f,.043f,.058f,16);
    if(fine){
      rod(gun,-up*.14f,-up*.138f,.028f,.029f,8);
      rod(rubber,up*.136f,up*.141f,.026f,.024f,12);
      rod(led,up*.141f,up*.144f,.017f,.016f,12);
    }
    for(float sign:{-1.f,1.f})for(int i=0;i<3;i++){
      float a=TAU*i/3+sign*.44f;
      auto ray=[&](float x){
        return yawDir(a+x*x*.48f*sign)*lerpM(.077f,throat,x)+up*sign*(.092f-.017f*x);
      };
      trace(sign>0?steel:gun,fine?7:4,.016f,.0095f,ray);
      if(fine&&sign<0)trace(copper,6,.0032f,.002f,[&](float t){return ray(t)-up*(.015f-.0065f*t);},5);
    }
    m.X=save;
  }
  void rotor(bool reverse){
    const float tip=radius(type)-(cargo?.080f:.096f);
    const int blades=cargo?8:9, steps=fine?8:4;
    const float sign=reverse?-1.f:1.f;
    for(int k=0;k<blades;k++){
      float theta=TAU*k/blades;
      // A twisted, swept foil. Each face has its own normals. Tips carry
      // a short datum band on a single blade for readable motor motion.
      auto point=[&](float t,float v){
        float chord=.49f-.235f*t+.065f*sinf(t*PI);
        float angle=theta+sign*(.47f*t*t+v*chord);
        return yawDir(angle)*lerpM(.063f,tip,t)
          +up*((.041f-.018f*t)*(.5f-v)+.009f*sinf(v*PI));
      };
      for(float face:{-1.f,1.f}){
        auto first=uint32_t(m.out->v.size());
        for(int j=0;j<=steps;j++)for(int i=0;i<=3;i++){
          float t=float(j)/steps,v=face*sign<0?i/3.f:1-i/3.f;
          vec3 dt=point(t+.002f,v)-point(t-.002f,v),dv=point(t,v+.002f)-point(t,v-.002f);
          m.st=(j==steps&&k==0)?paint:i==0?steel:gun;
          m.vert(point(t,v)+up*(.001f*face),norm(cross(dt,dv))*(-sign*face),{t,v});
        }
        m.grid(first,steps,3);
      }
    }
  }

  // Pressure housing, a floating optical group and a recessed light source.
  // Local X is the view axis. The lens rides with the actual light cone.
  void head(){
    orb(gun,{}, {.126f,.13f,.13f},fine?32:mid?16:8);
    rod(basalt,fwd*.054f,fwd*.131f,.118f,.099f,fine?36:14);
    rod(cargo?warm:ice,fwd*.131f,fwd*.145f,.076f,.068f,mid?24:8);
    if(!mid)return;
    rod(steel,fwd*.089f,fwd*.105f,.114f,.112f,28);
    rod(rubber,fwd*.104f,fwd*.137f,.106f,.098f,28);
    rod(nickel,fwd*.133f,fwd*.142f,.10f,.092f,28);
    rod(shade,fwd*.142f,fwd*.148f,.088f,.084f,28);
    rod(cargo?warm:ice,fwd*.148f,fwd*.15f,.076f,.074f,28);
    orb(glass,fwd*.148f,{.02f,.064f,.064f},22);
    orb(ice,fwd*.164f,{.007f,.033f,.033f});
    if(fine){
      for(int i=0;i<16;++i){
        float a=TAU*i/16;
        vec3 p=up*cosf(a)+right*sinf(a);
        rod(gun,p*.105f+fwd*.108f,p*.098f+fwd*.133f,.004f,.003f,5);
      }
      orb(red,{.105f,.101f,0},{.006f,.009f,.009f});
      orb(ice,{.162f,-.034f,-.024f},{.006f,.008f,.009f});
    }
  }
  void yoke(){
    const vec3 p=eye(type);
    rod(gun,p+up*.068f,p+up*.165f,.081f,.094f,mid?24:8);
    if(!mid)return;
    for(float s:{-1.f,1.f}){
      vec3 z=right*s,c=p+z*.141f;
      rod(frame,c-up*.012f,c+up*.153f,.052f,.043f);
      rod(steel,c-z*.022f,c+z*.038f,.069f,.066f,18);
      rod(gun,c+z*.036f,c+z*.047f,.057f,.048f,18);
      rod(cargo?warm:led,c+z*.047f,c+z*.05f,.036f,.033f,16);
      rod(basalt,c+z*.05f,c+z*.054f,.027f,.023f,10);
    }
  }
  // Twin vanes around a short elliptical jet throat.
  void nozzle(float s){
    vec3 p={-.717f,.048f,s*.143f};
    const mat4 save=m.X;
    m.X=save*mTrans(p)*mYaw(-s*.083f);
    shell(gun,{{-.126f,.008f,.059f,.089f},{-.109f,.006f,.069f,.095f},
      {-.036f,0,.074f,.108f},{.042f,0,.075f,.096f}},.86f);
    shell(basalt,{{-.132f,.009f,.047f,.078f},{-.118f,.008f,.05f,.082f}},.86f);
    if(mid){
      shell(red,{{-.134f,.009f,.026f,.061f},{-.131f,.009f,.034f,.064f}});
      shell(shade,{{-.136f,.009f,.015f,.048f},{-.133f,.009f,.017f,.051f}});
    }
    if(fine)for(float q:{-1.f,1.f}){
      shell(steel,{{-.149f,.009f+q*.051f,.004f,.054f},
        {-.105f,.007f+q*.065f,.009f,.075f},{-.06f,q*.071f,.004f,.073f}});
    }
    m.X=save;
  }
  void patrol(){
    // Upper and lower shells meet on a thin dark belt. The chine narrows
    // to the tips of the tailplanes and wraps around the nose optics.
    shell(frame,{{-.758f,.054f,.063f,.188f},{-.653f,.049f,.103f,.257f},
      {-.392f,.026f,.143f,.317f},{-.116f,.004f,.17f,.343f},
      {.163f,-.006f,.17f,.345f},{.425f,-.014f,.132f,.308f},
      {.637f,-.015f,.111f,.256f},{.811f,-.022f,.071f,.169f},{.863f,-.019f,.024f,.092f}});
    shell(shade,{{.18f,.024f,.044f,.307f},{.421f,.022f,.069f,.318f},
      {.597f,.016f,.076f,.286f},{.771f,.005f,.065f,.214f},
      {.868f,-.008f,.045f,.151f},{.912f,-.016f,.028f,.075f},{.921f,-.015f,.013f,.037f}});
    shell(paint,{{-.798f,.127f,.013f,.172f},{-.716f,.133f,.044f,.236f},
      {-.466f,.131f,.079f,.31f},{-.193f,.129f,.103f,.344f},{.085f,.126f,.109f,.36f},
      {.274f,.115f,.102f,.352f},{.449f,.097f,.086f,.331f},{.657f,.076f,.057f,.282f},
      {.813f,.051f,.035f,.206f},{.895f,.029f,.021f,.123f},{.925f,.016f,.011f,.052f}},.83f);
    markings();
    // Raised spine and glazed rangefinder.
    shell(stripe,{{-.77f,.141f,.024f,.074f},{-.603f,.18f,.048f,.118f},
      {-.314f,.217f,.061f,.147f},{-.106f,.228f,.067f,.153f},
      {.137f,.219f,.044f,.143f},{.368f,.182f,.014f,.089f}},.93f);
    shell(glass,{{-.246f,.266f,.009f,.103f},{-.075f,.26f,.047f,.137f},
      {.102f,.249f,.049f,.141f},{.295f,.207f,.036f,.124f},
      {.503f,.157f,.015f,.082f},{.588f,.135f,.008f,.042f}},.96f);
    // Thin metal around the rangefinder with two paired status lamps.
    if(mid)for(float s:{-1.f,1.f}){
      inlay(steel,1.42f,3.54f,s*4.68f,s*4.94f,s*.4f);
      inlay(frame,1.74f,3.26f,s*3.48f,s*4.23f);
      inlay(led,2.1f,2.68f,s*3.68f,s*4.04f,0,.0036f);
      inlay(ice,2.82f,3.0f,s*3.68f,s*4.04f,0,.0036f);
    }
    shell(paint,{{-.657f,-.033f,.009f,.111f},{-.44f,-.086f,.049f,.184f},
      {-.15f,-.123f,.078f,.255f},{.11f,-.142f,.078f,.242f},
      {.293f,-.145f,.053f,.206f},{.368f,-.132f,.023f,.161f}});
    for(float s:{-1.f,1.f}){
      inlay(stripe,1.08f,4.52f,16+s*3.1f,16+s*4.28f,s*.33f);
      inlay(frame,1.2f,4.51f,16+s*4.43f,16+s*4.78f,s*.33f);
      inlay(led,2.1f,3.54f,16+s*3.78f,16+s*4.1f,s*.15f,.0038f);
    }
    if(mid){
      shell(gun,{{-.52f,-.106f,.012f,.056f},{-.212f,-.18f,.047f,.093f},
        {.094f,-.2f,.052f,.097f},{.246f,-.191f,.019f,.06f}});
      for(int j=0;j<5;++j){
        float x=-.22f+.067f*j;
        vec3 p{x,-.229f-.078f*x,0};
        rod(j==4?led:steel,p-right*.057f,p+right*.057f,.008f,.008f);
      }
      shell(red,{{-.796f,.114f,.011f,.172f},{-.764f,.11f,.014f,.189f}});
    }
    for(float s:{-1.f,1.f}){
      vec3 z=right*s;
      duct(motor(type,s,0),s,0);
      nozzle(s);
      // Swept root blends into the inner ring, clear of the rotor disk.
      shell(paint,{{-.616f,.073f,.01f,.025f,.252f*s},{-.493f,.076f,.04f,.084f,.303f*s},
        {-.317f,.074f,.072f,.096f,.322f*s},{-.105f,.062f,.074f,.065f,.311f*s},
        {.121f,.047f,.069f,.078f,.34f*s},{.288f,.026f,.041f,.076f,.332f*s},
        {.433f,.019f,.014f,.025f,.297f*s}},.83f);
      // The tail tips rise and splay out from the ducts.
      shell(stripe,{{-1.024f,.324f,.014f,.012f,.468f*s},{-.983f,.313f,.048f,.021f,.458f*s},
        {-.888f,.253f,.096f,.034f,.419f*s},{-.769f,.186f,.108f,.041f,.372f*s},
        {-.622f,.119f,.079f,.058f,.314f*s},{-.466f,.092f,.032f,.037f,.266f*s}});
      inlay(paint,.66f,1.16f,s*6.4f,s*10.4f,s*1.1f);
      inlay(paint,1.39f,1.7f,s*6.4f,s*10.4f,s*.65f);
      // A three-piece wraparound running light with a dark surround.
      auto nose=[&](float t){
        return vec3{.916f-.393f*t*t,-.009f+.031f*t*t,s*(.042f+.279f*t-.027f*t*t)};
      };
      trace(shade,mid?16:6,.021f,.029f,nose,mid?10:4);
      trace(led,mid?16:6,.008f,.013f,[&](float t){
        return nose(t)+fwd*(.019f-.011f*t)+z*(.003f+.023f*t);
      });
      if(!mid)continue;
      inlay(red,.62f,3.6f,15.46f,16.54f);
      for(int i=0;i<3;i++){
        float t=.658f+i*.096f;
        vec3 p=nose(t)+z*.012f-up*.034f;
        orb(gun,p,{.021f,.021f,.023f});
        orb(ice,p+norm(fwd*.64f+z)*.014f,{.014f,.015f,.016f});
      }

      if(fine){
        // Recessed heat exchanger on each shoulder.
        for(int i=0;i<6;i++){
          float x=-.55f+i*.052f;
          vec3 a={x,.188f+i*.007f,.165f*s},b={x-.033f,a.y-.025f,.261f*s};
          rod(frame,a,b,.012f,.01f,9);
          rod(steel,a+up*.011f,b+up*.008f,.0036f,.0036f,6);
        }
        for(int k=0;k<3;k++){
          vec3 p={-.383f+k*.046f,.251f+.009f*k,.119f*s};
          rod(k==2?led:nickel,p,p+vec3{-.025f,-.042f,s*.025f},.006f,.006f);
        }
        for(int k=0;k<2;k++){
          vec3 p={-.15f+k*.31f,-.036f,s*.346f};
          rod(gun,p,p+up*.05f,.036f,.039f,14);
          rod(nickel,p-up*.007f,p,.025f,.026f,10);
          rod(rubber,p-up*.009f,p-up*.007f,.014f,.014f,6);
        }
      }
    }
  }
  void freight(){
    // Cast load carrier above the insulated pod. A separate orange
    // service lid sits over the battery bridge between the four fans.
    shell(frame,{{-.894f,.089f,.072f,.154f},{-.833f,.084f,.121f,.224f},
      {-.612f,.072f,.145f,.288f},{-.33f,.068f,.152f,.311f},
      {.31f,.066f,.149f,.311f},{.619f,.067f,.144f,.294f},{.858f,.064f,.122f,.217f},
      {.925f,.077f,.078f,.155f}});
    shell(paint,{{-.914f,.159f,.029f,.141f},{-.856f,.17f,.067f,.198f},
      {-.624f,.18f,.096f,.251f},{-.284f,.181f,.114f,.286f},
      {.304f,.186f,.116f,.287f},{.631f,.173f,.108f,.262f},
      {.829f,.161f,.081f,.214f},{.935f,.131f,.045f,.149f},{.955f,.11f,.014f,.115f}});
    markings();
    shell(stripe,{{-.762f,.234f,.018f,.108f},{-.592f,.261f,.055f,.138f},
      {-.37f,.276f,.068f,.154f},{.248f,.289f,.06f,.146f},
      {.559f,.263f,.033f,.117f},{.649f,.252f,.011f,.09f}});
    shell(shade,{{.678f,.082f,.043f,.259f},{.838f,.076f,.056f,.248f},
      {.921f,.065f,.053f,.186f},{.957f,.052f,.036f,.111f}},.61f);
    // Cold-chain pod and a recessed graphite bottom plate.
    shell(ivory,{{-.589f,-.21f,.136f,.199f},{-.557f,-.208f,.184f,.25f},
      {-.473f,-.204f,.211f,.282f},{-.299f,-.205f,.218f,.29f},
      {.301f,-.205f,.218f,.29f},{.469f,-.204f,.211f,.282f},{.531f,-.206f,.168f,.247f},
      {.549f,-.207f,.135f,.182f}},.48f);
    // Longitudinal stiffeners under the pod, visible from pavement level.
    for(float s:{-1.f,1.f}){
      inlay(gun,3.14f,3.86f,16+s*4.62f,16+s*5.1f);
      inlay(stripe,3.14f,3.86f,16+s*5.29f,16+s*5.96f);
    }
    shell(basalt,{{-.504f,-.38f,.017f,.133f},{-.446f,-.401f,.031f,.197f},
      {-.286f,-.414f,.028f,.226f},{.287f,-.414f,.028f,.226f},
      {.458f,-.397f,.031f,.179f},{.493f,-.375f,.012f,.136f}},.51f);
    if(mid){
      for(float s:{-1.f,1.f}){
        inlay(steel,2.13f,2.87f,16+s*3.04f,16+s*3.58f);
        inlay(led,2.25f,2.75f,16+s*3.18f,16+s*3.44f,0,.0035f);
      }
      shell(basalt,{{-.551f,.318f,.006f,.078f},{-.395f,.324f,.027f,.116f},
        {.141f,.329f,.026f,.113f},{.223f,.338f,.014f,.084f}});
      for(int i=0;i<9;++i){
        float x=-.394f+.062f*i;
        vec3 p{x,.358f+x*.009f,0};
        rod(i==8?led:gun,p-right*.096f,p+right*.096f,.012f,.012f);
      }
      shell(frame,{{-.613f,-.208f,.089f,.139f},{-.598f,-.21f,.117f,.178f},
        {-.573f,-.21f,.126f,.187f}},.54f);
      for(int i=0;i<5;i++){
        vec3 p={-.612f,-.252f+.023f*i,0};
        rod(steel,p-right*.124f,p+right*.124f,.006f,.006f);
      }
      for(int i=0;i<5;i++){
        vec3 p={.12f-.064f*i,-.445f,0};
        rod(i==2?led:steel,p-right*.145f,p+right*.145f,.009f,.009f);
      }
    }
    for(float s:{-1.f,1.f}){
      vec3 z=right*s;
      // Rounded flush straps terminate in separately machined latches.
      float x=s*.357f;
      shell(frame,{{x-.073f,-.203f,.212f,.29f},{x-.058f,-.206f,.241f,.308f},
        {x+.058f,-.206f,.241f,.308f},{x+.073f,-.203f,.212f,.29f}},.49f);
      shell(paint,{{x-.046f,-.206f,.243f,.309f},{x-.037f,-.206f,.25f,.313f},
        {x+.037f,-.206f,.25f,.313f},{x+.046f,-.206f,.243f,.309f}},.5f);
      for(int k=0;k<2;k++){
        vec3 c=motor(type,s,k);
        duct(c,s,k);
        float a=c.x;
        shell(paint,{{a-.229f,.081f,.017f,.038f,.245f*s},
          {a-.138f,.091f,.059f,.086f,.318f*s},{a,.096f,.077f,.078f,.317f*s},
          {a+.145f,.089f,.053f,.085f,.32f*s},{a+.226f,.076f,.019f,.044f,.257f*s}});
        if(!mid)continue;
        float dir=k?-1.f:1.f;
        vec3 lock=z*.308f+vec3{dir*.357f,-.203f,0};
        vec3 skid=z*.32f+vec3{dir*.446f,-.473f,0};
        rod(gun,lock,skid,.032f,.024f);
        rod(steel,lock,lock+z*.035f,.073f,.069f,18);
        rod(basalt,lock+z*.035f,lock+z*.046f,.059f,.056f,18);
        rod(led,lock+z*.046f,lock+z*.05f,.046f,.045f,16);
        rod(gun,lock+z*.05f,lock+z*.056f,.036f,.029f,8);
        rod(gun,lock+up*.039f,vec3{a,.069f,s*.338f},.027f,.039f);
        if(fine){
          vec3 start=z*.339f+vec3{a,.071f,0};
          trace(copper,10,.011f,.011f,[&](float t){
            return lerpM(start,lock,t)+(z*.028f+fwd*(dir*.047f))*sinf(PI*t);
          },8);
          for(float b:{-1.f,1.f}){
            vec3 p=lock+fwd*(b*.062f);
            rod(nickel,p,p+z*.036f,.009f,.009f,8);
          }
          vec3 foot=skid+up*.02f;
          rod(gun,foot-fwd*.048f,foot+fwd*.048f,.031f,.031f,16);
        }
      }
      // Dual optical bars follow the same stations as the tinted visor.
      auto beam=[&](float t){
        if(t<.49f)return lerpM(vec3{.966f,.054f,.034f*s},vec3{.961f,.056f,.112f*s},t/.49f);
        if(t<.76f)return lerpM(vec3{.961f,.056f,.112f*s},vec3{.927f,.063f,.193f*s},(t-.49f)/.27f);
        return lerpM(vec3{.927f,.063f,.193f*s},vec3{.838f,.075f,.252f*s},(t-.76f)/.24f);
      };
      trace(shade,mid?16:6,.021f,.031f,beam,8);
      trace(ice,mid?16:6,.011f,.013f,[&](float t){
        return beam(t)+fwd*(.019f-.008f*t*t)+z*(.026f*t*t);
      });
      trace(red,mid?9:4,.013f,.015f,[&](float t){
        return vec3{-.902f+.059f*powf(t,4.f),.088f,s*(.023f+.211f*t)};
      });
      if(!mid)continue;
      trace(rubber,20,.022f,.022f,[&](float t){
        float q=t*2-1;
        return vec3{q*.62f,-.476f+.068f*powf(q*q,5),.32f*s};
      },fine?12:6);
      vec3 panel=z*.289f-up*.208f;
      shell(frame,{{-.235f,-.205f,.031f,.007f,.283f*s},{-.196f,-.205f,.06f,.013f,.287f*s},
        {.196f,-.205f,.06f,.013f,.287f*s},{.235f,-.205f,.031f,.007f,.283f*s}},.65f);
      for(int i=0;i<4;i++){
        vec3 p=panel+z*.012f+fwd*(.071f+.033f*i);
        rod(i==3?stripe:led,p-up*.023f,p+up*.023f+fwd*.013f,.009f,.009f);
      }
      if(fine){
        // Freight waybill bars and the return coupler on the rear deck.
        for(int i=0;i<14;i++){
          vec3 p=panel+z*.013f+fwd*(-.174f+.013f*i);
          rod(steel,p-up*.026f,p+up*.027f,i%3?.002f:.005f,i%3?.002f:.005f,5);
        }
        trace(rubber,14,.021f,.02f,[&](float t){
          return vec3{-.794f+.31f*t,.226f+.066f*sinf(t*PI),s*(.128f+.024f*t)};
        },10);
        for(int i=0;i<3;i++){
          vec3 p={.825f+.03f*i,.069f,s*(.245f-.016f*i)};
          orb(warm,p,{.009f,.021f,.009f});
        }
      }
    }
  }
};
} // namespace

void build(MB &m,int type,Detail lod,Piece part){
  Pen p(m,type,lod);
  switch(part){
    case HULL:
      if(type)p.patrol();else p.freight();
      p.yoke();
      break;
    case GIMBAL:p.head();break;
    case IMPELLER:case REVERSE:p.rotor(part==REVERSE);break;
    default:break;
  }
}
} // namespace HAL::DroneModels
