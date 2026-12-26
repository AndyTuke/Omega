# Omega LmDrum: design document

A close clone of the Behringer LM DRUM, itself after the Linn LM-2 LinnDrum (1982). The living design for this product; kept current as it is built. **State: voices, stereo mixer and sequencer built 2026-12-26 and passing their tests on Linux. The owner finds the sounds good for now. No panel yet, so no plugin to load.** It loads in Omega Rack from its first plugin ([../rack/design.md](../rack/design.md)).

Circuit facts are read from the schematics in Linn's own service notes and compared with the LinnDrum driver in MAME, which agrees. What is worked out rather than printed, and what is judged by ear, is marked. The drawings, makers' manuals, photos and the contents of the original's memory chips stay out of this public repository.

## The circuit in one paragraph

Nothing is synthesised: every drum is a recording in memory chips. A counter steps through the bytes at the speed of its own oscillator, and an 8-bit converter turns each byte into a voltage and holds it until the next. No filter smooths the staircase, so a drum tuned down is both lower and rougher, and most of the machine's bright, crisp character is that staircase. What analogue circuitry there is comes after: a filter that closes behind each hit on the bass, toms and congas, an amplifier that shapes the hi-hat, and the mixer.

## Voices

Three separate sound circuits. Each hit restarts its counter from the first byte; the sound stops when the memory ends.

| Circuit | Drums | Memory | Clock |
|---|---|---|---|
| Eight counters sharing one converter in turn | bass, cabasa, tambourine, cowbell, claps | 4096 bytes each | one trimmer inside the machine for all eight, 35 kHz as published |
| | hi-hat (closed and open are one recording) | 16384 | |
| | ride, crash | 32768 each | |
| One counter | snare, sidestick | 4096 each | SNARE tuning knob and a CV jack |
| One counter | three toms (one recording) and two congas (another) | 8192 each | five tuning knobs and a CV jack |

So ten drums can sound at once, and **these cut each other off, as on the original**: snare and sidestick, all toms and congas, the two hi-hats.

