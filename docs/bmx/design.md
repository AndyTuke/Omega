# Omega BMX: design document

A close clone of the Behringer BMX, itself after the Oberheim DMX (1981). The living design for this product; kept current as it is built. **State: first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.** It loads in Omega Rack from its first stage ([../rack/design.md](../rack/design.md)).

Circuit facts are read from the voice card and switch board diagrams in Oberheim's own service manual (March 1982) and from a published table of the parts on real cards. What is worked out rather than printed, and what is judged by ear, is marked. The drawings, makers' manuals, photos and the contents of the original's memory chips stay out of this public repository.

## What it sounds like

A dry, punchy, slightly rough studio kit, and the sound of early hip-hop and electro. Every drum is a short recording, brighter than life because it was made and stored with a bite at the top.

- **Bass:** a hard click of the beater, then a deep thud that falls quickly. Short.
- **Snare:** fat and low, with the rattle of the wires taking over from the body. The best-known sound of the machine.
- **Hi-hat:** hissy and metallic. One recording gives all three: closed is cut short at once, accent a moment later, open rings to its end.
- **Toms:** round and deep, with a clear fall in pitch at the start. Six notes from two recordings.
- **Ride and crash:** a steady metallic ping, and a wash that swells before it fades. Both under a second long.
- **Tambourine, rimshot, shaker, claps:** all very short, a tenth of a second or less.

## The circuit in one paragraph

Eight cards, one for each fader. On each, a counter steps through the bytes of a memory chip at the speed of its own oscillator, and an 8-bit converter turns each byte into a voltage. The same converter is the volume control: the current fed to it sets how loud its output is, so three pads on one card differ by a resistor or two and not by recording. A steep filter then removes the edges of the steps, and the mixer places each card left to right.

## Voices

Twenty-four pads on eight cards. **Pads on the same card cut each other off**, as on the original: a card has one counter.

| Card | Pads (top, middle, bottom of the panel) | What tells them apart | Memory, bytes | Clock, kHz | Filter |
|---|---|---|---|---|---|
| Bass | bass 1, 2, 3 | level: -10, -6, 0 dB | 4096 | 32.0 | 10 kHz |
| Snare | snare 1, 2, 3 | level: -10, -4, 0 dB | 4096 | 29.8 | 16 kHz |
| Hi-hat | closed, accent, open | how soon it is cut; -2, -2, 0 dB | 4096 | 19.9 | 16 kHz |
| Toms 1 | tom 1, 2, 3 | pitch: up 5.3 and 2.5 semitones, 0 | 4096, ours 16384 | 25.7 | 10 kHz |
| Toms 2 | tom 4, 5, 6 | the same, another recording | 4096, ours 16384 | 25.7 | 10 kHz |
| Cymbal | ride 1, ride 2, crash | level: -10, -6, 0 dB; two recordings | 16384 each | 19.9 | 16 kHz |
| Perc 1 | tambourine 1, 2, rimshot | level: -10, -4, 0 dB; two recordings | 2048 each | 19.9 | 16 kHz |
| Perc 2 | shaker 1, 2, claps | the same | 2048 each | 18.0 | 10 kHz |

- **Checked against recordings of the original (2026-12-27)**, for pitch over time, length and the share of sound in each band; the recordings themselves are not used or kept. Three things the diagrams alone had given wrongly: the hi-hat, cymbal and percussion cards ran near the slow end of their trimmers (their sounds last as long as their chips do at 18 to 20 kHz); the decay capacitor empties about six times more slowly than through the resistors above (7k on the hi-hat, 16.5k elsewhere); and the toms ring for 0.45 seconds, longer than one chip holds, so ours have four chips and hold for 5120 steps.
- **Clock** (worked out): a 555 timer with 1k and 10k, a 10k trimmer and one capacitor (2.2 nF on the snare, 4.7 on perc 2, 3.3 on the rest). The trimmer half way gives 25.7 kHz with 3.3 nF, and its ends 19.9 and 36.4, so machines differ. Ours are set to where the published sounds are said to run, 16 to 32 kHz and mostly 24: bass 32.0, perc 2 18.0, the snare 29.8, which is as slow as its trimmer goes. TUNE covers the rest.
- **Converter:** AM6070, 8-bit with the mu = 255 companding law, the same as the LmDrum's: quiet sounds are stored finely and loud ones coarsely, so the hiss follows the sound.
- **Levels** (worked out): 3.7 V through 2.7k (3.6k on the hi-hat) into 5.6k. A pad pulls the point between them down through its resistor, a diode (0.5 V) and the logic chip's own 400 ohms or so. Resistors: bass 750 and 47, snare 1.5k and 15, percussion 1.5k and 30, cymbal 680 and 100, hi-hat 6.8k. The diagrams and the table of real cards disagree about which of each pair the top pad has alone; the table is used, since only it gives three clearly different levels.
- **Tom pitches** (worked out): the same switches, with 33k and 18k, pull the timer's own control voltage down, so it runs faster.
- **Decay:** a capacitor holds the converter's current up while it is charged, and empties through the resistors above once the counter says so: 3.3 uF on the bass, 2.2 on the hi-hat, 6.8 on the toms, none on the rest, which play to the end of their recording. It starts after 64 steps (2.5 ms) for the bass, toms and closed hat, after 1024 (40 ms) for the accented hat and never for the open one.
- **Filter** (worked out): three stages in a row, together a six-pole low pass that is level to its corner and then falls very steeply. Bass, toms and perc 2: about 10 kHz, -19 dB at 12 kHz. The rest: about 16 kHz.
- **Mixer:** each fader is 10k to ground, then one resistor to the left and one to the right. They give the original's fixed places: bass in the middle, snare and cymbal half left, hi-hat half right, toms 1 and perc 1 hard left, toms 2 and perc 2 hard right. An equal-power pan law passes within half a dB of all of them, so our PAN knobs start at the original's places. (Which side is which is our reading of the diagram.)
- **Tune:** Behringer's goes two octaves up and down. Ours changes the clock by the same amount, so length and roughness change with pitch.

