// Standalone QA. Build against the current modular .o set, pack the two
// banks, and run in a dedicated APPDATA directory via CheckCity.py.
// No event-loop activation, audio device, visible window or writes to saves.
#include "halcyon/Edition.inc"
#ifdef far
#undef far
#endif
namespace HAL {
static int driveFailures=0;
static void driveCheck(bool condition,const char *label){
  if(!condition){fprintf(stderr,"FAIL %s\n",label);++driveFailures;fflush(stderr);}
}
struct TrafficTest {
  static void distribution(){
    // Same live lane restrictions, night and sampler as Traffic::put. Sample
    // all drivable lanes, then restore RNG so visual tests keep the same seed.
    const Rng keep=traffic.r;
    int counts[DS_COUNT][VK_N]={},n[DS_COUNT]={},lanes[DS_COUNT]={};
    for(int id=0;id<(int)gMap.lane.size();++id){
      const Lane &l=gMap.lane[id];
      if(l.link||l.road<0||l.len<16||traffic.geo[id].shut)continue;
      int d=districtAt((l.p.front()+l.p.back())*.5f+vec3{0,5,0});
      ++lanes[d];
      for(int k=0;k<256;k++){
        int got=traffic.kindFor(id);
        driveCheck(got>=0&&got<VK_N,"vehicle index");
        ++counts[d][got];++n[d];
      }
    }
    traffic.r=keep;
    const int local[][11]={
      {VK_SEDAN,VK_LIMO,VK_SPORT,VK_CAB,VK_NSX,VK_S2000,-1},
      {VK_CAB,VK_SPORT,VK_VAN,VK_LIMO,VK_NSX,VK_S2000,VK_BUS,-1},
      {VK_CAB,VK_COMPACT,VK_SCOOTER,VK_BMX,VK_VAN,VK_CIVIC,VK_KEI,-1},
      {VK_MUSCLE,VK_SUV,VK_TRUCK,VK_VAN,VK_KEI,-1},
      {VK_COMPACT,VK_SUV,VK_BUS,VK_CIVIC,VK_VAN,-1},
      {VK_SEDAN,VK_VAN,VK_NSX,VK_SPORT,VK_S2000,VK_BMX,-1},
      {VK_COMPACT,VK_KEI,VK_BMX,VK_SCOOTER,VK_VAN,-1},
      {VK_TRUCK,VK_VAN,VK_SUV,VK_KEI,-1},
      {VK_VAN,VK_COMPACT,VK_SCOOTER,VK_KEI,-1},
      {VK_CAB,VK_BUS,VK_LIMO,VK_TRUCK,VK_VAN,VK_SUV,-1},
      {VK_VAN,VK_MUSCLE,VK_TRUCK,VK_KEI,VK_SUV,-1},
      {VK_VAN,VK_SUV,VK_KEI,-1},
      {VK_BROUGHAM,VK_SEDAN,VK_CAB,-1},
      {VK_KEI,VK_BMX,VK_SCOOTER,VK_VAN,VK_SPORTBIKE,VK_CHOPPER,-1}
    };
    static_assert(std::size(local)==DS_COUNT);
    for(int d=0;d<DS_COUNT;d++){
      if(!n[d]) { fprintf(stderr,"NO LANES %s\n",DS_NAME[d]);driveCheck(false,"zero driveable lanes");continue; }
      int sum=0;
      for(int k:local[d]){if(k<0)break;sum+=counts[d][k];}
      for(int k=VK_PEBBLE;k<VK_N;k++)if(StreetFleet::of(k).odds[d]>0)sum+=counts[d][k];
      int tw=0;for(int k=0;k<VK_N;k++)if(twoWheeler(k))tw+=counts[d][k];
      int civ=n[d]-counts[d][VK_POLICE];
      fprintf(stderr,"FLEET %-17s %3d lanes  %6d civilian samples | local %5.1f%% Marlow %5.1f%% Finch %5.1f%% two-wheelers %5.1f%%\n",
        DS_NAME[d],lanes[d],civ,100.*sum/civ,100.*counts[d][VK_BROUGHAM]/civ,100.*counts[d][VK_KEI]/civ,100.*tw/civ);
      driveCheck(sum*2>=civ,"local vehicle share");
      if(d==DS_OLD_TOWN)driveCheck(counts[d][VK_BROUGHAM]*2>civ,"Old Town signature");
      if(d==DS_ROOKERY)driveCheck(tw*2>civ&&counts[d][VK_KEI]>0,"Rookery signature");
    }
    fflush(stderr);
  }
};
static void mechanical(int k){
  // Read back garage serialization for every pre- and post-expansion kind.
  std::vector<std::pair<int,unsigned>> wanted,got;
  for(int i=0;i<VK_N;i++)wanted.push_back({i,0x18484a});
  SaveOut encoded;encoded.cars("rides",wanted);
  SaveIn decoded;decoded.key="rides";decoded.p=encoded.s.c_str()+5;decoded.cars("rides",got);
  driveCheck(got==wanted,"garage paint and disk ID roundtrip");
  CarArt::Out mesh;CarArt::make(k,mesh);
  driveCheck(!mesh.far.v.empty(),"far LOD");
  for(auto &lod:mesh.m){
    driveCheck(!lod.body.v.empty(),"body LOD");
    for(int p:{VP_DOOR_FL,VP_DOOR_FR,VP_LAMP_L,VP_LAMP_R,VP_TRUNK,VP_BUMP_F,VP_BUMP_R})
      driveCheck(!lod.part[p].v.empty(),"working panels");
  }
  for(int l=LT_HEAD_L;l<=LT_REV;l++)driveCheck(!mesh.m[0].lit[l].v.empty(),"light overlays");
  driveCheck(mesh.m[0].sweep.size()>0&&!mesh.m[0].pane[VP_GLASS_F].v.empty(),"glass and wipers");
  for(auto &layer:mesh.w[0])driveCheck(!layer.v.empty(),"wheel LOD");
  // A controlled impact against a parked saloon using the real contact and dent solver.
  Vehicle a{},b{};
  a.kind=k;b.kind=VK_SEDAN;a.id=0;b.id=1;a.on=b.on=true;
  a.q=b.q=qaxis({0,1,0},0);a.p={0,0,0};
  b.p={a.s().half.x+b.s().half.x-.158f,0,.01f};a.v={17.f,0,0};
  Shell A{},B{}; A.set(a);B.set(b);
  Contacts contact;contact.pair(A,B);resolve(contact.hit,DT);
  float crease=0;for(vec3 v:a.d)crease=std::max(crease,len(v));
  driveCheck(!contact.hit.empty()&&crease>.001f&&a.soft&&a.v.x<17&&b.v.x>0,"impact and crush");
  Motor engine;engine.reset(371);float peak=0;double sum=0;
  for(int j=0;j<100;j++){
    float buffer[441]={},r0=850+(MOTOR[k].red-900)*.01f*j;
    engine.run(MOTOR[k],buffer,441,r0,r0+50,.72f,.35f,.35f,1);
    for(float sample:buffer){peak=std::max(peak,fabsf(sample));sum+=sample*sample;}
  }
  driveCheck(peak>.0001f&&std::isfinite(sum)&&peak<1,"engine samples");
  fprintf(stderr,"BENCH %s | contacts %d  max crush %.4fm  velocity %.2f -> %.2f | engine peak %.4f rms %.5f\n",
    VEH[k].name,(int)contact.hit.size(),crease,17.,a.v.x,peak,sqrt(sum/44100.));
  fflush(stderr);
}
}
int main(){
  using namespace HAL;
  if(!getenv("HALCYON_NOIR_QA")||!getenv("APPDATA")||!fopen("views.txt","r"))return 84;
  if(!VO::init())return 91;
  quickFloats();plat::open("Halcyon offline",Window::onEvent);plat::labels(ink.label);
  saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
  fprintf(stderr,"READY\n");fflush(stderr);
  game.mode=Game::PLAY;
  const int width=1920,height=1080;
  auto dest=Renderer::makeTarget(width,height,GL_RGBA8,false);
  std::vector<unsigned char> photo(width*height*4);
  R.quality=1;R.outputMode=0;R.headroom=1;
  gEnv.hour=22.3f;hero.heat=0;
  TrafficTest::distribution();
  constexpr float dt=1.f/60;
  int i=0;
  auto step=[&](bool enter=false,bool gas=false,bool brake=false,bool turn=false){
    game.in=Input();
    game.in.hit[K_ENTER]=game.in.down[K_ENTER]=enter;
    game.in.down[K_UP]=gas;game.in.down[K_DOWN]=brake;game.in.down[K_RIGHT]=turn;
    if(!(i++%20))plat::pump();
    auto v=game.advance(dt,true);
    gEnv.hour=22.3f;gEnv.wet=.915f;gEnv.rain=.55f;gEnv.fog=.125f;
    game.mix();
    return v;
  };
  auto capture=[&](const char *name,int id,vec3 eye,vec3 target){
    for(int j=0;j<10;j++){
      View v{};v.eye=eye;v.at=target;v.shot=8190+id;v.fov=.726f;
      game.draw(v,dt,dest.fb,width,height,1);
    }
    char fn[160];snprintf(fn,sizeof(fn),"%s-%03d.rgba",name,id);
    glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,photo.data());
    FILE *f=fopen(fn,"wb");if(!f)std::_Exit(85);
    fwrite(photo.data(),1,photo.size(),f);fclose(f);
    driveCheck(glGetError()==GL_NO_ERROR,"vehicle view GL status");
  };
  for(int k:{VK_BROUGHAM,VK_KEI}){
    mechanical(k);
    bool heritage=k==VK_BROUGHAM;
    int ds=heritage?DS_OLD_TOWN:DS_ROOKERY;
    vec3 hub=districtArrival(ds);
    vec3 bay=heritage?vec3{-887,CURB,300.5f}:vec3{536,CURB,990.5f};
    if(hero.veh>=0){auto &old=cars.v[hero.veh];old.driver=DR_NONE;old.in=VehCtl();}
    LC::restore(0,false);police.clear();speechBus::clear();
    W.stream(hub,{},true);
    player.toFoot(hub,0);player.sinceMode=1;player.ground=true;player.fadeT=0;
    mcam.init=false;mcam.pitch=.035f;mcam.yaw=cam.yaw=hero.yaw=0;
    hero.look=yawDir(0);hero.heat=0;hero.hp=1;hero.armor=1;gDash.search=false;missions.restT=0;
    optics.requested=false;hero.weapon=WP_FISTS;player.equipStreet();
    for(int j=0;j<72;j++)step();
    int id=-1;
    for(auto &c:cars.v)if(c.on&&c.kind==k&&len(c.p-bay)<.8f&&c.mode==VM_PARKED)id=c.id;
    driveCheck(id>=0,"arrival vehicle present");
    if(id<0)continue;
    int active=0,local=0,moving=0;float speeds=0;
    for(auto &a:traffic.ag)if(a.on&&districtAt(a.p)==ds){
      active++; local+=a.kind==k;moving+=a.v>1;speeds+=a.v;
      driveCheck(std::isfinite(a.v)&&std::isfinite(a.p.x)&&std::isfinite(a.p.z),"traffic state");
    }
    fprintf(stderr,"ROAD %s | local traffic %d  signature %d  moving %d  avg speed %.2f m/s | parked %d\n",
      DS_NAME[ds],active,local,moving,speeds/std::max(1,active),id);
    driveCheck(active>0&&moving>0,"moving traffic");
    Vehicle &c=cars.v[id];
    driveCheck(!c.locked&&c.health>.98f&&districtAt(c.p)==ds,"usable parked car");
    auto gaze=c.p+vec3{0,heritage?.8f:1.021f,0};
    float scale=heritage?1.f:.888f;
    int watched=game.shown.veh;
    game.photo.on=true;game.photo.guides=false;game.shown.veh=id;
    capture(heritage?"MarlowFront":"FinchFront",k*4,c.p+vec3{3.73f,1.51f,3.98f}*scale,gaze);
    capture(heritage?"MarlowRear":"FinchRear",k*4+1,c.p+vec3{-3.89f,1.73f,3.8f}*scale,gaze);
    capture(heritage?"MarlowSide":"FinchSide",k*4+2,c.p+vec3{.53f,1.085f,-5.61f}*scale,gaze);
    game.shown.veh=watched;game.photo.on=false;
    float side=Player::roomAt(player.doorSpot(c,-1),id)?-1:1;
    vec3 approach=player.doorSpot(c,side);float angle=-side*PI*.5f;
    player.toFoot(approach,angle);player.sinceMode=1;player.ground=true;player.fadeT=0;
    hero.look=yawDir(angle);mcam.yaw=cam.yaw=hero.yaw=angle;
    for(int j=0;j<5;j++)step();
    driveCheck(player.canEnter()==id,"F target");
    step(true);
    int wait=0;float door=0;
    while(hero.veh!=id&&wait++<210){step();door=std::max(door,fabsf(c.door));}
    driveCheck(hero.veh==id&&c.stolen&&hero.mode==PM_CAR&&c.driver==DR_PLAYER&&c.mode==VM_SIM,"enter via input");
    if(hero.veh!=id)continue;
    for(int j=0;j<40;j++)step();
    game.photo.on=true;
    capture(heritage?"MarlowLit":"FinchLit",k*4+3,c.p+vec3{4.11f,1.36f,-3.8f}*scale,gaze);
    game.photo.on=false;
    bool all=false;int lights=0;float maxSteer=0,velocity=0,wipe=0;
    for(int j=0;j<73;j++){
      step(false,true,false,j<16);
      maxSteer=std::max(maxSteer,fabsf(c.steer));velocity=std::max(velocity,len(c.v));
      all|=c.contact[0]&&c.contact[1]&&c.contact[2]&&c.contact[3];
      lights|=c.lights;wipe=std::max(wipe,fabsf(c.wipe));
    }
    float travel=len(flat(c.p-bay));
    for(int j=0;j<74&&len(c.v)>.58f;j++){step(false,false,true);lights|=c.lights;}
    fprintf(stderr,"DRIVE %s | entered in %d frames door %.2f | travel %.2fm peak %.2fm/s braked %.2fm/s steer %.3f tyre contact %d wipe %.3f lights %d health %.3f\n",
      VEH[k].name,wait,door,travel,velocity,len(c.v),maxSteer,int(all),wipe,lights,c.health);fflush(stderr);
    driveCheck(all&&travel>.68f&&velocity>1.5f&&maxSteer>.015f&&len(c.v)<velocity,"steer throttle and brake");
    driveCheck(wipe>.1f&&(lights&VL_HEAD)&&(lights&VL_BRAKE),"wet night lights and wipers");
    for(int j=0;j<35;j++)step();
    step(true);
    for(int j=0;j<150&&hero.mode!=PM_FOOT;j++)step();
    driveCheck(hero.mode==PM_FOOT&&hero.veh<0,"exit");
  }
  fprintf(stderr,"DRIVES %s  failures %d\n",driveFailures?"FAILED":"PASS",driveFailures);
  fflush(stderr);std::_Exit(driveFailures?77:0);
}

