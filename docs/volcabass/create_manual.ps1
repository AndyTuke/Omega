$ErrorActionPreference = "Stop"
# Builds "Omega Volca Bass User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcabass/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcabass.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcabass -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Three-Oscillator Bass Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a bass machine with three oscillators that go through one filter. Tuned together they make a single fat note. Tuned apart they make a chord under one finger. Played apart, each has its own line, and the three share the filter and the envelope."

Pic "The front panel." "volcabass.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A bass line plays, in time with your song. In the Standalone, click the play button (the triangle) on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window."
Bullet "Turn CUTOFF, PEAK and CUTOFF EG INT. Most of the sound is there."
Bullet "Turn PITCH 1, 2 and 3 for a chord, or just off the middle for a wide, slowly beating note."
Bullet "Click STEP MODE so that it goes dark, and play the keys at the foot, or a MIDI keyboard."
Bullet "Click REC and turn a knob while the line plays, and the movement is recorded."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold a step and turn a knob", "With STEP MODE lit, right-click the step. It stays held, and the knobs set that step alone. Right-click it again to let go"),
    @("Hold MEMORY and press a key", "Click MEMORY, then the key of the sequence"),
    @("Hold FUNC and press VCO1, 2 or 3 to mute it", "Right-click VCO1, VCO2 or VCO3. Do it again to bring it back")
)
Table @("With two hands", "With one mouse") $hands @(162, 270)
P "Only one step can be held at a time. It is also let go when you turn to another page or give the keys another job. Wherever this manual says right-click a button or a key, a click with your computer's Shift key held does the same."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "The knobs run from OCTAVE, PEAK and CUTOFF, through the LFO and the three PITCH knobs, to the envelope and VOLUME."
Bullet "The display shows values and what the keys are for."
Bullet "Buttons: MEMORY, STEP MODE, play, REC, VCO1, VCO2, VCO3 and FUNC."
Bullet "Foot: sixteen keys, either a keyboard or the steps. The small lights under them show what is switched on."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "The display shows a knob's value as you turn it: 0 to 127, or -63 to 63 for one with a middle. The status bar shows it as a percentage, or in its own units."
Bullet "The mouse wheel over the display chooses another VCO. A click on the display opens a menu with the settings for tempo, recorded knobs and the SYNC sockets."

H2 "FUNC"
P "Many buttons and keys have a second job, printed by them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out. For the buttons there is a short cut: right-click the button. The keys always need FUNC."
$table1 = @(
    @("MEMORY", "WRITE: copies the sequence"),
    @("STEP MODE", "SLIDE EDIT: the keys choose the notes that slide"),
    @("Play", "ACTIVE STEP: the keys leave steps out"),
    @("REC", "STEP REC: writes one step after another"),
    @("VCO1, 2, 3", "MUTE: silences that oscillator, or lets it back in"),
    @("LENGTH", "DOUBLE: makes the sequence twice as long"),
    @("Keys 1 to 3", "VCO GROUP: how the oscillators share the notes"),
    @("Keys 4 to 6", "LFO TARGET: AMP, PITCH and CUTOFF, each on or off"),
    @("Key 7", "LFO WAVE: triangle or square"),
    @("Keys 8 to 10", "VCO WAVE: saw or square, for VCO 1, 2 and 3"),
    @("Key 11", "SUSTAIN, on or off"),
    @("Key 12", "AMP EG, on or off"),
    @("Key 13", "CLEAR SLIDE: every slide of the sequence"),
    @("Key 14", "CLEAR ACT.STEP: brings back every step left out"),
    @("Key 15", "CLEAR PART: the line of the chosen VCO"),
    @("Key 16", "CLEAR ALL: every line and the recorded knobs")
)
Table @("After FUNC", "What it does") $table1 @(110, 322)
P "While FUNC is lit, the lights of VCO1, 2 and 3 show which of them are heard."

# -- 5. Making the Sound ---------------------------------------------------------------
H1 "5. Making the Sound"

H2 "The Oscillators"
Bullet "OCTAVE: 1 to 6, default 2. At 2, MIDI notes sound at their own pitch."
Bullet "PITCH 1, 2 and 3: tune each oscillator, up to 12 semitones down or up. Default 0. Near the middle they move smoothly, for detuning; further out they go in whole semitones, for chords."
Bullet "VCO WAVE: FUNC, then key 8, 9 or 10. Saw, the default, is bright and full; square is hollow."
Bullet "MUTE: right-click VCO1, 2 or 3."

H2 "Who Plays What"
P "FUNC and one of the first three keys set how the oscillators share the notes:"
Bullet "Key 1: each plays its own line."
Bullet "Key 2: VCO 1 and 2 play the same line, and VCO 3 its own."
Bullet "Key 3: all three play the same line. This is the default."
P "VCO1, 2 and 3 choose whose line the keys play and show."

