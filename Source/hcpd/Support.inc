// Patrol machines never use a civilian vehicle slot. Keep movement inside
// the streamed road space, including clearance under elevated rail decks.
static bool flightSpace(vec3 p,float radius){
  if(!tileReady(p))return false;
  vec3 t=p-vec3{0,radius,0},normal;
  return !W.collide(t,radius,0,2*radius,normal);
}
static vec3 guardAim(){
  return hero.p+vec3{0,hero.mode==PM_RAGDOLL?.38f:hero.mode==PM_CAR?.74f:1.04f,0};
}
static bool registeredTarget(const Police &law,float range){
  return !hero.riding()||hero.veh<0 || range<15 || law.unseen<1.2f || law.known==cars.v[hero.veh].gen+1;
}
// Fast, low, nonlethal. A Watcher may relay only what its gimbal can see.
// After a missed sweep it circles the *last* fix rather than following
// through the walls. Changing vehicles still breaks long-range recognition.
void Police::surveil(GroundMachine &m,int i,float dt){
  m.phase+=dt;
  if(m.dead) {
    m.v.y-=12*dt;m.p+=m.v*dt;m.spin=damp(m.spin,0,7,dt);
    if(m.p.y<W.ground(m.p.x,m.p.z,m.p.y+1).y+.15f || m.p.y<waterY(m.p.x,m.p.z)){
      fx.sparks(m.p,{0,2.4f,0},12);m.on=false;
    }
    return;
  }
  m.angle+=dt*68;
  float t=m.phase*.65f+i*PI;
  vec3 point=unseen<1.2f?hero.p:last;
  vec3 target=point+vec3{cosf(t)*8,6.1f+i*1.9f+.65f*sinf(t*1.6f),sinf(t)*8};
  if(unseen<1.2f)target+=flat(hero.v)*.33f;
  m.v=damp(m.v,slower((target-m.p)*1.62f,24),3,dt);
  vec3 next=m.p+m.v*dt;
  if(!flightSpace(next,.65f)){
    // Slide along the wall or climb to clear a roadside obstruction.
    vec3 n,touch=next-vec3{0,.65f,0};
    W.collide(touch,.65f,0,1.3f,n);
    next=touch+vec3{0,.65f,0};
    if(len2(next-m.p)>1||!flightSpace(next,.61f)){
      next=m.p+vec3{0,4.f*dt,0};
      if(!flightSpace(next,.61f))next=m.p;
    }
    m.v=(next-m.p)/dt;
  }
  m.p=next;m.speed=len(m.v);
  const float distance=len(hero.p-m.p);
  if(distance>170||!tileReady(m.p)){m={};return;}
  if((m.scanT-=dt)<=0){
    m.scanT=.16f;
    const bool seen=distance<(m.angry?48:38)&&registeredTarget(*this,distance)&&
      len(flat(hero.p-point))<28.f&&W.clear(m.p,guardAim());
    if(seen) {
      if(!m.angry){
        m.track=.56f;
        hcpdFX(2,m.p);
        if(reconT<=0){hcpdCall(10);reconT=7.f;}
      }
      m.angry=true;
      if(m.track<=0)spotted();
    }else m.angry=false;
  }
  m.track-=dt;m.scan=true;
  vec3 aim=m.angry?guardAim():point+vec3{7*cosf(t*2.7f),.1f,7*sinf(t*2.7f)};
  m.aim=damp(m.aim,aim,6,dt);
  m.dir=norm(flat(m.aim-m.p)+vec3{.001f,0,0});
  if(m.hp<.35f&&tick%13==0)fx.smoke(m.p,{0,1,0},.2f,.64f,.58f);
  gDash.blip(m.p,m.angry?0xff594c:0x82e9fb,BI_COP,false,m.angry?"Watcher / tracking":"Watcher / scanning");
}
// The sentry turns its chassis before its guns can fire. The first shot
// requires continuous visual contact and a fully audible spool-up.
void Police::guard(GroundMachine &m,int i,float dt){
  m.phase+=dt;
  m.angle+=38*dt*m.spin;m.stride+=m.speed*dt;
  m.flash=std::max(0.f,m.flash-19*dt);
  m.provoke-=dt;m.bump-=dt;
  if(m.dead){
    m.spin=damp(m.spin,0,5,dt);m.wreckT+=dt;
    if(m.wreckT<8&&tick%12==i)fx.smoke(m.p+vec3{0,.8f,0},{0,1.35f,0},.56f,.62f,1.9f);
    if(m.wreckT>28 || len2(m.p-hero.p)>130*130)m={};
    return;
  }
  const bool active=(tier>=4 || m.provoke>0)&&!hero.dead&&!hero.busted;
  const float D=len(hero.p-m.p);
  if(D>155){m={};return;}
  if(active&&!m.angry)hcpdCall(11);
  m.angry=active;
  const vec3 anchor=m.p+vec3{0,2.77f,0};
  if((m.scanT-=dt)<=0){
    m.scanT=active?.13f:.48f;
    m.scan=active&&D<63&&registeredTarget(*this,D)&&W.clear(anchor,guardAim());
    if(m.scan&&D<51&&tier>=4)spotted();
  }
  vec3 point=m.scan&&active?guardAim():last+vec3{0,1.3f,0};
  vec3 walk=active?flat(point-m.p):flat(m.home-m.p);
  float distance=len(walk);
  const bool moving=active?distance>(m.scan?13.f:3.f):distance>.45f;
  vec3 facing=active||moving?norm(walk+vec3{.001f,0,0}):turned(m.face,.42f*sinf(m.phase*.66f));
  const float rot=wrapPi(atan2f(facing.z,facing.x)-m.yaw);
  float limit=(m.spin>.75f?.9f:1.7f)*dt;
  m.yaw=wrapPi(m.yaw+clampf(rot,-limit,limit));m.dir=yawDir(m.yaw);
  if(moving&&fabsf(rot)<1.1f&&m.spin<.85f){
    vec3 destination=m.p+m.dir*(dt*(active?3.13f:1.66f)),normal;
    W.collide(destination,.82f,.35f,3.2f,normal);
    destination=outOfCars(destination,.9f);
    auto ground=W.ground(destination.x,destination.z,m.p.y+.43f);
    if(len2(destination-m.p)<.8f&&fabsf(ground.y-m.p.y)<.5f&&ground.y>waterY(destination.x,destination.z)){
      destination.y=ground.y;m.p=destination;
    }
    m.speed=damp(m.speed,active?3.13f:1.66f,7,dt);
  }else m.speed=damp(m.speed,0,8,dt);
  if(m.hp<.42f&&tick%22==i)fx.smoke(m.p+vec3{0,2,0},{0,1.4f,0},.29f,.65f,.7f);
  vec3 right={-m.dir.z,0,m.dir.x};
  vec3 solution=active?point:m.p+m.dir*18.f+vec3{0,1.4f+.41f*sinf(m.phase),0};
  m.aim+=slower(solution-m.aim,dt*(m.spin>.74f?10.f:40.f));
  // Resolve the player's collision with the machine's legs. A high-speed
  // impact deals kinetic damage to both sides, a slow one just pushes it.
  if(hero.mode==PM_CAR&&hero.veh>=0&&D<8){
    auto &c=cars.v[hero.veh];vec3 local=c.local(m.p),box=c.s().half;
    if(fabsf(local.x)<box.x+.68f&&fabsf(local.z)<box.z+.68f&&fabsf(local.y)<1.6f&&m.bump<=0){
      float speed=len(flat(c.v));
      if(speed>2.5f) {
        m.bump=.5f;vec3 normal=norm(flat(c.v));
        m.p+=normal*std::min(1.05f,speed*.08f);
        c.v*=.7f;
        cars.hurt(c.id,m.p,normal,-.016f+.007f*speed,DR_COP);
        strike(i,m.p+vec3{0,.87f,0},normal,speed*.094f,DR_PLAYER);
        if(m.dead)return;
      }
    }
  }else if(!hero.riding() && D<1.2f && D>.002f) {
    vec3 dx=flat(m.p-hero.p);
    vec3 out=m.p+norm(dx+vec3{.001f,0,0})*std::min(.06f,1.2f-D),nn;
    if(!W.collide(out,.75f,.35f,3.25f,nn))m.p=out;
  }
  if(active)gDash.blip(m.p,0xff8549,BI_COP,false,"Warden");
  m.cool-=dt;m.fire-=dt;
  bool trained=active&&m.scan&&D>3.1f&&D<48.f&&fabsf(rot)<.28f&&
      len2(m.aim-point)<16.f&&hero.mode!=PM_RAGDOLL&&m.cool<=0;
  if(!trained){
    if(m.burst>0)m.cool=2.7f;
    m.burst=0;m.spin=std::max(0.f,m.spin-dt*.86f);return;
  }
  if(m.spin<=0)hcpdFX(0,m.p);
  m.spin=std::min(1.f,m.spin+dt*.74f);
  if(m.spin<1)return;
  if(m.burst<=0) {
    m.burst=.84f;hcpdFX(1,m.p);
  }
  if(m.fire<=0 && attackT<=0){
    m.fire=.105f;attackT=.045f;
    m.door=int(m.burst*9.5f)%2?1.f:-1.f;
    vec3 muzzle=m.p+vec3{0,2.1f,0}+m.dir*1.72f+right*m.door;
    vec3 to=m.aim+r.dir()*r.r(.47f,1.62f);
    if(lineFree(muzzle,to,-1)){
      vec3 dir=norm(to-muzzle);m.flash=1;
      fx.flash(muzzle,dir);
      float reach=player.bullet(muzzle,dir,52,hero.mode==PM_CAR?.14f:.092f,DR_COP,-1);
      fx.add(muzzle,dir*160,std::max(.01f,reach/160),.018f,.006f,{13,4,.65f},1,Fx::SPARK,0);
    }
  }
  if((m.burst-=dt)<=0){m.cool=3.18f;m.spin=.95f;}
}
void Police::support(float dt){
  const auto &policy=responseTable[tier];
  attackT-=dt;reconT-=dt;shiftT-=dt;
  if(policy.watchers&&(scoutT-=dt)<=0&&unseen<1.2f&&watchersSent<2){
    scoutT=.62f;
    int i=watchersSent;
    for(int k=0;k<8;++k){
      vec3 p=last+turned({0,0,25.f+i*7},k*.76f+i*2.f);
      if(k==0&&hq>=0&&len(HCPD::station(hq).p-last)<62)p=HCPD::station(hq).p;
      p.y+=13.f+i*3;
      if(!flightSpace(p,.94f)||!::HAL::unseen(p,11))continue;
      auto &m=watcher[i];m={};m.on=true;m.spin=1;
      m.p=p;m.aim=last;m.dir=norm(flat(last-p)+vec3{.001f,0,0});m.phase=.32f*i;
      ++watchersSent;scoutT=1.85f;break;
    }
  }
  for(int i=0;i<2;++i)if(watcher[i].on)surveil(watcher[i],i,dt);
  if(policy.wardens&&(heavyT-=dt)<=0&&wardensSent<policy.wardens&&unseen<1.2f){
    heavyT=.75f;
    vec3 p,f;
    for(int k=0;k<16;k++){
      bool depot=k==0&&hq>=0;
      if(depot)p=HCPD::station(hq).p;
      else {
        vec3 heading=turned(-norm(flat(hero.look)+vec3{.001f,0,0}),((k&1)?1:-1)*k*.19f);
        p=last+heading*(31.f+4.f*(k%4));
        float z;
        int l=gMap.nearest(p,&z,{},false,16);if(l<0)continue;
        p=gMap.at(l,z,&f);
        float edge=gMap.road[gMap.lane[l].road].hw;
        for(float sign:{-1.f,1.f}){
          vec3 q=p+vec3{-f.z,0,f.x}*(sign*std::max(2.8f,edge-2.7f));
          if(cars.nearest(q,2.5f)<0&&Player::roomAt(q)){p=q;break;}
        }
      }
      if(len2(p-last)>75*75||!tileReady(p)||!::HAL::unseen(p,24)||cars.nearest(p,2.5f)>=0)continue;
      bool nearOther=false;
      for(auto &m:warden)if(m.on&&len2(m.p-p)<5*5)nearOther=true;
      if(nearOther)continue;
      vec3 w=p,normal;
      if(W.collide(w,.8f,.3f,3.4f,normal))continue;
      auto &q=warden[3+wardensSent++];q={};q.on=true;
      p.y=W.ground(p.x,p.z,p.y+.8f).y;
      q.home=q.p=p;q.dir=q.face=norm(flat(last-p));q.yaw=atan2f(q.dir.z,q.dir.x);
      q.aim=last+vec3{0,1.4f,0};
      heavyT=3.8f;break;
    }
  }
  for(int i=0;i<5;i++)if(warden[i].on)guard(warden[i],i,dt);
  if(policy.transport&&!heli.on&&heliT<=0&&unseen<1.2f&&(!tacticalSent || (policy.glass&&!eliteSent))){
    if(!launch(tacticalSent))heliT=1.35f;
  }
  if(heli.on)fly(dt);
  for(int i=0;i<12;++i)if(team[i].on)boots(i,dt);
}
