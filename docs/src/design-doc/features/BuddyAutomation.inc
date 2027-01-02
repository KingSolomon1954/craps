Buddy Automation Purpose
^^^^^^^^^^^^^^^^^^^^^^^^

Buddies are the other players at the table. Without automation they sit and
watch: they have money, statistics and preferences, but they never bet, roll
or react. Buddy Automation makes them play, so the table feels like a table
with people at it, and so the table and player statistics hold more than one
player's worth of data.

The goals are:

* A buddy places bets of its own, in a style that suits the buddy.
* A buddy that is the shooter can roll the dice by itself, when the person
  turns that on.
* Play is paced so a person can follow it, and the person stays in control.
* A fresh install plays with no configuration at all.
* Everything a buddy does goes through the paths the user's bets use, so
  table rules, limits, funds checks, statistics and events behave the same.
* The decision logic is pure, so it is unit tested without a table or a
  screen.

These are not goals of the first release, and are not built:

* **Personality behavior**: sitting out a roll, eating, dice that leave the
  table, chat and flavor lines. This is saved for the GUI and will be a
  GUI-only feature.
* **Editing a strategy in the UI.** Strategies are hand-edited YAML in the
  player files, and the delivered buddies are the examples.
* **Automating the user player.** That is what QuickBets and AutoOdds are.
* **Strategies that read the roll history**, such as a hot table or due
  numbers.

Buddy Automation Vocabulary
^^^^^^^^^^^^^^^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - Term
     - Meaning
   * - Strategy
     - A buddy's whole betting behavior: plans, rules and limits. It is kept
       in the buddy's player file.
   * - Plan
     - A named list of bets, like a QuickBets entry, whose amounts may be in
       units.
   * - Rule
     - A trigger, optional conditions and an action. When the trigger fires
       and the conditions hold, the action runs.
   * - Trigger
     - The moment a rule is considered, such as the come out opening for
       bets.
   * - Condition
     - A test on the buddy or the table: a probability, a balance, who is
       shooting, or how many bets are up.
   * - Action
     - What a rule does: apply a plan, apply the buddy's AutoOdds, take the
       buddy's bets down, or nothing.
   * - Unit
     - An amount written as a multiple of the table's minimum for that bet,
       so one strategy plays sensibly at a $5 table and at a $25 table.
   * - Roll delay
     - The time a buddy shooter waits after the dice land before it rolls,
       plus a random jitter.

Buddy Automation Participants
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Controller classes. The Model has no changes.

* ``Strategy``, ``Rule``, ``UnitBet`` and ``StrategyLimits`` are plain data
  with YAML, held in ``PlayerPrefs``. They also parse and print the trigger
  and shooter names.
* ``BuddyContext`` is a snapshot of the game that the handler builds for
  one buddy: the point or none, who is shooting, the buddy's balance and
  session net, the bets up, the AutoOdds candidates, and a function that
  looks up the table's limits for a bet.
* ``BuddyBrain::decide()`` is pure. It returns a ``BuddyDecision``: the bets
  to place, whether to take bets down, whether the buddy stops, and
  sentences for the narrator. It reads and writes nothing in the game. This
  is the unit tested part.
* ``BuddyState`` is what one buddy remembers from one decision to the next:
  how many times each ``cycle`` rule has been considered, its run of losses
  and whether it is sitting out. ``BuddyRunner`` keeps one per buddy. It is
  not saved and is forgotten on a table switch.
* ``BuddyRng`` supplies the random numbers. It is separate from the dice, so
  how many buddies are at the table never changes a roll, and it can be
  seeded so a test or a game can be replayed.
* ``BuddyRunner``, owned by ``EventHandler``, is the thin part that touches
  the game. On a trigger it builds the context for each playing buddy, calls
  ``decide()``, and applies the result with ``BetExecutor``.
* ``AutoRoller`` owns the one roll timer. ``AutoRollClock`` is the small
  state machine inside it, given the time so that it is unit tested.
* ``ConfigManager::buddyRollSettings()`` reads the settings and
  ``BuddyRollSettings`` holds them with their allowed ranges.
* In the View, ``SurfaceManager`` sends the pause state and key activity,
  ``WindowAnimation`` shows the countdown, ``MenuControl`` and
  ``MenuConfigure`` hold the Buddies and Buddy Rolls entries, and
  ``GameNarrator`` words what the buddies do.

Everything but the timer's one publish runs on the event thread, so no lock
is needed on a buddy's preferences.

