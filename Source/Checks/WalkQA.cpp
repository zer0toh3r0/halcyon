// Real night street simulation and renderer. Requires the isolated launcher
// in CheckWalk.py. No injected NPCs, emergencies, lighting or art.
#include "halcyon/Edition.inc"
#include <fcntl.h>
#include <io.h>
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("walk.qa","rb"))return 84;
  if(!VO::init())return 91;
  const bool reel=getenv("WALK_REEL");
  if(reel && _setmode(_fileno(stdout),_O_BINARY)<0)return 88;
  quickFloats();plat::open("Street offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int width=1600,height=900;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  LC::restore(0,false);police.clear();speechBus::clear();
  optics.requested=false;
  constexpr float dt=1.f/60;
  int shot=0,errors=0,tick=0;
  View view{};
  vec3 up{0,1,0};
  auto check=[&](bool ok,const char* what){
    fprintf(stderr,"%s %s\n",ok?"PASS":"FAIL",what);if(!ok)++errors;fflush(stderr);
  };
  auto advance=[&](int count,int key=-1){
    for(int n=0;n<count;n++){
      game.in=Input();
      if(key>=0){game.in.down[key]=true;game.in.hit[key]=!n;}
      if(!(tick++%16))plat::pump();
      view=game.advance(dt,true);
      gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.32f;gEnv.fog=.09f;
    }
  };
  auto place=[&](vec3 p,float yaw){
    W.stream(p,{},true);player.toFoot(p,yaw);player.ground=true;player.sinceMode=1;player.fadeT=0;
    mcam.init=false;mcam.pitch=.052f;mcam.yaw=cam.yaw=hero.yaw=yaw;
    hero.look=yawDir(yaw);hero.heat=0;hero.hp=1;hero.weapon=WP_FISTS;
    advance(48);
  };
  auto render=[&](View v,int passes,bool hud){
    game.photo.on=!hud;game.photo.guides=false;
    for(int i=0;i<passes;i++)game.draw(v,dt,dest.fb,width,height,1);
    game.photo.on=false;
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    if(glGetError()!=GL_NO_ERROR)std::_Exit(85);
  };
  FILE *audio=reel?fopen("night.f32","wb"):nullptr;
  int reelFrames=0,scene=0;
  auto take=[&](int n,auto camera,int key=-1){
    if(!audio)return;
    ++scene;
    snd.tail.store(snd.head.load());
    for(int i=0;i<n;++i){
      advance(1,key);
      game.mix();
      float l[735],r[735],mix[1470];
      snd.Mixer::render(l,r,735);
      for(int j=0;j<735;++j){
        float gain=smooth(0,3200,float(i*735+j))*smooth(0,3200,float((n-i)*735-j));
        mix[j*2]=l[j]*gain;mix[j*2+1]=r[j]*gain;
      }
      if(fwrite(mix,sizeof(float),1470,audio)!=1470)std::_Exit(91);
      View v=camera(float(i)/(n-1));v.shot=9271+scene;v.focus=len(v.eye-v.at);
      render(v,i?1:6,false);
      if(fwrite(photo.data(),1,photo.size(),stdout)!=photo.size())std::_Exit(89);
      reelFrames++;
    }
    fprintf(stderr,"TAKE %d, %d frames total\n",scene,reelFrames);fflush(stderr);
  };
  auto shotAt=[&](std::string title,vec3 eye,vec3 at,float fov,bool hud=false){
    View v{};v.eye=eye;v.at=at;v.fov=fov;v.focus=len(at-eye);v.shot=7230+shot++;
    render(v,6,hud);
    FILE* fp=fopen((title+".rgba").c_str(),"wb");
    if(!fp||fwrite(photo.data(),1,photo.size(),fp)!=photo.size())std::_Exit(88);
    fclose(fp);
    fprintf(stderr,"SHOT %-20s projections %d / %d verts, aircraft %d (%.1fm)\n",title.c_str(),LightWalk::visible,LightWalk::vertices,SkyLanes::visible,std::min(999.f,SkyLanes::closest));
    fflush(stderr);
  };
  Chrome::reset({});
  fprintf(stderr,"Light Walk network %d sites\n",int(LightWalk::atlas.size()));
  int seen=0,collected=0,distinct=0,watch=0,air=0;
  if(reel){
    // Street photography with a free lens. Keep all people and traffic in
    // the frame. Aim at actual performers discovered in the simulation.
    place(hDoorstep,0);
    auto liveAct=[&](int k){
      for(auto &a:life.folk()){
        if(!a.on||a.mode!=Life::M_ACT||a.act!=Life::AC_RIBBON+k)continue;
        float angle=a.yaw;
        vec3 p=a.p+up*1.16f;
        float best=1e9f,yaw=angle;
        for(float dx:{.25f,-.25f,.53f,-.53f,.76f,-.76f}){
          vec3 ray=yawDir(angle+dx),eye=p+ray*3.35f+up*.28f;
          if(!W.clear(eye,p))continue;
          float score=fabsf(dx);
          for(auto &n:life.folk())if(n.on&&a.id!=n.id){
            vec3 diff=n.p-a.p;
            float b=dot(diff,ray);
            if(b>.05f&&b<3.86f)score+=4*smooth(1.05f,.36f,len(diff-ray*b));
          }
          if(score<best){yaw=angle+dx;best=score;}
        }
        if(best>50)continue;
        fprintf(stderr,"ACT %d at %.1f %.1f\n",k,p.x,p.z);
        take(138,[&](float t){
          View v{};v.at=p;v.eye=p+yawDir(yaw+.24f*(t-.5f))*(3.46f-t*.54f)+up*(.29f-.19f*t);v.fov=.792f;
          return v;
        });
        return;
      }
    };
    liveAct(0);
    auto gallery=[&](int district,bool walk){
      for(auto &work:LightWalk::atlas){
        if(work.district!=district||len2(work.p-districtArrival(district))>35*35)continue;
        auto p=work.p,d=work.along;
        place(p-d*(walk?12.4f:7.f),Life::toYaw(d));
        if(!work.active)continue;
        take(walk?174:138,[&](float t){
          View v{};
          if(walk){
            v=view;v.at+=up*.84f;
          }else{
            v.at=p+up*2.35f;
            v.eye=p-d*(5.48f-1.09f*t)+up*(1.71f+.43f*t)+Life::side(d)*(.74f*t-.41f);
            v.fov=.864f;
          }
          return v;
        },walk?K_UP:-1);
        break;
      }
    };
    gallery(8,false);
    place(districtArrival(1),0);
    liveAct(1);liveAct(3);
    auto pos=[&](const SkyLanes::Route &q){
      float a=q.phase+game.shown.t*q.pace;
      return q.center+q.along*(q.reach*sinf(a))+q.across*(q.turn*tanhf(2.92f*cosf(a)))+up*q.y;
    };
    View w=view;
    render(w,1,false);
    int id=-1;float best=1e9f;
    for(int i=0;i<int(SkyLanes::lines.size());i++){
      auto &q=SkyLanes::lines[i];if(!q.y||q.checked!=W.version)continue;
      float score=len(pos(q)-hero.p)+q.y*2;
      if(score<best){id=i;best=score;}
    }
    if(id>=0){
      const auto &q=SkyLanes::lines[id];
      float sign=cosf(q.phase+(game.shown.t+1.f)*q.pace)>0?1.f:-1.f;
      take(138,[&](float t){
        View v{};v.at=pos(q)-up*.41f;
        v.eye=v.at+q.along*sign*(3.05f-1.72f*t)-q.across*sign*2.91f+up*(1.32f-.68f*t);
        v.fov=.799f;return v;
      });
    }
    gallery(2,true);
    gallery(6,false);
    fflush(stdout);fclose(audio);
    check(reelFrames>450,"Free camera pass");
    std::_Exit(errors>0?1:0);
  }
  for(int pass=-1;pass<DS_COUNT;pass++){
    vec3 pos=pass<0?hDoorstep:districtArrival(pass);
    int d=districtAt(pos);
    place(pos,0);
    int actors=0,acts=0,audience=0;
    for(auto &a:life.folk())if(a.on){
      ++actors;
      if(Life::stopped(a)&&Life::sideAct(a.act)){
        int k=a.act-Life::AC_RIBBON;
        acts++;
        if(!(distinct&(1<<k))){
          vec3 center=a.p+up*1.14f;
          vec3 eye=center+yawDir(a.yaw+.35f)*3.16f+up*.37f;
          if(W.clear(eye,center))shotAt(fmt("Act-%d",k),eye,center,.84f);
        }
        distinct|=1<<k;
      }
      if(Life::stopped(a)&&a.act==Life::AC_FILM)++audience;
    }
    if(acts)seen++;watch+=audience;
    vec3 look=pos+up*1.64f;
    shotAt(fmt("Street-%02d",pass+1),view.eye,view.at,view.fov,true);
    air+=SkyLanes::visible;
    int first=-1;
    for(int id:LightWalk::nearby){
      auto &a=LightWalk::atlas[id];
      if(a.district!=d)continue;
      if(first<0||len2(a.p-pos)<len2(LightWalk::atlas[first].p-pos))first=id;
    }
    fprintf(stderr,"WALK %02d %-17s people %d acts %d viewers %d active art %d closest %.1fm\n",pass,DS_NAME[d],actors,acts,audience,int(LightWalk::nearby.size()),first<0?-1.f:len(LightWalk::atlas[first].p-pos));
    if(pass<0)continue;
    if(first<0)continue;
    auto &piece=LightWalk::atlas[first];
    auto p=piece.p;
    vec3 f=piece.along;
    fprintf(stderr,"ART %d %d %d @ %.1f %.1f %.1f dir %.3f %.3f\n",pass,first,piece.form,p.x,p.y,p.z,f.x,f.z);
    place(p-f*6.3f,Life::toYaw(f));
    vec3 center=p+up*2.15f;
    shotAt(fmt("Print-%02d",pass),p-f*5.2f+up*1.58f,center,.92f);
    if(!piece.active)continue;
    auto &rig=Chrome::rig;
    rig.scan=rig.strain=rig.lock[0]=rig.crash=Chrome::panel.scanPaid=0;
    auto cash=hero.cash;
    advance(1,K_HARD);advance(7);
    if(piece.seen())++collected;
    fprintf(stderr,"SCAN %02d count %d delta %ld\n",pass,LightWalk::count(),hero.cash-cash);
    auto paid=hero.cash;
    Chrome::panel.scanPaid=0;Chrome::panel.report();
    check(hero.cash==paid,"No duplicate scan credit");
    if(pass==1)shotAt("Trace",view.eye,view.at,view.fov,true);
    rig.scan=0;
  }
  fprintf(stderr,"STATIONS acts %d/15, viewers %d, families %x, drone submissions %d, scans %d/14\n",seen,watch,distinct,air,collected);
  check(distinct==15&&seen>=11&&watch>=12,"Visible street variety and gatherings at arrivals");
  check(air>0,"Low air traffic shares real gameplay views");
  check(collected==DS_COUNT && LightWalk::count()==DS_COUNT && Chrome::rig.cases==0,"All districts scannable, separate from dispatch");
  auto save=saves.take();save.secs=900;
  SaveData loaded;
  check(Saves::parse(Saves::text(save),loaded)&&loaded.hardware.prints==Chrome::rig.prints,"Light Walk save round trip");
  Chrome::reset({});
  check(LightWalk::count()==0,"Reset on a new save");
  place(hDoorstep,0);
  advance(1,K_INDY);advance(1,K_DOWN);advance(1,K_DOWN);
  int id=LightWalk::closest(false);
  shotAt("Wire",view.eye,view.at,view.fov,true);
  advance(1,K_OK);
  check(id>=0&&gDash.pinOn&&len2(gDash.pin-LightWalk::atlas[id].p)<.04f,"Pin the nearest local artwork");
  // Exercise an actual continuous walk, without re-seeding the population.
  place({729,CURB,-204},.056f);
  vec3 start=hero.p;
  int acts=0,watching=0,meet=0;
  for(int j=0;j<40;j++){
    advance(45,K_UP);
    int now=0;
    for(auto &a:life.folk())if(a.on&&Life::stopped(a)&&len2(a.p-hero.p)<35*35){
      if(Life::sideAct(a.act))++now;
      if(a.act==Life::AC_FILM)++watching;
      if(a.act==Life::AC_MEET)++meet;
    }
    acts+=now>0;
    if(j%6==0)shotAt(fmt("Foot-%02d",j),view.eye,view.at,view.fov,true);
  }
  fprintf(stderr,"ON FOOT %.1fm, samples with an act %d/40, viewers %d, meet %d\n",len(hero.p-start),acts,watching,meet);
  check(acts>6 && len(hero.p-start)>30,"Encounters during a real walk");
  fprintf(stderr,"Walk QA %d shots %d failures\n",shot,errors);fflush(stderr);
  std::_Exit(errors>0?1:0);
}
