# Last Call · Nightwatch 1.1

**Nightwatch · based on The Underline 1.1 and Livewire 1.2.1 · Halcyon**

Run `gridlock.exe` to play. The finished executable includes the engine, both cities and four voice banks. This edition adds free-roam HCPD dispatch. On Windows the first regular launch copies the published Last Call profiles into `%APPDATA%\GRIDLOCK 02 Livewire`. Saves for both cities stay in that new folder. Read [Livewire](LIVEWIRE.md) for the new modules and regression tests.

## Nightwatch 1.1

* `python -B Source/Checks/CheckPatrol.py --wav` runs the real receiver against all 69 cues and writes isolated 44.1 kHz samples into build.
* `python -B Source/Checks/CheckPatrolStress.py --built` runs the event, cooldown and live mixer exercises. Run after building the release and checks. The output folder contains mono 44.1 kHz float32 mixes for each tier.
* The escalation model is in `Police::raise`. Free roam uses weighted incident points converted to the existing fractional heat field. The first positive report starts a pursuit. The nominal points at the edges of the first four bands are 3, 10, 26 and 65. The HUD keeps its original rounding tolerance. The 2.6 second window takes the strongest result and never stacks simultaneous reports.

## Nightwatch

* Run `BUILD.cmd` and `BUILD.cmd check`, then `python -B Source/Checks/CheckAudio.py --built --reference --weapons --anchors`. The current anchor count is 427. The executable packs HCPD before the three pre-existing banks. The release includes the complete radio bank and script.
* Run `python -B Source/Checks/CheckNightwatch.py` for controlled pursuit and combat checks. Use `CheckMachines.py` for static meshes and rig motion, `CheckPrecincts.py --views` for site and guard coverage, and `CheckNightBench.py` for 1080p rendering and mixer checks. Expect substantial temporary disk usage for offscreen captures in build.
* See [the field guide](HCPD.html) and [the asset manifest](Source/hcpd/ASSETS.md). The field guide and trailer stay outside the distribution. Notes below refer to earlier feature releases.

## Underline 1.1

* The fast travel tab in `Source/ui/Travel.inc` reads the garage and meet registry. It checks access at the time of travel.
* The studio collection uses existing fields on each vehicle record. New paint and decal options extend the range of the two indices. Older builds may clamp them on save.
* Run `python -B Source/Checks/CheckUnderline.py` to exercise paint billing, serialization, rematches, campaign progress and wagers. Run `python -B Source/Checks/CheckRaceway.py` to survey the roads and test real traffic on the starting grid. Add `--all` for the continuous 22-event closed-road run.
* Run `python -B Source/Checks/CheckBays.py --clearance --4k` for venue access, clearance checks and high-resolution captures.


See [racing assets](Source/underline/ASSETS.md), [controls](README.txt) and [the offline gallery](Underline.html). The gallery and its captures stay alongside the working folder, outside the distribution. The release includes the complete source and executable.

From the game root, use `python -B Source/Checks/CheckUnderline.py` for transactions, save compatibility and the story ladder. `CheckRaceway.py` checks the courses, the starting grid and guidance, with `--pace` for the six continuous drives. `CheckTuning.py` checks all 44 models. `CheckDispatch.py` exercises each inbox, dismissal across saves and all 21 job briefing starts. `CheckBays.py` and `CheckPitPerf.py` use the real renderer with a private profile. The testers leave logs and raw captures under build.

## Drone models

`world/DroneModels.cpp` builds the model pieces in metres with +X forward. `world/SkyLanes.inc` caches meshes, sets the camera and motor transforms and drives lights from the snapshot clock. Inside 21 metres the models use the closest detail tier. At 21 and 53 metres they step down to lighter geometry. Changing a surface in the model implementation only requires recompiling that object and relinking the game.

## Build on Windows

Use 64-bit MinGW-w64 with POSIX threads, Ninja and Python 3 on PATH. This copy was built with GCC 16.2.0, Ninja 1.13.2 and Python 3.12. All build inputs are in this folder.

| Command from the project directory | Result |
| --- | --- |
| `.\BUILD.cmd` | Compiles up to three files at a time and publishes `gridlock.exe`. Close the game first. |
| `ninja -n` | Shows what the next build would change. |
| `ninja -d explain -n` | Lists why each step would run. |
| `.\BUILD.cmd check` | Builds and runs the offline vehicle, audio, metro and race tests. |
| `python Source\Checks\CheckAudio.py --reference --weapons --anchors` | Checks the original geometry and reviewed audio fingerprints, runs the weapon tests, initializes the real game in a hidden window and checks the map and save conversion. Requires OpenGL 4.1. |

The weapon samples are compiled into the executable. The intermediate executable in `build` lacks the district and dialogue banks. The packer appends `Underline.bin`, `District.bin` and `Dialogue.bin` in that order and checks a temporary copy with the game's own loader before replacing the playable file. Keep the three BIN files with the source. Editing only a bank reruns packaging.

Ninja stores objects and compiler dependency files in `build`. Keep this folder for incremental builds. For a clean build with another compiler, use a fresh extraction of the source ZIP or move the build folder aside with the game closed. On a low-memory machine use `ninja -j 1`. The C++ files are the editable sources. No conversion script or original game folder is needed.

