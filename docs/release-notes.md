# Release notes

User-facing changes per plugin. `/notes` adds lines to each product's **Next release · In testing** section as the work happens; `/release` turns that section into a dated version. Groups are New, Improved and Fixed.

## Omega DFAM

### Next release · In testing

Nothing yet.

### v1.0.0.137 · released 2 January 2027

- **Improved:** point at TEMPO to see the DAW's tempo while the device follows the DAW. (91)
- **Fixed:** presets are equally loud when the device's own sequence plays; some were louder. (53)

### v1.0.0.134 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** the presets Swing Time and Sequencer As An Oscillator play as meant in a DAW: they run at their own tempo, which their cable shakes. (84)

### v1.0.0.131 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)

### v1.0.0.129 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Fixed:** the filter set to high-pass keeps its highs, so hats and snares are brighter; they were 3 to 8 dB too quiet up there.
- **Fixed:** a filter opened right up no longer makes the sound louder at 44.1 and 48 kHz.
- **Fixed:** noise is as loud in a 96 or 192 kHz project as in a 44.1 or 48 kHz one.

### v1.0.0.126 · released 27 December 2026

- **Improved:** it plays when the DAW plays. Loaded into a song that is already running it comes in at once, in time and at the right place in its pattern, and it stops with the DAW. Changing presets neither starts nor stops it. The standalone app opens stopped.

### v1.0.0.50 · released 26 December 2026

- **New:** up to four patch cables can go into one input, and their signals add together, held within a safe limit. Before, a second cable replaced the first.
- **Fixed:** closing the window, or removing the plugin, while a menu is open no longer crashes it. In Bitwig one such crash stopped every plugin running beside it.
- **Fixed:** switching the plugin off in the host fades the sound out and back in instead of cutting it, and no note is left hanging when it comes back. (50)
- **Fixed:** a project saved again and again keeps every knob exactly where it was; a few could change in their last decimal place at each save. (50)

### v1.0.0.31 · released 24 December 2026

- **Fixed:** opening the filter right up no longer jams it, which gave a loud thump or silence. Resonance now stays strong at high cutoffs, so bright, resonant patches sound more resonant than before. (31)
- **Fixed:** a quiet hit straight after a loud one no longer clicks. (32)
- **Fixed:** moving or automating a knob no longer crackles. (33)
- **Fixed:** flicking the waveform or filter mode switches, and loading a preset while playing, no longer clicks. (36)
- **Improved:** notes run into each other smoothly, as on an analogue synth, with no click when one starts over another. SMOOTH on the panel switches this off so you can compare. (37)
- **Improved:** the panel looks like the real thing: metal, wood, gloss knobs and satin black paint, with light and shadow. (38)

### v0.1.11 · released 23 December 2026

- **Improved:** patch cables are thicker and shaded, with bigger plugs, and the walnut sides show their grain.
- **Improved:** a cable only ever joins an output to an input: let go of a plug on the wrong kind of jack and nothing changes, a moved cable goes back where it was, and the status bar says why. Before, a moved cable dropped on an output came unplugged.
- **New:** stackable patch cables. Several plugs on one jack fan out so each can be grabbed; Ctrl-drag a patched input to take the same signal on to another input, Ctrl-drag an output's plug to move that cable, and right-click an output to see, recolour or unplug the cables it feeds.
- **Improved:** a moved cable keeps its colour and takes any cables stacked on it along, and dragging a plug no longer unplugs it until you let go.
- **Improved:** the switches are drawn as chrome toggles, their position names can be clicked, and the status bar shows the current setting.
- **Improved:** with HOST SYNC on, the sequencer locks to the DAW's timeline: start playback anywhere, loop or jump, and it plays the step it would have reached from bar 1.

### v0.1.2 · released 22 December 2026

First release.

- **New:** the full DFAM: two VCOs, noise, ladder filter, decay envelopes, the 8-step pitch and velocity sequencer and the complete patch bay.
- **New:** factory presets, the sequencer follows the DAW transport (HOST SYNC) or MIDI clock, and a Standalone app.

## Omega Mother-32

### Next release · In testing

Nothing yet.

### v1.0.0.139 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)
- **Fixed:** presets are equally loud when the device's own sequence plays; some were louder. (53)

### v1.0.0.136 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Improved:** (SHIFT) clicks on and off, so one mouse can record, set accents and reach all eight banks of patterns. RUN / STOP blinks while recording. (84)

### v1.0.0.134 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** started again after a long stop, the first notes have their right length instead of a very long one. (72)
- **Fixed:** a note recorded into the sequencer is heard as you play it. (72)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)
- **Fixed:** Init brings back the starting line; chosen before the first note it left every pattern empty. (79)

### v1.0.0.129 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Fixed:** the filter set to high-pass keeps its highs, so hats and snares are brighter; they were 3 to 8 dB too quiet up there.
- **Fixed:** a filter opened right up no longer makes the sound louder at 44.1 and 48 kHz.
- **Fixed:** noise is as loud in a 96 or 192 kHz project as in a 44.1 or 48 kHz one.

### v1.0.0.126 · released 27 December 2026

- **Improved:** it plays when the DAW plays. Loaded into a song that is already running it comes in at once, in time and at the right place in its pattern, and it stops with the DAW. Changing presets neither starts nor stops it. The standalone app opens stopped.

### v1.0.0.50 · released 26 December 2026

- **New:** up to four patch cables can go into one input, and their signals add together, held within a safe limit. Before, a second cable replaced the first.
- **Fixed:** closing the window, or removing the plugin, while a menu is open no longer crashes it. In Bitwig one such crash stopped every plugin running beside it.
- **Fixed:** switching the plugin off in the host fades the sound out and back in instead of cutting it, and no note is left hanging when it comes back. (50)
- **Fixed:** a project saved again and again keeps every knob exactly where it was; a few could change in their last decimal place at each save. (50)

### v1.0.0.31 · released 24 December 2026

- **Fixed:** opening the filter right up no longer jams it, which gave a loud thump or silence. Resonance now stays strong at high cutoffs, so bright, resonant patches sound more resonant than before. (31)
- **Fixed:** moving or automating a knob no longer crackles. (33)
- **Fixed:** notes no longer start and end with a low thump when the pulse wave is narrow. (34)
- **Fixed:** notes no longer hang when the DAW sends All Notes Off, or stops and restarts audio. (35)
- **Fixed:** flicking the waveform, filter mode or VCA mode switches, and loading a preset while playing, no longer clicks. (36)
- **Improved:** notes run into each other smoothly, as on an analogue synth, with no click when one starts over another. SMOOTH on the panel switches this off so you can compare. (37)
- **Improved:** the panel looks like the real thing: metal, wood, gloss knobs and satin black paint, with light and shadow. The buttons are now grey keys, with arrows for KB and STEP. (38)

