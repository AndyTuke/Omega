# Naming conventions

Owner: the `architecture-steward` (Ted). Read before naming a class, file, folder or parameter.

## Products

| Reference | Name in product-names.json | Folder | Namespace | Type id | Plugin code | CLAP id | Docs |
|---|---|---|---|---|---|---|---|
| Moog DFAM | Omega DFAM | `omega-dfam` | `omega::dfam` | `dfam` | `Odfa` | `com.transwarp.omega-dfam` | `docs/dfam/` |
| Moog Mother-32 | Omega Mother-32 | `omega-mother32` | `omega::mother32` | `mother32` | `Omot` | `com.transwarp.omega-mother32` | `docs/mother32/` |
| Moog Subharmonicon | Omega Subharmonicon | `omega-subharmonicon` | `omega::subharmonicon` | `subharmonicon` | `Osub` | `com.transwarp.omega-subharmonicon` | `docs/subharmonicon/` |
| Moog Labyrinth | Omega Labyrinth | `omega-labyrinth` | `omega::labyrinth` | `labyrinth` | `Olab` | `com.transwarp.omega-labyrinth` | `docs/labyrinth/` |
| Behringer / Simmons SDS-3 | Omega SDS-3 | `omega-sds3` | `omega::sds3` | `sds3` | `Osd3` | `com.transwarp.omega-sds3` | `docs/sds3/` |
| Behringer / Korg Mini Pops 7 | Omega Mini Pops 7 | `omega-minipops7` | `omega::minipops7` | `minipops7` | `Omp7` | `com.transwarp.omega-minipops7` | `docs/minipops7/` |
| Behringer LM DRUM / Linn LM-2 LinnDrum | Omega LmDrum | `omega-lmdrum` | `omega::lmdrum` | `lmdrum` | `Olmd` | `com.transwarp.omega-lmdrum` | `docs/lmdrum/` |
| Behringer BMX / Oberheim DMX | Omega BMX | `omega-bmx` | `omega::bmx` | `bmx` | `Obmx` | `com.transwarp.omega-bmx` | `docs/bmx/` |
| Behringer RD-78 / Roland CR-78 | Omega RD-78 | `omega-rd78` | `omega::rd78` | `rd78` | `Or78` | `com.transwarp.omega-rd78` | `docs/rd78/` |
| Behringer RD-6 / Roland TR-606 | Omega RD-6 | `omega-rd6` | `omega::rd6` | `rd6` | `Ord6` | `com.transwarp.omega-rd6` | `docs/rd6/` |
| Behringer RD-8 / Roland TR-808 | Omega RD-8 | `omega-rd8` | `omega::rd8` | `rd8` | `Ord8` | `com.transwarp.omega-rd8` | `docs/rd8/` |
| Behringer RD-9 / Roland TR-909 | Omega RD-9 | `omega-rd9` | `omega::rd9` | `rd9` | `Ord9` | `com.transwarp.omega-rd9` | `docs/rd9/` |
| Behringer Pro-1 / Sequential Circuits Pro-One | Omega Pro-1 | `omega-pro1` | `omega::pro1` | `pro1` | `Opr1` | `com.transwarp.omega-pro1` | `docs/pro1/` |
| Behringer 1601 / ARP 1601 | Omega 1601 | `omega-seq1601` | `omega::seq1601` | `seq1601` | `O160` | `com.transwarp.omega-seq1601` | `docs/seq1601/` |
| Behringer BQ-10 / Korg SQ-10 | Omega BQ-10 | `omega-bq10` | `omega::bq10` | `bq10` | `Obq1` | `com.transwarp.omega-bq10` | `docs/bq10/` |
| Behringer Syncussion SY-1 / Pearl Syncussion | Omega SY-1 | `omega-sy1` | `omega::sy1` | `sy1` | `Osy1` | `com.transwarp.omega-sy1` | `docs/sy1/` |
| Behringer RS-9 | Omega RS-9 | `omega-rs9` | `omega::rs9` | `rs9` | `Ors9` | `com.transwarp.omega-rs9` | `docs/rs9/` |
| Behringer MonoPoly | Omega MonoPoly | `omega-monopoly` | `omega::monopoly` | `monopoly` | `Ompy` | `com.transwarp.omega-monopoly` | `docs/monopoly/` |
| Behringer TD-3 | Omega TD-3 | `omega-td3` | `omega::td3` | `td3` | `Otd3` | `com.transwarp.omega-td3` | `docs/td3/` |
| Behringer TD-3-MO | Omega TD-3-MO | `omega-td3mo` | `omega::td3mo` | `td3mo` | `Otdm` | `com.transwarp.omega-td3mo` | `docs/td3/` |
| Behringer Grind | Omega Grind | `omega-grind` | `omega::grind` | `grind` | `Ogrd` | `com.transwarp.omega-grind` | `docs/grind/` |
| Korg volca sample | Omega Volca Sample | `omega-volcasample` | `omega::volcasample` | `volcasample` | `Ovsm` | `com.transwarp.omega-volcasample` | `docs/volcasample/` |
| Korg volca beats | Omega Volca Beats | `omega-volcabeats` | `omega::volcabeats` | `volcabeats` | `Ovbt` | `com.transwarp.omega-volcabeats` | `docs/volcabeats/` |
| Korg volca bass | Omega Volca Bass | `omega-volcabass` | `omega::volcabass` | `volcabass` | `Ovtr` | `com.transwarp.omega-volcabass` | `docs/volcabass/` |
| Korg volca keys | Omega Volca Keys | `omega-volcakeys` | `omega::volcakeys` | `volcakeys` | `Ovky` | `com.transwarp.omega-volcakeys` | `docs/volcakeys/` |
| Korg volca fm (FM2) | Omega Volca FM | `omega-volcafm` | `omega::volcafm` | `volcafm` | `Ovfm` | `com.transwarp.omega-volcafm` | `docs/volcafm/` |
| Korg volca kick | Omega Volca Kick | `omega-volcakick` | `omega::volcakick` | `volcakick` | `Ovth` | `com.transwarp.omega-volcakick` | `docs/volcakick/` |
| Korg volca nubass | Omega Volca Nubass | `omega-volcanubass` | `omega::volcanubass` | `volcanubass` | `Ovtb` | `com.transwarp.omega-volcanubass` | `docs/volcanubass/` |
| Korg volca drum | Omega Volca Drum | `omega-volcadrum` | `omega::volcadrum` | `volcadrum` | `Ovpc` | `com.transwarp.omega-volcadrum` | `docs/volcadrum/` |
| Korg volca modular | Omega Volca Modular | `omega-volcamodular` | `omega::volcamodular` | `volcamodular` | `Ovmd` | `com.transwarp.omega-volcamodular` | `docs/volcamodular/` |
| Cre8audio Boom Chick | Omega Boom Chick | `omega-boomchick` | `omega::boomchick` | `boomchick` | `Obc5` | `com.transwarp.omega-boomchick` | `docs/boomchick/` |
| Korg SQ-1 (MK2) | Omega SQ-1 | `omega-sq1` | `omega::sq1` | `sq1` | `Oa16` | `com.transwarp.omega-sq1` | `docs/sq1/` |
| OXI Instruments OXI ONE MKII | Omega OXI ONE MKII | `omega-oxione` | `omega::oxione` | `oxione` | `Oqg8` | `com.transwarp.omega-oxione` | `docs/oxione/` |
| Roland TB-303 | Omega TB-303 | `omega-tb303` | `omega::tb303` | `tb303` | `Ot33` | `com.transwarp.omega-tb303` | `docs/tb303/` |
| Korg SQ-64 | Omega SQ-64 | `omega-sq64` | `omega::sq64` | `sq64` | `Os64` | `com.transwarp.omega-sq64` | `docs/sq64/` |
| Roland MC-202 MicroComposer | Omega MC-202 | `omega-mc202` | `omega::mc202` | `mc202` | `O202` | `com.transwarp.omega-mc202` | `docs/mc202/` |
| Sequential Circuits Drumtraks (Model 400) | Omega Drumtraks | `omega-drumtraks` | `omega::drumtraks` | `drumtraks` | `Odtk` | `com.transwarp.omega-drumtraks` | `docs/drumtraks/` |
| E-mu Systems SP-12 | Omega SP-12 | `omega-sp12` | `omega::sp12` | `sp12` | `Os12` | `com.transwarp.omega-sp12` | `docs/sp12/` |
| none (container) | Omega Rack | `omega-rack` | `omega::rack` | (not an instrument) | `Orck` | `com.transwarp.omega-rack` | `docs/rack/` |

