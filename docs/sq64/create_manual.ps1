$ErrorActionPreference = "Stop"
# Builds "Omega SQ-64 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/sq64/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).sq64.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.sq64 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("64-Step Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a sequencer with 64 pads. It plays three tunes and sixteen drum sounds at once, and keeps sixteen patterns for each of them."
P "It makes no sound of its own. It plays other instruments, in one of two ways:"
Bullet "In Omega Rack, by patch cables to the synth or drum you want to play."
Bullet "In your DAW, by the MIDI notes it sends to another track."
P "A new one is empty, so it plays nothing until you choose a preset or write something. The patterns in the presets are our own."

Pic "The front panel." "sq64.jpg"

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
Bullet "Click CHOOSE A DEVICE and add a MonoPoly. Do it again and add the SQ-64. It appears above the MonoPoly."
Bullet "Drag a cable from the SQ-64's A PITCH socket to CV IN on the MonoPoly. This carries the pitch."
Bullet "Drag another from its A GATE socket to TRIG IN on the MonoPoly. This plays each note."
Bullet "Choose a preset with the > arrow at the top of the SQ-64."
Bullet "Click play on the rack bar, or press play in your DAW."
P "For track B and track C, do the same from their own sockets to two more synths. For the drums, take sockets D 1 to D 8 to the trigger sockets of a drum machine."

H2 "In a DAW, on Its Own"
Bullet "Load $name on an instrument track, and choose a preset with the > arrow at the top of its window."
Bullet "Put a synth on a second track, and set that track to take its MIDI notes from the $name track. Where you do this, and whether it is possible with a plugin's notes, depends on your DAW."
Bullet "Press play. The synth plays the notes, in time with your song."
P "Tracks A, B and C send on MIDI channels 1, 2 and 3, and the drums on channel 10. To give each track a synth of its own, have each synth take only its own channel."

H2 "Now Try This"
Bullet "Click A, B, C or D at the left to see that track over all 64 pads. Click the same key again to see a row for each track."
Bullet "Click GATE, then click some pads. A red pad is a step that plays."
Bullet "Click SHIFT, then the pad above RAND. in one of the rows. That track now plays its steps in a random order. Do the same again to put it right."

H2 "Your First Pattern"
Bullet "Choose the Empty preset, and click play so that you hear what you do."
Bullet "Click A, and once more if the pads show rows for four tracks. All the pads are now track A, and its sixteen steps are the top row."
Bullet "Click PITCH, then the first pad. It stays held, and its light shows it."
Bullet "Turn the first knob under the screen, NOTE. The step gets a note and switches on."
Bullet "Click another pad and give it a note in the same way. Do this for a few steps."
Bullet "Click GATE, and click a step to switch it off, or on again."
Bullet "Turn the first knob, with no step held: this is STEPS, the length of the pattern."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "The strip at the top: the sockets."
Bullet "Left: TAP, TEMPO and SWING, then REC, STOP and PLAY."
Bullet "The screen, with four knobs beside it. They have no names of their own, because their jobs change: the screen shows what each one does now, and its value. This manual counts them from the left."
Bullet "CONTROL, GATE, PITCH, MOD and LOOP choose what the pads show. GLOBAL, PROJECTS and PATTERNS are for settings and for choosing."
Bullet "1, 2, 3 and 4 choose which sixteen steps you see. They also answer questions on the screen."
Bullet "A, B, C and D choose a track."
Bullet "64 pads in four rows of sixteen. The words under them are what they do after SHIFT."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel."
Bullet "Keys and pads: click. Drag across pads to change several at once."
Bullet "To hold a key or a pad down, right-click it. It stays down until you right-click it again or choose another key. This manual says hold wherever the original has you keep a finger on it."
Bullet "SHIFT: click it, and it stays down until you click it again. The Shift key of your computer does the same for as long as you press it."
P "The screen shortens long names to five letters."

H2 "One Track, or All Four"
P "Everything on the pads can be seen in two ways."
Bullet "One track over all the pads: click its key, A to D. The top row is steps 1 to 16, and the bottom row steps 49 to 64."
Bullet "A row for each track: click the same key again. The rows are A, B, C and D from the top, and each shows sixteen steps. Click 1 to 4 for steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64."
P "A red pad is a step that plays. The white one is where the track is now."
P "Track D is sixteen drums, and the pads show one of them. To choose it, hold D and click one of the sixteen pads on the left, or click it in the keyboard view (see Pitch)."

