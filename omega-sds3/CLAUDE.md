# CLAUDE.md: Omega SDS-3

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the SDS-3.

- **What it is:** a four-channel analogue drum synth after the Behringer SDS-3 (sold as the BDS-3), itself a copy of the 1978 Simmons SDS-3. Namespace `omega::sds3`, type id `sds3`, plugin code `Osd3`, CLAP id `com.transwarp.omega-sds3`.
- **The design lives in [docs/sds3/design.md](../docs/sds3/design.md):** what each control does, what is known of the original and what is our own reading of it, decisions and what is missing. Keep it current in the same batch as any change.
- **Engine layout:** `Source/Audio/Sds3Engine` holds four `DrumVoice`s, a `MicTrigger` for each MIC jack, and the shared LFO and `RunGenerator`; no JUCE, unit-tested (`Source/Tests`). `Source/Audio/Sds3Params.h` is the one table of knobs and faders, four channels of `DrumKnob` and then the shared ones. `Source/Plugin` is the thin host shell on `omega::SynthProcessor`; `Source/UI` lays the panel out on `omega::ui::PanelEditor`.
- **The voice has no oscillator.** Tone and noise both come from a ladder filter (`omega-core/Audio/RingingLadder.h`), wired as the Simmons circuit is. The schematic itself is never committed.
- **Words:** the panel says CHANNEL; the code says `drum`, as a channel elsewhere in Omega is a MIDI or mixer channel.
- **Product rule:** anything generic (a block another instrument could use) goes in `omega-core`; only the SDS-3's own wiring, parameters and presets stay here.