**A device is called what the original is called.** Owner, 2026-12-30: "Dont rename the devices, give them the original name of the item we are cloning, when I share we will use the json name file to rename them all".

- **A new device takes the original's name**, in chat, docs, the backlog and release notes, and for its folder and type id. Nobody invents a name when a device is started.
- **Names for sharing** are only in `product-names.json`, and are settled when Andy shares, not before. The file needs an entry before a device will build: until then that entry holds the original's name too. A name for sharing never has the maker's brand in it (Moog, Behringer, Simmons, Korg, Roland, Cre8audio, OXI, Sequential, E-mu).
- **Devices that already exist keep their folder, namespace, type id, plugin code and CLAP id** (`volcasample` to `volcamodular`, `boomchick`, `sq1`, `oxione` and all the older ones). Renaming them would break saved projects and racks. "(provisional)" in the table means the name for sharing is not settled.
- This replaces the rulings of 2026-12-30 that gave a device an invented name for its folder and type id.
- **The repository is public:** the makers' pictures, manuals, logos and firmware stay out of it, as before.

Omega is an unofficial fan project, with the disclaimer in README.md and THIRD_PARTY_NOTICES.txt; a new device's original is added to both. Omega Rack was named by the owner 2026-12-23.

**Two sets of names.** Owner, 2026-12-26: "I want my copies to have the original name". `product-names.json` holds the names other people get. The owner's PC also has `product-names.local.json` (git-ignored), which keeps the originals' names: its entries replace the others in every build there; the release workflow never sees it. Both builds have the same ids, so projects open in either, but only one of the two should be installed. `cmake -B build-shared -DOMEGA_LOCAL_NAMES=OFF` builds the shared names on that PC.

