.. figure:: /images/pub/GuiTableMockup.svg
   :width: 100%
   :alt: Mockup of the table screen with six seats

   Mockup of the table screen. It is a sketch of the layout, not the final
   art. ``docs/src/images/src/GuiTableMockup.py`` draws all the mockups.

The layout is agreed. Exact sizes and colors may change once it can be played.

What Is Where
^^^^^^^^^^^^^

.. list-table::
   :header-rows: 1
   :widths: 24 76

   * - Area
     - Shows
   * - Top bar
     - The menus, the table's name, and its limits.
   * - Roll history
     - The rolls, newest first, across the whole width, in the console's
       colors for a point, a winner and a seven-out, and in the format the
       player chose there. With the mouse over it, a tip says what the colors
       mean.
   * - Far rail
     - The point, the roll number, the shooter and the last roll, where they
       are easy to find. Then the house's chips, and the house's numbers, the
       same as the console's House area.
   * - Felt, left
     - The six numbers with their Lay, Don't Come, Come, Place and Buy bets,
       then Come and Don't Come, Field, Don't Pass and Pass Line.
   * - Felt, right
     - The hardways, the one roll bets, then the progressive strip.
   * - Near rail and ends
     - The players: one at each end and four along the near side. The user
       always has the lower left seat. The others follow in the order they
       shoot, to the right and then around to the left end.
   * - Bottom strip
     - The chips to bet with, the amount, Clear, Undo, Pause and the roll
       button.
       The messages window starts out at the left, where it covers nothing.

The felt is one grid. Its lines are part of the table, and neighboring
locations share them, so a location has no border of its own.

Rolling and the Countdown
^^^^^^^^^^^^^^^^^^^^^^^^^

.. figure:: /images/pub/GuiStatesMockup.svg
   :width: 100%
   :alt: The roll button, point area and progressive title in each state

   The roll button in its four states, the point area with and without a
   point, and the title of the progressive strip with the mouse over it

* When a buddy has the dice and rolls automatically, the countdown is on the
  roll button: who rolls, the seconds left, and its red, which runs down. The user
  can still click it to roll at once. The Controller has the timer, and
  ``Gui::RollCountdown`` counts along between its events.
* The button beside it pauses the countdown and starts it again, the same as
  Pause and Resume on the console's Control menu. While paused the seconds and
  the red stand still and the button says so. It is there when buddies roll by themselves
  and one is at the table, also while the user has the dice. The *Game* menu and
  the u key do the same.
* The countdown also pauses while a menu or a window that needs an answer is
  open. The progressive and statistics windows do not pause it, because
  play goes on behind them. They do not need to: what they show is held until
  the dice land, see `Keeping the Result Secret`_.
* The wait begins when the dice have landed and the table shows the result. The window then
  sends ``ReqReadyForRoll``, as it does at the start of the game.
* A click when the count is about to end does nothing, or the dice would roll twice.
* A key, a click or a move of the mouse in any of the game's windows counts as input for the
  idle stop.
* While the dice are in the air the button is dimmed. A click lands them, as anywhere else.
* The roll number counts the rolls of the session, as on the console.
* The r key rolls the dice too.
* With no point the point area says COME OUT, and the marker is turned to OFF
  and rests in the empty box to the left of the numbers.

Room for Every Bet
^^^^^^^^^^^^^^^^^^

There are 62 places to make a bet, 33 on the table and 29 in the progressive
window:

.. list-table::
   :header-rows: 1
   :widths: 56 14 30

   * - Bets
     - Places
     - Where
   * - Pass Line, Don't Pass, Come, Don't Come, Field
     - 5
     - Table
   * - Place, Buy and Lay, on six numbers
     - 18
     - Table
   * - Hardways
     - 4
     - Table
   * - Any Seven, Any Craps, 7 or 11, C & E, Horn, World
     - 6
     - Table
   * - Place Run and DontPlace Run, on six numbers
     - 12
     - Progressive window
   * - Hardway Run and Easyway Run, on four numbers
     - 8
     - Progressive window
   * - The other six Runs
     - 6
     - Progressive window
   * - Ratchets
     - 3
     - Progressive window

Another 12 places on the table are where Come and Don't Come bets rest once
they have moved to a number. They take odds, but no new bets.

A Place for Each Seat
^^^^^^^^^^^^^^^^^^^^^

