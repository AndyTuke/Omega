# Omega design system

Owner: the `ux-steward` (Sid). Read before any UI work. Product layouts live in `docs/<product>/design-ui.md` where one exists (first: [rack/design-ui.md](rack/design-ui.md)); the instruments' panel layouts are still in their code and `design.md`.

## Principles

- One design system for the whole family: each plugin is recognisably Omega, and the controls a user learns in one work the same in the others.
- Panels are laid out the way a player of the reference instrument expects to find things (sections and signal flow), and look as close to it as is practical (owner, 2026-12-24); makers' logos stay out while the repository is public.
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

**Stacks.** A jack holds a stack of plugs: an output holds the plugs of every cable it feeds; an input holds its own cable's plug at the bottom and the plugs of any cables stacked on it above. Each plug higher in the stack is drawn offset down-right by `size::plugStackDx` 3, `size::plugStackDy` 4 from the one below, up to `size::plugStackMaxSteps` 3 offsets (further plugs sit on the third), so the stack stays inside the jack's own area. The newest plug is on top. Every plug is drawn from above as a jack plug: its soft shadow, a metal collar of `size::plugRadius` 10 (`colour::capLight` to `colour::capDark`, lit from up and left), a cap in the cable's colour of `size::plugBodyRadius` 7 shaded the same way, and a dark centre dot of `size::plugSocketRadius` 2 in `colour::jackHole`: the socket in its back that shows another lead can go in. A rope starts from its plug's drawn position. Picking finds the topmost plug under the pointer first.

**Gestures.** Plain drag does what the jack's kind suggests; Ctrl-drag (Cmd-drag on a Mac) does the other thing.

| On | Plain drag | Ctrl-drag (Cmd on Mac) |
|---|---|---|
| An output | a new cable from it; its plug goes on top of the stack | lifts the plug under the pointer (else the top one) |
| An input with no cable | a new cable, dragged to an output | the same as a plain drag |
| An input with a cable | lifts the plug under the pointer (else the top one) | a new cable stacked on top: same source, dragged to another input |

**Dropping.** A cable has a *near end* (the plug in an input) and a *far end* (the plug in an output or stacked on an input).

- A near end dropped on an input patches that input, replacing any cable it had. A lifted near end takes its colour and every cable stacked on it with it.
- A far end dropped on an output re-sources the cable from that output. Dropped on an input that has a cable, it stacks there and the cable now reads that input's source. Dropped on an input without a cable, it does nothing.
- **A cable only ever joins an output to an input.** A plug dropped on a jack of the wrong kind (a near end on an output, so an output into an output; a far end on an input with no cable, so an input into an input) changes nothing: a new cable disappears, a lifted cable goes back where it was, and the status bar says why (`Can't patch into an output: drop it on an input`, `Can't patch an input into an input: drop it on an output, or on a patched input to share its signal`). The same words show while the plug is held over that jack.
- Dropped anywhere else (not on a jack), a lifted cable is unplugged ("Cable unplugged" in the status bar); a new cable just disappears. A drop that would make a stack loop (a cable stacked, through others, on itself) is refused and the plug springs back.
- When an input's cable is unplugged or re-sourced by the user (drag, right-click Unplug, the source menu), the cables stacked on it keep their own source and are re-drawn from that output, at the top of its stack; their stack link is cleared. A stack link made invalid any other way (automation, a preset, the host) is ignored, not cleared, so the cable is drawn from its output.

**The cable's look.** A thick, smooth lead (`size::cableWidth` 6) in muted colours (the twelve swatches: red, orange, yellow, green, teal, blue, purple, pink, brown, grey, white, black; `colour::cableDefault` the red): a soft two-step shadow on the panel offset down-right (`size::cableShadowDx` 1.5, `size::cableShadowDy` 3.5), a dark edge, the body, a darker underside and a thin shine along the top, and a short thicker boot (13 pixels) where it leaves each plug.

**While dragging**, a lifted cable is drawn in its own colour; a new one (stacked or not) in `colour::cableDefault`. The status bar says what a drop will do on the jack under the pointer, for example `Drop to patch VCA into VCF CUTOFF` or `Drop to stack on VCF CUTOFF (reads VCA)`.

