# CLAUDE.md: Omega Subharmonicon

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Subharmonicon.

- **What it is:** the polyrhythmic analogue synth: two oscillators with two subharmonic oscillators each, four rhythm generators, two four-step sequencers (working title, called by the reference instrument's name for now: see the owner ruling in [docs/design-plugin-family.md](../docs/design-plugin-family.md)). Namespace `omega::subharmonicon`, plugin code `Osub`, CLAP id `com.transwarp.omega-subharmonicon`.
- **The design lives in [docs/subharmonicon/design.md](../docs/subharmonicon/design.md):** signal flow, jacks and their normalling, decisions and what is not modelled. Keep it current in the same batch as any change.
- **Engine layout:** `Source/Audio/SubharmoniconEngine` wires omega-core's building blocks (oscillators, `SubDivider`, ladder filter, `AdEnvelope`, transport clock, tuning quantiser) through a `PatchBay`; it has no JUCE dependency and is unit-tested (`Source/Tests`). `Source/Audio/SubharmoniconParams.h` is the one table of panel knobs that the engine and the host's parameter list share. `Source/Plugin` is the thin host shell on `omega::SynthProcessor`; `Source/UI` lays the panel out on `omega::ui::PanelEditor`.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only the Subharmonicon's own wiring, parameters and presets stay here.
