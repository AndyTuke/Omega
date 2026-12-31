# Labyrinth: design document

The living design for this product: behaviour, structure and decisions. **Kept current as the product is built** (owner rule): any change to behaviour, parameters, jacks, structure or a decision updates this file in the same batch of work. Written from the owner's manual and panel image in [../reference/](../reference/README.md), in Omega's own words; the code is written from this, not from the manual. Working title: see the owner ruling in [../design-plugin-family.md](../design-plugin-family.md).

## Status

| Area | State |
|---|---|
| Behaviour brief and wiring (below) | Written 2026-12-21; wiring checked against the manual's signal-flow figure |
| Patch bay in omega-core | Built and unit-tested 2026-12-21: `omega-core/Modulation/PatchBay.h`, `EdgeDetector.h` (design in [../design-plugin-family.md](../design-plugin-family.md)). Not yet used by an engine or checked by the `dsp-steward` |
| Quantiser and clocks in omega-core | Built and unit-tested 2026-12-21: `omega-core/Sequencer/Quantizer.h` (16 scales), `Clock.h` (internal clock, host-synced clock, divider). Oscillators, noise, envelope and VCA: not started |
| Sound blocks in omega-core | Built and unit-tested 2026-12-21 (`omega-core/Audio`): oscillator, noise, decay envelope, state-variable filter, wavefolder, soft clip, VCA, smoother |
| Engine and plugin shell | First playable build 2026-12-21: `omega-labyrinth/Source/Audio/LabyrinthEngine`, wired through the patch bay, 2x oversampled, VST3 + CLAP. Driven by the sequencers; 19 cable parameters; knob, order and button parameters |
| Sequencers | Built and unit-tested 2026-12-21: `Source/Sequencer/GenerativeSequencer` (bit store, write and play heads, CORRUPT, chain, buffer, saved state) wired into the engine with internal or host clock. Not yet heard, nor checked by the `dsp-steward` |
| Editor | Built 2026-12-21: panel in the original's sections, LED buttons, sequencer lights, drag-to-patch cables that hang and swing (`Source/UI/LabyrinthEditor`, shared controls in `omega-core/UI`). Not yet used in a host by the owner |
| Product name, folder, plugin code | Decided: Omega plus the reference instrument's name, an unofficial fan project (owner, 2026-12-22); folder `omega-labyrinth`, code `Olab` |

## Decisions

