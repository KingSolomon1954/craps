The Graphical User Interface, in ``lib-gui``, is being designed. It is not in
a release yet. These sections say what has been decided, what is proposed,
and what is still open, and they change as the work goes on.

Decisions
^^^^^^^^^

* **SFML 3** draws the graphics, plays the sound, and reads the mouse and
  keyboard. The graphics are 2D.
* **It looks like a craps table**, seen from above, without trying to be
  photo realistic. It departs from a casino table where the game's own bets
  and six players need it.
* **Every table looks like royalty.** The colors and chips differ from table
  to table, and the royal accents are always there.
* **All six players are on the screen together.** A seat with no player is
  shown empty.
* **A player is a pair of hands** on the rail, not a whole person or a face.
  The hands can look a bit like a cartoon.
* **The usual bets are all on the table**, so the buddies' bets are seen too.
  The progressive bets have a strip on the table and a window of their own.
* **The dice are thrown in a window** that opens over the table.
* **The messages are in a scrolling window** the user can close, resize and
  put anywhere.
* **The roll history runs across the whole screen**, below the menus.
* **The house's numbers are always shown**, next to its chips.
* **Lettering is gold and white.** The first table, Las Vegas Strip, is royal
  blue, with a deep green rail.
* **Surfaces are shaded with color gradients**: the felt, the rail, the bars,
  the title bars, the buttons and the gold. Every window and full screen page
  gets the same treatment.
* **A croupier's hands** collect all the losing bets first, and then pay the
  winners. The buddies' hands move at the same time as each other.
* **No window gives a roll away** before the dice land.
* **The countdown to a buddy's roll is always in sight** while it runs, and
  shows when it is paused.
* **The screen is designed at 1920 x 1080** and scales down to 1280 x 720.
* **The GUI is released as an AppImage.** The console edition stays a fully
  static program and never needs the GUI's libraries.

Two Programs
^^^^^^^^^^^^

The game becomes two programs, built from the same engine and Controller:

* ``royalcraps``, the graphical edition.
* ``royalcraps-term``, the console edition.

The console edition keeps the name
``royalcraps`` until the graphical edition is first released, so nobody's
command changes before there is something new behind it. The changelog says so
in that release. Until then the graphical program is built as
``royalcraps-gui``.

Both programs use the same directories, still named ``royalcraps``, so a
player has the same balance and settings in both. The name of the directories
and the name of the program are one constant today and have to be split. Both
programs save the same player files, so they cannot run at the same time. The
second one to start says why and quits.

SFML is a library the static release must not need, so one program cannot
serve both. ``make cui``, ``make gui`` and ``make gcui`` build one, the other
or both. Each program has its own ``main()``, which passes ``GameMain`` the
``Ctrl::View`` to start. The Controller links neither interface.

Place in the Architecture
^^^^^^^^^^^^^^^^^^^^^^^^^

The GUI follows the rules the console View follows. See :ref:`Events` and
:ref:`Threads and Processing Flow`.

* It changes the game only by sending a ``Req`` event, and learns the answer
  from the ``Rsp`` event.
* It draws only from a copy of the table, never from the model. See
  `Keeping the Result Secret`_.
* One thread owns the window and does all the drawing. Handlers on the event
  thread only queue work for it.
* It holds the results of a roll until the dice land, as the console does in
  :ref:`Roll Animation Synchronization`.

The main difference is the loop. The console draws when something changes.
The GUI draws the whole table on every frame, about 60 times a second. A frame
has four steps: read the mouse and keyboard, handle the queued events, move
the animations along by the time that has passed, and draw.
