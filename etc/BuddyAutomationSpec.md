# Buddy Automation: Draft Specification

Status: DRAFT 0.2, for review. Nothing here is built.

Changes since 0.1: the pause rule covers the nav-bar menus; the buddy roll
delay is 10 s with a random added time, and both are settings; the roll
countdown shows in WindowAnimation; the idle stop is a setting; percent
amounts are dropped; the personality and sit-out ideas are GUI-only and out
of this spec; YourMajesty is added as a fifth buddy; Section 9 now records
the decisions that were made and what is still open.

## 1. Purpose

Buddies are the other players at the table. Today they sit and watch: they
have money, statistics and preferences, but they never bet, roll or react.
Buddy Automation makes them play, so that the table feels like a table with
people at it, and so that table and player statistics have more than one
player's worth of data in them.

Goals:

* A buddy places bets of its own, in a style that suits the buddy.
* A buddy that is the shooter rolls the dice by itself.
* Play is paced so a person can follow it, and the person stays in control.
* Fresh install: buddies play, with no configuration at all.
* Everything a buddy does goes through the paths the user's bets use, so
  table rules, limits, funds checks, statistics and events behave the same.
* The decision logic is pure and unit testable without a table or a screen.

## 2. Non-goals (first release)

* Buddy personality behavior: sitting out a roll, eating, dice that leave
  the table, chat, flavor lines. This is saved for the GUI and will be a
  GUI-only feature.
* A UI to create or edit buddy strategies. They are hand-edited YAML, with a
  small set of delivered buddies. A viewer in the UI comes later.
* The user player being automated (this is the existing QuickBets and
  AutoOdds).
* Strategies that read the roll history ("hot table", "due numbers").
* Network or multi-user play.

## 3. What exists today (relevant parts)

* `BetPlan` and `BetSpec` describe bets to place. `BetExecutor::apply()`
  places them best effort, through the same `Player` calls as a bet request,
  and records one undo step per application.
* `PlayerPrefs` holds QuickBets (named plans), AutoOdds and LastFill for
  every player, user or buddy, and is saved in the player file.
* `UslBettingOpened` is published at the end of every roll.
  `EventHandler::onUslBettingOpened` already uses it for the user's AutoOdds.
* `UndoManager` keeps one stack for each player, cleared at each roll, so
  buddy bets cannot be undone by the user's undo.
* The table rotates the shooter through all seated players
  (`advanceShooter`), buddies included. The user presses `r` to roll,
  whoever the shooter is.
* `CrapsTable` seats up to six players. `BuddyJoins`/`BuddyLeaves` and
  buddy follow on a table switch exist.
* The Message Area has a `Buddy` category. Its rules: with at most two
  buddies each buddy bet gets a line, with three or more the bets are
  counted into one line.
* The game is paused while a Statistics screen shows. Control menu Pause and
  Resume exist as stubs.
* Players have a `refillThreshold` and `refillAmount` already.
* Every handler runs on the one event thread. The Timer thread's callbacks
  must not touch the model; they publish an event.

## 4. Vocabulary

Strategy
:   A buddy's whole betting behavior: a list of rules plus a few settings.
    Kept in the buddy's player file.

Rule
:   A trigger, optional conditions, and an action. When the trigger fires and
    the conditions hold, the action runs.

Trigger
:   The moment a rule is considered, e.g. come-out betting opened.

Condition
:   A test on the buddy or the table: a probability, a balance or a
    session result, who is shooting.

Action
:   What the rule does: apply a plan, apply the buddy's AutoOdds, take bets
    down, or do nothing ("sit out").

Unit
:   An amount expressed as a multiple of the table's minimum bet, so one
    strategy plays sensibly at a $5 table and at a $25 table.

## 5. Behavior

### 5.1 When a buddy acts

A buddy is considered, in seat order, at each of these moments. A buddy that
is not at the table, or is switched off (5.10), is skipped.

