$ErrorActionPreference = "Stop"
# Builds "Omega Volca FM User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcafm/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcafm.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcafm -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Six-Voice FM Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a six-voice FM synthesizer. Each voice has six operators, sine waves that bend one another into electric pianos, bells, basses and stranger things. It holds 64 sounds, reads .syx files of classic six-operator FM synths, and has a sequence, an arpeggiator, a chorus and a reverb."
P "You can ignore the operators: choose a sound, and use the six large envelope and LFO knobs to change it."

Pic "The front panel." "volcafm.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A pattern plays, in time with your song. In the Standalone, click the play button (the triangle) on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window."
Bullet "Turn PROGRAM to try the sounds, or click the display for the list. The first 32 are ours; the other 32 are plain sine waves, ready for your own."
Bullet "Turn MODULATOR DECAY and ATTACK to change the tone, and CARRIER DECAY and ATTACK to change the loudness."
Bullet "Click FUNC, then the fifth white key, and hold a chord. The arpeggiator plays it."
Bullet "Click REC and turn a knob while the pattern plays, and the movement is recorded."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold FUNC and turn a knob", "Click FUNC and turn the knob: TYPE and DIV become CHORUS and REVERB. FUNC stays lit while you turn, so click it again when you have finished"),
    @("Hold several keys for a chord", "Right-click each key, and it stays down. A plain click on any key lets them all go"),
    @("Hold a step and turn a knob", "Right-click FUNC first, which makes the keys the steps. Then right-click the step. It stays held, and the knobs set that step alone. Right-click it again to let go"),
    @("Hold FUNC and REC to erase while it plays", "Right-click REC. It goes on erasing until you click REC again"),
    @("Hold a chord while recording step by step", "Right-click its first notes, then click the last one"),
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
Bullet "Two sliders: TRANSPOSE and VELOCITY."
Bullet "The knobs: MODULATOR, CARRIER, LFO, PROGRAM, ALGRTM, the arpeggiator's TYPE and DIV, TEMPO and VOLUME."
Bullet "The display shows the program, and the value of what you turn."
Bullet "Buttons: OCTAVE - and +, SAVE, EDIT, play, REC, MEMORY and FUNC."
Bullet "Foot: the keys, a keyboard with its sharps, or the steps. The small lights under them show what is switched on."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Sliders: drag, or use the mouse wheel. Double-click to go back to the default."
Bullet "Keys: a right-click holds a key down, so that you can build a chord. A plain click lets them all go."
Bullet "The display: click it for the list of sounds and the settings; the mouse wheel steps through the programs."

H2 "FUNC"
P "Many buttons and keys have a second job, printed by them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out. For the other buttons there is a short cut: right-click the button. The keys always need FUNC. A right-click on FUNC itself changes the keys from a keyboard to the steps and back."
$table1 = @(
    @("TYPE", "CHORUS depth"),
    @("DIV", "REVERB depth"),
    @("Play", "ACTIVE STEP: the keys leave steps out"),
    @("REC", "ERASE while playing; STEP REC while stopped"),
    @("MEMORY", "WRITE: copies the sequence"),
    @("LENGTH", "DOUBLE: makes the sequence twice as long"),
    @("Key 1", "MONO, on or off"),
    @("Key 2", "UNISON, on or off"),
    @("Key 3", "CHORUS, on or off"),
    @("Key 4", "REVERB, on or off"),
    @("Key 5", "ARP, on or off"),
    @("Key 6", "PROGRAM RANDOM: a new sound by chance"),
    @("Keys 7 to 9", "The sequence's speed: 1/1, 1/2 or 1/4 of TEMPO"),
    @("Key 10", "WARP ACT.STEP, on or off"),
    @("Key 11", "TRNSPS NOTE, on or off"),
    @("Key 12", "MOTION, on or off: whether the recorded knobs play"),
    @("Key 13", "SMOOTH, on or off: recorded knobs glide or jump"),
    @("Key 14", "CLEAR MOTION: forgets the recorded knobs"),
    @("Key 15", "CLEAR ACT.STEP: brings back every step left out"),
    @("Key 16", "CLEAR ALL: the notes and recorded knobs")
)
Table @("After FUNC", "What it does") $table1 @(110, 322)
P "The numbers are those of the white keys, from the left."

# -- 5. Shaping a Sound ----------------------------------------------------------------
H1 "5. Shaping a Sound"
P "These controls change the program as it plays. They do not change the stored sound."

H2 "Modulator, Carrier and LFO"
P "In FM, some operators are heard (the carriers) and the others bend them (the modulators). So one pair of knobs changes the tone over time, and the other the loudness."
Bullet "MODULATOR ATTACK and DECAY: how fast the tone brightens and settles. To the right it takes longer, to the left it is quicker. -63 to +63, default 0."
Bullet "CARRIER ATTACK and DECAY: the same for the loudness. -63 to +63, default 0."
Bullet "LFO RATE and P.DEPTH: the speed and depth of the vibrato, added to those of the program. -99 to +99, default 0."
Bullet "ALGRTM: another way to connect the six operators. 0, the default, is the program's own; 1 to 32 are the others. It can change a sound completely."

