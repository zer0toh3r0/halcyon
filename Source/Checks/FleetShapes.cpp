// No renderer, textures or GL. Project the solid body, separately scaled on each axis.
// Comparing depth maps rejects repaints, wheel swaps and uniform or anisotropic resizing.
#include "halcyon/Edition.inc"
namespace HAL {
namespace FleetAudit {
constexpr int N=192;
struct Sample { float lo=2,hi=-1; };
using Grid=std::vector<Sample>;
struct Surface {
  Grid mask=Grid(3*N*N);
  std::vector<vec3> points;
  void shell(const Mesh &m){
    for(size_t t=0;t<m.i.size();t+=3){
      auto mat=m.v[m.i[t]].m[0];
      if(mat==M_SIGN||mat==M_GLOW||mat==M_SCREEN)continue;
      for(size_t v=t;v<t+3;++v)points.push_back(m.v[m.i[v]].p);
    }
  }
  void build(int k){
    if(roadCar(k)){
      VehicleMeshes pack;makeVehicle(k,pack);
      auto &b=pack.m[0];shell(b.body);
      for(int p=0;p<VP_N;p++)if(p<VP_WHEEL_FL||p>VP_WHEEL_RR){shell(b.part[p]);shell(b.pane[p]);}
      for(auto &m:b.dpane)shell(m);
    }else{
      Mesh m[BP_N];BikeArt::make(bikeIdx(k),2,m);
      for(int p:{BP_BODY,BP_BARS,BP_LEGS,BP_ARM})shell(m[p]);
    }
    vec3 mn{100,100,100},mx{-100,-100,-100};
    for(auto p:points){
      mn={std::min(mn.x,p.x),std::min(mn.y,p.y),std::min(mn.z,p.z)};
      mx={std::max(mx.x,p.x),std::max(mx.y,p.y),std::max(mx.z,p.z)};
    }
    auto d=mx-mn;if(d.x<.1f||d.y<.1f||d.z<.1f)std::exit(83);
    for(auto &p:points){p=p-mn;p={p.x/d.x,p.y/d.y,p.z/d.z};}
    for(int view=0;view<3;view++){
      auto map=[&](vec3 p){
        if(view==1)p={p.x,p.z,p.y};
        if(view==2)p={p.z,p.y,p.x};
        return vec3{p.x*N,p.y*N,p.z};
      };
      for(size_t i=0;i<points.size();i+=3){
        auto a=map(points[i]),b=map(points[i+1]),c=map(points[i+2]);
        auto U=b-a,V=c-a;float det=U.x*V.y-U.y*V.x;
        if(fabsf(det)<1e-8f)continue;
        int x0=std::max(0,int(std::min({a.x,b.x,c.x}))),x1=std::min(N-1,int(std::max({a.x,b.x,c.x})));
        int y0=std::max(0,int(std::min({a.y,b.y,c.y}))),y1=std::min(N-1,int(std::max({a.y,b.y,c.y})));
        for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
          float dx=x+.5f-a.x,dy=y+.5f-a.y;
          float u=(dx*V.y-dy*V.x)/det,v=(dy*U.x-dx*U.y)/det;
          if(u<0||v<0||u+v>1)continue;
          float z=a.z+u*U.z+v*V.z;
          auto &s=mask[(view*N+y)*N+x];s.hi=std::max(s.hi,z);s.lo=std::min(s.lo,z);
        }
      }
    }
    std::vector<vec3>().swap(points);
    fprintf(stderr,"BODY %02d %.4f %.4f %.4f\n",k,d.x,d.y,d.z);
  }
  double difference(const Surface &b)const{
    double sum=0;int area=0;
    for(size_t i=0;i<mask.size();i++){
      auto p=mask[i],q=b.mask[i];
      if(p.hi<0&&q.hi<0)continue;
      ++area;
      if(p.hi<0||q.hi<0)sum+=1;
      else sum+=.5*(fabsf(p.hi-q.hi)+fabsf(p.lo-q.lo));
    }
    return area?sum/area:0;
  }
};
}
}
int main(){
  using namespace HAL;
  std::vector<FleetAudit::Surface> cars(VK_N);
  for(int k=0;k<VK_N;k++)cars[k].build(k);
  int comparisons=0,failed=0;
  for(int i=0;i<VK_N;i++)for(int j=0;j<i;j++){
    double score=cars[i].difference(cars[j]);
    fprintf(stderr,"PAIR %d %d %.8f\n",i,j,score);
    comparisons++;
    if(i>=VK_PEBBLE&&score<.001)failed++;
  }
  fprintf(stderr,"SHAPES %d pairs / %d new repeats\n",comparisons,failed);
  return failed?91:0;
}
