# New Features / Enhancements

## All time Bests
- Top n players (winnings)
  - name, winnings, num sessions, play time
  - name, winnings, num sessions, play time
- Top Shooters
  - top n longest shooter rolls ever
  - name, date, num rolls, duration
  - name, date, num rolls, duration

## Sounds on/off
- master on/off
- dice rolling
- players sounds
- croupier sounds
- background music/noise

## Betting Strategies for Buddy Automation

Stage 5 is the last piece of the spec. It makes the buddies react to how
they are doing instead of betting the same way every time. Right now
each buddy has rules like "on the come-out, bet $X on the Pass Line."
They also have a few simple conditions: a chance percentage, whether the
buddy or someone else is shooting, minimum and maximum balance, and a
cap on bets up. Stage 5 adds a memory of results.

Stop-win and stop-loss. A rule such as "up $200 this session, stop" or
"down $300, stop." When it triggers, the buddy stops betting for the
rest of the session and says so in the Message Area, for example "Arthur
is up $200 and is done for the night." This is the simplest and most
visible change.

Progressions. A progression changes the bet size after a win or a
loss. The classic ones:

Martingale: double after each loss and go back to the base unit after a win.

Paroli: the opposite. Double after each win, up to a set number of wins,
then reset.

1-3-2-6: a fixed cycle of unit sizes that advances on each win and
resets on a loss.

In the strategy file this would look like "Pass Line, 1 unit,
progression: martingale, cap 4 steps." The table maximum still limits
the amount, and the cap stops a runaway Martingale.

Press and regress of Place bets. Press means raising a Place bet after
it wins, for example from $10 to $20, instead of taking the win
down. Regress means dropping it back after a win to lock in profit. This
is a common real-table habit, and it would give the Place-betting
buddies some personality.

Outcome triggers. Today buddies act only when betting opens. These would
let a rule react to a specific result, such as "after a seven-out,
switch to a different plan" or "after making a point, press everything."

Win and loss counts. Conditions like "after three losses in a row,
switch to the safer plan."

Cost and risk. Each of these is more work than the earlier stages,
because buddies would need to remember results across rolls. A buddy bet
that wins or loses has to be matched to its rule, and that data has to
be kept per buddy. A bug in the progression arithmetic could produce odd
amounts, though the table limits would catch the worst of them. I would
split it into steps so you can test each one:

- Stop-win and stop-loss, plus win and loss streak counts.
- Progressions.
- Press and regress.
- Outcome triggers.

## Las Vegas Lucky Shooter Bet

This is just an FYI. RoyalCraps has its own flavor of similar bets
described in sections below.

Las Vegas casinos have a progression bet called "Lucky Shooter"

How Lucky Shooter works:

There are six possible point numbers in craps:

4, 5, 6, 8, 9, 10

1. A Lucky Shooter wager is placed.
2. A point is established on the come-out roll.
3. That established point becomes the shooter's original point.
4. The shooter then has an opportunity to roll the other five point
   numbers, each one counting as a separate hit.
5. The more different numbers rolled, the higher the payout.

But there's an important detail: the five hits must be five different
point numbers. They cannot be repeated numbers.  The shooter must roll
these numbers without repeating a previously hit number to accumulate
hits.

Here's an example of how the progression works:

| Roll     | Result               |  Accumulated hits |
|---       |---                   |---                |
| Come-out |   6 (original point) | 0                 |
| Next     |   4                  | 1                 |
| Next     |   9                  | 2                 |
| Next     |   5                  | 3                 |
| Next     |   10                 | 4                 |
| Next     |   8                  | 5                 |
| Next     |   6                  | Jackpot!          |

**Payouts**

| Result | Payout |
|---|---|
| All 5 hits + original point |    1,000 for 1 |
| Original point + 5 hits     |      150 for 1 |
| Original point + 4 hits     |       15 for 1 |
| Original point + 3 hits     |        5 for 1 |

## Royal Craps Progressive Bets

A family of side bets that pay according to consecutive bet wins/losses,
as well as how a point roll develops after the point is established.
Planned for the GUI edition, where there is room on the layout for them.

