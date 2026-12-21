# Issues

**Tally (updated 2026-12-21): Open 6 · On Hold 0 · Closed 0 · Total 6**

**Status key:** ✅ Closed | 🔴 Open | 🟡 On Hold (deferred, blocked, or pending external action)

Test pass/fail tracking lives in [tests.md](tests.md), not this backlog. Use this file for bugs / features / audit findings only.

## 🔴 Open

**Open items are in recommended development order, not number order.** Work from the top; a new item goes on the top until it is ranked into place. On Hold and Closed stay highest number first. Stages: **A** platform decisions (names, patch bay, design system), **B** shared DSP and sequencer core in omega-core, **C** percussion synth (DFAM reference), **D** semi-modular mono synth (Mother-32 reference), **E** generative sequencer synth (Labyrinth reference).

| # | Description | Status | Closed Build |
|---|---|---|---|
| 1 | **[family/naming] Choose the three product names, folders and plugin codes.** P1 · logged by Claude 2026-12-21 · Stage A. Fill the products table in docs/design-naming.md (original names, no manufacturer trademarks), then create each product folder with omega_add_plugin. · Needs: Andy's decision, architecture-steward. | 🔴 Open | — |
| 2 | **[docs/reference] Add the DFAM, Mother-32 and Labyrinth manuals to docs/reference/.** P1 · logged by Claude 2026-12-21 · Stage A. The behavioural reference for stages C to E. Repository stays private while they are in it. · Needs: Andy to supply the files. | 🔴 Open | — |
| 3 | **[omega-core/architecture] Design the patch bay and modulation routing model.** P1 · logged by Claude 2026-12-21 · Stage A. Jacks per product, connections saved in the APVTS state, evaluated per block on the audio thread without allocation; record in docs/design-plugin-family.md. · Needs: architecture-steward ruling, dsp-steward check of the audio-thread design. | 🔴 Open | — |
| 4 | **[omega-core/UI] First design-system rulings.** P2 · logged by Claude 2026-12-21 · Stage A. Palette and per-product accent, typography, reference window size and scaling, knob, switch, step-button, jack and cable look; record in docs/design-ui-family.md. · Needs: ux-steward, Andy for taste calls. | 🔴 Open | — |
| 5 | **[omega-core/Audio] Shared DSP building blocks.** P2 · logged by Claude 2026-12-21 · Stage B. Anti-aliased VCO shapes, 4-pole ladder filter, state-variable filter, AD/ADSR envelopes, VCA, noise, wavefolder, all shared by the three instruments, each with unit tests. Not started. · Needs: dsp-steward, test-steward. | 🔴 Open | — |
| 6 | **[omega-core/Sequencer] Shared step-sequencer core and host sync.** P2 · logged by Claude 2026-12-21 · Stage B. Clocking from the host transport and internally, step advance, per-step values; covers the 8-step, 32-step and dual 8-step generative variants as configurations. Not started. · Needs: architecture-steward, dsp-steward, test-steward. | 🔴 Open | — |

## 🟡 On Hold

| # | Description | Status | Closed Build |
|---|---|---|---|

Closed rows are in [backlog-closed.md](backlog-closed.md); the tally above counts both files.
