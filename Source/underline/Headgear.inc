// In head space so the hair, temple wires and communications hardware follow
// the same basis as the expression rig. The neck and mouth remain unrestricted.
void raceGear(){
  if(!paddockLook(l))return;
  int i=l.style-128;
  const vec3 ex{1,0,0},ey{0,1,0},ez{0,0,1};
  const auto gold=S(0xd3a657,M_METAL,.235f,0,.91f),heat=S(0xffcc75,M_GLOW,.28f,.22f);
  if(i==3){
    // Halo's openwork half crown. Tiny polished petals support a second,
    // interrupted filament that tapers away before reaching the jaw.
    auto rim=[](float u,float v){
      float a=PI*(u*1.065f-.033f);
      return vec3{-.011f-.077f*sinf(a),.019f+(.191f+v)*sinf(a),(.114f+v)*cosf(a)};
    };
    for(int j=0;j<2;j++){
      int steps=q?48:20;
      float w=j?.014f:0;
      for(int k=0;k<steps;k++){
        if(j&&(k<steps/6||k>=steps*5/6))continue;
        float r=j?.0011f:.0025f;
        m.st=j?heat:gold;
        m.cyl(rim(float(k)/steps,w),rim(float(k+1)/steps,w),r,r,q?7:4,false);
      }
    }
    for(int k=0;k<9;k++){
      float x=(k+2)/12.f;
      cord({rim(x,0),rim(x+.01f,.014f)},.0013f,gold);
      m.st=k%2?heat:gold;
      m.ball(rim(x,.014f),{.0025f,k==4?.009f:.003f,.0025f},8,5);
    }
    for(float side:{-1.f,1.f}){
      vec3 a{-.011f,.008f,.093f*side};
      hub(a-ez*(side*.011f),ez*side,.027f,.032f,gold);
      hub(a+ez*(side*.02f),ez*side,.013f,.003f,heat);
    }
  }else if(i==15){
    // Welding goggles worn high. Double wall frame, tilted sockets, gasket.
    for(float side:{-1.f,1.f}){
      vec3 p{.076f,.068f,side*.039f},axis=norm(ex+ey*.48f+ez*(side*.34f));
      cord({p,{.048f,.049f,side*.079f},{-.018f,.035f,side*.091f},{-.088f,.061f,side*.048f}},.009f,black);
      hub(p-axis*.015f,axis,.076f,.023f,black);
      hub(p+axis*.006f,axis,.069f,.014f,brushed);
      hub(p+axis*.019f,axis,.058f,.005f,satin);
      hub(p+axis*.023f,axis,.051f,.002f,S(0x244640,M_CARPAINT,.105f));
      if(q)for(float t:{-1.f,1.f})
        hub(p+axis*.023f+ey*(t*.026f),axis,.004f,.003f,edge,7);
    }
    cord({{.089f,.076f,-.03f},{.094f,.073f,0},{.089f,.076f,.03f}},.004f,brushed);
  }else if(i==16){
    // Spin's throat mic and flexible lead.
    cord({{-.021f,0,.097f},{.021f,-.025f,.108f},{.067f,-.046f,.092f},{.104f,-.058f,.046f}},.0024f,satin);
    hub({.104f,-.058f,.046f},-ez,.014f,.021f,black);
    hub({.104f,-.058f,.033f},-ez,.0146f,.002f,strip);
  }else if(i==2||i==4){
    for(int k=0;k<3;k++){
      vec3 p{.072f-.012f*k,.033f+.003f*k,(i==2?-1:1)*(.064f+.008f*k)};
      vec3 axis=norm(vec3{.63f-.14f*k,.085f,p.z*12.f});
      hub(p-axis*.012f,axis,.012f,.014f,i==2?brushed:gold);
      hub(p+axis*.002f,axis,.008f,.001f,satin);
      hub(p+axis*.003f,axis,.005f,.001f,i==2?strip:heat);
    }
  }
}
