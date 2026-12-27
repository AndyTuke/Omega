# CLAUDE.md: Omega TD-3-MO

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the TD-3-MO.

- **What it is:** the TD-3 with a sub oscillator, more envelope and filter knobs and thirteen sockets, after the Behringer TD-3-MO. Namespace `omega::td3mo`, type id `td3mo`, plugin code `Otdm`, CLAP id `com.transwarp.omega-td3mo`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's look-over.
- **Nearly all of it is shared with the TD-3**, in omega-core, namespace `omega::bassline`: `Audio/BassLineEngine.h` with `BassLineParams.h` (one table for both machines) and `DiodeLadder.h`, `Sequencer/BassLineSequencer.h` with `BassLinePatterns.h`, `Plugin/BassLineProcessor`, `UI/BassLineEditor` with `BassLinePrint`. This folder has its name and its sounds. The engine's tests are `omega-td3/Source/Tests/EngineTests.cpp`, for both.
- **The design lives in [docs/td3/design.md](../docs/td3/design.md)**, for both. Keep it current in the same batch as any change.
