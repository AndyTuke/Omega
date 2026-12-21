# Omega design system

Owner: the `ux-steward` (Sid). Read before any UI work. Product layouts live in `docs/<product>/design-ui.md`.

## Principles

- One design system for the whole family: each plugin is recognisably Omega, and the controls a user learns in one work the same in the others.
- Panels are laid out the way a player of the reference instrument expects to find things (sections and signal flow), drawn in Omega's own style: no copied panel artwork, logos or trademarks.
- All colours, sizes, fonts and strengths are tokens in the shared LookAndFeel in `omega-core/UI`; drawing code uses tokens, never literals.
- Standard controls (knob, switch, step button, jack, patch cable, value readout) are shared components; never a one-off copy.
- Every control reports its name and value to the status bar.
- The editor scales as a whole; layouts are defined at one reference size.

## To decide (first UI rulings)

Colour palette and accent per product, typography, reference window size and scaling steps, knob sizes, the jack and patch-cable look and interaction, step-sequencer button look.

## Design rulings

One line per ruling: date, question, answer, section changed.
