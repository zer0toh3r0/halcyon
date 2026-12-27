// Player members. Keep physical aim separate from the additive camera and hand transforms.
  static_assert(WP_FISTS==0 && WP_BAT==1 && WP_PISTOL==2 && WP_SMG==3 &&
                WP_RPG==4 && WP_SAW==5 && WP_SHOTGUN==6 && WP_RAIL==7);
  gunplay::Response feel;
  bool braced=false;
  struct Brass {vec3 p{},v{}; float spin=0,life=0,floor=0; bool shell=false, bounced=false;};
  Brass brass[24]{};
  unsigned nextCase=0;
  Rng brassRng{908};
  gunplay::Stance stance() const {
    return {braced?1.f:0.f,len(flat(hv)),sneaking,!ground,under::st.recoil,
            hero.weapon==WP_RAIL?railCharge:1.f};
  }
  void ejectCase(vec3 muzzle,vec3 d,bool shell) {
    vec3 right=norm(cross(d,{0,1,0})+vec3{0,0,.001f});
    vec3 p=optics.live ? optics.eye()+d*(shell?.59f:.47f)+right*.094f-vec3{0,.089f,0}
                        : muzzle-d*(shell?.46f:.139f);
    auto &b=brass[nextCase++%24];
    b={p,hv+right*brassRng.r(1.34f,2.1f)+vec3{0,brassRng.r(.84f,1.51f),0}
        -d*brassRng.r(.15f,.47f),brassRng.r(0,TAU),1.45f,hero.p.y+.014f,shell,false};
  }
  void updateCases(float dt) {
    for(auto &b:brass)if(b.life>0) {
      b.life-=dt;
      b.v.y-=9.81f*dt;
      b.p+=b.v*dt;
      b.spin+=dt*(b.bounced?7:29);
      if(b.p.y<=b.floor) {
        b.p.y=b.floor;
        if(!b.bounced && hero.weapon!=WP_SAW)
          noiseAt(b.shell?SX_SHELLCASE:SX_CASING1+brassRng.i(3),b.p,b.shell?.27f:.15f,brassRng.r(.9f,1.1f));
        b.bounced=true;
        b.v={.61f*b.v.x,-.32f*b.v.y,.61f*b.v.z};
      }
    }
  }
  void discharge(vec3 muzzle,vec3 d) {
    const int w=hero.weapon;
    const bool rail=w==WP_RAIL, big=w==WP_SHOTGUN||w==WP_RPG||rail, fast=w==WP_SMG;
    const vec3 side=norm(cross(d,{0,1,0})+vec3{0,0,.001f});
    if(optics.live) {
      vec3 o=optics.eye(),p=o+d*(big?.83f:.59f)+side*(braced?.02f:.093f)-vec3{0,.074f,0};
      vec3 e=p-o;
      muzzle=o+norm(e)*std::min(len(e),std::max(.04f,W.ray(o,norm(e),len(e),true)-.045f));
    } else fx.flash(muzzle,d);
    fx.shine(muzzle,rail?vec3{2.1f,7,14}:vec3{6.5f,3.8f,1.28f}*(big?1.55f:fast?.65f:1.f),
             big?7.3f:fast?3.4f:4.7f,rail?.086f:big?.062f:.04f);
    if(optics.live || big)
      fx.add(muzzle,d*.85f+side*.27f+vec3{0,.41f,0},fast?.19f:.37f,.018f,big?.16f:.088f,
             rail?vec3{.48f,.78f,.94f}:vec3{.73f,.71f,.65f},fast?.085f:.147f,Fx::VAPOUR,-.38f,1.8f);
    if(w==WP_PISTOL||fast)ejectCase(muzzle,d,false);
    feel.kick(stance());
  }
  void cameraResponse(View &v,bool first) const {
    if(hero.mode!=PM_FOOT||hero.weapon==WP_SAW||feel.weapon!=hero.weapon||feel.idle>=1.8f)return;
    const float k=first?1.f:.42f;
    vec3 f=v.at-v.eye;
    v.at=v.eye+feel.direction(norm(f),k)*len(f);
    v.roll+=feel.angles().z*k;
    v.fov+=feel.fov()*k;
    if(hero.weapon==WP_RAIL)v.fade*=1+.17f*feel.pulse*k;
  }
  float bodyKick() const {
    return hero.weapon==WP_SAW?kick:std::max(kick*.47f,feel.lift());
  }
