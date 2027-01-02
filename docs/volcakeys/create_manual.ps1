$ErrorActionPreference = "Stop"
# Builds "Omega Volca Keys User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/volcakeys/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).volcakeys.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.volcakeys -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Three-Voice Chord Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a small synthesizer for chords. Its three oscillators play up to three notes, or join up on one note for a big lead or bass. They go through one filter and one envelope, and then an echo that softens as it repeats."

Pic "The front panel." "volcakeys.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A pattern of chords plays, in time with your song. In the Standalone, click the play button (the triangle) on the panel instead."
Bullet "Try the presets: click the > arrow at the top of the window."
Bullet "Play chords on a MIDI keyboard, or on the keys at the foot."
Bullet "Turn VOICE to hear the same notes in six ways."
Bullet "Turn DELAY FEEDBACK up for the echo, and TIME for its speed."
Bullet "Click REC and turn CUTOFF while the pattern plays, and the movement is recorded."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you often hold one thing down while you press or turn another. With one mouse you never have to. What you would hold stays down by itself here:"
$hands = @(
    @("Hold FUNC and press a button", "Right-click the button. Or click FUNC, which lights, and then the button"),
    @("Hold FUNC and press a key", "Click FUNC, then the key. FUNC goes out by itself after that one use"),
    @("Hold several keys for a chord", "Right-click each key, and it stays down. A plain click on any key lets them all go"),
    @("Hold a step and turn a knob", "Right-click FUNC first, which makes the keys the steps. Then right-click the step. It stays held, and the knobs set that step alone. Right-click it again to let go"),
    @("Hold FUNC and REC to erase while it plays", "Right-click REC. It goes on erasing until you click REC again"),
    @("Hold a chord while recording step by step", "Right-click its first notes, then click the last one"),
    @("Hold MEMORY and press a key", "Click MEMORY, then the key of the sequence")
)
Table @("With two hands", "With one mouse") $hands @(162, 270)
P "Only one step can be held at a time. It is also let go when you turn to another page or give the keys another job. Wherever this manual says right-click a button or a key, a click with your computer's Shift key held does the same."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "The large VOICE and OCTAVE knobs choose how the oscillators are used."
Bullet "The other knobs are in groups: VCO, VCF, LFO, EG and DELAY, with TEMPO and VOLUME."
Bullet "Buttons: play, REC, MEMORY and FUNC."
Bullet "Foot: the keys, a keyboard with its sharps, or the steps. The small lights under them show what is switched on."
P "The power button, the DC 9V and USB connectors and the MIDI IN socket are only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "There is no display. The status bar shows the value of the knob you turn, as a percentage or in its own units."
Bullet "Keys: a right-click holds a key down, so that you can build a chord. A plain click lets them all go."
Bullet "A click on the word SYNC above the sockets opens a menu with the settings for tempo and the SYNC sockets."

H2 "FUNC"
P "Many buttons and keys have a second job, printed by them. Click FUNC, and it lights; the next button or key you click does its second job, and FUNC goes out. For the other buttons there is a short cut: right-click the button. The keys always need FUNC. A right-click on FUNC itself changes the keys from a keyboard to the steps and back."
$table1 = @(
    @("Play", "ACTIVE STEP: the keys leave steps out"),
    @("REC", "ERASE while playing; STEP REC while stopped"),
    @("MEMORY", "WRITE: copies the sequence"),
    @("LENGTH", "DOUBLE: makes the sequence twice as long"),
    @("Key 1", "MOTION, on or off: whether the recorded knobs play"),
    @("Key 2", "SMOOTH, on or off: recorded knobs glide or jump"),
    @("Key 3", "CLEAR MOTION: forgets the recorded knobs"),
    @("Keys 4 to 6", "LFO WAVE: falling saw, triangle or square"),
    @("Key 7", "LFO TRIGGER SYNC, on or off"),
    @("Keys 8 to 10", "The sequence's speed: 1/1, 1/2 or 1/4 of TEMPO"),
    @("Key 11", "METRONOME, on or off. The echo is silent meanwhile"),
    @("Key 12", "STEP TRIGGER, on or off"),
    @("Key 13", "TEMPO DELAY, on or off"),
    @("Key 14", "FLUX, on or off"),
    @("Key 15", "CLEAR ACT.STP: brings back every step left out"),
    @("Key 16", "CLEAR ALL: the notes and recorded knobs")
)
Table @("After FUNC", "What it does") $table1 @(110, 322)
P "The numbers are those of the white keys, from the left."

# -- 5. Making the Sound ---------------------------------------------------------------
H1 "5. Making the Sound"
P "Unless it says otherwise, a knob goes from 0 to 100%."

