$ErrorActionPreference = "Stop"
# Builds "Omega Rack User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/rack/create_manual.ps1
$word = New-Object -ComObject Word.Application
$word.Visible = $false
$doc = $word.Documents.Add()
$doc.PageSetup.TopMargin    = $word.InchesToPoints(1.0)
$doc.PageSetup.BottomMargin = $word.InchesToPoints(1.0)
$doc.PageSetup.LeftMargin   = $word.InchesToPoints(1.25)
$doc.PageSetup.RightMargin  = $word.InchesToPoints(1.25)

$sel = $word.Selection

function H1($t)  { $sel.Style = $doc.Styles("Heading 1");  $sel.TypeText($t); $sel.TypeParagraph() }
function H2($t)  { $sel.Style = $doc.Styles("Heading 2");  $sel.TypeText($t); $sel.TypeParagraph() }
function H3($t)  { $sel.Style = $doc.Styles("Heading 3");  $sel.TypeText($t); $sel.TypeParagraph() }
function P($t)   { $sel.Style = $doc.Styles("Normal");      $sel.TypeText($t); $sel.TypeParagraph() }
function Br()    { $sel.InsertBreak(7) }   # wdPageBreak
function Bullet($t) { $sel.Style = $doc.Styles("List Bullet"); $sel.TypeText($t); $sel.TypeParagraph() }

