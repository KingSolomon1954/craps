Roll Log Purpose
^^^^^^^^^^^^^^^^

Several parts of the CUI show past rolls: the one-line roll history under
the title bar, the Deep Roll History and Deep Point History popups, and the
Roll History statistics screen. They need the same facts about each roll,
including whether it was a seven out, a pass line winner or established a
point, because those pick the roll's color.

The Craps Engine keeps those facts. Each ``CrapsTable`` owns a
``RollRecorder`` and a ``PointRecorder``, and the displays read them. The
table knows each roll before the dice land, so the View must not show a
record before then. ``ShownRolls`` handles that.

Roll Log Participants
^^^^^^^^^^^^^^^^^^^^^

* ``Craps::RollRecorder`` holds ``RollRecord`` values, newest first. A
  record has the roll number the dice reported, the two dice and three
  flags: ``sevenOut``, ``passLineWinner`` and ``point``. It keeps at most
  ``Capacity`` records (120) and drops the oldest. ``CrapsTable`` adds a
  record when the dice are thrown and marks it as the roll is settled.
* ``Craps::PointRecorder`` is described under Point Log below.
* ``CrapsReaders`` gives the View the active table's records:
  ``readRollRecords`` and ``readPointRecords`` take the number of the last
  roll shown and return only what was known by then.
* ``ShownRolls`` is a small singleton that remembers the number of the last
  roll the View has shown. It keeps no rolls of its own.
* ``WindowRollHistory`` formats and draws the shown rolls in the format the
  person chose.
* ``DialogDeepRollHistory`` is a fixed-size popup showing the whole log as
  20 rows of 6 columns, newest at the top of the first column, reading down
  each column in turn. It always uses the most detailed format. It keeps
  nothing of its own and has no dependency on any menu: whatever offers it
  calls ``show()``.

Roll Log Rules
^^^^^^^^^^^^^^

* The recorders belong to the table. Each table keeps its own, so switching
  tables does not clear them and a table shows its own history when it
  comes back. Starting a new session (``CrapsTable::resetStats``) clears
  them. They are not saved: they hold only what was rolled since the
  program started.
* ``ShownRolls`` moves to a roll number when the held dice event runs. That
  work order is held and released with the dice animation (see Dice Roll
  Animation Synchronization), so the history never shows a roll, its
  colors or a finished point cycle before the dice have landed. On a table
  switch it moves to the newest roll of the new table, since everything
  that table rolled before has been seen.
* The marks apply to the newest record only and do nothing when the log is
  empty.
* Because the flags are stored per roll, changing the format redraws the
  entire history with its colors intact. Nothing has to be recomputed.
* ``Capacity`` is the number of cells in the popup. It is a fixed
  constant, not a user setting. The engine's ``TableManager::MaxRecentRolls``
  is kept at the same value.

Roll History Format Setting
^^^^^^^^^^^^^^^^^^^^^^^^^^^

The format is a number from 1, the most compact, to 4, the most detailed:
``7 8 6``, ``7,8,6``, ``7(34) 8(44) 6(33)`` and ``7(3,4) 8(4,4) 6(3,3)``.
It follows the same path as the animation speed. The configuration key is
``rollHistory.format``. A choice made in the Control, Configure menu is sent
as ``ReqSetRollHistoryFormat`` and stored in the highest priority
configuration layer. The Controller answers with
``UslRollHistoryFormatChanged``, and the dispatcher redraws the screen. The
answer is needed because the request is handled on another thread, so
redrawing when the picker closes could happen before the new format is set.
``WindowRollHistory`` reads the setting each time it draws. The choice is
remembered in ``state.yaml`` at quit unless ``config.yaml`` states it.

Point Log
^^^^^^^^^

The Deep Point History popup, ``DialogDeepPointHistory``, lists the last 20
point cycles with the point, the span and the result, newest first. It is
reached from the View menu (``t``). Like the roll log, its memory is the
table's: ``Craps::PointRecorder``, owned by ``CrapsTable``, holds
``PointRecord`` values with the number of the roll that ended each cycle. The
View reads them through ``ShownRolls``, which gives only the cycles that ended
on a roll already shown, so a cycle is never shown before the dice have
landed. Each table keeps its own cycles, and a new session starts them over.

* A cycle starts with the point established and ends with a seven out or a
  pass line winner.
* The span is the number of rolls after the point roll, up to and including
  the deciding roll. A point made on the very next roll has a span of 1.
* A decision with no cycle open, which happens when the point was set before
  the recorder started or was cleared, is ignored.
* Rows are colored as the point winner and the seven out are in the roll
  history. The log keeps at most 20 cycles and is not saved.

The engine's per-bet distance is not used. It counts the rolls from when a
bet was placed, so it includes the come-out roll and differs between bets.
