# Halcyon  /  Last Call
## Weapon feel and sound

Launch **gridlock.exe**. All runtime assets are inside the executable. The modular project and the older editions share Last Call save slots. Close the other edition before opening the same campaign. This update adds no controls or save fields.

On foot, switch to first person with **Y**. Try a stationary pistol tap, an uninterrupted SMG burst and the same burst while aiming. The first shot uses the ready cone. Follow-up rounds use the climbing sight line. The pump action cycles after the muzzle blast. Hold the rail gun until it releases for maximum accuracy.

### Where the changes live

- `Source/weapons/Response.cpp` and `Response.hpp` share the spring, stance and cone model between the street and HEADHUNT. Position, velocity, pitch, yaw, roll, hand travel and residual climb are transient. The simulation computes the current shot before adding its new impulse. Mouse input remains independent.
- `simulation/Player.inc` and `weapons/Street.inc` integrate shot direction, grouped pellet traces, impact reactions, trigger timing, brass and muzzle effects. The normal hit, physics, blood and damage systems still resolve impacts. Cases use a pool of 24 and a single bounce on a local floor estimate. They do not simulate detailed collision with passing cars or stairs.
- `simulation/Camera.inc` and `metro/Weapons.inc` drive the first-person view, weapon motion and the lighter third-person response. Metro retains its own ammo, reloads, multipliers and damage values. Grip upgrades still work. The original heads-up display, bindings and story Lens remain in place.
- `weapons/Reports.cpp` assembles the effects for `audio/Effects.cpp`. The mixer preserves player transients and gives distant reports a duller, wetter sound. NPC aim and firing schedules were left alone.

### Tuning

Street damage is the base value before existing victim multipliers. Intervals are minimum gaps in seconds. Cone values are standing hip / aimed in milliradians at rest, before movement and burst growth. Pitch is the measured peak of one full-strength standing shot at 120 Hz, then crouched and aimed. The time column gives the spring time constant in milliseconds. Most of the kick returns over several time constants. A slower residual holds between shots.

| Street slot | Damage and timing | Cone | Peak degrees | Time | Distance response |
| --- | --- | --- | --- | --- | --- |
| 1 Fists | 0.15 punch, 0.30 kick, existing combo timing | Contact | Impact | 29 | Melee reach |
| 2 Bat | 0.50, existing swing timing | Contact | Impact | 34 | Melee reach |
| 3 Pistol | 0.35 every 0.20 s | 5.5 / 1.5 | 2.61 / 1.32 | 43 | Full to 23 m, 72% at 65 m |
| 4 SMG | 0.22 every 0.085 s | 14 / 5 | 1.31 / 0.66 | 67 | Full to 12 m, 53% at 44 m |
| 5 Launcher | Existing explosion, 0.75 s cooldown and 1.75 s seating cycle | 5.5 / 1.2 | 5.53 / 2.79 | 91 | Existing blast radius |
| 6 Chainsaw | Unchanged damage, fuel and rev | Unchanged | Unchanged | Unchanged | Unchanged |
| 7 Shotgun | 9 × 0.14 every 0.78 s | 64 / 39 | 6.43 / 3.25 | 83 | Full to 5 m, 22% at 24 m |
| 8 Rail | 2.10 × charge, 0.55 s gap | 3 / 0.55 full | 6.02 / 3.04 | 59 | Existing pierce, charge scales damage |

Pistol and SMG falloff applies to people. The existing street pistol, SMG and shotgun multipliers are 3× for ambient pedestrians and 2× for combat actors. All pellets trace against a common pose before reactions. Nonlethal hits use smaller impulses. A full rail charge takes 0.72 s. Releasing above 35% fires early with additional spread. Melee contact adds a 45 ms pause scaled by impact strength.

