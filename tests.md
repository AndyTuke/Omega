# Tests

The test catalogue and pass/fail status. Owner: the `test-steward` (Fred). Status lives here, not in the backlog. A result counts only if it was actually run; each records the build it applies to.

| Layer | Mechanism | Run via |
|---|---|---|
| Static checks | PowerShell checkers in `tests/scripts/` | `pwsh tests/scripts/check-*.ps1` (also run by the pre-commit hook) |
| Unit tests | JUCE `juce::UnitTest` subclasses, one test target per product plus omega-core | to be added with the first DSP (backlog Stage B) |
| Audio behaviour | Render-based checks against the reference behaviour | to be designed |
| Manual smoke | Load each plugin in a host, play, save and reload | per product, once it exists |

## Static checks

| Check | What it guards | Last run |
|---|---|---|
| check-backlog.ps1 | backlog structure, order, statuses, tally | Pass, 2026-12-21, build 0 |
| check-comment-refs.ps1 | no backlog numbers in source comments | Pass, 2026-12-21, build 0 |
| check-core-boundary.ps1 | omega-core never depends on a plugin | Pass, 2026-12-21, build 0 |
| check-juce-version.ps1 | JUCE pin is current | not run |

## Unit tests

None yet.