Every betting location has six places for chips, three across and two down. A
seat always uses the same place, and its chips have a ring in the seat's
color. So the owner of a bet can be told by position alone, for a player who
does not see the colors well. The middle of the chip shows the value. Odds
sit half behind the bet they belong to.

One chip stands for the whole bet. The exact amount shows when the mouse is
over the location.

Player Information
^^^^^^^^^^^^^^^^^^

The mockups were made before the user had a fixed seat, and show the user in the
next one.

Each seat shows the player's name, balance, net for the session, and the
number and total of the bets on the table, progressive bets included. The
places at the ends are narrower, so a long name is cut short there. Amounts
are never cut. They get smaller when they do not fit.

With the mouse over a seat, a panel shows the same information as the
console's Player area, with the full name: the balance and net, the bets on the
table, how many bets were won and lost this session, and the last roll. It works
for every player, buddies too.

Progressive Bets on the Table
^^^^^^^^^^^^^^^^^^^^^^^^^^^^^

The strip on the felt has a box for each seat, in the seat's color, with how
many progressive bets the player has and their total. A click on its title
opens the window, and closes it again. So does the View menu. The cross and Esc
close it too. The title is blue like the other titles on the felt, and
lights up like a betting location when the mouse is over it. Red titles are
only for windows.

.. figure:: /images/pub/GuiProgressiveMockup.svg
   :width: 100%
   :alt: Mockup of the progressive bets window

   Mockup of the progressive bets window

The window has the console's layout, with every player's bets in it:

* Each bet is a row of boxes. The first box takes the bet, and the others are
  the counts. The counts that pay have gold numbers.
* A player's bet is a marker in the seat's color. It starts in the first box
  and moves along as the count goes up. A box has a fixed place for each of
  the six seats, the same as on the felt. The players are listed at the bottom,
  with the number and total of their bets.
* The user bets as on the table: form an amount, then click the first box. It
  lights up when a bet can be made. More chips are added to the bet until its
  first roll. After that the wager is fixed, and the tip says so.
* The right button opens the menu on any box of a bet: *Apply Last Fill*,
  *Enter Amount*, *Remove Bet* with how much comes back, *Save as a QuickBet*
  and the statistics. There are no odds and no flags. When a bet has to stay,
  *Remove Bet* says why.
* With the mouse over a marker, a tip gives the player, the wager, the rolls
  that counted, what it pays now, and the next count that pays more. Over an
  empty box, a tip says what the bet counts and what that count pays. The
  check box for the betting tips turns this one off.
* *Payouts*, or the ``t`` key, changes to a page with what
  every count pays at this table, and back again. The numbers of a bet that pay
  the same share a line. Esc goes back too.

The seats, the chips and the roll button stay in sight while the window is
open, so the user can keep playing with it open. It does not hold a buddy's
roll, as a menu does.

The number of boxes comes from the table's own payouts, so a table with a longer
ladder gets more boxes, and narrower ones when they would not fit.
``ProgressiveLayout`` places them and ``FloatingWindow`` is the window itself,
which knows nothing about its contents.

A ``BetPlace`` is a location of the felt or a progressive bet. Both have a
``ShownOffer``, so the plan of a click, the menu and the window to type in are
the same code for both.

Windows over the Table
^^^^^^^^^^^^^^^^^^^^^^

.. figure:: /images/pub/GuiWindowsMockup.svg
   :width: 100%
   :alt: Mockup of the dice, messages and player windows

   Mockup of the dice window, the messages window after the user moved and
   enlarged it, and the panel for the player under the mouse

* The messages and progressive windows are drawn by the game inside its own
  window. They are not separate desktop windows, so they scale with the table and
  look the same on every desktop. The dice window of the mockup became a page of
  the statistics.
* The title bar moves a window, the corner resizes it, and the cross closes
  it. The View menu opens it again.
* A window that covers a betting location takes the clicks there.
* Where windows overlap, the one opened or clicked last is in front
  (``Gui::WindowStack``). Escape closes the one in front.
* The game remembers where each window was and its size. It does not remember
  whether it was open: a game is a new session and starts with only the table.
  ``GuiMemory`` keeps this, with the check box for the betting tips and how long the dice
  window stays (``diceStay``, in seconds) and each player's throwing hand (``hands``), in
  ``gui-state.yaml`` in the user's state directory. It is written when the game
  ends and is always safe to delete.
