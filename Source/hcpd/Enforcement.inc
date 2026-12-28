// The team, drones and machines have their own transient pool and
// hit volumes. IDs returned here are internal to Police::strike. They
// must never be used as indices in civilian or scripted actor arrays.
int Police::trace(vec3 o,vec3 d,float &distance) const {
  if(NW::active())return NW::fieldTrace(o,d,distance);
  if(suppressed())return -1;
  int hit=-1;
  auto sphere=[&](vec3 at,float radius,int id){
    vec3 delta=at-o;
    const float q=dot(delta,d),det=q*q+radius*radius-dot(delta,delta);
    if(det<=0||q+sqrtf(det)<0)return;
    float t=std::max(0.f,q-sqrtf(det));
    if(t<distance){distance=t;hit=id;}
  };
  for(int i=0;i<5;i++){
    auto &m=warden[i];
    if(!m.on||m.dead)continue;
    const vec3 side{-m.dir.z,0,m.dir.x};
    sphere(m.p+vec3{0,2.1f,0},.92f,i);
    sphere(m.p+vec3{0,2.96f,0},.43f,i);
    for(float s:{-1.f,1.f}){
      sphere(m.p+side*(s*.44f)+vec3{0,.53f,0},.42f,i);
      sphere(m.p+side*(s*.44f)+vec3{0,1.18f,0},.42f,i);
      sphere(m.p+side*s+vec3{0,2.13f,0}+m.dir*.47f,.46f,i);
    }
  }
  auto mount=[](const MachineS &m,vec3 socket){
    return m.p+m.dir*socket.x+vec3{0,socket.y,0}+vec3{-m.dir.z,0,m.dir.x}*socket.z;
  };
  for(int i=0;i<2;++i)if(watcher[i].on&&!watcher[i].dead){
    sphere(watcher[i].p,.406f,5+i);
    for(float side:{-1.f,1.f})for(int pod=0;pod<2;pod++)
      sphere(mount(watcher[i],HCM::watchMotor(side,pod)),.24f,5+i);
  }
  if(heli.on&&!heli.down){
    for(float f:{-3.1f,0.f,3.1f})sphere(heli.p+heli.dir*f,1.76f,7);
    for(float side:{-1.f,1.f})for(int pod=0;pod<2;pod++)
      sphere(mount(heli,HCM::liftMotor(side,pod)),1.4f,7);
  }
  for(int i=0;i<12;i++){
    const auto &n=team[i];if(!n.on||n.out)continue;
    const float t=Player::body(o,d,n.p,1.84f-n.crouch*.48f);
    if(t<distance){distance=t;hit=8+i;}
  }
  return hit;
}
void Police::strike(int id,vec3 p,vec3 dir,float power,int by) {
  if(NW::active()){NW::fieldStrike(id,p,dir,power,by);return;}
  if(id<0||id>=20||by==DR_COP||suppressed())return;
  if(id<7){
    GroundMachine &m=id<5?warden[id]:watcher[id-5];
    if(!m.on||m.dead)return;
    const bool drone=id>=5;
    const bool weak=dot(dir,m.dir)>.46f||p.y-m.p.y<1.46f;
    m.hp-=power*(drone?1.06f:weak?.28f:.135f);
    fx.sparks(p,-dir*2.7f,9);
    if(by==DR_PLAYER){
      m.provoke=10.f;
      if(fought<6.65f)crime(.44f,2,p,true);
      fought=7;
      player.shake=std::max(player.shake,.05f);
    }
    if(m.hp<=0){
      m.hp=0;m.dead=true;m.angry=m.scan=false;m.flash=0;
      if(drone){
        m.v=slower(m.v,4);fx.sparks(p,{0,1,0},22);noiseAt(SX_CHIP,p,.52f,.78f);
      }else{
        m.speed=0;
        if(m.post>=0)lostPost[m.post]=105;
        fx.explode(m.p+vec3{0,1.45f,0},.76f);
        hcpdFX(7,m.p);hcpdCall(12);
      }
    }
  }else if(id==7){
    if(!heli.on||heli.down)return;
    heli.hp=std::max(0.f,heli.hp-.17f*power);
    if(by==DR_PLAYER&&fought<6.65f){crime(.2f,4,p,true);fought=7;}
    fx.sparks(p,-dir*3,11);
    if(heli.hp<=0)withdraw();
  }else{
    auto &n=team[id-8];
    if(!n.on||n.out)return;
    const bool elite=id>=16;
    float damage=power*(p.y-n.p.y>1.49f-n.crouch*.48f ? 2.2f:1.26f);
    n.hp-=damage;n.react=1;n.stun=std::max(n.stun,elite?.095f:.22f);
    if(by==DR_PLAYER&&fought<6.63f){crime(.46f,3,p,true);fought=7;}
    if(elite)fx.sparks(p,-dir*2,8);
    else fx.blood(p,-dir,2);
    if(n.hp<=0) {
      n.out=true;n.charge=0;n.downT=0;
      n.v=slower(flat(dir)*power*2.2f,4.f);
      if(elite){
        int living=0;
        for(int i=8;i<12;i++)living+=team[i].on&&!team[i].out;
        noGlass=living==0&&(!heli.on||heli.stage==Chopper::EXTRACT||team[11].on);
        hcpdCall(noGlass?23:22);
      }
    }
  }
}
void Police::shock(vec3 p,int by,float size) {
  if(suppressed()||by==DR_COP)return;
  auto explode=[&](int i,vec3 at,float radius){
    const float d=len(at-p);
    if(d>=radius||!W.clear(p+vec3{0,.16f,0},at))return;
    strike(i,at,norm(at-p+vec3{.001f,0,0}),clampf(size,.8f,1.5f)*(i==7?10.f:i<5?5.f:2.6f)*(1-d/radius),by);
  };
  for(int i=0;i<5;++i)if(warden[i].on)explode(i,warden[i].p+vec3{0,1.2f,0},8);
  for(int i=0;i<2;++i)if(watcher[i].on)explode(i+5,watcher[i].p,7);
  if(heli.on)explode(7,heli.p,12);
  for(int i=0;i<12;++i)if(team[i].on)explode(i+8,team[i].p+vec3{0,.9f,0},8);
}
// Arc and coil both lock their aim before discharge. A last moment dodge
// can escape either shot. Ballistics resolve against cover before damage.
void Police::teamShot(DropOfficer &n,int i){
  const bool line=n.arm==DropOfficer::BREACH,coil=n.arm==DropOfficer::COIL;
  vec3 f=yawDir(n.yaw),origin=eye(n)+f*.69f+vec3{-f.z*.14f,-.2f,f.x*.14f};
  vec3 to=n.lock,dir=norm(to-origin);
  if(!lineFree(origin,to,-1))return;
  const vec3 hitColour=line?vec3{10,7,3}:coil?vec3{19,1,.48f}:vec3{1.6f,12,23};
  float dist=len(to-origin);
  float spread=line?.76f:coil?.39f:.45f;
  dir=norm(to-origin+r.dir()*spread*(1+dist*.024f));
  float hpBefore=hero.hp+hero.armor;
  float carBefore=hero.mode==PM_CAR&&hero.veh>=0?cars.v[hero.veh].health:0;
  n.kick=1;n.flash=.075f;n.shots++;
  fx.flash(origin,dir);
  if(line)noiseAt(SX_SMG,origin,.61f,r.r(.88f,1.03f));
  else hcpdFX(coil?4:3,origin);
  gEvents.push(EV_SHOT,origin,1,-1,DR_COP);
  float reach=player.bullet(origin,dir,70,line?.122f:coil?.42f:.248f,DR_COP,-1);
  float speed=line?215.f:coil?310.f:156.f;
  fx.add(origin,dir*speed,std::max(.01f,reach/speed),line?.009f:.032f,.005f,hitColour,1,Fx::SPARK,0);
  if(!line){
    if(reach<69.f)fx.sparks(origin+dir*reach,-dir*3,coil?13:6);
    if(!coil){
      // Secondary corona along the discharge segment.
      const vec3 side{-f.z,0,f.x};
      for(float d=.35f;d<reach;d+=.43f)
        fx.add(origin+dir*d+side*(.064f*sinf(d*5.f+i)),dir*4.f,.065f,.025f,.008f,hitColour,.86f,Fx::SPARK,0);
      if(hero.hp+hero.armor<hpBefore){
        player.shake=std::max(player.shake,.4f);hero.stamina=std::max(0.f,hero.stamina-.15f);
        if(hero.mode==PM_FOOT)hero.v*=.64f;
      }else if(hero.mode==PM_CAR && hero.veh>=0 && cars.v[hero.veh].health<carBefore){
        cars.v[hero.veh].v*=.84f;player.shake=std::max(player.shake,.17f);
      }
    }
  }
}
void Police::boots(int i,float dt){
  auto &n=team[i];
  const bool elite=i>=8,heavy=n.arm==DropOfficer::COIL,lead=n.arm==DropOfficer::TALON;
  n.t+=dt;
  n.kick=damp(n.kick,0,14,dt);n.react=damp(n.react,0,6,dt);
  n.flash-=dt;n.stun-=dt;n.avoid-=dt;n.fire-=dt;
  if(n.rope>0){
    n.rope=std::max(0.f,n.rope-dt);
    n.p=lerpM(n.landing,n.ropeStart,1-smooth(0.f,1.44f,1.44f-n.rope));
    if(n.rope<=0){
      if(elite){if(glassLanded++==0)hcpdCall(17);}
      else if(landed++==0)hcpdCall(16);
      n.p=outOfCars(n.landing,.4f);
      n.p.y=W.ground(n.p.x,n.p.z,n.p.y+.65f).y;
      n.fire=.72f+.24f*(i%4);
      fx.dust(n.p,{0,1,0},.57f);noiseAt(SX_THUD,n.p,.33f,.92f);
    }
    return;
  }
  if(n.out){
    n.downT+=dt;
    if(n.downT>12.f||len2(n.p-hero.p)>136*136)n.on=false;
    return;
  }
  if(len2(hero.p-n.p)>180*180||!tileReady(n.p)){n.on=false;return;}
  if(hero.mode==PM_CAR&&hero.veh>=0&&n.avoid<=0&&len2(n.p-hero.p)<56){
    auto &c=cars.v[hero.veh];
    auto p=c.local(n.p),h=c.s().half;
    if(fabsf(p.x)<h.x+.4f&&fabsf(p.z)<h.z+.35f&&fabsf(p.y)<1.5f&&len(c.v)>3){
      n.avoid=.55f;
      strike(i+8,n.p+vec3{0,.9f,0},norm(c.v),.086f*len(c.v),DR_PLAYER);
      if(n.out)return;
    }
  }
  const vec3 live=guardAim();
  const float distance=len(hero.p-n.p);
  n.lost+=dt;
  if((tick+i*7)%17==0){
    n.sees=distance<(elite?58.f:40.f)&&registeredTarget(*this,distance)&&W.clear(eye(n),live);
    if(n.sees){n.lost=0;spotted();}
  }
  const vec3 to=n.sees?live:last+vec3{0,1,0};
  vec3 toward=norm(flat(to-n.p)+vec3{.001f,0,0});
  const vec3 flank=vec3{-toward.z,0,toward.x}*(i%2?1.f:-1.f);
  const bool bound=(int(phaseT*.4f)+(i>>1))%2==0;
  const float stand=lead&&!hero.riding()?1.1f:heavy?21.f:elite?10.f:14.f;
  if((n.think-=dt)<=0){
    n.think=.65f+.17f*(i%4);
    n.hasCover=false;
    vec3 target=to;
    target.y=n.p.y;
    if(n.sees){
      target-=toward*stand;
      target+=flank*(lead&&!hero.riding()?.36f:(2.f+2.f*(i%4)));
      if(!bound&&distance<stand+8.f&&!lead){
        float best=9;
        for(const auto &c:cars.v)if(c.on&&!c.wrecked&&c.id!=hero.veh&&len2(c.v)<1&&
            c.s().cls==VC_CAR&&len2(c.p-n.p)<13*13){
          const vec3 back=norm(flat(c.p-to)+vec3{.01f,0,0});
          vec3 point=c.p+back*(fabsf(dot(back,c.fwd()))*c.s().half.x+
            fabsf(dot(back,c.right()))*c.s().half.z+.66f)+flank*.77f;
          float d=len(point-n.p);
          if(d<best&&len2(point-to)>6*6&&W.clear(point+vec3{0,1.4f,0},to)){
            target=point;best=d;n.hasCover=true;
          }
        }
      }
      if(i==8&&bound&&shiftT<=0){hcpdCall(18);shiftT=12.f;}
    }else target+=flank*(i%4+1.f);
    n.cover=target;
  }
  n.coverT-=dt;
  const bool crouched=n.hasCover&&len2(n.cover-n.p)<1.5f&&n.coverT>0;
  n.crouch=damp(n.crouch,crouched?1.f:0.f,7,dt);
  const float pitch=atan2f(to.y-eye(n).y+.13f,std::max(1.f,len(flat(to-n.p))));
  n.pitch=damp(n.pitch,pitch,8,dt);
  n.yaw=lerpAng(n.yaw,atan2f(toward.z,toward.x),1-expf(-dt*(elite?8.f:6.f)));
  float move=elite?6.6f:4.7f;
  if(n.charge>0||crouched||n.blade>0)move=0;
  else if(!bound&&n.sees&&!lead&&distance<stand+10)move=2.2f;
  for(const auto &ally:team)if(ally.on&&!ally.out&& &ally!=&n && ally.rope<=0){
    vec3 e=flat(n.p-ally.p);
    float d=len(e);
    if(d<.89f)n.v+=norm(e+flank*.001f)*((.89f-d)*dt*28);
  }
  go(n,n.cover,move,dt,!n.sees);
  n.aim=damp(n.aim,n.sees&&!crouched?1.f:0.f,8,dt);
  if(n.blade>0){
    float before=n.blade;
    n.blade=std::max(0.f,n.blade-dt);
    if(before>.31f&&n.blade<=.31f&&distance<1.92f&&W.clear(eye(n),live)&&!hero.riding()){
      hero.hurt(.16f);player.shake=.38f;fx.sparks(live,toward*2.4f,8);
    }
    return;
  }
  if(!n.sees||n.stun>0||crouched||hero.mode==PM_RAGDOLL||hero.dead||hero.busted){
    n.charge=0;
    return;
  }
  if(n.fire>0||n.aim<.8f||distance>(elite?46.f:32.f))return;
  if(lead&&!hero.riding()&&distance<1.8f&&attackT<=0){
    n.blade=.69f;n.charge=0;n.fire=2.24f;attackT=.38f;
    hcpdCall(21);hcpdFX(5,n.p);
    return;
  }
  if(n.charge<=0) {
    if(!lineFree(eye(n),live,-1)){n.fire=.24f;n.think=0;return;}
    n.lock=live;
    if(elite){
      hcpdCall(heavy?20:19);hcpdFX(heavy?9:8,n.p);
      n.lock+=slower(flat(hero.v)*.11f,1.35f);
    }
  }
  if(elite){
    n.charge=std::min(1.f,n.charge+dt/(heavy?1.36f:.97f));
    if(n.charge<.56f)n.lock=damp(n.lock,live,8,dt);
    if(n.charge<1)return;
  }
  if(attackT<=0&&(elite||shooters<3)){
    teamShot(n,i);
    n.charge=0;
    attackT=elite?.22f:.12f;
    n.coverT=.63f;
    n.fire=heavy?3.2f:elite?2.16f:1.4f+.16f*(i%4);
  }
}
void Police::snapshot(LawS &l) const {
  for(int i=0;i<5;i++)l.warden[i]=warden[i];
  for(int i=0;i<2;i++)l.watcher[i]=watcher[i];
  l.ship=heli;
  for(int i=0;i<12;i++){
    auto &n=team[i];
    l.charge[i]=n.charge;
    NpcS o{};
    if(n.on){
      o.id=int16_t(n.id);o.p=n.p;o.yaw=n.yaw;o.speed=n.sp;
      o.phase=n.phase;o.react=n.react;o.cheer=n.crouch;
      o.item=int16_t(WP_SMG|(n.flash>0?16:0));
      if(n.rope>0){o.kit=1;o.pose=PK_AIM;o.a=-.61f;}
      else if(n.out){o.pose=PK_FALLEN;o.a=n.downT;o.item=0;}
      else if(n.blade>0){o.pose=PK_PUNCH;o.a=.69f-n.blade;o.b=1;o.item=0;}
      else if(n.aim>.28f){o.pose=PK_AIM;o.a=n.pitch-.78f*(1-smooth(.28f,.8f,n.aim));o.b=n.kick;}
      else o.pose=PK_RUN;
    }
    l.team[i]=o;
  }
}
