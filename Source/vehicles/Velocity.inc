// Coachwork in metres, nose at +X. All lines are sampled against the actual
// skin so the same fittings move with the doors, lids, bumpers and glass.
struct VelocityCoach : CarBuild {
  using CarBuild::CarBuild;
  const Finish black=S(0x121619,M_METAL,.24f,0,.53f),
               smoke=S(0x252c30,M_METAL,.30f,0,.74f),
               nickel=S(0xb9b2a1,M_METAL,.23f,0,.89f),
               gold=S(0xbf9261,M_METAL,.22f,0,.80f),
               amber=S(0xff9a38,M_GLOW,.31f,.41f),
               ice=S(0xc5efff,M_GLOW,.24f,.44f),
               red=S(0xff3327,M_GLOW,.24f,.40f);
  static CarDef profile(int k) {
    if(k<VK_KITE||k>VK_OBERON)return defOf(k);
    CarDef d{};
    auto &spec=VEH[k];
    d.axF=spec.axF; d.axR=spec.axR; d.wy=spec.wheelR;
    d.ra=d.wy+.049f;
    d.formed=true;
    if(k==VK_KITE){
      // Long straight belt and an inclined nose. The folded ridge of the
      // rear haunch rises into a small ducktail above the cooling shutters.
      d.plan={{2.148f,0},{2.143f,.324f},{2.120f,.639f},{2.071f,.798f},{1.976f,.877f},
        {1.819f,.913f},{1.405f,.931f},{1.129f,.924f},{.79f,.896f},{.318f,.891f},{-.33f,.889f},
        {-.661f,.903f},{-1.144f,.931f},{-1.623f,.921f},{-1.924f,.892f},
        {-2.048f,.86f},{-2.116f,.774f},{-2.14f,.547f},{-2.148f,0}};
      d.sh={{-2.148f,.853f},{-2.075f,.867f},{-1.911f,.849f},{-1.292f,.873f},{-.977f,.86f},
            {-.18f,.828f},{.837f,.804f},{1.303f,.789f},{1.578f,.751f},{1.924f,.65f},{2.148f,.583f}};
      d.ctr={{-2.148f,.853f},{-2.072f,.87f},{-1.885f,.845f},{-1.528f,.862f},
             {.83f,.805f},{1.241f,.752f},{1.82f,.655f},{2.148f,.583f}};
      d.side={{.129f,.083f},{.216f,.044f},{.395f,.014f},{.502f,.003f},{.563f,0},
              {.614f,.007f},{.758f,.034f},{.886f,.05f}};
      d.nose={{.13f,.069f},{.202f,.046f},{.302f,.005f},{.339f,0},{.364f,.001f},
              {.414f,.021f},{.527f,.042f},{.6f,.054f}};
      d.tail={{.13f,.144f},{.224f,.083f},{.318f,.036f},{.398f,.004f},{.454f,0},
              {.507f,.044f},{.714f,.048f},{.804f,.034f},{.871f,.015f}};
      d.over={{-2.03f,.05f},{-1.62f,.038f},{-1.173f,.017f},{.822f,.013f},{1.354f,.064f},{2.038f,.049f}};
      d.y0=.133f; d.yb=.218f; d.yF=.369f; d.yR=.471f; d.rs=.038f; d.flare=.015f;
      d.overF=.011f; d.overR=.017f;
      d.A[0]={.837f,.804f}; d.A[1]={.499f,1.036f}; d.A[2]={.15f,1.173f};
      d.C[0]={-1.584f,.861f}; d.C[1]={-1.226f,1.065f}; d.C[2]={-.852f,1.174f};
      d.roofUp=.019f; d.crown=.034f; d.roofW=.623f; d.bulge=.013f;
      d.bowF=.148f; d.bowR=.097f; d.bowT=.044f; d.edge=.038f;
      d.swell=[](float x,float z){
        return .024f*smooth(.85f,1.29f,x)*smooth(2.044f,1.755f,x)*smooth(.127f,0,fabsf(z-.58f));
      };
    }else if(k==VK_OBERON){
      // The armoured saloon carries a high cowl, short rear glass, long
      // cabin, a heavy round shoulder and a pronounced step onto the boot.
      d.ra=d.wy+.061f;
      d.plan={{2.965f,0},{2.951f,.397f},{2.917f,.693f},{2.846f,.864f},{2.728f,.967f},
        {2.475f,1.015f},{1.934f,1.032f},{1.494f,1.027f},{1.017f,1.014f},{.237f,1.005f},
        {-.896f,1.008f},{-1.39f,1.025f},{-1.877f,1.032f},{-2.38f,1.016f},
        {-2.689f,.982f},{-2.856f,.916f},{-2.931f,.804f},{-2.958f,.547f},{-2.965f,0}};
      d.sh={{-2.965f,1.011f},{-2.587f,1.104f},{-2.102f,1.149f},{-1.811f,1.153f},{-.884f,1.127f},
            {.431f,1.109f},{1.237f,1.113f},{1.884f,1.12f},{2.389f,1.108f},{2.79f,1.065f},{2.965f,1.016f}};
      d.ctr={{-2.965f,1.011f},{-2.682f,1.093f},{-2.116f,1.146f},{1.23f,1.139f},
             {1.624f,1.14f},{2.582f,1.103f},{2.965f,1.016f}};
      d.side={{.18f,.102f},{.29f,.062f},{.375f,.029f},{.606f,.011f},{.839f,0},
              {.93f,.007f},{1.024f,.026f},{1.16f,.073f}};
      d.nose={{.19f,.113f},{.251f,.071f},{.381f,.009f},{.448f,0},{.526f,.001f},
              {.568f,.035f},{.671f,.036f},{.903f,.057f},{1.03f,.112f}};
      d.tail={{.19f,.177f},{.287f,.085f},{.399f,.009f},{.47f,0},{.531f,.003f},
              {.58f,.05f},{.85f,.053f},{.963f,.069f},{1.027f,.104f}};
      d.over={{-2.711f,.036f},{-2.085f,.029f},{-1.69f,.018f},{1.167f,.023f},{1.704f,.059f},{2.577f,.072f},{2.931f,.062f}};
      d.y0=.194f; d.yb=.296f; d.yF=.53f; d.yR=.551f; d.rs=.069f; d.flare=.018f;
      d.overF=.018f; d.overR=.021f;
      d.A[0]={1.237f,1.113f}; d.A[1]={.944f,1.426f}; d.A[2]={.656f,1.564f};
      d.C[0]={-2.008f,1.15f}; d.C[1]={-1.865f,1.448f}; d.C[2]={-1.526f,1.574f};
      d.roofUp=.032f; d.crown=.052f; d.roofW=.751f; d.bulge=.026f;
      d.bowF=.178f; d.bowR=.11f; d.bowT=.057f; d.edge=.059f;
      d.swell=[](float x,float z){
        float f=smooth(1.235f,1.644f,x)*smooth(2.91f,2.652f,x);
        return f*(.012f*smooth(.082f,0,z)+.026f*smooth(.168f,0,fabsf(z-.638f)));
      };
    }else{
      sportsPressings(k,d);
    }
    d.A[0].y=spl(d.sh,d.A[0].x);
    d.C[0].y=spl(d.sh,d.C[0].x);
    return d;
  }

