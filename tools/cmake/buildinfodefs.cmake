# Generate the C++ include header "BuildInfoDefs.h" 
#
# This cmake include file generates the C++ include header
# "BuildInfoDefs.h" for directly compiling into the application its
# build version and build dates.
#
# The strategy for build dates and versions adheres to the concept of
# "Reproducible builds" as discussed in the following article.
#
# https://reproducible-builds.org/docs/source-date-epoch/
#
# Basically you only bump versions/dates if something changes, such that
# in the future you can perform a new build against the old code and
# then compare it to the old binary and get a match if nothing has
# changed. This has even more value considering security concerns.
#
# From the article: To set SOURCE_DATE_EPOCH to the last modification of
# a git repository you can use ‘git log’, for example in shell:
# 
# SOURCE_DATE_EPOCH=$(git log -1 --pretty=%ct)
#
# In cmake, setting the SOURCE_DATE_EPOCH within cmake does
# nothing, it needs to come in from the environment in order
# for cmake to recognize it. 
#
# But, rather than have a multi-tiered handoff between shell and cmake
# which would always have to calculate and then supply SOURCE_DATE_EPOCH
# as command line argument, it is simple enough to determine within
# cmake our own SOURCE_DATE_EPOCH. This also avoids concerns over
# having to keep a CI environment in tune with developer environment. We
# use our own variable "BLD_EPOCH" for the same purpose.

# In this section we gather up and set the variables we want 
# to feed to the application as build information.

if (NOT PROJECT_TOP)
    message(FATAL_ERROR "PROJECT_TOP not found. Aborting...")
endif()

# Where the git derived values come from, in this order:
#
# 1. The environment variables BLD_GIT_*. A release build in a container
#    gets them from the host (tools/scripts/git-build-info.bash), so the
#    container needs neither git nor the repository history.
# 2. git, run here, when the source tree is a git working tree.
# 3. Fallback values.
#
# The "-c safe.directory" lets git read a repository owned by another
# user, as is the case in a container with a mounted source tree.

set(BLD_EPOCH        "")
set(BLD_DATETIME     "")
set(BLD_BRANCH       "")
set(BLD_COMMIT_HASH  "")
set(bldDescribeRaw   "")

if (DEFINED ENV{BLD_GIT_COMMIT_HASH})
    set(BLD_EPOCH        "$ENV{BLD_GIT_EPOCH}")
    set(BLD_DATETIME     "$ENV{BLD_GIT_DATETIME}")
    set(BLD_BRANCH       "$ENV{BLD_GIT_BRANCH}")
    set(BLD_COMMIT_HASH  "$ENV{BLD_GIT_COMMIT_HASH}")
    set(bldDescribeRaw   "$ENV{BLD_GIT_DESCRIBE}")
