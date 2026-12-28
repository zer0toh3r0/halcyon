// Two original coach bodies, built into the same deformable part meshes and
// LOD chain as the fleet. Coordinates are metres, nose at +X, driver at -Z.
struct QuarterCoach : CarBuild {
  using CarBuild::CarBuild;
  const Finish brass=S(0xd0a466,M_METAL,.24f,0,.81f), gun=S(0x282e30,M_METAL,.34f,0,.59f),
               tyre=S(0x16191b,M_RUBBER,.67f), warm=S(0xffda96,M_GLOW,.22f,.33f);
  static CarDef profile(int k) {
    if(k!=VK_BROUGHAM && k!=VK_KEI)return defOf(k);
    CarDef d{};
    auto &spec=VEH[k];
    d.axF=spec.axF; d.axR=spec.axR; d.wy=spec.wheelR;
    d.ra=d.wy+.055f;
    d.formed=true;
    if(k==VK_BROUGHAM){
      // Narrowed waist and a long rolled front wing. The cabin sits well
      // back from the two proud shoulders of the battery cover.
      d.plan={{2.52f,0},{2.50f,.334f},{2.444f,.641f},{2.366f,.799f},{2.215f,.904f},
        {2.008f,.96f},{1.593f,.985f},{1.27f,.966f},{.98f,.933f},{.50f,.906f},{-.46f,.902f},
        {-.973f,.942f},{-1.446f,.995f},{-1.844f,.978f},{-2.172f,.913f},{-2.365f,.811f},
        {-2.458f,.648f},{-2.503f,.383f},{-2.52f,0}};
      d.sh={{-2.52f,.842f},{-2.27f,.940f},{-1.68f,1.022f},{-1.24f,1.048f},{-.46f,1.000f},
            {.36f,.994f},{.93f,1.012f},{1.68f,1.036f},{2.12f,1.011f},{2.52f,.91f}};
      d.ctr={{-2.52f,.842f},{-2.23f,.954f},{-1.65f,1.061f},{.91f,1.083f},{1.52f,1.073f},{2.21f,1.005f},{2.52f,.91f}};
      d.side={{.18f,.081f},{.25f,.047f},{.40f,.012f},{.55f,.009f},{.716f,0},{.807f,.012f},{1.07f,.070f}};
      d.nose={{.17f,.145f},{.288f,.048f},{.371f,0},{.44f,.003f},{.501f,.06f},{.640f,.071f},{.80f,.086f},{.96f,.157f}};
      d.tail={{.18f,.149f},{.269f,.059f},{.373f,0},{.447f,.013f},{.511f,.055f},{.666f,.055f},{.78f,.104f},{.93f,.208f}};
      d.over={{-2.06f,.078f},{-1.677f,.021f},{.89f,.019f},{1.27f,.067f},{1.78f,.119f},{2.39f,.102f}};
      d.y0=.19f; d.yb=.261f; d.yF=.477f; d.yR=.471f; d.rs=.074f; d.flare=.019f;
      d.overF=.013f; d.overR=.022f;
      d.A[0]={.93f,1.012f}; d.A[1]={.731f,1.315f}; d.A[2]={.383f,1.496f};
      d.C[0]={-1.68f,1.022f}; d.C[1]={-1.512f,1.38f}; d.C[2]={-1.184f,1.509f};
      d.roofUp=.031f; d.crown=.054f; d.roofW=.666f; d.bulge=.024f;
      d.bowF=.157f; d.bowR=.118f; d.bowT=.061f; d.edge=.052f;
      d.swell=[](float x,float z){
        float t=smooth(.91f,1.24f,x)*smooth(2.42f,2.185f,x);
        return t*(.019f*smooth(.074f,0,z)+.027f*smooth(.233f,0,fabsf(z-.64f)));
      };
    }else{
      // The short cab ends at the rear window. The independent ladder
      // frame and dropside bed sit behind it, above the second axle.
      d.axR=-9; // omit the second arch from the *cab* stamping
      d.plan={{1.86f,0},{1.848f,.436f},{1.811f,.633f},{1.739f,.732f},{1.636f,.777f},
              {1.423f,.798f},{1.054f,.804f},{.508f,.793f},{.347f,.758f},{.300f,.668f},{.289f,0}};
      d.sh={{.289f,1.061f},{1.22f,1.048f},{1.666f,1.017f},{1.86f,.981f}};
      d.ctr={{.289f,1.061f},{1.2f,1.083f},{1.621f,1.066f},{1.86f,.981f}};
      d.side={{.185f,.070f},{.314f,.011f},{.657f,0},{.861f,.002f},{1.094f,.031f}};
      d.nose={{.18f,.089f},{.246f,.041f},{.326f,.008f},{.452f,0},{.501f,.036f},{.789f,.039f},{.972f,.086f}};
      d.tail={{.21f,.028f},{1.06f,.022f}};
      d.over={{.299f,.012f},{1.58f,.012f},{1.72f,.047f}};
      d.y0=.216f; d.yb=.327f; d.yF=.475f; d.yR=.462f; d.rs=.042f; d.flare=.012f;
      d.overF=.012f; d.overR=.015f;
      d.A[0]={1.624f,1.022f}; d.A[1]={1.579f,1.468f}; d.A[2]={1.32f,1.803f};
      d.C[0]={.375f,1.061f}; d.C[1]={.370f,1.48f}; d.C[2]={.407f,1.833f};
      d.roofUp=.015f; d.crown=.051f; d.roofW=.69f; d.bulge=.015f;
      d.bowF=.121f; d.bowR=.020f; d.bowT=.044f; d.edge=.063f;
    }
    return d;
  }
  void assemble(){
    if(kind==VK_BROUGHAM)marlow();
    else if(kind==VK_KEI)finch();
    else { build(); return; }
    if(hi)wipers();
  }
  void distant(Mesh &mesh){
    if(kind!=VK_KEI){silhouette(mesh);return;}
    hasLid[0]=hasLid[1]=false;
    // The sentinel for the cab must never reach actual wheel geometry.
    sh.d.axR=s.axR;
    silhouette(mesh);
    MB m(&mesh);
    m.st=gun; m.bbox({-1.84f,.30f,-.55f},{.36f,.682f,.55f});
    m.st=paint; m.bbox({-1.838f,.647f,-.792f},{.263f,.924f,.792f});
    m.st=S(0x266781,M_CLOTH,.76f);m.bbox({-.73f,.87f,-.593f},{.144f,1.264f,.59f});
  }

