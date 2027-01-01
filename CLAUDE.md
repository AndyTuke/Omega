# CLAUDE.md

Family-wide guidance for Claude Code working in the Omega monorepo: a family of Windows VST3 + CLAP + Standalone synth and sequencer plugins built on JUCE, close software clones of hardware Andy likes, for him and a few friends (owner, 2026-12-24). **Product-specific rules live in each plugin's own CLAUDE.md** (`<product>/CLAUDE.md`); read the one for the product you're working on as well as this file.

## Monorepo layout

```
omega-core/     Shared platform every plugin links: ProcessorBase, EditorBase, and the shared DSP, modulation, persistence and UI as they are written
<product>/      One folder per plugin, with its own CMakeLists.txt, CLAUDE.md and Source/
omega-rack/     Omega Rack: hosts several instruments, cables between them, mixer (docs/rack/design.md)
cmake/          Build helpers: BuildStamp.cmake, OmegaPlugin.cmake (omega_add_plugin)
docs/           Family design docs; product docs under docs/<product>/
tests/          Test pipeline; static checks in tests/scripts/
ThirdParty/     Vendored code and submodules (clap-juce-extensions)
.claude/        Steward agents, slash commands, hooks and settings
```

**A panel looks like its picture** (owner, 2026-12-26: "Don't add patch sockets which aren't on the screen shots"). Lay a clone out from the owner's picture in `docs/reference/`, with only the sockets and controls that picture shows. A function the picture has no control for goes on one it does have (a key pair, the wheel, a hint in the status bar), never on a new button or socket.

**Names people see** are all in `product-names.json`; never type one in code (docs/design-naming.md, "Changing a name"). On the owner's PC `product-names.local.json` replaces them; never commit it.

**A new plugin** is an entry in `product-names.json` and a folder `<product>/` with a `CMakeLists.txt` that calls `omega_add_plugin(...)` (with `INSTRUMENT` for an instrument the rack can hold; see [cmake/OmegaPlugin.cmake](cmake/OmegaPlugin.cmake)), a `CLAUDE.md`, and `Source/` with the eight standard folders and `Source/Plugin/PluginEntry.cpp` (the host entry point, alone); add one `add_subdirectory(<product>)` line to the root CMakeLists.txt. Its processor derives from `omega::ProcessorBase` and its editor from `omega::EditorBase`. The `architecture-steward` rules on its name and shape first.

## Prerequisites

JUCE is not vendored. Set `JUCE_PATH` to a local JUCE checkout before configuring:

```powershell
$env:JUCE_PATH = "D:\JUCE"
```

Clone with submodules (`git clone --recursive`, or `git submodule update --init --recursive` afterwards): CLAP support comes from `ThirdParty/clap-juce-extensions`.

**JUCE is kept current** (owner rule): one pin in [juce-version.txt](juce-version.txt) that CMake and every CI workflow read; use current JUCE APIs and never build on deprecated ones. `pwsh tests/scripts/check-juce-version.ps1` says when a bump is due. Bump: read JUCE's BREAKING_CHANGES.md between the two tags, edit the pin, check out the tag at `JUCE_PATH`, rebuild and test.

## Working pace (owner rule)

Keep the workflow fast: before any check, test, build, review or agent call ask whether it is really required, or whether fixing forward is quicker. One full test sweep at the end of each day instead of per step, no routine `dsp-steward` reviews, no worktrees for small items, never build on C:. Full rules in [docs/workflow-pace.md](docs/workflow-pace.md); **where they conflict with the round procedure and build rules below, the pace rules win.**

## How a round works

1. **Take work.** Ask the `backlog-steward` for the next task(s) from the top of Open; it returns a brief.
2. **Prepare.** Once per batch of related work, get rulings from `ux-steward` / `architecture-steward` where the docs don't settle it, and do the `design-future` standing check.
3. **Code.** Make the changes; run the static checks (`tests/scripts/check-*.ps1`).
4. **Review the batch (only where it pays; see Working pace).** `dsp-steward` is called only when the owner asks or the change is genuinely risky; other reviewers only for genuinely new decisions. Findings go onto the existing backlog row (via the `backlog-steward`) and are fixed forward; no re-review rounds for minor findings.
5. **Build when it is worth it** (see "Keep working until a build is worth it"), say in one line why, and report each device's version, which the build script prints at the end.
6. **Follow up.** `test-steward` for tests, `docs-steward` for the manuals, `/notes` for release notes: each once for the batch.
7. **Close and commit.** Items with every applicable sign-off and build evidence are closed by the `backlog-steward`; commit with `Closes` (signed off) or `Refs` (not yet) and push. Then back to step 1.

