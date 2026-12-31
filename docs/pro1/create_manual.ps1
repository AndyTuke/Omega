$ErrorActionPreference = "Stop"
# Builds "Omega Pro-1 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/pro1/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).pro1.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.pro1 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("One-Voice Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a synthesizer that plays one note at a time, after a famous little synth of 1981. It has two oscillators, a strong filter, and a lot of ways to make one part move another. It is good at hard basses, screaming leads and strange noises."
P "It also has an arpeggiator and a simple sequencer with two banks of notes."
P "The sounds it comes with are our own."

Pic "The front panel." "pro1.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and play some notes on your MIDI keyboard. In the Standalone, choose your keyboard under Options, Audio/MIDI Settings."
Bullet "Click the > arrow at the top of the window to hear the presets."
Bullet "Turn CUTOFF and RESONANCE, in the FILTER section."
Bullet "Turn up OSC B in the MIXER. A second oscillator joins in, very slightly out of tune, and the sound gets thicker."
Bullet "Push up the modulation wheel of your keyboard. The pitch wobbles."
Bullet "Slide ARP up to UP and hold a chord. In a DAW, press play and it keeps time with the song."

H2 "One Mouse Instead of Two Hands"
P "Nothing on this panel needs two controls at once. These help if you have only a mouse:"
Bullet "To turn knobs while you hear the sound, slide DRONE up. It sounds without a key."
Bullet "To keep an arpeggio going, hold the chord, slide RECORD up, and let go. See The Arpeggiator."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left: MODULATION. Its knobs choose how much of a movement you want, and the five switches where it goes."
Bullet "Top: the fifteen sockets."
Bullet "Middle: OSCILLATOR A, OSCILLATOR B, the MIXER and GLIDE. Below them the LFO/CLOCK, SEQUENCER, ARP and MODE switches."
Bullet "Right: the FILTER with its envelope, the AMPLIFIER with its own, MASTER TUNE and VOLUME."
Bullet "Bottom: two small switches of ours for the song."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: drag them, or click the place you want."
P "The numbers 0 to 10 are printed round the knobs. The status bar shows the real value. The MIDI IN socket is only for show."

# -- 5. The Oscillators ----------------------------------------------------------------
H1 "5. The Oscillators"
$table1 = @(
    @("FREQUENCY", "Tunes the oscillator up to 7 semitones down or up", "0. B a touch higher"),
    @("OCTAVE", "Four octaves, 0 to 3", "2"),
    @("SHAPE", "Sawtooth is bright and pulse is hollow. B has a soft triangle too. Each is a switch, so you can use them together", "Sawtooth"),
    @("PULSE WIDTH", "From a thin pulse through a full square in the middle to thin again. 0 to 100%", "50%"),
    @("SYNC (A)", "A starts again with every wave of B, for a hard, tearing sound. It is best when A is higher than B and its pitch moves", "OFF"),
    @("LO FREQ (B)", "B goes seven octaves down and becomes a slow movement for MODULATION", "NORMAL"),
    @("KYBD (B)", "At OFF, B stays at one pitch whatever you play", "KYBD")
)
Table @("Control", "What it does", "Default") $table1 @(100, 272, 60)
P "MASTER TUNE tunes everything, up to 2 semitones down or up."

H2 "The Mixer"
P "OSC A, OSC B and NOISE/EXT set how much of each goes to the filter. 0 to 100%. A starts at 80% and the other two at 0%. With a cable in the EXT socket, the third knob is for that sound instead of the noise."

H2 "Glide"
P "RATE is how long it takes to slide from note to note. 0 is off, the default, and full is more than two seconds. At NORMAL it always glides. At AUTO, it glides only when you play the next key before you let go of the last."

# -- 6. The Filter and the Envelopes ---------------------------------------------------
H1 "6. The Filter and the Envelopes"
$table2 = @(
    @("CUTOFF", "Takes away the highs above this point. 16 Hz to 20 kHz", "900 Hz"),
    @("RESONANCE", "Makes the sound at the cutoff ring. At the top it whistles by itself. 0 to 100%", "20%"),
    @("ENVELOPE AMOUNT", "How far each note opens the filter. 0 to 100%", "35%"),
    @("KEYBOARD AMOUNT", "Higher notes open the filter further. 0 to 100%", "50%")
)
Table @("Control", "What it does", "Default") $table2 @(110, 262, 60)
P "The FILTER and the AMPLIFIER have an envelope each, with the same four knobs. The amplifier's shapes the volume."
$table3 = @(
    @("ATTACK", "How long it takes to rise. 2 ms to 8 s", "2 ms", "2 ms"),
    @("DECAY", "How long it takes to fall to SUSTAIN. 2 ms to 12 s", "0.5 s", "0.6 s"),
    @("SUSTAIN", "Where it stays while you hold the key. 0 to 100%", "30%", "80%"),
    @("RELEASE", "How long it takes to die away afterwards. 2 ms to 12 s", "0.3 s", "0.2 s")
)
Table @("Knob", "What it does", "FILTER", "AMPLIFIER") $table3 @(100, 192, 70, 70)
P "VOLUME: 0 to 100%, default 70%."

