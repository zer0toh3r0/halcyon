// Exact builder used by BikeArt::init, including the original optional kits.
// Check axle locations, steering, followed pedals, lamps and all three LODs.
static int checkBikes(){
  using namespace HAL;
  const int count=BIKE_N;
  for(int b=0;b<count;++b){
    const int kind=bikeKind(b);
    if(bikeIdx(kind)!=b)return 93;
    const auto &s=VEH[kind];
    VehS pose{}; pose.kind=(int16_t)kind;
    pose.susp[0]=pose.susp[2]=BIKE_SAG;
    BikeRig rest(pose);
    if(rest.g!=BIKE+b || (rest.g->crankR>0)!=pedalBike(kind))return 94;
    const auto &geo=*rest.g;
    if(len(rest.grip(1)-geo.grip)>1.e-5f || rest.grip(0).z>=0 || rest.foot(0).z>=0)return 95;
    pose.steer=.21f; pose.spinF=12; pose.spinR=16;
    pose.susp[0]=.85f; pose.susp[2]=.87f; pose.ex[BX_CRANK]=PI*.5f;
    BikeRig bent(pose);
    if(len(bent.grip(1)-rest.grip(1))<.015f)return 96;
    if(bent.wheelF.at({s.axF,s.wheelR,0}).y<=s.wheelR || bent.wheelR.at({s.axR,s.wheelR,0}).y<=s.wheelR)return 97;
    if(pedalBike(kind) && fabsf(bent.foot(1).y-(geo.bb.y-geo.crankR))>.001f)return 98;
    size_t vertices=0, indices=0;
    uint64_t hash=14695981039346656037ull;
    auto digest=[&](const void *ptr,size_t bytes) {
      auto p=static_cast<const unsigned char *>(ptr);
      for(size_t j=0;j<bytes;j++) { hash ^= p[j]; hash *= 1099511628211ull; }
    };
    auto scan=[&](const Mesh &mesh) {
      if(mesh.i.size()%3)std::exit(83);
      vertices+=mesh.v.size(); indices+=mesh.i.size();
      for (const auto &v : mesh.v) {
        for(float x:{v.p.x,v.p.y,v.p.z,v.n.x,v.n.y,v.n.z,v.uv.x,v.uv.y})
          if(!std::isfinite(x)) std::exit(81);
        digest(&v.p,sizeof v.p);
        digest(&v.n,sizeof v.n);
        digest(&v.uv,sizeof v.uv);
        digest(v.c,sizeof v.c);
        digest(v.m,sizeof v.m);
      }
      for(auto i:mesh.i) if(i>=mesh.v.size()) std::exit(82);
      digest(mesh.i.data(),mesh.i.size()*sizeof(uint32_t));
    };
    for(int q=0;q<3;q++){
      Mesh m[BP_N];BikeArt::make(b,q,m);
      for(int part:{BP_BODY,BP_WHEEL_F,BP_WHEEL_R,BP_BARS})if(m[part].v.empty())return 84;
      for(int i:{BP_WHEEL_F,BP_WHEEL_R}){
        float x=i==BP_WHEEL_F?s.axF:s.axR;
        float radius=0;
        for(auto &v:m[i].v)
          radius=std::max(radius,hypotf(v.p.x-x,v.p.y-s.wheelR));
        if(fabsf(radius-s.wheelR)>.015f)return 85;
      }
      if(q>0){
        if(s.cls==VC_BICYCLE){if(m[BP_CRANK].v.empty()||m[BP_PEDAL].v.empty())return 86;}
        else if(m[BP_HEADLAMP].v.empty()||m[BP_TAILLAMP].v.empty())return 87;
      }
      for(auto &p:m)scan(p);
      if(q&&b<4&&b!=2){Mesh kit[BP_N];BikeArt::bikeFinish(b,q,kit,true);for(auto &p:kit)scan(p);}
    }
    fprintf(stdout,"%2d  %9zu vertices  %9zu indices  %016llx\n",
            kind,vertices,indices,static_cast<unsigned long long>(hash));
  }
  return 0;
}