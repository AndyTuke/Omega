$ErrorActionPreference = "Stop"
# Builds "Omega TB-303 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/tb303/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).tb303.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.tb303 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Bass Line Synthesizer")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a bass line synthesizer from 1981 with a sequencer in it. It has one oscillator, one filter and very few knobs, and it became famous for the way those knobs work on one another while a pattern goes round."
P "Its sequencer is unusual too. You write the notes first and their timing afterwards, as two separate lists. It takes a few minutes to learn, and often gives you something you did not plan. This manual goes through it with an example."
P "Its sound is worked out from the original's circuit. The patterns and sounds it comes with are our own."

Pic "The front panel." "tb303.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has one stereo output. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A bass line plays, in time with your song. In the Standalone, click RUN / STOP instead."
Bullet "Turn CUT OFF FREQ, RESONANCE and ENV MOD slowly while it plays."
Bullet "Turn ACCENT up and listen to the notes that stand out."
Bullet "Click the white keys under PATTERN SELECTOR for other patterns. ACCENT and SLIDE, also marked A and B, choose the other eight."
Bullet "Try the presets: click the > arrow at the top of the window. They change the sound and choose a pattern, and never change what you have written."
Bullet "When you want to write a pattern, go to Writing a Pattern."

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "The strip at the top: the sockets and the WAVEFORM switch. On the original these are on the back edge of the case, so think of the strip as that edge, tipped up for you to reach."
Bullet "First row: six small knobs for the sound."
Bullet "Second row: TEMPO, the TRACK and PATT. GROUP selector, the MODE selector and VOLUME."
Bullet "Foot: a keyboard of thirteen keys, with the control keys on both sides of it. Most keys have several jobs, printed above and below them."
P "Anything on the panel that is not listed in this manual, such as the DC 9V socket, is only for show."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "Selectors: turn them, or click the word or number you want."
Bullet "Keys: click. You never have to hold two at once. Where the original asks for that, FUNCTION and PITCH MODE wait for your next click."
Bullet "The lights by the keys show where you are. NORMAL MODE is lit when you are not writing anything."

# -- 5. The Sound ----------------------------------------------------------------------
H1 "5. The Sound"

H2 "The Knobs"
P "Unless it says otherwise, a knob goes from 0 to 100%."
$table1 = @(
    @("WAVEFORM", "Saw is bright and full; square is hollow", "Saw"),
    @("TUNING", "Tunes it, up to 7 semitones down or up", "0"),
    @("CUT OFF FREQ", "How bright the sound is", "35%"),
    @("RESONANCE", "Makes the edge of the filter ring, for the squelch. It stops just short of whistling", "60%"),
    @("ENV MOD", "How far each note opens the filter", "50%"),
    @("DECAY", "How long the filter takes to close again, from 0.2 to 2.5 seconds", "40%"),
    @("ACCENT", "How much the accented notes stand out", "60%"),
    @("VOLUME", "How loud it is. High settings add a little distortion", "70%")
)
Table @("Control", "What it does", "Default") $table1 @(104, 268, 60)

H2 "How They Work Together"
P "No knob here is on its own. These are the ones worth knowing:"
Bullet "ENV MOD also lowers where the filter settles. Turn it up and each note opens wider, but it also closes further, so the sound gets darker between the peaks. Turn CUT OFF FREQ up a little to make up for it."
Bullet "An accent is more than a louder note. It also opens the filter further, and it closes it again as fast as it can."
Bullet "Accented notes ignore DECAY. They always use the shortest one. With a long DECAY, the plain notes ring and the accents snap."
Bullet "RESONANCE also shapes the accent. The higher it is, the more slowly the accent opens the filter, so it goes from a click to a round wow."
Bullet "Accents add up. Some of one is still left when the next arrives. Several close together climb, each brighter than the last."
Bullet "A long note dies away by itself. After three to four seconds nothing is left of it, however long you hold it. No knob changes that."
P "A good start for the famous sound: saw, CUT OFF FREQ at a third, RESONANCE high, ENV MOD in the middle, ACCENT high, and a pattern with a few accents and slides."

# -- 6. Choosing and Playing Patterns --------------------------------------------------
H1 "6. Choosing and Playing Patterns"
P "There are 64 patterns, in four groups of sixteen. A new one has sixteen steps, each a sixteenth note; you can make it shorter, or put it in triplets."
Bullet "Turn MODE to PATTERN PLAY."
Bullet "Choose the group, I to IV, with the TRACK and PATT. GROUP selector. Numbers 1 and 2 are group I, 3 and 4 group II, 5 and 6 group III, and 7 is group IV."
Bullet "Click A or B (the ACCENT and SLIDE keys) for the first or second half of the group."
Bullet "Click a white key, 1 to 8. If a pattern is playing, the new one starts when it comes to its end."
P "Group I is full of our patterns, and group II has four in triplets, in 1A to 4A. The rest are empty."

