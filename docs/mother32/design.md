# Mother-32: design document

The living design for this product; **kept current as the product is built** (owner rule). Written in Omega's own words from the Moog Mother-32 manual (linked from [../reference/README.md](../reference/README.md)). Working title: see the owner ruling in [../design-plugin-family.md](../design-plugin-family.md).

## Status

| Area | State |
|---|---|
| Engine | Built and unit-tested 2026-12-22: `omega-mother32/Source/Audio/Mother32Engine`, wired through the patch bay, 2x oversampled, VST3 + CLAP. Not yet heard by the owner, nor checked by the `dsp-steward` |
| Sequencer | `Source/Sequencer/Mother32Sequencer`: 64 patterns of up to 32 steps, plus the panel's button logic, both JUCE-free and tested. Patterns are saved with the project |
| Panel | Built from the manual's picture, same look as the Labyrinth: `Source/UI/Mother32Editor` |
| Presets | The nine patch sheets, rebuilt from their names (see Decisions) |
| Product name, folder, plugin code | Decided: Omega plus the reference instrument's name, an unofficial fan project (owner, 2026-12-22); folder `omega-mother32`, code `Omot` |

## Behaviour

- **Oscillator.** One oscillator with a saw and a pulse output (width 2% to 98%); the VCO WAVE switch chooses which goes to the mixer. FREQUENCY tunes plus or minus one octave about the note played. VCO 1V/OCT takes the keyboard voltage by default (KB out); VCO LIN FM is a linear FM input. VCO MOD moves pitch or pulse width, from the LFO or the envelope (the VCO MOD jack replaces the envelope as the source).
- **Mixer.** MIX crossfades MIX 1 (the oscillator) against MIX 2 (noise by default, or an external signal on EXT AUDIO). MIX CV adds to the knob.
- **Filter.** The ladder (`omega-core/Audio/LadderFilter.h`), 24 dB per octave, low-pass or high-pass by VCF MODE; resonance self-oscillates near the top of the knob in low-pass mode. The cutoff takes the LFO or the envelope with a bipolar polarity switch, plus the VCF CUTOFF jack at 1 V per octave.
- **Envelope and VCA.** An attack-decay envelope (`AdEnvelope`), 0 to 8 V on the EG jack. SUSTAIN holds it at the peak while the gate is high. VCA MODE chooses the envelope or always on; the VCA CV jack replaces the envelope.
- **LFO.** Triangle or square, 0.1 to 350 Hz, with a light that follows it. The LFO RATE jack adds CV.
- **Voltage-controlled mixer and utilities.** VC MIX crossfades its two inputs by a knob plus the VC MIX CTRL jack. MULT copies one input to two outputs. ASSIGN carries one of sixteen things (accent, clock, divided clocks, step ramps, a step random, step 1 trigger, and the live MIDI velocity, pressure, bend and CC 1, 2, 4, 7); the real instrument picks with a MIDI program change, the plugin with the ASSIGN OUT button.
- **Sequencer.** Up to 32 steps in 4 pages of 8; 64 patterns, in 8 banks of 8. Per step: note, rest, accent, glide, gate length (1 to 8 eighths of a step, 8 being a tie into the next step), ratchet (1 to 4). Swing is global. The TEMPO knob sets 40 to 750 BPM of 16th-note steps; the TEMPO jack takes a CV (speed) or a clock (one pulse per step) by the TEMPO JACK setting. RUN/STOP and RESET and HOLD have jacks too. HOLD repeats the current step.
- **Panel logic.** STEP mode: a step button toggles that step on or off and selects it for the edit buttons (NOTE, GATE, RATCHET, GLIDE, ACCENT, REST). KB mode: the keyboard plays the synth; with SHIFT + RUN/STOP recording, notes are written one step at a time. PAGE 1 to 4 choose which eight steps the step buttons address. SET END then a step button ends the pattern there. PATTERN then a step button selects a pattern; SHIFT + PATTERN then a step button picks the bank. SHIFT + RESET arms accent for recorded notes. The panel logic is `SequencerPanel`, with no audio in it.
- **Clock.** HOST SYNC (on by default) follows the host's tempo and position, STEPS / BEAT choosing steps per quarter note; MIDI clock overrides both and start/stop follow the transport. Synced, the sequencer is locked to the timeline: whenever the transport starts, loops or jumps (or STEPS / BEAT changes) it moves to the step it would have reached playing from the song's start (step = pulse number mod the pattern's length; the /2 and /4 ASSIGN clocks stay on the beat too, pulse 0 at position 0), via `TimelineLock`. Not when a cable drives its clock jack or MIDI clock is running; then it counts pulses as the hardware does.
- **MIDI.** Notes play the keyboard voltage and gate (last note priority); velocity, pressure, bend and CC are readable from the ASSIGN jack.

## The patch bay

32 points as on the original: 18 cabled inputs, 14 outputs, and MIDI IN, which is the host's MIDI (drawn as a jack, labelled "host").

| | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---|---|---|---|
| 1 | EXT AUDIO in | MIX CV in | VCA CV in | **VCA out** |
| 2 | **NOISE out** | VCF CUTOFF in | VCF RES in | **VCF out** |
| 3 | VCO 1V/OCT in | VCO LIN FM in | **VCO SAW out** | **VCO PULSE out** |
| 4 | VCO MOD in | LFO RATE in | **LFO TRI out** | **LFO SQ out** |
| 5 | MIX 1 in | MIX 2 in | VC MIX CTRL in | **VC MIX out** |
| 6 | MULT in | **MULT 1 out** | **MULT 2 out** | **ASSIGN out** |
| 7 | GATE in | **EG out** | **KB out** | **GATE out** |
| 8 | TEMPO in | RUN/STOP in | RESET in | HOLD in |

Normalling: EXT AUDIO is fed by NOISE; VCA CV by EG; VCO 1V/OCT by KB; VCO MOD by EG; MIX 2 by +5 V (MIX 1 reads 0 V uncabled).

## Decisions

| Date | Decision | Why |
|---|---|---|
| 2026-12-21 | Called by the Moog name for now | Personal use, not for release (owner); superseded 2026-12-22: the repo is public as an unofficial fan project and keeps the name (owner) |
| 2026-12-22 | Built fourth in the overnight run | Owner: "build those in the same style as the Labyrinth" |
| 2026-12-22 | The sequencer's pattern data and button logic are separate from the audio | So both are tested without sound and a pattern can be stored byte for byte in the project |
| 2026-12-22 | The panel's buttons are press-parameters; SHIFT and HOLD are held parameters | The shifted function needs the level of SHIFT at the moment of the press |
| 2026-12-22 | The selected step's note, gate, ratchet, glide, accent and rest sit in a strip under the step buttons | The real instrument edits these with the keyboard and the small buttons; a plugin without a keyboard needs direct controls |
| 2026-12-22 | ASSIGN OUT, TEMPO JACK, HOST SYNC, STEPS / BEAT and SWING are extra controls | The real instrument sets the first by MIDI program change and has no host |
| 2026-12-22 | The nine presets are rebuilt from the patch sheets' names | The sheets are drawings without notes; the sounds follow the usual technique for each name |
| 2026-12-22 | HOST SYNC is on by default | As the Labyrinth: the plugin follows the host when loaded |
| 2026-12-22 | Host-synced sequencers lock to the timeline: step from the song position on every transport start, loop or jump | Owner: the sequencers should lock into the timeline where possible. Only the play position is set; continuous play still steps pulse by pulse |
| 2026-12-24 | The ladder's resonance is corrected above a fifth of the engine rate, by a fit measured on our own filter | The published fit rings there, beyond hearing, at everyday resonance; before that a wrong coefficient made the wide-open filter stick at a constant level |
| 2026-12-24 | Knobs glide over about 5 ms | The host sends a moving knob once per block, which crackled |
| 2026-12-24 | The sound is centred (anything below about 3 Hz removed) just before the amplifier; the jacks before it are not | A narrow pulse sits far off centre, so each note opened and closed with a thump. Loud narrow pulses still lean a little to one side after the output stage saturates; removing that later would not soften the start of a note |
| 2026-12-24 | The VCO waveform, VCF mode and VCA mode switches crossfade over about 5 ms | They jumped to a different signal mid-wave, which clicked |
| 2026-12-24 | Loading a preset fades the old sound out, changes everything at once, and fades the new one in, about 5 ms each way | The new settings landed one by one on a sounding note, which clicked |
| 2026-12-24 | All Notes Off and All Sound Off release every held key, and so does the host stopping and restarting audio | A note-off lost on the way left the note hanging |
| 2026-12-24 | Each envelope's corners are rounded by two 0.2 ms stages (`CornerRounder`), as the capacitors on an analogue synth's control lines do; SMOOTH on the panel switches it off, for comparing | A note over a sounding one clicked at -30 dB, now -47 dB. The envelope is rounded rather than the VCA, so audio patched into its jack is untouched. The switch goes once Andy has chosen |
| 2026-12-24 | The panel follows the real one's look: the buttons are grey rubber keys, KB and STEP shaped as arrows, and FREQUENCY, PULSE WIDTH, TEMPO and LFO RATE have ringed scales | Owner asked for photographic panels and sent a photo (docs/design-ui-family.md, "Photographic parts") |
| 2026-12-28 | The ladder's cutoff stops at 20 kHz, and its high-pass lets the top through at full strength | Measured: opened past hearing it got up to 6 dB louder, and the high-pass was 3 to 8 dB short of highs, both more so at low sample rates |
| 2026-12-28 | Noise is as loud at every sample rate | One new value per sample spread it 3.4 dB thinner at 96 kHz than at 44.1; each value is now held longer at high rates. Nothing changes at 44.1 or 48 kHz |

## Not modelled

- The keyboard's own hardware (the plugin has MIDI notes in), the MIDI program change, MIDI channel setting and the hardware's calibration.
- Analogue drift and component tolerance in the oscillator and filter.
- Patterns are not part of the factory presets: they keep whatever pattern is loaded.
