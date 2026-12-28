// Street casts only. Pinned to the wardrobe entry, so a replay or a figure
// promoted from the far stream keeps the same clothes, luggage and occupation.
// Story actors, uniformed responders and crew members never use this pool.
namespace StreetCast {
enum Job : uint8_t {
  Visitor,
  Trader, Director, Analyst, Watch,
  Dancer, Host, Door, Patron,
  Shopper, Runner, Cook, Hawker,
  Welder, Fitter, Pit, Smelter,
  Student, Resident, Care, Elder,
  Lab, Design, Research, Sample,
  Planter, Botanist, Seed, Ranger,
  Longshore, Mariner, Customs, Winch,
  Lock, Diner, Boat, Towpath,
  Traveller, SpanTech, Marshal, Commuter,
  Rigger, Engineer, Inspect, Process,
  Diver, Angler, Salvage, Stilt,
  Docent, Books, Heir, Keeper, Lamp, Sightseer,
  Water, Roofer, Repair, Kitchen, Salvager, Courier,
  JobCount
};

// At each new arrival the local pool competes with the shared city pool.
// Six equal tickets per district let a shift or a trade lead a cast.
struct Pool { float local, pace; Job pick[6]; };
static constexpr Pool pools[] = {
  {.82f,1.10f,{Trader, Director, Analyst, Watch, Trader, Analyst}},
  {.81f, .97f,{Dancer, Host, Door, Patron, Patron, Dancer}},
  {.77f, .96f,{Shopper, Runner, Cook, Hawker, Shopper, Runner}},
  {.84f,1.01f,{Welder, Fitter, Pit, Smelter, Smelter, Fitter}},
  {.75f, .92f,{Student, Resident, Care, Elder, Resident, Student}},
  {.82f,1.04f,{Lab, Design, Research, Sample, Lab, Research}},
  {.79f, .92f,{Planter, Botanist, Seed, Ranger, Planter, Seed}},
  {.81f,1.01f,{Longshore, Mariner, Customs, Winch, Longshore, Mariner}},
  {.75f, .96f,{Lock, Diner, Boat, Towpath, Towpath, Boat}},
  {.75f,1.08f,{Traveller, SpanTech, Marshal, Commuter, Traveller, Commuter}},
  {.85f,1.04f,{Rigger, Engineer, Inspect, Process, Rigger, Process}},
  {.79f, .89f,{Diver, Angler, Salvage, Stilt, Stilt, Angler}},
  {.88f, .81f,{Docent, Books, Heir, Keeper, Lamp, Sightseer}},
  {.89f, .94f,{Water, Roofer, Repair, Kitchen, Salvager, Courier}}
};
static_assert(sizeof(pools)/sizeof(*pools)==DS_COUNT && DS_OLD_TOWN==12 && DS_ROOKERY==13,
              "Extend street casting for every new district");

enum Gear { None, Pennant, Lantern, Jug, Case, Tray, Roll, Air, Battery, Sprouts, Pack, Spool, Plans };
static Gear gear(unsigned job) {
  switch(job) {
    case Docent: return Pennant;
    case Lamp: return Lantern;
    case Water: return Jug;
    case Repair: case Fitter: case SpanTech: case Lock: return Case;
    case Cook: case Diner: case Kitchen: return Tray;
    case Roofer: case Towpath: return Roll;
    case Diver: case Process: return Air;
    case Welder: case Sample: return Battery;
    case Seed: case Planter: return Sprouts;
    case Courier: case Runner: case Salvager: return Pack;
    case Rigger: case Winch: case Salvage: return Spool;
    case Books: case Design: case Engineer: return Plans;
    default: return None;
  }
}
static bool occupied(const Look &l) { Gear g=gear(l.streetRole); return g>=Pennant && g<=Tray; }
static Job select(int ds, Rng &r) {
  const Pool &p=pools[ds];
  return r.chance(p.local) ? p.pick[r.i(6)] : Visitor;
}
static Look dress(Job job, Rng &r) {
  if(job==Visitor)return randomLook(r);
  Look l=citizenLook(r);
  l.streetRole=job; l.skinID=SK_DISTRICT;
  l.open=l.capBack=l.phones=l.stripes=l.skirt=false;
  l.longS=true;
  l.hatT=l.wear=l.hold=l.bag=0;
  l.baggy=r.r(1.02f,1.24f);
  l.shoeT=2;
  l.shoe=rgb(r.chance(.7f)?0x241e1d:0x503229);
  l.sole=rgb(0x171720);
  // Keep the wearer's body, hair, skin and face, then fit a work or leisure kit.
  auto kit=[&](int cut,int hat,int wear,int bag,unsigned a,unsigned b,unsigned accent) {
    l.topT=cut; l.hatT=hat; l.wear=wear; l.bag=bag;
    l.top=lerpM(rgb(a),rgb(b),r.chance(.5f)?r.r(.0f,.26f):r.r(.69f,1.f));
    l.top2=rgb(accent); l.trim=l.top2;
    l.hat=lerpM(l.top,l.trim,hat==7?.96f:r.r(.12f,.86f));
    l.bagC=lerpM(rgb(0x13181e),l.trim,bag==2?.61f:r.r(.13f,.46f));
    l.pants=lerpM(l.pants,rgb(r.chance(.5f)?0x252631:0x423e36),r.r(.6f,.97f));
  };
  auto suit=[&](int cut,int hat,int wear,int bag,unsigned a,unsigned b,unsigned accent) {
    kit(cut,hat,wear,bag,a,b,accent);
    l.shoeT=1; l.shoe=rgb(0x181517); l.baggy=1.02f;
    l.pants=lerpM(l.top,rgb(0x18191e),.42f);
  };
  auto casual=[&]() { l.shoeT=0; l.shoe=rgb(r.chance(.4f)?0xebe4da:0x272d3b); l.sole=rgb(0xdcd6cb); };
  auto older=[&]() { l.age=r.r(.44f,.98f); if(r.chance(.58f))l.hair=rgb(0x998e84); l.glasses=r.chance(.68f); };
  auto young=[&]() { l.age=r.r(-.28f,.06f); };
  switch(job) {
    case Trader: suit(4,0,WR_TIE,3,0x15161e,0x41392d,0xc18932);break;
    case Director: suit(3,r.chance(.26f)?4:0,WR_SCARF,0,0x1d1922,0x504438,0xd5b773);l.glasses=true; if(r.chance(.58f))older();break;
    case Analyst: suit(4,0,WR_TIE,4,0x303443,0x646778,0x9abff0);l.glasses=true;l.hold=r.chance(.4f)?2:0;break;
    case Watch: suit(2,6,WR_PATCH|WR_BRASS,0,0x16161b,0x262727,0xe9a64a);l.glasses=true;break;

    case Dancer: kit(6,0,0,0,0x632044,0xb92f73,0x7affea);l.stripes=l.phones=true;l.hair=lerpM(l.hair,l.trim,.65f);casual();young();break;
    case Host: suit(4,0,WR_BRASS,0,0x42192f,0x892038,0xff9065);l.open=true;break;
    case Door: kit(2,0,WR_PATCH,0,0x191922,0x251c24,0xfa4f6c);l.bulk=std::max(l.bulk,1.10f);l.glasses=true;break;
    case Patron: kit(r.chance(.5f)?1:2,0,0,4,0x264955,0x8c3561,0xf666c2);l.open=l.topT==2; l.skirt=l.fem&&r.chance(.48f); casual();young();break;

    case Shopper: kit(5,1,0,2,0x325865,0x812d29,0xf79d43);casual();break;
    case Runner: kit(6,2,0,1,0x286864,0x153348,0xe8a04a);l.stripes=true;casual();young();break;
    case Cook: kit(0,2,WR_APRON,0,0x833824,0xcc9559,0x238f91);l.longS=false;break;
    case Hawker: kit(2,3,WR_POUCH,4,0x795133,0x9f4333,0x4ab4a9);break;

    case Welder: kit(2,7,WR_PATCH,1,0x6a462f,0x4b4340,0xf2a255);l.glasses=true;break;
    case Fitter: kit(0,1,WR_POUCH,0,0x755846,0x4f5560,0xdf8342);break;
    case Pit: kit(6,2,WR_PATCH,0,0x852d23,0x322f2c,0xf6cb8d);l.stripes=true;l.capBack=true;break;
    case Smelter: kit(2,7,WR_VEST,0,0x292d34,0x414045,0xde652d);break;

    case Student: kit(1,0,0,1,0x684d6d,0x3e5b7d,0xc39043);l.phones=r.chance(.6f);casual();young();break;
    case Resident: kit(r.chance(.6f)?5:2,1,0,2,0x875045,0x4a5567,0x84b0bb);casual();break;
    case Care: kit(2,2,WR_PATCH,4,0x8db0b4,0x66879b,0xf3cb87);casual();break;
    case Elder: kit(3,r.chance(.5f)?4:1,WR_SCARF,0,0x5d4960,0x544e41,0xa86749);older();break;

    case Lab: kit(3,0,WR_PATCH,0,0xaebeca,0x81aab8,0x39d0e3);l.glasses=true;casual();break;
    case Design: kit(4,0,0,1,0x323d59,0x315e81,0xa6dbed);l.glasses=true;casual();break;
    case Research: suit(3,0,WR_TIE,3,0x697e94,0x9cadbd,0x368ea9);if(r.chance(.38f))older();break;
    case Sample: kit(6,2,0,1,0x3780ae,0x5c8793,0x8decff);l.stripes=true;casual();break;

    case Planter: kit(2,3,WR_APRON,1,0x55673c,0x30604c,0xb5cd70);break;
    case Botanist: kit(3,0,WR_PATCH,4,0x899e79,0x456456,0xb3dfbb);l.glasses=true;break;
    case Seed: kit(1,1,WR_POUCH,1,0x80502d,0x7a843e,0x77da96);break;
    case Ranger: kit(2,2,WR_PATCH,0,0x314939,0x626337,0xe2c472);break;

    case Longshore: kit(5,1,WR_VEST,0,0x3d4b52,0x374447,0xda862e);break;
    case Mariner: kit(3,1,WR_BRASS,4,0x234156,0x47464a,0xffb965);break;
    case Customs: suit(2,6,WR_PATCH|WR_TIE,0,0x333e47,0x404645,0xca9e73);break;
    case Winch: kit(2,7,0,1,0x625448,0x3a4850,0xe9ac53);break;

    case Lock: kit(2,7,WR_PATCH,0,0x344c50,0x275666,0x66d2cd);break;
    case Diner: kit(0,2,WR_APRON,0,0x836248,0x2d686e,0x4ce4db);l.longS=false;break;
    case Boat: kit(5,1,WR_VEST,0,0x235556,0x253448,0x439d99);break;
    case Towpath: kit(3,3,WR_POUCH,1,0x385653,0x625342,0x65b3b5);break;

    case Traveller: kit(2,3,WR_CAMERA,0,0x7e4944,0x695f6e,0xe8b898);casual();break;
    case SpanTech: kit(2,7,WR_VEST,0,0x343542,0x4c494d,0xd94438);break;
    case Marshal: suit(3,6,WR_BRASS|WR_PATCH,0,0x23252e,0x4a3b3e,0xf3c49d);break;
    case Commuter: suit(4,0,0,3,0x373f4b,0x616371,0xb99d96);break;

    case Rigger: kit(2,7,WR_VEST,1,0x363339,0x664a3e,0xd4a034);break;
    case Engineer: kit(2,7,WR_PATCH,1,0x667178,0x8b857f,0xcbd6d6);l.glasses=true;break;
    case Inspect: kit(3,7,WR_VEST,3,0x3e434e,0x4b493c,0xdddd86);break;
    case Process: kit(5,7,WR_PATCH,1,0xa85225,0x815042,0xefd595);l.glasses=true;break;

    case Diver: kit(6,0,0,1,0x172b32,0x262634,0xbca8ff);l.stripes=l.glasses=true;break;
    case Angler: kit(3,3,WR_POUCH,0,0x684638,0x53476b,0xc69b81);if(r.chance(.45f))older();break;
    case Salvage: kit(2,1,WR_PATCH,1,0x3c465b,0x403253,0x8da7e4);break;
    case Stilt: kit(1,5,0,4,0x3d546d,0x504769,0xaa97df);break;

    case Docent: suit(3,6,WR_BRASS,0,0x24403d,0x354845,0xf3be65);break;
    case Books: kit(2,0,WR_APRON,1,0x654130,0x795542,0xd3ac68);l.glasses=true;if(r.chance(.52f))older();break;
    case Heir: suit(3,4,WR_SCARF,4,0x413238,0x513e2c,0xc39c5d);older();break;
    case Keeper: suit(4,6,WR_PATCH|WR_TIE,0,0x27272c,0x38352e,0xd1a961);l.glasses=true;break;
    case Lamp: kit(2,1,WR_PATCH,1,0x354540,0x4d483b,0xffbb5b);break;
    case Sightseer: kit(5,3,WR_CAMERA,0,0x7e6a51,0x8c4436,0xeac079);if(r.chance(.35f))older();break;

    case Water: kit(1,1,WR_POUCH,0,0x21507a,0x506075,0x73c6df);break;
    case Roofer: kit(2,3,WR_PATCH,1,0x555849,0x5e4937,0x699ec8);break;
    case Repair: kit(0,2,WR_POUCH,0,0x915237,0x294762,0xf38f43);l.capBack=true;break;
    case Kitchen: kit(0,1,WR_APRON,0,0x873e31,0xb38253,0x6ba9ce);l.longS=false;break;
    case Salvager: kit(5,1,WR_POUCH,1,0x5c4c48,0x36434d,0xf29960);break;
    case Courier: kit(6,2,WR_PATCH,1,0x287090,0xa55934,0x8de2ef);l.stripes=true;casual();young();break;
    default: break;
  }
  if(l.hatT && l.hairT==2)l.hairT=l.fem?9:0;
  if(l.hatT==7||l.hatT==6)l.hairT=l.fem?9:0;
  for(vec3 *c:{&l.top,&l.top2,&l.pants,&l.hat,&l.bagC})*c=worn(*c);
  return l;
}
} // StreetCast
