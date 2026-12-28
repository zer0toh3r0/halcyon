// Included in Kit. The outer facade takes the precise span of a real tenancy.
// The interior is an open, independently supported bay. A ruined upper floor
// must never strand a static contact behind a new wall.
  inline static vec4 surgeryHeader[ChromeArt::count], surgeryPulse, surgeryLabel[ChromeArt::count],
                     surgeryBill[ChromeArt::count], surgeryWarning;

  static void surgerySigns(Sheet &A) {
    for(int i=0;i<ChromeArt::count;++i)surgeryHeader[i]=A.add(768,120,[i](Paint &p){
      unsigned c=ChromeArt::accent(i);
      constexpr unsigned backing[]={0x122933,0x300d25,0x191f24,0xd3e7ed,0x0d293a};
      const char *house[]={"BLUE VEIN","Second Kiss","COLD FORGE","aftercare","TIDEPOOL"};
      const char *face[]={F_COND,F_BRUSH,F_IMPACT,F_HELV,F_ROCK};
      const unsigned ink=i==3?0x183754:i==2?0xffbc68:0xf2fbfe,accent=i==3?0x2d6891:c;
      p.all(backing[i]);
      if(i==1||i==4)p.frame(accent,5,2);
      if(i==2)for(int j=0;j<5;++j)p.line(0xd38730,19+j*14,28,40+j*14,91,8);
      else {
        p.ring(accent,65,61,41,4);
        p.line(accent,39,61,91,61,14);p.line(accent,65,35,65,87,14);
      }
      p.text(house[i],face[i],i==1?86:78,322,59,ink,388);
      p.line(accent,539,17,539,103,2);
      p.text("PATCH",F_COND,55,563,76,accent,175,-1);
      p.text("CHROME   /   24H",F_VCR,18,565,27,ink,176,-1);
    });
    for(int i=0;i<ChromeArt::count;i++)surgeryLabel[i]=A.add(384,90,[i](Paint &p){
      p.all(0x111b25);
      p.fill(ChromeArt::sites[i].shell,0,0,95,90);
      for(int k=0;k<4;k++)p.line(0xb9f9ee,8+20*k,23,23+20*k,66,8);
      p.text("CHROME",F_COND,47,117,57,0xe6faff,252,-1);
      p.text("WALK-IN   SURGERY",F_VCR,16,119,14,ChromeArt::accent(i),232,-1);
    });
    surgeryWarning=A.add(240,60,[](Paint &p){
      p.all(0x1b2532);
      p.fill(0xf4c472,0,0,11,60);
      p.text("STERILE ZONE",F_COND,25,26,38,0xe1f6fc,197,-1);
      p.text("STAFF   ACCESS",F_VCR,13,26,14,0xe4c589,197,-1);
    });
    for(int i=0;i<ChromeArt::count;++i)surgeryBill[i]=A.add(216,304,[i](Paint &p){
      const unsigned light=ChromeArt::accent(i),color=ChromeArt::sites[i].shell;
      const char *trade[]={"BIONICS","EYE BAR","ARM WORKS","NEURO LAB","DIVE TECH"};
      const char *tip[]={"Walk-ins all night","Retinal calibration","Industrial prosthetics","Implant diagnostics","Pressure fittings"};
      p.all(0x0a1822);p.frame(color,4,3);
      for(int k=0;k<8;++k){
        p.line(color,19+k*25,67,19+k*25,241,1);
        p.line(color,19,66+k*25,194,66+k*25,1);
      }
      p.text(trade[i],F_COND,36,108,267,0xf3ffff,180);
      p.text(tip[i],F_HELV,17,108,45,light,176);
      p.fill(light,18,16,111,8);
      for(int j=0;j<15;++j)p.fill(j%4==0?color:0xb6dcea,139+j*4,15,1+(j&1),11);
      if(i==0||i==2){
        // Jointed forearm schematic with splayed digits.
        p.poly(color,{{76,79},{91,118},{73,161},{115,179},{143,150},{127,112},{137,77}});
        for(float x:{84.f,127.f})p.line(0xbde2e4,x,82,lerpM(x,105,.24f),128,4);
        for(int j=0;j<5;++j){
          float x=72+16*j,h=j==0?165:224-4*abs(2-j),u=x+(j-2.5f)*8;
          p.line(0xe4f6fb,107,124,x,154,6);
          p.line(light,x,154,u,(h+154)*.5f,7);p.line(0xe4f6fb,u,(h+154)*.5f,u+3*(j-2),h,6);
          p.disc(0x0a1822,x,154,5);p.ring(light,x,154,5,2);
        }
        p.disc(0x122731,107,124,13);p.ring(light,107,124,12,3);
      }else{
        p.disc(0x0e1c2a,107,154,67);
        for(int j=0;j<36;++j){
          float a=j*TAU/36;
          p.line(0xdaefff,107+59*cosf(a),154+59*sinf(a),107+64*cosf(a),154+64*sinf(a),j%3?1:3);
        }
        p.ring(light,107,154,50,5);p.ring(color,107,154,31,9);p.ring(0xe0ffff,107,154,22,2);
        if(i==4)p.line(light,107,154,130,189,4);
        else p.disc(light,122,168,9);
      }
    });
    surgeryPulse=A.add(320,192,[](Paint &p){
      p.all(0x071925);
      p.text("VITAL   /   01",F_VCR,20,12,168,0xa9d6ec,196,-1);
      p.text("72",F_COND,57,279,145,0xa6ffe4,60);
      p.text("BPM",F_VCR,14,279,112,0xa6ffe4,60);
      for(int k=0;k<7;k++)p.line(0x154253,13,31+k*17,224,31+k*17,1);
      for(int k=0;k<13;k++)p.line(0x154253,13+k*17,30,13+k*17,129,1);
      for(int k=0;k<3;++k){
        float x=14+k*69;
        vec2 pts[]={{0,74},{8,74},{12,83},{16,74},{20,74},{23,63},{28,125},{33,41},{37,74},{45,74},{51,84},{57,84},{62,74},{69,74}};
        for(int j=1;j<int(std::size(pts));++j)p.line(0x51fce0,x+pts[j-1].x,pts[j-1].y,x+pts[j].x,pts[j].y,2.4f);
      }
      p.text("O2",F_VCR,16,278,75,0x8dbaff,54);
      p.text("99",F_COND,39,278,43,0xc8e5ff,59);
      for(int j=0;j<20;j++)p.fill(j<17?0xffba57:0x435369,13+j*10,10,7,9);
    });
  }


  // Street coordinates in this routine are relative to the centreline of
  // the treatment room. Masonry is at -1.06, the counter at +1.07 and the
  // soffit of the district's continuous shop cornice at 4.37 above the curb.
  void surgeryFront(MB m,int i,bool nr) {
    const auto &site=ChromeArt::sites[i];
    const float h=site.half-.046f,mid=(2.30f+h)*.5f,sideWidth=h-2.30f;
    const auto gun=S(0x1b2532,M_METAL,.31f,0,.68f), dark=S(0x0b121a,M_METAL,.43f,0,.35f),
      silver=S(0x9caab5,M_METAL,.22f,0,.85f), copper=S(0xc38d56,M_METAL,.26f,0,.79f),
      steel=S(0x47535d,M_STEEL,.43f,0,.54f),chalk=S(0xd0e0e5,M_METAL,.27f,0,.35f),
      black=S(0x10121a,M_RUBBER,.64f),lens=S(0x173444,M_WINDOW,.15f,.024f),
      warm=S(0xffbb60,M_GLOW,.31f,.44f), ice=S(0xedffff,M_GLOW,.30f,.43f),
      neon=S(site.light,M_GLOW,.32f,.49f), shell=S(site.shell,M_METAL,.33f,0,.48f),
      cedar=S(0x654130,M_WOOD,.56f), lacquer=S(0x4b152f,M_METAL,.25f,0,.52f),
      iron=S(0x805038,M_CORRUGATE,.59f,0,.58f), hazard=S(0xc17b2a,M_STEEL,.58f,0,.48f);
    const Finish frame[]={cedar,lacquer,steel,chalk,gun};
    const Finish trim[]={copper,copper,hazard,silver,copper};
    const Finish liner[]={S(0x172b32,M_METAL,.39f),S(0x2d0e25,M_METAL,.32f),
      S(0x414347,M_CORRUGATE,.66f),S(0x96aab8,M_STEEL,.34f),S(0x243b4e,M_STEEL,.53f)};
    auto box=[&](Finish f,vec3 p,vec3 half,float r=0.f){
      m.st=f;if(r>0&&nr)m.roundBox(p,half,r);else m.box(p,half);
    };
    auto tube=[&](Finish f,vec3 a,vec3 b,float r,int n=9){
      m.st=f;m.cyl(a,b,r,r,n);
    };
    auto bead=[&](Finish f,vec3 p,vec3 r,int n=9){m.st=f;m.ball(p,r,n,std::max(5,n/2));};
    auto beam=[&](Finish f,vec3 a,vec3 b,float r){m.st=f;wBeam(m,a,b,r,r);};
    auto ring=[&](Finish f,vec3 p,float r,float w,float a=0,float z=TAU,int n=28){
      auto point=[&](float t){return p+vec3{r*cosf(t),r*sinf(t),0};};
      for(int k=0;k<n;k++){
        vec3 u=point(lerpM(a,z,float(k)/n)),v=point(lerpM(a,z,(k+1.f)/n));
        vec3 extra=norm(v-u)*(.16f*w);
        tube(f,u-extra,v+extra,w,7);
      }
    };
    auto bolt=[&](float x,float y,float z,float r=.029f){
      tube(silver,{x,y,z-.004f},{x,y,z+.016f},r,6);
      tube(dark,{x,y,z+.016f},{x,y,z+.018f},r*.43f,6);
    };
    auto poster=[&](float x,float y,float z,float w){
      float a=w*.5f,b=w*.704f;
      box(gun,{x,y,z-.033f},{a+.05f,b+.05f,.046f},.018f);
      decal(m,{x-a,y-b,z+.017f},{w,0,0},{0,2*b,0},surgeryBill[i],.225f);
      box(neon,{x,y+b+.041f,z+.023f},{a*.82f,.007f,.009f});
    };

    // Anchor each jamb to the existing spandrel. There is no second store
    // sign or window behind this tenancy. The lintel carries all five fronts.
    box(liner[i],{0,3.376f,-.076f},{h,1.016f,1.022f});
    box(frame[i],{0,4.274f,.571f},{h,.095f,.589f},.034f);
    for(float side:{-1.f,1.f}){
      box(liner[i],{mid*side,1.193f,-.097f},{sideWidth*.50f,1.219f,.999f});
      box(frame[i],{side*(h-.096f),2.167f,.96f},{.096f,2.185f,.129f},.028f);
      box(trim[i],{side*(h-.106f),2.124f,1.099f},{.015f,1.994f,.012f});
      box(frame[i],{side*2.293f,1.279f,.914f},{.119f,1.31f,.149f},.022f);
      box(trim[i],{side*2.293f,.129f,.959f},{.138f,.146f,.134f},.02f);
      box(gun,{mid*side,.088f,.937f},{sideWidth*.47f,.114f,.085f});
    }
    const float plate=i==0?2.45f:i==1?2.75f:i==2?3.04f:i==3?2.42f:2.88f;
    const float height=plate*.3115f,y=i==0?3.701f:i==1?3.65f:i==2?3.593f:i==3?3.65f:3.595f;
    box(trim[i],{0,y,1.063f},{plate+.115f,height*.5f+.083f,.142f},.058f);
    box(dark,{0,y,1.204f},{plate+.055f,height*.5f+.035f,.023f},.019f);
    decal(m,{-plate,y-height*.5f,1.242f},{plate*2,0,0},{0,height,0},surgeryHeader[i],i==3?.22f:.41f);
    // Double-faced projecting cross above head height reads along the street.
    const float sx=(h-.437f)*(i==1||i==4?-1:1);
    for(float v:{3.55f,4.064f})tube(trim[i],{sx,v,.90f},{sx,v,1.888f},.036f);
    box(gun,{sx,3.81f,1.967f},{.072f,.417f,.421f},.064f);
    for(float side:{-1.f,1.f}){
      box(neon,{sx+side*.075f,3.81f,1.967f},{.015f,.289f,.094f},.012f);
      box(neon,{sx+side*.075f,3.81f,1.967f},{.017f,.094f,.289f},.012f);
    }
    box(neon,{sx,3.81f,2.387f},{.024f,.291f,.017f});
    if(!nr)return;

    // An apron holds up to the crossing feet on the market's main pavement.
    // Keep the entire walk from the approach marker to the curb step-free.
    box(dark,{0,.006f,1.509f},{2.244f,.014f,.532f},.008f);
    for(int k=-5;k<=5;k++){
      box(steel,{k*.402f,.022f,1.507f},{.194f,.004f,.498f});
      for(float z:{1.33f,1.718f})box(dark,{k*.402f,.028f,z},{.134f,.002f,.015f});
    }
    for(float side:{-1.f,1.f}){
      box(neon,{2.121f*side,.030f,1.529f},{.018f,.006f,.412f});
      for(int k=0;k<3;++k)box(trim[i],{side*(2.265f+.088f*k),.012f,1.49f},{.022f,.005f,.376f});
      bolt(side*(plate+.078f),y,1.204f,.023f);
    }
    box(gun,{0,2.477f,.182f},{2.316f,.12f,1.26f});
    box(ice,{.15f,2.347f,1.008f},{1.362f,.024f,.059f},.012f);
    // Staff entrance gets material-appropriate jambs, handles, key reader
    // and identification. The player-facing opening is always the counter.
    auto staff=[&](float x,float width,Finish surface,bool frosted){
      float w=width*.5f;
      box(gun,{x,1.247f,.921f},{w+.093f,1.26f,.049f},.042f);
      box(surface,{x,1.212f,.962f},{w,1.203f,.039f},.025f);
      for(float s:{-1.f,1.f}){
        box(trim[i],{x+s*(w+.032f),1.244f,1.007f},{.023f,1.219f,.014f});
        if(frosted){
          box(lens,{x+s*w*.463f,1.509f,1.01f},{w*.402f,.738f,.027f},.022f);
          for(int k=0;k<6;k++)box(steel,{x+s*w*.463f,1.276f+.034f*k,1.042f},{w*.389f,.009f,.004f});
          tube(silver,{x+s*.085f,.871f,1.067f},{x+s*.085f,1.33f,1.067f},.017f);
        }
      }
      if(!frosted){
        box(dark,{x,1.712f,1.018f},{w*.715f,.245f,.024f},.022f);
        box(lens,{x,1.712f,1.046f},{w*.636f,.173f,.017f},.016f);
        tube(trim[i],{x+w*.61f,.723f,1.063f},{x+w*.61f,1.21f,1.063f},.028f);
      }
      const float c=std::min(.53f,w*.9f);
      decal(m,{x-c,.366f,1.016f},{2*c,0,0},{0,c*.5f,0},surgeryWarning,.11f);
      box(gun,{x+w+.084f,1.34f,1.055f},{.073f,.124f,.043f},.018f);
      box(warm,{x+w+.084f,1.378f,1.104f},{.042f,.013f,.009f});
    };
    // Finish the exposed side returns in the district materials.
    for(float s:{-1.f,1.f}){
      float x=(h+.004f)*s;
      box(frame[i],{x,1.28f,-.136f},{.018f,1.279f,.927f});
      for(int k=0;k<5;k++)box(gun,{x+.018f*s,.48f+.092f*k,.134f},{.008f,.025f,.387f});
    }
    if(i==0){
      // Lowmarket. Amber paper lanterns and split canvas valance sit just
      // below the painted timber eave of the covered bazaar.
      const auto cloth=S(0x135559,M_CLOTH,.71f),seam=S(0xdca15a,M_CLOTH,.69f);
      for(float s:{-1.f,1.f})for(int j=0;j<10;j++)
        box(j%4?cedar:gun,{s*(2.426f+j*.14f),1.844f,.91f},{.046f,1.73f,.044f},.011f);
      poster(-mid,1.315f,1.026f,1.077f);
      staff(mid-.034f,1.055f,cedar,false);
      box(cedar,{0,3.148f,1.02f},{h,.052f,.114f});
      for(int j=0;j<15;j++){
        float w=h*2/15,x=-h+w*j;
        vec3 a{x,3.205f,1.061f},b{x,2.875f,1.91f},u{w-.007f,0,0};
        m.st=j%5==0?seam:cloth;
        m.quad(b,b+u,a+u,a);m.quad(a,a+u,b+u,b);
        float len=.105f+.067f*sinf(j*1.98f)*sinf(j*1.98f);
        box(m.st,{x+w*.5f,2.875f-len,1.896f},{w*.48f,len,.019f});
        box(seam,{x+w*.5f,2.884f-len*2,1.917f},{w*.46f,.012f,.004f});
      }
      for(float s:{-1.f,1.f}){
        beam(cedar,{s*2.29f,2.33f,1.05f},{s*2.29f,2.864f,1.875f},.036f);
        for(int j=0;j<2;j++){
          float x=s*(2.755f+.52f*j),y=2.27f+j*.073f;
          tube(dark,{x,2.993f,1.517f},{x,y+.205f,1.517f},.012f);
          bead(warm,{x,y,1.517f},{.146f,.207f,.146f},14);
          for(float q:{-1.f,1.f})tube(cedar,{x,y+q*.17f,1.517f},{x,y+q*.22f,1.517f},.091f);
          for(int k=-2;k<=2;k++){
            float r=.147f*sqrtf(1-.077f*k*k);
            tube(copper,{x,y+k*.057f-.004f,1.517f},{x,y+k*.057f+.004f,1.517f},r,16);
          }
        }
        lights.push_back({site.base+vec3{3.032f*s,2.12f,1.648f},rgb(0xffa758)*1.58f,4.1f,{},0,{.172f,0,0},false,.146f});
      }
    }else if(i==1){
      // Lantern Row. Ruby enamel, gilt fins and an elliptical theatre visor.
      // Twin concentric loops frame the optical studio display.
      const auto plum=S(0x230f27,M_METAL,.24f,0,.49f),rose=S(0xff92bd,M_GLOW,.31f,.39f);
      for(float s:{-1.f,1.f}){
        box(lacquer,{mid*s,1.915f,.929f},{sideWidth*.428f,1.82f,.034f});
        for(int j=0;j<17;j++){
          float x=(2.648f+.158f*j)*s;
          box(j%4?plum:copper,{x,1.97f,.965f},{.021f,1.826f,.024f});
        }
      }
      staff(mid,1.79f,plum,true);
      tube(gun,{-mid,1.431f,.957f},{-mid,1.431f,1.025f},1.102f,44);
      ring(copper,{-mid,1.431f,1.047f},1.067f,.028f,0,TAU,40);
      ring(neon,{-mid,1.431f,1.058f},.99f,.022f,0,TAU,40);
      ring(rose,{-mid,1.431f,1.052f},.951f,.011f,0,TAU,40);
      poster(-mid,1.426f,1.061f,.901f);
      for(float s:{-1.f,1.f}){
        float x=mid*s;
        ring(neon,{x,1.359f,1.095f},1.31f,.03f,0,PI,26);
        for(float t:{-1.f,1.f})tube(neon,{x+t*1.31f,.141f,1.095f},{x+t*1.31f,1.359f,1.095f},.03f);
      }
      auto marquee=[&](float k){return vec3{(h-.044f)*cosf(k),2.831f,1.01f+1.141f*sinf(k)};};
      for(int n=0;n<40;n++){
        vec3 a=marquee(n*PI/40),z=marquee((n+1)*PI/40),c=(a+z)*.5f;
        beam(lacquer,a,z,.144f);beam(neon,a+vec3{0,.098f,.15f},z+vec3{0,.098f,.15f},.018f);
        m.st=plum;m.quad(a,z,{z.x,2.831f,.889f},{a.x,2.831f,.889f});
        bead(rose,c+vec3{0,-.041f,.151f},{.033f,.033f,.033f},8);
      }
      for(float s:{-1.f,1.f})lights.push_back({site.base+vec3{mid*s,1.73f,1.394f},rgb(0xff427b)*1.58f,5.6f,{},0,{0,.32f,0},false,.18f});
    }else if(i==2){
      // Rustline. An old machining cellar. The air handler, exposed coolant
      // feeds and the numbered truss sit in the same rusted steel reveal.
      box(iron,{0,3.499f,.952f},{h-.10f,.817f,.056f});
      for(float s:{-1.f,1.f}){
        box(iron,{mid*s,1.37f,.938f},{sideWidth*.47f,1.186f,.043f});
        for(int k=0;k<6;k++){
          float x=s*(2.50f+k*.927f);
          box(steel,{x,1.357f,.993f},{.062f,1.164f,.042f});
          for(float y:{.324f,2.382f})bolt(x,y,1.037f);
        }
        for(int k=0;k<3;k++){
          float y=3.294f+.338f*k;
          tube(k==1?hazard:gun,{3.25f*s,y,1.114f},{(h-.21f)*s,y,1.114f},.12f);
          for(float x:{3.39f,5.164f,h-.38f})tube(steel,{(x-.037f)*s,y,1.114f},{(x+.037f)*s,y,1.114f},.156f);
        }
      }
      staff(5.77f,1.592f,gun,false);poster(3.627f,1.303f,1.085f,1.127f);
      for(float x:{-5.892f,-3.794f}){
        box(gun,{x,1.39f,1.073f},{.981f,.982f,.069f},.049f);
        tube(black,{x,1.39f,1.138f},{x,1.39f,1.156f},.842f,30);
        ring(steel,{x,1.39f,1.163f},.874f,.054f,0,TAU,30);
        for(int j=0;j<8;j++){
          float a=j*PI*.25f;
          auto fan=[&](float r,float bias){return vec3{x+r*cosf(a+bias),1.39f+r*sinf(a+bias),1.181f};};
          m.st=steel;m.quad(fan(.18f,0),fan(.791f,.24f),fan(.769f,.64f),fan(.18f,.59f));
          beam(gun,{x,1.39f,1.222f},fan(.844f,0),.019f);
        }
        for(int j=1;j<=4;j++)ring(dark,{x,1.39f,1.225f},j*.171f,.013f);
        tube(hazard,{x,1.39f,1.14f},{x,1.39f,1.263f},.16f,18);
        bolt(x,1.39f,1.263f,.061f);
      }
      box(steel,{0,2.747f,1.348f},{h,.163f,.457f});
      for(int j=0;j<32;j++){
        float x=(j-16)*(h-.03f)/16;
        beam(j%2?hazard:dark,{x,2.565f,1.836f},{x+.192f,2.929f,1.836f},.103f);
      }
      for(float side:{-1.f,1.f}){
        box(gun,{side*2.544f,1.32f,1.149f},{.11f,1.298f,.067f});
        beam(hazard,{side*2.544f,2.017f,1.169f},{side*2.544f,2.596f,1.67f},.041f);
        box(ice,{side*2.006f,2.543f,1.358f},{.666f,.055f,.193f},.026f);
        // Shielded tungsten worklights graze the fan guards and service door.
        box(gun,{mid*side,2.53f,1.627f},{.819f,.071f,.132f},.034f);
        tube(warm,{mid*side-.748f,2.466f,1.628f},{mid*side+.748f,2.466f,1.628f},.043f,12);
        for(int k=-3;k<=3;++k)box(steel,{mid*side+.236f*k,2.445f,1.628f},{.011f,.027f,.124f},.009f);
        lights.push_back({site.base+vec3{mid*side,2.386f,1.777f},rgb(0xffbf79)*2.65f,4.7f,{},0,{.71f,0,0},false,.164f});
      }
    }else if(i==3){
      // Glassworks. Ceramic pressure doors and twin pale lab walls.
      // The suspended double helix runs in a glass-backed display niche.
      for(float side:{-1.f,1.f}){
        box(chalk,{side*mid,1.765f,.949f},{sideWidth*.481f,1.677f,.135f},.118f);
        box(lens,{side*mid,1.439f,1.083f},{sideWidth*.392f,1.163f,.079f},.075f);
        for(int j=0;j<6;j++)box(j==2?neon:silver,{side*mid,2.762f+.091f*j,1.079f},{sideWidth*.318f,.014f,.025f},.011f);
      }
      box(chalk,{0,2.872f,1.389f},{h,.139f,.412f},.129f);
      box(neon,{0,2.855f,1.799f},{h-.24f,.017f,.012f},.012f);
      for(float side:{-1.f,1.f})box(chalk,{side*2.307f,1.4f,1.081f},{.175f,1.37f,.149f},.114f);
      // A sealed iris and card reader on the service side.
      for(float s:{-1.f,1.f}){
        box(silver,{mid+s*.47f,1.36f,1.163f},{.461f,1.017f,.04f},.034f);
        box(chalk,{mid+s*.47f,1.37f,1.211f},{.424f,.951f,.024f},.019f);
        box(shell,{mid+s*.47f,1.634f,1.248f},{.342f,.325f,.021f},.019f);
        box(neon,{mid+s*.433f,1.139f,1.253f},{.295f,.01f,.009f});
      }
      decal(m,{mid-.376f,.647f,1.244f},{.752f,0,0},{0,.188f,0},surgeryWarning,.16f);
      for(int j=0;j<=32;j++){
        auto point=[&](int k,float s){
          float a=k*TAU/24.f;
          return vec3{-mid+.442f*cosf(a)*s,.509f+k*.057f,1.357f+.134f*sinf(a)*s};
        };
        for(float s:{-1.f,1.f})if(j)tube(s<0?neon:ice,point(j-1,s),point(j,s),.026f,8);
        if(j%2==0)tube(silver,point(j,-1),point(j,1),.012f,7);
      }
      for(float y:{.457f,2.357f})box(chalk,{-mid,y,1.269f},{.792f,.053f,.234f},.041f);
      lights.push_back({site.base+vec3{-mid,1.285f,1.47f},rgb(0x85ecff)*1.41f,3.72f,{},0,{0,.196f,0},false,.12f});
    }else{
      // Blackwater. Riveted bulkheads, salvage brass and the pressure
      // hatch of the divers' co-op. Two banks of cylinder valves flank it.
      for(float s:{-1.f,1.f}){
        box(shell,{mid*s,1.942f,.926f},{sideWidth*.47f,1.819f,.068f},.054f);
        for(int j=0;j<6;j++){
          float x=(2.594f+j*.878f)*s;
          box(steel,{x,1.784f,.995f},{.041f,1.641f,.038f},.018f);
          for(float y:{.271f,2.69f,3.248f})bolt(x,y,1.033f);
        }
        tube(copper,{s*3.018f,3.594f,1.092f},{s*(h-.271f),3.594f,1.092f},.068f);
        for(float x:{3.25f,4.73f,6.21f})tube(steel,{s*(x-.063f),3.594f,1.092f},{s*(x+.063f),3.594f,1.092f},.098f);
      }
      auto hatch=[&](float x){
        vec3 o{x,1.397f,1.111f};
        tube(gun,o-vec3{0,0,.16f},o,.853f,36);
        ring(copper,o,.849f,.068f,0,TAU,36);
        ring(silver,o,.761f,.027f,0,TAU,36);
        for(int k=0;k<12;k++)bolt(x+.837f*cosf(k*TAU/12),1.397f+.837f*sinf(k*TAU/12),1.174f);
      };
      hatch(5.823f);hatch(-5.914f);
      for(int k=0;k<5;k++){
        float angle=k*TAU/5;
        tube(steel,{5.823f,1.397f,1.216f},{5.823f+.369f*cosf(angle),1.397f+.369f*sinf(angle),1.221f},.027f);
      }
      ring(hazard,{5.823f,1.397f,1.221f},.374f,.044f);
      tube(silver,{5.823f,1.397f,1.111f},{5.823f,1.397f,1.264f},.097f);
      ring(neon,{-5.914f,1.397f,1.14f},.647f,.024f);
      poster(-5.914f,1.397f,1.133f,.667f);
      for(float side:{-1.f,1.f}){
        for(int k=0;k<3;k++){
          float x=side*(3.092f+.52f*k);
          tube(k==2?hazard:steel,{x,.214f,1.037f},{x,1.886f,1.037f},.196f,14);
          bead(k==2?hazard:steel,{x,1.871f,1.037f},{.197f,.188f,.197f},14);
          tube(silver,{x,2.014f,1.037f},{x,2.195f,1.037f},.052f);
          tube(copper,{x-.12f,2.216f,1.037f},{x+.12f,2.216f,1.037f},.034f);
          tube(ice,{x,1.586f,1.037f},{x,1.625f,1.037f},.199f,14);
        }
        for(float y:{.538f,1.383f})box(gun,{3.61f*side,y,1.257f},{.833f,.061f,.043f},.024f);
        for(int j=0;j<5;j++){
          float x=(3.15f+j*.86f)*side;
          tube(dark,{x,3.554f,1.137f},{x,3.083f,1.552f},.02f);
          box(steel,{x,3.071f,1.548f},{.117f,.066f,.108f},.039f);
          bead(warm,{x,2.903f,1.548f},{.081f,.132f,.081f},12);
        }
        box(ice,{mid*side,2.678f,1.622f},{1.607f,.016f,.047f},.012f);
        lights.push_back({site.base+vec3{mid*side,2.489f,1.917f},rgb(0x87deff)*2.39f,4.8f,{},0,{1.27f,0,0},false,.139f});
      }
      box(steel,{0,2.785f,1.397f},{h,.107f,.419f});
      box(neon,{0,2.714f,1.82f},{h-.16f,.011f,.013f});
    }
  }
  void surgery(int i,bool nr) {
    const auto &site=ChromeArt::sites[i];
    vec3 o=site.base;
    MB m=mb();m.X=mTrans(o);
    const auto frame=S(0x14202c,M_METAL,.31f,0,.62f), shell=S(site.shell,M_METAL,.30f,0,.45f),
      silver=S(0xa6b8bf,M_METAL,.20f,0,.87f), steel=S(0x4c606c,M_STEEL,.33f,0,.69f),
      enamel=S(0xc9d5d9,M_METAL,.27f,0,.25f), rubber=S(0x0c131d,M_PLAIN,.74f),
      strip=S(site.light,M_GLOW,.28f,.61f), white=S(0xf4fffa,M_GLOW,.31f,.52f),
      amber=S(0xff982f,M_GLOW,.35f,.54f);
    auto panel=[&](Finish f,vec3 p,vec3 h,float r=.018f){
      m.st=f;if(r>0&&nr)m.roundBox(p,h,r);else m.box(p,h);
    };
    auto rod=[&](Finish f,vec3 a,vec3 b,float r,int n=10){m.st=f;m.cyl(a,b,r,r,n);};
    // The full lease and the fitted room use the same local datum.
    surgeryFront(m,i,nr);
    panel(frame,{0,.063f,0},{2.32f,.084f,.98f},.046f);
    panel(shell,{0,1.30f,-.95f},{2.305f,1.21f,.15f},.055f);
    const Finish counter[]={S(0x754836,M_WOOD,.48f),S(0x571233,M_METAL,.24f,0,.7f),
                            S(0x965736,M_STEEL,.51f,0,.53f),enamel,S(0x234963,M_METAL,.33f,0,.61f)};
    panel(counter[i],{.76f,.58f,.78f},{1.45f,.494f,.203f},.038f);
    panel(frame,{.76f,1.10f,.77f},{1.518f,.049f,.302f},.03f);
    panel(strip,{.76f,1.081f,1.075f},{1.435f,.012f,.008f},.006f);
    for(float side:{-1.f,1.f}){
      panel(shell,{side*2.235f,1.32f,0},{.067f,1.23f,.965f},.041f);
      panel(strip,{side*2.221f,1.45f,i==3?1.237f:1.074f},{.022f,.764f,.018f},.011f);
    }
    if(!nr)return;
    // Append after the authored solids. Old damage references remain stable.
    int id=solidBox(o+vec3{.046f-site.half,-.02f,-1.05f},o+vec3{site.half-.046f,4.37f,1.10f},SF_METAL);
    sol[id].G=-1;
    streetExtras.push_back(sol[id]);sol.pop_back();
    lights.push_back({o+vec3{.52f,2.22f,.83f},rgb(0xffe6cf)*2.65f,4.35f,{0,-1,-.42f},.46f,{.25f,0,0},false,.07f});
    lights.push_back({o+vec3{0,2.42f,1.72f},rgb(site.light)*3.35f,8.35f,{},0,{.58f,0,0},false,.22f});
    lights.push_back({o+vec3{-1.36f,1.99f,-.05f},rgb(0x8ce3ff)*1.8f,3.2f,{0,-1,0},.50f,{},false,.09f});
    for(float side:{-1.f,1.f}){
      float z=i==3?1.234f:1.071f;
      panel(steel,{side*2.243f,.425f,z},{.088f,.148f,.016f},.01f);
      for(int j=0;j<3;j++)panel(rubber,{side*2.243f,.38f+j*.044f,z+.017f},{.064f,.009f,.004f},0);
      panel(enamel,{side*2.225f,2.32f,z},{.075f,.058f,.014f},.012f);
      rod(silver,{side*2.225f,2.32f,z-.009f},{side*2.225f,2.32f,z+.022f},.026f,6);
    }
    panel(white,{.71f,2.342f,.67f},{1.218f,.03f,.118f},.026f);
    panel(frame,{.75f,.573f,.99f},{1.338f,.368f,.026f},.018f);
    decal(m,{-.401f,.407f,1.019f},{1.44f,0,0},{0,.338f,0},surgeryLabel[i],.24f);
    for(int k=0;k<9;k++)panel(k<2?strip:steel,{1.27f+.071f*k,.566f,1.02f},{.019f,.198f,.019f},.008f);
    // Diagnostic screen with rubber bezel, readout and bank of push keys.
    panel(frame,{1.635f,1.734f,.579f},{.382f,.287f,.084f},.031f);
    panel(steel,{1.635f,1.424f,.53f},{.064f,.28f,.067f});
    decal(m,{1.292f,1.533f,.668f},{.683f,0,0},{0,.41f,0},surgeryPulse,.35f);
    for(int k=0;k<5;k++)panel(k?steel:strip,{1.38f+k*.058f,1.494f,.674f},{.021f,.009f,.013f},.007f);
    // Under-shelf ampoules, each with a ferrule, stopper and coded cuff.
    panel(steel,{.949f,1.19f,.765f},{.274f,.043f,.124f},.021f);
    for(int k=0;k<5;k++){
      float x=.748f+k*.101f,z=.75f,h=k==1||k==4?1.39f:1.425f;
      rod(enamel,{x,1.22f,z},{x,h,z},.038f);
      rod(k<2?amber:strip,{x,1.27f,z},{x,1.298f,z},.039f);
      rod(frame,{x,h,z},{x,h+.044f,z},.032f);
    }
    // The clinic wall is a bank of modular instrument drawers.
    for(int k=0;k<4;k++){
      float x=-.22f+k*.64f;
      panel(frame,{x,1.728f,-.747f},{.313f,.528f,.083f});
      for(int j=0;j<4;j++){
        float y=1.34f+j*.252f;
        panel(steel,{x,y,-.645f},{.298f,.113f,.045f});
        panel(j==2?amber:strip,{x-.23f,y,-.592f},{.024f,.008f,.009f},.006f);
        panel(silver,{x+.021f,y+.013f,-.574f},{.124f,.018f,.03f},.011f);
      }
    }
    // A fully articulated treatment chair on a hydraulic pedestal. Tilt
    // individual upholstery pieces rather than tilting the chassis.
    MB seat=m;seat.X=seat.X*mAt({-1.42f,0,.041f},-.216f);
    auto base=seat.X;
    auto lift=[&](Finish f,float a,float b,float x,float y){seat.st=f;seat.cyl({0,a,0},{0,b,0},x,y,20);};
    lift(steel,.146f,.218f,.387f,.36f);lift(rubber,.218f,.294f,.335f,.235f);
    lift(silver,.294f,.546f,.139f,.139f);lift(frame,.423f,.544f,.198f,.245f);
    lift(strip,.337f,.353f,.144f,.144f);
    seat.st=frame;seat.roundBox({0,.559f,0},{.372f,.077f,.336f},.057f);
    seat.st=shell;seat.roundBox({0,.665f,.019f},{.335f,.060f,.31f},.052f);
    for(float side:{-1.f,1.f}){
      float a=side*.385f;
      seat.st=silver;seat.cyl({a,.554f,.02f},{a,.913f,.074f},.028f,.028f,10);
      seat.st=rubber;seat.roundBox({a,.927f,.073f},{.078f,.044f,.257f},.038f);
      seat.st=steel;seat.cyl({side*.329f,.62f,-.143f},{side*.417f,.62f,-.143f},.074f,.074f,14);
    }
    seat.X=base*mTrans({0,.669f,-.198f})*mQuat(qaxis({1,0,0},-.296f));
    seat.st=enamel;seat.roundBox({0,.436f,-.072f},{.33f,.442f,.069f},.064f);
    for(int j=0;j<4;j++){
      seat.st=j==3?shell:rubber;seat.roundBox({0,.128f+j*.205f,.005f},{.305f,.095f,.054f},.039f);
    }
    for(float side:{-1.f,1.f}){
      seat.st=silver;seat.cyl({side*.105f,.827f,-.058f},{side*.105f,1.026f,-.058f},.018f,.018f);
      seat.st=strip;seat.cyl({side*.336f,.313f,-.064f},{side*.336f,.724f,-.064f},.012f,.012f,6);
    }
    seat.st=frame;seat.roundBox({0,1.049f,-.03f},{.224f,.141f,.092f},.076f);
    seat.st=shell;seat.roundBox({0,1.052f,.051f},{.202f,.114f,.049f},.039f);
    seat.X=base*mTrans({0,.59f,.302f})*mQuat(qaxis({1,0,0},-.56f));
    seat.st=steel;seat.roundBox({0,-.196f,.005f},{.282f,.238f,.044f},.042f);
    seat.st=rubber;seat.roundBox({0,-.208f,.041f},{.26f,.212f,.045f},.034f);
    seat.st=frame;seat.roundBox({0,-.432f,.091f},{.29f,.037f,.124f},.024f);
    // Rotary surgical lamp. The instrument on the second rail tracks the chair.
    rod(steel,{-1.714f,2.375f,.1f},{-1.714f,2.21f,.1f},.069f);
    rod(enamel,{-1.714f,2.21f,.1f},{-1.429f,2.21f,.163f},.041f);
    rod(steel,{-1.429f,2.245f,.163f},{-1.429f,2.117f,.163f},.068f);
    m.st=enamel;m.cyl({-1.429f,2.108f,.163f},{-1.429f,2.016f,.163f},.182f,.269f,22);
    rod(frame,{-1.429f,2.018f,.163f},{-1.429f,1.988f,.163f},.264f,22);
    for(int k=0;k<9;k++){
      float a=k*TAU/9;
      vec3 lens{-1.429f+.182f*cosf(a),1.983f,.163f+.182f*sinf(a)};
      rod(white,lens,lens+vec3{0,.011f,0},.048f);
    }
    rod(silver,{-.685f,2.365f,.62f},{-.685f,2.255f,.62f},.097f);
    rod(strip,{-.685f,2.305f,.62f},{-.685f,2.321f,.62f},.102f);
  }