### v0.1.11 · released 23 December 2026

- **Improved:** patch cables are thicker and shaded, with bigger plugs, and the walnut sides show their grain.
- **Improved:** a cable only ever joins an output to an input: let go of a plug on the wrong kind of jack and nothing changes, a moved cable goes back where it was, and the status bar says why. Before, a moved cable dropped on an output came unplugged.
- **New:** stackable patch cables. Several plugs on one jack fan out so each can be grabbed; Ctrl-drag a patched input to take the same signal on to another input, Ctrl-drag an output's plug to move that cable, and right-click an output to see, recolour or unplug the cables it feeds.
- **Improved:** a moved cable keeps its colour and takes any cables stacked on it along, and dragging a plug no longer unplugs it until you let go.
- **Improved:** the switches are drawn as chrome toggles, their position names can be clicked, and the status bar shows the current setting.
- **Improved:** with HOST SYNC on, the sequencer locks to the DAW's timeline: start playback anywhere, loop or jump, and it plays the step it would have reached from bar 1.

### v0.1.2 · released 22 December 2026

First release.

- **New:** the full Mother-32: VCO, filter, envelope, LFO, the 32-step sequencer with 64 patterns, keyboard play from MIDI and the complete patch bay.
- **New:** factory presets, HOST SYNC or MIDI clock, and a Standalone app.

## Omega Subharmonicon

### Next release · In testing

Nothing yet.

### v1.0.0.135 · released 2 January 2027

- **Improved:** point at TEMPO to see the DAW's tempo while the device follows the DAW. (91)
- **Fixed:** the preset Point Zero is as loud as the others when its own sequencer plays; it was louder. (53)

### v1.0.0.132 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.131 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)

### v1.0.0.129 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Fixed:** a filter opened right up no longer makes the sound louder at 44.1 and 48 kHz.

### v1.0.0.126 · released 27 December 2026

- **Improved:** it plays when the DAW plays. Loaded into a song that is already running it comes in at once, in time and at the right place in its pattern, and it stops with the DAW. Changing presets neither starts nor stops it. The standalone app opens stopped.

### v1.0.0.50 · released 26 December 2026

- **New:** up to four patch cables can go into one input, and their signals add together, held within a safe limit. Before, a second cable replaced the first.
- **Fixed:** closing the window, or removing the plugin, while a menu is open no longer crashes it. In Bitwig one such crash stopped every plugin running beside it.
- **Fixed:** switching the plugin off in the host fades the sound out and back in instead of cutting it, and no note is left hanging when it comes back. (50)
- **Fixed:** a project saved again and again keeps every knob exactly where it was; a few could change in their last decimal place at each save. (50)
- **Fixed:** with a pre-roll (a host that starts before bar 1), bar 1 now starts on step 1 of both sequencers. (50)

### v1.0.0.31 · released 24 December 2026

- **Fixed:** opening the filter right up no longer jams it, which gave a loud thump or silence. Resonance now stays strong at high cutoffs, so bright, resonant patches sound more resonant than before. (31)
- **Fixed:** moving or automating a knob no longer crackles. (33)
- **Fixed:** notes no longer start and end with a low thump when a voltage is patched into a PWM jack. (34)
- **Fixed:** notes no longer hang when the DAW sends All Notes Off, or stops and restarts audio. (35)
- **Fixed:** flicking a waveform switch, and loading a preset while playing, no longer clicks. (36)
- **Improved:** notes run into each other smoothly, as on an analogue synth, with no click when one starts over another. SMOOTH on the panel switches this off so you can compare. (37)
- **Improved:** the panel looks like the real thing: metal, wood, gloss knobs and satin black paint, with light and shadow. The buttons are now grey keys with their names on them. (38)

### v0.1.11 · released 23 December 2026

- **Improved:** patch cables are thicker and shaded, with bigger plugs, and the walnut sides show their grain.
- **Improved:** a cable only ever joins an output to an input: let go of a plug on the wrong kind of jack and nothing changes, a moved cable goes back where it was, and the status bar says why. Before, a moved cable dropped on an output came unplugged.
- **New:** stackable patch cables. Several plugs on one jack fan out so each can be grabbed; Ctrl-drag a patched input to take the same signal on to another input, Ctrl-drag an output's plug to move that cable, and right-click an output to see, recolour or unplug the cables it feeds.
- **Improved:** a moved cable keeps its colour and takes any cables stacked on it along, and dragging a plug no longer unplugs it until you let go.
- **Improved:** the switches are drawn as chrome toggles, their position names can be clicked, and the status bar shows the current setting.
- **Improved:** with HOST SYNC on, both sequencers and the rhythm generators lock to the DAW's timeline: start playback anywhere, loop or jump, and they play what they would have reached from bar 1.

### v0.1.2 · released 22 December 2026

First release.

- **New:** the full Subharmonicon: two VCOs with two subharmonics each, the two 4-step sequencers, four rhythm generators, the quantizer and the complete patch bay.
- **New:** factory presets, HOST SYNC or MIDI clock, and a Standalone app.

## Omega Labyrinth

### Next release · In testing

Nothing yet.

### v1.0.0.134 · released 2 January 2027

- **Improved:** point at TEMPO to see the DAW's tempo while the device follows the DAW. (91)

### v1.0.0.132 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** a quick click on BIT FLIP always counts, also while the sequencer is stopped. (84)
- **New:** a right-click on BIT SHIFT moves the write head, so BIT FLIP and CORRUPT change a step some way ahead of the one you hear. (84)

### v1.0.0.130 · released 31 December 2026

- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)

### v1.0.0.128 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Fixed:** noise is as loud in a 96 or 192 kHz project as in a 44.1 or 48 kHz one.

### v1.0.0.126 · released 27 December 2026

- **Improved:** it plays when the DAW plays. Loaded into a song that is already running it comes in at once, in time and at the right place in its pattern, and it stops with the DAW. Changing presets neither starts nor stops it. The standalone app opens stopped.

### v1.0.0.50 · released 26 December 2026