**Hover text** (status bar), with "Ctrl" read as "Cmd" on a Mac:

- Output with no cables: `VCA (output): drag to an input to patch`.
- Output with cables: `VCA (output): feeds VCF CUTOFF, MIX CV. Drag for another cable, Ctrl-drag a plug to move it, right-click for the list`.
- Input with a cable: `VCF CUTOFF (input): patched from VCA. Drag the plug to move it, Ctrl-drag to take VCA on to another input, right-click for colour or unplug`; if cables are stacked on it, add `Stacked on it: MIX CV.`
- Input with no cable: as today.

**Menus.** Right-click an input: as today (Unplug, Cable colour, Choose source). Right-click an output: a header `VCA feeds`, one submenu per cable named by its input (Unplug, Cable colour), then `Unplug all`.

### Across panels (Omega Rack)

In the rack window every jack of every shown panel, and of the rack's own panel, is on **one cable layer**, and every rule above holds across panels unchanged: one input, one cable; stacks on any jack mixing cables inside one instrument and cables between instruments; Ctrl-drag; drop rules; colours; the same rope.

- **One owner for all drawing and gestures.** Inside the rack an instrument panel's own patch panel draws nothing and takes no mouse events: the rack's layer draws every cable (inside one panel or between two) and handles every press, drag, drop, hover and menu on every jack, writing an instrument's cable parameter for a cable inside it and the rack's cable list for a cable between slots. The panel only supplies where its jacks are and what they are called. Two layers (each panel's own for its cables, an overlay for cables between panels) are refused: a jack's stack would be drawn by two components that must agree on its order, a drag would have to change owner when it leaves its panel, the newest cable would not always be on top, and an output's menu and hover text would each know only half its cables. How the one layer is built (the shared `PatchPanel` taught several patch bays, or a shared cable model under it) is the architecture's call; it is the shared component, not a rack copy.
- **Drawing order:** every rope above every panel and rail, newest on top, whichever kind. The layer is clipped to the slot stack and the rack panel; a rope never crosses the rack bar or the status bar.
- **How far a rope hangs:** a rope is the gap between its plugs plus 12% plus 46 pixels, except that a long rope gets less slack, so that it never sags more than about 120 reference pixels below its ends. Short ropes (inside one panel) are unchanged; a rope from a slot down to an OUT jack no longer drops across the whole mixer. Token `size::ropeMaxSag` (120, Theme.h).
- **An end scrolled out of view:** the rope runs on to the jack's real position and is cut off by the edge of the stack, so it points where it goes. No edge markers; hovering the jack at the other end names it.
- **An end in a folded slot:** drawn as its plug stack on the slot's header rail, at the jack's own x, on the rail's centre line. Those plugs are not grabbed; hover says `1 DFAM is folded: VCA. Show the panel to move this cable`.
- **Dragging near an edge** of the slot stack (within 48 reference pixels of its top or bottom, inside the stack) scrolls it, faster the nearer the edge, up to 1200 reference pixels a second; above the top edge (the rack bar) it goes on at full speed. Below the bottom edge it never scrolls: that is the rack panel, where the OUT jacks are drop targets, and the stack must keep still while a plug is carried to them. Resting on a folded slot's rail for 600 ms during a drag shows its panel.
- **Names.** A jack in the same slot as the jack being hovered or dragged is named bare (`VCF CUTOFF`); a jack in another slot by slot number, instrument and jack (`3 MOTHER-32 VCF CUTOFF`); a rack jack as `RACK OUT 1`. Every hover, drop and menu text above uses these, for example `Drop to patch VCA into 3 MOTHER-32 VCF CUTOFF` or `VCA (output): feeds VCF CUTOFF, 3 MOTHER-32 VCO 1 FM. ...`.
- **Choose source** on an input lists the instrument's own outputs as today, then one submenu per other loaded slot (`2 DFAM`) with its outputs.
- **The rack's OUT jacks** are inputs. Hover with no cable: `OUT 1 (input to mixer channel 1): plays slot 1's DFAM until a cable is patched. Drag to an output to patch` (`plays nothing` for an empty slot). With a cable, as any input.

## Panels inside another window

How an instrument's panel appears inside the Omega Rack (and any future host window). The panel is the instrument's own editor, not a redrawing of it.

- Shown at **1500 x 640** reference pixels: the panel itself, with its own preset bar. Its status strip (reference y 640 to 668) is not shown and its version text is not drawn; the host window shows both once.
- **Every status message goes to the host window's one status bar.** The panel's controls report exactly as in their own window; only where the text appears changes. Applies to every instrument editor (`PanelEditor` and `LabyrinthEditor` alike).
- It is scaled only by the host window's zoom and is not resizable on its own. Nothing else changes: same controls, same gestures, same look.

**Walnut cheeks.** One shared drawing (`OmegaLookAndFeel::drawWoodCheek`): a rounded end, darkest at both edges and lightest a little in from the outside, with broad soft bands of figure and about 25 fine grain lines that wander slowly down the length, a shadow line against the panel and a faint highlight on the outer edge. The grain is placed by height, so cheeks drawn one under another join up; in the rack one strip runs unbroken down each side of the whole column of slots.

**Panel backdrop.** The black panel, walnut cheeks (`PanelEditor::cheek` 22) and screws (14 from the top and bottom edges, 44 in from the ends) are one shared drawing for a panel of any height, used by the instrument panels, the rack's own panel and the rack's empty-slot plates. Its screw colours and edge highlight are tokens (`colour::screwHead`, `colour::screwRim`, `colour::screwSlot`, `strength::panelEdge` 0.06). The screws are part of that one drawing, not placed by each caller: radius 8, 44 in from the ends; four, 14 from the top and bottom edges, on a panel 100 or more high; two on the centre line on a lower one (the rack's empty-slot plate). Rails take the same screw at radius 6.

**Panel title.** The title (`OMEGA MOTHER-32`, 24 bold), its rule, the two-line subtitle (11 bold) and the `omega` mark (40 plain) are one shared drawing, each line as wide as its text (measured, never a fixed box, so `SEMI-MODULAR ANALOG PERCUSSION SYNTHESIZER` is never cut off), given the title's top-left and the mark's centre x and top y; the instruments put the mark on the title's row, the rack under it. No window prints a title of its own.

## Bar buttons

Buttons on the window's chrome (the preset bar's arrows and SAVE, the rack bar's zoom, the slot header rails) are one shared bar button, the preset bar's look: a rounded rectangle (radius 3) filled `colour::barButton`, `colour::barButtonHover` under the pointer, a 1 px `colour::knobRim` outline, centred text 11.5 in `colour::text`. Height 22 on rails, 26 on bars. On a panel's face a button is always an `LedButton`, never a bar button. A bar button reports to the status bar on hover and after a click, `NAME:  value  |  what a click does`; the value is the current state (a zoom of `80%`, not the word "smaller"). Every bar button does something when clicked; a readout that only shows a value is printed text, or is given a menu of its values.

**LED buttons report after a click too.** An `LedButton` that switches a value (MUTE, SOLO, any on/off) reports `Name:  value  |  what a click does` on hover and again straight after each click, built from the parameter at that moment, never a fixed string; the shared `LedButton` takes its hint as a function, as `BarButton` does, so no window writes its own refresh.

## Omega Rack tokens

New in `omega-core/UI/Theme.h` for the rack window ([rack/design-ui.md](rack/design-ui.md)):

| Token | Value | Use |
|---|---|---|
| `colour::railTop` | `0xff2a2b2f` | slot header rail, top of its gradient |
| `colour::railBottom` | `0xff17181a` | slot header rail, bottom |
| `colour::railEdge` | `0xff3c3d42` | 1 px line along the rail's top |
| `colour::barButton` | `0xff17181a` | bar button fill (the preset bar's current literal) |
| `colour::barButtonHover` | `0xff2c2d31` | bar button under the pointer (the preset bar's current literal) |
| `colour::muteLit` | `0xffe5534b` | a lit MUTE |
| `colour::soloLit` | `0xffe8a33d` | a lit SOLO |
| `colour::ownOutLit` | `0xff4fb3c8` | a lit OWN OUT (cool blue-green: a routing state, kept apart from the warm MUTE and SOLO) |
| `colour::woodDeep` | `0xff3a2414` | the walnut's dark grain lines and the cheek's rounded edges |

## To decide (first UI rulings)

Colour palette and accent per product, typography, reference window size and scaling steps, knob sizes, the jack look, step-sequencer button look. (The toggle switch and the cable interaction are decided above.)

## Design rulings

One line per ruling: date, question, answer, section changed.

- 2026-12-23. Switch graphics "can be improved" (outside feedback): draw the toggles as chrome bat toggles seen from above, with a smaller nut than a jack, shading and shadows, position names printed by `selector` at the bat's reach, a target covering them, and `NAME: value` in the status bar. Section "Toggle switch".
- 2026-12-23. Stackable cables (outside feedback): outputs show a visible stack of plugs; Ctrl-drag (Cmd on Mac) on a cabled input stacks a new cable with the same source; Ctrl-drag on an output lifts a plug; stacked cables re-draw from their output when the cable below is unplugged; no summing. Section "Patch cables".
- 2026-12-23. Omega Rack window (R3): one column of panels, slot 1 at the top, scrolling vertically only; rack bar pinned at the top, rack panel (OUT jacks, mixer, macro space) and one status bar pinned at the bottom; zoom 50% to width fit, Fit by default; slot header rails with fold, MIDI, CHANGE, REMOVE (both ask first); empty slots load from four LED buttons. Layout in [rack/design-ui.md](rack/design-ui.md).
- 2026-12-23. Cables in the rack: one layer owns every jack and every cable (inside a panel or between panels); the two-layer split is refused. Ends scrolled away are cut off at the edge; ends in folded slots sit on the rail; edge auto-scroll while dragging; other slots' jacks named `3 MOTHER-32 VCF CUTOFF`. Section "Across panels (Omega Rack)".
- 2026-12-23. A panel inside another window: 1500 x 640, no status strip or version text, its messages go to the window's one status bar; the panel backdrop is one shared drawing for any height. Section "Panels inside another window".
- 2026-12-23. Rack R3 review: the rail's MIDI, CHANGE and REMOVE move to the left (260, 360, 450) because folded plugs land on the right; the rack bar's layout is fixed (preset bar at 600 in line with the instruments', zoom 1010 to 1190); the readout gets a menu; zoom, MUTE and SOLO report their current value; screws and the title become part of the shared drawings; the rack title is `OMEGA RACK  |  EIGHT-SLOT INSTRUMENT RACK` with the mark below. Sections "Panels inside another window", "Bar buttons"; [rack/design-ui.md](rack/design-ui.md).
- 2026-12-23. Chrome buttons are one shared bar button (the preset bar's look, its literals made tokens); panel faces keep LED buttons. Mixer uses `PanelKnob` knobs, no faders (no fader control in the family). Sections "Bar buttons", "Omega Rack tokens".
- 2026-12-23. A rope never sags more than about 120 reference pixels below its ends; long ropes get proportionally less slack (Claude, after Sid's R3 review saw ropes to the OUT jacks cross the mixer). Section "Across panels".
- 2026-12-23. Rack R3 re-review: the panel subtitle is measured, never cut off (DFAM's read `SYNTHE`); drag auto-scroll never runs below the slot stack (the OUT row is a drop target); Ctrl and the wheel zooms anywhere in the rack window, controls pass it on; the drag, latch and sag constants become Theme tokens. Sections "Panel title", "Across panels"; [rack/design-ui.md](rack/design-ui.md) "Zoom and scrolling".
- 2026-12-23. LED buttons and indicator lights keep a margin round their face for what they draw outside it (a lit glow, a pad's black ring), so nothing is cut off; clicks and the no-overlap rule use the face only (`LedButton::boundsFor`, `IndicatorLight::boundsFor`). Owner's report that some lights were cut off.
- 2026-12-23. Rack cables, walnut and OWN OUT review: `colour::ownOutLit` 0xff4fb3c8 accepted (a routing state, cool, apart from the warm MUTE red and SOLO amber); OWN OUT at x + 60 clears the next OUT jack; the cable and plug shading strengths (shadow, edge, underside, shine, boot length, plug shadow and highlight) must be `Theme.h` tokens like every other strength. Section "Omega Rack tokens".
