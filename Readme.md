<!---
Comments here if needed.
-->

<h1 align="center">Royal Craps</h1>

<p align="center">
  <img src="docs/src/images/pub/logo1-256x256.png"
       alt="Royal Craps logo"
       width="300">
</p>

<p align="center">
  <b>Play real casino craps in your terminal.</b><br>
  Full table, real rules, real odds, and a few friends at the rail.
</p>

---

[![Build](https://img.shields.io/github/actions/workflow/status/kingsolomon1954/craps/build.yml)](https://github.com/kingsolomon1954/craps/actions/workflows/build.yml)
[![Version](https://img.shields.io/github/v/release/kingsolomon1954/craps)](https://github.com/kingsolomon1954/craps/releases)
[![Coverage](https://img.shields.io/badge/dynamic/yaml?url=https%3A%2F%2Fkingsolomon1954.github.io%2Fcraps%2Flatest%2Fcode-coverage%2Fhtml%2Fcode-coverage-badge.yml&query=badge.coverage-percent&suffix=%25&label=coverage)](https://kingsolomon1954.github.io/craps/latest/code-coverage/html/index.html)
[![Analysis](https://img.shields.io/badge/dynamic/yaml?url=https%3A%2F%2Fkingsolomon1954.github.io%2Fcraps%2Flatest%2Fstatic-analysis%2Freport%2Fstatic-analysis-badge.yml&query=badge.error-count&suffix=%20issues&label=analysis)](https://kingsolomon1954.github.io/craps/latest/static-analysis/report/index.html)

## What is Royal Craps?
Royal Craps is a craps game for the Linux terminal. It plays the game the
way a casino table does: the full layout, the real payouts, the house
commission on buy bets, and table limits with the odds you would find on
the Las Vegas Strip. Pull up to the table, shoot the dice, and watch your
bankroll rise and fall roll by roll.

It is for people who want to learn craps without risking a dollar, for
players who want to try a betting system and see how it really does over
thousands of rolls, and for anyone who likes the sound of the dice.

## Game Features

**The Table**
- The complete layout: Pass and Don't Pass, Come and Don't Come, Odds,
  Place, Buy, Lay, Field, Hardways, and the one-roll Proposition bets
- Choose between tables, such as the Las Vegas Strip and a High Roller
  table with higher limits and odds
- Animated dice, with a speed you can change, and a running history of
  rolls in the format you prefer

**Play Your Way**
- Up to five computer buddy players share the table with you. Each bets in
  its own style. You roll the dice for the buddies, or turn on automatic
  buddy rolls and let a buddy shooter roll after a countdown that you can
  hurry with a keystroke
- A message area that keeps up a running commentary on bets, wins and
  losses, new shooters and records
- Keep several players, each with a bankroll and a history of their own
- Quick Bets: a whole set of bets in one keystroke
- Automatic Odds: take or lay your odds behind line bets for you
- Bet Flags: mark bets to stay up, come down, or work only on the next roll
- Undo your bets while betting is open
- Progressive bets: thirteen small bets that pay more as a streak builds,
  such as points made in a row or hits on a number, with a window that
  tracks every tier as it is reached

**Know How You Are Doing**
- Win and loss records for the current session and across all sessions,
  with milestones announced as they happen
- Statistics for the player, the table, and the dice
- Your players and tables are saved between sessions

**Under the Hood**
- A terminal interface built with ncurses (a graphical interface is planned)
- Written in C++20, with unit tests and documentation built with the code

## Screen Shot - One Player View
<p align="center">
  <img src="docs/src/images/pub/SampleScreenShot1.png" alt="Screen Shot 1">
</p>

## Screen Shot - Table Statistics Dice
<p align="center">
  <img src="docs/src/images/pub/SampleScreenShot2.png" alt="Screen Shot 2">
</p>

## Screen Shot - Table Statistics Bets
<p align="center">
  <img src="docs/src/images/pub/SampleScreenShot3.png" alt="Screen Shot 3">
</p>

## Game Play
![Royal Craps in play](docs/src/images/pub/royalcraps1.gif)

## Installation
Royal Craps runs on any 64-bit x86 Linux with a UTF-8 terminal at least 100
columns wide and 41 rows high. It is one static program and needs nothing
else installed.

1. Download `RoyalCraps-X.Y.Z-linux-x86_64.tar.gz` and `SHA256SUMS` from the
   [latest release](https://github.com/kingsolomon1954/craps/releases/latest).
2. Check the download, unpack it, and play:

   ```bash
   sha256sum --check --ignore-missing SHA256SUMS
   tar xzf RoyalCraps-X.Y.Z-linux-x86_64.tar.gz
   cd RoyalCraps-X.Y.Z
   ./bin/royalcraps
   ```

   Nothing has to be installed. The game runs from the unpacked folder.

3. To put the game on your path instead, run `./install.sh` in the unpacked
   folder. It installs under `/usr/local` when run as root and under
   `~/.local` otherwise, and `./install.sh --prefix DIR` chooses another
   place. `./uninstall.sh` removes what it installed.

Your players, tables, settings and the state of your last game are kept in
`~/.config/royalcraps`, `~/.local/share/royalcraps` and
`~/.local/state/royalcraps`. The game creates them the first time it runs,
and neither installing nor uninstalling touches them.

To check that GitHub built the download from this repository:

```bash
gh attestation verify RoyalCraps-X.Y.Z-linux-x86_64.tar.gz --repo kingsolomon1954/craps
```

Royal Craps is released under the MIT License (see `etc/License`).

## Published Documentation (GitHub Pages)
[All versions](https://kingsolomon1954.github.io/craps/) are listed on the site's front page.

- [Documentation Top](https://kingsolomon1954.github.io/craps/latest/index.html)
- [User Guide](https://kingsolomon1954.github.io/craps/latest/user-guide/user-guide.html)
- [Design Doc](https://kingsolomon1954.github.io/craps/latest/design-doc/design-doc.html)
- [Doxygen API](https://kingsolomon1954.github.io/craps/latest/doxygen/html/index.html)
- [Static Analysis](https://kingsolomon1954.github.io/craps/latest/static-analysis/report/index.html)
- [Code Coverage](https://kingsolomon1954.github.io/craps/latest/code-coverage/html/index.html)
- [Licenses](https://kingsolomon1954.github.io/craps/latest/licenses/licenses.html)

## Building
The build runs in a Podman or Docker container, so you need only
`make` and a container engine on your machine.

```bash
make              # debug build
make prod         # optimized build
make unit-test-debug
```
See the header of the top-level `Makefile` for more.

## Development
- Project setup from KingSolomon1954/cpp-bootstrap
- GNU Makefile
- Podman or Docker
- C++, CMake, Conan, ncurses
