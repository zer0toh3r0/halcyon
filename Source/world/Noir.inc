  // Halcyon only. Draw custom marks into the existing venue atlas at load.
  // Position and colour choices are fixed. No draws from the simulation RNG.
  static void venueMark(Paint &p,int k,unsigned c) {
    constexpr unsigned ink=0x070d19, ivory=0xfff1d6;
    p.all(k==2?0x0b0b0c:ink);
    p.line(c,71,13,71,67,2);
    switch(k) {
      case 0:
        p.line(c,8,39,19,39,5); p.line(c,19,39,27,64,5);
        p.line(c,27,64,40,16,5); p.line(c,40,16,47,39,5); p.line(c,47,39,59,39,5);
        break;
      case 1:
        for(int j=0;j<3;j++){p.line(c,10+j*10,62,34,16+j*11,4);p.line(c,58-j*10,62,34,16+j*11,4);}
        break;
      case 2:
        p.ring(c,35,40,25,2); p.ring(c,35,40,20,2);
        p.poly(ivory,{{35,56},{22,28},{28,28},{35,44},{42,28},{48,28}});
        p.disc(c,35,28,3); break;
      case 3:
        for(int j=0;j<3;j++){p.line(c,13,36+j*10,34,47+j*10,4);p.line(c,34,47+j*10,55,36+j*10,4);}
        p.fill(c,21,17,26,12); break;
      case 4:
        p.poly(c,{{13,29},{13,51},{21,51},{21,60},{49,60},{49,51},{57,51},{57,29},{49,29},{49,21},{21,21},{21,29}});
        p.fill(ink,18,37,17,5);p.fill(ink,24,31,5,17);p.disc(ink,43,37,3);p.disc(ink,49,44,3);break;
      case 5:
        for(int u:{-1,1}){p.ring(c,34+12*u,43,12,4);p.disc(ivory,34+12*u,43,5);}
        p.poly(c,{{26,31},{42,31},{34,19}});break;
      case 6:
        p.fill(c,10,37,49,6);for(int u:{-1,1}){p.fill(ivory,21+u*7,24,5,32);p.fill(c,44+u*7,24,5,32);}
        break;
      case 7:
        p.line(c,10,21,35,64,4);p.line(0x9de7ff,35,64,59,21,4);
        p.line(c,10,21,59,21,4);p.line(ivory,7,37,28,37,3);p.line(ivory,28,37,59,47,3);break;
      case 8:
        for(int j=0;j<3;j++)p.line(c,10+15*j,19,27+15*j,61,8);break;
      default:
        p.poly(c,{{34,15},{10,34},{8,52},{25,44},{34,25},{41,47},{60,55},{57,36}});
        p.disc(0xb7ec50,34,57,7);break;
    }
  }

  // Local facade axes are x along the shop and z into the street. All these
  // details belong to the owning destructible tile and its existing light list.
  void venuePortal(MB m,const WWall &w,float x,float half,int k,unsigned c) {
    const bool gilt=k==2, forge=k==6, garden=k==9, prism=k==7;
    const unsigned key=gilt?0xffc465:forge?0xff7926:garden?0xb7e95e:c;
    const unsigned edge=gilt?0xffe6bc:forge?0xd4edff:garden?0x41f5ce:
                        prism?0x71e8ff:k==0?0xfd406c:k==1?0xff9f74:0xffe3bf;
    auto metal=S(gilt?0xb89356:forge?0x93644c:0x546173,M_METAL,gilt?.22f:.38f,0,.79f);
    auto dark=S(gilt?0x141111:0x14202c,M_METAL,.29f,0,.51f);
    auto slit=S(key,M_GLOW,.31f,.29f);
    auto lens=S(edge,M_GLOW,.37f,.54f);
    m.st=dark;m.box({0,4.52f,1.92f},{half,.16f,.31f});
    m.st=metal;m.box({0,4.66f,2.24f},{half,.033f,.05f});
    m.st=slit;m.box({0,4.41f,2.24f},{half,.026f,.034f});
    for(float side:{-1.f,1.f}) {
      float tip=side*(half-.29f);
      m.st=metal;wBeam(m,{tip,4.43f,.44f},{tip,4.31f,2.19f},.074f,.082f);
      m.st=lens;m.box({side*1.14f,4.345f,2},{.57f,.024f,.081f});
      if(half<2.1f)continue;
      float left=1.53f,right=half-.17f,mid=(right+left)*.5f,r=(right-left)*.5f;
      if(gilt){
        // Black marble bays with brushed brass flutes and floor uplights.
        m.st=S(0x111115,M_STONE,.17f,0,.12f);
        m.box({side*mid,1.48f,.49f},{r,1.43f,.09f});
        for(int j=0;j<8;j++){
          float q=left+(j+.5f)*r*.25f;
          m.st=metal;m.box({side*q,1.49f,.622f},{.036f,1.38f,.067f});
        }
        m.st=slit;m.box({side*mid,.14f,.606f},{r,.035f,.023f});
        m.st=metal;m.box({side*mid,2.95f,.6f},{r,.08f,.1f});
      }else if(forge){
        m.st=S(0x623428,M_CORRUGATE,.46f,0,.44f);
        m.box({side*mid,1.44f,.53f},{r,1.41f,.105f});
        for(int j=0;j<7;j++){
          m.st=metal;m.box({side*mid,.47f+j*.33f,.751f},{r,.071f,.117f});
          m.st=slit;m.box({side*mid,.572f+j*.33f,.669f},{r*.94f,.038f,.032f});
        }
        m.st=dark;wBeam(m,{side*right,.18f,.89f},{side*left,2.77f,.89f},.096f,.072f);
      }else if(prism || garden){
        // Laminated dichroic fins at Prism, climbing trellises at Eden.
        for(int j=0;j<6;j++){
          float t=j/6.f, a=side*(left+2*r*t),b=a+side*r/3;
          if(prism){
            m.st=S(j%2?0x403553:0x2d4669,M_METAL,.15f,.033f,.8f);
            wBeam(m,{a,.1f,.72f},{b,2.84f,.72f},r*.124f,.09f);
            m.st=j%2?slit:lens;wBeam(m,{a,.1f,.832f},{b,2.84f,.832f},.023f,.027f);
          }else{
            m.st=metal;m.cyl({a,.15f,.62f},{a,2.83f,.62f},.018f,.018f,5,false);
            // Scindapsus on fine vertical cables. Fold each blade along its
            // midrib to give passing headlamps two distinct faces to pick up.
            int count=6+int(3.f+2.9f*sinf(j*3.54f+side));
            for(int i=0;i<count;i++){
              float phase=(i*2.39f+j*8.112f)*side;
              float stem=a+.052f*cosf(phase), h=.55f+i*.182f;
              float dx=(i%2?.14f:-.14f)*(.92f+.27f*sinf(phase*3));
              float dy=.17f+.1f*sinf(phase);
              vec3 base{stem,h,.729f+.054f*cosf(phase)};
              vec3 tip=base+vec3{dx*1.44f,dy,.066f};
              vec3 joint=(tip+base)*.5f+vec3{0,.052f,.05f};
              vec3 wing=norm(vec3{-dy,dx,0})*(.088f+.022f*sinf(phase));
              m.st=S(i%3?0x2d6954:0x729344,M_PLAIN,.40f,.012f);
              m.quad(base,base+(joint-base)*.51f-wing*.7f,joint-wing,tip);
              m.st=S(i%3?0x174837:0x41733f,M_PLAIN,.34f,.018f);
              m.quad(base,tip,joint+wing,base+(joint-base)*.5f+wing*.72f);
            }
          }
        }
        if(garden){m.st=dark;m.box({side*mid,.26f,.64f},{r,.26f,.24f});
          m.st=lens;m.box({side*mid,.42f,.888f},{r,.026f,.028f});}
      }else{
        // A stepped musical meter only belongs to the clubs and the arcade.
        for(int j=0;j<8;j++){
          float a=side*(left+(j+.5f)*r*.25f),h=.35f+.66f*fabsf(cosf(j*.51f+k));
          m.st=metal;m.box({a,1.42f,.54f},{.048f,1.38f,.085f});
          m.st=k<2||k==4?slit:dark;m.box({a,1.48f,.64f},{.029f,h,.03f});
        }
      }
    }
    // Warm canopy pool and a shorter reflected wash, inset from the doorjamb.
    lights.push_back({wPt(w,x,4.18f,2.05f),rgb(edge)*7.5f,11.4f,
                      norm(w.n*.24f+vec3{0,-1,0}),.62f,{},false,.55f});
    lights.push_back({wPt(w,x,2.33f,1.33f),rgb(key)*2.95f,7.8f,{},0,w.r*.57f,false,.35f});
  }
