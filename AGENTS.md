# Codex guidance for F:\srcuf64bit

- This is a legacy Visual C++ solution (`RanOnline.sln`, `.vcproj`). Preserve its existing compiler and project conventions.
- Keep context narrow: search first with `rg`, then read only matching files and nearby call paths. Exclude backups, generated output, binaries, and logs unless the task concerns them.
- Do not scan or summarize the whole repository unless explicitly needed. Report only relevant files, symbols, and concise evidence.
- Delegate only independent, bounded work. Use at most two subagents; prefer read-only exploration/review, and never have multiple agents edit the same files.
- Keep channel/protocol/client/server/database changes coordinated. Do not claim a feature is complete from a client-only change.
- Before editing, inspect the target files and preserve existing user changes. After editing, inspect the diff and run the narrowest available validation; report exactly what was and was not built/tested.
- Do not run deployment, database mutations, or destructive cleanup without explicit authorization.

## Primary source and development commands

- The user selected `F:\srcuf64bit` as the primary source on 2026-11-15. Treat D: source copies as historical references unless explicitly asked to edit them.
- Inspect `git status` before changing files and preserve unrelated user changes. The initial source snapshot is tagged `baseline-20261115`.
- Preserve legacy source encodings and line endings. `.gitattributes` disables automatic text conversion; do not recode source files as a side effect.
- Use `./Dev.ps1 -Task Check` for prerequisites, `-Task Build` for Server x64 plus MiniA x86, `-Task Test` for the curated offline suite, and `-Task All` for build plus tests.
- Default builds retain the existing v145 / MSVC 14.50.35717 toolchain. Do not upgrade compilers or project formats merely to run the harness.
- `All` covers the four x64 server executables and x86 MiniA, not all editors. Editor builds require an explicitly selected project and platform.
- Test coverage includes character packet bytes, Emperium packet layouts, storage grid bounds and supply policy on x86/x64. Passing these checks does not establish live login, combat, SQL or rendering correctness.
- Build output stays in `_Bin` / `_Build`; harness reports stay in `build-logs/harness`. These are ignored by Git. Keep required vendor libraries tracked, including vendor x64/Release inputs.
- Historical Tools scripts may contain old D: or deployment paths. Use only reviewed harness entry points; never execute Tools scripts in bulk.
- Git is configured locally in this checkout. Publishing to a remote or modifying a live client/server remains a separately requested action.
