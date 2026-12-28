namespace NW {
// One resident interior, built only at a change of address. Wall and prop
// bounds are shared by the over-shoulder camera and the walking controller.
static constexpr const char *house[]={"CENTRAL COMMAND","VICE AND NIGHTLIFE","LOST PROPERTY","HEAVY RESPONSE","COMMUNITY DESK","DIGITAL FORENSICS","RANGER POST","HARBOUR OFFICE","LOCK CONTROL","TRAFFIC CONTROL","FIRE AND RESCUE","FLOOD RESCUE","PUBLIC RECORDS","FORTIFIED OUTPOST","RIDGE STREET","NITE OWL","IN MEMORIAM","MOTOR POOL"};
static constexpr unsigned neon[]={0xffc666,0xff558d,0x39ecca,0xff7624,0xffb378,0x77edff,0xa9ff6c,0xffb933,0x48f8ea,0xff4933,0xff8521,0xfeda54,0xecc185,0xff4a31,0xec252c,0x60efca,0xdac6a0,0x46c9ff};
struct PrecinctSet : RoomArt {
 int code=-1;
 bool office=false;
 float wide=9,high=5;
 void sign(vec3 p,const char *s,float h,unsigned c=0xe6f6ff){Bay::lettering(m,s,p,h,emit(c,.52f),.018f);}
 void trim(vec3 p,vec3 r,unsigned c){box(p,r,emit(c,.7f));}
 void shield(vec3 p,float k){
   auto v=[&](float x,float y){return p+vec3{k*x,k*y,0};};
   for(float s:{-1.f,1.f}){
    rod(v(0,-1),v(s*.7f,-.35f),k*.065f,brass);
    rod(v(s*.7f,-.35f),v(s*.83f,.77f),k*.065f,brass);
    rod(v(s*.83f,.77f),v(0,1),k*.065f,brass);
    for(int j=0;j<2;j++)rod(v(0,.14f-j*.44f),v(.46f*s,.48f-j*.44f),.081f*k,emit(0x71edff));
   }
 }
#include "StationFit.inc"
 void console(vec3 p,unsigned c,float s=1){display(p,s,c);}
 void chair(vec3 p,unsigned hue=0x323642){
   auto f=soft(hue);
   round(p+vec3{0,.23f,0},.2f,.052f,chrome);
   box(p+vec3{0,.46f,0},{.35f,.078f,.33f},f,.07f);
   box(p+vec3{0,.83f,-.31f},{.345f,.38f,.06f},f,.056f);
   for(float a:{-1.f,1.f}){
     rod(p+vec3{a*.29f,.42f,0},p+vec3{a*.29f,.71f,0},.025f,chrome);
     box(p+vec3{a*.31f,.71f,0},{.052f,.025f,.22f},black,.02f);
   }
   for(int j=0;j<5;j++){vec3 q=p+yawDir(TAU*j/5)*.32f;rod(p+vec3{0,.14f,0},q+vec3{0,.09f,0},.021f,chrome);round(q+vec3{0,.048f,0},.045f,.055f,black);}
   block(p.x,p.z,.37f,.37f);
 }
 void keepsakes(vec3 p){
   // Weathered service book, loose pages, red bookmark and hand annotations.
   // Front of the desk faces +Z. Leave the badge clear of the book's spine.
   box(p,{.185f,.018f,.231f},plank(0x56352a),.012f);
   for(int i=0;i<5;i++)
     box(p+vec3{.001f*i,.021f+.004f*i,.001f*i},{.177f,.002f,.217f},soft(i&1?0xcbb387:0xffe6bc));
   for(int i=-5;i<=5;i++){
     auto a=p+vec3{-.171f,.022f,i*.038f};
     arc(a,{.028f,0,0},{0,.031f,0},.004f,brass,PI,12);
   }
   for(int j=0;j<13;j++){
     float z=-.174f+j*.028f;
     box(p+vec3{.018f,.042f,z},{.132f,.0009f,.0006f},soft(0x8e8982));
     if(j%4==3)continue;
     int count=rng.i(8)+8;
     for(int k=0;k<count;k++){
       auto a=p+vec3{-.112f+.015f*k,.043f,z-.006f};
       rod(a,a+vec3{.010f,.0002f,rng.r(-.004f,.007f)},.0013f,j%4?soft(0x293449):soft(0x9b4935),5);
     }
   }
   box(p+vec3{.089f,.031f,.226f},{.011f,.002f,.07f},soft(0x9b372b));
   rod(p+vec3{.19f,.011f,.158f},p+vec3{.241f,.011f,-.163f},.011f,black);
   rod(p+vec3{.19f,.011f,.158f},p+vec3{.188f,.011f,.181f},.008f,brass);
   const vec3 b=p+vec3{.404f,.039f,0};
   box(b-vec3{0,.032f,0},{.137f,.022f,.183f},plank(0x53342c),.017f);
   box(b-vec3{0,.012f,0},{.129f,.011f,.176f},soft(0x1a2532),.009f);
   // The enamel shield and nested chevrons repeat Calder's service badge.
   vec3 path[]={{0,0,-.116f},{.096f,0,-.092f},{.078f,0,.033f},{0,0,.102f},
                {-.078f,0,.033f},{-.096f,0,-.092f}};
   for(int layer=0;layer<3;layer++){
     auto c=b+vec3{0,.006f*layer,0};
     float k=1.f-layer*.085f;
     for(int j=0;j<6;j++){
       auto a=c+path[j]*k,t=c+path[(j+1)%6]*k;
       m.st=layer==1?alloy(0x17406b,.55f):layer==0?brass:soft(0x172b44);
       auto idx=m.vert(c,{0,1,0},{0,0});m.vert(t,{0,1,0},{0,0});m.vert(a,{0,1,0},{0,0});m.tri(idx,idx+1,idx+2);
       rod(a,t,layer?.003f:.006f,brass,8);
     }
   }
   for(float s:{-1.f,1.f})for(float z:{.009f,.041f})
     rod(b+vec3{0,.016f,z},b+vec3{s*.048f,.016f,z-.028f},.007f,brass);
   round(b+vec3{0,.018f,-.046f},.005f,.017f,brass);
   box(b+vec3{0,.009f,.131f},{.069f,.007f,.019f},brass,.004f);
   for(int i=0;i<8;i++)box(b+vec3{-.048f+.014f*i,.017f,.131f},{.003f,.001f,.009f},black);
   light(b+vec3{-.18f,.61f,.07f},0xffd69a,.41f,1.35f,{},0);
 }
 void counter(){
   // Nite Owl. A worn Formica bar, ribbed chrome edge and pull-up stools.
   box({0,.51f,-4.16f},{3.29f,.51f,.46f},soft(0x782531),.12f);
   box({0,1.02f,-4.16f},{3.53f,.069f,.612f},S(0xe4c49e,M_TERRAZZO,.5f),.055f);
   block(0,-4.16f,3.54f,.62f);
   for(float y:{.25f,.31f,.968f,1.03f})
     rod({-3.46f,y,y>.8f?-3.55f:-3.69f},{3.46f,y,y>.8f?-3.55f:-3.69f},.017f,chrome);
   for(int i=-3;i<3;i++){
     vec3 p{i+.5f,0,-3.f};block(p.x,p.z,.305f,.305f);
     round(p+vec3{0,.04f,0},.037f,.28f,chrome);
     round(p+vec3{0,.39f,0},.37f,.052f,chrome);
     round(p+vec3{0,.732f,0},.038f,.263f,brass);
     round(p+vec3{0,.818f,0},.067f,.272f,soft(0xb34536));
     arc(p+vec3{0,.283f,0},{.208f,0,0},{0,0,.208f},.02f,chrome);
     p.z=-3.96f;p.y=1.1f;
     round(p,.014f,.185f,soft(0xfdeac6));
     round(p+vec3{0,.095f,0},.088f,.084f,soft(0xefdcbf));
     round(p+vec3{0,.184f,0},.003f,.072f,soft(0x412319));
     arc(p+vec3{.099f,.102f,0},{.049f,0,0},{0,.052f,0},.012f,soft(0xfdeac6));
     for(int j=0;j<2;j++){
       vec3 bottle=p+vec3{.28f+.126f*j,.1f,-.34f};
       round(bottle,.113f,.048f,soft(j?0xcd3c21:0xf9bc25));
       round(bottle+vec3{0,.142f,0},.033f,.022f,soft(0xe9e9d9));
     }
   }
   for(int i=-2;i<=2;i++){
     float x=i*1.35f;
     box({x,2.22f,-7.21f},{.636f,.415f,.063f},soft(0x122431));
     const char *names[]={"TOAST","PIE","COFFEE","SODA","EGGS"};
     sign({x,2.35f,-7.13f},names[i+2],.164f,0xffdc92);
     sign({x,2.07f,-7.13f},i==0?"OPEN 24H":"NITE OWL",.112f,key);
   }
   box({0,.67f,-6.59f},{4.61f,.67f,.42f},S(0xacdecd,M_TILE,.54f));block(0,-6.59f,4.61f,.44f);
   for(int j=-4;j<=4;j++)for(int k=0;k<(j*j%4+3);k++)
     round({float(j),1.35f+.031f*k,-6.58f},.013f,.238f,soft(0xe4d6be));
 }
 void desk(float x,float z,int n,bool wood=false){
   float w=n*.87f;
   vec3 p{x,0,z};
   auto table=wood?plank(0x7e4734):alloy(0x384459);
   box({x,.49f,z},{w-.12f,.46f,.46f},black,.056f);
   box({x,.55f,z+.46f},{w-.14f,.34f,.018f},table);
   box({x,.979f,z},{w,.062f,.58f},table,.042f);
   trim({x,.868f,z+.47f},{w-.15f,.012f,.02f},key);
   block(x,z,w,.59f);
   shield({x,.548f,z+.512f},.207f);
   cladding(x,z,w,wood);
   for(int i=0;i<n;i++){
     float a=x+(i-(n-1)*.5f)*1.71f;
     if(!wood||i==0){
      rod({a,1.04f,z},{a,1.47f,z},.046f,chrome);
      console({a,1.53f,z},i%2?key:accent);
      box({a,1.067f,z+.34f},{.34f,.017f,.112f},black,.013f);
      for(int j=0;j<12;j++)for(int k=0;k<4;k++)box({a-.30f+j*.054f,1.09f,z+.27f+k*.047f},{.024f,.005f,.018f},dark);
     }
     if(wood&&office&&n==3&&x==0&&i==n-1)keepsakes({1.313f,1.06f,z+.246f});
     else {
       round({a+.61f,1.15f,z+.28f},.112f,.073f,soft(0xe3ccac));
       round({a+.61f,1.267f,z+.28f},.013f,.079f,black);
       for(int j=0;j<4;j++)box({a-.608f,1.053f+j*.012f,z+.23f+j*.009f},{.128f,.005f,.175f},soft(j==3?0xb47234:0xbab7a8));
     }
   }
 }
 void locker(float x,float z,int n){
   block(x,z,.37f*n,.425f);
   for(int i=0;i<n;i++){
     float a=x+(i-(n-1)*.5f)*.739f;
     box({a,1.31f,z},{.369f,1.31f,.416f},black);
     box({a,1.34f,z+.43f},{.348f,1.237f,.035f},alloy(i%3?0x33536a:0x404963),.024f);
     for(float y:{.36f,2.1f})for(int j=0;j<5;j++)box({a,y+.043f*j,z+.47f},{.174f,.011f,.008f},black);
     box({a+.234f,1.32f,z+.48f},{.045f,.149f,.043f},chrome,.016f);
     trim({a+.234f,1.39f,z+.528f},{.025f,.019f,.004f},key);
     sign({a,1.76f,z+.482f},fmt("%02d",i+11).c_str(),.118f);
   }
 }
 void files(float x,float z,int n,bool books){
   float w=.78f*n;block(x,z,w,.41f);
   for(int i=0;i<=n;i++)box({x-w+i*1.56f,1.66f,z},{.042f,1.66f,.37f},dark);
   for(int j=0;j<=5;j++){
     float y=.11f+j*.625f;
     box({x,y,z},{w,.035f,.376f},books?plank(0x704128):chrome);
     if(j==5)break;
     for(int k=0;k<n*(books?9:3);k++){
       float ww=books?.084f:.255f,q=x-w+ww+(k+.04f)*ww*2.03f,hw=books?rng.r(.162f,.257f):.196f;
       auto skin=books?plank(k%4==0?0xab5a43:k%3==0?0x556460:0x7f5b42):alloy(k%5?0x4c5c6e:0x9b7236);
       box({q,y+.038f+hw,z},{ww-.008f,hw,.317f},skin,.012f);
       box({q,y+.075f+hw,z+.322f},{ww*.57f,.033f,.006f},soft(0xe6d6ad));
       if(!books)trim({q,y+.16f,z+.33f},{.057f,.01f,.006f},key);
     }
   }
 }
 void pipeBay(float x,float z,int count){
   for(int j=0;j<count;j++){
     vec3 a{x+j*.44f,.14f,z};rod(a,a+vec3{0,high-.19f,0},.165f,j%2?chrome:alloy(0x754438),18);
     for(float y:{.58f,1.23f,2.8f,3.98f})round(a+vec3{0,y,0},.036f,.203f,brass);
     arc(a+vec3{0,1.62f,.32f},{.183f,0,0},{0,.183f,0},.018f,alloy(0xf13e21));
     rod(a+vec3{0,1.62f,0},a+vec3{0,1.62f,.34f},.036f,black);
   }
   block(x+.22f*(count-1),z,.22f*count,.59f);
 }
 void planning(float x,float z,float r){
   block(x,z,r,r);round({x,.51f,z},.51f,r*.67f,black);round({x,.995f,z},.078f,r,chrome,48);
   round({x,1.083f,z},.021f,r*.917f,alloy(0x113558),48);
   cityTable(x,z,r);
 }
 void wing(float x,float z,const char *name,int seats){
   desk(x,z,seats,true);for(int i=0;i<seats;i++)chair({x+1.23f*(i-(seats-1)*.5f),0,z-1.11f});
   for(float d:{-1.f,1.f}){
     float a=x+d*(.89f*seats+.26f);
     box({a,1.9f,z-1},{.055f,1.9f,1.64f},alloy(0x29354a));
     trim({a,1.93f,z+.65f},{.018f,1.84f,.015f},key);
     block(a,z-1,.06f,1.64f);
   }
   sign({x,2.978f,z+.22f},name,.197f);
   box({x,2.98f,z+.164f},{seats*.87f,.225f,.042f},S(0x111823,M_PLAIN,.98f));
 }
 // Each precinct has a different construction rhythm. Rigging and lamps
 // are fixed above the walking volume, and equipment sits inside wall bays.
 void canopy(int d){
   static constexpr unsigned lamp[]={0xffddaa,0xe6b3db,0xb7e6d9,0xffd29a,0xffdfb8,0xc0eaff,0xffe6b5,
     0xb5e1fc,0x93d8e5,0xaed3ea,0xffc19b,0xffe3ab,0xffdea6,0xc3cfbe,0xbdc7d7,0xffd692,0xffdaa4,0xb5cded};
   unsigned c=lamp[d];
   auto felt=soft(0x161e28),casing=alloy(0x394751,.65f),oak=plank(0x794a32);
   float h=high-.07f;
   auto bulb=[&](vec3 p,float r,bool domed){
     rod(p,{p.x,h,p.z},.017f,felt);
     round(p,.064f,r*.27f,brass);
     oval(p-vec3{0,.17f,0},{r*.72f,.156f,r*.72f},emit(c,.436f),20);
     if(domed)oval(p-vec3{0,.073f,0},{r,.142f,r},casing,24);
     else round(p-vec3{0,.18f,0},.164f,r,emit(c,.33f));
     arc(p-vec3{0,.194f,0},{r,0,0},{0,0,r},.022f,brass);
   };
   if(d==0||d==4||d==12||d==16){
     // Timber coffers at Central, acoustic rafts in Community, high
     // hanging lights between the library arches, votive ring at the vault.
     for(int j=-4;j<=4;j++){
       if(d==4){
         for(int k=-3;k<=3;k++){
           box({k*2.15f,h-.071f,j*1.72f},{.98f,.122f,.676f},soft((j+k)%3?0x7d4835:0xb37752),.062f);
         }
       }else box({0,h-.049f,j*1.82f},{wide,.12f,.079f},d==16?felt:oak);
     }
     if(d!=4)for(int j=-4;j<=4;j++)box({j*wide*.225f,h-.012f,0},{.071f,.098f,7.77f},d==16?felt:oak);
     if(d==0||d==16){
       for(float r:{2.77f,3.04f,3.17f}){
         arc({0,h-.85f,0},{r,0,0},{0,0,r},.041f,r==3.04f?brass:emit(c,.51f),TAU,92);
       }
       for(int i=0;i<12;i++){
         vec3 p=yawDir(i*TAU/12)*3.04f;
         rod(p+vec3{0,h-.85f,0},p+vec3{0,h,0},.014f,brass);
       }
     }else for(int i=-2;i<=2;i++)for(float a:{-1.f,1.f})
       bulb({a*(d==4?3.2f:1.75f),h-(d==4?.923f:.691f),3*i+.71f},d==4?.35f:.23f,d==12);
   }else if(d==1||d==15){
     for(int i=-20;i<=20;i++){
       box({i*.36f,h-.11f,0},{.064f,.17f,7.72f},plank(d==1?0x442532:0x723a2b));
       if(abs(i)%8==4)box({i*.36f,h-.285f,0},{.018f,.012f,7.62f},emit(i<0?key:c,.37f));
     }
     if(d==15)for(int j=-2;j<=2;j++)bulb({j*1.36f,3.17f,-4.18f},.39f,true);
     else for(float x:{-2.7f,2.7f})for(float y:{h-.59f,h-.53f}){
       rod({x,y,-3.43f},{x,y,4.2f},.021f,emit(y<h-.56f?0x65dcee:0xf981a3,.24f));
     }
   }else if(d==2||d==5||d==8){
     // Tagged overhead evidence carrier, optical cable ladders, coolant mains.
     for(float a:{-1.f,1.f}){
       if(d==2){
         float x=a*3.23f;
         box({x,h-.24f,0},{.107f,.19f,7.76f},casing);
         for(int i=-3;i<=3;i++){
           float z=i*2.18f;
           box({x,h-.44f,z},{.266f,.071f,.33f},black,.041f);
           box({x,h-.72f,z},{.292f,.225f,.322f},alloy(i%3?0x406562:0xa26631,.59f),.041f);
           trim({x,h-.74f,z+.327f},{.149f,.03f,.006f},key);
           sign({x,h-.61f,z+.331f},fmt("%02d",i+(a>0?16:9)).c_str(),.107f);
         }
       }else{
         for(int j=0;j<(d==5?8:4);j++){
           float x=a*(d==5?1.31f+j*.244f:2.22f+j*.451f),y=h-.31f;
           rod({x,y,-7.76f},{x,y,7.76f},d==5?.047f:.185f,j%2?casing:d==5?emit(key,.28f):alloy(0x1d6e74,.46f),14);
           if(d==8)for(int k=-3;k<=3;k++)rod({x,y,k*2.3f-.056f},{x,y,k*2.3f+.056f},.213f,brass,18);
         }
         for(int i=-5;i<=5;i++)box({a*(d==5?2.16f:2.91f),h-(d==5?.41f:.58f),1.45f*i},{1.17f,.051f,.042f},casing);
       }
       for(int j=-2;j<=2;j++)bulb({a*(d==2?1.17f:d==5?4.13f:1.33f),high-.53f,j*3.15f},d==5?.18f:.34f,true);
     }
   }else if(d==6||d==7||d==11){
     // Stained greenhouse skylights and the ribbed ship hulls of the harbour.
     for(int i=-5;i<=5;i++){
       box({i*1.28f,h,0},{.594f,.049f,7.78f},d==6?emit(i%3?0x4c8374:0x678e70,.17f):d==7?plank(0x744736):felt);
       if(i%2==0)box({i*1.28f+.642f,h-.044f,0},{.032f,.037f,7.74f},emit(c,.275f));
     }
     if(d!=6)for(int j=-3;j<=3;j++){
       arc({0,h-2.46f,2.23f*j},{wide-.17f,0,0},{0,2.21f,0},.115f,d==7?oak:casing,PI);
       if(j%2==0)bulb({0,h-.66f,j*2.23f},.342f,true);
     }
     if(d==11)for(float a:{-1.f,1.f}){
       // Twin rescue floats strapped underneath the hoist.
       float x=a*4.85f;
       oval({x,h-.87f,.1f},{.41f,.319f,3.54f},alloy(0xd56326,.41f),30);
       for(float z:{-1.6f,1.6f}){
         arc({x,h-.87f,z},{.442f,0,0},{0,.351f,0},.055f,felt);
         rod({x,h,z},{x,h-.63f,z},.061f,chrome);
       }
     }
   }else if(d==9||d==13){
     for(int j=-4;j<=4;j++){
       float z=j*1.72f;
       box({0,h-.14f,z},{wide,.184f,.206f},alloy(d==9?0x263344:0x323837,.66f));
       for(float a:{-1.f,1.f}){
         box({a*(d==9?2.97f:4.7f),h-.344f,z},{d==9?1.64f:.77f,.022f,.036f},emit(j%2?c:key,.44f));
         if(d==13)rod({a*(wide-.19f),h-1.16f,z},{a*3.24f,h-.12f,z},.14f,casing);
       }
     }
     if(d==9)for(float x:{-1.35f,1.35f}){
       box({x,h-.43f,0},{.12f,.053f,7.76f},felt);
       for(int i=-9;i<=9;i++)trim({x,h-.5f,i*.797f},{.037f,.009f,.201f},0xffbd63);
     }
   }else{
     // Exposed steel lattice, suspended work lights and the motor pool crane.
     for(int j=-2;j<=2;j++){
       float z=j*3.19f;
       for(float y:{h-.052f,h-.59f})box({0,y,z},{wide,.064f,.083f},casing);
       for(int i=-8;i<8;i++){
         float step=wide/8;
         rod({i*step,h-(i%2?.052f:.59f),z},{(i+1)*step,h-(i%2?.59f:.052f),z},.036f,casing);
       }
       for(float a:{-1.f,1.f})bulb({a*3.15f,h-.72f,z},.43f,true);
     }
     if(d==3||d==17){
       for(float a:{-1.f,1.f})box({a*2.12f,h-.87f,0},{.125f,.146f,7.77f},alloy(0xbe661a,.43f));
       box({0,h-1.11f,-2.16f},{2.32f,.137f,.24f},alloy(0xa56627,.54f));
       for(int i=-7;i<=7;i++)rod({i*.28f,h-1.185f,-1.91f},{i*.28f+.12f,h-1.021f,-1.91f},.035f,felt);
       for(float x:{-.086f,.086f})rod({x,h-1.14f,-2.19f},{x,h-1.78f,-2.19f},.017f,chrome);
       arc({0,h-1.91f,-2.19f},{.154f,0,0},{0,.144f,0},.047f,brass,PI*1.8f);
     }
   }
   for(float a:{-1.f,1.f}){
     light({a*3.13f,high-.88f,.1f},c,d==16?4.8f:d==5?7.8f:6.8f,9.3f,{0,0,4},.063f);
     light({a*(wide-.77f),2.67f,.53f},d==1&&a<0?accent:key,5.75f,6.6f,{0,0,4},.095f);
   }
   light({0,3.08f,-4.12f},key,3.37f,5.3f,{2.64f,0,0},.038f);
   light({0,2.95f,5.17f},c,4.27f,6,{3,0,0},.049f);
 }
 void bay(int d,float s,float z,int i){
   const float x=s*(wide-.132f);
   auto at=[&](float a,float y,float t){return vec3{x-s*a,y,z+t};};
   auto surround=S(0x293848,M_PLAIN,.82f);
   if(d==7||d==11||d==8){
     // Thick bolted portholes, a hydraulic depth gauge at Lock Control.
     box(at(0,2.1f,0),{.056f,1.81f,1.023f},alloy(d==11?0x566744:0x27485c,.63f));
     float radius=d==8?.54f:.774f;
     rod(at(.06f,2.41f,0),at(.094f,2.41f,0),radius,d==8?soft(0xc8ccb6):S(0x0d334b,M_PLAIN,.58f,.158f),44);
     arc(at(.111f,2.41f,0),{0,radius,0},{0,0,radius},.073f,d==7?brass:dark,TAU,52);
     for(int j=0;j<12;j++){
       float a=j*TAU/12;
       vec3 arm{0,cosf(a),sinf(a)};
       if(d==8)rod(at(.104f,2.41f,0)+arm*.34f,at(.104f,2.41f,0)+arm*.444f,.017f,black);
       else rod(at(.138f,2.41f,0)+arm*radius,at(.207f,2.41f,0)+arm*radius,.026f,chrome,6);
     }
     if(d==8)rod(at(.125f,2.41f,0),at(.125f,2.68f,.235f*s),.026f,alloy(0xde321d));
     else for(int j=0;j<5;j++)box(at(.106f,2.355f-.081f*j,.144f*(j-2)),{.004f,.007f,.174f},emit(0x71b4dd,.14f));
   }else if(d==0||d==4||d==12||d==16){
     // Gallery wainscot below the lamps. Community uses woven panels and
     // the memorial uses fluted limestone in place of ornamental wood.
     for(int j=-6;j<=6;j++)
       box(at(.004f,high*.5f,.152f*j),{.06f,high*.5f,.063f},d==16?S(0x33394c,M_STONE,.87f):plank(d==0?0x303344:0x683b25));
     box(at(.083f,.72f,0),{.052f,.58f,1.04f},d==4?soft(0x904932):surround);
     box(at(.144f,1.31f,0),{.041f,.022f,1.042f},brass);
     if(i%2==0){
       box(at(.097f,2.43f,0),{.057f,.684f,.18f},dark,.035f);
       box(at(.18f,2.43f,0),{.039f,.581f,.109f},emit(0xffcc88,.46f),.036f);
       for(float y:{1.86f,2.98f})box(at(.158f,y,0),{.092f,.04f,.179f},brass);
     }
   }else if(d==5||d==2||d==13){
     box(at(.021f,2.12f,0),{.047f,1.79f,1.f},surround);
     for(int j=0;j<(d==5?16:6);j++){
       float y=.52f+(d==5?.211f:.587f)*j;
       box(at(.107f,y,0),{.036f,d==5?.09f:.227f,.934f},d==13?alloy(0x454738,.76f):soft(0x182338));
       if(d==5)for(int k=0;k<8;k++)
         box(at(.154f,y,.816f-.125f*k),{.009f,.018f,.024f},emit((i+j+k)%5?0x4ea2be:0xfabe40,.43f));
       else box(at(.154f,y,.58f),{.016f,.038f,.216f},d==2?soft(0xdac994):dark);
     }
   }else if(d==3||d==10||d==14||d==17){
     if(i%2==0){
       for(float y:{.71f,3.98f})box(at(.043f,y,0),{.066f,.069f,1.02f},surround);
       for(float q:{-.72f,.72f})rod(at(.08f,.75f,q),at(.08f,3.97f,-q),.051f,d==10?brass:dark);
     }else{
       box(at(.061f,2.29f,0),{.062f,1.28f,1.01f},surround);
       for(int j=-5;j<=5;j++)box(at(.16f,2.29f+j*.212f,0),{.05f,.073f,.938f},alloy(0x55616f,.66f));
     }
   }else{
     // Window lights are grouped into distant occupied tower floors.
     box(at(0,2.42f,0),{.041f,1.62f,1.018f},S(0x0b263e,M_PLAIN,.45f,.078f));
     for(int j=0;j<4;j++)for(int k=0;k<10;k++){
       if(rng.i(3)==0)continue;
       box(at(.053f,1.06f+.212f*k,.421f*(j-1.5f)),{.007f,.027f,.127f},emit(j%2?key:accent,.24f));
     }
     for(int j=0;j<7;j++)box(at(.093f,3.16f+j*.117f,0),{.031f,.022f,1.01f},dark);
   }
 }
 void environment(int d){
   bool isWood=d==0||d==12||d==16,works=d==3||d==10||d==13||d==14||d==17;
   wide=d==0||d==17?10.4f:d==14?6.6f:7.6f+(d%3)*.65f;
   high=d==0||d==16?6.7f:works?5.8f:d==1?4.7f:4.4f+(d%4)*.33f;
   key=neon[d];accent=d==1?0x68f7ff:isWood?0xffdda5:works?0xffc572:0x7fd6ff;
   const unsigned brick[]={0x28354a,0x572636,0x236457,0x554843,0x633f36,0xacc4d7,0x254338,0x2d3f60,0x1d5966,0x424957,0x71352c,0x44583d,0x5b4534,0x364442,0x20232b,0x6a2840,0x293142,0x294258};
   auto wall=isWood?plank(brick[d]):S(brick[d],works?M_CORRUGATE:d==1||d==4?M_BRICK:M_CONCRETE,.59f);
   const unsigned stone[]={0x685746,0x453544,0x435355,0x474749,0x776b5a,0x76868b,0x4a6457,
     0x324359,0x334956,0x343b4f,0x4f4140,0x414f55,0x664630,0x363733,0x454954,0x4d4646,0x4a3e34,0x39435a};
   auto floor=isWood?plank(stone[d]):S(stone[d],works?M_STEEL:d==1||d==4||d==6||d==11?M_TERRAZZO:M_STONE,d==1||d==5?.255f:.35f,0,works?.243f:.142f);
   box({0,-.126f,0},{wide,.12f,7.8f},black);
   int cols=works?6:isWood?24:12;float w=wide/cols;
   for(int i=0;i<cols;i++)for(int j=0;j<10;j++){
      auto tile=floor;
      float shade=.976f+.009f*((7*i+11*j+i*j)%7);
      if(!works&&(i==1||i==cols-2))shade*=.66f;
      tile.col=tile.col*shade;
      tile.rough+=.012f*((13*i+21*j)%5-2);
      box({-wide+(i*2+1)*w,-.04f,(j-4.5f)*1.56f},{w-.004f,.041f,.776f},tile);
   }
   box({0,high+.11f,0},{wide,.11f,7.81f},S(0x171d24,M_PLAIN,.976f));
   canopy(d);
   for(float s:{-1.f,1.f}){
    box({s*(wide+.07f),high*.5f,0},{.07f,high*.5f,7.81f},wall);
    box({0,high*.5f,s*7.89f},{wide,high*.5f,.09f},wall);
    box({s*(wide-.074f),.216f,0},{.087f,.216f,7.81f},black);
    trim({s*(wide-.177f),.284f,0},{.014f,.02f,7.8f},key);
    for(int i=-3;i<=3;i++){
     float z=i*2.26f;
     box({s*(wide-.1f),high*.5f,z},{.16f,high*.5f,.12f},isWood?brass:dark);
     if(d==5||d==9||d==13||d==1)trim({s*(wide-.269f),high*.65f,z},{.018f,high*.226f,.036f},i%3?accent:key);
     if(works)rod({s*(wide-.18f),high-1.46f,z},{s*(wide-1.59f),high-.21f,z},.114f,chrome);
     if(i<3)bay(d,s,z+1.13f,i);
    }
    if(d==3||d==10||d==14||d==17)for(int i=0;i<3;i++)
      rod({s*(wide-1.84f+i*.32f),high-.19f,-7.8f},{s*(wide-1.84f+i*.32f),high-.19f,7.8f},.104f,brass);
    if(d==2||d==3||d==9||d==14||d==17)for(int k=0;k<8;k++)
      box({s*2.26f,.008f,.39f+.93f*k},{.038f,.004f,.289f},S(d==9?0xf0d4a3:key,M_PLAIN,.73f));
    box({s*.72f,1.64f,7.71f},{.71f,1.64f,.062f},dark,.036f);
    trim({s*1.47f,1.63f,7.6f},{.026f,1.63f,.021f},0x53ffb4);
   }
   box({0,high*.5f,-7.61f},{wide*.64f,high*.5f,.17f},S(0x101a28,M_PLAIN,.995f));
   float labelHeight=std::min(high-.84f,4.72f);
   box({0,labelHeight,-7.407f},{wide*.566f,.437f,.028f},S(0x080f19,M_PLAIN,.989f));
   trim({0,labelHeight-.51f,-7.37f},{wide*.566f,.012f,.018f},key);
   sign({0,labelHeight,-7.334f},house[d],.425f,key);
   if(d!=16&&d!=14&&d!=15&&d!=17)shield({0,labelHeight-1.5f,-7.33f},.78f);
 }
 void local(int d){
   switch(d){
   case 0:
    for(int i=-4;i<=4;i++)if(i){console({i*1.117f,2.6f,-7.26f},accent);console({i*1.117f,1.78f,-7.26f},0x77e7ff);}
    if(office){
      desk(0,-4.52f,3,true);chair({0,0,-5.66f},0x724334);chair({2.78f,0,-3.18f});
      planning(-6,-.4f,1.65f);wing(6.7f,-3.65f,"WATCH COMMAND",2);
    }else{
      desk(0,-4.52f,3);chair({0,0,-5.66f});
      wing(6.7f,-3.65f,"PUBLIC INTAKE",2);
      files(-6.43f,-5.31f,3,false);
    }
    for(int s:{-1,1})plant({s*7.f,0,4},1.7f,0x528965);
    break;
   case 1:
    desk(0,-3.45f,3);chair({0,0,-4.87f});locker(-5.72f,-6.84f,5);wing(5.58f,-3.65f,"CAPT MARLOW",2);
    planning(-5.32f,-2.16f,1.42f);sign({-5.3f,2.98f,-4.16f},"BRIEFING",.25f,accent);
    box({-5.3f,2.97f,-4.24f},{1.31f,.28f,.057f},S(0x111823,M_PLAIN,.97f));block(-5.3f,-4.24f,1.31f,.08f);
    for(float side:{-1.f,1.f}){
      for(int j=0;j<3;j++)chair({side*5.8f,0,1+j*.94f},0x782740);
      for(int j=-2;j<3;j++){vec3 p{side*5.2f,3.43f,j*1.9f};
       rod(p,p+vec3{0,1.24f,0},.012f,black);
       oval(p,{.24f,.37f,.24f},emit(key,.48f),20);
       for(int z=-3;z<=3;z++)round(p+vec3{0,.093f*z,0},.009f,.245f-.0095f*z*z,brass);
      }
    }
    plant({3.66f,0,3.5f},1.2f,0x628556);break;
   case 2:
    for(int i=0;i<3;i++)files(-4.99f,-6.4f+i*3.65f,3,false);
    desk(2,-2.8f,3);locker(5.71f,-6.95f,4);
    for(int j=0;j<3;j++)chair({3.6f+.93f*j,0,2.2f},0x177668);break;
   case 3:case 17:
    if(d==3)block(1.53f,-2.89f,2.5f,1.42f);
    pipeBay(-wide+1,-3,6);locker(wide-2.65f,-6.42f,5);
    for(float s:{-1.f,1.f})for(float z:{-3.8f,3.8f}){
      float a=s*5.18f;box({a,2.42f,z},{.2f,2.42f,.27f},alloy(0xb66415));block(a,z,.27f,.32f);
      rod({a,4.72f,0},{a,4.72f,z},.138f,chrome);
      trim({a-s*.21f,2.2f,z},{.02f,1.16f,.034f},key);
      if(z>0)for(int j=0;j<4;j++)round({a-s*1.21f,.164f+.325f*j,z},.16f,.46f,black,32);
      block(a-s*1.21f,3.8f,.55f,.54f);
    }
    desk(0,-6,2);break;
   case 4:
    desk(2.8f,-4.13f,3,true);files(-4.45f,-6.54f,3,true);
    for(int j=-2;j<=2;j++){
      float a=j*.515f;chair({-4.f+cosf(a)*1.95f,0,1.95f*sinf(a)},0x995436);
    }
    plant({-4,0,0},1.84f,0x74a84f);wing(5.43f,2,"FAMILY SERVICES",2);break;
   case 5:
    for(float s:{-1.f,1.f})for(int j=0;j<3;j++){
      float x=s*5.97f,z=3.68f*j-5.4f;desk(x,z,2);
      for(int h=0;h<3;h++)console({x,2.25f+h*.73f,z},key);
      for(float a:{-1.f,1.f})rod({x+a*.7f,1,z},{x+a*.7f,high,z},.045f,chrome);
    }
    planning(0,-4,1.52f);break;
   case 6:
    desk(0,-5.24f,2,true);
    for(float s:{-1.f,1.f})for(int i=0;i<5;i++){
      float z=i*2.48f-5.63f;plant({s*5.73f,0,z},i%2?1.26f:1.75f,0x4eb75d);
      round({s*5.73f,.11f,z},.11f,1.03f,plank(0x784628));block(s*5.73f,z,1.03f,1.03f);
      if(s>0)arc({0,1.03f,z},{6.7f,0,0},{0,3.16f,0},.078f,brass,PI);
    }break;
   case 7:case 8:case 11:
    if(d==8){pipeBay(-6.19f,1,7);pipeBay(4,-4.2f,5);desk(0,-4,3);
      for(int j=0;j<3;j++){console({2.3f+j*1.3f,2.56f,-7.27f},accent);chair({2.8f+j,0,2.5f});}}
    else{
      float a=d==7?-1.f:1.f;
      planning(4.5f*a,1.23f,d==7?1.78f:1.2f);desk(-2*a,-4.6f,3);locker(5.16f*a,-6.5f,4);
      for(int j=0;j<4;j++){
        vec3 p{a*-5.82f,1.34f,j*2.11f-.72f};box(p,{.66f,1.33f,.203f},alloy(0x16385c));block(p.x,p.z,.68f,.24f);
        arc(p+vec3{0,.19f,.32f},{.422f,0,0},{0,.422f,0},.113f,alloy(0xe65020));
        for(int i=-1;i<=1;i++)trim(p+vec3{0,.19f+.407f*i,.442f},{.088f,.061f,.016f},0xffead8);
      }
      if(d==11)for(int i=0;i<3;i++)files(3.83f,-4+i*3.26f,2,false);
      else for(int i=0;i<4;i++)chair({i*.94f-1.44f,0,2.25f},0x194f73);
    }break;
   case 9:
    for(int i=-2;i<=2;i++){
     if(i)for(int j=0;j<3;j++)console({i*1.72f,1.f+j*.99f,-7.31f},i>0?0xffa322:0x45ebc7,1.46f);
     float z=-4.82f+.49f*i*i;desk(i*2.29f,z,1);chair({i*2.29f,0,z+1.15f});
    }
    for(int x:{-1,1})for(int j=0;j<3;j++)oval({6.46f*x,2.65f+j*.54f,.43f},{.205f,.205f,.18f},emit(j==0?0x37ed7f:j==1?0xffd132:0xff3529));
    break;
   case 10:
    locker(-4.86f,-6,6);pipeBay(3.6f,-5.68f,6);desk(0,-3,2);
    for(float s:{-1.f,1.f}){
     rod({s*4,0,1},{s*4,high,1},.091f,brass,24);block(4*s,1,.23f,.23f);
     for(int j=0;j<3;j++){
      vec3 p{s*5.9f,.83f,1.91f*j-2.1f};round(p,.83f,.327f,alloy(0xcc3726));round(p+vec3{0,.83f,0},.11f,.093f,chrome);block(p.x,p.z,.33f,.33f);
      for(int i=0;i<3;i++)round(p+vec3{0,.15f*i,0},.043f,.332f,emit(0xffc357));
     }
    }break;
   case 12:
    for(int s:{-1,1})for(int j=0;j<3;j++)files(5.33f*s,-6.56f+j*4.44f,3,true);
    desk(0,-3.9f,2,true);
    for(int j=0;j<5;j++){vec3 a{0,1.42f,j*3.f-6};arc(a,{6.66f,0,0},{0,3.03f,0},.127f,brass,PI);}
    break;
   case 13:
    desk(0,-4.8f,3);locker(5.14f,-6.6f,5);
    for(float s:{-1.f,1.f})for(int j=0;j<3;j++){
      float z=-3.3f+3.4f*j;box({s*4.94f,1.45f,z},{1.73f,1.45f,.34f},alloy(0x343b37),.125f);block(s*4.94f,z,1.77f,.41f);
      for(float a:{-1.f,1.f})trim({s*4.94f,1.4f+a*.49f,z+.347f},{1.66f,.027f,.009f},key);
      console({s*4.94f,1.39f,z+.39f},key);
    }break;
   case 14:
    for(int j=0;j<4;j++){files(-4.61f,-6.54f+j*3.71f,2,false);files(4.61f,-6.54f+j*3.71f,2,false);}
    desk(0,-5.64f,2);sign({0,2.71f,-7.29f},"CED   06",.44f,key);
    for(int i=-2;i<=2;i++)trim({0,high-.31f,i*3.21f},{1,.046f,.071f},0xf41520);
    break;
   case 15:
    counter();
    for(float s:{-1.f,1.f})for(int j=-1;j<3;j++){
     float z=j*2.4f;block(s*5.72f,z,1.43f,.6f);box({s*5.72f,.55f,z},{1.43f,.12f,.54f},soft(0xca4537),.111f);
     box({s*5.72f,.82f,z-.45f},{1.43f,.54f,.14f},soft(0x8e3932),.12f);
     rod({s*5.72f,3.39f,z},{s*5.72f,high,z},.02f,black);
     oval({s*5.72f,3.21f,z},{.42f,.19f,.42f},emit(0xffc480));
    }break;
   case 16:
    box({0,1.54f,-4.52f},{2.18f,1.54f,.16f},S(0x20232f,M_STONE,.21f));
    sign({0,2.43f,-4.32f},"LYLE SATO",.238f);
    sign({0,1.89f,-4.32f},"2081",.18f,key);
    for(float x:{-3.6f,3.6f}){
      plant({x,0,-4.22f},1.42f,0x3e664e);
      for(int i=0;i<7;i++){
        vec3 p{x+i*.12f-.4f,.173f,-3};round(p,.17f,.036f,soft(0xf8dcc0));oval(p+vec3{0,.19f,0},{.022f,.049f,.022f},emit(0xffca74,1.2f));
      }
      light({x,.63f,-3},0xff9f50,1.6f,3);
    }
    break;
   }
 }
 void buildHall(int d){
   const bool chief=d==0&&(scene==25||(scene<0&&rank()==9));
   if(code==d&&office==chief&&model.n)return;
   office=chief;
   code=d;rng=Rng(2467+113*d);walls.clear();lamps.clear();Mesh mesh;m=MB(&mesh);
   environment(d);local(d);stationDress(d);exitDetail();m.out=nullptr;if(model.n)model.free();model.upload(mesh);
 }
 bool clear(vec3 p,float r=.3f)const{return fabsf(p.x)<wide-.43f-r&&fabsf(p.z)<7.54f-r&&!blocked(p.x,p.z,r);}
 void submit(){
   buildHall(room);R.inst(&model,mat4());R.lights.insert(R.lights.end(),lamps.begin(),lamps.end());
 }
};
static PrecinctSet hall;
}
