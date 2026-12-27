# CLAUDE.md: Omega SY-1

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the SY-1.

- **What it is:** a two-channel analogue percussion synthesizer after the Behringer Syncussion SY-1, itself after the Pearl Syncussion (1979). Namespace `omega::sy1`, type id `sy1`, plugin code `Osy1`, CLAP id `com.transwarp.omega-sy1`.
- **State:** first version built 2026-12-27, panel and rack slot included; waiting for the owner's ears.
- **Engine layout:** `DrumChannel` is one half: two triangle oscillators, noise, filter, amplifier, sweep and LFO. `Sy1Engine` holds two, the sockets, the pulse detectors (`omega-core/Audio/MicTrigger.h`, shared with the SDS-3) and the two ways with MIDI notes. No JUCE.
- **It has no master volume,** only an OUTPUT fader for each channel; the loudness tuner (`omega-rack-tests levels sy1 tune`) scales the two together.
- **The design lives in [docs/sy1/design.md](../docs/sy1/design.md).** Keep it current in the same batch as any change.
