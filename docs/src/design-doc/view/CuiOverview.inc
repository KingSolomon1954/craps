The Console User Interface, in ``lib-cui``, runs in a terminal using
ncurses. It needs a terminal of at least 41 rows by 100 columns. If the
terminal is smaller, the game asks it to resize, and if that fails the game
stops with a message that says what size is needed.

The View is separated from the rest of the game as described in
:ref:`Events`. It sends requests, listens for events, and may read the model
through ``CrapsReaders``. It has no say in the game's rules.

Structure
^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - Group
     - Classes
   * - Entry and messaging
     - ``CuiMain``, ``CuiThread``, ``CuiSender``, ``CuiReceiver``,
       ``WorkOrder``, ``WorkOrderDispatcher``
   * - Surfaces
     - ``SurfaceBase`` and its specializations ``ScreenBase``,
       ``MenuBase`` and ``DialogBase``. ``PanelBase`` is for the windows
       inside a screen.
   * - Managers
     - ``SurfaceManager``, ``LocationManager``, ``OperationManager``,
       ``ColorManager``
   * - The table screen
     - ``ScreenCrapsTable`` and its panels
   * - Menus
     - ``MenuBetting``, ``MenuControl``, ``MenuConfigure``,
       ``MenuPlayers``, ``MenuTable``, ``MenuBetFlags``, ``MenuHelp``,
       ``MenuNavBarViews``, ``MenuOddsBet``, ``MenuPlaceBet``,
       ``MenuPivot``
   * - Dialogs
     - ``DialogPicker``, ``DialogConfirm``, ``DialogBetAmount``,
       ``DialogQuickBetsSetAdd``, ``DialogTextInput``, ``DialogMessage``,
       ``DialogError``, ``DialogDeepRollHistory``
   * - Support
     - ``ShownRolls``, ``LineInput``, and the ``Layout`` classes that fix the
       size and place of every window

Surfaces
^^^^^^^^

Anything that takes the screen or the keyboard is a **surface**. A surface
is a screen, a menu or a dialog. ``SurfaceManager`` keeps the surfaces in a
stack. The table screen is at the bottom. A menu opened from it goes above
it, a dialog opened from the menu goes above that, and so on. The top
surface gets the keys. When it is closed the one under it is resumed.
Surfaces are not stacked blindly. ``LocationManager`` places each new
surface on the screen, clear of the others where it can.

Panels are different. They are windows inside the table screen, and they
are not on the stack. The screen draws them and the dispatcher updates
them.

Menu Rules
^^^^^^^^^^

Menus and the dialogs they open follow these rules. They keep the
event handlers simple, because a handler for a game event never needs to
know how deep the menu hierarchy is.

#. The menus in the navigation bar open on top of the table screen. Stats
   are the exception: they are full screens.
#. A menu owns the child menu or dialog it opens.
#. Escape, or ``.``, closes the current menu or dialog and returns to the
   one beneath it.
#. When an action succeeds, the menu or dialog closes, and the surface
   below resumes according to the return policy of the action.
#. A **sticky** parent stays open after its child finishes. The Betting
   Menu is an example: the player can make bet after bet. An
   **ephemeral** parent is discarded when its child finishes.
#. A **dynamic** menu lists only the choices that are valid right now, such
   as the bets that can have odds or the bets that can be removed. A
   dynamic menu with only one choice may be skipped.
#. The navigation bar is always available from the table screen, and
   Betting is the default context there.

The Table Screen
^^^^^^^^^^^^^^^^

``ScreenCrapsTable`` is made of these panels:

.. list-table::
   :header-rows: 1
   :widths: 28 72

   * - Panel
     - Shows
   * - ``WindowTitleBar``
     - The point, the roll count, the table name and its limits.
   * - ``WindowRollHistory``
     - The recent rolls, newest first, colored for the point, seven out
       and pass line winners.
   * - ``WindowPlayerArea``
     - The betting layout and each player's bets, either all players
       together or one player in detail (``PlayerAreaAllPlayers`` and
       ``PlayerAreaOnePlayer``).
   * - ``WindowAnimation``
     - The shooter, the dice and the last roll.
   * - ``WindowHouseBrief``
     - The house's results and the amount on the table.
   * - ``WindowPlayerBrief``
     - The user player's balance, results and bets.
   * - ``WindowNavBar``
     - The menu keys along the bottom.

Drawing Rules
^^^^^^^^^^^^^

The methods that draw follow one naming convention, so that it is clear
what a call does:

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - Name
     - Use
   * - ``draw()``
     - The virtual entry point of a surface. It renders the whole surface.
   * - ``drawBorders()``
     - Structural rendering: borders, dividers and junctions.
   * - ``populate()``
     - Fills a window with its complete current contents.
   * - ``update()``
     - Changes only the dynamic data in a window that is already populated.
   * - ``transfer()``
     - Moves the contents of a window to the ncurses virtual screen. The
       terminal is not touched yet.
   * - ``doupdate()``
     - ncurses' final update of the terminal.

``refresh()`` is not used as the name of any method of ours. It is
reserved for ncurses.

Ownership of the picture is divided like this:

.. code-block:: text

   Screen
   ├── Layout
   │     └── all borders, dividers, corners and junctions
   ├── Panels
   │     └── the interior contents of their own windows only
   └── Navigation bar
         └── its own contents. The layout still draws its boundary.

A panel never draws on its own border. This is how the panels can be moved
or resized without disturbing the frame, and how a junction is always drawn
by the one class that knows what meets there.

The Help Menu
^^^^^^^^^^^^^

``MenuHelp`` is opened by ``H`` on the navigation bar. It offers Quick
Start, Keys, User Guide and About. Each one shows a ``DialogMessage``. The
text comes from ``HelpText``, which has no ncurses in it so that it can be
unit tested, and the tests check that every text fits in a dialog on a
minimum size console.

The game does not carry a manual. The User Guide entry shows the address of
the published user guide, because a browser cannot be relied on to launch
from a terminal session, particularly over a remote login. The address is a
constant in ``HelpText``. The deeper explanations of the game live in the
user guide, so there is only one text to keep current.

How a Key Becomes an Action
^^^^^^^^^^^^^^^^^^^^^^^^^^^

#. ``CuiThread`` reads a key and places a work order for it on its own
   queue.
#. ``WorkOrderDispatcher`` gives it to ``SurfaceManager``, which passes it
   to the top surface.
#. A menu acts on the key. It may open another menu, or start an operation
   in ``OperationManager``.
#. When the operation has what it needs, ``OperationManager`` calls
   ``CuiSender``, which publishes the request.

How an Event Becomes a Display
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

#. ``CuiReceiver``, on the event thread, receives the event and places a
   work order for it on the ``CuiThread`` queue.
#. ``WorkOrderDispatcher``, on the CUI thread, either holds it, if the dice
   are rolling, or passes it on. See :ref:`Roll Animation Synchronization`.
#. The dispatcher calls the panels and managers that care, with plain
   values taken from the event, and then asks ``SurfaceManager`` to redraw.
   A response goes to ``OperationManager``.
