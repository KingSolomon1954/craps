# -----------------------------------------------------------------
#
# Provides standard variables for the GCC 16 build container.
#
# -----------------------------------------------------------------
#
ifndef _INCLUDE_CONTAINER_NAMES_GCC_16_MAK
_INCLUDE_CONTAINER_NAMES_GCC_16_MAK := 1

CNTR_GCC_16_TOOLS_REPO  := ghcr.io
CNTR_GCC_16_TOOLS_IMAGE := kingsolomon1954/containers/gcc16-tools
CNTR_GCC_16_TOOLS_VER   := 16.2.0-1
CNTR_GCC_16_TOOLS_PATH  := $(CNTR_GCC_16_TOOLS_REPO)/$(CNTR_GCC_16_TOOLS_IMAGE):$(CNTR_GCC_16_TOOLS_VER)
CNTR_GCC_16_TOOLS_NAME  := gcc16-tools

endif
