// Public street kitchens, distinct from the bulk trade at the night market.
// All routes, service and blips refer to the same destructible prop. Slots in
// W.props get recycled. Cache the owner's local index instead of a Prop*.
namespace NightMarket {
constexpr int N=int(std::size(Kit::counters));
struct Address {int tile=-1,local=-1;};
static Address addresses[N];
static int version=-1;
static void locate() {
  if(version==W.version)return;
  version=W.version;
  for(const auto &t:W.tile)if(t->state==Tile::LIVE){
    for(int j=0;j<t->nprop;++j){
      const Prop &p=W.props[t->prop0+j];
      if(p.kind!=PR_HOTDOG && p.kind!=PR_CART)continue;
      for(int i=0;i<N;++i)if(len2(p.p-Kit::counters[i].pos)<.01f){
        addresses[i]={t->id,j};
        break;
      }
    }
  }
}
static bool open(int i,bool requireLive) {
  const Address &a=addresses[i];
  if(a.tile<0 || a.tile>=int(W.tile.size()))return !requireLive;
  auto &t=*W.tile[a.tile];
  if(t.state!=Tile::LIVE)return !requireLive&&!t.lostProps.count(a.local);
  if(a.local<0||a.local>=t.nprop)return false;
  const Prop &p=W.props[t.prop0+a.local];
  return !p.broken && len2(p.p-Kit::counters[i].pos)<.01f;
}
static vec3 nearest(vec3 from) {
  locate();
  vec3 dest=from;float best=1.e10f;
  for(int i=0;i<N;++i) {
    vec3 q=Kit::counters[i].apron();float d=len2(from-q);
    if(d<best&&open(i,false)){dest=q;best=d;}
  }
  return dest;
}
static unsigned tint(int k) {return k==PR_CART?0x64ffe1:0xff9a42;}
static const char *name(int k) {return k==PR_CART?"DRIFT COLD BREW":"COIL CHAR GRILL";}
// No interaction through the back of a cart, on a car roof or while
// sprinting past. A payment reader keeps the counter usable during a rush.
template<class Pay>
static void step(bool canUse,Pay &&pay) {
  locate();
  int offer=-1;
  for(int i=0;i<N;++i){
    const auto &s=Kit::counters[i];
    if(len2(hero.p-s.pos)>54*54||!open(i,true))continue;
    vec3 target=s.apron();
    gDash.blip(target,tint(s.kind),BI_MARKET,false,name(s.kind));
    if(canUse && near2(hero.p,target,1.66f,.78f) &&
       dot(hero.p-s.pos,target-s.pos)>.38f && len2(flat(hero.v))<5.f)
      offer=i;
  }
  if(offer<0)return;
  const auto &s=Kit::counters[offer];
  bool coffee=s.kind==PR_CART;
  bool hurt=hero.hp<.999f;
  if(!hurt && !Chrome::canCool() && Chrome::rig.coolant>0){
    gDash.hint(fmt("At full health  /  Coolant %.0fs",ceilf(Chrome::rig.coolant)),.16f);
    return;
  }
  if(hero.cash<3){
    gDash.hint(coffee?"DRIFT   /   $3 for an iced coffee and a bun":"COIL   /   $3 for a chilli dog and a tonic",.18f);
    return;
  }
  gDash.hint(coffee?"E: $3  Iced coffee + bun  /  Heal & cool":"E: $3  Chilli dog + tonic  /  Heal & cool",.16f);
  if(!gKeys.act)return;
  gKeys.act=false;
  if(!pay(3L))return;
  float hp=hero.hp;
  hero.hp=std::min(1.f,hp+.4f);
  Chrome::cool();
  snd.play(SX_VENT,.51f);
  if(gDash.big.empty())gDash.say(name(s.kind),hurt?
    fmt("+%.0f%% health   /   Chrome cooled for 45s",100*(hero.hp-hp)):
    "Chrome cooled for 45s",tint(s.kind),1.9f);
  for(auto &n:life.folk()){
    if(!n.on||!n.vendor||n.mode!=Life::M_STAND||!Life::up(n)||Life::upset(n)||len2(n.p-s.pos)>1.9f)continue;
    life.present(n,hero.p);
    life.look(n,hero.p,1.88f);
    life.speak(n,coffee?L_DRIFT_DONE:L_COIL_DONE);
    life.hushT=std::max(life.hushT,3.8f);
    break;
  }
}
}
