// The venue owns one GPU mesh. Only the current room is resident. Cars,
// people, the current timing ribbon and the spinner are live submissions.
struct Floor : RoomArt {
  int leaseId=-1;
  bool pit=false,meet=false,show=false,yard=false,home=false;
  float X=25,Z=19;
  unsigned colour=0,secondary=0;
  static constexpr float cell=6.f;
  static vec3 row(int i){return {(i-2)*cell,0,-10};}
  static vec3 vault(int i){return {(-12.f+6.f*i)+(i>=2?6.f:0.f),0,11.f};}
  static vec3 edge(int i){return {i%2?20.f:-20.f,0,-10.f+6.6f*(i/2)};}
  void sign(vec3 c,float h,const char *label,unsigned colour_,float yaw=0){
    auto old=m.X;m.X=old*mAt(c,yaw);
    lettering(m,label,{},h,emit(colour_,.38f));m.X=old;
  }
  void ring(vec3 p,float r,float q,float y,Finish f,float a=0,float span=TAU){
    int n=std::max(3,int(ceilf(r*span*6)));
    m.st=f;
    auto point=[&](float t,float radius){return p+vec3{0,y,0}+yawDir(a+span*t)*radius;};
    for(int k=0;k<n;k++){
      float g=float(k)/n,b=float(k+1)/n;
      m.quad(point(g,r),point(b,r),point(b,r+q),point(g,r+q));
    }
  }
  // Face an inset sheet towards the aisle. Most of the window lights and
  // pegboard markings are a single pair of triangles in the room mesh.
  void plate(vec3 p,float w,float h,Finish f){
    vec3 x{w,0,0},y{0,h,0};
    m.st=f;m.quad(p-x-y,p+x-y,p+x+y,p-x+y);
  }
  void pane(vec3 p,float width,float height){
    // Three measured setbacks with a gap between the roofs, reservoir
    // lighting and antennae. All silhouettes are outside the player room.
    float half=width*.5f;
    const unsigned warm=show?0xffbe7d:meet?0xff6fa4:0xffbb89;
    const unsigned cold=home?0x87b3dc:0x79d4ec;
    const unsigned sky=meet?0x493654:0x354968;
    box(p+vec3{0,0,-13.f},{width*1.72f,11.f,.08f},emit(sky,.14f));
    Rng city(13459+leaseId*13+rng.i(71));
    for(int band=0;band<3;++band){
      float z=band==0?-11.6f:band==1?-7.7f:-3.86f;
      float left=-half-(3-band)*7.5f;
      int count=band==0?30:band==1?21:15;
      for(int i=0;i<count;++i){
        float w=city.r(.64f,1.72f),h=city.r(2.5f,8.8f)-band*1.13f;
        vec3 base=p+vec3{left+w,-3.15f,z+city.r(-.42f,.42f)};
        left+=2*w+city.r(.16f,.67f);
        auto shell=band==0?emit(0x263552,.083f):band==1?emit(0x17263f,.056f):alloy(0x111e30,.48f);
        box(base+vec3{0,h*.5f,-.41f},{w,h*.5f,.41f},shell);
        box(base+vec3{0,h+.075f,-.4f},{w*.62f,.094f,.34f},shell);
        unsigned accentLamp=city.i(3)?cold:warm;
        if(!city.i(4)){
          float tower=city.r(.38f,1.31f);
          rod(base+vec3{.25f,h,-.14f},base+vec3{.25f,h+tower,-.14f},.018f,dark,5);
          plate(base+vec3{.25f,h+tower,-.112f},.029f,.034f,emit(0xff5151,.58f));
        }
        if(!city.i(3)){
          float y=h*.7f;
          plate(base+vec3{-.82f*w,y,.024f},.054f,.26f*h,emit(i%3?colour:warm,.29f));
          plate(base+vec3{0,h-.08f,.021f},w,.037f,emit(accentLamp,.34f));
        }
        int columns=band==0?4:6;
        for(float floor=.3f;floor<h-.12f;floor+=band==0?.48f:.54f){
          if(!city.i(4))continue;
          for(int k=0;k<columns;k++){
            if(city.i(9)<4)continue;
            float x=w*(2*(k+.5f)/columns-1);
            plate(base+vec3{x,floor,.013f},w*.68f/columns,city.i(4)?.097f:.042f,
                emit(city.i(7)?accentLamp:0xffe6be,city.r(.065f,.29f)));
          }
        }
        if(band==2){
          box(base+vec3{0,h*.36f,.044f},{w+.035f,.055f,.087f},inkMetal);
          if(h>2.7f&&!(i%3)){
            box(base+vec3{.26f,h-.5f,.09f},{.65f,.23f,.063f},inkMetal);
            sign(base+vec3{.26f,h-.5f,.166f},.194f,i%2?"NOVA":"PORT",accentLamp);
          }
        }
      }
    }
    // A close elevated line and bundled service lines establish scale.
    box(p+vec3{0,-1.7f,-2.14f},{width,.13f,.29f},dark);
    for(int i=-7;i<=7;i++){
      box(p+vec3{i*3.79f,-2.45f,-2.17f},{.12f,.68f,.18f},steel);
      plate(p+vec3{i*3.79f,-1.67f,-1.83f},.13f,.042f,emit(warm,.47f));
    }
    for(float side:{-1.f,1.f}){
      box(p+vec3{side*half,0,-.37f},{.21f,height*.5f,.49f},dark);
      box(p+vec3{0,side*(height*.5f),-.44f},{half,.12f,.58f},black);
      box(p+vec3{0,side*(height*.5f-.125f),.087f},{half,.031f,.076f},steel);
    }
    for(int i=-4;i<=4;i++){
      float x=width*i*.107f;
      box(p+vec3{x,0,-.013f},{.068f,.5f*height,.089f},black);
      box(p+vec3{x,0,.076f},{.024f,.5f*height,.016f},steel);
      for(float y:{-1.89f,1.17f}){
        box(p+vec3{x,y,.099f},{.092f,.131f,.03f},dark);
        for(float u:{-.072f,.072f})
          rod(p+vec3{x,y+u,.13f},p+vec3{x,y+u,.149f},.026f,chrome,6);
      }
    }
    for(float y:{-1.94f,1.15f,1.61f}){
      box(p+vec3{0,y,-.066f},{half,.052f,.082f},black);
      box(p+vec3{0,y+.045f,.017f},{half,.012f,.02f},steel);
    }
    for(int i=-4;i<4;i++){
      float x=width*(i+.5f)*.107f;
      for(int j=0;j<4;++j)
        box(p+vec3{x,1.75f+j*.14f,-.12f},{width*.053f,.023f,.12f},dark);
      for(int j=0;j<3;++j)plate(p+vec3{x-1.46f+.22f*j,-1.66f,.02f},.048f,.028f,emit(cold,.24f));
    }
  }
  const Finish steel=alloy(0x677786),ceramic=S(0xbed0d2,M_PAINT,.35f),inkMetal=alloy(0x101626);
  void architecture(){
    Finish wall=S(yard?0x725947:show?0x403635:0x536273,M_CONCRETE,.68f,0,.4f);
    Finish slab=S(show?0x756962:home?0x404d59:yard?0x4f4343:0x354752,show?M_TERRAZZO:M_CONCRETE,show?.18f:.34f,0,.41f);
    box({0,-.15f,0},{X+.45f,.15f,Z+.45f},slab);
    box({0,8.29f,0},{X+.45f,.22f,Z+.45f},wall);
    for(float x=-21.f;x<24;x+=6)box({x,.001f,0},{.011f,.001f,Z},black);
    for(float z=-15;z<19;z+=6)box({0,.001f,z},{X,.001f,.011f},black);
    for(float side:{-1.f,1.f}){
      box({0,4.f,Z*side+side*.21f},{X+.39f,4.1f,.21f},wall);
      auto old=m.X;m.X=old*mAt({side*X,0,0},side*PI*.5f);
      box({0,.96f,-.21f},{Z,.96f,.21f},wall);
      box({0,7.36f,-.21f},{Z,1.f,.21f},wall);
      if(!yard)pane({0,4.19f,0},2*Z,4.68f);
      else {
        box({0,4.11f,-.11f},{Z,2.38f,.135f},S(0x4c3b39,M_CORRUGATE,.66f));
        for(int i=-8;i<=8;i++)box({2.f*i,4.11f,.07f},{.051f,2.4f,.07f},dark);
      }
      m.X=old;
      for(float y:{.23f,1.61f,6.53f}){
        box({side*(X-.18f),y,0},{.084f,.087f,Z},black);
        box({side*(X-.10f),y+.08f,0},{.013f,.02f,Z},emit(colour,.18f));
      }
      for(int i=-3;i<=3;i++){
        float z=i*5.36f;
        box({side*(X-.19f),3.89f,z},{.35f,3.89f,.32f},wall);
        box({side*(X-.57f),3.33f,z},{.044f,1.97f,.073f},emit(colour,.26f));
        box({side*(X-.31f),.62f,z},{.32f,.62f,.34f},dark);
        for(int j=0;j<3;j++)
          box({side*(X-.325f),.22f+.24f*j,z},{.327f,.067f,.351f},j==1?steel:emit(secondary,.13f));
      }
      for(int i=-3;i<=3;i++)if(i){
        float x=6.f*i;
        box({x,3.8f,side*(Z-.15f)},{.36f,3.8f,.24f},wall);
        box({x,2.39f,side*(Z-.415f)},{.091f,1.67f,.037f},emit(secondary,.29f));
      }
      for(int w=0;w<3;w++){
        float x=(X-1.42f-.38f*w)*side;
        rod({x,7.32f,-Z},{x,7.32f,Z},w==0?.13f:.098f,w==2?alloy(0xa43925):steel);
      }
    }
    for(int i=-3;i<=3;i++){
      float z=5.36f*i;
      box({0,7.81f,z},{X,.25f,.2f},wall);
      for(float y:{7.31f,7.61f})box({0,y,z},{X,.066f,.32f},dark);
      for(float x:{-19.f,-11.f,0.f,11.f,19.f}){
        if(!i&&fabsf(x)<8)continue;
        float len=x==0?4.65f:2.41f;
        box({x,7.13f,z},{len,.105f,.292f},inkMetal);
        for(float t:{-1.f,1.f})
          box({x,7.02f,z+.148f*t},{len-.11f,.026f,.066f},emit((i+x>0||show)?0xffecc8:0xc9faff,.53f));
        if(i%2==0)light({x,6.91f,z},show?0xffdda8:0xc0eaff,8.9f,11.3f,{len*.91f,0,0},.17f);
      }
      for(float s:{-1.f,1.f}){
        rod({s*24.3f,4.83f,z},{s*21.22f,7.48f,z},.119f,steel);
        rod({s*24.3f,4.56f,z},{s*21.22f,7.21f,z},.053f,alloy(colour));
      }
    }
    // A repeatable walk-in aisle clear of both displays and the exit doors.
    for(float side:{-1.f,1.f}){
      box({side*1.83f,.006f,12.37f},{.079f,.006f,6.34f},ceramic);
      for(int i=0;i<16;i++)
        box({side*1.61f,.008f,6.32f+i*.813f},{.044f,.005f,.238f},emit(i%4?colour:secondary,.22f));
    }
    auto old=m.X;m.X=old*mTrans({0,0,Z-14});
    exitDoor();m.X=old;
    // The inherited exit lamp uses a local coordinate; shift it with the wall.
    lamps.back().p.z+=Z-14;
    m.X=old*mAt({0,0,Z-.21f},PI);
    box({0,4.44f,0},{2.5f,.42f,.17f},black);
    sign({0,4.44f,.19f},.41f,"STREET",0x6ceed1);
    m.X=old;
    for(float s:{-1.f,1.f})for(int i=0;i<4;i++){
      float x=(s<0?-1:1)*(2.3f+i*5.85f);
      box({x,2.19f,Z-.046f},{1.57f,2.19f,.065f},dark);
      for(float jamb:{-1.f,1.f}){
        vec3 frame{x+1.529f*jamb,2.117f,Z-.175f};
        box(frame,{.057f,2.118f,.082f},steel);
        for(int r=0;r<4;r++)
          box(frame+vec3{0,-1.82f+.39f*r,-.089f},{.059f,.077f,.011f},r%2?black:alloy(0xff9f36));
      }
      vec3 head{x,3.147f,Z-.224f};
      box(head,{1.06f,.283f,.06f},black,.032f);
      sign(head-vec3{0,0,.068f},.218f,fmt("BAY 0%d",1+i+(s>0?4:0)).c_str(),colour,PI);
      for(int j=0;j<16;j++)box({x,.13f+j*.269f,Z-.13f},{1.43f,.12f,.042f},
          S(i%2?0x243849:0x393844,M_STEEL,.54f,0,.62f));
    }
  }
  void liftDeck(){
    // Flush platform and nested survey rings. A low floor avoids clipping
    // the front lip when previewing the most aggressive stance.
    round({0,.028f,0},.024f,4.3f,inkMetal,96);
    ring({},4.22f,.066f,.054f,steel);
    ring({},3.965f,.041f,.055f,emit(colour,.32f));
    for(int i=0;i<48;i++){
      float a=i*TAU/48;
      ring({},4.052f,.12f,.057f,i%6?steel:emit(secondary),a,.043f);
      if(!(i%6))ring({},4.53f,.09f,.009f,ceramic,a-.09f,.18f);
    }
    vec3 hub{0,5.75f,0};
    for(int i=0;i<8;i++){
      auto d=yawDir(i*TAU/8);
      rod(hub+d*4.12f,hub+d*4.12f+vec3{0,2.12f,0},.031f,black);
    }
    arc(hub,{4.12f,0,0},{0,0,4.12f},.124f,inkMetal,TAU,92);
    arc(hub-vec3{0,.115f,0},{4.12f,0,0},{0,0,4.12f},.045f,emit(0xf6fff2,.61f),TAU,92);
    arc(hub,{4.32f,0,0},{0,0,4.32f},.032f,emit(colour,.34f),TAU,92);
    light({0,4.9f,-2.14f},0xc5eaff,8,7.5f,{1.9f,0,0});
    light({0,4.9f,2.14f},0xffedcd,7,7.3f,{1.9f,0,0});
    for(float s:{-1.f,1.f})light({s*4.25f,1.05f,0},s<0?colour:secondary,2.1f,5.1f,{0,0,1.6f},.12f);
  }
  // Bridge truss and a wall of backlit race placards behind the five cars.
  void turbine(vec3 p,float r,unsigned c){
    // Recessed extraction rotor. A rolled chrome lip, stepped casing
    // and swept blades catch the light without a second dynamic mesh.
    vec3 out{0,0,1};
    rod(p-out*.032f,p+out*.019f,r,steel,28);
    rod(p+out*.019f,p+out*.027f,r*.93f,black,28);
    auto polar=[&](float a,float length,float z){
      return p+vec3{r*length*cosf(a),r*length*sinf(a),z};
    };
    for(int k=0;k<9;k++){
      float a=k*TAU/9;
      m.st=alloy(0x465b68,.34f);
      m.quad(polar(a,.21f,.041f),polar(a+.17f,.878f,.037f),
             polar(a+.54f,.821f,.092f),polar(a+.45f,.195f,.068f));
    }
    for(int i=0;i<4;i++){
      float a=i*PI*.5f+.73f;
      rod(polar(a,.17f,.102f),polar(a,.947f,.102f),.021f,inkMetal,5);
    }
    rod(p+out*.036f,p+out*.121f,r*.213f,steel,12);
    rod(p+out*.121f,p+out*.128f,r*.134f,black,12);
    rod(p+out*.128f,p+out*.131f,r*.056f,emit(c,.21f),8);
  }
  void backdrop(vec3 p,int index,unsigned c){
    p.z=-18.817f;
    box(p+vec3{0,1.176f,0},{2.427f,.942f,.072f},inkMetal);
    box(p+vec3{0,1.104f,.081f},{2.335f,.812f,.02f},dark);
    for(float side:{-1.f,1.f}){
      vec3 t=p+vec3{side*1.578f,1.13f,.106f};
      if(show||meet){
        for(int i=0;i<6;i++)box(t+vec3{0,.495f-.186f*i,.04f},{.607f,.032f,.037f},black);
      }else turbine(t,.622f,c);
      vec3 strip=p+vec3{side*2.351f,1.108f,.117f};
      box(strip,{.044f,.82f,.022f},black);
      for(int j=0;j<4;j++)box(strip+vec3{0,.652f-.411f*j,.03f},{.012f,.114f,.009f},steel);
    }
    vec3 badge=p+vec3{0,1.21f,.115f};
    box(badge,{.763f,.556f,.03f},black);
    sign(badge+vec3{0,.12f,.044f},.39f,fmt("0%d",index+1).c_str(),c);
    for(int j=0;j<9;j++)
      plate(badge+vec3{.125f*(j-4),-.31f,.038f},.048f,.024f,j<3?emit(c,.26f):dark);
    box(p+vec3{0,2.053f,.106f},{2.435f,.054f,.081f},steel);
    box(p+vec3{0,1.987f,.154f},{2.219f,.011f,.023f},emit(c,.26f));
    // Integrated into the existing back wall rather than the walk lanes.
    light(p+vec3{0,1.824f,1.02f},c,1.52f,4.52f,{1.71f,0,0},.072f);
  }
  void wallBoard(){
    const char* names[]={"THE UNDERLINE","LOWMARKET","CROWN MOTOR","CUT / SALVAGE","KILN / WORKS","LANTERN","HIGH LINE"};
    box({0,4.7f,-18.54f},{15.9f,2.52f,.28f},inkMetal);
    sign({0,5.75f,-18.19f},1.66f,names[leaseId],show?0xffdda2:0xebfdff);
    for(float s:{-1.f,1.f}){
      box({s*10.6f,3.98f,-18.15f},{4.57f,.033f,.039f},emit(secondary));
      box({s*10.6f,3.76f,-18.15f},{4.57f,.013f,.034f},emit(colour));
      for(int k=0;k<4;k++){
        vec3 a{(11.5f+.827f*k)*s,4.73f,-18.12f};
        rod(a,a+vec3{-.67f*s,1.98f,0},.178f,k==0?emit(colour):alloy(secondary));
      }
      light({s*8.15f,4.75f,-15.86f},colour,5.3f,9.1f,{4.2f,0,0});
    }
    sign({0,3.74f,-18.09f},.63f,yard?"NO QUESTIONS":home?"PERSONAL CARS":show?"HALCYON 2087":"HONOUR THE SLIP",colour);
    for(int j=0;j<5;j++){
      vec3 p=row(j);
      const auto accent=pit?UL::colors[j]:j%2?colour:secondary;
      backdrop(p,j,accent);
      for(float s:{-1.f,1.f}){
        box(p+vec3{s*2.35f,.008f,0},{.042f,.006f,3.96f},ceramic);
        box(p+vec3{s*2.22f,.01f,0},{.025f,.007f,3.92f},emit(accent,.24f));
        box(p+vec3{s*2.46f,1.6f,-6.27f},{.097f,1.6f,.145f},dark);
        box(p+vec3{s*2.46f,1.63f,-6.10f},{.046f,1.32f,.048f},emit(accent,.44f));
      }
      // Painted guide marks at each apron, set back from the guest row.
      for(float side:{-1.f,1.f}){
        vec3 align=p+vec3{1.96f*side,.011f,3.83f};
        for(int k=0;k<4;k++)
          box(align+vec3{-.112f*side*k,0,0},{.028f,.004f,.123f},k==0?emit(accent,.24f):ceramic);
      }
      if(pit||meet||show){
        box(p+vec3{0,3.73f,-2.62f},{2.24f,.387f,.117f},inkMetal,.054f);
        const char* cards[]={"01  WICK","02  MOLE","03  STATIC","04  HALO","05  IDLE"};
        sign(p+vec3{0,3.73f,-2.455f},.377f,pit?cards[j]:fmt("GRID 0%d",j+1).c_str(),accent);
        for(float s:{-1.f,1.f})rod(p+vec3{s*1.86f,4,-2.62f},p+vec3{s*1.86f,7.88f,-2.62f},.028f,black);
      }
      light(p+vec3{1.78f,2.72f,-1.7f},accent,3.32f,6.45f,{0,0,.91f});
      light(p+vec3{-1.59f,3.44f,3.8f},0xffeddb,5.93f,6.67f,{1.9f,0,0},.085f);
    }
    for(int j=0;j<4;j++){
      vec3 p=vault(j);
      for(float s:{-1.f,1.f}){
        box(p+vec3{2.33f*s,.008f,.13f},{.057f,.006f,5.93f},ceramic);
        box(p+vec3{2.28f*s,.01f,-4.88f},{.116f,.006f,.77f},emit(colour,.24f));
      }
      const char* label=yard?"PARTS":show?"SELECT":meet?"CLUB":"VAULT";
      std::string text=fmt("%s 0%d",label,j+1+(pit?4:0));
      sign(p+vec3{0,4.37f,7.42f},.45f,text.c_str(),colour,PI);
      light(p+vec3{0,4.21f,-3.6f},show?0xffcd93:0xb6ebff,6.77f,8.35f,{1.92f,0,0});
    }
    // A rough concrete service gallery above the shutter row. The line
    // of numbered storage doors is also a landmark when leaving a booth.
    box({0,4.9f,17.42f},{24.91f,.17f,1.46f},wallCoat());
    for(float y:{5.36f,6.19f})rod({-24,y,16},{24,y,16},.056f,alloy(colour));
    for(int i=-11;i<=11;i++)rod({2.1f*i,4.97f,16},{2.1f*i,6.22f,16},.04f,steel);
  }
  Finish wallCoat(){return S(0x515565,M_CONCRETE,.59f,0,.57f);}
  void tyre(vec3 center,int count){
    for(int i=0;i<count;i++){
      vec3 p=center+vec3{.026f*(i%2),.129f+i*.239f,0};
      round(p,.121f,.354f,S(0x191922,M_RUBBER,.64f));
      for(float u:{-.068f,.052f})round(p+vec3{0,u,0},.009f,.359f,black);
      if(i+1==count){
        round(p+vec3{0,.118f,0},.012f,.254f,steel);
        round(p+vec3{0,.128f,0},.009f,.218f,black);
        for(int k=0;k<6;k++){
          vec3 a=p+vec3{0,.148f,0};
          rod(a+yawDir(k*PI/3)*.07f,a+yawDir(k*PI/3+.18f)*.225f,.022f,steel,7);
        }
        round(p+vec3{0,.144f,0},.026f,.078f,dark);
      }
    }
  }
  void stack(vec3 p){
    for(int i=0;i<2;++i){
      vec3 a=p+vec3{0,.499f+.993f*i,0};
      box(a,{.47f,.49f,.455f},black,.046f);
      rod(a+vec3{0,0,.44f},a+vec3{0,0,.5f},.382f,dark,28);
      rod(a+vec3{0,0,.501f},a+vec3{0,0,.507f},.338f,alloy(0x444854),28);
      rod(a+vec3{0,0,.504f},a+vec3{0,0,.512f},.31f,black,28);
      oval(a+vec3{0,0,.513f},{.16f,.16f,.055f},inkMetal,14);
      box(a+vec3{.326f,.403f,.46f},{.073f,.018f,.012f},emit(colour));
    }
  }
  void booth(float x,float z,const char *label,unsigned c,bool dj,bool workshop){
    vec3 at{x,0,z};
    box(at+vec3{0,.52f,0},{1.78f,.507f,.48f},black,.077f);
    box(at+vec3{0,1.05f,0},{1.876f,.067f,.568f},steel,.041f);
    box(at+vec3{0,.91f,.498f},{1.734f,.016f,.038f},emit(c));
    sign(at+vec3{0,.571f,.492f},.273f,label,c);
    for(int j=0;j<9;j++)
      box(at+vec3{-.84f+j*.212f,.172f,.489f},{.077f,.013f,.018f},j%3?steel:emit(c));
    for(float s:{-1.f,1.f}){
      rod(at+vec3{s*1.68f,.03f,-.41f},at+vec3{s*1.68f,3.24f,-.41f},.045f,steel);
      rod(at+vec3{s*1.68f,2.36f,-.41f},at+vec3{s*1.68f,2.7f,-.41f},.054f,emit(c));
      if(dj)stack(at+vec3{s*2.36f,0,-.04f});
      if(workshop)tyre(at+vec3{s*2.373f,0,.06f},s<0?4:3);
    }
    box(at+vec3{0,3.03f,-.39f},{2.1f,.368f,.092f},dark,.049f);
    sign(at+vec3{0,3.03f,-.256f},.386f,label,c);
    sign(at+vec3{0,3.03f,-.518f},.386f,label,c,PI);
    if(workshop){
      box(at+vec3{-1.119f,1.128f,.067f},{.416f,.009f,.319f},S(0x161b23,M_RUBBER,.53f));
      wrenchGun(at+vec3{-1.12f,1.147f,.09f},alloy(c));
      vise(at+vec3{1.064f,1.117f,.073f},alloy(0x266580));
    }
    if(dj)for(float s:{-1.f,1.f}){
      vec3 a=at+vec3{s*1.18f,1.148f,0};
      round(a,.042f,.345f,black,36);round(a+vec3{0,.044f,0},.006f,.226f,steel,24);
      round(a+vec3{0,.053f,0},.006f,.091f,emit(c));
      rod(a+vec3{s*.33f,.068f,.28f},a+vec3{s*.17f,.065f,0},.013f,chrome);
    }
    // A real angled terminal with a metal neck and a louvered rear case.
    vec3 a=at+vec3{0,1.45f,.13f};
    rod(a-vec3{0,.33f,0},a,.053f,steel);
    box(a,{.465f,.273f,.074f},black,.039f);
    box(a+vec3{0,0,.08f},{.436f,.244f,.014f},S(0x0f2136,M_CARPAINT,.24f));
    sign(a+vec3{0,.126f,.098f},.061f,label,0xe3fbff);
    for(int j=0;j<5;j++){
      float k=.39f-.055f*j;
      box(a+vec3{k-.396f,.043f-.043f*j,.103f},{k,.007f,.003f},emit(j%2?c:0x98b7cf));
    }
    light(at+vec3{0,2.5f,.78f},c,3.45f,5.69f,{1.05f,0,0},.34f);
  }
  // The tool silhouettes have visible negative space even from the
  // opposite pit bay. Mount them on real clips, with grips below the heads.
  void spanner(vec3 a,float scale){
    vec3 u{0,scale,0},x{scale,0,0},z{0,0,scale};
    vec3 tail=a-u*.49f;
    box(a-u*.264f,{.021f*scale,.204f*scale,.011f},chrome,.007f);
    plate(a-u*.266f+z*.014f,.007f*scale,.143f*scale,steel);
    for(float side:{-1.f,1.f}){
      vec3 elbow=a+x*(side*.065f);
      rod(a-u*.063f,elbow,.025f*scale,chrome,6);
      rod(elbow,elbow+u*.077f+x*.019f,.019f*scale,chrome,6);
    }
    arc(tail,x*.047f,u*.047f,.017f*scale,chrome,TAU,10);
    rod(a-u*.012f-z*.093f,a-u*.012f+z*.01f,.018f,brass,7);
  }
  void crimper(vec3 a,Finish grip,int style){
    vec3 z{0,0,.011f};
    for(float side:{-1.f,1.f}){
      vec3 k{side,0,0};
      vec3 joint=a+k*.066f-vec3{0,.126f,0},end=a+k*.073f-vec3{0,.31f,0};
      rod(a,joint,.028f,steel,7);rod(joint,end,.037f,grip,8);
      rod(a,a-k*.043f+vec3{0,.074f,0},.025f,chrome,6);
      m.st=steel;
      m.cyl(a-k*.043f+vec3{0,.07f,0},a-k*.013f+vec3{0,style?.21f:.136f,0},.026f,.009f,7);
      rod(a+k*.051f-z*8,a+k*.051f+z*2,.011f,brass,6);
    }
    rod(a-z*3,a+z*4,.051f,steel,12);
    rod(a+z*4,a+z*5,.021f,chrome,6);
  }
  void wrenchGun(vec3 a,Finish coat){
    // Brushless impact gun with quick release, rubber boot and pack.
    box(a+vec3{0,.047f,0},{.137f,.044f,.079f},inkMetal,.019f);
    box(a+vec3{0,.108f,0},{.119f,.024f,.07f},coat,.012f);
    rod(a+vec3{0,.121f,0},a+vec3{-.04f,.324f,0},.055f,black,10);
    for(int i=0;i<4;i++)rod(a+vec3{-.01f-.006f*i,.155f+.033f*i,0},
                            a+vec3{-.012f-.006f*i,.16f+.033f*i,0},.058f,dark,10);
    box(a+vec3{.026f,.271f,0},{.036f,.032f,.037f},coat,.009f);
    auto axial=[&](float x,float dx,float r,Finish f){
      rod(a+vec3{x,.366f,0},a+vec3{x+dx,.366f,0},r,f,14);
    };
    axial(-.186f,.043f,.088f,black);axial(-.149f,.167f,.098f,coat);
    axial(.018f,.06f,.087f,steel);axial(.078f,.043f,.066f,black);
    axial(.121f,.084f,.032f,chrome);
    for(int i=0;i<4;i++)box(a+vec3{-.129f+i*.02f,.371f,.095f},{.005f,.031f,.005f},black);
    plate(a+vec3{.049f,.052f,.08f},.036f,.008f,emit(0x84f1cd));
  }
  void vise(vec3 o,Finish coat){
    round(o+vec3{0,.04f,0},.038f,.226f,inkMetal);
    round(o+vec3{0,.099f,0},.036f,.195f,coat);
    box(o+vec3{0,.209f,0},{.175f,.094f,.184f},coat,.027f);
    box(o+vec3{.059f,.232f,0},{.287f,.052f,.092f},steel);
    for(float x:{-.12f,.224f}){
      box(o+vec3{x,.317f,0},{.081f,.088f,.182f},coat,.022f);
      box(o+vec3{x,.418f,0},{.075f,.024f,.191f},chrome,.008f);
      for(float z:{-.18f,.18f})round(o+vec3{x,.033f,z},.03f,.024f,steel,6);
    }
    rod(o+vec3{.303f,.221f,0},o+vec3{.426f,.221f,0},.043f,steel);
    vec3 a=o+vec3{.401f,.22f,0},v{0,.154f,.137f};
    rod(a-v,a+v,.014f,chrome,7);
    for(float s:{-1.f,1.f})rod(a+v*s*.96f,a+v*s*1.1f,.027f,steel,8);
  }
  void hose(vec3 c,Finish shade){
    vec3 z{0,0,1};
    rod(c-z*.07f,c+z*.026f,.306f,black,24);
    for(int i=0;i<3;i++){
      float r=.172f+.037f*i;
      arc(c+z*.047f,{r,0,0},{0,r,0},.019f,shade,TAU,18);
    }
    rod(c+z*.027f,c+z*.073f,.128f,inkMetal,14);
    rod(c+z*.07f,c+z*.094f,.056f,brass,10);
    vec3 p=c+vec3{.247f,0,.048f},q=p-vec3{0,.417f,0};
    rod(p,q,.017f,shade,7);
    rod(q,q-vec3{0,.088f,0},.026f,brass,8);
    rod(q-vec3{0,.088f,0},q+vec3{-.106f,-.161f,0},.019f,chrome,8);
  }
  void gauge(vec3 p,float r,float needle){
    vec3 z{0,0,1};
    rod(p-z*.049f,p+z*.023f,r,steel,18);
    rod(p+z*.023f,p+z*.028f,r*.849f,inkMetal,18);
    vec3 u=p+z*.035f;
    for(int i=0;i<9;i++){
      float a=3.76f-i*.54f;
      vec3 d{r*cosf(a),r*sinf(a),0};
      rod(u+d*.63f,u+d*.774f,.004f,i>6?emit(0xff544d):ceramic,5);
    }
    rod(u,u+vec3{cosf(needle),sinf(needle),0}*(r*.69f),.006f,emit(0xf39e53),5);
    rod(p+z*.03f,p+z*.052f,.012f,chrome,8);
  }
  void logScreen(vec3 p,unsigned tone,int mode){
    box(p,{.583f,.342f,.054f},inkMetal,.032f);
    plate(p+vec3{0,0,.056f},.544f,.301f,emit(0x103246,.082f));
    sign(p+vec3{0,.216f,.066f},.064f,mode?"BOOST / BAR":"POWER / KW",tone);
    for(int j=0;j<5;j++)plate(p+vec3{0,.122f-.073f*j,.061f},.469f,.003f,steel);
    for(int k=0;k<2;k++){
      auto chart=[&](float t){
        float v=k?.061f-.157f*(t-.46f)*(t-.46f):-.148f+.233f*smooth(0.f,.85f,t);
        return p+vec3{t*.93f-.465f,v+.027f*sinf(t*11+mode+2*k),.071f+.005f*k};
      };
      for(int j=0;j<15;j++)rod(chart(j/15.f),chart((j+1)/15.f),.007f,emit(k?0xffab5b:tone),5);
    }
    for(int j=0;j<7;j++)plate(p+vec3{-.392f+j*.124f,-.244f,.067f},.048f,.014f,emit(j>4?0xfda753:tone,.24f));
  }
  void benches(){
    for(float side:{-1.f,1.f}){
      vec3 o{side*20,0,-16.3f};
      const unsigned paint=side<0?0xb8372d:0x27738b;
      Finish enamel=S(paint,M_CARPAINT,.29f,0,.49f);
      unsigned lamp=side<0?0xffdca7:0xbdebff;
      for(int j=0;j<4;j++){
        float x=-2.56f+j*1.71f;
        box(o+vec3{x,.102f,0},{.779f,.086f,.49f},black);
        box(o+vec3{x,.685f,0},{.84f,.49f,.57f},j==2?steel:enamel,.039f);
        if(j!=2){
          for(int k=0;k<4;k++){
            float z=(k==2&&j==0)?.833f:.593f;
            vec3 t=o+vec3{x,.34f+.217f*k,z};
            box(t-vec3{0,0,.134f},{.751f,.098f,.145f},dark);
            box(t+vec3{0,.064f,.028f},{.709f,.014f,.023f},steel);
            plate(t+vec3{-.55f,-.013f,.014f},.116f,.023f,ceramic);
            plate(t+vec3{-.54f,-.014f,.017f},.072f,.009f,black);
            if(z>.8f)for(int a=0;a<8;++a)
              box(t+vec3{.548f-.149f*a,.099f,-.15f},{.038f,.009f,.081f},a%2?steel:brass);
          }
        }else{
          for(int k=0;k<2;k++){
            vec3 t=o+vec3{x+(k?-.391f:.391f),.677f,.592f};
            box(t,{.369f,.427f,.029f},black,.016f);
            for(int n=0;n<6;n++)box(t+vec3{0,.34f-n*.044f,.042f},{.249f,.007f,.012f},steel);
            box(t+vec3{k?.283f:-.283f,-.141f,.067f},{.018f,.145f,.029f},chrome);
          }
        }
      }
      box(o+vec3{0,1.22f,0},{3.59f,.048f,.598f},steel);
      box(o+vec3{0,1.258f,.593f},{3.58f,.012f,.02f},chrome);
      box(o+vec3{0,2.184f,-.541f},{3.59f,.921f,.074f},black);
      for(int j=0;j<4;j++){
        vec3 panel=o+vec3{-2.601f+1.732f*j,2.214f,-.451f};
        box(panel,{.846f,.81f,.016f},S(j%2?0x293f4c:0x33404d,M_STEEL,.47f));
        for(int x=0;x<11;x++)for(int y=0;y<8;y++)
          plate(panel+vec3{x*.145f-.725f,.546f-.15f*y,.017f},.013f,.011f,black);
        box(panel+vec3{0,.69f,.063f},{.795f,.038f,.045f},inkMetal);
        plate(panel+vec3{-.67f,.69f,.11f},.052f,.012f,emit(j==1?secondary:colour));
      }
      box(o+vec3{0,3.126f,-.304f},{3.59f,.065f,.293f},dark,.026f);
      for(int i=0;i<3;i++)
        box(o+vec3{2.32f*(i-1),3.037f,-.125f},{1.09f,.024f,.057f},emit(lamp,.56f));
      vec3 rack=o+vec3{0,2.72f,-.361f};
      for(int i=0;i<6;i++)spanner(rack+vec3{side*(3.25f-i*.274f),0,0},1.49f-.133f*i);
      for(int i=0;i<4;i++)crimper(rack+vec3{side*(1.412f-i*.32f),-.166f,0},
                                    alloy(i%2?0xee5935:0x48a8a2),i%2);
      hose(rack+vec3{-2.94f*side,-.26f,.038f},alloy(side<0?0xb45e2d:0x4ab6bc));
      for(int i=0;i<2;i++)gauge(rack+vec3{-side*(2.416f-.344f*i),-.237f,0},.142f,.81f+.96f*i);
      rod(rack+vec3{-side*2.52f,-.5f,.018f},rack+vec3{-side*1.95f,-.5f,.018f},.021f,chrome);
      for(float x:{2.416f,2.072f})
        rod(rack+vec3{-side*x,-.5f,.018f},rack+vec3{-side*x,-.37f,.018f},.021f,brass);
      logScreen(rack+vec3{-.86f*side,-.237f,.012f},side<0?0xa9ffe3:0x79c4ff,side>0);
      // A low parts shelf, sorted bins, cans and a soft rubber bench pad.
      box(o+vec3{0,1.664f,-.308f},{3.44f,.031f,.143f},black);
      for(int j=0;j<7;j++){
        vec3 a=o+vec3{side*(3.153f-.365f*j),1.79f,-.313f};
        box(a,{.168f,.093f,.122f},j<3?alloy(0xdf7027):dark);
        box(a+vec3{0,.093f,0},{.152f,.004f,.104f},inkMetal);
        plate(a+vec3{0,0,.124f},.087f,.024f,ceramic);
      }
      box(o+vec3{0,1.275f,.103f},{1.25f,.008f,.351f},S(0x102029,M_RUBBER,.53f));
      wrenchGun(o+vec3{side*.665f,1.282f,.153f},enamel);
      vise(o+vec3{side*2.384f,1.269f,.225f},enamel);
      for(int i=0;i<5;i++){
        vec3 p=o+vec3{-side*(3.297f-.16f*i),1.27f,.045f+.137f*(i%2)};
        float h=.21f+.039f*(i%3);
        round(p+vec3{0,h*.5f,0},h*.5f,.068f,steel,12);
        round(p+vec3{0,h*.52f,0},h*.32f,.069f,i%2?enamel:ceramic,12);
        round(p+vec3{0,h+.025f,0},.025f,.06f,black,12);
      }
      for(int i=0;i<8;i++){
        vec3 p=o+vec3{-.412f+i*.108f,1.29f,.22f};
        float r=.023f+.0033f*i;
        round(p+vec3{0,.046f,0},.045f,r,steel,10);
        round(p+vec3{0,.093f,0},.002f,r*.73f,black,6);
      }
      // The service walls are already behind the collision boundary.
      // Route a pair of steel lines from the ceiling into the cabinets.
      for(float x:{-3.54f,3.54f}){
        vec3 base=o+vec3{x,0,-.8f};
        rod(base+vec3{0,.09f,0},base+vec3{0,7.23f,0},.071f,steel);
        for(float y:{.38f,3.19f,4.87f,6.35f})round(base+vec3{0,y,0},.046f,.109f,black,8);
      }
      vec3 face=o+vec3{0,4.387f,-.833f};
      box(face,{3.42f,1.03f,.136f},inkMetal,.054f);
      for(int i=-1;i<=1;i++){
        vec3 t=face+vec3{2.219f*i,0,.15f};
        box(t,{1.037f,.895f,.02f},dark);
        for(int k=0;k<10;k++)
          box(t+vec3{0,.733f-.153f*k,.05f},{.962f,.048f,.054f},inkMetal);
      }
      box(face+vec3{0,0,.262f},{2.381f,.39f,.036f},black);
      sign(face+vec3{0,0,.307f},.283f,side<0?"01 / POWERTRAIN":"02 / DIAGNOSTICS",lamp);
      light(o+vec3{0,2.86f,.218f},lamp,3.7f,5.62f,{2.4f,0,0},.14f);
    }
  }
  void buildFor(int id){
    if(id==leaseId&&model.n)return;
    leaseId=id;pit=id==0;meet=id>=5;show=id==2;yard=id==3||id==4;home=id==1;
    colour=sites[id].colour;secondary=pit?0xff4166:show?0xefe9cf:home?0xffa45d:yard?0xffdd94:id==5?0x58ecfe:0xfdb8d9;
    key=colour;accent=secondary;lamps.clear();walls.clear();rng=Rng(87556+id*173);
    Mesh shell;m=MB(&shell);
    architecture();wallBoard();liftDeck();
    if(pit||yard||home)benches();
    const char* left=show?"TEST DRIVE":yard?"CASH OUT":meet?"MEET":"WORKSHOP";
    const char* right=show?"SALES":yard?"SALVAGE":home?"GARAGE":"RACE BOARD";
    booth(-9.2f,0,left,secondary,meet||pit,!show&&!meet&&!pit);
    booth(9.2f,0,right,colour,meet||pit,false);
    if(pit)booth(-19.33f,14.4f,"USED CARS",colour,false,true);
    if(pit)booth(19.33f,14.4f,"VAULT",secondary,false,false);
    if(home||yard){
      // Storage lanes with safety rails, fork platforms and a motor dolly.
      for(float side:{-1.f,1.f})for(int i=0;i<4;i++){
        vec3 a{side*21.31f,0,-10.f+6.6f*i};
        for(float s:{-1.f,1.f}){
          box(a+vec3{s*1.98f,1.81f,0},{.177f,1.81f,.24f},alloy(yard?0xb94f2f:0x274876));
          box(a+vec3{s*1.98f,1.46f,.245f},{.104f,.844f,.022f},dark);
          rod(a+vec3{s*1.98f,.214f,.27f},a+vec3{s*1.98f,3.54f,.27f},.046f,chrome);
          box(a+vec3{s*1.98f,.077f,0},{.33f,.077f,.73f},steel);
          box(a+vec3{s*1.47f,.29f,0},{.5f,.088f,.131f},alloy(secondary));
        }
        box(a+vec3{0,3.62f,0},{2.15f,.095f,.177f},dark);
        box(a+vec3{0,3.5f,0},{1.76f,.029f,.11f},emit(0xd0ffff,.39f));
        tyre(a+vec3{1.17f,0,.81f},4);
        tyre(a+vec3{.32f,0,.8f},i+1);
        if(yard){
          for(int k=0;k<6;k++){
            float x=-1.24f+.19f*k;
            rod(a+vec3{x,3.5f,0},a+vec3{x,1.39f,0},.011f,steel);
            box(a+vec3{x,1.1f,0},{.079f,.31f,.286f},alloy(k%2?0xa4765d:0x685962),.044f);
            rod(a+vec3{x,1.33f,-.176f},a+vec3{x,1.46f,-.176f},.068f,chrome);
          }
        }
      }
    }
    if(meet||pit){
      for(int j=0;j<8;j++){
        vec3 p=edge(j);
        for(float s:{-1.f,1.f})box(p+vec3{0,.006f,s*1.93f},{3.92f,.005f,.036f},ceramic);
        light(p+vec3{0,2.38f,1.98f},j%2?colour:secondary,2.1f,4.96f,{.88f,0,0});
      }
    }
    if(model.n)model.free();
    model.upload(shell);m.out=nullptr;
  }
  void submit(MB &b,float t){
    if(!model.n)return;
    R.inst(&model,mat4());
    R.lights.insert(R.lights.end(),lamps.begin(),lamps.end());
    m=MB(b.out);
    // Flowing calibration arcs and a short current meter on the two booths.
    for(int i=0;i<3;i++)
      ring({},4.36f,.044f,.017f,emit(i?colour:secondary,.33f),t*.44f+i*TAU/3,1.08f);
    if(pit||meet)for(int q:{-1,1})for(int i=0;i<13;i++){
      float height=.024f+.057f*sat(.44f+.53f*sinf(9*t+i*3.1f)+.21f*cosf(13.8f*t-i));
      box({q*9.2f+1.064f+i*.042f,.259f+height,.498f},{.012f,height,.008f},
          emit(i%4?colour:secondary,.27f)); // offset across the mixer
    }
    m.out=nullptr;
  }
};
static Floor hang;
