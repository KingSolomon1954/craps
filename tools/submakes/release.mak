# -----------------------------------------------------------------
#
# Submake for the release pipeline. See ReleaseProcessSpec.md section 11.
#
# -----------------------------------------------------------------

ifndef _INCLUDE_RELEASE_MAK
_INCLUDE_RELEASE_MAK := 1

ifndef D_BLD
    $(error Parent makefile must define 'D_BLD')
endif
ifndef D_DOCS
    $(error Parent makefile must define 'D_DOCS')
endif
ifndef PROJ_NAME
    $(error Parent makefile must define 'PROJ_NAME')
endif
ifndef APP_EXEC
    $(error Parent makefile must define 'APP_EXEC')
endif

include $(D_MAK)/container-names-alpine-static.mak

# ------------ Release build, see ReleaseProcessSpec.md section 8 ------------
#
# The debug build and its unit tests run in the gcc container. The
# production binary is built in the Alpine static tools container as one
# fully static executable, and its unit tests run there too.
#
_D_REL_STATIC := $(abspath $(D_BLD))/release/static

release-build: release-build-debug release-build-static

release-build-debug: debug unit-test-debug

# RELEASE_BUILD=1 (set by the release pipeline after the version bump)
# stamps the binary with the contents of the version file. Without it the
# binary carries the development version from git describe.
#
release-build-static:
	@RELEASE_BUILD=$(RELEASE_BUILD) $(D_SCP)/release-build-static.bash \
	    $(CNTR_TECH) $(CNTR_ALPINE_STATIC_TOOLS_PINNED) $(CURDIR) \
	    $(_D_REL_STATIC)

# Runs the static binary on other distributions to show it needs nothing
# from them. Shows --version only. This grows into part of release-verify.
#
_RELEASE_TRY_IMAGES := docker.io/library/debian:12-slim \
                       docker.io/library/ubuntu:22.04 \
                       docker.io/library/fedora:41

release-try-distros:
	@for img in $(_RELEASE_TRY_IMAGES); do \
	    echo "== $$img"; \
	    $(CNTR_TECH) run --rm --volume $(_D_REL_STATIC):/rc:ro \
	        $$img /rc/bin/royalcraps --version || exit 1; \
	done

# Tarball from the static tree: third-party notices, LICENSE, install and
# uninstall scripts, SHA256SUMS. Builds nothing. Run release-build-static first.
#
release-package:
	@$(D_SCP)/release-package.bash $(_D_REL_STATIC) \
	    $(abspath $(D_BLD))/release $(CURDIR) $(PROJ_NAME)

# Checks the tarball as a player meets it: checksum, layout, static, version,
# plays from the unpacked folder and from an install. TARBALL is optional.
#
_RELEASE_TARBALL = $(or $(TARBALL),$(abspath $(D_BLD))/release/$(PROJ_NAME)-$(shell cat version)-linux-x86_64.tar.gz)

release-verify:
	@EXPECT_VERSION=$$(cat version) CNTR_TECH=$(CNTR_TECH) $(D_SCP)/release-verify.bash $(_RELEASE_TARBALL)

# Same, and repeats the version and play checks in other distributions.
release-verify-distros:
	@EXPECT_VERSION=$$(cat version) CNTR_TECH=$(CNTR_TECH) VERIFY_DISTROS="$(_RELEASE_TRY_IMAGES)" \
	    $(D_SCP)/release-verify.bash $(_RELEASE_TARBALL)


# ------------ The release pipeline, see ReleaseProcessSpec.md section 11 ------------
#
# LEVEL=major|minor|patch|same   PRERELEASE=rc.1 (or empty for a final release)
#
#   make release-dry-run LEVEL=major PRERELEASE=rc.1
#       everything except publishing, then says what publishing would do
#   make release-prepare LEVEL=...
#       the same, and leaves the new version and changelog in the working tree
#   make release-publish CONFIRM=yes
#       publishes what release-prepare made. The workflow runs this.
#
_D_REL_ABS := $(abspath $(D_BLD))/release

# Helper script tests, quick. Part of every release.
release-test-scripts:
	@$(D_SCP)/test-release-scripts.bash

# Release gate, the automated part. Changes nothing. With LEVEL it also
# computes the new version, checks its tag is free and the changelog has
# something to release.
release-check:
	@$(D_SCP)/release-check.bash version "$(LEVEL)" "$(PRERELEASE)"

# Same, but skips everything that needs the network.
release-check-offline:
	@RELEASE_CHECK_OFFLINE=1 $(D_SCP)/release-check.bash version "$(LEVEL)" "$(PRERELEASE)"

_need_level = @test -n "$(LEVEL)" || { \
	echo "LEVEL=major|minor|patch|same is required (PRERELEASE=rc.1 optional)"; exit 1; }

# Stage 1. Writes the next version into the version file (working tree only).
release-version:
	$(_need_level)
	@echo "Old version: $$(cat version)"
	@$(D_SCP)/bump-version.bash "$(LEVEL)" "$(PRERELEASE)" version > /dev/null
	@echo "New version: $$(cat version)"

# Stage 3. Static analysis and coverage. The release binary was already
# built and staged by release-build, so clobbering the debug tree is fine.
release-analysis:
	@$(MAKE) static-analysis
	@$(MAKE) code-coverage

