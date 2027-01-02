# Omega design system

Owner: the `ux-steward` (Sid). Read before any UI work. Product layouts live in `docs/<product>/design-ui.md` where one exists (first: [rack/design-ui.md](rack/design-ui.md)); the instruments' panel layouts are still in their code and `design.md`.

## Principles

- One design system for the whole family: each plugin is recognisably Omega, and the controls a user learns in one work the same in the others.
- Panels are laid out the way a player of the reference instrument expects to find things (sections and signal flow), and look as close to it as is practical (owner, 2026-12-24); makers' logos stay out while the repository is public.
- All colours, sizes, fonts and strengths are tokens in the shared LookAndFeel in `omega-core/UI`; drawing code uses tokens, never literals.
- Standard controls (knob, switch, step button, jack, patch cable, value readout) are shared components; never a one-off copy.
- Every control reports its name and value to the status bar.
- The editor scales as a whole; layouts are defined at one reference size.

## Photographic parts

Everything that stands on a panel is a picture of a real-looking part, not a drawing: a 3D model of it, rendered with one set of studio lights from the top left (`tools/panel-art`: `render.ps1` runs Blender and puts each picture where it belongs: the shared parts, as lossless WebP, in `omega-core/UI/Art`; a whole panel face, `face-<id>.jpg`, in its product's `Source/UI/Art`, which the editor hands to the panel with `setFace ({ data, size }, whole)`, an `omega::ui::art::Face`). `omega-core/UI/PanelArt` places the pictures; controls and panels only call it. Never draw a part with gradients in a control. The models are ours, matched by eye to photos of the real instruments; no photo goes in the repo.

| Part | How it looks | Notes |
|---|---|---|
| Big knob | gloss black round skirt, eight-sided fluted body, turned aluminium cap with two bright fans | ten pictures 4.5 degrees apart, so the flutes turn while the light on them stays put; two white dots, drawn over it, show the setting. Used when the knob and its scale are 55 or more across |
| Small knob | plain gloss black cylinder, bright edge | a short thick white line shows the setting |
| Jack | nickel hex nut, stepped polished collar, black hole; corner radius `size::jackNutRadius` 15.5 | nuts sit at one of four angles, as tightened by hand |
| Toggle switch | nut, collar with a dark well, short bat lever; `size::switchNutRadius` 13 | a picture per position |
| Buttons | grey rubber key (square, wide, arrows), flat round pad, small domed cap, small black button | coloured ones are two pictures: one multiplied by the colour, one (the shine) added. Lit: brighter (`strength::litGain`), with a hot centre |
| Fader | milky plastic cap lit from below, a black line across it; its slot is cut in the panel's rendered face. Also a slim black pill | `PanelEditor::fader`; a picture each for the ones that run across and up. Click-drag the cap; a click elsewhere does nothing. The slim one is `PanelEditor::slimFader`: it draws its own shadow and has no light, and its slot belongs to the face; `PanelKnob::setUpsideDown` puts its least at the top |
| Light panel's knobs | `Body::facet`: black and round, a ring of teeth, a slope cut from the side it points to, a small index; `Body::bar`: a selector with a wide bar across it to hold | a picture for every few degrees, so the shape turns while the light on them stays put; the collar under a facet knob belongs to the face |
| Light panel's keys, lever, slide switch, round jack | hard flat keys (`keyTall`, `keyBroad`, `keyBlock`), a black lever in a slot (`ThreeWaySwitch::setLever`), a steel one, up and down or across (`SlideSwitch::setLever`), a slide cap, a plain round black jack with a black hole (`PanelEditor::setRoundJacks`) | slots belong to the face |
| Framed keys, ringed knob, endless knob | black keys in a frame that lights up and throws light round itself (`framedPad` with a tab for its number, `framedSquare`, `framedSmall`, `framedMini`), name or sign on the key; `Body::ringed`: small, flat, black, with a bright edge and a white line; `EndlessKnob`: the same with no line, for a wheel with no value of its own | not lit: `colour::frameGrey` at `strength::frameGain`. Small level windows instead of domes: `IndicatorLight::setOblong` |
| Broad framed key | `LedButton::Look::framedOblong` (`art::Key::framedOblong`): a black key, 90 x 50 in the model and scaled by its height, in a thicker frame that lights up. It stands in a dark, rounded well with a pale lower lip, which the key draws itself; lit, its light falls into the well, most of it below the key (`strength::wellGlow`), and none out over the panel | for a wide key whose frame is its light (SQ-1, 46 high). The face has no well for it. The other framed keys have no well and throw their light over the panel, round the frame's own corners. A key with a pale face is the same key with the face drawn by `drawSign`; `setRestColour` is then the frame unlit. `setBare` leaves no room above it |
| Dome button | `LedButton::Look::dome` (`art::domeButton`): a big black dome with a pebbled skin, in a sunken ring; no light and nothing on it | for a rubber power button (SQ-1). Its name or sign is printed on the panel. It gives a little when pressed |
| Clear lit cap | `PanelKnob::setCap (cap, line, true)`, `EndlessKnob::setCap` the same: the whole cap is clear plastic lit from below in its colour | for a knob that is lit on the original (Volca Sample). Without `true` it is the flat coloured cap |
| Pointer knob | `PanelKnob::setPointer (cap)`, `EndlessKnob::setPointer`: a small flat cap with a raised pointer from its middle out to the edge of a matt black foot | for a knob whose pointer is part of its cap (Boom Chick). One set of pictures, tinted, so each knob has its own cap colour; the pointer shows the setting, so no line is drawn. Not `PanelEditor::setPointer`, which colours the lines on a whole panel's knobs |
| Dial | `Body::dial` (`PanelKnob::setBody`): a big matt black selector with a flat top on a round skirt | for one large chooser that the panel is laid out round (SQ-1, 141 across). A white line on its flat top and the end of it again on the skirt show the setting; its positions are printed by the product |
| Soft key | `LedButton::Look::keySoft` (`art::Key::soft`): a silicone key, nearly square (58 x 56), its name or sign on it; lit, it glows round itself | for rubbery pads that light all over (Boom Chick). `setRestColour` is its colour unlit, `drawSign` a sign instead of a name, `setBare` leaves no room above it |
| Touch pad | `LedButton::Look::touch`: a flat pad that belongs to the face; the button adds only its lamp, its sign and a slight darkening while pressed | for pads printed on the panel that a finger touches, with no key that moves (Volca Sample). It has no shadow |
| Lights | clear dome in a black ring; lit ones throw a glow | unlit, a light is a dark shade of its lit colour; `IndicatorLight::setUnlit (colour)` is for a clear lamp whose plastic has another colour when dark (Boom Chick: pale yellow-green, lit white). A small level window (`setOblong`) uses that colour too when one is set (SQ-1: dark red), and `colour::windowOff` when not |
| Screws | dark nickel, cross slot, one of three angles | |
| Plugs, walnut | see Patch cables and Walnut cheeks | |

- **Shadows** belong to the panel: a control can only draw inside its own bounds, so one that stands up is an `art::ShadowCaster` and the panel calls `art::paintShadows` after its printing. A control whose shadow changes (a switch) repaints the panel round it.
- **Knob scales** (`OmegaLookAndFeel::Scale`, set with `PanelKnob::setScale`): `fine` (eleven marks, five fine ones between each; what a big knob gets), `ring` (marks inside a circle), `marks` (eleven marks), `none` (small knobs; one that goes both ways keeps its middle mark). Which knob has which follows the real panels.
- **Keys** (`LedButton::Look`): `key`, `keyLeft`, `keyRight` have their name printed above (Mother-32); `keyNamed` and `keyWide` have it printed on them (Subharmonicon). Grey `colour::keyGrey` when off, the button's colour when on.
- **Jack names.** The patch panel prints them over the jacks. Where the original has them elsewhere or in several colours, the product prints its own: `PanelEditor::setJackNamesHidden` keeps the metal jacks, `setRoundJacks` also makes them plain black ones, and `setJacksInFace` draws no jack at all, for sockets that are part of the rendered face because their shape is the panel's own (SQ-1: a wide black hole); there the host's MIDI sockets are in the face too. Call one of them after `patchBay`. `printHostJack` draws a metal socket that stands for the host's MIDI and takes no cable; with an empty text it prints no name.
- **Lettering** is Bahnschrift drawn 0.8 as wide and slightly taller, close to the originals' condensed face (`panelFont`). A panel measured on a picture picks a `Face` in `UI/PanelPrinter.h` for each line; `Face::heavy` is for an original whose print is thicker than Bahnschrift goes (Boom Chick): SemiBold with its outline thickened.

## Toggle switch

The panels' two- and three-position toggles (`ThreeWaySwitch`, placed by `PanelEditor::selector`) are pictures (above). The names' spacing is `size::switchPitch` 20.

- **Position names** are printed by `PanelEditor::selector` itself, not placed by hand: one name per position, centred on the bat tip's height (top `-switchPitch`, middle 0, bottom `+switchPitch` for both two- and three-position switches), on the side the original prints them, the near edge `size::switchLegendGap` 22 from the switch centre. They stay plain printed text; the selected name is not lit (the original's look).
- **Target.** The switch's bounds cover the switch and its printed names; the height is `3 * switchPitch` (60) for both kinds, so each position's share of the height is centred on its name. Click a name or anywhere in its share, drag, or scroll.
- **Status bar.** On mouse-enter and after every change: `NAME:  value` (the parameter's name and value text, as a knob reports), then `  |  ` and the switch's explanation (what each position does). A click therefore shows the new value at once.
- **No hover glow, no lit colour.** Hover feedback is the status bar, as for knobs and buttons.

## Patch cables

How a jack, plug and cable behave on every panel, and on the Omega Rack's cable layer across panels (one shared component; the rack does not copy it). Plug and stack sizes are tokens in `omega-core/UI/Theme.h`.

**Model.** An input takes up to four cables, and their signals add (owner, 2026-12-25). A sum is passed on as it is up to 10 V, then eases towards 12 V and never passes it; one cable alone is never changed. The same output can be in an input once. Any cable replaces the input's normalled signal. A cable may also be *stacked at its other end*: its far end sits on the back of a plug in another input instead of in an output. It still reads the same output as the cable it is stacked on; the stack only says where its rope is drawn from. The stack link, like the cable's colour, is non-parameter state saved with the project.

**Stacks.** A jack holds a stack of plugs: an output holds the plugs of every cable it feeds; an input holds its own cables' plugs at the bottom, in the order they went in, and the plugs of any cables stacked on them above. Each plug higher in the stack is drawn offset down-right by `size::plugStackDx` 3, `size::plugStackDy` 4 from the one below, up to `size::plugStackMaxSteps` 3 offsets (further plugs sit on the third), so the stack stays inside the jack's own area. The newest plug is on top. Every plug is drawn from above as a jack plug: its soft shadow, a metal collar of `size::plugRadius` 10 (`colour::capLight` to `colour::capDark`, lit from up and left), a cap in the cable's colour of `size::plugBodyRadius` 7 shaded the same way, and a dark centre dot of `size::plugSocketRadius` 2 in `colour::jackHole`: the socket in its back that shows another lead can go in. A rope starts from its plug's drawn position. Picking finds the topmost plug under the pointer first.

**Gestures.** Plain drag does what the jack's kind suggests; Ctrl-drag (Cmd-drag on a Mac) does the other thing.

| On | Plain drag | Ctrl-drag (Cmd on Mac) |
|---|---|---|
| An output | a new cable from it; its plug goes on top of the stack | lifts the plug under the pointer (else the top one) |
| An input with no cable | a new cable, dragged to an output | the same as a plain drag |
| An input with cables | lifts the plug under the pointer (else the top one) | a new cable stacked on the one under the pointer: same source, dragged to another input |

**Dropping.** A cable has a *near end* (the plug in an input) and a *far end* (the plug in an output or stacked on an input).

- A near end dropped on an input goes in with any cables already there (it replaces a 0 V or +5 V rail). A full input, or one that already has that output, refuses it and says so (`VCF CUTOFF is full: it takes 4 cables`, `VCA is already in VCF CUTOFF`). A lifted near end takes its colour and every cable stacked on it with it.
- A far end dropped on an output re-sources the cable from that output. Dropped on an input that has a cable, it stacks on the one under the pointer and now reads that one's source. Dropped on an input without a cable, it does nothing.
- **A cable only ever joins an output to an input.** A plug dropped on a jack of the wrong kind (a near end on an output, so an output into an output; a far end on an input with no cable, so an input into an input) changes nothing: a new cable disappears, a lifted cable goes back where it was, and the status bar says why (`Can't patch into an output: drop it on an input`, `Can't patch an input into an input: drop it on an output, or on a patched input to share its signal`). The same words show while the plug is held over that jack.
- Dropped anywhere else (not on a jack), a lifted cable is unplugged ("Cable unplugged" in the status bar); a new cable just disappears. A drop that would make a stack loop (a cable stacked, through others, on itself) is refused and the plug springs back.
- When an input's cable is unplugged or re-sourced by the user (drag, right-click Unplug, the source menu), the cables stacked on it keep their own source and are re-drawn from that output, at the top of its stack; their stack link is cleared. A stack link made invalid any other way (automation, a preset, the host) is ignored, not cleared, so the cable is drawn from its output.

**The cable's look.** A round rubber lead (`size::cableWidth` 6.5) in muted colours (the twelve swatches: red, orange, yellow, green, teal, blue, purple, pink, brown, grey, white, black; `colour::cableDefault` the red): strokes one inside another, each nearer the light and lighter, a thin shine along the top, a soft shadow on the panel (`size::cableShadowDx` 2.5, `size::cableShadowDy` 5), and a thicker sleeve (13 pixels) at each plug. The plug is a picture: a metal collar and a cap in the cable's colour.

**While dragging**, a lifted cable is drawn in its own colour; a new one (stacked or not) in `colour::cableDefault`. The status bar says what a drop will do on the jack under the pointer, for example `Drop to patch VCA into VCF CUTOFF`, `Drop to add LFO TRI to VCA in VCF CUTOFF` or `Drop to stack on VCF CUTOFF (reads VCA)`.

**Hover text** (status bar), with "Ctrl" read as "Cmd" on a Mac:

- Output with no cables: `VCA (output): drag to an input to patch`.
- Output with cables: `VCA (output): feeds VCF CUTOFF, MIX CV. Drag for another cable, Ctrl-drag a plug to move it, right-click for the list`.
- Input with several cables: `VCF CUTOFF (input): patched from VCA + LFO TRI (added together). ...`.
- Input with a cable: `VCF CUTOFF (input): patched from VCA. Drag the plug to move it, Ctrl-drag to take VCA on to another input, right-click for colour or unplug`; if cables are stacked on it, add `Stacked on it: MIX CV.`
- Input with no cable: as today.

**Menus.** Right-click an input: Unplug, Cable colour, Choose sources; with several cables, one submenu per cable named by its output, then `Unplug all`. The list of sources (a click on the input) ticks every output patched to it: choosing one puts its cable in or takes it out. Right-click an output: a header `VCA feeds`, one submenu per cable named by its input (Unplug, Cable colour), then `Unplug all`.

### Across panels (Omega Rack)

In the rack window every jack of every shown panel, and of the rack's own panel, is on **one cable layer**, and every rule above holds across panels unchanged: four cables an input, from any slots; stacks on any jack mixing cables inside one instrument and cables between instruments; Ctrl-drag; drop rules; colours; the same rope.

- **One owner for all drawing and gestures.** Inside the rack an instrument panel's own patch panel draws nothing and takes no mouse events: the rack's layer draws every cable (inside one panel or between two) and handles every press, drag, drop, hover and menu on every jack, writing an instrument's cable parameter for a cable inside it and the rack's cable list for a cable between slots. The panel only supplies where its jacks are and what they are called. Two layers (each panel's own for its cables, an overlay for cables between panels) are refused: a jack's stack would be drawn by two components that must agree on its order, a drag would have to change owner when it leaves its panel, the newest cable would not always be on top, and an output's menu and hover text would each know only half its cables. How the one layer is built (the shared `PatchPanel` taught several patch bays, or a shared cable model under it) is the architecture's call; it is the shared component, not a rack copy.
- **Drawing order:** every rope above every panel and rail, newest on top, whichever kind. The layer is clipped to the slot stack and the rack panel; a rope never crosses the rack bar or the status bar.
- **How far a rope hangs:** a rope is the gap between its plugs plus 12% plus 46 pixels, except that a long rope gets less slack, so that it never sags more than about 120 reference pixels below its ends. Short ropes (inside one panel) are unchanged; a rope from a slot down to an OUT jack no longer drops across the whole mixer. Token `size::ropeMaxSag` (120, Theme.h).
- **An end scrolled out of view:** the rope runs on to the jack's real position and is cut off by the edge of the stack, so it points where it goes. No edge markers; hovering the jack at the other end names it.
- **An end in a folded slot:** drawn as its plug stack on the slot's header rail, at the jack's own x, on the rail's centre line. Those plugs are not grabbed; hover says `1 DFAM is folded: VCA. Show the panel to move this cable`.
- **Dragging near an edge** of the slot stack (within 48 reference pixels of its top or bottom, inside the stack) scrolls it, faster the nearer the edge, up to 1200 reference pixels a second; above the top edge (the rack bar) it goes on at full speed. Below the bottom edge it never scrolls: that is the rack panel, where the OUT jacks are drop targets, and the stack must keep still while a plug is carried to them. Resting on a folded slot's rail for 600 ms during a drag shows its panel.
- **Names.** A jack in the same slot as the jack being hovered or dragged is named bare (`VCF CUTOFF`); a jack in another slot by slot number (a letter for a sequencer), instrument and jack (`3 MOTHER-32 VCF CUTOFF`, `A BQ-10 CH A`); a rack jack as `RACK OUT 1`. Every hover, drop and menu text above uses these, for example `Drop to patch VCA into 3 MOTHER-32 VCF CUTOFF` or `VCA (output): feeds VCF CUTOFF, 3 MOTHER-32 VCO 1 FM. ...`.
- **Choose source** on an input lists the instrument's own outputs as today, then one submenu per other loaded slot (`2 DFAM`) with its outputs.
- **The rack's OUT jacks** are inputs. Hover with no cable: `OUT 1 (input to mixer channel 1): plays slot 1's DFAM until a cable is patched. Drag to an output to patch` (`plays nothing` for an empty slot). With a cable, as any input.

## Top bar

Every window, a device's own or the rack's, has the same bar along its top (`omega-core/UI/TopBar`), so the preset selector and the version text are always in the same place. It is above the panel, never over it: a panel leaves no gap for it, and no editor places a preset selector or version text of its own.

- **Bar:** the panel's full 1500 wide and `size::topBarHeight` 40 high, drawn as a rail (`OmegaLookAndFeel::drawRail`, with a screw `size::railScrewInset` 30 in from each end).
- **Preset selector** (`PresetBar`): x `size::presetBarX` 600, `presetBarWidth` 340 wide, `presetBarHeight` 26 high, centred on the bar's height. `TopBar::selectorBounds` gives this place for a bar or rail of any height.
- **Version text:** `size::versionFont` 10.5 plain, `colour::textDim`, from `size::versionLeft` 1200 to 1448, right-aligned so it ends clear of the screw.
- **Panel coordinates do not include the bar.** A panel is still laid out from its own top edge at y 0; the window puts it 40 lower. A device whose walnut is hidden in its own window loses the same 22 from each end of its bar, so bar and panel stay in line.

## Panels inside another window

How an instrument's panel appears inside the Omega Rack (and any future host window). The panel is the instrument's own editor, not a redrawing of it.

- Shown at **1500 x 640** reference pixels: the panel itself. Its top bar and its status strip (reference y 640 to 668) are not shown; the host window has one of each.
- **Its preset selector is placed by the host window**, above the panel and never over it (`EditorBase::presetSelector`). In the rack it sits on the slot's header rail, at the top bar's x.
- **Every status message goes to the host window's one status bar.** The panel's controls report exactly as in their own window; only where the text appears changes. Applies to every instrument editor (`PanelEditor` and `LabyrinthEditor` alike).
- It is scaled only by the host window's zoom and is not resizable on its own. Nothing else changes: same controls, same gestures, same look.

**Walnut cheeks.** A picture of a board 640 long with its outer edge rounded over (`art::wood`). It is placed by height, and every second board is upside down so the grain carries on, so cheeks drawn one under another join up; in the rack one strip runs unbroken down each side of the whole column of slots.

**Panel backdrop.** The black panel, walnut cheeks (`PanelEditor::cheek` 22) and screws (14 from the top and bottom edges, 44 in from the ends) are one shared drawing for a panel of any height, used by the instrument panels, the rack's own panel and the rack's empty-slot plates. The face is satin black, lighter towards the lamp (`colour::panelLit`, `panelFace`, `panelShade`) with a faint grain (`art::paintTexture`); the case's lip (`size::caseLip` 5) runs along the top and bottom with a groove inside it, and the walnut ends shade the face beside them. The screws are part of that one drawing, not placed by each caller: radius 8, 44 in from the ends; four, 14 from the top and bottom edges, on a panel 100 or more high; two on the centre line on a lower one (the rack's empty-slot plate). Rails take the same screw at radius 6.

**Panel title.** The title (`OMEGA MOTHER-32`, 24 bold), its rule, the two-line subtitle (11 bold) and the `omega` mark (40 plain) are one shared drawing, each line as wide as its text (measured, never a fixed box, so `SEMI-MODULAR ANALOG PERCUSSION SYNTHESIZER` is never cut off), given the title's top-left and the mark's centre x and top y; the instruments put the mark on the title's row, the rack under it. No window prints a title of its own.

## Bar buttons

Buttons on the window's chrome (the preset bar's arrows and SAVE, the rack bar's zoom, the slot header rails) are one shared bar button, the preset bar's look: a rounded rectangle (radius 3) filled `colour::barButton`, `colour::barButtonHover` under the pointer, a 1 px `colour::knobRim` outline, centred text 11.5 in `colour::text`. Height 22 on rails, 26 on bars; a preset selector is 26 on both. On a panel's face a button is always an `LedButton`, never a bar button. The mixer page's insert choosers (M2, a list of fifteen) are an exception, and so is the rack's empty plate: it is a blank cover, not an instrument's face, and its CHOOSE A DEVICE button opens a list, so it takes the preset selector's place, size and amber lettering, with a `v` at its right end. A bar button reports to the status bar on hover and after a click, `NAME:  value  |  what a click does`; the value is the current state (a zoom of `80%`, not the word "smaller"). Every bar button does something when clicked; a readout that only shows a value is printed text, or is given a menu of its values; one that does nothing for now (the rack's TAP in a DAW) is drawn at `strength::emptyStrip` and its hint says why. A bar button that opens a page is lit while the page shows: its text turns `colour::accent` (`BarButton::setLit`).

**LED buttons report after a click too.** An `LedButton` that switches a value (MUTE, SOLO, any on/off) reports `Name:  value  |  what a click does` on hover and again straight after each click, built from the parameter at that moment, never a fixed string; the shared `LedButton` takes its hint as a function, as `BarButton` does, so no window writes its own refresh.

## Number box

A number on a window's bar that is set by hand (first: Omega Rack's tempo): `omega::ui::NumberBox`, in `omega-core/UI/NumberBox.h`. For chrome only; on a panel's face a value is a knob or the instrument's own display.

- **Look:** the preset selector's display: black, radius 3, 1 px `colour::knobRim` outline, 26 high, the value and its unit centred at `size::titleFont` 13 in `colour::accent`, `colour::text` under the pointer or while dragged. No arrow: it opens no list. The preset selector and the number box draw their box with one shared function.
- **Set it:** drag up or down, one step for every `size::numberDragStep` 4 pixels; the wheel, one step a notch. A step is 1, or 0.1 with Shift, and keeps the decimals it has. Double-click to type: Return or a click elsewhere takes the number, held to the range; Esc, or something that is not a number, keeps the old one. The keyboard then goes back to the window. (A knob's double-click is its default; a number box has no default worth a gesture, and typing is what people expect of one.)
- **Wheel:** Ctrl, or a scroll under way, passes on to the window as on every control (`wheelScroll::passesOn`).
- **Locked** (something else sets the value): figures in `colour::textDim`, still easy to read; no hover colour; drag, wheel and double-click do nothing, and the hint says what sets it.
- **Status bar:** its hint on hover and again after every change, built from the value at that moment.

## Digit display

`omega::ui::DigitDisplay`: four digits of seven bars each, lit behind a dark window, for a panel whose original has such a display (RD-8, RD-9, Volca Sample). A bar's number is a number box; a screen with words or a grid on it is `DrumScreen`.

- **Size:** drawn for 138 x 50 (`DigitDisplay::width`, `height`); give it bounds of the same shape at any scale.
- **What it shows:** `show (text)`: numbers, a point after any of them, and the letters seven bars can make. Red unless the original's is another colour (`setColours`: lit bar, unlit bar).
- **Use:** the wheel over it turns what it shows, `onClick` is optional, and its hint, built at that moment, goes to the status bar on hover.

## Fader slot

For a fader on a panel with no rendered face of its own (first: Omega Rack's mixer page). The fader is the family's own (`PanelKnob::Kind::faderUp`, `Body::chrome`, as `PanelEditor::chromeFader` places it); only its slot is new.

- `art::faderSlot (g, centreX, top, bottom)`, called by the panel before its printing: a slot cut through the panel, round at both ends, `size::faderSlotWidth` wide and `size::faderSlotOver` longer than the travel at each end, with the dark case and a steel rail catching a little light behind it.
- **A picture, not a drawing:** `fader-slot.webp`, modelled in `tools/panel-art` with the existing `capsule` cut and rail, 14 x 60 at three times size. The top and bottom 20 are drawn as they are and the middle is stretched, so one picture serves any length.
- A panel with a rendered face keeps its slots in the face, as now.

## Level meter

`omega::ui::LevelMeter`, shared: an upright stereo meter made of small lights behind a smoked window let into the panel. No other meter is ever drawn.

- **Window:** `meter-window.webp`, rendered: a recess with a thin bevelled edge, lit from the top left, and dark glass; its corners are drawn as they are and its sides stretched. It ends 4 beyond the travel at top and bottom.
- **Lights:** two columns, left and right. Slim: columns `size::meterBar` 7 wide, 2 apart, window 20. Wide (a main out): `size::meterBarWide` 17, 4 apart, window 44. Each light is `size::meterLight` high with `size::meterLightGap` between; the count follows the height. Unlit ones are just visible through the glass (their colour at `strength::meterUnlit`); lit ones have a brighter middle and the usual glow (`strength::glow`), kept inside the window.
- **Colours by level:** `colour::meterLow` up to -12 dB, `colour::meterMid` up to -3 dB, `colour::meterHigh` above. The colour belongs to the light's place, not to the whole column.
- **Law:** the owner gives a function from dB to a place from 0 to 1, so a meter beside a fader follows the fader's law and one printed scale serves both.
- **Movement:** shows the highest sample peak since the last frame, so nothing is missed; rises at once, falls `timing::meterFallDb` a second. The peak hold is one light that stays `timing::meterHoldMs`, then falls at the same rate. A click on the meter clears the hold. Drawn at 30 frames a second, only while showing, and only the lights that changed.
- **Status bar:** `<name> Meter:  peak -4.2 dB  |  click to clear the peak` (the highest since it was last cleared); `silent` when there has been nothing. It ignores the wheel, which goes to what is under it.
- Mono shows the same level in both columns.

| Token (`omega-core/UI/Theme.h`) | Value |
|---|---|
| `colour::meterLow`, `meterMid`, `meterHigh` | `0xff5fdc8a`, `0xffe8a33d`, `0xffe5534b` (the family's green, amber and red) |
| `size::meterBar`, `meterBarWide` | 7, 17 |
| `size::meterWindow`, `meterWindowWide` | 20, 44 |
| `size::meterLight`, `meterLightGap` | 4.5, 1.5 |
| `size::faderSlotWidth`, `faderSlotOver` | 5, 6 |
| `strength::meterUnlit` | 0.16 |
| `strength::emptyStrip` | 0.35: a mixer strip with nothing on it, or a choice that does nothing at the moment |
| `timing::meterHoldMs`, `ceilingLampMs` | 1500, 300 |
| `timing::meterFallDb` | 24 (dB a second) |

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

## Colours, type and sizes

Values live in `omega-core/UI/Theme.h`; a number that only places marks within one drawing (a fraction of a knob's radius) stays in that drawing.

- **Palette.** One black panel and one warm white (`colour::text`) for the family. The accent is amber (`colour::accent`) everywhere: lit switches, SOLO, value lights. Green is a play head, red a write head or MUTE. There is no accent per product: an instrument is told apart by its own coloured buttons and pads (cyan, orange, teal, red), which follow the real panel. A product whose real panel is painted has a rendered face instead (SDS-3).
- **Type.** Bahnschrift, condensed (`panelFont`), at these sizes: title 24, subtitle 11, labels 11.5, key names 11, section names 13, switch positions 9.5. Never below 9 at the reference size.
- **Window.** One panel is 1500 x 640 reference pixels, 668 with its status strip; a device's own window adds the 40 top bar, 708 in all (`size::windowHeight`). The instruments' windows scale freely, keeping that shape; the rack zooms from 50% to the width of its window, Fit by default.
- **Knobs.** Three sizes in use: big (55 or more across, with a scale), small (no scale) and the mixer's. A panel uses the size the real instrument has.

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
- 2026-12-24. Panels look photographic (owner: "metal looks metal, wood looks wood", 3D, with light and shadow): parts are pictures rendered from our own 3D models instead of drawings, shadows are drawn by the panel, and scales, keys and lettering follow the owner's photos of the four instruments. Replaces the drawn chrome toggle and drawn walnut of 2026-12-23. Section "Photographic parts".
- 2026-12-25. The SDS-3 brings coloured panels and faders to the family. A panel with more on it than white lettering is a rendered picture of the whole face (`PanelEditor::setFace`; `face-<name>` in `tools/panel-art`): paint, coloured ink, printed marks, the holes cut in it, screws. Lettering stays the plugin's, so it is sharp at any size, and the model uses the editor's own pixels, so a control moved in one is moved in the other. `PanelEditor::fader` is the shared fader (its slot belongs to the face); `PanelKnob::setBody (skirted)` is the SDS-3's knob. The rack's mixer keeps its knobs (owner asked for the rendered front; Claude). Section "Photographic parts".
- 2026-12-25. Several cables in one input add together (owner: "we need to be able to patch and stack into inputs", "we need to clamp the summed signal so its safe"): up to four, eased into a 12 V limit. Replaces "no summing" and "one input, one cable" of 2026-12-23. Section "Patch cables".
- 2026-12-26. The Mini Pops 7 brings a light panel. `PanelEditor::setInk` sets a panel's lettering, paper (the lettering on black boxes) and readout colours, and everything on it follows. `setFace (name, true)` (now given the picture itself, not a name) shows an instrument's own case, with no walnut in its own window; the rack still puts its boards either side. New parts: `Body::facet` and `Body::bar` knobs (a picture for every few degrees, so the light on them stays put), hard flat keys (`keyTall`, `keyBroad`, `keyBlock`), slot levers (`ThreeWaySwitch::setLever`), a slide switch cap and round black jacks (`setRoundJacks`). Section "Photographic parts".
- 2026-12-26. A panel looks like its picture (owner: "Don't add patch sockets which aren't on the screen shots"): only the original's own sockets and controls; other functions go on those (CLAUDE.md).
- 2026-12-26. The LmDrum brings a charcoal panel with orange print, framed keys, the ringed and endless knobs, the slim pill slider (`PanelEditor::slimFader`), and keys whose lit colour changes with what they are doing (`LedButton::setLitColour`). A panel measured on a picture prints with the shared `UI/PanelPrinter.h` (places and lettering in the picture's pixels), as the Mini Pops 7 does. `tools/panel-art/render.py` now runs in Blender 2.83 and 4.2. Section "Photographic parts".
- 2026-12-27. The BMX and the LmDrum are one kind of panel: `UI/DrumPanel.h` makes their keys, pads, wheel, filter section and small screen (`UI/DrumScreen.h`) in the places a product gives it, and `Plugin/DrumMachineProcessor.h` is the shell behind it. A product adds only its own knobs, faders, print and what its pads mean. New part: the wide metal fader cap (`PanelEditor::chromeFader`). Several knobs can take turns in one place, one of them shown (the BMX's assignable controls).
- 2026-12-27. Every device carries the "omega" mark (owner: "Let's have the omega name on all the devices"), in the panel's own ink where the original has its maker's logo: `PanelPrinter::mark` on a panel measured from a picture, `drawPanelTitle` on the others.
- 2026-12-27. The rhythm boxes (Mini Pops 7, RD-78) share their lower half: `UI/StepKeyPanel.h` makes the step keys, SCALE, BAR row, CLEAR, START / STOP, PATTERN, SYNC and TAP in the places a product gives it, and `Plugin/RhythmBoxProcessor.h` keeps the patterns. New parts: the slide switch (`PanelEditor::slide`), a chooser with unevenly spaced places (`PanelKnob::setStops`), and a pointer colour for a whole panel (`PanelEditor::setPointer`).
- 2026-12-27. The Mini Pops 7 and the RD-6 are one case in two colours: `UI/StepBoxPanel.h` prints what both have (headings, sockets, MODE, keys, marks round the knobs) and makes the controls. A product adds its colours, its switches and what is written round its INSTRUMENT knob.
- 2026-12-27. The RD-8 and the RD-9 share their lower half: `UI/DesignerPanel.h` makes the output and filter section, the edit keys, the red number with its wheel, the sixteen step keys and what SETTINGS turns them into, in the places a product gives it. What it has in common with the BMX and the LmDrum (transport, copy and erase, fills, repeats, mixer keys) is `UI/DrumPanelBase.h`. New parts: the step key with a lamp in it (`Look::keyStep`), framed keys in two widths, and a knob with a coloured cap (`setCap`). For the RD-9: a square lamped key (`Look::keyLamped`), a tall drum knob with a short mark at its edge (`setDrum`), and a printed name that is itself the key (`Look::lettering`), for what the original does with two hands.
- 2026-12-27. **Panels look photographed, not drawn** (Andy, of the RD-9's first panel: "too cartoony"). What made the difference: tall parts show their side, as in a photograph taken a little from the front (`drum_knob` leans its cap up and left of its foot); a part on a pale case is lit from below by the case (`table`); surfaces have the original's grain (`front (leather=True)`), smooth under ink; frames and keys are rounded, sloped shapes with no black outline drawn round them; lamps that are off are pale windows; small print is semi-bold, not bold; and names in squared letters are drawn as such (`PanelPrinter::squared`), not a stretched font. Lay the panel beside the original's picture at the same size before calling it done.
- 2026-12-28. Where do the preset selector and version text go (owner: "MonoPoly preset browser overlaps the panel a bit, check the others", "standardise the position of the preset browser and the build version info")? In one top bar above the panel, in the same places in every window; in the rack each slot's selector is on its rail. Replaces a selector on the panel's face. Sections "Top bar", "Panels inside another window".
- 2026-12-28. How does the rack offer more devices than fit on a plate (owner: "I think it needs a drop down selector")? One CHOOSE A DEVICE button opens a list in three columns, drum machines, synths and sequencers; CHANGE opens the same list. Replaces one LED button per instrument. Section "Bar buttons"; [rack/design-ui.md](rack/design-ui.md) "Slots".
- 2026-12-28. What does the rack's mixer page look like (owner: "Rack needs a mixer page")? It takes the place of the slots and the rack panel, opened by MIXER on the rack bar or Ctrl and M; eight channels, three returns and the master over the three effects, all on screen at Fit; spare height goes to the faders. Faders use the existing metal cap (replaces "mixer uses knobs, no faders" of 2026-12-23 for this page; the small rack panel keeps its knobs). New shared parts: the fader slot and the level meter, both rendered. Sections "Fader slot", "Level meter", "Bar buttons"; [rack/design-ui.md](rack/design-ui.md) "The mixer page".
- 2026-12-28. Where are the rack's common tempo and master play / stop (owner: "we need a common tempo set on the Rack header. With a master Play/Stop control there too")? On the rack bar right of MIXER: play / stop, tempo, TAP. In a DAW the tempo is the DAW's and locked, and play / stop silences the devices or lets them play; Space is the Standalone's only. New shared control: the number box. The mixer's delay is in time in the Standalone too. Sections "Number box", "Bar buttons"; [rack/design-ui.md](rack/design-ui.md) "Play, stop and tempo".
- 2026-12-29. Where do sequencers go in the rack, now they are not among the eight sound sources (owner)? In slots of their own, `A` to `H`, above the sound slots `1` to `8`; one ADD DEVICE plate at the foot for both kinds, showing how many of each are in use; the window jumps to a device just added; CHANGE lists only its own kind; the rack's subtitle is `EIGHT-CHANNEL INSTRUMENT RACK`. Section "Across panels"; [rack/design-ui.md](rack/design-ui.md) "Slot header rail", "Slots".
- 2027-01-02. Where does a drum machine's switch for separate outputs go (owner: "need to have optional individual outputs for the different sounds")? In the top bar, as the shared bar button OUTPUTS: MIX / SEPARATE, lit on SEPARATE; panels keep to their pictures. Plugins only. A tempo that is the DAW's is shown on the machine's own tempo knob, digits or screen ("DAW" after it where there are words). Section "Top bar".
- 2026-12-30. Which shared parts did the Grind, the Volca Sample and the Boom Chick add, and when is each used? The digit display (shared with the RD-8 and RD-9), touch pads, the clear lit cap, the pointer knob, the soft key, a clear lamp's own unlit colour, and jacks whose names the product prints. Sections "Photographic parts", "Digit display".
- 2026-12-30. Which shared parts did the SQ-1 add, and how does a panel reach settings its original has only while being switched on? The broad framed key in its own well, the dome button, the dial, sockets that are part of the face, and an unlit colour for small level windows. Such settings go on pages the original's own keys turn to: the power button steps through them, FUNCTION always leads back, and while a page is up every key's hint says what the key does on that page, never what it does on the steps. A right-click on a key is its FUNCTION, as a shortcut only: everything is reachable without it. Section "Photographic parts"; [sq1/design.md](sq1/design.md).
