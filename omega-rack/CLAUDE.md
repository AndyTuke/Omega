# CLAUDE.md: Omega Rack

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the rack.

- **What it is:** eight slots for sound sources (1 to 8, one mixer channel each) and eight for sequencers (A to H, no channel), each holding one Omega instrument or nothing (the counts are `numChannels` and `numSequencerSlots` in RackCables.h; never write 8), patched together with cables, with a mixer; plugin (main out plus eight aux outs) and Standalone. Namespace `omega::rack`, plugin code `Orck`, CLAP id `com.transwarp.omega-rack`.
- **The design lives in [docs/rack/design.md](../docs/rack/design.md);** the structural rules are in [docs/design-plugin-family.md](../docs/design-plugin-family.md), "Hosting instruments: Omega Rack". Keep both current in the same batch as any change.
- **How it runs:** the rack compiles the instruments in (it links every `-instrument` library) and drives each slot's own `SynthProcessor` through the engine interface, never `processBlock`: every engine sample it copies each cross-instrument cable into its destination's external input, then ticks every slot. It is the only place apart from a `PluginEntry.cpp` that may name products or use `JucePlugin_*`.
- **Threads:** slots and cables change on the message thread and reach the audio thread as one immutable snapshot, handed over without a lock; an instance or snapshot is destroyed on the message thread once the audio thread has moved past it.
