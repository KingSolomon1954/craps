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

endif
