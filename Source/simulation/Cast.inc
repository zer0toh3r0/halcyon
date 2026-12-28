// ============================================================================
//  18. MISSIONS
//      Twelve jobs that lead into one another, and the machinery they share:
//      the cast, talking scenes, mission cars, computer rivals and races.
// ============================================================================

#include "underline/Paddock.inc"
static const char *CAST_NAME[C_ROLES] = {"DEX", "MINA", "MURRAY", "LORRAINE", "MO", "VIC LAZLO", "CHIP", "PRESTON LOTT", "BEA", "DOT", "FAY", "FARE", "SLEDGE", "VALE", "KILO", "SABLE", "MOTH", "WRENCH", "AURELIA", "HOUR", "WICK", "MOLE", "STATIC", "HALO", "IDLE", "TORQUE", "SPIN", "WREN", "MARLOW", "OSEI", "NAND", "TRASK", "RENN", "SOREL"};
static Look castLook(int who, uint32_t seed = 0) {
  if (who==C_DEX) return skaterLook();
  if (who>=C_WREN && who<C_ROLES)return watchOfficer(who);
  if (who>=C_WICK && who<C_WREN)return Bay::look(who<=C_IDLE?who-C_WICK:who==C_TORQUE?Bay::TORQUE:Bay::SPIN);
  if (who>=C_SLEDGE && who<=C_HOUR) return lcLook(who,seed);
  Rng r(100 + who);
  if (who == C_FARE) {
    Rng q(seed);
    Look guest=randomLook(q); guest.skinID=SK_CAST; return guest;
  }
  Look l = citizenLook(r);
  l.skinID=SK_CAST;
  l.bag = l.hold = l.hatT = l.beard = l.wear = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = l.glasses = l.fem = false;
  l.longS = true;
  l.belly = 0;
  l.scale = 1;
  l.shoeT = 1;
  l.sole = rgb(0x1c1a18);
  switch (who) {
    case C_MINA:
      l.fem = true;
      l.skin = rgb(0xb07a54);
      l.topT = 1;
      l.top = rgb(0xe8467c);
      l.pants = rgb(0x2a2c38);
      l.baggy = 1.3f;
      l.hatT = 1;
      l.hat = rgb(0xf5b52a);
      l.hairT = 1;
      l.hair = rgb(0x1a1210);
      l.shoeT = 0;
      l.shoe = rgb(0xf0ece0);
      l.sole = rgb(0xe8e0d0);
      l.scale = .95f;
      l.phones = true;
      break;
    case C_MURRAY:
      l.skin = rgb(0xd8a888);
      l.topT = 2;
      l.top = rgb(0x7a5a34);
      l.top2 = rgb(0xd8d0b8);
      l.open = true;
      l.pants = rgb(0x4a4238);
      l.hatT = 2;
      l.hat = rgb(0xf2b21a);
      l.hairT = 8;
      l.hair = rgb(0xb8b4ac);
      l.beard = 3;
      l.belly = .85f;
      l.shoe = rgb(0x2a1c14);
      l.glasses = true;
      break;
    case C_LORRAINE:
      l.fem = true;
      l.skin = rgb(0xe0b494);
      l.topT = 3;
      l.top = rgb(0x8a2a5a);
      l.pants = rgb(0x1c1a20);
      l.hairT = 5;
      l.hair = rgb(0xc8482a);
      l.shoe = rgb(0x18141a);
      l.wear = WR_SCARF;
      l.trim = rgb(0xe8c84a);
      l.glasses = true;
      l.scale = 1.02f;
      break;
    case C_MO:
      l.skin = rgb(0x6a4430);
      l.topT = 6;
      l.top = rgb(0x1a9a8a);
      l.trim = rgb(0xf0f0e8);
      l.pants = rgb(0x2a3a4a);
      l.hairT = 7;
      l.hair = rgb(0x120e0c);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d8d0);
      l.bag = 4;
      l.bagC = rgb(0xe86a1a);
      l.wear = WR_SHORTS | WR_POUCH;
      break;
    case C_VIC:
      l.skin = rgb(0xdcb090);
      l.topT = 3;
      l.top = rgb(0xc8b080);
      l.pants = rgb(0x2c2826);
      l.hatT = 4;
      l.hat = rgb(0x3a2c24);
      l.hairT = 4;
      l.hair = rgb(0xd0ccc4);
      l.beard = 2;
      l.wear = WR_SCARF | WR_CAMERA;
      l.trim = rgb(0xa82a2a);
      l.shoe = rgb(0x3a2418);
      l.glasses = true;
      break;
    case C_CHIP:
      l.skin = rgb(0xe8bc9c);
      l.topT = 2;
      l.top = rgb(0xf5c518);
      l.pants = rgb(0x26282c);
      l.hatT = 7;
      l.hat = rgb(0xf5c518);
      l.wear = WR_VEST | WR_BELT;
      l.shoeT = 2;
      l.shoe = rgb(0xe8b81a);
      l.beard = 1;
      l.bulk = 1.15f;
      break;
    case C_LOTT:
      l.skin = rgb(0xecc4a8);
      l.topT = 4;
      l.top = rgb(0xe8e2d0);
      l.pants = rgb(0xe8e2d0);
      l.hairT = 8;
      l.hair = rgb(0xe8dcc0);
      l.wear = WR_TIE;
      l.trim = rgb(0xf5c518);
      l.shoe = rgb(0xf4f0e4);
      l.belly = .5f;
      break;
    case C_BEA:
    case C_DOT:
    case C_FAY:
      l.fem = true;
      l.skin = rgb(who == C_DOT ? 0x8a5a3c : 0xe8c4a8);
      l.topT = who == C_FAY ? 2 : 3;
      l.top = rgb(who == C_BEA ? 0x5a7ab8 : who == C_DOT ? 0xb84a6a : 0x6a9a5a);
      l.pants = rgb(0x54504a);
      l.hairT = who == C_DOT ? 9 : 5;
      l.hair = rgb(who == C_FAY ? 0xc8b8e0 : 0xe4e0dc);
      l.glasses = true;
      l.scale = .92f;
      l.wear = WR_SCARF;
      l.trim = rgb(0xf0e0c0);
      l.bag = 2;
      l.bagC = rgb(0xd8b0c0);
      l.shoe = rgb(0x6a4a3a);
      break;
    default:
      break;
  }
  struct Face {
    float age;
    int cut, mane;
    uint32_t face, eyes;
  };
  static const Face F[] = {{-.15f, CT_TWISTS, BD_NONE, 11, 0},        {-.20f, CT_WAVY, BD_NONE, 5, 0x5a3418},   {.80f, CT_BALDING, BD_STUBBLE, 9, 0x6f93b4}, {.38f, CT_BOB, BD_NONE, 14, 0x7d9a72},
                           {.05f, CT_ROWS, BD_NONE, 3, 0},            {.85f, CT_PONY, BD_FULL, 21, 0x7a8c98},   {.32f, CT_CREW, BD_CIRCLE, 17, 0x8a6a34},    {.55f, CT_BALDING, BD_NONE, 8, 0x86a8c4},
                           {.95f, CT_BOB, BD_NONE, 31, 0x7fa0ba},     {.90f, CT_BUN, BD_NONE, 26, 0x4a2c16},    {1.0f, CT_PIXIE, BD_NONE, 37, 0x7d9a72}};
  if (who < C_FARE) {
    const Face &f = F[who];
    l.age = f.age, l.cut = f.cut, l.mane = f.mane, l.face = f.face, l.eyes = f.eyes;
  }
  lcContacts(l,who);
  return l;
}