- **New:** up to four patch cables can go into one input, and their signals add together, held within a safe limit. Before, a second cable replaced the first.
- **Fixed:** closing the window, or removing the plugin, while a menu is open no longer crashes it. In Bitwig one such crash stopped every plugin running beside it.
- **Fixed:** switching the plugin off in the host fades the sound out and back in instead of cutting it, and no note is left hanging when it comes back. (50)
- **Fixed:** a project saved again and again keeps every knob exactly where it was; a few could change in their last decimal place at each save. (50)
- **Fixed:** the presets Swirling Magenta and Celestial Conversations made no sound; both now play. (50)

### v1.0.0.31 · released 24 December 2026

- **Fixed:** a quiet hit straight after a loud one no longer clicks. (32)
- **Fixed:** notes no longer start and end with a low thump when BIAS is turned up. (34)
- **Fixed:** flicking the ORDER switch, and loading a preset while playing, no longer clicks. (36)
- **Improved:** notes run into each other smoothly, as on an analogue synth, with no click when one starts over another. SMOOTH on the panel switches this off so you can compare. Sequencer steps into the wavefolder are smoothed too. (37)
- **Improved:** the panel looks like the real thing: metal, wood, gloss knobs and satin black paint, with light and shadow. (38)

### v0.1.11 · released 23 December 2026

- **Improved:** patch cables are thicker and shaded, with bigger plugs, and the walnut sides show their grain.
- **Improved:** a cable only ever joins an output to an input: let go of a plug on the wrong kind of jack and nothing changes, a moved cable goes back where it was, and the status bar says why. Before, a moved cable dropped on an output came unplugged.
- **Fixed:** the BITS lights are no longer cut off at the top and bottom.
- **New:** stackable patch cables. Several plugs on one jack fan out so each can be grabbed; Ctrl-drag a patched input to take the same signal on to another input, Ctrl-drag an output's plug to move that cable, and right-click an output to see, recolour or unplug the cables it feeds.
- **Improved:** a moved cable keeps its colour and takes any cables stacked on it along, and dragging a plug no longer unplugs it until you let go.
- **Improved:** the switches are drawn as chrome toggles, their position names can be clicked, and the status bar shows the current setting.
- **Improved:** with HOST SYNC on, both sequencers' play positions lock to the DAW's timeline: start playback anywhere, loop or jump, and they play the step they would have reached from bar 1.

### v0.1.2 · released 22 December 2026

First release.

- **New:** the full Labyrinth: two voices, the two generative sequencers, the wavefolder and filter, and the complete patch bay.
- **New:** factory presets from the manual, HOST SYNC, MIDI clock and RESET, and a Standalone app.

## Omega SDS-3

### Next release · In testing

Nothing yet.

### v1.0.0.135 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)

### v1.0.0.133 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.132 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)

### v1.0.0.129 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Fixed:** noise is as loud in a 96 or 192 kHz project as in a 44.1 or 48 kHz one.

### v1.0.0.127 · released 28 December 2026

No change you will notice.

### v1.0.0.126 · released 27 December 2026

Nothing yet.

### v1.0.0.50 · released 26 December 2026

