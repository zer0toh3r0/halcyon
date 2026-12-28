// RAZORS / Local +X follows the cutting edge. Preserve hard bevels across the
// hollow grind and interpolate normals along its curve. The heel stays seated
// in the trunnion when the slide drives forward at the point of contact.
static void steelLeaf(MB &m,float strike,float heat){
  const auto back=S(0x48576a,M_METAL,.273f,0,.81f), coat=S(0x899aa5,M_METAL,.28f,0,.77f),
    bevel=S(0xe4f6fd,M_METAL,.153f,0,.87f), cut=S(0x344452,M_METAL,.288f,0,.56f),
    polish=S(0xfbfafa,M_METAL,.115f,0,.86f), graphite=S(0x1d2634,M_METAL,.292f,0,.62f),
    lumen=S(lerpM(rgb(0xff174d),rgb(0xffb49e),heat*.62f+strike*.30f),M_GLOW,.21f,.54f+.28f*strike);
  // A silver reed, a recessed channel carrying the heat signal and a rolled spine.
  const Finish finish[]={polish,bevel,coat,cut,graphite,lumen,back,graphite,bevel,cut};
  constexpr float y[]={-.98f,-.89f,-.53f,.13f,.24f,.32f,.423f,.48f,.78f,.938f,1.f};
  constexpr float z[]={0,.19f,.56f,1,.938f,.78f,.78f,.92f,.84f,.78f,0};
  constexpr int N=20;
  struct Section{float x,curve,rise,thick;};
  Section sections[N+1];
  for(int j=0;j<=N;j++){
    float u=float(j)/N, q=sinf(1.5707963f*u);
    // Retain a needle-like point with a slight recurve near the heel.
    float w=(.022f+.011f*smooth(.0f,.26f,q)-.009f*smooth(.38f,.76f,q))*(1-powf(q,9));
    sections[j]={.016f+(.542f+.055f*strike)*q,
                 -.012f*sinf(q*PI)+q*q*(.069f-.024f*strike),w,
                 (.010f-.004f*q)*(1-powf(q,6))};
  }
  for(float face:{-1.f,1.f}){
    auto pt=[&](int i,int j){auto &s=sections[i];return vec3{s.x,s.curve+y[j]*s.rise,face*z[j]*s.thick};};
    for(int k=0;k<10;k++){
      m.st=finish[k];
      uint32_t base=(uint32_t)m.out->v.size();
      for(int j=0;j<=N;j++){
        vec3 crossSection=pt(std::min(N-1,j),k+1)-pt(std::min(N-1,j),k);
        for(int p=k;p<=k+1;p++){
          vec3 a=pt(j,p),tangent=pt(std::min(N,j+1),p)-pt(std::max(j-1,0),p);
          m.vert(a,cross(tangent,crossSection)*face,{a.x,a.y});
        }
      }
      for(int j=0;j<N;j++){
        uint32_t q=base+2*j;
        if(face>0){
          if(j+1<N)m.tri(q,q+2,q+3);
          m.tri(q,q+3,q+1);
        }else{
          if(j+1<N)m.tri(q,q+3,q+2);
          m.tri(q,q+1,q+3);
        }
      }
    }
  }
  // Opposed clamp plates and a fastener at the root of the blade.
  for(float side:{-1.f,1.f}){
    m.st=graphite;
    m.roundBox({.045f,.0005f,side*.010f},{.048f,.0198f,.0047f},.0044f);
    m.st=back;
    m.cyl({.047f,-.003f,side*.013f},{.047f,-.003f,side*.017f},.0095f,.008f,12);
    m.st=bevel;
    m.cyl({.047f,-.003f,side*.017f},{.047f,-.003f,side*.018f},.0056f,.0051f,6);
    m.st=lumen;
    m.cyl({.065f,.007f,side*.0148f},{.082f,.007f,side*.0148f},.0015f,.0015f,6);
  }
}

