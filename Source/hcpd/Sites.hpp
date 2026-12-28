#pragma once
// Included from world/Map.inc in HAL. Each record leases a specific existing
// street-facing corner parcel. All dimensions below come from the road survey.
// +Z points out to the road. The public apron is set back from the sidewalk.
namespace HCPD {
struct Site { vec3 p, dir, bay; const char *name; };
struct Lease {
  int avenue, street, column;
  float left,right,front;
  bool east;
  const char *name,*sign;
};
inline constexpr Lease precincts[] = {
  // Spire Axis at The Comb, below the Needle
  {12,40,0,227,299,104,true,"HCPD Central Command","CENTRAL COMMAND"},
  // Arclight and Mirror Quay, two doors west of the club row
  {15,43,0,595,632.95f,-229,false,"HCPD Vice & Nightlife","VICE AND NIGHTLIFE"},
  // Lowmarket, the Arcade approach from Ore Road
  {11,39,0,125,195,197,true,"HCPD Market Precinct","MARKET PRECINCT"},
  // Foundry across the block from Ironworks
  {6,40,1,-551.2f,-504,104,true,"HCPD Heavy Enforcement","HEAVY ENFORCEMENT"},
  // West of the tower district's central plaza
  {18,40,0,991,1040.95f,104,false,"HCPD Tower Precinct","TOWER PRECINCT"},
  // Slate and Inverter, upstream of Prism
  {18,47,0,991,1040.95f,-665,false,"HCPD Technical Security","TECHNICAL SECURITY"},
  // East shoulder of Mercury, on Canopy
  {10,48,0,-52,-5.22f,-752,false,"HCPD Canopy Post","CANOPY POST"},
  // West docks, on Mooring
  {5,35,1,-695.7f,-641,630,true,"HCPD Marine Division","MARINE DIVISION"},
  // South of Tidelock on Siphon
  {7,44,0,-472,-436.05f,-350,false,"HCPD Canal Patrol","CANAL PATROL"},
  // Traffic control, the island between the two toll roads
  {3,40,0,-1094,-1036,104,false,"HCPD Traffic Control","TRAFFIC CONTROL"},
  // Tidal Artery, west refinery gate
  {0,41,0,-1684,-1625.3f,-21,false,"HCPD Refinery Response","REFINERY RESPONSE"},
  // Glassway docks, higher bank west of the Belfry
  {19,35,0,1126,1172.12f,630,false,"HCPD Flood Response","FLOOD RESPONSE"},
  // Opposite the Clockhouse, along the tramway
  {1,0,1,-896,-872.65f,199.35f,true,"HCPD Heritage Post","HERITAGE POST"},
  // End of The Cut at Rope Walk
  {0,1,2,412.67f,447.35f,989.35f,true,"HCPD Fortified Outpost","FORTIFIED OUTPOST"}
};
static_assert(std::size(precincts)==DS_COUNT);
inline Site station(int i) {
  const auto &s=precincts[i];
  const float x=(s.left+s.right)*.5f;
  float lane=i>=DS_OLD_TOWN?10.43f:i==DS_CINDERFIELDS?14.65f:12.60f;
  return {{x,CURB,s.front+.75f},{0,0,1},{x+(s.right-s.left)*.267f,0,s.front+lane},s.name};
}
inline Site corner(int i) {
  const auto &s=precincts[i]; auto q=station(i);
  q.p.x=s.east?s.right-2.95f:s.left+2.95f;
  q.p.z=s.front-.22f;
  return q;
}
// Keep service drives, forecourts and corner posts clear of procedurally
// placed furniture, bus stops and parked traffic. Never reserve a travel lane.
inline bool serviceApron(float x,float z,float r=0) {
  for(const auto &s:precincts)
    if(z>=s.front-5-r&&z<=s.front+9+r&&x>s.left-r&&x<s.right+r)return true;
  return false;
}
}