// Distinctive hand positions ride on the normal stance, preserving its feet,
// head tracking and breathing. Keep the arms free when an actor starts moving.
static void lcPose(Skel &k, const Look &l, float speed) {
  const int role=l.lcRole;
  if(role>=C_WREN && role<C_ROLES && speed<.82f && !l.lcSeated) {
    auto j=k.j;
    const vec3 up=norm(j[J_CHEST]-j[J_PELVIS]),r=norm(j[J_SHR]-j[J_SHL]),f=norm(cross(up,r));
    auto palm=[&](int side,vec3 p,vec3 dir,float st){
      int a=side?J_SHR:J_SHL,pm=side?J_PMR:J_PML;
      float o=side?1.f:-1.f;
      float w=smooth(.82f,.02f,speed);
      j[a+2]=lerpM(j[a+2],p,w);
      j[a+1]=ik2(j[a],j[a+2],UARM*l.scale,FARM*l.scale,norm(r*o*.64f-up*.83f-f*.39f));
      j[pm]=j[a+2]+norm(dir)*st;
    };
    float tap=powf(sat(.5f+.5f*sinf(l.lcClock*14)),3.f)*smooth(.0f,.65f,sinf(l.lcClock*2.7f));
    if(role==C_WREN){
      palm(0,j[J_PELVIS]+f*.211f-r*.15f+up*(l.hold==2?.172f:.078f+.011f*tap),r*.83f-up*.6f,l.hold==2?.11f:.076f);
    }else if(role==C_SOREL&&l.hold==3){
      palm(0,j[J_PELVIS]+f*.16f-r*.243f+up*.032f,-up,.108f);
    }else if(role==C_RENN||role==C_MARLOW){
      for(int q=0;q<2;q++)palm(q,j[J_PELVIS]-f*.233f+r*(q?.059f:-.062f)+up*(q?.050f:.098f),q?f:-f,.078f);
    }else if(role==C_OSEI||role==C_TRASK) {
      palm(1,j[J_PELVIS]+f*.155f+r*.195f+up*.119f,-f,.075f);
    }else if(role==C_NAND){
      palm(0,j[J_PELVIS]+f*.24f-r*.06f+up*.17f,up,.066f);
    }
    return;
  }
  if ((role!=C_BROKER && role!=C_SABLE && role!=C_VALE && role!=C_WRENCH) || speed>.95f) return;
  vec3 *j=k.j;
  const vec3 up=norm(j[J_CHEST]-j[J_PELVIS]), r=norm(j[J_SHR]-j[J_SHL]), f=norm(cross(up,r));
  for (int q=0;q<2;q++) {
    const float o=q?1.f:-1.f;
    const int sh=q?J_SHR:J_SHL, pm=q?J_PMR:J_PML;
    vec3 hand, palm;
    if(role==C_BROKER) {
      hand=j[J_PELVIS]+f*(q?.201f:.241f)+up*(q?.167f:.193f)+r*(o*.063f);
      palm=norm(-f+up*(q?.3f:-.5f));
    } else if(role==C_WRENCH){
      hand=j[J_PELVIS]+f*(q?.231f:.085f)+up*(q?.045f:-.068f)+r*(o*(q?.262f:.307f));
      palm=norm(-r*o-up*(q?.5f:.1f));
    } else if (role==C_SABLE && q) {
      hand=j[J_CHEST]+f*.241f-up*.117f+r*.147f;
      palm=norm(up*.55f-r);
    } else if(role==C_VALE) {
      hand=j[J_PELVIS]-f*(q?.213f:.177f)+up*(q?.091f:.104f)+r*(o*.077f);
      palm=norm(f+up*(q?.4f:-.25f));
    } else continue;
    const float dyn=smooth(.95f,.08f,speed);
    j[sh+2]=lerpM(j[sh+2],hand,dyn);
    j[sh+1]=ik2(j[sh],j[sh+2],UARM*l.scale,FARM*l.scale,norm(r*(o*.65f)-up*.8f-f*.38f));
    vec3 dir=norm(j[sh+2]-j[sh+1]);
    j[pm]=j[sh+2]+norm(lerpM(restPalm(dir,f,up,q),palm,dyn))*(role==C_SABLE?.115f:.075f);
  }
}

