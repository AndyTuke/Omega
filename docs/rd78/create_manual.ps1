$ErrorActionPreference = "Stop"
# Builds "Omega RD-78 User Manual.docx" next to this script through Word automation.
# This script is the source of truth; the .docx is its output. Run: pwsh docs/rd78/create_manual.ps1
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
$name = (Get-Content (Join-Path $root "product-names.json") -Raw | ConvertFrom-Json).rd78.name
$versions = Get-Content (Join-Path $root "versions.json") -Raw | ConvertFrom-Json
$version = ($versions.rd78 -split "\.")[0..1] -join "."

# -- Title page ------------------------------------------------------------------
$sel.Style = $doc.Styles("Title")
$sel.TypeText($name)
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Subtitle")
$sel.TypeText("Rhythm Box with Old Rhythms")
$sel.TypeParagraph()
$sel.Style = $doc.Styles("Normal")
$sel.TypeText("User Manual, version $version")
$sel.TypeParagraph()
$sel.TypeText("Omega is an unofficial fan project. It is not made, endorsed or supported by any instrument maker.")
$sel.TypeParagraph()
Br

# -- 1. Introduction -------------------------------------------------------------------
H1 "1. Introduction"
P "$name is a rhythm box in a late seventies style: soft, small drums, a ticking hi-hat, bongos, and a metallic beat that shimmers over the top. No recordings are used. Every sound is worked out as the circuits of the original would make it, except the clap, which was made by ear."
P "It has 34 rhythms of its own, from Waltz to Disco. You can vary them with breaks, fills and rolls, and fade them in and out. There are also 32 patterns for beats of your own, and tracks, which are whole songs made of your patterns."
P "The patterns and the presets are our own."

Pic "The front panel." "rd78.jpg"

# -- 2. Installation -------------------------------------------------------------------
H1 "2. Installation"
P "$name runs on Windows (64-bit). It comes as a VST3 plugin, a CLAP plugin and a Standalone app."
Bullet "VST3: copy $name.vst3 to your VST3 folder, usually C:\Program Files\Common Files\VST3."
Bullet "CLAP: copy $name.clap to your CLAP folder, usually C:\Program Files\Common Files\CLAP."
Bullet "Standalone: copy $name.exe anywhere and run it. The first time, open Options, then Audio/MIDI Settings, to choose your sound card and tick your MIDI keyboard."
P "It has a main stereo output. In a DAW, its sounds can also have outputs of their own; see Separate Outputs. You can also load it into a slot of Omega Rack; see In Omega Rack."

# -- 3. Quick Start --------------------------------------------------------------------
H1 "3. Quick Start"
Bullet "Load the plugin on an instrument track and press play in your DAW. A rock rhythm plays, in time with your song. In the Standalone, click START / STOP on the panel instead."
Bullet "Click the sixteen coloured keys along the bottom, and the grey WALTZ key, to hear the rhythms. Each one starts when the last comes to its end. The grey PATTERN key at the right changes from the A rhythm to the B rhythm."
Bullet "Right-click a key to mute the sound printed in red under it. Right-click again to bring it back."
Bullet "Turn up TAMBOURINE and GUIRO. They play along with every rhythm."
Bullet "Turn the VARIATION knob to one of the fills. It now plays in every fourth bar."
Bullet "Click the > arrow at the top of the window to hear the presets."

H2 "Your First Beat"
Bullet "Click the word WRITE at the bottom of the TRACK / PATTERN knob. The coloured keys are now steps."
Bullet "Click the PATTERN key, so that light II comes on. The patterns there are empty."
Bullet "Click BD beside the INSTRUMENT knob, then some keys, to put the bass drum on those steps. Then click SD, HH and the others, and do the same."