Report results to Andy in chat. The backlog (through the `backlog-steward`) is the record of the work.

## Build workflow

**Procedure lives in the `/build` and `/release` commands** ([.claude/commands/build.md](.claude/commands/build.md), [.claude/commands/release.md](.claude/commands/release.md)). The invariants that hold on every build:

- **Always reconfigure first** (`cmake -B build`): generated files go stale otherwise.
- **When a build is wanted → a Debug build only, of the devices being worked on** (owner, 2026-12-27: "Don't rebuild everything each time, just the devices we are working on that have changes"): `scripts/build-debug.ps1 rd8, rd9`. A change in `omega-core` does not call for rebuilding devices nobody is working on; they pick it up at their next build. `all` only for a release or when the owner asks.
- **Shared code is compiled once** (owner, 2027-01-01): JUCE is the library `omega-juce`, our platform is `omega-core`, each instrument is `omega-<device>-instrument`, and every plugin, test, preview and the rack link them ([omega-core/CMakeLists.txt](omega-core/CMakeLists.txt)). Never link a `juce::` module or add shared sources to a product's target: link `omega-core`. The version and build time are in one generated file per plugin (`omega::buildVersion()`).
- **Release builds only when the owner says so**; a Release build never raises a version. Only the devices that changed since the last release are released: `python scripts/changed-devices.py` names them.
- **A device is built in every format**: VST3 + CLAP + Standalone; a Release covers every device that changed. Copy builds for the owner to try into `I:\Test`: `VST3`, `Clap` and `Standalone`, each format only in its own folder (owner, 2026-12-26). Build the whole configuration from the PowerShell tool (Git Bash mangles `/m`).
- **Each device has its own version** (owner, 2026-12-27: "Each device will maintain its own version numbering independently"), in [versions.json](versions.json), written `v<major>.<minor>.0.<build>`. The build script raises the last number of each device it builds by exactly 1; **never edit it by hand**. The first two numbers change only when Andy says so. A new device starts at `1.0.0.0`.
- **Heavy work runs on GitHub, not on the owner's PC** (owner, 2026-12-27): the tests and plugin checkers of the devices that changed (`gh workflow run ci.yml -f groups="rd9 rack"`; without it, every device) and Release builds (`release.yml`). Locally: only the devices being worked on, at low priority, which the build script sees to.
- **No GitHub Actions workflow runs on push, ever.** All workflows are `workflow_dispatch`-only; never add `push:`/`pull_request:` triggers. `ci.yml` may be started whenever a full check is needed; `release.yml` only for a release the owner asked for.
- **The repository is public.** Moog's manuals and panel photos are kept on the owner's PC only; `docs/reference/` ignores them and links to Moog's pages instead. Never commit them.
- **Windows only** (owner rule): Omega is built, tested and shipped on Windows x64 only. No macOS, Linux or AU builds, and no platform code paths for them; don't add any unless the owner says so.

**Release notes per batch of user-facing changes:** whenever the work since the last `/notes` fixes or improves anything **user-facing**, run `/notes` once for the whole batch ([.claude/commands/notes.md](.claude/commands/notes.md)) to add a plain-English one-liner to the **"Next release · In testing"** section of each affected product in [docs/release-notes.md](docs/release-notes.md) (moves to the website once Omega has one).

**The `backlog-steward` agent ([.claude/agents/backlog-steward (Bob).md](.claude/agents/backlog-steward%20%28Bob%29.md)) is the only writer of [backlog.md](backlog.md) and [backlog-closed.md](backlog-closed.md).** Nothing else (the main conversation, other agents, slash commands, hooks) edits them directly; they hand the change to the agent, which applies the ordering and format rules and runs `check-backlog.ps1`. It also hands tasks out: ask it for the next task (or a named issue) and it returns a brief with the steps, files, docs to read, blockers and done criteria.

**Keep working until a build is worth it** (owner rule). After a build, ask the `backlog-steward` for the next task and keep fixing issues from the top of Open without asking, prioritising the current stage. Stop and build when one of these is true: (1) the next change can't be checked or built on without it, (2) a group of related changes is complete and ready to verify together, (3) the risk of an unbuilt compile error or a hard-to-find failure has grown (many files, `omega-core` touched, several products affected), (4) the change must be heard or seen to judge it, or (5) the owner asks. Don't build after each small fix, and don't keep going past the point where a failed build would be hard to trace. Say in one line why you are building.

