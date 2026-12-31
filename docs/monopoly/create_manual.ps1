$ErrorActionPreference = "Stop"
# Builds "Omega MonoPoly User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/monopoly/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).monopoly.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.monopoly -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Four-Oscillator Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a synthesizer with four oscillators, after a much loved keyboard of 1981. The four can play one very fat note, a chord, or four notes of their own. In the arpeggiator they take turns, so that every note has a different sound."
P "They share one filter and one volume envelope. That is what makes it different from an ordinary four-voice synth: a chord is one sound, shaped as a whole."
P "The sounds it comes with are our own."

Pic "The front panel." "monopoly.jpg"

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
Bullet "Turn CUTOFF and RESONANCE, at the top right."
Bullet "Turn DETUNE, in the middle. All four oscillators drift apart, and the sound gets wide."
Bullet "Click POLY and hold a chord. Each note now has its own oscillator."
Bullet "Slide the third switch of the ARPEGGIATOR to ON and hold the chord again. In a DAW, press play and it keeps time with the song."

H2 "One Mouse Instead of Two Hands"
P "Nothing on this panel needs two buttons pressed at once. Two things are easier with a second hand, so there is a way round for both:"
$table1 = @(
    @("Hold some keys and turn the knobs", "Click HOLD, play the keys, and turn the knobs. They go on sounding until you click HOLD again"),
    @("Hold a chord and click CHORD MEMORY", "Click HOLD, play the chord, click CHORD MEMORY, then click HOLD again")
)
Table @("With two hands", "With one mouse") $table1 @(182, 250)

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left: the volume, the two modulation generators MG 1 and MG 2, PWM, the WHEEL settings, and the ARPEGGIATOR."
Bullet "Middle: PORTAMENTO, DETUNE and TRANSPOSE. Below them, EFFECTS and the five KEY ASSIGN keys."
Bullet "The yellow knobs: the four oscillators, VCO 1 to VCO 4, one above the other. The light in each comes on while it plays."
Bullet "Right: the filter, VCF, with its envelope below it, then the envelope of the volume, and noise."
Bullet "Bottom: the sockets, and two small switches of ours for the song."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: drag them, or click the place you want."
Bullet "Keys: click. A key that is on has a light."
P "The numbers 0 to 10 are printed round the knobs. The status bar shows the real value. The POWER switch is only for show."

# -- 5. The Oscillators ----------------------------------------------------------------
H1 "5. The Oscillators"
P "Each has a WAVEFORM, an OCTAVE and a LEVEL. VCO 2, 3 and 4 have a TUNE as well."
$table2 = @(
    @("WAVEFORM", "Triangle is soft, sawtooth is bright, PWM is a pulse that moves, PW a pulse that stays still", "Sawtooth"),
    @("OCTAVE", "16', 8', 4' or 2'. Each is an octave above the one before", "8'"),
    @("LEVEL", "How loud this oscillator is. 0 to 100%", "80%"),
    @("TUNE", "Up to 12 semitones down or up from VCO 1", "0"),
    @("MASTER TUNE", "Tunes everything, up to 2 semitones down or up", "0"),
    @("DETUNE", "Spreads the four apart: 1 and 3 go up, 2 and 4 go down. 0 to 100%", "10%"),
    @("TRANSPOSE", "Everything an octave down or up", "NORMAL"),
    @("PORTAMENTO TIME", "Glides from note to note. 0 is off, and full is more than two seconds", "0%"),
    @("NOISE LEVEL", "Adds noise. 0 to 100%", "0%")
)
Table @("Control", "What it does", "Default") $table2 @(100, 272, 60)

H2 "Pulse Width"
Bullet "PW, WIDTH: how narrow the pulse is for every oscillator set to PW. At 0 it is a square, hollow and full. Turn it up and it gets thin and nasal. 0 to 100%, default 0%."
Bullet "PWM: the same, but it moves. INTENSITY is how far, 0 to 100%, default 50%. The switch chooses what moves it: the filter's envelope (VCF EG), MG 1 or MG 2. Default MG 2."

