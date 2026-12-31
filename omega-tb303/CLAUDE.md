# CLAUDE.md: Omega TB-303

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the TB-303.

- **What it is:** a bass line synthesizer with its sequencer, after the Roland TB-303 (1981), as close to the original as we can get. Namespace `omega::tb303`, type id `tb303`, plugin code `Ot33`, CLAP id `com.transwarp.omega-tb303`.
- **Shared with the TD-3 and TD-3-MO** (omega-core, `omega::bassline`): the sequencer, the engine around the voice, the key logic (`UI/BassLinePanel`), the processor. It is the third `Model`, `original`.
- **Its own:** the voice, `omega-core/Audio/BassLineCircuit.h`, worked out from the component values in Roland's service notes (the later two keep `BassLineVoice.h`); the front, `Source/UI`; its sounds. Its voice's tests are `Source/Tests/EngineTests.cpp`; the sequencer's are the TD-3's.
- **The stickers are part of the plugin** and of every picture of it (owner, 2026-12-31): `Source/UI/Art/sticker-1.png` to `sticker-5.png`. OOOD is the owner's friend's band; the sticker is there as a present.
- **The design lives in [docs/tb303/design.md](../docs/tb303/design.md).** Keep it current in the same batch as any change.