elseif (EXISTS ${PROJECT_TOP}/.git)
    set(bldGit git -C ${PROJECT_TOP} -c safe.directory=${PROJECT_TOP})
    execute_process(COMMAND ${bldGit} log -1 --pretty=%ct  # unix time stamp
        OUTPUT_VARIABLE BLD_EPOCH ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(COMMAND ${bldGit} log -1 --pretty=%cI  # ISO 8601
        OUTPUT_VARIABLE BLD_DATETIME ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(COMMAND ${bldGit} branch --show-current
        OUTPUT_VARIABLE BLD_BRANCH ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    execute_process(COMMAND ${bldGit} rev-parse --short=16 HEAD
        OUTPUT_VARIABLE BLD_COMMIT_HASH ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    # Fails when no release tag exists yet. That is not an error.
    execute_process(
        COMMAND ${bldGit} describe --tags --long --dirty --match "v[0-9]*"
        OUTPUT_VARIABLE bldDescribeRaw ERROR_QUIET
        OUTPUT_STRIP_TRAILING_WHITESPACE)
    unset(bldGit)
endif()

if ("${BLD_COMMIT_HASH}" STREQUAL "")
    # Not in git tree, use current date/time.
    # message(STATUS ".git folder not found, using UTC timestamp")
    STRING(TIMESTAMP BLD_EPOCH "%s" UTC)
    STRING(TIMESTAMP BLD_DATETIME UTC)
    set(BLD_BRANCH       "no branch (not in a repo)")
    set(BLD_COMMIT_HASH  "no hash (not in a repo)")
endif()

# The version string shown to the player and in logs. The "version" file
# holds the last RELEASED version and nobody edits it during development,
# so a development build says how far past the last release tag it is:
#
#   1.0.0                  exactly the commit tagged v1.0.0
#   1.0.0+37.gabc1234      37 commits after v1.0.0, at commit abc1234
#   1.0.0+37.gabc1234.dirty  ... with uncommitted changes
#   0.1.0+dev.gabc1234     no release tag exists yet
#   0.1.0+dev              not a git tree and nothing supplied
#
# A release build is the exception. The release process bumps "version"
# and tags afterwards, so at build time the tag does not exist yet. It
# sets BLD_RELEASE_BUILD and the version file is the string.
#
# Not every stage of a release gets BLD_RELEASE_BUILD (the debug tree and
# the coverage build do not). So the same is concluded from the files: when
# the "version" file differs from the last release tag, a release is in
# progress and the version file is the string.
#
if (DEFINED ENV{BLD_RELEASE_BUILD})
    set(BLD_DESCRIBE "${VERSION_TRIPLET}")
elseif ("${bldDescribeRaw}" MATCHES
        "^v([0-9]+\\.[0-9]+\\.[0-9]+(-[0-9A-Za-z.]+)?)-([0-9]+)-g([0-9a-f]+)(-dirty)?$")
    set(bldTag    "${CMAKE_MATCH_1}")
    set(bldAhead  "${CMAKE_MATCH_3}")
    set(bldHash   "${CMAKE_MATCH_4}")
    set(bldDirty  "${CMAKE_MATCH_5}")
    if (NOT "${bldTag}" STREQUAL "${VERSION_TRIPLET}")
        # The "version" file is not the last release tag. Only a release
        # in progress does that, because it bumps "version" before it
        # builds and tags afterwards. Every stage of the release then
        # shows the new version, not the old tag plus a commit count,
        # also the stages that do not get BLD_RELEASE_BUILD (the debug
        # tree, the coverage build).
        set(BLD_DESCRIBE "${VERSION_TRIPLET}")
    elseif (bldAhead EQUAL 0 AND "${bldDirty}" STREQUAL "")
        set(BLD_DESCRIBE "${bldTag}")
    else()
        set(BLD_DESCRIBE "${bldTag}+${bldAhead}.g${bldHash}")
        if (NOT "${bldDirty}" STREQUAL "")
            set(BLD_DESCRIBE "${BLD_DESCRIBE}.dirty")
        endif()
    endif()
    unset(bldTag)
    unset(bldAhead)
    unset(bldHash)
    unset(bldDirty)
elseif (EXISTS ${PROJECT_TOP}/.git OR DEFINED ENV{BLD_GIT_COMMIT_HASH})
    string(SUBSTRING "${BLD_COMMIT_HASH}" 0 7 bldShortHash)
    set(BLD_DESCRIBE "${VERSION_TRIPLET}+dev.g${bldShortHash}")
    unset(bldShortHash)
else()
    set(BLD_DESCRIBE "${VERSION_TRIPLET}+dev")
endif()
unset(bldDescribeRaw)

# Build creator whether in git tree or not
if (DEFINED ENV{GITHUB_ACTOR})
    set(BLD_CREATOR $ENV{GITHUB_ACTOR})
elseif (DEFINED ENV{LOGNAME})
    set(BLD_CREATOR $ENV{LOGNAME})
else()
    # We're on build container so this will always
    # come back as root. Need to explore if this
    # can be improved somehow.
    execute_process(COMMAND
        whoami
        OUTPUT_VARIABLE BLD_CREATOR
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
endif()

# The rest of this is an optimization to only incur a recompilation when
# the build date truly changes, and therefore generate a new
# BuildInfoDefs.h. Naieve solutions always trigger a recompilation upon
# any invocation of make regardless of whether anything changes. This
#
# Before arriving at the following logic, several solutions were
# attempted using cmake's add_custom_command() and
# add_custom_target(). There was always something in cmake that got it
# wrong. Gave up and wrote this logic.
#
# Makes use of a sentinel header file. A new sentinel is created each
# build and then compared to the existing header file. If these are
# different (via a hash compare) then a new header is written. This
# avoids the unconditional creation of the header each time with a fresh
# timestamp that always incurs a recompilation.

set(bldDefsBase     "BuildInfoDefs.h")
set(bldDefsFileName ${CMAKE_CURRENT_BINARY_DIR}/include/${bldDefsBase})
set(bldDefsSentinel ${CMAKE_CURRENT_BINARY_DIR}/include/${bldDefsBase}.sentinel)
find_file(bldDefsIn ${bldDefsBase}.in PATHS ${CMAKE_MODULE_PATH})
set(needBldDefs false)

# Unconditionally create the sentinel file.
configure_file(${bldDefsIn} ${bldDefsSentinel})

if (EXISTS ${bldDefsFileName})
    file(MD5 ${bldDefsFileName} fileHashA)
    file(MD5 ${bldDefsSentinel} fileHashB)
    if (NOT ${fileHashA} EQUAL ${fileHashB})
        # message(STATUS "Files not equal detected, setting flag")
        set(needBldDefs true)
    endif()
else()
    set(needBldDefs true)
endif()

if (${needBldDefs})
    # message(STATUS "Creating new builddefs header")
    # Can't believe cmake doesn't have a file copy within same folder.
    file(COPY ${bldDefsSentinel} DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/..)
    file(RENAME ${CMAKE_CURRENT_BINARY_DIR}/../${bldDefsBase}.sentinel ${bldDefsFileName})
endif()

unset(needBldDefs)
unset(bldDefsBase)
unset(bldDefsFileName)
unset(bldDefsSentinel)
unset(bldDefsIn)
unset(fileHashA)
unset(fileHashB)
