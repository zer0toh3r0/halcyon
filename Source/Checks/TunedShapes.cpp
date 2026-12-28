// Geometry verification without GPU or save data. No stock model is generated
// here. The production shapes are linked to obtain the real body outlines.
#include "vehicles/Models.hpp"
#include <cstdio>
namespace HAL {
// Standalone harness doesn't own the renderer. These symbols live there
// and are unreachable in the parts path. Fail if that contract changes.
int vehicleSweepRow(int){std::abort();}
void wheelLathe(MB &,vec3,vec3,const std::vector<vec2>&,int){std::abort();}
}
int main(){
  using namespace HAL;
  using namespace HAL::UL;
  int failures=0,count=0;
  size_t total=0;
  printf("MODEL                 setups    detail   block    largest component  status\n");
  for(int k=0;k<VK_N;k++){
    bool bike=twoWheeler(k);
    const auto &s=VEH[k];
    int bad=0,models=0,detailSize[2]={},largest=0;
    for(int i=1;i<=2;++i){
      Tune t{};t.wide=1;t.motor=t.boost=t.gears=t.tyres=t.stance=i;t.brakes=1;
      Vehicle vehicle;vehicle.kind=k;
      if(&vehicle.s()!=&s)++bad;
      vehicle.tune=t;
      auto &upgrade=vehicle.s();
      if(!(upgrade.grip>s.grip&&upgrade.brake>s.brake&&upgrade.power>s.power&&
           upgrade.mass!=s.mass&&upgrade.vmax>s.vmax&&upgrade.cy!=s.cy))++bad;
      if(!bike&&(upgrade.track<=s.track||upgrade.half.z<=s.half.z))++bad;
      float clearance=upgrade.cy-upgrade.half.y;
      if(clearance<.071f)++bad;
      vehicle.tune={};
      if(&vehicle.s()!=&s)++bad;
    }
    for(int i=0;i<=int(Fit::Roof);i++){
      Fit f=Fit(i);
      if(bike&&(f==Fit::Arch||f==Fit::Diffuser||f==Fit::Flank||f==Fit::Cockpit||f==Fit::Roof))continue;
      if(!bike&&(f==Fit::Motor||f==Fit::Fork||f==Fit::Stay))continue;
      if(f==Fit::Roof&&!(pickupCab(k)||workTruck(k)||k==VK_SUV||k==VK_WAYFARER||k==VK_BASTION))continue;
      int variants=f==Fit::FrontRim||f==Fit::RearRim||f==Fit::Lamp?3:
          f==Fit::Spoiler||f==Fit::Apron||f==Fit::Diffuser||f==Fit::Flank||f==Fit::Motor||f==Fit::Fork?2:1;
      for(int opt=1;opt<=variants;opt++)for(int lod:{0,1}){
        Mesh part;
        fabricate(part,k,f,opt,lod);
        int invalid=0;
        if(!part.i.size()||part.i.size()%3||part.v.empty())++invalid;
        for(auto index:part.i)if(index>=part.v.size())++invalid;
        float lateral=0,low=999,high=-999;
        const bool wheel=f==Fit::FrontRim||f==Fit::RearRim||f==Fit::Caliper;
        for(auto &v:part.v){
          const vec3 p=v.p;
          if(!std::isfinite(len2(p))||!std::isfinite(len2(v.n))||!std::isfinite(v.uv.x)||
            !std::isfinite(v.uv.y)||len2(v.n)<.985f||len2(v.n)>1.015f)++invalid;
          if(fabsf(p.x)>s.half.x+.31f||fabsf(p.z)>s.half.z+.26f||p.y>s.cy+s.half.y+.38f)++invalid;
          if(!wheel&&p.y<.024f)++invalid;
          lateral=std::max(lateral,fabsf(p.z));low=std::min(low,p.y);high=std::max(high,p.y);
        }
        if(!bike&&(f==Fit::FrontRim||f==Fit::RearRim)){
          const Axle a=axleOf(k,f==Fit::RearRim);
          if(fabsf(lateral-a.W*.5f)>.001f||fabsf(high-a.R)>.004f||fabsf(low+a.R)>.004f)++invalid;
        }
        if(f==Fit::Arch&&lateral<s.half.z+.018f)++invalid;
        if(invalid)fprintf(stderr,"FAIL %d, fit %d / %d lod %d, errors %d, span %.3f, y %.3f..%.3f\n",k,i,opt,lod,invalid,lateral,low,high);
        bad+=invalid; models++;
        largest=std::max(largest,int(part.v.size()));
        if(opt==1)detailSize[lod]+=int(part.v.size());
        total+=part.v.size()*sizeof(Vtx)+part.i.size()*4;
      }
    }
    printf("%-20s  %4d    %6d   %5d    %6d             %s\n",s.name,models,detailSize[1],detailSize[0],largest,bad?"FAIL":"OK");
    failures+=bad; count+=models;
  }
  printf("Tuning: %d vehicle kinds, %d model / part / LOD combinations, %.2f MiB uncompressed if all loaded, %d faults\n",
    VK_N,count,total/1048576.,failures);
  return failures?1:0;
}
