# Omega plugin family — shared architecture

Owner: the `architecture-steward` (Ted). Read before structural or cross-plugin work.

## What Omega is

A family of Windows VST3 + CLAP synth and sequencer plugins, each modelled on a semi-modular hardware instrument. The hardware manuals are the behavioural reference; [reference/](reference/README.md) links to them on Moog's site (local copies there are ignored by git).

| Plugin | Reference instrument | What it is |
|---|---|---|
| Percussion synth | Moog DFAM | Analogue-style percussion synth: two VCOs and noise, a 4-pole ladder filter, attack/decay envelopes and an 8-step sequencer with per-step pitch and velocity, with a patch bay. |
| Semi-modular mono synth | Moog Mother-32 | Mono synth: one VCO (saw/pulse), ladder filter with high/low-pass modes, LFO, envelope, a 32-step sequencer and a patch bay. |
| Generative sequencer synth | Moog Labyrinth | Two VCOs with wavefolding, a state-variable filter and a dual 8-step generative (bit-shift) sequencer that can be "corrupted", with a patch bay. |
| Polyrhythmic subharmonic synth | Moog Subharmonicon | Two VCOs each with two subharmonic dividers, a ladder filter, two 4-step sequencers driven by four rhythm dividers, with a patch bay. |
| Omega Rack (owner name, 2026-12-23) | none (an Omega container) | Eight slots, each holding any Omega instrument or nothing, patched together with cables, with a basic mixer. Plugin and Standalone. See "Hosting instruments: Omega Rack" below and [rack/design.md](rack/design.md). |

Product names, plugin codes and folder names are set by the owner and recorded in [design-naming.md](design-naming.md) before a product folder is created.

## Reference, not copy

**Owner ruling 2026-12-22:** Omega is public on GitHub under GPLv3 (released from v0.1.2) as an unofficial fan project. The instruments keep the reference instruments' names: Omega DFAM, Omega Mother-32, Omega Subharmonicon, Omega Labyrinth. README.md and THIRD_PARTY_NOTICES.txt carry the disclaimer: Omega is not made by, endorsed by or connected with Moog Music Inc.; DFAM, Mother-32, Subharmonicon, Labyrinth and Moog are trademarks of Moog Music Inc., used only to say which instrument each plugin is modelled on. Any new product named after a reference instrument is added to that disclaimer in both files. The Moog brand name itself is not used in a product name, plugin ID or binary.

The plugins reproduce how the reference instruments **behave and sound**. They do not copy panel artwork, logos or manual text. UI is Omega's own design system ([design-ui-family.md](design-ui-family.md)); manuals are written fresh by the `docs-steward`. Moog's manuals and panel photos are never committed: [reference/](reference/README.md) links to Moog's pages instead.

## Monorepo shape

- `omega-core/` is the shared platform. Everything generic lives here: `ProcessorBase` (APVTS, state save/restore, cached parameter pointers), `EditorBase` (the shared editor shell), and, as they are written, the shared DSP (oscillators, ladder and state-variable filters, envelopes, VCAs, noise, wavefolder), the step-sequencer core, the patch-bay / modulation routing, presets and the shared UI components.
- `<product>/` holds only what makes that instrument itself: its voice architecture, its sequencer variant, its parameter layout and its panel layout.
- omega-core never depends on a plugin (`tests/scripts/check-core-boundary.ps1`). An instrument never depends on another instrument or on omega-rack; the rack depends on the instruments, never the reverse.
- **A second product needing a behaviour moves it into omega-core** before the second copy is written. The three instruments share most building blocks (ladder filter, VCO shapes, AD envelopes, step sequencing, patch points), so expect most DSP to land in omega-core.

`omega-core` is an INTERFACE library: its sources compile into each plugin with that plugin's JUCE settings. **Ruling 2026-12-23: it stays INTERFACE, and each instrument's library is INTERFACE too** (see "Build and packaging"). This is the pattern JUCE's own modules use: CMake adds an INTERFACE library's sources once per consuming target however many paths reach it, so the rack binary compiles omega-core and each instrument exactly once, all with the rack's one set of JUCE settings. STATIC libraries were rejected: they would compile JUCE-dependent code once with one set of definitions and link it into binaries built with others (Standalone vs plugin, Debug flags), a silent ODR risk, and JUCE gives no supported way to build a JUCE-using static library outside `juce_add_plugin`. The cost is that the rack recompiles the four instruments; accepted.

