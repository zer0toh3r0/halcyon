namespace U=HAL::under;
if(snd.bank[SX_PA].size()!=16 || snd.bank[SX_MARCY].size()!=8 || snd.bank[SX_SHOUT].size()!=20 ||
    snd.bank[SX_STEP_WET].size()!=10 || snd.bank[SX_TAXI].size()!=2 || snd.bank[SX_SCREAM].size()!=8 || snd.bank[SX_CHATTER].size()!=6)return 100;
int samples=0; double sum=0;
for(int k=0;k<SX_N;++k)for(const auto &q:snd.bank[k]){
 double p=0;for(float x:q){if(!std::isfinite(x))return 101;p+=x*x;}
 ++samples;sum+=p;
}
fprintf(stderr,"SFX %d waves, finite, energy %.2f\n",samples,sum);
auto tick=[&](int n){for(int i=0;i<n;++i)U::hearStory(.01f);};
U::run.phase=U::RIDE;U::tr.st=U::TR_CLOSING;U::ear.marcyT=1.5f;
tick(1);
if(U::ear.text!=PA_LINES[2] || U::paText() || U::ear.cueDelay<1.50f)return 102;
const auto &opening=snd.ring[(snd.head.load()-1)%snd.QN];
if(opening.sfx!=SX_PA || opening.var!=2 || opening.wait<1.5f*44100)return 103;
tick(160);
if(U::paText()!=PA_LINES[2] || U::glass.quotes!=1 || U::glass.quote[0].s!=PA_LINES[2])return 104;
auto old=snd.head.load();
tick(430);
if(snd.head.load()!=old || U::paText()!=PA_LINES[2])return 105;
U::run.phase=U::CLEAR;U::noiseMarcy(U::MARCY_WAITS);
tick(200);if(snd.ring[(snd.head.load()-1)%snd.QN].sfx!=SX_MARCY)return 106;
fprintf(stderr,"Clearance, departure priority, caption timer and dispatch queue passed\n");
U::ear=U::Ear();U::run.phase=U::READY;U::tr.st=U::TR_NONE;
bool heard[16]={};
for(int i=0;i<32;++i){
 U::glass.quotes=0; U::ear.textT=U::ear.cueDelay=0;
 U::requestNotice();tick(1);const auto &ev=snd.ring[(snd.head.load()-1)%snd.QN];
 if(ev.sfx!=SX_PA||ev.var<0||ev.var>=16||ev.var==2)return 107;
 heard[ev.var]=true;tick(100);
 if(U::paText()!=PA_LINES[ev.var] || U::glass.quote[0].s!=PA_LINES[ev.var])return 108;
}
for(int i=0;i<16;++i)if(i!=2&&!heard[i])return 109;
fprintf(stderr,"Announcement rotation & subtitle match verified\n");
snd.tail.store(snd.head.load());
FILE *fp=fopen("crowded.raw","wb");if(!fp)return 112;
float L[441],R[441],B[882];double sq=0;float pk=0;int playing=0;
for(int i=0;i<1200;++i){
 auto &sc=snd.post.put();sc=Scene();sc.master=.85f;sc.day=0;sc.street=.85f;sc.rain=.55f;sc.wet=1;sc.crowd=.72f;sc.slow=i>300&&i<420?.48f:1;
 snd.post.send();
 auto cue=[&](int kind,int v,float gain,float pan,bool close=false){snd.push({kind,v,gain,pan,1,0,0,close});};
 if(i==52)cue(SX_CHATTER,4,.29f,-.2f);
 if(i==190)cue(SX_MARCY,0,.58f,0,true);
 if(i==411)for(int j=0;j<130;++j)cue(j%2?SX_CASING1:SX_DEBRIS,-1,.026f,.7f-j*.011f);
 if(i%73==0)cue(SX_SHOUT,i/73%20,.12f,i%2?.6f:-.5f);
 if(i%27==0)cue(SX_STEP_WET,-1,.36f,.04f,true);
 if(i%4==0)cue(SX_STEP_WET,-1,.045f,-.32f);
 if(i==272||i==637)cue(SX_CRASH,4,.78f,.28f);
 if(i==330||i==810)cue(SX_GLASS,-1,.46f,.58f);
 snd.Mixer::render(L,R,441);
 for(auto &q:snd.vs)if(q.d==snd.bank[SX_MARCY][0].data())++playing;
 for(int j=0;j<441;++j){
  if(!std::isfinite(L[j])||!std::isfinite(R[j]))return 110;
  sq+=L[j]*L[j]+R[j]*R[j];pk=std::max(pk,std::max(fabsf(L[j]),fabsf(R[j])));
  B[j*2]=L[j];B[j*2+1]=R[j];
 }
 fwrite(B,sizeof B,1,fp);
}
fclose(fp);
fprintf(stderr,"Stress peak %.4f rms %.5f, speech %.2fs of %.2fs\n",pk,sqrt(sq/(2*441*1200)),playing*.01,snd.bank[SX_MARCY][0].size()/44100.);
if(pk>1.0f||abs(playing*.01-snd.bank[SX_MARCY][0].size()/44100.)>.04)return 111;

