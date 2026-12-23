Build the Omega plugins. Default to **Debug** (a normal code change). Build **Release** only if $ARGUMENTS contains "release" or "full"; never build Release on your own initiative.

## Sequence

0. **Source checks first:** `pwsh tests/scripts/check-comment-refs.ps1 -Quiet` (no backlog numbers in source comments). A FAIL is fixed before building: reword the comment, keep the reason, drop the number.
1. **Reconfigure first, always:** `cmake -B build` (fast; skipping it ships stale generated files).
2. **Focused Debug** (normal work on one or two plugins): `cmake -B build -DOMEGA_FOCUSED_BUILD=ON`, then build only those plugins' targets (e.g. `cmake --build build --config Debug --target <product>_VST3 <product>_CLAP`). The number is **not** incremented. Build and test only when really required.
2b. **Stage-boundary Debug** (a stage closing, or when Andy says so; all products): `cmake -B build -DOMEGA_FOCUSED_BUILD=OFF`, then `cmake --build build --config Debug`. This increments the number by exactly 1. Tests run in the daily full sweep or when a result is needed to decide the next step (docs/workflow-pace.md), not as part of every build.
3. **Full build** (only if asked: "full" or "release"): `cmake --build build --config Debug && cmake --build build --config Release`
   - **Always build the whole configuration, never single format targets, for a Release or full build.** Every product ships VST3 + CLAP. **Run the build from the PowerShell tool**: Git Bash rewrites `/m` into `M:/` and MSBuild fails with nothing built. Check the exit code, and check that every product has both a `.vst3` and a `.clap` under `build/<product>/<product>_artefacts/Release/` before reporting done.

## Build-number policy (owner rules: do not work around)

- **Every full (stage-boundary) Debug build increments the number by exactly 1.** A focused build (`-DOMEGA_FOCUSED_BUILD=ON`) reuses the current number.
- **Release never increments**: it reuses the last Debug number.
- **Release ≤ last Debug, always.** A higher Release makes `IncrementBuildNumber.cmake` abort with FATAL_ERROR: surface it to the owner, don't bypass.
- **Never bump `build_number.txt` manually.**

## Reporting

- Read the number from `omega-core/Plugin/BuildNumber.h` **after the final build**, never from an intermediate log.
- Report "Debug clean at v<major>.<minor>.0.NNN" or "Debug + Release clean at v<major>.<minor>.0.NNN", and list the artefacts built.

## After the build

- Hand any compiler warnings the warning-scan hook reported to the `backlog-steward` to log; then ask it for the next task and keep working until the next build is worth it (CLAUDE.md, "Keep working until a build is worth it").
- If the work since the last `/notes` fixed or improved anything **user-facing**, run `/notes` once for the batch.
