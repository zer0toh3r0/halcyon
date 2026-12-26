# HALCYON: LAST CALL

### Story bible and build brief for GRIDLOCK '02 / HALCYON

**Build:** final v1.2.2 Windows build, 26 December 2026  
**Written against:** `HALCYON.md`, `README.txt`, `gridlock.cpp`, `Preview/Districts.html`, and the final venue rooms  
**Status:** story lock v1.0 — intended to be handed whole to the build AI

> **One line:** A Lowmarket wheelman earns a favor from all six crews, then uses them to rob the bank that owns the night.
>
> **Tagline:** The house always wins. Until somebody robs it.

**Spelling note:** the build and every document call the city **HALCYON**. This pitch keeps that spelling throughout. If you later rename the city to HAYLEON, do one global replace and nothing else changes.

---

**Contents:** 0 How to use · 1 At a glance · 2 The world · 3 Cast · 4 Campaign map · 5 The 21 missions · 6 Systems contract · 7 Presentation and key scenes · 8 Build order and tests · Appendix A anchors · Appendix B source identifiers · Appendix C cut list · Appendix D build checklist.

## 0. How to use this document

This is a complete, additive campaign specification. It is written so both a human designer and an AI builder can follow it.

| Read | For |
|---|---|
| **Sections 0-3** | Pitch, tone, canon, world rules, cast, factions |
| **Section 4** | Campaign map, mission manifest, unlock order, payouts |
| **Section 5** | All 21 missions, one by one, with objectives, staging, barks and failure rules |
| **Section 6** | The systems contract: story state, IFONE, markers, Lens, venue hooks, Hours, flight, metro, Hustle, final, post-game |
| **Sections 7-8** | Presentation, key scene scripts, build order, acceptance tests |
| **Appendices** | Anchors, stations, code identifiers and the reduce-scope list |

**Golden rule for the builder:** this campaign is new content laid on top of the final build. It must not delete, replace or gate the existing 12 Halcyon jobs, the six-crew system, Hustle, HEADHUNT, flight, the venues, fast travel, the Archive Line or either city.

---

## 1. At a glance

| | |
|---|---|
| **Story title** | **HALCYON: LAST CALL** |
| **Protagonist** | **Dex**, the same Lowmarket wheelman already used in the current Halcyon jobs |
| **Setting** | Halcyon, 2087. The clock cycles 8 PM to 4:59 AM and returns to 8 PM. There is no daytime. |
| **Antagonist** | **Aurelia**, the Broker of the House, and her collection agents, **the Hours** |
| **Structure** | Three acts. Six crews. Three jobs per crew. Three act finales. **21 story missions total.** Fully linear. |
| **The prize** | **The Book** — the House's master record of who owns what in Halcyon |
| **The keys** | **Six crew markers** — one earned from each crew |
| **Finale** | **21 · LAST CALL** — a multi-stage chase from Aurum, through the Night Loop, to Quay 87, ending in a playable Kestrel flight |
| **Tone** | GTA 2: blunt, funny, mean, stylish, fast. No speeches, no moralising, no chosen-one nonsense, no good ending. |
| **New code systems** | Story state, story IFONE card, seven cast roles, hours enemy faction, first-person story Lens, story flight beacons, story Night Loop rides, marker Book UI, final clock, post-game Broker state |
| **New economy content** | **Eden Pollen** and **Aurora**, the one new Hustle product. Used by Act 3. Recommended, with a fallback in Section 6. |

**The story in one paragraph, spoilers included:**

> The House, Halcyon's bank, wants to close the Book and own all twelve corners for itself. It cannot do that without six crew markers, and no crew will give its marker to the House. Dex earns them one at a time while working for both sides of each crew rivalry. The Broker lets him, planning to have Dex spend all six markers for her and then sign the Book as her partner at 4:59. Dex takes the markers, uses them to call all six crews into Aurum, steals the Book, chases the Broker through the Night Loop to Quay 87, and writes his own name in it. He becomes the new House, and one of his first acts is to cross the six crews' debts out of the Book. The night stays exactly as it is.

### The five rules of the story

1. **The night does not end.** The sun never rises. Do not resolve the Blackout. Do not add a daylight ending. The ending is that Dex owns the dark.
2. **No branching campaign.** The story is linear from mission 01 to 21. The only player choice is who to call for backup after a marker is earned. GTA 2 did not need branches; neither does this.
3. **No old content is removed.** The 12 current jobs remain. The six crews, the 12 corners, Hustle, HEADHUNT, venues, fast travel, planes and the Archive remain.
4. **The House is not magic.** The Book is old law, paper and leverage. The markers are old custom. The rules can be explained in two lines and must never become a fantasy plot.
5. **The player is not a hero.** Dex is a crook who wants to own the night. He does not save Halcyon. He takes it. Some people are better off; that is a side effect, not a mission statement.

### Feature coverage map

Everything named in the final build appears in the story. This table is the quickest way to check that nothing was left out.

| Feature in the build | How LAST CALL uses it | Where |
|---|---|---|
| Nightclubs | Velvet dance-off to reach the memory broker; Pulse used for the Act 2 ambush inside a packed club | Missions 10, 14 |
| The exchange | **Aurum** is the House's trading floor and the home of the Book. Dex has his first sit-down with the Broker there; the finale starts there | Missions 07, 21 |
| Arcade | **Extra Life**'s cabinet hides the second half of the sunrise memory; beat the machine's score to open it | Mission 09 |
| Diner | **Night Owl** at The Current is where the Aurora batch is delivered; **Night Owl** at Blackwater is the Scrappers' forward base and a siege site | Missions 16, 19 |
| Gym | **Ironworks** is the Redline meeting place; Dex must win a sparring match in its timing challenge to lift Sledge's car cleanly | Missions 01-03, 04 |
| Gallery | **Prism** is Blue Shift's front. Dex swaps a sculpture that hides a page of the Book | Missions 04-06, 05 |
| Conservatory | **Eden** grows the pollen that makes Aurora; Dex harvests it and later defends the garden from the Hours | Missions 15, 16, 17 |
| Planes | **Quay 87** flight test with a Kestrel through sky beacons; the finale ends with a Kestrel victory lap | Missions 20, 21 |
| The whole new city | Every one of the 12 districts is used. Act 1: Rustline, The Span, Spire Core, Glassworks. Act 2: Lantern Row, Lowmarket, The Stacks, Drowned Quarter. Act 3: The Current, Greenhollow, Blackwater, Cinderfields. | All acts |
| Gang system | All six crews are the cast of the campaign. Markers are earned from each. Crew call-in becomes the reward. Street truces are used for story missions. | All acts |
| Drug crafting | Volt, Surge, Halo, Veil and Prism all appear in story context; Eden Pollen and Aurora are the new Act 3 supply chain. Existing Hustle UI is reused. | Missions 01, 11, 15, 16 |
| Metro system | **Afterglow** to **Drowned Quarter** in Act 2; **The Exchange** to **Blackwater** in the finale. Reuses the existing Night Loop train, waves and infected. | Missions 13, 21 |
| First-person view | The story **Lens**: in first person (`Y`), House tags glint on objects. Used in Prism, Drowned Quarter Pulse, Eden and the final Book scene. | Missions 05, 11, 15, 21 |
| Smartphone | **IFONE** carries the Last Call story card, all story calls and texts, the marker display, crew call-in, and all next-job prompts. | Everywhere |
| Permanent night | The premise. The House closes the Book at 4:59. The final run is timed to that deadline. | All acts, especially 21 |
| The original 12 jobs | Kept as **Neighborhood Contracts**, fully playable at any time, unchanged. | Section 4.6 |

---

## 2. The world under the story

### 2.1 The night

Halcyon has been stuck at night since the Blackout. The game's own rule is the story's starting condition: 8 PM to 4:59 AM, then back to 8 PM. Nobody agrees on what the Blackout was. The old crews remember it; the young ones were born after it. The House does not explain it.

**The story must never answer why the sun stopped.** The Book's first page carries four words in Aurelia's hand: *“The sun is not collateral.”* Nothing else is said. Halcyon is not a riddle; it is a town where the lights went out and the bank stayed open.

### 2.2 The House

The House is Halcyon's only real bank. It is called **the Exchange** on contracts and **the House** in conversation. Its public floor is **Aurum**, the bright gold trading hall in Spire Core. The tickers above the counters show shares for everything: water, police weeks, neon, funerals and, if you look long enough, crew corners.

The House clears every debt in the city. The six crews execute their corner deals in the House's scrip or carry a House marker. The House does not own the corners openly; its paper owns the people who do.

**The Broker — Aurelia.** Aurelia runs the House. She has held the Book since before the Blackout. She is the only person in the city who can price a favour and a life on the same slate. She does not shout, carry a gun, or make threats she cannot invoice.

**The Hours.** The House's collection agents. Charcoal suits, gold hourglass pin, no gang colours, no turf. They are not one of the six crews and never appear on the GANGS page. They show up where the money is late. In the story, they are the recurring enemy: outside Aurum, at the gallery, at the clubs, at the diner, on the flight deck.

### 2.3 The Book and the markers

The Book is a black, brass-cornered ledger kept on the counter of Aurum. It lists the 12 corners, the six crews and every debt attached to them. At **4:59 AM**, the Book closes. At that moment — and only at that moment — ownership can be changed.

To change the Book, a holder needs two things:

1. **The Book itself**, in Aurum.
2. **All six crew markers**, placed by whoever holds them.

This is the **Halcyon Compact**, the old agreement that ended the Blackout's first night: the House would hold the ledger, and each crew would hold one key. The plaque on the Book's cover says `SIX MARKS. ONE HOUSE.` The joke is that nobody remembers which House signed it.

**Why Aurelia cannot simply take the markers:** a marker can be **earned** or **given**, never **stolen**. It is not technical magic; it is the one rule the crews still enforce with everything they have. The line the Broker uses is the simplest version: *“A marker can't be stolen, Dex. Only spent by the one who holds it.”*

**Why the crews give one to Dex:** every crew tests him for three jobs, and he passes. Each leader hands over the marker as a favour token — *“Call it in”* — not as a surrender. The leaders do not think one man can collect all six. That is their mistake. Aurelia's mistake is thinking she can stand behind the one who does.

The markers are not turf. Collecting a marker does **not** change `GANG_TURF` ownership or `gangs.member`. The campaign leaves the six-crew street system exactly where it is. The final expresses the House's ownership through the story state and post-game state, not by repainting the map.

| Marker | Crew | Edge colour | Handed over by | At the end of |
|---|---|---|---|---|
| Redline marker | REDLINE | red | Sledge | Mission 03, after WHITE KNUCKLE |
| Blue Shift marker | BLUE SHIFT | blue | Vale | Mission 06, after THE SLATE WIPE |
| Arc Riders marker | ARC RIDERS | cyan | Kilo | Mission 10, after VELVET UNDERGROUND |
| Spectres marker | SPECTRES | violet | Sable | Mission 13, after DEAD AIR |
| Acid Kids marker | ACID KIDS | lime | Moth | Mission 17, after THE GREEN CATHEDRAL |
| Scrappers marker | SCRAPPERS | orange | Wrench | Mission 20, after QUAY 87 |

### 2.4 The six crews

The crews and corners below are exactly the current build. Each leader's home venue is the place the player meets them; no new map geometry is required.

| Crew | Leader | Look | Ride | Current corners | Story home | Arc summary |
|---|---|---|---|---|---|---|
| **REDLINE** | **Sledge** | Big, red optics, grease, grey beard, leather | Vandal V8 | Furnace Lane (Rustline), Harp Tolls (The Span) | **Ironworks**, Rustline | Wants his cars and his stim money back. Hates the House but pays its interest. |
| **BLUE SHIFT** | **Vale** | Tall, precise, silver hair, blue coat, thin glasses | Vector GT | The Needle (Spire Core), The Slate (Glassworks) | **Prism**, Glassworks | Treats crime as an acquisition. Closest to the House; wants to buy the Book. |
| **ARC RIDERS** | **Kilo** | Wiry, shaved head, cyan courier suit, one leg brace | Katana XR | Marquee Steps (Lantern Row), Curve Walk (Lowmarket) | **Pulse**, Lantern Row | Moves stolen memories. Finds the last morning; wants to sell it to everyone. |
| **SPECTRES** | **Sable** | Old, violet halo, chrome jaw, long dark coat, cassette in hand | Wraith | The Comb (The Stacks), Belfry Landing (Drowned Quarter) | **Nest**, The Stacks | Remembers the Blackout. Believes the House has been buying the city's memory of morning. |
| **ACID KIDS** | **Moth** | Small, lime, patched jacket, oversized goggles, leaf stickers | Flux BMX | Weir Steps (The Current), Canopy Gardens (Greenhollow) | **Eden**, Greenhollow | Grows the only thing the House cannot print: the pollen that makes Aurora. |
| **SCRAPPERS** | **Wrench** | Heavy, orange visor, welding apron, chrome arm, tool belt | Chip | Crane Row (Blackwater), The Chimneys (Cinderfields) | **Night Owl**, Blackwater, and **Quay 87** | Keeps the carrier and the jets alive. Knows the Broker is planning to leave by air. |

**Note on the name overlap:** Redline is both a crew and the public garage venue in Cinderfields. The venue is the **Redline Garage**. The crew is **Redline**. Keep those labels distinct in dialogue and UI.

**Note on the public frontages:** The House rents space in Blue Shift's part of town, and the Redline garage sits on Scrappers' corner. That is deliberate. In Halcyon, the bank always has a better lease than the people it owns.

### 2.5 How the crews work in the campaign

- The six leaders are **story actors**, not joinable gang leaders. The pause-menu GANGS system, joining, crew income and the existing joinable AI remain unchanged.
- Each crew's three mission block is a **truce**: its street soldiers ignore Dex for the block. This is a temporary story flag. It does not change gang membership.
- The arc's crew gives Dex their marker on completion. The marker is an inventory/story item, not territory.
- Failing a story mission never costs a marker. Markers are only set on mission completion.
- The existing crews may still fight each other in the street; the campaign does not switch those fights off. Hours are hostile to all crews.
- After the story, all six crews are neutral toward Dex in free roam. Optional call-in is in Section 6.11.

### 2.6 The House's hours

At the end of each act, the House moves a little more openly. This is background escalation, not a new global war system:

- **During Act 1:** Hours appear only in the two Blue Shift missions and the Act 1 finale.
- **During Act 2:** Hours appear in Spectres missions and the Act 2 finale. They can be found in the Night Loop with the infected.
- **During Act 3:** Hours appear in Acid Kids and Scrappers missions. The city is visibly waiting for 4:59.
- **After the story:** no Hours spawn outside their existing story checkpoints. The crisis is over; the night is under new management.

Do not add random House death squads to ordinary free roam. The campaign's pacing depends on the House being an event.

### 2.7 The Night Loop

The old subway is the city's basement. The House uses the abandoned labs under it to lose things it cannot write off. The existing infected are what happens to a debt the House cannot collect. The Spectres remember the first trains; Sable calls the infected *“the ones who got audited.”*

Story use:

- **Mission 13 · DEAD AIR:** Afterglow (Lantern Row) to Drowned Quarter. One scripted Night Loop run; retrieve the Broker's recording from an old lab.
- **Mission 21 · LAST CALL:** The Exchange (Spire Core) to Blackwater. One scripted last-train run; the Broker is escaping with the Book.
- Outside those missions, the existing 17-stop HEADHUNT loop, gates, waves and payouts are untouched. No new subway stops, no map changes.
- The scripted runs use the existing train, doors, infected and wave logic. They simply do not charge a HEADHUNT fare and do not require the HEADHUNT assignment.

### 2.8 The drug trade

The existing five products are used exactly as the game already describes them:

- **VOLT** — cheap stim, couriers buy it by the strip. Sledge's stolen crate in mission 01.
- **SURGE** — pink tabs for the graveyard shift. The Night Owl's clientele in mission 16.
- **HALO** — pearl-white, for the penthouses. Vale's clients; background flavour.
- **VEIL** — indigo ampoule, cold sleeve. Sable's cold case in mission 11.
- **PRISM** — club wafers. The clubs pay for a perfect spectrum; the Act 2 memory trade runs on it.

New story supply:

- **EDEN POLLEN** — blue-gold pollen from the Eden beds. Grows in the dark. The House has tried to buy the strain for years.
- **AURORA** — the sixth product. A golden hit that makes a club believe in morning. Moth's recipe. The House's next monopoly, if it can get the garden.

**Aurora is optional economy content.** The 21-mission main path can be completed without adding it to the Hustle menus: mission 15 can simply award one mission-only Aurora batch and mission 16 consumes it. The full integration is in Section 6.10. Either way, the story text stays the same. See the reduce-scope list in Appendix C.

### 2.9 Venue roles

These are the final-build rooms, including the two Pulse branches and the two Night Owl branches. No new venue is needed.

| Venue | District and build role | Story use | New story-only action |
|---|---|---|---|
| **Pulse** | Lantern Row; dance club, light-grid floor | Act 2 finale: the Broker's ambush inside the club | Use the crowd to reach the DJ booth after the lockdown; no combat inside |
| **Velvet** | Lantern Row; nightclub, chandeliers, circular floor | Mission 10: the memory broker's VIP room | Dance-off to clear the rope; take the memory case |
| **Pulse** | Drowned Quarter; waterfront club, suspended rings | Mission 11: the Spectre cold room | First-person Lens finds the cold-room tag |
| **Aurum** | Spire Core; Exchange floor | Mission 07: first Broker sit-down; mission 21: the Book | Broker actor and Book prop; two dialogue scenes |
| **Nest** | The Stacks; residents' lounge | Spectres' briefing place; mission 12 defense | Lane through the lounge to the cache; rest still works |
| **Extra Life** | Lowmarket; arcade | Mission 09: the Ghost Cabinet | Beat the cabinet's timing score; a token drops |
| **Night Owl** | The Current; diner | Mission 16: Aurora delivery | Serve the batch at the counter |
| **Ironworks** | Rustline; gym | Redline briefing place; mission 04: sparring match | Win the timing meter for the car keys |
| **Prism** | Glassworks; gallery | Blue Shift briefing place; mission 05: the sculpture swap | First-person Lens glint on the real sculpture |
| **Redline Garage** | Cinderfields; garage | Mission 18: steal the red Vandal from the lifts | Key cabinet / lift access on the story flag |
| **Eden** | Greenhollow; conservatory | Acid Kids' base; missions 15-17 | First-person Lens finds the blue pollen bed |
| **Night Owl** | Blackwater; port diner | Scrappers' base; missions 18-19 | Seat the crew, hold the siege |
| **Quay 87** | Blackwater south shore; carrier flight deck | Missions 20 and 21 | Story flight beacons; final victory lap |

