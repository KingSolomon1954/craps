#!/usr/bin/env bash
#
# -----------------------------------------------------------
#
# Computes the next version and writes it to the version file.
# See ReleaseProcessSpec.md section 4.
#
# usage: bump-version.bash LEVEL PRERELEASE VERSION_FILE
#
#   LEVEL        major | minor | patch | same
#   PRERELEASE   a suffix such as rc.1, or "" for a final release
#   VERSION_FILE a single line, X.Y.Z or X.Y.Z-suffix
#
#   version now   LEVEL   PRERELEASE   new version
#   0.1.0         major   rc.1         1.0.0-rc.1
#   1.0.0-rc.1    same    rc.2         1.0.0-rc.2
#   1.0.0-rc.2    same    (empty)      1.0.0
#   1.0.0         minor   (empty)      1.1.0
#   1.1.0         patch   (empty)      1.1.1
#   1.1.0         patch   rc.1         1.1.1-rc.1
#
# Rules:
#   * major, minor and patch need a final version as the starting point.
#     Finish a pre-release with LEVEL=same first.
#   * same needs a pre-release as the starting point, and the new suffix
#     must differ from the old one (an empty one makes the final release).
#   * a suffix is dot separated identifiers of letters, digits and hyphens,
#     and a numeric identifier has no leading zero (rc.1, beta.2, rc.10).
#
# Prints the new version on stdout. The file is changed only on success.
#
# -----------------------------------------------------------

set -u

usage()
{
    echo "$1" >&2
    echo "Usage: $(basename "$0") <major|minor|patch|same> <prerelease or \"\"> <version file>" >&2
    exit 1
}

[[ $# -ne 3 ]] && usage "Wrong number of arguments"
level=$1
pre=$2
file=$3
[[ -f $file ]] || usage "No such file: $file"

old=$(tr -d '[:space:]' < "$file")
re='^([0-9]+)\.([0-9]+)\.([0-9]+)(-([0-9A-Za-z-]+(\.[0-9A-Za-z-]+)*))?$'
[[ $old =~ $re ]] || { echo "Invalid version in $file: \"$old\"" >&2; exit 1; }
major=${BASH_REMATCH[1]}
minor=${BASH_REMATCH[2]}
patch=${BASH_REMATCH[3]}
oldPre=${BASH_REMATCH[5]}

if [[ -n $pre ]]; then
    # Each dot separated identifier: digits without a leading zero, or
    # something that has a letter or hyphen in it.
    IFS=. read -ra ids <<< "$pre"
    [[ ${#ids[@]} -gt 0 && $pre != *..* && $pre != .* && $pre != *. ]] ||
        { echo "Invalid prerelease suffix: \"$pre\"" >&2; exit 1; }
    for id in "${ids[@]}"; do
        [[ $id =~ ^[0-9A-Za-z-]+$ ]] ||
            { echo "Invalid prerelease suffix: \"$pre\"" >&2; exit 1; }
        if [[ $id =~ ^[0-9]+$ && $id != 0 && $id == 0* ]]; then
            echo "Invalid prerelease suffix (leading zero): \"$pre\"" >&2; exit 1
        fi
    done
fi

case $level in
    major|minor|patch)
        if [[ -n $oldPre ]]; then
            echo "$old is a pre-release. Use level \"same\" to make the next pre-release or the final release." >&2
            exit 1
        fi
        case $level in
            patch) patch=$((patch+1)) ;;
            minor) patch=0; minor=$((minor+1)) ;;
            major) patch=0; minor=0; major=$((major+1)) ;;
        esac
        ;;
    same)
        if [[ -z $oldPre ]]; then
            echo "Level \"same\" needs a pre-release version, but $old is a final release." >&2
            exit 1
        fi
        if [[ $pre == "$oldPre" ]]; then
            echo "Prerelease \"$pre\" is the one $old already has." >&2
            exit 1
        fi
        ;;
    *)
        echo "Invalid level: \"$level\" (major, minor, patch or same)" >&2
        exit 1
        ;;
esac

new="$major.$minor.$patch"
[[ -n $pre ]] && new="$new-$pre"

echo "$new" > "$file"
echo "$new"
