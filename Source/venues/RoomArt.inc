struct RoomArt {
  enum { PULSE, VELVET, EXCHANGE, LOUNGE, ARCADE, DINER, GYM, GALLERY, WORKSHOP, GREENHOUSE, COUNT };
  struct Block {float x,z,w,d;};
  std::vector<Block> walls;
  std::vector<Light> lamps;
  MB m{nullptr};
  GpuMesh model;
  Rng rng{9807};
  int type=-1;
  unsigned key=0,accent=0;
  bool club=false,waterfront=false;
  static Finish alloy(unsigned c=0x455462,float r=.3f){return S(c,M_METAL,r,0,.59f);}
  static Finish emit(unsigned c,float k=.45f){return S(c,M_GLOW,.28f,k);}
  static Finish soft(unsigned c){return S(c,M_CLOTH,.65f);}
  static Finish plank(unsigned c){return S(c,M_WOOD,.55f);}
  const Finish black=alloy(0x151c29),chrome=alloy(0xc1d4de,.21f),dark=alloy(0x2a3642),brass=alloy(0xd3a056,.23f);
  void box(vec3 p,vec3 h,Finish f,float radius=0){
    m.st=f;if(radius>0)m.roundBox(p,h,radius);else m.box(p,h);
  }
  void rod(vec3 a,vec3 b,float r,Finish f,int n=10){
    m.st=f;m.cyl(a,b,r,r,n);
  }
  void round(vec3 p,float h,float r,Finish f,int n=24){
    rod(p-vec3{0,h,0},p+vec3{0,h,0},r,f,n);
  }
  void oval(vec3 p,vec3 h,Finish f,int n=12){m.st=f;m.ball(p,h,n,7);}
  void arc(vec3 p,vec3 a,vec3 b,float r,Finish f,float phi=TAU,int n=40){
    vec3 last=p+a;
    for(int i=1;i<=n;i++){
      float t=i*phi/n;vec3 q=p+a*cosf(t)+b*sinf(t);
      m.st=f;m.cyl(last,q,r,r,8,false);last=q;
    }
  }
  void block(float x,float z,float w,float d){walls.push_back({x,z,w,d});}
  bool blocked(float x,float z,float radius) const {
    if(fabsf(x)+radius>10.55f||fabsf(z)+radius>13.62f)return true;
    for(auto &b:walls){
      float a=std::max(0.f,fabsf(x-b.x)-b.w),c=std::max(0.f,fabsf(z-b.z)-b.d);
      if(a*a+c*c<=radius*radius)return true;
    }
    return false;
  }
  static Light fixture(vec3 p,unsigned c,float strength,float r,vec3 tube={},float air=.25f){
    Light l{p,rgb(c)*strength,r,{},0};l.tube=tube;l.air=air;return l;
  }
  void light(vec3 p,unsigned c,float strength,float r,vec3 tube={},float air=.25f){
    lamps.push_back(fixture(p,c,strength,r,tube,air));
  }
  void label(vec3 p,float width,float yaw=0){
    vec3 across{cosf(yaw),0,sinf(yaw)},up{0,width*(80.f/384),0};
    Kit::decal(m,p-(across*width+up)*.5f,across*width,up,Kit::vArt[type],.39f);
  }
  void exitDoor(){
    box({0,1.73f,13.93f},{1.78f,1.73f,.075f},black);
    for(float s:{-1.f,1.f}){
      box({s*.78f,1.44f,13.81f},{.77f,1.44f,.055f},dark,.035f);
      box({s*.78f,1.98f,13.747f},{.57f,.6f,.016f},black,.016f);
      for(int k=0;k<8;k++)box({.78f*s,1.47f+k*.14f,13.723f},{.54f,.012f,.008f},alloy());
      box({s*.78f,1.05f,13.68f},{.69f,.056f,.06f},chrome,.027f);
      box({s*1.63f,1.42f,13.82f},{.033f,1.42f,.042f},emit(0x67ffb5));
    }
    // A lapel-green exit panel, legible from the opposite end of the room.
    box({0,3.18f,13.77f},{.92f,.246f,.06f},S(0x136b59,M_GLOW,.5f,.22f));
    auto line=[&](float x,float y,float a,float b){rod({x,3.18f+y,13.693f},{a,3.18f+b,13.693f},.023f,emit(0xd2fff1,.8f),7);};
    for(float y:{-.15f,0.f,.15f})line(.48f,y,.71f,y);
    line(.71f,.15f,.71f,-.15f);line(.085f,-.15f,.317f,.15f);line(.085f,.15f,.317f,-.15f);
    line(-.122f,-.15f,-.122f,.15f);line(-.47f,-.15f,-.47f,.15f);line(-.64f,.15f,-.3f,.15f);
    light({0,2.93f,13.22f},0x71edcf,2.6f,4);
  }
  void shell(){
    bool luxe=type==EXCHANGE||type==VELVET;
    Finish floor=club?alloy(0x394252,.19f):type==LOUNGE?plank(0xb07a54):type==DINER?S(0xa6c8c4,M_TILE,.4f,0,.75f):
       type==WORKSHOP||type==GYM?S(0x768089,M_CONCRETE,.48f,0,.3f):S(0xb5b7b6,M_TERRAZZO,.28f);
    Finish wall=type==VELVET?soft(0x651930):type==PULSE?black:type==LOUNGE?plank(0x754738):
       type==DINER?S(0xa6b8b0,M_TILE,.55f):type==GALLERY?S(0xe4ddca,M_PAINT,.6f):
       type==GREENHOUSE?S(0x415553,M_TILE,.36f):type==ARCADE?alloy(0x232441):
       type==EXCHANGE?alloy(0x4b4d55):S(0x635f62,M_BRICK,.8f);
    if(type==ARCADE)floor=alloy(0x28213f,.239f);
    if(type==EXCHANGE)floor=S(0x292a37,M_STONE,.205f,0,.68f);
    if(type==VELVET)floor=alloy(0x452a36,.241f);
    if(type==DINER&&waterfront){floor=plank(0x834f2a);wall=alloy(0x163c47,.478f);}
    if(type==DINER&&!waterfront)floor=S(0xc9bb9a,M_TILE,.42f,0,.53f);
    if(type==PULSE&&waterfront){floor=alloy(0x133846,.174f);wall=alloy(0x083b49,.293f);}
    if(type==GALLERY){floor=alloy(0x242b3a,.166f);wall=alloy(0x242134,.261f);}
    if(type==GREENHOUSE)floor=S(0x284339,M_STONE,.28f);
    Finish rail=luxe?brass:type==LOUNGE?plank(0x583625):dark;
    box({0,-.16f,0},{11,.16f,14},floor);
    box({0,7.99f,0},{11,.19f,14},black);
    for(float s:{-1.f,1.f}){
      box({11.14f*s,3.9f,0},{.14f,3.9f,14},wall);
      box({0,3.9f,14.14f*s},{11,3.9f,.14f},wall);
      box({s*10.91f,.22f,0},{.08f,.22f,14},rail);
      box({s*10.81f,.36f,0},{.023f,.015f,14},emit(key,.31f));
      if(type!=LOUNGE&&type!=DINER&&type!=VELVET)for(float y:{3.36f,6.91f}){
        box({10.89f*s,y,0},{.108f,.13f,14},rail);
        box({10.77f*s,y-.12f,0},{.012f,.022f,14},emit(accent,.24f));
      }
      if(type!=LOUNGE&&type!=DINER&&type!=VELVET&&type!=GALLERY&&type!=GREENHOUSE)for(int i=-3;i<=3;i++){
        float z=i*4.f;
        box({10.79f*s,3.87f,z},{.17f,3.85f,.146f},rail,.04f);
        box({10.585f*s,4.52f,z},{.025f,1.96f,.03f},emit(key,.23f));
        rod({s*10.65f,5.63f,z},{s*9,7.51f,z},.106f,rail);
      }
      // Shoulder guide lines lead back towards the foyer.
      if(type!=VELVET&&type!=GREENHOUSE)box({s*1.65f,.007f,10.48f},{.033f,.006f,3.44f},emit(key,.24f));
      for(int i=0;i<6;i++)box({s*1.8f,.008f,8.f+i*.86f},{.088f,.006f,.009f},chrome);
    }
    for(int j=-3;j<=3;j++){
      box({0,7.44f,4.f*j},{11,.175f,.127f},rail);
      if(type==WORKSHOP||type==GYM)for(float x:{-6.7f,0.f,6.7f}){
        box({x,7.18f,j*4.f},{1.45f,.12f,.29f},dark,.042f);
        box({x,7.04f,j*4.f},{1.34f,.023f,.202f},emit(type==GREENHOUSE?0xd4ffe5:0xffefd7,.45f));
      }
    }
    if(type==GYM||type==WORKSHOP||type==ARCADE)for(float x:{-8.f,-5.f,-2.f,2.f,5.f,8.f})rod({x,7.22f,-13.99f},{x,7.22f,13.99f},.098f,rail);
    if(type==VELVET){
      for(int i=0;i<216;i++){
        float z=-13.92f+i*.129f;
        for(float s:{-1.f,1.f})rod({s*10.9f,3.53f,z},{s*10.9f,6.78f,z},.079f,soft(i%2?0x981939:0x641231),7);
      }
    }
    exitDoor();
    // Coloured practicals along the perimeter, plus a broad fill for people
    // and close-up materials. A tube keeps the source out of faces at eye level.
    for(int j=-2;j<=2;j++){
      float z=5.56f*j;
      const unsigned fills[]={0xb9c7ff,0xffb67d,0xffdb94,0xffc28e,0x9481ff,0xffd5a5,0xffdabf,0x9fe5ff,0xe5f2fb,0xc1ffe6};
      float power[]={4.73f,4.29f,7.45f,5.46f,3.99f,6.94f,6.4f,5.42f,7.82f,5.58f};
      light({0,5.05f,z},waterfront?0x8cfff6:fills[type],power[type],9,{2,0,0},.14f);
      for(float s:{-1.f,1.f}){
        unsigned c=club?(s<0?key:accent):type==ARCADE?(j%2?key:accent):type==GREENHOUSE?0x9fe5c1:
                    type==LOUNGE||luxe?0xffba70:type==WORKSHOP||type==GALLERY?0xd7e9ff:0xffdfc4;
        if(type==DINER||type==WORKSHOP||type==GALLERY||type==GYM)c=s<0?key:accent;
        light({s*7.9f,4.04f,z},c,club?4.1f:type==ARCADE?4.6f:5.72f,8,{0,0,1.48f},.19f);
      }
    }
  }
  void bottle(vec3 p,unsigned col,float scale=1){
    float h=.22f*scale;
    Finish glass=alloy(col,.16f);
    round(p+vec3{0,h*.46f,0},h*.46f,h*.234f,glass,9);
    round(p+vec3{0,h*1.13f,0},h*.22f,h*.099f,glass,8);
    round(p+vec3{0,h*1.36f,0},h*.044f,h*.112f,brass,8);
    m.st=glass;m.cyl(p+vec3{0,h*.91f,0},p+vec3{0,h*1.10f,0},h*.23f,h*.094f,9);
    round(p+vec3{0,h*.43f,0},h*.235f,h*.24f,soft(0xffdfbc),9);
  }
  void cup(vec3 p,unsigned c=0xf5ebd0){
    m.st=S(c,M_PAINT,.23f);m.cyl(p,p+vec3{0,.137f,0},.048f,.063f,12);
    round(p+vec3{0,.138f,0},.003f,.054f,alloy(0x311911),12);
    arc(p+vec3{.064f,.078f,0},{0,.038f,0},{.042f,0,0},.01f,m.st,PI,9);
  }
  void bar(){
    block(8,0,.65f,5.35f);block(10.49f,0,.45f,5.35f);
    box({8,.51f,0},{.485f,.5f,5.24f},type==VELVET?plank(0x793f2a):alloy(0x253447),.056f);
    for(int i=-22;i<=22;i++)box({7.499f,.49f,i*.223f},{.023f,.46f,.018f},type==VELVET?brass:alloy());
    box({8,1.064f,0},{.64f,.066f,5.35f},type==DINER?chrome:alloy(0x445667,.19f),.042f);
    box({7.462f,.946f,0},{.027f,.022f,5.20f},emit(key));
    rod({7.31f,.23f,-5.17f},{7.31f,.23f,5.17f},.035f,brass);
    for(int i=-3;i<=3;i++)rod({7.29f,.23f,i*1.6f},{7.59f,.23f,i*1.6f},.024f,brass);
    box({10.56f,.58f,0},{.44f,.57f,5.23f},dark);
    box({10.66f,2.26f,0},{.156f,1.09f,5.06f},black);
    const unsigned cols[]={0x266449,0xa64020,0xffac43,0x66afde,0x633336};
    for(int i=0;i<4;i++){
      float y=1.2f+.53f*i;
      box({10.37f,y,0},{.31f,.04f,5.08f},chrome);
      box({10.37f,y+.06f,0},{.27f,.016f,5.07f},emit(accent,.31f));
      for(int j=-20;j<=20;j++)if(j%7 && rng.f()>.12f)bottle({10.275f,y+.076f,j*.24f},cols[(j+20+i)%5],rng.r(.81f,1.38f));
    }
    for(float z:{-3.6f,-1.2f,1.2f,3.6f}){
      cup({7.73f,1.13f,z});bottle({8.22f,1.13f,z+.22f},cols[int((z+4)*.5f)]);
      pendant({7.82f,2.61f,z});
    }
    for(float z:{-4.42f,-3.f,-1.6f,1.6f,3.f,4.42f}){
      block(6.89f,z,.29f,.29f);
      round({6.89f,.045f,z},.044f,.30f,chrome);
      round({6.89f,.37f,z},.325f,.06f,chrome);
      round({6.89f,.724f,z},.079f,.31f,soft(type==PULSE?0x343568:0xae2735));
      arc({6.89f,.29f,z},{.21f,0,0},{0,0,.21f},.015f,chrome,TAU,18);
    }
    light({9.9f,2.5f,0},accent,3.2f,5,{0,0,3.6f});
    box({10.32f,4.45f,0},{.139f,.789f,3.62f},black);
    label({10.163f,4.46f,0},6.79f,PI*.5f);
  }
  void pendant(vec3 p){
    rod(p,{p.x,7.49f,p.z},.017f,black,7);
    m.st=type==LOUNGE||type==VELVET?brass:dark;
    m.cyl(p,p+vec3{0,.32f,0},.31f,.118f,20);
    round(p-vec3{0,.014f,0},.015f,.283f,emit(0xffcc88,.62f));
    light(p-vec3{0,.14f,0},0xffbd72,1.25f,3.3f);
  }
  void sofa(float x,float z,float half,float facing,unsigned c){
    block(x,z,.58f,half);
    box({x,.159f,z},{.53f,.156f,half},black,.04f);
    box({x-.423f*facing,.695f,z},{.151f,.513f,half},soft(c),.107f);
    int parts=std::max(2,int(half*2));
    float a=half/parts;
    for(int j=0;j<parts;j++){
      float at=z-half+a*(2*j+1);
      box({x+.13f*facing,.426f,at},{.438f,.153f,a-.009f},soft(c),.082f);
      box({x-.22f*facing,.855f,at},{.144f,.306f,a-.01f},soft(c),.081f);
    }
    for(float k:{-1.f,1.f})box({x,.606f,z+(half-.119f)*k},{.56f,.18f,.128f},soft(c),.073f);
  }
  void lowTable(float x,float z){
    block(x,z,.56f,.81f);
    box({x,.104f,z},{.343f,.099f,.57f},black,.03f);
    box({x,.347f,z},{.219f,.236f,.42f},brass,.025f);
    box({x,.597f,z},{.56f,.041f,.81f},plank(0x8e5842),.04f);
    if(type==LOUNGE&&x<0&&fabsf(z-2.33f)<.1f)return;
    bottle({x+.1f,.639f,z-.15f},0x388053,1.3f);cup({x-.12f,.639f,z+.36f});
    cup({x-.19f,.639f,z-.25f});
  }
  void speaker(float x,float z){
    block(x,z,.835f,.676f);
    box({x,1.77f,z},{.81f,1.76f,.65f},black,.082f);
    for(float side:{-1.f,1.f}){
      box({x+side*.74f,1.76f,z+.644f},{.021f,1.64f,.023f},alloy());
      for(int j=0;j<7;j++)box({x+side*.805f,.37f+.398f*j,z},{.033f,.052f,.32f},dark,.022f);
    }
    for(float y:{.75f,2.04f,3.01f}){
      float a=y>2.9f?.309f:.572f;
      vec3 p{x,y,z+.665f};
      rod(p,p+vec3{0,0,.053f},a+.042f,dark,28);
      arc(p+vec3{0,0,.071f},{a,0,0},{0,a,0},.034f,alloy(0x69717d),TAU,32);
      arc(p+vec3{0,0,.077f},{a*.904f,0,0},{0,a*.904f,0},.019f,emit(y>2.9f?accent:key,.33f),TAU,32);
      oval(p+vec3{0,0,.053f},{a*.85f,a*.85f,.074f},S(0x292d38,M_RUBBER,.76f),22);
      oval(p+vec3{0,0,.116f},{a*.296f,a*.296f,.073f},alloy(0x1e202b),22);
    }
  }
  void dj(){
    bool red=type==VELVET;
    block(0,-9.5f,3.1f,.667f);
    box({0,.535f,-9.5f},{2.92f,.531f,.526f},black,.095f);
    box({0,1.087f,-9.5f},{3.097f,.067f,.658f},red?brass:dark,.05f);
    for(float y:{.111f,.948f})box({0,y,-8.948f},{2.81f,.027f,.035f},emit(accent));
    // Dual platters and crossed faders. The front grille is animated separately.
    for(float s:{-1.f,1.f}){
      float x=s*1.17f;
      box({x,1.2f,-9.5f},{.56f,.049f,.476f},alloy(),.024f);
      round({x,1.26f,-9.5f},.027f,.411f,chrome,32);
      round({x,1.296f,-9.5f},.017f,.385f,black,32);
      round({x,1.315f,-9.5f},.009f,.119f,emit(accent,.24f));
      rod({x-.49f*s,1.34f,-9.83f},{x-.28f*s,1.34f,-9.47f},.012f,chrome);
      for(int i=0;i<6;i++)round({x+.477f*s,1.251f,-9.87f+i*.133f},.021f,.037f,emit(i%3?accent:key,.33f),8);
      box({s*2.39f,1.245f,-9.5f},{.431f,.081f,.349f},black,.025f);
      for(int i=0;i<5;i++)for(int j=0;j<4;j++)box({s*2.39f+(i-2)*.14f,1.334f,-9.71f+j*.14f},{.056f,.008f,.051f},emit(i%3?accent:key,.22f));
    }
    box({0,1.211f,-9.5f},{.56f,.054f,.482f},black,.025f);
    for(int i=-4;i<=4;i++){
      float x=.114f*i;
      box({x,1.27f,-9.68f},{.009f,.008f,.233f},alloy());
      box({x,1.287f,-9.68f+.12f*sinf(i*2.f)},{.044f,.017f,.039f},chrome);
      for(int j=0;j<3;j++)round({x,1.284f,-9.34f+j*.112f},.026f,.035f,j==1?emit(key,.36f):dark,8);
    }
    for(float s:{-1.f,1.f}){
      speaker(s*4.3f,-9.98f);
      speaker(s*6.2f,-10.65f);
      box({s*5.25f,3.78f,-10.65f},{1.81f,.072f,.597f},black);
      for(int j=0;j<4;j++){
        float x=s*(3.92f+j*.855f);
        rod({x,3.84f,-10.64f},{x,4.35f,-10.64f},.12f,chrome);
      }
    }
    // Backlit identity, stepped proscenium and bands of curved control lights.
    marquee();
    for(float s:{-1.f,1.f}){
      light({s*3.1f,2,-8.25f},accent,3.2f,5.1f);
      for(int j=0;j<7;j++){
        float x=4.47f+j*.836f;
        box({s*x,3.43f,-13.51f},{.331f,3.39f,.313f},red?soft(0x7d1330):dark,.063f);
        box({s*x,3.52f,-13.157f},{.046f,2.97f-.39f*(j%3),.038f},emit(j%2?key:accent,.35f));
      }
    }
    if(red){
      for(int i=0;i<3;i++){
        arc({0,3.16f,-13.65f+i*.08f},{4.1f+i*.68f,0,0},{0,2.67f+i*.573f,0},.09f,brass,PI,44);
        arc({0,3.16f,-13.53f+i*.08f},{4.1f+i*.68f,0,0},{0,2.67f+i*.573f,0},.034f,emit(i==1?key:accent,.74f),PI,44);
      }
      for(int i=0;i<37;i++){
        float a=(i+1)*PI/38;
        rod({3.31f*cosf(a),3.29f+1.66f*sinf(a),-13.68f},{8.9f*cosf(a),3.29f+4.13f*sinf(a),-13.68f},.028f,brass);
      }
    }else if(!waterfront){
      for(int j=0;j<4;j++)for(float s:{-1.f,1.f}){
        rod({s*(6.61f+j*.65f),1.1f,-12.94f},{s*(1.9f+j*.65f),5.87f+j*.35f,-12.94f},.051f,emit(j%2?key:accent,.37f));
        rod({s*(1.9f+j*.65f),5.87f+j*.35f,-12.94f},{0,5.87f+j*.35f,-12.94f},.051f,emit(j%2?key:accent,.37f));
      }
    }
  }
  void rig(float z){
    // Welded square lighting bridge.
    for(float a:{-1.f,1.f})for(float b:{-1.f,1.f})
      rod({-10.63f,6.38f+a*.219f,z+b*.18f},{10.63f,6.38f+a*.219f,z+b*.18f},.039f,chrome,8);
    for(int i=-19;i<=19;i++){
      float x=i*.54f,dy=i%2?.2f:-.2f;
      rod({x-.27f,6.38f-dy,z+.18f},{x+.27f,6.38f+dy,z+.18f},.033f,alloy(),7);
    }
    for(float x:{-7.5f,-3.66f,3.66f,7.5f}){
      rod({x,6.63f,z},{x,7.58f,z},.035f,chrome);
      round({x,6.12f,z},.084f,.26f,black,12);
      for(float s:{-1.f,1.f})box({x+s*.201f,5.908f,z},{.056f,.19f,.065f},dark);
    }
  }
  void night(){
    dj();bar();
    bool red=type==VELVET;
    for(float z:{-5.64f,0.f,5.64f}){
      sofa(-9.44f,z,2.186f,1,red?0xb31f33:waterfront?0x0b7069:0x433d88);
      lowTable(-7.73f,z);
      pendant({-7.7f,2.41f,z});
      if(red)arc({-10.41f,2.31f,z},{0,0,2.42f},{0,2.38f,0},.069f,brass,PI,36);
      else for(int i=-2;i<=2;i++)
        rod({-10.46f,1.21f,z+i*.67f-.2f},{-10.46f,3.61f,z+i*.67f+.44f},.024f,emit(i%2?key:accent,.33f));
    }
    for(float s:{-1.f,1.f}){
      sofa(s*8.21f,10.66f,1.77f,-s,red?0xb21d35:waterfront?0x0b5b56:0x325295);
      lowTable(s*6.57f,10.66f);
      for(float z:{-8.f,7.65f}){
        float x=s*6.43f;
        block(x,z,.374f,.374f);
        round({x,3.69f,z},3.68f,.301f,red?brass:dark);
        for(float y:{.13f,.374f,2.97f,3.17f,5.77f,6.59f})
          round({x,y,z},.04f,.356f,emit(y<1?key:accent,.43f));
      }
    }
    if(red){
      // Three sets of theatre boxes and crystal pendants on a brass canopy.
      for(float s:{-1.f,1.f}){
        box({s*9.68f,3.91f,0},{1.29f,.19f,9.3f},alloy(0x682036),.105f);
        for(float y:{3.79f,4.06f,4.96f})rod({s*8.35f,y,-9.29f},{s*8.35f,y,9.29f},.054f,brass);
        for(int j=-39;j<=39;j++)rod({s*8.35f,4,j*.235f},{s*8.35f,4.96f,j*.235f},.023f,brass,7);
      }
      for(float z:{-5.64f,0.f,5.64f}){
        rod({0,6.4f,z},{0,7.74f,z},.05f,brass);
        for(int i=0;i<3;i++){
          float r=2.02f-i*.623f,y=6.47f-i*.44f;
          arc({0,y,z},{r,0,0},{0,0,r},.072f,brass);
          arc({0,y-.089f,z},{r,0,0},{0,0,r},.037f,emit(accent,.47f));
          for(int k=0;k<32;k++){
            float a=k*TAU/32;vec3 p{r*sinf(a),y,z+r*cosf(a)};
            rod(p,p-vec3{0,.304f,0},.015f,brass,6);
            oval(p-vec3{0,.31f,0},{.059f,.125f,.059f},emit(k%3?0xffbe80:key,.28f),7);
            if(!(k%8))rod(p,{0,6.97f,z},.026f,brass,7);
          }
        }
      }
      for(float r:{5.36f,5.54f,5.91f})arc({0,.01f,-.5f},{r,0,0},{0,0,r},.013f,emit(r>5.7f?key:accent,.28f),TAU,88);
    }else{
      if(!waterfront)for(float z:{-5.93f,0.f,5.93f})rig(z);
      for(float s:{-1.f,1.f}){
        for(int i=0;i<5;i++){
          float xx=6.18f-i*.40f;
          rod({s*xx,6.91f,-10.77f},{s*xx,6.91f,11.67f},.036f,emit(i%3?key:accent,.46f));
        }
      }
      if(waterfront){
        // The tidal hall. A line of floating portholes frames the DJ.
        for(int i=0;i<5;i++){
          float z=-8.88f+i*4.44f;
          float y=4.8f-.42f*cosf(i*PI*.5f);
          float r=2.16f+.64f*sinf(i*.76f);
          for(float s:{-1.f,1.f})
            rod({s*r*.88f,y,z},{s*r*.88f,7.56f,z},.014f,alloy());
          arc({0,y,z},{r,0,0},{0,.49f,1.52f},.074f,dark,TAU,60);
          arc({0,y-.078f,z},{r,0,0},{0,.49f,1.52f},.035f,emit(i%2?key:accent,.49f),TAU,60);
          arc({0,y-.1f,z},{r*.95f,0,0},{0,.459f,1.44f},.012f,emit(i%2?accent:key,.55f),TAU,60);
        }
        for(float r:{2.f,3.8f,5.6f})arc({0,.008f,0},{r,0,0},{0,0,r},.011f,emit(key,.32f),TAU,88);
      }else for(int i=0;i<=12;i++){
        float d=float(i)-6;
        box({d,.007f,-.5f},{.012f,.006f,6},emit(i%3?key:accent,.2f));
        box({0,.009f,d-.5f},{6,.006f,.012f},emit(i%3?key:accent,.2f));
      }
    }
  }
  void showLights(float t){
    bool red=type==VELVET;
    for(int i=0;i<48;i++){
      float p=i*.47f;
      float h=.091f+.208f*(.5f+.5f*sinf(t*5+p))+.292f*smooth(.06f,.89f,cosf(t*3.38f-p*.33f));
      box({(i-23.5f)*.109f,.196f+h*.5f,-8.93f},{.037f,h*.5f,.023f},emit(i%4?key:accent,.34f));
    }
    float tempo=red?.46f:waterfront?.342f:.94f;
    for(float s:{-1.f,1.f})for(int i=0;i<3;i++){
      float z=red?(i-1)*5.64f:(i-1)*5.93f;
      vec3 p{s*(red?7.88f:3.66f),red?5.39f:5.86f,z};
      if(waterfront)rod(p,{p.x,7.46f,z},.046f,dark);
      vec3 at{4.48f*sinf(t*tempo+i*2.09f)*s,.067f,z*.59f+3.06f*cosf(t*tempo+i)};
      vec3 d=norm(at-p);
      unsigned c=(s<0)==(i==1)?key:accent;
      rod(p-d*.11f,p+d*.29f,.205f,black,14);
      rod(p+d*.29f,p+d*.319f,.151f,emit(c,.91f),16);
      Light l=fixture(p+d*.39f,c,red?17.f:21.f,15,{},2.1f);l.d=d;l.cone=red?.971f:.986f;R.lights.push_back(l);
      if(!red&&!waterfront)for(float t:{-1.f,1.f}){
        vec3 a{7.5f*s,5.89f,z},b{at.x*.7f,.111f,at.z+1.13f*t};
        rod(a,b,.0067f,emit(c,.27f),5);
      }
    }
    if(red){
      for(int i=0;i<3;i++){
        float r=.61f+i*.33f;
        arc({0,.017f,-.5f},{r*sinf(t*.59f),0,r*cosf(t*.59f)},{r*cosf(t*.59f),0,-r*sinf(t*.59f)},.014f,emit(accent,.29f),PI*1.51f,28);
      }
    }else{
      if(waterfront){
        for(int i=0;i<7;i++){
          float r=1.15f+.72f*i,phi=(i%2?-1:1)*(.81f+.021f*i)*t+1.9f*i;
          arc({0,.017f,0},{r*sinf(phi),0,r*cosf(phi)},{r*cosf(phi),0,-r*sinf(phi)},.016f,emit(i%3?accent:key,.34f),PI*.93f,38);
        }
      }else for(int i=0;i<12;i++){
        float x=i-5.5f,z=floorf(5.45f*sinf(i*.64f+t*1.24f));
        float a=.12f+.08f*sinf(.61f*i+t*3.16f);
        box({x,.009f,z},{.419f,.005f,.412f},emit(i%3?key:accent,a));
      }
    }
  }
  void console(vec3 p,float yaw,unsigned colour,float k=1){
    mat4 was=m.X;m.X=was*mTrans(p)*mYaw(yaw)*mScale(k);
    box({0,.028f,0},{.21f,.028f,.116f},black,.016f);
    box({0,.23f,0},{.041f,.208f,.041f},alloy());
    box({0,.487f,0},{.512f,.329f,.045f},dark,.035f);
    box({0,.492f,.047f},{.486f,.295f,.01f},alloy(0x05131c));
    for(int i=0;i<15;i++){
      float y=.338f+.074f*sinf(i*1.76f+p.x)+i*.014f;
      box({(i-7)*.059f,.4f*y+.152f,.06f},{.022f,(y-.248f)*.38f,.004f},emit(i%3?colour:0xf57669,.28f));
    }
    for(int i=0;i<3;i++)box({-.389f+.309f*i,.7f,.06f},{.076f,.017f,.005f},emit(colour,.24f));
    box({0,.019f,.319f},{.279f,.017f,.101f},alloy());
    for(int j=0;j<3;j++)box({0,.037f,.26f+.057f*j},{.261f,.005f,.009f},black);
    m.X=was;
  }
  void service(){
    block(0,-9.5f,3.2f,.65f);
    Finish face=type==EXCHANGE?brass:type==LOUNGE||type==GREENHOUSE?plank(0x945b31):
                type==DINER?alloy(0xa0262c):type==GALLERY?S(0xe4ddca,M_PAINT,.6f):alloy();
    box({0,.49f,-9.5f},{3.11f,.485f,.5f},face,.062f);
    box({0,1.04f,-9.5f},{3.2f,.064f,.65f},type==DINER?chrome:black,.042f);
    box({0,.78f,-8.984f},{3,.019f,.015f},emit(key));
    for(int i=-23;i<=23;i++)box({.128f*i,.398f,-8.987f},{.024f,.316f,.019f},i%4?face:dark);
    console({1.82f,1.105f,-9.362f},PI-.26f,key,.82f);
    cup({1.203f,1.105f,-9.57f});
    if(type==DINER){for(int i=0;i<5;i++)cup({-2.52f+i*.21f,1.105f,-9.5f});}
    else if(type==GREENHOUSE||type==LOUNGE)plant({-2.31f,1.108f,-9.456f},.39f,0x6bb562);
    else console({-1.82f,1.105f,-9.65f},.25f,accent,.82f);
    marquee();
    for(float side:{-1.f,1.f}){
      pendant({side*2.15f,3.28f,-9.5f});
      for(float z:{-10.87f,10.87f}){
        if(type==DINER||type==ARCADE||type==GYM||type==WORKSHOP)break;
        plant({side*8.92f,0,z},1.42f,side>0?0x4c9d63:0x398665);
      }
    }
  }
  void plant(vec3 p,float k,unsigned col){
    if(p.y<.1f)block(p.x,p.z,.493f*k,.493f*k);
    auto h=[&](float v){return vec3{0,k*v,0};};
    m.st=type==GREENHOUSE?plank(0xb16a49):alloy(0x788988);
    m.cyl(p,p+h(.71f),k*.296f,k*.475f,18);
    round(p+h(.682f),.048f*k,.49f*k,brass,18);
    round(p+h(.741f),.03f*k,.445f*k,S(0x351e15),18);
    // Each frond is a bent, creased ribbon with a visible midrib.
    int n=k>1?24:12;
    for(int i=0;i<n;i++){
      float a=TAU*i*.381966f,top=k*rng.r(.79f,1.79f),span=k*rng.r(.35f,.805f);
      vec3 f=yawDir(a),r=yawDir(a+PI*.5f),q=p+h(.77f)+f*(k*.103f);
      auto stem=[&](float v){return q+f*(span*v)+vec3{0,top*(1.71f*v-.78f*v*v*v),0};};
      rod(q,stem(.32f),.012f*k,soft(0x357d41),6);
      m.st=S(rgb(col)*rng.r(.63f,1.19f),M_PLAIN,.48f);
      for(float s:{-1.f,1.f})for(int j=0;j<6;j++){
        float a=.27f+j*.12f,b=a+.12f;
        auto at=[&](float t){return stem(t)+(r*s-vec3{0,.49f,0})*(k*.117f*sinf((t-.257f)*4.196f));};
        m.quad(stem(a),at(a),at(b),stem(b));
        m.quad(stem(b),at(b),at(a),stem(a));
      }
    }
  }
  void exchange(){
    for(float side:{-1.f,1.f}){
      for(int k=0;k<4;k++){
        float z=k*4.83f-6;
        float x=5.37f*side;
        block(x,z,2.644f,.69f);
        box({x,.357f,z},{2.54f,.357f,.52f},dark,.052f);
        box({x,.747f,z},{2.649f,.06f,.69f},brass,.037f);
        box({x,.798f,z},{2.6f,.027f,.65f},black,.023f);
        for(int i=-1;i<=1;i++){
          console({x+1.54f*i,.825f,z-.19f},i*.152f,i%2?key:accent);
          float xx=x+1.54f*i;
          block(xx,z+1.17f,.405f,.41f);
          round({xx,.246f,z+1.16f},.226f,.068f,chrome);
          round({xx,.049f,z+1.16f},.043f,.35f,black);
          box({xx,.495f,z+1.16f},{.361f,.068f,.33f},soft(0x362a33),.044f);
          box({xx,.831f,z+1.48f},{.349f,.42f,.069f},soft(0x473842),.059f);
        }
      }
      // Fluted columns and market close boards line both walls.
      for(float z:{-7.64f,0.f,7.64f}){
        float x=side*9.711f;
        block(x,z,.715f,.715f);
        round({x,3.658f,z},3.66f,.535f,alloy(0x403843));
        for(int j=0;j<16;j++){
          vec3 q=vec3{x,0,z}+yawDir(j*TAU/16)*.536f;
          rod(q,q+vec3{0,7.3f,0},.034f,brass,8);
        }
        for(float y:{.16f,.413f,6.712f,7.f})round({x,y,z},.072f,.71f,brass);
      }
      for(float z:{-3.815f,3.815f}){
        box({side*10.48f,3.77f,z},{.13f,2.196f,3.07f},brass,.058f);
        box({side*10.305f,3.77f,z},{.089f,2.11f,3.021f},black);
        for(int i=0;i<10;i++)for(int j=0;j<5;j++){
          float q=i*.383f+2.036f,p=z+j*1.149f-2.647f;
          for(int k=0;k<6;k++){
            float y=.029f+rng.r(.012f,.056f);
            box({side*10.204f,q,p+k*.13f},{.021f,y,.037f},emit(j>2?(i%2?0xd4f75d:0xff6234):0x9de8ef,.145f));
          }
        }
      }
    }
    // Suspended three-tier ticker.
    for(float x:{-3.74f,3.74f})rod({x,4.86f,-3.39f},{x,7.51f,-3.39f},.037f,brass);
    box({0,5.51f,-3.39f},{4.14f,.991f,.389f},brass,.068f);
    for(float side:{-1.f,1.f})box({0,5.51f,-3.39f+.411f*side},{4.046f,.928f,.039f},black);
    for(float x:{-1.4f,1.4f})box({x,.009f,0},{.02f,.008f,13.54f},brass);
  }
  void ticker(float t){
    if(LC::broker)callTicker();
    for(int i=0;i<54;i++){
      float x=(i-26.5f)*.141f,y=5.4f+.32f*sinf(i*.24f+t)+.141f*cosf(.631f*i-t*2.5f);
      bool rise=cosf(i*.24f+t)>.15f;
      for(float s:{-1.f,1.f}){
        Finish f=emit(rise?0x45ffb3:0xff6231,.34f);
        box({x,y,-3.39f+s*.464f},{.038f,.099f+.062f*sinf(i*1.679f+t),.014f},f);
        box({x,y,-3.39f+s*.461f},{.009f,.261f,.011f},f);
        if(!LC::broker)box({x,6.18f,-3.39f+s*.467f},{.042f,.033f,.011f},emit(i%8?key:accent,.27f));
      }
    }
  }
  void stacks(float x,float z){
    block(x,z,.34f,1.923f);
    box({x,1.612f,z},{.286f,1.61f,1.9f},plank(0x5e3b2b));
    for(int i=0;i<6;i++){
      float y=.152f+i*.518f;
      box({x,y,z},{.35f,.049f,1.926f},plank(0xa66e41));
      for(int h=-15;h<=15;h++){
        float a=rng.r(.117f,.197f);
        box({x*.993f,y+a+.049f,z+h*.114f},{.261f,a,.05f},
          soft(h%4?i%2?0xb54b37:0xbda667:h%3?0x475e51:0x4a6179));
      }
    }
  }
  void lounge(){
    for(float s:{-1.f,1.f}){
      for(float z:{-4.58f,2.33f,9.12f}){
        float x=6.49f*s;
        box({x,.012f,z},{3.734f,.011f,2.568f},soft(0x5a3035));
        for(float a:{-1.f,1.f})box({x,.025f,z+a*2.312f},{3.57f,.005f,.039f},soft(0xe7b47e));
        sofa(x+s*1.29f,z,2.02f,-s,s>0?0xae5931:0x527265);
        lowTable(x-s*.56f,z);
        pendant({x,2.74f,z});
        stacks(s*10.12f,z);
        plant({s*3.71f,0,z-1.95f},.89f,0x4a8f5d);
        // Task lamp with a fabric shade and triple stem.
        float xx=x+s*.67f,zz=z+1.98f;
        block(xx,zz,.221f,.221f);
        round({xx,.036f,zz},.03f,.216f,brass);
        rod({xx,.05f,zz},{xx,1.815f,zz},.026f,brass);
        m.st=emit(0xffb966,.34f);m.cyl({xx,1.62f,zz},{xx,2.013f,zz},.349f,.24f,24);
        light({xx,1.645f,zz},0xffb657,2.39f,3.15f);
      }
      box({s*6.79f,2.08f,-13.29f},{2.55f,1.49f,.137f},black);
      for(int i=0;i<19;i++){
        float h=rng.r(.14f,1.11f);
        box({s*6.79f+(i-9)*.26f,.72f+h,-13.13f},{.117f,h,.035f},alloy());
        for(float y=.85f;y<.64f+h*2;y+=.18f)if(rng.f()<.54f)
          box({s*6.79f+(i-9)*.26f,y,-13.083f},{.088f,.024f,.021f},emit(i%3?accent:key,.197f));
      }
    }
  }
  void cabinet(float x,float z,float a,int n,float t,bool moving){
    mat4 old=m.X;m.X=mAt({x,0,z},a);
    unsigned c=n%3==0?0xf562b2:n%3==1?0xffbe38:0x42c7ff;
    if(!moving){
      block(x,z,.574f,.566f);
      box({0,.496f,0},{.503f,.496f,.41f},dark,.053f);
      for(float s:{-1.f,1.f}){
        box({s*.495f,1.43f,-.176f},{.045f,.824f,.272f},alloy(c),.033f);
        box({s*.493f,1.503f,.109f},{.036f,.615f,.023f},emit(c,.29f));
        box({s*.28f,.61f,.419f},{.059f,.114f,.02f},black);
        box({s*.28f,.657f,.441f},{.032f,.009f,.003f},emit(0xff8536));
      }
      box({0,1.5f,-.202f},{.453f,.621f,.21f},black);
      box({0,1.546f,.042f},{.428f,.381f,.056f},alloy(0x041029),.043f);
      box({0,2.115f,-.058f},{.54f,.156f,.414f},alloy(c),.039f);
      box({0,2.122f,.357f},{.454f,.083f,.012f},emit(c,.34f));
      for(int i=-4;i<=4;i++)box({i*.088f,2.123f,.376f},{.021f,.046f,.014f},i%3?black:emit(0xfaf2d8));
      box({0,.994f,.284f},{.534f,.092f,.279f},black,.035f);
      rod({-.251f,1.055f,.32f},{-.251f,1.209f,.32f},.021f,chrome);
      oval({-.251f,1.205f,.32f},{.061f,.061f,.061f},alloy(0xff5032));
      for(int i=0;i<3;i++)round({.098f+.102f*i,1.096f,.32f},.016f,.038f,emit(i%2?key:c,.27f),9);
    }else{
      for(int j=0;j<5;j++){
        float a=t*(1+j*.14f)+j*2+n*.78f;
        box({.309f*sinf(a),1.565f+.212f*cosf(a*1.21f),.106f},{.047f,.035f,.008f},emit(j%2?c:0xffefad,.41f));
      }
      box({.285f*sinf(t*2+n),1.227f,.106f},{.094f,.018f,.008f},emit(key,.54f));
      for(int i=-3;i<=3;i++)box({i*.107f,1.855f,.106f},{.036f,.012f,.007f},emit(c,.281f));
    }
    m.X=old;
  }
  void arcade(float t,bool moving){
    for(float s:{-1.f,1.f}){
      for(int j=0;j<12;j++)cabinet(s*9.68f,j*1.41f-7.31f,s*PI*.5f,j,t,moving);
      for(int j=0;j<6;j++)cabinet(s*(3.25f+j%3*1.43f),j<3?-5.81f:6.42f,0,j,t,moving);
      if(!moving){
        for(float z:{-5.73f,6.51f}){
          light({4.69f*s,2.3f,z+.91f},s<0?key:accent,2.7f,4.6f,{1.71f,0,0});
          box({4.68f*s,2.54f,z},{2.12f,.081f,.34f},black);
          box({4.68f*s,2.523f,z+.356f},{2.11f,.037f,.014f},emit(accent));
        }
        // Low-sided hover hockey tables. Ends taper towards the scoring slots.
        float x=s*5.31f;block(x,.61f,1.279f,2.103f);
        box({x,.46f,.61f},{1.091f,.45f,1.87f},black,.107f);
        box({x,.939f,.61f},{1.247f,.062f,2.074f},alloy(0x29899a,.133f),.037f);
        arc({x,1.007f,.61f},{.408f,0,0},{0,0,.408f},.012f,emit(0xc9ffec,.31f));
        for(float d:{-1.f,1.f}){
          box({x+d*1.208f,1.073f,.61f},{.051f,.075f,2.11f},emit(d>0?key:accent,.29f));
          for(float q:{-1.f,1.f})box({x+.838f*q,1.055f,.61f+d*2.049f},{.374f,.051f,.07f},dark);
          round({x+d*.16f,1.048f,.61f+1.484f*d},.042f,.133f,alloy(d>0?key:accent));
          round({x+d*.16f,1.125f,.61f+1.484f*d},.073f,.061f,alloy(d>0?key:accent));
        }
        round({x+.245f,1.028f,.493f},.023f,.082f,black);
        for(int k=0;k<5;k++)rod({s*(2.84f+k*1.28f),6.31f,-10.51f},{s*(2.84f+k*1.28f),6.31f,11.58f},.029f,emit(k%2?key:accent,.39f));
      }
    }
  }
  void diner(){
    bar();
    if(waterfront){
      for(int i=-2;i<=2;i++){
        float z=i*4.6f+1;
        arc({-10.53f,2.4f,z},{0,0,1.67f},{0,1.67f,0},.123f,brass);
        arc({-10.44f,2.4f,z},{0,0,1.57f},{0,1.57f,0},.03f,emit(key,.39f));
        for(int j=0;j<3;j++)
          rod({-10.41f,2.2f+.25f*j,z-1.6f},{-10.41f,2.2f+.25f*j,z+1.6f},.022f,brass);
      }
    }
    for(float z:{-8.06f,-3.35f,1.36f,6.07f,10.78f}){
      float x=-7.72f;
      for(float d:{-1.f,1.f}){
        float zz=z+d*1.244f;
        block(x,zz,2.085f,.437f);
        box({x,.253f,zz},{2.064f,.247f,.423f},alloy(waterfront?0x1f5953:0xa6242a),.047f);
        box({x,.501f,zz},{2.064f,.084f,.435f},soft(waterfront?0x158682:0xcf353b),.076f);
        box({x,.891f,zz+d*.323f},{2.089f,.434f,.116f},soft(waterfront?0x176c69:0xb52630),.082f);
        rod({x-2.052f,1.31f,zz+d*.324f},{x+2.052f,1.31f,zz+d*.324f},.038f,chrome);
      }
      block(x,z,1.897f,.643f);
      box({x,.803f,z},{1.911f,.059f,.637f},chrome,.055f);
      box({x,.868f,z},{1.849f,.022f,.593f},S(0xffe1ae,M_PAINT,.29f),.016f);
      for(float d:{-1.f,1.f}){
        round({x+d*1.168f,.398f,z},.399f,.072f,chrome);
        round({x+d*1.168f,.041f,z},.042f,.301f,black);
        cup({x+d*.965f,.891f,z+.391f*d});
        round({x+d*.546f,.904f,z+.198f*d},.013f,.18f,S(0xfffaeb,M_PAINT));
      }
      bottle({x,.89f,z},0xd32627);bottle({x,.89f,z+.18f},0xf7b02c,.82f);
      pendant({x,2.554f,z});
    }
    if(!waterfront)for(int i=0;i<17;i++)for(int j=0;j<17;j++)if((i+j)%2)
      box({-3.53f+i*.437f,.004f,-5.84f+j*.837f},{.218f,.003f,.418f},alloy(0x33404a));
    for(float s:{-1.f,1.f}){
      rod({s*4.01f,4.55f,-11.03f},{s*4.01f,4.55f,12.41f},.056f,emit(key,.56f));
      rod({s*4.01f,4.34f,-11.03f},{s*4.01f,4.34f,12.41f},.036f,emit(accent,.39f));
    }
    for(int j=0;j<3;j++){
      float x=5.697f+j*1.33f;
      block(x,10.71f,.633f,.584f);
      box({x,1.375f,10.71f},{.621f,1.365f,.572f},alloy(j%2?0xb7283a:0x368d9a),.06f);
      box({x,1.546f,10.124f},{.521f,1.037f,.064f},black);
      for(int n=0;n<5;n++){
        box({x,.581f+n*.389f,10.026f},{.463f,.01f,.023f},emit(key,.19f));
        for(int i=0;i<5;i++)bottle({x-.37f+i*.175f,.59f+n*.389f,10.031f},(i+n)%2?0xcf4f24:0x32b273,.877f);
      }
    }
  }
  void gym(){
    // Raised boxing ring and padded ropes.
    float x=-5.97f,z=-1.24f;
    block(x,z,3.54f,3.54f);
    box({x,.35f,z},{3.49f,.342f,3.49f},soft(0x223b68),.054f);
    box({x,.714f,z},{3.46f,.022f,3.46f},soft(0xa6c8d1));
    arc({x,.741f,z},{1.13f,0,0},{0,0,1.13f},.018f,soft(0xb52735));
    for(float s:{-1.f,1.f}){
      for(float d:{-1.f,1.f}){
        round({x+s*3.32f,1.46f,z+d*3.32f},.827f,.109f,alloy());
        box({x+s*3.25f,1.61f,z+d*3.25f},{.145f,.538f,.145f},soft(s==d?0x1854be:0xc92536),.086f);
      }
      for(int j=0;j<4;j++){
        float y=1.054f+.294f*j;
        auto f=soft(j<1?0x215fc4:j>2?0xce253a:0xe9eff5);
        rod({x-3.32f,y,z+s*3.32f},{x+3.32f,y,z+s*3.32f},.041f,f);
        rod({x+s*3.32f,y,z-3.32f},{x+s*3.32f,y,z+3.32f},.041f,f);
      }
      if(s>0)for(int j=0;j<6;j++){
        float zz=-6.f+3.33f*j;
        block(9.4f,zz,.488f,.488f);
        round({9.4f,1.62f,zz},.831f,.379f,soft(j%2?0x993443:0x233145));
        for(float d:{-1.f,1.f}){
          round({9.4f,1.62f+d*.678f,zz},.046f,.385f,soft(0xe4cdb0));
          rod({9.4f+d*.296f,2.426f,zz},{9.4f,3.11f,zz},.024f,chrome);
        }
        rod({9.4f,3.09f,zz},{9.4f,7.36f,zz},.021f,chrome);
      }
      rod({x+s*3.35f,4.59f,z-3.35f},{x+s*3.35f,4.59f,z+3.35f},.046f,emit(0xe2ffff));
      rod({x-3.35f,4.59f,z+s*3.35f},{x+3.35f,4.59f,z+s*3.35f},.046f,emit(0xe2ffff));
      for(float d:{-1.f,1.f})rod({x+s*3.35f,4.59f,z+d*3.35f},{x+s*3.35f,7.39f,z+d*3.35f},.026f,alloy());
    }
    light({x,4.14f,z},0xd2ebff,7,6,{1.9f,0,0});
    for(float zz:{-6.f,-.97f,4.06f,9.09f}){
      block(5.18f,zz,1.79f,1.378f);
      box({5.18f,.011f,zz},{2.07f,.01f,1.56f},S(0x343038,M_RUBBER));
      box({5.18f,.471f,zz},{.32f,.11f,1.081f},soft(0x263346),.081f);
      rod({3.524f,1.31f,zz-.584f},{6.836f,1.31f,zz-.584f},.035f,chrome);
      for(float d:{-1.f,1.f}){
        box({5.18f+d*.793f,.712f,zz-.581f},{.061f,.697f,.066f},alloy());
        box({5.18f,.238f,zz+d*.806f},{.45f,.229f,.055f},dark);
        for(int i=0;i<4;i++){
          vec3 a{5.18f+d*(1.17f+i*.092f),1.31f,zz-.584f};
          rod(a,a+vec3{d*.079f,0,0},.325f-i*.018f,i==0?alloy(0xbd3339):black,18);
        }
      }
    }
    for(float xx:{-8.f,-5.7f,-3.4f}){
      block(xx,7.68f,.771f,1.52f);
      box({xx,.194f,7.68f},{.757f,.189f,1.49f},dark,.082f);
      box({xx,.389f,7.68f},{.565f,.015f,1.371f},black);
      for(float d:{-1.f,1.f})rod({xx+d*.669f,.294f,6.39f},{xx+d*.669f,1.38f,6.78f},.043f,chrome);
      box({xx,1.379f,6.78f},{.71f,.112f,.139f},black,.046f);
      box({xx,1.392f,6.921f},{.31f,.071f,.007f},emit(accent,.281f));
    }
  }
  void gallery(float t,bool animate){
    for(float s:{-1.f,1.f})for(int i=0;i<4;i++){
      float x=s*5.58f,z=-6.414f+i*5.41f;
      unsigned c=(s<0)==(i%2!=0)?key:accent;
      if(!animate){
        block(x,z,1.09f,1.09f);
        box({x,.405f,z},{.96f,.398f,.96f},S(0xfaf1d6,M_STONE,.278f),.044f);
        box({x,.809f,z},{.914f,.028f,.914f},emit(c,.219f));
        box({x-s*.98f,.58f,z},{.031f,.113f,.286f},brass);
        rod({x,6.62f,z},{x,7.549f,z},.046f,black);
        round({x,6.51f,z},.21f,.211f,dark);
        lamps.push_back({{x,6.21f,z},rgb(c)*12.f,9,{0,-1,0},.917f});
        box({s*10.47f,3.055f,z},{.093f,2.31f,1.84f},black);
        box({s*10.361f,3.055f,z},{.041f,2.248f,1.78f},alloy(0x536d78));
        for(int j=1;j<=6;j++){
          float r=.218f*j,a=i*1.52f+j*.14f;
          arc({s*10.276f,3.055f,z},{0,r*cosf(a),r*sinf(a)},{0,-r*sinf(a),r*cosf(a)},.029f,emit(j%2?c:0xffe6c6,.187f),4.79f,23);
        }
      }else{
        vec3 p{x,2.28f+.153f*sinf(t+i),z};
        float a=t*.381f+i*1.137f;
        for(int j=0;j<3;j++){
          vec3 b=yawDir(a+j*1.13f);
          arc(p,b*(1.06f-.189f*j),{0,1.232f-.175f*j,0},.043f,j==1?emit(c,.322f):brass,TAU,22);
        }
        oval(p,{.442f,.449f,.442f},i%2?alloy(0xd0eef9,.082f):alloy(0xc78236,.095f),21);
      }
    }
  }
  void workshop(){
    for(float s:{-1.f,1.f}){
      float x=s*5.879f;
      block(x,-.45f,1.873f,3.11f);
      for(float d:{-1.f,1.f}){
        float xx=x+d*.81f;
        box({xx,1.122f,-.45f},{.304f,.125f,2.759f},alloy(0xe8a433));
        box({xx,.107f,-.45f},{.337f,.107f,2.688f},dark);
        rod({xx,.16f,-2.61f},{xx,1.061f,1.71f},.09f,chrome);
        rod({xx,.16f,1.71f},{xx,1.061f,-2.61f},.09f,chrome);
        box({x+1.559f*d,2.111f,-.45f},{.173f,2.101f,.271f},alloy(0xe49d2f));
        box({x+1.559f*d,2.166f,-.159f},{.067f,1.35f,.036f},emit(0xffcc66,.44f));
        rod({x+1.651f*d,4.66f,-3.17f},{x+1.651f*d,4.66f,2.49f},.059f,emit(0xebfaff,.68f));
        for(float z:{-3.17f,2.49f})rod({x+1.65f*d,4.65f,z},{x+1.65f*d,7.63f,z},.031f,black);
      }
      light({x,4.19f,-.45f},0xe4f6ff,5,6.71f,{0,0,2.11f});
      for(float z:{-7.5f,6.31f,10.36f}){
        block(x,z,1.361f,.527f);
        box({x,.58f,z},{1.35f,.569f,.503f},alloy(0xb62226),.072f);
        box({x,1.152f,z},{1.378f,.029f,.528f},alloy());
        for(int i=0;i<6;i++)box({x,.214f+.132f*i,z+.528f},{1.231f,.022f,.041f},chrome);
        box({x,1.864f,z-.414f},{1.33f,.684f,.069f},dark);
        for(int i=0;i<12;i++){
          float xx=x+(i-5.5f)*.194f;
          rod({xx,1.684f,z-.296f},{xx,2.179f-i*.026f,z-.296f},.025f,chrome);
          arc({xx,1.625f,z-.296f},{0,.061f,0},{.057f,0,0},.017f,chrome,TAU,9);
        }
        box({x,2.546f,z-.284f},{1.346f,.029f,.125f},emit(0xe4f0ff,.42f));
      }
      for(int i=0;i<6;i++){
        float z=i*2.35f-6.144f;
        block(9.643f*s,z,.574f,.574f);
        for(int j=0;j<3+i%3;j++){
          float y=.146f+.303f*j;
          round({9.643f*s,y,z},.144f,.559f,S(0x242631,M_RUBBER),24);
          round({9.643f*s,y+.143f,z},.007f,.364f,alloy(),21);
        }
      }
    }
  }
  void displays(){
    for(float s:{-1.f,1.f}){
      int k=s>0?VK_SPORT:VK_NSX;
      auto &lot=carArt.lod[k][0];
      float lift=1.258f+axleOf(k,false).R-CarArt::hub(k,0,SUSP_REST).y;
      mat4 x=mAt({s*5.879f,lift,-.45f},PI*.5f);
      R.inst(&lot.whole,x,s>0?vec4{.99f,.208f,.092f,1}:vec4{.209f,.52f,.87f,1});
      if(lot.glass.n)R.inst(&lot.glass,x);
      for(int i=0;i<4;i++){
        mat4 pose=x*mTrans(CarArt::hub(k,i,SUSP_REST))*mQuat(i&1?quat():qaxis({0,1,0},PI));
        R.inst(&carArt.wheel[k][0][0],pose);
      }
    }
  }
  void greenhouse(){
    for(float s:{-1.f,1.f}){
      for(int i=0;i<4;i++){
        float x=5.56f*s,z=-6.53f+i*5.61f;
        block(x,z,2.276f,1.523f);
        box({x,.367f,z},{2.246f,.36f,1.508f},alloy(0x326255),.122f);
        box({x,.728f,z},{2.16f,.068f,1.427f},S(0x453924));
        box({x,.249f,z},{2.26f,.046f,1.511f},emit(key,.18f));
        plant({x,.799f,z},1.63f,0x597c31);
        for(float d:{-1.f,1.f})for(float a:{-1.f,1.f}){
          plant({x+1.391f*d,.798f,z+.746f*a},rng.r(.63f,.909f),d==a?0x7dc86f:0x389466);
          rod({x+d*2.02f,.73f,z+a*1.322f},{x+d*2.02f,4.55f,z+a*1.322f},.045f,chrome);
          rod({x+d*2.02f,4.55f,z+a*1.322f},{x,5.49f,z+a*1.322f},.055f,chrome);
        }
        for(float d:{-1.f,1.f})rod({x-2.016f,4.51f,z+d*1.32f},{x+2.016f,4.51f,z+d*1.32f},.046f,emit(0xc2ffe5,.58f));
        light({x,4.404f,z},0xd8ffd6,5.6f,6,{1.64f,0,0});
      }
      for(int i=0;i<9;i++){
        float z=i*2.14f-8.28f;
        plant({9.66f*s,0,z},1.499f,0x299263);
        rod({9.66f*s,5.26f,z},{9.66f*s,7.261f,z},.022f,chrome);
        plant({9.66f*s,4.89f,z},.781f,0x619c52);
      }
      for(int i=0;i<6;i++){
        float z=i*3.71f-8.23f;
        rod({s*2.642f,0,z},{s*2.642f,3.99f,z},.082f,alloy(0x2d5949));
        block(s*2.642f,z,.105f,.105f);
        if(s<0)arc({0,3.97f,z},{2.642f,0,0},{0,2.142f,0},.107f,alloy(0x2d5949),PI,26);
        else arc({0,3.97f,z},{2.531f,0,0},{0,2.036f,0},.038f,emit(0xffe69f,.36f),PI,26);
      }
    }
  }
  // Last Call -- local-space moving props. Model and collision remain those of
  // the public room. These pieces draw only into the current frame's actor MB.
  static constexpr unsigned callGold=0xffab2b,callBlue=0x18b6ff;
  void callLight(vec3 p,unsigned c,float strength,float range,vec3 tube={}){
    R.lights.push_back(fixture(p,c,strength,range,tube,.095f));
  }
  void callSeal(vec3 p,vec3 right,vec3 up,float r,float light){
    Finish gold=emit(callGold,light),blue=emit(callBlue,light);
    rod(p-right+up,p+right+up,r,gold,7);rod(p-right-up,p+right-up,r,blue,7);
    rod(p-right+up,p+right-up,r*.86f,gold,7);rod(p+right+up,p-right-up,r*.86f,blue,7);
  }
  void callGlyph(vec3 p,const View &cam,float t){
    // Draw real geometry in the depth pass. It never projects through
    // characters, walls or machinery like an always-on-screen waypoint.
    vec3 d=flat(cam.eye-p);float range=len(d);
    if(range<.035f||range>10.f||dot(cam.at-cam.eye,p-cam.eye)<0)return;
    d=norm(d);
    float pulse=.5f+.5f*sinf(t*3.35f),power=(.31f+.24f*pulse)*smooth(0.f,1.f,10.f-range);
    float size=.083f+.007f*range+.011f*pulse;
    vec3 x{d.z*size,0,-d.x*size},y{0,size,0};
    p.y+=.018f*sinf(t*2.35f);
    callSeal(p,x*.68f,y*.96f,size*.102f,power);
    for(float side:{-1.f,1.f}){
      arc(p,x*(side*1.52f),y*(side*1.52f),size*.056f,emit(side<0?callBlue:callGold,power),PI*.411f,10);
      rod(p+x*(1.9f*side),p+x*((2.04f+.51f*pulse)*side),.005f,emit(0xfffada,power),6);
    }
    oval(p,{.022f,.022f,.022f},emit(0xffffef,power*1.1f),7);
  }
  void callLedger(vec3 p,int filled,int held,bool lens,float t){
    Finish hide=S(0x18131a,M_PLAIN,.39f),leaf=S(0xc9a870,M_PLAIN,.5f),inkBlue=alloy(0x111823,.35f);
    box(p+vec3{0,.016f,0},{.495f,.016f,.326f},hide,.014f);
    for(float s:{-1.f,1.f}){
      vec3 a=p+vec3{s*.244f,0,0};
      box(a+vec3{0,.052f,0},{.224f,.024f,.301f},leaf,.01f);
      for(int k=0;k<4;k++)box(a+vec3{0,.035f+k*.009f,.302f},{.216f,.0009f,.001f},brass);
      box(a+vec3{0,.081f,0},{.225f,.009f,.301f},hide,.008f);
      box(a+vec3{0,.091f,0},{.209f,.002f,.283f},brass);
      box(a+vec3{0,.094f,0},{.203f,.002f,.277f},inkBlue);
      for(float z:{-1.f,1.f}){
        vec3 corner=p+vec3{s*.473f,.022f,z*.301f};
        box(corner,{.025f,.024f,.028f},brass,.008f);
        vec3 stud=a+vec3{s*.187f,.098f,z*.259f};
        round(stud,.0028f,.008f,brass,12);
        rod(stud,stud-vec3{.07f*s,0,0},.0017f,brass,5);
        rod(stud,stud-vec3{0,0,.068f*z},.0017f,brass,5);
      }
      for(int k=0;k<35;k++){
        float z=(k-17)*.014f;
        box(a+vec3{.13f*s,.097f,z},{.017f+(k%5==2?.019f:.003f),.001f,.001f},brass);
      }
      // A leather strap, two press studs, gilded edges and a fabric bookmark.
      box(p+vec3{s*.475f,.056f,0},{.031f,.024f,.044f},hide,.009f);
      round(p+vec3{s*.486f,.082f,0},.003f,.012f,brass,12);
    }
    box(p+vec3{.315f,.042f,.336f},{.017f,.001f,.041f},soft(0x9a2937));
    rod(p+vec3{0,.077f,-.32f},p+vec3{0,.077f,.32f},.031f,hide,16);
    for(float z:{-.29f,-.26f,-.14f,.14f,.26f,.29f})
      rod(p+vec3{0,.077f,z-.006f},p+vec3{0,.077f,z+.006f},.033f,brass,14);
    callSeal(p+vec3{0,.111f,0},{.029f,0,0},{0,0,.045f},.003f,.31f);
    for(int i=0;i<6;i++){
      float side=i%2?1.f:-1.f;
      vec3 a=p+vec3{side*.203f,.097f,(i/2-1)*.178f};
      round(a,.003f,.078f,brass,28);round(a+vec3{0,.004f,0},.003f,.071f,black,28);
      arc(a+vec3{0,.008f,0},{.059f,0,0},{0,0,.059f},.0017f,dark,TAU,22);
      if(i<filled){
        vec3 q=a+vec3{0,.017f,0};
        round(q,.012f,.064f,alloy(0x161923,.24f),28);
        round(q+vec3{0,.006f,0},.003f,.065f,emit(GANG_COL[i],.8f),28);
        arc(q+vec3{0,.012f,0},{.056f,0,0},{0,0,.056f},.0032f,emit(GANG_COL[i],.79f),TAU,25);
        float start=-.0055f*i;
        for(int k=0;k<=i;k++)box(q+vec3{start+k*.011f,.013f,0},{.003f,.002f,.014f},emit(GANG_COL[i],.45f));
        callLight(q+vec3{0,.048f,0},GANG_COL[i],.045f,.24f);
      }else if(lens){
        float pulse=.36f+.25f*cosf(3.1f*t-.91f*i);
        callSeal(a+vec3{0,.014f,0},{.018f,0,0},{0,0,.026f},.0027f,pulse);
        if(i==filled)arc(a+vec3{0,.01f,0},{.061f,0,0},{0,0,.061f},.0027f,emit(callGold,pulse),TAU,24);
      }
    }
    for(int i=filled;i<held;i++){
      vec3 q=p+vec3{-.64f,.018f+.026f*(i-filled),.16f};
      round(q,.012f,.066f,black);round(q,.004f,.067f,emit(GANG_COL[i],.58f));
    }
  }
  void callCabinet(float open,int points,int streak,float t){
    vec3 p{-3.25f,0,6.42f};
    Finish ghost=emit(callBlue,.63f),gold=emit(callGold,.57f);
    box(p+vec3{0,2.38f,.402f},{.55f,.278f,.056f},black,.026f);
    for(float s:{-1.f,1.f}){
      box(p+vec3{s*.504f,2.38f,.463f},{.009f,.222f,.012f},ghost);
      box(p+vec3{s*.425f,1.56f,.127f},{.012f,.381f,.009f},gold);
      box(p+vec3{s*.413f,.72f,.433f},{.012f,.209f,.014f},ghost);
    }
    // A real seven-segment marquee displays the score above the CRT.
    int digit[10]={63,6,91,79,102,109,125,7,127,111};
    for(int i=0;i<3;i++){
      vec3 q=p+vec3{.226f*(1-i),2.404f,.468f};
      int mask=digit[points%10];points/=10;
      for(int j=0;j<7;j++){
        bool horizontal=j==0||j==3||j==6;
        float x=horizontal?0.f:j<=2?.072f:-.072f;
        float y=j==0?.14f:j==3?-.14f:j==6?0.f:j==1||j==5?.07f:-.07f;
        box(q+vec3{x,y,0},horizontal?vec3{.064f,.012f,.008f}:vec3{.012f,.057f,.008f},mask&(1<<j)?ghost:dark);
      }
      box(q+vec3{0,-.214f,0},{.094f,.013f,.009f},streak>=3-i?gold:dark);
    }
    box(p+vec3{0,1.55f,.138f},{.399f,.356f,.009f},alloy(0x080f26,.25f));
    int pixels[]={56,124,254,214,254,254,170};
    for(int i=0;i<7;i++)for(int j=0;j<8;j++)if(pixels[i]&(1<<j))
      box(p+vec3{.054f*(j-4),1.566f+.052f*(3-i)+.041f*sinf(4*t),.156f},{.025f,.024f,.005f},open>.01f?gold:ghost);
    float z=.444f+.394f*smooth(0.f,1.f,open);
    box(p+vec3{0,.745f,.433f},{.281f,.091f,.016f},black);
    box(p+vec3{0,.693f,z-.191f},{.252f,.018f,.197f},dark,.009f);
    box(p+vec3{0,.751f,z},{.259f,.069f,.019f},black,.009f);
    box(p+vec3{0,.764f,z+.023f},{.152f,.009f,.005f},open>.01f?gold:ghost);
    if(open>.01f){
      vec3 a=p+vec3{0,.723f,z-.155f};
      round(a,.014f,.098f,brass);round(a+vec3{0,.015f,0},.003f,.087f,black);
      arc(a+vec3{0,.021f,0},{.077f,0,0},{0,0,.077f},.007f,ghost,TAU,20);
      callSeal(a+vec3{0,.023f,0},{.022f,0,0},{0,0,.032f},.004f,.61f);
      callLight(a+vec3{0,.104f,0},callGold,.54f,.69f);
    }
    callLight(p+vec3{0,2.43f,.65f},callBlue,1.21f,2.24f);
  }
  void callCase(vec3 p,bool frozen){
    Finish lid=alloy(frozen?0xceeaf0:0x38182c,.24f),rim=frozen?chrome:brass;
    Finish band=emit(frozen?callBlue:0xff69b1,.56f);
    box(p,{.239f,.119f,.37f},black,.032f);
    box(p+vec3{0,.027f,0},{.242f,.023f,.371f},band,.014f);
    box(p+vec3{0,.068f,0},{.241f,.049f,.371f},lid,.023f);
    for(float d:{-1.f,1.f}){
      box(p+vec3{0,0,d*.268f},{.249f,.125f,.032f},rim,.016f);
      box(p+vec3{d*.244f,-.008f,0},{.014f,.034f,.112f},rim,.012f);
      box(p+vec3{d*.261f,-.012f,0},{.008f,.009f,.074f},band);
    }
    for(int j=-3;j<=3;j++)box(p+vec3{0,.123f,j*.045f},{.138f,.005f,.011f},dark);
    callLight(p+vec3{0,.32f,0},frozen?callBlue:0xff569e,.46f,1.55f);
  }
  void callFreezer(float open,float t){
    const vec3 p{9.98f,0,6.77f};
    Finish ice=emit(callBlue,.71f);
    box(p+vec3{.484f,1.54f,0},{.083f,1.535f,.996f},dark);
    for(float d:{-1.f,1.f}){
      box(p+vec3{0,1.58f,d*.976f},{.371f,1.58f,.096f},chrome,.031f);
      box(p+vec3{-.373f,1.53f,d*.948f},{.023f,1.45f,.019f},ice);
      for(int i=0;i<6;i++)box(p+vec3{-.379f,.357f+i*.41f,d*.98f},{.024f,.071f,.081f},black);
    }
    box(p+vec3{0,3.09f,0},{.383f,.171f,1.052f},black,.026f);
    for(int i=-4;i<=4;i++)box(p+vec3{-.391f,3.1f,i*.151f},{.011f,.062f,.044f},i%3?ice:chrome);
    box(p+vec3{.048f,.45f,0},{.341f,.45f,.905f},black,.032f);
    box(p+vec3{.047f,.914f,0},{.337f,.026f,.884f},ice);
    callCase(p+vec3{.047f,1.061f,0},true);
    for(int i=0;i<14;i++){
      float y=.127f+i*.206f+2.864f*smooth(0.f,1.f,open);if(y>3.f)break;
      box(p+vec3{-.309f,y,0},{.049f,.101f,.872f},alloy(i%3?0x536985:0x43516b),.017f);
      box(p+vec3{-.364f,y+.077f,0},{.007f,.007f,.77f},black);
    }
    if(open<.51f){
      vec3 q=p+vec3{-.373f,1.46f+2.864f*smooth(0.f,1.f,open),0};
      box(q,{.072f,.208f,.15f},black,.032f);
      for(float s:{-1.f,1.f})box(q+vec3{-.078f,0,s*.119f},{.009f,.175f,.012f},ice);
    }else{
      for(int i=0;i<15;i++){
        float a=fmodf(i*.37f+t*.42f,1.f);
        vec3 q=p+vec3{-.17f+.13f*sinf(i*3.1f+a),1.91f-a,.73f*sinf(i*4.55f)};
        oval(q,{.008f,.012f,.008f},emit(0xd2fcff,.38f),5);
      }
    }
    callLight(p+vec3{-.81f,2.9f,0},callBlue,2.13f,3.5f);
  }
  void callVelvet(float open,float t){
    // Stanchions flanking the west banquette; the centre strand withdraws.
    for(float side:{-1.f,1.f}){
      vec3 p{-5.34f,0,side*1.78f};
      round(p+vec3{0,.052f,0},.051f,.244f,brass);
      round(p+vec3{0,.581f,0},.509f,.037f,brass,12);
      round(p+vec3{0,1.065f,0},.033f,.095f,brass,14);
      oval(p+vec3{0,1.161f,0},{.097f,.097f,.097f},brass);
      vec3 u{0,1.068f,0};
      for(int strand:{0,1}){
        if(!strand&&open>.99f)continue;
        vec3 span=strand?vec3{-3.77f,0,side*.47f}:vec3{0,0,-1.78f*side*(1-open)};
        vec3 a=p+u;
        for(int i=1;i<=16;i++){
          float q=i/16.f;
          vec3 b=p+u+span*q-vec3{0,.38f*sinf(q*(strand?PI:PI*.5f)),0};
          rod(a,b,.051f,i==16&&!strand&&open>.02f?brass:soft(0xae1239),8);a=b;
        }
      }
    }
    callLight({-7.03f,2.46f,0},0xffbd66,.76f+1.91f*open,3.8f);
    if(open>.12f){
      vec3 q{-7.4f,.758f,0};
      callCase(q,false);
      for(int i=0;i<3;i++){
        float r=.425f+.06f*i+.041f*sinf(t*3.f);
        arc(q+vec3{0,.231f,0},{0,0,r},{r*.72f,0,0},.007f,emit(0xff9a5c,.43f),TAU,24);
      }
    }
    for(float span:{1.86f,1.94f}){
      arc({0,.028f,.71f},{span,0,0},{0,0,span},.018f,emit(span>1.9f?callGold:0xff3661,.47f),TAU,52);
    }
  }
  void callBloom(float t){
    vec3 p{3.59f,.808f,4.69f};
    Finish blue=emit(0x398cff,.41f),gold=emit(callGold,.57f);
    box(p+vec3{0,.096f,0},{.293f,.098f,.64f},alloy(0x264878),.059f);
    for(float z:{-.585f,.585f})box(p+vec3{0,.12f,z},{.3f,.04f,.026f},brass,.019f);
    box(p+vec3{-.294f,.12f,0},{.012f,.02f,.465f},blue);
    for(int i=0;i<13;i++){
      float a=i*2.398f;
      vec3 base=p+vec3{.168f*sinf(a),.18f,.532f*cosf(a)};
      vec3 bud=base+vec3{.042f*cosf(a+t),.21f+.184f*(i%3)+.036f*cosf(a*5),.067f*sinf(a)};
      rod(base,bud,.009f,soft(0x41865e),6);
      for(int k=0;k<6;k++){
        vec3 axis=yawDir(a+k*TAU/6),edge=cross(axis,vec3{0,1,0})*.038f;
        vec3 tip=bud+axis*.104f+vec3{0,.051f+.021f*sinf(a+k),0};
        vec3 centre=bud+axis*.051f+vec3{0,.012f,0};
        m.st=(i+k)%3?emit(0x1354dd,.14f):emit(0x1d7de9,.24f);
        m.quad(bud,centre+edge,tip,centre-edge);m.quad(bud,centre-edge,tip,centre+edge);
        rod(centre,tip,.003f,blue,5);
      }
      oval(bud+vec3{0,.026f,0},{.031f,.036f,.031f},gold,7);
      float drift=fmodf(.41f*i+.352f*t,1.f);
      oval(bud+vec3{-.09f*drift,.52f*drift,.026f*cosf(i+t)},{.007f,.007f,.007f},gold,5);
    }
    callLight({3.31f,1.81f,4.69f},0x408eff,1.7f,2.38f,{0,0,.51f});
  }
  void callBreaker(float t,bool red){
    vec3 p{0,1.443f,-9.207f};
    box(p,{.281f,.292f,.133f},black,.029f);
    box(p+vec3{0,.004f,.144f},{.253f,.248f,.019f},dark,.014f);
    for(float s:{-1.f,1.f}){
      box(p+vec3{s*.181f,0,.167f},{.021f,.194f,.012f},emit(red?0xff3227:callBlue,.63f));
      rod(p+vec3{s*.091f,.081f,.171f},p+vec3{s*.091f,.177f,.287f},.018f,brass);
    }
    rod(p+vec3{-.119f,.177f,.287f},p+vec3{.119f,.177f,.287f},.031f,alloy(0xce3b34),12);
    for(int i=0;i<5;i++)box(p+vec3{0,-.179f+i*.026f,.169f},{.101f,.008f,.009f},black);
    if(!red)return;
    for(auto &lamp:R.lights)lamp.c=vec3{len(lamp.c)*.79f,.03f,.012f};
    for(float s:{-1.f,1.f}){
      float power=.67f+.23f*cosf(t*3.86f);
      box({s*1.62f,1.69f,13.726f},{.061f,1.617f,.024f},emit(0xff1934,power));
      callLight({s*1.63f,2.4f,12.16f},0xff1132,6.f*power,5.f,{0,1,0});
      callLight({s*1.69f,2.26f,-7.42f},0xff1326,8.f*power,6.f);
    }
    callLight({0,1.77f,-8.79f},callBlue,.58f,1.6f);
  }
  void callServe(bool served){
    // The Current keeps a chrome diner clock over the drinks pass.
    box({0,1.843f,-13.829f},{3.92f,1.773f,.164f},alloy(0x622930,.37f),.041f);
    box({0,1.843f,-13.659f},{3.85f,1.695f,.01f},S(0xe4cba3,M_TILE,.42f));
    for(float side:{-1.f,1.f}){
      for(int k=0;k<4;k++){
        float y=1.35f+k*.099f;
        rod({side*.69f,y,-13.62f},{side*(3.46f+.13f*k),y,-13.62f},.027f,k%2?chrome:emit(0xd84028,.21f));
      }
      for(int i=0;i<5;i++){
        float x=side*(1.53f+i*.325f);
        box({x,1.98f,-13.63f},{.16f,.16f,.03f},i%2?alloy(0xdeebe1):black);
        box({x,2.305f,-13.63f},{.16f,.16f,.03f},i%2?black:alloy(0xdeebe1));
      }
    }
    vec3 hub{0,2.02f,-13.55f};
    rod(hub-vec3{0,0,.12f},hub,.91f,black,32);
    arc(hub,{.902f,0,0},{0,.902f,0},.037f,chrome,TAU,36);
    arc(hub,{.806f,0,0},{0,.806f,0},.019f,emit(0xff5634,.33f),TAU,36);
    for(int k=0;k<12;k++){
      vec3 direction{cosf(k*TAU/12),sinf(k*TAU/12),0};
      rod(hub+direction*.584f,hub+direction*.731f,.023f,emit(0xffd791,.24f));
    }
    hub.z+=.031f;
    for(int k=0;k<2;k++){
      float angle=gEnv.hour*(k?TAU:TAU/12);
      rod(hub,hub+vec3{sinf(angle),cosf(angle),0}*(k?.59f:.41f),.029f,k?chrome:emit(0xff6751,.24f));
    }
    vec3 p{0,1.109f,-9.237f};
    box(p+vec3{0,.019f,0},{.421f,.019f,.232f},served?brass:chrome,.016f);
    box(p+vec3{0,.036f,0},{.403f,.007f,.213f},black);
    for(int i=-2;i<=2;i++){
      vec3 q=p+vec3{.147f*i,.043f,0};
      round(q,.006f,.065f,emit(served?callGold:callBlue,.19f),14);
      round(q+vec3{0,.011f,0},.008f,.056f,alloy(0x303540),14);
      if(!served){
        round(q+vec3{0,.051f,0},.031f,.049f,chrome,14);
        round(q+vec3{0,.08f,0},.004f,.041f,alloy(0x2a1322),14);
      }
      if(served){
        round(q+vec3{0,.084f,0},.079f,.045f,emit(i%2?0x168cff:callGold,.29f),14);
        round(q+vec3{0,.161f,0},.009f,.051f,chrome,14);
        round(q+vec3{0,.093f,0},.018f,.046f,black,14);
      }
    }
    if(served)callLight(p+vec3{0,.35f,0},callGold,1.7f,2.33f,{.3f,0,0});
  }
  void callExchangeWall(float slide){
    // The House's mechanical clock. Five descending brass fins either
    // side keep the central space quiet behind the Broker's face.
    Finish obsidian=alloy(0x151720,.31f),bronze=alloy(0xa46c39,.32f);
    box({0,1.81f,-13.934f},{4.25f,1.8f,.042f},S(0x040608,M_PLAIN,.86f));
    for(float side:{-1.f,1.f}){
      float shift=side*slide;
      box({side*2.15f+shift,1.81f,-13.415f},{2.145f,1.8f,.263f},obsidian,.041f);
      if(slide>.01f){
        rod({shift,.01f,-13.415f},{shift,3.54f,-13.415f},.018f,emit(callGold,.24f));
        callLight({shift,1.49f,-13.237f},callGold,.82f*slide,1.6f,{0,1,0});
      }
      for(int i=0;i<8;i++){
        float x=side*(1.93f+i*.29f)+shift,h=1.39f+.17f*(1+cosf(i*1.07f));
        box({x,h,-13.104f},{.104f,h,.063f},bronze,.019f);
        box({x,h,-13.03f},{.053f,h-.04f,.014f},obsidian);
        box({x,h,-13.01f},{.006f,h-.062f,.009f},emit(callGold,.13f));
      }
      vec3 mount{side*1.604f+shift,1.44f,-13.051f};
      for(float d:{-1.f,1.f}){
        rod(mount+vec3{d*.151f,-.87f,0},mount+vec3{d*.151f,.87f,0},.011f,brass);
        rod(mount+vec3{d*.151f,-.87f,0},mount-vec3{d*.151f,-.87f,0},.01f,brass);
      }
      callSeal(mount,{.092f,0,0},{0,.157f,0},.012f,.167f);
    }
    vec3 hub{0,1.235f,-13.113f};
    for(float side:{-1.f,1.f})for(float r:{.958f,1.252f,1.353f}){
      arc(hub+vec3{side*slide,0,0},{0,r,0},{r*side,0,0},r<1?.012f:.022f,r<1?emit(callGold,.14f):brass,PI,28);
    }
    for(int k=0;k<60;k++){
      float theta=k*TAU/60;
      vec3 axis{cosf(theta),sinf(theta),0};
      vec3 origin=hub+vec3{axis.x<0?-slide:slide,0,0};
      rod(origin+axis*(k%5?1.142f:1.034f),origin+axis*1.238f,k%5?.005f:.012f,
          k%5?bronze:emit(0xffaa3a,.16f),6);
    }
    callLight({0,2.9f,-12.65f},0xffbd70,1.44f,2.09f);
  }
  void callFolio(vec3 p,float yaw){
    // Closed ledger held along the Broker's forearm on her way out.
    mat4 world=m.X;m.X=mAt(p,yaw);
    box({0,0,0},{.245f,.193f,.051f},S(0x20161a,M_PLAIN,.42f),.017f);
    box({0,.008f,0},{.24f,.18f,.036f},alloy(0xdebd80),.012f);
    for(float s:{-1.f,1.f})for(float d:{-1.f,1.f})
      box({s*.226f,d*.176f,0},{.021f,.02f,.054f},brass,.012f);
    callSeal({0,0,.052f},{.058f,0,0},{0,.09f,0},.005f,.18f);
    m.X=world;
  }
  void callTicker(){
    // Five by seven lettering on the original market ribbon after Last Call.
    static const char message[]="EXCHANGE / OWNER: DEX";
    static const char glyphs[]="EXCHANG/OWR:D";
    static const unsigned rows[][7]={
      {31,16,16,30,16,16,31},{17,17,10,4,10,17,17},{14,17,16,16,16,17,14},
      {17,17,17,31,17,17,17},{14,17,17,31,17,17,17},{17,25,25,21,19,19,17},
      {14,17,16,23,17,17,14},{1,1,2,4,8,16,16},{14,17,17,17,17,17,14},
      {17,17,17,21,21,21,10},{30,17,17,30,20,18,17},{0,4,4,0,4,4,0},
      {30,17,17,17,17,17,30}
    };
    for(int k=0;message[k];k++){
      int j=0;while(glyphs[j]&&glyphs[j]!=message[k])j++;
      if(!glyphs[j])continue;
      for(int y=0;y<7;y++)for(int x=0;x<5;x++)if(rows[j][y]&(16>>x)){
        for(float side:{-1.f,1.f}){
          float a=(k*6.f+x-62.f)*.057f;
          box({a*side,6.158f-y*.035f,-3.39f+side*.484f},{.023f,.015f,.005f},emit(k>=18?callBlue:callGold,.39f));
        }
      }
    }
  }
  // Channel letters built from individual bent tubes. A dim metal return
  // behind each stroke keeps the word readable in the middle of a light sweep.
  void tubes(const char *text,vec3 p,float height,unsigned color,float skew=0){
    static const char *path[]={
      "000516364540 0242", // A
      "00063645443303 3342413000", // B
      "4536160501103041", // C
      "00063645413000", // D
      "46060040 0333", // E
      "460600 0333", // F
      "45361605011030414323", // G
      "0006 4046 0343", // H
      "062646 2620 0040", // I
      "0040314606", // J
      "0006 460240", // K
      "060040", // L
      "0006234640", // M
      "00064046", // N
      "163645413010010516", // O
      "00063645443303", // P
      "163645413010010516 2240", // Q
      "00063645443303 1340", // R
      "453616050413334241301001", // S
      "0646 2620", // T
      "060110304146", // U
      "062046", // V
      "0600214046", // W
      "0640 0046", // X
      "062346 2320", // Y
      "06460040" // Z
    };
    float u=height/6.f;
    float start=(float(strlen(text))*6.22f-2.22f)*.5f;
    for(int i=0;text[i];i++){
      if(text[i]<'A'||text[i]>'Z')continue;
      auto pts=path[text[i]-'A'];vec3 last;bool pen=false;
      while(*pts){
        if(*pts==' '){pen=false;pts++;continue;}
        float x=pts[0]-'0',y=pts[1]-'0';pts+=2;
        vec3 q=p+vec3{u*(6.22f*i+x-start+skew*(y-3.f)),u*(y-3.f),0};
        if(pen&&len2(last-q)>.000001f){
          vec3 back{0,0,.62f*u};
          rod(last-back,q-back,.487f*u,alloy(0x302a31),8);
          rod(last,q,.242f*u,emit(color,.47f),8);
        }
        oval(q,vec3{.247f,.247f,.247f}*u,emit(color,.48f),7);
        last=q;pen=true;
      }
    }
  }
  void marquee(){
    const float h=club?3.85f:4.71f;
    const bool warm=type==EXCHANGE||type==VELVET||type==DINER;
    if(!club){
      Finish bg=type==LOUNGE?plank(0x341e17):type==GREENHOUSE?alloy(0x073933):black;
      box({0,h,-13.72f},{5.f,1.12f,.18f},bg,.094f);
      if(type==DINER||type==WORKSHOP||type==ARCADE){
        for(float sign:{-1.f,1.f})
          box({0,h+sign*1.04f,-13.48f},{4.94f,.023f,.017f},emit(accent,.31f));
      }
    }else{
      box({0,h,-13.38f},{4.19f,1.02f,.14f},warm?brass:dark,.109f);
      box({0,h,-13.19f},{4.095f,.938f,.06f},black,.058f);
    }
    const float z=club?-12.96f:-13.34f;
    const float size=std::min(1.37f,8.52f/float(strlen(vName[type])));
    tubes(vName[type],{0,h+(waterfront?.187f:0),z},waterfront?size*.73f:size,
      type==VELVET?0xffb779:key,(type==WORKSHOP||type==PULSE||type==DINER)?.22f:0.f);
    if(waterfront){
      tubes(club?"TIDE":"DOCK",{0,h-.628f,z},.342f,accent);
      for(float s:{-1.f,1.f})for(float y:{-.66f,-.58f})
         rod({s*1.09f,h+y,z},{s*2.961f,h+y,z},.014f,emit(accent,.34f),6);
    }
    light({0,h-.15f,z+.56f},key,2.4f,5.5f,{3.4f,0,0});
  }
  // An inset skyline seen through a row of dark mullions. Windows are built
  // on two planes, with tiny rooftop strobes and an elevated rail in front.
  void panorama(float x,float y,float z,float hw,float hh,bool cold){
    auto sky=emit(cold?0x2a4664:0x542a45,.125f);
    box({x,y,z},{hw+.06f,hh+.06f,.058f},black);
    box({x,y,z+.065f},{hw,hh,.013f},sky);
    int towers=int(hw*4.f);
    float w=hw*2.f/towers;
    for(int i=0;i<towers;i++){
      float tx=x-hw+(i+.5f)*w,top=y+hh*rng.r(-.57f,.826f);
      float depth=z+.13f+(i%3)*.033f;
      box({tx,(top+y-hh)*.5f,depth},{w*.46f,(top-y+hh)*.5f,.037f},alloy(i%3?0x07121f:0x162134));
      if(i%4==0){
        rod({tx,top,depth},{tx,top+.203f,depth},.014f,black,6);
        box({tx,top+.215f,depth},{.018f,.019f,.017f},emit(0xff2034,.35f));
      }
      for(float fy=y-hh+.15f;fy<top-.06f;fy+=.166f){
        if(rng.i(3)>0)box({tx,fy,depth+.045f},{w*.348f,.017f,.008f},
          emit(rng.i(6)==0?0xffad4d:cold?0x7bcfff:0xff9c9b,rng.r(.038f,.239f)));
      }
    }
    for(float side:{-1.f,1.f})for(int i=0;i<5;i++)
      box({x+hw*side*(.111f+i*.219f),y,z+.302f},{.042f,hh,.043f},black);
    for(float side:{-1.f,1.f})
      box({x,y+side*hh,z+.24f},{hw+.08f,.063f,.197f},chrome);
    box({x,y-.62f*hh,z+.38f},{hw,.033f,.02f},brass);
  }
  // Pressed ceiling shells with a coffered lip. Cladding defines a separate
  // silhouette above every threshold without encroaching on the walk mesh.
  void soffit(float x,float z,float hw,float hd,float y,Finish face,unsigned tint){
    box({x,y+.194f,z},{hw,.19f,hd},face,.068f);
    for(float s:{-1.f,1.f}){
      box({x+s*(hw-.135f),y-.012f,z},{.024f,.02f,hd-.1f},emit(tint,.22f));
      box({x,y-.012f,z+s*(hd-.114f)},{hw-.12f,.02f,.024f},emit(tint,.22f));
    }
  }
  void crown(float x,float z,float r,float y,unsigned c,Finish trim){
    vec3 hub{x,y,z};
    arc(hub,{r,0,0},{0,0,r},.091f,trim,TAU,48);
    arc(hub-vec3{0,.073f,0},{r,0,0},{0,0,r},.038f,emit(c,.366f),TAU,48);
    for(int j=0;j<4;j++){
      vec3 p=hub+yawDir(j*PI*.5f+.7854f)*r;
      rod(p,{p.x,7.53f,p.z},.017f,trim,7);
    }
  }

  void velvetHall(){
    // Two galleries frame a deep scalloped proscenium. Sew the folds from
    // continuous panels so the lower gold piping follows the cloth exactly.
    auto hem=[](float x,int layer){
      float a=PI*x/8.35f;
      float y=6.03f+.85f*cosf(a*2)-.24f*layer;
      return vec3{x,y,-8.325f+.131f*sinf(9*x+layer)+.153f*layer};
    };
    for(int layer=0;layer<=1;layer++){
      for(int j=0;j<152;j++){
        vec3 a=hem(j*.11f-8.36f,layer),b=hem((j+1)*.11f-8.36f,layer);
        m.st=soft(layer?0x8e1238:0x5e0a2b);
        vec3 u{b.x,7.44f,b.z},v0{a.x,7.44f,a.z};
        m.quad(a,b,u,v0);m.quad(b,a,v0,u);
        rod(a,b,.027f,brass,7);
        if(layer&&j%3==0)
          rod(a,a-vec3{0,.146f,0},.016f,emit(0xffbe71,.18f),7);
      }
    }
    for(float side:{-1.f,1.f}){
      for(int j=0;j<18;j++){
        float f=j/17.f;
        vec3 gather{side*(6.23f+f*.42f),2.33f,-8.05f-.096f*cosf(j*2.6f)};
        Finish silk=soft(j%2?0x98152c:0x701125);
        m.st=silk;
        m.cyl(gather,{side*(5.2f+f*3.35f),7.58f,-8.23f+.093f*sinf(j*2.6f)},.055f,.159f,9);
        m.cyl({side*(6.14f+f*.58f),.055f,-8.05f-.06f*cosf(j*2.6f)},gather,.096f,.041f,9);
      }
      round({side*6.43f,2.29f,-8.05f},.093f,.344f,brass);
      for(float z:{-5.64f,0.f,5.64f}){
        vec3 center{side*8.3f,4.24f,z};
        for(int i=-3;i<=3;i++){
          vec3 q=center+vec3{0,1.52f,.54f*i};
          rod(center,q,.021f,brass);
          oval(q,{.046f,.162f,.046f},emit(0xffb662,.32f),8);
        }
        light(center+vec3{-.55f*side,.59f,0},0xff6953,1.82f,4.65f,{0,0,1.5f});
      }
    }
    for(float side:{-1.f,1.f}){
      box({side*4.08f,6.994f,0},{.041f,.058f,13.93f},brass);
      for(int j=-7;j<=7;j++)
        box({side*4.08f,7.05f,j*1.79f},{4.088f,.063f,.047f},plank(0x9b692a));
    }
    box({0,.007f,10.22f},{1.59f,.007f,3.54f},soft(0x64112b));
    for(float side:{-1.f,1.f})
      box({side*1.52f,.017f,10.22f},{.025f,.004f,3.54f},brass);
    // Inlaid brass sunburst, quartered like a ballroom parquet medallion.
    for(int i=0;i<32;i++){
      float a=i*TAU/32;vec3 p{0,.014f,-.5f};
      for(float s:{-1.f,1.f})
        rod(p+yawDir(a)*4.98f,p+yawDir(a+s*.097f)*(i%4?4.11f:2.73f),.012f,brass,6);
    }
    light({0,4.26f,-.5f},0xffcf81,4.36f,6.43f);
  }
  void fuseHall(){
    // A chain of receding chamfered portals anchors the rig to both side bays.
    for(int i=0;i<6;i++){
      float z=8.24f-i*3.34f;
      for(float side:{-1.f,1.f}){
        vec3 a{side*8.19f,3.32f,z},b{side*5.56f,5.91f,z},d{side*2.69f,5.91f,z};
        rod(a,b,.144f,dark);rod(b,d,.144f,dark);rod(d,{d.x,7.68f,z},.06f,chrome);
        vec3 dz{0,0,.135f};
        for(int j=0;j<5;j++){
          vec3 delta=(b-a)/5.f;
          rod(a+dz+delta*(j+.045f),a+dz+delta*(j+.92f),.047f,emit((i+j)%3?key:accent,.42f));
        }
        rod(b+dz,d+dz,.04f,emit(i%3?accent:key,.33f));
      }
    }
    for(float side:{-1.f,1.f}){
      for(int i=0;i<14;i++){
        float z=i-7.f;
        box({side*5.967f,.012f,z},{.17f,.011f,.25f},black);
        box({side*5.967f,.025f,z},{.13f,.006f,.065f},emit(i%2?key:accent,.31f));
      }
    }
    // Cables to the overhead pulse scanner.
    for(float x:{-2.52f,2.52f})for(float z:{-2.26f,2.26f})
      rod({x,5.59f,z},{x,7.41f,z},.026f,chrome);
    for(float s:{-1.f,1.f}){
      box({0,5.56f,s*2.26f},{2.59f,.093f,.091f},black);
      box({s*2.52f,5.56f,0},{.077f,.093f,2.26f},black);
    }
  }
  void tideHall(){
    // A diving bell with slatted turquoise observation windows.
    for(float side:{-1.f,1.f}){
      for(float z:{-8.f,-2.61f,2.61f,8.f}){
        if(side>0&&fabsf(z)<4.f)continue;
        vec3 p{side*10.47f,4.74f,z};
        rod(p,p+vec3{-.081f*side,0,0},1.461f,emit(0x053b4b,.158f),44);
        p.x-=side*.09f;
        arc(p,{0,0,1.58f},{0,1.58f,0},.152f,alloy(0x28657d),TAU,48);
        arc(p,{0,0,1.423f},{0,1.423f,0},.03f,emit(accent,.24f),TAU,40);
        for(int j=-4;j<=4;j++){
          float a=j*.311f,r=sqrtf(2.025f-a*a);
          rod(p+vec3{-.04f*side,a,-r},p+vec3{-.04f*side,a,r},.026f,alloy(),8);
        }
      }
      for(int i=0;i<22;i++){
        float z=-11.61f+i*1.08f,y=5.81f+.38f*cosf(i*.48f);
        vec3 a{side*10.62f,y-2.13f,z},b{side*7.61f,y,z},d{side*4.04f,y+.94f,z};
        auto f=i%5?alloy(0x1d4855):emit(0x56efcd,.3f);
        rod(a,b,.074f,f);rod(b,d,.074f,f);
      }
    }
    for(int j=0;j<15;j++){
      float a=j/14.f;
      vec3 p{0,3.05f,-13.496f+j*.013f};
      float r=2.63f+a*6.92f;
      arc(p,{r,0,0},{0,2.32f+1.79f*sinf(PI*a),0},.034f,emit(j%5?0x106d97:accent,.29f),PI,38);
    }
  }
  void oceanRay(float t){
    // Swimming hologram, paired deforming wing skins and a streaming tail.
    mat4 was=m.X;
    m.X=mAt({1.66f*sinf(t*.28f),3.51f+.153f*sinf(t*1.55f),.13f+3.46f*cosf(t*.353f)},.47f*sinf(.68f*t));
    auto wing=[&](float f,int s,float v){
      float thick=(1.f-f)*(1.f-f)*1.31f+.077f;
      float z=-.62f+1.63f*f+v*thick;
      return vec3{s*2.78f*f,.6f*f*f*sinf(1.97f*t-2.61f*f+.36f*v)+.166f*(1.f-f)*cosf(1.57f*v),z};
    };
    for(int s:{-1,1}){
      for(int i=0;i<15;i++){
        float a=i/15.f,b=(i+1)/15.f;
        for(int j=-4;j<4;j++){
          float f=j/4.f,g=f+.25f;
          vec3 A=wing(a,s,f),B=wing(b,s,f),C=wing(b,s,g),D=wing(a,s,g);
          m.st=emit((j+i)%2?0x036b96:0x147dae,.19f);m.quad(A,B,C,D);m.quad(D,C,B,A);
          if(i%3==0)rod(A,D,.012f,emit(0x5fbfe8,.37f),5);
          if(j==-4||j==3)rod(j<0?A:D,j<0?B:C,.022f,emit(accent,.62f),6);
        }
      }
      vec3 chin{s*.22f,.076f,.57f};
      rod(chin,chin+vec3{s*.19f,.11f,.39f},.076f,emit(accent,.29f));
      oval({s*.28f,-.024f,.21f},{.068f,.093f,.139f},emit(0xffe491,.59f));
    }
    vec3 last{0,0,-1.86f};
    for(int i=1;i<=16;i++){
      float k=i*.0625f;
      vec3 next{.55f*k*sinf(t*2.13f-k*5),.227f*k*sinf(t*1.97f-k*4),-1.86f-k*2.72f};
      rod(last,next,.05f-k*.035f,emit(accent,.36f),6);last=next;
    }
    R.lights.push_back(fixture(xform(m.X,{}),0x38fbe4,3.1f,5.37f,{1.44f,0,0},.33f));m.X=was;
  }
  void pulseScanner(float t){
    for(int i=0;i<=30;i++){
      float x=(i-15)*.162f,q=t*3.04f+i*.41f;
      float y=4.744f+.279f*sinf(q)+.275f*cosf(.4f*q-t*1.08f);
      rod({x,5.546f,-2.21f},{x,y,-2.21f},.012f,black,6);
      rod({x,y,-2.21f},{x,y,2.21f},.042f,emit(i%4?key:accent,.358f+.165f*sinf(q)),9);
      rod({x,y,2.21f},{x,5.546f,2.21f},.012f,black,6);
    }
    for(float s:{-1.f,1.f})
      R.lights.push_back(fixture({1.2f*s,4.348f+.198f*sinf(t*3.f),0},s<0?key:accent,2.5f,6,{0,0,1.86f},.33f));
  }

  void investmentHall(){
    // Black granite and brass inlay, tall mullioned frosted windows, three
    // different settlement clocks facing the trading desks.
    for(float side:{-1.f,1.f}){
      panorama(side*7.79f,3.54f,-13.805f,2.38f,2.98f,true);
      for(int j=0;j<20;j++){
        float z=j*1.35f-12.65f;
        box({side*1.272f,.008f,z},{.024f,.005f,.49f},brass);
        box({side*1.26f,.008f,z+.569f},{.104f,.006f,.021f},brass);
      }
      soffit(side*7.63f,0,3.35f,13.95f,6.775f,alloy(0x261d1e),0xffbd66);
      for(int i=0;i<5;i++){
        float z=i*4.83f-8.47f;
        box({side*5.61f,6.58f,z},{2.916f,.135f,.16f},brass,.045f);
        box({side*5.61f,6.427f,z},{2.719f,.018f,.095f},emit(0xffdf9a,.303f));
      }
    }
    for(int i=-1;i<=1;i++){
      vec3 p{i*2.53f,3.73f,2.93f};
      for(float q:{-1.f,1.f})rod(p+vec3{q*.62f,.35f,0},p+vec3{q*.62f,3.64f,0},.027f,brass);
      rod(p,p+vec3{0,0,.142f},.84f,alloy(0x0d1723),46);
      arc(p+vec3{0,0,.12f},{.876f,0,0},{0,.876f,0},.056f,brass,TAU,52);
      for(int j=0;j<24;j++){
        vec3 h{cosf(j*TAU/24),sinf(j*TAU/24),0};
        rod(p+h*.792f+vec3{0,0,.164f},p+h*(j%2?.743f:.642f)+vec3{0,0,.164f},.02f,j%2?brass:emit(key,.36f),6);
      }
      light(p+vec3{0,.4f,.62f},0xffbd66,1.52f,3.47f);
    }
    for(int i=0;i<4;i++)crown(0,-8+i*.4f,1.265f+i*.53f,4.52f+i*.526f,0xffd497,brass);
    for(float x:{-2.f,2.f}){
      box({x,.67f,-8.934f},{.22f,.272f,.037f},black,.026f);
      callSeal({x,.66f,-8.879f},{.104f,0,0},{0,.17f,0},.017f,.32f);
    }
  }
  void tradingClocks(float t){
    for(int i=-1;i<=1;i++){
      vec3 p{i*2.53f,3.73f,3.115f};
      auto hand=[&](float a,float length,float w,Finish f){
        vec3 dir{sinf(a),cosf(a),0};
        rod(p-dir*.11f,p+dir*length,w,f);p.z+=.021f;
      };
      hand(1.f+2.55f*i+t*.00014544f,.414f,.046f,emit(0xffde9d,.41f));
      hand(.87f+t*.0017453f,.629f,.03f,emit(0xffe6c1,.42f));
      hand(.10472f*floorf(t),.714f,.013f,emit(accent,.434f));
      oval(p,{.082f,.082f,.034f},brass);
    }
  }
  void readingRoom(){
    // Offset timber trays and amber paper lanterns replace the warehouse
    // trusses. The matching game lives on the nearest library table.
    for(float side:{-1.f,1.f}){
      auto cedar=plank(0x874631);
      soffit(side*7.362f,0,3.59f,13.94f,4.88f,cedar,0xf5bd70);
      for(int j=0;j<32;j++)
        box({side*7.33f,4.756f,j*.849f-13.2f},{3.56f,.17f,.067f},plank(0x673b2b));
      for(float z:{-4.58f,2.33f,9.12f}){
        box({side*6.38f,3.945f,z},{2.578f,.276f,2.377f},cedar,.076f);
        box({side*6.28f,3.61f,z},{2.241f,.036f,1.974f},soft(0xae7045));
        for(int i=-5;i<=5;i++){
          float q=i*.401f;
          rod({side*4.24f,3.566f,z+q},{side*8.46f,3.566f,z+q},.032f,brass);
        }
        light({side*6.35f,3.49f,z},0xffbd76,3.16f,5.08f,{0,0,1.47f});
      }
    }
    for(int i=0;i<18;i++){
      float x=(i%2?.83f:-1.f)*(1.57f+.74f*cosf(i*3.47f)),y=4.23f+.58f*sinf(i*2.78f);
      vec3 p{x,y,i*1.316f-10.69f};
      float r=.269f+i%3*.065f;
      rod(p,p+vec3{0,7.53f-y,0},.016f,black,7);
      oval(p,{r,.43f,r},emit(i%3?0xffcd86:0xff7a37,.236f),16);
      for(int k=-3;k<=3;k++){
        float q=k*.107f,h=r*sqrtf(1.f-q*q/(.43f*.43f));
        arc(p+vec3{0,q,0},{h,0,0},{0,0,h},.011f,cedarBand(),TAU,18);
      }
      round({x,y-.392f,p.z},.031f,.173f,brass);
      rod({x,y-.391f,p.z},{x,y-.682f,p.z},.019f,soft(0xbe442e));
    }
    for(int i=0;i<6;i++)for(int j=0;j<4;j++){
      vec3 p{-5.943f+(j-1.5f)*.146f,.662f,2.33f+(i-2.5f)*.158f};
      box(p,{.061f,.023f,.069f},plank(0x49191a),.01f);
      box(p+vec3{0,.026f,0},{.046f,.005f,.051f},emit((i+j)%3?key:accent,.114f));
    }
  }
  static Finish cedarBand(){return plank(0x803618);}
  void gameHall(){
    // A neon racing stripe underfoot doubles as a vanishing-point game grid.
    for(int i=-13;i<=13;i++)box({0,.006f,float(i)},{10.81f,.005f,.009f},emit(0x7450ca,.162f));
    for(int i=-10;i<=10;i++)box({float(i),.008f,0},{.009f,.006f,13.732f},emit(i%3?0x7450ca:key,.128f));
    for(float side:{-1.f,1.f}){
      vec3 center{side*5.7f,3.592f,6.53f};
      box(center,{2.22f,.526f,.097f},black,.055f);
      tubes(side<0?"BLAST":"EXTRA",center+vec3{0,0,.179f},.684f,side<0?accent:key,.16f);
      for(float s:{-1.f,1.f}){
        float x=center.x+s*1.79f;
        rod({x,3.99f,center.z},{x,7.35f,center.z},.023f,alloy());
      }
      for(int j=0;j<6;j++){
        float z=10.f-3.98f*j;
        vec3 a{side*3.61f,4.62f,z},d{side*2.54f,5.698f,z};
        rod(a,d,.08f,black);rod({d.x,d.y,z},{0,d.y,z},.08f,black);
        rod(a+vec3{0,0,.08f},d+vec3{0,0,.08f},.039f,emit(j%2?accent:key,.46f));
        rod(d+vec3{0,0,.08f},{0,d.y,z+.08f},.039f,emit(j%2?accent:key,.46f));
        rod(d,{d.x,7.39f,z},.021f,chrome);
      }
    }
    // A pair of original space racers, inverted thruster bells and wing pods.
    for(float s:{-1.f,1.f}){
      vec3 ship{5.57f*s,4.136f,-.41f};
      m.st=alloy(0x7642a8,.182f);m.cyl(ship-vec3{0,0,1.48f},ship+vec3{0,0,1.923f},.418f,.061f,18);
      oval(ship+vec3{0,.229f,.08f},{.356f,.324f,.732f},alloy(0x1d3a55,.104f));
      for(float d:{-1.f,1.f}){
        vec3 end=ship+vec3{d*1.598f,.126f,-1.05f};
        rod(ship+vec3{0,0,.451f},end,.183f,chrome);
        rod(ship-vec3{0,0,.993f},end,.131f,dark);
        rod(end-vec3{0,0,.6f},end+vec3{0,0,.812f},.182f,alloy(0xb2c5d6));
        rod(end+vec3{0,0,.82f},end+vec3{0,0,.873f},.159f,emit(d<0?key:accent,.63f));
        rod(end,{end.x,7.58f,end.z},.016f,black,7);
      }
      light(ship-vec3{0,.69f,0},s<0?key:accent,4.1f,5.9f,{1.27f,0,0});
    }
  }
  void neonComets(float t){
    for(int i=0;i<8;i++){
      float s=i%2?-1.f:1.f,x=s*(.76f+.177f*i),z=12.f-fmodf(i*4.27f+t*(4.97f+i*.34f),24.f);
      box({x,.018f,z},{.031f,.004f,.466f},emit(i%3?accent:key,.34f));
      box({x,.018f,z-.55f},{.064f,.004f,.063f},emit(0xd0ffff,.52f));
    }
  }
  void canteen(){
    // Two independent fit-outs. The inland counter has a red enamel lightbox,
    // a city view and open pass. The dock has a lacquered hull and fish tanks.
    const auto enamel=alloy(waterfront?0x0d5256:0xaa282b,.224f);
    if(waterfront){
      for(int i=-2;i<=2;i++){
        float z=i*4.6f+1;
        rod({-10.885f,2.4f,z},{-10.651f,2.4f,z},1.614f,emit(0x08628b,.165f),38);
        light({-9.76f,2.58f,z},0x52fce6,1.76f,3.8f);
      }
      for(int j=0;j<13;j++){
        float z=j*2.15f-12.77f;
        arc({0,3.51f,z},{10.24f,0,0},{0,2.74f,0},.133f,plank(0x664029),PI,38);
        if(j%2==0)arc({0,3.51f,z},{10.18f,0,0},{0,2.61f,0},.034f,emit(accent,.24f),PI,38);
      }
      for(int i=0;i<18;i++)
        box({0,.007f,i*1.472f-12.67f},{3.92f,.005f,.017f},brass);
      for(float x:{-6.97f,6.97f}){
        vec3 p{x,2.88f,-13.751f};
        for(int i=0;i<8;i++){
          vec3 a{cosf(i*PI*.25f),sinf(i*PI*.25f),0};
          rod(p,p+a*2.193f,.048f,brass);
          rod(p+a*1.896f,p+a*2.19f,.077f,plank(0x6a2f14));
        }
        rod(p-vec3{0,0,.141f},p+vec3{0,0,.227f},.41f,brass,24);
        arc(p,{1.71f,0,0},{0,1.71f,0},.147f,plank(0x6b391d),TAU,52);
        arc(p,{1.54f,0,0},{0,1.54f,0},.031f,emit(key,.32f),TAU,52);
      }
    }else{
      mat4 old=m.X;m.X=mYaw(-PI*.5f);
      panorama(0,3.15f,-10.891f,10.8f,1.74f,false);
      m.X=old;
      for(float side:{-1.f,1.f}){
        soffit(side*7.61f,0,3.29f,13.951f,5.04f,enamel,0xffac55);
        for(float x:{4.526f,7.63f,10.386f})box({side*x,4.946f,0},{.072f,.071f,13.59f},chrome);
      }
      for(int i=0;i<6;i++){
        float z=i*4.31f-10.84f;
        box({0,5.31f,z},{3.54f,.189f,.514f},enamel,.142f);
        box({0,5.11f,z},{3.4f,.022f,.381f},emit(0xffe6b2,.26f),.021f);
        for(float s:{-1.f,1.f})rod({s*3,5.421f,z},{s*3,7.548f,z},.041f,chrome);
      }
    }
    // A staffed kitchen at the rear with heat hoods, plate stacks and order slips.
    box({0,1.859f,-13.79f},{4.57f,1.639f,.16f},alloy(0x345054));
    box({0,1.155f,-13.448f},{4.46f,.072f,.315f},chrome,.038f);
    for(int j=-4;j<=4;j++){
      float x=j*.963f;
      if(j%2)for(int i=0;i<7;i++)
        round({x,1.245f+i*.042f,-13.45f},.017f,.239f,S(0xfae8c1,M_PAINT),16);
      else{
        round({x,1.449f,-13.474f},.179f,.28f,alloy());
        round({x,1.649f,-13.474f},.026f,.29f,chrome);
        round({x,1.697f,-13.474f},.044f,.054f,black);
      }
      box({x,2.713f,-13.45f},{.461f,.305f,.41f},enamel,.041f);
      box({x,2.399f,-13.43f},{.415f,.014f,.22f},emit(0xffbb60,.39f));
    }
    for(float side:{-1.f,1.f}){
      light({side*2.56f,2.19f,-12.978f},0xffb866,1.67f,3.89f,{1.56f,0,0});
      vec3 p{side*2.411f,3.317f,-9.41f};
      for(float s:{-1.f,1.f}){
        float x=p.x+s*1.822f;
        rod({x,3.293f,p.z},{x,6.14f,p.z},.031f,chrome);
      }
      box(p,{1.989f,.49f,.107f},black,.079f);
      tubes(side<0?(waterfront?"FRESH":"OPEN"):(waterfront?"CATCH":"HOT"),p+vec3{0,0,.238f},.545f,side>0?key:accent,.18f);
    }
    // Tray and colour-coded plates on the working side of the counter.
    vec3 tray=waterfront?vec3{7.811f,1.161f,.12f}:vec3{-.82f,1.136f,-9.32f};
    box(tray,{.282f,.022f,.41f},chrome,.018f);
    for(float s:{-1.f,1.f}){
      vec3 p=tray+vec3{0,.052f,.192f*s};
      round(p,.022f,.164f,S(0xfaf2d6,M_PAINT),24);
      oval(p+vec3{0,.055f,0},{.109f,.052f,.116f},S(s>0?0xc47837:0x7d9845,M_PLAIN));
    }
  }
  void shoal(float t){
    for(int j=-2;j<=2;j++)for(int i=0;i<5;i++){
      float q=t*(.61f+.052f*i)+j*.953f+i*3.13f;
      float z=1+j*4.6f+1.079f*cosf(q),y=2.41f+.447f*sinf(2*q)+i*.173f-.44f;
      vec3 p{-10.596f,y,z};
      auto scales=emit(i%3?0xffba70:0x44fff8,.293f);
      oval(p,{.042f,.093f,.229f},scales,10);
      float dir=.31f*sinf(q);
      for(float side:{-1.f,1.f})
        rod(p+vec3{0,0,dir*.44f},p+vec3{0,side*.102f,dir},.029f,scales,6);
      oval(p+vec3{.031f,.03f,-dir*.47f},{.017f,.016f,.016f},black,6);
    }
  }
  void ringSide(){
    for(float s:{-1.f,1.f}){
      for(int i=0;i<5;i++){
        vec3 p{s*10.517f,4.622f,i*4.36f-8.74f};
        box(p,{.058f,1.174f,1.23f},soft(i%2?0x324062:0x741d24));
        for(int j=-2;j<=2;j++)
          rod(p+vec3{-.092f*s,-.909f,.338f*j-.328f},p+vec3{-.092f*s,.909f,.338f*j+.388f},.059f,j%2?chrome:emit(i%2?accent:key,.27f));
      }
      for(float z:{-6.619f,6.793f}){
        box({s*5.61f,6.19f,z},{5.223f,.089f,.38f},alloy(0x22272d));
        for(float d:{-1.f,1.f})
          box({s*5.61f,6.06f,z+.244f*d},{5.077f,.033f,.054f},emit(s<0?key:accent,.42f));
      }
    }
    vec3 p{-5.97f,4.47f,-1.24f};
    for(float s:{-1.f,1.f}){
      box(p+vec3{0,s*.667f,0},{2.334f,.081f,1.154f},chrome,.049f);
      rod(p+vec3{s*1.63f,.741f,0},p+vec3{s*1.63f,2.947f,0},.052f,dark);
    }
    box(p,{2.236f,.632f,1.067f},black,.041f);
    tubes("FIGHT",p+vec3{0,0,1.224f},.681f,key,.22f);
    mat4 was=m.X;m.X=mAt(p,-PI*.5f);tubes("VS",{0,0,2.39f},.74f,accent,.19f);m.X=was;
    lamps.push_back({p-vec3{0,.768f,0},rgb(0xffddaa)*17.f,6,{0,-1,0},.752f});
    for(int i=0;i<12;i++){
      float z=i*1.574f-8.31f;
      for(float s:{-1.f,1.f})
        box({s*1.91f,.007f,z},{.051f,.006f,.619f},S(s>0?0xacc6dd:0xcf422f,M_PAINT));
    }
  }
  void garageBays(){
    for(float s:{-1.f,1.f}){
      // Colour keyed overhead gantries and air reels.
      for(float z:{-5.22f,4.62f}){
        box({s*5.694f,5.789f,z},{4.61f,.225f,.227f},alloy(0xbd4e17));
        for(float y:{5.532f,6.044f})box({s*5.694f,y,z},{4.732f,.038f,.385f},dark);
        vec3 reel{s*7.243f,4.85f,z};
        rod(reel-vec3{0,0,.163f},reel+vec3{0,0,.163f},.477f,alloy(0xdb6333),24);
        for(float d:{-1.f,1.f}){
          vec3 end=reel+vec3{0,0,.183f*d};
          rod(end,end+vec3{0,0,.046f*d},.539f,dark,28);
          arc(end+vec3{0,0,.059f*d},{.356f,0,0},{0,.356f,0},.042f,brass,TAU,20);
          rod(reel,reel+vec3{d*.231f,.744f,0},.077f,chrome);
        }
        vec3 last=reel-vec3{.409f,.179f,0};
        for(int i=1;i<=80;i++){
          float a=i*.6283f;
          vec3 next=reel+vec3{-.495f+.078f*cosf(a),-.19f-.023f*i,.078f*sinf(a)};
          rod(last,next,.018f,alloy(0xfb6622),6);last=next;
        }
      }
      for(int i=-9;i<=9;i++){
        float z=.994f*i;
        vec3 a{s*2.35f,.012f,z};
        rod(a,a+vec3{.377f*s,0,.321f},.047f,S(0xe4ac42,M_PAINT,.48f),8);
        box({s*2.282f,.009f,z},{.029f,.008f,.499f},S(0xe6edf2,M_PAINT));
      }
      for(float z:{-5.f,4.5f}){
        vec3 p{s*5.711f,3.71f,z};
        box(p,{1.537f,.493f,.063f},black,.039f);
        for(float d:{-1.f,1.f})rod(p+vec3{d*1.229f,0,0},p+vec3{d*1.229f,1.858f,0},.025f,chrome);
        tubes(s<0?"DYNO":"TUNE",p+vec3{0,0,.173f},.557f,s<0?accent:key,.21f);
      }
      light({s*5.67f,2.84f,4.32f},s<0?0x66bfff:0xff6935,4.18f,6.29f,{1.81f,0,0});
    }
    // Test harness on the inboard lift post with a screen and three sockets.
    box({4.04f,1.374f,-.45f},{.099f,.416f,.317f},dark,.044f);
    box({3.938f,1.483f,-.45f},{.012f,.211f,.259f},emit(0x16465b,.16f));
    for(int i=0;i<3;i++){
      float z=-.63f+.181f*i;
      rod({3.94f,1.112f,z},{3.883f,1.112f,z},.064f,emit(i?accent:key,.43f));
      rod({3.884f,1.112f,z},{3.875f,1.112f,z},.042f,black);
    }
  }
  void prismHouse(){
    // A folded optical vault over polished obsidian.
    for(int i=0;i<10;i++){
      float z=12.f-2.59f*i;
      for(float side:{-1.f,1.f}){
        vec3 a{side*10.61f,3.98f,z},b{side*6.37f,6.724f,z},c{side*2.88f,5.47f,z};
        rod(a,b,.136f,alloy(0xa6bfd6));rod(b,c,.136f,alloy(0xb9c7d7));
        rod(c,{0,7.166f,z},.107f,chrome);
        vec3 offset{0,-.08f,.095f};
        rod(b+offset,c+offset,.039f,emit(i%2?key:accent,.35f));
        for(vec3 p:{a,b,c})oval(p,{.18f,.18f,.18f},chrome,10);
      }
    }
    for(int i=0;i<3;i++){
      float z=i*6.72f-6.349f;
      crown(0,z,2.24f,5.71f,0x88ccff,chrome);
    }
    // A pivoting optical mirror built into the island's aisle-facing side.
    vec3 hub{4.612f,1.311f,4.406f};
    rod(hub-vec3{0,.496f,0},hub,.029f,chrome);
    rod(hub,hub-vec3{.064f,0,0},.238f,alloy(0xc8dfff,.088f),24);
    arc(hub-vec3{.061f,0,0},{0,.234f,0},{0,0,.234f},.018f,emit(key,.322f),TAU,32);
  }
  void spectrum(float t){
    for(int j=0;j<3;j++){
      vec3 p{0,4.35f+.264f*cosf(.87f*t+j),j*6.72f-6.349f};
      for(int i=0;i<6;i++){
        float q=.453f*t+j;
        vec3 a=p+yawDir(q+i*TAU/6)*.68f,b=p+yawDir(q+(i+1)*TAU/6)*.68f;
        for(float s:{-1.f,1.f}){
          vec3 end=p+vec3{0,1.153f*s,0};
          rod(end,a,.024f,(i+j)%3?chrome:emit(accent,.519f));
          rod(a,b,.024f,emit(key,.34f));
        }
      }
      oval(p,{.175f,.175f,.175f},emit(0xe4fdff,.482f));
      for(int i=-2;i<=2;i++){
        float u=j+1.068f+t*.212f+i*.119f;
        vec3 end=p+vec3{4.21f*cosf(u),.44f*i,4.21f*sinf(u)};
        rod(p,end,.009f,emit(i<0?key:i>0?accent:0xe9fbff,.44f),5);
      }
    }
  }
  void arbor(){
    // Hanging vines and pendant orchid clusters hang on either side of the
    // watering rails. The center vault and both specimen aisles remain open.
    for(float side:{-1.f,1.f}){
      for(int i=0;i<8;i++){
        float z=i*2.931f-9.136f;
        vec3 p{side*3.646f,5.46f,z};
        rod(p,{p.x,7.667f,p.z},.017f,brass);
        rod(p,{side*8.46f,5.46f,z},.087f,alloy(0x157352));
        for(int j=0;j<4;j++){
          vec3 top=p+vec3{side*1.286f*j,0,0},last=top;
          float d=rng.r(.112f,.244f);
          for(int k=1;k<=8;k++){
            vec3 q=top+vec3{.137f*sinf(i+j+k*.548f),-k*d,.18f*cosf(i+k*.688f)};
            rod(last,q,.018f,plank(0x406721),6);
            vec3 offset{(k%2?1.f:-1.f)*.132f,.031f,0};
            oval(q+offset,{.176f,.055f,.092f},S(k%3?0x479142:0x74ba57,M_PLAIN,.48f),7);
            last=q;
          }
          if(j%2==0){
            for(int n=0;n<5;n++)oval(last+yawDir(n*1.257f)*.119f,{.108f,.068f,.118f},emit(i%2?0xff6467:0xffae65,.161f),8);
            oval(last-vec3{0,.035f,0},{.097f,.083f,.097f},emit(0xffbf4f,.31f));
          }
        }
      }
      box({side*1.618f,.007f,0},{.051f,.006f,13.89f},plank(0x733c14));
      box({side*1.774f,.007f,0},{.023f,.006f,13.89f},emit(0xffbd70,.21f));
      for(int i=0;i<53;i++)box({side*.773f,.005f,-13.21f+i*.516f},{.771f,.004f,.236f},plank(i%3?0x846548:0x916849));
    }
  }
  void pollinators(float t){
    for(int j=0;j<28;j++){
      float u=t*(.42f+.019f*j)+j*.687f;
      vec3 p{(j%2?1.f:-1.f)*(2.178f+.962f*cosf(u)),2.68f+.522f*sinf(1.71f*u),-7.25f+(j/2)*1.265f+.671f*sinf(u*.83f)};
      float lift=.071f*sinf(t*13+j);
      for(float s:{-1.f,1.f}){
        vec3 end=p+vec3{s*.081f,lift,.003f};
        rod(p,end,.019f,emit(j%2?0xffbc47:0x75edfc,.429f),6);
      }
      oval(p,{.024f,.039f,.034f},emit(0xffe6b2,.321f),6);
    }
  }
  void install(){
    switch(type){
      case VELVET:velvetHall();break;
      case PULSE:if(waterfront)tideHall();else fuseHall();break;
      case EXCHANGE:investmentHall();break;
      case LOUNGE:readingRoom();break;
      case ARCADE:gameHall();break;
      case DINER:canteen();break;
      case GYM:ringSide();break;
      case GALLERY:prismHouse();break;
      case WORKSHOP:garageBays();break;
      case GREENHOUSE:arbor();break;
    }
  }
  void actuate(float t){
    if(type==PULSE){if(waterfront)oceanRay(t);else pulseScanner(t);}
    if(type==EXCHANGE)tradingClocks(t);
    if(type==ARCADE)neonComets(t);
    if(type==DINER&&waterfront)shoal(t);
    if(type==GALLERY)spectrum(t);
    if(type==GREENHOUSE)pollinators(t);
  }

  void build(int k,bool port){
    if(k<0||k>=COUNT)return;
    if(type==k&&waterfront==port&&model.n)return;
    const unsigned a[COUNT]={0x30cffd,0xff2258,0xffb032,0xf0854d,0x21ffbc,0xff5934,0xff612f,0x00d7fa,0xff4933,0x39ff96};
    const unsigned b[COUNT]={0xff1788,0xffb855,0x66e4d6,0x98ffe8,0xaf54ff,0x22edfa,0x8fedff,0xf74c89,0xbbefff,0xffd675};
    type=k;key=a[k];accent=b[k];club=k<=VELVET;waterfront=port;rng=Rng(12867+k+port*391);
    if(waterfront){key=club?0x743aff:0x31eabc;accent=club?0x8bffcc:0xffba57;}
    walls.clear();lamps.clear();Mesh mesh;m=MB(&mesh);
    shell();
    if(club)night();
    else{
      service();
      if(k==EXCHANGE)exchange();
      if(k==LOUNGE)lounge();
      if(k==ARCADE)arcade(0,false);
      if(k==DINER)diner();
      if(k==GYM)gym();
      if(k==GALLERY)gallery(0,false);
      if(k==WORKSHOP)workshop();
      if(k==GREENHOUSE)greenhouse();
    }
    install();
    m.out=nullptr;
    if(model.n)model.free();
    model.upload(mesh);
  }
  void draw(MB &b,float t){
    if(type<0||!model.n)return;
    R.inst(&model,mat4());
    R.lights.insert(R.lights.end(),lamps.begin(),lamps.end());
    m=MB(b.out);
    if(club)showLights(t);
    if(type==EXCHANGE)ticker(LC::room==21&&LC::sockets>=6?0.f:t);
    if(type==ARCADE)arcade(t,true);
    if(type==GALLERY)gallery(t,true);
    if(type==WORKSHOP)displays();
    actuate(t);
    m.out=nullptr;
  }
};
static RoomArt roomArt;
// Public spaces use their own local floor, much like the subway. The
// street snapshot, vehicle and original doorway stay put during the visit.
