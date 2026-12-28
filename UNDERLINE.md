# The Underline 1.1 · Build and test notes

[Play the trailer](Underline.mp4) · [Discord version](Underline-Discord.mp4) · [Driver’s guide](Underline.html)

This Windows x64 build is a separate copy of The Underline. Both use the Livewire save folder. Close the other version before playing. Back up your slots before returning to an older build, since old clients can discard new tuning fields.

## Release files

| File | Bytes | SHA-256 |
| --- | ---: | --- |
| [Windows game](gridlock.exe) | 159,717,013 | `0aa66939251eaa9e08b9798ca48bde8ca1b26f9f29e65cfe4f2214b09878c1a5` |
| [Game and source ZIP](../Last%20Call%20-%20Underline%201.1.zip) | 207,442,071 | `8bb69c884350337cfd0d36aa814aec6ac79a2ea1095c1dfc863f76ef1b16f133` |
| [1080p trailer](Underline.mp4) | 66,835,705 | `b9eb461792c0937f92094a4bacfe6ba97669da6f11e9be2eda1e252e0e6cd6c1` |
| [Discord trailer](Underline-Discord.mp4) | 8,920,599 | `d7ba336ee381d542aa92b2d93f700c15d46d893796cf1a3dfe0a37c9e8bca7b3` |

The previous executable and ZIP matched their original hashes. All 412 files in this archive matched their source files. A separate extraction loaded the embedded voice banks and regenerated the identical executable from the linked binary and packed assets.

Both 32-second edits use the same in-engine footage, staged camera passes, original generated instrumental, game voices and engine effects. The footage predates the final race-only crash protection. Both versions decoded end to end with 960 frames and stereo AAC audio.

The ZIP includes the executable, source and build inputs. The guide, gallery, video files and temporary tests stay outside the archive.

## Racing and the garage

* **Fast Travel → Underground.** Open the map and press T or Xbox Y. Move left once from Districts. The Pit sells used cars, Crown Motor House offers test drives and the home garage stores your builds. The tab also lists both salvage yards and both street meets. Locks follow the racing chapter. All seven door landings, keyboard controls and simulated Xbox inputs passed the 35 travel checks.
* **Crash protection.** Underline, street and story race cars keep their wheels, steering and full engine output. A harness keeps Dex in the car on a hard front impact. Speed loss, dents, broken glass and panel loss still matter, and each gate repairs a running car. Motorcycle falls, unrelated traffic and ordinary driving retain their usual rules. The protection only applies during an active race. It does not prevent explicit wrecks, drowning or losing a race on time.
* **Workshop.** From Finish go up twice to Studio collection. Cycle through five coordinated designs and back to Current to recover your draft. Individual parts and paint remain editable until confirmation. The bars show the new power, top speed and grip with white ticks for the installed values.
* **Race board.** The red marker is the grid and gold marks the finish. White points are the gates. Circuits finish back at the start. Read the next direction above the road and look for the numbered gantry. The countdown reserves a clear launch lane. Civilian traffic thins during a race and returns to normal afterwards.
* **Crew.** The Pit uses fitted suits, stitched number panels and a standing pose rig with planted shoes. Workshop details include gauges, hose reels, vises and diagnostics. See the [4K studio view](Preview/Underline/studio.jpg) and [travel menu](Preview/Underline/travel.jpg).

## Dispatch

![Separate home tiles on IFONE](Preview/Underline/inbox.jpg)

The two threads share one notification slot. Dismiss keeps the specified job or racing chapter quiet across saves. It never advances the story, charges an entry or signs a slip. A later offer has a different number and can notify again. Click the third button with Left Alt held, press the displayed L key, or use D-pad Down. The original Neighborhood list remains accessible in Dispatch.

A route pin leaves the player in place. Direct starts require free roam on foot with no heat or active job. Choosing Travel + Start Job takes Dex to the original contact and begins the briefing. Spin’s Travel to Pit action sends Dex to the same interior as the street entrance. After the introduction, Choose Car and Race opens the correct board. Entry and wager confirmations remain mandatory. See [the controls](README.txt) for more.

## What was exercised

