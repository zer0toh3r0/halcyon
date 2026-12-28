// Isolated GPU venue survey. Only run through CheckBays.py.
#include "halcyon/Edition.inc"
#include <fcntl.h>
#include <io.h>
#ifdef near
#undef near
#endif
// Check the three rotating venues in every configuration and the four
// fixed sites once. The probes use the same car, character, movement and
// interaction functions as the game. Distances are in metres.
static int checkFloorAccess(){
  using namespace HAL;
  using namespace HAL::Bay;
  const auto savedHour=gEnv.hour;
  const int savedSession=session;
  int errors=0;
  auto extent=[](const Machine &m,vec3 axis){
    const auto &v=VEH[m.spec.kind];
    vec3 a=yawDir(m.angle),b=cross(a,vec3{0,1,0});
    return fabsf(dot(a,axis))*(v.half.x+.105f)+fabsf(dot(b,axis))*(v.half.z+(m.spec.tune.wide?.171f:.091f));
  };
  for(int site=0;site<count;site++){
    UL::data.chapter=site?6:1;
    enter(site);
    const int layouts=site==0||site>=5?10:1;
    int bad=0,poses=0,touch=0,hits=0,trapped=0;
    float minFeet=50,minLimb=50,minCenter=50,minCars=50;
    for(int rot=0;rot<layouts;rot++){
      gEnv.hour=20+.5f*rot;
      session=savedSession;populate();
      // Separating-axis test on each pair of padded vehicle footprints.
      for(auto &m:machines)for(auto &n:machines)if(&m<&n){
        float sep=-99;
        for(float angle:{m.angle,n.angle,m.angle+PI*.5f,n.angle+PI*.5f}){
          vec3 a=yawDir(angle);
          sep=std::max(sep,fabsf(dot(a,m.p-n.p))-extent(m,a)-extent(n,a));
        }
        minCars=std::min(minCars,sep);
        if(sep<=0){
          fprintf(stderr,"CARS site %d at %.1f %.1f %.1f %.1f\n",site,m.p.x,m.p.z,n.p.x,n.p.z);++bad;
        }
      }
      for(auto &g:guests){
        for(auto &o:guests)if(&g<&o&&len(flat(g.p-o.p))<.58f){
          fprintf(stderr,"GUESTS site %d at %.1f %.1f %.1f %.1f\n",site,g.p.x,g.p.z,o.p.x,o.p.z);++bad;
        }
        for(auto &d:desks)if(std::max(fabsf(g.p.x-d.p.x)-d.w,fabsf(g.p.z-d.p.z)-d.d)<.25f){
          fprintf(stderr,"DESK site %d at %.1f %.1f\n",site,g.p.x,g.p.z);++bad;
        }
        for(auto &m:machines){
          float d=m.distance(g.p);minCenter=std::min(minCenter,d);
          if(d<.325f){fprintf(stderr,"GUEST site %d id %d near %s d %.3f\n",site,g.id,VEH[m.spec.kind].name,d);++bad;}
        }
        // Twelve idle and twelve conversation samples. J_LOOK is a gaze
        // target, so it has no physical radius.
        for(int frame=0;frame<24;frame++){
          speaker=frame>=12?g.id:-1;
          Skel s=stance(g,frame*.32f);++poses;
          for(auto &m:machines)for(int j=0;j<J_N;j++)if(j!=J_LOOK){
            vec3 a=s.j[j];if(a.y>VEH[m.spec.kind].cy+VEH[m.spec.kind].half.y)continue;
            float d=m.distance(a);
            if(j==J_TOEL||j==J_TOER||j==J_SOL||j==J_SOR)minFeet=std::min(minFeet,d);
            minLimb=std::min(minLimb,d);
            if(d<.07f&&touch++<15)
              fprintf(stderr,"LIMB site %d id %d joint %d near %s d %.3f\n",site,g.id,j,VEH[m.spec.kind].name,d);
          }
        }
      }
      speaker=-1;
      // Flood the walkable portion of the floor from the entry. A prompt
      // must be the actual nearest action, not merely within range.
      vec3 spawn=pos;std::vector<vec3> reached;
      constexpr int nx=225,nz=169;
      std::vector<char> vis(nx*nz);
      std::vector<int> q;
      q.push_back(nx/2+int(roundf(spawn.x*4))+(nz/2+int(roundf(spawn.z*4)))*nx);
      for(size_t h=0;h<q.size();h++){
        int id=q[h];if(id<0||id>=nx*nz||vis[id])continue;vis[id]=1;
        vec3 p{(id%nx-nx/2)*.25f,0,(id/nx-nz/2)*.25f};
        if(!boundary(p,.31f))continue;
        pos=p;auto k=nearest();if(k.meters<2.34f)reached.push_back(k.p);
        q.insert(q.end(),{id-1,id+1,id-nx,id+nx});
      }
      pos=spawn;
      auto walkable=[&](vec3 p,const char *kind){
        for(auto a:reached)if(len2(flat(a-p))<.01f){++hits;return;}
        if(trapped++<5)
          fprintf(stderr,"BLOCKED site %d rotation %d %s at %.2f %.2f\n",site,rotation,kind,p.x,p.z);
      };
      for(auto &m:machines)walkable(m.p,"car");
      for(auto &g:guests)if(g.id>=0)walkable(g.p,"guest");
      for(auto &d:desks)walkable(d.p,"desk");
      walkable({0,0,18.46f},"exit");
      plat::pump();
    }
    fprintf(stderr,"AUDIT %d rotations %d bad %d hits %d trapped %d poses %d touch %d minFeet %.3f minLimb %.3f minCenter %.3f minCars %.3f\n",
      site,layouts,bad,hits,trapped,poses,touch,minFeet,minLimb,minCenter,minCars);
    fflush(stderr);errors+=bad+touch+trapped;
    gEnv.hour=savedHour;session=savedSession;
  }
  return errors;
}

