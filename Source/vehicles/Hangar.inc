struct Hangar {
  GpuMesh body[3], legs, cabin[2];
  static Finish lamp(unsigned c,float k=.74f){return S(c,M_GLOW,.22f,k);}
  static Finish metal(unsigned c,float r=.39f){return S(c,M_METAL,r,0,.42f);}
  // Cubic sections with shared normals. Rings taper independently in each
  // axis, so the deck, chines and nose flow into one continuous surface.
  struct Section { float x,y,w,h; };
  static void shell(MB &m,float z,std::vector<Section> q,int seg=36,int livery=-1){
    std::vector<Section> rings;
    for(int i=1;i<(int)q.size();i++){
      auto a=q[std::max(0,i-2)],b=q[i-1],c=q[i],d=q[std::min(i+1,int(q.size()-1))];
      float dx=c.x-b.x;
      for(int j=0;j<5;j++){
        float t=j*.2f;
        auto at=[&](float Section::*f){
          float l=(c.*f-a.*f)*dx/(c.x-a.x),r=(d.*f-b.*f)*dx/(d.x-b.x);
          return lerpM(b.*f,c.*f,t*t*(3-2*t))+t*(1-t)*((1-t)*l-t*r);
        };
        rings.push_back({b.x+t*dx,at(&Section::y),at(&Section::w),at(&Section::h)});
      }
    }
    rings.push_back(q.back());
    uint32_t base=(uint32_t)m.out->v.size();
    int last=int(rings.size())-1;
    for(int i=0;i<=last;i++)for(int j=0;j<=seg;j++){
      float t=TAU*j/seg,c=cosf(t),s=sinf(t);
      auto point=[&](int k){
        Section r=rings[std::max(0,std::min(k,last))];
        return vec3{r.x,r.y+r.h*c,z-r.w*s};
      };
      auto r=rings[i];
      vec3 n=norm(cross(point(i+1)-point(i-1),{0,-s*r.h,-c*r.w}));
      m.vert(point(i),n,{r.x,3*t});
    }
    m.grid(base,last,seg);
    if(livery<0)return;
    // Lay stencils onto the interpolated skin in section coordinates. The
    // normal offset stays constant around both the radome and the sidewall.
    for(float side:{-1.f,1.f}){
      auto point=[&](float x,float a,float lift){
        int i=1;while(i<last&&x>rings[i].x)i++;
        auto b=rings[i-1],c=rings[i];float t=sat((x-b.x)/(c.x-b.x));
        return vec3{x,lerpM(b.y,c.y,t)+(lerpM(b.h,c.h,t)+lift)*sinf(a),
                    side*(lerpM(b.w,c.w,t)+lift)*cosf(a)};
      };
      auto patch=[&](float x,float to,float a,float b,float slope,Finish f,float lift=.008f){
        int nx=std::max(1,int(ceilf((to-x)/.074f))),ny=std::max(1,int(ceilf((b-a)/.1f)));
        m.st=f;
        auto at=[&](int i,int j){float t=float(i)/nx;return point(lerpM(x,to,t),lerpM(a,b,float(j)/ny)+slope*t,lift);};
        for(int i=0;i<nx;i++)for(int j=0;j<ny;j++){
          vec3 a=at(i,j),b=at(i+1,j),c=at(i+1,j+1),d=at(i,j+1);
          if(side>0)m.quad(a,b,c,d);else m.quad(a,d,c,b);
        }
      };
      Finish ink=metal(livery?0x253343:0xe4ebe5),trim=metal(livery?0xeb4c21:0x1eebde),
             seam=metal(livery?0x899092:0x384556),night=metal(0x1d2c3c);
      if(livery==2){ink=metal(0xe4c077,.25f);trim=metal(0xdca252,.29f);seam=metal(0x444455,.42f);night=metal(0x11111a);}
      patch(3.13f,6.65f,-.35f,-.328f,.125f,seam);
      patch(5.33f,5.35f,-.23f,1.56f,0,seam);
      patch(6.6f,6.638f,-1.56f,1.56f,0,seam);
      patch(6.64f,6.71f,-.37f,.51f,0,trim);
      patch(4.79f,6.48f,.23f,.31f,-.27f,night);
      patch(4.79f,5.27f,.26f,.283f,-.078f,lamp(livery==2?0xffcf72:livery?0xff873e:0x6bfff1,.38f),.014f);
      patch(2.9f,3.54f,.43f,.57f,0,night);
      for(int k=0;k<6;k++)patch(2.93f+.096f*k,2.973f+.096f*k,.445f,.555f,.009f,trim,.014f);
      // The broadside reads the same from the port and starboard aprons.
      for(int n=0;n<2;n++){
        int digit=livery?(n?9:0):(n?7:2);
        int bits=digit==9?111:digit==0?63:digit==2?91:7;
        auto mark=[&](int bit,float x,float y,float w,float h){
          if(!(bits&(1<<bit)))return;
          float a=4.16f+side*(x-.35f+.372f*n),b=a+w*side;
          patch(std::min(a,b),std::max(a,b),y,y+h,0,ink);
        };
        mark(0,.01f,.476f,.254f,.06f);
        mark(1,.21f,.295f,.061f,.186f);
        mark(2,.21f,.035f,.061f,.203f);
        mark(3,.01f,-.016f,.254f,.061f);
        mark(4,0,.035f,.061f,.203f);
        mark(5,0,.295f,.061f,.186f);
        mark(6,.01f,.237f,.254f,.061f);
      }
    }

  }
  static void engine(MB &m,float z,float r){
    auto ring=[&](float x,float a,float b,float w,Finish f,bool end=false){
      m.st=f; m.cyl({x,2,z},{x-w,2,z},a*r,b*r,36,end);
    };
    ring(-5.83f,1.08f,1.03f,.59f,metal(0x273342));
    ring(-6.31f,1.05f,1.05f,.09f,metal(0xb4b3ad));
    ring(-6.4f,1.f,.87f,.62f,metal(0x444356));
    ring(-6.48f,.89f,.89f,.03f,metal(0x080e16),true);
    for(int k=0;k<24;k++){
      auto v=[&](float i,float x,float d){
        return vec3{x,2+r*d*cosf(TAU*i/24),z+r*d*sinf(TAU*i/24)};
      };
      m.st=metal(k%2?0x656271:0x85848a,.27f);
      m.quad(v(k,-6.42f,1.015f),v(k,-7.12f,.86f),v(k+.92f,-7.12f,.86f),v(k+.92f,-6.42f,1.015f));
      m.st=metal(0x2d3542);
      m.quad(v(k,-7.12f,.86f),v(k,-6.46f,.70f),v(k+1,-6.46f,.70f),v(k+1,-7.12f,.86f));
    }
  }
  static void build(MB &m,int type){
    const bool dart=type==0;
    Finish skin=metal(dart?0x637b91:0xd9d8c8,.36f), edge=metal(dart?0x344656:0x8e9ba8),
      spine=metal(0x1b2a3b,.3f),silver=metal(0xc8d7dc,.29f),shadow=metal(0x080f19,.29f),
      paint=metal(dart?0x17cfd3:0xff5523),hot=lamp(dart?0x6efaff:0xff7134,.57f);
    if(type==2){
      skin=S(0x242530,M_METAL,.24f,0,.68f);edge=metal(0x343448,.32f);spine=metal(0x111221,.28f);
      paint=S(0xe0b359,M_METAL,.21f,.04f,.78f);hot=lamp(0xffcc66,.44f);
    }
    m.st=skin;
    if(dart) shell(m,0,{{-6.92f,2.1f,.03f,.04f},{-5.8f,2.12f,.74f,.38f},{-3,2.1f,1.22f,.77f},{.4f,2.05f,1.49f,.95f},{2.5f,2.08f,1.1f,.84f},{4.25f,2.15f,.79f,.69f},{5.9f,2.1f,.64f,.56f},{7.4f,1.99f,.4f,.35f},{8.9f,1.82f,.012f,.012f}},48,0);
    else shell(m,0,{{-6,2,.81f,.81f},{-4.9f,2,1.11f,1},{-2.6f,2,1.59f,1.05f},{0,2.01f,1.72f,1.04f},{2.7f,2.09f,1.25f,.92f},{4.4f,2.06f,.94f,.78f},{5.9f,2.02f,.75f,.63f},{7.5f,1.99f,.36f,.32f},{8.22f,1.93f,.016f,.016f}},48,type);
    m.st=edge;
    shell(m,0,{{-5.6f,2.41f,.08f,.1f},{-2.7f,2.66f,.49f,.4f},{1.4f,2.85f,.68f,.42f},{4,2.66f,.39f,.21f}});
    // Canopy sill, metal bows and smoked, high-gloss bubble.
    m.st=spine;
    shell(m,0,{{1.1f,2.84f,.3f,.14f},{2.6f,2.88f,.72f,.24f},{4.5f,2.77f,.68f,.19f},{6.35f,2.52f,.16f,.08f}});
    m.st=S(dart?0x16465b:0x513a39,M_METAL,.075f,0,.99f);
    shell(m,0,{{1.64f,2.96f,.23f,.09f},{2.69f,2.95f,.6f,.49f},{4.1f,2.85f,.64f,.74f},{4.8f,2.81f,.58f,.67f},{5.65f,2.74f,.39f,.28f},{6.07f,2.6f,.12f,.04f}});
    for(int k=0;k<2;k++){
      auto bow=[&](float a){return k?vec3{4.8f,2.81f+.676f*cosf(a),.588f*sinf(a)}:vec3{2.69f,2.95f+.5f*cosf(a),.61f*sinf(a)};};
      m.st=spine;
      for(int n=-12;n<12;n++)m.cyl(bow(n*.128f),bow((n+1)*.128f),.032f,.032f,8,false);
    }
    if(!dart)engine(m,0,.82f);
    for(float side:{-1.f,1.f}){
      auto P=[&](float x,float y,float z){return vec3{x,y,z*side};};
      // Shoulder air intakes, splitter plates, recessed fan, serrated nozzle.
      m.st=edge;
      float z=dart?1.03f:1.26f;
      if(dart){
        shell(m,z*side,{{-6,2,.73f,.73f},{-4.4f,2,.83f,.84f},{-.2f,1.97f,.92f,.8f},{1.9f,1.93f,.7f,.63f},{2.45f,1.91f,.6f,.54f}});
        engine(m,z*side,.69f);
      }else shell(m,z*side,{{-4.83f,2,.1f,.13f},{-2.6f,2,.65f,.59f},{.4f,1.93f,.87f,.72f},{2.7f,1.81f,.65f,.59f}});
      float lip=dart?2.45f:2.7f,cy=dart?1.91f:1.81f;
      m.st=shadow; m.cyl(P(lip-.36f,cy,z),P(lip,cy,z),.51f,.545f,28);
      m.st=spine; m.cyl(P(lip,cy,z),P(lip+.13f,cy,z),.54f,.56f,32,false);
      m.st=metal(0x354251); m.cyl(P(lip,cy,z),P(lip+.075f,cy,z),.17f,.07f,16);
      for(int i=0;i<15;i++){
        float a=i*TAU/15;
        m.cyl(P(lip+.01f,cy+.14f*sinf(a),z+.14f*cosf(a)),P(lip+.01f,cy+.48f*sinf(a+.16f),z+.48f*cosf(a+.16f)),.018f,.035f,5,false);
      }
      m.st=paint; m.cyl(P(lip+.11f,cy,z),P(lip+.155f,cy,z),.564f,.564f,32,false);
      // A sectioned airfoil. The livery, hinges and trailing controls are
      // cuts in the parametrized surface, with no floating decals.
      auto wing=[&](vec3 a,vec3 b,vec3 c,vec3 d,float thick,int style){
        auto at=[&](float u,float v,float top){
          vec3 q=lerpM(lerpM(a,b,u),lerpM(d,c,u),v);
          q.y+=top*thick*(1-.64f*u)*(.09f+2.55f*sqrtf(v)*(1-v));
          return q;
        };
        float U[]={0,.33f,.336f,.62f,.72f,.755f,.77f,.86f,.87f,.975f,1};
        float V[]={0,.025f,.055f,.13f,.28f,.48f,.64f,.72f,.733f,.94f,1};
        for(int i=0;i<10;i++)for(int j=0;j<10;j++){
          float u=U[i],v=V[j],p=U[i+1],q=V[j+1];
          m.st= j==0?edge : i==9?spine : j==7|| (i==1&&j>=7)?spine : (style && (i==4||i==6))?paint :
                (i==5 || (j>=8&&i<4))?edge : i==8?spine:skin;
          for(float t:{-1.f,1.f}){
            vec3 A=at(u,v,t),B=at(p,v,t),C=at(p,q,t),D=at(u,q,t);
            if(side*t>0)m.quad(A,D,C,B); else m.quad(A,B,C,D);
          }
          if(!j||j==9||i==9){
            m.st=edge;
            auto cap=[&](float x,float y,float X,float Y){
              vec3 a=at(x,y,1),b=at(X,Y,1),c=at(X,Y,-1),d=at(x,y,-1);
              m.quad(a,b,c,d); m.quad(d,c,b,a);
            };
            if(!j)cap(u,0,p,0);
            if(j==9)cap(u,1,p,1);
            if(i==9)cap(1,v,1,q);
          }
        }
      };
      float tip=dart?-2.64f:-3.86f,span=dart?5.84f:6.14f;
      wing(P(dart?3.4f:3.85f,2.27f,.6f),P(tip+1.12f,2.08f,span),P(tip-.64f,2.08f,span),P(dart?-4.24f:-5.68f,2.12f,.65f),.224f,1);
      if(dart)wing(P(-3.64f,2.13f,1.38f),P(-6.14f,2.26f,3.54f),P(-7.3f,2.26f,3.54f),P(-6.39f,2.13f,1.37f),.118f,0);
      else wing(P(4.62f,2.34f,.78f),P(3.12f,2.45f,2.8f),P(2.46f,2.45f,2.8f),P(2.61f,2.34f,.78f),.085f,0);
      m.st=spine; m.cyl(P(tip-1,2.08f,span),P(tip+1.62f,2.08f,span),.094f,.069f,12);
      m.st=lamp(side>0?0x27ffa7:0xff2439); m.ball(P(tip+1.4f,2.09f,span),{.23f,.085f,.085f});
      m.st=hot;m.cyl(P(tip-.83f,2.09f,span),P(tip-.51f,2.09f,span),.1f,.1f,12);
      // Vents following the upper engine cowl.
      if(dart)for(int j=0;j<6;j++){
        float x=-4.25f+j*.19f;
        m.st=spine;m.ball(P(x,2.836f,1.07f),{.062f,.022f,.26f},12,6);
      }
      if(!dart && side<0)continue;
      // Canted stabilizers. Tapered cross section, rudder, colour bands.
      auto fin=[&](float u,float v,float t){
        float z=dart?1.06f+1.18f*u:0;
        return P(lerpM(lerpM(-2.11f,-6.17f,v),lerpM(-5.3f,-6.65f,v),u),
                 2.45f+u*(dart?2.65f:3.27f),z+t*(.145f-.095f*u)*(.14f+3.3f*v*(1-v)));
      };

      if(type==2)for(float face:{-1.f,1.f}){
        // The Hours' insignia follows the taper on both sides of the fin.
        auto stripe=[&](float u,float v,float u1,float v1){
          vec3 a;
          m.st=paint;
          for(int k=0;k<=8;k++){
            float t=k/8.f;
            vec3 p=fin(lerpM(u,u1,t),lerpM(v,v1,t),face)+vec3{0,0,.013f*face};
            if(k)m.cyl(a,p,.022f,.022f,6,false);
            a=p;
          }
        };
        for(float a:{.26f,.56f})stripe(.49f,a,.69f,.82f-a);
        for(float u:{.49f,.69f})stripe(u,.23f,u,.59f);
      }
      float U[]={0,.24f,.37f,.425f,.74f,.775f,.88f,.95f,1},V[]={0,.08f,.23f,.44f,.67f,.715f,.735f,.96f,1};
      for(int i=0;i<8;i++)for(int j=0;j<8;j++){
        float u=U[i],v=V[j],p=U[i+1],q=V[j+1];
        m.st=i==7?hot:i==5||i==2?paint:j==5||j==0?spine:j>5?edge:i>=3?spine:skin;
        for(float t:{-1.f,1.f}){
          vec3 a=fin(u,v,t),b=fin(p,v,t),c=fin(p,q,t),d=fin(u,q,t);
          if(t*side>0)m.quad(a,b,c,d);else m.quad(d,c,b,a);
        }
        auto close=[&](float x,float y,float X,float Y){
          vec3 a=fin(x,y,1),b=fin(X,Y,1),c=fin(X,Y,-1),d=fin(x,y,-1);
          m.quad(a,b,c,d);m.quad(d,c,b,a);
        };
        if(i==7)close(1,v,1,q);
        if(!j)close(u,0,p,0);
        if(j==7)close(u,1,p,1);
      }
      for(float t:{-1.f,1.f})for(float v:{.245f,.385f,.525f}){
        m.st=silver;
        m.cyl(fin(.51f,v,t*1.04f),fin(.665f,v+.074f,t*1.04f),.023f,.023f,7);
      }
    }
  }
  static void gear(MB &m){
    for(int i=-1;i<=1;i++){
      float x=i?-1.57f:4.71f,z=1.38f*i,r=i?.385f:.29f;
      vec3 a{x,r,z},b{x-.29f,1.5f,z*.73f},o{x+.42f,1.44f,z*.72f};
      m.st=metal(0xc9d1d6,.22f);m.cyl(a,b,.073f,.094f,10);m.cyl(a,o,.04f,.04f,9);
      m.st=metal(0x434d5b);m.cyl(lerpM(a,b,.56f),b,.107f,.14f,12);
      m.st=S(0x191c23,M_RUBBER,.81f);
      m.cyl(a-vec3{0,0,.125f},a+vec3{0,0,.125f},r,r,28);
      for(float t:{-1.f,1.f}){
        vec3 h{0,0,t};
        m.st=metal(0xa6b1b8);m.cyl(a+h*.125f,a+h*.139f,r*.58f,r*.5f,18);
        m.st=metal(0x252939);m.cyl(a+h*.14f,a+h*.15f,r*.34f,r*.3f,12);
        m.st=metal(0xcdceba);m.cyl(a+h*.15f,a+h*.17f,.06f,.06f,12);
      }
    }
  }
  // Geometry measured from the pilot eye. The bow, glareshield and console
  // move with the aircraft when the player looks through the side windows.
  static void interior(MB &m,int kind){
    Finish base=metal(0x121b25), rim=metal(0x384556),dim=metal(0x222f3b), glass=metal(0x081821),
       glow=lamp(kind?0xffab5b:0x55ffe0,.48f),aux=lamp(0x85e2ff,.53f);
    m.X=mTrans({.268f,.032f,0});
    m.st=base; m.roundBox({.76f,-.572f,0},{.24f,.276f,.54f},.047f);
    m.st=rim;m.roundBox({.71f,-.31f,0},{.24f,.029f,.53f},.025f);
    m.st=dim;m.roundBox({.78f,-.289f,0},{.25f,.025f,.244f},.024f);
    for(float side:{-1.f,1.f}){
      auto P=[&](float x,float y,float z){return vec3{x,y,z*side};};
      auto rail=[&](float t){return P(.57f-.11f*cosf(t),-.123f+.531f*cosf(t),.617f*sinf(t));};
      for(int j=0;j<28;j++){
        vec3 a=rail(.072f*j),b=rail(.072f*(j+1));
        m.st=base;m.cyl(a,b,.032f,.032f,10,false);
        m.st=rim;m.cyl(a-vec3{.026f,0,0},b-vec3{.026f,0,0},.011f,.011f,9,false);
        if(j%4==0)m.ball(a-vec3{.034f,0,0},{.007f,.007f,.007f},8,5);
      }
      m.st=dim;m.cyl(P(-.65f,-.35f,.62f),P(1.34f,-.33f,.51f),.078f,.066f);
      m.st=base;m.roundBox(P(.475f,-.425f,.343f),{.05f,.117f,.154f},.02f);
      m.st=rim;m.roundBox(P(.455f,-.318f,.34f),{.031f,.016f,.134f},.012f);
      for(int j=0;j<7;j++){
        m.st=j==1||j==5?glow:dim;
        m.box(P(.423f,-.319f,.238f+.034f*j),{.005f,.006f,.012f});
      }
      m.st=glass;m.roundBox(P(.424f,-.422f,.34f),{.006f,.075f,.119f},.005f);
      for(int j=0;j<10;j++){
        float h=.022f+.02f*sinf(j*1.22f+side);
        m.st=j==8?glow:aux;m.box(P(.417f,-.45f+h,.25f+.02f*j),{.002f,h,.005f});
      }
      m.st=rim; m.cyl(P(.77f,-.28f,.186f),P(.81f,-.143f,.212f),.02f,.011f,10);
      m.st=glow;m.cyl(P(.81f,-.143f,.212f),P(.81f,-.143f,.184f),.004f,.004f,6);
      m.st=dim;m.roundBox(P(.49f,-.247f,.407f),{.05f,.034f,.101f},.013f);
      for(int j=0;j<4;j++){
        m.st=(j==kind+1)?glow:glass;m.box(P(.439f,-.248f,.349f+.038f*j),{.003f,.012f,.014f});
      }
    }
    m.st=rim;
    for(int k=-4;k<=4;k++)m.roundBox({.638f,-.255f,k*.034f},{.104f,.006f,.009f},.004f);
    for(float side:{-1.f,1.f}){
      for(int i=0;i<5;i++){
        vec3 p{.55f,-.284f,side*(.258f+i*.052f)};
        m.st=base;m.cyl(p,p+vec3{0,.008f,0},.016f,.016f,12);
        m.st=rim;m.cyl(p+vec3{0,.008f,0},p+vec3{0,.016f,0},.011f,.011f,9);
      }
    }
    m.st=base;m.roundBox({.515f,-.397f,0},{.035f,.09f,.179f},.016f);
    m.st=glass;m.box({.478f,-.394f,0},{.004f,.073f,.15f});
    for(int i=-10;i<=10;i++){
      m.st=i%5?aux:glow;
      m.box({.471f,-.363f,.013f*i},{.002f,i%5?.005f:.012f,.0018f});
    }
    m.X=mat4();
  }
  void prepare(){
    Mesh m;MB b(&m);
    for(int i:{0,1}){
      m.clear(); build(b,i); body[i].upload(m);
      m.clear(); interior(b,i); cabin[i].upload(m);
    }
    m.clear(); build(b,2); body[2].upload(m);
    m.clear(); gear(b); legs.upload(m);
  }
  static vec3 seat(){return {4.34f,3.21f,0};}
  void draw(MB &b,const Snap &s,const View &v,bool inside){
    for(int i=0;i<7;i++){
      auto j=jetBerth(i);
      if(i==s.jet || len2(j.pos-v.eye)>630*630)continue;
      mat4 x=mAt(j.pos,j.yaw);
      R.inst(&body[(i==3 && (LCLine::mission==20 || LCLine::mission==21))?2:j.kind],x);
      if(len2(j.pos-v.eye)<210*210)R.inst(&legs,x);
    }
    if(s.jet<0)return;
    if(LCLine::flying())LCLine::drawAir(b,s,v);
    auto j=jetBerth(s.jet);
    mat4 x=jetFrame(s);
    if(inside){
      mat4 dash=x*mTrans(seat());
      R.inst(&cabin[j.kind],dash);
      MB m=b; m.X=dash;
      // Engine spool and airbrake indicators sit on the console, not the HUD.
      for(int i=0;i<21;i++){
        m.st=i<21*s.thrust?lamp(i>17?0xff8440:0x42ffbc,.38f):metal(0x132937);
        m.box({.732f,-.373f,(i-10)*.0128f},{.003f,.012f,.004f});
      }
      return;
    }
    R.inst(&body[j.kind],x);
    if(s.gear>.015f)R.inst(&legs,x*mTrans({0,1.47f*(1-s.gear),0}));
    MB m=b; m.X=x;
    float power=s.thrust;
    for(int k=0;k<(j.kind?1:2);k++){
      float z=j.kind?0:k?1.03f:-1.03f,r=j.kind?.82f:.69f;
      // Ceramic nozzle interior with a dark turbine hub, an annular flame
      // holder and separate hot core. Keep the vanes visible at idle.
      vec3 a{-6.89f,2,z},d{-1,0,0};
      unsigned warm=power>.83f?0x4ab6ff:0xff6a23;
      float ext=std::max(0.f,power-.77f)*4.3f;
      auto ring=[&](float i,float radius,float depth){
        return a+vec3{-depth,r*radius*cosf(TAU*i/32),r*radius*sinf(TAU*i/32)};
      };
      for(int n=0;n<32;n++){
        m.st=lamp(warm,.13f+.55f*power);
        m.quad(ring(n,.74f,.042f),ring(n,.615f,.01f),ring(n+1,.615f,.01f),ring(n+1,.74f,.042f));
        m.st=n%2?metal(0x413a44):metal(0x22232b);
        m.quad(ring(n,.61f,.014f),ring(n+.68f,.61f,.014f),ring(n+2.68f,.26f,.061f),ring(n+2,.26f,.061f));
      }
      m.st=lamp(warm,.07f+power*.4f);
      m.cyl(a-d*.1f,a-d*.03f,.64f*r,.64f*r,32);
      m.st=metal(0x362936);m.cyl(a,a+d*.097f,.28f*r,.184f*r,22);
      m.st=lamp(warm,.16f+.64f*power);m.cyl(a+d*.1f,a+d*.11f,.133f*r,.137f*r,16);
      if(ext>.01f){
        m.st=lamp(0x83deff,.48f);
        m.cyl(a+d*.123f,a+d*.27f,r*.67f*ext,r*.56f*ext,24);
        m.st=lamp(0x348bff,.34f);
        m.cyl(a+d*.27f,a+d*(.28f+ext*(.66f+.09f*sinf(s.t*69))),r*.57f*ext,r*.18f*ext,24);
      }
      if(power>.27f)R.lights.push_back({xform(x,a+d*.44f),(power>.83f?rgb(0x489bff):rgb(0xff7540))*(power*6),3.7f,{},0});
    }
    if(fmodf(s.t,1.12f)<.095f){
      m.st=lamp(0xedfeff,1);
      for(float z:{-1.f,1.f})m.ball({j.kind?-4.85f:-3.63f,2.1f,z*(j.kind?6.14f:5.84f)},{.114f,.114f,.114f},9,6);
    }
  }
};
static Hangar hangar;
