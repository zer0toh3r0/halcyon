# Last Call · After Hours

## Activities

The Windows game keeps the controller build’s five save slots. High scores and wins use new Halcyon-specific fields in the existing save file. A missing field starts at zero. Older editions may discard new fields if they save over a slot. Keep a backup when switching editions.

The public games work in free roam. A room with an active mission gives its objective priority. Missions 4, 9 and 10 use free versions of the gym, arcade and dance games. They preserve the Vandal keys, Ghost token drawer and VIP case. The Eden harvest still requires its original story progress. The public plant game awards Gel.

When the player confirms a ticket, the game charges its entry fee once. Leaving during a round forfeits the fee. A loss returns to the preview before any new charge. Free-roam wins apply cash and inventory immediately, up to the existing game limits. A full health bar or full stamina stays full.

## Automated checks

- The isolated activity tests used synthetic inputs at 30, 60, 120 and 144 frames per second. They tested successful routes through all twelve games and checked costs and payouts. These runs establish that the generated challenges can be completed. They do not measure difficulty for a human player.
- The integration build used the same game source with a hidden test entry, an offscreen OpenGL target and disposable campaign directories. The release executable excludes test controls and automation. No player's profile was used.
- Checked all twelve street door locations and room entrances. Tested navigable paths using the room collision shapes, NPC placement and player radius. Opened each game at its station, completed it with movement and action inputs, and checked cash, components and record updates. Reopened the temporary slot in another process to verify all twelve records and the new inventory.
- Tested the insufficient-funds guard on all four paid activities, cancellation before payment, an arcade loss, and the retry screen. Confirmed that Space alone no longer runs a venue action.
- Set up ten story room objectives individually, including Lens targets, the locked club, the vault, and the six-marker finale. Checked the new story games, interruption, replay and the physical rewards after leaving and returning. These were scripted room tests. A full 21-mission human playthrough was outside the test run.
- Tested simulated Xbox input for entering a round, moving a fader selection, pausing, resuming, leaving a round and leaving a venue. Also exercised the existing controller checks in Halcyon and the Archive. No physical gamepad was used.
- Replayed the voiced opening through all 15 spoken cues in the offline mixer, then checked the first job, saved checkpoint, reload and SMS behavior. The release passed the 241-record audio bank check, two-city profile check and Halcyon location audit.

## Impact audio

The fragment layer now uses short, individually filtered noise grains with independent envelopes of 1–6 ms. A falling pane can produce many contacts over a longer interval. Low crash weight, muffling after a subway blast and spatial mixing remain separate from that layer. The two high pitched blast tones were removed.

The effects test rendered 163 variations from 48 selected sound effects in each city using the game’s synthesis code and seeds. Measurements below compare offline results against the Controller build. The tail measurement uses the 1.5–9 kHz band after the first 100 ms.

| Sound group | Change |
| --- | ---: |
| Glass and window panes, tail | −9.8 dB |
| Loose debris, tail | −9.3 dB |
| Casings, tail | −12.1 dB |
| Full crash, broadband RMS | −0.4 dB |

Preview/Impacts.wav contains only the revised effects. See Preview/Impacts.txt for the cue times. The mono reel isolates those sounds from the city, music, dialogue and spatial playback.
