// A ship flies through a checked column of sky. The two outer sweeps
// include the fan pods. The centre sweeps protect both descent lines.
// Ground, air and personnel all use the same surveyed layer of the road.
static bool openDrop(vec3 centre,vec3 f){
  if(!tileReady(centre)||!halLand(centre.x,centre.z)||centre.y<waterY(centre.x,centre.z)+.4f)return false;
  const vec3 side{-f.z,0,f.x};
  for(float x:{0.f,-2.5f,2.5f,-5.f,5.f})for(float z:{0.f,-1.7f,1.7f,-3.3f,3.3f,-4.75f,4.75f}){
    vec3 p=centre+f*x+side*z;
    bool rope=x==0&&fabsf(z)<2;
    if(rope){
      Ground g=W.ground(p.x,p.z,p.y+.8f);
      if(fabsf(g.y-p.y)>.44f || g.surf!=SF_ASPHALT)return false;
    }
    p.y+=rope?.55f:11.2f;
    if(W.ray(p,{0,1,0},88,true)<88)return false;
    vec3 normal;
    if(W.collide(p,.9f,0,85,normal))return false;
  }
  return true;
}
bool Police::launch(bool glass){
  if(heli.on||level()<(glass?5:4)||(glass?eliteSent:tacticalSent))return false;
  // Respond on the street the target would reach in a few seconds. Off
  // road, search adjacent streets. Never use a bridge or covered platform.
  std::vector<int> lanes;
  vec3 forecast=last+slower(flat(hero.v)*5.f,83);
  gMap.around(forecast,95,lanes);
  struct Candidate {vec3 p,f;float score;};
  std::vector<Candidate> options;
  for(int id:lanes){
    const auto &l=gMap.lane[id];
    if(l.link||l.road<0||l.len<14||gMap.road[l.road].kind==RK_BRIDGE)continue;
    for(float a=7;a<l.len-6;a+=11){
      vec3 f,p=gMap.at(id,a,&f);
      if(fabsf(p.y-last.y)>5.f||len2(p-last)<18*18||len2(p-forecast)>78*78)continue;
      f=norm(flat(f));
      if(dot(f,last-p)<0)f=-f;
      if(hq>=0 && dot(f,p-HCPD::station(hq).bay)<0)f=-f;
      float score=fabsf(len(flat(p-forecast))-26.f)+.17f*len(p-last)+
        (cars.nearest(p,4.f)>=0?13.f:0.f)+std::max(0.f,8.f-gMap.road[l.road].hw);
      options.push_back({p,f,score});
    }
  }
  std::sort(options.begin(),options.end(),[](auto &a,auto &b){return a.score<b.score;});
  for(auto &q:options){
    if(!openDrop(q.p,q.f))continue;
    heli={};auto &c=heli;
    c.on=true;c.elite=glass;c.station=hq;c.dir=q.f;
    c.yaw=atan2f(q.f.z,q.f.x);c.q=qaxis({0,1,0},-c.yaw);
    c.via=q.p+vec3{0,14.4f,0};c.beam=c.aim=q.p;
    c.origin=q.p+vec3{0,82,0};c.p=c.origin;c.spin=1;
    // Extend the arrival along the street when the approach has clearance.
    // In a narrow canyon the ship descends vertically like a lift.
    for(float offset:{44.f,22.f}){
      vec3 path=c.via-(c.origin-q.f*offset);
      bool safe=true;
      for(float x:{-5.f,0.f,5.f})for(float z:{-4.8f,-2.f,0.f,2.f,4.8f}){
        vec3 p=c.via+q.f*x+vec3{-q.f.z,0,q.f.x}*z;
        for(float y:{-2.f,2.f})if(W.ray(p+vec3{0,y,0},-norm(path),len(path),true)<len(path))safe=false;
      }
      if(safe){c.origin-=q.f*offset;c.p=c.origin;break;}
    }
    hcpdCall(13);
    if(glass)eliteSent=true;
    else tacticalSent=true;
    return true;
  }
  return false;
}
void Police::withdraw(){
  if(!heli.on||heli.stage==Chopper::EXTRACT)return;
  auto &c=heli;
  c.stage=Chopper::EXTRACT;c.stageT=0;c.down=true;c.scan=false;
  c.via=c.p;
  hcpdCall(15);
}
bool Police::stageOfficer(int i){
  if(!heli.on||i<0||i>=12||team[i].on||level()<(i>=8?5:4))return false;
  auto &c=heli;
  vec3 side{-c.dir.z,0,c.dir.x};
  vec3 p=c.beam+side*(i&1?1.7f:-1.7f);
  if(len2(flat(hero.p-p))<4.f*4.f)return false;
  Ground floor=W.ground(p.x,p.z,p.y+.8f);
  if(fabsf(floor.y-p.y)>.44f||floor.surf!=SF_ASPHALT)return false;
  p.y=floor.y;
  vec3 test=p,normals;
  if(W.collide(test,.46f,.3f,c.p.y-p.y,normals))return false;
  // A transient car may pass while a rope is in use. Do not start a
  // descent into a parked car or another officer's landing footprint.
  for(const auto &car:cars.v)if(car.on&&len2(car.p-p)<49 && len2(car.v)<1.f){
    const auto l=car.local(p);
    if(fabsf(l.x)<car.s().half.x+.46f&&fabsf(l.z)<car.s().half.z+.46f&&fabsf(l.y)<1.9f)return false;
  }
  auto &n=team[i];n={};
  n.id=30000+i;n.on=true;n.role=AR_SWAT;n.job=Actor::HUNT;n.weapon=WP_SMG;
  n.arm=i<8?DropOfficer::BREACH:i==10?DropOfficer::COIL:i==11?DropOfficer::TALON:DropOfficer::ARC;
  n.hp=i<8?1.08f:i==10?2.16f:1.55f;
  n.phase=i*.72f;n.fire=1.1f+.26f*(i%4);
  n.ropeStart=n.p=c.p+side*(i&1?1.7f:-1.7f)-vec3{0,1.75f,0};
  n.landing=p;n.rope=1.44f;
  n.dir=c.dir;n.yaw=c.yaw;
  n.post=n.landing;
  return true;
}
void Police::fly(float dt){
  auto &c=heli;
  c.t+=dt;c.stageT+=dt;c.phase+=dt;c.angle+=dt*c.spin*36;c.rotor=c.angle;
  const vec3 old=c.p;
  if(c.hp<=0 || tier<(c.elite?5:4)||len(flat(last-c.beam))>180.f)withdraw();
  if(c.stage==Chopper::APPROACH){
    float t=sat(c.stageT/3.35f);
    c.p=lerpM(c.origin,c.via,t*t*(3-2*t));
    c.scan=t>.4f;
    if(t>=1){
      c.stage=Chopper::HOVER;c.stageT=0;
      if(!openDrop(c.beam,c.dir))withdraw();
    }
  }else if(c.stage==Chopper::HOVER){
    c.door=smooth(.15f,.96f,c.stageT);
    if(c.stageT>.15f&&c.stageT-dt<=.15f)hcpdFX(6,c.p);
    c.p=c.via+vec3{0,.12f*sinf(c.stageT*2.7f),0};
    if(c.stageT>=1.12f){
      c.stage=Chopper::INSERT;c.stageT=c.next=0;
      hcpdCall(14);
    }
  }else if(c.stage==Chopper::INSERT){
    c.p=c.via+vec3{0,.12f*sinf(c.stageT*2.7f+3.024f),0};
    c.door=1;
    const int first=c.elite?8:0;
    int count=c.elite?4:8;
    if(!c.elite&&tier==5&&c.dropped>=8)count+=4;
    if(c.dropped<count&&(c.next-=dt)<=0){
      int index=first+c.dropped;
      if(stageOfficer(index)){
        if(index==8)eliteSent=true;
        ++c.dropped;c.blocked=0;
        c.next=(index&1)?.8f:.16f;
      }else{
        c.next=.14f;c.blocked+=.14f;
        if(c.blocked>3.5f)withdraw();
      }
    }
    if(c.dropped>=count){
      bool occupied=false;
      for(const auto &n:team)occupied|=n.on&&n.rope>0;
      if(!occupied)withdraw();
    }
    if(c.stageT>14)withdraw();
  }else{
    c.door=std::max(0.f,c.door-dt*1.38f);
    c.p=lerpM(c.via,c.origin,sat(c.stageT*c.stageT/9.f));
    if(c.hp<=0 && tick%8==0)fx.smoke(c.p,{0,2,0},1.6f,.87f,1.5f);
    if(c.stageT>=3.f){c={};heliT=2.4f;return;}
  }
  c.aim=c.beam;c.v=(c.p-old)/dt;c.speed=len(c.v);
}
