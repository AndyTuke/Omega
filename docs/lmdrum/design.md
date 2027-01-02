# Omega LmDrum: design document

A close clone of the Behringer LM DRUM, itself after the Linn LM-2 LinnDrum (1982). The living design for this product; kept current as it is built. **State: the first complete version was built 2026-12-26: voices, stereo mixer, sequencer, panel, wave designer, filter, repeats, rack slot and presets. Built and tested on Windows. The panel was redrawn from the owner's picture the same day. The owner finds the sounds good for now; the new panel waits for a look-over.** It loads in Omega Rack ([../rack/design.md](../rack/design.md)).

Circuit facts are read from the schematics in Linn's own service notes and compared with the LinnDrum driver in MAME, which agrees. What is worked out rather than printed, and what is judged by ear, is marked. The drawings, makers' manuals, photos and the contents of the original's memory chips stay out of this public repository.

## The circuit in one paragraph

Nothing is synthesised: every drum is a recording in memory chips. A counter steps through the bytes at the speed of its own oscillator, and an 8-bit converter turns each byte into a voltage and holds it until the next. No filter smooths the staircase, so a drum tuned down is both lower and rougher, and most of the machine's bright, crisp character is that staircase. What analogue circuitry there is comes after: a filter that closes behind each hit on the bass, toms and congas, an amplifier that shapes the hi-hat, and the mixer.

## Voices

Three separate sound circuits. Each hit restarts its counter from the first byte; the sound stops when the memory ends.

| Circuit | Drums | Memory | Clock |
|---|---|---|---|
| Eight counters sharing one converter in turn | bass, cabasa, tambourine, cowbell, claps | 4096 bytes each | one trimmer inside the machine for all eight, 35 kHz as published; ours starts at 26.5, where the lengths of recordings of the original put it |
| | hi-hat (closed and open are one recording) | 16384 | |
| | ride, crash | 32768 each | |
| One counter | snare, sidestick | 4096 each | SNARE tuning knob and a CV jack |
| One counter | three toms (one recording) and two congas (another) | 8192 each | five tuning knobs and a CV jack |

So ten drums can sound at once, and **these cut each other off, as on the original**: snare and sidestick, all toms and congas, the two hi-hats.

- **Converter:** AM6070, 8-bit with the mu = 255 companding law: a sign, eight chords, sixteen steps. Quiet sounds are stored finely, so the hiss follows the sound. About 5 V at full scale.
- **Checked against recordings of the original (2026-12-27)**, for pitch over time, length and the share of sound in each band; the recordings themselves are not used or kept. The toms fall by half their pitch over a tenth of a second, the congas are an octave apart, the cowbell is one note near 510 Hz and the cymbals last over a second.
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
| Host parameters, MIDI, saving | `LmDrumProcessor.cpp` |
| Panel, its print, its screen; presets | `LmDrumEditor.cpp`, `LmDrumPrint.cpp`, on the shared `UI/DrumPanel.h` and `UI/DrumScreen.h`; `LmDrumFactoryPresets.h` |