## Where to work

Paths below are relative to `Source`. The root `gridlock.cpp` only handles startup, validation and switching between cities.

| Area | Start here |
| --- | --- |
| Windows, gamepad and process interfaces | `engine/Windows.cpp`, `engine/Platform.hpp`, `engine/Editions.hpp` |
| Physics | `physics/Physics.cpp` owns the single Jolt implementation and each city's adapter. |
| Car geometry | `vehicles/Assembly.cpp`, `vehicles/Builder.hpp`, `vehicles/Taxi.cpp`, `vehicles/Sports.cpp`, `vehicles/Wheels.cpp` and the other model families |
| Checkpoint repairs and race scoring | `missions/Race.cpp`. The game supplies access to cars, sounds and HUD feedback through `missions/RaceWorld.inc`. |
| Weapon handling and audio | `weapons/Response.cpp`, `weapons/Reports.cpp`, `weapons/Street.inc`, `tools/weapon_samples.py` |
| Mixer and sounds | `audio/Mixer.cpp`, `audio/Effects.cpp`, `audio/Voices.cpp`, `audio/Radio.cpp`, `audio/Tape.cpp`, `audio/PhoneSynth.cpp` |
| Story and campaign | `story/Opening.inc`, `story/Episodes.inc`, `story/LastCall.inc`, `halcyon/Saves.inc` |
| Metro and venues | `metro/Sound.inc`, `metro/Train.inc`, `venues/RoomArt.inc`, `venues/ClubPlay.inc` |
| City and simulation | `world/World.inc`, `simulation/Traffic.inc`, `simulation/Police.inc`, `simulation/Player.inc` |
| Graphics, characters and UI | `render/Renderer.inc`, `actors/Outfit.inc`, `ui/Hud.inc`, `phone/Shell.inc` |
| Edition entry points | `halcyon/Halcyon.cpp`, `halcyon/Edition.inc`, `archive/Archive.cpp` |
| Verification | `Checks/CheckAudio.py`, `Checks/verify.inc`, `Checks/Vehicles.inc`, `Checks/Reference.json` |

## What rebuilds

The game uses **25 separately compiled C++ files**. Ninja reads the dependencies emitted by each compiler invocation. Changing a model family, the mixer, or the race algorithm normally recompiles just its own object, then relinks and repacks. A change to a shared header can affect several objects.

Closely coupled gameplay code still uses ordered `.inc` files. For example, a change to the story, venue or world code recompiles the Halcyon group. The Archive has its own group. Compile the owning `.cpp` file through Ninja. Some include files are class members or namespace fragments. Moving them out individually requires defining how they access the shared game state.

## Reading the checks

The test runner uses a fresh profile in `build\mix-*` and keeps the 44.1 kHz stereo float captures there. Its test entry point uses the same optimized mixer, vehicle and race objects as the game. The anchors option runs the release executable before it shows the window or starts playback.

The optional reference check uses fingerprints from the original single-file source and the prior build's 11 audio captures. It compares mesh positions, normals, texture coordinates, colors, material bytes and indices across the 16 car and truck types. The audio check compares the uncompressed sample bytes. Deliberate art changes, audio edits or another toolchain may change those results. Keep the old reference until you have reviewed the differences.

The weapon update adds four reviewed hashes in `Source/Checks/WeaponReference.json`. These override the matching entries during comparisons. The historical hashes stay in `Reference.json`.

## Migration record before the weapon update

The original 328,574-line source and the original executable stayed in the After Hours Audio folder. The story bible, credits and historical notes refer to the layout of that version. The Jolt license travels with the implementation in `Source/physics/Jolt.inc`.

| Check on the modular build | Observed result |
| --- | --- |
| Game loader | 241 story lines and 121 district clips |
| Save conversion | Halcyon to Archive and back with story, money and inventory checks |
| Hidden OpenGL startup | 381 map anchors, zero issues |
| Geometry | 16 vehicle builds matched the original checksums, covering 1,857,735 vertices |
| Sound | 548 effects checked for finite samples. All 11 scripted mixes matched the prior captures byte for byte. |
| Race gates | 18 repairs and the winning outro on the Span, 70 more scored gates on the other routes |
| Timed incremental build | One change in `Race.cpp` recompiled one object. Linking and packaging included, the run took 3.49 seconds. The following build had no work. |

These are automated checks with isolated saves. They do not cover a full campaign playthrough or live controller input.

## City Identity verification

The migration table above records the historic baseline. The current count is 399, composed of those same 381 locations, 14 travel arrivals and four new walk-up points. Two additional vehicle signatures follow the preserved 16 mesh hashes.

Run these from the project directory in a Windows shell.

~~~text
BUILD.cmd check
python Source/Checks/CheckAudio.py --reference --weapons --anchors
python Source/Checks/CheckCity.py
~~~

CheckCity compiles the offline CityWalking and CityDrives programs using the object list in build.ninja. Each has a separate working directory under build with temporary APPDATA. The optional --views switch also runs NightViews with CityViews.txt. Output is bottom-up RGBA8 at 1920 by 1080. The viewer carries JPEGs embedded in the HTML. Game saves are separate. A GPU with OpenGL is needed for the real world, vehicle and image tests.
