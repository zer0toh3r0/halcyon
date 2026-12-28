static Car viewed(){
  Menu &s=menu;
  if(s.page==BENCH)return s.draft;
  if(s.page==LOT)return sample(s.row);
  if(s.page==INSPECT)return rival(s.who);
  if(s.page==DETAIL)return data.fleet[s.car];
  if(s.page==BOARD)return Raceway::event(s.row).rival<0?loaner(s.row):rival(Raceway::event(s.row).rival);
  if(s.page==ENTRY){
    if(s.event>=16&&fmodf(s.phase,6)>3)return rival(Raceway::event(s.event).rival);
    return choice(s.event,s.car);
  }
  if((s.page==STORE||s.page==CUT)&&!data.fleet.empty())return data.fleet[s.row];
  return {};
}
static bool showcase(){
  return menu.phone&&(menu.page==DETAIL||menu.page==BOARD||menu.page==ENTRY||
    (menu.page==STORE&&!data.fleet.empty()));
}
static View menuView(float dt){
  if(Bay::room<0&&!showcase()){Bay::preview=false;return lastView;}
  if(Bay::room<0&&!Bay::preview)Bay::hang.buildFor(1);
  Bay::clock+=dt;
  Bay::preview=menu.page!=HUB&&menu.page!=MAP&&menu.page!=NOTE;
  if(!Bay::preview)return Bay::view();
  Bay::previewCar=viewed();Bay::spin=0;
  auto &h=VEH[Bay::previewCar.kind];
  vec3 d=yawDir(menu.angle);
  float zoom=std::max(3.2f,h.half.x*2.88f+.58f);
  vec3 target=Bay::lift+vec3{0,h.cy,0};
  View v{};v.eye=target+d*zoom+vec3{0,.23f*zoom,0};
  v.at=target+cross(d,vec3{0,1,0})*(.211f*zoom);
  v.fov=.69f;v.focus=len(v.eye-target);v.shot=72050+Bay::previewCar.kind;
  return v;
}
static void titles(GLuint fb,int w,int h){
  ink.begin(fb,w,h);
  float W=ink.W,H=ink.H;
  bool pad=Gamepad::connected;
  auto box=[&](float x,float y,float a,float b,unsigned col,float alpha=1){ink.box(x,y,a,b,2,Ink::C(col,alpha));};
  auto txt=[&](float x,float y,std::string str,float size,unsigned col=white,int align=-1,Face f=FN_CAPS){
    ink.text(f,size,x,y,Ink::C(col),str,align);
  };
  auto fit=[&](float x,float y,std::string str,float size,float width,unsigned col=white,Face f=FN_CAPS){
    ink.fit(f,size,x,y,Ink::C(col),str,width);
  };
  if(scene>=0){
    auto &c=script[lineIndex];
    box(0,0,W,52,0x01050b);box(0,H-92,W,92,0x01050b);
    txt(35,26,"THE UNDERLINE     /     "+std::string(chapter(scene)),17,ice);
    txt(W-34,26,pad?"A   NEXT      HOLD B   SKIP":"E   NEXT      HOLD SPACE   SKIP",15,faint,1);
    if(skip>0)box(W-212,44,178*sat(skip/.72f),3,ice);
    if(lineTime<0){
      box(0,0,W,H,0x020712,sat(-lineTime*.5f));
      txt(W*.5f,H*.5f-43,fmt("THE UNDERLINE    /    %02d",scene+1),19,ice,0);
      txt(W*.5f,H*.5f+6,chapter(scene),55,white,0,FN_STEN);
    }else{
      txt(W*.5f,H-68,racerName(c.actor),17,colors[c.actor],0);
      float wid=std::min(W-110,1060.f);
      ink.text(FN_BODY,std::min(23.f,1.f*wid/std::max(1.f,ink.width(FN_BODY,23,c.line))*23),W*.5f,H-35,Ink::C(white),c.line,0);
    }
    ink.flush();return;
  }
  if(!menu.page){ink.flush();return;}
  auto &s=menu;float x=28,y=(H-628)*.5f,B=464;
  const char *sections[]={"","Garage","Collection","Personal vehicle","Race board","Entry card","Workshop","Crown Motor House","Salvage","Rival file","Destinations","Messages","Appraisal"};
  if(Bay::room<0&&!showcase())box(0,0,W,H,0x040912,.57f);
  box(x,y,B,628,dark,.982f);box(x,y,B,4,ice);box(x+18,y+28,7,18,ice);
  for(int j=0;j<4;j++)box(x+31+j*6,y+28,3,18,j==3?red:ice);
  txt(x+68,y+37,"THE UNDERLINE",17,ice);txt(x+B-20,y+37,"$"+commas(hero.cash),20,gold,1);
  txt(x+20,y+80,s.page==LOT&&!Bay::room?"Pit   /   Used lot":sections[s.page],31,white,-1,FN_STEN);
  box(x+20,y+107,B-40,1,0x294153);
  auto label=[&](float dy,const std::string&a,unsigned c=white){fit(x+24,y+dy,a,20,B-48,c);};
  auto body=[&](float dy,const std::string&a,unsigned c=faint){fit(x+24,y+dy,a,19,B-47,c,FN_BODY);};
  auto row=[&](int i,float dy,const std::string &a,const std::string &b="",unsigned color=white,float rh=41){
    bool selected=s.row==i;
    if(selected){box(x+12,y+dy-rh*.48f,B-24,rh,ice,.13f);box(x+12,y+dy-rh*.48f,3,rh,ice);}
    fit(x+26,y+dy,a,19,b.empty()?399:237,selected?ice:color);
    if(!b.empty())txt(x+B-24,y+dy,b,16.5f,selected?white:0xbacee0,1);
  };
  auto spec=[&](Car c,float at){
    auto v=tunedSpec(c.kind,c.tune);
    label(at,VEH[c.kind].name);
    body(at+28,fmt("%s    %d    /    %.0f kW    /    %.0f km/h    /    %.0f kg",grade(bracket(c)),rating(c),v.power,3.6f*v.vmax,v.mass));
    body(at+52,option(0,c)+"    /    "+option(1,c)+"    /    "+option(6,c));
  };
  std::string controls=pad?"D-PAD   SELECT       A   OPEN       B   BACK":"ARROWS   SELECT       ENTER   OPEN       ESC   BACK";
  auto &fleet=data.fleet;
  if(s.page==HUB){
    row(0,154,"My collection",fmt("%d vehicles",int(fleet.size())));
    row(1,212,"Spin    /    Messages",data.joined?"The Pit":data.invited?"1 unread":"Offline");
    row(2,270,"Race board",data.joined?chapter(data.chapter):"Invite only");
    row(3,328,"Shops & meets","Set waypoint");
    label(411,data.chapter==6?"LINE CHAMPION":"AFTER HOURS",ice);
    body(451,data.joined?std::string("Up next    /    ")+chapter(data.chapter):"Spin will text you between jobs.");
    body(479,"Fast Travel  /  Underground for cars and parts.");
  }else if(s.page==NOTE){
    label(148,"SPIN    /    LOWMARKET",ice);
    if(!data.invited)body(207,"No messages yet. Return between jobs.");
    else{
      body(192,"Dex. Spin here. Look for an old ticket booth");
      body(221,"where Lowmarket gives way to the Rookery.");
      body(250,"You get one lap in our spare, then the Five.");
      body(279,"No guns. If you see somebody stranded, stop.");
      body(308,"Last driver in buys the coffee.");
      body(380,data.joined?std::string("Current chapter    /    ")+chapter(data.chapter):"Free entry. Keep your own car if you lose.",gold);
      row(0,461,data.joined?"Pin the Pit":"Accept invitation and pin the Pit");
    }
  }else if(s.page==MAP){
    for(int i=0;i<Bay::count;i++){
      bool show=Bay::access(i);row(i,148+52*i,show?Bay::title(i):"Locked",show?fmt("%.0f m",len(flat(hero.p-Bay::door(i)))):"");
    }
  }else if(s.page==STORE||s.page==CUT||s.page==LOT){
    bool sell=s.page==CUT,lot=s.page==LOT;
    int count=lot?lotSize():int(fleet.size());
    if(!count){label(183,"Empty bay",ice);body(222,"Fast Travel   /   Underground",gold);body(254,"The Pit sells used cars by the entrance.");body(285,"Crown Motor House offers test drives.");}
    int first=std::max(0,std::min(s.row-3,count-8));
    for(int i=first;i<std::min(first+8,count);i++){
      Car c=lot?sample(i):fleet[i];float dy=142+(i-first)*39;
      std::string name=VEH[c.kind].name;
      if(c.origin>=0)name=std::string(racerName(c.origin))+"   /   "+name;
      row(i,dy,name,lot||sell?"$"+commas(lot?shop(c.kind):appraisal(c)):fmt("#%03d   %s",c.id,c.id==data.active?"ON STREET":c.display<0?"STORED":"DISPLAY"),white,37);
      box(x+17,y+dy-10,4,20,c.col);
    }
    if(count)spec(viewed(),458);
    if(sell&&count)controls=pad?"A   SELL       Y   NIGHT PARTS       B   BACK":"ENTER   SELL       SPACE   NIGHT PARTS       ESC   BACK";
    if(lot)controls=pad?"A   BUY       Y   TEST DRIVE       B   BACK":"ENTER   BUY      SPACE   TEST DRIVE      ESC   BACK";
    if(s.ask){label(550,lot?"Confirm purchase":count==1?"Sell your last vehicle?":"Confirm sale. This cannot be undone.",gold);}
  }else if(s.page==DETAIL){
    spec(viewed(),150);
    const char* names[]={"Call this build","Store active car","Modify vehicle","Cycle display bay","Pin home garage"};
    for(int i=0;i<5;i++)row(i,262+i*51,names[i],i==3?(viewed().display>=0?fmt("Bay %02d",viewed().display+1):"Stored"):"");
  }else if(s.page==BENCH){
    Car &c=fleet[s.car];auto &d=s.draft;int top=std::clamp(s.row-4,0,RESET-8);
    txt(x+B-24,y+80,fmt("%02d   /   %02d",s.row+1,RESET+1),16,faint,1);
    // Installed, changed and selected states remain distinct while scrolling.
    for(int i=top;i<top+9;i++){
      float dy=132+(i-top)*34;bool active=s.row==i;
      bool pending=i<NP?c.tune.*(parts[i].field)!=d.tune.*(parts[i].field):i<STYLE?option(i,c)!=option(i,d):i==STYLE&&s.lookIndex;
      row(i,dy,partName(i,d),active&&i!=RESET?"<   "+option(i,d)+"   >":option(i,d),i==STYLE?gold:white,32);
      if(pending)box(x+17,y+dy-5,4,10,gold);
      if(active&&i<NP){
        int n=parts[i].limit+1;
        for(int k=0;k<n;k++)box(x+212+k*7,y+dy-3,4,7,k==d.tune.*(parts[i].field)?ice:0x416679);
      }
    }
    box(x+B-7,y+116,2,305,0x243b4c);box(x+B-7,y+116+top*305.f/(RESET+1),2,9*305.f/(RESET+1),ice);
    auto a=tunedSpec(c.kind,c.tune),b=tunedSpec(c.kind,d.tune);
    auto stat=[&](int i,const char *name,float was,float now,float cap,const char* unit){
      float sx=x+24+i*140,frac=sat(now/cap),orig=sat(was/cap);
      unsigned col=fabsf(now-was)<.001f?white:now>was?ice:red;
      txt(sx,y+445,name,13,faint);txt(sx,y+470,fmt(i==2?"%.2f %s":"%.0f %s",now,unit),20,col);
      box(sx,y+487,119,4,0x24394b);box(sx,y+487,119*frac,4,0x5c8799);
      if(fabsf(frac-orig)>.001f)box(sx+119*std::min(orig,frac),y+487,119*fabsf(frac-orig),4,col);
      box(sx+119*orig,y+485,2,8,white);
    };
    stat(0,"POWER",a.power,b.power,650,"kW");
    stat(1,"TOP SPEED",a.vmax*3.6f,b.vmax*3.6f,350,"km/h");
    stat(2,"GRIP",a.grip,b.grip,2.1f,"");
    int bill=price(c,d);
    label(523,(s.ask?"Install changes?     $":"Parts     $")+commas(bill),hero.cash<bill?red:s.ask?gold:ice);
    txt(x+B-24,y+523,fmt("%s    %d",grade(bracket(d)),rating(d)),17,white,1);
    if(!s.ask&&s.status.empty()){
      bool locked=data.chapter<4&&((d.tune.motor==2&&c.tune.motor!=2)||(d.tune.boost==2&&c.tune.boost!=2));
      fit(x+24,y+557,locked?"Beat Static to unlock race boost and high output.":s.row==STYLE?
        "Five coordinated looks. Cycle back to Current to undo.":s.row==RESET?
        "Preview factory setup before confirming.":s.row>=NP?(pad?"Hold Y to fine-tune by one step.":"Hold SPACE to fine-tune by one step."):"Press up twice from Finish for five studio looks.",17,B-48,locked?gold:faint,FN_BODY);
    }
    controls=pad?"LB / RB   ADJUST     Y   ORBIT     A   INSTALL     B   EXIT":"LEFT / RIGHT   ADJUST    MOUSE   ORBIT    ENTER   FIT";
    // Paint chips read from the exact draft used by the preview renderer.
    float ax=W-343,ay=y;
    box(ax,ay,315,68,dark,.92f);
    for(int i=0;i<2;++i){
      unsigned col=i?inkOf(d.tune):d.col;
      float left=ax+15+150*i;
      box(left,ay+14,39,39,white,.25f);box(left+2,ay+16,35,35,col);
      txt(left+51,ay+22,i?"ACCENT":"BODY",13,faint);
      txt(left+51,ay+43,fmt("#%06X",col),16,white);
    }
  }else if(s.page==BOARD||s.page==ENTRY){
    bool picking=s.page==ENTRY;
    int ev=picking?s.event:s.row;auto &e=Raceway::event(ev);
    const char* format[]={"Sprint","Circuit   /   2 laps","Time attack","Pink slip"};
    // Fit the registered crossings to a north-up chart. Zero is the grid,
    // a circuit crosses that same line again at each lap.
    const auto &gates=[](int id)->const std::vector<vec3>&{
      static std::vector<vec3> saved[Raceway::N];
      if(saved[id].empty())saved[id]=Raceway::course(id);
      return saved[id];
    }(ev);
    float ax=W-374,ay=y;
    box(ax,ay,346,146,dark,.95f);box(ax,ay,4,146,e.mode==Raceway::SLIP?red:ice);
    for(int i=0;i<=6;++i)box(ax+18+i*24,ay+17,1,112,0x203344);
    for(int i=0;i<=4;++i)box(ax+18,ay+25+i*24,144,1,0x203344);
    vec2 lo{gates[0].x,gates[0].z},hi=lo;
    for(auto g:gates){lo.x=std::min(lo.x,g.x);lo.y=std::min(lo.y,g.z);hi.x=std::max(hi.x,g.x);hi.y=std::max(hi.y,g.z);}
    float scale=std::min(130.f/std::max(1.f,hi.x-lo.x),96.f/std::max(1.f,hi.y-lo.y));
    auto pos=[&](vec3 g){return vec2{ax+90,ay+73}+(vec2{g.x,g.z}-(hi+lo)*.5f)*scale;};
    bool lap=e.mode==Raceway::CIRCUIT;
    int total=int(gates.size())-(lap?0:1);
    for(int i=0;i<total;i++)ink.line(pos(gates[i]),pos(gates[(i+1)%gates.size()]),2.6f,Ink::C(ice));
    for(auto g:gates){auto pt=pos(g);box(pt.x-2,pt.y-2,4,4,white);}
    auto pin=[&](vec2 p,unsigned col){box(p.x-6,p.y-6,12,12,dark);box(p.x-4,p.y-4,8,8,col);};
    if(!lap)pin(pos(gates.back()),gold);
    pin(pos(gates.front()),red);
    fit(ax+183,ay+28,e.name,20,154,white);
    txt(ax+183,ay+58,fmt("%02d  GATES%s",total,lap?" / LAP":""),15,ice);
    txt(ax+183,ay+81,fmt("%.2f KM",Raceway::distance(ev)*.001f),16,faint);
    box(ax+183,ay+110,8,8,red);txt(ax+197,ay+114,lap?"START  /  FINISH":"START",13,white);
    if(!lap){box(ax+255,ay+110,8,8,gold);txt(ax+269,ay+114,"FINISH",13,white);}
    if(!picking&&ev>=6){
      for(int j=-2;j<=2;j++){
        int id=boardRow(ev,j);row(id,224+j*41,Raceway::event(id).name,format[Raceway::event(id).mode],white,39);
      }
    }else{
      label(145,fmt("%02d   /   %s",ev+1,e.name),ice);
      body(176,std::string(format[e.mode])+"    /    "+racerName(e.rival));
      if(picking){
        Car c=choice(ev,s.car);
        row(0,222,std::string("<   ")+VEH[c.kind].name+"   >",c.id?fmt("#%03d  /  %s %d",c.id,grade(bracket(c)),rating(c)):"LOANER");
        body(257,option(0,c)+"    /    "+option(1,c)+"    /    $"+commas(VEH[c.kind].value));
        if(ev>=16)body(286,reclaim(ev)?"Recovery race. Loaner allowed. No new stake.":"Lose this car if beaten. Win it back here.",gold);
        else body(286,ev<6?"Your car is safe. Retry for free.":"No title transfer.",ice);
      }else{
        body(230,data.chapter==6?"Cash rematch    /    No title transfer":e.rival<0?"No stake. Torque supplies a free loaner.":"Prize    /    "+std::string(VEH[signature(e.rival).kind].name),gold);
        body(269,data.chapter==6?"Rematch at the original chapter pace.":"Story entry. Keep your own car even if you lose.");
      }
    }
    auto r=rival(e.rival);
    label(349,fmt("%s    /    %.1f km    /    %s",grade(s.diff),Raceway::distance(ev)*.001f,racerName(e.rival)),ice);
    body(382,e.mode==Raceway::TIME?fmt("Beat the clock    /    %.0f seconds",Raceway::limit(ev,s.diff)):
      fmt("%s   %s %d   /   %s   /   $",VEH[r.kind].name,grade(bracket(r)),rating(r),option(1,r).c_str())+commas(VEH[r.kind].value));
    body(417,"Entry    $"+commas(fee(ev,s.diff))+"        Purse    $"+commas(payout(ev,s.diff)),gold);
    int ms=data.best[ev*4+s.diff];
    body(452,fmt("Wins   %d      /      ",data.wins[ev])+(ms?fmt("Best   %.2f s",ms*.001f):std::string("No time recorded")));
    label(508,s.ask?(ev>=16&&!reclaim(ev)?"Sign over your car if beaten?":"Confirm entry and race"):picking?"Confirm vehicle":ev<6?"Choose vehicle":pad?"LB / RB    Change difficulty":"Left / right    Change difficulty",s.ask?gold:ice);
    if(picking)controls=pad?"D-PAD   CAR      A   CONFIRM      B   BACK":"ARROWS   CAR      ENTER   CONFIRM      ESC   BACK";
  }else if(s.page==INSPECT){
    label(153,racerName(s.who),colors[s.who]);spec(rival(s.who),207);
    auto c=rival(s.who);
    for(int j=0;j<4;j++)row(-1,310+39*j,partName(8+j,c),option(8+j,c));
    row(0,492,"Challenge");
  }else if(s.page==STOLEN&&hero.veh>=0){
    auto &c=cars.v[hero.veh];label(160,c.s().name);body(238,"Parts value    $"+commas(c.s().value/18));
    label(322,s.ask?"Confirm permanent sale":"Sell this vehicle",gold);
  }
  if(!s.ask&&!s.status.empty())fit(x+24,y+561,s.status,16,B-48,gold,FN_BODY);
  box(x+20,y+579,B-40,1,0x284256);
  fit(x+21,y+603,s.ask?(pad?"A    CONFIRM      B    CANCEL":"ENTER    CONFIRM       ESC    CANCEL"):controls,16,B-42,ice);
  if(Bay::preview){
    auto c=viewed();float a=W-352,b=H-122;
    box(a,b,324,74,dark,.91f);box(a,b,4,74,inkOf(c.tune));
    txt(a+18,b+19,s.page==BENCH&&s.lookIndex?styles[s.lookIndex-1].name:s.page==ENTRY&&s.event>=16?(fmodf(s.phase,6)>3?"OPPONENT":"YOUR ENTRY"):c.origin>=0?racerName(c.origin):"TORQUE   /   BUILD VIEW",15,ice);
    fit(a+18,b+49,VEH[c.kind].name,26,292);
  }
  ink.flush();
}
}
void Bay::action(int room,int what,int index){
  using namespace UL;
  openMenu(HUB);
  if(what==0)board();
  if(what==1)menu.go(STORE);
  if(what==2){
    int i=0;while(i<lotSize()&&offered(i)!=index)++i;
    menu.go(LOT,i<lotSize()?i:0);
  }
  if(what==3)menu.go(UL::CUT);
  if(what==4){menu.who=index;menu.go(INSPECT);}
  if(what==5&&index>=0&&index<int(data.fleet.size())){menu.car=index;menu.go(DETAIL);}
  if(what==6){if(data.fleet.empty())menu.go(STORE);else bench(std::max(0,data.find(data.active)));}
}