Progressive bets are further categorized into these bet families:

**Royal Run Bets** - Tracks consecutive completed bets such as Pass Line
wins. The wager survives certain come-out outcomes and accumulates
results across multiple points.

**Ratchet Bets** - Tracks unique numbers rolled during one
established-point cycle. The wager settles when that cycle ends or the
player removes it.

## Royal Run Bets

Royal Run bets are **progressive, single-wager bets** that track
progress towards the number of consecutive Craps bet wins, such as
PassLine wins, DontPass wins, Field bet wins, Hardway wins, etc.. At the
end of a qualifying sequence, it pays exactly one award: the highest
tier achieved. If the minimum tier isn't achieved, the wager loses.

There are a number of Royal Run Bets, each with a variant for wins and
losses:

- **PassLine**/**DontPass Run** - number of consecutive point wins/losses
- **Comeout/No-Comeout Run** - number of consecutive comeout rolls wins/losses
- **Place/No-Place Run** - number of consecutive place bet rolls wins/losses
- **Hardway/No-Hardway Run** - number of consecutive Hardway bet wins/losses
- **Field**/**No-Field Run** - number of consecutive Field bet wins/losses 
- others (future)

Table rules determines min and max bet amount, as well as how
many tiers the table supports.

### 1. PassLine and DontPass Runs Bets

- Player does not need to have an active PassLine or DontPass bet
  to place a point run bet.
- Point run bets are accepted only on come-out rolls.
- The initial come-out roll abides by normal PassLine win/lose rules,
  including winning or losing the wager on a natural or craps.
- The initial point is established and activates the run counter.
- PassLine Runs
  - Bet resolves on upon 7-out. Pay outs are paid at this
    time, if any.
  - If the point hits, the counter is incremented, The bet stays on
    the table.
  - Next come-out roll for this bet is neutral WRT naturals and craps.
  - PassLine run bet can be removed any time, and the bet amount is 
    returned to player, but the bet cannot be set to off and back on.
    At time of removal, if a PassLine bet achieved a pay out it is paid.
  - PassLine run bet can not be increased or reduced.
  - If PassLine run bet reaches the cap payout then the bet is
    resolved and paid at that time and comes off the table.
- DontPass Runs
  - Bet resolves upon point being made. Pay outs are paid at this time,
    if any.
  - If the shooter 7-outs, the counter is incremented, bet remains on
    the table
  - Next come-out roll for this bet is neutral WRT naturals and craps.
  - DontPass run bet can be removed any time, and bet amount is returned
    to player, but it cannot be set to off and back on. At time of removal,
    if a DontPass run bet achieved a pay out it is paid.
  - DontPass run bet can not be increased or reduced.
  - If DontPass run bet reaches the cap payout then the bet is
    resolved and paid at that time and comes off the table.

**PassLine Run Pay Outs**

- 3 PassLine point wins in a row, pays X to Y
- 4 PassLine point wins in a row, pays X to Y
- 5 PassLine point wins in a row, pays X to Y
- 6 PassLine point wins in a row, pays X to Y
- Payout capped at 6
- Special bonus, called a Royal Run, if the 6 consecutive point
  wins were each for a different point number, then the bet pays X to Y.

**DontPass Run Pay Outs**

- 3 DontPass point wins in a row, pays X to Y
- 4 DontPass point wins in a row, pays X to Y
- 5 DontPass point wins in a row, pays X to Y
- 6 DontPass point wins in a row, pays X to Y
- Payout capped at 6
- Special bonus, called a Royal Run, if the 6 consecutive DontPass
  wins were each for a different point number, then the bet pays X to Y.

### 2. Comeout/No-Comeout Run Bets

- Player does not need to have an active PassLine or DontPass bet
  to make Comeout run bets.
- Comeout/No-Comeout run bets are accepted only on come-out rolls.
  This can be after a 7-out or within a shooter's roll after
  making a point.
- A player is allowed a Comeout and a No-Comeout run bet at the same
  time. They are independent bets. The two bets can be overlapping on
  the table at the same time.
