# Omega design system

Owner: the `ux-steward` (Sid). Read before any UI work. Product layouts live in `docs/<product>/design-ui.md`.

## Principles

- One design system for the whole family: each plugin is recognisably Omega, and the controls a user learns in one work the same in the others.
- Panels are laid out the way a player of the reference instrument expects to find things (sections and signal flow), drawn in Omega's own style: no copied panel artwork, logos or trademarks.
- All colours, sizes, fonts and strengths are tokens in the shared LookAndFeel in `omega-core/UI`; drawing code uses tokens, never literals.
- Standard controls (knob, switch, step button, jack, patch cable, value readout) are shared components; never a one-off copy.
- Every control reports its name and value to the status bar.
- The editor scales as a whole; layouts are defined at one reference size.

## Toggle switch

The panels' two- and three-position toggles (`ThreeWaySwitch`, placed by `PanelEditor::selector`) are drawn as the reference instruments' miniature chrome bat toggles, seen from above. The drawing lives in one shared function in `OmegaLookAndFeel` (`drawToggleSwitch (g, centre, positions, position)`); the switch component only calls it. Every size and strength below is a token in `omega-core/UI/Theme.h`, drawn at the reference size (the editor scales as a whole).

| Part | Drawing | Tokens |
|---|---|---|
| Shadow on the panel | a circle under the nut, offset down-right | `size::shadowDx` 2, `size::shadowDy` 3, `strength::dropShadow` 0.45 (black) |
| Hex nut | six-sided, smaller than a jack's so a switch never reads as a jack; gradient top-left light to bottom-right dark, thin dark outline | `size::switchNutRadius` 11; `colour::jackNut` to `colour::jackNutDark`; outline 1 px black at `strength::nutOutline` 0.6 |
| Bushing | a round threaded collar on the nut | `size::switchBushingRadius` 7; gradient `colour::capDark` to `colour::jackNutDark`; outline as the nut |
| Bat (end positions) | a tapered chrome lever from the bushing centre to the position, narrow at the base and wider at the tip (the tip is nearer the eye); shaded across its width, light on the left; its shadow is drawn first, offset like the nut's | `size::switchPitch` 20 (centre to tip); `size::switchBatBase` 2.5 and `size::switchBatTip` 3.5 (half-widths); `colour::capLight` to `colour::capDark` |
| Bat tip | a ball on the end of the bat, lit from the top-left, dark outline | `size::switchTipRadius` 4.5; radial `colour::capLight` (highlight at a third of the radius up-left) to `colour::capDark`; outline 1 px `colour::knobBody` |
| Middle position (three-way) | the bat points at the viewer: only the tip ball, centred on the bushing and a quarter larger, with its shadow | `size::switchTipRadius` x 1.25 |