# -- 5. Steps: GATE --------------------------------------------------------------------
H1 "5. Steps: GATE"
P "Click GATE. Now a click on a pad switches a step on or off, and a drag does several. A pattern has 64 steps, but it plays only as many as STEPS says, sixteen in a new one. Click a pad past that, and the screen reminds you of the length."
P "A step that is on but has no note plays the last note before it."

H2 "Knobs for the Whole Pattern"
$table1 = @(
    @("STEPS", "How many steps the pattern has, 1 to 64", "16"),
    @("ROTAT", "Moves all the steps earlier or later", "-"),
    @("FILL", "Switches on empty steps, spread evenly, from 0 to 100% of them", "0%"),
    @("SLIDE", "The shape of a slide between two notes: LIN, LOG or EXP", "LIN")
)
Table @("Knob", "What it does", "Default") $table1 @(90, 262, 80)
P "With SHIFT down, STEPS moves by four and ROTAT by a whole beat."

H2 "Knobs for One Step"
P "Hold one or more steps with the right button, all of the same track. The knobs now set those steps only."
$table2 = @(
    @("LEN", "How long the note lasts, 0 to 100% of the step. Past that: TIE joins it to the next step, and SL1 to SL100 also slide to the next note, faster or slower", "50%"),
    @("OFFS", "Plays the step earlier or later, -50 to +49% of a step", "0%"),
    @("PLAY", "How often it plays: 5 to 100% by chance, or by turns", "100%"),
    @("SLICE", "Strikes the step 2 to 16 times. FLT keeps them equally loud, DN gets softer and UP louder", "OFF")
)
Table @("Knob", "What it does", "Default") $table2 @(90, 262, 80)
P "The turns of PLAY are past 100%, and show as a row of x and -. For example, x- plays the first time round and rests the second, and ---x plays only the fourth time."
P "You only hear a slide through the PITCH socket. MIDI notes go straight to their pitch."
P "A quick way to tie: hold GATE with the right button and click the steps. Right-click GATE again when you have finished."

# -- 6. Pitch --------------------------------------------------------------------------
H1 "6. Pitch"
P "Click PITCH. A click on a pad holds that step, and the knobs change its notes. Tracks A, B and C can have up to eight notes on each step. The drums have no pitch, so for D the screen says ONLY A-C."

H2 "Knobs for One Step"
Bullet "NOTE: turns a note up or down. If the step has none, this adds one. Turn it below the lowest note to take the note away."
Bullet "SEL: which of the step's notes you are changing. One past the last adds a new note, for a chord."
Bullet "TRANS: moves all the step's notes together."
Bullet "INV: puts the lowest note an octave up, or the highest an octave down, so the chord stays the same but sits differently."

H2 "Knobs for the Whole Pattern"
$table3 = @(
    @("TRANS", "Moves the whole pattern up or down", "0"),
    @("MODE", "MONO plays only the lowest note of a chord, CHORD plays them all, ARP plays them one after another", "CHORD"),
    @("SCALE", "The scale the notes keep to", "EQUAL"),
    @("GATE", "Whether a step switches on when you give it a note", "ON")
)
Table @("Knob", "What it does", "Default") $table3 @(90, 262, 80)
P "With SHIFT down there are four more:"
$table4 = @(
    @("OCT", "Moves it by octaves", "0"),
    @("ARP", "How many notes of the chord ARP plays in a step, 1x to 4x", "1x"),
    @("ROOT", "The key of the scale", "C"),
    @("KEYS", "Moves the keyboard on the pads, 2 octaves down or up", "0")
)
Table @("Knob", "What it does", "Default") $table4 @(90, 262, 80)
P "The scales are EQUAL (every note), MAJOR, MINOR, DORIAN, PHRYGIAN, LYDIAN, MIXOLYD, LOCRIAN, HARM.MIN, MELO.MIN, WHOLE, BLUES, JAPAN, MIN.PENTA and MAJ.PENTA."