Buddy Automation Progressive Bets
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A plan may hold progressive bets. In the YAML such a bet has a
``progressive`` key with the kind in place of ``betName``, and ``pivot`` holds
its number if it takes one::

    - { progressive: PassLineRun, amount: 1u }
    - { progressive: PlaceRun, pivot: 6, amount: 10 }

A unit is the progressive wager minimum ($5 unless the table says otherwise),
and the amount is held to the maximum. ``BuddyContext::progressiveLimitsFor``
supplies the limits, which ``BuddyRunner`` reads from the table's progressive
rules. The decision carries the bet as a ``BetSpec`` with ``progressive`` set,
and ``BetExecutor`` places it as it does for the user. A bet the table refuses
(PassLine Run after the come-out, say) is skipped like any other.

Buddy Automation Betting
^^^^^^^^^^^^^^^^^^^^^^^^

**When a buddy acts.** Betting opens at the end of every roll with
``UslBettingOpened``. ``EventHandler`` runs the user's AutoOdds first and
then ``BuddyRunner::onBettingOpened()``. For each buddy at the table, in seat
order, whose strategy is playing, the runner builds the context, calls
``decide()``, takes bets down if asked, and applies the bets. A buddy that is
not at the table, or is watching, is skipped. The View holds a roll's events
until the dice have landed, so buddy bets show after the roll's results, in
order.

Betting opens with no event at the start of a game and when a buddy joins,
so ``beforeRoll()``, called from the roll request, lets any buddy that has not
had its turn in this betting round bet then.

.. list-table::
   :header-rows: 1
   :widths: 22 78

   * - Trigger
     - When
   * - ``ComeOut``
     - Betting opened, no point.
   * - ``PointOn``
     - Betting opened, a point is established.
   * - ``EveryRoll``
     - Betting opened, either.
   * - ``Joined``
     - Read from the file, but not used yet.

**What a buddy bets.** A rule's action names one of the buddy's plans,
applies its AutoOdds, takes its bets down, or does nothing. An amount is
dollars (``30``) or units (``5u``). A unit amount is the table's minimum for
that bet, times the number of units, rounded down to the bet's increment and
held to its maximum. An amount that comes out below the minimum is skipped,
never raised. There is no percent of balance form. A Place bet on the number
that is the point is skipped, as for plans. Everything else, including best
effort, set not add, and the checks of funds and limits, is done by
``BetExecutor`` and the table, as for the user.

A buddy has its own AutoOdds table in the format of the user's, and a rule
can apply it. The entry form ``max`` asks for the largest odds the table
allows for that bet and point, and is clamped by the same limit as any other
entry. The user's AutoOdds can use it too.

**Conditions.** All of a rule's conditions must hold:

* ``cycle``: a fixed pattern of bet turns and sit turns. See Intermittent
  Betting below.
* ``chance``: a percentage, 0 to 100, drawn once when the rule is considered.
  A chance of 0 or 100 uses no random number. With a ``cycle``, it is drawn
  on the bet turns only.
* ``shooter``: ``self``, ``other`` or ``any``.
* ``minBalance`` and ``maxBalance``: the buddy's balance.
* ``maxBets``: no more than n bets on the table.

A strategy's **limits**, ``stopWin`` and ``stopLoss``, are measured by the
buddy's session net. When one is reached the buddy bets no more for the rest
of its session, and says so once in the Message Area, for example "Arthur is
up $320 and stops betting".

All rules that apply contribute to a decision, and a later bet on the same
spot replaces an earlier one.

**Table events.**

* At game start, and when a buddy joins during betting, the buddy takes its
  turn on the next roll request, as above.
* When a buddy leaves, its bets come off and the money goes back.
* When the buddies follow the user to another table, unit amounts adapt to
  the new table's minimums. Fixed amounts may be skipped for being under the
  minimum.
* When the user switches player, nothing changes for the buddies.

**Money and statistics.** A buddy plays with its own bank. When the balance
falls below the player's ``refillThreshold`` after a roll, the refill happens
as for any player. A buddy that cannot afford a bet skips it, and the refusal
goes to the log. Buddy bets count in the table's statistics, so House Net in
the brief window and the table statistics screens include them. A user's
statistics are unaffected. Buddy bets are not LastFill entries and a buddy's
undo stack is never used by the user's undo.

**Narration.** Buddy bets use the Message Area's ``Buddy`` category. With at
most two buddies each bet gets a line, and with three or more the bets are
counted into one line. A bet skipped for a minimum or a limit is only logged,
because the person did not ask for it. The runner adds only what the bet
events do not say, which is a stop-win or stop-loss.

