// The Commission fastback. Formed on the production police buck to share
// wheel travel, glazing, steering, collision response and the dent lattice.
// The splitter, deck aero, ram-air ducts and coachlines are separate parts.
CarDef underProfile(int);
namespace NWCoach {
enum Layer { Chassis, Ram, Chin, Tail, Wing, Left, Right, LeftRear, RightRear, SetN };
static void assemble(Mesh *parts,bool close){
  const BodySkin skin(underProfile(VK_POLICE));
  const Finish navy=S(0x152440,M_METAL,.25f,0,.62f),
       dark=S(0x10141b,M_RUBBER,.53f),ink=S(0x10131c,M_METAL,.29f,0,.45f),
       mirror=S(0xbbc5c6,M_METAL,.24f,0,.77f),gold=S(0xe4b96c,M_METAL,.24f,0,.78f),
       blue=S(0x4bddff,M_GLOW,.22f,.33f),pearl=S(0xffda96,M_GLOW,.22f,.18f),
       red=S(0xfe2240,M_GLOW,.20f,.34f);
  MB shell(parts+Chassis),hood(parts+Ram),lip(parts+Chin),rear(parts+Tail),wing(parts+Wing);
  auto bar=[&](MB &m,vec3 p,vec3 end,float r,Finish f){m.st=f;m.cyl(p,end,r,r,close?12:6);};
  auto strip=[&](MB &m,auto pt,Finish mat,int n,int k,float sign,bool line=false){
    lcPanel(m,close?n:std::max(n/3,2),close?k:std::max(k/3,1),pt,mat,sign,{.86f,.24f},line?&dark:nullptr);
  };
  auto wire=[&](MB &m,auto pt,float r,Finish f,int n){
    lcCord(m,close?n:std::max(n/3,3),pt,r,f,close?8:4);
  };
  for(float s:{-1.f,1.f}){
    auto side=[&](float x,float h,float d){
      vec3 p=skin.side(x,h,d);p.z*=s;return p;
    };
    // Two recessed induction throats. Black walls rise from each opening
    // and meet the gilded outer lip along a continuous tapered spline.
    auto duct=[&](float h,float u){
      float z=lerpM(.104f+.219f*u,.223f+.305f*u,h);
      float x=2.354f-.978f*h-.066f*u;
      float rise=.009f+smooth(.0f,.26f,h)*smooth(1.f,.83f,h)*(.030f+.020f*sinf(u*PI));
      return skin.top(x,s*z)+vec3{0,rise,0};
    };
    strip(hood,duct,navy,28,12,s,true);
    for(float side0:{0.f,1.f}){
      strip(hood,[&](float h,float u){
        auto p=duct(h,side0);
        p.y=lerpM(p.y,skin.topY(p.x,p.z)-.004f,u);
        p.z+=s*(side0?1.f:-1.f)*u*.019f;
        return p;
      },ink,28,3,(side0?1.f:-1.f)*s,true);
      wire(hood,[&](float h){return duct(h,side0);},.0051f,side0?gold:mirror,26);
    }
    for(int k=0;k<6;k++){
      auto blade=[&](float h,float u){
        float t=.274f+.086f*k+.043f*h;
        vec3 p=duct(t,.079f+.842f*u);
        p.y+=.0035f+.009f*h;
        return p;
      };
      strip(hood,blade,dark,3,11,s,true);
      if(close)wire(hood,[&](float u){return blade(1,u);},.0028f,k?mirror:blue,10);
    }
    // Arched wing returns follow the suspension aperture rather than the
    // wheel, leaving a gap for steering even with a fully compressed spring.
    for(float ax:{skin.d.axF,skin.d.axR}){
      auto flare=[&](float h,float u){
        float th=PI*h;
        float rad=skin.d.ra_(ax<0)+.009f+.080f*u;
        float x=ax+rad*cosf(th),y=skin.d.wy_(ax<0)+rad*sinf(th);
        float bulge=.006f+(.054f-.048f*u)*(.4f+.60f*sinf(th));
        return side(x,y,bulge);
      };
      strip(shell,flare,navy,42,6,-s,true);
      wire(shell,[&](float h){return flare(h,0);},.010f,dark,42);
      wire(shell,[&](float h){return flare(h,.73f);},.004f,gold,42);
      if(close)for(int k=1;k<7;k++){
        vec3 p=flare(k/7.f,.37f);bar(shell,p,p+vec3{0,0,s*.005f},.005f,mirror);
      }
    }
    auto sill=[&](float h,float u){
      float x=lerpM(-.975f,1.12f,h)-.037f*u;
      return side(x,.172f+.144f*u,.019f+.081f*(1-u)+.043f*powf(1-h,4));
    };
    strip(shell,sill,ink,30,7,s,true);
    wire(shell,[&](float h){return sill(h,.13f);},.010f,gold,30);
    wire(shell,[&](float h){return sill(h,.56f);},.005f,blue,30);
    for(int j=0;j<2;j++){
      MB leaf(parts+((s<0?Left:Right)+j*2));
      float a=j?-.936f:-.147f,b=j?-.215f:.915f;
      for(int k=0;k<2;k++){
        auto letter=[&](float t,float u){
          float x=lerpM(a,b,t),y=(k?.789f:.346f)+u*(k?.013f:.024f);
          return side(x,y,.021f);
        };
        strip(leaf,letter,gold,16,2,s);
      }
      if(j)for(int k=0;k<3;k++){
        strip(leaf,[&](float t,float u){
          return side(-.915f+.058f*k-.061f*u+t*.021f,.486f+.231f*u,.021f);
        },gold,3,6,s);
      }
    }
    // Front air dam and two sets of outriggers. Keep the tow loops and
    // rubber contact faces of the patrol push bar clear.
    for(int end=0;end<2;end++){
      auto &target=end?rear:lip;
      float axis=end?-1.f:1.f;
      auto blade=[&](float t,float u){
        float along=1.392f*t;
        vec3 p=skin.skin(end?skin.L-along:along,.186f+.093f*u,.032f+.145f*(1-u)*smooth(1.f,.69f,t));
        p.z*=s;
        return p;
      };
      strip(target,blade,ink,35,6,-axis*s,true);
      wire(target,[&](float t){return blade(t,.10f);},.0095f,gold,34);
      wire(target,[&](float t){return blade(t,.40f);},.004f,end?red:blue,34);
      if(close)for(int i=0;i<5;i++){
        vec3 p=blade(.33f+i*.049f,.03f);
        bar(target,p,p-vec3{.155f*axis,.032f,0},.011f,dark);
      }
    }
    // Cantilevered carbon spoiler and its twin articulated mounts.
    for(int k=0;k<2;k++){
      float z=s*(.516f+.026f*k);
      vec3 p=skin.top(-2.163f-.157f*k,z);
      bar(wing,p,p+vec3{0,.016f,0},.056f,ink);
      vec3 top{-2.433f-.070f*k,1.232f,z};
      bar(wing,p,top,k?.021f:.024f,navy);
      bar(wing,top-vec3{0,0,.023f},top+vec3{0,0,.023f},.031f,gold);
    }
    auto vane=[&](float h,float u){
      float z=s*.988f*h;
      float x=-2.298f-.314f*u-.103f*h*h;
      return vec3{x,1.208f+.062f*u+.044f*sinf(PI*u)+.056f*h*h,z};
    };
    strip(wing,vane,navy,21,11,-s,true);
    for(float a:{0.f,1.f})wire(wing,[&](float h){return vane(h,a);},.009f,a?gold:ink,21);
    wire(wing,[&](float h){return vane(h,.852f);},.006f,red,21);
    strip(wing,[&](float h,float u){
      return vane(1.f,u)+vec3{-.033f*h,-.052f+.107f*h,.009f*h*s};
    },ink,4,10,s,true);
    for(int j=0;j<2;j++){
      vec3 p{-2.583f,.302f,s*(.554f+.152f*j)};
      bar(rear,p+vec3{.163f,0,0},p-vec3{.111f,0,0},.062f,mirror);
      bar(rear,p-vec3{.110f,0,0},p-vec3{.114f,0,0},.054f,dark);
    }
    // Radar fairings and exposed gold charging contacts.
    vec3 aerial=skin.roof(.674f,s*.687f);
    shell.st=navy;shell.ball(aerial,{.170f,.066f,.052f},close?24:11,close?12:6);
    bar(shell,aerial+vec3{.055f,.024f,0},aerial+vec3{.157f,.024f,0},.025f,blue);
    if(close)for(int k=0;k<5;k++)bar(shell,aerial+vec3{-.086f+.030f*k,.02f,0},
      aerial+vec3{-.086f+.030f*k,.064f,0},.006f,gold);
  }
  if(close){
    // Angled incident terminal in the centre of the dashboard. No driver
    // sightline is blocked, even in a low first-person camera.
    shell.X=mTrans({.597f,.892f,.047f})*mYaw(.22f)*mQuat(qaxis({0,0,1},-.195f));
    shell.st=ink;shell.roundBox({},{.028f,.105f,.149f},.016f);
    shell.st=mirror;shell.roundBox({-.027f,0,0},{.005f,.094f,.137f},.004f);
    shell.st=dark;shell.box({-.032f,0,0},{.002f,.090f,.133f});
    for(int k=0;k<8;k++){
      float y=.065f-.019f*k;
      shell.st=k==0?pearl:blue;
      shell.box({-.035f,y,.047f},{.001f,.0026f,.054f-.006f*(k%5)});
      shell.st=blue;shell.cyl({-.035f,y,-.106f},{-.035f,y,-.027f},.002f,.002f,5);
    }
    for(float z:{-.120f,.120f})bar(shell,{-.027f,-.062f,z},{-.046f,-.062f,z},.011f,gold);
    shell.X=mat4();
    bar(shell,{.628f,.760f,.055f},{.622f,.893f,.055f},.028f,ink);
  }
}
// The removable forged fairing bolts directly into the police wheel.
// Inherit steering, rolling axis, dent camber, bearing wobble and wheel loss.
static void fairing(const mat4 &mount,int lod){
  static GpuMesh gpu[3];
  auto &g=gpu[lod];
  if(!g.n){
    Mesh mesh;MB m(&mesh);
    const float r=VEH[VK_POLICE].wheelR*.69f,h=VEH[VK_POLICE].wheelW*.5f;
    const Finish gold=S(0xe4b96c,M_METAL,.24f,0,.78f),navy=S(0x1b2f48,M_METAL,.25f,0,.62f),
       dark=S(0x0d1523,M_METAL,.51f,0,.36f),rim=S(0xb8c7d7,M_METAL,.23f,0,.75f);
    const vec3 axis{0,0,1};const int n=lod==1?28:72;
    m.st=gold;
    wheelLathe(m,{},axis,{{r*.984f,h*1.061f},{r*.95f,h*1.078f},{r*.941f,h*1.055f}},n);
    wheelLathe(m,{},axis,{{r*.303f,h*1.104f},{r*.275f,h*1.184f},{r*.234f,h*1.214f}},n);
    m.st=navy;
    wheelLathe(m,{},axis,{{r*.244f,h*1.218f},{r*.11f,h*1.246f},{0,h*1.248f}},n);
    if(lod!=2)for(int j=0;j<12;j++){
      auto p=[&](float t,float u,float sink){
        float rad=r*(.278f+.618f*t),a=(j+.272f*t*t+u*(.373f-.167f*t))*TAU/12;
        float z=h*(1.189f-.082f*t+.061f*sinf(t*PI)-.042f*u*u-sink);
        return vec3{cosf(a)*rad,sinf(a)*rad,z};
      };
      auto vane=[&](float t,float u){return p(t,2*u-1,0);};
      lcPanel(m,lod?3:12,lod?2:6,vane,navy,1,{.155f,.032f},&dark);
      for(float o:{-1.f,1.f})lcCord(m,lod?4:11,[&](float t){return p(t,o,0);},
              o>0?.0021f:.0038f,o>0?gold:rim,lod?4:6);
      if(!lod){
        auto root=p(.11f,0,0);
        m.st=gold;
        m.cyl(root-axis*.002f,root+axis*.002f,.0038f,.0031f,6);
      }
    }else{
      m.st=navy;
      wheelLathe(m,{},axis,{{r*.88f,h*1.091f},{r*.69f,h*1.16f},{r*.27f,h*1.19f}},n);
    }
    if(!lod){
      m.st=gold;
      for(float offset:{-.005f,.009f}){
        m.tube({{-.021f,offset+.006f,h*1.251f},{0,offset-.008f,h*1.253f},{.021f,offset+.006f,h*1.251f}},.0032f,6);
      }
    }
    g.upload(mesh);
  }
  R.inst(&g,mount);
}
template<class Place>
static void issue(const mat4 &X,Place place,float distance,int row,unsigned gone){
  static GpuMesh model[2][SetN];
  if(distance>=95)return;
  auto &g=model[distance<34];
  if(!g[0].n){
    Mesh meshes[SetN];
    assemble(meshes,distance<34);
    for(int i=0;i<SetN;i++)g[i].upload(meshes[i]);
  }
  static constexpr int link[]={-1,VP_HOOD,VP_BUMP_F,VP_BUMP_R,VP_TRUNK,VP_DOOR_FL,VP_DOOR_FR,VP_DOOR_RL,VP_DOOR_RR};
  for(int i=0;i<SetN;i++){
    int j=link[i];
    if(j>=0&&(gone>>j&1))continue;
    R.inst(&g[i],j<0?X:place(j),{1,1,1,0},row);
  }
}
}
