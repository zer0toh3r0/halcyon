// Standalone QA. Build against the current modular .o set, pack the two
// banks, and run in a dedicated APPDATA directory via CheckFleet.py.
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
    bool routed[VK_N]={};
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
        if(got>=VK_PEBBLE){
          if(!routed[got]){
            Traffic::Agent probe{};
            probe.kind=got;probe.plan[0]=id;probe.s=l.len*.5f;
            traffic.extend(probe,0);traffic.stand(probe);
            auto first=probe.p;probe.s+=1;traffic.stand(probe);
            driveCheck(len(probe.p-first)>.7f && len(probe.p-first)<1.3f &&
              fabsf(len(probe.dir)-1)<.01f,"lane and wheelbase tracking");
            routed[got]=true;
          }
          auto &road=gMap.road[l.road];
          driveCheck(StreetFleet::of(got).odds[d]>0,"district rule");
          driveCheck(!StreetFleet::wide(got)||road.hw>=6.2f,"heavy vehicle on narrow road");
          driveCheck((got!=VK_SKIP && got!=VK_PISTON)||(l.spd<=16&&road.kind!=RK_BRIDGE),"bike on fast road");
        }
        ++counts[d][got];++n[d];
      }
    }
    traffic.r=keep;
    for(int k=VK_PEBBLE;k<VK_N;k++){
      int seen=0;for(auto &row:counts)seen+=row[k];
      fprintf(stderr,"DRAW %s %d\n",VEH[k].name,seen);
      driveCheck(seen>0 || traffic.fullEdition(k),"vehicle unreachable in traffic");
    }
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
  uint64_t all=(1ULL<<VK_N)-1,loaded=0;
  SaveOut codes;codes.kinds("wanted",all);
  SaveIn bits;bits.key="wanted";bits.p=codes.s.c_str()+6;bits.kinds("wanted",loaded);
  driveCheck(all==loaded,"collection mask");
  SaveIn legacy;legacy.key="rides";legacy.p=" 11 0x114488 14 0x224466 15 0x234567 20 0x115577 21 0x99aabb";
  legacy.cars("rides",got);
  driveCheck(got.size()==5 && got[0].first==VK_SPORTBIKE && got[1].first==VK_BMX && got[2].first==VK_CIVIC &&
    got[3].first==VK_BROUGHAM && got[4].first==VK_KEI,"legacy disk codes");
  if(roadCar(k)){
  CarArt::Out mesh;CarArt::make(k,mesh);
  driveCheck(!mesh.far.v.empty(),"far LOD");
  for(auto &lod:mesh.m){
    driveCheck(!lod.body.v.empty(),"body LOD");
    for(int p:{VP_LAMP_L,VP_LAMP_R,VP_BUMP_F,VP_BUMP_R})
      driveCheck(!lod.part[p].v.empty(),"working panels");
  }
  for(int l=LT_HEAD_L;l<=LT_REV;l++)driveCheck(!mesh.m[0].lit[l].v.empty(),"light overlays");
  driveCheck(mesh.m[0].sweep.size()>0&&!mesh.m[0].pane[VP_GLASS_F].v.empty(),"glass and wipers");
  for(auto &layer:mesh.w[0])driveCheck(!layer.v.empty(),"wheel LOD");
  }
  // A controlled impact against a parked saloon using the real contact and dent solver.
  Vehicle a{},b{};
  a.kind=k;b.kind=VK_SEDAN;a.id=0;b.id=1;a.on=b.on=true;
  a.q=b.q=qaxis({0,1,0},0);a.p={0,0,0};
  b.p={a.s().half.x+b.s().half.x-.158f,0,.01f};a.v={17.f,0,0};
  Shell A{},B{}; A.set(a);B.set(b);
  Contacts contact;contact.pair(A,B);resolve(contact.hit,DT);
  float crease=0;for(vec3 v:a.d)crease=std::max(crease,len(v));
  driveCheck(!contact.hit.empty()&&a.v.x<17&&b.v.x>0,"contact response");
  if(roadCar(k))driveCheck(crease>.001f&&a.soft,"crumple lattice");
  if(!pedalBike(k)){
    Ride r;r.in.key=1001+k;r.in.kind=k;r.in.gain=.4f;r.in.horn=true;
    float level=0;
    for(int j=0;j<20;j++){
      float block[256]={};r.run_(block,256,[](auto){});
      for(float v:block){driveCheck(std::isfinite(v),"finite horn");level=std::max(level,fabsf(v));}
    }
    driveCheck(level>.001f&&level<1,"audible horn");
  }
  Motor engine;engine.reset(371);float peak=0;double sum=0;
  for(int j=0;j<100;j++){
    float buffer[441]={},r0=850+(MOTOR[k].red-900)*.01f*j;
    engine.run(MOTOR[k],buffer,441,r0,r0+50,.72f,.35f,.35f,1);
    for(float sample:buffer){peak=std::max(peak,fabsf(sample));sum+=sample*sample;}
  }
  if(pedalBike(k))driveCheck(peak==0 && !MOTOR[k].cyl,"pedal power");
  else driveCheck(peak>.0001f&&std::isfinite(sum)&&peak<1,"engine samples");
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
  LC::restore(0,false);police.clear();speechBus::clear();
  auto hub=districtArrival(DS_OLD_TOWN);
  W.stream(hub,{},true);player.toFoot(hub,0);player.sinceMode=1;player.ground=true;player.fadeT=0;
  mcam.init=false;mcam.pitch=.035f;mcam.yaw=cam.yaw=hero.yaw=0;
  hero.look=yawDir(0);hero.heat=0;hero.hp=1;hero.armor=1;gDash.search=false;missions.restT=0;
  optics.requested=false;hero.weapon=WP_FISTS;player.equipStreet();
  for(int j=0;j<72;j++)step();
  int unique=0;
  for(auto &c:cars.v)if(c.on&&c.kind==VK_VANTA){
    driveCheck(!c.locked && c.mode==VM_PARKED && len(c.p-vec3{-895,CURB,300.5f})<.6f,"special bay");
    fprintf(stderr,"FIND %d %.1f %.1f %.1f health %.3f\n",c.id,c.p.x,c.p.y,c.p.z,c.health);
    unique++;
    for(float side:{-1.f,1.f})driveCheck(Player::roomAt(player.doorSpot(c,side),c.id),"Vanta door clearance");
    auto door=player.doorSpot(c,-1);
    player.toFoot(door,PI*.5f);player.sinceMode=1;player.ground=true;player.fadeT=0;
    driveCheck(player.canEnter()==c.id,"Vanta reachable");
  }
  driveCheck(unique==1&&cars.spawn(VK_VANTA,hub,0)<0,"one Vanta");
  for(auto &t:traffic.spot)if(len(flat(t.p-hub))<50){t.gone=gTime;t.car=-1;}
  for(int n=VK_PEBBLE;n<VK_N;++n)for(auto color:StreetFleet::of(n).paint)
    driveCheck(!restrictedPaint(n,rgb(color)),"paint filtered on load");
  int k;FILE *plan=fopen("views.txt","r");
  while(fscanf(plan,"%d",&k)==1){
    if(k<VK_PEBBLE||k>=VK_N)std::_Exit(55);
    mechanical(k);
    bool bike=twoWheeler(k);
    vec3 bay{-887,CURB,300.5f};
    if(hero.veh>=0){auto &old=cars.v[hero.veh];old.driver=DR_NONE;old.in=VehCtl();}
    player.toFoot(hub,0);hero.heat=0;player.ground=true;player.fadeT=0;player.sinceMode=1;
    for(auto &u:cars.v)if(u.on && u.mode!=VM_RAIL && (u.kind==VK_VANTA||len(flat(u.p-bay))<24))cars.remove(u.id);
    int id=cars.spawn(k,bay,0,VM_PARKED);
    if(id<0){driveCheck(false,"spawn");continue;}
    Vehicle &c=cars.v[id];
    c.locked=false;
    for(int j=0;j<6;j++)step();
    float side=coachBus(k)?1.f:-1.f;
    vec3 approach=player.doorSpot(c,side);float angle=-side*PI*.5f;
    player.toFoot(approach,angle);player.sinceMode=1;player.ground=true;player.fadeT=0;
    hero.look=yawDir(angle);mcam.yaw=cam.yaw=hero.yaw=angle;
    for(int j=0;j<5;j++)step();
    driveCheck(player.canEnter()==id,"F target");
    step(true);
    int wait=0;float door=0;
    while(hero.veh!=id&&wait++<210){step();door=std::max(door,fabsf(c.door));}
    driveCheck(hero.veh==id&&c.stolen&&hero.mode==(bike?PM_BIKE:PM_CAR)&&c.driver==DR_PLAYER&&c.mode==VM_SIM,"enter via input");
    if(hero.veh!=id)continue;
    for(int j=0;j<40;j++)step();
    bool all=false;int lights=0;float maxSteer=0,velocity=0,wipe=0;
    for(int j=0;j<73 && velocity<6.0f;j++){
      step(false,true,false,j<16);
      maxSteer=std::max(maxSteer,fabsf(c.steer));velocity=std::max(velocity,len(c.v));
      all|=c.contact[0]&&c.contact[2]&&(bike||(c.contact[1]&&c.contact[3]));
      lights|=c.lights;wipe=std::max(wipe,fabsf(c.wipe));
    }
    float travel=len(flat(c.p-bay));
    for(int j=0;j<144&&len(c.v)>.58f;j++){step(false,false,true);lights|=c.lights;}
    fprintf(stderr,"DRIVE %s | entered in %d frames door %.2f | travel %.2fm peak %.2fm/s braked %.2fm/s steer %.3f tyre contact %d wipe %.3f lights %d health %.3f\n",
      VEH[k].name,wait,door,travel,velocity,len(c.v),maxSteer,int(all),wipe,lights,c.health);fflush(stderr);
    driveCheck(all&&travel>.68f&&velocity>1.5f&&maxSteer>.015f&&len(c.v)<velocity,"steer throttle and brake");
    if(!bike){
      driveCheck((lights&VL_HEAD)&&(lights&VL_BRAKE),"night lights");
      if(!coachBus(k))driveCheck(wipe>.1f,"wet wiper drive");
    }
    driveCheck(len(c.v)<.75f,"stationary before dismount");
    // Run the existing home garage interaction on a stopped, driven vehicle.
    vec3 last=c.p,here=hero.p;float oldHeat=hero.heat;
    c.p=hero.p=HX_Garage.p;hero.heat=0;gKeys.act=true;
    missions.step(DT);
    driveCheck(!missions.owns.empty()&&missions.owns.back().first==k&&missions.garage==k,"home garage registration");
    SaveOut out;out.cars("rides",missions.owns);
    SaveIn in;in.key="rides";in.p=out.s.c_str()+5;
    std::vector<std::pair<int,unsigned>> restored;in.cars("rides",restored);
    driveCheck(restored==missions.owns,"recorded car and colour");
    fprintf(stderr,"GARAGE %d %s %06x\n",k,VEH[k].name,restored.back().second);
    gKeys.act=false;c.p=last;hero.p=here;hero.heat=oldHeat;
    for(int j=0;j<35;j++)step();
    step(true);
    for(int j=0;j<150&&hero.mode!=PM_FOOT;j++)step();
    driveCheck(hero.mode==PM_FOOT&&hero.veh<0,"exit");
  }
  // The actual save reader and the swap path, with a scratch APPDATA root.
  auto roundtrip=[&](int n){
    SaveData record{},copy{};
    for(int i=0;i<n;++i){record.rides.push_back({i,0x408880});record.list|=1ull<<i;}
    record.pick=n-1;
    auto text=Saves::text(record);
    FILE *f=fopen("roundtrip.txt","wb");if(!f)std::_Exit(74);
    fwrite(text.data(),1,text.size(),f);fclose(f);
    driveCheck(Saves::parse(Saves::readBounded("roundtrip.txt"),copy)&&copy.rides==record.rides &&
      copy.list==record.list && copy.pick==record.pick,"save file reload");
    fprintf(stderr,"FILE %d rides / selection %d\n",int(copy.rides.size()),copy.pick);
  };
  roundtrip(22);roundtrip(VK_N);
  driveCheck(missions.owns.size()==22,"all additions registered");
  auto home=HX_Garage.p; W.stream(home,{},true);player.toFoot(home+vec3{0,0,-4},0);
  player.ground=true;hero.heat=0;player.sinceMode=1;player.fadeT=0;
  for(int j=0;j<46;j++)step();
  for(size_t n=0;n<missions.owns.size();n++){
    missions.fetch(n);
    for(int j=0;j<12&&missions.gift.i<0;j++)step();
    int id=missions.gift.i;
    auto &want=missions.owns[n];
    driveCheck(id>=0&&cars.v[id].kind==want.first&&len(cars.v[id].col-rgb(want.second))<.001f,"garage delivery");
    fprintf(stderr,"RECALL %d %d\n",want.first,id);
  }
  fprintf(stderr,"DRIVES %s  failures %d\n",driveFailures?"FAILED":"PASS",driveFailures);
  fflush(stderr);std::_Exit(driveFailures?77:0);
}

