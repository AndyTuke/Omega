# Omega Mini Pops 7: design document

A clone of the Korg Mini Pops 7 (1966) with the panel, sequencer and distortion of Behringer's 2026 version (MP-7). The living design for this product; kept current as it is built. **State: first version built 2026-12-26: voices, distortion, programmable sequencer, panel, presets and rack slot, all passing their tests. Manual written 2026-12-30. Waiting for the owner's ears.** It loads in Omega Rack ([../rack/design.md](../rack/design.md)).

What is known and what is not is marked throughout. Circuit facts are read from Korg's own overall circuit diagram of the MP-7; the drawing itself, makers' manuals and photos stay out of this public repository.

## The circuit in one paragraph

Every pitched voice is a coil and capacitors that ring when a pulse hits them; there are no oscillators. Every noisy voice is one shared transistor noise source through a transistor that a decaying voltage opens, into a coil tuned near 5 kHz. The quijada and guiro are repeated clicks into a tuned coil. A binary counter and a board of diodes play the 20 rhythms.

## Voices

"Tuned" is the frequency printed on the diagram. "Worked out" is what its coil and capacitors give: all ten agree within about 5 %, so the part values can be trusted.

| Voice | Kind | Tuned | Worked out | Coil and main capacitor | Mix resistor |
|---|---|---|---|---|---|
| Bass drum (BD) | ring | 65 Hz | 65 Hz | 4 H, 1.5 uF | own output, balance control |
| Conga (CO) | ring, kept ringing by a transistor | 195 Hz | 205 Hz | 4 H, 0.15 uF | 100k |
| Low bongo (LB) | ring | 400 Hz | 400 Hz | 4 H, 0.033 uF | 82k |
| High bongo (SB) | ring | 600 Hz | 593 Hz | 4 H, 0.015 uF | 330k |
| Rimshot (RS) | ring | 860 Hz | 890 Hz | 4 H, about 0.008 uF in all | 47k |
| Claves (CL) | ring | 2200 Hz | 2119 Hz | 100 mH, 0.047 uF | 33k |
| Cowbell (CB) | two rings at once | 860 Hz and 4600 Hz | 876 Hz | 100 mH, 0.33 uF; and 100 mH | 82k and 68k |
| Guiro (GUI) | clicks at 65 Hz into a ring | 4100 Hz | 4151 Hz | 100 mH, 0.01 uF, damped by 10k | 68k after its level knob |
| Quijada (QUI) | clicks at 25 Hz into a ring, dying away | 2700 Hz | 2631 Hz | 300 mH, 0.01 uF | 33k after its level knob |
| Cymbal 1 and 2 (CY) | noise, long and short decay | 5600 Hz | 5524 Hz | 100 mH, 0.0068 uF | balance control |
| Hi-hat (HH) | noise, shortest decay | shares the cymbal's coil kind | | 100 mH | balance control |
| Snare 1 and 2 (SD) | noise, short and long decay | 5500 Hz | | 250 mH | 680k and 470k |
| Tambourine (TAM) | noise | 4600 Hz | | 100 mH | 100k after its level knob |

- **How a ring dies away** comes from the coil's own resistance, which the diagram does not give, and the resistors across it. This is the main thing to settle by ear.
- **The snare has no drum body**, only noise. Snare 1 and 2 are the two positions of Behringer's DRUM VARIANT.
- **Quijada and guiro repeat.** The guiro sounds for as long as its gate is held, so its length follows the pattern. PITCH changes how fast the clicks come, not the tuned frequency (Korg calls both of these "pitch control").
- **Balance** fades between the bass drum at one end and cymbals and hi-hat at the other; every other voice goes to the preamp whatever it is set to.
- **Preamp:** two transistors, input trimmed, volume after it. It will round loud peaks slightly.
- **Separate outputs (plugin only, 2027-01-02, owner):** one for each sound. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Rhythms

