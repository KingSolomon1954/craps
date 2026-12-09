# -----------------------------------------------------------------
#
# Submake to publish the built docs as a version on the gh-pages branch.
# See ReleaseProcessSpec.md section 12.2.
#
# -----------------------------------------------------------------

ifndef _INCLUDE_DOCS_PUBLISH_MAK
_INCLUDE_DOCS_PUBLISH_MAK := 1

ifndef D_SCP
    $(error Parent makefile must define 'D_SCP')
endif
ifndef DOCS_OUT
    $(error Parent makefile must define 'DOCS_OUT')
endif

# Docs version: the contents of the version file unless VERSION=X.Y.Z is given.
_DOCS_PUB_VERSION = $(or $(VERSION),$(shell cat version))

# Everything except the push. Commits "Docs vX.Y.Z" on a local gh-pages
# working tree in _build/gh-pages. Run "make docs" first.
release-docs-stage:
	@$(D_SCP)/docs-publish-pages.bash $(DOCS_OUT) $(CURDIR) $(_DOCS_PUB_VERSION)

# The real thing: same, then pushes gh-pages to origin.
release-docs-publish:
	@PUSH=yes $(D_SCP)/docs-publish-pages.bash $(DOCS_OUT) $(CURDIR) $(_DOCS_PUB_VERSION)

.PHONY: release-docs-stage release-docs-publish

HELP_TXT += "\n\
release-docs-stage,   Adds the built docs as a version in a local gh-pages tree (dry run)\n\
release-docs-publish, Same, then pushes gh-pages. VERSION=, FORCE=yes optional\n\
"

endif