H2 "One Mouse Instead of Two Hands"
P "You never need to hold one key and press another. Click the two in turn. The first key stays lit until you have clicked the second."
$table1 = @(
    @("Hold FUNCTION and press a step key, for the last step", "In PATTERN WRITE, click FUNCTION, then the step key"),
    @("Hold CANCEL and press a key, to mute a sound", "Right-click the key"),
    @("Hold CLEAR and press START / STOP, for a random pattern", "In PATTERN WRITE, click the word RAND. Or click CLEAR, then START / STOP"),
    @("Hold PATTERN and press TAP, for the sync settings", "Click the word SYNC, then a key")
)
Table @("With two hands", "With one mouse") $table1 @(162, 270)

# -- 4. The Window ---------------------------------------------------------------------
H1 "4. The Window"
P "At the top is the preset bar, with the version and build at its right end. At the foot is the status bar. Point at any control and the status bar says what it is, its value and what a click does. Between them is the front panel."
P "Drag the edge or corner of the window to resize it, from half size up to double."

H2 "The Panel at a Glance"
Bullet "Top row: the levels, ACCENT, BALANCE and the three sockets."
Bullet "Middle row: TEMPO, VARIATION MEASURE, INSTRUMENT with its four switches, the TRACK / PATTERN knob, VARIATION, the two FADE switches and VOLUME. This manual calls the TRACK / PATTERN knob the mode knob."
Bullet "Lower left: the red key, which is CLEAR or MANUAL, the MAN / AUTO switch and START / STOP. Lower right: PATTERN and TAP."
Bullet "Lower middle: SCALE, the grey WALTZ key, which is also FUNCTION, and the sixteen step keys with a light over each. The bars above show where the beats fall for each place of SCALE."

H2 "Using the Controls"
Bullet "Knobs: drag up or down, or use the mouse wheel. Double-click to go back to the default."
Bullet "INSTRUMENT and the mode knob: you can also click the names round them."
Bullet "Some of the printed words are buttons too: RAND, SYNC, LAST STEP, and the BAR row at the foot."

H2 "Lettering That Does Nothing Here"
P "STEP RESET is only for show."

H2 "Separate Outputs"
P "In a DAW, each sound can have a stereo output of its own, so that you can mix it and give it effects by itself. The OUTPUTS button is in the bar above the panel, left of the preset name. Click it to change between two settings:"
Bullet "OUTPUTS: MIX: everything plays in the main stereo output. This is the default."
Bullet "OUTPUTS: SEPARATE: every sound whose own output is switched on in the DAW leaves the mix and plays there instead, as loud as it was in the mix and with the same pan."
P "Switch on or add the plugin's extra outputs in the way your DAW does it. With the VST3, a sound whose output is off in the DAW stays in the mix. With the CLAP, all the outputs are always on, so at SEPARATE every sound leaves the mix."
P "Any effect on the whole mix, such as a distortion or a filter, is not heard in the separate outputs. Any reverb or send effect stays in the main output."
P "Your project remembers the setting, and presets do not change it. Projects made before this button was there open at MIX."
P "The button is not in the Standalone or in Omega Rack. The rack has OWN OUT for each of its channels instead."

# -- 5. The Sounds ---------------------------------------------------------------------
H1 "5. The Sounds"
$table2 = @(
    @("1, BD", "Bass drum", "Bass Drum", "Soft and round"),
    @("2, SD", "Snare", "Snare Drum", "A short drum with a puff of noise"),
    @("3, RS", "Rim shot", "Clap / Rim Shot", "A short, dry knock"),
    @("4, CP", "Clap", "Clap / Rim Shot", "A clap of hands"),
    @("5, HH", "Hi-hat", "Cymbal / Hi Hat", "A thin tick"),
    @("6, CY", "Cymbal", "Cymbal / Hi Hat", "A longer hiss"),
    @("7, M", "Maracas", "Maracas", "A very short shake"),
    @("8", "Claves (C) or tambourine (TB)", "Clave / Cow Bell, or Tambourine", "A high wooden click, or a jingle"),
    @("9", "High bongo (HB) or guiro (G)", "L. Conga / L.H. Bongo, or Guiro", "A high skin drum, or a scrape"),
    @("10", "Low bongo (LB) or metallic beat (MB)", "L. Conga / L.H. Bongo, or Metallic Beat", "A lower skin drum, or a bright metal shimmer"),
    @("11", "Low conga (LC) or cowbell (CB)", "L. Conga / L.H. Bongo, or Clave / Cow Bell", "A long low skin drum, or two metal notes"),
    @("12, AC", "Accent", "Accent", "No sound of its own. The steps it is on are louder")
)
Table @("Place on INSTRUMENT", "Sound", "Level knob", "What it is like") $table2 @(62, 120, 100, 150)
P "Places 8 to 11 have a small switch each, which chooses between two sounds. The first is on the left, and is where the switches start. They matter only for writing and for TAP: a pattern can have both sounds, and plays both."

