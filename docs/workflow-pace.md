# Working pace — keep it fast

Owner rules (Andy): these **override the heavier parts of the round procedure** in the root [CLAUDE.md](../CLAUDE.md) (reviewer calls, test cadence, build cadence).

## The question to ask first

Before any check, test, build, review or agent call, ask: **"Is this really required? Is it going to be a benefit, or shall we skip it, knowing that rolling back or fixing forward will still be quicker?"** If rolling back or fixing forward is quicker than the check, skip the check.

## Rules

1. **Tests.** During the day run only what is needed to decide the next step: compile what was touched and run the suite of the one product it touches. **One full test sweep at the end of each day** (or when the owner says the day is done) covers all of the day's work and reports which test failed and the commit range, so a failure is quick to trace.
2. **Reviews.** The `dsp-steward` is **not** called routinely. Read audio-thread changes carefully yourself; call it only when the owner asks or the change is genuinely risky (new audio-thread locking or allocation, a new lock-free structure). Other reviewers (`ux-steward`, `architecture-steward`) are called when a decision is truly new, not for every step of a feature. One combined pass per feature, no re-review rounds for minor findings.
3. **Builds.** Focused builds (only the plugins being worked on) while working; each device has its own version, which goes up by one when that device is built (owner, 2026-12-27). Devices nobody is working on are not rebuilt; `all` is for a release or when the owner asks. Release only when the owner says. Build once after a merge, not once per agent step.
4. **Agents and worktrees.** Edit directly in the main checkout for small items and use the incremental build. Use an isolated worktree only for a large piece of work running in parallel, and remove it as soon as its branch is merged.
5. **Backlog and docs.** Batch the backlog update at the end of a round (one `backlog-steward` call), not after each step. Docs and manuals follow the work in a batch.
6. **Scope.** No large new feature while the Open list is long, unless the owner asks for it.
7. **Messages.** Short. No recaps of what the owner can already see. Ask the owner only what genuinely needs them.

## Disk

- **Never build or put large files on C:** (the system disk). Builds, worktrees and test output go on D: only. If D: runs low, delete merged worktrees and stale build output; never fall back to C:.
- Keep the build folder to the latest Debug and Release builds.
