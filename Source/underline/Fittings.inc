
// Instanced shared fittings. The key contains the part, not the build,
// so forty tuned Fathoms still use one pair of arches per detail tier.
namespace UL {
static size_t partBytes=0;
static const GpuMesh *fitting(int kind,Fit fit,int option,bool detail){
  constexpr size_t parts=int(Fit::Roof)+1;
  static std::unique_ptr<GpuMesh> cache[VK_N][parts][3][2];
  auto &slot=cache[kind][int(fit)][std::max(0,std::min(option-1,2))][detail];
  if(!slot){
    Mesh part;
    fabricate(part,kind,fit,option,detail);
    slot=std::make_unique<GpuMesh>();
    if(!part.i.empty()){
      slot->upload(part);
      partBytes+=slot->nv*sizeof(GVtx)+slot->ni*sizeof(uint32_t);
    }
  }
  return slot.get();
}
static void groundLight(const VehS &o,const mat4 &x,float distance,float t){
  auto &cfg=o.tune;
  if(!cfg.glow||distance>62||o.burn>.24f)return;
  bool bike=twoWheeler(o.kind);
  const auto &s=VEH[o.kind];
  vec3 c=rgb(inkOf(cfg));
  float pulse=cfg.glow==2?.70f+.30f*sinf(t*3.f):1;
  R.inst(fitting(o.kind,Fit::Rail,1,false),x,colour(c*pulse,-1),-1,{},cfg.glow==3?0xe0000000u:0);
  float length=s.axF-s.axR,travel=cfg.glow==3?.29f*length*sinf(t*3.47f):0;
  if(distance>38)return;
  float v=lumens(cfg)*pulse*smooth(38,23,distance);
  // One moving source under each sill, merged on narrow frames.
  int count=bike||distance>17?1:2;
  for(int j=0;j<count;j++){
    float z=count==1?0:(j?1.f:-1.f)*s.half.z*.934f;
    vec3 at=xform(x,{(s.axF+s.axR)*.5f+travel,.152f,z});
    R.light(at,c*(v*(bike?1.12f:2.86f)),bike?1.26f:clampf(1.48f+length*.22f,1.9f,3.8f));
  }
}
static void bodyAddons(const VehS &o,const mat4 &x,float distance,float t,vec4 tint,int row){
  if(distance>69||o.burn>.45f)return;
  const Tune &a=o.tune;
  bool detail=distance<19;
  int k=o.kind;
  auto shell=[&](Fit fit,int option,int host=-1,bool trim=false){
    if(!option||(host>=0&&((o.broken|o.loose)>>host&1)))return;
    R.inst(fitting(k,fit,option,detail),x,trim?colour(rgb(inkOf(a))):tint,row,o.blood,trim?0:coatOf(a,false,k));
  };
  if(a.wide)shell(Fit::Arch,1);
  if(a.kit){
    shell(Fit::Flank,a.kit);
    shell(Fit::Apron,a.kit,VP_BUMP_F);
    shell(Fit::Diffuser,a.kit,VP_BUMP_R);
    if(a.kit==2&&k!=VK_MANTICORE&&(pickupCab(k)||workTruck(k)||k==VK_SUV||k==VK_WAYFARER||k==VK_BASTION))
      shell(Fit::Roof,1);
  }
  if(a.wing)shell(Fit::Spoiler,a.wing,VP_TRUNK);
  if((a.kit||a.livery)&&distance<15)shell(Fit::Cockpit,1,-1,true);
  if(a.lamps&&distance<38&&(o.lights&VL_HEAD)&&!(o.broken>>VP_BUMP_F&1))
    R.inst(fitting(k,Fit::Lamp,a.lamps,detail),x,colour(optics(a)*lumens(a),-1),row,{},a.lamps==3?0xe1000000u:0);
  groundLight(o,x,distance,t);
}
static void wheel(const VehS &o,int i,const mat4 &mount,int ws,int lod){
  int k=o.kind;
  const GpuMesh *model=o.tune.rims?fitting(k,i>1?Fit::RearRim:Fit::FrontRim,o.tune.rims,lod==0):
    &carArt.wheel[k][honda(k)?int(i>1):ws][lod];
  if(!o.tune.active())R.inst(model,mount);
  else R.inst(model,mount*tread(o.tune),colour(rgb(inkOf(o.tune))));
}
static void brakes(const VehS &o,int i,const mat4 &mount){
  if(o.tune.brakes||o.tune.rims)R.inst(fitting(o.kind,Fit::Caliper,1,true),mount,colour(rgb(inkOf(o.tune))));
  else if(carArt.stop[o.kind][i>1].n)R.inst(&carArt.stop[o.kind][i>1],mount);
}
} // namespace UL