- **New:** a four-channel analogue drum synth after the Behringer SDS-3. Its sound follows the original Simmons SDS-3 circuit: each channel is a filter that turns from tuned noise into a ringing tone, with a decay from 50 ms to 7 s, an upward or downward pitch bend and an impact click. A shared LFO reaches audio speeds for bells and gongs, and RUN makes a fill step down in pitch. (39)
- **New:** play it from MIDI (C, C#, D and D# in any octave are channels 1 to 4), with its HIT buttons, or by patching another instrument's trigger into a MIC jack. (39)
- **New:** eight factory presets, from disco toms to thunder. (39)

## Omega Mini Pops 7

### Next release · In testing

Nothing yet.

### v1.0.0.137 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.135 · released 1 January 2027

- **New:** tracks: turn MODE to TRACK WRITE and put patterns in a row to make a song of up to 250 bars, then play it with TRACK PLAY. There are 13, kept with your project. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.133 · released 31 December 2026

- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.129 · released 28 December 2026

- **Improved:** this device is now called Omega Mini Pops 7. Its old name is gone, and presets saved under it are carried over.

### v1.0.0.128 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.126 · released 27 December 2026

First version.

- **New:** a programmable rhythm box with thirteen analogue-style percussion sounds, two snares, and a pedal distortion after the mix.
- **New:** 32 patterns of up to 64 steps that follow the DAW. The original's 20 rhythms are already in, from I-13 to II-16, and can be changed like any other.
- **New:** the front panel of the modern remake, with its five sockets: sync in, and outputs for the quijada, guiro, tambourine and the whole mix.

## Omega LmDrum

### Next release · In testing

Nothing yet.

### v1.0.0.140 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the screen and the TEMPO knob show the DAW's tempo while the device follows the DAW. (91)

### v1.0.0.137 · released 1 January 2027

- **New:** songs: click SONG, then a pad for each pattern. The screen sets how often each plays, and plays the song. There are 16, kept with your project. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.135 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** a pattern copied on one drum machine can no longer be put into a different one, where its rows landed on the wrong drums. It still copies between two of the same machine.
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.130 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.128 · released 28 December 2026

- **Improved:** the drums were compared with recordings of the original and put right: pitch, length and brightness, toms and congas above all.
- **Improved:** the bass drum, side stick and toms have more of the rattle and air that follow the blow, as recordings of the original do.

### v1.0.0.126 · released 27 December 2026

First version.

- **New:** a sampled drum machine after the Behringer LM DRUM and the 1982 LinnDrum, with fifteen drums of our own making. Its converters, tuning, closing filters and mixer follow the original's circuit, so a drum tuned down gets rougher as well as lower.
- **New:** 32 patterns of up to 64 steps that follow the DAW, with soft and loud hits, swing and live recording. Sixteen beats and fills are already in.
- **New:** a pan and a level for every drum, mute and solo, step and note repeats, and drum fills at a press.
- **New:** a wave designer, to sharpen or shorten the drums you pick, and a filter.
- **New:** the front panel of the modern remake: light-up keys and pads, a mixer with a pan over every slider, and a small screen with the pattern, a menu and each drum's settings.

## Omega BMX

### Next release · In testing

Nothing yet.

### v1.0.0.140 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the screen and the TEMPO knob show the DAW's tempo while the device follows the DAW. (91)

### v1.0.0.137 · released 1 January 2027

- **New:** songs: click SONG, then a pad for each pattern. The screen sets how often each plays, and plays the song. There are 16, kept with your project. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.135 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** LENGTH reaches all 64 steps; it stopped at 48.
- **Fixed:** tapping the tempo reaches everything the TEMPO control does; it stopped at 20 to 240.
- **Fixed:** a pattern copied on one drum machine can no longer be put into a different one, where its rows landed on the wrong drums. It still copies between two of the same machine.
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.130 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.128 · released 28 December 2026

- **Improved:** the drums were compared with recordings of the original and put right: length, pitch and brightness.
- **Fixed:** a tom cut short by the next hit no longer ends in a click.
- **Improved:** the bass drum, snare, toms and rim shot have more of the rattle that follows the blow, as recordings of the original do.

### v1.0.0.126 · released 27 December 2026

First version.

- **New:** a sampled drum machine after the Behringer BMX and the 1981 Oberheim DMX, with 24 drums on eight cards, all of our own making. Its converters, levels, decays and filters follow the original's circuit, and the three drums of a card cut each other off as they do there.
- **New:** 32 patterns of up to 64 steps that follow the DAW, with soft and loud hits, swing and live recording. Sixteen beats and fills are already in.
- **New:** a knob for each card that turns its tuning, decay, number of bits or drive.
- **New:** mute, solo, step and note repeats, drum fills, a wave designer and a filter.
- **New:** the front panel of the modern remake, with its 24 light-up pads and small screen.

## Omega RD-78

### Next release · In testing

Nothing yet.

### v1.0.0.138 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.136 · released 1 January 2027

- **New:** tracks: turn MODE to TRACK WRITE and put patterns in a row to make a song of up to 250 bars, then play it with TRACK PLAY. There are 12, kept with your project. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** in RHYTHM the SCALE, RAND, PST and DEL keys no longer change a pattern of your own that you cannot see. (84)

### v1.0.0.132 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** a pattern copied on one drum machine can no longer be put into a different one, where its rows landed on the wrong drums. It still copies between two of the same machine.
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.128 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.126 · released 27 December 2026

First version.

- **New:** a rhythm box after the Behringer RD-78 and the 1978 Roland CR-78, with sixteen voices made from the original's circuit, no recordings.
- **New:** the original's 34 preset rhythms, and 32 patterns of your own of up to 64 steps. Both follow the DAW.
- **New:** variations: every so many bars, or at a press, the last bar becomes a fill, a roll, a break or the rhythm's other version.
- **New:** a tambourine, a guiro and a metallic beat to add to any rhythm, mutes for every voice, accents, and a fade in and out.
- **New:** the front panel of the modern remake.

## Omega RD-6

### Next release · In testing

Nothing yet.

### v1.0.0.135 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.133 · released 1 January 2027

- **New:** tracks: turn MODE to TRACK WRITE and put patterns in a row to make a song of up to 250 bars, then play it with TRACK PLAY. There are 8, kept with your project. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.131 · released 31 December 2026

- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.128 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.126 · released 27 December 2026

First version.

- **New:** a drum machine after the Behringer RD-6 and the 1981 Roland TR-606: bass drum, snare, two toms, cymbal and both hi-hats made from the original's circuit, no recordings, and a clap.
- **New:** 32 patterns of up to 64 steps that follow the DAW, with accents. Eight beats are already in.
- **New:** a distortion pedal on the output, and trigger sockets on both toms to play other instruments.
- **New:** the front panel of the modern remake.

## Omega RD-8

### Next release · In testing

Nothing yet.

### v1.0.0.17 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the red number shows the DAW's tempo while the device follows the DAW. (91)

### v1.0.0.14 · released 1 January 2027

- **New:** songs: SONG chooses one of 16 and AUTO SCROLL plays it. To write one, light PATTERN, AUTO SCROLL and RECORD, then press a step key for each pattern; LENGTH and DATA set how often it plays. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Improved:** the claves ring half as long, and the snare's rattle a quarter longer, as on two real 808s. (65)
- **Improved:** AUTO FILL works in bank B from the start: it plays bank A's fill until you write one of your own in B-13 to B-16. (56)

### v1.0.0.9 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** a pattern copied on one drum machine can no longer be put into a different one, where its rows landed on the wrong drums. It still copies between two of the same machine.
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.6 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.4 · released 28 December 2026

- **Improved:** the hand clap's last clap rings on as long as the original's.

### v1.0.0.3 · released 27 December 2026

First version.

- **New:** a drum machine after the Behringer RD-8 and the 1980 Roland TR-808, with sixteen drums made from the original's circuit, no recordings: eleven strips, five of them with a switch to a second instrument.
- **New:** 32 patterns of up to 64 steps that follow the DAW, with accents, swing, flams, repeated steps, steps left to chance, a length for every drum and live recording. Twelve beats and four fills are already in.
- **New:** mute, solo, step and note repeats, drum fills, a wave designer and a filter.
- **New:** the front panel of the modern remake.

## Omega RD-9

### Next release · In testing

Nothing yet.

### v1.0.0.23 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the red number shows the DAW's tempo while the device follows the DAW. (91)

### v1.0.0.20 · released 1 January 2027

- **New:** songs: SONG chooses one of 16 and AUTO SCROLL plays it. To write one, light PATTERN, AUTO SCROLL and RECORD, then press a step key for each pattern; LENGTH and DATA set how often it plays. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Improved:** the toms end as the original's do: with DECAY down they no longer keep a faint tail. (57)
- **Improved:** AUTO FILL works in bank B from the start: it plays bank A's fill until you write one of your own in B-13 to B-16. (57)

### v1.0.0.13 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** a pattern copied on one drum machine can no longer be put into a different one, where its rows landed on the wrong drums. It still copies between two of the same machine.
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.10 · released 28 December 2026

- **Improved:** the bass drum, snare, rim shot, clap, hats and cymbals were compared with recordings of the original and put right: they now fall, ring and die away as it does.
- **Improved:** every voice again, this time held to recordings moment by moment. The bass drum, snare and toms were far too bright and stopped dead; they now fade as the original's do. The hi-hats, crash and ride are new recordings, still our own; the claps come at the original's spacing and the rim shot has its crack back.
- **Improved:** the hats, crash and ride are recordings of real cymbals now, played in 6 bits as the original plays its own.
- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Improved:** every drum was measured against recordings of the original at each knob position and matched to them: pitch, length, brightness and how far the DECAY and TUNE knobs reach.

### v1.0.0.3 · released 27 December 2026

First version.

- **New:** a drum machine after the Behringer RD-9 and the 1983 Roland TR-909: bass drum, snare, three toms, rim shot and clap made from the original's circuit, and hi-hats, crash and ride of our own making, played in 6 bits as the original plays its own.
- **New:** 32 patterns of up to 64 steps that follow the DAW, with flams, repeated steps, steps left to chance, a length for every drum and live recording. Twelve beats and four fills are already in.
- **New:** accents for a whole step, or for one drum: click a step twice.
- **New:** swing that goes both ways, later or earlier.
- **New:** mute, solo, step and note repeats, drum fills, a wave designer and a filter.
- **New:** the front panel of the modern remake.

## Omega Pro-1

### Next release · In testing

Nothing yet.

### v1.0.0.10 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.9 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.6 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Fixed:** noise is as loud in a 96 or 192 kHz project as in a 44.1 or 48 kHz one.

### v1.0.0.4 · released 28 December 2026

First version.

- **New:** a one-voice synth after the Behringer Pro-1 and the 1981 Sequential Circuits Pro-One: two oscillators with hard sync, noise, a filter that whistles, two envelopes, and modulation from three sources to five places.
- **New:** the arpeggiator and the two-bank note sequencer, which can follow the DAW or run on their own clock.
- **New:** all fifteen sockets of the front panel, which also work across Omega Rack.
- **New:** twelve sounds to start from.

## Omega 1601

### Next release · In testing

Nothing yet.

### v1.0.0.12 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.10 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** notes no longer hang on the synth it plays when the DAW changes its sample rate or buffer size while playing. (86)

### v1.0.0.8 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)

### v1.0.0.5 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.2 · released 28 December 2026

First version.

- **New:** a sixteen-step sequencer after the Behringer 1601 and the 1976 ARP 1601, as one row of sixteen or two of eight. It makes no sound: it plays other instruments, by notes from the plugin or by cable in Omega Rack.
- **New:** three gate busses, two quantizers, random order, and a clock of its own, the song's, MIDI's or pulses from a socket.
- **New:** eight sequences to start from.

## Omega BQ-10

### Next release · In testing

Nothing yet.

### v1.0.0.11 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.9 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** notes no longer hang on the synth it plays when the DAW changes its sample rate or buffer size while playing. (86)

### v1.0.0.7 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)

### v1.0.0.4 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.1 · released 28 December 2026

First version.

- **New:** a sequencer of three rows of eight after the Behringer BQ-10 and the 1978 Korg SQ-10, with its eight ways of stepping, portamento, adding and logarithmic amplifiers and trigger circuits. It makes no sound: it plays other instruments, by notes from the plugin or by cable in Omega Rack.
- **New:** it follows the song, also when a cable makes the pattern shorter.
- **New:** eight sequences to start from.

## Omega SY-1

### Next release · In testing

Nothing yet.

### v1.0.0.8 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.7 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)

### v1.0.0.4 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.2 · released 28 December 2026

- **New:** a two-channel percussion synthesizer after the Behringer Syncussion SY-1 and the 1979 Pearl Syncussion, held against recordings of the original: falling toms, zaps, bells, noise and random notes, in the original's six oscillator modes.
- **New:** play it as drums (C1 strikes channel 1, D1 channel 2) or, with MIDI NOTES at PITCH, as a tuned instrument with a MIDI channel for each half.
- **New:** all eight sockets of the front panel, which also work across Omega Rack: a gate at TRIG strikes a channel, and SENSE sets how small a signal will.

## Omega RS-9

### Next release · In testing

Nothing yet.

### v1.0.0.14 · released 2 January 2027

- **Improved:** the red number shows the DAW's tempo while the device follows the DAW. (91)

### v1.0.0.11 · released 1 January 2027

- **New:** songs: SONG chooses one of 16 and AUTO SCROLL plays it. To write one, light PATTERN, AUTO SCROLL and RECORD, then press a step key for each pattern; LENGTH and DATA set how often it plays. (40)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** notes no longer hang on the synth it plays when the DAW changes its sample rate or buffer size while playing. (86)
- **Improved:** AUTOFILL works in bank B from the start: it plays bank A's fill until you write one of your own in B-13 to B-16.

### v1.0.0.6 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** a pattern copied on one drum machine can no longer be put into a different one, where its rows landed on the wrong drums. It still copies between two of the same machine.
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)

