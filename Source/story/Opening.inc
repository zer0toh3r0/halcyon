namespace FirstNight {
static const vec3 up{0,1,0},dex{77,CURB,300.38f},front=norm(vec3{.31f,0,1}),side=cross(front,up);
static vec3 bike(float u){return {78-11*u-42*u*u,.015f,309.27f+.67f*sinf(u*PI)};}
static vec3 mark(int beat,float u){
  return host(1)+vec3{1.76f+(beat==12?4.56f*(1-u)*(1-.17f*u):0),0,.37f};
}
static vec3 notice(){return dex+vec3{.638f,1.121f,.27f};}
static vec3 phone(){return dex+front*.417f+side*.219f+up*1.292f;}
static float ease(float t){t=sat(t);return t*.45f+smooth(0.f,1.f,t)*.55f;}
// Monoline type cut into the prop. Tracks depth, lighting and focus.
static const char* letter(char c){
  switch(c){
    case 'A':return "000516364540 0343";
    case 'C':return "461605011040";
    case 'D':return "00063645413000";
    case 'E':return "46060040 0343";
    case 'F':return "000646 0333";
    case 'G':return "451605011030414323";
    case 'I':return "062646 2620 0040";
    case 'K':return "0006 0246 1340";
    case 'L':return "060040";
    case 'M':return "0006234640";
    case 'N':return "00064046";
    case 'O':return "103041453616050110";
    case 'R':return "00063645433303 2340";
    case 'S':return "46160504133342413000";
    case 'T':return "0646 2620";
    case 'U':return "060110304146";
    case 'W':return "0600234046";
    case 'X':return "0640 0046";
    case '7':return "064610";
    case '/':return "0046";
    default:return "";
  }
}
static void type(MB &m,const char *str,vec3 p,float h,float w){
  const float a=h/6;
  p=p-vec3{((float)strlen(str)-1)*h*.52f+2*a,3*a,0};
  for(;*str;str++,p.x+=h*1.04f){
    bool ink=false;vec3 prev{};
    for(const char *k=letter(*str);*k;){
      if(*k==' '){k++;ink=false;continue;}
      vec3 pt=p+vec3{(k[0]-'0')*a,(k[1]-'0')*a,0};k+=2;
      if(ink)m.cyl(prev,pt,w,w,6);
      prev=pt;ink=true;
    }
  }
}
static void shop(MB &b){
  MB m(b.out);m.X=mTrans(dex+vec3{0,0,-1.69f});
  auto steel=S(0x293a47,M_METAL,.37f,0,.62f),dark=S(0x101925,M_METAL,.35f,0,.34f),
       edge=S(0x768292,M_METAL,.3f,0,.77f),led=S(0x68ffed,M_GLOW,.31f,2.4f),
       amber=S(0xff8247,M_GLOW,.33f,2.1f),haz=S(0xde8132,M_METAL,.5f);
  m.st=dark;m.box({0,2,-1.08f},{4.25f,2.04f,1.03f});
  for(int i=0;i<24;i++){
    float y=.105f+i*.12f;
    m.st=S(i%5==1?0x374458:0x344153,M_METAL,.42f,0,.47f);
    m.box({0,y,.003f},{3.26f,.059f,.05f});
    m.st=steel;m.box({0,y-.05f,.06f},{3.26f,.009f,.018f});
  }
  m.st=steel;m.roundBox({0,.077f,.09f},{3.31f,.077f,.08f},.018f);
  m.st=dark;m.roundBox({0,3.19f,.15f},{4.24f,.36f,.25f},.046f);
  m.st=led;type(m,"DEX / MOTOR WORKS",{0,3.17f,.435f},.257f,.018f);
  for(float f:{-1.f,1.f}){
    m.st=steel;m.roundBox({f*3.58f,1.47f,.085f},{.32f,1.47f,.24f},.04f);
    m.st=edge;m.box({f*3.29f,1.48f,.177f},{.028f,1.47f,.034f});
    m.st=dark;m.box({f*3.54f,1.8f,.347f},{.083f,.86f,.05f});
    m.st=amber;m.box({f*3.54f,1.8f,.41f},{.032f,.78f,.013f});
    m.st=led;m.box({f*3.51f,3.19f,.414f},{.44f,.015f,.012f});
    for(int k=0;k<6;k++){
      m.st=k%2?dark:haz;m.box({f*3.57f,.075f+k*.14f,.343f},{.25f,.068f,.012f});
    }
    for(int k=0;k<2;k++){
      float x=(3.96f+.2f*k)*f;
      m.st=steel;m.cyl({x,0,.22f},{x,3.53f,.22f},.081f,.081f,10);
      for(float y:{.25f,1.96f,2.76f}){
        m.st=edge;m.cyl({x,y,.22f},{x,y+.065f,.22f},.096f,.096f,10);
      }
    }
    m.st=steel;m.cyl({f*3.74f,2.44f,.28f},{f*3.74f,3.56f,2.06f},.045f,.045f,8);
  }
  m.st=steel;m.box({0,3.64f,1.13f},{4.43f,.084f,1.24f});
  for(int k=-4;k<=4;k++)m.box({float(k),3.5f,1.24f},{.05f,.074f,1.11f});
  m.st=dark;m.box({0,3.51f,2.38f},{4.44f,.19f,.079f});
  m.st=amber;m.box({0,3.36f,2.465f},{4.39f,.014f,.012f});
  for(float x:{-1.5f,1.5f}){
    m.st=dark;m.box({x,3.44f,1.87f},{.91f,.062f,.135f});
    m.st=led;m.box({x,3.37f,1.87f},{.84f,.018f,.095f});
  }
  m.st=dark;m.roundBox({-2.32f,1.13f,.19f},{.287f,.39f,.112f},.02f);
  m.st=haz;type(m,"77",{-2.32f,1.25f,.312f},.144f,.014f);
  m.st=amber;type(m,"LOCKED",{-2.32f,1.038f,.321f},.057f,.005f);
  R.light(dex+vec3{-1.85f,2.58f,-.79f},{.11f,1.21f,1.48f},4.41f);
  R.light(dex+vec3{2.14f,1.54f,-.68f},{2.24f,.49f,.24f},4.4f);
  R.light(dex+vec3{1.17f,2.38f,1.29f},{1.63f,1.16f,.98f},4.51f);
  R.light(dex+vec3{-.82f,1.53f,1.83f},{.11f,.66f,.89f},3.41f);
}
static void paper(MB &b,float flip){
  MB m(b.out);
  vec3 p=notice();
  float a=-.28f+PI*flip;
  vec3 y=up*cosf(a)+vec3{0,0,sinf(a)};
  m.X=mTrans(p+up*.068f-y*.068f)*mQuat(qbasis({1,0,0},y));
  auto ink=S(0x13182a),brass=S(0xebaf46,M_METAL,.27f,.17f,.6f);
  m.st=S(0xead8b2,M_PLAIN,.76f);m.box({},{.165f,.081f,.002f});
  m.st=ink;m.box({-.117f,0,.0024f},{.048f,.081f,.00032f});
  m.st=brass;m.box({-.065f,0,.0026f},{.0016f,.081f,.00029f});
  m.cyl({-.116f,.009f,.0025f},{-.116f,.009f,.007f},.034f,.034f,28);
  m.st=ink;m.cyl({-.116f,.009f,.0071f},{-.116f,.009f,.0079f},.028f,.028f,28);
  m.st=brass;type(m,"A",{-.116f,.009f,.009f},.029f,.002f);
  type(m,"AURUM",{-.116f,-.046f,.004f},.011f,.001f);
  m.st=ink;type(m,"AURUM",{.046f,.043f,.004f},.018f,.0019f);
  m.box({.048f,.024f,.003f},{.097f,.00073f,.00041f});
  m.st=S(0xab2513);type(m,"FINAL NOTICE",{.046f,.002f,.004f},.0155f,.00137f);
  m.st=ink;
  for(int i=0;i<26;i++)m.box({.058f+i*.00343f,-.048f,.003f},{i%3?.00064f:.0013f,.011f,.00041f});
  for(int i=0;i<4;i++)m.box({-.004f,-.032f-i*.009f,.003f},{i==3?.021f:.044f,.0014f,.0005f});
  m.st=S(0xb19369);
  for(float f:{-1.f,1.f})m.cyl({0,-.015f,-.002f},{.164f*f,.079f,-.002f},.001f,.001f,6);
  m.X=mTrans(p+up*.071f);
  m.st=ink;m.cyl({-.086f,0,0},{.086f,0,0},.011f,.011f,9);
  m.cyl({0,-.005f,0},{0,-.26f,-.117f},.012f,.02f,8);
  m.st=brass;m.roundBox({0,.002f,.009f},{.034f,.013f,.004f},.002f);
}
static void handset(MB &b,Skel &sk,int beat,float u,float sec,float tm){
  vec3 *j=sk.j;
  float lift=beat<=5?0:beat==6?smooth(0.f,.44f,u):beat==9?1-smooth(.03f,.57f,u):1;
  float ring=beat==5?smooth(.14f,.26f,u):0;
  float low=beat<4?1:beat==4?1-smooth(.63f,.99f,u):beat==9?smooth(.17f,.83f,u):0;
  vec3 x=norm(lerpM(side,-front,lift)),y=norm(up+front*(.5f*(1-lift)));
  vec3 pos=lerpM(phone()-up*(.32f*low)-front*(.22f*low),
                 j[J_HEAD]+side*.125f+front*.05f-up*.024f,lift);
  pos+=up*(.003f*sinf(2*tm))+side*(.0031f*ring*sinf(sec*70.f));
  // Orient the telephone against the palm as the wrist lifts to the ear.
  // J_PMR is a normal, not a fingertip. Drive the elbow forward and down.
  vec3 palm=norm(cross(x,y));
  j[J_SHR]+=(front*.009f-up*.015f)*lift;
  j[J_HAR]=lerpM(pos-y*.074f+side*.012f-palm*.032f,
                  j[J_HEAD]+side*.129f+front*.061f-up*.081f,lift);
  j[J_ELR]=ik2(j[J_SHR],j[J_HAR],UARM,FARM,norm(front*(.32f+.68f*lift)-up*(1-.5f*lift)+side*.51f));
  j[J_PMR]=j[J_HAR]+palm*.078f;
  vec3 along=norm(projPlane(j[J_HAR]-j[J_ELR],palm)),thumb=cross(along,palm);
  pos=lerpM(pos,j[J_HAR]+along*.072f+palm*.032f-thumb*.018f,lift);
  y=norm(lerpM(y,along*.77f-thumb*.64f,lift));
  x=norm(cross(y,palm));
  MB m(b.out);m.X=mTrans(pos)*mQuat(qbasis(x,y));
  auto rim=S(0x87a9ac,M_METAL,.24f,0,.81f),glass=S(0x081320,M_METAL,.21f,0,.28f);
  m.st=rim;m.roundBox({},{.047f,.088f,.008f},.004f);
  m.st=glass;m.roundBox({0,0,.007f},{.045f,.086f,.003f},.002f);
  m.roundBox({0,0,-.008f},{.046f,.086f,.004f},.0025f);
  m.st=rim;for(int k=0;k<2;k++)m.cyl({.029f,.066f-k*.02f,-.01f},{.029f,.066f-k*.02f,-.015f},.008f,.008f,12);
  m.st=S(0x7afff5,M_GLOW,.31f,1.14f);m.box({0,-.073f,-.013f},{.018f,.001f,.001f});
  if(beat!=5||ring<=0)return;
  auto aqua=S(0x70ffe9,M_GLOW,.24f,1.03f*ring),hot=S(0xff5246,M_GLOW,.23f,1.39f*ring);
  m.st=aqua;
  type(m,"SLEDGE",{0,.014f,.0117f},.0118f,.00107f);
  type(m,"INCOMING",{0,.063f,.0113f},.0057f,.00044f);
  m.box({0,-.071f,.011f},{.012f,.00065f,.00047f});
  for(int i=0;i<21;i++){
    float h=.002f+.009f*(.5f+.5f*cosf(i*3.71f+sec*14))*(1-fabsf(i-10.f)*.088f);
    m.box({(i-10)*.0032f,.04f,.0114f},{.00082f,h,.0008f});
  }
  for(float f:{-1.f,1.f}){
    m.st=f>0?aqua:hot;
    m.cyl({.019f*f,-.035f,.011f},{.019f*f,-.035f,.0123f},.012f,.012f,18);
    m.st=glass;
    m.cyl({.019f*f-.005f,-.035f,.013f},{.019f*f+.005f,-.035f,.013f},.0013f,.0013f,6);
    if(f>0)m.cyl({.019f,-.04f,.013f},{.019f,-.03f,.013f},.0013f,.0013f,6);
  }
  R.light(pos+cross(x,y)*.103f,{.02f,.19f*ring,.22f*ring},.76f);
}
static void motor(MB &b,const Snap &s,const View &v,float u,bool parked){
  VehS o{};o.kind=VK_SPORTBIKE;o.col=rgb(0x215469);
  o.p=parked?dex+vec3{1.29f,0,.078f}:bike(u);
  o.q=qaxis(up,-PI+(parked?0:.056f*cosf(u*PI)));
  for(float &a:o.susp)a=BIKE_SAG;
  o.ex[BX_KICK]=parked?1.f:0;
  float d=len(v.eye-o.p);
  if(!parked){
    o.driver=DR_PLAYER;o.lights=VL_HEAD;o.engine=true;
    o.spinF=o.spinR=(78-o.p.x)/.315f;
    Look l=skaterLook();l.lcClock=s.t;l.lcSeated=true;
    Skel sk=riderSkel(o,l,0);drawPerson(b,sk,l,lodFor(d));
    R.light(o.p+vec3{-3.24f,.6f,0},{1.6f,2.1f,2.56f},5.7f);
    R.light(o.p+vec3{1.04f,.64f,0},{1.19f,.04f,.04f},2.1f);
  }
  drawBike(o,v,d);
}
static void player(MB &b,const Snap &s,const View &v,int beat,float u,float sec){
  bool atShop=beat<10;
  vec3 p=atShop?dex:mark(beat,u);
  vec3 f=atShop?front:norm(host(1)-p),r=cross(f,up);
  float speed=beat==12?(1.53f-.44f*u)*(1-smooth(.83f,1.f,u)):0;
  Look l=skaterLook();l.lcClock=s.t;l.lcMotion=sat(speed*.155f);
  float phase=beat==12?(mark(12,0).x-p.x)*4.75f/l.scale:0;
  Skel sk=walkSkel(p,heading(f),phase,speed,0,0,false,l,900);
  vec3 *j=sk.j;
  float pitch=.067f,glance=0;
  if(atShop){
    shop(b);
    motor(b,s,v,u,true);
    float flip=beat<4?0:beat==4?smooth(.803f,.98f,u):1;
    paper(b,flip);
    float reach=beat==4?smooth(.644f,.799f,u):beat==5?1-smooth(.03f,.24f,u):0;
    if(reach>0){
      float a=-.28f+PI*flip;
      vec3 corner=notice()+vec3{-.153f,.068f-.13f*cosf(a),-.13f*sinf(a)};
      j[J_HAL]=lerpM(j[J_HAL],corner+vec3{-.055f,-.035f,.035f},reach);
      j[J_ELL]=ik2(j[J_SHL],j[J_HAL],UARM,FARM,norm(-r*.53f-up-f*.28f));
      j[J_PML]=lerpM(j[J_PML],corner,reach);
    }
    handset(b,sk,beat,u,sec,s.t);
    float read=beat==2?smooth(.27f,.84f,u):beat==3?1:beat==4?1-smooth(.75f,1.f,u):0;
    float call=beat==4?smooth(.76f,1.f,u):beat==5?1:beat==6?1-smooth(.03f,.66f,u):0;
    pitch=-.034f-.48f*read-.58f*call;
    glance=-.6f*read+.28f*call;
    if(beat==7){glance=-.17f*smooth(.16f,.67f,u);pitch-=.117f*sinf(PI*u);}
    if(beat==8)glance=-.17f*(1-u);
    if(beat==9){pitch-=.29f*sinf(PI*u);glance-=.57f*smooth(.52f,1.f,u);}
  }else{
    vec3 a=host(1);
    R.light(a+vec3{2.1f,2.91f,-1.62f},{2.1f,1.44f,1.13f},6.6f);
    R.light(a+vec3{1.78f,2.58f,2.82f},{1.25f,1.72f,2.11f},6.2f);
    R.light(a+vec3{-1.21f,2.27f,.12f},{3.29f,.22f,.13f},5.4f);
    R.light(p+vec3{1.11f,2.13f,.26f},{.15f,1.93f,2.16f},3.85f);
    lcDrawCast(b,s,v,C_SLEDGE,a,heading(p-a),beat==13||beat==14||beat==16);
    if(beat==17){glance=.21f*sinf(u*PI);pitch-=.23f*sinf(u*PI);}
    if(beat>=18)pitch+=.053f*(beat==18?smooth(.35f,.83f,u):1);
  }
  Mood mood{};mood.lcClock=s.t;mood.brow=-.23f;if(atShop)mood.callHand=1;
  if((beat==6||beat==8||beat==15)&&speechBus::speaks("DEX")){
    speechBus::perform(mood,s.t);pitch+=sinf(s.t*6.8f)*.023f;
  }
  j[J_LOOK]=j[J_HEAD]+norm(f+up*(pitch+.013f*sinf(1.43f*s.t))+r*(glance+.037f*sinf(s.t*1.14f)))*.20f;
  drawPerson(b,sk,l,lodFor(len(v.eye-p)),mood);
}
} // FirstNight
static View openingCamera(int beat,float u,float seconds){
  View v;v.live=false;v.fade=1;v.sat=1.054f;
  auto frame=[&](int cut,vec3 eye,vec3 at,float fov,float dof=0.f,float roll=0.f){
    v.shot=7300+cut;v.eye=eye;v.at=at;v.fov=fov;v.dof=dof;v.roll=roll;
    v.focus=len(at-eye);
  };
  float q=FirstNight::ease(u);
  vec3 p=FirstNight::dex,a=host(1),d=FirstNight::mark(beat,u);
  if(beat<=1){
    // Needle crown / Aurum / Tidal Artery / the Ring / Lowmarket rail.
    float t=beat?u:0;
    if(t<.221f){
      float z=FirstNight::ease(t/.221f);
      frame(0,{301+52*z,272-54*z,76-18*z},{358,267-16*z,-47},.976f,0,-.013f);
    }else if(t<.398f){
      float z=FirstNight::ease((t-.221f)/.177f);
      frame(1,{320,34-21*z,38-26*z},{298,24-15*z,17-10*z},1.13f);
    }else if(t<.599f){
      float z=FirstNight::ease((t-.398f)/.201f);
      vec3 eye=vec3{320,6.94f-z*4.9f,0}+yawDir(-.24f)*(14*z-3);
      frame(2,eye,eye+yawDir(-.44f+.16f*z)*37+vec3{0,6.1f,0},1.09f);
    }else if(t<.764f){
      float z=FirstNight::ease((t-.599f)/.165f);
      frame(3,{-780,6.1f-2*z,-274-32*z},{-780,7,-365-28*z},1.05f);
    }else{
      float z=FirstNight::ease((t-.764f)/.236f);
      frame(4,{97-24*z,5.07f-3.43f*z,311.67f-2.21f*z},
              {68-23*z,5.3f-2.92f*z,308.7f-4.74f*z},.977f);
    }
  }else if(beat==2){
    frame(5,p+vec3{-1.57f+2.06f*q,1.52f-.42f*q,4.52f-1.67f*q},
            p+vec3{.53f-.2f*q,1.89f-.39f*q,0},.937f,.134f);
  }else if(beat==3){
    frame(6,p+vec3{1.37f-.31f*q,1.29f+.29f*q,1.62f-.39f*q},
            p+vec3{.12f,1.51f,.032f},.508f,.4f);
    v.focus-=.064f;
  }else if(beat==4){
    vec3 n=FirstNight::notice();
    frame(7,n+vec3{-.115f+.2f*q,.174f,.701f-.135f*q},
            n+vec3{0,.011f+.039f*smooth(.8f,1.f,u),0},.488f,.147f,-.045f+.046f*q);
  }else if(beat==5){
    vec3 n=FirstNight::phone();
    frame(8,n-FirstNight::front*(.382f-.065f*q)+FirstNight::up*(.183f-.053f*q)+FirstNight::side*(.071f-.057f*q),
            n-FirstNight::up*.003f,.619f,.157f,-.08f+.065f*q);
  }else if(beat==6||beat==7){
    float z=beat==6?.21f*q:.21f+.79f*q;
    frame(9,p+vec3{-.99f+.72f*z,1.47f+.12f*z,1.73f-.48f*z},
            p+vec3{.044f,1.514f+.04f*z,.035f},.57f,.395f);
    v.focus-=.058f;
  }else if(beat==8||beat==9){
    float z=beat==8?q*.34f:.34f+.66f*q;
    frame(10,p+vec3{1.01f+.89f*z,1.48f-.21f*z,.91f+z*.91f},
             p+vec3{.043f+.246f*z,1.57f-.29f*z,.06f},.491f+.17f*z,.367f);
    v.focus-=.058f;
  }else if(beat==10){
    vec3 n=FirstNight::bike(u);
    frame(11,n+vec3{.22f+4.49f*q,.58f+1.41f*q,2.52f-.85f*q},
             n+vec3{-.21f-.99f*q,.83f+.08f*q,0},.84f+.124f*q,.102f,.035f*(1-q));
    v.focus-=.64f*q;
  }else if(beat<=12){
    float z=beat==11?0:q;
    frame(12,a+vec3{7.77f-5.01f*z,3.54f-2.14f*z,-5.27f+2.32f*z},
             a+vec3{.20f+.70f*z,3.91f-2.72f*z,-4.07f+4.14f*z},.942f-.16f*z,.128f*z);
  }else if(beat==13){
    frame(13,a+vec3{1.98f-.54f*q,1.51f+.13f*q,-1.19f+.27f*q},
             a+vec3{.147f,1.55f+.082f*q,-.024f},.543f,.351f);
  }else if(beat==14||beat==16){
    float z=beat==14?.52f*q:.52f+.48f*q;
    frame(14,a+vec3{1.273f-.247f*z,1.57f+.13f*z,-.62f+.31f*z},
             a+vec3{.11f,1.709f,.01f},.518f,.417f);
    v.focus-=.04f;
  }else if(beat==15){
    frame(15,d+vec3{-1.33f+.07f*q,1.66f,-.99f+.28f*q},
             d+vec3{-.117f,1.538f,-.019f},.518f,.352f);
  }else if(beat==17){
    frame(16,a+vec3{.6f+.77f*q,1.11f+.31f*q,-3.04f+.44f*q},
             a+vec3{.87f+.07f*q,1.283f+.105f*q,.146f},.657f,.189f);
  }else{
    float z=beat==18?q*.89f:.89f+.11f*q;
    frame(17,d+vec3{-1.199f+.24f*z,1.519f+.12f*z,-1.06f+.54f*z},
             d+vec3{-.098f,1.552f+.05f*z,-.039f},.492f,.404f);
    v.focus-=.032f;
  }
  (void)seconds;
  return v;
}
static void openingStage(Snap &s,const View &v,int beat){
  if(beat==0||beat==11){s.pos=v.eye;return;}
  vec3 p=beat==1?v.eye:beat<10?FirstNight::dex:beat==10?v.at:host(1)+vec3{1,0,0};
  s.pos=p;
  float r=beat==1?1.9f:beat==10?2.45f:5.2f;
  for(auto &n:s.npc)if(n.id>=0&&(len2(n.p-p)<r*r||len2(n.p-v.eye)<4.f))n.id=-1;
  for(auto &c:s.veh_)if(c.kind>=0&&(len2(c.p-p)<(r+1)*(r+1)||len2(c.p-v.eye)<9.f))c.kind=-1;
}
static void openingDraw(MB &b,const Snap &s,const View &v,int beat,float u,float seconds){
  if(beat<=1||beat==11)return;
  if(beat==10){FirstNight::motor(b,s,v,u,false);return;}
  FirstNight::player(b,s,v,beat,u,seconds);
}