**Venue rule that must not change:** these are social spaces. Street combat stays outside. Every story action inside a venue above is a dialogue, a mini-game, a pickup or a scripted bit of movement. The shooting starts when Dex steps out.

---

## 3. Cast

### 3.1 Returning cast

| Name | Existing role | Use in LAST CALL |
|---|---|---|
| **DEX** | Player character, Lowmarket wheelman | Same man, same garage, same phone. Speaks less than everyone else. His arc is in what he keeps, not what he says. |
| **LORRAINE** | Fixer; existing job giver | The House's street contact. She makes the calls for Aurelia and never explains which side of the desk she is on. Existing jobs stay. |
| **MINA** | Lowmarket, the block, existing jobs | The voice of the old neighbourhood. Optional post-story call; no story dependency. |
| **MURRAY, MO, VIC LAZLO, CHIP, BEA, DOT, FAY, FARE, PRESTON LOTT** | Existing Neighborhood Contracts | Unchanged. They remain the side story. They do not gate Last Call. |

Lorraine is the bridge between the existing game and the new story. She already uses a warm, honed voice: *“Hon.”* Keep that. Her calls should sound like a woman doing two jobs at once and enjoying both.

### 3.2 The six leaders

**SLEDGE — REDLINE**  
Big enough to be a doorway. Red optics in a scarred face, grey beard, grease under the nails, a leather jacket that used to be black. Speaks in car parts. Laughs at his own threats. Loves his crew in the way a man loves a winning team he owns. Loves Dex the way he loves a good engine: he will run it until it stops.

- Voice: loud, warm, dangerous. Ends sentences early when he is annoyed.
- First line: *“You the wheelman? Good. I've got a car with an attitude problem and a bank with a calculator.”*
- Marker line: *“This is a Redline marker. You call, I come. Don't make it a habit.”*
- Never call him a businessman. He is a racer who happens to own a corner.

**VALE — BLUE SHIFT**  
Tall, exact, silver hair, a blue coat that cost more than a house. Thin glasses she does not need. Speaks in complete sentences and acquisitions. The only leader who says *“please.”* She is the one who might actually understand the Book.

- Voice: quiet, dry, never hurried. Uses “we” for herself.
- First line: *“Dex. I've been reading about you. You're an expense with a driving licence.”*
- Marker line: *“Yours. A marker is a signature that hasn't been called yet. I look forward to calling mine.”*
- Her crew are ex-corporate racers; treat them like a firm, not a gang.

**KILO — ARC RIDERS**  
Wiry, quick, shaved head, cyan courier suit, one leg brace, a bag that never leaves her. She talks like a dispatch radio with the brake cut. Bikes, not cars. She has no patience for the House's paperwork but understands that *memory is the only product that never wears out.*

- Voice: fast, clipped, funny. Says “legs” for people.
- First line: *“You're the one who walked out of Aurum. I have a package that needs legs and a door that needs a code.”*
- Marker line: *“Call me when you need a ride that isn't a car. I'll bring the bike. The bike brings me.”*
- She has a streak of decency. It does not slow her down.

**SABLE — SPECTRES**  
Old. Violet halo at her collar, a chrome jaw that hums when she is thinking, a long coat the colour of a closed eye. The blackout years are not history to her; they are a shift she worked. She speaks in short lines and lets silences do the threatening.

- Voice: slow, low, amused. Uses old words like *“ledger”* and *“morning.”*
- First line: *“You've been carrying light in your pocket. I'd like to see it. Nest, The Stacks. Bring nothing that ticks.”*
- Marker line: *“Old law. A marker is a debt that remembers you. You've earned one. Try not to spend it on something small.”*
- She believes the House bought the city's memory of morning, one sunrise at a time. She may be right.

**MOTH — ACID KIDS**  
Small, restless, lime jacket covered in patches and stickers, goggles pushed up on her forehead, a spray bottle in every pocket. Talks like a gardener selling you a used car. The Acid Kids know every service alley and every growing bed. Moth is the only leader who thinks the House is funny.

- Voice: bright, fast, playful. Mixes plant words with money words.
- First line: *“You're Dex! You're the one who made the bank nervous! I love that. Eden, Greenhollow. Bring gloves.”*
- Marker line: *“There. Now you're part of the garden. Don't ask which part.”*
- Her rage about the garden is real. She hides it under jokes.

**WRENCH — SCRAPPERS**  
Heavy, orange visor, welding apron over a mechanic's shirt, one chrome arm, a belt that clinks. Runs a crew of salvage artists and keeps seven aircraft alive on the carrier. Believes the only honest thing in Halcyon is a machine that still starts.

- Voice: gravel, deadpan, practical. Makes jokes without changing tone.
- First line: *“I've got a jet with a death wish and a bank with a exit plan. You're going to help me with the jet. The bank can wait.”*
- Marker line: *“It's a marker. Not a tip. There's a difference. Not much.”*
- He is the first to figure out the Broker's escape plan, because he has been fueling the plane.

### 3.3 The House

**AURELIA — THE BROKER**  
Tall, grey-blonde hair, a tailored black suit with a gold cuff, a gold earpiece, hands folded. No visible chrome except the ear; she does not need it. Age is hard to place because she has clearly decided it is none of your business. She never raises her voice. She speaks to Dex as a promising account.

- Voice: calm, exact, financially fluent. Every sentence sounds like a closing argument.
- First line at Aurum: *“You're Dex. You're late. In Halcyon that's not a traffic problem.”*
- Key line: *“You're not a customer. You're an account. I'm deciding your interest rate.”*
- Final argument: *“The sun doesn't rise here, Dex. It files for bankruptcy.”*
- She is not a supervillain. She is the apex predator of an economy. That is scarier.

**THE HOURS**  
The House's field agents. Charcoal suits, gray shirts, gold hourglass pins. Their faces are deliberately unremarkable. They do not run, shout or monologue. They walk toward you like a deadline.

- Barks: *“Good evening. Your account is overdue.”* / *“The House has been trying to reach you.”* / *“Please remain where you are. This is a courtesy.”*
- Not a joinable crew. Not on the GANGS page. No turf. No marker.
- If a player opens fire on them outside a story mission, they should not appear; they are spawn-only.

### 3.4 Voice and text policy

- The current build's phone calls and job hosts use text/subtitles and short spoken lines. Last Call needs no new recorded voice assets. All new dialogue can be delivered by the existing call/subtitle/caption systems.
- If you add TTS or voice, use the same short-bark style. Do not write five-sentence speeches for anyone except Aurelia, and even she keeps it under four lines a beat.
- Cast labels for code: `C_SLEDGE`, `C_VALE`, `C_KILO`, `C_SABLE`, `C_MOTH`, `C_WRENCH`, `C_BROKER`. Append them at the end of `CastId` so existing indices do not shift.
- Case labels for IFONE: `SLEDGE`, `VALE`, `KILO`, `SABLE`, `MOTH`, `WRENCH`, `AURELIA`. The Hours speak with the caller ID `THE HOUSE`.

## 4. Campaign map

### 4.1 The 21-mission manifest

Every mission is numbered, linear, and started by meeting the named giver at the named host point. Pay is the baseline; adjust for economy only if the existing payouts change.

| No. | Act | Mission | Crew | Giver | Host / target | Marker | Pay |
|---:|---|---|---|---|---|---|---:|
| 01 | One | **FURNACE RITES** | Redline | Sledge | Ironworks, Rustline; foundry → Glassworks | — | $1,500 |
| 02 | One | **GRUDGE ON THE SPAN** | Redline | Sledge | Harp Tolls, The Span | — | $2,000 |
| 03 | One | **WHITE KNUCKLE** | Redline | Sledge | Ironworks, Rustline; convoy at The Slate | Redline | $3,000 |
| 04 | One | **HOSTILE TAKEOVER** | Blue Shift | Vale | Prism, Glassworks; gym at Ironworks | — | $2,500 |
| 05 | One | **THE PRISM JOB** | Blue Shift | Vale | Prism, Glassworks | — | $4,000 |
| 06 | One | **THE SLATE WIPE** | Blue Shift | Vale | Prism, Glassworks; The Slate | Blue Shift | $5,000 |
| 07 | One | **MARGIN CALL** | The House | Aurelia | Aurum, Spire Core | — | $6,000 |
| 08 | Two | **SPECIAL DELIVERY** | Arc Riders | Kilo | Pulse, Lantern Row | — | $3,500 |
| 09 | Two | **DEAD DROP AT EXTRA LIFE** | Arc Riders | Kilo | Pulse, Lantern Row; Extra Life, Lowmarket | — | $4,000 |
| 10 | Two | **VELVET UNDERGROUND** | Arc Riders | Kilo | Pulse, Lantern Row; Velvet, Lantern Row | Arc Riders | $5,000 |
| 11 | Two | **COLD SLEEVE** | Spectres | Sable | Nest, The Stacks; Pulse, Drowned Quarter | — | $4,000 |
| 12 | Two | **THE COMB** | Spectres | Sable | Nest, The Stacks; The Comb | — | $5,000 |
| 13 | Two | **DEAD AIR** | Spectres | Sable | Nest; Night Loop: Afterglow → Drowned Quarter | Spectres | $6,000 |
| 14 | Two | **GHOST FREQUENCY** | The House | Aurelia (PA) | Pulse, Lantern Row | — | $8,000 |
| 15 | Three | **GREENHOUSE** | Acid Kids | Moth | Eden, Greenhollow; Hustle lab drop-off | — | $6,000 |
| 16 | Three | **NIGHT OWL SPECIAL** | Acid Kids | Moth | Eden, Greenhollow; Night Owl, The Current | — | $7,000 |
| 17 | Three | **THE GREEN CATHEDRAL** | Acid Kids | Moth | Eden, Greenhollow | Acid Kids | $8,000 |
| 18 | Three | **TOWED** | Scrappers | Wrench | Night Owl, Blackwater; Redline Garage, Cinderfields | — | $6,000 |
| 19 | Three | **LATE SHIFT** | Scrappers | Wrench | Night Owl, Blackwater; Quay 87 | — | $7,000 |
| 20 | Three | **QUAY 87** | Scrappers | Wrench | Quay 87, Blackwater | Scrappers | $8,000 |
| 21 | Three | **LAST CALL** | The House | Aurelia | Aurum → The Exchange station → Night Loop → Quay 87 | Ending | $25,000 |

**Total campaign pay:** $126,500, before old jobs, Hustle, races, turf income or HEADHUNT. This is deliberately larger than the old jobs: Last Call is the main line.

### 4.2 How Last Call starts

- On a new game, and on any save that has never started Last Call, the IFONE shows a new story card: **THE LAST CALL**. It sits above the existing job list and is visually distinct.
- After about 20 seconds of free roam, **Sledge** sends a text, not a ringing call: *“You still drive? Ironworks, Rustline. Don't make me send a map.”* A story marker appears at Ironworks.
- The player is never forced. They can keep doing Neighborhood Contracts, races, Hustle, venues, flight or the Archive. The marker waits.
- `lc.started` is set when Dex talks to Sledge and accepts mission 01. From then on, mission 01 is active.
- Sledge's first offer must not overwrite or interrupt a current old job, race, HEADHUNT run, pursuit or venue visit. If one is active, the Last Call text queues until the player is back in free roam. This is the same rule the current call system already uses for its own offers.
- Old job calls still exist. Last Call never hides them. The two lists are separate in IFONE:
  - **THE LAST CALL** — this campaign.
  - **NEIGHBORHOOD** — the original 12 Halcyon jobs.
- The campaign does not require any old job to be finished.

### 4.3 Unlock order

The campaign is strictly linear. No mission can be skipped.

```text
LC01 available:  !lc.started  → accept Sledge's offer
LC01 done        → LC02
LC02 done        → LC03
LC03 done        → LC04 ; REDLINE marker set
LC04 done        → LC05
LC05 done        → LC06
LC06 done        → LC07 ; BLUE SHIFT marker set
LC07 done        → LC08 ; Act Two card
LC08 done        → LC09
LC09 done        → LC10
LC10 done        → LC11 ; ARC RIDERS marker set
LC11 done        → LC12
LC12 done        → LC13
LC13 done        → LC14 ; SPECTRES marker set
LC14 done        → LC15 ; Act Three card
LC15 done        → LC16
LC16 done        → LC17
LC17 done        → LC18 ; ACID KIDS marker set
LC18 done        → LC19
LC19 done        → LC20
LC20 done        → LC21 ; SCRAPPERS marker set ; all six markers held
LC21 done        → campaign complete ; Broker state
```

**At most one story mission may be active.** A story mission cannot start while the player is in an old job, race, HEADHUNT run, active pursuit, venue interior, or another story mission. If a call arrives while the player is busy, it waits.

**Final precondition:** `LC21` requires all six marker bits set (`0x3f`). The normal linear chain already guarantees this, but assert it anyway so a corrupt save or developer jump cannot skip the endgame.

**Do not let the final be started early.** If the player somehow gets all six bits without `lc20`, the final stays locked; the chain is the authority.

### 4.4 Act title cards

Use the same title-card/fade system as the existing game. The cards should land for about three seconds. All-caps, short, no paragraph of lore.

**On starting the story (before mission 01):**

```text
HALCYON, 2087.

The Blackout took the morning.
The House took the night.
Six crews took the corners.
Dex took the long way home.
```

**Act One card (mission 01):**

```text
ACT ONE / RED SHIFT

The House has called its markers.
The crews are buying guns.
The Span is closed in both directions.
A man with red eyes wants his car back.
```

**Act Two card (mission 08):**

```text
ACT TWO / THE MEMORY TRADE

The clubs are selling memories.
The House is buying the best ones.
The last morning is for sale.
The Night Loop is running again.
```

**Act Three card (mission 15):**

```text
ACT THREE / HARVEST

The House has foreclosed on the night.
The only thing not in the Book is what grows in Eden.
At 4:59, the Book closes.
The last call is coming.
```

**Final card (mission 21):**

```text
LAST CALL

4:00 AM.
The Book closes in fifty-nine minutes.
The Broker is waiting.
The Book is open.
```

### 4.5 Story state and markers

Use one new story namespace. Do not reuse the old job flags.

| Key | Meaning |
|---|---|
| `lc.started` | Dex has accepted mission 01 |
| `lc01` … `lc21` | Mission completion flags |
| `lc.act` | 1, 2 or 3; derived from the highest completed mission, but store it for title cards |
| `lc.markers` | Six-bit mask: bit 0 Redline, bit 1 Blue Shift, bit 2 Arc Riders, bit 3 Spectres, bit 4 Acid Kids, bit 5 Scrappers |
| `lc.done` | Mission 21 completed |
| `lc.broker` | Post-game state; Dex is the House |
| `lc.hours` | Optional: final timer/house mode state. Do not serialize an active timer across sessions |

Save these rows under the existing Halcyon-local `hal.` prefix. Do not write them into shared fields that travel to the Archive. Markers, the Book and the Broker state are Halcyon-only.

### 4.6 The original 12 jobs

The 12 current Halcyon jobs remain exactly as they are:

`BLOCK PARTY`, `MURRAY'S BIG YELLOW HEART`, `TENDER LOVING CHROME`, `ZOOM ZOOM`, `NO PARKING ANY TIME`, `THUNDER AVENUE 3`, `BUMPER CROP`, `THE WEDNESDAY BRIDGE CLUB`, `NINE TONS OF QUARTERS`, `CROSSTOWN`, `WATER LANDING`, `THE LOT`.

- Do not replace, rename, remove or gate them.
- Do not change their flags, hosts, rewards, vehicles, phone calls or save rows.
- Do not change THE LOT or Preston Lott.
- In the IFONE, present them as **NEIGHBORHOOD**. Story-contract calls are **THE LAST CALL**.
- A player may finish the story before, during or after the Neighborhood Contracts.
- Narrative justification: those jobs are Dex's old life. They continue while he climbs. The old cast does not need to mention the House unless you want a line or two of flavour.
- If you later want a single campaign order, gate Last Call on THE LOT, but that is **not** the recommendation. The story is written to stand alone.

### 4.7 Difficulty and retry rules

- Do not add a new difficulty setting. Use the existing Halcyon health, damage and vehicle tuning.
- Normal mission failure: wasted, busted, target vehicle destroyed, target object destroyed, timer expiry, or leaving the mission area. Retry from the last checkpoint.
- Story missions do **not** consume markers. Only successful completion sets a marker.
- Story mission 15/16 must not consume the player's Aurora batch on failure; restore it.
- Save is allowed only in free roam between story missions. Do not serialize mid-story-mission positions or actors. If the player quits mid-mission, they restart that mission from its host or the last act checkpoint.
- Do not make the player lose cash or markers on a story fail. GTA 2 allowed failure to sting; here the retry is the sting.
- Do not add weapon or vehicle rewards to story missions except where the mission grants a temporary loaner. The permanent reward is cash, the marker and the ending.

### 4.8 Act beats in one paragraph each

- **Act One / RED SHIFT:** Dex works both sides of the Redline–Blue Shift war, earning two markers. The House brings him to Aurum and explains the Book. He refuses to hand over the markers. The Broker lets him leave, with a deadline.
- **Act Two / THE MEMORY TRADE:** Dex runs memory courier jobs for the Arc Riders and cold-case work for the Spectres. He learns the House has been buying the last morning and that the Night Loop hides its paperwork. He earns two more markers. The Broker ambushes him at Pulse; he fights his way out.
- **Act Three / HARVEST:** Dex helps the Acid Kids protect the Eden supply and the Scrappers ready the carrier. He gets the last two markers. At 4:59, he uses all six at Aurum to call the six crews, steals the Book, and chases the Broker to Quay 87. He signs the Book himself and cancels the crews' debts.

---

## 5. The missions

This section is the screenplay-level build specification. Each mission is written to be playable with the existing systems, plus the additions in Section 6.

**Reading the mission blocks:**

