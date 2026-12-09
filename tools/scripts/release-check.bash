#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Release gate, automated part. Checks that the working copy is in a
# fit state to cut a release. Changes nothing.
#
# $1 - version file                 e.g. ./version
# $2 - level (optional)             major | minor | patch | same
#      When given, the version that level would produce is computed and
#      its tag must not already exist, locally or on origin, and the
#      changelog must have something to release.
# $3 - prerelease (optional)        a suffix such as rc.1, empty for final
#
# Environment:
#   RELEASE_CHECK_OFFLINE=1   skip every check that needs the network
#                             (fetch, origin tags, Build workflow run)
#
# Exit status is 0 when nothing FAILED. WARN and SKIP do not fail.
#
# See ReleaseProcessSpec.md section 6.
#
# -----------------------------------------------------------------

VERSION_FILE=${1:-version}
LEVEL=${2:-}
PRERELEASE=${3:-}
OFFLINE=${RELEASE_CHECK_OFFLINE:-}
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

nFail=0
nWarn=0

pass() { printf '  PASS  %s\n' "$*"; }
fail() { printf '  FAIL  %s\n' "$*"; nFail=$((nFail+1)); }
warn() { printf '  WARN  %s\n' "$*"; nWarn=$((nWarn+1)); }
skip() { printf '  SKIP  %s\n' "$*"; }

# -----------------------------------------------------------------

checkTools()
{
    echo "Tools"
    for t in git make; do
        if command -v "$t" > /dev/null; then pass "$t found"
        else fail "$t not found"; fi
    done
    if command -v podman > /dev/null || command -v docker > /dev/null; then
        pass "container tool found (podman or docker)"
    else
        fail "neither podman nor docker found"
    fi
    if command -v gh > /dev/null; then pass "gh found"
    else warn "gh not found, the Build run check will be skipped"; fi
}

# -----------------------------------------------------------------

checkFiles()
{
    echo "Files"
    for f in "$VERSION_FILE" Readme.md etc/License etc/changelog.md; do
        if [[ -f $f ]]; then pass "$f exists"
        else fail "$f is missing"; fi
    done
    if [[ -f $VERSION_FILE ]]; then
        local v
        v=$(cat "$VERSION_FILE")
        if [[ $v =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z-]+(\.[0-9A-Za-z-]+)*)?$ ]]; then
            pass "version file holds $v"
        else
            fail "version file does not hold MAJOR.MINOR.PATCH[-prerelease]: \"$v\""
        fi
    fi
}

# -----------------------------------------------------------------

