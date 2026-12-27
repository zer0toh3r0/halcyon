# Last Call · After Hours Audio

These are the listening notes and measurements for the source release. See [the modular build guide](DEVELOPMENT.md) for the repeatable comparison against that build.

## What to listen for

Open [Sound Check](Sound%20Check.html) and select any chapter. The 77-second stereo reel uses the game mixer at 44.1 kHz. Only the edit boundaries have fades. The chase and fight are louder than the train. Start at a comfortable volume.

Open **More listening tests** below the five scenes for the other six captures. They include vehicle radio changes, switching the master volume off and on, skating and the destruction stress test. The additional MP3 has 80 ms fades at the joins.

| Time | Scene | Listening check |
| --- | --- | --- |
| 0:00 | Rustline | The closing doors and the express notice should stay intelligible over the moving train. |
| 0:18 | Rain | Wet shoe contact should change with each stride, without the rising whistle. Two pedestrians cross the stereo field. |
| 0:31 | Taxi stand | Nearby conversations and a hail should separate from passing traffic. |
| 0:44 | Pursuit | Listen for Dex saying “Traffic” between Aurelia’s two lines. The engine should drop and recover smoothly. |
| 0:57 | Underground | Listen to the impacts and debris. Marcy’s directions should stay clear through the arriving train. |

## How the checks ran

The test executable used the same Halcyon C++ mixer and embedded audio as the release, with a different entry point and compiler optimization. It rendered scripted game events offline in 10 ms blocks. The tests used isolated profiles. They do not measure performance on a live audio device or cover a full campaign playthrough.

- The wet pavement pass used the game stride calculation, 39 player steps and 14 nearby steps. The taxi stand mixed six vehicles, a horn, a hail and conversation.
- The chase used three existing story cues, a sports car, two police cars, sirens, a helicopter, skidding, a crash and glass.
- The train sequence replayed both notices from the supplied recording. The 70-event combat pass included gunfire, debris, an explosion, dispatch and train brakes.
- The radio pass covered Chatter, Crate, Mirrorball, Gutter Radio, La Candela and Blue Hour. It tested calls and station breaks, with a 25 ms fade at each recording cut.
- The crowd test added 130 simultaneous casing and debris requests during speech, with footsteps, collisions, rain and slow motion. Marcy stayed active for 5.75 seconds of a 5.76-second clip, within one mixer block. Effect counts refer to requests. The game has a finite number of playback channels.
- The scheduler test reserved the closing notice for departure, verified the other 15 notices across two rotations, checked captions and exercised the dispatch queue. All 548 generated effects contained finite samples.
- The listening pass led to softer train brakes, more room for dialogue over engines and less echo on talk radio. The tests were repeated with the revised mix. Retuning now uses a short burst of filtered radio noise. The final pass switched the live station selection inside the offline mixer, checked that each station produced audio, muted output and brought it back.

## Build and compatibility

The game loads the 121 new clips and the unchanged 241-clip story bank from its executable. Source/District.tsv lists the new material. Both Archive source sections match the prior After Hours edition byte for byte. The original source and executable were checked against their pre-build hashes. The release executable was tested in the background with an isolated profile. See [earlier gameplay tests](After%20Hours%20QA.md) for the previous edition’s tests.


## Race checkpoints

The same gate that advances the race now repairs the player's current vehicle in place. The normal checkpoint sound still plays once. The wrench and 100% badge beside the speedometer appear briefly after damage is repaired. The car keeps its speed, steering input, fuel, paint, identity and wanted level. Damage still applies immediately after a crossing. Exploded vehicles stay wrecked.

| Scripted route | Repairs |
| --- | ---: |
| Grudge on the Span, two laps | 18 |
| Crosstown | 13 |
| Motorcycle run | 14 |
| Timed pit lap | 18 |
| Highway Robbery | 4 |
| The Marquee Loop | 7 |
| Cinder Run | 6 |
| Messengers’ Ball | 8 |
| **Total** | **88** |

The test placed a damaged vehicle at each next gate using the game’s route coordinates. It checked the body panels, glass, wheel flags, axle alignment, engine health, smoke and fire state, and the repair indicator. It checked that the car retained speed, and that heat, cash and player health were unchanged. The two-lap test entered mission two with its Vandal, ran the countdown and triggered the winning outro. Rival damage stayed in place. The test did not simulate a human driving the corners.

Separate checks covered the countdown, missing a gate, taking gates out of order, remaining inside a cleared gate, leaving the vehicle, a wreck, a glass-only repair and a manually held horn. The phone minigame and both Archive sections are unchanged. Timed deliveries keep their original cargo and damage rules.

## Mixer measurements

These readings are from the uncompressed stereo test passes. True peak includes estimated peaks between digital samples. A value closer to 0 dBTP leaves less room. Integrated loudness in LUFS describes average programme level over each pass. The effects stress tests use higher event rates than normal play.

| Pass | Seconds | True peak (dBTP) | Loudness (LUFS) | Clipped samples |
| --- | ---: | ---: | ---: | ---: |
| Wet walk and sprint | 15.00 | -10.1 | -26.6 | 0 |
| Taxi stand | 15.00 | -9.3 | -22.5 | 0 |
| Pursuit with story dialogue | 15.00 | -1.7 | -17.6 | 0 |
| Metro notices | 20.00 | -12.4 | -25.0 | 0 |
| Subway combat and dispatch | 20.00 | -1.3 | -18.5 | 0 |
| Six radio stations | 68.62 | -1.1 | -16.3 | 0 |
| Crowded slow motion | 12.00 | -7.1 | -19.2 | 0 |
| Footsteps on six surfaces | 18.00 | -11.8 | -30.2 | 0 |
| Layered destruction and automatic fire | 18.00 | -1.1 | -14.5 | 0 |
| Radio changes, engine, story and mute | 18.00 | -1.4 | -15.6 | 0 |
| Skateboard, rails, water and tape | 18.00 | -4.1 | -16.0 | 0 |

The 11 passes totalled 237.62 seconds. The highest true peak was -1.1 dBTP. FFmpeg measured the 44.1 kHz floating-point output with its EBU R128 filter.

The surface pass played ten steps each on paving, soft ground, wood, metal, tile and wet pavement. The destruction pass played 12 effects in isolation over street ambience, then stacked them twice with automatic fire. The tuning pass switched stations every two seconds, checked that the in-game master volume reached silence, then verified signal recovery. The final pass mixed skateboard wheels and rail contact with the tape and waterfront ambience.

### Changes after the first listening pass

With identical scripted events, the overall level during Dex’s reply dropped 2.2 dB and the train arrival under Marcy dropped 3.3 dB. The opening eight seconds of the fight held steady within 0.1 dB. These are short-window RMS differences between two mixes of this edition. The story recordings themselves were unchanged.

## Repeating the checks

Run `BUILD.cmd check` from a developer prompt with Ninja, MinGW-w64 and Python 3. Each run writes all 11 stereo captures in a new folder under build. It checks vehicle meshes, checkpoint repairs, finite samples, clipping and playback. The reported sample peaks differ from the oversampled true peaks in the table. These developer files are optional for play.