* **IFONE.** The controller and mouse share a single visible SMS card. The automated test dismissed two different offers, parsed a save and reloaded it, opened the two home widgets and the original Neighborhood tab, and launched the racing intro, Signal and the Long Run board. It started the second job via the actual handset controls and tested all 21 briefing launches through the same dispatch function, including both Exchange visits. This is entry coverage. It does not represent a new playthrough of all 21 jobs.
* **Racing story.** A separate run covered 82 checks including the invite, all six results, chapter transitions, award ownership, the five prizes, the starter car and both Vanta registrations. The transaction test moves the vehicle to each gate to isolate the outcome. Continuous road tests are described below. An uninterrupted pass timed all seven scenes at 569.08 seconds. All 108 AI-generated spoken cues reached the in-game dialogue mixer with signal. No lines were substituted from the main story.
* **Economy.** The tests migrated 22 and 44 vehicles with paint, previewed, cancelled and bought upgrades, bought and sold a car, previewed night stock, took a test drive, withdrew from a pink slip and won a cash rematch. An explicitly forced wreck transferred a registered Vanta. Saving and loading retained its ID and finish. The next win returned that car and a further victory transferred the community car. Six of seven street calls found a safe bay in the final run. The seventh correctly declined the delivery.
* **Art.** The automated fitment test covered 1,852 model, part and detail combinations across all 44 models, with zero reported faults. This checks generated geometry and limits, not every possible combination of user-selected parts from every camera angle. The 44 model comparisons and 5 prize sliders use rendered vehicles. The story, collection, workshop and race entry examples were rendered at 3840 × 2160. The release preflight checks the JPEG files and 4K screenshots. It lives outside the ZIP.
* **Livewire.** Existing Livewire, clinic, visible hardware, wear, market, response, city, walking and drone checks passed on the integration snapshot before the last dispatch and grid fixes. Before this release the character motion check covered 4,005 poses and 384 seats, plus 40 Night Loop characters. The two campaign banks keep the existing 241 and 121 cues. The unchanged originals, 399 anchors, archive round-trip and exact stock vehicles have their own regression checks.
* **Limits.** Tests used isolated Windows profiles and background OpenGL targets. The input driver exercised game bindings and simulated touch events. A physical Xbox controller and a live user's saves were not used. Ambient traffic, manual steering and settings will change race times.

## Performance sample

The test ran offscreen on Windows with an NVIDIA GeForce RTX 4070 Ti SUPER, OpenGL 4.1.0 and driver 610.88. Each 1920 × 1080 scene ran for 24 warm-up frames and 240 timed frames with simulation and rendering active. The test did not open an audio device. The street counts include all simulated traffic. Other builds were running in the background, so the timings give a sample of this machine under load.

| Sample | Active traffic or interior population | Mean ms | 95th percentile ms |
| --- | --- | ---: | ---: |
| Lantern Row, Native | 425 vehicles | 7.24 | 11.58 |
| Lantern Row, Adaptive | 456 vehicles | 6.36 | 8.05 |
| Lantern Row, Performance, 1280 × 720 internal | 480 vehicles | 4.70 | 5.88 |
| The Pit, Native | 17 cars, 35 people | 3.01 | 3.45 |
| Home garage, Native | 8 cars, 1 person | 1.71 | 1.36 |
| Crown Motor House, Native | 9 cars, 1 person | 1.60 | 1.18 |
| Cut’s Yard, Native | 4 cars, 2 people | 1.54 | 1.35 |
| Kiln Salvage, Native | 4 cars, 2 people | 1.48 | 1.22 |
| Lantern meet, Native | 10 cars, 31 people | 2.15 | 2.44 |
| Spire meet, Native | 10 cars, 31 people | 2.62 | 2.95 |

The mean includes a final wait for the GPU. The 95th percentile measures frame intervals before that wait, so it can fall below the mean when the GPU queue is busy. Initialization took 13.68 seconds. The legacy and extension vehicle buffer counts together total 534.44 MiB. The exhaustive uncompressed extra-part estimate is 229.75 MiB if all variants are generated. Runtime uses a shared lazy cache keyed by model, part, option and detail. Paint, accent and pattern motion use shader data, with no added per-car image maps. This is a geometry estimate, not total GPU memory. The separate venue sweep reached 18 cars and 35 people at the Pit and 11 cars and 31 people at each satellite.

The separate 4K gallery run tested 34 floor layouts across seven venues. All 920 interactions were reachable from the entrance. The test sampled 23,424 poses around parked vehicles. The nearest foot cleared the padded vehicle bounds by 28.9 cm and the nearest joint by 14.8 cm. Use `python -B Source/Checks/CheckBays.py --4k --clearance` after building the game to repeat the interior survey. Add `--photos` to save the room and portrait captures.

## Underline race checks

**Route survey.** The 6 chapter races and 16 Long Run entries cover all four formats. Long Run alone reaches all 14 districts, uses all 10 community racers and has 6 distinct pink-slip opponents. All 382 gate crossings count both laps of each circuit. Gates are 78 to 203.6 metres apart. The 248 mid-block and finish gates clear the nearest junction edge by at least 14 metres. Checks covered street alignment at one metre intervals, posted distances, finish state, behind-camera pointers and 29,160 projection samples at 16:9, 64:27 and 32:9. Zero survey failures.

