// District artworks are made of open luminous ribs. They have no solid
// silhouette, so passers-by and moving headlights show through them.
static int visible=0,vertices=0;
struct Loom {
  MB m;
  Finish a,b,c;
  float t,w;
  bool fine;
  static vec3 polar(float r,float angle,float y=0){return {r*cosf(angle),y,r*sinf(angle)};}
  void bead(vec3 p,float r,Finish dye){
    m.st=dye;m.ball(p,{r,r,r},fine?8:6,fine?5:3);
  }
  // Parallel transport along a curve: joined rings, no per-segment caps.
  template<class Fn> void line(int seg,float radius,Finish dye,Fn path){
    m.st=dye;
    const int steps=fine?seg:std::max(3,(seg+1)/2);
    auto first=(uint32_t)m.out->v.size();
    vec3 last=path(0),p=last,side{0,1,0};
    for(int i=0;i<=steps;i++){
      vec3 next=i<steps?path((i+1.f)/steps):p;
      vec3 d=norm(next-last);
      if(fabsf(dot(d,side))>.97f)side=fabsf(d.x)<.8f?vec3{1,0,0}:vec3{0,0,1};
      vec3 front=norm(cross(d,side)); side=cross(front,d);
      for(vec3 n:{side,-front,-side,front,side})m.vert(p+n*radius,n,{});
      last=p;p=next;
    }
    m.grid(first,steps,4);
  }
  void ring(float r,float start,float span,float y,float width,Finish dye){
    line(6+int(5*span),width,dye,[&](float x){return polar(r,start+span*x,y);});
  }
  void base(){
    // Flush brass and carbon inlay. Fine optical apertures stay below the
    // boot sole. Broken arcs rotate independently as the picture opens.
    m.st=S(0x151f2d,M_METAL,.24f,0,.79f);
    m.cyl({0,-.013f,0},{0,.012f,0},.468f,.442f,32);
    m.st=S(0x647384,M_METAL,.19f,0,.86f);
    m.cyl({0,.012f,0},{0,.016f,0},.367f,.355f,32);
    m.st=S(0x0b1626,M_METAL,.14f,0,.68f);
    m.cyl({0,.016f,0},{0,.021f,0},.326f,.304f,32);
    ring(.23f,0,TAU,.024f,.012f,a);
    for(int i=0;i<3;i++){
      float turn=i*TAU/3+.36f*t;
      ring(.406f,turn,1.66f,.018f,.012f,b);
      if(fine){
        ring(.56f+.09f*w,-turn,.91f,.025f,.008f,c);
        bead(polar(.139f,turn,.028f),.024f,c);
      }
    }
    // A sparse column of rising samples rather than an opaque light cone.
    int n=fine?23:9;
    for(int j=0;j<n;j++){
      float q=fmodf(.45f*t+j*.61803f,1.f),turn=j*2.39f+.67f*t;
      float r=.068f+(.2f+.18f*w)*q;
      vec3 p=polar(r,turn,.07f+q*2.04f);
      m.st=j%3?b:a;m.cyl(p,p+vec3{0,.023f+.067f*q,0},.009f,.003f,4,false);
    }
  }
  void carp(){
    // The undulation travels down the spine, with a much longer excursion
    // at the forked tail. The paired fins trail behind the shoulder.
    float phase=t*3.1f;
    auto back=[&](float u){
      return vec3{.95f-1.95f*u,.072f*sinf(phase*.54f-4*u),(.044f+u*u*.43f)*sinf(phase-u*5.2f)};
    };
    auto scale=[&](float u){
      return .048f+.29f*sqrtf(std::max(0.f,sinf(PI*u)))*(1.12f-.95f*u);
    };
    auto skin=[&](float u,float v){float r=scale(u);return back(u)+vec3{0,r*cosf(v),.77f*r*sinf(v)};};
    int N=fine?17:9;
    for(int j=0;j<N;j++){
      float f=(j+.21f)/N;
      line(15,.008f,j%5==1?b:a,[&](float x){return skin(f,TAU*x);});
    }
    for(int j=0;j<6;j++)line(24,.009f,j%3?c:a,[&](float f){return skin(f,j*TAU/6);});
    for(float side:{-1.f,1.f}){
      bead(skin(.12f,side*1.25f),.047f,c);
      for(int k=0;k<5;k++){
        float f=k*.25f;
        line(10,.011f,k==4?c:b,[&](float u){
          return back(1)+vec3{-(.20f+.26f*f)*u,side*u*(.055f+.37f*f),u*.31f*sinf(phase-5.3f-u*1.1f)};});
        line(10,.008f,k==0?c:a,[&](float u){
          return skin(.22f+.16f*f,side*1.95f)+vec3{-.32f*u,-.15f*u+.06f*sinf(phase+u*3)*u,side*.44f*u*(1-.59f*f)};});
      }
      line(12,.007f,b,[&](float x){return back(.02f)+vec3{.08f*sinf(5*x)-.17f*x,-.04f-x*.14f,side*(.018f+x*.45f)};});
    }
  }
  void manta(){
    auto wing=[&](float u,float v){
      float s=fabsf(v),span=1-s*s;
      float y=.43f*s*s*sinf(2.28f*t-2.8f*s-u*.83f);
      return vec3{.72f-1.36f*u*span-.93f*s*s,.17f*(1-v*v)*sinf(PI*u)+y,1.36f*v};
    };
    int n=fine?12:7;
    for(int i=0;i<=n;i++)line(32,.01f,i==0||i==n?c:i%3?a:b,[&](float x){return wing(float(i)/n,2*x-1);});
    for(int i=-6;i<=6;i++)line(10,.007f,i%2?b:c,[&](float x){return wing(x,i*.15f);});
    line(18,.014f,a,[&](float u){return wing(1,0)+vec3{-1.06f*u,.14f*u*u,.24f*u*sinf(2*t-4*u)};});
    for(float s:{-1.f,1.f}){
      bead(wing(.12f,.18f*s),.053f,c);
      line(12,.026f,b,[&](float x){return wing(0,.22f*s)+vec3{.29f*x,.081f*sinf(x*PI),.076f*s*sinf(x*TAU)};});
    }
  }
  void jelly(){
    float breath=.5f+.5f*sinf(2.43f*t);
    auto cap=[&](float u,float v){
      float l=u*1.86f;
      return polar(sinf(l)*(.51f+.13f*breath+.023f*sinf(10*v+2*l)),v,.4f+cosf(l)*(.57f-.13f*breath));
    };
    int n=fine?16:10;
    for(int i=0;i<n;i++){
      float k=TAU*i/n;
      line(12,.009f,i%2?a:b,[&](float u){return cap(u,k);});
      line(19,i%2?.007f:.012f,i%3?a:c,[&](float u){
        float s=u*(1.09f+.23f*sinf(k*4)+.09f*sinf(2*t+k));
        return cap(1,k)+polar(.115f*sinf(s*7-t*2)-u*.3f,k+.41f*s,-s)+vec3{.17f*u*cosf(t*2-s*4),0,0};});
    }
    for(float u:{.24f,.46f,.68f,.84f,.96f,1.f})line(38,.013f,u>.9f?c:b,[&](float x){return cap(u,x*TAU);});
    for(int j=0;j<6;j++)bead(polar(.224f,j*TAU/6,.27f+.09f*breath),.064f,a);
  }
  void flower(bool moth){
    // Curved petals unfold around two staggered whorls. The moth uses
    // mirrored fore- and hindwings, beating out of phase along the tips.
    int n=moth?4:12;
    for(int i=0;i<n;i++){
      auto leaf=[&](float u,float v){
        float e=sinf(PI*u)*v, bend=.051f*e*e;
        if(moth){
          float s=i&1?1.f:-1.f;
          bool high=i<2;
          float flap=.42f+.53f*sinf(3.43f*t-.97f*u+(high?0:.62f));
          float r=(high?1.13f:.81f)*u+.22f*e;
          return vec3{r*s*cosf(flap),u*(high?.88f:-.61f)+(high?-.37f:.30f)*e,r*sinf(flap)-bend};
        }
        float turn=i*TAU/6+(i>=6?.5236f:0);
        float pitch=.27f+.17f*cosf(1.7f*t-.76f*u)+.42f*(i>=6)+.52f*(1-w);
        float r=u*(i>=6?.85f:1.21f);
        return polar(.035f+r*cosf(pitch),turn,r*sinf(pitch)-.52f+bend-.16f*sinf(PI*u))
          +polar(.265f*e,turn+PI*.5f);
      };
      int nV=moth?7:3;
      for(int j=0;j<nV;j++){
        float f=j*2.f/(nV-1)-1;
        line(14,.010f,j==0?c:j==nV-1?b:a,[&](float u){return leaf(u,f);});
      }
      if(moth||fine)for(float k:{.44f,.69f})line(6,.008f,b,[&](float x){return leaf(k+.055f*sinf(PI*x),2*x-1);});
      bead(leaf(.82f,0),moth?.058f:.032f,c);
    }
    if(moth){
      for(int k=0;k<8;k++)bead({0,.263f-.074f*k,0},.069f-.003f*k,b);
      for(float s:{-1.f,1.f})line(12,.009f,c,[&](float x){return vec3{.19f*s*x*x,.24f+.28f*x,.12f*x};});
    }else{
      for(int k=0;k<9;k++){
        float f=k*TAU/9;
        auto point=[&](float x){return polar(.22f*x*x,f,.63f*x-.44f);};
        line(7,.009f,b,point);bead(point(1),.044f,c);
      }
    }
  }
  void orbit(bool forge){
    auto old=m.X;
    if(forge){
      for(int i=0;i<13;i++){
        float theta=TAU*i/13+.67f*t;
        for(int edge=0;edge<3;edge++)line(14,.012f,edge==2?c:edge?b:a,[&](float u){
          float r=.223f+u*(.74f+.095f*sinf(2*t+theta*3));
          return polar(r,theta+u*.85f+.12f*edge,-.25f+.45f*u+.24f*cosf(u*PI+.5f*edge+t*1.3f));});
      }
    }
    for(int i=0;i<4;i++){
      float ang=i*1.23f+t*(.21f+i*.049f),radius=forge?.77f+.082f*i:.42f+i*.24f;
      m.X=old*mYaw(ang)*mQuat(qaxis({1,0,0},(forge?.19f:.91f)*sinf(ang+i*.35f)));
      ring(radius,.36f*t,TAU-.35f,0,.011f,i%2?a:b);
      if(!forge){
        float pos=t*(.98f-.153f*i)+i*2.36f;
        vec3 planet=polar(radius,pos);
        bead(planet,.052f+.021f*i,i%2?c:b);
        if(i==2){m.X=m.X*mTrans(planet)*mQuat(qaxis({0,0,1},.53f));ring(.174f,0,TAU,0,.008f,c);}
      }else for(int k=0;k<10;k++)bead(polar(radius,k*TAU/10),.018f,c);
    }
    m.X=old;
    bead({},.14f+.034f*w,c);
    for(int k=0;k<7;k++){
      m.X=old*mYaw(k*PI/7)*mQuat(qaxis({1,0,0},PI*.5f));
      ring(.21f,0,TAU,0,.008f,a);
    }
    m.X=old;
  }
  void figure(const Site &s,float range){
    vec3 u{0,1,0};
    mat4 root=m.X;
    base();
    float yaw=.40f*t+.36f*sinf(t*.54f);
    float h=2.76f+.135f*sinf(t*1.62f)+.28f*w;
    m.X=root*mAt(u*h,yaw)*mScale(.73f+.22f*w);
    switch(s.form){
      case CARP:carp();break;
      case MANTA:manta();break;
      case BROOD:jelly();break;
      case MOTH:flower(true);break;
      case LOTUS:flower(false);break;
      case CLOCK:case FOUNDRY:
        m.X=m.X*mQuat(qaxis({1,0,0},1.06f+.32f*sinf(.72f*t)));
        orbit(s.form==FOUNDRY);break;
    }
    if(range<37){
      auto &k=R.light(s.p+u*1.72f,rgb(programs[s.district].core)*((.9f+.65f*w)*smooth(37,25,range)),4.36f);
      k.air=.11f;
    }
  }
};
static void draw(MB &b,const Snap &s,const View &v){
  visible=vertices=0;
  auto before=b.out->v.size();
  for(int id:nearby){
    auto &site=atlas[id]; vec3 d=site.p+vec3{0,2.1f,0}-v.eye;
    float dist=len(d);
    if(dist>=81 || dot(d,norm(v.at-v.eye))<.32f*dist-3.f) continue;
    if(dist>15&&!W.clear(v.eye,site.p+vec3{0,2.65f,0}))continue;
    auto &palette=programs[site.district];
    float q=smooth(81,58,dist);
    float rise=smooth(12,3,len(s.pos-site.p));
    float glow=id==success?smooth(0,1.75f,flash):0;
    float power=q*(.36f+rise*.17f+.21f*glow);
    Loom mesh{b,S(palette.core,M_GLOW,.31f,power),S(palette.edge,M_GLOW,.38f,power*.76f),
      S(0xc9faff,M_GLOW,.36f,power*.81f),s.t+site.phase,rise+.35f*glow,dist<30};
    mesh.m.X=mAt(site.p,Life::toYaw(site.along));
    mesh.figure(site,dist);
    if(id==success&&flash>0){
      mesh.m.X=mTrans(site.p);float pulse=1-flash/2.f;
      mesh.ring(.31f+1.12f*pulse,0,TAU,.04f+pulse*3.91f,.018f*(1-pulse),mesh.c);
    }
    ++visible;
  }
  vertices=int(b.out->v.size()-before);
}
