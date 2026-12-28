// All field pieces are built once. Their mounting frames follow the live
// skeleton or its replayed pose, including when a wearer falls.
namespace WatchKit {
enum Cut { Officer, Visor, Entry, Runner, Breaker, Chief };
struct Bench {
  MB m;
  explicit Bench(Mesh &mesh):m(&mesh){}
  Finish gasket=S(0x10121a,M_RUBBER,.52f),metal=S(0x62697c,M_METAL,.24f,0,.68f),
      pearl=S(0xcedce8,M_METAL,.27f,0,.51f),lens=S(0x081323,M_METAL,.11f,0,.94f),
      shell,led;
  void tool(int cut){
    shell=S(cut>=Runner?0x191922:cut==Entry?0x243b59:0x1d2b45,M_METAL,.31f,0,.62f);
    led=S(cut==Chief?0xffead9:cut>=Runner?0xff1839:0x68eaff,M_GLOW,.19f,.44f);
  }
  void rod(Finish f,vec3 p,vec3 q,float r,float end=0,int n=10){
    m.st=f;m.cyl(p,q,r,end>0?end:r,n);
  }
  void block(Finish f,vec3 p,vec3 r,float e=.005f){
    m.st=f;m.roundBox(p,r,std::min(e,.81f*std::min({r.x,r.y,r.z})));
  }
  void pad(Finish f,vec3 p,vec3 r){m.st=f;m.ball(p,r,20,12);}
  void head(int type,int lod){
    tool(type);
    const bool sealed=type>=Entry,elite=type>=Runner,heavy=type==Breaker,chief=type==Chief;
    // Compound visor, lower ceramic respirator, edge seal and skull cap.
    auto arc=[&](float a,float y,float off){
      float crown=sqrtf(std::max(.04f,1.f-std::pow((y-.014f)/.172f,2.f)));
      return vec3{-.007f+cosf(a)*(.127f*crown+off+.018f*(1.f-sat(fabsf(y+.036f)*13))),
             y,.103f*sinf(a)*(crown+.075f)+off*sinf(a)};
    };
    auto segment=[&](Finish f,float lo,float hi,float a,float b,float extra,float cant){
      auto point=[&](float h,float u){
        float ang=lerpM(a,b,u);
        return arc(ang,lerpM(lo,hi,h)+cant*std::min(1.f,fabsf(ang)),extra+.0025f*sinf(h*PI));
      };
      lcPanel(m,lod?3:7,lod?10:26,point,f,1,{.28f,hi-lo},&gasket);
    };
    if(sealed){
      pad(gasket,{-.011f,.009f,0},{.119f,.15f,.101f});
      pad(shell,{-.023f,.057f,0},{.126f,.105f,.111f});
      segment(shell,.031f,.149f,-PI,PI,.006f,.009f);
      segment(lens,-.065f,.052f,-1.64f,1.64f,.011f,.011f);
      segment(shell,-.134f,-.046f,-1.70f,1.70f,.013f,.024f);
      segment(metal,-.115f,-.109f,-1.58f,1.58f,.017f,.023f);
      for(float o:{-1.f,1.f}){
        float half=heavy?.58f:chief?.84f:1.04f;
        segment(led,heavy?-.012f:.001f,heavy?.012f:.010f,std::min(.012f*o,half*o),std::max(.012f*o,half*o),.017f,chief?.024f:.01f);
        if(chief||heavy)segment(shell,.047f,.120f,o<0?-.92f:.12f,o<0?-.12f:.92f,.017f,.018f);
        if(!lod){
          rod(metal,arc(.62f*o,-.076f,.014f),arc(.91f*o,-.053f,.023f),.012f,.018f);
          for(int i=0;i<5;i++){
            float z=o*(.014f+.009f*i);
            rod(gasket,arc(z*9,-.084f,.018f),arc(z*9,-.049f,.019f),.0032f);
          }
          if(type==Entry)for(int i=0;i<3;i++){
            vec3 c={.121f,.067f,o*(.025f+.019f*i)};
            rod(gasket,c-vec3{.024f,0,0},c,.012f);rod(i?lens:led,c,c+vec3{.002f,0,0},.0095f);
          }
        }
      }
      if(heavy){
        block(shell,{.093f,.092f,0},{.046f,.024f,.076f},.018f);
        for(int i=-2;i<=2;++i)block(i?metal:led,{.140f,.092f,.019f*i},{.003f,.011f,.005f});
      }
      if(chief)for(float o:{-1.f,1.f}){
        rod(metal,{-.062f,.046f,.111f*o},{-.092f,.175f,.135f*o},.014f,.004f);
        rod(led,{-.092f,.175f,.135f*o},{-.094f,.183f,.135f*o},.004f);
      }
    }else if(type==Visor){
      segment(lens,-.010f,.032f,-1.40f,1.40f,.000f,.007f);
      segment(led,.020f,.0225f,-1.02f,.88f,.004f,.007f);
      segment(metal,-.013f,-.010f,-1.4f,1.40f,.001f,.007f);
    }
    for(float o:{-1.f,1.f}){
      float w=sealed?.113f:.092f;
      vec3 p={-.019f,.004f,o*w},d={0,0,o};
      rod(gasket,p-d*.014f,p+d*.003f,.041f,.047f,16);
      rod(shell,p+d*.003f,p+d*.015f,.046f,.038f,20);
      rod(pearl,p+d*.015f,p+d*.016f,.026f,.024f,16);
      rod(lens,p+d*.016f,p+d*.018f,.021f,.020f,16);
      if(!lod){
        block(led,p+d*.019f,{.013f,.0029f,.001f});
        for(int k=0;k<8;k++) {
          float a=k*PI*.25f;
          vec3 b=p+vec3{cosf(a)*.032f,sinf(a)*.032f,o*.015f};
          rod(metal,b,b+d*.002f,.002f,0,6);
        }
        m.st=gasket;m.tube({p,{-.074f,-.026f,o*.10f},{-.103f,-.065f,o*.078f},{-.105f,-.101f,o*.051f},{-.069f,-.114f,o*.038f}},.005f,8);
      }
      if(!sealed&&o>0){
        m.st=metal;m.tube({p,{.018f,-.045f,.097f},{.065f,-.052f,.085f},{.093f,-.055f,.044f}},.0028f,8);
        pad(gasket,{.094f,-.055f,.04f},{.008f,.009f,.017f});
        if(type==Officer){
          rod(shell,{.040f,.012f,.080f},{.084f,.008f,.070f},.014f,.011f);
          rod(led,{.084f,.008f,.070f},{.087f,.008f,.070f},.007f);
        }
      }
    }
  }
  void spine(int type,int lod){
    tool(type);const bool heavy=type==Breaker;
    for(int i=0;i<7;++i){
      float y=.105f-.052f*i,x=-.148f+.023f*fabsf(i-2)*.31f;
      block(gasket,{x,y,0},{.028f,.030f,.045f});
      block(shell,{x-.016f,y,0},{.022f,.021f,.043f},.012f);
      block(i%3==0?led:metal,{x-.038f,y,0},{.002f,.004f,.019f});
    }
    for(float s:{-1.f,1.f}){
      vec3 a={-.136f,.09f,.085f*s},b={-.132f,-.20f,.062f*s};
      rod(gasket,a,b,.034f,.024f);
      rod(metal,a,b,.028f,.021f);
      if(!lod)for(int j=1;j<10;j++){
        vec3 p=lerpM(a,b,j*.093f);
        rod(j==4?led:shell,p,p+vec3{0,.016f,0},.035f-.0007f*j,.035f-.0007f*j);
      }
      if(heavy) {
        rod(shell,a+vec3{0,.084f,0},b,.053f,.037f);
        rod(metal,a+vec3{0,.084f,0},a+vec3{0,.107f,0},.050f,.042f);
      }
      m.st=metal;m.tube({b,{-.158f,-.173f,s*.121f},{-.17f,.015f,s*.145f},{-.107f,.082f,s*.151f},{-.04f,.092f,s*.125f}},.008f);
    }
  }
  void gun(bool heavy,int lod){
    tool(heavy?Breaker:Runner);
    // Fist coordinates: X bore, Y across the receiver, Z upwards.
    const float end=heavy?.605f:.488f;
    block(gasket,{-.015f,0,-.015f},{.023f,.018f,.077f});
    block(metal,{.067f,0,.071f},{.19f,.036f,.048f},.014f);
    block(shell,{.086f,0,.081f},{.176f,.041f,.039f},.014f);
    block(gasket,{-.167f,0,.067f},{.091f,.021f,.023f});
    block(shell,{-.242f,0,.042f},{.047f,.03f,.05f},.021f);
    block(metal,{-.28f,0,.033f},{.008f,.033f,.066f});
    block(shell,{.106f,0,-.026f},{.039f,.026f,.068f},.012f);
    block(metal,{.106f,0,-.092f},{.039f,.029f,.007f});
    block(gasket,{.014f,0,.139f},{.049f,.018f,.014f});
    rod(shell,{-.064f,0,.16f},{.081f,0,.16f},.023f,.02f,16);
    rod(led,{.081f,0,.16f},{.083f,0,.16f},.016f);
    rod(metal,{.182f,0,.080f},{end,0,.080f},.032f,.018f,16);
    for(float s:{-1.f,1.f}){
      block(shell,{.30f,.045f*s,.077f},{.119f,.012f,.036f},.01f);
      block(heavy?led:pearl,{.293f,.058f*s,.081f},{.109f,.002f,.003f});
      if(!lod)for(int j=0;j<7;++j)block(gasket,{.064f+.015f*j,.041f*s,.09f},{.003f,.0015f,.014f});
      if(!heavy){
        rod(metal,{.287f,s*.043f,.085f},{end+.056f,s*.034f,.082f},.017f,.012f);
        rod(led,{.425f,s*.038f,.085f},{end+.04f,s*.034f,.082f},.0095f,.007f);
      }
    }
    if(heavy)for(int j=0;j<8;++j){
      vec3 p={.223f+.042f*j,0,.08f};
      rod(j%3==1?led:metal,p,p+vec3{.012f,0,0},.051f,.049f,16);
      rod(shell,p+vec3{.012f,0,0},p+vec3{.035f,0,0},.055f,.055f,16);
    }
    rod(gasket,{end-.022f,0,.08f},{end+.011f,0,.08f},.033f,.027f);
    rod(led,{end+.011f,0,.08f},{end+.013f,0,.08f},.016f);
    if(!lod)for(int i=0;i<18;i++)block(metal,{-.086f+i*.017f,0,.123f},{.005f,.026f,.003f});
  }
};
static Look landing(int i){
  Rng r(781+67*i);auto l=roleLook(RL_COP,r);
  l.skinID=i<8?SK_RIOT:i==11?20:i==10?19:18;l.streetRole=0;
  l.scale=i<8?1.013f:i==10?1.107f:i==11?1.065f:1.04f;l.bulk=i<8?1.08f:i==10?1.21f:1;
  l.topT=5;l.shoeT=2;l.hatT=0;l.beard=0;l.hairT=3;l.glasses=false;l.belly=0;
  l.top=l.hat=rgb(i<8?0x203550:0x10121b);l.pants=rgb(i<8?0x1e2738:0x13131a);
  l.skin=rgb(0x1b1b20);l.wear=WR_BELT;l.trim=rgb(i<8?0x6fdcff:0xff0022);return l;
}
static void outfit(MB &b,const Skel &s,const Look &l,const NpcS &n,float dist,float charge=0){
  if(dist>57||n.pose==PK_RAGDOLL)return;
  int type=l.skinID==RL_COP?int(n.id&1):l.skinID==SK_RIOT?Entry:l.skinID==19?Breaker:l.skinID==20?Chief:Runner;
  int lo=dist>12;
  auto &j=s.j;
  vec3 u=norm(j[J_NECK]-j[J_CHEST]),r=norm(j[J_SHR]-j[J_SHL]),f=norm(cross(u,r));
  vec3 hd=j[J_HEAD]+u*HEAD_UP,x=norm(j[J_LOOK]-j[J_HEAD]),y=norm(projPlane(hd-j[J_NECK],x));
  static GpuMesh mask[6][2],spine[6][2],gun[2][2];
  auto mount=[&](GpuMesh &g,int part,mat4 at){
    if(!g.n){Mesh geo;Bench kit(geo);if(part==0)kit.head(type,lo);else if(part==1)kit.spine(type,lo);else kit.gun(type==Breaker,lo);g.upload(geo);}
    R.inst(&g,at);
  };
  mount(mask[type][lo],0,frame(x,y,cross(x,y),hd,NeonPortrait::headSize(l)));
  if(type>=Entry)mount(spine[type][lo],1,frame(f,u,cross(f,u),j[J_CHEST],l.bulk));
  if(dist<23){
    Bench t(*b.out);t.tool(type);
    for(int side:{0,1}){
      float a=side?1:-1;
      vec3 sh=j[side?J_SHR:J_SHL],el=j[side?J_ELR:J_ELL],ha=j[side?J_HAR:J_HAL],fa=norm(ha-el);
      vec3 out=norm(projPlane(r*a,fa)),q=cross(fa,out);
      if(type>=Entry){
        float radius=type==Breaker?.121f:type==Chief?.099f:.087f;
        t.m.X=frame(f,u,cross(f,u),sh+r*(a*.026f));
        t.pad(t.shell,{0,-.015f,0},{.108f,radius,radius});
        t.rod(t.metal,{0,-.012f,a*radius*.84f},{0,-.012f,a*radius},.059f,.053f,12);
        t.rod(t.gasket,{0,-.012f,a*radius},{0,-.012f,a*(radius+.004f)},.044f);
        for(int p=0;p<(type==Chief?3:1);p++)t.block(t.led,{0,.009f-.018f*p,a*(radius+.005f)},{.029f,.003f,.002f});
        if(type==Breaker||type==Chief)t.rod(t.pearl,{-.086f,.032f,a*.039f},{-.116f,.097f,a*.125f},.036f,.009f);
        t.m.X=mat4();
        vec3 knee=j[side?J_KNR:J_KNL],foot=j[side?J_ANR:J_ANL],shin=norm(foot-knee),ff=norm(projPlane(f,shin));
        t.rod(t.shell,knee+ff*.043f,foot+ff*.037f-shin*.086f,.069f,.041f);
        t.rod(t.metal,knee+ff*.103f,foot+ff*.076f-shin*.09f,.008f,.004f);
        t.rod(t.metal,el+fa*.045f+out*.056f,ha-fa*.058f+out*.042f,.012f,.008f);
        t.rod(t.gasket,ha-fa*.115f,ha-fa*.065f,.052f,.047f);
      }
      t.m.X=frame(fa,out,q,el+fa*.13f+out*.054f);
      if(!side){
        t.block(t.gasket,{},{.050f,.013f,.033f});
        t.block(t.lens,{0,.012f,0},{.039f,.004f,.024f});
        for(int k=0;k<4;k++)t.block(t.led,{-.017f+k*.011f,.017f,0},{.0024f,.001f,.014f-.002f*k});
      }else if(type>=Runner&&n.pose==PK_PUNCH){
        t.m.st=t.metal;
        t.m.quad({-.08f,0,-.021f},{.43f,.013f,-.006f},{.54f,-.019f,0},{-.06f,0,.025f});
        t.rod(t.led,{-.06f,.001f,.023f},{.54f,-.019f,0},.005f,.001f);
      }
      if(type==Officer||type==Visor){
        t.m.X=frame(f,u,cross(f,u),sh);
        if(side){
          t.block(t.shell,{.035f,.023f,.024f},{.04f,.035f,.027f});
          t.rod(t.gasket,{0,.034f,.038f},{-.024f,.15f,.038f},.006f,.003f);
          t.block(t.led,{.077f,.03f,.027f},{.002f,.003f,.011f});
        }
      }
    }
  }
  if(type>=Runner&&n.item){
    mat4 at;
    vec3 aim=n.pose==PK_AIM?yawDir(n.yaw)*cosf(n.a)+vec3{0,sinf(n.a),0}:vec3{};
    if(player.fist(s,WP_SMG,aim,at)){
      if(n.item&16)at=at*mTrans({-.027f,0,.011f});
      mount(gun[type==Breaker][lo],2,at);
      vec3 p=xform(at,{type==Breaker?.62f:.53f,0,.08f});
      float glow=(n.item&16)?1:sat(charge);
      if(glow>.02f){
        R.light(p,(type==Breaker?vec3{1,.05f,.012f}:vec3{.21f,.54f,1})*(glow*5.f),2.6f);
        MB e=b;e.X=at;e.st=S(type==Breaker?0xff4728:0x99deff,M_GLOW,.15f,.9f);
        e.ball({type==Breaker?.62f:.53f,0,.08f},vec3{.048f,.028f,.028f}*glow,10,6);
      }
    }
  }
}
static void squad(MB &b,const Snap &s,const View &v){
  static Look kit[12];static bool ready=false;
  if(!ready){for(int i=0;i<12;i++)kit[i]=landing(i);ready=true;}
  for(int i=0;i<12;i++){
    auto n=s.law.team[i];if(n.id<0)continue;
    float L=len(n.p-v.eye);if(L>135||(L>12&&dot(n.p-v.eye,norm(v.at-v.eye))<-3))continue;
    bool rope=n.kit!=0;n.kit=0;const Look &l=kit[i];Skel q=npcSkel(n,l,s);
    if(rope){
      for(int k:{J_KNL,J_KNR,J_ANL,J_ANR,J_TOEL,J_TOER,J_SOL,J_SOR}){
        bool knee=k==J_KNL||k==J_KNR;
        q.j[k]+=yawDir(n.yaw)*(knee?.18f:-.066f)+vec3{0,knee?.056f:.12f,0};
      }
    }
    int lod=L<10?0:lodFor(L*R.coarse());
    drawPerson(b,q,l,lod,moodOf(n));outfit(b,q,l,n,L,s.law.charge[i]);
    if(!rope)fx.feet(q,L);
    if(i<8&&L<60)player.drawItem(q,n.item,n.pose==PK_AIM?yawDir(n.yaw)*cosf(n.a)+vec3{0,sinf(n.a),0}:vec3{});
  }
}
}
