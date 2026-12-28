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
  quickFloats();plat::open("Clinic offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int width=1600,height=900;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=1;R.outputMode=0;R.headroom=1;
  LC::restore(0,false);police.clear();speechBus::clear();
  constexpr float dt=1.f/60;
  int shot=1,errors=0;
  auto step=[&](int count){
    for(int n=0;n<count;n++){
      game.in=Input();
      if(!(n%20))plat::pump();
      game.advance(dt,true);
      gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.36f;gEnv.fog=.125f;
    }
  };
  auto capture=[&](const char *name,vec3 eye,vec3 target,float fov,bool eyes=false,bool hud=false){
    game.photo.on=!hud;game.photo.guides=false;
    int veh=game.shown.veh;
    if(!hud)game.shown.veh=0;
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
  for(int i=0;i<ChromeArt::count;i++){
    auto o=ChromeArt::sites[i].base,q=ChromeArt::point(i);
    W.stream(q,{},true);player.toFoot(q,-PI*.5f);player.sinceMode=1;player.ground=true;player.fadeT=0;
    mcam.init=false;mcam.pitch=.035f;mcam.yaw=cam.yaw=hero.yaw=-PI*.5f;
    hero.look=yawDir(hero.yaw);hero.heat=0;hero.hp=1;hero.armor=1;gDash.search=false;missions.restT=0;
    optics.requested=false;hero.weapon=WP_FISTS;player.equipStreet();
    Chrome::rig.owned=Chrome::rig.enabled=1|(1<<Chrome::EDGE);
    step(i?8:36);
    const auto &site=ChromeArt::sites[i];
    int own=0,blocking=0,lease=0,land=0;
    for(auto &t:W.tile)if(t->kind==TK_BLOCK&&t->dist(o)<site.half+2){
      std::unique_ptr<Kit> k(W.assemble(*t));
      for(auto &shop:k->baysBehind){
        if(!site.owns(shop.center,shop.normal,shop.half*2))continue;
        auto uv=Kit::surgeryHeader[i];
        if(shop.art.x==uv.x&&shop.art.z==uv.z&&shop.art.y==uv.y&&shop.art.w==uv.w)++lease;
      }
    }
    W.near(o.x,o.z,12,[&](int k,const Solid &a){
      if(a.y0>o.y+4.35f||a.ya<=o.y+.01f)return false;
      if(fabsf(a.cx-o.x)<.001f&&fabsf(a.cz-o.z-.025f)<.001f&&fabsf(a.hx-site.half+.046f)<.001f){++own;return false;}
      float u,v;
      for(float x=.16f-site.half;x<site.half;x+=.19f)for(int z=-4;z<=5;z++){
        if(a.local(o.x+x,o.z+z*.2f,u,v,.10f)){
          fprintf(stderr,"OVERLAP %d %.2f %.2f h %.2f %.2f\n",k,a.cx,a.cz,a.y0,a.ya);
          ++blocking;return false;
        }
      }
      return false;
    });
    for(int x=-2;x<=2;x++)for(int z=0;z<6;z++){
      vec3 p=q+vec3{.63f*x,0,.472f*z};
      if(Player::roomAt(p)&&fabsf(W.ground(p.x,p.z,1.3f).y-CURB)<.02f)++land;
    }
    bool pass=own==1&&!blocking&&lease==1&&land==30&&Chrome::panel.nearby()==i;
    if(!pass)++errors;
    fprintf(stderr,"CLINIC %s [%s] %s lease=%d width=%.2f own=%d nearby=%d access=%d/30 pass=%d\n",ChromeArt::name(i),DS_NAME[districtAt(q)],Player::roomAt(q)?"clear":"blocked",lease,site.half*2,own,Chrome::panel.nearby(),land,pass);fflush(stderr);
    // Exclude the photographer, their board, and extras crossing the lens.
    game.shown.flags=(game.shown.flags|SNF_HIDE)&~SNF_BOARD;
    auto wide=std::string(ChromeArt::name(i))+" street",oblique=std::string(ChromeArt::name(i))+" sidewalk";
    capture(wide.c_str(),o+vec3{-(site.half*.91f),2.84f,15.65f},o+vec3{0,2.77f,0},.784f);
    vec3 sideEye=o+vec3{-site.half-3.10f,1.76f,5.76f};
    for(auto &extra:game.shown.npc)if(len2(extra.p-o)<8*8||len2(extra.p-sideEye)<5*5)extra.id=-1;
    capture(oblique.c_str(),sideEye,o+vec3{0,1.93f,.89f},.78f);
    capture(ChromeArt::name(i),o+vec3{.24f,2.28f,4.35f+.722f*site.half},o+vec3{0,2.17f,.2f},.593f+site.half*.075f);
    if(i>0)continue;
    capture("operator",o+vec3{-.94f,1.624f,2.52f},o+vec3{.096f,1.52f,0},.468f);
    if(getenv("HALCYON_CLINICS_ONLY"))continue;
    game.shown.flags&=~SNF_HIDE;
    auto qeye=q+vec3{0,1.607f,0};
    player.toFoot(o+vec3{.91f,0,4.07f},.29f);hero.yaw=mcam.yaw=cam.yaw=.29f;hero.look=yawDir(.29f);step(26);
    auto prepare=[&](){
      game.shown.flags&=~SNF_BOARD;
      for(auto &extra:game.shown.npc)if(len2(extra.p-hero.p)<5.4f*5.4f)extra.id=-1;
    };
    prepare();
    q=game.shown.pos;
    qeye=q+vec3{0,1.609f,0};
    capture("razors",qeye,qeye+vec3{1,-.076f,.34f},.993f,true);
    capture("razors-hud",qeye,qeye+vec3{1,-.076f,.34f},.993f,true,true);
    capture("bracer",q+vec3{2.26f,1.37f,1.92f},q+vec3{.1f,1.175f,0},.611f);
    // Drive the same cut as the player without applying damage to passers-by.
    player.clip=&CL_JAB;player.clipHit=.16f;player.go(Player::A_HIT,.48f,.058f);
    player.struck=true;step(10);prepare();
    capture("lunge",q+vec3{1.01f,1.35f,2.18f},q+vec3{.49f,1.21f,0},.671f);
    capture("strike",qeye,qeye+vec3{1,-.076f,.34f},.993f,true);
    step(30);
  }
  std::_Exit(errors>0?1:0);
}
