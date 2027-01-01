Ship a release of the Omega plugins. **Only run when the owner explicitly asks for a release.** Run the whole pipeline beginning to end. A Release keeps the versions of the last Debug build.

## 1. Build (local Windows)

1. Reconfigure: `cmake -B build`.
2. `python scripts/changed-devices.py` names the devices that changed since the last release (`--why` for the files); only those are released, and the others keep their version and their download. Raise their versions with `scripts/build-debug.ps1 <devices> -RaiseOnly`, commit and push, then check them on GitHub: `gh workflow run ci.yml --ref main -f groups="core <devices>"`. All must pass. Nothing is built on the owner's PC.
3. The versions are in `versions.json`.

## 2. Pin the versions

Commit and push `versions.json` (message `Release <date>: versions`).

## 3. Package and publish (GitHub release, via CI)

The same method as the mu-family. After that is pushed, dispatch the workflow, which builds every product in Release on Windows, packages the zips with `scripts/package-release.ps1` (one per product: VST3 + CLAP + Standalone + `Read me.txt`, LICENSE, THIRD_PARTY_NOTICES.txt, SOURCE.txt, and the user manual where there is one) and creates or updates the GitHub Release, tagged with the date and listing each device's version:

The names in `product-names.json` go out as they are, the originals' own with Omega in front: the owner's standing answer of 2027-01-01, so don't ask again. `gh workflow run release.yml --ref main -f names_agreed=true -f devices="<devices>"`, then `gh run list --workflow=release.yml --limit 1` to confirm it started. When it finishes, `gh release view <tag> --json assets` must list one zip for every product in the script's list. A new product adds a line to the script's product list (with its docs folder) and its three targets to the workflow's build step. A product's user manual (`docs/<product>/<name> User Manual.docx`, built from its `create_manual.ps1`) goes in its zip when it has one; today only Omega Rack has one. Do not hand-upload locally built zips; `./scripts/package-release.ps1` locally is only for checking the packaging.

The repository is public. Moog's manuals and panel photos stay on the owner's PC only (`docs/reference/` ignores them); never commit them.

## 4. Promote the release notes

In [docs/release-notes.md](../../docs/release-notes.md), for each product released, turn its "Next release · In testing" section into a dated section with that device's version and insert a fresh empty In-Testing section ("Nothing yet") above it. Commit and push.

## 5. Report

The versions, the artefacts, and what was pushed.
