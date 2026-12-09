#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Prints the git derived build information as KEY=value lines, in a
# form that "podman run --env-file" accepts. tools/cmake/buildinfodefs.cmake
# reads these BLD_GIT_* variables when they are present, so a build in a
# container does not need git or the repository history.
#
# $1 - repository directory (default: current directory)
#
# -----------------------------------------------------------------

repo=${1:-.}
g="git -C $repo -c safe.directory=$(cd "$repo" && pwd)"

if ! $g rev-parse --is-inside-work-tree > /dev/null 2>&1; then
    echo "Not a git working tree: $repo" >&2
    exit 1
fi

echo "BLD_GIT_EPOCH=$($g log -1 --pretty=%ct)"
echo "BLD_GIT_DATETIME=$($g log -1 --pretty=%cI)"
echo "BLD_GIT_BRANCH=$($g branch --show-current)"
echo "BLD_GIT_COMMIT_HASH=$($g rev-parse --short=16 HEAD)"
# Empty, and not an error, when no release tag exists yet.
echo "BLD_GIT_DESCRIBE=$($g describe --tags --long --dirty --match 'v[0-9]*' 2> /dev/null)"