* When the progressive window is made smaller its contents shrink with it, down
  to the smallest size that can be read, which is a larger part of the table when
  the game's own window is small. The messages window keeps its text
  size and shows fewer lines.

The Roll History Menu
^^^^^^^^^^^^^^^^^^^^^

The right button on the roll history opens a menu (``Gui::RollMenu``):

* *Format Roll History* has the console's four formats on a second page, each
  as an example, with a dot at the one in effect. It is the same setting as the
  console's, and is remembered with it.
* *Deep Roll History* opens a window with the last 120 rolls and their dice, in
  the colors of the roll history, or closes it. The newest is at the top left and
  the rest follow down each column, as in the console. The window can stay open
  during play.
* *Shooter Hands* and *Dice Statistics* open those pages of the statistics window,
  see `The Statistics Window`_.

The Menus of the Top Bar
^^^^^^^^^^^^^^^^^^^^^^^^

The names at the left of the top bar open their menus (``Gui::TopMenu``) with a click, or
with their first letter in lower case. With one open, the mouse over another name
opens that one.

* *Game* has *Roll Dice*, the format of the roll history, the animation speed,
  how long the dice window stays and *Quit*. It is the
  console's Control and Configure in one, because there is little in each. *Hot Keys*
  opens a window over the table with the keys below. It stays until the user closes it.
  The menu also has:

  - *Players* switches to another of the user's players, renames the one who plays, and
    creates or deletes one (``Gui::PlayerPages``). A new player can get a few words about
    them. The user does not become the new player; that takes a switch.
  - *Buddies* lists all of them, those at the table first (``Gui::BuddyPages``). Each can
    join or leave the table, and bet or only watch. The pages stay open, to seat several.
    *Buddy Rolls* is there too: whether they roll by themselves, how long they wait, and
    when they stop because nobody is there. The next
    game has them too, unless ``config.yaml`` says otherwise.
  - *Switch Table* lists the tables (``Gui::TablePages``), and has a page for what the
    buddies do then: come along, leave the game, or ask each time.

  It asks first when bets would come down. That question also settles what the buddies
  do, when that is to be asked.
* *Betting* has the betting flags for all bets, and *Undo*, and:

  - *Apply QuickBet* lists the user's QuickBets with what is in them. Choosing one makes its
    bets. A notice says how many were placed, and why others were not.
  - *Edit QuickBets* renames or deletes one, changes the amount of a bet in it, or takes
    the bet out (``Gui::QuickBetEditor``). Bets are added on the table, with the menu of a
    bet.
  - *Take Down a Bet* lists the user's bets, progressive ones too, with what comes back.
    For a bet that has to stay, only its odds come down. Without odds it is grey.
    *Take Down All Bets* is on the same page, and takes the odds off the bets that have
    to stay. It asks first, with what comes back, how many have to stay, and how many
    progressive bets Undo could not put back.
  - *AutoOdds* turns them on and off, sets 3-4-5 for all bets, and clears them. It shows
    what is set for each bet, and opens a page to set a point or all points. These pages
    stay open, to show the result. Odds that are put on after a roll give a notice.
* *View* opens and closes the windows, shows only the user's bets or all, and
  turns the betting tips on and off.
* *Stats* opens the statistics of the table or of the user's player, which have a
  window of their own (see `The Statistics Window`_). Two items go right to the pages
  about the dice and the shooters' hands.
* *Help* opens the help, which has a window of its own (see `The Help Window`_), at *Quick
  Start*, *Basic Rules*, *User Guide* or *About*.

Quitting asks first, also when the window is closed. Closing it again while
the question is there quits at once, so a window can always be closed.

These keys work without a menu:

.. list-table::
   :header-rows: 1
   :widths: 12 88

   * - Key
     - Does
   * - r
     - Rolls the dice
   * - u
     - Pauses the buddies' own rolls, or lets them go on
   * - p
     - Bets on Pass Line
   * - c
     - Bets on Come
   * - d
     - Bets on Don't Pass
   * - k
     - Bets on Don't Come
   * - q
     - Opens the list of QuickBets

A bet by key is the same as a click on the place: the chips that were picked, or else
the last fill, and the odds once the bet has its point. A second press without
chips does not bet again. When there is no last fill either, the window to type
the amount opens. These letters mean the same whatever window is open, so no
window uses them.

The Menu of a Seat
^^^^^^^^^^^^^^^^^^

