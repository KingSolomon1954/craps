********************
|AppName| User Guide
********************

This is the User Guide for |AppName| version |version|.
It contains information useful for operating this application.

.. include:: ../include/introduction.rst

.. contents:: Table of Contents
   :depth: 2
   :local:

Introduction
============

This guide shows you how to play |AppName| and how to get the most from it.
It is for the person at the keyboard. It does not assume that you know the
game of craps, but it does not teach the rules of craps either. It explains
how |AppName| works, what its menus and settings do, and what the numbers on
the screen mean.

The guide is arranged by what you want to do:

* **User Interface Overview** is a tour of the table screen, the menus and the
  keys.
* **Players** and **Tables** cover who is playing and where.
* **Undo**, **QuickBets**, **AutoOdds** and **Bet Flags** cover the ways to
  place, change and take back bets with fewer keystrokes.
* **The Message Area** explains the running commentary on the table screen.
* **Configuring** |AppName| covers the files the game keeps, and the
  settings you may change.
* **Statistics** explains the records the game keeps of how you, the table
  and the dice are doing.
* **Getting Help** and **Running** |AppName| **from the Command Line** cover
  the in-game Help Menu and the options you can give when you start the game.

How the game is built is described in the design document.

System requirements
===================

<detail requirements folks need to use the software, e.g. hw specs, OS, etc>

Installation Instructions
=========================

<cover how the user can install the software>

User Interface Overview
=======================

|AppName| runs in a terminal window, using text and color. The window must be
at least 100 columns wide and 41 rows high. If it is smaller the game says so
and exits. Everything is done from the keyboard. There is no mouse.

The Table Screen
----------------

The table screen is where you play. It is always on the screen, and menus
and dialogs open on top of it.

* **Title bar** (top left). The table you are at, with its minimum and
  maximum line bets and the odds it allows.
* **Roll history** (below the title bar). The rolls so far, newest first. You
  can choose how they are written, as described in Configuring |AppName|.
* **Player area** (middle left). The bets. It shows all the players at the
  table together, or one player at a time. The View menu switches between
  them.
* **Message Area** (bottom left). The running commentary: who bet what, what
  the buddies did, wins and losses, and records. See The Message Area.
* **Dice window** (top right). The animated dice and the shooter's name.
  When automatic buddy rolls are on and a buddy is the shooter, a count shows
  the seconds until the buddy rolls.
* **House brief** (right, middle). How the table is doing: the house net
  and the number of bets won and lost.
* **Player brief** (right, bottom). Your balance, your own win and loss
  numbers, and the result of the last roll.
* **Navigation bar** (the bottom line). The menus you can open, each with its
  key.

Menus and Keys
--------------

The keys on the navigation bar are capital letters, and they work whenever
the table is showing:

.. list-table::
   :header-rows: 1
   :widths: 14 86

   * - Key
     - Menu
   * - ``B``
     - **Betting.** Place and remove bets, undo, apply QuickBets, and roll
       the dice. This menu is open most of the time, so the bet keys work
       straight away. Press ``r`` to roll.
   * - ``C``
     - **Control.** Configure the game, change players and tables, switch
       the buddies between playing and watching, and pause or resume the
       buddies' rolls.
   * - ``V``
     - **View.** Show all the players, or one player, and move between them.
   * - ``S``
     - **Statistics.** The table and player statistics screens.
   * - ``H``
     - **Help.** Quick Start, the list of keys, and the address of this
       guide.
   * - ``Q``
     - **Quit.**

Each menu lists its choices with the key for each in square brackets, such as
``[p] Pass Line``. Press that key to choose. ``.`` or Esc closes a menu and
goes back one step. The Message Area can be scrolled with the arrow, Page Up,
Page Down, Home and End keys when no menu or dialog is open.

Dialogs
-------

When a choice needs more from you, a small window opens over the table. It
may ask for an amount, a name or a pick from a list, or it may ask you to
confirm. Enter accepts, and Esc cancels. Errors and warnings appear in their
own windows and wait until you acknowledge them.

Buddies and the Table
---------------------

The buddies place their bets on their own when betting opens. You roll the
dice for everyone by pressing ``r``, the buddies included. If you turn on
automatic buddy rolls (see Buddy Rolls), a buddy shooter rolls the dice itself
after a short wait, which you can cut short by pressing ``r``. While you have a
menu or a dialog open, or a statistics screen showing, the buddies wait for
you. When you are the shooter, you always roll the dice yourself.

.. include:: Players.inc

.. include:: Tables.inc

.. include:: Undo.inc

.. include:: QuickBets.inc

.. include:: ProgressiveBets.inc

.. include:: AutoOdds.inc

.. include:: BetFlags.inc

.. include:: MessageArea.inc

.. include:: Configuration.inc

.. include:: Statistics.inc

.. include:: Help.inc

.. include:: CommandLine.inc
