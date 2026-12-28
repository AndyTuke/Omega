# Subharmonicon: design document

The living design for this product; **kept current as the product is built** (owner rule). Written in Omega's own words from the Moog Subharmonicon manual (linked from [../reference/README.md](../reference/README.md)). Working title: see the owner ruling in [../design-plugin-family.md](../design-plugin-family.md).

## Status

| Area | State |
|---|---|
| Engine | Built and unit-tested 2026-12-22: `omega-subharmonicon/Source/Audio/SubharmoniconEngine`, wired through the patch bay, 2x oversampled, VST3 + CLAP. Not yet heard by the owner, nor checked by the `dsp-steward` |
| Shared parts | `SubDivider` (undertone oscillators), `TuningQuantizer` (12/8 notes, equal or just), `LadderFilter`, `AdEnvelope`, `TransportClock`, `SynthProcessor`, `PanelEditor` in omega-core |
| Panel | Built 2026-12-22 from the manual's picture, same look as the Labyrinth: `Source/UI/SubharmoniconEditor` |
| Presets | The ten patch sheets, rebuilt from their notes (see Decisions) |
| Product name, folder, plugin code | Decided: Omega plus the reference instrument's name, an unofficial fan project (owner, 2026-12-22); folder `omega-subharmonicon`, code `Osub` |

## Behaviour

