$ErrorActionPreference = "Stop"
# Builds "Omega Labyrinth User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/labyrinth/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).labyrinth.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.labyrinth -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Generative Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a synthesizer that writes its own patterns. Two sequencers of eight steps choose their notes at random, and you decide how much they go on changing. Sounds go two ways at once: through a wavefolder, which makes them brighter and richer, and through a filter. You can mix the two or put them in a row."
P "It works without a cable. The sockets are there for when you want to change how it is wired."

Pic "The front panel." "labyrinth.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. In the Standalone, click RUN / STOP. Both sequencers play."
Bullet "Turn up CORRUPT for SEQ1. Up to the middle, its notes begin to change. Past the middle, its rhythm does too. Turn it down when you like what you hear, and it stays."
Bullet "Turn VCW FOLD, VCF CUTOFF and BLEND."
Bullet "Click the small grey button in the middle of the buttons, with Major under it. It chooses the scale."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
P "Nothing on this panel needs two controls at once. TRIGGER and BIT FLIP work while you hold them. If you want to hold one of them and turn a knob, switch it on in your DAW, in its list of the plugin's parameters: they have (hold) after the name, and stay on until you switch them off."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left: the two oscillators with their mixer. Below them, the buttons of the sequencers."
Bullet "Middle: the wavefolder (VCW) and the filter (VCF), with ORDER between them. Below them, two rows of lights, one for each sequencer."
Bullet "Right: BLEND and VOLUME, the envelopes, and the sockets. A name in a white box is an output."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Buttons: click. TRIGGER and BIT FLIP: hold."
Bullet "ORDER: click one of the three names, or drag the switch."

# -- 5. The Sequencers -----------------------------------------------------------------
H1 "5. The Sequencers"
P "SEQ1 and SEQ2 each have eight steps. A step is on or off, and each one that is on has a note of its own. The lights show them:"
Bullet "Red: the step is on. It plays."
Bullet "Dark: the step is off. The note before it stays."
Bullet "Green: the step that plays now."
Bullet "A small red dot: the step that comes next. This is where BIT FLIP and CORRUPT work."

H2 "Changing the Notes"
P "CORRUPT: each time a step comes round, it may change. At the left nothing changes. That is the default. Up to the middle, more and more steps get a new note, up to one in four. Past the middle, steps also begin to go on and off, up to every second one."
P "BIT FLIP turns steps on or off by hand. Hold it, and every step that comes changes: an on step goes off, and an off step comes on with a new random note. Click it for just one step: the next one changes. While the sequencer is stopped, a click changes the step at the red dot at once."
P "CV RANGE: how far apart the notes are. At the left there is only one note. Fully right it is ten octaves. 0 to 100%, default 25%."

H2 "The Buttons"
$table1 = @(
    @("LENGTH", "One step shorter with each click, from 8 down to 1, and then 8 again"),
    @("BIT SHIFT", "Moves the whole pattern one step to the right. A right-click moves the red dot instead, so that BIT FLIP and CORRUPT change a step some way ahead of the one you hear"),
    @("CHAIN SEQ", "Joins both rows into one, of up to 16 steps. Both sequencers then play all of it. BIT SHIFT of SEQ2 now moves only its own place, so the two follow one another like a round"),
    @("RESET", "Both go back to step 1"),
    @("CLEAR", "All steps off, and both rows eight steps long"),
    @("ADVANCE", "While stopped: goes on by one step. It makes no sound"),
    @("BUFFER", "Hold it for a second to keep the pattern. A short click brings it back")
)
Table @("Button", "What it does") $table1 @(100, 332)
P "LENGTH, BIT SHIFT and BIT FLIP are there twice, above for SEQ1 and below for SEQ2. After CLEAR there is nothing to hear until you use BIT FLIP or CORRUPT."
P "Use BUFFER before you turn up CORRUPT. Then you can always go back. There is room for one pattern, and it is saved with your project."

H2 "The Scale"
P "The small grey button in the middle keeps both sequencers in a scale. Click it for the next one, or right-click for the one before. There are 16: Unquantized (no scale), Chromatic (every semitone), Major, Pentatonic, Melodic Minor, Harmonic Minor, Diminished 6th, Whole Tone, Hirajoshi Pentatonic, 7 Sus 4, Major 7th, Major 13th, Minor 7th, Minor 11th, Hang Drum, and Quads (Minor 3rds). Default Major."
P "To hear a scale as it should be, leave SEQ1 AMT of the VCO fully right, at QTZ."

# -- 6. Playing ------------------------------------------------------------------------
H1 "6. Playing"
Bullet "RUN / STOP: starts and stops both. It is lit while they play. In a DAW they play only while the song does. The Standalone always opens stopped."
Bullet "TRIGGER: starts a sound now."
Bullet "EG TRIG MIX: which sequencer starts the sounds. Left is SEQ1, right is SEQ2, and in the middle, the default, both do. In between, one is louder than the other."

