#include "audio/Signal.hpp"
namespace HAL {
namespace report {
#include "Cores.inc"
constexpr float rate=44100.f;
struct Take { const short *x; int length; };
template<size_t N> constexpr Take sample(const short (&p)[N]) {return {p,int(N)};}
constexpr Take cracks[]={sample(reportA),sample(reportB),sample(reportC)};
struct Builder {
  Wave w;
  Rng r;
  Builder(float duration,int seed):w(int(duration*rate)),r(seed) {}
  // Source transients keep their timing. The volume contour only shapes the tail.
  void layer(Take pcm,float at,float level,float pitch,float decay,float low=1) {
    float x=0, step=pitch*(48000/rate), lp=0, env=level/28900.f;
    float fall=expf(-1.f/(rate*decay));
    for(int i=int(at*rate);i<int(w.size()) && x<pcm.length-1;i++,x+=step) {
      int j=int(x);
      float a=lerpM(float(pcm.x[j]),float(pcm.x[j+1]),x-j);
      lp+=low*(a-lp);
      w[i]+=env*lp;
      env*=fall;
    }
  }
  // Broadband pressure and breakup. No resonant bells on the action or impacts.
  void air(float at,float amplitude,float decay,float filter) {
    float lp=0,dc=0,env=amplitude,fall=expf(-1.f/(rate*decay));
    for(int i=int(at*rate);i<int(w.size())&&env>.00002f;i++) {
      lp+=filter*(r.r(-1,1)-lp);
      dc+=.006f*(lp-dc);
      w[i]+=(lp-dc)*env;
      env*=fall;
    }
  }
  void bolt(float at,float level) {
    for(int i=0;i<5;i++)air(at+r.r(0,.0045f),level*r.r(.26f,.55f),r.r(.00035f,.0011f),.34f);
  }
  void pressure(float level,float hz,float decay) {
    float phase=0;
    for(int i=0;i<int(w.size());i++) {
      float t=i/rate;
      phase+=TAU*hz*(1+1.85f*expf(-t*79))/rate;
      w[i]+=level*sinf(phase)*expf(-t/decay)*std::min(t*1000,1.f);
    }
  }
  Wave finish(float target,float drive) {
    float lp=0,peak=.001f;
    for(int i=0;i<int(w.size());i++) {
      float &x=w[i];
      lp+=.004f*(x-lp);
      x=tanhf((x-lp)*drive)*std::min(1.f,(w.size()-1-i)/1200.f);
      peak=std::max(peak,fabsf(x));
    }
    for(float &x:w)x*=target/peak;
    return std::move(w);
  }
};
}
std::vector<Wave> weaponReports(int t) {
  using namespace report;
  const bool pistol=t==SX_SHOT || t==SX_PISTOL9, smg=t==SX_SMG || t==SX_SMG9;
  const bool tube=t==SX_ROCKET || t==SX_LAUNCH, coil=t==SX_RAILSHOT, pump=t==SX_PUMP;
  const bool metal=t==SX_BATSTONE, club=t==SX_BATFLESH;
  if(!pistol&&!smg&&!tube&&!coil&&!pump&&!metal&&!club&&t!=SX_RACK&&t!=SX_SHELLIN&&t!=SX_SLIDE&&t!=SX_RAILCHARGE)return {};
  std::vector<Wave> sounds;
  for(int v=0;v<(t==SX_RAILCHARGE?1:4);v++) {
    Builder b(smg?.245f:coil?1.12f:tube?1.04f:t==SX_RAILCHARGE?1.32f:pump?.82f:pistol?.54f:.48f,91+t*101+v*73);
    const Take core=cracks[v%3], weight=v%2?sample(weightA):sample(weightB);
    const Take slide=v%2?sample(slideA):sample(slideB);
    const float p=b.r.r(.947f,1.055f);
    if(pistol||smg||pump||coil||tube) {
      b.air(0,.83f,.0019f,.93f);
      b.air(.001f,pump?.93f:.55f,smg?.011f:.031f,.44f);
      b.layer(core,0,smg?.92f:tube?.58f:1.04f,(smg?1.31f:pump?.76f:coil?1.12f:tube?.66f:1.f)*p,smg?.042f:pistol?.127f:.25f);
      if(smg)b.layer(sample(snap),.001f,.64f,p,.025f);
      if(tube||coil)b.layer(sample(blast),.004f,1.08f,coil?1.3f:1.04f,.42f,.38f);
      b.layer(weight,.002f,pump?.94f:.46f,(smg?1.76f:pistol?1.33f:.92f)*p,smg?.03f:.108f);
      b.pressure(smg?.33f:pistol?.51f:.79f,(smg?113:pistol?85:coil?64:pump?68:52)*p,smg?.021f:pistol?.034f:.070f);
      if(pistol||smg) {
        b.layer(slide,smg?.011f:.023f,smg?.42f:.55f,(smg?2.36f:1.68f)*p,.116f);
        b.bolt(smg?.041f:.076f,.26f);
      }
      if(pump) {
        b.layer(cracks[(v+1)%3],.008f,.76f,.91f*p,.22f,.48f);
        b.air(.019f,.97f,.11f,.058f);
      }
      if(tube) b.air(.036f,1.26f,.173f,.078f);
      if(coil) {
        for(int i=0;i<7;i++) b.bolt(.009f+i*.0094f,.68f-i*.069f);
        b.layer(sample(snap),.013f,.74f,.79f,.054f);
        b.air(.03f,1.13f,.19f,.048f);
        // Power cut: a compressed motor winding down under the magnetic crack.
        float rotor=0, flux=0;
        for(int i=0;i<int(b.w.size());++i) {
          float t=i/rate;
          rotor+=TAU*(74+415*expf(-t*18))/rate;
          flux+=.28f*(b.r.r(-1,1)-flux);
          b.w[i]+=.45f*sat(t*83)*expf(-t*9.5f)*tanhf(2.6f*sinf(rotor)+flux*1.3f)
                    +.51f*flux*expf(-t*6.6f)*(.6f+.4f*cosf(rotor*.43f));
        }
      }
      // Diffuse return under the real room send. Short automatics leave the next attack clear.
      b.layer(core,b.r.r(.034f,.048f),smg?.105f:pistol?.22f:.31f,.71f*p,smg?.037f:.20f,.19f);
      if(!smg)b.layer(core,b.r.r(.096f,.137f),pistol?.13f:.21f,.57f*p,.21f,.082f);
      sounds.push_back(b.finish(smg?.83f:.943f,smg?1.39f:1.56f));
    } else if(t==SX_RAILCHARGE) {
      b.layer(slide,0,.26f,1.44f,.13f);
      float phase=0,z=0;
      for(int i=0;i<int(b.w.size());i++) {
        const float u=sat(i/(rate*.72f));
        phase+=TAU*(68+u*u*295)/rate;
        z+=.36f*(b.r.r(-1,1)-z);
        b.w[i]+=(.07f+.29f*u)*sat(i/920.f)*(.67f*tanhf(2.4f*sinf(phase))+.52f*z)*(.75f+.25f*cosf(phase*.36f));
      }
      sounds.push_back(b.finish(.34f,1.06f));
    } else if(club||metal) {
      b.pressure(club?.66f:.44f,(club?84:120)*p,.032f);
      b.layer(weight,0,1.2f,1.13f*p,.057f,metal?.73f:.31f);
      b.air(.001f,.7f,.015f,.58f);
      b.air(.007f,.76f,.038f,.106f);
      if(metal)b.layer(slide,.005f,.49f,1.6f,.06f);
      b.bolt(.004f,.66f);
      sounds.push_back(b.finish(.89f,1.48f));
    } else {
      bool rack=t==SX_RACK;
      b.layer(rack?(v%2?sample(rackA):sample(rackB)):slide,0,1,p*(rack?1.f:t==SX_SLIDE?1.4f:.88f),.72f);
      b.bolt(.003f,.44f);
      b.bolt(rack?.17f:.072f,.25f);
      b.air(.012f,.28f,rack?.07f:.036f,.17f);
      sounds.push_back(b.finish(rack?.77f:.60f,1.4f));
    }
  }
  return sounds;
}
} // namespace HAL