  // Common mechanical installation. The wings each end clear of the arch,
  // and every tail panel stays attached to the lock edge of its own lid.
  void shell(float xFront,float xRear,float face,float fCorner,float rCorner,
             std::vector<vec4> frontCuts,std::vector<vec4> rearCuts,
             const Edge &a,const Edge &b,const Edge &r={},const Edge &back={}){
    const CarDef &c=sh.d;
    hood(fCorner,c.A[0].x+.093f,c.bowF*.91f);
    trunk(rCorner,c.C[0].x-.094f,c.bowR*.92f,face,c.yR+.005f);
    fascia(o.body,false,0,sh.uOf(xFront),c.yF+.005f,frontCuts,paint);
    fascia(o.body,true,face+.004f,sh.L-sh.uOf(xRear),c.yR+.005f,rearCuts,paint);
    side4(a,b,r,back?back:b,xFront,xRear,black);
    both(o.body,[&](Pen &k){coachArch(k,false);coachArch(k,true);});
    underside(c.y0+.027f,s.half.x-.266f,-s.half.x+.252f,s.half.z-.162f);
  }
  void roof(std::vector<Win> win,float h1,float h2,Finish frame,unsigned enamel=0){
    size_t i=o.body.v.size();
    glasshouse(win,h1,h2,frame,black);
    if(!enamel)return;
    for(;i<o.body.v.size();++i){
      Vtx &v=o.body.v[i];
      if(v.m[0]!=M_CARPAINT)continue;
      v.m[0]=M_METAL;v.m[1]=MB::b8(.21f);v.m[3]=MB::b8(.47f);
      v.c[0]=enamel>>16;v.c[1]=(enamel>>8)&255;v.c[2]=enamel&255;
    }
  }
  // Instrument pod, separate bolsters, stitching and pedals. Low hip
  // points need a shorter, reclined shell under the glass.
  void interior(float end,float dash,float console,float mirrorX,float mirrorY,
                Finish accent, float rearHip=0, bool manual=false){
    const CarDef &d=sh.d;
    const bool sport=!rearHip||kind==VK_SPLICE;
    float low=sat((.47f-s.seat.y)/.15f);
    setHelm(.448f+low*.043f, sport?.286f-low*.021f:.318f);
    o.helmR=sport?.159f-low*.009f:.177f;
    o.helmTilt=sport?.347f:.411f;
    // Keep the dashboard end caps entirely behind the doors, including
    // the two side vents which project 50 mm beyond the dash surface.
    float halfDash=std::min(s.half.z-.162f,sh.side(o.helm.x+.044f,dash-.06f).z-.084f);
    if(hi){
      SeatDef sc={seatF,inner,black,accent.col};
      sc.w=sport?.244f:.266f;
      sc.wingUp=sport?.079f:.05f;
      sc.height=sport?.578f-.074f*low:.631f;
      sc.rec=sport?.41f+low*.09f:.305f;
      sc.tomb=sport;sc.split=!sport;
      sc.holes=kind==VK_SPLICE||kind==VK_VANTA||kind==VK_CIRRUS;
      for(float z:{s.seat.z,-s.seat.z}){
        vec3 hip={s.seat.x,s.seat.y-.036f,z};
        sculptedSeat(o.body,hip,sc);
      }
      if(rearHip)rearBench(o.body,{rearHip,s.seat.y-.046f,0},s.half.z-.312f,seatF,.33f,sport?.46f:.59f);
      cabin(d.A[0].x+.036f,end,dash,halfDash,console,inner,accent,sport,manual);
      shelf(end,d.C[0].y-.074f,s.half.z-.227f);
    }else cockpit(d.A[0].x+.036f,end,dash,halfDash,inner,console);
    mirrors(mirrorX,mirrorY,sport?black:smoke,sport?vec3{.062f,.044f,.091f}:vec3{.07f,.061f,.107f},sport);
  }
  // Shallow transverse power pack beneath a lift-off rear deck or front
  // cowl. Submerged seams under the lid, no static detail on the lid.
  void powerUnit(float a,float b,float high,Finish cover,int banks,bool electric){
    if(!hi)return;
    MB m(&o.guts);
    float x=(a+b)*.5f,h=(b-a)*.5f;
    m.st=pan; m.roundBox({x,high-.182f,0},{h,.147f,.532f},.046f);
    m.st=cover; m.roundBox({x,high-.056f,0},{h-.04f,.052f,.337f},.039f);
    m.st=smoke; m.roundBox({x,high-.017f,0},{h-.026f,.018f,.104f},.012f);
    for(float side:{-1.f,1.f}){
      m.st=electric?S(0xe37926,M_RUBBER,.53f):alu;
      m.cyl({a+.065f,high-.035f,side*.403f},{b-.065f,high-.035f,side*.403f},.026f,.026f,10);
      for(int i=0;i<banks;++i){
        float u=lerpM(a+.099f,b-.099f,(i+.5f)/banks);
        m.st=electric?smoke:alu;
        m.cyl({u,high-.004f,side*.114f},{u+.017f,high-.004f,side*.279f},.009f,.009f,8);
      }
    }
  }
  void valance(Finish front,Finish rear,float hole,float yFront,float yRear){
    auto &c=sh.d;
    bumper(false,c.y0+.034f,c.yF,hole,c.y0+.067f,c.yF-.058f,front);
    bumper(true,c.y0+.044f,c.yR,0,0,0,rear);
    chin(false,c.y0,c.y0+.035f,black);chin(true,c.y0,c.y0+.045f,smoke);
    plates(yFront,yRear,VP_BUMP_R,.048f,.047f);
  }
  void script(float y,float span,float lift=.012f){
    if(hi)decal(o.part[VP_TRUNK],sh.L,y,span,span*.25f,CarSigns::pack[kind-VK_PEBBLE],
                1,.066f,{1.f,.96f,.89f},lift);
  }
  // A shaped lamp inset. Bottom and top edges follow the same contour at
  // every LOD. The live filament is split from the unlit optic and lens.
  void stripLamp(Mesh &body,bool aft,int lamp,float a,float b,float y,float end,float h,
                 float lean,float lift,unsigned col,Finish lens){
    auto pass=[&](Mesh &l, Mesh &r,Finish f,float pad,float dep){
      pair(l,r,[&](Pen &k){
        k.m.st=f;
        k.grid(lin(0,1,std::max(3,n(int((b-a)*36)))),{0,.5f,1},[&](float u,float v){
          float t=lerpM(a+pad,b-pad,u),w=lerpM(y,end,(t-a)/(b-a));
          float dv=(v-.5f)*(h-2*pad);
          w+=dv; t+=lean*dv/h;
          float d=lift+dep+.0025f*sinf(PI*v);
          return aft?B(t,w,-d):F(t,w,-d);
        },hi&&!pad?15:0,nullptr,lift+.002f);
      });
    };
    pass(body,body,lens,0,0);
    int r=lamp==LT_IND_L?LT_IND_R:lamp==LT_HEAD_L?LT_HEAD_R:lamp;
    float border=std::min(.006f,h*.206f);
    pass(o.lit[lamp],o.lit[r],S(col,M_GLOW,.31f,lamp==LT_TAIL?.039f:.34f),border,.0028f);
    if(lamp==LT_TAIL)
      pass(o.lit[LT_BRAKE],o.lit[LT_BRAKE],S(0xff291b,M_GLOW,.24f,.37f),border*1.35f,.0047f);
  }
  // A thin dark backing with broad radiused ends. Both edges can rise or
  // droop independently as the piece flows around the front / rear corner.
  void bezel(Mesh &mesh,bool aft,float a,float b,float y,float end,float h,float h1,
             float r,float lean,float lift,Finish f){
    both(mesh,[&](Pen &k){
      k.m.st=f;
      Cuts U=lin(0,1,std::max(4,n(int((b-a)*31))));
      Cuts V=hi?Cuts{0,.028f,.085f,.146f,.28f,.5f,.72f,.854f,.915f,.972f,1}:Cuts{0,.13f,.5f,.87f,1};
      k.grid(U,V,[&](float u,float v){
        float dy=std::min(v,1-v),g=std::max(0.f,r-h*dy),g1=std::max(0.f,r-h1*dy);
        float xa=a?(a+r-sqrtf(std::max(0.f,r*r-g*g))):0;
        float xb=b-r+sqrtf(std::max(0.f,r*r-g1*g1));
        float t=lerpM(xa,xb,u)+(v-.5f)*lean,w=lerpM(y,end,u)+(v-.5f)*lerpM(h,h1,u);
        float d=lift+.0035f*sinf(PI*v);
        return aft?B(t,w,-d):F(t,w,-d);
      },hi?15:0,nullptr,lift+.004f);
    });
  }

  void kite(){
    seatF=S(0x9d542e,M_PLAIN,.52f);inner=S(0x382629,M_PLAIN,.68f);handleF=smoke;
    if(hi)pane=S(0x273b3b,M_PANE,.062f,0,.24f);
    shell(1.846f,-1.827f,.401f,1.975f,-1.951f,
      {{.399f,.866f,.405f,.53f}}, {},
      line(.722f,.801f),line(-.638f,-.591f));
    roof({{{0,.061f,0},{2,-.592f,-.462f},0},{{2,-.653f,-.533f},{1,.248f,0},-1}},
         .853f,.931f,black,0x15191c);
    interior(-.892f,.772f,.18f,.613f,.861f,gold,0,true);
    powerUnit(1.059f,1.784f,.611f,smoke,4,false);
    boot(-1.983f,-1.493f,.62f,.329f,.754f);
    valance(paint,paint,.362f,.285f,.357f);
    exhaust(-2.127f,.236f,.564f,.038f,.244f,true);

    // Flip-up era projector cassette and a slim amber scanner through the
    // black leading edge. Four amber corner prisms wrap around the wing.
    headlamp(.399f,.866f,.405f,.53f,.061f,
             {{.488f,.466f,.047f},{.672f,.466f,.047f}},.793f,.86f,black);
    surround(o.body,false,.399f,.866f,.405f,.53f,.012f,black,.009f);
    both(o.body,[&](Pen &k){
      saloonBand(k,false,black,0,.395f,.396f,.538f,.006f,.009f,0,0,12);
      saloonBand(k,false,amber,.044f,.397f,.458f,.471f,.012f,.014f);
      saloonBand(k,false,black,.868f,1.031f,.397f,.534f,.008f,.008f,.021f,0,14);
      for(int i=0;i<4;i++){
        float t=.886f+.034f*i;
        saloonBand(k,false,amber,t,t+.019f,.433f,.502f,.015f,.015f,.004f,.012f);
      }
    });
    bezel(o.part[VP_BUMP_F],false,.438f,.825f,.283f,.286f,.115f,.086f,.021f,.064f,.021f,black);
    both(o.part[VP_BUMP_F],[&](Pen &k){
      for(int i=0;i<3;i++){
        float y=.255f+.029f*i;
        saloonBand(k,false,i==1?alu:smoke,.485f,.794f,y,y+.009f,.028f,.036f,0,.01f,12);
      }
    });
    bumperStrip(false,.19f,.012f,.023f,gold);
    bumperStrip(true,.444f,.017f,.023f,black);

    // The rear louvres sit just outside the curved backlight, supported by
    // two slim extrusions. The blade ends taper before the glass surround.
    Pen p(&o.body);
    for(int i=0;i<6;i++){
      float pos=.095f+i*.145f;
      p.hy=0; p.m.st=black;
      p.grid(lin(-.925f,.925f,n(26)),{0,.17f,.71f,1},[&](float t,float v){
        vec3 q=sh.screen(true,t,pos+.077f*v);
        float h=smooth(.93f,.81f,fabsf(t));
        return q+vec3{-.018f-.048f*(1-v)*h,.012f+.026f*(1-v)*h,0};
      },hi?15:0,nullptr,.009f);
    }
    if(hi)for(float t:{-.594f,.594f}){
      p.grid(lin(.06f,.94f,13),{t-.013f,t+.013f},[&](float v,float u){
        return sh.screen(true,u,v)+vec3{-.017f,.017f,0};
      },15,nullptr,.023f);
    }
    for(bool bootLid:{false,true}){
      Mesh &m=bootLid?o.part[VP_TRUNK]:o.body;
      float a=bootLid?0:.408f,b=bootLid?.399f:1.021f;
      both(m,[&](Pen &k){saloonBand(k,true,black,a,b,.538f,.741f,.009f,.008f,0,0,15);});
    }
    for(int row=0;row<2;row++)for(int col=0;col<4;col++){
      float a=.432f+.113f*col,h=.594f+.087f*row;
      stripLamp(o.body,true,LT_TAIL,a,a+.101f,h,h,.057f,.014f,.016f,0xe01213,S(0x921116,M_PLAIN,.15f));
    }
    stripLamp(o.body,true,LT_IND_L,.894f,.994f,.68f,.68f,.057f,.014f,.016f,0xff8821,amber);
    stripLamp(o.body,true,LT_REV,.894f,.994f,.594f,.594f,.057f,.014f,.016f,0xeaffff,alu);
    o.tail=B(.647f,.659f);
    script(.638f,.392f,.019f);
    both(o.body,[&](Pen &k){
      silkMould(k,black,-.82f,.925f,.173f,.21f,.016f,.007f,.009f);
      silkMould(k,gold,-.804f,.915f,.187f,.196f,.026f,.002f);
      silkMould(k,black,.822f,1.011f,.664f,.693f,.006f,.004f,.012f);
      silkMould(k,amber,.844f,.991f,.671f,.683f,.012f,.002f,.004f);
    });
  }

