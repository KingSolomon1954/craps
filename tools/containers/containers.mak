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
include $(D_MAK)/container-names-gcc16.mak
include $(D_MAK)/container-names-gcc14.mak
include $(D_MAK)/container-names-gcc11.mak
include $(D_MAK)/container-names-alpine-static.mak
include $(D_MAK)/container-names-sphinx.mak
include $(D_MAK)/container-registry.mak

_D_CNTR_FILES := $(D_CNTRS)/spec-files

# The gcc16 tools image also compiles the Conan libraries. The build context is
# the Conan folder, which holds conanfile.py and the lock files.
#
cntr-build-gcc16-tools:
	# Building gcc16 tools container, compiles libraries, be patient
	$(CNTR_TECH) build -t $(CNTR_GCC_16_TOOLS_PATH) \
	    -f $(_D_CNTR_FILES)/dockerfile-gcc16-tools $(D_CONAN)

cntr-push-gcc16-tools: login-$(CNTR_GCC_16_TOOLS_REPO)
	# Pushing gcc16 tools container
	$(CNTR_TECH) push $(CNTR_GCC_16_TOOLS_PATH)

cntr-pull-gcc16-tools: login-$(CNTR_GCC_16_TOOLS_REPO)
	# Pulling gcc16 tools container
	$(CNTR_TECH) pull $(CNTR_GCC_16_TOOLS_PATH)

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
	$(CNTR_TECH) pull $(CNTR_ALPINE_STATIC_TOOLS_PINNED)

# Prints the digest the registry serves for the pushed image. Record it in
# tools/submakes/container-names-alpine-static.mak so release builds
# use exactly this image.
#
# The local copy is removed and the tag is pulled again, so the answer comes
# from the registry and not from what this machine remembers. The local list
# of digests (RepoDigests) can name a digest the registry never had, for
# example one left from an earlier push, and then a pull by digest fails
# with "manifest unknown".
#
cntr-digest-alpine-static-tools: login-$(CNTR_ALPINE_STATIC_TOOLS_REPO)
	@echo "Pulling $(CNTR_ALPINE_STATIC_TOOLS_PATH) fresh from the registry ..." >&2
	@$(CNTR_TECH) rmi -f $(CNTR_ALPINE_STATIC_TOOLS_PATH) > /dev/null 2>&1 || true
	@$(CNTR_TECH) pull --quiet $(CNTR_ALPINE_STATIC_TOOLS_PATH) > /dev/null || \
	    { echo "Cannot pull the tag. Push the image first: make cntr-push-alpine-static-tools" >&2; exit 1; }
	@d=$$($(CNTR_TECH) image inspect --format '{{.Digest}}' $(CNTR_ALPINE_STATIC_TOOLS_PATH)); \
	case "$$d" in sha256:*) ;; *) echo "No digest found" >&2; exit 1;; esac; \
	echo "CNTR_ALPINE_STATIC_TOOLS_DIGEST := $$d"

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
cntr-build-gcc16-tools,  Creates $(CNTR_GCC_16_TOOLS_NAME) image, compiles libraries\n\
cntr-push-gcc16-tools,   Pushes  $(CNTR_GCC_16_TOOLS_NAME) to $(CNTR_GCC_16_TOOLS_REPO)\n\
cntr-pull-gcc16-tools,   Pulls   $(CNTR_GCC_16_TOOLS_NAME) from $(CNTR_GCC_16_TOOLS_REPO)\n\
cntr-build-gcc14-tools,  Creates $(CNTR_GCC_14_TOOLS_NAME) image\n\
cntr-push-gcc14-tools,   Pushes  $(CNTR_GCC_14_TOOLS_NAME) to $(CNTR_GCC_14_TOOLS_REPO)\n\
cntr-pull-gcc14-tools,   Pulls   $(CNTR_GCC_14_TOOLS_NAME) from $(CNTR_GCC_14_TOOLS_REPO)\n\
cntr-build-gcc11-tools,  Creates $(CNTR_GCC_11_TOOLS_NAME) image\n\
cntr-push-gcc11-tools,   Pushes  $(CNTR_GCC_11_TOOLS_NAME) to $(CNTR_GCC_11_TOOLS_REPO)\n\
cntr-pull-gcc11-tools,   Pulls   $(CNTR_GCC_11_TOOLS_NAME) from $(CNTR_GCC_11_TOOLS_REPO)\n\
cntr-build-alpine-static-tools, Creates $(CNTR_ALPINE_STATIC_TOOLS_NAME) image, compiles libraries\n\
cntr-push-alpine-static-tools,  Pushes  $(CNTR_ALPINE_STATIC_TOOLS_NAME) to $(CNTR_ALPINE_STATIC_TOOLS_REPO)\n\
cntr-pull-alpine-static-tools,  Pulls   $(CNTR_ALPINE_STATIC_TOOLS_NAME) from $(CNTR_ALPINE_STATIC_TOOLS_REPO)\n\
cntr-digest-alpine-static-tools, Prints the digest of the pushed $(CNTR_ALPINE_STATIC_TOOLS_NAME) image\n\
cntr-build-sphinx-tools, Creates $(CNTR_SPHINX_TOOLS_NAME) image\n\
cntr-push-sphinx-tools,  Pushes  $(CNTR_SPHINX_TOOLS_NAME) to $(CNTR_SPHINX_TOOLS_REPO)\n\
cntr-pull-sphinx-tools,  Pulls   $(CNTR_SPHINX_TOOLS_NAME) from $(CNTR_SPHINX_TOOLS_REPO)\n\
"

endif
