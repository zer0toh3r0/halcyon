namespace NW {
// Live IFONE launch hands control to the duty handset. F2 also reopens it
// directly during a shift, even when the officer is inside a precinct.
static const char *houseName(int i){return house[std::clamp(i,0,13)];}
static int dutyDestination(){return duty&&stepType?site:joining?1:-1;}
static const char *travelBlock(){
 if(Stop::busy())return "Finish the street stop first";
 if(respawnT>0||hero.dead||hero.busted||interior())return "Return to the street first";
 if(hero.riding()&&len(hero.v)>.8f)return "Park your vehicle first";
 if(!hero.riding()&&(hero.mode!=PM_FOOT||!player.ground))return "Stand on foot to travel";
 return nullptr;
}
// Transfer to an exterior, keeping the career cursor and operation intact.
// Visiting a different district suspends the current call until explicitly resumed.
static void travelPrecinct(int d,vec3 landing,float facing){
 if(!duty||d<0||d>=14)return;
 if(stepType&&site!=d)patrolOnly=true;
 relocate(d);
 player.toFoot(landing,facing);
 player.ground=true;mcam.yaw=cam.yaw=hero.yaw;player.nearVeh=-1;player.target=-1;
 save();startBeat();syncPin();
 notice(patrolOnly?"Free patrol   /   Resume your call on the duty phone":houseName(d));
}
struct Choice{std::string title;int action;};
static std::vector<Choice> choices(){
 std::vector<Choice> q;
 auto add=[&](std::string name,int action){q.push_back({name,action});};
 if(menu==7){
   bool pad=Gamepad::connected;
   add(pad?"X     /   Order a stop":"E     /   Order a stop",9);
   add(pad?"Tap X     /   Frisk":"Tap E     /   Frisk",9);
   add(pad?"Hold X     /   Arrest":"Hold E     /   Arrest",9);
   add(pad?"Y     /   Release":"F     /   Release",9);
   add(pad?"D-pad left     /   Tackle":"G     /   Tackle",9);
   add(pad?"RT     /   Taser":"J or left click     /   Taser",9);
   add(pad?"Hold X     /   Demand surrender":"Hold E     /   Demand surrender",9);
   add(pad?"View then Y     /   Fast travel":"Map then T     /   Fast travel",9);
   add("Back",9);
 }
 else if(menu==1){add("Keep my career",0);add("Confirm new career",2);}
 else if(menu==6){add("Reform   /   Keep Black Glass under review",60);add("Dissolve   /   Use regular tactical teams",61);}
 else if(!duty){
   if(joining){add("Show intake on the map",2);add("Cancel application",3);}
   else if(stored||damaged){
     if(stored)add("Resume career",4);
     add("Start new career",1);
   }else add("Join the Watch",2);
   add("Back to Halcyon",0);
 }else if(menu==2){
    if(partner()){add("Wren   /   Help me",100+ASSIST);add("Wren   /   Cover me",100+COVER);if(rank()>=2)add("Wren   /   Drive",100+DRIVE);}
    if(rank()>=2)add("Patrol car",100+CRUISER);
    if(rank()>=3){add("Spike strip",100+TEETH);add("Roadblock",100+BLOCK);}
    if(rank()>=5)add("Armoured carrier",100+CARRIER);
    if(rank()>=6){add("Tactical team",100+TACTICAL);add("Watcher drone",100+WATCHER);add("Warden",100+WARDEN);}
    if(rank()>=7)add("Dropship",100+KESTREL);
    if(rank()==9){if(reform())add("Black Glass",100+GLASS);add("Chief's Detail",100+DETAIL);}
    add("Back",9);
 }else if(menu==3){
    for(int i=0;i<14;i++)add(fmt("%02d    %s",i+1,DS_NAME[i]),200+i);
    add("Back",9);
 }else if(menu==4){
   add("District    /    "+std::string(DS_NAME[agencyPick]),30);
   add(std::string("Patrol strength    /    ")+(file.patrol[agencyPick]==2?"High":file.patrol[agencyPick]?"Standard":"Low"),31);
   add("Send units",32);add("Car chase",42);add("Armed call",43);add("City sweep",44);
   add("Call Chief's Detail",100+DETAIL);
   add(std::string("CED    /    ")+(reform()?"Reformed":"Dissolved"),35);add("Back",9);
 }else if(menu==5){add("Stay on duty",9);add("Save and return to Halcyon",8);}
 else{
   if(rank()==9&&file.policy)add("Watch Command",13);
   if(room<0&&stepType&&(!launched||len(hero.p-HCPD::station(site).p)>155))add(fmt("Ride to %s",DS_NAME[site]),5);
   if(room>=0)add("Return to the street",7);
   add("Continue shift",0);
   if(patrolOnly)add(file.operation?"Resume local assignment":std::string("Resume   /   ")+story[file.next].objective,16);
   else if(stepType&&room!=14)add("Free patrol",15);
   add("Field guide   /   Controls",17);
   if(room<0){
     if(stepType==CITATION||stepType==STOP)add("Write a ticket",100+FINE);
     add(partner()?"Wren and backup":"Request backup",10);
     if(rank()>=2)add(rank()==9?"Get Chief's Interceptor":"Request duty vehicle",100+REISSUE);
   }
   if(!file.operation)add("Take a local call",41);else add("Return to main assignment",40);
   add("Fast travel   /   Precincts",11);
   if(rank()>1)add(std::string("Uniform    /    ")+titles[uniform()],12);
   if(stepType>0)add("Restart this call",5);
   add("Return to Halcyon",14);
 }
 return q;
}
static void leaveRoom(){
 int d=room;room=-1;
 if(d>=14){startBeat();return;}
 relocate(d);startBeat();
}
static void select(int op){
 status.clear();
 if(op==0){screen=false;return;}
 if(duty&&Stop::busy()&&(op==5||op==15||op==16||(op>=40&&op<=44)||(op>=200&&op<214))){status="Release or arrest the person first";return;}
 if(op==1){openScreen(1);return;}
 if(op==2){intake(true);return;}
 if(op==3){intake(false);return;}
 if(op==4){enlist(false);return;}
 if(op==5){relocate(site);startBeat();return;}
 if(op==7){leaveRoom();return;}
 if(op==8){stopDuty();return;}
 if(op==9){if(room==14)screen=false;else openScreen();return;}
 if(op==10||op==32){selectedOrder=op==32?agencyPick:-1;openScreen(2);return;}
 if(op==11){openScreen(3);return;}
 if(op==12){file.kit=uniform()%rank()+1;player.look=skaterLook();save();return;}
 if(op==13){openScreen(4);return;}
 if(op==14){openScreen(5);return;}
 if(op==17){openScreen(7);return;}
 if(op==15||op==16){
   int d=op==15?(room>=0?room:std::clamp(int(districtAt(hero.p)),0,13)):assignment().site;
   patrolOnly=op==15;
   if(patrolOnly&&room<0){
     Stop::clear();Beat::shift.run.retire();file.station=d;
   }else relocate(d);
   save();startBeat();notice(patrolOnly?"Free patrol   /   Approach someone on foot":taskName());return;
 }
 if(op==30){agencyPick=(agencyPick+1)%14;return;}
 if(op==31){auto &n=file.patrol[agencyPick];n=(n+1)%3;save();return;}
 if(op==35){openScreen(6);return;}
 if(op==60||op==61){
   file.policy=op-59;
   if(file.next==endBeat-1){progress();enterRoom(0);}
   else {save();screen=false;}
   return;
 }
 if(op>=40&&op<=44){
   patrolOnly=false;file.operation=op-40;file.stage=0;
   file.district=file.operation>1?agencyPick:room>=0?file.station:std::clamp(int(districtAt(hero.p)),0,13);
   relocate(assignment().site);save();startBeat();return;
 }
 if(op>=200&&op<214){
   int d=op-200;if(stepType&&d!=site)patrolOnly=true;relocate(d);enterRoom(stepType==ANNEX&&d==4?14:d);return;
 }
 if(op>=100&&op<=100+FINE){
   if(room>=0)leaveRoom();
   bool ok=fieldCommand(op-100,menu==2?selectedOrder:-1);
   if(ok)screen=false;else status=fieldNotice();
 }
}
static void keyScreen(Input &k){
 auto items=choices();int n=int(items.size());
 int previous=row;
 row=(row+n+k.hit[K_DOWN]-k.hit[K_UP])%n;
 if(k.hit[K_LEFT]||k.hit[K_RIGHT]){
   if(menu==4)agencyPick=(agencyPick+(k.hit[K_RIGHT]?1:13))%14;
   else row=std::clamp(row+(k.hit[K_RIGHT]?5:-5),0,n-1);
 }
 if(previous!=row||k.hit[K_LEFT]||k.hit[K_RIGHT]){status.clear();snd.play(SX_CLICK,.18f,0,1.14f);}
 if(k.hit[K_PAUSE]||k.hit[K_PHONE]||k.hit[K_AIM]){
   if(menu==6&&!file.policy)return;
   if(room==14)screen=false;else if(menu)openScreen();else screen=false;
 }else if(k.hit[K_OK]||k.hit[K_ACT]||k.hit[K_FIRE]||k.hit[K_OLLIE]){snd.play(SX_CLICK,.24f,0,.94f);select(items[row].action);}
}
static bool launchInput(Input &in){
 if(request){
    request=false;auto &p=IFone::phone;p.release();p.raised=false;p.motion=0;
    IFone::events.clear();LC::sms.sleep();LC::page=0;openScreen();in=Input{};return true;
 }
 if(duty&&in.hit[K_PHONE]){openScreen();in=Input{};return true;}
 if(in.hit[K_ACT]&&nearDoor()>=0){
    int d=nearDoor();
    if(joining&&d==1&&!duty){
      if(!enlist(true))gDash.say("HCPD",status,0xffcb71,2.7f);
      in=Input{};return true;
    }
    if(duty&&!Stop::busy()&&(!launched||!stepType||stepType==ANNEX)){
      enterRoom(stepType==ANNEX&&d==4?14:d);in=Input{};return true;
    }
 }
 return false;
}
static View lastView;
static bool firstPerson=false;
static float pitch=.08f,roomTime=0;
static vec3 indoorGoal(){
 if(stepType==ESCAPE)return {0,0,6.53f};
 if(stepType==VAULT)return {0,0,-4.58f};
 return roomStage?vec3{0,0,-4.58f}:vec3{-3,0,-1.62f};
}
static void roomInput(Input &k,float dt){
 hall.buildHall(room);roomTime+=dt;
 if(k.hit[K_PHONE]||k.hit[K_PAUSE]){if(room<14)openScreen();else openScreen(5);return;}
 if(k.hit[K_CAM]||k.hit[K_EYES])firstPerson=!firstPerson;
 if(room<14&&(k.hit[K_ENTER]||k.hit[K_OK]||k.hit[K_ACT])){
   if(k.hit[K_ENTER]||pos.z>6)leaveRoom();else openScreen();
   return;
 }
 if(room==14&&(k.hit[K_ACT]||k.hit[K_OK])&&len(flat(pos-indoorGoal()))<2.1f){
    if(stepType==ANNEX&&!roomStage){roomStage=1;return;}
    if(stepType==ESCAPE){relocate(4);file.station=1;}
    progress();return;
 }
 float gain=MouseSpeed::turn(front.speed);
 yaw=wrapPi(yaw+k.mx*gain);pitch=clampf(pitch+k.my*gain*(front.invert?-1.f:1.f),-.7f,.73f);
 vec3 f=yawDir(yaw),dir=f*k.axis(K_UP,K_DOWN)+cross(f,{0,1,0})*k.axis(K_RIGHT,K_LEFT);
 vec3 old=pos;dir=dir*std::min(1.f,1.f/std::max(.01f,len(dir)))*dt*(k.down[K_MANUAL]?5.f:3.3f);
 for(int i=0;i<4;i++){vec3 p=pos;p.x+=dir.x*.25f;if(hall.clear(p))pos=p;p=pos;p.z+=dir.z*.25f;if(hall.clear(p))pos=p;}
 speed=len(pos-old)/std::max(.0001f,dt);phase=fmodf(phase+TAU*len(pos-old)/strideOf(speed),TAU);
}
static int subject(){
 if(!heard||filmCue<0||filmCue>=int(std::size(lines)))return C_DEX;
 int who=lines[filmCue].who;
 if((room==17&&who==C_NAND)||(room==14&&who!=C_WREN)||(scene==22&&who==C_WREN))return C_DEX;
 return who;
}
static int positionOf(int who){
 bool present[7]={};
 for(auto &l:lines)if(l.scene==scene&&l.who>=C_WREN&&l.who<=C_SOREL)present[l.who-C_WREN]=true;
 if(room==14)for(int j=1;j<7;j++)present[j]=false;
 if(scene==22)present[0]=false;
 if(scene==1)present[3]=false;
 if(scene==24||scene==11){present[1]=present[2]=present[3]=true;}
 int i=0;for(int j=0;j<7;j++)if(present[j]){if(who==C_WREN+j)return i;++i;}
 return -1;
}
static vec3 markFor(int who){
 if(who==C_DEX)return scene==25?vec3{0,0,-5.56f}:vec3{.81f,0,.98f};
 int slot=positionOf(who);
 static const vec3 marks[]={{-.68f,0,-.55f},{.77f,0,-1.38f},{-1.95f,0,-1.42f},{2.1f,0,-.44f},{-2.95f,0,-.19f},{2.9f,0,-1.91f},{-.13f,0,-2.16f}};
 if(scene==25)return {float(slot)-1.5f,0,-2.5f};
 if(scene==10)return {-.36f,0,-1.05f};
 return marks[std::clamp(slot,0,6)];
}
static int filmIndex(){
 if(filmCue<0)return 0;int q=filmCue;
 while(q>0&&lines[q-1].scene==scene)q--;
 return filmCue-q;
}
static View camera(){
 View v{};v.clearLens=true;v.shot=8920+room;
 if(scene>=0){
   int who=subject();vec3 p=markFor(who);
   float ease=smooth(0.f,3.8f,elapsed);
   int n=filmIndex();v.shot=9410+scene*20+n;
   if(!heard||sceneAge<2.1f){
     v.fov=.83f;v.eye={-2.16f+sceneAge*.31f,1.66f,4.6f-sceneAge*.29f};v.at={0,1.32f,-.41f};
     if(scene==25){v.eye={2.68f,1.9f,-.15f};v.at={0,1.2f,-4.51f};}
     if(scene==1){v.eye={4,1.42f,3.63f};v.at={.4f,1,-1.83f};}
     return v;
   }
   bool close=n%3!=1;float side=n%2?-1.f:1.f;
   float h=who==C_DEX?1.64f:1.62f*castLook(who).scale;
   if(scene==25&&who==C_DEX)h-=.4f;
   v.at=p+vec3{0,h-(close?.097f:.29f),0};
   vec3 face=who==C_DEX?vec3{-.46f,0,-.89f}:norm(flat(markFor(C_DEX)-p));
   if(scene==25)face=who==C_DEX?vec3{0,0,1}:vec3{0,0,-1};
   v.fov=close?.619f:.753f;
   v.eye=v.at+face*((close?1.38f:2.39f)-.15f*ease)+cross(face,{0,1,0})*side*(.56f-.11f*ease)+vec3{0,close?.07f:.19f,0};
   if((scene==7&&n==0)||(scene==11&&n==3)){v.at={0,1.74f,-4.26f};v.eye={.04f,1.85f,-.41f};v.fov=.808f;}
   if(scene==11&&n==7){v.eye={-2.67f,1.51f,3.8f};v.at={.16f,1.29f,-1.7f};v.fov=.72f;}
   if(scene==25&&n>=4){v.at={1.514f,1.1f,-4.26f};v.eye={1.78f,1.82f,-3.71f};v.fov=.62f;}
   if(scene==24&&n==0){v.eye={1.5f,1.71f,4.24f-ease*.62f};v.at={0,1.04f,-.54f};v.fov=.91f;}
   if(scene==10&&n>=6){v.eye={1.52f,1.28f,2.4f+ease};v.at={-.47f,1.33f,-1.13f};}
 }else{
   vec3 forward=yawDir(yaw)*cosf(pitch)-vec3{0,sinf(pitch),0};
   vec3 target=pos+vec3{0,1.6f+.019f*sinf(phase*2)*sat(speed*.5f),0};
   v.eye=target;v.at=target+forward*9;v.fov=1.07f;
   if(!firstPerson)for(int i=1;i<=29;i++){
     vec3 q=target+(-forward+vec3{0,.23f,0})*(i*.105f);
     if(q.y<.56f||q.y>hall.high-.35f||!hall.clear(q,.18f))break;
     v.eye=q;
   }
 }
 return v;
}
static void performer(MB &b,const Snap &s,const View &v,int who,vec3 p,float a,bool talking){
 Look l=castLook(who);l.lcClock=s.t;
 if(who==C_WREN&&(scene==6||scene==1))l.hold=2;
 if(who==C_SOREL)l.hold=3;
 NpcS n{};n.id=910+who;n.p=p;n.yaw=a;n.talk=talking?1:0;
 Skel sk=npcSkel(n,l,s);lcPose(sk,l,0);Mood mood=moodOf(n);mood.lcClock=s.t;
 vec3 f=yawDir(a),r=cross(f,{0,1,0}),up{0,1,0};
 mood.brow=(scene==10||scene==11?-.27f:.065f)+.05f*sinf(2.42f*s.t+who);
 if(talking){
    auto &wav=CareerVoice::takes[filmCue].pcm;
    size_t i=size_t(24000*std::max(0.f,LCVoice::position()));
    float env=0;for(size_t k=i;k<std::min(wav.size(),i+720);k+=12)env+=std::abs(int(wav[k]))*.000006f;
    mood.talk=1;mood.lcJaw=sat(env);
 }
 float nod=(talking?.033f:.015f)*sinf(s.t*3.1f+who);
 sk.j[J_LOOK]=sk.j[J_HEAD]+norm(f+up*nod+r*(.036f*sinf(1.47f*s.t+who)))*.21f;
 if(((scene==0&&filmIndex()>=5&&filmIndex()<=7)||(scene==24&&filmIndex()>=2&&filmIndex()<=4))&&(who==C_DEX||who==C_MARLOW)){
    auto shoulder=sk.j[J_SHR];sk.j[J_ELR]=shoulder+f*.163f+r*.18f-up*.122f;
    sk.j[J_HAR]=sk.j[J_ELR]+up*.27f;sk.j[J_PMR]=sk.j[J_HAR]+up*.106f;
 }
 if(scene==10&&who==C_WREN){
    float hurt=smooth(4.f,6.f,sceneAge);
    for(int j:{J_PELVIS,J_CHEST,J_NECK,J_HEAD,J_LOOK,J_SHL,J_SHR,J_ELL,J_ELR,J_HAL,J_HAR,J_PML,J_PMR})
       sk.j[j]+=f*(hurt*.12f)-up*(hurt*.127f);
    sk.j[J_ELL]=sk.j[J_SHL]+f*.211f-r*.188f;sk.j[J_HAL]=sk.j[J_ELL]+f*.251f+up*.085f;sk.j[J_PML]=sk.j[J_HAL]+f*.099f;
 }
 if(scene==25&&who==C_DEX){
    for(int j=0;j<J_N;j++)sk.j[j]-=up*.403f;
    for(int j=0;j<2;j++){vec3 p=sk.j[j?J_HIPR:J_HIPL];auto k=p+f*.42f;
      sk.j[j?J_KNR:J_KNL]=k;auto an=k-up*.395f;sk.j[j?J_ANR:J_ANL]=an;
      sk.j[j?J_TOER:J_TOEL]=an+f*.19f-up*.059f;sk.j[j?J_SOR:J_SOL]=an-up*.066f;
    }
 }
 float d=len(v.eye-p);
 drawPerson(b,sk,l,d<14?0:1,mood);
 if(d<5)R.lights.push_back({p+f*1.24f+up*1.93f,rgb(0xffe6ce)*(talking?2.54f:.79f),3.4f,r*.54f,.17f});
 if(scene>=0&&talking&&(room==17||room==14||room==0)){
   vec3 chin=p+up*(1.59f*l.scale);
   R.lights.push_back({chin+f*.79f+up*.24f-r*.36f,rgb(0xffd0ac)*(room==17?4.7f:2.86f),2.52f});
   R.lights.push_back({chin-f*.64f+r*.62f+up*.41f,rgb(0x73caff)*3.2f,2.1f});
 }
 if(scene==10&&who==C_WREN&&filmIndex()<3){
    vec3 hand=sk.j[J_HAL]+up*.041f;
    b.st=S(0x1f282d,M_METAL,.27f);b.roundBox(hand,{.059f,.025f,.078f},.011f);
    b.st=S(0xed9536,M_METAL,.37f);b.roundBox(hand+up*.022f,{.054f,.006f,.069f},.004f);
    b.st=S(0x44f9ff,M_GLOW,.15f,1.2f);b.box(hand+vec3{0,.012f,.079f},{.039f,.004f,.003f});
 }
}
// The memorial holds two static relief portraits cast from uniformed head studies.
// Freeze their pose and fit only the upper chest and face to the brushed-metal mount.
static void portrait(int index,const Snap &s,vec3 at){
 static GpuMesh frameArt[2];auto &relief=frameArt[index];
 if(!relief.n){
   Mesh art;MB artist(&art);NpcS n{};n.id=213+index;n.yaw=index?1.77f:1.41f;
   Rng rng(15021);auto l=index?castLook(C_WREN):roleLook(RL_COP,rng);l.hatT=0;l.hairT=index?l.hairT:2;
   auto pose=npcSkel(n,l,s);auto kit=outfitFor(pose,l,0);drawPerson(artist,pose,l,0,Mood{},&kit);
   vec3 base=pose.j[J_HEAD];float size=1.38f;
   for(auto &vertex:art.v){
     vec3 p=vertex.p-base;
     vertex.p={clampf(size*p.x,-.303f,.303f),clampf(.096f+size*p.y,-.438f,.438f),.055f+.055f*clampf(p.z,-.31f,.31f)};
     for(int k=0;k<3;k++)vertex.c[k]=uint8_t(std::min(255,24+int(vertex.c[k])*(11-k)/12));
     vertex.m[2]=48;
   }
   relief.upload(art);
 }
 R.inst(&relief,frame({1,0,0},{0,1,0},{0,0,1},at,1));
}
static void renderSet(MB&b,const View&v,Snap &s){
 hall.submit();float old=s.t;s.t=scene>=0?sceneAge:roomTime;
 if(room==3||room==17)UL::showcar(VK_POLICE,0x243849,{},vec3{1.53f,0,-2.89f},-.22f,v,s.t);
 if(scene>=0){
   for(int who=C_WREN;who<=C_SOREL;who++)if(positionOf(who)>=0){
      vec3 p=markFor(who),f=markFor(C_DEX)-p;
      performer(b,s,v,who,p,atan2f(f.z,f.x),heard&&subject()==who);
   }
   if(scene==25||len(v.eye-markFor(C_DEX))>1.3f)performer(b,s,v,C_DEX,markFor(C_DEX),scene==25?PI*.5f:-2.16f,false);
   if(scene==10||scene==9){
     float shut=scene==10?smooth(10.f,18.f,sceneAge):0;
     for(float a:{-1.f,1.f}){
       b.st=S(0x3c4652,M_STEEL,.32f);b.box({a*(2.61f-.96f*shut),1.81f,-1.85f},{1.18f,1.81f,.15f});
       b.st=S(0xff3021,M_GLOW,.31f,1);b.box({a*(1.46f-.96f*shut),1.8f,-1.66f},{.023f,1.77f,.048f});
     }
     if(scene==10){
       MachineS q{};q.on=true;q.p={.45f,0,-4.17f};q.dir={0,0,1};q.phase=sceneAge;HCM::sentinel(b,q,len(v.eye-q.p));
       R.lights.push_back({{0,2.65f,-1.1f},rgb(0xff421e)*(2.6f+2*sinf(sceneAge*6)),5});
     }
   }
   if(scene==11||scene==7){
     hall.m=MB(b.out);
     if(scene==11){hall.sign({0,1.33f,-4.32f},"WREN CALDER",.216f,0xffd69a);hall.sign({0,.91f,-4.32f},"2087",.161f);}
     for(int j=0;j<(scene==11?2:1);j++){
       vec3 at{j?1.53f:-1.53f,1.86f,-4.32f};
       hall.box(at,{.364f,.512f,.029f},hall.brass);
       hall.box(at+vec3{0,0,.032f},{.323f,.47f,.009f},hall.black);
       portrait(j,s,at);
       R.lights.push_back({at+vec3{.07f,.42f,1.05f},rgb(0xffdfb5)*1.94f,1.9f});
     }
     hall.m.out=nullptr;
   }
 }else{
   if(room<14){
     static const vec3 deskAt[]={{1.71f,0,-1.72f},{1.71f,0,-1.72f},{1.25f,0,-1.42f},{-2.25f,0,-2.16f},{1.51f,0,-2.65f},{2.35f,0,-3.07f},{1.27f,0,-3.81f},{1.30f,0,-2.88f},{1.28f,0,-2.54f},{1.16f,0,-2.34f},{1.18f,0,-1.46f},{-1.08f,0,-2.86f},{1.19f,0,-2.35f},{1.21f,0,-3.16f}};
     vec3 q=deskAt[room],toward=pos-q;float a=PI*.5f+clampf(wrapPi(atan2f(toward.z,toward.x)-PI*.5f),-.65f,.65f);
     if(len(q-pos)>.46f){
       if(room<2)performer(b,s,v,room==1?C_NAND:rank()==9?C_MARLOW:C_OSEI,q,a,false);
       else {
         Rng seed(237801+room);auto l=roleLook(RL_COP,seed);
         NpcS n{};n.id=3204+room;n.p=q;n.yaw=a;
         auto sk=npcSkel(n,l,s);drawPerson(b,sk,l,0,moodOf(n));WatchKit::outfit(b,sk,l,n,len(q-v.eye));
       }
     }
     if(len(pos-vec3{-1.85f,0,-.12f})>.64f&&partner())performer(b,s,v,C_WREN,{-1.85f,0,-.12f},.97f,false);
   }
   if(!firstPerson&&len(v.eye-pos-vec3{0,1.61f,0})>.73f){
    Look outfit=skaterLook();outfit.lcClock=s.t;outfit.lcMotion=sat(speed*.15f);
    drawPerson(b,PublicVisit::pose(outfit,pos,yaw,3,2,s.t,phase,speed),outfit,0);
   }
   if(room==14){
     vec3 p=indoorGoal();p.y=.04f;
     b.st=S(0xffbb39,M_GLOW,.25f,.86f);b.cyl(p,p+vec3{0,.025f,0},.52f,.52f,32);
     R.lights.push_back({p+vec3{0,1.33f,0},rgb(0xfbbc58)*2.6f,2.7f});
   }
 }
 s.t=old;
}
static void roomMix(){
 Scene &o=snd.post.put();o=Scene{};o.hum=.075f;o.inside=.65f;
 o.master=ears.away?0:.89f;o.crowd=scene>=0?.018f:room==14?.0f:.18f;snd.post.send();
}
}