- **Position names** are printed by `PanelEditor::selector` itself, not placed by hand: one name per position, centred on the bat tip's height (top `-switchPitch`, middle 0, bottom `+switchPitch` for both two- and three-position switches), on the side the original prints them, the near edge `size::switchLegendGap` 22 from the switch centre. They stay plain printed text; the selected name is not lit (the original's look).
- **Target.** The switch's bounds cover the switch and its printed names; the height is `3 * switchPitch` (60) for both kinds, so each position's share of the height is centred on its name. Click a name or anywhere in its share, drag, or scroll.
- **Status bar.** On mouse-enter and after every change: `NAME:  value` (the parameter's name and value text, as a knob reports), then `  |  ` and the switch's explanation (what each position does). A click therefore shows the new value at once.
- **No hover glow, no lit colour.** Hover feedback is the status bar, as for knobs and buttons.

## Patch cables

How a jack, plug and cable behave on every panel, and on the Omega Rack's cable layer across panels (one shared component; the rack does not copy it). Plug and stack sizes are tokens in `omega-core/UI/Theme.h`.

**Model.** Each input reads one source (its cable parameter); that does not change. Two outputs are never summed into one input (on the hardware that would short them). A cable may be *stacked*: its far end sits on the back of the plug in another input instead of in an output. A stacked cable still reads the same output as the input it is stacked on; the stack only says where its rope is drawn from. The stack link, like the cable's colour, is non-parameter state saved with the project.

**Stacks.** A jack holds a stack of plugs: an output holds the plugs of every cable it feeds; an input holds its own cable's plug at the bottom and the plugs of any cables stacked on it above. Each plug higher in the stack is drawn offset down-right by `size::plugStackDx` 3, `size::plugStackDy` 4 from the one below, up to `size::plugStackMaxSteps` 3 offsets (further plugs sit on the third), so the stack stays inside the jack's own area. The newest plug is on top. Every plug is drawn as today (`size::plugRadius` 7 dark rim, 5 coloured body) with a dark centre dot of `size::plugSocketRadius` 2 in `colour::jackHole`: the socket in its back that shows another lead can go in. A rope starts from its plug's drawn position. Picking finds the topmost plug under the pointer first.

**Gestures.** Plain drag does what the jack's kind suggests; Ctrl-drag (Cmd-drag on a Mac) does the other thing.

| On | Plain drag | Ctrl-drag (Cmd on Mac) |
|---|---|---|
| An output | a new cable from it; its plug goes on top of the stack | lifts the plug under the pointer (else the top one) |
| An input with no cable | a new cable, dragged to an output | the same as a plain drag |
| An input with a cable | lifts the plug under the pointer (else the top one) | a new cable stacked on top: same source, dragged to another input |

**Dropping.** A cable has a *near end* (the plug in an input) and a *far end* (the plug in an output or stacked on an input).

- A near end dropped on an input patches that input, replacing any cable it had. A lifted near end takes its colour and every cable stacked on it with it.
- A far end dropped on an output re-sources the cable from that output. Dropped on an input that has a cable, it stacks there and the cable now reads that input's source. Dropped on an input without a cable, it does nothing.
- Dropped anywhere else, or on a jack of the wrong kind, a lifted cable is unplugged ("Cable unplugged" in the status bar); a new cable just disappears. A drop that would make a stack loop (a cable stacked, through others, on itself) is refused and the plug springs back.
- When an input's cable is unplugged or re-sourced by the user (drag, right-click Unplug, the source menu), the cables stacked on it keep their own source and are re-drawn from that output, at the top of its stack; their stack link is cleared. A stack link made invalid any other way (automation, a preset, the host) is ignored, not cleared, so the cable is drawn from its output.

**While dragging**, a lifted cable is drawn in its own colour; a new one (stacked or not) in `colour::cableDefault`. The status bar says what a drop will do on the jack under the pointer, for example `Drop to patch VCA into VCF CUTOFF` or `Drop to stack on VCF CUTOFF (reads VCA)`.

**Hover text** (status bar), with "Ctrl" read as "Cmd" on a Mac:

- Output with no cables: `VCA (output): drag to an input to patch`.
- Output with cables: `VCA (output): feeds VCF CUTOFF, MIX CV. Drag for another cable, Ctrl-drag a plug to move it, right-click for the list`.
- Input with a cable: `VCF CUTOFF (input): patched from VCA. Drag the plug to move it, Ctrl-drag to take VCA on to another input, right-click for colour or unplug`; if cables are stacked on it, add `Stacked on it: MIX CV.`
- Input with no cable: as today.

**Menus.** Right-click an input: as today (Unplug, Cable colour, Choose source). Right-click an output: a header `VCA feeds`, one submenu per cable named by its input (Unplug, Cable colour), then `Unplug all`.

## To decide (first UI rulings)

Colour palette and accent per product, typography, reference window size and scaling steps, knob sizes, the jack look, step-sequencer button look. (The toggle switch and the cable interaction are decided above.)

## Design rulings

One line per ruling: date, question, answer, section changed.

- 2026-12-23. Switch graphics "can be improved" (outside feedback): draw the toggles as chrome bat toggles seen from above, with a smaller nut than a jack, shading and shadows, position names printed by `selector` at the bat's reach, a target covering them, and `NAME: value` in the status bar. Section "Toggle switch".
- 2026-12-23. Stackable cables (outside feedback): outputs show a visible stack of plugs; Ctrl-drag (Cmd on Mac) on a cabled input stacks a new cable with the same source; Ctrl-drag on an output lifts a plug; stacked cables re-draw from their output when the cable below is unplugged; no summing. Section "Patch cables".
