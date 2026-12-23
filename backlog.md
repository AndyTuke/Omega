# Issues

**Tally (updated 2026-12-23): Open 10 · On Hold 0 · Closed 5 · Total 15**

**Status key:** ✅ Closed | 🔴 Open | 🟡 On Hold (deferred, blocked, or pending external action)

Test pass/fail tracking lives in [tests.md](tests.md), not this backlog. Use this file for bugs / features / audit findings only.

## 🔴 Open

**Open items are in recommended development order, not number order.** Work from the top; a new item goes on the top until it is ranked into place. On Hold and Closed stay highest number first. Stages A to E are done (A platform decisions, B shared DSP and sequencer core in omega-core, C DFAM, D Mother-32, E Labyrinth; the Subharmonicon was added alongside). Current stage: **R** Omega Rack (owner 2026-12-23; docs/rack/design.md, structure in docs/design-plugin-family.md "Hosting instruments: Omega Rack"): **R1** make the instruments hostable (R1a product identity and instrument libraries, R1b Labyrinth onto SynthProcessor, R1c patch-bay external inputs, R1d boundary check), **R2** rack engine, **R3** rack window, **R4** outputs and mixer, **R5** presets, CPU, manual and release.

| # | Description | Status | Closed Build |
|---|---|---|---|
| 7 | **[omega-core/plugin] R1a: product identity and instrument libraries.** P1 · logged by Claude 2026-12-23 · Stage R1a. ProductInfo (name, type id, MIDI flags) passed to ProcessorBase instead of the JucePlugin_* macros (ProcessorBase.h getName etc., PresetManager.cpp preset folder; names unchanged so preset folders do not move); createPluginFilter() moved into Source/Plugin/PluginEntry.cpp in all four products; omega_add_plugin(... INSTRUMENT) builds a <folder>-instrument INTERFACE library linked by the plugin; canSyncToHost via a setCanSyncToHost flag. Done when all four plugins build and behave as before and a test target linking two instrument libraries has no duplicate symbols. Not started. · Needs: architecture-steward, test-steward. | 🔴 Open | — |
| 8 | **[omega-labyrinth] R1b: Labyrinth onto SynthProcessor.** P1 · logged by Claude 2026-12-23 · Stage R1b. Move the Labyrinth onto the shared SynthProcessor with the engine interface (beginBlock, tickEngine, handleMidi, endBlock, prepareLockstep, patchBay()) public. Parameter IDs, state format and sound unchanged. Not started. · Needs: dsp-steward and test-steward sign-off on "sounds identical", architecture-steward. | 🔴 Open | — |
| 9 | **[omega-core/Modulation] R1c: PatchBay external inputs.** P1 · logged by Claude 2026-12-23 · Stage R1c. setExternal/writeExternal on PatchBay; an external input wins over a cable and the normal. Unit tests in omega-core/Tests/PatchBayTests.cpp. Not started. · Needs: dsp-steward, test-steward, architecture-steward. | 🔴 Open | — |
| 10 | **[tests] R1d: instrument boundary check.** P2 · logged by Claude 2026-12-23 · Stage R1d. A check script that flags an instrument including another product or omega-rack, JucePlugin_ used outside PluginEntry.cpp and omega-rack, and Source-relative paths repeated across products and omega-core (alongside tests/scripts/check-core-boundary.ps1). Not started. · Needs: test-steward. | 🔴 Open | — |
| 11 | **[omega-rack] R2: rack engine.** P1 · logged by Claude 2026-12-23 · Stage R2. New omega-rack product folder: eight slots, InstrumentRegistry, lockstep processing, cross-instrument cables, per-slot MIDI channel, save/load, fixed host parameters (mixer, and macro.1 to macro.16 declared but inert so DAW automation can come later). Done when code tests show the DFAM clock stepping the Mother-32, a feedback loop staying stable and a save/load round trip. Not started. · Needs: architecture-steward, dsp-steward, test-steward. Blocked by #7, #8, #9. | 🔴 Open | — |
| 12 | **[omega-rack/UI] R3: rack window.** P1 · logged by Claude 2026-12-23 · Stage R3. Stacked instrument panels with scroll and zoom, load/change/remove per slot, a cable layer across panels. First prove that an instrument editor can be embedded and that cables can cross panels. Not started. · Needs: ux-steward. Blocked by #11. | 🔴 Open | — |
| 13 | **[omega-rack] R4: outputs and mixer.** P1 · logged by Claude 2026-12-23 · Stage R4. Rack jacks OUT 1 to 8; mixer (level, pan, mute, solo per slot, and master) in plugin and Standalone; eight stereo aux outputs taken before the mixer, off by default. Prove in Bitwig as VST3 and CLAP. Not started. · Needs: dsp-steward, ux-steward, test-steward. Blocked by #11. | 🔴 Open | — |
| 14 | **[omega-rack] R5: presets, CPU, manual and release.** P2 · logged by Claude 2026-12-23 · Stage R5. Rack presets, a CPU check with all eight slots full, the rack manual and release notes. Not started. · Needs: docs-steward, test-steward. Blocked by #11 to #13. | 🔴 Open | — |
| 15 | **[omega-core/Sequencer] Host-synced sequencers locked to the DAW timeline.** P2 · logged by Bob (backlog-steward) 2026-12-23 from commit 537c73c, which had no row · On transport start, loop or jump the DFAM, Mother-32, Subharmonicon and Labyrinth sequencers are set to where they would be had they played from the song's start (omega-core TimelineLock, carried by TransportClock), with a mid-song test per product. Committed 537c73c, not yet pushed or in a full build. · Needs: full Debug build, dsp-steward, test-steward. | 🔴 Open | — |
| 4 | **[omega-core/UI] Record the design-system rulings.** P2 · logged by Claude 2026-12-21 · The family look is settled in code (omega-core/UI Theme.h, OmegaLookAndFeel, PanelControls, PatchPanel; panels matched to the photographs), but docs/design-ui-family.md still lists every question under "To decide" and records no ruling. Updates: 2026-12-23 reduced to writing down what is built (palette and accent per product, type, window size and scaling, knob, switch, step button, jack and cable look); useful before #12. · Needs: ux-steward, Andy for taste calls. | 🔴 Open | — |

## 🟡 On Hold

| # | Description | Status | Closed Build |
|---|---|---|---|

Closed rows are in [backlog-closed.md](backlog-closed.md); the tally above counts both files.