H2 "Several in a Row"
P "Click a white key, then right-click another. All the patterns from the lower number to the higher play one after another, round and round. They have to be in the same half, A or B. A plain click on a white key ends it."

H2 "In Another Key"
P "Click PITCH MODE, then a key of the keyboard. The pattern moves up to that key; the low C, or choosing another pattern, puts it back where it was written."

# -- 7. Writing a Pattern --------------------------------------------------------------
H1 "7. Writing a Pattern"
P "A pattern is two lists:"
Bullet "The notes, in order, each with its octave, accent and slide."
Bullet "The timing: for every step, whether a new note starts, the last one goes on, or there is silence."
P "The machine puts them together as it plays. The first step that says new note plays the first note of the list, the second such step plays the second note, and so on. So you can change the timing and keep the notes, or the other way round. Moving one rest gives the whole line another feel."
P "Whatever you write is kept at once; there is no need to save it. There is no undo, so copy a pattern before you change it a lot (see Copying, below)."

H2 "The Keys for Notes"
P "Turn MODE to PATTERN WRITE, choose a pattern, and click PITCH MODE."
$table2 = @(
    @("The keyboard", "Writes that note and goes to the next. While the pattern stands still, you hear it"),
    @("UP, DOWN", "Moves the note you have just written one octave up or down. Click again to put it back"),
    @("ACCENT", "Accents the note you have just written, or takes the accent off"),
    @("SLIDE", "Makes the note you have just written slide into the next, or not"),
    @("WRITE / NEXT", "Goes to the next note and leaves it as it is"),
    @("BACK", "Goes back one, to write that note again"),
    @("FUNCTION", "Finished: back to NORMAL MODE")
)
Table @("Key", "In PITCH MODE") $table2 @(122, 310)
P "The marks go on after the note, so the order is note, then accent, then slide."
P "UP and DOWN stay on for the notes after it, as their lights show. To come back to the middle, write the next note and click the same key again."
P "Writing a note again takes away its accent and slide."

H2 "The Keys for Timing"
P "Click TIME MODE. Now each click is one step."
$table3 = @(
    @("DOWN", "A new note starts"),
    @("UP", "The last note goes on"),
    @("ACCENT", "A rest"),
    @("WRITE / NEXT", "Leaves this step as it is and goes to the next"),
    @("BACK", "Goes back one step")
)
Table @("Key", "In TIME MODE") $table3 @(122, 310)
P "When you have done the last step, it goes back to NORMAL MODE by itself."

H2 "An Example"
P "This is a line of eight steps with four notes: C, D#, G and a high C. The D# is accented and lasts for two steps, and the G slides up into the high C."
Bullet "Stop the pattern: in the Standalone with RUN / STOP, or stop your DAW."
Bullet "Turn MODE to PATTERN WRITE and the selector to 3 (group II). Click A, then white key 5. This pattern is empty."
Bullet "Make it eight steps long: click FUNCTION, then DOWN (STEP) eight times."
Bullet "The notes: click PITCH MODE, then C, D#, ACCENT, G, SLIDE, and the C at the right end of the keyboard."
Bullet "The timing: click TIME MODE, then the eight keys in this table."
Bullet "Start it: RUN / STOP in the Standalone, or play in your DAW."
$table4 = @(
    @("1", "DOWN, a new note", "C"),
    @("2", "ACCENT, a rest", "Silence"),
    @("3", "DOWN, a new note", "D#, accented"),
    @("4", "UP, it goes on", "The same D#"),
    @("5", "DOWN, a new note", "G"),
    @("6", "DOWN, a new note", "High C, reached by a slide from the G"),
    @("7", "ACCENT, a rest", "Silence"),
    @("8", "ACCENT, a rest", "Silence")
)
Table @("Step", "Click", "You hear") $table4 @(60, 150, 222)
P "Now click TIME MODE and give the same four notes another timing, for example DOWN, DOWN, ACCENT, DOWN, UP, ACCENT, DOWN, ACCENT. The tune is the same, but the line is new."
P "A slide needs its next note on the very next step, or after steps where the note goes on. A rest in between breaks it."