- **Oscillators.** Two oscillators, each tuned across four octaves (C4 at 262 Hz to C8 at 4186 Hz). The WAVE switch has three positions: all square; the oscillator square with saw subharmonics, where the first sub's saw is wired in as pulse-width modulation of the oscillator; all saw. A cable in the PWM jack replaces the internal modulation and also sets the width of the subs.
- **Subharmonics.** Each oscillator has SUB 1 and SUB 2, each a divider from 1 to 16: an undertone at exactly 1/N of the oscillator's frequency, locked to its cycle (`omega-core/Audio/SubDivider.h`). A new division takes effect at the oscillator's next cycle start, so the sub never jumps mid-cycle. The SUB jack adds a CV (5 V moves the division across its whole range).
- **Mixer.** Six levels (each oscillator and its two subs) into a soft clip: all up gives warm distortion, moderate levels stay clean.
- **Filter.** The 24 dB per octave ladder low-pass (`LadderFilter`), 20 Hz to 20 kHz, self-oscillating at high resonance. The VCF EG amount is bipolar (centre none, up to five octaves); the CUTOFF jack takes 1 V per octave.
- **Envelopes.** Two attack-decay envelopes (VCF, VCA). Attack 1 ms to 10 s, decay 5 ms to 10 s. A trigger runs attack then decay; a gate holds at the peak until it ends. An envelope in its attack ignores new triggers (`AdEnvelope::setIgnoreTriggersDuringAttack`). The EG outputs are 0 to 8 V; the VCA jack adds to the VCA EG.
- **Rhythm generators.** Four dividers of the base clock, 1 to 16; the knob fully clockwise is 1 (the knob stores 17 minus the division, and the host's parameter list reads "/n"). Each has two buttons choosing which sequencer(s) it clocks. A sequencer steps on the OR of its generators' pulses (XOR optional: pulses that coincide cancel). The RHYTHM jack moves the knob's choice.
- **Sequencers.** Two four-step sequencers; each step knob is bipolar. SEQ 1 and SEQ 2 each have three ASSIGN buttons: OSC (the step sets the oscillator's pitch, +/-5, 2 or 1 octaves by SEQ OCT), SUB 1 and SUB 2 (the step shifts that sub's division by up to 8). QUANTIZE snaps the pitch to off, 12-ET, 8-ET, 12-JI or 8-JI (the eight-note ones are the major scale; the just ones use the five-limit ratios). The SEQ outputs carry the quantized pitch.
- **Transport.** PLAY starts and stops the clock and rhythm generators. RESET returns both sequencers to step 1 and restarts the dividers; the next clock pulse plays step 1. Holding RESET (or a gate in the jack) keeps them on step 1 while the envelopes keep firing; NEXT while it is held still steps. NEXT steps both sequencers at once and does not fire the envelopes. TRIGGER: with EG on it is a trigger, with EG off a gate; with EG held it does nothing (the envelopes are already held open).
- **EG button.** Off (the sequencer steps do not fire the envelopes), On, or Held (both envelopes held open: a drone). Click steps through the three; the light blinks when held.
- **Clock.** TEMPO 0.333 to 50 Hz (20 to 3000 BPM at one pulse per beat). A cable in CLOCK replaces it; MIDI clock overrides both. Beyond the hardware, HOST SYNC (on by default) follows the host's tempo and position, CLOCKS / BEAT choosing how many base pulses make a beat (1, 2, 4 or 8; 4 matches MIDI clock). Synced, the rhythm generators and both sequencers are locked to the timeline: whenever the transport starts, loops or jumps (or CLOCKS / BEAT changes) the dividers and steps are set to where they would be had they run from the song's start (pulse 0 at position 0). Each sequencer's step count comes from its assigned divisions by inclusion-exclusion over their common multiples (OR, or XOR with each k-way overlap weighted by (-2)^(k-1)), so a jump deep into a song costs nothing extra. Rhythm divisions changed by CV are taken at their current value. Not when a cable drives CLOCK or MIDI clock is running.
- **MIDI.** A note-on transposes both oscillators from C4 and holds a gate (the envelopes open while the key is held). MIDI clock, start, continue and stop follow the transport.

## The patch bay

32 points, as on the original: 16 cabled inputs, 15 outputs, and MIDI IN, which is the host's MIDI rather than a cable (drawn as a jack, labelled "host").

| | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---|---|---|---|
| 1 | VCO 1 in | VCO 1 SUB in | VCO 1 PWM in | **VCA out** |
| 2 | **VCO 1 out** | **VCO 1 SUB 1 out** | **VCO 1 SUB 2 out** | VCA in |
| 3 | VCO 2 in | VCO 2 SUB in | VCO 2 PWM in | **VCA EG out** |
| 4 | **VCO 2 out** | **VCO 2 SUB 1 out** | **VCO 2 SUB 2 out** | CUTOFF in |
| 5 | PLAY in | RESET in | TRIGGER in | **VCF EG out** |
| 6 | RHYTHM 1 in | RHYTHM 2 in | RHYTHM 3 in | RHYTHM 4 in |
| 7 | **SEQ 1 out** | **SEQ 1 CLK out** | **SEQ 2 out** | **SEQ 2 CLK out** |
| 8 | MIDI IN (host) | CLOCK in | **CLOCK out** | **TRIGGER out** |

Normalling: the VCO 1 input also drives VCO 2 until a cable is in VCO 2's. Every other input reads 0 V uncabled. The TRIGGER out is the combined trigger bus (sequencer steps with EG on, the button, the jack and held MIDI notes).

## Decisions

| Date | Decision | Why |
|---|---|---|
| 2026-12-21 | Called by the Moog name for now | Personal use, not for release (owner); superseded 2026-12-22: the repo is public as an unofficial fan project and keeps the name (owner) |
| 2026-12-22 | Built third in the overnight run | Owner: "build those in the same style as the Labyrinth" |
| 2026-12-22 | Subs are counted from the oscillator's cycle, with PolyBLEP edges, rather than free-running | An integer undertone must stay exactly locked; a divider on the analogue oscillator's cycle is how the hardware does it |
| 2026-12-22 | 8-ET and 8-JI mean the major scale's notes | "8-note" tunings; the manual gives the just ratios C D E F G A B as 1/1, 9/8, 5/4, 4/3, 3/2, 5/3, 15/8 |
| 2026-12-22 | A step knob moves a sub's division by up to 8 | The manual says the steps modify the integers but not by how much |
| 2026-12-22 | Two sequencers' defaults are a major-triad-ish pattern and a lower line, and the default rhythms are 2, 3, 4 and 5 | So the first sound is musical rather than a unison |
| 2026-12-22 | The factory presets are rebuilt from the sheets' notes and the manual's text, not the drawings | The cable drawings could not be read as data; names and notes survive |
| 2026-12-22 | HOST SYNC is on by default | As the Labyrinth: the plugin follows the host when loaded |
| 2026-12-22 | PLAY, NEXT are press-parameters; RESET and TRIGGER are held parameters | RESET's hold behaviour and TRIGGER's gate behaviour need the level, not just the edge |
| 2026-12-22 | Host-synced sequencers lock to the timeline: step from the song position on every transport start, loop or jump | Owner: the sequencers should lock into the timeline where possible. Only the play position is set; continuous play still steps pulse by pulse |
| 2026-12-24 | The ladder's resonance is corrected above a fifth of the engine rate, by a fit measured on our own filter | The published fit rings there, beyond hearing, at everyday resonance; before that a wrong coefficient made the wide-open filter stick at a constant level |
| 2026-12-24 | Knobs glide over about 5 ms, except the dividers and step knobs | The host sends a moving knob once per block, which crackled; a gliding divider would pass through the numbers in between |
| 2026-12-24 | The sound is centred (anything below about 3 Hz removed) just before the amplifier; the jacks before it are not | With a voltage patched into a PWM jack the square waves sit far off centre, and each note then thumped |
| 2026-12-24 | The waveform switches crossfade over about 5 ms | They jumped to a different signal mid-wave, which clicked |
| 2026-12-24 | Loading a preset fades the old sound out, changes everything at once, and fades the new one in, about 5 ms each way | The new settings landed one by one on a sounding note, which clicked |
| 2026-12-24 | All Notes Off and All Sound Off release every held key, and so does the host stopping and restarting audio | A note-off lost on the way left the note hanging |
| 2026-12-24 | Each envelope's corners are rounded by two 0.2 ms stages (`CornerRounder`), as the capacitors on an analogue synth's control lines do; SMOOTH on the panel switches it off, for comparing | A note over a sounding one clicked at -30 dB, now -47 dB. The envelope is rounded rather than the VCA, so audio patched into its jack is untouched. The switch goes once Andy has chosen |
| 2026-12-24 | The panel follows the real one's look: the buttons are grey keys with their names on them, step knobs have plain marks, and the frequency, rhythm, tempo, attack and decay knobs have ringed scales | Owner asked for photographic panels and sent a photo (docs/design-ui-family.md, "Photographic parts") |
| 2026-12-28 | The ladder's cutoff stops at 20 kHz, and its high-pass lets the top through at full strength | Measured: opened past hearing it got up to 6 dB louder, and the high-pass was 3 to 8 dB short of highs, both more so at low sample rates |

## Not modelled

SysEx parameters beyond the XOR switch and drift, fine tune (+/-50 cents), the MIDI CC map for oscillator and envelope parameters (the host's own parameter automation does this), and component tolerances.
