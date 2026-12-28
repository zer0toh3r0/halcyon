// The gate is closed until a valid free-roam handoff. No new save slot, vehicle kind or campaign IDs.
namespace NW {
static bool duty=false,screen=false,request=false,joining=false;
static int scene=-1,room=-1;
bool active(){return duty;}
bool interior(){return room>=0||scene>=0;}
bool chiefCar(int);
int rank(),uniform(),presence(int);
bool partner(),reform(),save();
void conduct(int),custody(),fieldRadio(int);
static bool patrolOnly=false;
static const char *houseName(int);
static int dutyDestination();
static vec3 door(int);
static const char *travelBlock();
static void travelPrecinct(int,vec3,float);
}
