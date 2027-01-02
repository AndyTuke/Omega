$ErrorActionPreference = "Stop"
# Builds "Omega Mother-32 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/mother32/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).mother32.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.mother32 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Synthesizer and Sequencer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a synthesizer that plays one note at a time, with a sequencer of up to 32 steps. It has one oscillator, noise, a strong filter, an envelope and a slow, repeating movement called the LFO. It keeps 64 patterns."
P "It works without a cable. The sockets are there for when you want to change how it is wired."

Pic "The front panel." "mother32.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track. Play some notes on your MIDI keyboard. In the Standalone, choose your keyboard under Options, Audio/MIDI Settings."
Bullet "Press play in your DAW. In the Standalone, click RUN / STOP. A bass line plays."
Bullet "Turn CUTOFF, RESONANCE and DECAY."
Bullet "Click some of the step buttons, 1 to 8. A dark one is a rest."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "One Mouse Instead of Two Hands"
P "On the hardware you hold (SHIFT) and press another button. Here you click (SHIFT) on, click the other button, and click (SHIFT) off again:"
$table1 = @(
    @("SHIFT and RUN / STOP, to record", "Click (SHIFT), RUN / STOP, then (SHIFT) again. RUN / STOP blinks while you are recording"),
    @("SHIFT and RESET, for an accent", "Click (SHIFT), RESET, then (SHIFT) again. For one step, click the small ACCENT button at the bottom"),
    @("SHIFT and PATTERN, for another bank", "Click (SHIFT), PATTERN, then (SHIFT) again, and then a step button for the bank"),
    @("Hold HOLD while you turn a knob", "Switch Hold (hold) on in the same list")
)
Table @("Two hands", "One mouse") $table1 @(150, 282)
P "To turn knobs while you hear the sound, let the sequencer run, or set the switch beside VOLUME to ON."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top row: the oscillator, MIX, the filter and the volume."
Bullet "Second row: glide, and what moves the oscillator and the filter."
Bullet "Third row: the tempo, the LFO, the envelope and VC MIX."
Bullet "Below: the buttons of the sequencer. The bottom line has small buttons for the step you are editing, and some settings."
Bullet "Right: the sockets. A name in a white box is an output."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Switches: drag them, or click the place you want."
Bullet "Buttons: click. On NOTE, GATE and RATCHET, a click goes up and a right-click goes down. On STEPS / BEAT, TEMPO JACK and ASSIGN OUT, a click goes to the next setting and a right-click to the one before."

# -- 5. The Sound ----------------------------------------------------------------------
H1 "5. The Sound"
$table2 = @(
    @("FREQUENCY", "Tunes the oscillator, up to an octave down or up", "0"),
    @("PULSE / SAW", "The shape: saw is full and bright, pulse is hollow", "SAW"),
    @("PULSE WIDTH", "From a thin, reedy pulse through a full square in the middle to thin again. 2 to 98%", "50%"),
    @("MIX", "From the oscillator alone to the noise alone. With a cable in EXT AUDIO, that sound takes the place of the noise", "VCO"),
    @("GLIDE", "How long the pitch slides from note to note. 2 ms to 3 s. Keys always glide; steps only where you ask for it", "80 ms"),
    @("HP / LP", "LP takes away the highs, HP the lows", "LP"),
    @("CUTOFF", "Where the filter begins, 20 Hz to 20 kHz", "1.5 kHz"),
    @("RESONANCE", "Makes the sound at the cutoff ring. With LP it whistles by itself near the top. 0 to 100%", "30%"),
    @("VOLUME", "0 to 100%", "70%")
)
Table @("Control", "What it does", "Default") $table2 @(110, 252, 70)

H2 "The Envelope"
P "Each note starts it: it rises over ATTACK and falls over DECAY."
Bullet "ATTACK: 1 ms to 5 s, default 3 ms."
Bullet "DECAY: 5 ms to 10 s, default 0.35 s."
Bullet "SUSTAIN: at ON, the sound stays up for as long as the note lasts. Default OFF."
Bullet "The switch beside VOLUME: at EG, the envelope shapes the volume. At ON, the sound never stops. Default EG."

H2 "The LFO"
P "LFO RATE goes from 0.1 to 350 Hz, default 5 Hz. The switch chooses a triangle, which glides, or a square, which jumps. The light follows it."

H2 "Movement"
$table3 = @(
    @("First EG / LFO", "What moves the oscillator. Default LFO"),
    @("VCO MOD AMOUNT", "How far. For the pitch that is up to 2 octaves. 0 to 100%, default 0"),
    @("PW / FREQ", "Whether it moves the pulse width or the pitch. Default FREQ"),
    @("Second EG / LFO", "What moves the filter. Default EG"),
    @("VCF MOD AMOUNT", "How far, up to 5 octaves. 0 to 100%, default 35%"),
    @("+ / -", "Whether it opens the filter or closes it. Default +")
)
Table @("Control", "What it does") $table3 @(110, 322)

