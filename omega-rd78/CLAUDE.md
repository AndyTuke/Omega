# CLAUDE.md: Omega RD-78

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the RD-78.

- **What it is:** a rhythm box after the Behringer RD-78, itself after the Roland CR-78 (1978). Namespace `omega::rd78`, type id `rd78`, plugin code `Or78`, CLAP id `com.transwarp.omega-rd78`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over. Songs (TRACK) are printed on the panel but not made.
- **Engine layout:** `Source/Audio/Rd78Voices.h` holds the voices, each from its circuit's values; `Rd78Engine` the mixing, accents and fades; `Source/Sequencer/VariationBar.h` the fills and variations; no JUCE. `Rd78Params.h` is the one table of knobs.
- **Rhythms and patterns:** the 34 rhythms and 7 fills are in `Rd78Rhythms.h`, and sit in the sequencer's slots after the player's 32 patterns (`Rd78Patterns.h`).
- **The panel follows the owner's picture** (docs/reference/queue/rd-78.png). Places are the picture's own pixels, in `Rd78Print.h`. The slide switches' slots are in the face's picture (`rd78_face` in `tools/panel-art/render.py`): one moved in one is moved in the other. Add no control or socket the picture has not got.
- **What the lower half does is shared with the Mini Pops 7** (`omega-core/UI/StepKeyPanel.cpp`, `Plugin/RhythmBoxProcessor.cpp`): a change there is a change to both, so look at both and run both sets of tests.
- **The design lives in [docs/rd78/design.md](../docs/rd78/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
