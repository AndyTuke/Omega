Stage and commit the current changes with a properly formatted Omega commit message, then push. Use $ARGUMENTS as the subject hint if given; otherwise derive it from the diff.

## Gather

1. `git status` and `git diff` (and `git diff --staged`) to see what changed.
2. Read `version.txt` and `build_number.txt`: the version is `v<major>.<minor>.0.<build>`.
3. Ask the `backlog-steward` (it reads the backlog; you do not edit it) to match the changes to issue numbers and to say which have every applicable reviewer sign-off.

## Message format (mandatory, see CLAUDE.md)

1. **Stage(s)** in the subject when the work maps to a stage (e.g. `Stage 2: …`). Tooling and docs work can use a plain descriptive subject.
2. **Issues**: one `Closes #NNN: <one line>` per item the commit resolves **and that has every applicable sign-off**; `Refs #NNN: <what this commit did>` for an item still waiting on a reviewer or a build check. Docs and tooling commits with no item say `Issues closed: none`.
3. **Full version**: a `Version: v<major>.<minor>.0.<build>` line.

End the message with the attribution lines the session provides (they change between sessions, so do not hard-code them).

```
Stage 2: first plugin's engine

Closes #7: voice allocator steals the oldest note
Refs #8: oscillator anti-aliasing, waiting on a listening check

Version: v1.0.0.14

<attribution lines from the session>
```

## Commit & push

- Commit to `main` directly; no pull requests. Stage the relevant files by path, commit, then `git push`.
- Use a single-quoted heredoc for the multi-line message so `$` and backticks aren't expanded.
- **Never** use `--no-verify`. If a hook fails, fix the cause.
- No CI runs on push (workflows are dispatch-only); never trigger one as a side effect.

## After

Hand the `backlog-steward` the issues this commit closes (and the `Refs` items, so it updates them) and the build number read from `omega-core/Plugin/BuildNumber.h`. Do not edit the backlog yourself. If the agent changes it, it commits and pushes that change.