# -- 7. Modulation ---------------------------------------------------------------------
H1 "7. Modulation"
P "Modulation means one part moving another. It works in two steps: FROM and TO."

H2 "From"
P "There are three movements, each with an AMOUNT from 0 to 100% and a ROUTE switch:"
Bullet "FIL ENV: the filter's envelope, once for each note. Default 0%."
Bullet "OSC B: the second oscillator. At its normal pitch this gives metal and bells; at LO FREQ, a slow movement. Default 0%."
Bullet "LFO: the slow, repeating movement of the LFO/CLOCK section. Default 15%."
P "ROUTE decides how it gets there. At WHEEL, the default, you hear it only as far as the modulation wheel is up. At DIRECT it is always there."

H2 "To"
P "Each of the five switches takes what comes by the wheel (WH), what comes directly (DIR), or nothing (OFF): the pitch and the pulse width of each oscillator, and the filter. To begin with, the two pitches are at WH and the rest are OFF."
P "For example, for a sound that opens and closes slowly: set the LFO's ROUTE to DIRECT and turn up its AMOUNT, set the FILTER switch to DIR, and turn the LFO's FREQUENCY down."

H2 "The LFO"
Bullet "FREQUENCY: 0.1 to 30 Hz, default 6 Hz."
Bullet "SHAPE: sawtooth, triangle and square, together if you like. Default triangle."
P "It is also the clock of the arpeggiator and the sequencer when they do not follow the song."

# -- 8. The Mode Switches --------------------------------------------------------------
H1 "8. The Mode Switches"
$table4 = @(
    @("POLY", "With two or more keys held, oscillator A plays the lowest and B the highest. They still share one filter and one volume. Default MONO"),
    @("RETRIG", "The last key sounds, and every key starts the envelopes again. At NORMAL, the default, the lowest key sounds, and joined notes flow into one another"),
    @("REPEAT/EXT", "While you hold a key, the LFO starts the envelopes over and over. With a cable in GATE/CLK, the cable does it. Default NORMAL"),
    @("DRONE", "Sounds without a key. Default OFF")
)
Table @("Switch", "What it does") $table4 @(100, 332)
P "The GATE light is on while a note lasts."

# -- 9. The Arpeggiator ----------------------------------------------------------------
H1 "9. The Arpeggiator"
P "It plays the keys you hold one after another. ARP at UP goes upwards, and at UP/DOWN there and back. OFF is the default."
P "To keep it going after you let go: hold the keys, slide RECORD in the SEQUENCER section up, and let go. Other keys you hold now are added for as long as you hold them. Slide RECORD down to end it."

# -- 10. The Sequencer -----------------------------------------------------------------
H1 "10. The Sequencer"
P "It has two banks, SEQ 1 and SEQ 2, of up to 64 notes each. All the notes have the same length. It comes with a scale upwards in SEQ 1 and downwards in SEQ 2."

H2 "Playing It"
P "Make sure RECORD is down, at PLAY, and slide SEQUENCER to SEQ 1 or SEQ 2. In a DAW it starts with the song. In the Standalone it starts at once. OFF stops it."
P "A key on your keyboard moves the whole line. Middle C (note 60) puts it back where it was written."

H2 "Writing One"
Bullet "Slide RECORD up."
Bullet "Slide SEQUENCER to the bank you want."
Bullet "Play the notes one by one, on your MIDI keyboard. The first one empties the bank. You do not have to keep time."
Bullet "For a rest, slide RECORD down and up again."
Bullet "Slide RECORD down. The line plays."
P "To add notes to the end later, slide RECORD up again. This also writes a rest first. To start over instead, slide SEQUENCER to OFF and back before you play. After 64 notes the next one starts the bank again."

# -- 11. Tempo -------------------------------------------------------------------------
H1 "11. Tempo"
Bullet "In a DAW, while the song plays: the arpeggiator and the sequencer keep time with the song. STEPS PER BEAT, at the bottom, sets how fast: 1, 2, 4 or 8. Default 4. The sequencer also follows the place in the song."
Bullet "With SONG SYNC at OFF, or in the Standalone: the FREQUENCY of the LFO/CLOCK sets the speed."
Bullet "If MIDI clock arrives, they follow that."
P "SONG SYNC is ON to begin with. These two switches are ours; the synth of 1981 did not have them. The LFO's own movement always keeps the speed of its knob."