| Date | Decision | Why |
|---|---|---|
| 2026-12-21 | Called by the Moog name for now | Personal use, not for release (owner); superseded 2026-12-22: the repo is public as an unofficial fan project and keeps the name (owner) |
| 2026-12-21 | Labyrinth is built first | Owner |
| 2026-12-21 | Cables are one APVTS choice parameter per input | Saves, restores and automates with no extra persistence code |
| 2026-12-21 | Random voltages and the generator state are saved with the project | A project must reload exactly as left |
| 2026-12-21 | Series feeds leave each path before its VCA; the trigger button joins the sequencer triggers ahead of the `TRIGGER` jack | Read from the signal-flow figure (pages 58 and 59) |
| 2026-12-21 | Scale notes the manual does not list are assumed: Pentatonic is major pentatonic, Diminished 6th is the whole-half octatonic scale, Hang Drum is natural minor | Manual names them without notes; change in `Quantizer.h` if the hardware differs |
| 2026-12-21 | A clock is a 0 / +5 V square wave (half the period high); a stopped clock is 0 V | A clock is just another signal in the patch bay |
| 2026-12-21 | Virtual analogue, oversampled; no tolerance modelling | Audio-rate patching makes aliasing the main risk |
| 2026-12-21 | A silent step holds the previous CV rather than dropping to 0 V | A pitch that jumps to 0 V between notes would glide the filter and pitch wrongly; the hardware holds its sample |
| 2026-12-21 | Momentary panel buttons (advance, clear, buffer and so on) are bool parameters acted on at the rising edge | Keeps them automatable and out of any extra messaging path; the generic editor needs an off-then-on toggle per press until the real panel exists |
| 2026-12-21 | The temporary automatic trigger and the keyboard pitch of the VCO are removed | The sequencers now drive the sound; a MIDI note sets the quantiser root and, only when stopped, fires one trigger |
| 2026-12-21 | Patching is drag from any jack to a jack of the other kind; the cable hangs between them as a rope that swings and settles; dragging a plug off an input lifts the cable, right-click unplugs, clicking an input lists its sources (including the 0 V and +5 V rails) | Owner: "drag from one patch point to another and a cable should hang between them, swing and move like a real cable" |
| 2026-12-21 | The panel imitates the look of the original as closely as is practical (black panel, walnut cheeks, chrome-capped knobs, coloured push buttons, chrome jacks, printed labels above controls), without the original maker's logo; Omega's own mark takes its place | Owner request; personal use only, and the family rule against copied artwork applies again before any release or sharing. 2026-12-23: kept now the repo is public (owner); to revisit before Omega is shared more widely |
| 2026-12-21 | Each cable has its own colour, red by default, chosen from the input's right-click menu and saved in the plugin state (not a parameter) | Owner |
| 2026-12-21 | Host-visible knob values read as percentages (amounts, levels), Hz or kHz, ms or s, and steps per second, at most one decimal; typing a value with its unit works | Owner: the DAW showed seven decimals |
| 2026-12-21 | The panel is drawn at one reference size (1500 x 668) and scaled as a whole; modes are LED buttons (scale, host steps cycle on click or scroll) | Family UI rules; owner's LED-button preference |
| 2026-12-21 | The editor never touches the engine: it changes parameters (knobs, buttons, one cable parameter per input) and reads the sequencer lights from atomic words the audio thread publishes each block | Keeps the audio and message threads apart |
| 2026-12-21 | A MIDI note sets the quantiser root, which moves the scale rather than transposing the CV | The quantiser snaps to the nearest note of the scale built on the root; a CV already in the scale stays where it is |
| 2026-12-21 | The VCW is modelled as two rounded folds that then saturate (`Source/Audio/VcwFolder.h`), anti-aliased by the first-order antiderivative method (`omega-core/Audio/AntiderivativeShaper.h`) | Moog's description of the hardware folder: a diode-transistor hybrid that folds twice then saturates, with no hard corners; the antiderivative method cuts aliasing far more cheaply than more oversampling |
| 2026-12-21 | RESONANCE stops at 93% of the filter's range and the filter's two states saturate softly (headroom 1.5) | The original's 2-pole filter has restrained resonance and does not self-oscillate; saturation keeps a hot, resonant filter warm instead of harsh |
| 2026-12-21 | Both oscillators drift slowly by up to 3 cents, each on its own path; on by default, switched by the DRIFT button | Analogue oscillators never sit perfectly still; independent drift is a large part of the "alive" sound |
| 2026-12-21 | The ORDER switch's click target covers its printed position names, and it also responds to drag and the mouse wheel | Owner reported the switch had stopped working; the most likely cause was a target smaller than it looked |
| 2026-12-21 | Presets are XML files (`.omegapreset`) in `Documents\Omega\Presets\<product>`, chosen from a bar at the top of the panel; Init is the plugin's default state | Owner; a plain folder can be backed up and shared by hand |
| 2026-12-21 | HOST SYNC is on by default in the plugin (VST3 and CLAP); the engine's own default stays off for the tests | Owner: the plugin should follow the DAW's tempo when loaded |
| 2026-12-21 | The manual's twelve example patches ship as read-only factory presets (`Source/Plugin/LabyrinthFactoryPresets.h`), listed under "Factory" in the preset menu, each applied on top of Init | Owner. Knob positions were measured from the manual's drawings by script, so they are close rather than exact; positions at the very ends of travel snap to exactly 0 or 1, so a fully clockwise SEQ AMT tracks 1 V/oct |
| 2026-12-21 | Where a drawing shows a sequencer with no bits lit and CORRUPT at zero (THE OOZE, TWINKLE TOES SEQ2), that sequencer keeps the factory pattern; where the manual names no scale the preset uses Init's (Major); A SIMPLE START's bits follow the manual's text, not its drawing, where they differ | Otherwise those patches would be silent; the text is the more deliberate source |
| 2026-12-22 | Host-synced sequencers lock to the timeline: step from the song position on every transport start, loop or jump | Owner: the sequencers should lock into the timeline where possible. Only the play position is set; continuous play still steps pulse by pulse |
| 2026-12-24 | A weaker hit while the last one still rings glides down to its level in about 0.3 ms | Dropping there at once clicked |
| 2026-12-24 | The sound is centred (anything below about 3 Hz removed) just before the amplifier; the jacks before it are not | BIAS pushes the fold off centre, and each hit then thumped |
| 2026-12-24 | ORDER dips the output for about 5 ms each way and rewires while it is silent | The two paths swap places, so there is no pair of signals to crossfade; rewiring mid-wave clicked |
| 2026-12-24 | Loading a preset fades the old sound out, changes everything at once, and fades the new one in, about 5 ms each way | The new settings landed one by one on a sounding note, which clicked |
| 2026-12-24 | Each envelope's corners are rounded by two 0.2 ms stages (`CornerRounder`), as the capacitors on an analogue synth's control lines do; the rise takes 1 ms, was 0.3. SMOOTH on the panel switches it off, for comparing | A note over a sounding one clicked at -19 dB, now -52 dB. The envelope is rounded rather than the VCA, so audio patched into its jack is untouched. The switch goes once Andy has chosen |
| 2026-12-24 | SEQ1's steps into the fold amount are rounded the same way | A step folded the wave differently in one sample, which clicked: -17 dB, now -42 dB |
| 2026-12-24 | The panel follows the real one's look: the two FREQUENCY knobs and TEMPO have ringed scales, and the bit lights are red | Owner asked for photographic panels and sent a photo (docs/design-ui-family.md, "Photographic parts") |
| 2026-12-28 | Noise is as loud at every sample rate | One new value per sample spread it 3.4 dB thinner at 96 kHz than at 44.1; each value is now held longer at high rates. Nothing changes at 44.1 or 48 kHz |

