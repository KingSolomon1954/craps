## Royal Craps Progressive Bets

A family of side bets that pay according to streaks of wins, or to how a
point cycle develops. Planned for the GUI edition, where there is room on
the layout for them.

Progressive bets come in two families:

**Run Bets** count consecutive results or hits: points made, naturals,
Field wins, hits of a number before a seven.

**Ratchet Bets** count the different numbers rolled during one point cycle.
The wager settles when that cycle ends or the player removes it.

Every progressive bet is a **single wager with tiers**. It pays exactly one
award, the highest tier achieved. If the lowest tier is not reached, the
wager loses.

### Rules that apply to every progressive bet

These are stated once. Each bet below lists only what is different.

- **Payouts** are written "X to 1". The player keeps the wager and wins X
  times it.
- **Placing.** Counting starts when the bet is placed, and anything that
  happened earlier is forfeited. Natural, Craps, Place, DontPlace, Hardway,
  Easyway, Field and DontField Runs may be placed at any time. A bet placed in
  the middle of a point cycle has the same odds as one placed at its start,
  because every roll is independent.
  **PassLine Run, DontPass Run and the Ratchets can be placed only on a
  come-out roll, and are rejected at any other time.** Their odds depend on
  which point is on, and a player who can see the point can pick only the
  favorable ones (see "Placement and removal check"). Placed on a come-out,
  the bet is on the table at once, like any other bet. The come-out rolls do
  nothing to it, and it starts counting with the first point established
  after that.
- **Working on the come-out.** A Run that tracks an ordinary bet follows that
  bet's rule for the come-out roll, so the defaults match the ordinary bets:
  Place Run and DontPlace Run are off on the come-out (a come-out 7 does not
  end them and a come-out roll of the number does not count), and Hardway Run
  and Easyway Run are on, as hardways are. A table can change any of the four. Field
  Run, like the Field bet, always works. Natural Run and Craps Run only count
  come-out rolls, by definition. The chances do not depend on this setting,
  since every counted roll has the same odds either way. It only changes how
  long a bet lasts.
- **Come-out rolls are no action** for PassLine Runs, DontPass Runs and the
  Ratchets. A natural, a craps, or a 12 does not win, lose or push the
  progressive wager. The bet stays on the table, and counting begins when a
  point is established. That
  keeps these bets from hiding a Pass Line bet inside them, and it makes the
  tiers mean what they say.
- **One at a time.** A player may hold one of each kind of progressive bet,
  and for bets on a number, one of each kind per number. A bet and its
  opposite (for example Place Run and DontPlace Run) are independent and
  may be up at the same time.
- **Changing a bet.** Until a bet has been through its first roll, it is as
  free to change as any other bet. Making the same bet again replaces its
  wager with the new one, up or down (the new wager must be one the table
  allows), the player may take it down and get the wager back whole whatever
  its kind, and each of those can be undone. From its first roll, whatever
  the roll did to it, the bet is fixed until it ends.
- **On the table.** Progressive bets count with the player's and the table's
  bets on the table, in number and in amount. A message tells the player when
  a bet that goes on reaches a payout tier.
- **Last fill and QuickBets.** The wager prompt starts with the wager of the
  bet as it is, if the bet can still be changed, otherwise with the last
  wager used for that bet and number. Progressive bets can be saved in
  QuickBets entries along with ordinary ones, with `q` in the wager prompt
  (the bet is saved, not placed), and applying an entry places them last. In
  the player's file they are written with a `progressive:` key in place of
  `betName`. A QuickBets entry or a last fill saved by this version can be
  read by an older one, which skips the progressive lines.
- **The status window** (View, `v`) shows every progressive bet, the player's
  or not. A Run or Ratchet is a row of boxes: the amount, then a box for each
  count up to the top tier. Counts below the lowest tier pay nothing but have
  to be got through, so they share the amount box. The numbers that counted
  fill the boxes in order, and a tier reached is in bold. The bets that take a
  number (Place, DontPlace, Hardway and Easyway Run) are a table with a row
  for each number and a column for each count; a filled circle is a count
  reached, and the counts that pay nothing are dimmed. `$--` is an empty
  amount. The amount field is two digits, which is why the default maximum
  wager is $99; a wager over $99 shows as `99+`. `p` shows what every bet
  pays at this table.
