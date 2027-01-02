$ErrorActionPreference = "Stop"
# Builds "Omega 1601 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/seq1601/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).seq1601.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.seq1601 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Sixteen-Step Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a step sequencer with sixteen sliders, after a famous one of 1976. Each slider is the pitch of a step. You can play them as one line of sixteen, or as two lines of eight at once."
P "It makes no sound of its own. It plays other instruments, in one of two ways:"
Bullet "In Omega Rack, by patch cables to the synth or drum you want to play."
Bullet "In your DAW, by the MIDI notes it sends to another track."

Pic "The front panel." "seq1601.jpg"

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
Bullet "Click CHOOSE A DEVICE and add a MonoPoly. Do it again and add the 1601. It appears above the MonoPoly."
Bullet "Drag a cable from the 1601's QUANTIZED OUTPUT A socket to CV IN on the MonoPoly. This carries the pitch."
Bullet "Drag another from its CLOCKED GATE 1 OUT socket to TRIG IN on the MonoPoly. This plays each note."
Bullet "Click play on the rack bar, or press play in your DAW."
P "For a second synth, slide 16/1 to 8/2, and patch QUANTIZED OUTPUT B to its pitch."

H2 "In Bitwig"
Bullet "Load $name on an instrument track, and a synth on a second track."
Bullet "On the synth's track, put Bitwig's Note Receiver device in front of the synth. It is among the Routing devices. Choose the $name track as its source."
Bullet "Press play. The synth plays the steps, in time with your song."
P "Row A sends on MIDI channel 1 and row B on channel 2. To let only one of them through, put a Channel Filter device after the Note Receiver, and choose the channel. It is among the MIDI devices. So each row can have a synth of its own."

H2 "In Another DAW"
P "Put a synth on a second track, and set that track to take its MIDI notes from the $name track. Where you do this, and whether it is possible with a plugin's notes, depends on your DAW. A synth that listens to all channels plays both rows."

H2 "Now Try This"
Bullet "Move some of the tall sliders. Each one is the pitch of one step, and it lights up brightly while its step plays."
Bullet "Pull one of the small switches above them to the middle. That step is now a rest."
Bullet "Slide SEQUENTIAL to RANDOM."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
Bullet "STEP while it is stopped plays the next step for as long as you hold the button. You need only the mouse button for that."
Bullet "If the switch by START is at GATE, the sequencer runs only while you hold the button, so you cannot reach another control. Leave it at TRIG, the default: one click starts and the next one stops."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left: sixteen sliders, each with its small GATE ASSIGN switch. The status bar calls the sliders Step 1 to Step 16."
Bullet "Below them: 16/1 or 8/2, and SEQUENTIAL or RANDOM."
Bullet "Middle: STEP, RESET and the start button, and the three sliders of the clock."
Bullet "Top: the sync switches and the outputs for the gates."
Bullet "Right: the quantizers, which put the voltages in tune, and the outputs for the pitch."

H2 "Using the Controls"
Bullet "Sliders: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: drag them, or click the place you want."
Bullet "Buttons: click, or hold."
P "The MIDI OUT socket is only for show: MIDI goes through your DAW, or the devices you choose in the Standalone."

# -- 5. The Steps ----------------------------------------------------------------------
H1 "5. The Steps"

H2 "The Sliders"
P "A slider covers two octaves, in semitones. The lowest place is note 36, a low C, and the highest is note 60. The status bar shows how far up it is, in percent. One semitone is about 4%."

H2 "Gate Assign: Notes and Rests"
P "Each step has a switch with three places, called busses. There is an output at the top for each bus."
Bullet "Top, GATE BUS 1: the step plays its note. This is the default."
Bullet "Middle, GATE BUS 2: no MIDI note. Use it for a rest, or to play something else from the GATE BUS 2 socket."
Bullet "Bottom, GATE BUS 3: no MIDI note either. It can also change the order of the steps; see below."

