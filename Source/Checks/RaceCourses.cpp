// Standalone survey, does not create a game window or touch any player data.
#include "halcyon/Core.hpp"
#include "missions/Race.hpp"
#include "render/Mesh.hpp"
namespace HAL {
#include "world/Map.inc"
#include "underline/Courses.inc"
#include "underline/Compass.inc"
}
int main(){
  using namespace HAL;
  using namespace HAL::Raceway;
  gMap.build();
  unsigned mask=0,drivers=0,slips=0,formats=0;
  int fails=0,total=0,midBlock=0;
  float minSpace=1000,maxSpace=0,minClear=1000;
  auto require=[&](bool ok,const char* label){
    if(!ok){printf("FAIL %s\n",label);++fails;}
  };
  for(int id=0;id<N;id++){
    auto &ev=event(id);
    Race q;
    q.gate=course(id);
    q.laps=ev.mode==CIRCUIT?2:1;
    float metres=0;unsigned districts=0;
    for(int j=1;j<=q.last();j++){
      q.at=j;
      vec3 a=q.g(j-1),b=q.g(j),span=b-a;
      metres+=len(span);++total;
      minSpace=std::min(minSpace,len(span));maxSpace=std::max(maxSpace,len(span));
      require(len(span)>=60 && len(span)<=205,"gate spacing");
      bool fixed=false;
      for(auto junction:ev.knots)if(len(junction-vec2{b.x,b.z})<.1f)fixed=true;
      if(!fixed){
        float margin=crossingClearance({b.x,b.z});
        if(margin<13.95f)printf("JUNCTION %s %d at %.1f,%.1f, margin %.1f\n",ev.name,j,b.x,b.z,margin);
        require(margin>=13.95f,"clear of intersection");
        minClear=std::min(minClear,margin);++midBlock;
      }
      Reading h=readGate(q,a,norm(span));
      require(h.valid && len(h.point-b)<.001f&&fabsf(h.bearing)<.001f,"required target");
      require(h.finish==(j==q.last()),"correct lap and finish");
      if(!h.finish)require(dot(h.exit,norm(flat(q.g(j+1)-b)))>.999f,"following direction");
      // A lane lookup alone would miss a route cutting across a block
      // between two junctions. Survey along each leg at one metre intervals.
      for(float i=0;i<len(span);i+=1){
        vec3 p=a+norm(span)*i;
        districts|=1u<<districtAt(p);
        bool ok=false;
        for(auto &r:gMap.road){
          vec3 road=r.p.back()-r.p.front();
          float t=dot(p-r.p.front(),road)/len2(road);
          if(t<-.001f||t>1.001f||len2(flat(p-(r.p.front()+road*t)))>.01f)continue;
          ok=true;break;
        }
        if(!ok){printf("OFF ROAD %s %d %.1f %.1f\n", ev.name,j,p.x,p.z);++fails;break;}
      }
    }
    q.at++;
    require(!readGate(q,{},{1,0,0}).valid,"past finish");
    q.at=1;q.over=true;
    require(!readGate(q,{},{1,0,0}).valid,"failed or finished");
    require(fabsf(metres-distance(id))<.2f,"board distance");
    require(districts&(1u<<ev.district),"host district");
    printf("%02d %-18s %2d gates %5.0fm districts %04x",id,ev.name,q.last(),metres,districts);
    if(ev.mode==TIME)printf(" solo %.0fs / %.0fs",limit(id,0),limit(id,3));
    else printf(" target %.1f / %.1fm/s",targetSpeed(id,0),targetSpeed(id,3));
    printf("\n");
    if(id>=6){
      mask|=districts;
      formats|=1u<<ev.mode;
      if(ev.rival>=5&&ev.rival<15){
        drivers|=1u<<(ev.rival-5);
        if(ev.mode==SLIP)slips|=1u<<(ev.rival-5);
      }
    }
    if(id>0&&id<6)require(ev.rival==id-1,"boss order");
  }
  require(mask==(1u<<DS_COUNT)-1 && formats==15,"all districts and formats");
  require(drivers==1023&&__builtin_popcount(slips)>=5,"community drivers and slip prizes");
  Race check;check.gate={{0,0,0},{80,4,0},{80,9,65},{76,0,0}};
  require(readGate(check,{0,0,0},{1,0,0}).turn>1.56f,"right turn uphill");
  check.at=2;
  require(fabsf(readGate(check,{80,4,0},{0,0,1}).turn)>2.58f,"hairpin");
  require(!readGate(Race{},{},{1,0,0}).valid,"no free-roam pointer");
  int cases=0;
  for(float aspect:{16.f/9,64.f/27,32.f/9}){
    float w=720*aspect,h=720;
    for(float fov:{.74f,1.f,1.28f})for(float pitch:{-.65f,0.f,.65f}){
      vec3 f={cosf(pitch),sinf(pitch),0};
      vec3 up={-sinf(pitch),cosf(pitch),0};
      for(float y:{-36.f,0.f,36.f})for(int a=0;a<360;a++){
        vec3 ray=yawDir(a*PI/180.f)*30.f+vec3{0,y,0};
        auto cue=edge(ray,f,up,fov,w,h);++cases;
        if(dot(ray,f)<0)require(cue.visible,"behind camera");
        if(!cue.visible)continue;
        require(cue.at.x>=50&&cue.at.x<=w-50&&cue.at.y>=18&&cue.at.y<=h-18,"edge safe area");
        require(fabsf(len(cue.heading)-1)<.01f,"unit edge arrow");
        if(fabsf(ray.z)>.1f)require(cue.heading.x*ray.z>0,"edge horizontal sign");
        if(dot(ray,f)>.1f)require(cue.heading.y*dot(ray,up)<=.001f,"edge vertical sign");
      }
    }
  }
  printf("%d mid-block/finish gates, minimum clearance %.1fm, spacing %.1f..%.1fm\n",midBlock,minClear,minSpace,maxSpace);
  printf("Coverage %04x / %d gates / %d projection samples / %d failures\n",mask,total,cases,fails);
  return fails==0?0:1;
}
