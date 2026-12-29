Hands
^^^^^

* The hands rest on the rail at the player's seat. To bet, a hand reaches from
  there to the location, leaves the chips, and goes back.
* **The buddies bet at the same time.** Their hands move together, each
  starting a moment after the one before, so five buddies take little longer
  than one. The hands of one buddy still make that buddy's bets in turn, and a
  buddy with many bets makes them faster.
* **There is one croupier**, a pair of hands from the far rail. It does one
  thing at a time.
* One set of hand drawings is tinted and turned for every seat.

A bet counts from the moment the engine accepts it, not from when the hand
arrives. If the user rolls while hands are still moving, the moves finish at
once, so an animation never holds up the game.

Dice
^^^^

* The engine picks the dice, and the animation has to end on them. So the
  throw is a prepared path with some variation, and there is no physics
  engine.
* A window opens over the table for the throw, and closes a moment after the
  dice land. The user can move it, and it opens in the same place next time.
* The throw should be more appealing than dice that only change faces. Each
  shooter gets ready and throws in a way of its own.
* The console's animation speed setting, including Off, applies to the GUI as
  well.

After a Roll
^^^^^^^^^^^^

The dice land, the window closes, and the croupier works in the order a casino
uses:

#. The ON marker moves, or turns to OFF, if the point changed.
#. The croupier collects every losing bet, from all the players, one location
   after another. A sweep takes all the losing chips in a location.
#. Only then does the croupier pay the winners, one location after another.
#. Come and Don't Come bets move to their numbers.

A balance changes when its chips move, not before.

The buddies do not wait for the croupier to finish. A buddy can bet again as
soon as that buddy's own bets have been collected, paid and moved, while the
croupier is still busy with the others. The user can also bet and roll at any
time. A roll finishes everything that is still moving at once.

The countdown to a buddy's roll starts when the croupier is done.

Animation Settings
^^^^^^^^^^^^^^^^^^

The dice, the croupier and the players' hands each have a speed setting, with
the same choices as the console's Animation Speed: Off, Fast, Normal and Slow.
The dice use that setting itself, ``animation.speed``. The other two are new
and are kept in the same way.

.. list-table::
   :header-rows: 1
   :widths: 30 14 14 14 28

   * - Setting
     - Slow
     - Normal
     - Fast
     - Off
   * - Croupier, ``animation.croupier``
     - 6 s
     - 4 s
     - 2 s
     - No hands. Losing chips vanish and winnings appear at once.
   * - Players' hands, ``animation.hands``
     - 3 s
     - 2 s
     - 1 s
     - Hands stay on the rail. Chips appear at once.

The times are the longest the whole job may take: everything the croupier
collects, pays and moves after one roll, and all the bets the buddies make
after it. With little to do it takes less. With more to do each move is
quicker, so the limit always holds. The times are a first guess, to be set by
playing.

The settings change only what is drawn. The order stays the same, and with
everything Off the results simply appear when the dice land.

Keeping the Result Secret
^^^^^^^^^^^^^^^^^^^^^^^^^

The engine resolves the whole roll before the dice are seen to move. Anything
that reads the model during the throw gives the result away. A progressive
window that stays open would show bets advance and disappear while the dice
are still in the air. Pausing does not prevent that, because the user can roll
with a window open. So the GUI does not depend on pausing:

* The GUI keeps a **shown table**: a copy of the point, the shooter, the
  players and their balances, every bet with the progressive counts, the
  house's numbers and the roll history.
* Everything on the screen is drawn from the shown table: the felt, the seats,
  the strip, every window that can stay open, and the tips. None of them reads
  the model.
* The copy is made on the event thread, after a change is complete, and is
  queued for the GUI thread like an event. No lock is needed, and the GUI never
  sees half of a change.
* From the start of the throw until the dice land, new copies are held and the
  shown table does not change. Then the croupier's moves bring it up to date
  one step at a time.
* The statistics screens read the model, since they are too large to copy.
  They pause the countdown and cannot be opened while the dice are in the
  air, and the dice cannot be rolled while one is open.

``Gui::ShownTable`` is the shown table and ``Gui::copyTable()`` makes the copy.
``Gui::TableWatcher`` calls it on the event thread after each change, and gives
the GUI thread the newest one. ``Gui::copyOffers()`` adds what the user can bet
at each location, with the limits and last fills. The single progressive bets are not in it yet,
only their number and total. Nothing is held yet, since there is no throw to wait for.

One place holds back the results, so a window added later cannot give a roll
away by mistake. A unit test can start a throw, change the model, and check
that the shown table has not changed.

Open Questions
^^^^^^^^^^^^^^

These ideas are not decided.

* Whether a stick collects the dice after a roll and moves them to the
  shooter.
* Where the artwork and sounds come from, and their licenses.
* How much of the code that holds a roll's results can be shared with the
  console.