H2 "The Knobs"
P "All these go from 0 to 100%."
Bullet "The levels: default 70% each, but METALLIC BEAT is at 40%, and TAMBOURINE and GUIRO at 0%, which is silent."
Bullet "ACCENT: how much louder the accented steps are. Default 50%."
Bullet "BALANCE: to the left, the hi-hat, cymbal and maracas get quieter; to the right, the bass drum does. In the middle all of them are at full level. The other sounds stay as they are. Default 50%."
Bullet "VOLUME: the volume of everything. Default 70%."

H2 "Muting a Sound"
P "Right-click a step key to mute the sound printed in red under it, and again to bring it back. While it is muted, the light over the key blinks. This works in every mode except PATTERN WRITE."
P "A muted sound is silent in the rhythm or pattern, but you can still play it with TAP or by MIDI."

# -- 6. The Old Rhythms ----------------------------------------------------------------
H1 "6. The Old Rhythms"
P "Turn the mode knob to RHYTHM, its first place and the default. The keys now choose rhythms. Each key has an A and a B, and the PATTERN key goes from one to the other: light A is red and light B is green."
$table3 = @(
    @("WALTZ", "Waltz", "9", "A Mambo, B Cha Cha"),
    @("1", "Shuffle", "10", "A Beguine, B Rhumba"),
    @("2", "Slow Rock", "11", "Rock 1"),
    @("3", "Swing", "12", "Rock 2"),
    @("4", "A Foxtrot, B Tango", "13", "Rock 3"),
    @("5", "Boogie", "14", "Rock 4"),
    @("6", "Enka", "15", "Disco 1"),
    @("7", "Bossa Nova", "16", "Disco 2"),
    @("8", "Samba", "-", "-")
)
Table @("Key", "A and B", "Key", "A and B") $table3 @(40, 176, 40, 176)
P "Each is one bar long. You cannot change them; to write your own, see Your Own Patterns. While a rhythm plays, a new one starts when it comes to its end."
P "Three sounds are added to every rhythm. Their knobs set how much you hear:"
Bullet "METALLIC BEAT plays along with the hi-hat and cymbal. If you mute both of those, it keeps going by itself, twice a beat."
Bullet "TAMBOURINE plays on the second and fourth beats, with a small extra at the end of the bar. Turn it up to hear it."
Bullet "GUIRO scrapes long on the first and third beats and short on the others. Turn it up to hear it."

# -- 7. Variations and Fades -----------------------------------------------------------
H1 "7. Variations and Fades"

H2 "Variations"
P "A variation is one bar that plays something else. VARIATION chooses what:"
$table4 = @(
    @("OFF", "No variation. This is the default"),
    @("RHYTHM", "The B rhythm if you are on A, or the A if you are on B. In your own patterns, the pattern on the same key of the other group"),
    @("BREAK", "Silence. The tambourine and guiro stop too"),
    @("FILL IN 1 to 7", "One of seven fills"),
    @("ROLLING HB", "A roll on the high bongo"),
    @("ROLLING SD", "A roll on the snare")
)
Table @("Place", "What plays in that bar") $table4 @(110, 322)
P "The MAN / AUTO switch at the lower left decides when:"
Bullet "AUTO, the default: the last bar of every 2, 4, 8, 12 or 16. VARIATION MEASURE sets how many. Default 4."
Bullet "MAN: only when you ask. Click the red MANUAL key, and the next bar is the variation. The key does this in AUTO too, as an extra one. In PATTERN WRITE the same key is CLEAR, and in the two TRACK modes it is D.C. / BAR RESET."
P "Variations work in RHYTHM, in your own patterns and in tracks."

