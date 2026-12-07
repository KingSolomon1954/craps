# -----------------------------------------------------------------
#
# Submake to build, pull and push containers
#
# -----------------------------------------------------------------

ifndef _INCLUDE_CONTAINERS_MAK
_INCLUDE_CONTAINERS_MAK := 1

ifndef D_MAK
    $(error Parent makefile must define 'D_MAK')
endif
ifndef D_CNTRS
    $(error Parent makefile must define 'D_CNTRS')
endif

include $(D_MAK)/container-tech.mak
include $(D_MAK)/container-names-gcc14.mak
include $(D_MAK)/container-names-gcc11.mak
include $(D_MAK)/container-names-alpine-static.mak
include $(D_MAK)/container-names-sphinx.mak
include $(D_MAK)/container-registry.mak

_D_CNTR_FILES := $(D_CNTRS)/spec-files

cntr-build-gcc14-tools:
	# Building gcc14 tools container
	$(CNTR_TECH) build -t $(CNTR_GCC_14_TOOLS_PATH) \
	    -f $(_D_CNTR_FILES)/dockerfile-gcc14-tools .

cntr-push-gcc14-tools: login-$(CNTR_GCC_14_TOOLS_REPO)
	# Pushing gcc14 tools container
	$(CNTR_TECH) push $(CNTR_GCC_14_TOOLS_PATH)

cntr-pull-gcc14-tools: login-$(CNTR_GCC_14_TOOLS_REPO)
	# Pulling gcc14 tools container
	$(CNTR_TECH) pull $(CNTR_GCC_14_TOOLS_PATH)

cntr-build-gcc11-tools:
	# Building gcc11 tools container
	$(CNTR_TECH) build -t $(CNTR_GCC_11_TOOLS_PATH) \
	    -f $(_D_CNTR_FILES)/dockerfile-gcc11-tools .

cntr-push-gcc11-tools: login-$(CNTR_GCC_11_TOOLS_REPO)
	# Pushing gcc11 tools container
	$(CNTR_TECH) push $(CNTR_GCC_11_TOOLS_PATH)

cntr-pull-gcc11-tools: login-$(CNTR_GCC_11_TOOLS_REPO)
	# Pulling gcc11 tools container
	$(CNTR_TECH) pull $(CNTR_GCC_11_TOOLS_PATH)

# The Alpine static tools image compiles the Conan libraries while it is
# being built, so building it takes a while. The build context is the
# Conan folder, which holds conanfile.py and prod.lock.
#
cntr-build-alpine-static-tools:
	# Building Alpine static tools container, compiles libraries, be patient
	$(CNTR_TECH) build -t $(CNTR_ALPINE_STATIC_TOOLS_PATH) \
	    -f $(_D_CNTR_FILES)/dockerfile-alpine-static-tools $(D_CONAN)

cntr-push-alpine-static-tools: login-$(CNTR_ALPINE_STATIC_TOOLS_REPO)
	# Pushing Alpine static tools container
	$(CNTR_TECH) push $(CNTR_ALPINE_STATIC_TOOLS_PATH)

cntr-pull-alpine-static-tools: login-$(CNTR_ALPINE_STATIC_TOOLS_REPO)
	# Pulling Alpine static tools container
	$(CNTR_TECH) pull $(CNTR_ALPINE_STATIC_TOOLS_PATH)

# Spike: build the game statically in the Alpine container, run the unit
# tests, and leave the result in _build/alpine-static. Touches nothing else.
#
_D_ALPINE_STATIC_OUT := $(abspath $(D_BLD))/alpine-static

cntr-spike-alpine-static:
	@$(D_SCP)/alpine-static-spike.bash $(CNTR_TECH) \
	    $(CNTR_ALPINE_STATIC_TOOLS_PATH) $(CURDIR) $(_D_ALPINE_STATIC_OUT)

# Runs the static binary on a few other distributions to show it needs
# nothing from them. Shows --version only. To play, see the end of the
# spike output.
#
_ALPINE_STATIC_TRY_IMAGES := docker.io/library/debian:12-slim \
                             docker.io/library/ubuntu:22.04 \
                             docker.io/library/fedora:41

cntr-try-alpine-static:
	@for img in $(_ALPINE_STATIC_TRY_IMAGES); do \
	    echo "== $$img"; \
	    $(CNTR_TECH) run --rm --volume $(_D_ALPINE_STATIC_OUT):/rc:ro \
	        $$img /rc/bin/royalcraps --version || exit 1; \
	done

cntr-build-sphinx-tools:
	# Building Sphinx tools container
	$(CNTR_TECH) build -t $(CNTR_SPHINX_TOOLS_PATH) \
	    -f $(_D_CNTR_FILES)/dockerfile-sphinx .

cntr-push-sphinx-tools: login-$(CNTR_SPHINX_TOOLS_REPO)
	# Pushing Sphinx tools container
	$(CNTR_TECH) push $(CNTR_SPHINX_TOOLS_PATH)

cntr-pull-sphinx-tools: login-$(CNTR_SPHINX_TOOLS_REPO)
	# Pulling Sphinx tools container
	$(CNTR_TECH) pull $(CNTR_SPHINX_TOOLS_PATH)

# ------------ Help Section ------------

HELP_TXT += "\n\
cntr-build-gcc14-tools,  Creates $(CNTR_GCC_14_TOOLS_NAME) image\n\
cntr-push-gcc14-tools,   Pushes  $(CNTR_GCC_14_TOOLS_NAME) to $(CNTR_GCC_14_TOOLS_REPO)\n\
cntr-pull-gcc14-tools,   Pulls   $(CNTR_GCC_14_TOOLS_NAME) from $(CNTR_GCC_14_TOOLS_REPO)\n\
cntr-build-gcc11-tools,  Creates $(CNTR_GCC_11_TOOLS_NAME) image\n\
cntr-push-gcc11-tools,   Pushes  $(CNTR_GCC_11_TOOLS_NAME) to $(CNTR_GCC_11_TOOLS_REPO)\n\
cntr-pull-gcc11-tools,   Pulls   $(CNTR_GCC_11_TOOLS_NAME) from $(CNTR_GCC_11_TOOLS_REPO)\n\
cntr-build-alpine-static-tools, Creates $(CNTR_ALPINE_STATIC_TOOLS_NAME) image, compiles libraries\n\
cntr-push-alpine-static-tools,  Pushes  $(CNTR_ALPINE_STATIC_TOOLS_NAME) to $(CNTR_ALPINE_STATIC_TOOLS_REPO)\n\
cntr-pull-alpine-static-tools,  Pulls   $(CNTR_ALPINE_STATIC_TOOLS_NAME) from $(CNTR_ALPINE_STATIC_TOOLS_REPO)\n\
cntr-spike-alpine-static,       Builds and tests a static binary in $(CNTR_ALPINE_STATIC_TOOLS_NAME)\n\
cntr-try-alpine-static,         Runs the static binary on other distributions\n\
cntr-build-sphinx-tools, Creates $(CNTR_SPHINX_TOOLS_NAME) image\n\
cntr-push-sphinx-tools,  Pushes  $(CNTR_SPHINX_TOOLS_NAME) to $(CNTR_SPHINX_TOOLS_REPO)\n\
cntr-pull-sphinx-tools,  Pulls   $(CNTR_SPHINX_TOOLS_NAME) from $(CNTR_SPHINX_TOOLS_REPO)\n\
"

endif
