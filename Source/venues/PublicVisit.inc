struct PublicVisit {
  int id=-1;
  struct Guest{vec3 pos;float heading,seed;int pose;Look look;};
  std::vector<Guest> guests;
  vec3 pos,v;
  float yaw=0,pitch=0,time=0,phase=0,tip=0,wait=0;
  bool first=true,dance=false,help=true;
  std::string note;
  bool active()const{return id>=0;}
  int type()const{return venues[id].type;}
  bool club()const{return type()<2;}
  bool exitZone()const{return pos.z>10.9f&&fabsf(pos.x)<2.33f;}
  // Story state survives re-entry while the same objective is live. Ordinary
  // visits have their own activity state, cleared when the player leaves.
  struct CallRoom {
    int epoch=-1,n=0,stage=0,points=0,streak=0;
    float pa=0,open=0,ready=0,celebration=0;
    bool playing=false,oldFirst=true,started=false;
    Look partner{},host{};
  } deal;
  int callId()const{
    if(id<0)return 0;
    if(id==9&&LC::mission==0&&LC::progress>=15)return 115;
    if(LC::roomDone)return 0;
    switch(LC::room){
      case 4:return id==6?4:0;
      case 5:return id==7?5:0;
      case 7:case 21:return id==2?LC::room:0;
      case 9:return id==4?9:0;
      case 10:return id==1?10:0;
      case 11:return id==11?11:0;
      case 14:return id==0?14:0;
      case 15:return id==9?15:0;
      case 16:return id==5?16:0;
      default:return 0;
    }
  }
  bool callLens()const{
    int n=callId();
    return n==5||n==14||n==15||n==115||(n==11&&!deal.stage);
  }
  bool callBook()const{return id==2&&(callId()==7||callId()==21);}
  bool callCloseup()const{
    return id==2&&(LC::scene||(callBook()&&LC::mission==callId()&&roomUse()));
  }
  vec3 callTarget()const{
    switch(callId()){
      case 4:return {-2.6f,1.52f,-1.24f};                 // ropes
      case 5:return {4.43f,1.42f,4.406f};                 // Prism, island 3
      case 7:case 21:return {0,1.21f,-9.21f};
      case 9:return {-3.25f,deal.stage?.81f:1.55f,6.99f}; // cabinet 4
      case 10:return deal.stage?vec3{-7.02f,.91f,0}:vec3{0,.05f,1.9f};
      case 11:return {9.485f,1.46f,6.77f};                // service wall
      case 14:return {0,1.52f,-8.97f};                    // booth master switch
      case 15:case 115:return {3.41f,1.43f,4.69f};        // aisle side of bed
      case 16:return {0,1.31f,-9.17f};
      default:return {};
    }
  }
  float callDistance()const{return len(flat(callTarget()-pos));}
  bool roomUse()const{
    int n=callId();
    if(!n||callDistance()>(n==10&&!deal.stage?2.97f:2.33f))return false;
    vec3 d=flat(callTarget()-pos);
    if(callBook()&&pos.z<-8.8f)return false;
    if(n==10&&deal.stage&&pos.x>-5.55f)return false;
    if(n==9&&pos.z<6.85f)return false;
    if(n==14&&(pos.z<-8.8f||deal.pa<11.5f))return false;
    if(!callLens())return true;
    if(!LC::lens||!first)return false;
    if(len2(d)>.035f&&dot(yawDir(yaw),d)<.46f*len(d))return false;
    // Keep the pickup on the aisle side, even if approached from behind.
    if(n==5&&pos.x>4.78f)return false;
    if((n==15||n==115)&&pos.x>3.32f)return false;
    return true;
  }
  bool callBlocked(vec3 p)const{
    if(id==2&&(callBook()||LC::roomDone))
      return len2(p-vec3{0,0,-10.51f})<.58f||(fabsf(p.x)<4.8f&&p.z<-12.78f);
    switch(callId()){
      case 4: return false;
      case 10:
        if(!deal.stage&&p.x<-5.18f&&fabsf(p.z)<2.37f)return true;
        if(len2(p-vec3{.93f,0,.15f})<.47f)return true;
        return len2(p-vec3{-5.58f,0,2.4f})<.47f;
      case 11:return p.x>9.44f&&fabsf(p.z-6.77f)<1.32f;
      case 16:return fabsf(p.x)<4.4f&&p.z<-13.f;
    }
    return false;
  }
  void callEnter(){
    int n=callId();deal.celebration=0;if(!n)return;
    if(n!=deal.n||deal.epoch!=LC::roomEpoch){
      deal=CallRoom{};deal.n=n;deal.epoch=LC::roomEpoch;
      Rng r(4270+n);auto &q=deal.partner;q=citizenLook(r);
      q.hatT=q.bag=q.hold=q.beard=0;q.glasses=n==10;q.fem=n==10;
      q.hairT=n==10?4:7;q.topT=n==10?2:6;q.age=.04f;q.bulk=n==10?.88f:1.28f;
      q.hair=rgb(n==10?0xd671b2:0x231921);q.top=rgb(n==10?0x831047:0x272535);
      q.top2=q.trim=rgb(n==10?0xffbe6a:0xdf3151);q.pants=rgb(0x171424);
      q.shoe=rgb(0xe9e2d4);q.stripes=true;q.sole=rgb(0xd73758);
      auto &b=deal.host;b=citizenLook(r);b.hatT=b.bag=b.hold=0;b.glasses=true;
      b.topT=4;b.top=rgb(0x202231);b.pants=rgb(0x121111);b.bulk=1.35f;
    }
    if(!deal.started&&n==LC::mission){
      if(n==4||n==5||n==9||n==10||n==11||n==15)speechBus::once(n,0);
    }
    if(n==5&&!deal.started)first=false;
    deal.started=true;
    if(n==115)return;
    // Reserve reach and camera space. Everything outside the interaction
    // stays populated, including the DJ and bartender during lockdown.
    vec3 aim=flat(callTarget());
    guests.erase(std::remove_if(guests.begin(),guests.end(),[&](const Guest &g){
      vec3 p=g.pos;
      if(callBook()&&p.z<-7.f&&fabsf(p.x)<2.9f)return true;
      if(g.pose==2)return false;
      if(n==10&&((fabsf(p.x)<2.5f&&fabsf(p.z-1)<3.3f)||(p.x<0&&fabsf(p.z)<3.1f)))return true;
      if(n==11&&p.x>3.9f&&p.z>5.5f)return true;
      if(n==14&&p.z<-6.f&&fabsf(p.x)<2.35f)return true;
      return len2(p-aim)<6.5f;
    }),guests.end());
  }
  void callFinish(const char* feedback){
    if(deal.n==4||deal.n==5||deal.n==9||deal.n==10||deal.n==11||deal.n==15||deal.n==16)speechBus::once(deal.n,1);

    LC::roomDone=true;
    tell(feedback);deal.playing=false;
    if(id==5||id==6){
      deal.celebration=2.7f;snd.play(SX_CHEER,.56f);
    }
    if(id==2&&deal.n==21)deal.celebration=2.25f;
  }
  bool callMatch()const{return !deal.stage&&(callId()==4||callId()==9||callId()==10);}
  void callStop(){
    deal.playing=false;first=deal.oldFirst;dance=false;wait=.34f;
  }
  void callUse(){
    int n=callId();
    if(!n||LC::scene||deal.playing||deal.ready>0)return;
    if(!roomUse()){
      if(n==14&&deal.pa<11.5f)return;
      if(n==115&&callDistance()>5.f)return;
      if(callLens()&&!first)tell(Gamepad::connected?"RS    /    FIRST PERSON    /    HOUSE LENS":"Y    /    FIRST PERSON    /    HOUSE LENS");
      else if(n==9&&pos.z<6.85f)tell("USE THE FRONT OF THE CABINET");
      else tell(callDistance()>2.33f?"GET CLOSER":"FACE THE HOUSE MARK");
      return;
    }
    deal.ready=.18f;
    if(callMatch()){
      deal.playing=true;deal.points=deal.streak=0;deal.oldFirst=first;dance=n==10;first=n!=10;
      activity.open(id,true);
      pos=n==4?vec3{-1.59f,0,-1.24f}:n==9?vec3{-3.25f,0,8.16f}:vec3{-.82f,0,1.16f};
      yaw=n==4?PI:n==9?-PI*.5f:-.65f;
      pitch=n==4?-.24f:n==9?.048f:.069f;
      v={};tip=0;snd.play(SX_CLICK,.52f);return;
    }
    switch(n){
      case 5:callFinish("REPLICA IN PLACE    /    ORIGINAL SECURED");break;
      case 7:case 21:
        if(!LC::mission){v={};LC::meet();return;}
        if(LC::mission!=n)break;
        if(n==7)callFinish("TWO MARKERS    /    STILL YOURS");
        else if(LC::sockets<6){
          ++LC::sockets;deal.ready=.32f;
          snd.play(SX_CLICK,.68f,0,.89f+.13f*LC::sockets);
          if(LC::sockets==6)callFinish("SIX CALLS    /    THE BOOK IS OPEN");
        }
        break;
      case 9:if(deal.open>.57f)callFinish("GHOST TOKEN    /    MEMORY  01");break;
      case 10:callFinish("VIP    /    MEMORY CASE SECURED");break;
      case 11:
        if(!deal.stage){deal.stage=1;deal.open=0;tell("COLD STORAGE    /    UNSEALED");snd.play(SX_DOOR,.45f);}
        else if(deal.open>.57f)callFinish("VEIL    /    COLD CASE SECURED");
        break;
      case 14:snd.play(SX_DOOR,.6f);speechBus::clear();callFinish("SIGNAL CUT    /    DOORS RELEASED");break;
      case 15:callFinish("EDEN POLLEN    /    CRATE SEALED");break;
      case 16:callFinish("AURORA    /    SPECIAL SERVED");break;
      case 115:tell(LC::harvest()?"EDEN POLLEN    /    +2":"EDEN POLLEN    /    ALREADY HARVESTED TONIGHT");break;
    }
  }
  bool callTick(const Input &key,float dt){
    deal.celebration-=dt;
    int n=callId();
    if(LC::scene)return true;
    if(!n)return false;
    if(deal.epoch!=LC::roomEpoch||n!=deal.n)callEnter();
    deal.ready-=dt;
    if(n==5&&first&&callDistance()<6.f)speechBus::once(n,1);
    if(n==10&&!deal.stage&&callDistance()<5.f)speechBus::once(n,1);
    if(n==11&&deal.stage)speechBus::once(n,1);
    if(n==16&&callDistance()<6.f)speechBus::once(n,0);
    if(n==14){
      float a=deal.pa;deal.pa+=dt;
      if(a==0&&dt>0){
        const LC::Line messages[]={{"AURELIA    /    PA","Good evening, Halcyon. Tonight's special is a complete liquidation."},{"AURELIA    /    PA","You brought me four markers, Dex. You're a natural. Don't stop now."},{"DEX","I'm not here to deliver."},{"AURELIA    /    PA","No? Then who's going to open the door?"},{"AURELIA    /    PA","Two more. Then we'll see whose name is on the night."}};
        const float ends[]={0,3.36f,6.86f,9.f,11.5f,15.2f};
        for(int i=0;i<5;i++)speechBus::add(messages[i].name,messages[i].text,speechBus::PA+i,ends[i+1]-ends[i]);
      }
      if(a<11.5f&&deal.pa>=11.5f)snd.play(SX_DOOR,.82f,0,.68f);
    }
    if(deal.stage)deal.open=std::min(1.f,deal.open+dt*1.68f);
    return false;
  }
  bool callCamera(View &cam)const{
    if(callCloseup()){
      cam.fade=1;cam.shot+=130;
      // The counter side of both shots stays clear of the brass desk,
      // microphones, ticker and the eyeline of the actor.
      if(LC::scene){
        cam.eye={.22f,1.63f,-8.57f};cam.at={0,1.44f,-10.47f};cam.fov=.66f;
      }else{
        cam.eye={-.032f,1.96f,-8.72f};cam.at={-.046f,1.19f,-9.29f};cam.fov=.85f;cam.shot++;
      }
      return true;
    }
    if(deal.playing&&callMatch()){
      cam.fade=1;cam.shot+=157;
      if(deal.n==10){cam.eye={.53f,1.31f,4.06f};cam.at={-.06f,1.05f,.79f};cam.fov=.88f;}
      else if(deal.n==4){cam.eye={-4.1f,2.06f,1.52f};cam.at={-5.3f,1.91f,-1.17f};cam.fov=.78f;}
      else {cam.eye={-3.25f,1.69f,8.52f};cam.at={-3.25f,1.76f,6.38f};cam.fov=1.09f;}
      return true;
    }
    return false;
  }
  void callDraw(MB &b,const View &cam,const Snap &snapshot){
    int n=callId();
    bool applause=deal.celebration>0&&deal.epoch==LC::roomEpoch;
    bool book=id==2&&(callBook()||(deal.n==7||deal.n==21)&&(LC::scene||LC::roomDone||applause));
    if(!n&&!book&&!applause)return;
    auto &a=roomArt;a.m=MB(b.out);
    if(book){
      bool last=deal.n==21;
      float elapsed=last&&LC::roomDone&&!LC::scene?2.25f-deal.celebration:0;
      float lift=smooth(0.f,.44f,elapsed),turn=smooth(.3f,.71f,elapsed);
      float away=sat((elapsed-.56f)/1.27f);
      float slide=.76f*smooth(.42f,1.f,elapsed)*(1-smooth(1.81f,2.23f,elapsed));
      a.callExchangeWall(slide);
      vec3 actor{0,0,-10.51f-away*3.13f};
      vec3 ledger{0,1.105f,-9.352f};
      ledger+=vec3{.143f,.196f+.073f*sinf(lift*PI),-.726f}*lift;
      if(away<1.f){
        a.callLight(actor+vec3{.85f,1.98f,.7f},0xffdfb8,1.72f,2.85f);
        a.callLight(actor+vec3{-.67f,1.85f,-.5f},0x59dff5,1.46f,2.43f);
        a.callLight(ledger+vec3{-.41f,.56f,0},0xffd791,.68f,1.48f);
        if(lift<.94f)a.callLedger(ledger,last?(LC::roomDone?6:LC::sockets):0,last?6:2,
                                  last&&LC::lens&&first&&callDistance()<8.f,time);
        else {
          float facing=PI*(.5f-turn);
          vec3 q=actor+yawDir(facing)*.252f+yawDir(facing-PI*.5f)*.194f;
          a.callFolio(q+vec3{0,1.135f+.023f*sinf(away*12.566f),0},facing-PI*.5f);
        }
        if(!turn)lcDrawCast(b,snapshot,cam,C_BROKER,actor,PI*.5f,LC::scene);
        else {
          NpcS actorPose{};
          actorPose.id=(int16_t)(900+C_BROKER);actorPose.p=actor;
          actorPose.yaw=PI*(.5f-turn);actorPose.speed=2.46f*smooth(.49f,.65f,elapsed);
          actorPose.phase=3.13f*away*TAU/strideOf(2.46f);
          lcPerform(b,snapshot,actorPose,castLook(C_BROKER,0),len(actor-cam.eye),false);
        }
      }
    }
    if(n==4||(applause&&id==6)){
      bool ring=deal.playing&&n==4;
      auto fighter=[&](vec3 p,float yaw,const Look &look,float seed,bool heroFighter){
        Skel body=pose(look,p,yaw,4,seed,time);
        drawPerson(b,body,look,0,speechBus::expression(heroFighter?"DEX":"CHAMPION",time));
        for(int j:{J_HAL,J_HAR}){
          vec3 q=body.j[j];
          a.oval(q,{.118f,.116f,.108f},a.soft(heroFighter?0x193a72:0xa92631),10);
          vec3 d=norm(body.j[j==J_HAL?J_ELL:J_ELR]-q);
          a.rod(q+d*.075f,q+d*.14f,.079f,a.soft(0xe4ddca));
          a.rod(q+d*.105f,q+d*.12f,.081f,a.emit(heroFighter?a.callBlue:0xff6935,.35f));
        }
      };
      fighter({ring?-6.02f:-3.86f,.742f,-1.24f},0,deal.partner,1.47f,false);
      if(ring){
        Look dex=player.look;dex.lcClock=time;dex.lcMotion=.36f;
        fighter({-4.69f,.742f,-1.24f},PI,dex,4.6f,true);
      }
      if(applause){
        float u=sat((2.7f-deal.celebration)*1.24f);
        if(u<1){
          vec3 hand=pos+vec3{-.39f,1.34f,.07f},start{-3.51f,2.14f,-1.24f};
          vec3 q=start+(hand-start)*u+vec3{0,3.8f*u*(1-u),0};
          a.arc(q,{.053f,0,0},{0,.053f,0},.006f,a.chrome,TAU,15);
          vec3 d{.094f*sinf(9*u),-.106f,.094f*cosf(9*u)};
          a.rod(q,q+d,.014f,a.brass);a.oval(q+d,{.036f,.048f,.025f},a.black);
        }
      }
      a.callLight({-4.52f,3.52f,-.33f},0xffc98d,2.7f,4.6f);
    }
    if(n==9)a.callCabinet(deal.open,deal.points,deal.streak,time);
    if(n==10){
      a.callVelvet(deal.open,time);
      drawPerson(b,pose(deal.partner,{.93f,0,.15f},2.52f,1,1.13f,time),deal.partner,0);
      drawPerson(b,pose(deal.host,{-5.58f,0,2.4f},-.33f+2.35f*deal.open,0,2.66f,time),deal.host,0,speechBus::expression("SPECTRE",time));
      a.callLight({.81f,2.77f,1.62f},0xfca688,3.22f,4.35f);
    }
    if(n==11)a.callFreezer(deal.open,time);
    if(n==14)a.callBreaker(time,deal.pa>=11.5f);
    if(n==15||n==115)a.callBloom(time);
    if(n==16||(applause&&id==5))a.callServe(applause);
    if(callLens()&&first&&LC::lens&&(n!=14||deal.pa>=11.5f))
      a.callGlyph(callTarget(),cam,time);
    a.m.out=nullptr;
  }
  std::string callAction()const{
    switch(callId()){
      case 4:return "Spar with the champion";
      case 5:return "Swap sculpture";
      case 7:return LC::mission?"Keep both markers":"Meet Aurelia";
      case 9:return deal.stage?"Take Ghost token":"Play Ghost Cabinet";
      case 10:return deal.stage?"Take the VIP memory case":"Start dance-off";
      case 11:return deal.stage?"Take cold case":"Open cold storage";
      case 14:return "Cut the ghost frequency";
      case 15:return "Harvest Eden Pollen";
      case 16:return "Serve Aurora";
      case 21:return LC::mission?std::string("Place marker   /   ")+GANG_NAME[std::min(5,LC::sockets)]:"Meet Aurelia";
      default:return "";
    }
  }
  const char* callWhere()const{
    switch(callId()){
      case 4:return "IRONWORKS    /    RINGSIDE";
      case 5:return "PRISM    /    KINETIC GALLERY";
      case 7:case 21:return "AURUM    /    EXCHANGE COUNTER";
      case 9:return deal.stage?"GHOST CABINET    /    DRAWER":"EXTRA LIFE    /    GHOST CABINET";
      case 10:return deal.stage?"VELVET    /    WEST VIP BOOTH":"VELVET    /    DANCE FLOOR";
      case 11:return "PULSE    /    BAR SERVICE DOOR";
      case 14:return "PULSE    /    DJ BOOTH";
      case 15:return "EDEN    /    BLUE FLOWERS";
      case 16:return "NIGHT OWL    /    SERVICE COUNTER";
      default:return "";
    }
  }
  void callHud(GLuint fb,int w,int h){
    ink.begin(fb,w,h);
    auto C=[](unsigned c,float alpha=1){return Ink::C(c,alpha);};
    float x=ink.W*.5f,H=ink.H;
    int n=callId();
    auto white=C(0xfaf9ee),ice=C(0x74e9ff),gold=C(0xffcf78),warn=C(0xff5d71),pad=C(0x080e1c,.91f);
    bool use=roomUse(),lens=callLens(),intro=n==14&&deal.pa<11.5f;
    if(help&&!callCloseup()){
      ink.box(22,22,341,66,6,pad);ink.box(22,22,4,66,2,n==14?warn:gold);
      ink.fit(FN_CAPS,15,41,43,white,callWhere(),306);
      vec3 d=flat(callTarget()-pos);
      float a=wrapPi(atan2f(d.z,d.x)-yaw);
      const char *turn=fabsf(a)<.37f?"AHEAD":fabsf(a)>2.58f?"TURN AROUND":a>0?"RIGHT":"LEFT";
      std::string hint=use?"IN REACH":fmt("%s   /   %.1f M",turn,callDistance());
      if(lens&&time<9.f&&!use)hint=n==5?"LOOK FOR THE EXCHANGE'S MARK":"LOOK FOR THE BLUE AND GOLD MARK";
      if(intro)hint="INCOMING    /    HOUSE PA";
      ink.fit(FN_CAPS,13,41,68,ice,hint,302);
      ink.box(ink.W-198,22,176,43,6,pad);
      if(n==14)ink.text(FN_CAPS,14,ink.W-110,43,warn,intro?"GHOST FREQUENCY":"DOORS SEALED",0);
      else {ink.key(ink.W-183,43,"F",12);ink.text(FN_CAPS,14,ink.W-146,43,white,"BACK OUTSIDE");}
    }
    if(n==21&&LC::mission==21&&roomUse()){
      ink.box(x-185,22,370,48,5,pad);
      ink.text(FN_CAPS,14,x-168,46,gold,fmt("THE BOOK     /     %d OF 6",LC::sockets));
      for(int j=0;j<6;j++)ink.disc(x+28+j*27,46,8,C(j<LC::sockets?GANG_COL[j]:0x242536),1.5f,C(GANG_COL[j]));
    }
    if(tip>0){
      ink.box(x-231,H-132,462,35,6,pad);ink.fit(FN_CAPS,14,x,H-115,white,note,438,0);
    }
    if(help||use||(lens&&!first)){
      std::string key=use?"E":lens&&!first?"Y":"WASD";
      const char *where=n==4?"Approach the ring":n==5?"Look for the Exchange's mark":n==9?"Find the blue ghost":
         n==10?(deal.stage?"Reach the VIP booth":"Reach the floor"):n==11?"Find the door beside the bar":n==14?"Reach the DJ booth":
         n==15?"Find the blue bed":"Approach the counter";
      std::string label=use?callAction():lens&&!first?"First person    /    Lens":where;
      bool focused=callCloseup();
      float width=focused?414.f:608.f,start=x-width*.5f;
      ink.box(start,H-77,width,53,6,pad);ink.box(start,H-77,4,53,2,use?gold:ice);
      float x0=start+16;x0+=ink.key(x0,H-50,key,13)+11;
      ink.fit(FN_CAPS,16,x0,H-50,use?gold:white,label,focused?340.f:301.f);
      if(!focused){
        float a=x+216;a+=ink.key(a,H-50,"Y",12)+5;
        if(n==16){
          float z=x+86;z+=ink.key(z,H-50,Gamepad::connected?"@LB":"Q",12)+5;
          ink.text(FN_CAPS,13,z,H-50,white,"Meal $10");
        }
        ink.text(FN_CAPS,13,a,H-50,ice,"View");
      }
    }
    ink.flush();
  }
  static int find(){
    if(hero.mode!=PM_FOOT||hero.dead||hero.busted||hero.p.y>2.7f||hero.p.y<-.3f)return -1;
    for(int i=0;i<venueCount;i++){
      auto &d=venues[i];vec3 a=hero.p-d.wall();
      if(dot(a,d.normal())>.05f && dot(a,d.normal())<3.6f && fabsf(dot(a,vec3{d.nz,0,-d.nx}))<2.1f)return i;
    }
    return -1;
  }
  void populate(){
    guests.clear();int k=type();
    Rng r(823+k*61+id*251);
    auto add=[&](vec3 p,float a,int pose){
      Look q=citizenLook(r);
      if(pose==2){
        if(k==5)q=roleLook(RL_COOK,r);
        else if(k==8)q=roleLook(RL_WORKER,r);
        else if(!club())q=roleLook(RL_CLERK,r);
        q.phones=club();q.glasses=club();
      }
      if(club()){
        q.hatT=0;q.topT=r.i(3);q.top2=rgb(vTone[k]);q.stripes=r.i(4)==0;
        unsigned tops[]={0xd13859,0x5987c3,0xf5c866,0x2d1f3a,0x44c6c5,0xf9ead9,0x8c4abb,0x141d2e};
        q.top=rgb(tops[r.i(8)]);q.glasses=r.i(6)==0;q.hairT=r.i(8);
      }else if(k==2)q.topT=4;
      if(k==6)q.topT=r.i(2)?0:6;
      q.bag=0;q.hold=0;q.age=.04f+r.f()*.45f;
      // Venue-specific patrons. Leave the generator for street actors alone.
      Rng dress(140241+id*197+int(guests.size())*79);
      if(k==1){
        const unsigned colors[]={0x242333,0x801d33,0xaf874c,0x242331,0xe8c294,0x8d1d46};
        q.top=rgb(colors[dress.i(6)]);q.pants=rgb(0x191623);q.top2=rgb(0xf6bc7e);
        q.topT=dress.i(4)==0?3:4;q.stripes=false;q.hatT=0;q.shoeT=1;q.glasses=dress.i(8)==0;
      }else if(id==11){
        const unsigned colors[]={0x028095,0x275972,0x561979,0x30b9aa,0x805fe8,0x173148};
        q.top=rgb(colors[dress.i(6)]);q.top2=rgb(0x41fff1);q.topT=dress.i(2)?6:2;q.stripes=true;
      }else if(k==2){
        q.pants=rgb(0x242533);q.top=rgb(dress.i(2)?0x172b3b:0x44333b);q.top2=rgb(0xf2ddba);q.hatT=0;
      }else if(k==8&&pose!=2){
        q.topT=2;q.top=rgb(dress.i(2)?0x33394d:0x7d3224);q.top2=rgb(0xfab832);q.stripes=true;q.shoeT=2;
      }else if(k==6&&pose!=2){q.hatT=0;q.topT=dress.i(2)?0:6;q.top2=rgb(0xf0f0eb);}
      else if(k==7&&pose!=2){q.hatT=0;q.topT=3;q.top=rgb(dress.i(2)?0x283849:0xe9d5bd);}
      if(club()&&pose==2){q.phones=true;q.glasses=true;}
      guests.push_back({p,a,r.f()*TAU,pose,q});
    };
    add({0,0,-10.7f},PI*.5f,2);
    if(club()||k==5)add({9.35f,0,0},PI,2);
    for(int n=0,count=club()?39:k==2?16:9;n<240 && int(guests.size())<count;n++){
      vec3 p{r.r(-9.65f,9.65f),0,r.r(-7.35f,9.f)};
      if(club()&&n<115)p={r.r(-5,5),0,r.r(-6.3f,4.9f)};
      if(fabsf(p.x)<.97f||roomArt.blocked(p.x,p.z,.47f)|| (p.x>6&&fabsf(p.z)<5.4f))continue;
      static const vec3 stations[]={{0,0,-7.95f},{0,0,1.9f},{0,0,-7.95f},{-4.65f,0,2.33f},{-3.25f,0,7.92f},{0,0,-7.95f},
        {-1.6f,0,-1.24f},{3.4f,0,4.406f},{3,0,-.45f},{-2,0,4.69f},{5.55f,0,0},{0,0,-7.95f}};
      if(id>=0&&id<12){
        vec3 desk=stations[id];
        vec3 approach{clampf(p.x,std::min(0.f,desk.x),std::max(0.f,desk.x)),0,desk.z};
        if(len2(approach-p)<1.07f)continue;
      }
      bool near=false;
      for(auto &g:guests)if(len2(p-g.pos)<(club()?1.85f:2.9f))near=true;
      if(near)continue;
      bool beats=club()&&fabsf(p.x)<5.35f&&fabsf(p.z)<5.2f;
      add(p,beats?(r.i(3)?-PI*.5f+r.r(-1,1):PI*.5f+r.r(-1,1)):atan2f(-p.z,-p.x)+r.r(-.4f,.4f),beats?1:0);
    }
  }
  void enter(int door){
    id=door;pos={0,0,11.38f};v={};yaw=-PI*.5f;pitch=.07f;time=phase=tip=wait=0;
    activity=ClubPlay{};dance=false;first=true;help=true;
    roomArt.build(type(),venues[id].z>550);populate();optics.live=false;player.aiming=false;
    callEnter();
    snd.play(SX_DOOR,.55f);
  }
  void leave(){
    if(id<0)return;
    activity.screen=0;deal.playing=false;
    if(deal.n==14&&LC::mission==14)speechBus::clear();
    const auto &d=venues[id];
    player.toFoot(Player::freeNear(d.foot(),.8f),wrapPi(d.facing()+PI));
    mcam.init=false;mcam.yaw=cam.yaw=hero.yaw;mcam.pitch=.09f;
    id=-1;guests.clear();rapid.fade=.43f;rapid.banner.clear();snd.play(SX_DOOR,.42f);
  }
  static Skel pose(const Look& look,vec3 p,float a,int style,float seed,float t,float phase=0,float speed=0){
    float song=t*TAU*(126.f/60.f),beat=song+seed*.29f;
    if(style==1)a+=.25f*sinf(song*.25f+seed);
    Move walk;walk.speed=speed;walk.phase=phase;
    BodyIn b=moveBody(p,a,walk,look,t+seed);
    vec3 f=yawDir(a),r=cross(f,vec3{0,1,0}),u{0,1,0};
    if(style==1){
      float sw=sinf(song*.5f+seed),bob=.5f+.5f*cosf(beat);
      b.pelvis+=r*(.122f*sw)-u*(.05f+.083f*bob);
      b.spine=norm(u+r*(-.19f*sw)+f*(.14f*bob));b.shR=norm(r+u*(.12f*sw));
      b.look=norm(f+r*(.26f*sw)+u*(.19f*sinf(beat)));
      for(int j:{0,1}){
        float s=j?1:-1;float lift=sat(.27f+.61f*sinf(beat*.235f+s*seed));
        auto &hand=j?b.haR:b.haL;
        hand=shoulderAt(b,j)+f*(.22f+.099f*sinf(beat+s))+r*s*(.13f+.09f*cosf(beat))+u*(.71f*lift-.31f+.076f*cosf(beat+s*seed));
        (j?b.anR:b.anL)+=u*(.078f*std::max(0.f,sw*s));
      }
    }else if(style==4){
      float a=sin(t*3.f+seed);
      b.pelvis+=r*(a*.067f)-u*(.065f+.027f*cosf(t*6.f));
      b.spine=norm(u+f*.27f-r*(a*.16f));b.look=norm(f-u*.05f);
      b.anL+=f*.18f;b.anR-=f*.16f;
      for(int j:{0,1}){
        float s=j?1:-1,drive=smooth(.52f,1.f,s*a);
        (j?b.elbR:b.elbL)=norm(-u+r*(s*.31f)-f*.07f);
        (j?b.haR:b.haL)=shoulderAt(b,j)+f*(.214f+.29f*drive)-r*(s*.038f)+u*(.133f-.084f*drive);
        (j?b.pmR:b.pmL)=norm(f+u*(1.f-drive))*.075f;
      }
    }else if(style==2){
      b.spine=norm(u+f*.23f);
      b.haL=p+u*1.18f+f*.52f-r*(.19f+.08f*cosf(t*1.6f));
      b.haR=p+u*(1.16f+.095f*fabsf(sinf(beat)))+f*.54f+r*.18f;
    }else if(style==0){
      b.look=norm(f+r*.32f*sinf(t+seed)+u*.06f*cosf(t*2+seed));
      if(sinf(seed)>.04f)b.haR=b.pelvis+u*(.19f+.1f*sinf(2*t+seed))+f*.36f+r*.22f;
    }
    return sized(solveBody(b),p,look.scale);
  }
  bool free(vec3 p)const{
    if(roomArt.blocked(p.x,p.z,.30f))return false;
    if(callBlocked(p))return false;
    if(callId()==14)return true;
    for(auto &g:guests)if(len2(g.pos-p)<.49f)return false;
    return true;
  }
  void tell(const std::string &text){note=text;tip=2.8f;snd.play(SX_CLICK,.4f);}
  ClubPlay activity;
  float stationDistance()const{return len(flat(clubSpot[id]-pos));}
  bool atStation()const{return stationDistance()<2.12f;}
  const char *serviceName()const{
    switch(type()){
      case 0:case 1:return dance?"Stop dancing":"Dance";
      case 2:return "Balance";
      case 3:case 9:return "Rest";
      case 5:return "Meal $10";
      default:return nullptr;
    }
  }
  void service(){
    switch(type()){
      case 0:case 1:dance=!dance;if(dance)first=false;return;
      case 2:tell("ACCOUNT   /   $"+commas(hero.cash)+"    +    "+fmt("%d",int(gangs.member<0?0:gangs.countOwned(gangs.member)))+" CORNERS");return;
      case 3:case 9:hero.stamina=1;tell("RESTED    /    STAMINA FULL");return;
      case 5:if(hero.hp>=.999f)tell("HEALTH FULL");
             else if(hero.cash<10)tell("MEAL    /    $10 NEEDED");
             else {hero.cash-=10;hero.hp=std::min(1.f,hero.hp+.35f);saves.due=.25f;tell("HOT MEAL    /    HEALTH RESTORED");}
    }
  }
  void closeActivity(){
    bool won=activity.won&&activity.done;
    const bool match=activity.story;
    int n=callId();
    activity.screen=0;v={};wait=.26f;tip=0;
    if(!match){dance=false;return;}
    callStop();deal.ready=.25f;
    if(!won||!callMatch())return;
    if(n==4)callFinish("CHAMPION DOWN    /    VANDAL KEYS");
    else{
      deal.stage=1;deal.open=0;
      tell(n==10?"VIP OPEN    /    THE CROWD IS YOURS":"GHOST CABINET    /    DRAWER OPEN");
    }
  }
  void venueHud(GLuint fb,int w,int h){
    if(LC::scene)return;
    if(activity.live()){activity.draw(fb,w,h);return;}
    if(callId()&&callId()!=115){callHud(fb,w,h);return;}
    ink.begin(fb,w,h);
    auto C=[](unsigned c,float a=1){return Ink::C(c,a);};
    const auto &a=clubList[id];
    float x=ink.W*.5f,H=ink.H;
    auto col=C(a.accent),white=C(0xf6fcff),pad=C(0x051428,.92f);
    bool activeJob=LC::roomDone&&LC::mission;
    bool use=atStation()&&!activeJob;
    bool bloom=callId()==115&&len2(flat(callTarget()-pos))<15;
    if(help){
      ink.box(22,22,295,75,7,pad);
      ink.box(22,22,4,75,2,col);
      ink.fit(FN_STEN,24,39,47,white,a.house,263);
      ink.fit(FN_CAPS,13,39,77,col,DS_NAME[districtAt(hero.p)],265);
      ink.box(ink.W-195,22,173,43,6,pad);
      ink.key(ink.W-182,43,"F",12);ink.text(FN_CAPS,14,ink.W-139,43,white,"BACK OUTSIDE");
      float l=x-277;
      ink.box(l-16,H-58,586,40,7,pad);
      auto key=[&](const char *k,const char *label){
        l+=ink.key(l,H-38,k,12)+6;
        l+=ink.text(FN_CAPS,13,l,H-38,white,label)+20;
      };
      key("WASD","Move");key("C","View");key("M","Map");key("TAB","Hide");
      if(serviceName()&&!activeJob)key(Gamepad::connected?"@LB":"Q",serviceName());
    }
    if(tip>0){
      ink.box(x-237,H-152,474,43,6,pad);
      ink.fit(FN_CAPS,16,x,H-130,white,note,447,0);
    }else if(activeJob||use||bloom||help){
      ink.box(x-223,H-159,446,74,7,pad);
      ink.box(x-223,H-159,4,74,2,col);
      bool can=use||(bloom&&roomUse());
      float left=x-202;
      if(can)left+=ink.key(left,H-122,"E",17)+14;
      else if(activeJob)left+=ink.key(left,H-122,"F",17)+14;
      else{
        vec3 delta=clubSpot[id]-pos;
        float heading=atan2f(delta.z,delta.x)-yaw;
        if(bloom)heading=atan2f(callTarget().z-pos.z,callTarget().x-pos.x)-yaw;
        vec2 d{sinf(heading),-cosf(heading)},across{-d.y,d.x},p{left+15,H-122};
        ink.disc(p.x,p.y,18,C(a.accent,.1f),1,col);
        ink.poly({p+d*12,p-d*9+across*8,p-d*4,p-d*9-across*8},col);
        left+=50;
      }
      std::string target=activeJob?"LAST CALL":bloom?"EDEN POLLEN":a.name;
      std::string detail=activeJob?"Exit to the street":bloom?(roomUse()?"Harvest the blue bed":first?"Face the mark on the blue bed":"Use first person near the blue bed"):
         use?std::string("Play     /     ")+(a.cost?fmt("$%d entry",a.cost):"Free entry"):fmt("%s     /     %.1f M",a.station,stationDistance());
      ink.fit(FN_CAPS,19,left,H-135,col,target,335);
      ink.fit(FN_BODY,17,left,H-108,white,detail,335);
    }
    meter.paint();ink.flush();
  }


  void tick(const Input &key,float turn,float tilt,float dt){
    time+=dt;tip-=dt;wait-=dt;
    if(activity.live()){
      v={};
      if(activity.story&&!callMatch()){closeActivity();return;}
      bool close=activity.step(key,dt);
      if(activity.story){deal.points=activity.points;deal.streak=activity.sp.streak;}
      if(close)closeActivity();
      return;
    }
    if(callTick(key,dt)){v={};return;}
    yaw=wrapPi(yaw+turn);pitch=clampf(pitch+tilt,-1.23f,1.22f);
    if(key.hit[K_CAM]||key.hit[K_EYES])first=!first;
    if(key.hit[K_HELP])help=!help;
    if(key.hit[K_MUSIC])snd.button();
    if((key.hit[K_ENTER]||(key.hit[K_ACT]&&exitZone()))&&time>.25f){
      if(callId()==14)tell("SEALED    /    CUT POWER AT THE DJ BOOTH");
      else {leave();return;}
    }
    else if((key.hit[K_ACT]||key.hit[K_OK])&&time>.25f&&wait<=0){
      if(callId()&&callId()!=115){callUse();return;}
      if(callId()==115&&!atStation()&&callDistance()<4.f){callUse();return;}
      if(LC::roomDone&&LC::mission){tell("RETURN TO THE STREET");return;}
      if(atStation()){
        activity.open(id,false);v={};tip=0;dance=id==1;return;
      }
      tell(std::string("APPROACH THE ")+clubList[id].station);
    }
    if(key.hit[K_Q]&&(!LC::mission||callId()==16))service();
    vec3 f=yawDir(yaw),r=cross(f,vec3{0,1,0});
    vec3 move=f*key.axis(K_UP,K_DOWN)+r*key.axis(K_RIGHT,K_LEFT);
    if(len2(move)>.1f)dance=false;
    v=damp(v,len2(move)>.001f?norm(move)*(std::min(1.f,len(move))*(key.down[K_MANUAL]?5.f:2.88f)):vec3{},13,dt);
    vec3 old=pos;
    for(int n=0;n<3;n++){
      vec3 q=pos+vec3{v.x*dt/3,0,0};if(free(q))pos=q;
      q=pos+vec3{0,0,v.z*dt/3};if(free(q))pos=q;
    }
    float dist=len(pos-old);
    phase=fmodf(phase+TAU*dist/strideOf(len(v)),TAU);
  }
  View view()const{
    View cam;cam.fov=1.09f;cam.shot=1430+id*2+int(first);
    if(callCamera(cam))return cam;
    cam.eye=pos+vec3{0,1.64f+.018f*sinf(phase*2)*sat(len(v)*.5f),0};
    vec3 forward=yawDir(yaw)*cosf(pitch)-vec3{0,sinf(pitch),0};
    cam.at=cam.eye+forward*15;
    if(!first){
      vec3 d=-forward+vec3{0,.21f,0};
      vec3 a=cam.eye;
      for(int i=1;i<=30;i++){
        vec3 p=a+d*(i*.105f);
        if(fabsf(p.x)>10.4f||fabsf(p.z)>13.4f||p.y<.56f||p.y>6.7f||
            (p.y<1.52f&&roomArt.blocked(p.x,p.z,.19f)))break;
        cam.eye=p;
      }
    }
    cam.fade=smooth(0,.29f,time);return cam;
  }
  void people(MB &b,const View &cam,const Snap &snapshot){
    callDraw(b,cam,snapshot);
    vec3 dir=norm(cam.at-cam.eye);
    const Guest *regular=nullptr;
    if(id==5&&deal.n==16&&speechBus::speaks("DINER REGULAR")){
      float best=1e6f;
      for(auto &g:guests)if(g.pose!=2){
        float distance=len2(g.pos-vec3{0,0,-9.17f});
        if(distance<best){regular=&g;best=distance;}
      }
    }
    for(auto &g:guests){
      vec3 d=g.pos+vec3{0,1,0}-cam.eye;
      if(dot(dir,d)<.46f*len(d)-1.4f || len2(d)<.8f)continue;
      int style=id==5&&deal.celebration>0&&deal.n==16&&g.pose!=2?1:g.pose;
      auto body=pose(g.look,g.pos,g.heading,style,g.seed,time);
      drawPerson(b,body,g.look,len2(d)<27?0:1,&g==regular?speechBus::expression("DINER REGULAR",time):Mood{});
    }
    if(!first&&!callCloseup()&&len(cam.eye-pos-vec3{0,1.62f,0})>.73f){
      Look dressed=player.look;dressed.lcMotion=dance?.66f:sat(len(v)*.155f);dressed.lcClock=time;
      drawPerson(b,pose(dressed,pos,yaw,dance?1:3,2,time,phase,len(v)),dressed,0,speechBus::expression("DEX",time));
    }
  }
  void sound(bool paused){
    Scene &o=snd.post.put();o=Scene();o.hum=.04f;o.inside=.65f;
    o.master=paused?.18f:.86f;o.crowd=club()?.57f:.17f;
    if(club()){o.boom=.95f;o.boomPan=clampf(-pos.x*.04f,-.42f,.42f);}
    if(callId()==14){o.boom=deal.pa>=11.5f?0.f:.21f;o.crowd=.12f;}
    else if(LC::scene){o.boom*=.16f;o.crowd*=.45f;}
    snd.post.send();
  }
  void overlay(GLuint fb,int w,int h){venueHud(fb,w,h);}
};
// Marker reinforcements share the real crew vehicle, dispatch, pedestrian,
// and combat code. Their seats and soldiers never enter a turf war roster.
