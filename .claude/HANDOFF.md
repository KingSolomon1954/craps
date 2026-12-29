# Handoff: GUI work, laptop to desktop

Written 2026-12-29 on the laptop, for Claude Code on the desktop. This file is
temporary: delete it before `d5-gui-startup` merges to `int-gui`.

Read `CLAUDE.md` first, then this file, then the three GUI design files in
`docs/src/design-doc/view/`: `GuiOverview.inc`, `GuiTable.inc` and
`GuiAnimation.inc`. The mockups are `docs/src/images/pub/Gui*Mockup.svg`.

## Where we are

The goal is a graphical edition of Royal Craps (SFML 3, 2D, released as a
tarball), while `main` can still deliver the static console release.

Branch `d5-gui-startup`, from `int-gui`, has two code commits:

- `baab5dcc` Separate the console interface from GameMain. Each program's
  `main()` hands `GameMain` a `Ctrl::View`. `--con`, `--gui` and
  `ROYALCRAPS_VIEW_TYPE` are gone.
- `c6afb75c` Build the console program, the GUI program, or both. `UI=cui|gui|both`
  replaced `GUI=0|1`; the default is `both`. Adds `royalcraps-gui`, which
  starts the real game but shows only an empty dark green window
  (`src/lib-gui/src/core/GuiThread.cpp`). Closing the window quits.

All 583 unit tests passed on the laptop, the scripted console run was fine, and
the docs built. Howie has run both programs and says they work. CI has not
checked these commits: the branch was pushed with `[skip-all]`. The next push
without a skip keyword will be their first CI run.

## Next

At the end of the last session Claude proposed the steps below and asked
whether to start on the first. The branch is now pushed, but Howie has not said
to start, so confirm first.

1. **The empty table** in the GUI window: rail, felt with gradients, bet boxes
   and lettering, scaling with the window. It needs a font: bring Howie a few
   candidates whose licenses allow shipping them.
2. **The real game on it:** table name, limits, players, balances and point.
   No betting yet.
3. **An early AppImage**, to find packaging problems while they are easy to fix.
   Tried and dropped: the plan is now a tarball, see `etc/ReleaseProcessSpec.md`
   section 15.1.

After d5: clickable bets and chips, then hands and dice.

## Setting up the desktop

- `git fetch && git switch d5-gui-startup`
- If the desktop has a `gcc16-tools` container from before the SFML work, it
  must be replaced, because the image changed: `podman rm -f gcc16-tools`,
  then `make`. Check with Howie before removing it.
- `_build` and `_run` are not in git. The laptop's scratch players and default
  build settings do not come across.
- Targets to run either program are in `src/snippets/Makefile`, for example
  `make -C src/snippets run-royalcraps-gui`. The GUI needs `DISPLAY`.
- Do not run both programs at once. They save the same player files and nothing
  prevents it yet.

## Working agreements

Claude's memory does not sync between machines. These were in the laptop's
memory or conversation; save the lasting ones to the desktop's memory.

- Developer branches are named `d<n>-words-with-dashes`, n cycling 1 to 9. GUI
  branches come off `int-gui` and merge back there, not to `main`. `d6` is next.
- Howie has been approving commits and pushes explicitly, one at a time, and
  does the merges.
- The repo is public.

## Decisions that are easy to miss

The design files are the full record. These are the points most likely to matter
soon, or that are not obvious from the code:

- The console program keeps the name `royalcraps` until the GUI's first release.
  Then the GUI becomes `royalcraps` and the console `royalcraps-term`.
  `Gbl::appNameExec` names both the program and its directories, and has to be
  split at that point.
- The GUI draws only from a copy of the table made on the event thread, never
  from the model, so no window gives away a roll before the dice land.
- Colors: gold and white text, royal blue felt for Las Vegas, deep green outside
  the grid and no brown. Red is only for window titles and the roll button. The
  progressive strip's title is blue and lights up on hover.
- Color gradients go everywhere, including the progressive window and full
  screen pages. SFML text is one color, so gradient gold lettering needs a small
  shader. SFML shades shapes per vertex.
- The croupier and hand animation times (6/4/2 s and 3/2/1 s) are Claude's first
  guesses, to be adjusted once they can be played.

Still open: fonts, artwork and sounds, a stickman's stick that gathers the dice
(a maybe), and how much of the console's roll-holding code the GUI can share.
Howie may want more embellishments later.

## Traps

- Sphinx runs with `--fail-on-warning`, and section titles must be unique across
  the design document.
- Change the mockups through `docs/src/images/src/GuiTableMockup.py`, not by
  editing the SVG files.
- The progressive bet entries in `etc/Enhancements.md` are out of date. All
  thirteen are implemented.
