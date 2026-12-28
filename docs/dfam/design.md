# DFAM: design document

The living design for this product; **kept current as the product is built** (owner rule). Written in Omega's own words from the Moog DFAM manual (linked from [../reference/README.md](../reference/README.md)). Working title: see the owner ruling in [../design-plugin-family.md](../design-plugin-family.md).

## Status

| Area | State |
|---|---|
| Engine | Built and unit-tested 2026-12-22: `omega-dfam/Source/Audio/DfamEngine`, wired through the patch bay, 2x oversampled, VST3 + CLAP. Not yet heard by the owner, nor checked by the `dsp-steward` |
| Shared parts it needed | `LadderFilter`, `AdEnvelope`, `TransportClock` in omega-core; `SynthProcessor` (oversampling, MIDI split, cables, presets) and `PanelEditor` (the panel shell) |
| Panel | Built 2026-12-22 from the manual's picture, same look as the Labyrinth: `Source/UI/DfamEditor` |
| Presets | The ten patch sheets, rebuilt from their notes (see Decisions) |
| Product name, folder, plugin code | Decided: Omega plus the reference instrument's name, an unofficial fan project (owner, 2026-12-22); folder `omega-dfam`, code `Odfa` |

## Behaviour

- **Sources.** Two oscillators, each triangle or square (switch). A hard-sync switch restarts oscillator 2 each time oscillator 1 wraps. Oscillator 1 frequency-modulates oscillator 2 linearly; the amount is the 1>2 FM AMOUNT knob plus the jack. Noise is white; the EXT AUDIO jack replaces it (it is normalled to the noise), so any signal can be run through the filter and amplifier. Both frequency knobs span ten octaves (8 Hz to 8.2 kHz).
- **Mixer.** Three level knobs (VCO 1, NOISE / EXT, VCO 2) and a NOISE LEVEL CV jack that adds to the noise knob. The sum is soft-clipped, so high levels give the warm crunch the manual mentions.
- **Filter.** A 24 dB per octave transistor-ladder filter (`omega-core/Audio/LadderFilter.h`, after Huovilainen), low-pass or high-pass by switch. Resonance self-oscillates above about three o'clock in low-pass. The VCF EG amount is bipolar (centre none, up to six octaves); the NOISE / VCF MOD knob scales whatever is at the VCF MOD jack (noise until a cable replaces it), up to three octaves. The VCF MOD jack is the only CV into the cutoff, as on the hardware.
- **Envelopes.** Three decay envelopes (VCO, VCF, VCA) with 1 ms attack; the VCA one has a FAST (1 ms) or SLOW (100 ms) attack switch. Decay is the knob's time multiplied by 2 per 2 V at the DECAY jack, and by 1 to 1.3 with the velocity (a harder hit rings a little longer). The three EG outputs are 0 to 8 V.
- **VCO EG.** One envelope bends both oscillators' pitch; each has its own bipolar amount (up to five octaves).
- **Sequencer.** Eight steps. Each step has a PITCH knob (-5 to +5 V, 1 V per octave) and a VELOCITY knob (0 to 5 V; the lowest setting is silent: the hit is skipped). The SEQ PITCH MOD switch sends the pitch to both oscillators, to neither, or to oscillator 2 only. RUN / STOP, ADVANCE and TRIGGER buttons work while stopped. Starting from stopped always begins on step 1.
- **Clock and tempo.** TEMPO is 0.7 to 700 steps a second (0.7 to 700 Hz), 1 V per octave at the TEMPO jack. The ADV/CLOCK jack replaces the internal clock; the RUN/STOP jack overrides the button (high is running). Beyond the hardware, the plugin has HOST SYNC (on by default: steps follow the host's tempo and position, with STEPS / BEAT choosing 1, 2, 4 or 8 per beat) and follows MIDI clock, start and stop when present. Synced, the sequencer is locked to the timeline: whenever the transport starts, loops or jumps (or STEPS / BEAT changes) it moves to the step it would have reached playing from the song's start (step = pulse number mod length, pulse 0 at position 0), via `TimelineLock`. Not when a cable drives its clock jack or MIDI clock is running; then it counts pulses as the hardware does.
- **MIDI.** A note-on transposes both oscillators from middle C and fires one trigger. This is an addition: the hardware has no MIDI.
- **Trigger and velocity.** The TRIGGER input is normalled to the sequencer clock; a rising edge starts all three envelopes. The VELOCITY input is normalled to the sequencer's velocity and sets the envelopes' peak (0 to 5 V is 0 to full). The TRIGGER output pulses for 1 ms.

## The patch bay

24 jacks, laid out as on the original (three columns by eight rows, right-hand side):

| | Column 1 | Column 2 | Column 3 |
|---|---|---|---|
| 1 | TRIGGER in | VCA CV in | **VCA out** |
| 2 | VELOCITY in | VCA DECAY in | **VCA EG out** |
| 3 | EXT AUDIO in | VCF DECAY in | **VCF EG out** |
| 4 | NOISE LEVEL in | VCO DECAY in | **VCO EG out** |
| 5 | VCF MOD in | VCO 1 CV in | **VCO 1 out** |
| 6 | 1>2 FM AMT in | VCO 2 CV in | **VCO 2 out** |
| 7 | TEMPO in | RUN/STOP in | ADV/CLOCK in |
| 8 | **TRIGGER out** | **VELOCITY out** | **PITCH out** |

Normalling: TRIGGER from the sequencer clock, VELOCITY from the step's velocity, EXT AUDIO and VCF MOD from the noise. Hidden outputs (no jack) carry the clock, the noise and the step velocity so the normalling is plain patch-bay wiring. Everything else reads 0 V uncabled.

## Decisions

| Date | Decision | Why |
|---|---|---|
| 2026-12-21 | Called by the Moog name for now | Personal use, not for release (owner); superseded 2026-12-22: the repo is public as an unofficial fan project and keeps the name (owner) |
| 2026-12-22 | Built second, overnight, with Mother-32 and Subharmonicon | Owner: "build those in the same style as the Labyrinth" |
| 2026-12-22 | Signals on the patch bay are volts, as on the hardware: audio about +/-5 V, envelopes 0 to 8 V, triggers 0 to 5 V | A cable then carries the same thing it would on the real jacks, so patches written for the original behave |
| 2026-12-22 | The VCO tuning range is 8 Hz to 8.2 kHz and a 1 V CV is one octave | The manual gives a ten-octave range, not the endpoints |
| 2026-12-22 | EG amounts are +/-5 octaves (VCO), +/-6 octaves (VCF); the VCF MOD amount is up to 3 octaves | The manual does not give ranges; chosen so that kick and filter-sweep patches work |
| 2026-12-22 | Velocity lengthens decay by up to 30% | "Higher velocity lengthens decay slightly" |
| 2026-12-22 | The factory presets are rebuilt from the patch sheets' printed notes and the manual's text, because the cable drawings could not be read as data; knob positions are chosen to match each note | Names and notes survive; exact positions are a starting point to tweak |
| 2026-12-22 | HOST SYNC is on by default, as in the Labyrinth | Owner: the VST should sync to the host when loaded |
| 2026-12-22 | The mixer saturates with the shared soft clip and the ladder's own saturation does the rest | No public circuit data; kept simple and tuned by ear |
| 2026-12-22 | Host-synced sequencers lock to the timeline: step from the song position on every transport start, loop or jump | Owner: the sequencers should lock into the timeline where possible. Only the play position is set; continuous play still steps pulse by pulse |
| 2026-12-24 | The ladder's resonance is corrected above a fifth of the engine rate, by a fit measured on our own filter | The published fit rings there, beyond hearing, at everyday resonance; before that a wrong coefficient made the wide-open filter stick at a constant level |
| 2026-12-24 | Knobs glide over about 5 ms, except the sequencer's step knobs | The host sends a moving knob once per block, which crackled; a hit takes its step's velocity at one instant, so that must not lag |
| 2026-12-24 | A weaker hit while the last one still rings glides down to its level over the attack time | Dropping there at once clicked |
| 2026-12-24 | The sound is centred (anything below about 3 Hz removed) just before the amplifier; the jacks before it are not | The DFAM's own sound is already centred; an off-centre signal patched into EXT AUDIO would thump on each hit |
| 2026-12-24 | The VCO waveform and VCF mode switches crossfade over about 5 ms | They jumped to a different signal mid-wave, which clicked |
| 2026-12-24 | Loading a preset fades the old sound out, changes everything at once, and fades the new one in, about 5 ms each way | The new settings landed one by one on a sounding note, which clicked |
| 2026-12-24 | Each envelope's corners are rounded by two 0.2 ms stages (`CornerRounder`), as the capacitors on an analogue synth's control lines do; SMOOTH on the panel switches it off, for comparing | A note over a sounding one clicked at -31 dB, now -48 dB. The envelope is rounded rather than the VCA, so audio patched into its jack is untouched. The switch goes once Andy has chosen |
| 2026-12-24 | The panel follows the real one's look: FREQUENCY and TEMPO knobs have ringed scales, small knobs none, and ADVANCE is a big black button | Owner asked for photographic panels and sent a photo (docs/design-ui-family.md, "Photographic parts") |
| 2026-12-28 | The ladder's cutoff stops at 20 kHz, and its high-pass lets the top through at full strength | Measured: opened past hearing it got up to 6 dB louder, and the high-pass was 3 to 8 dB short of highs, both more so at low sample rates |
| 2026-12-28 | Noise is as loud at every sample rate | One new value per sample spread it 3.4 dB thinner at 96 kHz than at 44.1; each value is now held longer at high rates. Nothing changes at 44.1 or 48 kHz |

## Not modelled

Component tolerance and drift, the headphone output, and the original's power-supply behaviour.
