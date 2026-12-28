// ============================================================================
//  11. STREET LIFE
//     The crowd: who is about at this hour, where they are going, what they
//     stop for, and what they make of the player. Pigeons and dogs. Traffic and
//     the police follow at the end.
// ============================================================================

// ---- what people say ---------------------------------------------------------
// One table for each situation. Life::speak picks a line nobody nearby is using and that has not been heard lately.
struct Lines {
  const char *const *v;
  int n;
};
#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static const Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};

// the player on wheels
SAY(L_NEAR, "Watch it!", "Yo!", "Hey, I'm walkin' here!", "Whoa!", "Slow down!", "Sidewalk's for walkin'!", "You crazy?!", "Easy, hotshot!",
    "Where's the fire, kid?", "My knees can't take this.", "You got brakes on that thing?", "Learn to steer!", "I almost dropped my knish!", "Nice. Real nice.",
    "Your mother know you do this?")
SAY(L_BUMP, "Ow! What the--", "Are you KIDDING me?", "My coffee!", "Unbelievable!", "I'm calling the cops!", "Every. Single. Day.", "That was my good hip!",
    "You're paying for this suit!", "I just had this cleaned!", "Only in Halcyon.", "I'll sue! My cousin's a lawyer!", "What am I, a speed bump?")
SAY(L_GASP, "Ohhh!", "Ooh, that hurt.", "You good?", "He's okay!", "Oof!", "Walk it off!", "Shake it off, kid!", "I felt that from here.",
    "That's gonna leave a mark.", "Put some ice on it!", "Somebody get him a bagel.", "And THAT is why I take the bus.")
SAY(L_CHEER, "YOOO!", "Did you see that?!", "That was crazy!", "Aw, sick!", "Get it!", "Do it again!", "Off the hook!", "Somebody film this kid!",
    "How is that even possible?", "Ten outta ten!", "My man!", "That's what I'm talkin' about!", "Bananas! Absolutely bananas!", "Kid's got rubber bones!",
    "Ma, you gotta see this!", "I'd pay to see that!", "Physics just quit!")
SAY(L_STUNT, "Did that thing just FLY?!", "He jumped it! He JUMPED it!", "Is this a movie?", "Where's the camera crew?", "Whoa-ho-ho!",
    "I gotta get my eyes checked.", "They do that every day here?", "Who gave him a license?!", "That's comin' outta the deposit!", "Look, up in the sky!")
SAY(L_WATCH, "This kid's pretty good.", "I used to skate. Then I got knees.", "Show us something!", "Do a kickflip!", "Is this gonna be on TV?",
    "My nephew does that. Not that good.", "Go big or go home!", "Keep it movin', kid!", "Five bucks says he falls.", "Ten says he doesn't.")
// cars and crashes
SAY(L_DODGE, "WHOA!", "Are you out of your MIND?!", "It's a SIDEWALK!", "Watch where you're goin'!", "Hey! HEY!", "You drive like my mother-in-law!",
    "The road's over THERE!", "Sweet mercy!", "Who taught you to drive?!", "I got a family!", "That's it, I'm movin' to Cinderfields!", "You nearly took my hat off!")
SAY(L_HORN, "Yeah, yeah, I hear ya!", "Honk at THIS!", "Lean on it, why don't ya!", "Hold your horses!", "I'm walkin' here!", "What, you got a baby in there?",
    "Go around!", "Relax, pal!")
SAY(L_CRASH, "Ooh, that's gonna cost him.", "Somebody call 911!", "Everybody okay?", "Did you see that?!", "And that's why I take the subway.",
    "There goes his insurance.", "That'll buff right out.", "He came outta nowhere!", "I saw the whole thing!", "Is that a hubcap?",
    "Alternate side parking, huh?", "Wait'll the wife hears about this.", "That was a nice car, too.")
SAY(L_LOOK, "What happened here?", "Give 'em some room, people!", "Anybody a doctor?", "I'm getting a picture of this.",
    "Nothin' to see here. Move over, I can't see.", "Oh, this is gonna be on the news.", "Is he breathing? He's breathing.", "Somebody get the guy some water!")
SAY(L_ROAD, "Come on, come on...", "Longest light in the city.", "Walk. Don't walk. Make up your mind.", "I could've been there by now.",
    "After you. No, after you.", "This light hates me.", "Is this thing even working?")
// guns, fists and trouble
SAY(L_GUN, "GUN!", "RUN!", "He's got a gun!", "Get down! GET DOWN!", "Oh no, oh no, oh no--", "Somebody call the cops!", "Not today! NOT TODAY!",
    "Get inside! Go!", "Move! Move! Move!", "I am NOT dying on a Tuesday!")
SAY(L_BOOM, "WHAT WAS THAT?!", "It's gonna blow!", "Everybody back!", "RUN! RUN!", "Holy smokes!", "My ears!", "Get away from the car!")
SAY(L_FIGHT, "Fight! Fight!", "Hey, break it up!", "Hit him with the left!", "Fuhgeddaboudit!", "I got five on the little guy!", "Take it to the Garden!",
    "Somebody do something! Not me.", "Ooooh, he felt that!", "Leave him alone!", "What is this, a hockey game?")
SAY(L_ANGRY, "You wanna go? Let's GO!", "Big mistake, pal!", "Oh, now you done it!", "You picked the wrong guy!", "I boxed Golden Gloves, ya bum!",
    "C'mere! C'MERE!", "Nobody touches the hat!", "That all you got?!", "I grew up on Crane Row!", "Put 'em up!")
SAY(L_HURT, "Ow! What's your problem?!", "Oh, COME on!", "Why?!", "What'd I ever do to you?", "Somebody help!", "Take the wallet! Take it!",
    "You're nuts! NUTS!", "Leave me alone!", "I have a dentist appointment!", "Not the face!")
SAY(L_RISE, "Ooh, my back...", "Did anybody get the plate?", "I'm alright. I'm alright.", "What hit me?", "I'm gonna feel that tomorrow.", "Where's my shoe?",
    "I need to sit down.", "That's it. I'm movin' inland.", "Is this heaven? No... it's the Stacks.", "Ow. Ow. Ow. Ow.")
SAY(L_JACKED, "HEY! THAT'S MY CAR!", "Get outta my car!", "Stop! THIEF!", "I still got payments on that!", "My sandwich is in there!",
    "You won't get far, it's outta gas!", "That's my BROTHER'S car!", "Bring that back! BRING IT BACK!", "I just had it washed!")
SAY(L_JACKBIKE, "HEY! THAT'S MY BIKE!", "Get offa my bike!", "Stop! THIEF!", "My lunch is on that!", "I only just got that!",
    "It pulls to the left! Serves you right!", "That's my BROTHER'S bike!", "Bring that back! BRING IT BACK!", "I locked it! I ALWAYS lock it!")
SAY(L_JACKBUS, "HEY! That's a city BUS!", "There's people on there!", "You need exact change, pal!", "You can't steal the CROSSTOWN!", "Fine! YOU drive it!",
    "I got a schedule to keep!", "Bring that back! BRING IT BACK!")
SAY(L_JACKTRUCK, "HEY! THAT'S MY TRUCK!", "I got deliveries in there!", "The boss is gonna KILL me!", "Stop! THIEF!", "There's a piano in there!",
    "Bring that back! BRING IT BACK!")
SAY(L_JACKCOP, "That's a POLICE car, genius!", "You are in SO much trouble!", "Officer needs assistance! And a ride!",
    "Bring back that car! My lunch is in it!", "Stop! That's city property!")
SAY(L_YANK, "Outta the car! OUT!", "Gimme my car back!", "Got ya, ya punk!", "This is MY seat!")
SAY(L_COPS, "Hello, 911? You're not gonna believe this.", "Yeah, police? Send everybody.", "Officer! OFFICER!", "Yes, I'll hold. I'll HOLD?!",
    "I need the cops, corner of right here!", "He's wearing... clothes. Regular clothes!", "Yes ma'am, I can describe him.",
    "They're putting me on hold again!")
SAY(L_AIMED, "Okay! Okay! Easy!", "Take it, take whatever you want!", "I got forty bucks and a MetroCard!",
    "Don't shoot! I'm a baseball fan, I've suffered enough!", "Be cool, man. Be cool.", "Hands are up! See? Up!")
SAY(L_FLEE, "AAAH!", "Help!", "Outta my way!", "Go, go, go!", "Taxi! TAXI!", "He's nuts!", "I'm too young! I'm fifty-three!", "Somebody stop him!", "Mommyyy!")
SAY(L_SEIZED, "AAAGH!", "HeyÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬ÃƒÂ¢Ã¢â€šÂ¬Ã‚ÂLET GO of me!", "What the fuck!", "NoÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬ÃƒÂ¢Ã¢â€šÂ¬Ã‚Âno no NO!", "Help! HELP!", "Don't touch me!", "Let GO! Let GO!", "Stop grabbing me!", "You fuckingÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬ÃƒÂ¢Ã¢â€šÂ¬Ã‚Â")
SAY(L_KIDSEIZE, "AAAGH!", "HeyÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬ÃƒÂ¢Ã¢â€šÂ¬Ã‚ÂLET GO of me!", "NoÃƒÆ’Ã‚Â¢ÃƒÂ¢Ã¢â‚¬Å¡Ã‚Â¬ÃƒÂ¢Ã¢â€šÂ¬Ã‚Âno no NO!", "LET GO!", "Help! HELP!", "Don't touch me!", "Mommy! MOMMY!", "You're hurting me!", "Let GO of me!", "Somebody help me!", "I'm too young for this!")
SAY(L_KIDFLEE, "AAAH!", "Help!", "Mommyyy!", "He's touched me!", "Somebody stop him!", "I'm too young for this!", "Let me go!", "Run, run, run!", "Daddy help me!")
// daily life
SAY(L_PHONE, "I'm on the corner. No, the OTHER corner.", "Can you hear me now? ...Now?", "Buy low! Low! LOW!", "You're breaking up. No, the phone!",
    "I'm five minutes away. (I'm not.)", "Tell him I'm in a meeting.", "Ma. Ma. MA. I ate.", "So I says to him, I says...",
    "What do you mean the deal fell through?", "I got nights and weekends free!", "Who is this? No, who is THIS?", "Yeah, I'm in the city. It's loud.",
    "He sent it by fax. By FAX!", "No, you hang up.", "I paid three hundred for this phone.")
SAY(L_CHAT, "So he says to me, he says...", "Get outta here!", "No! He did NOT.", "Two bedrooms, eighteen hundred. Can you believe it?",
    "I'm tellin' ya, best slice in the city.", "You gotta see this show.", "She moved to GLASSWORKS.", "That's what I said!",
    "It's not the heat, it's the humidity.", "Next year's their year. I can feel it.", "Rent-controlled! Since 1974!",
    "And then the pigeon took the WHOLE sandwich.", "I don't cook. I have menus.", "The seven train? Don't get me started.", "You call that a bagel?",
    "He's an actor. So, a waiter.")
SAY(L_TOURIST, "Excuse me, is this the Needle?", "Everything is so TALL!", "Honey, get the billboard in!", "Which way is Lantern Row?",
    "Are we in Lowmarket?", "Say cheese!", "It smells... historic.", "Is that a real cowboy?", "The guidebook said nothing about this.",
    "Eleven dollars for a SANDWICH?", "Do we tip him?", "I think that man is famous.", "Look! Steam! From the street!", "One more picture. Just one more.")
SAY(L_BIZ, "Outta the way, I'm late.", "Move it, people!", "Sell. SELL!", "I need it yesterday.", "Lunch is for interns.", "Synergy. Remember that word.",
    "I bill by the minute, pal.", "The market's down again...")
SAY(L_WALK, "Smells like pretzels.", "Pigeons. Rats with wings.", "Where'd I park?", "Love this town.", "Eight million people and I step in gum.",
    "Is that a cloud? I don't trust it.", "Coffee first. Then the world.", "They're digging up the street AGAIN?", "I walked thirty blocks today. Thirty!",
    "Every shoe store has a going-out-of-business sale. For ten years.", "Best city in the world. Worst parking.", "Home team lost again.")
SAY(L_VEND, "Coil's hot. Who's next?", "Chilli dog, iced tonic, three down.", "Extra hot? Got you.", "Two for the night shift!", "Cash or tap, friend.")
SAY(L_DRIFT, "Coffee on ice! Three for the set.", "Buns are fresh! Last batch before shift change.", "Your chrome running hot?", "Got time for coffee?")
SAY(L_DRIFT_DONE, "Easy on those circuits.", "Here. Take the corner one.", "Careful, the lid's loose.", "Cup's cold. Bun's warm.")
SAY(L_COIL_DONE, "Extra sauce. On me.", "Drink up, chrome.", "Mind that first bite.", "See you next shift!")
SAY(L_BUY, "One set, please.", "Same as yesterday.", "One for the road.", "Keep the change.", "First break in nine hours.")
SAY(L_HAIL, "TAXI!", "Yo, taxi!", "Hey! Over here!", "He was empty! He was EMPTY!", "The Spire! I'm going to the Spire!", "Come on, light's on!",
    "Fifteen minutes. Fifteen!")
SAY(L_PAPER, "Huh. Page Six is all lies.", "They blew it in the ninth.", "Says here it might rain.", "Seven letters... 'nuisance'...", "Rents are up. Shocker.",
    "Horoscope says stay home.")
SAY(L_PIC, "Say cheese!", "Smile! You're in Halcyon!", "A little to the left!", "This is going in the album.", "Did you blink? You blinked.",
    "Twenty-four exposures, make it count.")
SAY(L_JOG, "On your left!", "Pace... is... good...", "Six more miles!", "Coming through!", "Why do I do this?")
SAY(L_DOG, "Good boy!", "He doesn't bite. Much.", "Come on, do your business.", "Leave the pigeon alone, Rocky.", "Heel! HEEL! ...Close enough.",
    "He's a rescue. So am I.")
SAY(L_RAIN, "Five bucks for this umbrella. Five!", "There goes my hair.", "Told ya it was gonna rain.", "Every cab's taken. Of course.",
    "I just HAD these shoes shined!", "Nice weather for ducks.")
SAY(L_NIGHT, "City that never sleeps. I'm tryin' to.", "You know a place that's open?", "One more, then home.", "I love this town at night.",
    "Which way's the after-party?", "Hold the last train!")
SAY(L_PARK, "You forget you're in the city.", "Smell that? Trees!", "Watch out for the horses.", "Leaves are turning.", "I'd live here if they let me.",
    "Did that squirrel just wink at me?")
SAY(L_BRIDGE, "Don't look down.", "What a view, huh?", "Halfway! I think.", "You can see the refineries from here. Sorry.", "It's windy up here!",
    "Get the skyline behind us!")
SAY(L_MAINLAND, "We got parking here, y'know.", "That's the best view of the city. From HERE.", "City people...", "Right on red, buddy!",
    "Tomatoes are comin' in nice.", "Nobody pumps their own gas.", "The Ring's a mess.")
SAY(L_DANCE, "Drop it!", "That's my JOINT!", "Turn it up!", "Ayyyy!", "Uh! Uh!", "Rock with it!", "Who brought the tape? RESPECT.")
SAY(L_STARE, "Can I help you?", "You want somethin'?", "Do I know you?", "What are you lookin' at?", "Personal space, pal.", "Nice shoes.",
    "I don't have any change.")
SAY(L_THANKS, "Thanks, bub.", "Watch your step.", "'Scuse me.", "Pardon.", "Comin' through.")
SAY(L_SPLASH, "He went IN!", "In the TIDAL BAY?! Oh, buddy, no.", "Man overboard!", "You're gonna need shots for that.", "Hope he can swim!")
#undef SAY
// ---- where people walk -------------------------------------------------------
// Straight stretches of pavement, crosswalks, park paths, the bridge's walkways and the plaza, joined at nodes. Every link exists twice, once for each
// direction. Built once from the map; what stands in the way is seen by the walkers themselves.
struct WalkNet {
  enum Kind { SIDE, CROSS, PATH, DRIVE, PLAZA, DECK, PIER, TOWN };  // DRIVE: the park loop, shared with joggers. DECK: the bridge
  struct Link {
    int a = 0, b = 0, rev = 0;
    vec3 p, d;
    float len = 0, lo = -1, hi = 1;
    int kind = SIDE, nd = -1, ph = 0;
  };  // lo..hi: room to either side, right positive. nd, ph: the signal and the traffic a crosswalk waits for, nd -1 without one
  struct Node {
    vec3 p;
    std::vector<int> out;
  };
  std::vector<Node> node;
  std::vector<Link> link;
  static constexpr float CELL = 40;
  static const int CX = 100, CZ = 66;
  std::vector<std::vector<int>> cell;
  struct Corner {
    int n;
    const Poly *pad;
    int id;
  };
  std::vector<Corner> corner;
  std::deque<Poly> own;

  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }  // right hand of a heading
  int add(vec3 p) {
    node.push_back({p, {}});
    return (int)node.size() - 1;
  }
  int join(int a, int b, int kind, float lo, float hi) {
    vec3 e = node[b].p - node[a].p;
    float L = len(e);
    if (a == b || L < .1f) return -1;
    int i = (int)link.size();
    Link l;
    l.a = a;
    l.b = b;
    l.rev = i + 1;
    l.p = node[a].p;
    l.d = e / L;
    l.len = L;
    l.lo = lo;
    l.hi = hi;
    l.kind = kind;
    link.push_back(l);
    l.a = b;
    l.b = a;
    l.rev = i;
    l.p = node[b].p;
    l.d = l.d * -1.f;
    l.lo = -hi;
    l.hi = -lo;
    link.push_back(l);
    node[a].out.push_back(i);
    node[b].out.push_back(i + 1);
    return i;
  }
  // Puts a node on a link at the point nearest q, or returns the end that is close by.
  int split(int i, vec3 q) {
    Link A = link[i];
    float s = clampf(dot(q - A.p, A.d), 0, A.len);
    if (s < 2.5f) return A.a;
    if (A.len - s < 2.5f) return A.b;
    int m = add(A.p + A.d * s), r = A.rev, n = (int)link.size();
    Link f = A, g = link[r];
    link[i].b = m;
    link[i].len = s;
    link[r].b = m;
    link[r].len = A.len - s;
    f.a = m;
    f.p = node[m].p;
    f.len = A.len - s;
    f.rev = r;
    g.a = m;
    g.p = node[m].p;
    g.len = s;
    g.rev = i;
    link.push_back(f);
    link.push_back(g);
    link[i].rev = n + 1;
    link[r].rev = n;
    node[m].out = {n, n + 1};
    return m;
  }
  int nearest(vec3 p, float maxD, int skip = 0) const {  // brute force, for building; skip: bit per kind
    int b = -1;
    float bd = maxD;
    for (size_t i = 0; i < link.size(); i++) {
      const Link &l = link[i];
      if (skip >> l.kind & 1) continue;
      float s = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * s);
      if (d < bd) {
        bd = d;
        b = (int)i;
      }
    }
    return b;
  }
  void tie(int n, float maxD, int kind, int skip) {
    int l = nearest(node[n].p, maxD, skip | 1 << CROSS);
    if (l < 0) return;
    int m = split(l, node[n].p);
    if (m != n) join(n, m, kind, -1, 1);
  }
  std::vector<int> strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed = false) {
    std::vector<int> o;
    for (vec3 q : p) o.push_back(add(q));
    for (size_t i = 0; i + 1 < o.size(); i++) join(o[i], o[i + 1], kind, lo, hi);
    if (closed) join(o.back(), o[0], kind, lo, hi);
    return o;
  }
  // A loop of pavement inside a kerb outline.
  void loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip = nullptr) {
    Poly q = insetPoly(pad, [&](vec2) { return in; });
    if (q.size() < 3) return;
    float sg = polyArea(q) > 0 ? 1.f : -1.f;
    own.push_back(pad);
    std::vector<int> n;
    for (vec2 c : q) {
      n.push_back(add({c.x, y, c.y}));
      corner.push_back({n.back(), &own.back(), id});
    }
    for (size_t i = 0; i < n.size(); i++) {
      int a = n[i], b = n[(i + 1) % n.size()];
      vec3 e = node[b].p - node[a].p;
      if (len(e) < .5f || (skip && skip(node[a].p, node[b].p))) continue;
      vec3 r = side(norm(e));
      vec2 inw = vec2{-e.z, e.x} * sg;
      bool in_ = r.x * inw.x + r.z * inw.y > 0;
      float k = in - .75f, w = walk - in - .45f;
      join(a, b, kind, in_ ? -k : -w, in_ ? w : k);
    }
  }
  static bool inside(const Poly &p, float x, float z) {
    float s = polyArea(p) > 0 ? 1.f : -1.f;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 a = p[i], b = p[(i + 1) % p.size()];
      if (((b.x - a.x) * (z - a.y) - (b.y - a.y) * (x - a.x)) * s < 0) return false;
    }
    return true;
  }
  // Crosswalks: from every corner straight ahead to the nearest corner on the far side of the road.
  void crossings() {
    const vec3 D[4] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
    std::vector<std::vector<int>> grid(CX * CZ);
    for (size_t i = 0; i < corner.size(); i++) grid[cellOf(node[corner[i].n].p)].push_back((int)i);
    for (size_t i = 0; i < corner.size(); i++)
      for (int k = 0; k < 4; k++) {
        vec3 c = node[corner[i].n].p;
        if (inside(*corner[i].pad, c.x + D[k].x * 4, c.z + D[k].z * 4)) continue;
        int best = -1;
        float bd = 36;
        int g = cellOf(c);
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) {
            int h = g + dz * CX + dx;
            if (h < 0 || h >= CX * CZ) continue;
            for (int j : grid[h])
              if (corner[j].id != corner[i].id) {
                vec3 e = node[corner[j].n].p - c;
                float a = dot(e, D[k]);
                if (a > 9 && a < bd && len(e - D[k] * a) < 4.2f) {
                  bd = a;
                  best = j;
                }
              }
          }
        if (best <= (int)i) continue;
        vec3 m = (c + node[corner[best].n].p) * .5f;
        int nd = -1;
        float nb = 30;
        for (size_t q = 0; q < gMap.node.size(); q++)
          if (gMap.node[q].signal) {
            float d = len(gMap.node[q].p - m);
            if (d < nb) {
              nb = d;
              nd = (int)q;
            }
          }
        int l = join(corner[i].n, corner[best].n, CROSS, -1.5f, 1.5f);
        if (l >= 0)
          for (int q : {l, l + 1}) {
            link[q].nd = nd;
            link[q].ph = k < 2 ? 0 : 1;
            if (nd >= 0 && len(gMap.node[nd].p - vec3{264, 0, -912}) < 1) {
              const bool r = dot(m - gMap.node[nd].p, side(link[q].d)) > 0;
              link[q].lo = r ? -.2f : -2;
              link[q].hi = r ? 2 : .2f;
            }
          }  // at the rotary they keep off the ring
      }
  }
  static int cellOf(vec3 p) {
    int a = std::max(0, std::min(CX - 1, (int)((p.x - MAP_X0) / CELL))), b = std::max(0, std::min(CZ - 1, (int)((p.z - MAP_Z0) / CELL)));
    return b * CX + a;
  }
  void build() {
    for (vec3 p : gMap.hFoot) add(p);
    for (const auto &s : gMap.hStep) {
      bool crossing=s.nd>=0;
      vec3 p=(gMap.hFoot[s.a]+gMap.hFoot[s.b])*.5f;
      int ds=districtAt(p);
      int kind=crossing?CROSS
           :s.nd==-2?PLAZA
           :ds==DS_CINDERFIELDS?TOWN
           :ds==DS_SPAN||gMap.road[s.rd].kind==RK_BRIDGE?DECK
           :ds==DS_GREENHOLLOW?(p.z<-800?DRIVE:PATH)
           :ds==DS_BLACKWATER||ds==DS_DROWNED_QUARTER||(p.x<170&&p.z>=-346&&p.z<=-203)?PIER
           :SIDE;
      int k=join(s.a,s.b,kind,crossing?-1.35f:-1.55f,crossing?1.35f:1.55f);
      if (crossing && k>=0) {
        link[k].nd=link[k+1].nd=s.nd;
        link[k].ph=link[k+1].ph=s.phase;
      }
    }
    cell.assign(CX * CZ, {});
    for (int i = 0; i < (int)link.size(); i++)
      if (link[i].rev > i) {
        int last = -1;
        const Link &l = link[i];
        for (float s = 0;; s += 10) {
          int c = cellOf(l.p + l.d * std::min(s, l.len));
          if (c != last) cell[c].push_back(i);
          last = c;
          if (s >= l.len) break;
        }
      }
    corner.clear();
    own.clear();
  }
  template <class F>
  void near(vec3 p, float r, F &&fn) const {
    int a0 = (int)((p.x - r - MAP_X0) / CELL), a1 = (int)((p.x + r - MAP_X0) / CELL), b0 = (int)((p.z - r - MAP_Z0) / CELL),
        b1 = (int)((p.z + r - MAP_Z0) / CELL);
    for (int b = std::max(0, b0); b <= std::min(CZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(CX - 1, a1); a++)
        for (int i : cell[b * CX + a]) fn(i);
  }
  // The stretch of pavement nearest to p, -1 when there is none within r. s: how far along it.
  int find(vec3 p, float r, float *s = nullptr) const {
    int b = -1;
    float bd = r, bs = 0;
    near(p, r, [&](int i) {
      const Link &l = link[i];
      float q = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * q) + (l.kind == CROSS ? 2 : 0);
      if (d < bd) {
        bd = d;
        b = i;
        bs = q;
      }
    });
    if (s) *s = bs;
    return b;
  }
};
// ---- gestures, and the things people carry -----------------------------------
// All of it works from the snapshot: NpcS::hold says what the free hand is busy with, NpcS::phone how far into it, NpcS::kit what comes along.
enum Hold {
  HD_NONE,
  HD_CALL,
  HD_TEXT,
  HD_BOOTH,
  HD_PAPER,
  HD_SMOKE,
  HD_CAMERA,
  HD_EAT,
  HD_MAP,
  HD_HAIL,
  HD_NOD,
  HD_DANCE,
  HD_DIVE,
  HD_TONGS,
  HD_POINT,
  HD_FOLD,
  HD_LIMP,
  HD_STIR,
  HD_CHECK, HD_RAIN, HD_SIP, HD_ORDER, HD_DRIP, HD_CASCADE,
  HD_RIBBON, HD_MITTS, HD_CHART, HD_FAN
};                                                                       // DIVE: rolling out of the way, NpcS::a seconds into it. DANCE: b which dance
enum KitBits { KT_UMBRELLA = 1, KT_DOG = 2, KT_PRAM = 4, KT_LEFT = 8 };  // LEFT: the right hand is loaded, so gestures use the left

#include "actors/StreetRoles.inc"
#include "actors/StreetGear.inc"
#include "actors/AfterDark.inc"
#include "simulation/SidewalkLife.inc"

// Everybody drawn lately, so that a snapshot can name its clothes even after its owner is gone.
struct Wardrobe {
  static const int N = 8192;
  std::vector<Look> l = std::vector<Look>(N);
  std::vector<float> worn = std::vector<float>(N, -100.f);
  int at = 0;
  int put(const Look &k) {
    for (int i = 0; i < N; i++) {
      at = (at + 1) % N;
      if (gTime - worn[at] > 30 || gTime < worn[at]) break;
    }
    l[at] = k;
    worn[at] = gTime;
    return at;
  }
  const Look &operator[](int i) const { return l[i & (N - 1)]; }
};  // worn: when somebody last had it on, so that a replay finds it
static Wardrobe gWardrobe;

// What somebody's face shows, from what he is doing.
static Mood moodOf(const NpcS &n) {
  Mood m;
  m.talk = n.talk;
  if (n.hold == HD_CALL && n.phone > .10f && (n.pose == PK_NONE || n.pose == PK_SIT)) m.callHand = (n.kit & KT_LEFT) ? 0 : 1;
  m.smile = .9f * n.cheer - .4f * n.react;
  m.brow = .5f * n.cheer + .8f * n.react;
  if (n.pose == PK_FALLEN) m.still = true, m.shut = 1, m.smile = -.4f;
  if (n.pose == PK_RAGDOLL) m.brow = .7f, m.smile = -.9f, m.shut = .5f;
  if (n.pose == PK_PUNCH || n.pose == PK_AIM) m.brow = -.8f, m.smile = -.6f;
  if (n.pose == PK_COWER || n.pose == PK_HANDSUP) m.brow = 1, m.smile = -.8f;
  if (n.pose == PK_SEX) m.brow = .9f, m.smile = -.5f, m.shut = .35f;
  return m;
}
// The long-distance stream uses the same fitted silhouette as the last full
// crowd level. These calls also run on the cast workers. Never request a
// face, enqueue another actor, or issue a GL call from this path.
static void drawFar(MB &b, const Skel &s, const Look &L) {
  const Outfit silhouette{2,0,false,nullptr};
  drawPerson(b,s,L,2,Mood(),&silhouette);
}
static vec3 petCoat(int id) {
  static const unsigned c[] = {0x8a5c34, 0x2a2420, 0xb09468, 0xc8bca8, 0x5a4030, 0xa8743c};
  return rgb(c[(unsigned)id % 6]);
}
static float petSize(int id) {
  static const float s[] = {1.f, .92f, .55f, .62f, 1.12f, .5f};
  return s[(unsigned)id * 7 % 6];
}

