# Changelog

All notable changes to Royal Craps are listed here, newest first, written
for people who play it. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the version
numbers follow [Semantic Versioning](https://semver.org/).

Add entries under "Unreleased" as work goes in. A release moves them under
its own version and date. A pre-release (for example 1.0.0-rc.1) publishes
the Unreleased text as its notes and leaves this file alone.

## Unreleased

### Changed
- The game remembers your Buddy Rolls settings when you quit, such as whether
  the buddies roll by themselves. Before, a change lasted for one game.
- Updated the compiler and libraries the game is built with. No change to
  how it plays.
- Clearer wording when a Come, Don't Come or Don't Pass bet is not allowed
  because of the point, also when it is part of a QuickBet.

### Fixed
- In rare cases the game started without working timers, which the dice
  animation and the countdown to a buddy's roll need, and it could hang when
  you quit.
- Undo after taking down odds now also puts back their flag, such as
  Not-Working. It was lost before.
- Typing `max` as an AutoOdds setting now sets the most the table allows. It
  cleared the setting instead.
- The bet screen now shows the right house edge for C & E (11.11%), Horn
  (12.5%), and the Field at tables that pay 3 to 1 on 12 (2.78%), and the
  right expected win rate for the hard 6 and 8 (9.1%) and for a Pass Line,
  Don't Pass, Come or Don't Come bet that has its number. What the bets pay has not changed.
- A new game's Las Vegas Strip table starts with empty all-time statistics. It
  came with 88 rolls already in them. Tables you have played at keep theirs.

### Removed
- The `--con` and `--gui` options and the `ROYALCRAPS_VIEW_TYPE` environment
  variable. They were for choosing a graphical version, which will be a
  program of its own.

## 1.1.0 (2026-12-25)

### Added
- Progressive bets: thirteen small bets that pay more as a streak builds,
  the Runs and the Ratchets. Place them from the Betting menu, watch them in
  the new Progressive Bets window (View menu), and see how many a player
  has in the player area. They work with Undo, Last Fill and QuickBets.
- Buddies can place progressive bets from their plans.
- Buddy strategies can bet only some of the time in a fixed pattern (a rule's
  `cycle`, such as 3 come outs of every 5), and can sit out some point cycles
  after losing their Pass Line or Don't Pass bet several times in a row (a
  strategy's `sitOut`). The Message Area says when a buddy sits out and
  when it returns.
  Arthur and Paige now use them.
- Deep Point History (View menu, `t`): the point, span and result of the last
  20 point cycles, colored as the point winner and the seven out.
- The message area names each progressive tier a bet reaches.
- A Progressive page in the table and player statistics, and a Progressive
  row in the Bets ledger. The table's Bank/Sessions tab is now just Bank to
  make room.
- The Props/Hard statistics page shows the most wins and losses in a row for
  every one roll bet, not only the Field. Runs start counting from this
  version, so older saved statistics show a dash until the runs build up.

## 1.0.0 (2026-12-18)

### Added
- First release of Royal Craps, a craps game for the Linux terminal.
- The complete casino layout: Pass and Don't Pass, Come and Don't Come,
  Odds, Place, Buy, Lay, Field, Hardways and the one-roll Proposition bets,
  with real payouts and the house commission on buy bets.
- Two tables, the Las Vegas Strip and a High Roller table.
- Up to five computer buddy players who bet in their own styles and roll
  the dice when they are the shooter.
- Quick Bets, Automatic Odds, Bet Flags and Undo.
- Several players, each with a bankroll and history of their own, saved
  between sessions.
- Records and milestones for the session and across sessions, and
  statistics for the player, the table and the dice.
