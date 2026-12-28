// Standalone. Uses the real Halcyon lane graph, lease registry and gate data.
#include "halcyon/Core.hpp"
#include "missions/Race.hpp"
#include "render/Mesh.hpp"
namespace HAL {
#include "world/Map.inc"
#include "underline/Courses.inc"
}
int main(){
  using namespace HAL;
  gMap.build();
  int failed=0, gates=0;
  auto bad=[&](int i,const char* why){fprintf(stderr,"FAIL %s: %s\n",DS_NAME[i],why); ++failed;};
  for(int i=0;i<DS_COUNT;i++){
    auto p=HCPD::station(i),q=HCPD::corner(i);
    auto s=HCPD::precincts[i];
    auto b=gMap.blockAt(p.p.x,p.p.z-5);
    if(!b||b->i!=s.avenue||b->n!=s.street||b->x0>s.left||b->x1<s.right||b->z1<s.front+6)bad(i,"outside lease");
    float roadMargin=1000,anchorMargin=1000,gateMargin=1000;
    for(auto at:{p.p,q.p,q.p-vec3{2.2f,0,0},q.p+vec3{2.2f,0,0}}){
      if(districtAt(at)!=i||!halLand(at.x,at.z))bad(i,"site district");
      for(auto&r:gMap.road){
        auto a=r.p.front(),t=flat(r.p.back()-a);
        float margin=len(flat(at-a)-t*sat(dot(flat(at-a),t)/len2(t)))-r.hw;
        roadMargin=std::min(roadMargin,margin);
      }
    }
    auto clear=[&](vec3 at){
      float dx=std::max({s.left-at.x,0.f,at.x-s.right});
      float dz=std::max({s.front-6-at.z,0.f,at.z-s.front-1.f});
      return sqrtf(dx*dx+dz*dz);
    };
    for(int j=0;j<Bay::count;j++)anchorMargin=std::min(anchorMargin,clear(Bay::door(j)));
    for(int j=0;j<ChromeArt::count;j++)anchorMargin=std::min(anchorMargin,clear(ChromeArt::point(j)));
    for(auto& d:venues)anchorMargin=std::min(anchorMargin,clear(d.foot()));
    for(int j=0;j<H_STOP_N;j++)anchorMargin=std::min(anchorMargin,clear(hStopPoint(j)));
    for(int j=0;j<Raceway::N;j++){
      auto path=Raceway::course(j);
      Race event; event.gate=path; event.laps=Raceway::event(j).mode==Raceway::CIRCUIT?2:1;
      for(int k=1;k<=event.last();++k) {
        if(i==0)++gates;
        auto a=event.g(k-1),delta=event.g(k)-a;
        int n=(int)ceilf(len(delta));
        for(int h=0;h<=n;h++)gateMargin=std::min(gateMargin,clear(a+delta*(float(h)/std::max(n,1))));
      }
    }
    int lane=gMap.nearest(p.bay,nullptr,{},false,3);
    if(lane<0)bad(i,"no dispatch lane");
    if(roadMargin<3)bad(i,"road clearance");
    if(anchorMargin<6)bad(i,"public door clearance");
    if(gateMargin<9)bad(i,"route clearance");
    printf("%02d %s at %.1f %.1f / corner %.1f %.1f / %s / roads %.1f doors %.1f courses %.1f m\n",
      i,p.name,p.p.x,p.p.z,q.p.x,q.p.z,gMap.nameAt(p.bay),roadMargin,anchorMargin,gateMargin);
  }
  printf("%d stations, %d posts, %d crossings, %d faults\n",DS_COUNT,DS_COUNT,gates,failed);
  return failed||gates!=382;
}