# -- 6. The Filter and the Envelopes ---------------------------------------------------
H1 "6. The Filter and the Envelopes"
$table3 = @(
    @("CUTOFF", "Takes away the highs above this point. 16 Hz to 20 kHz", "1.2 kHz"),
    @("RESONANCE", "Makes the sound at the cutoff ring. At the top it whistles by itself. 0 to 100%", "15%"),
    @("EG INTENSITY", "How far the filter's envelope opens the filter. To the left of the middle it closes it instead. -100 to +100%", "+30%"),
    @("KBD TRACK", "Higher notes open the filter further. 0 to 100%", "50%")
)
Table @("Control", "What it does", "Default") $table3 @(100, 272, 60)
P "There are two envelopes. VCF EG is the filter's, and VCA EG is the volume's. Both have the same four knobs:"
$table4 = @(
    @("ATTACK", "How long it takes to rise. 2 ms to 10 s", "2 ms", "2 ms"),
    @("DECAY", "How long it takes to fall to SUSTAIN. 2 ms to 15 s", "0.6 s", "0.8 s"),
    @("SUSTAIN", "Where it stays while you hold the key. 0 to 100%", "40%", "80%"),
    @("RELEASE", "How long it takes to die away afterwards. 2 ms to 15 s", "0.3 s", "0.25 s")
)
Table @("Knob", "What it does", "VCF EG", "VCA EG") $table4 @(100, 192, 70, 70)

H2 "Output"
Bullet "VOLUME: 0 to 100%, default 70%."
Bullet "The switch beside it: HIGH is full level, LOW is much quieter, and OFF is silent. Default HIGH."

# -- 7. How the Keys Share the Oscillators ---------------------------------------------
H1 "7. How the Keys Share the Oscillators"
P "The four white KEY ASSIGN keys decide this. The default is UNISON."
$table5 = @(
    @("CHORD MEMORY", "One key plays a whole chord of up to four notes"),
    @("UNISON", "All four oscillators on the last key you played. The fattest sound"),
    @("UNISON/SHARE", "One key gets all four. Two keys get a pair each. Three or four get one each"),
    @("POLY", "Every key takes one oscillator, up to four notes")
)
Table @("Key", "What it does") $table5 @(110, 322)

H2 "Storing a Chord"
P "Hold two, three or four keys and click CHORD MEMORY while another of the four is lit. Now every key plays that chord, counted up from its lowest note. To store another, click UNISON first, hold the new keys, and click CHORD MEMORY again. It starts with a minor seventh."

H2 "The Other Switches"
Bullet "HOLD, the yellow key: notes go on after you let go. Click it again to end them. Default off."
Bullet "TRIGGER: MULTIPLE starts the envelopes again with every key. SINGLE starts them only when no other key is down, so joined notes flow into one another. Default SINGLE."
Bullet "AUTO DAMP: for POLY. ON, a note stops when you let its key go, although others are still held. OFF, it goes on until you let go of all of them, or play a new one. Default ON."
P "All the oscillators go through one filter and one volume envelope, so in POLY the last notes of a chord die away together."

# -- 8. The Arpeggiator ----------------------------------------------------------------
H1 "8. The Arpeggiator"
P "It plays the notes you hold one after another. Three switches set it:"
$table6 = @(
    @("FULL, 2 OCT, 1 OCT", "Over how many octaves. FULL is three", "1 OCT"),
    @("UP, DOWN, UP/DN", "In what order", "UP"),
    @("LATCH, ON, OFF", "LATCH goes on after you let go, until you play new keys", "OFF")
)
Table @("Switch", "What it does", "Default") $table6 @(100, 272, 60)
P "Try it with POLY and a different WAVEFORM and OCTAVE for each oscillator. Each note of the arpeggio then takes the next oscillator, and four sounds go round."

H2 "Its Speed"
Bullet "In a DAW, while the song plays: it keeps time with the song. ARPEGGIO STEPS PER BEAT, at the bottom, sets how fast: 1, 2, 4 or 8 steps to a beat. Default 4."
Bullet "While the song is stopped, with SONG SYNC at OFF, or in the Standalone: MG 2 FREQUENCY sets the speed. 0.05 to 25 Hz, default 5 Hz."
Bullet "If MIDI clock arrives, it follows that."
P "SONG SYNC is ON to begin with. These two switches are ours; the machine of 1981 did not have them."

# -- 9. Movement -----------------------------------------------------------------------
H1 "9. Movement"
P "MG 1 and MG 2 are slow, repeating movements. MG 2 has only a FREQUENCY, and moves PWM and the arpeggiator. MG 1 can do more:"
Bullet "FREQUENCY: 0.05 to 25 Hz, default 5.5 Hz. The light beside it blinks in time."
Bullet "WAVEFORM: triangle, falling, rising or square. Default triangle."

H2 "The Wheels"
P "These are the pitch wheel and the modulation wheel of your MIDI keyboard. The panel sets what they do."
Bullet "BEND, INTENSITY: how far the pitch wheel bends. Full is an octave. Default 17%, which is two semitones."
Bullet "MG 1, INTENSITY: how much MG 1 you get with the modulation wheel up. 0 to 100%, default 30%."
P "Under each is a switch for what it moves: VCO 1/SLAVES, PITCH or VCF. PITCH is all four oscillators, and the default. VCF is the filter. VCO 1/SLAVES bends VCO 1 against the others; with EFFECTS on, it bends the slaves instead."

