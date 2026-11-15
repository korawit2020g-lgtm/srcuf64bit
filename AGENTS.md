# Codex guidance for D:\srcuf

- This is a legacy Visual C++ solution (`RanOnline.sln`, `.vcproj`). Preserve its existing compiler and project conventions.
- Keep context narrow: search first with `rg`, then read only matching files and nearby call paths. Exclude backups, generated output, binaries, and logs unless the task concerns them.
- Do not scan or summarize the whole repository unless explicitly needed. Report only relevant files, symbols, and concise evidence.
- Delegate only independent, bounded work. Use at most two subagents; prefer read-only exploration/review, and never have multiple agents edit the same files.
- Keep channel/protocol/client/server/database changes coordinated. Do not claim a feature is complete from a client-only change.
- Before editing, inspect the target files and preserve existing user changes. After editing, inspect the diff and run the narrowest available validation; report exactly what was and was not built/tested.
- Do not run deployment, database mutations, or destructive cleanup without explicit authorization.
