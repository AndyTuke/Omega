$ErrorActionPreference = "Stop"
# Builds "Omega SQ-1 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/sq1/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).sq1.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.sq1 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Two-Row Step Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -----------------------------------------------------------------
H1 "1. Introduction"
P "$name is a small step sequencer: two rows of eight knobs, one knob for each step. Turn the knobs to make a tune, and choose one of eight ways to go through them, from two tunes at once to one long line or a random order."
P "It makes no sound of its own. It plays other instruments, in one of two ways:"
Bullet "In Omega Rack, by patch cables to the synth or drum you want to play."
Bullet "In your DAW, by the MIDI notes it sends to another track."

Pic "The front panel." "sq1.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card, which it needs to keep time, and the MIDI output that leads to the instrument you want to play."
P "You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
H2 "In Omega Rack"
Bullet "Click CHOOSE A DEVICE and add a MonoPoly. Do it again and add the SQ-1. It appears above the MonoPoly."
Bullet "Drag a cable from the SQ-1's CV A socket to CV IN on the MonoPoly. This carries the pitch."
Bullet "Drag another from its GATE A socket to TRIG IN on the MonoPoly. This plays each note."
Bullet "Click play on the rack bar, or press play in your DAW. The MonoPoly plays row A."
P "For row B, do the same from CV B and GATE B to a second synth. A drum needs only a gate: for example, GATE B to MIC 1 IN on the SDS-3."

H2 "In a DAW, on Its Own"
Bullet "Load $name on an instrument track."
Bullet "Put a synth on a second track, and set that track to take its MIDI notes from the $name track. Where you do this, and whether it is possible with a plugin's notes, depends on your DAW."
Bullet "Press play. The synth plays the steps, in time with your song."
P "Row A sends on MIDI channel 1 and row B on channel 2. A synth that listens to all channels plays both rows. To give each row a synth of its own, have one take only channel 1 and the other only channel 2."

H2 "Now Try This"
Bullet "Turn some step knobs. Each knob is the pitch of one step, and it lights up while its step plays."
Bullet "Click a few of the keys under the knobs. A dark key is a rest."
Bullet "Turn SEQUENCER MODE."
Bullet "Click the > arrow at the top of the window to hear the presets."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. It is worth watching here, because the keys have many jobs. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "SEQUENCER MODE, the large knob: how the steps are played."
Bullet "Rows A and B: a knob and a key for each step. This manual calls them A1 to A8 and B1 to B8, as the status bar does."
Bullet "MODE and its four lights: what the step keys do."
Bullet "FUNCTION: gives the step keys the jobs printed under them."
Bullet "SPEED, DUTY and the play key."
Bullet "The power button, round and black: the settings. It does not switch anything off."
Bullet "The sockets, along the top."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Keys: click. A right-click, or a click with Shift held, is a short cut to the jobs printed under them."

# -- 5. The Eight Modes ----------------------------------------------------------------
H1 "5. The Eight Modes"
P "SEQUENCER MODE has eight places. The table goes round from the left. The default is the fourth, both rows at once."
$modes = @(
    @("1  Zigzag line", "The rows take turns: A1, B1, A2, B2 and so on. 16 steps.", "Low notes on row A and high ones on row B give a bass line that jumps up and down."),
    @("2  Z shape", "All of row A, then all of row B. 16 steps.", "A long bass line. Make B the same as A, with a different ending."),
    @("3  Two double arrows", "Both rows at once, there and back. The first and last steps play once, so it takes 14 steps to come round.", "Set the knobs rising from left to right, for an arpeggio that goes up and down."),
    @("4  Two arrows", "Both rows at once, from left to right.", "Bass on row A, melody on row B."),
    @("5  CV, DUTY", "Row A is the tune. Row B's knobs set how long each note is.", "Mostly low knobs on row B, with one or two high: short, dry notes and a few long ones."),
    @("6  CV, SLIDE", "Row A is the tune. Row B's knobs set how slowly each step glides into the next.", "Turn up B4 only: one swoop, from step 4 to step 5."),
    @("7  CV, DUTY, RANDOM", "Row A in random order. Row B's knobs set how long each note is.", "Pick a scale and a few notes from it, for a tune that wanders."),
    @("8  RANDOM", "All 16 steps in random order.", "Set several knobs to the same note, and it comes up more often.")
)
Table @("Mark on the panel", "What plays", "Try") $modes @(92, 180, 160)
P "In modes 3 and 4 the rows are two separate tunes: row A at the CV A and GATE A sockets and row B at CV B and GATE B, each on its own MIDI channel."
P "In the other modes there is one tune. It comes out of both pairs of sockets, and its notes go out on row A's MIDI channel. Each pair keeps its own range, scale and transposition, so a second synth can play along a fifth higher, for example."
P "In modes 5, 6 and 7 the keys under row B's knobs have no effect on the tune."
P "The random modes are not random twice. The same place in your song always plays the same steps, so an export sounds as you heard it."

