# Nightwatch Career on Windows

All gameplay probes use isolated test profiles and hidden OpenGL windows. The driver moves the player between test positions, advances most dialogue with the normal next-line action and closes later field calls programmatically. This is a controlled progression test. Field mechanics are exercised separately. No claim is made of a continuous manual playthrough, physical controller verification or a multi-hour soak.

## Repeat the checks

From the project directory, use the normal MinGW toolchain with Ninja and Python.

```bat
BUILD.cmd
BUILD.cmd check
python -B Source/Checks/CheckCareer.py --built --views
python -B Source/Checks/CheckCareer.py --built --soak
python -B Source/Checks/CheckCareer.py --built --bench
python -B Source/Checks/CheckCareerField.py --built
python -B Source/Checks/CheckNightwatch.py --built
python -B Source/Checks/CheckPatrolStress.py --built
python -B Source/Checks/CheckCity.py --built
python -B Source/Checks/CheckRaceway.py --built
python -B Source/Checks/CheckUnderline.py --built
python -B Source/Checks/CheckAudio.py --built --reference --weapons --anchors
```

The views run passed 124 checks. It raised IFONE, tapped the Careers panel, pinned the entry, opened the door, played Unit 26 through to the first live call, requested medical help with two interactions, walked the annex objectives and exercised the full promotion sequence. All 231 career clips reached the mixer. The driver captured 14 interiors, validated both policy choices and Chief operations, checked the ordinary save byte for byte while on duty, returned to Halcyon and resumed the Chief record.

The 39 field checks cover 84 incident sites, 14 dispatch districts, backup orders, arrests, sirens, gear, officer conduct, remote units, partner and Chief-specific behaviour. The ordinary police suite passed 48 checks and the pursuit stress suite passed 27. Walking and driving tests passed. The audit found zero issues at 427 anchors. All 108 Underline cues played. All eleven reference audio mixes and 44 vehicle reference signatures matched. The ordinary race scenarios passed, including returning to regular crash damage after a race.

The optional CheckRaceway.py --all driving challenge checked 382 gates and 29,160 route samples without a navigation failure. The pace driver won 21 of 22 races on that run. It lost Line Champion by 1.3 m. An isolated repeat at 29 m/s finished 1.7 m behind in both 1.1.2 and Career, in exactly 356.34 s. At 30 m/s the Career run won by 5.2 m. The event lists a 31 m/s target. The test and gameplay pace were left unchanged.

## Measurements

Offscreen 1920 × 1080 on the local GeForce RTX 4070 Ti SUPER, OpenGL 4.1. The optimized driver sampled 240 frames per setting after 42 warm-up frames. CPU is summed process time across threads per frame. GPU is the renderer timer. Working set and private bytes are process measurements in MiB. The two locations and workloads differ. Treat these short development captures as estimates. Frame rates will vary with location and hardware.

| Scenario | Setting | FPS | p95 frame ms | CPU ms | GPU ms | Working | Private |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Chief with escort | Native | 114.5 | 10.95 | 24.80 | 8.47 | 1605 | 4239 |
| Chief with escort | Adaptive | 111.1 | 11.38 | 26.24 | 8.37 | 1645 | 4348 |
| Chief with escort | Performance | 164.5 | 6.88 | 18.68 | 5.90 | 1545 | 4116 |
| Five stars | Native | 233.3 | 5.64 | 10.42 | 4.02 | 1559 | 4170 |
| Five stars | Adaptive | 218.2 | 5.57 | 14.06 | 4.19 | 1590 | 4262 |
| Five stars | Performance | 183.6 | 6.28 | 14.58 | 4.94 | 1614 | 4182 |

The separate streaming run passed 89 checks. It rebuilt all 14 precincts for 14 cycles, for 196 interior visits. Private memory measured 3553 MiB on cycle four and 3525 MiB on cycle fourteen. Working set moved from 1590 to 1564 MiB. This checks repeated unloading and re-entry over a limited run.