H2 "The Pads as a Keyboard"
P "Click PITCH a second time. The top row now shows the sixteen steps of the part you chose with 1 to 4, and the three rows under it are a keyboard. PITCH again goes back."
Bullet "To hear a note, click a key while the sequencer stands still."
Bullet "To write notes, click a step in the top row, then the keys. A key puts its note in the step, or takes it out. Right-click more steps to set them together."
Bullet "A, B, C and D choose which track you play."
P "To reach steps 17 to 64 here, click the track's key at the left first until the pads show a row for each track, then go back to the keyboard. While one track is on all the pads, 1 to 4 do nothing in this view."
P "While the sequencer plays, the keys do not sound at first: they transpose. C3, the lowest key when KEYS is at 0, leaves the tune as it is. The key above it moves the tune up by a semitone, and so on. If you would rather play along, change KEYBOARD, DO in the global settings."

H2 "The Pads as Drums"
P "For track D, the keyboard view is a set of drum pads. The sixteen on the left are the sixteen drums, number 1 at the top left. Click one to hear it and to choose it. The pads on the right are its steps. The knobs are those of GATE. DRUMPAD in the global settings has three other ways to lay them out, one with three loudnesses for each drum."

# -- 7. Movement: MOD ------------------------------------------------------------------
H1 "7. Movement: MOD"
P "Each track, and each drum, also has a value for every step. By MIDI it is how hard the note is struck. At the MOD socket it is a voltage, for a filter or anything else you patch it to."
P "Click MOD. A click on a pad holds the step, and the knobs set it:"
Bullet "VALUE: 0 to 127, normally 100."
Bullet "RPROB: how likely it is that the value is a little different each time."
Bullet "RANGE: how far it may stray."
P "With no step held, ALL moves every value, ROTAT moves them all earlier or later, RPROB is for every step, and SHAPE decides how one value goes to the next: NONE jumps, LIN and EXP glide."
P "With SHIFT down, ALL moves in larger steps, ROTAT by a beat, RANGE is for every step, and MIDI chooses what is sent: VELO, or a controller, CC0 to CC127. With a controller, the notes all go out at velocity 100."

# -- 8. Playing with a Track -----------------------------------------------------------
H1 "8. Playing with a Track"

H2 "Directions and Speeds"
P "Click SHIFT. The pads in the four columns at the left mute the drums, and the others do what is printed under them, for the track of their row."
$table5 = @(
    @("REVERSE", "Plays backwards"),
    @("BOUNCE", "Plays forwards, then backwards"),
    @("STOCH.", "Wanders from step to step. Every time you switch it on it wanders differently"),
    @("RAND.", "Plays the steps in any order"),
    @("1/32 to 1/4", "How long a step is. A new pattern has 1/16"),
    @("TRIPLETS", "Three steps in the time of two"),
    @("RESYNC.", "Puts the track back where it would have been"),
    @("POLYRHYTHM", "The track goes round at its own length. Without it, every track starts again when the longest one does"),
    @("CLEAR", "Empties the pattern, but keeps its settings. Click it again to undo that")
)
Table @("Pad", "What it does") $table5 @(110, 322)
P "With one track on all the pads, use the row that belongs to it. Click SHIFT again when you have finished."

H2 "Mutes"
Bullet "SHIFT, then A, B, C or D: silences the track, or brings it back. This does not work while the pads are a keyboard or show the chains."
Bullet "SHIFT, then one of the sixteen pads on the left: silences one drum."

H2 "Copying Steps"
Bullet "Hold the first and the last step you want to copy with the right button."
Bullet "Click SHIFT."
Bullet "Click the pad where the copy should begin."
P "You can copy from A, B or C to any of those three, but not between them and the drums."

H2 "Loops"
P "LOOP plays a few steps over and over, while you hold on to the rest of the song."
Bullet "Click LOOP, then the first step and the last. Or drag from one to the other."
Bullet "Click the last one again to let go."
$table6 = @(
    @("TEMPO", "How fast the loop goes, from 1/64 of its normal speed to 16 times", "1x"),
    @("RAND", "How often it jumps to another of its steps, 0 to 100%", "0%"),
    @("TYPE", "RANGE: from the first step to the last. SEL: only the steps you click", "RANGE"),
    @("BACK", "PHASE: afterwards the track is where it would have been. FREE: it goes on from the loop", "PHASE")
)
Table @("Knob", "What it does", "Default") $table6 @(90, 262, 80)
P "Loops are for playing live. They are not saved."

