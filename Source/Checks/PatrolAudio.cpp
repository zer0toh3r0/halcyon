// Source-bank audit of the actual 44.1 kHz receiver. Run with CheckPatrol.py.
#include "audio/PatrolRadio.hpp"
#include <cstdio>
int main(int argc,char **argv){
  using namespace HAL;
  if(argc!=2)return 2;
  FILE *fp=fopen(argv[1],"rb");if(!fp)return 1;
  fseek(fp,0,SEEK_END);
  if(!NightBand::load(fp,ftell(fp)))return 3;
  fclose(fp);
  NightBand::Receiver receiver;
  float loud=0,quiet=1,peak=0;
  for(int id=0;id<69;id++){
    auto &pcm=NightBand::takes[id].pcm;
    int frames=receiver.lead+receiver.tail+int((pcm.size()*147+79)/80);
    std::vector<float> l(frames),r(frames);
    receiver.tune(id);
    for(int q=0;q<frames;q+=257)receiver.mix(l.data()+q,r.data()+q,std::min(257,frames-q));
    if(receiver.src||l!=r)return 4;
    float sum=0;
    for(float a:l){if(!std::isfinite(a))return 5;sum+=a*a;peak=std::max(peak,fabsf(a));}
    float rms=sqrtf(sum/frames);quiet=std::min(quiet,rms);loud=std::max(loud,rms);
    char path[40];snprintf(path,sizeof path,"band-%02d.f32",id);
    auto f=fopen(path,"wb");if(!f)return 7;fwrite(l.data(),sizeof(float),l.size(),f);fclose(f);
  }
  printf("69 calls, RMS %.6f ... %.6f, highest peak %.6f\n",quiet,loud,peak);
  if(peak>.16f||loud>.042f||quiet<.023f)return 8;
  // Feed broadband street noise as a separate input. Only the voice
  // should ride above it. Repeat with silence to catch stuck gain.
  Hiss noise{121};
  for(int mode=0;mode<3;mode++){
    float bed[257],left[257],right[257];
    receiver.tune(0);
    float maxBoost=0;double sum=0;
    for(int q=0;q<180;q++){
      for(int i=0;i<257;i++){
        left[i]=right[i]=0;bed[i]=mode==1?.32f*noise():0;
      }
      receiver.mix(left,right,257,false,bed,bed);
      maxBoost=std::max(maxBoost,receiver.boost);
      for(float x:left){if(!std::isfinite(x)||fabsf(x)>.31f)return 18;sum+=x*x;}
    }
    printf("Receiver pass %d, RMS %.6f, extra gain %.2f dB\n",mode,sqrt(sum/(257*180)),20*log10(1.+maxBoost));
    if(mode==1?(maxBoost<.8f||maxBoost>1.001f):maxBoost>.001f)return 19;
    receiver.stop();
    for(int q=0;q<12;q++)receiver.mix(left,right,257);
  }
  float l[1024]={},r[1024]={};
  receiver.tune(4);receiver.mix(l,r,1024);receiver.stop();
  for(int i=0;i<5;i++)receiver.mix(l,r,1024);
  if(receiver.src)return 10;
  LCVoice::volume(0);receiver.tune(10);receiver.mix(l,r,1024);
  if(receiver.src)return 11;
  LCVoice::volume(90);receiver.tune(42);receiver.mix(l,r,1024);
  auto &sample=NightBand::takes[1].pcm;
  unsigned id=LCVoice::play(sample.data(),int(sample.size()));
  for(int i=0;i<5;i++)receiver.mix(l,r,1024);
  if(receiver.src||!LCVoice::playing(id))return 12;
  LCVoice::stop();receiver.mix(l,r,1024);
  if(receiver.src)return 13;
  puts("PASS fade, dialogue mute, no talking over story, no resumed calls");
}
