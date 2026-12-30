# Naming conventions

Owner: the `architecture-steward` (Ted). Read before naming a class, file, folder or parameter.

## Products

| Reference | Product name | Folder | Namespace | Type id | Plugin code | CLAP id | Docs |
|---|---|---|---|---|---|---|---|
| Moog DFAM | Omega DFAM | `omega-dfam` | `omega::dfam` | `dfam` | `Odfa` | `com.transwarp.omega-dfam` | `docs/dfam/` |
| Moog Mother-32 | Omega Mother-32 | `omega-mother32` | `omega::mother32` | `mother32` | `Omot` | `com.transwarp.omega-mother32` | `docs/mother32/` |
| Moog Subharmonicon | Omega Subharmonicon | `omega-subharmonicon` | `omega::subharmonicon` | `subharmonicon` | `Osub` | `com.transwarp.omega-subharmonicon` | `docs/subharmonicon/` |
| Moog Labyrinth | Omega Labyrinth | `omega-labyrinth` | `omega::labyrinth` | `labyrinth` | `Olab` | `com.transwarp.omega-labyrinth` | `docs/labyrinth/` |
| Behringer / Simmons SDS-3 | Omega SDS-3 | `omega-sds3` | `omega::sds3` | `sds3` | `Osd3` | `com.transwarp.omega-sds3` | `docs/sds3/` |
| Behringer / Korg Mini Pops 7 | Omega Mini Pops 7 | `omega-minipops7` | `omega::minipops7` | `minipops7` | `Omp7` | `com.transwarp.omega-minipops7` | `docs/minipops7/` |
| Behringer LM DRUM / Linn LM-2 LinnDrum | Omega LmDrum (provisional) | `omega-lmdrum` | `omega::lmdrum` | `lmdrum` | `Olmd` | `com.transwarp.omega-lmdrum` | `docs/lmdrum/` |
| Behringer BMX / Oberheim DMX | Omega BMX (provisional) | `omega-bmx` | `omega::bmx` | `bmx` | `Obmx` | `com.transwarp.omega-bmx` | `docs/bmx/` |
| Behringer RD-78 / Roland CR-78 | Omega RD-78 (provisional) | `omega-rd78` | `omega::rd78` | `rd78` | `Or78` | `com.transwarp.omega-rd78` | `docs/rd78/` |
| Behringer RD-6 / Roland TR-606 | Omega RD-6 (provisional) | `omega-rd6` | `omega::rd6` | `rd6` | `Ord6` | `com.transwarp.omega-rd6` | `docs/rd6/` |
| Behringer RD-8 / Roland TR-808 | Omega RD-8 (provisional) | `omega-rd8` | `omega::rd8` | `rd8` | `Ord8` | `com.transwarp.omega-rd8` | `docs/rd8/` |
| Behringer RD-9 / Roland TR-909 | Omega RD-9 (provisional) | `omega-rd9` | `omega::rd9` | `rd9` | `Ord9` | `com.transwarp.omega-rd9` | `docs/rd9/` |
| Behringer Pro-1 / Sequential Circuits Pro-One | Omega Pro-1 (provisional) | `omega-pro1` | `omega::pro1` | `pro1` | `Opr1` | `com.transwarp.omega-pro1` | `docs/pro1/` |
| Behringer 1601 / ARP 1601 | Omega 1601 (provisional) | `omega-seq1601` | `omega::seq1601` | `seq1601` | `O160` | `com.transwarp.omega-seq1601` | `docs/seq1601/` |
| Behringer BQ-10 / Korg SQ-10 | Omega BQ-10 (provisional) | `omega-bq10` | `omega::bq10` | `bq10` | `Obq1` | `com.transwarp.omega-bq10` | `docs/bq10/` |
| Behringer Syncussion SY-1 / Pearl Syncussion | Omega SY-1 (provisional) | `omega-sy1` | `omega::sy1` | `sy1` | `Osy1` | `com.transwarp.omega-sy1` | `docs/sy1/` |
| Behringer RS-9 | Omega RS-9 (provisional) | `omega-rs9` | `omega::rs9` | `rs9` | `Ors9` | `com.transwarp.omega-rs9` | `docs/rs9/` |
| Behringer MonoPoly | Omega MonoPoly (provisional) | `omega-monopoly` | `omega::monopoly` | `monopoly` | `Ompy` | `com.transwarp.omega-monopoly` | `docs/monopoly/` |
| Behringer TD-3 | Omega TD-3 (provisional) | `omega-td3` | `omega::td3` | `td3` | `Otd3` | `com.transwarp.omega-td3` | `docs/td3/` |
| Behringer TD-3-MO | Omega TD-3-MO (provisional) | `omega-td3mo` | `omega::td3mo` | `td3mo` | `Otdm` | `com.transwarp.omega-td3mo` | `docs/td3/` |
| Behringer Grind | Omega Grind (provisional) | `omega-grind` | `omega::grind` | `grind` | `Ogrd` | `com.transwarp.omega-grind` | `docs/grind/` |
| Korg volca sample | Omega V-Sample (provisional) | `omega-vsample` | `omega::vsample` | `vsample` | `Ovsm` | `com.transwarp.omega-vsample` | `docs/vsample/` |
| Korg volca beats | Omega V-Beats (provisional) | `omega-vbeats` | `omega::vbeats` | `vbeats` | `Ovbt` | `com.transwarp.omega-vbeats` | `docs/vbeats/` |
| Korg volca bass | Omega V-Trio (provisional) | `omega-vtrio` | `omega::vtrio` | `vtrio` | `Ovtr` | `com.transwarp.omega-vtrio` | `docs/vtrio/` |
| Korg volca keys | Omega V-Keys (provisional) | `omega-vkeys` | `omega::vkeys` | `vkeys` | `Ovky` | `com.transwarp.omega-vkeys` | `docs/vkeys/` |
| Korg volca fm (FM2) | Omega V-FM (provisional) | `omega-vfm` | `omega::vfm` | `vfm` | `Ovfm` | `com.transwarp.omega-vfm` | `docs/vfm/` |
| Korg volca kick | Omega V-Thump (provisional) | `omega-vthump` | `omega::vthump` | `vthump` | `Ovth` | `com.transwarp.omega-vthump` | `docs/vthump/` |
| Korg volca nubass | Omega V-Tube (provisional) | `omega-vtube` | `omega::vtube` | `vtube` | `Ovtb` | `com.transwarp.omega-vtube` | `docs/vtube/` |
| Korg volca drum | Omega V-Perc (provisional) | `omega-vperc` | `omega::vperc` | `vperc` | `Ovpc` | `com.transwarp.omega-vperc` | `docs/vperc/` |
| Korg volca modular | Omega V-Modular (provisional) | `omega-vmodular` | `omega::vmodular` | `vmodular` | `Ovmd` | `com.transwarp.omega-vmodular` | `docs/vmodular/` |
| Cre8audio Boom Chick | Omega BC-5 (provisional) | `omega-bc5` | `omega::bc5` | `bc5` | `Obc5` | `com.transwarp.omega-bc5` | `docs/bc5/` |
| Korg SQ-1 (MK2) | Omega AB-16 (provisional) | `omega-ab16` | `omega::ab16` | `ab16` | `Oa16` | `com.transwarp.omega-ab16` | `docs/ab16/` |
| OXI Instruments OXI ONE MKII | Omega QG-8 (provisional) | `omega-qg8` | `omega::qg8` | `qg8` | `Oqg8` | `com.transwarp.omega-qg8` | `docs/qg8/` |
| none (container) | Omega Rack | `omega-rack` | `omega::rack` | (not an instrument) | `Orck` | `com.transwarp.omega-rack` | `docs/rack/` |

