# Omega RD-8: design document

A close clone of the Behringer RD-8, itself after the Roland TR-808 (1980). **State: first version built 2026-12-27, waiting for the owner's ears and eyes.** It loads in Omega Rack ([../rack/design.md](../rack/design.md)).

## Sources

Read privately, never committed (the repository is public): Roland's TR-808 service notes (circuit, adjustments and a table of what every voice should measure) and Behringer's RD-8 guide. The panel follows the owner's picture, `docs/reference/queue/rd-8.png` (local). What is below is what we worked out from them.

## Sound

Every voice is its circuit's arithmetic, in volts, up to the output (`omega-core/Audio/DrumCircuit.h`, `Rd8Voices.h`). Compared on 2026-12-31 with recordings of two TR-808s (`tools/recordings/compare-rd8.py`; the recordings are Andy's and stay on the PC): at both ends of the knobs the toms, congas, hats, cymbal and bass drum were 1 to 3 dB off per octave. Two values were changed to suit both machines: the claves ring half as long, and the snare's rattle lasts a quarter longer. A real tom starts up to a quarter high when accented and hardly at all when plain, and so does ours. The engine's tests hold each one to the makers' table: volts plain and accented, note, and time to a tenth.

| Voice | How it is made | Note or time |
|---|---|---|
| Bass drum | one ringing filter; a transistor starts it at over twice its note, and its own output fed back is DECAY | 56 Hz, 300 ms at the middle |
| Snare | two ringing filters that TONE crosses between, plus noise cut out of an envelope (SNAPPY) | 173 and 336 Hz |
| Toms | one ringing filter whose note is higher while it swings far, over a low rumble of noise | 90, 135, 185 Hz |
| Congas | the same filters with smaller capacitors and no rumble | 185, 280, 400 Hz |
| Rim shot | two ringing filters cut out of a very short envelope | 452 Hz and 1.8 kHz |
| Claves | the higher of those two alone, ringing longer | 2.5 kHz |
| Hand clap | noise round 1 kHz, three quick teeth and a longer one, over a fading echo | 100 ms |
| Maracas | the top of the noise, swelling for a moment | 30 ms |
| Cowbell | two of the six square waves through one filter | 540 and 800 Hz |
| Cymbal, hi-hats | the six square waves that never stop, through filters and gates | 205 to 800 Hz; cymbal in three layers |

- **The gate is the character**, as on the RD-6: a sound is cut out of its envelope, not turned up and down by it (`Chopper`).
- **Two hits never click:** a hit charges and knocks what is already ringing, as in the circuit (`D:\Dev\lessons\audio.md`, A1 and A14).
- **ACCENT** is a row of the pattern. A plain hit's trigger is 4 V, an accented one up to 14 V by the ACCENT strip's LEVEL. By MIDI, velocities up to 100 go from soft to plain, and over it from plain to accented.
- **A strip's switch** (tom or conga, and so on) fades the voice out and brings it back as the other instrument.
- **Knobs the original has not got** (bass TUNING, clap OFFSET, the hats' TONE) sound like the original at the orange dot, which is where they start.
- **SEND** puts a drum through the wave designer and a 12 dB filter, as Behringer's manual has it (`omega-core/Audio/SendSection.h`).
- **Separate outputs (plugin only, 2027-01-02, owner):** one for each sound. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Panel

1500 x 640 like every instrument. The keys, the red number and the wheel are the shared `omega-core/UI/DesignerPanel.h`, which the RD-9 uses too; the engine behind them is the shared `omega-core/Audio/DesignerEngine.h`. No sockets: the original's are at the back.

- Step keys choose patterns, write steps, or after SETTINGS do what is printed over them: FILTER, POLY (each drum its own length), RAND, PROB, FLAM, RPT and the step length. Keys 1 to 12 are rhythms and 13 to 16 the bank's fills.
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
