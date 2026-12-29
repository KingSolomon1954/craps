//----------------------------------------------------------------
//
// File: Doxygen.h
//
// This file is not involved in any compilation.
// It exists solely to provide the main page for
// automated Doxygen documentation.
//
/*-----------------------------------------------------------*//**

@mainpage RoyalCraps

![](docs/src/images/pub/logo1-256x256.png)

RoyalCraps is a Craps game for Linux written in C++23. This is the
developer's reference to its C++ API. The design document, user guide and
build instructions are in the Sphinx documentation published alongside it.

@section dox_mvc Architecture

RoyalCraps is designed in accordance with the Model/View/Controller
(MVC) design paradigm, though it is a relaxed adherence suitable for
such a small program. It consists of five major development areas:

@li @ref Gen   - General purpose library
@li @ref Craps - Craps library
@li @ref Ctrl  - Controller library
@li @ref Cui   - Console User Interface library
@li @ref Gui   - Graphical User Interface library
@li @ref free  - Free standing functions

Craps is the Model. It plays the game and knows nothing about any user
interface. Cui (ncurses) and Gui are the Views. Ctrl is the Controller
and sits between them: a View never calls the Model directly. Gen holds
the reusable utilities that all of them share. The program entry point,
@c main(), only constructs a @ref Ctrl::View and passes it to
@ref Ctrl::GameMain, which starts everything and blocks until the game
ends.

@section dox_events Events

The libraries talk to each other mostly through events rather than direct
calls. Gen::EventManager is an asynchronous, thread safe publish/subscribe
bus. Publishing queues the event and returns, and a worker thread of the
bus runs the subscribers. In general:

@li The View publishes requests (names beginning @c Req, for example a
    request to make a bet or roll the dice) through Cui::CuiSender.
@li Ctrl::EventHandler receives requests, calls into the Model, and
    publishes the results as update events.
@li Cui::CuiReceiver receives update events and turns them into work
    orders for the Cui::CuiThread.

The event types are declared in GameEvents.h in lib-controller.

@section dox_threads Threads

The program runs several threads. All threads are encapsulated inside
classes.

@li The main thread, owned by Ctrl::GameMain, waits for shutdown and
    handles signals.
@li The Gen::EventManager worker thread dispatches events.
@li The Gen::TimerManager thread runs all timers, such as the automatic
    roll countdown and the dice animation.
@li The Cui::CuiThread is the only thread that may call ncurses. It reads
    keys, processes work orders and draws the screen.

The Model itself contains no threads.

@section dox_persist Files

There is no database, only files. Game configuration, tables, players,
statistics and the saved user state are YAML files read and written
through the Controller. Each carries a @c formatVersion key; see
Ctrl::FormatVersion for the compatibility rules.

@section dox_layout Source Layout

@code
src/lib-gen         Gen    general purpose library
src/lib-craps       Craps  the Model
src/lib-controller  Ctrl   the Controller
src/lib-cui         Cui    console View
src/lib-gui         Gui    graphical View (in development)
src/main            program entry point
@endcode

Each library has the same shape: public headers under @c include/, sources
under @c src/, and doctest unit tests under @c utest/.

@section dox_build Building

The top level Makefile drives everything. Run <tt>make help</tt> for the
list of targets, which include building, running the unit tests and
generating this documentation (<tt>make docs</tt>).

*/

/*-----------------------------------------------------------*//**

@defgroup free Free Functions

@brief Functions not in a namespace.

*/

//----------------------------------------------------------------