H2 "Tempo"
Bullet "In a DAW: the steps keep time with the song. STEPS / BEAT sets how many there are in a beat: 1, 2, 4 or 8. Default 4."
Bullet "With HOST SYNC off, or in the Standalone: TEMPO sets the speed, 0.25 to 30 steps a second. Default 5. While it follows your DAW, turning TEMPO does nothing. Point at it, and the status bar shows the DAW's tempo."
Bullet "If MIDI clock arrives, it follows that."
P "HOST SYNC is on to begin with. Click it to turn it off."

# -- 7. The Sound ----------------------------------------------------------------------
H1 "7. The Sound"

H2 "The Oscillators and the Mixer"
$table2 = @(
    @("VCO FREQUENCY", "The main oscillator, a soft sine. 20 Hz to 5 kHz", "262 Hz"),
    @("MOD VCO FREQUENCY", "The second, a triangle. From one wave in 20 seconds to 1.3 kHz", "3 Hz"),
    @("EG1 AMT", "How far envelope 1 bends the pitch, up to the right or down to the left", "+15% and 0"),
    @("SEQ1 AMT, SEQ2 AMT", "How far the sequencer moves the pitch. Fully right is in tune", "Full and 0"),
    @("MOD > VCO FM AMT", "The second shakes the first. At a slow speed that is vibrato, and at a fast one bells and metal", "0"),
    @("VCO LVL, MOD VCO LVL", "How loud each one is", "50% and 0"),
    @("RING MOD LVL", "The two multiplied: hollow and metallic", "0"),
    @("NOISE LVL, NOISE TONE", "Noise, and how bright it is", "0 and 50%")
)
Table @("Control", "What it does", "Default") $table2 @(120, 242, 70)
P "The levels are clean up to the middle, and get rough above it. All go from 0 to 100%."
P "DRIFT, at the bottom, lets the tuning of the oscillators wander a little, as old ones do. It is ON to begin with."

H2 "The Wavefolder (VCW)"
P "It folds the tops of the wave back down. A simple sound becomes brighter and more complicated."
Bullet "VCW FOLD: how much. 0 to 100%, default 35%."
Bullet "VCW BIAS: folds one side more than the other, for a different colour. Default 0, the middle."
Bullet "EG1 / CV AMT: how far envelope 1 moves it. Default +30%."
Bullet "SEQ1 AMT: how far SEQ1 moves it. Default 0."

H2 "The Filter (VCF)"
Bullet "VCF CUTOFF: 20 Hz to 20 kHz, default 1.5 kHz."
Bullet "RESONANCE: makes the sound at the cutoff ring. It never whistles by itself. 0 to 100%, default 25%."
Bullet "FILTER MODE: at LP it takes away the highs. Towards BP, it takes away the lows as well. Default LP."
Bullet "EG1 / CV AMT and SEQ2 AMT: how far envelope 1 and SEQ2 move it. Defaults +30% and 0."

H2 "Order and Blend"
Bullet "PARALLEL: the sound goes to the wavefolder and to the filter side by side. This is the default."
Bullet "VCW > VCF: the filter gets what comes from the wavefolder."
Bullet "VCF > VCW: the wavefolder gets what comes from the filter."
P "BLEND fades between the two, VCW on the left and VCF on the right. Default the middle. VOLUME: 0 to 100%, default 70%."

H2 "The Envelopes"
P "Both start with each sound and die away. EG1 moves things, at the knobs with its name. EG2 is the volume."
Bullet "EG1 DECAY: 10 ms to 5 s, default 0.25 s."
Bullet "EG2 (VCA) DECAY: 10 ms to 5 s, default 0.5 s."
P "SMOOTH: rounds off the corners of the envelopes, so that notes do not click when they come close together. It is ON to begin with. OFF is a little sharper."

# -- 8. The Sockets --------------------------------------------------------------------
H1 "8. The Sockets"
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. An input takes up to four cables, added together, and an output can feed any number of inputs. The MIDI socket is only for show."

