// Standalone offscreen QA program. Run from a fresh, isolated working directory.
#include "halcyon/Edition.inc"
#ifdef far
#undef far
#endif

int main() {
 using namespace HAL;
 auto now=[](){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();};
 FILE* plan=fopen("views.txt","r");
 if(!plan||!getenv("HALCYON_NOIR_QA"))return 84;
 double t=now();
 if(!VO::init())return 91;
 quickFloats();plat::open("Halcyon offline",Window::onEvent);plat::labels(ink.label);
 saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
 const int w=1920,h=1080;
 auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
 auto high=Renderer::makeTarget(w,h,GL_RGBA16F,false);
 DisplayMap dm;if(!dm.prepare(w,h))return 78;
 std::vector<unsigned char> image(w*h*4);
 std::vector<float> fp(w*h*4);
 fprintf(stderr,"READY %.3f quality %d film %d streaks %d hdr %d\n",now()-t,R.quality,R.film,R.streaks,R.allowHDR);fflush(stderr);
 size_t total[2]={},raw[2]={};
 for(int k=0;k<VK_N;k++){
   auto &b=total[k>=VK_PEBBLE];
   auto add=[&](auto &m){b+=size_t(m.nv)*sizeof(Vtx)+size_t(m.ni)*sizeof(uint32_t);};
   auto group=[&](auto &arr){for(auto &m:arr)add(m);};
   if(roadCar(k)){
     auto &a=carArt;
     for(auto &m:a.lod[k]){add(m.whole);add(m.glass);add(m.body);group(m.part);group(m.pane);group(m.dpane);}
     auto &h=a.husk[k];add(h.body);add(h.guts);group(h.wheel);group(h.part);
     for(auto &q:a.club[k])group(q);
     add(a.far[k]);add(a.mids[k]);add(a.guts[k]);group(a.lit[k]);
     for(auto &q:a.wheel[k])group(q);
     group(a.stop[k]);group(a.livery[k]);group(a.crack[k]);group(a.shard[k]);
     raw[k>=VK_PEBBLE]+=a.shape[k].v.size()*sizeof(Vtx)+a.shape[k].i.size()*4;
   }else{
     int i=bikeIdx(k);for(auto &q:bikeArt.part[i])group(q);
     if(i<4)for(auto &q:bikeArt.kit[i])group(q);
   }
 }
 fprintf(stderr,"BUFFERS legacy %zu new %zu CPU_shapes %zu %zu\n",total[0],total[1],raw[0],raw[1]);
 auto save=[&](const char *name,int id,int hdr) {
   char path[128];snprintf(path,sizeof(path),"%s-%03d.%s",name,id,hdr?"float":"rgba");
   glBindFramebuffer(GL_FRAMEBUFFER,hdr?high.fb:dest.fb);
   glReadPixels(0,0,w,h,GL_RGBA,hdr?GL_FLOAT:GL_UNSIGNED_BYTE,hdr?(void*)fp.data():(void*)image.data());
   FILE* file=fopen(path,"wb");if(!file)std::_Exit(85);
   fwrite(hdr?(void*)fp.data():(void*)image.data(),hdr?4:1,image.size(),file);fclose(file);
 };
 int mode,quality,hdr,frames,serial=0;
 char name[64];float x,y,z,ax,ay,az,rain,fog;
 while(fscanf(plan,"%63s%d%d%d%d%f%f%f%f%f%f%f%f",name,&mode,&quality,&hdr,&frames,&x,&y,&z,&ax,&ay,&az,&rain,&fog)==13){
   auto eye=vec3{x,y,z},at=vec3{ax,ay,az};
   float yaw=atan2f(az-z,ax-x);
   R.quality=quality;R.outputMode=hdr;R.headroom=hdr?1000.f/203:1;
   constexpr float dt=1.f/60;
   game.in=Input();
   if(mode>=7){
     if(Bay::room>=0)Bay::leave();
     UL::data.joined=true;UL::data.chapter=6;
     if(UL::data.fleet.empty())for(int i=0;i<8;i++)UL::data.append(UL::signature(i));
     UL::refresh();game.mode=Game::PLAY;
     Bay::enter(mode-7);
     fprintf(stderr,"MEET %s cars %d guests %d\n",name,int(Bay::machines.size()),int(Bay::guests.size()));
   }else if(mode>0){
     if(Bay::room>=0)Bay::leave();
     UL::data.joined=getenv("UNDERLINE_PERF")!=nullptr;
     game.mode=Game::PLAY;
     if(hero.veh>=0){auto &c=cars.v[hero.veh];c.driver=DR_NONE;c.in=VehCtl();}
     LC::restore(0,false);police.clear();speechBus::clear();
     vec3 p=eye;p.y=.40f;
     W.stream(p,{},true);p.y=W.ground(p.x,p.z,1.2f).y;
     if(mode==1)p+=yawDir(yaw)*-2;
     player.toFoot(p,yaw);player.sinceMode=1;player.ground=true;player.fadeT=0;
     mcam.init=false;mcam.pitch=.035f;mcam.yaw=cam.yaw=hero.yaw=yaw;
     hero.look=yawDir(yaw);hero.heat=0;hero.hp=1;hero.armor=1;gDash.search=false;missions.restT=0;
     optics.requested=false;hero.weapon=WP_FISTS;player.equipStreet();
     for(int i=0;i<28;i++)game.advance(dt,true);
     if(mode==3) {
       Rng rng(357);hero.weapon=WP_SMG;optics.requested=true;player.equipStreet();
       for(int j=0;j<5;j++){
         vec3 f=yawDir(yaw),q=p+f*(12.f+j*1.1f)+vec3{-f.z,0,f.x}*(j%2?1.f:-1.f)*j*.97f;
         q.y=W.ground(q.x,q.z,1.3f).y;
         auto look=gangLook(1,0,rng);look.age=.36f;
         auto id=police.thug(q,yaw+PI,WP_SMG,look,true,.58f);
         if(id>=NPC_N){auto &a=police.a[id-NPC_N];a.fire=.64f+j*.025f;a.react=.28f;}
       }
     }
     if(mode==4) {
       if(auto *c=LC::park(0,VK_SPORT,p,0xb62345,yawDir(yaw))) {
         player.enter(c->id);hero.heat=3;
       }
     }
     if(mode==5){LC::startOpening();}
     if(mode==6){LC::finishOpening();}
     gDash.tipT=0;gDash.bigT=0;
   }
   ++serial;
   auto step=[&](int fr){
     game.in=Input();
     if(mode==2||mode==4||mode==6){game.in.down[K_UP]=true;}
     if(mode==3){game.in.down[K_AIM]=true;game.in.down[K_FIRE]=fr>=5&&fr%36<30;game.in.hit[K_FIRE]=fr==5;}
     auto v=game.advance(dt,true);
     if(mode!=5){
       gEnv.hour=22.3f;gEnv.wet=rain>.4f?.96f:.76f;gEnv.rain=rain;gEnv.fog=fog;
     }
     if(mode==1){v=View{};v.eye=eye;v.at=at;v.shot=7300+serial;v.fov=1.02f;}
     if(fr==-24){W.stream(mode==0||mode==5?front.focus:hero.p,{},true);}
     game.mix();
     game.draw(v,dt,hdr?dm.canvas.fb:dest.fb,w,h,R.sceneScale(w,h));
     if(hdr)dm.output(high.fb,hdr,203,1000);
   };
   for(int i=-24;i<0;i++){if(!(i%8))plat::pump();step(i);}
   glFinish();
   if(frames<=0){
     save(name,0,hdr);
   }else{
     const int n=std::min(frames,1200);
     std::vector<double> times(n);double gpu=0;
     double start=now(),prev=start;
     for(int i=0;i<n;i++){
       if(!(i%20))plat::pump();
       step(i);
       double end=now();times[i]=(end-prev)*1000;R.own=float(times[i]);prev=end;gpu+=R.gpuMs;
     }
     glFinish();double elapsed=(now()-start)*1000/n;
     std::sort(times.begin(),times.end());
     int moving=0,all=traffic.count(&moving),pack=0;
     for(auto &a:traffic.ag)pack+=a.on&&a.kind>=VK_PEBBLE;
     fprintf(stderr,"TRAFFIC %s active %d moving %d new %d\n",name,all,moving,pack);
     fprintf(stderr,"TIME %s %d %d %d %.4f %.4f %.4f %.4f %d %d %.2f %.2f %d\n",name,quality,hdr,n,elapsed,times[n/2],times[n*95/100],gpu/n,R.W,R.H,hero.hp,len(hero.v),hero.ammo[WP_SMG]);
     save(name,n,hdr);
     if(mode==3||mode==4)for(int i=0;i<12;i++){step(n+i);save(name,n+i+1,hdr);}
   }
   fprintf(stderr,"VIEW %s gl %d lights %d\n",name,glGetError(),(int)R.lights.size());fflush(stderr);
 }
 std::_Exit(0);
}