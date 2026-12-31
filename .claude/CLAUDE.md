# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Royal Craps is a craps game for the Linux terminal: C++23, ncurses, CMake and Conan, driven by a GNU Makefile.

## Commands

Everything compiles inside a container (`gcc16-tools`, podman preferred over docker). The `make` targets start it when needed and mount the parent of the repo at `/work`, so the repo is `/work/craps` inside. Output goes to `_build/{debug,prod}`.

```bash
make                    # default build: debug, unless changed with "make set-prod"
make debug | prod | both
make unit-test-debug    # all tests through ctest, serially (also -prod, -both)
make static-analysis    # cppcheck on the repo, report in _build/static-analysis
make src/lib-craps/src/Bank.sta   # cppcheck on one .cpp file, prints to stdout
make code-coverage      # reconfigures the debug tree with COVERAGE=ON
make docs               # Sphinx and Doxygen, into _build/site
make help               # all targets
```

`make` builds both programs: `royalcraps` (console) and `royalcraps-gui` (SFML, in development). `make cui`, `gui` or `gcui` (both) choose for one invocation, or `UI=cui|gui|both` with any target, as in `make prod UI=cui`. `make set-ui-cui` / `set-ui-gui` / `set-ui-both` change the default. The static release never uses SFML.

`PROCS=1` gives a sequential compile. `NO_BLD_CNTR=1` runs the tools directly instead of in the container.

### Running tests

Tests use doctest. There is one binary per library: `gen-ut`, `craps-ut`, `controller-ut`, `cui-ut`, `gui-ut`. Run them in the container; on the host a coverage build prints profiling errors.

```bash
# All tests, in parallel
podman exec -w /work/craps gcc16-tools ctest --test-dir _build/debug -j12 --output-on-failure

# Tests whose name matches a regex
podman exec -w /work/craps gcc16-tools ctest --test-dir _build/debug -R "Repeaters"

# One library, or some of its test cases, directly
podman exec -w /work/craps gcc16-tools _build/debug/bin/craps-ut -tc="Repeaters:*"
```

`CrapsTable:rolls` alone takes about 35 seconds and sets the minimum time of a full run.

### Running the game

It needs a terminal of at least 100x41. To run a debug build from the source tree, point it at `assets/` and a scratch user directory (`_run` is git-ignored):

```bash
podman exec -it -w /work/craps/_build/debug gcc16-tools bin/royalcraps \
    --sys-config-dir /work/craps/assets/ \
    --usr-config-dir /work/craps/_run/local/share/royalcraps/ \
    --usr-data-dir   /work/craps/_run/local/share/royalcraps/ \
    --usr-state-dir  /work/craps/_run/local/state/royalcraps/
```

An empty user directory gives a genuine first startup. `tools/scripts/smoke-run.py` drives the game in a pseudo-terminal.

## Architecture

The design document in `docs/src/design-doc/` is detailed and is the place to look before changing a subsystem. `architecture/Events.inc`, `Threads.inc` and `RollAnimationSync.inc` matter most.

MVC, one static library per layer under `src/`:

- `lib-gen`: general utilities, no knowledge of craps (`EventManager`, `TimerManager`, `Logger`, `ErrorPass`, `Money`, `MultiLayerConfig`).
- `lib-craps` (Model): the engine. `CrapsTable`, `Player`, `CrapsBet`, statistics, progressive bets. It does no file I/O, reads no configuration, and never calls the View or Controller; it only publishes events. Its includes of `controller/core/GameEvents.h` and similar headers are a deliberate relaxation.
- `lib-controller`: `GameMain` (startup and shutdown), `EventHandler` (carries out requests), `PlayerManager` and `TableManager` (own the files), plus configuration and automation (QuickBets, AutoOdds, buddies).
- `lib-cui` (View): the ncurses UI. `lib-gui` (View): the SFML UI, in development. Each program's `main()` hands its `Ctrl::View` to `GameMain`; the Controller links neither UI.

### Events

