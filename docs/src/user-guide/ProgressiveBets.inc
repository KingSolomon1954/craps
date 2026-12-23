.. Conventions are the same as in Players.inc.

Progressive Bets
================

A progressive bet is a small bet that grows as a streak builds. You place a
wager, and the bet counts something, such as points made in a row or hits on
a number. The longer the streak, the more it pays. If the streak ends before
the lowest paying count, the wager is lost.

There are thirteen of them: PassLine Run, DontPass Run, Natural Run, Craps
Run, Field Run, DontField Run, Place Run, DontPlace Run, Hardway Run and
Easyway Run, and the three Ratchets: Point, Edge and Rainbow. The full rules,
the payouts and the chances are in the Progressive Bets design note.

Placing one
-----------

Press ``b`` for the *Betting Menu*, then ``v`` for the *Progressive Menu*.
Pick a bet, and a number if the bet takes one. Enter the wager. Wagers run
from $5 to $99, unless the table says otherwise (it can only lower the top).
The prompt lists what each count pays. Press ``q`` at the prompt to save the
bet to QuickBets.

PassLine Run, DontPass Run and the three Ratchets can only be placed on a
come-out roll. The others can be placed at any time betting is open, but some
of them may not count on a come-out roll. Betting tells you when a bet is
refused and why.

Changing and removing
---------------------

Until its first roll, a progressive bet is like any other bet. Choose it
again and enter a new wager to replace the old one, or remove it and your
money comes back whole. Undo and Last Fill work with progressive bets too.
After the first roll the bet is fixed until it ends.

Watching them
-------------

Press ``v`` in the *View Menu* for the Progressive Bets window. Each Run or
Ratchet is a row of boxes, with the wager first and then a box for each
count. The numbers that counted are filled in as they happen, and the tiers
that pay are in color. A note beside the name says how many counts are left
to the next tier. The bets that take a number are in tables, with a filled
circle for each count reached. Press ``p`` there for the payouts. Here's a
sample screen:

.. figure:: /images/pub/SampleScreenShot-ProgressiveBets.png
   :alt: Progressive Bets

   **Figure:** Progressive Bets Status Display

The player area shows how many progressive bets the player has.

Buddies
-------

A buddy's plan can hold progressive bets. See the Buddy Automation chapter of
the design document.