## Behaviour

### What it is

A sound engine with two parallel voice paths, driven by two generative bit sequencers, with a 32-point patch bay. Everything is monophonic per path; there are no presets on the hardware (the panel, the cables and the sequencer contents are the patch).

### Signal flow

```
VCO (sine) ──────┐
MOD VCO (tri) ───┼─► MIXER (saturates) ─┬─► VCW (wavefolder) ─► VCA ─┐
RING MOD ────────┤                      │                            ├─► BLEND ─► VOLUME ─► out
NOISE (toned) ───┘                      └─► VCF (state variable) ─► VCA ─┘
```

- **VCO**: sine, about 20 Hz to 5 kHz. **MOD VCO**: triangle, low frequency up to about 1.3 kHz, usable as an LFO. Each has a bipolar EG1 amount and a sequencer amount (VCO from SEQ1, MOD VCO from SEQ2; fully clockwise is "QTZ", the quantised sequence). MOD VCO frequency-modulates the VCO through **thru-zero FM**, which keeps the VCO's pitch centre fixed at any depth. **RING MOD** is VCO times MOD VCO.
- **MIXER**: channels VCO, RING MOD, MOD VCO, NOISE. Each channel is clean up to the 12 o'clock position and saturates above it. NOISE has a tone control (low to high).
- **VCW**: wavefolder with FOLD (clean to heavy), BIAS (a DC offset before folding: positive or negative gives asymmetric folds, so even or odd harmonics), an EG1/CV amount (bipolar; attenuverts an external CV when one is patched) and a SEQ1 amount.
- **VCF**: 2-pole state-variable filter, cutoff about 20 Hz to 20 kHz, resonance up to near self-oscillation, FILTER MODE morphing low-pass to band-pass. Resonance does not thin the bass. Cutoff has an EG1/CV amount and a SEQ2 amount.
- **ORDER switch**: `PARALLEL` (both paths take the mixer), `VCW→VCF` (the filter takes the folder's output), `VCF→VCW` (the folder takes the filter's output). BLEND crossfades the two path outputs (VCW at one end, VCF at the other) and has a CV input that sums with the knob.
- **VCAs**: one per path, both controlled by EG2 unless a cable is in the VCA CV jacks. **VOLUME** sets the main output and the `VCA` jack.
- **Envelopes**: EG1 and EG2 are decay-only (no attack), decay about 10 ms to over 5 s. EG1 is a modulation source (the four bipolar EG1 amounts); EG2 drives both VCAs. **EG TRIG MIX** blends which sequencer's triggers fire them: fully left only SEQ1 at full velocity, fully right only SEQ2, centre equal; in between, one stream is louder than the other.
- **UTILITY MIX**: two inputs, one output. Input 1 has a level knob and is normalled to RING MOD; input 2 is added at unity. DC-coupled, so it passes audio or CV.

