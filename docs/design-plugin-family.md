# Omega plugin family — shared architecture

Owner: the `architecture-steward` (Ted). Read before structural or cross-plugin work.

## What Omega is

A family of Windows VST3 + CLAP synth and sequencer plugins, each modelled on a semi-modular hardware instrument. The owner holds the hardware manuals, which live in [reference/](reference/README.md) as the behavioural reference.

| Plugin (working title) | Reference instrument | What it is |
|---|---|---|
| Percussion synth | Moog DFAM | Analogue-style percussion synth: two VCOs and noise, a 4-pole ladder filter, attack/decay envelopes and an 8-step sequencer with per-step pitch and velocity, with a patch bay. |
| Semi-modular mono synth | Moog Mother-32 | Mono synth: one VCO (saw/pulse), ladder filter with high/low-pass modes, LFO, envelope, a 32-step sequencer and a patch bay. |
| Generative sequencer synth | Moog Labyrinth | Two VCOs with wavefolding, a state-variable filter and a dual 8-step generative (bit-shift) sequencer that can be "corrupted", with a patch bay. |

Product names, plugin codes and folder names are set by the owner and recorded in [design-naming.md](design-naming.md) before a product folder is created. Until then the working titles above are used in docs and the backlog.

## Reference, not copy

**Owner ruling 2026-12-21:** for now the products are called by the reference instruments' own names (DFAM, Mother-32, Labyrinth) in conversation, docs and the backlog. Omega is for the owner's personal use and is not for release, so trademarks are not a concern yet. Real names are still to follow; the rules below apply again before any release or public sharing.

The plugins reproduce how the reference instruments **behave and sound**. They do not use the manufacturer's trademarks (brand or product names) in product names, plugin IDs, binaries or UI, and they do not copy panel artwork, logos or manual text. UI is Omega's own design system ([design-ui-family.md](design-ui-family.md)); manuals are written fresh by the `docs-steward`. How the originals may be mentioned in marketing is the owner's decision.

## Monorepo shape

- `omega-core/` is the shared platform. Everything generic lives here: `ProcessorBase` (APVTS, state save/restore, cached parameter pointers), `EditorBase` (the shared editor shell), and, as they are written, the shared DSP (oscillators, ladder and state-variable filters, envelopes, VCAs, noise, wavefolder), the step-sequencer core, the patch-bay / modulation routing, presets and the shared UI components.
- `<product>/` holds only what makes that instrument itself: its voice architecture, its sequencer variant, its parameter layout and its panel layout.
- omega-core never depends on a plugin (`tests/scripts/check-core-boundary.ps1`).
- **A second product needing a behaviour moves it into omega-core** before the second copy is written. The three instruments share most building blocks (ladder filter, VCO shapes, AD envelopes, step sequencing, patch points), so expect most DSP to land in omega-core.

`omega-core` is an INTERFACE library: its sources compile into each plugin with that plugin's JUCE settings.

## Platform contract

- A product's processor derives from `omega::ProcessorBase`, passing its buses, state type and parameter layout; it implements `prepareToPlay`, `releaseResources`, `processBlock` and `createEditor`.
- A product's editor derives from `omega::EditorBase`.
- Every parameter is in the APVTS. Parameter pointers come from `ProcessorBase::parameterPointer` once, at construction.
- All allocation happens in `prepareToPlay`; `processBlock` never allocates, locks, logs or does I/O.

## Patch bay

Each reference instrument is a fixed sound engine plus a sequencer, with a patch bay that lets the user re-route signals between the engine's internal points. The patch bay is generic and lives in omega-core; a product only declares its jacks and wires its engine to them.

**Signal model.** Every jack carries one float per sample, in volts, as on the hardware: audio about ±5 V, CV ±5 V or 0 to +8 V, gates and triggers 0 to +5 V, pitch at 1 V per octave. Audio, CV and clock are one type, so any output can go to any input (a trigger into a pitch input is a legitimate patch). A jack's kind (audio, CV, gate, clock) is only a hint for the editor's colours.

**Jacks.** A product declares a fixed list of jacks: id, panel label, direction (in or out), kind and nominal range. Two virtual outputs exist on every product, a 0 V rail and a +5 V rail, so an input can be tied off or held high.

**Normalling.** An input may have a default source, one of the product's own outputs (on Labyrinth, `EG1` feeds `VCW FOLD`). While no cable is in the input it reads that source; a cable in the input replaces it. The 0 V rail is how a user "opens" a normalled input.

**Cables.** One cable per input; an output can feed any number of inputs (a mult). Each input has one APVTS choice parameter holding its source: `Normalled` or one of the product's outputs. Cables therefore save, restore and automate like any other parameter, and need no extra persistence code. The editor draws and edits cables from those parameters.

