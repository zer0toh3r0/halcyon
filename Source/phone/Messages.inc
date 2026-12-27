struct Friend {
  Str name, addr, trade;
  int c = 0;
};
const Friend FRIENDS[] = {{"Mina", "mina@hotslices.gl", "Pies, plans", 0xe8467c},
                          {"Murray", "murray@tenthavecabs.gl", "Cabs since 1961", 0xe0a010},
                          {"Lorraine", "lorraine@cleanhands.gl", "Finds cars", 0xb0407a},
                          {"Mo", "mo@sixminutes.gl", "Messenger", 0x1a9a8a},
                          {"Vic Lazlo", "vic@onetakepictures.gl", "Director", 0x9a8050},
                          {"Chip", "chip@lottparking.gl", "Attendant, florist", 0xd0a810},
                          {"Preston Lott", "preston@lottparking.gl", "The LOT in LOTT", 0x8a8470},
                          {"Ominous Industries", "os@ominous.gl", "Makers of this phone", 0x5a48d8},
//#native
                          {"Marcy Klein", "marcy@headhunt.gl", "Night dispatch", 0x5d7a12}
//#end
};
enum { BOX_IN = 0, BOX_SENT, BOX_DRAFT, BOX_BIN };
const Str BOX_NAME[] = {"Inbox", "Sent", "Drafts", "Bin"};
struct Letter {
  int box = 0, who = 0;
  bool read = false, has = false;
  Str subject, text, when;
  Item it;
};
struct Due {  // an answer on its way
  num t = 0;
  int who = 0;
  Str subject, text;
};
struct Mbox {
  bool made = false, writing = false, pick = false;
  int box = 0, at = -1, who = -1, field = 0, count = 0;
  Str subject, text;
  bool has = false;
  Item it;
};
Mbox B;
Vec<Letter> letters;  // newest first
Vec<Due> due;
Scroll mailRoll, textRoll;

