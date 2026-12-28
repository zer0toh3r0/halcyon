# The Underline · built on Livewire 1.2.1

Open [the racing guide](Underline.html) in this folder. [Player controls](README.txt) and [the racing source inventory](Source/underline/ASSETS.md) ship in the ZIP. Livewire features below carry over.

**Windows x64 · Halcyon 2087 · Last Call**

Start `gridlock.exe` to play. See [README.txt](README.txt) for the controls.


## Take a walk

Try a block on foot in Lowmarket or Lantern Row. Busy pavement, the weather and available space influence who actually stops. People return to the crowd between performances. Watch the lower flight lanes above traffic for refrigeration pods and inspection drones. The inspection lamps turn toward fires and emergency vehicles.

The Light Walk is a series of pavement projectors. Look for rippling carp, folding petals, sweeping manta rays, jellyfish, luminous moths, orreries and turbines. Walk up to a piece to make it open, then face it from within 14 metres and press **I** or **View + LB**. Trace records the district once and awards $20. The final district pays $120. City Wire's third row shows your progress and pins a nearby piece. An uncollected district takes priority if several are nearby. Live emergency reports have priority over art when scanning.

## Street aircraft

Look for amber lift rings and a strapped refrigerated pod on cargo flights in Rustline, Blackwater and the Rookery. The twin-fan inspectors have a split tail and a camera on a moving mount. Watch the lens tilt toward a fire or a responding crew. The illuminated rings show which part of the city the inspector works in. Look for pink in Lantern Row and green in Greenhollow or the Current. The streets, routes, flight timings and save format are unchanged.

## Dex on the street

Select fists and wait a few seconds. Dex settles onto one leg, breathes and glances down the street. Both blades stay tucked inside his cuffs while he stands, walks and runs. Attack to draw and strike in one motion. Hold right mouse or **LT** to keep both blades out. Release aim and stop attacking to fold them.


Underweave follows the shape of the coat across the sternum. Its curved panels overlap along the ribs when Dex turns. The clinic and the street use the same models. Look for Split Second at the right temple, Underweave over the sternum, Cold Loop between the shoulders and Springheel on both lower legs. With Cold Loop installed, the board straps to the left of the fans. Switching a module off or overloading the link dims its lights. The metal stays in place.

## First trip

The opening hands off to Furnace Rites in Rustline, about 72 metres from Cold Forge. At street level Dex has Trace already fitted. On foot press **N** or **View + A** to open Livewire. City Wire shows the nearest clinic, nearest open stall, the local Light Walk, active emergency crews and the last six reports. Set a map pin from any row. Story objectives retain route priority.

In free roam open the map, press **T** or **Y** on a pad and choose **Services**. All five PATCH clinics are in this list. The one beside the Lowmarket safehouse is **Blue Vein**. Walk up to its counter, press **E** or **X**, choose a module and confirm its price. Select a linked module again to toggle it for free. Upgrades and progress save with your character. As in Motor Pool, leaving in the middle of an active story mission restores your pre-mission save.

## Inside PATCH

Confirm a paid upgrade to see Dex in the chair with the local technician. The fitting takes about five seconds. **Enter** or **Xbox A** skips it. The game charges once on confirmation. Story time and street action stay paused until you leave the counter. To see the fitting again, select that upgrade at any clinic and press **Space** or **Xbox Y**. Replays are free and keep your current settings. Trace comes preinstalled and has no fitting scene.

PATCH keeps the patient and tool in focus, with a gentler glow and no lens smears. On a hardware GPU, detail in the treatment room stays at the output resolution through 1080p in Performance or 1440p in Adaptive at 16:9. Native uses the full output size. The street keeps its own settings.

The first cut crosses from the left. Tap attack again before the first swing finishes for a right cut, then again for a rising finisher. Listen for a different contact sound on hard surfaces and soft targets. An overload retracts the blades. Once the link cools, attack or hold aim to draw again.

## Sound and motion

Each fitting has its own stereo sequence. The driver locks at 2.04 seconds. Listen for the iris winding up, the forearm rail locking, the heel pistons compressing, three chest plates seating in sequence and Cold Loop spinning up. A skip fades out the treatment room. Field sounds follow the normal combat and interface mixer.

The edited mechanical and power recordings in `Source/audio/patch` were made with Sound. The optional `design.py` project uses NumPy to layer and filter them, with broadband noise grains for small clicks. The game build needs only the supplied PCM and its cue table. The executable contains all of the audio.

## Hardware

| Module | Price | Use |
| --- | ---: | --- |
| Trace | Included | **I** or **View + LB** on foot. Highlights nearby vehicles, crew affiliations, police, casualties, clinics and calls for 8 seconds. 14-second cycle. |
| Split Second | $180 | **U** or **View + RB** on foot. Five seconds at 38% world speed, with full-speed look and faster relative movement and firing. Press again to cancel. 17-second cycle. |
| Razors | $240 | Select fists with **1** or cycle weapons. Use attack to chain blade strikes in either camera view. Kicks stay blunt. |
| Springheel | $160 | Faster sprint, longer stamina reserve and stronger jumps. |
| Underweave | $310 | Reduces ordinary incoming damage before armor by 24%. Catastrophic impacts bypass it. |
| Cold Loop | $220 | Cuts new load by 27% and raises idle cooling from 3.1 to 5.2 points per second. |