# Stage 4. The docs for this version, with the reports just made, checked
# for the version and for placeholder pages.
release-docs:
	@$(MAKE) docs
	@CHECK_ONLY=yes $(D_SCP)/docs-publish-pages.bash $(DOCS_OUT) $(CURDIR) $$(cat version)

# Stage 5. Rolls the changelog (final releases) and writes the notes.
release-notes:
	@$(D_SCP)/release-notes.bash $(CURDIR) $$(cat version) $(_D_REL_ABS)/notes.md

# Everything the publish step needs, in one folder.
release-outgoing:
	@$(D_SCP)/release-outgoing.bash $(CURDIR) $(_D_REL_ABS) $(abspath $(DOCS_OUT)) \
	    $(_D_REL_ABS)/outgoing

# Stages 1 to 8 of the spec. Leaves the new version and changelog in the
# working tree, and the outgoing bundle in _build/release/outgoing.
release-prepare:
	$(_need_level)
	@$(MAKE) release-test-scripts
	@$(MAKE) release-check LEVEL="$(LEVEL)" PRERELEASE="$(PRERELEASE)" || \
	    { test -n "$(GATE_ADVISORY)" && echo "GATE_ADVISORY: continuing despite the failed gate (rehearsal only, this can never publish)"; }
	@$(MAKE) release-version LEVEL="$(LEVEL)" PRERELEASE="$(PRERELEASE)"
	@RELEASE_BUILD=1 $(MAKE) release-build
	@$(MAKE) release-analysis
	@$(MAKE) release-docs
	@$(MAKE) release-notes
	@$(MAKE) release-package
	@$(MAKE) release-verify-distros
	@$(MAKE) release-outgoing
	@echo
	@echo "Prepared v$$(cat version). The bundle is in $(_D_REL_ABS)/outgoing"

# GATE_ADVISORY=1 lets a rehearsal on a feature branch or a dirty tree run the
# build stages although the gate fails. release-publish refuses such a tree.
#
# The same, then puts the version file and changelog back and says what the
# publish step would do. Changes nothing in git.
release-dry-run:
	$(_need_level)
	@$(MAKE) release-prepare LEVEL="$(LEVEL)" PRERELEASE="$(PRERELEASE)"; rc=$$?; \
	    git checkout -- version etc/changelog.md; \
	    test $$rc -eq 0 || { echo "Dry run FAILED. version and changelog were put back."; exit $$rc; }; \
	    $(D_SCP)/release-publish.bash --plan $(CURDIR) $(_D_REL_ABS)/outgoing

# Stage 9. Publishes what release-prepare made. Runs only in GitHub Actions
# or with CONFIRM=yes. Draft release, commit and tag, publish, then the docs.
release-publish:
	@$(D_SCP)/release-publish.bash $(CURDIR) $(_D_REL_ABS)/outgoing

# Puts version and the changelog back after a release-prepare you do not
# want to keep. Discards any other edit to those two files as well.
release-reset:
	git checkout -- version etc/changelog.md

release-major: ; @$(MAKE) release-dry-run LEVEL=major PRERELEASE="$(PRERELEASE)"
release-minor: ; @$(MAKE) release-dry-run LEVEL=minor PRERELEASE="$(PRERELEASE)"
release-patch: ; @$(MAKE) release-dry-run LEVEL=patch PRERELEASE="$(PRERELEASE)"
release-same:  ; @$(MAKE) release-dry-run LEVEL=same  PRERELEASE="$(PRERELEASE)"

release-clean:
	rm -rf $(_D_REL_ABS)

.PHONY: release-check release-check-offline release-test-scripts \
        release-build release-build-debug release-build-static \
        release-try-distros release-package release-verify \
        release-verify-distros release-version release-analysis \
        release-docs release-notes release-outgoing release-prepare \
        release-dry-run release-publish release-reset \
        release-major release-minor release-patch release-same release-clean

# ------------ Help Section ------------

HELP_TXT += "\n\
release-build,    Debug build plus unit tests, and the static production build\n\
release-build-static, Static production binary and unit tests in $(CNTR_ALPINE_STATIC_TOOLS_NAME)\n\
release-try-distros, Runs the static binary on Debian, Ubuntu and Fedora\n\
release-package,  Builds the release tarball and SHA256SUMS from the static tree\n\
release-verify,   Verifies the tarball: layout, static, version, plays it\n\
release-verify-distros, Same, plus runs in Debian, Ubuntu and Fedora\n\
release-check,    Release gate checks, optional LEVEL= PRERELEASE=\n\
release-check-offline, Same without the network checks\n\
release-test-scripts, Tests of bump-version and the changelog tool\n\
release-version,  Writes the next version. LEVEL=major|minor|patch|same PRERELEASE=rc.1\n\
release-analysis, Static analysis and code coverage\n\
release-docs,     Builds and checks the docs for the release\n\
release-notes,    Rolls the changelog and writes the release notes\n\
release-prepare,  Stages 1 to 8, leaves the bundle in $(_D_REL_ABS)/outgoing\n\
release-dry-run,  release-prepare, put version and changelog back, show the publish plan\n\
release-publish,  Publishes the prepared release. CI, or CONFIRM=yes\n\
release-reset,    Puts version and etc/changelog.md back after release-prepare\n\
release-major,    Dry run of a major release (also -minor, -patch, -same)\n\
release-clean,    Deletes release $(_D_REL_ABS) artifacts\n\
"

endif
