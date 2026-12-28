  // Solo wheel input against a live rival in the real map. Disable unrelated
  // traffic and civilian animation for a reproducible closed-road test.
  auto paceRun=[&](int id){
    const bool solo=event(id).mode==TIME;
    auto owner=id<2||id>5||getenv("LOANER")?UL::loaner(id):UL::signature(id-2);
    auto foe=UL::signature(event(id).rival);
    auto &q=missions.race;
    if(!Raceway::start(id,1,owner.kind,owner.col,owner.tune,foe.kind,foe.col,foe.tune)){
      fprintf(stderr,"Cannot start %d\n",id);return false;
    }
    int result=0,n=0,our=0,theirs=0;
    float lastT=0,margin=0,gap=0;
    int split=0;
    std::vector<float> times(q.last()+1);
    float throttle=atof(getenv("PACE"));
    float target=throttle>0?throttle:19+2.f*std::min(id,5);
    const int count=q.last();
    float cap=distance(id)/6.f;
    while(!result&&q.t<cap){
      ++n;
      if(!(n%80))plat::pump();
      gTime+=DT;gEvents.flip();gDash.blips.clear();
      gEnv.wet=.65f;gEnv.rain=.45f;gEnv.hour=22.f;
      auto &v=*missions.veh(0);
      if(!(n%12))W.stream(v.p,v.v);
      if(q.count<=0){
        auto forward=[&](int k){return norm(flat(q.g(k)-q.g(k-1)));};
        vec3 a=q.g(q.at),f=forward(q.at),next=q.at<count?forward(q.at+1):f;
        float turn=std::max(0.f,1-dot(f,next)),sp=v.speed();
        float l=dot(a-v.p,f);
        float brake=turn<.015f?target:sqrtf(32.f/std::max(.08f,turn)+9*std::max(0.f,l-10));
        float velocity=std::min(target,brake);
        // Keep a heavy SUV off full throttle while the front wheels are
        // still turning across the previous gate. No steering assistance
        // or corrections are applied to the vehicle's position.
        if(dot(flat(v.fwd()),f)<.92f)velocity=std::min(velocity,9.f);
        float ahead=3.4f+fabsf(sp)*.38f;
        if(l<11.85f&&q.at>1 && turn>.7f)ahead+=2.f;
        vec3 point=l>ahead?a-f*(l-ahead):a+next*(ahead-l);
        if(q.at>1&&len(flat(v.p-q.g(q.at-1)))>4.f&&dot(v.p-q.g(q.at-1),f)<-3)point=q.g(q.at-1)+f*1.6f;
        vec3 p=v.local(point);
        v.in=VehCtl();v.engine=true;
        v.in.thr=clampf(velocity-sp+.25f,0,1);
        v.in.brk=clampf((sp-velocity)*.9f,0,1);
        v.in.steer=Pilot::wheel(v,p.x<0 ? (p.z<0?-.5f:.5f) :2*p.z/std::max(3.f,p.x*p.x+p.z*p.z));
      }
      cars.step(DT);
      hero.p=v.p;hero.v=v.v;hero.yaw=mcam.yaw=v.yaw();
      if(our!=q.at||theirs!=(!solo?q.foe[0].at:0)){
        if(q.at!=our)lastT=times[q.at-1]=q.t;
        if(!solo&&q.foe[0].at>1&&q.foe[0].at<=q.at&&q.foe[0].at!=theirs){
          split=q.foe[0].at-1;gap=q.t-times[split];
        }
        our=q.at;theirs=!solo?q.foe[0].at:0;
        fprintf(stderr,"%2d %.1f  %d/%d vs %d at (%.1f,%.1f)  %.2f m/s\n",id,q.t,our,count,theirs,v.p.x,v.p.z,v.speed());fflush(stderr);
      }
      auto remain=[&](vec3 at,int k){
        float left=len(flat(at-q.g(k)));
        for(int i=k;i<count;++i)left+=len(flat(q.g(i+1)-q.g(i)));
        return left;
      };
      margin=!solo?remain(missions.veh(1)->p,theirs)-remain(v.p,our):limit(id,1)-q.t;
      if(q.t-lastT>45){
        fprintf(stderr,"Stall %d %.1f,%.1f\n",id,v.p.x,v.p.z);
        abortRace();
      }
      result=Raceway::step(DT);
    }
    if(!result){abortRace();result=Raceway::step(DT);}
    fprintf(stderr,"RESULT %d %d/%d foe %d time %.2f cap %.1f margin %.1f%s  split %d gap %.2fs %s\n",
            id,our,count,theirs,elapsed,target,margin,solo?"s":"m",split,gap,result==1?"WIN":result==2?"LOSS":"DNF");
    fflush(stderr);return result==1;
  };
  if(getenv("PACE")){
    int i=getenv("FIRST")?atoi(getenv("FIRST")):0;
    int j=getenv("LAST")?atoi(getenv("LAST")):5;
    for(i=std::max(0,i);i<=std::min(j,N-1);++i)if(!paceRun(i))++errors;
    std::_Exit(errors>0?1:0);
  }