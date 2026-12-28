// The forward control cowl bridges the scuttle and the windscreen weatherstrip.
void cowl(){
  both(o.body,[&](Pen &k){
    k.m.st=paint;k.hy=0;
    k.grid(lin(0,1,n(28)),lin(0,1,n(6)),[&](float t,float a){
      float u=t*sh.uOf(sh.d.A[0].x);
      vec2 e=sh.lip(u,sh.over(u));
      return lerpM(vec3{e.x,sh.topY(e.x,e.y),e.y},sh.screen(false,sat(e.y/sh.G(0,0).z),0),a);
    });
  });
}
// Ladder rails run from the rear underride guard to the engine cradle.
// The cross bearers and mudguard radii reference the real axle and tyre sizes.
void chassis(float a,float deck, Finish lip,float fender=.044f){
  const float b=-s.half.x+.043f, w=s.half.z-.033f, mid=(a+b)*.5f, len=(a-b)*.5f;
  const float wy=s.wheelR,r=wy+(wy>.38f?.072f:.056f);
  MB m(&o.body);
  m.st=cast;m.roundBox({mid,deck-.054f,0},{len,.054f,w},.019f);
  m.st=gun;m.cyl({s.axR,wy,-w*.892f},{s.axR,wy,w*.892f},wy*.216f,wy*.216f,n(22));
  m.ball({s.axR,wy,0},{.153f,.146f,.211f},n(20),n(12));
  m.cyl({s.axR,wy,0},{s.axF,wy+.082f,0},.072f,.051f,n(12));
  m.st=tyre;m.bbox({a-.047f,sh.d.y0,-w*.771f},{s.axF+.25f,s.seat.y-.183f,w*.771f});
  for(int j=0;j<=4;j++){
    float x=lerpM(a-.118f,b+.124f,j*.25f);
    m.st=gun;m.box({x,deck-.157f,0},{.04f,.05f,w*.791f});
  }
  both(o.body,[&](Pen&k){
    MB &bld=k.m;
    bld.st=gun;bld.bbox({b+.062f,wy-.002f,w*.362f},{s.axF+.29f,deck-.142f,w*.511f});
    bld.st=cast;
    bld.cyl({s.axR-.291f,deck-.167f,w*.498f},{s.axR,wy,w*.626f},.047f,.035f,n(14));
    bld.st=tyre;
    const auto A=lin(-.061f,PI+.081f,n(41));
    auto arc=[&](float t,float sR,float z){return vec3{s.axR+cosf(t)*sR,wy+sinf(t)*sR,z};};
    k.grid(A,{w*.61f,w},[&](float t,float z){return arc(t,r,z);});
    bld.st=lip;k.grid(A,{0,.17f,.82f,1},[&](float t,float v){
      return arc(t,r+fender*v,w+.009f+.012f*sinf(v*PI));
    },15,nullptr,.021f);
    k.grid(A,{w*.699f,w+.006f},[&](float t,float z){return arc(t,r+fender,z);});
    bld.st=tyre;bld.roundBox({s.axR-r-.012f,wy*.626f,w*.826f},{.021f,wy*.366f,w*.161f},.011f);
    if(hi){
      bld.st=cast;bld.box({s.axR-r-.038f,wy*.395f,w*.826f},{.006f,.014f,w*.131f});
      bld.st=steel;
      for(float x:{s.axR-r-.166f,s.axR+r+.166f}){
        bld.cyl({x,deck-.162f,w*.55f},{lerpM(x,s.axR,.301f),wy+.138f,w*.855f},.018f,.018f,8);
      }
    }
  });
  const float y=wy+.127f,z=w*.675f;
  MB tail(&o.part[VP_BUMP_R]);tail.st=gun;tail.roundBox({b+.044f,y,0},{.077f,.116f,w},.039f);
  tail.st=cast;tail.roundBox({b+.059f,y-.11f,0},{.07f,.032f,w*.93f},.02f);
  o.plate[1]=mTrans({b-.052f,y,0})*mQuat(qbasis({0,0,1},{0,1,0}));
  o.plateOn[1]=VP_BUMP_R;o.tail={b-.043f,y,z};
  both(o.part[VP_BUMP_R],[&](Pen &k){
    MB &m=k.m;m.st=tyre;m.roundBox({b-.031f,y,z},{.017f,.077f,w*.292f},.016f);
    m.st=hvRed;m.roundBox({b-.047f,y,z},{.012f,.056f,w*.124f},.008f);
    m.st=hvAmber;m.roundBox({b-.047f,y,z+w*.196f},{.012f,.056f,w*.055f},.009f);
    m.st=steel;m.roundBox({b-.047f,y,z-w*.196f},{.012f,.056f,w*.055f},.009f);
  });
  if(hi && kind!=VK_CISTERN){
    // Short, rolled tips behind the chassis rail. The tanker has vertical
    // stacks ahead of the cylinder instead.
    const float h=wy-.073f,z=w*.385f,r=wy*.122f;
    exhaust(b-.057f,h,z,r,.354f,kind==VK_MANTICORE);
    for(float side:{1.f,-1.f}){
      if(side<0 && kind!=VK_MANTICORE)break;
      m.st=cast;
      m.cyl({b+.22f,h,side*z},{b+.397f,h,side*z},r*.913f,r*.898f,n(12));
      m.cyl({b+.397f,h,side*z},{b+.649f,h+.141f,side*z},r*.904f,r*.898f,n(12));
      m.cyl({b+.548f,h+.114f,side*z},{b+.774f,h+.114f,side*z},r*1.351f,r*1.348f,n(16));
    }
  }
  if(hi){
    for(int light:{LT_TAIL,LT_BRAKE,LT_REV,LT_IND_L}){
      bool rev=light==LT_REV, turn=light==LT_IND_L, brake=light==LT_BRAKE;
      pair(o.lit[light],o.lit[turn?LT_IND_R:light],[&](Pen &k){
        k.m.st=S(rev?0xe2ffff:turn?0xff9318:0xff1423,M_GLOW,.16f,brake?.41f:.222f);
        k.m.roundBox({b-(brake?.067f:.062f),y,z+(rev?-1:turn?1:0)*w*.196f},{.003f,brake?.049f:.031f,w*(rev||turn?.041f:.112f)},.002f);
      });
    }
  }
}
void cab(float cutR,float rear,float front,float cutF,float height,float peak,Finish rim){
  auto &c=sh.d;
  inner=gun;seatF=S(0x46525b,M_CLOTH,.71f);
  setHelm(.416f,.298f);o.helmTilt=.562f;o.helmR=s.half.z>.9f?.21f:.162f;
  flanks(rear,front,cutR,cutF,height,rim,.008f);
  glasshouse({{{0,.071f,0},{1,.103f,0},0}},.802f,.864f,rim,trim);
  seats({s.seat},0);cockpit(c.A[0].x-.085f,c.C[0].x+.034f,c.A[0].y-.019f,s.half.z-.174f,inner,s.seat.y-.359f,false);
  mirrors(front-.114f,c.A[0].y+.245f,rim,{.05f,.159f,.086f},true);
  hvArch(false,.042f,.019f,false,true);
  both(o.body,[&](Pen &k){
    hvFrame(k,rim,0,.977f,.87f,.962f,.024f,peak);
    hvFrame(k,steel,0,.951f,.952f,.97f,peak+.002f,peak+.006f);
    if(hi)for(int j=0;j<3;j++)
      hvFrame(k,hvAmber,.566f+j*.124f,.657f+j*.124f,.91f,.93f,lerpM(.024f,peak,.453f)+.005f,lerpM(.024f,peak,.65f)+.008f);
  });
  cowl();
  if(hi){
    if(kind==VK_BARGE||kind==VK_CISTERN)
      seat(o.body,{s.seat.x,s.seat.y-.012f,0},.211f,seatF,.212f,.264f);
    // Faded finish below the belt line, with road film gathered under the lip.
    auto servicePaint=[&](Mesh&m,float amount){
      for(Vtx &v:m.v)if(v.m[0]==M_CARPAINT){
        float low=smooth(c.A[0].y-.074f,c.y0,v.p.y);
        float dust=low*(.76f+.16f*sinf(18*v.p.x+13*v.p.z)+.08f*cosf(73*v.p.y-61*v.p.x));
        v.m[1]=MB::b8(.268f+amount*(.118f+.263f*dust));
      }
    };
    servicePaint(o.body,.56f);servicePaint(o.part[VP_DOOR_FL],.483f);servicePaint(o.part[VP_DOOR_FR],.532f);
  }
  signDoors((front+rear)*.5f,height-.117f,.465f);
}
void barge(){
  const auto &c=sh.d;
  cab(1.476f,1.598f,3.073f,3.252f,1.24f,.171f,gun);
  fascia(o.body,false,0,sh.uOf(3.252f),c.yF+.005f,{{0,.589f,.787f,1.226f},{.663f,1.172f,.858f,1.074f}},paint);
  grille(0,.589f,.787f,1.226f,0,7,cast,.079f);
  surround(o.body,false,0,.589f,.787f,1.226f,.025f,gun,.012f);
  headlamp(.663f,1.172f,.858f,1.074f,.074f,{{.771f,.957f,.078f},{.953f,.957f,.069f}},1.063f,1.172f,gun);
  surround(o.body,false,.663f,1.172f,.858f,1.074f,.017f,gun,.008f);
  bumper(false,c.y0,c.yF,.422f,.389f,.506f,gun,.032f);
  bumperStrip(false,.591f,.058f,.047f,cast);
  o.plate[0]=on(0,.608f,.077f);
  hvBand(o.body,HF_NOSE,gun,.638f,1.178f,1.112f,1.167f,.008f);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.656f,1.156f,1.127f,1.153f,.014f);
  chassis(1.293f,1.102f,gun);
  // Rollback recovery deck, grooved runways, winch drum & open headboard.
  MB m(&o.body);
  m.st=gun;m.cyl({1.093f,1.286f,-.483f},{1.093f,1.286f,.483f},.171f,.171f,n(26));
  for(float z:{-.45f,.45f}){
    m.st=ochre;m.cyl({1.093f,1.286f,z-.023f},{1.093f,1.286f,z+.023f},.197f,.197f,n(24));
  }
  if(hi)for(int j=-9;j<=9;j++){
    m.st=cast;m.cyl({1.093f,1.286f,j*.044f-.018f},{1.093f,1.286f,j*.044f+.018f},.174f,.174f,20,false);
  }
  for(int j=0;j<=4;j++){
    float y=1.266f+.211f*j;
    m.st=j==4?ochre:cast;m.cyl({1.22f,y,-1.03f},{1.22f,y,1.03f},.026f,.026f,n(12));
  }
  both(o.body,[&](Pen &k){
    auto &m=k.m;
    m.st=gun;
    m.roundBox({-1.09f,1.107f,.73f},{2.365f,.026f,.304f},.022f);
    m.roundBox({-1.11f,1.055f,1.099f},{2.36f,.084f,.028f},.021f);
    m.roundBox({1.216f,1.591f,.979f},{.072f,.543f,.065f},.032f);
    m.cyl({.612f,1.109f,.982f},{1.211f,1.775f,.982f},.052f,.052f,n(12));
    m.st=ochre;m.roundBox({-1.111f,1.048f,1.127f},{2.334f,.027f,.009f},.007f);
    m.st=gun;m.roundBox({-.106f,.612f,.762f},{.72f,.28f,.258f},.064f);
    m.st=cast;m.roundBox({-.106f,.612f,1.025f},{.662f,.227f,.016f},.013f);
    m.st=gun;m.roundBox({-.106f,.72f,1.043f},{.11f,.043f,.014f},.011f);
    if(hi){
      for(int j=0;j<7;j++){
        float x=-3.294f+.71f*j;
        m.st=cast;m.roundBox({x,1.059f,1.13f},{.088f,.061f,.013f},.011f);
        m.st=hvAmber;m.roundBox({x,1.057f,1.145f},{.067f,.024f,.005f},.004f);
      }
      m.st=cast;
      for(int j=0;j<26;j++)m.box({-3.341f+.171f*j,1.136f,.737f},{.014f,.004f,.277f});
    }
  });
  if(hi){
    // Fairlead rollers, cable wrapped across the drum and pinned towing eye.
    m.st=steel;
    for(float y:{1.195f,1.312f})m.cyl({.739f,y,-.273f},{.739f,y,.273f},.036f,.036f,16);
    for(float z:{-.264f,.264f}){
      m.st=gun;m.roundBox({.74f,1.221f,z},{.088f,.131f,.033f},.018f);
      m.st=ochre;m.cyl({.685f,1.174f,z},{.685f,1.336f,z},.03f,.03f,12);
    }
    m.st=steel;m.cyl({.981f,1.296f,0},{.723f,1.256f,0},.015f,.015f,12);
    m.cyl({.723f,1.256f,0},{.41f,1.126f,0},.015f,.015f,12);
    m.st=ochre;m.cyl({.45f,1.13f,0},{.34f,1.129f,0},.029f,.027f,12);
    auto eye=[](int j){float t=j*PI/8;return vec3{.276f+.076f*cosf(t),1.121f,.058f*sinf(t)};};
    for(int j=0;j<16;j++)m.cyl(eye(j),eye(j+1),.018f,.018f,8,false);
    for(float lr:{-1.f,1.f}){
      // Polished hydraulic rams with gaiters, outrigger pins and snubbers.
      vec3 a{.22f,1.132f,.837f*lr},b{1.219f,1.844f,.837f*lr};
      m.st=steel;m.cyl(a,b,.037f,.037f,12);
      m.st=cast;m.cyl(a,lerpM(a,b,.559f),.061f,.061f,16);
      for(int j=0;j<7;j++){
        float t=.324f+j*.034f;
        m.st=tyre;m.cyl(lerpM(a,b,t),lerpM(a,b,t+.023f),.068f,.068f,12);
      }
      m.st=ochre;
      for(auto p:{a,b})m.cyl(p-vec3{0,0,.069f},p+vec3{0,0,.069f},.071f,.071f,14);
      m.st=gun;m.cyl({.075f,1.137f,.838f*lr},{.361f,1.137f,.838f*lr},.064f,.064f,10);
      m.st=steel;m.cyl({-.757f,.435f,.711f*lr},{-.757f,.993f,.711f*lr},.082f,.082f,16);
    }
    both(o.body,[&](Pen &k){
      hvBead(k,HF_NOSE,steel,.052f,.549f,1.064f,1.102f,.011f,.027f,.009f);
      hvBead(k,HF_NOSE,steel,.052f,.549f,.918f,.956f,.011f,.027f,.009f);
    });
  }
  o.pivot[VP_TRUNK]={-3.452f,1.002f,0};
  MB tip(&o.part[VP_TRUNK]);tip.st=gun;tip.roundBox({-3.469f,1.039f,0},{.063f,.075f,1.086f},.027f);
  tip.st=ochre;tip.roundBox({-3.53f,1.029f,0},{.007f,.032f,1.037f},.005f);
}

