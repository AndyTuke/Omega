$ErrorActionPreference = "Stop"
# Builds "Omega BQ-10 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/bq10/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).bq10.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.bq10 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Three-Row Step Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a step sequencer with three rows of eight knobs, after a famous one of 1978. Rows A and B are for tunes: one long line, two at once, or in random order. Row C moves something else in time, such as a filter."
P "It makes no sound of its own. It plays other instruments, in one of two ways:"
Bullet "In Omega Rack, by patch cables to the synth or drum you want to play."
Bullet "In your DAW, by the MIDI notes it sends to another track."

Pic "The front panel." "bq10.jpg"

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
Bullet "Click CHOOSE A DEVICE and add a MonoPoly. Do it again and add the BQ-10. It appears above the MonoPoly."
Bullet "Drag a cable from the BQ-10's CH A VOLT OUT socket to CV IN on the MonoPoly. This carries the pitch."
Bullet "Drag another from its MULTIPLE TRIG OUT socket to TRIG IN on the MonoPoly. This plays each note."
Bullet "Click play on the rack bar, or press play in your DAW."
P "To let row C open the filter, drag a third cable from CH C VOLT OUT to a cutoff socket of a synth that has one."

H2 "In Bitwig"
Bullet "Load $name on an instrument track, and a synth on a second track."
Bullet "On the synth's track, put Bitwig's Note Receiver device in front of the synth. It is among the Routing devices. Choose the $name track as its source."
Bullet "Press play. The synth plays the steps, in time with your song."
P "To begin with, both rows take turns and send on MIDI channel 1. When they play together, row A sends on channel 1 and row B on channel 2; see Sequence Mode. To let only one of them through, put a Channel Filter device after the Note Receiver, and choose the channel. It is among the MIDI devices. So each row can have a synth of its own."

H2 "In Another DAW"
P "Put a synth on a second track, and set that track to take its MIDI notes from the $name track. Where you do this, and whether it is possible with a plugin's notes, depends on your DAW. A synth that listens to all channels plays both rows."

H2 "Now Try This"
Bullet "Turn some knobs in rows A and B. Each one is the pitch of one step. The lights show the step and the row that plays."
Bullet "Turn SEQUENCE MODE one place to the left, to the sign that goes there and back, and then to the others."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
P "Nothing on this panel needs two controls at once. STEP while it is stopped plays the next step for as long as you hold the button."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left: the start button, STEP, the clock, SEQUENCE MODE, and three knobs for the notes."
Bullet "Middle: three rows of eight knobs, a light for each step, and a trigger output below each."
Bullet "Top: the sockets and switches for keeping time."
Bullet "Right: four small helpers for voltages."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: drag them, or click the place you want."
Bullet "Buttons: click, or hold."
P "The MIDI OUT socket is only for show: MIDI goes through your DAW, or the devices you choose in the Standalone."

# -- 5. The Rows -----------------------------------------------------------------------
H1 "5. The Rows"
P "The knobs of rows A and B are the pitches. The status bar calls them Step A1 to Step A8, and so on."
P "Row C sends no notes. Its voltage comes out of CH C VOLT OUT. It always goes from left to right, whatever order the notes have."

H2 "The Range Switches"
P "The switch before each row says how far its knobs reach:"
$table1 = @(
    @("1V", "One octave"),
    @("2V", "Two octaves. This is the default for rows A and B"),
    @("5V", "Five octaves. This is the default for row C"),
    @("8V (Hz/V)", "For the few synths that work in hertz per volt instead of a volt for each octave")
)
Table @("Place", "What it means") $table1 @(90, 342)
P "A small range makes it easier to find a note. The knobs move smoothly: a MIDI note goes to the nearest semitone, but the voltage does not. By cable, tune each knob by ear. With 2V, one semitone is about 4% of the knob, which you can read in the status bar."
P "The lowest place of a knob is note 36, a low C."