The right button on a player opens a menu (``Gui::SeatMenu``):

* *Show My Bets Only*, or *Show Paige's Bets Only* for another player, takes the
  chips and progressive markers of everybody else off the screen. The seat gets a
  white frame, and a label between the panels of the point and the house says whose
  bets these are.
* *Show All Bets* brings them back. So does a click on the label, and Escape
  when no window is open. So does the player leaving the table. A game always
  starts with all bets.
* *My Statistics*, or *Paige's Statistics*, opens the statistics window for that player.
* *Betting Flags* is only for the user: the five choices for all bets, as in the menu
  of a bet.
* *Switch to Player* and *Rename Player* are only for the user too. The first has a list
  of the user's other players. The second asks for the name in an entry window,
  which says at once when another player has it.
* *Paige Leaves Table* is only for a buddy.

On an open seat the menu is the list of the buddies who are not at the table. Whoever is chosen
gets the next seat in the order of the shooters, which can be another one than
was clicked.

A switch, or a buddy leaving, takes the player's bets down and gives the money back. The
menu asks first when there are any. After a switch the chips that were picked, any open
menu, and the choice to show one player's bets are gone, as for a new table. The
names come with the copy of the table (``Gui::copyRoster()``), so the menus read
nothing from the model.

The bets the user makes while another player is shown alone are on the screen until
the next roll, so that a click has something to show. The totals at the seats and in
the progressive strip are always those of everybody. ``ShownTable::shows()``
decides what is drawn, and what is under the mouse.

The Statistics Window
^^^^^^^^^^^^^^^^^^^^^

The statistics are in a second window of the desktop (``Gui::StatsWindow``), so they
can be beside the game or on another monitor. The console pauses the game for its
statistics. Here the game goes on, and the numbers follow it. The pages are not those
of the console. They answer questions with pictures, and the exact numbers are
in the tips.

* At the left are the table in play and the players at it, each with what was won or
  lost this session. Bets that are still on the table are not in it, so it is the
  sum of the bets on the page. *Somebody Else* has the players who are not at the table
  and the other tables. Those have only all time.
* Along the top are the pages, and the switch between this session and all time. All time
  has this session in it. The console leaves it out.
* *Money* has the net, and a line of what was won or lost after every roll, with a mark
  for each seven-out. The others are gray lines, which can be hidden. Then the scale
  fits the one line. For all time there is a point for each session, the last 50. They end
  at the net of all time, so what the older sessions made is in where the line starts.
  ``Ctrl::MoneyRecorder`` keeps the net of everybody after each roll of this session. It
  is not saved.
* *Bets* has a bar for each kind of bet that was decided, the best first. A gold mark
  shows what to expect: the house edge at this table (``Craps::BetOdds``) of the
  money bet, without the odds, which are fair. There is no mark for progressive bets,
  nor for another table, whose rules can be different.
* *Numbers* has a square for each bet on each number, green or red, and brighter the more
  it won or cost.
* For the table the money is seen from the house's side.
* *Dice* has a column for each total with its share of the rolls, or only of those with
  the point on. A gold mark is for fair dice, here and on the next pages. Below are
  how long each number has not come, now and at most, and how often the hardways were made.
* *Hands* follows the come out rolls to what became of them: naturals, craps or a point, and
  the points to those that were made and the seven outs. Below are the shooters' hands from
  the last 120 rolls, which ``Gui::handsOf`` splits at each seven out.

  - Each hand is a line, the newest on top, read from left to right. The one being
    rolled is marked *Now*. The mouse wheel goes to the older ones.
  - The milestones are pucks: point set, point made and seven out. The rolls between
    them are a bar with their number, as long as there were rolls. Rolls of the come out
    that set no point are dots.
  - All lines have the same scale, so their lengths compare. A crown marks the longest.
  - The oldest hand has a + when it may have begun before those 120 rolls.

  It takes the place of the console's Deep Point History, which has the same
  points, spans and results.
* *Streaks* has the longest of one shooter, of bets won or lost in a row, and of the same
  number in a row, and those that go on now. The gold mark is the longest to expect
  from fair dice in as many rolls (``Gui::usualLongest``), as a long streak is
  not strange after many rolls.