Decoded from the diode board. One pattern is 16 steps, two bars of eighth notes; the counter behind it runs four times as fast, so some hits land on half steps. Waltzes skip steps 5, 6, 13 and 14 to make three beats. Slow Rock and the marches skip a quarter of the half steps to make triplets. The lower and upper names on one button share most of their diodes; the A/B switch adds one of two extra sets.

Checks that the reading is right: the Bossa Nova and Rumba lines are the textbook claves (1 4 7 11 14 and 1 4 7 11 13), Tango and Habanera are 1 3 5 7 8 and 1 4 5 7, and Rock 1 has its snare on beats 2 and 4. Each line below is one instrument, `x` is a hit. Lines of 12 are waltzes, of 16 plain steps, of 24 triplets, of 32 half steps. Not yet compared with a recording; Rock 3, Rock 4 and Swing need that most.

```text
Waltz
  CY1   x.....x.....
  BD    x.....x.....
  SD2   ..x.x...x.x.
Samba
  BD    x...x...x...x...
  CO    ......x.......x.
  HH    xxxxxxxxxxxxxxxx
  CB    x.x.xx.x.x.x.xx.
Mambo
  HH    xxxxxxxxxxxxxxxx
  CO    ......xx......xx
  BD    ...x.......x....
  CB    x.x.x.x.x.x.x.x.
Rumba
  BD    x.......x...x...x.......x...x...
  CO    ............x.x.............x.x.
  HH    x.xxx.x.x.x.x.x.x.xxx.x.x.x.x.x.
  LB    x.....x.x.......x.....x.x.......
  CL    x.....x.....x.......x...x.......
  SB    ....x.....x.........x.....x.....
Tango
  HH    x.x.x.x.x.x.x.x.
  BD    x.x.x.x.x.x.x.x.
  CY1   .......x.......x
  SD2   .......x.......x
Bossa Nova
  BD    x..xx..xx..xx..x
  HH    xxxxxxxxxxxxxxxx
  CB    x..x..x...x..x..
Rock 1
  HH    xxxxxxxxxxxxxxxx
  BD    x..xx..xx..xx..x
  SD1   ..x...x...x...x.
Rock 3
  BD    x.....x.x.x...x.x.....x.x.x...x.
  HH    x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.
  SD1   ....x.......x.......x.......x...
  SD2   x......xxx..x...x......xxx..x...
March 2/4
  BD    x.....x.....x.....x.....
  SD2   ...x.....x.....x.....x..
Swing
  BD    x...x...x...x...x...x...x...x...
  CY2   x...x..xx...x..xx...x..xx...x..x
  SD2   ....x.......x.......x.......x...
Jazz Waltz
  CY1   x.....x.....
  BD    x.....x.....
  SD2   .xx.x..xx.x.
Meringue
  BD    x..xx...x..xx...
  CO    ......x.......x.
  HH    xxxxxxxxxxxxxxxx
  CB    x..xx...xx.xx...
Cha-Cha
  HH    xxxxxxxxxxxxxxxx
  CO    ......xx......xx
  BD    ...x.......x....
  CB    x.x.xxx.xxx.xxx.
Beguine
  BD    x...x.x.x...x.x.
  CO    ......xx......xx
  HH    xx.xxxxxxx.xxxxx
  LB    x...x.x.x...x.x.
  CL    .x.......x......
  SB    .x.x.x.x.x.x.x.x
Habanera
  HH    x..xx.x.x..xx.x.
  BD    x..xx.x.x..xx.x.
  CY1   x.......x.......
Slow Rock
  BD    x.....x.....x.....x.....
  HH    xxxxxxxxxxxxxxxxxxxxxxxx
  CB    ...x.....x.....x.....x..
Rock 2
  HH    xxxxxxxxxxxxxxxx
  BD    x..xx..xx..xx..x
  SD1   ..x..x....x..x..
Rock 4
  BD    x.......x...x.x.x.......x...x.x.
  HH    x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.
  SD1   ....x.....x.........x.....x.....
  SD2   x......xx...x.x.x......xx...x.x.
March 6/8
  BD    x..x..x..x..x..x..x..x..
  CY2   x..x..x..x..x..x..x..x..
Latin Swing
  BD    x.......x...x...x.......x...x...
  CO    ............x..x............x..x
  CY2   x...x..xx...x..xx...x..xx...x..x
  SB    ....x...............x...........
```

