struct JetPilot {
  enum Stage { READY, LAUNCH, FLY, RETURN, FINAL, ROLL, PARKED, RECOVER } state=READY;
  float speed=0, bank=0, pitch=0, gear=1, thrust=0, time=0, warn=0, cut=0, orbit=0, tilt=0, glance=0;
  bool inside=false,help=true,edge=false;
  float bend=0, first=0, straight=0, last=0;
  vec3 entry;
  static constexpr float radius=126, runway=970, deck=17, finalX=-125, contactX=-625;
  static vec3 launchPoint(){return {-592,deck,runway};}
  static const char *name(int i){return jetBerth(i).kind?"KITE   /   09":"KESTREL   /   27";}
  static int beside(){
    if(hero.mode!=PM_FOOT || hero.dead || hero.busted || !player.ground || hero.p.y<14.65f ||
        hero.p.y>18.35f || hero.p.x<-750 || hero.p.x>-648 || hero.p.z<945 || hero.p.z>995 ||
        player.act==Player::A_CLIMB || player.act==Player::A_FENCE || player.act==Player::A_VAULT ||
        player.sexNpc>=0 || places.busy() || missions.talking() || under::goingDown())return -1;
    int slot=-1;
    float best=3.1f;
    for(int i=0;i<7;i++){
      auto j=jetBerth(i); vec3 d=flat(hero.p-j.pos),f=yawDir(j.yaw);
      float x=dot(f,d),z=fabsf(dot(d,yawDir(j.yaw+PI*.5f)));
      float dist=std::min(len(d-f*clampf(x,-6.7f,8.6f)),
                          len(vec2{x+1.9f,std::max(0.f,z-5.8f)}));
      if(dist<best){best=dist;slot=i;}
    }
    return slot;
  }
  void stage(Stage s){state=s;time=0;}
  void resetView(){orbit=tilt=glance=0;}
  void toggle(){inside=!inside;resetView();}
  void look(float dx,float dy,float dt){
    if(fabsf(dx)+fabsf(dy)>.0005f){
      glance=1.6f;
      orbit=wrapPi(orbit+dx);
      tilt=clampf(tilt+dy,-.41f,inside?.29f:.85f);
      if(inside)orbit=clampf(orbit,-1.16f,1.16f);
    }else if((glance-=dt)<0){
      orbit=damp(orbit,0,4,dt);tilt=damp(tilt,0,4,dt);
    }
  }
  void lineUp(){
    hero.p=launchPoint();hero.v={};hero.yaw=PI; cushion=clearance(hero.p.x);hero.p.y+=cushion;
    speed=bank=pitch=warn=0;gear=1;thrust=.1f;edge=false;
    stage(READY);resetView();cut=.34f;
  }
  void leave(){
    jetAway=-1;
    player.toFoot(Player::freeNear(entry,15.4f),PI);
    mcam.init=false;mcam.yaw=hero.yaw;mcam.pitch=.16f;
    inside=false;resetView();
  }
  void write(Snap &s)const{
    s.mode=PM_JET;s.jet=jetAway;s.pos=hero.p;s.vel=hero.v;s.heading=hero.yaw;
    s.flags=SNF_HIDE;s.bank=bank;s.elevation=pitch;s.gear=gear;s.thrust=thrust;
    for(auto &p:s.sk.j)p=hero.p;
  }
  // Common tangent of two equal circles. Keep the shorter continuous route
  // to the entry gate. The second arc finishes exactly on the runway heading.
  void recoverCourse(){
    float best=1e9f;
    for(float side:{1.f,-1.f}){
      vec3 a=flat(hero.p)+yawDir(hero.yaw+side*PI*.5f)*radius;
      vec3 b=vec3{finalX,0,runway}+yawDir(PI+side*PI*.5f)*radius;
      vec3 d=b-a;
      float bearing=atan2f(d.z,d.x);
      auto arc=[&](float x){return fmodf(side*x+TAU*3,TAU)*radius;};
      float f=arc(bearing-hero.yaw),l=arc(PI-bearing),s=len(d);
      if(f+s+l<best){
        best=f+s+l;first=f;straight=s;last=l;bend=side;
      }
    }
    edge=false;stage(RETURN);resetView();
  }
  void course(float travel){
    auto turn=[&](float &left){
      float d=std::min(left,travel),a=d*bend/radius;
      hero.p+=yawDir(hero.yaw+a*.5f)*d;
      hero.yaw=wrapPi(hero.yaw+a); travel-=d;left-=d;
    };
    float target=first>0||straight<=0?bend*.81f:0;
    bank=damp(bank,target,3.8f,DT);
    turn(first);
    float d=std::min(straight,travel);
    hero.p+=yawDir(hero.yaw)*d;travel-=d;straight-=d;
    turn(last);
    if(first+straight+last<.001f){
      hero.p.x=finalX;hero.p.z=runway;hero.yaw=PI;entryGlide();
    }
  }
  void entryGlide(){
    entryHeight=hero.p.y;entryWidth=hero.p.z-runway;entryX=hero.p.x;
    stage(FINAL);edge=false;resetView();
  }
  float entryHeight=0,entryWidth=0,entryX=0;
  // Short deck lift for a car left on the centre stripe. Keep the player's
  // vehicle where they left it. The gear settles again in the first open bay.
  float cushion=0,braking=13.4f;
  float clearance(float x)const{
    float h=0;
    for(const auto &car:cars.v)if(car.on && fabsf(car.p.y-16)<3 && fabsf(car.p.z-runway)<8){
      float d=fabsf(car.p.x-x);
      if(d<43)h=std::max(h,5.2f*smooth(43,13,d));
    }
    return h;
  }
  bool obstacle(vec3 p,float yaw,float dist)const{
    vec3 f=yawDir(yaw),r=yawDir(yaw+PI*.5f);
    for(float side:{0.f,4.2f,-4.2f})
      if(W.ray(p+r*side,f,dist,true)<dist-.001f)return true;
    return false;
  }
  bool contact()const{
    // At 120 Hz even the fastest jet travels less than a metre per tick.
    // Probe the fuselage, wingtips and span against full-detail world solids.
    vec3 f=yawDir(hero.yaw)*cosf(pitch)+vec3{0,sinf(pitch),0};
    vec3 r=yawDir(hero.yaw+PI*.5f)*cosf(bank)+
           (yawDir(hero.yaw)*sinf(pitch)-vec3{0,cosf(pitch),0})*sinf(bank);
    vec3 p=hero.p-f*2;
    return hero.p.y<1.6f || W.ray(p-f*4,f,14.4f,true)<14.4f || W.ray(p-r*5.7f,r,11.4f,true)<11.4f ||
           W.ray(hero.p-vec3{0,.74f,0},f,5,true)<5;
  }
  bool tick(const Input &k){
    if(hero.mode!=PM_JET){
      jetAway=-1;
      int pick=beside();
      if(pick<0)return false;
      if(missions.cur>=0 || !missions.race.gate.empty() || under::job.state==under::Job::TAKEN){
        gDash.hint("Finish your job to fly from Quay 87",.22f);return false;
      }
      if(LCLine::mission && !LCLine::permittedJet(pick)){
        gDash.hint(LCLine::flight==1?"Wrench needs the Kestrel 27":"Complete your current objective before flying",.25f);
        return false;
      }
      if(!k.hit[K_ENTER]||player.sinceMode<.2f){
        gDash.hint(std::string("[F]  Pilot ")+name(pick),.22f);return false;
      }
      *this=JetPilot(); jetAway=pick;
      if(LCLine::permittedJet(pick)){police.clear();hero.heat=0;LCLine::flight=2;LCLine::flash=0;}
      if(LCLine::flying()&&LCLine::mission==20)speechBus::once(20,0,speechBus::PLANE);
      auto home=jetBerth(pick);
      entry=xform(mAt(home.pos,home.yaw),{4,0,pick<4?-2.65f:2.65f});
      player.mode(PM_JET);player.aiming=false;player.aimW=0;player.nearVeh=-1;
      player.ground=false;hero.veh=-1;lineUp();
      snd.play(SX_DOOR,.55f);return true;
    }
    if(hero.dead||hero.busted||jetAway<0){
      if(LCLine::flying())LCLine::flight=-1;
      jetAway=-1;player.toFoot(hero.p,hero.yaw);return false;
    }
    const bool up=k.down[K_UP],down=k.down[K_DOWN];
    const float steer=k.axis(K_RIGHT,K_LEFT);
    const float elevator=k.padPitch!=0?k.padPitch:float(k.down[K_OLLIE])-float(k.down[K_MANUAL]);
    const vec3 old=hero.p;
    time+=DT;cut=std::max(0.f,cut-DT);warn=std::max(0.f,warn-DT);
    if(state==RECOVER){
      hero.v={};
      if(time>.76f){lineUp();W.stream(hero.p,{},true);}
      return true;
    }
    if(state==READY || state==PARKED){
      if(k.hit[K_ENTER] && time>.18f){
        if(LCLine::flying())LCLine::flight=state==PARKED && LCLine::beacons==LCLine::quota()?3:1;
        if(LCLine::mission)speechBus::clear();
        leave();return true;
      }
      if(up){if(state==PARKED)lineUp();stage(LAUNCH);}
    }
    float lastCushion=cushion;
    if(state==LAUNCH||state==READY||state==PARKED||state==ROLL)hero.p.y-=cushion;
    cushion=0;
    if(state==LAUNCH){
      speed=std::min(67.f,speed+15.2f*DT);
      pitch=damp(pitch,.305f*smooth(38,51,speed),6,DT);
      hero.p.x-=cosf(pitch)*speed*DT;
      hero.p.y+=sinf(pitch)*speed*DT;
      if(hero.p.x<-807)stage(FLY);
    }else if(state==FLY){
      // Release the throttle to cruise. Assisted altitude and bank recovery
      // let the pilot look around without immediately diving into the ground.
      float maxV=jetBerth(jetAway).kind?89.f:103.f;
      speed=clampf(speed+DT*(k.padY!=0?k.padY*(k.padY>0?17.f:24.f):up*17.f-down*24.f),34.f,maxV);
      bool corridor=hero.p.x>-588&&hero.p.x<-373&&fabsf(hero.p.z-runway)<10 &&
        fabsf(wrapPi(hero.yaw-PI))<.32f && hero.p.y>=17 && hero.p.y<63 && speed<=63 && elevator<=0;
      if(corridor) entryGlide();
      else if(k.hit[K_RESET])recoverCourse();
      else{
        if(!edge && (hero.p.x<MAP_X0-105 || hero.p.x>MAP_X1+105 || hero.p.z<MAP_Z0-105 || hero.p.z>MAP_Z1+105))edge=true;
        float turn=steer;
        if(edge){
          float a=wrapPi(atan2f(-hero.p.z,-hero.p.x)-hero.yaw);
          turn=clampf(a*2.7f,-1,1);
          if(fabsf(a)<.16f && hero.p.x>MAP_X0 && hero.p.x<MAP_X1 && hero.p.z>MAP_Z0 && hero.p.z<MAP_Z1)edge=false;
        }
        bank=damp(bank,turn*1.04f,4.1f,DT);
        hero.yaw=wrapPi(hero.yaw+sinf(bank)*DT*(1.15f-.0037f*speed));
        float aim=elevator*.68f;
        if(hero.p.y<31)aim=std::max(aim,clampf((11-hero.p.y)*.048f,-.68f,.42f));
        if(hero.p.y>287)aim=std::min(aim,clampf((319-hero.p.y)*.024f,-.48f,.68f));
        if(obstacle(hero.p,hero.yaw,speed*1.62f+10))warn=.24f;
        pitch=damp(pitch,aim,3.35f,DT);
        hero.p+=(yawDir(hero.yaw)*cosf(pitch)+vec3{0,sinf(pitch),0})*(speed*DT);
      }
    }else if(state==RETURN){
      if(k.hit[K_RESET])stage(FLY);
      else{
        float left=first+straight+last;
        speed=damp(speed,lerpM(54.f,84.f,smooth(0,535,left)),1.18f,DT);
        float h=lerpM(128.f,245.f,smooth(0,530,left));
        float slope=clampf((h-hero.p.y)*.02f,-.44f,.72f);
        if(obstacle(hero.p,hero.yaw,135))slope=.8f;
        pitch=damp(pitch,slope,4,DT);
        hero.p.y+=speed*sinf(pitch)*DT;
        course(speed*cosf(pitch)*DT);
      }
    }else if(state==FINAL){
      float dist=hero.p.x-contactX;
      speed=damp(speed,dist>150?52.f:42.f,1,DT);
      hero.p.x=std::max(contactX,hero.p.x-speed*DT);
      float t=(hero.p.x-contactX)/(entryX-contactX);
      hero.p.z=runway+entryWidth*smooth(.17f,1,t);
      hero.p.y=deck+(entryHeight-deck)*smooth(0,1,t);
      pitch=damp(pitch,atan2f(hero.p.y-old.y+lastCushion,speed*DT)+.065f*smooth(.34f,0,t),6,DT);
      bank=damp(bank,0,5,DT);hero.yaw=lerpAng(hero.yaw,PI,sat(DT*5));
      if(hero.p.x<=contactX){
        stage(ROLL);
        float stop=-692;
        for(float x:{-692.f,-743.f,-655.f})
          if(clearance(x)<clearance(stop))stop=x;
        braking=speed*speed/(2*(contactX-stop));
        snd.play(SX_LAND,.67f);
      }
    }else if(state==ROLL){
      pitch=damp(pitch,0,7,DT);
      speed=std::max(0.f,speed-DT*braking);hero.p.x-=speed*DT;
      if(!speed){pitch=bank=0;stage(PARKED);}
    }
    if(state==LAUNCH||state==READY||state==PARKED||state==ROLL||state==FINAL){
      cushion=std::max(0.f,deck+clearance(hero.p.x)-hero.p.y);
      hero.p.y+=cushion;
    }
    if((state==FLY || state==RETURN) && contact()){
      stage(RECOVER);speed=0;hero.p=old;snd.play(SX_LAND,.9f);
    }
    LCLine::capture();
    float target=state==LAUNCH?1:state==FLY?(up?1:down?.21f:.34f+.0042f*speed):
                 state==RETURN?.68f:state==FINAL?.31f:.1f;
    thrust=damp(thrust,target,4,DT);
    float out=state==FLY||state==RETURN||(state==LAUNCH&&hero.p.y>23)?0:1;
    gear+=clampf(out-gear,-DT*.97f,DT*.97f);
    if(state!=READY&&state!=PARKED)hero.v=(hero.p-old)/DT;
    else hero.v={};
    hero.look=yawDir(hero.yaw);
    return true;
  }
  View view(const Snap &s)const{
    View v;mat4 x=jetFrame(s);
    float q=sat(speed/100);
    if(inside){
      v.eye=xform(x,Hangar::seat());
      v.at=v.eye+xdir(x,yawDir(orbit)*cosf(tilt+.046f)-vec3{0,sinf(tilt+.046f),0})*35;
      v.up=xdir(x,{0,1,0});v.fov=1.053f;
    }else{
      float yaw=s.heading+orbit, a=clampf(.27f-s.elevation*.64f+tilt,-.43f,1.31f);
      vec3 f=yawDir(yaw)*cosf(a)-vec3{0,sinf(a),0};
      vec3 boom=-f*(18.8f+q*2.2f);
      float length=len(boom);
      v.eye=s.pos+boom*(clampf(W.sight(s.pos,norm(boom),length,true)-.22f,2,length)/length);
      v.at=s.pos+yawDir(yaw)*2.65f+vec3{0,1.36f+2*s.elevation,0};
      v.up=norm(vec3{0,1,0}+yawDir(yaw+PI*.5f)*(s.bank*.32f));
      v.fov=.824f+q*.134f;
    }
    v.fade=state==RECOVER?1-smooth(0,.52f,time):1-smooth(0,.34f,cut);
    v.shot=inside?811:810;
    return v;
  }
  void panel(const Snap&,const View&,float,GLuint,int,int);
};
static JetPilot sortie;
