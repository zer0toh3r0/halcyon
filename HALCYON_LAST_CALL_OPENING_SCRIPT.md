# HALCYON: LAST CALL — Opening Scene

### New-game opening script + in-world SMS brief

**For:** the `Last Call - Voiced` build  
**Scope:** script, staging and UI brief only. This document does not modify the executable, source, save files, title menu or voice bank.  
**Trigger:** **New Game only.** Not Load Game, not a retry, not a city transfer, not an existing campaign.  
**Runtime:** roughly 1:35–1:55, using the existing title cards and cues for mission 01.  
**Cast:** **DEX** and **SLEDGE** only. No new roles. The existing Dex and Sledge voices are the intended performers.

---

## 1. What this scene does

- Sets up the world: permanent night, the House, the crews, the paper.
- Establishes who Dex is: a Lowmarket wheelman, formerly a House driver, now a cash-for-cars freelancer.
- Gives him two reasons to take the job:
  - the House holds the paper on his garage;
  - he is done being the man who drives for other people's money.
- Ends with **Sledge's existing first-mission briefing** being completed at Ironworks.
- Hands control back to the player with **mission 01, FURNACE RITES, already active** and the first objective marked on the minimap.
- Between story jobs, a clickable, in-world SMS card appears just above-right of Dex. It can open the phone or take the next job without making the player open the phone first.

**Important consequence:** after the opening, the player is standing **outside Ironworks, Rustline**, not at the Lowmarket safehouse. The first mission is live. The old "wait 20 seconds, get Sledge's text, pin the offer, travel to Ironworks, press E" first-night flow is bypassed for a New Game. Sledge's briefing has already happened in the opening.

The game should still open at the Lowmarket safehouse for a **Load Game** and when the player later returns there in free roam.

---

## 2. Playback rules

| | |
|---|---|
| **Start** | Immediately after the player confirms **New Game** on the title screen. |
| **HUD** | Hidden for the whole scene. No minimap, no mission strip, no speedometer, no SMS card. |
| **Controls** | `E` advances a line. Hold `Space` skips the scene. The skip path lands in the same end state as a full play. |
| **Title cards** | Keep the current format and keep them **silent**. They are not voice cues. |
| **Subtitles** | On for all new dialogue and all reused Sledge cues. Use the existing speaker-name style. |
| **Voice treatment** | Dex's narration is voice-over; no lip-sync. Sledge's first cue is a phone call — use a light phone filter. His Ironworks cues are in person. |
| **Music and sound** | Cold ambient bed for the title card and city. Music rises on the Act One card. Drop to wet-street/nightclub ambience under Sledge's in-person briefing. Let the final Dex line land without fighting the music. |
| **Save** | Save the new-game state at the handoff. If the player quits during the opening before the handoff, there is no save; New Game starts the opening again. |

**Do not show** the in-world SMS card during the opening. Mission 01 is active at the handoff, so the first eligible moment for that card is after mission 01 is completed or abandoned.

---

## 3. The scene

### 00:00 — BLACK / TITLE CARD ONE

Rain on a window. A low city hum. A distant elevated train.

The existing title card fades up, silent:

```text
HALCYON, 2087.

The Blackout took the morning.
The House took the night.
Six crews took the corners.
Dex took the long way home.
```

Hold about 3.5 seconds. Do not voice the card.

---

### 00:04 — EXT. HALCYON — NIGHT (CITY MONTAGE)

CUT/FADE IN to the city in the rain. Use long, clean camera moves: the **Needle**, the gold glass of **Aurum**, the Tidal Artery, the Ring, the wet neon of Lowmarket and the elevated rail. If possible, one quick beat of each crew colour at its corner — Vandal red, Blue Shift blue, Arc Riders cyan, Spectres violet, Acid Kids lime, Scrappers orange — but do not introduce or name the leaders.

**DEX (V.O.)**
> The House holds the paper on every corner, every crew, every car. The crews fight. The House bills them for the privilege. That's not a city. That's a protection racket with better lighting.

The camera settles toward Lowmarket, under the rail line.

---

### 00:18 — EXT. DEX'S GARAGE — LOWMARKET

Rain on a roll-up door. A clipped-on **AURUM** final-notice envelope, gold seal, under the wiper of Dex's bike or car. The garage is shut. The street is still awake.