- Comeout Runs
  - Upon initial placement, a Comeout run bet loses on 2,3,12 as well as
    any point number rolled. In this case there is no consecutive run to
    track.  A 7,11 establishes the start of a consecutive run and
    increments the counter to 1. At this time the run bet has achieved
    the first tier (which pays out even money same as a PassLine win),
    but the bet remains on the table.
  - Subsequent rolls of 7,11 increments the counter. Any other number
    ends the run and the player is paid and the bet comes off the table.
- No-Comeout Runs
  - Upon initial placement, a No-Comeout run bet loses on 7,11 as well as
    any point number rolled. In this case there is no consecutive run to
    track.  A 2,3,(12) establishes the start of a consecutive run and
    increments the counter to 1. (TBD how best to deal with 12 which is
    a push bet). At this time the run bet has achieved
    the first tier (which pays out even money same as a DontPass win),
    but the bet remains on the table.
  - Subsequent rolls of 2,3,12 increments the counter. Any other number
    ends the run and the player is paid and the bet comes off the table.
- Comeout/No-Comeout run bet can be removed any time, and bet amount is
  returned to player, but it cannot be set to off and back on. At time
  of removal, if a Comeout run bet achieved a pay out it is paid.
    
**Comeout Run Pay Outs**

- 1 Comeout wins in a row, pays 1 to 1
- 2 Comeout wins in a row, pays X to Y
- 3 Comeout wins in a row, pays X to Y
- 4 Comeout wins in a row, pays X to Y
- Payout capped at 4

**No-Comeout Run Pay Outs**

- 1 No-Comeout wins in a row, pays 1 to 1
- 2 No-Comeout wins in a row, pays X to Y
- 3 No-Comeout wins in a row, pays X to Y
- 4 No-Comeout wins in a row, pays X to Y
- Payout capped at 4

### 3.  Place/No-Place Run Bets

- Player does not need to have an active Place or line bet
  to make a Place/No-Place run bet.
- Place/No-Place run bets are accepted only after a point has
  been established, although anytime within a point roll is fine.
- Player selects a point number of interest, 4,5,6,8,9,10.
- Place run bets
  - Ends on a 7 or if the player removes it. 
  - Rolling your selected number increments the
    counter, other numbers have no bearing.
- No-Place run bets
  - Ends on a 7 or rolling your selected number or if the player removes
    it.
  - The counter increments for each roll of a point number other than
    your selected number. Repeats count.
- When the run bet ends, the player is paid and the bet comes off the
  table.
- A player is allowed one Place run bet and one No-Place run bet at
  a time for the particular number. They are independent bets. The two
  bets can be overlapping on the table at the same time.
- Place/No-Place run bet can be removed any time, and bet amount is
  returned to player, but it cannot be set to off and back on.
  At time of removal, if the bet achieved a pay out it is paid.
- Placel/No-Place run bets cannot be increased or reduced or set to
  off and back on.

**Place Run Pay Out**

| Number | 1 Hit       | 2 Hits      | 3 Hits      | 4 Hits      |
| ---    | ---         | ---         | ---         | ---         |
| 4      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 5      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 6      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 8      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 9      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 10     | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |

Payout capped at 4 hits

**No-Place Run Pay Outs**

| Number | 6 Hits      | 7 Hits      | 8 Hits      | 9 Hits      |
| ---    | ---         | ---         | ---         | ---         |
| 4      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 5      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 6      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 8      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 9      | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 10     | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |

Payout capped at 4 hits

### 4. Hardway/No-Hardway Run Bets

- Hardway/No-Hardway run bets are accepted any time.
- Player selects a hardway number of interest, 4,6,8,10.
- A Hardway run bet ends on a 7 or when your selected number comes up
  easy, or if player removes it.  Rolling your selected number the hard
  way increments the counter, other numbers have no bearing.
- A No-Hardway run bet ends on a 7 or your selected number comes up
  hard, or if player removes it. Rolling your selected number the easy
  way increments the counter, other numbers have no bearing.
- Hardway/No-Hardway run bets are active during a comeout roll after a
  point is made.