Buddy Automation Intermittent Betting
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A buddy that bets on every come out looks like a machine. Two features
make play uneven, in a way a strategy states and a test can predict.
``chance`` was already there: it is random, so "skip 2 of 5" written as
``chance: 60`` gives runs and gaps. The two below are not random.

**cycle: some turns, in a fixed pattern.** A rule may carry
``cycle: { bet: b, sit: s }``. The rule counts the times it is considered,
which are the times its trigger fired and its other conditions held. On
each ``b`` turns it applies, then on ``s`` turns it does nothing, and so on.
The first turn is a bet turn, so a buddy does not start by sitting.

.. code-block:: yaml

   rules:
     # three come outs of every five
     - { trigger: ComeOut, cycle: { bet: 3, sit: 2 }, action: { plan: Line } }
     # one come out in three
     - { trigger: ComeOut, cycle: { bet: 1, sit: 2 }, action: { plan: Hunch } }

* ``bet`` is at least 1. ``sit`` may be 0, which always bets. A rule with
  a bad ``cycle`` is dropped when the file is read, as for other bad rule
  keys.
* Each rule has its own count, so two rules with the same trigger do not
  interfere. A turn that the trigger or a condition rules out is not
  counted.
* The counts are runtime only. They start over on a table switch and when
  the program starts.

**sitOut: cooling off after losses.** A strategy may carry::

   sitOut: { bet: PassLine, after: 3, cycles: 2 }

When the buddy's own ``bet`` (``PassLine`` or ``DontPass``) has lost ``after``
times in a row, it bets nothing until the table has finished ``cycles`` point
cycles, and then it resumes.

