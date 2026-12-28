# Nightwatch · Asset manifest

## Game art

The source project supplies the renderer, character bodies, rigs, movement clips, cloth, lighting, district materials, street geography, police car, SUV and van chassis. The original project notices still apply. New work uses local meshes, materials and code. No new external models, recordings, real agency insignia or third-party game assets were imported.

| Content | Implementation and origin |
| --- | --- |
| HCPD seal, field kit and uniforms | Original shield, split chevron and fitted layers in Uniform.inc. The six kits use existing skeleton poses for officer, visor, entry, runner, breaker and lead. |
| Black Glass | Original masks, ceramic shells, spine and limb fittings, arc and coil emitters and blade equipment. Combat logic lives in Enforcement.inc. No new shop or player weapon IDs. |
| Stations | Sites.hpp and ../world/Precincts.inc describe 14 hand-sited parcels and their civic, industrial, waterfront and fortified variants. ../ui/Travel.inc draws the map insignia. |
| Ground transport | Existing pursuit platform and two armored service conversions. Transport.inc supplies dedicated police hardware over local deformation and wheel rigs. The fleet index remains 44. |
| Machines | MachineModel.cpp, MachineModel.hpp and Machines.inc build and articulate the Warden, Watcher and Kestrel using the game mesh generator. |
| Effects | Foley.inc makes two variations of each of twelve mechanical effects. Powertrain pulses, fan wash, noise, pneumatic releases, low recoil and 3 ms contacts. No sampled debris or resonant glass trails. |

## Police radio

Original English dialogue in Calls.inc. All five performances were generated for this edition with OpenAI Sound using fictional roles. No emergency recordings, voice clones, licensed tracks or recycled campaign lines. AI-generated speech is included as finished data. No synthesis software or network service is required to build or play. Existing code and third-party credits are in the root notices. Distribution of generated output is subject to the applicable OpenAI terms.

| Zero-based index | Role | Count |
| --- | --- | ---: |
| 00–12 | Desk and dispatch | 13 |
| 13–24 | Jones, street patrol and pursuit | 12 |
| 25–34 | Brass, tactical | 10 |
| 35–44 | Kestrel, air and observation | 10 |
| 45–68 | Black Glass | 24 |

The separate HCPD.bin bank stores 69 mono signed PCM16 clips at 24 kHz. Each has a little-endian 32-bit sample count. The footer stores HCPD0001, payload bytes and cue count. The file is the distribution master. SHA-256 `65c5bcdcac1cb66d52d8d36bbbe989e32cc21e413a57dfa802709af0414c3078`.

Speech was cut at pauses, band-limited, compressed and faded with brief filtered squelch. The elite channel uses slower resampling and two short delays. Channel.inc handles timing, cooldowns and subtitles. Nightwatch 1.1.1 uses a dedicated receiver in ../audio/PatrolRadio.hpp. At playback, it filters the bank through a 460 Hz high-pass and two low-pass stages near 2.7 kHz, applies soft saturation, and adds low-level band-limited noise and brief open and close squelch. The receiver measures the city in the speech band and raises voice gain by up to 6 dB in loud surroundings. Static has a fixed gain. The stored recordings are unchanged. The game preserves story priority, drops stale calls and suppresses dispatch while racing. The standalone trailer uses selected lines from this same bank, game effects and an original instrumental generated with OpenAI Sound. The trailer, QA renders and offline guide are separate from the game ZIP.