When issues change status or new ones are needed, hand the changes to the `backlog-steward` as one batched call at the end of the round, not after every small step.

New feature ideas live in [docs/design-future.md](docs/design-future.md) under **Unscheduled Ideas**. Ask the user before implementing any of them.

**Standing check on ALL work (owner rule):** before and while making any change (code, design, docs, backlog) read [docs/design-future.md](docs/design-future.md) (once per session or batch of related work, and again whenever the change is structural) and ask *"am I making these ideas easier or harder?"*, in particular the shared-platform direction (generic code in `omega-core`, products differ only in their engine, sequencer and layout). Prefer the change that moves toward them; if a change must make one harder, say so and why before doing it.

### Agent precedence

Seven stewards, each with a name, each own one area and are the final word in it; none edits another's files:

| Agent | Final say on | Writes |
|---|---|---|
| Bob (`backlog-steward`) | `backlog.md` content, order, status; task hand-over | `backlog.md`, `backlog-closed.md` |
| Sid (`ux-steward`) | look, feel, UI design docs | UI design docs |
| Ted (`architecture-steward`) | structure, naming, placement, family docs | architecture and naming docs |
| Bert (`dsp-steward`) | real-time safety and DSP correctness (a **Blocked** verdict stops the change) | nothing (read-only) |
| Fred (`test-steward`) | what is tested and its recorded status | `tests/**`, `*/Tests/**`, `tests.md` |
| Frank (`docs-steward`) | user manuals | manual sources under `docs/<product>/` |
| Ernie (`web-steward`) | the website and its copy, once Omega has one | `site/**` |
| Claude (main conversation) | the code, and the owner's instructions | source |

**How the team talks** (owner rule): Andy follows the workflow as a conversation between named people. Before every call Claude writes one short line to Andy, `**Claude -> Bob:** <the abbreviated instruction>`; the full brief goes only in the agent prompt. Every steward's report starts with `SHORT:` (one or two plain sentences) and then `DETAILS:`; Claude shows Andy only the short part as `**Bob -> Claude:** <short>` and keeps the details out of the chat, acting on them. Independent calls run in parallel and each gets its own pair of lines. Claude stays Claude.

**Call the agents without asking** (owner rule). The main conversation invokes them on its own whenever their trigger applies, and does not ask the owner for permission first. Each agent's file says when to use it. Calls are once per batch of related work, not per small change, and subject to the Working pace rules.

**Reviews update the item, they don't spawn new ones** (owner rule), for all reviewers: when a change belongs to a backlog issue, the main conversation passes each reviewer's findings to the `backlog-steward`, who records them on that row; the fixes are made; each reviewer re-checks and answers Pass; and only when every applicable reviewer has passed does the main conversation ask the `backlog-steward` to close the row. A genuinely separate defect still gets its own row. A review never triggers another review.

On a conflict: the owner overrides everything; the `dsp-steward` wins on anything that runs on the audio thread; the `architecture-steward` wins on where code lives and what it is called; the `ux-steward` wins on what the user sees. Anything an agent finds outside its own area goes to the main conversation, which hands it to the owner of that area.

## Git commit messages

Commit straight to `main` and push; no pull requests. Every commit message includes three things: **Stage(s)** (e.g. `Stage 1`), **Issues** (each `Closes #N: <one line>` or `Refs #N: <one line>`; `Issues closed: none` for docs and tooling with no item), and **Versions** of the devices the commit changes (from `versions.json`). Example:

```
Stage 1: platform skeleton, first plugin loads in a host

Closes #3: ProcessorBase saves and restores the APVTS state
Refs #4: first plugin's editor, waiting on a host check

Versions: dfam 1.0.0.12
```

## Backlog handling

The backlog is grouped **Open → On Hold → Closed**, in two files: `backlog.md` holds Open and On Hold, and [backlog-closed.md](backlog-closed.md) holds the Closed table; the `backlog-steward` moves a row from one to the other when it closes, and `check-backlog.ps1` reads both. Within **On Hold** and **Closed**, items are ordered by issue number **descending**. **Open is in recommended development order**: work from the top; a new item goes on the top until it is ranked into its place, and the note under the Open heading names the stages. A backlog row is for owner-visible work, defects and risks; a small change that belongs to an open item is recorded on that item's row, and a trivial internal tidy-up needs only its commit message (the git log is the full history).