static void draw(MB &b,const Snap &s,const View &v){
  int n=mission?mission:progress+1;
  bool show=!mission&&announced&&n<=21&&n%7!=0&&n!=14&&!hero.dead;
  show|=scene&&streetScene;
  if(n>21||n<=0)return;
  auto actor=[&](int id,vec3 p,bool talking=false){if(len2(v.eye-p)<74*74)lcDrawCast(b,s,v,id,p,heading(hero.p-p),talking);};
  if(show&&n!=14)actor(role(n),contact(),scene&&!speech.empty()&&strcmp("DEX",speech[cursor].name));
  if(!mission)return;
  if(phase==DECK||phase==BOOK||phase==SIGNING){
    if(!show)actor(C_BROKER,contact());
    actor(C_WRENCH,bookPoint()+vec3{-4,0,3});
  }
  if(phase==GRAB||phase==BOOK||phase==SIGNING){
    if(phase!=GRAB){roomArt.m=MB(b.out);roomArt.callLedger(item+vec3{0,.02f,0},6,6,false,gTime);roomArt.m.out=nullptr;return;}
    MB a=b;a.X=mTrans(item);bool book=phase!=GRAB;
    a.st=S(0x12182b,M_METAL,.24f);a.roundBox({0,.087f,0},{.32f,.082f,.213f},.024f);
    a.st=S(book?0xeca94b:0x47fbfd,M_GLOW,.31f,.68f);
    a.box({0,.114f,0},{.322f,.006f,.215f});
    for(int i=0;i<6;i++){a.st=S(GANG_VEH_COL[i][0],M_GLOW,.4f,.82f);
      float x=(i-2.5f)*.082f;a.cyl({x,.165f,0},{x,.176f,0},.028f,.028f,12);}
  }
}
static void overlay(GLuint fb,int w,int h){
  if(!scene&&visitHall.active())return;
  if(!scene&&deadline<0)return;
  ink.begin(fb,w,h);float x=ink.W*.5f,H=ink.H;
  auto C=[](unsigned c,float a=1){return Ink::C(c,a);};
  const unsigned deep=0x060b19,white=0xf5f2e7;
  if(scene&&!speech.empty()){
    auto &l=speech[cursor];bool card=l.name[0]=='#';
    bool memory=phase==OUTRO&&cursor==0&&(portrait==9||portrait==10||portrait==13);
    ink.box(0,0,ink.W,H,0,C(card?deep:memory?0xd68515:deep,card?.95f:memory?.38f:.14f));
    ink.box(0,0,ink.W,54,0,C(0x030610,.95f));
    ink.box(0,H-48,ink.W,48,0,C(0x030610,.95f));
    ink.text(FN_CAPS,15,38,27,C(GOLD),"L A S T    C A L L");
    ink.text(FN_CAPS,15,ink.W-38,27,C(white),fmt("%02d    /    %s",portrait,ep[portrait].name),1);
    if(card){
      ink.fit(FN_STEN,57,x,H*.37f,C(GOLD),l.name+1,ink.W-88,0);
      ink.box(x-42,H*.435f,84,2,0,C(GOLD));
      int j=0;std::string t=l.text;
      while(!t.empty()){
        auto z=t.find('\n');ink.fit(FN_BODY,23,x,H*.49f+33*j++,C(white),t.substr(0,z),ink.W-60,0);
        if(z==std::string::npos)break;t=t.substr(z+1);
      }
    }else{
      if(memory)ink.text(FN_STEN,62,x,H*.40f,C(GOLD),portrait==13?"DEAD AIR":"MORNING",0,Hud::ol(2));
      float width=std::min(800.f,ink.W-88),xx=x-width/2;
      auto lines=ink.wrap(FN_BODY,22,l.text,width-56);
      float y=H-122-28*lines.size();
      ink.box(xx,y,width,H-y-59,5,C(deep,.92f));ink.box(xx,y,4,H-y-59,1,C(GOLD));
      ink.text(FN_CAPS,17,xx+26,y+25,C(strcmp(l.name,"DEX")?GOLD:0x6dfff6),l.name);
      int i=0;for(auto &ln:lines)ink.fit(FN_BODY,22,xx+26,y+54+28*i++,C(white),ln,width-54);
    }
    ink.text(FN_CAPS,13,38,H-23,C(0x99a8bd),fmt("%02d    /    %02d",cursor+1,int(speech.size())));
    ink.text(FN_CAPS,14,ink.W-38,H-23,C(white),Gamepad::connected?"A   NEXT       HOLD B   SKIP":"E   NEXT       HOLD SPACE   SKIP",1);
    ink.box(0,H-3,ink.W*(skip>0?sat(skip/.7f):(cursor+1.f)/speech.size()),3,0,C(GOLD));
  }else if(mission&&deadline>=0){
    int t=(int)ceilf(deadline);
    ink.box(x-120,14,240,40,4,C(deep,.89f));
    ink.text(FN_CAPS,15,x,34,C(t<75?0xff5842:GOLD),fmt("BOOK CLOSES 4:59     %02d:%02d",t/60,t%60),0);
  }
  ink.flush();
}
static const int oeCue[]={0,230,231,232,233,234,235,1,236,237,0,0,0,2,3,4,5,238,239,0};
static const int oeFrames[]={0,90720,411680,657760,823920,1017680,1114960,1149600,1262240,1308400,1387680,1492080,1569120,1655520,1849040,1962400,2015760,2083520,2254000,2389920,2433600};
// Last Call / New Game only. The bank retains the original dialogue order.
// Seconds within a shot are independent of both world time and time of day.
static float openingSpan=0,openingAge=0,openingFade=0;
static int openingShot=-1;
static std::string openingCaption;
static bool openingBuzz=false;
static void roll(int k){
  speechBus::hush();
  openingBeat=k;openingAge=openingU=0;openingTime=oeFrames[k]/24000.f;
  openingSpan=(oeFrames[k+1]-oeFrames[k])/24000.f;
  if(oeCue[k]){
    auto &c=VO::lines[k==7?240:oeCue[k]-1];
    speechBus::scene({c.name.c_str(),c.words.c_str()});
  }
}
static void startOpening(){
  speechBus::reset();speechBus::freeze(false);
  speech.clear();cursor=0;resume={};streetScene=false;
  scene=opening=true;portrait=1;openingShot=-1;skip=sceneTime=openingFade=0;
  openingBuzz=false;gEnv.hour=21.3f;
  auto &track=VO::lines[239];
  LCVoice::reel.store(track.pcm.data());LCVoice::reelEnd.store(int(track.pcm.size()));
  roll(0);LCVoice::reelAt.store(0);
}
static bool rollOpening(const Input &in,float dt){
  openingAge+=dt;
  skip=in.down[K_OLLIE]?skip+dt:0;
  if(openingBeat==5&&openingAge>=.64f&&!openingBuzz){openingBuzz=true;snd.play(SX_PAGER,1.15f);}
  if(skip>.7f || (openingAge>.11f&&in.hit[K_ACT]) || speechBus::over(openingAge,openingSpan)){
    if(skip>.7f||openingBeat==19){
      LCVoice::reelAt.store(-1);
      opening=false;openingFade=.6f;
      speechBus::hush();
      finishOpening();return true;
    }
    roll(openingBeat+1);
  }
  openingU=sat(openingAge/openingSpan);
  openingTime=oeFrames[openingBeat]/24000.f+openingAge;
  LCVoice::reelAt.store(int(openingTime*24000));
  return false;
}
static void openingTitles(GLuint fb,int w,int h){
  const int k=openingBeat;
  const float t=openingAge,left=openingSpan-t;
  bool card=k==0||k==11;
  ink.begin(fb,w,h);
  const float W=ink.W,H=ink.H,x=W*.5f;
  const unsigned deep=0x060b19,white=0xf5f2e7;
  auto C=[](unsigned c,float a=1){return Ink::C(c,a);};
  float fade=k==19?smooth(.54f,1.54f,t):k==1||k==12?1-smooth(.02f,.72f,t):
             k==10?smooth(0.f,.55f,.55f-left):0;
  if(card){
    ink.box(0,0,W,H,0,C(deep));
    const auto &l=firstCards[k==11?1:0];
    float opacity=smooth(0.f,.38f,t)*smooth(.01f,.36f,left);
    ink.fit(FN_STEN,57,x,H*.37f,C(GOLD,opacity),l.name+1,W-88,0);
    float bar=42*smooth(.0f,.65f,t);
    ink.box(x-bar,H*.435f,2*bar,2,0,C(GOLD,opacity));
    int j=0;std::string txt=l.text;
    while(!txt.empty()){
      auto z=txt.find('\n');
      ink.fit(FN_BODY,23,x,H*.49f+33*j,C(white,opacity*smooth(.02f,.34f,t-j*.045f)),txt.substr(0,z),W-60,0);
      if(z==std::string::npos)break;txt=txt.substr(z+1);++j;
    }
  }else if(fade>0)ink.box(0,0,W,H,0,C(0x02040a,fade));
  const float bars=std::min(H*.085f,60.f);
  ink.box(0,0,W,bars,0,C(0x030610,.99f));
  ink.box(0,H-bars,W,bars,0,C(0x030610,.99f));
  const float opacity=1-fade;
  ink.text(FN_CAPS,15,38,bars*.5f,C(GOLD,opacity),"L A S T    C A L L");
  ink.text(FN_CAPS,15,W-38,bars*.5f,C(white,opacity),"01    /    FURNACE RITES",1);
  if(oeCue[k]){
    const auto &c=VO::lines[oeCue[k]-1];
    const std::string &text=c.words;
    size_t a=0,b=text.size();
    float now=VO::active()?LCVoice::position():t;
    auto part=[&](float at,const char *next){
      auto p=text.find(next);
      if(p!=std::string::npos){if(now<at)b=std::min(b,p-1);else a=p;}
    };
    if(k==1){part(4.93f,"The crews fight.");part(9.03f,"That's not a city.");}
    if(k==2){part(3.83f,"I used to");part(7.46f,"Same roads.");}
    if(k==3)part(3.69f,"That's not");
    if(k==4)part(2.94f,"Miss a payment");
    if(k==13)part(3.69f,"and drove it");
    if(k==17)part(4.47f,"to other people's money.");
    if(k==18)part(2.68f,"I'm going");
    const auto fragment=text.substr(a,b-a);
    float width=std::min(762.f,W-80);
    auto lines=ink.wrap(FN_BODY,22,fragment,width-52);
    const float hh=56+27*lines.size(), y=H-bars-hh-10, xx=x-width/2;
    float alpha=opacity*smooth(0,.12f,t)*smooth(0,.17f,std::min(left,c.pcm.size()/24000.f+.49f-t));
    Ink::Dim dim(ink,alpha);
    ink.box(xx,y,width,hh,5,C(deep,.9f));ink.box(xx,y,3,hh,1,C(GOLD));
    ink.text(FN_CAPS,17,xx+24,y+22,C(c.name=="DEX"?0x6dfff6:GOLD),k==7?"SLEDGE    /    IFONE":c.name);
    int i=0;for(auto &ln:lines)ink.fit(FN_BODY,22,xx+24,y+50+27*i++,C(white),ln,width-48);
  }
  ink.text(FN_CAPS,13,38,H-bars*.5f,C(0x94a7ba,opacity),"PROLOGUE");
  ink.text(FN_CAPS,14,W-38,H-bars*.5f,C(white,opacity),Gamepad::connected?"A   NEXT       HOLD B   SKIP":"E   NEXT       HOLD SPACE   SKIP",1);
  ink.box(0,H-3,W*(skip>0?sat(skip/.7f):sat(openingTime*24000/oeFrames[20])),3,0,C(GOLD,opacity));
  ink.flush();
}


} // LC

namespace LCCrew { static bool indoors(){return visitHall.active();} }

