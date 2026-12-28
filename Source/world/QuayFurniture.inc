// Each square has two scales of street detail. Silhouette and shade remain
// in the distant mesh, hardware and individual goods enter at street detail.
  void quayMarket(bool old,bool nr){
    auto m=mb();
    auto timber=S(0x754836,M_WOOD,.67f),rail=S(old?0x253938:0x57463f,M_STEEL,.47f,0,.62f),
         brass=S(old?0xcf9546:0xcb5a28,M_METAL,.37f,.03f,.67f);
    const vec3 up{0,1,0};
    if(old){
      for(float x:{-921.f,-879.f}){
        float s=x< -900?1.f:-1.f;
        for(float z:{242.f,268.f,288.f}){
          vec3 a{x,CURB,z};
          m.st=rail;m.box(a+up*.48f,{1.f,.49f,3.8f});
          m.st=brass;m.box(a+up*.955f,{1.08f,.068f,3.88f});
          m.st=S(0x34281a,M_PLAIN,.89f);
          m.box(a+up*1.019f,{.948f,.031f,3.719f});
          auto led=S(0xffcc79,M_GLOW,.31f,.29f);
          if(nr){
            // Copper-capped riveted planters. Keep the lamp recessed
            // below the lip so the opposite bank isn't a line of glare.
            for(float q:{-1.f,1.f}){
              m.st=led;m.box(a+vec3{q*1.035f,.856f,0},{.033f,.021f,3.62f});
              m.st=timber;m.box(a+vec3{q*1.014f,.48f,0},{.026f,.32f,3.716f});
              m.st=brass;
              for(int j=-4;j<=4;j++)m.box(a+vec3{q*1.047f,.487f,j*.91f},{.021f,.372f,.03f});
              m.box(a+vec3{0,.146f,3.799f*q},{1.053f,.046f,.048f});
            }
          }
          for(int i=0;i<8;i++){
            vec3 c=a+vec3{.19f*sinf(i*1.78f),1.01f,-3.22f+i*.91f};
            // Folded, opaque lance leaves. The canopy cutout discarded the
            // old small planters' centres and exposed floating black flecks.
            for(int j=0;j<(nr?21:8);j++){
              float ph=i*3.51f+j*2.39996f+z*.8f;
              float k=.5f+.5f*cosf(j*7.54f+i);
              vec3 radial{cosf(ph),0,sinf(ph)},wing{-radial.z,0,radial.x};
              float reach=.29f+.41f*k,height=.33f+.52f*(1-k);
              vec3 tip=c+radial*reach+up*height,fold=c+(tip-c)*.55f+up*(.11f+.14f*k);
              vec3 lip=fold+(tip-fold)*.51f-up*.025f;
              vec3 w=wing*(.081f+.048f*k);
              m.st=S(j%4?0x609058:0xa7ba54,M_PLAIN,.49f,.029f);
              m.quad(c,fold+w,lip+w*.57f,tip);
              m.st=S(j%4?0x397457:0x4c814b,M_PLAIN,.41f,.019f);
              m.quad(c,tip,lip-w*.57f,fold-w);
            }
            if(nr&&i%3!=1){
              vec3 p=c+vec3{.109f*cosf(i*5.f),.76f+.182f*sinf(i*2.71f),.117f};
              m.st=S(0x436440,M_PLAIN,.66f);
              m.cyl(c,p,.016f,.008f,5,false);
              for(int j=0;j<5;j++){
                float t=TAU*j/5;
                m.st=S(i%2?0xf27a51:0xf3be79,M_PLAIN,.43f,.145f);
                m.ball(p+vec3{.077f*cosf(t),0,.077f*sinf(t)},{.062f,.044f,.058f},6,4);
              }
              m.st=led;m.ball(p+up*.032f,{.046f,.048f,.046f},6,4);
            }
          }
          m.st=rail;m.box(a+vec3{1.48f*s,.25f,0},{.29f,.253f,1.92f});
          m.st=timber;
          for(int i=0;i<5;i++)m.box(a+vec3{(1.19f+.16f*i)*s,.52f,0},{.067f,.033f,1.93f});
          if(nr)solidBox(a+vec3{-1,0,-3.8f},a+vec3{1,1.46f,3.8f},SF_CONCRETE);
        }
        // Mount the pole at the hem so it cannot cut through either printed face.
        for(float z:{251.f,280.f}){
          vec3 a{x+s*6,CURB,z},pole=a-vec3{s*1.04f,0,0};
          m.st=rail;m.cyl(pole,pole+up*7.9f,.091f,.059f,8);
          m.st=brass;m.cyl(pole+up*7.85f,pole+up*8.46f,.15f,.01f,7);
          m.box(a+up*7.6f,{1.23f,.049f,.061f});
          m.st=S(0x0e4642,M_CLOTH,.65f);
          m.box(a+up*5.55f,{1.01f,2.01f,.025f});
          m.st=brass;for(float k:{-.89f,.89f})m.box(a+vec3{k,5.55f,0},{.024f,2,.032f});
          for(float n:{-1.f,1.f})decal(m,a+vec3{-.79f*n,5.29f,.043f*n},{1.58f*n,0,0},{0,1.58f,0},quayDial,.37f);
          m.st=brass;m.box(a+up*3.58f,{1.03f,.057f,.069f});
        }
      }
      return;
    }
    for(float side:{-1.f,1.f}){
      float x=520+side*29;
      // Power is tapped from the crown and redistributed to three awnings.
      for(int k=0;k<3;k++){
        vec3 a{520+side*6,24-k*1.1f,944.f},b{520+side*32,8.29f,951+15.f*k};
        quayWire(m,a,b,3.8f,k==0);
        quayWire(m,a-up*.3f,b-up*.24f,4.22f,false);
      }
      for(int j=0;j<3;j++){
        vec3 a{x,CURB,955.f+j*9.f};
        if(nr){
          for(int i=0;i<6;i++){
            vec3 c=a+vec3{(i%3-1)*.92f,(i/3)*.51f,0};
            m.st=i%2?timber:rail;m.box(c+up*.236f,{.42f,.234f,.39f});
            m.st=brass;
            for(float q:{-.31f,.31f})m.box(c+vec3{q,.23f,0},{.031f,.249f,.416f});
          }
          solidBox(a+vec3{-1.36f,0,-.4f},a+vec3{1.36f,1.03f,.4f},SF_METAL);
        }
      }
      for(float z:{955.f,965.f,976.f}){
        float a=520+side*22;
        bool warm=(z==965)==(side>0);
        vec3 p{a,4.37f,z};
        m.st=rail;m.cyl(p,p+up*2.7f,.038f,.04f,6);
        m.cyl(p,p+up*.58f,.52f,.21f,10);
        m.st=S(warm?0xff994a:0x69edff,M_GLOW,.31f,.94f);m.cyl(p-up*.14f,p,.32f,.48f,10);
        if(nr)lights.push_back({p-up*.46f,rgb(warm?0xff803e:0x63dafa)*8.5f,11,{},0});
      }
    }
    quayStall({525,CURB,977},11,nr);
    quayStall({528.9f,CURB,966},15,nr);
    quayStall({501,CURB,975},14,nr);
    quayStall({545,CURB,951},18,nr);
    quayStall({493,CURB,967},19,nr);
    quayStall({536,CURB,975},12,nr);
    // Opposed food counters leave the north/south cut and the Drip queue open.
    for(float z:{955.f,969.f,980.f}){
      const vec3 c{514,CURB,z};
      m.st=rail;for(float s:{-1.f,1.f})m.box(c+vec3{0,.42f,s*1.72f},{.43f,.42f,.064f});
      m.st=timber;m.box(c+up*.89f,{.62f,.068f,2.22f});
      for(int k=-2;k<=2;k++){
        auto a=c+vec3{.24f*(k%2),.96f,k*.81f};
        m.st=S(k%2?0xaec4ba:0xa83922,M_TILE,.22f);m.cyl(a,a+up*.122f,.098f,.192f,9);
        m.st=S(0x8c4f27,M_PLAIN,.35f);m.cyl(a+up*.123f,a+up*.129f,.16f,.16f,9);
      }
      if(nr)solidBox(c+vec3{-.61f,0,-2.2f},c+vec3{.61f,.93f,2.2f},SF_CONCRETE);
    }
  }