H2 "Fades"
P "Both start at OFF. They belong to START / STOP on the panel. The play and stop of your DAW do not set them off."
Bullet "FADE IN: when you start, the sound comes up from silence. SHORT takes half a bar, LONG three bars."
Bullet "FADE OUT: when you stop, the rhythm plays on and dies away. SHORT takes half a bar, LONG two bars."
P "Click START / STOP again during a fade out and the sound comes back up from where it was."

# -- 8. Your Own Patterns --------------------------------------------------------------
H1 "8. Your Own Patterns"
P "There are 32 patterns, in two groups of sixteen: I-1 to I-16 and II-1 to II-16. The PATTERN key goes from one group to the other. The first four have beats in them and the rest are empty. You can change any of them, and whatever you change is kept at once."

H2 "The Mode Knob: Play or Write"
Bullet "PATTERN PLAY: the step keys choose a pattern. While one plays, the new one starts when it comes to its end."
Bullet "PATTERN WRITE: the step keys are the steps of the chosen instrument."

H2 "Writing Steps"
Bullet "Choose an instrument with the INSTRUMENT knob, or click its name. For places 8 to 11, set the small switch too."
Bullet "Click a step key to put it on that step, and again to take it off. The lights show its steps, and the step playing now shows against them."
Bullet "TAP plays the chosen instrument. In PATTERN WRITE, while the pattern plays, it also puts it on the nearest step."

H2 "Length"
P "In PATTERN WRITE, click FUNCTION, or the words LAST STEP, then the step key the pattern should end on. 1 to 64 steps; an empty pattern has 16. For more than 16, click 2, 3 or 4 in the BAR row between the two."
P "The keys show sixteen steps at a time. In a longer pattern, click 1 to 4 in the BAR row for the others, or turn the mouse wheel over the step keys. The number in view has its own colour."

H2 "SCALE: How Long a Step Is"
P "Each pattern has its own. The numbers go from the bottom of the switch to the top. An empty pattern is on 1."
$table5 = @(
    @("1", "Sixteenth notes", "4"),
    @("2", "Thirty-second notes", "8"),
    @("3", "Eighth note triplets", "3"),
    @("4", "Sixteenth note triplets", "6")
)
Table @("Place", "Each step is", "Steps to a beat") $table5 @(60, 212, 160)

H2 "Copying, Clearing and Random"
Bullet "CPY remembers this pattern. Go to another one and click PST to put it there."
Bullet "CLEAR twice, in PATTERN WRITE, empties this pattern and keeps its length. DEL empties it and goes back to 16 steps."
Bullet "RAND makes up a new rhythm in this pattern, at its present length. In PATTERN WRITE, CLEAR and then START / STOP does the same."
P "SCALE, RAND, CPY, PST and DEL work only on patterns of your own, so in RHYTHM they do nothing."
P "There is no undo. Copy a pattern to an empty place first if you want to keep it."

# -- 9. Tracks: Patterns in a Row ------------------------------------------------------
H1 "9. Tracks: Patterns in a Row"
P "A track is a whole song: a list of up to 250 bars, each playing one pattern of your own. There are 12, and the INSTRUMENT knob chooses between them."

H2 "Writing a Track"
Bullet "Turn the mode knob to TRACK WRITE, and INSTRUMENT to the track you want."
Bullet "Choose the first pattern with the PATTERN key and a step key, then click TAP, which is WRITE / NEXT here. The pattern goes into bar 1 and you move on to bar 2. Carry on to the end of the song."
Bullet "To check it, click the red key, which is D.C. / BAR RESET here, to go back to bar 1. Then keep clicking WRITE / NEXT to step through. Nothing changes unless you choose another pattern."
Bullet "To go to a bar, click FUNCTION and type its number on the keys, such as 1, 2 for bar 12 or 100, 3 for bar 103. The lights show the number."
Bullet "In the BAR row, CPY remembers this bar's pattern and PST puts it in another bar. DEL takes the bar out, and INS puts one in before it."
P "The status bar always says which bar you are on and how long the track is."