static void lcPerform(MB &b,const Snap &s,const NpcS &n,Look l,float d,bool outdoors) {
  if(d>150.f)return;
  l.lcClock=s.t; l.lcMotion=sat(n.speed*.155f);
  Skel sk=npcSkel(n,l,s);
  if(l.lcRole<C_WREN || (!n.pose && n.speed<.82f))lcPose(sk,l,n.speed);
  Mood mood=moodOf(n);
  mood.lcClock=s.t;
  if(LC::scene&&n.talk>0&&l.lcRole>=0&&l.lcRole<C_ROLES&&speechBus::speaks(CAST_NAME[l.lcRole]))
    speechBus::perform(mood,s.t);
  if(l.lcRole>=0 && n.speed<.5f && d<15) {
    // Keep eyes on the opposite mark during a conversation. Speech motion
    // samples the presentation time, even while the street clock is paused.
    const float t=s.t+1.31f*l.lcRole;
    const vec3 u=norm(sk.j[J_CHEST]-sk.j[J_PELVIS]);
    vec3 f=yawDir(n.yaw),r=cross(f,vec3{0,1,0});
    const float pitch=(l.scale-1.f)*-1.10f-.016f+n.talk*(.022f*sinf(t*5.7f)+.018f*sinf(t*3.1f));
    const float glance=.036f*sinf(t*.91f)+.017f*sinf(t*2.35f);
    vec3 gaze=norm(f+u*pitch+r*glance);
    const vec3 shift=u*(.0028f*sinf(t*2.14f))+f*(.005f*n.talk*sinf(t*3.35f));
    sk.j[J_HEAD]+=shift;
    sk.j[J_LOOK]=sk.j[J_HEAD]+gaze*.2f;
  }
  if(l.lcRole==C_WREN){mood.smile=.065f+.21f*n.talk*sinf(s.t*1.63f);mood.brow=-.17f+.12f*sinf(s.t*1.97f);}
  if(l.lcRole==C_RENN||l.lcRole==C_MARLOW)mood.brow=-.26f,mood.smile=-.06f;
  if(l.lcRole==C_OSEI)mood.brow=.08f,mood.smile=.167f;
  if(l.lcRole==C_BROKER || l.lcRole==C_VALE) mood.smile=.06f, mood.brow=-.16f;
  if(l.lcRole==C_SLEDGE) mood.brow=-.42f, mood.smile=.2f;
  if(l.lcRole==C_MOTH) mood.smile=.48f, mood.brow=.21f;
  drawPerson(b,sk,l,lodFor(d),mood);
  if(outdoors) fx.feet(sk,d);
}

