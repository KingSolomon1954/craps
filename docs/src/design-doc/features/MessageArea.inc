Message Area Purpose
^^^^^^^^^^^^^^^^^^^^

The Message Area is the player's running commentary on the game. It tells
the player, in short colored lines, what just happened that is worth
knowing: who made a bet and for how much, that a QuickBets list was saved,
what a buddy did, that the shooter came out or sevened out, that a record
was broken. It is the one place on the table screen where the story of the
session can be read back.

It is **not** for errors, which go to the error dialog and the log, and it is
**not** a log. There is no severity and nothing is written to a file. The
messages are not kept between runs.

Message Area Behavior
^^^^^^^^^^^^^^^^^^^^^

* The area works like a terminal window. The newest message is on the
  bottom row and older ones are above it. A ``>`` in the blank column at the
  left of the bottom row marks the newest message. It is not part of any
  message. While the player has scrolled back, the bottom row is not the
  newest, so the ``>`` is not shown. Until the area fills, the messages sit
  at the bottom with blank space above.
* Most messages fit on one line. A longer message continues on following
  lines, indented two spaces, and is never cut off.
* The area keeps the last 200 messages. Older ones are dropped.
* Parts of a message are colored. A player's name has the player's color,
  money won is green, money lost is red, a bet name is cyan, and a point or
  other thing to notice is yellow. Plain text takes the color of the
  message's category: table news is yellow, feedback is cyan, records are
  bold green, and bets and buddy news are the normal color.
* An arrow at the top right means older messages are above the view, and an
  arrow at the bottom right means newer ones are below.
* **Scrolling.** ``Up`` moves back toward older messages and ``Down`` toward newer
  ones, one line at a time. ``PgUp`` and ``PgDn`` move a screenful.
  ``Home`` jumps to the oldest message and ``End`` returns to the newest. The keys work on the table screen while no menu or
  dialog is open, including while the dice are rolling.
* When the player has scrolled back, a new message does not move the lines
  being read. ``End`` shows it.

Message Area Participants
^^^^^^^^^^^^^^^^^^^^^^^^^

* ``Ctrl::GameMessage`` is one message: a category and a list of styled
  segments. It is plain data in ``lib-controller`` so any View can use it.
* ``Ctrl::UslGameMessage`` carries a ``GameMessage`` from the Controller to
  the View, for things only the Controller knows.
* ``MessageLog`` (``lib-cui``) keeps the messages, wraps them and tracks the
  scroll position. It has no ncurses code and is unit tested.
* ``WindowMessageArea`` (``lib-cui``) draws the log and handles the scroll
  keys.
* ``GameNarrator`` (``lib-cui``) decides what is worth saying about each
  event. See :ref:`Message Area Contents`.
* The Model knows nothing about messages.

Message Area API
^^^^^^^^^^^^^^^^

A message is built from segments, each with a style:

.. code-block:: c++

   Ctrl::GameMessage(Ctrl::MessageCategory::Bet)
       .player(playerId, "Alice")      // in Alice's color
       .plain(" bets ")
       .win("$25")                     // green
       .plain(" on ")
       .info("Pass Line");             // cyan

**Categories:** ``Bet``, ``Feedback``, ``Buddy``, ``Table``, ``Milestone``.

**Styles:** ``Plain``, ``Bold``, ``Player``, ``Win``, ``Lose``, ``Info``,
``Highlight``. A View chooses the actual colors or fonts.

**From the CUI** (on the CUI thread, such as in an ``Operation`` or in
``WorkOrderDispatcher``):

.. code-block:: c++

   WindowMessageArea::instance().post(message);
   SurfaceManager::instance().draw();       // post() does not redraw

**From the Controller:** build the message, put it in a ``UslGameMessage``
and publish it. ``CuiReceiver`` queues it for the CUI thread and
``WorkOrderDispatcher`` posts it and redraws.

Like every other unsolicited event, a ``UslGameMessage`` is held while the
dice are animating and released when they land. A message about a roll
therefore does not spoil the roll. See :ref:`Roll Animation Synchronization`.

Message Area Contents
^^^^^^^^^^^^^^^^^^^^^

``GameNarrator`` (``lib-cui``) turns events into messages. It has no
ncurses code and is unit tested with a fake roster and a list in place of the
Message Area. ``WorkOrderDispatcher`` calls it as each event is released.

.. list-table::
   :header-rows: 1
   :widths: 40 35 25

   * - Message
     - Event
     - Category
   * - *Alice bets $25 on PassLine*, with odds if any
     - ``UslBetMade``
     - Bet (Buddy for a buddy)
   * - *Alice changed Place 6 to $18*, or *Alice put $30 odds on DontPass 6*
     - ``UslBetChanged``
     - Bet or Buddy
   * - *Alice took down Place 6* (the player removed it), or *Alice's Any711 bet is gone* (the table took it)
     - ``UslBetRemoved``
     - Bet or Buddy
   * - *Alice won $30, lost $10, $25 returned, bets off*
     - ``UslBetResolved``, ``UslPlayerLastRollStatsChanged``
     - Bet or Buddy
   * - *Point is 6*, *Seven out*, *Pass line wins*
     - ``UslPointEstablished``, ``UslSevenOut``, ``UslPassLineWinner``
     - Table
   * - *Bob is the new shooter*
     - ``UslNewShooter``
     - Table
   * - *Now at table X*
     - ``UslTableSwitched``
     - Table
   * - *Now playing as Dave*
     - ``UslUserPlayerSwitched``
     - Feedback
   * - *AutoOdds: 2 placed, 1 not placed*
     - ``UslAutoOddsApplied``
     - Feedback

