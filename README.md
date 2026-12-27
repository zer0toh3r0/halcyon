# GRIDLOCK '02 / HALCYON / LAST CALL / MODULAR / NOIR

**Island edition 2087 + The Archive 2002**  
Windows 10 / 11 · x86-64 · OpenGL 4.1

[Download Modular](https://github.com/zer0toh3r0/halcyon/releases/download/v1.2.2/Last-Call-Modular-Noir-Windows-x64.zip) · [Live site](https://zer0toh3r0.github.io/halcyon/) · [Play guide](README.txt) · [Test notes](QA.md) · [City survey](HALCYON.md)

![Lantern Row at night](docs/assets/hero-lantern.jpg)

A neon open-world night city and a second open city from 2002, in one executable. The **Modular / Noir** edition adds Halcyon Noir night lighting, an After Hours audio overhaul, weapon-feel changes and race checkpoints that repair the car, on top of the After Hours venue games, the Opening Night prologue and a fully voiced 21-mission campaign with 239 recorded cues.

Forked from [donpimponnousacondom-afk/gridlock-02](https://github.com/donpimponnousacondom-afk/gridlock-02).

**GRIDLOCK '02 / HALCYON** is a HALCYON edition of the public-domain GRIDLOCK '02. Halcyon stays dark: the clock runs from 8 PM to 4:59 AM, with rain, fog, the night market and midnight turnover still moving. The Archive is a second city with its own day and night, jobs, traffic, garage, turf and subway. Cross the teal Archive Line on foot to travel between them; your character, money, equipment, phone, crew, Hustle stock, reputation and global records come with you.

## What’s in the night

- **The Last Call: Opening Night, voiced.** New Game opens with the 102-second prologue and five save slots. The three-act campaign spans 21 missions and 239 recorded cues across 16 roles, with subtitles, an adjustable voice mix, crew markers, story flights, Night Loop runs and a clickable job card between jobs. [Opening script](HALCYON_LAST_CALL_OPENING_SCRIPT.md) · [Cast and mission gallery](Preview/index.html).
- **After Hours.** Twelve playable venue games with tickets, payouts, Hustle materials and per-save high scores. Xbox and XInput pads switch the prompts automatically, and the impact mix has been rebuilt for glass, tiles, casings, collisions and masonry. [Night Guide](Night%20Guide.html) · [Xbox controls](Controls.html).
- **Modular / Noir.** Halcyon Noir night lighting, wet-road reflections and city emblems; an audio overhaul with 121 new clips, a new metro announcer and rebuilt station/weapon mixes; race gates that repair your car in place; and a source tree split into 25 C++ units. [Before/after comparison](Night%20Comparison.html) · [Sound Check](Sound%20Check.html) · [Graphics notes](GRAPHICS.md) · [Weapon feel](WEAPON_FEEL.md).
- **A city after dark.** Twelve districts, twelve public doorways, a working subway and fast travel from the map. Open the map with **M** (the comma key on AZERTY), press **T**, choose a stop and travel on foot. Look for star markers and lit door frames.
- **Two cities, shared and local state.** The two cities share your character, money, equipment, phone, crew, reputation and global records; story progress, garages, stunts, race records, map pins, damage, clocks and weather stay with their own city.
- **Crews and turf wars.** Rival crews can contest a corner while you watch. Each side calls a backup car; police can respond, and traffic, damage and surviving members change what arrives.
- **Quay 87 flight deck.** Take the lit ramp on the carrier off Blackwater’s south shore. Board any of seven jets with **F** and launch from the deck. Fly free or press **R** for a guided return.
- **The Halcyon Night Loop.** Seventeen street entrances, HEADHUNT contracts on the IFONE, waves and trains. Pick up paid work after dark, clear a wave and catch the next train to keep going.
- **Nightlife and venues.** Step through a lit doorway into Pulse, Velvet, Night Owl, Nest, Eden, Ironworks and more. Dance, rest, eat, train or play the arcade.
- **Cars, bikes, skateboards and weapons.** Drive, ride, kick the skateboard on with **G**, or go first-person on foot in Halcyon. Street weapons run from fists to the rail gun.
- **Damage and destruction.** Shoot or blast building fronts to expose interior rooms, and leave bullet marks and blast craters in the streets. [Before/after preview](Preview/Impact.html) · [Shockwave clip](Preview/Shockwave.mp4).

## Watch the Last Call

- [Story trailer](docs/assets/last-call-story-trailer.mp4) — 32 seconds, 1080p.
- [Gameplay and voices](docs/assets/last-call-gameplay.mp4) — 44 seconds, 1080p.

## Run the game

1. Download the Windows ZIP and extract it.
2. Run `gridlock.exe` from the `Last Call - Modular` folder. The game itself needs only this executable. New Game opens with the Opening Night prologue and highlights the first empty slot.
3. The first launch compiles shaders and builds the procedural city — give it time. No installer, account or extra assets are needed.
4. Requires Windows 10/11 (x86-64) and a graphics driver with **OpenGL 4.1**. For a lighter render, try **Performance** in Options.

The save profile lives at `%APPDATA%\GRIDLOCK 02 Last Call\`. New Game manages up to five slots. See [README.txt](README.txt) for the full play guide, slot details and controls.

![Needle tower over Spire Core](docs/assets/spire-needle.jpg)

## Build from source

The source is modular under `Source/`; `gridlock.cpp` is the entry point. The executable needs both banks. With MinGW-w64, Ninja and Python 3 installed, run `BUILD.cmd` in the `Last Call - Modular` folder. It builds 25 C++ units, packs `Source\District.bin` and `Source\Dialogue.bin`, and writes `gridlock.exe`.

The release ZIP contains the built executable; it is not tracked in this repository because of GitHub's 100 MB per-file limit. See [DEVELOPMENT.md](DEVELOPMENT.md), [GRAPHICS.md](GRAPHICS.md) and [WEAPON_FEEL.md](WEAPON_FEEL.md) for the source map, rendering notes and weapon changes. See [QA.md](QA.md) for After Hours Audio, race-repair and checkpoint test coverage, and [HALCYON.md](HALCYON.md) for the city survey and earlier technical notes.

## Screenshots

![The Archive, Midtown 2002](docs/assets/archive-42.jpg)

![Kite 09 over Halcyon at night](docs/assets/quay87-kite.jpg)

![Night Loop platform](docs/assets/night-loop.jpg)

## License and credits

The original GRIDLOCK '02 is public domain under the Unlicense, as are the additions in this HALCYON edition. Original game by Bijan Bowen ([OminousIndustries](https://github.com/OminousIndustries/gridlock-02)); HALCYON edition additions by choom.

Some port code and third-party components have their own terms. See [NOTICE.md](NOTICE.md) and [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt) for credits and applicable terms.
