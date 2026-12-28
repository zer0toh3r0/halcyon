// Render the actual street through the offscreen target without showing a
// gameplay window, opening an audio output, or touching the normal save dir.
#include "halcyon/Edition.inc"
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!fopen("views.txt","r"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Street offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int width=1600,height=900;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=1;R.outputMode=0;R.headroom=1;
  LC::restore(0,false);police.clear();speechBus::clear();
  constexpr float dt=1.f/60;
  int shot=1,errors=0;
  View view{};
  auto step=[&](int count){
    for(int n=0;n<count;n++){
      game.in=Input();
      if(!(n%20))plat::pump();
      view=game.advance(dt,true);
      gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.54f;gEnv.fog=.125f;
    }
  };
  auto capture=[&](const char *name,vec3 eye,vec3 target,float fov,bool eyes=false,bool hud=false){
    game.photo.on=!hud;game.photo.guides=false;
    int veh=game.shown.veh;
    if(!hud){game.shown.veh=0;game.shown.flags&=~SNF_BOARD;}
    for(int j=0;j<10;j++){
      View v{};v.eye=eye;v.at=target;v.shot=8190+shot;v.fov=fov;v.streetEyes=eyes;
      game.draw(v,dt,dest.fb,width,height,1);
    }
    game.shown.veh=veh;game.photo.on=false;
    ++shot;
    std::string fn=std::string(name)+".rgba";
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    FILE *f=fopen(fn.c_str(),"wb");if(!f)std::_Exit(85);
    fwrite(photo.data(),1,photo.size(),f);fclose(f);
    if(glGetError()!=GL_NO_ERROR)std::_Exit(89);
    fprintf(stderr,"SHOT %s\n",name);fflush(stderr);
  };
  auto place=[&](vec3 p,float yaw){
    W.stream(p,{},true);player.toFoot(p,yaw);player.ground=true;player.sinceMode=1;player.fadeT=0;
    mcam.init=false;mcam.pitch=.07f;mcam.yaw=cam.yaw=hero.yaw=yaw;
    hero.look=yawDir(yaw);hero.heat=0;
    step(32);
  };
  auto check=[&](bool ok,const char* what){
    fprintf(stderr,"%s %s\n",ok?"PASS":"FAIL",what);if(!ok)++errors;fflush(stderr);
  };
  auto buy=[&](){
    game.in=Input();game.in.hit[K_ACT]=game.in.down[K_ACT]=true;
    game.advance(dt,true);
  };
  place(hDoorstep,0);
  capture("Doorstep",view.eye,view.at,view.fov,false,true);
  check(len2(hDoorstep-Kit::counters[3].pos)>6.5f*6.5f,"starter camera setback");
  for(int i:{3,4,17}){
    auto &c=Kit::counters[i];auto q=c.apron();vec3 f=norm(c.pos-q);
    place(q,atan2f(f.z,f.x));
    check(Player::roomAt(q)&&len(NightMarket::nearest(hero.p)-q)<.02f,"reachable order");
    int staff=0;
    for(auto &a:life.folk())if(a.on&&a.vendor&&len(a.p-c.pos)<1.9f){
      fprintf(stderr,"STAFF %.2f %.2f %.2f hold %d\n",a.p.x,a.p.y,a.p.z,a.hold);
      ++staff;
    }
    check(staff==1,"one attendant");
    hero.cash=30;hero.hp=.51f;Chrome::rig.strain=62;Chrome::rig.coolant=0;
    step(2);
    fprintf(stderr,"PROMPT %s\n",gDash.tip.c_str());
    buy();step(13);
    check(hero.cash==27&&fabsf(hero.hp-.91f)<.005f&&Chrome::rig.coolant>=44&&Chrome::rig.strain<=.1f,"single payment + healing + cooling");
    hero.hp=1;buy();step(2);check(hero.cash==27,"no double charge");
    hero.hp=.3f;hero.cash=2;buy();step(2);check(hero.cash==2&&hero.hp<.35f,"insufficient funds");
    step(13);
    int service=0;
    for(auto &a:game.shown.npc)if(a.id>=0&&len2(a.p-c.cook())<.17f&&(a.hold==HD_DRIP||a.hold==HD_TONGS)){
      auto &l=gWardrobe[a.look];
      auto sk=personSkel(a,l,game.shown);
      vec3 grip=StreetHands::grip(sk.j,a.hold==HD_DRIP,l,.053f);
      fprintf(stderr,"SERVICE progress %.3f reach %.3f height %.3f\n",StreetHands::offer(a.a),dot(grip-a.p,-f),grip.y-CURB);
      service+=StreetHands::offer(a.a)>.87f&&dot(grip-a.p,-f)>.45f&&grip.y-CURB>1.22f;
    }
    check(service==1,"server presents above worktop");
    game.shown.flags|=SNF_HIDE;
    const char* names[]={"Drift","Coil","Historic"};
    std::string name=names[i==3?0:i==4?1:2];
    capture(name.c_str(),c.pos-f*4.44f+vec3{-.94f,1.71f,0},c.pos+vec3{0,1.29f,0},.685f);
    capture((name+"Close").c_str(),c.pos-f*2.35f+vec3{-.64f,1.61f,0},c.pos+vec3{0,1.46f,0},.562f);
    if(i==3)capture("Starter",c.pos-f*3.1f+vec3{-4,1.46f,0},c.pos+vec3{0,1.43f,0},.714f);
    capture((name+"Service").c_str(),c.pos-f*1.73f+vec3{.015f,1.54f,0},c.cook()+vec3{0,1.41f,0},.411f);
    game.shown.flags&=~SNF_HIDE;
    if(i==4){
      auto &a=NightMarket::addresses[i];int idx=W.tile[a.tile]->prop0+a.local;
      W.breakProp(idx);gEvents.push(EV_PROP,c.pos,1,idx,0);
      step(14);check(len2(NightMarket::nearest(q)-q)>1,"broken food cart dropped from locator");
      hero.hp=.53f;hero.cash=18;buy();step(2);check(hero.cash==18,"no sale at wreck");
    }
  }
  // Sample a full routine at each pace. A crossover or a palm that
  // teleports to the next beat produces an obvious velocity discontinuity.
  bool fluid=true;
  for(int id=0;id<4;id++){
    NpcS actor{};actor.id=id;
    Look l{};l.scale=.91f+.058f*id;
    for(int k=0;k<960;k++){
      StreetShow a(k/240.f,actor,l),b((k+1)/240.f,actor,l);
      for(int ball=0;ball<3;ball++)fluid&=len(a.ball(ball)-b.ball(ball))<.021f;
    }
  }
  check(fluid,"continuous throws, catches and transfers at all four tempos");
  int j=0;
  for(auto &post:life.posts())if(post.act==Life::AC_CASCADE){
    auto f=yawDir(post.yaw);auto p=post.p;
    place(p+f*3.33f,post.yaw+PI);
    step(45);
    bool show=false;
    for(auto &a:life.folk())if(a.on&&a.hold==HD_CASCADE&&len(a.p-p)<.48f)show=true;
    check(show,"performer in position");
    game.shown.flags|=SNF_HIDE;
    capture(("Cascade"+std::to_string(++j)).c_str(),p+f*4.15f+vec3{f.z*.55f,1.54f,-f.x*.55f},p+vec3{0,1.28f,0},.693f);
    if(j==1||j==3||j==4){
      step(14);
      game.shown.flags|=SNF_HIDE;
      capture(("Audience"+std::to_string(j)).c_str(),p+f*3.19f+vec3{f.z*2.35f,1.37f,-f.x*2.35f},p+f*.42f+vec3{0,1.26f,0},.638f);
    }
    if(j==3||j==4){
      step(26);game.shown.flags|=SNF_HIDE;
      capture(("Plaza"+std::to_string(j)).c_str(),p+f*2.83f+vec3{-f.z*.92f,1.08f,f.x*.92f},p+vec3{0,1.42f,0},.685f);
    }
    if(j==1){
      int replies=0,rain=0,stops=0;
      for(int i=0;i<36;i++){
        step(18);
        if(life.reply.line)++replies;
        for(auto &a:life.folk())if(a.on){
          rain+=a.hold==HD_RAIN;
          stops+=a.act==Life::AC_CROWD;
        }
      }
      fprintf(stderr,"SAMPLES conversations %d rain %d spectators %d\n",replies,rain,stops);
    }
    game.shown.flags&=~SNF_HIDE;
  }
  // Return to Lowmarket and leave the centre of the counter open.
  // Watch actual walkers approach. The frame is optional in sparse traffic.
  auto &cart=Kit::counters[3];
  place(cart.apron()+vec3{3.9f,0,-.8f},2.68f);
  bool joined=false,doubled=false,received=false;
  for(int k=0;k<120&&!received;k++){
    step(9);
    int line=0;
    for(auto &a:life.folk()){
      if(!a.on||a.act!=Life::AC_BUY||a.mode!=Life::M_ACT||a.site<0||
         len2(a.p-cart.apron())>3.1f)continue;
      ++line;
      if(!joined||(!received&&a.hold==HD_SIP&&a.phone>.8f)){
        received|=a.hold==HD_SIP;
        joined=true;
        game.shown.flags|=SNF_HIDE;
        capture(received?"Pickup":"Ordering",cart.apron()+vec3{a.p.x<cart.pos.x?-2.3f:2.3f,1.64f,-2.14f},
                cart.pos+vec3{0,1.36f,-.41f},.692f);
        game.shown.flags&=~SNF_HIDE;
      }
    }
    if(line>1)doubled=true;
  }
  fprintf(stderr,"SERVICE live customer %d collected %d\n",joined,received);
  check(!doubled,"one customer per window");
  std::_Exit(errors>0?1:0);
}