// Box van with a rolled roof edge and shallow ribbed cargo flanks. The
// insulated hatch is a separate breakable part with its own hasps.
void tiller(){
  auto &c=sh.d;
  cab(.367f,.469f,1.596f,1.749f,.921f,.074f,cast);
  fascia(o.body,false,0,sh.uOf(1.749f),c.yF+.005f,{{0,.302f,.582f,.848f},{.408f,.78f,.594f,.861f}},paint);
  grille(0,.302f,.582f,.848f,3,7,gun,.044f);
  surround(o.body,false,0,.302f,.582f,.848f,.016f,cast);
  headlamp(.408f,.78f,.594f,.861f,.058f,{{.538f,.728f,.097f}},.677f,.78f,gun);
  surround(o.body,false,.408f,.78f,.594f,.861f,.012f,alu);
  bumper(false,c.y0,c.yF,0,0,0,gun);
  bumperStrip(false,.307f,.029f,.022f,cast);
  o.plate[0]=on(0,.392f,.038f);
  hvBand(o.body,HF_NOSE,gun,0,.913f,.89f,.969f,.011f);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.32f,.871f,.916f,.938f,.018f);
  chassis(.193f,.746f,gun,.032f);
  shellVan(o.body,false);
  MB end(&o.part[VP_TRUNK]);
  end.st=cast;end.roundBox({-1.947f,1.365f,0},{.03f,.603f,.714f},.026f);
  o.pivot[VP_TRUNK]={-1.948f,1.951f,0};
  if(hi){
    end.st=gun;for(int j=0;j<14;j++)end.box({-1.981f,.866f+j*.081f,0},{.005f,.006f,.686f});
    for(float z:{-.336f,.336f}){
      end.st=steel;end.cyl({-1.999f,.81f,z},{-1.999f,1.901f,z},.014f,.014f,10);
      end.st=ochre;end.roundBox({-2.f,1.06f,z},{.027f,.051f,.08f},.018f);
      end.st=tyre;end.cyl({-2.022f,1.06f,z},{-2.037f,1.06f,z},.022f,.021f,12);
    }
    MB m(&o.body);
    m.st=gun;m.roundBox({-.109f,.445f,0},{.291f,.137f,.724f},.031f);
    for(float lr:{-1.f,1.f}){
      m.st=alu;for(float x:{-.276f,.061f})m.roundBox({x,.444f,.726f*lr},{.02f,.135f,.008f},.006f);
      m.st=hvAmber;m.roundBox({-1.906f,1.989f,.68f*lr},{.068f,.026f,.061f},.014f);
    }
  }
}
void shellVan(Mesh &mesh,bool far){
  const Finish enamel=S(0xb9c1bd,M_METAL,.432f,0,.37f), blue=S(0x166578,M_METAL,.36f,0,.37f);
  MB m(&mesh);
  m.st=enamel;m.roundBox({-.86f,1.394f,0},{1.049f,.659f,.775f},.104f);
  if(far)return;
  both(mesh,[&](Pen &k){
    auto &m=k.m;
    m.st=blue;m.roundBox({-.856f,1.039f,.77f},{.963f,.152f,.019f},.016f);
    m.st=cast;m.roundBox({-.856f,.858f,.772f},{.942f,.013f,.018f},.011f);
    for(float x:{-1.831f,.111f}){
      m.st=gun;m.roundBox({x,1.356f,.75f},{.06f,.632f,.045f},.041f);
      if(hi){
        m.st=steel;for(float y:{.878f,1.011f,1.83f})m.cyl({x,y,.786f},{x,y,.805f},.017f,.014f,7);
      }
    }
    if(!hi)return;
    for(int j=0;j<4;j++){
      float y=1.293f+j*.171f;
      m.st=enamel;m.roundBox({-.861f,y,.779f},{.876f,.037f,.017f},.017f);
    }
  });
  if(hi)for(int lr:{-1,1})
    flag(mesh,mTrans({-.858f,1.034f,.796f*lr})*mQuat(qbasis({float(lr),0,0},{0,1,0})),.91f,.228f,CarSigns::packFreight[0],.027f);
}
// Pressurised tanker's end caps and cylinder share the same rolled section.
void vessel(Mesh &dst,bool far){
  const Finish zinc=S(0x849396,M_METAL,.287f,0,.76f),stripe=S(0x983620,M_METAL,.339f,0,.44f);
  Pen k(&dst);auto &m=k.m;
  vec3 axis{1,0,0},p{-3.89f,1.997f,0};
  m.st=zinc;
  k.turn(p,axis,{{.001f,0},{.382f,.028f},{.656f,.093f},{.782f,.189f},{.838f,.317f},
       {.853f,.461f},{.853f,4.809f},{.839f,4.914f},{.791f,5.013f},{.634f,5.145f},{.354f,5.208f},{.001f,5.241f}},far?13:hi?52:21);
  for(float x:{-.621f,-2.974f}){
    m.st=gun;m.roundBox({x,1.228f,0},{.25f,.135f,.729f},.105f);
    m.st=stripe;k.turn({x,p.y,0},axis,{{.848f,-.141f},{.865f,-.126f},{.865f,.126f},{.848f,.141f}},far?13:hi?52:21);
    if(hi&&!far){
      m.st=gun;k.turn({x,p.y,0},axis,{{.861f,-.046f},{.875f,-.043f},{.875f,.043f},{.861f,.046f}},52);
    }
  }
  if(far)return;
  for(float x:{-2.846f,.573f}){
    m.st=cast;k.turn({x,2.799f,0},{0,1,0},{{.256f,-.026f},{.248f,.091f},{.28f,.099f},{.28f,.133f},{.21f,.171f},{.001f,.171f}},n(32));
    if(hi)for(int i=0;i<8;i++){
      float a=PI*.25f*i;
      m.st=steel;m.cyl({x+cosf(a)*.223f,2.928f,.224f*sinf(a)},{x+cosf(a)*.223f,2.995f,.224f*sinf(a)},.019f,.017f,6);
    }
  }
  both(dst,[&](Pen &k){
    auto &m=k.m;
    m.st=cast;m.cyl({-3.617f,1.807f,.937f},{1.073f,1.807f,.937f},.073f,.073f,n(18));
    m.st=gun;m.roundBox({-1.265f,1.211f,.979f},{2.476f,.069f,.145f},.045f);
    m.st=ochre;m.roundBox({-1.265f,1.214f,1.122f},{2.433f,.019f,.011f},.009f);
    m.st=stripe;
    m.cyl({-3.42f,2.957f,.532f},{.99f,2.957f,.532f},.029f,.029f,n(14));
    for(float x:{-3.379f,-1.944f,-.539f,.967f}){
      m.cyl({x,2.581f,.532f},{x,2.957f,.532f},.026f,.026f,n(14));
      if(!hi)continue;
      m.st=cast;m.cyl({x,1.17f,.935f},{x,1.854f,.935f},.031f,.031f,10);
      m.st=gun;m.cyl({x-.046f,1.807f,.937f},{x+.046f,1.807f,.937f},.09f,.09f,16);
      m.st=stripe;
    }
  });
  if(!hi)return;
  // Side servicing manifold and a caged hose.
  for(int lr:{-1,1}){
    m.st=gun;m.roundBox({-.502f,.813f,.807f*lr},{.474f,.286f,.217f},.053f);
    for(float x:{-.773f,-.525f,-.276f}){
      m.st=cast;k.turn({x,.819f,lr*1.013f},{0,0,float(lr)},{{.081f,0},{.07f,.041f},{.089f,.068f},{.087f,.086f},{.001f,.086f}},16);
      m.st=ochre;m.roundBox({x,.819f,lr*1.108f},{.025f,.066f,.019f},.012f);
    }
    m.st=ink;m.roundBox({-1.809f,2.2f,.838f*lr},{.741f,.202f,.021f},.021f);
    flag(dst,mTrans({-1.809f,2.2f,.869f*lr})*mQuat(qbasis({float(lr),0,0},{0,1,0})),1.295f,.324f,CarSigns::packFreight[1],.024f);
  }
  m.st=gun;for(float z:{-.49f,-.069f})m.cyl({-3.953f,.928f,z},{-3.953f,2.878f,z},.027f,.027f,10);
  m.st=steel;for(int j=0;j<8;j++){
    float y=1.022f+j*.247f;
    m.cyl({-3.953f,y,-.492f},{-3.953f,y,-.068f},.019f,.019f,10);
    if(j==0||j==6)m.cyl({-3.953f,y,-.276f},{-3.454f,y,-.276f},.027f,.027f,10);
  }
}
void cistern(){
  auto &c=sh.d;
  cab(1.638f,1.757f,3.223f,3.536f,1.355f,.098f,gun);
  fascia(o.body,false,0,sh.uOf(3.536f),c.yF+.005f,{{0,.673f,.864f,1.256f},{.735f,1.118f,.841f,1.217f}},paint);
  grille(0,.673f,.864f,1.256f,1,15,gun,.091f);
  surround(o.body,false,0,.673f,.864f,1.256f,.029f,steel,.014f);
  headlamp(.735f,1.118f,.841f,1.217f,.066f,{{.884f,.935f,.079f},{.884f,1.117f,.084f}},1.033f,1.118f,gun);
  surround(o.body,false,.735f,1.118f,.841f,1.217f,.021f,gun,.009f);
  bumper(false,c.y0,c.yF,.396f,.416f,.554f,cast,.023f);
  bumperStrip(false,.678f,.096f,.041f,gun);
  hvBand(o.body,HF_NOSE,gun,.713f,1.227f,1.256f,1.303f,.011f);
  hvSignal(o.body,HF_NOSE,LT_HEAD_L,.746f,1.174f,1.267f,1.289f,.017f);
  o.plate[0]=on(0,.673f,.071f);
  chassis(1.431f,1.139f,cast);
  vessel(o.body,false);
  if(hi)for(float lr:{-1.f,1.f}){
    MB m(&o.body);
    m.st=cast;
    for(int j=0;j<2;j++)m.roundBox({1.93f,.341f+.156f*j,lr*1.052f},{.173f,.021f,.139f},.017f);
    m.st=gun;m.cyl({1.361f,.673f,.911f*lr},{1.361f,2.741f,.911f*lr},.073f,.073f,20);
    m.st=steel;m.cyl({1.361f,1.314f,.911f*lr},{1.361f,2.437f,.911f*lr},.096f,.096f,20);
    m.st=dark;m.cyl({1.361f,2.741f,.911f*lr},{1.361f,2.746f,.911f*lr},.059f,.059f,20);
  }
}