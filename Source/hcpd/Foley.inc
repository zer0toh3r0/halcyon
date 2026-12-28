// Powertrain, cooling fans, gas, armature pulses and low-frequency recoil.
// No resonant debris or high-pitched decay tails. Hard contacts last 3 ms.
static std::vector<Wave> nightFoley(int k){
  constexpr float lengths[]={.80f,.37f,.40f,.48f,.64f,.35f,.86f,1.15f,.64f,.79f,1.30f,1.35f};
  std::vector<Wave> out;
  for(int variant=0;variant<2;++variant){
    const int N=int(lengths[k]*44100);
    Wave w(N);Hiss noise(541001+71*k+variant);Svf air,low,pump,cut;
    air.set(k==5?2300:1120,.66f);low.set(k==7?190:350,.7f);pump.set(k==2?1120:595,.62f);cut.set(37,.62f);
    float phase=0,mod=0;
    for(int i=0;i<N;++i){
      float t=i/44100.f,f=float(i)/N,g=1-f,h=noise(),b=low.lp(h),jet=air.bp(h),gas=pump.lp(h);
      float rate=k==0?32+152*f*f:k==2?262+140*f:k==8?68+219*f*f:k==9?45+100*f:k==10?147+8*osc(3.2f*t):k==11?61+6*osc(t*1.6f):47+109/(1+46*t);
      phase+=(rate+2*variant)/44100;mod+=(k==0?12+52*f:k==11?15.7f:27.5f)/44100;
      float cycle=mod-floorf(mod),breath=.6f+.35f*osc(mod);
      auto strike=[](float u){return u>=0&&u<.003f?1-u/.003f:0.f;};
      auto hit=[](float u,float decay){return u>=0?expf(-u*decay):0.f;};
      float x=0;
      switch(k){
        case 0:x=(.19f*osc(phase)+1.5f*gas)*(.15f+f)*breath+jet*strike(cycle*.018f)*.9f;break;
        case 1:{
          float u=fmodf(t,.055f);
          x=(.46f*osc(u*96+1.25f*(1-expf(-90*u)))+3.1f*gas)*hit(u,39)+1.6f*jet*strike(u)+b*2;
          x*=sat((.31f-t)*18);break;}
        case 2:x=(.09f*osc(phase)+.85f*gas+.08f*osc(phase*.5f))*sat(5*f)*g*breath;break;
        case 3:x=(jet*2*breath+gas*2.6f)*hit(t,11)+.4f*osc(phase+gas*.3f)*hit(t,12)+jet*strike(t-.032f);break;
        case 4:x=(gas*3+.68f*osc(phase*.81f))*hit(t,8)+jet*(strike(t)+strike(t-.08f)+strike(t-.13f))+.55f*gas*hit(t-.135f,8);break;
        case 5:x=jet*1.46f*sat(f*3)*g*g+gas*hit(t-.081f,24)*1.6f+.48f*osc(phase*1.5f)*hit(t-.081f,30);break;
        case 6:x=gas*1.6f*hit(t,6)+jet*.42f*g+(.32f*osc(phase)+gas*2)*hit(t-.60f,20)+jet*strike(t-.61f);break;
        case 7:x=(b*5+.68f*osc(phase*.83f))*hit(t,3.8f)+gas*2*hit(t-.27f,7)+jet*g*g*.34f;break;
        case 8:case 9:x=(.17f*osc(phase+.2f*osc(mod))+1.4f*gas+.1f*osc(phase*.5f))*f*(.65f+.35f*breath);break;
        default:x=(.14f*osc(phase)+.05f*osc(phase*1.98f)+gas*.93f+b*1.75f)*breath;break;
      }
      w[i]=.79f*tanhf(cut.hp(x))*sat(t*2200)*sat((1-f)*((k>=10)?6:20));
    }
    out.emplace_back(std::move(w));
  }
  return out;
}