// A leased pedestrian still uses the normal wardrobe, interpolated snapshot
// and skinning path. No second, coincident body for street stops.
namespace NW { namespace Stop {
  constexpr int detainedPose=73;
  Skel civilian(const NpcS &n,const Look &l,const Snap &s);
} }
static Skel personSkel(const NpcS &n, const Look &L, const Snap &s) {
  if(n.pose==NW::Stop::detainedPose)return NW::Stop::civilian(n,L,s);
  if (n.hold == HD_DIVE) return clipSkel(n.p, n.yaw, CL_ROLL, n.a, L);
  if (n.pose == PK_SIT && n.a < .98f) {
    vec3 f = yawDir(n.yaw), g = n.p + f * ((n.b < 0 ? -.55f : .55f) * (1 - n.a));
    g.y = std::max(W.ground(g.x, g.z, n.p.y + .05f).y, n.p.y - .52f);
    return blendSkel(walkSkel(g, n.yaw, n.phase, 0, 0, 0, false, L, 0), walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, L, 0), smooth(0, 1, n.a));
  }
  Skel k = npcSkel(n, L, s);
  if(RescueMotion::service(n.pose))return k;
  if (n.pose == PK_SIT)
    for (int h : {(int)J_HIPL, (int)J_HIPR})
      if (float g = W.ground(k.j[h + 2].x, k.j[h + 2].z, n.p.y).y + .085f - k.j[h + 2].y; g > .005f && g < .5f) {
        for (int q : {h + 2, (int)(h == J_HIPL ? J_TOEL : J_TOER), (int)(h == J_HIPL ? J_SOL : J_SOR)}) k.j[q].y += g;
        k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * L.scale, SHIN * L.scale, yawDir(n.yaw) + vec3{0, .3f, 0});
      }  // feet up on a step
  if (n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_COWER || n.pose == PK_PUNCH || n.pose == PK_HANDSUP || n.pose == PK_AIM) return k;
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x};
  vec3 *j = k.j;
  const float sc = L.scale, t0 = s.t;
  const int id = n.id;
  const bool left = n.kit & KT_LEFT;
  const float S0 = left ? -1.f : 1.f;
  auto reach = [&](int q, vec3 h, float w, vec3 pole, vec3 palm, bool raise = false) {
    if (w <= 0) return;
    const int a = q ? J_SHR : J_SHL, pm = q ? J_PMR : J_PML;
    const vec3 elbow = ik2(j[a], h, UARM * sc, FARM * sc, pole);
    // Rotate the arm into the gesture and interpolate the bend separately.
    // Switching the elbow's guide at the first hint of speech snapped it
    // outwards while the wrist was still down by the waist.
    struct Arm {
      quat plane;
      float bend, roll, tilt;
    };
    auto arm = [&](vec3 e, vec3 wrist, vec3 hand) {
      const vec3 u = norm(e - j[a]), f = norm(wrist - e), p = norm(hand);
      const quat plane = qbasis(u, len(cross(u, f)) > .001f ? f : F);
      const vec3 n = qrot(plane, {0, 0, 1});
      return Arm{plane, acosf(clampf(dot(u, f), -1, 1)), atan2f(dot(p, n), dot(p, cross(n, f))), dot(p, f)};
    };
    const vec3 old = j[pm] - j[a + 2];
    const Arm start = arm(j[a + 1], j[a + 2], old), end = arm(elbow, h, palm);
    quat plane;
    if (raise) {
      // Lead a high reach forward past the chest. The direct path from a
      // folded arm to a raised fist can change sides at half a turn.
      const vec3 side = Rt * (q ? 1.f : -1.f);
      const quat mid = qbasis(F * .36f - U * .57f + side * .53f, F * .80f + U - side * .20f);
      plane = qlerp(qlerp(start.plane, mid, w), qlerp(mid, end.plane, w), w);
    } else {
      plane = qlerp(start.plane, end.plane, w);
    }
    const float bend = lerpM(start.bend, end.bend, w), c = cosf(bend), s = sinf(bend);
    const vec3 fore = qrot(plane, {c, s, 0});
    j[a + 1] = j[a] + qrot(plane, {UARM * sc, 0, 0});
    j[a + 2] = j[a + 1] + fore * (FARM * sc);
    // Keep the palm relative to the moving forearm. The length of the
    // marker encodes finger curl. Limit wrist tilt as the hand comes up.
    const float roll = lerpAng(start.roll, end.roll, w), r = cosf(roll);
    const float tilt = lerpM(start.tilt, clampf(end.tilt, -.46f, .46f), w);
    const vec3 side = qrot(plane, {-s * r, c * r, sinf(roll)});
    j[pm] = j[a + 2] + (fore * tilt + side * sqrtf(std::max(0.f, 1 - tilt * tilt))) * lerpM(len(old), len(palm), w);
  };
  const int fr = left ? 0 : 1;
  vec3 lk = norm(j[J_LOOK] - j[J_HEAD]);
  if (fabsf(n.gaze) > .01f) lk = qrot(qaxis(U, -n.gaze), lk);
  const vec3 ch = j[J_CHEST], hd = j[J_HEAD];
  float w = smooth(0, 1, n.phone);
  const vec3 out = Rt * S0;
  // At a food counter b is relative to the instant a meal changes hands.
  // Match the forward reach on either side of that instant.
  auto take=[&](){return ch+(F*.46f+out*.114f-U*.059f)*sc;};
  float receive=n.a>1.5f&&n.pose==PK_NONE?1.f-smooth(0,.68f,n.b):0.f;
  if (w > 0) switch (n.hold) {
      case HD_RIBBON:case HD_MITTS:case HD_CHART:case HD_FAN:
        WalkActs::motion(n,s,L,j,lk,w,reach);
        break;
      case HD_CASCADE: {
        StreetShow show(t0,n,L);
        float beat=show.t*PI/show.beat;
        // Settle into the catch, shift onto the other foot, then extend.
        float sway=sinf(beat-1.09f),load=.5f+.5f*cosf(beat*2+2.35f);
        StreetHands::lean(j,F,Rt,sc,.033f*sway*w,.067f*w,(.012f+.024f*load)*w);
        for(int q=0;q<2;q++){
          float side=q?1.f:-1.f;
          reach(q,show.wrist(show.t,side),w,Rt*(side*.75f)-U,U*.087f);
        }
        // Look up at the crossing arcs. Suppress the base walk's idle scan.
        vec3 focus=norm(F+U*(.7f+.135f*sinf(2*beat)) +Rt*(.26f*sinf(beat+.65f)));
        lk=norm(lerpM(lk,focus,w));
        break;
      }
      case HD_RAIN: {
        // The elbow comes forward to cover the brow. Preserve the cadence
        // of the walk and the motion of the free hand.
        reach(fr,hd+(F*.181f+U*.044f+out*.067f)*sc,w,out+F*.22f,-out*.092f,true);
        lk=norm(lk-U*w*.32f);
        break;
      }
      case HD_ORDER: {
        float ask=smooth(.04f,.32f,n.a)*smooth(1.38f,.84f,n.a);
        float extend=smooth(-.44f,0,n.b);
        vec3 palm=ch+(F*.27f+out*.114f-U*(.145f-.15f*ask))*sc;
        reach(fr,lerpM(palm,take(),extend),w,out*.64f-U,lerpM(-out,U,ask)*(.077f+.024f*extend));
        lk=norm(lk-U*w*(.1f*ask+.15f*extend));
        break;
      }
      case HD_SIP: {
        float sip=StreetHands::sip(t0,id);
        float sway=sinf(n.phase)*sat(n.speed);
        vec3 low=ch+(F*(.257f+.022f*sway)+out*.145f-U*(.09f-.013f*sway))*sc;
        vec3 high=hd+(F*.13f+out*.092f-U*.261f)*sc;
        reach(fr,lerpM(lerpM(low,high,sip),take(),receive),w,out*.64f-U,-out*.101f);
        lk=norm(lk-U*(w*lerpM(sip*.225f,.15f,receive)));
        break;
      }
      case HD_TONGS:
      case HD_DRIP: {
        // A service beat travels continuously from prep to presentation
        // and back. The cook keeps the hot tongs in the other hand.
        bool grill=n.hold==HD_TONGS;
        float a=t0*(grill?2.54f:1.88f)+id,sw=sinf(a),lift=.5f-.5f*cosf(a*2);
        float offer=StreetHands::offer(n.a),side=grill?-1.f:1.f;
        float move=lerpM(.027f*sinf(a*.59f),.071f*n.b,offer);
        StreetHands::lean(j,F,Rt,sc,move*w,(.094f+.154f*offer)*w,(.015f+.01f*lift)*w);
        vec3 base=j[J_CHEST];
        vec3 wait=base+(F*(.285f+.052f*sw)+Rt*(side*(.21f+.058f*cosf(a))))*sc;
        wait.y=n.p.y+(grill?1.147f:1.228f)+.058f*lift;
        vec3 serve=base+(F*.508f+Rt*(side*.195f+n.b*.088f))*sc;
        serve.y=n.p.y+1.294f+.012f*sinf(a);
        reach(grill?0:1,lerpM(wait,serve,offer),w,Rt*side-U,-Rt*(side*.105f));
        if(grill) {
          vec3 tool=base+(F*(.381f+.066f*cosf(a)-.094f*offer)+Rt*(.211f+.137f*sw))*sc;
          tool.y=n.p.y+1.277f+.067f*lift+.079f*offer;
          reach(1,tool,w,Rt*.81f-U,-U*.109f);
        } else {
          vec3 free=base+(F*(.363f+.03f*cosf(a))-Rt*(.168f+.094f*sw))*sc;
          free.y=n.p.y+1.169f+.045f*lift;
          reach(0,free,w,-Rt-U,-U*.081f);
        }
        vec3 focus=norm(F+Rt*(.2f*sw+side*.05f)-U*(.63f-.25f*lift));
        vec3 greet=norm(F+U*.095f+Rt*(.35f*n.b));
        vec3 eyes=lerpM(focus,lk,sat(n.talk*1.6f));
        lk=norm(lerpM(lk,lerpM(eyes,greet,offer),w));
        break;
      }
      case HD_CALL:
      case HD_BOOTH: {
        // Relax the shoulder toward the ribs as the receiver comes up.
        // Follow a small turn of the head without pulling the elbow sideways.
        const float turn = clampf(dot(lk, out), -.35f, .35f);
        j[fr ? J_SHR : J_SHL] += (F * .009f - U * .015f) * (w * sc);
        // The case rests against the hair at the ear. Leave space for
        // longer cuts and headphones without changing the hand grip.
        const float ear = NeonPortrait::receiverOffset(L);
        const vec3 wrist = hd + out * ear + F * (.057f - .045f * turn) - U * .080f;
        const vec3 guide = F - U * .50f + out * (.54f - .24f * turn + 2.4f * w * (1 - w));
        reach(fr, wrist, w, guide, out * -.075f);
        break;
      }
      case HD_TEXT:
        reach(fr, ch + F * .233f - U * .067f + out * .042f, w, out * .84f - U, norm(U * .71f - F * .79f) * .108f);
        lk = lerpM(lk, norm(F * .75f - U * .7f), w);
        break;
      case HD_SMOKE: {
        float u = fmodf(t0 * .16f + id * .37f, 1.f), up = smooth(0, .12f, u) * smooth(.38f, .26f, u);
        reach(fr, lerpM(j[left ? J_HIPL : J_HIPR] + out * .16f + F * .10f - U * .02f, hd + F * .125f + out * .02f - U * .085f, up), w, out - U * .8f, F * -.07f);
        break;
      }
      case HD_EAT: {
        float u = fmodf(t0 * .30f + id * .61f, 1.f), up = smooth(0, .18f, u) * smooth(.45f, .32f, u);
        vec3 bite=lerpM(ch+F*.24f+out*.08f-U*.14f,hd+F*.135f-U*.134f,up);
        reach(fr,lerpM(bite,take(),receive),w,out*.64f-U,lerpM(F*-.05f-U*.05f,-out*.101f,receive));
        break;
      }
      case HD_CAMERA:
      case HD_PAPER:
      case HD_MAP: {
        bool cam = n.hold == HD_CAMERA;
        // Lift the camera from the chest as one object. Both hands
        // close around it before it approaches the face.
        float lift=smooth(.63f,.99f,n.phone);
        vec3 camera=lerpM(ch+F*.225f-U*.083f,hd+F*.138f-U*.047f,lift);
        camera+=F*(.096f*lift*(1-lift))+Rt*(.019f*sinf(1.37f*t0+id));
        vec3 c = cam ? camera : ch + F * .34f + U * (n.pose == PK_SIT ? .02f : .06f);
        float g = cam ? .096f : .25f;
        for (int q = 0; q < 2; q++) {
          if (!q && L.hold) continue;
          if (q && left && !cam) continue;
          float z = q ? 1.f : -1.f;
          reach(q, c + Rt * (z * g),cam?smooth(.01f,.56f,n.phone):w,Rt*z*.8f-U,
                cam?Rt*(z*-.098f):Rt*(z*-.03f)+U*.07f);
        }
        if (!cam) lk = lerpM(lk, norm(F * .8f - U * .45f), w * .9f);
        break;
      }
      case HD_HAIL:
        reach(fr, j[fr ? J_SHR : J_SHL] + U * (.46f + .03f * sinf(t0 * 5 + id)) + F * .20f + out * .06f, w, out + F * .2f, F * .07f);
        break;
      case HD_POINT:
        reach(fr, j[fr ? J_SHR : J_SHL] + yawDir(n.yaw + n.gaze) * .52f + U * .10f, w, out - U * .4f, U * -.07f);
        break;
      case HD_FOLD:
        reach(1, ch - Rt * .115f + F * .185f - U * .145f, w, Rt * .7f - U, F * -.07f);
        reach(0, ch + Rt * .085f + F * .165f - U * .205f, w, Rt * -.7f - U, F * -.07f);
        break;
      case HD_LIMP: {
        float d = .5f + .5f * sinf(n.phase);
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR})
          j[q] += (F * .10f - U * (.05f + .03f * d) + out * .03f) * w;
        reach(fr, j[left ? J_HIPL : J_HIPR] + out * .11f + F * .06f + U * .06f, w, out - F * .4f, out * -.07f);
        lk = norm(lk - U * .35f);
        break;
      }
      case HD_NOD: {
        float t = t0 * TAU * 1.5f, nod = .5f + .5f * cosf(t), sw = sinf(t * .5f) * .022f;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += Rt * (sw * w);
        lk = norm(lk - U * (.25f * nod * w));
        j[J_HEAD] += (F * .018f - U * .010f) * (nod * w);
        break;
      }
      case HD_DANCE: {  // two-step on the beat, arms by style
        float t = t0 * TAU * 1.5f * .5f, b = sinf(t), dip = fabsf(cosf(t));
        int kind = (int)(n.b + .5f);
        vec3 mv = Rt * (.085f * b * w) - U * (.06f * dip * w);
        for (int q : {J_PELVIS, J_HIPL, J_HIPR}) j[q] += mv;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += mv * 1.25f + F * (.03f * sinf(t * 2) * w);
        for (int q = 0; q < 2; q++) {
          int h = q ? J_HIPR : J_HIPL, an = h + 2;
          float z = q ? 1.f : -1.f, lift = std::max(0.f, z * -b) * .10f * w;
          vec3 d = Rt * (z * .05f * w) + F * (.10f * z * b * w) + U * lift;
          j[an] += d;
          j[q ? J_TOER : J_TOEL] += d;
          j[q ? J_SOR : J_SOL] += d;
          j[h + 1] = ik2(j[h], j[an], THIGH * sc, SHIN * sc, F + Rt * (z * .35f));
        }
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f, a = t * 2 + (q ? 0 : PI);
          vec3 sh = j[q ? J_SHR : J_SHL], h = kind == 0   ? sh + F * (.30f + .08f * sinf(a)) + U * (-.10f + .16f * cosf(a)) + Rt * (z * .08f)
                                              : kind == 1 ? sh + U * (.36f + .10f * sinf(a)) + Rt * (z * .20f) + F * .10f
                                                          : sh + Rt * (z * (.40f + .06f * b)) + U * (.10f * sinf(t + z)) + F * (.12f * b * z);
          reach(q, h, w, Rt * z - U * (kind == 1 ? -.2f : .6f), U * -.06f);
        }
        break;
      }
      default:
        break;
    }
  if (n.talk > 0 && n.hold < HD_RIBBON && n.hold != HD_PAPER && n.hold != HD_CAMERA && n.hold!=HD_CASCADE && n.hold!=HD_DRIP && n.hold!=HD_TONGS && n.hold!=HD_ORDER) {
    float t = t0 * 2.3f + id;
    for (int q = 0; q < 2; q++) {
      if ((!q && L.hold) || (q && left)) continue;
      float z = q ? 1.f : -1.f, e = n.talk * smooth(-.2f, .5f, sinf(t * (q ? 1.f : .8f) + (q ? 0 : 2)));
      // Free the phone hand gradually so it never jumps between gestures.
      if (q == fr) e *= 1 - smooth(0, .48f, w);
      int a = q ? J_SHR : J_SHL;
      reach(q, j[a] + F * (.30f + .05f * sinf(t * 2.1f)) + U * (-.20f + .10f * sinf(t * 1.7f + q)) - Rt * (z * .04f), e * .9f, Rt * z * .6f - U, U * .07f);
    }
    lk = norm(lk + U * (.09f * n.talk * sinf(t * 2.7f)));
  }
  if (n.clap > 0 && n.cheer < .6f && !left && !L.hold) {
    float e = smooth(0, .3f, n.clap) * (1 - smooth(0, .6f, n.cheer)), g = .03f + .08f * fabsf(sinf(t0 * 13 + id * 2));
    vec3 c = ch + F * .32f + U * .02f;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, c + Rt * (z * g), e, Rt * (z * .8f) - U, Rt * (z * -.07f));
    }
  }
  if (n.cheer > 0 && n.react < .5f && w < .5f) {
    float e = smooth(0, .60f, n.cheer), t = t0 * 9 + id * 1.9f;
    e *= (1 - smooth(.08f, .5f, n.react)) * (1 - smooth(0, .5f, w));
    int kind = id % 3;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      if ((kind == 1 && !q) || (q && left) || (!q && L.hold)) continue;
      vec3 h = kind == 2 ? hd + U * .10f + Rt * (z * .13f) - F * .02f
                         : j[q ? J_SHR : J_SHL] + U * (.40f + .11f * sinf(t + q * kind * 2.f)) + Rt * (z * .13f) + F * .12f;
      reach(q, h, e, Rt * z + F * .3f - U * (kind == 2 ? -.3f : .4f), F * .06f, true);
    }
  }  // both arms up, one fist pumping, or hands on the head in disbelief
  if (n.kit & KT_PRAM)
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, n.p + F * .46f + U * 1.0f + Rt * (z * .17f), 1, Rt * z * .6f - U, U * -.075f);
    }
  else if (n.kit & KT_UMBRELLA)
    reach(fr, ch + F * .20f + out * .13f - U * .06f, 1, out * .6f - U, out * -.08f);
  if ((n.kit & KT_DOG) && !(n.kit & KT_UMBRELLA && left)) {
    vec3 d = norm(n.pet - n.p);
    reach(0, j[J_HIPL] - Rt * .12f + d * .16f + U * .05f, 1, -F - U * .4f - Rt * .4f, Rt * .07f);
  }
  // The right hand supports the load. The left stays free to gesture,
  // work a ladle, or inspect a receiver without detaching the luggage.
  if (L.streetRole && StreetCast::occupied(L) && StreetCast::carrying(n)) {
    const auto gear=StreetCast::gear(L.streetRole);
    float wave=sinf(n.phase)*sat(n.speed);
    if(gear==StreetCast::Pennant) {
      reach(1,ch+(F*.25f+Rt*.29f+U*(.036f+wave*.020f))*sc,1,Rt-U, -Rt*.095f);
    } else if(gear==StreetCast::Tray) {
      reach(1,ch+(F*.315f+Rt*.082f-U*(.185f+.012f*wave))*sc,1,Rt-U,U*.090f);
      if(n.hold==HD_STIR) {
        float a=t0*3.f+n.id;
        reach(0,ch+(F*(.295f+.035f*cosf(a))-Rt*(.055f-.045f*sinf(a))+U*.087f)*sc,w,-Rt-U,-U*.086f);
        lk=norm(lk-U*(.65f*w));
      }
    } else {
      float show=gear==StreetCast::Lantern?.6f+.35f*sinf(.68f*t0+n.id):0.f;
      reach(1,j[J_SHR]+(Rt*(.12f+.03f*L.bulk)-U*(.495f-.28f*show)+F*(.084f+.04f*wave+.285f*show))*sc,1,Rt-F-U*.25f,-Rt*.101f);
      if(n.hold==HD_CHECK) {
        reach(0,ch+(F*.255f-Rt*.154f+U*(.046f+.033f*sinf(1.7f*t0+n.id)))*sc,w,-Rt-U,Rt*.088f);
        lk=norm(lk+(F*.3f-Rt*.30f-U*.45f)*w);
      }
    }
  }
  j[J_LOOK] = j[J_HEAD] + norm(lk) * (.2f * sc);
  return k;
}

static void dog(MB &b, const NpcS &n, bool fine) {
  const int id = n.id;
  const float s = petSize(id), ph = n.petPh;
  const vec3 c = petCoat(id), dk = c * .7f;
  const bool small = s < .7f;
  b.X = mAt(n.pet, n.petYaw) * mQuat({0, 0, 0, 1});
  for (int k = 0; k < 12; k++) b.X.m[k] *= s;
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .9f}; };
  const int seg = fine ? 9 : 5;
  float bob = .008f * sinf(ph * 2), nod = .02f * sinf(ph);
  Ring body[] = {G(-.33f, .46f + bob, .03f, .04f, dk),  G(-.29f, .455f + bob, .085f, .075f, c), G(-.10f, .45f + bob, .09f, .085f, c),
                 G(.12f, .445f - bob, .115f, .095f, c), G(.26f, .475f - bob, .095f, .080f, c),  G(.36f, .56f - bob + nod * .4f, .070f, .055f, c)};
  b.loft(body, 6, seg);
  float hy = .64f - bob + nod;
  Ring head[] = {G(.34f, hy, .05f, .05f, c), G(.40f, hy + .01f, .072f, .064f, c), G(.47f, hy, .062f, .055f, c),
                 G(.51f, hy - .025f, .036f, .036f, small ? c : dk), G(.60f, hy - .035f, .028f, .028f, dk)};
  b.loft(head, 5, seg);
  if (fine) {
    b.st = S(0x141210, M_PLAIN, .3f);
    b.ball({.61f, hy - .02f, 0}, {.014f, .012f, .014f}, 6, 4);
    for (float z : {-.036f, .036f}) b.ball({.485f, hy + .03f, z}, {.009f, .009f, .007f}, 5, 4);
  }
  for (float z : {-1.f, 1.f}) {
    b.st = S(dk, M_CLOTH, .9f);
    vec3 r{.39f, hy + .06f, z * .045f};
    if (id & 1)
      b.quad(r, r + vec3{.05f, 0, z * .012f}, r + vec3{.035f, -.10f, z * .035f}, r + vec3{-.01f, -.08f, z * .03f});
    else
      b.cyl(r - vec3{0, .02f, 0}, r + vec3{-.012f, .075f, z * .012f}, .024f, .003f, 4, false);
  }
  for (int q = 0; q < 4; q++) {
    bool front = q < 2;
    float z = q & 1 ? .055f : -.055f, a = ph + (q == 0 || q == 3 ? 0 : PI), x = front ? .23f : -.24f, sw = sinf(a) * .11f, up = std::max(0.f, cosf(a)) * .05f;
    b.st = S(c * .92f, M_CLOTH, .9f);
    vec3 h{x, .42f, z}, f{x + sw, .02f + up, z}, k{x + sw * .5f + (front ? .015f : -.045f), .22f + up * .5f, z};
    b.cyl(h, k, .042f, .026f, fine ? 6 : 4, false);
    b.cyl(k, f, .026f, .018f, fine ? 6 : 4, false);
    if (fine) b.box(f + vec3{.012f, -.005f, 0}, {.028f, .014f, .019f});
  }
  b.st = S(c, M_CLOTH, .9f);
  float wag = sinf(ph * .9f + n.phase * 3) * .06f;
  b.cyl({-.32f, .49f, 0}, {-.46f, .60f, wag}, .022f, .010f, 5, false);
  b.st = S(0xa02a20, M_CLOTH, .6f);
  b.cyl({.315f, .53f, 0}, {.345f, .57f, 0}, .078f, .072f, 8, false);
  b.X = mat4();
}
static void leash(MB &b, vec3 a, vec3 c) {
  b.st = S(0x7a2420, M_CLOTH, .7f);
  vec3 p = a;
  const float L = len(c - a), sag = std::max(0.f, 1.35f - L) * .3f + .03f;
  for (int i = 1; i <= 5; i++) {
    float t = i / 5.f;
    vec3 q = lerpM(a, c, t) - vec3{0, sag * 4 * t * (1 - t), 0};
    b.cyl(p, q, .006f, .006f, 3, false);
    p = q;
  }
}

// A rain canopy is often the largest visible part of a nearby crowd
// member. Share the scallop, silhouette and panel colours at every distance.
// This runs on the cast workers too, so no renderer or simulation state here.
static void rainCanopy(MB &b,const NpcS &n,const Look &l,vec3 hand,vec3 head,vec3 fwd,bool fine){
  const vec3 ax=norm(vec3{0,1,0}+fwd*.115f),h=hand-ax*.096f;
  vec3 apex=h+ax*.922f;
  apex+=ax*std::max(0.f,head.y+.303f-apex.y);
  const vec3 right=norm(cross(ax,fwd)),fw=cross(ax,right);
  const unsigned pattern=(unsigned(n.id)*5u+unsigned(l.style))%9u;
  constexpr unsigned ripstop[]={0x192138,0x243147,0x1f3842,0x882c38,0x1e504c,0xc28323,0x3a5387,0x37313f,0x4c263f};
  constexpr unsigned selvedge[]={0x5fdce5,0xaecaf0,0x55d6a4,0xffac66,0xeccd8a,0xffdd94,0x71ddff,0xd4c4fc,0xef82b4};
  auto metal=S(0x838991,M_METAL,.27f,0,.79f),black=S(0x141920,M_RUBBER,.47f),paint=S(selvedge[pattern],M_METAL,.35f,.036f,.48f);
  b.st=metal;b.cyl(h,apex+ax*.028f,.007f,.005f,6,false);
  b.st=black;b.cyl(h,h+ax*.136f,.012f,.014f,7);
  if(fine){
    b.cyl(apex-ax*.24f,apex-ax*.197f,.017f,.012f,8);
    b.st=paint;b.cyl(h+ax*.12f,h+ax*.134f,.0145f,.0145f,7);
    b.cyl(apex-ax*.015f,apex+ax*.046f,.024f,.012f,8);
  }
  const int panels=8,cols=fine?4:1,rows=fine?6:2;
  for(int k=0;k<panels;k++){
    const vec3 a=right*cosf(TAU*k/panels)+fw*sinf(TAU*k/panels);
    const vec3 c=right*cosf(TAU*(k+1)/panels)+fw*sinf(TAU*(k+1)/panels);
    auto at=[&](float u,float v){
      float sag=4*u*(1-u);
      return apex+lerpM(a,c,u)*(.568f*v*(1+.024f*sag))-ax*(.026f*v+.17f*v*v+.013f*v*sag);
    };
    // Each fabric quadrant has a slight tension crease riding over the rib.
    vec3 col=rgb(ripstop[pattern])*(k%2?.83f:1.f);
    if(pattern%4==0 && (k==1||k==5))col=lerpM(col,paint.col,.28f);
    b.st=S(col,M_GARB,.42f,0,.219f);
    auto start=uint32_t(b.out->v.size());
    for(int y=0;y<=rows;y++)for(int x=0;x<=cols;x++){
      float u=float(x)/cols,v=float(y)/rows;
      vec3 d=norm(lerpM(a,c,u));
      vec3 nn=norm(ax+d*(.05f+.61f*v)+(c-a)*((.5f-u)*.25f*v));
      b.vert(at(u,v),nn,{.43f*u,.58f*v});
    }
    b.grid(start,rows,cols);
    if(!fine)continue;
    b.st=black;b.cyl(apex-ax*.212f,at(0,.58f)-ax*.009f,.004f,.003f,4,false);
    for(int k0=0;k0<rows;k0++){
      b.st=metal;
      b.cyl(at(0,k0/float(rows))-ax*.005f,at(0,(k0+1)/float(rows))-ax*.005f,.0032f,.0028f,4,false);
    }
    b.st=paint;
    for(int x=0;x<cols;x++){
      float u=float(x)/cols,w=(x+1.f)/cols;
      b.quad(at(u,1)+ax*.001f,at(w,1)+ax*.001f,at(w,.984f)+ax*.001f,at(u,.984f)+ax*.001f);
    }
    b.cyl(at(0,.979f),at(0,1.016f),.006f,.0046f,6);
  }
}

// What n has in his hands. k is his skeleton after personSkel.
static void carry(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) {
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x}, *j = k.j;
  const bool left = n.kit & KT_LEFT;
  const int ha = left ? J_HAL : J_HAR;
  const float S0 = left ? -1.f : 1.f;
  const bool up = n.pose == PK_NONE || n.pose == PK_SIT;
  if(L.streetRole) StreetCast::props(b,n,L,k,s,fine);
  // Show the receiver while it is still low, before the hand crosses the chest.
  const bool phone = n.hold == HD_CALL || n.hold == HD_TEXT;
  if (up && n.phone > (phone ? .10f : .50f)) switch (n.hold) {
      case HD_BOOTH: {
        vec3 h = j[ha], fc = Rt * -S0, d = norm(U * .95f - F * .30f);
        mat4 X = b.X;
        b.X = mTrans(h + d * .05f + fc * .035f) * mQuat(qbasis(d, fc));
        b.st = S(0x101112, M_RUBBER, .5f);
        b.cyl({-.10f, 0, 0}, {.10f, 0, 0}, .014f, .014f, 6);
        for (float x : {-.10f, .10f}) b.cyl({x, 0, 0}, {x, .028f, 0}, .030f, .030f, 8);
        b.X = X;
        vec3 a = h - d * .05f, c = n.p + F * .52f + U * 1.30f;
        b.st = S(0x9aa0a4, M_METAL, .35f, 0, .8f);
        vec3 p = a;
        for (int i = 1; i <= 5; i++) {
          float t = i / 5.f;
          vec3 q = lerpM(a, c, t) - U * (.30f * 4 * t * (1 - t) * .5f);
          b.cyl(p, q, .007f, .007f, 4, false);
          p = q;
        }
        break;
      }
      case HD_CALL:
      case HD_TEXT: {
        // Rest the phone on the palm throughout the lift. The wrist joint
        // alone does not tell us where the fingers or the earpiece are.
        const vec3 wrist = j[ha], palm = norm(j[left ? J_PML : J_PMR] - wrist);
        const vec3 along = norm(projPlane(wrist - j[left ? J_ELL : J_ELR], palm));
        const vec3 thumb = cross(along, palm) * (left ? -1.f : 1.f);
        const bool reading = n.hold == HD_TEXT;
        const vec3 top = reading ? along * .19f + thumb : along * .77f - thumb * .64f;
        const vec3 centre = reading ? wrist + along * (L.fem ? .056f : .064f) + palm * (L.fem ? .026f : .029f) + thumb * .020f
                                    : wrist + along * (L.fem ? .067f : .072f) + palm * (L.fem ? .028f : .031f) - thumb * (L.fem ? .024f : .018f);
        const mat4 save = b.X;
        b.X = mTrans(centre) * mQuat(qbasis(top, palm));
        b.st = S(0x263344, M_PLAIN, .37f);
        if (!fine)
          b.box({0, 0, 0}, {.051f, .010f, .022f});
        else {
          // Smoked glass over a narrow old-stock handset, side rails and a
          // rear pickup lens. Keep the legacy 106 mm grip and ear contact.
          b.st=S(0x82919b,M_METAL,.29f,0,.69f);
          b.roundBox({0,0,0},{.053f,.0072f,.022f},.0044f);
          b.st=S(0x101822,M_METAL,.12f,0,.53f);
          b.roundBox({0,.0063f,0},{.0515f,.0021f,.0215f},.002f);
          b.st=S(0x144553,M_GLOW,.16f,reading?.28f:.037f);
          b.box({-.0005f,.00855f,0},{.044f,.0002f,.019f});
          if(reading){
            for(int i=0;i<5;i++){
              float z=i%2?.004f:-.004f;
              b.st=S(i%2?0x4ce4d4:0xee8580,M_GLOW,.29f,.22f);
              b.box({.028f-i*.013f,.00886f,z},{.0038f,.00012f,.012f-(i%3)*.002f});
            }
          }
          b.st=S(0x0d1524,M_PLAIN,.35f);
          b.roundBox({0,-.006f,0},{.051f,.002f,.021f},.0018f);
          b.st=S(0x364854,M_METAL,.21f,0,.84f);
          for(float z:{-.010f,.002f})b.cyl({.039f,-.008f,z},{.039f,-.0103f,z},.0057f,.0053f,9);
          b.st=S(0x08262c,M_METAL,.09f,0,.74f);
          for(float z:{-.010f,.002f})b.cyl({.039f,-.0103f,z},{.039f,-.0106f,z},.0041f,.0041f,9);
        }
        b.X = save;
        break;
      }
      case HD_SMOKE: {
        vec3 c = j[ha] + F * .07f + U * .02f;
        b.st = S(0xf0ece2, M_PLAIN, .7f);
        b.cyl(c, c + F * .05f, .0042f, .0042f, 4);
        b.st = S(0xff6a20, M_GLOW, .5f, 1.2f);
        b.cyl(c + F * .05f, c + F * .056f, .0045f, .004f, 4);
        break;
      }
      case HD_RIBBON:case HD_MITTS:case HD_CHART:case HD_FAN:
        WalkActs::props(b,n,L,k,s,fine);
        break;
      case HD_CASCADE: {
        StreetShow show(s.t,n,L);
        for(int i=0;i<3;i++){
          vec3 pos=show.ball(i);
          b.st=S(i==0?0xff5478:i==1?0x55ffe9:0xffb032,M_GLOW,.31f,.95f);
          b.ball(pos,{.056f,.056f,.056f},fine?12:7,fine?8:4);
          if(fine){
            float angle=(show.t+i*2.7f)*(i==1?-8.8f:9.55f);
            vec3 axis=norm(U*cosf(angle)+Rt*sinf(angle)+F*.29f);
            b.st=S(0xffedc6,M_GLOW,.31f,.89f);
            b.cyl(pos-axis*.005f,pos+axis*.005f,.059f,.059f,12,false);
            b.st=S(0x282534,M_METAL,.25f,0,.68f);
            b.cyl(pos+axis*.054f,pos+axis*.058f,.016f,.013f,8);
          }
        }
        break;
      }
      case HD_TONGS:
      case HD_DRIP:
      case HD_SIP: {
        bool grill=n.hold==HD_TONGS,drink=n.hold==HD_SIP;
        int q=drink?(left?0:1):grill?0:1;
        vec3 p=StreetHands::grip(j,q,L,.053f)-U*.052f;
        vec3 straw=U*.096f-F*.022f;
        if(drink){
          float sip=StreetHands::sip(s.t,n.id);
          vec3 mouth=j[J_HEAD]+norm(j[J_LOOK]-j[J_HEAD])*(.093f*L.scale)-U*(.061f*L.scale);
          vec3 delta=mouth-(p+U*.117f);
          // Flexible straw follows the lower lip without stretching when
          // an interrupted sip lowers the cup.
          straw=lerpM(straw,delta*(std::min(1.f,.132f/std::max(.001f,len(delta)))),sip*smooth(.8f,1,n.phone));
        }
        if(fine)Kit::counterCup(b,p,grill?0xbb462b:0x228d87,.117f,straw);
        else {
          b.st=S(0x9be5da,M_PLAIN,.52f);
          b.cyl(p,p+U*.12f,.034f,.046f,6);
        }
        if(grill){
          vec3 c=StreetHands::grip(j,1,L,.026f);
          float squeeze=.5f+.5f*sinf(s.t*5.08f+n.id*2);
          // Keep the jaws of the tongs above the grate through the sweep.
          float lift=.5f-.5f*cosf(s.t*5.08f+n.id*2);
          float goal=n.p.y+1.233f+.033f*lift+.087f*StreetHands::offer(n.a);
          float drop=clampf(c.y-goal,-.056f,.172f);
          float length=sqrtf(.254f*.254f-drop*drop);
          for(float z:{-1.f,1.f}){
            vec3 tip=c+F*length-U*drop+Rt*((.018f+.013f*squeeze)*z);
            b.st=S(0xc0c4c8,M_METAL,.3f,0,.9f);
            b.cyl(c-F*.068f,tip,.008f,.006f,6,false);
            b.st=S(0x1f1b1a,M_RUBBER,.53f);
            b.cyl(tip,tip+F*.039f-U*.013f,.012f,.011f,7);
          }
        }
        break;
      }
      case HD_EAT: {
        vec3 c = j[ha] + F * .05f + U * .045f;
        b.st = S(0xc8904c, M_PLAIN, .8f);
        for (float z : {-.018f, .018f}) b.cyl(c - Rt * .065f + F * z, c + Rt * .065f + F * z, .020f, .020f, 6);
        b.st = S(0x9a3a20, M_PLAIN, .4f);
        b.cyl(c - Rt * .080f + U * .014f, c + Rt * .080f + U * .014f, .015f, .015f, 6);
        b.st = S(0xe0b020, M_PLAIN, .4f);
        b.cyl(c - Rt * .060f + U * .029f, c + Rt * .060f + U * .029f, .004f, .004f, 4);
        break;
      }
      case HD_CAMERA: {
        vec3 c=(StreetHands::grip(j,0,L,.034f)+StreetHands::grip(j,1,L,.034f))*.5f;
        float pitch=lerpM(-.32f,.043f,smooth(.62f,.98f,n.phone))+.026f*sinf(s.t*1.6f+n.id);
        mat4 X = b.X;
        b.X = mTrans(c) * mQuat(qbasis(norm(F+U*pitch),U));
        b.st = S(0x202226, M_PLAIN, .4f);
        if(fine)b.roundBox({0,0,0},{.030f,.040f,.065f},.008f);
        else b.box({0,0,0},{.030f,.040f,.065f});
        b.st = S(0xb8bcc0, M_METAL, .3f, 0, .7f);
        b.cyl({.03f, 0, 0}, {.065f, 0, 0}, .028f, .026f, 8);
        if(fine){
          b.st=S(0x0f1015,M_RUBBER,.48f);
          b.cyl({.038f,0,0},{.056f,0,0},.030f,.029f,16);
          b.cyl({.064f,0,0},{.073f,0,0},.027f,.027f,16);
          b.st=S(0x18394a,M_METAL,.095f,0,.91f);
          b.ball({.072f,0,0},{.004f,.022f,.022f},16,7);
          b.st=S(0x727c80,M_METAL,.31f,0,.61f);
          b.cyl({.008f,.038f,-.039f},{.008f,.049f,-.039f},.013f,.013f,10);
          b.roundBox({.003f,.044f,0},{.022f,.009f,.021f},.005f);
        }
        float u = fmodf(s.t * .29f + n.id * .43f, 1.f);
        if (u < .02f && n.phone>.89f) {
          b.st = S(0xffffff, M_GLOW, .5f, 9);
          b.box({.034f, .032f, .04f}, {.006f, .02f, .03f});
        }
        b.X = X;
        break;
      }
      case HD_PAPER:
      case HD_MAP: {
        bool map = n.hold == HD_MAP;
        vec3 a = j[J_HAL], c = j[J_HAR];
        if (len(c - a) < .3f) {
          a = lerpM(a, c, .5f) - Rt * .24f;
          c = a + Rt * .48f;
        }
        vec3 m = (a + c) * .5f + F * .07f, u = norm(U * .9f + F * .40f) * (map ? .20f : .29f), lo = u * -.62f;
        a += u * .1f;
        c += u * .1f;
        m += u * .1f;
        for (int q = 0; q < 2; q++) {
          vec3 e = q ? c + Rt * .07f : a - Rt * .07f;
          b.st = S(map ? 0xd8dcb0 : 0xd6d0c0, M_PLAIN, .9f);
          if (q)
            b.quad(m + lo, e + lo, e + u, m + u);
          else
            b.quad(e + lo, m + lo, m + u, e + u);
          if (fine) {
            vec3 nn = norm(cross(q ? e - m : m - e, u));
            b.st = S(map ? 0x5a9a6a : 0x5a5850, M_PLAIN, .9f);
            for (float sd : {-1.f, 1.f})
              for (int i = 0; i < 6; i++) {
                float v0 = -.52f + i * .235f, x0 = .10f + .12f * ((i * 7 + n.id) % 3);
                vec3 o = nn * (.004f * sd), g0 = lerpM(m, e, x0) + u * v0 + o, g1 = lerpM(m, e, .92f) + u * v0 + o, h = u * (i == 5 ? .16f : .06f);
                if ((dot(nn, F) * sd > 0) == (q == 1))
                  b.quad(g0, g1, g1 + h, g0 + h);
                else
                  b.quad(g1, g0, g0 + h, g1 + h);
              }
          }
        }
        break;
      }
      default:
        break;
    }
  if(n.kit & KT_UMBRELLA && up && len2(j[J_HEAD]-gLens)>2.89f)
    rainCanopy(b,n,L,j[ha],j[J_HEAD],F,fine);
  if (n.kit & KT_PRAM && up) {
    static const unsigned col[] = {0x24407a, 0x6a1a20, 0x2f4a3a, 0x26262c};
    mat4 X = b.X;
    b.X = mAt(n.p, n.yaw);
    vec3 c = rgb(col[(unsigned)n.id % 4]);
    b.st = S(c, M_CLOTH, .8f);
    b.roundBox({.88f, .56f, 0}, {.34f, .13f, .20f}, .05f);
    Ring hood[] = {{{.60f, .72f, 0}, {.04f, .26f, 0}, {0, 0, .21f}, c, M_CLOTH, .8f},
                   {{.74f, .74f, 0}, {.10f, .24f, 0}, {0, 0, .21f}, c * .9f, M_CLOTH, .8f},
                   {{.86f, .70f, 0}, {.12f, .14f, 0}, {0, 0, .21f}, c * .8f, M_CLOTH, .8f}};
    b.loft(hood, 3, 8);
    b.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f);
    for (float z : {-.17f, .17f}) {
      b.cyl({.46f, 1.0f, z}, {.70f, .50f, z}, .010f, .010f, 5, false);
      b.cyl({.70f, .46f, z}, {1.12f, .13f, z}, .009f, .009f, 5, false);
      b.cyl({1.04f, .46f, z}, {.62f, .13f, z}, .009f, .009f, 5, false);
    }
    b.cyl({.46f, 1.0f, -.20f}, {.46f, 1.0f, .20f}, .013f, .013f, 6);
    b.st = S(0x18181a, M_RUBBER, .8f);
    for (float x : {.62f, 1.12f})
      for (float z : {-.19f, .19f}) b.cyl({x, .12f, z - .015f}, {x, .12f, z + .015f}, .12f, .12f, fine ? 14 : 9);
    b.X = X;
  }
  if (n.kit & KT_DOG && n.pose != PK_RAGDOLL && n.pose != PK_FALLEN) {
    dog(b, n, fine);
    if (fine) {
      float z = petSize(n.id);
      leash(b, j[J_HAL], n.pet + yawDir(n.petYaw) * (.33f * z) + vec3{0, .60f * z, 0});
    }
  }
  (void)L;
}

