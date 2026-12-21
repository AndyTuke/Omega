# Omega plugin family — shared architecture

Owner: the `architecture-steward` (Ted). Read before structural or cross-plugin work.

## What Omega is

A family of Windows VST3 + CLAP synth and sequencer plugins, each modelled on a semi-modular hardware instrument. The owner holds the hardware manuals, which live in [reference/](reference/README.md) as the behavioural reference.

| Plugin (working title) | Reference instrument | What it is |
|---|---|---|
| Percussion synth | Moog DFAM | Analogue-style percussion synth: two VCOs and noise, a 4-pole ladder filter, attack/decay envelopes and an 8-step sequencer with per-step pitch and velocity, with a patch bay. |
| Semi-modular mono synth | Moog Mother-32 | Mono synth: one VCO (saw/pulse), ladder filter with high/low-pass modes, LFO, envelope, a 32-step sequencer and a patch bay. |
| Generative sequencer synth | Moog Labyrinth | Two VCOs with wavefolding, a state-variable filter and a dual 8-step generative (bit-shift) sequencer that can be "corrupted", with a patch bay. |

Product names, plugin codes and folder names are set by the owner and recorded in [design-naming.md](design-naming.md) before a product folder is created. Until then the working titles above are used in docs and the backlog.

## Reference, not copy

The plugins reproduce how the reference instruments **behave and sound**. They do not use the manufacturer's trademarks (brand or product names) in product names, plugin IDs, binaries or UI, and they do not copy panel artwork, logos or manual text. UI is Omega's own design system ([design-ui-family.md](design-ui-family.md)); manuals are written fresh by the `docs-steward`. How the originals may be mentioned in marketing is the owner's decision.

## Monorepo shape

- `omega-core/` is the shared platform. Everything generic lives here: `ProcessorBase` (APVTS, state save/restore, cached parameter pointers), `EditorBase` (the shared editor shell), and, as they are written, the shared DSP (oscillators, ladder and state-variable filters, envelopes, VCAs, noise, wavefolder), the step-sequencer core, the patch-bay / modulation routing, presets and the shared UI components.
- `<product>/` holds only what makes that instrument itself: its voice architecture, its sequencer variant, its parameter layout and its panel layout.
- omega-core never depends on a plugin (`tests/scripts/check-core-boundary.ps1`).
- **A second product needing a behaviour moves it into omega-core** before the second copy is written. The three instruments share most building blocks (ladder filter, VCO shapes, AD envelopes, step sequencing, patch points), so expect most DSP to land in omega-core.

`omega-core` is an INTERFACE library: its sources compile into each plugin with that plugin's JUCE settings.

## Platform contract

- A product's processor derives from `omega::ProcessorBase`, passing its buses, state type and parameter layout; it implements `prepareToPlay`, `releaseResources`, `processBlock` and `createEditor`.
- A product's editor derives from `omega::EditorBase`.
- Every parameter is in the APVTS. Parameter pointers come from `ProcessorBase::parameterPointer` once, at construction.
- All allocation happens in `prepareToPlay`; `processBlock` never allocates, locks, logs or does I/O.

## Patch bay (to be designed)

Each reference instrument has a patch bay that re-routes signals. How patch cables are modelled (a fixed list of jacks per product, connections stored in the APVTS state, evaluated as a per-block routing graph on the audio thread without allocation) is the first structural ruling to make, before the first product's engine. It belongs in this document.

## Build and packaging

- Windows x64 only, built with MSVC from CMake. `JUCE_PATH` points at the JUCE tag in `juce-version.txt`.
- Each plugin is declared with `omega_add_plugin(...)` ([../cmake/OmegaPlugin.cmake](../cmake/OmegaPlugin.cmake)): VST3 + CLAP, sources from `<product>/Source/` except `Source/Tests/`.
- One shared build number (`build_number.txt`, written to `omega-core/Plugin/BuildNumber.h` at build time); version `v<major>.<minor>.<build>` with the base from `version.txt`. Policy in CLAUDE.md, "Build workflow".
