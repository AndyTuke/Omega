$ErrorActionPreference = "Stop"
# Builds "Omega Subharmonicon User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/subharmonicon/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).subharmonicon.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.subharmonicon -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Polyrhythmic Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a synthesizer that makes chords and rhythms out of simple divisions. Each of its two oscillators has two lower tones locked to it, called subharmonics, so you have six tones in all. Two small sequencers of four steps play them, driven by four rhythms that go in and out of step with one another. Set a few knobs, and it plays patterns that take a long time to come round."
P "It works without a cable. The sockets are there for when you want to change how it is wired."

Pic "The front panel." "subharmonicon.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. In the Standalone, click PLAY. Both sequencers play."
Bullet "Turn RHYTHM 1 to 4. Each one makes a sequencer step more often or less often."
Bullet "Turn some of the STEP knobs, for other notes."
Bullet "Turn the SUB 1 FREQ and SUB 2 FREQ knobs. The chord changes."
Bullet "Turn CUTOFF and VCA DECAY."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
Bullet "To turn knobs while you hear the sound: click EG until it blinks. The sound now stays on without a key or a step. Click it once more to end this."
Bullet "RESET and TRIGGER do more while you hold them, and one mouse cannot do anything else meanwhile. Your DAW can: switch Reset (hold) or Trigger (hold) on in its list of the plugin's parameters. It stays on until you switch it off."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Left: the two sequencers, the four rhythms with their SEQ 1 and SEQ 2 buttons, and the tempo."
Bullet "Middle: the two oscillators, each with two subharmonics. Below them, what the sequencer moves, and a level for each of the six tones."
Bullet "Right: the filter, the volume, two envelopes, and the sockets. A name in a white box is an output."
Bullet "Bottom: a few settings."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: drag them, or click the place you want."
Bullet "Buttons: click. On SEQ OCT, QUANTIZE and CLOCKS / BEAT, a click goes to the next setting and a right-click to the one before."

# -- 5. The Six Tones ------------------------------------------------------------------
H1 "5. The Six Tones"
$table1 = @(
    @("VCO 1 FREQ and VCO 2 FREQ", "The pitch of each oscillator, from middle C (262 Hz) to four octaves higher", "262 and 392 Hz"),
    @("SUB 1 FREQ, SUB 2 FREQ", "How many times lower each subharmonic is than its oscillator, from 1 to 16", "2 and 3; 2 and 5"),
    @("The six LEVEL knobs", "How loud each tone is. 0 to 100%", "30 to 60%"),
    @("SQUARE, PWM, SAW", "The shape of an oscillator and its subharmonics. See below", "SQUARE")
)
Table @("Control", "What it does", "Default") $table1 @(110, 252, 70)
P "At 2 a subharmonic is an octave lower, at 3 an octave and a fifth, and at 4 two octaves. Because they are exact divisions, they always sound in tune with their oscillator."
P "The three shapes:"
Bullet "SQUARE: all three tones are hollow squares."
Bullet "PWM: the oscillator is a square whose width moves with SUB 1, and the subharmonics are bright sawtooths. A rough, busy sound."
Bullet "SAW: all three are sawtooths."
P "With all six levels high the sound gets warm and rough. DRIFT, at the bottom, lets the tuning wander a little, as old oscillators do. It is ON to begin with."

# -- 6. The Rhythms --------------------------------------------------------------------
H1 "6. The Rhythms"
P "There is one clock. Each RHYTHM knob lets through only every second pulse, every third and so on, up to every 16th. Fully right is every pulse. The status bar shows it as /1 to /16. To begin with, they are /2, /3, /4 and /5."
P "The SEQ 1 and SEQ 2 buttons under each knob choose which sequencer it moves. You can light both, or none. To begin with, RHYTHM 1 and 2 go to sequencer 1, and RHYTHM 3 and 4 to sequencer 2. With two rhythms on one sequencer, it steps whenever either of them comes."
P "RHYTHM XOR, at the bottom: when two rhythms come at the same moment, they cancel each other, and there is no step. Default OFF."

