# -----------------------------------------------------------------
#
# Submake to create a release tarball
# 
# -----------------------------------------------------------------

ifndef _INCLUDE_RELEASE_TARBALL_MAK
_INCLUDE_RELEASE_TARBALL_MAK := 1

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
_RELEASE_TARBALL = $(or $(TARBALL),$(firstword $(wildcard $(abspath $(D_BLD))/release/$(PROJ_NAME)-*-linux-x86_64.tar.gz)))

release-verify:
	@CNTR_TECH=$(CNTR_TECH) $(D_SCP)/release-verify.bash $(_RELEASE_TARBALL)

# Same, and repeats the version and play checks in other distributions.
release-verify-distros:
	@CNTR_TECH=$(CNTR_TECH) VERIFY_DISTROS="$(_RELEASE_TRY_IMAGES)" \
	    $(D_SCP)/release-verify.bash $(_RELEASE_TARBALL)

release-major: BUMP := major
release-major: release

release-minor: BUMP := minor
release-minor: release

release-patch: BUMP := patch
release-patch: release

# Release gate, the automated part. Changes nothing. LEVEL is optional:
# with LEVEL=major|minor|patch it also checks that the tag the release
# would create does not already exist. See ReleaseProcessSpec.md.
#
release-check:
	@$(D_SCP)/release-check.bash version $(LEVEL)

# Same, but skips everything that needs the network.
release-check-offline:
	@RELEASE_CHECK_OFFLINE=1 $(D_SCP)/release-check.bash version $(LEVEL)

# Runs all the release targets similar to the Release workflow, but here
# nothing is actually checked-in or tagged. This allows for developing,
# debugging and confirming release targets and artifacts.

release: bump-version \
	 update-changelog \
	 docs \
	 docs-publish \
	 create-tarball \
	 test-tarball

bump-version:
	@git checkout version   # Always start fresh, allow back-to-back runs
	@echo "Bumping \"$(BUMP)\" version"
	@echo "Old version: $$(cat version)"
	@$(D_SCP)/bump-version.bash $(BUMP) version
	@echo "New version: $$(cat version)"

update-changelog:
	@echo "Updating changelog"
	@$(D_SCP)/update-changelog.bash > etc/changelog.md

_D_REL:=$(D_BLD)/release

create-tarball:
	PROJ_VERSION=$$(cat version); \
	PROJ_NAME_AND_VERSION="$(PROJ_NAME)-$${PROJ_VERSION}" ; \
	APP_EXEC_AND_VERSION="$(APP_EXEC)-$${PROJ_VERSION}" ; \
	TAR_FILE=$(_D_REL)/$${PROJ_NAME_AND_VERSION}.tgz; \
	TAR_TOP=$(_D_REL)/tarball-staging/$${PROJ_NAME_AND_VERSION}; \
	mkdir -p $${TAR_TOP}; \
	cp -p version $${TAR_TOP}/; \
	cp -p etc/changelog.md $${TAR_TOP}/; \
	cp -p _build/debug/bin/$(APP_EXEC)  $${TAR_TOP}/$(APP_EXEC)-db; \
	cp -p _build/prod/bin/$(APP_EXEC)   $${TAR_TOP}/$(APP_EXEC); \
	tar -czf $${TAR_FILE} --directory=$${TAR_TOP}/.. .; \
	# Create some handoff info to simplify pipeline runs; \
	echo "$$PROJ_VERSION"         > $(_D_REL)/app-version; \
	echo "$$APP_EXEC_AND_VERSION" > $(_D_REL)/app-name; \
	echo "$$TAR_FILE"             > $(_D_REL)/tarfile-name

test-tarball:
	@echo "Testing tarball"
	@$(D_SCP)/test-tarball.bash $(D_BLD) $$(cat $(_D_REL)/tarfile-name)

release-clean:
	rm -rf $(_D_REL)

.PHONY: release-check release-check-offline \
        release-build release-build-debug release-build-static \
        release-try-distros release-package release-verify \
        release-verify-distros \
        create-tarball bump-version \
        update-changelog test-tarball \
        release-major release-minor \
        release-patch release-clean

# ------------ Help Section ------------

HELP_TXT += "\n\
release-build,    Debug build plus unit tests, and the static production build\n\
release-build-static, Static production binary and unit tests in $(CNTR_ALPINE_STATIC_TOOLS_NAME)\n\
release-try-distros, Runs the static binary on Debian, Ubuntu and Fedora\n\
release-package,  Builds the release tarball and SHA256SUMS from the static tree\n\
release-verify,   Verifies the tarball: layout, static, version, plays it\n\
release-verify-distros, Same, plus runs in Debian, Ubuntu and Fedora\n\
release-check,    Release gate checks, optional LEVEL=major|minor|patch\n\
release-check-offline, Same without the network checks\n\
create-tarball,   Creates a release tarball\n\
update-changelog, Updates changelog\n\
bump-version,     Update version file\n\
release-major,    Runs makefile targets for a major release\n\
release-minor,    Runs makefile targets for a minor release\n\
release-patch,    Runs makefile targets for a patch release\n\
release-clean,    Deletes release $(_D_REL) artifacts\n\
"

endif