  void oberon(){
    seatF=S(0x65443e,M_PLAIN,.43f); inner=S(0x2a2022,M_PLAIN,.56f); handleF=nickel;
    if(hi)pane=S(0x18272c,M_PANE,.039f,0,.42f);
    shell(2.561f,-2.564f,.505f,2.707f,-2.669f,
          {{0,.448f,.582f,.91f},{.505f,.951f,.691f,.83f}}, {},
          line(1.15f,1.196f),line(-.163f,-.108f),line(-.174f,-.119f),line(-1.296f,-1.338f));
    roof({{{0,.093f,0},{2,-.081f,-.117f},0},
          {{2,-.228f,-.267f},{2,-1.267f,-1.218f},1},
          {{2,-1.366f,-1.303f},{1,.149f,0},-1}},.829f,.917f,nickel);
    interior(-1.424f,1.072f,.279f,1.014f,1.181f,nickel,-.847f);
    engineBay(1.504f,2.582f,.627f,.245f,.954f,12,0x383c42);
    boot(-2.677f,-1.959f,.738f,.393f,.985f);
    valance(paint,paint,.576f,.41f,.418f);
    exhaust(-2.897f,.295f,.613f,.052f,.31f,true);

    // Double-walled mandolin grille, every second vane is a polished fin.
    // Two recessed sensor stacks on either side of the impact beam.
    grille(0,.448f,.582f,.91f,2,23,smoke,.089f);
    surround(o.body,false,0,.448f,.582f,.91f,.025f,nickel,.013f);
    both(o.body,[&](Pen &k){
      if(hi)for(int i=0;i<12;i++){
        float t=(i*2+.5f)*.448f/23;
        k.m.st=nickel;
        k.grid({-1,0,1},lin(0,1,7),[&](float z,float v){
          return F(t+z*.004f,.586f+.32f*v,fabsf(z)*.013f-.002f);
        });
      }
      saloonBand(k,false,smoke,0,.044f,.611f,.882f,.007f,.007f,0,0,14);
      saloonBand(k,false,gold,.013f,.024f,.63f,.856f,.013f,.018f,0,0,12);
      saloonBand(k,false,nickel,.484f,1.059f,.858f,.878f,.012f,.008f,.01f,0,15);
      saloonBand(k,false,black,.486f,1.059f,.628f,.662f,.012f,.01f,.018f,0,15);
      saloonBand(k,false,ice,.504f,.993f,.637f,.649f,.018f,.018f,.018f);
    });
    headlamp(.505f,.951f,.691f,.83f,.082f,
       {{.581f,.76f,.052f},{.703f,.76f,.052f},{.826f,.76f,.052f}},.905f,.949f,black);
    surround(o.body,false,.505f,.951f,.691f,.83f,.019f,smoke,.012f);
    bezel(o.part[VP_BUMP_F],false,.665f,.943f,.371f,.39f,.164f,.134f,.033f,.016f,.023f,black);
    both(o.part[VP_BUMP_F],[&](Pen &k){
      for(int i=0;i<4;i++){
        float y=.314f+.036f*i;
        saloonBand(k,false,i==0?nickel:smoke,.691f,.92f,y,y+.012f,.031f,.039f,.018f,.005f,12);
      }
    });
    for(bool aft:{false,true}){
      bumperStrip(aft,.49f,.048f,.025f,smoke);
      bumperStrip(aft,.506f,.012f,.031f,nickel);
      bumperStrip(aft,.258f,.018f,.022f,smoke);
    }
    // Two pairs of discreet amber bodyguard markers integrated into the
    // outside slats, independent of the indicators and patrol system.
    both(o.body,[&](Pen &k){
      for(int i=0;i<2;++i){
        float t=.287f+i*.054f;
        saloonBand(k,false,black,t,t+.047f,.72f,.766f,.006f,.009f,0,0,15);
        saloonBand(k,false,amber,t+.005f,t+.041f,.736f,.751f,.014f,.014f);
      }
    });
    // Deep glazed vertical lamps. A narrow, interrupted light blade
    // follows the raised nickel spear across the armoured boot panel.
    bezel(o.body,true,.592f,.932f,.763f,.768f,.292f,.253f,.039f,-.021f,.012f,black);
    for(int i=0;i<4;i++){
      float a=.629f+.053f*i;
      stripLamp(o.body,true,LT_TAIL,a,a+.041f,.774f,.774f,.189f,-.011f,.022f,0xe3291c,S(0x88171c,M_PLAIN,.19f));
    }
    stripLamp(o.body,true,LT_REV,.844f,.892f,.719f,.723f,.081f,-.007f,.022f,0xeefaff,alu);
    stripLamp(o.body,true,LT_IND_L,.844f,.892f,.82f,.825f,.084f,-.007f,.022f,0xff9827,amber);
    o.tail=B(.723f,.783f);
    both(o.part[VP_TRUNK],[&](Pen &k){
      saloonBand(k,true,smoke,0,.493f,.67f,.81f,.008f,.009f,0,0,15);
      saloonBand(k,true,nickel,0,.493f,.81f,.826f,.009f,.015f,0,0,12);
      saloonBand(k,true,red,.241f,.493f,.728f,.745f,.015f,.015f);
    });
    script(.743f,.397f,.019f);
    both(o.body,[&](Pen &k){
      silkMould(k,smoke,-1.361f,1.399f,.212f,.283f,.028f,.018f,.028f);
      silkMould(k,nickel,-1.328f,1.374f,.249f,.265f,.05f,.003f,.006f);
      silkMould(k,smoke,1.264f,1.568f,.891f,.984f,.006f,.004f,.027f);
      for(int i=0;i<4;i++){
        float x=1.285f+i*.067f;
        silkMould(k,i?nickel:gold,x,x+.031f,.908f,.965f,.016f,.006f,.009f,.033f);
      }
    });
    for(bool aft:{false,true}){
      pair(o.part[aft?VP_DOOR_RL:VP_DOOR_FL],o.part[aft?VP_DOOR_RR:VP_DOOR_FR],[&](Pen &k){
        float a=aft?-1.27f:-.084f,b=aft?-.198f:1.13f;
        silkMould(k,smoke,a,b,.359f,.449f,.008f,.018f,.026f,0,.006f);
        silkMould(k,nickel,a+.009f,b-.009f,.426f,.441f,.027f,.003f,.006f,0,.006f);
      });
    }
  }

