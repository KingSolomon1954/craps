#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Publishes a release that release-prepare built and verified. This is
# the only script that changes anything outside the working tree. See
# ReleaseProcessSpec.md section 11.2.
#
# usage: release-publish.bash [--plan] REPO IN_DIR
#
#   REPO     the repository folder, checked out at the commit that was built
#   IN_DIR   the outgoing bundle (release-outgoing.bash)
#   --plan   say what would happen and change nothing
#
# Runs only in GitHub Actions (CI=true) or with CONFIRM=yes. In order:
#
#   1. create the GitHub Release as a DRAFT with the tarball and SHA256SUMS
#   2. commit version and etc/changelog.md as "Release vX.Y.Z [skip-all]",
#      tag it vX.Y.Z (annotated), push commit and tag together, atomically
#   3. publish the draft
#   4. push the docs to the gh-pages branch
#
# A failure before the push of step 2 deletes the draft and leaves the
# repository as it was. A failure after it never deletes anything: the tag
# is out, so the message says how to finish by hand. The docs come last on
# purpose: a docs failure must not undo a release people can download.
#
# -----------------------------------------------------------------

set -euo pipefail

PLAN=
if [[ ${1:-} == --plan ]]; then PLAN=1; shift; fi
REPO=${1:?usage: release-publish.bash [--plan] REPO IN_DIR}
IN=${2:?}
SCRIPT_DIR=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)

die() { echo "release-publish: $*" >&2; exit 1; }
say() { echo "== $*"; }
git() { command git -C "$REPO" "$@"; }

[[ -f $IN/manifest.env ]] || die "no manifest.env in $IN. Run release-prepare first."
# shellcheck disable=SC1091
source "$IN/manifest.env"
[[ -n ${VERSION:-} && -n ${TAG:-} && -n ${SOURCE_SHA:-} && -n ${BRANCH:-} ]] || die "manifest.env is incomplete"

# ---- Checks before anything is touched -----------------------------

say "Checking the bundle"
( cd "$IN" && sha256sum --check --status SHA256SUMS ) || die "SHA256SUMS does not match $TARBALL"
[[ $(tr -d '[:space:]' < "$IN/version") == "$VERSION" ]] || die "bundle version file does not say $VERSION"
grep -qF "RoyalCraps-$VERSION" "$IN/notes.md" || die "notes.md does not mention this version"
[[ -f $IN/site/index.html ]] || die "no docs in the bundle"
# The docs must pass their own checks now, not after the release is public.
CHECK_ONLY=yes "$SCRIPT_DIR/docs-publish-pages.bash" "$IN/site" "$REPO" "$VERSION" > /dev/null ||
    die "the docs in the bundle are not fit to publish (run it by hand to see why)"
[[ $BRANCH == main || $BRANCH == release/* ]] || die "releases are cut from main or release/*, not $BRANCH"
[[ $(git rev-parse HEAD) == "$SOURCE_SHA" ]] ||
    die "HEAD is $(git rev-parse --short HEAD), the bundle was built from ${SOURCE_SHA:0:9}. Build again."
if git rev-parse --verify --quiet "refs/tags/$TAG" > /dev/null; then die "tag $TAG already exists locally"; fi
if git ls-remote --exit-code --tags origin "refs/tags/$TAG" > /dev/null 2>&1; then die "tag $TAG already exists on origin"; fi
# release-prepare leaves the new version and changelog in the working tree, and
# step 2 overwrites them from the bundle anyway. Nothing else may be modified.
[[ -z $(git status --porcelain --untracked-files=no -- . ':!version' ':!etc/changelog.md') ]] ||
    die "the working tree has uncommitted changes"

pre=(); latest=(--latest)
if [[ $PRERELEASE == yes ]]; then pre=(--prerelease); latest=(--latest=false); fi

if [[ -n $PLAN ]]; then
    cat <<EOT

The publish step would, for $TAG ($( [[ $PRERELEASE == yes ]] && echo pre-release || echo final release)):

  1. create a DRAFT GitHub Release "Royal Craps $VERSION" on ${SOURCE_SHA:0:9}
     with $TARBALL and SHA256SUMS
  2. commit version$( [[ $PRERELEASE == yes ]] || echo " and etc/changelog.md") as "Release $TAG [skip-all]" on $BRANCH,
     tag $TAG, push both atomically
  3. publish the draft$( [[ $PRERELEASE == yes ]] && echo " as a pre-release" || echo " as the latest release")
  4. push the docs to gh-pages as v$VERSION$( [[ $PRERELEASE == yes ]] || echo " and refresh latest/")

Nothing was changed.
EOT
    exit 0
fi

[[ ${CI:-} == true || ${CONFIRM:-} == yes ]] ||
    die "refusing to publish outside GitHub Actions. Use CONFIRM=yes if you mean it."
command -v gh > /dev/null || die "gh is needed"

# ---- Publish --------------------------------------------------------

draft=
pushed=
cleanup()
{
    local rc=$?
    if [[ $rc -ne 0 && -n $draft && -z $pushed ]]; then
        echo "release-publish: failed before the push, deleting the draft release" >&2
        gh release delete "$TAG" --yes > /dev/null 2>&1 || true
        git tag -d "$TAG" > /dev/null 2>&1 || true
        # Only version and the changelog could differ from the built commit
        # (checked above), so this puts the working tree back exactly.
        git reset -q --hard "$SOURCE_SHA" 2> /dev/null || true
    elif [[ $rc -ne 0 && -n $pushed ]]; then
        cat >&2 <<EOT

release-publish: FAILED AFTER THE TAG WAS PUSHED. Nothing was rolled back.
  $TAG is on origin. To finish by hand:
    * publish the draft:   gh release edit $TAG --draft=false
    * push the docs:       make release-docs-publish
EOT
    fi
    exit $rc
}
trap cleanup EXIT

say "1. Draft release $TAG"
gh release create "$TAG" --draft --target "$SOURCE_SHA" \
    --title "Royal Craps $VERSION" --notes-file "$IN/notes.md" "${pre[@]}" \
    "$IN/$TARBALL" "$IN/SHA256SUMS"
draft=1

say "2. Release commit, tag and push"
cp "$IN/version" "$REPO/version"
cp "$IN/changelog.md" "$REPO/etc/changelog.md"
git add version etc/changelog.md
ident=()
[[ -n $(git config user.name)  ]] || ident+=(-c user.name=github-actions[bot])
[[ -n $(git config user.email) ]] || ident+=(-c user.email=github-actions[bot]@users.noreply.github.com)
if git diff --cached --quiet; then die "nothing to commit, version and changelog are unchanged"; fi
# [skip-all] keeps this commit from starting a build.
git "${ident[@]}" commit --quiet -m "Release $TAG [skip-all]"
git "${ident[@]}" tag -a "$TAG" -m "Royal Craps $VERSION"
git push --atomic origin "HEAD:refs/heads/$BRANCH" "refs/tags/$TAG"
pushed=1

say "3. Publish the release"
gh release edit "$TAG" --draft=false "${latest[@]}"

say "4. Documentation on gh-pages"
rm -rf "$REPO/_build/site"
mkdir -p "$REPO/_build"
cp -a "$IN/site" "$REPO/_build/site"
PUSH=yes "$SCRIPT_DIR/docs-publish-pages.bash" "$REPO/_build/site" "$REPO" "$VERSION"

pushed=
trap - EXIT
echo
echo "Released $TAG."
