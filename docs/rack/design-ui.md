# Omega Rack: window layout

Owner: the `ux-steward` (Sid). The rack window built in stage R3 (the mixer's controls are wired in R4, the macros in R5). Behaviour is in [design.md](design.md); the shared rules (panels shown inside another window, the cable layer across panels, bar buttons) are in [../design-ui-family.md](../design-ui-family.md). All sizes are reference pixels at 100% zoom; every colour and size is a token in `omega-core/UI/Theme.h`.

## The window, top to bottom

| Part | Height | Scrolls? | What it holds |
|---|---|---|---|
| Rack bar | 40 | no, pinned top | MIXER, play / stop and tempo, the rack's preset selector, zoom, the build's version text |
| Slot stack | the rest | yes, vertically | the loaded sequencers (slots A to H), then the loaded sound sources (slots 1 to 8), each a header rail and its panel, then the ADD DEVICE plate |
| Rack panel | 200 | no, pinned above the status bar | OUT 1 to 8, the mixer, (later) the macros |
| Status bar | 26 | no, pinned bottom | one status bar for the whole window |

- **One column: sequencers, then sound sources.** Every instrument panel is 1500 wide, so panels stack vertically at their full width, the way Moog's own three-tier rack stacks these instruments. No grid: two panels side by side would be 3000 wide and unreadable at any useful zoom.
- **The rack panel is pinned at the bottom**, signal flowing down from the sequencers to the sound sources and into the mixer, and is always reachable whatever is scrolled. The rack bar and status bar are pinned too. Only the slot stack scrolls.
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

The family's top bar ([../design-ui-family.md](../design-ui-family.md), "Top bar"), painted by the same `TopBar::paintBar`, with the zoom buttons added between the preset selector and the version text. Everything 26 high at y 7:

| x | Part |
|---|---|
| 52 | `MIXER` (90; see "The mixer page") |
| 158 | play / stop (64; see "Play, stop and tempo") |
| 228 | tempo (110) |
| 344 | `TAP` (48), ending at 392 |
| 600 | the rack's preset selector, 340 wide: the same x and width as the one on every slot's rail, so they line up in one column down the window |
| 1010 | `-` (26), then the readout at 1042 (70), `+` at 1118 (26), `FIT` at 1150 (40) |
| 1200 to 1448 | the version text, as on every top bar |

x 392 to 600 stays empty (the host's window title names the plugin). The transport is 16 clear of `MIXER`, and its own parts are 6 apart.

**Status bar:** `-` `ZOOM:  80%  |  click to zoom out (Ctrl and -, or Ctrl and the wheel)`; `+` `ZOOM:  80%  |  click to zoom in (Ctrl and =, or Ctrl and the wheel)`; readout `ZOOM:  fit, 80%  |  click to choose a size, scroll to step`; `FIT` `ZOOM:  fit, 80%  |  click for the largest size that shows one whole panel; it follows the window (Ctrl and 0)`. The value is always the current zoom (`fit, 80%` while fitting); "Ctrl" reads "Cmd" on a Mac.

### Play, stop and tempo

One clock for every device in the rack (owner, 2026-12-28: "we need a common tempo set on the Rack header. With a master Play/Stop control there too"). Always on the bar, over the slots and the mixer page alike.

- **Play / stop:** a bar button whose face is drawn, no words: a triangle pointing right (click to play) or a square (click to stop), `size::transportIcon` 10 high and centred.
  - **Standalone:** always opens stopped. Play starts every device from the start of the song. Stopped: triangle in `colour::text`. Playing: square in `colour::accent`, the lit bar button's colour.
  - **In a DAW** it lets the devices play with the DAW, or stops them. It always opens letting them play and is not saved, so a project never opens stopped. Devices on, DAW playing: square in `colour::accent`; on, DAW stopped: square in `colour::text`; silenced: triangle in `colour::text`.
- **Tempo:** the shared `NumberBox` (family doc, "Number box"), 30.0 to 300.0, one decimal, `120.0 BPM`, 120.0 in a new rack, saved with the rack. In a DAW it shows the DAW's tempo and is locked; `--- BPM` if the DAW gives none.
- **`TAP`:** a bar button that acts on the press, not the release. Three taps or more in time, the last eight averaged, a gap of over 3 seconds starts again: the same as every device's own TAP. In a DAW it is drawn at `strength::emptyStrip` and does nothing, but still reports.
- **Space** plays and stops in the Standalone, when the window has the keyboard and nothing is being typed. In a DAW the window leaves Space alone, so it stays the DAW's own play key. Holding it down does not repeat.
- **A device on its own internal clock** keeps its own tempo but starts and stops with the rack.

| Control | Status bar |
|---|---|
| Play / stop, Standalone | `PLAY:  stopped  \|  click to start every device together from the beginning (Space)`; `PLAY:  playing  \|  click to stop every device (Space)` |
| Play / stop, in a DAW | `PLAY:  with the DAW  \|  click to stop every device`; DAW stopped: `PLAY:  waiting for the DAW to play  \|  click to keep every device stopped`; silenced: `PLAY:  stopped  \|  click to bring every device back in time with the DAW` |
| Tempo, Standalone | `TEMPO:  120.0 BPM  \|  drag up or down, or scroll, to change it (Shift: fine); double-click to type it` |
| Tempo, in a DAW | `TEMPO:  120.0 BPM  \|  set by the DAW; change it there`; none given: `TEMPO:  the DAW gives none` |
| `TAP` | `TAP:  120.0 BPM  \|  click three times or more in time to set the tempo`; in a DAW: `TAP:  120.0 BPM  \|  the tempo is set by the DAW` |

## Slot header rail

Every slot starts with a header rail, 32 high and 1500 wide (cheeks included), drawn as a rack rail between two plates: a vertical gradient `colour::railTop` to `colour::railBottom`, a 1 px `colour::railEdge` line along the top, and a rack screw (the panels' screw drawing) 30 in from each end. Contents, left to right, all centred on the rail's height:

| x | Part | Control |
|---|---|---|
| 52 | fold arrow (loaded slots only): pointing down when shown, right when folded | bar button 22 x 22, drawn as a triangle in `colour::textDim` |
| 76 | slot name, 15 bold, `colour::text`: a number for a sound source (`3`, its mixer channel), a letter for a sequencer (`A`); nothing on the add plate's rail | printed, 20 wide |
| 96 | instrument name `DFAM` (the product's panel title), 13 bold, `colour::text`; `ADD DEVICE` on the add plate's rail | printed |
| 260 | `MIDI 3` (or `MIDI ALL`) (loaded slots only) | bar button 90 wide: click for a menu of All and 1 to 16 (in two columns), wheel steps through them |
| 360 | `CHANGE` (loaded slots only) | bar button 80 wide: opens the device list for its own kind only (see "Slots"), the current one ticked and disabled |
| 450 | `REMOVE` (loaded slots only) | bar button 80 wide |
| 600 | the instrument's own preset selector, 340 wide (loaded slots only; hidden while folded) | the shared `PresetBar`, 26 high |

x is a part's left edge; bar buttons are 22 high. **On a folded slot the rail from x 600 to the right-hand screw is kept clear:** its plugs are drawn on the rail in the panel's order, its whole width squeezed into x 610 to 1450 (some devices have sockets further left, where the buttons are), so the preset selector is hidden until the panel is shown again. Nothing else is ever put on that part of the rail. (R3 first put the buttons at 1110 to 1380, under the folded plugs; moved 2026-12-23.) Mute and solo are not repeated on the rail: the pinned mixer (or the mixer page) always shows them, and one parameter has one control on screen.

**Status bar** (every part reports): fold `SLOT 3:  shown  |  click to fold the DFAM panel away; its cables to other slots stay` (folded: `click to show the DFAM panel`); MIDI `SLOT 3 MIDI:  channel 3  |  click to choose the channel this slot plays, scroll to step` (`all channels`); CHANGE `SLOT 3:  DFAM  |  click to put another instrument here (asks first)`; REMOVE `SLOT 3:  DFAM  |  click to take it out of the rack (asks first)`. A sequencer's texts are the same with its letter: `SLOT A:  BQ-10  |  click to take it out of the rack (asks first)`.

## Slots

- **Two kinds of slot** (owner, 2026-12-29: eight sound sources, more in a later version; "The sequencers arent sound sources so dont count as one of the 8"). Eight **sound slots**, `1` to `8`: slot 3 is mixer channel 3 and OUT 3. Eight **sequencer slots**, `A` to `H`, with no channel and no OUT jack. Each takes only its own kind. A number always means a mixer channel, a letter never does. The letter is used wherever the number is: rail, status bar, dialogs, menus, cable texts (`A BQ-10 CH A`). Not `S1`: it reads as slot 1 or sound 1. Every 8 in a text comes from the slot count, never typed.
- **Loaded:** the header rail, then the instrument's panel at 1500 x 640: exactly its own panel, without its top bar or status strip; its preset selector is on the rail (see "Panels inside another window" in the family doc).
- **Folded:** the header rail only. Folding hides the panel, nothing else: the instrument keeps playing and its cables stay. While a cable is dragged, resting on a folded slot's rail for 600 ms unfolds it.
- **Only what is loaded, and one way to add.** The stack shows the loaded sequencers in letter order, then the loaded sound sources in number order, then one ADD DEVICE plate; empty slots are not shown. No heading or gap between the two groups. Never more than one empty row (owner, 2026-12-23). The plate goes only when both kinds are full. Walnut runs unbroken down both sides of the whole column, rails and the ADD DEVICE plate included.
- **The ADD DEVICE plate** stands for no one slot. Its rail has `ADD DEVICE` at x 96 and nothing at x 76. Under it is a blank plate 1500 x 64: the black panel, walnut cheeks and screws, with one bar button, `CHOOSE A DEVICE` in `colour::accent` with a `v` at its right end, in the preset selector's place and size (x 600, 340 x 26). It opens the device list. Status on hover: `ADD DEVICE:  3 of 8 sound sources, 1 of 8 sequencers  |  click to add another from the list`. The plate, under 100 high, takes two screws on its centre line, 44 in from the ends (the shared backdrop's rule, family doc). No printed caption: the button says what it does.
- **After choosing:** the device loads at its Init state in the lowest free slot of its kind, unfolded, and the stack jumps so its rail is at the top of the view (or as near as the stack's end allows), because a sequencer lands above what was on screen. The status bar says `Slot 3: DFAM loaded` or `Slot A: BQ-10 loaded`.
- **The device list:** CHOOSE A DEVICE opens three columns headed `Drum machines`, `Synths` and `Sequencers`. A new device joins the column its registry entry names (`InstrumentType::Kind`), so the list has room for any number and the plate never changes. When a kind is full its items are disabled and its heading says so: `Sequencers (all 8 slots full)`; for sound sources both `Drum machines (all 8 slots full)` and `Synths (all 8 slots full)`. CHANGE shows only the columns of the slot's own kind (two for a sound slot, one for a sequencer slot), never disabled for being full, as a swap takes no new slot.
- **Bottom rail:** a 16-high rail after the last row, so the last panel never touches the rack panel.

## Changing and removing

- REMOVE and CHANGE always ask first (`juce::AlertWindow::showAsync`, as the preset bar's delete does), because the instrument's settings are not kept:
  - `Remove the DFAM from slot 3?` / `Its settings and its 2 cables to other slots will be lost. Save a preset first to keep them.` Buttons `Remove`, `Cancel`.
  - `Replace the DFAM in slot 3 with a Mother-32?` / the same second line. Buttons `Replace`, `Cancel`.
  - With no cables to other slots, the second line drops the cable clause.
  - A sequencer is the same with its letter: `Remove the BQ-10 from slot A?`
- Loading into an empty slot does not ask (nothing is lost).
- After a remove, the slot's row goes and the rows below move up; the other slots keep their numbers and letters. The status bar says `Slot 3 emptied`.

## The rack panel

Shown with the slots; the mixer page takes its place while that is open.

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

**Macro area**, x 1140 to 1456: reserved for the sixteen macro knobs (R5: two rows of eight, 40 apart, 30 drawn, at y 70 and y 140). Until then it holds the panel title, printed by the shared title drawing (the one the instruments use, never a copy of it): `OMEGA RACK`, the rule, then `EIGHT-CHANNEL` over `INSTRUMENT RACK`, the title's top-left at (1160, 56); the `omega` mark on a row of its own under it, centred on x 1298 with its top at y 104 (the instruments put the mark on the title's row; the macro area is too narrow for that). The title moves out when the macros arrive.

**Status bar:** the knobs report the parameter's name and value exactly as every instrument knob does (`Channel 3 Level:  -6.0 dB`, `Channel 3 Pan:  L30`, `Master Level:  0.0 dB`). MUTE and SOLO report name, value and what a click does, on hover and again straight after every click, so the new value shows at once: `Channel 3 Mute:  On  |  click to switch`, `Channel 3 Solo:  Off  |  click to switch`. OWN OUT adds what the setting does: `Channel 3 Own Out:  Off, plays in the main out  |  click to switch`; `On, plays on output 3 only, not in the main out`; and when the host has output 3 off, `On, but output 3 is off in the host, so channel 3 plays in the main out`. The OUT jacks report as patch-bay jacks, with the rack's own wording for an unpatched OUT (family doc, "Across panels").

## The mixer page

Owner, 2026-12-28: "Rack needs a mixer page". Built in two stages: **M1** everything below except the inserts; **M2** the inserts. Every x and y is a centre in the page's own reference pixels (page x 0 is the window content's left edge, page y 0 is just under the rack bar) unless a row says otherwise.

### Opening, closing and what it covers

- **`MIXER` button** on the rack bar, bar button at left edge x 52, y 7, 90 x 26, in the empty left end. While the page is open its text is `colour::accent` (new `BarButton::setLit`). It opens and closes the page. **Keys:** Ctrl and `M` the same (Cmd on a Mac); Esc closes. Neither does anything while a cable is being dragged.
- **It takes the place of the slot stack and the rack panel together** (everything between the rack bar and the status bar). The rack panel's OUT jacks, small mixer and all the cables are hidden with it, so a parameter still has one control on screen. The small rack panel stays exactly as it is in the slots view, for a quick level change while patching; both work the same parameters.
- Presets, zoom, FIT and the version text work as before. The instruments play on, and the slots view comes back exactly as it was: scroll and folds are not touched.
- **Always whole at FIT.** The page is 1500 x 888 at least, which is what FIT leaves between the two bars (954 - 40 - 26). At the default 1200 x 900 window (80%) and at the 750 x 600 minimum it is all on screen. At a larger manual zoom it scrolls vertically with the same `ScrollArea` as the slots (wheel on the panel, never on a control; Ctrl and wheel zooms).
- **Kept with the rack** (window settings, not parameters): which page is shown (`page`), the page's own scroll (`mixerScroll`).

### How it looks

One more Omega panel, not a software mixer: the shared backdrop (satin black, walnut, four screws) at the page's height, white Bahnschrift lettering, the family's small gloss knobs, small black LED buttons, **brushed metal fader caps** (`Body::chrome`, the BMX's) running in slots cut in the panel, and **meters that are rows of small lights behind a smoked window let into the panel**. No coloured strips, no boxes round sections, no pictures of text fields. New shared parts and their pictures: family doc, "Fader slot" and "Level meter".

### Three numbers the layout is worked out from

| Name | Value |
|---|---|
| **E**, extra height | page height available (content height - 66) less 888, held from 0 to 240. All of it goes into the faders and meters. 171 at the default window. Beyond 240 the rest of the window under the page is `colour::window` |
| **I**, insert band | 120 (0 until M2 was built). The faders give up the 120 |
| **O**, own-out row | 38 in the plugin, 0 in the Standalone (which has no OWN OUT) |

Page height = 888 + E. Fader and meter travel: top `T = 196 + I`, bottom `B = 634 - O + E` (M1 plugin: 400 + E long; M2: 280 + E). Bounds as `PanelEditor::chromeFader`: 44 wide, travel plus the cap's room at each end.

### Strip centres

| Strip | Centre x |
|---|---|
| Channels 1 to 8 | 88, 192, 296, 400, 504, 608, 712, 816 (88 + 104 (n - 1)) |
| MOD return, DELAY return, REVERB return | 936, 1040, 1144 |
| Master: fader column; large meter column | 1264; 1390 |

A strip is 104 wide. Printed lines, `size::dividerWidth`: thin ones between neighbours in `colour::knobRim` at x 140, 244, 348, 452, 556, 660, 764, 988, 1092, from y 56 to 692 + E; section lines in `colour::text` at x 876 and 1204, from y 30 to 692 + E.

### Inside a strip (x is from the strip's centre)

| x | y | Channel 1 to 8 | MOD return | DELAY return | REVERB return | Control and size |
|---|---|---|---|---|---|---|
| -46 (left edge) | 40 | slot number | - | - | - | printed, `size::railNumberFont` bold |
| -32 (left edge), 78 wide | 40 | device name, squeezed to no less than 0.8 before it is cut with an ellipsis | - | - | - | printed, `size::mixerLabelFont` bold, `colour::text` |
| 0 | 40 | - | `MOD RETURN` | `DELAY RETURN` | `REVERB RETURN` | printed, `size::mixerLabelFont` bold |
| -26 | label 62 + I, knob 90 + I | `MOD` send | - | - | - | `PanelKnob` 40 |
| +26 | label 62 + I, knob 90 + I | `DELAY` send | `DELAY` send | - | - | `PanelKnob` 40 |
| -26 | label 120 + I, knob 148 + I | `REVERB` send | `REVERB` send | `REVERB` send | - | `PanelKnob` 40 |
| +26 | label 120 + I, knob 148 + I | `PAN` | `PAN` | `PAN` | `PAN` | `PanelKnob` 40, middle mark |
| -4 | T to B | level | level | level | level | fader, chrome cap |
| -34 to -27 | on the scale | ticks | ticks | ticks | ticks | printed, `size::scaleFine`; 0 is `size::scaleMark` |
| -36 (right edge) | on the scale | `+6 0 5 10 20 30 40` and an infinity sign | same | same | same | printed, `size::mixerCaptionFont`, `colour::textDim`; `0` in `colour::text` |
| +22 to +42 | T to B | stereo meter | stereo meter | stereo meter | stereo meter | `LevelMeter`, window 20 wide |
| -26 | 680 - O + E | `MUTE` | - | - | - | `LedButton` black, 16, width 50, `colour::muteLit` |
| +26 | 680 - O + E | `SOLO` | - | - | - | the same, `colour::soloLit` |
| 0 | 680 - O + E | - | `MUTE` | `MUTE` | `MUTE` | the same, `colour::muteLit` |
| 0 | 680 + E | `OWN OUT` (plugin only) | - | - | - | the same, `colour::ownOutLit` |

- The same thing is always in the same cell, so the send a return does not have is simply an empty place in the panel, never a dead knob.
- **The scale serves fader and meter alike.** A mark's height is the level parameter's own law (`convertTo0to1`), T at 1 and B at 0, and the meter uses the same law, so 0 on the fader is 0 on the meter.
- **Returns have no solo.** A channel's SOLO leaves the returns playing, so a soloed channel is heard with its effects.
- **Labels are printed by the panel** as on the rack panel; `y` of a label is its middle.
- **An empty strip** (slot empty and nothing patched into its OUT jack) stays in place, everything on it (controls, scale, meter) at `strength::emptyStrip`, its name `-`. The controls still work, so a mix can be set up before a device is loaded. Slot empty but its OUT jack patched: full strength, named `PATCHED`.

### Master

| x | y | Part |
|---|---|---|
| 1327 | 40 | `MASTER`, printed, `size::titleFont` bold |
| 1327 | mark's top at 68 + I | the `omega` mark, the shared mark drawing |
| 1327 | 142 + I | `EIGHT-CHANNEL MIXER`, `size::panelSubtitleFont` bold |
| 1260 | T to B | master level, fader, chrome cap |
| ticks 1230 to 1237, numbers' right edge 1228 | on the scale | the fader's scale, as on a strip |
| 1368 to 1412 | T to B | the main out's stereo meter, `LevelMeter` wide, window 44 |
| ticks 1355 to 1362, numbers' right edge 1353 | on the scale | the meter's scale, the same marks |
| 1372 | 680 - O + E | `CEILING`, on or off: `LedButton` black, 16, width 50, `colour::accent` (off by default) |
| 1412 | 680 - O + E | the ceiling's lamp, `IndicatorLight` 10, `colour::meterHigh`, no lettering: lit while the ceiling is holding a peak down, and for `timing::ceilingLampMs` after; never lit with CEILING off |

No mute on the master (the fader's bottom is silence).

### Effects

A printed line across the panel at y 704 + E, x 36 to 1464, `colour::text`; short lines at x 376 and x 916 from y 716 + E to y 862 + E. Every y below adds E.

| y (+ E) | Row |
|---|---|
| 722 | headings `MOD` at x 206, `DELAY` at x 646, `REVERB` at x 1190, `size::titleFont` bold |
| 764 | choices: `LedButton` black, 16, lit `colour::accent`, label above |
| 796 | knob labels, `size::mixerLabelFont` |
| 830 | knobs: `PanelKnob` 48 |

| Effect | Choices: name at x (width 50 unless given) | Knobs: name at x |
|---|---|---|
| MOD | `CHORUS` 116, `FLANGER` 176, `PHASER` 236, `ECHO` 296 | four places at 98, 170, 242, 314, taken in this order. Chorus: `RATE DEPTH VOICES SPREAD`. Flanger: `RATE DEPTH FEEDBACK`. Phaser: `RATE DEPTH STAGES FEEDBACK`. Echo: `TIME FEEDBACK SPREAD`. A place not used is bare panel |
| DELAY | time: `FREE` 410, `1/32` 454, `1/16` 498, `1/8` 542, `1/4` 586, `1/2` 630, `1/1` 674 (width 42 each); feel: `DOTTED` 730, `TRIPLET` 784; `PING-PONG` 856 (width 64) | `TIME` 478, `FEEDBACK` 562, `SPREAD` 646, `TONE` 730, `DIRT` 814 |
| REVERB | `ROOM` 1100, `HALL` 1160, `PLATE` 1220, `SPRING` 1280 | `SIZE` 974, `DECAY` 1046, `PRE-DELAY` 1118, `DIFFUSION` 1190, `DAMP` 1262, `MOD` 1334, `DIRT` 1406 |

- **One of a set is always lit** (type, delay time). Clicking the lit one does nothing. The wheel over any of a set steps through the set, stopping at the ends.
- **Picking a MOD type** also sets the knobs to that type's starting settings (the type's parameters are shared between types: [../design-plugin-family.md](../design-plugin-family.md)).
- **DELAY time** is two parameters, sync and division, on one row. It works the same in the Standalone, at the rack's own tempo, stopped or playing. `FREE` is sync off: the `TIME` knob sets milliseconds. A division turns sync on; `TIME` is then drawn at `strength::emptyStrip` but still turns, since it is used in a host that gives no tempo. `DOTTED` and `TRIPLET` are on or off, put each other out, and pick the dotted or triplet entry of the division; with `FREE`, `1/32` and `1/1`, which have neither, they are drawn at `strength::emptyStrip` and do nothing. Going to a division that has the feel keeps it; otherwise it goes straight.
- **No on/off for an effect:** its return's MUTE is that.

### Inserts (M2, built 2026-12-28)

The band from y 56 to 172, opened by I = 120. One block, 104 wide, centred on each channel strip, and two on the master at x 1264 and 1390 (`INSERT 1`, `INSERT 2` by their status text). The returns have none; their band is bare.

| x from the block's centre | y | Part |
|---|---|---|
| 0 | 70 | the effect's name, `INSERT` when none: `BarButton` 92 x 22, opens the list of effects in columns by kind (Level, Colour, Movement, Pitch), `None` first (fourteen is too many for buttons) |
| -32, 0, +32 | label 92, knob 112 | knobs 1, 2, 3: `PanelKnob` 26, labels `size::mixerCaptionFont`, six letters at most |
| -32 | label 134, knob 154 | knob 4 (the place beside it, x 0, stays free for a fifth) |
| +32 | 154 | `ON`: `LedButton` black, 16, width 30, `colour::accent` |

With `None` the knobs and ON are not there. Status bar: `Channel 1 Insert:  Compressor  |  click for the list of effects`; a knob gives its effect's own name and value, `Channel 1 Compressor Threshold:  -18.0 dB`. Double-click: that effect's starting value. A label of six letters touches the next one only if both are six long: `THR`, `ATT`, `REL`.

### Working the controls

- **Fader:** drag the cap (a click elsewhere in the slot does nothing); wheel moves it as it does every Omega fader; double-click: 0 dB. **Knobs:** drag, wheel, double-click for the default (sends off, pan centre).
- **Meter:** click clears its peak hold. The wheel passes on to the page.
- **Wheel over a MUTE, SOLO, OWN OUT or a printed part** scrolls the page. A scroll under way is never caught by a control (`wheelScroll`, as in the slots view).

### Status bar

| Control | Text |
|---|---|
| `MIXER` | `MIXER:  closed  \|  click for the mixer and effects (Ctrl and M)`; open: `MIXER:  open  \|  click to go back to the devices (Ctrl and M, or Esc)` |
| Faders and knobs | the parameter's name and value, as every knob: `Channel 3 Level:  -6.0 dB`, `Channel 3 Pan:  L30`, `Channel 3 Send Reverb:  -12.0 dB`, `Mod Return Level:  0.0 dB`, `Mod Send Delay:  -inf dB`, `Reverb Decay:  2.5 s` |
| MUTE, SOLO, OWN OUT | exactly as on the rack panel; returns `Delay Return Mute:  Off  \|  click to switch` |
| MOD, REVERB type | `Mod Type:  Chorus  \|  click for Phaser`; on the lit one just `Mod Type:  Chorus` |
| Delay time buttons | `Delay Time:  free, 350 ms  \|  click for 1/16 notes`; `Delay Time:  1/8 dotted  \|  click to set it in milliseconds` |
| TIME while synced | `Delay Time:  350 ms  \|  used at FREE; the delay is at 1/8 dotted` |
| DOTTED, TRIPLET, PING-PONG | `Delay Dotted:  Off  \|  click to switch`; where it does nothing: `Delay Dotted:  only for 1/16 to 1/2` |
| Meter | `Channel 3 Meter:  peak -4.2 dB  \|  click to clear the peak` |
| CEILING and its lamp | `Master Ceiling:  Off  \|  click to stop loud peaks going over`; `Master Ceiling:  On  \|  click to switch`; while the lamp is lit `Master Ceiling:  On, holding peaks down  \|  turn the master down if the lamp stays lit` |

### Checks

Overlap check over the page's faces at E 0, 171 and 240, plugin and Standalone, I 0 and 120. Pictures at 1200 x 900 and 750 x 600: page whole, no scroll bar. Compare the picture side by side with a photograph of a real black console before it is shown to the owner.

## Order of building

R3 builds the rack bar, the slot stack, the header rails, the ADD DEVICE plate, zoom, folding, the one status bar, the cable layer across panels and the rack panel with its knobs and buttons wired (it came forward from R4). R5 adds the macros. The mixer page comes in M1 (strips, effects, master) and M2 (inserts).

## Owner's taste: defaults taken (2026-12-23)

Andy was away; these were decided so work could go on, and are Andy's to overturn: one column (not a grid); the rack panel pinned at the bottom (not the top, not scrolling); dark metal rails between panels (not wood); MUTE red and SOLO amber; slots can be folded; every change or remove asks first; `OMEGA RACK  |  EIGHT-CHANNEL INSTRUMENT RACK` and the `omega` mark in the macro space until the macros arrive; the rack's preset selector lined up with the instruments' (x 600), not centred; the rail's buttons grouped on the left after the name; the rack bar drawn as a rail; no caption on the empty plate.

## Not in R3

Moving an instrument to another slot and MIDI activity lights. (Level meters came with the mixer page.) Each would be judged against this layout when asked for.