  static void sportsPressings(int k,CarDef &d){
    if(k==VK_SONORA){
      // A low-slung electric GT. An oval section, pronounced fenders and
      // almost no horizontal line from the swept nose to the tapered tail.
      d.plan={{2.34f,0},{2.318f,.298f},{2.258f,.543f},{2.147f,.746f},{1.963f,.878f},
        {1.741f,.941f},{1.473f,.964f},{1.149f,.937f},{.79f,.896f},{.335f,.866f},
        {-.335f,.867f},{-.877f,.912f},{-1.339f,.967f},{-1.635f,.951f},{-1.931f,.869f},
        {-2.143f,.738f},{-2.252f,.573f},{-2.319f,.317f},{-2.34f,0}};
      d.sh={{-2.34f,.748f},{-2.169f,.829f},{-1.815f,.926f},{-1.379f,.968f},{-1.069f,.934f},
            {-.498f,.855f},{.13f,.815f},{.652f,.834f},{1.162f,.903f},{1.478f,.919f},
            {1.875f,.854f},{2.18f,.726f},{2.34f,.621f}};
      d.ctr={{-2.34f,.748f},{-2.181f,.795f},{-1.873f,.861f},{.667f,.853f},
             {1.091f,.849f},{1.626f,.821f},{2.182f,.701f},{2.34f,.621f}};
      d.side={{.145f,.122f},{.245f,.069f},{.376f,.023f},{.564f,.004f},{.652f,0},
              {.742f,.012f},{.862f,.053f},{.97f,.11f}};
      d.nose={{.145f,.122f},{.214f,.078f},{.337f,.026f},{.424f,0},{.495f,.006f},{.56f,.038f},{.66f,.116f}};
      d.tail={{.145f,.164f},{.241f,.095f},{.398f,.029f},{.51f,0},{.583f,.004f},{.679f,.037f},{.761f,.117f}};
      d.over={{-2.223f,.084f},{-1.909f,.053f},{-1.745f,.027f},{.55f,.009f},{1.119f,.077f},{1.662f,.13f},{2.32f,.058f}};
      d.y0=.149f; d.yb=.234f; d.yF=.391f; d.yR=.466f; d.rs=.071f; d.flare=.012f;
      d.overF=.013f; d.overR=.018f;
      d.A[0]={.657f,.834f}; d.A[1]={.326f,1.116f}; d.A[2]={-.064f,1.215f};
      d.C[0]={-1.838f,.917f}; d.C[1]={-1.428f,1.155f}; d.C[2]={-.992f,1.209f};
      d.roofUp=.028f; d.crown=.053f; d.roofW=.579f; d.bulge=.032f;
      d.bowF=.231f; d.bowR=.193f; d.bowT=.082f; d.edge=.061f;
      d.swell=[](float x,float z){
        float f=smooth(.739f,1.41f,x)*smooth(2.24f,1.581f,x);
        return f*(.013f*smooth(.257f,0,fabsf(z-.54f)));
      };
    }else if(k==VK_SPLICE){
      // Re-cut compact coupe with heavily radiused wide wings over a
      // narrower shell. The swage transitions into the raised rear deck.
      d.plan={{2.233f,0},{2.225f,.284f},{2.196f,.622f},{2.133f,.827f},{1.989f,.927f},
        {1.768f,.957f},{1.391f,.991f},{1.069f,.97f},{.815f,.91f},{.69f,.888f},
        {.163f,.872f},{-.471f,.879f},{-.718f,.905f},{-.962f,.963f},{-1.331f,.993f},
        {-1.762f,.968f},{-2.071f,.921f},{-2.169f,.851f},{-2.215f,.682f},{-2.233f,0}};
      d.sh={{-2.233f,.887f},{-2.121f,.918f},{-1.61f,.935f},{-1.326f,.946f},{-.881f,.925f},
            {.377f,.876f},{.884f,.859f},{1.376f,.875f},{1.776f,.827f},{2.111f,.747f},{2.233f,.695f}};
      d.ctr={{-2.233f,.887f},{-2.09f,.91f},{-1.65f,.93f},{.842f,.89f},{1.363f,.837f},{1.891f,.765f},{2.233f,.695f}};
      d.side={{.133f,.06f},{.18f,.04f},{.263f,.033f},{.495f,.01f},{.667f,0},
              {.725f,.007f},{.89f,.049f},{.978f,.065f}};
      d.nose={{.133f,.025f},{.194f,.021f},{.359f,.004f},{.418f,0},{.468f,.016f},
              {.503f,.041f},{.631f,.052f},{.701f,.088f}};
      d.tail={{.133f,.131f},{.241f,.069f},{.366f,.025f},{.451f,0},{.513f,.004f},
              {.568f,.035f},{.735f,.039f},{.884f,.075f}};
      d.over={{-2.122f,.062f},{-1.788f,.024f},{.836f,.013f},{1.441f,.069f},{2.129f,.068f}};
      d.y0=.135f; d.yb=.213f; d.yF=.471f; d.yR=.526f; d.rs=.047f; d.flare=.025f;
      d.overF=.012f; d.overR=.023f;
      d.A[0]={.908f,.859f}; d.A[1]={.529f,1.152f}; d.A[2]={.202f,1.255f};
      d.C[0]={-1.553f,.939f}; d.C[1]={-1.274f,1.133f}; d.C[2]={-.909f,1.256f};
      d.roofUp=.024f; d.crown=.048f; d.roofW=.645f; d.bulge=.018f;
      d.bowF=.137f; d.bowR=.136f; d.bowT=.053f; d.edge=.044f;
      d.press=[](vec2 p,vec2 n,float y){
        return .027f*smooth(.536f,.048f,fabsf(fabsf(p.x)-1.344f))*smooth(.714f,.896f,y);
      };
      d.swell=[](float x,float z){
        return .041f*smooth(1.05f,1.304f,x)*smooth(1.978f,1.459f,x)*smooth(.412f,.208f,z);
      };
    }else if(k==VK_MERIDIAN){
      // A pillarless four-door with a very long bonnet and a low, curved
      // beltline. Low-mounted wrap lamps leave the wing crowns unbroken.
      d.plan={{2.61f,0},{2.588f,.342f},{2.521f,.666f},{2.427f,.807f},{2.266f,.913f},
        {2.01f,.964f},{1.618f,.985f},{1.258f,.966f},{.869f,.93f},{.208f,.913f},
        {-.67f,.922f},{-1.136f,.951f},{-1.525f,.985f},{-1.942f,.976f},{-2.23f,.933f},
        {-2.437f,.853f},{-2.551f,.712f},{-2.592f,.455f},{-2.61f,0}};
      d.sh={{-2.61f,.839f},{-2.451f,.916f},{-1.937f,1.007f},{-1.507f,1.044f},{-1.107f,1.021f},
            {-.139f,.95f},{.481f,.937f},{1.124f,.968f},{1.582f,.983f},{2.111f,.929f},{2.419f,.852f},{2.61f,.756f}};
      d.ctr={{-2.61f,.839f},{-2.32f,.946f},{-1.901f,.998f},{1.048f,.987f},{1.641f,.942f},
             {2.161f,.893f},{2.49f,.815f},{2.61f,.756f}};
      d.side={{.168f,.114f},{.237f,.071f},{.385f,.026f},{.591f,.008f},{.742f,0},
              {.82f,.01f},{.923f,.036f},{1.06f,.078f}};
      d.nose={{.17f,.133f},{.252f,.077f},{.367f,.011f},{.423f,0},{.492f,.012f},
              {.572f,.022f},{.704f,.034f},{.78f,.107f}};
      d.tail={{.17f,.125f},{.282f,.051f},{.408f,0},{.479f,.003f},{.549f,.036f},
              {.702f,.04f},{.795f,.064f},{.857f,.109f}};
      d.over={{-2.545f,.073f},{-2.093f,.029f},{-1.818f,.018f},{1.039f,.013f},{1.661f,.112f},{2.359f,.079f}};
      d.y0=.171f; d.yb=.242f; d.yF=.456f; d.yR=.479f; d.rs=.063f; d.flare=.016f;
      d.overF=.014f; d.overR=.021f;
      d.A[0]={1.032f,.962f}; d.A[1]={.705f,1.288f}; d.A[2]={.368f,1.39f};
      d.C[0]={-1.847f,1.021f}; d.C[1]={-1.583f,1.286f}; d.C[2]={-1.175f,1.379f};
      d.roofUp=.033f; d.crown=.055f; d.roofW=.676f; d.bulge=.029f;
      d.bowF=.202f; d.bowR=.151f; d.bowT=.069f; d.edge=.066f;
      d.swell=[](float x,float z){
        return .034f*smooth(1.157f,1.646f,x)*smooth(2.517f,2.073f,x)*smooth(.209f,0,fabsf(z-.521f));
      };
    }else if(k==VK_CIRRUS){
      // Forward cockpit, arched wing peaks and distinct fore and aft
      // volumes joined at a pinched waist with a side-fed mid engine.
      d.plan={{2.357f,0},{2.331f,.29f},{2.24f,.616f},{2.13f,.801f},{1.973f,.914f},
        {1.751f,.991f},{1.438f,1.009f},{1.204f,.99f},{.89f,.932f},{.514f,.901f},
        {-.019f,.883f},{-.437f,.904f},{-.914f,.972f},{-1.327f,1.016f},{-1.697f,1.003f},
        {-1.974f,.959f},{-2.169f,.881f},{-2.286f,.731f},{-2.342f,.47f},{-2.357f,0}};
      d.sh={{-2.357f,.793f},{-2.212f,.826f},{-1.766f,.871f},{-1.323f,.913f},{-.989f,.895f},
            {-.504f,.801f},{.158f,.752f},{.694f,.775f},{1.147f,.838f},{1.424f,.854f},
            {1.676f,.833f},{2.065f,.68f},{2.357f,.531f}};
      d.ctr={{-2.357f,.793f},{-2.207f,.808f},{-1.613f,.829f},{-1.087f,.856f},
             {.041f,.776f},{1.096f,.789f},{1.467f,.746f},{1.902f,.641f},{2.357f,.531f}};
      d.side={{.115f,.089f},{.199f,.057f},{.292f,.03f},{.494f,.009f},{.596f,0},
              {.687f,.014f},{.774f,.037f},{.923f,.08f}};
      d.nose={{.115f,.028f},{.142f,.018f},{.21f,.049f},{.293f,.022f},{.351f,0},
              {.396f,.002f},{.474f,.029f},{.544f,.068f}};
      d.tail={{.115f,.216f},{.231f,.13f},{.344f,.054f},{.47f,.019f},{.545f,.03f},
              {.664f,.021f},{.752f,0},{.82f,.03f}};
      d.over={{-2.289f,.069f},{-1.782f,.122f},{-1.307f,.054f},{-.927f,.021f},{.952f,.011f},
              {1.427f,.116f},{2.08f,.106f},{2.326f,.055f}};
      d.y0=.116f; d.yb=.208f; d.yF=.327f; d.yR=.449f; d.rs=.051f; d.flare=.014f;
      d.overF=.013f; d.overR=.017f;
      d.A[0]={1.074f,.838f}; d.A[1]={.713f,1.003f}; d.A[2]={.338f,1.069f};
      d.C[0]={-1.12f,.906f}; d.C[1]={-.816f,1.051f}; d.C[2]={-.488f,1.079f};
      d.roofUp=.024f; d.crown=.047f; d.roofW=.573f; d.bulge=.035f;
      d.bowF=.261f; d.bowR=.191f; d.bowT=.086f; d.edge=.056f;
      d.press=[](vec2 p,vec2,float y){
        return .041f*smooth(.868f,.094f,fabsf(p.x+.138f))*smooth(.32f,0,fabsf(y-.429f-.093f*p.x));
      };
      d.swell=[](float x,float z){
        float f=smooth(1.138f,1.506f,x)*smooth(2.256f,1.697f,x);
        return f*(.023f*smooth(.288f,0,fabsf(z-.592f))-.018f*smooth(.218f,0,fabsf(z-.281f)));
      };
    }else{
      // Vanta: track prototype. The low canopy flows into a raised engine
      // spine. Broad chamfers along the fenders flank a hollowed prow.
      d.plan={{2.453f,0},{2.419f,.305f},{2.353f,.592f},{2.25f,.826f},{2.087f,.976f},
        {1.837f,1.027f},{1.526f,1.043f},{1.213f,1.017f},{.93f,.963f},{.429f,.913f},
        {-.095f,.898f},{-.445f,.924f},{-.809f,.979f},{-1.156f,1.028f},{-1.452f,1.052f},
        {-1.835f,1.036f},{-2.217f,.974f},{-2.374f,.86f},{-2.427f,.627f},{-2.453f,0}};
      d.sh={{-2.453f,.747f},{-2.371f,.765f},{-2.168f,.761f},{-1.893f,.819f},{-1.449f,.891f},
            {-1.09f,.849f},{-.563f,.779f},{.092f,.691f},{.495f,.687f},{.92f,.749f},
            {1.306f,.833f},{1.532f,.869f},{1.872f,.78f},{2.233f,.586f},{2.453f,.474f}};
      d.ctr={{-2.453f,.747f},{-2.294f,.743f},{-1.877f,.795f},{-1.022f,.858f},{-.57f,.811f},
             {.647f,.749f},{1.198f,.739f},{1.693f,.681f},{2.196f,.548f},{2.453f,.474f}};
      d.side={{.122f,.094f},{.169f,.071f},{.21f,.055f},{.354f,.041f},{.503f,.009f},
              {.561f,0},{.638f,.008f},{.736f,.045f},{.897f,.087f}};
      d.nose={{.123f,0},{.189f,.021f},{.258f,.04f},{.29f,.015f},{.344f,.004f},
              {.408f,.013f},{.484f,.04f}};
      d.tail={{.123f,.248f},{.272f,.151f},{.371f,.067f},{.422f,.044f},{.451f,.058f},
              {.64f,.036f},{.714f,.007f},{.754f,0}};
      d.over={{-2.328f,.067f},{-1.732f,.117f},{-1.094f,.032f},{-.704f,.015f},{.984f,.009f},
              {1.444f,.086f},{1.838f,.144f},{2.375f,.047f}};
      d.y0=.125f; d.yb=.218f; d.yF=.304f; d.yR=.405f; d.rs=.043f; d.flare=.011f;
      d.overF=.009f; d.overR=.018f;
      d.A[0]={1.11f,.794f}; d.A[1]={.627f,.971f}; d.A[2]={.313f,1.015f};
      d.C[0]={-1.088f,.849f}; d.C[1]={-.849f,.987f}; d.C[2]={-.562f,1.014f};
      d.roofUp=.022f; d.crown=.056f; d.roofW=.551f; d.bulge=.04f;
      d.bowF=.286f; d.bowR=.188f; d.bowT=.102f; d.edge=.05f;
      d.press=[](vec2 p,vec2,float y){
        return .05f*smooth(.964f,.147f,fabsf(p.x+.116f))*smooth(.287f,0,fabsf(y-.389f+.039f*p.x));
      };
      d.swell=[](float x,float z){
        float f=smooth(1.167f,1.602f,x)*smooth(2.352f,1.918f,x);
        float b=smooth(-1.087f,-1.492f,x)*smooth(-2.328f,-1.664f,x);
        return f*(.03f*smooth(.284f,0,fabsf(z-.655f))-.021f*smooth(.255f,0,fabsf(z-.31f)))+
               b*(.074f*smooth(.233f,0,z)-.028f*smooth(.153f,0,fabsf(z-.496f)));
      };
    }
  }
  // Aurora-type beam. Elliptical ridged bezels and cut clear optics,
  // each in its own breakable lamp rather than painted on the bumper.
  void iris(float t,float y,float rx,float ry,float lift,float rake,bool aft,
            unsigned tint,Finish frame){
    const int L=aft?LT_TAIL:LT_HEAD_L,R=aft?LT_TAIL:LT_HEAD_R;
    auto ring=[&](Mesh &left,Mesh &right,float r0,float r1,float h0,float h1,Finish finish){
      pair(left,right,[&](Pen &k){
        k.m.st=finish;
        k.grid(lin(0,TAU,hi?46:17),{0,1},[&](float a,float v){
          float r=lerpM(r0,r1,v),u=t+rx*r*cosf(a),w=y+ry*r*sinf(a)+rake*r*cosf(a);
          float d=lift+lerpM(h0,h1,v);
          return aft?B(u,w,-d):F(u,w,-d);
        });
      });
    };
    Mesh &m=aft?o.body:o.part[VP_LAMP_L],&r=aft?o.body:o.part[VP_LAMP_R];
    ring(m,r,1.f,.951f,-lift,.004f,black);
    ring(m,r,.951f,.893f,.004f,.008f,frame);
    ring(m,r,.893f,.824f,.008f,.002f,smoke);
    ring(m,r,.824f,.649f,.002f,.003f,aft?S(0x891319,M_PLAIN,.11f):ice);
    ring(m,r,.649f,.019f,.003f,.002f,black);
    ring(o.lit[L],o.lit[R],.806f,.686f,.004f,.006f,S(tint,M_GLOW,.16f,aft?.089f:.36f));
    if(aft){
      ring(o.lit[LT_BRAKE],o.lit[LT_BRAKE],.809f,.685f,.007f,.009f,S(0xff291b,M_GLOW,.19f,.43f));
      o.tail=B(t,y);
    }else{
      vec3 pos=F(t,y,-lift-.009f);
      if(hi)pair(m,r,[&](Pen &k){projector(k,pos,ry*.531f,{1,0,.146f});});
      glowDisc(o.lit[L],o.lit[R],pos+vec3{.018f,0,0},ry*.353f,tint,.64f);
      o.head=pos;
    }
  }

