# Omega RD-78: design document

A close clone of the Behringer RD-78, itself after the Roland CR-78 (1978). **State: first version built 2026-12-27, waiting for the owner's ears and eyes.** It loads in Omega Rack ([../rack/design.md](../rack/design.md)).

## Sources

Read privately, never committed (the repository is public): Roland's CR-78 service notes of 1979 (circuit, the table each voice is adjusted to, the rhythms in music notation) and owner's manual, and Behringer's RD-78 quick start guide. The panel follows the owner's picture, `docs/reference/queue/rd-78.png` (local). What is below is what we worked out from them.

## Sound

No recordings: every voice is made from its circuit's values. "Length" is the time to a tenth of the level, as the makers measure it; a time constant is that divided by 2.3.

| Voice | How it is made | Values |
|---|---|---|
| Bass drum | one-transistor ringing filter | 62.5 Hz, 100 ms |
| Low conga, low bongo, high bongo | the same | 208 Hz 150 ms, 400 Hz 40 ms, 600 Hz 40 ms |
| Snare | the same, plus noise above about 6 kHz | 340 Hz 60 ms; noise 60 ms |
| Rimshot, claves | a coil and capacitor struck by a pulse | 1480 Hz 5 ms, 2630 Hz 18 ms |
| Hi-hat, cymbal, maracas | the shared noise, each with its own envelope, through one shared coil at 9.1 kHz | 60, 350, 20 ms; the cymbal has a fast and a slow part |
| Tambourine | noise through its own coil | 220 ms; the coil's value is not given, so 8 kHz is by ear |
| Guiro | clicks into a coil at 6.1 kHz | short: 125 clicks a second; long: 77 |
| Cowbell | two oscillators always running, gated, through a 1.1 kHz coil | 800 and 555 Hz, 60 ms |
| Metallic beat | three square waves always running, gated, through a 5.6 kHz coil | 6170, 5620 and 4080 Hz, 50 ms |
| Clap | Behringer's addition, no circuit known | three quick bursts of noise and a tail, by ear |

- A hit adds to a ring still sounding and tops up an envelope, as in the circuit, so nothing clicks or is cut off (`D:\Dev\lessons\audio.md`, A1 and A14).
- **BALANCE** goes from the bass drum to the hi-hat, cymbal and maracas; both are full in the middle.
- **ACCENT** opens the amplifier everything goes through, for a moment, so it lifts what is still ringing too. **FADE IN** and **FADE OUT** work the same amplifier.
- **Separate outputs (plugin only, 2027-01-02, owner):** one for each sound. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Rhythms

34, read from the notation: 17 keys with an A and a B. Each is one bar. In RHYTHM mode, as on the original:

- the metallic beat plays along with the cymbal and hi-hat; with both muted it plays eighths;
- the tambourine and the guiro keep one rhythm of their own whatever the preset. The manual does not say which, so ours are made up: tambourine on 2 and 4 with a pick-up, guiro long on 1 and 3 and short on 2 and 4. Both knobs start at 0, as sliders one adds.

## Variations

The last of every 2, 4, 8, 12 or 16 bars (AUTO), or the bar after MANUAL is pressed, plays something else: RHYTHM (the B of an A, or the A of a B), BREAK (silence), FILL IN 1 to 7 (read from the notation), ROLLING high bongo or snare. In a song the bars count from its start, so a variation always falls in the same place.

Fills have steps of their own size (triplets over sixteenths). They are timed from the place within the step that is playing, so the pattern's clock, whichever it is, never changes speed: `omega-rd78/Source/Sequencer/VariationBar.h`.

## Panel

1500 x 640 like every instrument. Three sockets only: SYNC IN, SYNC OUT, PHONES. The "omega" mark is where the maker's logo is. The lower half (step keys, SCALE, note bars, BAR row, CLEAR, START / STOP, PATTERN, TAP) works as the Mini Pops 7's: one shared part, `omega-core/UI/StepKeyPanel.h`, on the shared `Plugin/RhythmBoxProcessor.h`.

- Mode: RHYTHM, PATTERN PLAY, PATTERN WRITE; TRACK WRITE and TRACK PLAY: songs, exactly as on the Mini Pops 7 ([its design](../minipops7/design.md)), one for each place of the INSTRUMENT knob (12).
- The grey FUNCTION key is the Waltz in RHYTHM mode, so muting is a right-click on a step key, in RHYTHM and PATTERN PLAY; what is printed in red under each key is what it mutes, and its light blinks while it does.
- The PATTERN key swaps the A and B rhythms in RHYTHM mode. The red CLEAR key is MANUAL (a variation in the next bar) unless a pattern is being written.
- Muting silences what the rhythm or pattern plays, not notes played by hand or MIDI.
- 32 patterns of the user's own, I-1 to II-16.

## Stages

| Stage | Work | State |
|---|---|---|
| 1 | Research, this document | done 2026-12-27 |
| 2 | Voices, rhythms, variations and fades, with tests | done 2026-12-27 |
| 3 | Panel, saving, presets | done 2026-12-27 |
| 4 | Rack slot, checks | done 2026-12-27 |

## Decisions for the owner

1. A name for the shared copies (docs/design-naming.md).