- **Host** means the actor stands outside that venue's lit door, at the venue's pavement apron, and is spoken to with `E`. The player never has to enter the venue just to get the brief.
- **Giver** is the voice on the phone/text. In most missions the giver and host are the same person.
- **Flow** lists the intended objective order. The last beat is always "get back to X" or "finish at X."
- **Pay** is awarded on completion. Marker awards are separate.
- **Barks** are short subtitles/phone lines, not cutscenes.
- **Build note** points at the system additions in Section 6.
- Unless stated otherwise, the player may use any car; missions that lock a vehicle say so.
- Unless stated otherwise, wasted/busted fails and retries at the last checkpoint.
- The player can walk away from any host at any time; the mission marker remains.

### ACT ONE — RED SHIFT

**Missions 01-07. Redline, Blue Shift, then Aurum.**
**One-line act:** Dex becomes the wheelman both sides of Spire Core call when they want a car taken off the other.

#### 01 · FURNACE RITES

**Act 1 · Redline (1 of 3) · Giver: Sledge · Host: Ironworks, Rustline · Pay: $1,500**
**Requires:** story started. **Checkpoint:** 01 start / courier stop / return.

**Briefing copy**

> SLEDGE: Somebody lifted a Vandal V8 out of my yard and drove it to the Furnace with a crate of Volt in the boot.
>
> SLEDGE: My car doesn't walk. My Volt doesn't travel. Bring both back.
>
> DEX: And if the buyer objects?
>
> SLEDGE: Object back. Hard.

**The job**

A stolen Redline Vandal V8 is parked at the Rustline foundry. A Blue Shift courier has already taken the crate of Volt out of it and is waiting for the handoff. Dex recovers the car, chases the courier to Glassworks, takes the crate and returns both to Ironworks.

**Flow**

1. Drive to the foundry off Furnace Lane. Find the Vandal V8. It is drivable and marked on the map.
2. When Dex takes the Vandal, a Blue Shift Vector GT pulls out with the crate. A short radio line from Sledge confirms it is the buyer.
3. Chase the courier into Glassworks. The courier leads to a loading bay behind Prism. Ram it to a stop; Blue Shift guards get out. Take the crate.
4. Drive the Vandal and crate back to Ironworks. The crate stays on the rear seat/in the boot and is visible on the HUD as a small cargo bar.
5. Sledge pays and reveals the buyer was Blue Shift. No marker yet.

**Fail and retry**

- Vandal destroyed, abandoned or lost.
- Crate destroyed: keep the cargo bar above zero. Heavy impacts and gunfire damage it.
- Wasted or busted.
- Retry at the last stage. Restore the crate condition.

**On success**

> SLEDGE: That's my paint. That's my Volt. That's my good mood back.
>
> SLEDGE: Vale's been buying my stims with my own money. Now she's buying my cars. I'm starting to think she has a spreadsheet.

**Barks**

- When the Vandal starts: *“There she is. Six hundred horses and a scratch where somebody's been clever.”*
- During the chase: *“Careful with the crate! It's glass! It's also a felony!”*
- On return: *“You drive like a man who owes the road money. Good.”*

**Build note**

Reuse the existing job vehicle-recovery and cargo logic. The crate is a simple attached health value; do not require a new cargo system if the mission can use an existing vehicle health target. Story anchor points: Rustline foundry, Prism loading bay, Ironworks. All are existing landmarks; validate standing clearance.

---

#### 02 · GRUDGE ON THE SPAN

**Act 1 · Redline (2 of 3) · Giver: Sledge · Host: Harp Tolls, The Span · Pay: $2,000**
**Requires:** 01. **Checkpoint:** 02 start / race.

**Briefing copy**

> SLEDGE: Vale's number two called my car a noise complaint with a licence plate.
>
> SLEDGE: We're settling it on the Span. Two laps. No guns. No shortcuts. No excuses.
>
> DEX: And if I lose?
>
> SLEDGE: Then you find out what a noise complaint sounds like from inside the complaint.

**The job**

A head-to-head grudge race across The Span and back. Sledge supplies a Redline Vandal V8. Vale sends Blue Shift's best driver in a Vector GT. Bragging rights and a great deal of money are on the line.

**Flow**

1. Meet Sledge at Harp Tolls. The race car is waiting; press `F` to get in.
2. Start the race at the Harp Tolls stop line. The route crosses The Span, turns around the Spire Core end and returns to Harp Tolls for lap two. Use existing race checkpoints.
3. Win. Sledge's crew reacts on the pavement.
4. Mission ends at the finish line. No return trip.

**Fail and retry**

- Finish behind the Blue Shift car (or outside the top two if you add extra rivals).
- Player's race car destroyed.
- Wasted/busted.
- Retry restarts the race, not the whole act.

**On success**

> SLEDGE: They'll be telling this one at the Furnace for a week. Liars.
>
> VALE (phone): You cost me a race file, Dex. That's the first expense I've enjoyed.

**Barks**

- Sledge: *“Be smooth. The Span's got a long memory and a short guard rail.”*
- Blue Shift driver: *“Ms. Vale sends her regards. She also sends her brake lights.”*
- Sledge on win: *“Did you see his face? I've seen happier men win the lottery.”*

**Build note**

Use the existing Halcyon street-race framework; no new race system. Lock the provided Vandal V8. The rival is a Blue Shift-coloured Vector GT; add two neutral traffic racers only if the race framework needs a grid. Do not arm rivals. The route must stay in The Span/Spire Core/Tidal Artery and must not pass through Avenue geometry that cuts corners. Validate all checkpoints against the road graph. If the existing race code cannot handle two laps cleanly, one lap is acceptable.

---

#### 03 · WHITE KNUCKLE

**Act 1 · Redline (3 of 3) · Giver: Sledge · Host: Ironworks, Rustline · Pay: $3,000 · REDLINE MARKER**
**Requires:** 02. **Checkpoint:** 03 start / truck stop / delivery.

**Briefing copy**

> SLEDGE: Blue Shift's moving a truck of my red optics out of The Slate. Armoured. Escorted. Rude.
>
> SLEDGE: I want the truck, the crates and a receipt. Redline Garage, Cinderfields. Don't take the scenic route.

**The job**

A Blue Shift armoured truck carrying a crate of Volt is leaving The Slate under escort. Dex has to stop it without destroying the cargo, then drive the truck to the Redline Garage in Cinderfields.

**Flow**

1. Meet Sledge at Ironworks. Drive to Glassworks and find the convoy near The Slate.
2. Stop the armoured truck. Ram or shoot the escorts; disable the truck without destroying it. Blue Shift guards fight.
3. The truck stalls. Enter it (`F`). A cargo condition bar appears. Drive to Redline Garage.
4. Blue Shift pursuers may follow. Deliver the truck. Sledge pays and hands over the Redline marker.

**Fail and retry**

- Truck destroyed; cargo destroyed.
- Player loses the truck, or wastes too long before entering it.
- Wasted/busted.
- Retry at the last stage; restore truck and cargo health.

**On success**

> SLEDGE: Look at that. One truck. One crew. One man in a nice jacket.
>
> SLEDGE: This is a Redline marker. You call, I come. Don't make it weird.
>
> DEX: I'll try.
>
> SLEDGE: Everybody says that.

**Barks**

- On convoy: *“The truck's blue. The crates are mine. Try to keep those two facts apart.”*
- On disabling: *“Don't shoot the crates! They're glass! And they're drugs!”*
- On marker: *“If you get all six of these things, you'll be the first man in Halcyon with more friends than debts. I'd pay to see that.”*

**Build note**

Set marker bit 0. Add story marker confirmation message. The armoured truck can be an existing heavy vehicle with a mission vehicle health target and a cargo bar. The convoy is not a new traffic system: spawn the truck and two escorts at story anchors when the player reaches the area. Clear them if the player dies or abandons. Do not leave the red Vandal or marker as a permanent pickup.

---

#### 04 · HOSTILE TAKEOVER

**Act 1 · Blue Shift (1 of 3) · Giver: Vale · Host: Prism, Glassworks · Pay: $2,500**
**Requires:** 03. **Checkpoint:** 04 start / gym / car delivered.

**Briefing copy**

> VALE: You cost me a truck and a race. I don't hold grudges. I hold equity.
>
> VALE: Sledge keeps his personal Vandal at Ironworks. I want it. He's inside, being humble at a heavy bag. The keys are with his sparring champion.
>
> VALE: Take the keys clean. No scratches, no sirens. If you must make noise, make it expensive for him.

**The job**

Steal Sledge's personal Vandal V8 from the Ironworks lot. The keys are in the gym, held by Sledge's sparring champion. Dex can win them in the timing-meter sparring challenge.

**Flow**

1. Meet Vale at Prism. (Phone call after mission 03; marker appears.)
2. Drive to Ironworks. Enter the gym. This is a social interior; no shooting inside.
3. Use the Ironworks timing meter for the **sparring match**. Hit the centre target enough times to beat the champion. This is the existing training mini-game with a new story target score and an opponent name.
4. Win: the champion tosses Dex the keys. If Dex loses, he may try again. No alarm, no fail; the champion enjoys the rematch.
5. Leave the gym. Take the Vandal from the lot.
6. Redline notices and sends a pursuit car. Deliver the Vandal to Prism without wrecking it.

**Fail and retry**

- Vandal destroyed or lost.
- Wasted/busted.
- Retry at the last checkpoint. If the car is lost, respawn it at Ironworks.

**On success**

> VALE: Clean hands. Clean title. The car was never the point, Dex. The point is that he'll know it was possible.
>
> VALE: This isn't theft. It's a hostile takeover.

**Barks**

- Vale: *“The car is collateral. The manner of taking it is the point.”*
- Gym champion: *“You hit like a man who's never had to apologise.”*
- Redline pursuer: *“That's Sledge's car! He's going to make a coat out of somebody!”*

**Build note**

This is the first story mission inside a venue. It must remain combat-free inside. Add a mission-specific `spar` state to Ironworks: same timing bar, target score, success callback. It must not change the normal Ironworks training action when the story flag is off. Use the gym exit to trigger the Redline chase outside.

---

#### 05 · THE PRISM JOB

**Act 1 · Blue Shift (2 of 3) · Giver: Vale · Host: Prism, Glassworks · Pay: $4,000**
**Requires:** 04. **Checkpoint:** 05 start / replica collected / sculpture swapped / delivered.

**Briefing copy**

> VALE: An appraiser from the House is coming to Prism to auction a sculpture called *Sweet Marguerite*.
>
> VALE: It's not a sculpture. It's a page of the Book with a nice base.
>
> VALE: Here's your replica. Here's a lens. Press Y. Look properly. Swap them before the appraiser gets here.

**The job**

Enter Prism, find the sculpture hiding a page of the Book, and swap it for a replica. This is the Lens tutorial.

**Flow**

1. Meet Vale at Prism. She gives Dex a small replica and the story **Lens** is unlocked (Section 6.6).
2. Enter Prism. Inside are the kinetic sculptures. Switch to first person (`Y`).
3. In first person, one sculpture has a small blue-gold glint that is not visible in third person. Walk up; the prompt changes to `E — swap sculpture`.
4. Swap it. The replica is left in place; the real piece is in Dex's hands. No alarm.
5. Exit. An Exchange auditor's black car and two Hours are at the loading bay. They have been told the original is in the building. Fight them off and lose them in Glassworks.
6. Deliver the real piece to Vale. She discovers the page inside.

**Fail and retry**

- Leaving with the wrong sculpture (mission fails on exit).
- Real piece destroyed (it is not a car; only a scripted explosion or deliberate drop could do this).
- Wasted/busted.
- Retry at the entrance; the replica resets.

**On success**

> VALE: A page of the Book. Six entries. Six names blacked out.
>
> VALE: You're holding the House's real accounts, Dex. The ones it uses when it doesn't want to be audited. Now you know why nobody leaves Halcyon.

**Barks**

- Vale: *“The House hides its accounts in art. It's the only thing they still make by hand.”*
- Lens hint: *“Most people look at a sculpture. You're going to look through it.”*
- Auditor: *“Good evening. This is a scheduled appraisal. Please do not interfere with the asset.”*

**Build note**

The Lens glint must be first-person-only and should pulse quietly. Do not put it on every sculpture. The swap is an `E` interaction; no new inventory UI. The gallery should keep its normal inspect action for players without the story active. Hours are a one-car group here. Use the existing base, not a new actor class.

---

#### 06 · THE SLATE WIPE

**Act 1 · Blue Shift (3 of 3) · Giver: Vale · Host: Prism, Glassworks · Pay: $5,000 · BLUE SHIFT MARKER**
**Requires:** 05. **Checkpoint:** 06 start / case recovered / delivered.

**Briefing copy**

> VALE: The House keeps two books. One for the tax office. One for the truth.
>
> VALE: The truth is in a case, in a black car, at The Slate. The House is settling a debt with Redline tonight.
>
> VALE: Take the case. Leave the Redline crew alive if you can. They're useful as a warning.

**The job**

Ambush a House settlement at The Slate in Glassworks and steal an auditor's case containing another page of the Book.

**Flow**

1. Meet Vale at Prism. Drive to The Slate.
2. A black House car is parked at the sculpture park; an auditor and two Hours stand by it; a Redline delegation is negotiating.
3. Alert them. Fight the Hours and the Redline guards. The case is in the car or carried by the auditor. Take it.
4. Escape; lose pursuit; return the case to Prism.
5. Vale gives the Blue Shift marker.

**Fail and retry**

- Case destroyed/lost.
- Wasted/busted.
- Retry at the last stage.

**On success**

> VALE: A page for a page. The House will know the truth is missing before the shift ends.
>
> VALE: This is yours. A Blue Shift marker. It means when I call, you answer. Or when you call, I do. Depending on the balance.
>
> DEX: And if I call the wrong way?
>
> VALE: Then we'll both learn something about due diligence.

**Barks**

- Vale: *“The House keeps its truth in a briefcase. I'd call it melodramatic, but it's also insured.”*
- Auditor: *“This is a scheduled settlement. You are making a withdrawal.”*
- Sledge's voice on the radio: *“Somebody's hitting the Slate! Is that my red car? Who's driving my red car?!”*

**Build note**

Set marker bit 1. The case is a mission object with a health/destroy state and a simple pickup. The Redline presence can be a small group; do not make the player kill named characters. Do not trigger a global Redline vs Blue Shift war after this.

---

#### 07 · MARGIN CALL

**Act 1 finale · The House · Giver: Aurelia via Lorraine · Host: Aurum, Spire Core · Pay: $6,000**
**Requires:** 06 plus Redline and Blue Shift markers. **Unlocks:** Act Two, mission 08.
**Checkpoint:** 07 Aurum interior / street fight / escape.

**Invitation**

> LORRAINE: Hon, the House would like a word. Aurum, Spire Core. Bring what you're holding.
>
> LORRAINE: And Dex? Wear something that doesn't say “I drive for cash.”

**The job**

The Broker meets Dex in Aurum, explains the Book and the six markers, offers him a partnership, and lets him walk out with the two markers. The walk is the part with the guns.

**Flow**

1. Drive to Aurum and enter the public venue. Use the counter interaction to meet the Broker.
2. Full Broker scene (Section 7.1). No combat inside. Aurelia offers Dex a partnership if he brings her the other four markers. She makes clear the Book closes at 4:59. End dialogue with Dex keeping both markers.
3. Exit Aurum. The street is empty for one beat, then the Hours step out. The PA calls it a performance review.
4. Fight or evade the Hours; get clear of the plaza and lose the pursuit.
5. Mission complete. Act Two title card, then Kilo's call.

**Fail and retry**

- Wasted or busted. Retry at the last checkpoint (Aurum entrance or street).
- Do not restart inside the venue if the player failed outside; use the street checkpoint.

**On success**

> AURELIA (phone): You kept two markers. Good. That means you can keep four more.
>
> AURELIA: You have until 4:59. The Book closes. Bring me the rest, or I'll take them off whatever you leave behind.
>
> DEX: I'll think about it.
>
> AURELIA: Don't think too long. Thinking is a fee.

**Barks**

- Hours: *“Good evening. Your account is overdue.”*
- Aurelia via PA: *“Consider this a performance review.”*
- Lorraine (later): *“Hon, you just walked out of Aurum with your legs. In this town that's a promotion.”*

**Build note**

This mission requires one interior story actor (Aurelia) at the Aurum counter and the Book prop. Keep the rest of the venue combat-free. The street fight starts on exit. The Hours are a spawn-only faction. Do not make Aurelia a combat boss.

### ACT TWO — THE MEMORY TRADE

**Missions 08-14. Arc Riders, Spectres, then Pulse.**
**One-line act:** Dex moves other people's memories, finds the one memory the House cannot buy, and learns he is being moved too.

#### 08 · SPECIAL DELIVERY

**Act 2 · Arc Riders (1 of 3) · Giver: Kilo · Host: Pulse, Lantern Row · Pay: $3,500**
**Requires:** 07. **Checkpoint:** 08 start / route checkpoints / delivery.

**Briefing copy**

> KILO: You're the one who walked out of Aurum with two markers and a pulse.
>
> KILO: I've got a memory chip that needs legs. Pulse, Lantern Row. Bring a bike.
>
> KILO: One delivery. Five minutes. No cars, no cops, no clever ideas.

**The job**

A stolen memory chip needs to be carried around Lantern Row and Lowmarket on a Katana XR before the Spectres can trace it. It is a courier run, not a fight.

**Flow**

1. Meet Kilo at Pulse. She gives Dex a Katana XR and a memory chip.
2. Ride through the checkpoint route: Pulse / Marquee Steps → Curve Walk (Lowmarket) → Extra Life's back alley → Pulse.
3. A Spectre bike picks up the chip's signal and follows. Shake it, lose it or outrun it. Killing it is optional.
4. Deliver the chip to Kilo at Pulse before the timer reaches zero.
5. Kilo plays the fragment: a woman's voice saying, *“Buy every morning. Leave the night.”*

**Fail and retry**

- Timer runs out.
- The Katana is destroyed (use another bike only if the mission bike is unavailable; the standard run is on the supplied Katana).
- Wasted/busted.
- Checkpoints reset on retry.

**On success**

> KILO: You're early. In this city that's suspicious. I like it.
>
> KILO: That chip's a memory. Somebody paid a lot to forget it. Don't drop the next one.

**Barks**

- Kilo: *“Lights are suggestions. Lanes are suggestions. Gravity is not.”*
- Kilo: *“The Spectres use the same roads. Difference is, they're already dead inside.”*
- On delivery: *“Five minutes. You could have been a courier. Don't tell them I said that.”*

**Build note**

