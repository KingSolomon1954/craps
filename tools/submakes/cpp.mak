# -----------------------------------------------------------------
#
# Submake for C++ compiles with CMake and Conan
#
# -----------------------------------------------------------------

ifndef _INCLUDE_CPP_MAK
_INCLUDE_CPP_MAK := 1

ifndef D_BLD
    $(error Parent makefile must define 'D_BLD')
endif
ifndef D_MAK
    $(error Parent makefile must define 'D_MAK')
endif
ifndef D_SRC
    $(error Parent makefile must define 'D_SRC')
endif

include $(D_MAK)/start-cpp-bld-container.mak

# -------- Build Folders --------

# Tie in with folder layout in conanfile.py
D_BLD_DEBUG := $(D_BLD)/debug
D_BLD_PROD  := $(D_BLD)/prod

# Sentinel files, tie in with Conan init
CONAN_INSTALL_DONE_PROD  := $(D_BLD_PROD)/generators/.init-done
CONAN_INSTALL_DONE_DEBUG := $(D_BLD_DEBUG)/generators/.init-done

# -------- Default UI Section --------

# This file remembers which user interfaces to build: cui (console, uses
# ncurses), gui (graphical, uses SFML) or both.
DEFAULT_UI_TYPE_FILE := $(D_BLD)/default-ui-build-type.txt

# Set to a default ahead of reading it from file.
DEFAULT_UI := both

# If the file doesn't exist, Make creates it, see below.
ifneq ($(findstring clean,$(MAKECMDGOALS)),clean)
    -include $(DEFAULT_UI_TYPE_FILE)
endif

# UI=cui, gui or both on the command line wins, for that one invocation.
UI ?= $(DEFAULT_UI)

ifeq "$(UI)" "cui"
    CMAKE_UI_ARGS := -DBUILD_CUI=ON  -DBUILD_GUI=OFF
    UI_NEEDS_SFML := no
else ifeq "$(UI)" "gui"
    CMAKE_UI_ARGS := -DBUILD_CUI=OFF -DBUILD_GUI=ON
    UI_NEEDS_SFML := yes
else ifeq "$(UI)" "both"
    CMAKE_UI_ARGS := -DBUILD_CUI=ON  -DBUILD_GUI=ON
    UI_NEEDS_SFML := yes
else
    $(error bad value for UI: "$(UI)", use cui, gui or both)
endif

# Each build tree records what it was last set up for. A record is
# rewritten only when that changes. A change of UI makes CMake set up the
# tree again. Conan runs again only when SFML is added or dropped.
_UI_USED_PROD    := $(D_BLD_PROD)/ui-build-type-used.txt
_UI_USED_DEBUG   := $(D_BLD_DEBUG)/ui-build-type-used.txt
_SFML_USED_PROD  := $(D_BLD_PROD)/ui-sfml-used.txt
_SFML_USED_DEBUG := $(D_BLD_DEBUG)/ui-sfml-used.txt

$(D_BLD_PROD)/Makefile:      $(_UI_USED_PROD)
$(D_BLD_DEBUG)/Makefile:     $(_UI_USED_DEBUG)
$(CONAN_INSTALL_DONE_PROD):  $(_SFML_USED_PROD)
$(CONAN_INSTALL_DONE_DEBUG): $(_SFML_USED_DEBUG)

$(_UI_USED_PROD) $(_UI_USED_DEBUG): _force-ui-check
	@mkdir -p $(@D)
	@echo "UI := $(UI)" | cmp -s - $@ || echo "UI := $(UI)" > $@

$(_SFML_USED_PROD) $(_SFML_USED_DEBUG): _force-ui-check
	@mkdir -p $(@D)
	@echo "SFML := $(UI_NEEDS_SFML)" | cmp -s - $@ || \
	    echo "SFML := $(UI_NEEDS_SFML)" > $@

.PHONY: _force-ui-check

# -------- CMake Section --------

$(D_BLD_PROD)/Makefile: $(CONAN_INSTALL_DONE_PROD)
	$(CPP_BLD_CNTR_EXEC) cmake $(D_SRC) \
	    -B $(D_BLD_PROD) \
	    -DCMAKE_BUILD_TYPE=Release \
	    $(CMAKE_UI_ARGS) \
	    -DCMAKE_TOOLCHAIN_FILE=generators/conan_toolchain.cmake
	@touch $@

$(D_BLD_DEBUG)/Makefile: $(CONAN_INSTALL_DONE_DEBUG)
	$(CPP_BLD_CNTR_EXEC) cmake $(D_SRC) \
	    -B $(D_BLD_DEBUG) \
	    -DCMAKE_BUILD_TYPE=Debug \
	    $(CMAKE_UI_ARGS) \
	    -DCMAKE_TOOLCHAIN_FILE=generators/conan_toolchain.cmake
	@touch $@

# Directly invoke cmake's Makefile in prod build folder
_build-it-prod: $(D_BLD_PROD)/Makefile
	$(CPP_BLD_CNTR_EXEC) make -C $(D_BLD_PROD) -j$(PROCS)