# -- 6. The Steps ----------------------------------------------------------------------
H1 "6. The Steps"
H2 "MODE: Four Jobs for the Step Keys"
P "Click MODE to go to the next job. The light shows which one you are on."
Bullet "GATE ON/OFF: lit steps play, and dark ones are rests. The time of a rest still passes. Default all on."
Bullet "ACTIVE STEP: dark steps are left out, and the sequence gets shorter. Default all on."
Bullet "SLIDE: a lit step glides into the one after it. The glide takes half a step. Default all off."
Bullet "STEP JUMP: click a key and the sequence goes to that step at once. The keys show the steps playing now. If the sequencer is stopped, it starts from there. If your DAW is stopped, the step sounds for as long as you hold the key."
P "To put every step back to its default for the job you are on, right-click MODE (CLEAR)."
P "In modes 3 and 4 each row leaves out its own steps, so the rows can have different lengths. Switch A8 off in ACTIVE STEP, and row A plays seven steps against row B's eight."
P "In mode 6 row B's knobs set the glides, and the SLIDE keys have no effect. You hear glides only through a cable. A MIDI note goes straight to its pitch."

H2 "SPEED, DUTY and Play"
Bullet "SPEED: 30 to 300 BPM, default 120. It is used only when there is nothing else to follow; see Tempo and Sync."
Bullet "DUTY: how much of each step a note lasts, from short and dry to nearly joined up. 5 to 95%, default 50%. In modes 5 and 7 row B's knobs do this instead."
Bullet "Play (the pale yellow key): starts and stops the sequencer. In a DAW it plays only while the song does, and the key lets you silence it or bring it back in time."

# -- 7. Range, Scale and Transpose -----------------------------------------------------
H1 "7. Range, Scale and Transpose"
P "These are the blue-grey words under the step keys. The upper row of keys sets CV A, and the lower row CV B. There are two ways to reach them:"
Bullet "Click FUNCTION, and it lights. The step keys now show and change these settings. Click FUNCTION again when you are done."
Bullet "Or just right-click the key."
P "They change the MIDI notes as well as the sockets."

H2 "RANGE: How Far the Knobs Reach"
Bullet "1V: one octave. 2V: two octaves. 5V: five octaves. Default 2V."
Bullet "Pressing the lit one again gives 8V, for synths that work in hertz per volt instead of a volt for each octave. All three keys light. Press any of them to go back."
P "A small range makes it easier to find a note; a large one gives bigger leaps."

H2 "BEHAVIOR: The Scale"
Bullet "LINEAR: no scale. The knobs move smoothly, so notes can be out of tune. This is useful for a filter. MIDI notes still go to the nearest semitone."
Bullet "MINOR and MAJOR: only the notes of that scale, starting from C."
Bullet "CHROMA: every semitone. This is the default."
Bullet "Pressing the lit one again changes to a scale of your own, and the key blinks. There is one on each of the four keys; see Scales of Your Own. Press it once more to go back."

H2 "TRANSPOSE: The Keys as a Piano"
P "Right-click TRANSPOSE in row A or row B, or click FUNCTION first and then the key. The step keys become one octave of a piano, with the black notes in the upper row:"
$piano = @(
    @("Upper row (A)", "", "", "C#", "D#", "", "F#", "G#", "A#"),
    @("Lower row (B)", "", "C", "D", "E", "F", "G", "A", "B")
)
Table @("Key", "1", "2", "3", "4", "5", "6", "7", "8") $piano @(88, 43, 43, 43, 43, 43, 43, 43, 43)
Bullet "Click a note to move the tune up to it. C is no change, and B is 11 semitones up. The notes you can use glow faintly, and the one chosen is bright."
Bullet "Click the same TRANSPOSE key again to go an octave lower. It blinks, and the notes now go from 12 semitones down (C) to 1 down (B). Click it once more to go back up."
Bullet "Click the other TRANSPOSE key to transpose the other row."
Bullet "Click FUNCTION when you are done."
P "The scale moves with it. Choose MAJOR, then transpose to D, and the tune is in D major."

