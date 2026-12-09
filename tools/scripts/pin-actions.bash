#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Pins every "uses: owner/repo@ref" in .github/workflows to the commit
# the ref points at today, keeping the ref as a comment:
#
#     uses: actions/checkout@v4          becomes
#     uses: actions/checkout@<40 hex>  # v4
#
# A tag can be moved, a commit cannot. Run it once, read the diff, commit.
# Run it again to move to newer versions: it re-reads the "# vN" comment.
# Needs the gh command, logged in (gh auth status).
#
# usage: pin-actions.bash [workflow files...]   (default: all of them)
#
# Local actions ("./...") and ones already pinned without a comment are
# left alone.
#
# -----------------------------------------------------------------

set -euo pipefail

cd "$(git rev-parse --show-toplevel)"
files=("$@")
[[ ${#files[@]} -gt 0 ]] || files=(.github/workflows/*.yml)

declare -A sha
RESOLVED=
# Sets RESOLVED. Not called inside $( ), so a failure really stops the script.
resolve()
{
    local repo=$1 ref=$2 key="$1@$2" out
    if [[ -z ${sha[$key]:-} ]]; then
        out=$(gh api "repos/$repo/commits/$ref" --jq .sha) ||
            { echo "pin-actions: cannot resolve $key. No file was changed." >&2; exit 1; }
        [[ $out =~ ^[0-9a-f]{40}$ ]] ||
            { echo "pin-actions: bad answer for $key: \"$out\". No file was changed." >&2; exit 1; }
        sha[$key]=$out
    fi
    RESOLVED=${sha[$key]}
}

new=()
for f in "${files[@]}"; do
    tmp=$(mktemp)
    while IFS= read -r line || [[ -n $line ]]; do
        # uses: owner/repo[/path]@ref [# comment]
        if [[ $line =~ ^([[:space:]]*-?[[:space:]]*uses:[[:space:]]*)([A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+)(/[^@[:space:]]*)?@([^[:space:]#]+)([[:space:]]*#[[:space:]]*([^[:space:]]+))?[[:space:]]*$ ]]; then
            lead=${BASH_REMATCH[1]} repo=${BASH_REMATCH[2]} sub=${BASH_REMATCH[3]:-}
            ref=${BASH_REMATCH[4]} comment=${BASH_REMATCH[6]:-}
            if [[ $ref =~ ^[0-9a-f]{40}$ ]]; then
                # already pinned: move only if the comment names a ref
                [[ -n $comment ]] && ref=$comment || { echo "$line" >> "$tmp"; continue; }
            fi
            resolve "$repo" "$ref"
            printf '%s%s%s@%s  # %s\n' "$lead" "$repo" "$sub" "$RESOLVED" "$ref" >> "$tmp"
            echo "  $f: $repo$sub $ref" >&2
        else
            echo "$line" >> "$tmp"
        fi
    done < "$f"
    new+=("$tmp")
done
# Every lookup worked. Only now are the files changed.
for i in "${!files[@]}"; do
    cat "${new[$i]}" > "${files[$i]}"
    rm -f "${new[$i]}"
done
echo "Pinned. Review with: git diff .github" >&2