**Changing a name.** Every name people see is in [product-names.json](../product-names.json): the plugin's name (also its files and preset folder), its panel title and the two lines beside it. Edit it there, put the old name in `formerName` so saved presets are carried over, and rebuild. Never type a product name in code. The folder, namespace, type id, plugin code and CLAP id stay as they are, so projects and racks still open. The user documents (README.md, the rack manual, release notes, THIRD_PARTY_NOTICES.txt) are edited by hand.

**Ids.** A new device's type id is the original's name in lower-case letters and digits, without the maker's name unless it is part of the device's own, and starting with a letter (`rd9`; the 1601 is `seq1601`). It must be unique in the family. It cannot be changed once the device is in a saved project, and `product-names.json` does not change it.

Folders are lower-case with hyphens (`omega-<name>`); the namespace is `omega::<name>` with hyphens as underscores; plugin codes are four characters, unique in the family, starting with an upper-case letter; CLAP ids are `com.transwarp.<folder>`; the type id (`ProductInfo::typeId`, how a saved rack names an instrument) is the namespace name and never changes once released; the docs folder is `docs/<type id>/` (`docs/rack/` for the rack). The manufacturer code `TDP1` and company name are set once in the root CMakeLists.txt.

## Source layout

Every product's `Source/` has the same eight folders, empty ones kept with a `.gitkeep`: `Audio, License, Modulation, Persistence, Plugin, Sequencer, Tests, UI`. `omega-core/` uses the same eight.