- When the run bet ends, the player is paid and the bet comes off the
  table.
- A player is allowed one Hardway run bet and one No-Hardway run bet at
  a time for the particular number. They are independent bets. The two
  bets can be overlapping on the table at the same time.
- Hardway/No-Hardway run bet can be removed any time, and bet amount is
  returned to player, but it cannot be set to off and back on.
  At time of removal, if the bet achieved a pay out it is paid.
- Hardway/No-Hardway run bets cannot be increased or reduced or set to
  off and back on.

**Hardway Run Pay Out**

| Number   | 1 Hit       | 2 Hits      | 3 Hits      | 4 Hits      |
| ---      | ---         | ---         | ---         | ---         |
| 4, 10    | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 6, 8     | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |

Payout capped at 4 hits

**No-Hardway Run Pay Outs**

| Number   | 1 Hit       | 2 Hits      | 3 Hits      | 4 Hits      |
| ---      | ---         | ---         | ---         | ---         |
| 4, 10    | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |
| 6, 8     | Pays X to Y | Pays X to Y | Pays X to Y | Pays X to Y |

Payout capped at 4 hits

### 5. Field/No-Field Run Bets

- Field/No-Field run bets are accepted any time.
- A player is allowed one Field run bet and one No-Field run bet at
  a time. They are independent bets. The two bets can be overlapping
  on the table at the same time.
- Field/No-Field run bet resolves upon normal Field bet win/loss,
  respeectively, or when player removes it.
- Field/No-Field run bet can be removed any time, and bet amount is
  returned to player, but it cannot be set to off and back on.
  At time of removal, if the bet achieved a pay out it is paid.
- Field/No-Field Run bets cannot be increased or reduced.
- If run bet reaches the cap payout then he bet is resolved and paid at 
  that time and comes off the table.

**Field Run Pay Outs**

- 3 Field wins in a row, pays X to Y
- 4 Field wins in a row, pays X to Y
- 5 Field wins in a row, pays X to Y
- 6 Field wins in a row, pays X to Y
- 7 Field wins in a row, pays X to Y
- Payout capped at 7

**No-Field Run Pay Outs**

- 3 No-Field wins in a row, pays X to Y
- 4 No-Field wins in a row, pays X to Y
- 5 No-Field wins in a row, pays X to Y
- 6 No-Field wins in a row, pays X to Y
- 7 No-Field wins in a row, pays X to Y
- Payout capped at 7

## Ratchet Bets

Ratchet bets are **progressive, single-wager bets** that track progress
toward a series of increasingly valuable tiers. At the end of its
qualifying sequence, it pays exactly one award: the highest tier
achieved. If the minimum tier isn't achieved, the wager loses.

There are three Ratchet Bets:

- **Rainbow Ratchet** - After point, then each of 2,3,4,5,6,8,9,10,11,12 hits before 7 or point
- **Point Ratchet** - After point, then each of 4,5,6,8,9,10 hits before 7 or point
- **Edge Ratchet** - After point, then each of 2,3,11,12 hits before 7 or point

After a point has been established, each different number is one click
of the ratchet. For example, the Rainbow Ratchet has 10 possible clicks.
Repeats of the same number do not advance the ratchet. Rolls outside the
particular collection do not affect the ratchet.

Ratchet bets pay out on the number of clicks achieved before 7-out or
when the point is made.  Establishing the initial point does not count
as a click, however making the point later is counted as a click.  Pay
outs are made at the time of 7-out, point, user's decision to remove the
bet, or reaching the final tier. As a bonus, if all the Ratchet clicks
in a series, called a cluster, were attained without any repeat numbers
from their respective number collection (a series known as a Royal
Cluster), then a larger payout is given.

### Ratchet Bet Rules

- Player does not need to have an active point bet.
- A Ratchet bet is accepted only on come-out rolls.
- It survives a come-out roll according to normal PassLine rules, so it
  wins on 7-11 and it comes off the table, loses on 2,3,12 and it comes
  off the table, otherwise point is established and Ratchet click
  counting starts.