H2 "The Filter"
Bullet "CUTOFF: how bright it is. 0 to 100%, default 55%."
Bullet "PEAK: makes the edge of the filter ring. Near the top it whistles by itself, but a loud chord calms it. 0 to 100%, default 40%."
Bullet "CUTOFF EG INT: how far each note opens the filter. 0 to 100%, default 35%."

H2 "The Envelope"
Bullet "ATTACK: how long the note takes to rise. 0 to 100%, from 1.2 milliseconds to 3 seconds. Default 0%."
Bullet "DECAY/RELEASE: how long it takes to fall. 0 to 100%, from 30 milliseconds to 9 seconds. Default 45%."
Bullet "SUSTAIN: FUNC, then key 11. On, the note stays up for as long as it is held. Default off."
Bullet "AMP EG: FUNC, then key 12. On, the envelope shapes the loudness as well as the filter. Off, the default, a note is at full loudness while it is held and then stops."
P "The three oscillators share the one envelope, so a new note on one line starts it again for all."

H2 "The LFO"
Bullet "LFO RATE: 0 to 100%, from 0.08 to 40 times a second. Default 40%."
Bullet "LFO INT: how much it does. 0 to 100%, default 0%."
Bullet "LFO TARGET: FUNC, then key 4 for the loudness (default off), 5 for the pitch (off) or 6 for the filter (on). You can use several."
Bullet "LFO WAVE: FUNC, then key 7. Triangle, the default, runs free. Square starts again with every note."

H2 "Slides"
P "A slide makes a note glide into the next one. Right-click STEP MODE (SLIDE EDIT), and click the steps that should slide. Right-click STEP MODE again when you are done. The length of the glide has no knob on the panel; your DAW can set it as Slide Time, from 20 to 400 milliseconds."

H2 "Volume"
P "VOLUME: 0 to 100%, default 50%."

# -- 6. Sequences ----------------------------------------------------------------------
H1 "6. Sequences"
P "There are eight sequences. Each has three lines of notes, one for each oscillator, and their recorded knobs. Whatever you change is kept at once; there is no need to save it."

H2 "Choosing and Copying"
Bullet "To choose: click MEMORY, then a key from 1 to 8. While one plays, the new one starts when it comes to its end."
Bullet "To copy: right-click MEMORY (WRITE), then the key to copy to. It replaces what was there, and you go on in the copy."
P "A new instrument has a plain pattern of sixteen steps in sequence 1. The others are empty."

H2 "Writing Notes"
P "With STEP MODE dark, the display shows PLAy and the keys are a small keyboard. They go from A1 to C3. Click STEP MODE so that it lights, and the keys are steps, a page of sixteen at a time."
Bullet "Click an empty step: it gets the note you played last."
Bullet "Click a step that has a note: the note is left out. Click again and it is back."
Bullet "To change a step's note, use one of the two ways below."
P "The step now playing shows against the others."

H2 "Recording"
P "Click REC while the sequence plays, and play the keys or a MIDI keyboard. Each note goes on the nearest step, for as long as you hold it, in place of the note that was there. Click REC again when you are done."

H2 "Step Recording"
P "With the sequence stopped, right-click REC (STEP REC). The display shows r. and the number of the step."
Bullet "A key or a MIDI note: puts that note on this step, and goes to the next."
Bullet "REC: empties this step, and goes to the next."
Bullet "< and >: go to the first step of another page."
Bullet "FUNC: ends."
P "Everything you write goes to the line of the chosen VCO. Click VCO1, 2 or 3 to write another."

H2 "Up to 64 Steps"
P "A sequence is one run of 1 to 64 steps, each a sixteenth note. A new one has sixteen. The sixteen keys show sixteen of its steps at a time, which is called a page. A sequence of 64 steps is four pages long, but it is still one sequence: it plays from step 1 to step 64 before it comes round again, and every step has its own notes and its own knob movements. The original machine has sixteen steps; the controls below are for the longer ones."
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. The display shows L. and the number of steps. Shorter works too: any length from 1 to 64."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, knob movements included. Good for a variation. If that would be more than 64, it does nothing, and the display shows FuLL."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Leaving Steps Out"
P "Right-click play (ACTIVE STEP). The keys show which steps play, and a click leaves one out. The sequence closes over the gap and gets shorter, so with two steps left out of sixteen it is fourteen long. Right-click play again when you are done. FUNC and key 14 bring every step back."

# -- 7. Knobs That Move ----------------------------------------------------------------
H1 "7. Knobs That Move"
P "The sequence can remember eleven knobs for every step, all but TEMPO and VOLUME. This is called motion."

