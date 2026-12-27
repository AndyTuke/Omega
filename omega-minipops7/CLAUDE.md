# CLAUDE.md: Omega Mini Pops 7

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Mini Pops 7.

- **What it is:** a drum machine after the Behringer Mini Pops 7 (MP-7), itself after the Korg Mini Pops 7 (1966). Namespace `omega::minipops7`, type id `minipops7`, plugin code `Omp7`, CLAP id `com.transwarp.omega-minipops7`.
- **State:** first version built 2026-12-26 (stages M1 to M4), waiting for the owner's ears and eyes. Its shared name, "Omega Tea Dance", is provisional: the owner chooses, in `product-names.json`; the owner's own builds use another (docs/design-naming.md, "Two sets of names").
- **Engine layout:** `Source/Audio/MiniPopsEngine` holds the voices (omega-core's `StruckRing.h`: `Ring` for the drums, `Rattle` for the noise ones), the balance, and omega-core's `PedalDistortion`; no JUCE, tested in `Source/Tests/EngineTests.cpp`. `MiniPopsParams.h` is the one table of knobs.
- **Patterns:** 32 (I-1 to II-16). `Source/Sequencer/PatternEditing.h` says which instrument is which row and what each pattern starts as; the 20 original rhythms are in `MiniPopsRhythms.h`. They are saved in the project and in presets.
- **The panel follows the owner's picture** (docs/minipops7/design.md). What the lower half does is shared with the RD-78 and RD-6 (`omega-core/UI/StepKeyPanel.cpp`, `Plugin/RhythmBoxProcessor.cpp`), and the whole case with the RD-6 (`UI/StepBoxPanel.h`, which holds the measurements): look at each after a change there. `Source/UI/MiniPopsPrint` holds what only this one has printed; `minipops7_face` in `tools/panel-art/render.py` holds the case, green blocks, knob collars and switch slots at the same places. Add no control or socket the picture has not got.
- **The design lives in [docs/minipops7/design.md](../docs/minipops7/design.md).** Keep it current in the same batch as any change.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only this instrument's own voices, parameters and presets stay here. The step sequencer is the shared `omega-core/Sequencer/DrumSequencer.h`.
- **Circuit diagrams, makers' manuals, photos and memory-chip contents are never committed:** the repository is public.