  // Brass rings and luminous split apertures, assembled on the lamp pivots.
  void carriageLamps(){
    const int seg=hi?42:16;
    o.head=F(.654f,.724f,-.026f);
    const vec3 axis{1,0,0};
    pair(o.part[VP_LAMP_L],o.part[VP_LAMP_R],[&](Pen &k){
      k.m.st=paint;
      k.turn(o.head,axis,{{.158f,-.168f},{.156f,-.066f},{.144f,-.013f},{.13f,.007f}},seg);
      k.m.st=brass;
      k.turn(o.head,axis,{{.142f,-.012f},{.138f,.021f},{.13f,.030f},{.118f,.032f},{.113f,.018f}},seg);
      k.m.st=gun;
      k.turn(o.head,axis,{{.119f,.023f},{.102f,.025f},{.094f,.008f},{.0001f,.004f}},seg);
      k.m.st=chrome;
      k.turn(o.head,axis,{{.085f,.013f},{.078f,.02f},{.063f,.015f},{.053f,.004f}},seg);
      if(hi){
        k.m.st=S(0xa6c0cc,M_METAL,.12f,0,.51f);
        k.turn(o.head,axis,{{.063f,.012f},{.045f,.017f},{.002f,.021f}},22);
        k.m.st=brass;
        for(float y:{-.009f,.009f})
          k.m.cyl(o.head+vec3{.036f,y,.116f},o.head+vec3{.036f,y,-.116f},.004f,.004f,6);
      }
    });
    pair(o.lit[LT_HEAD_L],o.lit[LT_HEAD_R],[&](Pen &k){
      k.m.st=S(0xffedcc,M_GLOW,.15f,.63f);
      k.turn(o.head,axis,{{.108f,.031f},{.093f,.031f}},seg);
      k.turn(o.head,axis,{{.046f,.024f},{.0001f,.029f}},seg);
    });
    pair(o.lit[LT_IND_L],o.lit[LT_IND_R],[&](Pen &k){
      k.m.st=S(0xff8b11,M_GLOW,.12f,.41f);
      k.turn(o.head,axis,{{.115f,.034f},{.09f,.034f}},seg);
    });
  }

  // Raised hourglass crest. The same geometry marks the charging grille,
  // trunk lock and wheel-arch flash. Local +X is the observer's side.
  void crest(Mesh &mesh,vec3 p,float sign,float scale){
    Pen k(&mesh);k.m.st=brass;
    k.turn(p,{sign,0,0},{{.044f*scale,-.012f},{.044f*scale,.003f},{.040f*scale,.008f},
       {.036f*scale,.008f},{.035f*scale,.004f}},hi?36:14);
    k.m.st=gun;
    k.turn(p,{sign,0,0},{{.035f*scale,.005f},{.0001f,.005f}},hi?36:14);
    k.m.st=warm;
    auto edge=[&](float a,float b,float c,float d){
      k.m.cyl(p+vec3{.008f*sign,a*scale,b*scale},p+vec3{.008f*sign,c*scale,d*scale},.0027f*scale,.0027f*scale,6);
    };
    for(float side:{-1.f,1.f}){
      edge(.021f*side,-.018f,.021f*side,.018f);
      edge(-.021f,-.018f*side,.021f,.018f*side);
    }
  }