Two deliberate differences from the original: the engine smooths each stair's edge between its own samples, which only hides the engine's sample rate (the stairs' own overtones remain), and a sound that is cut off fades in 2 ms instead of clicking.

**Jacks:** the engine still has a trigger for each of the 16 sounds, SNARE CV, TOM CV, FILTER CV and SYNC IN, an output for each of the 15 sliders (the hi-hats share one), MIX L, MIX R and CLOCK, and its tests use them. Nothing on the panel or in the rack reaches them (owner, 2026-12-26: only what the picture shows).

**MIDI notes** (Behringer's): 36 bass, 40 snare, 37 sidestick, 42 closed hat, 46 open hat, 50, 47 and 45 toms, 51 ride, 49 crash, 69 cabasa, 54 tambourine, 63 and 64 congas, 56 cowbell, 39 claps. The nearest General MIDI neighbours work too.

- **Separate outputs (plugin only, 2027-01-02, owner):** one for each of the mixer's channels; what goes through the wave designer and filter stays in the mix. Off unless the bar above the panel says OUTPUTS: SEPARATE. How it works: [design-plugin-family.md](../design-plugin-family.md), "Separate outputs".

## Sequencer

The family's shared `DrumSequencer` played by the shared `DrumPlayer` (both also in the Mini Pops 7). 32 patterns, A-1 to B-16, of 1 to 64 steps; a new pattern waits for the end of the one playing.

- **Two strengths:** a step is off, soft or loud for each drum. Soft is the original's -12 dB.
- **Swing:** 50 % (straight) to 75 %, holding back every second step. The original has swing too; the range is ours. Triplet patterns have none. The CLOCK jack stays straight.
- **Recording:** with RECORD on, drums played by MIDI while it runs go onto the nearest step, counting the swing, as soft or loud by velocity (below 96 is soft). A hit played just ahead of its step does not sound twice.
- **One drum per counter on a step:** adding a snare takes a sidestick off the same step, and so on for the hi-hats and for the toms and congas, since only one could sound.
- **Click:** a 1 ms pulse on each beat, in the mix only, with its own level. Off to start with: MENU, CLICK.
- **In time with:** a clock in SYNC IN, else MIDI clock, else the host's song position, else its own TEMPO (20 to 240).
- **Starting patterns:** 14 beats and 2 fills of our own, one style each; the second bank is empty. Patterns are saved with the project.
- **Mute and solo** stop a drum from being struck at all, from the pattern, MIDI or pads, so its jack is silent too and it cuts nothing it shares a counter with. What is already sounding rings out.
- **TRIGGER** is held. With STEP REPEAT (1, 2, 4, 8) the last so many steps go round and round, and the pattern carries on from where it would have been. With NOTE REPEAT (1, 2, 4, 8) the chosen drum plays so many times a step, on the swing. With both off it plays the chosen drum once.
- **AUTOFILL** plays a run from the snare down the toms, over the pattern's own bass drum, from the next step to the end of the bar, then a crash on the next one. Every fill is different. It changes nothing in the pattern.
- **RANDOM** writes new steps for the chosen drum (right-click: every drum), on the places that drum is likely to play.

The maker's guide names these functions but does not say what most of them do in detail; what is here is ours.

## Wave designer and filter

Both work on the drums sent there with SEND, together, after their sliders and pans, and in stereo. The rest go straight to the mix. The voice jacks come before both.

- **Wave designer** (`omega-core/Audio/TransientShaper.h`): ATTACK makes the start of a hit up to 15 dB harder or softer, SUSTAIN what rings after it up to 24 dB longer or shorter, whatever its level. In the middle neither does anything. One gain for both sides, so nothing moves across.
- **Filter:** the family's four-stage ladder, low pass or high pass, 30 Hz to 18 kHz. The guide does not say how steep Behringer's is.

## Panel

Laid out from the owner's picture of Behringer's machine (docs/reference/queue/lmdrum.png, on his PC only): the same keys, knobs and sliders in the same places, orange print on charcoal, black keys in frames that light up. Places are measured on the picture (`LmDrumPrint.h`); the panel is wider for its height, so places spread out while parts keep their shape. No sockets, as the picture has none.

- **Pads** do one of three things (PATT, STEP, PADS): choose a pattern, put the chosen drum on a step, or play the drum printed by them. Left-click is a loud hit, right-click a soft one. Lights: orange loud, darker soft, white what is playing.
- **In PADS** the numbers are the original's strengths: 1 and 2 are soft and loud; the snare's 1, 2 and 3 are -22 dB, -12 dB and full (a pattern keeps 1 as soft). PERCUSSION lit, the upper row plays what is printed over it.
- **The screen** shows sixteen steps of every drum, and they can be clicked. The arrows move a mark over the steps and drums, YES and NO make the hit there stronger or weaker, and the wheel chooses the pattern.
- **MENU** holds what the panel has no key for: swing, step length, click, FOLLOW (the page turns with the playing step) and CLOCK, the original's inside trimmer for every drum with no TUNE knob. **SAMP** has the chosen drum's own settings. There the arrows choose, and the wheel or NO and YES change.
- **VOICE SELECT keys** choose a drum, or while MUTE, SOLO or SEND is lit, do that. The hi-hat's goes between closed and open. A muted drum's key stays red.
- **COPY**, then a pad, puts this pattern there (BANK first for the other sixteen); a right-click puts the last one copied here, from another open LmDrum too.
- **USB** lit follows the DAW. MIDI clock is followed whenever it comes, so MIDI has nothing to switch.
- **Pan sliders** have left at the top. The click has a pan of its own.
- **SONG** (2026-12-31): 16 songs of parts, each a pattern and how often it plays, up to 250 bars. The screen shows SONG, PLAY, PART, PATT and TIMES; a pad puts its pattern in after the part shown; ERASE takes the part out. The maker's songs have slots with repeats in the same way; its three ways to end a song (stop, loop, hold) and its set list are not here: ours goes round.
- **On the panel but doing nothing yet**, each saying so in the status bar: SYNC and DUMP (no sockets), and INPUT with its REC light (sampling).

## Decisions

- **Recordings are our own, made in code** (Claude, 2026-12-26, provisional): it is the only choice that is safe in a public repository and ships with sound. The owner may change it.
- **Shared counters cut each other**, as on the original. Behringer's version may not; its guide does not say.
- **The internal clock trimmer is a knob** (CLOCK in the MENU, 15 to 60 kHz): on the original it needs a screwdriver, and it is the only tuning the bass and cymbals have.
- **Slider start positions** are our own balance, chosen from measurements.

- **The panel looks like its picture, with no sockets** (owner, 2026-12-26). The cable settings went with them.
- **Stereo** (owner, 2026-12-26): each drum has its pan, and omega-core and Omega Rack carry stereo instruments.

## Decisions for the owner

1. Our own recordings are good for now (owner, 2026-12-26). To settle later: the owner will find original sounds to compare them with, and may then want changes, or a way to load samples. The answer covers the BMX as well.
2. The name other people get. Now "Omega LmDrum", after Behringer's; the Mini Pops 7 got a name of its own.

## Stages

| Stage | Work | State |
|---|---|---|
| 1 | Research, then this document in full | done 2026-12-26 |
| 2 | Voices, played by MIDI and jacks, with tests | built 2026-12-26, good for now (owner) |
| 3 | Sequencer (the shared `DrumSequencer.h`), swing, recording, factory patterns, host sync, the click, stereo | built 2026-12-26 |
| 4 | Panel, wave designer, filter, repeats, autofill, mute and solo, rack slot, presets | built 2026-12-26; panel redrawn from the picture the same day |
| 5 | The owner's look-over; a manual; songs, with the Mini Pops 7's | manual written 2026-12-30 |

## Sources

- LinnDrum service notes, with schematics: <https://archive.org/details/synthmanual-linndrum-service-notes>
- MAME's LinnDrum driver: <https://github.com/mamedev/mame/blob/master/src/mame/linn/linndrum.cpp>
- An overview of the machine, with its sample rates: <https://www.morphoice.com/linndrum>
- Behringer LM DRUM quick start guide, from Behringer's site