Dex is under the awning. Work jacket, dark overalls, the phone already in his hand. He has the look of a man who has been awake longer than the city.

**DEX (V.O.)**
> Me? I'm Dex. I drive. I used to drive for the House. Now I drive for the crews. Same roads. Different paper.

He looks at the envelope.

**DEX (V.O.)**
> I'm good at it. Best wheelman in Lowmarket. That's not a talent. That's a leash.

**DEX (V.O.)**
> The House has the paper on my garage. Miss a payment, they take the lift, the tools, the doors.

Dex tucks the notice away or turns it face-down.

**DEX (V.O.)**
> Sledge has a job. I need the money.

The phone BUZZES in his hand. Caller ID: **SLEDGE**.

---

### 00:37 — PHONE CALL

Dex answers.

**DEX**
> Sledge.

**SLEDGE (PHONE)** — reuse cue **001**
> You still drive? Ironworks, Rustline. Don't make me send a map.

**DEX**
> I'm on my way.

He hangs up.

**DEX (V.O.)**
> But that's not why I say yes.

He moves. For one beat we see him ride out: his bike/car through the wet neon, heading for Rustline.

---

### 00:48 — TITLE CARD TWO

The existing Act One card, silent:

```text
ACT ONE / RED SHIFT

The House has called its markers.
The crews are buying guns.
The Span is closed in both directions.
A man with red eyes wants his car back.
```

Hold about 2.5 seconds.

---

### 00:52 — EXT. IRONWORKS — RUSTLINE

The neon sign. Rain. A heavy bag thumping somewhere inside. Dex walks up to Sledge. This is the existing Ironworks host setup.

Sledge is waiting the way he always waits: like the pavement owes him money. The conversation is the existing first-mission briefing — use the recorded cues unchanged.

**SLEDGE** — reuse cue **002**
> Somebody lifted a Vandal V8 out of my yard and drove it to the Furnace with a crate of Volt in the boot.

**SLEDGE** — reuse cue **003**
> My car doesn't walk. My Volt doesn't travel. Bring both back.

**DEX** — reuse cue **004**
> And if the buyer objects?

**SLEDGE** — reuse cue **005**
> Object back. Hard.

A beat. Sledge holds Dex's look. He does not need to say anything else.

**DEX (V.O.)**
> I've spent my whole life driving other people's cars to other people's money.

**DEX (V.O.)**
> I'm done being the man who drives. I'm going to be the man who signs.

Hold on Dex for a second. **Cut to black.**

---

## 4. Handoff to gameplay

Fade in. HUD comes up. The player is on foot outside Ironworks, facing Rustline.

- **Mission 01, FURNACE RITES, is active immediately.** No host prompt, no offer card, no "meet Sledge" step, no second Sledge conversation.
- The mission HUD names **FURNACE RITES** under **LAST CALL**.
- The first objective marker — the gold minimap blip and world marker — is at the **foundry**, on the Vandal V8. It is **not** on Sledge.
- The objective reads for the first stage of the existing mission: find/take the Vandal V8 at the foundry.
- Sledge's existing briefing cues 001–005 are now consumed. Cue 001 was the phone call; cues 002–005 were the in-person briefing.
- The existing title cards are consumed.
- The 20-second free-roam wait and the old "Sledge sends a message" first-night step are skipped on this New Game path.
- Mission truce and no-police rules for the active story job apply as they do in the current build.
- The Story/IFONE view reads **ON THE JOB**, not "Set route."
- The world clock remains at the normal new-game time, **21:18**.
- Autosave after the handoff.
- If the player skips the opening, land in this exact state.
- If the player fails mission 01, retry from the mission's checkpoint; never replay the opening.
- If the player later loads a save with mission 01 active, the opening does not play.

**Deliberate location choice:** the handoff is at Ironworks because Sledge's existing recorded briefing was written for that in-person scene. Playing the opening there lets the first mission start cleanly without a second trip back to Sledge. The player can return to Lowmarket at any time after the job begins.

---

## 5. The in-world SMS card

This is the between-jobs prompt, now a small cyberpunk SMS panel that appears **just above-right of Dex** — around the red-circle area in the reference screenshot, not a fixed screen corner and not a center-screen modal. It is clickable. Clicking the message opens the phone; clicking **START** takes the next job.

It replaces the old top-left "LAST CALL / IFONE F2" offer card for this no-mission state. Do not show both.