# -- 12. The Sockets -------------------------------------------------------------------
H1 "12. The Sockets"
P "A small triangle by the name shows whether it is an input (down) or an output (up). The inputs:"
$table5 = @(
    @("MOD WH CV", "Adds to the modulation wheel. 5 volts is all the way up"),
    @("OSC CV", "The pitch of both oscillators, 1 volt for an octave, in place of the keys. 0 volts is the low C, note 36"),
    @("GATE/CLK", "Plays a note for as long as the voltage lasts. With REPEAT/EXT up it is also the clock of the arpeggiator and the sequencer"),
    @("LFO CV", "Makes the LFO faster. Each volt doubles it"),
    @("EXT", "Sound from another instrument, through this filter, in place of the noise. Turn up NOISE/EXT. With REPEAT/EXT up, a loud sound here plays the envelopes too"),
    @("CUTOFF CV", "Opens the filter, 1 volt for an octave"),
    @("RESO CV", "Adds to RESONANCE. 5 volts is all of it")
)
Table @("Socket", "What it does") $table5 @(100, 332)
P "The outputs:"
$table6 = @(
    @("LFO OUT", "The movement of the LFO"),
    @("KYBD CV", "The pitch of the note, with its glide"),
    @("GATE", "5 volts while a note lasts"),
    @("MIXER", "The oscillators before the filter"),
    @("FILTER ENV, AMP ENV", "The two envelopes"),
    @("PHONES, AUDIO OUT", "The whole sound. Both are the same")
)
Table @("Socket", "What it gives") $table6 @(100, 332)
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments. A sequencer such as the 1601 can play this synth with two cables, to OSC CV and GATE/CLK."

# -- 13. MIDI --------------------------------------------------------------------------
H1 "13. MIDI"
P "It answers to notes on any MIDI channel, and to the pitch wheel (2 semitones each way), the modulation wheel and MIDI clock. How hard you play makes no difference."

# -- 14. Presets and Saving ------------------------------------------------------------
H1 "14. Presets and Saving"
P "Your DAW project saves everything: the knobs and switches, the two banks of the sequencer and the cables. A preset holds the same things, so you can use them in another project."
P "A factory preset changes the knobs, the switches and the cables, but the notes in the two banks stay. Init, or a preset you saved yourself, replaces the notes too, so save your work first if you want to keep it. The arpeggio presets wait for a key, and none starts playing by itself."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table7 = @(
    @("Fat Bass", "Both oscillators, low and thick"),
    @("Sync Lead", "A tearing lead with SYNC, moved by the filter's envelope"),
    @("Rubber Bass", "Short and bouncy"),
    @("Soft Brass", "Opens slowly"),
    @("Two-Hand Fifths", "POLY: play two keys"),
    @("Slow Width", "A pulse that moves slowly"),
    @("Clang", "Bells, made by oscillator B shaking A"),
    @("Whistler", "The filter whistles the tune by itself"),
    @("Up The Stairs", "An arpeggio. Hold a chord"),
    @("Repeater", "REPEAT: hold a key"),
    @("Wind", "Only noise, moved slowly"),
    @("Zap", "The pitch falls with every note")
)
Table @("Preset", "What it is") $table7 @(110, 322)

# -- 15. In Omega Rack -----------------------------------------------------------------
H1 "15. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SONG SYNC on, the arpeggiator and the sequencer follow the rack's play button and tempo, in the Standalone too."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 16. Automation Reference ----------------------------------------------------------
H1 "16. Automation Reference"
P "Your DAW can automate every knob and switch on the panel. They have the names you see there, with the section in front where it is needed, for example Osc A Frequency or Filter Attack. These are worth knowing:"
Bullet "Mod Wheel: the same as the modulation wheel of your keyboard, for when you have none."
Bullet "Mod Filter Env, Mod Osc B and Mod LFO, each with Amount and Route: the FROM side of MODULATION."
Bullet "Osc A Freq Mod, Osc A PW Mod, Osc B Freq Mod, Osc B PW Mod and Filter Mod: the TO side."
Bullet "LFO / Clock Frequency, Sequencer, Sequencer Record and Arpeggiator."
Bullet "Keyboard Voices (POLY), Trigger Mode (RETRIG), Repeat / Ext and Drone."
Bullet "Sync To Host and Host Steps Per Quarter: the two song switches."
Bullet "The first cable of each input socket."
P "The notes of the sequencer cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
