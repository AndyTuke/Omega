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
| check-instrument-boundary.ps1 | every instrument can sit in Omega Rack: an instrument includes only itself and omega-core (not another product, not omega-rack, no path that resolves only in another product's Source/); `JucePlugin_*` only in `*/Source/Plugin/PluginEntry.cpp` and omega-rack (comments ignored); no header path repeated across omega-core and the products' Source/ roots (case-insensitive). Also checked against a seeded scratch tree (`-Root`): all seven planted violations reported, own-Source `../` includes and comments not flagged | Pass, 2026-12-23, build 2 |
| check-juce-version.ps1 | JUCE pin is current | Current (9.0.7), 2026-12-23 |

## Unit tests

All results below: focused Debug build of the working tree at commit 01a5495 (build 2, not bumped), run 2026-12-23 by Fred.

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
