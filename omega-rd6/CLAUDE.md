# CLAUDE.md: Omega RD-6

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RD-6.

- **What it is:** a drum machine after the Behringer RD-6, itself after the Roland TR-606 (1981). Namespace `omega::rd6`, type id `rd6`, plugin code `Ord6`, CLAP id `com.transwarp.omega-rd6`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over. Songs (TRACK) are printed on the panel but not made.
- **Engine layout:** the circuit's parts are the shared `omega-core/Audio/DrumCircuit.h` (volts, amperes and ohms), `Source/Audio/Rd6Voices.h` holds the voices made of them, `Rd6Engine` the mixer, accents and pedal; no JUCE. `Rd6Params.h` is the one table of knobs.
- **The panel's case is shared with the Mini Pops 7** (`omega-core/UI/StepBoxPanel.h`), and what the lower half does with the RD-78 too (`StepKeyPanel`): a change there is a change to all, so look at each and run each one's tests. The faces are `minipops7_face` and `rd6_face` in `tools/panel-art/render.py`. Add no control or socket the owner's picture has not got.
- **The design lives in [docs/rd6/design.md](../docs/rd6/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
