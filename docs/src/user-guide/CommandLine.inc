.. Conventions are the same as in Statistics.inc: **bold** for the first use
.. of a defined term, *italic* for emphasis, ``literal`` for file names,
.. settings and commands, and Notes for things that commonly surprise people.

.. _Command Line:

Running |AppName| from the Command Line
=======================================

|AppName| runs in a terminal window. Start it with:

.. code-block:: text

   royalcraps [options]

With no options the game starts, loads your last game and shows the table.
Options change how a single run behaves. None of them is remembered. The
next run starts again from your settings (see :ref:`Overriding Settings
Temporarily`).

.. note::

   The terminal must be at least 41 rows by 100 columns. If it is smaller,
   the game asks to resize it, and if that fails it stops and tells you the
   size it needs.

Options
-------

``-h``, ``--help``
   Print the list of options and exit.

``-v``, ``--version``
   Print the version, who built it and when, then exit.

``--animation-speed`` *speed*
   Set the dice roll animation for this run: ``off``, ``fast``, ``normal``
   or ``slow``. Anything else stops the game with a message listing the
   choices.

``--usr-config-dir`` *directory*
   Use *directory* instead of ``~/.config/royalcraps`` for your
   ``config.yaml``.

``--usr-data-dir`` *directory*
   Use *directory* instead of ``~/.local/share/royalcraps`` for your players,
   tables and records.

``--usr-state-dir`` *directory*
   Use *directory* instead of ``~/.local/state/royalcraps`` for ``state.yaml``
   and the log files.

``--sys-config-dir`` *directory*
   Use *directory* instead of the shared files that come with the game: the
   tables, the buddy players and the default settings.

``--debug`` and ``--no-debug``
   Turn the detailed log on or off for this run.

``--trace`` and ``--no-trace``
   Turn the very detailed log on or off for this run. It is large, so use
   it only when you are chasing a problem.

.. note::

   Pointing all three ``--usr-`` directories at a new, empty directory gives
   you a brand new game, exactly as on a first run, without touching your
   real players. It is a safe way to try the game out.

Environment Variables
---------------------

``ROYALCRAPS_START_TABLE``
   The table to start at, in place of the one in ``config.yaml``.

A command line option beats an environment variable, and an environment
variable beats ``config.yaml``.

Exit Status
-----------

|AppName| exits with ``0`` after a normal quit, ``--help`` or
``--version``. It exits with ``1`` after printing a message about a problem
it could not recover from, such as an unknown option or a bad value.
