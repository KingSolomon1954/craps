*************************
Licenses and Usage Rights
*************************

This page announces the open source licenses and usage
rights that apply to this application. Each name below links to
the license text of that component.

.. toctree::
   :maxdepth: 1
   :hidden:

   /licenses/ncurses
   /licenses/fmt
   /licenses/rang
   /licenses/yaml-cpp
   /licenses/cxxopts
   /licenses/cinzel
   /licenses/libre-baskerville
   /licenses/musl
   /licenses/gcc-runtime
   /licenses/cpp-bootstrap
   /licenses/conan
   /licenses/doctest

In the Game
===========

These libraries are part of the game you run.

* :doc:`ncurses<ncurses>` - terminal user interface library

* :doc:`{fmt}<fmt>` - alternative to C stdio and C++ iostreams

* :doc:`rang<rang>` - library for terminal goodies

* :doc:`yaml-cpp<yaml-cpp>` - A YAML parser and emitter in C++

* :doc:`cxxopts<cxxopts>` - Lightweight C++ command line option parser

In the Graphical Edition
========================

The graphical edition is in development. These fonts come with it.

* :doc:`Cinzel<cinzel>` - the font of the headings

* :doc:`Libre Baskerville<libre-baskerville>` - the font of the text

In the Static Linux Edition
===========================

The static Linux edition is one executable that needs nothing from the
system it runs on. In addition to the libraries above, it contains the
following runtime libraries.

* :doc:`musl libc<musl>` - the C standard library

* :doc:`GCC Runtime Libraries<gcc-runtime>` - libstdc++ and libgcc

Used to Build and Test
======================

These tools are used to build and test the game. They are not part of
what you run.

* :doc:`C++ Bootstrap Project<cpp-bootstrap>` - C++ Bootstrap Project

* :doc:`Conan Package Manager<conan>` - a C++ package manager

* :doc:`doctest<doctest>` - a C++ unit testing framework
