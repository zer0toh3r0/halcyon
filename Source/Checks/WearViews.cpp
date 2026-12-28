// Real gameplay captures for implant mounting, including board and weapon
// interference. Run via CheckWear.py under isolated APPDATA. This file does
// not draw any character, prop or hardware mesh of its own.
#include "halcyon/Edition.inc"
#include <fcntl.h>
#include <io.h>
#ifdef far
#undef far
#endif
#ifdef near
#undef near
#endif

int main(){
  using namespace HAL;
  using namespace HAL::Chrome;
  using HAL::Chrome::rig;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!getenv("LOCALAPPDATA")||!fopen("wear.qa","rb"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Wear offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  game.mode=Game::PLAY;
  LC::restore(0,false);police.clear();speechBus::clear();
  optics.requested=false;
  constexpr int width=1920,height=1080;
  constexpr float dt=1.f/60;
  const vec3 up{0,1,0};
  auto target=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> shot(width*height*4);
  R.quality=Renderer::NATIVE;R.outputMode=0;R.headroom=1;
  int tick=0,frame=0,errors=0;
  auto check=[&](bool ok,const char* s){
    fprintf(stderr,"%s %s\n",ok?"PASS":"FAIL",s);fflush(stderr);if(!ok)++errors;
  };
  auto advance=[&](int count,int key=-1,int held=-1){
    for(int i=0;i<count;i++){
      game.in=Input();
      if(key>=0){
        game.in.hit[key]=i==0;
        game.in.down[key]=true;
      }
      if(held>=0)game.in.down[held]=true;
      if(!(tick++%16))plat::pump();
      game.advance(dt,true);
      gEnv.hour=22.37f;gEnv.wet=.953f;gEnv.rain=.095f;gEnv.fog=.073f;
    }
  };
  auto place=[&](vec3 p,float yaw){
    W.stream(p,{},true);player.toFoot(p,yaw);player.ground=true;player.fadeT=0;player.sinceMode=1;
    hero.hp=1;hero.armor=0;hero.heat=0;hero.weapon=WP_FISTS;player.equipStreet();
    mcam.init=false;mcam.pitch=.052f;mcam.yaw=cam.yaw=hero.yaw=yaw;
    hero.look=yawDir(yaw);
    advance(52);
    check(hero.mode==PM_FOOT && !LC::scene && !LC::opening && !panel.open,"normal on-foot play");
  };
  // Match the native street render. Photo mode hides the HUD and its guides.
  // Omit ambient extras from this one render snapshot, never the simulation.
  auto capture=[&](const char* title,vec3 at,float angle,float distance,float elevation,float fov,float pan=0.f){
    auto &s=game.shown;
    View v{};
    v.shot=9120+frame++;
    v.at=at+yawDir(s.heading+angle+PI*.5f)*pan;
    v.eye=v.at+yawDir(s.heading+angle)*distance+up*elevation;
    v.focus=len(v.eye-v.at);v.fov=fov;v.clearLens=false;
    if(v.focus<.35f||len(s.sk.j[J_HEAD]-v.eye)<.43f||s.mode!=PM_FOOT||(s.flags&SNF_HIDE))std::_Exit(83);
    int veh=s.veh;
    s.veh=0;game.photo.on=true;game.photo.guides=false;
    for(auto &extra:s.npc)extra.id=-1;
    for(auto &extra:s.far)extra.link=-1;
    for(int i=0;i<9;i++)game.draw(v,dt,target.fb,width,height,1);
    game.photo.on=false;s.veh=veh;
    glBindFramebuffer(GL_FRAMEBUFFER,target.fb);
    glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());
    if(glGetError()!=GL_NO_ERROR)std::_Exit(89);
    std::string file=std::string(title)+".rgba";
    FILE* fp=fopen(file.c_str(),"wb");
    if(!fp||fwrite(shot.data(),1,shot.size(),fp)!=shot.size())std::_Exit(85);
    fclose(fp);
    fprintf(stderr,"SHOT %-20s installed=%02x enabled=%02x board=%d stow=%.2f item=%d speed=%.2f\n",
       title,rig.owned,rig.enabled,!!(s.flags&SNF_BOARD),player.stow,s.item&15,len(s.vel));
    fflush(stderr);plat::pump();
  };

  // Purchase through the real clinic. Skip each film after the transaction.
  // The expense and persisted record are checked independently.
  reset({});
  hero.cash=2500;
  place(ChromeArt::point(0),-PI*.5f);
  advance(1,K_ACT);
  check(panel.open&&panel.site==0,"clinic opened");
  if(!panel.open)std::_Exit(86);
  for(int k=1;k<PARTS;k++){
    if(k>1)advance(1,K_DOWN);
    long before=hero.cash;
    advance(1,K_OK);advance(1,K_OK);advance(1,K_OK);
    check(panel.open&&!panel.operating()&&rig.active(Part(k))&&hero.cash==before-stock[k].price,stock[k].name);
  }
  advance(1,K_PAUSE);
  auto data=saves.take();data.secs=180;
  SaveData loaded;
  bool parsed=Saves::parse(Saves::text(data),loaded);
  constexpr int all=(1<<PARTS)-1;
  check(parsed&&loaded.hardware.owned==all&&loaded.hardware.enabled==all,"save round trip");
  if(!parsed)std::_Exit(87);
  reset(loaded.hardware);
  check(rig.owned==all&&rig.enabled==all,"implants restored");

  auto &s=game.shown;const vec3 *j=s.sk.j;
  auto mid=[&](int a,int b){return (j[a]+j[b])*.5f;};
  auto chest=[&](){return j[J_CHEST]+up*.012f;};
  auto full=[&](){return s.pos+up*.912f;};
  // Optional camera pass, entirely in the live street renderer after loading
  // the clinic save. The camera tracks the actor root during the strikes, never
  // the knees or head, to keep the horizon level through the motion.
  if(getenv("WEAR_REEL")){
    if(_setmode(_fileno(stdout),_O_BINARY)<0)std::_Exit(83);
    FILE* movie=stdout;
    FILE* mix=fopen("wear.f32","wb");
    if(!movie||!mix)std::_Exit(88);
    auto pose=[&](int sequence,int index,float angle,vec3 aim,float radius,float heightOffset,float fov){
      game.mix();
      float l[735],r[735],stereo[1470];
      snd.Mixer::render(l,r,735);
      for(int i=0;i<735;++i){stereo[2*i]=l[i];stereo[2*i+1]=r[i];}
      if(fwrite(stereo,sizeof(float),1470,mix)!=1470)std::_Exit(91);
      View v{};
      v.shot=9190+sequence;v.at=aim;
      v.eye=aim+yawDir(angle)*radius+up*heightOffset;
      v.fov=fov;v.focus=len(v.eye-v.at);
      int vehicles=s.veh;
      s.veh=0;game.photo.on=true;game.photo.guides=false;
      for(auto &extra:s.npc)extra.id=-1;
      for(auto &extra:s.far)extra.link=-1;
      for(int j=0;j<(index?1:7);++j)game.draw(v,dt,target.fb,width,height,1);
      game.photo.on=false;s.veh=vehicles;
      glBindFramebuffer(GL_FRAMEBUFFER,target.fb);
      glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,shot.data());
      if(glGetError()!=GL_NO_ERROR||fwrite(shot.data(),1,shot.size(),movie)!=shot.size())std::_Exit(89);
      ++frame;
    };
    // One uninterrupted shot in Lantern Row. Wait, double slash, settle.
    const float yaw=1.63f;
    place({729,CURB,-204},yaw);
    snd.tail.store(snd.head.load());
    for(int i=0;i<600;++i){
      if(i%20==0)for(auto &n:life.npc)if(n.on&&len2(n.p-hero.p)<7*7)n.p.x-=8;
      advance(1,(i==240||i==257)?K_FIRE:-1);
      float a=i/599.f, pull=smooth(.03f,.38f,a)*smooth(.96f,.63f,a);
      float arc=smooth(0,1,a);
      vec3 center=s.pos+up*(1.215f-.289f*pull)+yawDir(yaw)*(.024f+.153f*pull);
      pose(0,i,yaw+.175f+.89f*arc,center,1.962f+1.195f*pull,.028f-.157f*pull,.713f);
      if(i==239)check(!rig.sleeve,"Folded before input");
      if(i==249)check(rig.sleeve==1,"First cut");
      if(i==275)check(rig.sleeve==1 && player.combo==2,"Second cut");
      if(i==340)check(!rig.sleeve&&!rig.armed,"Back at rest");
    }
    fflush(movie);fclose(mix);
    check(frame==600&&s.mode==PM_FOOT&&player.act==Player::A_MOVE,"1080p60 gameplay tracking pass");
    fprintf(stderr,"WEAR REEL %d frames %d failures\n",frame,errors);fflush(stderr);
    std::_Exit(errors>0?1:0);
  }
  place(ChromeArt::sites[0].base+vec3{.99f,0,4.14f},.23f);
  check((s.flags&SNF_BOARD)&&player.stow>.96f,"board rests on back with hands free");
  capture("01-Front",chest(),.183f,1.66f,.049f,.718f);
  capture("02-Right",chest(),PI*.5f,1.86f,.025f,.681f);
  capture("03-Back",chest(),PI-.23f,1.62f,.074f,.741f);
  capture("04-Full",full(),.538f,3.04f,-.132f,.692f);
  capture("05-Temple",j[J_HEAD],1.109f,.596f,.038f,.564f);
  capture("06-Chest",j[J_CHEST]-up*.087f,.267f,.957f,.034f,.695f);
  capture("07-Arm",mid(J_HAR,J_ELR),1.275f,1.029f,.038f,.685f);
  capture("08-Calf",mid(J_KNR,J_ANR),1.203f,1.055f,.014f,.684f);
  capture("09-Spine",chest()-up*.087f,PI-.66f,1.082f,.094f,.738f);
  // The non-aimed pistol frees the left hand to carry the skateboard.
  // This is the back module check with nothing hiding the centreline.
  hero.weapon=WP_PISTOL;
  advance(86);
  check((s.flags&SNF_BOARD)&&player.stow<.07f,"board carried at side");
  // The stance has finished retracting the blades before this snapshot.
  // Record physical hardware with and without power using one identical pose.
  check(rig.sleeve<=.001f,"forearms fully retracted for comparison");
  rig.enabled=1;
  capture("10-Offline",chest(),.183f,1.66f,.049f,.718f);
  rig.owned=1;
  capture("11-Starter",chest(),.183f,1.66f,.049f,.718f);
  reset(loaded.hardware);
  capture("12-Online",chest(),.183f,1.66f,.049f,.718f);

  capture("13-BackClear",chest()-up*.032f,PI+.115f,1.58f,.058f,.734f);
  capture("14-Sink",chest()-up*.05f,PI-.405f,1.012f,.167f,.639f);
  advance(32,K_AIM);
  check((s.item&15)==WP_PISTOL&&player.aimW>.6f&&player.stow>.90f,"aiming and board restowed");
  capture("15-Aim",chest()+yawDir(s.heading)*.23f,1.12f,1.784f,.063f,.648f);
  capture("16-Sight",chest()+yawDir(s.heading)*.29f,-.668f,1.904f,.082f,.608f);
  capture("17-Braced",chest(),PI-.6f,1.65f,.111f,.695f);

  place({729,CURB,-204},1.63f);
  capture("18-Lantern",full(),.282f,2.964f,-.133f,.715f);
  capture("19-Neon",chest(),.391f,1.592f,.028f,.777f);
  capture("20-Portrait",j[J_HEAD]-up*.102f,.827f,.934f,.003f,.672f);
  // Trigger a real razor action with no hit query against bystanders.
  player.clip=&CL_JAB;player.clipHit=.16f;player.go(Player::A_HIT,.48f,.058f);
  player.struck=true;advance(10);
  capture("21-Razor",chest()+yawDir(s.heading)*.315f,1.071f,1.853f,.034f,.647f);
  advance(35);
  place({729,CURB,-204},.056f);
  advance(23,K_UP);
  check(len(flat(s.vel))>1 && !rig.sleeve,"walk with blades folded");
  capture("22-Stride",full(),1.196f,2.954f,-.092f,.738f);
  advance(14,K_UP,K_MANUAL);
  check(!rig.armed && !rig.sleeve,"run with blades folded");
  capture("23-Run",full(),.733f,2.973f,-.168f,.722f);
  capture("24-Tendon",mid(J_KNR,J_ANR),1.5f,1.19f,.104f,.794f);
  // Directional close-ups away from the clinic, without the technician
  // or a pickup marker on the reverse angle.
  place({729,CURB,-204},1.63f);
  capture("25-LanternFront",chest(),.047f,1.661f,.092f,.75f);
  capture("26-LanternRight",chest(),1.42f,1.895f,.026f,.732f);
  capture("27-LanternBack",chest(),PI-.36f,1.717f,.115f,.77f);
  // Exercise an entire idle beat across the old nine-second fidget trigger.
  auto calm=[&](){return !rig.armed && !rig.sleeve && !rig.bladeHold;};
  auto freeSpace=[&](){
    for(auto &n:life.npc)if(n.on&&len2(n.p-hero.p)<7*7)n.p.x-=8;
  };
  auto start=player.loc;
  float feet=0,weight=0,look=0,lift=0,hand=-1;
  bool tucked=true;
  int clicks=0;
  for(int i=0;i<1080;i++){
    if(i%20==0)freeSpace();
    long notes=snd.notes;
    advance(1);
    for(long n=notes;n<snd.notes;n++){
      int cue=snd.note[n%Audio::NOTES].sfx;
      if(cue==SX_EDGE_OUT||cue==SX_EDGE_IN)++clicks;
    }
    tucked=tucked&&calm()&&player.act==Player::A_MOVE&&player.idleClip<0;
    auto joint=player.loc.j;
    for(int k:{J_ANL,J_ANR,J_TOEL,J_TOER})feet=std::max(feet,len(joint[k]-start.j[k]));
    weight=std::max(weight,fabsf(joint[J_PELVIS].z-start.j[J_PELVIS].z));
    lift=std::max(lift,fabsf(joint[J_CHEST].y-start.j[J_CHEST].y));
    look=std::max(look,fabsf(joint[J_LOOK].z-joint[J_HEAD].z));
    hand=std::max(hand,std::max(joint[J_HAL].y-joint[J_SHL].y,joint[J_HAR].y-joint[J_SHR].y));
  }
  fprintf(stderr,"18s idle / peak displacement (m): feet %.5f, pelvis %.4f, chest %.4f, gaze %.4f, wrist relative to shoulder %.4f, motor cues %d\n",feet,weight,lift,look,hand,clicks);
  check(tucked && !clicks && hand<-.45f,"Idle hands down, silent and sheathed");
  check(feet<.003f && weight>.025f && lift>.005f && look>.055f,"Planted soles, weight transfer, breathing and glances");
  freeSpace();
  advance(1,K_FIRE);advance(7);
  check(rig.sleeve==1 && player.act==Player::A_HIT && !player.struck,"Single input from long idle, full extension before contact");
  advance(59);
  check(calm() && player.act==Player::A_MOVE,"Automatic retraction after single slash");
  advance(27,K_AIM);
  check(rig.armed && rig.sleeve==1,"Hold aim to draw");
  advance(24);
  check(calm(),"Release aim to fold");
  advance(1,K_HEEL);advance(7);
  check(calm() && player.clip==&CL_KICK,"Kicking never draws the blades");
  advance(55);
  advance(21,K_AIM);hero.weapon=WP_PISTOL;advance(2);
  check(calm(),"Switching away from fists retracts");
  hero.weapon=WP_FISTS;advance(24);
  check(calm(),"Re-selecting fists remains quiet");
  advance(24,K_AIM);rig.crash=2;advance(2,K_AIM);
  check(!blades() && calm(),"Overload clears the draw");
  rig.crash=0;advance(32);
  check(blades() && calm(),"Power restored without drawing");
  fprintf(stderr,"WEAR %d shots %d failures\n",frame,errors);fflush(stderr);
  std::_Exit(errors>0?1:0);
}