  void sona(){
    seatF=S(0xb79266,M_PLAIN,.47f);inner=S(0x183237,M_PLAIN,.57f);handleF=nickel;
    if(hi)pane=S(0x1e373b,M_PANE,.04f,0,.21f);
    shell(1.982f,-1.953f,.384f,2.139f,-2.131f,{}, {},
          line(.605f,.643f),line(-.839f,-.79f));
    roof({{{0,.056f,0},{2,-.769f,-.608f},0},{{2,-.812f,-.653f},{1,.248f,0},-1}},
           .857f,.935f,nickel);
    interior(-1.026f,.801f,.204f,.465f,.875f,nickel);
    powerUnit(.944f,1.916f,.631f,S(0x315563,M_METAL,.24f,0,.46f),9,true);
    boot(-2.083f,-1.813f,.55f,.286f,.731f);
    valance(paint,paint,0,.304f,.369f);

    // Low double oval pods beneath a continuous arch of cool white glass.
    const Finish pearl=S(0xe4cc9d,M_METAL,.26f,0,.74f);
    iris(.75f,.491f,.192f,.093f,.017f,.047f,false,0xc0f7ff,pearl);
    both(o.body,[&](Pen &k){
      k.m.st=nickel;
      k.grid(lin(0,1,n(38)),{0,.4f,1},[&](float a,float v){
        float w=.506f+.139f*a*a;
        return F(a*.994f,w+v*.014f,-.012f-.004f*sinf(v*PI));
      },hi?12:0,nullptr,.015f);
      k.m.st=ice;
      k.grid(lin(.054f,1,n(38)),{0,1},[&](float a,float v){
        return F(a*.987f,.489f+.139f*a*a+v*.013f,-.015f);
      });
      silkMould(k,nickel,.732f,1.006f,.615f,.632f,.009f,.004f,.007f,.026f,.032f);
      silkMould(k,ice,.753f,.99f,.593f,.61f,.009f,.003f,.007f,.026f,.032f);
    });
    stripLamp(o.body,false,LT_IND_L,.971f,1.091f,.538f,.581f,.027f,-.009f,.018f,0xffac47,amber);
    bezel(o.part[VP_BUMP_F],false,.386f,.901f,.261f,.296f,.092f,.128f,.045f,.022f,.028f,black);
    both(o.part[VP_BUMP_F],[&](Pen &k){
      saloonBand(k,false,alu,.421f,.842f,.257f,.268f,.038f,.049f,.035f,.004f,12);
      saloonBand(k,false,smoke,.463f,.812f,.231f,.242f,.036f,.045f,.031f,.004f,12);
      saloonBand(k,false,smoke,.478f,.824f,.284f,.295f,.036f,.045f,.038f,.004f,12);
    });
    // No exhaust cutouts on the battery car. Finish the sill and diffuser
    // with an unbroken champagne bead and a single charge-port inlay.
    both(o.body,[&](Pen &k){
      silkMould(k,pearl,-.893f,1.032f,.181f,.206f,.019f,.008f,.012f,0,.002f);
      silkMould(k,smoke,-.868f,1.011f,.207f,.224f,.019f,.003f,.008f);
    });
    if(hi){
      Pen p(&o.body);
      p.m.st=smoke;
      p.grid(lin(0,TAU,43),{0,1},[&](float a,float v){
        float r=.072f+.006f*v;
        return sh.side(-1.896f+r*cosf(a),.657f+r*sinf(a))+vec3{0,0,.006f};
      });
    }
    bumperStrip(true,.244f,.018f,.024f,pearl);
    iris(.726f,.623f,.266f,.081f,.012f,.056f,true,0xfa2315,smoke);
    stripLamp(o.body,true,LT_REV,.618f,.715f,.6f,.623f,.021f,0,.022f,0xffffff,alu);
    stripLamp(o.body,true,LT_IND_L,.743f,.842f,.629f,.651f,.021f,0,.022f,0xff9b29,amber);
    bezel(o.part[VP_TRUNK],true,0,.375f,.591f,.608f,.107f,.066f,.024f,0,.011f,smoke);
    script(.591f,.338f,.02f);
  }