### Sequencers

Two identical 8-bit sequencers, SEQ1 and SEQ2. Each step is a bit (on or off); an on bit also stores a voltage.

- **Heads**: a play head (green LED) and a write head (red LED) that normally sit together. The write head can be offset from the play head: a right-click on BIT SHIFT moves it on by one step. When the play head reaches an on bit it fires that sequencer's trigger.
- **Clock**: internal (TEMPO), replaced by MIDI clock when it is present (reverts after 5 s of silence), replaced again by a cable in CLOCK 1 or CLOCK 2. CLOCK 2 is normalled to CLOCK 1's input. In the plugin the host transport takes the MIDI clock's place.
- **BIT FLIP**: flips the bit under the write head. Turning a bit on stores a fresh random voltage between −5 V and +5 V. A click is remembered until the next step; while stopped it acts at once. Holding the button while running flips every bit it passes, so on bits go off and off bits come on with new voltages.
- **LENGTH**: each press shortens by one step, 8 down to 1, then back to 8. **BIT SHIFT**: rotates the sequence one bit right inside its length. **RESET**: back to step 1 (write offset kept). **ADVANCE**: one step, only while stopped. **RUN/STOP**: starts and stops both without resetting.
- **CHAIN SEQ**: joins both into one 16-step sequence; the play heads can then be offset from each other (SEQ2 BIT SHIFT moves SEQ2's play head, SEQ2 BIT SHIFT + RESET snaps it back).
- **CORRUPT** (one per sequencer): from fully left to 12 o'clock, the chance that the stored voltage at the write head is replaced by a new random one rises from 0 to about 25%; above 12 o'clock voltage changes rise to about 50% and the bit itself starts flipping, up to about 50% fully right. So pitches drift first, rhythm second.
- **CV RANGE** (one per sequencer): attenuates the stored voltages before the quantiser (fully left leaves just the root note, fully right the full 10 octaves).
- **Quantiser**: 16 modes: unquantised, chromatic, major, pentatonic, melodic minor, harmonic minor, diminished 6th, whole tone, Hirajoshi, 7sus4, major 7th, major 13th, minor 7th, minor 11th, hang drum tuning and minor thirds. A MIDI note-on transposes the root while a scale is active. Default is major.
- **BUFFER**: one snapshot slot for both sequencers (bits, quantiser mode, write offsets, lengths, chain mode); hold to save, tap to recall. Both sequencers' contents together with the cables are what a user would call a patch.
- **Outputs** per sequencer: CV (post range knob, post quantiser; bipolar, or 0 to +5 V with the unipolar global setting) and TRIG (a +5 V pulse).
- **Global settings** (hold at start-up on the hardware): RESET jack resets only, or resets and recalls the buffer; CV outputs bipolar or unipolar. These become two ordinary plugin settings. Built 2026-12-21: RESET RECALLS (a RESET jack pulse also recalls the BUFFER; the RESET button never does) and CV 0 TO +5.

### Patch bay: 20 inputs, 12 outputs

Four columns by eight rows, read down each column on the panel.

| | Column 1 | Column 2 | Column 3 | Column 4 |
|---|---|---|---|---|
| 1 | **in** VCO 1V/OCT | **in** M VCO SYNC | **in** M VCO 1V/OCT | **out** VCA |
| 2 | **in** BLEND | **out** M VCO | **out** NOISE | **out** MIXER |
| 3 | **in** VCW IN | **in** FOLD | **in** VCW VCA CV | **out** EG1 |
| 4 | **in** VCF IN | **in** CUTOFF | **in** VCF VCA CV | **out** EG2 |
| 5 | **in** U MIX 1 (RING) | **in** U MIX 2 | **out** U MIX 1+2 | **in** EG2 TRIG |
| 6 | **in** CLOCK 1 | **in** BIT FLIP 1 | **out** SEQ1 CV | **out** SEQ1 TRIG |
| 7 | **in** CLOCK 2 | **in** BIT FLIP 2 | **out** SEQ2 CV | **out** SEQ2 TRIG |
| 8 | **in** MIDI | **in** TRIGGER | **in** RESET | **out** CLOCK |

**Normalling** (what an input reads while no cable is in it):

| Input | Normalled from |
|---|---|
| FOLD | EG1 |
| CUTOFF | EG1 |
| VCW VCA CV | EG2 |
| VCF VCA CV | EG2 |
| U MIX 1 (RING) | the ring modulator |
| CLOCK 1 | internal clock, or MIDI clock when present |
| CLOCK 2 | whatever CLOCK 1 is receiving |
| VCW IN | the ORDER switch: the mixer in `PARALLEL` and `VCW→VCF`, the filter's output in `VCF→VCW` |
| VCF IN | the ORDER switch: the mixer in `PARALLEL` and `VCF→VCW`, the folder's output in `VCW→VCF` |
| TRIGGER | the sum of the TRIGGER button and the EG TRIG MIX output; a cable here replaces both, so the sequencers no longer fire the envelopes |
| EG2 TRIG | the same signal as TRIGGER; a cable here takes over EG2 only |

Other inputs are open when uncabled. Ranges: audio and CV about ±5 V, 1 V per octave on the two pitch jacks, VCA CV inputs 0 to +8 V, gates and triggers 0 to +5 V (up to +10 V accepted). MOD VCO SYNC resets the MOD VCO while high. The MIDI jack carries MIDI data, not a signal, so in the plugin it is the host's MIDI input and is not a cable target.

### Wiring (from the manual's signal-flow figure, pages 58 and 59)

Read from the figure, which is the authority where the prose is vague. Summing is `+`; a *tap* is an output jack that only copies a node and changes nothing inside.

**Oscillators and mixer**
- VCO pitch = VCO FREQUENCY + `VCO 1V/OCT` + SEQ1 AMT × SEQ1 CV + EG1 AMT × EG1. MOD VCO pitch likewise from MOD VCO FREQUENCY, `M VCO 1V/OCT`, SEQ2 AMT × SEQ2 CV and its own EG1 AMT. `M VCO SYNC` resets the MOD VCO.
- MOD VCO FM AMT feeds the MOD VCO into the VCO. Ring mod takes both oscillators.
- Noise has its tone control inside the noise block.
- The mixer takes VCO LVL, RING MOD LVL, MOD VCO LVL and NOISE LVL, and saturates.
- Taps: `M VCO` (the MOD VCO's own output), `NOISE` (before its level knob), `MIXER` (the mixer output).

**Paths**
- Two selector switches, driven by ORDER, feed the `VCW IN` and `VCF IN` jacks (see the normalling table).
- The series feeds (folder into filter, filter into folder) leave each module's output **before** its VCA; each VCA is only on that path's way to BLEND.
- VCW fold = VCW FOLD knob + EG1/CV AMT × (`FOLD` jack, normalled EG1) + SEQ1 AMT × SEQ1 CV. VCW BIAS goes to the folder separately.
- VCF cutoff = CUTOFF knob + EG1/CV AMT × (`CUTOFF` jack, normalled EG1) + SEQ2 AMT × SEQ2 CV. RESONANCE and FILTER MODE go to the filter separately.
- Each path's VCA is controlled by its VCA CV jack, normalled from EG2.
- BLEND (knob plus `BLEND` jack) crossfades the two VCA outputs; VOLUME follows; its output is both the `VCA` jack and the plugin output.
- U MIX is not connected to anything inside: input 1 (normalled from the ring mod) through U MIX 1 LVL, plus input 2, out at `U MIX 1+2`.

**Envelopes and triggers**
- Trigger bus = TRIGGER button + EG TRIG MIX of (SEQ1 TRIG, SEQ2 TRIG). The `TRIGGER` jack is normalled from the bus, and `EG2 TRIG` reads whatever `TRIGGER` reads, its cable included: a cable in TRIGGER fires both envelopes unless EG2 TRIG has a cable of its own (manual, TRIGGER and EG2 TRIG jack descriptions; see table). EG1 and EG2 take their decays from EG1 DECAY and EG2 DECAY.
- `EG1` and `EG2` jacks are taps.

**Sequencers**
- The new bit written at the write head = last bit **XOR** (BIT FLIP button OR `BIT FLIP` jack OR a CORRUPT event from the random generator). A bit that becomes on gets a fresh random voltage.
- The sequencer inputs BIT SHIFT, LENGTH, CHAIN SEQ, RUN/STOP, ADVANCE and BUFFER are panel buttons shared across both; RESET is the button summed with the `RESET` jack.
- Clock: TEMPO (or MIDI clock) feeds the `CLOCK 1` jack's normal, which feeds SEQ1; SEQ2 reads `CLOCK 2`, normalled from the same signal as `CLOCK 1`'s. The `CLOCK` jack is a tap of the clock itself.
- `SEQ1 CV` and `SEQ2 CV` are taps after the CV RANGE knob and the quantiser, before the AMT knobs. `SEQ1 TRIG` and `SEQ2 TRIG` are taps.

### Plugin mapping

- **Output**: the main output is the `VCA` jack at VOLUME. Stereo duplicates the mono signal.
- **Clock and transport**: clock priority is a cable in CLOCK 1 or 2, then MIDI clock while it arrives (24 pulses per quarter, divided by STEPS / BEAT; back to the host or TEMPO after 5 s of silence), then HOST SYNC, then TEMPO. Under HOST SYNC both play heads are locked to the timeline: whenever the transport starts, loops or jumps (or STEPS / BEAT changes) each one moves to the step it would have reached from the song's start (pulse number mod its ring length; chained, the combined ring). The bits keep what they have become, since the corruption is random. A sequencer whose clock comes from a cable is left alone. MIDI Start resets both play heads and runs, Continue runs, Stop halts both sequencers without changing the RUN / STOP setting. The MIDI light by the MIDI jack shows MIDI clock is driving the sequencers. Note that some hosts do not pass MIDI clock to plugins at all; HOST SYNC covers those. MIDI note-on sets the quantiser root and, when stopped, plays a trigger. Sequencer state (patterns, saved buffer, play heads, random generator) is stored with the project as one binary block.
- **Determinism**: the hardware's randomness is not reproducible. In the plugin every stored voltage and bit lives in the saved state, and the random generator's state is saved too, so a project reloads exactly as it was left. Hold-to-save BUFFER stays a snapshot, not a preset system.
- **Sound model**: virtual analogue, oversampled. No component tolerance or warm-up drift modelling.
- **Parameters**: every panel control is an APVTS parameter; the 19 patchable inputs each have a cable parameter ([../design-plugin-family.md](../design-plugin-family.md), "Patch bay").

### Panel

Sections follow the original: oscillators and mixer, wavefolder and filter (with the ORDER buttons), output, sequencer controls, the two rows of bit lights, range / trigger mix / decay, and the 4 x 8 patch bay. Bit lights: amber is a step that is on, a green ring is the play head, a red dot is the write head, steps past the sequence's length are dimmed, and a light at the row's end flashes when that sequencer's step sounds. BUFFER is tap to recall, hold for about half a second to save. The host-sync, steps-per-beat and unipolar-CV settings sit along the top. The MIDI jack is shown as host MIDI, not a cable target. A cable's colour follows the source jack (audio amber, CV blue, gate red, clock green).

### Build order

1. omega-core patch bay and jack model, edge detector, with unit tests.
2. omega-core clock, oscillators, noise, decay envelope, VCA and quantiser, each with unit tests.
3. Labyrinth engine: mixer saturation, wavefolder, state-variable filter, path order and blend, wired through the patch bay.
4. Labyrinth sequencers: bit store, heads, corrupt, chain, buffer.
5. Plugin shell with a plain generic editor to check it by ear.
6. The real panel and cable editor, designed with the `ux-steward`.

## Factory presets

From the manual, pages 48 to 53. Scale numbers are the manual's (#1 is Unquantized). Cables read output to input.

| Preset | Scale | ORDER | Cables | Manual's notes, shortened |
|---|---|---|---|---|
| A Simple Start | #13 Minor 7th | Parallel | none | Nudge MOD > VCO FM AMT for vibrato, MOD VCO FREQUENCY for its speed |
| Lost In The Labyrinth | #12 Major 13th | VCW > VCF | SEQ1 TRIG to BIT FLIP 2 | MOD VCO FREQUENCY and LVL for metallic tones |
| Dry Brushes | #13 Minor 7th | Parallel | M VCO to VCW IN; EG1 to BLEND | Change row lengths; chain briefly for fills; MOD VCO below 10 o'clock |
| Celestial Conversations | #15 Hang Drum | VCW > VCF | EG2 to BLEND; M VCO to U MIX 1; U MIX 1+2 to VCW VCA CV; EG1 to BIT FLIP 1 | Raise U MIX 1 LVL slowly for the second timbre |
| Spiral Enigma | #1 Unquantized | VCW > VCF | EG1 to VCO 1V/OCT; M VCO to M VCO 1V/OCT; MIXER to VCW IN | Slowest tempo for most animation |
| Swirling Magenta | #9 Hirajoshi | VCF > VCW | M VCO to U MIX 2; U MIX 1+2 to VCW IN; MIXER to U MIX 1; SEQ2 TRIG to BIT FLIP 1. The manual also draws EG2 to TRIGGER; left out, because a cable in TRIGGER replaces the sequencers' triggers (signal-flow figure, page 58), so nothing would ever start an envelope | U MIX 1 LVL for colour, VCW BIAS for tone |
| New Frontiers | #4 Pentatonic | VCW > VCF | M VCO to FOLD; MIXER to VCW IN; SEQ2 TRIG to BIT FLIP 1 | BLEND for balance, MOD VCO FREQUENCY for FM |
| Syndrums | (Init's) | VCF > VCW | M VCO to VCW IN; CLOCK to FOLD | BLEND mixes the drums; SEQ1 CORRUPT for variations |
| Telemechanical Birds | (Init's) | VCW > VCF | U MIX 1+2 to VCO 1V/OCT; M VCO to CLOCK 1; MIXER to VCW VCA CV | EG1 DECAY for more or less artificial birds |
| Where You Lead Kicks Follow | (Init's) | Parallel | M VCO to VCF IN; EG1 to VCF VCA CV; SEQ1 TRIG to EG2 TRIG | EG1 DECAY is the kick, EG2 DECAY the lead. SEQ2 is 4 steps |
| Twinkle Toes | (Init's) | Parallel | M VCO to VCF IN; EG1 to VCW VCA CV; EG2 to CUTOFF; SEQ2 TRIG to EG2 TRIG; SEQ1 TRIG to CLOCK 2 | MOD VCO an octave above VCO. SEQ2 is 7 steps |
| The Ooze | (Init's) | VCW > VCF | U MIX 1+2 to VCO 1V/OCT; NOISE to M VCO 1V/OCT; SEQ2 CV to BLEND; M VCO to U MIX 1; SEQ1 TRIG to BIT FLIP 2 | CHAIN SEQ on. U MIX 1 LVL is the depth of ooze; press SEQ2 BIT SHIFT |
