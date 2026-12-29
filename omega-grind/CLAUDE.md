# CLAUDE.md: Omega Grind

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Grind.

- **What it is:** a synth with one digital oscillator of 28 sounds after the Behringer Grind. Namespace `omega::grind`, type id `grind`, plugin code `Ogrd`, CLAP id `com.transwarp.omega-grind`.
- **State:** first version built 2026-12-30, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `GrindEngine` is the whole voice; `MacroOscillator` wraps Plaits (`ThirdParty/plaits`, a static library linked only here); `GrindSequencer` is what the panel's keys do. No JUCE. `GrindParams.h` is the one table of knobs and choices; of every switch the first choice is the left position.
- **Changing Plaits' files:** mark every changed line with a comment beginning `Omega:`. Leave its members cleared at start: the same notes must render the same every time.
- **The design lives in [docs/grind/design.md](../docs/grind/design.md).** Keep it current in the same batch as any change.