- The host entry point is `Source/Plugin/PluginEntry.cpp` in every product, holding only `createPluginFilter()`; it is the one file left out of an instrument's library.
- No two products (nor a product and omega-core) have the same path under `Source/`: the rack compiles them all with every `Source/` on the include path. Product files carry the product prefix (`DfamEngine.h`, `RackProcessor.h`).
- `Source/UI/Art/` holds the pictures only that product shows, mirroring `omega-core/UI/Art/`; it exists only when there is one. A whole face is `face-<type id>.jpg` (`face-rd9.jpg`). Pictures only, no code.
- `Source/UI/Art/Local/` (git-ignored) holds pictures that may be on this PC only; see [design-plugin-family.md](design-plugin-family.md), "Pictures".

## Targets

- Plugin target: the folder name (`omega-dfam`). An instrument's library: `<folder>-instrument` (`omega-dfam-instrument`). Shared libraries: `omega-<what>` (`omega-juce`, `omega-core`, `omega-effects`), all STATIC; `omega-juce-settings` holds only JUCE's settings, no code. Test executables: `<folder>-tests`, `<folder>-<area>-tests`; panel previews `<folder>-preview`.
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
- Samples (ruling 2026-12-29), `omega::`: `RateConverter` (`Audio/RateConverter.h`), `SampleBank` (`Persistence/SampleBank.h`, `.cpp`). In the Volca Sample a **part** is one of its ten tracks, a **sequence** one of its ten patterns, a **motion** a knob recorded step by step; its classes start `VolcaSample`. What each is for: [design-plugin-family.md](design-plugin-family.md), "Sample playing".
- Tracks with rich steps (ruling 2026-12-30), `omega::`: `TrackStep`, `TrackPattern`, `TrackSequencer` (`Sequencer/TrackSequencer.h`), `TrackPlayer` (`Sequencer/TrackPlayer.h`), `writeTrackPatterns` / `readTrackPatterns` (`Persistence/TrackPatternState.h`, `.cpp`). Here a **track** is a row of steps that goes round by itself; a sound is still a **voice** (two tracks can share one), and a place in the rack is still a slot. The Omega Boom Chick's classes start `BoomChick`. What each is for: [design-plugin-family.md](design-plugin-family.md), "Tracks that run by themselves".
- Voltage sequencers (ruling 2026-12-30), `omega::`: `RowNotes` and `noteFromVolts` (`Sequencer/RowNotes.h`), `luck` (`Sequencer/Random.h`). The Omega SQ-1's classes start `Sq1`, its state type is `OmegaSq1`, and its steps are `a1` to `a8` and `b1` to `b8`, as on the BQ-10. What each is for: [design-plugin-family.md](design-plugin-family.md), "Sequencers with no sound of their own".
- Sequences with motion (ruling 2026-12-30), `omega::`: `MotionRows`, `MotionMemory` (`Sequencer/MotionMemory.h`), `MotionPlayer` (`Sequencer/MotionPlayer.h`), `StepNote`, `StepNotes` (`Sequencer/StepNotes.h`), `StepNotePlayer` (`Sequencer/StepNotePlayer.h`), `writeMotionRows` / `readMotionRows` (`Persistence/MotionState.h`, `.cpp`), `writeStepNotes` / `readStepNotes` (`Persistence/StepNoteState.h`, `.cpp`), `MotionProcessor` (`Plugin/MotionProcessor.h`, `.cpp`), `omega::ui::TouchKeyEditor` (`UI/TouchKeyEditor.h`, `.cpp`). A **lane** is one knob's values over the steps; a **line** is one row of notes. The volca range's classes start `VolcaBeats`, `VolcaBass`, `VolcaKeys`, `VolcaFm`, `VolcaKick`, `VolcaNubass`, `VolcaDrum`, `VolcaModular`, `VDesk`. What each is for: [design-plugin-family.md](design-plugin-family.md), "Sequences with motion".
- The grid sequencer (ruling 2026-12-30): for the Omega OXI ONE MKII. Its classes start `OxiOne`, its state type is `OmegaOxiOne`. A **sequencer** is one of its eight, a **track** a row inside one, a **lane** one row of values, a **mode** how a sequencer plays. New in omega-core with it: `PatternShelf` (`Sequencer/PatternShelf.h`), `omega::ui::PadGrid` (`UI/PadGrid.h`), `omega::ui::PixelScreen` (`UI/PixelScreen.h`). What each is for: [design-plugin-family.md](design-plugin-family.md), "The grid sequencer".
- The 64-pad sequencer (ruling 2026-12-30): the Omega SQ-64's classes start `Sq64`, its state type is `OmegaSq64`. It is no relation of the Omega SQ-1 (`sq1`): they share no id, class or code, and text always says SQ-1 or SQ-64 in full, never "the SQ". A **line** is what plays one pattern: tracks A to C are a line each, track D sixteen. Shared by it and the OXI ONE, all `omega::` in `Sequencer/`: `Cell` (`Cell.h`), `NoteSet` (`NoteSet.h`), `ScaleOnRoot` (`ScaleOnRoot.h`), `StepOrder` (`StepOrder.h`), `when::` (`StepConditions.h`), `ActionQueue` (`ActionQueue.h`), `HeldNotes` (`HeldNotes.h`), `StrikeGate` (`StrikeGate.h`), `BeatClock` (`BeatClock.h`); and `textOf` / `readInto` (`Persistence/CellText.h`). What each is for: [design-plugin-family.md](design-plugin-family.md), "The 64-pad sequencer".
- Bass line machines (ruling 2026-12-30), all `omega::bassline::`: `Model` is `plain`, `modded` or `original`; `BassLineCircuit` (`Audio/BassLineCircuit.h`) is the voice of all three, from the original's circuit; `BassLinePanel` (`UI/BassLinePanel.h`, `.cpp`) is what every machine's window shares, and `BassLineEditor` the TD-3 pair's. The Omega TB-303's classes start `Tb303`, its state type is `OmegaTb303`. What each is for: [design-plugin-family.md](design-plugin-family.md), "Bass line machines".
- The MicroComposer (ruling 2027-01-01): the Omega MC-202's classes start `Mc202`, its state type is `OmegaMc202`. A **channel** is one of its two note lists, an **event** one entry in a list (a note or rest with its step and gate times), a **measure** what its bar marks divide a list into. New in omega-core with it: `OtaLadder` (`Audio/OtaLadder.h`). What each is for: [design-plugin-family.md](design-plugin-family.md), "The MicroComposer".
- The Drumtraks (ruling 2027-01-01): the Omega Drumtraks' classes start `Drumtraks`, its state type is `OmegaDrumtraks`. A **channel** is one of its six voices, a **drum** one of its thirteen sounds, an **event** one hit in a pattern, an **entry** one line of a song. New in omega-core with it: `KeyMove` (`Sequencer/KeyMove.h`). What each part is for: [design-plugin-family.md](design-plugin-family.md), "The Drumtraks".
- The SP-12 (ruling 2027-01-01): the Omega SP-12's classes start `Sp12`, its state type is `OmegaSp12`. A **segment** is a pattern, a **sound** one of the 32, a **user sound** one the player put in, a **channel** one of its eight voices, a **mix** one of eight sets of levels; the **kit** is the mixes with every sound's tuning, decay and channel. New in omega-core with it, out of other products: `readSoundFile` (`Persistence/SoundFile.h`, `.cpp`), `StepHold` (`Audio/StepHold.h`), `ClickPulse` (`Audio/ClickPulse.h`), `swungTick` (`Sequencer/Swing.h`), `HitList` (`Sequencer/HitList.h`), `HitRecorder` (`Sequencer/HitRecorder.h`), `RecorderProcessor` (`Plugin/RecorderProcessor.h`), `omega::ui::CharacterScreen` (`UI/CharacterScreen.h`, `.cpp`). What each is for: [design-plugin-family.md](design-plugin-family.md), "The SP-12".
- A class of ours around vendored code is named for what it does, never after the library or its maker (`Reverb`, `MacroOscillator`).
- Use the neutral term in omega-core (`voice`, `step`, `jack`, `channel`) and the instrument's own term only in product code.
