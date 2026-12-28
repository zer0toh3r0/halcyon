  // Springheel. X follows the tibia. The socket sits 83 mm outside its
  // centreline. All the sections below are concentric about that line.
  void greave(MB m,const mat4 &frame) const {
    m.X=frame;
    const Finish gun=S(0x263542,M_METAL,.34f,0,.73f),
      satin=S(0x677e8e,M_METAL,.29f,0,.79f),
      seal=S(0x111921,M_RUBBER,.64f),
      edge=S(0xafc3cf,M_METAL,.21f,0,.88f);
    const float stroke=powered?sat(test)*sat(wake):0.f;
    auto radial=[](float a){return vec3{0,cosf(a),-sinf(a)};};
    auto surface=[&](float x,float a,float h){
      return vec3{x,-.083f,0}+radial(a)*(.082f+x*.036f+h);
    };
    // A row describes axial position, angular half-span and relief in metres.
    // The returns at the long edges roll into the next part. Recompute the
    // normal from both tangents so the highlights also follow the taper.
    struct Row {float x,span,h;};
    auto panel=[&](Finish paint,float centre,float drop,std::initializer_list<Row> profile,int cuts=14){
      uint32_t first=uint32_t(m.out->v.size());
      int count=int(profile.size());
      auto point=[&](int i,int j){
        auto r=profile.begin()[j];
        float f=i==0?-1.f:i==cuts?1.f:((i-1)*2.f/(cuts-2)-1.f)*.958f;
        float turn=i==0||i==cuts?drop:i==1||i==cuts-1?.16f*drop:0;
        return surface(r.x,centre+r.span*f,r.h-turn);
      };
      for(int j=0;j<count;j++)for(int i=0;i<=cuts;i++){
        auto dx=point(i,std::min(j+1,count-1))-point(i,std::max(j-1,0));
        auto da=point(std::min(i+1,cuts),j)-point(std::max(i-1,0),j);
        m.st=paint;
        m.vert(point(i,j),norm(cross(dx,da)),{float(i)/cuts,float(j)/(count-1)});
      }
      m.grid(first,count-1,cuts);
    };
    // The flexible cuffs continue around the boot. Their inner lips tuck
    // under the trouser fabric. A thin exposed titanium hoop seats each fork.
    for(float side:{-1.f,1.f}){
      float c=side*.127f;
      uint32_t base=uint32_t(m.out->v.size());
      constexpr int slices=24;
      constexpr float xx[]={-.014f,-.013f,-.011f,-.007f,-.006f,.006f,.007f,.011f,.013f,.014f};
      constexpr float hh[]={-.028f,-.003f,.001f,.001f,.003f,.003f,.001f,.001f,-.003f,-.028f};
      for(int i=0;i<10;i++){
        m.st=(i==4||i==5)?satin:seal;
        float dx=xx[std::min(i+1,9)]-xx[std::max(i-1,0)];
        float dy=hh[std::min(i+1,9)]-hh[std::max(i-1,0)];
        for(int h=0;h<=slices;h++){
          float a=TAU*(h%slices)/slices;
          m.vert(surface(c+xx[i],a,hh[i]),norm(radial(a)*dx-vec3{dy,0,0}),{h/float(slices),i/9.f});
        }
      }
      m.grid(base,9,slices);
    }
    // Continuous saddle under both actuators. The ankle end narrows
    // against the upper boot. Chamfered ears carry the four trunnions.
    panel(gun,0,.019f,{
      {-.153f,.34f,-.017f},{-.15f,.59f,.001f},{-.142f,.81f,.005f},
      {-.128f,.90f,.006f},{-.106f,.86f,.005f},{-.066f,.72f,.003f},
      {.008f,.72f,.004f},{.069f,.85f,.004f},{.112f,.95f,.006f},
      {.132f,.96f,.006f},{.146f,.83f,.004f},{.152f,.58f,-.017f}
    },24);
    for(float side:{-1.f,1.f}){
      panel(satin,side*.683f,.007f,{
        {-.14f,.074f,.004f},{-.133f,.148f,.009f},{-.12f,.166f,.010f},
        {-.084f,.073f,.006f},{-.037f,.034f,.003f},{.056f,.062f,.005f},
        {.098f,.155f,.008f},{.125f,.225f,.012f},{.136f,.201f,.011f},{.143f,.125f,.002f}
      },8);
      // A polished rod slides into a moving lower cylinder. The gland,
      // scraper and ceramic sleeve travel together while the pins stay put.
      float angle=side*.492f;
      auto rod=[&](Finish paint,float a,float b,float r,float s,bool close=false){
        m.st=paint;
        m.cyl(surface(a,angle,.0125f),surface(b,angle,.0125f),r,s,12,close);
      };
      float stop=-.038f+.027f*stroke;
      rod(steel,-.076f,.121f,.0067f,.0067f);
      rod(black,-.126f,-.108f,.012f,.014f);
      rod(satin,-.108f,-.101f,.014f,.011f);
      rod(gun,-.101f,-.074f,.011f,.011f);
      rod(alloy,-.088f+stroke*.012f,stop-.009f,.0121f,.0121f,true);
      rod(brass,stop-.009f,stop-.005f,.0123f,.0123f);
      rod(gun,stop-.005f,stop,.0123f,.0098f);
      rod(seal,stop,stop+.004f,.0098f,.008f,true);
      rod(black,.049f,.059f,.0082f,.0115f,true);
      rod(satin,.059f,.095f,.0115f,.0115f);
      rod(hot,.095f,.098f,.0118f,.0118f);
      rod(gun,.098f,.126f,.0118f,.014f);
      for(float x:{-.125f,.125f}){
        vec3 p=surface(x,angle,.005f),n=radial(angle);
        m.st=gun;m.cyl(p,p+n*.018f,.016f,.015f,12);
        m.st=edge;m.cyl(p+n*.018f,p+n*.021f,.014f,.011f,12);
        m.st=black;m.cyl(p+n*.021f,p+n*.022f,.0063f,.0063f,6);
      }
    }
    // Docking channel remains on the leg during installation. The entire
    // fluted cartridge travels with the jaws before latching into the seat.
    panel(black,0,.009f,{
      {-.108f,.142f,.003f},{-.101f,.305f,.010f},{-.087f,.346f,.011f},
      {-.019f,.244f,.010f},{.048f,.294f,.011f},{.093f,.332f,.011f},
      {.104f,.284f,.009f},{.108f,.164f,.003f}
    });
    m.X=frame*mTrans({0,.16f*(1.f-sat(attach)),0});
    panel(satin,0,.008f,{
      {-.098f,.161f,.006f},{-.095f,.238f,.014f},{-.087f,.275f,.017f},
      {-.06f,.244f,.019f},{-.021f,.208f,.020f},{.031f,.235f,.021f},
      {.069f,.293f,.020f},{.087f,.298f,.018f},{.096f,.252f,.015f},
      {.099f,.151f,.006f}
    },16);
    panel(gun,0,.004f,{
      {-.086f,.107f,.017f},{-.080f,.199f,.020f},{-.044f,.151f,.022f},
      {.022f,.162f,.024f},{.067f,.227f,.022f},{.082f,.196f,.021f},{.088f,.101f,.016f}
    });
    // Paired ice-blue conductors converge towards the ankle and feed
    // through the sliding lock. Unpowered hardware keeps its dark lenses.
    for(float side:{-1.f,1.f}){
      auto point=[&](float x,float a,float h){return surface(x,side*a,h);};
      vec3 path[]={point(-.080f,.158f,.019f),point(-.060f,.141f,.021f),
                   point(-.018f,.104f,.0235f),point(.025f,.117f,.0243f),
                   point(.067f,.169f,.0227f),point(.080f,.146f,.0206f)};
      m.st=hot;
      for(int j=0;j<5;j++)m.cyl(path[j],path[j+1],j==0?.0008f:.0021f,j==4?.0008f:.0021f,7,false);
    }
    float lock=-.015f+.027f*stroke;
    panel(edge,0,.004f,{
      {lock-.015f,.046f,.024f},{lock-.009f,.087f,.027f},
      {lock+.008f,.086f,.027f},{lock+.013f,.047f,.023f}
    },8);
    m.st=black;m.cyl(surface(lock,0,.026f),surface(lock,0,.028f),.006f,.006f,8);
    m.st=hot;m.cyl(surface(lock,0,.028f),surface(lock,0,.029f),.0037f,.0034f,8);
  }
