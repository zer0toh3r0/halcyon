# Last Call · Opening Night

## What runs in the game

New Game starts a roughly 102-second in-engine prologue. The street scenes use the game’s vehicles, actors, pedestrians, traffic, weather, lighting and city geometry. A separate set dresses Dex’s garage for the opening. The prologue and the route into Furnace Rites run inside gridlock.exe. The preview movie is optional.

The original 229 voice records are unchanged. Ten new Dex recordings use the existing Sound voice for Dex. The opening reuses Sledge’s call and the four Ironworks lines from the first mission. A phone-filtered copy of the first call and an original Sound score and effects track bring the total to 241 embedded records, covering 239 distinct dialogue cues. The title cards carry ambience without speech. The voice volume slider controls dialogue and the music setting controls the new score.

## New Game and the first job

- Background tests used a hidden Windows OpenGL target and disposable campaign directories. The playback run went through all 20 beats. The offline game mixer finished all 15 spoken cues naturally. The two chapter cards triggered no voice. The camera, prop shots and actor blocking were sampled across 56 frames.
- Tested advancing with E, pausing and resuming during a line, holding Space to skip, leaving for the main menu and quitting before the first save. Exiting early left both an empty slot and a previously occupied slot unchanged. Confirmed replacement published a fresh run while retaining the previous files.
- Both a full play and a skip delivered Dex on foot at Ironworks at 21:18. Checked the mission, crew truce, police cap, objective text, checkpoint, minimap flag, world beacon and Vandal location. The exact free sidewalk position depends on nearby traffic.
- Reloaded at Lowmarket with the first job active, streamed the car back in, failed and retried, left the job and took it again, and checked that a completed job stayed cleared in the save. The title cards and briefing did not repeat.

## Story and SMS

- Exercised the actual mouse and keyboard event handlers with synthetic events. Checked the opening delay, text preview, position, hover, OPEN, START, F2, quiet interval, 27-second repeat, contact briefing and end-of-campaign suppression. Checked that card clicks did not reach firing controls. Pursuit, police search, aircraft and active mission tests suppressed the prompt.
- The opening and SMS test executable is built from the same game source with a hidden test entry point in place of the interactive window loop. It has no connection to the player's desktop, sound device or campaign.
- All 21 story jobs were exercised in a scripted progression test. It checks story transitions, money, markers and save serialization. It simulates travel, encounter results and some objectives, including train and flight completion. It does not measure combat balance or replace a human playthrough.
- The offline mixer exercised the 239 dialogue cues and the additional telephone version. The release executable passed the embedded bank check, two-city profile check and Halcyon location audit. The original Last Call - Voiced executable and source match their earlier SHA-256 digests.

## Save behavior and limitations

Previously started saves keep their existing progress. A pre-prologue campaign that never started the story still has the old free-roam invitation. The prologue requires New Game. Loading a new first-night save restores the initial foundry objective from home. Later jobs keep the campaign’s usual between-job save behavior. Saves do not store the exact street position or live combat. Returning to the main menu starts a fresh game process and can briefly close the window.

The older Archive map retains the known firehouse chainsaw clearance issue mentioned in the field guide.
