# CLAUDE.md: Omega RS-9

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RS-9.

- **What it is:** the RD-9's sequencer by itself, after the Behringer RS-9: ten tracks of triggers, accents and notes, and a recorded control voltage. It makes no sound. Namespace `omega::rs9`, type id `rs9`, plugin code `Ors9`, CLAP id `com.transwarp.omega-rs9`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **Engine layout:** `Rs9Engine` is `omega-core/Audio/DesignerEngine.h` (shared with the RD-8 and RD-9) with sockets where they have drums. The panel is `omega-core/UI/DesignerPanel.h` with its names over the keys. A change to either needs the RD-8's and RD-9's tests too.
- **Loudness::soft means accented here,** as on the RD-9.
- **The design lives in [docs/rs9/design.md](../docs/rs9/design.md).** Keep it current in the same batch as any change.