static void pigeon(MB &b, const BirdS &q, int i, bool fine) {
  bool pale = i % 5 == 0;
  vec3 c = pale         ? rgb(0xd8d2c8)
           : i % 3 == 0 ? rgb(0x8a8f98)
                        : rgb(0x6d747e),
       dk = pale ? rgb(0x9a7a66) : rgb(0x363c46), nk = pale ? rgb(0xb8a494) : rgb(0x3d6a5e);
  float fl = q.fly, pk = q.peck * (1 - fl), walk = sinf(q.flap) * .012f * (1 - fl);
  b.X = mAt(q.p + vec3{0, .095f, 0}, q.yaw) * mQuat(qaxis({0, 0, 1}, lerpM(.30f - pk * .98f, .05f, fl)));
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .8f}; };
  Ring body[] = {G(-.200f, .004f, .004f, .030f + .035f * fl, dk),
                 G(-.125f, .006f, .013f, .032f, dk),
                 G(-.080f, .006f, .038f, .042f, c),
                 G(-.01f, .004f, .058f, .058f, c),
                 G(.045f, .014f, .054f, .050f, c),
                 G(.075f, .026f, .036f, .036f, c)};
  b.loft(body, 6, fine ? 9 : 5);
  vec3 hd = vec3{.092f + walk + pk * .030f, .096f - pk * .040f, 0};
  Ring neck[] = {{{.040f, .024f, 0}, {.024f, .036f, 0}, {0, 0, .044f}, c, M_CLOTH, .6f},
                 {{.070f + pk * .008f, .054f - pk * .008f, 0}, {.027f, .010f, 0}, {0, 0, .034f}, nk, M_CLOTH, .45f},
                 {hd - vec3{.007f, .016f, 0}, {.020f, .004f, 0}, {0, 0, .021f}, nk * 1.1f, M_CLOTH, .45f}};
  b.loft(neck, 3, fine ? 9 : 5);
  b.st = S(dk * 1.15f, M_CLOTH, .7f);
  b.ball(hd, {.026f, .022f, .020f}, fine ? 9 : 5, fine ? 6 : 4);
  if (fine) {
    b.st = S(0x2a2624, M_PLAIN, .5f);
    b.cyl(hd + vec3{.018f, -.003f, 0}, hd + vec3{.043f, -.011f, 0}, .007f, .002f, 5);
    b.st = S(0xe8842a, M_PLAIN, .3f);
    for (float s : {-.017f, .017f}) b.ball(hd + vec3{.008f, .004f, s}, {.004f, .004f, .003f}, 5, 4);
  }
  if (fl > .06f) {
    float a = sinf(q.flap) * .95f * fl + .15f, a2 = a + sinf(q.flap - .9f) * .5f * fl;
    for (float s : {-1.f, 1.f}) {
      auto P = [&](float x, float l1, float l2) { return vec3{x, .036f + sinf(a) * l1 + sinf(a2) * l2, s * (.03f + cosf(a) * l1 + cosf(a2) * l2)}; };
      for (int k = 0; k < 2; k++) {
        vec3 v[2][4] = {{P(-.07f, 0, 0), P(.055f, 0, 0), P(.065f, .13f * fl, 0), P(-.075f, .13f * fl, 0)},
                        {P(-.075f, .13f * fl, 0), P(.065f, .13f * fl, 0), P(.005f, .13f * fl, .17f * fl), P(-.055f, .13f * fl, .13f * fl)}};
        b.st = S(k ? dk : c * .92f, M_CLOTH);
        b.quad(v[k][0], v[k][1], v[k][2], v[k][3]);
      }
    }
  } else
    for (float s : {-1.f, 1.f}) {
      Ring wing[] = {{{.035f, .016f, s * .043f}, {0, .026f, 0}, {0, 0, .010f}, c * .95f},
                     {{-.03f, .018f, s * .047f}, {0, .032f, 0}, {0, 0, .012f}, c * .9f},
                     {{-.075f, .014f, s * .040f}, {0, .024f, 0}, {0, 0, .010f}, dk},
                     {{-.165f, .010f, s * .014f}, {0, .007f, 0}, {0, 0, .005f}, dk}};
      b.loft(wing, 4, fine ? 6 : 4);
    }
  b.X = mAt(q.p, q.yaw);
  b.st = S(0xc4604a, M_PLAIN, .6f);
  if (fl < .5f && fine)
    for (float s : {-1.f, 1.f}) {
      float st = s * sinf(q.flap * .5f) * .028f;
      b.cyl({.005f, .075f, s * .020f}, {.012f + st, .006f, s * .022f}, .0045f, .0035f, 5, false);
      b.box({.026f + st, .004f, s * .022f}, {.018f, .003f, .009f});
    }
  b.X = mat4();
}

static void lawHit(int i, vec3 at, vec3 dv, float dmg);  // an officer or gangster is struck: see the police module
// Everybody in the city, and the birds: the main thread says who stands where, helpers bend the bodies. Each person near enough to matter is a part of his own, small ones share
// one. A part is drawn, packed into gHerd in the form the GPU reads and compared with the same people a picture ago; when the last one is done their triangles are put behind each
// other, in the order in which they were given out. The camera and every shadow map then only draw the parts they can see. All GL and all effects stay on the main thread.
struct Cast {
  struct Item {
    void (*draw)(MB &, const Item &);
    uint32_t who;  // the same for the same thing in the next picture
    vec3 at;
    int lod;
    Skel sk;
    Look own;
    const Look *look;
    Mood mood;
    Outfit kit;
    NpcS n;
    const Snap *s;  // null: his hands are empty
    bool fine;
    uint32_t first, count, wasN;
    const GVtx *was;
  };
  struct Part {
    Mesh mesh;
    Cooked out;
    MeshUpload up{};
    std::vector<Item> item;
    int n = 0, load = 0;
    uint32_t base = 0, at[FM_N] = {};  // where its vertices begin in gHerd; how much farther back the triangles of a family lie there than here
    bool outside = false;              // there was no room left in gHerd: they are still in out
  };
  struct Was {
    uint32_t who, n;
    vec3 at;
    const GVtx *v;
  };
  static const int PARTS = 256;
  Part part[PARTS], rest;  // rest: what the main thread has drawn itself
  Renderer::Trail trail;   // and how that has moved
  std::vector<Was> was;
  Mesh *world = nullptr;
  int n = 0, cur = -1, left = 0;
  size_t restN = 0, restAt = 0;  // where the rest was a picture ago
  unsigned drawn = 0;            // the number of that picture
  bool on = false, tracks = true;
  std::atomic<size_t> fill{0};  // vertices given away in gHerd
  std::atomic<int> open{0};  // parts that are not packed yet, and one for the main thread while it still gives some out

  void begin(Mesh *m);
  // Room for one more thing that takes about so many microseconds. Fill it in, then call done().
  Item *add(uint32_t who, vec3 at, int load) {
    if (cur < 0) {
      if (n == PARTS) return nullptr;
      cur = n++;
    }
    Part &p = part[cur];
    if (p.n == (int)p.item.size()) p.item.emplace_back();
    Item &o = p.item[p.n++];
    p.load += load;
    o.who = who, o.at = at, o.s = nullptr, o.was = nullptr, o.wasN = 0;
    float best = 4;
    for (const Was &w : was)
      if (w.who == who)
        if (const float d = len2(w.at - at); d < best) best = d, o.was = w.v, o.wasN = w.n;
    return &o;
  }
  void done() {
    if (cur >= 0 && part[cur].load >= 60) post();
  }
  void post() {
    if (cur < 0) return;
    open.fetch_add(1);
    gTeam.send(bent, this, cur, left);
    cur = -1;
  }
  // A person with whatever he carries: n and s, or null. keeps: L stays where it is until the picture is done.
  void person(const Skel &sk, const Look &L, bool keeps, uint32_t who, int lod, const Mood &mood, const NpcS *load = nullptr, const Snap *s = nullptr, bool fine = false) {
    Outfit kit = outfitFor(sk, L, lod);
    const bool split = kit.lod < 2 && kit.detail == 2;  // the finest take longest: five can work on one
    if (kit.face == &gShelf.scratch.b || n + 6 > PARTS) {  // a face that is only good until the next one asks for one
      MB b(world);
      drawPerson(b, sk, L, lod, mood, &kit);
      if (load) carry(b, *load, L, sk, *s, fine);
      return;
    }
    if (kit.face && kit.face->cached) {  // the stiff part of the head is a mesh of its own, placed as drawPerson would
      const vec3 rise = norm(sk.j[J_NECK] - sk.j[J_CHEST]) * HEAD_UP, hd = sk.j[J_HEAD] + rise, fw = norm(sk.j[J_LOOK] + rise - hd), hu = norm(projPlane(norm(hd - sk.j[J_NECK]), fw));
      placeHead(*kit.face, frame(fw, hu, cross(fw, hu), hd, NeonPortrait::headSize(L)));
    }
    if (kit.lod < 2) post();
    for (kit.only = split; kit.only < 6; kit.only += split ? 1 : 6) {
      Item *o = add((who ^ (uint32_t)kit.lod << 28) + (uint32_t)kit.only * 0x9e3779b9u, sk.j[J_PELVIS], (kit.lod ? kit.lod == 1 ? 100 : 12 : 400) + (load ? 8 : 0));
      if (!keeps) o->own = L;
      o->look = keeps ? &L : nullptr;
      o->sk = sk, o->lod = kit.lod, o->mood = mood, o->kit = kit, o->fine = fine;
      if (load && kit.only < 2) o->n = *load, o->s = s;
      o->draw = [](MB &b, const Item &q) {
        mat4 head;
        const Look &l = q.look ? *q.look : q.own;
        drawPerson(b, q.sk, l, q.lod, q.mood, &q.kit, &head);
        if (q.s) carry(b, q.n, l, q.sk, *q.s, q.fine);
      };
      done();
    }
  }
  void bend(Part &p) {
    p.mesh.clear();
    MB b(&p.mesh);
    for (int q = 0; q < p.n; q++) {
      Item &o = p.item[q];
      o.first = (uint32_t)p.mesh.v.size();
      b.st = {};
      b.X = mat4();
      o.draw(b, o);
      o.count = (uint32_t)p.mesh.v.size() - o.first;
    }
    const GVtx *v = pack(p, p.mesh);
    if (p.n > 1) pieces(p.out, p.up, v);
    if (tracks && !p.outside)
      for (int q = 0; q < p.n; q++) {
        const Item &o = p.item[q];
        stride(v + o.first, o.count, o.was, o.wasN, &gHerd.go[((size_t)p.base + o.first) * 4]);
      }
  }
  const GVtx *pack(Part &p, const Mesh &m) {
    const size_t nv = m.v.size(), at = fill.fetch_add(nv);
    p.outside = at + nv > gHerd.v.size();
    p.base = (uint32_t)at;
    GVtx *to = p.outside ? nullptr : gHerd.v.data() + at;
    p.up = brew(m, p.out, 0, to);
    return to ? to : p.out.v.data();
  }
  // How far each corner of a thing has come. The same person at the same distance has the same corners in the same order; where something in the middle has come or gone, both
  // ends still match.
  static void stride(const GVtx *a, size_t na, const GVtx *b, size_t nb, int16_t *go) {
    if (!b || !nb) {
      if (na) memset(go, 0, na * 8);
      return;
    }
    auto put = [](const GVtx &x, const GVtx &y, int16_t *o) {
      const vec3 d = x.p - y.p;
      o[0] = (int16_t)(clampf(d.x, -GO_MOST, GO_MOST) * GO_UNIT), o[1] = (int16_t)(clampf(d.y, -GO_MOST, GO_MOST) * GO_UNIT), o[2] = (int16_t)(clampf(d.z, -GO_MOST, GO_MOST) * GO_UNIT), o[3] = 0;
    };
    if (na == nb) {
      for (size_t i = 0; i < na; i++) put(a[i], b[i], go + i * 4);
      return;
    }
    auto fits = [](const GVtx &x, const GVtx &y) { return x.m[0] == y.m[0] && fabsf(x.uv.x - y.uv.x) < .03f && fabsf(x.uv.y - y.uv.y) < .03f && len2(x.p - y.p) < .3f; };
    const size_t most = std::min(na, nb);
    size_t i = 0, j = 0;
    while (i < most && fits(a[i], b[i])) put(a[i], b[i], go + i * 4), i++;
    while (j < most - i && fits(a[na - 1 - j], b[nb - 1 - j])) put(a[na - 1 - j], b[nb - 1 - j], go + (na - 1 - j) * 4), j++;
    memset(go + i * 4, 0, (na - i - j) * 8);
  }
  static void bent(void *who, int k) {
    Cast &c = *(Cast *)who;
    if (k < 0) {
      const GVtx *v = c.pack(c.rest, *c.world);
      pieces(c.rest.out, c.rest.up, v);
      if (c.tracks && !c.rest.outside) {
        Renderer::follow(v, c.rest.up.nv, gHerd.last.data() + c.restAt, c.restN, c.trail);
        if (c.rest.up.nv) memcpy(&gHerd.go[(size_t)c.rest.base * 4], c.trail.go.data(), c.rest.up.nv * 8);
      }
    } else
      c.bend(c.part[k]);
    if (c.open.fetch_sub(1) == 1) c.lay();
  }
  void lay() {  // on whichever thread was the last: every part gets its place, those of one family side by side
    Herd &h = gHerd;
    const size_t nv = fill;
    size_t ni = 0;
    if (nv > h.v.size()) {  // more than there was room for: those outside come in now, and stand still for this picture
      h.v.resize(nv + nv / 4), h.go.resize(h.v.size() * 4);
      for (int k = 0; k <= n; k++)
        if (const Part &p = k < n ? part[k] : rest; p.outside && p.up.nv) memcpy(&h.v[p.base], p.out.v.data(), p.up.nv * sizeof(GVtx)), memset(&h.go[(size_t)p.base * 4], 0, p.up.nv * 8);
    }
    h.ch.clear();
    for (int f = 0; f < FM_N; f++)
      for (int k = 0; k <= n; k++) {
        Part &p = k < n ? part[k] : rest;
        for (Chunk c : p.out.ch)
          if (c.fam == f) {
            p.at[f] = (uint32_t)ni - c.first[0];
            for (uint32_t &x : c.first) x = (uint32_t)ni;
            ni += c.n[0];
            h.ch.push_back(c);
          }
      }
    if (h.i.size() < ni) h.i = std::vector<uint32_t>(ni + 131072);
    h.nv = nv, h.ni = ni;
    for (int k = 0; k <= n; k += 4) gTeam.send(copy, this, k, left);
  }
  static void copy(void *who, int k0) {
    Cast &c = *(Cast *)who;
    Herd &h = gHerd;
    for (int k = k0; k < k0 + 4 && k <= c.n; k++) {
      const Part &p = k < c.n ? c.part[k] : c.rest;
      for (const Chunk &q : p.out.ch) {
        const uint32_t *from = p.up.indices + q.first[0];
        uint32_t *to = &h.i[p.at[q.fam] + q.first[0]];
        const uint32_t many = q.n[0], base = p.base;
        for (uint32_t x = 0; x < many; x++) to[x] = from[x] + base;
      }
    }
  }
  void close();
};
static Cast gCast;
void Cast::begin(Mesh *m) {
  gTeam.wait(left);  // never two pictures at a time
  was.clear();
  Herd &h = gHerd;
  h.v.swap(h.last);
  const bool next = R.pictures == drawn + 1;  // nobody else has used the herd meanwhile
  drawn = R.pictures;
  for (int k = 0; k < n; k++) {
    Part &p = part[k];
    if (next)
      for (int q = 0; q < p.n; q++) was.push_back({p.item[q].who, p.item[q].count, p.item[q].at, h.last.data() + p.base + p.item[q].first});
    p.n = p.load = 0;
  }
  restN = next ? rest.up.nv : 0, restAt = rest.base;
  n = 0, cur = -1, fill = 0;
  if (const size_t room = std::max<size_t>(h.last.size(), 131072); h.v.size() < room) h.v = std::vector<GVtx>(room);
  if (h.go.size() < h.v.size() * 4) h.go = std::vector<int16_t>(h.v.size() * 4);
  world = m;
  tracks = !R.multi;
  open = 1;
  on = true;
  gLend = [](const MB &b, const Skel &s, const Look &L, int lod, const Mood &mood) {
    if (b.out != gCast.world) return false;
    gCast.person(s, L, false, faceHash(L) & 0xfffffff, lod, mood);
    return true;
  };
}
void Cast::close() {  // everybody has been given out; what lies in the mesh itself comes last
  post();
  on = false;
  gLend = nullptr;
  open.fetch_add(1);
  gTeam.send(bent, this, -1, left);
  if (open.fetch_sub(1) == 1) lay();
  gHerd.join = [] { gTeam.wait(gCast.left); };
  R.movers();
}

namespace under {
static void goreSever(int i, float dmg, vec3 at, vec3 dv, int by, float speed);
static void goreTick(int i, float dt);
}
struct Life {
  enum Mode {
    M_WALK,
    M_GO,
    M_ACT,
    M_SIT,
    M_STAND,
    M_FLEE,
    M_COWER,
    M_GAWK,
    M_FIGHT,
    M_DIVE,
    M_DOWN,
    M_CHASE,
    M_HANDS,
    M_PUPPET,
    M_GRABBED
  };  // GO: heading for a spot to do something; ACT: doing it. STAND: has a place of his own. CHASE: after the car that was taken from him. PUPPET: another
      // module moves this one
  enum Act {
    AC_NONE,
    AC_SHOP,
    AC_TEXT,
    AC_CALL,
    AC_BOOTH,
    AC_SMOKE,
    AC_PAPER,
    AC_PHOTO,
    AC_CHAT,
    AC_HAIL,
    AC_BUY,
    AC_VEND,
    AC_BUS,
    AC_NOD,
    AC_DANCE,
    AC_WATCH,
    AC_COPS,
    AC_MAP,
    AC_REST,
    AC_GUIDE, AC_CHECK, AC_SERVE, AC_WAIT, AC_OFFER, AC_CASCADE, AC_CROWD,
    AC_RIBBON, AC_MITTS, AC_CHART, AC_FAN, AC_FILM, AC_MEET
  };
  static bool sideAct(int a){return a>=AC_RIBBON&&a<=AC_FAN;}
  static int actHold(int a){return int(HD_RIBBON)+(a-AC_RIBBON);}
  struct Call {
    vec3 p;
    float t;
    int by;
  };
  struct Npc {
    bool on = false;
    int id = 0;
    vec3 p, v;
    float yaw = 0, want = 1.3f, sp = 0, phase = 0, react = 0, sayT = 0;
    const char *say = nullptr;
    Look look;
    int rag = -1;
    int pal = -1, mode = M_WALK, act = AC_NONE, lk = -1, link = -1, next = -1, mate = -1, site = -1, post = -1, car = -1, hold = HD_NONE, kit = 0, by = 0,
        pose = PK_NONE;
    bool lead = true, jog = false, fan = false, tourist = false, vendor = false, jay = false, puppet = false, mood = false, lured = false;
    const Lines *lines = nullptr;  // lk: his clothes in gWardrobe. lead: of a pair, the one who picks the way. pal: who sits next to him. by: who floored him.
                                   // mood: gets up angry. lines: what he will say when it sinks in. pose: for a puppet
    Call report{};  // Dodging traffic can change "from" during the call. Keep the original incident together.
    bool brew=false;
    int focus=-1,focusId=-1;
    float nextStop=0;
    float cheerPose = 0, clapPose = 0, handOff = 0, handSide = 0;
    float lat = 0, t = 0, think = 0, stopT = 20, stun = 0, cool = 0, hp = 1, cheer = 0, clap = 0, phone = 0, talk = 0, gaze = 0, hype = 0, hypeT = 0,
          guts = .5f, stuck = 0, limp = 0, a = 0, b = 0, face = 0, bite = 0, eyeT = 0, dread = 0, downT = 0, fuss = 0, slow = 1, petYaw = 0, petPh = 0,
          petV = 0, gy = 0, sexA = 0;
    uint8_t gone = 0; float gushT = 0, gushAcc = 0; bool gored = false, pooled = false;
    vec3 dir{1, 0, 0}, goal, home, slide, from, eye, pet,
        was;  // t: seconds left, or since it began. dread: until fear takes over, fuss: how long it then lasts, from: of what. eye: what he looks at for eyeT
              // seconds. guts: 0 timid .. 1 brave. was: where he stood when last checked for progress. gy: the floor under him
  };
  struct Site {
    int kind;
    vec3 p;
    float yaw;
    int who = -1;
    float cool = 0;
    bool brew=false;
  };  // a place to do something: see survey()
  enum SiteKind {
    ST_SEAT,
    ST_PICNIC,
    ST_BOOTH,
    ST_VEND,
    ST_COUNTER,
    ST_NEWS,
    ST_BUS,
    ST_BUSSEAT,
    ST_LEDGE
  };  // LEDGE: a wall or a rim that skaters use as well
  struct Bird {
    vec3 p, v, home, tgt;
    float yaw = 0, flap = 0, t = 0, fly = 0, peck = 0, pt = 0, scare = -1, top = 0, low = 0;
    int st = 0;
  };  // st: -1 none, 0 on the ground, 1 in the air
  Ragdoll rag[RAG_N];
  int ragOf[RAG_N];
  Npc npc[NPC_ALL];
  Bird bird[BIRD_N];
  Rng r{4242};
  float dragSayT = 0;  // the dragged girl's "stop" clip timer
  GpuMesh boardMesh;
  WalkNet net;
  std::vector<Site> sites;
  struct WalkSlice {int link; float lo,hi,sum;};
  std::vector<WalkSlice> nearWalk,farWalk;
  int ids = 0;
  long tick = 0;
  vec3 me{1e6f, 0, 1e6f}, mv, seenAt{1e6f, 0, 1e6f}, poolAt{1e6f, 0, 1e6f}, nestAt{1e6f, 0, 1e6f};
  float spd = 0, hitT[NPC_N] = {}, hushT = 0, fightT = 0, gawkT = 0, calling = 0, wingT = -9;
  int seenVer = -1, count = 0;
  bool wasBailed = false;
  const char *heard[32] = {};
  int heardAt = 0;
  struct Reply {
    int a=-1,b=-1,idA=0,idB=0;
    float after=0;
    const Overheard *line=nullptr;
  } reply;
  std::vector<Call> calls;  // people who got through to the police: where the trouble was, and when (gTime). The police module empties it

  template <class T>
  struct Span {
    T *b, *e;
    T *begin() const { return b; }
    T *end() const { return e; }
  };
  Span<Npc> folk() { return {npc, npc + NPC_N}; }
  Span<const Npc> folk() const { return {npc, npc + NPC_N}; }  // passers-by only: the slots behind them mirror the police module's people
  void init() {
    for (int &i : ragOf) i = -1;
    net.build();
    nestAt = me;
    for (Bird &b : bird) b.st = -1;
  }