| Trigger | When |
|---|---|
| `ComeOut` | betting opened, no point |
| `PointOn` | betting opened, point established |
| `EveryRoll` | betting opened, either |
| `Joined` | the buddy sits down (game start, join, table switch) while betting is open |
| `NewShooter` | the dice pass to the buddy |
| `SevenOut` / `PointMade` | immediately after the roll, for rules that react to an outcome (v2) |

First release: `ComeOut`, `PointOn`, `EveryRoll`, `Joined`. The
others are named here so the data format has room for them.

Betting must be open. Bets are placed on the event thread, in the handler of
the trigger event, all at once, after the roll's own events. The View already
holds a roll's events until the dice have landed, so buddy bets appear after
the roll's results, in order. (Needs to be confirmed against the hold
logic. See 9.)

### 5.2 What a buddy bets

A rule's action names a plan from the buddy's own QuickBets, or carries bets
inline. Each bet amount is one of:

* a fixed dollar amount;
* **units**: *n* times the table's minimum for that bet, rounded down to the
  bet's valid increment and clamped to the table's maximum. This is the
  form the delivered buddies use.

There is no percent-of-balance form.

An amount that comes out below the table minimum is skipped and counted,
not raised. Skipping, set-not-add and best effort are all as already
specified in the Bet Automation section, because the executor does them.

A Place bet on the number that is the point is skipped, as for plans.

AutoOdds: a buddy has its own `AutoOdds` table, in the same format as the
user's, and a rule can apply it. Odds are limited by the table. A new entry
form, `max`, asks for the largest odds the table allows for that bet and
point ("full odds"). It is clamped by the same limit as any other entry. It
is available to the user's AutoOdds too.

### 5.3 Conditions

All conditions on a rule must hold. First release:

* `chance`: a probability, 0 to 1, drawn once when the trigger fires.
* `shooter`: `self`, `other` or `any`.
* `minBalance` and `maxBalance`: the buddy's balance.
* `sessionNet`: stop-win and stop-loss, such as "up $200, stop" or "down
  $300, stop". When one is met the buddy stops betting for the rest of the
  session and says so (5.9).
* `maxBets`: no more than n bets on the table.

Later: after n wins or losses, progressions that change the unit after a
win or loss (Martingale, Paroli, 1-3-2-6), and press/regress of place bets.

### 5.4 Randomness

* Randomness is drawn from a game-level random generator that is separate
  from the dice, so rolls are unaffected by how many buddies there are.
* The generator can be seeded, by a setting and by tests, so a game can be
  replayed and a rule's behavior can be tested exactly.
* Evaluating a strategy takes the generator as an argument. The decision
  function is pure.

### 5.5 Shooting and rolling

When the dice go to a buddy, the buddy rolls them. This is the part that
makes the game run without the user, so it needs rules:

* **Roll delay.** The buddy rolls after a steady **roll delay** (default
  10 s) plus a random **jitter** (default 0 to 3 s, drawn fresh for each roll
  from the game's random generator). So a delay of 5.0 s and a jitter of 2.0
  s rolls 5.0 to 7.0 s after the previous roll. Both values are settings (see
  5.10) and may be fractions of a second. A casino machine with several
  players commonly allows about 30 s, and a person can set that.
* **Start of the delay.** The delay is counted from the moment the dice
  have landed, not from the moment betting opened, so the person gets all of
  it. The Controller knows the animation speed and its duration and adds
  that to the delay.
* **Hurry.** The user can press `r` at any time while the countdown shows
  to roll at once. The roll then happens once; the timer is cancelled.
* **User shooter.** A user shooter is never rolled for. The user rolls by
  pressing `r`, as now. No countdown shows. (A Timed Rolls option for the
  user shooter is a separate small feature that would share the roller and
  the countdown.)
* **Same path.** The roll goes through `ReqRollDice`, the same as a
  keypress, so undo clearing, animation and held events work unchanged.
* **Idle stop.** If the user has not pressed a key for the **idle time**
  (default 10 minutes), automatic rolling stops, the countdown disappears
  and the Message Area says the table is waiting for the user. The next key
  resumes it. Both the idle time and whether the check is on at all are
  settings. This keeps an unattended game from rolling for hours, and
  growing the logs and the statistics.

### 5.6 Pause and attention

Automatic rolling is suspended whenever the person is busy with something
other than the table:

* a Statistics screen is showing (already the game's rule);
* a nav-bar menu other than Betting is open: Control, Configure, Help, and
  also View and Stats, so that the rule is the same for all of them, and any
  dialog opened from them (Players, Tables, Buddies, Configure choices,
  Help text);
* any dialog that takes input is open, such as the bet amount dialog,
  pickers, text input and confirmations;
* the game is paused with Control, Pause.

The Betting menu is open most of the time, so it does not pause.

When the condition ends, the countdown continues from the time that was
left, but never from less than 3 s, so a roll never fires the instant a
dialog closes. While suspended the countdown stays on screen and does not
change.

The View decides when the person is busy, since it knows what is on screen.
`SurfaceManager` sends `ReqSetPaused` when the state changes: on when the
first of those surfaces opens, off when the last one closes. The state
lives in the Controller, so the rule holds for a CUI and for a future GUI,
and the explicit Pause in the Control menu is one more reason in the same
state. Buddy bets placed at a trigger never wait, because they are made on
the event thread in the same step as the roll's results and no timer is
involved.

### 5.6a The roll countdown (CUI)

`WindowAnimation` shows the number of whole seconds left in the center of
its window, in one second steps.

* It appears when the roll is over, the dice have landed and a buddy roll is
  pending, and disappears when the roll begins and the animation is active.
* It is not shown when the user is the shooter, when idle stop has
  engaged, when automation is off, or with no buddy shooting.
* While paused it stays and does not count.
* The Controller owns the timer. It publishes `UslAutoRollTimer` with the
  state (`Started`, `Paused`, `Resumed`, `Cancelled`) and the absolute
  deadline. The View counts the display down from the deadline with its own
  clock, so there is no tick event per second, and a held event still shows
  the right number when it is released.

### 5.7 Table events

* **Game start:** if betting is open, `Joined` fires for each buddy.
* **Buddy joins during betting:** `Joined` fires for that buddy.
* **Buddy leaves:** bets come off and the money goes back (existing).
* **Table switch with buddies following:** `Joined` fires at the new table.
  Unit amounts adapt to the new table's minimums; fixed amounts may be
  skipped for being under the minimum, and are reported (existing rule).
* **User switches player:** nothing changes for buddies.
* **Buddy shooter leaves:** the dice pass on (existing). A pending automatic
  roll for that shooter is cancelled.

### 5.8 Money and statistics

* A buddy plays with its own bank. When the balance is below the player's
  `refillThreshold` after a roll, the refill happens as already specified
  for players. A buddy that cannot afford a bet skips it.
* Buddy bets count in table statistics, so House Net in the brief window
  and the table statistics screens include them (decided). User statistics
  are unaffected. The
  Statistics screens already cycle through every player, buddies included.
* `UndoManager` is told nothing for buddies, or its entries are cleared at
  the next roll as for everyone. (Cheapest is a flag on the executor that
  skips recording.)

### 5.9 Narration (Message Area)

* Buddy bets use the existing `Buddy` category and its rules (a line per
  bet with at most two buddies, counted with three or more).
* A buddy that stops for a stop-win or stop-loss, runs out of money, or
  refills posts one line, e.g. "Arthur is up $320 and stops betting".
* A buddy's skipped bets are not shown, only logged. The user did not ask
  for them.
* A shooter who rolls automatically is already announced by the existing
  new-shooter message.

### 5.10 User controls

Settings, in `config.yaml` under `buddies`, all changeable from the
Configure menu (a "Buddy rolls" entry) and remembered like the animation speed:

| Key | Default | Meaning |
|---|---|---|
| `buddies.automation` | `on` | `off` leaves buddies sitting as they do now |
| `buddies.rollDelay` | `10.0` s | steady time before a buddy shooter rolls |
| `buddies.rollJitter` | `3.0` s | random extra time, 0 up to this value |
| `buddies.idleStop` | `on` | stop automatic rolling when the user is idle |
| `buddies.idleMinutes` | `10` | the idle time |

Allowed ranges: delay 2 to 120 s, jitter 0 to 60 s, idle 1 to 240 minutes.
A value outside a range is logged, and the default is used, as for the
animation speed.

Control menu, "Buddies": lists the buddies at the table with their state
and lets the user switch each one between **Playing** and **Watching**.
The choice is part of the player's saved state. It is a request
(`ReqSetBuddyAutomation`) answered by a response, as other settings are.

### 5.11 Delivered buddies

The descriptions are from the player files that exist now. The numbers are in
units of the table minimum. Personality behavior is not included (see
Non-goals).

| Buddy | Description | Play |
|---|---|---|
| Arthur | High roller. Lots of bets each roll | Pass Line 5 units with full odds, a Come bet every roll, Place 6 and 8, plays every roll |
| Paige | Super hungry | Don't Pass 2 units with 2x odds |
| Lenny | Throws dice hard | Field and the hardways on the come out, Pass Line 1 unit |
| Winnifred | Beginner | Pass Line 1 unit, 1x odds, and now and then a bad proposition bet (Any 7) |
| YourMajesty | Don't side wizard | Don't Pass 5 units with full odds, and Any 7/11 for 1 unit with each Don't Pass bet, a Don't Come bet every roll with full odds on every Don't Come point, plays every roll |

Nathan is the delivered user player and is not automated. With YourMajesty
the game has five delivered buddies, which with the user player makes the
table's limit of six.

YourMajesty needs the `max` form of AutoOdds and two plans: `DontLine`
(DontPass 5u, Any711 1u) used on the come out, and `DontComeBet`
(DontCome 5u) used when there is a point, since a Don't Come bet can only be
made with a point on. The odds on the Don't Come bets come from AutoOdds.
The new player is a new file (`yourmajesty.yaml`) and an entry in
`players.yaml` with kind `buddy`.

## 6. Data

In each buddy's player file, in `Prefs`, beside `QuickBets` and
`AutoOdds`. One section; the plans it uses are in that buddy's QuickBets.
This is YourMajesty's:

```yaml
Prefs:
  QuickBets:
    - name: DontLine
      bets:
        - { betName: DontPass, amount: 5u }
        - { betName: Any711,   amount: 1u }
    - name: DontComeBet
      bets:
        - { betName: DontCome, amount: 5u }
  AutoOdds:
    enabled: true
    multiples:
      DontPass: { 4: max, 5: max, 6: max, 8: max, 9: max, 10: max }
      DontCome: { 4: max, 5: max, 6: max, 8: max, 9: max, 10: max }
  Automation:
    playing: true
    rules:
      - trigger: ComeOut
        action: { plan: DontLine }
      - trigger: PointOn
        action: { plan: DontComeBet }
      - trigger: EveryRoll
        action: { autoOdds: true }
    limits:
      stopWin: 300
      stopLoss: 400
```

* `amount` accepts `30` (dollars) and `5u` (units). QuickBets for the user
  keep dollars only.
* Loading follows the Prefs rules: an unreadable rule is logged and skipped,
  loading never throws, and a rule naming an unknown plan is dropped.
* The `playing` flag is the saved Playing/Watching choice.
* On the come out, a Don't Pass bet already on the table is "already in
  place", and Any711 is a one-roll bet, so it is placed again each come out.

## 7. Architecture sketch

New Controller classes, no model changes:

* `Strategy`, `Rule`, `Trigger`, `Condition`, `Action`: plain data
  with `toYAML`/`fromYAML`, held in `PlayerPrefs`.
* `BuddyContext`: a snapshot built by the handler: point or none, roll
  count, who is shooting, the buddy's balance and session net, bets on the
  table, the table's minimum, maximum and increments for each bet.
* `BuddyBrain::decide(strategy, context, rng)`: pure. Returns a
  `Decision`: the specs to apply, plus actions such as "stop betting" and
  "sit out", plus a note for the Message Area. This is the unit tested part.
* `BuddyRunner` (owned by `EventHandler`): on a trigger event, for each
  playing buddy in seat order, builds the context, calls `decide`, applies
  the specs with `BetExecutor`, and publishes the result events.
* `AutoRoller`: owns the one roll timer. Starts it when betting opens and a
  buddy is shooting, with delay plus jitter plus the animation time. It
  cancels on `r`, a leaving shooter, and idle, and suspends on pause. The
  timer callback only publishes `ReqRollDice`. Everything else is on the
  event thread.
* Events: `ReqSetBuddyAutomation`/`RspSetBuddyAutomation`, `ReqSetPaused`,
  `UslAutoRollTimer` (started, paused, resumed, cancelled, with the
  deadline), settings requests for the roll delay, jitter and idle stop, and
  `UslBuddyNote` (a line for the narrator).

Threading: everything but the timer's one publish runs on the event thread, so
no lock is needed on the buddies' preferences. The Bet Automation text that
warns about reading preferences from another thread no longer applies
to buddies.

The View changes are small: the Buddies menu, the Configure entry for buddy
rolls, `SurfaceManager` sending the pause request as pausing surfaces open and
close, the countdown in `WindowAnimation`, and the narrator's new messages.

Tests: `BuddyBrain` with a fixed seed against contexts (come out, point on,
low balance, stop-win); strategy YAML round trip and malformed input;
`BuddyRunner` and `BetExecutor` against a real `Player` and
`CrapsTable`; `AutoRoller` against a fake clock, including jitter bounds, pause and resume, hurry, and idle stop.

## 8. Proposed staging

1. **Pure core.** `Strategy` data and YAML, `BuddyBrain` and unit amounts,
   the `max` AutoOdds form, all tests. No game change.
2. **Buddies bet.** `BuddyRunner` on `UslBettingOpened` and `Joined`;
   delivered strategies for the five buddies, including the new player
   YourMajesty; narration lines. Buddies bet but the user still rolls.
3. **Pause state and settings.** `ReqSetPaused` sent by `SurfaceManager`,
   the Control, Buddies menu, and the buddy settings in the Configure menu.
4. **Auto roll.** `AutoRoller`, roll delay with jitter, early `r`, idle stop,
   and the countdown in `WindowAnimation`.
5. Conditions and reactions that wait: stop-win and loss, outcome triggers,
   progressions, press and regress.

Stage 2 alone already gives a lively table. Stage 4 changes how the game
feels the most, so it is last of the main stages.

## 9. Decisions

Settled:

1. A buddy shooter rolls itself after a delay and the user can hurry it with
   `r`. The user shooter rolls by hand.
2. Amounts use units. No percent-of-balance form.
3. Buddy automation is on by default.
4. Idle stop is kept, with its duration and on/off both settings.
5. Buddy bets count in the table's statistics and in the house brief.
6. Personality behavior (sitting out, flavor, dice off the table) is a
   GUI-only feature for later, and is not in this work.
7. Place-bet increments come from the table's own rules, the same ones
   AutoOdds uses. To be checked in the code.
8. Hold interaction: buddy bets must reach the screen after the roll's
   results. To be checked in the code before stage 2.
9. Buddies do not use LastFill.
10. Buddies act in seat order after the user's AutoOdds pass.

Still open (my suggestions are in the text):

* The ranges in 5.10 and the 3-second floor after a pause.
* Whether View and Stats menus pause the countdown too. The spec says yes,
  so the rule is simple: everything but Betting.
* Whether the countdown should show tenths when the delay is small. The
  spec says whole seconds.

## 10. Risks

* **Unattended play.** Auto rolling is the one feature that keeps acting
  without the user. The idle stop, pause rules and a clear message are what
  make that safe.
* **Statistics change character.** Once buddies bet, the table's statistics
  and the all-time files mix their bets with the user's. This is correct but
  visible.
* **Place increments and limits.** Units that do not round cleanly produce
  skipped bets. Tests across all delivered tables will catch this.
* **Screen noise.** Five buddies each betting four times a roll is too much
  to narrate. The two-buddy and counted-line rules already handle it, but we
  should watch it in play.