H2 "Inputs"
$table3 = @(
    @("VCO 1V/OCT, M VCO 1V/OCT", "The pitch, 1 volt for an octave"),
    @("M VCO SYNC", "Starts the wave of the MOD VCO again"),
    @("BLEND", "Adds to BLEND"),
    @("VCW IN, VCF IN", "Another sound for the wavefolder or the filter"),
    @("FOLD, CUTOFF", "Takes the place of envelope 1 at the EG1 / CV AMT knob"),
    @("VCW VCA CV, VCF VCA CV", "The volume of each way, in place of envelope 2"),
    @("U MIX 1 (RING), U MIX 2", "See The Small Mixer"),
    @("TRIGGER", "Starts both envelopes, in place of the sequencers and the button"),
    @("EG2 TRIG", "Starts envelope 2 alone. Envelope 1 goes on as before"),
    @("CLOCK 1, CLOCK 2", "Each pulse is a step. A cable in CLOCK 1 moves both, until CLOCK 2 has one of its own"),
    @("BIT FLIP 1, BIT FLIP 2", "The same as BIT FLIP"),
    @("RESET", "Both sequencers go back to step 1")
)
Table @("Socket", "What it does") $table3 @(120, 312)
P "RESET RECALLS, at the bottom: when it is on, a pulse at the RESET socket also brings back the pattern in the BUFFER. The RESET button never does. Default OFF."

H2 "Outputs"
$table4 = @(
    @("VCA", "The finished sound"),
    @("M VCO, NOISE, MIXER", "The second oscillator, the noise, and the mixer"),
    @("EG1, EG2", "The two envelopes"),
    @("U MIX 1+2", "See The Small Mixer"),
    @("SEQ1 CV, SEQ2 CV", "The notes, 1 volt for an octave"),
    @("SEQ1 TRIG, SEQ2 TRIG", "A pulse for each step that is on"),
    @("CLOCK", "A pulse for every step")
)
Table @("Socket", "What it gives") $table4 @(120, 312)
P "CV 0 TO +5, at the bottom, makes the sequencers give only voltages from 0 up. The notes are then never below the pitch of the FREQUENCY knob. Default OFF."

H2 "The Small Mixer"
P "It has nothing to do with the sound until you patch it. U MIX 1 LVL sets how much of U MIX 1 comes through, default 50%, and U MIX 2 is added at full. Without a cable, U MIX 1 is the ring modulator. The result comes out of U MIX 1+2."

# -- 9. MIDI ---------------------------------------------------------------------------
H1 "9. MIDI"
P "You do not play a tune on it. A key moves the scale: middle C (note 60) is the scale from C, and with D the notes come from the scale from D. While the sequencers are stopped, each key also starts a sound. With Unquantized, a key does not change the notes."
P "How hard you play makes no difference. It answers to every MIDI channel, and to MIDI clock."

# -- 10. Presets and Saving ------------------------------------------------------------
H1 "10. Presets and Saving"
P "Your DAW project saves everything: the knobs, switches and cables, both patterns as they are at that moment, and the BUFFER. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too. Save your own work as a preset first if you want to keep it. It does not start or stop the sequencers."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table5 = @(
    @("A Simple Start", "Two steady patterns, and nothing that changes by itself"),
    @("Lost In The Labyrinth", "Slowly changing metal"),
    @("Dry Brushes", "Noisy drums that never repeat"),
    @("Celestial Conversations", "High voices that answer one another"),
    @("Spiral Enigma", "Very slow with HOST SYNC off. No scale"),
    @("Swirling Magenta", "Dark and turning, in a Japanese scale"),
    @("New Frontiers", "Steady tones that change shape"),
    @("Syndrums", "Two electronic drums. BLEND mixes them"),
    @("Telemechanical Birds", "Chirping machines"),
    @("Where You Lead Kicks Follow", "A kick and a lead"),
    @("Twinkle Toes", "Seven steps against eight, with changing notes"),
    @("The Ooze", "Both rows in a chain, and sliding pitches")
)
Table @("Preset", "What it is") $table5 @(150, 282)
P "In A Simple Start, turn up MOD > VCO FM AMT a little for vibrato. In Where You Lead Kicks Follow, EG1 DECAY is the kick and EG2 DECAY the lead."

# -- 11. In Omega Rack -----------------------------------------------------------------
H1 "11. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With HOST SYNC on, the steps follow the rack's play button and tempo, in the Standalone too."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments. SEQ1 CV and SEQ1 TRIG can play another synth."
P "See the Omega Rack manual for everything else."

# -- 12. Automation Reference ----------------------------------------------------------
H1 "12. Automation Reference"
P "Your DAW can automate every knob, switch and button. Most have the names on the panel. These are worth knowing:"
Bullet "Quantizer Scale: the small grey button."
Bullet "VCO SEQ1 Amount, VCW SEQ1 Amount and the like: the amount knobs, with the part they belong to in front."
Bullet "Buffer Save (press) and Buffer Recall (press): the two jobs of BUFFER."
Bullet "Names with (press): one click each time you switch them on. Names with (hold): on until you switch them off."
Bullet "CV Out Unipolar (CV 0 TO +5), Reset Jack Recalls Buffer, Oscillator Drift, Smooth Envelopes, Sync To Host and Host Steps Per Quarter: the settings at the bottom."
Bullet "The first cable of each input socket."
P "The steps themselves cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