  // ---- who is about, and how they get around ----
  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }
  template <class F>
  static bool solidNear(vec3 p, float r, F &&fn) {
    bool o = false;
    W.near(p.x, p.z, r, [&](int, const Solid &s) { return o = fn(s); });
    return o;
  }
  static float toYaw(vec3 d) { return atan2f(d.z, d.x); }
  const WalkNet::Link &at(int i) const { return net.link[i]; }
  static float hourly(float h, float day, float eve, float dead) {
    float n = smooth(20.5f, 23.5f, h) + smooth(6.5f, 4.5f, h) * (h < 12), e = smooth(17, 19.5f, h) * (1 - smooth(21.5f, 24, h)),
          rush = expf(-(h - 8.4f) * (h - 8.4f)) + expf(-(h - 12.7f) * (h - 12.7f)) + expf(-(h - 17.6f) * (h - 17.6f));
    float w = lerpM(lerpM(day, eve, e), dead, sat(n));
    return w * (1 + .22f * rush * (1 - sat(n)));
  }
  // Number of walkers expected for a metre of usable pavement. Nightlife
  // peaks as offices empty. Smaller night shifts keep the port and industry
  // active without giving them the same crowd as the shopping promenade.
  static float bustle(vec3 p) {
    struct Mix {float day,evening,night;};
    static constexpr Mix foot[]={
      {1.19f,1.02f,.75f}, {1.02f,1.25f,1.15f}, {1.12f,1.21f,.89f},
      {.92f,.86f,.69f}, {.97f,1.06f,.74f}, {.98f,.86f,.65f},
      {.89f,.78f,.51f}, {.78f,.74f,.60f}, {1.03f,1.05f,.82f},
      {.74f,.72f,.55f}, {.70f,.68f,.53f}, {.76f,.79f,.65f},
      {.43f,.39f,.31f}, {1.19f,1.31f,1.28f}
    };
    static_assert(sizeof(foot)/sizeof(*foot)==DS_COUNT);
    const int ds=districtAt(p);
    auto mix=foot[ds];
    float a=hourly(gEnv.hour,mix.day,mix.evening,mix.night);
    // Shift change at ten and two. Homes, late trade and shelter also
    // change how busy a pavement feels after midnight.
    float h=gEnv.hour;
    float shift=1-smooth(.10f,1.3f,std::min(fabsf(h-22),fabsf(h-2)));
    if(ds==DS_RUSTLINE||ds==DS_CINDERFIELDS||ds==DS_BLACKWATER)a*=.86f+.48f*shift;
    if(ds==DS_STACKS&&h<5)a*=.75f;
    if(ds==DS_LANTERN_ROW||ds==DS_LOWMARKET)a*=1.08f;
    if(ds==DS_ROOKERY&&fabsf(p.x-520)<42&&fabsf(p.z-963)<37)return a*1.12f;
    return a*(1-.14f*gEnv.rain);
  }
  void leave(Npc &n) {
    if (n.site >= 0 && n.site < (int)sites.size()) {
      sites[n.site].who = -1;
      sites[n.site].cool = r.r(4, 20);
    }
    n.site = -1;
  }
  void part(int i) {
    Npc &n = npc[i];
    if (n.mate >= 0) {
      npc[n.mate].mate = -1;
      npc[n.mate].lead = true;
    }
    for (int j = 0; j < NPC_N; j++)  // anyone following him walks on alone
      if (j != i && npc[j].on && npc[j].mate == i) {
        npc[j].mate = -1;
        npc[j].lead = true;
      }
    n.mate = -1;
    n.lead = true;
  }
  void drop(int i) {
    Npc &n = npc[i];
    leave(n);
    part(i);
    if (n.rag >= 0) ragOf[n.rag] = -1;
    n = Npc();
  }
  void reset() {
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && !((npc[i].want == 0 || npc[i].mode == M_PUPPET) && len(npc[i].p - me) < 60)) drop(i);
    reply=Reply{};
    sites.clear();
    seenVer = -1;
    for (Bird &b : bird) b.st = -1;
  }
  bool seen(vec3 p) const {
    vec3 d = p - me;
    float L = len(d);
    if (L > 130) return false;
    if (L > 13 && dot(flat(d) / L, norm(flat(hero.look))) < .05f) return false;
    return W.clear(me + vec3{0, 2.2f, 0}, p + vec3{0, 1.3f, 0});
  }
  bool crowded(vec3 p, float rad, int skip = -1) const {
    for (int i = 0; i < NPC_N; i++)
      if (i != skip && npc[i].on && len(npc[i].p - p) < rad) return true;
    return false;
  }
  int slot() const {
    for (int i = NPC_N; i-- > 0;)
      if (!npc[i].on) return i;
    return -1;
  }

  // The walk index references long segments from several spatial bins.
  // Count each piece once and sample its actual length inside each band.
  // This keeps short blocks busy and prevents whole avenues taking every
  // slot at a junction. The near band gets the full interaction simulation.
  void poll() {
    struct Run {int link; float w,c,off;};
    std::vector<Run> v;
    poolAt = me;
    std::vector<int> nearby;
    net.near(me,160,[&](int i){nearby.push_back(i);});
    std::sort(nearby.begin(),nearby.end());
    nearby.erase(std::unique(nearby.begin(),nearby.end()),nearby.end());
    for(int i:nearby){
      const auto &l=at(i);
      if(l.kind==WalkNet::CROSS)continue;
      float q=dot(me-l.p,l.d);
      vec3 c=l.p+l.d*clampf(q,0,l.len);
      float off=len(flat(me-l.p-l.d*q));
      if(off>158 || fabsf(c.y-me.y)>14) continue;
      float w=l.kind==WalkNet::PLAZA ? 1.18f : l.kind==WalkNet::SIDE ? 1.f :
              l.kind==WalkNet::PATH ? .96f : l.kind==WalkNet::DECK ? .77f : .89f;
      if(districtAt(c)==DS_LANTERN_ROW && fabsf(c.z+214)<180) w*=1.08f;
      v.push_back({i,w*bustle(c),q,off});
    }
    auto span=[&](const Run &u,float R) {
      if(u.off>=R)return 0.f;
      float h=sqrtf(R*R-u.off*u.off);
      return std::max(0.f,std::min(at(u.link).len,u.c+h)-std::max(0.f,u.c-h));
    };
    auto mass=[&](float R) {
      float m=0;
      for(auto &u:v)m+=u.w*span(u,R);
      return m;
    };
    for(rIn=74;rIn>30 && mass(rIn)*.83f>NPC_N-12;rIn-=4){}
    float inner=mass(rIn);
    wantIn=std::min(NPC_N-10.f,inner*.83f);
    for(rOut=150;rOut>90 && (mass(rOut)-inner)*.71f>FAR_N-20;rOut-=6){}
    wantFar=clampf((mass(rOut)-inner)*.71f,0,FAR_N-20.f);
    // The usual radius grows until the actor budget is full. Cap the
    // heritage quarter separately so widening the radius cannot undo the quiet.
    if(districtAt(me)==DS_OLD_TOWN) {
      wantIn=std::min(wantIn,50.f);
      wantFar=std::min(wantFar,211.f);
    }
    nearWalk.clear(); farWalk.clear();
    auto add=[&](std::vector<WalkSlice>&pool,const Run &u,float lo,float hi){
      lo=std::max(0.f,lo); hi=std::min(hi,at(u.link).len);
      if(hi>lo)pool.push_back({u.link,lo,hi,(pool.empty()?0.f:pool.back().sum)+u.w*(hi-lo)});
    };
    for(const Run &u:v){
      float a=sqrtf(std::max(0.f,rIn*rIn-u.off*u.off));
      float b=sqrtf(std::max(0.f,rOut*rOut-u.off*u.off));
      add(nearWalk,u,u.c-a,u.c+a);
      add(farWalk,u,u.c-b,u.c-a);add(farWalk,u,u.c+a,u.c+b);
    }
  }
  int somewhere(float r0,float r1,float &s,float &lat,vec3 &p) {
    const auto &pool=r1==rIn?nearWalk:farWalk;
    if(pool.empty())return -1;
    auto it=std::lower_bound(pool.begin(),pool.end(),r.f()*pool.back().sum,
                            [](const WalkSlice& q,float a){return q.sum<a;});
    if(it==pool.end())return -1;
    int id=it->link;
    s=r.r(it->lo,it->hi);
    if(r.chance(.5f)){id=at(id).rev;s=at(id).len-s;}
    const auto &l=at(id);
    // Opposite streams favour opposite halves of the walk. Leave space
    // for a companion, and let the existing steering route around props.
    lat=r.r(l.lo,l.hi)*.79f;
    if(lat<0&&r.chance(.45f))lat=clampf(-lat,l.lo,l.hi);
    p=l.p+l.d*s+side(l.d)*lat;
    float d=len(p-me);
    return d<r0||d>r1?-1:id;
  }
  // Puts a new person on the pavement close by. now: at once and anywhere, for a fresh start; otherwise only where the player cannot see it happen.
  int arrive(bool now) {
    int i = slot();
    if (i < 0) return -1;
    float s, lat;
    vec3 p;
    int id = somewhere(now ? 3.5f : 16, rIn, s, lat, p);
    if(id<0 || (!now && seen(p)) || !stand(p) || crowded(p,.81f) || carAt(p,.5f)>=0)return -1;
    const auto &l = at(id);
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.link = id;
    n.lat = lat;
    n.p = p;
    n.dir = l.d;
    n.yaw = toYaw(l.d);
    const int ds=districtAt(p);
    const bool lateMarket=ds==DS_STACKS||ds==DS_LOWMARKET||ds==DS_ROOKERY;
    const bool family=(gEnv.hour>6 && (gEnv.hour<20.5f || (lateMarket&&gEnv.hour<23.5f)) && ds!=DS_LANTERN_ROW);
    cast(n, family && r.chance(.05f));
    n.sp = n.want;
    n.v = l.d * n.want;
    n.gy = p.y;
    if (!(n.jog || (n.kit&~KT_UMBRELLA) || n.tourist || !r.chance(.26f))) {
      int m = slot();
      vec3 e = p + side(l.d) * (lat > 0 ? -.72f : .72f);
      if (m >= 0 && stand(e) && !crowded(e,.69f,i) && carAt(e,.43f)<0) {
        Npc &o = npc[m];
        o = Npc();
        o.on = true;
        o.id = ++ids & 0x7fff;
        o.link = id;
        o.p = e;
        o.gy = e.y;
        o.dir = l.d;
        o.yaw = n.yaw;
        o.look = companion(ds);
        if (o.look.bag > 1) o.look.bag = 0;
        o.look.hold = 0;
        o.want = n.want = std::min(n.want, 1.25f);
        pair(i, m, lat > 0 ? -.68f : .68f);
        o.v = n.v;
        o.sp = n.sp;
        o.guts = r.f();
        o.lk = gWardrobe.put(o.look);
        if (gEnv.rain > .3f && !(n.kit&KT_UMBRELLA) && r.chance(.6f)) shelter(o);
      }
    }
    // A kid with its parent, trotting along just behind.
    if (family && n.look.scale>.86f && !n.tourist && r.chance(gEnv.hour<20.5f?.26f:.13f)) {
      int c = slot();
      if (c >= 0) {
        vec3 q = p - l.d * .85f + side(l.d) * (lat > 0 ? -.55f : .55f);
        if (stand(q) && !crowded(q, .9f, i) && carAt(q,.43f)<0) {
          Npc &c2 = npc[c];
          c2 = Npc();
          c2.on = true;
          c2.id = ++ids & 0x7fff;
          c2.link = id;
          c2.lat = lat > 0 ? -.55f : .55f;
          c2.p = q;
          c2.gy = q.y;
          c2.dir = l.d;
          c2.yaw = n.yaw;
          c2.look = kidLook(r, r.chance(.5f));
          c2.want = r.r(.9f, 1.25f);
          c2.sp = c2.want;
          c2.v = l.d * c2.want;
          c2.guts = r.f();
          c2.jay = true;
          c2.stopT = r.r(3, 38);
          c2.phase = r.r(0, 6);
          c2.mate = i;
          c2.lead = false;
          c2.lk = gWardrobe.put(c2.look);
          if (gEnv.rain > .3f && r.chance(.6f)) shelter(c2);
        }
      }
    }
    return i;
  }
  void pair(int i, int m, float lat) {
    npc[m].lead = false;
    npc[m].mate = i;
    npc[i].mate = m;
    npc[m].lat = lat;
  }
  // Room to stand at p? Moves p onto the floor and clear of what is close.
  static bool stand(vec3 &p) {
    Ground g = W.ground(p.x, p.z, p.y + .9f);
    if (g.y < p.y - .9f || (g.y > p.y + .4f && solidNear(p, .1f, [](const Solid &s) { return s.thin; }))) return false;
    vec3 q{p.x, g.y, p.z}, nn;
    W.collide(q, .30f, .34f, 1.7f, nn);
    if (len(flat(q - p)) > .5f) return false;
    p = {q.x, W.ground(q.x, q.z, g.y + .4f).y, q.z};
    return !blocked(p, .2f);
  }
  void shelter(Npc &n) {
    if (n.kit) return;
    n.kit |= KT_UMBRELLA;
    if (n.look.bag == 2 || n.look.bag == 3) {
      n.kit |= KT_LEFT;
      if (n.look.hold) {
        n.look.hold = 0;
        n.lk = gWardrobe.put(n.look);
      }
    }
    n.hold = HD_NONE;
  }
  // Keep the companion's hands free for conversation. No new props
  // or other roster changes when a pair crosses a district line.
  Look companion(int ds) {
    auto job=StreetCast::select(ds,r);
    Look l=StreetCast::dress(job,r);
    if(StreetCast::occupied(l)) {
      for(auto k:StreetCast::pools[ds].pick) {
        auto g=StreetCast::gear(k);
        if(g==StreetCast::None||g>StreetCast::Tray) {l=StreetCast::dress(k,r); break;}
      }
    }
    return l;
  }
  // Makes somebody of him: clothes, pace, temper and what he carries, by place and hour.
  void cast(Npc &n, bool kid = false) {
    const vec3 p = n.p;
    const int ds = districtAt(p), kind = at(n.link).kind;
    const float h = gEnv.hour, u = r.f();
    // A night-only clock used to suppress all dog walkers and runners.
    const bool walkingHour = (h>18 || h<1.6f || h>4.5f&&h<6.5f) && gEnv.rain<.82f;
    n.want = kid ? r.r(.85f, 1.15f) : r.r(1.05f, 1.62f);
    n.lat = clampf(n.lat, at(n.link).lo, at(n.link).hi);
    if (kid) {
      n.look = kidLook(r, r.chance(.5f));
      n.guts = r.f();
      n.jay = true;
      n.stopT = r.r(3, 38);
      n.phase = r.r(0, 6);
      if (gEnv.rain > .3f && r.chance(.68f)) shelter(n);
      if (!n.kit && !n.look.hold && r.chance(.05f)) {
        n.hold = HD_CALL;
        n.phone = 1;
        n.act = AC_CALL;
        n.t = r.r(15, 60);
      }
      n.lk = gWardrobe.put(n.look);
      return;
    }
    const auto job=StreetCast::select(ds,r);
    n.look=StreetCast::dress(job,r);
    n.want*=StreetCast::pools[ds].pace;
    const bool green = kind == WalkNet::PATH || kind == WalkNet::DRIVE || kind == WalkNet::PIER || ds==DS_GREENHOLLOW,
               home = kind == WalkNet::TOWN || ds == DS_STACKS || ds == DS_CURRENT;
    if(job!=StreetCast::Visitor) {
      n.tourist=job==StreetCast::Sightseer||job==StreetCast::Traveller;
      if(StreetCast::occupied(n.look))n.kit|=KT_LEFT;
      if(n.look.age>.55f)n.want*=.87f;
      if(job==StreetCast::Runner||job==StreetCast::Courier)n.want*=1.14f;
    }
    else if (walkingHour && u < (green ? .36f : home ? .23f : ds == DS_SPAN ? .29f : .065f)) {
      Look &l = n.look;
      l = citizenLook(r);
      l.topT = r.chance(.5f) ? 0 : 6;
      l.stripes = l.topT == 6;
      l.longS = l.topT == 6;
      l.open = l.skirt = false;
      l.wear = r.chance(.65f) ? WR_SHORTS : 0;
      l.bag = l.hold = 0;
      l.hatT = r.chance(.25f) ? 2 : 0;
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.baggy = 1.1f;
      l.phones = !l.hatT && r.chance(.6f);
      l.belly = 0;
      l.bulk = std::min(l.bulk, 1.02f);
      n.jog = true;
      n.want = r.r(2.7f, 3.5f);
    } else if (u > (green || home ? .66f : .915f) && walkingHour) {
      n.kit = KT_DOG;
      n.look.bag = n.look.bag > 1 ? 0 : n.look.bag;
      n.look.hold = 0;
      n.pet = n.p + n.dir * .8f;
      n.petYaw = n.yaw;
      n.want = r.r(.95f, 1.2f);
    } else if (u > (green || home ? .57f : .898f) && h>18 && h<21.6f && gEnv.rain<.2f) {
      n.kit = KT_PRAM;
      n.look = citizenLook(r);
      n.look.bag = n.look.hold = 0;
      n.want = r.r(.95f, 1.2f);
    }
    n.guts = r.f();
    n.jay = r.chance(ds==DS_OLD_TOWN?.07f:ds==DS_GLASSWORKS?.22f:.42f);
    n.stopT = n.tourist||ds==DS_ROOKERY||ds==DS_OLD_TOWN?r.r(3,18):r.r(3,38);
    n.phase = r.r(0, 6);
    if (n.look.bag == 2 || n.look.bag == 3) n.kit |= KT_LEFT;
    if (gEnv.rain > .3f && !n.jog && !StreetCast::occupied(n.look)) {
      if (r.chance(.68f))
        shelter(n);
      else
        n.want = std::min(2.05f, n.want * (ds==DS_OLD_TOWN?1.06f:1.32f));
    }
    if (!n.kit && !n.look.hold && r.chance(.07f)) {
      n.hold = HD_CALL;
      n.phone = 1;
      n.act = AC_CALL;
      n.t = r.r(15, 60);
    } else if (!n.kit && !n.look.hold && r.chance(.03f)) {
      n.hold = HD_SMOKE;
      n.phone = 1;
    }
    n.lk = gWardrobe.put(n.look);
  }

  // ---- places to do something: benches, telephones, food carts, bus stops ----
  // Low walls, fountain rims and steps that people like to sit on. Tells where along a rail there is a face to dangle the legs from and room in front of it.
  void perches(const Rail &q, const Rail *twin) {
    if (twin) {
      vec3 a = (q.p[0] + twin->p[0]) * .5f, b = (q.p[1] + twin->p[1]) * .5f;
      if (a.y > b.y) std::swap(a, b);
      vec3 u = norm(flat(b - a)), s = side(u);
      const float base = W.ground(a.x - u.x * .6f, a.z - u.z * .6f, a.y + .1f).y;
      for (float o : {-.32f, .32f})
        for (float t = -.3f; t < 1.4f; t += .07f) {
          vec3 p = a + u * t + s * o;
          p.y = W.ground(p.x, p.z, base + .7f).y;
          if (p.y < base + .40f || p.y > base + .66f) continue;
          sites.push_back({ST_SEAT, p + u * .10f, toYaw(-u)});
          break;
        }
      return;
    }
    for (size_t i = 0; i + 1 < q.p.size(); i++) {
      vec3 a = q.p[i], e = q.p[i + 1] - a;
      float L = len(e);
      if (L < .5f || fabsf(e.y) > .1f * L) continue;
      e = e / L;
      for (float t = std::min(.8f, L * .5f); t < L - .2f; t += 1.9f) {
        vec3 m = a + e * t;
        if (((int)floorf(m.x * 3) * 7 + (int)floorf(m.z * 3) * 13) % 3 == 0 || len(m - me) > 70 || sites.size() > 90) continue;
        bool tight = false;
        for (auto &s : sites) tight |= len(s.p - m) < 1.1f;
        if (tight) continue;
        for (float o : {1.f, -1.f}) {
          if (o * q.side > 0) continue;
          vec3 d = flat(side(e)) * o, f = m + d * .75f;
          float g = W.ground(f.x, f.z, m.y - .1f).y, h = m.y - g;
          if (h < .34f || h > .68f || g < waterY(f.x, f.z)) continue;
          f.y = g;
          if (blocked(f, .2f)) continue;
          float r_ = W.ray({m.x + d.x * .8f, m.y - .12f, m.z + d.z * .8f}, -d, .95f, true);
          if (r_ > .9f) continue;
          vec3 p = m + d * (.8f - r_ - .15f);
          if (fabsf(W.ground(p.x, p.z, m.y + .2f).y - m.y) > .12f || W.ray(p + vec3{0, .5f, 0}, -d, .35f) < .3f) continue;
          p.y = m.y;
          if (net.find(p, 13) >= 0) sites.push_back({ST_LEDGE, p, toYaw(d)});
          break;
        }
      }
    }
  }
  void survey() {
    std::vector<Site> old;
    old.swap(sites);
    seenAt = me;
    seenVer = W.version;
    auto put = [&](int k, vec3 p, float yaw) { sites.push_back({k, p, yaw}); };
    const float R = 92;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->dist(me) < R) {
        for (int i = t->rail0; i < t->rail0 + t->nrail; i++) {
          const Rail &q = W.rails[i];
          if (!q.name || q.p.size() < 2 || q.p[0].y < -100) continue;
          if (strstr(q.name, "Fountain") || (strstr(q.name, "Ledge") && strcmp(q.name, "Stoop Ledge") && strcmp(q.name, "Hubba Ledge")) ||
              !strcmp(q.name, "Circle Bench") || !strcmp(q.name, "Park Wall") || !strcmp(q.name, "Monument Ring") || !strcmp(q.name, "Square Stage")) {
            perches(q, nullptr);
            continue;
          }
          if (q.p.size() != 2) continue;
          vec3 f = norm(q.p[1] - q.p[0]), m = (q.p[0] + q.p[1]) * .5f;
          if (len(m - me) > R) continue;
          if (!strcmp(q.name, "Park Bench") || !strcmp(q.name, "Dugout Bench")) {
            vec3 b = m + side(f) * .20f;
            for (float o : {-.55f, .45f}) put(ST_SEAT, b + f * o, toYaw(side(f) * -1.f));
          } else if (!strcmp(q.name, "Picnic Table") && i + 1 < t->rail0 + t->nrail && W.rails[i + 1].name == q.name) {
            vec3 m2 = (W.rails[i + 1].p[0] + W.rails[i + 1].p[1]) * .5f;
            if (len(m2 - m) > .9f || len(m2 - m) < .5f) continue;
            vec3 u = norm(m2 - m), c = (m + m2) * .5f;
            c.y -= .305f;
            put(ST_PICNIC, c - u * .74f + f * .3f, toYaw(u));
            put(ST_PICNIC, c + u * .74f - f * .1f, toYaw(u * -1.f));
          } else if (!strcmp(q.name, "Stoop Ledge")) {
            if (i + 3 < t->rail0 + t->nrail && !strcmp(W.rails[i + 3].name ? W.rails[i + 3].name : "", "Stoop Ledge") &&
                len(W.rails[i + 3].p[0] - q.p[0]) < 4) {
              perches(W.rails[i + 1], &W.rails[i + 2]);
              i += 3;
            }
          }
        }
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
          const Prop &q = W.props[i];
          if (q.broken || len(q.p - me) > R) continue;
          vec3 f = yawDir(q.yaw), s = side(f);
          if (q.kind == PR_PHONE)
            put(ST_BOOTH, q.p + f * .74f, wrapPi(q.yaw + PI));
          else if (q.kind==PR_HOTDOG || q.kind==PR_CART) {
            Kit::Counter window{q.kind,q.p,q.yaw};
            put(ST_VEND,window.cook(),toYaw(window.face()));
            sites.back().brew=q.kind==PR_CART;
            for(float end:{-1.f,1.f}) {
              vec3 place=window.queue(end);
              put(ST_COUNTER,place,toYaw(window.cook()-place));
              sites.back().brew=q.kind==PR_CART;
            }
          } else if (q.kind == PR_NEWSSTAND)
            for (float z : {-1.f, .2f, 1.2f}) put(ST_NEWS, q.p + f * 1.15f + s * z, wrapPi(q.yaw + PI));
          else if (q.kind == PR_SHELTER) {
            for (float x : {-.6f, .5f}) put(ST_BUSSEAT, q.p + f * x + s * .33f + vec3{0, .53f, 0}, wrapPi(q.yaw - PI / 2));
            for (float x : {-1.5f, 1.3f}) put(ST_BUS, q.p + f * x - s * .15f, wrapPi(q.yaw - PI / 2));
          }
        }
      }
    std::vector<int> to(old.size(), -1);
    for (size_t i = 0; i < old.size(); i++)
      if (old[i].who >= 0 || old[i].cool > 0)
        for (size_t k = 0; k < sites.size(); k++)
          if (sites[k].kind == old[i].kind && len(sites[k].p - old[i].p) < .05f) {
            sites[k].who = old[i].who;
            sites[k].cool = old[i].cool;
            to[i] = (int)k;
            break;
          }
    for (auto &n : folk())
      if (n.on && n.site >= 0) {
        n.site = n.site < (int)to.size() ? to[n.site] : -1;
        if (n.site < 0) {
          n.vendor=false;
          if(n.mode==M_STAND||n.mode==M_ACT||n.mode==M_GO||n.mode==M_SIT)resume(n);
        }
      }
  }
  // The regulars of the skate block, who are always there.
  struct Post {
    vec3 p;
    float yaw;
    int act, mode;
    bool fan;
    StreetCast::Job job=StreetCast::Visitor;
  };
  static const std::vector<Post> &posts() {
    static const std::vector<Post> o = {
      {HX_Block.p+vec3{-19,0,-24}, 0.1f, AC_NOD, M_STAND, true},
      {HX_Block.p+vec3{-17,0,-23}, -2.62f, AC_DANCE, M_STAND, true},
      {HX_Block.p+vec3{-16,0,-25}, 2.2f, AC_NOD, M_STAND, true},
      {HX_Block.p+vec3{-18,0,-26}, 1.35f, AC_DANCE, M_STAND, true},
      {HX_Block.p+vec3{-8,0,-3}, 1.2f, AC_WATCH, M_STAND, true},
      {HX_Block.p+vec3{-4,0,-2}, 1.6f, AC_WATCH, M_STAND, true},
      {HX_Block.p+vec3{7,0,-3}, 2.1f, AC_WATCH, M_STAND, true},
      {HX_Block.p+vec3{9,0,-2}, 2.6f, AC_PHOTO, M_STAND, true},
      {HX_Block.p+vec3{1,0,-28}, -1.7f, AC_WATCH, M_STAND, true},
      {HX_Block.p+vec3{3,0,-28}, -1.9f, AC_WATCH, M_STAND, true},
      {HX_Block.p+vec3{5,0,16}, -2.8f, AC_WATCH, M_STAND, true},
      {HX_Block.p+vec3{-15,0,16}, -1.0f, AC_WATCH, M_STAND, true},
      // Small after-hours shows leave both aprons and routes to the
      // station clear. Their audience is drawn from the passing crowd.
      {{-905,CURB,285},-.35f,AC_CASCADE,M_STAND,false,StreetCast::Dancer},
      {{503,CURB,970},.67f,AC_CASCADE,M_STAND,false,StreetCast::Dancer},
      {{40,CURB,302},.13f,AC_CASCADE,M_STAND,false,StreetCast::Dancer},
      {{729,CURB,-204},1.63f,AC_CASCADE,M_STAND,false,StreetCast::Dancer},
      {{64,CURB,-747},2.91f,AC_CASCADE,M_STAND,false,StreetCast::Dancer},
      // Founders' Square. Leave the north-south pedestrian route, the
      // statue plinth and the space in front of fast travel unobstructed.
      {{-895,CURB,249},-1.91f,AC_GUIDE,M_STAND,false,StreetCast::Docent},
      {{-893,CURB,251},-1.98f,AC_PHOTO,M_STAND,false,StreetCast::Sightseer},
      {{-898,CURB,251},-1.69f,AC_PHOTO,M_STAND,false,StreetCast::Sightseer},
      {{-896,CURB,252},-1.30f,AC_MAP,M_STAND,false,StreetCast::Heir},
      {{-900,CURB,272},-1.57f,AC_PHOTO,M_STAND,false,StreetCast::Sightseer},
      {{-917,CURB,277}, .08f,AC_OFFER,M_STAND,false,StreetCast::Books},
      {{-915.6f,CURB,277.2f},-3.00f,AC_CHAT,M_STAND,false,StreetCast::Heir},
      {{-883.1f,CURB,253},0,AC_REST,M_STAND,false,StreetCast::Lamp},
      {{-889,CURB,284},2.68f,AC_WAIT,M_STAND,false,StreetCast::Keeper},
      {{-882.8f,CURB,277.5f},.12f,AC_SHOP,M_STAND,false,StreetCast::Heir},
      // Water tokens, a shared supper and two open-air repair stalls.
      {{496,CURB,958},3.14f,AC_WAIT,M_STAND,false,StreetCast::Water},
      {{497.35f,CURB,958.16f},-3.04f,AC_WAIT,M_STAND,false,StreetCast::Water},
      {{498.7f,CURB,957.94f},3.02f,AC_WAIT,M_STAND,false,StreetCast::Roofer},
      {{500,CURB,958.10f},-3.06f,AC_WAIT,M_STAND,false,StreetCast::Water},
      {{501.4f,CURB,958.44f},-2.95f,AC_WAIT,M_STAND,false,StreetCast::Courier},
      {{542.2f,CURB,960},3.14f,AC_SERVE,M_STAND,false,StreetCast::Kitchen},
      {{542.1f,CURB,958.6f},2.84f,AC_SERVE,M_STAND,false,StreetCast::Kitchen},
      {{540.5f,CURB,960.1f},-.03f,AC_CHAT,M_STAND,false,StreetCast::Roofer},
      {{539.1f,CURB,960.8f},-.44f,AC_WAIT,M_STAND,false,StreetCast::Salvager},
      {{496,CURB,975},-.04f,AC_CHECK,M_STAND,false,StreetCast::Repair},
      {{497.6f,CURB,974.9f},3.03f,AC_CHAT,M_STAND,false,StreetCast::Salvager},
      {{542,CURB,975.6f},3.08f,AC_OFFER,M_STAND,false,StreetCast::Roofer},
      {{540.5f,CURB,975.7f},-.02f,AC_CHAT,M_STAND,false,StreetCast::Courier},
      {{522,CURB,977},2.38f,AC_SERVE,M_STAND,false,StreetCast::Kitchen},
      {{520.6f,CURB,978.1f},-.70f,AC_CHAT,M_STAND,false,StreetCast::Roofer},
      {{527,CURB,967},.58f,AC_CHECK,M_STAND,false,StreetCast::Repair}
    };
    return o;
  }
  int settle(vec3 p, float yaw, int mode, int act) {
    int i = slot();
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = randomLook(r);
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.p = n.home = n.goal = p;
    n.yaw = n.face = yaw;
    n.dir = yawDir(yaw);
    n.mode = mode;
    n.act = act;
    n.guts = r.f();
    n.phase = r.r(0, 6);
    n.link = net.find(p, 14);
    n.a = mode == M_SIT ? 1 : 0;
    return i;
  }
  // Fills the fixed places: vendors at their carts, the skate block's regulars, some of the seats.
  void staff(bool now) {
    auto free_ = [&](vec3 p) {
      float d = len(p - me);
      return d < 85 && !crowded(p, .6f) && (now || d > 60 || !seen(p));
    };
    const auto &ps = posts();
    for (size_t k = 0; k < ps.size(); k++) {
        if(len2(ps[k].p-me)>=85*85)continue;
        bool has = false;
        for (auto &n : folk()) has |= n.on && n.post == (int)k;
        if (has || !free_(ps[k].p)) continue;
        vec3 p=ps[k].p;
        bool local=ps[k].job!=StreetCast::Visitor;
        // Never place a regular on a car, near the player, in debris or
        // floating over a crater if the square has since been damaged.
        if(local && (len2(p-me)<4||carAt(p,.55f)>=0||!stand(p)||fabsf(p.y-CURB)>.23f))continue;
        int i = settle(p, ps[k].yaw, ps[k].mode, ps[k].act);
        if (i < 0) return;
        Npc &n = npc[i];
        if(local){
          n.look=StreetCast::dress(ps[k].job,r);
          if(ps[k].act==AC_CASCADE) {
            n.look.bag=0;
            n.look.phones=true;
            n.hold=HD_CASCADE;
            n.phone=1;
            // Each resident has a stage palette derived from the location.
            static constexpr unsigned signs[]{0x61ffc5,0xffae43,0x44eaff,0xff68cd,0x7aff8d};
            n.look.trim=rgb(signs[districtAt(p)%5]);
          }
          if(StreetCast::occupied(n.look))n.kit|=KT_LEFT;
          n.tourist=ps[k].job==StreetCast::Sightseer;
          n.gy=p.y;
        }
        n.post = (int)k;
        n.fan = ps[k].fan;
        n.look.hold = 0;
        n.b = (float)(k % 3);
        n.lk = gWardrobe.put(n.look);
        if(n.act==AC_CASCADE){
          // A show that is already underway when the square streams in.
          // Count these two against the usual walking budget, then let
          // them drift back into that stream on separate timers.
          int last=-1;
          for(float angle:{-.87f,-.48f}){
            vec3 q=p+yawDir(n.yaw+angle)*3.04f;
            if(!free_(q)||len2(q-me)<2.25f||!stand(q)||fabsf(q.y-p.y)>.06f||carAt(q,.5f)>=0||
               !W.clear(p+vec3{0,.9f,0},q+vec3{0,.9f,0}))continue;
            int id=settle(q,toYaw(p-q),M_ACT,AC_CROWD);
            if(id<0)break;
            Npc &watch=npc[id];
            watch.look=companion(districtAt(q));
            watch.look.hold=watch.look.bag=0;
            watch.gy=q.y;
            watch.fuss=r.r(8.4f,15.f);
            watch.lk=gWardrobe.put(watch.look);
            if(last>=0){watch.pal=last;npc[last].pal=id;}
            last=id;
          }
        }
      }
    const float busy = sat(bustle(me));
    int sat_ = 0;
    for (auto &n : folk()) sat_ += n.on && n.site >= 0 && n.mode == M_SIT;
    for (size_t k = 0; k < sites.size(); k++) {
      Site &s = sites[k];
      if (s.who >= 0 || (s.cool > 0 && (s.cool -= 1) > 0) || !free_(s.p)) continue;
      if (s.kind == ST_VEND) {
        vec3 position=s.p;
        if(!stand(position)||len2(position-s.p)>.077f||carAt(position,.34f)>=0)continue;
        int i=settle(position,s.yaw,M_STAND,AC_VEND);
        if(i<0)return;
        Npc &n=npc[i];
        Look &l=n.look;
        l=StreetCast::dress(s.brew?StreetCast::Diner:StreetCast::Cook,r);
        l.top=rgb(s.brew?0x173b4c:0x462127);
        l.top2=l.trim=rgb(s.brew?0x52e6bf:0xfa923d);
        l.hatT=2;l.hat=l.trim*.69f;
        l.wear=WR_APRON;l.hold=l.bag=0;
        n.gy=position.y;
        n.vendor=true;n.brew=s.brew;
        n.hold=s.brew?HD_DRIP:HD_TONGS;
        n.phone = 1;
        n.site = (int)k;
        s.who = i;
        n.lk = gWardrobe.put(l);
      } else if ((s.kind == ST_SEAT || s.kind == ST_LEDGE || s.kind == ST_PICNIC || s.kind == ST_BUSSEAT) && sat_ < 16 && gEnv.rain < .4f &&
                 r.chance((now ? .55f : .03f) * busy * (s.kind == ST_LEDGE ? .45f : 1.f))) {
        int i = settle(s.p, s.yaw, M_SIT, r.chance(.25f) ? AC_PAPER : r.chance(.2f) ? AC_BUY : AC_REST);
        if (i < 0) return;
        Npc &n = npc[i];
        n.look = companion(districtAt(s.p));
        n.look.bag = n.look.hold = 0;
        // A seated resident leaves pack and tools out of the seat back.
        if(StreetCast::gear(n.look.streetRole)!=StreetCast::None)n.look.streetRole=0;
        n.site = (int)k;
        s.who = i;
        n.t = r.r(30, 160);
        n.fan = fabsf(s.p.x-HX_Block.p.x)<47 && fabsf(s.p.z-HX_Block.p.z)<20;
        n.lk = gWardrobe.put(n.look);
        sat_++;
        if (n.act == AC_PAPER) n.look.hold = 0, n.hold = HD_PAPER, n.lk = gWardrobe.put(n.look);
      }
    }
  }

  // ---- walking ----
  int carAt(vec3 p, float pad) const {
    for (auto &c : cars.v)
      if (c.on && fabsf(c.p.x - p.x) < 8 && fabsf(c.p.z - p.z) < 8) {
        vec3 q = c.local(p);
        const vec3 h = c.s().half;
        if (fabsf(q.x) < h.x + pad && fabsf(q.z) < h.z + pad && q.y > -1.6f && q.y < 2.6f) return c.id;
      }
    return -1;
  }
  // Is the stretch of road under a crosswalk free of cars that would get there before him?
  bool roadClear(const WalkNet::Link &l, float need) const {
    vec3 rt = side(l.d);
    for (auto &c : cars.v) {
      if (!c.on || fabsf(c.p.x - l.p.x) > 60 || fabsf(c.p.z - l.p.z) > 60 || fabsf(c.p.y - l.p.y) > 4) continue;
      vec3 q = c.p - l.p;
      float s = dot(q, l.d), o = dot(q, rt);
      if (s < -1 || s > l.len + 1) continue;
      float v = -dot(c.v, rt) * sgn(o), gap = fabsf(o) - c.s().half.x - 1.8f;
      if (gap < 0 && len(c.v) > .6f) return false;
      if (l.nd >= 0 && c.mode == VM_RAIL && c.lane >= 0 && gap > -2 * c.s().half.x &&
          gMap.light(l.nd, l.ph, gTime - 10) != SG_RED) {  // whom the lights have caught in the middle is let out first, for ten seconds
        const Lane &q = gMap.lane[c.lane];
        const vec3 e = q.p.back() - l.p;
        if (q.link && q.n0 == l.nd && gMap.light(q.n0, q.phase, gTime) != SG_GREEN &&
            (gap < 0 || (fabsf(dot(e, rt)) < 5 && dot(e, l.d) > 0 && dot(e, l.d) < l.len && o * dot(gMap.node[l.nd].p - l.p, rt) > 0)))
          return false;
      }
      if (gap < 0 && gap > -2 * c.s().half.x) continue;
      if (v > .8f && gap / v < need) return false;
    }
    return true;
  }
  bool mayCross(const Npc &n, const WalkNet::Link &l) const {
    float T = l.len / 1.9f;
    if (l.nd >= 0) {
      if (gMap.walk(l.nd, l.ph, gTime, clampf(T - 2, 4, 8)) && roadClear(l, 2.2f)) return true;
      return n.jay && len(l.p - me) < 70 && gMap.light(l.nd, l.ph, gTime) != SG_GREEN && roadClear(l, T + 1.5f);
    }
    return roadClear(l, T * .8f);
  }
  // Which way at the next corner: seldom back, gladly over the road when the light allows it. away: the danger he runs from.
  int choose(bool jog, int from, const vec3 *away = nullptr) {
    const auto &l = at(from);
    const auto &out = net.node[l.b].out;
    int best = l.rev;
    float bw = -1;
    for (int o : out) {
      if (o == l.rev && out.size() > 1) continue;
      const auto &q = at(o);
      float w = r.f() + .25f * std::max(0.f, dot(q.d, l.d));
      if (away)
        w = dot(q.d, norm(flat(q.p - *away))) + .2f * r.f() - (q.kind == WalkNet::CROSS && !roadClear(q, 3) ? 2.f : 0.f);
      else {
        if (q.kind == WalkNet::CROSS) {
          w *= q.nd < 0 ? .6f : .45f;
          if (q.nd >= 0 && gMap.walk(q.nd, q.ph, gTime, 6)) w += .55f;
          if (len(q.p + q.d * q.len - me) > 100) w *= .5f;
        }
        if (jog && (q.kind == WalkNet::DRIVE || q.kind == WalkNet::PIER || q.kind == WalkNet::DECK)) w += .8f;
        if (jog && q.kind == WalkNet::CROSS) w -= .5f;
        if (l.kind == WalkNet::DRIVE && q.kind != WalkNet::DRIVE && !jog) w += .2f;
        if (l.kind == WalkNet::PLAZA && q.kind == WalkNet::PLAZA) w += .5f;
      }
      if (w > bw) {
        bw = w;
        best = o;
      }
    }
    return best;
  }
  // Moves n's goal along his link and over to the next one. Returns false while he has to wait at the kerb.
  bool follow(Npc &n, float ahead, bool panic) {
    const auto *l = &at(n.link);
    float s = dot(n.p - l->p, l->d);
    if (n.next < 0 || at(n.next).a != l->b) n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
    const auto *x = &at(n.next);
    bool cross = x->kind == WalkNet::CROSS && l->kind != WalkNet::CROSS,
         go = !cross || panic || (n.lead || n.mate < 0 ? s < l->len - 2.6f || mayCross(n, *x) : true);
    if (cross && go && !panic && s > l->len - 2.6f && n.bite <= 0) n.bite = 3;  // he has made up his mind and does not turn back for a few seconds
    if (cross && !go && n.bite > 0) go = true;
    float turn = x->a == l->b && dot(x->d, l->d) < .5f && !cross ? 1.5f : .8f;
    if (s > l->len - turn && go) {
      n.link = n.next;
      n.next = -1;
      l = &at(n.link);
      n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
      x = &at(n.next);
      s = dot(n.p - l->p, l->d);
      n.lat = clampf(n.lat, l->lo, l->hi);
      if (l->kind != WalkNet::CROSS && !panic) n.lat = damp(n.lat, r.r(l->lo, l->hi) * .8f, 1, .7f);
    }
    float t = s + ahead;
    vec3 rt = side(l->d);
    if (t <= l->len || (cross && !go)) {
      n.goal = l->p + l->d * std::min(t, l->len + (cross && !go ? 0.f : 9.f)) + rt * n.lat;
      if (cross && !go && s > l->len - 2.6f) {
        n.goal = l->p + l->d * l->len + x->d * 1.25f + side(x->d) * clampf(n.lat, -1.5f, 1.5f);
        return false;
      }
    } else
      n.goal = x->p + x->d * (t - l->len) + side(x->d) * clampf(n.lat, x->lo, x->hi);
    return true;
  }
  // Picks a heading towards the goal that is free of walls, things, cars and people, and slows him behind others. Called a few times a second for each person.
  void steer(Npc &n, int i, float speed, bool keep) {
    vec3 g = flat(n.goal - n.p);
    float D = len(g);
    if (D < .04f) {
      n.slow = 0;
      return;
    }
    g = g / D;
    const float base = toYaw(g), was = toYaw(n.dir);
    static const float off[] = {0, .3f, -.3f, .6f, -.6f, .95f, -.95f, 1.35f, -1.35f, 1.9f, -1.9f}, T[] = {.35f, .7f, 1.1f, 1.6f, 2.2f};
    const Solid *sol[64];
    int ns = 0;
    const float y = n.p.y, pad = n.kit & KT_PRAM ? .42f : .30f;
    W.near(n.p.x, n.p.z, 2.6f, [&](int, const Solid &s) {
      float u, v;
      if (ns < 64 && std::max(s.ya, s.yb) > y + .30f && s.y0 < y + 1.75f && s.local(n.p.x, n.p.z, u, v, 2.6f)) sol[ns++] = &s;
      return false;
    });
    const Vehicle *car[8];
    int nc = 0;
    for (auto &c : cars.v)
      if (nc < 8 && c.on && fabsf(c.p.x - n.p.x) < 9 && fabsf(c.p.z - n.p.z) < 9 && fabsf(c.p.y - y) < 3) car[nc++] = &c;
    const Debris::Heavy *heap[12];
    const int nh = debris.close(n.p, 2.6f, heap, 12);
    const Npc *per[12];
    int np = 0;
    bool me_ = false;
    for (int k = 0; k < NPC_N && np < 12; k++)
      if (k != i && npc[k].on && k != n.mate && fabsf(npc[k].p.x - n.p.x) < 3.6f && fabsf(npc[k].p.z - n.p.z) < 3.6f && fabsf(npc[k].p.y - y) < 1.4f)
        per[np++] = &npc[k];
    me_ = len(me - n.p) < 4 && spd < 3 && hero.veh < 0;
    const auto *l = n.link >= 0 && keep ? &at(n.link) : nullptr;
    const bool edge = !l || l->kind == WalkNet::PLAZA || l->kind == WalkNet::PIER || l->kind == WalkNet::DECK || l->kind == WalkNet::PATH;
    float bc = 1e9f, bf = 0;
    vec3 bd = g;
    for (float o : off) {
      vec3 d = yawDir(base + o);
      float c = fabsf(o) * .60f - .05f * o + .14f * fabsf(wrapPi(base + o - was)), fr = 2.4f;
      for (float t : T) {
        if (t > D + .3f) break;
        vec3 q = n.p + d * t;
        bool hit = false;
        for (int k = 0; k < ns && !hit; k++) {
          float u, v;
          hit = sol[k]->local(q.x, q.z, u, v, pad) && sol[k]->top(clampf(u, -sol[k]->hx, sol[k]->hx)) > y + .36f;
        }
        for (int k = 0; k < nc && !hit; k++) {
          vec3 w = car[k]->local(q);
          const vec3 h = car[k]->s().half;
          hit = fabsf(w.x) < h.x + pad && fabsf(w.z) < h.z + pad;
        }
        for (int k = 0; k < nh && !hit; k++) hit = heap[k]->holds({q.x, y, q.z}, pad);
        if (!hit && edge && t > .6f && t < 1.7f) hit = W.ground(q.x, q.z, y + .6f).y < y - .55f;
        if (hit) {
          fr = t - .2f;
          break;
        }
      }
      if (fr < 2.3f) c += 9 * (1 - fr / 2.4f) + (fr < .3f ? 25 : 0);
      if (l) {
        vec3 q = n.p + d * std::min(1.7f, D) - l->p;
        float e = dot(q, side(l->d)), over = std::max(l->lo - .2f - e, e - l->hi - .2f), was_ = dot(n.p - l->p, side(l->d));
        if (over > 0 && dot(q, l->d) > 1 && dot(q, l->d) < l->len - 1) c += std::min(over, 2.f) * 4 + (was_ > l->lo - .3f && was_ < l->hi + .3f ? 1.f : 0.f);
      }
      for (int k = -1; k < np; k++) {
        if (k < 0 && !me_) continue;
        vec3 a = flat((k < 0 ? me : per[k]->p) - n.p), rel = d * speed - (k < 0 ? flat(mv) : per[k]->v);
        float ww = dot(rel, rel), t = ww > 1e-3f ? clampf(dot(a, rel) / ww, 0, 2.4f) : 0, md = len(a - rel * t),
              R = k < 0 ? .8f : .66f + (per[k]->kit & (KT_PRAM | KT_DOG) ? .3f : 0) + (n.kit & KT_PRAM ? .2f : 0);
        if(k>=0 && per[k]->mode==M_STAND && (per[k]->vendor||per[k]->act==AC_CASCADE))
          R+=per[k]->vendor?.26f:.44f;
        if(k>=0 && per[k]->mode==M_ACT && sideAct(per[k]->act))R+=.38f;
        if(k>=0 && per[k]->mode==M_PUPPET && per[k]->pose==NW::Stop::detainedPose)
          R+=per[k]->a>.95f?.28f:.93f;
        if (md < R) c += (R - md) / R * 2.4f / (.35f + t);
      }
      if (c < bc) {
        bc = c;
        bd = d;
        bf = fr;
      }
    }
    n.dir = bd;
    float sl = bf < .32f ? 0 : sat(bf / .8f);
    for (int k = 0; k < np; k++) {
      vec3 a = flat(per[k]->p - n.p);
      float ah = dot(a, bd);
      if (ah > .1f && ah < 1.25f && fabsf(dot(a, side(bd))) < .42f) {
        float vf = std::max(0.f, dot(per[k]->v, bd));
        sl = std::min(sl, clampf((vf + (ah - .72f) * 1.5f) / std::max(.3f, speed), .0f, 1.f));
      }
    }
    if (l && l->kind == WalkNet::CROSS && l->nd >= 0 && gMap.light(l->nd, l->ph, gTime - 6) != SG_RED)
      for (int k = 0; k < nc; k++) {  // he stops for a car the lights have caught in the junction
        const Vehicle &c = *car[k];
        if (c.mode != VM_RAIL || c.lane < 0 || len(c.v) > 2.5f || !gMap.lane[c.lane].link || gMap.lane[c.lane].n0 != l->nd ||
            gMap.light(l->nd, gMap.lane[c.lane].phase, gTime) == SG_GREEN)
          continue;
        const vec3 w = c.local(n.p), t = c.local(n.p + bd * 1.3f), h = c.s().half;
        if (!(w.x > 0 && fabsf(w.z) < h.z + .9f) && (fabsf(t.z) < h.z + .9f || w.z * t.z < 0) && t.x > h.x && t.x < h.x + 6) sl = 0;
      }
    n.slow = sl;
  }
  // Keeps people out of each other. Soft, so a crowd squeezes past.
  void apart(float dt) {
    static int id[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].rag < 0 && npc[i].mode != M_DOWN) id[n++] = i;
    for (int a = 0; a < n; a++) {
      Npc &p = npc[id[a]];
      for (int b = a + 1; b < n; b++) {
        Npc &q = npc[id[b]];
        float dx = q.p.x - p.p.x, dz = q.p.z - p.p.z, m = dx * dx + dz * dz;
        if (m > .3f || fabsf(p.p.y - q.p.y) > 1.2f) continue;
        float L = sqrtf(m), R = p.mate == id[b] ? .46f : .54f;
        if (L >= R) continue;
        vec3 u = L > .01f ? vec3{dx / L, 0, dz / L} : yawDir((float)id[a]);
        bool fa = p.mode == M_SIT || p.mode == M_STAND || p.mode == M_PUPPET, fb = q.mode == M_SIT || q.mode == M_STAND || q.mode == M_PUPPET;
        if (fa && fb) continue;
        float k = (R - L) * std::min(1.f, 9 * dt);
        if (!fa) p.p -= u * (fb ? k : k * .5f);
        if (!fb) q.p += u * (fa ? k : k * .5f);
      }
    }
  }
  // ---- voices ----
  static bool up(const Npc &n) { return n.on && n.rag < 0 && n.mode != M_DOWN && n.mode != M_DIVE && n.mode != M_GRABBED; }  // on his feet and able to react
  static bool upset(const Npc &n) {
    return n.mode == M_FLEE || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_CHASE || n.mode == M_HANDS || n.mode == M_DIVE || n.mode == M_GRABBED;
  }
  // One voice at a time in a huddle, and nothing that was heard a moment ago. loud: he speaks over whatever is being said.
  void speak(Npc &n, const Lines &l, bool loud = false) {
    if ((n.sayT > 0 && !loud) || len(n.p - me) > 24) return;
    int near = 0;
    for (auto &m : folk())
      if (&m != &n && m.on && m.sayT > .3f && m.say) {
        near += len(m.p - me) < 22;
        if (!loud && len(m.p - n.p) < 4.5f) return;
      }
    if (near >= (loud ? 6 : 4)) return;
    const char *w = nullptr;
    for (int k = 0; k < 9; k++) {
      const char *q = l.v[r.i(l.n)];
      bool old = false;
      for (const char *h : heard) old |= h == q;
      if (!old) {
        w = q;
        break;
      }
    }
    if (!w) return;
    heard[heardAt++ & 31] = w;
    n.say = w;
    n.sayT = 1.5f + .034f * (float)strlen(w);
  }
  void shout(const Npc &n, float vol) { noiseAt(SX_SHOUT, n.p, vol, n.look.fem ? r.r(1.45f, 1.7f) : r.r(.85f, 1.05f)); }
  void look(Npc &n, vec3 at, float t) {
    n.eye = at;
    n.eyeT = std::max(n.eyeT, t);
  }
  // A big combo was banked, or somebody flew over a taxi: whoever saw it goes off.
  void cheer(vec3 at, float amt) { applaud(at, amt, 24, L_CHEER); }
  // A small trick: whoever is close looks up, and one or two like it.
  void admire(vec3 at) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 12) {
        look(n, at, 1.8f);
        if (c < 3 && n.hypeT <= 0 && r.chance(.3f)) n.hype = r.r(.25f, .45f), n.hypeT = r.r(.2f, .8f), n.lines = &L_CHEER, c++;
      }
  }
  void applaud(vec3 at, float amt, float R, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < R) {
        n.hype = amt * r.r(.6f, 1);
        n.hypeT = r.r(.05f, .5f);
        n.lines = &l;
        look(n, at, 2.5f);
        c++;
      }
    if (c) noiseAt(SX_CHEER, at, (.30f * amt + .12f) * sat(.5f + c * .1f), r.r(.95f, 1.08f));
  }
  void gasp(vec3 at, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 15) {
        n.react = std::max(n.react, .55f);
        look(n, at, 2.5f);
        if (r.chance(.4f)) speak(n, l);
        c++;
      }
    if (c) noiseAt(SX_OOH, at, .16f + .02f * std::min(c, 8), r.r(.95f, 1.05f));
  }

  // ---- changes of heart ----
  // Back to the ordinary business of the day.
  void resume(Npc &n) {
    if (!n.vendor) leave(n);
    n.focus=n.focusId=-1;
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.t = n.a = n.b = 0;
    n.next = -1;
    n.stopT = r.r(12, 50);
    n.dread = 0;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.vendor) {
      n.mode = M_STAND;
      n.act = AC_VEND;
      n.handOff=n.handSide=0;
      return;
    }
    if (n.post >= 0) {
      n.mode = M_STAND;
      n.act = posts()[n.post].act;
      n.b = (float)(n.post % 3);
      return;
    }
    int l = n.link >= 0 && len(at(n.link).p + at(n.link).d * clampf(dot(n.p - at(n.link).p, at(n.link).d), 0, at(n.link).len) - n.p) < 6 ? n.link
                                                                                                                                         : net.find(n.p, 34);
    if (l < 0) {
      n.mode = M_STAND;
      n.home = n.goal = n.p;
      n.face = n.yaw;
      return;
    }
    if (dot(at(l).d, yawDir(n.yaw)) < 0) l = at(l).rev;
    n.link = l;
    n.mode = M_WALK;
    n.lat = clampf(dot(n.p - at(l).p, side(at(l).d)), at(l).lo, at(l).hi);
  }
  void startle(Npc &n, vec3 at, float k) {
    n.react = std::max(n.react, k);
    look(n, at, 1.8f);
  }
  // Runs from a place for t seconds; the timid duck where they are when it is close.
  void flee(int i, vec3 from, float t) {
    Npc &n = npc[i];
    if (!up(n) || n.puppet) return;
    n.dread = 0;
    n.from = from;
    if (n.mode == M_FLEE || n.mode == M_COWER) {
      n.fuss = std::max(n.fuss, n.t + t * .7f);
      return;
    }
    bool sat_ = n.mode == M_SIT;
    part(i);
    if (!n.vendor) leave(n);
    if (sat_) unseat(n);
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= ~KT_UMBRELLA;
    n.t = n.a = 0;
    n.fuss = t * r.r(.8f, 1.3f);
    n.next = -1;
    n.think = 0;
    if (len(n.p - from) < 13 && n.guts < .26f && !(n.kit & KT_PRAM)) {
      n.mode = M_COWER;
      n.fuss = t * r.r(.5f, .9f);
      return;
    }
    n.mode = M_FLEE;
    int l = net.find(n.p, 30);
    if (l >= 0) n.link = l;
    if (n.link >= 0) {
      const auto &q = at(n.link);
      if (dot(q.d, n.p - from) < 0) n.link = q.rev;
      n.lat = clampf(dot(n.p - at(n.link).p, side(at(n.link).d)), at(n.link).lo, at(n.link).hi);
    }
  }
  // Something frightening at `at`: everybody within R hears it and most of them run, the nearest first.
  void alarm(vec3 at, float R, const Lines &l, float t) {
    float best = 1e9f;
    int who = -1;
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (!up(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > R) continue;
      if (n.mode == M_FLEE || n.mode == M_COWER) {
        n.from = at;
        n.fuss = std::max(n.fuss, n.t + t * .5f);
        continue;
      }
      startle(n, at, d < R * .5f ? .9f : .5f);
      if (n.mode == M_FIGHT && r.chance(.5f)) continue;
      if (n.dread <= 0 && r.chance(1.1f - .7f * d / R)) {
        n.dread = r.r(.06f, .35f) + d * .012f;
        n.from = at;
        n.fuss = t;
        n.lines = &l;
        if (d < best) {
          best = d;
          who = i;
        }
      }
    }
    if (who >= 0 && fightT <= 0) {
      fightT = .8f;
      noiseAt(SX_SCREAM, npc[who].p, .5f, r.r(.92f, 1.12f));
    }
  }
  // Curious people come over, keep to their own pavement, and stand around it.
  void gather(vec3 at_, float R, float share, const Lines &l) {
    int c = 0;
    for (auto &n : folk()) c += n.on && n.mode == M_GAWK && len(n.eye - at_) < 6;
    for (int i = 0; i < NPC_N && c < 11; i++) {
      Npc &n = npc[i];
      if (!up(n) || upset(n) || n.mode == M_GAWK || n.vendor || n.post >= 0 || n.jog || n.puppet || n.link < 0 || n.want == 0 ||
          (n.mode == M_SIT && !r.chance(.3f)))
        continue;
      float d = len(n.p - at_);
      if (d > R || !r.chance(share)) continue;
      if (at(n.link).kind == WalkNet::CROSS) continue;
      const auto &q = at(n.link);
      float s = dot(at_ - q.p, q.d) + r.r(-3.2f, 3.2f), o = dot(at_ - q.p, side(q.d)), e = clampf(o, q.lo, q.hi);
      if (s < -9 || s > q.len + 9) continue;
      s = clampf(s, .5f, q.len - .5f);
      e = clampf(e - sgn(e) * r.r(0, 1.3f), q.lo, q.hi);
      vec3 g = q.p + q.d * s + side(q.d) * e, u = flat(g - at_);
      float m = len(u);
      if (m < 2.6f) g += (m > .1f ? u / m : q.d) * (2.6f - m);
      if (crowded(g, .55f, i)) continue;
      if (n.mode == M_SIT) unseat(n);
      part(i);
      leave(n);
      n.mode = M_GAWK;
      n.goal = g;
      n.goal.y = n.p.y;
      n.t = 0;
      n.fuss = r.r(9, 24);
      n.act = r.chance(.22f) ? AC_PHOTO : r.chance(.18f) ? AC_COPS : AC_NONE;
      n.hold = HD_NONE;
      n.lines = &l;
      look(n, at_, n.fuss);
      c++;
    }
  }
  // How many people within r metres of p can see what goes on there.
  int witness(vec3 p, float r_) const {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !n.puppet && n.mode != M_COWER && len(n.p - p) < r_ && W.clear(n.p + vec3{0, 1.6f, 0}, p + vec3{0, 1.2f, 0})) c++;
    return c;
  }
  void clearReports() {
    calls.clear();
    calling = 0;
    for (auto &n : folk()) {
      if (!n.on) continue;
      if (n.mode == M_ACT && n.act == AC_COPS) n.act = AC_CALL;
      // An ejected driver can still be getting up, or chasing a car from the previous game.
      n.by = DR_NONE;
      n.car = -1;
      if (n.mode == M_CHASE) resume(n);
    }
  }
  // Somebody saw it, and somebody has a telephone.
  void report(vec3 at, float R, float share, int by = DR_PLAYER) {
    if (calling > 0) return;
    for (int k = 0, i0 = r.i(NPC_N); k < NPC_N; k++) {
      int i = (i0 + k) % NPC_N;
      Npc &n = npc[i];
      if (!up(n) || n.puppet || n.vendor || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_SIT || n.look.hold || n.kit) continue;
      float d = len(n.p - at);
      if (d > R || d < 5 || !r.chance(share) || !W.clear(n.p + vec3{0, 1.6f, 0}, at + vec3{0, 1.2f, 0})) continue;
      part(i);
      leave(n);
      n.mode = M_ACT;
      n.act = AC_COPS;
      n.report = {at, gTime, by};
      n.t = r.r(6, 9);
      n.face = toYaw(at - n.p);
      n.eye = at;
      n.eyeT = n.t;
      n.goal = n.p;
      n.from = at;
      calling = 12;
      return;
    }
  }

  // ---- what just happened ----
  void hear(float dt, bool bailed) {
    if (bailed && !wasBailed) gasp(me, L_GASP);
    wasBailed = bailed;
    calling -= dt;
    for (const Event &e : gEvents.last) switch (e.type) {
        case EV_PROP:
          if(e.who>=0 && e.who<(int)W.props.size()){
            int k=W.props[e.who].kind;
            if(k==PR_HOTDOG||k==PR_CART)seenVer=-1;
          }
          break;
        case EV_SHOT:
          alarm(e.p, 44, L_GUN, 11);
          if (e.by == 0) report(e.p, 60, .3f);
          break;
        case EV_EXPLODE:
          for (int i = 0; i < NPC_N; i++)
            if (npc[i].on) {
              vec3 d = npc[i].p + vec3{0, .9f, 0} - e.p;
              float l = len(d);
              if (l < 9) {
                float k = 1 - l / 9;
                hit(i, npc[i].p + vec3{0, .8f, 0}, norm(d) * (3 + 11 * k) + vec3{0, 2 + 4 * k, 0}, k * 1.2f, e.by);
              }
            }
          alarm(e.p, 62, L_BOOM, 14);
          report(e.p, 90, .5f, e.by);
          break;
        case EV_COLLAPSE:
          alarm(e.p, 85, L_BOOM, 16);
          report(e.p, 120, .9f, e.by);
          break;
        case EV_WRECKED:
          gather(e.p, 30, .3f, L_LOOK);
          break;
        case EV_PUNCH:
          if (e.who >= 0 && e.who < PED_HERO) {
            brawl(e.p, e.who);
          }
          break;
        case EV_JACK:
          if (e.by == 0) {
            for (auto &n : folk())
              if (up(n) && len(n.p - e.p) < 16) startle(n, e.p, .5f);
            report(e.p, 45, .5f);
          }
          break;
        case EV_CRASH:
          if (e.mag > 4.5f) {
            bool first = true;
            for (auto &n : folk())
              if (up(n) && !upset(n)) {
                float d = len(n.p - e.p);
                if (d > 12 + e.mag * 1.4f) continue;
                startle(n, e.p, d < 9 ? .8f : .35f);
                if (first && d < 22 && r.chance(.3f)) {
                  speak(n, L_CRASH);
                  first = false;
                }
              }
            if (e.mag > 8 && gawkT <= 0) {
              gawkT = 5;
              gather(e.p, 26, .4f, L_LOOK);
              if (e.by == 0) report(e.p, 40, .25f);
            }
          }
          break;
        case EV_PED_HIT:
          struck(e);
          break;
        case EV_HORN: {
          int c = 0;
          for (auto &n : folk())
            if (up(n) && !upset(n) && len(n.p - e.p) < 9 && ++c < 5) {
              startle(n, e.p, len(n.p - e.p) < 5 ? .6f : .2f);
              if (n.link >= 0 && at(n.link).kind == WalkNet::CROSS && r.chance(.3f)) speak(n, L_HORN);
            }
          break;
        }
        case EV_TRICK:
          applaud(e.p, sat(e.mag / 4000.f + .35f), 30, L_STUNT);
          break;
        case EV_AIR:
          if (e.by == 0 && e.mag > .8f) applaud(e.p, sat(e.mag * .45f), 34, L_STUNT);
          break;
        case EV_BAIL:
          if (e.by == 0) gasp(e.p, L_GASP);
          break;
        case EV_SPLASH:
          gasp(e.p, L_SPLASH);
          if (e.mag > 3) gather(e.p, 30, .3f, L_SPLASH);
          break;
        case EV_WASTED:
          gather(e.p, 24, .4f, L_LOOK);
          break;
        default:
          break;
      }
    gawkT -= dt;
  }
  // A fight breaks out: some leave, some watch, somebody always knows better.
  void brawl(vec3 at, int victim) {
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (i == victim || !up(n) || upset(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > 13) continue;
      startle(n, at, d < 5 ? .7f : .3f);
      if (fightT > 0) continue;
      if (n.guts < .34f && d < 9) {
        n.dread = r.r(.1f, .6f);
        n.from = at;
        n.fuss = 7;
        n.lines = &L_FLEE;
      } else if (r.chance(.25f))
        speak(n, L_FIGHT);
    }
    if (fightT <= 0) {
      fightT = 3;
      gather(at, 14, .45f, L_FIGHT);
      report(at, 40, .4f);
      noiseAt(SX_OOH, at, .22f, r.r(.95f, 1.05f));
    }
  }
  // A vehicle ran into somebody.
  void struck(const Event &e) {
    if (e.who < 0 || e.who >= NPC_N) {
      if (e.by != 0) gather(e.p, 22, .4f, L_LOOK);
      return;
    }
    Npc &n = npc[e.who];
    if (!n.on || gTime - hitT[e.who] < .03f) return;
    const Vehicle *c = nullptr;
    float bd = 6;
    for (auto &q : cars.v)
      if (q.on && len(q.v) > .7f) {
        vec3 l = q.local(n.p);
        float d = len(vec3{std::max(0.f, fabsf(l.x) - q.s().half.x), 0, std::max(0.f, fabsf(l.z) - q.s().half.z)});
        if (d < bd) {
          bd = d;
          c = &q;
        }
      }
    if (!c || n.rag >= 0) return;
    vec3 cv = flat(c->v), out = flat(n.p - c->p);
    out = norm(out - norm(cv) * dot(out, norm(cv)) * .4f);
    if (e.mag < 2.4f) {
      n.slide = out * (1.2f + e.mag * .5f);
      n.stun = .5f;
      n.react = 1;
      speak(n, L_DODGE);
      shout(n, .3f);
      if (!upset(n)) {
        n.dread = .4f;
        n.from = c->p;
        n.fuss = 4;
      }
      return;
    }
    float v = std::min(len(cv), 24.f);
    hit(e.who, n.p + vec3{0, .7f + r.r(-.2f, .2f), 0}, cv * .85f + out * (1 + v * .10f) + vec3{0, 1.2f + v * .13f, 0}, sat((v - 4) / 13) * r.r(.8f, 1.2f), c->driver, v);
    n.by = c->driver == DR_PLAYER ? 0 : c->driver;
    for (auto &m : folk())
      if (up(m) && !upset(m) && len(m.p - n.p) < 20) startle(m, n.p, .8f);
    noiseAt(SX_OOH, n.p, .3f, r.r(.9f, 1.05f));
    gather(n.p, 26, .5f, L_LOOK);
    if (c->driver == DR_PLAYER) report(n.p, 60, .7f);
  }

  // ---- being hit ----
  // A free ragdoll. When all are taken, whoever has been lying still the longest, best out of sight, goes on lying there without one.
  int limp(int i) {
    for (int k = 0; k < RAG_N; k++)
      if (ragOf[k] < 0) {
        ragOf[k] = i;
        return k;
      }
    int b = -1;
    float bs = -1;
    for (int k = 0; k < RAG_N; k++) {
      const Npc &n = npc[ragOf[k]];
      float s = rag[k].t + rag[k].still * 3 + (n.hp <= 0 ? 4 : 0) + (seen(n.p) ? 0 : 30) + len(n.p - me) * .1f;
      if (rag[k].upT >= 0) s += 6;
      if (s > bs) {
        bs = s;
        b = k;
      }
    }
    Npc &o = npc[ragOf[b]];
    vec3 u = flat(rag[b].p[J_NECK] - rag[b].p[J_PELVIS]);
    if (rag[b].upT >= 0) {
      o.p = rag[b].foot;
      o.yaw = rag[b].yaw;
      o.rag = -1;
      o.v = {0, 0, 0};
      resume(o);
    } else {
      o.yaw = toYaw(u) + PI;
      o.rag = -1;
      o.mode = M_DOWN;
      o.downT = 6;
    }
    ragOf[b] = i;
    return b;
  }
  // A blow at a point, dv is the change of speed it gives, dmg how much of him it takes (1 is all). Light ones stagger, harder ones floor him.
  void hit(int i, vec3 at_, vec3 dv, float dmg, int by = DR_PLAYER, float speed = 0, float impactDmg = -1) {
    if (i >= NPC_N) {
      lawHit(i, at_, dv, dmg);
      return;
    }
    Npc &n = npc[i];
    if (!n.on) return;
    hitT[i] = gTime;
    n.hp -= dmg;
    n.by = by;
    float k = len(dv);
    vec3 from = n.p - norm(flat(dv)) * 1.2f;
    if (n.rag >= 0) {
      if (rag[n.rag].upT >= 0) {
        Skel s = rag[n.rag].skel(n.look);
        rag[n.rag].start(s, {0, 0, 0});
      }
      rag[n.rag].hit(at_, dv);
      rag[n.rag].vcut = n.gone;
      if (n.hp <= 0 && !n.gored) {
        n.gored = true;
        under::goreSever(i, impactDmg >= 0 ? impactDmg : dmg, at_, dv, by, speed);
      } else if (n.hp <= 0) under::fxBlood(at_, norm(dv + vec3{0, .6f, 0}), clampf(4 + len(dv) * .5f, 4, 10));
      return;
    }
    if (n.mode == M_DOWN && n.hp > 0) return;
    bool sat_ = n.mode == M_SIT;
    if (k < 0.7f && n.hp > 0) {
      if (sat_) unseat(n);
      n.slide = flat(dv) * 1.1f;
      n.stun = .42f;
      n.react = 1;
      speak(n, n.mode == M_FIGHT ? L_ANGRY : L_HURT, true);
      shout(n, .3f);
      if (n.mode != M_FIGHT) provoke(i, from);
      return;
    }
    Skel s = sat_                ? walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, n.look, n.id)
             : n.mode == M_DIVE  ? clipSkel(n.p, n.yaw, CL_ROLL, n.a, n.look)
             : n.mode == M_COWER ? clipSkel(n.p, n.yaw, CL_COWER, .3f, n.look)
             : n.mode == M_DOWN  ? clipSkel(n.p, n.yaw, CL_FALLEN, .5f, n.look)
                                 : walkSkel(n.p, n.yaw, n.phase, n.sp, 1, 0, false, n.look, n.id);
    part(i);
    if (!n.vendor) leave(n);
    int q = limp(i);
    n.rag = q;
    n.mood = n.mode == M_FIGHT || n.guts > .74f;
    n.mode = M_WALK;
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= KT_LEFT | KT_DOG;
    n.stun = n.dread = n.downT = 0;
    n.cheer = n.clap = n.cheerPose = n.clapPose = 0;
    n.from = from;
    rag[q].start(s, n.v);
    rag[q].hit(at_, dv);
    if (n.hp <= 0 && !n.gored) {
      n.gored = true;
      under::goreSever(i, impactDmg >= 0 ? impactDmg : dmg, at_, dv, by, speed);
    } else if (n.hp <= 0) under::fxBlood(at_, norm(dv + vec3{0, .6f, 0}), clampf(4 + len(dv) * .5f, 4, 10));
    rag[q].vcut = n.gone;
    shout(n, .45f);
    if (n.hp > 0) speak(n, L_HURT, true);
  }
  // Hit, and still standing: some have had enough of this town.
  void provoke(int i, vec3 from) {
    Npc &n = npc[i];
    if (n.puppet) return;
    bool armed = hero.weapon >= WP_PISTOL;
    if (n.guts > (armed ? .97f : .62f) && !(n.kit & (KT_PRAM | KT_DOG)) && hero.veh < 0) {
      part(i);
      if (!n.vendor) leave(n);
      n.mode = M_FIGHT;
      n.t = 0;
      n.a = 9;
      n.b = 0;
      n.kit &= ~KT_UMBRELLA;
      n.hold = HD_NONE;
      n.fuss = r.r(12, 26);
      n.next = -1;
      speak(n, L_ANGRY, true);
    } else {
      n.dread = .35f;
      n.from = from;
      n.fuss = 9;
      n.lines = &L_FLEE;
    }
  }
  // What the owner has to say depends on what he has just lost.
  static const Lines &robbed(int car) {
    const int k = car >= 0 ? cars.v[car].kind : 0;
    return twoWheeler(k) ? L_JACKBIKE : coachBus(k) ? L_JACKBUS : workTruck(k) || k == VK_VAN ? L_JACKTRUCK : k == VK_POLICE ? L_JACKCOP : L_JACKED;
  }
  // Puts somebody on the ground here who was somewhere else until now: a driver pulled out of his car. from: his pose this instant; car: what he fell out of.
  int eject(vec3 p, float yaw, const Look &k, const Skel *from = nullptr, vec3 v = {0, 0, 0}, int car = -1) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80) + (npc[q].want == 0 ? -200 : 0);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = p;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = r.f();
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    hit(i, p + vec3{0, 1.1f, 0}, yawDir(yaw) * 2.6f + vec3{0, .4f, 0}, .05f);
    n.car = car;
    n.mood = false;
    n.sayT = 0;
    speak(n, robbed(car), true);
    if (from && n.rag >= 0) rag[n.rag].start(*from, v, {0, 0, 0}, car);
    return i;
  }
  // A driver gets out of his car by himself and stands at p. mood 0: he is angry and has a word with the player, 1: he runs for it. Returns his slot or -1.
  int stepOut(vec3 p, float yaw, const Look &k, int mood) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = n.was = p;
    n.gy = p.y;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = mood ? .2f : r.r(.5f, 1);
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    if (mood) {
      n.dread = .15f;
      n.from = me;
      n.fuss = r.r(7, 12);
      n.lines = &L_FLEE;
    } else if (n.guts > .72f && hero.veh < 0 && hero.weapon < WP_PISTOL) {
      n.mode = M_FIGHT;
      n.a = 9;
      n.fuss = r.r(8, 15);
      speak(n, L_ANGRY, true);
    } else {
      n.mode = M_ACT;
      n.act = AC_REST;
      n.goal = p;
      n.face = yaw;
      n.fuss = r.r(5, 9);
      look(n, me + vec3{0, 1, 0}, 6);
      speak(n, L_ANGRY, true);
      shout(n, .4f);
    }
    return i;
  }
  // For the police and the missions: somebody who does only what the caller says. The caller writes p, v, yaw, pose, a and b each tick; walking, falling over
  // and drawing are done here.
  int hire(const Look &k, vec3 p, float yaw) {
    int i = slot();
    if (i < 0)
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].on && npc[q].rag < 0 && !npc[q].puppet && len(npc[q].p - me) > 25 && !seen(npc[q].p)) {
          drop(q);
          i = q;
          break;
        }
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = n.puppet = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.lk = gWardrobe.put(k);
    n.p = p;
    n.yaw = yaw;
    n.mode = M_PUPPET;
    return i;
  }
  void release(int i) {
    Npc &n = npc[i];
    n.puppet = false;
    n.link = net.find(n.p, 34);
    n.guts = r.f();
    if (n.mode == M_PUPPET) resume(n);
  }
  // ---- one person, one tick ----
  static float kerbSide(const WalkNet::Link &l) { return l.hi > -l.lo ? -1.f : 1.f; }  // which hand the road is on: 1 right, -1 left
  void unseat(Npc &n) {
    vec3 f = yawDir(n.yaw) * (n.b < 0 ? -.55f : .55f);
    n.p += f;
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .2f).y;
    n.a = n.b = 0;
  }
  void sit(Npc &n, const Site &s) {
    n.mode = M_SIT;
    n.p = s.p;
    n.yaw = n.face = s.yaw;
    n.a = 0;
    n.b = s.kind == ST_PICNIC ? -1.f : 0.f;
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
  }
  bool aimedAt(const Npc &n) const {
    if (hero.aim < .6f || hero.weapon < WP_PISTOL || hero.veh >= 0) return false;
    vec3 d = n.p + vec3{0, 1.1f, 0} - (me + vec3{0, 1.5f, 0});
    float L = len(d);
    return L < 13 && dot(d / std::max(L, .1f), norm(hero.look)) > cosf(std::min(.5f, .45f / std::max(L, .8f) + .05f));
  }

  // Cars that are about to go through somebody: he throws himself aside at the last moment, or steps back in time.
  void threats(float dt) {
    return;  // carmageddon: no dodge, peds stand in the road and get mown down
    for (auto &c : cars.v) {
      float v = len(flat(c.v));
      if (!c.on || v < 2.4f || len(c.p - me) > 95) continue;
      vec3 f = flat(c.v) / v, rt = side(f);
      const float hx = c.s().half.x, w = c.s().half.z + .38f;
      const bool wild = c.driver == DR_PLAYER || c.driver == DR_NONE || c.driver == DR_RACER || c.driver == DR_COP;
      for (int i = 0; i < NPC_N; i++) {
        Npc &n = npc[i];
        if (!up(n) || fabsf(n.p.y - c.p.y) > 2.5f) continue;
        vec3 d = flat(n.p - c.p);
        float ah = dot(d, f) - hx, o = dot(d, rt);
        if (ah < -.6f || ah > v * 1.5f + 2 || fabsf(o) > w + 2.2f) continue;
        float t = std::max(0.f, ah) / v;
        const bool on = fabsf(o) < w;
        if (!wild && (!on || t > .45f)) continue;
        if (n.mode == M_SIT && t > .5f) {
          startle(n, c.p, .8f);
          continue;
        }
        if (on && t < .62f + .18f * n.guts && v > 3.6f && !(n.kit & KT_PRAM)) {
          if (n.stun > 0 || (n.id * 7 + (int)c.gen) % 11 == 0) continue;
          float s = fabsf(o) > .1f ? sgn(o) : n.id & 1 ? 1.f : -1.f;
          vec3 a = n.p + vec3{0, .8f, 0};
          if (W.ray(a, rt * s, 2.4f, true) < 2.2f && W.ray(a, rt * -s, 2.6f, true) > 2.5f && fabsf(o) < .6f) s = -s;
          if (n.mode == M_SIT) unseat(n);
          part(i);
          if (!n.vendor) leave(n);
          n.mode = M_DIVE;
          n.a = 0;
          n.t = 0;
          n.dir = norm(rt * s + f * .25f);
          n.yaw = toYaw(n.dir);
          n.from = c.p;
          n.hold = HD_NONE;
          n.kit &= KT_LEFT | KT_DOG;
          n.act = AC_NONE;
          n.slide = n.dir * 1.2f;
          speak(n, L_DODGE, true);
          shout(n, .4f);
          if (c.driver == DR_PLAYER) gEvents.push(EV_PED_SCARED, n.p, v, i, 0);
        } else if (wild && t < 1.5f && n.cool <= 0 && len(c.v) > 4) {
          vec3 out = rt * (fabsf(o) > .1f ? sgn(o) : 1.f);
          n.cool = 1.6f;
          n.react = std::max(n.react, .9f);
          look(n, c.p, 2);
          if (n.mode == M_SIT) continue;
          if (W.ray(n.p + vec3{0, .8f, 0}, out, 1.6f, true) > 1.3f && W.ground(n.p.x + out.x, n.p.z + out.z, n.p.y + .4f).y > n.p.y - .4f)
            n.slide = out * clampf((w + .9f - fabsf(o)) * 3.4f, 1.f, 5.5f);
          if (r.chance(.5f)) speak(n, L_DODGE);
          if (r.chance(.4f)) shout(n, .3f);
          if (c.p.y > n.p.y - .05f && r.chance(.6f)) {
            n.dread = .5f;
            n.from = c.p;
            n.fuss = 5;
            n.lines = &L_DODGE;
          }
        }
      }
    }
    (void)dt;
  }
  // Conversations are attached to a live pair. Match both generation IDs
  // again before speaking so replacement walkers never inherit a reply.
  static bool canChat(const Npc &n){
    return up(n)&&!upset(n)&&!n.puppet&&n.dread<=0&&n.stun<=0&&n.cool<=0&&
           n.hold!=HD_CALL&&(n.hold!=HD_CAMERA||n.act==AC_CROWD)&&n.hold!=HD_TEXT&&n.hold!=HD_CASCADE;
  }
  static bool paired(const Npc &a,const Npc &b,int i,int j){
    return canChat(a)&&canChat(b)&&len2(a.p-b.p)<7.84f&&
           ((a.mate==j&&b.mate==i)||(a.mode==M_SIT&&b.mode==M_SIT&&(a.pal==j||b.pal==i))||
            (a.act==AC_CROWD&&b.act==AC_CROWD&&a.pal==j&&b.pal==i)||
            (a.mode==M_ACT&&b.mode==M_ACT&&a.act==AC_MEET&&b.act==AC_MEET&&
             a.focus==j&&b.focus==i&&a.focusId==b.id&&b.focusId==a.id));
  }
  bool exchange(){
    if(reply.line){
      Reply q=reply;
      if(gTime<q.after)return true;
      reply=Reply{};
      Npc &a=npc[q.a],&b=npc[q.b];
      if(a.id==q.idA&&b.id==q.idB&&paired(a,b,q.a,q.b)&&len2(b.p-me)<17*17&&a.say==q.line->ask){
        speak(b,Lines{&q.line->answer,1});
        look(a,b.p,1.52f);look(b,a.p,1.04f);
        hushT=std::max(hushT,b.sayT+.63f);
        return true;
      }
    }
    if(hushT>0||spd>6||hero.dead||hero.heat>0||r.f()>.57f)return false;
    int first=-1,second=-1;float best=13*13;
    for(int i=0;i<NPC_N;i++){
      const Npc &a=npc[i];
      if(!a.on||a.sayT>0)continue;
      int j=a.mate>=0?a.mate:a.act==AC_MEET?a.focus:(a.mode==M_SIT||a.act==AC_CROWD?a.pal:-1);
      if(j<0||j>=NPC_N||npc[j].sayT>0||!paired(a,npc[j],i,j))continue;
      float d=len2(me-a.p);
      if(d<best){best=d;first=i;second=j;}
    }
    if(first<0)return false;
    Npc &a=npc[first],&b=npc[second];
    for(int k=0;k<8;k++){
      const auto &line=k==0&&r.chance(.58f)?localTalk[districtAt(a.p)]:
        gEnv.rain>.3f && r.chance(.35f)?wetTalk[r.i(int(std::size(wetTalk)))]:offDuty[r.i(int(std::size(offDuty)))];
      if(std::find(std::begin(heard),std::end(heard),line.ask)!=std::end(heard))continue;
      speak(a,Lines{&line.ask,1});
      if(a.sayT<=0)return false;
      reply={first,second,a.id,b.id,gTime+a.sayT+.18f,&line};
      look(a,b.p,1.64f);look(b,a.p,1.9f);
      hushT=a.sayT+.52f;
      return true;
    }
    return false;
  }
  // There are two approach points, but one server. Keep the centre
  // free for the player and do not send a customer through them.
  bool counterReady(const Site &counter) const {
    if(len2(counter.p-me)<2.89f||carAt(counter.p,.41f)>=0)return false;
    for(const Site &q:sites)if(q.kind==ST_COUNTER&&q.who>=0&&len2(q.p-counter.p)<6.25f)return false;
    return true;
  }
  static bool crosses(vec3 start,vec3 finish,vec3 p,float radius){
    vec3 travel=finish-start;
    float t=sat(dot(travel,p-start)/std::max(.0001f,len2(travel)));
    return len2(start+travel*t-p)<radius*radius;
  }
  static bool shortWalk(vec3 start,vec3 finish){
    if(fabsf(finish.y-start.y)>.085f||!W.clear(start+vec3{0,.74f,0},finish+vec3{0,.74f,0}))return false;
    for(int p=1;p<8;p++){
      vec3 q=lerpM(start,finish,p*.125f);
      if(fabsf(W.ground(q.x,q.z,q.y+.24f).y-finish.y)>.08f)return false;
    }
    return true;
  }
  void present(Npc &vendor,vec3 to) {
    vendor.handOff=StreetHands::duration;
    vendor.handSide=clampf(dot(side(yawDir(vendor.face)),to-vendor.home),-1.f,1.f);
  }
  // An occasional passer-by stops at a performance or crosses the short
  // last metre to an open counter. No new population and no road crossings.
  void windowTrade(){
    if(tick%72!=0)return;
    for(auto &vendor:folk()){
      if(!vendor.on||vendor.mode!=M_STAND||(!up(vendor)||vendor.stun>0||vendor.dread>0)||len2(vendor.p-me)>42*42)continue;
      bool show=vendor.act==AC_CASCADE;
      if(!show&&!vendor.vendor)continue;
      if(show) {
        if(!r.chance(.63f))continue;
        int watching=0;
        for(auto &a:folk())if(a.on&&a.act==AC_CROWD&&len2(a.goal-vendor.p)<20)++watching;
        if(watching>=4)continue;
      }
      Site *counter=nullptr;
      if(!show){
        if(vendor.handOff>0||len2(vendor.p-vendor.home)>.095f)continue;
        for(auto &s:sites)if(s.kind==ST_COUNTER&&len2(s.p-vendor.home)<9&&s.who<0&&s.cool<=0&&counterReady(s)) {
          if(!counter||((tick/72+vendor.id)&1))counter=&s;
        }
        if(!counter)continue;
      }
      vec3 goal=counter?counter->p:vendor.p+yawDir(vendor.yaw+r.r(-.81f,.81f))*r.r(2.2f,3.8f);
      if(!stand(goal)||fabsf(goal.y-vendor.p.y)>.07f||carAt(goal,.4f)>=0||crowded(goal,.89f)||len2(me-goal)<3.24f)continue;
      int picked=-1;float best=9*9;
      for(int i=0;i<NPC_N;i++){
        Npc &a=npc[i];
        if(!a.on||a.mode!=M_WALK||a.link<0||a.jog||a.mate>=0||a.site>=0||a.post>=0||a.limp>0||
            a.vendor||a.look.hold||(a.kit&~KT_UMBRELLA)||(a.hold&&a.hold!=HD_RAIN)||a.stopT>30||StreetCast::occupied(a.look)||!canChat(a))continue;
        int kind=at(a.link).kind;
        if(kind==WalkNet::CROSS||kind==WalkNet::DRIVE)continue;
        vec3 delta=goal-a.p;float d=len2(delta);
        if(d>best||fabsf(delta.y)>.085f||dot(delta,a.dir)<-1.6f)continue;
        if(crosses(a.p,goal,me,.74f)||(show&&crosses(a.p,goal,vendor.p,.98f)))continue;
        if(shortWalk(a.p,goal)){picked=i;best=d;}
      }
      if(picked<0)continue;
      Npc &c=npc[picked];
      if(counter){
        c.site=int(counter-sites.data());counter->who=picked;c.brew=counter->brew;
      }
      c.pal=-1;c.hold=HD_NONE;
      c.act=show?AC_CROWD:AC_BUY;c.mode=M_GO;c.goal=goal;c.face=toYaw(vendor.p-goal);
      c.fuss=show?r.r(5,11):r.r(4.5f,7);c.t=c.think=0;c.slow=1;
    }
  }
  // A short-lived stop belongs to a real civilian. A camera operator or
  // conversation partner remembers the generation as well as the slot.
  static bool stopped(const Npc &n) {
    return n.on && (n.mode==M_GO||n.mode==M_ACT) && up(n) && !n.puppet && !n.lured;
  }
  bool freeWalker(const Npc &n,bool allowShelter=false) const {
    if(!n.on || n.mode!=M_WALK || n.link<0 || n.jog || n.mate>=0 || n.post>=0 || n.site>=0 ||
       n.vendor || n.look.scale<.88f || n.look.age>.69f || n.look.hold || n.limp>0 || n.lured ||
       n.sayT>0 || n.cheer>0 || n.want<=0 || n.nextStop>gTime || (n.kit && (!allowShelter||n.kit!=KT_UMBRELLA)) || n.look.bag>1 ||
       (n.hold && n.hold!=HD_RAIN) || StreetCast::occupied(n.look) || !canChat(n))return false;
    const auto &l=at(n.link);
    float d=dot(n.p-l.p,l.d);
    return l.kind!=WalkNet::CROSS && l.kind!=WalkNet::DRIVE && d>2.7f && d<l.len-2.7f;
  }
  static void faceStop(Npc &a,int act,vec3 p,float yaw,float seconds,int focus=-1,int id=-1) {
    a.mode=M_GO;a.act=act;a.goal=p;a.face=yaw;a.fuss=seconds;
    a.think=a.t=a.a=a.b=0;a.slow=1;a.next=-1;a.hold=HD_NONE;
    a.focus=focus;a.focusId=id;
    a.nextStop=gTime+seconds+39;
  }
  // Score open, same-level pavement in the direction of travel. Never
  // materialise actors in view. Only the initial population may use settle.
  void sidewalk(bool fresh) {
    if(hero.dead||hero.busted||hero.heat>0||spd>9||hero.veh>=0||nearWalk.empty())return;
    if(hero.mode!=PM_FOOT && hero.mode!=PM_BOARD)return;
    const vec3 u{0,1,0},view=norm(flat(hero.look));
    auto bias=[&](vec3 p){
      vec3 rel=p-me;
      float d=len(rel);
      return fabsf(d-14.f)+27.f*(1-dot(view,rel)/std::max(1.f,d));
    };
    auto safe=[&](vec3 p,float radius,int skip=-1){
      vec3 q=p;
      return !crowded(p,radius,skip) && carAt(p,.55f)<0 && stand(q) && len2(q-p)<.075f*.075f;
    };
    // Dense markets support multiple small audiences. Workshops have
    // fewer performers, leaving more room for commuters and conversations.
    static constexpr int crowdLimit[]={2,3,3,2,2,2,2,2,3,2,1,2,2,3};
    static_assert(std::size(crowdLimit)==DS_COUNT);
    const int limit=crowdLimit[districtAt(me)];
    int seenActs[4]={},playing=0,meeting=0;
    for(auto &a:folk())if(stopped(a)){
      if(sideAct(a.act)&&len2(a.goal-me)<43*43){++seenActs[a.act-AC_RIBBON];++playing;}
      if(a.act==AC_MEET&&len2(a.goal-me)<31*31)++meeting;
    }
    // A show gets one or two companions. A projected map is shared with one
    // person, who checks the route and points down the pavement in reply.
    auto gather=[&](int owner){
      Npc &a=npc[owner];
      int visitors=0;
      for(auto &q:folk())if(stopped(q)&&q.focus==owner&&q.focusId==a.id&&q.act==AC_FILM)++visitors;
      bool map=a.act==AC_CHART;
      if(visitors>=(map?1:2)||(!fresh&&a.fuss-a.t<5))return;
      const auto &l=at(a.link);
      const vec3 f=yawDir(a.face);
      for(float z:{1.f,-1.f}){
        vec3 p=a.goal+f*(map?.92f:1.36f)+l.d*(z*(map?.66f:1.42f));
        float distance=dot(p-l.p,l.d);
        if(distance<1.6f||distance>l.len-1.6f||len2(p-me)<8||!safe(p,.70f)||!shortWalk(a.goal,p))continue;
        float yaw=toYaw(a.goal-p);
        if(fresh){
          if(tally()+2>=std::min(wantIn,79.f))return;
          int i=settle(p,yaw,M_ACT,AC_FILM);
          if(i<0)return;
          auto &q=npc[i];
          q.gy=p.y;q.link=a.link;q.focus=owner;q.focusId=a.id;
          q.look=companion(districtAt(p));q.look.hold=q.look.bag=0;
          q.lk=gWardrobe.put(q.look);
          q.fuss=r.r(7,14);q.nextStop=gTime+45;
          return;
        }
        int pick=-1;
        float best=6.f*6.f;
        for(int i=0;i<NPC_N;i++){
          auto &n=npc[i];
          float d=len2(p-n.p);
          if(d>=best||!freeWalker(n,true)||(n.link!=a.link&&n.link!=l.rev)||dot(p-n.p,n.dir)<-1.2f)continue;
          if(crosses(n.p,p,me,.85f)||crosses(n.p,p,a.goal,.95f)||!shortWalk(n.p,p))continue;
          best=d;pick=i;
        }
        if(pick>=0){
          auto &q=npc[pick];
          faceStop(q,AC_FILM,p,yaw,r.r(6,12),owner,a.id);
          look(q,a.p,1.35f);
          return;
        }
      }
    };
    if(!fresh)for(int i=0;i<NPC_N;i++){
      auto &a=npc[i];
      if(!stopped(a)||!sideAct(a.act)||a.mode!=M_ACT||a.link<0||len2(a.p-me)>33*33)continue;
      gather(i);
      // A passer-by can notice the spectacle without stopping or unfolding
      // an umbrella. Keep couples talking and never distract at crossings.
      for(auto &b:folk())if(b.on && b.mode==M_WALK && b.mate<0 && !b.puppet &&
          b.link>=0 && (b.link==a.link||b.link==at(a.link).rev) && b.eyeT<=0 &&
          ((tick/48+b.id)%4)==0 && len2(a.p-b.p)<39 && dot(a.p-b.p,b.dir)>.5f)
        look(b,a.p,1.3f);
    }
    // Choose the next local act from the district's specialties, filling in
    // missing beats first. A group counts against the ordinary crowd limit.
    auto kind=[&](vec3 p){
      static constexpr int local[]={AC_CHART,AC_FAN,AC_RIBBON,AC_MITTS,AC_MITTS,AC_CHART,AC_FAN,
                                    AC_CHART,AC_RIBBON,AC_CHART,AC_MITTS,AC_RIBBON,AC_FAN,AC_MITTS};
      static_assert(std::size(local)==DS_COUNT);
      int pref=local[districtAt(p)]-AC_RIBBON;
      if(!seenActs[pref]&&r.chance(.69f))return pref;
      int k=r.i(4);
      for(int q=0;q<4;q++,k=(k+1)%4)if(!seenActs[k])return k;
      return pref;
    };
    for(int pass=0;pass<(fresh?limit:1)&&playing<limit;++pass) {
      if(fresh&&tally()+3>=std::min(wantIn,79.f))break;
      struct Spot {int link,who;vec3 p;float angle,score;};
      Spot best{-1,-1,{},0,1e6f};
      auto tryAt=[&](int link,float along,float side_,int i){
        const auto &l=at(link);
        if(along<3.6f||along>l.len-3.6f||l.kind==WalkNet::CROSS||l.kind==WalkNet::DRIVE)return;
        vec3 across=side(l.d)*side_;
        vec3 p=l.p+l.d*along+across*1.03f;
        float d=len2(me-p);
        if(d<6*6 || d>37*37 || fabsf(p.y-me.y)>3.7f)return;
        float score=bias(p);
        if(score>=best.score)return;
        for(auto &a:folk())if(a.on){
          if(stopped(a)&&sideAct(a.act)&&len2(p-a.goal)<18*18)return;
          if((a.vendor||a.post>=0)&&len2(a.p-p)<(a.act==AC_CASCADE?13*13:4*4))return;
        }
        for(auto &a:sites)if(a.kind==ST_COUNTER&&len2(a.p-p)<16)return;
        if(!safe(p,.85f,i))return;
        if(i>=0&&(crosses(npc[i].p,p,me,.95f)||!shortWalk(npc[i].p,p)))return;
        if(!W.clear(me+u*1.58f,p+u*1.26f))return;
        for(float z:{-1.f,1.f})
          if(!W.clear(p+u*1.18f,p+u*1.23f+l.d*(z*.95f)-across*.42f))return;
        float turn=dot(me-p,l.d)<0?-.41f:.41f;
        best={link,i,p,toYaw(l.d*turn-across),score};
      };
      if(fresh){
        for(const auto &q:nearWalk){
          float span=q.hi-q.lo;
          int count=1+int(span/5.6f);
          for(int k=0;k<count;k++){
            float pos=q.lo+span*((k+.5f)/count);
            for(float z:{-1.f,1.f})tryAt(q.link,pos,z,-1);
          }
        }
      } else {
        for(int i=0;i<NPC_N;i++){
          auto &a=npc[i];
          if(!freeWalker(a))continue;
          auto &l=at(a.link);
          float ahead=dot(a.p-l.p,l.d)+1.4f;
          tryAt(a.link,ahead,a.lat<0?-1.f:1.f,i);
        }
      }
      if(best.link<0)break;
      int k=kind(best.p),act=k+AC_RIBBON;
      if(fresh){
        int i=settle(best.p,best.angle,M_ACT,act);
        if(i<0)return;
        auto &a=npc[i];
        a.link=best.link;a.gy=best.p.y;
        auto role=act==AC_CHART?StreetCast::Analyst:act==AC_MITTS?StreetCast::Pit:StreetCast::Dancer;
        a.look=StreetCast::dress(role,r);
        a.look.bag=a.look.hold=0;
        a.lk=gWardrobe.put(a.look);
        a.hold=actHold(act);a.phone=1;
        a.fuss=r.r(19,35);a.nextStop=gTime+78;
        gather(i);
      } else {
        auto &a=npc[best.who];
        faceStop(a,act,best.p,best.angle,r.r(13,25));
      }
      ++playing;++seenActs[k];
    }
    if(fresh||meeting>=4||tick%144!=16)return;
    // Passing acquaintances recognise one another. Only use same-walk pairs
    // already approaching one another, and let either party break off first.
    int first=-1,second=-1;vec3 left,right;float rank=1e6f;
    for(int i=0;i<NPC_N;i++){
      auto &a=npc[i];
      if(!freeWalker(a,true)||len2(a.p-me)>28*28)continue;
      auto &l=at(a.link);
      for(int j=i+1;j<NPC_N;j++){
        auto &b=npc[j];
        if(b.link!=l.rev||!freeWalker(b,true))continue;
        float gap=dot(b.p-a.p,l.d);
        if(gap<2.1f||gap>5.85f||fabsf(a.lat+b.lat)>1.65f)continue;
        vec3 ctr=(a.p+b.p)*.5f;
        float score=bias(ctr);
        if(score>=rank||len2(me-ctr)<25)continue;
        vec3 edge=side(l.d);
        ctr+=edge*((dot(ctr-l.p,edge)>0?.84f:-.84f)-dot(ctr-l.p,edge));
        vec3 x=ctr-l.d*.71f,y=ctr+l.d*.71f;
        if(!safe(x,.7f,i)||!safe(y,.7f,j)||!shortWalk(a.p,x)||!shortWalk(b.p,y)||!shortWalk(x,y))continue;
        if(crosses(a.p,x,me,.72f)||crosses(b.p,y,me,.72f))continue;
        left=x;right=y;first=i;second=j;rank=score;
      }
    }
    if(first>=0){
      auto &a=npc[first],&b=npc[second];
      float seconds=r.r(6.5f,12);
      faceStop(a,AC_MEET,left,toYaw(right-left),seconds,second,b.id);
      faceStop(b,AC_MEET,right,toYaw(left-right),seconds,first,a.id);
      look(a,b.p,2);look(b,a.p,2);
    }
  }
  // Now and then somebody near the player says something that fits what he is doing.
  void chatter() {
    if (hushT > 0) return;
    hushT = r.r(1.6f, 4.2f);
    for (int k = 0, i0 = r.i(NPC_N); k < NPC_N; k++) {
      Npc &n = npc[(i0 + k) % NPC_N];
      if (!up(n) || upset(n) || n.sayT > 0 || n.puppet) continue;
      float d = len(n.p - me);
      if (d > 17) continue;
      if (d < 1.5f && spd < .3f && hero.veh < 0 && n.sp < .3f && !n.vendor) {
        speak(n, L_STARE);
        return;
      }
      if (d < 1.8f && spd > .5f && n.sp > .5f && hero.mode == PM_FOOT) {
        speak(n, L_THANKS);
        return;
      }
      const Lines *l = &L_WALK;
      const int kind = n.link >= 0 ? at(n.link).kind : WalkNet::SIDE, ds = districtAt(n.p);
      if (n.act == AC_COPS)
        l = &L_COPS;
      else if (n.hold == HD_CALL || n.hold == HD_BOOTH)
        l = &L_PHONE;
      else if (n.vendor)
        l = n.brew?&L_DRIFT:&L_VEND;
      else if (n.hold == HD_HAIL)
        l = &L_HAIL;
      else if (n.act == AC_BUY || n.hold == HD_EAT)
        l = &L_BUY;
      else if (n.hold == HD_PAPER)
        l = &L_PAPER;
      else if (n.act == AC_PHOTO)
        l = n.mode == M_GAWK ? &L_LOOK : &L_PIC;
      else if(n.act==AC_CASCADE||n.act==AC_CROWD||sideAct(n.act)||n.act==AC_FILM)continue;
      else if (n.act == AC_DANCE || n.act == AC_NOD)
        l = &L_DANCE;
      else if (n.fan && hero.mode == PM_BOARD)
        l = &L_WATCH;
      else if (n.mode == M_GAWK)
        l = &L_LOOK;
      else if ((n.mate >= 0 || (n.mode == M_SIT && n.pal >= 0)) && r.chance(.75f))
        l = &L_CHAT;
      else if (n.kit & KT_DOG)
        l = &L_DOG;
      else if (n.jog)
        l = &L_JOG;
      else if (n.tourist)
        l = kind == WalkNet::DECK ? &L_BRIDGE : &L_TOURIST;
      else if (gEnv.rain > .3f && r.chance(.5f))
        l = &L_RAIN;
      else if (n.slow == 0 && n.next >= 0 && at(n.next).kind == WalkNet::CROSS)
        l = &L_ROAD;
      else if (kind == WalkNet::DECK)
        l = &L_BRIDGE;
      else if (kind == WalkNet::TOWN)
        l = &L_MAINLAND;
      else if (kind == WalkNet::PATH || kind == WalkNet::DRIVE)
        l = &L_PARK;
      else if (gEnv.night() > .6f && r.chance(.4f))
        l = &L_NIGHT;
      else if (ds == DS_SPIRE_CORE && n.look.bag == 3)
        l = &L_BIZ;
      speak(n, *l);
      return;
    }
  }
  // Something to stop for: whatever is near on this pavement, or just a moment to himself.
  void pause(int i) {
    Npc &n = npc[i];
    n.stopT = r.r(7, 26);
    const auto &l = at(n.link);
    if (l.kind == WalkNet::CROSS || l.kind == WalkNet::DRIVE || n.jog || n.limp > 0 || (n.mate >= 0 && !n.lead)) return;
    float s = dot(n.p - l.p, l.d);
    if (l.kind != WalkNet::PATH && l.kind != WalkNet::PLAZA && (s < 5 || s > l.len - 5)) return;
    auto go = [&](vec3 g, float yaw, int act, float t) {
      n.mode = M_GO;
      n.goal = g;
      n.goal.y = n.p.y;
      n.face = yaw;
      n.act = act;
      n.fuss = t;
      n.t = 0;
      n.think = 0;
    };
    const bool alone = n.mate < 0, hands = !n.kit && !n.look.hold;
    const vec3 rt = side(l.d);
    if (alone && !(n.kit & (KT_PRAM | KT_DOG)))
      for (size_t k = 0; k < sites.size(); k++) {
        Site &q = sites[k];
        vec3 d = q.p - n.p;
        if (q.who >= 0 || q.cool > 0 || q.kind == ST_VEND || fabsf(d.x) > 8 || fabsf(d.z) > 8 || fabsf(d.y) > 1.2f || dot(d, l.d) < -1 || crowded(q.p, .5f, i))
          continue;
        float w = q.kind == ST_COUNTER  ? .5f
                  : q.kind == ST_BOOTH  ? .3f
                  : q.kind == ST_NEWS   ? .3f
                  : q.kind == ST_BUS    ? .25f
                  : q.kind == ST_PICNIC ? 0.f
                  : gEnv.rain > .3f     ? 0.f
                                        : .22f;
        if (n.kit && q.kind != ST_BUS) w = 0;
        if(q.kind==ST_COUNTER&&(n.look.hold||n.hold||StreetCast::occupied(n.look)||!counterReady(q)))w=0;
        if (!r.chance(w)) continue;
        if (q.kind == ST_COUNTER) {
          bool open = false;
          for (auto &m : folk()) open |= m.on && m.vendor && m.mode == M_STAND && len(m.p - q.p) < 3.2f;
          if(!open || crosses(n.p,q.p,me,.74f) || !shortWalk(n.p,q.p))continue;
          n.brew=q.brew;
        }
        n.site = (int)k;
        q.who = i;
        bool seat = q.kind == ST_SEAT || q.kind == ST_BUSSEAT || q.kind == ST_LEDGE;
        go(seat ? q.p + yawDir(q.yaw) * .55f : q.p, q.yaw,
           q.kind == ST_COUNTER            ? AC_BUY
           : q.kind == ST_BOOTH            ? AC_BOOTH
           : q.kind == ST_NEWS             ? AC_SHOP
           : q.kind == ST_BUS              ? AC_BUS
           : r.chance(.4f) && !n.look.hold ? AC_PAPER
                                           : AC_REST,
           seat                   ? r.r(25, 90)
           : q.kind == ST_BUS     ? r.r(20, 60)
           : q.kind == ST_BOOTH   ? r.r(14, 40)
           : q.kind == ST_COUNTER ? r.r(7, 12)
                                  : r.r(5, 12));
        return;
      }
    const bool street = l.kind == WalkNet::SIDE || l.kind == WalkNet::TOWN;
    const float ks = kerbSide(l), u = r.f();
    // Prefer a work or leisure stop to a random phone call. Stay within
    // this pavement, away from the crossing and the walking stream.
    if(alone && !n.hold && u<.56f && n.look.streetRole && s>2 && s<l.len-3) {
      int act=AC_NONE;
      float face=toYaw(rt*(street?-ks:1.f));
      switch(n.look.streetRole) {
        case StreetCast::Docent: act=AC_GUIDE;break;
        case StreetCast::Repair: case StreetCast::SpanTech: case StreetCast::Lock: case StreetCast::Fitter:act=AC_CHECK;break;
        case StreetCast::Kitchen: case StreetCast::Diner: case StreetCast::Cook:act=AC_SERVE;break;
        case StreetCast::Books: case StreetCast::Hawker: case StreetCast::Shopper: case StreetCast::Resident: case StreetCast::Heir:act=AC_SHOP;break;
        case StreetCast::Dancer: case StreetCast::Patron: if(hands)act=AC_DANCE;break;
        case StreetCast::Door: case StreetCast::Watch: case StreetCast::Keeper: case StreetCast::Marshal: case StreetCast::Customs: act=AC_WAIT;face=toYaw(rt*ks);break;
        case StreetCast::Sightseer: case StreetCast::Traveller:
          if(hands){
            act=AC_PHOTO;
            auto hub=hHub[districtAt(n.p)];
            face=toYaw(vec3{hub.x,0,hub.y}-n.p);
          }
          break;
        case StreetCast::Analyst: case StreetCast::Lab: case StreetCast::Inspect: case StreetCast::Botanist: case StreetCast::Research: case StreetCast::Design:if(hands)act=AC_TEXT;break;
        default:break;
      }
      vec3 g=l.p+l.d*(s+1.4f)+rt*(street?-ks*1.12f:1.04f);
      if(act!=AC_NONE&&!crowded(g,.95f,i)&&stand(g)&&carAt(g,.48f)<0) {
        go(g,face,act,r.r(4,11));
        return;
      }
    }
    if (hero.mode == PM_BOARD && len(n.p - me) < 17 && r.chance(.6f)) {
      go(n.p + l.d * .8f, toYaw(me - n.p), AC_WATCH, r.r(5, 14));
      return;
    }
    if (street && alone && hands && u < .10f && districtAt(n.p) != DS_CINDERFIELDS) {
      vec3 g = l.p + l.d * (s + 2) + rt * (ks * 1.75f);
      if (!blocked(g, .3f) && !crowded(g, 1, i)) {
        go(g, toYaw(rt * ks), AC_HAIL, r.r(7, 18));
        return;
      }
    }
    if (street && u < .62f && l.p.y < 1) {  // a shop window, or the wall between two of them to lean and wait at
      vec3 o = l.p + l.d * (s + r.r(1.5f, 3)) + vec3{0, 1.2f, 0};
      float w = W.ray(o, rt * -ks, 5.2f);
      if (w > .9f && w < 5) {
        vec3 g = o + rt * (-ks * (w - (u < .40f ? .75f : .42f))) - vec3{0, 1.2f, 0};
        if (!crowded(g, .8f, i) && !blocked(g, .22f)) {
          bool shop = u < .40f || !alone;
          go(g, toYaw(rt * (shop ? -ks : ks)) + r.r(-.15f, .15f),
             shop    ? AC_SHOP
             : hands ? (r.chance(.5f)   ? AC_SMOKE
                        : r.chance(.5f) ? AC_PAPER
                                        : AC_CALL)
                     : AC_REST,
             shop ? r.r(4, 11) : r.r(12, 40));
          return;
        }
      }
    }
    vec3 g = n.p + l.d * 1.1f + rt * ((street ? -ks : n.id & 1 ? 1.f : -1.f) * .7f);
    if (blocked(g, .3f) || crowded(g, .9f, i)) return;
    const float in = toYaw(rt * (street ? ks : -1.f)) + r.r(-.6f, .6f);
    if (!alone) {
      go(g, toYaw(l.d), AC_CHAT, r.r(6, 18));
      return;
    }
    if (!hands) return;
    if (n.tourist) {
      go(g, r.r(0, TAU), r.chance(.7f) ? AC_PHOTO : AC_MAP, r.r(5, 13));
      return;
    }
    go(g, in, r.chance(.4f) ? AC_TEXT : r.chance(.5f) ? AC_CALL : AC_SMOKE, r.r(6, 18));
  }
  static bool blocked(vec3 p, float rad) {
    for (const Debris::Heavy &o : debris.heavy)
      if (o.holds(p, rad)) return true;
    return solidNear(p, rad, [&](const Solid &s) {
      float u, v;
      return std::max(s.ya, s.yb) > p.y + .3f && s.y0 < p.y + 1.7f && s.local(p.x, p.z, u, v, rad) && s.top(clampf(u, -s.hx, s.hx)) > p.y + .3f;
    });
  }

  // Lying about, then getting up.
  void ragged(Npc &n, int i, float dt) {
    under::goreTick(i, dt);
    Ragdoll &q = rag[n.rag];
    const bool out = n.hp <= 0;
    if (out && q.settled()) {
      n.downT += dt;
      q.t += dt;
    } else
      q.step(dt);
    vec3 b = q.p[J_PELVIS];
    if (q.upT >= 0) {
      n.p = q.foot;
      n.yaw = q.yaw;
    } else
      n.p = {b.x, std::min(b.y, W.ground(b.x, b.z, b.y + .3f).y), b.z};
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
    n.react = 0;
    if (q.upT < 0) {
      if (!out && q.settled() && q.t > .9f) q.rise();
      return;
    }
    if (!q.standing()) return;
    n.p = q.foot;
    n.yaw = n.face = q.yaw;
    n.dir = yawDir(n.yaw);
    ragOf[n.rag] = -1;
    n.rag = -1;
    n.kit &= ~KT_UMBRELLA;
    n.a = n.b = 0;
    if (q.slam > 5 || n.hp < .55f) n.limp = r.r(9, 24);
    n.stun = .3f;
    n.gy = n.p.y;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.car >= 0) {
      const Vehicle &c = cars.v[n.car];
      if (c.on && len(c.p - n.p) < 45 && n.guts > .3f) {
        n.mode = M_CHASE;
        n.t = 0;
        n.limp = 0;
        n.fuss = 6 + 12 * n.guts;
        speak(n, robbed(n.car), true);
        shout(n, .5f);
        return;
      }
      n.car = -1;
      report(n.p, 40, 1);
      resume(n);
      n.dread = .25f;
      n.from = c.p;
      n.fuss = 6;
      n.lines = &L_FLEE;
      n.limp = 0;
      return;
    }
    if (n.mood && n.by == 0) {
      provoke(i, n.from);
      if (n.mode == M_FIGHT) return;
    }
    speak(n, L_RISE, true);
    resume(n);
    if (n.mode == M_WALK && n.by == 0 && len(n.p - me) < 12 && n.limp <= 0) {
      n.dread = .2f;
      n.from = me;
      n.fuss = 7;
    }
    n.stopT = 30;
  }
  // The phase that keeps the feet where they are while the body moves on.
  static void stride(Npc &n, float dt) {
    float v = n.sp;
    n.phase += v < 2.1f && (n.mode != M_FLEE || v < 2) ? v * dt * 4.75f / n.look.scale : v * dt * TAU / strideOf(v);
    if (n.phase > 1000 * TAU) n.phase -= 1000 * TAU;
  }
  void heel(Npc &n, float dt) {  // the dog: keeps to his left on a slack leash and stops to sniff
    vec3 g = n.p + yawDir(n.yaw) * (n.sp > .3f ? .95f : .5f) - side(yawDir(n.yaw)) * .55f, d = flat(g - n.pet);
    float L = len(d);
    if (len(n.pet - n.p) > 4) {
      n.pet = g;
      n.petV = 0;
    }
    float v = n.sp < .3f && L < .7f ? 0 : clampf(L * 2.6f, 0, std::max(1.6f, n.sp * 1.5f));
    n.petV = damp(n.petV, v, 6, dt);
    if (L > .02f) n.pet += d * (std::min(n.petV * dt, L) / L);
    if (L > .15f && n.petV > .1f) n.petYaw += wrapPi(toYaw(d) - n.petYaw) * (1 - expf(-6 * dt));
    vec3 nn;
    if ((tick + n.id) % 4 == 0) {
      W.collide(n.pet, .17f, .3f, .6f, nn);
      n.pet.y = damp(n.pet.y, W.ground(n.pet.x, n.pet.z, n.p.y + .5f).y, 14, dt * 4);
    }
    n.petPh += n.petV * dt * 7.6f / petSize(n.id);
    if (n.petV < .05f) n.petPh += dt * .4f;
  }

  // Returns true when the player ran into him.
  bool person(int i, float dt, bool bailed) {
    Npc &n = npc[i];
    if (n.lk < 0) {
      n.lk = gWardrobe.put(n.look);
      n.home = n.goal = n.p;
      n.face = n.yaw;
      n.gy = n.p.y;
      if (n.want == 0) n.mode = M_STAND;
    }
    n.sayT -= dt;
    n.stun -= dt;
    n.cool -= dt;
    n.eyeT -= dt;
    n.bite -= dt;
    n.limp -= dt;
    n.cheer = std::max(0.f, n.cheer - dt * .42f);
    n.clap = std::max(0.f, n.clap - dt * .3f);
    // Reactions fire immediately, but the arm needs time to rise.
    n.cheerPose = std::min(n.cheer, n.cheerPose + 1.05f * dt);
    n.clapPose = std::min(n.clap, n.clapPose + .8f * dt);
    if (n.rag >= 0) {
      ragged(n, i, dt);
      return false;
    }
    if (n.mode == M_DOWN) {
      n.downT += dt;
      if (n.hp > 0 && n.downT > 14) {
        n.limp = 15;
        resume(n);
      }
      return false;
    }
    if (n.puppet) {
      n.sp = len(flat(n.v));
      stride(n, dt);
      return false;
    }
    const vec3 to = flat(n.p - me), at0 = n.p;
    const float d = len(to), dy = me.y - n.p.y;
    const bool near = d < 38, slot_ = (tick + i) % 4 == 0;
    bool hit_ = false;
    if (n.hypeT > 0 && (n.hypeT -= dt) <= 0) {
      if (n.fan || r.chance(.55f))
        n.cheer = std::max(n.cheer, n.hype);
      else
        n.clap = 1;
      if (r.chance(.4f)) speak(n, n.lines ? *n.lines : L_CHEER);
    }
    if (n.dread > 0 && (n.dread -= dt) <= 0 && up(n) && !upset(n)) {
      const Lines *l = n.lines;
      flee(i, n.from, n.fuss);
      if (r.chance(.5f)) speak(n, l ? *l : L_FLEE);
      if (r.chance(.3f)) shout(n, .35f);
    }
    if (slot_ && (tick + i) % 12 == 0 && d < 14 && hero.aim > .3f && up(n) && !upset(n) && hero.weapon >= WP_PISTOL && !hero.dead &&
        W.clear(n.p + vec3{0, 1.5f, 0}, me + vec3{0, 1.3f, 0})) {
      if (aimedAt(n) && n.guts > .24f && d < 11) {
        if (n.mode == M_SIT) unseat(n);
        part(i);
        if (!n.vendor) leave(n);
        n.mode = M_HANDS;
        n.t = 0;
        n.a = 0;
        n.hold = HD_NONE;
        n.kit &= ~KT_UMBRELLA;
        n.fuss = r.r(1.6f, 4);
        speak(n, L_AIMED, true);
      } else if (d < 11) {
        startle(n, me, .8f);
        n.dread = r.r(.1f, .7f);
        n.from = me;
        n.fuss = 9;
        n.lines = &L_GUN;
      }
    }

    // ---- what he is about: where to, how fast, and what his hands do
    float speed = 0, face = n.face, arm = 0, talk = 0;
    bool keep = false, turnTo = false, collide = true;
    const bool excited = n.cheer > .22f && d < 24;
    const Npc *m = n.mate >= 0 && npc[n.mate].on ? &npc[n.mate] : nullptr;
    n.t += dt;
    if (n.lured) {  // waved over by the player: keep following him, and give up if he is long gone
      if (hero.dead || len(n.p - hero.p) > 14) {
        n.lured = false;
        resume(n);
      } else {
        const vec3 lf = yawDir(hero.yaw);
        n.goal = hero.p + lf * .9f + side(lf) * .45f;
        n.goal.y = hero.p.y;
        if (n.mode == M_GO) n.t = 0;
        look(n, hero.p, 1);
      }
    }
    if((n.mode==M_GO||n.mode==M_ACT)&&(n.act==AC_FILM || n.act==AC_MEET)){
      if(n.focus<0 || n.focus>=NPC_N)resume(n);
      else {
        const auto &target=npc[n.focus];
        bool active=target.id==n.focusId && stopped(target) &&
          (n.act==AC_MEET ? target.act==AC_MEET && target.focus==i : sideAct(target.act));
        if(!active || len2(n.p-target.p)>10*10)resume(n);
      }
    }
    switch (n.mode) {
      case M_WALK: {
        if (n.link < 0) {
          n.link = net.find(n.p, 34);
          if (n.link < 0) {
            n.mode = M_STAND;
            n.home = n.goal = n.p;
            n.face = n.yaw;
            break;
          }
        }
        keep = true;
        arm = n.hold ? 1.f : 0.f;
        if (n.hold == HD_CALL && n.act == AC_CALL && n.t > 45) {
          n.hold = HD_NONE;
          n.act = AC_NONE;
        }
        if ((n.hold == HD_EAT||n.hold==HD_SIP) && n.t > 28) n.hold = HD_NONE;
        if(n.hold==HD_RAIN && ((gEnv.rain<.36f&&n.phone<.12f)||n.kit))n.hold=HD_NONE;
        if(!n.hold && n.limp<=0 && !n.kit && !n.look.hold && !n.jog && gEnv.rain>.46f &&
           n.id%5<3 && !StreetCast::occupied(n.look))n.hold=HD_RAIN;
        if(n.hold==HD_RAIN) {
          float cover=smooth(-.87f,-.34f,sinf(gTime*(.59f+.05f*(n.id%5))+n.id));
          arm=smooth(.37f,.54f,gEnv.rain)*cover*(.925f+.073f*sinf(gTime*1.6f+n.id));
        }
        if (n.limp > 0 && n.hold == HD_NONE) n.hold = HD_LIMP;
        if (n.hold == HD_LIMP && n.limp <= 0) n.hold = HD_NONE;
        if (m && !n.lead) {
          n.link = m->link;
          n.next = m->next;
          keep = false;
          if (m->mode == M_WALK) {
            vec3 u = len(m->v) > .2f ? norm(m->v) : yawDir(m->yaw);
            n.goal = m->p + u * .9f + side(u) * n.lat;
            float a = dot(m->p - n.p, u);
            speed = clampf(m->sp + a * 1.3f, 0, 2);
            if (m->sp < .1f && len(m->p - n.p) < 1.3f) speed = 0;
            turnTo = speed < .05f;
            face = m->yaw;
          } else {
            n.goal = m->goal + yawDir(m->face) * .85f;
            speed = std::min(n.want, len(flat(n.goal - n.p)) * 2);
            turnTo = true;
            face = m->act == AC_CHAT ? m->face + PI : m->face;
            if (speed < .25f) speed = 0;
          }
          if (len(m->p - n.p) > 9) part(i);
          break;
        }
        bool go = n.slow > 0 || slot_ ? follow(n, 2.6f, false) : true;
        const auto &l = at(n.link);
        speed = n.want * (n.limp > 0 ? .56f : n.hold==HD_RAIN?1.16f:1.f);
        if (l.kind == WalkNet::CROSS) {
          bool late = l.nd < 0 || !gMap.walk(l.nd, l.ph, gTime, 2.5f);
          speed = std::max(speed, late ? 2.05f : 1.35f);
          if (n.limp > 0) speed = 1;
        }
        if (!go) {
          float D = len(flat(n.goal - n.p));
          speed = D < .35f ? 0 : std::min(speed, D * 1.8f);
          turnTo = speed == 0;
          face = toYaw(at(n.next).d);
          if (speed == 0) n.slow = 0;
        }
        if (excited && l.kind != WalkNet::CROSS) {
          speed = 0;
          turnTo = true;
          face = toYaw(-to);
        } else if (l.kind != WalkNet::CROSS && go && (n.stopT -= dt) < 0)
          pause(i);
        break;
      }
      case M_GO: {
        float D = len(flat(n.goal - n.p));
        if((n.act==AC_BUY||n.act==AC_CROWD||n.act>=AC_RIBBON) && len2(me-n.goal)<.64f) {
          resume(n);
          break;
        }
        speed = std::min(n.want, D * 2.4f + .1f);
        if (D < .10f || (n.t > 5 && D < .4f)) {
          n.t = 0;
          n.p.x = D < .1f ? n.goal.x : n.p.x;
          n.p.z = D < .1f ? n.goal.z : n.p.z;
          if (n.site >= 0 && n.site < (int)sites.size() &&
              (sites[n.site].kind == ST_SEAT || sites[n.site].kind == ST_BUSSEAT || sites[n.site].kind == ST_LEDGE))
            sit(n, sites[n.site]);
          else
            n.mode = M_ACT;
        } else if (n.t > 9)
          resume(n);
        break;
      }
      case M_ACT:
      case M_STAND: {
        const bool stand = n.mode == M_STAND;
        vec3 h = stand ? n.home : n.goal;
        float D = len(flat(h - n.p));
        if (D > (stand ? .14f : .35f) && n.stun <= 0 && n.cool < .3f && n.want > 0) {
          n.goal = h;
          speed = std::min(1.3f, D * 1.9f);
        }
        turnTo = speed < .3f;
        arm = 1;
        if (n.fan && d < 26 && hero.veh < 0 && (spd > 1 || d < 7)) face = toYaw(-to);
        if (excited) {
          face = toYaw(-to);
          arm = 0;
        }
        switch (n.act) {
          case AC_TEXT:
            n.hold = HD_TEXT;
            break;
          case AC_CALL:
            n.hold = HD_CALL;
            break;
          case AC_BOOTH:
            n.hold = HD_BOOTH;
            break;
          case AC_SMOKE:
            n.hold = HD_SMOKE;
            if (near && (tick + i * 5) % 300 == 0)
              fx.add(n.p + vec3{0, 1.55f, 0} + yawDir(n.yaw) * .2f, yawDir(n.yaw) * .35f + vec3{0, .25f, 0}, 1.6f, .03f, .16f, {.8f, .8f, .8f}, .22f,
                     Fx::VAPOUR, -.1f);
            break;
          case AC_PAPER:
            n.hold = HD_PAPER;
            break;
          case AC_PHOTO:
            n.hold=HD_CAMERA;
            if(stand)arm=.61f+.39f*smooth(-.86f,-.21f,sinf(n.t*1.19f+n.id));
            else arm*=smooth(.04f,.59f,n.fuss-n.t);
            break;
          case AC_GUIDE:
            n.hold=sinf(n.t*1.2f+n.id)>.25f?HD_POINT:HD_NONE;
            talk=.55f;
            break;
          case AC_CHECK:
            n.hold=sinf(n.t*.85f+n.id)>-.63f?HD_CHECK:HD_NONE;
            break;
          case AC_SERVE:
            n.hold=HD_STIR;
            if(near&&(tick+i*23)%74==0)
              fx.add(n.p+yawDir(n.yaw)*.34f+vec3{0,1.26f,0},vec3{.03f,.23f,.01f},.85f,.02f,.078f,
                     {.79f,.75f,.70f},.13f,Fx::VAPOUR,-.05f);
            break;
          case AC_WAIT:
            if(d<3 && hero.veh<0)look(n,me,.3f);
            n.hold=!n.kit && !n.look.hold ? HD_FOLD : HD_NONE;
            break;
          case AC_OFFER:
            n.hold=sinf(n.t*1.72f+n.id)>.58f?HD_POINT:HD_NONE;
            talk=sinf(n.t*1.15f)>.05f?.92f:0;
            break;
          case AC_MAP:
            n.hold = HD_MAP;
            break;
          case AC_HAIL:
            n.hold = HD_HAIL;
            arm = sinf(gTime * .8f + i) > -.45f ? 1.f : 0.f;
            break;
          case AC_BUY:
            n.kit&=~KT_UMBRELLA;
            n.hold=n.t>n.fuss*.55f?(n.brew?HD_SIP:HD_EAT):HD_ORDER;
            if(n.t<n.fuss*.34f)talk=1;
            break;
          case AC_VEND: {
            n.handOff=std::max(0.f,n.handOff-dt);
            bool ready=len2(n.p-n.home)<.095f;
            if(slot_&&near&&ready&&n.handOff<=0){
              for(auto &c:folk())if(c.on&&c.mode==M_ACT&&c.act==AC_BUY&&len2(c.p-n.p)<9){
                look(n,c.p,.31f);
                float left=c.fuss*.55f-c.t;
                if(left<=.64f&&left>.44f)present(n,c.p);
                break;
              }
            }
            n.hold=n.brew?HD_DRIP:HD_TONGS;
            if(!ready)arm=0;
            if(d<3 && hero.veh<0)look(n,me,.3f);
            if(n.sayT>.22f)talk=.55f;
            // Steam above the hot edge of the grate, never a fountain
            // over the cook's face. Stops with the cook or a broken prop.
            if(!n.brew&&near&&ready&&(tick+i)%18==0){
              vec3 f=yawDir(n.face),r=side(f);
              float u=sinf(gTime*2.54f+n.id);
              fx.add(n.home+f*.79f+r*(.295f+.108f*u)+vec3{0,1.235f,0},
                     r*.083f+vec3{0,.39f,.01f},.91f,.025f,.15f,
                     {.79f,.75f,.70f},.106f,Fx::VAPOUR,-.05f);
            }
            break;
          }
          case AC_RIBBON:case AC_MITTS:case AC_CHART:case AC_FAN:
            n.hold=actHold(n.act);
            arm*=smooth(.09f,.76f,n.fuss-n.t)*smooth(.43f,.08f,D);
            break;
          case AC_FILM: {
            auto &a=npc[n.focus];
            face=toYaw(a.p-n.p);
            float pulse=sinf(1.38f*n.t+n.id);
            if(a.act==AC_CHART){
              // A bystander peers over the navigator's shoulder, then
              // points down the pavement and receives the directions.
              bool point=!n.kit && n.t>2.3f&&n.t<4.75f;
              n.hold=point?HD_POINT:HD_NONE;
              if(point){
                arm*=smooth(2.3f,2.77f,n.t)*smooth(4.75f,4.16f,n.t);
                if(slot_ && a.link>=0)look(n,n.p+at(a.link).d*(dot(at(a.link).d,a.p-n.p)>0?7.f:-7.f),.24f);
              }
              talk=n.sayT>0?.92f:point?.22f:.04f;
            }else if(n.kit || n.id%3==0){
              n.hold=HD_NOD;
              arm*=.68f;
              if(!n.kit && n.t>1.8f&&(tick+i)%338==0)n.clap=.94f;
            }else{
              n.hold=HD_CAMERA;
              arm*=smooth(.14f,.81f,n.fuss-n.t)*(.59f+.41f*smooth(-.83f,-.21f,pulse));
            }
            break;
          }
          case AC_MEET: {
            auto &a=npc[n.focus];
            face=toYaw(a.p-n.p);
            if(slot_)look(n,a.p,.22f);
            float elapsed=std::min(n.t,a.t);
            bool leads=n.id<a.id;
            bool speaking=n.sayT>0 || (a.sayT<=0 && ((sinf(elapsed*1.77f)>.0f)==leads));
            talk=speaking?.82f:.07f;
            // Greet an approaching acquaintance, then trade gestures
            // and listen. Don't wave the instant they both depart.
            if(!n.kit && leads&&elapsed<1.38f) {
              n.hold=HD_HAIL;
              arm*=smooth(.02f,.35f,elapsed)*smooth(1.38f,.76f,elapsed);
            } else {
              n.hold=HD_NOD;
              arm*=speaking?0.f:.58f*smooth(.17f,.91f,sinf(n.t*2.15f));
            }
            break;
          }
          case AC_CASCADE:
            n.hold=HD_CASCADE;
            if(d<18&&(tick+i)%144==0)
              for(auto &c:folk())if(c.on&&c.mode==M_ACT&&c.act==AC_CROWD&&len2(n.p-c.p)<38&&
                 c.id%2&&!c.kit&&c.sayT<=0&&c.clap<.15f)c.clap=.96f;
            break;
          case AC_CROWD:
            n.hold=n.id%2||n.kit?HD_NONE:HD_CAMERA;
            if(n.hold==HD_CAMERA) {
              float take=n.sayT>0?0.f:smooth(-.86f,-.21f,sinf(n.t*1.17f+n.id));
              arm*=smooth(.12f,.72f,n.fuss-n.t)*(.61f+.39f*take);
            }
            talk=n.sayT>0?.89f:0.f;
            break;
          case AC_NOD:
            n.hold = HD_NOD;
            break;
          case AC_DANCE:
            n.hold = HD_DANCE;
            break;
          case AC_COPS:
            n.hold = HD_CALL;
            talk = .5f;
            if (n.t > n.fuss) {
              n.report.t = gTime;
              calls.push_back(n.report);
              if (calls.size() > 8) calls.erase(calls.begin());
              n.act = AC_CALL;  // A cheer may keep the phone up. Send the report only once.
            }
            break;
          case AC_CHAT:
            talk = 1;
            break;
          case AC_WATCH:
            if (n.fan || hero.mode == PM_BOARD) {
              n.hold = n.guts > .5f ? HD_FOLD : HD_NONE;
              if (d < 30) look(n, me + vec3{0, 1, 0}, .3f);
            }
            break;
          case AC_BUS:
            if (n.link >= 0) look(n, n.p + yawDir(n.face - .9f) * 9, .2f);
            break;
          default:
            break;
        }
        if (!stand && n.t > n.fuss && !excited) {
          int eat = n.act == AC_BUY ? (n.brew?HD_SIP:HD_EAT) : HD_NONE;
          if (m) {
            npc[n.mate].stopT = 30;
            npc[n.mate].mode = M_WALK;
          }
          resume(n);
          n.hold = eat;
          if (n.site >= 0) leave(n);
        }
        break;
      }
      case M_SIT: {
        const bool leaving = n.t > n.fuss && !n.vendor && n.fuss > 0;
        n.a = clampf(n.a + (leaving ? -dt : dt) * 1.5f, 0, 1);
        collide = false;
        turnTo = true;
        arm = n.act == AC_PAPER && n.a > .95f ? 1.f : 0.f;
        if (n.act == AC_PAPER) n.hold = HD_PAPER;
        if (n.site < 0 && !leaving) n.fuss = .01f;
        if ((tick + i) % 90 == 0) {
          n.pal = -1;
          for (int k = 0; k < NPC_N; k++)
            if (k != i && npc[k].on && npc[k].mode == M_SIT && len(npc[k].p - n.p) < 1.5f) n.pal = k;
        }
        if (n.pal >= 0 && npc[n.pal].mode != M_SIT) n.pal = -1;
        if (n.act == AC_BUY) n.hold = HD_EAT, arm = n.a > .95f ? 1.f : 0.f;
        if (leaving && n.a <= 0) {
          unseat(n);
          resume(n);
        }
        break;
      }
      case M_FLEE: {
        if (n.link >= 0) {
          follow(n, 3.2f, true);
          speed = n.limp > 0 ? 1.4f : n.kit & KT_PRAM ? 3 : lerpM(3.6f, 5.3f, fmodf(n.id * .377f, 1.f)) * lerpM(1.f, .72f, smooth(6, 14, n.t));
          keep = n.t > 1.2f;
        } else {
          n.goal = n.p + norm(flat(n.p - n.from)) * 5;
          speed = 4;
        }
        if (n.t > n.fuss && len(n.p - n.from) > 13) {
          n.v = n.v * .6f;
          resume(n);
          n.react = .5f;
        } else if (n.t > n.fuss + 6)
          resume(n);
        break;
      }
      case M_COWER:
        n.a = clampf(n.a + (n.t > n.fuss ? -dt * 2 : dt * 4), 0, 1);
        if (n.t > n.fuss && n.a <= 0) {
          vec3 f = n.from;
          resume(n);
          if (len(f - n.p) < 15) n.guts = std::max(n.guts, .26f), flee(i, f, 6);
        }
        break;  // now he runs: whoever only ducks again never gets up
      case M_HANDS: {
        turnTo = true;
        face = toYaw(-to);
        look(n, me + vec3{0, 1.4f, 0}, .3f);
        bool still = aimedAt(n) && !hero.dead;
        if (still) n.fuss = std::max(n.fuss, n.t + .7f);
        if (n.t > n.fuss) flee(i, me, 10);
        break;
      }
      case M_GAWK: {
        float D = len(flat(n.goal - n.p));
        speed = D > .15f && n.t < 9 ? std::min(n.want * 1.35f, D * 2) : 0;
        turnTo = speed < .3f;
        face = toYaw(n.eye - n.p);
        if (turnTo) {
          arm = 1;
          n.hold = n.act == AC_PHOTO                       ? HD_CAMERA
                   : n.act == AC_COPS                      ? HD_CALL
                   : n.id % 5 == 0 && fmodf(n.t, 6) < 2.5f ? HD_POINT
                   : n.id % 3 == 0                         ? HD_FOLD
                                                           : HD_NONE;
          if (r.chance(.05f * dt)) speak(n, *n.lines);
          talk = n.id % 4 == 1 ? .8f : 0;
        }
        n.eyeT = .3f;
        if (n.t > n.fuss) resume(n);
        break;
      }
      case M_DIVE:
        n.a += dt;
        n.sp = 0;
        speed = 0;
        n.v = n.dir * (4.4f * smooth(.02f, .12f, n.a) * smooth(.75f, .42f, n.a));
        if (n.a > .78f) {
          n.v = {0, 0, 0};
          n.a = 0;
          n.stun = .25f;
          vec3 f = n.from;
          if (n.guts > .55f) {
            resume(n);
            n.stopT = 20;
            look(n, f, 3);
            n.react = .4f;
          } else {
            n.mode = M_WALK;
            flee(i, f, 6);
          }
        }
        break;
      case M_CHASE: {
        const Vehicle &c = cars.v[std::max(0, n.car)];
        bool mine = c.on && hero.veh == n.car;
        vec3 g = c.p - c.right() * (c.s().half.z + .45f) * sgn(-dot(n.p - c.p, c.right()));
        n.goal = g;
        float D = len(flat(g - n.p));
        speed = D < .3f ? 0 : 5.4f;
        look(n, c.p + vec3{0, 1, 0}, .3f);
        if (fmodf(n.t, 2.6f) < dt) {
          speak(n, robbed(n.car));
          shout(n, .35f);
        }
        if (mine && D < .75f && len(c.v) < 2.2f && hero.mode == PM_CAR && n.t > .6f) {
          gEvents.push(EV_JACK, n.p, 0, n.car, DR_CIVIL);
          speak(n, L_YANK, true);
          shout(n, .5f);
          n.car = -1;
          n.mode = M_FIGHT;
          n.t = 0;
          n.a = 9;
          n.fuss = 14;
          n.cool = 1.2f;
          break;
        }
        if (n.t > n.fuss || !mine || D > 60) {
          n.car = -1;
          resume(n);
          if (n.mode == M_WALK) {
            n.mode = M_ACT;
            n.act = AC_COPS;
            n.report = {c.p, gTime, DR_PLAYER};
            n.goal = n.p;
            n.face = toYaw(c.p - n.p);
            n.from = c.p;
            n.t = 0;
            n.fuss = 7;
          }
        }
        break;
      }
      case M_FIGHT: {  // his turn: circle in, and swing when there is somebody to hit
        static const float LEN[] = {.42f, .5f, .6f, .7f}, AT[] = {.10f, .15f, .21f, .24f};
        bool on = hero.mode == PM_FOOT || hero.mode == PM_BOARD;
        n.goal = me;
        look(n, me + vec3{0, 1.5f, 0}, .3f);
        int k = (int)n.b;
        turnTo = true;
        face = toYaw(-to);
        if (n.a < 9) {
          float a0 = n.a;
          n.a += dt;
          if (a0 < AT[k] && n.a >= AT[k] && on && d < 1.25f && fabsf(dy) < 1) {
            float f = k == 3 ? 4.2f : k == 2 ? 3 : 1.4f;
            gEvents.push(EV_PUNCH, me + vec3{0, 1.35f, 0} + norm(to) * .15f, f, PED_HERO, DR_CIVIL);
            noiseAt(SX_PUNCH, me, .6f, r.r(.9f, 1.1f));
          }
          if (n.a > LEN[k] + .1f) {
            n.a = 9;
            n.cool = r.r(.25f, .9f);
          }
        } else if (d > .98f)
          speed = d > 2 ? 4.6f : 1.5f;
        else if (n.cool <= 0 && on && n.stun <= 0) {
          n.a = 0;
          n.b = (float)(r.chance(.12f) ? 3 : r.i(3));
        }
        if (n.t > n.fuss || d > 24 || hero.dead || (hero.veh >= 0 && d > 3)) {
          speak(n, L_ANGRY);
          resume(n);
        }
        break;
      }
      case M_GRABBED: {
        // held by the collar, dragged along; she is pinned just off his right shoulder
        const float gs = n.look.scale;
        const vec3 f = yawDir(hero.yaw), rt = side(f);
        if (hero.mode == PM_SEX) {
          // the scene has begun: pinned where it started, so the two of them cannot chase each other off the map
          n.p = n.goal;
          n.v = n.slide = {0, 0, 0};
          speed = 0;
          n.sp = 0;
          n.face = n.yaw;
          turnTo = false;
          face = n.yaw;
          n.stun = std::max(n.stun, .5f);
          n.cool = std::max(n.cool, .5f);
          n.phase += dt * 3;
          break;
        }
        vec3 tgt = hero.p - f * (.58f * gs) + rt * (.38f * gs);
        tgt.y = W.ground(tgt.x, tgt.z, hero.p.y + .5f).y;
        n.p += (tgt - n.p) * (1 - expf(-14 * dt));
        n.v = n.slide = {0, 0, 0};
        speed = 0;
        n.sp = 0;
        n.face = toYaw(hero.p - n.p);
        turnTo = true;
        face = n.face;
        n.stun = std::max(n.stun, .5f);
        n.cool = std::max(n.cool, .5f);
        n.phase += dt * (spd > .5f ? 8 : 3);
        if (hero.mode != PM_SEX && r.chance(dt * 1.4f)) {
          const bool kid = gs < .80f;
          speak(n, kid ? L_KIDSEIZE : L_SEIZED, true);
          noiseAt(SX_SCREAM, n.p + vec3{0, 1.5f * gs, 0}, .45f, kid ? r.r(1.3f, 1.55f) : r.r(.95f, 1.1f));
        }
        if (hero.mode != PM_SEX && spd > 2.5f) {  // dragged along at a run: she pleads now and then
          dragSayT -= dt;
          if (dragSayT <= 0) {
            dragSayT = r.r(2.5f, 4);
            const bool kid = gs < .80f;
            snd.voiceSay(1, .55f, .15f, kid ? r.r(1.05f, 1.2f) : r.r(.94f, 1.06f));
          }
        } else
          dragSayT = 0;
        break;
      }
      default:
        break;
    }

    // ---- the player close by: a near miss gets a sidestep, contact a stumble
    const vec3 sd = spd > .1f ? flat(mv) / spd : vec3{1, 0, 0};
    const bool level = fabsf(dy) < 1.35f && hero.veh < 0 && hero.mode != PM_RAGDOLL && !hero.dead, fast = hero.mode == PM_BOARD || spd > 4;
    if (n.mode == M_SIT && hero.mode == PM_BOARD && spd > 2.4f && d < 13 && n.site >= 0 && (sites[n.site].kind == ST_LEDGE || sites[n.site].kind == ST_SEAT)) {
      float ah = dot(to, sd);
      if (ah > 0 && ah < spd * 1.25f + 1 && len(to - sd * ah) < 1.1f) {
        n.slide = yawDir(n.yaw) * 3.6f;
        unseat(n);
        resume(n);
        n.cool = 1.7f;
        look(n, me, 3);
        speak(n, L_NEAR);
        shout(n, .2f);
      }
    }  // hops off the ledge before the board arrives
    if (!bailed && level && fast && n.stun <= 0 && n.mode != M_SIT && n.mode != M_DIVE && n.mode != M_FIGHT && n.mode != M_GRABBED && spd > 2.4f && d < 9) {
      float ah = dot(to, sd);
      vec3 off = to - sd * ah;
      float w = len(off);
      if (n.cool > 0 && ah > -.3f && ah < 6) n.cool = std::max(n.cool, .7f);
      if (ah > 0 && ah < spd * .80f + .4f && w < .85f && (n.cool < .55f || (w < .6f && len(n.slide) < 1))) {
        vec3 away = w > .06f ? off / w : side(sd) * (i & 1 ? 1.f : -1.f);
        auto free = [&](vec3 u) { return !blocked(n.p + u * .55f, .22f) && !blocked(n.p + u, .22f); };
        if (!free(away)) {
          if (free(-away))
            away = -away;
          else
            away = sd;
        }
        float need = std::max(.35f, 1.f - w * (dot(away, off) > 0 ? 1.f : -1.f));
        n.slide = away * (need * 5.2f);
        n.cool = 1.5f;
        look(n, me, 2.5f);
        if (n.mode == M_GO || n.mode == M_ACT) resume(n);
        if (r.chance(.65f)) {
          speak(n, L_NEAR);
          shout(n, .22f);
        }
      }
    }
    if (!bailed && level && n.stun <= 0 && d < .47f && spd > (hero.mode == PM_BOARD ? 1.1f : 3.4f) && n.mode != M_FIGHT && n.mode != M_GRABBED && dy > -1.2f &&
        (n.mode != M_SIT || hero.mode == PM_BOARD)) {
      hit_ = true;
      n.stun = 1.4f;
      n.cool = 2.2f;
      look(n, me, 3);
      if (n.mode != M_SIT) n.slide = norm(sd + norm(to + sd * .01f) * .7f) * std::min(4.8f, 2.6f + spd * .28f);
      if (n.mode == M_GO || n.mode == M_ACT) resume(n);
      speak(n, L_BUMP, true);
      shout(n, .34f);
    }

    // ---- move
    if (n.stun > 0 || (n.cool > .6f && n.mode != M_FIGHT && n.mode != M_FLEE && n.mode != M_CHASE)) speed = 0;
    if (n.mode != M_DIVE) {
      if (speed > .05f && (n.think -= dt) <= 0) {
        n.think = (near ? .10f : .22f) + .04f * (i & 3) * .5f;
        steer(n, i, speed, keep);
      }
      vec3 want = n.dir * (speed * (speed > 0 && n.next >= 0 && n.slow == 0 && n.mode == M_WALK ? 0.f : n.slow));
      if (speed <= .05f) want = {0, 0, 0};
      // Leave space for a live stop. Deflect walking traffic gently around
      // the shoulders of the officer without moving scripted actors or vendors.
      if(level && d<4.2f && NW::active() && NW::Stop::busy() && n.mode==M_WALK &&
         !n.puppet && !n.vendor && n.stun<=0 && n.post<0 && speed>.05f){
        vec3 delta=flat(n.p-hero.p)-yawDir(hero.yaw)*.34f;
        float range=len(delta);
        if(range>.02f&&range<3.6f){
          vec3 away=delta/range;
          float toward=dot(want,away);
          vec3 tangent=side(away);
          if(dot(tangent,n.dir)<0)tangent=-tangent;
          vec3 guide=tangent*.97f+away*clampf((2.46f-range)*1.48f,-.21f,1.3f);
          if((toward<0||range<2.1f)&&!blocked(n.p+guide*.63f,.24f)){
            float ramp=smooth(3.6f,2.1f,range);
            want=lerpM(want,guide*std::min(speed,1.72f),ramp);
          }
        }
      }
      n.v = damp(n.v, want, n.stun > 0 ? 5 : n.mode == M_FLEE ? 4 : 6.5f, dt);
    }
    n.slide = damp(n.slide, {0, 0, 0}, 5.2f, dt);
    if (n.mode != M_SIT) {
      n.p += (n.v + n.slide) * dt;
      const bool moves = dot(n.v, n.v) + dot(n.slide, n.slide) > .01f;
      if (moves && collide && (near || slot_)) {
        vec3 nn;
        W.collide(n.p, .23f, .34f, 1.7f, nn);
      }
      if (near && !n.gored) {  // a body already in pieces does not need the same hit, cloud and reward again
        for (auto &c : cars.v) {
          if (!c.on || !carNear(c, n.p, 1.3f)) continue;
          const float own = len(flat(c.v));
          if (own < 0.4f) continue;
          if (len(flat(n.v) - flat(c.v)) < 0.8f) continue;  // already riding this car
          if (fabsf(gTime - hitT[i]) < .3f) continue;
          for (float h : {.3f, .75f, 1.2f, 1.6f}) {
            vec3 nn;
            const float dp = carBall(c, n.p + vec3{0, h, 0}, .5f, nn);
            if (dp <= 0) continue;
            vec3 fdir = norm(flat(nn));
            if (len(fdir) < .3f) fdir = norm(flat(n.p - c.p) + vec3{.013f, 0, .007f});
            n.hp = std::min(n.hp, .35f);  // a car finishes anyone it hits
            hit(i, n.p + vec3{0, 1.0f, 0}, fdir * (own * 1.25f) + vec3{0, 1.3f + own * .1f, 0}, 1.f, c.driver, own);
            gEvents.push(EV_PED_HIT, n.p, std::min(own, 9.f), i, c.driver);
            if (c.s().cls == VC_CAR) c.bleed(n.p + vec3{0, h, 0}, own);
            noiseAt(SX_SPLAT, n.p, .85f, r.r(.85f, 1.15f));
            break;
          }
        }
      }
      if (near || slot_) n.gy = W.ground(n.p.x, n.p.z, n.p.y + .45f).y;
      n.p.y = n.p.y < n.gy ? damp(n.p.y, n.gy, 16, dt) : std::max(n.gy, n.p.y - std::max(.4f, (n.p.y - n.gy) * 9) * dt);
    }
    float sp = len(flat(n.p - at0 - n.slide * dt)) / dt;
    n.sp = n.mode == M_SIT || n.mode == M_DIVE ? 0 : damp(n.sp, sp > 12 ? 0 : sp, 14, dt);
    if (n.sp < .04f) n.sp = 0;
    stride(n, dt);
    if (n.kit & KT_DOG) heel(n, dt);
    if (speed > .5f && n.mode != M_FIGHT) {
      n.stuck += dt;
      if (n.stuck > 2.2f) {
        if (len(flat(n.p - n.was)) < .45f) unstick(n, i);
        n.stuck = 0;
        n.was = n.p;
      }
    } else {
      n.stuck = 0;
      n.was = n.p;
    }
    const vec3 mvd = n.v;
    if (n.mode != M_SIT && n.mode != M_DIVE) {
      if (n.mode == M_GRABBED && hero.mode == PM_SEX)
        face = n.yaw;  // hold the pose facing through the scene, no spin
      else if (dot(flat(mvd), flat(mvd)) > .06f && !turnTo)
        face = toYaw(mvd);
      else if (n.cool > .1f && n.mode != M_FLEE)
        face = toYaw(-to);
      else if (!turnTo)
        face = n.yaw;
      float cap = n.mode == M_FLEE || n.mode == M_FIGHT ? 9.f : 4.5f;
      n.yaw = wrapPi(n.yaw + clampf(wrapPi(face - n.yaw) * (1 - expf(-(cap + 2.5f) * dt)), -cap * dt, cap * dt));
    }

    // ---- the finer points of his pose
    if (n.mode == M_SIT && n.pal >= 0 && n.act != AC_PAPER) m = &npc[n.pal];
    const int other = m ? (int)(m - npc) : -1;
    const bool pals = m && len(m->p - n.p) < 2 && n.cool <= 0 && n.cheer < .05f && n.mode != M_FLEE;
    if (pals) {
      bool first = std::min(i, other) == i;
      talk = n.sayT>0 ? .97f : m->sayT>0 ? 0.f :
             (sinf(gTime * .55f + std::min(i, other) * 1.7f) > 0) == first ? .72f : 0.f;
    }
    float tr = n.stun > 0 ? .9f * smooth(.1f, 1.f, n.stun) : n.cool > .75f && n.cool < 1.6f ? .8f : 0;
    n.react = damp(n.react, tr, tr > n.react ? 12 : 2.2f, dt);
    n.talk = damp(n.talk, talk, 4, dt);
    if (n.cool > 0 || n.cheer > .1f) arm = 0;
    n.phone = damp(n.phone, n.hold ? arm : 0, 5, dt);
    float gz = 0;
    vec3 look_ = n.eye;
    bool eye = n.eyeT > 0;
    if (!eye && d < (n.fan ? 26.f : 7.f) && fabsf(dy) < 6 && ((hero.mode == PM_BOARD && spd > 2) || n.fan || bailed || n.cool > 0)) {
      eye = true;
      look_ = me;
    }
    if (!eye && pals) {
      eye = true;
      look_ = m->p;
    }
    if (eye)
      gz = wrapPi(toYaw(look_ - n.p) - n.yaw);
    else if (n.mode == M_WALK && !n.jog)
      gz = .35f * sinf(gTime * .31f + n.id) * smooth(.4f, .9f, sinf(gTime * .17f + n.id * 2.3f));
    if (fabsf(gz) > 2.0f || (n.phone > .5f && n.hold != HD_CALL && n.hold != HD_SMOKE && n.hold != HD_FOLD && n.hold != HD_POINT && n.hold != HD_TONGS && n.hold!=HD_DRIP && n.hold!=HD_ORDER && !(n.hold==HD_CAMERA&&n.phone<.75f))) gz = 0;
    n.gaze = damp(n.gaze, clampf(gz, -1.15f, 1.15f), 5, dt);
    return hit_;
  }
  // No progress for a while: turn round, or give up on what he was heading for.
  void unstick(Npc &n, int i) {
    if (n.mode == M_WALK && n.link >= 0 && (n.lead || n.mate < 0)) {
      n.lat = -n.lat;
      n.think = 0;
      if (++n.b >= 2) {
        n.b = 0;
        n.link = at(n.link).rev;
        n.next = -1;
        n.dir = at(n.link).d;
      }
    } else if (n.mode == M_WALK)
      part(i);
    else if (n.mode == M_FLEE) {
      if (n.link >= 0) {
        n.link = at(n.link).rev;
        n.next = -1;
      }
      if (n.guts < .5f) {
        n.mode = M_COWER;
        n.t = n.a = 0;
        n.fuss = 4;
      }
    } else if(n.mode==M_STAND && n.vendor) {
      // A server who cannot walk back after a scare should never start
      // cooking in midair at the spot where they got stuck.
      n.vendor=false;
      resume(n);
    } else if (n.mode == M_STAND)
      n.home = n.p;
    else if (n.mode == M_GAWK)
      n.goal = n.p;
    else if (n.mode != M_FIGHT)
      resume(n);
  }
  // ---- pigeons ----
  static bool openGround(vec3 p) {
    return !solidNear(p, .4f, [&](const Solid &s) {
      float u, v;
      return !(s.thin && s.yb > p.y + 40) && s.local(p.x, p.z, u, v, .16f) && s.y0 < p.y + .3f && s.top(clampf(u, -s.hx, s.hx)) > p.y + .05f;
    });
  }
  vec3 roost(vec3 c) {
    for (int k = 0; k < 14; k++) {
      vec3 p = c + vec3{r.r(-2.8f, 2.8f), 0, r.r(-1.8f, 1.8f)};
      Ground g = W.ground(p.x, p.z, c.y + .6f);
      p.y = g.y;
      if (fabsf(p.y - c.y) < .8f && g.n.y > .97f && openGround(p)) return p;
    }
    return c;
  }
  // Finds two or three spots with room for a flock: the plaza first, then lawns, piers and quiet stretches of pavement.
  void nest() {
    vec3 h[3];
    int n = 0;
    if (len(me - vec3{-14, 0, 24}) < 60) {
      h[n++] = {-24, CURB, 24.2f};
      h[n++] = {-3, CURB, 31};
      h[n++] = {-14, CURB, 24.6f};
    }
    for (int k = 0; k < 60 && n < 3; k++) {
      vec3 p = me + yawDir(r.r(0, TAU)) * r.r(9, 48);
      int l = net.find(p, 14);
      if (l < 0) continue;
      const auto &q = at(l);
      bool green = q.kind == WalkNet::PATH || q.kind == WalkNet::PIER || q.kind == WalkNet::PLAZA;
      if (q.kind == WalkNet::CROSS || q.kind == WalkNet::DRIVE || q.kind == WalkNet::DECK || (!green && k < 30)) continue;
      p.y = q.p.y;
      if (!green) p = q.p + q.d * clampf(dot(p - q.p, q.d), 0, q.len) + side(q.d) * r.r(q.lo, q.hi);
      Ground g = W.ground(p.x, p.z, p.y + 1);
      if (fabsf(g.y - p.y) > 1.2f || g.y < waterY(p.x, p.z) + .1f) continue;
      p.y = g.y;
      if (!openGround(p) || carAt(p, 1.5f) >= 0) continue;
      bool far = true;
      for (int i = 0; i < n; i++) far &= len(h[i] - p) > 9;
      if (far) h[n++] = p;
    }
    for (int i = 0; i < BIRD_N; i++) {
      Bird &b = bird[i];
      if (b.st > 0 && len(b.p - me) < 60) continue;
      if (!n || gEnv.night() > .7f || gEnv.rain > .6f) {
        b.st = -1;
        continue;
      }
      vec3 c = h[i < 10 ? 0 : i < 15 ? std::min(1, n - 1) : n - 1];
      if (b.st == 0 && len(b.p - me) < 30 && len(b.home - c) < 60) continue;
      b = Bird();
      b.home = b.p = b.tgt = roost(c);
      b.yaw = r.r(0, 6);
      b.t = r.r(0, 5);
    }
    nestAt = me;
  }
  void flock(float dt) {
    if (tick % 120 == 0 && (len(me - nestAt) > 34 || bird[0].st < 0)) nest();
    bool scared = false;
    vec3 rise;
    vec3 loud;
    float boom = 0;
    for (const Event &e : gEvents.last)
      if (e.type == EV_SHOT || e.type == EV_EXPLODE || (e.type == EV_CRASH && e.mag > 4)) {
        loud = e.p;
        boom = 40;
      }
    for (int i = 0; i < BIRD_N; i++) {
      Bird &b = bird[i];
      if (b.st < 0) continue;
      b.t -= dt;
      const float ds = len(b.p - me);
      if (b.scare > 0) b.scare -= dt;
      if (b.st == 0) {  // on the ground: potter about, peck, look up
        b.pt += dt;
        float pk = 0;
        if (b.t < 0) {
          b.t = r.r(.7f, 2.6f);
          b.pt = 0;
          float c = r.f();
          b.v = {0, 0, 0};
          if (c < .45f)
            b.peck = std::max(b.peck, .01f);
          else if (c < .85f) {
            b.peck = 0;
            for (int k = 0; k < 6; k++) {
              vec3 h = b.home - b.p;
              float a = len(flat(h)) > 2.2f && k < 4 ? toYaw(h) + r.r(-.5f, .5f) : b.yaw + r.r(-1.3f, 1.3f) * (1 + k * .3f);
              vec3 u = yawDir(a);
              float L = r.r(.3f, .8f);
              if (openGround(b.p + u * (L * .5f)) && openGround(b.p + u * (L + .15f)) &&
                  fabsf(W.ground(b.p.x + u.x * L, b.p.z + u.z * L, b.p.y + .3f).y - b.p.y) < .2f) {
                b.v = u * .34f;
                b.t = L / .34f;
                break;
              }
            }
          } else
            b.peck = 0;
        }
        bool eat = b.peck > 0;
        if (eat) pk = std::max(0.f, sinf(b.pt * 13)) * (sinf(b.pt * 3.1f + i) > -.35f ? 1.f : 0.f);
        b.peck = eat ? std::max(.01f, damp(b.peck, pk, 30, dt)) : damp(b.peck, 0, 20, dt);
        if (len(b.v) > .05f) b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-9 * dt));
        if ((tick + i) % 6 == 0) {
          for (auto &n : folk())
            if (n.on && n.sp > .3f) {
              vec3 a = flat(b.p - n.p);
              float L = len(a), m = n.kit & KT_DOG ? 1.7f : n.sp > 2 ? 1.5f : .95f;
              if (L < m && L > .01f && fabsf(n.p.y - b.p.y) < .5f) {
                if ((L < .45f || n.sp > 2 || n.kit & KT_DOG) && b.scare <= 0)
                  b.scare = .05f;
                else {
                  vec3 u = a / L;
                  if (openGround(b.p + u * .3f)) {
                    b.v = u * .75f;
                    b.t = std::max(b.t, .3f);
                    b.peck = 0;
                  }
                }
              }
            }
          for (auto &c : cars.v)
            if (c.on && fabsf(c.p.x - b.p.x) < 12 && fabsf(c.p.z - b.p.z) < 12 && len(c.v) > 1.5f && len(c.p - b.p) < 3.2f + len(c.v) * .45f && b.scare <= 0)
              b.scare = r.r(.01f, .2f);
        }
        b.p += b.v * dt;
        if ((tick + i) % 4 == 0) b.home.y = W.ground(b.p.x, b.p.z, b.p.y + .3f).y;
        b.p.y = damp(b.p.y, b.home.y, 12, dt);
        b.fly = damp(b.fly, 0, 9, dt);
        b.flap += len(b.v) * 42 * dt;
        if (ds < 1.6f + spd * .28f && spd > 1.2f && fabsf(b.p.y - me.y) < 2.5f && b.scare <= 0) b.scare = .01f + r.r(0, .10f) * ds;
        if (len(b.p - loud) < boom && b.scare <= 0) b.scare = r.r(.02f, .3f);
        if (b.scare > 0 && b.scare - dt <= 0) {
          b.scare = -1;
          vec3 aw = norm(flat(b.p - me) + flat(r.dir()) * 1.2f);
          b.v = {aw.x * 3.2f, r.r(3.6f, 5.2f), aw.z * 3.2f};
          b.st = 1;
          b.t = r.r(4.5f, 8.5f);
          b.tgt = roost(b.home);
          b.peck = 0;
          if (ds < 40) scared = true, rise = b.p;
          for (auto &o : bird)
            if (o.st == 0 && o.scare <= 0 && len(o.p - b.p) < 1.6f) o.scare = r.r(.06f, .35f);
        }
      } else {  // in the air: wheel around together, then glide back down
        bool down = b.t < 0;
        if (down && b.t > -.1f && len(b.tgt - me) < 5 && spd > 1) b.t = 1.5f;
        float a = gTime * .55f + (i % 7) * .16f + b.home.x, rad = 9 + (i % 5) * .8f;
        vec3 tgt = down ? b.tgt + vec3{0, std::max(0.f, len(flat(b.tgt - b.p)) * .55f - .4f), 0}
                        : b.home + vec3{cosf(a) * rad, 8.5f + (i % 4) * .7f, sinf(a) * rad * .7f},
             to = tgt - b.p;
        float L = len(to), vm = down ? std::min(6.5f, L * 1.7f + .5f) : 7.f;
        b.v = damp(b.v, norm(to) * vm, down ? 3.2f : 1.5f, dt);
        if ((tick + i) % 5 == 0) {
          float top = W.ground(b.p.x + b.v.x * .2f, b.p.z + b.v.z * .2f, b.p.y + 6).y;
          b.top = b.p.y < top + .25f && len(flat(b.tgt - b.p)) > .3f ? 26.f : 0;
          b.low = W.ground(b.p.x, b.p.z, b.p.y + .2f).y;
        }
        b.v.y += b.top * dt;
        b.p += b.v * dt;
        b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-8 * dt));
        bool glide = !down && b.v.y < .4f && sinf(gTime * .9f + i) > .2f;
        b.flap += dt * (glide ? 6 : 36);
        b.fly = damp(b.fly, 1, 14, dt);
        b.p.y = std::max(b.p.y, b.low);
        if (down && len(b.p - b.tgt) < .12f) {
          b.st = 0;
          b.home.y = b.p.y;
          b.v = {0, 0, 0};
          b.t = r.r(.4f, 1.4f);
          b.peck = 0;
          b.scare = -1;
        }
      }
    }
    if (scared) {
      const float p = r.r(.92f, 1.1f);
      if (fabsf(gTime - wingT) > .35f) {
        wingT = gTime;
        noiseAt(SX_FLUTTER, rise, .55f, p);
      }
    }  // they go up one after another, but it is one rush of wings
  }
  // ---- the crowd beyond ----
  // Past a few dozen metres people are only figures: they follow the pavement and the lights and nothing else. One who comes close becomes somebody, and
  // somebody who wanders off becomes a figure again.
  enum FarBits { FG_JOG = 16, FG_STILL = 32, FG_TOUR = 64, FG_RUN = 128 };
  struct Fig {
    int link = -1, next = -1, look = 0, id = 0, kit = 0, mate = -1;
    float s = 0, lat = 0, want = 1.3f, v = 0, wait = 0, to = 0, pace = 6;
  };  // mate: the figure he walks behind. to: where he would rather walk, to pass a lamp post
  Fig fig[FAR_N];
  int figs = 0;
  float rIn = 60, rOut = 130, wantIn = 30, wantFar = 100;  // rIn: people live within, rOut: figures within
  vec3 spot(const WalkNet::Link &l, float s, float lat) const { return l.p + l.d * s + side(l.d) * lat; }
  static float figPhase(int kit, float s, float scale) { return kit & (FG_JOG | FG_RUN) ? s * TAU / strideOf(kit & FG_RUN ? 4.5f : 3.1f) : s * 4.75f / scale; }
  int blank() const {
    for (int i = 0; i < FAR_N; i++)
      if (fig[i].link < 0) return i;
    return -1;
  }
  void lose(int i) {
    for (Fig &o : fig)
      if (o.mate == i) o.mate = -1;
    fig[i].link = -1;
  }

  void newcomer(bool now) {
    int i = blank();
    float s, lat;
    vec3 p;
    if (i < 0) return;
    int id = somewhere(now ? rIn : spd > 6 ? rIn + 25 : rIn, rOut, s, lat, p);
    if (id < 0 || (!now && len(p - me) < rOut - 9 && (seen(p) || (spd > 8 && len(p - me) < 80)))) return;
    // Separate both directions of the same walk, even before the full
    // steering simulation takes over. A companion needs a clear strip too.
    const auto &walk=at(id);
    auto open=[&](float lateral){
      for(const Fig &q:fig){
        if(&q==&fig[i] || (q.link!=id && q.link!=walk.rev))continue;
        float ds=q.link==id?q.s-s:walk.len-q.s-s;
        if(fabsf(ds)>.86f)continue;
        float dl=(q.link==id?q.lat:-q.lat)-lateral;
        if(ds*ds+dl*dl<.68f)return false;
      }
      return !blocked(spot(walk,s,lateral),.26f);
    };
    if(!open(lat))return;
    Npc n;
    n.link = id;
    n.p = p;
    n.dir = at(id).d;
    n.yaw = toYaw(n.dir);
    n.lat = lat;
    cast(n);
    Fig &f = fig[i];
    f = Fig();
    f.link = id;
    f.s = s;
    f.lat = f.to = n.lat;
    f.want = n.jog ? 3.1f : n.want;
    f.look = n.lk;
    f.kit = n.kit | (n.jog ? FG_JOG : 0) | (n.tourist ? FG_TOUR : 0);
    f.id = ++ids & 0x7fff;
    figs++;
    if (n.jog || n.kit || n.tourist || !r.chance(.24f)) return;
    int m = blank();
    if (m < 0 || !open(f.lat+(f.lat>0?-.68f:.68f))) return;
    Look k = companion(districtAt(p));
    if (k.bag > 1) k.bag = 0;
    k.hold = 0;
    f.want = std::min(f.want, 1.25f);
    Fig &o = fig[m];
    o = f;
    o.look = gWardrobe.put(k);
    o.id = ++ids & 0x7fff;
    o.mate = i;
    o.lat = o.to = f.lat + (f.lat > 0 ? -.68f : .68f);
    if (gEnv.rain > .3f) o.kit |= KT_UMBRELLA;
    figs++;
  }
  // A figure is close enough to be looked at: gives him a body. The two of a pair come together.
  bool promote(int i) {
    Fig &f = fig[i];
    if (f.mate >= 0 && fig[f.mate].link >= 0) return promote(f.mate);
    int m = -1;
    for (int k = 0; k < FAR_N; k++)
      if (fig[k].link >= 0 && fig[k].mate == i) m = k;
    int a[2] = {i, m}, who[2] = {-1, -1};
    for (int k = 0; k < 2; k++) {
      if (a[k] < 0) continue;
      Fig &g = fig[a[k]];
      int q = slot();
      if (q < 0) break;
      const auto &l = at(g.link);
      vec3 p = spot(l, g.s, g.lat);
      if (!stand(p)) {
        p = spot(l, g.s, 0);
        if (!stand(p)) break;
      }
      if (carAt(p, .3f) >= 0 || crowded(p, .45f)) break;
      Npc &n = npc[q];
      n = Npc();
      n.on = true;
      n.id = g.id;
      n.lk = g.look;
      n.look = gWardrobe[g.look];
      n.link = g.link;
      n.lat = g.lat;
      n.p = p;
      n.gy = p.y;
      n.dir = l.d;
      n.yaw = n.face = toYaw(l.d);
      n.want = g.want;
      n.v = l.d * g.v;
      n.sp = g.v;
      n.phase = figPhase(g.kit, g.s, n.look.scale);
      n.kit = g.kit & 15;
      n.jog = g.kit & FG_JOG;
      n.tourist = g.kit & FG_TOUR;
      n.guts = r.f();
      n.jay = r.chance(.42f);
      n.stopT = r.r(2, 30);
      if (n.kit & KT_DOG) {
        n.pet = p + l.d * .8f;
        n.petYaw = n.yaw;
      }
      if (g.kit & FG_RUN) {
        n.dread = .05f;
        n.from = p - l.d * 9;
        n.fuss = 5;
      }
      who[k] = q;
    }
    if (who[0] < 0) return false;
    if (who[1] >= 0) pair(who[0], who[1], fig[m].lat - f.lat);
    if (who[1] >= 0) fig[m].link = -1, figs--;
    lose(i);
    figs--;
    return true;
  }
  // And back again. Only somebody who is simply walking along.
  bool demote(int i) {
    Npc &n = npc[i];
    if (n.mode != M_WALK || n.link < 0 || n.rag >= 0 || n.dread > 0 || n.stun > 0 || n.limp > 0 || n.puppet || n.vendor || n.post >= 0 || n.car >= 0 ||
        n.want == 0 || n.hp < .7f || n.cheer > .1f)
      return false;
    if (n.mate >= 0 && !n.lead) return demote(n.mate);
    int m = n.mate, a = blank();
    if (a < 0) return false;
    if (m >= 0 && (npc[m].mode != M_WALK || npc[m].rag >= 0)) return false;
    auto put = [&](int k, const Npc &q) {
      Fig &f = fig[k];
      const auto &l = at(n.link);
      f = Fig();
      f.link = n.link;
      f.s = clampf(dot(q.p - l.p, l.d), 0, l.len);
      f.lat = clampf(dot(q.p - l.p, side(l.d)), l.lo - 1, l.hi + 1);
      f.want = q.want;
      f.to = f.lat;
      f.v = q.sp;
      f.look = q.lk;
      f.id = q.id;
      f.kit = q.kit | (q.jog ? FG_JOG : 0) | (q.tourist ? FG_TOUR : 0);
      figs++;
    };
    put(a, n);
    if (m >= 0) {
      int b = blank();
      if (b >= 0) {
        put(b, npc[m]);
        fig[b].mate = a;
      }
      drop(m);
    }
    drop(i);
    return true;
  }
  void figures(float dt) {
    const float rain = gEnv.rain;
    for (int i = (int)(tick & 1); i < FAR_N; i += 2) {
      Fig &f = fig[i];
      if (f.link < 0) continue;
      const auto *l = &at(f.link);
      const float h = dt * 2;
      if (f.mate >= 0) {
        const Fig &o = fig[f.mate];
        if (o.link < 0)
          f.mate = -1;
        else {
          f.link = o.link;
          f.s = o.s;
          f.v = o.v;
          f.kit = (f.kit & ~(FG_STILL | FG_RUN)) | (o.kit & (FG_STILL | FG_RUN));
        }
      } else {
        float want = f.kit & FG_RUN ? 4.5f : f.want;
        if (l->kind == WalkNet::CROSS) want = std::max(want, 1.5f);
        if (f.s > l->len - .1f) {
          if (f.next < 0) {
            f.next = choose(f.kit & FG_JOG, f.link);
            if (at(f.next).kind == WalkNet::CROSS && at(f.next).nd < 0 && l->kind == WalkNet::CROSS) f.next = l->rev;
            f.wait = 0;
          }
          const auto &x = at(f.next);
          bool go = x.kind != WalkNet::CROSS || x.nd < 0 || f.kit & FG_RUN || gMap.walk(x.nd, x.ph, gTime, clampf(x.len / 1.6f - 2, 4, 8));
          if (go) {
            f.link = f.next;
            f.next = -1;
            f.s = 0;
            l = &x;
            f.to = clampf(f.to, x.lo, x.hi);
          } else {
            want = 0;
            if ((f.wait += h) > 50) f.next = -1;
          }
        }
        // Keep the cheaper distant walkers separated while queuing for a
        // signal. Sample the gap in staggered groups only near a junction.
        if (l->kind!=WalkNet::CROSS && f.s>l->len-15 && f.s<=l->len-.1f && !(f.kit&FG_RUN)) {
          if (((tick/2+i)%8)==0) {
            f.pace=6;
            for (const Fig &ahead:fig) {
              if (ahead.link!=f.link || ahead.mate==i || fabsf(ahead.lat-f.lat)>.56f) continue;
              float gap=ahead.s-f.s;
              if(gap>0 && gap<2.1f)
                f.pace=std::min(f.pace,std::max(0.f,ahead.v+2.6f*(gap-.85f)));
            }
          }
          want=std::min(want,f.pace);
        } else f.pace=6;
        if (want == 0) f.v = 0;
        f.v = damp(f.v, want, 5, h);
        f.s += f.v * h;
        f.lat += clampf(f.to - f.lat, -.6f * h, .6f * h);
        f.kit = f.v < .1f ? f.kit | FG_STILL : f.kit & ~FG_STILL;
        if (f.kit & FG_RUN && (f.wait += h) > 9) f.kit &= ~FG_RUN, f.wait = 0;
      }
      if ((tick / 2 + i) % 16 == 0) {
        const auto &q = at(f.link);
        if (f.v > .5f && f.mate < 0 && q.kind != WalkNet::CROSS && blocked(spot(q, std::min(q.len, f.s + 2), f.to), .3f))
          for (float o : {.7f, -.7f, 1.4f, -1.4f, 2.1f, -2.1f})
            if (f.to + o > q.lo && f.to + o < q.hi && !blocked(spot(q, std::min(q.len, f.s + 2), f.to + o), .3f)) {
              f.to += o;
              break;
            }
        float d = len(flat(spot(at(f.link), f.s, f.lat) - me));
        if (rain > .3f && !(f.kit & (15 | FG_JOG)) && f.id % 3) f.kit |= KT_UMBRELLA;
        if (rain < .1f) f.kit &= ~KT_UMBRELLA;
        if (d > rOut + 7 || fabsf(at(f.link).p.y - me.y) > 30) {
          lose(i);
          figs--;
        } else if (d < rIn && f.mate < 0 && !promote(i) && d < rIn - 9 && f.s > 1 && at(f.link).kind != WalkNet::CROSS && !makeRoom()) {
          f.link = at(f.link).rev;
          f.s = at(f.link).len - f.s;
          f.lat = -f.lat;
          f.to = -f.to;
          f.next = -1;
        }
      }
    }
  }
  // All bodies are taken and one more is needed: somebody strolling at the edge gives his up.
  bool makeRoom() {
    int b = -1;
    float bd = rIn - 12;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].mode == M_WALK) {
        float d = len(npc[i].p - me) + (seen(npc[i].p) ? 0 : 20);
        if (d > bd) {
          bd = d;
          b = i;
        }
      }
    return b >= 0 && slot() < 0 && demote(b);
  }
  int tally() {
    count = 0;
    for (auto &n : folk()) count += n.on;
    return count;
  }
  void fill() {
    for (Fig &f : fig) f.link = -1;
    figs = 0;
    staff(true);
    sidewalk(true);
    for (int k = 0; k < 900 && tally() < wantIn; k++) arrive(true);
    for (Npc &n : folk())
      if (n.on && n.mode == M_WALK) n.stopT *= r.f();
    for (int k = 0; k < 2400 && figs < wantFar; k++) newcomer(true);
  }
  void populate(float dt) {
    if (tick % 60 == 0) {
      tally();
      staff(false);
      for (auto &q : folk())
        if (q.on && q.lk >= 0) gWardrobe.worn[q.lk] = gTime;
      for (auto &q : fig)
        if (q.link >= 0) gWardrobe.worn[q.look] = gTime;
    }
    int i = (int)(tick % NPC_N);
    Npc &n = npc[i];
    if (n.on && !n.puppet) {
      vec3 d = n.p - me;
      float L = len(flat(d));
      const bool hid = L > 24 && !seen(n.p);
      if (L > rIn + 5 && demote(i))
        count--;
      else if (L > rIn + 45 || fabsf(d.y) > 40 || (hid && (L > rIn + 8 || (spd > 7 && L > 45) || count > wantIn + 14 || n.downT > 40))) {
        drop(i);
        count--;
      } else if (n.on && gEnv.rain > .3f && !n.kit && !n.jog && n.mode == M_WALK && (!n.hold||n.hold==HD_RAIN) && !n.look.hold && r.chance(.08f))
        shelter(n);
      else if (gEnv.rain < .1f)
        n.kit &= ~KT_UMBRELLA;
    }
    // Fill the gap behind the camera when walking or getting out of a car.
    if (count < wantIn * .92f && count < NPC_N - 5 && arrive(false) >= 0) count++;
    if (figs < wantFar)
      for (int k = 0; k < (spd > 8 ? 6 : 3) && figs < wantFar; k++) newcomer(false);
    figures(dt);
  }

  // One tick of everybody. Returns the slot of someone the player ran into, or -1.
  int step(float dt, vec3 sp, vec3 sv, bool bailed) {
    tick++;
    float jump = len(sp - me);
    me = sp;
    mv = sv;
    spd = len(flat(sv));
    bool fresh = jump > 30;
    if (fresh) reset();
    if (fresh || ((W.version != seenVer || len(flat(me - seenAt)) > 28) && tick % 12 == 0)) survey();
    if (fresh || len(flat(me - poolAt)) > 10 || tick%720==0) poll();
    hear(dt, bailed);
    if (tick % 3 == 0) threats(dt * 3);
    if (fresh)
      fill();
    else
      populate(dt);
    hushT -= dt;
    fightT -= dt;
    windowTrade();
    if(!fresh && (tick%48)==16)sidewalk(false);
    if(!exchange())chatter();
    int hit = -1;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && person(i, dt, bailed)) hit = i;
    apart(dt);
    flock(dt);
    return hit;
  }
  void write(Snap &s) const {
    for (int i = 0; i < NPC_N; i++) {
      const Npc &n = npc[i];
      NpcS o;
      if (!n.on) {
        s.npc[i] = o;
        continue;
      }
      o.id = (int16_t)n.id;
      o.look = (int16_t)n.lk;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.react = n.react;
      o.cheer = n.cheerPose;
      o.gone = n.gone;
      o.phone = n.phone;
      o.talk = n.talk;
      o.clap = n.clapPose;
      o.gaze = n.gaze;
      o.hold = (int8_t)n.hold;
      o.kit = (int8_t)n.kit;
      o.pet = n.pet;
      o.petYaw = n.petYaw;
      o.petPh = n.petPh;
      o.a = n.a;
      o.b = n.b;
      if(n.mode==M_STAND && n.act==AC_VEND){
        o.a=n.handOff;
        o.b=n.handSide;
      } else if(n.mode==M_ACT&&n.act==AC_BUY){
        o.a=n.t;
        o.b=n.t-.55f*n.fuss;
      }
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)n.rag;
        s.rag[n.rag].npc = (int16_t)i;
        s.rag[n.rag].k = rag[n.rag].skel(n.look);
        s.npc[i] = o;
        continue;
      }
      switch (n.mode) {
        case M_FLEE:
        case M_CHASE:
          o.pose = PK_RUN;
          o.b = n.mode == M_FLEE && n.limp <= 0 ? .85f * sat(n.t) * (n.id % 3 ? 1.f : 0.f) : 0;
          if (n.limp > 0 || n.sp < 2) o.pose = PK_NONE;
          break;
        case M_COWER:
          o.pose = PK_COWER;
          break;
        case M_HANDS:
          o.pose = PK_HANDSUP;
          break;
        case M_SIT:
          o.pose = PK_SIT;
          break;
        case M_DOWN:
          o.pose = PK_FALLEN;
          o.a = .5f;
          break;
        case M_FIGHT:
          o.pose = n.sp > 1.2f ? PK_RUN : PK_PUNCH;
          if (n.sp > 1.2f) o.b = 0;
          break;
        case M_DIVE:
          o.hold = HD_DIVE;
          break;
        case M_GRABBED:
          o.pose = (int16_t)n.pose;
          o.item = n.sexA > 0 ? 1 : 0;
          break;
        case M_PUPPET:
          o.pose = (int16_t)n.pose;
          break;
        default:
          if (n.sp > 2.1f) {
            o.pose = PK_RUN;
            o.b = 0;
          }
      }
      s.npc[i] = o;
    }
    for (int i = 0; i < FAR_N; i++) {
      const Fig &f = fig[i];
      FarS &o = s.far[i];
      if (f.link < 0) continue;
      o.link = (int16_t)f.link;
      o.look = (int16_t)f.look;
      o.id = (int16_t)f.id;
      o.lat = (int8_t)clampf(f.lat * 16, -127, 127);
      o.kit = (uint8_t)f.kit;
      o.s = f.s;
    }
    for (int i = 0; i < BIRD_N; i++) {
      const Bird &b = bird[i];
      s.bird[i] = {b.st < 0 ? vec3{0, -50, 0} : b.p, b.yaw, b.flap, b.fly, b.peck};
    }
  }
  // A body with pieces missing still has to give drawPerson a whole, sane skeleton. The torso keeps its own
  // frame; the lost limbs are carried as short stubs at the shoulder or hip, so no skin is ever pulled out to
  // the flying pieces. The pieces themselves are drawn separately by goreParts from their real joints.
  static Skel goreBodySkel(const Skel &k, uint8_t gone, const Look &L) {
    Skel out = k;
    vec3 *j = out.j;
    const float s = L.scale;
    const vec3 U = norm(j[J_CHEST] - j[J_PELVIS]);
    vec3 R{0, 0, 0};
    bool have = false;
    if (!(gone & (GB_LEGL | GB_LEGR)) && len(j[J_HIPR] - j[J_HIPL]) > .02f) R = j[J_HIPR] - j[J_HIPL], have = true;
    else if (!(gone & (GB_ARML | GB_ARMR)) && len(j[J_SHR] - j[J_SHL]) > .02f) R = j[J_SHR] - j[J_SHL], have = true;
    else if (!(gone & GB_ARMR) && len(j[J_SHR] - j[J_CHEST]) > .02f) R = j[J_SHR] - j[J_CHEST], have = true;
    else if (!(gone & GB_ARML) && len(j[J_SHL] - j[J_CHEST]) > .02f) R = j[J_CHEST] - j[J_SHL], have = true;
    R -= U * dot(R, U);
    if (!have || len(R) < .01f) {
      R = cross(U, vec3{0, 0, 1});
      if (len(R) < .08f) R = cross(U, vec3{1, 0, 0});
      if (len(R) < .01f) R = {1, 0, 0};
    }
    R = norm(R);
    const vec3 N = norm(j[J_NECK] - j[J_CHEST]);
    const vec3 SC = j[J_CHEST] + N * (.085f * s);
    for (int q = 0; q < 2; q++) {
      if (!(gone & (q ? GB_ARMR : GB_ARML))) continue;
      const int S = q ? J_SHR : J_SHL, E = q ? J_ELR : J_ELL, H = q ? J_HAR : J_HAL, P = q ? J_PMR : J_PML;
      j[S] = SC + R * ((q ? 1.f : -1.f) * (L.fem ? .158f : .185f) * s);
      j[E] = j[H] = j[P] = j[S];
    }
    for (int q = 0; q < 2; q++) {
      if (!(gone & (q ? GB_LEGR : GB_LEGL))) continue;
      const int H = q ? J_HIPR : J_HIPL;
      j[H] = j[J_PELVIS] + R * ((q ? 1.f : -1.f) * .09f * s);
      j[q ? J_KNR : J_KNL] = j[q ? J_ANR : J_ANL] = j[q ? J_SOR : J_SOL] = j[q ? J_TOER : J_TOEL] = j[H];
    }
    if (gone & GB_HEAD) j[J_HEAD] = j[J_LOOK] = j[J_NECK];
    return out;
  }
  static void goreParts(MB &b, const Skel &k, const Look &L, uint8_t gone, int lod, const Mood &mood) {
    auto part = [&](int only) {
      Outfit kit = outfitFor(k, L, lod);
      kit.only = only;
      kit.cut = 0;
      kit.loose = only == 3 || only == 4;
      drawPerson(b, k, L, lod, mood, &kit);
    };
    if (gone & GB_HEAD) part(5);
    if (gone & GB_ARML) part(3);
    if (gone & GB_ARMR) part(4);
    if ((gone & (GB_LEGL | GB_LEGR)) == (GB_LEGL | GB_LEGR)) part(1);
  }
  // Everybody in view, from a snapshot. The nearest get every detail; how near counts by their size on the screen.
  void draw(MB &b, const Snap &s, const View &v) {
    const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
    const float ty = tanf(v.fov * .5f), tx = ty * R.W / std::max(1, R.H), zoom = ty / tanf(.5f) * R.coarse();
    struct D {
      float d;
      int i;
    };
    D q[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &o = s.npc[i];
      if (o.id < 0) continue;
      vec3 d = o.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f), m = L < 25 ? 3.2f : 1.4f;
      if (L > 135 || z < -m || fabsf(dot(d, rt)) > std::max(z, 0.f) * tx * 1.03f + m || fabsf(dot(d, up)) > std::max(z, 0.f) * ty * 1.03f + m + 1) continue;
      q[n++] = {L * zoom, i};
    }
    std::sort(q, q + n, [](const D &a, const D &c) { return a.d < c.d; });
    // Those behind his back may be in the picture a moment from now: a few of them each time. After a sharp turn the helpers make several heads at once.
    for (int i = gShelf.clock & 7; i < NPC_N; i += 8)
      if (const NpcS &o = s.npc[i]; o.id >= 0 && len(o.p - v.eye) < 42) expectFace(gWardrobe[o.look], 0);
    // Keep the hands and face for another storefront on full-quality streets.
    // The concurrency caps and low-cost path stay the same.
    const float detailed=R.coarse()>1?8.5f:10.25f, middle=R.coarse()>1?25.f:31.f;
    for (int k = 1; k < n && q[k].d < middle; k++) expectFace(gWardrobe[s.npc[q[k].i].look], 0, 99);
    const bool lent = gCast.on && b.out == gCast.world;
    for (int k = 0; k < n; k++) {
      const NpcS &o = s.npc[q[k].i];
      const Look &l = gWardrobe[o.look];
      const int lod = q[k].d < detailed && k < 7 ? 0 :
                      q[k].d < middle && k < 30 ? 1 : 2;
      const Skel sk = personSkel(o, l, s);
      const bool hands = q[k].d < 60 && (o.hold || o.kit || StreetCast::gear(l.streetRole)!=StreetCast::None);
      if (o.gone) {
        const Mood mood = moodOf(o);
        const Skel body = goreBodySkel(sk, o.gone, l);
        Outfit kit = outfitFor(body, l, lod);
        kit.cut = o.gone;
        drawPerson(b, body, l, lod, mood, &kit);
        goreParts(b, sk, l, o.gone, lod, mood);
        continue;
      }
      // Lift the camera off its strap. The worker must own the temporary
      // Look because this stack frame ends before its mesh may be consumed.
      const bool lifted=o.hold==HD_CAMERA&&o.phone>.5f&&(l.wear&WR_CAMERA);
      Look raised;
      if(lifted){raised=l;raised.wear&=~WR_CAMERA;}
      const Look &outfit=lifted?raised:l;
      if (lent) gCast.person(sk, outfit, !lifted, 0x1000000u | (uint16_t)o.id, lod, moodOf(o), hands ? &o : nullptr, &s, lod == 0);
      else drawPerson(b, sk, outfit, lod, moodOf(o));
      fx.feet(sk, len(o.p - v.eye));
      if (hands && !lent) carry(b, o, l, sk, s, lod == 0);
    }
    for (const FarS &o : s.far) {
      if (o.link < 0) continue;
      const auto &l = net.link[o.link];
      NpcS k;
      k.p = spot(l, o.s, o.lat / 16.f);
      vec3 d = k.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f);
      if (z < 0 || fabsf(dot(d, rt)) > z * tx + 1.5f || fabsf(dot(d, up)) > z * ty + 2) continue;
      k.yaw = toYaw(l.d);
      k.id = o.id;
      k.kit = o.kit & 15;
      const Look &w = gWardrobe[o.look];
      k.phase = figPhase(o.kit, o.s, w.scale);
      k.speed = o.kit & FG_STILL ? 0 : o.kit & FG_RUN ? 4.5f : o.kit & FG_JOG ? 3.1f : 1.4f;
      k.pet = k.p + l.d * .9f - side(l.d) * .5f;
      k.petYaw = k.yaw;
      k.petPh = o.s * 7.6f;
      Skel sk = personSkel(k, w, s);
      const bool close_ = L * zoom < 58, hands = (k.kit && L * zoom < 80) || (close_&&StreetCast::gear(w.streetRole)!=StreetCast::None);
      if (close_) fx.feet(sk, L);
      const uint32_t who = 0x2000000u | (uint16_t)o.id;
      if (lent && close_) {
        gCast.person(sk, w, true, who, 2, Mood(), hands ? &k : nullptr, &s, false);
        continue;
      }
      if (Cast::Item *t = lent ? gCast.add(who, k.p, 6) : nullptr) {
        t->sk = sk, t->look = &w;
        if (hands) t->n = k, t->s = &s;
        t->draw = [](MB &m, const Cast::Item &q) {
          drawFar(m, q.sk, *q.look);
          if (q.s) carry(m, q.n, *q.look, q.sk, *q.s, false);
        };
        gCast.done();
        continue;
      }
      if (close_) drawPerson(b, sk, w, 2);
      else drawFar(b, sk, w);
      if (hands) carry(b, k, w, sk, s, false);
    }
    for (int i = 0; i < BIRD_N; i++) {
      const BirdS &o = s.bird[i];
      vec3 d = o.p - v.eye;
      float L = len(d);
      if (L >= 55 || dot(d, f) <= -1) continue;
      const bool fine = L * zoom < 12;
      if (Cast::Item *t = lent ? gCast.add(0x3000000u | (uint32_t)i, o.p, fine ? 12 : 4) : nullptr) {
        t->lod = i, t->s = &s, t->fine = fine;
        t->draw = [](MB &m, const Cast::Item &q) { pigeon(m, q.s->bird[q.lod], q.lod, q.fine); };
        gCast.done();
      } else
        pigeon(b, o, i, fine);
    }
  }
};
static Life life;
// ---- traffic -----------------------------------------------------------------
// Everybody who drives in the neighbourhood is an Agent that follows the lanes of gMap. The ones close to the player also hold a slot in `cars`, on rails, so
// that they can be hit, stolen and heard; the rest exist only here and are handed to the vehicle renderer as extra VehS, so a car looks the same on both sides
// of that border and the streets stay full as far as one can see. Parked cars work the same way: every legal space has its car for good, and only the nearest
// ones are real. The code is in 73_traffic.inc.
struct Traffic {
  static const int AG = 608, KEEP = 14,
                   FAR_N = 30 * 29;  // agents; slots of `cars` left to others; far records kept, 30 a second for as long as a replay can reach back
  static constexpr float SIGHT = 300, GONE = 330, INF = 1e9f;
  static const uint32_t PARKED = 0x40000000;               // agents appear in the open no nearer than SIGHT; PARKED + index is the gen of a parked car
  enum Stage : uint8_t { T_DRIVE, T_HIT, T_BACK };         // on the lane; knocked off it, physics has the car; steering back to it
  enum Halt : uint8_t { H_NONE, H_BUS, H_FARE, H_GOODS };  // bus stop; a cab letting somebody in or out; a van double-parked with its hazards on
  struct Agent {
    bool on = false;
    uint8_t kind = 0;
    Stage st = T_DRIVE;
    Halt halt = H_NONE;
    int8_t drv = DR_CIVIL;
    uint32_t gen = 0;
    vec3 col;
    int car = -1;  // car: slot in cars, or -1
    int plan[4] = {-1, -1, -1, -1}, back[2] = {-1, -1};
    float s = 0, v = 0, acc = 0, want = 0;  // plan: this lane and the next three pieces of the way. s: front axle along plan[0]. want: acceleration asked for
    vec3 F, T, p, dir{1, 0, 0};
    float lat = 0, latV = 0, latT = 0, steer = 0, odo = 0;  // front and rear axle on the road, middle of the body, heading. lat: how far the front axle is
                                                            // right of the lane's middle, latT: where it should be
    float pace = 1, head = 1.2f, s0 = 2, A = 2, off = 1,
          rude = 0;  // share of the speed limit, headway, standing gap, acceleration, distance kept from the stop line, 0 polite .. 1 cab driver on a bad day
    float wait = 0, slow = 0, clear = 0, give = 0, honk = 0, panic = 0, way = 0, haltT = 0, haltS = 0, haltLat = 0, mindT = 0, sigT = 0, dive = 0, diveV = 0,
          roll = 0, tm = 0, age = 0, quiet = 0, back_ = 0, lastBack = 0, push = 0, asked = 0;
    int askLane = -1, haltLane = -1, sig = 0,
        foe = -1;  // wait: seconds held up by something other than a light; slow: seconds in this queue, red lights included; clear: a siren is behind him and
                   // he makes room by going on over the crossing, give: he stops short of it because one is coming from the side; way: seconds left of making
                   // way; back_: metres still to reverse; push: somebody in front needs him to back up; askLane: stuck and asking to be let into that lane;
                   // shut: somebody is in the way of moving over; foe: what is in front, see Ob
    uint32_t ticket = 0;
    long at = 0;
    int lights = 0;
    bool shut = false, run = false, limp = false, late = false, vacant = false;
    vec3 fear;  // at: tick of the last move    // ticket: order of entering the junction; run: going through on this yellow; late: the brakes are on
    float cd[3] = {};
    char why = 0;  // why: what the junction in front makes him wait for: l the light, x no room beyond it, c somebody crossing, y right of way (for tests).
                   // held: distance to the car ahead, the junction, anything else (for tests)
  };
  struct Ob {
    vec3 p, f, v;
    float hx, hz;
    int who, next;
  };  // something solid on or near the road, as a box. who: agent index, 1000 + slot in cars, 1200 + loose thing, 2000 + pedestrian, 3000 the player on foot
  struct Geo {
    bool line = true, level = true;
    vec3 d;
    std::vector<vec3> t;
    std::vector<float> lim;
    float vmin = 99, pr = 0, early = 0, ease = 1;
    int from = -1;
    bool shut = false;
    std::vector<int> over;
  };  // per lane: straight, flat, its direction, tangents and speed limits at its points, lowest limit, right of way, and for links the lane they leave. shut:
      // nobody drives there: it lies over another road's lane, or is a turn that would only hold others up; ease: how well the traffic gets away at the end of
      // it, 1 as usual; early: how much sooner than at its end one has to stop because a path across the junction cuts the corner; over: lanes of another road
      // that this one crosses at a flat angle without a junction
  struct Clash {
    int o;
    float a0, a1, b0, b1;
    bool merge;
  };  // where another path across the junction comes too close: stretch of this one, stretch of the other. merge: side by side for a while, not across
  struct Spot {
    vec3 p;
    float yaw = 0;
    int8_t kind = -1;
    bool locked = false;
    vec3 col;
    int car = -1;
    float gone = -INF;
  };  // a parking space and the car in it; gone: when that car was taken away
  struct FarS {
    vec3 p;
    float v, yaw, pitch, odo;
    uint32_t gen;
    int lights;
    uint8_t kind, r, g, b;
  };
  struct Ask {
    int lane, who;
    float s;
  };
  struct Act {
    int lane;
    float want;
  };
  struct Hit {
    float d = INF, v = 0;
    int who = -1;
  };
  std::vector<Agent> ag;
  std::vector<Geo> geo;
  std::vector<std::vector<Clash>> clash;
  std::vector<std::vector<float>> stops;
  std::vector<Spot> spot;
  std::vector<std::vector<int>> spotBin;
  std::vector<Act> act;
  std::vector<Ask> asks;
  std::vector<int> ord, near_;
  std::vector<int> lo, hi, touched;  // ord: agents by lane and distance; lo..hi: the part of it on each lane
  std::vector<Ob> ob;
  std::vector<int> cell;
  std::vector<std::vector<FarS>> rec;
  std::vector<float> recT;
  long recN = 0;
  std::vector<VehS> extra;
  struct Stray {
    int car;
    uint32_t gen;
    float t;
  };
  std::vector<Stray> stray;
  uint32_t slot[VEH_MAX] = {};  // gen of the car this module put in each slot of `cars`, 0 for other people's
  Rng r{313};
  long tick = 0;
  uint32_t tickets = 0;
  vec3 last{1e6f, 0, 0}, mid{1e6f, 0, 0}, spotMid{1e6f, 0, 0};
  float actT = 0, jam = 0, hum = 0, hornAt = 0, clock_ = 0, ease = 1;
  bool ready = false;
  int kerb = 0;  // ease: share of the usual traffic, set by a running job every tick. clock_: the time the drivers live in; behind gTime while the streets are
                 // being filled. kerb: parked cars close enough to want a slot
  float px_[32] = {};
  vec3 pp[32], pd[32];
  int pn = 0;
  alignas(16) float wayX[32] = {}, wayZ[32] = {};  // the same points as pp, for nearest(), and the box around them
  float lowX = 0, highX = 0, lowZ = 0, highZ = 0;
  bool straight = false;  // the way bends nowhere, so how far to the right of it something is needs no nearest point
  std::vector<int> cand;