# -- 8. The Power Button ---------------------------------------------------------------
H1 "8. The Power Button"
P "Each click on the power button goes on to the next of these pages, and then back to the steps. FUNCTION, which stays lit meanwhile, takes you straight back. The sequence plays on."
$pages = @(
    @("1  Settings", "The upper two are lit"),
    @("2  MIDI channel", "The lower two are lit"),
    @("3  Scales of your own", "One blinks, for the scale you are changing")
)
Table @("Page", "The four lights beside MODE") $pages @(172, 260)

H2 "Settings"
P "The upper row of keys switches these. All are lit to begin with, except A1."
$settings = @(
    @("A1", "Does nothing here", ""),
    @("A2", "GATE: a gate goes up while a note sounds", "It goes down instead"),
    @("A3", "SYNC: sync pulses go up, in and out", "They go down instead"),
    @("A4", "TEMPO: follows your song or MIDI clock", "SPEED sets the tempo"),
    @("A5", "MIDI NOTES: sends its notes, and plays those that come in", "Neither. The sockets still work"),
    @("A6", "MIDI START / STOP: follows these messages", "Ignores them")
)
Table @("Key", "Lit", "Dark") $settings @(40, 232, 160)
P "The lower row sets how long a step is, and how many steps it takes for each pulse at SYNC IN. Default B6."
$lengths = @(
    @("Two steps for each pulse", "B1", "B2", "B3"),
    @("One step for each pulse", "B4", "B5", "B6")
)
Table @("At SYNC IN", "Quarter note", "Eighth note", "Sixteenth note") $lengths @(150, 94, 94, 94)

H2 "MIDI Channel"
P "The keys are the channels, 1 to 8 along the upper row and 9 to 16 along the lower. Click one for row A. Row B is always on the channel after it. Default 1, so row B is on 2."

H2 "Scales of Your Own"
P "There are four, and each can have any notes you like. The step keys are a piano, as with TRANSPOSE. Click a note to put it in the scale or take it out: bright notes are in, and faint ones are out."
P "Click MODE to go to the next scale. To go straight to this page from the steps, click FUNCTION, then the power button."
$scales = @(
    @("1", "LINEAR", "Minor pentatonic"),
    @("2", "MINOR", "Major pentatonic"),
    @("3", "MAJOR", "Dorian"),
    @("4", "CHROMA", "Harmonic minor")
)
Table @("Scale", "Its key", "Starts as") $scales @(60, 142, 230)
P "To use one, click FUNCTION, then its key in row A or B until it blinks. For example, click LINEAR twice for scale 1; once is enough if LINEAR is already lit. Click FUNCTION again when you are done. A scale with no notes in it works like LINEAR."
P "The scales are saved with your project and in presets."

# -- 9. Tempo and Sync -----------------------------------------------------------------
H1 "9. Tempo and Sync"
Bullet "In a DAW: it follows the tempo and the place in the song. Start anywhere and it plays the step that belongs there. While it follows your DAW, SPEED shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "At its own tempo in a DAW: click the power button, then A4 so that it goes dark. SPEED now sets the tempo. It still starts and stops with the DAW, but always from the first step."
Bullet "In the Standalone: click play. It runs at SPEED, or follows MIDI clock if some comes in. It always opens stopped."
Bullet "With a cable in SYNC IN: it moves on at each pulse, whatever else is chosen. It still has to be playing."
P "To keep another sequencer in step, patch SYNC OUT to its clock input. It gives a short pulse at the start of every step."

