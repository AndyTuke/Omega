# CLAUDE.md: Omega TD-3

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the TD-3.

- **What it is:** a bass line synthesizer with its sequencer, after the Behringer TD-3, itself after the Roland TB-303 (1981). Namespace `omega::td3`, type id `td3`, plugin code `Otd3`, CLAP id `com.transwarp.omega-td3`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **Nearly all of it is shared with the TD-3-MO**, in omega-core, namespace `omega::bassline`: `Audio/BassLineEngine.h` with `BassLineParams.h` (one table for both machines) and `DiodeLadder.h`, `Sequencer/BassLineSequencer.h` with `BassLinePatterns.h`, `Plugin/BassLineProcessor`, `UI/BassLineEditor` with `BassLinePrint`. This folder has its name and its sounds. The engine's tests are `omega-td3/Source/Tests/EngineTests.cpp`, for both.
- **The design lives in [docs/td3/design.md](../docs/td3/design.md)**, for both. Keep it current in the same batch as any change.