Instrument names are "Omega" plus the reference instrument's name, kept as an unofficial fan project with the disclaimer in README.md and THIRD_PARTY_NOTICES.txt (owner ruling 2026-12-22, [design-plugin-family.md](design-plugin-family.md), "Clones of hardware Andy likes"). Omega Rack named by the owner 2026-12-23.

**Two sets of names.** Owner, 2026-12-26: "I want my copies to have the original name". `product-names.json` holds the names other people get. The owner's PC also has `product-names.local.json` (git-ignored), whose entries replace them in every build there; the release workflow never sees it. Both builds have the same ids, so projects open in either, but only one of the two should be installed. `cmake -B build-shared -DOMEGA_LOCAL_NAMES=OFF` builds the shared names on that PC.

**Changing a name.** Every name people see is in [product-names.json](../product-names.json): the plugin's name (also its files and preset folder), its panel title and the two lines beside it. Edit it there, put the old name in `formerName` so saved presets are carried over, and rebuild. Never type a product name in code. The folder, namespace, type id, plugin code and CLAP id stay as they are, so projects and racks still open. The user documents (README.md, the rack manual, release notes, THIRD_PARTY_NOTICES.txt) are edited by hand.

Rules: a product name never contains the manufacturer's brand name (Moog, Behringer, Simmons, Korg, Cre8audio, OXI), and a product named after a reference instrument is added to the disclaimer. An original known by a name rather than a model number gives its name to nothing in the repository but the "Reference" column, the design doc and the disclaimer: folder, type id and code come from the released name (`bc5`), as they can never change (ruling 2026-12-30). The same goes for an original with a model number whose released name is a different one: the Korg SQ-1 is `ab16`, for its rows A and B and sixteen steps, as `sq1` would be one letter from the Syncussion's `sy1` (ruling 2026-12-30). The Korg volca range is "V-" and a plain word for what each one is; where the obvious word is, as far as we know, another maker's product name (V-Bass, V-Kick, V-Drums, V-Mixer: Roland) or the original's own invented one (nubass), another word is used: Trio, Thump, Perc, Desk, Tube (ruling 2026-12-30; no trademark register was searched). Folders are lower-case with hyphens (`omega-<name>`); the namespace is `omega::<name>` with hyphens as underscores; plugin codes are four characters, unique in the family, starting with an upper-case letter; CLAP ids are `com.transwarp.<folder>`; the type id (`ProductInfo::typeId`, how a saved rack names an instrument) is the namespace name and never changes once released; the docs folder is `docs/<type id>/` (`docs/rack/` for the rack). The manufacturer code `TDP1` and company name are set once in the root CMakeLists.txt.

