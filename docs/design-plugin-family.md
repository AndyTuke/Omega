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
| Drum synth | Behringer SDS-3 (after the Simmons SDS-3) | Four-channel analogue drum synth: tone, noise, pitch bend and impact click per channel, a shared LFO and run generator, and trigger inputs. No sequencer yet. |
| Rhythm box | Behringer Mini Pops 7 (after the Korg Mini Pops 7) | Thirteen analogue percussion voices, a programmable 32-pattern sequencer that starts with the original's 20 rhythms, and a pedal distortion, with the five sockets of the original's front. |
| Preset rhythm box | Behringer RD-78 (after the Roland CR-78) | Sixteen voices worked out from the original's circuit, its 34 rhythms with fills and variations, and 32 patterns of the player's own. |
| Drum machine | Behringer RD-6 (after the Roland TR-606) | Seven voices modelled part by part from the original's circuit and a clap, 32 patterns with accents, and a pedal distortion. |
| Drum machine | Behringer RD-8 (after the Roland TR-808) | Sixteen drums modelled part by part from the original's circuit, 32 patterns with accents, flams, repeats and chance, a wave designer and a filter. |
| Drum machine | Behringer RD-9 (after the Roland TR-909) | Seven drums modelled from the original's circuit and four cymbals of our own making played as its memory chips are, 32 patterns with two kinds of accent, flams, repeats and chance, a wave designer and a filter. |
| Hybrid mono synth | Behringer Grind | Mono synth: a digital oscillator with twenty models in two banks (sixteen from Plaits' open source, four ours), a low-pass and high-pass filter, envelope, LFO, a low-pass gate, a 32-step sequencer, an arpeggiator and a patch bay. |
| Sample sequencer | Korg volca sample | Ten parts playing a hundred samples, the player's own among them, at the original's 31.25 kHz, with up to 64 steps, recorded knob movements, a reverb and a bass and treble isolator. |
| Drum machine | Cre8audio Boom Chick | Five analogue-style voices on six tracks, each track with its own length and speed, with rolls, chance, shifted steps and a patch bay. |
| Step sequencer (being written) | Korg SQ-1 (MK2) | Two rows of eight steps, played one after the other, in turn or side by side, with a voltage and a gate for each row. No sound of its own. |
| The Volca range | Korg volca beats, bass, keys, fm, kick, nubass, drum, modular | Eight small instruments with sequences of up to 64 steps that remember every knob. Names: [design-naming.md](design-naming.md). |
| Grid sequencer (OXI ONE MKII) | OXI Instruments OXI ONE MKII | Eight sequencers on a 16 by 8 pad grid, each in one of nine modes, with eight voltage and eight gate sockets. No sound of its own. |
| Bass line synth | Roland TB-303 | One oscillator, a diode filter and a pattern sequencer with accent and slide, worked out from the original's circuit. |
| Poly sequencer | Korg SQ-64 | Three melody tracks of up to eight notes a step and sixteen drum tracks, 64 steps each, with voltage, gate and trigger sockets. No sound of its own. |
| Mono synth with a note recorder | Roland MC-202 MicroComposer | One oscillator with a sub oscillator, a four-stage filter and an envelope, and a memory of two channels of notes, each with its own step and gate times. The second channel plays another instrument. |
| Drum machine with a hit recorder (to be written) | Sequential Circuits Drumtraks (Model 400) | Thirteen recorded 8-bit drums on six channels, each hit with its own volume and tuning, in patterns of any length and time signature that are played in, not stepped, and songs made of them. |
| Sampling drum machine | E-mu Systems SP-12 | Twenty-four recorded 12-bit sounds and eight of the player's own, sampled or loaded, on eight channels with filters that differ, with segments that are played in, songs and eight mixes. |
| Omega Rack (owner name, 2026-12-23) | none (an Omega container) | Eight slots, each holding any Omega instrument or nothing, patched together with cables, with a basic mixer. Plugin and Standalone. See "Hosting instruments: Omega Rack" below and [rack/design.md](rack/design.md). |

Product names, plugin codes and folder names are set by the owner and recorded in [design-naming.md](design-naming.md) before a product folder is created.

## Clones of hardware Andy likes

**Owner ruling 2026-12-24:** Omega is now a home for shameless software clones of hardware Andy likes, for him and a few friends, for the fun of it. Copy the sound, behaviour, names, panel layout and look as closely as is practical. This replaces the older ruling below where they differ. **While the repository is public,** the makers' manuals, photos, logos and firmware still stay out of it.

**Owner ruling 2026-12-22:** Omega is public on GitHub under GPLv3 (released from v0.1.2) as an unofficial fan project. The instruments keep the reference instruments' names: Omega DFAM, Omega Mother-32, Omega Subharmonicon, Omega Labyrinth. README.md and THIRD_PARTY_NOTICES.txt carry the disclaimer: Omega is not made by, endorsed by or connected with Moog Music Inc.; DFAM, Mother-32, Subharmonicon, Labyrinth and Moog are trademarks of Moog Music Inc., used only to say which instrument each plugin is modelled on. Any new product named after a reference instrument is added to that disclaimer in both files. The Moog brand name itself is not used in a product name, plugin ID or binary.

The plugins reproduce how the reference instruments **behave and sound**. Panels follow the original's look closely, on Omega's own design system ([design-ui-family.md](design-ui-family.md)); manuals are written fresh by the `docs-steward`. Moog's manuals and panel photos are never committed: [reference/](reference/README.md) links to Moog's pages instead.

## Monorepo shape

- `omega-core/` is the shared platform. Everything generic lives here: `ProcessorBase` (APVTS, state save/restore, cached parameter pointers), `EditorBase` (the shared editor shell), and, as they are written, the shared DSP (oscillators, ladder and state-variable filters, envelopes, VCAs, noise, wavefolder), the step-sequencer core, the patch-bay / modulation routing, presets and the shared UI components.
- `<product>/` holds only what makes that instrument itself: its voice architecture, its sequencer variant, its parameter layout and its panel layout.
- omega-core never depends on a plugin (`tests/scripts/check-core-boundary.ps1`). An instrument never depends on another instrument or on omega-rack; the rack depends on the instruments, never the reverse.
- **A second product needing a behaviour moves it into omega-core** before the second copy is written. The three instruments share most building blocks (ladder filter, VCO shapes, AD envelopes, step sequencing, patch points), so expect most DSP to land in omega-core.

**Libraries: everything shared is compiled once** (ruling 2027-01-01, replacing the one of 2026-12-23 that kept them INTERFACE). Each is STATIC, and every plugin, test and preview links the same copy:

| Target | Holds |
|---|---|
| `omega-juce-settings` | The one list of JUCE's settings (`JUCE_*`). No code, so INTERFACE |
| `omega-juce` | JUCE's modules. Passes on their headers and settings, never the modules themselves, whose sources would come along |
| `omega-core` | Our platform, on top of `omega-juce` |
| `omega-effects` | The effects that need the reverb library; uses no JUCE |
| `<folder>-instrument` | One instrument, on top of `omega-core`; linked by its plugin and by the rack |
| `<folder>` | The plugin: `PluginEntry.cpp`, the generated `BuildVersion.cpp` and JUCE's format wrappers, nothing else. The rack also compiles its own sources here |

The old ruling feared one copy of JUCE code linked into programs built with other settings, and said JUCE had no supported way to do it. The second was wrong: `juce_add_plugin` itself compiles the modules once, into a static library its formats share. The first holds only where a setting changes the code, so these rules keep it from happening (`tests/scripts/check-shared-code.ps1` checks them):

- **JUCE's settings (`JUCE_*`) are set on `omega-juce-settings` only**, which `omega-juce` and each plugin link, and no other target links a `juce::` module (the `juce_recommended_*` flag targets are fine). A second list could differ from the first, and nothing would report it.
- **No library knows which program it is in.** omega-core and the instruments use no `JucePlugin_*`, no `JUCE_STANDALONE_APPLICATION`, no version and no build stamp. Who a product is comes from `ProductInfo`; the version from `omega::buildVersion()`, defined once per program (the plugin's `BuildVersion.cpp`, or `omega-core/Tests/NoVersion.cpp` in a test without a plugin). Raising a version so leaves the libraries alone.
- **No INTERFACE library of ours carries sources.** Linked `PUBLIC` to a static library, they are compiled again into every program above it.
- **At each JUCE update**, search its modules, outside `juce_audio_plugin_client`, for `JucePlugin_`, `JUCE_STANDALONE_APPLICATION` and `JUCE_MODULE_AVAILABLE_juce_audio_plugin_client`. In 9.0.7 what depends on them is for formats and systems Omega does not build (AAX, AU, ARA, iOS, JACK), but for one: the name a screen reader is given for a window without a title, which is the company's in every device. Check too that `omega_add_plugin` still takes `juce::juce_audio_plugin_client` off the plugin: that relies on how `juce_add_plugin` is written.

## Platform contract

- A product's processor derives from `omega::ProcessorBase`, passing its buses, state type, parameter layout and its `ProductInfo` (display name, type id; see below); it implements `prepareToPlay`, `releaseResources`, `processBlock` and `createEditor`. An instrument derives from `omega::SynthProcessor`, which implements the first three for it. Every state load (the host's, a preset, Init) goes through `ProcessorBase::restoreStateFromXml`, which then tells the host that every parameter may have changed (a program change, so a CLAP host rescans them); a product never notifies the host of a load itself (ruling 2026-12-23).
- **Product identity is passed in, never read from `JucePlugin_*` macros** (ruling 2026-12-23). Those macros name the binary, and in the rack one binary holds every instrument. `ProcessorBase::getName()`, `acceptsMidi()` and friends, and `PresetManager::folder()`, read the `ProductInfo` given to the constructor. `JucePlugin_*` may appear only in a product's `Source/Plugin/PluginEntry.cpp` and in omega-rack; `ProductInfo::name` stays exactly the current product name ("Omega DFAM", ...) so the preset folder `Documents\Omega\Presets\<name>` does not move.
- The host entry point `createPluginFilter()` lives alone in `Source/Plugin/PluginEntry.cpp` in every product: it is a global symbol, and the rack links all four instruments.
- A product's editor derives from `omega::EditorBase`.
- Every parameter is in the APVTS. Parameter pointers come from `ProcessorBase::parameterPointer` once, at construction.
- **On/off parameters are `omega::ToggleParameter`** (`omega-core/Plugin/ToggleParameter.h`, ruling 2026-12-23), never `juce::AudioParameterBool`, which keeps a host's in-between value and so fails state restoration. Instruments add them with `SynthProcessor::addToggle`; only a processor that is not a `SynthProcessor` (the rack) constructs one directly.
- **Extra state replaces, never adds** (ruling 2026-12-30). The tree given to `writeExtraState` is a copy of the live one, which still holds the children of the project loaded last. So whatever appends a child there first removes the one of that type, `state.removeChild (state.getChildWithName (type), nullptr)`, also when it then has nothing to append. Otherwise the old child is found first on the next load and every edit since is lost. A product's processor test loads a state, edits, saves and loads again, and finds the edit.
- **The live state tree has one lock** (ruling 2026-12-23). Anything outside the parameters that reads or writes `apvts.state`'s own properties from the message thread (cable looks, the preset name, any future product property) takes `ProcessorBase::stateTreeLock()`, because a host saves and loads on its own thread. `ProcessorBase` holds it only around `copyState` and `replaceState`. The deadlock rules are in the comment on `stateTreeLock()`; a product's own lock (the rack's `contentsLock`) is never taken while holding it. A shared class that needs the lock is handed the `ProcessorBase`, rather than looking it up.
- All allocation happens in `prepareToPlay`; `processBlock` never allocates, locks, logs or does I/O.

## Patch bay

Each reference instrument is a fixed sound engine plus a sequencer, with a patch bay that lets the user re-route signals between the engine's internal points. The patch bay is generic and lives in omega-core; a product only declares its jacks and wires its engine to them.

**Signal model.** Every jack carries one float per sample, in volts, as on the hardware: audio about ±5 V, CV ±5 V or 0 to +8 V, gates and triggers 0 to +5 V, pitch at 1 V per octave. Audio, CV and clock are one type, so any output can go to any input (a trigger into a pitch input is a legitimate patch). A jack's kind (audio, CV, gate, clock) is only a hint for the editor's colours.

**Jacks.** A product declares a fixed list of jacks: id, panel label, direction (in or out), kind and nominal range. Two virtual outputs exist on every product, a 0 V rail and a +5 V rail, so an input can be tied off or held high.

**Normalling.** An input may have a default source, one of the product's own outputs (on Labyrinth, `EG1` feeds `VCW FOLD`). While no cable is in the input it reads that source; any cable in the input replaces it.

**Stacked cables.** Up to four cables go in one input and add (`PatchBay`: each place is a *lead*; lead ids are the input's id, then `.2` to `.4`). Each is its own parameter, `cable.<lead id>`; only the first is offered to the host for automation. Omega Rack adds the cables from other slots into the input's one external source. A sum bends from 10 V and never passes 12 V; anything not a number becomes silence. Engines only ever call `read` and `isCabled`. The 0 V rail is how a user "opens" a normalled input.

**Cables.** Up to four cables per input (see "Stacked cables"); an output can feed any number of inputs (a mult). Each place for a cable has one APVTS choice parameter holding its source: `Normalled` or one of the product's outputs. Cables therefore save, restore and automate like any other parameter, and need no extra persistence code. The editor draws and edits cables from those parameters.

**Evaluation (audio thread).** The engine runs sample by sample in a fixed module order, writing each output's value into a flat array. An input reads its source's value from that array. A cable from a module that has not yet run this sample reads the previous sample, so feedback patches are legal and cost one sample of delay. At the start of each block the audio thread resolves every input's parameter into an index table (cached atomics, no allocation); during the block nothing is looked up by name.

**Oversampling.** The engine runs oversampled (2x to start) wherever it folds, saturates or ring-modulates, and decimates before the host output. Audio-rate patching makes aliasing a real concern, not a corner case.

**Gates and edges.** One shared edge detector (Schmitt trigger with a rising threshold around 2.5 V) turns a voltage into a trigger or gate for sequencer clocks, resets and envelope triggers.

**Host connections are virtual jacks.** The plugin's audio output is the engine's main output jack. The host transport and MIDI clock feed the product's clock; MIDI notes feed pitch and trigger where the hardware allows it. An optional host audio input would appear as a virtual output, so a user could patch it into an input.

**External inputs** (ruling 2026-12-23, for the rack). Every input also has one external source: a value written from outside the instrument before each engine sample, and switched on or off per input (`setExternal (input, number of cables)`, `writeExternal (input, volts)`, block rate and sample rate respectively; one extra slot per input in the value array, allocated at construction). While an input's external source is on it adds to the input's own cables and replaces its normal (2026-12-25; before, it won over both). The patch bay does not know who writes it: today the rack does (a cable from another slot); the same mechanism would carry a host audio input or a jack in another plugin instance. Internal cables stay APVTS choice parameters, unchanged.

**What stays out of the patch bay.** Hard-wired panel behaviour that is not a jack (an amount knob summing with a CV input, an attenuverter, a switch that reorders the signal path) lives inside the engine and reads the jack's value like any other input.

**Shared building blocks that follow from this** (all in omega-core, generic): the patch bay and jack model, edge detector, clock (internal, host-synced, MIDI-synced, with dividers), oscillators, noise, decay-only envelope, VCA, quantizer and scales. Anything used by only one instrument stays in that product until a second product needs it.

## Audio building blocks (omega-core/Audio)

Owner direction 2026-12-21: oscillators, filters, envelopes and the rest are written once as small reusable blocks, and an instrument's engine only wires them together (through the patch bay). Every block follows one contract so they fit together and can be swapped:

- Plain header-only C++ with no JUCE dependency, so each block has a unit test that measures what it produces.
- `prepare (sampleRate)` once, off the audio thread; `reset()` clears state; no block allocates after that.
- Setters (`setFrequency`, `setCutoff`, `setDecaySeconds`, ...) are cheap and safe to call every sample; they take effect immediately, and the caller smooths them if a jump would click (`Smoother`). An engine plays its knobs through `SmoothedKnobs`, which glides the whole panel over about 5 ms; dividers and sequencer step values are read straight from the settings.
- Audio and CV run per sample: generators have `next()`, processors have `process (in)`.
- Signals are normalised: audio from -1 to +1 stands for the reference instrument's +/-5 V; a block that outputs a control level (envelope) gives 0 to 1 and the instrument scales it to volts. Pitch control is 1 V per octave.
- A new block is written for the second instrument that needs it, or straight away when it is clearly generic (an owner call, as with the wavefolder).

Current blocks: `Oscillator` (sine, triangle, band-limited saw and pulse, phase modulation, hard sync), `ToneNoise`/`WhiteNoise`, `DecayEnvelope`, `StateVariableFilter`, `RingingLadder` (a ladder played as an oscillator, in tune where `LadderFilter` is not), `Wavefolder`, `softClip`, `vca`, `Smoother`, `SmoothedKnobs`, `SwitchFade` (a short crossfade for a panel switch), `DcBlocker` (centres the sound before an amplifier), `CornerRounder` (rounds envelopes and stepped voltages so notes run together without a click; inside both envelopes; every instrument's tests run `Tests/RetriggerClick.h`), pitch helpers. Added for the DFAM, Subharmonicon and Mother-32 (2026-12-22): `LadderFilter` (Huovilainen ladder, low-pass and high-pass taps), `AdEnvelope` (attack-decay, optionally held), `SubDivider` (exact undertones), `ControlMaps` (exponential and octave knob maps). Still to write when needed: ADSR envelope.

### Loudness

**Owner ruling 2026-12-27:** "we want a consistent loudness". Changing presets, or instruments, does not change how loud it is.

- **-20 LUFS, within 2, for every factory preset of every instrument**, playing on its own. LUFS is the broadcasters' measure of how loud a sound is to the ear (ITU-R BS.1770); peaks do not tell. A preset that is all short hits and silence may be quieter, once its peaks are near full scale.
- **Nothing goes over full scale.** Engines end in `softClip`; `SynthProcessor` holds what coming down to the host's rate adds to a peak.
- An engine's own output gain is set so that VOLUME at its default is about right; a preset sets VOLUME for the rest. A new instrument, or preset, is done when `omega-levels-<type>` passes. `scripts/levels.sh tune <type>` works out the VOLUME each preset needs.

## Shared synth shell (omega-core)

The patchable synths (DFAM, Subharmonicon, Mother-32) share `Plugin/SynthProcessor` (2x oversampling, MIDI splitting at the exact sample, cable and button parameters, factory presets from a plain table, host transport), `Plugin/KnobSpec` (one knob table for the engine and the host's parameter list), `Sequencer/TransportClock` (internal, host or MIDI clock), `Sequencer/TuningQuantizer`, and on the screen `UI/PanelEditor` (the panel shell: wood cheeks, printed text, knobs, switches, LED buttons, lights, patch bay). A product supplies its engine, parameter list, presets and a layout in the pixels of the manual's picture. The Labyrinth predates these and has its own processor; **ruling 2026-12-23: it moves onto `SynthProcessor`** before the rack is built (parameter IDs, state and sound unchanged), so all four instruments present one shape to the rack. Its editor may keep its own layout code, but derives from the same bases.

**Engine interface** (ruling 2026-12-23). `SynthProcessor`'s engine hooks are its public interface for anyone that drives the engine, which is its own `processBlock` and the rack. No separate "instrument" interface class: there is one implementer, and every instrument is a `SynthProcessor`.

- `prepareLockstep (double hostSampleRate, int maxBlockSize)` (public, non-virtual): sets the processor's rate and block size, calls `prepareEngine (hostSampleRate * kEngineOversampling)` and re-syncs the buttons. `prepareToPlay` calls it, then builds its own oversampler.
- `beginBlock (numSamples)`, `nextSample()`, `handleMidi (message)`, `endBlock()`: what a driver calls. `beginBlock` is the shell's own (2026-12-24): an instrument supplies `readPanel()`, which the shell holds back while a preset is loading, and `setHostTransport()`. `nextSample()` is the instrument's `tickEngine()` through the output fade, which covers preset loads and an instrument leaving the rack (`fadeOutToLeave()`, `isSilenced()`, `fadeIn()`).
- `patchBay()` (new, pure virtual, public): the engine's patch bay, so a driver can read any output and write external inputs.
- `kEngineOversampling = 2`: **one engine rate for the whole family.** Lockstep needs every instrument at the same rate; a product that wanted more would have to raise it for all.
- **Mono and stereo** (owner, 2026-12-26): `nextSample()` gives a `StereoSample`, one value for each ear. An instrument whose sides can differ says so with `isStereo()`, a fixed answer; the others return a plain float, sound exactly as before and are decimated once, not twice. A mono host output gets half of both sides added, so a sound in the middle keeps its level. Jacks stay mono: a stereo instrument has a left and a right mix jack.
- **Separate outputs** (owner, 2027-01-02). A drum machine gives `SynthProcessor` a name for each of its sounds: each becomes a stereo output of the plugin, off in the DAW until it is wanted. Its engine owns a `SeparateOutputs` (`omega-core/Audio`), hands it each sound on its way into the mix and mixes what comes back; `separateSounds()` shows it to the shell. The switch is OUTPUTS: MIX / SEPARATE in the top bar, not on a panel, since no original has it, and is missing from the Standalone (one sound card output) and the rack (the mixer's OWN OUT). It is the state property `separateOutputs`, not a parameter: a project keeps it, a preset leaves it alone, and a project from before it opens as one mix. A sound in its own output is as loud as it was in the mix, but before what the mix goes through (filter, reverb, drive); what a send effect makes of it stays in the mix, and so does a sound whose output the DAW has off. VST3 hosts say which outputs are on; CLAP has them all there always.
- **Whose tempo** (owner, 2027-01-02). While an instrument goes by the DAW, `followedTempo()` is the DAW's and its panel shows that: on the knob `tempoKnobId()` names, which cannot be turned meanwhile, and on its digits or screen. A knob in steps a second stays put and its words say the tempo.
- Host transport: the driver gives each instance a play head with `setPlayHead()` each block (as `juce::AudioProcessorGraph` does), so `getHostTransport` works unchanged. The rack's is its own `RackTransport`: the DAW's position while there is one, else the rack's tempo and PLAY / STOP, so to an instance in the rack there is always a host, in the Standalone too. `canSyncToHost()` reads a flag the driver can set (`setCanSyncToHost`), not the instance's own `wrapperType`, which is meaningless for an instance the rack creates.

**The play state is the DAW's** (owner, 2026-12-27: "All plugin versions take their play state from the DAW. Loading a plugin into a running DAW project will load playing, in time and position too"). The shell keeps the rule, so a new instrument gets it by calling one function.

- In a DAW an instrument plays exactly while the transport does. A new instance, a loaded project or an instrument put into the rack while the song runs comes in at the step it would be on had it played from the start of the song.
- With HOST SYNC off the instrument keeps its own tempo, and still starts and stops with the DAW.
- RUN or STOP on the panel takes one instrument out while the song plays; pressed again it comes back in place. It stays out until then, also when the DAW stops and starts.
- A preset, Init included, never starts or stops the sequencer: `restorePreset` keeps the running state there was.
- A preset loaded while the song plays is on the song's step too. An engine that counts its own way through the song overrides `rejoinHost()` with its clock's `rejoin()`, which waits until the pulse now sounding is over, so that no step is played twice.
- The standalone apps have no DAW (the rack's Standalone leads its devices itself: docs/rack/design.md, "Tempo and play"): they open stopped, whatever was saved, and wait for RUN or a MIDI clock.
- An instrument with a "run" parameter (on by default) passes it through `mayRun()` in `readPanel()`, and its panel uses `runIsOn()`, `toggleRun()`, `startSequencer()` and `stopSequencer()`. One that keeps its running state in the engine (Mother-32, Subharmonicon) uses `runningAfterLoad()`, `transportPlays()`, `publishRunning()`, `writeRunning()` and `readRunning()`.
- Checked for every instrument by omega-rack-tests, "the play state is the DAW's".

**Note sequencing** (ruling 2026-12-29). The Mother-32 and the Grind have the same kind of sequencer: 64 patterns of up to 32 steps, each with note, gate length, ratchet, rest, accent and glide. The parts are shared, taken out of the Mother-32 before the Grind's are written; its sound and saved state stay as they are.

- `Sequencer/NotePatterns.h`: the pattern memory, byte for byte the Mother-32's (its saved states hold those bytes).
- `Sequencer/NoteSequencer.h`: the play head. A clock pulse goes in; the step, its gate with ratchets and ties, swing, hold, reset and the place in the song come out. The clock stays the engine's `TransportClock`.
- `Sequencer/Arpeggiator.h`: which held key is next, by order and octave range, over `HeldKeys`. Taken from the MonoPoly. The Pro-1 keeps its own: it turns round only at the ends, whatever keys come and go.
- `Persistence/StateHandOff.h`: hands plain data between the audio thread and saving or loading; the audio thread only tries the lock.
- What the panel's keys do stays in each product's `Source/Sequencer/`: the key layouts differ.

**Sample playing** (ruling 2026-12-29, for the Volca Sample; written 2026-12-30).

- `Audio/RateConverter.h`: from an engine part with a fixed rate of its own to the engine's rate, for any number of channels. Used by the Grind's `MacroOscillator` and the Volca Sample's engine.
- `Persistence/SampleBank.h`: the player's own samples in numbered places. It reads the file, makes it mono at the machine's rate and 16 bits, and saves it, all off the audio thread. The audio thread takes a new one by an atomic pointer (`takeNew`, once a block), lets go of the old one at once (`CutTail` hides the join), and hands it back; the product's timer calls `tidy()` to free it. A place's own sound is made the first time it is needed (`ensure`), never on the audio thread. In the state each is FLAC in base64, encoded once when it is loaded, with its name; the product sets the limit in bytes. The engine sees only a span of samples, never the bank.
- Our own recordings are made in code with `StruckSound`. The tools are shared; each product's recipes stay in its `Source/Audio/<Prefix>Recordings`.
- The Volca Sample's steps are a `DrumSequencer` played by `DrumPlayer`, with `PulseSteps` for SYNC IN. Two things it needed are in `DrumSequencer` for every machine, off by default: steps left out of a pattern (`setSkipped`; it closes up over them), and songs (`setSong`: up to 16 patterns in order). `pulse()` and `place()` both follow them, so the host's timeline still says which step it is.
- **A sound kept in the sequence.** Its parts' knobs belong to the sequence, as on the original. The sequence's memory is the truth: the audio thread plays from it, and changes sequence without waiting for the window. The parameters are the panel for the sequence now chosen: one that moves is written into it, and after a change of sequence the message thread sets them to match, which the audio thread does not take for an edit. The state also says which sequence the parameters were showing. That one's knobs are saved only as the parameters, and on loading are written from them into the memory. The memory (`VolcaSampleMemory`) is made of atomics, as `DrumSequencer` is: any thread reads and writes it at any time, so it needs no `StateHandOff`. `VolcaSampleState` saves it; the steps are saved by `DrumPatternState`.

**Tracks that run by themselves** (ruling 2026-12-30, for the Omega Boom Chick; written). `DrumSequencer` keeps one bit a step and one step clock for all voices. A machine whose tracks each have their own length and clock division, and whose steps carry values (shift, roll, chance), uses a second shared sequencer; `DrumSequencer` is not widened for it, and the machines on it do not move. All of it is in omega-core, as nothing in it belongs to one product, and JUCE-free but for the saving.

- `Sequencer/TrackSequencer.h`: the patterns, the song and the play head. The number of tracks and patterns is given by the product (template arguments), so nobody carries another machine's memory.
- `Sequencer/TrackPlayer.h`: where the time comes from (host, MIDI clock, CLOCK socket, own tempo), as `DrumPlayer` is for `DrumSequencer`. It uses `TransportClock` and counts its pulses, placed by its timeline lock; it does not get a clock of its own.
- `Persistence/TrackPatternState.h`: saves the patterns that are not empty.
- **A step is one atomic word** (`TrackStep` packed into it), so it is never half written, and any thread may edit. A track's settings are atomics beside its steps.
- **Position is worked out, not counted.** The player gives a place in the song; each track finds its own step, and how often it has been round, from that place, its division and its length. So tracks of different lengths stay in place whatever the host does, and "repeats n to m of k" follows from the times round. Under a MIDI clock or the CLOCK socket the place between two pulses is timed from the last two; it never goes back, except when the timeline jumps.
- **A step can come early**, by half a step and more with humanize, so the next step is looked at before its time. Shift, swing, quantize and humanize only move the moment a step sounds, never which step it is. On step 1 from a standstill an early step sounds at once. After a jump nothing sounds twice.
- **Luck is worked out from the count of the clock** (chance and humanize), not thrown: the block size changes nothing, and a song written to a file sounds the same each time.
- What the maker saves with a sequence (length, division, swing and so on) is in the pattern; what stays when the sequence changes (mutes, tempo, clock source) is a parameter.
- Making patterns (Euclid, random) is plain functions in omega-core that return a pattern; what the keys do stays in the product.

**Sequencers with no sound of their own** (ruling 2026-12-30, before the Omega SQ-1, the third with rows of knobs; to be written with it). The 1601, the BQ-10 and the SQ-1 derive from `Plugin/SequencerProcessor`, keep time with `Sequencer/StepClock` and carry volts in a `PatchBay`. What the first two each wrote for themselves moves into omega-core before the third is written, and they move onto it with their behaviour unchanged:

- `Sequencer/StepClock.h` also takes over whether the sequence runs: START, the DAW's transport and joining the song in its place. The bass line machines (`Audio/BassLineEngine.h`) hold the same code and move too.
- `Sequencer/RowNotes.h`: a row's voltage and gate as a MIDI note, with the short wait that lets a cable to RESET act first, and `noteFromVolts` (0 V is note 36).
- `Sequencer/Random.h` gains `luck`, taken out of `TrackPlayer`: chance worked out from the place in the song. The 1601 and the BQ-10 keep their own random orders, as another would change songs already made with them.
- Scales are `Sequencer/Quantizer.h`; `TuningQuantizer` is for the Subharmonicon's tunings and has no minor. A slide is `Audio/Smoother.h`.
- The order of the steps, what the keys do and the panel stay in each product.

**Sequences with motion** (ruling 2026-12-30, for the Korg volca range; to be written before its second device, and the Volca Sample moves onto it with its sound, parameters and saved state unchanged). Owner's rule for the range: single sequences of 1 to 64 steps, motion on all 64, LENGTH and page keys on the strip under the sixteen keys.

- **`DrumSequencer` and `DrumPlayer` say which step it is on every one of them**, the note-playing ones too: length, steps left out, jumps, swing, songs, the DAW's place, MIDI clock. Everything else a step holds lies beside it, by the same pattern and step numbers. There is no new play head.
- `Sequencer/MotionMemory.h`: `MotionMemory<patterns, voices, lanes>`, a byte a step (0: the knob is left alone; 1 to 128: its place), atomic, with copying, doubling and clearing. `MotionRows<lanes>` is one voice's rows as plain data. A knob that moves within a step has a second lane for where it ends.
- `Sequencer/MotionPlayer.h`: records a turned knob for once round and plays it back, in shares of the knob's travel (0 to 1); the product turns a share into its own units. It never writes a host parameter.
- `Sequencer/StepNotes.h`: `StepNotes (patterns, lines, notesPerStep)`, attached to the `MotionSequencer` so its notes are copied and doubled with the steps. A `StepNote` is one atomic 32-bit word: note 7 bits, velocity 7 (0: no note), length 10 (sixteenths of a step, up to 64 steps), lateness 6 (64ths of a step, for recording as played), slide, accent. Whether the line sounds on a step is the `DrumSequencer`'s bit for that line, so a step switched off keeps its notes.
- `Sequencer/StepNotePlayer.h`: notes on and off from those, slides, and recording from the keys. Which voice plays a note is the engine's.
- `Persistence/MotionState`, `Persistence/StepNoteState`: write and read the rows of one pattern and voice on a tree node the product gives, with the names it gives; steps stay in `DrumPatternState`. Read everything first, then write it into the memory.
- `Plugin/MotionProcessor`: a `SynthProcessor` with what the range's window and saving need: the sequencer, the step playing, the sequence shown, the shared parameters (sequence, run, hostSync, record, syncRate), MIDI clock, and knobs turned since the last block (a load is not a turn). It holds no sound and no mixer. `DrumMachineProcessor` (32 patterns, a mixer, loudness by key) and `BassLineProcessor` (one maker's bass line machine) are not for this range.
- `UI/TouchKeyEditor`: a `PanelEditor` over a `MotionProcessor`: sixteen touch keys with their lamps, FUNC, the LENGTH / DOUBLE / page strip, active steps, jump, step recording, and a held step whose knobs are for it alone. The product gives the places, what a key does otherwise, the words for its display and the hints. Black keys are the product's.
- `UI/NoteKeyEditor`: a `TouchKeyEditor` whose keys are also a keyboard, for the machines that play notes: slides, accents, step recording, a note for an empty step.
- `Sequencer/NoteText.h`, `Sequencer/SequenceWriter.h`: a product's own sequences, written as text ("A1 . C2~ D2").
- **What stays in the product:** knobs, sounds, samples, songs and the panel. Sounds kept in the sequence (`VolcaSampleMemory`, and the parameters standing for the sequence shown) stay in the Volca Sample until a second device keeps its sounds that way; they move then, before that copy is written.
- `NoteSequencer` stays with the Mother-32 and the Grind: one note a step, 32 steps, saved byte for byte.

**Bass line machines** (ruling 2026-12-30, for the Omega TB-303; to be written with it). The TD-3, the TD-3-MO and the TB-303 share `BassLineProcessor`, the sequencer and its patterns, all in omega-core under `omega::bassline`.

- **`Model` gets a third value, `original`**, and `Where` becomes one bit for each model, so `has()` is a test of a bit. A choice between two models written as `m == plain ? a : b` gives the third the second's; every one becomes a table with a row for each model.
- **`Audio/BassLineCircuit.h`** is the voice of all three, worked out from the original's published circuit values. It is made for one `Model`; what the other two add (pedal; sub oscillator, soft attack, filter FM, overdrive, sweeps, muffler) runs only in theirs. The engine keeps the clock, the pattern, the gate, the keys and the sockets.
- **`UI/BassLinePanel`** is a `PanelEditor` with what the keys, words and lights do on every machine and no places. `BassLineEditor` derives from it and stays the TD-3 pair's layout. `Tb303Editor` and `Tb303Print`, in the product, are the TB-303's.
- What the original has not got (a random pattern, for one) is not on its panel, and its sockets are those its picture shows.

**The MicroComposer** (ruling 2027-01-01, for the Omega MC-202). One synth voice and two channels of notes written as lists, not as a row of steps. `Mc202Processor` derives from `SynthProcessor` and is in the rack's synths.

- **In omega-core:** `Audio/OtaLadder.h`, a low-pass of four OTA stages (the IR3109 kind), beside the transistor and diode ladders. It names no product and has no parameter ids. How much signal and resonance the MC-202 gives it stays in the voice.
- **In the product:** `Mc202Voice`, `Mc202Engine`, `Mc202Memory` (the two lists), `Mc202Player` (where each channel is, and its gate) and `Mc202Composer` (what the keys do in each mode, and what the display says). All of these are JUCE-free and tested without a window. The lists move to omega-core when a second product wants them.
- **The memory belongs to the audio thread.** It is plain data of a fixed size. The window sends keys through an `ActionQueue` and reads the display from what the engine publishes, so taps and real-time recording are timed where the clock is. It is saved with `StateHandOff`, with a version number and only after it was checked on reading.
- **Place is worked out, not counted:** from the song's place and the events' lengths, for each channel alone, so the DAW may jump and a render repeats.
- **What is a parameter:** every fader, knob and switch, and `run`. The notes, and whether they go round, are the extra state. The mode, the channel shown and the place being edited are not saved.
- **Sockets**, as on the original's back: `syncIn`, `syncOut1`, `syncOut2`, `kybdCv`, `kybdGate` (EXT KYBD, in), `synthCv`, `synthGate` (BUILT-IN SYNTH, out), `extCv`, `extGate` (EXT SYNTH, out) and `out`. None for tape, calibration, power or phones.
- **The second channel also goes out as MIDI notes**, with `sendNote` and `sendingNotes()`, as the Boom Chick's tracks do. The first channel plays the voice and sends none.

**The Drumtraks** (ruling 2027-01-01, for the Omega Drumtraks; to be written with it). Patterns are lists of hits at 24 ticks a beat, 1 to 99 measures of any time signature, recorded as they are played. `DrumtraksProcessor` derives from `SynthProcessor`, is mono, and is in the rack's drums.

- **Not on `DrumSequencer`, nor on `DrumMachineProcessor`,** whose 32 patterns are rows of steps and whose mixer, wave designer and sends this machine has not got. Every drum machine that has steps still uses them.
- **Shared, used as they are:** `SteppedSample` with `MuLaw.h` (every channel's converter is the companding AM6070, as the LmDrum's) and `CutTail`, `StruckSound`, `LadderFilter`, `ResonantLowPass`, `TransportClock`, `StateHandOff`, `ActionQueue`, `DigitDisplay`.
- **In the product:** `DrumtraksEngine`, `DrumtraksCircuit`, `DrumtraksRecordings`; `DrumtraksMemory` (patterns and songs), `DrumtraksPlayer`, `DrumtraksRecorder` and `DrumtraksComposer` (the keys, the two menus, what the displays and lamps say). All JUCE-free.
- **New in omega-core with it:** `Sequencer/KeyMove.h`, a panel key going down or up, and whether it was pressed together with another, out of the MC-202's processor.
- **The MC-202's memory, player, recorder and composer stay its own.** Both are lists of events, but there an event lasts until the next and the list is one voice; here a hit has a place in its pattern and no length. A common class would be a few lines round a sorted array.
- **The channels' filters,** from the schematics, which the service text does not match everywhere. What sets them is in `DrumtraksCircuit`.
  - *1 (bass) and 3 (toms):* a CEM3320, four stages without resonance, on `LadderFilter`. The tuning moves its cutoff, and so does an envelope that begins when the counter passes 64. That envelope is the product's own: the LmDrum's opens for a fixed time after a hit.
  - *2 (snare, rim) and 5 (hi-hats):* a fixed low-pass of two poles, on `ResonantLowPass`.
  - *4 (cymbals) and 6 (claps to cabasa):* one fixed pole. Channel 6 has no CEM3320, though the service text says it is like channel 1.
- **The hi-hats' loudness** is held by a capacitor behind a diode, and pulled down for the closed one once the counter passes its mark. This too is the product's.
- **The memory** is the audio thread's, of fixed size and saved with `StateHandOff`, as the MC-202's: one pool of hits shared by all patterns, and the songs. It is full when the original's would be.
- **What is a parameter:** volume and tuning of each drum (0 to 15), tempo, the two volumes, host sync and `run`. The two knobs marked PER INSTRUMENT are not parameters themselves: they turn those of the drum held. The patterns, the songs, which of them is chosen and whether a song plays are the extra state; the menus and a half-typed number are not saved.
- **Place is worked out, not counted:** the song's place, modulo the pattern's length in ticks, or through the entries of a song. Swing moves a hit when it is played, never where it is kept. Following the host, a song's tempo changes do nothing.
- **No sockets and no single outputs,** as on the other drum machines: the original's are on its back and its front does not name them. It sends no MIDI notes.

**The SP-12** (ruling 2027-01-01, for the Omega SP-12). `Sp12Processor` is a `RecorderProcessor`, mono, in the rack's drums, with the Drumtraks' split into files. What the Drumtraks' ruling says of the memory, the place in the song, sockets and MIDI notes holds for it too.

- **Out of the products and into omega-core first,** each with the products named moving onto it in the same step, their sound and saved bytes unchanged:
  - `Persistence/SoundFile`: a sound file read, made mono and brought to a rate (`readSoundFile`, and `resampled`), out of `SampleBank`, which uses it. The product gets the values before they are stored, to cut them to the room left and make them 12 bits.
  - `Audio/StepHold.h`: a converter that holds each value, its edges placed between samples, out of `SteppedSample`. There the counter's clock is the pitch; the SP-12's clock is fixed and its counter skips or repeats values, so only the holding is common.
  - `ResonantLowPass::sallenKey`, the corner and Q of an op-amp stage from its parts. The BMX's and the Drumtraks' own versions go, and so does the Drumtraks' `Pole`, for the `OnePole` already in `DrumCircuit.h`.
  - `Audio/ClickPulse.h`: the metronome's pulse of the LmDrum, the BMX and the Drumtraks.
  - `Sequencer/Swing.h`: where a tick falls when the first half of each beat is stretched, and back again. Ticks to a beat are given to it; both machines have the same six amounts.
  - `Sequencer/HitList.h`: the hits of many patterns one after another in one array, kept in order: insert, take out, append. It works on the product's array and counts, so a saved memory keeps its layout. How much room a hit takes is the product's.
  - `Sequencer/HitRecorder.h`: a hit played by hand put on the nearest place allowed, and not sounded a second time when that lies ahead.
  - `Plugin/RecorderProcessor.h`: the shell of a machine whose keys write its own memory (MC-202, Drumtraks, SP-12): keys in, MIDI in, memory out and back.
  - `UI/CharacterScreen`: rows of characters with a cursor and signs of a product's own, on `PixelScreen`, whose letters it uses.
- **In the product:** the circuit and its filters' envelopes, the recordings, `Sp12Sampler`, what a segment, a song and a mix hold, the player, the composer. Songs differ too much from the Drumtraks' to share a player.
- **Its clock is `BeatClock`,** not `TransportClock`: it counts finer than MIDI clock's 24 pulses, and `BeatClock` fills in what lies between them.
- **Sampling.** The plugin has one input bus, SAMPLE IN, mono or stereo and added together: in a DAW off until it is used and marked as a side input, in the standalone program on.
  - The input reaches the engine by the hook below ("Sound coming in from the host"). It is heard only by `Sp12Sampler`, never in the output, so it cannot feed back.
  - `Sp12Sampler` is the original's input: GAIN, its filter, 12 bits at its own rate, into a buffer made in `prepare`. The audio thread says when it is done; the processor's timer puts it in the `SampleBank` and frees the buffer. So nothing is converted afterwards.
  - In the rack there is no input yet: sounds are loaded from files there, and SAMPLE says so on the display. When the rack gets an input (its design.md, "Later"), it calls the same hook.
- **User sounds** are in a `SampleBank` of eight places, whose own sound is empty. They are saved in the project as the Volca Sample's are (FLAC). Cutting is settings until the player makes it permanent.
- **State.** Two parts, each with a version: `kit` and `segments` (segments and songs). `playersOwn()` names `segments` and `samples`, so a preset brings a kit and leaves those alone. Parameters: the eight sliders, the two volumes, gain, tempo, host sync and `run`. A slider changes what the panel stands on only when it moves, and loading a project is not a move.
- **No single outputs,** as on the other drum machines. Which channel a sound plays on still matters, as it chooses the filter.

**The grid sequencer** (ruling 2026-12-30, for the Omega OXI ONE MKII). Eight sequencers, each in one of nine modes, on a 16 by 8 grid; no sound of its own. `OxiOneProcessor` derives from `SequencerProcessor` and is a sequencer in the rack like the others.

- **What is a parameter:** tempo, swing, run, clock source, and per sequencer mute, transpose and the modulation knobs. Everything else (patterns, modes, scales, channels, what each socket carries, songs) is one versioned tree in the extra state.
- **Neither whole documents nor commands.** The patterns can be megabytes, so `StateHandOff`, which copies everything on the audio thread, is not used.
  - *A step* is edited in place, from any thread: each step's word is atomic, as in `DrumSequencer` and `StepNotes`. Fields that must agree share a word.
  - *A whole pattern* (load, paste, undo, clear, change of mode) is swapped: `Sequencer/PatternShelf.h` holds an atomic pointer for each place, the new pattern is made off the audio thread, and the old one is freed there once the audio thread has let go of it (as `SampleBank` does). An empty place is no pattern at all. Writers take a lock among themselves; the audio thread never does.
  - *A small fixed queue* carries only what happens at a moment: notes played on the pads, launching a pattern, a jump.
  - The pattern being recorded into is made before recording can start, since the audio thread cannot make one.
- **Saving:** one child per pattern that is not empty, with its sequencer, place and mode, and only the rows that are in use; read and checked in full before anything is swapped.
- **Place is worked out, not counted**: repeats, accumulators and chance (`luck`) come from the place in the song and the times round, so the DAW may jump and a render repeats. A mode whose next step depends on the last starts afresh at its pattern's start.
- **Every mode of every sequencer is made in `prepare`**; changing mode allocates nothing.
- **In omega-core:** `PatternShelf`; `UI/PadGrid` (lit pads in any colour, pressed, held and dragged); `UI/PixelScreen` (a small screen drawn from a grid of dots). None knows a mode. Time, scales, chance, held keys and arpeggios are the family's own `TransportClock`, `Quantizer`, `luck`, `HeldKeys` and `Arpeggiator`.
- **In the product:** the pattern, the nine modes, modulation lanes, songs, what the pads and keys do in each view (JUCE-free, tested without a window), and the panel. A mode moves to omega-core when a second product wants it.
- **Notes.** It calls `sendNote` itself; `playRow` is for rows of one note. `SynthProcessor` changes for it: room for a full block's notes is reserved, and when that is full a note-on is dropped, never a note-off, and nothing is allocated; `sendController` beside `sendNote`, with the modulation lanes. Two tracks holding the same note on one channel are counted (`HeldNotes`), so the first to end does not cut the other.
- **Sockets:** `cv1` to `cv8`, `gate1` to `gate8`, `cvIn1`, `cvIn2`, `clockIn`, `clockOut`, and only what the picture shows. A cable carries the socket, whatever is assigned to it. 0 V is note 36, as elsewhere.
- **In the rack** it is one device in one sequencer slot, never eight. Sequencer n sends on MIDI channel n at first, which is the channel sound slot n listens to.
- **Notes inside the rack** (new, for every sequencer; a stage of its own in omega-rack). Today a slot's notes go nowhere there: only cables do. Chords need notes, so a sequencer's slot gets a switch, NOTES TO SLOTS, saved with the rack and off unless turned on, so that old racks do not change. On, its notes go to the sound slots by their MIDI channel setting, one engine sample later like a cable, and never to another sequencer. `sendNote` then hands the note to whoever drives the engine instead of the host's buffer; omega-core does not say who that is.

**The 64-pad sequencer** (ruling 2026-12-30, for the Omega SQ-64). Three melody tracks and a drum track of sixteen, on four rows of sixteen keys; no sound of its own. `Sq64Processor` derives from `SequencerProcessor` and is one device in one sequencer slot of the rack. What the grid sequencer's ruling says about parameters, edits, saving, place, notes and the rack holds for it too.

- **Out of the OXI ONE and into `omega-core/Sequencer/` first**, as both need them; the OXI ONE moves onto them, with its sound and its saved numbers unchanged:
  - `Cell.h`: one atomic value any thread may read or write.
  - `NoteSet.h`: up to eight notes in one word (`Notes` there).
  - `ScaleOnRoot.h`: degrees and snapping, given a scale's notes as bits. The tables of scales stay in the products, as rows of the `ScaleInfo` in `Quantizer.h`; there is not to be a second `ScaleInfo`.
  - `StepOrder.h`: which step comes after so many (forwards, reverse, both kinds of there-and-back, random, wandering), as a function of the count. The wandering takes its weights (stay, back, on, skip one), as the SQ-64's are its own.
  - `StepConditions.h`: a chance in percent, or the n-th of every m times round and its opposite. What the OXI ONE's FLOW key does is "while a key is held" there.
  - `ActionQueue.h`: the fixed queue from the window to the audio thread, for any kind of action.
  - `HeldNotes.h`: how many hold each note of each channel, so that the first to end does not cut the others.
  - `StrikeGate.h`: a gate that falls for a moment when a new note follows at once, and may be upside down.
  - `BeatClock.h`: the beat now from a `StepClock`, and whether it jumped.
  - `Persistence/CellText.h`: a group of cells as one line of text, and back within limits.
- **Used as they are:** `PatternShelf`, `StepClock`, `luck`, `PixelScreen`. Not `DrumSequencer`, `TrackSequencer` or `NoteSequencer`: here every line has its own choice of sixteen patterns and its own length, speed and order, and a step holds eight notes.
- **Nineteen lines, one kind of pattern.** Each line has a place in the `PatternShelf` and sixteen saved patterns of 64 steps. A drum line uses one note.
- **Its own, though the OXI ONE has something like it:** the pattern and its step's words, the engine that plays them, slices, the loop (a range or any steps, with luck), the modulation lane, chains, the arpeggio, the sockets' settings, and everything the keys, knobs and screen do. The two instruments work differently there, and one class for both would be harder to read than two.
- **The keys** are flat rubber keys with a bar of red light, not the OXI ONE's squares framed in colour: a look for `omega::ui::LitKey`, not `PadGrid`. How it looks is the `ux-steward`'s.
- **Projects.** The one being played is in memory. The other 63 are kept as they were saved, as trees that the window's thread reads when one is loaded; the audio thread never sees them. All are in the plugin's state, empty ones left out: `PROJECT` children, each with `PATTERN` children (line, place), and the one being played beside them, since an edit is not a save.
- **Sockets:** `modA`, `pitchA`, `gateA`, the same for B and C, `trig1` to `trig8`, `syncIn`, `syncOut`.

**Sound coming in from the host** (ruling 2026-12-30, for the Omega Volca Mix, which the owner has since dropped; the first point is written with the Omega SP-12, the others wait for an instrument that needs them).

- `SynthProcessor` gains optional audio inputs, off for everyone else: a constructor that takes the buses, and one hook that hands the engine the inputs' samples at the engine's rate just before each `tickEngine()`.
- The input buses are the stereo channel (the main input) and the two mono channels (extra inputs, off until the host uses them). Each feeds its channel's socket as its normal, so a cable replaces it.
- In the rack there are no host inputs: cables from other slots feed its sockets, and its sound comes out on its own slot's channel. It never replaces the rack's mixer, and shares nothing with `RackMixer`. An instrument patched into it is still heard on its own channel until that is muted, which does not silence the cable.
- It plays no notes and has no step sequencer. Its clock is a `TransportClock` with a SYNC socket, and follows the DAW like any other.

## Hosting instruments: Omega Rack

Owner decisions 2026-12-23: product "Omega Rack"; eight slots, each holding any Omega instrument (DFAM, Mother-32, Subharmonicon, Labyrinth, SDS-3) or nothing, the same instrument allowed in several; Omega instruments only, no third-party plugin hosting; cables between instruments' jacks; the plugin has multiple outputs; a basic mixer (level, pan, mute, solo per slot, and master) in both plugin and Standalone, feeding the main stereo out; macros for DAW automation later, not ruled out now. Behaviour and stages are in [rack/design.md](rack/design.md); the structural rules are here.

- **The rack compiles the instruments in; it does not host plugins.** It is not built on `juce::AudioProcessorGraph`, which runs nodes a block at a time (a block of delay on every cable between instruments) and forbids cycles; Omega patches need feedback.
- **Lockstep.** Each slot holds that product's own `SynthProcessor`, not connected to a host: the rack uses its APVTS, state, presets and editor, and drives it through the engine interface above, never `processBlock`. Every engine sample the rack copies each cross-instrument cable's source (the previous engine sample of that output) into its destination's external input, then ticks the slots in order. Every cable between instruments therefore costs exactly one engine sample, whatever the slot order, the same feedback rule as inside one patch bay; moving an instrument to another slot never changes its sound. MIDI is split at its exact sample as in `SynthProcessor::processBlock`.
- **Placement.** Everything that exists only because there is a rack lives in `omega-rack/` under `omega::rack`: the slots, the instrument registry, the cross-instrument cables, the rack's own jacks, the mixer, the rack processor and editor. omega-core gains only what lets an instrument be driven from outside (product identity, the public engine interface, external inputs, transport forwarding). The registry names the products, so it can never be in omega-core. If a second product ever needs the mixer or slot model, it moves to omega-core then. The effects themselves are generic and live in omega-core from the start.
- **Instrument type ids** are the product namespace names: `dfam`, `mother32`, `subharmonicon`, `labyrinth`, `sds3` (`ProductInfo::typeId`). Stable once released; a saved rack names its instruments by these.
- **Cables between instruments are rack state, not host parameters.** A cable is `{ source slot, output jack id } -> { destination slot, input jack id }`, by the jacks' stable string ids. The set of possible cables depends on which instruments are loaded, so it cannot be a fixed parameter list (the host's list is fixed when the plugin loads); they are saved as extra state, like a sequencer's pattern. Plugging one into an input that already holds an internal cable clears that internal cable parameter. A cable whose jack no longer exists (the slot's instrument changed, an old save) is dropped.
- **The rack's own jacks** are a `PatchBay` like any instrument's: eight inputs OUT 1 to 8, each normalled to its slot's main output, which feed both the mixer channel and the plugin's aux output of the same number. Panel labels are the `ux-steward`'s call.
- **Outputs.** Main stereo out is the mixer. Eight aux outputs, one per mixer channel: a channel plays in the main out or, with its OWN OUT on, on its own aux output after its level, pan, mute and solo, never both; back in the main out if the host has that output off (docs/rack/design.md, "Outputs"). Decimation from the engine rate is the rack's, one per output in use, two for a stereo instrument. Its OUT jack carries both sides while it plays its own slot; a cable plugged into that jack replaces them with one signal. The mixer's PAN is a balance on a stereo channel. Standalone uses the main out.
- **Host parameters are a fixed list that never depends on what is in the slots.** Mixer: `mix.<n>.level`, `mix.<n>.pan`, `mix.<n>.mute`, `mix.<n>.solo`, `mix.<n>.ownOut` for n = 1 to 8, and `master.level`; the mixer page's follow the macros ("The rack's mixer page"). A new version may add parameters, only at the end of the list; none is ever removed, moved or given another range. Macros: a bank of 16, `macro.1` to `macro.16`, declared from the rack's first build and doing nothing until macros are built, so no saved project ever sees the list change. A macro's mapping (which slot, which parameter, what range) will be rack state, not a parameter. Instrument parameters are never host parameters of the rack; macros are the only way the host reaches them.
- **Rack state** = the rack's APVTS (mixer, macros) plus, as extra state, per slot the type id, MIDI channel (1 to 16 or omni) and that instrument's own `stateAsXml()`, and the cable list. Rack presets use the shared `PresetManager` (folder `Omega Rack`); each slot's own preset bar still reads and writes that product's preset folder, so presets are shared between a product plugin and the rack.
- **Cable layer** (ruling 2026-12-23, stage R3; the look is in [design-ui-family.md](design-ui-family.md), "Across panels"). The editor's view of cables is an abstract `omega::ui::CableModel` (`omega-core/UI/CableModel.h`), and `PatchPanel` works only through it, so the one shared component draws one patch bay or a whole rack.
  - *What a model is.* The jacks of one or more patch bays numbered as one flat list (inputs and outputs, each knowing its bay and its bay-local index), and per lead (a place for a cable in an input): its choice in the `PatchBay` encoding (0 normalled, 1 the 0 V rail, 2 the +5 V rail, 3 + flat output), colour, stack link (the flat input it is stacked on, or none), stack order, label, `canPatch (output, input)`, and one change callback. Message thread only. Flat numbers are rebuilt whenever a bay is added or removed and are never saved; what is saved stays jack string ids.
  - *`omega::ui::ParameterCableModel`* (`omega-core/UI/ParameterCableModel.h/.cpp`): one bay over one APVTS, holding exactly today's storage (the `cable.<id>` parameters and the `cableColour.<id>`, `cableFrom.<id>`, `cableOrder.<id>` tree properties) and today's listening. A stand-alone instrument's panel uses it and does not change. It lives in `UI/`, not `Modulation/`: colour, stacks and labels are editor state, and `Modulation/` holds the audio-thread routing (`PatchBay`), which does not know the editor exists.
  - *`omega::rack::RackCableModel`* (`omega-rack/Source/UI/RackCableModel.h/.cpp`): every loaded slot's bay plus the rack's own jacks. A cable whose ends are in one slot goes to that slot's own `ParameterCableModel` (one per slot, owned by the rack model; the storage code is never copied); a cable between slots or into a rack OUT jack goes to `RackProcessor`'s cable list, which then republishes its audio-thread table as now. `RackCable` gains `stackSlot` and `stackJack` (the input it is stacked on; empty jack id for none) and `order`.
  - *Stacks that cross stores.* An instrument's tree only ever names its own inputs. A same-slot cable stacked on an input in another slot keeps its parameter in the instrument but its link in the rack's cable list (a rack-side entry that carries a link and no source). Stack order on a jack mixes both kinds, so inside the rack every new cable takes its `order` from one rack-wide counter, in whichever store it lands. A link whose input disappears (the slot's instrument changed) is dropped and the rope draws from its output again; a link is only drawing.
  - *Jacks-only panels.* `PatchPanel` has a jacks-only mode: it draws its jacks but no cables, takes no mouse events, and reports each jack's centre. `EditorBase` gains `virtual PatchPanel* patchPanel()` (null by default; `PanelEditor` and the Labyrinth's editor return theirs), so the rack switches a slot's panel to jacks-only and maps its jack centres into the layer without naming any product's editor class. The rack window owns one `PatchPanel` over the slot stack and rack panel, built on its `RackCableModel`.
  - *Boundary.* omega-core gains `CableModel`, `ParameterCableModel`, the jacks-only mode and `EditorBase::patchPanel()`, all generic; nothing in omega-core says rack, slot or a product. "Says" means code: a symbol, a parameter or jack id, or behaviour that only makes sense in the rack. A comment may name the rack as the user a shared hook was made for, and the rack window's colour, size and timing tokens live in `omega-core/UI/Theme.h` like every other token (the shared-LookAndFeel rule); neither is a breach. Instruments still depend only on omega-core. A second kind of multi-bay owner (a host audio input jack, another instance) would be another `CableModel`, not a change to `PatchPanel`.
- **Panel geometry** (ruling 2026-12-23). The reference sizes every instrument editor is laid out in and the rack window is built from (1500 wide, the panel 640 high above a 28-high status strip, 668 in all, cheeks 22 wide; a device's own window adds the 40-high top bar, 708 in all; the look is in [design-ui-family.md](design-ui-family.md), "Panels inside another window") are one set of tokens in `omega-core/UI/Theme.h`. `PanelEditor`, the Labyrinth's editor and the rack read them; no editor keeps its own copy of the numbers, and the rack never reads them from `PanelEditor` (a slot may hold an editor that is not one).
- **Reading the rack's contents** (ruling 2026-12-23). A host may load, save or prepare on its own thread, so every `RackProcessor` reader takes `contentsLock` and returns a copy (`getCables`, `findCable`, `findStackLink`, `getWindowSettings`), never a reference into the lists. The one exception is `instrument (slot)`, a pointer that stays valid on the message thread until the window has caught up with the change that removed it (`windowCaughtUp`). Readers are for the message thread and tests, never the audio thread, which sees the contents only through the snapshot.
- **Changing a slot's instrument** happens on the message thread: the new instance is created and prepared there, handed to the audio thread without a lock or allocation, and the old one is destroyed back on the message thread. The cable list reaches the audio thread the same way, as a fixed-capacity table. Real-time details are the `dsp-steward`'s.

## Effects, and the rack's mixer page

Owner, 2026-12-28: "Rack needs a mixer page. We can use a lot of the code from the mu mixers I hope and the effects engines too". Rulings of the same day. Two stages: **M1** sends, three returns, meters, master ceiling; **M2** insert effects.

**What is reused.** `omega::rack::RackMixer` is extended; mu's `MixerEngine` is not ported, since it is tied to mu's voices. The effects are copied from mu-core (Andy's own, GPL-3 like Omega; copied at mu `74f40827`) and rewritten to Omega's rules. The two repositories share no code at build time. Each ported file says in one line which mu file it came from. A fault found later in one copy is checked in the other.

**Placement**

- `omega-core/Audio/Effects/`, namespace `omega::`: one effect per file, named for what it is, with no rack, send or insert in it.
- They are a CMake target of their own, `omega-effects` (STATIC; in `omega-core/CMakeLists.txt`), so a device that uses no effect does not compile them or the reverb library. omega-rack and omega-volcafm link it.
- The reverb network is Signalsmith's (MIT), vendored as in mu: `ThirdParty/signalsmith-basics` and `ThirdParty/signalsmith-dsp`, licences included and listed in THIRD_PARTY_NOTICES.txt. Only `Reverb.cpp` includes it.
- Routing (sends, returns, which insert is where) is the rack's: `RackReturns` and `RackMixer`, in `omega-rack/Source/Audio/`.
- `SendSection` is not one of these: it is a drum machine's own wave designer and filter, and stays as it is.

**Shape of an effect**

- `prepare (sampleRate, ...)` allocates for every type and the longest time, `reset()`, `set (const Settings&)` once per block, `process (float* left, float* right, int numSamples)` in place. A returned effect gives only its wet sound.
- `Settings` is a plain struct in real units. No parameter ids, strings, registry, virtual editor or state hooks, and no atomics: `RackProcessor` reads the cached parameter pointers and hands the values over on the audio thread, as it does for the mixer.
- No JUCE window code, and no JUCE at all where the standard library will do.
- Every value that is heard glides, and every fade has a length in milliseconds, never "one block" (mu fades over a block, which clicks at small ones). Use `Smoother`, `SwitchFade`, `DcBlocker` and `softClip`; mu's copies of these are not brought over.
- Changing type fades the old one out, clears the new one and fades it in. The audio thread never writes a parameter: a type's starting settings are set by the window when the user picks that type, and automating the type changes the type alone.
- A sample that is not a number is silenced before it can enter a feedback loop, and an effect that still gives one is cleared.

**Signal path.** Channel: level, pan, mute and solo, then the sends (after the fader and pan, in stereo), then the main out or its own output. Returns run in the order modulation, delay, reverb, so each can feed a later one and never an earlier one; then return level, pan and mute, the sum, the master level, the ceiling. Everything runs at the host's rate, after decimation. A send from one return to another is taken before its level, pan and mute.

- **An OWN OUT channel still feeds the sends.** Its own sound is never in the main out, which is what the owner's rule of 2026-12-23 is about; the effect it asked for is. Sends are off unless turned up. Returns play in the main out only.
- **Solo** needs nothing on the returns: a silenced channel sends nothing, and the returns stay audible.
- **Old racks sound exactly as they did**: every new parameter's default does nothing (sends off, return-to-return sends off, ceiling off), and with them the main and own outputs are the same samples as before.
- **Ceiling**: `softClip` on the master, a switch that is off by default because it would change a loud old rack.

**Parameters.** One host parameter per real setting, in its real unit; a setting several modulation types share is one parameter (`rate`, `depth`), and the page shows those the chosen type uses. Types whose list may grow are `AudioParameterInt` with spare numbers and names as text, never a choice parameter, whose automation would shift when a type is added. Appended in this order:

| Ids | Range, default |
|---|---|
| `mix.<n>.sendMod`, `mix.<n>.sendDelay`, `mix.<n>.sendReverb`, n = 1 to 8, channel by channel | -60 (off) to +6 dB, off |
| `return.mod.level`, `.pan`, `.mute` | as a channel's |
| `return.mod.type` | 0 to 7: chorus, flanger, phaser, echo, the rest spare; chorus |
| `return.mod.rate` | 0.01 to 20 Hz, 0.5 |
| `return.mod.depth` | 0 to 100 %, 50 |
| `return.mod.feedback` | -100 to 100 %, 0 (phaser and echo take below 0 as 0) |
| `return.mod.spread` | 0 to 100 %, 50 |
| `return.mod.voices` | 2 to 4, 2 (chorus) |
| `return.mod.stages` | 2 to 12, even, 6 (phaser) |
| `return.mod.time` | 1 to 500 ms, 250 (echo) |
| `return.mod.sendDelay`, `return.mod.sendReverb` | as a channel's sends |
| `return.delay.level`, `.pan`, `.mute` | as a channel's |
| `return.delay.sync` | on |
| `return.delay.division` | a choice, fixed for good: 1/32, 1/16T, 1/16, 1/8T, 1/16D, 1/8, 1/4T, 1/8D, 1/4, 1/2T, 1/4D, 1/2, 1/2D, 1/1; 1/8D |
| `return.delay.time` | 1 to 2000 ms, 375 |
| `return.delay.feedback` | 0 to 98 %, 45 |
| `return.delay.spread`, `return.delay.dirt` | 0 to 100 %, 0 |
| `return.delay.tone` | 500 to 20000 Hz, 20000 (open) |
| `return.delay.pingPong` | off |
| `return.delay.sendReverb` | as a channel's sends |
| `return.reverb.level`, `.pan`, `.mute` | as a channel's |
| `return.reverb.type` | 0 to 7: room, hall, plate, spring, the rest spare; hall |
| `return.reverb.size`, `.diffusion`, `.damp`, `.mod`, `.dirt` | 0 to 100 %; 75, 80, 30, 15, 0 |
| `return.reverb.decay` | 0.1 to 10 s, 2.5 |
| `return.reverb.preDelay` | 0 to 100 ms, 25 |
| `master.ceiling` | off |

Host names say it in full: `Channel 1 Send Delay`, `Reverb Decay`, `Master Ceiling`. With SYNC on the delay follows the rack's tempo; only in a DAW that gives no tempo does it use its TIME.

`tempo`, last in the list: the rack's own tempo, 30 to 300 BPM, 120; it does nothing while a DAW gives one.

**An unused effect costs nothing.** A return sleeps when nothing goes in and what comes out has stayed under -100 dB for longer than the effect's longest silent gap (the delay's own time, the reverb's pre-delay). It is asleep after `prepare`, wakes on the first sample sent to it, and starts at its settings without a glide. Only the chosen type runs. A channel whose send is off skips the send bus.

**Inserts (M2).** One per channel, before its level; two on the master, after its level and before the ceiling. An effect used as an insert derives from `omega::InsertEffect` (`Audio/Effects/InsertEffect.h`) and gets its four knobs as real values in an array, never a parameter id or a voice. The table of types (`Audio/Effects/InsertTypes.h`: name, and per knob its label, unit, range, middle and default) is the one place that turns a knob's 0 to 1 into a value, for the sound and the window alike. The parameters are a fixed set per place, since the settings differ by type: `mix.<n>.insertType` (`AudioParameterInt` 0 to 31, 0 off), `mix.<n>.insertOn`, `mix.<n>.insertKnob1` to `4` (0 to 1), and the same with `master.<m>.` for m = 1 and 2. They are declared when M2 is built. Type numbers are for good. Effects that delay the sound (the look-ahead limiter; not the gate, which has none here) are offered on the master only, so channels never drift apart; "off" and `insertOn` off are the untouched sound, crossfaded. `omega::InsertPlace` (`InsertPlace.h`) is one such place: it owns one of every type, made at `prepare`, and does the crossfades; which places there are is `RackMixer`'s (there is no `RackInserts`). `InsertEffect` glides the knobs and retunes every eight samples, so no effect depends on the block size.

**Window.** `RackMixerPage` (`omega-rack/Source/UI/`) is a second view inside the rack's window, in place of the slot stack, not a window of its own; which one is shown is a window setting (`page`), not a parameter. It works through parameters only and shares them with the pinned rack panel. Faders are the family's (`PanelKnob`, `Kind::faderUp`), type buttons are a row of black `LedButton`s (the `ux-steward`, design-ui-family.md). New and shared: `omega::ui::LevelMeter` (`omega-core/UI/LevelMeter.h`), which is given a function that returns two peaks and knows nothing of the rack. The peaks come from `omega::PeakHold` (`omega-core/Audio/PeakHold.h`), raised by the audio thread and taken by one reader only, the page. Code the rack panel and the page both need (a knob or lit button on a parameter) moves to `RackControls.h`, not copied. The look is the `ux-steward`'s.

## Build and packaging

- Windows x64 only, built with MSVC from CMake. `JUCE_PATH` points at the JUCE tag in `juce-version.txt`.
- Each plugin is declared with `omega_add_plugin(...)` ([../cmake/OmegaPlugin.cmake](../cmake/OmegaPlugin.cmake)): VST3 + CLAP, sources from `<product>/Source/` except `Source/Tests/`.
- **Instrument library** (rulings 2026-12-23 and 2027-01-01). `omega_add_plugin (... INSTRUMENT)` makes two targets per instrument: `<folder>-instrument`, a STATIC library holding every source under `Source/` except `Source/Tests/` and `Source/Plugin/PluginEntry.cpp` (engine, parameters, presets, editor), with `Source/` as a public include root; and the plugin `<folder>` itself (VST3, CLAP, Standalone), which adds only `PluginEntry.cpp` and its version, and links the library. The rack calls `omega_add_plugin` without `INSTRUMENT` and links every `-instrument` library. Products never link each other or the rack.
- **Source paths are unique across the family.** The rack sees every instrument's `Source/` as an include root, so a path like `Audio/Engine.h` in two products would resolve to the wrong one silently. Product files keep the product prefix (`DfamEngine.h`); a file without one (`GenerativeSequencer.h`) must still be unique family-wide, including against omega-core.
- **Vendored code** (ruling 2026-12-29). A library is `ThirdParty/<name>/`: only the files used, in their own folder layout, with the licence text and the upstream commit (`UPSTREAM.txt`). Every changed line carries a comment beginning `Omega:`. Its licence goes into THIRD_PARTY_NOTICES.txt in the same commit.
  - One with `.cc` files of its own is one STATIC target. Its include folder is `SYSTEM INTERFACE`; its macros are `PRIVATE`, never `INTERFACE`, since the rack would pass them to every instrument.
  - Exactly one `.cpp` of ours includes its headers and sets the same macros itself, before any include. Our header names none of its types. So `Reverb.cpp` for Signalsmith and `MacroOscillator.cpp` for Plaits.
  - It keeps no state shared between instances: two instances can run on two threads, and a render must repeat exactly.
  - Only the products that use it link it.
- **Pictures** (ruling 2026-12-28). A plugin carries the shared parts and its own face, never another product's face (the rack, holding every instrument, carries them all).
  - *Parts* (knobs, jacks, keys, faders, shadows, paint) are the shared set: `omega-core/UI/Art/<part>.webp`, lossless, built once into `omega-panel-art`. A part stays there even when only one product uses it today.
  - *A whole face* is one product's: `<product>/Source/UI/Art/face-<type id>.jpg`. `omega_add_plugin` builds whatever is in `Source/UI/Art/` into a binary-data library `<folder>-art`, linked by `<folder>-instrument`, so the rack gets it too. A product without that folder gets no such library. It holds data only.
  - *omega-core never names a product's picture.* The product's editor passes its face as an `omega::ui::art::Face` (the data and its size) to `PanelEditor::setFace`; the picture store tells faces apart by their data pointer, so a face has no name to mistype. An editor shared by several products (`BassLineEditor`) takes the `Face` in its constructor from each product's `createEditor()`.
  - *Pictures for this PC only* (ruling 2026-12-30): other people's artwork the owner wants on his own copy goes in `<product>/Source/UI/Art/Local/*.png`, which git ignores. `omega_add_plugin` adds it to the same `<folder>-art` library, but only while `OMEGA_LOCAL_NAMES` is on, so one switch makes a build fit to share. Code asks for it by name with the library's `getNamedResource` and draws nothing when it is not there; it is never part of the face. `package-release.ps1` refuses a build that could hold any. A picture of the panel for the repository is always made in `build-shared`, never in the owner's own build.
  - `tools/panel-art/render.ps1` puts each picture in its place: parts in omega-core, `face-<type id>` in `omega-<type id>/Source/UI/Art/`. With `-Out` everything goes to that folder, for a trial render.
- Each device has its own version in `versions.json`, raised by `scripts/build-debug.ps1` when it builds that device, and read by CMake (`omega_product_version()` in `cmake/ProductNames.cmake`). Policy in CLAUDE.md, "Build workflow".
