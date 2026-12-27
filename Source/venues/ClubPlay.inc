struct ClubPlay {
 int id=0,points=0,screen=0;
 bool story=false,done=false,won=false;
 bool hit[4]={},held[4]={},press=false,fire=false,alt=false;
 float t=0,age=0;
 unsigned rngState=1;
 int pick(int n){rngState=rngState*1664525u+1013904223u;return int((rngState>>8)%n);}
 std::string paid;
 bool record=false;
 bool live()const{return screen!=0;}
 const ClubGame &spec()const{return clubList[id];}
 static constexpr unsigned paper=0xeef7ff,slate=0x9eb7cd,night=0x07121e,green=0x7dffb1,red=0xff606d,gold=0xffd26d;
 static void box(float x,float y,float w,float h,unsigned rgb,float radius=0,float alpha=1){
   if(w>0&&h>0)ink.box(x,y,w,h,radius,Ink::C(rgb,alpha));
 }
 static void line(float x1,float y1,float x2,float y2,float thickness,unsigned rgb){ink.line({x1,y1},{x2,y2},thickness,Ink::C(rgb));}
 static void label(float x,float y,float size,unsigned rgb,const std::string &text,int align=0){ink.text(FN_CAPS,size,x,y,Ink::C(rgb),text,align);}
 static void dot(float x,float y,float r,unsigned rgb){if(r>0)ink.disc(x,y,r,Ink::C(rgb));}
 static void body(float x,float y,float size,unsigned rgb,const std::string &text,float room,int align=0){ink.fit(FN_BODY,size,x,y,Ink::C(rgb),text,room,align);}
 static void title(float x,float y,float size,unsigned rgb,const std::string &text,float room,int align=0){ink.fit(FN_STEN,size,x,y,Ink::C(rgb),text,room,align);}
 static void click(bool good){snd.play(SX_CLICK,good?.35f:.23f,0,good?1.12f:.77f);}
 void finish(bool win){if(!done){done=true;won=win;}}
 int dx()const{return int(hit[2])-int(hit[0]);}
 int dy()const{return int(hit[3])-int(hit[1]);}
 void grid(int &at,int w,int h){
   int x=at%w,y=at/w;
   at=(y+h+dy())%h*w+(x+w+dx())%w;
 }
 void meterBar(float x,float y,float w,float ratio,unsigned color){
   box(x,y,w,7,0x26374d,3);
   box(x,y,w*sat(ratio),7,color,3);
 }
 void mark(int i,float x,float y,float r,unsigned c){
   if(i==0){dot(x,y,r,c);dot(x,y,r*.54f,night);return;}
   if(i==1){for(int s:{-1,1})line(x-r,y+s*r,x+r,y-s*r,r*.43f,c);return;}
   if(i==2){for(int s:{-1,1})line(x-r,y+s*r*.5f,x+r,y+s*r*.5f,r*.42f,c);return;}
   int n=i==3?3:i==4?4:6;
   for(int j=0;j<n;j++){
     float a=TAU*j/n-PI*.5f,b=a+TAU/n;
     line(x+r*cosf(a),y+r*sinf(a),x+r*cosf(b),y+r*sinf(b),r*.28f,c);
   }
   if(n==6)dot(x,y,.23f*r,c);
 }


 // Aurum uses a simulated ticker. Its future quotes are visible to the player.
 int quote[17]={},bar=0,basis=-1,profit=0;
 void brokerStart(){
   int base=54+pick(10);
   for(int j=0;j<=16;j++)quote[j]=base+int(21*sinf((j-1)*1.12f))+pick(13)-6;
 }
 void brokerTick(){
   if(!press&&!dx()&&!dy())return;
   if(press){
     if(basis<0)basis=quote[bar];
     else {profit+=quote[bar]-basis;basis=-1;}
     click(true);
   }
   if(++bar>=16&&basis>=0){profit+=quote[16]-basis;basis=-1;}
   points=std::max(0,profit)*10;
   if(profit>=36||bar==16){points+=profit>=36?(16-bar)*15:0;finish(profit>=36);}
 }
 void brokerDraw(){
   label(31,35,17,slate,"AUR   /   PROJECTED TRADES", -1);
   for(int j=1;j<=4;j++){line(32,50+65*j,597,50+65*j,1,0x243849);label(598,38+65*j,12,slate,fmt("%d",110-j*20),1);}
   for(int j=0;j<=16;j++){
     float x=48+32*j,y=310-(quote[j]-30)*3.25f;
     unsigned c=j==bar?gold:j<bar?0x4a6276:quote[j]>quote[std::max(j-1,0)]?green:red;
     if(j==bar){box(x-15,62,30,272,gold,3,.12f);label(x,347,12,gold,"NOW");}
     if(j)line(x-32,310-(quote[j-1]-30)*3.25f,x,y,2,c);
     dot(x,y,j==bar?7:4,c);label(x,y-20,13,c,fmt("%d",quote[j]));
   }
   label(29,374,14,slate,"ANY DIRECTION    /    WAIT ONE TICK   +   FINAL SALE IS AUTOMATIC",-1);
   box(627,22,233,355,0x162437,9);
   label(651,55,14,slate,fmt("TICK    %02d   /   16",bar+1),-1);
   title(651,111,53,paper,fmt("%+d",profit),186,-1);
   label(651,153,15,gold,"TARGET    +36",-1);meterBar(651,176,184,profit/36.f,gold);
   label(651,224,16,slate,basis<0?"NO POSITION":fmt("BOUGHT AT   %d",basis),-1);
   label(651,259,16,paper,fmt("PRICE    %d",quote[bar]),-1);
   box(646,300,196,53,gold,4);label(744,326,23,night,basis<0?"BUY":"SELL");
 }
 // Nest. Six pairs are shuffled independently on each visit.
 int cards[12]={},sel=0,one=-1,two=-1,solved=0,moves=0;
 float hide=0;
 void memoryStart(){
   for(int i=0;i<12;i++){int j=pick(i+1);cards[i]=cards[j];cards[j]=i/2;}
 }
 void memoryTick(){
   if(t<2.8f)return;
   if(hide>0){if(t>=hide){one=two=-1;hide=0;if(moves>=15)finish(false);}return;}
   grid(sel,4,3);
   if(!press||one==sel||(solved&(1<<sel)))return;
   if(one<0){one=sel;click(true);return;}
   moves++;two=sel;
   if(cards[one]==cards[two]){
     solved|=(1<<one)|(1<<two);one=two=-1;points+=100;click(true);
     if(solved==4095){points+=(15-moves)*35;finish(true);}
     else if(moves>=15)finish(false);
   }else{hide=t+.8f;click(false);}
 }
 void memoryDraw(){
   unsigned c[]={0xff9092,0xffd974,0x91f5ca,0x84b9ff,0xfb96ee,0xddf990};
   for(int i=0;i<12;i++){
     float x=57+(i%4)*128,y=31+i/4*117;
     bool locked=(solved&(1<<i)),peek=t<2.8f||i==one||i==two||locked;
     unsigned k=c[cards[i]];
     box(x-3,y-3,119,108,sel==i?paper:locked?green:0x394659,10);
     box(x,y,113,102,peek?0x12182b:0x30293c,8);
     if(peek){mark(cards[i],x+56,y+50,24,k);if(locked)box(x+35,y+91,43,3,green);}
     else{for(int j=0;j<4;j++)box(x+18+j*22,y+17,10,12+j*4,0x5e4463,3);title(x+56,y+66,25,0xbb98aa,fmt("%02d",i+1),86);}
   }
   title(615,86,40,spec().accent,t<2.8f?"PEEK":"MATCH",214,-1);
   body(615,134,19,paper,t<2.8f?"Remember these pairs":hide>0?"Different tenants":one<0?"Pick the first tile":"Find its twin",230,-1);
   if(t<2.8f)meterBar(615,164,203,1-t/2.8f,spec().accent);
   label(615,232,18,paper,fmt("PAIRS   %d / 6",points/100),-1);
   label(615,277,18,slate,fmt("TURNS   %d / 15",moves),-1);
   meterBar(615,325,203,1-moves/15.f,spec().accent);
 }
 // Prism. Trace a signed axis ray from the left. Two different optical paths.
 int mirrors[8]={},level=0,turns=0;
 static int mx(int i){static int x[]={1,1,3,3,5,5,2,1};return x[i];}
 static int my(int i){static int y[]={2,0,0,3,3,1,1,3};return y[i];}
 bool trace(bool paint){
   int x=-1,y=2,h=1,v=0;
   for(int j=0;j<48;j++){
     int px=x,py=y;x+=h;y+=v;
     if(paint&&y>=0&&y<4){
       for(float k:{8.f,3.f})line(107+72*px,58+88*py,107+72*x,58+88*y,k,k==8?0x473d91:0x90f4ff);
     }
     if(x==7)return y==(level?0:1);
     if(y<0||y>=4||x<0)return false;
     for(int i=0;i<8;i++)if(mx(i)==x&&my(i)==y){
       int d=mirrors[i]?1:-1;std::swap(h,v);h*=d;v*=d;break;
     }
   }
   return false;
 }
 void beamStart(){
   for(auto &m:mirrors)m=pick(2);
   if(trace(false))mirrors[0]^=1;
   sel=0;
 }
 void beamTick(){
   if(dx()||dy()){
     int best=-1;float rank=1e6f;
     for(int i=0;i<8;i++){
       int u=mx(i)-mx(sel),v=my(i)-my(sel),advance=dx()*u+dy()*v;
       if(advance<=0)continue;
       float r=advance+10*std::abs(dx()*v-dy()*u);
       if(r<rank){rank=r;best=i;}
     }
     if(best>=0)sel=best;
   }
   if(!press)return;
   turns++;mirrors[sel]^=1;click(true);
   if(trace(false)){
     points+=250;
     if(++level==2){points+=30*(16-turns);finish(true);return;}
     beamStart();
   }
   if(turns>=16)finish(false);
 }
 void beamDraw(){
   for(int x=0;x<7;x++)for(int y=0;y<4;y++)dot(107+72*x,58+88*y,2,0x537895);
   box(19,215,22,38,0x90f4ff,5);
   float goal=58+(level?0:88);
   box(592,goal-25,30,50,green,5);box(592,goal-14,22,28,night,4);
   trace(true);
   for(int i=0;i<8;i++){
     int x=107+72*mx(i),y=58+88*my(i),d=mirrors[i]?18:-18;
     if(i==sel){dot(x,y,31,gold);dot(x,y,28,night);}
     else dot(x,y,26,0x172b46);
     line(x-18,y-d,x+18,y+d,6,i==sel?gold:paper);
   }
   title(659,77,34,spec().accent,"RECEIVER",195,-1);
   label(659,130,17,paper,fmt("ARRAY    %02d / 02",level+1),-1);
   label(659,181,16,green,"GREEN   /   EXIT",-1);
   label(659,227,16,gold,"GOLD   /   TURN",-1);
   label(659,297,18,paper,fmt("%d FLIPS LEFT",16-turns),-1);
   meterBar(659,334,176,1-turns/16.f,spec().accent);
 }
 // Redline uses only boards produced by legal moves from the fully lit state.
 int panel=511;
 static int crossMask(int i){
   int mask=1<<i;
   if(i%3)mask|=1<<(i-1);
   if(i%3<2)mask|=1<<(i+1);
   if(i>=3)mask|=1<<(i-3);
   if(i<6)mask|=1<<(i+3);
   return mask;
 }
 void relayStart(){
   int flips=0;
   for(int i=0;i<3;i++){int n=pick(9);while(flips&(1<<n))n=(n+1)%9;flips|=1<<n;panel^=crossMask(n);}
   sel=4;
 }
 void relayTick(){
   grid(sel,3,3);
   if(!press)return;
   panel^=crossMask(sel);turns++;click(true);
   if(panel==511){points=240+55*(10-turns);finish(true);}
   else if(turns>=10)finish(false);
 }
 void relayDraw(){
   for(int i=0;i<9;i++){
     float x=188+(i%3)*131,y=80+(i/3)*119;
     if(i%3<2)line(x,y,x+129,y,7,0x33404b);
     if(i<6)line(x,y,x,y+119,7,0x33404b);
   }
   int count=0;
   for(int i=0;i<9;i++){
     float x=188+(i%3)*131,y=80+(i/3)*119;
     bool hot=(panel&(1<<i));
     unsigned color=hot?spec().accent:0x42506a;
     count+=hot;
     box(x-53,y-49,106,98,sel==i?paper:(crossMask(sel)&(1<<i))?0x70b0c6:0x2a3749,7);
     box(x-50,y-46,100,92,0x111d2b,5);
     dot(x,y,32,color);dot(x,y,23,0x0c1826);
     for(int s:{-1,1})line(x+s*7,y-10,x+s*7,y+10,5,color);
     for(int s:{-1,1})for(int v:{-1,1})dot(x+s*40,y+v*36,3,0x56748c);
   }
   label(571,65,16,slate,"CHARGE   /   BATTERY 09",-1);
   title(571,137,72,paper,fmt("%d / 9",count),250,-1);
   for(int j=0;j<9;j++)box(573+j*27,200,21,34,count>j?spec().accent:0x354151,3);
   label(571,280,18,paper,fmt("REPAIRS LEFT    %d",10-turns),-1);
   label(571,332,14,0x70b0c6,"BLUE RIMS FLIP TOGETHER",-1);
 }

 // Kitchen tickets use a six-item station. Each round adds another ingredient.
 int recipe[6]={},plate=0,orders=0;
 float lost=0,flash=0;
 static const char *food(int n){
   static const char *names[]={"RAMEN","STEAK","EGG","GREENS","HOT SAUCE","TEA"};return names[n];
 }
 void orderStart(){
   plate=0;
   for(int i=0;i<6;i++)recipe[i]=i;
   for(int i=5;i>0;i--)std::swap(recipe[i],recipe[pick(i+1)]);
 }
 void orderTick(){
   if(t+lost>=49){finish(false);return;}
   grid(sel,3,2);
   if(!press)return;
   if(sel!=recipe[plate]){lost+=2;flash=t+.32f;click(false);return;}
   points+=25;click(true);
   if(++plate==orders+3){
     if(++orders>=4){points+=int(49-t-lost)*12;finish(true);}
     else orderStart();
   }
 }
 void item(int i,float x,float y,float k){
   unsigned c[]={0xffbd63,0xe37556,0xffd24b,0x68dd86,0xf14c50,0x76ceb3};
   dot(x,y,30*k,0x050e18);
   switch(i){
    case 0:
     for(int j=0;j<3;j++)line(x+(j-1)*11*k,y-12*k,x+(j-1)*11*k+5*k,y-24*k,3*k,slate);
     for(int j=0;j<5;j++)box(x+(j*3-26)*k,y+(j*5-6)*k,(52-j*6)*k,5*k,0xff9949);
     box(x-28*k,y-9*k,56*k,5*k,paper,2);break;
    case 1:
     for(int j=0;j<3;j++){dot(x+(j-1)*10*k,y+(j-1)*5*k,14*k,c[i]);line(x+(j-1)*10*k,y-9*k,x+(j-1)*10*k-5*k,y+6*k,3*k,0x6a2a12);}break;
    case 2:dot(x,y,21*k,paper);dot(x+4*k,y,11*k,c[i]);break;
    case 3:for(int j=0;j<4;j++)dot(x+cosf(j*1.6f)*11*k,y+sinf(j*1.6f)*11*k,11*k,j%2?0xa9d847:0x50c780);break;
    case 4:box(x-10*k,y-10*k,20*k,30*k,c[i],4);box(x-5*k,y-22*k,10*k,13*k,c[i],2);dot(x,y+5*k,6*k,gold);break;
    case 5:dot(x+14*k,y,11*k,paper);dot(x+14*k,y,8*k,night);box(x-18*k,y-11*k,34*k,30*k,c[i],5);box(x-18*k,y-13*k,34*k,6*k,paper,2);break;
   }
 }
 void orderDraw(){
   label(22,28,17,slate,fmt("TICKET    %02d / 04",orders+1),-1);
   meterBar(222,25,544,1-(t+lost)/49.f,spec().accent);label(805,28,18,flash>t?red:paper,fmt("%02d S",int(49-t-lost)));
   for(int i=0;i<orders+3;i++){
     float x=26+139*i;
     box(x,59,132,100,i<plate?0x125441:i==plate?0x754028:0x17253b,6);
     item(recipe[i],x+66,95,.87f);
     label(x+66,138,14,paper,i<plate?"SERVED":food(recipe[i]));
   }
   for(int i=0;i<6;i++){
     float x=26+i%3*278,y=195+i/3*95;
     box(x,y,268,83,i==sel?(t<flash?red:spec().accent):0x1b2b40,7);
     item(i,x+48,y+42,1);label(x+96,y+42,19,i==sel?night:paper,food(i),-1);
   }
 }
 // Grow lights alternate between three beds. Water evaporation is different in each one.
 float reservoir[3]={45,61,73},growth[3]={};
 void plantsTick(float dt){
   sel=(sel+dx()+dy()+3)%3;
   int count=0;
   for(int j=0;j<3;j++){
     if(growth[j]<1){
       reservoir[j]=clampf(reservoir[j]+dt*((j==sel&&fire?54.f:0)-5.f-j),0,100);
       bool ok=reservoir[j]>=34&&reservoir[j]<=79;
       if(ok){growth[j]=sat(growth[j]+dt*.088f);if(growth[j]>=1)click(true);}
     }
     count+=growth[j]>=1;
   }
   points=int((growth[0]+growth[1]+growth[2])*120);
   if(count==3){points+=int(28-t)*20;finish(true);}
   else if(t>=28)finish(false);
 }
 void plantsDraw(){
   label(37,34,16,slate,"WATER    /    KEEP INSIDE 34 - 79%",-1);
   meterBar(470,29,270,1-t/28.f,green);label(820,34,18,paper,fmt("%02d S",int(28-t)),1);
   for(int j=0;j<3;j++){
     unsigned c=j==0?0x83dcff:j==1?0xff98ce:0xffe083;
     float x=146+294*j;
     box(x-124,64,248,316,j==sel?spec().accent:0x29414a,12);
     box(x-121,67,242,310,0x0e2430,10);
     float y=274-124*growth[j];
     line(x+22,287,x+22,y,6,0x83d988);
     for(int i=0;i<4;i++){
       float yy=285+(y-285)*(i+1)/5,side=i%2?-1:1;
       line(x+22,yy,x+22+side*35,yy-16,9,0x59dd8d);
       dot(x+22+side*38,yy-17,9,0x82e065);
     }
     for(int i=0;i<6;i++){
       float a=i*TAU/6+t*.36f,r=6+growth[j]*16;
       dot(x+22+r*cosf(a),y+r*sinf(a),r*.64f,c);
     }
     dot(x+22,y,11,gold);box(x-27,281,99,23,0x417064,6);
     box(x-83,100,16,200,0x30374c,6);box(x-92,142,34,90,green,5,.3f);
     box(x-81,300-2*reservoir[j],12,2*reservoir[j],0x57cafe,5);
     line(x-95,300-2*reservoir[j],x-54,300-2*reservoir[j],3,paper);
     if(sel==j&&fire)for(int n=0;n<6;n++)dot(x-22+n*18,91+fmodf(120*t+n*17,54.f),3,0x6ddaff);
     meterBar(x-91,324,182,growth[j],c);
     label(x,353,16,paper,growth[j]>=1?"BLOOM":fmt("GROWTH   %02d%%",int(growth[j]*100)));
   }
 }
 // The dock bar. Catch a moving line of fruit while keeping the glassware off the tray.
 struct Drop{float x,y,v;bool bad;};
 std::vector<Drop> drops;
 float tray=440,nextDrop=0;
 int spills=0,spawned=0;
 void catchTick(float dt){
   tray=clampf(tray+(int(held[2])-int(held[0]))*dt*540,86,794);
   if(t>=nextDrop){
     bool bad=spawned%3==2;
     float x=145+pick(590);
     if(!drops.empty()){
       float other=drops.back().x;
       x=clampf(x,other-270,other+270);
       if((bad||drops.back().bad)&&fabsf(x-other)<180)x=other+(other>440?-205:205);
     }
     drops.push_back({x,75,180+float(spawned)*3,bad});spawned++;nextDrop=t+.92f;
   }
   for(auto &d:drops){
     d.y+=d.v*dt;
     if(d.y>=327){
       bool caught=fabsf(d.x-tray)<83;
       if(caught==d.bad){spills++;flash=t+.28f;click(false);}
       else if(caught){orders++;points+=60;click(true);}
       d.y=600;
     }
   }
   drops.erase(std::remove_if(drops.begin(),drops.end(),[](Drop d){return d.y>410;}),drops.end());
   if(orders>=8){points+=70*(3-spills);finish(true);}
   else if(spills==3)finish(false);
 }
 void catchDraw(){
   for(int j=0;j<17;j++){
     float x=52*j,h=36+(j*37)%140;
     box(x,352-h,47,h,0x0f2436);
     for(int i=0;i<3;i++)box(x+7+i*13,364-h,7,5,0x63442d);
   }
   label(20,29,18,gold,fmt("CITRUS   %02d / 08",orders),-1);
   label(860,29,18,paper,fmt("SPILLS    %d / 3",spills),1);
   line(20,54,860,54,2,0x315462);
   for(auto &d:drops){
     if(d.bad){box(d.x-10,d.y-13,20,34,red,4);box(d.x-5,d.y-23,10,14,red,2);mark(1,d.x,d.y+4,6,paper);}
     else{dot(d.x,d.y,18,gold);dot(d.x,d.y,14,0xff972d);for(int j=0;j<3;j++)line(d.x-cosf(j)*14,d.y-sinf(j)*14,d.x+cosf(j)*14,d.y+sinf(j)*14,2,paper);line(d.x,d.y-17,d.x+12,d.y-26,5,green);}
   }
   box(tray-83,346,166,10,t<flash?red:paper,4);box(tray-64,356,128,19,0x208190,5);
   for(int i=0;i<orders;i++)dot(tray-49+i*14,365,5,gold);
 }
 // Pulse Tide. A pressure-controlled foil, an endless horizon and eight moving gates.
 float foil=206,speed=0,gate[8]={};
 int passed=0;
 void surfStart(){for(int j=0;j<8;j++)gate[j]=128+pick(162);}
 float gateX(int j)const{return 805+355*j-t*207;}
 void surfTick(float dt){
   speed=damp(speed,fire?-182.f:151.f,8.f,dt);
   foil=clampf(foil+speed*dt,76,363);
   if(gateX(passed)<=152){
     bool hitGate=fabsf(foil-gate[passed])>61;
     if(hitGate){spills++;flash=t+.37f;}else {points+=100;click(true);}
     if(hitGate)click(false);
     if(spills>=3){finish(false);return;}
     if(++passed>=8){finish(true);return;}
   }
 }
 void surfDraw(){
   dot(645,222,106,0x402c72);
   for(int j=0;j<6;j++)box(530,236+15*j,230,j+3,night);
   for(int j=0;j<3;j++){
     float y0=0;
     for(int i=0;i<=87;i++){
       float x=5+i*10,y=310+j*24+18*sinf((x+120*t)*.023f+3*j);
       if(i)line(x-10,y0,x,y,2,0x256282+j*0x080705);y0=y;
     }
   }
   for(int j=passed;j<8;j++){
     float x=gateX(j),q=gate[j];if(x>858)break;
     for(int z:{-1,1}){
       float edge=q+z*61;
       box(x-11,z==-1?54:edge,22,z==-1?edge-54:386-edge,0x223966,4);
       box(x-19,edge-4,38,8,spec().accent,3);
     }
     label(x,q,17,0x9ff2ff,fmt("%02d",j+1));
   }
   for(int i=0;i<18;i++)dot(148-8*i,foil+5+8*sinf(31*t-1.6f*i),5-.25f*i,0x48bfdf);
   line(124,foil+7,176,foil+7,6,flash>t?red:spec().accent);line(176,foil+7,186,foil-2,5,paper);
   line(153,foil+4,145,foil-8,5,paper);line(145,foil-8,158,foil-17,7,0xdd70ff);dot(162,foil-24,6,paper);
   label(22,29,17,paper,fmt("GATES    %02d / 08",passed),-1);
   label(858,29,17,spills==2?red:paper,fmt("HULL    %d / 3",3-spills),1);
 }


  // Local cabinet state. No world actors or campaign flags inside the games.
  struct Booth {
    unsigned seed=0;
    unsigned next(){seed=1664525u*seed+1013904223u;return seed;}
    int pick(int n){return int((next()>>8)%unsigned(n));}
    int round=0,streak=0,flash=0;
    float feedback=0,age=0;
    // Pulse
    int ch=0,level[4]={},need[4]={},moves=0;
    float knob=0;
    // Velvet
    int steps[5]={},index=0,good=0,last=0;
    float period=0,freeze=0;
    // Ironworks
    int ours=100,theirs=100,swing=0,side=1,punch=1,slips=0;
    float energy=100,clock=0,lead=0,jab=0,impact=0,lean=0,guard=0;
    bool struck=false,opening=false;
    // Extra Life
    struct Target {float x,y,rail,speed,phase,timer;int type,hp;};
    struct Shot {float x,y,vx,vy;bool hostile;};
    struct Spark {float x,y,vx,vy,life;unsigned rgb;};
    std::vector<Target> fleet;
    std::vector<Shot> shots;
    std::vector<Spark> bits;
    float shipX=124,shipY=206,fireDelay=0,invuln=0,spawn=.15f;
    int health=4,kills=0,spawned=0;
  } sp;
  static void spArrow(float x,float y,int dir,float size,unsigned color){
    const float a=dir==0?-size:dir==2?size:0.f,b=dir==1?-size:dir==3?size:0.f;
    float w=.38f*size;
    line(x-a*.81f,y-b*.81f,x+a*.75f,y+b*.75f,w,color);
    line(x+a*.89f,y+b*.89f,x+a*.09f-b*.79f,y+b*.09f+a*.79f,w,color);
    line(x+a*.89f,y+b*.89f,x+a*.09f+b*.79f,y+b*.09f-a*.79f,w,color);
  }
  static void spRing(float x,float y,float r,float w,unsigned rgb,int n=40){
    float px=x+r,py=y;
    for(int i=1;i<=n;++i){
      float a=6.2831853f*i/n,u=x+cosf(a)*r,v=y+sinf(a)*r;
      line(px,py,u,v,w,rgb);px=u;py=v;
    }
  }
  void spMix(){
    sp.ch=sp.moves=0;sp.knob=0;
    for(int i=0;i<4;i++){
      sp.need[i]=1+sp.pick(7);
      sp.level[i]=(sp.need[i]+1+sp.pick(8))%9;
    }
  }
  bool spLink(int i)const{return i<3&&(sp.round==2||(sp.round==1&&!(i%2)));}
  void spDanceSet(){
    sp.index=sp.good=0;sp.age=0;sp.freeze=0;
    sp.period=(story?1.08f:.94f)-sp.round*.095f;
    for(int j=0;j<5;++j){
      int a=sp.pick(4);
      sp.steps[j]=j>0&&sp.steps[j-1]==a?(a+1+sp.pick(3))%4:a;
    }
  }
  float spBeat(int i)const{return 2.f+i*sp.period;}
  void spSwing(){
    sp.clock=0;sp.struck=sp.opening=false;
    sp.side=sp.pick(2)?1:-1;
    sp.lead=(story?1.58f:1.28f)-std::min(.28f,.032f*sp.swing)+sp.pick(3)*.07f;
    ++sp.swing;
  }
  void specialStart(){
    static unsigned play=437u;
    sp=Booth{};sp.seed=(++play)*2654435761u+id*197u;
    if(id==0)spMix();
    if(id==1)spDanceSet();
    if(id==6)spSwing();
    if(id==4)sp.health=story?6:4;
  }
  void spMixTick(float dt){
    if(sp.feedback>0&&sp.flash==1)return;
    if(sp.flash==1){
      sp.flash=0;if(++sp.round==3){finish(true);return;}spMix();
    }
    if(hit[0]||hit[2]){sp.ch=(sp.ch+(hit[2]?1:3))%4;sp.knob=0;}
    int delta=(int(held[1]||hit[1])-int(held[3]||hit[3]));
    if(!delta)sp.knob=0;
    else if((sp.knob-=dt)<=0||hit[1]||hit[3]){
      sp.knob=(hit[1]||hit[3])?.36f:.129f;
      ++sp.moves;
      sp.level[sp.ch]=(sp.level[sp.ch]+9+delta)%9;
      if(spLink(sp.ch))sp.level[sp.ch+1]=(sp.level[sp.ch+1]+9+delta)%9;
      click(true);
    }
    if(press){
      bool ok=true;
      for(int i=0;i<4;i++)ok&=sp.level[i]==sp.need[i];
      if(ok)points+=100+std::max(0,20-sp.moves)*5;
      click(ok);sp.flash=ok?1:-1;sp.feedback=ok?.62f:.64f;
    }
  }
  void spDanceTick(float dt){
    if(sp.freeze>0){
      sp.freeze-=dt;
      if(sp.freeze<=0){
        if(sp.good<2){finish(false);return;}
        if(++sp.round==3){finish(true);return;}
        spDanceSet();
      }
      return;
    }
    float d=sp.age-spBeat(sp.index),wide=story?.37f:.285f;
    const int want=sp.steps[sp.index];
    int key=-1;
    for(int j=0;j<4;j++)if(hit[j])key=key<0?j:4;
    if(d>wide||(d>=-wide&&key>=0)){
      bool ok=key==want&&d<=wide;
      if(ok){
        ++sp.good;++sp.streak;
        sp.flash=fabsf(d)<=.122f?2:1;
        points+=sp.flash==2?65:50;
      }else{sp.streak=0;sp.flash=-1;}
      sp.feedback=.43f;sp.last=want;click(ok);
      if(++sp.index==5)sp.freeze=.96f;
    }
  }
  void spFightTick(float dt){
    auto &p=sp;
    p.clock+=dt;p.jab=std::max(0.f,p.jab-dt);p.impact=std::max(0.f,p.impact-dt);
    float h=static_cast<float>(held[2])-static_cast<float>(held[0]);
    bool blocking=held[3]&&p.energy>=15;
    p.lean+=(h-p.lean)*std::min(1.f,dt*17.f);
    p.guard+=((blocking?1.f:0.f)-p.guard)*std::min(1.f,dt*19.f);
    p.energy=std::min(100.f,p.energy+dt*(p.jab>0?0.f:blocking?8.f:25.f));
    if(!p.struck&&p.clock>=p.lead){
      p.struck=true;
      if(h*p.side>.5f){
        p.opening=true;p.flash=1;++p.slips;points+=10;click(true);
      }else if(blocking){
        p.energy-=15;p.flash=2;click(true);
      }else{
        p.ours-=story?13:19;p.flash=-1;click(false);
      }
      p.feedback=.47f;
      if(p.ours<=0){p.ours=0;finish(false);return;}
    }
    if(press&&p.jab<=0&&!blocking&&p.energy>=18){
      p.punch*=-1;p.jab=.31f;p.energy-=18;
      if(p.struck&&p.clock-p.lead<(story?1.13f:.93f)){
        const bool heavy=p.opening;
        p.theirs-=heavy?26:10;p.opening=false;
        p.flash=heavy?4:3;p.impact=.33f;p.feedback=.39f;points+=heavy?60:25;click(true);
        if(p.theirs<=0){p.theirs=0;finish(true);return;}
      }else{p.flash=-2;p.feedback=.26f;click(false);}
    }
    if(p.clock>p.lead+(story?1.26f:1.06f))spSwing();
  }
  void spBurst(float x,float y,unsigned rgb,int n){
    for(int i=0;i<n;++i){
      float a=.1f*sp.pick(63),v=45.f+sp.pick(154);
      sp.bits.push_back({x,y,v*cosf(a),v*sinf(a),.18f+.024f*sp.pick(10),i%4?rgb:0xfff3cc});
    }
  }
  void spShooterTick(float dt){
    auto &p=sp;
    p.spawn-=dt;p.invuln-=dt;p.fireDelay-=dt;
    float dx=float(held[2])-float(held[0]),dy=float(held[3])-float(held[1]);
    float v=(dx*dy!=0?197.f:278.f)*dt;
    p.shipX=std::clamp(p.shipX+dx*v,61.f,505.f);
    p.shipY=std::clamp(p.shipY+dy*v,71.f,334.f);
    if((fire||press)&&p.fireDelay<=0){
      p.shots.push_back({p.shipX+23,p.shipY,642,0,false});p.fireDelay=.126f;
    }
    if(p.spawn<=0&&p.fleet.size()<7){
      int rank=p.spawned/5,u=p.spawned%5;
      float y=97.f+u*52.f;
      int kind=u==4?2:(rank+u)%2;
      p.fleet.push_back({840.f,y,y,(story?91.f:115.f)+sp.pick(42),sp.pick(20)*.3f,.62f+.14f*sp.pick(7),kind,kind==2?3:1});
      ++p.spawned;p.spawn=(story?.91f:.81f)-std::min(.21f,.06f*rank);
    }
    auto hitShip=[&](){
      if(p.invuln>0)return;
      p.invuln=1.47f;p.streak=0;--p.health;p.feedback=.24f;spBurst(p.shipX,p.shipY,0xff427e,18);click(false);
    };
    for(auto &e:p.fleet){
      e.x-=e.speed*dt;e.phase+=dt*(e.type==1?3.4f:2.f);
      e.y=e.rail+(e.type==1?31.f:19.f)*sinf(e.phase);
      e.timer-=dt;
      if(e.timer<=0&&e.x>p.shipX+82){
        e.timer=(story?3.65f:2.55f)+.115f*sp.pick(5);
        float ax=p.shipX-e.x,ay=p.shipY-e.y,r=(story?141.f:191.f)/sqrtf(ax*ax+ay*ay);
        p.shots.push_back({e.x-16,e.y,ax*r,ay*r,true});
      }
      if(fabsf(e.x-p.shipX)<29&&fabsf(e.y-p.shipY)<19){e.hp=0;hitShip();}
    }
    for(auto &b:p.shots){
      b.x+=b.vx*dt;b.y+=b.vy*dt;
      if(b.hostile){
        if(fabsf(p.shipX-b.x)<17&&fabsf(p.shipY-b.y)<10){hitShip();b.x=-99;}
      }else{
        for(auto &e:p.fleet)if(e.hp>0&&fabsf(e.x-b.x)<24&&fabsf(e.y-b.y)<16){
          b.x=-99;
          if(--e.hp<=0){
            ++p.kills;++p.streak;points+=25+(e.type==2?25:0)+std::min(p.streak,8)*5;
            spBurst(e.x,e.y,e.type==2?0xffba3c:0xff58a4,18);click(true);
          }else spBurst(e.x-16,e.y,0xffac36,6);
          break;
        }
      }
    }
    for(auto &b:p.bits){b.x+=b.vx*dt;b.y+=b.vy*dt;b.life-=dt;}
    p.shots.erase(std::remove_if(p.shots.begin(),p.shots.end(),[](auto &s){return s.x<17||s.x>851||s.y<63||s.y>350;}),p.shots.end());
    p.fleet.erase(std::remove_if(p.fleet.begin(),p.fleet.end(),[](auto &e){return e.hp<=0||e.x<31;}),p.fleet.end());
    p.bits.erase(std::remove_if(p.bits.begin(),p.bits.end(),[](auto &s){return s.life<=0||s.x<10||s.x>870||s.y<56||s.y>353;}),p.bits.end());
    if(p.kills>=12){finish(true);return;}
    if(p.health<=0||(!story&&p.age>=45)){finish(false);return;}
  }
  void specialTick(float dt){
    sp.age+=dt;sp.feedback-=dt;
    if(id==0)spMixTick(dt);
    if(id==1)spDanceTick(dt);
    if(id==6)spFightTick(dt);
    if(id==4)spShooterTick(dt);
  }
  void spMixDraw(){
    const unsigned white=0xe6fcff, mint=0x63ffe1, ice=0x56b6ff, pink=0xf4529f, gold=0xffcb53;
    const unsigned strip[]={mint,ice,pink,gold};
    const char* names[]={"SUB","KICK","LEAD","AIR"};
    int matched=0;
    for(int i=0;i<4;i++)matched+=sp.level[i]==sp.need[i];
    box(0,0,880,400,0x0b1621,12);
    for(int d=0;d<2;++d){
      float x=136+608.f*d,y=184;
      unsigned c=d?pink:mint;
      box(x-123,12,246,376,0x1b2b39,14);
      box(x-120,15,240,370,0x111f2a,12);
      label(x-98,37,17,c,d?"BUS  B":"BUS  A",-1);
      label(x+98,37,15,white,d?"CUE":"MASTER",1);
      box(x-108,57,216,2,c);
      dot(x,y,111,0x314955);dot(x,y,106,0x040b15);
      // The platter spindle, printed label and stylus all move independently.
      for(int i=0;i<72;++i){
        float a=i*.08726646f+t*(d?1.8f:-1.8f);
        dot(x+108*cosf(a),y+108*sinf(a),i%4?1.05f:1.75f,i%4?0x728a94:c);
      }
      for(int i=0;i<8;i++){
        float r=44.f+7*i;
        spRing(x,y,r,.95f,i%3?0x162938:0x273b4a);
        for(int j=0;j<2;j++){
          float a=(j?3.14f:0.f)+.18f*sinf(t*1.7f)+.011f*i;
          line(x+r*cosf(a),y+r*sinf(a),x+r*cosf(a+.24f),y+r*sinf(a+.24f),2,0x4d7186);
        }
      }
      dot(x,y,41,c);dot(x,y,35,0x152939);
      float ang=t*(d?-2.4f:2.4f);
      line(x+24*cosf(ang),y+24*sinf(ang),x+38*cosf(ang),y+38*sinf(ang),5,white);
      dot(x,y,10,0x020708);dot(x,y,5,white);
      float f=d?1.f:-1.f;
      dot(x+f*95,y-95,15,0x07121a);dot(x+f*95,y-95,10,0x8ba9be);
      line(x+f*95,y-95,x+f*74,y+8,6,0x8ca4ae);
      line(x+f*74,y+8,x+f*52,y+29,6,0x8ca4ae);
      line(x+f*57,y+23,x+f*50,y+30,10,0xe0edf3);
      box(x-102,306,204,62,0x020c12,6);
      for(int j=0;j<49;j++){
        float bar=0;
        for(int k=0;k<4;k++){
          float a=(j*.11f+t*1.73f)*(k+1);
          bar+=sinf(a)*(d?sp.level[k]:sp.need[k]);
        }
        float h=std::min(25.f,3.8f+fabsf(bar)*.94f);
        box(x-97+4*j,337-h,2,h*2,c,1,.6f+.38f*fabsf(sinf(.25f*j+t)));
      }
    }
    label(440,29,18,white,fmt("MIX  %02d   /   03       LOCKED   %d  /  4",sp.round+1,matched));
    for(int i=0;i<4;i++){
      float x=305+90.f*i;
      bool sel=sp.ch==i,good=sp.level[i]==sp.need[i];
      unsigned c=strip[i];
      box(x-38,53,76,254,sel?c:0x2a4353,7);
      box(x-36,55,72,250,sel?0x1c3344:0x111f2a,6);
      label(x,76,17,c,names[i]);
      box(x-4,105,8,157,0x02080d,3);
      for(int k=0;k<9;k++){
        float y=257-18.5f*k;
        bool marker=k==sp.need[i];
        for(int side:{-1,1}){
          line(x+side*13,y,x+side*27,y,marker?4:1,marker?gold:0x506270);
          if(marker)dot(x+side*30,y,2.7f,gold);
        }
      }
      float yy=257-18.5f*sp.level[i];
      box(x-22,yy-9,44,21,0x050d14,3);
      box(x-21,yy-10,42,18,good?mint:sel?white:0x8aaabb,4);
      box(x-16,yy-2,32,2,0x0a1620);
      label(x,286,16,good?mint:white,good?"SYNC":fmt("%d / %d",sp.level[i],sp.need[i]));
      if(spLink(i)){
        box(x+33,153,25,24,0x0b1722,4);
        spArrow(x+46,165,2,8,gold);
      }
    }
    const char *info=sp.feedback>0?(sp.flash>0?"SIGNAL LOCKED":"CHECK THE GOLD MARKS"):matched==4?"LOCK THE MIX":
      sp.round==0?"Match the gold marks.":sp.round==1?"Pairs move together.":"Linked. Go left to right.";
    label(440,333,18,sp.feedback>0&&sp.flash<0?pink:matched==4?mint:white,info);
    label(440,366,15,gold,fmt("TRIMS  %02d    /    BONUS  +%d",sp.moves,std::max(0,20-sp.moves)*5));
  }

  void spDanceDraw(){
    const unsigned gold=0xffd484,blue=0x47dafa,rose=0xff59a5,white=0xffeceb;
    unsigned color[]={blue,rose,0xcda6ff,0xa7ffc3};
    auto &p=sp;
    float pulse=.5f+.5f*cosf((p.age-2.f)*6.2831853f/p.period);
    box(0,0,880,400,0x160d22,10);
    for(int side:{-1,1}){
      float x=440.f+side*321;
      box(x-111,9,222,381,0x250f26,11);
      for(int i=0;i<=6;++i){
        float r=97.f-13*i;
        dot(x,164,r,i%2?0x160d22:0x3c1535);
        box(x-r,162,r*2,139,i%2?0x160d22:0x3c1535);
      }
      box(x-106,300,212,83,0x230f23,6);
      spRing(x,164,92,2,side>0?blue:rose);
      for(int i=0;i<5;i++){
        float q=191.f-i*23.f;
        line(x-q*.5f,303+i*4,x+q*.5f,303+i*4,2,0x662442);
      }
      float tempo=t*6.2831853f/p.period;
      for(int j=-8;j<=8;j++){
        float h=7+(11+10*pulse)*(.5f+.5f*sinf(tempo+j*.71f));
        box(x+j*11-3,371-h,6,h,side>0?blue:rose,2,.25f+.7f*pulse);
      }
      label(x,37,18,gold,side<0?fmt("SET  %d  /  3",p.round+1):fmt("CHAIN  %02d",p.streak));
      const int pose=p.feedback>0&&p.flash>0?p.last:p.steps[std::min(4,p.index)];
      const float s=float(side), sway=10*sinf(tempo*.5f)+8*(pose==0?-1.f:pose==2?1.f:0.f);
      float hipX=x+sway,hipY=218+4*pulse+(pose==3?15:0),hx=x-sway*.32f,hy=hipY-65;
      unsigned edge=side>0?blue:rose;
      // Neon-edged dancers on the two mirrored stages.
      auto limb=[&](float a,float b,float c,float d,float thick){
        line(a,b,c,d,thick+3,edge);line(a,b,c,d,thick,0x17091e);
        dot(c,d,thick*.48f,0x17091e);
      };
      for(int j:{-1,1}){
        float knee=hipX+j*32+s*13*cosf(tempo*.5f),foot=x+j*43;
        limb(hipX+j*9,hipY,knee,hipY+29,16);
        limb(knee,hipY+29,foot,292,11);
        line(foot,294,foot+j*12,295,8,gold);
      }
      limb(hx,hy+20,hipX,hipY,32);
      dot(hx,hy-8,20,edge);dot(hx,hy-8,17,0x17091e);
      line(hx-14,hy-10,hx+14,hy-11,6,gold);
      for(int j:{-1,1}){
        bool high=(pose==1||((pose==0?1:pose==2?-1:0)==j*side));
        float elbowX=hx+j*48,elbowY=hy+(high?3:40);
        float handX=hx+j*(pose==3?27:69),handY=hy+(high?-31:16)+5*sinf(tempo);
        limb(hx+j*9,hy+17,elbowX,elbowY,12);
        limb(elbowX,elbowY,handX,handY,9);
        dot(handX,handY,6.6f,gold);
      }
      line(hipX-13,hipY-8,hipX+14,hipY-8,5,edge);
    }
    for(int j=0;j<4;j++){
      float x=302.f+j*92;
      box(x-43,12,86,328,0x21122a,7);
      box(x-43,16,86,317,color[j],5,held[j]?.22f:.047f);
      box(x-42,61,2,254,color[j],0,.3f);
      spArrow(x,35,j,15,color[j]);
      box(x-35,260,70,62,0x372033,9);
      if(p.feedback>0&&p.last==j)box(x-35,260,70,62,p.flash>0?gold:rose,9,.55f*p.feedback/.43f);
    }
    box(246,286,388,10,gold,3,.18f+pulse*.11f);
    box(246,290,388,2,gold);
    for(int j=p.index;j<5;j++){
      float y=291-(spBeat(j)-p.age)*105.f;
      if(y<68||y>337)continue;
      int d=p.steps[j];float x=302.f+92*d;
      box(x-29,y-27,58,56,0x070916,9);
      box(x-26,y-25,52,49,color[d],8);
      spArrow(x,y,d,17,0x160e25);
    }
    for(int j=0;j<5;++j)dot(264+16*j,365,5.5f,j<p.good?gold:0x644661);
    const char *lineText=p.freeze>0?(p.good>=2?"SET WON":"SET LOST"):p.feedback>0?(p.flash==2?"PERFECT":p.flash==1?"ON BEAT":"MISSED"):p.age<1.f?"GET READY":"ON THE LINE";
    label(440,365,21,p.feedback>0&&p.flash<0?rose:gold,lineText);
    label(624,365,16,white,fmt("HITS  %d / 2",p.good),1);
  }
  void spFightDraw(){
    auto &p=sp;
    const unsigned blaze=0xff6042,orange=0xffb042,white=0xffecda,mint=0x6cf3d9,navy=0x102336;
    box(0,0,880,400,0x151220,9);
    // Industrial backdrop. Silhouettes at the ropes and under the roof truss.
    for(int j=0;j<20;j++){
      int x=22+44*j;
      box(x-20,54,41,112,0x30202a,1);
      for(int k=0;k<4;k++)box(x-17,58+26*k,34,21,(j+k*9)%7==1?0x70412f:0x43252c);
      line(x-22,53,x+22,167,4,0x1e1a25);
    }
    for(int s:{-1,1})for(int j=0;j<4;j++){
      float x=440+s*(37.f+60*j);box(x-23,56,46,9,orange,3,.14f);
      box(x-20,57,40,4,white,2);
    }
    for(int j=0;j<35;j++){
      float x=15+j*25.f,y=204-sinf(j*31.7f)*15+6*sinf(t*4+j*.7f);
      dot(x,y,10,0x12141f);
      box(x-13,y+9,26,57,0x12141f,9);
      if(j%5==1)line(x-6,y+21,x-13,y-17,5,0x12141f);
    }
    box(0,254,880,137,0x282432);
    for(int k=-5;k<=5;k++)line(440+k*34,254,440+k*83,392,1.5f,0x413243);
    for(int k=0;k<3;k++){
      box(0,195+36*k,880,8,0x140e1b);
      box(0,194+36*k,880,6,k==1?0xb3a38e:0xae3333);
    }
    for(int s:{-1,1}){
      float x=440+s*318.f;
      box(x-14,171,28,139,0x160d17,7);
      box(x-9,173,19,130,0x61232e,6);
      for(int i=0;i<3;i++)box(x-15,184+i*36,30,22,blaze,7);
    }

    auto glove=[&](float x,float y,float r,int side,bool enemy){
      unsigned edge=enemy?0x852030:0x18435e,c=enemy?0xed4739:0x168291,lit=enemy?0xffac78:0x8febf3;
      float hand=side*r;
      box(x-r*.79f,y+r*.24f,r*1.58f,r*1.40f,0x0c1220,r*.17f);
      box(x-r*.65f,y+r*.41f,r*1.3f,r*.96f,c,r*.18f);
      box(x-r*.67f,y+r*.79f,r*1.34f,r*.3f,0x161b2b,2);
      line(x-r*.41f,y+r*.91f,x+r*.38f,y+r*.91f,r*.094f,lit);
      dot(x,y,r*1.06f,0x0b121c);dot(x,y,r,edge);
      box(x-r*.92f,y-r*.94f,r*1.85f,r*1.56f,r>53?c:edge,r*.51f);
      dot(x+hand*.09f,y-r*.18f,r*.76f,c);
      line(x-r*.46f,y-r*.58f,x+r*.41f,y-r*.58f,r*.12f,lit);
      line(x-r*.47f,y-r*.29f,x+r*.38f,y-r*.29f,r*.06f,edge);
      dot(x-hand*.75f,y+r*.28f,r*.46f,0x101324);dot(x-hand*.72f,y+r*.26f,r*.42f,edge);
      line(x-hand*.79f,y+r*.08f,x-hand*.63f,y-r*.067f,.11f*r,c);
    };
    float swing=std::max(0.f,1.f-fabsf(p.clock-p.lead)/.25f);
    float recoil=p.impact/.33f;
    float x=440+9*sinf(4.7f*t)-p.lean*42-p.punch*recoil*25;
    float y=135+4*sinf(t*7.f)-recoil*9;
    // Hammer's torso and cybernetic shoulders.
    const unsigned skin=0xad503e,shadow=0x6f3030;
    box(x-62,y+47,124,179,shadow,28);
    box(x-94,y+46,188,77,skin,27);
    box(x-32,y+3,64,69,shadow,18);
    for(int s:{-1,1}){
      float a=x+86*s;
      dot(a,y+76,37,0x24212c);dot(a,y+76,33,0x635059);dot(a,y+76,26,navy);
      spRing(a,y+76,16,5,orange,19);
      line(a,y+84,a+13*s,y+151,39,0x1c1b27);
      line(a+13*s,y+151,a+11*s,y+130,39,skin);
      line(x+8*s,y+83,x+s*47,y+58,6,0xdc7950);
      line(x+5*s,y+116,x+53*s,y+105,6,0x6f3030);
      for(int i=0;i<3;i++)box(x-16+s*20,y+130+i*19,32,14,skin,5);
    }
    box(x-66,y+188,132,48,navy,8);
    box(x-60,y+191,120,11,orange,3);
    // Asymmetric cheek plate, cropped hair, gumshield and a lit optical implant.
    float hx=x+recoil*p.punch*25;
    box(hx-42,y-43,84,93,0x160f1c,32);
    box(hx-37,y-40,74,85,skin,29);
    for(int s:{-1,1}){dot(hx+s*36,y+2,9,0xdc805a);dot(hx+s*37,y+2,5,0x302537);}
    box(hx-30,y+14,60,35,0x3e242d,14);
    box(hx-18,y+20,36,13,0x1e1520,4);
    box(hx-14,y+22,28,5,white,2);
    box(hx-35,y-42,70,25,0x321f2a,12);
    for(int j=-3;j<=3;j++)line(hx+j*9,y-27,hx+j*9+4,y-42,4,0x5c3533);
    box(hx-35,y-15,28,31,navy,7);
    dot(hx-21,y-1,8,0x0b1c28);dot(hx-21,y-1,6,blaze);dot(hx-21,y-1,3,white);
    line(hx+8,y-7,hx+31,y-13,6,0x190f1f);
    line(hx+11,y-1,hx+25,y-3,4,white);
    dot(hx+18,y-2,2,0x190f1f);
    line(hx,y-8,hx-2,y+7,6,0xe89a65);
    if(recoil>.25f)for(int j=-3;j<=3;++j)line(hx+j*10,y-45,hx+j*16,y-46-recoil*15,2,white);
    for(int s:{-1,1}){
      float reach=s==-p.side?swing:0;
      float gx=x+s*(83+reach*37),gy=y+38+8*sinf(s+t*5)+reach*50;
      glove(gx,gy,31+reach*25,s,true);
    }
    for(int s:{-1,1}){
      float push=(s==p.punch&&p.jab>0)?sinf(3.14159265f*p.jab/.31f):0.f;
      float hand=440+s*(236-139*p.guard-179*push)+p.lean*21;
      float high=315-95*p.guard-137*push+3*sinf(t*7+s);
      line(440+s*245,366,hand,high+21,67,0x112230);
      glove(hand,high,47-9*push,s,false);
    }
    if(p.feedback>0&&p.flash==-1)box(0,55,880,334,0xf6382c,5,.25f*p.feedback/.47f);
    // Timer, dodge instruction and counter opening occupy separate areas.
    box(0,0,880,51,0x0b1019,5);
    label(20,17,16,mint,fmt("DEX     %03d",p.ours),-1);
    label(860,17,16,blaze,fmt("%03d     HAMMER",p.theirs),1);
    box(20,31,337,10,0x324352,3);box(523,31,337,10,0x4e2c36,3);
    box(20,31,3.37f*p.ours,10,mint,3);
    box(860-3.37f*p.theirs,31,3.37f*p.theirs,10,blaze,3);
    label(440,26,17,white,fmt("PUNCH  %02d",p.swing));
    if(!p.struck){
      float tx=440+p.side*282;
      box(tx-115,78,230,87,0x091520,9,.96f);
      spArrow(tx+p.side*83,116,p.side<0?0:2,18,orange);
      label(tx-p.side*18,116,22,white,p.side<0?"SLIP LEFT":"SLIP RIGHT");
      box(tx-92,144,184,6,0x41404a,2);
      box(tx-92,144,184*(p.clock/p.lead),6,orange,2);
    }else if(p.clock-p.lead<(story?1.13f:.93f)){
      box(340,59,200,30,0x07121a,8,.95f);
      label(440,74,19,p.opening?orange:mint,p.opening?"COUNTER NOW":"JAB NOW");
    }
    box(293,303,294,89,0x0a1220,8,.98f);
    const char *report=p.flash==-2?"GLOVES UP":p.flash==-1?"HIT":p.flash==1?"SLIPPED":p.flash==2?"BLOCK":p.flash==3?"JAB  +25":"COUNTER  +60";
    label(440,323,19,p.feedback>0?(p.flash>0?mint:blaze):white,p.feedback>0?report:p.energy<18?"CATCH YOUR BREATH":p.struck?"PUNCH":"READ THE GLOVE");
    box(316,345,248,8,0x273940,2);box(316,345,2.48f*p.energy,8,p.energy<18?blaze:orange,2);
    label(440,374,14,white,fmt("STAMINA   %02d     /     SLIPS   %02d",int(p.energy),p.slips));
  }
  void spShip(float x,float y,int type,int hp,bool flame){
    // Each hex-cell sprite is packed into runs so the cabinet remains cheap at high resolutions.
    static const char *sprites[][11]={
      {"....22............","....4222..........",".....44322........","..1122223333......","5524443333666111..","556633222222222221","5524443333366111..","..1122223333......",".....44322........","....4222..........","....22............"},
      {"...111...111...","...2122.2212...","....2333332....","..22344444322..",".1234222224321.","123422666224321",".1234222224321.","..22344444322..","....2333332....","...2122.2212...","...111...111..."},
      {".21.........12.","..2311...1132..","...2331.1332...","....2344432....","..22342224322..","111342666243111","..22342224322..","....2344432....","...2331.1332...","..2311...1132..",".21.........12."},
      {".1111111111111.",".2322222222232.",".2344444444432.","..34111111143..","..34222222243..","..14666666641..","..34222222243..","..34111111143..",".2344444444432.",".2322222222232.",".1111111111111."}
    };
    const unsigned pal[][6]={{0xdafbff,0x68f9ff,0x178ffc,0x062242,0xffbb39,0xffffff},
                             {0xffcca4,0xff516c,0xbd336b,0x3e1a42,0xff8238,0xfff599},
                             {0xf6e4ff,0xbe83ff,0x8e38ea,0x32134e,0xff8238,0x65fff4},
                             {0xffedb5,0xffae29,0xf0731a,0x64202f,0xff5555,0xffffff}};
    const float pixel=3.f;
    float xx=x-(type?22.5f:27.f),yy=y-16.5f;
    if(type==0){
      box(xx-(flame?18:12),y-3,flame?21:15,6,0xff6633);
      box(xx-(flame?12:6),y-1.5f,flame?16:10,3,0xffef76);
    }else{
      box(x+19,y-2,flame?13:8,4,0xe73968);
      if(type==3)for(int j=0;j<hp;j++)box(x-12+9*j,y-23,6,3,0xf8d697);
    }
    auto &sprite=sprites[type];
    for(int j=0;j<11;++j)for(int i=0;sprite[j][i];){
      int a=i;char c=sprite[j][i];
      while(sprite[j][i]==c)++i;
      if(c!='.')box(xx+a*pixel,yy+j*pixel,(i-a)*pixel,pixel,pal[type][c-'1']);
    }
  }
  void spShooterDraw(){
    auto &p=sp;
    const unsigned ice=0x75edff,white=0xf5ebff,pink=0xff4c8d,gold=0xffcf58;
    box(0,0,880,400,0x0b0921,8);
    box(0,49,880,310,0x170e35);
    // Pixel sunset over the harbor. Each plane scrolls at a different speed.
    for(int j=0;j<11;j++)box(0,73+j*26,880,26,0x170e35+j*0x050104);
    for(int j=0;j<73;j++){
      int x=865-int(fmodf(j*179.f+t*(16+5*(j%3)),859));
      int y=64+j*117%259;
      box(x,y,j%3?2:4,2,j%5?0x755793:0xdbc0e8);
    }
    for(int i=-18;i<19;++i){
      float y=155+4*i;
      float w=4*int(sqrtf(float(19*19-i*i)));
      unsigned col=i<-6?0xffbe64:i<2?0xff956b:i<9?0xf95c86:0xe2418e;
      if(i<0||i%3!=1)box(653-w,y,2*w,4,col);
    }
    for(int layer=0;layer<2;layer++){
      unsigned color=layer?0x130c29:0x302050;
      float shift=fmodf(t*(layer?45.f:19.f),1120.f);
      for(int j=0;j<29;++j){
        int n=(j+int(t*(layer?45.f:19.f)/1120.f)*28)%28;
        int x=40*j-int(fmodf(shift,40.f));n=(n+int(shift/40.f)+layer*11)%28;
        float y=float((layer?284:234)-(n*37+n/5*53)%85);
        if(n%4==0)y-=41;
        float lo=std::max(0,x),hi=std::min(880,x+38);
        if(hi<=lo)continue;
        box(lo,y,hi-lo,359-y,color);
        if(x>0&&x+38<880){
          if(n%4==0){box(x+8,y-18,21,18,color);box(x+14,y-40,3,25,color);box(x+13,y-43,5,4,0xfe6484);}
          if(n%3==0)box(x+5,y+7,2,350-y,layer?0x314695:0x6a4891);
          for(int q=0;q<7;q++){
            float z=y+12+11*q;
            if(z<350)box(x+10+7*((n+q)%3),z,9,3,(n+q)%4?0x4c376d:layer?0x097a9b:0xab4c89);
          }
        }
      }
    }
    for(int i=0;i<48;i++)box(0,53+i*6,880,2,0x080820,0,.24f);
    if(p.feedback>0)box(0,49,880,310,pink,0,p.feedback*.57f);
    bool jet=bool(int(t*13)%2);
    for(auto &e:p.fleet)spShip(e.x,e.y,e.type+1,e.hp,jet);
    for(auto &b:p.shots)if(b.hostile){
      box(b.x-6,b.y-5,12,10,0xc6204d,3);
      box(b.x-4,b.y-3,8,6,0xff9242,2);
      box(b.x-2,b.y-2,4,4,0xfffca8);
    }else{
      box(b.x-13,b.y-3,21,6,0x209dbc);
      box(b.x-5,b.y-2,15,4,0xdbffff);
    }
    if(p.invuln>0){
      spRing(p.shipX,p.shipY,25,2,jet?0x7dffff:0x4384cb,18);
    }
    spShip(p.shipX,p.shipY,0,1,jet);
    for(auto &b:p.bits){
      float a=std::min(6.f,b.life*36.f);
      box(b.x-a*.5f,b.y-a*.5f,a,a,b.rgb);
    }
    box(0,43,880,3,0x74449a);
    box(0,357,880,3,0x74449a);
    label(18,23,17,ice,fmt("SCORE   %06d",points),-1);
    label(438,23,19,gold,fmt("DRONES   %02d / 12",p.kills));
    label(862,23,17,pink,fmt("BEST   %06d",std::max(points,int(venueScores.best[id]))),1);
    label(18,380,15,white,"HULL",-1);
    for(int i=0;i<(story?6:4);++i)box(77+i*26,374,21,11,i<p.health?ice:0x3c2b54);
    label(440,380,16,p.streak>3?gold:white,fmt("CHAIN  x%02d",p.streak));
    label(862,380,16,ice,story?"STORY RUN":fmt("TIME    %02d",std::max(0,45-int(p.age))),1);
  }
  void specialDraw(){
    if(id==0)spMixDraw();
    if(id==1)spDanceDraw();
    if(id==4)spShooterDraw();
    if(id==6)spFightDraw();
  }

 void setup(){
   switch(id){
     case 2:brokerStart();break;
     case 3:memoryStart();break;
     case 5:orderStart();break;
     case 7:beamStart();break;
     case 8:relayStart();break;
     case 10:case 11:if(id==11)surfStart();break;
     case 9:break;
     default:specialStart();
   }
 }
 void run(float dt){
   t+=dt;
   switch(id){
     case 2:brokerTick();break;
     case 3:memoryTick();break;
     case 5:orderTick();break;
     case 7:beamTick();break;
     case 8:relayTick();break;
     case 9:plantsTick(dt);break;
     case 10:catchTick(dt);break;
     case 11:surfTick(dt);break;
     default:specialTick(dt);
   }
 }
 void board(){
   switch(id){
     case 2:brokerDraw();break;
     case 3:memoryDraw();break;
     case 5:orderDraw();break;
     case 7:beamDraw();break;
     case 8:relayDraw();break;
     case 9:plantsDraw();break;
     case 10:catchDraw();break;
     case 11:surfDraw();break;
     default:specialDraw();
   }
 }
 void open(int door,bool objective){
   *this=ClubPlay{};
   id=door;story=objective;screen=1;
   static unsigned ticket=516731u;
   rngState=(++ticket*2386871u)^(unsigned(door)*7727u);
 }
 int fee()const{return story?0:spec().cost;}
 std::string price()const{return story?"STORY   /   FREE":fee()?fmt("ENTRY   $%d",fee()):"FREE ENTRY";}
 std::string prize()const{
   if(story)return id==4?"GHOST TOKEN DRAWER":id==1?"WEST VIP ACCESS":"VANDAL KEYS";
   auto &a=spec();
   std::string r=fmt("$%d",a.pay);
   if(a.qty)r+=fmt("    +%d %s",a.qty,DRUG_COMP_NAME[a.mat]);
   if(id==5||id==10)r+="    +HP";
   if(id==3||id==9)r+="    +STAMINA";
   return r;
 }
 void settle(){
   if(screen!=2||!done)return;
   screen=3;age=0;
   int &best=venueScores.best[id];
   points=std::clamp(points,0,999999);
   record=points>best;
   best=std::max(best,points);
   if(won){
     int &n=venueScores.wins[id];n=std::min(n+1,999999);
     if(!story){
       auto &a=spec();
       long gain=std::min<long>(a.pay,std::max(0L,CASH_LIMIT-hero.cash));
       hero.cash+=gain;
       paid=fmt("+$%ld",gain);
       if(a.qty){
         int &v=drugs.st.comp[a.mat];
         int added=std::clamp(99999-v,0,a.qty);
         v+=added;
         paid+=fmt("     +%d %s",added,DRUG_COMP_NAME[a.mat]);
       }
       if(id==5||id==10){hero.hp=std::min(1.f,hero.hp+.35f);paid+="    /    MEAL";}
       if(id==3||id==9){hero.stamina=1;paid+="    /    RESTED";}
     }else paid=prize();
     snd.play(SX_CHEER,.38f);
   }else click(false);
   saves.due=.25f;
 }
 // Buttons are edges for navigation and continuous for movement and shooting.
 // Never re-enter a paid game directly from the results overlay.
 bool step(const Input &key,float dt){
   age+=dt;
   if(age>.12f&&(key.hit[K_ENTER]||key.hit[K_X]))return true;
   bool accept=key.hit[K_OK]||key.hit[K_ACT]||key.hit[K_FIRE];
   if(screen==3){
     if(age>.42f&&accept){
       if(won)return true;
       open(id,story);
     }
     return false;
   }
   if(screen==1){
     if(age>.16f&&accept){
       if(hero.cash<fee()){click(false);return false;}
       if(fee()){hero.cash-=fee();saves.due=.25f;snd.play(SX_CASH,.33f);}
       screen=2;age=t=0;setup();
     }
     return false;
   }
   Key keyOf[]={K_LEFT,K_UP,K_RIGHT,K_DOWN};
   for(int i=0;i<4;i++){hit[i]=key.hit[keyOf[i]];held[i]=key.down[keyOf[i]];}
   press=accept;fire=key.down[K_OK]||key.down[K_ACT]||key.down[K_FIRE];
   alt=key.hit[K_MANUAL];
   // Substep for collisions on slower systems. Apply edge actions exactly once.
   int n=std::clamp(int(ceilf(dt*90)),1,10);
   for(int i=0;i<n&&!done;i++){
     run(dt/n);
     for(auto &h:hit)h=false;
     press=alt=false;
   }
   settle();return false;
 }
 void keyText(float x,float y,const char *kb,const char *pad,const char *s,unsigned c,float room=172){
   float w=ink.key(x,y,Gamepad::connected?pad:kb,13);
   body(x+w+9,y,17,c,s,room,-1);
 }
 void draw(GLuint fb,int w,int h){
   ink.begin(fb,w,h);
   auto &a=spec();unsigned color=a.accent;
   box(0,0,ink.W,ink.H,0x020714,0,.62f);
   {
     Ink::Turn trans(ink,0,0,0,std::min(1.f,(ink.W-42)/928));
     ink.tf.x=ink.W*.5f-440*ink.tf.k;
     ink.tf.y=ink.H*.5f-193*ink.tf.k;
     ink.shade(-23,-102,926,584,16,24,Ink::C(0,.82f));
     ink.box(-23,-102,926,584,13,Ink::C(0x122334,.99f),Ink::C(0x091326),1,Ink::C(color,.72f));
     box(-4,-102,164,5,color,2);
     label(0,-75,14,color,a.house,-1);
     title(0,-37,37,paper,a.name,495,-1);
     label(876,-75,14,slate,story?"LAST CALL    /    STORY":"AFTER HOURS    /    FREE ROAM",1);
     label(876,-34,18,paper,fmt("BEST   %06d       WINS   %d",venueScores.best[id],venueScores.wins[id]),1);
     box(0,0,880,400,0x060f1e,6);
     if(screen==2){
       board();
       if(*a.action)keyText(15,442,"E","@A",a.action,paper,104);
       std::string hint=id==2?"Any direction to wait":id==4?"Move in four directions. Hold fire to shoot.":id==1?"Tap the arrows on the gold stripe":id==0?"Left / right to select. Up / down to adjust.":id==6?"Left / right to slip. Down to guard.":id==11?"Hold to rise. Release to dive.":id==9?"Keep all three reservoirs in the green":id==10?"Steer left or right. Avoid the bottles.":id==8?"Light all nine cells":id==7?"Guide the light to the green exit":id==5?"Match the ticket from left to right":"Find six pairs";
       body(438,442,18,slate,hint,505);
       keyText(753,442,"F","@B","Forfeit",paper,90);
     }else{
       bool ready=screen==1,poor=ready&&hero.cash<fee();
       // Pinstriped venue ticket with a luminous seal and slightly animated waveform.
       for(int i=0;i<58;i++){
         float y=34+19*cosf(i*.35f+age)+11*sinf(i*.57f-age);
         box(26+i*14.5f,395-y,8,y,color,2,.07f);
       }
       for(int j=0;j<3;j++){
         float radius=99+18*j+3*sinf(age*2+j);
         for(int i=0;i<52;i++){
           float u=i*TAU/52+age*(j==2?.27f:-.15f);
           if((i+j)%13<2)continue;
           float r=radius+(i%4==0?11:3);
           line(704+cosf(u)*radius,190+sinf(u)*radius,704+cosf(u)*r,190+sinf(u)*r,j==1?4:2,j==1?color:0x30516b);
         }
       }
       if(ready){
         title(704,176,77,paper,fmt("%02d",id+1),148);
         label(704,241,16,color,story?"MISSION":"VENUE");
         label(42,59,15,color,a.station,-1);
         auto wrap=[&](std::string txt,float y,float size,unsigned tint){
           for(auto &v:ink.wrap(FN_BODY,size,txt,478)){body(42,y,size,tint,v,478,-1);y+=size*1.23f;}
         };
         wrap(a.goal,105,24,paper);wrap(a.guide,183,18,slate);
         line(42,258,512,258,1,0x304661);
         label(42,289,16,poor?red:paper,price(),-1);
         label(510,289,16,poor?red:slate,"WALLET   $"+commas(hero.cash),1);
         label(42,331,17,color,"WIN     /     "+prize(),-1);
       }else{
         title(704,181,38,paper,fmt("%06d",points),158);label(704,233,15,color,"SCORE");
         label(42,76,15,color,record?"NEW PERSONAL BEST":"FINAL RESULT",-1);
         title(42,155,64,won?green:red,won?"CLEARED":"TRY AGAIN",470,-1);
         body(42,228,22,paper,won?paid:"No payout this round",490,-1);
         body(42,291,18,slate,won?(story?"Return to the room for your next objective.":"Your reward has been added."):story?"Retry for free.":"Check the entry cost before trying again.",496,-1);
       }
       if(!poor)keyText(15,442,"E","@A",ready?"Start":won?"Continue":"Retry",paper);
       else label(15,442,16,red,"MORE CASH NEEDED",-1);
       if(ready)body(441,442,17,slate,Gamepad::connected?"Use the D-pad or left stick":"Use movement keys or arrows",375);
       keyText(753,442,"F","@B","Back",paper);
     }
   }
   ink.flush();
 }
};


