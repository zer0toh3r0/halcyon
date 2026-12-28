// Visits are a local scene. The outside world and the car pool stay in
// place until the player returns via the shutter or starts a prepared race.
namespace Bay {
static int room=-1,speaker=-1,handover=-1;
static bool preview=false,first=true,help=true;
static UL::Car previewCar;
static float spin=0,clock=0,phase=0,yaw=0,pitch=0,delay=0;
static constexpr vec3 lift{0,.052f,0};
static vec3 pos{},vel{};
static void action(int site,int what,int index);
#include "underline/GarageArt.inc"

// The night shift dresses existing agents in the regular traffic pool. No
// road slots are inserted, no lane or driver dynamics change. Never source
// a rare edition, a title prize or a player's staked vehicle for this.
static const UL::Car& roadBuild(int n){
  static const auto list=[]{
    std::array<UL::Car,10> a{};
    for(int i=0;i<10;i++)a[i]=UL::signature(5+i);
    return a;
  }();
  return list[n];
}
static void nightShift(int kind,unsigned gen,vec3 p,bool parked,vec3 &paint,Tune &tune){
  if(!UL::data.joined||tune.accent||kind<0||kind>=VK_N)return;
  bool bike=bikeFamily(kind)==VK_SPORTBIKE||bikeFamily(kind)==VK_CHOPPER||bikeFamily(kind)==VK_SCOOTER;
  if(!bike&&(VEH[kind].cls!=VC_CAR||VEH[kind].half.x>2.65f||kind==VK_VANTA||kind==VK_POLICE||kind==VK_CAB||kind==VK_VAN))return;
  int ward=districtAt(p);
  unsigned hash=gen*2654435761u;
  // Dense at the three doors and along paired Rookery bike departures,
  // infrequent in the core. The established Ore Road collection participates.
  const bool pit=len2(p-door(0))<117.f*117,lantern=len2(p-door(5))<73.f*73;
  const bool spire=len2(p-door(6))<94.f*94;
  const bool ore=parked&&fabsf(p.z-(stZ(39)-stHW(39)+1.28f))<.32f&&p.x>=-40.1f&&p.x<=-11.9f;
  bool pair=parked?(lantern||pit||ore):(pit&&hash%10<6)||(bike&&ward==DS_ROOKERY&&hash%5<2);
  if(!pair&&((!spire&&ward!=DS_SPIRE_CORE&&ward!=DS_LANTERN_ROW)||hash%100>=(spire?16u:4u)))return;
  int n=int((hash>>16)%10);
  for(int j=0;j<10;j++)if(kind==roadBuild(j).kind){n=j;break;}
  if(bike)n=9-n%3;
  const auto &c=roadBuild(n);tune=c.tune;
  tune.motor=tune.boost=tune.gears=tune.tyres=tune.brakes=0; // cosmetic shift
  tune.level=1;tune.accent^=0x010101u;
  if(bike)tune.wing=tune.wide=tune.kit=0;
  paint=rgb(c.col);
}
static bool streetRacer(const VehS &o,Look &l){
  if(o.driver!=DR_CIVIL||!o.tune.accent)return false;
  for(int i=0;i<10;i++)if(o.tune.accent==(roadBuild(i).tune.accent^0x010101u)){
    l=look(i+5);return true;
  }
  return false;
}

static bool access(int i){
  if(i<0||i>=count)return false;
  return i>=5?UL::data.joined&&UL::data.chapter>=3:i!=0||UL::data.joined;
}
static vec3 carAt(int id){
  if(id>=0&&id<5)return Floor::row(id);
  if(id>=5&&id<15)return Floor::edge((id-5)%8);
  return lift;
}
static vec3 who(int id){
  if(id==SPIN)return {7.21f,0,1.34f};
  if(id==TORQUE||id==CUT)return {-7.18f,0,1.46f};
  if(id>=0&&id<5)return carAt(id)+vec3{-2.082f,0,2.58f};
  return carAt(id)+vec3{id%2?1.72f:-1.72f,0,1.67f};
}
static float heading(int id){
  if(id==TORQUE||id==CUT)return .96f;
  if(id==SPIN)return 2.23f;
  if(id<5)return 1.16f+.126f*id;
  return id%2?.28f:PI-.28f;
}
static const char* name(int id){return id==CUT?"Cut":UL::racerName(id);}
static bool display(int slot,int &kind,unsigned &col,Tune &tune,int &index){
  for(int j=0;j<int(UL::data.fleet.size());j++){
    const auto &c=UL::data.fleet[j];
    if(c.display!=slot)continue;
    kind=c.kind;col=c.col;tune=c.tune;index=j;return true;
  }
  return false;
}
static UL::Car racer(int id){return id==handover?UL::signature(id):UL::rival(id);}

struct Machine {
  UL::Car spec;vec3 p;float angle;
  int action,index;
  vec3 local(vec3 pt)const{
    vec3 n=yawDir(angle);
    return {dot(n,pt-p),pt.y-p.y,dot(cross(n,vec3{0,1,0}),pt-p)};
  }
  float distance(vec3 pt)const{
    const auto &body=VEH[spec.kind];
    vec3 q=local(pt);float a=std::max(0.f,fabsf(q.x)-body.half.x-.105f);
    float b=std::max(0.f,fabsf(q.z)-body.half.z-(spec.tune.wide?.171f:.091f));
    return sqrtf(a*a+b*b);
  }
  bool blocks(vec3 pt)const{
    const auto &body=VEH[spec.kind];
    return pt.y<body.half.y+body.cy+.28f&&distance(pt)<.325f;
  }
};
struct Guest {int id;vec3 p;float facing;Look style;int pose;};
struct Desk {vec3 p;int what;float w,d;const char *name;};
static std::vector<Machine> machines;
static std::vector<Guest> guests;
static std::vector<Desk> desks;
static int rotation=0,session=0;
static void lineup(){
  machines.clear();
  auto stand=[&](UL::Car c,vec3 p,float angle,int act,int idx){
    if(c.kind>=0&&c.kind<VK_N)machines.push_back({c,p,angle,act,idx});
  };
  int featured=UL::data.find(UL::data.active);
  bool feature=featured>=0&&(room>=5||room==0)&&VEH[UL::data.fleet[featured].kind].half.x<3.96f;
  if(feature&&!preview)stand(UL::data.fleet[featured],lift,PI*.24f,5,featured);
  if(room==0){
    for(int i=0;i<5;i++)stand(racer(i),carAt(i),PI*.5f+.056f*(i-2),4,i);
  }
  if(room==0||room==1)for(int j=0;j<4;j++){
    UL::Car c;int i;
    if(display(j+(room==0?4:0),c.kind,c.col,c.tune,i)&&(!feature||i!=featured))stand(c,Floor::vault(j),-PI*.5f,5,i);
  }
  if(room==0||room>=5){
    for(int j=0;j<8;j++){
      int i=5+(j+rotation)%10;
      stand(racer(i),Floor::edge(j),j%2?PI-.093f:.093f,4,i);
    }
    if(room>=5)for(int j=0;j<2;j++){
      int i=5+(j+rotation+8)%10;
      stand(racer(i),Floor::row(1+j*2),PI*.5f+.083f*(j?1:-1),4,i);
    }
  }
  if(room==2){
    constexpr int models[]={VK_SPORT,VK_S2000,VK_SONORA,VK_SPLICE,VK_NSX,VK_SEDAN,VK_KEI,VK_SUV,VK_SPORTBIKE};
    constexpr unsigned enamel[]={0x406d87,0x842817,0xe9e5d7,0x6a2840,0x252229,0x405e4e,0xd48426,0x794134,0x24528a};
    for(int j=0;j<9;j++){
      int k=models[j];stand({k,enamel[j]},j<5?Floor::row(j):Floor::vault(j-5),j<5?PI*.5f:-PI*.5f,2,k);
    }
  }
  if(room==1){
    // A player's first four are in the home vault; the display wall
    // doubles as storage overflow for the next four until The Pit opens.
    for(int j=0;j<4;j++){
      int i;UL::Car c;
      if(display(j+4,c.kind,c.col,c.tune,i))stand(c,Floor::row(j<2?j:j+1),PI*.5f,5,i);
    }
  }
  if(room==3||room==4){
    constexpr int scrap[]={VK_TRUCK,VK_DRAY,VK_MICA,VK_KEI};
    for(int i=0;i<4;i++){
      int k=scrap[(i+room)%4];
      stand({k,i%2?0x684937u:0x565654u},Floor::row(i<2?i:i+1),PI*.5f+.085f*(i-2),3,-1);
    }
  }
  if(preview)stand(previewCar,lift,spin,-1,-1);
}
static bool boundary(vec3 p,float radius,bool social=true){
  if(fabsf(p.x)>24.33f-radius||fabsf(p.z)>18.44f-radius||p.y>6.96f)return false;
  for(auto &c:machines)if(c.blocks(p))return false;
  if(social)for(auto &g:guests)if(len2(flat(g.p-p))<.496f*.496f&&p.y<1.94f)return false;
  for(auto &d:desks){
    vec3 q=p-d.p;
    if(fabsf(q.x)<d.w+radius&&fabsf(q.z)<d.d+radius&&p.y<2.21f)return false;
  }
  if((room==1||room==3||room==4)&&fabsf(p.x)>18.5f)return false;
  if(fabsf(p.x)>15.8f&&p.z<-15.1f)return false;
  if(fabsf(p.x)<1.9f&&p.z>18.21f)return false;
  return true;
}
static void populate(){
  UL::sync();desks.clear();guests.clear();
  const bool pit=room==0,meet=room>=5,dealer=room==2,home=room==1;
  bool salvage=room==3||room==4;
  // A session/night rotation changes the meet floor without moving a car
  // as the player is walking up to it. The two venues use different shifts.
  rotation=(int(gEnv.hour*2)+room*3+(++session)*2)%10;
  desks.push_back({{-9.2f,0,0},salvage?3:dealer?2:meet?0:6,dealer?1.9f:2.86f,.62f,
                   salvage?"Sell a car":dealer?"Browse test drives":meet?"Meet challenges":"Torque's workshop"});
  desks.push_back({{9.2f,0,0},salvage?3:dealer?2:home?1:0,pit||meet?2.86f:1.9f,.62f,
                   salvage?"Salvage counter":dealer?"Crown Motor House":home?"Your collection":"Race board"});
  if(pit)desks.push_back({{-19.33f,0,14.4f},pit?2:1,2.86f,.62f,pit?"Budget lot":"Storage"});
  if(pit)desks.push_back({{19.33f,0,14.4f},1,2.06f,.62f,"Your collection"});
  lineup();
  auto add=[&](int id,vec3 p,float a,int pose=0){
    guests.push_back({id,p,a,look(id),pose});
  };
  for(auto &car:machines)if(car.action==4){
    int i=car.index;
    if(i<5)add(i,who(i),heading(i));
    else{
      vec3 p=car.p+yawDir(car.angle)*1.62f+vec3{0,0,1.74f};
      if(fabsf(car.p.x)<10)p=car.p+vec3{-2.05f,0,2.38f};
      add(i,p,atan2f(-p.z,-p.x));
    }
  }
  if(pit||home)add(TORQUE,who(TORQUE),heading(TORQUE));
  if(pit||meet)add(SPIN,who(SPIN),heading(SPIN));
  if(salvage)add(CUT,who(CUT),heading(CUT));
  Rng r(37813+room*1594);
  auto local=[&](vec3 p,float yaw_,int style=0){
    if(!boundary(p,.46f))return;
    Look l=citizenLook(r);l.hold=l.bag=0;l.ndCrew=-1;
    l.style=uint8_t(r.i(3));l.streetRole=(pit||meet)?(r.i(2)?7:15):salvage?14:3;
    l.trim=rgb(r.i(2)?hang.colour:hang.secondary);
    guests.push_back({-1,p,yaw_,l,style});
  };
  if(dealer||salvage)local({9.2f,0,-1.29f},PI*.5f,2);
  if(pit||meet){
    local({-9.2f,0,-1.24f},PI*.5f,2);
    local({9.2f,0,-1.24f},PI*.5f,2);
    for(float side:{-1.f,1.f})for(float z:{-5.3f,3.8f,9.44f}){
      vec3 p{15.04f*side,0,z};
      for(int i=0;i<3;i++){
        float a=TAU*i/3+.4f;
        local(p+yawDir(a)*.89f,a+PI,(i==0&&z>0)?1:0);
      }
    }
  }
}
struct Choice {int what=-1,index=-1;float meters=1.e6f;vec3 p{};std::string headline,detail;};
static Choice nearest(){
  Choice best;
  auto option=[&](vec3 p,int what,int index,const std::string &name,const std::string &detail,float d){
    if(d<best.meters)best={what,index,d,p,name,detail};
  };
  for(auto &d:desks){
    auto q=pos-d.p;
    float dx=std::max(0.f,fabsf(q.x)-d.w+.36f),dz=std::max(0.f,fabsf(q.z)-d.d);
    option(d.p,d.what,-1,d.name,"Use terminal",sqrtf(dx*dx+dz*dz));
  }
  for(auto &m:machines){
    if(m.action<0)continue;
    std::string s=m.action==4?name(m.index):m.action==5?"Your garage":m.action==2?"Crown":"Salvage";
    option(m.p,m.action,m.index,s+"    /    "+VEH[m.spec.kind].name,
       m.action==4?"Inspect build and challenge":m.action==5?"Inspect and manage":m.action==2?"View price and test drive":"Use counter",m.distance(pos));
  }
  for(auto &g:guests){
    if(g.id<0)continue;
    int a=g.id==SPIN?0:g.id==TORQUE?6:g.id==CUT?3:4;
    option(g.p,a,a==4?g.id:-1,name(g.id),a==0?"View the board":a==6?"Open workshop":a==3?"Sell a car":"Inspect build and challenge",len(flat(g.p-pos))-.26f);
  }
  option({0,0,18.46f},7,-1,"Street","Return outside",len(flat(vec3{0,0,18.46f}-pos)));
  return best;
}
static int find(){
  if(room>=0||hero.veh>=0||hero.mode!=PM_FOOT)return -1;
  for(int i=0;i<count;i++)if(access(i)&&len2(hero.p-door(i))<7.88f)return i;
  return -1;
}
static void enter(int i){
  if(i<0||i>=count)return;
  room=i;pos={0,0,15.92f};vel={};yaw=-PI*.5f;pitch=.083f;phase=clock=0;delay=.28f;
  help=first=true;preview=false;speaker=handover=-1;
  hang.buildFor(i);populate();HAL::optics.live=false;player.aiming=false;
  snd.play(SX_DOOR,.46f);
}
static void leave(){
  if(room<0)return;
  player.toFoot(Player::freeNear(door(room),.84f),PI*.5f);
  room=-1;guests.clear();desks.clear();machines.clear();preview=false;speaker=handover=-1;
  mcam.init=false;mcam.yaw=cam.yaw=hero.yaw;mcam.pitch=.083f;
  rapid.fade=.38f;rapid.banner.clear();snd.play(SX_DOOR,.39f);
}
static void tick(const Input &key,float turn,float tilt,float dt){
  clock+=dt;delay-=dt;
  yaw=wrapPi(yaw+turn);pitch=clampf(pitch+tilt,-1.13f,1.21f);
  if(key.hit[K_CAM]||key.hit[K_EYES])first=!first;
  if(key.hit[K_HELP])help=!help;
  if(key.hit[K_MUSIC])snd.button();
  if(delay<=0&&key.hit[K_ENTER]){leave();return;}
  if(delay<=0&&(key.hit[K_ACT]||key.hit[K_OK])){
    auto q=nearest();
    if(q.meters<2.34f){
      if(q.what==7){leave();return;}
      vel={};delay=.23f;action(room,q.what,q.index);return;
    }
  }
  vec3 f=yawDir(yaw),r=cross(f,vec3{0,1,0});
  vec3 move=f*key.axis(K_UP,K_DOWN)+r*key.axis(K_RIGHT,K_LEFT);
  vel=damp(vel,len2(move)>.001f?norm(move)*(std::min(1.f,len(move))*(key.down[K_MANUAL]?5.52f:3.27f)):vec3{},13,dt);
  vec3 old=pos;
  for(int n=0;n<3;n++){
    vec3 q=pos+vec3{vel.x*dt/3,0,0};if(boundary(q,.31f))pos=q;
    q=pos+vec3{0,0,vel.z*dt/3};if(boundary(q,.31f))pos=q;
  }
  phase=fmodf(phase+TAU*len(pos-old)/strideOf(len(vel)),TAU);
}
static View view(){
  View cam{};cam.fov=1.07f;cam.shot=4810+room*2+int(first);cam.clearLens=true;
  cam.eye=pos+vec3{0,1.64f+.018f*sinf(phase*2)*sat(len(vel)*.5f),0};
  vec3 forward=yawDir(yaw)*cosf(pitch)-vec3{0,sinf(pitch),0};
  cam.at=cam.eye+forward*15;
  if(!first){
    vec3 d=-forward+vec3{0,.23f,0},a=cam.eye;
    for(int i=1;i<=30;i++){
      vec3 p=a+d*(i*.105f);
      if(p.y<.56f||!boundary(p,.245f))break;
      cam.eye=p;
    }
  }
  cam.fade=smooth(0,.27f,clock);return cam;
}
// Keep soles fixed in world space while the shoulders, hips and gaze move.
// All targets are authored at unit stature, then scaled once after IK.
static Skel stance(const Guest &g,float t){
  const vec3 u{0,1,0},f=yawDir(g.facing),r=cross(f,u);
  const int type=g.id<0?int(npcKey(g.style)%5):g.id%5;
  const float seed=g.id*1.637f+g.p.x*.73f+g.p.z*.361f;
  bool talking=g.id>=0&&g.id==speaker,desk=g.id<0&&g.pose==2;
  float lead=sinf(seed)>0?1.f:-1.f;
  float breath=sinf(seed+1.57f*t),shift=sinf(seed+.72f*t+.28f*sinf(t*.26f));
  float scan=sinf(seed+.49f*t),beat=.5f+.5f*sinf(2.87f*t+seed);
  float load=.024f*lead+.017f*shift;
  BodyIn b=moveBody(g.p,g.facing,Move{},g.style,t+seed);
  b.girth=std::max(1.f,g.style.bulk);
  b.pelvis=g.p+u*(.939f+.0035f*breath-.003f*shift)+r*load;
  b.hipR=norm(r+f*(.081f*lead)-u*(load*.50f));
  b.spine=norm(u+f*(desk?.17f:.019f+.009f*breath)-r*(load*1.4f));
  b.shR=norm(r+u*(load+.012f*shift)-f*(.064f*lead+.047f*scan));
  b.look=norm(f+r*((talking?.087f:.21f)*scan+.047f*shift)+
    u*((desk?-.39f:-.049f)+.034f*breath+(talking?.044f*sinf(4.2f*t+seed):0)));
  for(int j:{0,1}){
    float side=j?1.f:-1.f;
    vec3 out=r*side;
    vec3 ankle=g.p+u*ANKLE+out*((g.style.fem?.101f:.123f)+.008f*type)-f*(side*lead*.064f);
    (j?b.anR:b.anL)=ankle;
    (j?b.toeR:b.toeL)=ankle+norm(f+out*(side==lead?.14f:.29f))*.15f;
    (j?b.kneeR:b.kneeL)=norm(f+out*.15f);
    vec3 shoulder=shoulderAt(b,j);
    vec3 hand=shoulder+out*(.08f+.09f*(b.girth-1))+f*(.058f+.015f*scan)-u*(.52f-.006f*breath);
    vec3 pole=-f*.82f+out*.45f-u*.4f;
    if(desk){
      hand=shoulder+f*(.378f+.02f*scan)-u*(.23f+.028f*beat)+out*.023f;
      pole=-u+out*.36f;
    }else if(type==4||g.id==TORQUE||g.id==CUT){
      // Low clasp, offset the wrists so gloves clear each other.
      hand=b.pelvis+u*(.04f+.019f*side+.009f*breath)+f*(.257f+.044f*(b.girth-1)) + out*.064f;
      pole=-u-f*.74f+out*.52f;
    }else if((type==0||type==2)&&side!=lead){
      hand=b.pelvis+u*(.038f+.006f*breath)+out*(.207f+.056f*(b.girth-1))+f*.123f;
      pole=-f*.84f+out*.72f-u*.38f;
    }
    if(!desk&&side==lead){
      float trigger=talking?.79f+.21f*beat:.73f*smooth(.63f,.99f,sinf(seed*.63f+t*.71f));
      vec3 gesture=shoulder+f*(.324f+.085f*beat)-u*(.234f-.136f*beat)+out*(.028f+.071f*shift);
      hand=lerpM(hand,gesture,trigger);
      pole=lerpM(pole,-u+out*.48f-f*.32f,trigger);
    }
    (j?b.haR:b.haL)=hand;
    (j?b.elbR:b.elbL)=norm(pole);
  }
  return sized(solveBody(b),g.p,g.style.scale);
}
static void draw(MB &b,const View &cam,const Snap &snap){
  (void)snap;
  hang.submit(b,clock);lineup();
  auto eye=cam.eye,ahead=norm(cam.at-eye);
  for(auto &m:machines){
    vec3 d=m.p-eye;auto &c=m.spec;const auto &shape=VEH[c.kind];
    if(dot(ahead,d)<-shape.half.x-1)continue;
    // A diffuse contact patch unifies tires and on-floor spill even on
    // hardware using the performance shadow pass.
    MB shade(b.out);shade.X=mAt(m.p,m.angle);
    shade.st=S(0x12161a,M_RUBBER,.85f);
    shade.ball({0,.013f,0},{.88f*shape.half.x,.004f,.83f*shape.half.z},20,5);
    UL::showcar(c.kind,c.col,c.tune,m.p,m.angle,cam,clock);
  }
  bool prior=gFacesNow;gFacesNow=true;
  for(auto &g:guests){
    vec3 d=g.p+vec3{0,1,0}-eye;
    float dist=len(d);
    if(dot(ahead,d)<.36f*dist-1.6f||dist<.47f||dist>37)continue;
    if(preview&&dist<3.6f)continue;
    Mood mood{};mood.lcClock=clock;
    if(g.id>=0&&speaker==g.id){
      mood.talk=.97f;mood.smile=g.id==WICK||g.id==SPIN?.33f:.062f;
      mood.brow=.24f+.11f*sinf(clock*2.7f);
      mood.lcJaw=sat(.35f+.29f*sinf(9.8f*clock)+.19f*sinf(14.7f*clock+1));
    }
    if(g.id>=0&&dist<5.f){
      float glow=.9f*(1.f-smooth(3,5,dist));
      vec3 f=yawDir(g.facing),p=g.p+vec3{0,1.996f,0}+f*1.35f;
      R.lights.push_back({p,rgb(0xffece0)*glow,2.7f,cross(f,vec3{0,.56f,0}),.34f});
    }
    auto pose=stance(g,clock);
    // The opposite rail is still within portrait range on the turntable.
    // Always retain a face, articulated hands, clothes and shoes indoors.
    const float detailRange=(g.id>=0?27.f:22.f)*(preview?1.18f:1.f);
    drawPerson(b,pose,g.style,dist<detailRange?0:1,mood);
  }
  gFacesNow=prior;
  if(!first&&!preview&&speaker<0&&len(eye-pos-vec3{0,1.62f,0})>.73f){
    Look outfit=player.look;outfit.lcClock=clock;outfit.lcMotion=sat(len(vel)*.15f);
    drawPerson(b,PublicVisit::pose(outfit,pos,yaw,3,2,clock,phase,len(vel)),outfit,0);
  }
}
static void sound(bool paused){
  Scene &o=snd.post.put();o=Scene();o.hum=.052f;o.inside=.65f;
  o.master=paused?.16f:.81f;o.crowd=room==0||room>=5?.41f:room==1?0.f:.1f;
  if(room==0||room>=5){o.boom=.41f;o.boomPan=clampf(-pos.x*.035f,-.41f,.41f);}
  if(speaker>=0){o.boom*=.12f;o.crowd*=.21f;}
  snd.post.send();
}
static void overlay(GLuint fb,int w,int h){
  if(room<0||preview||speaker>=0)return;
  ink.begin(fb,w,h);
  auto q=nearest();
  float x=ink.W*.5f,H=ink.H;
  auto paper=Ink::C(0xedf8ff),key=Ink::C(sites[room].colour),night=Ink::C(0x061021,.91f);
  if(help){
    ink.box(22,22,295,65,6,night);
    ink.box(22,22,5,65,2,key);
    ink.fit(FN_CAPS,20,40,44,paper,title(room),250);
    ink.fit(FN_CAPS,12,40,68,key,room==0?"THE UNDERLINE    /    MEET FLOOR":DS_NAME[districtAt(door(room))],253);
    ink.box(ink.W-177,22,155,42,6,night);
    float k=ink.key(ink.W-165,43,"F",13);
    ink.text(FN_CAPS,13,ink.W-155+k,43,paper,"OUTSIDE");
    ink.box(x-237,H-52,474,37,7,night);
    float j=x-220;
    auto bind=[&](const char *kbd,const char *label){
      j+=ink.key(j,H-34,kbd,12)+6;
      j+=ink.text(FN_CAPS,13,j,H-34,paper,label)+17;
    };
    bind("WASD","Move");bind("Y","View");bind("E","Use");bind("TAB","Hide");
  }
  if(help||q.meters<2.34f){
    ink.box(x-215,H-141,430,72,8,night);
    ink.box(x-215,H-141,4,72,2,key);
    float l=x-197;
    if(q.meters<2.34f)l+=ink.key(l,H-105,"E",17)+15;
    else{
      vec3 a=q.p-pos;float yaw_=atan2f(a.z,a.x)-yaw;
      vec2 f{sinf(yaw_),-cosf(yaw_)},r{-f.y,f.x},p{l+16,H-105};
      ink.disc(p.x,p.y,18,Ink::C(sites[room].colour,.1f),1,key);
      ink.poly({p+f*12,p-f*8+r*8,p-f*4,p-f*8-r*8},key);l+=54;
    }
    ink.fit(FN_CAPS,17,l,H-117,key,q.headline,340);
    ink.fit(FN_BODY,16,l,H-92,paper,q.meters<2.34f?q.detail:fmt("%.0f m   /   Approach to interact",q.meters),340);
  }
  ink.flush();
}
static void streetHint(GLuint fb,int w,int h){
  int i=find();if(i<0)return;
  ink.begin(fb,w,h);
  float x=ink.W*.5f,y=ink.H-119.f;
  ink.box(x-172,y-22,344,44,6,Ink::C(0x031128,.96f));
  float d=ink.key(x-156,y,"E",15);
  ink.fit(FN_CAPS,15,x-144+d,y,Ink::C(sites[i].colour),std::string("Enter   /   ")+title(i),248);
  ink.flush();
}
static void street(MB &b,const View &cam,float t){
  for(int i=0;i<count;i++){
    if(!access(i)||len2(cam.eye-door(i))>72*72)continue;
    auto p=wall(i);unsigned colour=sites[i].colour;
    MB m(b.out);m.X=mTrans(p);
    for(int j=0;j<3;j++){
      float z=1.07f+j*.52f;
      auto a=S(colour,M_GLOW,.31f,.23f+.29f*(.5f+.5f*cosf(t*3.f+j*1.52f)));
      m.st=a;
      for(float s:{-1.f,1.f})m.cyl({0,.028f,z},{.57f*s,.028f,z+.31f},.029f,.029f,8);
    }
    if(!i){
      m.st=S(0x12162a,M_STEEL,.32f);m.box({0,1.05f,.394f},{2.1f,.322f,.042f});
      lettering(m,"THE PIT",{0,1.05f,.451f},.362f,S(colour,M_GLOW,.29f,.42f));
    }
  }
}
} // Bay