  void meridian(){
    seatF=S(0xac7047,M_PLAIN,.46f);inner=S(0x492c21,M_WOOD,.48f);handleF=gold;
    if(hi)pane=S(0x322b29,M_PANE,.039f,0,.19f);
    shell(2.24f,-2.209f,.415f,2.361f,-2.364f,
          {{0,.392f,.497f,.669f},{.486f,.909f,.521f,.652f}}, {},
          line(.934f,.986f),line(-.227f,-.194f),line(-.238f,-.205f),line(-1.004f,-1.066f));
    roof({{{0,.055f,0},{2,-.184f,-.228f},0},{{2,-.236f,-.277f},{2,-1.027f,-.931f},1},
          {{2,-1.091f,-.983f},{1,.129f,0},-1}},.854f,.924f,nickel,0x211d1e);
    interior(-1.318f,.933f,.25f,.833f,1.026f,gold,-.743f);
    engineBay(1.291f,2.216f,.587f,.223f,.807f,8,0x854938);
    boot(-2.357f,-1.785f,.661f,.323f,.831f);
    valance(paint,paint,.436f,.35f,.384f);
    exhaust(-2.547f,.25f,.563f,.042f,.262f,true);

    // Long, low filigree grille with a brushed perimeter and bifurcated
    // warm white daytime lights. A thin graphite roof reads as one surface
    // with the print on the glass in night-time street reflections.
    grille(0,.392f,.497f,.669f,0,6,nickel,.082f);
    surround(o.body,false,0,.392f,.497f,.669f,.016f,gold,.009f);
    headlamp(.486f,.909f,.521f,.652f,.076f,
       {{.559f,.584f,.053f},{.695f,.584f,.05f},{.808f,.584f,.04f}},.872f,.908f,black);
    surround(o.body,false,.486f,.909f,.521f,.652f,.013f,black,.012f);
    const Finish honey=S(0xffddb0,M_GLOW,.19f,.39f);
    both(o.body,[&](Pen &k){
      saloonBand(k,false,smoke,.438f,1.083f,.661f,.686f,.007f,.011f,.057f,.02f,12);
      saloonBand(k,false,honey,.455f,1.064f,.669f,.681f,.015f,.015f,.056f,.008f);
      saloonBand(k,false,nickel,.458f,.996f,.492f,.507f,.008f,.012f,.012f,0,12);
      for(int i=0;i<5;i++){
        float t=.93f+i*.034f;
        saloonBand(k,false,i==4?gold:honey,t,t+.016f,.527f+.008f*i,.65f+.008f*i,.014f,.014f,0,.022f,15);
      }
      silkMould(k,gold,-1.079f,1.166f,.204f,.219f,.021f,.005f,.006f);
      silkMould(k,smoke,1.054f,1.46f,.782f,.86f,.007f,.003f,.033f,.031f,.024f);
      silkMould(k,nickel,1.089f,1.443f,.816f,.83f,.015f,.004f,.006f,.008f,.024f);
    });
    for(bool aft:{false,true}){
      bumperStrip(aft,.271f,.017f,.023f,nickel,.326f);
      bumperStrip(aft,.311f,.037f,.021f,black,.457f);
      pair(o.part[aft?VP_DOOR_RL:VP_DOOR_FL],o.part[aft?VP_DOOR_RR:VP_DOOR_FR],[&](Pen &k){
        silkMould(k,nickel,aft?-.997f:-.176f,aft?-.259f:.914f,.32f,.338f,.008f,.004f,.007f);
      });
    }
    bezel(o.body,true,.444f,1.131f,.627f,.726f,.157f,.081f,.036f,.039f,.013f,black);
    for(int i:{-1,1}){
      stripLamp(o.body,true,LT_TAIL,.48f,1.083f,.632f+.036f*i,.718f+.018f*i,.021f,.008f,.023f,
                0xef2b1d,S(0x8b111b,M_PLAIN,.12f));
    }
    stripLamp(o.body,true,LT_IND_L,.795f,.981f,.671f,.701f,.018f,.003f,.023f,0xff8a25,amber);
    stripLamp(o.body,true,LT_REV,.527f,.674f,.637f,.655f,.022f,.003f,.023f,0xffffef,nickel);
    o.tail=B(.756f,.669f);
    both(o.part[VP_TRUNK],[&](Pen &k){
      saloonBand(k,true,black,0,.403f,.548f,.686f,.009f,.009f,0,0,15);
      saloonBand(k,true,gold,0,.403f,.686f,.697f,.008f,.014f,0,0,12);
    });
    script(.617f,.393f,.017f);
  }

  // An extruded arched wing. The uprights land on the moving tail lid,
  // keeping its complete span attached if the boot is damaged.
  void stabiliser(float x,float y,float end,float width,float chord,float mount,float sway,Finish material){
    wingOn(x,y,width,chord,.037f,end);
    both(o.part[VP_TRUNK],[&](Pen &k){
      float foot=x+sway,base=sh.topY(foot,mount);
      k.m.st=material;
      k.grid(lin(0,1,n(9)),lin(0,TAU,n(20)),[&](float v,float a){
        float roll=1+.56f*powf(fabsf(v-.5f)*2,4);
        return vec3{foot-v*sway+cosf(a)*.047f*roll,
          lerpM(base-.012f,y+.005f,v),mount+sinf(a)*.012f*roll};
      });
    });
  }

  void splice(){
    seatF=S(0x903831,M_CLOTH,.65f);inner=S(0x202327,M_CLOTH,.82f);handleF=smoke;
    if(hi)pane=S(0x273337,M_PANE,.049f,0,.29f);
    shell(1.917f,-1.885f,.381f,2.053f,-2.019f,
         {{0,.292f,.511f,.612f},{.344f,.901f,.504f,.618f}}, {},
         line(.721f,.819f),line(-.678f,-.572f));
    roof({{{0,.054f,0},{2,-.558f,-.433f},0},{{2,-.639f,-.528f},{1,.257f,0},-1}},
         .859f,.911f,black,0x15191d);
    interior(-1.183f,.854f,.203f,.653f,.92f,alu,-.824f,true);
    engineBay(1.132f,1.885f,.577f,.204f,.738f,6,0xad3725);
    boot(-2.024f,-1.51f,.621f,.346f,.847f);
    valance(paint,paint,.497f,.363f,.399f);
    exhaust(-2.216f,.261f,.597f,.064f,.254f,true);
    stabiliser(-1.976f,1.105f,1.162f,.903f,.182f,.462f,.097f,smoke);
    tunerHood(1.202f,.63f,.455f,.103f,6,smoke);

    // Air-to-air cooler with horizontal cores and three upright dividers.
    const Finish signal=S(0xff6d42,M_GLOW,.16f,.32f);
    grille(0,.292f,.511f,.612f,1,13,smoke,.053f);
    surround(o.body,false,0,.292f,.511f,.612f,.013f,black,.012f);
    headlamp(.344f,.901f,.504f,.618f,.071f,
        {{.445f,.559f,.038f},{.554f,.559f,.043f},{.694f,.559f,.049f}},.813f,.894f,smoke);
    surround(o.body,false,.344f,.901f,.504f,.618f,.014f,black,.009f);
    both(o.body,[&](Pen &k){
      saloonBand(k,false,ice,.351f,.838f,.619f,.633f,.015f,.015f,.032f,.008f,12);
      saloonBand(k,false,black,.902f,1.087f,.491f,.631f,.009f,.009f,.034f,.009f,15);
      for(int i=0;i<3;i++){
        float t=.914f+.052f*i;
        saloonBand(k,false,signal,t,t+.021f,.516f,.601f,.018f,.018f,.009f,.038f);
      }
      silkMould(k,black,-.895f,.933f,.155f,.209f,.024f,.013f,.02f);
      silkMould(k,signal,-.864f,.91f,.17f,.18f,.039f,.003f,.005f);
      for(int i=0;i<3;i++){
        float x=.867f+.08f*i;
        silkMould(k,smoke,x,x+.033f,.657f,.745f,.008f,.009f,.014f,.043f,.007f);
      }
    });
    bezel(o.part[VP_BUMP_F],false,.594f,.957f,.323f,.34f,.192f,.136f,.035f,.055f,.019f,black);
    both(o.part[VP_BUMP_F],[&](Pen &k){
      if(hi)for(int j=0;j<10;j++){
        float y=.209f+.02f*j;
        saloonBand(k,false,smoke,0,.467f,y,y+.009f,-.032f,-.023f,0,0,12);
      }
      for(float t:{.227f,.419f})
        saloonBand(k,false,alu,t,t+.018f,.202f,.41f,-.022f,-.022f,0,0,15);
      for(int i=0;i<3;i++){
        float t=.653f+.091f*i;
        saloonBand(k,false,smoke,t,t+.044f,.257f,.403f,.03f,.043f,0,.032f,15);
        saloonBand(k,false,alu,t+.018f,t+.026f,.27f,.392f,.04f,.05f,0,.031f);
      }
    });
    bumperStrip(false,.166f,.016f,.021f,signal);
    bumperStrip(true,.182f,.016f,.023f,black);

    // Four ring-shaped brake assemblies under one smoked rear panel.
    bezel(o.body,true,.399f,.983f,.705f,.724f,.223f,.215f,.048f,0,.011f,black);
    iris(.536f,.71f,.108f,.091f,.016f,0,true,0xee0d18,smoke);
    iris(.788f,.721f,.115f,.093f,.016f,0,true,0xff1524,smoke);
    stripLamp(o.body,true,LT_REV,.489f,.583f,.71f,.71f,.034f,0,.024f,0xffffff,alu);
    stripLamp(o.body,true,LT_IND_L,.742f,.834f,.722f,.722f,.037f,0,.024f,0xff9324,amber);
    bezel(o.part[VP_TRUNK],true,0,.375f,.704f,.705f,.221f,.222f,.005f,0,.011f,black);
    script(.707f,.393f,.021f);
  }