Tempo on the original: crotchet = 34 to 410. The quijada, guiro and tambourine are not in the rhythms: where their triggers come from is not on the diagram's selector, except that the guiro's gate is made from four of the counter's outputs.

## Behringer's version: what the panel does

From its quick start guide.

- **13 instruments:** BD, SD, CY, LB, SB, CO, CL, CB, HH, RS, QUI, TAM, GUI.
- **Knobs:** quijada PITCH and LEVEL, guiro PITCH and LEVEL, TAMBOURINE level, BALANCE, TEMPO (40 to 300), VOLUME, and for the distortion DISTORTION, TONE and LEVEL. Switches: DRUM VARIANT (snare 1 or 2), DISTORTION on and off.
- **Selectors:** TRACK/INSTRUMENT (1 to 13) and MODE: track write, track play, pattern play, pattern write.
- **Sequencer:** 16 patterns with A and B, up to 16 steps each, any last step; tracks (songs) of up to 250 bars, 13 of them. SCALE sets the steps per beat (four choices). CLEAR held with a pattern key clears it; with START/STOP it makes a random one. FUNCTION plus a step key sets the last step, or in track write copies, pastes, deletes or inserts a bar.
- **Sync:** internal, MIDI, USB or an analogue clock at 1 pulse per step, 2, 24 or 48 per quarter.
- **Jacks:** SYNC IN, quijada, guiro, tambourine and headphones on top; on the back hi-hat, claves with rimshot, cowbell, bongos with conga, snare, bass drum, the mix, and a footswitch that starts and stops it. Six on the back and the three on top make the nine separate outputs Behringer advertises, so the top three carry sound, though the guide's wording says they "trigger external gear". No accent, and no MIDI controllers.
- **Distortion:** modelled on the RAT pedal: a high-gain amplifier that runs out of speed on loud high notes, two diodes to ground, then a low-pass TONE. The pedal's circuit is widely published.

## How Omega will do it