# Directly invoke cmake's Makefile in debug build folder
_build-it-debug: $(D_BLD_DEBUG)/Makefile
	$(CPP_BLD_CNTR_EXEC) make -C $(D_BLD_DEBUG) -j$(PROCS)

.PHONY: _build-it-prod _build-it-debug

# -------- Last Build Type Section --------

# This file remembers the default build type (Release or Debug)
DEFAULT_BLD_TYPE_FILE := $(D_BLD)/default-build-type.txt

# Set last build type to a default ahead of reading it from file.
DEFAULT_BUILD_TYPE := Debug

# Read BUILD_TYPE from file if file exists. Sets the DEFAULT_BUILD_TYPE
# var.  If file doesn't exist, then Make executes the target
# $(DEFAULT_BLD_TYPE_FILE) following this ifeq check. The file is created
# with default of "Debug".
#
ifneq ($(findstring clean,$(MAKECMDGOALS)),clean)
    -include $(DEFAULT_BLD_TYPE_FILE)
endif

$(D_BLD):
	@mkdir -p $(D_BLD)

# The folder is an order-only prerequisite (after the "|"). Otherwise any
# new file in it makes these files look out of date, and that resets them.
$(DEFAULT_BLD_TYPE_FILE): | $(D_BLD)
	@echo "DEFAULT_BUILD_TYPE := Debug" > $@

$(DEFAULT_UI_TYPE_FILE): | $(D_BLD)
	@echo "DEFAULT_UI := both" > $@

_set-build-type-prod:
	@echo "DEFAULT_BUILD_TYPE := Release" > $(DEFAULT_BLD_TYPE_FILE)
	@cat $(DEFAULT_BLD_TYPE_FILE)

_set-build-type-debug:
	@echo "DEFAULT_BUILD_TYPE := Debug" > $(DEFAULT_BLD_TYPE_FILE)
	@cat $(DEFAULT_BLD_TYPE_FILE)

_set-ui-type-cui _set-ui-type-gui _set-ui-type-both: _set-ui-type-%: | $(D_BLD)
	@echo "DEFAULT_UI := $*" > $(DEFAULT_UI_TYPE_FILE)
	@cat $(DEFAULT_UI_TYPE_FILE)

_set-build-type-show:
	@echo "DEFAULT_BUILD_TYPE := $(DEFAULT_BUILD_TYPE)"
	@echo "DEFAULT_UI := $(DEFAULT_UI)"

set-prod: _set-build-type-prod

set-debug: _set-build-type-debug

set-ui-cui: _set-ui-type-cui

set-ui-gui: _set-ui-type-gui

set-ui-both: _set-ui-type-both

set-show: _set-build-type-show

show-default-build: set-show

.PHONY: set-prod set-debug set-show \
        set-ui-cui set-ui-gui set-ui-both \
        _set-ui-type-cui _set-ui-type-gui _set-ui-type-both \
        _set-build-type-prod _set-build-type-debug \
        _set-build-type-show show-default-build

# -------- Top Level Targets --------

ifeq "$(DEFAULT_BUILD_TYPE)" "Release"
    app: prod
else ifeq "$(DEFAULT_BUILD_TYPE)" "Debug"
    app: debug
else
    $(error bad value for DEFAULT_BUILD_TYPE: "$(DEFAULT_BUILD_TYPE)")
endif

both:  prod debug

prod:  start-cpp-bld-container _build-it-prod

debug: start-cpp-bld-container _build-it-debug

# The default build type, with the UI chosen for this one invocation. For
# the other build type use UI, as in "make prod UI=cui".
cui:
	@$(MAKE) --no-print-directory app UI=cui

gui:
	@$(MAKE) --no-print-directory app UI=gui

gcui:
	@$(MAKE) --no-print-directory app UI=both

.PHONY: app both prod debug cui gui gcui

# ------------ CPP Clean Section ------------

clean::
	rm -rf $(D_BLD)

clean-prod:
	rm -rf $(D_BLD_PROD)

clean-debug:
	rm -rf $(D_BLD_DEBUG)

.PHONY: clean clean-prod clean-debug

# ------------ Help Section ------------

HELP_TXT += "\n\
app,                Builds the default tree. Initial default is debug\n\
debug,              Builds the debug tree\n\
prod,               Builds the prod tree\n\
both,               Builds both prod and debug\n\
cui,                Builds only the console program, same as UI=cui\n\
gui,                Builds only the graphical program, same as UI=gui\n\
gcui,               Builds both programs, same as UI=both\n\
clean,              Deletes $(D_BLD) dir\n\
clean-prod,         Deletes prod build tree\n\
clean-debug,        Deletes debug build tree\n\
set-prod,           Sets default build to prod\n\
set-debug,          Sets default build to debug\n\
set-ui-cui,         Sets default build to only the console program\n\
set-ui-gui,         Sets default build to only the graphical program\n\
set-ui-both,        Sets default build to both programs (initial default)\n\
show-default-build, Show the default build type and UI\n\
"

endif
