#!/usr/bin/env bash
#
# -----------------------------------------------------------------
#
# Gathers everything the publish step needs into one folder, which the
# workflow hands from the building job to the publishing job as a single
# artifact. The publishing job builds nothing.
#
# usage: release-outgoing.bash REPO RELEASE_DIR SITE_DIR OUT_DIR
#
#   REPO         the repository folder, with the bumped version file and the
#                rolled changelog in its working tree
#   RELEASE_DIR  _build/release: the tarball, SHA256SUMS and notes.md
#   SITE_DIR     _build/site: the docs built for this version
#   OUT_DIR      _build/release/outgoing
#
# OUT_DIR gets: the tarball, SHA256SUMS, notes.md, version, changelog.md,
# site/ and manifest.env (VERSION, TAG, PRERELEASE, TARBALL, SOURCE_SHA,
# BRANCH). SOURCE_SHA is the commit everything was built from.
#
# -----------------------------------------------------------------

set -euo pipefail

REPO=${1:?usage: release-outgoing.bash REPO RELEASE_DIR SITE_DIR OUT_DIR}
REL=${2:?}
SITE=${3:?}
OUT=${4:?}

VERSION=$(tr -d '[:space:]' < "$REPO/version")
TARBALL=RoyalCraps-$VERSION-linux-x86_64.tar.gz

for f in "$REL/$TARBALL" "$REL/SHA256SUMS" "$REL/notes.md" "$SITE/index.html"; do
    [[ -e $f ]] || { echo "release-outgoing: missing $f" >&2; exit 1; }
done
( cd "$REL" && sha256sum --check --status SHA256SUMS ) ||
    { echo "release-outgoing: SHA256SUMS does not match $TARBALL" >&2; exit 1; }

branch=$(git -C "$REPO" symbolic-ref --short -q HEAD || true)
branch=${branch:-${GITHUB_REF_NAME:-}}
[[ -n $branch ]] || { echo "release-outgoing: cannot tell the branch" >&2; exit 1; }

rm -rf "$OUT"
mkdir -p "$OUT"
cp "$REL/$TARBALL" "$REL/SHA256SUMS" "$REL/notes.md" "$OUT/"
cp "$REPO/version" "$OUT/version"
cp "$REPO/etc/changelog.md" "$OUT/changelog.md"
cp -a "$SITE" "$OUT/site"

pre=no; [[ $VERSION == *-* ]] && pre=yes
cat > "$OUT/manifest.env" <<EOT
VERSION=$VERSION
TAG=v$VERSION
PRERELEASE=$pre
TARBALL=$TARBALL
SOURCE_SHA=$(git -C "$REPO" rev-parse HEAD)
BRANCH=$branch
EOT

echo "Outgoing bundle for v$VERSION is in $OUT"
ls -l "$OUT"
