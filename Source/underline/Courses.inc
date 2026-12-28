// The registered lines. Each knot is a junction from the road survey, in
// metres (east, south). The control points on Garden Rise, Kiln, Sinter,
// Sundial and Orchid follow the diagonals exactly, including their bends.
namespace Raceway {
enum Format { SPRINT, CIRCUIT, TIME, SLIP };
constexpr int N=22;
struct Event {
  const char *name;
  Format mode;
  int district, rival;
  std::vector<vec2> knots;
};
static const Event card[]={
  {"Signal", TIME, DS_LOWMARKET, -1, {{-209,312},{320,312},{320,0}}},
  {"Glass Teeth", SPRINT, DS_LANTERN_ROW, 0, {{1110,-214},{690,-214},{690,119},{320,119},{320,312},{-68,312}}},
  {"Patch Cable", SPRINT, DS_ROOKERY, 1, {{690,1002},{460,1002},{460,850},{-625,850},{-780,735},{-780,312},{-940,312},{-940,119}}},
  {"Closed Loop", CIRCUIT, DS_GLASSWORKS, 2, {{1460,-1098},{1110,-1098},{1110,-862},{975,-737},{860,-650},{690,-537},{579,-428},{460,-335},{460,0},{1610,0},{1610,-981},{1460,-1098}}},
  {"On Credit", SPRINT, DS_SPIRE_CORE, 3, {{1110,-214},{1110,0},{-1540,0},{-1540,312}}},
  {"Line Champion", SPRINT, DS_SPAN, 4, {{-1540,-214},{-1540,0},{-780,0},{-780,-981},{-625,-1098},{1460,-1098},{1610,-981},{1610,735},{1460,850},{320,850},{320,0},{-780,0}}},
  {"Crane Shift", SPRINT, DS_BLACKWATER, 5, {{-780,645},{-381,645},{-209,521},{-68,395},{109,312},{109,119},{-488,119}}},
  {"Ash Collector", CIRCUIT, DS_CINDERFIELDS, 6, {{-1700,312},{-1370,312},{-1370,-110},{-1700,-110},{-1700,312}}},
  {"Floodlights", SPRINT, DS_STACKS, 7, {{1610,212},{975,212},{975,0},{1110,0},{1110,-110},{1285,-214},{1460,-335},{1610,-428},{1610,-737}}},
  {"Over Current", TIME, DS_CURRENT, -1, {{-209,-650},{-488,-650},{-488,-428},{-780,-428},{-780,0},{-381,0}}},
  {"Old Copper", CIRCUIT, DS_OLD_TOWN, 8, {{-1020,395},{-1020,119},{-860,119},{-860,395},{-1020,395}}},
  {"Low Water", SPRINT, DS_DROWNED_QUARTER, 9, {{1110,645},{1610,645},{1610,212},{1110,212},{1110,0},{690,0}}},
  {"Canopy Run", TIME, DS_GREENHOLLOW, -1, {{109,-862},{-625,-862},{-625,-537},{-488,-537},{-381,-650},{-209,-650},{-209,-737},{-68,-862},{320,-862}}},
  {"Two Phase", CIRCUIT, DS_GLASSWORKS, 10, {{975,-537},{1610,-537},{1610,-981},{975,-981},{975,-537}}},
  {"After Shift", SPRINT, DS_RUSTLINE, 11, {{-381,119},{-780,119},{-780,395},{-381,395},{-381,645},{-209,521},{-68,395},{109,312}}},
  {"Rope Burn", TIME, DS_ROOKERY, -1, {{320,925},{690,925},{690,1076},{460,1076},{460,850},{109,850}}},
  {"Marquee", SLIP, DS_LANTERN_ROW, 12, {{860,-214},{320,-214},{320,-335},{211,-428},{109,-537},{-68,-650},{-209,-737},{-209,-981}}},
  {"Glass Ceiling", SLIP, DS_SPIRE_CORE, 13, {{320,312},{320,-335},{460,-335},{579,-428},{690,-537},{860,-650},{975,-737},{1110,-862},{1110,-1098}}},
  {"White Noise", SLIP, DS_LOWMARKET, 14, {{109,312},{-68,395},{-209,521},{-381,645},{-381,735},{320,735},{320,212}}},
  {"Last Toll", SLIP, DS_SPAN, 5, {{-1700,0},{320,0},{320,-650}}},
  {"Furnace Door", SLIP, DS_CINDERFIELDS, 7, {{-1370,395},{-1700,395},{-1700,-110},{-1370,-110},{-1370,0},{-488,0}}},
  {"Night Ferry", SLIP, DS_BLACKWATER, 9, {{-625,645},{-381,645},{-209,521},{-68,395},{109,312},{690,312},{690,-110}}},
};
static_assert(std::size(card)==N);
static const Event &event(int id) { return card[id]; }

// Keep the signed junctions exactly where a driver turns. A service gate
// on a straight belongs between crossings, well beyond the zebra stripes,
// not at a cross street that looks like the next turn. Sample safe sites
// two metres apart, then solve the whole leg together so a displaced gate
// cannot create a double gate immediately before the apex.
static float crossingClearance(vec2 p){
  float clear=1e6f;
  for(const auto &n:gMap.node){
    float x=fabsf(n.p.x-p.x),z=fabsf(n.p.z-p.y);
    if(x>65||z>65)continue;
    float dx=std::max(0.f,x-n.rx),dz=std::max(0.f,z-n.rz);
    clear=std::min(clear,dx*dx+dz*dz);
  }
  return sqrtf(clear);
}
static vec2 gridPoint(const Event &e){
  const auto &k=e.knots;
  vec2 aim=norm(k[1]-k[0]);
  if(e.mode!=CIRCUIT)return k.front()+aim*36.f;
  // Leave the final bend behind before re-crossing the start/finish.
  for(float dist:{90.f,82.f,74.f,98.f,66.f,112.f,122.f,60.f}){
    vec2 p=k.front()+aim*dist;
    if(crossingClearance(p)>=16.f)return p;
  }
  return k.front()+aim*64.f;
}
static void leg(std::vector<vec3> &g,vec2 a,vec2 b,bool bend){
  float length=len(b-a);
  auto put=[&](vec2 p){g.push_back({p.x,.44f,p.y});};
  if(length<=202.f){put(b);return;}
  vec2 dir=norm(b-a);
  struct Site{float metres,cost;int back;};
  std::vector<Site> sites{{0,0,-1}};
  for(int step=1;step<=int(ceilf(length*.5f));++step){
    float x=std::min(length,2.f*step);
    bool last=x>=length;
    float clear=last?100:crossingClearance(a+dir*x);
    if(!last&&(clear<14||length-x<78||x<78))continue;
    float best=1e9f;
    int link=-1;
    for(int j=int(sites.size())-1;j>=0;--j){
      float gap=x-sites[j].metres;
      if(gap>204)break;
      if(gap<78)continue;
      float delta=gap-164.f;
      // Preserve a comfortable braking approach to the next signed turn.
      float shortfall=last&&bend?std::max(0.f,138.f-gap):0;
      float penalty=std::max(0.f,25.f-clear);
      float cost=sites[j].cost+delta*delta+shortfall*shortfall*1.6f+penalty*penalty*4.f;
      if(cost<best){best=cost;link=j;}
    }
    if(link>=0)sites.push_back({x,best,link});
  }
  if(sites.back().metres<length){
    // Defensive fallback if a later city revision invalidates a leg.
    int n=int(ceilf(length/188.f));
    for(int j=1;j<n;++j)put(a+dir*(length*j/n));
  }else{
    auto start=g.size();
    for(int j=sites.back().back;j>0;j=sites[j].back)put(a+dir*sites[j].metres);
    std::reverse(g.begin()+start,g.end());
  }
  put(b);
}
static std::vector<vec3> course(int id){
  const auto &e=event(id);
  const auto &k=e.knots;
  vec2 p=gridPoint(e);
  std::vector<vec3> g{{p.x,.44f,p.y}};
  for(size_t j=1;j<k.size();j++){
    vec2 dest=k[j];
    bool last=j==k.size()-1;
    if(last && e.mode!=CIRCUIT)dest=dest-norm(dest-p)*28.f;
    leg(g,p,dest,!last||e.mode==CIRCUIT);
    p=dest;
  }
  return g;
}
static float distance(int id){
  const auto &e=event(id);
  float d=0;
  for(size_t i=1;i<e.knots.size();i++)d+=len(e.knots[i]-e.knots[i-1]);
  return e.mode==CIRCUIT?d*2:d-64;
}
static float limit(int id,int level){
  if(event(id).mode!=TIME)return 0;
  constexpr float pace[]={11.5f,14.f,16.5f,19.f};
  return ceilf(distance(id)/(id==0?9.f:pace[std::clamp(level,0,3)])+
      4.f*(event(id).knots.size()-2)+5.f);
}
static float targetSpeed(int id,int level){
  // This is the target of Driver::drive. It still brakes for turns,
  // encounters traffic and shares the existing out-of-sight recovery.
  constexpr float boss[]={0,17,20,23,29,31};
  constexpr float bracket[]={16,20,25,30};
  if(id<6)return boss[id];
  float speed=bracket[std::clamp(level,0,3)];
  if(event(id).district==DS_OLD_TOWN)speed*=.88f;
  return speed;
}
}