# -- 7. The Sequencers -----------------------------------------------------------------
H1 "7. The Sequencers"
P "Each has four STEP knobs. The middle is no change; to the right is higher and to the left lower. The lights show the steps that play."
Bullet "SEQ OCT: how far a knob reaches, 5, 2 or 1 octaves each way. Default 2."
Bullet "QUANTIZE: keeps the notes in tune. Default 12-ET."
$table2 = @(
    @("OFF", "No light. The pitch moves smoothly"),
    @("12-ET", "Every semitone, as on a piano"),
    @("8-ET", "Only the notes of a major scale"),
    @("12-JI, 8-JI", "The same two, in the pure tuning that singers use. Some chords sound calmer")
)
Table @("QUANTIZE", "What it does") $table2 @(90, 342)

H2 "Seq 1 Assign and Seq 2 Assign"
P "These three buttons for each sequencer choose what its steps move. Sequencer 1 belongs to VCO 1, and sequencer 2 to VCO 2."
Bullet "OSC: the pitch of the oscillator, and its subharmonics with it. This is on to begin with."
Bullet "SUB 1, SUB 2: the division of that subharmonic, by up to 8. The melody then jumps along the subharmonics."

# -- 8. Buttons ------------------------------------------------------------------------
H1 "8. Buttons"
Bullet "PLAY: starts and stops the clock. It is lit while it plays. In a DAW it plays only while the song does, and the button lets you silence it or bring it back in time. The Standalone always opens stopped."
Bullet "RESET: goes back to step 1. Hold it, and both sequencers stay on step 1 while the rhythms go on."
Bullet "NEXT: both sequencers go on by one step. You hear only the pitch change, as it does not start a new sound."
Bullet "EG: whether the steps start the envelopes. Lit is yes, the default. Click again and it blinks: the sound stays on. Click again and it is dark: the steps change the pitch but start no sound."
Bullet "TRIGGER: starts a sound now. With EG dark, the sound lasts for as long as you hold the button."

# -- 9. The Filter and the Envelopes ---------------------------------------------------
H1 "9. The Filter and the Envelopes"
$table3 = @(
    @("CUTOFF", "Takes away the highs above this point. 20 Hz to 20 kHz", "3 kHz"),
    @("RESONANCE", "Makes the sound at the cutoff ring. Near the top it whistles by itself. 0 to 100%", "25%"),
    @("VCF EG AMT", "How far each sound moves the filter, up to 5 octaves. To the right it opens it, to the left it closes it", "+40%"),
    @("VCF ATTACK, VCF DECAY", "How long the filter's movement takes to rise and to fall", "5 ms, 0.4 s"),
    @("VCA ATTACK, VCA DECAY", "The same for the volume", "3 ms, 0.6 s"),
    @("VOLUME", "0 to 100%", "70%")
)
Table @("Control", "What it does", "Default") $table3 @(110, 252, 70)
P "The attacks go from 1 ms to 10 s, and the decays from 5 ms to 10 s. A step that comes during an attack does not start it again, so with a long attack, some steps only change the pitch."
P "SMOOTH: rounds off the corners of the envelopes, so that notes do not click when they come close together. It is ON to begin with. OFF is a little sharper."

# -- 10. Tempo -------------------------------------------------------------------------
H1 "10. Tempo"
Bullet "In a DAW: the clock follows the song, and all the rhythms are where they would be had they played from the start of the song. CLOCKS / BEAT sets how many pulses there are in a beat: 1, 2, 4 or 8. Default 4."
Bullet "With HOST SYNC off, or in the Standalone: TEMPO sets the speed, from one pulse in 3 seconds to 50 a second. Default 4 a second. While it follows your DAW, turning TEMPO does nothing. Point at it, and the status bar shows the DAW's tempo."
Bullet "If MIDI clock arrives, it follows that."
Bullet "With a cable in CLOCK, only the pulses there count."
P "HOST SYNC is on to begin with. Click it to turn it off."

# -- 11. The Sockets -------------------------------------------------------------------
H1 "11. The Sockets"
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. An input takes up to four cables, added together, and an output can feed any number of inputs. MIDI IN is only for show."