H2 "Sliders and Octave"
Bullet "TRANSPOSE: up to 3 octaves down or up. With TRNSPS NOTE on (FUNC, then key 11) it moves in semitones, up to 36. Default 0."
Bullet "VELOCITY: adds to how hard every note is played, or takes away. -63 to +63, default 0."
Bullet "OCTAVE - and +: move the keys on the panel, up to 3 octaves."

H2 "Voices"
P "Up to six notes sound at once. FUNC and key 1 (MONO) gives one note at a time, and key 2 (UNISON) all six voices on one note. The same key again goes back to six notes."

H2 "The Arpeggiator"
P "FUNC and key 5 switches it on, and it plays the notes you hold one after another. Default off."
Bullet "TYPE: up, down or by chance, over one, two or three octaves. Default up, over one."
Bullet "DIV: how long each note is, as a part of a beat: 1/12, 1/8, 1/4, 1/3, 1/2, 2/3, 1/1, 3/2, 2/1, 3/1 or 4/1. Default 1/4."

H2 "Chorus, Reverb and Volume"
Bullet "CHORUS: FUNC, then key 3. Default off. For its depth, click FUNC and turn TYPE: 0 to 100%, default 50%."
Bullet "REVERB: FUNC, then key 4. Default off. For its depth, click FUNC and turn DIV: 0 to 100%, default 40%."
Bullet "VOLUME: 0 to 100%, default 50%."

# -- 6. The Sounds ---------------------------------------------------------------------
H1 "6. The Sounds"
P "There are 64 places. Choose one with PROGRAM, the mouse wheel over the display, or a click on the display for the list."
$table2 = @(
    @("1 to 8", "Tines, Reed Pno, Wire Keys, Grand Ish, Big Bell, Glass Tap, Wood Bars, Thumb Box"),
    @("9 to 16", "Solid Bass, Slap Top, Late Night, Wired Bass, Brass Row, Soft Horn, Air Flute, Reed Pipe"),
    @("17 to 24", "String Bed, Cold Wind, Drawbars, Church, Club Organ, Chord Hit, Bleeper, Saw Stack"),
    @("25 to 32", "Square Up, Metal Plk, Slow Glow, Talk Back, FM Kick, FM Snare, Tin Can, Laser"),
    @("33 to 64", "Plain sine waves, for your own")
)
Table @("Programs", "Names") $table2 @(60, 372)

H2 "Loading Sound Files"
P "Click the display and choose Load sounds from a .syx file. It reads files made for classic six-operator FM synths."
Bullet "A file with one sound: it becomes the present sound. Click SAVE to keep it."
Bullet "A file with 32 sounds: it fills 1 to 32 or 33 to 64, whichever half the present program is in, and replaces what was there."
P "You can also send the same data by MIDI (SysEx), if your DAW passes it on."
P "To save sounds as a file, right-click SAVE, or click FUNC and then SAVE (EXPORT), and choose this sound, 1 to 32 or 33 to 64."

H2 "Making and Saving Your Own"
P "SAVE lights when the present sound has changes. Click it and choose one of the 64 places. Only one sound at a time can have changes, so save it before you change another. The menu of the display has more:"
Bullet "Name this sound: up to ten letters."
Bullet "Start from a plain sine wave."
Bullet "Back to the sound as it was saved."
P "PROGRAM RANDOM (FUNC, then key 6) makes a sound by chance. Turn VOLUME down first, as it can be loud. The stored sound is safe until you click SAVE."

