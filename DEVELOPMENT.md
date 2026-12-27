# Last Call · Modular source

**Noir build** · [Graphics report](GRAPHICS.md) · [Interactive comparison](Night%20Comparison.html)

Run `gridlock.exe` to play. The finished executable includes the engine, both cities and both audio banks. The development folder is a separate copy of **After Hours Audio**. The game still uses the normal Last Call save slots in `%APPDATA%\GRIDLOCK 02 Last Call`. Close one edition before playing the same campaign in another.

## Build on Windows

Use 64-bit MinGW-w64 with POSIX threads, Ninja and Python 3 on PATH. This copy was built with GCC 16.2.0, Ninja 1.13.2 and Python 3.12. All build inputs are in this folder.

| Command from the project directory | Result |
| --- | --- |
| `.\BUILD.cmd` | Compiles up to three files at a time and publishes `gridlock.exe`. Close the game first. |
| `ninja -n` | Shows what the next build would change. |
| `ninja -d explain -n` | Lists why each step would run. |
| `.\BUILD.cmd check` | Builds and runs the offline vehicle, audio, metro and race tests. |
| `python Source\Checks\CheckAudio.py --reference --weapons --anchors` | Checks the original geometry and reviewed audio fingerprints, runs the weapon tests, initializes the real game in a hidden window and checks the map and save conversion. Requires OpenGL 4.1. |

The weapon samples are compiled into the executable. The intermediate executable in `build` lacks the district and dialogue banks. The packer appends `District.bin` followed by `Dialogue.bin` and checks a temporary copy with the game's own loader before replacing the playable file. Keep the two BIN files with the source. Editing only a bank reruns packaging.

Ninja stores objects and compiler dependency files in `build`. Keep this folder for incremental builds. For a clean build with another compiler, use a fresh extraction of the source ZIP or move the build folder aside with the game closed. On a low-memory machine use `ninja -j 1`. The C++ files are the editable sources. No conversion script or original game folder is needed.

## Where to work

Paths below are relative to `Source`. The root `gridlock.cpp` only handles startup, validation and switching between cities.

| Area | Start here |
| --- | --- |
| Windows, gamepad and process interfaces | `engine/Windows.cpp`, `engine/Platform.hpp`, `engine/Editions.hpp` |
| Physics | `physics/Physics.cpp` owns the single Jolt implementation and each city's adapter. |
| Car geometry | `vehicles/Assembly.cpp`, `vehicles/Builder.hpp`, `vehicles/Taxi.cpp`, `vehicles/Sports.cpp`, `vehicles/Wheels.cpp` and the other model families |
| Checkpoint repairs and race scoring | `missions/Race.cpp`. The game supplies access to cars, sounds and HUD feedback through `missions/RaceWorld.inc`. |
| Weapon handling and audio | [Weapon notes](WEAPON_FEEL.md), `weapons/Response.cpp`, `weapons/Reports.cpp`, `weapons/Street.inc`, `tools/weapon_samples.py` |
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

The weapon update adds four reviewed hashes in `Source/Checks/WeaponReference.json`. These override the matching entries during comparisons. The historical hashes stay in `Reference.json`. See [the weapon report](WEAPON_FEEL.md) for the differences and current results.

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
