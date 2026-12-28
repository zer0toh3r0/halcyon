// Isolated tracking camera. A repeatable test lane over Lantern Row is the
// only change to the street scene. Uses the same aircraft and renderer as play.
#include "halcyon/Edition.inc"
#include <fcntl.h>
#include <io.h>
#ifdef near
#undef near
#endif
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("drones.qa","rb"))return 84;
  if(!VO::init())return 91;
  const bool reel=getenv("DRONE_REEL");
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
  place({729,CURB,-204},0);
  const char* names[]={"Freight","Patrol","Lantern","Mint"};
  for(int type:{1,0,2,3}){
    float pace=.136f,reach=32.f;
    float phase=-game.shown.t*pace-(reel?.223f:0);
    SkyLanes::lines={{{730,0,-214},{1,0,0},{0,0,1},reach,2.4f,pace,phase,6.1f,type,int(W.version)}};
    auto centre=[&](){
      float t=game.shown.t+phase*5,a=phase+game.shown.t*pace;
      return vec3{730+reach*sinf(a),6.1f+.062f*sinf(t*2.15f)+.104f*sinf(t*.97f)-(type?0.f:.082f),
                  -214+2.4f*tanhf(2.92f*cosf(a))};
    };
    if(reel){
      take(type<2?210:144,[&](float t){
        View v{};v.at=centre();
        float theta=type==1?.42f+1.10f*t:type==0?1.31f-1.08f*t:type==2?2.36f+1.24f*t:-1.6f+1.17f*t;
        float rise=type==1?1.34f-2.46f*t:type==0?-1.4f+1.32f*t:type==2?.4f+1.55f*t:-.48f-1.85f*t;
        v.eye=v.at+yawDir(theta)*(type==3?2.1f+2.8f*t*t:2.33f+.32f*cosf(PI*2*t))+up*rise;
        v.fov=.734f;return v;
      });
    }else{
      auto portrait=[&](const char* suffix,float theta,float height,float distance,float fov=.73f){
        vec3 p=centre();
        shotAt(std::string(names[type])+suffix,p+yawDir(theta)*distance+up*height,p,fov);
        check(SkyLanes::visible==1,"Airframe on test route");
      };
      portrait("-top",.68f,1.48f,2.13f);
      portrait("-front",-.53f,-.41f,2.42f);
      if(type<2){
        portrait("-rear",2.45f,.68f,2.22f);
        portrait("-side",1.33f,-1.28f,2.04f);
        portrait("-street",-.26f,-4.45f,3.8f,1.f);
        portrait("-block",.018f,-3.f,23,.32f);
        portrait("-far",.034f,-3.f,55,.19f);
      }
    }
  }
  if(reel){fflush(stdout);fclose(audio);check(reelFrames==708,"Flight reel");}
  fprintf(stderr,"Drone QA %d shots %d failures\n",shot,errors);fflush(stderr);
  std::_Exit(errors>0?1:0);
}
