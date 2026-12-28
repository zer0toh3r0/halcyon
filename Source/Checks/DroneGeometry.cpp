#include "world/DroneModels.hpp"
#include <cstdio>
// Validate both directions of rotation and all three production detail levels.
// Check the entire swept disk against the narrowest part of the fan housing.
using namespace HAL;
using namespace HAL::DroneModels;
int main() {
  int failed=0;
  for(int type=0; type<4; ++type) for(auto detail:{STREET,BLOCK,DISTANT}){
    int vertices=0,triangles=0, bad=0, mismatches=0;
    for(int k=0;k<COUNT;k++){
      if(detail==DISTANT&&(k==IMPELLER||k==REVERSE))continue;
      int copies=((k==IMPELLER||k==REVERSE)&&!type)?2:1;
      Mesh mesh; MB b(&mesh); build(b,type,detail,Piece(k));
      if(mesh.v.empty()||mesh.i.empty()||mesh.i.size()%3)return 1;
      vertices+=int(mesh.v.size())*copies;
      triangles+=int(mesh.i.size()/3)*copies;
      for(auto &v:mesh.v){
        if(!std::isfinite(len2(v.p))||!std::isfinite(len2(v.n))||fabsf(len2(v.n)-1.f)>.002f||
           !std::isfinite(v.uv.x)||!std::isfinite(v.uv.y)||len(v.p)>1.30f)++bad;
        if(k==IMPELLER||k==REVERSE){
          float u=type?1.f:.83f;
          float bore=radius(type)-.088f*u;
          if(len(flat(v.p))>bore-.002f||fabsf(v.p.y)>.03f)++bad;
        }
      }
      for(auto i:mesh.i)if(i>=mesh.v.size())return 2;
      for(int i=0;i<int(mesh.i.size());i+=3){
        Vtx &a=mesh.v[mesh.i[i]],&q=mesh.v[mesh.i[i+1]],&r=mesh.v[mesh.i[i+2]];
        vec3 n=cross(q.p-a.p,r.p-a.p);
        if(dot(n,a.n+q.n+r.n)<-1e-8f)++mismatches;
      }
    }
    printf("type %d lod %d : %d vertices %d tris, %d invalid, %d flipped\n",type,detail,vertices,triangles,bad,mismatches);
    failed+=bad+mismatches;
    if(vertices>(detail==STREET?40000:detail==BLOCK?18000:3000))++failed;
  }
  return failed?1:0;
}