# -- 6. The Sequencer ------------------------------------------------------------------
H1 "6. The Sequencer"
P "RUN / STOP starts and stops it, and is lit while it plays. In a DAW it plays only while the song does, and the button lets you silence it or bring it back in time. The Standalone always opens stopped. RESET goes back to step 1. HOLD repeats the step for as long as you hold the button."

H2 "Writing a Pattern"
P "Click (STEP), so that it is lit. The eight step buttons are now the pattern:"
Bullet "Click a step to turn it on or off. A lit step plays."
Bullet "The step you clicked last is also the one you edit. Its light stays on, and its values appear below, at NOTE, GATE and so on."
Bullet "To change its note, click NOTE for a semitone up, or right-click for one down. Or play a key on your MIDI keyboard: the note goes into the step, and turns it on."
P "To choose a step without turning it on or off, click (KB) first and then the step."
P "The small buttons at the bottom change that step:"
$table4 = @(
    @("NOTE", "The pitch"),
    @("GATE", "How long the note lasts, from 1/8 of a step to 8/8. At 8/8 it runs on into the next step"),
    @("RATCHET", "Plays the note 1, 2, 3 or 4 times within the step"),
    @("GLIDE", "The pitch slides to this step, as slowly as GLIDE says"),
    @("ACCENT", "This step is louder and brighter"),
    @("REST", "The step is silent. The same as turning it off")
)
Table @("Button", "What it does") $table4 @(90, 342)

H2 "Longer Patterns"
P "A pattern has up to 32 steps. The buttons 1-8, 9-16, 17-24 and 25-32 choose which eight you see. To set where it ends, click SET END, then a page if you need one, and then the last step. All patterns are eight steps long to begin with."

H2 "Choosing a Pattern"
P "There are eight banks of eight patterns. Click PATTERN, then a step button: that pattern of the bank plays, from its first step. One of the lights above the buttons shows which it is. For another bank, click (SHIFT), PATTERN and (SHIFT) again, and then a step button for the bank."
P "Pattern 1 has a bass line to begin with. The others have one note on every step."

H2 "Recording"
P "With (SHIFT) on, RUN / STOP turns recording on and off, and blinks while you are recording. Click (KB), and play:"
Bullet "While the sequencer is stopped, each key fills the next step."
Bullet "While it runs, a key goes into the step that plays."
P "SHIFT with RESET turns accents on for the notes you record from then on."

H2 "Swing"
P "The SWING knob makes every second step come later, by up to half a step. To the left, the other steps come later. Default 0, the middle."

# -- 7. Playing by Keyboard ------------------------------------------------------------
H1 "7. Playing by Keyboard"
Bullet "While the sequencer is stopped, you play the synth. The last key counts. This works in (KB). In (STEP) it works too, but if a step has been clicked, each key is also written into it."
Bullet "While it runs, in (KB), a key you hold moves the whole pattern, up to 2 octaves. Middle C (note 60) leaves it as it is. Let go, and it goes back."
P "Playing hard, above about 100 of 127, gives an accent. Otherwise, how hard you play makes no difference. The pitch wheel bends an octave each way."

# -- 8. Tempo --------------------------------------------------------------------------
H1 "8. Tempo"
Bullet "In a DAW: the steps keep time with the song, and are on the step that belongs to that place. STEPS / BEAT sets how many there are in a beat: 1, 2, 4 or 8. Default 4."
Bullet "With HOST SYNC off, or in the Standalone: TEMPO sets the speed. 40 to 750 beats a minute, with four steps to a beat. Default 120. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "If MIDI clock arrives, it follows that."
P "If you choose another pattern or click RESET while the song plays, it counts from there until the song starts again or jumps."
P "HOST SYNC is on to begin with. Click it to turn it off."
P "SMOOTH: rounds off the corners of the envelopes, so that notes do not click when they come close together. It is ON to begin with. OFF is a little sharper."

# -- 9. The Sockets --------------------------------------------------------------------
H1 "9. The Sockets"
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. An input takes up to four cables, added together, and an output can feed any number of inputs. MIDI IN is only for show."