static void lcDrawCast(MB &b,const Snap &s,const View &v,int who,vec3 p,float yaw,bool talking=false,uint32_t seed=0) {
  NpcS n{};
  n.id=(int16_t)(900+who);
  n.p=p; n.yaw=yaw;
  if(LC::scene)talking=who>=0&&who<C_ROLES&&speechBus::speaks(CAST_NAME[who]);
  n.talk=talking?1.f:0.f;
  lcPerform(b,s,n,castLook(who,seed),len(p-v.eye),false);
}
// Somebody with a part to play. He keeps a short diary of where he was, so that replays show him there.
struct CastMember {
  struct Past {
    float t;
    vec3 p;
    float yaw, sp, ph;
  };
  bool on = false, vanish = false;
  int who = 0;
  Look look;
  vec3 p, to, home;
  float yaw = 0, face = 0, sp = 0, ph = 0, pace = 1.7f, stuck = 0;
  std::vector<Past> past;
  int tick = 0;
  void put(int w, vec3 at, float y, uint32_t seed = 0) {
    *this = CastMember();
    on = true;
    who = w;
    look = castLook(w, seed);
    p = to = home = onLand(at);
    yaw = face = y;
  }
  void walk(vec3 q, float v = 1.7f, bool gone = false) {
    to = q;
    pace = v;
    vanish = gone;
    stuck = 0;
  }
  bool there() const { return len(flat(to - p)) < .5f; }
  void step(float dt) {
    if (!on) return;
    vec3 w = flat(to - p);
    float d = len(w), want = d > .35f ? pace : 0;
    for (auto &c : cars.v)
      if (c.on && c.mode == VM_SIM && len2(c.p - p) < 64) {
        vec3 l = c.local(p + vec3{0, .8f, 0});
        float s = c.speed();
        if (fabsf(l.z) < c.s().half.z + .7f && l.x * sgn(s) > 0 && fabsf(l.x) < c.s().half.x + .8f + fabsf(s) * .8f && fabsf(s) > 2) {
          w = c.right() * (l.z >= 0 ? 1.f : -1.f);
          want = 4.5f;
          d = 9;
          if (tick % 90 == 0) snd.play(SX_SHOUT, .5f, 0, look.fem ? 1.6f : 1);
        }
      }  // out of the way of cars
    sp = damp(sp, want, 8, dt);
    if (d > .35f) {
      vec3 dir = norm(w), was = p, n;
      face = atan2f(dir.z, dir.x);
      p += dir * (std::min(sp, d * 4) * dt);
      W.collide(p, .27f, .42f, 1.6f, n);
      p.y = W.ground(p.x, p.z, p.y + .45f).y;
      if (len(p - was) < sp * dt * .3f) {
        if ((stuck += dt) > 1.2f) {
          p += vec3{-dir.z, 0, dir.x} * (dt * 2);
        }
        if (stuck > 5) p = onLand(to + vec3{0, .5f, 0});
      }
    } else if (vanish)
      on = false;
    yaw = lerpAng(yaw, face, 1 - expf(-9 * dt));
    ph += sp * dt * TAU / strideOf(std::max(.5f, sp));
    if (tick++ % 6 == 0) {
      if (past.size() > 600) past.erase(past.begin(), past.begin() + 200);
      past.push_back({gTime, p, yaw, sp, ph});
    }
  }
  void draw(MB &b, const Snap &s, const View &v, bool talking) const {
    NpcS n;
    n.id = (int16_t)(900 + who);
    n.p = p;
    n.yaw = yaw;
    n.phase = ph;
    n.speed = sp;
    if (replay.on) {
      if (past.empty() || s.t < past[0].t) return;
      for (size_t i = past.size(); i-- > 0;)
        if (past[i].t <= s.t) {
          const Past &a = past[i], &c = past[std::min(i + 1, past.size() - 1)];
          float k = c.t > a.t ? sat((s.t - a.t) / (c.t - a.t)) : 0;
          n.p = lerpM(a.p, c.p, k);
          n.yaw = lerpAng(a.yaw, c.yaw, k);
          n.phase = lerpM(a.ph, c.ph, k);
          n.speed = a.sp;
          break;
        }
    } else if (!on)
      return;
    float d = len(n.p - v.eye);
    if (d > 150) return;
    n.talk = talking ? 1.f : 0;
    lcPerform(b,s,n,look,d,true);
  }
};

