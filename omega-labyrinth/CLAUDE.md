# CLAUDE.md: Omega Labyrinth

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to Labyrinth.

- **What it is:** the generative sequencer synth (working title, called by the reference instrument's name for now: see the owner ruling in [docs/design-plugin-family.md](../docs/design-plugin-family.md)). Namespace `omega::labyrinth`, plugin code `Olab`, CLAP id `com.transwarp.omega-labyrinth`.
- **The design lives in [docs/labyrinth/design.md](../docs/labyrinth/design.md):** behaviour, the wiring between modules and jacks, status and decisions. Keep it current in the same batch as any change.
- **Engine layout:** `Source/Audio/LabyrinthEngine` wires omega-core's building blocks through a `PatchBay`; it has no JUCE dependency and is unit-tested (`Source/Tests`). `Source/Plugin` is the thin host shell; `Source/Audio/LabyrinthParams.h` is the one table of panel controls that both use.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core/Audio` or `omega-core/Sequencer`; only Labyrinth's own wiring, parameters and sequencer behaviour stay here.
- **Unfinished, by design:** the generative sequencers (jacks read 0 V), the real panel UI (a generic parameter list stands in), and state beyond the parameters.
