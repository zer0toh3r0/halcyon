// Included inside HAL. Suspect ray ids are separate from law, civilian
// and mission slot ids. Only career code may interpret these values.
struct Snap;
struct Vehicle;
namespace NW {
enum FieldJob {STANDBY, CITATION, RUNNER, STOP, GETAWAY, HOLDOUT, SURVEY, WARRANT, INTERCEPT, SEIZURE, FINAL_ARREST, WELFARE};
enum FieldOrder {ASSIST, COVER, DRIVE, CRUISER, TEETH, BLOCK, TACTICAL, WATCHER, WARDEN, KESTREL, GLASS, DETAIL, REISSUE, CARRIER, FINE};
void fieldBegin(int type,vec3 point,int variant=0);
int fieldTick(Input &k,float dt);
void fieldDrive(float dt);
void fieldClear();
void fieldDraw(MB &b,const Snap &s,const View &v);
bool fieldOwns(const Vehicle &c);
bool fieldCommand(int id,int district=-1);
int fieldVehicle();
bool fieldDriving(int id);
void fieldPose(Snap &s);
bool fieldTool(MB &b,const Snap &s);
bool fieldEyes(MB &b,const View &v,const Snap &s);
struct FieldReadout {
  std::string label;
  float progress=0,meters=0,cooldown=0;
  bool hostile=false,active=false;
};
FieldReadout fieldReadout();
bool chiefCar(int id);
vec3 fieldTarget();
std::string fieldPrompt();
std::string fieldNotice();
int fieldTrace(vec3 o,vec3 d,float &distance);
void fieldStrike(int id,vec3 p,vec3 dir,float power,int by);
bool fieldAim(int id,vec3 &at);
}
