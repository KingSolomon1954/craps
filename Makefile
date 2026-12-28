# -------------------------------------------------------
#
# File: Makefile
#
# Copyright (c) 2025 KingSolomon1954
#
# SPDX-License-Identifier: MIT
#
# -------------------------------------------------------
#
# Start Section
# To get started, issue one of these:
#
#     make help
#     make
#     make debug
#     make prod
#
# The default make is a debug build.
#
# There are two programs: the console one (cui, uses ncurses) and the
# graphical one (gui, uses SFML). Both are built unless you choose. For a
# single invocation:
#
#     make cui            (only the console program)
#     make gui            (only the graphical program)
#     make gcui           (both programs)
#
# Those build the default build type. To name the build type too, use UI:
#
#     make prod UI=cui
#     make both UI=both   (prod and debug, both programs)
#
# To change the defaults for later invocations (kept in _build):
#
#     make set-ui-cui     (same as UI=cui from now on)
#     make set-ui-gui     (same as UI=gui from now on)
#     make set-ui-both    (same as UI=both from now on)
#     make set-prod       (plain "make" builds prod)
#     make set-debug      (plain "make" builds debug)
#     make show-default-build
#
# Changing between them sets up the build tree again. No clean is needed.
# A program built earlier stays in the tree, but is not brought up to date
# while it is left out.
#
# To supply your own args to CMake do something like this:
#
#     make CMAKE_ARGS="-DCMAKE_BUILD_TYPE=Debug"
#
# To run sequential compiles (default is parallel):
#
#    make PROCS=1
#
# End Section
#
# -------------------------------------------------------

TOP       := .
D_MAIN    := $(TOP)/main
D_DOCS    := $(TOP)/docs
D_TOOLS   := $(TOP)/tools
D_SRC     := $(TOP)/src
D_BLD  	  := $(TOP)/_build
D_MAK     := $(D_TOOLS)/submakes
D_SCP     := $(D_TOOLS)/scripts
D_CONAN   := $(D_TOOLS)/conan
D_CNTRS   := $(D_TOOLS)/containers
PROJ_NAME := RoyalCraps
APP_EXEC  := royalcraps

all: all-relay

include $(D_MAK)/container-tech.mak
include $(D_MAK)/version-vars.mak
include $(D_MAK)/cpp.mak
include $(D_MAK)/conan-consumer.mak
include $(D_MAK)/cpp-unit-test.mak
include $(D_MAK)/cpp-code-coverage.mak
include $(D_MAK)/cpp-static-analysis.mak
include $(D_MAK)/release.mak
include $(D_CNTRS)/containers.mak
include $(D_MAK)/spelling.mak
include $(D_MAK)/print-debug.mak
include $(D_MAK)/help.mak
include $(D_DOCS)/docs.mak

# include $(D_MAK)/uncrustify.mak

all-relay: app

.PHONY: all all-relay

# ------------ Help Section ------------

HELP_TXT += "\n\
all,   Build the repo\n\
"