### v1.0.0.3 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.1 · released 28 December 2026

- **New:** the RD-9's sequencer on its own, after the Behringer RS-9: ten tracks with up to 64 steps, accents, probability, flams, repeats, tracks of their own length, fills and 32 patterns. It makes no sound: it plays other instruments, by notes from the plugin or by cable in Omega Rack.
- **New:** 24 sockets: a trigger and an accent for each track, sync in and out, reset, and a control voltage that is recorded into the pattern as you turn LEVEL.
- **New:** MAP chooses each track's note. They start as the usual drum notes, so most drum machines answer at once.

## Omega MonoPoly

### Next release · In testing

Nothing yet.

### v1.0.0.8 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.7 · released 31 December 2026

- **Improved:** the panel is tidier: no lettering touches a control, a line or other lettering. (71)
- **Fixed:** after a MIDI stop the arpeggiator stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)

### v1.0.0.4 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.
- **Fixed:** noise is as loud in a 96 or 192 kHz project as in a 44.1 or 48 kHz one.

### v1.0.0.2 · released 28 December 2026

- **New:** a four-oscillator synthesizer after the Behringer MonoPoly: all four oscillators on one key, shared out among up to four, or taking turns; sync and cross-modulation between them; chord memory; and an arpeggiator that gives each note to the next oscillator. Twelve presets.

## Omega MC-202

### Next release · In testing

Nothing yet.

### v1.0.0.6 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.4 · released 1 January 2027

- **New:** a one-voice synthesizer with a two-channel sequencer, after the Roland MC-202 MicroComposer: its bright, ringing filter, notes typed in one at a time by pitch, step and gate, played in or tapped, with slides and accents, and 11 sounds to start from. (88)

## Omega Drumtraks

### Next release · In testing

Nothing yet.

### v1.0.0.4 · released 2 January 2027

- **New:** a drum machine of thirteen recorded sounds, after the Sequential Circuits Drumtraks Model 400 of 1983: each drum with its own volume and tuning, patterns recorded as you play them, with swing and error correct, and 99 patterns and 99 songs. It starts with 16 patterns, a song and 6 sounds of its own. (89)
- **New:** in a DAW each of the six channels can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a channel whose output is off stays in the mix. (91)
- **Improved:** point at the word TEMPO to see the DAW's tempo while the device follows the DAW. (91)