# -- 6. Sequence Mode ------------------------------------------------------------------
H1 "6. Sequence Mode"
P "The knob has eight places. The table goes round from the left."
$table2 = @(
    @("Loop, dotted", "Row A from left to right, then row B from right to left. By hand: it waits for STEP"),
    @("Loop", "The same, by itself"),
    @("Straight arrow", "Rows A and B at the same time, as two tunes of eight steps"),
    @("Z, dotted", "Row A, then row B, both from left to right. By hand: it waits for STEP"),
    @("Z", "The same, by itself: one line of sixteen steps. This is the default"),
    @("Z with an end", "The same once, and then it stops. Click the start button to play it again"),
    @("Zigzag", "The rows take turns: A1, B1, A2, B2 and so on"),
    @("RANDOM", "Any of the sixteen steps")
)
Table @("Sign", "What plays") $table2 @(118, 314)
P "With the straight arrow, each row has its own socket and its own MIDI channel. In all the other modes there is one tune. It comes out of CH A VOLT OUT, and its notes are on MIDI channel 1."
P "RANDOM is not random twice: the same place in your song always plays the same steps, so an export sounds as you heard it."
P "The two dotted signs move on only when you click STEP, or with a pulse at the STEP socket. The note lasts for as long as you hold the button."

H2 "A Shorter Line"
P "Patch the trigger output of a step to RESET TRIG IN. When the sequencer comes to that step, it goes back to the first at once. For five steps, use the output of step 6. The preset Five Steps does this."

# -- 7. Playing ------------------------------------------------------------------------
H1 "7. Playing"
Bullet "The start button starts and stops it, and is lit while it plays. In a DAW it plays only while the song does, and the button lets you silence it or bring it back in time. In the Standalone it always opens stopped."
Bullet "STEP goes on by one step, in every mode."
Bullet "DUTY: how much of each step a note lasts. 10 to 90%, default 50%."
Bullet "PORTAMENTO A and B: the pitch glides from step to step, up to a second or two. The knobs belong to the sockets CH A and CH B. You hear it only by cable, not in the MIDI notes. 0 to 100%, default 0."

# -- 8. The Clock ----------------------------------------------------------------------
H1 "8. The Clock"
P "The knob goes from SLOW to FAST, 20 to 500 beats a minute, with four steps to a beat. Default 120. It works only with the sequencer's own clock. While it follows your DAW, the knob shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."

H2 "What It Follows"
$table3 = @(
    @("INT", "Its own clock. The clock knob sets the speed. In a DAW it still starts and stops with the song"),
    @("USB", "Your song, four steps to a beat, and always on the step that belongs to that place. This is the default. In the Standalone there is no song, so it uses its own clock"),
    @("MIDI", "MIDI clock from another machine. Without any, it stands still"),
    @("TRIG", "Pulses at the SYNC IN socket. Without a cable, it stands still")
)
Table @("SYNC SOURCE", "What steps it") $table3 @(60, 372)
P "If MIDI clock arrives while it is at USB, it follows that."
P "SYNC DIVIDER says how the pulses at SYNC IN are counted, and SYNC OUT sends them at the same rate. The default is 1PPS."
$table4 = @(
    @("1PPS", "One pulse for each step"),
    @("2PPQ", "Two pulses for a beat, so two steps for each pulse"),
    @("24PPQ, 48PPQ", "24 or 48 pulses for a beat")
)
Table @("Place", "What it means") $table4 @(90, 342)

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
P "The cables are for Omega Rack, where they lead to the other instruments. Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. An input takes up to four cables, added together, and an output can feed any number of inputs."

H2 "Outputs"
$table5 = @(
    @("CH A, B, C VOLT OUT", "The voltage of each row"),
    @("MULTIPLE TRIG OUT", "A trigger for every step, as long as DUTY says. Use this to play the synth"),
    @("1 to 8", "A trigger for that step alone. Good for a drum on some steps only"),
    @("SYNC OUT", "Pulses for another sequencer or drum machine")
)
Table @("Socket", "What it gives") $table5 @(130, 302)
P "The TRIG LEVEL switch sets the triggers to 5 or 10 volts. Default 10V."

