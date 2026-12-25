Ship a release of the Omega plugins. **Only run when the owner explicitly asks for a release.** Run the whole pipeline beginning to end. A Release reuses the last Debug number (never increments).

## 1. Build (local Windows)

1. Reconfigure: `cmake -B build`.
2. Build Debug (bumps the number), then Release (reuses it): `cmake --build build --config Debug && cmake --build build --config Release`
   - Heavy build: run it in the background from the **PowerShell tool** (Git Bash turns `/m` into `M:/`); confirm the exit code.
   - Build the whole configuration, never single format targets; every product must have its `.vst3`, `.clap` and Standalone `.exe` (see `/build`).
   - Release ≤ last Debug always; a higher Release aborts with FATAL_ERROR: surface it, don't work around it.
3. Read the final number from `omega-core/Plugin/BuildNumber.h`.

## 2. Pin the build number

Commit and push the bump: `build_number.txt` and `omega-core/Plugin/BuildNumber.h` (message `Release v<major>.<minor>.0.NNN: build-number bump`, with the `Version:` line).

## 3. Package and publish (GitHub release, via CI)

The same method as the mu-family. After the bump is pushed, dispatch the workflow, which builds every product in Release on Windows, packages the zips with `scripts/package-release.ps1` (one per product: VST3 + CLAP + Standalone + `Read me.txt`, LICENSE, THIRD_PARTY_NOTICES.txt, SOURCE.txt, and the user manual where there is one) and creates or updates the GitHub Release `v<major>.<minor>.0.<build>`:

`gh workflow run release.yml --ref main`, then `gh run list --workflow=release.yml --limit 1` to confirm it started. When it finishes, `gh release view <tag> --json assets` must list all six zips: Omega-DFAM-Windows.zip, Omega-Mother-32-Windows.zip, Omega-Subharmonicon-Windows.zip, Omega-Labyrinth-Windows.zip, Omega-SDS-3-Windows.zip, Omega-Rack-Windows.zip. A new product adds a line to the script's product list (with its docs folder) and its three targets to the workflow's build step. A product's user manual (`docs/<product>/<name> User Manual.docx`, built from its `create_manual.ps1`) goes in its zip when it has one; today only Omega Rack has one. Do not hand-upload locally built zips; `./scripts/package-release.ps1` locally is only for checking the packaging.

The repository is public. Moog's manuals and panel photos stay on the owner's PC only (`docs/reference/` ignores them); never commit them.

## 4. Promote the release notes

In [docs/release-notes.md](../../docs/release-notes.md), for each product released, turn its "Next release · In testing" section into a dated `v<major>.<minor>.0.NNN` section and insert a fresh empty In-Testing section ("Nothing yet") above it. Commit and push.

## 5. Report

The build number (from `BuildNumber.h`), the artefacts, and what was pushed.