H2 "Inputs"
$table4 = @(
    @("VCO 1, VCO 2", "The pitch, 1 volt for an octave. A cable in VCO 1 moves both, until VCO 2 has one of its own"),
    @("VCO 1 SUB, VCO 2 SUB", "Moves the divisions of both subharmonics. 5 volts goes through all of them"),
    @("VCO 1 PWM, VCO 2 PWM", "The width of the square"),
    @("VCA", "Opens the volume. 8 volts is full"),
    @("CUTOFF", "Opens the filter, 1 volt for an octave"),
    @("PLAY", "Plays while there is a voltage"),
    @("RESET, TRIGGER", "As the buttons. TRIGGER lasts as long as the voltage"),
    @("RHYTHM 1 to 4", "Moves that rhythm knob. A positive voltage makes it faster"),
    @("CLOCK", "Each pulse is one of the clock")
)
Table @("Socket", "What it does") $table4 @(110, 322)

H2 "Outputs"
$table5 = @(
    @("VCA", "The finished sound, before VOLUME"),
    @("VCO 1, VCO 2 and their SUB 1, SUB 2", "The six tones by themselves"),
    @("VCA EG, VCF EG", "The two envelopes, up to 8 volts"),
    @("SEQ 1, SEQ 2", "The pitch of the step, 1 volt for an octave"),
    @("SEQ 1 CLK, SEQ 2 CLK", "A pulse for every step of that sequencer. Good for driving another instrument"),
    @("CLOCK", "The clock before the rhythms"),
    @("TRIGGER", "A pulse whenever a sound starts")
)
Table @("Socket", "What it gives") $table5 @(110, 322)

# -- 12. MIDI --------------------------------------------------------------------------
H1 "12. MIDI"
P "A key starts a sound and moves both oscillators. Middle C (note 60) is the pitch of the FREQ knobs. The sound stays up for as long as you hold the key. The pitch stays where you put it after you let go, also for the sequencers, so you can move a whole pattern from the keyboard. Play middle C to put it back."
P "How hard you play makes no difference. It answers to every MIDI channel, and to MIDI clock."

# -- 13. Presets and Saving ------------------------------------------------------------
H1 "13. Presets and Saving"
P "Your DAW project saves everything: the knobs, switches, buttons and cables. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too. Save your own work as a preset first if you want to keep it. It does not start or stop the sequencers."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table6 = @(
    @("Aquatic Chords", "Soft chords that open like bubbles"),
    @("Mellow Harmonies", "Slow and warm, in a pure major scale"),
    @("Slip & Fall", "The steps move the subharmonics, without a scale"),
    @("Point Zero", "Very slow and deep"),
    @("Three Hands On The Wheel", "Three or four rhythms on each sequencer, with RHYTHM XOR"),
    @("Bateria", "The filter as a drum"),
    @("Spiral Ways", "Slow swells"),
    @("Star-Gate", "High, quick bells"),
    @("Poly Rock", "Hard squares. The clock opens the volume through a cable"),
    @("Cloud Path", "Long notes that melt into one another")
)
Table @("Preset", "What it is") $table6 @(140, 292)

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With HOST SYNC on, the clock follows the rack's play button and tempo, in the Standalone too."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "Your DAW can automate every knob, switch and button. Most have the names on the panel. These are worth knowing:"
Bullet "Seq 1 Step 1 to Seq 2 Step 4."
Bullet "VCO 1 Sub 1 Division and the like: the SUB FREQ knobs."
Bullet "Rhythm 1 To Seq 1 and the like: the buttons under the rhythms."
Bullet "Seq 1 Assign Osc 1 and the like: the assign buttons."
Bullet "Rhythm Logic XOR, Oscillator Drift, Smooth Envelopes, Sync To Host and Host Steps Per Quarter: the settings at the bottom."
Bullet "EG (Off, On or Held)."
Bullet "Play (press) and Next (press): one click each time you switch them on. Reset (hold) and Trigger (hold) stay on until you switch them off."
Bullet "The first cable of each input socket."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
