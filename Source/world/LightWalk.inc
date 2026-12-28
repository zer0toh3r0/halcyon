// The Light Walk. One stamp per neighbourhood. Every projection is fixed
// to an actual pedestrian link, never a camera-relative spawn or a collider.
namespace LightWalk {
enum Form {BROOD, MANTA, LOTUS, CLOCK, CARP, MOTH, FOUNDRY, FORMS};
struct Show { const char *name; int form,alt; unsigned core,edge; };
static constexpr Show programs[]={
  {"APHELION", CLOCK, MOTH, 0x4ab4ff,0xffcb70},
  {"AFTERGLOW", MOTH, BROOD, 0xff236b,0x89dcff},
  {"GOLD RUSH", CARP, LOTUS, 0xff7632,0x4bffe0},
  {"REDLINE", FOUNDRY, CLOCK, 0xff4b17,0xffd697},
  {"FIREFLY", MOTH, LOTUS, 0xffa45a,0xff5283},
  {"NANOBLOOM", LOTUS, CLOCK, 0x39e9fc,0xc0adff},
  {"SEED BANK", LOTUS, MOTH, 0x7aff66,0xffee86},
  {"GHOST NET", MANTA, CARP, 0x319cff,0x6fffdc},
  {"UNDERTOW", BROOD, MANTA, 0x04eabb,0x76adff},
  {"PARALLAX", CLOCK, MANTA, 0xff5646,0xffdf8f},
  {"IGNITION", FOUNDRY, MOTH, 0xff7926,0xffde39},
  {"ABYSSAL", BROOD, MANTA, 0x8d62ff,0x4effe9},
  {"SILK ROAD", CARP, CLOCK, 0xffad39,0x44fbc9},
  {"SKY HOOK", MANTA, FOUNDRY, 0x419aff,0xff654b}
};
static_assert(std::size(programs)==DS_COUNT);
struct Site {
  vec3 p,along;
  int district,form;
  float phase;
  bool active=false;
  bool seen()const{return Chrome::rig.prints & (1<<district);}
};
static std::vector<Site> atlas;
static std::vector<int> nearby;
static vec3 last;
static float timer=0, flash=0;
static int success=-1;
static int count(){int n=0; for(int i=0;i<DS_COUNT;i++)n+=(Chrome::rig.prints>>i)&1; return n;}
static void reset(){
  nearby.clear();timer=flash=0;success=-1;
  for(auto &site:atlas)site.active=false;
}
static void init(){
  atlas.clear();reset();
  // Reserve a view from the arrival walk first. Fill the longer avenues
  // with a staggered pattern. Opposite footways share one spacing budget.
  struct Point {vec3 p,d; float key;};
  std::vector<Point> pool;
  Rng r{790374};
  for(int k=0;k<int(life.net.link.size());k++){
    const auto &l=life.at(k);
    if(k>l.rev||l.kind==WalkNet::CROSS||l.len<13||fabsf(l.d.y)>.04f) continue;
    int cells=std::max(1,int((l.len+30)/48));
    for(int j=0;j<cells;j++){
      vec3 p=l.p+l.d*(l.len*(j+r.r(.32f,.68f))/cells);
      if(fabsf(p.y-CURB)>.19f)continue;
      int district=districtAt(p);
      float d=len(flat(p-districtArrival(district)));
      float score=d<40?fabsf(d-23.f)*.018f:r.r(.42f,1.42f);
      float home=len(p-hDoorstep);
      if(home<10||d<7)continue;
      if(home<26)score=-1+fabsf(home-17)*.02f;
      pool.push_back({p,l.d,score});
    }
  }
  std::sort(pool.begin(),pool.end(),[](auto &a,auto &b){return a.key<b.key;});
  for(auto &a:pool){
    int d=districtAt(a.p);
    float spacing=d==DS_LANTERN_ROW||d==DS_LOWMARKET||d==DS_ROOKERY?59.f:
                  d==DS_CINDERFIELDS||d==DS_SPAN?95.f:77.f;
    if(std::any_of(atlas.begin(),atlas.end(),[&](const Site &b){return len2(a.p-b.p)<spacing*spacing;}))continue;
    bool reserved=false;
    for(auto &s:Kit::counters)if(len2(s.pos-a.p)<49)reserved=true;
    for(int i=0;i<ChromeArt::count;i++)if(len2(a.p-ChromeArt::point(i))<80)reserved=true;
    for(auto &door:venues)if(len2(door.foot()-a.p)<42)reserved=true;
    for(auto &actor:life.posts())if(len2(actor.p-a.p)<22)reserved=true;
    if(reserved)continue;
    const auto &work=programs[d];
    int form=a.key<.4f||r.chance(.57f)?work.form:work.alt;
    atlas.push_back({a.p,a.d,d,form,r.r(0,TAU)});
  }
}
// Only query loaded tiles. A demolished pavement kills its projector.
static bool usable(const Site &s) {
  vec3 p=s.p;
  if(!Life::stand(p)||fabsf(p.y-s.p.y)>.077f||len2(flat(p-s.p))>.008f)return false;
  if(Life::blocked(s.p,.57f)||Life::blocked(s.p+vec3{0,2.1f,0},1.20f))return false;
  if(!W.clear(s.p+vec3{0,.2f,0},s.p+vec3{0,4.35f,0}))return false;
  return true;
}
static void step(float dt){
  flash=std::max(0.f,flash-dt);
  if((timer-=dt)>0&&len2(last-hero.p)<100)return;
  timer=.52f;last=hero.p;
  nearby.clear();
  for(int i=0;i<int(atlas.size());++i){
    auto &a=atlas[i];
    if(len2(a.p-hero.p)>118*118)continue;
    a.active=usable(a);
    if(a.active)nearby.push_back(i);
  }
  // An occasional upward glance. Don't steal a pedestrian from their
  // conversation, an emergency, a performance or their current target.
  for(int i:nearby){
    auto &s=atlas[i];
    if(len2(s.p-hero.p)>42*42)continue;
    bool camera=false;
    for(const auto &q:life.folk())
      if(Life::stopped(q)&&q.act==Life::AC_PHOTO&&len2(q.p-s.p)<100)camera=true;
    for(auto &n:life.folk()){
      if(!n.on||n.mode!=Life::M_WALK||n.mate>=0||n.puppet||n.eyeT>0||n.hp<.99f||n.dread||n.jog||n.hold||n.rag>=0)continue;
      vec3 d=s.p-n.p;
      if(len2(d)>55||len2(d)<8||dot(d,n.dir)<.2f||((n.id+int(gTime*1.9f))%13))continue;
      if(!W.clear(n.p+vec3{0,1.55f,0},s.p+vec3{0,2.64f,0}))continue;
      if(!camera && !hero.stars() && len2(hero.p-n.p)>9 && fabsf(n.lat)>.47f &&
         life.freeWalker(n) && len2(d)>15 && (n.tourist || (n.id%4)==1)){
        // Keep photographers at the edge where they were already walking.
        Life::faceStop(n,Life::AC_PHOTO,n.p,Life::toYaw(d),3.7f);
        life.look(n,s.p+vec3{0,2.66f,0},3.7f);
      }else life.look(n,s.p+vec3{0,2.66f,0},1.46f);
      break;
    }
  }
}
static int closest(bool scan){
  int best=-1;
  float score=1e9f;
  for(int i:nearby){
    auto &a=atlas[i];
    float d=len2(a.p-hero.p);
    if(scan){
      vec3 v=a.p+vec3{0,2.6f,0}-(hero.p+vec3{0,1.52f,0});
      if(a.seen()||d>14*14||(d>8&&dot(norm(v),hero.look)<.35f)||
         !W.clear(hero.p+vec3{0,1.52f,0},a.p+vec3{0,2.6f,0}))continue;
    }else if(a.seen())d+=20000;
    if(d<score){score=d;best=i;}
  }
  return best;
}
#include "world/Projections.inc"
}
