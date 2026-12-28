// Same lens, lights, skeletons and generators in both editions. No visible window, UI, audio or user save reads.
#include "halcyon/Edition.inc"
using namespace HAL;
static Look sample(int group,int arg,int sub,int seed){
 Rng r(seed);
 if(group==0)return castLook(arg,seed);
 if(group==1){
   if(arg<7){Look l;for(int tries=0;tries<2048;tries++){l=citizenLook(r);if(l.topT==arg)break;}return l;}
   if(arg==7||arg==8)return kidLook(r,arg==8);
   if(arg==9||arg==10)return arg==9?thugLook(r):bootLook(r);
   if(arg==11)return CarArt::crewLook(seed,sub);
   if(arg==12){VehS o{};o.kind=sub==1?VK_SPORTBIKE:sub==2?VK_CHOPPER:VK_BMX;o.gen=seed;o.driver=DR_CIVIL;o.col=rgb(0x922334);return driverLook(o);}
   if(arg==13){
     Look l=citizenLook(r);
     l.topT = r.chance(.5f) ? 0 : 6;l.stripes=l.longS=l.topT==6;l.open=l.skirt=false;
     l.wear=r.chance(.65f)?WR_SHORTS:0;l.bag=l.hold=0;l.hatT=r.chance(.25f)?2:0;l.shoeT=0;l.shoe=rgb(0xd8d4ca);
     l.baggy=1.1f;l.phones=!l.hatT&&r.chance(.6f);l.belly=0;l.bulk=std::min(l.bulk,1.02f);return l;
   }
   if(arg==14){auto l=roleLook(RL_COOK,r);l.top=rgb(r.chance(.5f)?0xf0ede4:0x3a5a8a);l.topT=0;l.longS=r.chance(.5f);l.hatT=2;l.hat=rgb(r.chance(.5f)?0xc21d1d:0xe0b020);l.wear=WR_APRON;return l;}
   return randomLook(r);
 }
 if(group==2)return StreetCast::dress(StreetCast::Job(arg),r);
 if(group==3){
   if(arg==9){auto l=roleLook(RL_COP,r);
#ifndef OLD_SKIN
      l.skinID=9;
#endif
      l.hatT=7;l.hat=rgb(0x14161a);l.pants=rgb(0x181a1f);l.topT=5;l.top=rgb(0x1d2025);l.top2=rgb(0x0c0d10);
      l.wear=WR_BELT;l.baggy=1.3f;l.shoeT=2;l.shoe=rgb(0x0e0e10);l.glasses=true;l.belly=0;return l;}
   return roleLook(arg,r);
 }
 if(group==4)return gangLook(arg,sub,r);
 if(group==8){
   if(sub==0){
      if(arg==2||arg==3||arg==4){VehS o{};o.kind=GANG_VEH[arg][0];o.col=rgb(GANG_VEH_COL[arg][0]);o.gen=seed;o.driver=DR_GANG;return driverLook(o);}
#ifdef OLD_SKIN
      return CarArt::crewLook(seed,DR_GANG);
#else
      return crewSeat(arg,seed);
#endif
   }
   for(int i=0;i<4096;i++){
      Look l=citizenLook(r);
      if(arg==0&&l.fem&&l.skirt)return l;
      if(arg==1&&l.open&&l.topT==2)return l;
      if(arg==2&&l.topT==3&&!l.fem)return l;
      if(arg==3&&l.fem&&!l.skirt&&l.topT!=3)return l;
   }
   std::_Exit(83);
 }
 if(group==6){
   PublicVisit p;p.id=arg;p.populate();for(auto&f:p.guests)if((f.pose==2)==(sub==1))return f.look;
   std::_Exit(74);
 }
 if(group==7){
   PublicVisit p;int n=arg;Rng r(4270+n);auto &q=p.deal.partner;q=citizenLook(r);
      q.hatT=q.bag=q.hold=q.beard=0;q.glasses=n==10;q.fem=n==10;
      q.hairT=n==10?4:7;q.topT=n==10?2:6;q.age=.04f;q.bulk=n==10?.88f:1.28f;
      q.hair=rgb(n==10?0xd671b2:0x231921);q.top=rgb(n==10?0x831047:0x272535);
      q.top2=q.trim=rgb(n==10?0xffbe6a:0xdf3151);q.pants=rgb(0x171424);
      q.shoe=rgb(0xe9e2d4);q.stripes=true;q.sole=rgb(0xd73758);
      auto &b=p.deal.host;b=citizenLook(r);b.hatT=b.bag=b.hold=0;b.glasses=true;
      b.topT=4;b.top=rgb(0x202231);b.pants=rgb(0x121111);b.bulk=1.35f;
   return sub?b:q;
 }
 return Look();
}
int main() {
 FILE* plan=fopen("views.txt","r");
 if(!plan||!getenv("HALCYON_NOIR_QA"))return 84;
 if(!VO::init())return 91;
 quickFloats();plat::open("Halcyon offline",Window::onEvent);plat::labels(ink.label);
 saves.boot();game.init();snd.join();snd.music=false;saves.off=true;
 const int w=800,h=1000;
 auto dest=Renderer::makeTarget(w,h,GL_RGBA8,false);
 std::vector<unsigned char> image(w*h*4);
 fprintf(stderr,"READY %d\n",int(sizeof(Look)));fflush(stderr);
 gFacesNow=true;R.quality=1;R.outputMode=0;R.film=false;R.streaks=false;
 gEnv.hour=22;gEnv.wet=gEnv.fog=gEnv.rain=0;
 static Snap snap;snap.t=1.42f;
 static Mesh actors;
 int group,arg,sub,seed,serial=0;char name[64];
 R.resize(w,h);
 while(fscanf(plan,"%63s%d%d%d%d",name,&group,&arg,&sub,&seed)==5){
   plat::pump();
   NpcS n{};n.id=103;n.phase=1.026f;n.p={};n.yaw=0;
   Mood neutral{};neutral.still=true; Look l=sample(group,arg,sub,seed);
#ifndef OLD_SKIN
   if(seed<0){
     int which=(-seed)%10,augWant=((-seed/10)%10);
     seed= -seed/100;
     for(int it=0;it<512;it++,seed++){
        l=sample(group,arg,sub,seed);
        if((which==9||which==l.style%3)&&(augWant==9||augWant==npcAug(l)))break;
        if(it==511){fprintf(stderr,"NO MATCH %s\\n",name);std::_Exit(96);}
     }
   }
#endif
   Skel k;bool low=false;int role=-1,kind=-1,style=-1,aug=-1,id=-1;
   static GpuMesh mesh;int tri[3]{},nv[3]{};
   if(group==5){
     using namespace under;
     int slot=arg;zbakery().wait(slot);auto &c=zcast[slot];l=c.look;role=c.role;kind=c.kind;
     low=c.kind==Z_CRAWLER;ZPose pose=zsample(low?ZC_CRAWL:ZC_WALK1,.205f);
     const vec3 a=pose.d[ZD_LOOK],b=norm(lerpM(a,norm(vec3{1,low?.24f:.04f,.16f}),.80f));
     zturn(pose,ZD_SKULL,ZD_LOOK,turnTo(a,b));
     pose.d[ZD_SKULL]=norm(pose.d[ZD_SKULL]+pose.d[ZD_CHEST]*.9f);
     k=zbones(pose,c.shW);
     Zed z;z.kind=c.kind;z.gone=low?((1<<ZP_LEGL)|(1<<ZP_LEGR)):0;ZBody B{};B.cast=slot;
     ZTask task{};task.h=&c.lod[0];task.mask=zmask(z,B);mat4 mats[ZB_N];zmats(c,k,c.open,1,mats);zbuild(task,mats,mesh);
     for(int i=0;i<3;i++){tri[i]=int(c.lod[i].i.size()/3);nv[i]=int(c.lod[i].v.size());}
   }else{
     if(StreetCast::occupied(l)||l.bag==2||l.bag==3)n.kit|=KT_LEFT;
     k=personSkel(n,l,snap);
#ifndef OLD_SKIN
     id=l.skinID;style=l.style%3;aug=npcAug(l);
#endif
     gShelf.world=nullptr;gActorView.active=false;gShelf.clock++;gLensZoom=1;
     for(int lod=0;lod<3;lod++){
       actors.clear();MB b(&actors);
       gLens={lod==0?1.f:lod==1?16.f:55.f,1.4f,0};
       Outfit kit=outfitFor(k,l,lod);drawPerson(b,k,l,lod,neutral,&kit);
       if(l.streetRole)StreetCast::props(b,n,l,k,snap,lod==0);
       tri[lod]=int(actors.i.size()/3);nv[lod]=int(actors.v.size());
     }
   }
   fprintf(stderr,"INFO %s %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %.4f %.4f %.4f %.4f\n",name,seed,id,style,aug,kind,role,l.fem,l.topT,l.streetRole,tri[0],tri[1],tri[2],nv[0],nv[1],nv[2],k.j[J_HEAD].x,k.j[J_HEAD].y,k.j[J_HEAD].z,l.scale);fflush(stderr);
   for(int portrait=0;portrait<2;portrait++){
     View v{};v.shot=7200+(++serial);v.fov=portrait?.365f:.503f;
     const float stature=group==5?1.f:l.scale;
     v.at=portrait?k.j[J_HEAD]+vec3{0,-.061f,0}:vec3{0,low?.27f:group==5?.84f:.94f*stature,0};
     float angle=portrait?.37f:.57f;
     v.eye=v.at+vec3{cosf(angle),portrait?(low?.54f:group==5?.015f:.024f):low?.42f:.084f,sinf(angle)}*(portrait?(group==5?2.05f:1.82f):(low?4.12f:4.17f*stature));
     for(int f=0;f<3;f++){
       R.insts.clear();R.lights.clear();R.indoor=true;R.nearZ=.06f;R.statics.clear();R.glassy.clear();R.fades.clear();R.parts.clear();R.house();
       actors.clear();MB b(&actors);
       gLens=v.eye;gWatch=v.eye;gLensZoom=tanf(v.fov*.5f)/tanf(.5f);gShelf.clock++;
       gShelf.world=&actors;gActorView.begin(v);
       b.st=S(0x353d49,M_PLAIN,.82f);b.box({0,-.055f,0},{9,.05f,9});
       b.st=S(0x404f5e,M_PLAIN,.96f);b.box({-3.1f,2,0},{.1f,6,9});b.box({0,2,-4.1f},{9,6,.1f});
       R.light({1.3f,.62f,.35f},{.93f,.81f,.78f},3.45f);
       R.light({1.82f,2.52f,-1.03f},{3.15f,2.66f,2.38f},5);
       R.light({1.3f,1.7f,1.8f},{1.37f,1.78f,2.2f},4.4f);
       R.light({-1.6f,2.1f,1.24f},{1.6f,3.8f,4.7f},4.6f);
       R.light({-1.32f,1.3f,-1.3f},{2.1f,1.3f,.93f},4.5f);
       if(group==5)R.inst(&mesh,mTrans({0,0,0}));
       else{
          Outfit kit=outfitFor(k,l,0);drawPerson(b,k,l,0,neutral,&kit);
          if(l.streetRole)StreetCast::props(b,n,l,k,snap,true);
       }
       gShelf.world=nullptr;gActorView.active=false;
       R.movers(actors);R.render(v,{0,1,0},dest.fb,w,h);
     }
     glBindFramebuffer(GL_FRAMEBUFFER,dest.fb);glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,image.data());
     char path[128];snprintf(path,sizeof(path),"%s-%d.rgba",name,portrait);FILE* file=fopen(path,"wb");if(!file)std::_Exit(85);
     fwrite(image.data(),1,image.size(),file);fclose(file);
     if(auto e=glGetError()){fprintf(stderr,"GL ERROR %d\n",e);std::_Exit(88);}
   }
 }
 std::_Exit(0);
}