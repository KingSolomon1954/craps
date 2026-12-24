Statistics Purpose
^^^^^^^^^^^^^^^^^^

The game collects a great deal about dice, bets, money and sessions, for each
table and for each player. The Statistics screens are where the player reads
all of it. Every statistic that is collected has a place on one of these
screens, so nothing is kept that cannot be seen.

The screens are read only. They never change the game. LastRollStats, the
short summary of the previous roll, is not a statistic to browse. It feeds
the Message Area and is not shown here.

Statistics Behavior
^^^^^^^^^^^^^^^^^^^

* Pressing ``S`` on the table screen opens Statistics. ``Esc`` backs out one
  level, and from the first level returns to the table.
* The first level offers two branches: **Table** and **Player**.
* Each branch opens a **subject picker**. The Table picker lists every known
  table. The Player picker lists every known player and buddy, whether or not
  they are seated. Those at the table now are highlighted. The table or
  player in play when ``S`` was pressed starts selected.
* Choosing a subject opens its first screen. Each screen is a full screen
  display. It covers the terminal down to the rule above the WindowNavBar,
  which stays in view. The WindowNavBar shows the keys of the statistics
  screen to the left of its divider, and Help and Quit to the right, as on
  the table screen. Help and Quit work from any statistics screen.
* A line of tabs under the title names the screens, with the current one
  highlighted. The labels are short: Overview, Dice, Streaks, Repeaters,
  Line Bets, Props/Hard, Bets, Prog, Bank and History. A player has no
  Dice, Streaks or History screens, and its Progressive tab is spelled out.
* ``Left`` and ``Right`` move to the previous and next screen of the subject.
  The screen's name and position, such as ``Dice (screen 2 of 10)``, are
  shown at the top of the screen.
* ``Tab`` switches between **Session** and **All-Time**. The choice stays
  while moving between screens and subjects. The session view reads the
  statistics of the current session. The all-time view reads the saved
  all-time statistics, which do not include the current session until it
  ends.
* ``Up``, ``Down``, ``PgUp`` and ``PgDn`` scroll a list that does not fit,
  which is the session history on Bank And Sessions. They do nothing on a
  screen that fits. Changing screen, subject or Session and All-Time starts
  the list at the top.
* ``n`` and ``p`` change the subject without leaving the screen. On a
  player's Bets screen, ``n`` shows the next player's Bets screen. The order
  is that of the picker. The order wraps at either end. The title always
  names the current subject.
* A statistic with nothing recorded shows a dash, not zero, so that "never
  happened" is not confused with "happened zero times".
* Statistics are read from the Controller when a screen opens and when the
  screen, view or subject changes. They do not change under the player's
  eyes, because the game is paused while Statistics are showing.
* **The game is paused.** While a statistics screen is showing, keys go only
  to that screen, so nothing can be bet or rolled. Anything the game does on
  its own, such as buddy betting, automatic rolls or a roll timer, waits
  until the screen is closed. Statistics cannot be opened while the dice
  are in the air. A message in the Message Area says to wait until they
  have landed.

