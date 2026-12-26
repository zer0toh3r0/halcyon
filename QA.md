# Last Call · Voiced Edition

## Voice coverage

The Windows executable contains 229 recorded cues, about 18 minutes and 7 seconds of dialogue across 16 roles. All 21 story missions have voice acting. Volume is adjustable. The voice bus plays from memory, lowers the game mix during dialogue and drives the speaker’s jaw from the recording. The story’s title cards remain silent. The Archive, incidental free-roam messages and separate Neighborhood job chain are outside this recording pass.

The performances use Sound and the two voice references selected for the trailer. The game reuses Dex’s exact trailer reply and parts of Aurelia’s trailer recording. Additional performances use the same corresponding reference for each role. They are generated takes. Some changes in timbre, accent or word emphasis remain audible, especially in early Dex lines and Wrench’s garage scenes. Some takes were retimed or pitch-adjusted. The recollections and PA use additional filtering.

Eight Moth lines were rewritten for Eden and its diner handoff after the original take was unavailable. The new scene follows a singing flower and Moth’s memory of her grandmother’s piano. The gameplay and rewards stay the same. The script also restores three phone lines, corrects callout speakers and activates situational dialogue. Source/Cues.tsv is the record of the delivered lines. The original bible is unchanged.

## Checks on this edition

- The optimized Windows executable opened the embedded bank with exactly 229 cues. Its Halcyon audit returned zero issues in 381 locations and its two-city save conversion passed.
- A hidden instrumented build checked 229 distinct runtime speaker and subtitle pairs against that same bank. All 229 resolved. Tests passed for interruption, pause, redraw, skip, retry, the five PA cues, Kestrel radio, the epilogue and subtitle timing.
- The offline game mixer rendered every clip. Every result produced audible, finite output, moved the jaw signal and stopped. The highest sampled peak stayed below full scale. A per-line comparison of recorded and mixed energy over time found no lost or silent line.
- The scripted progression run passed through all 21 missions and restored the end state. Venue, flight, truck and train tests ran separately. These checks use scripted movement and encounter shortcuts. They are not a manual playthrough. The mixer test used offline output without controlling the desktop or changing the PC’s audio settings.
- Both editions share the Last Call profile, including when you start a new game. Game files in Last Call and Halcyon matched their original hashes. The notes below give additional context on testing of the underlying story release.

## Last Call baseline tests

All play checks ran in the background. The visual tests used OpenGL 4.1 on an RTX 4070 Ti SUPER. This was an automated test pass with in-engine rendering and input. It did not include a human playing all 21 missions consecutively.

| Check | Result |
| --- | --- |
| Windows release | Compiled the full two-city source with MinGW-w64 GCC 16.2.0 at -O2. Verified the shipped binary and source against the build output. |
| Release location audit | 381 of 381 Halcyon locations passed, including the 21 story contacts. All 371 road junctions, 1,829 foot routes and 5,370 driving nodes in the topology check were connected. |
| Other city | The Archive passed 309 of 310 checks. Its old firehouse chainsaw fails standing clearance. Lott Demolition has a free alternative. |
| Profile compatibility | The release passed a Halcyon to Archive to Halcyon save conversion with 17 jobs completed, five markers, an updated balance, pollen and Aurora. |
| Title and save | Tested the empty Load Game option, New Game, confirmation before replacement, the opening message and police deferral. In an isolated test directory, the game wrote the first job autosave. A second process used Load Game and verified the next offer, one completed job and $1,540 including the starting $40. |
| Campaign | All 21 contacts, briefings, payouts, marker changes and save conversions passed in order. The test received $126,500 in mission pay, checked the six-marker clock, forced a timeout, retried and loaded the end state. |
| Room interactions | Separate runs checked doorway clearance, timing challenges, rematches, the Lens, pickups, the desk conversations, all six sockets and return to the street. |
| Transit | Tested both story trains, the ambush, station exits, the recording and early departure. Tested a loaded truck on the ramp, both Kestrel routes, beacon progression, impact recovery and landing. |
| Crews and Hustle | Checked marker calls, backup vehicles, cooldowns, mission truces and postgame membership. Tested Aurora unlock, crafting, stock protection, delivery, retries and the older save format. |
| Other city systems | Development builds ran 72 neighborhood checks, 17 station checks and 80 fast-travel arrivals. Also exercised wanted stars, gang fights and police backup, damage to buildings and streets, car impacts and free flight. |
| Film | In-engine footage with staged cameras, edited timing, captions, titles and a separate soundtrack. Verified 960 frames at 1920 × 1080, 30 fps, 32 seconds, H.264 and 48 kHz stereo AAC. The whole export decoded successfully. |

## Test boundaries

The baseline location audits and two-city format test ran on the original Last Call release binary. The play tests used instrumented builds of the Halcyon side with a hidden render target and isolated saves. The long progression test moved the player and vehicles between objectives, cleared some enemy encounters directly and supplied room, train and flight success states. Separate tests exercised those mechanics. These tests establish progression, interactions and persistence. They cannot rule out every traffic obstruction or establish combat balance, long-session stability or performance on another PC.

## Edition details

- The old skate lesson is available at Mina’s phone. Starting the story does not require the lesson.
- Free roam still has five wanted levels. Last Call suppresses player wanted stars for active story jobs. Crew conflict and scripted pursuers remain separate.
- A legacy sexual interaction that could target child NPCs was removed in both cities of this edition.
- The story trailer uses its own soundtrack and cinematic camera moves. The spoken campaign is in the game executable.
- The supplied story bible contains major spoilers. The in-game prompts describe the controls, checkpoints and encounter rules implemented in this build.
