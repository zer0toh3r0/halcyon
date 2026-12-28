// A display uses the exact paint, wheel and accessory submissions as a real
// car. It does not consume a simulation slot or run an engine in the lobby.
namespace UL {
static void showcar(int kind,unsigned col,const Tune &cfg,vec3 ground,float yaw,const View &vw,float t){
  if(kind<0||kind>=VK_N)return;
  float d=len(vw.eye-ground);
  if(d>112)return;
  VehS o{};
  o.kind=kind;o.col=rgb(col);o.p=ground;o.q=qaxis({0,1,0},-yaw);
  o.tune=cfg;o.lights=VL_HEAD;o.gen=0x3427u+kind;
  int saved=R.show;
  R.show=Renderer::SEEN;
  if(twoWheeler(kind)){
    for(auto &value:o.susp)value=BIKE_SAG;
    o.ex[BX_KICK]=1;
    drawBike(o,vw,d);
    R.show=saved;return;
  }
  int level=d<28?0:1;
  mat4 base=mAt(ground,yaw);
  const auto &a=carArt;
  float h=drop(kind,cfg);
  mat4 x=base*mTrans({0,h,0});
  vec4 tint=colour(o.col);
  const auto &lod=a.lod[kind][level];
  R.inst(&lod.whole,x,tint,-1,{},coatOf(cfg,false,kind));
  if(!cfg.wing&&(kind==VK_CIRRUS||kind==VK_VANTA)&&a.club[kind][level][VP_TRUNK].n)
    R.inst(&a.club[kind][level][VP_TRUNK],x,tint);
  bodyAddons(o,x,d,t,tint,-1);
  for(int i=0;i<4;i++){
    vec3 hub=CarArt::hub(kind,i,SUSP_REST);
    hub.z+=offset(kind,cfg)*(i&1?1.f:-1.f);
    auto mount=base*mTrans(hub)*mYaw(i&1?0:PI);
    wheel(o,i,mount,0,d<24?0:1);
    if(i>1&&(workTruck(kind)||coachBus(kind)))
      wheel(o,i,mount*mTrans({0,0,-VEH[kind].wheelW-.03f}),0,1);
    if(d<23)brakes(o,i,mount*mQuat(qaxis({0,0,1},((i<2)==((i&1)==1))?0:PI)));
  }
  R.show=Renderer::EYE;
  if(lod.glass.n)R.inst(&lod.glass,x);
  for(int m:{LT_HEAD_L,LT_HEAD_R,LT_TAIL}){
    if(a.lit[kind][m].n)
      R.inst(&a.lit[kind][m],x,cfg.lamps&&m!=LT_TAIL?colour(optics(cfg)*lumens(cfg),-1):vec4{1,1,1,0});
  }
  if(d<26){
    auto &info=a.info[kind];
    // Tighter falloff in the bay keeps the next display out of this beam.
    if(cfg.lamps&&d<10){
      vec3 source=xform(x,{info.head.x+.07f,info.head.y,0});
      R.light(source,optics(cfg)*(2.6f*lumens(cfg)*smooth(10,7,d)),9.5f,
              norm(qrot(o.q,{1,-.13f,0})),beam(cfg));
    }
    R.inst(&a.helm,x*mTrans(info.helm)*mQuat(qaxis({0,0,1},-info.helmTilt))*mScale(info.helmR));
    for(auto &plate:info.plate)if(plate.m[15]!=0)R.inst(&a.plate[kind%14],x*plate);
  }
  R.show=saved;
}
}
