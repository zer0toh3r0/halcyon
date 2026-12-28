// Offscreen counter clearance test. Build just the world to keep this a
// CPU-only check. No GL, settings, art atlas, audio or user save is opened.
// Run via CheckMarkets.py after the Windows and Physics objects are built.
#include "engine/Editions.hpp"
#include "halcyon/Core.hpp"
#include "weapons/Response.hpp"
#include "halcyon/Mouse.hpp"
#include "vehicles/Models.hpp"
#include "audio/Mixer.hpp"
#include "missions/Race.hpp"
#include "ui/Dash.hpp"

#include "halcyon/GraphicsCompat.inc"

static float gTime = 0;  // world time in seconds; drives water, signs and signals (rewinds during replay)

#include "render/Geometry.inc"
#include "render/Programs.inc"
#include "render/Renderer.inc"
#include "render/Signs.inc"
#include "world/Map.inc"
#include "render/NightLight.inc"
#include "vehicles/Badges.inc"
#include "vehicles/LawSigns.inc"
#include "world/Structures.inc"
#include "world/Kit.inc"
#include "world/Furniture.inc"
#include "world/Fixtures.inc"
#include "world/Parking.inc"
#include "world/Facades.inc"
#include "world/Layout.inc"
#include "world/Blocks.inc"
#include "world/Lots.inc"
#include "world/GroundFloor.inc"
#include "world/Roofs.inc"
#include "world/Sidewalks.inc"
#include "world/BlockParty.inc"
#include "world/Landmarks.inc"
#include "world/Quarters.inc"
#include "world/QuayBlocks.inc"
#include "world/WestSide.inc"
#include "world/Retail.inc"
#include "world/Venues.inc"
#include "world/Terminal.inc"
#include "world/Library.inc"
#include "world/East.inc"
#include "world/Bridges.inc"
#include "world/Port.inc"
#include "world/Banks.inc"
#include "world/Highways.inc"
#include "world/Yard.inc"
#include "world/Breaches.inc"
#include "world/Ruins.inc"
#include "world/Wreckage.inc"
#include "world/StreetBed.inc"
#include "world/Tiles.inc"
#include "world/World.inc"

}
using namespace HAL;
int main() {
  gMap.build(); Kit::tShop.resize(Kit::shops().size()); Kit::tNeon.resize(Kit::shops().size());
  for(int i=0;i<PR_COUNT;++i){ W.proto[i].protoProp(i); W.proto[i].edges(); }
  W.listTiles();
  int bad=0;
  bool districts[DS_COUNT]={};
  for(auto &c:Kit::counters) {
    int count=0; bool land[5]={}; bool clear=true;
    for(auto &t: W.tile){
      if(t->kind!=TK_BLOCK||t->dist(c.pos)>5)continue;
      std::unique_ptr<Kit> k(W.assemble(*t));
      for(auto &q:k->props)
        count+=q.kind==c.kind&&len(q.p-c.pos)<.01f;
      for(auto &s:k->sol) {
        if(s.y0>2.91f)continue;
        float a,b;
        bool own=s.prop>=0&&len(k->props[s.prop].p-c.pos)<.01f;
        int i=0;
        for(vec3 p:{c.pos,c.apron(),c.cook(),c.queue(-1),c.queue(1)}) {
          const float r=i==0?1.52f:.39f;
          if((i||!own)&&s.local(p.x,p.z,a,b,r)&&s.top(a)>CURB+.01f){
            printf("COLLISION %d %.1f %.1f vs %.1f %.1f H %.1f %.1f type %d\n",i,p.x,p.z,s.cx,s.cz,s.y0,s.top(a),s.prop<0?-1:(int)k->props[s.prop].kind);clear=false;
          }
          if(s.local(p.x,p.z,a,b)&&fabsf(s.top(a)-CURB)<.01f)land[i]=true;
          ++i;
        }
      }
    }
    bool old=&c-Kit::counters<3;
    bool ok=count==1&&clear&&land[0]&&land[1]&&land[2]&&land[3]&&land[4]&&(old||halJobClear(c.pos.x,c.pos.z,3));
    districts[districtAt(c.pos)]=true;
    printf("%s %s %.1f %.1f count=%d land=%d%d%d%d%d clear=%d safe=%d\n",ok?"OK":"BAD",DS_NAME[districtAt(c.pos)],c.pos.x,c.pos.z,count,land[0],land[1],land[2],land[3],land[4],clear,halJobClear(c.pos.x,c.pos.z,3));
    if(!ok)++bad;
  }
  for(int i=0;i<DS_COUNT;i++)if(!districts[i]){++bad;printf("MISSING %s\n",DS_NAME[i]);}
  return bad>0;
}