H2 "Voice and Octave"
$table2 = @(
    @("POLY", "Up to three notes, one oscillator each. The default"),
    @("UNISON", "One note, all three oscillators"),
    @("OCTAVE", "One note with its octave"),
    @("FIFTH", "One note with its fifth"),
    @("UNISON RING", "One note, with the oscillators multiplied together for a metal sound"),
    @("POLY RING", "Up to three notes, multiplied in the same way")
)
Table @("VOICE", "What you hear") $table2 @(90, 342)
P "In POLY a fourth note takes the place of the oldest. OCTAVE: 32', 16', 8', 4', 2' or 1'. Default 8', where MIDI notes sound at their own pitch."

H2 "VCO"
Bullet "DETUNE: pulls the oscillators apart, for a wider sound. Default 25%."
Bullet "PORTAMENTO: how long the pitch takes to glide from note to note, up to 1.5 seconds. Default 0%."
Bullet "EG INT: how far the envelope pushes the pitch up, to two octaves. Default 0%."

H2 "VCF"
Bullet "CUTOFF: how bright it is. Default 60%."
Bullet "PEAK: makes the edge of the filter ring. Default 30%."
Bullet "EG INT: how far the envelope opens the filter. Default 30%."

H2 "LFO"
Bullet "RATE: from 0.08 to 40 times a second. Default 40%."
Bullet "PITCH INT: vibrato. Default 0%."
Bullet "CUTOFF INT: moves the filter. Default 0%."
Bullet "The wave: FUNC, then key 4, 5 or 6. Default triangle."
Bullet "TRIGGER SYNC: FUNC, then key 7. On, the wave starts again with the notes. Default off."

H2 "EG"
Bullet "ATTACK: how long the sound takes to rise, from 2 milliseconds to 3 seconds. Default 0%."
Bullet "DECAY/RELEASE: how long it takes to fall, from 30 milliseconds to 10 seconds. Default 50%."
Bullet "SUSTAIN: the level it falls to while you hold the keys. Default 50%."
P "The three notes share one envelope. It starts with the first key, and other keys join in where it is."

H2 "Delay"
Bullet "TIME: the gap between the echoes, from 12 milliseconds to 0.9 seconds. Default 55%."
Bullet "FEEDBACK: how loud the echo is, and how often it comes back. Default 0%, no echo."
Bullet "TEMPO DELAY: FUNC, then key 13. On, TIME chooses a part of a beat: 1/8, 1/6, 1/4, 1/3, 1/2, 2/3, 3/4 or a whole one. Default off."

H2 "Volume"
P "VOLUME: default 50%."

# -- 6. Sequences ----------------------------------------------------------------------
H1 "6. Sequences"
P "There are eight sequences, with up to three notes on every step. Whatever you change is kept at once; there is no need to save it."

H2 "Choosing and Copying"
Bullet "To choose: click MEMORY, then a key from 1 to 8. While one plays, the new one starts when it comes to its end."
Bullet "To copy: right-click MEMORY (WRITE), then the key to copy to. It replaces what was there, and you go on in the copy."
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
Bullet "LENGTH: click it, go to a page with < and >, then click the key of the last step. Shorter works too: any length from 1 to 64."
Bullet "DOUBLE: right-click LENGTH. The sequence is now twice as long, and the second half starts as a copy of the first, knob movements included. Good for a variation. If that would be more than 64, it does nothing."
Bullet "< and >: choose the page, steps 1 to 16, 17 to 32, 33 to 48 or 49 to 64. The light under its number shows it. The page that is playing blinks."
Bullet "Right-click < or >: the page follows the step that is playing. Right-click again, or click an arrow, to stay on one page."

H2 "Leaving Steps Out"
P "Right-click play (ACTIVE STEP). The keys show which steps play, and a click leaves one out. The sequence closes over the gap and gets shorter, so with two steps left out of sixteen it is fourteen long. Right-click play again when you are done. FUNC and key 15 bring every step back."

H2 "Other Ways to Play It"
Bullet "Speed: FUNC and key 8, 9 or 10 play the sequence at TEMPO, at half or at a quarter of it. The echo and TEMPO stay as they are."
Bullet "STEP TRIGGER (FUNC, then key 12): starts the envelope again on every step of a long note. Default off."
Bullet "FLUX (FUNC, then key 14): notes are recorded and played just when you play them, not on the nearest step. Default off. STEP TRIGGER does nothing with it."
Bullet "METRONOME (FUNC, then key 11): a click on the beat, for recording. Default off."

# -- 7. Knobs That Move ----------------------------------------------------------------
H1 "7. Knobs That Move"
P "The sequence can remember thirteen knobs for every step, all but PEAK, TEMPO and VOLUME. This is called motion."

