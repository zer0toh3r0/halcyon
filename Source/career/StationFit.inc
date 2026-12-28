 // Precinct fixtures. All work is done once on entry, including screen
 // graphics. Keep these within the footprints of the existing furniture.
 void display(vec3 p,float s,unsigned c){
   auto pt=[&](float x,float y,float z){return p+vec3{x,y,z}*s;};
   auto stroke=[&](float x,float y,float dx,float dy,unsigned hue,float depth,float width){
     vec3 a=pt(x,y,depth),b=pt(x+dx,y+dy,depth);
     vec3 r=norm(vec3{-dy,dx,0})*(width*s);
     m.st=emit(hue,.245f);m.quad(a-r,b-r,b+r,a+r);
   };
   box(p,{.545f*s,.329f*s,.045f*s},alloy(0x263244,.44f),.025f);
   box(pt(0,0,.048f),{.517f*s,.302f*s,.008f*s},S(0x07121e,M_PLAIN,.17f,.035f));
   const int sel=(int(fabsf(p.x)*12+fabsf(p.y)*7)+code)%3;
   const char *heads[]={"UNITS","RADAR","GRID"};
   const char *depts[]={"WATCH COMMAND","NIGHT UNIT","CLAIMS","RAPID UNIT","LOCAL DESK","TRACE","TRAIL WATCH","HARBOUR","FLOODGATES","INTERCEPT","FIRE LINE","RESCUE","ARCHIVE","PERIMETER","CED","COUNTER","MEMORIAL","MOTOR POOL"};
   Bay::lettering(m,depts[code],pt(-.283f,.239f,.063f),.034f*s,emit(0xc5e9f2,.39f));
   Bay::lettering(m,heads[sel],pt(.325f,.239f,.063f),.035f*s,emit(c,.45f));
   stroke(-.48f,.19f,.96f,0,c,.064f,.004f);
   for(int a=0;a<6;a++){
     float y=.146f-.061f*a;
     float w=.101f+.026f*((code+2*a+sel)%5);
     stroke(-.47f,y,.031f,0,a==2?0xff7350:c,.065f,.013f);
     stroke(-.41f,y,w,0,0x5387a6,.065f,.008f);
     stroke(-.18f,y,.06f,0,0x67aeb0,.065f,.006f);
   }
   for(int j=0;j<7;j++)stroke(-.07f+j*.09f,-.213f,0,.365f,0x193549,.061f,.002f);
   for(int j=0;j<5;j++)stroke(-.07f,-.213f+j*.09f,.54f,0,0x193549,.061f,.002f);
   if(sel==0){
     for(int j=0;j<13;j++){
       float h=.051f+.023f*((j*7+code)%12);
       stroke(-.04f+.04f*j,-.193f,0,h,j%5?c:0xedb460,.066f,.013f);
     }
   }else if(sel==1){
     for(float r:{.09f,.165f})for(int j=0;j<32;j++){
       float a=j*TAU/32,b=(j+1)*TAU/32;
       stroke(.195f+r*cosf(a),-.029f+r*sinf(a),r*(cosf(b)-cosf(a)),r*(sinf(b)-sinf(a)),c,.064f,.003f);
     }
     stroke(.195f,-.029f,.085f,.134f,0xb4faff,.067f,.004f);
     for(int j=0;j<4;j++)stroke(.055f+j*.061f,.021f-.045f*(j%3),.013f,0,0xff8844,.069f,.007f);
   }else{
     for(int i=0;i<3;i++){
       float y=.096f-.109f*i,x=.016f+.071f*i;
       stroke(-.068f,y,x+.068f,0,c,.064f,.005f);
       stroke(x,y,.086f,-.077f,c,.064f,.005f);
       stroke(x+.086f,y-.077f,.364f-x,0,c,.064f,.005f);
       stroke(x-.012f,y,.024f,0,0xffbd63,.068f,.013f);
     }
   }
   stroke(-.47f,-.25f,.944f,0,0x315271,.064f,.005f);
   trim(pt(.442f,-.315f,.046f),{.022f*s,.004f*s,.003f*s},c);
 }
 void cladding(float x,float z,float w,bool timber){
   auto rail=timber?brass:alloy(0x8197a5,.32f);
   for(float h:{.192f,.81f})
    box({x,h,z+.487f},{w-.15f,.009f,.012f},rail);
   for(float side:{-1.f,1.f}){
     float d=w-.262f;
     int count=int((d-.32f)/.117f);
     for(int k=0;k<count;k++){
       float u=.34f+.117f*k;
       box({x+u*side,.499f,z+.49f},{.025f,.287f,.011f},timber?plank(0x553229):alloy(0x172b3b,.38f));
     }
     box({x+side*d,.5f,z+.495f},{.023f,.29f,.015f},rail);
     if(w>1.3f){
       box({x+side*(d-.319f),.596f,z+.517f},{.258f,.087f,.013f},black,.011f);
       sign({x+side*(d-.319f),.595f,z+.536f},side>0?fmt("P / %02d",code+1).c_str():"HCPD",.076f,side>0?key:0xe6f3ff);
     }
   }
   light({x,.165f,z+.545f},key,.78f,1.02f,{w*.631f,0,0},.011f);
 }
 void bearings(int d){
   // Inlaid wayfinding. In the civil stations the sill carries an enamel
   // shield. Dock stations use a compass rose, workshops have safety chevrons.
   bool rig=d==3||d==9||d==10||d==13||d==17;
   bool marine=d==7||d==8||d==11;
   auto rim=d==0||d==12||d==6||d==7?brass:alloy(0x9ca7ac);
   auto enamel=S(rig?0xd89a39:marine?0x236182:0x18263b,M_PAINT,.48f);
   const vec3 hub{0,.008f,2.1f};
   auto line=[&](vec3 a,vec3 b,float w,Finish f){
     vec3 right=norm(cross(b-a,{0,1,0}))*w;
     m.st=f;m.quad(a+right,b+right,b-right,a-right);
   };
   for(float s:{-1.f,1.f}){
     float x=s*(rig?2.12f:1.75f);
     line({x,.005f,.29f},{x,.005f,7.44f},.018f,rig?enamel:rim);
     if(!rig)line({x+s*.093f,.005f,.29f},{x+s*.093f,.005f,7.44f},.008f,rim);
     for(int i=0;i<3;i++)line({s*.54f,.006f,6.42f+i*.29f},{0,.006f,6.12f+i*.29f},.032f,rig?enamel:rim);
   }
   if(rig){
     for(float s:{-1.f,1.f})for(int k=0;k<6;k++)
       line({s*.91f,.007f,.45f+k*.55f},{s*1.72f,.007f,.87f+k*.55f},.092f,enamel);
     return;
   }
   round(hub,.003f,1.22f,enamel,72);
   for(float r:{1.037f,1.203f})arc(hub+vec3{0,.006f,0},{r,0,0},{0,0,r},.011f,rim,TAU,64);
   for(int i=0;i<48;i++){
     auto dir=yawDir(TAU*i/48);
     auto p=hub+vec3{0,.009f,0};
     line(p+dir*1.164f,p+dir*(i%3?1.12f:1.072f),i%3?.008f:.016f,rim);
   }
   if(marine){
     for(int k=0;k<8;k++){
       auto a=yawDir(k*TAU/8);
       auto b=cross(a,{0,1,0});
       auto p=hub+vec3{0,.012f,0};
       for(float s:{-1.f,1.f}){
         m.st=s>0?rim:alloy(0xdcae71);
         vec3 base=p+b*(.13f*s)+a*.14f,tip=p+a*(k%2?.59f:.96f);
         if(s>0)m.quad(p,base,tip,p+a*.02f);else m.quad(p,p+a*.02f,tip,base);
       }
     }
   }else{
     auto at=[&](float x,float y){return hub+vec3{x,.012f,y};};
     for(float s:{-1.f,1.f}){
       line(at(0,.84f),at(.537f*s,.34f),.036f,rim);
       line(at(.537f*s,.34f),at(.66f*s,-.62f),.036f,rim);
       line(at(.66f*s,-.62f),at(0,-.791f),.036f,rim);
       for(float h:{-.054f,.235f})line(at(0,h),at(s*.36f,h-.224f),.056f,rim);
     }
   }
 }

 void stationDress(int d){
   if(d>=14)return;
   bearings(d);
   float h=std::min(high-.84f,4.72f),w=wide*.566f;
   const Finish pearl=alloy(0x9db0bc,.36f),rim=(d==0||d==1||d==4||d==6||d==7||d==12)?brass:pearl;
   // Backlit insignia and cantilevered address panels.
   for(float s:{-1.f,1.f}){
     float x=s*(w-.434f);
     box({x,h,-7.36f},{.367f,.335f,.026f},alloy(0x2a3642,.32f),.021f);
     box({x,h,-7.33f},{.324f,.291f,.008f},S(0x0b1621,M_PLAIN,.32f));
     sign({x,h,-7.308f},s<0?"HCPD":fmt("%02d",d+1).c_str(),s<0?.146f:.335f,s<0?0xc1dded:key);
     for(float y:{h-.297f,h+.297f})rod({x+.32f*s,y,-7.329f},{x+.32f*s,y,-7.311f},.013f,rim,6);
     for(float pos:{1.012f,1.08f}){
       float base=s*w*pos;
       box({base,h*.52f,-7.366f},{.075f,h*.52f,.065f},rim);
       if(pos>1.05f)box({base,h*.52f,-7.293f},{.025f,h*.51f,.01f},emit(key,.39f));
     }
     if(d==0){
       // The boardroom wall has a gilded crown and two hanging honours banners.
       for(int i=1;i<=29;i++){
         float xp=.16f*i*s,half=.16f+.368f*powf(fabsf(cosf(i*.254f)),2.f);
         box({xp,h+.52f+half,-7.366f},{.039f,half,.039f},brass);
       }
       float x1=5.45f*s;
       box({x1,2.1f,-7.32f},{.433f,1.724f,.059f},soft(0x132d4b));
       for(float side:{-1.f,1.f})trim({x1+side*.39f,2.1f,-7.251f},{.011f,1.7f,.011f},key);
       shield({x1,3.04f,-7.21f},.33f);
       for(int i=0;i<5;i++)for(float a:{-1.f,1.f})
         rod({x1,.79f+i*.41f,-7.223f},{x1+.283f*a,.97f+i*.41f,-7.223f},.026f,brass);
     }else if(d==1||d==4||d==6){
       // Open, staggered arcs refer to the half-moon in the market lanterns.
       if(d==1)for(int j=0;j<4;j++){
         float x1=s*(1.09f+j*.225f);
         auto enamel=j==2?emit(s<0?accent:key,.46f):rim;
         rod({x1,1.12f,-7.222f},{x1,2.036f-j*.079f,-7.222f},.024f,enamel);
         rod({x1,2.036f-j*.079f,-7.222f},{x1+s*.91f,2.98f-j*.079f,-7.222f},.024f,enamel);
         rod({x1+s*.91f,2.98f-j*.079f,-7.222f},{s*3.67f,2.98f-j*.079f,-7.222f},.024f,enamel);
       }
       if(d==4){
         for(int j=0;j<4;j++){
           float r=.364f+j*.17f;
           arc({s*2.39f,1.98f,-7.302f},{r,0,0},{0,r,0},.041f,j%2?plank(0xad734c):emit(j?key:0xe9aa61,.19f));
         }
       }
       if(d==6){
         // Bamboo screens and pearlescent globe lamps under the skylight.
         for(int i=0;i<13;i++){
           float x1=s*(1.26f+i*.265f),y1=2.09f+.724f*cosf(.799f*i);
           rod({x1,.12f,-7.207f},{x1,y1,-7.207f},.063f,plank(0x958157));
           for(float k=.44f;k<y1;k+=.37f)round({x1,k,-7.207f},.026f,.069f,alloy(0x4c603c),9);
           if(i%3==0)oval({x1,y1+.1f,-7.207f},{.106f,.106f,.106f},emit(key,.39f));
         }
         for(int i=0;i<5;i++){
           float z=i*2.48f-5.63f;
           arc({s*5.73f,.206f,z},{.96f,0,0},{0,0,.96f},.032f,brass,TAU,36);
           for(int j=0;j<7;j++){
             vec3 root=vec3{s*5.73f,.20f,z}+yawDir(TAU*j/7)*.748f;
             vec3 axis=yawDir(TAU*(j+.5f)/7);
             rod(root,root+axis*.15f+vec3{0,.241f,0},.015f,soft(0x578044),6);
             oval(root+axis*.155f+vec3{0,.241f,0},{.083f,.085f,.073f},soft((i+j)%3?0xc04635:0xefac3c),9);
           }
         }
       }
     }else if(d==2){
       if(s<0)for(int i=0;i<3;i++){
         float z=-6.4f+i*3.65f;
         box({-4.99f,3.62f,z},{1.31f,.218f,.042f},black,.033f);
         sign({-4.99f,3.62f,z+.061f},fmt("CLAIM  /  %02d",3-i).c_str(),.194f,key);
         for(float a:{-1.f,1.f})rod({-4.99f+a*1.16f,3.26f,z},{-4.99f+a*1.16f,3.54f,z},.03f,chrome);
       }
     }else if(d==3||d==10||d==13){
       // Numbered armoured shutters and red emergency lighting.
       float x1=2.45f*s;
       for(int i=0;i<12;i++)
         box({x1,.235f+i*.235f,-7.27f},{1.38f,.106f,.056f},S(i%3?0x343d46:0x282f3a,M_STEEL,.47f,0,.22f));
       box({x1,2.12f,-7.19f},{1.13f,.311f,.038f},black);
       sign({x1,2.12f,-7.134f},d==3?(s<0?"ARMOUR":"MOTOR POOL"):d==10?(s<0?"MEDICAL":"RESCUE"):(s<0?"SECURE":"EQUIPMENT"),.186f,key);
       for(int k=0;k<8;k++)rod({x1-.99f+k*.25f,1.34f,-7.15f},{x1-.827f+k*.25f,1.59f,-7.15f},.046f,alloy(0xde8f21),6);
       if(d==3)for(float z:{-3.8f,3.8f}){
         float u=s*5.18f;
         for(float y:{.18f,.745f,3.86f})box({u,y,z},{.241f,.056f,.304f},alloy(0x3a424c));
         for(int j=0;j<3;j++)rod({u-.164f,.28f+j*.128f,z+.28f},{u+.164f,.395f+j*.128f,z+.28f},.036f,black,6);
       }
       if(d==10){
         for(int j=0;j<3;j++){
           vec3 p{s*5.9f,1.83f,1.91f*j-2.1f};
           rod(p,p+vec3{0,.052f,.136f},.042f,brass);
           arc(p+vec3{0,.052f,.148f},{.117f,0,0},{0,.117f,0},.018f,alloy(0xff5d3d));
           rod(p+vec3{-.114f,.052f,.148f},p+vec3{.114f,.052f,.148f},.013f,brass);
         }
       }
       if(d==13)for(int j=0;j<3;j++){
         float z=-3.3f+3.4f*j;
         for(float a:{-1.f,1.f}){
           float x1=s*4.94f+a*1.24f;
           for(int n=-1;n<=1;n++)box({x1,1.44f+n*.125f,z+.357f},{.27f,.033f,.021f},black);
           for(float y:{.466f,2.45f})rod({x1,y,z+.331f},{x1,y,z+.397f},.079f,chrome,6);
         }
         sign({s*4.94f,2.34f,z+.368f},fmt("BARRIER  /  %02d",1+j+(s<0?3:0)).c_str(),.146f,key);
       }
     }else if(d==5){
       for(int i=0;i<13;i++){
         float y=.87f+.182f*i;
         float k=1.52f+.53f*cosf(.76f*i);
         trim({s*(1.14f+k*.5f),y,-7.304f},{.5f*k,.014f,.011f},i%3?accent:key);
         box({s*(k+1.25f),y,-7.30f},{.036f,.036f,.014f},emit(0xf7cb73,.47f));
       }
     }else if(d==7||d==8||d==11){
       // Deep-set navigation instruments with broad needles and brass hubs.
       float u=s*(d==8?1.295f:2.08f),y=d==7?2.16f:2.49f;
       float r=d==8?.373f:.73f;
       vec3 p{u,y,-7.23f};
       rod(p,p+vec3{0,0,.08f},r,alloy(0x102536),48);
       arc(p+vec3{0,0,.08f},{r,0,0},{0,r,0},.047f,brass,TAU,52);
       for(int i=0;i<30;i++){
         vec3 a{cosf(i*TAU/30),sinf(i*TAU/30),0};
         rod(p+a*(r*(i%5?.81f:.68f))+vec3{0,0,.094f},p+a*(r*.90f)+vec3{0,0,.094f},.011f,i%5?pearl:emit(key),6);
       }
       rod(p+vec3{.12f*s,-.113f,.124f},p+vec3{-r*.59f*s,r*.44f,.124f},.022f,emit(0xf5753f,.39f));
       rod(p+vec3{0,0,.092f},p+vec3{0,0,.164f},.063f,brass);
       sign(p-vec3{0,r+.271f,-.044f},d==7?(s<0?"TIDE":"WIND"):d==8?(s<0?"INLET":"OUTLET"):(s<0?"LEVEL":"FLOW"),.136f,key);
     }else if(d==9){
       vec3 at{6.46f*s,3.19f,.43f};
       box(at-vec3{0,0,.184f},{.321f,.894f,.148f},alloy(0x151b24),.108f);
       rod(at+vec3{0,.821f,-.184f},{at.x,high,at.z-.184f},.061f,dark);
       for(int i=-1;i<=1;i++)arc(at+vec3{0,i*.54f,.024f},{.233f,0,0},{0,.233f,0},.028f,pearl,TAU,30);
     }else if(d==12){
       for(int i=0;i<3;i++){
         float z=-6.56f+i*4.44f;
         box({s*5.33f,3.38f,z+.38f},{1.28f,.135f,.054f},plank(0x502f28));
         sign({s*5.33f,3.38f,z+.45f},fmt("ARCHIVE / %d",1+i+(s<0?3:0)).c_str(),.142f,key);
         rod({s*5.33f-2.26f,3.19f,z+.484f},{s*5.33f+2.26f,3.19f,z+.484f},.031f,brass);
         for(float q:{-1.f,1.f})rod({s*5.33f+q*1.12f,3.12f,z+.48f},{s*5.33f+q*1.12f,3.37f,z+.39f},.019f,brass);
       }
     }
   }
 }
 void exitDetail(){
   for(float s:{-1.f,1.f}){
     float x=s*.72f;
     box({x,2.1f,7.63f},{.564f,.678f,.022f},S(0x0b243c,M_PLAIN,.17f,.054f),.018f);
     for(int j=0;j<7;j++)box({x,1.66f+.126f*j,7.592f},{.506f,.012f,.008f},alloy(0x66849a,.36f));
     for(float a:{-.433f,.433f})box({x+a,1.18f,7.593f},{.083f,.057f,.055f},chrome,.026f);
     box({x,1.18f,7.52f},{.516f,.045f,.044f},chrome,.036f);
     box({x,.35f,7.624f},{.59f,.227f,.018f},S(0x617180,M_STEEL,.45f,0,.9f));
     box({x,1.506f,7.59f},{.532f,.014f,.009f},emit(key,.36f));
   }
   box({0,3.55f,7.676f},{.939f,.211f,.06f},alloy(0x124b41));
   m.X=mAt({0,3.55f,7.598f},PI);sign({0,0,0},"STREET EXIT",.168f,0xa0ffce);m.X=mat4();
   light({0,2.61f,7.16f},0x5de9c9,1.86f,3.31f,{1.14f,0,0},.023f);
 }
 void cityTable(float x,float z,float r){
   auto base=alloy(0x0d293e,.19f);
   float y=1.106f;
   for(int i=0;i<32;i++){
     vec3 d=yawDir(i*TAU/32);
     rod(vec3{x,y,z}+d*(r*.917f),vec3{x,y,z}+d*(r*.979f),.011f,i%4?base:emit(key),6);
   }
   for(float k:{.31f,.78f,.905f})
     arc({x,y+.012f,z},{r*k,0,0},{0,0,r*k},.009f,emit(k>.8f?key:accent,.35f),TAU,55);
   for(int j=-4;j<=4;j++)for(int i=-4;i<=4;i++){
     if(i*i+j*j>18||(i==1&&j<1))continue;
     int seed=(i+4)*31+(j+4)*13;
     float height=.079f+.052f*(seed%7)+.343f*gTower(i,j);
     float wide0=(.049f+.005f*(seed%5))*r;
     vec3 p{x+i*r*.173f,y,z+j*r*.173f};
     auto glass=S(i<0?0x0c4859:0x13547d,M_PLAIN,.19f,.098f);
     box(p+vec3{0,height*.5f,0},{wide0,.5f*height,wide0},glass);
     int steps=1+(seed%4==0);
     for(int k=0;k<steps;k++){
       float ww=wide0*(1-.273f*k);
       box(p+vec3{0,height,0},{ww,.007f,ww},emit(k||seed%5?accent:key,.55f));
       if(k+1<steps){
         height+=.096f;
         box(p+vec3{0,height-.046f,0},{ww*.72f,.046f,ww*.72f},glass);
       }
     }
     if(height>.42f){
       rod(p+vec3{0,height,0},p+vec3{0,height+.148f,0},.006f,chrome,6);
       oval(p+vec3{0,height+.15f,0},{.013f,.013f,.013f},emit(0xff5634,.81f),8);
     }
   }
   rod({x+r*.173f,y+.023f,z-r*.727f},{x+r*.173f,y+.023f,z+r*.067f},.011f,emit(0xffbf55,.67f));
   light({x,1.73f,z},accent,1.87f,3.6f);
 }
 float gTower(int i,int j)const{return std::max(0.f,1.f-(i*i+j*j)*.11f);}
