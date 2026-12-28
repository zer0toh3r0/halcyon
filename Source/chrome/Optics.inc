// Optics are drawn after Hud::live, whose VP is the actual camera this frame.
// Declutter in screen space, and prioritize response sites over traffic.
static void trace(const View &v){
  float w=ink.W,h=ink.H;
  ink.box(0,0,w,h,0,color(0x05756c,.078f));
  if(rig.flash>0){
    float y=(1-rig.flash/.58f)*h;
    ink.box(0,y,w,1,0,color(mint,.52f));
    ink.box(0,y-18,w,18,0,color(mint,0),color(mint,.12f));
  }
  std::array<vec2,10> used{};int n=0;
  auto label=[&](vec3 at,const std::string &name,unsigned c,bool priority=false){
    float x,y;
    if(n>=int(used.size()) || !hud.project(at,x,y) || x<101 || x>w-101 || y<h*.21f || y>h*.77f ||
        (x<w*.19f && y>h*.62f))return;
    if(fabsf(x-.5f*w)<95&&fabsf(y-.5f*h)<27)y-=48;
    for(int j=0;j<n;j++)if(fabsf(x-used[j].x)<181 && fabsf(y-used[j].y)<35)return;
    if(!priority && W.ray(v.eye,norm(at-v.eye),len(at-v.eye),true)<len(at-v.eye)-.65f)return;
    used[n++]={x,y};
    float span=std::min(174.f,ink.width(FN_CAPS,13,name)+22);
    ink.box(x-span*.5f,y-11,span,22,2,color(navy,.91f));
    ink.box(x-span*.5f,y-11,2,22,1,color(c));
    ink.fit(FN_CAPS,13,x,y,color(c),name,span-13,0);
    ink.line({x,y+11},{x,y+18},1,color(c));ink.disc(x,y+20,2,color(c));
  };
  for(auto &call:responders.calls)if(call.active())
    label(call.site+vec3{0,2.32f,0},fmt("%s / %s",responseName(call.kind),call.flagged?"FILED":"$60+"),call.flagged?mint:sun,true);
  for(int id:LightWalk::nearby){
    const auto &p=LightWalk::atlas[id];
    if(len2(hero.p-p.p)>44*44)continue;
    auto &show=LightWalk::programs[p.district];
    label(p.p+vec3{0,4.1f,0},fmt("%s / %s",show.name,p.seen()?"ARCHIVED":"SCAN 14m"),p.seen()?mint:show.edge);
  }
  if(!police.suppressed()){
    auto identify=[&](vec3 at,const char *kind,unsigned col){
      if(len2(at-hero.p)<88*88)label(at,fmt("%s   %.0fm",kind,len(at-hero.p)),col);
    };
    if(police.heli.on)identify(police.heli.p,"KESTREL / DROP",0xffffff);
    for(auto &m:police.warden)if(m.on&&!m.dead)identify(m.p+vec3{0,3.8f,0},m.angry?"WARDEN / HOT":"WARDEN",m.angry?0xff7c58:0x90dfff);
    for(auto &m:police.watcher)if(m.on&&!m.dead)identify(m.p+vec3{0,.61f,0},m.angry?"WATCHER / LOCK":"WATCHER",0x67cfff);
    for(int i=11;i>=0;--i){auto &q=police.team[i];if(q.on&&!q.out)identify(q.p+vec3{0,2.3f,0},
      i==11?"GLASS / LEAD":i==10?"GLASS / COIL":i>=8?"GLASS / ARC":"TACTICAL",i>=8?0xff4c67:0x82c9ff);}
  }
  for(auto &q:police.a){
    if(!q.on||q.out||len2(q.p-hero.p)>62*62)continue;
    bool crew=q.gang>=0&&q.gang<GANG_N;
    const char *role=crew?GANG_NAME[q.gang]:q.role==AR_THUG?"ARMED":q.role==AR_SWAT?"TACTICAL":"POLICE";
    label(q.p+vec3{0,2.36f,0},fmt("%s   %.0fm",role,len(q.p-hero.p)),crew?GANG_COL[q.gang]:q.hostile?0xff7689:0x84baff);
  }
  for(int j=0;j<ChromeArt::count;j++){
    auto p=ChromeArt::point(j);
    if(len2(p-hero.p)<65*65)label(p+vec3{0,2.8f,0},fmt("PATCH  /  %.0fm",len(hero.p-p)),mint,true);
  }
  for(auto &q:life.npc)if(q.on&&len2(q.p-hero.p)<24*24 && (q.vendor||q.hp<.72f))
    label(q.p+vec3{0,q.rag>=0?1.1f:2.17f,0},q.vendor?"VENDOR  /  $3":q.hp>0?"INJURED":"NO PULSE",sun);
  for(auto &car:cars.v)if(car.on&&len2(car.p-hero.p)<32*32&&n<8)
    label(car.p+vec3{0,car.s().cy+car.s().half.y+.58f,0},
      fmt("%s   %.0f%%",car.s().name,100*sat(car.health)),car.health<.4f?0xff937d:mint);
}
static void overlay(GLuint fb,int pw,int ph,const View &v){
  if(hero.mode!=PM_FOOT && hero.mode!=PM_CAR)return;
  ink.begin(fb,pw,ph);
  bool foot=hero.mode==PM_FOOT;
  if(rig.scan&&foot)trace(v);
  if(rig.shield>.23f){
    float a=smooth(.23f,.51f,rig.shield);
    for(int q=0;q<2;q++)for(int i=0;i<7;i++){
      float x=q?ink.W-4.f:4.f,y=ink.H*.5f+(i-3)*16;
      ink.line({x,y-6},{x+(q?-9:9)*a,y},2,color(stock[WEAVE].color,a*.7f));
    }
  }
  if(rig.slow||rig.crash){
    const unsigned hue=rig.crash?0xff456e:sun;
    float alpha=rig.crash?.14f:.095f;
    ink.box(0,0,ink.W,84,0,color(hue,alpha),color(hue,0));
    ink.box(0,ink.H-84,ink.W,84,0,color(hue,0),color(hue,alpha));
    for(int j=0;j<18;j++){
      float y=ink.H*(.22f+.032f*j),d=(.5f+.5f*cosf(.57f*j+panel.t*3))*(rig.echo?48:13)+3;
      ink.box(0,y,d,1,0,color(hue,.56f));ink.box(ink.W-d,y,d,1,0,color(hue,.56f));
    }
  }
  if(foot){
    bool loaded=rig.shield>0||rig.spring>0||rig.strain>0||rig.coolant>0||rig.lock[0]>0||rig.lock[1]>0;
    float x=ink.W-217,y=ink.H-134;
    if(loaded || (blades()&&hero.weapon==WP_FISTS)){
      unsigned tint=rig.strain>74?0xff6588:rig.slow?sun:mint;
      ink.box(x,y,187,53,4,color(navy,.89f));
      std::string status=rig.crash?fmt("OVERLOAD    %.1fs",rig.crash):
        rig.slow?fmt("REFLEX    %.1fs",rig.slow):rig.scan?fmt("TRACE    %.1fs",rig.scan):
        rig.shield?"UNDERWEAVE":rig.spring?"SPRINGHEEL":rig.coolant?fmt("COOLANT    %.0fs",rig.coolant):blades()&&hero.weapon==WP_FISTS?"RAZORS":"NEURAL LOAD";
      ink.fit(FN_CAPS,13,x+11,y+14,color(tint),status,125);
      ink.text(FN_DIN,15,x+176,y+14,color(white),fmt("%d%%",int(rig.strain)),1);
      ink.box(x+11,y+26,165,3,1,color(0x344354));
      if(rig.strain>0)ink.box(x+11,y+26,165*sat(rig.strain*.01f),3,1,color(tint));
      for(int k=0;k<2;k++){
        std::string t=k?"REFLEX":"SCAN";
        t+=!rig.active(Part(k))?"   -":rig.lock[k]>0?fmt("   %.0fs",ceilf(rig.lock[k])):"   ON";
        ink.text(FN_CAPS,11,x+(k?98:11),y+41,color(dim),t);
      }
    }
  }
  if(rig.crash>0 && foot){
    float x=ink.W-217,y=ink.H-189;
    ink.box(x,y,187,49,4,color(navy,.92f));
    ink.text(FN_CAPS,13,x+11,y+15,color(0xff7898),"CYBERPSYCHOSIS");
    ink.text(FN_BODY,14,x+11,y+33,color(white),"Wait or buy a cold drink");
  }
  int site=panel.nearby();
  if(site>=0&&!LC::nearHost()){
    float x=ink.W*.5f,y=ink.H*.775f;
    unsigned c=ChromeArt::accent(site);
    ink.box(x-137,y-21,274,42,4,color(navy,.96f));
    ink.box(x-137,y-21,4,42,2,color(c));
    ink.key(x-121,y,Gamepad::connected?"@X":"E",15);
    ink.fit(FN_CAPS,16,x-82,y,color(c),"CHROME   /   "+std::string(ChromeArt::name(site)),199);
  }
  if(panel.noticeT>0 && !LC::sms.shown && (!rig.crash || panel.scanPaid>0)){
    float span=std::min(400.f,ink.width(FN_BODY,16,panel.notice)+32);
    float x=ink.W-29-span,y=196;
    Ink::Dim mask(ink,sat(panel.noticeT*4));
    ink.box(x,y,span,31,3,color(navy,.91f));
    ink.box(x,y,3,31,1,color(mint));
    ink.fit(FN_BODY,16,x+15,y+15,color(white),panel.notice,span-24);
  }
  ink.flush();
}
