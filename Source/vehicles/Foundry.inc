// Foundry: urban electric, service and long-wheelbase vehicles. Keep add-ons on
// the moving part they're attached to, so broken and opened bodies stay coherent.
struct FoundryCoach : CarBuild {
  using CarBuild::CarBuild;
  #include "FoundryProfiles.inc"
  const Finish gun=S(0x282e33,M_METAL,.323f,0,.62f),cast=S(0x586165,M_METAL,.37f,0,.57f),
    ochre=S(0xd99e3b,M_METAL,.292f,.02f,.39f),mint=S(0x86edf2,M_GLOW,.19f,.15f),
    steel=S(0xabb7bb,M_METAL,.224f,0,.78f),brass=S(0xcb9860,M_METAL,.26f,0,.72f),
    tyre=S(0x191b1e,M_RUBBER,.688f),ink=S(0x10171f,M_METAL,.17f,0,.361f);
  void assemble(){
    if(hi)pane=S(0x25343d,M_PANE,.059f,0,.235f);
    handleF=steel;
    switch(kind){
    case VK_PEBBLE: pebble();break;
    case VK_MICA: mica();break;
    case VK_BASTION: bastion();break;
    case VK_WAYFARER: wayfarer();break;
    case VK_DRAY: dray();break;
    case VK_MANTICORE: manticore();break;
    case VK_BARGE: barge();break;
    case VK_TILLER: tiller();break;
    case VK_CISTERN: cistern();break;
    case VK_REQUIEM: requiem();break;
    case VK_REVUE: revue();break;
    default: return;
    }
    signatures();
    if(hi)wipers();
  }
  void distant(Mesh &mesh){
    if(split(kind)){
      sh.d.axR=s.axR;
      hasLid[1]=false;
      hasLid[0]=kind==VK_DRAY || kind==VK_MANTICORE;
    }
    silhouette(mesh);
    // Keep silhouettes of tall cargo and roof equipment through the last LOD.
    MB outline(&mesh);
    if(kind==VK_WAYFARER){
      outline.st=gun;outline.bbox({-2.013f,1.881f,-.771f},{.491f,2.117f,.771f});
    }else if(kind==VK_MANTICORE){
      outline.st=gun;outline.bbox({-.491f,1.95f,-.867f},{-.291f,2.161f,.867f});
      for(float z:{-.861f,.861f})outline.cyl({-.443f,2.031f,z},{-2.27f,1.394f,z},.068f,.068f,4);
    }else if(kind==VK_BARGE){
      outline.st=gun;outline.bbox({1.14f,1.109f,-.995f},{1.216f,2.041f,.995f});
    }
    if(split(kind)){
      MB m(&mesh);
      const float y=s.wheelR*2+.193f, x=sh.d.plan.back().x;
      if(kind==VK_TILLER)shellVan(mesh,true);
      if(kind==VK_CISTERN)vessel(mesh,true);
      m.st=gun;m.bbox({-s.half.x,.377f,-.5f},{x+.1f,y-.111f,.5f});
      m.st=cast;m.bbox({-s.half.x,y-.163f,-s.half.z},{x,y,s.half.z});
      if(kind==VK_DRAY||kind==VK_MANTICORE){
        m.st=paint;m.bbox({-s.half.x,s.wheelR,-s.half.z},{x,y+.287f,s.half.z});
      }
    }
  }
  void signDoors(float x,float y,float width){
    if(!hi)return;
    for(int lr:{-1,1})decal(o.part[lr<0?VP_DOOR_FL:VP_DOOR_FR],sh.uOf(x),y,width,width*.25f,
        CarSigns::pack[kind-VK_PEBBLE],lr,.023f,{1,1,1},.0095f);
  }
  void flanks(float aft,float fore,float cutR,float cutF,float hy,Finish sill,float lean=.023f){
    const auto &c=sh.d;
    auto front=line(fore-lean,fore),back=line(aft-lean*.55f,aft);
    door(0,back,front,inner,aft+.159f,hy);
    float h=(c.yb+hy)*.5f;
    vec3 p=sh.side(front(h),h,-.045f);
    o.pivot[VP_DOOR_FR]=p;o.pivot[VP_DOOR_FL]={p.x,p.y,-p.z};
    wing(o.body,cutR,aft,back,true);
    wing(o.body,fore,cutF,front,false);
    if(!split(kind)){arches(sill);return;}
    lipAndWell(o.body,false);
    both(o.body,[&](Pen &k){
      k.m.st=sill;
      k.grid(cuts(cutR,s.axF-c.ra,step),{c.y0,c.yb},[&](float x,float y){return sh.side(x,y);});
      k.m.st=paint;
      k.grid(lin(0,sh.L-sh.uOf(cutR),n(23)),{c.y0,c.yb,hy,c.C[0].y-.003f},[&](float t,float y){return B(t,y);});
    });
    rearApron(0,cutR);
  }
  // Roll the rear quarter into the weatherstrip. The central tailgate owns
  // the rest of the rear deck. On a chassis cab there is no moving hatch.
  void rearApron(float from,float cutR){
    both(o.body,[&](Pen &k){
      k.hy=0;k.m.st=paint;
      float limit=sh.L-sh.uOf(cutR);
      k.grid(lin(from,limit,n(24)),lin(0,1,n(5)),[&](float t,float a){
        float u=sh.L-t;
        vec3 p=sh.tub(u,from==0?sh.d.C[0].y-.003f:sh.wTop(u));
        vec3 q=sh.screen(true,sat(p.z/sh.G(1,0).z),0);
        return lerpM(p,q,a);
      });
    });
  }
  // The head and tail of each capsule roll into the stationary quarters.
  void hatch(float width,float cutR,float lo,float hiY,float t1,float amber,float reverse,Finish rim) {
    auto &c=sh.d;
    float t0=width+.04f;
    tailgate(width,c.yR+.009f);
    rearApron(width+.005f,c.C[0].x);
    fascia(o.body,true,width+.005f,sh.L-sh.uOf(cutR),c.yR+.005f,{{t0,t1,lo,hiY}},paint);
    taillamp(t0,t1,lo,reverse,2);
    taillamp(t0,t1,reverse,amber,0);
    taillamp(t0,t1,amber,hiY,1);
    surround(o.body,true,t0,t1,lo,hiY,.011f,rim,.008f);
    // Body-locked separators stand proud of the powered lens and brake mesh.
    // The amber and reversing compartments remain unmasked.
    if(kind==VK_BASTION||kind==VK_REVUE||kind==VK_PEBBLE){
      int blades=kind==VK_PEBBLE?1:kind==VK_BASTION?2:4;
      for(int j=1;j<=blades;j++){
        float y=lerpM(reverse,amber,float(j)/(blades+1));
        hvBand(o.body,HF_TAIL,ink,t0,t1,y-.008f,y+.008f,.014f);
      }
    }else{
      int blades=kind==VK_WAYFARER?2:kind==VK_REQUIEM?1:3;
      for(int j=1;j<=blades;j++){
        float t=lerpM(t0,t1,float(j)/(blades+1));
        hvBand(o.body,HF_TAIL,kind==VK_REQUIEM?brass:gun,t-.009f,t+.009f,reverse,amber,.014f);
      }
    }
    hvBand(o.part[VP_TRUNK],HF_TAIL,ink,0,width-.004f,reverse,amber,.007f);
    hvSignal(o.part[VP_TRUNK],HF_TAIL,LT_TAIL,.031f,width-.017f,amber-.024f,amber-.009f,.015f);
    if(hi)decal(o.part[VP_TRUNK],sh.L,(reverse+amber)*.5f-.009f,std::min(.339f,(amber-reverse-.04f)*4),
                std::min(.08475f,amber-reverse-.04f),CarSigns::pack[kind-VK_PEBBLE],1,.032f,{1,1,1},.015f);
  }
  void noExhaust(float start,float end,float y,float h){
    MB m(&o.guts);const float x=(start+end)*.5f,w=(end-start)*.487f;
    m.st=gun;m.roundBox({x,y-h*.51f,0},{w,h*.5f,.471f},.052f);
    m.st=cast;m.roundBox({x,y,0},{w*.978f,.033f,.389f},.022f);
    if(hi){
      m.st=ink;
      for(int j=-4;j<=4;j++)m.roundBox({x,y+.033f,j*.061f},{w*.7f,.011f,.023f},.009f);
      m.st=S(0xd65c21,M_RUBBER,.55f);
      for(float z:{-.39f,.39f})m.cyl({start,y-.086f,z},{end-.054f,y-.042f,z},.019f,.017f,10);
    }
  }
  // Interpolate the lid between the actual pressed edges in arc length.
  // Swept circular plan corners can turn back in X on the inside radius.
  // Using the arc parameter here avoids a triangular gap by the headlights.
  void bonnet(float cornerX,float baseX,float bow){
    auto edge=[&](float u){return sh.lip(u,sh.over(u));};
    float u=sh.uOf(cornerX),v=sh.uOf(baseX);
    vec2 c=edge(u),b=edge(v);
    auto point=[&](float a,float t){
      float z=fabsf(t);
      vec2 p=edge(u*z),e=edge(lerpM(u,v,a));
      float x=lerpM(p.x,b.x+bow*(1-z*z),a)+z*(e.x-lerpM(c.x,b.x,a));
      float w=lerpM(p.y,b.y*z,a)+z*(e.y-lerpM(c.y,b.y,a));
      return sh.top(x-.0025f*(1-a),std::copysign(w-z*.003f,t));
    };
    Pen k(&o.part[VP_HOOD]);k.hy=0;k.m.st=paint;
    k.grid(lin(0,1,n(24)),lin(-1,1,n(54)),point,hi?15:0);
    if(hi){
      k.in=true;k.m.st=gun;
      k.grid(lin(.029f,.971f,9),lin(-.94f,.94f,18),[&](float a,float t){return point(a,t)-vec3{0,.027f,0};});
    }
    o.pivot[VP_HOOD]={b.x,sh.topY(b.x,0)-.02f,0};
    Pen l(&o.body);l.hy=0;l.m.st=trim;
    l.grid({0,.5f,1},lin(-1,1,n(24)),[&](float a,float t){
      return lerpM(point(1,t),sh.screen(false,t,0),a)-vec3{0,.011f*sinf(a*PI),0};
    });
  }
  void pebble(){
    const auto &c=sh.d;
    seatF=S(0x988772,M_CLOTH,.65f);inner=S(0x364747,M_PLAIN,.48f);setHelm(.431f,.31f);
    bonnet(1.678f,.977f,.122f);
    fascia(o.body,false,0,sh.uOf(1.655f),c.yF+.005f,{{.388f,.885f,.511f,.681f}},paint);
    flanks(-.458f,.777f,-1.653f,1.655f,.798f,gun);
    glasshouse({{{0,.071f,0},{2,-.424f,-.541f},0},{{2,-.5f,-.613f},{1,.176f,0},-1}},.812f,.906f,trim,ink,false);
    hatch(.432f,-1.653f,.576f,.796f,.918f,.755f,.621f,gun);
    seats({s.seat,{-.699f,.548f,0}},.582f);shelf(-1.064f,.937f,.673f);
    cockpit(.889f,-1.1f,.899f,.677f,inner,.234f);
    mirrors(.644f,.971f,ink,{.051f,.048f,.093f});
    underside(.18f,1.57f,-1.568f,.647f);
    noExhaust(1.04f,1.55f,.705f,.269f);
    bumper(false,c.y0,c.yF,.335f,.194f,.269f,paint,.011f);
    bumper(true,c.y0,c.yR,0,0,0,paint);
    for(bool aft:{true,false})bumperStrip(aft,.284f,.041f,.022f,gun);
    plates(.389f,.393f,VP_BUMP_R,.034f,.037f);
    headlamp(.388f,.885f,.511f,.681f,.059f,{{.512f,.592f,.063f},{.672f,.592f,.049f}},.786f,.885f,ink);
    surround(o.body,false,.388f,.885f,.511f,.681f,.012f,ink,.006f);
    hvBand(o.body,HF_NOSE,ink,0,.38f,.577f,.668f,.008f);
    hvSignal(o.body,HF_NOSE,LT_HEAD_L,.078f,.384f,.63f,.648f,.014f,0,0xb6ffff);
    both(o.body,[&](Pen &k){
      coachArch(k,false);coachArch(k,true);
      hvBead(k,HF_NOSE,ink,.493f,.963f,.32f,.411f,.009f,.012f,.026f,.035f);
      if(hi)hvBead(k,HF_NOSE,steel,.525f,.897f,.349f,.366f,.025f,.004f,.007f,.01f);
    });
    pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
      hvBead(k,HF_SIDE,gun,-.419f,.706f,.289f,.376f,.007f,.017f,.037f,.017f);
      hvBead(k,HF_SIDE,steel,-.34f,.661f,.312f,.322f,.027f,.002f,.003f);
    });
    if(!hi)return;
    signDoors(.427f,.817f,.209f);
    // Ceramic fast-charge flap and flush status tick.
    Pen k(&o.body);
    vec3 port=sh.side(-1.203f,.814f,.004f);
    k.m.st=gun;k.turn(port,{0,0,1},{{.089f,-.029f},{.087f,.006f},{.08f,.012f},{.001f,.012f}},32);
    k.m.st=paint;k.turn(port,{0,0,1},{{.076f,.011f},{.073f,.017f},{.001f,.018f}},32);
    k.m.st=mint;k.m.roundBox(port+vec3{-.03f,0,.02f},{.008f,.026f,.002f},.002f);
    antenna(sh.roof(.873f,0),.198f,{-.51f,1,0});
  }
  void signatures(){
    if(!hi)return;
    if(kind==VK_REQUIEM){
      // Narrow polished waterfall grille, central split and a brass crest.
      hvBand(o.body,HF_NOSE,ink,0,.393f,.543f,.766f,.006f);
      both(o.body,[&](Pen &k){
        for(int j=0;j<14;j++){
          float t=.022f+j*.027f;
          hvBead(k,HF_NOSE,brass,t,t+.009f,.549f,.76f,.008f,.012f,.004f);
        }
        hvBead(k,HF_NOSE,steel,0,.016f,.539f,.766f,.011f,.023f,.006f);
      });
      Pen k(&o.body);
      vec3 p=F(0,.676f,-.039f);
      k.m.st=brass;k.turn(p,{1,0,0},{{.046f,-.016f},{.045f,.004f},{.038f,.009f},{.001f,.01f}},24);
      k.m.st=ink;k.turn(p,{1,0,0},{{.036f,.009f},{.031f,.013f},{.001f,.014f}},24);
      k.m.st=brass;k.m.roundBox(p+vec3{.015f,0,0},{.003f,.023f,.008f},.003f);
      // Cased rear lanterns and bright sill strips.
      hvBand(o.body,HF_TAIL,brass,.598f,.617f,.608f,.929f,.015f);
      pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
        hvBead(k,HF_SIDE,brass,-.206f,.952f,.322f,.337f,.009f,.005f,.006f);
      });
    }else if(kind==VK_BASTION){
      // Satin crash beam and recessed ice-blue corporate beacons.
      both(o.body,[&](Pen &k){
        hvBead(k,HF_NOSE,cast,0,.474f,.862f,.91f,.013f,.02f,.009f);
        hvBead(k,HF_NOSE,gun,.546f,1.06f,.714f,.793f,.014f,.02f,.022f);
        for(int j=0;j<3;j++)
          hvBead(k,HF_NOSE,mint,.579f+j*.136f,.687f+j*.136f,.739f,.766f,.038f,.004f,.009f);
      });
    }else if(kind==VK_WAYFARER){
      both(o.body,[&](Pen &k){
        hvBead(k,HF_NOSE,cast,.017f,.408f,.802f,.843f,.011f,.018f,.007f);
        hvBead(k,HF_NOSE,ochre,.522f,.763f,.975f,.993f,.009f,.003f,.006f);
      });
    }else if(kind==VK_DRAY){
      hvSignal(o.body,HF_NOSE,LT_HEAD_L,.044f,.397f,.825f,.844f,.022f);
      hvBand(o.body,HF_NOSE,gun,0,.395f,.738f,.781f,.013f);
      // Creased reinforcing rails on the painted lower doors.
      pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
        hvBead(k,HF_SIDE,gun,-.107f,.886f,.389f,.451f,.008f,.011f,.023f,.041f);
        hvBead(k,HF_SIDE,steel,-.079f,.836f,.42f,.434f,.023f,.002f,.006f,.009f);
      });
    }else if(kind==VK_PEBBLE){
      // Third stop lamp follows the tailgate's upper glazing arc.
      both(o.part[VP_TRUNK],[&](Pen &k){
        k.m.st=hvRed;k.hy=1.168f;
        k.grid(lin(0,.536f,16),{.949f,.976f},[&](float t,float h){
          return sh.screen(true,t,h)-vec3{.012f,0,0};
        });
      });
    }
    if(kind==VK_TILLER||kind==VK_BARGE||kind==VK_CISTERN){
      const bool small=kind==VK_TILLER;
      const float y=small?.917f:kind==VK_BARGE?1.217f:1.393f;
      const float x=small?1.425f:kind==VK_BARGE?2.871f:2.989f;
      pair(o.part[VP_DOOR_FL],o.part[VP_DOOR_FR],[&](Pen &k){
        hvBead(k,HF_SIDE,gun,x-.136f,x+.092f,y-.049f,y+.017f,.008f,.013f,.018f);
        hvBead(k,HF_SIDE,hvAmber,x-.113f,x+.071f,y-.034f,y+.006f,.023f,.003f,.013f);
      });
      // Fixed paired recovery eyes beside the number plate.
      both(o.part[VP_BUMP_F],[&](Pen &k){
        float t=small?.394f:kind==VK_BARGE?.643f:.695f;
        float h=small?.374f:kind==VK_BARGE?.522f:.574f;
        float r=small?.033f:.047f;
        vec3 p=F(t,h,-.058f);
        k.m.st=gun;k.turn(p,{1,0,0},{{r,-.044f},{r,.012f},{r*.713f,.017f},{.001f,.017f}},14);
        k.m.st=steel;k.m.cyl(p+vec3{.019f,-r,0},p+vec3{.019f,r,0},.013f,.013f,8);
      });
    }
    if(kind==VK_CISTERN){
      // Bolted tail access flange and rotary handle.
      Pen k(&o.body);
      vec3 hub{-3.839f,1.896f,.363f};
      k.m.st=cast;k.turn(hub,{-1,0,0},{{.241f,-.134f},{.237f,.071f},{.199f,.089f},{.001f,.091f}},32);
      k.m.st=gun;k.turn(hub,{-1,0,0},{{.166f,.087f},{.163f,.116f},{.001f,.116f}},30);
      for(int j=0;j<10;j++){
        vec3 p=hub+vec3{-.082f,.196f*cosf(.2f*j*PI),.196f*sinf(.2f*j*PI)};
        k.m.st=steel;k.m.cyl(p,p-vec3{.033f,0,0},.016f,.013f,6);
      }
      k.m.st=ochre;
      for(int j=0;j<3;j++){
        vec3 p=hub-vec3{.14f,0,0};
        k.m.cyl(p,p+vec3{0,.146f*cosf(TAU*j/3),.146f*sinf(TAU*j/3)},.019f,.017f,10);
      }
      k.m.cyl(hub,hub-vec3{.158f,0,0},.049f,.041f,16);
      hvBand(o.body,HF_NOSE,cast,0,.671f,.993f,1.049f,.019f);
    }
  }
  #include "FoundryBed.inc"
  #include "FoundryPickup.inc"
  #include "FoundryRoad.inc"
};