H2 "Recording Movements"
Bullet "Click REC and let the sequence play."
Bullet "Turn a knob. Its movement is written down for once round the whole sequence, up to 64 steps, from where you began."
Bullet "Listen, and do the same with another knob if you like."
Bullet "Click REC again so that nothing more is recorded."
P "With SMOOTH on (FUNC, then key 2), the default, the knobs glide from step to step. Off, they jump."
P "A step that has nothing recorded for a knob leaves it where you set it. If you turn a knob while its movement plays, you hear your hand until the next step that has something recorded."

H2 "Steps with Their Own Settings"
P "With the keys as steps, right-click a step. The knobs are now for that step alone. Turn any of them, then right-click the step again to let it go. Use CUTOFF in this way to pick out one chord."

H2 "Switching Off and Clearing"
Bullet "MOTION ON/OFF: FUNC, then key 1. With it off, the knobs stay where you set them, and the movements are kept for later. Default on. Recording a new movement switches it on again."
Bullet "CLEAR MOTION: FUNC, then key 3."
P "There is no undo. Copy the sequence with WRITE before you try something drastic."

# -- 8. Playing and Tempo --------------------------------------------------------------
H1 "8. Playing and Tempo"

H2 "In a DAW"
P "The sequence plays when the DAW plays, at its tempo and its place in the song. Click play to rest it while the song goes on, and again to bring it back in time."
P "To use the machine's own TEMPO instead, click the word SYNC above the sockets and untick Follow the DAW's tempo. It then still starts and stops with the DAW, but always from the first step."

H2 "In the Standalone"
P "Play starts the sequence from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "Tempo"
P "TEMPO: 10 to 600 BPM, default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "If MIDI clock arrives, the sequence follows it instead of the DAW or TEMPO."

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
Bullet "SYNC IN: a pulse moves the sequence on, in place of any other clock. The machine still has to be playing."
Bullet "SYNC OUT: gives pulses while the sequence plays, to keep another instrument in step. They are always even, without any swing."
Bullet "PHONES: the whole sound, in mono."
P "Both SYNC sockets use one pulse for every second step. If the other instrument needs a pulse for every step, click the word SYNC above the sockets and choose it under SYNC sockets."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments."

# -- 10. MIDI --------------------------------------------------------------------------
H1 "10. MIDI"
Bullet "Notes on any MIDI channel play it, up to three at once. Middle C is C4, note 60."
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
P "Stab City and Night Shift have a variation in sequence 2. The tempo is used only when the sequence is not following your DAW."
$table3 = @(
    @("Paper Lantern", "96 BPM", "Soft, slow chords with an echo"),
    @("Stab City", "124 BPM", "Short chords, in time with their echo"),
    @("Fat Controller", "126 BPM", "A big unison bass"),
    @("Two Storeys", "112 BPM", "A lead in octaves"),
    @("Perfect Stranger", "120 BPM", "Fifths, low down"),
    @("Bell Foundry", "92 BPM", "Bells from UNISON RING"),
    @("Robot Choir", "100 BPM", "Chords through POLY RING"),
    @("Sunday Drive", "104 BPM", "Easy chords with a little vibrato"),
    @("Glass Stairs", "118 BPM", "High, plucked octaves over 48 steps"),
    @("Slow Tram", "72 BPM", "Low chords that glide"),
    @("Siren Song", "100 BPM", "A wailing lead"),
    @("Penny Whistle", "108 BPM", "High and thin, like a whistle"),
    @("Dub Office", "140 BPM", "Chords with an echo that swells"),
    @("Night Shift", "128 BPM", "A dark unison bass"),
    @("Marble Run", "132 BPM", "Rolling fifths over 56 steps"),
    @("Harbour Lights", "84 BPM", "Wide, slow chords")
)
Table @("Preset", "Tempo", "What it is") $table3 @(110, 62, 260)

# -- 12. In Omega Rack -----------------------------------------------------------------
H1 "12. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "Follow the DAW's tempo, in the menu you get from the word SYNC, means the rack's tempo, in the Standalone too. With it off, the machine keeps its own tempo, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 13. Automation Reference ----------------------------------------------------------
H1 "13. Automation Reference"
P "These can be automated from your DAW, by their names on the panel:"
Bullet "The sound: every knob, the LFO's wave and Trigger Sync, and Tempo Delay."
Bullet "The sequence: Sequence, Play / Stop, Record, Step Mode, Motion Smooth, Step Trigger, Flux, Tempo Divide, Metronome, Sync To Host, Sync Pulse Every and Tempo."
P "Movements recorded on the panel (Knobs That Move) are another way to do this. They belong to the sequence, so they work in the Standalone too."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