Trace costs 24 load, Split Second 48 and each slash 10. At 100, cyberpsychosis cuts the link for 14 seconds. Movement and ordinary weapons remain available. Stop using active hardware and let the gauge fall, or buy a $3 meal. A drink clears overload instantly and applies a 45-second coolant buff. Cooldowns still run.

## On the streets

- **Field reports.** Use Trace within 32 m of an active response and the Wire pays $60, or $150 for every fifth report. Each call only pays once. Headlines can outlast the crew.
- **Trauma, fire and recovery.** Three service conversions use the existing vehicle simulation. Responders drive to local incidents, walk over, work and return. A medic can stabilize a living victim. Foam crews handle fires after the explosion. Recovery trucks haul eligible abandoned wrecks. If a wreck cannot be hooked safely, cleanup waits until it is out of sight. There is a cap of one team of each type, and they yield spawn capacity to missions and chases. New calls wait during races.
- **Vendors.** Sixteen DRIFT and fifteen COIL counters across the 14 districts restore up to 40% health and cool your implants. Broken stands drop off the locator. The cash reader still works if a vendor flees.
- **Street cast.** Four new activities share the pavement with the five resident jugglers. People gather to watch ribbon performers, projection boxing and fan dancers. Others check a route together on a wrist map. Watch for people filming, recognizing one another in passing and turning toward an emergency.
- **Weather.** With *As it comes* selected, drizzle, heavy rain, marine fog, clear moonlight, rain bands and high cloud move through the night. Road wetness changes gradually. Choosing a fixed weather preset suspends this cycle.
- **The Wire.** Headlines reflect actual service calls, crew fighting, turf results, police pursuits and weather. Street reports are session-local. The payout counter is saved.

## Save compatibility

Livewire 1.2.1 uses the same slots as previous Livewire builds. Installed parts appear when you load your save. Close the other version before playing. The executables and source trees are separate. Normal play in either version updates the shared Livewire progress.

On its first regular launch, if the Livewire profile folder does not exist, the Windows launcher copies published campaigns and preferences from `%APPDATA%\GRIDLOCK 02 Last Call` into `%APPDATA%\GRIDLOCK 02 Livewire`. The two versions then progress independently. Archived, superseded runs remain with the old version. Back up the entire Livewire profile folder to keep its active slot indexes, runs and IFONE albums together. The Light Walk collection is stored in this version. Saving again in an older build can discard the collection.

## Development and verification

Build with `BUILD.cmd` from the project directory. Hardware, clinic models, optics, the terminal and news are in `Source/chrome`. The sidewalk interactions and their poses are in `Source/simulation/StreetLife.inc` and `SidewalkLife.inc`. The Light Walk and low air routes are in `Source/world/LightWalk.inc`, `Projections.inc` and `SkyLanes.inc`. The aircraft meshes are built in `Source/world/DroneModels.cpp`. Dispatch lives in `Source/simulation/Responders.inc`. The stalls and their locator use `Source/simulation/NightMarket.inc`. The Archive retains its own gameplay and uses the new save root for transfers.

The following Windows checks use temporary profiles or CPU-only data. Use a graphics driver with OpenGL 4.1. Run after building.

| Command | Coverage |
| --- | --- |
| `python Source/Checks/CheckLaunch.py` | Title, new slot, opening skip, first objective, Wire, return to title |
| `python Source/Checks/CheckLivewire.py` | Import fixture, purchase and toggle, keyboard and simulated XInput, travel, billing, strain, report, clock and save checks |
| `python Source/Checks/CheckClinics.py` | All five clinics, approach, collision and first/third-person blade renders |
| `python Source/Checks/CheckWear.py` | Purchase and save round trip, 27 street views, 18 seconds of idle motion, blade timing, board stow, weapon and sprint poses. Add `--movie` for the 1080p60 tracking pass with stereo sound. FFmpeg saves Dex.mp4 in the check folder. |
| `python Source/Checks/CheckHardware.py --movie` | All five full fittings, waveform levels, input-driven blade combos and embedded stereo timing, replay and skip. FFmpeg saves PATCH.mp4 to the temporary check directory |
| `python Source/Checks/CheckPatchMix.py build/<HardwareQA folder>` | Check the five stereo captures for silence, levels, latch peaks and sustained high-frequency tones using NumPy |
| `python Source/Checks/CheckDrones.py` | Inspect each livery from a controlled route over Lantern Row. Use `--movie` for an offscreen camera pass with the live sound mix. Requires FFmpeg for video. |
| `python Source/Checks/CheckWalk.py` | Arrival survey, pedestrian groups, walking, drones, district collection, scan and pin checks. Use `--movie` for an offscreen camera tour with the live sound mix. Requires FFmpeg for video. |
| `python Source/Checks/CheckMarkets.py --views` | Cart placement, customer and staff positions, purchases, destruction, crowd and performance captures |
| `python Source/Checks/CheckResponse.py --views` | Ambulance, fire and tow approach, crew work, cable pull, guarded vehicles, live traffic and scanner integration |
| `python Source/Checks/CheckCity.py` | District arrivals, walk and lane checks, flight deck and urban driving |
| `python Source/Checks/CheckAudio.py --reference --weapons --anchors` | Fleet and audio reference data, story banks, weapons, checkpoint repairs, two-city profile and 399 Halcyon anchors |
