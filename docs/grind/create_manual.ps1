$ErrorActionPreference = "Stop"
# Builds "Omega Grind User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/grind/create_manual.ps1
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

# Screenshot: when an image file is given and exists in docs/images, it is
# inserted (full text width) with its caption underneath. Otherwise an italic, centred placeholder
# is written, distinct so it can be located via Find ("[Screenshot:") and replaced by artwork later.
function Pic($caption, $image = "") {
    $path = ""
    if ($image) { $path = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot ("..\images\" + $image))) }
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

# The name people see and the device's own version, major and minor only: the build number changes too often to print.
$root = Join-Path $PSScriptRoot "..\.."
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).grind.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.grind -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Digital Oscillator Synthesizer with Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "$name is a synthesizer that plays one note at a time. Its oscillator has 28 sounds, called models: classic waves, FM, chords, speech, plucked strings, drums and more. Three knobs shape whichever model you choose, so the same few controls take you a long way."
P "After the oscillator come a filter, an envelope and an LFO, a sequencer with 64 patterns of up to 32 steps, an arpeggiator, and 34 sockets for patch cables."
P "The oscillator plays open-source code by Emilie Gillet, with four models added by us. The credit and licence are in THIRD_PARTY_NOTICES.txt, in the zip."

Pic "The front panel." "grind.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. It plays pattern 1-1, a bass line, in time with your song. In the Standalone, click PLAY/STOP on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window."
Bullet "Click MODEL for another sound, and BANK for another set of sounds. The status bar names each one."
Bullet "Turn HARMONICS, TIMBRE and MORPH. What they do depends on the model; see The Models."
Bullet "Turn CUTOFF down and VCF MOD up, to hear the envelope open the filter on each note."
Bullet "Click PATTERN, then one of the lower keys 1 to 8, for another pattern."
Bullet "Click the lower keys to switch steps of the pattern off and on."
P "To play it from a MIDI keyboard, or from notes in your DAW, the sequencer must be stopped. Click PLAY/STOP so that its light goes out. See Playing It from a Keyboard."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: click, or use the mouse wheel."
Bullet "Buttons and keys: some do something else with SHIFT. That second job is printed in a white box."

H2 "SHIFT"
P "There are three ways to use it:"
Bullet "Click SHIFT to switch it on. It stays on until you click it again."
Bullet "Right-click the other button or key instead. That is SHIFT for one press."
Bullet "Hold Shift on your computer keyboard and click. This does the same as a right-click."

# -- 5. The Oscillator -----------------------------------------------------------------
H1 "5. The Oscillator"
H2 "Choosing a Model"
Bullet "BANK: click for the next of the three banks. Red is bank A, green is bank B and yellow is bank C. Banks A and B have ten models each, with their symbols printed above and below the row of lights. Bank C has eight more, which have no symbols; the status bar names them."
Bullet "MODEL: click for the next model in the bank, or use the mouse wheel. The light shows which one is playing."
P "A change of model fades quickly, so you can do it while a pattern plays."

H2 "The Knobs"
Bullet "HARMONICS, TIMBRE and MORPH: shape the model. The tables in The Models say how. 0 to 100%, default 50%."
Bullet "FREQUENCY: tunes the oscillator. To begin with it reaches a fifth down or up from the note played. -100 to +100%, default 0%."
Bullet "The three small knobs, FM and the ones under TIMBRE and MORPH: how much something else moves the pitch, TIMBRE or MORPH. In the middle, nothing does. With no cable in the socket of that name (OSC FM, OSC TIMBRE or OSC MORPH), a short envelope inside the oscillator moves it at the start of every note: to the right it starts higher and falls back, to the left the other way. With a cable, the cable moves it. -100 to +100%, default 0%."

H2 "The Frequency Range"
P "Right-click MODEL. It stays lit, and HARMONICS becomes the range of FREQUENCY. Click MODEL again when you are done."
Bullet "C0 to C7: FREQUENCY tunes a fifth either side of this note. The range also moves everything you play by octaves: at C2, the default, the notes sound as written, and at C3 they sound an octave higher."
Bullet "All 8 Octaves: FREQUENCY sweeps from C0 to C8."

H2 "Low-Pass Gate Colour and Decay"
P "Right-click BANK. TIMBRE becomes LOW-PASS GATE COLOUR and MORPH becomes LOW-PASS GATE DECAY. Click BANK again when you are done. Both go from 0 to 100%, default 50%."
P "They shape the low-pass gate you hear with VCA MODE at LPG:"
Bullet "DECAY: how slowly the gate closes as the envelope falls. Fully left it closes eight times as fast as in the middle, so the envelope's own DECAY sets the length; fully right, eight times as slowly, for a long tail."
Bullet "COLOUR: how much brightness goes as the note fades. To the left it gets duller; to the right it only gets quieter."
P "They also work inside the oscillator, at any setting of VCA MODE:"
Bullet "DECAY sets how long the envelope inside the oscillator lasts, the one that the three small knobs use. Try a short one with FM turned up, for a click or a zap at the start of each note."
Bullet "With a cable in OSC TRIG or OSC LEVEL, the oscillator also has a low-pass gate of its own, which makes a note darker as it fades. DECAY then sets how long that lasts, and COLOUR how much brightness it keeps. Models that die away by themselves do not use this gate."

# -- 6. The Models ---------------------------------------------------------------------
H1 "6. The Models"
P "The names are the ones the status bar shows. OSC OUT 2 gives a second version of each sound, for use with a cable."

H2 "Bank A (Red)"
$bankA = @(
    @("1", "Analog", "Detunes the two waves", "Square wave, from thin to full to a hard, ringing edge", "Saw wave, from a triangle to a notched saw"),
    @("2", "Waveshaper", "Shape of the bend", "How far it folds", "Lopsidedness"),
    @("3", "Two-Operator FM", "Pitch of the second operator", "Amount of FM", "Feedback, either way from the middle"),
    @("4", "Grains", "Gap between the two peaks", "Where the peaks are, like a filter", "Width and shape of the peaks"),
    @("5", "Additive", "Number of peaks among the overtones", "Which overtones are loudest", "From smooth to sharp peaks"),
    @("6", "Chords", "The chord", "Its inversion", "The wave, from strings and organs to buzzing"),
    @("7", "Speech", "Kind of voice; over the last two thirds, sets of whole words", "Size of the mouth", "The vowel, or the place in the word"),
    @("8", "Karplus String", "The string, from plain to metallic", "Brightness", "How long it rings"),
    @("9", "Super Saw", "How far apart the saws are", "Brings in more saws", "Sub-oscillator"),
    @("10", "Wavetable", "Which table", "Across the table", "Down the table")
)
Table @("Light", "Model", "HARMONICS", "TIMBRE", "MORPH") $bankA @(34, 84, 104, 105, 105)
P "With Speech on whole words, each note says a word. FM then sets how much the pitch moves as in speech, and the small MORPH knob the speed."

H2 "Bank B (Green)"
$bankB = @(
    @("1", "Rain", "Spreads the pitches at random", "Density", "Length of the drops"),
    @("2", "Filtered Noise", "Low-pass to band-pass to high-pass", "Coarse to fine noise", "Resonance"),
    @("3", "Dust", "Spreads the pitches at random", "Density", "Smeared to the left, ringing to the right"),
    @("4", "Modal Strings", "The material", "Brightness", "How long it rings"),
    @("5", "FM Drum", "From clean, through overdrive, to noise", "How far the pitch falls", "Decay"),
    @("6", "Bass Drum", "Attack, then overdrive", "Brightness", "Decay"),
    @("7", "Snare Drum", "From drum to noise", "Balance of the drum's tones", "Decay"),
    @("8", "Hi-Hat", "From metal to noise", "Brightness", "Decay"),
    @("9", "Cowbell", "Ring, and distance between the tones", "Where it is brightest", "Decay"),
    @("10", "Toms", "The drum head's second note", "How hard the stick is", "Decay")
)
Table @("Light", "Model", "HARMONICS", "TIMBRE", "MORPH") $bankB @(34, 84, 104, 105, 105)

H2 "Bank C (Yellow)"
$bankC = @(
    @("1", "Resonant Analog", "Resonance, strongest at both ends", "Filter cutoff", "The wave, with a sub-oscillator near both ends"),
    @("2", "Phase Distortion", "Pitch of the distortion", "Amount", "Lopsidedness"),
    @("3 to 5", "Six-Operator FM 1, 2 and 3", "The sound, one of 32 in each", "Brightness", "Length of its envelopes"),
    @("6", "Wave Terrain", "The terrain", "Size of the path over it", "Place of the path"),
    @("7", "String Machine", "The chord", "Filter and chorus", "Mix of the octaves"),
    @("8", "Chiptune", "The chord", "Its inversion; with a cable in OSC TRIG, an arpeggio", "The wave")
)
Table @("Light", "Model", "HARMONICS", "TIMBRE", "MORPH") $bankC @(34, 84, 104, 105, 105)

H2 "Models That Die Away by Themselves"
P "The strings, the drums and the three Six-Operator FM models are struck by each note, and fade on their own. Set VCA MODE to ON for these, so that the envelope does not cut them short. Any other model sounds all the time at ON."

# -- 7. Filter, Envelope and Output ----------------------------------------------------
H1 "7. Filter, Envelope and Output"
H2 "Filter (VCF)"
Bullet "CUTOFF: where the filter works. 20 Hz to 20.0 kHz, default 8.0 kHz."
Bullet "RESONANCE: an emphasis at that point; turned right up, the filter whistles. 0 to 100%, default 10%."
Bullet "MODE: LO takes away what is above the cutoff, for a darker sound. HI takes away what is below, for a thinner one. Default LO."
Bullet "VCF MOD: how far something else moves the cutoff, up to six octaves. 0 to 100%, default 0%."
Bullet "MOD SOURCE: what moves it. ENV is the envelope and LFO is the LFO. Default ENV."
Bullet "MOD POLARITY: which way. At POS the envelope opens the filter, and at NEG it closes it. Default POS."

H2 "Envelope"
Bullet "ATTACK: how long a note takes to rise. 2 ms to 3.0 s, default 2 ms."
Bullet "DECAY: how long it takes to fall to the SUSTAIN level, and to die away after the note ends. 2 ms to 5.0 s, default 400 ms."
Bullet "SUSTAIN: the level it holds while the note lasts. 0 to 100%, default 50%."

H2 "Vibrato and Modulation"
Bullet "OSC MOD: how far the LFO moves the pitch, up to an octave either way. A little gives vibrato. 0 to 100%, default 0%."
Bullet "LFO RATE: 0.01 Hz to 350 Hz, default 4 Hz. The light beside it flashes at this speed."
Bullet "SHAPE: square, for jumps and trills, or triangle, for smooth movement. Default triangle."

H2 "Output (VCA)"
Bullet "VCA MODE at ENV: the envelope sets the loudness. This is the default."
Bullet "VCA MODE at LPG: a low-pass gate. The sound gets darker as it fades, for soft, woody plucks. LOW-PASS GATE COLOUR and DECAY change it: see Low-Pass Gate Colour and Decay."
Bullet "VCA MODE at ON: always open, for the models that die away by themselves."
Bullet "VOLUME: 0 to 100%, default 40%. The models differ in loudness, and high settings add a warm distortion."

H2 "Utility"
Bullet "GLIDE: how long the pitch takes to slide to a new note, in steps set to glide and when you play overlapping notes. 2 ms (none) to 3.0 s, default 60 ms."
Bullet "VC MIX: for use with cables. It fades between the sockets MIX 1, to the left, and MIX 2, to the right, and gives the result at the VC MIX output. With nothing in either, that output is a steady voltage that the knob sets. 0 to 100%, default 0%."

# -- 8. The Sequencer ------------------------------------------------------------------
H1 "8. The Sequencer"
P "There are 64 patterns, in eight banks of eight, numbered 1-1 to 8-8. Each has from 1 to 32 steps. Every step has a note, and can be a rest, repeat, glide or have an accent."

H2 "The Starting Patterns"
$patterns = @(
    @("1-1", "A bass line", "16"),
    @("1-2", "A slow line of long notes", "16"),
    @("1-3", "An arpeggio", "16"),
    @("1-4", "A riff", "16"),
    @("1-5", "A kick drum's rhythm", "16"),
    @("1-6", "A snare's backbeat", "16"),
    @("1-7", "A hi-hat's rhythm", "8"),
    @("1-8", "A melody", "16")
)
Table @("Pattern", "What it is", "Steps") $patterns @(72, 288, 72)
P "All the others start as eight steps of C2, ready for you to change. The patterns are saved with your project and with your presets."

H2 "Choosing a Pattern"
Bullet "Click PATTERN, then a lower key from 1 to 8. The lights above the keys show the present one while PATTERN is lit."
Bullet "For another bank, right-click PATTERN, then press a lower key from 1 to 8."
P "The new pattern takes over at once, from the step the old one had reached."
Bullet "To empty the present pattern, click PATTERN, then HOLD/REST. It goes back to eight steps of C2. This cannot be undone."

H2 "Play, Stop and Reset"
Bullet "PLAY/STOP: starts and stops the sequencer. It is lit while the pattern plays. In a DAW, see Playing in a DAW."
Bullet "RESET: goes back to step 1."
Bullet "HOLD: repeats the present step for as long as you press it."
Bullet "PLAY/STOP with SHIFT: plays the pattern backwards. The light is yellow."
Bullet "HOLD with SHIFT: mutes the sequencer. It goes on counting, but plays no notes."

H2 "Tempo and Swing"
Bullet "TEMPO: 20 to 300 BPM, default 120. Each step is a sixteenth note. Used when the sequencer is not following your DAW. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "SWING: switch SHIFT on, and the TEMPO knob becomes SWING. To the right, every second step comes late, by up to half a step; to the left, the others do. -100 to +100%, default 0%."

H2 "Steps On and Off"
P "The thirteen keys work in two ways. With STEP lit, the default, the eight lower keys are eight steps of the pattern. With KYBD lit, all thirteen play notes. To change over, right-click KYBD or STEP."
Bullet "In STEP mode, click a lower key to switch its step on (red) or off. Yellow is the step now playing."
Bullet "PAGE turns to the next eight steps. The left and right arrows, on the KYBD and STEP buttons, go back and forward. The lights under OCTAVE/LOCATION show the page in red, and the page now playing in green; one yellow light means they are the same."

H2 "Editing a Step"
P "Right-click a lower key to open its step. The keys now set its note, and the lit green key is the note it has. The status bar shows everything about the step. Right-click the same key again when you are done."
Bullet "Note: click any of the thirteen keys, or play a note on your MIDI keyboard. You hear it as you play it."
Bullet "Gate length: turn TEMPO/GATE LENGTH. 1/8 to 8/8 of the step, where 8/8 ties it to the next one."
Bullet "Repeats: switch SHIFT on and turn the same knob, for 1 to 4 quick notes in the step. Switch SHIFT off again before you go on."
Bullet "Rest: click HOLD/REST."
Bullet "Accent: click RESET/ACCENT. The note is louder and brighter."
Bullet "Glide: turn GLIDE to the right to slide into this step, or to the left not to. How long the slide takes is the GLIDE knob's usual setting, when no step is open."
Bullet "The arrows go to the step before and the step after."
P "The keys play the octave you last chose in KYBD mode. To reach another, right-click KYBD, choose the octave with the arrows, right-click STEP and open the step again. A MIDI keyboard reaches every note directly."

H2 "The Length of a Pattern"
P "Right-click ARP (SET END), then press the key of the last step. For steps 9 to 32, turn to the right page with PAGE first. Steps after the end are kept, and come back if you make the pattern longer."

H2 "Accents on Every Step"
P "Right-click RESET/ACCENT to give every step of the pattern an accent. If they all have one, it takes them away."

H2 "Recording Notes"
P "Click REC. The keys go to KYBD mode. Play notes on them, or on a MIDI keyboard:"
Bullet "With the sequencer stopped, each note goes into the next step, from step 1 on. HOLD/REST puts in a rest."
Bullet "While it plays, each note replaces the one on the step now playing."
Bullet "RESET/ACCENT gives an accent to the notes that follow. Click it again to stop."
P "You hear each note as you play it, and again when the pattern reaches it. Click REC again when you are done."

# -- 9. The Arpeggiator and Keyboard ---------------------------------------------------
H1 "9. Playing Notes"
H2 "Playing It from a Keyboard"
P "With the sequencer stopped, it plays the notes you send it by MIDI, on any channel, or the panel's keys in KYBD mode. It plays one note at a time, and the last key you press wins. A velocity of 102 or more gives the note an accent; otherwise velocity makes no difference to the sound."
P "In KYBD mode the arrows choose the octave, shown by the lights. The first light is C0; the fourth, the default, is C3."

H2 "Transposing a Pattern"
P "While the sequencer plays, holding a key moves the whole pattern up or down. Middle C (C4, note 60) leaves it as it is, and each key either side moves it by a semitone, up to two octaves. Let go, and it returns."

H2 "The Arpeggiator"
P "The arpeggiator plays the keys you hold, one after another, one note to a step. While you hold keys, it takes the place of the pattern."
Bullet "ARP: click for on (red), hold (green) and off. With hold, it goes on after you let go, until you play new keys."
Bullet "Order: use the mouse wheel over ARP. The status bar shows it."
$orders = @(
    @("Up; Down", "From the lowest key to the highest, or the other way"),
    @("Down & Up", "Down, then up again"),
    @("Random", "Any order"),
    @("Up, +1 Octave; Down, +1 Octave", "The keys, and the same an octave higher"),
    @("Up, -1 Octave; Down, -1 Octave", "The keys, and the same an octave lower")
)
Table @("Order", "What it plays") $orders @(172, 260)
P "It works with the sequencer stopped too, at the speed set by TEMPO."

# -- 10. Playing in a DAW ---------------------------------------------------------------
H1 "10. Playing in a DAW"
Bullet "SONG SYNC at ON (the default): the sequencer follows the DAW's tempo and its place in the song."
Bullet "SONG SYNC at OFF: it starts and stops with the DAW, but always from step 1 and at its own TEMPO."
Bullet "STEPS PER BEAT: how many steps there are in a beat of the song: 1, 2, 4 or 8. Default 4, which is sixteenth notes. Used with SONG SYNC on."
Bullet "PLAY/STOP: stops the sequencer while the song goes on. Click it again and it comes back in time with the song. This is saved with your project."
P "To play notes from your DAW's track instead of the sequencer, click PLAY/STOP so that its light goes out."
P "In the Standalone, PLAY/STOP starts and stops it, at its own TEMPO. It carries on from where it stopped; use RESET to start again from step 1. SONG SYNC makes no difference there."
P "If MIDI clock arrives, the sequencer follows it instead of the DAW or TEMPO."

# -- 11. The Sockets -------------------------------------------------------------------
H1 "11. The Sockets"
P "The names in frames are inputs, and those on dark plates are outputs. You need no cables to play: the usual connections are already made inside. A cable into one of those inputs takes the place of that connection."
Bullet "Drag from one socket to another to patch a cable."
Bullet "Drag a plug to move it. Drop it away from any socket to unplug it."
Bullet "An input takes up to four cables, added together. An output can feed any number of inputs."
Bullet "Right-click a socket to change a cable's colour or unplug it."
P "The two MIDI sockets are only for show: notes come from your DAW, or from the MIDI device you choose in the Standalone."

H2 "Inputs"
$inputs = @(
    @("OSC TIMBRE, OSC MORPH, OSC FM", "Moves TIMBRE, MORPH or the pitch. The small knob of that name sets how far and which way, so turn it up first."),
    @("OSC HAR", "Moves HARMONICS."),
    @("OSC MODEL", "Moves through the models of the present bank."),
    @("OSC V/OCT", "The pitch, one volt to an octave. Takes the place of the sequencer and keys."),
    @("OSC LEVEL", "The level of the oscillator's own low-pass gate."),
    @("OSC TRIG", "Strikes the oscillator. Takes the place of the sequencer and keys."),
    @("VCF IN", "A sound for the filter. Takes the place of the oscillator."),
    @("VCF CUTOFF, VCF RES", "Move CUTOFF and RESONANCE."),
    @("MIX 1, MIX 2, VC MIX", "The two sides of the VC MIX knob, and a voltage that moves it."),
    @("TEMPO", "A clock for the sequencer. See below."),
    @("PLAY/STOP, RESET", "A pulse does the same as the button."),
    @("HOLD", "Repeats the present step while the voltage is high."),
    @("ENV GATE", "Starts and holds the envelope. Takes the place of the sequencer and keys."),
    @("VCA CV", "Sets the loudness. Takes the place of the envelope."),
    @("LFO RATE", "Moves the LFO's speed.")
)
Table @("Input", "What it does") $inputs @(150, 282)

H2 "Outputs"
$outputs = @(
    @("OSC OUT 1, OSC OUT 2", "The oscillator, and the second version of its sound."),
    @("VCF", "The sound after the filter."),
    @("VCA / LINE", "The sound after the VCA, before VOLUME."),
    @("PHONES", "What you hear, after VOLUME."),
    @("ENV", "The envelope."),
    @("LFO TRI, LFO SQU", "The LFO, as a triangle and as a square."),
    @("NOISE", "White noise."),
    @("KB CV, GATE", "The pitch and length of each note, to play another instrument."),
    @("VC MIX", "The result of the VC MIX knob."),
    @("ASSIGN", "Whatever ASSIGN CARRIES is set to. See below.")
)
Table @("Output", "What it gives") $outputs @(150, 282)

H2 "TEMPO TAKES"
P "Click the word beside TEMPO TAKES, at the foot of the panel, to choose what the TEMPO input expects. The sequencer still has to be running."
Bullet "STEPS: one pulse for each step. This is the default."
Bullet "2 PPQ, 24 PPQ or 48 PPQ: 2, 24 or 48 pulses in a beat."
Bullet "CV: not a clock but a voltage, which makes TEMPO faster or slower."

H2 "ASSIGN CARRIES"
P "Click the word beside ASSIGN CARRIES to choose what the ASSIGN output gives. Right-click goes back."
Bullet "ACCENT: high on accented notes. This is the default."
Bullet "CLOCK, CLOCK/2 and CLOCK/4: a pulse on every step, every second or every fourth."
Bullet "RAMP: rises step by step through the pattern. SAW and TRIANGLE: rise, or rise and fall, within each step. RANDOM: a new voltage on each step."
Bullet "STEP 1: a pulse when the pattern begins."
Bullet "VELOCITY, PRESSURE, BEND, CC1, CC2, CC4 and CC7: that MIDI control."

H2 "Three Cables to Try"
Bullet "ENV to OSC TIMBRE, with the small knob under TIMBRE turned to the right: every note starts bright and softens."
Bullet "LFO TRI to OSC MORPH, with the small knob under MORPH turned to the right and LFO RATE low: the sound drifts slowly."
Bullet "ASSIGN to OSC HAR, with ASSIGN CARRIES at RANDOM: each step has a colour of its own."

# -- 12. MIDI --------------------------------------------------------------------------
H1 "12. MIDI"
Bullet "Notes: on any channel. See Playing Notes."
Bullet "Pitch bend: two semitones either way."
Bullet "Velocity, channel pressure, pitch bend and controllers 1, 2, 4 and 7 can be sent to the ASSIGN socket, and from there anywhere."
Bullet "MIDI clock, start, continue and stop: see Playing in a DAW."

# -- 13. Presets and Saving ------------------------------------------------------------
H1 "13. Presets and Saving"
P "Your DAW project saves everything: the sound, the cables and all 64 patterns. A preset holds the same things, so you can use them in another project."
P "A factory preset replaces every setting, but your 64 patterns stay. Init, or a preset you saved yourself, replaces the patterns too, so save your work as a preset first if you want to keep it. No preset starts or stops the sequencer."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings and patterns, Save as new, Delete, and Show preset folder."
Bullet "SAVE: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the sequencer is not following your DAW."
$presets = @(
    @("Ground Down", "Analog", "1-1", "118 BPM"),
    @("Folded Steel", "Waveshaper", "1-4", "112 BPM"),
    @("Glass Bells", "Two-Operator FM", "1-8", "104 BPM"),
    @("Sand Choir", "Grains", "1-2", "90 BPM"),
    @("Slow Chords", "Chords", "1-2", "84 BPM"),
    @("Broken Speech", "Speech", "1-4", "100 BPM"),
    @("Wire And Wood", "Karplus String", "1-3", "116 BPM"),
    @("Eight Wide", "Super Saw", "1-3", "128 BPM"),
    @("Struck Bowls", "Modal Strings", "1-8", "88 BPM"),
    @("Iron Foot", "Bass Drum", "1-5", "126 BPM"),
    @("Back Wall", "Snare Drum", "1-6", "126 BPM"),
    @("Tin Ticks", "Hi-Hat", "1-7", "126 BPM"),
    @("Six Hands", "Six-Operator FM 1", "1-3", "108 BPM"),
    @("Old Strings", "String Machine", "1-2", "80 BPM"),
    @("Pocket Money", "Chiptune", "1-3", "140 BPM")
)
Table @("Preset", "Model", "Pattern", "Tempo") $presets @(130, 142, 80, 80)
P "Iron Foot, Back Wall and Tin Ticks share a tempo, so three copies of the plugin make a drum kit."

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "SONG SYNC on follows the rack's tempo, in the Standalone too. With it off, it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "To play it from another sequencer, patch that sequencer's pitch output to OSC V/OCT, and its gate output to ENV GATE. If the model dies away by itself, patch the gate to OSC TRIG too. The other way round, KB CV and GATE play another synth from this one's patterns."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "Model: all 28, in the order of the banks. Frequency Range, Frequency, Harmonics, Timbre, Morph, FM Amount, Timbre Amount, Morph Amount, Low-Pass Gate Colour and Low-Pass Gate Decay."
Bullet "VCF Cutoff, VCF Resonance, VCF Mod Amount, VCF Mode, VCF Mod Source and VCF Mod Polarity."
Bullet "Attack, Decay, Sustain, VCA Mode, Volume, Osc Mod Amount, LFO Rate, LFO Shape, Glide and VC Mix."
Bullet "Pattern (1-1 to 8-8), Tempo, Swing, Play Backwards, Mute Sequencer, Arpeggiator, Arpeggio Order, Keys (Keyboard or Steps) and Keyboard Octave (C0 to C7)."
Bullet "Sync To Host (SONG SYNC), Host Steps Per Quarter (STEPS PER BEAT), Tempo Jack Takes and Assign Output."
Bullet "The buttons and the thirteen keys. Clear Pattern does the same as PATTERN, then HOLD/REST."
Bullet "The first cable of each input, for example OSC TIMBRE cable."
P "The steps of the patterns cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