  void brightwork(){
    const Finish celadon=S(0xceffeb,M_GLOW,.31f,.22f), running=S(0xff9f40,M_GLOW,.24f,.18f);
    const Finish ruby=S(0xe9301c,M_GLOW,.26f,.17f);
    // Air guide shutters. A deep black backing with narrow oxidised brass
    // ribs, a central crest and two segmented pilot lights below the lenses.
    both(o.body,[&](Pen &k){
      k.m.st=dark;
      k.grid(lin(0,.348f,n(18)),lin(.499f,.822f,n(12)),[&](float t,float y){return F(t,y,.014f);});
      for(int j=0;j<8;j++){
        float x=.015f+.043f*j;
        k.m.st=brass;
        k.grid({-.005f,-.002f,.002f,.005f},lin(.5f,.822f,n(8)),[&](float t,float y){
          return F(x+t,y,-.007f+fabsf(t)*3);
        });
      }
      saloonBand(k,false,brass,0,.346f,.706f,.714f,.009f,.009f);
      saloonBand(k,false,brass,0,.346f,.619f,.625f,.009f,.009f);
      for(int j=0;j<3;j++){
        float t=.46f+j*.094f;
        saloonBand(k,false,gun,t-.004f,t+.089f,.502f,.546f,.011f,.010f,0,.003f,15);
        saloonBand(k,false,j<2?celadon:running,t,t+.084f,.513f,.530f,.014f,.014f);
      }
      for(int j=0;j<3;j++){
        float y=.601f+.045f*j;
        saloonBand(k,true,ruby,.571f,.738f,y,y+.009f,.009f,.009f);
      }
      saloonBand(k,true,brass,.422f,.554f,.665f,.685f,.015f,.015f);
      if(hi){
        silkMould(k,gun,.951f,1.228f,.748f,.825f,.007f,.003f,.025f,-.028f);
        for(int r=0;r<4;r++)
          silkMould(k,r==3?running:brass,.994f+.052f*r,1.006f+.052f*r,.757f,.816f,.013f,.003f,.004f,-.025f);
        silkMould(k,brass,-.986f,1.097f,.227f,.242f,.012f,.004f,.007f);
      }
    });
    both(o.part[VP_TRUNK],[&](Pen &k){
      saloonBand(k,true,gun,0,.418f,.607f,.732f,.021f,.017f,0,0,15);
      saloonBand(k,true,brass,0,.418f,.708f,.723f,.028f,.023f);
      saloonBand(k,true,brass,0,.418f,.614f,.623f,.025f,.023f);
      saloonBand(k,true,ruby,.089f,.413f,.660f,.674f,.023f,.024f);
    });
    crest(o.body,F(0,.664f,-.019f),1,1.38f);
    crest(o.part[VP_TRUNK],B(0,.666f,-.031f),-1.f,1.25f);
    if(!hi)return;
    // Open brass tang on the lid, in the form of two swept wings.
    MB m(&o.part[VP_HOOD]);m.st=brass;
    vec3 base=sh.top(2.214f,0);
    m.ball(base+vec3{0,.011f,0},{.057f,.014f,.029f},18,8);
    for(float s:{-1.f,1.f}){
      vec3 tip=base+vec3{-.075f,.096f,s*.036f};
      m.cyl(base+vec3{0,.013f,0},tip,.010f,.003f,10);
      m.cyl(base+vec3{-.064f,.053f,0},tip,.003f,.003f,8);
    }
    m.st=warm;m.ball(base+vec3{-.061f,.063f,0},{.006f,.012f,.006f},8,5);
  }

