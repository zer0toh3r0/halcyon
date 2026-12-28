namespace NW {
static void drawStreet(MB &b,const Snap&s,const View&v){
 if(duty){fieldDraw(b,s,v);Stop::draw(b,s,v);}
 for(int j=0;j<14;j++){
  if(!duty&&(!joining||j!=1))continue;
  vec3 p=door(j);float d=len(p-v.eye);if(d>75)continue;
  MB m=b;unsigned c=(joining||stepType==ANNEX&&j==4)?0xffc553:0x5fe8ff;
  p.z-=1.3f;
  m.st=S(c,M_GLOW,.16f,1.21f);
  for(float a:{-1.f,1.f}){
    m.box(p+vec3{a*1.58f,1.53f,0},{.023f,1.5f,.037f});
    m.box(p+vec3{a*1.58f,.024f,1.6f},{.021f,.012f,1.59f});
  }
  m.box(p+vec3{0,3.01f,0},{1.6f,.027f,.035f});
  if(d<31){
    vec3 q=p+vec3{0,2.38f+.056f*sinf(s.t*3),1.42f};
    for(float a:{-1.f,1.f})m.cyl(q,q+vec3{a*.245f,.2f,0},.034f,.034f,10);
    R.light(p+vec3{0,1.4f,1},rgb(c)*1.76f,3.9f);
  }
 }
}
static void panel(){
 auto C=[](unsigned a,float b=1.f){return Ink::C(a,b);};
 auto white=C(0xf5f9ff),ice=C(0x67e9ff),warm=C(0xffcb76),navy=C(0x07121f),quietC=C(0xa6c0d0);
 float W=ink.W,H=ink.H,x=W*.5f-246,y=(H-628)*.5f;
 ink.box(0,0,W,H,0,C(0x020716,.54f));
 ink.shade(x,y,492,628,22,32,C(0x01050b,.84f));
 ink.box(x,y,492,628,22,C(0x497188));ink.box(x+2,y+2,488,624,21,navy);
 ink.box(x+10,y+11,472,606,13,C(0x0c2032));
 ink.box(x+202,y+6,88,5,2,C(0x04111b));
 ink.text(FN_CAPS,13,x+31,y+38,ice,"HCPD    /    NIGHTWATCH");
 ink.fit(FN_CAPS,13,x+460,y+38,white,duty?fmt("BADGE    %04d",file.badge):"RECRUITMENT",185,1);
 std::string name=menu==1?"Start over?":menu==2?"Dispatch":menu==7?"Field guide":menu==3?"Fast travel":menu==4?"Watch Command":menu==5?"End shift?":menu==6?"The future of CED":duty?titles[rank()]:stored?"Your career":"Join the Watch";
 ink.fit(FN_STEN,37,x+30,y+79,white,name,433);
 std::string sub,info;
 if(!duty){
   sub=stored?fmt("%s   /   Badge %04d",titles[earned(file.next)],file.badge):"A separate career in this save slot";
   info=joining?"Go to Vice & Nightlife on Lantern Row.":stored?std::string(chapters[earned(file.next)])+(passed(10,file.next)?"   /   Solo":"   /   Wren Calder"):"Your story, cars and gear stay safe.";
   if(menu==1){sub="This replaces your police career only.";info="Your Last Call story stays safe.";}
 }else{
   sub=fmt("%s   /   %d calls   /   %d arrests",chapters[rank()],file.calls,file.arrests);
   info=fmt("%s   /   %d merit",partner()?(file.trust>=55?"Calder   +   Trusted":"Partner   /   Wren Calder"):"Solo patrol",file.merit);
   if(menu==2){sub=selectedOrder<0?"Request help at your location":DS_NAME[selectedOrder];info="Choose one unit or order.";}
   if(menu==3){sub="Choose a station";info="Enter the lobby. Other districts pause your call.";}
   if(menu==7){sub="Street stops and calls";info="Choose a control to see how it works.";}
   if(menu==4){sub=std::string("Patrols   /   ")+DS_NAME[agencyPick];info=fmt("%d operations   /   Left or right changes district",file.ops);}
   if(menu==5){sub="Keep your badge and progress.";info="Unfinished calls restart when you return.";}
   if(menu==6){sub="Both choices keep you as Chief.";info="You can change this in Watch Command.";}
 }
 if(duty&&!menu){
   for(int i=0;i<9;i++)ink.box(x+31+48*i,y+164,44,3,1,i<rank()?ice:C(0x294158));
   ink.icon(IC_SHIELD,x+430,y+78,38,ice);
 }
 ink.fit(FN_BODY,20,x+31,y+121,ice,sub,430);
 ink.fit(FN_BODY,17,x+31,y+148,quietC,info,430);
 auto q=choices();int count=int(q.size());row=std::clamp(row,0,count-1);
 int first=std::min(std::max(0,row-5),std::max(0,count-7));
 for(int i=first;i<std::min(count,first+7);i++){
   float yy=y+183+(i-first)*46.f;bool on=i==row;
   ink.box(x+24,yy,443,41,5,on?ice:C(0x152e43));
   ink.fit(FN_CAPS,16,x+41,yy+20,on?navy:white,q[i].title,380);
   if(on)ink.icon(IC_CHEV,x+446,yy+20,17,navy);
 }
 if(count>7)ink.box(x+473,y+184+317.f*first/count,3,317.f*7/count,1,quietC);
 if(!duty&&!stored&&!damaged&&menu==0){
   ink.icon(IC_SHIELD,x+96,y+408,93,C(0x53e8f4));
   ink.text(FN_STEN,22,x+165,y+392,white,"VICE & NIGHTLIFE");
   ink.text(FN_CAPS,15,x+165,y+422,quietC,"LANTERN ROW    /    02");
 }
 std::string msg=status;
 if(msg.empty()&&!duty){if(auto why=denied())msg=why;else if(damaged)msg="Could not read the previous duty record.";}
 if(msg.empty()&&menu==7){
   const char *details[]={"Face someone on foot. Keep them in view.","Get close. Check for evidence or a warrant.","Cuff them. Wrongful arrests cost merit.","Let them go if the search comes up clean.","Get close. Tackling bystanders costs trust.","Equip fists. Face the target within 11 m.","On a call, keep the suspect in sight.","Choose Police to find all 14 stations.","Return to your duty phone."};
   msg=details[std::clamp(row,0,8)];
 }
 if(msg.empty()&&menu==2&&q[row].action>=100){
   int id=q[row].action-100;
   static constexpr const char *orders[]={"Calder closes in and makes the arrest.","Calder holds position and covers you.","Let Calder drive. Steer to take control.","Send a patrol car to back you up.","Slow the fleeing car with spikes.","Block the route ahead of the suspect.","Bring in tactical officers.","Launch an aerial scout.","Deploy a Warden on the ground.","Fly a response team into the area.","Call in the specialist team.","Bring your personal escort.","Replace the duty vehicle.","Dispatch a heavy vehicle.","Issue a ticket after checking ID."};
   if(id>=0&&id<int(std::size(orders))){
     float delay=Beat::shift.cooldown[id];
     msg=delay>0?fmt("Ready in %d s",int(ceilf(delay))):orders[id];
   }
 }
 if(msg.empty()&&menu==3&&row<14)msg=house[row];
 if(msg.empty()&&!menu&&duty){
    switch(q[row].action){
     case 15:msg="Pause this call and patrol on your own.";break;
     case 16:msg="Restart the paused call at its district.";break;
     case 17:msg="Learn to stop, search and arrest people.";break;
     case 11:msg="Travel directly to a station lobby.";break;
     case 12:msg="Select to cycle your unlocked uniforms.";break;
     case 41:msg="Pause the story to take a nearby call.";break;
     case 14:msg="Save this shift and return to your street save.";break;
    }
 }
 if(msg.empty()&&duty)msg=taskName();
 if(msg.empty()&&menu==0)msg="Start at the station. Meet your partner.";
 ink.fit(FN_BODY,18,x+30,y+537,warm,msg,432);
 ink.box(x+30,y+563,430,1,0,C(0x305369));
 ink.fit(FN_CAPS,14,x+246,y+589,white,Gamepad::connected?"D-PAD   Choose           A   Select           B   Back":"UP / DOWN   Choose      ENTER   Select      ESC   Back",434,0);
}
static void overlay(GLuint fb,int w,int h){
 ink.begin(fb,w,h);
 float H=ink.H,W=ink.W,x=W*.5f;
 auto C=[](unsigned a,float b=1.f){return Ink::C(a,b);};
 auto dark=C(0x050e1d,.925f),white=C(0xf0faff),teal=C(0x64edff),gold=C(0xffc85f);
 bool pad=Gamepad::connected;
 auto strip=[&](std::string a,float y,float maxW){
   float width=std::min(maxW,ink.width(FN_BODY,20,a)+46);
   ink.box(x-width*.5f,y-20,width,40,6,dark);
   ink.fit(FN_BODY,20,x,y,white,a,width-24,0);
 };
 auto caption=[&](int i,float y){
   auto &l=lines[i];auto n=names[l.who-C_WREN];
   bool air=scene<0;
   std::string source=fmt("%s%s",scene==22&&l.who==C_WREN?"RECORDING   /   ":air?"RADIO   /   ":"",n);
   float fs=air?18:23,cap=air?13:15;
   float span=std::min(air?std::min(425.f,W*.46f):W-120,std::max(ink.width(FN_BODY,fs,l.text),ink.width(FN_CAPS,cap,source))+(air?30.f:42.f));
   float centre=air?W-22-span*.5f:x;
   ink.box(centre-span*.5f,y-(air?28:34),span,air?56:68,6,dark);
   ink.fit(FN_CAPS,cap,centre,y-(air?12:16),teal,source,span-22,0);
   ink.fit(FN_BODY,fs,centre,y+(air?10:12),white,l.text,span-22,0);
 };
 if(screen)panel();
 else if(scene>=0){
   ink.box(0,0,W,49,0,C(0x030915));ink.box(0,H-48,W,48,0,C(0x030915));
   ink.fit(FN_CAPS,16,30,25,teal,fmt("NIGHTWATCH     /     %s",films[scene]),600);
   ink.fit(FN_CAPS,14,W-28,25,white,pad?"A   Next      Hold B   Skip":"E   Next      Hold SPACE   Skip",400,1);
   if(!heard){
     const char *card=scene==12?"18 MONTHS LATER":scene==15?"TWO YEARS LATER":scene==17?"A YEAR LATER":scene==20?"THREE MONTHS LATER":house[room];
     ink.box(22,H-156,44+std::min(411.f,std::max(ink.width(FN_CAPS,14,card),ink.width(FN_STEN,29,films[scene]))),83,4,dark);
     ink.text(FN_CAPS,14,44,H-132,gold,card);
     ink.fit(FN_STEN,29,44,H-99,white,films[scene],411);
   }else caption(filmCue,H-101);
   if(skipT>0)ink.box(0,H-4,W*sat(skipT/.8f),4,0,teal);
 }else if(room>=0){
   const char *desk=room==0&&rank()<9?"CENTRAL   /   PUBLIC DESK":house[room];
   ink.box(24,22,34+std::min(310.f,std::max(ink.width(FN_STEN,22,desk),ink.width(FN_CAPS,14,titles[rank()]))),67,6,dark);
   ink.fit(FN_STEN,22,41,46,white,room==0&&rank()<9?"CENTRAL   /   PUBLIC DESK":house[room],310);
   ink.fit(FN_CAPS,14,41,72,teal,titles[rank()],284);
   if(room==14){
     std::string text=stepType==ESCAPE?"Get out through the service tunnel":stepType==VAULT?"Take the drive before the doors close":roomStage?"Find the Warden black box":"Find the medical records";
     float d=len(flat(indoorGoal()-pos));
     strip(d<2.1f?(pad?"X    ":"E    ")+text:fmt("%s    /    %d m",text.c_str(),int(ceilf(d))),H-72,720);
   }else strip(pad?"X   Duty desk      Y   Exit      RS   View":"E   Duty desk       F   Exit       C   View",H-71,720);
 }else if(duty||joining){
   int near=nearDoor();bool entry=!Stop::busy()&&near>=0&&(joining?near==1:!launched||!stepType||stepType==ANNEX);
   std::string prompt;
   if(duty){
     auto read=fieldReadout();
     std::string action=Stop::prompt(pad);
     bool civilian=!action.empty()||Stop::busy();
     int id=Stop::focus();
     if(!hud.help){
       const int zone=stepType?site:std::clamp(int(districtAt(hero.p)),0,13);
       auto alert=read.hostile&&!civilian?C(0xff785c):teal;
       float width=std::clamp(ink.width(FN_BODY,20,taskName())+32.f,273.f,359.f);
       ink.box(22,21,width,94,6,dark);
       ink.box(22,21,4,94,2,alert);
       ink.icon(IC_SHIELD,47,43,20,teal);
       ink.fit(FN_CAPS,14,64,43,teal,fmt("HCPD   %04d    /    %s",file.badge,titles[rank()]),width-131);
       ink.fit(FN_CAPS,13,width+6,43,gold,fmt("%d MERIT",file.merit),76,1);
       ink.fit(FN_BODY,20,38,70,white,taskName(),width-32);
       ink.fit(FN_CAPS,13,38,96,C(0xb5cddd),DS_NAME[zone],width-150);
       ink.fit(FN_CAPS,13,width+6,96,teal,pad?"UP    Duty phone":"F2    Duty phone",113,1);
       if((civilian||read.active)&&!entry){
         float distance=civilian&&id>=0&&id<NPC_N?len(hero.p-life.npc[id].p):read.meters;
         auto tag=civilian?Stop::busy()?"Street stop":"Civilian":read.label;
         float progress=civilian?Stop::progress():read.progress;
         ink.box(22,120,width,45,5,dark);
         ink.fit(FN_CAPS,15,38,140,alert,tag,width-193);
         ink.fit(FN_CAPS,14,width-99,140,white,fmt("%.1f m",distance),69,1);
         std::string kit=hero.riding()?"IN UNIT":hero.weapon!=WP_FISTS?"WEAPON":read.cooldown>.04f?fmt("TASER  %.1fs",read.cooldown):"TASER READY";
         ink.fit(FN_CAPS,13,width+6,140,read.cooldown>.04f?gold:teal,kit,94,1);
         ink.box(38,156,width-32,3,1,C(0x2a4157));
         if(progress>.001f)ink.box(38,156,(width-32)*sat(progress),3,1,alert);
       }
     }
     if(!hud.help){
       prompt=civilian?action:fieldPrompt();
       if(!civilian&&!launched&&stepType)prompt=fmt("%d m   /   %s",int(len(flat(destination()-hero.p))),stepType==ANNEX?"Find the annex door":"Follow the gold marker");

       if(pad)for(auto pair:{std::pair<const char*,const char*>{"[G]","D-pad left"},{"[E]","X"},{"[F]","Y"},{"[H]","LS"},{"[J]","RT"}}){
          auto k=prompt.find(pair.first);if(k!=std::string::npos)prompt.replace(k,3,pair.second);
       }
       std::string streetNote=Stop::status();
       std::string message=saveError?"Save failed. Check storage.":noteT>0&&!note.empty()&&note!=taskName()?note:!streetNote.empty()?streetNote:fieldNotice();
       if(!message.empty()&&message!=taskName()){
         float y=((civilian||read.active)&&!entry)?188.f:138.f;
         float span=std::min(W*.4f,ink.width(FN_BODY,17,message)+30.f);
         ink.box(22,y-18,span,36,5,dark);
         ink.fit(FN_BODY,17,37,y,streetNote.empty()?gold:white,message,span-26);
       }
       if(radio>=0)caption(radio,190);
     }
   }else if(!entry)prompt="Report to HCPD Vice & Nightlife for intake";
   if(entry)prompt=std::string(pad?"X    ":"E    ")+(joining?"Enter HCPD for intake":stepType==ANNEX&&near==4?"Enter the Ridge Street annex":house[near]);
   if(!prompt.empty())strip(prompt,H-106,std::min(W-410,792.f));
 }
 ink.flush();
}
}