H2 "Tapping the Timing"
P "You can play the timing instead of writing it. Write the notes first."
Bullet "With MODE at PATTERN WRITE and the pattern playing, click PATTERN CLEAR. This empties the timing, keeps the notes, and starts a metronome."
Bullet "Click WRITE / NEXT (TAP) in the rhythm you want. Each tap starts the next note of your list. Hold it down for a longer note."
Bullet "Click FUNCTION to end the metronome."

H2 "Length, Triplets and Emptying"
P "In PATTERN WRITE, click FUNCTION first; NORMAL MODE blinks. Click it again when you are done."
$table5 = @(
    @("DOWN (STEP)", "Sets the length: click it once for every step the pattern should have, 1 to 16"),
    @("UP (3)", "Triplets, on or off: three steps to a beat in place of four. Twelve steps make one bar"),
    @("C# (DEL)", "Empties the pattern, and makes it sixteen plain steps again"),
    @("G#", "Copies the pattern"),
    @("A#", "Pastes the copied pattern over this one")
)
Table @("After FUNCTION", "What it does") $table5 @(150, 282)
P "PATTERN CLEAR, while the pattern stands still, empties the notes and the timing too, but keeps the length. While it plays, it empties only the timing."

H2 "Copying"
P "Click FUNCTION, then G#. Click FUNCTION again, choose another pattern, click FUNCTION and then A#. These two are ours: the original has no way to copy, and nothing on the panel says that they are there. The status bar does."

# -- 8. Tracks -------------------------------------------------------------------------
H1 "8. Tracks"
P "A track is a list of patterns that play one after another, up to 255 of them, called bars. There are seven. A track can use only the patterns of its own group: tracks 1 and 2 those of group I, 3 and 4 group II, 5 and 6 group III, and 7 group IV. Tracks 1 and 2 come with eight bars each."
P "To play one, turn MODE to TRACK PLAY and the selector to its number. It goes round and round."

H2 "Writing a Track"
Bullet "Turn MODE to TRACK WRITE and the selector to the track."
Bullet "With the machine stopped, click PATTERN CLEAR (BAR RESET), to begin at the first bar."
Bullet "Choose a pattern, and click WRITE / NEXT. It is now the first bar."
Bullet "Do the same for every bar. You can start the machine and hear each pattern as you choose it."
Bullet "If the track was longer before, mark its end: with the machine playing, click PATTERN CLEAR, then choose the last pattern and click WRITE / NEXT."
P "To put a pattern in another key, click PITCH MODE and a key before you click WRITE / NEXT. It holds for that bar only."

H2 "Changing a Track"
P "In TRACK WRITE, click FUNCTION, then the number of the bar: 1 to 8 on the white keys, DOWN for 9 and UP for 0. For higher numbers click ACCENT for 100 or SLIDE for 200, and then the rest. Bar 12 is 1, 2."
Bullet "To replace it: click FUNCTION again, choose a pattern and click WRITE / NEXT."
Bullet "C# (DEL) takes the bar out."
Bullet "D# (INS) puts the chosen pattern in before it. Choose the pattern before you click FUNCTION."
P "While FUNCTION is on, the lamps show the number of the bar: hundreds and tens stay lit, and the last digit flashes. PATTERN CLEAR then shows the number of the last bar, and BACK the bar with the sign."

H2 "Checking a Track"
Bullet "Turn MODE to TRACK WRITE and click RUN / STOP. The first bar plays, over and over."
Bullet "Click WRITE / NEXT to go on to the next bar. This changes nothing, and after the last bar you are at the first again."
Bullet "To change the bar you hear, choose another pattern, or another key with PITCH MODE, and click WRITE / NEXT. To use the pattern that is already chosen, click its key again."

H2 "Starting from a Bar, and the Sign"
Bullet "To start somewhere else, stop, turn MODE to TRACK PLAY, click FUNCTION and the number of the bar. Click FUNCTION again and then RUN / STOP. PATTERN CLEAR goes back to the first bar. If the machine follows your DAW, the place in the song decides instead."
Bullet "To repeat a part, go to its first bar in TRACK WRITE and click BACK. That puts the sign on it; a track has one, and BACK on the same bar takes it off."
Bullet "While the track plays, click WRITE / NEXT (D.S.). When the bar ends, the track goes back to the sign and on from there."

# -- 9. Playing and Tempo --------------------------------------------------------------
H1 "9. Playing and Tempo"
P "What sets the time depends on the words SYNC IN in the strip at the top. Click them to change between two settings. The status bar says which one you have."
Bullet "The song, the default: it plays with your DAW, at its tempo and its place in the song."
Bullet "The TEMPO knob: it plays at its own tempo, 40 to 300 BPM, default 125. It still starts and stops with the DAW, but from the first step. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
P "RUN / STOP rests the pattern while the song goes on, and brings it back in time."
P "In the Standalone there is no song, so it uses TEMPO, and RUN / STOP starts and stops it. It always opens stopped."
P "If MIDI clock arrives while it is set to the song, it follows that instead."