Reuse the existing courier and bike physics. Checkpoints are mission-only. No new race system. The Spectre chaser can be a single gang bike that despawns on delivery. The memory chip is not a Hustle item.

---

#### 09 · DEAD DROP AT EXTRA LIFE

**Act 2 · Arc Riders (2 of 3) · Giver: Kilo · Host: Pulse, Lantern Row · Pay: $4,000**
**Requires:** 08. **Checkpoint:** 09 start / cabinet / token / delivery.

**Briefing copy**

> KILO: The second half of the memory is in the Ghost Cabinet at Extra Life.
>
> KILO: Beat the machine's score and the drawer opens. Spectres know it. They're already on their way.
>
> KILO: Do not shoot the cabinet. The cabinet has friends.

**The job**

Go to Extra Life, beat its timing challenge, collect the token that drops from the Ghost Cabinet, and get out before the Spectres take the second half.

**Flow**

1. Meet Kilo at Pulse. Drive to Extra Life in Lowmarket.
2. Enter the arcade. Play the **Ghost Cabinet**: the existing timing challenge with a mission target score. A success streak opens the drawer.
3. Take the token. If the player fails the score, they can try again; the mission has no fail timer inside the arcade.
4. Exit Extra Life. Spectres are waiting outside. Fight or lose them.
5. Return the token to Kilo at Pulse. She plays both halves together.

**The memory reveal**

A warm street, shot from an old camcorder. The sun is coming up. Then the picture cuts to an office. A woman's voice — Aurelia's — says:

> *“The Exchange owns the morning. The night is collateral. Buy every copy.”*

**Fail and retry**

- Leaving without the token.
- Wasted/busted.
- Token is not destroyed; the arcade score is the only gate. Retry at the arcade. Do not consume coins or cash.

**On success**

> KILO: You've just committed high score.
>
> KILO: That's the last morning, Dex. The House bought every copy. Then it sold the idea back to us in a bottle.

**Barks**

- Kilo: *“The cabinet's an old arcade scoreboard. The House never got around to buying it. Sloppy.”*
- Spectre: *“That drawer belongs to the dead.”*
- Kilo: *“Arcade's for memories. The clinic's for everything else.”*

**Build note**

This is the first story mission inside Extra Life. Add a mission flag to the existing arcade action: when active, the timing challenge uses a fixed target score and on success spawns the token. Do not alter base arcade scores, prizes or the existing interior activity. The token is a story object.

---

#### 10 · VELVET UNDERGROUND

**Act 2 · Arc Riders (3 of 3) · Giver: Kilo · Host: Pulse, Lantern Row · Pay: $5,000 · ARC RIDERS MARKER**
**Requires:** 09. **Checkpoint:** 10 start / dance won / case taken / delivered.

**Briefing copy**

> KILO: The Spectres are selling the master copy of the last morning at Velvet tonight.
>
> KILO: The broker's behind the rope. The rope doesn't move for money. It moves for the crowd.
>
> KILO: Win the floor. Take the case. Let the crowd do the rest.

**The job**

Get into Velvet's VIP area by winning a dance-off, take the Spectre broker's memory case, and get it back to Pulse.

**Flow**

1. Meet Kilo at Pulse. Drive to Velvet in Lantern Row.
2. Enter Velvet. Find the dance floor. Start the **dance-off** with the house champion. Use the timing prompts to beat the target score. No weapons inside.
3. Win. The crowd backs Dex; the velvet rope opens and the bouncer looks the other way.
4. Go through the VIP area. Take the memory case (E).
5. Exit. The broker's bodyguards chase. Lose them and return to Pulse.
6. Kilo plays the full memory. It ends with the Broker's plan: *“At 4:59, the Book closes. Six markers. One signature.”*

**Fail and retry**

- Losing the dance-off: retry the floor; no fail.
- Leaving without the case.
- Wasted/busted outside.
- The case cannot be destroyed. Retry at the venue door.

**On success**

> KILO: You just danced for the most expensive memory in Halcyon. Please never tell my mother.
>
> KILO: This is an Arc Riders marker. You call, I ride. If you need a door opened, I know a person with a key and a grudge.

**Barks**

- Kilo: *“Fast feet, slow hands. The broker's got a case of the last morning and a bodyguard with no sense of rhythm.”*
- Spectre broker: *“You're not on the list.”*
- Kilo on marker: *“Six crews, Dex. You keep collecting these, somebody's going to start a bank.”*

**Build note**

This is the first story mission inside Velvet. Add the **dance-off** as a one-room mini-game: reuse the timing-meter visual style and the existing dance animation. Target score, two or three rounds, crowd response. Win state opens the VIP rope; lose state allows retry. The memory case is an `E` pickup. Set marker bit 2.

---

#### 11 · COLD SLEEVE

**Act 2 · Spectres (1 of 3) · Giver: Sable · Host: Nest, The Stacks · Pay: $4,000**
**Requires:** 10. **Checkpoint:** 11 start / case taken / delivered.

**Briefing copy**

> SABLE: You've been carrying light in your pocket. I'd like to see it.
>
> SABLE: A cold case of Veil is waiting under the waterfront Pulse. The House is about to seize it.
>
> SABLE: Bring it to the Belfry before it warms. Take the lens. The door is behind something the living don't look at.

**The job**

Recover a Spectre cold case from the Drowned Quarter Pulse before the House can seize it.

**Flow**

1. Meet Sable at Nest. Drive to Pulse in Drowned Quarter.
2. Enter the club. Switch to first person (`Y`) and use the Lens to find a blue cold-tag on the service door behind the bar. Open it.
3. Take the cold case. It is heavier than it looks; no combat inside.
4. Exit. Hours are at the waterfront. Fight or evade; deliver the case to The Belfry in Drowned Quarter.
5. Sable pays. No marker yet.

**Fail and retry**

- Wasted/busted.
- Case lost (it is not destroyed; if the player abandons it, fail).
- Retry at the club door; case resets.

**On success**

> SABLE: The case is cold. The city isn't.
>
> SABLE: Veil is the only honest thing left. It doesn't pretend to make you happy. It just makes you remember.

**Barks**

- Sable: *“The cold room was built for fish. It turns out it keeps memories too.”*
- Hour: *“The House has prior claim on the contents of that shelf.”*
- Sable: *“When the House buys a memory, it doesn't destroy it. It files it. That's worse.”*

**Build note**

Second Lens use. Add a cold-room door/tag to Pulse in Drowned Quarter, visible only through the Lens in first person. Do not interfere with the existing dance action. The case is a story object. The Hours appear outside only. Use existing Veil description from the Hustle code.

---

#### 12 · THE COMB

**Act 2 · Spectres (2 of 3) · Giver: Sable · Host: Nest, The Stacks · Pay: $5,000**
**Requires:** 11. **Checkpoint:** 12 start / defense.

**Briefing copy**

> SABLE: The Arc Riders are at The Comb. They want the memory cache.
>
> SABLE: I want my keeper out. Get to the door and hold it until the archive is clear.
>
> SABLE: They'll bring friends. You'll bring a gun. The House will bring paperwork.

**The job**

Defend the Spectre memory cache at The Comb while their memory keeper evacuates.

**Flow**

1. Meet Sable at Nest. Go to The Comb in The Stacks.
2. Arc Riders attack in waves. Defend the cache door for a fixed hold time (about 90 seconds of waves).
3. Use the existing fight AI; the cache has a simple health value. The Spectres' keeper walks out when the defense succeeds.
4. Remaining Arc Riders flee. Mission complete.

**Fail and retry**

- Cache destroyed.
- Wasted/busted.
- Retry from the start of the defense.

**On success**

> SABLE: They call us ghosts. Ghosts are just memories that haven't been paid off.
>
> SABLE: The Arc Riders didn't come for the cache. They came for the ledger of who bought what. They're afraid of the paperwork.

**Barks**

- Kilo (radio): *“It's not personal, Dex. It's a memory. We're taking it back.”*
- Sable: *“Hold the door. The archive doesn't run faster because you're nervous.”*
- Sable: *“Don't kill the keeper. He's the only one who remembers where the bodies are filed.”*

**Build note**

New defense objective. Use existing gang AI for the attacking Arc Riders and existing combat. Do not mark the cache as a turf node; do not change turf ownership or the gang war roster. Cap the attacking actors. The cache must be cleaned up after the mission. The player's Arc Riders marker does not make them friendly inside this scripted attack; story actors are separately spawned. If that is too confusing, have Kilo call and explain it's a retrieval crew acting without her knowledge. This is optional flavour.

---

#### 13 · DEAD AIR

**Act 2 · Spectres (3 of 3) · Giver: Sable · Host: Nest, The Stacks · Pay: $6,000 · SPECTRES MARKER**
**Requires:** 12. **Checkpoint:** 13 station / train / tape / surface.
**Note:** one of the Night Loop's old labs is the only place the House's last-call recording still exists.

**Briefing copy**

> SABLE: The House keeps its own Last Call on tape. It's in the old lab under the loop.
>
> SABLE: I can get you through the gate. The rest is feet. Afterglow station, Lantern Row. Take the last train down. Come up at Drowned Quarter.
>
> SABLE: The dead don't keep secrets. They keep better records.

**The job**

Use the Night Loop to reach the abandoned lab under Drowned Quarter and recover a recording of the House's Last Call plan.

**Flow**

1. Meet Sable at Nest. Go to Afterglow station in Lantern Row.
2. Enter the story Night Loop gate. There is no fare and no HEADHUNT assignment. A last train is waiting.
3. Board. Survive the platform and train wave of infected. Hours may be present; use the existing weapons and the same controls as HEADHUNT.
4. The train stops at Drowned Quarter. Exit into the abandoned lab. Find the tape; pick it up. Optional: grab a nearby cache of TAR (the old subway labs are where TAR comes from).
5. Take the stairs up at Drowned Quarter. Listen to the tape. Return to Sable at Nest or play it in the mission end. Sable gives the Spectres marker.

**The recording**

Aurelia's voice, dry and close:

> *“At 4:59, I close the Book. The six markers will be spent. The six crews become entries. The House becomes the city. Dex will collect them. He doesn't know what he's carrying. That's the beauty of a proxy.”*

**Fail and retry**

- Miss the last train or take the exit before the lab.
- Wasted/busted.
- Retry at the station or the last checkpoint. The tape is not destroyed.

**On success**

> SABLE: The dead don't keep secrets. They keep better records.
>
> SABLE: Now you know. You're not collecting markers for yourself. You're doing the House's collections.
>
> DEX: I'm collecting them for me.
>
> SABLE: Good. That's how you stay alive.

**Barks**

- Sable: *“The House throws its paperwork in the basement. Then it wonders why the basement remembers.”*
- Sable: *“Those aren't zombies. They're what the House does with a debt it can't collect.”*
- Sable: *“Take the stairs up, not down. I know how that sounds.”*

**Build note**

Reuse the HEADHUNT train, gates, wave, infected and stair systems. Add a story-only entry: no fare, no HEADHUNT job, specific stops Afterglow → Drowned Quarter. The player must be able to leave via the stairs. Do not require the player to clear a full 17-stop circuit. Clean up the story wave enemies at completion. Add TAR pickup if the Hustle integration is built. Set marker bit 3.

---

#### 14 · GHOST FREQUENCY

**Act 2 finale · The House · Giver: Aurelia via Lorraine · Host: Pulse, Lantern Row · Pay: $8,000**
**Requires:** 13 plus Arc Riders and Spectres markers. **Unlocks:** Act Three, mission 15.
**Checkpoint:** 14 Pulse interior / street.

**Invitation**

> LORRAINE: Hon, the Broker wants a word. Neutral ground. Pulse, Lantern Row.
>
> LORRAINE: She's even paying for the music. That's how you know it's bad.

**The job**

Aurelia has set a meeting at Pulse. It is a trap. The Broker wants the four markers; Dex has to get out of a locked club and through the Hours.

**Flow**

1. Drive to Pulse, Lantern Row. Enter; the club is full.
2. The music drops to a low, sub-bass frequency. The Broker's voice comes through the PA. She offers to buy the memory, the markers and Dex's future, in that order.
3. The doors lock. She says the Hours are already outside and the doors are staying that way. Inside the venue there is no combat; the Hours wait outside. Dex must reach the DJ booth, cut the **ghost frequency** and release the doors. Use first person and the Lens to find the breaker behind the booth. The crowd can be walked through; no weapons.
4. The doors open. Exit into the street. Hours are waiting. Fight or run.
5. Lose them in Lantern Row. Act Three title card. Mission complete.

**The PA script**

> AURELIA: Good evening, Halcyon. Tonight's special is a complete liquidation.
>
> AURELIA: You brought me four markers, Dex. You're a natural. Don't stop now.
>
> DEX: I'm not here to deliver.
>
> AURELIA: No? Then who's going to open the door?
>
> *The music stops. The doors lock. The lights go red.*
>
> AURELIA: Two more. Then we'll see whose name is on the night.

**Fail and retry**

- Wasted/busted outside.
- If the player leaves the venue without cutting the frequency, the doors stay locked; no exit until the booth is used.
- Retry at the street checkpoint if killed outside.

**On success**

> AURELIA (phone): You're making me look patient, Dex. I'm not patient. I'm leveraged.
>
> AURELIA: Two markers left. At 4:59, the Book closes.
>
> LORRAINE: Hon, you're going to need a better class of enemy. She's already got the bank.

**Barks**

- Aurelia: *“You're not a customer, Dex. You're an account. I'm deciding your interest rate.”*
- Hours: *“Please remain where you are. This is a courtesy.”*
- Aurelia: *“The House has been trying to reach you.”*

**Build note**

This is the showpiece use of Pulse, Lantern Row. Add the story lockdown state: music ducking, PA lines, doors locked, breaker interaction at the DJ booth. The Lens finds the breaker in first person. No combat inside. The Hours spawn outside when the doors open. This room must return to normal after the mission. Do not alter the regular dance action.

---

### ACT THREE — HARVEST

**Missions 15-21. Acid Kids, Scrappers, then the end.**
**One-line act:** The House needs the garden, the jet and the last two markers. Dex gives it a final answer at 4:59.

#### 15 · GREENHOUSE

**Act 3 · Acid Kids (1 of 3) · Giver: Moth · Host: Eden, Greenhollow · Pay: $6,000**
**Requires:** 14. **Checkpoint:** 15 start / pollen taken / delivered.

**Briefing copy**

> MOTH: The House is trying to buy Eden's pollen bank.
>
> MOTH: I need the blue beds out before the paperwork lands. Eden, Greenhollow. Bring gloves.
>
> MOTH: Use the lens. The blue bed doesn't show up on the normal cameras. It's shy.

**The job**

Harvest a crate of Eden Pollen before the House can seize the garden, then bring it to the Lowmarket drop.

**Flow**

1. Meet Moth at Eden. Enter the conservatory.
2. Switch to first person (`Y`); use the Lens to find the blue pollen bed. Harvest the crate (`E`).
3. Exit. The Hours are at the gate with a lien notice. Evade or fight; drive to Lowmarket.
4. Deliver to the Lowmarket drop (the Hustle lab area/safehouse). If the full Aurora integration is built, this grants the Eden Pollen supply and one Aurora batch. If not, this grants one mission-only Aurora batch.
5. Moth pays and explains the next step: the first batch goes to the Night Owl.

**The Aurora explanation**

> MOTH: Eden doesn't sell sunlight. It just grows the closest thing.
>
> MOTH: The bank wants the seeds. The bank can't have the seeds. The bank can go stand in traffic.
>
> MOTH: You ever eat a flower and wake up in a different tax bracket? No? Stick with me.

**Fail and retry**

- Wasted/busted.
- Lose the crate (if the player leaves the objective area for too long).
- Retry at the Eden entrance. Restore the crate.

**On success**

> MOTH: You've got soil on your jacket. It suits you.
>
> MOTH: That batch is going to make the graveyard shift feel like a sunrise. The House is going to hate it.

**Barks**

- Moth: *“Pollen's the only thing in this city that doesn't care who owns the corner.”*
- Hour: *“Eden is now a House asset. Please stand clear of the vegetation.”*
- Moth: *“They put a lien on a garden. A garden. I'm going to frame it.”*

**Build note**

Third Lens use. Add a blue pollen bed and harvest point inside Eden. Do not alter the normal Eden rest action. This is the trigger for Eden Pollen and Aurora. See Section 6.10 for the optional/lite paths. The Hours appear outside the venue.

---

#### 16 · NIGHT OWL SPECIAL

**Act 3 · Acid Kids (2 of 3) · Giver: Moth · Host: Eden, Greenhollow · Pay: $7,000**
**Requires:** 15. **Checkpoint:** 16 start / served / delivered payment.

**Briefing copy**

> MOTH: The first Aurora batch is ready. The graveyard shift at the Night Owl pays cash. The House pays in bullets.
>
> MOTH: Guess which one I prefer. Night Owl, The Current. Do not eat the product. I know what it looks like. It's a metaphor.

**The job**

Deliver the first Aurora batch to the Night Owl in The Current. The House has been watching the diner.

**Flow**

1. Meet Moth at Eden. If Dex does not have the batch, the mission grants one (and restores it on failure).
2. Drive to Night Owl, The Current.
3. Enter. Use the story counter interaction to serve the batch. The normal meal action can still heal Dex at the diner; serving the batch pays the mission's fee. The clientele reacts.
4. Exit. Hours are at the door. Fight or run.
5. Lose them and return to Moth or confirm the drop by phone. Moth pays.

**Fail and retry**

- Wasted/busted before delivery. Restore the batch and retry.
- If the player consumes/sells the batch outside the story interface, gate the counter on a "has batch" flag; if missing, fail and let them retry. Do not make the player grind a new batch.
- Hours pursuit does not have a timer; shake them or fight.

**On success**

> MOTH: The graveyard shift is the only honest market in the city. They have jobs. They pay. They don't ask why you're awake.
>
> MOTH: The House is going to come back louder. I can hear the paperwork from here.

**Barks**

- Moth: *“Do not eat the product. I know what it looks like. It's a metaphor.”*
- Diner regular: *“That's the first thing I've tasted in years that didn't remind me of the bank.”*
- Hour: *“The House has a lien on that recipe.”*

**Build note**

Story counter action inside the Night Owl, The Current. The existing meal/health action must remain available and unchanged. No interior combat. If Aurora is not integrated into Hustle, the batch is a story item and cannot be sold elsewhere. If Aurora is integrated, the mission must not consume the batch twice or let the player sell the only mission batch. Freeze the batch or grant it immediately before the mission.