int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("walk.qa","rb"))return 84;
  if(!VO::init())return 91;

  quickFloats();plat::open("Street offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  const int scale=getenv("UL_4K")?2:1;
  const int width=1920*scale,height=1080*scale;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  bool doors=getenv("UL_DOORS")!=nullptr;
  LC::restore(doors?1:0,doors);police.clear();speechBus::clear();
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
  if(doors){
    auto render=[&](View v,int passes,bool hud){
      game.photo.on=!hud;game.photo.guides=false;
      for(int i=0;i<passes;i++)game.draw(v,dt,dest.fb,width,height,1);
      game.photo.on=false;
      glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);
      glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
      if(glGetError()!=GL_NO_ERROR)std::_Exit(85);
    };
    auto cap=[&](const char *name){
      render(view,6,true);
      if(!getenv("UL_PHOTOS"))return;
      auto f=fopen((std::string(name)+".rgba").c_str(),"wb");
      if(!f||fwrite(photo.data(),1,photo.size(),f)!=photo.size())std::_Exit(88);
      fclose(f);
    };
    UL::restore({});UL::data.joined=true;UL::data.invited=true;UL::data.chapter=6;UL::data.seen=7;
    for(int j=0;j<7;j++){
      UL::menu.close();if(Bay::room>=0)Bay::leave();
      vec3 gate=Bay::wall(j);place(Bay::door(j),-PI*.5f);
      speechBus::clear();gDash.line.clear();gDash.lineT=0;
      int found=Bay::find(),count=0;
      for(auto &c:cars.v)if(c.on&&c.tune.glow&&c.tune.accent)++count;
      fprintf(stderr,"SITE %d [%s / %s] %.2fm from shutter, find %d, free %d, %d street tuners\n",j,Bay::title(j),DS_NAME[districtAt(Bay::door(j))],len(hero.p-gate),found,UL::freeStreet(),count);fflush(stderr);
      check(found==j,"Street reach");
      view.eye=gate+vec3{-.82f,2.1f,9.34f};view.at=gate+vec3{0,2.124f,0};view.fov=.899f;view.focus=len(view.eye-view.at);view.shot=17390+j;view.clearLens=true;
      cap(fmt("street-%d",j).c_str());
      advance(1,K_ACT);
      check(Bay::room==j,"Street to venue");
      advance(24);advance(1,K_ENTER);
      check(Bay::room<0,"Venue to street");
    }
    std::fflush(stderr);std::_Exit(errors>0?1:0);
  }
  Chrome::reset({});
  place({88,CURB,299},0);UL::data={};UL::data.joined=true;UL::data.chapter=6;
  for(int j=0;j<8;++j){auto c=UL::signature(j);UL::data.append(c);}
  UL::data.active=UL::data.fleet[2].id;
  if(getenv("UL_CLEARANCE"))errors+=checkFloorAccess();
  int id=100;auto timer=std::chrono::steady_clock::now();
  auto photoAt=[&](std::string title,vec3 p,vec3 q,float fov){
    View v{};v.eye=p;v.at=q;v.focus=len(q-p);v.fov=fov;v.shot=4900+id++;v.clearLens=true;
    const int loops=title.rfind("actor-",0)==0?(scale==2?14:6):15;
    for(int k=0;k<loops;k++){
      if(k==4){glFinish();timer=std::chrono::steady_clock::now();}
      R.resize(width,height);R.insts.clear();R.lights.clear();R.indoor=true;R.nearZ=.045f;R.statics.clear();R.glassy.clear();R.fades.clear();
      auto &actors=game.actors;actors.clear();gShelf.clock++;gShelf.world=&actors;gActorView.begin(v);gLens=v.eye;gLensZoom=tanf(v.fov*.5f)/tanf(.5f)*R.coarse();
      gWatch=v.eye;R.house();R.parts.clear();MB b(&actors);gCast.begin(&actors);
      Bay::draw(b,v,game.shown);gShelf.world=nullptr;gActorView.active=false;gCast.close();R.render(v,Bay::pos+up*.86f,dest.fb,width,height);
    }
    glFinish();fprintf(stderr,"frame time %.3f ms   ",std::chrono::duration<double>(std::chrono::steady_clock::now()-timer).count()*1000/(loops-4));
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    if(glGetError()!=GL_NO_ERROR)std::_Exit(85);
    if(getenv("UL_PHOTOS")){
      FILE* fp=fopen((title+".rgba").c_str(),"wb");if(!fp)std::_Exit(81);
      if(fwrite(photo.data(),1,photo.size(),fp)!=photo.size())std::_Exit(82);fclose(fp);
    }
    fprintf(stderr,"SHOT %s\n",title.c_str());fflush(stderr);plat::pump();
  };
  for(int j=0;j<7;j++){
    UL::data.chapter=j?6:1;
    Bay::enter(j);Bay::clock=3.10f;
    check(Bay::boundary(Bay::pos,.32f),"entry clear");
    check(Bay::boundary({0,0,17.92f},.311f),"exit clear");
    check(Bay::boundary({0,0,4.0f},.311f),"lift clear");
    fprintf(stderr,"SITE %d, %d cars %d guests\n",j,int(Bay::machines.size()),int(Bay::guests.size()));
    for(auto &g:Bay::guests)for(auto &m:Bay::machines)
      if(m.blocks(g.p))++errors,fprintf(stderr,"CLIP person %d car %d at %.1f %.1f\n",g.id,m.spec.kind,g.p.x,g.p.z);
    for(auto&g:Bay::guests)if(g.id>=0&&(g.id<5||g.id>=15)){
      vec3 a=g.p+yawDir(g.facing)*2;
      if(!Bay::boundary(a+up*1.6f,.2f))++errors,fprintf(stderr,"LENS %d\n",g.id);
    }
    if(!j){
      photoAt("pit",{1.4f,2.01f,12.16f},{.3f,1.68f,-3.39f},.947f);
      photoAt("five",{-13.18f,1.97f,-4.06f},{-4.6f,1.47f,-10.65f},.76f);
      for(int k:{0,1,2,3,4,15,16}){
        vec3 p=Bay::who(k)+up*(1.569f*Bay::crew[k].stature);
        photoAt(fmt("actor-%d",k),p+yawDir(Bay::heading(k))*1.28f,p-up*.096f,.576f);
      }
    }
    if(j==1)photoAt("vault",{-14.2f,2.03f,5.63f},{-4.24f,.84f,11.38f},.83f);
    if(j==2)photoAt("dealer",{5.7f,2.29f,-1.89f},{0,2.1f,-11.f},.91f);
    if(j==3)photoAt("cut",{-3.47f,1.58f,5.63f},{-7.58f,1.95f,-2.81f},.89f);
    if(j==4)photoAt("rustline",{12.94f,1.54f,-4.31f},{1.4f,2.41f,-12.64f},.84f);
    if(j==5)photoAt("lantern",{-12.91f,1.32f,-2.17f},{-20.28f,1.26f,3.98f},.87f);
    if(j==6)photoAt("spire",{12.2f,1.66f,9.73f},{3.47f,1.7f,-.89f},.772f);
    if(j==3||j==5)for(auto &g:Bay::guests)if((g.id>=5&&g.id<15)||g.id==17){
        vec3 p=g.p+up*(1.569f*Bay::crew[g.id].stature);
        photoAt(fmt("actor-%d",g.id),p+yawDir(g.facing)*1.28f,p-up*.096f,.576f);
    }
  }
  std::fflush(stderr);std::_Exit(errors>0?1:0);
}