  void init();
  void step(float dt, vec3 c);
  void drawSignals(MB &b, vec3 eye);
  void gather(const Snap &s, const View &v);  // gather fills `extra` for the renderer
  // For the police and the missions: take a car out of traffic for good (it keeps its driver and becomes VM_SIM), or give a VM_SIM car with a driver back to
  // it. The second returns false when it does not stand on a lane.
  void release(int car);
  bool adopt(int car, bool steer = false);
  bool fetch(int car);
  void sweep(vec3 p, float R);  // adopt: takes over a car with its driver, steer: also one that stands askew; fetch: somebody on foot takes what stands about;
                                // sweep: nobody within R of p any more, for places nobody can see
  int count(int *moving = nullptr) const {
    int n = 0, m = 0;
    for (auto &a : ag)
      if (a.on) {
        n++;
        m += a.v > 1;
      }
    if (moving) *moving = m;
    return n;
  }

 private:
  friend struct TrafficTest;
  void reset(vec3 c);
  void survey();
  void coverage(vec3 c);
  void eval(int id, float s, vec3 &p, vec3 &d) const;
  void along(const Agent &a, float ds, vec3 &p, vec3 &d) const;
  void sort();
  void obstacles();
  void refill(vec3 c);
  float density(int lane) const;
  bool fullEdition(int kind) const;
  int kindFor(int lane);
  bool put(int lane, float s, bool open);
  void drop(Agent &a);
  int pick(const Agent &a, int lane);
  void extend(Agent &a, int from);
  void think(int i);
  void ponder(int i, float dt);
  void move(int i, float dt);
  void stand(Agent &a);
  bool beside(const Agent &a, float lat);
  float space(const Agent &a, int me, float way, int *who = nullptr) const;
  Hit probe(const Agent &a, float lat, float margin);
  float junction(Agent &a, float &hold);
  void gather_(const Agent &a, float reach);
  int nearest(float x, float z, float &best) const;
  bool change(int i, int to, float gain);
  void promote(vec3 c);
  void sync(int i, float dt);
  void crashed(int i, float dt);
  bool rejoin(Agent &a);
  void getOut(Agent &a, int mood);
  void parked(vec3 c);
  void hear(vec3 c);
  void blow(Agent &a, float loud);
  void record();
  float rearOf(const Agent &a) const { return VEH[a.kind].axF + VEH[a.kind].half.x; }
  float noseOf(const Agent &a) const { return VEH[a.kind].half.x - VEH[a.kind].axF; }
  static bool seen(vec3 p, float reach = INF);
  static uint8_t b8(float x) { return (uint8_t)clampf(x * 255 + .5f, 0, 255); }
};
static Traffic traffic;