## Platform contract

- A product's processor derives from `omega::ProcessorBase`, passing its buses, state type, parameter layout and its `ProductInfo` (display name, type id; see below); it implements `prepareToPlay`, `releaseResources`, `processBlock` and `createEditor`. An instrument derives from `omega::SynthProcessor`, which implements the first three for it.
- **Product identity is passed in, never read from `JucePlugin_*` macros** (ruling 2026-12-23). Those macros name the binary, and in the rack one binary holds every instrument. `ProcessorBase::getName()`, `acceptsMidi()` and friends, and `PresetManager::folder()`, read the `ProductInfo` given to the constructor. `JucePlugin_*` may appear only in a product's `Source/Plugin/PluginEntry.cpp` and in omega-rack; `ProductInfo::name` stays exactly the current product name ("Omega DFAM", ...) so the preset folder `Documents\Omega\Presets\<name>` does not move.
- The host entry point `createPluginFilter()` lives alone in `Source/Plugin/PluginEntry.cpp` in every product: it is a global symbol, and the rack links all four instruments.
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

**Host connections are virtual jacks.** The plugin's audio output is the engine's main output jack. The host transport and MIDI clock feed the product's clock; MIDI notes feed pitch and trigger where the hardware allows it. An optional host audio input would appear as a virtual output, so a user could patch it into an input.

**External inputs** (ruling 2026-12-23, for the rack). Every input also has one external source: a value written from outside the instrument before each engine sample, and switched on or off per input (`setExternal (input, bool)`, `writeExternal (input, volts)`, block rate and sample rate respectively; one extra slot per input in the value array, allocated at construction). While an input's external source is on it wins over its cable parameter and its normal, so one jack still holds one cable. The patch bay does not know who writes it: today the rack does (a cable from another slot); the same mechanism would carry a host audio input or a jack in another plugin instance. Internal cables stay APVTS choice parameters, unchanged.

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