# -- 10. The Sockets -------------------------------------------------------------------
H1 "10. The Sockets"
P "The cables are for Omega Rack, where they lead to the other instruments. In the plugin on its own there is nothing else to patch to."
Bullet "Drag from one socket to another to patch a cable."
Bullet "Drag a plug to move it. Drop it away from any socket to unplug it."
Bullet "An input takes up to four cables, added together. An output can feed any number of inputs."
Bullet "Right-click a socket to change a cable's colour or unplug it."
$sockets = @(
    @("CV A, CV B (outputs)", "The pitch, at a volt for each octave, or in hertz per volt at 8V. It can also move a filter, or anything else with a CV input."),
    @("GATE A, GATE B (outputs)", "10 V while a note sounds, and 0 V between notes."),
    @("SYNC IN", "A pulse of more than 2.5 V moves the sequence on."),
    @("SYNC OUT", "A pulse of 5 V at each step."),
    @("MIDI IN, MIDI OUT", "Only for show: MIDI goes through your DAW, or the devices you choose in the Standalone.")
)
Table @("Socket", "What it does") $sockets @(140, 292)

# -- 11. MIDI --------------------------------------------------------------------------
H1 "11. MIDI"
H2 "Notes Out"
P "Each step that plays sends a note, as long as DUTY says. The lowest place of a knob is note 36, a low C, before any transposition (at 8V it is 24, an octave lower). Each octave adds 12. All notes have the same velocity."

H2 "MIDI to CV: Playing by Keyboard"
P "While the sequencer stands still, you can play a synth in the rack from a MIDI keyboard through the SQ-1, even one that has no MIDI of its own. Notes on row A's channel come out of CV A and GATE A, and notes on row B's channel out of CV B and GATE B."
Bullet "Note 36 gives 0 V, and each octave above it adds 1 V. At 8V it is hertz per volt instead: note 36 gives 1 V, and each octave doubles it. If you hold several keys, the last one counts."
Bullet "The knobs, scales and transposition have no effect on it."
Bullet "To use it while the song plays, stop the SQ-1 with its own play key."
P "In the rack, play on the MIDI channel set on the slot's rail (channel 9 for slot A): the notes go to row A. To play row B as well, see In Omega Rack."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the knobs, the step keys, the settings, your scales and the cables. A preset holds the same things, so you can use them in another project."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting tune, Save as new, Delete, and Show preset folder."
Bullet "SAVE: saves the present settings as a preset, and asks for a name."
P "Loading a preset replaces all of this, your scales and MIDI channel too. It does not start or stop the sequencer. Save your own work as a preset first if you want to keep it."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$presets = @(
    @("Bass And Bells", "4", "A bass line, with a higher part over it"),
    @("Sixteen Steps Down", "2", "A long bass line, with rests and two slides"),
    @("Hocket", "1", "Low and high notes that answer each other"),
    @("Seven Over Five", "4", "Seven steps against five, so the rows keep shifting"),
    @("There And Back Again", "3", "One row climbs while the other falls, and then they turn round"),
    @("Long And Short", "5", "Short notes with a few long ones among them"),
    @("Rubber Band", "6", "Wide leaps, some of them stretched into glides"),
    @("Dice In Minor", "7", "A minor scale in random order"),
    @("Lucky Pentatonic", "8", "Random notes from scale 1, the minor pentatonic")
)
Table @("Preset", "Mode", "What it is") $presets @(130, 42, 260)
P "Rubber Band needs a cable to the synth's pitch input: by MIDI you do not hear its glides."

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Sequencers group of the rack's list, and goes in one of the sequencer slots, A to H. The panel works as it does here, and uses the same presets. These points are different:"
Bullet "It follows the rack's play button and tempo, in the Standalone too. With TEMPO dark in its settings it keeps to SPEED, but still starts and stops with the rack."
Bullet "The notes it sends do not reach the other slots. Use cables instead."
Bullet "For MIDI to CV, notes on the slot's channel play row A. To play both rows, set the slot's MIDI to All: notes on channel 1 then play row A, and notes on channel 2 row B. The drum machine or synth in slot 1 also listens to channel 1, and slot 2 to channel 2. If you do not want them to play as well, give the SQ-1 a channel that no other slot uses."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "Step A1 to Step B8, Speed, Duty and Sequencer Mode."
Bullet "For each step: Gate, Active Step and Slide, for example Slide A3."
Bullet "For CV A and CV B: Range, Behavior and Transpose, for example CV A Transpose."
Bullet "Custom Scale 1 to 4. These are better set on the panel."
Bullet "Step Length, Gate Polarity, Sync Polarity, Tempo Source, MIDI Notes, MIDI Start/Stop and MIDI Channel."
Bullet "Play/Stop (press), and Step Jump (1 to 16; 0 is no key)."
Bullet "The first cable of SYNC IN, as SYNC IN cable."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
