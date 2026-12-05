## New Features / Enhancements

### All time Bests
- Top n players (winnings)
-- name, winnings, num sessions, play time
-- name, winnings, num sessions, play time
- Top Shooters
-- top n longest shooter rolls ever
-- name, date, num rolls, duration
-- name, date, num rolls, duration

### Sounds on/off
- master on/off
- dice rolling
- players sounds
1- croupier sounds
- background music/noise

### Betting Automation Last Stage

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