H2 "Fewer Steps"
P "The switch between SKIP and RESET, right of the sliders, says what a step on GATE BUS 3 does:"
Bullet "SKIP: it is passed over, and takes no time."
Bullet "OFF: nothing more than on bus 2. This is the default."
Bullet "RESET: when it comes to that step, it goes back to the first one instead. For a line of twelve steps, put step 13 on GATE BUS 3 and set the switch to RESET."

H2 "One Row or Two"
Bullet "16/1, the default: one line of sixteen steps. It is row A."
Bullet "8/2: two lines at once. Steps 1 to 8 are row A, and 9 to 16 are row B. Each has a length of its own, if you use SKIP or RESET."

H2 "The Order"
P "SEQUENTIAL, the default, goes from left to right. RANDOM picks any step. It is not random twice: the same place in your song always plays the same steps, so an export sounds as you heard it. RANDOM leaves out the steps on GATE BUS 3, at SKIP and at RESET."

# -- 6. Start, Step and Reset ----------------------------------------------------------
H1 "6. Start, Step and Reset"
Bullet "The start button starts and stops it, and is lit while it plays. In a DAW it plays only while the song does, and the button lets you silence it or bring it back in time. In the Standalone it always opens stopped."
Bullet "STEP goes on by one step. While it is stopped, the note lasts for as long as you hold the button."
Bullet "RESET goes back to the first step. If it follows the song, it stays shifted until the song starts again or jumps."
P "The TRIG and GATE switch: at TRIG, one click starts and the next stops. At GATE, it runs while you hold the button, or while there is a voltage at START."

# -- 7. The Clock ----------------------------------------------------------------------
H1 "7. The Clock"
Bullet "CLOCK FREQ: 30 to 300 beats a minute, four steps to a beat. Default 120. It works only with the sequencer's own clock; see below. While it follows your DAW, CLOCK FREQ shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "FM: makes some steps go by faster, up to four times. Without a cable in CLOCK FM, these are the steps on GATE BUS 1. So you can write a rhythm: steps on bus 1 are short, and steps on bus 2 long. 0 to 100%, default 0. It too works only with its own clock."
Bullet "PULSE WIDTH: how much of each step a note lasts. 5 to 95%, default 50%."

H2 "What It Follows"
$table1 = @(
    @("INT", "Its own clock. CLOCK FREQ sets the speed. In a DAW it still starts and stops with the song"),
    @("USB", "Your song, four steps to a beat, and always on the step that belongs to that place. This is the default. In the Standalone there is no song, so it uses its own clock"),
    @("MIDI", "MIDI clock from another machine. Without any, it stands still"),
    @("TRIG", "Pulses at the SYNC IN socket. Without a cable, it stands still")
)
Table @("SYNC SOURCE", "What steps it") $table1 @(60, 372)
P "If MIDI clock arrives while it is at USB, it follows that."
P "SYNC DIVIDER says how the pulses at SYNC IN are counted, and SYNC OUT sends them at the same rate. The default is 1PPS."
$table2 = @(
    @("1PPS", "One pulse for each step"),
    @("2PPQ", "Two pulses for a beat, so two steps for each pulse"),
    @("24PPQ, 48PPQ", "24 or 48 pulses for a beat")
)
Table @("Place", "What it means") $table2 @(90, 342)

# -- 8. The Sockets --------------------------------------------------------------------
H1 "8. The Sockets"
P "The cables are for Omega Rack, where they lead to the other instruments. Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. An input takes up to four cables, added together, and an output can feed any number of inputs."

H2 "Outputs"
$table3 = @(
    @("QUANTIZED OUTPUT A, B", "The pitch of rows A and B, in semitones, 1 volt for an octave. Use these for a synth"),
    @("CLOCKED GATE 1 OUT", "A gate for each step on bus 1, as long as PULSE WIDTH says. Use this to play the synth"),
    @("GATE BUS 1, 2, 3", "On for the whole of each step on that bus. Two such steps in a row are one long gate"),
    @("POSITION 1 OUT", "On during step 1"),
    @("CLOCK OUT", "A gate for every step"),
    @("SYNC OUT", "Pulses for another sequencer or drum machine"),
    @("SEQUENCER OUTPUTS A, B", "The sliders as they are, 0 to 5 volts and not in tune. Good for a filter"),
    @("MIDI SWITCH OUT", "On while the sustain pedal of your MIDI keyboard is down. Patch it to START/STOP to start with your foot")
)
Table @("Socket", "What it gives") $table3 @(130, 302)
P "With 8/2, the gates are for both rows: they are on when the step of either row is on that bus."