checkGit()
{
    echo "Git"
    if ! git rev-parse --is-inside-work-tree > /dev/null 2>&1; then
        fail "not inside a git working tree"
        return
    fi

    branch=$(git symbolic-ref --short -q HEAD)
    if [[ -z $branch ]]; then
        fail "detached HEAD, releases are cut from main"
    elif [[ $branch == main || $branch == release/* ]]; then
        pass "on branch $branch"
    else
        fail "on branch \"$branch\", releases are cut from main or release/*"
    fi

    if [[ -z $(git status --porcelain) ]]; then
        pass "working tree is clean"
    else
        fail "working tree has uncommitted or untracked files"
    fi

    sha=$(git rev-parse HEAD)

    if [[ -n $OFFLINE ]]; then
        skip "up to date with origin (offline)"
        return
    fi
    if ! git fetch origin --quiet --tags 2> /dev/null; then
        warn "could not fetch from origin, remote checks may be stale"
    fi
    if [[ -z $branch ]]; then
        return
    fi
    if ! git rev-parse --verify --quiet "origin/$branch" > /dev/null; then
        fail "origin/$branch does not exist, push the branch first"
        return
    fi
    local remote
    remote=$(git rev-parse "origin/$branch")
    if [[ $sha == "$remote" ]]; then
        pass "HEAD equals origin/$branch"
    elif git merge-base --is-ancestor "$remote" HEAD; then
        fail "local $branch has commits not pushed to origin"
    elif git merge-base --is-ancestor HEAD "$remote"; then
        fail "local $branch is behind origin/$branch, pull first"
    else
        fail "local $branch and origin/$branch have diverged"
    fi
}

# -----------------------------------------------------------------

checkBuildRun()
{
    echo "Build workflow"
    if [[ -n $OFFLINE ]]; then
        skip "Build run for this commit (offline)"
        return
    fi
    if ! command -v gh > /dev/null; then
        skip "Build run for this commit (no gh)"
        return
    fi
    if [[ -z ${sha:-} ]]; then
        skip "Build run for this commit (no commit)"
        return
    fi
    local n
    if ! n=$(gh run list --workflow Build --commit "$sha" --limit 20 \
                --json conclusion \
                --jq '[.[] | select(.conclusion=="success")] | length' \
                2> /dev/null); then
        warn "could not ask GitHub about Build runs (gh not logged in?)"
        return
    fi
    if [[ $n -gt 0 ]]; then
        pass "Build workflow passed for ${sha:0:9}"
    else
        fail "no passing Build workflow run for ${sha:0:9}"
    fi
}

# -----------------------------------------------------------------

checkTag()
{
    echo "Tags"
    if git rev-parse --is-inside-work-tree > /dev/null 2>&1; then
        local nTags
        nTags=$(git tag --list 'v*' | wc -l)
        if [[ $nTags -eq 0 ]]; then
            warn "no release tags exist yet (expected before the first release)"
        else
            pass "$nTags release tag(s) exist, latest: $(git tag --list 'v*' --sort=-v:refname | head -1)"
        fi
    fi

    if [[ -z $LEVEL ]]; then
        skip "new tag does not exist (no level given, use LEVEL=major|minor|patch)"
        return
    fi
    if [[ ! -f $VERSION_FILE ]]; then
        return
    fi
    local tmp new
    tmp=$(mktemp)
    cp "$VERSION_FILE" "$tmp"
    local why
    if ! why=$("$SCRIPT_DIR/bump-version.bash" "$LEVEL" "$PRERELEASE" "$tmp" 2>&1 > /dev/null); then
        rm -f "$tmp"
        fail "cannot compute a \"$LEVEL\" \"$PRERELEASE\" version from $(cat "$VERSION_FILE"): $why"
        return
    fi
    new=$(cat "$tmp")
    rm -f "$tmp"
    pass "level \"$LEVEL\" prerelease \"$PRERELEASE\" gives $new (tag v$new)"

    if git rev-parse --verify --quiet "refs/tags/v$new" > /dev/null; then
        fail "tag v$new already exists locally"
    else
        pass "tag v$new does not exist locally"
    fi
    if [[ -n $OFFLINE ]]; then
        skip "tag v$new on origin (offline)"
    else
        git ls-remote --exit-code --tags origin "refs/tags/v$new" > /dev/null 2>&1
        case $? in
            0) fail "tag v$new already exists on origin" ;;
            2) pass "tag v$new does not exist on origin" ;;
            *) warn "could not ask origin about tag v$new" ;;
        esac
    fi
}

# -----------------------------------------------------------------

checkChangelog()
{
    echo "Changelog"
    if [[ -z $LEVEL ]]; then
        skip "Unreleased section has entries (no level given)"
        return
    fi
    local why
    if why=$(python3 "$SCRIPT_DIR/changelog.py" check etc/changelog.md 2>&1); then
        pass "etc/changelog.md has entries under Unreleased"
    else
        fail "${why#changelog: }"
    fi
}

# -----------------------------------------------------------------

echo "Release check"
checkTools
checkFiles
checkChangelog
checkGit
checkBuildRun
checkTag

echo
if [[ $nFail -gt 0 ]]; then
    echo "NOT READY: $nFail failed, $nWarn warning(s)"
    exit 1
fi
echo "READY: no failures, $nWarn warning(s)"
exit 0