# -- 10. Effects -----------------------------------------------------------------------
H1 "10. Effects"
P "Here one oscillator pushes the others about. Click the orange EFFECTS key to switch it on. The one that pushes is called the master, and the others are its slaves."
$table7 = @(
    @("SINGLE, DOUBLE", "SINGLE: VCO 1 is the master of the other three. DOUBLE: 1 is the master of 2, and 3 of 4", "SINGLE"),
    @("SYNC, S & X, X-MOD", "SYNC starts the slaves again with every wave of the master, for a tearing sound. X-MOD bends them by the master's wave, for bells and clangs. S & X does both", "SYNC"),
    @("X-MOD", "How much X-MOD. 0 to 100%", "30%"),
    @("FREQ MOD", "Moves the pitch of the slaves. With SYNC this is what makes it tear. 0 to 100%", "40%"),
    @("VCF EG, MG 1", "What FREQ MOD listens to", "VCF EG")
)
Table @("Control", "What it does", "Default") $table7 @(100, 272, 60)
P "Tune the slaves away from the master with TUNE and OCTAVE to hear the effect. Turn the master's LEVEL down if you want to hear only the slaves."
P "While EFFECTS is on, the oscillators stay in their groups. POLY then plays one note with SINGLE and two with DOUBLE."

# -- 11. The Sockets -------------------------------------------------------------------
H1 "11. The Sockets"
P "They are along the bottom edge."
Bullet "CV IN: the pitch, 1 volt for an octave, in place of the keys. 0 volts is the low C, note 36."
Bullet "TRIG IN: plays all four oscillators for as long as the voltage lasts."
Bullet "VCO: adds to the pitch, 1 volt for an octave."
Bullet "VCF: opens the filter, 1 volt for an octave."
Bullet "ARP: each pulse moves the arpeggiator one step. While a cable is in it, nothing else does."
Bullet "CV OUT: the pitch of the note."
Bullet "TRIG OUT: 5 volts while a note is on."
Bullet "OUTPUT: the whole sound."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments. A sequencer such as the 1601 can play this synth with two cables, to CV IN and TRIG IN."

# -- 12. MIDI --------------------------------------------------------------------------
H1 "12. MIDI"
P "It answers to notes on any MIDI channel, and to the pitch wheel, the modulation wheel and MIDI clock. How hard you play makes no difference."

# -- 13. Presets and Saving ------------------------------------------------------------
H1 "13. Presets and Saving"
P "Your DAW project saves everything: the knobs and switches, the stored chord and the cables. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too. Save your own work as a preset first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table8 = @(
    @("Four Strong", "Four detuned oscillators on one key"),
    @("Sub Floor", "A deep, round bass"),
    @("Round Robin", "An arpeggio where four sounds take turns. Hold a chord"),
    @("Four Hands", "Soft chords of up to four notes, with moving pulses"),
    @("Minor Machine", "A minor seventh on every key"),
    @("Tearing Sync", "A lead with SYNC, moved by the filter's envelope"),
    @("Struck Metal", "Bells made with X-MOD"),
    @("Paired Growl", "Two pairs of oscillators, with S & X and a slow movement"),
    @("Glass Brass", "A brass sound that opens slowly"),
    @("Octave Ladder", "An arpeggio up and down three octaves"),
    @("Upside Down", "The envelope closes the filter instead of opening it"),
    @("Far Wind", "Only noise, moved slowly")
)
Table @("Preset", "What it is") $table8 @(110, 322)

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SONG SYNC on, the arpeggiator follows the rack's play button and tempo, in the Standalone too."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "Your DAW can automate every knob and switch on the panel. They have the names you see there, with the section in front where it is needed, for example VCO 2 Tune or VCF Attack. Some have a longer name:"
Bullet "MG1 Wheel: the same as the modulation wheel of your keyboard, for when you have none."
Bullet "MG1 Wheel Intensity, Bend Intensity, Bend To and MG1 Wheel To: the WHEEL section."
Bullet "Effects Mode, Effects Pairs, Freq Mod and Freq Mod Source: the EFFECTS section."
Bullet "Arpeggiator, Arpeggio Range and Arpeggio Order."
Bullet "Sync To Host and Host Steps Per Quarter: the two song switches."
Bullet "The first cable of each input socket."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