### 5.1 The look

- A compact holographic square/plate, about **200 × 150 px at 1080p**, with a small cut corner or bracket detail. It is a UI overlay, not a 3D world prop.
- Glass-dark navy body at roughly 88–92% opacity, thin cyan edge, small gold inner accent. The panel must stay readable over both bright wet streets and dark roads.
- A short holographic tail at the lower-left points back toward Dex's phone/shoulder.
- Top strip: SMS speech-bubble icon, `NEW SMS`, and a tiny `IFONE` mark.
- Sender name in gold (e.g. `SLEDGE`).
- Message preview in white, capped at two lines. Truncate with an ellipsis.
- Bottom row, two clearly clickable targets:
  - `OPEN` — outlined, opens the phone.
  - `START` — gold-filled, takes the job.
- Minimum click target height around **44 px**. Hover brightens the chosen button and shows the pointer cursor. A click on the card must not pass through to the weapon/attack input.

A rough layout:

```text
┌──────────────────────────────┐
│ ◉ NEW SMS                IFONE│
│ SLEDGE                        │
│ "Vale's number two called my  │
│  car a noise complaint..."    │
│                               │
│  [  OPEN  ]      [  START  ]  │
└──────────────────────────╲────┘
                            ╲  toward Dex
```

### 5.2 Where it sits

- Anchor to Dex in screen space, offset to his **upper-right**.
- In the reference framing, that is the circled area: roughly **56–64% of frame width** and **30–48% of frame height** at 16:9 — beside/above his right shoulder, over the street. Use that as the target.
- At 1080p, a working offset is about **+160 px right and −110 px up** from a point around his upper torso/shoulder. Tune it so the card clears his head and right arm.
- Clamp the card to the screen so it cannot leave the frame when Dex is near the right edge.
- It may faintly track him, but should not jitter. No rotation with the camera; keep it screen-aligned.
- **On foot is the primary mode.** In a car, anchor above-right of the vehicle if the card still clears the HUD; otherwise hide it until the player is back on foot. Suppress it in aircraft, the Night Loop, races and any cinematic/cutscene.
- Do not let it cover health, money, the minimap, the speedometer, the weapon/ammo readout or subtitles.

### 5.3 What the message says

- Header: `NEW SMS`
- Sender: the current next story contact.
- Message: the **first line of the next story offer**, taken from the same text the phone would show. For example, after mission 01:

  > **SLEDGE**
  > Vale's number two called my car a noise complaint with a licence plate.

- Cap it at two lines and add `…` if needed. Do not rewrite the message; use the existing offer text so the SMS and the IFONE job page always agree.
- The card is the preview; the full message and location stay in the phone.

### 5.4 The two actions

- Click the **message body** or **OPEN** → opens IFONE on the **LAST CALL** story card for that job. The SMS card hides at once. The phone is the full view: job details, sender, location, markers, and the existing route button.
- Click **START** → takes the job. **Use the same acceptance/route path as the phone's current SET ROUTE / MEET button.** The card closes, the next job becomes the current story job, and the route/objective is set. If that job opens with an in-person scene, the scene still plays when the player reaches the contact — START does not teleport the player or skip a briefing.
- Never auto-accept. START must be an explicit click.
- If the player ignores the card, nothing happens; the map marker remains the fallback.
- **F2** continues to open the phone directly. The card is a shortcut, not a replacement for the phone.

This keeps the shortcut honest to the existing campaign: it saves the player a phone-menu trip, but it does not cut Sledge, Vale, or any other contact out of the story.

### 5.5 Pop and timing

- First appear about **2 seconds** after the player is back in Halcyon free roam with no active story mission and the next offer is waiting.
- Materialise with a quick **digital glitch/pop**: 0.15 s, scale around 86% → 100%, two or three scanline offsets, then the text settles. No long typewriter effect.
- Hold for about **10 seconds**. Clicking any action dismisses it immediately.
- If ignored, fade out and repeat every **25–30 seconds** while the player is still eligible.
- A soft phone-buzz/pager ping plays once when it appears. Optional tiny "pop" on materialise. No voice line.
- When `OPEN` is clicked, do not show it again for that idle gap after the phone is closed.
- When `START` is clicked, hide it and show the normal job/route feedback.
- If the player starts the job through the phone instead, hide the card.

### 5.6 Trigger conditions, in plain terms