The patchable synths (DFAM, Subharmonicon, Mother-32) share `Plugin/SynthProcessor` (2x oversampling, MIDI splitting at the exact sample, cable and button parameters, factory presets from a plain table, host transport), `Plugin/KnobSpec` (one knob table for the engine and the host's parameter list), `Sequencer/TransportClock` (internal, host or MIDI clock), `Sequencer/TuningQuantizer`, and on the screen `UI/PanelEditor` (the panel shell: wood cheeks, printed text, knobs, switches, LED buttons, lights, patch bay). A product supplies its engine, parameter list, presets and a layout in the pixels of the manual's picture. The Labyrinth predates these and has its own processor; **ruling 2026-12-23: it moves onto `SynthProcessor`** before the rack is built (parameter IDs, state and sound unchanged), so all four instruments present one shape to the rack. Its editor may keep its own layout code, but derives from the same bases.

**Engine interface** (ruling 2026-12-23). `SynthProcessor`'s engine hooks are its public interface for anyone that drives the engine, which is its own `processBlock` and the rack. No separate "instrument" interface class: there is one implementer, and every instrument is a `SynthProcessor`.

- `prepareLockstep (double hostSampleRate, int maxBlockSize)` (public, non-virtual): sets the processor's rate and block size, calls `prepareEngine (hostSampleRate * kEngineOversampling)` and re-syncs the buttons. `prepareToPlay` calls it, then builds its own oversampler.
- `beginBlock (numSamples)`, `tickEngine()`, `handleMidi (message)`, `endBlock()`: unchanged in meaning, made public.
- `patchBay()` (new, pure virtual, public): the engine's patch bay, so a driver can read any output and write external inputs.
- `kEngineOversampling = 2`: **one engine rate for the whole family.** Lockstep needs every instrument at the same rate; a product that wanted more would have to raise it for all.
- Host transport: the driver forwards its play head with `setPlayHead()` each block (as `juce::AudioProcessorGraph` does), so `getHostTransport` works unchanged. `canSyncToHost()` reads a flag the driver can set (`setCanSyncToHost`), not the instance's own `wrapperType`, which is meaningless for an instance the rack creates.

## Hosting instruments: Omega Rack

Owner decisions 2026-12-23: product "Omega Rack"; eight slots, each holding any Omega instrument (DFAM, Mother-32, Subharmonicon, Labyrinth) or nothing, the same instrument allowed in several; Omega instruments only, no third-party plugin hosting; cables between instruments' jacks; the plugin has multiple outputs; a basic mixer (level, pan, mute, solo per slot, and master) in both plugin and Standalone, feeding the main stereo out; macros for DAW automation later, not ruled out now. Behaviour and stages are in [rack/design.md](rack/design.md); the structural rules are here.

- **The rack compiles the instruments in; it does not host plugins.** It is not built on `juce::AudioProcessorGraph`, which runs nodes a block at a time (a block of delay on every cable between instruments) and forbids cycles; Omega patches need feedback.
- **Lockstep.** Each slot holds that product's own `SynthProcessor`, not connected to a host: the rack uses its APVTS, state, presets and editor, and drives it through the engine interface above, never `processBlock`. Every engine sample the rack copies each cross-instrument cable's source (the previous engine sample of that output) into its destination's external input, then ticks the slots in order. Every cable between instruments therefore costs exactly one engine sample, whatever the slot order, the same feedback rule as inside one patch bay; moving an instrument to another slot never changes its sound. MIDI is split at its exact sample as in `SynthProcessor::processBlock`.
- **Placement.** Everything that exists only because there is a rack lives in `omega-rack/` under `omega::rack`: the slots, the instrument registry, the cross-instrument cables, the rack's own jacks, the mixer, the rack processor and editor. omega-core gains only what lets an instrument be driven from outside (product identity, the public engine interface, external inputs, transport forwarding). The registry names the four products, so it can never be in omega-core. If a second product ever needs the mixer or slot model, it moves to omega-core then.
- **Instrument type ids** are the product namespace names: `dfam`, `mother32`, `subharmonicon`, `labyrinth` (`ProductInfo::typeId`). Stable once released; a saved rack names its instruments by these.
- **Cables between instruments are rack state, not host parameters.** A cable is `{ source slot, output jack id } -> { destination slot, input jack id }`, by the jacks' stable string ids. The set of possible cables depends on which instruments are loaded, so it cannot be a fixed parameter list (the host's list is fixed when the plugin loads); they are saved as extra state, like a sequencer's pattern. Plugging one into an input that already holds an internal cable clears that internal cable parameter. A cable whose jack no longer exists (the slot's instrument changed, an old save) is dropped.
- **The rack's own jacks** are a `PatchBay` like any instrument's: eight inputs OUT 1 to 8, each normalled to its slot's main output, which feed both the mixer channel and the plugin's aux output of the same number. Panel labels are the `ux-steward`'s call.
- **Outputs.** Main stereo out is the mixer. Eight aux outputs carry OUT 1 to 8 before the mixer (no level, pan or mute). Decimation from the engine rate is the rack's, one per output in use. Standalone uses the main out.
- **Host parameters are a fixed list that never depends on what is in the slots.** Mixer: `mix.<n>.level`, `mix.<n>.pan`, `mix.<n>.mute`, `mix.<n>.solo` for n = 1 to 8, and `master.level`. Macros: a bank of 16, `macro.1` to `macro.16`, declared from the rack's first build and doing nothing until macros are built, so no saved project ever sees the list change. A macro's mapping (which slot, which parameter, what range) will be rack state, not a parameter. Instrument parameters are never host parameters of the rack; macros are the only way the host reaches them.
- **Rack state** = the rack's APVTS (mixer, macros) plus, as extra state, per slot the type id, MIDI channel (1 to 16 or omni) and that instrument's own `stateAsXml()`, and the cable list. Rack presets use the shared `PresetManager` (folder `Omega Rack`); each slot's own preset bar still reads and writes that product's preset folder, so presets are shared between a product plugin and the rack.
- **Cable layer** (ruling 2026-12-23, stage R3; the look is in [design-ui-family.md](design-ui-family.md), "Across panels"). The editor's view of cables is an abstract `omega::ui::CableModel` (`omega-core/UI/CableModel.h`), and `PatchPanel` works only through it, so the one shared component draws one patch bay or a whole rack.
  - *What a model is.* The jacks of one or more patch bays numbered as one flat list (inputs and outputs, each knowing its bay and its bay-local index), and per input: its choice in the `PatchBay` encoding (0 normalled, 1 the 0 V rail, 2 the +5 V rail, 3 + flat output), colour, stack link (the flat input it is stacked on, or none), stack order, label, `canPatch (output, input)`, and one change callback. Message thread only. Flat numbers are rebuilt whenever a bay is added or removed and are never saved; what is saved stays jack string ids.
  - *`omega::ui::ParameterCableModel`* (`omega-core/UI/ParameterCableModel.h/.cpp`): one bay over one APVTS, holding exactly today's storage (the `cable.<id>` parameters and the `cableColour.<id>`, `cableFrom.<id>`, `cableOrder.<id>` tree properties) and today's listening. A stand-alone instrument's panel uses it and does not change. It lives in `UI/`, not `Modulation/`: colour, stacks and labels are editor state, and `Modulation/` holds the audio-thread routing (`PatchBay`), which does not know the editor exists.
  - *`omega::rack::RackCableModel`* (`omega-rack/Source/UI/RackCableModel.h/.cpp`): every loaded slot's bay plus the rack's own jacks. A cable whose ends are in one slot goes to that slot's own `ParameterCableModel` (one per slot, owned by the rack model; the storage code is never copied); a cable between slots or into a rack OUT jack goes to `RackProcessor`'s cable list, which then republishes its audio-thread table as now. `RackCable` gains `stackSlot` and `stackJack` (the input it is stacked on; empty jack id for none) and `order`.
  - *Stacks that cross stores.* An instrument's tree only ever names its own inputs. A same-slot cable stacked on an input in another slot keeps its parameter in the instrument but its link in the rack's cable list (a rack-side entry that carries a link and no source). Stack order on a jack mixes both kinds, so inside the rack every new cable takes its `order` from one rack-wide counter, in whichever store it lands. A link whose input disappears (the slot's instrument changed) is dropped and the rope draws from its output again; a link is only drawing.
  - *Jacks-only panels.* `PatchPanel` has a jacks-only mode: it draws its jacks but no cables, takes no mouse events, and reports each jack's centre. `EditorBase` gains `virtual PatchPanel* patchPanel()` (null by default; `PanelEditor` and the Labyrinth's editor return theirs), so the rack switches a slot's panel to jacks-only and maps its jack centres into the layer without naming any product's editor class. The rack window owns one `PatchPanel` over the slot stack and rack panel, built on its `RackCableModel`.
  - *Boundary.* omega-core gains `CableModel`, `ParameterCableModel`, the jacks-only mode and `EditorBase::patchPanel()`, all generic; nothing in omega-core says rack, slot or a product. Instruments still depend only on omega-core. A second kind of multi-bay owner (a host audio input jack, another instance) would be another `CableModel`, not a change to `PatchPanel`.