H2 "Inputs"
$table6 = @(
    @("STEP, START/STOP", "The same as the buttons"),
    @("RESET TRIG IN", "Back to the first step"),
    @("LINEAR IN", "Sets the speed of the clock in place of the knob. 0 volts is SLOW and 5 volts FAST"),
    @("x2-VOLT, /2-VOLT", "Each volt doubles the speed, or halves it"),
    @("SYNC IN", "Pulses to follow, with SYNC SOURCE at TRIG")
)
Table @("Socket", "What it does") $table6 @(130, 302)
P "LINEAR IN, x2-VOLT and /2-VOLT work only with the sequencer's own clock."

# -- 10. The Four Helpers --------------------------------------------------------------
H1 "10. The Four Helpers"
P "These sit at the right. They do nothing until you patch something into them."
Bullet "TRIGGER PROCESSOR: there are two. Anything above 2.5 volts at the INPUT gives a strong trigger of 15 volts at the OUTPUT. With the switch at REVERSE, the output is high when the input is low."
Bullet "LOG AMP: turns a hertz per volt pitch into a volt for each octave."
Bullet "ANTILOG AMP: the other way round. In both, FREQUENCY moves the pitch up to 2 octaves down or up, and WIDTH makes the octaves smaller or larger. In the middle, the default, both leave it right."
Bullet "ADDING AMP: adds two voltages. The two LEVEL knobs set how much of each. 0 to 100%, default 0. Without a cable, CH 1 is a steady +5 volts and CH 2 a steady -5 volts, so the knobs give a voltage you set by hand."
P "For example, to let row C move the tune: patch CH A VOLT OUT to CH 1 and CH C VOLT OUT to CH 2 of the ADDING AMP, turn CH 1 LEVEL to full and CH 2 LEVEL to taste, and take the pitch from its output."

# -- 11. MIDI --------------------------------------------------------------------------
H1 "11. MIDI"
P "Each step sends a note, as long as DUTY says. Row A is MIDI channel 1, and row B is channel 2 when both play at once. In the other modes everything is on channel 1. Row C sends none. All notes have the same velocity."
P "MIDI clock, and its start and stop, work with SYNC SOURCE at USB or MIDI. The sequencer does not listen to notes."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the knobs, the switches and the cables. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too, but it does not start or stop the sequencer. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table7 = @(
    @("Sixteen Down Low", "A bass line of sixteen steps"),
    @("There And Back", "Up through row A and down through row B"),
    @("Question And Answer", "Low and high notes that take turns"),
    @("Two Voices And A Filter", "Two tunes at once, and row C for a filter"),
    @("Five Steps", "Two tunes of five steps"),
    @("Slides", "Long, gliding notes. The glides need a cable"),
    @("Lucky Dip", "Random order"),
    @("Clock Pushed By C", "Its own clock, with row C making some steps faster. Not in time with your song")
)
Table @("Preset", "What it is") $table7 @(130, 302)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Sequencers group of the rack's list, and goes in one of the sequencer slots, A to H. The panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SYNC SOURCE at USB it follows the rack's play button and tempo, in the Standalone too."
Bullet "The notes it sends do not reach the other slots. Use cables instead."
P "See the Omega Rack manual for everything else."

# -- 14. Automation Reference ----------------------------------------------------------
H1 "14. Automation Reference"
P "Your DAW can automate every knob and switch:"
Bullet "Step A1 to Step C8, and Channel A, B and C Voltage (the range switches)."
Bullet "Sequence Mode, Clock Generator, Duty, Portamento A and Portamento B."
Bullet "Sync Source, Sync Divider and Trigger Level."
Bullet "Trigger Processor 1 and 2, and the knobs of the Log Amp, the Antilog Amp and the Adding Amp."
Bullet "Step (press) and Start/Stop (press)."
Bullet "The first cable of each input socket."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
