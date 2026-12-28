// The order of the instance list is the order presented by the original
// garage. Keep the legacy kind/paint rows available for older clients.
namespace UL {
constexpr int capacity=144, races=22;
struct Car {
  int kind=VK_CIVIC;
  unsigned col=0x40b8ff;
  Tune tune{};
  int id=0,origin=-1,display=-1;
};
static const char* racerName(int i){
  static const char *names[]={"Wick","Mole","Static","Halo","Idle","Brake","June","Shale","Metric","Pearl","Coil","Kestrel","Flea","Loop","Smudge","Torque","Spin"};
  return i>=0&&i<17?names[i]:"Clock";
}
constexpr unsigned colors[]={0xff5264,0xb7d65d,0x68eaff,0xffcb69,0xebad67,0x77ffba,0xff73c5,0xf5bd36,0x88abff,0xd990ff,0x6ffcff,0xe58755,0xdfff4d,0xff5858,0x85e2bf,0xff8d42,0x5cf1fa};
static Car signature(int i){
  static const int kind[]={VK_PRELUDE_R,VK_MANTICORE,VK_CIRRUS,VK_OBERON,VK_VANTA,VK_SONORA,VK_S2000,VK_NEEDLE,VK_KITE,VK_BROUGHAM,VK_SPORTBIKE,VK_SPLICE,VK_SKIP,VK_CIVIC,VK_DRAY};
  static const unsigned paint[]={0xfc3653,0x575830,0xe4f6ff,0x19151c,0x141619,0x0d4041,0x80324a,0x504433,0x273c8c,0x3f144e,0x303d49,0x9d3e2d,0x96a526,0xede8e0,0x1b4255};
  static const unsigned inks[]={0x00eeff,0xf58227,0x1defff,0xfcca49,0xbf8848};
  if(i<0||i>=15)return {};
  Car c{kind[i],paint[i]};c.origin=i;
  auto &t=c.tune;
  t.accent=i<5?inks[i]:colors[i];
  t.finish=i==1?3:i==2?2:i==3?4:i==4?1:1+i%5;
  t.livery=i==0?4:i==1?2:i==2?5:i==3?3:i==4?1:1+i%6;
  bool dirt=i==1||i==14;
  t.kit=dirt?2:1;t.wing=(i==0||i==2||i==6||i==11)?2:1;
  t.wide=i<5||i%3!=0;t.stance=dirt?2:1;t.rims=i==4?3:1+i%3;t.tyres=dirt?2:1;
  t.motor=i==0||i%4==1?1:2;t.gears=i<2||dirt?1:2;t.boost=i==0||i==1?1:2;
  t.brakes=1;t.glow=i==0?3:i==1||i==4?1:2;t.level=i==1||i==4?1:0;
  t.lamps=dirt||i==3?2:i==2||i==4?3:1;return c;
}
struct Record {
  bool joined=false,invited=false;
  int quietJob=0,quietLine=0;
  int chapter=0,next=1,active=0,seen=0;
  int wins[races]={},best[races*4]={},swap[15]={};
  std::vector<Car> fleet;
  Car held[15]{}; // winning a rematch gives the exact instance back
  template<class V> void each(V &v){
    v.num("lc.ul.silence.job",quietJob,0,21);
    v.num("lc.ul.silence.race",quietLine,0,7);
    v.num("lc.ul.join",joined,0,1);v.num("lc.ul.invite",invited,0,1);
    v.num("lc.ul.step",chapter,0,6);v.num("lc.ul.uid",next,1,100000000);
    v.num("lc.ul.last",active,0,100000000);v.num("lc.ul.seen",seen,0,7);
    v.row("lc.ul.wins",wins,races,0,1000000);v.row("lc.ul.times",best,races*4,0,99999999);
    v.row("lc.ul.grid",swap,15,0,1000000);
    int n=int(fleet.size());v.num("lc.ul.size",n,0,capacity);fleet.resize(n);
    auto row=[&](Car &c,int j){
      const auto &t=c.tune;
      int p[]={c.id,codeOf(c.kind),int(c.col),c.origin+1,c.display+1,int(t.accent),t.finish,t.livery,t.kit,t.wing,t.wide,t.stance,t.rims,t.tyres,t.motor,t.boost,t.gears,t.glow,t.lamps,t.brakes,t.level};
      char key[36];snprintf(key,sizeof key,"lc.ul.car.%d",j);v.row(key,p,21,0,100000000);
      if(p[1]>=VK_N){c=Car{};return;}
      c.id=p[0];c.kind=kindOf(p[1]);c.col=p[2]&0xffffff;c.origin=p[3]<=15?p[3]-1:-1;c.display=p[4]<=8?p[4]-1:-1;
      c.tune.accent=p[5]&0xffffff;
      const int roof[]={6,7,2,2,1,2,3,2,2,2,2,3,3,1,2};
      uint8_t* d[]={&c.tune.finish,&c.tune.livery,&c.tune.kit,&c.tune.wing,&c.tune.wide,&c.tune.stance,&c.tune.rims,&c.tune.tyres,&c.tune.motor,&c.tune.boost,&c.tune.gears,&c.tune.glow,&c.tune.lamps,&c.tune.brakes,&c.tune.level};
      for(int k=0;k<15;k++)*d[k]=uint8_t(std::min(roof[k],p[k+6]));
    };
    for(int i=0;i<n;++i)row(fleet[i],i);
    for(int i=5;i<15;++i)row(held[i],capacity+i);
  }
  int find(int id)const{
    for(int i=0;i<int(fleet.size());i++)if(fleet[i].id==id)return i;
    return -1;
  }
  int bay()const{
    unsigned mask=0;for(auto&c:fleet)if(c.display>=0)mask|=1u<<c.display;
    for(int i=0;i<8;i++)if(!(mask&(1u<<i)))return i;
    return -1;
  }
  void append(Car c){
    if(c.id==0)c.id=next++;
    c.display=bay();fleet.push_back(c);
  }
  int count()const{int n=int(fleet.size());for(auto&c:held)n+=c.id!=0;return n;}
};
// Phone actions cross the UI/game boundary as requests. Validate again
// after releasing the handset before changing a player or mission slot.
enum Link { NONE,JOB_START,PIT_VISIT,PIT_PIN,GRID_OPEN,MY_CARS };
static Link link=NONE;
static int smsTab=1;
static const char* chapter(int n);
static bool onTrial();
static const char* textMessage(int c){
  const char* notes[]={
    "I saved you a spot at the Pit. Come meet the Five. Torque has a loaner. All you need to bring is a steady hand.",
    "You made the clock. Wick has his Fathom on the line in Lantern Row. Win it and Torque has something else waiting for you.",
    "Mole knows the back streets of the Rookery by ear. He put up the Manticore. Give those corners some room.",
    "Static wants two laps through Glassworks. Same gates both times. The traffic will have other ideas.",
    "Halo is waiting at the Spire in a very heavy car. Give her space when she changes lanes.",
    "Idle took his coat off. Guess that makes it official. One long route around Halcyon for the Vanta.",
    "Line Champion. The Long Run is yours. Six pink slips are live on the board. Read the stake before you sign."
  };
  return notes[std::clamp(c,0,6)];
}
static Record data;
static bool hasSpace(){return data.count()<capacity;}
static Car rival(int i){
  if(i<0||i>=15)return {};
  if(data.held[i].id)return data.held[i];
  if((i<5&&data.chapter>i+1)||data.swap[i]){
    Car c=signature(5+((i*3+data.swap[i]+4)%10));
    c.origin=i;c.tune.accent=colors[i];c.col=(i%2)?0x454954:0x343b43;
    return c;
  }
  return signature(i);
}
static void sync(){
  auto &o=missions.owns;
  while(data.fleet.size()<o.size()){
    auto q=o[data.fleet.size()];data.append({q.first,q.second});
  }
}
static void refresh(int keep=0){
  auto &m=missions;
  m.owns.clear();for(auto&c:data.fleet)m.owns.push_back({c.kind,c.col});
  m.pick=std::max(0,data.find(keep));
  if(!m.owns.empty()){
    m.garage=m.owns[m.pick].first;m.garageCol=m.owns[m.pick].second;
  }else {m.giftGone=true;m.garage=VK_SPORT;m.garageCol=GARAGE_BLUE;}
}
static void resetUI();
static void restore(const Record &r){
  data=r;
  if(data.fleet.empty())sync();
  unsigned mask=0;
  for(int j=0;j<int(data.fleet.size());++j){
    auto &c=data.fleet[j];
    if(!c.id||data.find(c.id)!=j)c.id=data.next++;
    data.next=std::max(data.next,c.id+1);
    if(c.display>=0){
      if(mask&(1u<<c.display))c.display=-1;else mask|=1u<<c.display;
    }
  }
  if(data.find(data.active)<0)data.active=0;
  int i=data.find(data.active);
  if(i<0&&missions.pick<data.fleet.size())i=int(missions.pick);
  refresh(i>=0?data.fleet[i].id:0);
  resetUI();
}
static Tune buildAt(size_t pos){
  sync();if(pos>=data.fleet.size())return {};
  data.active=data.fleet[pos].id;return data.fleet[pos].tune;
}
}