H2 "Recording Movements"
Bullet "Click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the whole sequence, up to 64 steps, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "The knobs glide from step to step, except OCTAVE and the three PITCH knobs, which jump."
P "A step that has nothing recorded for a knob leaves it where you set it. If you turn a knob while its movement plays, you hear your hand until the next step that has something recorded."

H2 "Steps with Their Own Settings"
P "With STEP MODE lit, right-click a step. The display shows St. and its number, and the knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. Use OCTAVE or PITCH in this way for sudden leaps."

H2 "Switching Off and Clearing"
P "Click the display for a menu. Untick Play this sequence's recorded knobs, and the knobs stay where you set them; the movements are kept for later. Recording a new movement switches it on again. Clear this sequence's recorded knobs forgets them. There is no undo. Copy the sequence with WRITE before you try something drastic."

# -- 8. Playing and Tempo --------------------------------------------------------------
H1 "8. Playing and Tempo"

H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own TEMPO instead, click the display and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo"
P "TEMPO: 10 to 600 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or TEMPO."

H2 "What the Display Says"
P "Seven bars make rough letters, so here is what they mean:"
$table2 = @(
    @("StEP; PLAy", "The keys are steps; the keys are a keyboard"),
    @("LoAd; SAUE", "Waiting for a key, after MEMORY; after WRITE"),
    @("Sq. and a number", "The sequence you have chosen"),
    @("Act", "ACTIVE STEP"),
    @("L. and a number; FuLL", "The sequence's length, in steps; it cannot be longer"),
    @("St. and a number", "The knobs are for this step alone"),
    @("r. and a number", "Step recording, at this step"),
    @("CLr", "Cleared")
)
Table @("Display", "Meaning") $table2 @(140, 292)

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without any swing."
Bullet "PHONES: the whole sound, in mono."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the display and choose it under SYNC sockets."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 10. MIDI --------------------------------------------------------------------------
H1 "10. MIDI"
Bullet "Notes on any MIDI channel play the chosen VCO's line. Middle C is C4, note 60."
Bullet "If the oscillators play the same line, one note sounds at a time. If they are separate, notes held together are shared out among them."
Bullet "A note you hold plays instead of the sequence. Let go, and the sequence goes on."
Bullet "The pitch wheel bends by up to 2 semitones. Velocity makes no difference."

# -- 11. Presets and Saving ------------------------------------------------------------
H1 "11. Presets and Saving"
P "Your DAW project saves everything: the eight sequences with their movements, and the sound. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, every sequence included. It does not start or stop the sequence. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sound and sequence, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Those marked with a star have a variation in sequence 2. The tempo is used only when the sequence is not following your DAW."
$table3 = @(
    @("Low Tide", "104 BPM", "A round, soft bass"),
    @("Acid Reflex *", "132 BPM", "A squelching line"),
    @("Three Deep", "116 BPM", "Three lines at once"),
    @("Wobble Board *", "140 BPM", "The LFO wobbles the filter"),
    @("Fifth Column", "124 BPM", "Fifths under one finger"),
    @("Rubber Room", "118 BPM", "Short and bouncy"),
    @("Night Bus", "90 BPM", "Slow and dark"),
    @("Square Dance", "128 BPM", "Two square lines"),
    @("Tidal Drone", "80 BPM", "A long, moving drone"),
    @("Hoover Dam", "138 BPM", "Wide and loud"),
    @("Pocket Funk *", "104 BPM", "Short, busy notes"),
    @("Self Portrait", "112 BPM", "The filter whistles the tune"),
    @("Seven League", "126 BPM", "Three lines over 56 steps"),
    @("Steam Hammer", "145 BPM", "Leaps with OCTAVE"),
    @("Organ Loft", "108 BPM", "A fifth and an octave, like an organ"),
    @("Slow Worm", "96 BPM", "Slides")
)
Table @("Preset", "Tempo", "What it is") $table3 @(110, 62, 260)

# -- 12. In Omega Rack -----------------------------------------------------------------
H1 "12. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "Follow the DAW's tempo, in the menu you get from the display, means the rack's tempo, in the Standalone too. With it off, the machine keeps its own tempo, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 13. Automation Reference ----------------------------------------------------------
H1 "13. Automation Reference"
P "These can be automated from your DAW, by their names on the panel:"
Bullet "The sound: every knob, the waves, the mutes, VCO Group, the LFO's wave and targets, Sustain, Amp EG and Slide Time."
Bullet "The sequence: Sequence, Play / Stop, Record, Step Mode, the chosen VCO, Sync To Host, Sync Pulse Every and Tempo."
P "Movements recorded on the panel (Knobs That Move) are another way to do this. They belong to the sequence, so they work in the Standalone too."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