**HEADHUNT** uses the same response profiles with its existing gun specifications. Base damage / gap in seconds is 62 / 0.46 for bat, 27 / 0.125 for pistol, 17 / 0.066 for SMG, 9 × 14 / 0.78 for shotgun, 300 / 0.55 for launcher and 210 / 0.55 for rail before charge, reloads, perks and target modifiers. Pistol falloff runs from 16 to 48 m down to 55%, SMG from 10 to 34 m down to 40%, and shotgun from 5 to 24 m down to 22%. The original saw remains separate.

### Audio and credits

The 11 [original generated masters](Source/weapons/CREDITS.md) are sound design assets generated with OpenAI Sound. Their [manifest](Source/weapons/samples/manifest.json) records provenance, terms, edits, intended use and hashes. No field-recording claim, third-party gun library, external audio dependency or network fetch is involved.

Each gun report has four prepared variations. The crack, action and weight layers use 48 kHz mono PCM16 excerpts. Filtered noise, short mechanical clicks, low-frequency pressure and delayed reflections sit under them. The rail charge uses a rising low-frequency oscillator with noise. There are no added high-frequency modal bells for debris or cases. Automatic reports have a shorter tail. The mixer applies stereo width, position, room sends and dialogue priority. It limits simultaneous gun reports to seven close and thirteen remote in the existing 96-voice pool.

### Build, pack and check

From the project directory on Windows with the existing MinGW-w64 C++17 toolchain, Ninja and Python 3 installed, run the following in PowerShell.

```powershell
.\BUILD.cmd
.\BUILD.cmd check
python Source/Checks/CheckAudio.py --reference --weapons --anchors
ninja -n gridlock.exe build/checks.exe
```

The project compiles 25 production C++ units. The generated sample header lives under `build`. Ninja runs the following two packaging steps at the appropriate points in the build. The first runs before compilation of the reports. The second runs after linking.

```powershell
python Source/tools/weapon_samples.py Source/weapons/samples/manifest.json build/Cores.inc
python Source/tools/pack.py build/game.exe Source/District.bin Source/Dialogue.bin gridlock.exe
```

Keep both banks, the checked-in WAV masters and manifest for development. Distribute `gridlock.exe` by itself to play. To reproduce a project ZIP, run this from a clean project directory with no build running and an unused destination filename.

```powershell
$items = Get-ChildItem -Force | Where-Object Name -ne 'build'
Compress-Archive -LiteralPath $items.FullName -DestinationPath '..\Weapon-Feel-Export.zip'
```

### Verification on this machine

