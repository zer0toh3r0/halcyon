# Nightwatch Career · voice credits

Seven original fictional roles were cast with distinct VoiceCaster references. OpenAI Sound generated the English speech for this game. The dialogue is original, including the oath and the Ridge Street recordings. The bank contains edited performances, with no external recordings, new music, or live speech service. Distribution of generated output is subject to applicable OpenAI terms.

| Character | Cues | Role |
| --- | ---: | --- |
| Wren Calder | 75 | Partner, field training, case history and the final recording |
| Ines Marlow | 32 | Intake, interviews, promotions and testimony |
| Ruben Osei | 29 | Roll call, mentoring, conduct and remembrance |
| Priya Nand | 48 | Dispatch, the original logs and the broadcast |
| Milo Trask | 15 | Courier case, CED access and testimony |
| Halvard Renn | 14 | Orders, cover story, hearing and surrender |
| Ada Sorel | 18 | Command decisions, succession and handover |

## Playing the lines

The order of the 231 rows in `Script.inc` matches the order of the audio in `Source/Career.bin`. Scenes 0–25 have 180 entries, including alternate lines for different trust levels at the diner, the memorial and the handover. The two ceremonies repeat the same oath with different speakers. Cue 156 is the recorded replay of cue 81. Wren has no new lines after Ridge Street. The 51 field lines occupy groups 100–119. Each field group contains variations intended to play one at a time.

The performances were separated at pauses, trimmed, resampled, adjusted for pitch and timing, level matched and faded. Dispatch and the replay have narrower bandwidth. All 231 entries are distinct PCM data. The duration of the entire bank, including both sides of branches, is 695.76 seconds. It contains 228 distinct subtitle strings.

## Distribution master

Each entry is a little-endian 32-bit sample count followed by that many mono PCM16 samples at 24,000 Hz. The final 16 bytes contain `NWCAST01`, the byte length of the preceding data and the cue count. The game embeds this separate bank at build time. The previous HCPD, Last Call, district and Underline recordings stay in their own banks. No additional downloads or generation software are needed.

| File | SHA-256 |
| --- | --- |
| Career.bin | `b6935e0e73f81a948da4a31f3f9ef9465f9b9e3010caba41a97012392eb6df22` |
| career/Script.inc | `8b9b885282c04806227b2508e0591e7d7940159aa398f6db362471f26e14d2ec` |