# Screenshot: when an image file is given and exists in the images folder next to this script, it is
# inserted (full text width) with its caption underneath. Otherwise an italic, centred placeholder
# is written, distinct so it can be located via Find ("[Screenshot:") and replaced by artwork later.
function Pic($caption, $image = "") {
    $path = ""
    if ($image) { $path = Join-Path $PSScriptRoot ("images\" + $image) }
    $sel.Style = $doc.Styles("Normal")
    $sel.ParagraphFormat.Alignment = 1   # wdAlignParagraphCenter
    if ($path -and (Test-Path $path)) {
        $shape = $sel.InlineShapes.AddPicture($path, $false, $true)
        $shape.LockAspectRatio = -1
        if ($shape.Width -gt 432) { $shape.Width = 432 }     # text width in points (6 inches)
        if ($shape.Height -gt 340) { $shape.Height = 340 }   # keep tall crops on the page
        $sel.EndKey(5) | Out-Null   # wdLine: move past the picture
        $sel.TypeParagraph()
        $sel.Font.Italic = $true
        $sel.TypeText($caption)
        $sel.Font.Italic = $false
    } else {
        $sel.Font.Italic = $true
        $sel.TypeText("[Screenshot: $caption]")
        $sel.Font.Italic = $false
    }
    $sel.ParagraphFormat.Alignment = 0   # wdAlignParagraphLeft
    $sel.TypeParagraph()
}

# A compact table the width of the text: small type, a bold heading row that repeats on each page, and no row
# split across two pages. $widths are in points and add up to 432.
function Table($headings, $rows, $widths) {
    $sel.Style = $doc.Styles("Normal")
    $t = $doc.Tables.Add($sel.Range, $rows.Count + 1, $headings.Count)
    $t.Borders.Enable = 1
    $t.AllowAutoFit = $false
    $t.Range.Font.Size = 9
    $t.Range.ParagraphFormat.SpaceAfter = 0
    $t.Range.ParagraphFormat.SpaceBefore = 0
    $t.TopPadding = 2
    $t.BottomPadding = 2
    $t.Rows.AllowBreakAcrossPages = 0
    for ($c = 0; $c -lt $headings.Count; $c++) {
        $t.Columns.Item($c + 1).Width = $widths[$c]
        $t.Cell(1, $c + 1).Range.Text = $headings[$c]
        for ($r = 0; $r -lt $rows.Count; $r++) { $t.Cell($r + 2, $c + 1).Range.Text = $rows[$r][$c] -replace "(?<=\s)-(?=\d)", [string][char]30 }   # 30: a minus that stays with its number
    }
    $t.Rows.Item(1).Range.Font.Bold = 1
    $t.Rows.Item(1).HeadingFormat = -1
    $sel.EndKey(6) | Out-Null   # wdStory: move below the table
    $sel.TypeParagraph()
}

# The rack's own version, major and minor only: the build number changes too often to print.
$versions = Get-Content (Join-Path $PSScriptRoot "..\..\versions.json") -Raw | ConvertFrom-Json
$version = ($versions.rack -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText("Omega Rack")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Eight-Channel Instrument Rack")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by Moog Music, Simmons, Behringer or any other instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "Omega Rack holds up to eight sound sources (drum machines and synths, in any mix) in one window, with up to eight sequencers beside them to play them. You can load the same instrument more than once. Each instrument looks and works exactly as it does in its own plugin, and you can patch cables from one instrument to another, so a sequencer can play a synth, a DFAM can clock a Mother-32 or one instrument can frequency-modulate another."
P "Every drum machine and synth feeds its own mixer channel on the rack's own panel. A mixer page adds faders, level meters and three effects to share between them: modulation, delay and reverb. Each channel can also have an effect of its own, such as a compressor or a filter, and the master can have two. In a DAW you can also send any channel to its own output, so each sound source can have its own track."
P "One play button and one tempo at the top of the window lead every instrument at once, so they start together and stay in time. In a DAW they follow your song."
P "Omega Rack holds Omega instruments only. It cannot load other plugins."

Pic "The Omega Rack window: a 1601 sequencer in slot A, cabled to a MonoPoly in slot 1 (folded), then the ADD DEVICE row and the rack panel at the bottom." "two-instruments.png"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "Omega Rack runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy Omega Rack.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy Omega Rack.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy Omega Rack.exe anywhere and run it."
P "The Standalone has only a main stereo output, to your sound card. Separate outputs per channel (OWN OUT) are in the plugin only."

# -- 3. The Window ---------------------------------------------------------------------
H1 "3. The Window"
P "The window has four parts, top to bottom:"
Bullet "Rack bar: MIXER, which opens the mixer page, at the left end; then the play button, the tempo and TAP; the rack's preset selector in the middle; then the zoom controls, with the version and build at the right end."
Bullet "Slot stack: the loaded instruments, one under another: the sequencers at the top, then the drum machines and synths, then the ADD DEVICE row. Only this part scrolls."
Bullet "Rack panel: the eight OUT jacks and a small mixer. It always stays in view under the slots."
Bullet "Status bar: one line at the foot of the window. Point at any control, jack or button and it says what it is, its value and what a click does."

Pic "The window's four parts: rack bar, slot stack, rack panel and status bar. The status bar, at the foot, is blank until you point at something." "window.png"

H2 "Zoom and Scrolling"
P "Use the controls in the rack bar to size the whole window's content: - makes it smaller, + makes it bigger, and FIT picks the largest size that fills the width and shows one whole instrument. FIT is the default and follows the window as you resize it; zooming by hand leaves FIT until you click it again. Click the readout for a menu of sizes, or scroll the wheel over it to step. The zoom runs from 50% up to the width of the window (at most 200%)."
Bullet "Ctrl and = zooms in, Ctrl and - zooms out, Ctrl and 0 fits."
Bullet "Ctrl and the mouse wheel zooms around the pointer, anywhere in the window."
Bullet "The mouse wheel over a knob or switch turns it. Anywhere else it scrolls the slot stack. Once a scroll has started it keeps scrolling until the wheel has been still for a moment, so a knob passing under the pointer is never turned by accident."
P "The window can be resized freely, from 750 x 600 up to 3000 x 2400. The rack remembers its zoom, scroll position, folded slots, window size and whether the mixer page was open with your project."

# -- 4. Slots --------------------------------------------------------------------------
H1 "4. Slots"
P "The rack has two kinds of slot, eight of each:"
Bullet "Slots 1 to 8 hold the sound sources: drum machines and synths. Each has its own mixer channel and OUT jack with the same number, so slot 3 plays through channel 3."
Bullet "Slots A to H hold the sequencers: 1601, BQ-10, RS-9, SQ-1, OXI ONE MKII and SQ-64. A sequencer makes no sound itself, so it has no mixer channel or OUT jack, and it does not use up one of the eight sound sources."
P "The window shows only the slots that hold an instrument: the sequencers first, from A, then the sound sources, from 1, then one ADD DEVICE row. Empty slots are not shown."
P "In a rack saved before sequencers had slots of their own, the sequencers move to slots A to H when you open it. They keep their settings, cables and MIDI channels. The drum machines and synths stay where they were."

H2 "Adding an Instrument"
P "The ADD DEVICE row has one button, CHOOSE A DEVICE. Click it for a list of every instrument, in three groups:"
Bullet "Drum machines: DFAM, SDS-3, Mini Pops 7, LmDrum, BMX, RD-78, Drumtraks, SP-12, RD-6, RD-8, RD-9, Volca Sample, Volca Beats, Volca Kick, Volca Drum and Boom Chick."
Bullet "Synths: Mother-32, Subharmonicon, Labyrinth, Pro-1, SY-1, MonoPoly, TB-303, TD-3, TD-3-MO, MC-202, Grind, Volca Bass, Volca Nubass, Volca Keys, Volca FM and Volca Modular."
Bullet "Sequencers: 1601, BQ-10, RS-9, SQ-1, OXI ONE MKII and SQ-64."
P "The rack has no sound input, so the SP-12 cannot sample through its input here. Drop sound files on its play keys instead, or load them with its CASSETTE/DISK key."
P "Pick one to load it, at its starting settings, into the first empty slot of its kind, and the window scrolls to it. The status bar confirms it, for example Slot 3: DFAM loaded or Slot A: BQ-10 loaded."
P "Point at CHOOSE A DEVICE and the status bar counts what you have, for example ADD DEVICE: 3 of 8 sound sources, 1 of 8 sequencers. When all eight slots of a kind are full, its part of the list is greyed out and its heading says (all 8 slots full). The ADD DEVICE row goes only when both kinds are full."

Pic "The ADD DEVICE row with its CHOOSE A DEVICE button." "add.png"

H2 "The Slot Rail"
P "Each loaded slot starts with a rail that holds, left to right:"
Bullet "The fold arrow: click to hide the instrument's panel and show only its rail; click again to show it. A folded instrument keeps playing and keeps its cables. While you drag a cable, resting it on a folded slot's rail for a moment opens that slot."
Bullet "The slot's number or letter, and the instrument's name."
Bullet "MIDI: the MIDI channel this slot listens to. Click for a menu of All and 1 to 16, or scroll the wheel over it to step. Slots 1 to 8 start on channels 1 to 8, and sequencer slots A to H on channels 9 to 16."
Bullet "CHANGE: puts a different instrument in this slot. The list offers only what can go there: drum machines and synths in slots 1 to 8, sequencers in slots A to H. The current instrument is ticked."
Bullet "REMOVE: empties the slot. The status bar then says, for example, Slot 3 emptied."
Bullet "The preset selector: chooses and saves presets for this instrument only. It is hidden while the slot is folded. See Presets and Saving."
P "CHANGE and REMOVE always ask first, because the instrument's settings and its cables to other slots are lost. Save a preset for that instrument first if you want to keep its settings. Adding an instrument does not ask, since nothing is lost."

Pic "A slot rail: fold arrow, slot number (a letter for a sequencer), name, MIDI, CHANGE, REMOVE and the preset selector." "rail.png"

H2 "The Instruments' Own Panels"
P "Each panel in the rack is the instrument's own panel, with its preset selector on the rail above it. Its knobs, switches, sequencer and patch bay work exactly as in the instrument's own plugin, and its presets are the same ones: a preset saved in the rack can be loaded in the instrument's own plugin, and the other way round."

# -- 5. Patch Cables -------------------------------------------------------------------
H1 "5. Patch Cables"
P "Patch cables work the same inside one instrument and between two. Drag from a jack on one panel to a jack on any other panel. If the other slot is scrolled out of view, drag towards the top or bottom of the stack and it scrolls. A cable to a slot out of view runs off the edge towards it; a cable to a folded slot ends on its rail."
Bullet "A cable always joins an output to an input. Dropping a plug on the wrong kind of jack does nothing: a new cable is not made, and a cable you moved goes back where it was. The status bar says why, for example Can't patch into an output: drop it on an input."
Bullet "An input takes up to four cables, and their signals add together; an output can feed any number of inputs. The total is held within a safe limit (12 volts), so stacking loud signals rounds them off instead of overloading. Drag the plug under the pointer to move one of them, or click the input and untick a source to take it out."
Bullet "To take the same signal to another input, Ctrl-drag from a patched input. The new cable is stacked on that input's plug and reads the same output."
Bullet "To move a cable, drag its plug. Ctrl-drag an output's plug to move that cable. Drop a plug away from any jack to unplug it."
Bullet "Right-click an output to see, recolour or unplug the cables it feeds."
P "While you drag, the status bar says what a drop on the jack under the pointer will do."
P "Every instrument in the rack runs in step with the others. A cable between two instruments arrives a tiny fraction of a millisecond late, whatever slots they are in, so audio-rate patching and feedback loops between instruments work, and an instrument sounds the same in any slot."

Pic "A cable from the DFAM's trigger output to an input on the Mother-32 below it." "cable.png"

H2 "Playing a Synth from a Sequencer"
P "A few instruments, such as the MonoPoly, SY-1 and SDS-3, have no sequencer of their own. Play them with MIDI notes, or add a sequencer and patch its outputs to them. For a tune, a synth needs two cables: one for the pitch (CV) and one that says when to play (a gate or trigger)."
Bullet "Add a MonoPoly and a 1601. The 1601 appears above it, in a sequencer slot."
Bullet "Drag from QUANTIZED OUTPUT A on the 1601 to CV IN on the MonoPoly. This carries the pitch."
Bullet "Drag from GATE BUS 1 on the 1601 to TRIG IN on the MonoPoly. This plays each note."
Bullet "Click the play button on the rack bar, or press play in your DAW. The MonoPoly plays the 1601's steps; move the 1601's sliders to change the tune."
P "For drums, one cable per sound is enough: for example, from TRIG 1 to 4 on the RS-9 to MIC 1 IN to MIC 4 IN on the SDS-3."
P "Use cables for this, not MIDI: inside the rack, the MIDI notes a sequencer sends in its own plugin do not reach the other slots."

Pic "A 1601 in slot A playing a MonoPoly in slot 1, with one cable for pitch and one for the gate." "sequencer.png"

# -- 6. The Rack Panel and Mixer -----------------------------------------------------------
H1 "6. The Rack Panel and Mixer"
P "The rack panel at the bottom has eight channel strips, one for each of slots 1 to 8, and a master level. Sequencers have no strip, because they make no sound. The panel is for quick changes while you patch; the same channels have faders, meters and effects on the mixer page (see The Mixer Page). Under each strip the panel prints the name of the instrument in that slot (a dash when the slot is empty). Every mixer control can be automated from your DAW."

Pic "The rack panel: eight channel strips, the master level and the title, OMEGA RACK, EIGHT-CHANNEL INSTRUMENT RACK." "panel.png"

H2 "A Channel Strip"
P "Each strip has two columns. On the left: the OUT jack, LEVEL and MUTE. On the right: OWN OUT (plugin only), PAN and SOLO."
Bullet "OUT n (jack): what the channel plays. With no cable, it plays slot n's main output, the same sound the instrument's own plugin would give. Patch any output into it to play that instead."
Bullet "LEVEL: the channel's volume, from -inf dB (silent) up to +6 dB. Default 0 dB."
Bullet "PAN: places the channel in the stereo field, from L100 (full left) through C (centre) to R100 (full right). Default C."
Bullet "MUTE: silences the channel. Default off."
Bullet "SOLO: while any channel's SOLO is on, you hear only the soloed channels and the effects on the mixer page. Default off."
Bullet "OWN OUT: sends the channel to its own output instead of the main out. See Separate Outputs below. Plugin only; it is not shown in the Standalone."

H2 "Master"
P "MASTER LEVEL sets the volume of the main stereo out, from -inf dB up to +6 dB. Default 0 dB. It does not affect channels playing on their own outputs."

H2 "Separate Outputs (OWN OUT)"
P "In the plugin, Omega Rack has a main stereo output and eight extra (aux) outputs, one per channel. A channel plays in the main out or on its own output, never both. Any effects you send it to on the mixer page are always heard in the main out."
Bullet "OWN OUT off (the default): the channel plays in the main out, and its own output is silent."
Bullet "OWN OUT on: the channel leaves the main out and plays only on its own output. It still follows its LEVEL, PAN, MUTE and SOLO, but not MASTER LEVEL or CEILING. If your DAW gives that output as mono, it takes the level but not the pan."
Bullet "If that output is switched off in your DAW, the channel stays in the main out whatever OWN OUT says, so it never goes silent. The status bar tells you, for example Channel 3 Own Out: On, but output 3 is off in the host, so channel 3 plays in the main out."
P "Switching OWN OUT fades over 20 milliseconds, so it never clicks, even while playing. It can be automated as Channel n Own Out."
P "The extra outputs are off by default, so a single Omega Rack on one track behaves like any other instrument."
H3 "Example: Each Instrument on Its Own Track in Bitwig"
Bullet "Load Omega Rack on an instrument track and add your instruments."
Bullet "In Bitwig, turn on the plugin's extra outputs, so each one gets its own track or chain."
Bullet "Switch OWN OUT on for each channel you want on its own track. Channels left off stay in the main out on the rack's own track."

# To add once captured in Bitwig: Pic "OWN OUT switched on for channels 1 and 2, with their own tracks in Bitwig."

# -- 7. The Mixer Page ---------------------------------------------------------------------
H1 "7. The Mixer Page"
P "The mixer page is a full-size mixer for the rack: a fader and a level meter for every channel, and three effects that the channels can share: MOD, DELAY and REVERB. Each channel also has a place for an effect of its own, called an insert, and the master has two. The rack plays on while you open and close it."

Pic "The mixer page: eight channels, three effect returns and the master, with the inserts near the top and the shared effects along the bottom." "mixer.png"

H2 "Opening and Closing It"
Bullet "Click MIXER at the left end of the rack bar, or press Ctrl and M. MIXER lights up while the page is open."
Bullet "Click MIXER again, or press Ctrl and M or Esc, to go back to your instruments. They are scrolled and folded just as you left them."
P "The page takes the place of the slots, the cables and the rack panel. LEVEL, PAN, MUTE, SOLO and OWN OUT are the same controls as on the rack panel, so a change in one place shows in the other. At FIT the whole page is in view, and a taller window gives longer faders."
P "Drag a fader by its cap; a click elsewhere in its slot does nothing. Double-click a fader or a knob to put it back to its default. The mouse wheel turns the fader or knob it is over, and steps through the MOD types, the delay times and the REVERB types."

H2 "A Channel Strip"
P "There are eight strips, one for each of slots 1 to 8, with the slot number and the instrument's name at the top."
Bullet "INSERT: the channel's own effect. See Inserts below. Default none."
Bullet "MOD, DELAY, REVERB: the sends. Each sets how much of the channel goes to that effect, from -inf dB (off) up to +6 dB. Default off."
Bullet "PAN: from L100 (full left) through C (centre) to R100 (full right). Default C."
Bullet "Fader: the channel's level, from -inf dB (silent) up to +6 dB. Default 0 dB."
Bullet "Meter: how loud the channel is, left and right, after its fader, pan, MUTE and SOLO. See Meters below."
Bullet "MUTE: silences the channel. Default off."
Bullet "SOLO: while any channel's SOLO is on, you hear only the soloed channels and the effect returns. Default off."
Bullet "OWN OUT: sends the channel to its own output instead of the main out. Plugin only. See Separate Outputs."
P "A strip whose slot is empty is drawn faintly, with a dash for its name. Its controls still work, so you can set up a mix before you load anything. If the slot is empty but you have patched a cable into its OUT jack, the strip is drawn normally and is named PATCHED."
P "Some jacks, such as an oscillator's own output, are far louder than an instrument's main output. Pull the fader down before you patch one into an OUT jack."

Pic "Channels 2 to 5, with inserts on channels 2 and 3. Channel 4 has nothing in it, so it is drawn faintly." "mixer-strips.png"

H2 "Inserts"
P "An insert is an effect that a channel's whole sound passes through. Use one to shape a single instrument: an equaliser on a synth, a compressor on a drum machine. To blend one effect with several channels, use the sends instead (see Sends and Returns)."
P "Each channel has one insert, before its fader, PAN and sends, so everything the channel sends on has the effect in it. This includes its own output when OWN OUT is on. The master has two inserts, one after the other. They come after the MASTER fader and before CEILING, and do not affect channels playing on their own outputs."
Bullet "Choosing an effect: click the INSERT button at the top of the strip and pick from the list. The button then shows the effect's name, and its knobs appear below it, set to a good starting point. To take the effect away, pick None."
Bullet "Knobs: point at one and the status bar gives its full name and value, for example Channel 1 Compressor Threshold: -18.0 dB. Double-click a knob to put it back to the effect's starting value."
Bullet "ON: switches the effect off and on without losing its settings, so you can compare the sound with and without it. It comes on when you choose an effect."
P "Choosing another effect replaces the settings of the last one. Changing effects, and switching ON, never clicks. With no effect, or with ON off, the insert leaves the sound exactly as it was. Racks saved before inserts existed open with none."

H3 "The Insert Effects"
P "There are thirteen effects for a channel, and one more, the Limiter, for the master. Three knobs do the same job wherever they appear:"
Bullet "TONE: turn it down for a darker effect. 200 to 20000 Hz, starts at 20000 Hz (fully open)."
Bullet "LEVEL: how loud the effect comes out. -24 to +12 dB, starts at 0 dB (Wavefolder: -6 dB)."
Bullet "MIX: how much of the effect you hear against the untouched sound. 0 to 100%. The table gives where it starts."
P "In the table, the name on the button is in brackets where it differs from the list. Each knob is given with its range and starting value."
$insertEffects = @(
    @("Equaliser (EQ)", "Makes the lows, middle or highs louder or quieter. It does nothing until you turn a knob.", "LOW, below about 200 Hz, MID and HIGH, above about 8000 Hz: -18 to +18 dB, starts at 0. FREQ, where MID works: 200 to 8000 Hz, starts at 1200."),
    @("Compressor", "Turns loud moments down, for a more even or punchier sound.", "THR, the level above which it works: -40 to 0 dB, starts at -18. ATT, how fast it turns down: 0.1 to 100 ms, starts at 10. REL, how fast it lets go: 20 to 2000 ms, starts at 150. GAIN, to make up the loudness: -12 to +24 dB, starts at 0."),
    @("Gate", "Turns the sound down when it is quiet, to cut hum or shorten the tails of drums.", "THR, the level that opens it: -80 to 0 dB, starts at -40. RANGE, how far it turns down: -80 (silence) to 0 dB, starts at -60. ATT, how fast it opens: 0.3 to 50 ms, starts at 1. REL, how fast it closes: 5 to 2000 ms, starts at 150."),
    @("Limiter (master only)", "Makes the mix louder without letting any peak past a level you set.", "GAIN, how hard you push it: 0 to 24 dB, starts at 0. CEIL, the level nothing passes: -24 to 0 dB, starts at -0.3. REL, how fast it lets go: 20 to 2000 ms, starts at 100."),
    @("Overdrive", "Warm, valve-like distortion.", "DRIVE, how much: 0 to 100, starts at 35. BIAS, makes it uneven and warmer: 0 to 100%, starts at 30. TONE. LEVEL."),
    @("Tape", "The thick, rounded sound of a tape machine pushed hard. Loud highs soften first.", "DRIVE, how hard: 0 to 100, starts at 30. BUMP, a lift in the deep bass: 0 to 100%, starts at 30. TONE. LEVEL."),
    @("Wavefolder (FOLDER)", "Folds loud peaks back on themselves, for a bright, metallic edge that changes with loudness.", "DRIVE, how many folds: 0 to 100, starts at 30. TONE. LEVEL. MIX starts at 100."),
    @("Bit Crusher (CRUSHER)", "The gritty sound of an early sampler.", "BITS, fewer are rougher: 1 to 16, starts at 8. RATE, lower is harsher and duller: 200 to 48000 Hz, starts at 12000. TONE. MIX starts at 100."),
    @("Tremolo", "Makes the volume rise and fall.", "RATE, how fast: 0.05 to 20 Hz, starts at 4. DEPTH, how far: 0 to 100%, starts at 60. PHASE, at 180 the sound swings from side to side: 0 to 180 degrees, starts at 0. SHAPE, from a smooth wave to on and off: 0 to 100%, starts at 0."),
    @("Vowel Filter (VOWEL)", "Makes the sound speak, like a talk box.", "VOWEL, moves through ah, eh, ee, oh and oo: 0 to 100%, starts at 0. SIZE, down for a larger mouth and up for a smaller one: -12 to +12 semitones, starts at 0. SHARP, how clear the vowel is: 0 to 100%, starts at 40. MIX starts at 100."),
    @("Filter", "One filter for the whole sound, good for sweeps.", "FREQ, where it cuts: 20 to 20000 Hz, starts at 2000. RESO, an emphasis at that point: 0 to 100%, starts at 20. KIND: low-pass (keeps the lows), band-pass (keeps the middle) or high-pass (keeps the highs), starts at low-pass."),
    @("Ring Modulator (RING MOD)", "Bell-like and robotic tones.", "FREQ, the tone it is multiplied by: 1 to 5000 Hz, starts at 220. MIX starts at 50."),
    @("Frequency Shifter (SHIFTER)", "Moves every part of the sound up or down by the same amount, so notes turn into clangs. A few Hz give a slow, endless sweep.", "SHIFT: -1000 to +1000 Hz, starts at 60. FINE, for small amounts: -20 to +20 Hz, starts at 0. FEEDB, passes the sound round again: 0 to 80%, starts at 0. MIX starts at 50."),
    @("Comb Filter (COMB)", "Makes everything ring at one pitch, like a plucked string or a pipe.", "FREQ, the pitch: 20 to 5000 Hz, starts at 220. FEEDB, how long it rings; below 0% it is hollow and an octave lower: -95 to +95%, starts at 70. DAMP, makes the ringing duller: 0 to 100%, starts at 30. MIX starts at 50.")
)
Table @("Effect", "What it does", "Knobs") $insertEffects @(88, 132, 212)
P "The Limiter is on the master's list only because it makes the sound 1.5 ms late. On one channel, that would put the instrument out of step with the others. On the master it puts the main out that little behind any channels playing on their own outputs."

H2 "Sends and Returns"
P "MOD, DELAY and REVERB are shared by the whole rack. A send knob passes a copy of the channel to an effect, and the effect's sound comes back on a strip of its own, to the right of the channels: MOD RETURN, DELAY RETURN and REVERB RETURN. The channel's own sound carries on as before, so the send sets how much effect you add."
P "Each return has a fader, PAN, a meter and MUTE, with the same ranges and defaults as a channel's. Use a return's MUTE to switch its effect off. A return has no SOLO."
Bullet "A send follows the channel. It is taken after the insert, fader, PAN, MUTE and SOLO, so turning a channel down turns its effects down too."
Bullet "SOLO leaves the returns playing. You hear the soloed channel with its effects. The other channels stop feeding the effects, though echoes and reverb already sounding die away naturally."
Bullet "A channel on its own output still feeds the effects, and they are heard in the main out. With OWN OUT on, the channel itself leaves the main out, but its reverb, echoes or modulation do not go with it. Turn its sends down if you do not want that."
Bullet "One effect can feed another. MOD RETURN has DELAY and REVERB sends, and DELAY RETURN has a REVERB send, so echoes can have reverb. Default off. These sends are taken before the return's own fader and MUTE, so you can mute DELAY RETURN and still hear its echoes in the reverb."
P "All the sends start off, so you hear no effects until you turn one up. A rack saved before the mixer page existed sounds just as it did."

H3 "Example: Reverb on One Synth"
Bullet "Add a synth, for example a MonoPoly, and play it from a MIDI keyboard or a sequencer (see Playing a Synth from a Sequencer). The number on its rail is its mixer channel. Here it is in slot 3."
Bullet "Click MIXER."
Bullet "In the REVERB section at the bottom, click PLATE."
Bullet "On strip 3, turn the REVERB knob up slowly until you hear the reverb, to about -12 dB. The status bar shows the value, and the REVERB RETURN meter moves. The other instruments stay dry."
Bullet "Turn DECAY for a longer or shorter reverb."
Bullet "Use the REVERB RETURN fader to set the level of the whole reverb, and its MUTE to compare the sound with and without it."
P "To put a second instrument in the same space, turn up REVERB on its strip too."

H2 "The Shared Effects"
P "The controls for MOD, DELAY and REVERB run along the bottom of the page. An effect that nothing is sent to uses no processor time."
P "Clicking a different MOD or REVERB type also sets that effect's knobs to a sound typical of the type, so choose the type first and then adjust it. Automating the type from your DAW changes only the type and leaves the knobs alone."

Pic "The shared effects: MOD, DELAY and REVERB." "mixer-effects.png"

H3 "MOD"
P "MOD adds movement. Choose one of four types; the knobs change to suit it. The starting values below are the ones you get when you click the type. Double-click a knob to go back to the starting value for the type you have chosen."
Bullet "CHORUS: slightly late, swaying copies that make a sound thicker and wider. RATE is how fast they sway, DEPTH how far, VOICES how many copies (2 to 4), and SPREAD how different the left and right sides are. Starts at 0.50 Hz, 50%, 2 and 50%."
Bullet "FLANGER: a sweeping, jet-like whoosh. RATE is the speed of the sweep and DEPTH its size. FEEDBACK makes it ring more, from -100% to 100%: 0% is the mildest, and values below 0% sound hollower. Starts at 0.25 Hz, 70% and 50%."
Bullet "PHASER: a softer, swirling sweep. RATE and DEPTH set the speed and size of the sweep. STAGES runs from 2 to 12 in steps of two; more stages give a denser, deeper swirl. FEEDBACK makes it sharper; it does nothing below 0%. Starts at 0.50 Hz, 70%, 6 and 50%."
Bullet "ECHO: a short echo of its own, separate from DELAY. TIME runs from 1 to 500 ms, FEEDBACK sets how many repeats you hear (it does nothing below 0%), and SPREAD makes the right side a little later than the left. Starts at 250 ms, 30% and 0%."
P "RATE runs from 0.01 to 20 Hz; CHORUS and PHASER go no faster than 8 Hz. DEPTH and SPREAD run from 0 to 100%."
P "FLANGER and PHASER make their sweep by mixing with the channel's own sound, so they are weaker in the main out when the channel is on its own output."

H3 "DELAY"
P "DELAY repeats the sound as echoes. The row of buttons sets the time between them, either in notes, in time with the tempo on the rack bar, or in milliseconds. In a DAW, the tempo on the rack bar is the DAW's (see Play, Stop and Tempo)."
Bullet "1/32, 1/16, 1/8, 1/4, 1/2, 1/1: a note length. Default 1/8 with DOTTED on."
Bullet "DOTTED makes the note half as long again, and TRIPLET makes it two thirds as long. Only one can be on. Click the lit one to go back to the plain note. They work from 1/16 to 1/2; elsewhere they are drawn faintly and do nothing."
Bullet "FREE: the TIME knob sets the time, from 1 to 2000 ms. Default 375 ms."
Bullet "PING-PONG: the echoes bounce from left to right and back. Default off."
P "While a note length is chosen, TIME is drawn faintly, because it is used only at FREE. (If your DAW gives no tempo, TIME sets the delay whatever is chosen.) The notes work in the Standalone too, whether the rack is playing or stopped."
Bullet "FEEDBACK: how many repeats you hear, from 0% (one echo) to 98% (they go on for a very long time). Default 45%."
Bullet "SPREAD: makes the right side's echoes later than the left's, by up to a tenth, for a wider sound. 0 to 100%, default 0%."
Bullet "TONE: turn it down to make each repeat duller than the one before. 500 to 20000 Hz, default 20000 Hz (fully open)."
Bullet "DIRT: makes each repeat rougher than the one before. 0 to 100%, default 0%."
P "TONE and DIRT work on the repeats, so the first echo is always clean, and with FEEDBACK at 0% you do not hear them."

H3 "REVERB"
P "REVERB puts the sound in a space. Choose one of four types:"
Bullet "ROOM: small and short. It starts with a DECAY of 0.6 s."
Bullet "HALL: large and long. This is the default, with a DECAY of 2.5 s."
Bullet "PLATE: smooth and dense, good on snares and lead sounds. It starts with a DECAY of 1.8 s."
Bullet "SPRING: the twang of a spring tank, as in a guitar amplifier. It starts with a DECAY of 2.0 s."
P "The knobs are the same for every type. A double-click takes a knob back to where the chosen type starts."
Bullet "SIZE: how big the space is, or how long the spring is. 0 to 100%, default 75%."
Bullet "DECAY: how long the reverb takes to die away. 0.1 to 10 s, default 2.5 s. SPRING keeps within 0.3 to 6 s."
Bullet "PRE-DELAY: the gap before the reverb starts, which helps keep a sound clear. 0 to 100 ms, default 25 ms."
Bullet "DIFFUSION: how strong the early reflections are at the start of the reverb. With SPRING, it sets how much the spring chirps. 0 to 100%, default 80%."
Bullet "DAMP: takes away the high notes, for a darker reverb. 0 to 100%, default 30%."
Bullet "MOD: a slow drift in the reverb, which makes it richer. 0 to 100%, default 15%. It does nothing with SPRING."
Bullet "DIRT: roughens the sound going into the reverb. 0 to 100%, default 0%."

H2 "Meters"
P "Each meter shows the left and right sides, on the same scale as the fader beside it. The lights are green up to -12 dB, amber up to -3 dB and red above that. One light stays at the highest peak for a second and a half, then falls."
P "Point at a meter and the status bar gives the highest peak so far, for example Channel 3 Meter: peak -4.2 dB. Click the meter to clear it and start again. Opening the page also starts every meter afresh."

H2 "Master and CEILING"
P "The MASTER fader is the MASTER LEVEL on the rack panel, from -inf dB up to +6 dB, default 0 dB. The large meter beside it shows the main out just as it leaves the rack."
P "The master's two inserts sit above its fader and meter (see Inserts). Because they come after the fader, moving it changes how hard you drive a Compressor or Limiter there."
P "CEILING stops loud peaks in the main out from going over full scale (0 dB). It leaves the sound alone up to about -2.5 dB and gently rounds off anything louder, so the harder you push it, the more it colours the sound. Default off."
P "The small red lamp beside CEILING lights while it is holding peaks down. A flicker now and then is fine; if the lamp stays lit, turn MASTER down. CEILING does not affect channels playing on their own outputs."

# -- 8. Clock and MIDI -----------------------------------------------------------------
H1 "8. Clock and MIDI"
H2 "Play, Stop and Tempo"
P "The play button, the tempo and TAP are at the left of the rack bar, next to MIXER. They work for every instrument in the rack at once, and they are there on the mixer page too."

Pic "The play button, the tempo and TAP on the rack bar, in the Standalone with the rack stopped." "tempo.png"

H3 "In the Standalone"
P "The rack sets the time for every instrument."
Bullet "Play button: a triangle while the rack is stopped. Click it to start every instrument together, from the beginning. It turns into a lit square; click that to stop them all. The Space bar does the same, unless you are typing. The rack always opens stopped."
Bullet "Tempo: from 30.0 to 300.0 BPM, default 120.0. Drag up or down, or scroll the wheel over it, to change it by 1 BPM at a time; hold Shift for steps of 0.1. Double-click to type a tempo, then press Enter, or Esc to leave it as it was. The tempo is saved with the rack."
Bullet "TAP: click three times or more, in time with the music, to set the tempo. It averages your last eight clicks. If you wait more than three seconds, it starts again."

H3 "In a DAW"
P "The instruments play when your DAW plays, at its tempo and at its place in the song."
Bullet "Play button: a square means the instruments play with the DAW; it is lit while the DAW is playing. Click it to stop every instrument's sequencer while the song goes on. It turns into a triangle; click that to bring them back in time, at the place the song has reached. This is not saved, so a project always opens ready to play."
Bullet "Tempo: shows the DAW's tempo. Change it in the DAW. It shows --- BPM if the DAW gives no tempo."
Bullet "TAP is drawn faintly and does nothing, and the Space bar is left to the DAW."
P "Stopping the rack stops the sequencers. You can still play the instruments from a MIDI keyboard."

H3 "One Instrument on Its Own"
Bullet "An instrument's own RUN or STOP button takes just that instrument out while the others play on. Press it again, or press its START, and it comes back in time. While the rack is stopped, these buttons do not start an instrument on its own."
Bullet "To give an instrument its own tempo, find HOST SYNC, SYNC or USB on its panel: switch HOST SYNC or USB off, or set SYNC to INT. (On the Grind it is SONG SYNC; on the Boom Chick, click EDIT and then key 14; on the SQ-1, click the power button and then key A4, so that it goes dark; on the OXI ONE MKII, click SHIFT, then BACK (CONFIG), and set Sync to Int; on the SQ-64, click GLOBAL until the screen says CLOCK SOURCE, and set SRC to INT; on the TB-303 and the MC-202, click the words SYNC IN at the top until the status bar says it follows the TEMPO knob; on the Drumtraks, click the word TEMPO until the status bar says it follows its own; on the SP-12, click SYNC, 1 and ENTER, then SYNC again; on the Volcas, click the display and untick Follow the DAW's tempo, but on the Volca Keys and Volca Modular click the word SYNC above the sockets.) It then keeps to its own tempo control, but still starts and stops with the rack. In the rack, HOST SYNC and USB mean the rack's tempo, in the Standalone too."
Bullet "You can also clock one instrument's sequencer from another instrument's clock or trigger output with a cable."

H2 "MIDI"
P "The rack has one MIDI input. Each slot plays the notes on its own MIDI channel, set on its rail (see The Slot Rail), or on all channels. To begin with, slots 1 to 8 listen to channels 1 to 8, and sequencer slots A to H to channels 9 to 16. An instrument that tells MIDI channels apart, such as the SY-1, takes the slot's channel as its channel 1; with the slot at All it gets every channel as you send it."
P "If MIDI clock comes in, the instruments follow it instead of the tempo on the rack bar, but only while the rack is switched on with the play button. In the Standalone, start and stop messages from the sender work the play button for you. The tempo on the rack bar does not show the MIDI clock's tempo, and the mixer's DELAY does not follow it."

# -- 9. Presets and Saving -------------------------------------------------------------
H1 "9. Presets and Saving"
P "Your DAW project, or a rack preset, saves the whole rack: the instrument in each slot with all its settings, the cables between instruments, the mixer with its effects, and the Standalone's tempo. A project also reopens the window as you left it."
P "The rack bar and every slot rail have the same preset selector, in the same place:"
Bullet "The < and > arrows step to the previous or next preset."
Bullet "The preset's name: click it for the list of presets, and to save as new or delete."
Bullet "SAVE: saves the current settings as a preset, and asks for a name."
P "The selector in the rack bar works on whole-rack presets, kept in Documents\Omega\Presets\Omega Rack. The selector on a slot's rail works on that instrument's presets, which live in its own folder and are shared with its own plugin."

# -- 10. Automation Reference -------------------------------------------------------------
H1 "10. Automation Reference"
P "Omega Rack shows the same list of parameters to your DAW whatever is loaded in the slots. For each channel n from 1 to 8:"
Bullet "Channel n Level: -inf dB to +6 dB, default 0 dB."
Bullet "Channel n Pan: L100 to R100, default C."
Bullet "Channel n Mute: Off or On, default Off."
Bullet "Channel n Solo: Off or On, default Off."
Bullet "Channel n Own Out: Off or On, default Off (has an effect in the plugin only)."
P "Then Master Level (-inf dB to +6 dB, default 0 dB) and Macro 1 to Macro 16. The macros are planned and do nothing yet."
P "The mixer page adds these. The ranges and defaults are in The Mixer Page."
Bullet "Channel n Send Mod, Channel n Send Delay and Channel n Send Reverb, for each channel n."
Bullet "Channel n Insert (the effect, default None), Channel n Insert On (Off or On, default On) and Channel n Insert Knob 1 to Channel n Insert Knob 4, for each channel n."
Bullet "Master Insert 1 and Master Insert 2: each has the same On and Knob 1 to Knob 4, for example Master Insert 1 Knob 3."
Bullet "Mod Return, Delay Return and Reverb Return: each has a Level, a Pan and a Mute."
Bullet "Mod Type, Mod Rate, Mod Depth, Mod Feedback, Mod Spread, Mod Voices, Mod Stages, Mod Time, Mod Send Delay and Mod Send Reverb."
Bullet "Delay Sync (On for a note length, Off for FREE), Delay Division (the note length; D is dotted and T is triplet, so 1/8D is a dotted 1/8), Delay Time, Delay Feedback, Delay Spread, Delay Dirt, Delay Tone, Delay Ping-Pong and Delay Send Reverb."
Bullet "Reverb Type, Reverb Size, Reverb Decay, Reverb Pre-Delay, Reverb Diffusion, Reverb Damp, Reverb Mod and Reverb Dirt."
Bullet "Master Ceiling: Off or On, default Off."
P "Tempo (30.0 to 300.0 BPM, default 120.0 BPM) is the tempo on the rack bar. It is used in the Standalone; in a DAW the rack follows the DAW's tempo, so changing it there does nothing."
P "What an insert's four knobs do depends on the effect, so your DAW shows them as 0 to 1 (default 0.5). The rack's window shows the real values. The knobs are numbered in the order the table in The Insert Effects lists them; numbers the effect has no knob for do nothing. Automating the effect itself leaves the knobs where they are, so set them too."
P "The instruments' own knobs are not in the DAW's list in this version."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "Omega Rack User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