  void marlow(){
    const auto &c=sh.d;
    seatF=S(0x824e35,M_PLAIN,.50f); inner=S(0x3c2a22,M_WOOD,.41f);handleF=brass;
    if(hi)pane=S(0x203238,M_PANE,.062f,0,.19f);
    setHelm(.464f,.328f);
    hood(2.255f,1.066f,c.bowF*.86f);
    trunk(-2.208f,-1.810f,c.bowR*.88f,.422f,c.yR+.005f);
    fascia(o.body,false,0,sh.uOf(2.139f),c.yF+.005f,{{0,.347f,.503f,.819f}},paint);
    fascia(o.body,true,.426f,sh.L-sh.uOf(-2.15f),c.yR+.005f,
        {{.555f,.75f,.531f,.782f}},paint);
    side4(line(.883f,.904f),line(-.131f,-.143f),line(-.141f,-.153f),line(-.994f,-1.013f),2.139f,-2.15f,gun);
    size_t roof=o.body.v.size();
    glasshouse({{{0,.058f,0},{2,-.11f,-.166f},0},{{2,-.194f,-.243f},{1,.451f,0},1},
       {{1,.39f,0},{1,.232f,0},-1}},.841f,.90f,brass,gun);
    // Warm porcelain hardtop above a hand-polished brass waist strip.
    for(size_t j=roof;j<o.body.v.size();++j){
      Vtx &v=o.body.v[j];
      if(v.m[0]!=M_CARPAINT)continue;
      v.m[0]=M_METAL;v.m[1]=MB::b8(.31f);v.m[3]=MB::b8(.26f);
      v.c[0]=201;v.c[1]=184;v.c[2]=141;
    }
    seats({s.seat,{-.889f,.653f,0}},.626f); shelf(-1.153f,1.011f,.739f);
    cockpit(.955f,-1.177f,1.021f,.79f,inner,.293f);
    mirrors(.754f,1.086f,brass,{.068f,.058f,.095f});
    underside(.226f,2.29f,-2.29f,.776f);
    boot(-2.25f,-1.655f,.68f,.394f,.81f);
    {
      MB m(&o.guts);
      m.st=gun; m.roundBox({1.623f,.643f,0},{.62f,.209f,.52f},.063f);
      m.st=alu; m.roundBox({1.66f,.848f,0},{.574f,.031f,.49f},.028f);
      m.st=gun;for(int i=-4;i<=4;i++)m.box({1.66f,.88f,i*.095f},{.49f,.011f,.014f});
      m.st=S(0xca6729,M_RUBBER,.51f);
      for(float z:{-.45f,.45f})m.cyl({1.13f,.904f,z},{1.863f,.904f,z},.014f,.014f,8);
    }
    bumper(false,.209f,c.yF,0,0,0,paint);
    bumper(true,.223f,c.yR,0,0,0,paint);
    for(bool rear:{false,true}){
      bumperStrip(rear,.383f,.063f,.026f,brass);
      bumperStrip(rear,.333f,.021f,.023f,gun);
    }
    plates(.374f,.374f,VP_BUMP_R,.055f,.056f);
    brightwork();
    surround(o.body,false,0,.347f,.503f,.819f,.013f,brass,.008f);
    carriageLamps();
    taillamp(.555f,.750f,.531f,.588f,2);
    taillamp(.555f,.750f,.588f,.738f,0);
    taillamp(.555f,.750f,.738f,.782f,1);
    surround(o.body,true,.555f,.75f,.531f,.782f,.012f,brass,.008f);
    both(o.body,[&](Pen &k){coachArch(k,false);coachArch(k,true);});
    if(!hi)return;
    auto ribbon=[&](Mesh &left,Mesh &right,float a,float b){
      pair(left,right,[&](Pen &k){
        k.m.st=brass;
        k.grid(cuts(a,b,.042f),{0,.23f,.82f,1},[&](float x,float t){
          float y=.848f+.057f*smooth(.58f,1.75f,fabsf(x));
          return sh.side(x,y+.017f*t,.005f+.006f*sinf(t*PI));
        });
      });
    };
    ribbon(o.body,o.body,.914f,2.159f);
    ribbon(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],-.121f,.889f);
    ribbon(o.part[VP_DOOR_RL],o.part[VP_DOOR_RR],-.998f,-.149f);
    ribbon(o.body,o.body,-2.1f,-1.021f);
    // Inlaid spine on the hood, raised treatment on the latch.
    Pen spine(&o.part[VP_HOOD]); spine.hy=0; spine.m.st=brass;
    spine.grid(cuts(1.31f,2.23f,.036f),{-1,0,1},[&](float x,float t){
      return sh.top(x,.012f*t)+vec3{0,.006f+.008f*(1.f-t*t),0};
    });

  }


  // Hand-bent ladder rails, pressed dropsides, stamped wheel faces and axle.
  void workBed(){
    const Finish rail=S(0x677273,M_METAL,.46f,0,.60f), galvanized=S(0x99a6a4,M_METAL,.34f,0,.72f),
                 primer=S(0x825640,M_METAL,.61f,0,.37f), signal=S(0xe4ac52,M_PLAIN,.29f,.08f);
    MB b(&o.body);
    for(float side:{-1.f,1.f}){
      b.st=gun;
      b.roundBox({-.027f,.393f,.356f*side},{1.737f,.078f,.044f},.018f);
      b.st=rail;
      b.roundBox({-.783f,.642f,.743f*side},{1.038f,.032f,.037f},.013f);
      b.st=tyre;
      b.box({-1.433f,.251f,.663f*side},{.008f,.144f,.112f});
      if(hi){
        b.st=primer;
        b.roundBox({-.244f,.431f,.594f*side},{.386f,.146f,.117f},.032f);
        b.st=rail;
        for(float x:{-.526f,.04f})b.roundBox({x,.425f,.595f*side},{.022f,.147f,.129f},.018f);
      }
    }
    b.st=gun;
    b.cyl({s.axR,s.wheelR,-s.track},{s.axR,s.wheelR,s.track},.037f,.037f,10);
    b.ball({s.axR,s.wheelR,0},{.121f,.104f,.142f},12,6);
    b.roundBox({1.145f,.307f,0},{.54f,.081f,.481f},.036f);
    b.roundBox({-.78f,.627f,0},{1.031f,.04f,.74f},.019f);
    b.st=S(0x544238,M_WOOD,.65f);
    b.box({-.78f,.681f,0},{1.029f,.015f,.721f});
    if(hi){
      b.st=rail;
      for(int i=-4;i<=4;i++)b.roundBox({-.78f,.698f,i*.151f},{1.028f,.004f,.007f},.003f);
      b.st=gun;
      for(float x:{-1.66f,-1.23f,-.864f,-.28f,.135f})b.box({x,.541f,0},{.035f,.055f,.691f});
    }
    both(o.body,[&](Pen &k){
      // A folded arch with a dark return around the tyre.
      k.m.st=tyre;
      auto skin=[&](float a,float r,float z){
        return vec3{s.axR+r*cosf(a),s.wheelR+r*sinf(a),z};
      };
      k.grid(lin(-.09f,PI+.07f,n(36)),{0,1},[&](float a,float t){return skin(a,.318f,.498f+t*.302f);});
      k.m.st=gun;
      k.grid(lin(-.09f,PI+.07f,n(36)),{0,.23f,.58f,1},[&](float a,float t){return skin(a,.317f+t*.023f,.795f+.008f*sinf(t*PI));});
      k.m.st=paint;
      auto ridge=[](float v){
        return .011f*(smooth(.084f,.194f,v)*smooth(.418f,.324f,v)+smooth(.522f,.624f,v)*smooth(.904f,.804f,v));
      };
      k.grid(lin(-1.773f,.225f,n(22)),lin(0,1,hi?25:5),[&](float x,float v){
        return vec3{x,.664f+.27f*v,.777f+ridge(v)*smooth(.98f,.842f,fabsf(x+.766f))};
      },15,nullptr,.032f);
      k.in=true;
      k.m.st=rail;
      k.grid({-1.773f,.225f},{.672f,.931f},[](float x,float y){return vec3{x,y,.745f};});
      k.in=false;
      k.m.st=galvanized; k.m.cyl({-1.82f,.928f,.771f},{.238f,.928f,.771f},.022f,.022f,8);
      for(float x:{-1.786f,-.838f,.21f}){
        k.m.st=x< -1.5f?primer:rail; k.m.roundBox({x,.79f,.786f},{.026f,.146f,.020f},.008f);
        k.m.st=gun; k.m.cyl({x-.055f,.67f,.788f},{x+.055f,.67f,.788f},.021f,.021f,8);
        if(hi){
          k.m.st=galvanized;
          for(float y:{.724f,.862f})k.m.cyl({x,y,.805f},{x,y,.816f},.009f,.009f,6);
        }
      }
      k.m.st=signal;
      for(float x:{-1.638f,.016f})k.m.roundBox({x,.67f,.801f},{.062f,.018f,.008f},.005f);
      // The forward hoop stands away from the back glass to keep freight clear.
      k.m.st=gun;
      k.m.cyl({.213f,.733f,.696f},{.183f,1.688f,.676f},.03f,.03f,10);
      k.m.cyl({.183f,1.688f,.676f},{.175f,1.757f,.598f},.031f,.031f,10);
      k.m.cyl({.175f,1.757f,.598f},{.175f,1.757f,0},.031f,.031f,10);
      for(float y:{1.296f,1.473f})k.m.cyl({.192f,y,.684f},{.192f,y,0},.013f,.013f,8);
      k.m.cyl({-.19f,.913f,.742f},{.209f,1.272f,.688f},.018f,.018f,8);
    });
    MB end(&o.part[VP_TRUNK]);
    end.st=paint;
    end.roundBox({-1.795f,.795f,0},{.026f,.143f,.737f},.019f);
    end.st=gun; end.roundBox({-1.827f,.817f,0},{.008f,.041f,.128f},.006f);
    end.st=rail; end.roundBox({-1.84f,.833f,0},{.007f,.009f,.088f},.004f);
    for(float side:{-1.f,1.f}){
      end.st=rail;
      end.cyl({-1.804f,.666f,.46f*side},{-1.804f,.666f,.63f*side},.025f,.025f,8);
      end.st=galvanized;
      end.roundBox({-1.826f,.727f,side*.391f},{.007f,.009f,.294f},.005f);
      end.roundBox({-1.826f,.875f,side*.42f},{.007f,.009f,.266f},.005f);
    }
    o.pivot[VP_TRUNK]={-1.792f,.656f,0};
    MB rear(&o.part[VP_BUMP_R]); rear.st=gun;
    rear.roundBox({-1.789f,.427f,0},{.061f,.101f,.778f},.036f);
    rear.st=rail;rear.roundBox({-1.796f,.334f,0},{.051f,.023f,.744f},.018f);
    o.plate[1]=mTrans({-1.864f,.438f,0})*mQuat(qbasis({0,0,1},{0,1,0}));
    o.plateOn[1]=VP_BUMP_R;
    o.tail={-1.842f,.568f,.574f};
    both(o.body,[&](Pen &k){
      k.m.st=tyre;k.m.roundBox({-1.787f,.552f,.553f},{.054f,.071f,.223f},.023f);
      k.m.st=S(0x9d1c13,M_PLAIN,.19f);k.m.roundBox(o.tail,{.009f,.032f,.106f},.008f);
      k.m.st=signal;k.m.roundBox({-1.842f,.568f,.722f},{.009f,.032f,.039f},.008f);
      k.m.st=alu;k.m.roundBox({-1.842f,.568f,.414f},{.009f,.032f,.043f},.008f);
    });
    for(int light:{LT_TAIL,LT_BRAKE,LT_REV}){
      both(o.lit[light],[&](Pen &k){
        bool rev=light==LT_REV,brake=light==LT_BRAKE;
        k.m.st=S(rev?0xfff0d7:0xff2119,M_GLOW,.15f,brake?.49f:.25f);
        k.m.roundBox({brake?-1.862f:-1.856f,.568f,rev?.414f:.574f},{.004f,brake?.029f:.022f,rev?.032f:.094f},.003f);
      });
    }
    pair(o.lit[LT_IND_L],o.lit[LT_IND_R],[](Pen &k){
      k.m.st=S(0xff9827,M_GLOW,.20f,.31f);
      k.m.roundBox({-1.856f,.568f,.722f},{.004f,.03f,.037f},.003f);
    });
  }

  // A water co-op truck. A loose weather sheet wrinkles around two straps,
  // leaving the aft third of the tray open to take empty return canisters.
  void cargo(){
    Pen k(&o.body); k.hy=.76f;
    const auto at=[&](float a,float u){
      float z=cosf(a), y=sinf(a);
      float x=-.328f+.47f*u;
      float pull=.019f*smooth(.104f,0.f,fabsf(fabsf(u)-.616f));
      float ripple=.011f*sinf(21*u+3*a)+.007f*cosf(15*a-8*u);
      float fade=1.f-.11f*powf(fabsf(u),5);
      return vec3{x,.817f+(.498f+ripple-pull)*fade*y,
          (.662f+ripple-pull)*fade*std::copysign(powf(fabsf(z),.72f),z)};
    };
    k.m.st=S(0x206680,M_CLOTH,.61f);
    k.grid(lin(-.19f,PI+.19f,n(30)),lin(-1,1,n(42)),at);
    for(float side:{-1.f,1.f}){
      k.m.st=S(0x1d5870,M_CLOTH,.63f);
      k.in=side<0;
      k.grid(lin(-.19f,PI+.19f,n(30)),{0,.4f,.99f},[&](float a,float t){
        vec3 p=at(a,side);
        return lerpM(p,vec3{p.x+.035f*side,.716f,0},t);
      });
      k.in=false;
      k.m.st=S(0xd38f4e,M_CLOTH,.67f);
      k.grid(lin(-.11f,PI+.11f,n(33)),{-.031f,.031f},[&](float a,float t){
        return at(a,side*.616f+t)+vec3{0,.012f*sinf(a),.012f*cosf(a)};
      });
    }
    for(float side:{-1.f,1.f}){
      vec3 p{-1.359f,.698f,side*.395f};
      k.m.st=S(side>0?0x68828c:0x9d835d,M_PLAIN,.54f);
      k.turn(p,{0,1,0},{{.171f,0},{.183f,.033f},{.175f,.330f},{.162f,.379f},{.098f,.399f},{.024f,.401f}},hi?22:9);
      k.m.st=tyre;
      k.m.cyl(p+vec3{0,.394f,0},p+vec3{0,.433f,0},.062f,.062f,12);
      if(hi)for(float y:{.086f,.273f}){
        k.m.st=gun;
        k.m.cyl(p+vec3{0,y,0},p+vec3{0,y+.021f,0},.184f,.184f,22,false);
      }
    }
  }

  void tradeTrim(){
    const Finish silver=S(0x9ca8a7,M_METAL,.31f,0,.68f),
       ice=S(0xadffff,M_GLOW,.16f,.31f),ember=S(0xff9a34,M_GLOW,.25f,.16f);
    // Folded front visor and drip gutters match the curve of the cab,
    // with three low marker lights above the windscreen.
    Pen brow(&o.body);
    auto panel=[&](Finish f,float a,float b,float low,float top,float lean){
      brow.m.st=f;
      brow.grid(lin(a,b,a<-.8f?n(32):n(8)),lin(low,top,n(5)),[&](float t,float v){
        return sh.screen(false,t,v)+vec3{lean,.008f,0};
      },15,nullptr,.022f);
    };
    panel(paint,-.991f,.991f,.815f,.993f,.021f);
    panel(gun,-.979f,.979f,.809f,.866f,.031f);
    panel(silver,-.966f,.966f,.873f,.891f,.033f);
    for(float t:{-.72f,0.f,.72f})panel(t==0?ice:ember,t-.117f,t+.117f,.823f,.849f,.043f);
    both(o.body,[&](Pen &k){
      k.m.st=silver;
      k.grid(lin(.021f,.979f,n(18)),{0,.5f,1},[&](float u,float v){
        return sh.G(u,.90f+.027f*v)+vec3{0,.008f,.009f+.012f*sinf(v*PI)};
      });
      // Standing seam on roof, drain to rear gutter.
      k.m.st=paint;k.hy=0;
      for(float z:{.284f,.637f})k.grid(lin(.10f,.92f,n(14)),lin(0,1,n(5)),[&](float x,float t){
        return sh.roof(x,z+.069f*t)+vec3{0,.002f+.018f*sinf(PI*t)*smooth(.1f,.26f,x)*smooth(.92f,.73f,x),0};
      });
    });
    both(o.part[VP_BUMP_F],[&](Pen &k){
      saloonBand(k,false,tyre,.42f,.752f,.255f,.392f,.035f,.035f,.012f,0,15);
      saloonBand(k,false,ice,.468f,.714f,.341f,.357f,.043f,.043f,.013f);
      saloonBand(k,false,silver,.482f,.695f,.282f,.296f,.042f,.042f,.013f);
    });
    pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
      silkMould(k,gun,.533f,1.437f,.64f,.679f,.005f,.006f,.015f);
      silkMould(k,ember,1.294f,1.405f,.651f,.663f,.013f,.003f,.006f);
      silkMould(k,silver,.571f,1.278f,.653f,.658f,.013f,.003f,.002f);
      if(hi){
        for(int i=0;i<4;i++)silkMould(k,gun,1.22f+.043f*i,1.238f+.043f*i,.771f,.854f,.006f,.007f,.007f,-.024f);
      }
    });
    // Dust intake behind the right B-pillar, with rubber boot, clamp bands,
    // replaceable filter cartridge and turned rain cap.
    MB m(&o.body);m.st=tyre;
    m.cyl({.106f,.814f,.62f},{.257f,1.054f,.728f},.069f,.057f,10);
    m.cyl({.257f,1.043f,.728f},{.287f,1.827f,.714f},.055f,.054f,12);
    vec3 base{.287f,1.786f,.714f};
    brow.m.st=gun;
    brow.turn(base,{0,1,0},{{.049f,0},{.071f,.031f},{.071f,.121f},{.082f,.128f},{.071f,.141f},{.001f,.144f}},hi?22:9);
    if(hi){
      m.st=silver;
      for(float y:{1.195f,1.626f})m.cyl({.266f,y,.722f},{.266f,y+.023f,.722f},.071f,.071f,14);
      for(int j=0;j<4;j++)m.cyl(base+vec3{0,.032f+j*.022f,0},base+vec3{0,.042f+j*.022f,0},.073f,.073f,14,false);
      m.st=gun;
      for(float z:{.682f,-.682f}){
        m.cyl({.033f,.288f,z},{.669f,.288f,z},.036f,.036f,10);
        m.cyl({.61f,.296f,z},{.603f,.295f,z*1.14f},.035f,.035f,9);
      }
    }
  }

  void finch(){
    auto &c=sh.d;
    seatF=S(0x414446,M_CLOTH,.78f); inner=S(0x404547,M_PLAIN,.68f);
    if(hi)pane=S(0x345156,M_PANE,.061f,0,.19f);
    setHelm(.394f,.286f); o.helmTilt=.67f; o.helmR=.163f;
    const auto front=line(1.502f,1.523f),back=line(.465f,.469f);
    door(0,back,front,inner,.584f,.865f);
    o.pivot[VP_DOOR_FL]={1.509f,.76f,-.746f}; o.pivot[VP_DOOR_FR]={1.509f,.76f,.746f};
    wing(o.body,.39f,.469f,back,true);
    wing(o.body,1.523f,1.56f,front,false);
    lipAndWell(o.body,false);
    both(o.body,[&](Pen &k){
      k.m.st=gun;
      k.grid(cuts(.36f,s.axF-c.ra,step),{c.y0,c.yb},[&](float x,float y){return sh.side(x,y);});
      // Radiused back of cab under the window.
      k.m.st=paint;
      k.grid(lin(0,sh.L-sh.uOf(.39f),n(20)),{.327f,.7f,1.04f},[&](float t,float y){return B(t,y);});
    });
    glasshouse({{{0,.077f,0},{1,.114f,0},0}},.78f,.828f,trim,trim);
    seats({s.seat},0);cockpit(1.536f,.416f,1.023f,.661f,inner,.454f,false);
    mirrors(1.422f,1.254f,gun,{.049f,.112f,.078f},true);
    fascia(o.body,false,0,sh.uOf(1.56f),c.yF+.004f,
          {{.338f,.813f,.658f,.834f},{0,.306f,.615f,.849f}},paint);
    bumper(false,.195f,c.yF,.336f,.236f,.343f,gun,.024f);
    headlamp(.338f,.813f,.658f,.834f,.063f,{{.429f,.749f,.062f},{.592f,.749f,.069f}},.707f,.813f,gun);
    grille(0,.306f,.615f,.849f,0,6,alu,.052f);
    surround(o.body,false,0,.306f,.615f,.849f,.014f,gun,.006f);
    o.plate[0]=on(0,.421f,.046f);
    both(o.body,[&](Pen &k){
      k.m.st=paint;k.hy=0;
      k.grid(lin(0,1,n(14)),lin(0,1,n(4)),[&](float t,float a){
        float u=t*sh.uOf(c.A[0].x);
        vec2 e=sh.lip(u,sh.over(u));
        return lerpM(vec3{e.x,sh.topY(e.x,e.y),e.y},sh.screen(false,sat(e.y/sh.G(0,0).z),0),a);
      });
      k.m.st=S(0xa6eae9,M_GLOW,.27f,.15f);
      k.grid(lin(.029f,.94f,n(18)),{.869f,.88f},[&](float t,float y){return F(t,y,-.009f);});
      k.m.st=gun;
      k.grid(lin(.029f,.94f,n(18)),{.884f,.893f},[&](float t,float y){return F(t,y,-.008f);});
    });
    tradeTrim();
    workBed();
    cargo();
    if(hi){
      antenna(sh.roof(.85f,.81f),.285f,{-.27f,1,.05f});
      for(int side:{-1,1}){
        Mesh &doorMesh=o.part[side<0?VP_DOOR_FL:VP_DOOR_FR];
        decal(doorMesh,sh.uOf(.947f),.806f,.368f,.135f,CarSigns::van[3],side,.04f,{1,1,1},.009f);
      }
      // Scuffed, repaired cab. The service panel has a different finish
      // from the two doors and the edge rolls are still polished by use.
      auto patina=[&](Mesh &surface,float grime){
        for(Vtx &v:surface.v)if(v.m[0]==M_CARPAINT){
          float worn=grime*(.69f+.24f*sinf(21*v.p.x+12*v.p.y)+.07f*sinf(56*v.p.z))*smooth(1.08f,.374f,v.p.y);
          v.m[1]=MB::b8(.31f+.22f*worn);
          for(int j=0;j<3;j++)v.c[j]=MB::b8(1-worn*(.27f+.048f*j));
        }
      };
      patina(o.body,1.f);patina(o.part[VP_TRUNK],.76f);
      patina(o.part[VP_DOOR_FL],.72f);patina(o.part[VP_DOOR_FR],.43f);
    }
  }
};

