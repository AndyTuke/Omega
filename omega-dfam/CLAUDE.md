# CLAUDE.md: Omega DFAM

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the DFAM.

- **What it is:** the analogue percussion synth with an eight-step sequencer (working title, called by the reference instrument's name for now: see the owner ruling in [docs/design-plugin-family.md](../docs/design-plugin-family.md)). Namespace `omega::dfam`, plugin code `Odfa`, CLAP id `com.transwarp.omega-dfam`.
- **The design lives in [docs/dfam/design.md](../docs/dfam/design.md):** signal flow, jacks and their normalling, decisions and what is not modelled. Keep it current in the same batch as any change.
- **Engine layout:** `Source/Audio/DfamEngine` wires omega-core's building blocks (oscillators, ladder filter, envelopes, transport clock) through a `PatchBay`; it has no JUCE dependency and is unit-tested (`Source/Tests`). `Source/Audio/DfamParams.h` is the one table of panel knobs that the engine and the host's parameter list share. `Source/Plugin` is the thin host shell on `omega::SynthProcessor`; `Source/UI` lays the panel out on `omega::ui::PanelEditor`.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only the DFAM's own wiring, parameters and presets stay here.