## Our own recordings

The original's sounds are copyright and are not copied, sampled or stored here. Ours are made in code from how each drum vibrates, at the original's lengths and in its 8-bit format, as the LmDrum's are. The published stock sounds were listened to by measurement (length, pitches, brightness, how fast each fades) and those figures guide ours; no audio is copied. They are the part to judge by ear.

## Panel

After the owner's picture of Behringer's machine (docs/reference/queue/bmx.png, on his PC only): blue lines on charcoal, white print, wooden cheeks. No sockets, and "omega" in place of the maker's logo, as on the LmDrum.

- **Left:** eight PAN knobs over eight faders (bass, snare, hi-hat, toms, toms, cymbal, perc 1, perc 2); eight ASSIGNABLE VOICE CONTROLS, each with a key under it; 24 pads in three rows of eight, a column to a card.
- **Right:** TEMPO and TAP; the ANALOG FILTER (CUTOFF, HPF, ON, RESONANCE); the WAVE DESIGNER (ATTACK, SEND, SUSTAIN, a signal light); METRONOME, MASTER, INPUT and PHONES; keys for MIDI, USB, SYNC, RANDOM, STEP REPEAT, NOTE REPEAT, AUTOFILL and TRIGGER; EDIT (SAVE, COPY, ERASE, DUMP); MODE (SONG, PATT, STEP, PADS); the screen, arrows, wheel, NO, MENU and YES; LENGTH, SAMP, BANK and QUANTIZE; RECORD, STOP and PLAY; MUTE, SOLO and the page arrows.
- **An assignable control** changes one thing about its card: TUNE (24 semitones each way), DECAY, BITS (12 down to 1) or DRIVE. Its key steps through them, and its light says which: dark, white, blue, orange. The choice is saved with the project.
- **A page is 24 steps,** one to a pad; `<<` and `>>` turn it. A bank still has 16 patterns, so in PATT the third row of pads does nothing.
- **Choosing a drum:** SAMP and then its pad, the up and down arrows, the screen, or a pad in PADS. ERASE and then a pad takes that drum out of the pattern; ERASE and a small key, the whole card.
- **The screen** shows all 24 drums, three thin rows to a card, or the settings of one drum, or the menu.
- **SONG** works as on the LmDrum ([its design](../lmdrum/design.md)).
- **INPUT, PHONES, SYNC, DUMP and MIDI** are there as on the original and say, under the mouse, that they do nothing here (or not yet).

## In the code

It shares with the LmDrum: the counter and converter (`SteppedSample.h`, `MuLaw.h`), the drum sequencer and its player, the tools the recordings are made with (`StruckSound.h`), the wave designer and filter (`SendSection.h`), the repeats and fills (`DrumPerformance.h`), the plugin shell (`DrumMachineProcessor.h`), and the panel and its screen (`DrumPanel.h`, `DrumScreen.h`). Its own: `BmxCircuit.h`, `BmxRecordings.cpp`, `BmxEngine.cpp`, `BmxPatterns.h`, and the places and print of its panel (`BmxEditor.cpp`, `BmxPrint.cpp`).

A step holds at most one pad for each card. The sequencer has 24 rows for it, one for each pad.

- **Separate outputs (plugin only, 2027-01-02, owner):** one for each of the mixer's channels. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Decisions

- **Recordings are our own, made in code** (Claude, 2026-12-27, provisional, as for the LmDrum).
- **The original's circuit where Behringer's is unknown** (Claude, 2026-12-27): Behringer publishes no diagram. Its filter, wave designer, tuning and bit depth come from its own description.
- **Faders and pans start at the original's balance and places.**

## Decisions for the owner

1. The name other people get.
2. Original sounds to compare with, together with the LmDrum's.

## Stages

| Stage | Work | State |
|---|---|---|
| 1 | Research, then this document in full | done 2026-12-27 |
| 2 | Voices, played by MIDI, with tests | done 2026-12-27, not yet listened to by the owner |
| 3 | Sequencer, factory patterns, host sync | done 2026-12-27 |
| 4 | Panel, rack slot, presets, manual | done 2026-12-27; manual written 2026-12-30 |

## Sources

- Oberheim DMX service manual, with schematics: <https://polynominal.com/repair/oberheim-dmx/oberheim-dmx-service-manual.pdf>
- The parts on each voice card, and the later cards: <http://www.electrongate.com/dmxfiles/dmxcards.html>, <https://www.electrongate.com/dmxfiles/dmxmkii.html>
- The stock sounds described: <https://www.electrongate.com/dmxfiles/eproms.html>
- Overviews: <https://en.wikipedia.org/wiki/Oberheim_DMX>, <https://www.polynominal.com/oberheim-dmx/index.html>
- Behringer's product page, and a review of it: <https://www.behringer.com/en/products/0704-AAD>, <https://en.audiofanzine.com/drum-machine/behringer/bmx/editorial/reviews/testing-the-behringer-bmx.html>
