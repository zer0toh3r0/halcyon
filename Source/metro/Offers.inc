
// Offers and their clocks stay with the line they refer to. The phone's messages
// and preferences still live in its shared address book. Taken work blocks travel.
static void transitStoreHunt(SaveData &d) {
  d.nextOffer = (float)IFone::dispatch.next;
  d.lastStop = IFone::dispatch.last;
  for (const auto &g : IFone::hunt.gig) {
    if (d.cards >= SaveData::CARDS) break;
    const int i = d.cards++;
    d.stop[i] = g.station;
    d.note[i] = g.note;
    d.danger[i] = g.danger;
    d.fee[i] = g.pay;
    d.remains[i] = (float)g.left;
    d.duration[i] = (float)g.full;
  }
}
static void transitRecallHunt(const SaveData &d) {
  IFone::dispatch.dark = d.hour >= 20 || d.hour < 5;
  IFone::dispatch.next = d.nextOffer;
  IFone::dispatch.last = d.lastStop;
  auto &offers = IFone::hunt.gig;
  offers.clear();
  for (int i=0; i<d.cards; ++i) {
    if (d.stop[i] >= under::stationCount() || d.note[i] >= IFone::HH_NOTE_N ||
        d.danger[i] < 1 || d.remains[i] <= 0 || !IFone::dispatch.dark ||
        IFone::huntGigAt(d.stop[i]) >= 0) continue;
    IFone::Gig g;
    g.station = d.stop[i]; g.note = d.note[i]; g.danger = d.danger[i]; g.pay = d.fee[i];
    g.left = d.remains[i]; g.full = std::max(d.duration[i], d.remains[i]);
    g.age = g.full - g.left;
    offers.push_back(g);
  }
}

// Non-GL regression fixture. Each call consumes the previous world's actual save
// bytes from the supplied test folder. Never open a player's profile here.
static int transitSelfTest(const std::string &dir, int phase) {
  if (dir.empty() || phase<0 || transitHome!=(phase%2==0)) return 1;
  if (transitRestriction(false,false,false,false,true) ||
      !transitRestriction(true,false,false,false,true) ||
      !transitRestriction(false,true,false,false,true) ||
      !transitRestriction(false,false,true,false,true) ||
      !transitRestriction(false,false,false,true,true) ||
      !transitRestriction(false,false,false,false,false)) return 2;
  const char *name = "transfer-check.txt";
  SaveData d;
  if (phase) {
    const std::string raw = Saves::readBounded(dir+"/"+name);
    if (!Saves::parse(raw,d) || d.city != transitHome || d.arrival!=1) return 3;
    if (d.cash!=3300+phase-1 || d.gang!=3 || d.drug.stock[1]!=phase+1 ||
        d.guns!=255 || d.ammo[7]!=13 || d.weapon!=7 || d.night.level[1]!=2 ||
        d.night.slain[0]!=6 || d.drug.comp[2]!=19 || d.drug.rank!=1 ||
        d.score!=451+phase || d.earned!=7600 || d.combo!=311 || d.top!=68.5f ||
        d.known!=3 || d.way[2]!=125+phase || d.armor!=.625f) return 4;
    if (phase==1 && (d.jobs || !d.rides.empty() || d.pinned || d.cards || d.races ||
                     d.conflict[2]!=-1 || d.skyNow[0]>=0 || d.drug.dealOn[0])) return 5;
    if (phase>=2 && (d.jobs != (1ull << (transitHome?2:3)) || d.rides.size()!=1 ||
        d.rides[0].first!=(transitHome?VK_SEDAN:VK_SPORT) || !d.pinned ||
        d.pin[0]!=transitPoint().x || d.gangTurf[1]!=transitHome+1 ||
        d.cards!=1 || d.stop[0]!=transitHome+10 || d.races!=uint64_t(transitHome+1) ||
        d.hour!=(transitHome?21.5f:12.f) || d.skyNow[0]!=(transitHome?.75f:.25f) ||
        d.conflict[2]!=1 || d.conflict[1]!=transitHome+1 || d.warClock[2]!=phase-2 ||
        !d.roster.saved || d.roster.hp[2]!=(transitHome?.5f:.25f) ||
        d.roster.arm[2]!=WP_PISTOL || d.roster.backup[0]!=transitHome+1 ||
        d.drug.dealTurf[0]!=transitHome+2 || d.drug.day!=transitHome+3)) return 6;
  }
  d.cash = 3300+phase; d.secs = 137+phase; d.gang = 3; d.gangTurf[1] = transitHome+1;
  d.jobs = 1ull << (transitHome?2:3); d.rides={{transitHome?VK_SEDAN:VK_SPORT,GARAGE_BLUE}};
  d.pinned = true; d.pin[0] = transitPoint().x; d.pin[1]=transitPoint().z;
  d.cards=1; d.stop[0]=transitHome+10; d.danger[0]=3; d.remains[0]=15; d.duration[0]=60;
  d.races = transitHome+1; d.hour=transitHome?21.5f:12.f; d.skyNow[0]=transitHome?.75f:.25f;
  d.conflict[0]=5; d.conflict[1]=transitHome+1; d.conflict[2]=1; d.warClock[2]=(float)phase;
  d.roster.saved=true; d.roster.hp[2]=transitHome?.5f:.25f;
  d.roster.arm[2]=WP_PISTOL; d.roster.backup[0]=transitHome+1;
  d.score=452+phase; d.earned=7600; d.combo=311; d.top=68.5f; d.known=3;
  d.way[2]=126+phase; d.armor=.625f;
  d.drug.stock[1]=phase+2; d.drug.day=transitHome+3; d.drug.rank=1; d.drug.comp[2]=19;
  d.drug.dealOn[0]=1; d.drug.dealProd[0]=1; d.drug.dealQty[0]=3; d.drug.dealPay[0]=91;
  d.drug.dealLeft[0]=149; d.drug.dealTurf[0]=transitHome+2;
  d.guns=255; d.ammo[7]=13; d.weapon=7; d.night.level[1]=2; d.night.slain[0]=6;
  d.city=1-transitHome; d.arrival=1;
  const std::string raw=Saves::text(d);
  SaveData copy;
  if (!Saves::parse(raw,copy) || Saves::text(copy)!=raw) return 7;
  SaveData cut;
  if (Saves::parse(raw.substr(0,raw.size()-4),cut)) return 8;
  SaveData unknown;
  if (!Saves::parse(raw.substr(0,raw.size()-4)+"future 17\nhal.cash 9999\nend\n",unknown) ||
      unknown.cash!=d.cash) return 9;
  SaveData old;
  if (!Saves::parse("GRIDLOCK 02 SAVE 1\njobs 0 1\ncash 99\nseconds 7\nguns 0 2\nammo 0 0 6\nend\n",old) ||
      old.city!=0 || old.cash!=99 || old.ammo[2]!=6 || old.jobs!=(transitHome?0u:3u)) return 11;
  return Saves::write(dir,name,raw)?0:10;
}
// Quay 87 / two naval airframes. +X nose, +Z starboard. Body, cockpit and
// undercarriage are instanced independently, including on recorded flybys.
static mat4 jetFrame(const Snap &s){
  return mAt(s.pos,s.heading)*mQuat(qmul(qaxis({0,0,1},s.elevation),qaxis({1,0,0},s.bank)))*mTrans({0,-2,0});
}