- **Changing a slot's instrument** happens on the message thread: the new instance is created and prepared there, handed to the audio thread without a lock or allocation, and the old one is destroyed back on the message thread. The cable list reaches the audio thread the same way, as a fixed-capacity table. Real-time details are the `dsp-steward`'s.

## Build and packaging

- Windows x64 only, built with MSVC from CMake. `JUCE_PATH` points at the JUCE tag in `juce-version.txt`.
- Each plugin is declared with `omega_add_plugin(...)` ([../cmake/OmegaPlugin.cmake](../cmake/OmegaPlugin.cmake)): VST3 + CLAP, sources from `<product>/Source/` except `Source/Tests/`.
- **Instrument library** (ruling 2026-12-23). `omega_add_plugin (... INSTRUMENT)` makes two targets per instrument: `<folder>-instrument`, an INTERFACE library holding every source under `Source/` except `Source/Tests/` and `Source/Plugin/PluginEntry.cpp` (engine, parameters, presets, editor), with `Source/` as a public include root; and the plugin `<folder>` itself (VST3, CLAP, Standalone), which adds only `PluginEntry.cpp` and links the library. The rack calls `omega_add_plugin` without `INSTRUMENT` and links the four `-instrument` libraries. Products never link each other or the rack.
- **Source paths are unique across the family.** The rack sees every instrument's `Source/` as an include root, so a path like `Audio/Engine.h` in two products would resolve to the wrong one silently. Product files keep the product prefix (`DfamEngine.h`); a file without one (`GenerativeSequencer.h`) must still be unique family-wide, including against omega-core.
- One shared build number (`build_number.txt`, written to `omega-core/Plugin/BuildNumber.h` at build time); version `v<major>.<minor>.<build>` with the base from `version.txt`. Policy in CLAUDE.md, "Build workflow".