* The dice belong to the table, so a player does not have those three pages.
* *Repeats* has a chart for each point number: how often it came once, twice and so on
  before a seven ended it. The last column is for eight times and more. 10, 9 and 8 are
  below 4, 5 and 6, because fair dice roll them as often. For the table it counts up to any 7
  or only to the seven out. For a player it counts the hits of Pass Line and Come, Place
  or Buy bets. The gold mark for fair dice is for a bet that always stays up.
* *Sessions* has a bar for what each of the last sessions won or lost, and below it one
  for the bets that were made. Above are the best, the worst and the longest of all. It
  has no switch for all time. Sessions without a bet are left out, here and in the line of
  *Money*.

The pages are in one list in ``Gui::StatsScreen``, so others are easy to add.

``Gui::StatsSource`` makes the numbers on the event thread, with each copy of the table,
and only while the window is open. So they are as late as the table, and do not give a
roll away. Whoever is not in the game is read from the file, once.

The keys of this window are its own: the arrows, ``a`` and Escape. The keys that bet and
roll work only in the window of the game. The place and the size are remembered, in
pixels. It never opens by itself.

The Help Window
^^^^^^^^^^^^^^^

The help is in a window of the desktop too (``Gui::HelpWindow``), so a beginner can keep it
beside the table. ``Gui::HelpScreen`` has the list of pages at the left, and
``Gui::HelpPages`` draws them:

* *The Game* shows a round as a diagram, and what the house keeps of some bets. Those
  numbers are from the rules of the table.
* *Basic Rules* has a few sentences for each of the main bets.
* *Your First Bet* has six steps, with the chips and buttons of the table.
* *Worth Knowing* is about what is easy to miss.
* *User Guide* opens the guide on the web in the browser, or copies its address. The
  console only shows the address. ``Gui::Browser`` starts ``xdg-open``, and only after a
  click on a button. Where that is missing, such as in a container, the page says so.
* *About* has the version, and copies all about it for a report.

Both user interfaces have the address from ``Ctrl::DocsSite``. ``Gui::DesktopWindow`` is
what the help and the statistics have in common: where they open, their size, and when they
are drawn.

Color Gradients
^^^^^^^^^^^^^^^

* The felt and the rail are lit from the middle of the table, and all the
  cells share that one light. Bars, titles, buttons and windows go from light
  at the top to dark at the bottom.
* The gradients of a table are part of its style, with the rest of its colors,
  so a table with another color changes them in one place. The windows, the
  dialogs and the full screen pages, such as Statistics and Help, take theirs
  from the same style.
* SFML shades a shape between the colors of its corners, which is enough for
  the bars, buttons and windows. The felt and rail are drawn as rings of
  triangles. SFML draws its own text in one color, so ``Gui::Canvas`` builds
  the lettering from the letters of the font and shades them the same way. No
  shader is needed.
* What does not change from frame to frame is drawn once, into a picture the
  size of the window (``Gui::Backdrop``), and copied for each frame. It is drawn
  again when the window changes size or the shown table changes.

Fonts
^^^^^

* Headings and the names of the bets are in Cinzel, whose small letters are
  small capitals. Everything else is in Libre Baskerville.
* Both have the SIL Open Font License. The files and their licenses are in
  ``assets/fonts``.
* Letters are made at their size in pixels, so they are sharp at every size of
  the window.
* The fonts have no crown and no numbers in a circle. Those are drawn.

Betting with the Mouse
^^^^^^^^^^^^^^^^^^^^^^

#. The user clicks chips in the bottom strip to form an amount. Clear sets it
   back to nothing, and so does every roll.
#. When the mouse is over a location where a bet is allowed now, the location
   lights up in purple. That is all it means. Whether the chips suit the bet is
   in the tip.
#. A click sends the same request the console sends. When the engine accepts
   the bet, the user's hands carry the chips there. If it refuses, a message
   says why and nothing moves.

What a click does:

.. list-table::
   :header-rows: 1
   :widths: 40 60

   * - Amount in the strip
     - A click
   * - Some chips
     - Adds them to the bet. The console sets a bet to the amount instead.
   * - Nothing, no bet there, and a last fill
     - Bets the last fill.
   * - Nothing, and a bet is there
     - Does nothing, so a second click cannot double it. The tip says to pick
       chips to change the bet. The last fill no longer matters.
   * - Nothing, and neither
     - Does nothing. The tip says to pick chips.

So each round starts with the last fills, and picking chips is the exception.
The strip shows *Last fill* in place of the amount.

