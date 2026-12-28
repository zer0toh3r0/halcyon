// Included inside NW::Beat. One arrestable fall per subject, detached from
// the lethal hit system and from the finite crowd pool of rigid bodies.
namespace Spear {
constexpr float recover=.82f, land=.43f;
static vec3 sideOf(vec3 f){return cross(f,up);}
static void arm(Skel &k,int q,vec3 hand,vec3 pole,vec3 palm){
 auto j=k.j;int a=q?J_SHR:J_SHL;
 float sc=clampf(len(j[J_NECK]-j[J_PELVIS])/.529f,.85f,1.14f);
 j[a+2]=j[a]+slower(hand-j[a],.542f*sc);
 j[a+1]=ik2(j[a],j[a+2],UARM*sc,FARM*sc,pole);
 j[q?J_PMR:J_PML]=j[a+2]+palm*(.071f*sc);
}
// Fold the knees under the hips first. Cuffed hands are in the spine's
// local frame so they stay behind the back even during the assisted rise.
static Skel prone(vec3 p,float yaw,const Look &l,float cuff,float down=1.f){
 vec3 f=yawDir(yaw),r=sideOf(f);
 float sc=l.scale;
 float kneel=smooth(0,.60f,down),flatness=smooth(.22f,1,down);
 float pitch=.27f*kneel+1.30f*flatness;
 vec3 spine=f*sinf(pitch)+up*cosf(pitch),front=f*cosf(pitch)-up*sinf(pitch);
 Skel k=walkSkel(p,yaw,0,0,0,0,false,l,7);auto j=k.j;
 vec3 base=p+up*((.947f-.45f*kneel-.345f*flatness)*sc);
 j[J_PELVIS]=base;
 j[J_CHEST]=base+spine*(.36f*sc);j[J_NECK]=base+spine*(.534f*sc);
 j[J_HEAD]=base+(spine*.663f+front*.016f)*sc;
 j[J_LOOK]=j[J_HEAD]+norm(front*(1-.82f*flatness)+r*(.94f*flatness)+spine*.07f)*(.18f*sc);
 for(int q=0;q<2;q++){
   vec3 out=q?r:-r;int hip=q?J_HIPR:J_HIPL,sole=q?J_SOR:J_SOL,toe=q?J_TOER:J_TOEL;
   j[q?J_SHR:J_SHL]=base+(spine*.446f+out*(l.fem?.158f:.184f))*sc;
   j[hip]=base+out*(.105f*sc);
   float trail=lerpM(q?-.033f:.042f,-.328f,kneel);
   vec3 ankle=p+(out*(.118f+.096f*down)+f*lerpM(trail,q?-.821f:-.79f,flatness)+up*(.082f+.035f*down))*sc;
   j[hip+2]=ankle;
   j[hip+1]=ik2(j[hip],ankle,THIGH*sc,SHIN*sc,front+out*(.16f+.64f*flatness));
   j[hip+1].y=std::max(j[hip+1].y,p.y+.078f*sc);
   vec3 soleDir=norm(up*(1-kneel)-f*kneel);
   j[sole]=ankle-soleDir*(.081f*sc);
   j[toe]=ankle+norm(f*(1-2*down)-up*(.46f*kneel)+out*(.31f*down))*(.15f*sc);
   j[toe].y=std::max(j[toe].y,p.y+.046f*sc);
   vec3 brace=base+(spine*(q?.638f:.562f)+out*.305f+front*.081f)*sc;
   vec3 back=base+(spine*.148f+out*.067f-front*.217f)*sc;
   vec3 hand=lerpM(brace,back,cuff)+out*(.156f*sinf(cuff*PI)*sc);
   arm(k,q,hand,out-front*(.13f+.54f*cuff)-spine*.55f,norm(lerpM(spine,-spine*.71f-out*.24f,cuff)));
 }
 return k;
}
struct Fall {
 bool active=false,buffer=false;
 float t=0,dist=0;
 vec3 f{},start{},end{};
 Ragdoll rag{};
 void begin(vec3 p,vec3 dir,const Look &l){
   active=true;start=end=p;f=dir;
   // Sweep the body width at knee and chest height. A wall or vehicle
   // along the run redirects the landing, a kerb shortens the slide.
   float best=-1e6f;
   for(float angle:{0.f,.67f,-.67f,1.32f,-1.32f,1.83f,-1.83f,2.52f,-2.52f,PI}){
     vec3 axis=turned(dir,angle),right=sideOf(axis);
     float reach=2.24f;
     for(float side:{-.26f,0.f,.26f})for(float y:{.25f,1.02f}){
       vec3 o=p+right*side+up*y;
       reach=std::min({reach,W.ray(o,axis,2.24f,true),carsRay(o,axis,2.24f,nullptr)});
     }
     float room=reach-.88f*l.scale;
     float travel=clampf(room,0.f,1.28f);
     vec3 to=p+axis*travel;
     to.y=W.ground(to.x,to.z,p.y+.4f).y;
     if(fabsf(to.y-p.y)>.28f||Life::blocked(to,.25f)||to.y<waterY(to.x,to.z)-.04f)continue;
     float score=room-.46f*fabsf(angle);
     if(score>best){best=score;f=axis;end=to;dist=travel;}
     if(travel>=1.24f)break;
   }
   Skel k=walkSkel(p,heading(f),0,0,0,0,false,l,7);
   // The normal Verlet solver retains floor, vehicle, joint and wall
   // constraints, with enough initial torque for the feet to kick up.
   rag.start(k,f*(dist*2.37f)+up*.32f,-sideOf(f)*3.94f,-1,1.f/120,true);
   rag.hit(k.j[J_CHEST],f*(dist*.97f)-up*.58f);
   noiseAt(SX_PUNCH,p+up*.9f,.61f,.80f);
   player.shake=std::max(player.shake,.10f);
 }
 void step(float dt,vec3 &p,float &yaw){
   if(!active)return;
   float before=t;t=std::min(2.4f,t+dt);
   while(rag.t<std::min(t,.59f))rag.step(1.f/120);
   float u=sat(t/.515f);
   p=lerpM(start,end,u*(1.85f-.85f*u));yaw=heading(f);
   if(before<land&&t>=land){
     noiseAt(SX_LAND,p,.79f,.76f);noiseAt(SX_SHUFFLE,p,.48f,.78f);
     player.shake=std::max(player.shake,.17f);
   }
 }
 Skel body(vec3 p,const Look &l,float cuff)const{
   auto pose=prone(p,heading(f),l,cuff);
   if(t>=.59f)return pose;
   // The torso is driven into the pavement. Limbs trail freely until
   // the impact dissipates and the palms settle beside the head.
   auto k=rag.raw();auto j=k.j;
   float theta=smooth(-.04f,.46f,t)*1.57f;
   vec3 axis=f*sinf(theta)+up*cosf(theta);
   vec3 root=p+up*((.95f-.797f*sat(t*t/(land*land)))*l.scale);
   vec3 diff=slower(root-j[J_PELVIS],.75f)*smooth(0,.30f,t);
   for(int a=0;a<J_SOL;a++)j[a]+=diff;
   for(int a:{J_CHEST,J_NECK,J_HEAD,J_LOOK,J_SHL,J_SHR}){
     float d=dot(pose.j[a]-pose.j[J_PELVIS],f);
     vec3 desired=root+axis*d+sideOf(f)*dot(pose.j[a]-pose.j[J_PELVIS],sideOf(f));
     j[a]=lerpM(j[a],desired,.51f*smooth(0,.24f,t));
   }
   for(int q=0;q<2;q++){
     vec3 out=sideOf(f)*(q?1.f:-1.f);
     j[q?J_PMR:J_PML]=j[q?J_HAR:J_HAL]+(axis+out*.12f)*.07f;
     j[q?J_SOR:J_SOL]=j[q?J_ANR:J_ANL]-up*.068f;
   }
   for(int a=0;a<J_N;a++)j[a].y=std::max(j[a].y,p.y+.045f);
   return blendSkel(k,pose,smooth(.225f,.565f,t));
 }
};
// End the dive beside the legs, leaving a clear path for the get-up.
static vec3 pinVelocity(vec3 p,const Fall &fall,float dt){
 vec3 goal=p-fall.f*.29f-sideOf(fall.f)*.54f;
 vec3 step=flat(goal-hero.p);
 if(len2(step)<.0004f||!W.clear(hero.p+up*.48f,goal+up*.48f)||
    Life::blocked(goal,.25f)||carsRay(hero.p+up*.46f,norm(step),len(step),nullptr)<len(step))return {};
 return norm(step)*(std::min(len(step)*11.f,2.52f)+17*dt);
}
// The officer drives a shoulder into the waist, head clear of the
// impact line. The forearm posts on the pavement, then knees tuck in.
static void officer(Snap &s,vec3 p,vec3 f,float sc,float u,float wind,float pin,bool search=false){
 auto r=sideOf(f);
 float dive=wind*(1-smooth(.445f,.80f,u));
 float weight=std::max(dive,pin);if(weight<=0)return;
 float air=smooth(-.07f,.23f,u),ground=smooth(.26f,.46f,u);
 auto k=s.sk;auto j=k.j;
 float pitch=lerpM(.92f,1.45f,air)*dive+1.02f*(1-dive);
 auto spine=f*sinf(pitch)+up*cosf(pitch),front=f*cosf(pitch)-up*sinf(pitch);
 vec3 base=lerpM(s.pos+up*.765f-r*.141f,p-f*.456f+up*(.825f-.542f*ground)-r*.185f,air);
 base=lerpM(p-f*.181f-r*.348f+up*.451f,base,dive);
 j[J_PELVIS]=base;j[J_CHEST]=base+spine*.36f;j[J_NECK]=base+spine*.528f;
 j[J_HEAD]=base+spine*.68f-front*.028f-r*(.068f*dive);
 j[J_LOOK]=j[J_HEAD]+norm(front+spine*(.74f*dive)-r*.02f)*.192f;
 for(int q=0;q<2;q++){
   vec3 out=q?r:-r;int a=q?J_SHR:J_SHL,h=q?J_HIPR:J_HIPL;
   j[a]=base+spine*.443f+out*.189f;
   j[h]=base+out*.102f;
   vec3 foot=base+out*.137f-f*(q?.701f:.762f)+up*(q?.16f:.034f);
   vec3 pad=p-r*.338f+out*.173f-f*(q?.51f:.562f)+up*.105f;
   vec3 an=lerpM(lerpM(s.sk.j[h+2],foot,air),pad,smooth(.325f,.65f,u));
   j[h+2]=an;j[h+1]=ik2(j[h],an,THIGH,SHIN,front+out*.33f);
   j[h+1].y=std::max(p.y+.084f,j[h+1].y);
   j[q?J_SOR:J_SOL]=an-up*.072f;
   j[q?J_TOER:J_TOEL]=lerpM(s.sk.j[q?J_TOER:J_TOEL],an-f*.133f-up*.061f,air);
   vec3 wrap=p+(f*.101f+up*(1.037f-.76f*ground)+out*.225f)*sc;
   if(!q)wrap=lerpM(wrap,p-r*.508f+up*.078f+f*.115f,smooth(.145f,.404f,u));
   vec3 lock=p+(f*(q?.131f:.214f)+up*.36f+out*.074f)*sc;
   if(search)lock+=f*(q?.163f:-.17f)-up*.075f+out*.121f;
   vec3 wrist=lerpM(lock,wrap,dive);
   arm(k,q,wrist,out*.92f-spine*.64f-front*.34f,norm(wrist-j[a]));
 }
 s.sk=blendSkel(s.sk,k,weight);
}
}
