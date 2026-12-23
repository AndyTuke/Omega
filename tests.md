# Tests

The test catalogue and pass/fail status. Owner: the `test-steward` (Fred). Status lives here, not in the backlog. A result counts only if it was actually run; each records the build it applies to.

| Layer | Mechanism | Run via |
|---|---|---|
| Static checks | PowerShell checkers in `tests/scripts/` | `pwsh tests/scripts/check-*.ps1` (also run by the pre-commit hook) |
| Unit tests | Plain C++ executables with a small `CHECK` macro, registered with CTest: omega-core's in `omega-core/Tests/`, each product's in `<product>/Source/Tests/`, cross-product ones in `tests/` | `cmake --build build --config Debug --target <test> -- /m /v:minimal`, then `ctest -C Debug --output-on-failure` in `build/` |
| Audio behaviour | Render-based checks against the reference behaviour | to be designed; null tests recorded by hand below |
| Manual smoke | Load each plugin in a host, play, save and reload | per product, once it exists |

## Static checks

| Check | What it guards | Last run |
|---|---|---|
| check-backlog.ps1 | backlog structure, order, statuses, tally | Pass, 2026-12-23, build 2 |
| check-comment-refs.ps1 | no backlog numbers in source comments | Pass, 2026-12-23, build 2 |
| check-core-boundary.ps1 | omega-core never depends on a plugin | Pass, 2026-12-23, build 2 |
| check-instrument-boundary.ps1 | every instrument can sit in Omega Rack: an instrument includes only itself and omega-core (not another product, not omega-rack, no path that resolves only in another product's Source/); `JucePlugin_*` only in `*/Source/Plugin/PluginEntry.cpp` and omega-rack (comments ignored); no header path repeated across omega-core and the products' Source/ roots (case-insensitive). An instrument is a folder whose `omega_add_plugin(...)` arguments hold the bare, upper-case keyword `INSTRUMENT` (case-sensitive, quoted strings and `#` comments ignored), so omega-rack's `CLAP_FEATURES instrument` does not make it one and the rack may include products. Also checked against a seeded scratch tree (`-Root`, rebuilt 2026-12-23): all seven planted violations reported; not flagged: own-Source `../` includes, comments, the rack including product headers and using `JucePlugin_*`, and a non-instrument whose CMake call has `"INSTRUMENT"` in a string, `# INSTRUMENT` in a comment and lower-case `instrument` | Pass, 2026-12-23, build 2 (working tree after 42b4029) |
| check-juce-version.ps1 | JUCE pin is current | Current (9.0.7), 2026-12-23 |

## Unit tests

All results below: focused Debug build (build 2, not bumped), run 2026-12-23 by Fred. omega-rack-tests and the full `ctest` run (10 of 10 passed): working tree after commit 42b4029, including the rack fixes (contents lock, oversized blocks played in pieces, SysEx skipped, out-of-order MIDI clamped). Earlier rows' sources are unchanged since commit 01a5495.

| CTest name | Source | What it covers | Last run |
|---|---|---|---|
| omega-core-tests | omega-core/Tests/PatchBayTests.cpp | patch bay: normals, cables, rails, mults, input-to-input normals and loops, feedback, out-of-range choices, hidden sources, clear; edge detector hysteresis. External sources (Omega Rack's cables in): an external source wins over the cable and the normal and hands back to each when pulled; it counts as cabled, on its own input only, and is a flag not a count; each input reads its own slot; externals, outputs and rails never overwrite each other; an input normalled from another input follows that input's external source, and its own external wins over the chain; clear() zeroes externals without pulling them; no cable choice past the last output (nor a negative one) reaches an external slot, and the last output is still reachable. Mutation-checked: an off-by-one range check, externals ignored in resolve, and clear() skipping externals each make it fail | Pass, build 2 |
| omega-sequencer-tests | omega-core/Tests/SequencerCoreTests.cpp | quantiser and clocks | Pass, build 2 |
| omega-audio-tests | omega-core/Tests/AudioBlocksTests.cpp | shared audio building blocks (oscillator, noise, envelope, filter, folder, ...) | Pass, build 2 |
| omega-dfam-tests | omega-dfam/Source/Tests/EngineTests.cpp | DFAM engine | Pass, build 2 |
| omega-mother32-tests | omega-mother32/Source/Tests/EngineTests.cpp | Mother-32 engine and sequencer panel logic | Pass, build 2 |
| omega-subharmonicon-tests | omega-subharmonicon/Source/Tests/EngineTests.cpp | Subharmonicon engine | Pass, build 2 |
| omega-labyrinth-tests | omega-labyrinth/Source/Tests/EngineTests.cpp | Labyrinth engine | Pass, build 2 |
| omega-labyrinth-sequencer-tests | omega-labyrinth/Source/Tests/SequencerModelTests.cpp | generative sequencer model | Pass, build 2 |
| omega-rack-tests | omega-rack/Source/Tests/RackTests.cpp | Omega Rack driven through processBlock with real instruments, HOST SYNC off on the rack, all buses on. **Slots and outputs:** two instruments sound; each aux output is that slot alone (bit-identical to the instrument alone in that slot), mono on both sides, empty slots silent; a fresh rack renders bit-identical samples. **Mixer:** main = sum of the OUTs at default settings; mute, solo (a muted channel stays out when soloed), hard-left pan, master at -inf. **Blocks:** 1 and 37 samples; a host block of twice the prepared size with a note at maxBlock + 10 renders the same samples as two prepared-size blocks with the note at sample 10 of the second, and plays on correctly. **Cables:** refused for an unknown or hidden output, unknown input, empty slot, out-of-range slot, OUT 9, the OUT jacks as a source; DFAM VCA EG into Mother-32 1V/OCT changes OUT 2 and leaves OUT 1 bit-identical; plugged and pulled before playing gives the unpatched sound; a rack cable into an input sets that input's own `cable.` parameter to unplugged and leaves the others; a second rack cable into an input replaces the first; a feedback loop through both slots stays finite and bounded; DFAM TRIGGER into the Mother-32's TEMPO (Clock) steps its sequencer at DFAM's rate (stage R2's "done when"). **OUT jacks:** a cable into OUT 2 replaces slot 2's output on aux 2 and mixer channel 2 (same whether slot 2 holds a Mother-32 or nothing); emptying a slot drops every cable to and from it. **MIDI:** a note on channel 2 changes only the slot on channel 2; with a slot on All both change identically; channel 5 reaches nobody; a SysEx message changes nothing; channel setting clamped to All..16; MIDI clock reaches every slot whatever its channel. **Save and load:** slots, MIDI channels, cables with colours, mixer parameters restored; the loaded rack renders bit-identical samples; an empty rack's state empties every slot. **Instrument state:** all four instruments plus a second Mother-32, every parameter set to a non-default legal value: every parameter and the whole instrument state (patterns included) read back the same after a rack save and load; the two Mother-32s keep their own settings. **Changes while playing:** slot changes between blocks, cycling every type and empty, with cables: no crash, finite; the instrument taken out is freed by the rack's timer once the audio thread has moved on, at once when playback is stopped, and after a state load while playing (seen through its parameter tree's reference count). **Sample rates:** a Mother-32 note plays the same pitch (middle C) at 48, 96 and 44.1 kHz on one rack prepared again each time, and when added while prepared at 96 kHz. Not mutation-checked yet | Pass, build 2 (about 21 s in Debug) |
| omega-instruments-link-check | tests/instruments/InstrumentsLinkCheck.cpp | the four `-instrument` libraries linked into one program, as Omega Rack will (builds only if no two products share a global symbol). Per instrument: getName() is the product name, the type id is `dfam` / `mother32` / `subharmonicon` / `labyrinth` (all distinct), the preset folder ends in `Omega\Presets\<product name>`. Driven through the lockstep interface only (setCanSyncToHost(false), prepareLockstep(48000, 512), beginBlock / 2n x tickEngine / endBlock, about 3 s, sequencer running, no MIDI): finite and not silent; a fresh instance renders bit-identical samples; two instances ticked side by side each match one rendered alone (no state shared between instances); +2 V written every engine sample into the VCO 1 pitch input's external source changes the sound | Pass, build 2 |

## Audio behaviour

| Test | What it showed | Run |
|---|---|---|
| Labyrinth onto SynthProcessor, null test | Init and all 12 factory presets, 6 s each at 48 kHz with MIDI notes, HOST SYNC off, rendered before and after the Labyrinth moved onto the shared SynthProcessor: bit-identical (max difference 0.0) | Pass, 2026-12-23, by Claude (commit 01a5495) |

## Adding a regression test

1. Pick the cheapest layer that can see the failure: a unit test in the owning folder's `Tests/` (omega-core behaviour once in `omega-core/Tests/`, never copied per product; behaviour spanning products in `tests/`); a render check only when the defect is audible through the whole signal path; a manual smoke step only when nothing automated can reach it.
2. Add a function named for the behaviour to the test file for that subject, call it from `main`, and use the file's `CHECK` macro. A new executable is registered next to the others with `add_executable` (or `juce_add_console_app` when it needs JUCE) and `add_test`.
3. Make it deterministic: fixed seeds, fixed sample rate and block size, no wall clock, no dependence on other tests.
4. See it fail without the change (revert the fix, or build against a mutated copy of the header in the scratchpad) and pass with it.
5. Record it in the table above with the build it was run on; anything not run is marked not run.