## Omega SP-12

### Next release · In testing

Nothing yet.

### v1.0.0.4 · released 2 January 2027

- **New:** a 12-bit sampling drum machine, after the E-mu Systems SP-12 of 1985: 24 sounds of its own and room for eight of yours, which you sample through its input or load from a file. Each sound has its own level, tuning or decay and channel, and each of the eight channels its own filter, or none. Record segments as you play them, with swing and auto correct, and build songs from them with repeats, tempo changes and eight mixes. It starts with 16 segments, a song and 6 kits. (90)
- **New:** in a DAW each of the eight channels can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a channel whose output is off stays in the mix. (91)

## Omega TB-303

### Next release · In testing

Nothing yet.

### v1.0.0.12 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.10 · released 1 January 2027

- **New:** five old stickers on the front.
- **Improved:** tracks are written and checked as on the original: WRITE / NEXT steps through the bars and changes only those you choose something for, and FUNCTION shows the bar's number on the lamps. (79)
- **New:** play a track from any bar, and mark a bar with BACK to go back to it with D.S. while the track plays. (79)
- **Fixed:** turning the group selector while a pattern plays no longer changes it in the middle; the other group comes in when the pattern ends. (79)
- **Fixed:** a pattern moved to another key no longer takes the next pattern with it. (79)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.5 · released 31 December 2026

- **New:** the bass line synthesizer of 1981, after the Roland TB-303: a voice worked out from the original's own circuit, accents that climb, slides, its sequencer, and a case with forty years of wear on it.
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)
- **Fixed:** a bar's transposing, written into a song, stays with that bar and no longer runs on into the next. (79)

## Omega TD-3

### Next release · In testing

Nothing yet.

### v1.0.0.14 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.12 · released 1 January 2027

- **Improved:** tracks are written and checked as on the original: WRITE / NEXT steps through the bars and changes only those you choose something for, and FUNCTION shows the bar's number on the lamps. (79)
- **New:** play a track from any bar, and mark a bar with BACK to go back to it with D.S. while the track plays. (79)
- **Fixed:** turning the group selector while a pattern plays no longer changes it in the middle; the other group comes in when the pattern ends. (79)
- **Fixed:** a pattern moved to another key no longer takes the next pattern with it. (79)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.10 · released 31 December 2026

- **Improved:** it now plays the voice worked out from the original TB-303's circuit: accents bite harder and climb in a row, notes start sharper, and the filter moves as the original's does. The factory sounds are levelled for it. (79)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)
- **Fixed:** a bar's transposing, written into a song, stays with that bar and no longer runs on into the next. (79)

### v1.0.0.6 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.4 · released 28 December 2026

- **New:** a bass line synthesizer after the Behringer TD-3: one oscillator into a filter that rings, accents that build on each other, slides, and a distortion pedal.
- **New:** its own sequencer with 64 patterns, chains and 7 tracks, written with the panel's keys as on the original. It follows the DAW's tempo and place.
- **New:** five sockets: filter in, sync in, and pitch, gate and phones out.

## Omega TD-3-MO

### Next release · In testing

Nothing yet.

### v1.0.0.14 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.12 · released 1 January 2027

- **Improved:** tracks are written and checked as on the original: WRITE / NEXT steps through the bars and changes only those you choose something for, and FUNCTION shows the bar's number on the lamps. (79)
- **New:** play a track from any bar, and mark a bar with BACK to go back to it with D.S. while the track plays. (79)
- **Fixed:** turning the group selector while a pattern plays no longer changes it in the middle; the other group comes in when the pattern ends. (79)
- **Fixed:** a pattern moved to another key no longer takes the next pattern with it. (79)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.10 · released 31 December 2026

- **Improved:** it now plays the voice worked out from the original TB-303's circuit: accents bite harder and climb in a row, notes start sharper, and the filter moves as the original's does. All its extra knobs and switches work on it, and the factory sounds are levelled for it. (79)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)
- **Fixed:** a bar's transposing, written into a song, stays with that bar and no longer runs on into the next. (79)

### v1.0.0.6 · released 28 December 2026

- **Improved:** the preset browser and the version text sit in a bar of their own above the panel, in the same place on every Omega device, and no longer cover any of the panel.

### v1.0.0.4 · released 28 December 2026

- **New:** the TD-3 with a sub oscillator, separate decays for ordinary and accented notes, longer slides, softer attacks, filter tracking and shaking, overdrive, three accent sweeps and a muffler.
- **New:** thirteen sockets, so other instruments can play its notes, accents and slides.

## Omega Grind

### Next release · In testing

Nothing yet.

### v1.0.0.11 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)
- **Fixed:** presets are equally loud when the device's own sequence plays; some were louder. (53)

### v1.0.0.8 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.7 · released 31 December 2026

- **New:** a synth voice with 28 ways of making its sound, from classic waves to speech, strings and drums, through a ladder filter, with a sequencer and an arpeggiator. (72)
- **Fixed:** choosing a factory sound changes the sound only: the patterns you have written stay. Init still clears everything. (79)
- **Fixed:** Init brings back the starting line; chosen before the first note it left every pattern empty. (79)

## Omega Volca Sample

### Next release · In testing

Nothing yet.

### v1.0.0.10 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.8 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.7 · released 31 December 2026

- **New:** a ten-part sample player with the grainy sound of its old converter, a hundred sounds of its own, room for yours, and knob movements recorded into the pattern. (73)
- **New:** sequences of up to 64 steps, with knob movements recorded over all of them. LENGTH, DOUBLE and the page keys are under the sixteen keys. (77)

## Omega Volca Beats

### Next release · In testing

Nothing yet.

### v1.0.0.8 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.6 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.5 · released 31 December 2026

- **New:** a ten-part drum machine with a stutter for every part, from a drum roll to an echo, and sequences of up to 64 steps that remember how you turn it. (76)

## Omega Volca Bass

### Next release · In testing

Nothing yet.

### v1.0.0.8 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.6 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.5 · released 31 December 2026

- **New:** a bass machine with three oscillators: one fat line together or three of their own, a rubbery diode filter, and sequences of up to 64 steps that remember eleven of the knobs. (76)

## Omega Volca Nubass

### Next release · In testing

Nothing yet.

### v1.0.0.8 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.6 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.5 · released 31 December 2026

- **New:** a bass machine with a glowing valve: an oscillator and a sub through a vacuum tube, a squelchy filter, an overdrive, and sequences of up to 64 steps that remember eleven of the knobs. (76)