# -- 7. Editing the Operators ----------------------------------------------------------
H1 "7. Editing the Operators"
P "This is for those who know FM, or would like to. Click EDIT, and four controls change:"
Bullet "PROGRAM chooses what to edit (PARAM)."
Bullet "The VELOCITY slider sets it (VALUE)."
Bullet "OCTAVE - and + choose the operator, 1 to 6, or A for all at once."
Bullet "SAVE opens the export menu."
P "Click EDIT again to finish, then SAVE to keep the sound."
$table3 = @(
    @("LEVEL", "0 to 99", "How loud it is, or how much it bends the next one"),
    @("COARSE", "0 to 31", "Its pitch, as a multiple of the note; 0 is half"),
    @("FINE", "0 to 99", "In between those"),
    @("DETUNE", "0 to 14", "Slightly off; 7 is in tune"),
    @("MODE", "0 or 1", "0 follows the keys; 1 stays on one pitch"),
    @("RATE 1 to 4", "0 to 99", "How fast the envelope moves to each level; 99 is fastest"),
    @("LEVEL 1 to 4", "0 to 99", "The levels it moves to"),
    @("VELOCITY", "0 to 7", "How much a harder key does"),
    @("RATE SCALING", "0 to 7", "How much quicker the envelope is for high notes"),
    @("AMPLITUDE SENSITIVITY", "0 to 3", "How much the LFO changes its level"),
    @("BREAK POINT", "0 to 99", "The key where the two below meet; 39 is middle C"),
    @("LEFT and RIGHT DEPTH", "0 to 99", "How far the level changes below and above that key"),
    @("LEFT and RIGHT CURVE", "0 to 3", "0 falls evenly, 1 falls faster and faster, 2 rises faster and faster, 3 rises evenly")
)
Table @("For each operator", "Range", "What it is") $table3 @(150, 70, 212)
$table4 = @(
    @("ALGORITHM", "1 to 32", "How the operators are connected"),
    @("FEEDBACK", "0 to 7", "How much one operator bends itself"),
    @("OSCILLATOR SYNC", "0 or 1", "1 starts every wave afresh with each note"),
    @("LFO SPEED, DELAY", "0 to 99", "How fast it is, and how long it waits"),
    @("LFO PITCH, AMPLITUDE DEPTH", "0 to 99", "How much it does to each"),
    @("LFO WAVE", "0 to 5", "Triangle, falling saw, rising saw, square, sine, by chance"),
    @("LFO SYNC", "0 or 1", "1 starts it afresh with each note"),
    @("PITCH SENSITIVITY", "0 to 7", "How strongly the pitch follows the LFO"),
    @("TRANSPOSE", "0 to 48", "In semitones; 24 is none"),
    @("PITCH RATE, LEVEL 1 to 4", "0 to 99", "An envelope for the pitch; a level of 50 is the note itself")
)
Table @("For the whole sound", "Range", "What it is") $table4 @(150, 70, 212)

# -- 8. Sequences ----------------------------------------------------------------------
H1 "8. Sequences"
P "There are sixteen sequences, with up to six notes on every step. A sequence does not remember which program it was played with. Whatever you change is kept at once; there is no need to save it."

H2 "Choosing and Copying"
Bullet "To choose: click MEMORY, then a key. While one plays, the new one starts when it comes to its end."
Bullet "To copy: right-click MEMORY (WRITE), then the key to copy to. It replaces what was there, and you go on in the copy."
Bullet "To play several in a row: choose the first one, click MEMORY, then right-click the key of the last one. They play one after another, and then begin again. The panel stays with the first one, and nothing is recorded meanwhile. To end it, choose a sequence in the usual way."
P "A new instrument has a plain pattern of sixteen steps in sequence 1. The others are empty."

H2 "Keyboard or Steps"
P "The keys are a small keyboard to begin with. Right-click FUNC and they are the steps instead, a page of sixteen at a time. Right-click it again for the keyboard."

H2 "Writing Steps"
P "With the keys as steps, click an empty step and it gets the notes you played last. Click a step that has notes to leave them out, and again to bring them back. The step now playing shows against the others."

H2 "Recording"
P "Click REC while the sequence plays, and play. What you play goes on the nearest steps, chords included, and is added to what is there. Click REC again when you are done."
P "To take notes away while it plays, right-click REC (ERASE). Its light blinks, and every step that goes by is emptied until you click it again."

H2 "Step Recording"
P "With the sequence stopped, right-click REC (STEP REC)."
Bullet "A key or a MIDI note: puts that note on this step, and goes to the next."
Bullet "A chord: play it on a MIDI keyboard, or right-click the first notes on the panel and click the last one."
Bullet "REC: empties this step, and goes to the next."
Bullet "< and >: go to the first step of another page."
Bullet "FUNC: ends."

H2 "Up to 64 Steps"
P "A sequence is one run of 1 to 64 steps, each a sixteenth note. A new one has sixteen. The sixteen keys show sixteen of its steps at a time, which is called a page. A sequence of 64 steps is four pages long, but it is still one sequence: it plays from step 1 to step 64 before it comes round again, and every step has its own notes and its own knob movements. The original machine has sixteen steps; the controls below are for the longer ones."
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. The display shows L. and the number of steps. Shorter works too: any length from 1 to 64."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, knob movements included. Good for a variation. If that would be more than 64, it does nothing, and the display shows FuLL."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Leaving Steps Out"
P "Right-click play (ACTIVE STEP). The keys show which steps play, and a click leaves one out. The sequence closes over the gap and gets shorter, so with two steps left out of sixteen it is fourteen long. Right-click play again when you are done. FUNC and key 15 bring every step back."

