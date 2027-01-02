$ErrorActionPreference = "Stop"
# Builds "Omega DFAM User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/dfam/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).dfam.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.dfam -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Drum Synthesizer and Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a drum synthesizer with a sequencer of eight steps. It has two oscillators and noise, a strong filter, and three envelopes that die away after each hit. It makes kicks, toms, metal and bass lines, and it is at its best when the parts begin to disturb one another."
P "It works without a cable. The 24 sockets are there for when you want to change how it is wired."

Pic "The front panel." "dfam.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. In the Standalone, click RUN / STOP. It plays eight steps, all the same."
Bullet "Turn some of the PITCH knobs. Each is the pitch of one step."
Bullet "Turn some of the VELOCITY knobs down. Those steps become softer. All the way down, a step is silent."
Bullet "Turn VCO 1 EG AMOUNT to the right. Each hit now falls in pitch, like a kick or a tom."
Bullet "Turn up NOISE / EXT, and turn VCA DECAY up and down."
Bullet "Click the > arrow at the top of the window to hear the presets."
P "You can also play it from a MIDI keyboard: see MIDI."

H2 "One Mouse Instead of Two Hands"
P "Nothing on this panel needs two controls at once. Let the sequencer run while you turn the knobs. When it is stopped, each click on TRIGGER plays one hit."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top, from the left: the two oscillators with their envelope, the three mixer knobs, the filter, and the amplifier with VOLUME."
Bullet "Bottom: the tempo, the buttons, and a PITCH and a VELOCITY knob for each of the eight steps. A light shows the step."
Bullet "Right: the sockets. A name in a white box is an output."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: drag them, or click the place you want."
Bullet "Buttons: click."

# -- 5. The Oscillators ----------------------------------------------------------------
H1 "5. The Oscillators"
$table1 = @(
    @("VCO 1 and VCO 2 FREQUENCY", "The pitch of each, 8 Hz to 8.2 kHz", "65 and 97 Hz"),
    @("SQR / TRI", "The shape: square is hollow and buzzing, triangle is soft", "TRI"),
    @("VCO DECAY", "How long the pitch takes to fall. 2 ms to 5 s", "80 ms"),
    @("VCO 1 and VCO 2 EG AMOUNT", "How far each hit bends the pitch, up to 5 octaves. To the right it starts high and falls, to the left it starts low and rises", "0, the middle"),
    @("1>2 FM AMOUNT", "VCO 1 shakes VCO 2, for bells and metal. 0 to 100%", "0"),
    @("HARD SYNC", "VCO 2 starts again with every wave of VCO 1. The sound gets hard and bright when VCO 2 is higher", "OFF"),
    @("VCO 1&2 / OFF / VCO 2", "Which oscillators follow the PITCH knobs of the steps", "VCO 1&2")
)
Table @("Control", "What it does", "Default") $table1 @(120, 242, 70)
P "With that last switch at VCO 2, you can have a kick from VCO 1 that stays the same while VCO 2 plays a tune."

H2 "The Mixer"
P "VCO 1, NOISE / EXT and VCO 2 set how much of each goes to the filter. 0 to 100%. The defaults are 80%, 0% and 50%. High settings get warm and rough."

# -- 6. The Filter ---------------------------------------------------------------------
H1 "6. The Filter"
$table2 = @(
    @("HP / LP", "LP takes away the highs, HP the lows", "LP"),
    @("CUTOFF", "Where it begins, 20 Hz to 20 kHz", "2.5 kHz"),
    @("RESONANCE", "Makes the sound at the cutoff ring. With LP it whistles by itself near the top. 0 to 100%", "25%"),
    @("VCF DECAY", "How long the filter takes to close after a hit. 10 ms to 10 s", "0.25 s"),
    @("VCF EG AMOUNT", "How far each hit moves the filter, up to 6 octaves, up to the right and down to the left", "+35%"),
    @("NOISE / VCF MOD", "Noise shakes the filter, for a rough, sandy sound. With a cable in VCF MOD, that moves it instead. 0 to 100%", "0")
)
Table @("Control", "What it does", "Default") $table2 @(120, 242, 70)

# -- 7. The Amplifier ------------------------------------------------------------------
H1 "7. The Amplifier"
Bullet "VCA DECAY: how long the sound takes to die away. 5 ms to 10 s, default 0.3 s."
Bullet "FAST or SLOW: how the sound begins. SLOW takes a tenth of a second and swells. Default FAST."
Bullet "VOLUME: 0 to 100%, default 70%."

# -- 8. The Sequencer ------------------------------------------------------------------
H1 "8. The Sequencer"
Bullet "PITCH: up to 5 octaves down or up. The middle, the default, is the pitch of the FREQUENCY knobs. The status bar shows octaves; a semitone is about 0.08."
Bullet "VELOCITY: how hard the step hits. It changes the volume, how far the envelopes move the pitch and the filter, and a little how long the sound lasts. 0 to 5, default 4. At 0 the step is silent."
Bullet "RUN / STOP: starts and stops it. It is lit while it plays. In a DAW it plays only while the song does. The Standalone always opens stopped."
Bullet "ADVANCE: goes on to the next step and plays it."
Bullet "TRIGGER: plays the step it stands on."
P "The sequence always has eight steps. For a shorter one, turn VELOCITY down for rests."