- **Converter:** AM6070, 8-bit with the mu = 255 companding law: a sign, eight chords, sixteen steps. Quiet sounds are stored finely, so the hiss follows the sound. About 5 V at full scale.
- **Tuned clocks:** about 8 to 80 kHz for 0 to 5 V, close to a straight line (from the oscillator chip's data sheet; the graph is approximate). The knob is amplified by 1.64, the CV jack adds to it volt for volt, and diodes hold the sum inside 0 to 5 V.
- **Sample and hold:** each of the eight shared drums has a holding capacitor connected for about 0.9 microseconds a round. Worked out from the parts, not measured: with 2700 pF (tambourine, cabasa, claps, cowbell) it gets 40 % of the way to each new value, with 1000 pF (bass, ride, crash) 75 %, with 330 pF (hi-hat) all of it. The first group is therefore duller than its recording.
- **Closing filter:** a CEM3320, four stages, no resonance, on the bass and on the toms and congas. It rests nearly shut (about 1.4 kHz for the bass, 660 Hz for the toms), each hit throws it wide open for 5.6 ms and it closes again with a 100 ms time constant, taking the converter's hiss with it. The tom sheet prints 100k for the part that opens it, but the service notes' own timing needs 10k, as on the bass sheet; 10k is used.
- **Hi-hat:** an amplifier following a 1 uF capacitor. It empties through 1M for the open hat (1 s) and through the HI-HAT DECAY knob for the closed one (10 to 100 ms). A closed hit cuts the open one because they share the counter.
- **Loudness:** the original has two levels for most drums (soft is -12 dB), three for the snare (about -10 and -22 to -28 dB) and one for claps and cowbell. Ours follows velocity squared, which passes close to all of these.
- **Pan:** a 10k slider between the two sides with its wiper to ground, after 5.6k to each. In the middle both sides are equal; at an end the far side is silent and the near one 2.2 dB up.
- **Mixer:** each drum meets a fixed resistor before its slider (none for bass, snare, sidestick, toms and congas; 2.4k claps; 5.1k hi-hat, crash and cowbell; 10k ride, cabasa and tambourine), so cymbals and small percussion sit lower with every slider up. Every slider at the top gives 0.88, 0.44, 0.28 and 0.17.
- **Top end:** 15.9 kHz at the mix output and at the jacks of the shared drums; nothing else.

## Our own recordings

The original's sounds are copyright and are not copied, sampled or stored here. Ours are made in code from how each drum vibrates (its modes, its rattle, the blow), at the original's lengths and in its 8-bit format, once when the first engine is made (`LmDrumRecordings.cpp`). They are the part to judge by ear: the circuit around them is known, these are our own guess at a dry early-eighties studio kit.

## In the code

| Part | Where |
|---|---|
| The companding law | `omega-core/Audio/MuLaw.h` |
| A counter and its converter's staircase; the fade when a sound is cut | `omega-core/Audio/SteppedSample.h`, meant for the BMX too |
| The diagram's arithmetic, one function per circuit | `LmDrumCircuit.h` |
| The recordings | `LmDrumRecordings.cpp` |
| Knobs; voices, routing, mixer, jacks | `LmDrumParams.h`; `LmDrumEngine.cpp` |
| Starting beats, and the rules for a step | `LmDrumPatterns.h` |
| Host parameters, MIDI, saving | `LmDrumProcessor.cpp`, tested but in no plugin until there is a panel |

Two deliberate differences from the original: the engine smooths each stair's edge between its own samples, which only hides the engine's sample rate (the stairs' own overtones remain), and a sound that is cut off fades in 2 ms instead of clicking.

**Jacks:** a trigger for each of the 16 sounds, SNARE CV, TOM CV and SYNC IN; an output for each of the 15 sliders (the hi-hats share one), MIX L, MIX R and CLOCK.

**MIDI notes** (Behringer's): 36 bass, 40 snare, 37 sidestick, 42 closed hat, 46 open hat, 50, 47 and 45 toms, 51 ride, 49 crash, 69 cabasa, 54 tambourine, 63 and 64 congas, 56 cowbell, 39 claps. The nearest General MIDI neighbours work too.

## Sequencer

The family's shared `DrumSequencer` played by the shared `DrumPlayer` (both also in the Mini Pops 7). 32 patterns, A-1 to B-16, of 1 to 64 steps; a new pattern waits for the end of the one playing.

- **Two strengths:** a step is off, soft or loud for each drum. Soft is the original's -12 dB.
- **Swing:** 50 % (straight) to 75 %, holding back every second step. The original has swing too; the range is ours. Triplet patterns have none. The CLOCK jack stays straight.
- **Recording:** with RECORD on, drums played by MIDI while it runs go onto the nearest step, counting the swing, as soft or loud by velocity (below 96 is soft). A hit played just ahead of its step does not sound twice.
- **One drum per counter on a step:** adding a snare takes a sidestick off the same step, and so on for the hi-hats and for the toms and congas, since only one could sound.
- **Click:** a 1 ms pulse on each beat, in the mix only, with its own level. Off to start with.
- **In time with:** a clock in SYNC IN, else MIDI clock, else the host's song position, else its own TEMPO (20 to 240).
- **Starting patterns:** 14 beats and 2 fills of our own, one style each; the second bank is empty. Patterns are saved with the project.

Left for the panel, since each is a button gesture: step and note repeat, autofill, random, mute and solo, erase and copy. Songs wait, as on the Mini Pops 7: patterns follow the DAW first.

## Behringer's panel, for the later stages

From its quick start guide. 64 steps.

- **Left:** 16 pads, some with a second sound under SHIFT; tempo 20 to 240 and TAP; REC, STOP, PLAY; pattern, song and step modes; pattern length and quantise; mute and solo; step repeat, note repeat, autofill, random; a small display.
- **Right:** a tuning row (snare, three toms, two congas, hi-hat decay); 16 pan sliders over 16 level sliders, the last for the metronome click; a wave designer (attack, sustain, send); an analogue filter (cutoff, resonance, high-pass switch, on).
- **Back:** 16 voice outputs, main left and right, phones, three trigger outputs, sync in and out, MIDI, USB, recording input, filter CV.
- Its several bass, snare, ride, cabasa and tambourine pads are softer or other versions of one drum.

## Decisions

- **Recordings are our own, made in code** (Claude, 2026-12-26, provisional): it is the only choice that is safe in a public repository and ships with sound. The owner may change it.
- **Shared counters cut each other**, as on the original. Behringer's version may not; its guide does not say.
- **The internal clock trimmer is a knob** (DRUM CLOCK, 15 to 60 kHz): on the original it needs a screwdriver, and it is the only tuning the bass and cymbals have.
- **Slider start positions** are our own balance, chosen from measurements.

- **Stereo** (owner, 2026-12-26): each drum has its pan, and omega-core and Omega Rack carry stereo instruments.

## Decisions for the owner

1. Our own recordings are good for now (owner, 2026-12-26). To settle later: the owner will find original sounds to compare them with, and may then want changes, or a way to load samples. The answer covers the BMX as well.

## Stages

| Stage | Work | State |
|---|---|---|
| 1 | Research, then this document in full | done 2026-12-26 |
| 2 | Voices, played by MIDI and jacks, with tests | built 2026-12-26, good for now (owner) |
| 3 | Sequencer (the shared `DrumSequencer.h`), swing, recording, factory patterns, host sync, the click, stereo | built 2026-12-26 |
| 4 | Wave designer, analogue filter, repeats, autofill, panel, rack slot, presets, manual | |

The panel is 1500 x 640 like every instrument, following Behringer's layout with no maker's logo.

## Sources

- LinnDrum service notes, with schematics: <https://archive.org/details/synthmanual-linndrum-service-notes>
- MAME's LinnDrum driver: <https://github.com/mamedev/mame/blob/master/src/mame/linn/linndrum.cpp>
- An overview of the machine, with its sample rates: <https://www.morphoice.com/linndrum>
- Behringer LM DRUM quick start guide, from Behringer's site
