// The only persistent cursor is the next unfinished beat. Missions and scenes
// are restarted at their own boundaries, never part way through a chase.
namespace NW {
static constexpr const char *titles[]={"Recruit","Beat Officer","Patrol Officer","Pursuit Officer","Detective","Sergeant","Lieutenant","Captain","Deputy Chief","Chief of Police"};
static constexpr const char *chapters[]={"Report for Duty","The Beat","Lights","The Chase","Ridge Street","After the Rain","The Watch","The Glass","The Long Night","The Chief's Watch"};
static constexpr const char *films[]={"The intake desk","Unit 26","A clean street","Patrol Officer","The courier","Pursuit Officer","Two coffees","For Lyle Sato","Detective","The black box","Hold the door","End of watch","Sergeant","The liaison","The first report","Lieutenant","Incident command","Captain","Uncut","The public hearing","Deputy Chief","The Long Night","Open channel","The witness","Chief of Police","The Chief's Watch"};
enum Special{ANNEX=30,ESCAPE,VAULT,POLICY,END};
struct Docket{int job,site;const char *objective;};
static constexpr Docket story[]={
  {100,1,"Intake"},{101,1,"First ride"},
  {WELFARE,1,"Check on the night clerk"},{CITATION,1,"Settle the Lantern Row dispute"},{RUNNER,1,"Recover the stolen pass"},
  {102,1,"Debrief"},{103,1,"Promotion"},
  {STOP,1,"Stop the courier on Mirror Quay"},{GETAWAY,2,"Intercept the stolen car"},
  {104,1,"The courier"},{105,1,"Promotion"},
  {INTERCEPT,9,"Stop the courier before the toll gates"},{SURVEY,4,"Recover the Ridge Street manifest"},
  {106,1,"Meet Wren"},{107,4,"Sato memorial"},{108,1,"Promotion"},
  {SURVEY,4,"Trace the missing Warden serial"},{WARRANT,4,"Serve the evidence warrant"},
  {ANNEX,4,"Enter the Ridge Street evidence annex"},{109,4,"Read the recorder"},{VAULT,4,"Break the CED seal"},
  {110,4,"Ridge Street"},{ESCAPE,4,"Carry the drive out through the service tunnel"},{111,1,"End of watch"},
  {112,1,"Promotion"},{113,1,"After the Rain"},
  {HOLDOUT,3,"Secure the log keeper's workshop"},{SURVEY,5,"Match Nand's original dispatch log"},
  {114,1,"The first report"},{115,1,"Promotion"},
  {STOP,8,"Identify the CED transport"},{SEIZURE,7,"Hold the harbour for the city watch"},
  {116,0,"Incident command"},{117,0,"Promotion"},
  {WARRANT,5,"Secure the unedited Watcher feed"},{118,0,"Uncut"},
  {INTERCEPT,6,"Stop the convoy carrying the exhibits"},{119,0,"Hearing"},{120,0,"Promotion"},
  {121,0,"Command briefing"},{SEIZURE,10,"Keep the records depot online"},{INTERCEPT,9,"Intercept Renn's convoy"},
  {FINAL_ARREST,0,"Take Halvard Renn into custody"},{122,0,"Broadcast"},{123,0,"Retirement"},{124,0,"Confirmation"},{125,0,"Handover"},
  {POLICY,0,"Set the future of CED"},{END,0,"Watch Command"}
};
constexpr int endBeat=int(std::size(story))-1;
static int filmRank(int n){constexpr int award[]={0,3,5,8,12,15,17,20,24};for(int i=0;i<9;i++)if(n==award[i])return i+1;return 0;}
static int earned(int cursor){
 int r=0;for(int i=0;i<cursor;i++)r=std::max(r,filmRank(story[i].job-100));return r;
}
static bool passed(int id,int cursor){for(int i=0;i<cursor;i++)if(story[i].job==id+100)return true;return false;}
struct Record {
 int next=0,trust=50,merit=0,arrests=0,calls=0,policy=0,badge=0,station=1,kit=0;
 int ops=0,operation=0,district=1,stage=0,shift=0;
 std::array<int,14> patrol{1,1,1,1,1,1,1,1,1,1,1,1,1,1};
};
static Record file;
static bool stored=false,damaged=false,saveError=false;
static std::string filePath;
static constexpr const char *saveName="nightwatch-duty.txt";
static std::string encode(const Record&d){
 std::string s=fmt("NW02 %d %d %d %d %d %d %d %d %d %d %d %d %d %d",d.next,d.trust,d.merit,d.arrests,d.calls,d.policy,d.badge,d.station,d.kit,d.ops,d.operation,d.district,d.stage,d.shift);
 for(int n:d.patrol)s+=" "+std::to_string(n);
 return s+" END\n";
}
static bool decode(const std::string &s,Record &d){
 if(s.size()>512||s.compare(0,5,"NW02 "))return false;
 const char *p=s.c_str()+5;
 auto get=[&](int&v,int lo,int hi){
   if(*p<'0'||*p>'9')return false;
   int x=0;while(*p>='0'&&*p<='9'){if(x>10000000)return false;x=x*10+(*p++-'0');}
   if(*p++!=' '||x<lo||x>hi)return false;v=x;return true;
 };
 Record r;
 if(!get(r.next,0,endBeat)||!get(r.trust,0,100)||!get(r.merit,0,999999)||!get(r.arrests,0,999999)||
    !get(r.calls,0,999999)||!get(r.policy,0,2)||!get(r.badge,1,99999)||!get(r.station,0,13)||
    !get(r.kit,0,earned(r.next))||!get(r.ops,0,999999)||!get(r.operation,0,4)||!get(r.district,0,13)||
    !get(r.stage,0,2)||!get(r.shift,0,999999))return false;
 for(auto &x:r.patrol)if(!get(x,0,2))return false;
 if(s!=encode(r)||(r.next==endBeat)!=(r.policy!=0)||(r.operation>1&&r.next!=endBeat))return false;
 d=r;return true;
}
static void loadFile(){
 if(duty)return;
 filePath=saves.dir;std::string data=Saves::readBounded(filePath+"/"+saveName);
 file=Record{};stored=decode(data,file);damaged=!data.empty()&&!stored;saveError=false;
}
bool save(){
 if(!duty)return true;
 if(filePath.empty()||filePath!=saves.dir)return false;
 bool ok=Saves::write(filePath,saveName,encode(file));saveError=!ok;if(ok)stored=true;
 return ok;
}
int rank(){return duty?earned(file.next):0;}
int uniform(){return duty?(file.kit?file.kit:rank()):0;}
bool partner(){return duty&&passed(0,file.next)&&!passed(10,file.next);}
bool reform(){return duty&&file.policy==1;}
int presence(int district){return duty&&rank()==9&&district>=0&&district<14?file.patrol[district]:1;}
void conduct(int delta){
 file.trust=std::clamp(file.trust+delta*3,0,100);file.merit=std::clamp(file.merit+delta,0,999999);
}
void custody(){file.arrests=std::min(999999,file.arrests+1);}
static vec3 door(int station){auto q=HCPD::station(station).p;q.z-=4.15f;return q;}
static vec3 lobbyExit(int station){auto p=HCPD::station(station).p;p.z+=1.45f;return p;}
static int nearDoor(){if(hero.mode!=PM_FOOT)return -1;for(int d=0;d<14;++d)if(len(hero.p-door(d))<4.f)return d;return -1;}
static const char *denied(){
 if(LC::mission||LC::opening||LC::scene||missions.cur>=0||missions.talking())return "Finish your current job first";
 if(Raceway::active()||UL::scene>=0||UL::onTrial()||Bay::room>=0||UL::menu.page)return "Finish the race or test drive first";
 if(hero.heat>0||police.tier||!police.calls.empty())return "Lose the police before applying";
 if(hero.dead||hero.busted||under::run.on()||visitHall.active()||(hero.mode!=PM_FOOT&&!hero.riding()))return "Return to the street on foot or by car";
 if(hero.riding()&&len(hero.v)>1.1f)return "Park your vehicle first";
 if(saves.off||saves.dir.empty()||saves.pendingOpening)return "A writable campaign slot is required";
 return nullptr;
}
static int radio=-1,filmCue=-1;
static float quiet=0,radioLeft=0;
static unsigned voiceTicket=0;
static void silent(){
 if(voiceTicket&&LCVoice::playing(voiceTicket))LCVoice::stop();
 voiceTicket=0;radio=-1;radioLeft=0;
}
static void resetSet();
static void startBeat();
static void openScreen(int page=0);
static bool launched=false;
static int agency=1;
static float clockT=0;
static std::string note;
static float noteT=0;
static void notice(const std::string&s,float duration=3){note=s;noteT=duration;}
}
