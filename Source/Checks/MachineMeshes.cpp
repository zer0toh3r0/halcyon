// Standalone mechanical asset audit. Does not open a window or a save file.
// From the release directory run python -B Source/Checks/CheckMachines.py.
#include "hcpd/MachineModel.hpp"
#include <cstdio>

int main(){
  using namespace HAL;
  using namespace HAL::HCM;
  int errors=0,variants=0,paired=0,part=-1,lod=-1;
  size_t triangles[3][3]{},bytes=0;
  auto require=[&](bool ok,const char* label){
    if(!ok){
      if(errors<15)std::printf("FAIL model %d LOD %d %s\n",part,lod,label);
      ++errors;
    }
  };
  auto valid=[](const vec3 &p){return std::isfinite(len2(p));};
  for(part=DRIVER;part<COUNT;part++){
    size_t previous=0;
    for(lod=0;lod<3;lod++){
      Mesh a,b;
      make(a,Piece(part),lod);
      ++variants;
      require(!a.i.empty()&&!a.v.empty()&&a.i.size()%3==0,"missing geometry");
      const bool pairedLimb=part==COXA||part==TIBIA||part==SOLE||part==RECEIVER;
      const int family=part<ORBIT?0:part<LIFTER?1:2;
      if(pairedLimb){
        ++paired;
        make(b,Piece(part),lod,true);
        require(a.v.size()==b.v.size()&&a.i.size()==b.i.size(),"mirrored mesh topology");
        if(a.v.size()==b.v.size())for(size_t i=0;i<a.v.size();++i){
          const vec3 flip{1,1,-1};
          require(len2(a.v[i].p*flip-b.v[i].p)<1e-10f&&len2(a.v[i].n*flip-b.v[i].n)<1e-10f,
                  "asymmetric limb or normal");
        }
        if(a.i.size()==b.i.size())for(size_t i=2;i<a.i.size();i+=3)
          require(a.i[i]==b.i[i-1]&&a.i[i-1]==b.i[i]&&a.i[i-2]==b.i[i-2],"inverted port triangles");
      }
      bytes+=(a.v.size()+b.v.size())*sizeof(Vtx)+(a.i.size()+b.i.size())*sizeof(uint32_t);
      int copies=pairedLimb||part==ROTARY||part==IMPELLER||part==IMPELLER_R||
          part==GATE||part==TURBINE||part==TURBINE_R?2:part==STATOR?4:1;
      triangles[family][lod]+=copies*a.i.size()/3;
      require(!previous||a.i.size()<=previous,"more triangles at lower detail");
      previous=a.i.size();
      unsigned materials=0;float r=0,front=-10,low=10,high=-10;
      for(auto &v:a.v){
        require(valid(v.p)&&len(v.p)<8.f,"bad position or metre scale");
        require(valid(v.n)&&fabsf(len2(v.n)-1.f)<.004f,"non-unit normal");
        require(std::isfinite(v.uv.x)&&std::isfinite(v.uv.y)&&v.m[0]<=M_GORE,"invalid material");
        materials|=1u<<(v.m[0]%32);
        r=std::max(r,sqrtf(v.p.x*v.p.x+v.p.z*v.p.z));
        front=std::max(front,v.p.x);
        low=std::min(low,v.p.y);high=std::max(high,v.p.y);
      }
      for(auto i:a.i)require(i<a.v.size(),"index beyond vertex array");
      require((materials&(materials-1))!=0,"surface finish lost");
      if(part==SOLE)require(fabsf(low)<.001f&&high>.29f,"foot no longer rests on pavement");
      if(part==ROTARY)require(fabsf(front-1.72f)<.03f,"barrel out of sync with shooter");
      if(part==IMPELLER||part==IMPELLER_R)require(r>.18f&&r<.249f*.817f,"Watcher rotor clearance");
      if(part==TURBINE||part==TURBINE_R)require(r>1.14f&&r<1.524f*.817f,"VT-8 rotor clearance");
      if(part==TRACKER)require(1.612f+1.383f+high>=3.25f&&1.612f+1.383f+high<=3.5f,"Warden height");
      if(part==GATE)require(front<1.46f&&front>1.32f&&low>-.89f&&high<1.f,"bay door travel");
    }
  }
  for(int j=0;j<3;j++){
    const auto *T=triangles[j];
    require(T[0]>27000&&T[0]<130000&&T[1]<T[0]&&T[2]<T[1],"LOD or detail budget");
    std::printf("%s static triangles %zu / %zu / %zu\n",j==0?"Warden":j==1?"Watcher":"VT-8",T[0],T[1],T[2]);
  }
  require(bytes<24u*1024u*1024u,"cache budget");
  std::printf("%d meshes + %d port mirrors, %.2f MiB uncompressed source vertices and indices, %d errors\n",
    variants,paired,bytes/1048576.,errors);
  return errors?1:0;
}