H2 "Other Ways to Play It"
Bullet "Speed: FUNC and key 7, 8 or 9 play the sequence at TEMPO, at half or at a quarter of it."
Bullet "WARP ACT.STEP (FUNC, then key 10): with steps left out, the rest stretch to fill the time of the whole sequence, so three steps out of four become a triplet. Default off."

# -- 9. Knobs That Move ----------------------------------------------------------------
H1 "9. Knobs That Move"
P "The sequence can remember both sliders and nine knobs for every step: MODULATOR, CARRIER, LFO RATE, P.DEPTH, ALGRTM, TYPE and DIV. This is called motion."

H2 "Recording Movements"
Bullet "Click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the whole sequence, up to 64 steps, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "With SMOOTH on (FUNC, then key 13), the default, the MODULATOR, CARRIER and LFO knobs glide from step to step. The others always jump."
P "A step that has nothing recorded for a knob leaves it where you set it. If you turn a knob while its movement plays, you hear your hand until the next step that has something recorded."

H2 "Steps with Their Own Settings"
P "With the keys as steps, right-click a step. The knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. The two sliders cannot be set in this way; record them instead."

H2 "Switching Off and Clearing"
Bullet "MOTION ON/OFF: FUNC, then key 12. With it off, the knobs stay where you set them, and the movements are kept for later. Default on. Recording a new movement switches it on again."
Bullet "CLEAR MOTION: FUNC, then key 14."
P "There is no undo. Copy the sequence with WRITE before you try something drastic."

# -- 10. Playing and Tempo -------------------------------------------------------------
H1 "10. Playing and Tempo"

H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own TEMPO instead, click the display and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo"
P "TEMPO: 10 to 600 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or TEMPO."

# -- 11. The Sockets -------------------------------------------------------------------
H1 "11. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without any swing."
Bullet "PHONES: the whole sound."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the display and choose it under SYNC sockets."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 12. MIDI --------------------------------------------------------------------------
H1 "12. MIDI"
Bullet "Notes on any MIDI channel play it, up to six at once. Middle C is C4, note 60."
Bullet "How hard you play matters, as much as the sound says."
Bullet "The pitch wheel bends by up to 2 semitones."

# -- 13. Presets and Saving ------------------------------------------------------------
H1 "13. Presets and Saving"
P "Your DAW project saves everything: the 64 sounds, the sixteen sequences with their movements, and the settings. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, every sequence included. It does not start or stop the sequence. Save your own work as a preset first if you want to keep it. This includes the 64 sounds: a factory preset or Init puts the first ones back, and a preset you saved brings its own. To keep your sounds, save a preset or export them first."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sound and sequence, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Lately Again has a variation in sequence 2. The tempo is used only when the sequence is not following your DAW."
$table5 = @(
    @("Corner Table", "88 BPM", "An electric piano (program 1)"),
    @("Lately Again", "122 BPM", "A solid bass (9)"),
    @("Bus Shelter", "76 BPM", "Large bells (5)"),
    @("Hoist The Flag", "116 BPM", "Brass (13)"),
    @("Bamboo Lift", "112 BPM", "Wood bars, played by the arpeggiator (7)"),
    @("Warehouse Door", "128 BPM", "Chord stabs (22)"),
    @("Slow Ferry", "70 BPM", "Slow strings (17)"),
    @("Thumbs Up", "104 BPM", "A slapped bass (10)"),
    @("Bleep Street", "126 BPM", "Bleeps (23)"),
    @("Pier Organ", "118 BPM", "An organ (19)"),
    @("Six Abreast", "130 BPM", "Six voices on one note (24)"),
    @("Ice Cream Van", "100 BPM", "Glass, played by the arpeggiator (6)"),
    @("Kettle Song", "96 BPM", "A flute (15)"),
    @("Changing Trains", "124 BPM", "The algorithm changes as it goes, over 56 steps (26)"),
    @("Long Exposure", "64 BPM", "A slow glow (27)"),
    @("Scrap Yard", "120 BPM", "Tin cans (31)")
)
Table @("Preset", "Tempo", "What it is") $table5 @(110, 62, 260)

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "Follow the DAW's tempo, in the menu you get from the display, means the rack's tempo, in the Standalone too. With it off, the machine keeps its own tempo, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "These can be automated from your DAW, by their names on the panel:"
Bullet "The sound: both sliders, every knob, Program, Voice Mode, Keyboard Octave, Transpose By Notes, and Chorus and Reverb with their depths."
Bullet "The arpeggiator: Arpeggiator, with its type and division."
Bullet "The sequence: Sequence, Chain, Play / Stop, Record, Step Mode, Motion Smooth, Warp Active Step, Tempo Divide, Sync To Host, Sync Pulse Every and Tempo."
Bullet "Flux is only here, not on the panel. On, notes are recorded and played just when you play them, not on the nearest step."
P "Movements recorded on the panel (Knobs That Move) are another way to do this. They belong to the sequence, so they work in the Standalone too."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