- **Sound engine:** each ring is a two-pole resonator with the values above, hit by a shaped pulse, so a new hit adds to a ring still sounding and never clicks (`D:\Dev\lessons\audio.md`). Noise voices: one shared noise source, a decaying gain, a tuned resonator. Checked against the diagram's frequencies in tests.
- **Jacks:** only the five on the front of the owner's picture: SYNC IN, and outputs for the quijada, guiro, tambourine and the whole mix (PHONES). The first version had a patch bay for every voice; the owner had it taken out (2026-12-26).
- **Sequencer:** the shared 16-key drum sequencer ([../design-future.md](../design-future.md), "The next instruments"), used here first. The original's 20 rhythms are factory patterns, with their skipped steps as 12-step and triplet patterns.
- **Panel:** the owner's picture of Behringer's front (kept on the owner's PC), measured: `omega-core/UI/StepBoxPanel.h` (shared with the RD-6) turns a place in that picture into one on ours. Ours is 1500 x 640 like every instrument, so things sit a little further apart; parts keep their shape. The name comes from `product-names.json`; no maker's name or logo. The case, collars, slots, knobs, levers, keys and sockets are rendered (`tools/panel-art/render.py`); lines and lettering are drawn, so they stay sharp.

### What the panel does (as built)

- **It is programmable.** 32 patterns, in groups I and II of sixteen. I-1 starts as a plain beat, I-2 to I-12 empty, and I-13 to II-16 hold the original's 20 rhythms, which can be edited like any other. Those in plain eighths are written out in sixteenths, as SCALE has no eighths.
- **MODE:** PATTERN PLAY (the keys choose a pattern) and PATTERN WRITE (the keys put steps in for the instrument chosen). TRACK PLAY and TRACK WRITE are for songs, below.
- **Two keys at once** on the original are one after the other here, or a click on the word printed between them: RAND (CLEAR, then START / STOP) makes a random pattern; SYNC lights the step keys with the sync settings; LAST STEP (FUNCTION, then a key) sets the length. CLEAR twice empties the pattern.
- **SYNC:** INT is the TEMPO knob, MIDI and USB both follow the DAW or a MIDI clock, TRIG waits for SYNC IN. SYNC IN takes a pulse a step, or 2, 24 or 48 a quarter note (`omega-core/Sequencer/PulseSteps.h`). A cable in SYNC IN is always listened to.
- **SCALE:** the four places of the original's switch: sixteenths, thirty-seconds, eighth triplets, sixteenth triplets; kept per pattern.
- **The BAR row** belongs to songs on the original. Here a click on 1 to 4 chooses which sixteen of a long pattern's steps the keys show (so does the wheel over the keys), and CPY, PST and DEL copy, paste and empty the pattern.
- **TAP** plays the chosen instrument and, in PATTERN WRITE, records it on the nearest step.
- **DRUM VARIANT** swaps the two snares, so a rhythm that uses both still does.
- **MIDI:** the usual General MIDI drum notes.
- **Tracks (songs, 2026-12-31):** 13, one for each place of the INSTRUMENT knob, of up to 250 bars; a bar is one pattern, played to its end. Kept in the project; a preset leaves them alone (`omega-core/Sequencer/DrumSongs.h`).
  - TRACK WRITE: the step keys choose the bar's pattern, WRITE / NEXT (TAP) puts it in and goes on. After a bar put on the end comes a new one; after the last of those there were comes the first. D.C. / BAR RESET (CLEAR) goes to bar 1; pressed while it plays, the next bar written is the last. The BAR row's CPY, PST, DEL and INS work on bars. FUNCTION then PATTERN GROUP puts the sign on the bar.
  - TRACK PLAY: goes round and round. D.S. (TAP) goes back to the sign when the bar ends. FUNCTION and a number, when stopped, chooses the bar START begins from; in a DAW the place in the song decides.
  - FUNCTION shows the bar's number on the lamps, and numbers typed on the keys go to a bar.
  - Patterns of different SCALE may follow each other: each bar is placed by its own length in beats.
- **Printed only:** STEP RESET.

### Judged by measurement, not against a recording

Decay times, the levels between instruments and the distortion's drive. The owner listens; Rock 3, Rock 4 and Swing also want comparing with a recording of the original.

## Stages

| Stage | Work | Done when |
|---|---|---|
| M1 | The 13 voices and two snares, played by MIDI and jacks | Tests: each tuned within 5 %; no click when a hit lands on a ringing voice. The owner likes them against a recording |
| M2 | Balance, preamp, distortion | Tests: safe at every setting |
| M3 | Shared drum sequencer, 20 factory rhythms, host sync | Tests: every rhythm as listed; locks to the host after a jump |
| M4 | Panel, rack slot, presets, manual | The owner's look-over |

## Owner decisions (2026-12-26)

1. Patterns follow the DAW's play button, as the other Omegas do.
2. Patterns first; Behringer's 250-bar song mode comes later (added 2026-12-31).
3. The panel follows Behringer's, not Korg's. Korg's rhythms are included for interest, but the unit is programmable.
4. The plugin gets a name of its own, not the original's; to be chosen.

## Sources

- Korg MP-7 overall circuit diagram, as scanned at https://www.florian-anwander.de/
- Individual outputs and mix resistors: https://tubbutec.de/blog/individual_outputs_mp7/
- Corrections and the SR-95's missing rimshot: https://electro-music.org/forum/post-264657.html
- Rhythm names: https://djjondent.blogspot.com/2015/03/korg-mini-pops-7.html
- Behringer's product page and quick start guide: https://www.behringer.com/en/products/0704-AAQ
