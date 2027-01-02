$ErrorActionPreference = "Stop"
# Builds "Omega Volca Nubass User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcanubass/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcanubass.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcanubass -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Valve Bass Machine")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a bass machine with a valve in it. One oscillator, and a second one an octave below, go through a filter and then a warm, rough valve stage, whose glow you can see in the window on the panel. Its sequence can leap octaves, accent notes and slide between them."

Pic "The front panel." "volcanubass.jpg"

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
Bullet "Turn CUTOFF, PEAK and EG INT, and then DRIVE to push the valve."
Bullet "Click ACCENTS or SLIDES, then a few keys, and hear those steps change."
Bullet "Click STEP MODE so that it goes dark, and play the keys at the foot, or a MIDI keyboard."
Bullet "Click REC and turn a knob while the line plays, and the movement is recorded."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold FUNC and turn a knob", "Click FUNC and turn the knob: ATTACK, EG INT and TEMPO become LFO RATE, LFO INT and SWING, and PITCH rests on semitones. FUNC stays lit while you turn, so click it again when you have finished"),
    @("Hold a step and turn a knob", "With STEP MODE lit, right-click the step. It stays held, and the knobs set that step alone. Right-click it again to let go"),
    @("Hold MEMORY and press a key", "Click MEMORY, then the key of the sequence"),
    @("Hold one key and press another, for several sequences in a row", "Click the first in the usual way. Then click MEMORY and right-click the key of the last")
)
Table @("With two hands", "With one mouse") $hands @(162, 270)
P "Only one step can be held at a time. It is also let go when you turn to another page or give the keys another job. Wherever this manual says right-click a button or a key, a click with your computer's Shift key held does the same."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "The knobs: PITCH, the SUB OSC, the filter, the envelope with ACCENT, TEMPO, and the valve's DRIVE and TONE beside VOLUME."
Bullet "The display shows values and what the keys are for."
Bullet "Buttons: play, REC, STEP MODE, TRANSPOSE, ACCENTS, SLIDES, MEMORY and FUNC."
Bullet "Foot: sixteen keys, either a keyboard or the steps. The small lights under them show what is switched on."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "The display shows a knob's value as you turn it: 0 to 127, or -63 to 63 for one with a middle. The status bar shows it as a percentage, or in its own units."
Bullet "The mouse wheel over the display chooses another sequence. A click on the display opens a menu with the settings for tempo, recorded knobs and the SYNC sockets."

H2 "FUNC"
P "Many controls have a second job, printed by them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out. For the buttons there is a short cut: right-click the button. The keys always need FUNC. While FUNC is lit, three knobs change too."
$table1 = @(
    @("ATTACK", "LFO RATE"),
    @("EG INT", "LFO INT"),
    @("TEMPO", "SWING"),
    @("PITCH", "Rests on whole semitones"),
    @("Play", "STEP JUMP: a key makes the sequence jump to that step"),
    @("REC", "STEP REC: writes one step after another"),
    @("STEP MODE", "ACT. STEP: the keys leave steps out"),
    @("TRANSPOSE, ACCENTS, SLIDES", "RAND.: puts that mark on steps by chance, about one in four"),
    @("MEMORY", "WRITE: copies the sequence"),
    @("LENGTH", "DOUBLE: makes the sequence twice as long"),
    @("Key 1", "VTO WAVE: saw or square"),
    @("Key 2", "LFO WAVE: triangle or square"),
    @("Keys 3 to 5", "LFO TARGET: AMP, PITCH and CUTOFF, each on or off"),
    @("Key 6", "LFO SYNC, on or off"),
    @("Key 7", "SUSTAIN, on or off"),
    @("Keys 8 and 9", "SHIFT: moves the whole sequence one step earlier or later"),
    @("Key 10", "MOTION: whether REC records the knobs"),
    @("Key 11", "MOTION CLEAR: forgets the recorded knobs"),
    @("Keys 12 to 14", "CLEAR TRANSPOSE, ACCENTS or SLIDES"),
    @("Key 15", "CLEAR ACT. STEP: brings back every step left out"),
    @("Key 16", "CLEAR ALL: the notes, marks and recorded knobs")
)
Table @("After FUNC", "What it does") $table1 @(110, 322)

# -- 5. Making the Sound ---------------------------------------------------------------
H1 "5. Making the Sound"

H2 "The Oscillators"
Bullet "PITCH: tunes both, up to 12 semitones down or up. Default 0."
Bullet "VTO WAVE: FUNC, then key 1. Saw, the default, or square."
Bullet "SUB OSC LEVEL: how loud the lower oscillator is, one octave down. 0 to 100%, default 50%."
Bullet "SUB OSC SATURATION: how rough it is. 0 to 100%, default 40%."

