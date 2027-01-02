# Omega RD-9: design document

A close clone of the Behringer RD-9, itself after the Roland TR-909 (1983). **State: first version built 2026-12-27, waiting for the owner's ears and eyes.** It loads in Omega Rack ([../rack/design.md](../rack/design.md)).

## Sources

Read privately, never committed (the repository is public): Roland's TR-909 service notes (circuit) and Behringer's RD-9 manual (what every key does). The panel follows the owner's picture, `docs/reference/queue/rd-9.png` (local). What is below is what we worked out from them.

## Sound

Half circuits, half recordings, as the original. The drums are their circuits' arithmetic in volts (`Rd9Voices.h`); the cymbals are recordings of **real** cymbals (`Rd9Chips.h`, made by `tools/recordings/make-rd9.py`; from the Versilian Community Sample Library, github.com/sgossner/VCSL, CC0 1.0: its Hi-Hat Cymbal and Suspended Cymbal folders) and played as the original plays its memory chips: 6-bit, stepped, at a clock TUNE changes (`Rd9Metal.h`). The original's recordings are never used.

| Voice | How it is made |
|---|---|
| Bass drum | one triangle oscillator, its corners rounded by diodes; it starts over at each hit, high, and falls to its note. TUNE is how long the fall takes, P. DEPTH how far, PITCH the note. ATTACK is a click with a breath of noise |
| Snare | two oscillators that never stop, bent up by the hit, and noise in two bands: TONE is how long the lower one stays, SNAPPY how loud both are |
| Toms | three oscillators each, not in tune with each other, and a puff of noise |
| Rim shot | three ringing filters (212, 410, 784 Hz) squashed by diodes, and a short crack |
| Clap | noise round 1 kHz, three quick teeth 11 ms apart and a longer one, over a fading echo |
| Closed and open hat | one recording each; a hit of one ends the other |
| Crash, ride | one recording each; TUNE changes the speed, so a lower one also lasts longer |

- **Checked against recordings of the original (2026-12-27).** Compared for pitch over time, length and the share of sound in each band; the recordings themselves are not used or kept. The circuit's figures alone had given a bass drum whose fall in pitch was four times too short and too low (it starts near 300 Hz and takes 100 ms to reach its note), a snare drum of mostly bright hiss (it is mostly drum), a dull rim shot and a ride with one loud bell. The tests now hold the bass drum's fall and the snare drum's balance.
- **Compared again, octave by octave over time (2026-12-27),** after the owner said it still did not sound right. The first comparison only had lengths and a dozen bands of the whole sound. This one showed drums that kept nearly all their brightness and then stopped dead: the oscillators' diodes had been worked out as making nearly a square wave, when recordings show a triangle with rounded corners, and the amplifiers shut a diode's drop early instead of fading out. The clap's teeth were 8 ms apart instead of 11, the rim shot had no crack, and the cymbals were rings with gaps between them instead of a wide wash with a few rings in it. `theTopFadesAsRecorded` in the engine's tests now holds this.
- **Matched to the owner's TR-909 sample CD (2026-12-28),** which has every voice at five positions of each knob. `tools/recordings/compare-rd9.py` strikes our voices at the same positions and lists the difference octave by octave over time, in length and in note; the CD is measured only, nothing of it is used or kept. A search over the part values then brought the average difference down: bass drum 6.9 to 2.1 dB, snare 4.3 to 3.0, toms 5.4 to 2.6, rim shot 9.0 to 2.9, clap 4.9 to 4.3, closed hat 7.7 to 3.7, open hat 6.2 to 2.3, crash 6.0 to 4.3, ride 5.7 to 3.5. What it showed:
  - The bass drum's fall in pitch takes 8 ms with TUNE down, 15 in the middle and 31 at the top (the time to a third); ours took twice that.
  - Each cymbal recording has a fade of its own and a definite end (`FadePoint` in `Rd9Metal.h`). A hat's DECAY only shortens that: past the middle it does little, and it can never be longer than the recording.
  - A crash or ride lasts 0.9 s with TUNE in the middle, 1.2 s at the bottom and 0.6 s at the top.
  - A tom's first oscillator has a fade of its own that shuts off at its end, as recorded; without that, a tom with DECAY down kept a faint tail (corrected 2026-12-31: toms now 2.6 dB off, and 5 to 8 % long at 40 dB down where they were 20 %).
  - Still apart: the rim shot lacks the last of its click.
- **Two hits never click:** envelopes fill from where they are, oscillators that start over are drained for 2 ms first, and a recording cut short leaves a fading tail (`D:\Dev\lessons\audio.md`, A1 and A14).
- **Two kinds of accent.** ACCENT is a row of the pattern that makes the whole step harder, as much as its knob says. A step pressed a second time gets an accent of its own, always the same strength whatever the knob (`stepAccent` in the engine's spec). In a pattern that is the hit's `soft` bit, which this machine reads as accented. A drum played hard while recording gets one too.
- **Swing** goes from 25 to 75 %. Below 50 % every second step comes early; the beats stay where the DAW has them (`DrumPlayer`).
- **The ON key by ATTACK** puts a drum through the wave designer and a 12 dB filter (`omega-core/Audio/SendSection.h`).
- **Separate outputs (plugin only, 2027-01-02, owner):** one for each sound. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Panel

1500 x 640 like every instrument, on the shared `omega-core/UI/DesignerPanel.h`; the engine behind it is the shared `omega-core/Audio/DesignerEngine.h` ([the RD-8](../rd8/design.md) uses both). No sockets: the original's are at the back.

- The step keys are white with a lamp in each: dark red for a plain hit, bright red for an accented one.
- ACCENT has no key on the original, where TAP/HOLD is held while a step is pressed. A mouse cannot hold one key and press another, so here a click on the ACCENT heading puts its row on the step keys.
- P. DEPTH, PITCH and the hats' TUNE always work; the original has to be put in its enhanced mode first.
- **Songs** (2026-12-31), as Behringer's RD-8 manual has them: SONG lets the step keys choose one of 16; in PATTERN, AUTO SCROLL plays the song in place of the pattern. With RECORD lit too, a step key puts its pattern in after the part shown, LENGTH lets DATA set how often that part plays, `<<` and `>>` go from part to part (with the right button: the other sixteen patterns) and ERASE takes the part out. Ours go round and round, take patterns from both banks, and hold 250 bars where the original has 16 parts. Songs that lead on to other songs are not here.
- Printed but not here: the settings about cables (MIDI, USB, CLOCK, MAP, PREFS) and DUMP. Their hints say so.
- 32 patterns of up to 64 steps. Twelve beats and four fills of our own are in the first bank. In the second, AUTO FILL plays the first bank's fill until one is written there (owner, 2026-12-31).

## Stages

| Stage | Work | State |
|---|---|---|
| 1 | Research, this document | done 2026-12-27 |
| 2 | Voices, sequencer, with tests | done 2026-12-27 |
| 3 | Panel, saving, presets | done 2026-12-27 |
| 4 | Rack slot, checks | done 2026-12-27 |

## Decisions for the owner

1. A name for the shared copies (docs/design-naming.md).
2. The four recorded cymbals: real ones under CC0 since 2026-12-27, balanced octave by octave to figures measured on the original; earlier ones, made in code, "still sound very wrong" to the owner.