H2 "Playing a Track"
P "Turn the mode knob to TRACK PLAY. The track goes round and round. In a DAW it follows the place in your project. In the Standalone it starts from bar 1, or from the bar you typed after FUNCTION while it was stopped."
P "To repeat a part as you play, mark where it begins: in TRACK WRITE, go to that bar, click FUNCTION and then the PATTERN key. In TRACK PLAY, D.S. (the TAP key) then goes back to that bar as soon as the bar playing ends."

# -- 10. Tempo and Sync ----------------------------------------------------------------
H1 "10. Tempo and Sync"
Bullet "TEMPO: 40 to 300 BPM, default 120. It is used only when there is nothing else to follow. While it follows your DAW, TEMPO shows the DAW's tempo, and turning it does nothing until it goes by its own tempo again."
Bullet "START / STOP: the light beside TEMPO blinks on the beat while the pattern plays."

H2 "In a DAW"
P "The rhythm plays when the DAW plays, at its tempo and its place in the song. START / STOP rests it while the song goes on, and brings it back in time."

H2 "In the Standalone"
P "START / STOP starts the rhythm from its first step, at its own TEMPO, and stops it. It always opens stopped."

H2 "The SYNC Settings"
P "Click the word SYNC, and the words over the first eight step keys come into use. Click a key to choose, and click SYNC again when you are done."
$table6 = @(
    @("1", "INT", "Its own TEMPO. In a DAW it still starts and stops with the song, but always from the first step"),
    @("2", "MIDI", "Follows the DAW. This is the default"),
    @("3", "USB", "The same as MIDI here"),
    @("4", "TRIG", "Steps only when pulses come in at SYNC IN"),
    @("5", "1PPS", "SYNC IN takes one pulse for each step. This is the default"),
    @("6 to 8", "2PPQ, 24PPQ, 48PPQ", "SYNC IN takes 2, 24 or 48 pulses for each beat")
)
Table @("Key", "Word", "What it does") $table6 @(48, 120, 264)
P "If MIDI clock arrives, the pattern follows it instead of the DAW or TEMPO."

# -- 11. The Sockets -------------------------------------------------------------------
H1 "11. The Sockets"
P "The cables are for Omega Rack, where they lead to the other instruments. In the plugin on its own there is nothing useful to patch to."
Bullet "SYNC IN: pulses here move the pattern on. While a cable is in it, it is used in place of any other clock, whatever SYNC says. The pattern still has to be playing."
Bullet "SYNC OUT: a pulse for every step, to keep another instrument in step."
Bullet "PHONES: the whole sound."
P "Drag from one socket to another to patch a cable, and drag a plug away to unplug it. Right-click a socket to change a cable's colour or unplug it."

# -- 12. MIDI --------------------------------------------------------------------------
H1 "12. MIDI"
P "The sounds answer to these notes, on any MIDI channel. Harder notes are louder."
$table7 = @(
    @("Bass drum", "36, 35", "Low bongo", "61"),
    @("Snare", "38, 40", "Low conga", "64, 62, 63"),
    @("Rim shot", "37", "Claves", "75"),
    @("Clap", "39", "Cowbell", "56"),
    @("Hi-hat", "42, 44, 46", "Tambourine", "54"),
    @("Cymbal", "49, 51, 57", "Guiro, short", "73"),
    @("Maracas", "70", "Guiro, long", "74"),
    @("High bongo", "60", "Metallic beat", "80, 81")
)
Table @("Sound", "Notes", "Sound", "Notes") $table7 @(108, 108, 108, 108)
Bullet "The tambourine and the guiro are silent until you turn up their knobs."
Bullet "The sounds play to their end, however short the note."
Bullet "Notes are not written into the pattern. To record by hand, use TAP."