---

#### 17 · THE GREEN CATHEDRAL

**Act 3 · Acid Kids (3 of 3) · Giver: Moth · Host: Eden, Greenhollow · Pay: $8,000 · ACID KIDS MARKER**
**Requires:** 16. **Checkpoint:** 17 start / defense.

**Briefing copy**

> MOTH: The Hours are coming for the garden. Not a letter. Not a lien. A crew.
>
> MOTH: You've been good to us. Help us hold the door and I'll give you something the House can't buy.

**The job**

Defend Eden from a full House raid.

**Flow**

1. Meet Moth at Eden. The Hours arrive with vans.
2. Defend Eden's entrance/greenhouse for two waves. The Acid Kids fight alongside Dex. Combat is outside the venue; the interior can be used as a non-combat refuge.
3. The Hours fall back. Moth gives the Acid Kids marker.
4. Act Three continues; Wrench should call next.

**Fail and retry**

- Eden objective destroyed.
- Wasted/busted.
- Retry from the start of the defense. Reset Hours waves.

**On success**

> MOTH: They're not taking the garden. I don't care whose name is on the deed.
>
> MOTH: You break a flower, it grows back. You break a bank, it calls its lawyers.
>
> MOTH: Here. Now you're part of the garden. Don't ask which part.

**Barks**

- Moth: *“Six crews, Dex. You keep collecting these, the bank's going to start charging you rent.”*
- Hour: *“This is a repossession. The vegetation is collateral.”*
- Moth: *“I'm going to plant something on their graves. Something nice.”*

**Build note**

New defend objective at Eden. Use existing combat and the Acid Kids as allies; cap the number of Hours. Set marker bit 4. The Eden interior remains combat-free. Clear all story actors at end. Do not change turf ownership.

---

#### 18 · TOWED

**Act 3 · Scrappers (1 of 3) · Giver: Wrench · Host: Night Owl, Blackwater · Pay: $6,000**
**Requires:** 17. **Checkpoint:** 18 start / car taken / delivered.

**Briefing copy**

> WRENCH: I need a red Vandal V8. The one with the red line and the bad attitude, from the Redline garage in Cinderfields.
>
> WRENCH: Bring it to Blackwater with the wheels on. I can work with wheels. I can't work with a philosophical statement.

**The job**

Steal a red Redline Vandal V8 from the Redline Garage in Cinderfields and deliver it to the Scrappers at Blackwater.

**Flow**

1. Meet Wrench at Night Owl, Blackwater.
2. Drive to Redline Garage in Cinderfields. The red Vandal is on or by the lifts. Take it.
3. Redline notices. A pursuit car follows. Lose it or wreck it.
4. Deliver the Vandal to Wrench at Blackwater.
5. Wrench pays and lets slip that the car is for a plane, not a race.

**Fail and retry**

- Vandal destroyed or lost.
- Wasted/busted.
- Retry at the last stage. Respawn the Vandal at Redline Garage.

**On success**

> WRENCH: Red ones are faster. Don't ask me how. I don't trust the colour either.
>
> WRENCH: That car's not going on a lift. It's going into a jet. You'll see.

**Barks**

- Wrench: *“Quay 87's got seven planes. I keep them alive with bad language and stolen parts.”*
- Redline pursuer: *“That's the second red one this week! Who keeps leaving the keys in these?!”*
- Wrench: *“Bring it back with the wheels on. I can't work with a philosophical statement.”*

**Build note**

Uses the Redline Garage public venue for the source vehicle, but all action is outside. Do not alter its normal inspect/car-lift action. The car theft must not change Redline's marker or gang membership.

---

#### 19 · LATE SHIFT

**Act 3 · Scrappers (2 of 3) · Giver: Wrench · Host: Night Owl, Blackwater · Pay: $7,000**
**Requires:** 18. **Checkpoint:** 19 start / truck / delivered.

**Briefing copy**

> WRENCH: The House has my engine hauler pinned at the Blackwater diner. That engine's for the jet.
>
> WRENCH: Get it moving. Quay 87. If they're already there when you arrive, that's your problem. I'm a mechanic, not a guidance counsellor.

**The job**

Break a House siege at the Blackwater Night Owl, take the flatbed carrying the jet engine, and bring it to Quay 87.

**Flow**

1. Meet Wrench at the diner. The Hours arrive while Dex is there.
2. Fight the Hours outside the diner (the interior is combat-free; use it to heal/rest if needed). Clear the lot.
3. Get in the flatbed and drive it to Quay 87. Hours pursue.
4. Deliver the engine to the carrier ramp. Wrench pays. The Broker's exit plan starts to make sense.

**Fail and retry**

- Flatbed destroyed or lost.
- Wasted/busted.
- Retry from the checkpoint. Restore the flatbed.

**On success**

> WRENCH: That engine's worth more than this diner. Don't tell the diner.
>
> WRENCH: They're not after the engine. They're after the fact that we have a plane. There's a difference. It's the difference between a crime and a merger.

**Barks**

- Wrench: *“They're seizing engines. You don't seize engines unless you're planning to leave.”*
- Hour: *“The aircraft is collateral.”*
- Wrench: *“The Broker's been fueling a jet she hasn't declared. That's not a customer. That's a flight risk.”*

**Build note**

Combat at the Blackwater diner exterior. Use the flatbed mission vehicle and cargo logic. Do not enable combat inside the diner. The Hours should be cleaned up after completion. This mission reveals the Broker's escape plan to the player, not to the world.

---

#### 20 · QUAY 87

**Act 3 · Scrappers (3 of 3) · Giver: Wrench · Host: Quay 87, Blackwater · Pay: $8,000 · SCRAPPERS MARKER**
**Requires:** 19. **Checkpoint:** 20 launch / beacons landed.

**Briefing copy**

> WRENCH: The Kestrel's ready. I need a shakedown flight before the Broker uses her.
>
> WRENCH: Four beacons: Blackwater, Drowned Quarter, the Needle, the Span. Then bring her home.
>
> WRENCH: No guns, no heroics. If the strip says DECK SECURE, you did it right.

**The job**

Fly a Kestrel 27 through four sky beacons over the city and land back on Quay 87. This is the story's flight mission.

**Flow**

1. Meet Wrench on the Quay 87 flight deck. Walk to the Kestrel 27 and board (`F`).
2. Launch using the existing catapult rule. Follow the amber/cyan story beacon markers in the flight HUD. No weapons; no enemies.
3. Fly through the four beacons: over Blackwater, Drowned Quarter, the Needle and The Span.
4. Return to Quay 87. Use the assisted return (`R`) or hand-fly the final approach. Land.
5. On `DECK SECURE`, leave the jet (`F`). Wrench gives the Scrappers marker.

**Fail and retry**

- A hard crash resets the jet on deck. Relaunch; beacons already collected stay collected.
- A generous mission timer (optional; 6 real minutes) can be used to force a clean route. If it expires, retry at the deck.
- No combat. Aircraft weapons remain off.

**On success**

> WRENCH: She flies. The carrier's ready.
>
> WRENCH: And the Broker's been fueling her for a trip she hasn't declared. You know what that means.
>
> DEX: She's not planning to stay for the last call.
>
> WRENCH: Nobody who buys that much fuel is planning to stay for anything.

**On marker**

> WRENCH: This is a Scrappers marker. When the sky falls, call.
>
> WRENCH: Now get some sleep. Or don't. I hear you've got a bank appointment.

**Barks**

- Wrench: *“She's old, loud, and only slightly on fire. That's a personality, not a problem.”*
- Wrench: *“Don't clip the Needle. The tip's decorative, but the building's load-bearing.”*
- Aurelia (mid-flight radio): *“Enjoy the view, Dex. It's the last time you'll see it from the outside.”*

**Build note**

New story flight mode. Reuse the existing boarding, catapult, flight HUD, assisted landing, hard-collision reset and deck-secure logic. Add four sky beacons and a story completion callback. No weapons, no other aircraft, no new flight physics. The free-flight system and the seven jets remain available outside the story. Set marker bit 5. Flight is not saved mid-air.

---

#### 21 · LAST CALL

**Act 3 finale · The House · Giver: Aurelia · Host: Aurum, Spire Core · Pay: $25,000 · ENDING**
**Requires:** 20 plus all six marker bits. **Checkpoint:** 21 Aurum / street / station / train / Quay 87 / Book / flight.

**Invitation**

> AURELIA: You have all six. We're closing the Book at 4:59.
>
> AURELIA: Come to Aurum. Bring the markers. I'll bring a pen.

**The job**

The whole campaign lands here: a meeting at Aurum, a firefight, the last train, a carrier fight, the Book and a final flight over the city Dex now owns.

**Flow**

1. **Aurum, 4:00 AM.** Enter the venue. At the counter, Aurelia and the Book are waiting. Full scene in Section 7.3. She offers Dex a partnership and reveals the foreclosure. Dex places the six markers on the Book. The Compact summons the six crews. Aurelia triggers the Hours; she takes the Book and exits through the back. No combat inside the venue.
2. **Aurum exterior.** Exit. The Hours are waiting. The six crews' cars begin to arrive; use the IFONE to call one crew for backup (Section 6.11). Fight through the plaza. Aurelia's car pulls away toward **The Exchange station**.
3. **The Exchange station.** Follow the marker. The station is open. The last train is waiting. Aurelia gets on with the Book. Board the train.
4. **Night Loop.** A scripted express ride from The Exchange to **Blackwater**. Survive two waves of infected and Hours on the platform/train. The train stops at Blackwater. Exit up the stairs. No fare, no HEADHUNT job.
5. **Quay 87.** Drive from Blackwater to Quay 87. Wrench and the Scrappers are on the deck, but the Hours have seized the ramp. Fight up the ramp and across the flight deck. Aurelia is at her jet with the Book; Wrench refuses to launch it. The Hours make their last stand. Defeat them. Aurelia drops the Book.
6. **The Book.** Pick up the Book. Press `E` to sign. Short scene (Section 7.3). The six crew leaders call in. The timer stops. Title card. Pay.
7. **Victory lap.** Wrench gives Dex the Kestrel. Walk to it, board, launch, fly the final circuit, and land. On `DECK SECURE`, the campaign is complete.

**The timer**

The House's Book closes at 4:59. The mission starts at 4:00. Use a **LAST CALL** countdown of roughly 15 real minutes, displayed in the HUD as `BOOK CLOSES 4:59`, starting when the Aurum meeting ends. It stops when Dex signs the Book. On expiry, fail with `THE BOOK CLOSED.` and retry from the last checkpoint. If that is too punishing in testing, use a cosmetic countdown; do not ship a final that is impossible on an average machine.

**Fail and retry**

- Timer expiry.
- Wasted/busted.
- Losing the Book or losing the Broker at any chase stage.
- Retry from the most recent stage checkpoint. Do not re-award cash or the Book twice.
- The victory lap cannot fail; crashes reset the Kestrel on deck. The Book is already signed.

**On success**

- `lc.done = true`, `lc.broker = true`.
- All six crews become neutral to Dex in free roam.
- The Hours stop spawning outside scripted scenes.
- Marker call-in remains available (Section 6.11).
- The story card shows the completed campaign and the Broker title.
- Ending cards and post-game messages in Sections 7.5 and 6.12.

**Barks**

- AURELIA: *“You think I'm the villain? I'm the only one who ever paid the light bill.”*
- AURELIA: *“The sun doesn't rise here, Dex. It files for bankruptcy.”*
- DEX: *“Then I'll take the night shift.”*
- WRENCH: *“Deck's clear. The Kestrel's fueled. First flight's free.”*
- The six leaders, across the IFONE, one after another: *“You call, I come.”*

**Build note**

This is the largest new scene in the campaign. It uses every major system once: Aurum interior scene, Hours combat, marker summon, station chase, Night Loop train, Quay 87, Book signing, Kestrel flight. Build it as a small stage machine (`FINAL_MEETING → FINAL_STREET → FINAL_STATION → FINAL_TRAIN → FINAL_QUAY → FINAL_BOOK → FINAL_FLIGHT → FINAL_DONE`) so each checkpoint can be retried independently. Use the existing systems, not a separate film. Do not allow the player to enter the final train before the street fight, or Quay 87 before the train; stage gates keep the story legible.

## 6. Systems contract

This section is the build specification. It uses the names and behavior of the final build. The story can be implemented without new external assets, without new map geometry, without changing the Archive, and without replacing any existing system.

### 6.1 Story module and state machine

Add a **story module** parallel to the existing job definitions. Do not repurpose the old `DEF` array, the old job flags or the old cast indices.

Each story mission needs a static entry with:

- number and ID (`LC01`…`LC21`),
- title,
- act,
- crew and giver cast ID,
- host anchor and optional target venue,
- prerequisite (previous mission number; mission 21 additionally requires marker mask `0x3f`),
- pay,
- marker bit (0 if none),
- mission-script identifier,
- phone/briefing copy,
- next-call and failure copy.

State:

```text
lc.started       bool
lc01..lc21       bool, one per completed mission
lc.markers       six-bit mask
lc.act           int 1..3 (derived; stored for cards and UI)
lc.done          bool
lc.broker        bool
```

The current offered mission is derived from the chain: first unfinished mission whose predecessor is done. A transient `lc.stage` may exist in memory while a mission runs, but it is **not required in the save**. Save only between missions.

The active mission is stored in RAM, not serialized mid-run. If the player quits during a story mission, the mission restarts from its host or the last act checkpoint. This is consistent with the existing game's approach to jobs and HEADHUNT, and it avoids saving moving actors, mission vehicles, timers and spawned Hours.

**Do not let old job flags and story flags share names.** Old the-job flags are not renamed. New flags use `lc` or `hal.story.*` only.

**Do not award twice.** Completion, marker, pay and chapter unlock are guarded by the mission flag. A retry of an already-completed mission cannot pay again.

### 6.2 Story start, card and call behavior

- A story **offer** exists from the start of any Halcyon save without `lc.started`. It is a card/marker, not a forced cutscene.
- On a new game, Sledge's offer arrives as an IFONE text after about 20 seconds of controlled free roam. Do not interrupt an existing call, race, job, HEADHUNT run, pursuit or venue visit. Queue it.
- When the player talks to Sledge and accepts mission 01, set `lc.started`. The story is now in progress.
- Each completed mission queues the next call/text. The next host marker is placed in free roam.
- After mission 07, show the Act Two card. After mission 14, show the Act Three card. After mission 21, show the ending cards.
- Do not block the Archive crossing between story missions. During an active story mission, treat it as active work and block the crossing, as the gate already does for jobs, races, HEADHUNT and pursuits.
- Do not let story calls appear while the player is inside a venue, in the Archive, in a race, in an active job, in a story mission or in a pursuit. Queue them. They can appear as soon as the player is back in Halcyon free roam.
- Do not let story markers override the current old-job marker. Use a distinct story icon and allow both to exist; the IFONE card is the authority on what is next.
- **Fast travel:** allowed between story missions, using the existing on-foot map travel. It must not skip a story trigger or let the player start a story mission from an invalid place. During an active story mission, fast travel remains unavailable under the existing "active job" restriction. The final is not fast-travellable.

### 6.3 Hosts, markers and actors

**Host placement**

- Story leaders stand at the host venue's pavement apron. Use the existing `venues[]` entry and its `foot()` position, then move to the nearest valid pedestrian node **to the side** of the doorway. Do not block the door interaction or the mission trig­ger.
- The hosts are cast actors, not generic gang members. Spawn them for the mission offer and despawn them when the mission starts or after the offer expires. They are invulnerable and non-hostile until the mission starts. No gang member should attack them; the area can be marked story-safe.
- Aurelia is the exception: she is inside Aurum for missions 07 and 21. Place her behind or beside the counter, not on the counter interaction point. Use a seated/standing idle; she does not need lip-sync.
- Story hosts do not need to be joinable leaders and must not be added to `GANG_NAME`. Existing crews and the GANGS page are unchanged.
- If the player fails a mission, respawn the host at the checkpoint/host. If the player abandons, keep the next host marker.

**Markers on the map**

- Story marker icon: a distinct glyph (use a small gold “L” or a diamond; do not reuse the old job pin). Colour it with the current crew's colour for crew missions and gold for House missions.
- World objective rings: reuse the existing job ring and marker style in the crew colour. Do not reuse the pink/yellow race markers except for mission 02.
- Marker targets: 
  - mission 01: foundry, then courier, then Ironworks;
  - mission 02: Harp Tolls start line;
  - mission 03: convoy, truck, Redline Garage;
  - etc. Each script owns its own target list.
- Map labels and IFONE destinations should agree. The player must always be able to find the next objective without reading this document.

**Story-safe rule**

If the player has a crew marker or is in a story truce, the crew's street soldiers should not attack on sight during that block. This can be a simple story mask checked before gang aggression. Do not change the crew's ownership, membership or normal behavior after the block.

### 6.4 The markers, the Book and the GANGS display

Markers are story flags plus six bit values. They do not replace or consume turf, crew income or gang membership.

- Add a **marker strip** to the IFONE story card: six pips, crew colours, grey until earned, bright when earned.
- Add the same six pips under **MARKERS** in the pause-menu GANGS page. Label it `CREW MARKERS` and show the crews that owe Dex a marker. This is the only new item on that page; do not rewrite the page.
- On earning a marker, show a full-screen or top-of-screen toast in the crew colour: `REDLINE MARKER EARNED — Call it in from the GANGS page.` If call-in is not built, end the toast after the name.
- A marker can never be sold, dropped or destroyed. It is not a Hustle item and is not shared with the Archive.
- The Book is a story prop. At Aurum it sits on the counter with six circular sockets. It is not an inventory item. In mission 07 it can be visible with empty sockets. In mission 21 it must be visible with the socket sequence.
- The Book must never be a mission vehicle, a pickup that can be despawned or an object affected by explosions before its scene.
- Turf ownership, joinable gang membership and the 12-corner economy are untouched by the story. The House's victory is expressed through `lc.done`, `lc.broker`, the Book and the ending, not by rewriting `GANG_TURF_INIT`.

### 6.5 The Hours

The Hours are a **spawn-only enemy faction**, not a seventh crew.

Recommended implementation:

- Do not add them to `GANG_N`, `GANG_NAME` or the joinable crew list. Do not add turfs.
- Add a dedicated `Hour` flag/kind in the existing actor/vehicle data, or a separate faction enum used by the same NPC and car systems. If you must use the existing gang integer, use a clearly separated sentinel and make sure every array indexed by crew ID is guarded. A separate flag is safer.
- Look: charcoal suit, grey shirt, gold tie/hourglass pin. Cars: black with gold detailing; sedans/SUVs. Use the existing procedural clothing/vehicle-colour system.
- AI: armed, hostile to Dex and to crew NPCs while scripted; they do not join gangs, back up crews, pay markers, own corners or appear in the GANGS page. Police may engage them like other armed criminals.
- Spawn per mission and clean up on success/fail. No ambient Hours in ordinary free roam.
- Weapon progression: bat/pistol early; SMG/pistols later; the final squad may carry SMGs. Keep it fair by using the existing damage values and cover behavior.
- Barks use caller ID `THE HOUSE`: *“Good evening. Your account is overdue.”* / *“Please remain where you are. This is a courtesy.”*
- Do not make the Hours a bullet-sponge boss. They are a threat by number and position, not a health bar. Aurelia does not fight.

**Crew limit:** during the final, do not spawn six full crews plus Hours at once. Use the story abstraction in 6.12: all six crews are summoned diegetically, but only the player's called crew and a few scripted allies are present, while the rest hold the perimeter off-screen.

### 6.6 The Lens and first person

The Lens is the story's reason to press `Y`.