Feedback for what the player did comes from the ``Operation`` that did it,
with ``Operation::say()``, which posts the message and redraws:

.. list-table::
   :header-rows: 1
   :widths: 55 45

   * - Message
     - Operation
   * - *QuickBets "Fast Start": 3 placed, 1 skipped*
     - Apply QuickBets
   * - *Saved ... to QuickBets*, *Renamed ...*, *Removed ... from ...*
     - Save to QuickBets, Manage QuickBets
   * - *Set ... to ...* for bet flags
     - Bet Flags
   * - *AutoOdds is on.*, *AutoOdds cleared.*
     - AutoOdds
   * - *Animation speed: Fast*, *Roll history format: 7,8,6*, *Buddies on table
       switch: Stay*
     - Settings
   * - *Created player Dave*, *Deleted player Dave*, *Alice is now named Al*
     - Player management
   * - *John joined the table*, *John left the table*
     - Buddy Joins, Buddy Leaves

Making, removing and undoing a bet are not repeated here: the bet events
already produce their messages.

**Records.** The Model reports streaks that beat a record in
``UslRecordBroken``. ``Craps::RecordWatch`` finds them after each roll by
comparing the session's longest-streak counters with the session's earlier
best and with the all-time stats, which do not change during a session.
Each streak is reported once when it first beats a record and reaches a
minimum length, so ordinary streaks stay quiet. When a reported streak ends,
it is reported again only if it grew since the first report. A streak first
reported as a session best is reported again if it goes on to beat the
all-time record. With no all-time history yet, only session bests are
reported. The narrator holds these with the roll and posts them last.

.. list-table::
   :header-rows: 1
   :widths: 40 20 40

   * - Streak
     - Minimum
     - Message
   * - Same number in a row
     - 3
     - *7 has rolled 4 times in a row - new session best*
   * - Rolls by one shooter
     - 10
     - *Paige's hand is at 10 rolls - new session best*
   * - Hardway wins in a row
     - 3
     - *Hard 6 has won 3 times in a row - new session best*
   * - Rolls without a number
     - 25, more for 2, 3, 11 and 12
     - *No 7 in 25 rolls - new session best*
   * - Pass line wins or losses in a row
     - 5
     - *Pass line has won 5 in a row - new session best*
   * - Points made by one shooter
     - 3
     - *Paige has made 3 points this hand - new all-time record*

The hand that ends a seven-out counts the seven, so a hand reported at 10
rolls can end at 12.

The rolls themselves are not reported: the dice and the roll history show
them.

**Order within a roll.** The Model reports a roll in an order that does
not read well: bets removed, then each bet's result, then the point or
seven-out, then the new shooter. The narrator holds all of it from
``UslBettingClosed`` until ``UslBettingOpened`` and then reports in this
order: table state, bets the table took, one line per player, new shooter.
The messages are posted in that order, so the player reads the roll from
top to bottom.

**One line per player per roll.** ``UslBetResolved`` arrives once per bet.
The narrator adds up each player's winnings, losses and money returned from
bets that were off. A roll that changes nothing for a player says nothing
about that player.

**Seven-out.** A seven-out removes every bet, so the bets are not listed
one by one. Each player's line ends with the number of winning and losing
bets from ``UslPlayerLastRollStatsChanged``, such as
*YourMajesty won $25, lost $25, 1W,1L*.

**Taken down or gone.** While the dice are in play, a bet removed is one
the table took, so the message says the bet is gone. At any other time the
player removed it, so it says it was taken down.

**Odds.** The narrator remembers the odds on each bet. When odds
increase, the message gives the amount just put on, not the total.

**Buddies.** At most two buddies at the table, and each buddy bet gets its
own line. With three or more, buddy bets are counted and one line is posted
when betting closes, such as *Buddies bet: Alice 4, Tom 3, Sam 1*. The
user's own bets and those of other user players are always listed.

**Joins and leaves.** The Model announces a join for every player at
startup and at every table switch, so those events are not reported.
Messages about a buddy joining or leaving come from the user's own request
to the Controller.

Message Area Rules for Callers
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

* Post only from the CUI thread. A timer callback queues work for the CUI
  thread, as for any other window.
* Say one thing per message and keep it short. Put the who and the amount
  in segments, not in a long sentence.
* Do not post errors or diagnostics.
* Do not post what the player already sees change, such as the dice
  coming to rest, unless the message adds meaning.

Message Area Future Work
^^^^^^^^^^^^^^^^^^^^^^^^

* All-time records, such as the longest shooter roll ever, belong with the
  statistics. The API already supports them: a Milestone message is posted
  whenever the statistics code finds a record.
* A GUI will draw the same ``GameMessage`` data with its own look.
