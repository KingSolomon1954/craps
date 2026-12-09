#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Publishes the built docs as one version on the gh-pages branch.
# See ReleaseProcessSpec.md section 12.2.
#
# usage: docs-publish-pages.bash DOCS_OUT REPO VERSION
#
#   DOCS_OUT   the built site, _build/site
#   REPO       the repository folder
#   VERSION    X.Y.Z or X.Y.Z-pre, no leading "v"
#
# Environment:
#   PUSH=yes             push gh-pages to origin. Without it everything is
#                        done in the working tree _build/gh-pages and
#                        committed locally, and nothing leaves this machine.
#                        That is the dry run.
#   FORCE=yes            replace the docs of a version already published.
#                        The one allowed exception, for a typo in old docs.
#   ALLOW_PLACEHOLDER=yes  accept placeholder code coverage and static
#                        analysis pages in a stable release.
#   CHECK_ONLY=yes       run the checks on the built docs (version, placeholder
#                        pages) and stop. Touches no git branch.
#   PAGES_DATE           YYYY-MM-DD for the version list. Default: today, UTC.
#
# What it does: refuses a version that exists, copies DOCS_OUT to
# vX.Y.Z/, updates versions.json and index.html, refreshes latest/ when
# this is the newest stable version, and commits "Docs vX.Y.Z".
#
# -----------------------------------------------------------------

set -euo pipefail

OUT=${1:?usage: docs-publish-pages.bash DOCS_OUT REPO VERSION}
REPO=${2:?}
VERSION=${3:?}
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
BRANCH=gh-pages
WT=$REPO/_build/gh-pages

die() { echo "docs-publish: $*" >&2; exit 1; }

[[ $VERSION =~ ^[0-9]+\.[0-9]+\.[0-9]+(-[0-9A-Za-z.-]+)?$ ]] ||
    die "bad version \"$VERSION\" (expected X.Y.Z or X.Y.Z-pre, no leading v)"
[[ -f $OUT/index.html ]] || die "no built docs in $OUT. Run: make docs"
isPre=; [[ $VERSION == *-* ]] && isPre=1

# The docs must be the docs of this version.
grep -qF "$VERSION" "$OUT/index.html" ||
    die "$OUT/index.html does not mention $VERSION. The docs were built for another version. Run: make docs"

# Coverage and static analysis pages are placeholders until their reports
# have been run. A stable release must carry the real ones.
placeholders=
for d in code-coverage/html static-analysis/report; do
    n=$(ls "$OUT/$d" 2> /dev/null | wc -l)
    [[ $n -gt 1 ]] || placeholders="$placeholders $d"
done
if [[ -n $placeholders ]]; then
    if [[ -n $isPre || ${ALLOW_PLACEHOLDER:-} == yes ]]; then
        echo "docs-publish: WARNING placeholder pages in:$placeholders"
    else
        die "placeholder pages in:$placeholders. Run make code-coverage static-analysis docs (ALLOW_PLACEHOLDER=yes to override)"
    fi
fi

if [[ ${CHECK_ONLY:-} == yes ]]; then
    echo "docs-publish: the docs are fit to publish as v$VERSION"
    exit 0
fi

git() { command git -C "$REPO" "$@"; }

# ---- A clean working tree of the gh-pages branch --------------------
echo "== Preparing $WT"
git worktree remove --force "$WT" 2> /dev/null || true
rm -rf "$WT"
git worktree prune
git fetch --quiet origin "+refs/heads/$BRANCH:refs/remotes/origin/$BRANCH" 2> /dev/null || true

if git rev-parse --verify --quiet "refs/remotes/origin/$BRANCH" > /dev/null; then
    git worktree add --quiet -B "$BRANCH" "$WT" "origin/$BRANCH"
else
    # A local gh-pages with no origin counterpart can only be left over from
    # an earlier dry run. Dry runs are disposable, so start clean.
    echo "   no $BRANCH on origin yet, creating it"
    git branch -D "$BRANCH" > /dev/null 2>&1 || true
    git worktree add --quiet --detach "$WT"
    command git -C "$WT" checkout --quiet --orphan "$BRANCH"
    command git -C "$WT" rm -rfq . 2> /dev/null || true
    find "$WT" -mindepth 1 -maxdepth 1 ! -name .git -exec rm -rf {} +
fi
wgit() { command git -C "$WT" "$@"; }

# ---- This version ---------------------------------------------------
DEST=$WT/v$VERSION
replace=()
if [[ -e $DEST ]]; then
    [[ ${FORCE:-} == yes ]] ||
        die "v$VERSION is already published. Releases are immutable. FORCE=yes replaces it."
    echo "== FORCE: replacing v$VERSION"
    rm -rf "$DEST"
    replace=(--replace)
fi
echo "== Copying docs to v$VERSION/"
mkdir -p "$DEST"
cp -R "$OUT"/. "$DEST"/
touch "$WT/.nojekyll"

echo "== Updating the version list"
latest=$(python3 "$SCRIPT_DIR/docs-versions.py" "$WT" "$VERSION" \
         ${PAGES_DATE:+--date "$PAGES_DATE"} "${replace[@]}")

if [[ -n $latest ]]; then
    # latest/ always mirrors the newest stable version.
    if [[ $latest == "$VERSION" || ! -d $WT/latest ]]; then
        echo "== latest/ is now $latest"
        rm -rf "$WT/latest"
        mkdir -p "$WT/latest"
        cp -R "$WT/v$latest"/. "$WT/latest"/
    else
        echo "== latest/ stays at $latest"
    fi
else
    echo "== no stable version yet, latest/ not created"
fi

# ---- Commit and optionally push -------------------------------------
wgit add -A
if wgit diff --cached --quiet; then
    echo "== Nothing changed on $BRANCH, nothing to commit or push."
    exit 0
fi
msg="Docs v$VERSION"
[[ ${#replace[@]} -gt 0 ]] && msg="Docs v$VERSION (replaced)"
wgit -c user.name="${GIT_AUTHOR_NAME:-$(command git -C "$REPO" config user.name || echo docs-publish)}" \
     -c user.email="${GIT_AUTHOR_EMAIL:-$(command git -C "$REPO" config user.email || echo docs-publish@localhost)}" \
     commit --quiet -m "$msg"
echo "== Committed \"$msg\" on $BRANCH ($(wgit rev-parse --short HEAD))"

if [[ ${PUSH:-} == yes ]]; then
    echo "== Pushing $BRANCH"
    wgit push origin "$BRANCH"
    echo "Published v$VERSION."
else
    echo
    echo "Dry run: nothing was pushed. Look at it with:"
    echo "    cd $WT && python3 -m http.server 8000"
    echo "Publish for real with PUSH=yes (make release-docs-publish)."
fi