## Omega Volca Keys

### Next release · In testing

Nothing yet.

### v1.0.0.9 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)
- **Fixed:** presets are equally loud when the device's own sequence plays; some were louder. (53)

### v1.0.0.6 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.5 · released 31 December 2026

- **New:** a synth of three oscillators for chords or one fat line, a ring modulator, an echo that can follow the tempo, and sequences of up to 64 steps that remember thirteen of the knobs. Right-click keys to hold a chord down. (76)

## Omega Volca FM

### Next release · In testing

Nothing yet.

### v1.0.0.9 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.7 · released 1 January 2027

- **Fixed:** FUNC and then SAVE opens EXPORT, as a right-click on SAVE does. (76)
- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.5 · released 31 December 2026

- **New:** the Omega Volca FM, a digital FM synth of six voices. It comes with 32 sounds of its own, loads and saves DX7 sound files, and has an arpeggiator, a chorus, a reverb and sequences of up to 64 steps that remember every turn of the knobs. (76)

## Omega Volca Kick

### Next release · In testing

Nothing yet.

### v1.0.0.8 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)
- **Fixed:** presets are equally loud when the device's own sequence plays; some were louder. (53)

### v1.0.0.5 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.4 · released 31 December 2026

- **New:** the Omega Volca Kick, a kick drum and bass machine. A filter that sings by itself falls onto each note, with a click, a drive, rolls, and TOUCH FX: hold a key for a roll, a loop, an octave or silence. Its sequences have up to 64 steps that remember every turn of the knobs. (76)

## Omega Volca Drum

### Next release · In testing

Nothing yet.

### v1.0.0.8 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.6 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.5 · released 31 December 2026

- **New:** the Omega Volca Drum, six digital drums built from tones and noise. Each has two layers, a bit crusher, a wave folder and an overdrive, and they ring together through a tube or a string. Steps can be left to chance, cut in slices or stressed, and each drum can go round by itself. Its sequences have up to 64 steps that remember every turn of the clear knobs. (76)

## Omega Volca Modular

### Next release · In testing

Nothing yet.

### v1.0.0.10 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)
- **Fixed:** presets are equally loud when the device's own sequence plays; some were louder. (53)

### v1.0.0.7 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)

### v1.0.0.6 · released 31 December 2026

- **New:** the Omega Volca Modular, a small modular synth. One oscillator bends the other's pitch and a wave folder makes it brighter; two envelopes open two low-pass gates; and there is a sample and hold, a mixer and a small room. It plays with no cables in, and its fifty pins let you join anything to anything. The keys can hold a scale, every note can be tuned, and its sequences of up to 64 steps can go back and forth or wander. (76)

## Omega Boom Chick

### Next release · In testing

Nothing yet.

### v1.0.0.11 · released 2 January 2027

- **New:** in a DAW each sound can have an output of its own, for its own effects and mixing. Click OUTPUTS above the panel to change MIX to SEPARATE, and switch on the outputs you want in the DAW; a sound whose output is off stays in the mix. (91)
- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.8 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** notes no longer hang on the synth it plays when the DAW changes its sample rate or buffer size while playing. (86)

### v1.0.0.6 · released 31 December 2026

- **New:** an analogue-style drum machine with six drums, a 64-step sequencer with chance and repeats, and beats it makes up for you. (74)

## Omega SQ-1

### Next release · In testing

Nothing yet.

### v1.0.0.11 · released 2 January 2027

- **Improved:** the tempo knob shows the DAW's tempo while the device follows the DAW; turning it does nothing until it goes by its own tempo again. (91)

### v1.0.0.9 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** notes no longer hang on the synth it plays when the DAW changes its sample rate or buffer size while playing. (86)

### v1.0.0.7 · released 31 December 2026

- **New:** a small two-row, eight-step sequencer with eight ways through its steps, slides and scales of your own. It makes no sound itself: it plays your other instruments. (75)

## Omega OXI ONE MKII

### Next release · In testing

Nothing yet.

### v1.0.0.12 · released 1 January 2027

- **Fixed:** led by a MIDI clock from outside, it plays on the beat; everything came one 24th of a beat late, about 20 ms at 120 BPM. (88)

### v1.0.0.11 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** notes no longer hang on the synth it plays when the DAW changes its sample rate or buffer size while playing. (86)

### v1.0.0.9 · released 31 December 2026

- **New:** the Omega OXI ONE MKII, eight sequencers on a grid of 128 pads, after the OXI ONE MKII. Each plays single notes, several at once, chords by name, eight lines of drums, tunes it makes up itself, four tracks whose notes, lengths and chances all go round separately, a rhythm that moves a tune on one note at a time, notes that each last as long as you say, or a MIDI file. Patterns are up to 128 steps long and run forwards, backwards or wandering. Every step has its own velocity, length, repeats, chance and conditions, and can climb a little each time it plays. Sixteen patterns for each sequencer, recording from the pads or your keyboard, undo and redo, and eight voltage and eight gate sockets on its back edge. It makes no sound: it plays your other instruments over MIDI, or through cables in the rack. Arpeggiators, rolls, pattern generators and made-up drums are there, and one sequencer can take its notes from another's chords. Each sequencer has eight lanes of modulation and two LFOs, which move the sequencer itself or your other instruments. Four songs, loops, grooves, a page for performing and snapshots to come back to. (78)

## Omega SQ-64

### Next release · In testing

Nothing yet.

### v1.0.0.7 · released 1 January 2027

- **Fixed:** led by a MIDI clock from outside, it plays on the beat; everything came one 24th of a beat late, about 20 ms at 120 BPM. (88)

### v1.0.0.6 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Fixed:** notes no longer hang on the synth it plays when the DAW changes its sample rate or buffer size while playing. (86)
- **Fixed:** a key held while the scale or pattern changes ends its own note when you let go. (86)

### v1.0.0.4 · released 31 December 2026

- **New:** the Omega SQ-64, a sequencer of three melody tracks and sixteen drum tracks on 64 pads, after the Korg SQ-64. A melody step holds up to eight notes, played together, one by one or as an arpeggio; each track has sixteen patterns of up to 64 steps, forwards, backwards, there and back or by luck, at its own speed and length. Steps can be tied, slid, cut into slices, moved early or late, and played only now and then. Loop any few steps while it plays, chain patterns, and keep 64 projects. It makes no sound: it plays other instruments by notes or, in the Rack, by cable. (83)

