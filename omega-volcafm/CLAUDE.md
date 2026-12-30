# CLAUDE.md: Omega Volca FM

Read the family [CLAUDE.md](../CLAUDE.md) first. This file holds only what is specific to the Volca FM.

- **What it is:** a digital FM synth of six voices and six operators after the Korg volca fm (second version). Namespace `omega::volcafm`, type id `volcafm`, plugin code `Ovfm`, CLAP id `com.transwarp.omega-volcafm`.
- **Engine layout:** `VolcaFmEngine` holds `FmVoices` (Mutable Instruments' FM code from Plaits, MIT, at 48 kHz in blocks of 16), an arpeggiator, the shared chorus and reverb, and the shared `MotionSequencer` with a `StepNotes` of six notes a step. No JUCE in any of them. Only `FmVoices.cpp` includes Plaits' headers.
- **`ProgramBank` is written by the window, MIDI and project loads, and read by the sound:** every byte is atomic and `version()` says that something changed. One sound at a time has unsaved changes.
- **A note that starts on the same block as another program** would be heard with the old one's envelope: `FmVoices` marks it `early` and begins it again. Keep that when changing `adopt()` or `start()`.
- **No sound of Yamaha's or Korg's is in here.** The 32 factory sounds are ours; anyone's own `.syx` files load by hand or by MIDI. Never add one from elsewhere.
- **The design lives in [docs/volcafm/design.md](../docs/volcafm/design.md).** Keep it current in the same batch as any change.