Statistics Screens For A Table
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 18 82

   * - Screen
     - Contents
   * - Overview
     - Rolls, shooters, seven-outs, average rolls per hand, points
       established and points made, and points made per hand and bets
       decided per roll. Come out outcomes: naturals (7, 11), craps (2, 3,
       12) and points. Money taken in and paid out by the table and what the
       table kept, the table's hold as a share of what was wagered, and the
       average bet, win and loss. Biggest single bet, win and loss.
   * - Dice
     - Count of each number 2 through 12 as a horizontal bar graph, with
       the actual share of rolls and the share expected from fair dice, and
       the total number of rolls in the graph's title. A second graph beside
       it for rolls made while a point was on. Under the graphs, on the
       left, the hard ways: for 4, 6, 8 and 10 how often the number came
       hard, how often the easy way ended it, how often a seven ended it,
       the win rate of a hardway bet and the rate to be expected. On the
       right, the dice probabilities: the number of ways to roll each total
       and the chance as a fraction of 36.
   * - Streaks
     - On the left, a row for each number 2 through 12: the most times it
       came in a row, and the longest drought, which is the most rolls in a
       row without it. For 7 the drought is the longest stretch with no
       seven. The session view also shows the streak in progress next to
       each record. On the right: the most rolls by one shooter, most
       points made by one shooter, most point rolls in a row, longest runs
       of pass line wins and losses, field wins and losses, hardway wins
       for each number, and come out rolls: naturals, craps and each of 2,
       3, 7, 11 and 12 in a row. The streaks of the Come, Don't Pass and
       Don't Come bets belong to the Line Bets screen.
   * - Repeaters
     - Two blocks. Point repeaters cover every number but seven, and any 7
       ends the run. Place repeaters cover the point numbers, count only
       the rolls made while a point is on, and a seven out ends the run.
       A row is one number. Its columns are how many runs ended with 1 to
       9 hits and with 10 or more, then the total runs, the average hits
       per run and the most in one run. The place block adds a column for
       runs that ended with no hits, and the point block has none. A note
       under the blocks says what the counts mean.
   * - Line Bets
     - Four blocks in two rows: Pass Line beside Don't Pass, then Come beside
       Don't Come. Each block has a row for the come out and for each point
       number, and a total. The columns are wins, losses, win percent, and
       the most wins and the most losses in a row. These are what each bet
       would have done had it been made every time, whether or not anyone
       bet. A 12 on the come out is a push for the don't side and is not
       counted. A note under the blocks says so.
   * - Proposition And Hardways
     - Two blocks. Hard Ways has a row for 4, 6, 8 and 10 and a total: wins,
       losses, win percent, the most wins in a row, and the losses to the
       easy way and to a seven. One Roll Bets has a row each for Field, Any
       Craps, Any Seven, Any 7 or 11, C & E, Horn and World: wins, losses
       and win percent, with the most wins and losses in a row for the
       Field, and a list of the rolls that win the bet. These are what each
       bet would have done had it been made every time, whether or not
       anyone bet. A note under the blocks says so.
   * - Bets
     - A ledger with a row for every kind of bet: Pass Line, Come, Don't
       Pass, Don't Come, Place, Buy, Lay, Hardway, Field, Any Craps, Any
       Seven, Any 7 or 11, C & E, Horn and World. The columns are bets
       decided, won, lost, win percent, money wagered, net result, the part
       of the net that came from odds, and the average rolls a bet stayed
       up, for all decided bets, for the winners and for the losers. A
       last row totals all bets. Below the ledger, the biggest bet,
       win, loss and bet that stayed up, and the most bets and money on the
       table, won, lost and kept in one roll. The kinds of bet fit on one
       screen, so nothing scrolls. The table's ledger counts the bets of every
       player at it.
   * - Bank And Sessions
     - The table's bank. The top shows the starting bank from when the
       table was created, the bank at the start of this session, the bank
       now and the change since install, or this session in the Session
       view. Then deposits, withdrawals and refills with their amounts. The
       Session view adds what the table kept this session and the result
       percent, which is that as a percent of the intake, and points to the
       All-Time view for the rest. The All-Time view adds the sessions with
       the most deposited and withdrawn, with dates, then a Sessions block:
       sessions played, longest session, first session, the result percent
       over all sessions, the best and worst session with their dates, and
       the averages per session of bets, amount wagered, bets won and lost,
       intake, payout and balance. Below that is the session history,
       newest first: date, duration, bets, intake, payout, balance, result
       percent and players. The balance is what the table kept, intake less
       payout, and the result percent is the balance as a percent of the
       intake. The best and worst sessions are kept for every session ever
       played, not only the ones in the list. The list shows as many
       sessions as the lines left allow, 9 or so. ``Up`` and ``Down``
       scroll it one session, ``PgUp`` and ``PgDn`` ten, and the heading
       says which sessions are showing. The starting bank is a dash for a
       bank saved before it was kept.

   * - Roll History
     - The last 120 rolls of the table in play, newest first, in a grid that
       reads down a column and then across to the next. Each roll shows
       its total and dice, such as ``7(3,4)``, in the colors the table
       screen's roll history uses: seven out, pass line win and point set.
       A legend names the colors and a line says which way to read the
       grid. Beside it, a summary of the rolls shown: seven-outs, pass line
       wins, points set, and the most and least rolled numbers. Below the
       grid, the distribution of just these rolls against fair dice: count,
       actual share, expected share, the deviation in percentage points, a
       bar, and how many rolls ago each number last came. A last line says
       whether the deviation is normal variation or unusual for fair dice,
       by a chi-square test against the 95% limit, and says there are too
       few rolls to judge when there are fewer than 30. The roll log is
       kept in memory for the current session only. The All-Time view and
       a table not in play show a note saying so.

Statistics Screens For A Player
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A player's dice are the table's dice, so a player has no Dice or Streaks
screens. A player's own bets and money have the same shape as a table's.