// Local +X points up the forearm, +Y toward the outside of its gauntlet.
static void housing(MB &m,float reach,float heat,bool near,float travel=0){
  const auto ink=S(0x16212b,M_METAL,.34f,0,.46f), alloy=S(0x708495,M_METAL,.27f,0,.8f),
    steel=S(0xd0dce1,M_METAL,.212f,0,.84f), bronze=S(0xc1894b,M_METAL,.287f,0,.83f),
    black=S(0x16141a,M_RUBBER,.593f), red=S(0xf32e56,M_GLOW,.26f,.58f+.23f*reach);
  const float lift=near?0:.013f;
  auto radius=[&](float x){return .0374f+.077f*fabsf(x)+lift;};
  auto band=[&](float a,float b,float r,Finish f){
    m.st=f;m.cyl({a,0,0},{b,0,0},radius(a)+r,radius(b)+r,near?24:16);
  };
  band(-.143f,.012f,0,ink);
  for(float x:{-.136f,-.032f}){
    band(x,x+.029f,.003f,black);band(x+.006f,x+.023f,.0045f,alloy);
    band(x+.009f,x+.012f,.0049f,red);
  }
  // Two overlapping, dished vambrace shells follow the section of the arm.
  // Leave the inner wrist flexible. Bead the steel along the angled cut.
  for(float side:{-1.f,1.f}){
    auto vambrace=[&](float t,float u,float rise=0.f){
      float a=side*(.29f+1.79f*t);
      float x=lerpM(-.158f+.056f*t*t,-.004f-.041f*t,u);
      float r=radius(x)+.0055f+.004f*sinf(PI*u)+rise;
      return vec3{x,r*cosf(a),r*sinf(a)};
    };
    lcPanel(m,8,12,[&](float t,float u){return vambrace(t,u);},S(0x384454,M_METAL,.32f,0,.7f),side,{.139f,.096f},&black);
    lcCord(m,8,[&](float t){return vambrace(t,.99f);},.0016f,steel);
    for(int i=0;i<3;i++){
      float x=.19f+.119f*i;
      lcCord(m,6,[&](float f){return vambrace(.21f+.53f*f,x+.11f*f,.0009f);},.0027f,black);
      lcCord(m,5,[&](float f){return vambrace(.27f+.32f*f,x+.012f+.069f*f,.0022f);},.0011f,i==0?red:alloy);
    }
  }
  // Rounded clamshell with shoulders pulled in around the wrist.
  const float xx[]={-.16f,-.147f,-.105f,-.065f,-.036f,-.013f,.009f},
              hh[]={.004f,.011f,.019f,.021f,.020f,.017f,.012f},
              ww[]={.015f,.026f,.031f,.031f,.027f,.023f,.018f};
  Ring rings[7];
  for(int i=0;i<7;i++)
    rings[i]={{xx[i],radius(xx[i])+.006f,0},{0,hh[i],0},{0,0,ww[i]},
      i==0||i==6?ink.col:i==4?steel.col:alloy.col,M_METAL,.27f};
  m.st=alloy;m.loft(rings,7,near?18:12,true,.68f);
  for(float sign:{-1.f,1.f}){
    m.st=black;m.cyl({-.116f,.060f+lift,sign*.022f},{-.032f,.054f+lift,sign*.020f},.0071f,.0062f,9);
    m.st=bronze;m.cyl({-.103f,.061f+lift,sign*.022f},{-.062f,.058f+lift,sign*.021f},.0075f,.0068f,9);
    m.st=steel;m.cyl({-.063f,.058f+lift,sign*.021f},{.014f+reach*.014f,.056f+lift,sign*.017f},.0039f,.0045f,9);
    m.st=ink;m.cyl({-.018f,.052f+lift,sign*.014f},{-.018f,.052f+lift,sign*.027f},.015f,.013f,12);
    m.st=bronze;m.cyl({-.018f,.052f+lift,sign*.027f},{-.018f,.052f+lift,sign*.029f},.009f,.009f,10);
    if(near){
      m.st=black;m.cyl({-.018f,.052f+lift,sign*.029f},{-.018f,.052f+lift,sign*.030f},.005f,.005f,6);
      // A flexible lead bows as the slide comes back.
      vec3 last{-.119f,.058f+lift,sign*.021f};
      for(int n=1;n<=9;n++){
        float t=n/9.f,w=sinf(t*PI);
        vec3 to{-.119f+.093f*t,.058f+lift+.013f*w,sign*(.021f+.011f*w-.005f*t)};
        m.st=black;m.cyl(last,to,.0027f,.0027f,6,false);last=to;
      }
    }
  }
  // Recessed launch shoe and a tapered travelling lock. Its two cheeks
  // match the press fingers during the fitting and open under load.
  mat4 base=m.X;
  m.X=base*mTrans({0,travel,0});
  auto rail=[&](float t,float u){
    float a=2*u-1.f;
    float x=-.135f+.132f*t;
    float crown=sinf(PI*t);
    return vec3{x,lift+.068f+.011f*crown-.005f*a*a-.005f*t,a*(.009f+.009f*crown)};
  };
  lcPanel(m,18,8,rail,ink,-1,{.035f,.138f},&black);
  for(float side:{-1.f,1.f}){
    lcCord(m,14,[&](float f){return rail(f,.5f+side*.465f);},.002f,steel);
    lcCord(m,12,[&](float f){return rail(.074f+.85f*f,.5f+side*.24f);},.0016f,red);
  }
  for(int i=0;i<3;i++){
    float a=.31f+.122f*i-.08f*reach;
    lcPanel(m,2,6,[&](float t,float u){return rail(a+t*.048f+.033f*fabsf(u-.5f),.08f+.84f*u)+vec3{0,.0027f,0};},heat>.28f*i?bronze:alloy,-1,{.03f,.006f});
  }
  m.X=base;
}
static void blades(MB &b,const Snap &s,const View &v){
  if(!Chrome::blades() || s.mode!=PM_FOOT || (s.item&15)!=WP_FISTS || (s.flags&SNF_HIDE))return;
  const bool first=v.streetEyes;
  if(!first&&(len2(v.eye-s.sk.j[J_HEAD])<.42f*.42f || len2(v.eye-s.pos)>32*32))return;
  const float heat=sat(Chrome::rig.strain*.01f);
  const vec3 up{0,1,0};
  MB m=b;
  mat4 view;
  if(first){
    // Identical field-of-view correction and near-wall scale to the metro arms.
    auto w=under::frameOf(v.eye,norm(v.at-v.eye),v.roll,v.fov);
    for(int k=0;k<3;k++){
      view.m[k]=(&w.f.x)[k]*under::VM_S;
      view.m[k+4]=(&w.u.x)[k]*under::VM_S*w.wide;
      view.m[k+8]=(&w.r.x)[k]*under::VM_S*w.wide;
      view.m[k+12]=(&w.e.x)[k];
    }
  }
  const auto arc=under::streetArc();
  for(float side:{-1.f,1.f}){
    float blend=arc.side==side?arc.load:0;
    vec3 cut=arc.direction(side);
    const float lead=under::streetStrike(side,true);
    vec3 hand,fore,out,forward,bladeUp;
    if(first){
      const auto h=under::streetFist(side,true);
      hand=h.p;
      fore=norm(norm(hand-under::elbowOf(hand,side>0,under::AR_BAT,0))+qrot(h.q,{1,0,0})*.28f);
      out=norm(projPlane({0,.165f,side},fore));
      forward=norm(lerpM(vec3{1,.277f,-side*.065f},cut,blend));
      bladeUp={0,1,side*(.16f+.33f*blend)};
    }else{
      const int j=side<0?J_HAL:J_HAR;
      hand=s.sk.j[j];fore=norm(hand-s.sk.j[j-1]);
      vec3 f=yawDir(s.heading),across=cross(f,up)*side;
      out=norm(projPlane(across+f*.08f,fore));
      // Blade tips clear the coat tails and the ground while running.
      forward=norm(lerpM(norm(f*.91f+fore*.53f+across*.32f-up*.36f),
           f*cut.x+up*cut.y+cross(f,up)*cut.z,blend));
      bladeUp=norm(up+across*(.12f-.98f*blend));
    }
    const vec3 pivot=hand+out*(first?.056f:.069f)+fore*.002f;
    m.X=view*mTrans(hand)*mQuat(qbasis(fore,out));
    housing(m,lead,heat,first);
    m.X=view*mTrans(pivot)*mQuat(qbasis(forward,bladeUp));
    m.st=S(0x253443,M_METAL,.26f,0,.81f);m.ball({},{.027f,.026f,.022f},14,9);
    float slide=smooth(side<0?.02f:.23f,side<0?.78f:1.f,Chrome::rig.sleeve);
    if(slide>.018f){for(int a=0;a<3;a++){m.X.m[a]*=slide;m.X.m[a+4]*=.67f+.33f*slide;}steelLeaf(m,lead,heat);}
    if(lead>.02f){
      auto &k=R.light(xform(m.X,{.26f,0,0}),rgb(0xff2359)*(lead*.85f),first?.41f:1.04f);
      k.air=0;
    }
  }
}