# -- 9. Patterns, Chains and Projects --------------------------------------------------
H1 "9. Patterns, Chains and Projects"

H2 "Patterns"
P "Each track has sixteen patterns. Click PATTERNS: the rows are the tracks, and a click on a pad plays that pattern. The first knob, ACT, says what a click does:"
Bullet "PLAY: the pattern starts at the moment set by the second knob, WHEN. END waits for the end of the present one, BAR and BEAT for the next bar or beat, and NOW does not wait."
Bullet "COPY: copies the pattern that is playing to the pad you click. Give it a name with the knobs POS and CHAR if you like, up to eight letters. Then 1 is yes and 4 is no."
Bullet "CLEAR: empties it. Again 1 is yes and 4 is no. If you did not mean it, click the same pad again straight away to get it back."
P "For the drums, a pattern is all sixteen of them. If you have put D on all the pads, it is only the drum you see."
P "To see a pattern's name, hold PATTERNS and click its pad."

H2 "Chains"
P "A chain plays up to sixteen patterns of a track one after another."
Bullet "Click SHIFT, then PATTERNS. Each row is now the chain of one track, and its pads are the places in it."
Bullet "Turn ACT to EDIT. Click a place, then, in the same row, the pattern you want there."
Bullet "To put one in between, right-click PATTERNS before you choose the pattern."
Bullet "To take one out, turn ACT to DEL and click it."
Bullet "Turn ACT to PLAY and click a place to start the chain there. The knob CHAIN also switches it on and off."
P "When you choose a pattern in the ordinary way, its track leaves the chain."

H2 "Projects"
P "A project is everything you have written: all the patterns, chains and settings of the four tracks, with the tempo. There are places for 64. The first six hold our own projects."
P "Click PROJECTS. ACT says what a pad does:"
Bullet "LOAD: goes to that project. While the sequencer plays, it waits for the next bar."
Bullet "SAVE: puts the present project in that place. Name it with POS and CHAR, then 1 is yes and 4 is no."
Bullet "INIT: 1 empties the saved one, 2 empties the one you are playing, 3 both, and 4 neither."
P "Save before you load another. Going to another project leaves behind whatever you have changed since the last SAVE. Your DAW song does remember unsaved changes, but only of the project you were in."
P "To see a project's name, hold PROJECTS and click its pad."

# -- 10. Recording and Controlling -----------------------------------------------------
H1 "10. Recording and Controlling"

H2 "While It Plays"
P "Click REC and play, on the pads as a keyboard or from a MIDI keyboard. What you play goes into the nearest step, as early or late as you played it, and you hear it as you play. Click REC again to stop."
P "New notes join those already in a step. To replace them, set KEYBOARD, DO to OWRIT in the global settings. To have your timing corrected, set QUANT there; 1/1 puts every note exactly on its step."

H2 "Step by Step"
Bullet "While it stands still, click REC, then A, B, C or D."
Bullet "Play a note or a chord. It goes into the first step, and the next one waits."
Bullet "REC leaves a step empty."
Bullet "PLAY lets a step sound on. Click it while you hold a key to tie that note."
Bullet "STOP ends it."
P "To start a recording and the sequencer together, click REC twice, then PLAY."

H2 "The Pads as Controllers"
P "Click CONTROL. The pads, the knobs and A to D now send MIDI to another instrument. There are sixteen maps, in four kinds. Hold CONTROL and click one of the sixteen pads on the right to choose; CONTROL MODE in the global settings does the same."
$table7 = @(
    @("1, 5, 9, 13", "Play notes, from C2 at the start"),
    @("2, 6, 10, 14", "Send a controller while you press them"),
    @("3, 7, 11, 15", "Send a controller that stays until you click again"),
    @("4, 8, 12, 16", "Sixteen columns, each a controller, CC64 to CC79. The higher the pad, the higher the value")
)
Table @("Maps", "What the pads do") $table7 @(90, 342)
P "Each group of four begins sixteen numbers higher than the one before it. In every map the knobs send CC16 to CC31, four at a time, chosen with 1 to 4, and A to D send CC80 to CC83."