- Ratchet bets can be removed any time and bet amount is returned to
  player.
- At time of removal, if a Ratchet bet achieved a pay out it will be
  paid.
- Ratchet bets cannot be set to off and on.
- Ratchet bets can not be increased or reduced.
- If Ratchet bet reaches the top tier, the bet is resolved, paid, and
  comes off the table.

**Rainbow Ratchet Pays Outs**

- 5 clicks pays X to Y
- 6 clicks pays X to Y
- 7 clicks pays X to Y
- 8 clicks pays X to Y
- 9 clicks pays X to Y
- 10 clicks if point is made last, pays X to Y
- Royal Cluster, same as previous but no repeats, pays X to Y

**Point Ratchet Pay Outs**

- 3 clicks pays X to Y
- 4 clicks pays X to Y
- 5 clicks pays X to Y
- 6 clicks if point is made last, pays X to Y
- Royal Cluster, same as previous but no repeats, pays X to Y

**Edge Ratchet Pays Outs**

- 2 ticks pays X to Y
- 3 ticks pays X to Y
- 4 ticks pays X to Y
- 5 ticks if point is made last, pays X to Y
- Royal Cluster, same as previous but no repeats, pays X to Y

## Earlier Thinking on Progressive Bets

### Royal Craps Progressive Bets: five related bets

Royal Craps would offer a family of progressive bets with its own rules.
Each is **one wager with tiers**. It pays for the highest tier reached and
loses if the lowest tier is not reached.

| Bet | Counts | Ends on | Tiers |
|---|---|---|---|
| **Rainbow** | Different point numbers hit after the point. Repeats are allowed but add nothing. | Seven-out, or the point is made | 3, 4, 5 different numbers |
| **Straight** | Different point numbers hit after the point, in a row with no repeats. | Seven-out, the point is made, or any repeat of a number already hit | 3, 4, 5 different numbers |
| **Carousel** | Total hits of any point number after the point, repeats counted. | Seven-out, or the point is made | 5, 6, 7, 8, 9, 10 hits |
| **Point Streak** | Pass line points made in a row by the current shooter. | Seven-out only | 2, 3, 4, 5 points |
| **Flush Streak** | Hits of one chosen number after the point. | Seven-out, or the point is made | 2, 3, 4, 5 hits |

Notes on the definitions:

- **Rainbow vs Straight.** The same idea, with and without tolerance for
  repeats. Rainbow forgives a repeated number, Straight ends the bet.
- **Carousel** counts every hit of the five non-point numbers, including
  repeats, so its top tiers need a long hand.
- **Point Streak** is the only bet that spans more than one point. Come-out
  naturals and craps are neutral. Only making a point advances the streak,
  and only a seven-out ends it.
- **Flush Streak** is a single bet where the player picks a number
  (4, 5, 6, 8, 9 or 10) and the tier is how many times it is hit. That is
  six bets with four tiers each, not twenty-four separate bets.

### Chances

Worked out exactly for fair dice. Assumptions: the bet is placed before the
come-out, naturals and craps on the come-out are no action, and each point is
weighted by how often it is established. "At least" means that tier or
better.

**Rainbow, Straight, Carousel, Point Streak**

| Bet | Tier | Chance of reaching at least |
|---|---|---|
| Rainbow | 3 different | 5.85% |
| | 4 different | 1.31% |
| | 5 different | 0.15% |
| Straight | 3 in a row | 13.5% |
| | 4 in a row | 3.48% |
| | 5 in a row | 0.44% |
| Carousel | 5 hits | 12.8% |
| | 6 hits | 8.56% |
| | 7 hits | 5.71% |
| | 8 hits | 3.82% |
| | 9 hits | 2.56% |
| | 10 hits | 1.72% |
| Point Streak | 2 points | 16.5% |
| | 3 points | 6.70% |
| | 4 points | 2.72% |
| | 5 points | 1.10% |

Only about 40.6% of established points are made, which is why Point Streak
is lower than the pass line's 49% overall win rate suggests. The chance of
a Rainbow or Straight tier varies by point by about 6% either way (the
6 and 8 are the lowest, the 4 and 10 the highest), small enough for one flat
payout.