H2 "Inputs"
$table4 = @(
    @("CV INPUT", "Moves both rows up or down, 1 volt for an octave"),
    @("INPUT A, INPUT B", "What the quantizers put in tune. Without a cable, that is the two rows. Any other voltage works too, from 0 to 5 volts"),
    @("START, STOP, START/STOP", "As the names say. A gate is enough"),
    @("STEP, RESET", "The same as the buttons. With STEP and the sequencer stopped, the voltages move on, but no gate sounds"),
    @("CLOCK FM", "Changes the speed, by as much as FM says"),
    @("PWM", "Adds to PULSE WIDTH. 10 volts is all of it"),
    @("SYNC IN", "Pulses to follow, with SYNC SOURCE at TRIG"),
    @("MULTIPLE", "Four sockets in a row. What goes into the first comes out of the other three")
)
Table @("Socket", "What it does") $table4 @(130, 302)

H2 "Two Patches to Try"
Bullet "One row moves the other: slide to 8/2 and patch QUANTIZED OUTPUT B to CV INPUT. Now row B transposes row A. The preset Row B Moves Row A does this."
Bullet "A drum on some steps only: patch GATE BUS 2 to a drum's trigger input, and put those steps on bus 2."

# -- 9. MIDI ---------------------------------------------------------------------------
H1 "9. MIDI"
P "A step on GATE BUS 1 sends a note. Row A is MIDI channel 1 and row B is channel 2. In 16/1 there is only row A. The note is the one at the quantized output, so CV INPUT moves it too. All notes have the same velocity."
P "MIDI clock, and its start and stop, work with SYNC SOURCE at USB or MIDI. The sequencer does not listen to notes."

# -- 10. Presets and Saving ------------------------------------------------------------
H1 "10. Presets and Saving"
P "Your DAW project saves everything: the sliders, the switches and the cables. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too, but it does not start or stop the sequencer. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table5 = @(
    @("Minor Walk", "A line of sixteen notes"),
    @("Rests On Bus 2", "A bass line with rests"),
    @("Two Rows, Two Lengths", "Eight steps against five, so the rows keep shifting"),
    @("Twelve Steps", "A line that goes back after twelve"),
    @("Skipped Beats", "A line that leaves out the steps on bus 3"),
    @("Pentatonic Dice", "Notes of one scale in random order, with rests"),
    @("Hurried Steps", "Its own clock, with short and long steps. Not in time with your song"),
    @("Row B Moves Row A", "Row A, moved about by row B")
)
Table @("Preset", "What it is") $table5 @(130, 302)

# -- 11. In Omega Rack -----------------------------------------------------------------
H1 "11. In Omega Rack"
P "It is in the Sequencers group of the rack's list, and goes in one of the sequencer slots, A to H. The panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SYNC SOURCE at USB it follows the rack's play button and tempo, in the Standalone too."
Bullet "The notes it sends do not reach the other slots. Use cables instead."
P "See the Omega Rack manual for everything else."

# -- 12. Automation Reference ----------------------------------------------------------
H1 "12. Automation Reference"
P "Your DAW can automate every slider and switch:"
Bullet "Step 1 to Step 16, and Step 1 Gate to Step 16 Gate."
Bullet "Rows (16/1 or 8/2), Order, and Gate Bus 3 Action (SKIP, OFF or RESET)."
Bullet "Clock Frequency, Clock FM and Pulse Width."
Bullet "Sync Source, Sync Divider and Start Mode (TRIG or GATE)."
Bullet "Step (press), Reset (press) and Start/Stop (press)."
Bullet "The first cable of each input socket."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