- **Player area.** In the one-player view the right of the Field area is a
  small box, "Progressive Bets" over the player's count ("0 bets", "1 bet",
  "3 bets"). The count is read each time the window is drawn.
- **Wager limit.** The status window's amount field is two digits, so the
  wager maximum is held to $99. A table file that says more is cut to $99
  when it is read.
- **Results.** A decided progressive bet counts as a bet won or lost in the
  player's and the table's statistics and in the last roll totals, like any
  other bet. A win counts the profit and a loss counts the wager. The
  statistics name the bets "PassLineRun", "PlaceRun6" and so on. A bet the
  player took down with no tier reached is not a decision.
- **Removal.** The player may remove a bet between rolls. Below the lowest
  tier, the wager is returned. At or above it, the tier achieved is paid
  (holding is never worse than removing there, so this is for convenience).
  **Exception:** once the point is on, a PassLine Run, DontPass Run or
  Ratchet that is below its lowest tier cannot be removed until the next
  come-out roll (a Ratchet's cycle ends before that). A removal that is
  refused says why. See "Placement and removal check".
- **Cap.** Each bet has a top tier. Reaching it pays the bet at once and it
  comes off the table.
- **Table rules** set, for each bet: the minimum and maximum wager, the tiers
  offered, the payout of each tier, and a maximum win. A table may offer
  fewer tiers than the ones listed here.
- **Not saved.** Like every other bet, progressive bets are not saved between
  games. Nothing about them goes into a player's saved files, so the file
  formats do not change.

### Run Bets

#### 1. PassLine Run and DontPass Run

Count points won by the shooter across several points. The bet does not
need a Pass Line or Don't Pass bet.

- **PassLine Run** counts consecutive points made. Each point made adds 1 and
  the bet stays up. A seven-out ends the bet and pays the highest tier.
- **DontPass Run** counts consecutive seven-outs, with a point made ending
  the bet and paying the highest tier.
- The come-out roll after each point is made or a seven-out is no action, as
  above.
- The bet is placed on a come-out roll and starts counting with the first
  point established after that.
- **Tiers.** PassLine Run: 3 to 6 points, capped at 6. DontPass Run: 3 to 10
  points, capped at 10. A DontPass point is won much more often than a
  PassLine point, so its ladder is longer.
- **Royal Run.** If the first six points were won on six different point
  numbers, the bet pays the Royal Run payout instead of the 6-point tier.
  Once earned, it is the least the bet will pay, even if a DontPass Run goes
  on to higher tiers.

#### 2. Natural Run and Craps Run

Count consecutive come-out rolls of a kind. They are placed at any time, but
only count come-out rolls, so a bet placed in the middle of a point cycle is
on the table but unaffected until the next come-out roll, its first chance to
count.

- **Natural Run** adds 1 for each come-out roll of 7 or 11. Any other
  come-out roll (2, 3, 12 or a point number) ends the run.
- **Craps Run** adds 1 for each come-out roll of 2 or 3. A 12 is a push, as
  on the Don't side: it adds nothing and does not end the run. Any other
  come-out roll (7, 11 or a point number) ends it.
- When the run ends, the highest tier is paid. If the first come-out roll
  after placement does not count, the bet loses.
- **Tiers.** Natural Run: 1 to 4, capped at 4. Craps Run: 1 to 3, capped at 3.
  Tier 1 pays even money, 1 to 1.

#### 3. Place Run and DontPlace Run

The player picks 4, 5, 6, 8, 9 or 10. Both are placed at any time. Whether
they work on the come-out follows the table's rule for the ordinary bet
(Place bets are off on the come-out by default, so these are too; DontPlace
follows Place).

- **Place Run** adds 1 each time the chosen number is rolled. A 7 ends it
  (a come-out 7 only if the bet works on the come-out).
- **DontPlace Run** adds 1 for each roll of one of the other five point
  numbers. Repeats count. A 7 or the chosen number ends it.
- Other numbers have no effect.
- **Tiers.** Place Run: 1 to 4 hits, capped at 4, paid per number. DontPlace
  Run: 6 to 9 hits, capped at 9, paid per number.

#### 4. Hardway Run and Easyway Run

The player picks 4, 6, 8 or 10. Both are placed at any time. Whether they
work on the come-out follows the table's rule for the ordinary Hardway bet
(hardways are on by default, so these are too; Easyway follows Hardway).

- **Hardway Run** adds 1 each time the chosen number is rolled the hard way.
  A 7, or the chosen number rolled the easy way, ends it.
- **Easyway Run** adds 1 each time the chosen number is rolled the easy way. A
  7, or the chosen number rolled the hard way, ends it.
- **Tiers.** Hardway Run: 1 to 3 hits, capped at 3. Easyway Run: 1 to 4 hits,
  capped at 4. Both are paid for 4 and 10 and for 6 and 8 separately.

#### 5. Field Run and DontField Run

Placed at any time.

- **Field Run** counts consecutive Field wins (2, 3, 4, 9, 10, 11, 12). The
  first roll that is not a Field win ends it.
- **DontField Run** counts consecutive rolls of 5, 6, 7 or 8. The first
  Field win ends it.
- **Tiers.** Field Run: 3 to 7 wins, capped at 7. DontField Run: 3 to 10,
  capped at 10, since a Field loss is more likely than a win.

### Ratchet Bets

A Ratchet counts the different numbers rolled in one point cycle, each one a
**click**. Each Ratchet has a **collection** of numbers:

| Ratchet | Collection |
|---|---|
| **Rainbow Ratchet** | 2, 3, 4, 5, 6, 8, 9, 10, 11, 12 |
| **Point Ratchet** | 4, 5, 6, 8, 9, 10 |
| **Edge Ratchet** | 2, 3, 11, 12 |

The Rainbow collection is the Point and Edge collections together.

- Rolling a number in the collection for the first time since its point was
  established is one click. Repeats do not add clicks. Numbers outside the
  collection have no effect.
- The point's own number can only click by being **made**. Making the point
  is one click and ends the cycle. Establishing the point is not a click.
  For the Edge Ratchet, which has no point numbers, making the point is
  still one extra click.
- A seven-out also ends the cycle.
- When the cycle ends, the highest tier is paid. The bet then comes off the
  table.
- **Placing.** Only on a come-out roll. The come-out roll is no action, and
  the bet stays on the table and starts counting at the first point
  established.
- **Royal Cluster.** If every click was gained without any number of the
  collection being rolled twice, and the point was made last, the Royal
  Cluster payout replaces the top tier.

| Ratchet | Tiers (clicks) | Top tier |
|---|---|---|
| Rainbow | 5, 6, 7, 8, 9, 10 | 10 clicks: all nine other numbers and then the point |
| Point | 3, 4, 5, 6 | 6 clicks: all five other points and then the point |
| Edge | 2, 3, 4, 5 | 5 clicks: all four and then the point |

#### Rainbow Jackpot

The Rainbow Ratchet's Royal Cluster is a **Jackpot**. It is about 1 in
700,000, much rarer than the top tier (1 in 3,144), so it should pay much
more than the top tier. The Jackpot payout is a table rule.

Its cost to the house, as a share of the wager returned, is the payout times
the chance, 1.43 in a million:

| Jackpot pays | Costs about |
|---|---|
| 2 times the top tier (about 800 to 1) | 0.1% |
| 5,000 to 1 | 0.7% |
| 10,000 to 1 | 1.4% |
| 25,000 to 1 | 3.6% |
| 50,000 to 1 | 7.1% |

A Jackpot of only double the top tier would almost not register, even though
it is 220 times rarer. A fixed 10,000 to 1 is a large, easily advertised
number for a cost of about 1.4%. The table's maximum win still caps it. A
later alternative is a true progressive meter: a small cut of each Rainbow
wager feeds a pool, shown on screen, that the Jackpot pays out and then
reseeds. That needs the pool saved with the table.

### Chances

Worked out for fair dice. Since come-out rolls are no action, every number
here is the chance of reaching at least that tier, counted from the moment a
point is established (or the bet placed, for bets that count from the moment they are placed).
"1 in N" is the chance of the top tier or bonus.

| Bet | Tier chances |
|---|---|
| PassLine Run | 3 points 6.70%, 4: 2.72%, 5: 1.10%, 6: 0.45%. Royal Run 1 in 20,072 |
| DontPass Run | 3: 20.95%, 4: 12.44%, 5: 7.39%, 6: 4.39%, 7: 2.61%, 8: 1.55%, 9: 0.92%, 10: 0.55%. Royal Run 1 in 1,549 |
| Natural Run | 1: 22.2%, 2: 4.94%, 3: 1.10%, 4: 0.24% |
| Craps Run | 1: 8.57%, 2: 0.74%, 3: 0.063% (1 in 1,588) |
| Field Run | 3: 8.78%, 4: 3.90%, 5: 1.73%, 6: 0.77%, 7: 0.34% |
| DontField Run | 3: 17.2%, 4: 9.5%, 5: 5.3%, 6: 2.9%, 7: 1.6%, 8: 0.91%, 9: 0.50%, 10: 0.28% |
| Rainbow Ratchet | 5 clicks 14.1%, 6: 7.3%, 7: 3.2%, 8: 1.1%, 9: 0.26%, 10: 0.032% (1 in 3,144). Royal Cluster 1 in 699,680 |
| Point Ratchet | 3: 29.1%, 4: 14.2%, 5: 5.2%, 6: 1.0% (1 in 100). Royal Cluster 1 in 1,688 |
| Edge Ratchet | 2: 21.7%, 3: 5.9%, 4: 1.1%, 5: 0.11% (1 in 922). Royal Cluster 1 in 2,795 |

**Place Run** (hits before a 7)

| Number | 1 hit | 2 hits | 3 hits | 4 hits |
|---|---|---|---|---|
| 6, 8 | 45.5% | 20.7% | 9.4% | 4.3% |
| 5, 9 | 40.0% | 16.0% | 6.4% | 2.6% |
| 4, 10 | 33.3% | 11.1% | 3.7% | 1.2% |

**DontPlace Run** (rolls of the other point numbers before a 7 or the
chosen number)

| Number | 6 hits | 7 hits | 8 hits | 9 hits |
|---|---|---|---|---|
| 6, 8 | 6.5% | 4.1% | 2.6% | 1.6% |
| 5, 9 | 8.8% | 5.9% | 3.9% | 2.6% |
| 4, 10 | 11.8% | 8.2% | 5.8% | 4.0% |

**Hardway Run and Easyway Run**

| Number | Hardway: 1 hit | 2 hits | 3 hits | Easyway: 1 hit | 2 hits | 3 hits | 4 hits |
|---|---|---|---|---|---|---|---|
| 6, 8 | 9.1% | 0.83% | 0.075% | 36.4% | 13.2% | 4.8% | 1.7% |
| 4, 10 | 11.1% | 1.23% | 0.14% | 22.2% | 4.9% | 1.1% | 0.24% |

### Payouts at a 1.5% house edge

All payouts are "X to 1": the player keeps the wager and wins X times it.
They were set so that a player who holds each bet until it ends loses 1.5%
of the wager on average (the realized edge of every ladder is within 0.03% of
that). Each ladder pays the same fraction of the fair odds of reaching its
tier, scaled to hit the edge, and then rounded. Fractions are normal: tier 1
of a likely bet pays little more than the returned wager, and the top tiers
carry most of the return. A table can scale or replace any ladder.

**Run Bets that depend on the point**

| Bet | Tier payouts (to 1) |
|---|---|
| PassLine Run | 3 pts: 4.7, 4 pts: 11, 5 pts: 29, 6 pts: 74; Royal Run: 710 |
| DontPass Run | 3: 0.7, 4: 1.3, 5: 2.4, 6: 4.1, 7: 7, 8: 12, 9: 20, 10: 35; Royal Run (least paid once earned): 150 |

**Natural Run, Craps Run, Field Run, DontField Run**

| Bet | Tier payouts (to 1) |
|---|---|
| Natural Run | 1: 1, 2: 4.6, 3: 21, 4: 96 |
| Craps Run | 1: 1, 2: 58, 3: 685 |
| Field Run | 3: 3.1, 4: 7, 5: 16, 6: 38, 7: 81 |
| DontField Run | 3: 1, 4: 2, 5: 3.7, 6: 6.8, 7: 12, 8: 23, 9: 40, 10: 74 |

Natural Run and Craps Run tier 1 is fixed at 1 to 1, as specified; the other tiers carry the rest of the return.

**Place Run** (hits)

| Number | 1 | 2 | 3 | 4 |
|---|---|---|---|---|
| 6, 8 | 0.29 | 0.94 | 2.3 | 5.5 |
| 5, 9 | 0.36 | 1.3 | 3.6 | 9.2 |
| 4, 10 | 0.51 | 2 | 6.3 | 19 |

**DontPlace Run** (hits)

| Number | 6 | 7 | 8 | 9 |
|---|---|---|---|---|
| 6, 8 | 6.7 | 11 | 18 | 26 |
| 5, 9 | 4.9 | 7.3 | 11 | 18 |
| 4, 10 | 3.4 | 5.2 | 7.8 | 12 |

**Hardway Run** (hard hits) and **Easyway Run** (easy hits)

| Number | Hardway 1 | 2 | 3 | Easyway 1 | 2 | 3 | 4 |
|---|---|---|---|---|---|---|---|
| 6, 8 | 3.3 | 39.3 | 434 | 0.45 | 1.7 | 4.8 | 13 |
| 4, 10 | 2.6 | 25 | 250 | 0.85 | 4.8 | 22 | 100 |

**Ratchets**

| Ratchet | Tier payouts (to 1, by clicks) | Bonus |
|---|---|---|
| Rainbow | 5: 1.2, 6: 2.4, 7: 6, 8: 18, 9: 74, 10: 630 | Jackpot: 10,000 |
| Point | 3: 0.52, 4: 1.3, 5: 4, 6: 20 | Royal Cluster: 240 |
| Edge | 2: 0.46, 3: 1.8, 4: 12, 5: 130 | Royal Cluster: 1,100 |

The Rainbow Jackpot is the fixed 10,000 to 1 chosen earlier. The PassLine Royal
Run is about ten times its 6-point tier, and the Point and Edge Royal Clusters
about ten times their top tier. The DontPass Royal Run is 150 to 1, about four
times its top tier. Its Royal is far likelier (1 in 1,549 against 1 in 20,072
for PassLine), and it costs about 9.7% of the return, which lowers the other
DontPass tiers slightly. The multiples are tunable. A
larger multiple is paid for by lowering the other tiers.

### Placement and removal check

A progressive bet that can be removed for its wager is a free option, so each
ladder was also checked against a player who plays it as well as possible:
places only when the odds favor them, and removes a bet whenever holding it is
worth less than the wager. The "value" of a bet is what a player expects to
get back per unit wagered under that best play. It is never below 1.0,
because the player can always remove the bet at once. A value above 1.0 is a
player edge.

Bets whose odds do not depend on the point (Natural, Craps, Place, Don't
Place, Hardway, Easyway, Field and DontField Runs) are safe as written: their
value is exactly 1.0, so the best a perfect player can do is not to play.

**PassLine Run, DontPass Run and the Ratchets are not safe as first
drafted.** Their odds depend on the point. The ladders above were priced for
a randomly drawn point, but a player who sees the point can decline the bad
ones:

| Bet | Return expected if held to the end, by point (4/10, 5/9, 6/8) | Best-play edge if placed on the come-out but removable anytime | Best-play edge if placed with the point known |
|---|---|---|---|
| PassLine Run | 82%, 97%, 109% | 3.9% | 9.3% |
| DontPass Run | 112%, 99%, 89% | 3.1% | 12.5% |
| Rainbow Ratchet | 131%, 100%, 78% | 7.8% | 31.1% |
| Point Ratchet | 114%, 100%, 88% | 3.6% | 14.3% |
| Edge Ratchet | 105%, 100%, 93% | 1.3% | 5.1% |

For example, a Rainbow Ratchet placed only when the point is 4 or 10 returns
131% on average, because a point that is hard to make leaves more rolls for
new numbers. A PassLine Run placed only on a 6 or 8 returns 109%. Removing a
bet whose point has turned out to be unfavorable adds the smaller edges in
the middle column.

**The rules above close both holes**, and the check confirms it: with them,
the value of every bet is exactly 1.0, so there is no way to beat the house.

1. These bets can be placed only on a come-out roll, and they start counting
   at the next point established, so a player never chooses to start on a
   known point.
2. Once the point is on, they cannot be removed below the lowest tier. They
   can be removed on any come-out roll, including before the first point is
   established.

A per-point payout ladder would be an alternative that also allows starting
on a known point, but it needs a ladder for each point group and does not
cover PassLine Run and DontPass Run, whose later points are unknown.

The check is a unit test (see Implementation notes). It exercises the same
engine the game uses, so a change to a ladder or a rule that opens a hole fails
the build.


### Names

| Name | Counts |
|---|---|
| Run Bets, Ratchet Bets | the two families (the word "Royal" is kept for the bonuses) |
| Royal Run | PassLine and DontPass Run bonus: six points, six different numbers |
| Royal Cluster | Ratchet bonus: no number rolled twice |
| Jackpot | the Rainbow Ratchet's Royal Cluster |
| Natural Run, Craps Run | 7/11 and 2/3 on come-out rolls (formerly Comeout and No-Comeout) |
| DontPlace Run, Easyway Run, DontField Run | formerly No-Place, No-Hardway, No-Field |

Names are written without spaces or apostrophes, in the menu, the windows, the
documentation, the YAML and the code: PassLine Run, DontPass Run, Natural Run,
Craps Run, Field Run, DontField Run, Place Run, DontPlace Run, Hardway Run,
Easyway Run, Point Ratchet, Edge Ratchet and Rainbow Ratchet.

### Implementation notes

- One engine with parameters can serve every bet. Each bet defines: when it
  counts (which rolls), what ends it, its tiers and cap, and its bonus if
  any.
- Payout ladders, caps, the Jackpot and the maximum win belong in the table
  rules YAML. New optional keys are additive, so they do not need a
  `formatVersion` change.
- The payout tables, and the placement and removal check, were produced by a
  short exact calculation over the states of each bet (hits so far, point on,
  numbers clicked). The same calculation is a unit test that drives the real
  engine through every roll, and runs whenever a ladder or a rule changes:
  every bet's best-play value must be 1.0, and every ladder must return its
  1.5% house edge to a player who holds to the end, within 0.03%.
- Payouts are stored as hundredths of a wager ("4.7 to 1" is 470), so tier
  payouts are exact and the engine uses no floating point to settle a bet.
- The engine is a pure state machine in lib-craps. It knows the wager only as
  a number it hands back, and takes the dice, the point before the roll and
  whether the Place, DontPlace, Hardway and Easyway Runs work on the come-out.
  The table, bank and player code settle the money.
- Table rules take an optional `progressive:` key. Every field is optional and
  a table without the key gets the defaults shown:

  ```yaml
  progressive:
    minimum: 5           # wager limits for every progressive bet
    maximum: 99
    increment: 1
    worksOnComeOut:      # count come-out rolls? (defaults shown)
      PlaceRun: false
      DontPlaceRun: false
      HardwayRun: true
      EasywayRun: true
    ladders:             # replaces the standard ladder (default: none)
      NaturalRun:        # or a kind and number, "PlaceRun6", for that number
        tiers:
          - { count: 1, centi: 100 }   # hundredths of the wager: 100 = 1 to 1
          - { count: 4, centi: 9600 }
        royal: 0         # Royal Run, Royal Cluster or Jackpot, if the bet has one
  ```

- Winnings are paid in whole dollars, rounded down, so rounding never favors
  the player. It does favor the house on small wagers. Measured over every
  bet and number with the standard ladders, the house edge for a player who
  holds to the end is at least 1.5% at every wager, and at most about 6% at
  $5, 4% at $7 to $10 and 3% at $15. The Place, Hardway and Easyway Runs
  (small low tiers) are the ones that suffer; the Runs with big first tiers
  stay near 1.5%. Rounding to the nearest dollar instead would let a player
  who picks his wager size beat the house (by up to 9% at $1), so it is not
  used. That is also why the default minimum is $5 and not $1: at $1 the
  house edge ranges up to 23%. A table may raise the minimum to cut the edge
  further, or lower it knowing what it costs.
- A release that adds these bets would be a minor version.
