// Nightwatch mechanical rig. Every input to a pose comes from the same
// interpolated frame as the actor beside it, including muzzle side, wheel
// angle, weapon run-down, sliding doors and distance travelled on foot.
namespace HCM {
namespace {
constexpr vec3 forwardAxis{1,0,0}, upAxis{0,1,0}, beamAxis{0,0,1};

static mat4 pitchBy(float a){return mQuat(qaxis(beamAxis,a));}
static mat4 rollBy(float a){return mQuat(qaxis(forwardAxis,a));}
static const GpuMesh *unitPart(Piece piece,int detail,bool port=false){
  static GpuMesh bins[COUNT][3][2];
  auto &g=bins[int(piece)][detail][port];
  if(!g.n){
    Mesh part;
    make(part,piece,detail,port);
    g.upload(part);
  }
  return &g;
}
static mat4 heading(const MachineS &q){
  return mTrans(q.p)*mQuat(qbasis(flat(q.dir)+vec3{.00001f,0,0},upAxis));
}
// A pair of drivers tie each knee to the back of the thigh. Rendering the
// chrome ram separately keeps the barrel at a fixed length through travel.
static void hydraulic(MB &m,vec3 from,vec3 end,bool fine){
  const vec3 d=end-from;
  const int count=fine?12:6;
  m.st=S(0xbfc6c3,M_METAL,.16f,0,.81f);
  m.cyl(from,end,.022f,.022f,count);
  m.st=S(0x263e5c,M_CARPAINT,.29f);
  m.cyl(from,from+d*.601f,.045f,.041f,count);
  m.st=S(0x94a2af,M_METAL,.25f,0,.68f);
  m.cyl(from+d*.534f,from+d*.642f,.049f,.043f,count);
  if(fine){
    m.st=S(0xd38c46,M_METAL,.23f,0,.77f);
    m.cyl(from+d*.485f,from+d*.52f,.046f,.046f,count);
    m.st=S(0x3e4655,M_METAL,.28f,0,.62f);
    m.cyl(end-d*.08f,end,.031f,.033f,count);
  }
}
static void walk(MB &m,const MachineS &q,const mat4 &base,vec3 hip,float s,int level,float gait,float cycle){
  // The downstroke covers exactly half a 1.94 m stride. The foot eases
  // through the return, with heel lift at take-off and flat tread at contact.
  float ph=cycle+(s<0?.5f:0);ph-=floorf(ph);
  float lift=ph>.5f?sinf(TAU*(ph-.5f)):0;
  float fore=ph<.5f?.485f-1.94f*ph:lerpM(-.485f,.485f,smooth(.5f,1.f,ph));
  vec3 sole{lerpM(s*.157f,fore,gait),gait*lift*lift*.208f,s*(.528f-.076f*gait)};
  vec3 foot=xform(base,sole);
  if(level<2){
    float y=W.ground(foot.x,foot.z,q.p.y+.485f).y;
    if(fabsf(y-q.p.y)<.411f)sole.y+=y-q.p.y;
  }
  const bool port=s<0;
  if(q.dead){sole.x-=.271f;sole.z+=s*.143f;}
  hip.z+=s*.412f;
  mat4 shoe=base*mTrans(sole)*mYaw(s*(.087f-.08f*gait))*
    pitchBy(gait*lift*.121f*cosf(TAU*ph));
  R.inst(unitPart(SOLE,level,port),shoe,q.dead?vec4{.3f,.325f,.337f,-1}:vec4{});
  vec3 ankle=sole+upAxis*.221f,direction=ankle-hip;
  const float L=clampf(len(direction),.17f,upper+lower-.002f);
  float x=(upper*upper-lower*lower+L*L)/(2*L);
  vec3 d=norm(direction);
  vec3 knee=hip+d*x+norm(projPlane({1,0,s*.105f},d))*sqrtf(std::max(0.f,upper*upper-x*x));
  auto link=[&](Piece id,vec3 a,vec3 b,float nominal){
    vec3 shaft=norm(b-a);
    mat4 body=mTrans(a)*mQuat(qbasis(norm(projPlane(forwardAxis,shaft)),-shaft));
    const float k=clampf(len(b-a)/nominal,.9f,1.25f);
    for(int i=4;i<=6;i++)body.m[i]*=k;
    R.inst(unitPart(id,level,port),base*body,q.dead?vec4{.278f,.301f,.312f,-1}:vec4{});
    return body;
  };
  mat4 thigh=link(COXA,hip,knee,upper),shank=link(TIBIA,knee,ankle,lower);
  if(level<2){
    m.X=base;
    for(float side:{-.132f,.132f})
      hydraulic(m,xform(thigh,{-.178f,-.328f,side}),xform(shank,{-.182f,-.417f,side}),!level);
  }
}
static void weapon(MB &m,const MachineS &q,const mat4 &root,float s,int level,float t){
  const bool port=s<0,shot=!q.dead&&q.door*s>0;
  const float kick=shot?q.flash:0;
  const vec3 pivot{-.012f,.486f,s*1.003f};
  const vec3 target=q.aim-xform(root,pivot);
  float angle=clampf(atan2f(target.y,std::max(1.7f,len(flat(target)))),-.408f,.365f);
  float aim=q.dead?(port?.062f:-.243f):q.angry?angle:-.235f+.016f*sinf(t*1.634f+s);
  float convergence=q.dead?s*.42f:q.angry?-atan2f(s*.984f,std::max(7.5f,len(flat(target)))):s*.048f;
  const mat4 mount=root*mTrans(pivot)*mYaw(convergence)*pitchBy(aim+kick*.016f);
  const mat4 gun=mount*mTrans({-kick*.073f,0,0});
  R.inst(unitPart(RECEIVER,level,port),gun,q.dead?vec4{.269f,.269f,.273f,-1}:vec4{});
  const mat4 turn=gun*rollBy(s*q.angle);
  R.inst(unitPart(ROTARY,level),turn,q.dead?vec4{.382f,.371f,.361f,-1}:vec4{});
  if(q.dead)return;
  // The weapon changes from blue through amber to white-hot as the
  // firing gate approaches. Segments wind around the fixed barrel collar.
  if(level<2){
    m.X=gun;
    int charge=int(sat(q.spin)*10.99f);
    m.st=q.spin>.82f?S(0xff4b17,M_GLOW,.21f,.90f):q.spin>.02f?
        S(0xffac20,M_GLOW,.27f,.67f):S(0x3ebfff,M_GLOW,.2f,.25f);
    for(int j=0;j<std::max(1,charge);j++){
      m.X=gun*rollBy(TAU*j/10);
      m.box({.582f,.242f,0},{.016f,.005f,.053f});
    }
    if(q.spin>.54f){
      // Circular motion streaks along both rings of the rotor.
      for(int j=0;j<12;j++){
        m.X=turn*rollBy(TAU*j/12);
        m.st=S(j%4?0x81725b:0xfe9a33,M_METAL,.22f,.13f*q.spin,.74f);
        m.cyl({1.512f,.19f,-.031f},{1.512f,.19f,.031f},.006f,.006f,5,false);
        m.cyl({1.12f,.189f,-.048f},{1.12f,.189f,.048f},.006f,.006f,5,false);
      }
    }
    // Casings appear over the same short interval as the alternate muzzle,
    // with ejection velocity relative to the cradle. No extra physics slots.
    if(q.spin>.97f&&q.phase>.15f){
      for(int j=0;j<3;j++){
        float age=fmodf(q.angle/38.f+.105f*(port?1:0)+j*.21f,.63f);
        if(age<0)continue;
        vec3 p{.125f-.887f*age,-.125f+.631f*age-4.9f*age*age,s*(.291f+age*1.43f)};
        m.X=gun*mTrans(p)*mYaw(7*age+j)*pitchBy(17*age+s);
        m.st=S(0xc4934d,M_METAL,.255f,0,.75f);
        m.cyl({-.045f,0,0},{.045f,0,0},.016f,.014f,7);
      }
    }
  }
  if(kick>.05f){
    m.X=turn;
    // The projectile and transient are generated in the controller. Add
    // short side jets off the brake and a single reflected splash here.
    m.st=S(0xffbc41,M_GLOW,.25f,kick);
    for(int j=0;j<5;j++){
      vec3 jet=xdir(rollBy(TAU*j/5),upAxis);
      m.cyl({1.717f,0,0},vec3{1.78f+.45f*kick,0,0}+jet*(.031f+.178f*kick),.082f*kick,.003f,6);
    }
    R.light(xform(gun,{1.922f,0,0}),vec3{9.4f,3.8f,.801f}*kick,10.5f);
  }
}
static void sentinel(MB &m,const MachineS &q,float distance){
  const int level=distance<24.f?0:distance<61.f?1:2;
  float t=q.phase,gait=q.dead?0:smooth(.12f,1.65f,q.speed);
  float cycle=q.stride/1.94f;
  float shift=.018f*sinf(1.371f*t)+.042f*gait*sinf(TAU*cycle);
  // Counter-rotate the idle body scan at the bearing. The feet stay planted.
  float scan=!q.angry&&!q.dead?.42f*sinf(t*.66f)*(1-gait):0;
  mat4 base=heading(q)*mYaw(-scan);
  vec3 joint=q.dead?vec3{-.122f,.756f,0}:vec3{0,1.612f+.011f*sinf(t*1.59f)-.054f*gait*cosf(TAU*cycle*2),shift};
  R.inst(unitPart(DRIVER,level),base*mTrans(joint),q.dead?vec4{.272f,.267f,.269f,-1}:vec4{});
  for(float s:{-1.f,1.f})walk(m,q,base,joint,s,level,gait,cycle);
  float roll=q.dead?-.183f:-shift*.34f;
  float nod=q.dead?-.386f:-.047f*gait+.012f*sinf(t*1.371f);
  mat4 core=base*mTrans(joint)*mYaw(q.dead?.325f:scan)*rollBy(roll)*pitchBy(nod);
  R.inst(unitPart(TURRET,level),core,q.dead?vec4{.243f,.268f,.284f,-1}:vec4{});
  mat4 head=core*mTrans({.074f,1.383f,0})*mYaw(q.dead?.83f:q.angry?0:.262f*sinf(t*1.285f))*
      pitchBy(q.dead?-.37f:q.angry?clampf(atan2f(q.aim.y-q.p.y-2.95f,std::max(1.f,len(flat(q.aim-q.p)))),-.21f,.141f):-.064f+.052f*cosf(t*1.63f));
  if(!q.dead)R.inst(unitPart(TRACKER,level),head);
  else if(level<2){
    m.X=core;
    // The broken sensor spindle exposes a soot-darkened loom.
    for(int k=0;k<5;k++){
      float a=TAU*k/5;
      vec3 p=yawDir(a)*.11f+upAxis*1.286f;
      vec3 end=p+yawDir(a+.073f)*.14f+upAxis*(.027f*k+.064f);
      m.st=S(k%3?0x19151a:0x623319,M_RUBBER,.84f);
      m.tube({p,p+upAxis*.125f,end},.011f,5);
      m.st=S(0xff7025,M_GLOW,.31f,.53f);
      m.ball(end,{.014f,.012f,.014f},6,4);
    }
  }
  // Commission escort: articulated enamel breast shields, pin lights
  // and a gilt crown around each rotating beacon. No new machine slot.
  if(level<2 && NW::active() && q.hp>7.5f && !q.dead && !q.angry){
    const Finish gold=S(0xe4b96c,M_METAL,.24f,0,.78f), navy=S(0x152440,M_METAL,.25f,0,.62f),
       glow=S(0x7ad8ff,M_GLOW,.22f,.62f), rim=S(0x0d1523,M_RUBBER,.56f);
    m.X=core;
    for(float side:{-1.f,1.f}){
      vec3 h=norm(forwardAxis*.409f-beamAxis*side)*side,n=cross(h,upAxis);
      vec3 anchor=vec3{.542f,.796f,.362f*side}+n*.062f;
      auto point=[&](float x,float y,float off){return anchor+h*x+upAxis*y+n*off;};
      for(int layer=0;layer<3;layer++){
        auto shield=[&](float a,float u){
          float z=2*u-1,taper=1-.073f*layer;
          return point(z*(.090f+.063f*a)*taper,
            lerpM(-.149f+.059f*fabsf(z),.115f-.022f*fabsf(z),a)*taper,
            -.007f+.005f*layer-.011f*z*z+.004f*sinf(PI*a));
        };
        lcPanel(m,level?3:6,level?6:14,shield,layer?layer==1?gold:navy:rim,-1,{.25f,.31f},&rim);
      }
      for(float x:{-.073f,0.f,.073f}){
        auto p=point(x,.043f,.007f);
        m.st=gold;m.cyl(p-n*.013f,p+n*.004f,.027f,.021f,level?8:18);
        m.st=rim;m.cyl(p+n*.004f,p+n*.006f,.015f,.014f,level?8:16);
        m.st=glow;m.cyl(p+n*.006f,p+n*.009f,.0095f,.007f,level?6:12);
      }
      for(int k=0;k<2;k++){
        float y=-.037f-.039f*k;
        m.st=k?gold:glow;
        m.tube({point(-.080f,y+.027f,.009f),point(0,y-.012f,.011f),point(.080f,y+.027f,.009f)},.008f,level?4:8);
      }
      vec3 beacon{.149f,1.335f,side*.815f};
      for(float s0:{-1.f,1.f}){
        m.st=gold;m.tube({beacon+vec3{-.079f,-.016f,s0*.108f},
            beacon+vec3{-.066f,.032f,s0*.108f},beacon+vec3{.068f,.032f,s0*.108f},
            beacon+vec3{.087f,-.016f,s0*.108f}},.008f,level?4:10);
      }
      if(!level){
        m.st=gold;
        for(float x:{-.181f,.181f})
          m.cyl(point(x,.087f,-.041f),point(x,.087f,-.028f),.014f,.012f,12);
      }
    }
  }
  for(float s:{-1.f,1.f}){
    weapon(m,q,core,s,level,t);
    if(q.dead)continue;
    bool fl=cosf(t*13.8f)*s>.31f;
    m.X=core;
    vec3 p{.149f,1.335f,s*.815f};
    m.st=S(0x18283c,M_METAL,.34f);
    m.box(p,{.096f,.018f,.108f});
    m.st=fl?(q.hp<.35f||(q.angry&&s<0)?S(0xff351f,M_GLOW,.23f,.76f):S(0x2386ff,M_GLOW,.25f,.855f)):S(0x254972,M_METAL,.17f);
    m.box(p+upAxis*.034f,{.084f,.018f,.099f});
    if(fl&&level<2)
      R.light(xform(core,p+upAxis*.092f),q.hp<.35f||(q.angry&&s<0)?vec3{1.38f,.123f,.045f}:vec3{.106f,.49f,1.69f},4.52f);
    if(q.scan&&level<2){
      vec3 pos=xform(core,{.531f,1.062f,s*.75f});
      R.light(pos,{2.32f,2.63f,2.95f},24,norm(q.aim-pos),.948f).air=.404f;
    }
  }
  if(q.dead)return;
  m.X=head;
  if(q.angry){
    m.st=S(0xff2411,M_GLOW,.22f,.88f);
    m.cyl({.384f,-.015f,0},{.39f,-.015f,0},.047f,.045f,12);
  }
  if(level<2)R.light(xform(head,{.479f,.011f,0}),q.angry?vec3{.84f,.063f,.027f}:vec3{.102f,.467f,.899f},3.5f);
}
static void aperture(const MachineS &q,const mat4 &root,int level,bool big){
  const vec3 p=xform(root,big?liftEye:watchEye);
  vec3 d=norm(q.aim-p);
  if(len2(q.aim-p)<.1f)d=norm(q.dir-upAxis);
  vec3 h=xdir(root,beamAxis);
  mat4 turn=mTrans(p)*mQuat(qbasis(d,fabsf(dot(d,h))>.92f?forwardAxis:cross(h,d)));
  R.inst(unitPart(big?PROJECTOR:IRIS,level),turn);
  if(!q.scan||q.dead)return;
  if(big){
    float length=clampf(len(q.aim-p)*1.755f,22.f,80.f);
    R.light(p+d*.378f,{11.3f,15.26f,19.5f},length,d,.978f).air=1.34f;
  }else{
    vec3 light=q.angry?vec3{3.8f,6.51f,8.48f}:vec3{1.483f,3.17f,4.89f};
    R.light(p+d*.145f,light,29,d,q.angry?.98f:.945f).air=1.111f;
  }
}
static void scout(MB &m,const MachineS &q,float distance){
  int level=distance<18?0:distance<44?1:2;
  float t=q.phase;
  mat4 root=heading(q)*rollBy(q.dead?t*7.26f:.048f*sinf(t*2.7f))*pitchBy(q.dead?t*4.82f:-.119f*sat(q.speed/14)+.035f*cosf(t*3));
  R.inst(unitPart(ORBIT,level),root);
  for(float s:{-1.f,1.f})for(int i=0;i<2;i++){
    vec3 p=watchMotor(s,i);
    bool reverse=(s<0)^bool(i);
    R.inst(unitPart(reverse?IMPELLER_R:IMPELLER,level),root*mTrans(p)*mYaw(q.angle*(reverse?-1.f:1.f)));
    if(q.dead||level==2)continue;
    bool lit=(sinf(t*12+PI*i)*s)>.1f;
    m.X=root;
    m.st=lit?S(q.angry?0xff3932:0x36baff,M_GLOW,.26f,.84f):S(0x253047,M_METAL,.265f);
    m.ball(p+beamAxis*(s*.249f),{.04f,.016f,.017f},9,5);
  }
  aperture(q,root,level,false);
  if(!q.dead&&distance<39&&fmodf(t,1.17f)<.148f)R.light(q.p-upAxis*.201f,q.angry?vec3{2.63f,.136f,.041f}:vec3{.078f,.681f,1.962f},5.4f);
}
static void lift(MB &m,const MachineS &q,float distance){
  const int level=distance<46.f?0:distance<116.f?1:2;
  const float t=q.phase,door=sat(q.door);
  const float pitch=-.119f*smooth(1.8f,23.f,q.speed)*(1-door);
  mat4 root=heading(q)*pitchBy(pitch)*rollBy((1-door)*.028f*sinf(t*1.963f));
  R.inst(unitPart(LIFTER,level),root);
  for(float s:{-1.f,1.f}){
    // Slide outward to clear the jamb, then aft, keeping the outer
    // nacelle and rail clear. The port lettering needs a half turn.
    mat4 gate=root*mTrans({-2.904f*door,0,s*(1.482f+.129f*smooth(0,.17f,door))})*mYaw(s<0?PI:0.f);
    R.inst(unitPart(GATE,level),gate);
    for(int j=0;j<2;j++){
      vec3 p=liftMotor(s,j);
      bool reverse=(s<0)^bool(j);
      mat4 nacelle=root*mTrans(p)*pitchBy(-pitch*.73f);
      R.inst(unitPart(STATOR,level),nacelle);
      R.inst(unitPart(reverse?TURBINE_R:TURBINE,level),nacelle*mYaw((reverse?-1.f:1.f)*q.angle));
      if(level==2)continue;
      m.X=root;
      const bool flash=fmodf(t*1.56f+(j?.5f:0),1.f)<.147f;
      if(flash){
        vec3 q0=p+beamAxis*(s*1.565f);
        m.st=S(s<0?0xff3120:0x389cff,M_GLOW,.22f,.84f);
        m.cyl(q0-forwardAxis*.172f,q0+forwardAxis*.172f,.054f,.054f,9);
        R.light(xform(root,q0-upAxis*.128f),s<0?vec3{3.7f,.28f,.128f}:vec3{.199f,1.31f,4.686f},8.f);
      }
    }
    if(door>.37f){
      m.X={};
      vec3 top=xform(root,{0,1.032f,s*1.7f});
      vec3 end=top-upAxis*std::max(.23f,(top.y-q.aim.y-.084f)*smooth(.37f,.975f,door));
      float size=level==0?.026f:.043f;
      m.st=S(0x191e26,M_RUBBER,.69f);
      m.cyl(top,end,size,size,8);
      m.st=S(0x9aadb8,M_METAL,.23f,0,.78f);
      m.cyl(end,end+upAxis*.188f,.055f,.041f,9);
      if(level<2){
        for(float h=1.97f;h<top.y-end.y;h+=2.412f){
          vec3 a=top-upAxis*h;
          m.st=S(0xec9428,M_PAINT,.41f);
          m.cyl(a,a+upAxis*.122f,size+.005f,size+.005f,7);
        }
        R.light(xform(root,{0,.826f,s*.85f}),vec3{1.03f,1.705f,1.96f}*door,4.f);
      }
    }
  }
  aperture(q,root,level,true);
  if(level<2&&q.hp<.385f&&fmodf(t*3.47f,1.f)<.26f)
    R.light(xform(root,{-4.64f,.076f,0}),{6.5f,1.136f,.284f},13);
}
} // namespace

static void draw(MB &b,const Snap &s,const View &v){
  MB m=b;vec3 look=norm(v.at-v.eye);
  auto visible=[&](const MachineS &q,float farClip,float pad){
    if(!q.on)return 0.f;
    vec3 sep=q.p-v.eye;
    if(len2(sep)>farClip*farClip||dot(sep,look)<-pad)return 0.f;
    return std::max(.01f,len(sep));
  };
  for(auto &q:s.law.warden)if(float d=visible(q,141.f,5.1f))sentinel(m,q,d);
  for(auto &q:s.law.watcher)if(float d=visible(q,111.f,1.72f))scout(m,q,d);
  if(float d=visible(s.law.ship,261.f,8.2f))lift(m,s.law.ship,d);
}
}