## Source layout

Every product's `Source/` has the same eight folders, empty ones kept with a `.gitkeep`: `Audio, License, Modulation, Persistence, Plugin, Sequencer, Tests, UI`. `omega-core/` uses the same eight.

- The host entry point is `Source/Plugin/PluginEntry.cpp` in every product, holding only `createPluginFilter()`; it is the one file left out of an instrument's library.
- No two products (nor a product and omega-core) have the same path under `Source/`: the rack compiles them all with every `Source/` on the include path. Product files carry the product prefix (`DfamEngine.h`, `RackProcessor.h`).
- `Source/UI/Art/` holds the pictures only that product shows, mirroring `omega-core/UI/Art/`; it exists only when there is one. A whole face is `face-<type id>.jpg` (`face-rd9.jpg`). Pictures only, no code.

## Targets

- Plugin target: the folder name (`omega-dfam`). An instrument's library: `<folder>-instrument` (`omega-dfam-instrument`), INTERFACE. Test executables: `<folder>-tests`, `<folder>-<area>-tests`; panel previews `<folder>-preview`.
- A product's pictures: library `<folder>-art` (`omega-rd9-art`). Its generated header and namespace are the same words with underscores: `#include <omega_rd9_art.h>`, `omega_rd9_art::facerd9_jpg` and `facerd9_jpgSize` (JUCE drops the hyphen). The shared parts are `omega-panel-art`, `PanelArtData.h`, `omega_panel_art`.

## Code

