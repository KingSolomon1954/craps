.. Conventions are the same as in Statistics.inc: **bold** for the first use
.. of a defined term, *italic* for emphasis, ``literal`` for file names,
.. settings and commands, and Notes for things that commonly surprise people.

Players
=======

At |AppName| you play as one **player**. Your player has a name, a bank,
and statistics that are kept from one visit to the next. You can have as
many players as you like, and you can play as any of them, one at a time.

Other players can sit at the table with you. These are **buddy players**:
they come with the game, they bet on their own, and you can watch how they
do. A buddy player is not a player you can become; buddies are described
at the end of this section.

Everything in this section is in the *Player Menu*. Press ``C`` for
the Control menu, then ``p``.

.. list-table::
   :header-rows: 1
   :widths: 30 70

   * - Key
     - What it does
   * - ``l``
     - **List Players** shows the players you can play as, each with a short
       description. The one you are playing now is marked ``(you)``.
   * - ``s``
     - **Switch to Player** changes who you play as.
   * - ``r``
     - **Rename Player** changes the name of the player you are playing as.
   * - ``c``
     - **Create New Player** asks for a name and a short description, then
       makes a new player.
   * - ``d``
     - **Delete Player** deletes a player you are not playing as.
   * - ``b``
     - **List Buddies** shows the buddy players, with their descriptions,
       and which are at the table.
   * - ``j``
     - **Buddy Joins Table** seats a buddy player at the table.
   * - ``k``
     - **Buddy Leaves Table** sends a buddy player away from the table.

Choosing From a List
--------------------

Players are listed with their descriptions, like this:

.. code-block:: text

   ┌────────────────────────────────────────────┐
   │ Your Players                               │
   ├────────────────────────────────────────────┤
   │ Nathan   (you) | Primary player            │
   │ Howie          | Left-handed dice thrower  │
   ├────────────────────────────────────────────┤
   │ [. or esc or enter] Back                   │
   └────────────────────────────────────────────┘

A description that is too long for the screen is cut short with three
dots.

Where you pick a player from a list, use the up and down arrow keys and
press ``Enter``, or press the letter shown next to the name. ``Esc`` backs
out without doing anything.

Your First Player
-----------------

The first time you run |AppName| you are playing as a player named
*unnamed*. Use Rename Player to choose a name. A name can be up to 16
letters, digits, spaces and ordinary punctuation, and no two players can
have the same name. Capital and small letters count as the same: you
cannot have both *Howie* and *howie*.

.. note::

   Renaming changes only the name. Your bank and statistics stay with you.
   The player's file keeps its original name, for example ``unnamed.yaml``,
   so it is still found by ``config.yaml`` and ``state.yaml``, which refer
   to players by file name.

Creating and Switching
----------------------

Create New Player asks for a name and then for a short description, such as
*Left-handed dice thrower*. The description is optional: press ``Enter``
with nothing typed to skip it. A description can be up to 40 characters.
The new player starts with a fresh bank of $10,000 and no statistics. It
does *not* switch to the new player. Use
Switch to Player when you are ready to play as them.

When you switch, the player you were playing leaves the table and the new
player takes their seat. If the player you were playing has bets on the
table you are asked first. Those bets are not lost: they are taken off the
table and the money goes back to that player's bank.

.. note::

   Whenever a player leaves the table, for any reason, any bets they have
   on the table are returned to their bank. This is the same when you
   quit the game.

Deleting a Player
-----------------

Delete Player asks you to confirm. You cannot delete the player you are
playing as, so you always have at least one player. A deleted player's
file is not erased. It is moved into a ``trash`` folder inside the
``players`` folder in your data directory, and you can move it back by hand
if you change your mind. Because the player is also removed from
``players.yaml``, you would need to add that entry back as well.

Buddy Players
-------------

Buddy players sit at the table with you and make their own bets. Use
Buddy Joins Table and Buddy Leaves Table to change who is there. A buddy
who leaves has any bets returned and has their results saved. A table holds
at most six players, counting you, so a buddy cannot join a full table.

Buddy players cannot be renamed, deleted, or played as. If you want a
player you can control, use Create New Player.

If you would like the same buddies at the table every time you start, see
``startWithTheseBuddyPlayers`` in the section on configuring
|AppName|.

How the Buddies Play
--------------------

Each buddy bets by its own habits. When betting opens, after the roll is
settled, every buddy at the table makes its bets, one after another in
seat order, and you see them in the Message area like any other bets. At
the very start of a game, or after a buddy joins, the buddy bets when you
press ``r`` to roll. A buddy puts bets on the table only; you still roll
the dice yourself.

The buddies that come with the game:

* **Arthur** likes plenty of bets. He bets five times the table minimum on
  the Pass Line with full odds, a Come bet on three rolls out of four once
  there is a point, and the 6 and 8. After losing his Pass Line bet twice
  in a row he sits out the next point cycle.
* **Paige** bets the Don't Pass line, twice the table minimum, with double
  odds, and a Rainbow Ratchet on three come outs out of four. After losing
  her Don't Pass bet twice in a row she sits out the next point cycle.
* **Lenny** bets the Pass Line, the Field and the hardways on the come out.
* **Winnifred** is a beginner. She bets the Pass Line with single odds and
  now and then Any Seven.
* **YourMajesty** plays the Don't side. He bets the Don't Pass with full
  odds and the Any 7 or 11 along with it, and a Don't Come bet each roll
  once there is a point.

Amounts are in *units*, a unit being the table minimum for that bet, so a
buddy bets in proportion to the table. A buddy who cannot afford a bet, or
is refused by the table, skips it.

To stop a buddy from betting without sending it away, press ``C`` for the
Control menu, then ``b`` for *Buddies*. The list shows each buddy at the
table as *playing* or *watching*. Pick one to switch it. A watching buddy
stays at the table and keeps any bets that are already up until they are
decided. The choice is saved with the buddy.

A buddy's habits are saved in the buddy's player file under ``Prefs``, in
``Automation`` and ``AutoOdds``. Those files are ordinary text, but this
is not a feature meant for editing by hand yet.