## Omega Rack

### Next release · In testing

Nothing yet.

### v1.0.0.178 · released 2 January 2027

- **New:** holds the Omega Drumtraks. (89)
- **New:** holds the Omega SP-12. Its own sounds are loaded from files there; sampling through its input is for the plugin and the Standalone. (90)

### v1.0.0.173 · released 1 January 2027

- **New:** holds the Omega MC-202. (88)
- **Fixed:** the OXI ONE MKII and the SQ-64 play on the beat when a MIDI clock leads. (88)

### v1.0.0.169 · released 1 January 2027

- **Fixed:** deleting a preset no longer loads Init over the sound and patterns you are using. (84)
- **Improved:** in the RD-8, the RD-9 and the RS-9, the fill key works in bank B from the start: it plays bank A's fill until you write one of your own there.

### v1.0.0.167 · released 31 December 2026

- **New:** eight sounds, each with its own mixer channel, and up to eight sequencers beside them that take none. Racks you saved before open as they were, with their sequencers in the new places. (70)
- **New:** the Omega TB-303, Omega Grind, Omega Volca Sample, Omega Volca Beats, Omega Volca Bass, Omega Volca Nubass, Omega Volca Keys, Omega Volca FM, Omega Volca Kick, Omega Volca Drum, Omega Volca Modular, Omega Boom Chick, Omega SQ-1, Omega OXI ONE MKII and Omega SQ-64 can go in a slot. (72, 73, 74, 75, 76, 78, 83)
- **New:** sounds sent over MIDI, such as a DX7 file for the Volca FM or samples for the Volca Sample, reach the instruments in the rack. (76)
- **Fixed:** after a MIDI stop it stays stopped, whether the sender's clock runs on or falls silent, until the next start or continue. (75)
- **Improved:** an instrument that tells MIDI channels apart, such as the SY-1, now plays the same in every slot: the slot's channel counts as channel 1. Set the slot to All to send it several channels. (75)

### v1.0.0.144 · released 28 December 2026

- **Improved:** the Mini Pops 7 is listed under its own name.

### v1.0.0.143 · released 28 December 2026

- **New:** one tempo and one PLAY / STOP for the whole rack, at the top left, with TAP beside them. In the Standalone every device now starts together and keeps the same tempo, and the mixer's delay can be in time with them; the Space bar plays and stops. In a DAW they follow the DAW, and STOP stops every device until you press PLAY.
- **New:** a mixer page: click MIXER at the top left, or press Ctrl and M. It has a fader and a level meter for every channel, and three effects to send them to: modulation (chorus, flanger, phaser or echo), a delay that follows the tempo, and a reverb (room, hall, plate or spring).
- **New:** an insert effect on every mixer channel, and two on the master. Choose from fourteen: EQ, compressor, gate, overdrive, tape, wavefolder, bit crusher, tremolo, ring modulator, frequency shifter, comb, vowel, filter, and a limiter for the master.
- **New:** CEILING on the mixer page stops loud peaks going over. It is off until you switch it on.
- **New:** the Pro-1 synth can be loaded into any slot.
- **New:** the 1601 and BQ-10 sequencers can be loaded into any slot, and play the instruments beside them by notes or by cable.
- **New:** the SY-1 percussion synthesizer can be loaded into any slot.
- **New:** the MonoPoly synthesizer can be loaded into any slot.
- **New:** the TD-3 and TD-3-MO bass line synthesizers can be loaded into any slot.
- **Fixed:** following a MIDI clock, the sequenced instruments missed the second step after a silence.
- **New:** the RS-9 rhythm sequencer can be loaded into any slot. Cable its triggers to the SDS-3 or the SY-1 to play them.
- **Improved:** an empty slot has one button, CHOOSE A DEVICE, which opens a list of every device in three groups: drum machines, synths and sequencers. Before, the buttons no longer all fitted. CHANGE opens the same list.
- **Improved:** each device's preset browser is on its slot's rail, always in the same place, and no longer covers any of the panel.
- **Fixed:** on a folded slot the cables of some devices were drawn over the MIDI, CHANGE and REMOVE buttons.

### v1.0.0.127 · released 27 December 2026

- **New:** the Mini Pops 7 rhythm box can be loaded into any slot.
- **New:** the LmDrum drum machine can be loaded into any slot, and plays there in stereo.
- **New:** the BMX drum machine can be loaded into any slot, and plays there in stereo.
- **New:** the RD-78 rhythm box can be loaded into any slot.
- **New:** the RD-6 drum machine can be loaded into any slot.
- **New:** the RD-8 drum machine can be loaded into any slot.
- **New:** the RD-9 drum machine can be loaded into any slot.
- **Improved:** every instrument plays when the DAW plays. A rack, or an instrument put into one, that is loaded into a running song comes in at once, in time and at the right place in its pattern. The standalone app opens stopped.

### v1.0.0.50 · released 26 December 2026

- **New:** up to four patch cables can go into one input, and their signals add together, held within a safe limit. Before, a second cable replaced the first.
- **Fixed:** closing the window, or removing the plugin, while a menu is open no longer crashes it. In Bitwig one such crash stopped every plugin running beside it.
- **Fixed:** switching the plugin off in the host fades the sound out and back in instead of cutting it, and no note is left hanging when it comes back. (50)
- **Fixed:** a project saved again and again keeps every knob exactly where it was; a few could change in their last decimal place at each save. (50)
- **Fixed:** the Subharmonicon and Labyrinth fixes above apply in the rack too. (50)

### v1.0.0.31 · released 24 December 2026

- **Fixed:** the instruments' filter, click and knob fixes listed under each of them apply in the rack too. (31, 32, 33)
- **Fixed:** the thump and hanging-note fixes listed under each instrument apply in the rack too. (34, 35)
- **Fixed:** removing or swapping an instrument while it plays no longer clicks. (36)
- **Improved:** the panel looks like the real thing: metal, wood, gloss knobs and satin black paint, with light and shadow. (38)

### v0.1.11 · released 23 December 2026

First release.

- **New:** Omega Rack, as a plugin (VST3, CLAP) and a Standalone app: up to eight Omega instruments in one window, patched together with cables, and a mixer with level, pan, mute and solo for each.
- **New:** the rack shows the instruments you have loaded and one ADD DEVICE row to add another.
- **New:** in the plugin, eight extra outputs and an OWN OUT button on each mixer channel: on, that channel plays on its own output (its own track in the DAW) instead of the main mix, never both.