Open rows are short and carry a few fixed fields (priority P1/P2/P3, who logged it, details, dated updates, who still has to sign off); the exact format is in the `backlog-steward` file. The single resolved status is **`✅ Closed`**, never `Fixed` / `Done` or any other variant. Structure is enforced by [tests/scripts/check-backlog.ps1](tests/scripts/check-backlog.ps1); run it with `pwsh` after editing the backlog, and use `-FixTally` instead of hand-editing the tally line.

## Family design documents

| Doc | When to read |
|---|---|
| [docs/design-plugin-family.md](docs/design-plugin-family.md) | **Shared plugin architecture**: `omega-core`, `ProcessorBase`, `EditorBase`, the platform contract, threads and state, build and packaging. Read before structural or cross-plugin work. |
| [docs/design-ui-family.md](docs/design-ui-family.md) | **Shared design system**: colour tokens, typography, control sizes, interaction patterns. Read before any UI work. |
| [docs/design-naming.md](docs/design-naming.md) | **Naming conventions**: namespaces, folders, identifiers, file extensions. Read before naming anything. |
| [docs/design-future.md](docs/design-future.md) | Unscheduled ideas; read to avoid closing off options. |
| [docs/workflow-pace.md](docs/workflow-pace.md) | Working pace rules. |
| [docs/DevelopmentHistory.md](docs/DevelopmentHistory.md) | Family-wide stage log (up to 2026-12-27 one build number was shared by every device). |
| [tests.md](tests.md) | **Test catalogue and status**. Pass/fail tracking lives here, not in the backlog. |

Product design docs live under `docs/<product>/` and are linked from the product's CLAUDE.md. **Every product has one living design document, `docs/<product>/design.md`** (owner rule): behaviour, status and a dated decisions table. Create it with the product, and update it in the same batch of work as any change to behaviour, parameters, jacks, structure or a decision. Family consistency applies: every product's `design.md` has the same sections (Status, Decisions, Behaviour).

## Critical architectural rules (family-wide)

- **Shared lessons first:** `D:\Dev\lessons\audio.md` holds the sound rules for all of Andy's projects (clicks, knobs, switches, preset loads). Follow it from the first version of a new engine, run `Tests/RetriggerClick.h` in its tests, and add to it when a general problem is fixed.
- **Everything in APVTS**: if a parameter isn't in the ValueTree it won't save.
- **Audio thread never allocates**: all allocation in `prepareToPlay`, never in `processBlock`. No locks the UI can hold, no logging, no I/O on the audio thread.
- **Parameter pointers are cached** (`ProcessorBase::parameterPointer`) once at construction or bind time, never looked up per block.
- **omega-core never depends on a plugin**: plugins link omega-core, never the reverse. An `omega-core/**` file must not include a product header or name a product symbol. **When adding a file, decide its side first:** generic with no product-specific parameter IDs or meaning → `omega-core`; product-specific → that product's `Source/`, under the product's namespace (`omega::<product>::`).
- **A second product needing a behaviour moves it into omega-core** before the second copy is written.
- **Instruments stay independent**: an instrument never depends on another instrument or on omega-rack (the rack depends on the instruments, never the reverse), and `JucePlugin_*` macros appear only in a product's `PluginEntry.cpp` and in omega-rack: one rack binary holds every instrument, so product identity comes from `ProductInfo`.
- **All colours and sizes in the shared LookAndFeel only**: no hardcoded values in component drawing code.
- **Never build a one-off version of a standard control**: extend the shared component set in `omega-core/UI` instead.
- **Family consistency rule**: all structure (Source layout, docs layout, file extensions, naming, ProcessorBase hooks) mirrors across the Omega plugins. Before adding a folder or picking a convention for one plugin, mirror what the existing plugins do; before introducing a new convention for one, propagate it to the others. Every product's `Source/` has the same eight folders, empty ones kept with a `.gitkeep`: `{Audio, License, Modulation, Persistence, Plugin, Sequencer, Tests, UI}`.

## Code style (mandatory)

- **No backlog issue numbers in comments.** Enforced by `tests/scripts/check-comment-refs.ps1` (step 0 of `/build`; `ref-ok` in the comment marks a legitimate `#N`). Backlog context belongs in commit messages.
- **Comments must help Andy read and understand the code.** Concise, focused on the *why* and *what* (not the *how*, which the code shows).
  - **Loops**: comment the purpose of the loop as a whole.
  - **Algorithms**: say what it does and cite the source if it's not obvious (`// ADAA tanh — Reiss & Stefanidis 2016`).
  - **Section headers**: when a function has clearly separate phases, a one-line comment at the top of each naming its purpose and result.
- One sentence per comment is almost always enough. If you need more, split the code into named helpers.