# -- 10. The Sockets -------------------------------------------------------------------
H1 "10. The Sockets"
P "They are in the strip at the top."
Bullet "MIX IN: sound from another instrument, added after VOLUME. It does not go through the filter."
Bullet "SYNC IN: the clock, 24 pulses to a beat, as on the original. While a cable is in it, nothing else sets the time. The machine still has to be running."
Bullet "CV: the pitch, 1 volt for an octave."
Bullet "GATE: 5 volts while a note lasts."
Bullet "HEADPHONE and OUTPUT: the whole sound, in mono. Both are the same."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it. The sockets are most useful in Omega Rack, where cables can go to other instruments: with CV and GATE, a pattern can play another synth."

# -- 11. Playing It from a Keyboard ----------------------------------------------------
H1 "11. Playing It from a Keyboard"
P "Notes on any MIDI channel work. Middle C is C4, note 60. What they do depends on whether a pattern is playing."
Bullet "While it stands still, you play the sound yourself, one note at a time. Play hard, with a velocity of 100 or more, for an accent. Hold one key while you press the next for a slide."
Bullet "While a pattern plays, a key moves the pattern to another key. The C below middle C (C3, note 48) puts it back where it was written. Some DAWs call that note C2, so go by the number."
Bullet "The pitch wheel bends by up to 2 semitones."
P "To play it from your DAW's notes only, click RUN / STOP so that its light is out."

# -- 12. Presets and Saving ------------------------------------------------------------
H1 "12. Presets and Saving"
P "Your DAW project saves everything: the 64 patterns, the seven tracks, the knobs and the cables. A preset holds the same things, so you can use them in another project."
P "A factory preset changes only the sound and which pattern plays: your patterns and tracks stay. Init, or a preset you saved yourself, replaces everything, so save your work first if you want to keep it."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sound and sequence, Save as new, Delete, and Show preset folder."
Bullet "SAVE at the top: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "Each is a setting of the knobs, with one of our patterns to hear it by. The tempo is used only when it is not following your DAW."
$table6 = @(
    @("Out of the Box", "125 BPM", "Everything in the middle. A place to start"),
    @("Warehouse", "126 BPM", "High RESONANCE and strong accents"),
    @("Hollow Square", "125 BPM", "The square wave, half open"),
    @("Bass Player Wanted", "112 BPM", "Hardly any RESONANCE: a plain bass"),
    @("Climbing Accents", "130 BPM", "Short notes, with accents that build up"),
    @("Square Bubbles", "124 BPM", "The square wave with RESONANCE almost full"),
    @("Long Goodbye", "118 BPM", "The longest DECAY, with ENV MOD almost full"),
    @("Flat Battery", "125 BPM", "Dark, dull and five semitones down"),
    @("Three in the Morning", "136 BPM", "A pattern in triplets"),
    @("Wide Open", "128 BPM", "CUT OFF FREQ all the way up")
)
Table @("Preset", "Tempo", "What it is") $table6 @(110, 62, 260)

# -- 13. In Omega Rack -----------------------------------------------------------------
H1 "13. In Omega Rack"
P "It is in the Synths group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "The song means the rack's tempo, in the Standalone too. Set to its own TEMPO, it still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "See the Omega Rack manual for everything else."

# -- 14. If You Know the Original ------------------------------------------------------
H1 "14. If You Know the Original"
Bullet "Added: COPY and PASTE (FUNCTION, then G# or A#), presets, and playing it from a MIDI keyboard."
Bullet "Each track holds 255 bars. The original's hold 64, and a longer song runs on into the next track."
Bullet "You can turn the group selector while it plays, and the other group comes in when the pattern ends. The original takes no notice until it is stopped."
Bullet "Stopping goes back to the start of the track. The original stays at the bar it was in."
Bullet "Moved: the sockets and the WAVEFORM switch, from the back edge to the strip at the top."
Bullet "Changed: you never hold two keys. FUNCTION and PITCH MODE wait for the next click, and accents and slides go on after the note."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "These can be automated from your DAW:"
Bullet "The sound: Tune, Cutoff, Resonance, Envelope, Decay, Accent, Volume and Waveform."
Bullet "The sequencer: Tempo, Track / Pattern Group, Mode, Pattern, Pattern Chain End, Clock Source and Start/Stop."
Bullet "The first cable of MIX IN and SYNC IN."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