# -- 11. Tempo and Sync ----------------------------------------------------------------
H1 "11. Tempo and Sync"
P "TEMPO goes from 30 to 300, and is 120 at first. With SHIFT down it goes in tens. Or click TAP in time, three times or more."
P "SWING goes from 25 to 75%. At 50% there is none. Above that, every second step comes later."
P "With one track on all the pads, these two knobs belong to it alone: TEMPO chooses the length of its steps, from 1/64 to a whole note, with triplets, and SWING its own swing."

H2 "What It Follows"
P "In a DAW it plays when the song plays, at the song's tempo and place, and TEMPO says that the tempo is the song's. The setting is CLOCK SOURCE in the global settings:"
Bullet "USB: your DAW, or Omega Rack. This is the setting at the start. In the Standalone it means its own tempo."
Bullet "INT: its own tempo, though it still starts and stops with the song."
Bullet "MIDI: MIDI clock from another machine."
Bullet "SYNC: pulses at the SYNC IN socket. A cable there does nothing until you choose this."
P "If you click PLAY while the song plays, the sequencer rests until you click it again, and then comes in at the right place."

# -- 12. Global Settings ---------------------------------------------------------------
H1 "12. Global Settings"
P "Click GLOBAL. The pads that are lit are the pages; click one, or click GLOBAL again for the next."
$table8 = @(
    @("CLOCK SOURCE", "What it follows; see Tempo and Sync", "USB"),
    @("SYNC IN MODE", "PPQN: how many pulses there are to a beat, 4, 12, 24 or 48. POL: whether a pulse goes up or down", "4, HIGH"),
    @("SYNC OUT", "The same for SYNC OUT, and 2 as well", "4, HIGH"),
    @("PROG CHANGE", "RX: the MIDI channel whose program changes load projects, or ANY or OFF. TX: the channel it sends its own on", "ANY, OFF"),
    @("MOD DISPLAY / REC", "QUANT: how far recording corrects your timing, from NONE to 1/1. MOD: whether the pads in MOD show the steps that play or their values", "NONE, GATES"),
    @("KEYBOARD", "KEYS: piano keys, rows a fourth apart (ISO), or rows an octave apart. DO: what the keys do while it plays: TRANS transposes, ODUB plays along, OWRIT silences the pattern while you hold a key", "Piano, TRANS"),
    @("DRUMPAD", "PADS: 4x4-A counts the drums from the top, 4x4-B from the bottom, 16+V has rows for three loudnesses, 8x2 has two long rows", "4x4-A"),
    @("CONTROL MODE", "The MIDI channel and the map of CONTROL", "1, 1")
)
Table @("Page", "What it sets", "Default") $table8 @(112, 240, 80)
P "GLOBAL also has pages for one track. Put that track on all the pads first."
$table9 = @(
    @("GATE CV", "POL: V-TRG goes up for a note, S-TRG goes down. The height, 5V or 10V", "V-TRG, 10V"),
    @("PITCH CV", "MODE: volts to an octave (1, 1.2, 0.32 or 0.26), or Hz/V. BIAS: fine tuning, up to 1 V. 0V: the note at 0 volts", "1, 0, C2"),
    @("MOD CV", "RANGE: the voltage of the highest value, up to 10 V. BIAS moves it all up or down", "5 V, 0"),
    @("MIDI", "RX and TX: the MIDI channel it listens to and plays on", "A 1, B 2, C 3")
)
Table @("Page", "What it sets", "Default") $table9 @(112, 240, 80)
P "For D, GATE CV and the MIDI page are for all the drums, on channel 10. Click one of the pads on the left for one drum on its own. There you can give it its own channel and its own MIDI note, which you need if your drum machine expects other notes."
$table10 = @(
    @("1: C2 (36)", "7: A2 (45)", "13: C#3 (49)"),
    @("2: D2 (38)", "8: C3 (48)", "14: D#3 (51)"),
    @("3: F#2 (42)", "9: F2 (41)", "15: G#3 (56)"),
    @("4: A#2 (46)", "10: G2 (43)", "16: F#3 (54)"),
    @("5: D#2 (39)", "11: B2 (47)", "-"),
    @("6: C#2 (37)", "12: D3 (50)", "-")
)
Table @("Drum", "Drum", "Drum") $table10 @(144, 144, 144)
P "If you want to go back to the settings of the whole sequencer, click the track's key again, so that the pads show a row for each track."