H2 "Inputs"
$table5 = @(
    @("EXT AUDIO", "Sound from elsewhere, in place of the noise. Turn up MIX"),
    @("MIX CV", "Adds to MIX. 5 volts is all of it"),
    @("VCA CV", "Moves the volume, in place of the envelope. 8 volts is full"),
    @("VCF CUTOFF", "Opens the filter, 1 volt for an octave"),
    @("VCF RES", "Adds to RESONANCE"),
    @("VCO 1V/OCT", "The pitch, 1 volt for an octave, in place of the keys and the steps"),
    @("VCO LIN FM", "Shakes the oscillator, for bells and metal"),
    @("VCO MOD", "Takes the place of the envelope, where the first EG / LFO switch is at EG"),
    @("LFO RATE", "Makes the LFO faster. Each volt doubles it"),
    @("MIX 1, MIX 2, VC MIX CTRL", "See VC MIX"),
    @("MULT", "What goes in here comes out at MULT 1 and MULT 2"),
    @("GATE", "Plays a note for as long as the voltage lasts"),
    @("TEMPO", "At CV, each volt doubles the speed of TEMPO, when the steps do not follow the song. At Clock, each pulse is a step. The TEMPO JACK button chooses. Default CV"),
    @("RUN/STOP, RESET", "A gate does the same as the button"),
    @("HOLD", "Repeats the step while there is a voltage")
)
Table @("Socket", "What it does") $table5 @(100, 332)

H2 "Outputs"
$table6 = @(
    @("VCA", "The finished sound, before VOLUME"),
    @("VCF", "The sound after the filter"),
    @("NOISE, VCO SAW, VCO PULSE", "The sources by themselves"),
    @("LFO TRI, LFO SQ", "The LFO, both shapes"),
    @("EG", "The envelope, up to 8 volts"),
    @("KB", "The pitch of the note, 1 volt for an octave. Middle C is 0 volts"),
    @("GATE", "5 volts while a note lasts"),
    @("ASSIGN", "Whatever you choose with ASSIGN OUT")
)
Table @("Socket", "What it gives") $table6 @(100, 332)

H2 "VC MIX"
P "This is a small mixer for voltages, by itself. The VC MIX knob goes from MIX 1 on the left to MIX 2 on the right. The result comes out of the VC MIX socket. VC MIX CTRL adds to the knob. Without cables, MIX 1 is nothing and MIX 2 is 5 volts, so the knob gives a voltage you set by hand."

H2 "ASSIGN OUT"
P "Click the button until it shows what you want at the ASSIGN socket:"
Bullet "Accent: on for accented notes. This is the default."
Bullet "Clock, Clock / 2 and Clock / 4: a pulse for every step, every second and every fourth."
Bullet "Step Ramp: rises from the first step of the pattern to the last."
Bullet "Step Saw and Step Triangle: a rise, or a rise and fall, within each step."
Bullet "Step Random: a new random voltage for each step."
Bullet "Step 1 Trigger: a short pulse at the first step."
Bullet "MIDI Velocity, Pressure, Pitch Bend, and CC1, CC2, CC4 and CC7: what your keyboard sends."

# -- 10. MIDI --------------------------------------------------------------------------
H1 "10. MIDI"
P "It answers to notes on every MIDI channel, and to the pitch wheel and MIDI clock. The modulation wheel (CC1), pressure and the other controllers do something only through the ASSIGN socket."

# -- 11. Presets and Saving ------------------------------------------------------------
H1 "11. Presets and Saving"
P "Your DAW project saves everything: the knobs, switches and cables, and the 64 patterns. A preset holds the same things, so you can use them in another project."
P "A factory preset changes the sound and the cables, but your patterns stay. Init, or a preset you saved yourself, replaces the patterns too, so save your work first if you want to keep it. No preset starts or stops the sequencer."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting settings, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
$table7 = @(
    @("Octave Bounce Back", "A square LFO makes the pitch jump"),
    @("Noise Transient", "Short bursts of noise"),
    @("Metal Snare", "Noise shakes the oscillator"),
    @("Sequencer Bass", "A dark, round bass"),
    @("Resonant High Pass Filter", "A steady tone that the LFO sweeps. It never stops: turn VOLUME down"),
    @("8-Bit Percussion", "Blips from an old game"),
    @("'80s Toms", "Falling toms"),
    @("Short Brass", "A soft start, like a trumpet"),
    @("Filter Kick", "A kick from the filter")
)
Table @("Preset", "What it is") $table7 @(140, 292)

# -- 12. In Omega Rack -----------------------------------------------------------------
H1 "12. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With HOST SYNC on, the steps follow the rack's play button and tempo, in the Standalone too."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 13. Automation Reference ----------------------------------------------------------
H1 "13. Automation Reference"
P "Your DAW can automate every knob, switch and button. Most have the names on the panel. These are worth knowing:"
Bullet "Mix (VCO to Noise): the MIX knob. VC Mix is the other one."
Bullet "VCA Mode (EG or ON) and EG Sustain."
Bullet "Sync To Host, Host Steps Per Quarter, Tempo Jack Takes, Assign Output, Swing and Smooth Envelopes."
Bullet "Shift (hold) and Hold (hold): these stay on until you switch them off."
Bullet "Names with (press), such as Step 1 (press): one click each time you switch them on."
Bullet "The first cable of each input socket."
P "The notes in the patterns cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