void post(int who, const Str &subject, const Str &text, const Str &when, bool seen = false) {
  Letter l;
  l.who = who;
  l.subject = subject;
  l.text = text;
  l.when = when;
  l.read = seen;
  front(letters, l);
}
void mailMake() {
  if (B.made) return;
  B.made = true;
  post(5, "not work", "Dex,\n\nplease do not tell Mr. Lott I wrote this. A ranunculus is not a rose. People say \"nice rose\" and I have to stand there in a vest and nod.\n\nI am thinking of a shop. Small. No parking.\n\nChip", "Mon", true);
  post(6, "YOUR CURB", "To the individual who drives:\n\nThe curb outside your residence has been measured. It is a very good curb. I intend to own it.\n\nCordially, and with cones,\nPreston Lott\nI put the LOT in LOTT", "Mon", true);
  post(4, "Dailies", "My boy!\n\nI have watched the footage forty times. The hydrant is a revelation. Can you do it again but SADDER?\n\nBring the phone. Photograph everything. Put it on that strip of yours and send me what comes out. I want to hear what a fire escape sounds like.\n\nVic", "Tue", true);
  post(3, "six minutes", "yo dex\n\nthe Weir to the Curve in six minutes flat today. nobody believes me. if you have the map open send me a place, any place, I will be there before the letter is.\n\nmo", "Tue");
  post(2, "Something with a warm engine", "Darling,\n\nthere is a green coupe at Silk Steps whose owner has not looked at it since August. I am only mentioning it.\n\nMother says you never write. Write.\n\nL.", "Wed");
  post(1, "HOW DO I TURN OFF CAPITALS", "KID\n\nMY NEPHEW GAVE ME ONE OF THESE FOLDING TELEPHONES. IT HAS A PINEAPPLE ON IT. SOMEBODY BIT IT. I AM RETURNING IT.\n\nCALL ME. I CANNOT FIND THE PART THAT CALLS.\n\nMURRAY", "08:12");
  post(0, "Friday, on the roof", "Dex!\n\nBlock party, Friday, our roof. I have forty pies, one extension cord and no music. YOU are the music. Make something in Sublevel. Loud, but Mrs. Ortiz on three has to like it too.\n\nMail me a beat and I will put it on the speakers.\n\nMina", "09:40");
  post(7, "Welcome to your IFONE", "Hello,\n\nthank you for unfolding.\n\nThis phone has one feature we are proud of. We call it The Strip. A Moebius strip has only one side, so there is no \"other app\": what one makes, all can use. A photo is a bassline. A beat is a garden. A sum is a tempo.\n\nTouch the small turning band at the top of any app to put things on and take them off.\n\nLetters written here stay here. This phone is not connected to anything, and we think that is a feature too.\n\nOminous Industries", "09:41");
}
int mailUnread() {
  mailMake();
  int n = 0;
  for (const Letter &l : letters)
    if (l.box == BOX_IN && !l.read) n++;
  return n;
}
bool says(const Str &t, const Str &w) { return find(t, w) >= 0; }
Str answer(int who, const Str &text, bool has, const Item &it, int n) {  // what they make of it
//#native
  if (who == 8) {
    const Str m[] = {"I said not to reply.", "This has been printed, stapled and ignored.", "Per our agreement, letters are billed at $2 each. You are at $4.", "I am eating lo mein over your letter. It is improving."};
    return has ? "Attachment received. I put it on the fax, face down." : m[n % 4];
  }
//#end
  const Str t = lower(text);
  if (has) {
    const Str k = ITEM_NAME[it.kind];
    if (who == 0) return it.kind == IT_BEAT ? "I put \"" + it.name + "\" on the big speakers. Mrs. Ortiz came down. Mrs. Ortiz is DANCING. Bring a jacket on Friday, we are going late." : "A " + k + "? I turned it into a flyer for the party. Everybody is asking who drew it. I said you did. You are welcome.";
    if (who == 1) return "I PRINTED YOUR " + (it.kind == IT_PHOTO ? Str("PICTURE") : it.kind == IT_PLACE ? Str("MAP") : Str("THING")) + ". IT CAME OUT AS SIXTEEN BARS. I HUNG IT UP. IT IS NOT BAD.";
    if (who == 3) return it.kind == IT_PLACE ? it.name + "? already here. where are you" : "taped it to the handlebars. it is a good " + k + ". I ride to it now";
    if (who == 4) return "THIS. This " + k + " is the third act. I have fired the writer. He was me. Send more.";
    if (who == 5) return "I put it next to the peonies. They look taller. Is that possible? Thank you, Dex.";
    if (who == 6) return "I have received your so-called " + k + ". My lawyers are listening to it. One of them is tapping her foot. This changes NOTHING.";
    if (who == 2) return "How thoughtful, darling. Mother has it on the mantel, between the trophies and the hubcaps.";
    return "Received: one " + k + ", sixteen values, one side. Everything is in order.";
  }
  if (says(t, "love") || says(t, "miss")) return who == 1 ? "I AM NOT CRYING. IT IS THE ONIONS. I AM AT WORK. THERE ARE NO ONIONS." : who == 6 ? "Flattery will not save your curb. Say it again, though." : "Stop it. Also, do not stop it. Me too.";
  if (says(t, "party") || says(t, "friday") || says(t, "roof")) return who == 0 ? "Eight o'clock. Bring the music and something to sit on. NOT the bus bench again." : who == 5 ? "Am I invited? I would bring flowers. I would bring SO many flowers." : who == 6 ? "A gathering on a roof? Is there PARKING on it?" : who == 1 ? "I WILL COME. I WILL BRING THE CHAIR FROM THE CAB." : "Would not miss it. What should I bring besides trouble?";
  if (says(t, "car") || says(t, "cab") || says(t, "drive")) return who == 2 ? "Green light to yellow, darling, never yellow to red. And check the glove box. There is always something in the glove box." : who == 1 ? "FIRST GEAR IS FOR LEAVING. THIRD GEAR IS FOR LIVING. NOBODY NEEDS SECOND." : "You and cars. Someday one will write back.";
  if (says(t, "photo") || says(t, "picture") || says(t, "camera")) return "Send it! Open the picture, put it on The Strip, then attach it here. I want to see.";
  if (says(t, "money") || says(t, "$") || says(t, "pay")) return who == 6 ? "Money? Now you are speaking my language. Speak it slower." : "Money comes, money goes, mostly goes. You will get yours Thursday.";
  if (says(t, "?")) return who == 0 ? "Yes. Obviously yes. What was the question?" : who == 1 ? "I READ IT TWICE. THE ANSWER IS ON CRANE ROW. IT USUALLY IS." : who == 3 ? "yes. or no. meet me at the corner and I will know" : who == 4 ? "Never ask a question on camera. BE the question." : who == 7 ? "Please see Read Me on your home screen. If the answer is not there, the question may be on the other side. There is no other side." : "I will ask Mother. She will say yes. She will say it like a no.";
  const Str a[] = {"Got it. I read it out loud to the whole kitchen. Hope that was OK.", "LETTER ARRIVED. VERY FAST. WHO DRIVES THESE THINGS.", "Noted, darling. Burn this. Oh, it is on a telephone. Well, fold it hard.", "ok. riding. more later", "I hear a monologue in this. Rain. One lamp. You. No, not you. A pigeon.", "Thank you for writing. Nobody writes to the booth.", "Your letter has been parked. It will be towed.", "Thank you. Your letter has gone round once and arrived where it started, on the other side."};
  const Str b[] = {"You write like you drive. I had to hold on to something.", "I SHOWED IT TO THE BOYS. THE BOYS SAID HMM.", "Short, elegant, slightly illegal. You are learning.", "haha. true", "Cut the middle. Keep the end. Send me the end again.", "I read it to the tulips. Mixed reactions.", "I shall answer this properly when I own your street.", "Noted. Filed. Noted again."};
  return n % 2 ? b[who] : a[who];
}
void mailTick(num dt) {
  mailMake();
  for (int i = len(due) - 1; i >= 0; i--) {
    due[i].t -= dt;
    if (due[i].t > 0) continue;
    post(due[i].who, due[i].subject, due[i].text, timeText());
    if (B.at >= 0) B.at++;
    say(FRIENDS[due[i].who].name + ": " + due[i].subject);
    blip(BL_MAIL);
    cut(due, i);
  }
}
void face2(int who, num x, num y, num r) {
  const int c = FRIENDS[who].c;
  grad(x - r, y - r, r * 2, r * 2, r, lit(c, 1.15), lit(c, .85));
//#native
  if (who == 8) {
    marcyFace(x, y, r);
    return;
  }
//#end
  if (who == 7) pineapple(x, y, r * 1.5, 0xfff0c8, 0xffd98a, 0x9fe0b0);
  else txt(sub(FRIENDS[who].name, 0, 1), x, y, r * 1.05, 13, WHITE, 0);
}
void writeNew(int who, const Str &subject) {
  B.writing = true;
  B.who = who;
  B.subject = subject;
  B.text = "";
  B.has = false;
  B.field = who < 0 ? 0 : len(subject) ? 2 : 1;
  kbMode = len(B.text) ? 0 : 1;
}
void keepDraft() {
  if (len(B.text) || len(B.subject) || B.has) {
    Letter l;
    l.box = BOX_DRAFT;
    l.who = B.who < 0 ? 7 : B.who;
    l.subject = len(B.subject) ? B.subject : Str("(no subject)");
    l.text = B.text;
    l.when = timeText();
    l.read = true;
    l.has = B.has;
    l.it = cp(B.it);
    front(letters, l);
    say("Kept in Drafts");
  }
  B.writing = false;
}
void sendNow() {
  if (B.who < 0) {
    say("Who is it for?");
    return;
  }
  if (!len(B.text) && !B.has) {
    say("There is nothing in it yet");
    return;
  }
  Letter l;
  l.box = BOX_SENT;
  l.who = B.who;
  l.subject = len(B.subject) ? B.subject : Str("(no subject)");
  l.text = B.text;
  l.when = timeText();
  l.read = true;
  l.has = B.has;
  l.it = cp(B.it);
  front(letters, l);
  Due d;
  d.t = 4 + rnd() * 4;
  d.who = B.who;
  d.subject = find(l.subject, "Re: ") == 0 ? l.subject : "Re: " + l.subject;
  d.text = answer(B.who, B.subject + " " + B.text, B.has, B.it, B.count);
  B.count++;
  due.push_back(d);
  B.writing = false;
  B.box = BOX_SENT;
  B.at = 0;
  blip(BL_SENT);
  say("Sent to " + FRIENDS[l.who].name);
}
void itemCard(const Item &it, num x, num y, num w) {
  rr(x, y, w, 62, 14, INK);
  loopArt(it, x + 12, y + 11, 110, 40);
  txt(fitTxt(it.name, 16, w - 230), x + 136, y + 22, 16, 12, PAPER);
  txt("a " + ITEM_NAME[it.kind] + " from The Strip", x + 136, y + 44, 13, 10, MUTE);
}
void composeDraw() {
  rr(0, 44, 720, 796, 0, 0xf6f4ee);
  if (hasKey(KEY_BACK)) {
    keepDraft();
    return;
  }
  if (button(16, 54, 96, 40, "Close", 0xe4e0d4, INK, 16, 20)) {
    keepDraft();
    return;
  }
  txt("New letter", 360, 74, 20, 13, INK, 0);
  if (button(606, 54, 98, 40, "Send", 0x2f6fe8, WHITE, 17, 20)) {
    sendNow();
    if (!B.writing) return;
  }
  // to
  txt("To", 24, 124, 15, 11, 0x7a7f90);
  for (int i = 0; i < 8; i++) {
    const num x = 62 + i * 81;
    const bool on = B.who == i;
    if (on) rr(x - 2, 104, 80, 66, 16, FRIENDS[i].c, .20);
    face2(i, x + 38, 126, 17);
    txt(fitTxt(i == 7 ? Str("Ominous") : FRIENDS[i].name, 12.5, 78), x + 38, 156, 12.5, on ? 13 : 10.5, INK, 0);
    if (tap(x, 104, 78, 66)) {
      B.who = i;
      if (B.field == 0) B.field = 1;
      blip(BL_TAP);
    }
  }
  ln(16, 178, 704, 178, 1, 0xd8d4c8);
  // typing goes where the caret is
  if (B.field == 0) B.field = 1;
  if (hasKey(KEY_TAB)) B.field = B.field == 1 ? 2 : 1;
  const bool ret = hasKey(KEY_ENTER), del = hasKey(KEY_BKSP);
  if (B.field == 1) {
    B.subject += typed;
    if (len(B.subject) > 46) B.subject = sub(B.subject, 0, 46);
    if (del && len(B.subject)) B.subject = sub(B.subject, 0, len(B.subject) - 1);
    if (ret) B.field = 2;
  } else {
    B.text += typed;
    if (ret) B.text += "\n";
    if (len(B.text) > 900) B.text = sub(B.text, 0, 900);
    if (del && len(B.text)) B.text = sub(B.text, 0, len(B.text) - 1);
  }
  typed = "";
  const bool blink = fmod(S.t, 1) < .55;
  txt(len(B.subject) ? B.subject : Str("Subject"), 24, 202, 19, 12, len(B.subject) ? INK : 0xa9a69c);
  if (B.field == 1 && blink) rr(26 + tw(B.subject, 19), 190, 2, 24, 1, 0x2f6fe8);
  if (tap(0, 180, 720, 42)) B.field = 1;
  ln(16, 224, 704, 224, 1, 0xd8d4c8);
  const num bot = B.has ? 500 : 568;
  if (tap(0, 226, 720, bot - 226)) B.field = 2;
  const Vec<Str> l = wrapTxt(B.text, 18, 660);
  const int room = int((bot - 236) / 25), from = imax(0, len(l) - room);
  if (!len(B.text)) txt("Write something. They will write back.", 24, 250, 18, 10, 0xa9a69c);
  for (int i = from; i < len(l); i++) txt(l[i], 24, 250 + (i - from) * 25, 18, 10.5, INK);
  if (B.field == 2 && blink) {
    const Str e = len(l) ? last(l) : Str("");
    const num tail = len(B.text) && ord(B.text, len(B.text) - 1) == 32 ? .28 * 18 : 0;
    rr(26 + tw(e, 18) + tail, 238 + (imax(1, len(l)) - 1 - from) * 25, 2, 24, 1, 0x2f6fe8);
  }
  if (B.has) {
    itemCard(B.it, 24, 500, 672);
    if (button(612, 512, 72, 38, "Remove", 0x3a3745, PAPER, 13, 12)) B.has = false;
  } else
    txt("Attach: touch Strip above", 700, 552, 13, 10, 0xa9a69c, 1);
  keyboard(580);
}
void mailDraw() {
  mailMake();
  if (B.writing) {
    composeDraw();
    return;
  }
  rr(0, 0, 720, 840, 0, 0xeae6da);
  grad(0, 0, 720, 44, 0, 0x2450cf, 0x2450cf);
  rr(0, 44, 268, 796, 0, 0xf6f4ee);
  if (hasKey(KEY_BACK)) {
    if (B.at >= 0) B.at = -1;
    else pressed.push_back(KEY_BACK);
  }
  for (int i = 0; i < 4; i++) {
    const num x = 10 + (i % 2) * 125, y = 54 + idiv(i, 2) * 40;
    const bool on = B.box == i;
    rr(x, y, 121, 34, 17, on ? 0x2f6fe8 : 0xe4e0d4);
    int n = 0;
    for (const Letter &l : letters)
      if (l.box == i && (i != BOX_IN || !l.read)) n++;
    txt(BOX_NAME[i] + (n ? " " + str(n) : Str("")), x + 60, y + 17, 15, 12, on ? WHITE : INK, 0);
    if (tap(x, y, 121, 34)) {
      B.box = i;
      B.at = -1;
      mailRoll.y = 0;
      blip(BL_TAP);
    }
  }
  Vec<int> show;
  for (int i = 0; i < len(letters); i++)
    if (letters[i].box == B.box) show.push_back(i);
  const num lh = 614;
  scroll(mailRoll, 0, 138, 268, lh, len(show) * 88.0);
  clip(0, 138, 268, lh);
  for (int i = 0; i < len(show); i++) {
    Letter &l = letters[show[i]];
    const num y = 138 + i * 88 - mailRoll.y;
    if (y < 40 || y > 760) continue;
    const bool on = B.at == show[i];
    if (on || held(0, y, 268, 88)) rr(6, y + 3, 256, 82, 14, 0x2f6fe8, on ? .16 : .08);
    face2(l.who, 34, y + 32, 19);
    if (!l.read) disc(14, y + 14, 5, 0x2f6fe8);
    txt(fitTxt((B.box == BOX_SENT ? "to " : "") + FRIENDS[l.who].name, 16, 134), 62, y + 21, 16, l.read ? 11 : 14, INK);
    txt(l.when, 256, y + 21, 12, 10, 0x8a8f9e, 1);
    txt(fitTxt(l.subject, 14.5, 194), 62, y + 42, 14.5, l.read ? 10.5 : 13, INK);
    const Vec<Str> w = wrapTxt(l.text, 13, 192);
    Str first;
    for (const Str &q : w)
      if (!len(first) && len(q) > 9) first = q;
    txt(fitTxt(first, 13, 194), 62, y + 62, 13, 9.5, 0x7a7f90);
    ln(62, y + 87, 260, y + 87, 1, 0xdeDACE);
    if (gestureInside(0, 138, 268, lh) && tap(0, y, 268, 88)) {
      blip(BL_TAP);
      B.at = show[i];
      l.read = true;
      textRoll.y = 0;
      if (B.box == BOX_DRAFT) {
        const Letter q = cp(l);
        cut(letters, show[i]);
        writeNew(q.who, q.subject);
        B.text = q.text;
        B.has = q.has;
        B.it = cp(q.it);
        B.at = -1;
        break;
      }
    }
  }
  unclip();
  if (!len(show)) txt("Empty", 134, 260, 17, 11, 0x9a9fae, 0);
  if (button(12, 762, 244, 48, "+  New letter", 0x2f6fe8, WHITE, 18, 24)) {
    writeNew(-1, "");
    return;
  }
  ln(268, 44, 268, 840, 1, 0xd0ccc0);
  if (B.at < 0 || B.at >= len(letters)) {
    pineapple(494, 320, 170, 0xe6d9b4, 0xdccba0, 0xc9cdb4);
    txt("Nothing open", 494, 450, 22, 12, 0x8a8f9e, 0);
    para("This mailbox works without a network. Letters stay on this phone. The people in it answer in a few seconds.", 324, 476, 15.5, 10, 0x9a9fae, 340, 23);
    return;
  }
  const Letter l = cp(letters[B.at]);
  const Friend &f = FRIENDS[l.who];
  para(l.subject, 296, 60, 25, 13, INK, 396, 31);
  const num hy = 60 + len(wrapTxt(l.subject, 25, 396)) * 31 + 34;
  face2(l.who, 320, hy, 23);
  txt((l.box == BOX_SENT ? "To " : "") + f.name, 356, hy - 10, 18, 13, INK);
  txt(f.addr, 356, hy + 12, 13.5, 10, 0x7a7f90);
  txt(l.when, 700, hy - 10, 14, 10, 0x7a7f90, 1);
  ln(292, hy + 36, 700, hy + 36, 1, 0xd0ccc0);
  const num ty = hy + 48, th = 742 - ty, need = len(wrapTxt(l.text, 17.5, 392)) * 25 + (l.has ? 90 : 0) + 20;
  scroll(textRoll, 270, ty, 450, th, need);
  clip(270, ty, 450, th);
  const num used = para(l.text, 296, ty - textRoll.y, 17.5, 10.3, INK, 392, 25);
  if (l.has) itemCard(l.it, 296, ty + used + 14 - textRoll.y, 392);
  unclip();
  scrollBar(textRoll, 712, ty, th, need);
  if (l.box != BOX_BIN) {
    if (button(292, 762, 190, 48, l.box == BOX_SENT ? "Write again" : "Reply", 0x2f6fe8, WHITE, 18, 24)) {
      writeNew(l.who, find(l.subject, "Re: ") == 0 ? l.subject : "Re: " + l.subject);
      return;
    }
    if (button(590, 762, 114, 48, "Bin", 0xd8d3c4, INK, 17, 24)) {
      letters[B.at].box = BOX_BIN;
      B.at = -1;
      return;
    }
    if (l.has && button(492, 762, 88, 48, "Keep", PINE, INK, 17, 24)) {
      putOnStrip(l.it);
      say("Back on The Strip: " + l.it.name);
    }
  } else {
    if (button(292, 762, 190, 48, "Put back", 0x2f6fe8, WHITE, 18, 24)) {
      letters[B.at].box = BOX_IN;
      B.at = -1;
      return;
    }
    if (button(540, 762, 164, 48, "Delete for good", STOP, WHITE, 15, 24)) {
      cut(letters, B.at);
      B.at = -1;
    }
  }
}
bool mailGive(Item &it) {
  const Str t = B.writing ? B.text : B.at >= 0 && B.at < len(letters) ? letters[B.at].text : Str("");
  if (len(t) < 4) return false;
  it.kind = IT_MAIL;
  it.tint = B.writing ? 0x6f9cff : mix(FRIENDS[letters[B.at].who].c, WHITE, .2);
  it.name = B.writing ? (len(B.subject) ? B.subject : Str("My letter")) : letters[B.at].subject;
  it.data = sub(t, 0, 200);
  int k = 0;
  for (int i = 0; i < 16; i++) {  // the rhythm of the words: how long each one is
    int n = 0;
    while (k < len(t) && (ord(t, k) == 32 || ord(t, k) == 10)) k++;
    while (k < len(t) && ord(t, k) != 32 && ord(t, k) != 10) {
      k++;
      n++;
    }
    if (k >= len(t)) k = 0;
    it.loop[i] = clamp(n / 10.0, .08, 1);
  }
  return true;
}
Str mailTake(const Item &it) {
  if (!B.writing) writeNew(-1, it.name);
  B.has = true;
  B.it = cp(it);
  return "Attached: " + it.name;
}
// ============================================================================
//  CALCULATOR: a line you can read, a paper tape, and the usual functions.
//  In the line * is shown as a cross, / as a division sign, - as a minus.
// ============================================================================
