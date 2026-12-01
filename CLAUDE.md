# Hayai

Hayai (速い, "fast") is a small desktop text editor: a Qt 6 shell around an embedded Neovim.

- **Neovim is the editor.** Hayai runs `nvim --embed`, talks msgpack-RPC to it, attaches as a UI
  (`ext_linegrid`) and paints the grid. Editing, buffers, undo, syntax, LSP and plugins all live in
  Neovim and the user's own config.
- **Qt is the shell around it:** a VS Code-like file tree, a settings GUI, app-level keyboard navigation.
- **One settings file:** `~/.config/hayai/settings.json`. The settings GUI (planned) reads and writes
  this same file. There is no other hidden state.
- **100% keyboard.** Every feature works without the mouse. App-level keys are a "fork" of vim keys
  (hjkl and friends) and are configurable under `keymap.*` in `settings.json`.

## Non-goals

- Reimplementing anything Neovim already does (highlighting, completion, LSP, search, splits/tabs).
- Plugin systems, theme engines, telemetry, marketplaces. Neovim has plugins already.
- Cross-platform abstractions before a second platform is actually targeted (Linux first).

## Build & test

Dependencies (Fedora): `sudo dnf install cmake gcc-c++ qt6-qtbase-devel neovim`

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/hayai [folder-or-file]
```

Run one test binary: `./build/tests/tst_screen` (or `ctest --test-dir build -R screen`).

## Layout

```
src/core/       Qt Core only, no widgets. All logic lives here and is unit-tested.
  msgpack       msgpack encode + streaming decode <-> QVariant
  nvimclient    spawns `nvim --embed`; RPC requests, responses, notifications
  screen        mirror of nvim's UI grid, built from `redraw` events
  keys          Qt key event -> nvim key notation (`<C-a>`, `<CR>`, `<lt>`)
  settings      loads settings.json over built-in defaults, with warnings
src/ui/         Qt Widgets. Thin glue: wire core objects to widgets, paint, forward input.
  editorwidget  paints a Screen, sends keys to nvim
  filetree      QTreeView with vim keys (j/k/h/l)
  topbar        20px bar: file tree toggle (left), 24h clock (right)
  mainwindow    top bar over a splitter (tree | editor) + app-level key bindings
  theme         gruvbox dark palette + Iosevka for the Qt chrome (never the editor)
src/main.cpp
tests/          one QtTest executable per core unit: tst_<unit>.cpp
```

The build enforces the split: `hayai_core` links only `Qt6::Core`, and tests link only `hayai_core`.

## Rules

### 1. Tests first (red → green → refactor)

1. Write or extend a test in `tests/tst_<unit>.cpp` that describes the new behavior.
2. Build and run it. Confirm it fails, and fails for the expected reason.
3. Write the minimum code that makes it pass.
4. Run the whole suite. Refactor only while it is green.

- A bug fix starts with a test that reproduces the bug.
- If logic is hard to test because it sits in a widget, move it into `src/core`. Widgets stay thin
  glue that is checked by running the app.
- Tests that need Neovim run a real `nvim --embed --clean` (don't mock nvim's behavior). They
  `QSKIP` when nvim is not installed.

### 2. Review for over-engineering before calling it done

When the tests pass, re-read the diff and cut whatever fails this checklist:

- Does every new class, function and setting have a caller today? No code "for later".
- No abstract base class or interface with one implementation. No managers, factories,
  registries or event buses for a single use.
- No new setting unless a user really needs to change it. Every setting has its default in
  `Settings::defaults()` and is read somewhere.
- No dependency beyond Qt 6 and Neovim without asking the user first.
- Prefer a free function over a class, a plain struct over getters/setters, the Qt type over a
  custom one.
- Could Neovim do it? Then delegate (`nvim_cmd`, `nvim_input`, `nvim_exec_lua`).
- No dead or commented-out code. No TODO without a matching roadmap item below.

In the final summary, say what you removed or decided not to add.

### 3. Definition of done

- Builds warning-free (`-Wall -Wextra -Wpedantic`).
- `ctest` is fully green.
- The review checklist above was applied.
- The roadmap below is updated if a milestone item changed.

### 4. Code conventions

- C++20, Qt 6, CMake.
- Qt naming: `CamelCase` types, `camelCase` functions, `m_` members, lowercase file names,
  one class per `.h/.cpp` pair. Includes are relative to `src/` (`#include "core/screen.h"`).
- Use Qt containers and strings at Qt boundaries. Don't mix in std equivalents without a reason.
- Comments explain *why*, not *what*. When encoding protocol details, point at the nvim help tag
  (`:help ui-linegrid`, `:help api`).
- Small, focused changes: one roadmap item at a time.

### 5. Keyboard and settings

- A new UI feature ships with its key binding (a `keymap.*` default). Mouse-only features are bugs.
- While the editor has focus every key goes to Neovim, except `keymap.*` bindings. App defaults
  must not shadow common vim keys, which is why they use `Alt+…` for now.
- All settings live in the one `settings.json` as flat dotted keys (`"editor.fontSize": 14`).
  Unknown keys and wrong types become warnings and are ignored. They never crash the app.

### 6. Look

- The Qt chrome uses the gruvbox dark palette (`ui/theme.h`) and Iosevka. The editor area is
  nvim's: never restyle it from Qt, and don't apply the UI font to it.
- Verify visual changes with a screenshot (render the window offscreen and `grab()` it), not by
  guessing.

## Neovim protocol notes

- RPC messages: request `[0, id, method, params]`, response `[1, id, error, result]`,
  notification `[2, method, params]`. Nvim may also send *us* requests; we reply with an error so
  it never blocks waiting.
- UI: `nvim_ui_attach(cols, rows, {ext_linegrid = true, rgb = true})`. Screen updates arrive as
  `redraw` notifications and are only complete at a `flush` event, so repaint only on `flush`.
- With `--embed`, nvim waits for `nvim_ui_attach` before loading the user config and files. Files
  given on the command line are therefore passed to nvim as arguments, so filetype detection runs.
- Buffer/Window/Tabpage handles arrive as msgpack ext types. The decoder unwraps them to integers,
  which the API accepts back.
- Open files with `nvim_cmd({cmd = "edit", args = {path}})`, which needs no escaping. Don't build
  `:edit …` strings.
- Gotcha when building nested QVariantLists: `QVariantList{someQVariantList}` copies the list
  instead of nesting it. Wrap the inner one in `QVariant(...)` when it's the only element.
- Reference: `:help api`, `:help ui`, `:help nvim_ui_attach`, `:help key-notation`.

## Roadmap

Milestone 1: skeleton (done when the app opens a folder and edits files)
- [x] msgpack codec, RPC client, Screen model, key translation, settings loading
- [x] Editor widget paints the grid; file tree opens files in nvim; `Alt+H/L/B` focus/toggle
- [x] Gruvbox chrome, Iosevka UI font, top bar with tree toggle and clock

Milestone 2: keyboard first
- [ ] Define the "fork of vim keys" app layer with the user (leader key? modal tree? which keys?)
- [ ] File operations from the tree (create, rename, delete)
- [ ] Quick file open (own fuzzy finder, or hand off to the user's telescope/fzf-lua?): decide first

Milestone 3: settings GUI
- [ ] Settings dialog generated from `Settings::defaults()`; saves only non-default values
- [ ] Apply settings when settings.json changes

Later, only when needed
- [ ] Mouse wheel scrolling, IME pre-edit display, faster painting (dirty rows only)
