# The Underline · asset and source inventory

This expansion uses the game and build inputs in Last Call – Livewire 1.2.1. The root LICENSE, NOTICE.md and THIRD-PARTY-NOTICES.txt remain with the game. The work described below is new material for this project.

## Cast and dialogue

Seven AI-generated performances were produced with OpenAI Sound using its supplied voice catalogue. No reference voice was uploaded or cloned. The characters, dialogue, scene direction and recording edits are original to this expansion. The recordings are generated outputs. No third-party game dialogue, sampled artist performance or new music track is included. Rooms use the game's existing ambient and radio systems.

| Character | Role | Lines |
| --- | --- | ---: |
| Spin | Announcer | 16 |
| Torque | Mechanic | 17 |
| Wick | Fathom IX | 17 |
| Mole | Manticore X5 | 12 |
| Static | Cirren HX | 14 |
| Halo | Oberon Guard | 12 |
| Idle | Vanta 09 | 20 |

* `Script.tsv` contains 108 original lines. Each row gives the clip number, scene, role code and transcript, in order. The role codes above are S, T, W, M, A, H and I.
* `Script.inc` stores speaker, scene, start sample, sample count and subtitle. The clips have level adjustment, trim and end fades. The assembled bank runs for 521.8 seconds before scene transitions and dialogue pauses.
* `../Underline.bin` contains signed little-endian 16-bit mono PCM at 24,000 Hz. Its final 16 bytes contain the 8-byte ULRACE01 marker, byte count and clip count. SHA-256 `9974dace0907080db60885242bdf31ed336f4083aa6f967b2d9ce2c20d4ba042`.
* The release packer places this bank before the existing district and main story banks. All audio needed to play is inside the executable. No generation credentials, continuation data or source takes are needed to build or play. Keep all three source banks when rebuilding.

## Art, vehicles and events

* `Parts.cpp`, `Parts.hpp`, `Tune.hpp`, `Fittings.inc` and `DisplayCars.inc` create and share original model-space hardware, wheel variants, animated lighting and finish parameters for the existing 44 bodies. High-detail meshes and distance variants are built procedurally. Paint and motion use shader inputs. There is no new external texture bundle or imported vehicle mesh.
* The 1.1 workshop adds Ceramic (finish 6) and Prism tape (livery 7). The clear glaze reacts to viewing angle. The foil changes hue with the camera and time. Existing finish and livery numbers stay unchanged.
* Five paint combinations use hand-designed panel graphics. Put Slipstream on a Fathom IX for Wick's swept fins, Voltage on a Manticore X5 for Mole's worn stencil, Static on a Cirren HX for the moving optical traces, Contour on an Oberon Guard for Halo's gold eclipse, or Stripes on a Vanta 09 for Idle's intake arc. Each follows the underlying vehicle and livery selection, including on repainted prizes and player-built cars. Switching to Bare removes the graphic.
* The 1.1 parts use the same fitting points and physics as their earlier versions. Model-specific hardware includes twin aero planes on the Fathom IX and Cirren HX, outlet inserts on the Cirren, shoulder vents, machined rim facets, drill patterns on the rotors, fork and fairing trim, and bicycle spoke pairs. Parts are generated on demand. The 44-model QA matrix in `Checks/TunedShapes.cpp` checks both detail levels independently of the graphics driver.
* `Paddock.inc` and `Headgear.inc` extend the local character rig with the seven leads, ten community drivers and Cut. `GarageArt.inc`, `Frontage.inc`, `Places.inc` and `Leases.inc` supply the seven venue shells, staging, street integration and custom signs. The game uses its existing typefaces and rendering system.
* `Courses.inc`, `Routes.inc`, `Compass.inc` and `Guidance.inc` use the Halcyon street graph, race simulation and repair rules. All event names, routes, icons, UI and scripted scenes were authored for this project. The designs use genre references for proportions and finish only. No third-party game vehicles, graphics, brands, tracks or music were imported.
* `Fleet.inc`, `Line.inc` and `Terminal.inc` handle save migration, prices, ownership transfers, the workshop, dialogue and the race board. Metadata lives under city-local `lc.ul.` keys. Prior builds will ignore new keys and may drop them on save. A car kept as a stake reserves an ownership slot until recovered. Physical display positions may change after a transfer.
* The separate review guide uses in-engine captures of staged game scenes, real menus and the actual stock and tuned vehicle renderer. Car comparisons are paired view renders. Guide and captures do not ship in the ZIP.