# -- 13. The Sockets -------------------------------------------------------------------
H1 "13. The Sockets"
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The cables are for Omega Rack, where they lead to the other instruments."
$table11 = @(
    @("A, B, C: PITCH", "The note of that track, one volt to an octave, with 0 volts for C2"),
    @("A, B, C: GATE", "On for as long as a note lasts"),
    @("A, B, C: MOD", "The value of each step, 0 to 5 volts"),
    @("D 1 to 8", "A trigger for each of the first eight drums. Drums 9 to 16 play by MIDI only"),
    @("SYNC IN", "Pulses to follow. Set CLOCK SOURCE to SYNC as well"),
    @("SYNC OUT", "Pulses for another machine, four to a beat"),
    @("MIDI IN, MIDI OUT", "Only for show. MIDI goes through your DAW, or the devices you choose in the Standalone")
)
Table @("Socket", "What it carries") $table11 @(130, 302)
P "A track sends one voltage, so from a chord the socket carries a single note. MIDI carries them all."

# -- 14. MIDI --------------------------------------------------------------------------
H1 "14. MIDI"
Bullet "Tracks A, B and C play on MIDI channels 1, 2 and 3, and the drums on channel 10."
Bullet "Notes that come in on a track's channel play that track's sockets and are passed on, so you can play a rack synth from your keyboard. While the sequencer plays, they transpose the track instead, unless you change KEYBOARD, DO."
Bullet "Program changes 1 to 64 load the projects, on any channel. Switch this off under PROG CHANGE if your song sends program changes for something else."
P "If a note does not stop, click STOP."

# -- 15. Presets and Saving ------------------------------------------------------------
H1 "15. Presets and Saving"
P "Your DAW song saves everything: the project you are playing, the 64 saved ones and the global settings."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top saves everything as a preset, and asks for a name."
P "What a preset replaces depends on which it is:"
Bullet "One of ours replaces only the project you are playing, with its tempo and swing. Your saved projects and global settings stay."
Bullet "One of your own replaces everything, saved projects too."
Bullet "Init also resets everything. The 64 places go back to how they were at first, with only our six."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table12 = @(
    @("Homeward", "118", "A tune, chords, a bass and drums, with a little swing"),
    @("Sixty 4", "126", "One long line of 64 steps"),
    @("Odd Feet", "108", "Every track has a length of its own, so they keep meeting in new ways"),
    @("Kettle", "96", "Chords played note by note, a tune that wanders, and drums spread evenly. Strong swing"),
    @("Two Halves", "130", "Two patterns for each track, played in chains"),
    @("Pebbles", "140", "Notes cut into slices, tracks that turn round and steps in any order"),
    @("Empty", "120", "Nothing, for a start of your own")
)
Table @("Preset", "Tempo", "What it is") $table12 @(96, 54, 282)
P "The first six are also under the first six pads of PROJECTS."

# -- 16. In Omega Rack -----------------------------------------------------------------
H1 "16. In Omega Rack"
P "It is in the Sequencers group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With CLOCK SOURCE on USB it follows the rack's play button and tempo."
Bullet "The notes it sends do not reach the other slots. Use cables between the instruments."
Bullet "It answers to the MIDI channel set on its slot, and those notes go to track A. To play the other tracks too, set the slot's MIDI to All: channels 1, 2 and 3 then play A, B and C, and channel 10 the drums. Other instruments that listen to the same channels play as well."
P "See the Omega Rack manual for everything else."

# -- 17. Automation Reference ----------------------------------------------------------
H1 "17. Automation Reference"
P "Your DAW can automate these:"
Bullet "Tempo and Swing."
Bullet "Run, which is the PLAY key, and Sync Source."
Bullet "A mute for each of the tracks A, B and C, and for each of the sixteen drums."
P "The patterns and all other settings are saved with your song, but cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
