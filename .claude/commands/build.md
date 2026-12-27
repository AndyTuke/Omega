Build the Omega plugins. Default to **Debug** (a normal code change). Build **Release** only if $ARGUMENTS contains "release" or "full"; never build Release on your own initiative.

## Sequence

0. **Source checks first:** `pwsh tests/scripts/check-comment-refs.ps1 -Quiet` (no backlog numbers in source comments). A FAIL is fixed before building: reword the comment, keep the reason, drop the number.
1. **Reconfigure first, always:** `cmake -B build` (fast; skipping it ships stale generated files). `scripts/build-debug.ps1` does it for you.
2. **Debug, of the devices being worked on:** `scripts/build-debug.ps1 rd8, rd9` builds their plugins in every format, their previews and their tests, and raises each one's version by 1. A target starting `omega-` builds only that target; a preview or a test program leaves the version alone. Build and test only when really required.
2b. **Everything** (only for a release, or when Andy asks): `scripts/build-debug.ps1 all`. A change in `omega-core` is not a reason.
3. **Release** (only if asked): `scripts/build-debug.ps1 all`, then `cmake --build build --config Release --parallel 8`
   - Every device ships VST3 + CLAP + Standalone. **Run the build from the PowerShell tool**: Git Bash rewrites `/m` into `M:/`. Check the exit code, and that every device has all three under `build/omega-<device>/omega-<device>_artefacts/Release/` before reporting done.

## Version policy (owner rules: do not work around)

- **Each device has its own version** in `versions.json`; a Debug build raises those of the devices it builds by exactly 1 (owner, 2026-12-27).
- **Release never raises one.**
- **Never edit a version by hand**, and commit `versions.json` with the work it belongs to.

## Reporting

- Report the versions the script prints at the end ("rd8 1.0.0.4, rd9 1.0.0.7"), and what was built.

## After the build

- Hand any compiler warnings the warning-scan hook reported to the `backlog-steward` to log; then ask it for the next task and keep working until the next build is worth it (CLAUDE.md, "Keep working until a build is worth it").
- If the work since the last `/notes` fixed or improved anything **user-facing**, run `/notes` once for the batch.