* The losses are the buddy's own, not the table's. ``BuddyRunner`` sees
  ``UslBetResolved`` for the buddy and passes it to ``noteBetResult()``. A
  loss adds to the run and a win clears it. A push (a Don't Pass bar 12)
  is neither. Odds and bets of other names are not looked at. Progressive
  bets are not either.
* A come out craps that loses a Pass Line bet counts as a loss. It is not a
  point cycle.
* A point cycle ends with a seven out or a pass line winner. The runner
  counts ``UslSevenOut`` and ``UslPassLineWinner``. The sit out starts at the
  next ``UslBettingOpened``, after every event of the roll that lost, so
  the cycle that ended on that roll is not counted as one of the ``cycles``.
  The buddy returns at the betting opened after the last of them, so it can
  bet on the come out that follows.
* While sitting out the buddy places nothing and its ``cycle`` counts wait.
  Results that arrive are not counted, and the run starts at zero when it
  returns.
* The Message Area says so when it starts, "Arthur sits out the next 2
  point cycles after 3 Pass Line losses in a row.", and when it ends,
  "Arthur is back at the table." A stop-win or stop-loss comes first.
* A strategy that watches ``DontPass`` is affected by the Don't Pass losses
  only. ``sitOut`` is saved with the strategy, beside ``limits``. A bad
  ``sitOut`` is logged and ignored, and the rest of the strategy loads.

``decide()`` is given the ``BuddyState`` and changes it, so it stays the one
place that makes the decision, and the tests drive it with a seeded generator
and a made up number of finished cycles.

Buddy Automation Rolling
^^^^^^^^^^^^^^^^^^^^^^^^

When automatic rolling is on and the dice go to a buddy, the buddy rolls them,
so the game runs without the person. It is off by default, so a new player
can study the table without the dice moving, and rolls for the buddies too
with ``r``.

* **Roll delay.** The buddy rolls after the **roll delay** (default 10 s) plus
  a random **jitter** (default 0 to 3 s, drawn fresh for each roll from the
  buddy random generator). A delay of 5.0 s and a jitter of 2.0 s rolls 5.0
  to 7.0 s after the dice land. Both may be fractions of a second.
* **Start of the delay.** The delay counts from the moment the dice have
  landed, so the person gets all of it. The View sends ``ReqReadyForRoll``
  when the results are on the screen (when ``UslBettingOpened`` is released
  from its hold, or at once if nothing is animated) and when the game starts.
  The Controller therefore never needs to know the animation time.
* **Hurry.** The person can press ``r`` at any time to roll at once. The roll
  happens once and the count is cancelled.
* **User shooter.** A user shooter is never rolled for. The person rolls by
  pressing ``r``, and no countdown shows.
* **Same path.** When the count runs out, the timer publishes
  ``ReqAutoRollDue`` and the event thread rolls exactly as for ``ReqRollDice``
  (undo clearing, animation and held events work unchanged), unless the count
  was cancelled or paused in the meantime. A roll by hand, a shooter that
  leaves, or a new table cancels the count.
* **Idle stop.** ``SurfaceManager`` sends ``ReqUserActive`` for key presses, at
  most once a second. When a count is about to start and the last key press
  is older than the **idle time** (default 10 minutes), no count starts and
  the Message Area says the buddies are waiting. The next key press starts
  it. This keeps an unattended game from rolling for hours and growing the
  logs and the statistics. Nothing runs while the user is the shooter. The
  check is made only when a count would start.

**Pause.** Automatic rolling is suspended whenever the person is busy with
something other than the table. ``ReqSetPaused`` has two independent kinds,
and the count runs only when neither is set:

* *Surface*, sent by ``SurfaceManager`` whenever anything other than the
  betting menu is on the table screen: another menu (Control, Configure,
  Help, View, Stats), any dialog, or a statistics screen. The betting menu is
  open most of the time and does not pause.
* *User*, from the Control menu's Pause and Resume.

When the pause ends, the count continues from the time that was left, but
never from less than 3 s, so a roll never fires the instant a dialog closes.
While paused the countdown stays on the screen and does not change. The View
decides when the person is busy, since it knows what is on the screen, and
the state lives in the Controller, so the rule holds for a future GUI as
well. Buddy bets never wait for a pause, because they are made on the event
thread in the same step as the roll's results and no timer is involved.

**The countdown.** ``AutoRoller`` publishes ``UslAutoRollTimer`` with the state
(*Started*, *Paused*, *Resumed* or *Cancelled*) and the time left.
``WindowAnimation`` counts the display down with its own clock, in whole
seconds in the middle of its window, so there is no event per second and a
held event still shows the right number when it is released. It is not shown
while the dice are animating, when the user shoots, when idle stop has
engaged, or when automation is off.

Buddy Automation Settings
^^^^^^^^^^^^^^^^^^^^^^^^^

The settings are in ``config.yaml`` under ``buddies`` and are read at the
start of each count.

.. list-table::
   :header-rows: 1
   :widths: 30 14 56

   * - Key
     - Default
     - Meaning
   * - ``buddies.automation``
     - ``false``
     - ``true`` lets buddy shooters roll by themselves. ``false`` leaves
       every roll to the user.
   * - ``buddies.rollDelay``
     - 10.0 s
     - Steady time before a buddy shooter rolls. Allowed 2 to 120.
   * - ``buddies.rollJitter``
     - 3.0 s
     - Random extra time, 0 up to this value. Allowed 0 to 60.
   * - ``buddies.idleStop``
     - ``true``
     - Stop automatic rolling when the user is idle.
   * - ``buddies.idleMinutes``
     - 10
     - The idle time. Allowed 1 to 240.

A value out of range is logged and the default is used, as for the animation
speed.

The Configure menu's *Buddy Rolls* entry (``BuddyRollsOperation``) changes the
five settings while playing. It loops over a pick list, sends
``ReqSetBuddyRollSettings``, and ``ConfigManager`` puts the values in the
session layer, which wins over ``config.yaml``. ``AutoRoller`` throws away a
count made from the old settings and starts one from the new. Each
value that was changed is remembered in ``state.yaml`` at quit, and used in the
next game unless ``config.yaml`` states it.

The Control menu's *Buddies* entry lists the buddies at the table and
switches each between **Playing** and **Watching**
(``PlayerAction::BuddyPlays`` and ``BuddyWatches``). The choice is the
``playing`` flag, which is saved with the buddy.

Buddy Automation Delivered Buddies
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The numbers are in units of the table minimum. Nathan is the delivered user
player and is not automated. The five buddies and the user player make the
table's limit of six.

.. list-table::
   :header-rows: 1
   :widths: 18 38 44

   * - Buddy
     - Description
     - Play
   * - Arthur
     - High roller, lots of bets each roll
     - Pass Line 5 units on the come out. With a point, a Come bet 5 units
       (up to 8 bets up, three turns of every four) and Place 6 and 8 at 2
       units. AutoOdds every roll. Sits out one point cycle after losing the
       Pass Line twice in a row.
   * - Paige
     - Super hungry
     - Don't Pass 2 units on the come out, with AutoOdds, and a Rainbow
       Ratchet 1 unit on three come outs of every four. Sits out one point
       cycle after losing the Don't Pass twice in a row.
   * - Lenny
     - Throws dice hard
     - Pass Line, Field and the four hardways at 1 unit each on the come out.
   * - Winnifred
     - Beginner
     - Pass Line 1 unit on the come out, AutoOdds, and 10% of the time an
       Any Seven bet.
   * - YourMajesty
     - Don't side wizard
     - Don't Pass 5 units with Any 7/11 for 1 unit on the come out, a Don't
       Come bet 5 units each roll with a point, and full odds (``max``) on
       the Don't bets.

Buddy Automation Persistence
^^^^^^^^^^^^^^^^^^^^^^^^^^^^

A strategy is the ``Automation`` key of ``Prefs`` in the buddy's player file,
beside ``QuickBets`` and ``AutoOdds``. This is YourMajesty's:

.. code-block:: yaml

   Prefs:
     AutoOdds:
       enabled: true
       multiples:
         DontPass: { 4: max, 5: max, 6: max, 8: max, 9: max, 10: max }
         DontCome: { 4: max, 5: max, 6: max, 8: max, 9: max, 10: max }
     Automation:
       playing: true
       plans:
         - name: DontLine
           bets:
             - { betName: DontPass, amount: 5u }
             - { betName: Any711,   amount: 1u }
         - name: DontComeBet
           bets:
             - { betName: DontCome, amount: 5u }
       rules:
         - { trigger: ComeOut,   action: { plan: DontLine } }
         - { trigger: PointOn,   action: { plan: DontComeBet } }
         - { trigger: EveryRoll, action: { autoOdds: true } }
       limits:
         stopWin: 300
         stopLoss: 400

* ``amount`` accepts ``30`` (dollars) and ``5u`` (units). The user's QuickBets
  keep dollars only.
* Loading follows the Prefs rules already in force: an entry that cannot be
  read is logged and skipped, loading never throws, and a rule naming an
  unknown plan is dropped.
* A Don't Come bet can only be made with a point on, so YourMajesty bets it
  from the ``PointOn`` rule. On the come out a Don't Pass bet already up is
  "already in place", and Any711 is a one roll bet, so it is placed again
  each come out.

Buddy Automation Decisions and Deferred Work
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

Decisions:

* A buddy shooter rolls itself after a delay when automatic rolling is on,
  and the person can hurry it with ``r``. It is off by default. The user shooter always rolls by hand, and a separate Timed
  Rolls option for the user is not planned, since the buddies are timed.
* Amounts use units. There is no percent of balance form.
* Buddy betting is on by default. Automatic rolling is off by default,
  because dice that spin on their own distract a person who is still
  working out what to bet, most of all a new player.
* Idle stop is kept, and both its duration and its on or off are settings.
* Buddy bets count in the table's statistics and in the house brief.
* Place bet increments come from the table's own rules, the same ones AutoOdds
  uses.
* The pause rule is the same for every menu other than Betting.
* The countdown shows whole seconds, even when the delay is small.
* The ranges above, and the 3 s floor after a pause, are the ones the game
  uses.

Deferred until there is a GUI, along with the personality behavior in the
purpose above:

* Win and loss streak counts as conditions on a rule. (The ``sitOut`` of a
  strategy covers the common case.)
* Progressions, which change the unit after a win or loss (Martingale,
  Paroli, 1-3-2-6).
* Press and regress of Place bets.
* Outcome triggers (``SevenOut``, ``PointMade``) for rules that react to a
  result, and the ``NewShooter`` trigger.
* Using the ``Joined`` trigger, and a viewer or editor for strategies.

The risks that shaped the design:

* **Unattended play.** Automatic rolling is the one feature that keeps acting
  without the person. The idle stop, the pause rules and a clear message
  make that safe.
* **Statistics change character.** With buddies betting, the table's
  statistics and the all-time files mix their bets with the user's. This is
  correct but visible.
* **Place increments and limits.** Units that do not round cleanly produce
  skipped bets. Tests across the delivered tables catch this.
* **Screen noise.** Five buddies each betting four times a roll is too much to
  narrate. The two buddy and counted line rules handle it.

Buddy Automation Related Features
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

* :ref:`Bet Automation` supplies the plans, AutoOdds and ``BetExecutor`` that
  every buddy bet goes through.
* :ref:`Players and Buddies` keep the strategy and the playing flag in their
  preferences.
* :ref:`Message Area` shows what the buddies do.
* :ref:`Roll Animation Synchronization` holds a roll's events until the dice
  land, which is what orders buddy bets after the results and starts the
  countdown.
* :ref:`Table Switching` decides whether the buddies follow the user.
