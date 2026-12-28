#pragma once
#include "audio/Dialogue.hpp"
namespace HAL::NightBand {
// One control word from the simulation. The bank is immutable once loaded.
// An interrupted transmission fades out and is never resumed over dialogue.
struct Receiver {
  std::atomic<unsigned> request{0};
  unsigned serial=0,seen=0;
  void tune(int id) { request.store((++serial<<8)|unsigned(id+1),std::memory_order_release); }
  void stop() { request.store(0,std::memory_order_release); }

  // Everything below belongs to the audio thread. No allocation or locks.
  const int16_t *src=nullptr;
  int count=0,pos=0;
  static constexpr int lead=4410, tail=4630;
  float level=0,drift=0,flutter=0;
  bool closing=false;
  Svf streetHP,streetLP;
  float streetPower=0,boost=0;
  Svf voiceHP,voiceLP,cone,staticHP,staticLP;
  Hiss noise{3919};
  void start(int id) {
    if(id<0 || id>=int(std::size(takes)) || takes[id].pcm.empty())return;
    src=takes[id].pcm.data(); count=int(takes[id].pcm.size()); pos=0;
    level=drift=flutter=0;closing=false;
    voiceHP=Svf{};voiceLP=Svf{};cone=Svf{};staticHP=Svf{};staticLP=Svf{};
    streetHP=Svf{};streetLP=Svf{};streetPower=boost=0;
    streetHP.set(420,.68f);streetLP.set(2900,.68f);
    voiceHP.set(460,.69f);voiceLP.set(2640,.69f);cone.set(2850,.65f);
    staticHP.set(620,.62f);staticLP.set(3400,.65f);
  }
  void mix(float *left,float *right,int n,bool busy=false,const float *worldL=nullptr,const float *worldR=nullptr) {
    const unsigned cmd=request.load(std::memory_order_acquire);
    if(!cmd&&!src){seen=0;return;}
    const bool blocked=busy||LCVoice::playing()||LCVoice::volume()==0;
    const bool paused=LCVoice::menuPause.load()||LCVoice::manualPause.load();
    if(cmd!=seen){
      seen=cmd;
      if(cmd&&!blocked&&!paused)start(int(cmd&255)-1);
      else closing=true;
    }
    if(!src)return;
    if(blocked)closing=true;
    const float wanted=(closing||paused)?0.f:LCVoice::volume()*.01f;
    const int frames=(count*147+79)/80;
    const int end=lead+frames+tail;
    for(int i=0;i<n;++i){
      level+=(wanted-level)*(wanted>level?.0032f:.006f);
      if(!wanted&&level<.0002f){level=0;if(closing)src=nullptr;break;}
      const int sample=pos-lead;
      float speech=0;
      if(sample>=0&&sample<frames){
        const int a=sample*80, k=a/147;
        const float frac=float(a%147)/147.f;
        speech=(src[k]+(src[std::min(k+1,count-1)]-src[k])*frac)*(1.f/32768.f);
      }
      // A narrow handheld speaker, with gain limiting on strong syllables.
      float v=voiceLP.lp(voiceHP.hp(speech));
      v=cone.lp(tanhf(3.35f*v));
      // The receiver opens just before the first consonant. Filtered hash
      // follows the carrier and flares for a moment as the squelch shuts.
      const float white=noise();
      drift+=.00047f*(white-drift);
      flutter+=.009f*(noise()-flutter);
      float hash=staticLP.lp(staticHP.hp(white));
      float key=sat((pos-90)*.0034f)*sat((lead+430-pos)/3300.f);
      float drop=sat((sample-frames+530)*.0036f)*sat((end-pos)/3650.f);
      float floor=.115f+.027f*sat(42.f*drift+.4f);
      float grit=(floor+.98f*key+1.05f*drop)*(1+.85f*flutter);
      // Measure the city in the speech band before adding this sample.
      // Cap the effect of gunshot transients and ease down between sirens.
      const float bed=.5f*(left[i]+right[i]+(worldL?worldL[i]:0.f)+(worldR?worldR[i]:0.f));
      const float mid=streetLP.lp(streetHP.hp(bed));
      streetPower+=(std::min(mid*mid,.018f)-streetPower)*.00031f;
      const float target=sat((streetPower-.00042f)*505.f);
      boost+=(target-boost)*(target>boost?.00036f:.000055f);
      // The voice has 6 dB of ride above its quiet-street level. Keep the
      // static at a fixed level so it cannot swell between syllables.
      float vout=(v*(.92f+.12f*sat(.5f+44*drift))*.136f*(1.f+boost) + hash*grit*.118f)
            *sat(pos/490.f)*sat((end-pos)/710.f)*level;
      left[i]+=vout;right[i]+=vout;
      if(++pos>=end){src=nullptr;break;}
    }
  }
};
}
