# CLAUDE.md: Omega Volca Drum

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Volca Drum.

- **What it is:** a six-part digital drum machine after the Korg volca drum. Namespace `omega::volcadrum`, type id `volcadrum`, plugin code `Ovpc`, CLAP id `com.transwarp.omega-volcadrum`.
- **Engine layout:** `VolcaDrumEngine` holds twelve `Layer`s (two a part), what spoils a part's sound, one `WaveGuide` for all, and the shared `MotionSequencer`. No JUCE in any of them.
- **A layer's number is `part + 6 * which`**: the layers are voices 0 to 11 of the recorded knobs, and the wave guide is voice 12. What is written on a step (chance, slices, accent) is in the part's first voice, in lanes of its own.
- **A `Kit` is one row of numbers** (`VolcaDrumParams.h`); the parameters, the kits in the state and `VolcaDrumKits.cpp` all follow its order.
- **Our presets are a kit and a beat with the same name** (`VolcaDrumKits.cpp`, `VolcaDrumBeats.cpp`).
- **No Korg kit, program or sound may enter this repository.**
- **The design lives in [docs/volcadrum/design.md](../docs/volcadrum/design.md).** Keep it current in the same batch as any change.
