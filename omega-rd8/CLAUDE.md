# CLAUDE.md: Omega RD-8

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RD-8.

- **What it is:** a drum machine after the Behringer RD-8, itself after the Roland TR-808 (1980). Namespace `omega::rd8`, type id `rd8`, plugin code `Ord8`, CLAP id `com.transwarp.omega-rd8`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over. Songs are printed on the panel but not made.
- **Engine layout:** the circuit's parts are the shared `omega-core/Audio/DrumCircuit.h` (volts, amperes and ohms), `Source/Audio/Rd8Voices.h` holds the voices made of them, `Rd8Engine` strikes them; the sequencer, accents, fills, mixer and send are the shared `omega-core/Audio/DesignerEngine.h`. No JUCE. `Rd8Params.h` is the one table of knobs.
- **The engine's shell and the panel's lower half are shared with the RD-9** (`DesignerEngine`, `omega-core/UI/DesignerPanel.h`): a change there is a change to both, so look at each and run each one's tests. The face is `rd8_face` in `tools/panel-art/render.py`. Add no control or socket the owner's picture has not got.
- **The voices' tests hold them to the makers' table** (`chart` in EngineTests.cpp). Change a voice's level in `balance`, not in the circuit.
- **The design lives in [docs/rd8/design.md](../docs/rd8/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
