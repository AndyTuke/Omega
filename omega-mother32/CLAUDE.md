# CLAUDE.md: Omega Mother-32

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Mother-32.

- **What it is:** the semi-modular mono synth with a 32-step sequencer (working title, called by the reference instrument's name for now: see the owner ruling in [docs/design-plugin-family.md](../docs/design-plugin-family.md)). Namespace `omega::mother32`, plugin code `Omot`, CLAP id `com.transwarp.omega-mother32`.
- **The design lives in [docs/mother32/design.md](../docs/mother32/design.md):** signal flow, jacks and their normalling, the sequencer and its panel logic, decisions and what is not modelled. Keep it current in the same batch as any change.
- **Engine layout:** `Source/Audio/Mother32Engine` wires omega-core's building blocks (oscillators, ladder filter, `AdEnvelope`, transport clock) through a `PatchBay`; `Source/Sequencer/Mother32Sequencer` holds the pattern data and the panel's button logic. Neither has a JUCE dependency; both are unit-tested (`Source/Tests`). `Source/Audio/Mother32Params.h` is the one table of panel knobs that the engine and the host's parameter list share. `Source/Plugin` is the thin host shell on `omega::SynthProcessor`, which also hands the patterns to and from the host's save and load; `Source/UI` lays the panel out on `omega::ui::PanelEditor`.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only the Mother-32's own wiring, parameters, sequencer and presets stay here.
