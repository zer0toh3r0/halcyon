namespace StreetFleet {
enum Grade { Common, Uncommon, Rare, Ultra };
struct Entry { Grade grade; float odds[DS_COUNT]; unsigned paint[5]; };
// Spire, Lantern, Lowmarket, Rustline, Stacks, Glassworks, Greenhollow, Blackwater,
// Current, Span, Cinderfields, Drowned, Old Town, Rookery. Relative to Traffic's street table.
inline constexpr Entry lineup[]={
  {Common, {4,5,8,1,11,8,6,1,8,1,0,2,3,2}, {0x8ad8bf,0x40618c,0xede8de,0x417780,0xc99057}}, // VK_PEBBLE
  {Common, {1,5,10,0,7,3,10,0,6,0,0,2,1,2}, {0xe2a449,0xd5ded3,0x398581,0xb09fc2,0x71929e}}, // VK_MICA
  {Common, {0,1,4,10,3,2,3,9,2,3,12,8,0,0}, {0xa77942,0x354a55,0x517164,0xc8c3a9,0x2c373e}}, // VK_DRAY
  {Common, {0,2,7,5,3,3,8,4,6,2,3,7,1,5}, {0x5b989d,0xd4d0b4,0x936d4a,0x6586a6,0xd19040}}, // VK_TILLER
  {Rare, {.32f,0,0,0,0,.28f,0,.22f,0,.18f,0,0,0,0}, {0x626773,0x1f2936,0x384044,0x9b9983,0x202127}}, // VK_BASTION
  {Uncommon, {0,0,0,4,4,0,1,4,1,2,6,6,0,0}, {0xb58049,0x525f44,0x304349,0xc6b292,0x656763}}, // VK_WAYFARER
  {Rare, {0,0,0,.38f,0,0,0,.25f,0,0,.51f,.26f,0,0}, {0xd68a36,0x645948,0x3c4544,0x70684d,0xb5a77d}}, // VK_MANTICORE
  {Rare, {0,.27f,0,0,0,0,0,0,0,0,0,0,.56f,0}, {0x59395c,0x101315,0x253f3d,0x393639,0x243344}}, // VK_REQUIEM
  {Uncommon, {0,0,1,6,0,1,0,6,0,3,5,3,0,0}, {0x527983,0xbcac75,0x837060,0x45605d,0xa49781}}, // VK_BARGE
  {Uncommon, {0,0,0,3,0,0,0,5,0,2,4,0,0,0}, {0xe1ad44,0x6f7d83,0x3f6474,0xb1ada4,0x43726c}}, // VK_CISTERN
  {Uncommon, {1,4,0,0,0,0,0,0,2,1,0,0,0,0}, {0x623e9d,0x122b44,0x582653,0x2a2634,0x17575c}}, // VK_REVUE
  {Uncommon, {2,5,2,1,1,4,1,0,2,2,0,0,0,0}, {0xecd9be,0xd08f67,0x387b8c,0x828284,0xd691b3}}, // VK_KITE
  {Uncommon, {6,3,0,0,0,5,0,0,2,2,0,0,0,0}, {0x2998a4,0xc8c4ba,0x5f7d9c,0x183154,0x3c5056}}, // VK_SONORA
  {Uncommon, {1,5,3,3,2,3,2,0,2,0,1,0,0,1}, {0xe26429,0x203261,0x347e74,0xa3b8c6,0x505678}}, // VK_SPLICE
  {Uncommon, {5,4,0,0,1,3,0,0,1,3,0,0,2,0}, {0x935538,0x433451,0x684754,0x364345,0xa79169}}, // VK_MERIDIAN
  {Rare, {.42f,.32f,0,0,0,.31f,0,0,0,0,0,0,0,0}, {0x478ddf,0xe0ac39,0xc7d7e5,0xf28739,0x4d4791}}, // VK_CIRRUS
  {Ultra, {.018f,0,0,0,0,.012f,0,0,0,0,0,0,0,0}, {0x59479b,0x164d54,0x372857,0x343644,0x3d7294}}, // VK_VANTA
  {Rare, {.57f,.24f,0,0,0,.34f,0,0,0,.22f,0,0,0,0}, {0x384659,0x1a222f,0x1b2025,0x311f30,0x474248}}, // VK_OBERON
  {Uncommon, {2,5,2,1,1,3,2,0,3,1,1,1,0,6}, {0xe57b36,0x296d8c,0xadbab8,0x37437b,0xe5d8aa}}, // VK_NEEDLE
  {Uncommon, {0,2,1,6,1,0,1,4,0,1,5,4,0,4}, {0x557a8e,0xa37a53,0x393a39,0x252e43,0x683449}}, // VK_COFFIN
  {Common, {0,4,10,1,5,3,10,1,8,0,1,4,2,18}, {0xf1cd6b,0x8bcee4,0xd8855c,0xabceac,0xd1b4d3}}, // VK_SKIP
  {Common, {0,1,7,0,4,3,7,1,4,0,0,3,1,13}, {0xdf732f,0xc1c4cb,0x3c997f,0xa14889,0xf3c740}}, // VK_PISTON
};
static_assert(std::size(lineup)==VK_N-VK_PEBBLE && DS_COUNT==14);
inline const Entry &of(int k){return lineup[k-VK_PEBBLE];}
inline bool limited(int k){return k>=VK_PEBBLE && of(k).grade>=Rare;}
inline bool wide(int k){return workTruck(k)||coachBus(k)||k==VK_OBERON||k==VK_REQUIEM||k==VK_MANTICORE||k==VK_BASTION;}
// Keep the number of parking spaces and their footprints. Only replace
// civilian bays. Long commercial vehicles require a freight bay.
static int substitute(int original,int ds,unsigned id) {
  if(original<0||original==VK_CAB||original==VK_POLICE||original>=VK_PEBBLE)return original;
  Rng r(9773+id*131);if(!r.chance(.29f))return original;
  int choice=original;float total=0;
  for(int k=VK_PEBBLE;k<VK_N;k++){
    if(of(k).grade>=Rare || of(k).odds[ds]==0 || VEH[k].cls!=VEH[original].cls)continue;
    if(VEH[k].half.x>VEH[original].half.x+.075f || VEH[k].half.z>VEH[original].half.z+.058f)continue;
    float w=of(k).odds[ds];
    if(workTruck(original)&&!workTruck(k))w*=.03f;
    total+=w;
    if(r.f()*total<w)choice=k;
  }
  return choice;
}
}