H2 "Tempo"
Bullet "In a DAW: the steps keep time with the song, and are always on the step that belongs to that place. STEPS / BEAT sets how many there are in a beat: 1, 2, 4 or 8. Default 4."
Bullet "With HOST SYNC off, or in the Standalone: TEMPO sets the speed. 0.7 to 700 steps a second, default 4. The fastest are so quick that they become a tone. While it follows your DAW, turning TEMPO does nothing. Point at it, and the status bar shows the DAW's tempo."
Bullet "If MIDI clock arrives, it follows that."
Bullet "With a cable in ADV/CLOCK, only the pulses there move it on."
P "HOST SYNC is on to begin with. Click it to turn it off."
P "SMOOTH: rounds off the corners of the envelopes, so that notes do not click when they come close together. It is ON to begin with. OFF is a little sharper."

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. An input takes up to four cables, added together, and an output can feed any number of inputs."

H2 "Inputs"
$table3 = @(
    @("TRIGGER", "Plays a hit. The steps then no longer play by themselves, but they still move on and choose the pitch"),
    @("VELOCITY", "How hard each hit is, in place of the VELOCITY knobs. 5 volts is full"),
    @("EXT AUDIO", "Sound from elsewhere, in place of the noise. Turn up NOISE / EXT"),
    @("NOISE LEVEL", "Adds to NOISE / EXT"),
    @("VCF MOD", "Moves the cutoff, in place of the noise. NOISE / VCF MOD sets how far"),
    @("1>2 FM AMT", "Adds to 1>2 FM AMOUNT"),
    @("VCA CV", "Opens the amplifier"),
    @("VCA, VCF and VCO DECAY", "Makes that decay longer. Each 2 volts doubles it"),
    @("VCO 1 CV, VCO 2 CV", "The pitch, 1 volt for an octave"),
    @("TEMPO", "Speeds up TEMPO. Each volt doubles it. It does nothing while the steps follow the song"),
    @("RUN/STOP", "Runs while there is a voltage here, in place of the button"),
    @("ADV/CLOCK", "Each pulse goes on to the next step")
)
Table @("Socket", "What it does") $table3 @(100, 332)

H2 "Outputs"
$table4 = @(
    @("VCA", "The finished sound, before VOLUME"),
    @("VCA EG, VCF EG, VCO EG", "The three envelopes, up to 8 volts"),
    @("VCO 1, VCO 2", "The oscillators by themselves"),
    @("TRIGGER", "A short pulse for each hit"),
    @("VELOCITY, PITCH", "The knobs of the step that plays. PITCH is 1 volt for an octave")
)
Table @("Socket", "What it gives") $table4 @(100, 332)

H2 "Three Patches to Try"
Bullet "Longer high notes: PITCH to VCA DECAY."
Bullet "An uneven rhythm: turn HOST SYNC off, and patch PITCH to TEMPO. Now the high steps go by faster."
Bullet "A singing filter: VCO 2 to VCF MOD, and turn up NOISE / VCF MOD."

# -- 10. MIDI --------------------------------------------------------------------------
H1 "10. MIDI"
P "A note plays one hit and moves both oscillators. Middle C (note 60) is the pitch of the FREQUENCY knobs. The notes also move the sequence up and down while it runs."
P "The hit uses the PITCH and VELOCITY knobs of the step the sequencer stands on. So if you play it from a keyboard and hear nothing, that step may have its VELOCITY at 0. How hard you play makes no difference. It answers to every MIDI channel, and to MIDI clock."

# -- 11. Presets and Saving ------------------------------------------------------------
H1 "11. Presets and Saving"
P "Your DAW project saves everything: the knobs, switches and cables. A preset holds the same things, so you can use them in another project."
P "Loading any preset replaces all of this, the factory presets and Init too. Save your own work as a preset first if you want to keep it. It does not start or stop the sequencer."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table5 = @(
    @("Music Box", "A little tune with a bell-like sound"),
    @("Quick Hats", "Noise, short and long"),
    @("FM Toys", "Clanging toys"),
    @("Sequenced Bass", "A bass line that swells"),
    @("Kick Snare FM Osc 2", "A kick with noise on some steps"),
    @("Filter As An Oscillator", "The filter itself plays"),
    @("Insane Toms", "Falling toms, played by VCO 2 instead of the steps"),
    @("Swing Time", "PITCH changes the tempo. HOST SYNC is off"),
    @("Sequencer As An Oscillator", "VCO 1 shakes the tempo. HOST SYNC is off"),
    @("Talking Drum", "A drum whose filter speaks")
)
Table @("Preset", "What it is") $table5 @(150, 282)
P "Swing Time and Sequencer As An Oscillator have a cable to TEMPO, which only works with HOST SYNC off. So these two switch it off, and play at their own tempo instead of the song's."

# -- 12. In Omega Rack -----------------------------------------------------------------
H1 "12. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With HOST SYNC on, the steps follow the rack's play button and tempo, in the Standalone too."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 13. Automation Reference ----------------------------------------------------------
H1 "13. Automation Reference"
P "Your DAW can automate every knob and switch. Most have the names on the panel. These are the others:"
Bullet "VCO 1 Level, Noise / Ext Level and VCO 2 Level: the mixer."
Bullet "1 to 2 FM Amount, and Seq Pitch Mod (the VCO 1&2 / OFF / VCO 2 switch)."
Bullet "VCF Mode (HP or LP) and VCA EG Attack (FAST or SLOW)."
Bullet "Step 1 Pitch to Step 8 Pitch, and Step 1 Velocity to Step 8 Velocity."
Bullet "Run / Stop, Advance (press) and Trigger (press)."
Bullet "Sync To Host, Host Steps Per Quarter and Smooth Envelopes: the three small buttons at the bottom."
Bullet "The first cable of each input socket."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
