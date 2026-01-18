# code_writer

C++20 tool (clang + CMake) that:

- reads a **git diff between two commits**
- builds a **step-by-step “editing plan”**
- executes the plan in **VS Code using only keyboard input emulation** (Windows MVP)

## Build (clang toolchain)

Requirements:

- `clang`, `clang++`
- `cmake` (>= 3.24)
- `ninja` (recommended)

Configure + build using presets:

```bash
cmake --preset clang-debug
cmake --build --preset clang-debug
```

## Format / Tidy

```bash
cmake --build --preset clang-debug --target code_writer_format
cmake --build --preset clang-debug --target code_writer_tidy
cmake --build --preset clang-debug --target check
```

## Run

1) Open VS Code on the target repo (or let it already be focused).
2) Run `code_writer` with repo + commit range.

Example (dry-run, only prints plan):

```bash
build/clang-debug/code_writer.exe --repo C:\path\to\repo --from HEAD~1 --to HEAD --dry-run
```

If the range includes multiple commits and you want the edit to be shown **commit-by-commit**:

```bash
build/clang-debug/code_writer.exe --repo C:\path\to\repo --from <old> --to <new> --stepwise --style cinematic
```

Example (executes keyboard input; make sure VS Code is focused!):

```bash
build/clang-debug/code_writer.exe --repo C:\path\to\repo --from HEAD~1 --to HEAD --no-plan
```

Notes:

- **Modified/Added** files: MVP replaces whole file content with `git show <to>:<path>` then saves.
- **Deleted/Renamed**: handled conservatively in MVP; delete is best-effort via command palette.

## “Realistic programmer” mode

By default the executor uses a more human-like style:

- jittered delays between actions
- slow typing for paths/commands
- large pastes are split into line chunks with small pauses and occasional mid-saves

Useful knobs:

```bash
build/clang-debug/code_writer.exe --repo C:\path\to\repo --from HEAD~1 --to HEAD --style realistic --delay-ms 160 --jitter-ms 120 --paste-chunk-lines 24 --seed 1
```

## “Cinematic” mode (ещё более как в видео)

Adds extra “movie” beats:

- opens VS Code integrated terminal and types `git status` + `git diff --stat <from> <to>`
- when opening files, does a short “read the code” scroll (PageDown/PageUp)
- small inserts are typed instead of pasted
- occasionally runs “Format Document” and saves

Example:

```bash
build/clang-debug/code_writer.exe --repo C:\path\to\repo --from HEAD~1 --to HEAD --style cinematic --delay-ms 180 --jitter-ms 160 --paste-chunk-lines 18
```

## Devcontainer (Alpine)

This repo includes `.devcontainer/` so you can build/run inside a container.

- Open in VS Code → “Reopen in Container”
- It installs: `clang`, `clang-tidy`, `clang-format`, `cmake`, `ninja`, `git`
- After create it runs: `cmake --preset clang-debug && cmake --build --preset clang-debug`

Inside the container you can validate planning logic (no VS Code UI there, so use `--dry-run`):

```bash
./build/clang-debug/code_writer --repo /path/to/repo --from HEAD~1 --to HEAD --dry-run
```