- **Build and distribution passed.** The offline checks ran with isolated profiles and a hidden OpenGL context. A clean folder containing only a copy of the final 122,703,200-byte EXE passed the embedded bank loader, profile round trip and world startup. No loose samples were available there. The game has no new runtime dependency. A repeat Ninja dry run found no work.
- **Street and metro combat passed.** The fixture exercised all eight slots, real ammo pickups where available, empty triggers, Q lock, free aim, first and third person, pump action, rail charging, launcher seating, rocket contact near a vehicle, melee and case ejection. The spring tests checked stationary, braced, jumping, accumulated spread, upgraded grip and recovery at 60, 120 and 240 Hz. Both 36-frame view tests at 960 × 540 fired seven rounds and ejected seven cases. Y and story Lens checks passed.
- **Gameplay coverage was scripted.** The first story objective and map marker, chase transition, guard combat, collection, delivery and completion ran against mission code. The fixture substituted placement and courier condition for driving and advanced the outro. HEADHUNT exercised all seven arms and reached the clear phase of wave 1 on normal settings. These are targeted checks. A full campaign, extended survival runs and physical gamepad play remain untested.
- **Chainsaw preserved.** The old and new waveforms produced identical hashes for pull, running saw, startup, bite and stone. Street pull, rev, fuel use and absence of spring carry passed. Metro startup, running state and fuel use passed. Saw damage, pickup, animation and HUD rules remain unchanged.
- **Audio passed.** All 551 effect waves were finite. All 241 current story cues resolved and the loader counted 121 district clips. The 19.5 s stress render mixed rapid player fire, ten simulated remote shooters, heavy reports, blasts and speech. Maximum sample magnitude was 0.86914, RMS 0.15711 and estimated true peak −0.2 dBTP. The maximum voice count was 23 of 96 one-shots, including 20 reports. The ducking gain reached 0.472, dialogue priority reached 0.625 and the last regression averaged 0.056 ms of mixing per 10 ms block. The test did not clip. The loudest intersample peak leaves little headroom.
- **Rendering under fire.** A separate hidden 1280 × 720 test used five armed opponents, real simulation, stereo mixing and synchronized OpenGL draws. Three NPCs fired in the first-person run and five in the third-person run. Over 80 frames per view, first person averaged 23.72 ms with a 78.49 ms maximum. Third person averaged 28.30 ms with a 32.77 ms maximum. The mixed sample peak was 0.86319. The test used an RTX 4070 Ti SUPER, an unoptimized harness and optimized linked modules. These timings include GPU synchronization and do not predict release FPS.
- **Regression references.** All 16 vehicle fingerprints matched. Seven of the eleven stereo fixtures remained byte-identical. The first changed samples in subwayFight and collapse coincide with the new pistol and automatic events. The continuous collapse → tuning → board run carries mixer state across boundaries. For tuning, the maximum absolute difference from the previous capture was 0.00446. For board it was below 0.00000009. The four reviewed references live in `WeaponReference.json`. The original `Reference.json` is intact. All eleven comparisons passed on rerun.
- **Preservation.** The story, opening, SMS, menus, voice and district banks, Archive sources, races, cars, save schema and control bindings are unchanged. All 381 Halcyon anchors and 88 race gate repairs passed. Two pre-existing profiles parsed and converted on temporary copies. The Last Call / Archive profile round trip passed. The separate Archive map audit still flags one of 310 anchors, the chain saw pickup at (−1588, 41, −318). Both the prior executable and this build report the same warning. The old city was left intact.

### Gameplay video

The separate 24-second showcase uses staged encounters with armed adult gang opponents. The opening guard uses a shorter adult preset made with existing appearance controls for the capture. A temporary tool directed movement and aim, hid the HUD and captured the game's own rendered frames and stereo mix. The edit adds labels, fades and a closing title. No replacement gun sounds, music or changes to the playable cast were used.

## Files relative to the project root

Compared with the original modular ZIP. No files were removed. Build products under `build/` are excluded. The trailer and recording tools are separate from the game.

### Added

- `Source/Checks/WeaponMix.inc`
- `Source/Checks/WeaponReference.json`
- `Source/Checks/WeaponRun.inc`
- `Source/tools/weapon_samples.py`
- `Source/weapons/CREDITS.md`
- `Source/weapons/Reports.cpp`
- `Source/weapons/Response.cpp`
- `Source/weapons/Response.hpp`
- `Source/weapons/Street.inc`
- `Source/weapons/samples/blast.wav`
- `Source/weapons/samples/manifest.json`
- `Source/weapons/samples/rackA.wav`
- `Source/weapons/samples/rackB.wav`
- `Source/weapons/samples/reportA.wav`
- `Source/weapons/samples/reportB.wav`
- `Source/weapons/samples/reportC.wav`
- `Source/weapons/samples/slideA.wav`
- `Source/weapons/samples/slideB.wav`
- `Source/weapons/samples/snap.wav`
- `Source/weapons/samples/weightA.wav`
- `Source/weapons/samples/weightB.wav`
- `WEAPON_FEEL.md`

### Modified

- `DEVELOPMENT.md`
- `README.txt`
- `Source/Checks/CheckAudio.py`
- `Source/Checks/verify.inc`
- `Source/audio/Effects.cpp`
- `Source/audio/Mixer.cpp`
- `Source/audio/Mixer.hpp`
- `Source/halcyon/Edition.inc`
- `Source/halcyon/Game.inc`
- `Source/metro/Shift.inc`
- `Source/metro/Transit.inc`
- `Source/metro/Weapons.inc`
- `Source/simulation/Camera.inc`
- `Source/simulation/Player.inc`
- `build.ninja`
- `gridlock.exe`
