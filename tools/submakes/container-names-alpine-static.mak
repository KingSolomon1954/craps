# -----------------------------------------------------------------
#
# Provides standard variables for the Alpine static build container.
#
# This container builds the fully static, musl based release binary.
# It is not the day to day build container. See
# containers/spec-files/dockerfile-alpine-static-tools
#
# -----------------------------------------------------------------
#
ifndef _INCLUDE_CONTAINER_NAMES_ALPINE_STATIC_MAK
_INCLUDE_CONTAINER_NAMES_ALPINE_STATIC_MAK := 1

CNTR_ALPINE_STATIC_TOOLS_REPO  := ghcr.io
CNTR_ALPINE_STATIC_TOOLS_IMAGE := kingsolomon1954/containers/alpine-static-tools
CNTR_ALPINE_STATIC_TOOLS_VER   := 3.21
CNTR_ALPINE_STATIC_TOOLS_PATH  := $(CNTR_ALPINE_STATIC_TOOLS_REPO)/$(CNTR_ALPINE_STATIC_TOOLS_IMAGE):$(CNTR_ALPINE_STATIC_TOOLS_VER)
CNTR_ALPINE_STATIC_TOOLS_NAME  := alpine-static-tools

# The release build must use exactly the image that was tested. After
# pushing a new image, run "make cntr-digest-alpine-static-tools" and
# paste the value here. While empty, the tag in _PATH is used.
CNTR_ALPINE_STATIC_TOOLS_DIGEST := sha256:a8d5eebd9a7f9beca7b85783a0bfdf0387afab0e000bba25a359ecce06908646

# What the release build runs: the image by digest when one is recorded.
CNTR_ALPINE_STATIC_TOOLS_PINNED := $(if $(CNTR_ALPINE_STATIC_TOOLS_DIGEST),$(CNTR_ALPINE_STATIC_TOOLS_REPO)/$(CNTR_ALPINE_STATIC_TOOLS_IMAGE)@$(CNTR_ALPINE_STATIC_TOOLS_DIGEST),$(CNTR_ALPINE_STATIC_TOOLS_PATH))

endif