A Pass Line, Don't Pass, Come or Don't Come bet that has its number takes odds,
and then the click, the limits and the last fill are those of the odds. The
engine would also allow a larger Pass Line bet. That is left to a menu.

The tip gives the bet's name, and then right away what a click does, with where
the amount comes from: *Click to bet $10 (last fill)* or *Click to bet $15 (chip
bar)*. Below that is what the bet pays, when it wins, the smallest and largest
amount and the multiple to use, and the user's own bet there. The largest odds depend on the bet they are for.

Other players are not in it. With the mouse on a chip, the user's own too, a small
tip says whose it is and how much instead. The location stays lit, and a click
there still bets for the user. The title of the progressive strip has a tip too.

Experienced players do not need the tips. The *Bet tips* check box in the lower
right corner of the rail turns off those of the betting places and of the
progressive title. The places still light up, and a click still says why it
cannot bet. The panels of the seats and the tip of the roll history
stay, and so do the small tips of the chips, because they are the only place that
gives an exact amount.
The switch is remembered from one start to the next.

A click that cannot bet shows the reason in a notice above the strip. When the
reason is the amount, too small, too large, not a multiple or no chips, the
amount in the strip flashes red as well. There is no dialog to close.

The bet appears when the engine has accepted it. If it refuses, a notice above
the strip says why. The notice goes away after a few seconds, or with the next
click or roll. Two quick clicks add twice: the first is counted as done until the
next copy of the table arrives.

Undo takes back the last change since the roll, and the notice says what that
was. It is dimmed when there is nothing to undo.

A click with the right button opens a menu for the bet:

* Bet the last fill, which replaces what is there, and take down the odds or the
  whole bet. The amounts are in the menu.
* Turn the bet, or its odds, off or on: the five choices of the console's Bet
  Flags. A dot marks those in effect.
* The same five for all bets, on a second page of the menu.
* Type an amount, which the bet, or its odds, becomes. That can be less than
  what is there.
* Set the AutoOdds for the bet's number: a multiple, dollars, *max* for the most
  the table allows, or 0 for none.
* Save the bet as it is now in a QuickBet, a new one or one there is. The odds
  are saved with a Pass Line or Don't Pass bet. A Come or Don't Come bet is saved
  without its number and odds, as it would be made again.
* Show the statistics of the bet: what it pays and when it wins, the house edge,
  how many of the user's bets were won this session against what to expect, and how
  the bet would have done had it been made on every roll. A bet with a number is
  counted for that number. Pass Line and Don't Pass are counted for all points.

The expected rates and the house edge are worked out from the dice and the rules of
the table (``Craps::BetOdds``), so they follow a table that pays more on the Field
or takes another commission.

The items are always the same and in the same place. One that does not apply is
grey, and says why when it is chosen. Every item of every menu has a hot key,
shown in front of it in lower case, because no Shift is needed (``Gui::Menu``).
While a menu is open it takes all the keys and clicks, so r does not roll, and the countdown to a buddy's roll is held.
Escape or a click outside closes it, and so does a roll.

What has to be typed is typed in a small window where the menu was
(``Gui::EntryWindow``). It starts with what is set now, which the first key
replaces. Enter accepts and Escape cancels. When the text will not do, the window
says why and stays open. A click outside does nothing, so a slip of the mouse does
not lose what was typed. The countdown is held here too.

A chip whose bet does not work on the next roll is darker, with a small black
button on it, like the OFF side of the puck. With odds it is on the chip of the
odds. The tip says the same in words, with the flags the player set.

Whether a bet is allowed, and its limits, come from the engine. They are copied
with the table for every location (``Gui::ShownOffer``), so the tip does not read
the model. The GUI compares an amount with them only to say beforehand what a
click will do. The engine has the last word.

Sizes and Scaling
^^^^^^^^^^^^^^^^^

* Everything is placed in design units of 1920 x 1080, and one SFML view
  scales them to the window. A window with another shape gets a plain border,
  so nothing is stretched.
* The window opens at the smallest size for now. Later the first size will
  depend on the size of the screen.
* The smallest text is 18 units, which is 12 pixels at 1280 x 720. The chips
  on the felt are 28 units, which is about 19 pixels.
* The places of the locations are data in one class, ``Gui::TableLayout``, with
  no drawing in it. It
  answers which location is under a point, and where a seat's chips go. It
  can be unit tested without a window.
