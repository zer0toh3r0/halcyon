// HCPD portraits use permanent face keys. The uniform is a draw-time copy
// on Dex's own skeleton. No changes to the civilian wardrobe or save format.
static bool watchLook(const Look &l) {
  return l.skinID==SK_CAST && l.style>=160 && l.style<176 &&
         (l.lcRole==C_DEX || (l.lcRole>=C_WREN && l.lcRole<C_ROLES));
}
static Look watchOfficer(int role) {
  struct Officer {
    bool female; float height,bulk,age;
    unsigned skin,eyes,hair; int cut,mane,hairT;
    unsigned coat,slacks,piping;
  };
  static constexpr Officer roll[]={
    {true, .982f,.97f,.235f, 0xb47c65,0x829c82,0x211920, CT_PIXIE,BD_NONE,0, 0x344354,0x262d37,0x6bbaff},
    {true,1.016f,.99f,.525f, 0xc98a6e,0x657480,0x37282b, CT_BUN,BD_NONE,9, 0x172b44,0x232433,0xe5bc77},
    {false,1.056f,1.22f,.405f, 0x704335,0x905e36,0x151217, CT_BALD,BD_CIRCLE,3, 0x1b3558,0x202838,0x83aee4},
    {true,.933f,.91f,.08f, 0x9f5d42,0x673d22,0x1f131c, CT_PONY,BD_NONE,4, 0x44647a,0x182439,0x34e1ed},
    {false,1.013f,1.075f,-.08f, 0xe7bfa9,0x537895,0x71412d, CT_PART,BD_NONE,0, 0x191c24,0x141820,0x98d6ff},
    {false,1.104f,1.055f,.719f, 0xd3a999,0x838991,0xd1d2cd, CT_SLICK,BD_NONE,0, 0x181921,0x191920,0xeee2da},
    {true,.996f,1.022f,.801f, 0x996149,0x62402c,0xc3c5cd, CT_BOB,BD_NONE,5, 0x1e2844,0x252838,0xf5c679}
  };
  static_assert(std::size(roll)==C_ROLES-C_WREN);
  auto &o=roll[role-C_WREN];
  Look l{};
  l.skinID=SK_CAST;l.lcRole=role;l.style=160+role-C_WREN;l.face=0x875000+role;
  l.fem=o.female;l.scale=o.height;l.bulk=o.bulk;l.age=o.age;
  l.skin=rgb(o.skin);l.eyes=o.eyes;l.hair=rgb(o.hair);l.cut=o.cut;l.mane=o.mane;l.hairT=o.hairT;
  l.longS=true;l.topT=role==C_RENN||role==C_MARLOW?3:role==C_SOREL?4:2;
  l.top=rgb(o.coat);l.top2=rgb(0xced3d7);l.pants=rgb(o.slacks);l.trim=rgb(o.piping);
  l.shoe=rgb(role==C_WREN?0x332b29:0x151721);l.sole=rgb(0x383939);l.shoeT=role==C_NAND||role==C_SOREL?1:2;
  if(role==C_OSEI)l.belly=.21f;
  if(role==C_WREN||role==C_OSEI||role==C_TRASK)l.wear=WR_BELT|WR_POUCH;
  return l;
}
static Look watchIssue(Look l,int rank) {
  static constexpr unsigned coat[]={0x254973,0x1e324b,0x1f2734,0x4a3836,0x172e48,0x202638,0x1b2b47,0x192039,0x17243d};
  static constexpr unsigned piping[]={0x80b1e3,0x42c7ff,0xa0e6ff,0xcb9666,0xb7d2ef,0xe1e7f0,0xe4bd7c,0xe5b562,0xffd686};
  const int index=std::clamp(rank,1,9)-1;
  l.skinID=SK_CAST;l.style=167+index;
  l.top=rgb(coat[index]);l.trim=rgb(piping[index]);l.top2=rgb(0xc5d4dd);
  l.pants=rgb(index==3?0x231e23:index>=6?0x1a2336:0x1a2535);
  l.shoe=rgb(index==3?0x2a1812:0x12151c);l.sole=rgb(0x262931);
  l.bag=0;l.hold=0;l.wear=rank>=7?0:WR_BELT|(rank==4?0:WR_POUCH);
  l.open=rank==4;l.glasses=l.phones=false;l.hatT=0;
  return l;
}