H2 "The Filter"
Bullet "CUTOFF: how bright it is. 0 to 100%, from 45 Hz to 6.6 kHz. Default 40%."
Bullet "PEAK: makes the edge of the filter ring. 0 to 100%, default 50%."

H2 "The Envelope"
P "The envelope opens the filter. The loudness follows the key: full while the note lasts, then off."
Bullet "ATTACK: how long the filter takes to open. 0 to 100%, from 1.2 milliseconds to 1.8 seconds. Default 0%."
Bullet "DECAY: how long it takes to close. 0 to 100%, from 40 milliseconds to 4.8 seconds. Default 40%."
Bullet "EG INT: how far it opens. 0 to 100%, default 50%."
Bullet "SUSTAIN: FUNC, then key 7. On, the filter stays open while the note is held. Default off."
Bullet "ACCENT: how much stronger an accented step is. 0 to 100%, default 50%."

H2 "The LFO"
Bullet "LFO RATE: click FUNC, then turn ATTACK. 0 to 100%, from 0.08 to 40 times a second. Default 40%."
Bullet "LFO INT: click FUNC, then turn EG INT. 0 to 100%, default 0%."
Bullet "LFO TARGET: FUNC, then key 3 for the loudness (default off), 4 for the pitch (off) or 5 for the filter (on). You can use several."
Bullet "LFO WAVE: FUNC, then key 2. Triangle, the default, or square."
Bullet "LFO SYNC: FUNC, then key 6. On, the LFO keeps to the tempo. Default off."

H2 "The Valve"
Bullet "DRIVE: how hard the valve is pushed, from warm to torn. 0 to 100%, default 15%."
Bullet "TONE: takes away the high part of what comes out of it. 0 to 100%, default 70%."
Bullet "VOLUME: 0 to 100%, default 50%."

# -- 6. Sequences ----------------------------------------------------------------------
H1 "6. Sequences"
P "There are sixteen sequences. Whatever you change is kept at once; there is no need to save it."

H2 "Choosing and Copying"
Bullet "To choose: click MEMORY, then a key. While one plays, the new one starts when it comes to its end."
Bullet "To copy: right-click MEMORY (WRITE), then the key to copy to. It replaces what was there, and you go on in the copy."
Bullet "To play several in a row: choose the first one, click MEMORY, then right-click the key of the last one. They play one after another, and then begin again. The panel stays with the first one, and nothing is recorded meanwhile. To end it, choose a sequence in the usual way."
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

H2 "Transpose, Accents and Slides"
P "Click TRANSPOSE, ACCENTS or SLIDES, and each key goes through three marks for its step: none, lit and blinking. Click the button again when you are done."
$table2 = @(
    @("TRANSPOSE", "One octave up", "Two octaves up"),
    @("ACCENTS", "Half an accent", "A full accent"),
    @("SLIDES", "A short glide to the next note, 50 milliseconds", "A long glide, 200 milliseconds")
)
Table @("Button", "Lit", "Blinking") $table2 @(110, 161, 161)
P "Right-click one of these buttons (RAND.) to put its mark on steps by chance. Right-click again for others. The marks are for the sequence only, not for notes you play by hand."

H2 "Up to 64 Steps"
P "A sequence is one run of 1 to 64 steps, each a sixteenth note. A new one has sixteen. The sixteen keys show sixteen of its steps at a time, which is called a page. A sequence of 64 steps is four pages long, but it is still one sequence: it plays from step 1 to step 64 before it comes round again, and every step has its own notes and its own knob movements. The original machine has sixteen steps; the controls below are for the longer ones."
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. The display shows L. and the number of steps. Shorter works too: any length from 1 to 64."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, knob movements included. Good for a variation. If that would be more than 64, it does nothing, and the display shows FuLL."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Leaving Steps Out and Jumping"
P "Right-click STEP MODE (ACT. STEP). The keys show which steps play, and a click leaves one out. The sequence closes over the gap and gets shorter, so with two steps left out of sixteen it is fourteen long. Right-click STEP MODE again when you are done. FUNC and key 15 bring every step back."
P "For a jump, right-click play (STEP JUMP), then click keys while the sequence plays. It goes to that step and on from there. Right-click play again when you are done."

# -- 7. Knobs That Move ----------------------------------------------------------------
H1 "7. Knobs That Move"
P "The sequence can remember eleven knobs for every step: PITCH, SATURATION, LEVEL, CUTOFF, PEAK, ATTACK, DECAY, EG INT, ACCENT, LFO RATE and LFO INT. This is called motion."