Layers communicate through `Gen::EventManager`. Event structs are in `GameEvents.h`, named by prefix: `Req*` (View to Controller), `Rsp*` (the answer, matched by correlation id), `Usl*` (unsolicited: something happened).

Adding an event touches `GameEvents.h` (struct and `EventType`), the publisher, and `EventHandler` for a request. For the View it also touches `WorkOrder.h`, `CuiReceiver`, `WorkOrderDispatcher` (`process()`, and the pass-through list for a response), and `CuiSender` for a request.

### Threads

- The event thread runs all handlers one at a time, so the Controller and engine take almost no locks. Handlers must not block or let an exception escape (the bus silently drops it).
- `BuddyRunner` state is touched only on the event thread. Keep it that way; it has no locks.
- Only the CUI thread touches ncurses. Other threads, including timer callbacks, queue a work order.
- The View changes the model only by sending a request. It may read it directly through `CrapsReaders`, which takes no locks, so objects the View might be reading are not deleted during play (old tables are retired).

### Roll animation

The engine resolves a whole roll in one synchronous call. `WorkOrderDispatcher` holds the resulting events until the dice land, then replays them in order. `Rsp*` events are never held. A new `Usl*` event that reveals a roll's outcome must be held too.

Roll and point history is recorded in the model (`RollRecorder`, `PointRecorder`), which is ahead of the screen during a roll. Views read it through `Cui::ShownRolls`, not directly from `CrapsReaders`, so results do not appear before the dice land.

### View operations

Multi-step user tasks are `Operation` subclasses in `lib-cui/src/operations/`, run one at a time by `OperationManager`. The steps for adding one are in `view/OperationManager.inc`. Panels draw only their interior; the `Layout*` classes draw all borders. Do not name a method `refresh()`; it is reserved for ncurses.

### Rules and persistence

- Payouts, limits and odds are data (`TableRules`, loaded from `assets/tables/*.yaml`), not code in the bets.
- Model classes convert themselves to and from YAML nodes. The managers do the file I/O through `YamlFile`.
- Files carry a `formatVersion`. Raise it only for a change older releases cannot read, and keep loading files written by every earlier release.
- Buddy automation settings load forgivingly: a bad rule or `sitOut` is logged and skipped. Statistics load strictly, on purpose; make a newly added statistics key optional so older files still load.
- Configuration layers, lowest to highest: built-in defaults, `sys-config.yaml`, the user's `config.yaml`, environment, command line, session. The game never rewrites `config.yaml`.

## Conventions

- Source files are listed explicitly in each `CMakeLists.txt`, for libraries and tests. A test file that is not listed is silently not built.
- The sources in `src/main/utest/` other than `utest-main.cpp` are not compiled, nor is `lib-craps/utest/CrapsGameTest.cpp`. The live tests are in each library's `utest/`.
- Use `Gen::Money` (exact cents) for money, never floating point.
- Expected failures use `Gen::ErrorPass`: returned in `std::expected<T, ErrorPass>` in the engine, or filled in by reference with a `ReturnCode` in the managers. Add context with `EP_TRACE`.
- Class documentation is a Doxygen block after the class in the header, not above it.
- Player-visible changes go in `etc/changelog.md` under `## Unreleased`, written for players. User-facing features are also described in `docs/src/user-guide/`, and design changes in `docs/src/design-doc/`.

## Workflow

Work in small steps. For each one: compile cleanly, pass the unit tests, then hand it to the owner to play the game before going on. Update the docs and changelog with each feature, not afterwards.

## CI and releases

Every push runs the shared build, as four jobs at the same time: debug and prod, each with tests, coverage, and static analysis with docs. Keywords in the commit message skip parts, such as `[skip-all]`, `[skip-docs]`, `[skip-analysis]` or `[skip-coverage]` (full list in `.github/workflows/shared-build.yml`).

Releases are started by hand from the Release workflow; see `etc/ReleaseHowTo.md`. The release writes `version`, so do not edit it by hand. Do not use `make -n` on release targets: lines containing `$(MAKE)` still run.