  // Pressure relief in the rear fenders. Inset the flank via CarDef::press,
  // then wrap a curved intake mouth back out from the drawn-in door. The
  // painted rim fades into the shoulder and never crosses a door cutline.
  void duct(float x,float y,float width,float height,float rake,Finish rim){
    both(o.body,[&](Pen &k){
      auto point=[&](float a,float r,float h){
        float v=sinf(a)*r;
        float u=r*cosf(a)*(1+.31f*sinf(a)*sinf(a));
        float px=x+u*width*(1+.361f*v)+rake*v,py=y+height*v;
        return sh.side(px,py)+vec3{0,0,h};
      };
      auto roll=[&](Finish f,float a,float b,float hi0,float hi1){
        k.m.st=f;
        k.grid(lin(0,TAU,hi?62:23),lin(0,1,n(6)),[&](float t,float v){
          float s=lerpM(a,b,v),h=lerpM(hi0,hi1,v);
          return point(t,s,.009f+h*(.71f-.29f*cosf(t)));
        });
      };
      roll(dark,.0001f,.771f,.005f,.005f);
      roll(smoke,.771f,.835f,.005f,.031f);
      roll(rim,.835f,.911f,.031f,.033f);
      roll(paint,.911f,1,.033f,-.012f);
      if(hi){
        for(int i=-2;i<=2;i++){
          float row=.238f*i,rx=sqrtf(.733f*.733f-row*row)*(1+.31f*row*row);
          k.m.st=i==0?S(0x87a5b8,M_METAL,.31f,0,.47f):S(0x49555d,M_METAL,.34f,0,.43f);
          k.grid(lin(-rx,rx,12),{0,.19f,.42f,.78f,1},[&](float u,float v){
            float fy=row+.066f*(v-.5f)+.037f*u;
            float px=x+u*width*(1+.361f*fy)+rake*fy;
            return sh.side(px,y+height*fy)+vec3{0,0,.017f+.014f*sinf(v*PI)};
          });
        }
      }
    });
  }
  void deckVents(float fore,float back,float z,float width,int count,float lean,Finish metal){
    both(o.part[VP_TRUNK],[&](Pen &k){
      k.hy=0;
      float pitch=(fore-back)/count;
      auto P=[&](float u,float v,float h){
        float a=fore-u*(fore-back)-lean*v;
        return sh.top(a,z+width*v*(.75f+.25f*sinf(PI*u)))+vec3{0,h,0};
      };
      k.m.st=black;
      k.grid(lin(0,1,n(24)),lin(-1,1,n(14)),[&](float u,float v){return P(u,v,.009f);},15);
      k.m.st=metal;
      for(int i=0;i<count;i++){
        k.grid({0,.19f,.8f,1},lin(-1,1,n(14)),[&](float u,float v){
          float h=.012f+(.011f+.13f*pitch)*(1-u)*(1-.67f*v*v);
          return P((i+.14f+.53f*u)/count,v*.966f,h);
        },hi?15:0,nullptr,.009f);
      }
    });
  }
  void groundEffect(float a,float b,float h,float rise,Finish edge,int nfin){
    both(o.body,[&](Pen &k){
      k.m.st=black;
      auto P=[&](float u,float v,float lift){
        float down=rise*(.223f*powf(u,7)+powf(1-u,5));
        float x=lerpM(a,b,u),y=h+down+v*.035f;
        return sh.side(x,y)+vec3{0,0,lift+.046f*sinf(PI*v)+.033f*down/rise};
      };
      k.grid(lin(0,1,n(47)),{0,.08f,.23f,.47f,.75f,1},[&](float u,float v){return P(u,v,.033f);},15,nullptr,.055f);
      k.m.st=edge;
      k.grid(lin(.012f,.996f,n(47)),{.353f,.487f,.595f},[&](float u,float v){return P(u,v,.038f);});
    });
    both(o.part[VP_BUMP_R],[&](Pen &k){
      for(int i=0;i<nfin;i++){
        float t=.109f+.671f*i/nfin;
        k.m.st=smoke;
        k.grid(lin(0,1,n(11)),lin(0,TAU,n(12)),[&](float u,float a){
          vec3 q=B(t+.011f*cosf(a),sh.d.y0+.075f,-.029f);
          q.y-=.039f-.094f*u+.059f*sinf(a);
          q.x+=.018f-.112f*u-.043f*sinf(a);
          return q;
        });
      }
    });
  }

  void cirren(){
    seatF=S(0x935537,M_CLOTH,.61f);inner=S(0x221f23,M_PLAIN,.54f);handleF=smoke;
    if(hi)pane=S(0x26373e,M_PANE,.047f,0,.24f);
    shell(1.979f,-1.993f,.351f,2.095f,-2.16f,
         {{.553f,.894f,.371f,.472f}}, {},
         line(.87f,.951f),line(-.483f,-.439f));
    roof({{{0,.054f,0},{2,-.427f,-.244f},0},{{2,-.487f,-.3f},{1,.107f,0},-1}},
         .855f,.919f,black,0x15191e);
    interior(-.633f,.714f,.168f,.771f,.861f,gold);
    powerUnit(-2.093f,-1.319f,.74f,S(0x963c1f,M_METAL,.33f,0,.42f),5,false);
    boot(1.341f,2.001f,.492f,.252f,.504f);
    valance(paint,smoke,.342f,.24f,.356f);
    exhaust(-2.328f,.36f,.532f,.061f,.287f,true);
    duct(-.668f,.477f,.144f,.165f,-.031f,smoke);
    groundEffect(-.871f,.974f,.128f,.116f,ice,4);
    deckVents(-1.459f,-2.064f,.395f,.132f,8,.046f,smoke);

    // High haunches sweep back from a pair of crescent light signatures.
    // The branch climbs the wing as soon as the outline starts rounding.
    headlamp(.553f,.894f,.371f,.472f,.061f,
             {{.614f,.417f,.037f},{.713f,.417f,.039f},{.8f,.419f,.036f}},.852f,.893f,black);
    surround(o.body,false,.553f,.894f,.371f,.472f,.012f,black,.009f);
    both(o.body,[&](Pen &k){
      auto slash=[&](float h,float tall,float depth,Finish f){
        k.m.st=f;
        k.grid(lin(0,1,n(47)),{0,.5f,1},[&](float u,float v){
          float a=.318f+.864f*u;
          float y=h+.034f*u+.16f*u*u*u;
          return F(a,y+tall*(v-.5f),-depth-.003f*sinf(v*PI));
        },hi?15:0,nullptr,.009f);
      };
      slash(.461f,.048f,.009f,black);slash(.464f,.016f,.016f,ice);
    });
    bezel(o.part[VP_BUMP_F],false,.454f,.965f,.239f,.252f,.145f,.139f,.037f,.077f,.026f,black);
    both(o.part[VP_BUMP_F],[&](Pen &k){
      for(int i=0;i<3;i++){
        float t=.575f+.12f*i;
        saloonBand(k,false,smoke,t,t+.044f,.201f,.291f,.038f,.051f,0,.048f,15);
        saloonBand(k,false,alu,t+.013f,t+.021f,.207f,.286f,.046f,.06f,0,.047f);
      }
    });
    bumperStrip(false,.146f,.017f,.022f,black);

    bezel(o.body,true,.363f,1.127f,.588f,.649f,.216f,.093f,.043f,.074f,.013f,black);
    for(int row=0;row<2;row++){
      float y=.561f+.062f*row;
      stripLamp(o.body,true,LT_TAIL,.462f,1.019f,y,.623f+.034f*row,.027f,.021f,.024f,
                0xed151b,S(0xa2171c,M_PLAIN,.17f));
    }
    stripLamp(o.body,true,LT_IND_L,.841f,1.062f,.635f,.651f,.012f,.004f,.024f,0xff8e15,amber);
    stripLamp(o.body,true,LT_REV,.481f,.634f,.597f,.613f,.015f,.004f,.024f,0xffffff,alu);
    o.tail=B(.719f,.628f);
    bezel(o.part[VP_TRUNK],true,0,.344f,.584f,.59f,.214f,.211f,.009f,0,.013f,black);
    script(.587f,.371f,.022f);
  }