H2 "Recording Movements"
Bullet "Click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the whole sequence, up to 64 steps, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "The knobs glide from step to step, except PITCH, which jumps. To record notes without the knobs, switch off MOTION (FUNC, then key 10)."
P "A step that has nothing recorded for a knob leaves it where you set it. If you turn a knob while its movement plays, you hear your hand until the next step that has something recorded."

H2 "Steps with Their Own Settings"
P "With STEP MODE lit, right-click a step. The display shows St. and its number, and the knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. Use CUTOFF in this way to pick out one note."

H2 "Switching Off and Clearing"
P "Click the display for a menu. Untick Play this sequence's recorded knobs, and the knobs stay where you set them; the movements are kept for later. Recording a new movement switches it on again. Clear this sequence's recorded knobs forgets them. MOTION CLEAR (FUNC, then key 11) does the same. There is no undo. Copy the sequence with WRITE before you try something drastic."

# -- 8. Playing and Tempo --------------------------------------------------------------
H1 "8. Playing and Tempo"

H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own TEMPO instead, click the display and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo and Swing"
Bullet "TEMPO: 10 to 600 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "SWING: click FUNC, then turn TEMPO. Every second step comes late. 0 to 75%, default 0%."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or TEMPO."

H2 "What the Display Says"
P "Seven bars make rough letters, so here is what they mean:"
$table3 = @(
    @("StEP; PLAy", "The keys are steps; the keys are a keyboard"),
    @("LoAd; SAUE", "Waiting for a key, after MEMORY; after WRITE"),
    @("Sq. and a number", "The sequence you have chosen"),
    @("ch. and a number", "Sequences play one after another, up to this one"),
    @("rAnd", "Marks put on steps by chance"),
    @("Act; JunP", "ACTIVE STEP; STEP JUMP"),
    @("L. and a number; FuLL", "The sequence's length, in steps; it cannot be longer"),
    @("St. and a number", "The knobs are for this step alone"),
    @("r. and a number", "Step recording, at this step"),
    @("CLr", "Cleared")
)
Table @("Display", "Meaning") $table3 @(140, 292)

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without any swing."
Bullet "PHONES: the whole sound, in mono."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the display and choose it under SYNC sockets."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 10. MIDI --------------------------------------------------------------------------
H1 "10. MIDI"
Bullet "Notes on any MIDI channel play it, one at a time. Middle C is C4, note 60."
Bullet "A note you hold plays instead of the sequence. Let go, and the sequence goes on."
Bullet "The pitch wheel bends by up to 2 semitones. Velocity makes no difference."

# -- 11. Presets and Saving ------------------------------------------------------------
H1 "11. Presets and Saving"
P "Your DAW project saves everything: the sixteen sequences with their marks and movements, and the sound. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, every sequence included. It does not start or stop the sequence. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sound and sequence, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Copper Snake has a variation in sequence 2. The tempo is used only when the sequence is not following your DAW."
$table4 = @(
    @("Warm Glass", "110 BPM", "Round and warm"),
    @("Copper Snake", "130 BPM", "A winding, squelching line"),
    @("Night Shift", "86 BPM", "Slow and dark"),
    @("Burnt Toast", "126 BPM", "The valve pushed hard"),
    @("Lighthouse", "100 BPM", "The filter sweeps round"),
    @("Walking Pace", "120 BPM", "A walking bass"),
    @("Square Meal", "124 BPM", "The square wave"),
    @("Bent Fork", "138 BPM", "Vibrato, over 48 steps"),
    @("Overtime", "144 BPM", "SATURATION rises as it goes"),
    @("Sleepwalker", "78 BPM", "Long slides"),
    @("Rust And Dust", "104 BPM", "Rough and dry"),
    @("Long Goodbye", "72 BPM", "Slow, with long notes"),
    @("Tick Follows Tock", "128 BPM", "56 steps"),
    @("Deep Field", "90 BPM", "Low and wide"),
    @("Hot Cathode", "136 BPM", "Hot and fast")
)
Table @("Preset", "Tempo", "What it is") $table4 @(110, 62, 260)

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
Bullet "The sound: every knob, the LFO's rate, depth, wave, targets and sync, VTO Wave and Sustain."
Bullet "The sequence: Sequence, Chain, Play / Stop, Record, Motion Record, Step Mode, Sync To Host, Sync Pulse Every, Tempo and Swing."
P "Movements recorded on the panel (Knobs That Move) are another way to do this. They belong to the sequence, so they work in the Standalone too."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
