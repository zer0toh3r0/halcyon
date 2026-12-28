// A real pull-up shutter in an allocated shop bay. Its building owns the
// geometry and demolition. No extra wall is superimposed on a tenant.
bool motorDoor(const WWall &w,float x,float width,bool nr){
  const int i=Bay::lease(wPt(w,x,0,0),w.n,width);
  if(i<0)return false;
  const auto &site=Bay::sites[i];
  MB m=wAt(w);m.X=m.X*mTrans({x,0,0});
  const float h=.5f*width-.09f,b=std::min(h-.28f,i==2?4.1f:3.26f);
  auto lit=S(site.colour,M_GLOW,.31f,.41f),dark=S(0x121926,M_METAL,.25f,0,.68f),
       steel=S(i==2?0xa38e75:0x586776,M_STEEL,.4f,0,.69f),frost=S(0xe5f7ff,M_GLOW,.32f,.28f);
  auto block=[&](vec3 p,vec3 h,Finish f){m.st=f;m.box(p,h);};
  block({0,2.1f,.143f},{h,2.1f,.10f},dark);
  block({0,1.53f,.272f},{b,1.53f,.06f},S(i==2?0x70342e:i==1?0x293d54:0x333943,M_CORRUGATE,.46f,0,.46f));
  for(float s:{-1.f,1.f}){
    block({s*b,1.58f,.39f},{.104f,1.58f,.14f},steel);
    block({s*(b-.125f),1.69f,.434f},{.033f,1.35f,.036f},lit);
  }
  block({0,3.54f,.43f},{h-.09f,.48f,.21f},dark);
  Bay::lettering(m,site.sign,{0,3.54f,.675f},.534f,lit);
  if(!nr)return true;
  block({0,4.114f,.858f},{h,.095f,.873f},steel);
  block({0,4.115f,1.736f},{h-.036f,.039f,.028f},lit);
  for(int j=0;j<12;j++)block({0,.091f+.25f*j,.35f},{b-.14f,.014f,.02f},steel);
  for(float s:{-1.f,1.f}){
    for(int j=0;j<3;j++){
      float r=s*(.47f+j*.745f);
      block({r,2.06f,.4f},{.352f,.119f,.043f},dark);
      block({r,2.06f,.447f},{.307f,.09f,.023f},S(0x224055,M_SHOPWIN,.22f,.16f));
    }
    for(int j=0;j<3;j++){
      float u=b-.33f-.151f*j;
      m.st=j?steel:lit;m.cyl({s*u,3.33f,.657f},{s*(u-.14f),3.76f,.657f},.036f,.036f,7);
    }
    block({s*1.56f,4.01f,1.47f},{1.17f,.042f,.052f},frost);
    if(h-b>.67f){
      float side=(h-b)*.5f;
      block({s*(h-side),1.55f,.34f},{side-.17f,1.47f,.086f},S(i==2?0xcc9846:site.colour,M_SHOPWIN,.14f,.15f));
      for(int j=0;j<12;j++)block({s*(h-side),.084f+j*.25f,.46f},{side-.155f,.018f,.016f},steel);
    }
  }
  block({b-.417f,1.24f,.44f},{.167f,.276f,.105f},dark);
  block({b-.417f,1.28f,.552f},{.117f,.154f,.038f},S(0x3c6767,M_SCREEN,.32f,.23f));
  block({b-.417f,1.077f,.552f},{.082f,.017f,.04f},lit);
  lights.push_back({wPt(w,x,3.56f,1.33f),rgb(site.colour)*4.5f,8.f,{},0});
  return true;
}
