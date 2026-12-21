Ship a release of the Omega plugins. **Only run when the owner explicitly asks for a release.** Run the whole pipeline beginning to end. A Release reuses the last Debug number (never increments).

## 1. Build (local Windows)

1. Reconfigure: `cmake -B build`.
2. Build Debug (bumps the number), then Release (reuses it): `cmake --build build --config Debug && cmake --build build --config Release`
   - Heavy build: run it in the background from the **PowerShell tool** (Git Bash turns `/m` into `M:/`); confirm the exit code.
   - Build the whole configuration, never single format targets; every product must have its `.vst3` and `.clap` (see `/build`).
   - Release ≤ last Debug always; a higher Release aborts with FATAL_ERROR: surface it, don't work around it.
3. Read the final number from `omega-core/Plugin/BuildNumber.h`.

## 2. Pin the build number

Commit and push the bump: `build_number.txt` and `omega-core/Plugin/BuildNumber.h` (message `Release v<major>.<minor>.NNN: build-number bump`, with the `Version:` line).

## 3. Package and publish

There is no release workflow yet. When the first plugin is ready to ship, the owner decides how releases are packaged and published (a dispatch-only `release.yml` that builds on Windows and creates the GitHub release, as the CLAUDE.md build rules require); until then, stop after step 2 and report the artefact paths.

## 4. Promote the release notes

In [docs/release-notes.md](../../docs/release-notes.md), for each product released, turn its "Next release · In testing" section into a dated `v<major>.<minor>.NNN` section and insert a fresh empty In-Testing section ("Nothing yet") above it. Commit and push.

## 5. Report

The build number (from `BuildNumber.h`), the artefacts, and what was pushed.