**Flush Streak**, chance that the chosen number is hit at least N times
before a seven or the point, when the point is a different number:

| Chosen number | 2 hits | 3 hits | 4 hits | 5 hits |
|---|---|---|---|---|
| 6 or 8 | 11.3% | 3.8% | 1.3% | 0.43% |
| 5 or 9 | 8.0% | 2.3% | 0.66% | 0.19% |
| 4 or 10 | 5.1% | 1.2% | 0.26% | 0.06% |

These differ enough that Flush Streak needs its own payout for each number,
which suits a per-bet entry in the table rules YAML.

### Draft payouts

Payouts are "for 1" (the stake is included). Each tier was given an equal
share of the return, for a house edge of about 10%, then rounded. Casino
side bets of this kind typically run higher than the main game. The edge is
a design choice, and the payouts are a starting point to tune.

| Bet | Tier | Draft payout |
|---|---|---|
| Rainbow | 3 / 4 / 5 different | 6 / 25 / 200 for 1 |
| Straight | 3 / 4 / 5 different | 3 / 10 / 67 for 1 |
| Point Streak | 2 / 3 / 4 / 5 points | 2.3 / 5.7 / 14 / 20 for 1 |
| Carousel | 5 / 6 / 7 / 8 / 9 hits | about 3.5 / 5 / 8 / 12 / 18 for 1 |

Carousel's 10-hit tier is open ended ("10 or more"), so the equal share
method gives it a lower payout than 9 hits. It needs a hand built ladder or
a cap. Flush Streak payouts are not drafted yet; the fair odds are roughly
the reciprocal of the chances above, less the house edge.

To recompute with a different edge, scale the return share per tier:
payout = (1 - edge) / (number of tiers) / (chance of exactly that tier).

### Open questions

1. **One wager with tiers, or separate wagers per tier?** The numbers above
   assume one wager that pays the highest tier reached.
2. **When can it be placed?** Lucky Shooter is placed before the come-out.
   Rainbow, Straight and Carousel can use one flat price either way. Flush
   Streak depends on the chosen number and the point (see 3).
3. **Flush Streak when the chosen number is the point.** This happens
   12 to 21% of the time and the bet could never win. Either allow the bet
   only after the point is established, or refund it. The chances above
   assume the number differs from the point.
4. **Straight's repeat rule.** The first repeat of any number already hit
   ends the bet. Confirm that this is intended.
5. **Point Streak and a new shooter.** The bet belongs to the current
   shooter. Decide what happens when the shooter changes.
6. **Overlap between Rainbow and Carousel.** Both end on the point or a
   seven. Consider trimming Carousel to 5 through 8 hits.
7. **Vegas jackpot.** The real game's top prize is all five other numbers
   and then the original point. It could be added as a bonus tier on
   Rainbow.
8. **Display.** Six bets, tiers and a per-shooter progress count (for
   example "Rainbow 2 of 3") need screen space, which is why this belongs
   with the GUI edition.

### Implementation notes

- One per-shooter tracker of the rolls after the point can feed all five
  bets. Each bet then only defines what it counts, what ends it, and its
  payout ladder.
- Payout ladders and tier lists belong in the table rules YAML. New optional
  rule keys are additive, so they do not need a `formatVersion` change.
- A release that adds these bets would be a minor version.

## Lucky Shooter Family Progressive Bets (AI written)

### 1. Overview

I would treat these as a **family of progressive, single-wager bets**,
rather than five entirely unrelated bet types.

The common concept is that a wager tracks progress toward a series of
increasingly valuable tiers. At the end of its qualifying sequence, it
pays exactly one award: the highest tier achieved. If the minimum tier
isn't achieved, the wager loses.

This gives RoyalCraps an opportunity to share much of the underlying
implementation.

### 2. The Five Bets

