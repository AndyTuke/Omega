Add user-facing release notes for work just done, **as the work happens** (the In-Testing section is kept current continuously, never batched at release time), into the **"Next release · In testing"** section of each affected product in [docs/release-notes.md](../../docs/release-notes.md), then commit and push. Use $ARGUMENTS as the description if given; otherwise derive the one-liner(s) from the changes made this session. (When Omega has a website, these move to its release-notes pages and the `web-steward` updates this command.)

## Which products

- One entry per product whose code path the change touches. **A shared omega-core fix goes on every product it reaches.**
- Only **user-facing** changes (New / Improved / Fixed behaviour a user would notice). Skip internal refactors, build tooling and docs.

## Entry rules

- Plain English, no internal detail. A user should understand it.
- End each line with the backlog item number in brackets, e.g. `(12)`.
- Sort every entry into **New** (did not exist), **Improved** (existed, now works or sounds better) or **Fixed** (was wrong). Create a group heading only when needed, in the order New → Improved → Fixed; leave empty groups out.
- If the In-Testing section only says "Nothing yet", replace that line with the first real entry.
- Do **not** create a dated version section: that happens only at release time (see `/release`).

## Finish

Commit `docs/release-notes.md` on `main` by explicit path and push.