- Namespaces: shared code in `omega::`, product code in `omega::<name>::`.
- Types and files: `PascalCase` (`LadderFilter.h`, `class LadderFilter`). Functions and variables: `camelCase`. Constants: `kPascalCase`.
- Parameter IDs: `camelCase`, stable once released (a saved state refers to them); a renamed parameter keeps its ID. A parameter that belongs to a numbered or named group is `<group>.<member>` or `<group>.<n>.<name>`, numbers counting from 1 as on the panel: `cable.<input jack id>`, and on the rack `mix.<n>.level|pan|mute|solo|ownOut|sendMod|sendDelay|sendReverb`, `return.mod|delay|reverb.<name>`, `master.level|ceiling`, `macro.<n>` (full list: [design-plugin-family.md](design-plugin-family.md), "Effects, and the rack's mixer page").
- Jack ids: `camelCase`, stable once released (cables in saved states, the rack's cables between instruments, refer to them).
- Tests: `<Subject>Tests.cpp`.
- Rack and hosting names (ruling 2026-12-23). omega-core: `omega::ProductInfo` (`Plugin/ProductInfo.h`: display name, type id, MIDI flags), the engine interface on `omega::SynthProcessor` (`prepareLockstep`, `beginBlock`, `tickEngine`, `handleMidi`, `endBlock`, `patchBay`; constant `kEngineOversampling`), `PatchBay::setExternal` / `writeExternal`. omega-rack, all `omega::rack::`: `RackProcessor` (derives `omega::ProcessorBase`, not `SynthProcessor`) and `RackEditor` (derives `omega::EditorBase`) in `Plugin/` and `UI/`; `InstrumentRegistry` (type id to a new instance, the only file naming the products) in `Plugin/` (a slot is `RackProcessor`'s private `Slot`, no file of its own); `RackCable` and `RackCables` (cables between slots) in `Modulation/`; `RackMixer` in `Audio/`; `RackCableModel` (the rack's `CableModel`) in `UI/`. Cable layer in omega-core, `omega::ui::`: `CableModel` (abstract) and `ParameterCableModel` (one bay over one APVTS) in `UI/`, and `EditorBase::patchPanel()` and `EditorBase::showInside()` (an editor shown inside another window). In omega-core "slot" means a rack slot only if it ever moves there; product code says "slot", never "track" or "channel" (a channel is a MIDI channel).
- Effects (ruling 2026-12-28): shared effects are `omega::` in `omega-core/Audio/Effects/`, named for what they are (`Chorus`, `StereoDelay`, `Reverb`), never `...Slot`, `...Fx` or `...Insert`. On the rack a **send** is a channel's knob, a **return** is the effect it feeds, an **insert** is an effect inside a channel; the rack's classes are `RackReturns`, `RackMixerPage`, `RackControls`.
- Note sequencing (ruling 2026-12-29), all `omega::`: `NoteStep`, `NotePattern`, `NotePatternMemory` (`Sequencer/NotePatterns.h`), `NoteSequencer` (`Sequencer/NoteSequencer.h`), `Arpeggiator` (`Sequencer/Arpeggiator.h`), `StateHandOff` (`Persistence/StateHandOff.h`). What each is for: [design-plugin-family.md](design-plugin-family.md), "Shared synth shell".
- Samples (ruling 2026-12-29), `omega::`: `RateConverter` (`Audio/RateConverter.h`), `SampleBank` (`Persistence/SampleBank.h`, `.cpp`). In the V-Sample a **part** is one of its ten tracks, a **sequence** one of its ten patterns, a **motion** a knob recorded step by step; its classes start `VSample`. What each is for: [design-plugin-family.md](design-plugin-family.md), "Sample playing".
- Tracks with rich steps (ruling 2026-12-30), `omega::`: `TrackStep`, `TrackPattern`, `TrackSequencer` (`Sequencer/TrackSequencer.h`), `TrackPlayer` (`Sequencer/TrackPlayer.h`), `writeTrackPatterns` / `readTrackPatterns` (`Persistence/TrackPatternState.h`, `.cpp`). Here a **track** is a row of steps that goes round by itself; a sound is still a **voice** (two tracks can share one), and a place in the rack is still a slot. The Omega BC-5's classes start `Bc5`. What each is for: [design-plugin-family.md](design-plugin-family.md), "Tracks that run by themselves".
- Voltage sequencers (ruling 2026-12-30), `omega::`: `RowNotes` and `noteFromVolts` (`Sequencer/RowNotes.h`), `luck` (`Sequencer/Random.h`). The Omega AB-16's classes start `Ab16`, its state type is `OmegaAb16`, and its steps are `a1` to `a8` and `b1` to `b8`, as on the BQ-10. What each is for: [design-plugin-family.md](design-plugin-family.md), "Sequencers with no sound of their own".
- Sequences with motion (ruling 2026-12-30), `omega::`: `MotionRows`, `MotionMemory` (`Sequencer/MotionMemory.h`), `MotionPlayer` (`Sequencer/MotionPlayer.h`), `StepNote`, `StepNotes` (`Sequencer/StepNotes.h`), `StepNotePlayer` (`Sequencer/StepNotePlayer.h`), `writeMotionRows` / `readMotionRows` (`Persistence/MotionState.h`, `.cpp`), `writeStepNotes` / `readStepNotes` (`Persistence/StepNoteState.h`, `.cpp`), `MotionProcessor` (`Plugin/MotionProcessor.h`, `.cpp`), `omega::ui::TouchKeyEditor` (`UI/TouchKeyEditor.h`, `.cpp`). A **lane** is one knob's values over the steps; a **line** is one row of notes. The volca range's classes start `VBeats`, `VTrio`, `VKeys`, `VFm`, `VThump`, `VTube`, `VPerc`, `VModular`, `VDesk`. What each is for: [design-plugin-family.md](design-plugin-family.md), "Sequences with motion".
- The grid sequencer (ruling 2026-12-30): the Omega QG-8 is named for eight sequencers on a grid. Its classes start `Qg8`, its state type is `OmegaQg8`. A **sequencer** is one of its eight, a **track** a row inside one, a **lane** one row of values, a **mode** how a sequencer plays. New in omega-core with it: `PatternShelf` (`Sequencer/PatternShelf.h`), `omega::ui::PadGrid` (`UI/PadGrid.h`), `omega::ui::PixelScreen` (`UI/PixelScreen.h`). What each is for: [design-plugin-family.md](design-plugin-family.md), "The grid sequencer".
- A class of ours around vendored code is named for what it does, never after the library or its maker (`Reverb`, `MacroOscillator`).
- Use the neutral term in omega-core (`voice`, `step`, `jack`, `channel`) and the instrument's own term only in product code.
