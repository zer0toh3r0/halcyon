// The faces use their own immutable keys. Their wardrobes deliberately use
// the same skeleton, caches, injury and expression paths as other residents.
namespace Bay {
constexpr int WICK=0,MOLE=1,STATIC=2,HALO=3,IDLE=4,TORQUE=15,SPIN=16,CUT=17;
struct Fitting {
  unsigned skin,coat,accent,trouser,hair,iris;
  float stature,bulk,age;
  int cut,beard;
  bool female;
};
static constexpr Fitting crew[]={
  {0xbb7458,0x82232d,0xffbd73,0x181921,0x96283f,0x4ab3c0,1.010f,.92f,-.21f,CT_MOHAWK,BD_STUBBLE,false},
  {0x8e6347,0x444831,0xff983a,0x222326,0x332323,0xbf8433,.950f,1.14f,.13f,CT_SHAG,BD_SHORT,false},
  {0xecad91,0xb9cbd1,0x21c8fe,0x172637,0x1b2748,0x53a3e6,.976f,.89f,-.14f,CT_BOB,BD_NONE,true},
  {0x75463b,0x17141c,0xffcf61,0x120e1a,0x201624,0xe3aa55,1.067f,.91f,.035f,CT_BUN,BD_NONE,true},
  {0xba7e61,0x1e222b,0xc0a270,0x1c1c23,0xcbc8bf,0x628c89,1.023f,1.026f,.52f,CT_SLICK,BD_STUBBLE,false},
  {0xc28169,0xaf3416,0xffb835,0x211c27,0x1c191b,0x835c42,1.072f,1.09f,.21f,CT_ROWS,BD_GOATEE,false},
  {0xf3b292,0x292453,0xfd85ce,0x4b4362,0xbc75d1,0x54426f,.947f,.98f,-.19f,CT_PIXIE,BD_NONE,true},
  {0x774932,0x4d4644,0xb7e366,0x292736,0x1e141a,0x916038,1.04f,.93f,-.13f,CT_DREADS,BD_CIRCLE,false},
  {0xe9a77f,0x4f4d56,0xf37627,0x38313c,0x713532,0x412d1a,.976f,1.12f,.09f,CT_CREW,BD_TACHE,false},
  {0xb97558,0xbab5b2,0xf2dfa4,0x222029,0xe2d6c6,0x624737,1.055f,.99f,.29f,CT_WAVY,BD_NONE,true},
  {0xe9bc9b,0x4e1f3a,0x64dbc1,0x2d233a,0x33223e,0x27888a,1.002f,1.06f,.11f,CT_TWISTS,BD_NONE,true},
  {0x603322,0x2e4f65,0x4eecff,0x16232b,0x1c1014,0x897038,1.06f,.98f,.15f,CT_CURLS,BD_FULL,false},
  {0xd79972,0xe88934,0x68fdc9,0x3c4753,0x2d1543,0x5e7723,.911f,.85f,-.22f,CT_PONY,BD_NONE,true},
  {0xb67456,0x99a334,0xbcfc62,0x211928,0xefdb91,0x82736e,.993f,1.04f,-.12f,CT_SPIKES,BD_NONE,false},
  {0xd89676,0x5a4d54,0xad6dff,0x312c29,0x2c1819,0x6a2c39,.977f,1.126f,.33f,CT_CROP,BD_NONE,true},
  {0x89533f,0x374649,0xff7c29,0x272528,0x2b221d,0xaa7937,.982f,1.265f,.39f,CT_BUZZ,BD_SHORT,false},
  {0x693e31,0x46284e,0x56e5de,0x181824,0xa165d4,0xae6a5a,1.049f,.964f,.087f,CT_QUIFF,BD_GOATEE,false},
  {0xe5ab87,0x453924,0xff4c35,0x211e21,0x6f6366,0x866754,.988f,1.035f,.46f,CT_BALDING,BD_LONG,false}
};
static Look look(int id){
  if(id<0||id>CUT)id=SPIN;
  const auto &c=crew[id];
  Look l{};
  l.face=faceMix(0x75192fe3u,0x9732f641u*(id+1));l.fem=c.female;l.skinID=SK_CAST;
  l.style=128+id;l.skin=rgb(c.skin);l.top=rgb(c.coat);l.top2=l.trim=rgb(c.accent);
  l.pants=rgb(c.trouser);l.hair=rgb(c.hair);l.eyes=c.iris;l.scale=c.stature;l.bulk=c.bulk;l.age=c.age;
  l.mane=c.beard;l.beard=c.beard>BD_NONE;l.cut=c.cut;l.shoe=lerpM(l.pants,l.trim,.09f);l.sole=l.trim;
  l.shoeT=2;l.hat=l.top;l.bagC=l.pants;l.topT=2;l.longS=true;
  l.ndCrew=-1;
  l.phones=id==STATIC||id==SPIN||id==7;
  l.glasses=id==6||id==9||id==13;
  if(id==MOLE||id==TORQUE||id==CUT){l.wear=WR_POUCH|WR_PATCH;l.belly=id==TORQUE?.32f:.12f;}
  return l;
}
} // Bay