.. list-table::
   :header-rows: 1
   :widths: 18 82

   * - Screen
     - Contents
   * - Overview
     - Net winnings, bets made, win rate, amount wagered, biggest single win,
       loss and bet, the average bet, win and loss, the return on what was
       wagered, and sessions played.
   * - Line Bets
     - The player's Pass, Come, Don't Pass and Don't Come results by point,
       in the table's layout. The columns are wins, losses, win percent, the
       net money won or lost, and the part of the net that came from odds.
       A dash stands for no bets decided.
   * - Proposition And Hardways
     - The player's hardway and one roll bets in the table's layout. The
       columns are wins, losses, win percent, the money wagered and the net
       won or lost. A hardway row also has the losses to the easy way and to
       a seven.
   * - Bets
     - The ledger, the same layout and totals as the table's, for this
       player's bets only.
   * - Repeaters
     - Three blocks laid out as the table's: Pass Line And Come (any 7
       ends the run), Place Bets and Buy Bets (a seven out ends the run),
       counting only what this player took part in. Place and Buy have a
       column for a bet that lost before it won. Each block has a row for
       each point number.
   * - Bank And Sessions
     - The player's bank and session history, laid out as the table's. A
       player's bank takes in what comes back from the table and pays out the
       bets placed, so the balance is what the player kept, intake less
       payout, the same sum as the table's. The result percent is the balance
       as a percent of the payout, which is the money bet. A session
       summary records how many players were at the table, not its name.

Statistics Presentation
^^^^^^^^^^^^^^^^^^^^^^^

* Bar graphs are horizontal and use block characters. One row per number,
  the number at left, the bar, then count and percent at right. The longest
  bar is scaled to the room available, so a graph looks the same on any
  terminal at least 100 columns wide.
* Everything else is a table of aligned columns with a title line, a rule
  under the column heads, and money right aligned. Money won is green, money
  lost is red and a record is highlighted, using the same colors as the
  Message Area.
* A line that is wider than the screen is never wrapped. The screen is
  designed so this cannot happen at 100 columns.

Statistics Coverage
^^^^^^^^^^^^^^^^^^^

Every collected statistic belongs to a screen, according to this table.

.. list-table::
   :header-rows: 1
   :widths: 40 30 30

   * - Statistic
     - Collected for
     - Screen
   * - Number counts, point-phase counts
     - Table
     - Dice
   * - Rolls, shooters, seven-outs, come out outcomes, points
     - Table
     - Overview
   * - Longest streaks, droughts, points per hand, pass line runs
     - Table
     - Streaks
   * - Repeaters, point and place
     - Table, Player
     - Repeaters
   * - Pass, Come, Don't Pass, Don't Come by point
     - Table, Player
     - Line Bets
   * - Hardway wins and losses, field wins and losses
     - Table, Player
     - Proposition And Hardways
   * - Per bet type outcomes, totals, maximums, per-roll maximums,
       odds amounts, average distance
     - Table, Player
     - Bets
   * - Repeaters, buy
     - Player
     - Repeaters
   * - Bank statistics
     - Table, Player
     - Bank And Sessions
   * - Session history
     - Table, Player
     - Bank And Sessions

Statistics Participants
^^^^^^^^^^^^^^^^^^^^^^^

The statistics already exist in the Model. What is new is a way to read them
for any table or player, and the screens that show them.

* ``Ctrl::TableStatsSnapshot`` and ``Ctrl::PlayerStatsSnapshot`` are copies of
  a subject's statistics: the session and the all-time statistics and the bank
  statistics of each. A snapshot also says whether it was read from a file.
* ``CrapsReaders::readTableStatsSnapshot()`` and
  ``readPlayerStatsSnapshot()`` make a snapshot. A table or player that is in
  play is copied from memory. Any other is read from its file into an object
  that is thrown away, so nothing is loaded into the game and nothing is
  changed. Such a subject has no session statistics, because it took no part
  in this session. Its session view says so, and the all-time view shows
  what the file holds.
* ``StatsMenu`` (``MenuStats``), the first level and the subject pickers.
* ``ScreenStats``, a full screen with the title, the tabs and the key
  handling. It reads a snapshot when it opens and when the subject changes,
  not on each draw, because the game is paused and the statistics cannot
  change.
* The table's ``RollRecorder``, its memory of recent rolls with the flags
  that give them their colors, is the source of the Roll History screen. The
  screen reads it through ``ShownRolls``, so it never shows a roll before
  the dice have landed. It is not part of a snapshot because it is not
  saved.
* ``StatsNavigator``, which keeps the subject, the screen and Session or
  All-Time. It has no ncurses.
* ``StatsReports`` builds the lines of each screen from a snapshot, as
  ``StatsLines``: headings, notes, and pairs of a label and a value, one or
  two to a line. ``StatsFormat`` makes the text of the numbers: counts with
  commas, money, percents, and the dash for nothing recorded. Neither uses
  ncurses, so the numbers on the screens are unit tested.
* ``ScreenStats`` draws the lines, with a row of dots between a label and its
  value and the value right aligned. A screen that has not been built yet
  says so.
* ``BarGraph``, a small helper that draws a horizontal bar graph, arrives with
  the Dice screen.

Statistics Future Work
^^^^^^^^^^^^^^^^^^^^^^

* A compare screen, to set two players, or two tables, side by side.
* Showing statistics for the roll history in progress.
* Saving a screen to a text file.
