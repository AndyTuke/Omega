# Omega RD-6: design document

A close clone of the Behringer RD-6, itself after the Roland TR-606 (1981). **State: first version built 2026-12-27, waiting for the owner's ears and eyes.** It loads in Omega Rack ([../rack/design.md](../rack/design.md)).

## Sources

Read privately, never committed (the repository is public): Roland's TR-606 service notes of 1981 (circuit and adjustments) and owner's manual, and Behringer's RD-6 quick start guide. The panel follows the owner's picture, `docs/reference/queue/rd-6.png` (local). What is below is what we worked out from them.

## Sound

No recordings are played: every voice is its circuit's arithmetic, in volts, up to the output (`omega-core/Audio/DrumCircuit.h`, `Rd6Voices.h`).

Checked on 2026-12-31 against the owner's recordings of two TR-606s (`tools/recordings/compare-rd6.py`; measured only). Lengths and notes sit among them: bass drum, snare, toms and closed hat close, and a plain cymbal 40 dB down in 858 ms against 782 and 897. The other cymbal recordings are treated and disagree with each other, and the open hat's length is the tempo's, so nothing was changed.

| Voice | How it is made | Values |
|---|---|---|
| Bass drum | two ringing filters knocked together | 60 Hz dying in 38 ms, 129 Hz in 8.4 ms (time constants) |
| Snare | a ringing filter whose note falls, plus gated noise | about 300 Hz to 205; noise above 2.7 kHz |
| Low tom | the same, less of a fall, over a low rumble of noise | 174 Hz to 132 |
| High tom | the same circuit; its bend never quite opens | 206 Hz |
| Cymbal, hi-hats | six square waves that never stop, through two filters, gated | 245, 306, 365, 415, 437, 619 Hz; filters at 3454 and 7117 Hz |
| Clap | Behringer's addition, no circuit known | shared with the RD-78 (`omega-core/Audio/Clap.h`), by ear |

- **The gate is the character.** The original has no amplifier that opens and closes for the metal and the noise: a transistor holds the envelope to ground and lets go only on the sound's dips. So a sound is cut out of the envelope, not turned up and down by it, and it turns grainy as it dies (`Chopper`).
- **Open hi-hat:** rings for half a beat, or until a closed hit. On the original the clock fills a capacitor that shuts it, so it is longer at slow tempos. Half a beat is our estimate.
- **A hit** charges and knocks what is already ringing, as in the circuit, so nothing clicks or is cut off (`D:\Dev\lessons\audio.md`, A1 and A14).
- **ACCENT** is one level for the whole step: it raises the trigger from 3.8 V to between 4.1 and 14.2 V. By MIDI, velocities up to 100 go from soft to plain, and over it from plain to accented.
- **Level knobs** load each other as the original's mixer does.
- **DISTORTION** is Behringer's addition, a pedal after the mix; the same one as the Mini Pops 7's (`omega-core/Audio/PedalDistortion.h`).
- **Separate outputs (plugin only, 2027-01-02, owner):** one for each sound. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Panel

1500 x 640 like every instrument. The case is the Mini Pops 7's in other colours: `omega-core/UI/StepBoxPanel.h` has what both share, `Rd6Print` only what differs. The "omega" mark is where the maker's logo is.

- Sockets: SYNC IN, SYNC OUT, LT and HT TRIGGER OUT, PHONES.
- SELECT chooses whether place 6 of the INSTRUMENT knob is the cymbal or the clap. Both play, whatever it is at.
- Mode: PATTERN PLAY, PATTERN WRITE; TRACK WRITE and TRACK PLAY: songs, exactly as on the Mini Pops 7 ([its design](../minipops7/design.md)), one for each place of the INSTRUMENT knob (8).
- TAP records a hit when writing, and is STEP RESET when playing.
- 32 patterns, I-1 to II-16. The original comes empty; the first eight of ours are beats to start from.

## Stages

| Stage | Work | State |
|---|---|---|
| 1 | Research, this document | done 2026-12-27 |
| 2 | Voices, sequencer, pedal, with tests | done 2026-12-27 |
| 3 | Panel, saving, presets | done 2026-12-27 |
| 4 | Rack slot, checks | done 2026-12-27 |

## Decisions for the owner

1. A name for the shared copies (docs/design-naming.md).