| Bet | Progress tracked | Qualifying tiers |
|---|---|---|
| Rainbow | Unique point numbers hit | 3, 4, 5 |
| Straight | Consecutive unique point numbers hit | 3, 4, 5 |
| Carousel | Total point-number hits, including repeats | 5–10 |
| Point Streak | Consecutive Pass Line points made | 2–5 |
| Flush Streak | Hits of one selected point number | 2–5 |

#### Individual Rules

- **Rainbow:** A repeated number doesn't advance progress or terminate the wager.
- **Straight:** A repeated number terminates the wager immediately.
- **Carousel:** Every point-number hit advances progress, regardless of which number.
- **Point Streak:** Only completed Pass Line points count. The shooter must make consecutive points without sevening out.
- **Flush Streak:** Only hits of the selected number count. Other point numbers don't advance progress.

### 3. Common Bet Lifecycle

All five bets share a common conceptual lifecycle:

1. **Wager accepted:** One wager is registered.
2. **Track progress:** Count qualifying events and determine the highest tier reached.
3. **Termination event:** The qualifying sequence ends.
4. **Settlement:** Pay the highest tier achieved, or lose the wager if the minimum tier wasn't reached.

An important implementation detail: reaching a tier does not necessarily
mean the wager should immediately settle. For example, Rainbow can reach
three unique numbers and continue toward four or five. The final award
is determined when its qualifying sequence ends.

### 4. Suggested Common Data Model

Avoid embedding five separate progress-tracking implementations in the
bet classes.

Conceptually, each bet needs:

```cpp
struct ProgressiveTier
{
    uint32_t threshold;
    Payout payout;
};

struct ProgressiveBetState
{
    uint32_t progress = 0;
    uint32_t highestTier = 0;
    bool completed = false;
};
```

The actual implementation would need additional state for individual bet
rules:

| Bet | Additional state |
|---|---|
| Rainbow | Bitset of six point numbers |
| Straight | Bitset of six point numbers |
| Carousel | None |
| Point Streak | Consecutive points made |
| Flush Streak | Selected point number |

For Rainbow and Straight, a six-bit bitset is particularly convenient
because craps has exactly six possible point numbers.

Tier definitions should be configurable through table
configuration/YAML, consistent with the existing TableRules approach.

### 5. Rule Details to Finalize

Several rule details should be made explicit before implementation.

### 5.1 When Does Tracking Begin?

Assumption: The shooter must first establish a point. The come-out roll
itself does not count toward any of these bets.

#### 5.2 Rainbow and Straight: What Happens When the Point Is Made?

Both terminate when the point is made. The point-making roll itself does
not count as a hit.

### 5.3 Point Streak: What Constitutes Consecutive Points?

Assumption: The shooter must establish a new point after each point is made.

For example:
- Shooter makes 6.
- Establishes a new point of 8.
- Makes 8.
- Has achieved a two-point streak.

#### 5.4 Flush Streak: What Happens When Another Point Number Is Rolled?

Assumption: It simply doesn't count. Only the selected number advances
the streak.

#### 5.5 What Happens When the Highest Tier Is Reached?

For example, Carousel reaches 10 hits.

Does the wager immediately pay the 10-hit odds and complete, or does it
remain active until the point is made or seven-out occurs?

Recommendation: Complete immediately upon reaching the highest tier,
unless the intention is to allow additional progress beyond the final
tier.

### 6. Architectural Recommendation for RoyalCraps

Introduce a conceptual `ProgressiveBet` family with shared tier
evaluation and payout logic, but leave individual event-processing rules
specific to each bet.

This fits the existing architecture:

- `Craps::Player` / `CrapsTable` remain responsible for game and bet evaluation.
- The bet itself maintains its progress.
- `TableRules` supplies the configured payouts.
- The bet produces the normal win/loss results and events.
- `DialogBetAmount` handles wager entry without needing to understand the progressive rules.

Keep these as individual `EnumBetName` entries rather than introducing
one generic bet name with a subtype. They are distinct wagers from the
player's perspective.

### 7. Future Considerations

This creates a reusable betting concept that could eventually
accommodate other progressive bets without requiring a redesign of the
betting engine.

The implementation should favor shared mechanics while preserving the
distinct rules and lifecycle of each wager.
