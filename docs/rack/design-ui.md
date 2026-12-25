# Omega Rack: window layout

Owner: the `ux-steward` (Sid). The rack window built in stage R3 (the mixer's controls are wired in R4, the macros in R5). Behaviour is in [design.md](design.md); the shared rules (panels shown inside another window, the cable layer across panels, bar buttons) are in [../design-ui-family.md](../design-ui-family.md). All sizes are reference pixels at 100% zoom; every colour and size is a token in `omega-core/UI/Theme.h`.

## The window, top to bottom

| Part | Height | Scrolls? | What it holds |
|---|---|---|---|
| Rack bar | 40 | no, pinned top | the rack's preset bar, zoom, the build's version text |
| Slot stack | the rest | yes, vertically | slot 1 to slot 8, each a header rail and its panel |
| Rack panel | 200 | no, pinned above the status bar | OUT 1 to 8, the mixer, (later) the macros |
| Status bar | 26 | no, pinned bottom | one status bar for the whole window |

- **One column, slot 1 at the top.** Every instrument panel is 1500 wide, so panels stack vertically at their full width, the way Moog's own three-tier rack stacks these instruments. No grid: two panels side by side would be 3000 wide and unreadable at any useful zoom.
- **The rack panel is pinned at the bottom**, signal flowing down from the instruments into the mixer, and is always reachable whatever is scrolled. The rack bar and status bar are pinned too. Only the slot stack scrolls.
- **Nothing scrolls sideways.** The content is 1500 reference pixels wide, scaled by the zoom; when it is narrower than the window it is centred on `colour::window`.

## Zoom and scrolling

- **Zoom** scales the whole window's content (bars, panels, rack panel, status bar) as one, as an instrument's own window does. Range 50% up to the width fit (the zoom at which 1500 fills the window's width, at most 200%); never wider than the window.
- **Fit** (the default, and what a new rack opens in): the largest zoom at which the content fills the width and one whole loaded slot (header 32 + panel 640) fits in the slot stack's height with the pinned parts (40 + 200 + 26 + 16 bottom rail). Fit follows the window as it is resized; any manual zoom leaves Fit until FIT is clicked again.
- **Steps:** 50, 60, 70, 80, 90, 100, 110, 125, 150, 175, 200%, clamped to the width fit.
- **Controls in the rack bar** (see "Rack bar" below): `-`, a readout (`80%`, or `FIT 80%` while fitting), `+`, `FIT`. Bar buttons (see the family doc), 26 high, `-` and `+` 26 wide, readout 70, `FIT` 40, 6 apart. Clicking the readout opens a menu of `Fit` and every step up to the width fit, the current one ticked; the wheel over it steps the zoom. No bar button is ever a dead label.
- **Keys:** Ctrl and `=` zooms in, Ctrl and `-` out, Ctrl and `0` fits (Cmd on a Mac). Ctrl and the wheel zooms around the pointer, anywhere in the window: over a knob, button or switch too (a control passes a Ctrl wheel on to the window, as it passes a latched scroll; no Omega control has a Ctrl-wheel gesture of its own).
- **Wheel:** over a control the wheel works the control, as in the instruments' own windows; anywhere else (panel background, rails, gaps) it scrolls the stack, Shift and wheel the same. A wheel gesture that starts as a scroll keeps scrolling until the wheel has been still for 300 ms, so a knob passing under the pointer mid-scroll is never turned. (Unproven in JUCE: tried at the start of R3.)
- **Saved with the rack** (editor state, not parameters): the zoom (or Fit), each slot's fold, the scroll position, the window size.
- **Window size:** free (no fixed aspect). Minimum 750 x 600, default 1200 x 900, maximum 3000 x 2400.

## Rack bar

40 high, the full 1500, drawn as a rail (the slot rail's drawing: `colour::railTop` to `colour::railBottom`, the `colour::railEdge` line, a screw 30 in from each end). Everything 26 high at y 7:

| x | Part |
|---|---|
| 600 | the rack's preset bar, 340 wide: the same x and width as every instrument's own preset bar, so the preset bars line up in one column down the window |
| 1010 | `-` (26), then the readout at 1042 (70), `+` at 1118 (26), `FIT` at 1150 (40) |
| 1200 to 1478 | the version text, 10.5 plain, `colour::textDim`, right-aligned to the panel's inner edge (1500 less the cheek), centred on the bar's height |

The left of the bar stays empty (the host's window title names the plugin).

**Status bar:** `-` `ZOOM:  80%  |  click to zoom out (Ctrl and -, or Ctrl and the wheel)`; `+` `ZOOM:  80%  |  click to zoom in (Ctrl and =, or Ctrl and the wheel)`; readout `ZOOM:  fit, 80%  |  click to choose a size, scroll to step`; `FIT` `ZOOM:  fit, 80%  |  click for the largest size that shows one whole panel; it follows the window (Ctrl and 0)`. The value is always the current zoom (`fit, 80%` while fitting); "Ctrl" reads "Cmd" on a Mac.

## Slot header rail

Every slot starts with a header rail, 32 high and 1500 wide (cheeks included), drawn as a rack rail between two plates: a vertical gradient `colour::railTop` to `colour::railBottom`, a 1 px `colour::railEdge` line along the top, and a rack screw (the panels' screw drawing) 30 in from each end. Contents, left to right, all centred on the rail's height:

| x | Part | Control |
|---|---|---|
| 52 | fold arrow (loaded slots only): pointing down when shown, right when folded | bar button 22 x 22, drawn as a triangle in `colour::textDim` |
| 76 | slot number `3`, 15 bold, `colour::text` | printed |
| 96 | instrument name `DFAM` (the product's panel title), 13 bold, `colour::text`; `ADD DEVICE` on the add plate's rail | printed |
| 260 | `MIDI 3` (or `MIDI ALL`) (loaded slots only) | bar button 90 wide: click for a menu of All and 1 to 16 (in two columns), wheel steps through them |
| 360 | `CHANGE` (loaded slots only) | bar button 80 wide: a menu of the four instruments, the current one ticked and disabled |
| 450 | `REMOVE` (loaded slots only) | bar button 80 wide |

x is a part's left edge; bar buttons are 22 high. **The rail from x 600 to the right-hand screw is kept clear:** every instrument's patch bay is on the right of its panel (x about 1150 to 1460), and a folded slot's plugs are drawn on the rail at their jacks' x, so nothing else may sit there. (R3 first put the buttons at 1110 to 1380, under the folded plugs; moved 2026-12-23.) Mute and solo are not repeated on the rail: the pinned mixer always shows them, and one parameter has one control on screen.

**Status bar** (every part reports): fold `SLOT 3:  shown  |  click to fold the DFAM panel away; its cables to other slots stay` (folded: `click to show the DFAM panel`); MIDI `SLOT 3 MIDI:  channel 3  |  click to choose the channel this slot plays, scroll to step` (`all channels`); CHANGE `SLOT 3:  DFAM  |  click to put another instrument here (asks first)`; REMOVE `SLOT 3:  DFAM  |  click to empty the slot (asks first)`.

## Slots

- **Loaded:** the header rail, then the instrument's panel at 1500 x 640: exactly its own panel, with its own preset bar, without its status strip or version text (see "Panels inside the rack" in the family doc).
- **Folded:** the header rail only. Folding hides the panel, nothing else: the instrument keeps playing and its cables stay. While a cable is dragged, resting on a folded slot's rail for 600 ms unfolds it.
- **Only what is loaded, and one way to add.** The stack shows the loaded slots in slot order, then one ADD DEVICE plate for the lowest empty slot (none when all eight are full); other empty slots are not shown. Owner's request 2026-12-23: never more than one empty row. Walnut runs unbroken down both sides of the whole column, rails and the ADD DEVICE plate included.
- **The ADD DEVICE plate:** the header rail, then a blank plate 1500 x 64: the black panel, walnut cheeks and screws, with one LED button per instrument (`LedButton`, black look, `colour::accent` light, diameter 20, width 120, label above) centred in a row 160 apart: `DFAM`, `MOTHER-32`, `SUBHARMONICON`, `LABYRINTH`, `SDS-3`. One click loads that instrument at its Init state; the slot is then shown unfolded and the status bar says `Slot 3: DFAM loaded` (as a remove says `Slot 3 emptied`). Status on hover: `ADD DEVICE:  click to load a DFAM into slot 3`. The plate, under 100 high, takes two screws on its centre line, 44 in from the ends (the shared backdrop's rule, family doc). No printed caption: the names and the status bar say what the buttons do.
- **Bottom rail:** a 16-high rail after slot 8, so the last panel never touches the rack panel.

## Changing and removing

- REMOVE and CHANGE always ask first (`juce::AlertWindow::showAsync`, as the preset bar's delete does), because the instrument's settings are not kept:
  - `Remove the DFAM from slot 3?` / `Its settings and its 2 cables to other slots will be lost. Save a preset first to keep them.` Buttons `Remove`, `Cancel`.
  - `Replace the DFAM in slot 3 with a Mother-32?` / the same second line. Buttons `Replace`, `Cancel`.
  - With no cables to other slots, the second line drops the cable clause.
- Loading into an empty slot does not ask (nothing is lost).
- After a remove, the slot shows its empty plate; the status bar says `Slot 3 emptied`.

## The rack panel

The rack's own panel, 1500 x 200, drawn by the shared panel backdrop exactly as an instrument's (black panel, walnut cheeks 22 wide, four screws 14 from the top and bottom edges), so it reads as one more Omega instrument. Column centres x and centres y below are its reference pixels.

**Eight channel strips**, centres x = 100 + 120 (n - 1) for n = 1 to 8 (100 to 940):

Each strip has two columns, x - 28 and x + 28: OUT jack, LEVEL, MUTE on the left; OWN OUT, PAN, SOLO on the right (owner's request 2026-12-23).

| y | Part | Control |
|---|---|---|
| 30 | `OUT n` at x - 28 | the shared jack's own label (10 bold, as on every panel) |
| 56 | the OUT n jack at x - 28 (an input on the rack's patch bay) | the shared jack |
| 56 | `OWN OUT` at x + 28, over PAN (plugin only; not in the Standalone, which has only the main out) | `LedButton`, black look, diameter 16, width 50; lit `colour::ownOutLit` |
| 84 | `LEVEL` at x - 28, `PAN` at x + 28, 11 bold | printed |
| 112 | level knob at x - 28, pan knob at x + 28, each 40 drawn (ring included) | `PanelKnob` |
| 160 | `MUTE` at x - 28, `SOLO` at x + 28 | `LedButton`, black look, diameter 16, width 50; lit `colour::muteLit` / `colour::soloLit` |
| 186 | the slot's instrument name (`DFAM`, `-` when empty), 9.5, `colour::textDim` | printed, follows the slot |

**Master**, centre x 1060: `MASTER` at y 30, the master level knob 56 drawn at y 100 with `LEVEL` printed at y 64. Printed 1.2 px dividing lines at x 1000 and x 1120, from y 24 to y 176.

**Macro area**, x 1140 to 1456: reserved for the sixteen macro knobs (R5: two rows of eight, 40 apart, 30 drawn, at y 70 and y 140). Until then it holds the panel title, printed by the shared title drawing (the one the instruments use, never a copy of it): `OMEGA RACK`, the rule, then `EIGHT-SLOT` over `INSTRUMENT RACK`, the title's top-left at (1160, 56); the `omega` mark on a row of its own under it, centred on x 1298 with its top at y 104 (the instruments put the mark on the title's row; the macro area is too narrow for that). The title moves out when the macros arrive.

**Status bar:** the knobs report the parameter's name and value exactly as every instrument knob does (`Channel 3 Level:  -6.0 dB`, `Channel 3 Pan:  L30`, `Master Level:  0.0 dB`). MUTE and SOLO report name, value and what a click does, on hover and again straight after every click, so the new value shows at once: `Channel 3 Mute:  On  |  click to switch`, `Channel 3 Solo:  Off  |  click to switch`. OWN OUT adds what the setting does: `Channel 3 Own Out:  Off, plays in the main out  |  click to switch`; `On, plays on output 3 only, not in the main out`; and when the host has output 3 off, `On, but output 3 is off in the host, so channel 3 plays in the main out`. The OUT jacks report as patch-bay jacks, with the rack's own wording for an unpatched OUT (family doc, "Across panels").

## Order of building

R3 builds the rack bar, the slot stack, the header rails, the empty plates, zoom, folding, the one status bar, the cable layer across panels and the rack panel with its knobs and buttons wired (it came forward from R4). R5 adds the macros.

## Owner's taste: defaults taken (2026-12-23)

Andy was away; these were decided so work could go on, and are Andy's to overturn: one column (not a grid); the rack panel pinned at the bottom (not the top, not scrolling); dark metal rails between panels (not wood); MUTE red and SOLO amber; slots can be folded; every change or remove asks first; `OMEGA RACK  |  EIGHT-SLOT INSTRUMENT RACK` and the `omega` mark in the macro space until the macros arrive; the rack's preset bar lined up with the instruments' preset bars (x 600), not centred; the rail's buttons grouped on the left after the name; the rack bar drawn as a rail; no caption on the empty plate.

## Not in R3

Moving an instrument to another slot, per-slot level meters and MIDI activity lights. Each would be judged against this layout when asked for.