**Evaluation (audio thread).** The engine runs sample by sample in a fixed module order, writing each output's value into a flat array. An input reads its source's value from that array. A cable from a module that has not yet run this sample reads the previous sample, so feedback patches are legal and cost one sample of delay. At the start of each block the audio thread resolves every input's parameter into an index table (cached atomics, no allocation); during the block nothing is looked up by name.

**Oversampling.** The engine runs oversampled (2x to start) wherever it folds, saturates or ring-modulates, and decimates before the host output. Audio-rate patching makes aliasing a real concern, not a corner case.

**Gates and edges.** One shared edge detector (Schmitt trigger with a rising threshold around 2.5 V) turns a voltage into a trigger or gate for sequencer clocks, resets and envelope triggers.

**Host connections are virtual jacks.** The plugin's audio output is the engine's main output jack. The host transport and MIDI clock feed the product's clock; MIDI notes feed pitch and trigger where the hardware allows it. An optional host audio input would appear as a virtual output, so a user could patch it into an input. A jack's source is an index in a product's own list today; keep it a small struct so it could one day name a jack in another plugin instance (see design-future.md).

**What stays out of the patch bay.** Hard-wired panel behaviour that is not a jack (an amount knob summing with a CV input, an attenuverter, a switch that reorders the signal path) lives inside the engine and reads the jack's value like any other input.

**Shared building blocks that follow from this** (all in omega-core, generic): the patch bay and jack model, edge detector, clock (internal, host-synced, MIDI-synced, with dividers), oscillators, noise, decay-only envelope, VCA, quantizer and scales. Anything used by only one instrument (the wavefolder, the state-variable filter, a sequencer's step store) stays in that product until a second product needs it.

## Audio building blocks (omega-core/Audio)

Owner direction 2026-12-21: oscillators, filters, envelopes and the rest are written once as small reusable blocks, and an instrument's engine only wires them together (through the patch bay). Every block follows one contract so they fit together and can be swapped:

- Plain header-only C++ with no JUCE dependency, so each block has a unit test that measures what it produces.
- `prepare (sampleRate)` once, off the audio thread; `reset()` clears state; no block allocates after that.
- Setters (`setFrequency`, `setCutoff`, `setDecaySeconds`, ...) are cheap and safe to call every sample; they take effect immediately, and the caller smooths them if a jump would click (`Smoother`).
- Audio and CV run per sample: generators have `next()`, processors have `process (in)`.
- Signals are normalised: audio from -1 to +1 stands for the reference instrument's +/-5 V; a block that outputs a control level (envelope) gives 0 to 1 and the instrument scales it to volts. Pitch control is 1 V per octave.
- A new block is written for the second instrument that needs it, or straight away when it is clearly generic (an owner call, as with the wavefolder).

Current blocks: `Oscillator` (sine, triangle, band-limited saw and pulse, phase modulation, hard sync), `ToneNoise`/`WhiteNoise`, `DecayEnvelope`, `StateVariableFilter`, `Wavefolder`, `softClip`, `vca`, `Smoother`, pitch helpers. Added for the DFAM, Subharmonicon and Mother-32 (2026-12-22): `LadderFilter` (Huovilainen ladder, low-pass and high-pass taps), `AdEnvelope` (attack-decay, optionally held), `SubDivider` (exact undertones), `ControlMaps` (exponential and octave knob maps). Still to write when needed: ADSR envelope.

## Shared synth shell (omega-core)

The patchable synths (DFAM, Subharmonicon, Mother-32) share `Plugin/SynthProcessor` (2x oversampling, MIDI splitting at the exact sample, cable and button parameters, factory presets from a plain table, host transport), `Plugin/KnobSpec` (one knob table for the engine and the host's parameter list), `Sequencer/TransportClock` (internal, host or MIDI clock), `Sequencer/TuningQuantizer`, and on the screen `UI/PanelEditor` (the panel shell: wood cheeks, printed text, knobs, switches, LED buttons, lights, patch bay). A product supplies its engine, parameter list, presets and a layout in the pixels of the manual's picture. The Labyrinth predates these and keeps its own processor and editor.

## Build and packaging

- Windows x64 only, built with MSVC from CMake. `JUCE_PATH` points at the JUCE tag in `juce-version.txt`.
- Each plugin is declared with `omega_add_plugin(...)` ([../cmake/OmegaPlugin.cmake](../cmake/OmegaPlugin.cmake)): VST3 + CLAP, sources from `<product>/Source/` except `Source/Tests/`.
- One shared build number (`build_number.txt`, written to `omega-core/Plugin/BuildNumber.h` at build time); version `v<major>.<minor>.<build>` with the base from `version.txt`. Policy in CLAUDE.md, "Build workflow".