# -- 13. Presets and Saving ------------------------------------------------------------
H1 "13. Presets and Saving"
P "Your DAW project saves everything: the sounds, the cables, all 32 patterns and the 12 tracks. A preset holds the same things, so you can use them in another project."
P "The factory presets are different. They set the knobs and switches, and choose a rhythm or a pattern. Your patterns and tracks stay as they are. If the mode knob was on one of the TRACK places, it goes back to RHYTHM or PATTERN PLAY. The last four presets play patterns I-1 to I-4, so if you have changed one of those, you hear yours."
P "Loading a preset of your own, or Init, replaces everything, your patterns and tracks too. Save your work as a preset first if you want to keep it. Loading does not start or stop the rhythm."
Bullet "The < and > arrows at the top step to the previous or next preset."
Bullet "The preset's name: click it for the list. The list also has Init, which goes back to the starting sounds and patterns, Save as new, Delete, and Show preset folder. Delete removes one of your own presets. What you hear now stays as it is."
Bullet "SAVE: saves the present settings as a preset, and asks for a name."
P "Your presets are kept in Documents\Omega\Presets\$name."

H2 "The Factory Presets"
P "The tempo is used only when the rhythm is not following your DAW."
$table8 = @(
    @("Slow Heart", "95", "Disco 2 A, slow and soft, with strong accents"),
    @("Glass Disco", "116", "Disco 1 A with metallic beat and tambourine, and a fill every 8 bars"),
    @("Hotel Bossa", "126", "Bossa Nova A, with the B every fourth bar"),
    @("Everybody Rhumba", "112", "Rhumba with guiro, and a bongo roll every 8 bars"),
    @("Waltz For Coats", "92", "Waltz A, which fades in and out"),
    @("Machine Pop", "108", "Pattern I-1 with metallic beat and fills"),
    @("Clap Track", "122", "Pattern I-2, with a break every 12 bars"),
    @("Half Asleep", "82", "Pattern I-3, with a heavy bass drum"),
    @("Island Clock", "104", "Pattern I-4, bongos and claves")
)
Table @("Preset", "Tempo", "What it is") $table8 @(110, 62, 260)

# -- 14. In Omega Rack -----------------------------------------------------------------
H1 "14. In Omega Rack"
P "It is in the Drum machines group of the rack's list. In a slot the panel works as it does here, and uses the same presets. These points are different:"
Bullet "With SYNC on MIDI or USB it follows the rack's tempo, in the Standalone too. With INT it keeps its own TEMPO, but still starts and stops with the rack."
Bullet "It answers to the MIDI channel set on its slot."
Bullet "You can patch cables between its sockets and those of the other instruments."
P "For example, patch SYNC OUT on the SQ-1 to SYNC IN, and the rhythm takes a step each time the SQ-1 does."
P "See the Omega Rack manual for everything else."

# -- 15. Automation Reference ----------------------------------------------------------
H1 "15. Automation Reference"
P "Your DAW can automate these. The ranges and defaults are in the chapters above."
Bullet "The levels, by their names on the panel; Accent, Balance and Volume."
Bullet "Tempo, Sync, Sync In Rate and Start / Stop."
Bullet "Rhythm and Pattern: a change waits for the end of the one now playing."
Bullet "Variation, Variation Switch, Variation Measure and Manual Variation (press)."
Bullet "Fade In and Fade Out."
Bullet "Instrument, Instrument 8 to Instrument 11 (the small switches), Mode and Tap (press)."
Bullet "A mute for each sound, for example Mute Snare Drum."
P "The steps and the bars of the tracks cannot be automated."

# -- Save --------------------------------------------------------------------------------
$out = [string](Join-Path $PSScriptRoot "$name User Manual.docx")
$doc.SaveAs([ref]$out, [ref]16)   # wdFormatDocumentDefault
$doc.Close()
$word.Quit()
[System.Runtime.InteropServices.Marshal]::ReleaseComObject($word) | Out-Null
Write-Host "Saved $out"