Show it only when all of these are true:

- The story has started and is not complete.
- No Last Call mission is active.
- The player is in Halcyon free roam, on foot or in a vehicle, and can use the phone.
- A next story contact/offer is waiting.
- The player is not in the title screen, Archive, a venue interior, the Night Loop, a race, an old job, a HEADHUNT shift, a pursuit, a cutscene, the pause menu, the map or the IFONE.
- The player is not dead or busted.
- The player has not opened the phone for this idle gap.

Suppress it completely during mission 01 and any other active story mission. Once the campaign is complete, stop showing it; the phone still works normally. The card is a **player-anchored notification**, not general HUD nagging: it should never be the reason a firefight, race or cutscene gets covered.

---

## 6. Voice cue sheet

The cue numbers **001–005** already exist in the voiced build and should not be re-recorded. The new lines below are for **DEX**; cue IDs are placeholders for the build's cue list.

### 6.1 New lines

| Cue | Speaker | Delivery | Line |
|---|---|---|---|
| OE-01 | DEX | V.O.; dry, close, amused | The House holds the paper on every corner, every crew, every car. The crews fight. The House bills them for the privilege. That's not a city. That's a protection racket with better lighting. |
| OE-02 | DEX | V.O.; flat, self-intro | Me? I'm Dex. I drive. I used to drive for the House. Now I drive for the crews. Same roads. Different paper. |
| OE-03 | DEX | V.O.; no self-pity | I'm good at it. Best wheelman in Lowmarket. That's not a talent. That's a leash. |
| OE-04 | DEX | V.O.; the bill is real | The House has the paper on my garage. Miss a payment, they take the lift, the tools, the doors. |
| OE-05 | DEX | V.O.; practical | Sledge has a job. I need the money. |
| OE-06 | DEX | On phone; one word | Sledge. |
| OE-07 | DEX | On phone; closing the call | I'm on my way. |
| OE-08 | DEX | V.O.; quiet, firm | But that's not why I say yes. |
| OE-09 | DEX | V.O.; slower, reflective | I've spent my whole life driving other people's cars to other people's money. |
| OE-10 | DEX | V.O.; final button, clear | I'm done being the man who drives. I'm going to be the man who signs. |

**Final-line direction:** let "signs" land. Do not bury OE-10 under a loud music transition or the mission HUD sound. A small beat of silence before the cut to gameplay is ideal.

### 6.2 Reused lines

| Cue | Speaker | Use |
|---|---|---|
| 001 | SLEDGE | Phone call: *“You still drive? Ironworks, Rustline. Don't make me send a map.”* Apply a light phone filter if needed. |
| 002 | SLEDGE | In person at Ironworks |
| 003 | SLEDGE | In person at Ironworks |
| 004 | DEX | In person at Ironworks |
| 005 | SLEDGE | In person at Ironworks |

### 6.3 Silent cards

- `HALCYON, 2087` — existing card, unchanged.
- `ACT ONE / RED SHIFT` — existing card, unchanged.
- Keep both silent, as in the current voiced edition.

---

## 7. Build notes

- This is a **New Game** path. Do not play it on Load Game, on a mission retry, on an Archive crossing or when switching cities.
- If a save exists, the current New Game confirmation still happens first. Play the opening only after the player confirms the overwrite.
- The opening consumes the first mission's title cards, Sledge's phone offer, the 20-second offer delay and Sledge's Ironworks host conversation. Don't play the old first-mission intro again.
- Sledge's mission briefing is now part of the opening; the first mission begins after his last line. Do not leave him as an offer giver at Ironworks.
- Player handoff: outside Ironworks, on foot, mission 01 active, foundry marker showing, clock at 21:18.
- No new character, vehicle, location or music asset is required. New voice is Dex only; Sledge's opening lines are the existing cues.
- The optional visual prop is an **AURUM final-notice envelope** with a gold seal. It does not need to be readable; the voice-over carries the information.
- Title cards stay silent. Subtitle text for new lines should match the script exactly.
- The opening must be skippable. Hold-Space skip must jump to the exact same handoff state; it must not leave the player in free roam with mission 01 merely "offered."
- For the between-jobs state, use the in-world SMS card instead of the old top-left "LAST CALL / IFONE F2" offer card. Do not show both.
- The in-world SMS card is **not** part of this opening. It starts after mission 01, when there is no active mission again.
