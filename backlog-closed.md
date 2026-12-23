# Closed issues

Closed rows, highest number first. Moved here from [backlog.md](backlog.md) by the `backlog-steward` when an item closes.

## ✅ Closed

| # | Description | Status | Closed Build |
|---|---|---|---|
| 22 | **[omega-core/UI] Shared panel backdrop and BarButton.** Logged by: ux-steward (Sid follow-ups a, b) · One panel backdrop and screw drawing for any height, used by PanelEditor and the Labyrinth editor, and a shared BarButton (colour::barButton / barButtonHover) also drawn by the preset bar; screw and bar-button tokens in Theme. Done in b006058 with the R3 rack window (#12). | ✅ Closed | 3 |
| 11 | **[omega-rack] R2: rack engine.** Logged by: Claude · Eight-slot engine (42b4029, 05e5ae9); thread safety fixed in 2d69938, fb8d08e, 692e9c5, 7f98487, 80bddd6 (preset load vs host save deadlock), 419ffb0. Ted, Fred, Bert Pass; ctest 10/10, pluginval 10 and clap-validator pass (e359235). Untested: findCable/findStackLink locks not mutation-checked; instrument()/midiChannel() locks by review only (no MSVC TSan). | ✅ Closed | 4 |
| 9 | **[omega-core/Modulation] R1c: PatchBay external inputs.** Logged by: Claude · setExternal/writeExternal on PatchBay; an external input wins over a cable and the normal (01a5495). Tests in omega-core/Tests/PatchBayTests.cpp (4afd009); test-steward Pass. | ✅ Closed | 3 |
| 8 | **[omega-labyrinth] R1b: Labyrinth onto SynthProcessor.** Logged by: Claude · Labyrinth on the shared SynthProcessor, engine interface public; parameter IDs, state format and sound unchanged (01a5495). Null test bit-identical across Init and 12 presets, in place of a dsp-steward review. | ✅ Closed | 3 |
| 7 | **[omega-core/plugin] R1a: product identity and instrument libraries.** Logged by: Claude · ProductInfo passed to ProcessorBase instead of JucePlugin_* macros, createPluginFilter() in each PluginEntry.cpp, <folder>-instrument libraries, setCanSyncToHost (01a5495); two-instrument link check (4afd009). | ✅ Closed | 3 |
| 6 | **[omega-core/Sequencer] Shared step-sequencer core and host sync.** Logged by: Claude · Clock, TransportClock, Quantizer, TuningQuantizer and Random in omega-core/Sequencer with SequencerCoreTests.cpp; used by all four instruments (ff48c8e, bd4a320). Timeline lock is #15. | ✅ Closed | 1 |
| 5 | **[omega-core/Audio] Shared DSP building blocks.** Logged by: Claude · Oscillator, LadderFilter, StateVariableFilter, AD/ADSR envelopes, Vca, Noise, Wavefolder and helpers in omega-core/Audio with AudioBlocksTests.cpp (7002db1, bd4a320). | ✅ Closed | 1 |
| 3 | **[omega-core/architecture] Patch bay and modulation routing model.** Logged by: Claude · Designed in docs/design-plugin-family.md "Patch bay"; omega-core/Modulation/PatchBay.h with PatchBayTests.cpp (e6f86d3, e6d70cd), used by all four instruments. | ✅ Closed | 1 |
| 2 | **[docs/reference] Reference manuals.** Logged by: Claude · Resolved differently: the Moog manuals and photos are kept local only (git-ignored) and linked from docs/reference/README.md, so the repository could go public (4957fdb). | ✅ Closed | — |
| 1 | **[family/naming] Product names, folders and plugin codes.** Logged by: Claude · Owner ruled to keep the reference names (design-plugin-family.md "Reference, not copy"); all products, folders, type ids and codes recorded in docs/design-naming.md; DFAM, Subharmonicon, Mother-32 and Labyrinth created. | ✅ Closed | 1 |