- Unlock: at the start of mission 05. It is part of the story, not a permanent base-game upgrade. Once unlocked, it remains available in free roam.
- It works **only in first person**. There is no new key. Toggle first person with `Y`; the Lens is passive.
- Story objects with a House tag receive a small pulsing blue-gold glint, visible at close range and in line of sight, only in first person. The glint can be a screen-space overlay or a world sprite; it must not show through walls and must not highlight enemies.
- The normal interaction prompt still does the work (`E` or the venue's existing action). The Lens identifies; the player interacts.
- Use it for:
  - Mission 05 — the real Prism sculpture.
  - Mission 11 — the cold-room door/tag at Pulse, Drowned Quarter.
  - Mission 14 — the hidden breaker behind the Pulse DJ booth.
  - Mission 15 — the blue pollen bed in Eden.
  - Mission 21 — the six Book sockets at Aurum (optional confirmation; the Book can be used with `E` regardless).
- Mission 05 must teach it: `Y — first person` and *“Look for the Exchange's mark.”* The glint should be visible from a normal standing distance, not require pixel-hunting.
- Do not force first person in combat, driving or flight. The Lens has no combat function.
- Accessibility fallback: if a player cannot find a glint after a short time, the mission can pulse it through the normal inspect prompt, but the first-person glint remains the intended route. Do not remove the first-person requirement from the presentation.

### 6.7 Venue interactions

The rule remains: **these are social spaces; street combat stays outside.** Every addition below is a prompt, a mini-game, a prop pickup or a dialogue; none enables weapons inside.

| Venue | Mission | Addition | Existing behavior that must not change |
|---|---|---|---|
| Ironworks | 04 | **Sparring**: timing meter with an opponent/target score. Win = keys. Loss = retry. | Normal gym timing action, stamina/training output |
| Extra Life | 09 | **Ghost Cabinet**: timing challenge with a target score; success spawns token. | Normal arcade scores and prizes |
| Velvet | 10 | **Dance-off**: three short rounds, timing prompts, crowd score; win opens VIP rope. | Normal dance animation/interaction |
| Prism | 05 | **Sculpture swap**: Lens glint, `E` swap, replica left behind. | Normal inspect/view action |
| Pulse, Drowned Quarter | 11 | Cold-room door and case; Lens glint on door. | Normal dance floor |
| Pulse, Lantern Row | 14 | Lockdown sequence; Lens breaker at DJ booth; doors open. | Normal dance floor and music |
| Night Owl, The Current | 16 | Serve Aurora batch at counter. | $10 meal/health action |
| Eden | 15 | Pollen bed harvest; Lens glint. | Rest/stamina action |
| Aurum | 07, 21 | Aurelia dialogue; Book interaction/sign. | Account/cash display action |
| Redline Garage | 18 | Source car on the lot; theft outside. | Inspect/lift action |
| Nest | 11-13 | Host point only; The Comb is exterior combat. | Rest action |
| Night Owl, Blackwater | 18, 19 | Host/brief; exterior fight in 19. | Meal/health action |
| Quay 87 | 20, 21 | Story flight beacons and final launch. | Free flight with all seven aircraft |

Implementation rule:

- Each story interaction is governed by a mission-active flag and a per-venue sub-state. When the flag is off, the room behaves exactly as it does now.
- On mission success/fail, clear the venue sub-state, despawn story props and restore the normal action.
- Use the existing timing-meter rendering for gym, arcade and dance-off. Do not build three unrelated mini-game frameworks.
- Use the existing `E` prompt style. Display a short line of guidance when the player enters the room for the first time on that mission.
- If the player leaves the venue early, they may re-enter; the interaction state persists for that mission. If they fail outside, retry at the nearest checkpoint and reset the venue state.
- No cutscene should lock the player in a venue unless it is mission 07 or 21; those two dialogue scenes can lock movement for their duration. Keep them under about 90 seconds each.

**Aurelia's scenes (07 and 21).** The only interior story actor. Place her behind/beside the Aurum counter. Use the existing actor rendering and idle animations. She does not need to walk, fight or use a special animation. The Book is a prop at the counter. During the scene, suspend HUD prompts except dialogue advance, and restore them after. In mission 07, the player leaves via the front door; the Hours are outside. In mission 21, Aurelia exits through the back with the Book; the player exits to the street and sees the chase marker.

### 6.8 Story flight

The current build's flight is free flight only, with no jobs or weapons. Last Call adds a **story flight objective layer**; it does not add aircraft weapons or change the flight model.

- Boarding, catapult launch, throttle, banking, climb/dive, camera, assist, landing and hard-collision reset are unchanged.
- **Required exception:** the current `JetPilot` boarding check refuses to board when a job is active (`missions.cur >= 0`). Add a narrow story exception so boarding is allowed only when `LC20` or the final flight stage is active. Do not remove the guard for old jobs, races or HEADHUNT. The same exception must let the final victory-lap Kestrel be boarded after the Book scene.
- The flight envelope in the final build has a soft ceiling around 287-319 m and an edge at the map boundary. Keep the beacons below about 260 m and inside the boundary; 130-230 m is the safe band over the city. Place them clear of the Needle, the towers and the bridge gantries. Validate with a real flight path.
- Mission 20 uses a Kestrel 27. Mission 21's victory lap uses a Kestrel 27.
- Four beacons for mission 20:
  - over Blackwater (the docks),
  - over Drowned Quarter,
  - over the Needle (Spire Core),
  - over The Span.
  Suggested positions are in Appendix A. Tune them by flying the route; do not place a beacon over a tower that the aircraft cannot clear.
- The boarding point is the Quay 87 flight deck (the carrier deck, roughly x -750…-648, z 945…995 in the current build). Wrench stands on the deck near the ramp, not inside the aircraft.
- Mission 21's victory lap needs one or two beacons, or can be a simple “take off, fly, land” objective. No enemies.
- Beacons are captured by proximity; show them on the flight heading/radar and in the world as rings. If the existing flight HUD can show only the home bearing, add a small objective strip; keep the existing speed/altitude display.
- No weapons, missiles, air combat, enemy aircraft, or bomb bays.
- Completion callback: `DECK SECURE` + leave the jet. For mission 20, set the Scrappers marker and return to Quay 87 on foot. For mission 21, complete the campaign after landing.
- A hard crash resets the jet on deck. Collected beacons stay collected for mission 20. No fail due to crash; no lost mission progress. If you add a timer, show it clearly and make it generous; six real minutes for four beacons is enough for a first-time pilot.
- The seven free-flight jets remain exactly as they are outside story missions. Story flight is session-local like the existing flights.

### 6.9 Story Night Loop

The metro system already has the 17-stop Night Loop, gates, infected, waves, train doors and stairs. Last Call adds **story ride** mode.

- Story gate at the relevant station, with a sign:
  - Mission 13: `LAST CALL / SERVICE TO DROWNED QUARTER`.
  - Mission 21: `LAST CALL / SERVICE TO BLACKWATER`.
- A story ride has no fare, no HEADHUNT assignment and no HEADHUNT payout. It does not add stops to the normal loop.
- Reuse the train, door, wave and surface-return logic. Mission 13: one wave; mission 21: two waves. Use existing infected and optionally Hours as additional enemies.
- The trip ends at the story destination. The player leaves via the station stairs. Do not require clearing all 17 stops.
- Mission 13's Drowned Quarter exit must connect to a small old-lab space for the tape. Use an existing under-platform area or a short new interior of the same style; this is the only new walkable story space outside the current rooms. Alternatively, make the tape a prop on the Drowned Quarter platform and skip the lab if scope is tight. Recommended: a small lab off the platform.
- Mission 21's Blackwater exit returns the player to the street; the train sequence ends there.
- On success/fail, despawn story waves and return the station to normal. HEADHUNT must remain exactly as it is.
- The existing HEADHUNT "LAST CALL" message can play at the start of the story ride as a deliberate echo of the campaign title. It is flavour, not a requirement.

### 6.10 The Hustle: Eden Pollen and Aurora

**Two levels of implementation.**

**Level 1 (mandatory for the story): mission-only Aurora.**
- Mission 15 grants a mission item `Aurora batch` and unlocks the idea; mission 16 consumes it at the Night Owl.
- No Hustle arrays change. The story still name-checks Volt, Veil, Surge, Halo and Prism and uses the existing Hustle systems elsewhere.
- This is the safe fallback and is fully consistent with the mission scripts.

**Level 2 (recommended polish): full Hustle integration.**
- Add a sixth precursor: **EDEN POLLEN**, short name `POLLEN`. Description: *“Blue-gold pollen from the Eden beds. Grows in the dark.”* Price $18. It is hidden in the supply UI until mission 15.
- Add a sixth product: **AURORA**. Description: *“A golden hit that makes the club believe in morning. The House has already bought the paperwork.”* Value $240. Nerve cost 4. XP 24. Cook time about 10 game minutes base plus 3 per unit.
- Recipe: **2 LUX + 2 GEL + 1 POLLEN**. (If you prefer a 5-product feel, 2 LUX + 1 POLLEN + 1 GEL is also acceptable; pick one and test the economy.)
- Unlock: hidden until mission 15. Once mission 15 completes, Aurora is cookable without a rank gate; it is a story recipe. Do not change the rank gates of the existing five products or the Night Market unlock.
- Supply: after mission 15, the Night Market sells Pollen at $18; the Eden bed can be harvested once per in-game night for 2 Pollen. The first harvest is part of mission 15.
- Mission 15 grants 3 Pollen and 1 Aurora batch so no grind is needed. Mission 16 requires 1 Aurora; if the player has none, grant one. On mission failure, restore the batch.
- Add a sixth row to the Hustle Lab and a sixth supply line. Make sure the 720×840 Hustle layout does not overflow; use a compact row and colour the icon gold.
- Existing save arrays must default the new entries to zero. Do not break old saves. Do not change the existing five products' values, recipes or rank thresholds.
- If this proves too costly, use Level 1. Do not block the campaign on it.

### 6.11 Crew call-in

After each crew's marker is earned, the player can call that crew for backup in free roam. This is the tangible reward for the marker and the reason the endgame feels like a crew game.

- UI: IFONE story card or GANGS page, list of earned markers with `CALL`. Only earned markers can be called.
- Effect: use the existing gang backup behavior to spawn the crew's signature car or bike with three to four members near the player. They engage the player's enemies for a short time, then leave.
- Limit: one active call, 180-second cooldown, no calls during a story mission, old job, race, HEADHUNT, pursuit or venue interior. If no valid road point is available, do not consume the cooldown and show a short failure line.
- The marker is **not** consumed. This is a favor, not a one-shot summons. The final still requires the marker bits, and uses the markers at the Book. The call-in is a separate convenience.
- Story finale: the call is scripted (one crew arrives after the Aurum meeting), not dependent on this system. If call-in is not built, the finale still spawns a scripted crew car.
- Post-game: all six call-in options remain. This is the "you own the night" toy.
- Do not let call-in change gang membership, turf ownership, the crew war roster or the GANGS page's normal "join crew" function.

### 6.12 Finale stage machine

Mission 21 must be built as stages with checkpoints, not as one monolithic script. Use a story-local enum:

```text
FINAL_NONE
FINAL_MEETING    inside Aurum; dialogue; markers into the Book; no combat
FINAL_STREET     outside; Hours; call one crew; fight to the exchange station
FINAL_STATION    reach The Exchange station; board the last train
FINAL_TRAIN      Night Loop ride; two waves; exit at Blackwater
FINAL_QUAY       drive to Quay 87; fight up the ramp and deck
FINAL_BOOK       recover and sign the Book; no combat
FINAL_FLIGHT     Kestrel victory lap
FINAL_DONE
```

- The **Book closes** timer (if built) starts when the meeting ends and stops when the Book is signed. Start the world clock at 4:00 AM and hold it; show `BOOK CLOSES 4:59`. The timer should be visibly separate from health and stamina. Use 15 real minutes as the default; tune in playtest.
- **Checkpoints:** after the meeting, after the street fight, on boarding the train, on leaving at Blackwater, at the Quay 87 ramp, after the Book scene. Failing resets to the last stage; do not replay the Aurum dialogue except on the first attempt or if the player retries the meeting.
- **No saves mid-final.** If the player quits, restart from the beginning of the final (or its last act checkpoint if you add one). The ending is saved on completion.
- **Crew summon abstraction:** when the six markers go into the Book, trigger radio/IFONE calls from all six leaders and one or two crew backup cars at the street fight. Do not spawn six crews simultaneously. Use the `THE NIGHT ANSWERS` card and the leader voices to carry the idea.
- **Aurelia is not a boss:** no boss health bar. The Hours are the obstacle. At the Book scene she is cornered and loses the Book; do not add a fistfight with her.
- **Quay 87:** the Scrappers are allies; the Hours hold the ramp/deck. The Broker's jet is a prop/vehicle; it does not take off. The player's Kestrel is a separate, flyable aircraft. The victory lap starts only after `FINAL_BOOK` is complete.
- **Flight:** final victory lap cannot fail the campaign. Crashes reset on deck; the Book is already signed. Finish at `DECK SECURE`; then complete the campaign.
- **After completion:** unfreeze/restore the clock. Sync `lc.done`, `lc.broker`, pay, ending cards, post-game state. Do not carry the final timer into free roam.

### 6.13 Post-game: the House is Dex

On mission 21 completion:

- `lc.done = true`, `lc.broker = true`.
- Narrative reason the crews accept the result: in the Book scene Dex cancels the six crews' debts. The crews keep their corners; Dex owns the House. This is why the all-crews-neutral post-game state is earned rather than arbitrary.
- All six crew markers are still owned for the purposes of the UI and call-in; the Book has been signed. Keep `lc.markers = 0x3f`.
- If the player is not a member of a crew, all six crews treat Dex as neutral in free roam. They still fight each other. If the player has joined a crew, normal membership and rivalry behavior may still apply; do not erase the player's choice.
- The Hours do not spawn outside their scripted mission spots. There are no random House squads after the ending.
- The IFONE story card reads `THE LAST CALL — COMPLETE` and `BROKER OF THE NIGHT` (or similar). Add this badge to the story card; do not rewrite the whole phone.
- **Free-roam spawn after the ending:** when the victory-lap landing completes, leave the player on the Quay 87 flight deck. Their last ground vehicle stays where they left it; fast travel, the old jobs, Hustle and the rest of free roam are immediately available. Do not force a teleport to Lowmarket.
- Optional House cut: every 45 seconds pay Dex 25% of the total income of all 12 corners. The 12 base incomes total 342, so that is 85 or 86 per 45 seconds. This is an optional endgame reward; do not add it if it destabilises the economy. Label it on the Hustle/story card as `HOUSE CUT`.
- Optional Aurum ticker text change: `EXCHANGE / OWNER: DEX`. Purely cosmetic. Do not alter the venue's existing account action.
- Old Neighborhood Contracts remain available. Fast travel remains available. HEADHUNT, flight, races, Hustle and the 17 subway stops remain.
- The Archive remains unchanged and accessible between missions/after the ending. Story flags are Halcyon-local and do not travel.

### 6.14 Compatibility checklist

**Do not:**

- Replace or delete the existing 12 jobs, their flags, cast, rewards or calls.
- Add stars, daylight or a new ending branch.
- Add combat inside the 12 venue rooms.
- Add aircraft weapons, enemy aircraft or air combat.
- Require the old 12 jobs to finish before the story.
- Change the permanent-night clock outside the final timer.
- Change Archive behavior, Archive save rows or the Archive campaign.
- Put a second phone OS in the game; extend IFONE.
- Add a new city district, road, venue, subway stop or aircraft model.
- Let story calls interrupt races, jobs, HEADHUNT or pursuits.
- Let the story change turf ownership, crew membership or crew income.
- Use old job flag names for story state.
- Save an active story mission's moving actors or timer.

**Do:**

- Make the story additive and testable in isolation.
- Keep story combat on the street, in the Night Loop, on the carrier and in the normal exterior world.
- Let the player ignore the story and do all other content.
- Keep the ending saved, and allow free roam afterward.
- Preserve the existing Archive handoff.

### 6.15 Priority table

| Priority | Item | Why / fallback |
|---|---|---|
| **MUST** | 21-mission chain, hosts, phone copy, payouts, markers, save flags | The story |
| **MUST** | Six new leaders + Aurelia cast, host placement, looks | The cast |
| **MUST** | Story IFONE card, calls, marker strip, map icon | The player's guide |
| **MUST** | The Hours enemy faction and all scripted appearances | The campaign's antagonist force |
| **MUST** | Lens and the five glint sites in first person | Missions 05, 11, 14, 15, 21 |
| **MUST** | Story venue actions: gym spar, Ghost Cabinet, Velvet dance-off, Prism swap, cold room, diner serve, Eden harvest, Aurum meeting/Book | The venues are the campaign |
| **MUST** | Story flight mission 20 and final victory lap | The planes and the ending |
| **MUST** | Story Night Loop rides 13 and 21 | The metro and the ending |
| **MUST** | Final stage machine, Book prop, ending cards, post-game flags | The ending |
| **MUST** | Full regression of old jobs, venues, gang wars, HEADHUNT, flight, Archive | Do not break the build |
| **SHOULD** | Full Aurora/Pollen Hustle integration | Adds economy depth; Level 1 fallback exists |
| **SHOULD** | Crew marker call-in | Makes markers feel earned; finale has scripted ally fallback |
| **SHOULD** | Final 4:59 timer | Matches the title; cosmetic fallback exists |
| **SHOULD** | Broker actor in the Act 1 Aurum scene | She is already needed in the final; this is a second use |
| **SHOULD** | Post-game all-crew neutrality | The "you own the night" feeling; falls back to normal gang rules |
| **SHOULD** | Night Desk IFONE headlines | GTA 2 tone; easy to cut |
| **MAY** | Broker cut income, ticker name, flight contracts, extra gym bonuses, extra dance records | Nice extras, none load-bearing |
| **MAY** | Expanded radio/DJ content | Needs new audio or text assets; not required |
| **MAY** | Additional side activities inside venues | The main campaign does not depend on them |

## 7. Presentation, key scenes and dialogue

The game's existing presentation tools are enough: phone calls, subtitles, mission title cards, venue interiors, the map, the HUD and the dialogue/caption system. The scene scripts below are the canonical beats. They can be trimmed for pacing, but do not change the decisions.

### 7.1 · Act 1 Broker scene (mission 07, Aurum)

**Setting:** inside Aurum, Spire Core. Day/night is irrelevant; the venue is always bright. Aurelia is behind the counter with the Book. The trading ticker is doing normal business. No weapons, no Hours, no combat.

**Staging:** The player enters, walks to the counter and presses `E`. The scene can lock movement. Aurelia does not approach. The Book sits open on the counter, showing six circular sockets.

```text
AURELIA: You're Dex. You're late.

DEX: Traffic.

AURELIA: In Halcyon? No. There's just a lot of it.

AURELIA: You're carrying two markers. Sledge's and Vale's. I'd like them.

DEX: They were gifts.

AURELIA: Everything in this city is a loan. Some of us just get better interest.

        She turns the Book around. Six empty sockets.

AURELIA: The six markers are the only keys to the Book. The crews hold them.
         You have two. I need six.

DEX: Then it sounds like you need me.

AURELIA: I need a pair of hands. You're a pair of hands. The rest is negotiable.

AURELIA: The Book closes at 4:59. Every night. This is the last time I intend
         to close it without a better signature. The six crews become entries.
         The House becomes the city. Everyone else gets a receipt.

DEX: And me?

AURELIA: Bring me the other four and I'll make you a partner. Don't, and I'll
         make you a cautionary tale. The pay's worse.

DEX: And if I spend them myself?

AURELIA: Then you'd be me. You'd need a better suit.

DEX: You're not worried I'll keep them?

AURELIA: A marker can't be stolen, Dex. Only spent by the one who holds it.
         That's not magic. That's policy.

        She closes the Book.

AURELIA: You have until 4:59. Consider this a performance review.

        The counter lights dim. The front doors unlock.
```

**On the way out:** the Hours are on the pavement. Their lines play as they draw weapons. The PA clicks on:

```text
AURELIA (PA): Consider this a performance review.
```

**Why she lets him leave:** she needs a proxy who can earn the other markers. She believes she can take them at the Book. She does not take his two markers because the policy says they must be spent by the holder, and she has not yet given him a reason to spend them for her. She is arrogant enough to think she can manufacture that reason.

### 7.2 · The memory scenes (missions 09-10 and 13)

**Mission 09 — first half.** The arcade token plays a few seconds of a handheld camcorder image. Show it as a short in-engine flash, not external media: a warm/gold grade over the skyline, the word `MORNING` in the current title font, then cut to black. Two voices under it.

```text
A WOMAN'S VOICE: The Exchange owns the morning.
                 The night is collateral.
                 Buy every copy.
```

Use Aurelia's normal voice if possible, with a slightly older/recorded filter. The scene is 4-6 seconds.

**Mission 10 — full memory.** Kilo plays both halves. The sunrise flash returns for a second or two. It ends on the six-slot Book and Aurelia's voice:

```text
AURELIA: At 4:59, the Book closes.
         Six markers. One signature.
         The House keeps its doors open.
```

**Mission 13 — the Last Call recording.** The tape is more recent and less composed. It is the Broker's own planning meeting, with paper and a clock in the room. The player hears it over a black/gold card or a static shot of the lab:

```text
AURELIA: At 4:59, I close the Book.
         The six markers will be spent.
         The six crews become entries.
         The House becomes the city.
         Dex will collect them. He doesn't know what he's carrying.
         That's the beauty of a proxy.
```

The player already knows Dex is not going to spend them for her. Sable's line after the tape is the act's thesis: *“Now you know. You're not collecting markers for yourself. You're doing the House's collections.”* Dex's reply is the turn: *“I'm collecting them for me.”*

### 7.3 · The final scene (mission 21, Aurum and Quay 87)

**Aurum, 4:00 AM.** Same counter, same Book. The six markers are in Dex's hand. The Book is open. Aurelia is behind the counter. The world clock should read a little before 4:00 or just past it.

```text
AURELIA: You have all six. You're late.

DEX: I brought a pen.

AURELIA: No. I have the pen.

        She looks at the six slots.

AURELIA: Everything in this city is a loan, Dex. Even the night.
         I'm not going to pretend I don't want what you're holding.
         I'm going to pretend it's a merger.

DEX: You said a marker can't be stolen.

AURELIA: It can't. It has to be spent.

DEX: Then I'm spending them.

        He sets the markers into the Book, one by one. They light in their
        crew colours. Six phones buzz at once. The ticker stops moving.

AURELIA: You called them. You think they'll come for you?

DEX: They'll come for you.

AURELIA: You don't know how to be the house.

DEX: I know how to keep the door open.

        She grabs the Book and runs for the back. No combat inside.
```

**Aurum exterior.** The Hours are on the street. One crew car answers the player's call. Use the IFONE marker call or the scripted ally car. The six phones buzz with voicemail as the fight begins — short lines from each leader, intercut with combat or played at the end of the fight:

```text
SLEDGE: You called. I came. I'm already regretting it.

VALE: Congratulations on the acquisition. Please don't touch the artwork.

KILO: You still owe me a delivery. I'll take it out in trade.

SABLE: The house remembers. So do I.

MOTH: I knew you'd grow on me. Like a rash.

WRENCH: The Book's paperwork. The carrier's still mine. We clear?
```

**The Exchange station.** Aurelia is already at the platform. She gets on the last train. The doors are closing. The player boards. The train leaves. No fight inside the venue; this is now the Night Loop.

**Quay 87.** The Hours have taken the ramp. Wrench and the Scrappers are pinned near the deck. The Broker's black Kite is fueled and waiting. Wrench refuses to clear it for launch. The player fights up the ramp, across the flight deck, through the last Hours. Aurelia is at the jet with the Book.

```text
AURELIA: You can't spend it. You don't even know what it is.

DEX: It's a book. I can read.

AURELIA: It's not money. It's the habit. The city wakes up and pays before it
         knows why. You think you can just own that?

DEX: I think I can try.

AURELIA: The sun doesn't rise here, Dex. It files for bankruptcy.

DEX: Then I'll take the night shift.

        The Hours fall. Aurelia is finished. The Book is on the deck.
```

**The Book.** Dex picks it up. The HUD prompt changes to `E — SIGN THE BOOK`. He opens the Book. The first six pages are the crews. He strikes the debts through. The crews keep their corners. The House keeps its Book. In the space marked `HOUSE`, he writes his own name. The six slots close. The six leader calls play. The timer stops. Cut to black.

**Victory lap.** On the deck, Wrench points at the Kestrel.

```text
WRENCH: Deck's clear. The Kestrel's fueled. First flight's free.
```

The player boards, launches, flies a final circuit and lands. No timer, no enemies. The Kestrel's safe landing is the last input of the campaign.

### 7.4 · Ending cards and post-game

After the final landing (or immediately after the Book scene if you cut the victory lap; **don't cut the victory lap**):

```text
THE BOOK CLOSES.
THE CLOCK TURNS OVER.
4:59. THEN 8:00.
THE SUN DOESN'T COME UP.
THE CREWS KEEP THEIR CORNERS.
THE EXCHANGE OPENS ON TIME.
THE NAME ON THE DOOR IS YOURS.

HALCYON: LAST CALL
```

Then, as the game returns to free roam, one last IFONE call:

```text
MINA: I heard the Exchange has a new name on the door.
DEX: It's just a name.
MINA: It's my rent, Dex. Don't raise it.
```

Optional second call:

```text
LORRAINE: Hon, I always knew you'd end up behind a desk.
          I just thought it would be a smaller one.
```

The story card now reads `COMPLETE` and `BROKER OF THE NIGHT`. The night cycle resumes. The sun still does not rise. This is deliberate.

### 7.5 · IFONE Night Desk headlines (optional)

If the IFONE has a news/feed area, add these as short Gold-text items. They are pure GTA 2 garnish; cut them before cutting anything structural.

```text
AFTER ACT ONE:
  AURUM DENIES "MARKER SHORTAGE"; ALL WITHDRAWALS PROCEEDING NORMALLY.

AFTER ACT TWO:
  PULSE CLOSED FOR PLUMBING. PULSE REOPENS AS A NIGHTCLUB.

BEFORE THE FINAL:
  HOUSE ANNOUNCES ALL-CITY LAST CALL. CREWS ASKED TO BRING ID.

AFTER THE ENDING:
  EXCHANGE HAS NEW OWNER. SUN STILL DOESN'T COME UP. MARKETS UP.
```

Optional mid-act headlines:

```text
  LAST SUNRISE MEMORY FETCHES RECORD PRICE AT VELVET.
  BUYER DECLINES TO BE NAMED, OR ALIVE.

  EDEN GROWERS REPORT "UNUSUAL INTEREST" IN POLLEN.
  HOUSE CALLS IT A "GREEN INVESTMENT."

  SCRAPPERS DENY SELLING A JET TO "A MAN WITH A BRIEFCASE."
  THE JET WAS GREY.
```

### 7.6 · HUD, prompt and tutorial copy

Use the existing HUD and prompt renderer. Keep the strings short.

| Trigger | Copy |
|---|---|
| Story available | `THE LAST CALL — a job from Sledge — Ironworks, Rustline` |
| First host | `E — TALK TO SLEDGE` |
| Story marker | `LAST CALL` (with the crew's colour) |
| Marker earned | `REDLINE MARKER EARNED — Call it in from the GANGS page.` |
| Lens tutorial | `Y — FIRST PERSON / Look for the House mark.` |
| Lens active | `THE LENS — first person only` (brief, fade after a few seconds) |
| Prism swap | `E — SWAP SCULPTURE` |
| Ironworks spar | `SPAR — hit the centre.` |
| Ghost Cabinet | `GHOST CABINET — beat the score.` |
| Velvet dance | `DANCE-OFF — win the floor.` |
| Velvet VIP | `THE CROWD IS YOURS.` |
| Pulse cold room | `E — OPEN THE COLD ROOM` |
| Pulse finale | `CUT THE GHOST FREQUENCY` |
| Night Owl delivery | `E — SERVE THE BATCH` |
| Night Owl meal | `$10 — meal restores up to 35% health.` (existing prompt, unchanged) |
| Eden harvest | `E — HARVEST POLLEN` |
| Aurum meeting | `E — THE BROKER` |
| Book | `E — SIGN THE BOOK` |
| Story flight | `FLY THROUGH 4 BEACONS`, then `LAND AT QUAY 87` |
| Story train | `BOARD THE LAST TRAIN` |
| Final timer | `BOOK CLOSES 4:59` |
| Fail: timer | `THE BOOK CLOSED.` |
| Fail: generic | `THE HOUSE DOESN'T WAIT.` |
| Crew call | `CALL [CREW] — one favour` |
| Call unavailable | `No line of sight. No clear road. No favour.` |
| Post-game | `BROKER OF THE NIGHT` |

Do not use a giant tutorial overlay. The host dialogue and one short prompt are enough.

### 7.7 · New art and audio

**New cast looks** (all built from the existing procedural actor/clothing system; no external models):

- **Sledge:** large frame, red eye/optic glow, grey beard, worn leather mechanic's jacket, dark trousers, heavy boots.
- **Vale:** tall, pale, silver hair, fitted blue long coat or blazer, thin glasses, dark gloves.
- **Kilo:** small frame, shaved head, cyan courier shell/jacket, one leg brace, messenger bag, goggles pushed up, fingerless gloves.
- **Sable:** older frame, long dark coat, violet high collar/halo, chrome jaw plate, dark gloves, cassette or slim case in hand.
- **Moth:** small frame, oversized lime jacket covered in patches, big goggles, bright hair, tool belt/spray bottle, boots.
- **Wrench:** heavy frame, orange visor, welding apron over a dark shirt, one chrome arm, tool belt, soot.
- **Aurelia:** tall, grey-blonde hair, black tailored suit, gold cuff, gold earpiece, no visible weapon. Hands folded when idle. Use the venue's brighter lighting to make her the cleanest object in the room.
- **The Hours:** charcoal/grey suit, grey shirt, gold hourglass pin; no crew colour. Plain faces. Cars in charcoal with gold trim.

**New story props:**

- **Crew marker:** a palm-sized black token with a thin crew-colour edge. In UI, a simple six-slot pip strip. No need for an inventory icon outside the story card.
- **The Book:** black cover, brass corners, six circular sockets on the cover (or a six-slot page). Open it for the Aurum scenes. It must read as old, expensive and physical.
- **Lens glint:** a small blue-gold House glyph. It can borrow the Aurum mark or an hourglass. First-person only. Do not make it a full HUD marker.
- **Story beacons:** cyan/gold rings in the flight HUD and world; existing ring geometry can be reused.
- **Ghost Cabinet:** the Extra Life arcade cabinet with a different/taller score display and a small drawer under the screen.
- **Cold room:** a heavy service door with a blue cold-tag in Pulse, Drowned Quarter.
- **Pollen bed:** a blue-gold planter bed in Eden, slightly brighter than the other plants.

**Audio:**

- No new recorded voice is required. Use existing text/subtitle/phone delivery.
- For the memory recordings, use a captioned voice or text card. Do not add a new video asset. A short gold-white flash over the skyline can be done in-engine with existing post-processing; if that is risky, use a plain title card with the words `MORNING`.
- Duck the club music for the PA and memory sequences. Do not require new music tracks.
- Reuse the gym/arcade timing sounds for sparring, Ghost Cabinet and the dance-off. The player should recognise the "timing mini-game" language from Ironworks and Extra Life.
- The Hours should use the existing footstep, weapon and vehicle sounds. No new weapon sounds.

**Visual grading:**

- Act One: red and blue against wet rust and glass.
- Act Two: cyan, magenta, violet; club spill, gallery white, fast courier motion.
- Act Three: green, gold, orange; Eden leaves, diner chrome, carrier steel.
- The House: black and gold. The final at Quay 87 should be the only time gold and the cold blue of the carrier share a frame.

---

## 8. Build order, tests and risks

### 8.1 Build order

Use this order to keep the game playable after every phase.

**Phase 0 — Safety and baseline**

- Branch the build; record baseline tests.
- Confirm current regression targets: 356 Halcyon location anchors, 72 gameplay probes, 17 station entries and returns, street races, stunts, crews/Hustle, HEADHUNT, travel/saves.
- Freeze the Archive source. All new code is HAL-only.
- Add no external assets and no new dependencies.

**Phase 1 — Story spine**

- Add `lc` flags, marker mask, story save rows.
- Add story card to IFONE and the seven cast IDs (leaders + Broker). Look placeholders are fine.
- Add host markers and the 21 offers, even if every mission is a stub.
- Add the story icon, marker strip and act cards.
- Test the full gating and save/load of every flag with scripted completion.
- At this point the story should be playable from mission 01 to 21 as "talk to host, complete, get paid," with no missions. That proves the skeleton.

**Phase 2 — Act One and the shared systems**

- Build missions 01-07 form and function.
- Add Aurelia + Book in Aurum; the Act 1 Broker scene.
- Add the Hours and their first two fights.
- Add the Lens and mission 05/07.
- Add gym spar and the first Prism swap.
- Add the marker set/toast for Redline and Blue Shift.
- Test the old 12 jobs and Archive in the same build.

**Phase 3 — Act Two**

- Missions 08-14.
- Extra Life Ghost Cabinet and token.
- Velvet dance-off and VIP case.
- Pulse Drowned cold room.
- The Comb defense.
- Story Night Loop for mission 13.
- Pulse lockdown and Lens breaker for mission 14.
- Arc Riders/Spectres markers.

**Phase 4 — Act Three and the ending**

- Missions 15-20.
- Eden pollen bed, Aurora batch and Night Owl delivery.
- Acid Kids and Scrappers defenses.
- Story flight for mission 20.
- Mission 21 stage machine, final timer, Book, victory lap, ending cards.
- Post-game flags/neutrality.
- Marker call-in if included.
- Full-run test from a fresh profile and from a profile with all old jobs done.

**Phase 5 — Polish and optional**

- Night Desk headlines, crew call-in, broker cut, flight contracts, Hustle Aurora full integration.
- Additional title/radio flavour.
- Tune timers, target scores and payouts.
- Add docs and preview captures.

### 8.2 Acceptance tests

The campaign is done when all of these pass.

**Story chain**

- From a fresh profile, the Last Call card appears and Sledge's offer queues without interrupting Mina's old call.
- Each of the 21 missions can be started at its host, completed, and unlocks the next exactly once.
- No mission can be skipped; the final cannot start without all six marker bits.
- Act cards display at 01, 08, 15 and 21.
- Markers are awarded exactly at 03, 06, 10, 13, 17 and 20; they persist across save/load; they are not consumed by call-in.
- Cash is paid once; retry does not duplicate pay or markers.
- Quitting mid-mission does not corrupt the save; the mission can be restarted.

**Story systems**

- Story calls queue while the player is in an old job, race, HEADHUNT, pursuit or venue.
- The Hours spawn where scripted and are fully cleaned up after success/fail.
- Story Actors (leaders/Aurelia) are not in the GANGS page and do not change gang membership.
- The Lens is first-person-only; a tag is not visible in third person; the interaction works in first person.
- No interior venue mission enables weapons or combat.
- The final timer starts/stops at the right points, or is correctly cosmetic if disabled.
- The final stage checkpoints work; no sequence can be skipped by driving away and returning.
- After the ending, all six crew markers persist, the title card is gone, free roam resumes, and the Archive is still reachable.
- Post-game: if not in a crew, crews are neutral; if in a crew, normal rivalry rules may resume (document whichever is implemented).

**Story flight**

- Mission 20: board, launch, capture four beacons, land, DECK SECURE, marker, no weapons.
- Mission 21: victory lap launches only after Book scene; crash resets on deck; landing completes the campaign.
- Free flight with all seven aircraft still behaves exactly as before; no story flags leak into it.
- Flight is not saved mid-air.

**Story Night Loop**

- Mission 13: story gate at Afterglow, no fare, wave, tape, Drowned Quarter exit, surface return.
- Mission 21: The Exchange station, last train, two waves, Blackwater exit.
- Normal HEADHUNT, 17 stops, fares, waves, stairs and payouts are unchanged.
- Exiting via stairs early behaves as defined by the mission (fail/retry or continue).

**Venue interactions**

- Every venue's normal action still works when no story mission is active.
- Every venue's normal action still works after a story mission completes or fails.
- The five story interactions are limited to their relevant missions and restore cleanly.
- Prism swap via Lens; Ghost Cabinet target score; Velvet dance-off; Cold room; Diner serve; Eden harvest; Ironworks spar.
- No player can use weapons inside a venue as part of the story.

**Regressions**

- The current 12 Halcyon jobs all still start and finish with the same pay, hosts, rewards and flags.
- Existing cast, vehicles, garages, races, stunts, delivery, demolition, Hustle, HEADHUNT, crews, turf, wanted, hospitals, fast travel, flight and all 17 station entries behave as baseline.
- Archive tests are unchanged and Archive crossing/saves are unaffected.
- Existing saves load. Old save rows are not reinterpreted. New `hal.story.*` rows default safely.
- New story anchors pass the standing/clearance/location audit.
- 60,030 driving-observation check? Not a story test; traffic is unchanged. The baseline traffic tests should remain at baseline.
- No new network, external model, media or file dependency.
- No crash with story active and an old job completing; no duplicate call queue.

**Performance and playability**

- Final street scene stays near baseline frame time with the chosen actor cap; no six-full-crews spike.
- Internal rooms stay responsive with story props.
- The 15-minute final timer (if built) is achievable by a first-time player with checkpoints; if not, raise it or make it cosmetic.
- New mini-game target scores are achievable without frame-perfect play; retry is quick.

### 8.3 Risks and mitigations

| Risk | Mitigation |
|---|---|
| Scope: 21 missions plus new systems is large. | Build the linear spine first. Use existing jobs, races, venues, flight and metro plumbing. Cut the MAY items and the SHOULD extras before cutting mission functions. |
| Venue interiors become buggy when story state is added. | Isolate story flags per venue, reset on mission end/fail, keep base actions untouched, test all 12 doors. |
| Six crews at once in the finale. | Summon diegetically; spawn at most one called crew plus scripted allies. Use radio and cards for the rest. |
| Hours start leaking into free roam or gang UI. | Spawn/cleanup through a dedicated story manager. No Hours in the normal crew roster, no ambient spawns. |
| Lens is hard to find or makes players feel forced into first person. | Use a clear glint, a short prompt, a reasonable radius, line-of-sight, and an audio tick. Keep the Lens simple; do not hide core story outside it except the tagged objects. |
| Final timer frustrates. | Generous timer, checkpoints, stop at Book signing, optional cosmetic mode. |
| Story overlaps and confuses the old 12 jobs. | Separate IFONE card, distinct icon, separate flags, old jobs untouched. |
| Save corruption from a long finale. | No mid-mission save; stage checkpoints in memory; save only on completion. |
| The new Hustle product breaks old saves/UI. | Level 1 fallback; Level 2 arrays default to zero; test old saves; keep the old five products unchanged. |
| Flight/metro story modes break their free modes. | Add story flags, not global behavior changes. Test free flight and HEADHUNT separately. |
| Source is one huge translation unit with HAL and ARC copies. | Add only to HAL. Do not touch ARC. Search by symbol names; build one translation unit. |
| New cast collides with existing names/labels. | Sledge, Vale, Kilo, Sable, Moth, Wrench and Aurelia were checked against the final source. Avoid "Night Shift" (existing bike/tune), "Fizz" (existing soda/synth), and "Voss" (existing signage). |
| Tone drift into a serious crime drama. | Keep the barks short, the caps broad, the villains petty and the ending greedy, not redemptive. |

### 8.4 Documentation to update after the build

- `README.txt`: add a short **THE LAST CALL** section with start point and first step.
- `HALCYON.md`: add a story section, the marker/Book rules, the new cast, the final, and the post-game state.
- Correct the current line "Jobs and aircraft weapons are outside this flight mode" if story flight goes in. The new wording should say free flight has no jobs or weapons, and the story flight mission uses beacons only, with aircraft weapons still unavailable.
- Correct the current venue description if needed: the rooms remain social spaces; story interactions are conversa­tions and mini-games, no interior combat.
- Add the new cast and the Last Call icon to any photo guide or preview if you produce captures.
- Do not rewrite the Archive sections.

### 8.5 The one-line acceptance criterion

If a player can finish the 21 missions, sign the Book, fly the Kestrel home, and every old system still works, Last Call is done.

---

## Appendix A · Anchors, stations and story locations

All coordinates are metres, **x east**, **z south**, y up. These are the final-build seeds. Validate every new story host, prop and objective against the existing standing-clearance and routing checks.

### A.1 Venue doors

Use the final build's `venues[]` table and its `foot()` (wall + outward normal × 2.1 m). Place story hosts on the nearest valid pavement node **to the side** of the door, never on the doorway interaction point.

| Index | Venue | District | Type | Door x, z | Outward normal | Used in |
|---:|---|---|---|---|---|---|
| 0 | **PULSE** | Lantern Row | Dance club | 674, -234.494 | +x | 08, 09, 10 host; 14 interior |
| 1 | **VELVET** | Lantern Row | Nightclub | 844, -407.750 | +x | 10 interior |
| 2 | **AURUM** | Spire Core | Financial exchange | 299, 25.900 | +x | 07, 21 interior |
| 3 | **NEST** | The Stacks | Residents' lounge | 1094, 139.250 | +x | 11, 12, 13 host |
| 4 | **EXTRA LIFE** | Lowmarket | Arcade | 92, 291.800 | +x | 09 interior |
| 5 | **NIGHT OWL** | The Current | Diner | -365, -354.286 | -x | 16 interior |
| 6 | **IRONWORKS** | Rustline | Gym | -504, 190.700 | +x | 01, 03 host; 04 gym |
| 7 | **PRISM** | Glassworks | Art gallery | 1094, -630.006 | +x | 04, 05, 06 host; 05 interior |
| 8 | **REDLINE** | Cinderfields | Garage | -1517.1, -21.000 | +z | 18 source car |
| 9 | **EDEN** | Greenhollow | Conservatory | 93, -716.600 | +x | 15, 16, 17 host; 15 interior |
| 10 | **NIGHT OWL** | Blackwater | Diner | -472, 623.286 | -x | 18, 19 host; 19 exterior fight |
| 11 | **PULSE** | Drowned Quarter | Dance club | 1277.212, 660.000 | -z | 11 interior |

**Do not confuse** the venue at index 8 (the public Redline Garage in Cinderfields) with the Redline crew. The story uses the garage only as the source of a car in mission 18.

### A.2 Landmark and turf seeds

These points already exist in the final Halcyon survey. Use them as anchors or as the center of a search for a valid paved node.

| Point | x, z | Use |
|---|---|---|
| Lowmarket home / safehouse | 77, 300 | Return, story card start, mission 15 drop coords |
| Harp Tolls (Redline turf) | -1035, -17 | Mission 02 host/start |
| The Slate (Blue Shift turf) | 1145, -661 | Missions 03 and 06 convoy/ambush |
| The Comb (Spectres turf) | 1145, 108 | Mission 12 defense |
| The Belfry (Drowned Quarter) | 1320, 634 | Mission 11 case delivery |
| Redline Garage door | -1517.1, -21 | Mission 18 source |
| Quay 87 / carrier deck | -634, 15, 970 | Missions 20 and 21. The source pin is `{ -625, 15.3, 44 }` for the deck edge; the carrier and ramp are in Blackwater. |
| The Needle / Spire Core | 320, 0 | Flight beacon and skyline landmark |
| The Span | -1065, 0 | Flight beacon and mission 02 race geography |
| The Current (Aqua) | -381, -335 | Night Owl district |
| Greenhollow dome | 109, -737 | Eden district |
| Blackwater docks | -488, 645 | Scrappers territory / carrier approach |

### A.3 Story Night Loop stations

The station stairs below are from the final Halcyon night-loop table. Story rides use the gates at these stations, not new stops.

| Story use | Station | District | Stairs x, z | Exit |
|---|---|---|---|---|
| Mission 13 board | Afterglow | Lantern Row | 885.8, -417 | Waves → Drowned Quarter |
| Mission 13 exit | Drowned Quarter | Drowned Quarter | 1310.8, 656 | Lab / surface |
| Mission 21 board | The Exchange | Spire Core | 485.8, -99 | Waves → Blackwater |
| Mission 21 exit | Blackwater | Blackwater | -462.2, 656 | Quay 87 drive |

No change to the 17-stop order. No new stations. If an extra lab space is built off Drowned Quarter, keep it small and walkable; the recommended fallback is to put the tape on the platform.

### A.4 Suggested story flight beacons

These are starting points, not sacred constants. Stay under the soft ceiling (roughly 287-319 m) and inside the flight boundary. Rings should be large enough to fly through at normal cruise (radius around 55-75 m; capture radius around 90-110 m).

| Beacon | Approx. x, y, z | Note |
|---|---|---|
| Blackwater docks | -500, 150, 720 | Over the water/port, clear of cranes |
| Drowned Quarter | 1285, 145, 645 | Over the waterfront blocks |
| The Needle | 320, 235, 0 | High enough to clear the tower |
| The Span | -900, 140, 0 | Over the bridge corridor, clear of the gantries |

The Kestrel's controllable altitude in the flight code is constrained around 31-287 m by the simulation; the auto-return path climbs to roughly 245 m. Use a safe band of 130-230 m over the city and validate by flying the route. The carrier deck is about 15 m.

### A.5 Interior staging points

The rooms are separate loaded spaces. The story interactions should use the player's nearest valid position to the existing object; do not hard-code a new walkable rectangle unless one is needed.

- **Aurum:** Aurelia behind/beside the central counter; the Book on the counter; player interact point on the player side.
- **Prism:** the real sculpture is one of the existing kinetic sculptures; the glint is enough. Use the nearest free standing spot.
- **Extra Life:** the Ghost Cabinet is one of the existing cabinets; use its existing interaction point and add the token drawer.
- **Velvet:** the VIP rope is a new prop/line in front of the VIP area; it opens after the dance-off.
- **Pulse, Drowned Quarter:** add a cold-room door in a service wall; do not move the dance floor.
- **Pulse, Lantern Row:** breaker behind/inside the DJ booth; the PA speaks from the booth.
- **Night Owl, The Current:** the counter service point.
- **Eden:** the blue pollen bed as a new planter bed; do not block the arches.
- **Ironworks:** sparring uses the existing timing challenge point.
- **Night Owl, Blackwater:** briefing outside; the mission 19 fight is in the car park/door apron.
- **Quay 87:** Wrench on the deck near the ramp; the Broker's Kite on the deck with the player's Kestrel.

---

## Appendix B · Source identifiers and naming

### B.1 Where to add the code

The final `gridlock.cpp` is one huge C++17 translation unit containing both **HAL** (Halcyon) and **ARC** (Archive) code. Last Call is Halcyon-only. **Add to HAL. Do not touch ARC.** The Archive must still load, save and travel as it does now.

In the final build, the HAL story and cast code sit around the line ranges below. Treat these as approximate; search by the symbols, because any edit moves the line numbers.

| Symbol / table | Approx. location in final build | Why it matters |
|---|---|---|
| `venues[]` / `struct PublicDoor` | ~9154 | Host doors, `foot()`, interiors |
| `hStations[]` / `H_STOP_N` | ~9166 | Night Loop stations, stairs |
| `GANG_NAME`, `GANG_DESC`, `GANG_RIDE`, `GANG_VEH`, `GANG_TURF_*`, `struct Gangs` | ~93846-93950 | Existing six crews; do not add the Hours here |
| `CastId` / `CAST_NAME` (HAL) | ~109736 | Append the seven new cast IDs |
| `static const Def DEF[]` (HAL) | ~110105 | The existing 12 jobs; leave alone |
| Old Halcyon story/job scripts | ~110000-112000 | Use as the pattern for hosts, calls and staging |
| `DRUG_*` / `DrugState` (HAL) | ~113919 | The five-product Hustle; optional sixth product |
| `HEADHUNT` / under-track system | search `HEADHUNT`, station tables | Story train rides |
| `JetPilot` / Quay 87 flight | search `JetPilot`, `DECK SECURE` | Story flight; note the current boarding guard |
| `IFone` / IFONE apps | search `IFone`, `A_MAPS` | Story card and contacts |
| `Saves` | search `Saves` | Add Halcyon-local story rows |

The Archive has its own copies of many of these tables. Do not add story entries to ARC; its old jobs and cast must stay unchanged.

### B.2 Cast IDs

Append after the existing cast so old indices do not shift:

```text
C_SLEDGE  → "SLEDGE"
C_VALE    → "VALE"
C_KILO    → "KILO"
C_SABLE   → "SABLE"
C_MOTH    → "MOTH"
C_WRENCH  → "WRENCH"
C_BROKER  → "AURELIA"
```

The existing `C_ROLES` count grows by seven. The Hours use a separate faction/sentinel, not these cast IDs.

### B.3 Story keys

In memory and in the story card, these names are recommended:

```text
lc.started
lc01 … lc21
lc.markers     // bit 0 Redline … bit 5 Scrappers
lc.act
lc.done
lc.broker
```

In the save, write them as Halcyon-local rows:

```text
hal.lc.started
hal.lc01 … hal.lc21
hal.lc.markers
hal.lc.act
hal.lc.done
hal.lc.broker
```

Use the existing tagged save-row mechanism. Do not store story state in shared/Archive fields. If you use a different key style, keep the bits and names equivalent.

### B.4 Names that already exist

Avoid these existing labels when naming code variables or on-screen terms:

- **Night Shift** — an existing bike tune/vehicle label. The story app is `THE LAST CALL`.
- **Fizz / FIZZ!** — existing soda and synth labels. The Acid Kids leader is **Moth**.
- **A. VOSS** — existing building/signage lettering. The Broker is **Aurelia**.
- **Pollen** — existing street-name text. Use **EDEN POLLEN** for the precursor.
- **Last Call** — already an existing HEADHUNT subway line. The story title intentionally echoes it. Do not rename HEADHUNT.
- **The Exchange** — the existing station and the House's public name. Use **the House** in dialogue for the institution and **The Exchange station** for the stop.
- **Redline** — both a crew and the public garage. Use **Redline Garage** for the venue.
- **Kilo, Sledge, Vale, Sable, Moth, Wrench, Aurelia** — checked as new names; none of these is an existing character or venue label in the final source.

---

## Appendix C · Reduce-scope and cut list

The story must ship whole. If time or risk forces cuts, cut in this order. Preserve the 21-mission chain, the markers, the final and the old content above all.

| Order | Cut / fallback | What remains |
|---:|---|---|
| 1 | Night Desk headlines, Broker cut, ticker rename, extra flight contracts, gym bonuses | GTA 2 feel is reduced; campaign intact |
| 2 | Full Aurora Hustle integration | Use Level 1: mission 15 grants a mission-only Aurora batch; mission 16 consumes it. All Aurora dialogue and missions remain. |
| 3 | Crew marker call-in | Markers remain story keys and final requirements. The final spawns one scripted crew car. GANGS page still shows the marker strip. |
| 4 | Final 4:59 timer | Keep the 4:00 clock and the "Book closes" card as flavor; remove the fail state. |
| 5 | Aurelia interior actor for mission 07 (keep her for mission 21) | The first Broker meeting can be delivered through the Aurum counter/PA with the Book visible. Do not cut her from the final. |
| 6 | Post-game crew neutrality | Story still completes and saves; crews may behave normally. The Broker title remains. |
| 7 | Aurelia actor for both scenes | Fall back to the Book prop plus phone/PA dialogue. This is the last narrative cut; the final should still show the Book and ending cards. |
| 8 | Dance-off / arcade / gym story mini-games | Replace each with its existing venue action plus a short timed interaction: dance for the rope, play once for the token, train once for the keys. Keep the location and story beat. |
| 9 | **Do not cut** | 21-mission chain, six markers, Hours, Lens, story flight, story Night Loop, the final's multi-stage structure, old content regression |

**If you must ship the absolute minimum:** 21 linear missions; seven cast roles; Hours; story IFONE/markers; one Lens use (mission 05) plus mission 11/15; story flight (mission 20) and metro (mission 13/21); final at Aurum/station/Quay; ending. Every venue appears in a mission, even if its interaction is a simple prompt.

---

## Appendix D · Final checklist for the build AI

1. **Baseline first.** Run the current tests; save the results. This campaign is additive.
2. **Read Section 0 and Section 6 before touching code.** The story is not a new city; it is a new layer on Halcyon.
3. **Build the spine first.** Flags, car/IFONE card, cast, hosts, 21 stubs, markers. Do not start with the final.
4. **Then Act One.** Aurelia, Book, Hours, Lens, the first two markers, the Broker meeting.
5. **Then Act Two.** Clubs, arcade, the memory reveal, Night Loop, the Pulse ambush.
6. **Then Act Three and the final.** Weaving, Eden, the carrier, the Book, the Kestrel.
7. **Run the old systems after every phase.** The 12 jobs, 17 stations, flight, Hustle, venues, gang system, fast travel, Archive travel and saves still have to work.
8. **No new assets.** Use procedural actors, existing rooms, existing props, existing fonts, existing music and text dialogue.
9. **No daylight.** No branch. No hero. No new map.
10. **Test the ending twice:** once from a fresh profile, once from a profile that already completed the old 12 jobs. Both must see the same campaign.

> **End of story bible.**  
> *The house always wins. This time, it's you.*