**Visuals.** The mint gate shows the way out of the junction. The compass points *towards* the gate, reads the next turn and distance, and adds a separate edge pointer if the gate is behind or out of frame. A chequered flag replaces the arrow at the finish. Hold E or Xbox X for 1.4 seconds to withdraw from an Underline event. Rejoin a bike after a fall within 18 seconds. The stock gate repair and its wrench still run on the original gate code.

**How to repeat.** Run `python -B Source/Checks/CheckRaceway.py --survey` to check geometry alone. Without flags it adds a hidden-profile gameplay check with standard and wide captures. Use `--pace` for closed-road chapter runs, `--board` for the extra 16 events or `--all` for all 22 drives. Each test writes to its own subfolder of build. Captures are staged in the real renderer and include a chase camera and a custom hood-height camera. The gameplay check uses real throttle for launch and places the car at successive checkpoints to exercise repairs, lap wrap, finish and rollback. Continuous pacing uses steering, throttle and brakes at 120 Hz, on the real road mesh and live AI, omitting civilian traffic for comparison. Split times compare the arrivals at a common gate. The race ends when the first car finishes. Actual results vary with traffic, rain, class and equipment.

**Integrated checks.** All 32 session checks and 5 offscreen captures passed on a GeForce RTX 4070 Ti SUPER. A comparison injected the same impact work and front wheel damage in three conditions. The entered car accelerated from rest with a missing bumper before the next gate. A civilian car and a post-race car lost all health. A separate frontal impact event kept Dex seated during the race and ejected him on the street. The checks verified the launch lane reservation, traffic at reset, reopening at green and return to normal traffic. They also exercised launch controls, tuned opponents, repair, the next-target switch, two laps, timeout, a wreck, two registered Vantas, ambient suppression and withdrawal on a bike. Bike checks also verified combat lockout, continued rival progress after a fall, no scoring on foot and a successful remount. After adding a row of parked vehicles to Marquee, Oberon vs Vanta and Vanta vs Vanta both started, preserving all the parked vehicles and rejecting any ambient duplicate. Separate legacy checks confirmed 70/70 non-Span gates plus negative cases, then 18/18 story race repairs and the two-lap victory outro.

## Six chapter drive

The test driver used Torque's loaner Tern for Signal and Wick, then each prior boss prize. Closed-road conditions used wetness 0.65, no civilian traffic, race damage protection, actual AI and stock gate repairs. The car reached all 159 chapter gates. It won the first five and lost Line Champion by an estimated 1.3 m at a 29 m/s target. A separate drive at 30 m/s won that race. The table shows the winning runs. The test runner returns a nonzero result when the AI wins a race. Speeds are the test driver's straight-line throttle targets. Gaps are measured on the game clock at a shared gate. The approach lead is estimated from the remaining course distances just before crossing.

| Chapter | Gates | Metres | Target | Finish | Observed split | Approach lead |
|---|---:|---:|---:|---:|---|---:|
| Signal | 5 | 777 | 19 m/s | 43.58 s | 96 s limit | 52.4 s spare |
| Glass Teeth | 9 | 1,640 | 21 m/s | 88.87 s | Gate 7 +7.66 s | 239.2 m |
| Patch Cable | 15 | 2,372 | 23 m/s | 119.15 s | Gate 14 +6.07 s | 137.9 m |
| Closed Loop | 54 | 8,162 | 25 m/s | 362.19 s | Gate 53 +4.00 s | 78.0 m |
| On Credit | 19 | 3,112 | 27 m/s | 123.34 s | Gate 7 +0.01 s | 148.6 m |
| Line Champion | 57 | 9,355 | 30 m/s | 349.97 s | Gate 56 +0.28 s | 5.3 m |

An earlier pass identified a tight Ring Road junction for Static and an obstruction on Canopy Run. The revised courses follow the chamfered Ring Road corner and Slate, respectively. Matching the existing out-of-sight recovery to the motor camera let Idle stay competitive through the final bend.

## Long Run

The test driver won all 16 additional races on the Street setting in the closed-road test. These 223 crossings used the same sports car setup and a straight-line throttle target of 29 m/s. This drives the vehicles through the race session itself, separate from purchase and staking checks.

| Route | Seconds | Route | Seconds |
|---|---:|---|---:|
| Crane Shift | 70.09 | After Shift | 81.28 |
| Ash Collector | 131.45 | Rope Burn | 57.89 |
| Floodlights | 84.09 | Marquee | 62.61 |
| Over Current | 67.94 | Glass Ceiling | 72.19 |
| Old Copper | 87.90 | White Noise | 74.96 |
| Low Water | 83.59 | Last Toll | 95.95 |
| Canopy Run | 94.72 | Furnace Door | 87.02 |
| Two Phase | 176.40 | Night Ferry | 69.63 |