  void vanta(){
    seatF=S(0x224148,M_CLOTH,.65f);inner=S(0x1e2025,M_PLAIN,.63f);handleF=smoke;
    if(hi)pane=S(0x202c37,M_PANE,.049f,0,.26f);
    shell(2.093f,-2.047f,.397f,2.24f,-2.241f,{}, {},
         line(.967f,1.015f),line(-.532f,-.41f));
    roof({{{0,.054f,0},{2,-.415f,-.248f},0},{{2,-.476f,-.307f},{1,.138f,0},-1}},
         .855f,.921f,black,0x15191f);
    interior(-.656f,.668f,.157f,.826f,.81f,alu);
    powerUnit(-2.187f,-1.318f,.68f,S(0x42565a,M_METAL,.31f,0,.67f),8,true);
    boot(1.391f,2.018f,.416f,.227f,.451f);
    valance(smoke,black,.413f,.227f,.313f);
    exhaust(-2.365f,.339f,.497f,.058f,.348f,true);
    const Finish plasma=S(0x72eff7,M_GLOW,.16f,.48f);
    duct(-.759f,.485f,.171f,.193f,.082f,black);
    groundEffect(-.981f,1.083f,.147f,.143f,plasma,5);
    deckVents(-1.468f,-2.145f,.346f,.163f,6,.067f,smoke);
    stabiliser(-2.239f,.921f,.85f,.952f,.235f,.563f,.117f,black);

    // Airframe-inspired sloping optics with individual pearl projectors.
    // The sealed nose remains uncut above the two splitter tunnels.
    bezel(o.body,false,.224f,1.168f,.367f,.452f,.074f,.112f,.035f,.055f,.012f,black);
    for(int i=0;i<5;i++){
      float t=.543f+.093f*i,w=.391f+.009f*i;
      vec3 pos=F(t,w,-.024f);
      pair(o.part[VP_LAMP_L],o.part[VP_LAMP_R],[&](Pen &k){
        if(hi)projector(k,pos,.025f,{1.f,.04f,.16f});
        else{
          k.m.st=alu; k.turn(pos,{1,0,0},{{.031f,0},{.002f,.015f}},10);
        }
      });
      glowDisc(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],pos+vec3{.018f,0,0},.016f,0xdaf8ff,.67f);
    }
    o.head=F(.742f,.409f);
    both(o.body,[&](Pen &k){
      saloonBand(k,false,plasma,.259f,.484f,.362f,.373f,.023f,.023f,.018f,.011f);
      saloonBand(k,false,plasma,.31f,.484f,.38f,.391f,.023f,.023f,.018f,.011f);
      saloonBand(k,false,ice,.446f,1.147f,.431f,.445f,.022f,.023f,.055f,.011f);
      silkMould(k,black,1.163f,1.701f,.746f,.786f,.011f,.006f,.02f,0,.004f);
      for(int i=0;i<6;i++){
        float x=1.194f+.08f*i;
        silkMould(k,plasma,x,x+.051f,.758f,.773f,.023f,.003f,.006f,.012f);
      }
    });
    stripLamp(o.body,false,LT_IND_L,.976f,1.127f,.424f,.44f,.029f,.014f,.021f,0xff9632,amber);
    bezel(o.part[VP_BUMP_F],false,.474f,1.036f,.228f,.237f,.125f,.117f,.024f,-.079f,.022f,black);
    both(o.part[VP_BUMP_F],[&](Pen &k){
      for(int i=0;i<4;i++){
        float t=.564f+.118f*i;
        saloonBand(k,false,smoke,t,t+.05f,.182f,.276f,.032f,.046f,0,-.061f,15);
        saloonBand(k,false,alu,t+.018f,t+.026f,.188f,.267f,.041f,.058f,0,-.059f);
      }
    });
    bumperStrip(false,.146f,.012f,.026f,plasma,.42f);
    bezel(o.body,true,.42f,1.109f,.551f,.588f,.222f,.181f,.031f,-.048f,.013f,black);
    for(int i=0;i<9;i++){
      float t=.472f+i*.064f,dy=.025f*cosf(.59f*i);
      stripLamp(o.body,true,LT_TAIL,t,t+.037f,.557f+dy,.564f+dy,.118f,-.051f,.023f,
                0xfb1921,S(0xbd2424,M_PLAIN,.16f));
    }
    stripLamp(o.body,true,LT_IND_L,1.057f,1.081f,.591f,.591f,.119f,-.051f,.023f,0xff9928,amber);
    stripLamp(o.body,true,LT_REV,.656f,.834f,.636f,.639f,.025f,.011f,.023f,0xe3ffff,alu);
    o.tail=B(.756f,.589f);
    bezel(o.part[VP_TRUNK],true,0,.388f,.551f,.551f,.224f,.222f,.011f,0,.012f,black);
    script(.551f,.369f,.021f);
  }
  // The secondary flap moves about its leading edge as road speed builds.
  // Mounts stay on the lid, while the separate foil uses that same damage
  // transform plus pitch (see Suspension.inc). Keep these pivots in sync.
  void brakeFoil(){
    bool track=kind==VK_VANTA;
    vec3 hub=track?vec3{-2.314f,.963f,0}:vec3{-2.153f,.835f,0};
    float span=track?.649f:.747f,mount=track?.54f:.588f;
    float chord=track?.125f:.173f;
    Pen p(&o.club[VP_TRUNK]);
    p.hy=hub.y;
    auto shape=[&](float t,float a){
      float b=fabsf(t),edge=smooth(.74f,1,b);
      float u=.5f-.5f*cosf(a),taper=sqrtf(std::max(.0001f,1-powf(b,14)));
      float back=chord*u*(1-.297f*edge);
      float y=(track?.015f:.011f)*u*u+(track?.009f:.013f)*sinf(a)*taper*(1-.37f*u);
      return hub+vec3{-back+.036f*edge*u,y-.004f*edge,span*t};
    };
    p.m.st=track?smoke:paint;
    p.grid(lin(-1,1,n(44)),lin(0,TAU,n(20)),shape);
    p.m.st=black;
    p.grid(lin(-.969f,.969f,n(38)),{PI-.556f,PI,PI+.552f},[&](float t,float a){
      return shape(t,a)+vec3{-.003f,0,0};
    });
    p.m.st=track?ice:red;
    p.grid(lin(-.36f,.36f,n(12)),{PI-.34f,PI,PI+.34f},[&](float t,float a){
      return shape(t,a)+vec3{-.005f,0,0};
    });
    both(o.part[VP_TRUNK],[&](Pen &k){
      vec3 joint=hub+vec3{0,0,mount};
      vec3 foot=joint+vec3{.015f,0,0};
      foot.y=track?.925f:sh.topY(foot.x,foot.z)-.005f;
      k.m.st=black;
      k.m.cyl(foot,joint,.021f,.017f,hi?16:6);
      k.m.st=alu;
      k.m.cyl(joint-vec3{0,0,.022f},joint+vec3{0,0,.022f},.011f,.011f,hi?16:6);
    });
  }
  void assemble(){
    switch(kind){
      case VK_KITE: kite();break;
      case VK_SONORA: sona();break;
      case VK_SPLICE: splice();break;
      case VK_MERIDIAN: meridian();break;
      case VK_CIRRUS: cirren();brakeFoil();break;
      case VK_VANTA: vanta();brakeFoil();break;
      case VK_OBERON: oberon();break;
    }
    if(hi)wipers();
  }
  void distant(Mesh &mesh){
    silhouette(mesh);
    // Retain the raked wing and the black helmet roof at the last LOD.
    if(kind!=VK_OBERON&&kind!=VK_SONORA)for(auto &v:mesh.v){
      if(v.m[0]!=M_CARPAINT||v.p.y<sh.d.A[2].y-.007f)continue;
      v.m[0]=M_METAL;v.m[1]=MB::b8(.22f);v.m[3]=MB::b8(.41f);
      v.c[0]=21;v.c[1]=25;v.c[2]=30;
    }
    if(kind==VK_VANTA || kind==VK_SPLICE){
      const bool track=kind==VK_VANTA;
      Pen k(&mesh);
      float x=track?-2.239f:-1.976f, y=track?.921f:1.105f, w=track?.952f:.903f;
      k.hy=y;k.m.st=paint;
      k.grid(lin(-1,1,6),lin(0,TAU,4),[&](float t,float a){
        return vec3{x+.1f*cosf(a),y+.022f*sinf(a)+(track?-.071f:.057f)*powf(t,8),w*t};
      });
    }
  }
};
