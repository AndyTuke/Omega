# CLAUDE.md: Omega RD-9

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RD-9.

- **What it is:** a drum machine after the Behringer RD-9, itself after the Roland TR-909 (1983). Namespace `omega::rd9`, type id `rd9`, plugin code `Ord9`, CLAP id `com.transwarp.omega-rd9`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over. Songs are printed on the panel but not made.
- **Engine layout:** `Rd9Voices.h` holds the drums as circuits (volts; parts from the shared `omega-core/Audio/DrumCircuit.h`), `Rd9Recordings.cpp` makes our own cymbals in code, `Rd9Metal.h` plays them. `Rd9Engine` strikes them; the rest is the shared `omega-core/Audio/DesignerEngine.h`. No JUCE. `Rd9Params.h` is the one table of knobs.
- **The engine's shell and the panel are shared with the RD-8** (`DesignerEngine`, `omega-core/UI/DesignerPanel.h`): look at both and run both sets of tests after a change there. The face is `rd9_face` in `tools/panel-art/render.py`. Add no control or socket the owner's picture has not got.
- **A hit's `soft` bit means accented here**, not soft: `Loudness::loud` is a plain step.
- **The original's cymbal recordings are never used or committed**, nor its circuit diagrams, manuals or photos: the repository is public.
- **The voices' tests hold them to the circuit's volts** (`chart` in EngineTests.cpp). Change a voice's level in `output`, not in the circuit.
- **The design lives in [docs/rd9/design.md](../docs/rd9/design.md).** Keep it current in the same batch as any change.
